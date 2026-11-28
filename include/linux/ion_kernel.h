/* SPDX-License-Identifier: GPL-2.0-only */
/* Legacy ion_alloc() shim over the dma-heap API for msm_vidc. */
#ifndef _ION_KERNEL_H
#define _ION_KERNEL_H

#include <linux/dma-buf.h>

struct dma_buf *ion_alloc(size_t len, unsigned int heap_id_mask,
			  unsigned int flags);

#endif /* _ION_KERNEL_H */
