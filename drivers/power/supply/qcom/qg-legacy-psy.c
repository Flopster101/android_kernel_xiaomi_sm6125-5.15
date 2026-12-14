// SPDX-License-Identifier: GPL-2.0-only
#define pr_fmt(fmt)	"QG-LEGACY: %s: " fmt, __func__

#include <linux/interrupt.h>
#include <linux/power_supply.h>
#include <linux/qg.h>
#include <dt-bindings/iio/qti_power_supply_iio.h>
#include "fg-alg.h"
#include "qg-sdam.h"
#include "qg-core.h"
#include "qg-iio.h"
#include "qg-util.h"
#include "qg-legacy-psy.h"

static enum power_supply_property qg_legacy_psy_props[] = {
	POWER_SUPPLY_PROP_CAPACITY,
	POWER_SUPPLY_PROP_CAPACITY_RAW,
	POWER_SUPPLY_PROP_REAL_CAPACITY,
	POWER_SUPPLY_PROP_TEMP,
	POWER_SUPPLY_PROP_VOLTAGE_NOW,
	POWER_SUPPLY_PROP_VOLTAGE_OCV,
	POWER_SUPPLY_PROP_CURRENT_NOW,
	POWER_SUPPLY_PROP_CHARGE_COUNTER,
	POWER_SUPPLY_PROP_RESISTANCE,
	POWER_SUPPLY_PROP_RESISTANCE_ID,
	POWER_SUPPLY_PROP_RESISTANCE_NOW,
	POWER_SUPPLY_PROP_SOC_REPORTING_READY,
	POWER_SUPPLY_PROP_RESISTANCE_CAPACITIVE,
	POWER_SUPPLY_PROP_DEBUG_BATTERY,
	POWER_SUPPLY_PROP_BATTERY_TYPE,
	POWER_SUPPLY_PROP_VOLTAGE_MIN,
	POWER_SUPPLY_PROP_VOLTAGE_MAX,
	POWER_SUPPLY_PROP_BATT_FULL_CURRENT,
	POWER_SUPPLY_PROP_BATT_PROFILE_VERSION,
	POWER_SUPPLY_PROP_CYCLE_COUNT,
	POWER_SUPPLY_PROP_CYCLE_COUNTS,
	POWER_SUPPLY_PROP_CHARGE_FULL,
	POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN,
	POWER_SUPPLY_PROP_CHARGE_NOW_RAW,
	POWER_SUPPLY_PROP_TIME_TO_FULL_AVG,
	POWER_SUPPLY_PROP_TIME_TO_FULL_NOW,
	POWER_SUPPLY_PROP_TIME_TO_EMPTY_AVG,
	POWER_SUPPLY_PROP_ESR_ACTUAL,
	POWER_SUPPLY_PROP_ESR_NOMINAL,
	POWER_SUPPLY_PROP_SOH,
	POWER_SUPPLY_PROP_FG_RESET,
	POWER_SUPPLY_PROP_CC_SOC,
	POWER_SUPPLY_PROP_VOLTAGE_AVG,
	POWER_SUPPLY_PROP_CURRENT_AVG,
	POWER_SUPPLY_PROP_POWER_AVG,
	POWER_SUPPLY_PROP_POWER_NOW,
	POWER_SUPPLY_PROP_SCALE_MODE_EN,
	POWER_SUPPLY_PROP_BATT_AGE_LEVEL,
	POWER_SUPPLY_PROP_TYPE,
};

static int qg_legacy_psy_get_property(struct power_supply *psy,
				      enum power_supply_property psp,
				      union power_supply_propval *pval)
{
	struct qpnp_qg *chip = power_supply_get_drvdata(psy);
	int chan, rc;

