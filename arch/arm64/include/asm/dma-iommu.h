/* SPDX-License-Identifier: GPL-2.0-only */
/* Legacy arm_iommu_* shim; the real attach happens via DT iommus. */
#ifndef ASMARM_DMA_IOMMU_H
#define ASMARM_DMA_IOMMU_H

#include <linux/slab.h>
#include <linux/err.h>
#include <linux/iommu.h>
#include <linux/device.h>

struct dma_iommu_mapping {
	struct iommu_domain *domain;
	dma_addr_t base;
	size_t size;
};

static inline struct dma_iommu_mapping *
arm_iommu_create_mapping(struct bus_type *bus, dma_addr_t base, size_t size)
{
	struct dma_iommu_mapping *mapping;

	mapping = kzalloc(sizeof(*mapping), GFP_KERNEL);
	if (!mapping)
		return ERR_PTR(-ENOMEM);
	mapping->domain = NULL;
	mapping->base = base;
	mapping->size = size;
	return mapping;
}

static inline void arm_iommu_release_mapping(struct dma_iommu_mapping *mapping)
{
	kfree(mapping);
}

static inline int arm_iommu_attach_device(struct device *dev,
					  struct dma_iommu_mapping *mapping)
{
	return 0;
}

static inline void arm_iommu_detach_device(struct device *dev)
{
}

#endif /* ASMARM_DMA_IOMMU_H */
