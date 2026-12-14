// SPDX-License-Identifier: GPL-2.0-only
#define pr_fmt(fmt)	"SMB5-LEGACY: %s: " fmt, __func__

#include <linux/pmic-voter.h>
#include <linux/power_supply.h>
#include <linux/slab.h>
#include "smb5-lib.h"
#include "smb5-iio.h"
#include "smb5-legacy-psy.h"

static const struct power_supply_desc *base_batt_desc;
static const struct power_supply_desc *base_usb_desc;

static int smb5_legacy_iio_get(struct smb_charger *chg, int chan, int *val)
{
	int rc = smb5_iio_get_prop(chg, chan, val);

	return rc < 0 ? rc : 0;
}

static int smb5_legacy_iio_set(struct smb_charger *chg, int chan, int val)
{
	return smb5_iio_set_prop(chg, chan, val);
}

/* Battery PSY legacy wrapper */
static enum power_supply_property smb5_legacy_batt_extra_props[] = {
	POWER_SUPPLY_PROP_INPUT_SUSPEND,
	POWER_SUPPLY_PROP_CHARGING_ENABLED,
	POWER_SUPPLY_PROP_BATTERY_CHARGING_ENABLED,
	POWER_SUPPLY_PROP_CHARGE_DONE,
	POWER_SUPPLY_PROP_INPUT_CURRENT_LIMITED,
	POWER_SUPPLY_PROP_RECHARGE_SOC,
	POWER_SUPPLY_PROP_FORCE_RECHARGE,
	POWER_SUPPLY_PROP_CHARGER_TEMP,
	POWER_SUPPLY_PROP_CHARGER_TEMP_MAX,
	POWER_SUPPLY_PROP_STEP_CHARGING_ENABLED,
	POWER_SUPPLY_PROP_SW_JEITA_ENABLED,
	POWER_SUPPLY_PROP_PARALLEL_DISABLE,
	POWER_SUPPLY_PROP_SET_SHIP_MODE,
	POWER_SUPPLY_PROP_DIE_HEALTH,
	POWER_SUPPLY_PROP_RERUN_AICL,
	POWER_SUPPLY_PROP_DP_DM,
	POWER_SUPPLY_PROP_FCC_STEPPER_ENABLE,
	POWER_SUPPLY_PROP_SYSTEM_TEMP_LEVEL,
};

static int smb5_legacy_batt_get_prop(struct power_supply *psy,
				     enum power_supply_property psp,
				     union power_supply_propval *pval)
{
	struct smb_charger *chg = power_supply_get_drvdata(psy);
	int rc = 0;

	switch (psp) {
	case POWER_SUPPLY_PROP_INPUT_SUSPEND:
		rc = smblib_get_prop_input_suspend(chg, pval);
		break;
	case POWER_SUPPLY_PROP_CHARGING_ENABLED:
	case POWER_SUPPLY_PROP_BATTERY_CHARGING_ENABLED:
		pval->intval = !get_effective_result(chg->chg_disable_votable);
		break;
	case POWER_SUPPLY_PROP_CHARGE_DONE:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_CHARGE_DONE, &pval->intval);
		break;
	case POWER_SUPPLY_PROP_INPUT_CURRENT_LIMITED:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_INPUT_CURRENT_LIMITED,
					 &pval->intval);
		break;
	case POWER_SUPPLY_PROP_RECHARGE_SOC:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_RECHARGE_SOC, &pval->intval);
		break;
	case POWER_SUPPLY_PROP_FORCE_RECHARGE:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_FORCE_RECHARGE, &pval->intval);
		break;
	case POWER_SUPPLY_PROP_CHARGER_TEMP:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_CHARGER_TEMP, &pval->intval);
		break;
	case POWER_SUPPLY_PROP_CHARGER_TEMP_MAX:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_CHARGER_TEMP_MAX,
					 &pval->intval);
		break;
	case POWER_SUPPLY_PROP_STEP_CHARGING_ENABLED:
		pval->intval = chg->step_chg_enabled;
		break;
	case POWER_SUPPLY_PROP_SW_JEITA_ENABLED:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_SW_JEITA_ENABLED,
					 &pval->intval);
		break;
	case POWER_SUPPLY_PROP_PARALLEL_DISABLE:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_PARALLEL_DISABLE,
					 &pval->intval);
		break;
	case POWER_SUPPLY_PROP_SET_SHIP_MODE:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_SET_SHIP_MODE, &pval->intval);
		break;
	case POWER_SUPPLY_PROP_DIE_HEALTH:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_DIE_HEALTH, &pval->intval);
		break;
	case POWER_SUPPLY_PROP_RERUN_AICL:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_RERUN_AICL, &pval->intval);
		break;
	case POWER_SUPPLY_PROP_DP_DM:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_DP_DM, &pval->intval);
		break;
	case POWER_SUPPLY_PROP_FCC_STEPPER_ENABLE:
		rc = smb5_legacy_iio_get(chg, PSY_IIO_FCC_STEPPER_ENABLE,
					 &pval->intval);
		break;
	case POWER_SUPPLY_PROP_SYSTEM_TEMP_LEVEL:
		rc = smblib_get_prop_system_temp_level(chg, pval);
		break;
	default:
		return base_batt_desc->get_property(psy, psp, pval);
	}

	if (rc < 0)
		return -ENODATA;

	return 0;
}