	switch (psp) {
	case POWER_SUPPLY_PROP_TYPE:
		pval->intval = POWER_SUPPLY_TYPE_MAINS;
		return 0;
	case POWER_SUPPLY_PROP_RESISTANCE_NOW:
		pval->intval = chip->esr_last;
		return 0;
	case POWER_SUPPLY_PROP_BATTERY_TYPE:
		pval->strval = qg_get_battery_type(chip);
		return 0;
	case POWER_SUPPLY_PROP_CYCLE_COUNTS:
		rc = get_cycle_counts(chip->counter, &pval->strval);
		if (rc < 0)
			pval->strval = NULL;
		return rc;
	case POWER_SUPPLY_PROP_CHARGE_NOW_RAW:
		chan = PSY_IIO_CHARGE_FULL_DESIGN;
		break;
	case POWER_SUPPLY_PROP_CAPACITY:
		chan = PSY_IIO_CAPACITY;
		break;
	case POWER_SUPPLY_PROP_CAPACITY_RAW:
		chan = PSY_IIO_CAPACITY_RAW;
		break;
	case POWER_SUPPLY_PROP_REAL_CAPACITY:
		chan = PSY_IIO_REAL_CAPACITY;
		break;
	case POWER_SUPPLY_PROP_TEMP:
		chan = PSY_IIO_TEMP;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_NOW:
		chan = PSY_IIO_VOLTAGE_NOW;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_OCV:
		chan = PSY_IIO_VOLTAGE_OCV;
		break;
	case POWER_SUPPLY_PROP_CURRENT_NOW:
		chan = PSY_IIO_CURRENT_NOW;
		break;
	case POWER_SUPPLY_PROP_CHARGE_COUNTER:
		chan = PSY_IIO_CHARGE_COUNTER;
		break;
	case POWER_SUPPLY_PROP_RESISTANCE:
		chan = PSY_IIO_RESISTANCE;
		break;
	case POWER_SUPPLY_PROP_RESISTANCE_ID:
		chan = PSY_IIO_RESISTANCE_ID;
		break;
	case POWER_SUPPLY_PROP_SOC_REPORTING_READY:
		chan = PSY_IIO_SOC_REPORTING_READY;
		break;
	case POWER_SUPPLY_PROP_RESISTANCE_CAPACITIVE:
		chan = PSY_IIO_RESISTANCE_CAPACITIVE;
		break;
	case POWER_SUPPLY_PROP_DEBUG_BATTERY:
		chan = PSY_IIO_DEBUG_BATTERY;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_MIN:
		chan = PSY_IIO_VOLTAGE_MIN;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_MAX:
		chan = PSY_IIO_VOLTAGE_MAX;
		break;
	case POWER_SUPPLY_PROP_BATT_FULL_CURRENT:
		chan = PSY_IIO_BATT_FULL_CURRENT;
		break;
	case POWER_SUPPLY_PROP_BATT_PROFILE_VERSION:
		chan = PSY_IIO_BATT_PROFILE_VERSION;
		break;
	case POWER_SUPPLY_PROP_CYCLE_COUNT:
		chan = PSY_IIO_CYCLE_COUNT;
		break;
	case POWER_SUPPLY_PROP_CHARGE_FULL:
		chan = PSY_IIO_CHARGE_FULL;
		break;
	case POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN:
		chan = PSY_IIO_CHARGE_FULL_DESIGN;
		break;
	case POWER_SUPPLY_PROP_TIME_TO_FULL_AVG:
		chan = PSY_IIO_TIME_TO_FULL_AVG;
		break;
	case POWER_SUPPLY_PROP_TIME_TO_FULL_NOW:
		chan = PSY_IIO_TIME_TO_FULL_NOW;
		break;
	case POWER_SUPPLY_PROP_TIME_TO_EMPTY_AVG:
		chan = PSY_IIO_TIME_TO_EMPTY_AVG;
		break;
	case POWER_SUPPLY_PROP_ESR_ACTUAL:
		chan = PSY_IIO_ESR_ACTUAL;
		break;
	case POWER_SUPPLY_PROP_ESR_NOMINAL:
		chan = PSY_IIO_ESR_NOMINAL;
		break;
	case POWER_SUPPLY_PROP_SOH:
		chan = PSY_IIO_SOH;
		break;
	case POWER_SUPPLY_PROP_FG_RESET:
		chan = PSY_IIO_FG_RESET;
		break;
	case POWER_SUPPLY_PROP_CC_SOC:
		chan = PSY_IIO_CC_SOC;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_AVG:
		chan = PSY_IIO_VOLTAGE_AVG;
		break;
	case POWER_SUPPLY_PROP_CURRENT_AVG:
		chan = PSY_IIO_CURRENT_AVG;
		break;
	case POWER_SUPPLY_PROP_POWER_AVG:
		chan = PSY_IIO_POWER_AVG;
		break;
	case POWER_SUPPLY_PROP_POWER_NOW:
		chan = PSY_IIO_POWER_NOW;
		break;
	case POWER_SUPPLY_PROP_SCALE_MODE_EN:
		chan = PSY_IIO_SCALE_MODE_EN;
		break;
	case POWER_SUPPLY_PROP_BATT_AGE_LEVEL:
		chan = PSY_IIO_BATT_AGE_LEVEL;
		break;
	default:
		return -EINVAL;
	}

