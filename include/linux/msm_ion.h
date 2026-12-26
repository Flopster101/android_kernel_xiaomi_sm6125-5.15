/* SPDX-License-Identifier: GPL-2.0-only */
/* ION names for the legacy msm_vidc driver. */
#ifndef _LINUX_MSM_ION_H
#define _LINUX_MSM_ION_H

#include <uapi/linux/msm_ion.h>

/* Only the vidc buffer allocator still passes this flag. */
#ifndef ION_FLAG_CACHED
#define ION_FLAG_CACHED			ION_BIT(0)
#endif

#endif /* _LINUX_MSM_ION_H */