static int smb5_legacy_batt_set_prop(struct power_supply *psy,
				     enum power_supply_property psp,
				     const union power_supply_propval *val)
{
	struct smb_charger *chg = power_supply_get_drvdata(psy);

	switch (psp) {
	case POWER_SUPPLY_PROP_INPUT_SUSPEND:
		return smblib_set_prop_input_suspend(chg, val);
	case POWER_SUPPLY_PROP_CHARGING_ENABLED:
	case POWER_SUPPLY_PROP_BATTERY_CHARGING_ENABLED:
		return vote(chg->chg_disable_votable, USER_VOTER,
			    !val->intval, 0);
	case POWER_SUPPLY_PROP_INPUT_CURRENT_LIMITED:
		return smb5_legacy_iio_set(chg, PSY_IIO_INPUT_CURRENT_LIMITED,
					   val->intval);
	case POWER_SUPPLY_PROP_RECHARGE_SOC:
		return smb5_legacy_iio_set(chg, PSY_IIO_RECHARGE_SOC, val->intval);
	case POWER_SUPPLY_PROP_FORCE_RECHARGE:
		return smb5_legacy_iio_set(chg, PSY_IIO_FORCE_RECHARGE, val->intval);
	case POWER_SUPPLY_PROP_PARALLEL_DISABLE:
		return smb5_legacy_iio_set(chg, PSY_IIO_PARALLEL_DISABLE,
					   val->intval);
	case POWER_SUPPLY_PROP_SET_SHIP_MODE:
		return smb5_legacy_iio_set(chg, PSY_IIO_SET_SHIP_MODE, val->intval);
	case POWER_SUPPLY_PROP_DIE_HEALTH:
		return smb5_legacy_iio_set(chg, PSY_IIO_DIE_HEALTH, val->intval);
	case POWER_SUPPLY_PROP_RERUN_AICL:
		return smb5_legacy_iio_set(chg, PSY_IIO_RERUN_AICL, val->intval);
	case POWER_SUPPLY_PROP_DP_DM:
		return smb5_legacy_iio_set(chg, PSY_IIO_DP_DM, val->intval);
	case POWER_SUPPLY_PROP_FCC_STEPPER_ENABLE:
		return smb5_legacy_iio_set(chg, PSY_IIO_FCC_STEPPER_ENABLE,
					   val->intval);
	case POWER_SUPPLY_PROP_SYSTEM_TEMP_LEVEL:
		return smblib_set_prop_system_temp_level(chg, val);
	default:
		return base_batt_desc->set_property(psy, psp, val);
	}
}