	return qg_iio_read_prop(chip, chan, &pval->intval);
}

static int qg_legacy_psy_set_property(struct power_supply *psy,
				      enum power_supply_property psp,
				      const union power_supply_propval *pval)
{
	struct qpnp_qg *chip = power_supply_get_drvdata(psy);
	int chan;

	switch (psp) {
	case POWER_SUPPLY_PROP_CHARGE_FULL:
		chan = PSY_IIO_CHARGE_FULL;
		break;
	case POWER_SUPPLY_PROP_SOH:
		chan = PSY_IIO_SOH;
		break;
	case POWER_SUPPLY_PROP_ESR_ACTUAL:
		chan = PSY_IIO_ESR_ACTUAL;
		break;
	case POWER_SUPPLY_PROP_ESR_NOMINAL:
		chan = PSY_IIO_ESR_NOMINAL;
		break;
	case POWER_SUPPLY_PROP_FG_RESET:
		chan = PSY_IIO_FG_RESET;
		break;
	case POWER_SUPPLY_PROP_BATT_AGE_LEVEL:
		chan = PSY_IIO_BATT_AGE_LEVEL;
		break;
	default:
		return -EINVAL;
	}

	return qg_iio_write_prop(chip, chan, pval->intval);
}

static int qg_legacy_psy_is_writeable(struct power_supply *psy,
				      enum power_supply_property psp)
{
	switch (psp) {
	case POWER_SUPPLY_PROP_CHARGE_FULL:
	case POWER_SUPPLY_PROP_SOH:
	case POWER_SUPPLY_PROP_ESR_ACTUAL:
	case POWER_SUPPLY_PROP_ESR_NOMINAL:
	case POWER_SUPPLY_PROP_FG_RESET:
	case POWER_SUPPLY_PROP_BATT_AGE_LEVEL:
		return 1;
	default:
		return 0;
	}
}

static const struct power_supply_desc qg_legacy_psy_desc = {
	.name = "bms",
	.type = POWER_SUPPLY_TYPE_MAINS,
	.properties = qg_legacy_psy_props,
	.num_properties = ARRAY_SIZE(qg_legacy_psy_props),
	.get_property = qg_legacy_psy_get_property,
	.set_property = qg_legacy_psy_set_property,
	.property_is_writeable = qg_legacy_psy_is_writeable,
};

const struct power_supply_desc *qg_legacy_get_psy_desc(void)
{
	return &qg_legacy_psy_desc;
}

static int qg_ext_chan_to_batt_psp(enum qg_ext_iio_channels chan,
				   enum power_supply_property *psp)
{
	switch (chan) {
	case INPUT_CURRENT_LIMITED:
		*psp = POWER_SUPPLY_PROP_INPUT_CURRENT_LIMITED;
		return 0;
	case RECHARGE_SOC:
		*psp = POWER_SUPPLY_PROP_RECHARGE_SOC;
		return 0;
	case FORCE_RECHARGE:
		*psp = POWER_SUPPLY_PROP_FORCE_RECHARGE;
		return 0;
	case CHARGE_DONE:
		*psp = POWER_SUPPLY_PROP_CHARGE_DONE;
		return 0;
	default:
		return -EINVAL;
	}
}

int qg_legacy_read_batt_iio_chan(struct qpnp_qg *chip,
				 enum qg_ext_iio_channels chan, int *val)
{
	enum power_supply_property psp;
	union power_supply_propval prop = {0, };
	int rc;

	if (!chip->batt_psy) {
		chip->batt_psy = power_supply_get_by_name("battery");
		if (!chip->batt_psy)
			return -ENODEV;
	}

	rc = qg_ext_chan_to_batt_psp(chan, &psp);
	if (rc < 0)
		return rc;

	rc = power_supply_get_property(chip->batt_psy, psp, &prop);
	if (rc < 0)
		return rc;

	*val = prop.intval;
	return 0;
}

int qg_legacy_write_batt_iio_chan(struct qpnp_qg *chip,
				  enum qg_ext_iio_channels chan, int val)
{
	enum power_supply_property psp;
	union power_supply_propval prop = { .intval = val };
	int rc;

	if (!chip->batt_psy) {
		chip->batt_psy = power_supply_get_by_name("battery");
		if (!chip->batt_psy)
			return -ENODEV;
	}

	rc = qg_ext_chan_to_batt_psp(chan, &psp);
	if (rc < 0)
		return rc;

	return power_supply_set_property(chip->batt_psy, psp, &prop);
}
