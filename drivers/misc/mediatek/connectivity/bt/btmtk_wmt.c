// SPDX-License-Identifier: GPL-2.0
/*
 * Bluetooth HCI driver for the MediaTek CONSYS (CONNAC 1.0) Bluetooth on top
 * of the vendor WMT/STP core (wmt_drv), as found on MT6785 (begonia).
 *
 * Bluetooth shares the STP link on BTIF with WMT, Wi-Fi, GPS and FM, so this
 * cannot use btmtkuart (which owns the UART) and instead hooks into the STP
 * core: H4 packets go out through mtk_wcn_stp_send_data() and come back
 * through the STP "BlueZ" RX hook. BT power and firmware are handled by WMT
 * (mtk_wcn_wmt_func_on/off).
 *
 * Based on the MTK_BT_HCI path of MediaTek's stp_chrdev_bt.c
 * (conn_soc BSP, Copyright (c) 2011-2014 MediaTek Inc.), reworked for the
 * current HCI core: H4 reassembly with h4_recv_buf(), BD address setting
 * with btmtk_set_bdaddr() and WMT whole-chip reset reporting.
 */

#include <linux/module.h>
#include <linux/skbuff.h>
#include <linux/spinlock.h>
#include <linux/usb.h>
#include <linux/workqueue.h>

#include <net/bluetooth/bluetooth.h>
#include <net/bluetooth/hci_core.h>

#include "hci_uart.h"
#include "btmtk.h"

#include "wmt_exp.h"
#include "stp_exp.h"

struct btmtk_wmt {
	/* Only hu.hdev, hu.alignment and hu.padding are used, by h4_recv_buf() */
	struct hci_uart hu;
	struct hci_dev *hdev;

	spinlock_t rx_lock;
	struct sk_buff *rx_skb;

	struct sk_buff_head txq;
	struct delayed_work tx_work;
	unsigned int tx_retries;	/* of the packet at the head of txq */

	bool resetting;		/* whole chip reset in progress */
};

/*
 * STP takes no packet while its window of unacknowledged frames is full, and
 * does not tell when there is room again. Try for as long as the HCI core
 * waits for a command before giving the packet up.
 */
#define BTMTK_WMT_TX_RETRY_MS	5
#define BTMTK_WMT_TX_RETRIES	(2000 / BTMTK_WMT_TX_RETRY_MS)

/* The STP RX hook and the WMT callback carry no context */
static struct btmtk_wmt *btmtk_wmt;

/*
 * The CONNSYS BT firmware (MT6785, HCI rev 0x257f) reports octets 25-28 of
 * the Supported Commands bitmap as zero although it implements those LE
 * commands (LE Set Event Mask, Set Scan Parameters/Enable, Create
 * Connection, ...). The core then leaves the LE Advertising Report and LE
 * Connection Complete events masked, so scanning never reports anything.
 * The Android stack does not consult this bitmap. Fill in the LE commands
 * defined in those octets when the firmware leaves them all clear but does
 * report later LE commands.
 */
static void btmtk_wmt_fixup_local_commands(struct hci_dev *hdev,
					   struct sk_buff *skb)
{
	static const u8 le_octets[] = { 0xf7, 0xff, 0xff, 0x7f };	/* 25..28 */
	struct hci_event_hdr *hdr = (void *)skb->data;
	struct hci_ev_cmd_complete *cc;
	struct hci_rp_read_local_commands *rp;

	if (skb->len < sizeof(*hdr) + sizeof(*cc) + sizeof(*rp) ||
	    hdr->evt != HCI_EV_CMD_COMPLETE)
		return;

	cc = (void *)(skb->data + sizeof(*hdr));
	if (__le16_to_cpu(cc->opcode) != HCI_OP_READ_LOCAL_COMMANDS)
		return;

	rp = (void *)((u8 *)cc + sizeof(*cc));
	if (rp->status || memchr_inv(&rp->commands[25], 0, 4) ||
	    !memchr_inv(&rp->commands[29], 0, 7))
		return;