static int smb5_legacy_batt_is_writeable(struct power_supply *psy,
					 enum power_supply_property psp)
{
	switch (psp) {
	case POWER_SUPPLY_PROP_INPUT_SUSPEND:
	case POWER_SUPPLY_PROP_CHARGING_ENABLED:
	case POWER_SUPPLY_PROP_BATTERY_CHARGING_ENABLED:
	case POWER_SUPPLY_PROP_INPUT_CURRENT_LIMITED:
	case POWER_SUPPLY_PROP_RECHARGE_SOC:
	case POWER_SUPPLY_PROP_FORCE_RECHARGE:
	case POWER_SUPPLY_PROP_PARALLEL_DISABLE:
	case POWER_SUPPLY_PROP_SET_SHIP_MODE:
	case POWER_SUPPLY_PROP_DIE_HEALTH:
	case POWER_SUPPLY_PROP_RERUN_AICL:
	case POWER_SUPPLY_PROP_DP_DM:
	case POWER_SUPPLY_PROP_FCC_STEPPER_ENABLE:
	case POWER_SUPPLY_PROP_SYSTEM_TEMP_LEVEL:
		return 1;
	default:
		return base_batt_desc->property_is_writeable(psy, psp);
	}
}

static struct power_supply_desc legacy_batt_desc;

const struct power_supply_desc *smb5_legacy_get_batt_psy_desc(
		const struct power_supply_desc *base)
{
	enum power_supply_property *props;
	size_t n = base->num_properties + ARRAY_SIZE(smb5_legacy_batt_extra_props);

	base_batt_desc = base;
	props = kmalloc_array(n, sizeof(*props), GFP_KERNEL);
	if (!props)
		return base;

	memcpy(props, base->properties, base->num_properties * sizeof(*props));
	memcpy(props + base->num_properties, smb5_legacy_batt_extra_props,
	       sizeof(smb5_legacy_batt_extra_props));

	legacy_batt_desc = *base;
	legacy_batt_desc.properties = props;
	legacy_batt_desc.num_properties = n;
	legacy_batt_desc.get_property = smb5_legacy_batt_get_prop;
	legacy_batt_desc.set_property = smb5_legacy_batt_set_prop;
	legacy_batt_desc.property_is_writeable = smb5_legacy_batt_is_writeable;

	return &legacy_batt_desc;
}

/* USB PSY legacy wrapper */
static enum power_supply_property smb5_legacy_usb_extra_props[] = {
	POWER_SUPPLY_PROP_REAL_TYPE,
	POWER_SUPPLY_PROP_TYPEC_MODE,
	POWER_SUPPLY_PROP_TYPEC_POWER_ROLE,
	POWER_SUPPLY_PROP_TYPEC_CC_ORIENTATION,
	POWER_SUPPLY_PROP_TYPEC_SRC_RP,
	POWER_SUPPLY_PROP_PD_ACTIVE,
	POWER_SUPPLY_PROP_PD_CURRENT_MAX,
	POWER_SUPPLY_PROP_PD_VOLTAGE_MAX,
	POWER_SUPPLY_PROP_PD_VOLTAGE_MIN,
	POWER_SUPPLY_PROP_INPUT_CURRENT_SETTLED,
	POWER_SUPPLY_PROP_INPUT_CURRENT_NOW,
	POWER_SUPPLY_PROP_BOOST_CURRENT,
	POWER_SUPPLY_PROP_PE_START,
	POWER_SUPPLY_PROP_CTM_CURRENT_MAX,
	POWER_SUPPLY_PROP_HW_CURRENT_MAX,
	POWER_SUPPLY_PROP_CONNECTOR_TYPE,
	POWER_SUPPLY_PROP_CONNECTOR_HEALTH,
	POWER_SUPPLY_PROP_VOLTAGE_MAX_LIMIT,
	POWER_SUPPLY_PROP_SMB_EN_MODE,
	POWER_SUPPLY_PROP_SMB_EN_REASON,
	POWER_SUPPLY_PROP_ADAPTER_CC_MODE,
	POWER_SUPPLY_PROP_MOISTURE_DETECTED,
	POWER_SUPPLY_PROP_HVDCP_OPTI_ALLOWED,
	POWER_SUPPLY_PROP_QC_OPTI_DISABLE,
	POWER_SUPPLY_PROP_VOLTAGE_VPH,
	POWER_SUPPLY_PROP_THERM_ICL_LIMIT,
	POWER_SUPPLY_PROP_SKIN_HEALTH,
	POWER_SUPPLY_PROP_APSD_RERUN,
	POWER_SUPPLY_PROP_APSD_TIMEOUT,
};

