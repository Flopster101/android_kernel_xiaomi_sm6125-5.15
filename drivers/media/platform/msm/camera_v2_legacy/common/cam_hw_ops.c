/* Copyright (c) 2015-2016, 2018, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#define pr_fmt(fmt) "CAM-AHB %s:%d " fmt, __func__, __LINE__
#define TRUE   1
#include <linux/module.h>
#include <linux/interconnect.h>
#include <linux/of_platform.h>
#include <linux/pm_opp.h>
#include <linux/regulator/rpm-smd-regulator.h>
#include "cam_hw_ops.h"

#ifdef CONFIG_CAM_AHB_DBG
#define CDBG(fmt, args...) pr_err(fmt, ##args)
#else
#define CDBG(fmt, args...) pr_debug(fmt, ##args)
#endif

struct cam_ahb_client {
	enum cam_ahb_clk_vote vote;
};

struct cam_ahb_client_data {
	struct icc_path *path;
	u32 ahb_clk_state;
	u32 votes[CAM_AHB_TURBO_VOTE + 1];
	u32 probe_done;
	struct cam_ahb_client clients[CAM_AHB_CLIENT_MAX];
	struct mutex lock;
};

static struct cam_ahb_client_data data;

int cam_ahb_clk_init(struct platform_device *pdev)
{
	static const char *const names[] = { "suspend", "svs", "nominal", "turbo" };
	struct device_node *node = pdev->dev.of_node;
	struct icc_path *path;
	u32 votes[ARRAY_SIZE(names)];
	int index, i, rc;

	for (i = 0; i < ARRAY_SIZE(names); i++) {
		index = of_property_match_string(node, "bus-vectors", names[i]);
		if (index < 0)
			return index;
		rc = of_property_read_u32_index(node,
			"qcom,bus-votes", index, &votes[i]);
		if (rc)
			return rc;
	}
	path = devm_of_icc_get(&pdev->dev, "config");
	if (IS_ERR(path))
		return PTR_ERR(path);
	if (!path)
		return -ENODEV;

	rc = icc_set_bw(path, 0,
			DIV_ROUND_UP(votes[CAM_AHB_SUSPEND_VOTE], 1000U));
	if (rc)
		return rc;
	memcpy(data.votes, votes, sizeof(votes));
	data.path = path;
	data.ahb_clk_state = CAM_AHB_SUSPEND_VOTE;
	mutex_init(&data.lock);
	data.probe_done = TRUE;
	return 0;
}
EXPORT_SYMBOL(cam_ahb_clk_init);

static int cam_consolidate_ahb_vote(enum cam_ahb_clk_client id,
	enum cam_ahb_clk_vote vote)
{
	enum cam_ahb_clk_vote previous;
	u32 max_vote = 0;
	int i, rc = 0;

	if (vote > CAM_AHB_TURBO_VOTE)
		return -EINVAL;
	mutex_lock(&data.lock);
	previous = data.clients[id].vote;
	data.clients[id].vote = vote;
	for (i = 0; i < CAM_AHB_CLIENT_MAX; i++)
		max_vote = max_t(u32, max_vote, data.clients[i].vote);
	if (max_vote != data.ahb_clk_state) {
		rc = icc_set_bw(data.path, 0,
			       DIV_ROUND_UP(data.votes[max_vote], 1000U));
		if (rc)
			data.clients[id].vote = previous;
		else
			data.ahb_clk_state = max_vote;
	}
	mutex_unlock(&data.lock);
	return rc;
}

static int cam_ahb_get_voltage_level(unsigned int corner)
{
	switch (corner) {
	case RPM_REGULATOR_CORNER_NONE:
		return CAM_AHB_SUSPEND_VOTE;

	case RPM_REGULATOR_CORNER_SVS_KRAIT:
	case RPM_REGULATOR_CORNER_SVS_SOC:
		return CAM_AHB_SVS_VOTE;

	case RPM_REGULATOR_CORNER_NORMAL:
		return CAM_AHB_NOMINAL_VOTE;

	case RPM_REGULATOR_CORNER_SUPER_TURBO:
		return CAM_AHB_TURBO_VOTE;

	case RPM_REGULATOR_CORNER_TURBO:
	case RPM_REGULATOR_CORNER_RETENTION:
	default:
		return -EINVAL;
	}
}

int cam_config_ahb_clk(struct device *dev, unsigned long freq,
	enum cam_ahb_clk_client id, enum cam_ahb_clk_vote vote)
{
	struct dev_pm_opp *opp;
	unsigned int corner;
	enum cam_ahb_clk_vote dyn_vote = vote;
	int rc = -EINVAL;

	if (id >= CAM_AHB_CLIENT_MAX) {
		pr_err("err: invalid argument\n");
		return -EINVAL;
	}

	if (data.probe_done != TRUE) {
		pr_err("ahb init is not done yet\n");
		return -EINVAL;
	}

	CDBG("dbg: id :%u, vote : 0x%x\n", id, vote);
	switch (dyn_vote) {
	case CAM_AHB_SUSPEND_VOTE:
	case CAM_AHB_SVS_VOTE:
	case CAM_AHB_NOMINAL_VOTE:
	case CAM_AHB_TURBO_VOTE:
		break;
	case CAM_AHB_DYNAMIC_VOTE:
		if (!dev) {
			pr_err("device is NULL\n");
			return -EINVAL;
		}
		opp = dev_pm_opp_find_freq_exact(dev, freq, true);
		if (IS_ERR(opp)) {
			pr_err("Error on OPP freq :%ld\n", freq);
			return -EINVAL;
		}
		corner = dev_pm_opp_get_voltage(opp);
		if (corner == 0) {
			pr_err("Bad voltage corner for OPP freq :%ld\n", freq);
			return -EINVAL;
		}
		dyn_vote = cam_ahb_get_voltage_level(corner);
		if (dyn_vote < 0) {
			pr_err("Bad vote requested\n");
			return -EINVAL;
		}
		break;
	default:
		pr_err("err: invalid vote argument\n");
		return -EINVAL;
	}

	rc = cam_consolidate_ahb_vote(id, dyn_vote);
	if (rc < 0) {
		pr_err("%s: failed to vote for AHB\n", __func__);
		goto end;
	}

end:
	return rc;
}
EXPORT_SYMBOL(cam_config_ahb_clk);
