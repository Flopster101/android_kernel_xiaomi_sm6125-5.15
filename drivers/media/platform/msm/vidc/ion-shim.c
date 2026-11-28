// SPDX-License-Identifier: GPL-2.0-only
/* Legacy ion_alloc() over the qcom dma-heaps. */
#include <linux/dma-heap.h>
#include <linux/module.h>
#include <linux/msm_ion.h>
#include <linux/err.h>
#include <linux/slab.h>

struct dma_buf *ion_alloc(size_t len, unsigned int heap_id_mask,
			  unsigned int flags)
{
	struct dma_buf *dbuf;
	struct dma_heap *heap;
	const char *heap_name;

	if (heap_id_mask & ION_HEAP(ION_SYSTEM_HEAP_ID) &&
	    !(flags & ION_FLAG_SECURE))
		/* Firmware writes the queue headers, so the CPU must not cache. */
		heap_name = (flags & ION_FLAG_CACHED) ?
			"qcom,system" : "qcom,system-uncached";
	else if (flags & ION_FLAG_CP_NON_PIXEL)
		heap_name = "qcom,secure-non-pixel";
	else
		heap_name = "qcom,secure-pixel";

	heap = dma_heap_find(heap_name);
	if (!heap)
		return ERR_PTR(-ENOMEM);

	dbuf = dma_heap_buffer_alloc(heap, len, 0, 0);
	dma_heap_put(heap);
	if (IS_ERR(dbuf))
		return dbuf;

	return dbuf;
}
EXPORT_SYMBOL_GPL(ion_alloc);