	memcpy(&rp->commands[25], le_octets, sizeof(le_octets));
	bt_dev_info(hdev, "Fixing up LE commands in supported commands bitmap");
}

static int btmtk_wmt_recv_event(struct hci_dev *hdev, struct sk_buff *skb)
{
	btmtk_wmt_fixup_local_commands(hdev, skb);
	return hci_recv_frame(hdev, skb);
}

static const struct h4_recv_pkt btmtk_wmt_recv_pkts[] = {
	{ H4_RECV_ACL,   .recv = hci_recv_frame },
	{ H4_RECV_SCO,   .recv = hci_recv_frame },
	{ H4_RECV_EVENT, .recv = btmtk_wmt_recv_event },
};

/* Called by the STP core for each Bluetooth STP frame while in BlueZ mode */
static void btmtk_wmt_rx(const PUINT8 data, INT32 size)
{
	struct btmtk_wmt *bw = btmtk_wmt;
	unsigned long flags;
	int err;

	if (!bw || size <= 0)
		return;

	spin_lock_irqsave(&bw->rx_lock, flags);
	bw->rx_skb = h4_recv_buf(&bw->hu, bw->rx_skb, data, size,
				 btmtk_wmt_recv_pkts,
				 ARRAY_SIZE(btmtk_wmt_recv_pkts));
	if (IS_ERR(bw->rx_skb)) {
		err = PTR_ERR(bw->rx_skb);
		bt_dev_err(bw->hdev, "Frame reassembly failed (%d)", err);
		bw->rx_skb = NULL;
		bw->hdev->stat.err_rx++;
	} else {
		bw->hdev->stat.byte_rx += size;
	}
	spin_unlock_irqrestore(&bw->rx_lock, flags);
}

static void btmtk_wmt_tx_work(struct work_struct *work)
{
	struct btmtk_wmt *bw = container_of(to_delayed_work(work),
					    struct btmtk_wmt, tx_work);
	struct sk_buff *skb;
	INT32 ret;

	while ((skb = skb_dequeue(&bw->txq))) {
		/* Nobody is listening, the core starts over after the reset */
		if (READ_ONCE(bw->resetting)) {
			kfree_skb(skb);
			continue;
		}

		/* STP carries H4: packet type indicator, then the packet */
		memcpy(skb_push(skb, 1), &hci_skb_pkt_type(skb), 1);

		ret = mtk_wcn_stp_send_data(skb->data, skb->len, BT_TASK_INDX);
		if (!ret && bw->tx_retries < BTMTK_WMT_TX_RETRIES) {
			bw->tx_retries++;
			skb_pull(skb, 1);
			skb_queue_head(&bw->txq, skb);
			schedule_delayed_work(&bw->tx_work,
					      msecs_to_jiffies(BTMTK_WMT_TX_RETRY_MS));
			return;
		}
		bw->tx_retries = 0;
		if (ret <= 0) {
			bt_dev_err_ratelimited(bw->hdev, "STP send failed (%d)", ret);
			bw->hdev->stat.err_tx++;
		} else {
			bw->hdev->stat.byte_tx += skb->len;
		}
		kfree_skb(skb);
	}
}

static int btmtk_wmt_open(struct hci_dev *hdev)
{
	if (mtk_wcn_wmt_func_on(WMTDRV_TYPE_BT) != MTK_WCN_BOOL_TRUE) {
		bt_dev_err(hdev, "WMT failed to power on Bluetooth");
		return -ENODEV;
	}

	mtk_wcn_stp_register_if_rx(btmtk_wmt_rx);
	mtk_wcn_stp_set_bluez(MTK_WCN_BOOL_TRUE);

	return 0;
}

