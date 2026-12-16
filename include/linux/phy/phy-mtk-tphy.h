/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __PHY_MTK_TPHY_H
#define __PHY_MTK_TPHY_H

#include <linux/errno.h>
#include <linux/kconfig.h>

struct phy;

#if IS_REACHABLE(CONFIG_PHY_MTK_TPHY)
/**
 * mtk_tphy_dp_dm_shorted() - Check for a USB charger that shorts D+ and D-
 * @phy: reference to a USB2 phy of the T-PHY, initialized and clocked
 *
 * To be used in device mode with the D+ pull-up enabled. The lines are only
 * driven when they can not belong to a USB host. Sleeps for up to 200 ms.
 *
 * Return: 1 if the lines are shorted, 0 if not, or a negative error code.
 */
int mtk_tphy_dp_dm_shorted(struct phy *phy);
#else
static inline int mtk_tphy_dp_dm_shorted(struct phy *phy)
{
	return -EOPNOTSUPP;
}
#endif

#endif
