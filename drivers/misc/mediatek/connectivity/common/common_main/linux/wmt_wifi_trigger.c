// SPDX-License-Identifier: GPL-2.0
/*
 * wmt_wifi_trigger.c - minimal /dev/wmtWifi WiFi on/off control node for the
 * begonia (MT6785) vendor WMT/connsys forward-port.
 *
 * The stock /dev/wmtWifi node is created by the vendor wlan adaptor
 * (wmt_chrdev_wifi.c), which is not present in any available source tree and is
 * therefore not part of this forward-port. This is a faithful, minimal
 * reconstruction of that node's WiFi power control: a write of '1' / '0' drives
 * mtk_wcn_wmt_func_on/off(WMTDRV_TYPE_WIFI) - the same exported WMT entry the
 * stock node uses, and exactly what the working stock oracle does
 * (`echo 1 > /dev/wmtWifi`). func_on(WIFI) powers connsys, arms the WFSYS, and
 * invokes the gen4m-registered wlan probe -> wlan0. Compiled INTO wmt_drv so it
 * links the export directly (no cross-module symbol-version concerns).
 *
 * It also takes the NVRAM record for gen4m (see wmt_wifi_write_nvram()) and
 * turns Wi-Fi on again after a whole chip reset (see wifi_reset_end()).
 *
 * RUNTIME-UNPROVEN: compile/link verified only. Validate on hardware (the exact
 * func_on ordering / return semantics are confirmed from wmt_exp.c source, but
 * the end-to-end bring-up has not been exercised on a device).
 */
#include <linux/delay.h>
#include <linux/export.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/printk.h>
#include <linux/semaphore.h>

#include "osal_typedef.h"
#include "wmt_exp.h"

/* begonia fwport: register the BTIF HIF with the WMT core (wmt_dev.c) before the
 * first func_on - replaces the userspace launcher's WMT_IOCTL_SET_STP_MODE. */
int wmt_dev_set_hif_btif(void);

/*
 * Buffers that userspace hands to the Wi-Fi driver through this node, as in
 * the stock node (wmt_cdev_wifi.c of the begonia vendor kernel, also in
 * MediaTek's connectivity wlan adaptor). gen4m registers a handler per type
 * with register_file_buf_handler(); Android's wlan_assistant then writes
 * "WR-BUF:NVRAM" followed by the nvdata APCFG/APRDEB/WIFI record in a single
 * write(), before writing '1'. gen4m reads the record when Wi-Fi starts and
 * sends its RF settings (TX power and so on) to the firmware. Only NVRAM is
 * wired up here; the DRVCFG/FWCFG types are not used on begonia.
 */
enum wmt_wifi_buf_type {
	WMT_WIFI_BUF_NVRAM,
	WMT_WIFI_BUF_DRV_CFG,
	WMT_WIFI_BUF_FW_CFG,
	WMT_WIFI_BUF_NUM
};

typedef u8 (*file_buf_handler)(void *ctx, const char __user *buf, u16 length);

static file_buf_handler buf_handler[WMT_WIFI_BUF_NUM];
static void *buf_handler_ctx[WMT_WIFI_BUF_NUM];
static DEFINE_MUTEX(buf_handler_lock);

void register_file_buf_handler(file_buf_handler handler, void *ctx, u8 type)
{
	if (type >= WMT_WIFI_BUF_NUM)
		return;
	mutex_lock(&buf_handler_lock);
	buf_handler[type] = handler;
	buf_handler_ctx[type] = ctx;
	mutex_unlock(&buf_handler_lock);
}
EXPORT_SYMBOL(register_file_buf_handler);

#define WMT_WIFI_NVRAM_TAG "WR-BUF:NVRAM"
#define WMT_WIFI_NVRAM_TAG_LEN (sizeof(WMT_WIFI_NVRAM_TAG) - 1)

static ssize_t wmt_wifi_write_nvram(const char __user *buf, size_t count)
{
	size_t len = count - WMT_WIFI_NVRAM_TAG_LEN;
	ssize_t ret = -ENODEV;
	int i;

	if (len > U16_MAX)
		return -EINVAL;

	/* The stock node waits up to 2 s for gen4m to register. */
	for (i = 0; i < 20; i++) {
		mutex_lock(&buf_handler_lock);
		if (buf_handler[WMT_WIFI_BUF_NVRAM]) {
			if (buf_handler[WMT_WIFI_BUF_NVRAM](
				    buf_handler_ctx[WMT_WIFI_BUF_NVRAM],
				    buf + WMT_WIFI_NVRAM_TAG_LEN, len))
				ret = -EINVAL;
			else
				ret = count;
			mutex_unlock(&buf_handler_lock);
			break;
		}
		mutex_unlock(&buf_handler_lock);
		msleep(100);
	}

	if (ret == -ENODEV)
		pr_err("[wmtWifi] Wi-Fi driver is not ready for NVRAM\n");
	else if (ret < 0)
		pr_err("[wmtWifi] Wi-Fi driver rejected NVRAM (%zu bytes)\n", len);
	else
		pr_info("[wmtWifi] NVRAM handed to the Wi-Fi driver (%zu bytes)\n",
			len);
	return ret;
}

