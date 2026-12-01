# SPDX-License-Identifier: GPL-2.0
#
# Bluetooth HCI driver on top of the vendor WMT/STP core (wmt_drv).
#
ccflags-y += -DMTK_WCN_WMT_STP_EXP_SYMBOL_ABSTRACT -DWMT_IDC_SUPPORT=0
ccflags-y += -I$(srctree)/drivers/bluetooth
ccflags-y += -I$(srctree)/drivers/misc/mediatek/connectivity/common/common_main/include
ccflags-y += -I$(srctree)/drivers/misc/mediatek/connectivity/common/common_main/linux/include
ccflags-y += -I$(srctree)/drivers/misc/mediatek/connectivity/compat/include
ccflags-y += -include $(srctree)/drivers/misc/mediatek/connectivity/compat/include/mtk-bsp-compat.h

obj-$(CONFIG_MTK_WMT_BT) += btmtk_wmt.o