static struct smb_charger *usb_psy_to_chg(struct power_supply *psy)
{
	/*
	 * qpnp-smb5.c passes `struct smb5 *` as usb_psy drv_data, whose first
	 * member is `struct smb_charger chg`.
	 */
	return (struct smb_charger *)power_supply_get_drvdata(psy);
}

static int smb5_legacy_usb_get_prop(struct power_supply *psy,
				    enum power_supply_property psp,
				    union power_supply_propval *val)
{
	struct smb_charger *chg = usb_psy_to_chg(psy);
	int chan, rc;

	switch (psp) {
	case POWER_SUPPLY_PROP_INPUT_CURRENT_NOW:
		rc = smblib_get_prop_usb_current_now(chg, val);
		return rc < 0 ? -ENODATA : 0;
	case POWER_SUPPLY_PROP_BOOST_CURRENT:
		val->intval = chg->boost_current_ua;
		return 0;
	case POWER_SUPPLY_PROP_REAL_TYPE:
		chan = PSY_IIO_USB_REAL_TYPE;
		break;
	case POWER_SUPPLY_PROP_TYPEC_MODE:
		chan = PSY_IIO_TYPEC_MODE;
		break;
	case POWER_SUPPLY_PROP_TYPEC_POWER_ROLE:
		chan = PSY_IIO_TYPEC_POWER_ROLE;
		break;
	case POWER_SUPPLY_PROP_TYPEC_CC_ORIENTATION:
		chan = PSY_IIO_TYPEC_CC_ORIENTATION;
		break;
	case POWER_SUPPLY_PROP_TYPEC_SRC_RP:
		chan = PSY_IIO_TYPEC_SRC_RP;
		break;
	case POWER_SUPPLY_PROP_PD_ACTIVE:
		chan = PSY_IIO_PD_ACTIVE;
		break;
	case POWER_SUPPLY_PROP_PD_CURRENT_MAX:
		chan = PSY_IIO_PD_CURRENT_MAX;
		break;
	case POWER_SUPPLY_PROP_PD_VOLTAGE_MAX:
		chan = PSY_IIO_PD_VOLTAGE_MAX;
		break;
	case POWER_SUPPLY_PROP_PD_VOLTAGE_MIN:
		chan = PSY_IIO_PD_VOLTAGE_MIN;
		break;
	case POWER_SUPPLY_PROP_INPUT_CURRENT_SETTLED:
		chan = PSY_IIO_USB_INPUT_CURRENT_SETTLED;
		break;
	case POWER_SUPPLY_PROP_PE_START:
		chan = PSY_IIO_PE_START;
		break;
	case POWER_SUPPLY_PROP_CTM_CURRENT_MAX:
		chan = PSY_IIO_CTM_CURRENT_MAX;
		break;
	case POWER_SUPPLY_PROP_HW_CURRENT_MAX:
		chan = PSY_IIO_HW_CURRENT_MAX;
		break;
	case POWER_SUPPLY_PROP_CONNECTOR_TYPE:
		chan = PSY_IIO_CONNECTOR_TYPE;
		break;
	case POWER_SUPPLY_PROP_CONNECTOR_HEALTH:
		chan = PSY_IIO_CONNECTOR_HEALTH;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_MAX_LIMIT:
		chan = PSY_IIO_VOLTAGE_MAX_LIMIT;
		break;
	case POWER_SUPPLY_PROP_SMB_EN_MODE:
		chan = PSY_IIO_SMB_EN_MODE;
		break;
	case POWER_SUPPLY_PROP_SMB_EN_REASON:
		chan = PSY_IIO_SMB_EN_REASON;
		break;
	case POWER_SUPPLY_PROP_ADAPTER_CC_MODE:
		chan = PSY_IIO_ADAPTER_CC_MODE;
		break;
	case POWER_SUPPLY_PROP_MOISTURE_DETECTED:
		chan = PSY_IIO_MOISTURE_DETECTED;
		break;
	case POWER_SUPPLY_PROP_HVDCP_OPTI_ALLOWED:
		chan = PSY_IIO_HVDCP_OPTI_ALLOWED;
		break;
	case POWER_SUPPLY_PROP_QC_OPTI_DISABLE:
		chan = PSY_IIO_QC_OPTI_DISABLE;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_VPH:
		chan = PSY_IIO_VOLTAGE_VPH;
		break;
	case POWER_SUPPLY_PROP_THERM_ICL_LIMIT:
		chan = PSY_IIO_THERM_ICL_LIMIT;
		break;
	case POWER_SUPPLY_PROP_SKIN_HEALTH:
		chan = PSY_IIO_SKIN_HEALTH;
		break;
	case POWER_SUPPLY_PROP_APSD_RERUN:
		chan = PSY_IIO_APSD_RERUN;
		break;
	case POWER_SUPPLY_PROP_APSD_TIMEOUT:
		chan = PSY_IIO_APSD_TIMEOUT;
		break;
	default:
		return base_usb_desc->get_property(psy, psp, val);
	}

