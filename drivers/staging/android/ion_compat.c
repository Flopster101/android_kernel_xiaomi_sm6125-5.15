// SPDX-License-Identifier: GPL-2.0
/*
 * /dev/ion compatibility layer backed by DMA-BUF heaps.
 */

#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <linux/err.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/ion.h>
#include <linux/miscdevice.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/msm_ion.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#define ION_COMPAT_NO_ALT_ID	32

struct ion_compat_heap_desc {
	u32 heap_id;
	u32 alt_heap_id;
	u32 type;
	const char *ion_name;
	const char *dma_heap_cached;
	const char *dma_heap_uncached;
	const char *dma_heap_fallback;
};

/* Ordered so specialized heaps take precedence over system fallback masks. */
static const struct ion_compat_heap_desc ion_compat_heaps[] = {
	{
		.heap_id = 27,
		.alt_heap_id = 7,
		.type = ION_HEAP_TYPE_DMA,
		.ion_name = "qseecom",
		.dma_heap_cached = "qcom,qseecom",
	},
	{
		.heap_id = 19,
		.alt_heap_id = 1,
		.type = ION_HEAP_TYPE_DMA,
		.ion_name = "qseecom_ta",
		.dma_heap_cached = "qcom,qseecom-ta",
		.dma_heap_uncached = "qcom,qseecom-ta-uncached",
	},
	{
		.heap_id = 22,
		.alt_heap_id = 4,
		.type = ION_HEAP_TYPE_DMA,
		.ion_name = "adsp",
		.dma_heap_cached = "qcom,adsp",
		.dma_heap_uncached = "qcom,adsp-uncached",
	},
	{
		.heap_id = 26,
		.alt_heap_id = 6,
		.type = ION_HEAP_TYPE_DMA,
		.ion_name = "user_contig",
		.dma_heap_cached = "qcom,user-contig",
		.dma_heap_uncached = "qcom,user-contig-uncached",
	},
	{
		.heap_id = 3,
		.alt_heap_id = ION_COMPAT_NO_ALT_ID,
		.type = ION_HEAP_TYPE_DMA,
		.ion_name = "display",
		.dma_heap_cached = "qcom,display",
		.dma_heap_uncached = "qcom,display-uncached",
	},
	{
		.heap_id = 10,
		.alt_heap_id = 11,
		.type = ION_HEAP_TYPE_HYP_CMA,
		.ion_name = "secure_display",
		.dma_heap_cached = "qcom,secure-pixel",
	},
	{
		.heap_id = 8,
		.alt_heap_id = 9,
		.type = ION_HEAP_TYPE_SYSTEM_SECURE,
		.ion_name = "cp_mm",
		.dma_heap_cached = "qcom,secure-non-pixel",
	},
	{
		.heap_id = 13,
		.alt_heap_id = 14,
		.type = ION_HEAP_TYPE_SECURE_CARVEOUT,
		.ion_name = "secure_cdsp",
		.dma_heap_cached = "qcom,secure-cdsp",
	},
	{
		.heap_id = 25,
		.alt_heap_id = 0,
		.type = ION_HEAP_TYPE_SYSTEM,
		.ion_name = "system",
		.dma_heap_cached = "qcom,system",
		.dma_heap_uncached = "qcom,system-uncached",
		.dma_heap_fallback = "system",
	},
};

static struct dma_heap *ion_compat_find_heap(
	const struct ion_compat_heap_desc *desc, u32 flags)
{
	struct dma_heap *heap;

	if (!(flags & ION_FLAG_CACHED) && desc->dma_heap_uncached)
		return dma_heap_find(desc->dma_heap_uncached);

	if (desc->dma_heap_cached) {
		heap = dma_heap_find(desc->dma_heap_cached);
		if (heap)
			return heap;
	}

	if (desc->dma_heap_fallback)
		return dma_heap_find(desc->dma_heap_fallback);

	return NULL;
}

static bool ion_compat_mask_matches(const struct ion_compat_heap_desc *desc,
				    u32 mask)
{
	if (mask & BIT(desc->heap_id))
		return true;
	if (desc->alt_heap_id < 32 && (mask & BIT(desc->alt_heap_id)))
		return true;
	return false;
}