static int btmtk_wmt_close(struct hci_dev *hdev)
{
	struct btmtk_wmt *bw = hci_get_drvdata(hdev);
	unsigned long flags;

	mtk_wcn_stp_set_bluez(MTK_WCN_BOOL_FALSE);
	mtk_wcn_stp_register_if_rx(NULL);

	cancel_delayed_work_sync(&bw->tx_work);
	skb_queue_purge(&bw->txq);
	bw->tx_retries = 0;

	spin_lock_irqsave(&bw->rx_lock, flags);
	kfree_skb(bw->rx_skb);
	bw->rx_skb = NULL;
	bw->hu.padding = 0;
	spin_unlock_irqrestore(&bw->rx_lock, flags);

	if (mtk_wcn_wmt_func_off(WMTDRV_TYPE_BT) != MTK_WCN_BOOL_TRUE)
		bt_dev_warn(hdev, "WMT failed to power off Bluetooth");

	return 0;
}

static int btmtk_wmt_flush(struct hci_dev *hdev)
{
	struct btmtk_wmt *bw = hci_get_drvdata(hdev);

	skb_queue_purge(&bw->txq);
	return 0;
}

static int btmtk_wmt_send(struct hci_dev *hdev, struct sk_buff *skb)
{
	struct btmtk_wmt *bw = hci_get_drvdata(hdev);

	switch (hci_skb_pkt_type(skb)) {
	case HCI_COMMAND_PKT:
		hdev->stat.cmd_tx++;
		break;
	case HCI_ACLDATA_PKT:
		hdev->stat.acl_tx++;
		break;
	case HCI_SCODATA_PKT:
		hdev->stat.sco_tx++;
		break;
	default:
		return -EILSEQ;
	}

	skb_queue_tail(&bw->txq, skb);
	schedule_delayed_work(&bw->tx_work, 0);
	return 0;
}

/*
 * Without the Android HAL the controller keeps the firmware default
 * address, 00:00:46:xx:xx:01 (the MediaTek default nvram pattern, the
 * middle bytes being the chip id), shared by every device. The real
 * address lives in the nvdata partition; treat the default as invalid so
 * the controller stays unconfigured until userspace sets the address.
 */
static bool btmtk_wmt_default_bdaddr(const bdaddr_t *ba)
{
	return !bacmp(ba, BDADDR_ANY) ||
	       (ba->b[5] == 0x00 && ba->b[4] == 0x00 && ba->b[3] == 0x46 &&
		ba->b[0] == 0x01);
}

/*
 * The CONNSYS BT core can wake the SoC (WMT arms the BTIF wakeup
 * interrupt with enable_irq_wake()). Report it like hci_serdev does for
 * HCI UART controllers, so that remote wakeup can be set for paired HID
 * devices.
 */
static bool btmtk_wmt_wakeup(struct hci_dev *hdev)
{
	return true;
}

static int btmtk_wmt_setup(struct hci_dev *hdev)
{
	struct hci_rp_read_bd_addr *rp;
	struct sk_buff *skb;

	/*
	 * The address is normally set by the Android HAL from the nvram
	 * partition. Without it the controller may come up without a valid
	 * public address; let userspace set one in that case.
	 */
	skb = __hci_cmd_sync(hdev, HCI_OP_READ_BD_ADDR, 0, NULL, HCI_INIT_TIMEOUT);
	if (IS_ERR(skb))
		return PTR_ERR(skb);

	if (skb->len == sizeof(*rp)) {
		rp = (struct hci_rp_read_bd_addr *)skb->data;
		bt_dev_info(hdev, "Controller address %pMR", &rp->bdaddr);
		if (!rp->status && btmtk_wmt_default_bdaddr(&rp->bdaddr))
			hci_set_quirk(hdev, HCI_QUIRK_INVALID_BDADDR);
	}
	kfree_skb(skb);

	return 0;
}