	rc = smb5_legacy_iio_get(chg, chan, &val->intval);
	return rc < 0 ? -ENODATA : 0;
}

static int smb5_legacy_usb_set_prop(struct power_supply *psy,
				    enum power_supply_property psp,
				    const union power_supply_propval *val)
{
	struct smb_charger *chg = usb_psy_to_chg(psy);
	int chan;

	switch (psp) {
	case POWER_SUPPLY_PROP_BOOST_CURRENT:
		chg->boost_current_ua = val->intval;
		return 0;
	case POWER_SUPPLY_PROP_PD_CURRENT_MAX:
		chan = PSY_IIO_PD_CURRENT_MAX;
		break;
	case POWER_SUPPLY_PROP_TYPEC_POWER_ROLE:
		chan = PSY_IIO_TYPEC_POWER_ROLE;
		break;
	case POWER_SUPPLY_PROP_TYPEC_SRC_RP:
		chan = PSY_IIO_TYPEC_SRC_RP;
		break;
	case POWER_SUPPLY_PROP_PD_ACTIVE:
		chan = PSY_IIO_PD_ACTIVE;
		break;
	case POWER_SUPPLY_PROP_CTM_CURRENT_MAX:
		chan = PSY_IIO_CTM_CURRENT_MAX;
		break;
	case POWER_SUPPLY_PROP_PD_VOLTAGE_MAX:
		chan = PSY_IIO_PD_VOLTAGE_MAX;
		break;
	case POWER_SUPPLY_PROP_PD_VOLTAGE_MIN:
		chan = PSY_IIO_PD_VOLTAGE_MIN;
		break;
	case POWER_SUPPLY_PROP_CONNECTOR_HEALTH:
		chan = PSY_IIO_CONNECTOR_HEALTH;
		break;
	case POWER_SUPPLY_PROP_THERM_ICL_LIMIT:
		chan = PSY_IIO_THERM_ICL_LIMIT;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_MAX_LIMIT:
		chan = PSY_IIO_VOLTAGE_MAX_LIMIT;
		break;
	case POWER_SUPPLY_PROP_ADAPTER_CC_MODE:
		chan = PSY_IIO_ADAPTER_CC_MODE;
		break;
	case POWER_SUPPLY_PROP_APSD_RERUN:
		chan = PSY_IIO_APSD_RERUN;
		break;
	default:
		return base_usb_desc->set_property(psy, psp, val);
	}

	return smb5_legacy_iio_set(chg, chan, val->intval);
}

static int smb5_legacy_usb_is_writeable(struct power_supply *psy,
					enum power_supply_property psp)
{
	switch (psp) {
	case POWER_SUPPLY_PROP_CTM_CURRENT_MAX:
	case POWER_SUPPLY_PROP_CONNECTOR_HEALTH:
	case POWER_SUPPLY_PROP_THERM_ICL_LIMIT:
	case POWER_SUPPLY_PROP_VOLTAGE_MAX_LIMIT:
	case POWER_SUPPLY_PROP_ADAPTER_CC_MODE:
	case POWER_SUPPLY_PROP_APSD_RERUN:
		return 1;
	default:
		return base_usb_desc->property_is_writeable(psy, psp);
	}
}

static struct power_supply_desc legacy_usb_desc;