static int ion_compat_alloc(struct ion_allocation_data __user *arg)
{
	struct ion_allocation_data data;
	struct dma_buf *dmabuf = ERR_PTR(-ENODEV);
	size_t len;
	int fd, i;

	if (copy_from_user(&data, arg, sizeof(data)))
		return -EFAULT;

	if (!data.len || !data.heap_id_mask)
		return -EINVAL;

	len = PAGE_ALIGN(data.len);
	if (!len)
		return -EINVAL;

	for (i = 0; i < ARRAY_SIZE(ion_compat_heaps); i++) {
		const struct ion_compat_heap_desc *desc = &ion_compat_heaps[i];
		struct dma_heap *heap;

		if (!ion_compat_mask_matches(desc, data.heap_id_mask))
			continue;

		heap = ion_compat_find_heap(desc, data.flags);
		if (!heap)
			continue;

		dmabuf = dma_heap_buffer_alloc(heap, len, O_RDWR | O_CLOEXEC, 0);
		dma_heap_put(heap);
		if (!IS_ERR(dmabuf))
			break;
	}

	if (IS_ERR(dmabuf))
		return PTR_ERR(dmabuf);

	fd = get_unused_fd_flags(O_RDWR | O_CLOEXEC);
	if (fd < 0) {
		dma_buf_put(dmabuf);
		return fd;
	}

	data.fd = fd;
	if (copy_to_user(arg, &data, sizeof(data))) {
		put_unused_fd(fd);
		dma_buf_put(dmabuf);
		return -EFAULT;
	}

	fd_install(fd, dmabuf->file);
	return 0;
}

static int ion_compat_heap_query(struct ion_heap_query __user *arg)
{
	struct ion_heap_query query;
	struct ion_heap_data __user *user_heaps;
	struct ion_heap_data *kheaps = NULL;
	u32 avail = 0, copy_cnt = 0;
	int i, ret = 0;

	if (copy_from_user(&query, arg, sizeof(query)))
		return -EFAULT;

	user_heaps = (struct ion_heap_data __user *)(unsigned long)query.heaps;

	if (user_heaps && query.cnt) {
		copy_cnt = min_t(u32, query.cnt, ARRAY_SIZE(ion_compat_heaps));
		kheaps = kcalloc(copy_cnt, sizeof(*kheaps), GFP_KERNEL);
		if (!kheaps)
			return -ENOMEM;
	}

	for (i = 0; i < ARRAY_SIZE(ion_compat_heaps); i++) {
		const struct ion_compat_heap_desc *desc = &ion_compat_heaps[i];
		struct dma_heap *heap = ion_compat_find_heap(desc, ION_FLAG_CACHED);

		if (!heap)
			continue;
		dma_heap_put(heap);

		if (kheaps && avail < copy_cnt) {
			strscpy(kheaps[avail].name, desc->ion_name,
				sizeof(kheaps[avail].name));
			kheaps[avail].type = desc->type;
			kheaps[avail].heap_id = desc->heap_id;
		}
		avail++;
	}

	if (kheaps) {
		u32 to_copy = min(avail, copy_cnt);

		if (to_copy && copy_to_user(user_heaps, kheaps,
					    to_copy * sizeof(*kheaps))) {
			ret = -EFAULT;
			goto out;
		}
		query.cnt = to_copy;
	} else {
		query.cnt = avail;
	}

	if (copy_to_user(arg, &query, sizeof(query)))
		ret = -EFAULT;

out:
	kfree(kheaps);
	return ret;
}

static long ion_compat_ioctl(struct file *filp, unsigned int cmd,
			     unsigned long arg)
{
	switch (cmd) {
	case ION_IOC_ALLOC:
		return ion_compat_alloc((struct ion_allocation_data __user *)arg);
	case ION_IOC_HEAP_QUERY:
		return ion_compat_heap_query((struct ion_heap_query __user *)arg);
	case ION_IOC_ABI_VERSION:
		return put_user(TARGET_ION_ABI_VERSION, (u32 __user *)arg);
	default:
		return -ENOTTY;
	}
}

static const struct file_operations ion_compat_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = ion_compat_ioctl,
	.compat_ioctl = compat_ptr_ioctl,
};

static struct miscdevice ion_compat_dev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "ion",
	.fops = &ion_compat_fops,
	.mode = 0666,
};

static int __init ion_compat_init(void)
{
	int ret = misc_register(&ion_compat_dev);

	if (ret)
		pr_err("ion_compat: failed to register /dev/ion: %d\n", ret);
	else
		pr_info("ion_compat: registered /dev/ion over DMA-BUF heaps\n");
	return ret;
}
late_initcall(ion_compat_init);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Android /dev/ion compatibility layer over DMA-BUF heaps");
