/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef __QG_LEGACY_PSY_H
#define __QG_LEGACY_PSY_H

#include <linux/power_supply.h>
#include "qg-core.h"
#include "qg-util.h"

int qg_iio_read_prop(struct qpnp_qg *chip, int channel, int *val);
int qg_iio_write_prop(struct qpnp_qg *chip, int channel, int val);
const char *qg_get_battery_type(struct qpnp_qg *chip);

#ifdef CONFIG_QCOM_PSY_LEGACY_ABI
const struct power_supply_desc *qg_legacy_get_psy_desc(void);
int qg_legacy_read_batt_iio_chan(struct qpnp_qg *chip,
				 enum qg_ext_iio_channels chan, int *val);
int qg_legacy_write_batt_iio_chan(struct qpnp_qg *chip,
				  enum qg_ext_iio_channels chan, int val);
#else
static inline const struct power_supply_desc *qg_legacy_get_psy_desc(void)
{
	return NULL;
}

static inline int qg_legacy_read_batt_iio_chan(struct qpnp_qg *chip,
					       enum qg_ext_iio_channels chan,
					       int *val)
{
	return -EINVAL;
}

static inline int qg_legacy_write_batt_iio_chan(struct qpnp_qg *chip,
						enum qg_ext_iio_channels chan,
						int val)
{
	return -EINVAL;
}
#endif

#endif /* __QG_LEGACY_PSY_H */