const struct power_supply_desc *smb5_legacy_get_usb_psy_desc(
		const struct power_supply_desc *base)
{
	enum power_supply_property *props;
	size_t n = base->num_properties + ARRAY_SIZE(smb5_legacy_usb_extra_props);

	base_usb_desc = base;
	props = kmalloc_array(n, sizeof(*props), GFP_KERNEL);
	if (!props)
		return base;

	memcpy(props, base->properties, base->num_properties * sizeof(*props));
	memcpy(props + base->num_properties, smb5_legacy_usb_extra_props,
	       sizeof(smb5_legacy_usb_extra_props));

	legacy_usb_desc = *base;
	legacy_usb_desc.properties = props;
	legacy_usb_desc.num_properties = n;
	legacy_usb_desc.get_property = smb5_legacy_usb_get_prop;
	legacy_usb_desc.set_property = smb5_legacy_usb_set_prop;
	legacy_usb_desc.property_is_writeable = smb5_legacy_usb_is_writeable;

	return &legacy_usb_desc;
}

/* Main PSY registration */
static enum power_supply_property smb5_legacy_main_props[] = {
	POWER_SUPPLY_PROP_VOLTAGE_MAX,
	POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT_MAX,
	POWER_SUPPLY_PROP_TYPE,
	POWER_SUPPLY_PROP_INPUT_CURRENT_SETTLED,
	POWER_SUPPLY_PROP_INPUT_VOLTAGE_SETTLED,
	POWER_SUPPLY_PROP_FCC_DELTA,
	POWER_SUPPLY_PROP_CURRENT_MAX,
	POWER_SUPPLY_PROP_FLASH_ACTIVE,
	POWER_SUPPLY_PROP_FLASH_TRIGGER,
	POWER_SUPPLY_PROP_TOGGLE_STAT,
	POWER_SUPPLY_PROP_MAIN_FCC_MAX,
	POWER_SUPPLY_PROP_IRQ_STATUS,
	POWER_SUPPLY_PROP_FORCE_MAIN_FCC,
	POWER_SUPPLY_PROP_FORCE_MAIN_ICL,
	POWER_SUPPLY_PROP_COMP_CLAMP_LEVEL,
	POWER_SUPPLY_PROP_HEALTH,
	POWER_SUPPLY_PROP_TEMP_HOT,
};

static int smb5_legacy_main_get_prop(struct power_supply *psy,
				     enum power_supply_property psp,
				     union power_supply_propval *val)
{
	struct smb_charger *chg = power_supply_get_drvdata(psy);
	int chan, rc;

	switch (psp) {
	case POWER_SUPPLY_PROP_TYPE:
		val->intval = POWER_SUPPLY_TYPE_MAINS;
		return 0;
	case POWER_SUPPLY_PROP_VOLTAGE_MAX:
		chan = PSY_IIO_VOLTAGE_MAX;
		break;
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT_MAX:
		chan = PSY_IIO_CONSTANT_CHARGE_CURRENT_MAX;
		break;
	case POWER_SUPPLY_PROP_INPUT_CURRENT_SETTLED:
		chan = PSY_IIO_MAIN_INPUT_CURRENT_SETTLED;
		break;
	case POWER_SUPPLY_PROP_INPUT_VOLTAGE_SETTLED:
		chan = PSY_IIO_MAIN_INPUT_VOLTAGE_SETTLED;
		break;
	case POWER_SUPPLY_PROP_FCC_DELTA:
		chan = PSY_IIO_FCC_DELTA;
		break;
	case POWER_SUPPLY_PROP_CURRENT_MAX:
		chan = PSY_IIO_CURRENT_MAX;
		break;
	case POWER_SUPPLY_PROP_FLASH_ACTIVE:
		chan = PSY_IIO_FLASH_ACTIVE;
		break;
	case POWER_SUPPLY_PROP_FLASH_TRIGGER:
		chan = PSY_IIO_FLASH_TRIGGER;
		break;
	case POWER_SUPPLY_PROP_TOGGLE_STAT:
		chan = PSY_IIO_TOGGLE_STAT;
		break;
	case POWER_SUPPLY_PROP_MAIN_FCC_MAX:
		chan = PSY_IIO_MAIN_FCC_MAX;
		break;
	case POWER_SUPPLY_PROP_IRQ_STATUS:
		chan = PSY_IIO_IRQ_STATUS;
		break;
	case POWER_SUPPLY_PROP_FORCE_MAIN_FCC:
		chan = PSY_IIO_FORCE_MAIN_FCC;
		break;
	case POWER_SUPPLY_PROP_FORCE_MAIN_ICL:
		chan = PSY_IIO_FORCE_MAIN_ICL;
		break;
	case POWER_SUPPLY_PROP_COMP_CLAMP_LEVEL:
		chan = PSY_IIO_COMP_CLAMP_LEVEL;
		break;
	case POWER_SUPPLY_PROP_HEALTH:
		chan = PSY_IIO_HEALTH;
		break;
	case POWER_SUPPLY_PROP_TEMP_HOT:
		chan = PSY_IIO_HOT_TEMP;
		break;
	default:
		return -EINVAL;
	}

