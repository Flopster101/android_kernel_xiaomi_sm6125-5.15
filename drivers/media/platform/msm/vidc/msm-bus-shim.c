// SPDX-License-Identifier: GPL-2.0-only
/* No-op msm-bus shim. */
#include <linux/msm-bus.h>
#include <linux/module.h>
#include <linux/types.h>

void *msm_bus_scale_register(u32 master, u32 slave, const char *name,
			     bool active_only)
{
	/* Non-NULL, non-ERR token so IS_ERR_OR_NULL() checks pass. */
	return (void *)0x1;
}
EXPORT_SYMBOL_GPL(msm_bus_scale_register);

void msm_bus_scale_unregister(void *client)
{
}
EXPORT_SYMBOL_GPL(msm_bus_scale_unregister);

int msm_bus_scale_update_bw(void *client, u64 ab, u64 ib)
{
	return 0;
}
EXPORT_SYMBOL_GPL(msm_bus_scale_update_bw);
