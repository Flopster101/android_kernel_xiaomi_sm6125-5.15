/* SPDX-License-Identifier: GPL-2.0-only */
/* Legacy ION heap ids and flags used by msm_vidc. */
#ifndef _LINUX_MSM_ION_H
#define _LINUX_MSM_ION_H

#define ION_BIT(nr)			(1UL << (nr))

enum ion_heap_ids {
	INVALID_HEAP_ID			= -1,
	ION_CP_MM_HEAP_ID		= 8,
	ION_SECURE_HEAP_ID		= 9,
	ION_ADSP_HEAP_ID			= 22,
	ION_SYSTEM_HEAP_ID		= 25,
	ION_HEAP_ID_RESERVED		= 31,
};

#define ION_FLAG_CP_BITSTREAM		ION_BIT(18)
#define ION_FLAG_CP_PIXEL		ION_BIT(19)
#define ION_FLAG_CP_NON_PIXEL		ION_BIT(20)
#define ION_FLAG_SECURE			ION_BIT(ION_HEAP_ID_RESERVED)
#define ION_FLAG_CACHED			ION_BIT(0)

#define ION_HEAP(bit)			(1 << (bit))

#endif /* _LINUX_MSM_ION_H */