	rc = smb5_legacy_iio_get(chg, chan, &val->intval);
	return rc < 0 ? -ENODATA : 0;
}

static int smb5_legacy_main_set_prop(struct power_supply *psy,
				     enum power_supply_property psp,
				     const union power_supply_propval *val)
{
	struct smb_charger *chg = power_supply_get_drvdata(psy);
	int chan;

	switch (psp) {
	case POWER_SUPPLY_PROP_VOLTAGE_MAX:
		chan = PSY_IIO_VOLTAGE_MAX;
		break;
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT_MAX:
		chan = PSY_IIO_CONSTANT_CHARGE_CURRENT_MAX;
		break;
	case POWER_SUPPLY_PROP_CURRENT_MAX:
		chan = PSY_IIO_CURRENT_MAX;
		break;
	case POWER_SUPPLY_PROP_FLASH_ACTIVE:
		chan = PSY_IIO_FLASH_ACTIVE;
		break;
	case POWER_SUPPLY_PROP_TOGGLE_STAT:
		chan = PSY_IIO_TOGGLE_STAT;
		break;
	case POWER_SUPPLY_PROP_MAIN_FCC_MAX:
		chan = PSY_IIO_MAIN_FCC_MAX;
		break;
	case POWER_SUPPLY_PROP_FORCE_MAIN_FCC:
		chan = PSY_IIO_FORCE_MAIN_FCC;
		break;
	case POWER_SUPPLY_PROP_FORCE_MAIN_ICL:
		chan = PSY_IIO_FORCE_MAIN_ICL;
		break;
	case POWER_SUPPLY_PROP_COMP_CLAMP_LEVEL:
		chan = PSY_IIO_COMP_CLAMP_LEVEL;
		break;
	case POWER_SUPPLY_PROP_TEMP_HOT:
		chan = PSY_IIO_HOT_TEMP;
		break;
	default:
		return -EINVAL;
	}

	return smb5_legacy_iio_set(chg, chan, val->intval);
}

static int smb5_legacy_main_is_writeable(struct power_supply *psy,
					 enum power_supply_property psp)
{
	switch (psp) {
	case POWER_SUPPLY_PROP_VOLTAGE_MAX:
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT_MAX:
	case POWER_SUPPLY_PROP_CURRENT_MAX:
	case POWER_SUPPLY_PROP_FLASH_ACTIVE:
	case POWER_SUPPLY_PROP_TOGGLE_STAT:
	case POWER_SUPPLY_PROP_MAIN_FCC_MAX:
	case POWER_SUPPLY_PROP_FORCE_MAIN_FCC:
	case POWER_SUPPLY_PROP_FORCE_MAIN_ICL:
	case POWER_SUPPLY_PROP_COMP_CLAMP_LEVEL:
	case POWER_SUPPLY_PROP_TEMP_HOT:
		return 1;
	default:
		return 0;
	}
}

static const struct power_supply_desc smb5_legacy_main_psy_desc = {
	.name = "main",
	.type = POWER_SUPPLY_TYPE_MAINS,
	.properties = smb5_legacy_main_props,
	.num_properties = ARRAY_SIZE(smb5_legacy_main_props),
	.get_property = smb5_legacy_main_get_prop,
	.set_property = smb5_legacy_main_set_prop,
	.property_is_writeable = smb5_legacy_main_is_writeable,
};

