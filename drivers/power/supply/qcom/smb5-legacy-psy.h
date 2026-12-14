/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef __SMB5_LEGACY_PSY_H
#define __SMB5_LEGACY_PSY_H

#include <linux/power_supply.h>
#include "smb5-lib.h"

#ifdef CONFIG_QCOM_PSY_LEGACY_ABI
const struct power_supply_desc *smb5_legacy_get_batt_psy_desc(
		const struct power_supply_desc *base);
const struct power_supply_desc *smb5_legacy_get_usb_psy_desc(
		const struct power_supply_desc *base);
int smb5_legacy_init_main_psy(struct smb_charger *chg);
int smb5_legacy_get_prop_from_bms(struct smb_charger *chg,
				  int channel, int *val);
int smb5_legacy_step_chg_get_qg_prop(int iio_chan, int *val);
#else
static inline const struct power_supply_desc *smb5_legacy_get_batt_psy_desc(
		const struct power_supply_desc *base)
{
	return base;
}

static inline const struct power_supply_desc *smb5_legacy_get_usb_psy_desc(
		const struct power_supply_desc *base)
{
	return base;
}

static inline int smb5_legacy_init_main_psy(struct smb_charger *chg)
{
	return 0;
}

static inline int smb5_legacy_get_prop_from_bms(struct smb_charger *chg,
						int channel, int *val)
{
	return -ENODEV;
}

static inline int smb5_legacy_step_chg_get_qg_prop(int iio_chan, int *val)
{
	return -ENODEV;
}
#endif

#endif /* __SMB5_LEGACY_PSY_H */