/*
 * Whole chip reset, as in the stock node: WMT removes the Wi-Fi function and
 * resets the chip, but does not turn the function on again. gen4m reports the
 * start and the end of the reset here. Requests to the node have to wait in
 * between, and Wi-Fi is turned on again afterwards if it was on; gen4m then
 * restarts the firmware for the interfaces it kept.
 *
 * This is a semaphore because the reset starts and ends in different threads.
 */
static DEFINE_SEMAPHORE(wmt_wifi_sem, 1);
static bool wmt_wifi_powered;

/* Same values as in gen4m's gl_rst.h */
enum ENUM_RESET_STATUS {
	RESET_FAIL,
	RESET_SUCCESS
};

int wifi_reset_start(void)
{
	down(&wmt_wifi_sem);
	return 0;
}
EXPORT_SYMBOL(wifi_reset_start);

int wifi_reset_end(enum ENUM_RESET_STATUS status)
{
	int ret = 0;

	if (status == RESET_SUCCESS && wmt_wifi_powered) {
		if (mtk_wcn_wmt_func_on(WMTDRV_TYPE_WIFI) == MTK_WCN_BOOL_FALSE) {
			pr_err("[wmtWifi] func_on(WIFI) failed after chip reset\n");
			ret = -1;
		} else {
			pr_info("[wmtWifi] WIFI function ON after chip reset\n");
		}
	}
	up(&wmt_wifi_sem);

	return ret;
}
EXPORT_SYMBOL(wifi_reset_end);

static int wmt_wifi_set_power(bool on)
{
	int ret = 0;

	if (down_interruptible(&wmt_wifi_sem))
		return -ERESTARTSYS;

	if (on) {
		/* register BTIF as the STP transport first (else stp_init has no
		 * hif info); idempotent after the first call. */
		wmt_dev_set_hif_btif();
		if (mtk_wcn_wmt_func_on(WMTDRV_TYPE_WIFI) == MTK_WCN_BOOL_FALSE)
			ret = -EIO;
	} else if (mtk_wcn_wmt_func_off(WMTDRV_TYPE_WIFI) == MTK_WCN_BOOL_FALSE) {
		ret = -EIO;
	}

	if (ret) {
		pr_err("[wmtWifi] func_%s(WIFI) failed\n", on ? "on" : "off");
	} else {
		wmt_wifi_powered = on;
		pr_info("[wmtWifi] WIFI function %s\n", on ? "ON" : "OFF");
	}
	up(&wmt_wifi_sem);

	return ret;
}

static ssize_t wmt_wifi_trigger_write(struct file *filp, const char __user *buf,
				      size_t count, loff_t *ppos)
{
	int ret = 0;
	char c = 0;

	if (count == 0)
		return 0;
	if (count > WMT_WIFI_NVRAM_TAG_LEN) {
		char tag[WMT_WIFI_NVRAM_TAG_LEN];

		if (copy_from_user(tag, buf, sizeof(tag)))
			return -EFAULT;
		if (!memcmp(tag, WMT_WIFI_NVRAM_TAG, sizeof(tag)))
			return wmt_wifi_write_nvram(buf, count);
	}
	if (get_user(c, buf))
		return -EFAULT;

	if (c == '1' || c == 1)
		ret = wmt_wifi_set_power(true);
	else if (c == '0' || c == 0)
		ret = wmt_wifi_set_power(false);

	return ret ? ret : count;
}

static const struct file_operations wmt_wifi_trigger_fops = {
	.owner = THIS_MODULE,
	.write = wmt_wifi_trigger_write,
	.llseek = noop_llseek,
};

static struct miscdevice wmt_wifi_trigger_dev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "wmtWifi",
	.fops = &wmt_wifi_trigger_fops,
	.mode = 0660,
};

int wmt_wifi_trigger_init(void)
{
	int ret = misc_register(&wmt_wifi_trigger_dev);

	if (ret)
		pr_err("[wmtWifi] misc_register failed (%d)\n", ret);
	else
		pr_info("[wmtWifi] /dev/wmtWifi ready (begonia fwport trigger)\n");
	return ret;
}

void wmt_wifi_trigger_exit(void)
{
	misc_deregister(&wmt_wifi_trigger_dev);
}
