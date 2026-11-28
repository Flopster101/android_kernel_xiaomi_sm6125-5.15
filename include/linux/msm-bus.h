/* SPDX-License-Identifier: GPL-2.0-only */
/* Minimal msm-bus API shim for the legacy msm_vidc driver. */
#ifndef _LINUX_MSM_BUS_H
#define _LINUX_MSM_BUS_H

#include <linux/types.h>
#include <linux/err.h>
#include <linux/compiler_types.h>

/* Bus client handle returned by msm_bus_scale_register(). */
#define MSM_BUS_CLIENT_INVALID		((void *)(-1))

void *msm_bus_scale_register(u32 master, u32 slave, const char *name,
			     bool active_only);
void msm_bus_scale_unregister(void *client);
int msm_bus_scale_update_bw(void *client, u64 ab, u64 ib);

#endif /* _LINUX_MSM_BUS_H */