int smb5_legacy_init_main_psy(struct smb_charger *chg)
{
	struct power_supply_config main_cfg = {};
	struct power_supply *main_psy;

	main_cfg.drv_data = chg;
	main_cfg.of_node = chg->dev->of_node;
	main_psy = devm_power_supply_register(chg->dev,
					      &smb5_legacy_main_psy_desc,
					      &main_cfg);
	if (IS_ERR(main_psy)) {
		pr_err("Couldn't register main power supply rc=%ld\n",
		       PTR_ERR(main_psy));
		return PTR_ERR(main_psy);
	}

	return 0;
}

/* Fallback BMS power_supply readers when QG IIO channels are not wired in DT */
static int bms_read_psp(enum power_supply_property psp, int *val)
{
	struct power_supply *bms_psy;
	union power_supply_propval pval = {0, };
	int rc;

	bms_psy = power_supply_get_by_name("bms");
	if (!bms_psy)
		return -EPROBE_DEFER;

	rc = power_supply_get_property(bms_psy, psp, &pval);
	power_supply_put(bms_psy);
	if (rc < 0)
		return rc;

	*val = pval.intval;
	return 0;
}

int smb5_legacy_get_prop_from_bms(struct smb_charger *chg,
				  int channel, int *val)
{
	enum power_supply_property psp;

	switch (channel) {
	case SMB5_QG_CAPACITY:
		psp = POWER_SUPPLY_PROP_CAPACITY;
		break;
	case SMB5_QG_CURRENT_NOW:
		psp = POWER_SUPPLY_PROP_CURRENT_NOW;
		break;
	case SMB5_QG_VOLTAGE_NOW:
		psp = POWER_SUPPLY_PROP_VOLTAGE_NOW;
		break;
	case SMB5_QG_TEMP:
		psp = POWER_SUPPLY_PROP_TEMP;
		break;
	case SMB5_QG_CHARGE_COUNTER:
		psp = POWER_SUPPLY_PROP_CHARGE_COUNTER;
		break;
	case SMB5_QG_CYCLE_COUNT:
		psp = POWER_SUPPLY_PROP_CYCLE_COUNT;
		break;
	case SMB5_QG_CHARGE_FULL:
		psp = POWER_SUPPLY_PROP_CHARGE_FULL;
		break;
	case SMB5_QG_CHARGE_FULL_DESIGN:
		psp = POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN;
		break;
	case SMB5_QG_TIME_TO_FULL_NOW:
		psp = POWER_SUPPLY_PROP_TIME_TO_FULL_NOW;
		break;
	case SMB5_QG_VOLTAGE_MAX:
		psp = POWER_SUPPLY_PROP_VOLTAGE_MAX;
		break;
	case SMB5_QG_RESISTANCE_ID:
		psp = POWER_SUPPLY_PROP_RESISTANCE_ID;
		break;
	case SMB5_QG_DEBUG_BATTERY:
		psp = POWER_SUPPLY_PROP_DEBUG_BATTERY;
		break;
	case SMB5_QG_CC_SOC:
		psp = POWER_SUPPLY_PROP_CC_SOC;
		break;
	case SMB5_QG_REAL_CAPACITY:
		psp = POWER_SUPPLY_PROP_REAL_CAPACITY;
		break;
	default:
		return -EINVAL;
	}

	return bms_read_psp(psp, val);
}

int smb5_legacy_step_chg_get_qg_prop(int iio_chan, int *val)
{
	enum power_supply_property psp;

	switch (iio_chan) {
	case STEP_QG_RESISTANCE_ID:
		psp = POWER_SUPPLY_PROP_RESISTANCE_ID;
		break;
	case STEP_QG_VOLTAGE_NOW:
		psp = POWER_SUPPLY_PROP_VOLTAGE_NOW;
		break;
	case STEP_QG_TEMP:
		psp = POWER_SUPPLY_PROP_TEMP;
		break;
	case STEP_QG_CAPACITY:
		psp = POWER_SUPPLY_PROP_CAPACITY;
		break;
	case STEP_QG_VOLTAGE_OCV:
		psp = POWER_SUPPLY_PROP_VOLTAGE_OCV;
		break;
	case STEP_QG_VOLTAGE_AVG:
		psp = POWER_SUPPLY_PROP_VOLTAGE_AVG;
		break;
	default:
		return -EINVAL;
	}

	return bms_read_psp(psp, val);
}