static void btmtk_wmt_msg_cb(ENUM_WMTDRV_TYPE_T src, ENUM_WMTDRV_TYPE_T dst,
			     ENUM_WMTMSG_TYPE_T type, PVOID buf, UINT32 sz)
{
	struct btmtk_wmt *bw = btmtk_wmt;
	ENUM_WMTRSTMSG_TYPE_T rst;

	if (!bw || type != WMTMSG_TYPE_RESET || !buf || sz < sizeof(rst))
		return;

	/*
	 * WMT turns every function off for the reset and refuses to turn them
	 * on until it has finished, so only then let the core close and reopen
	 * the device.
	 */
	memcpy(&rst, buf, sizeof(rst));
	switch (rst) {
	case WMTRSTMSG_RESET_START:
		bt_dev_warn(bw->hdev, "WMT whole-chip reset");
		WRITE_ONCE(bw->resetting, true);
		break;
	case WMTRSTMSG_RESET_END:
	case WMTRSTMSG_RESET_END_FAIL:
		WRITE_ONCE(bw->resetting, false);
		hci_reset_dev(bw->hdev);
		break;
	default:
		break;
	}
}

static int __init btmtk_wmt_init(void)
{
	struct btmtk_wmt *bw;
	struct hci_dev *hdev;
	int err;

	bw = kzalloc(sizeof(*bw), GFP_KERNEL);
	if (!bw)
		return -ENOMEM;

	hdev = hci_alloc_dev();
	if (!hdev) {
		kfree(bw);
		return -ENOMEM;
	}

	bw->hdev = hdev;
	bw->hu.hdev = hdev;
	spin_lock_init(&bw->rx_lock);
	skb_queue_head_init(&bw->txq);
	INIT_DELAYED_WORK(&bw->tx_work, btmtk_wmt_tx_work);

	hdev->bus = HCI_UART;
	hci_set_drvdata(hdev, bw);
	hdev->open = btmtk_wmt_open;
	hdev->close = btmtk_wmt_close;
	hdev->flush = btmtk_wmt_flush;
	hdev->send = btmtk_wmt_send;
	hdev->setup = btmtk_wmt_setup;
	hdev->wakeup = btmtk_wmt_wakeup;
	hdev->set_bdaddr = btmtk_set_bdaddr;

	/*
	 * The CONNSYS BT core reports LMP features page 2 with the
	 * Synchronization Train bit set, but rejects Read Synchronization
	 * Train Parameters (0x0c77) as an unknown command, which aborts
	 * controller init. Same handling as RTL8723CS in btrtl.
	 */
	hci_set_quirk(hdev, HCI_QUIRK_BROKEN_LOCAL_EXT_FEATURES_PAGE_2);

	/*
	 * Closing the device powers the BT core off through WMT, which
	 * forgets the address set with 0xfc1a; rerun setup on every open so
	 * the core programs the configured public address again.
	 */
	hci_set_quirk(hdev, HCI_QUIRK_NON_PERSISTENT_SETUP);

	btmtk_wmt = bw;
	mtk_wcn_wmt_msgcb_reg(WMTDRV_TYPE_BT, btmtk_wmt_msg_cb);

	err = hci_register_dev(hdev);
	if (err < 0) {
		mtk_wcn_wmt_msgcb_unreg(WMTDRV_TYPE_BT);
		btmtk_wmt = NULL;
		hci_free_dev(hdev);
		kfree(bw);
		return err;
	}

	return 0;
}

static void __exit btmtk_wmt_exit(void)
{
	struct btmtk_wmt *bw = btmtk_wmt;

	hci_unregister_dev(bw->hdev);
	mtk_wcn_wmt_msgcb_unreg(WMTDRV_TYPE_BT);
	btmtk_wmt = NULL;
	hci_free_dev(bw->hdev);
	kfree(bw);
}

module_init(btmtk_wmt_init);
module_exit(btmtk_wmt_exit);

MODULE_DESCRIPTION("MediaTek CONSYS Bluetooth HCI driver over WMT/STP");
MODULE_LICENSE("GPL");
