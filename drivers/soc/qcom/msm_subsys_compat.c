// SPDX-License-Identifier: GPL-2.0-only
/* Legacy msm_subsys bus and /dev/subsys_<name> nodes backed by remoteproc. */

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/remoteproc.h>
#include <linux/slab.h>

#define SUBSYS_NAME_MAX		8

struct msm_subsys_dev {
	struct device dev;
	struct rproc *rproc;
	const char *name;
	struct cdev cdev;
	dev_t devno;
	bool char_added;
};

static ssize_t name_show(struct device *dev,
			 struct device_attribute *attr, char *buf)
{
	struct msm_subsys_dev *subsys = container_of(dev,
					struct msm_subsys_dev, dev);

	return sysfs_emit(buf, "%s\n", subsys->name);
}
static DEVICE_ATTR_RO(name);

static ssize_t state_show(struct device *dev,
			  struct device_attribute *attr, char *buf)
{
	struct msm_subsys_dev *subsys = container_of(dev,
					struct msm_subsys_dev, dev);
	bool online = false;

	if (subsys->rproc) {
		switch (subsys->rproc->state) {
		case RPROC_RUNNING:
		case RPROC_SUSPENDED:
		case RPROC_ATTACHED:
			online = true;
			break;
		default:
			break;
		}
	}

	return sysfs_emit(buf, "%s\n", online ? "ONLINE" : "OFFLINE");
}
static DEVICE_ATTR_RO(state);

static ssize_t crash_count_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "0\n");
}
static DEVICE_ATTR_RO(crash_count);

static struct attribute *msm_subsys_attrs[] = {
	&dev_attr_name.attr,
	&dev_attr_state.attr,
	&dev_attr_crash_count.attr,
	NULL,
};
ATTRIBUTE_GROUPS(msm_subsys);

/*
 * Opening the node boots the remote and closing it stops it again, the way
 * subsystem_get()/subsystem_put() behaved. Both are refcounted by remoteproc.
 */
static int msm_subsys_cdev_open(struct inode *inode, struct file *file)
{
	struct msm_subsys_dev *subsys = container_of(inode->i_cdev,
					struct msm_subsys_dev, cdev);

	if (!subsys->rproc)
		return -ENODEV;

	file->private_data = subsys;

	return rproc_boot(subsys->rproc);
}

static int msm_subsys_cdev_release(struct inode *inode, struct file *file)
{
	struct msm_subsys_dev *subsys = file->private_data;

	rproc_shutdown(subsys->rproc);

	return 0;
}

static const struct file_operations msm_subsys_cdev_fops = {
	.owner = THIS_MODULE,
	.open = msm_subsys_cdev_open,
	.release = msm_subsys_cdev_release,
};

static dev_t msm_subsys_devt;
static struct class *msm_subsys_class;

static int msm_subsys_char_add(struct msm_subsys_dev *subsys, dev_t devno)
{
	struct device *char_dev;

	subsys->devno = devno;
	cdev_init(&subsys->cdev, &msm_subsys_cdev_fops);
	subsys->cdev.owner = THIS_MODULE;

	if (cdev_add(&subsys->cdev, devno, 1))
		return -ENODEV;

	char_dev = device_create(msm_subsys_class, NULL, devno, NULL,
				 "subsys_%s", subsys->name);
	if (IS_ERR(char_dev)) {
		cdev_del(&subsys->cdev);
		return PTR_ERR(char_dev);
	}

	subsys->char_added = true;

	return 0;
}

static void msm_subsys_char_del(struct msm_subsys_dev *subsys)
{
	if (!subsys->char_added)
		return;

	device_destroy(msm_subsys_class, subsys->devno);
	cdev_del(&subsys->cdev);
	subsys->char_added = false;
}

static void msm_subsys_dev_release(struct device *dev)
{
	struct msm_subsys_dev *subsys = container_of(dev,
					struct msm_subsys_dev, dev);

	if (subsys->rproc)
		rproc_put(subsys->rproc);
	kfree(subsys);
}

static struct bus_type msm_subsys_bus = {
	.name = "msm_subsys",
	.dev_groups = msm_subsys_groups,
};

static int msm_subsys_compat_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct msm_subsys_dev *subsys[SUBSYS_NAME_MAX] = { 0 };
	struct device_node *rproc_np;
	const char *name;
	int count, created = 0;
	int i, ret;

	count = of_property_count_strings(dev->of_node, "qcom,subsys-name");
	if (count <= 0 || count > SUBSYS_NAME_MAX) {
		dev_err(dev, "invalid or missing qcom,subsys-name\n");
		return -EINVAL;
	}

	for (i = 0; i < count; i++) {
		ret = of_property_read_string_index(dev->of_node,
						    "qcom,subsys-name",
						    i, &name);
		if (ret)
			goto err;

		subsys[i] = kzalloc(sizeof(*subsys[i]), GFP_KERNEL);
		if (!subsys[i]) {
			ret = -ENOMEM;
			goto err;
		}
		subsys[i]->name = name;

		rproc_np = of_parse_phandle(dev->of_node, "qcom,subsys-rproc", i);
		if (rproc_np) {
			subsys[i]->rproc = rproc_get_by_phandle(rproc_np->phandle);
			of_node_put(rproc_np);
			if (!subsys[i]->rproc) {
				ret = -EPROBE_DEFER;
				goto err;
			}
		}

		device_initialize(&subsys[i]->dev);
		subsys[i]->dev.bus = &msm_subsys_bus;
		subsys[i]->dev.parent = dev;
		subsys[i]->dev.release = msm_subsys_dev_release;
		dev_set_name(&subsys[i]->dev, "subsys%d", i);

		ret = device_add(&subsys[i]->dev);
		if (ret) {
			put_device(&subsys[i]->dev);
			subsys[i] = NULL;
			goto err;
		}
		created = i + 1;

		ret = msm_subsys_char_add(subsys[i],
					  MKDEV(MAJOR(msm_subsys_devt), i));
		if (ret)
			goto err;
	}

	return 0;

err:
	for (i = 0; i < count; i++) {
		if (!subsys[i])
			continue;
		if (i < created) {
			msm_subsys_char_del(subsys[i]);
			device_unregister(&subsys[i]->dev);
		} else {
			msm_subsys_dev_release(&subsys[i]->dev);
		}
	}

	return ret;
}

static int msm_subsys_unregister_child(struct device *dev, void *data)
{
	if (dev->bus != &msm_subsys_bus)
		return 0;

	msm_subsys_char_del(container_of(dev, struct msm_subsys_dev, dev));
	device_unregister(dev);

	return 0;
}

static int msm_subsys_compat_remove(struct platform_device *pdev)
{
	device_for_each_child(&pdev->dev, NULL, msm_subsys_unregister_child);

	return 0;
}

static const struct of_device_id msm_subsys_compat_match[] = {
	{ .compatible = "qcom,msm-subsys-compat" },
	{}
};

static struct platform_driver msm_subsys_compat_driver = {
	.probe = msm_subsys_compat_probe,
	.remove = msm_subsys_compat_remove,
	.driver = {
		.name = "msm_subsys_compat",
		.of_match_table = msm_subsys_compat_match,
	},
};

static int __init msm_subsys_compat_init(void)
{
	int ret;

	ret = alloc_chrdev_region(&msm_subsys_devt, 0, SUBSYS_NAME_MAX,
				  "subsys");
	if (ret)
		return ret;

	msm_subsys_class = class_create(THIS_MODULE, "subsys");
	if (IS_ERR(msm_subsys_class)) {
		ret = PTR_ERR(msm_subsys_class);
		goto err_chrdev;
	}

	ret = bus_register(&msm_subsys_bus);
	if (ret)
		goto err_class;

	ret = platform_driver_register(&msm_subsys_compat_driver);
	if (ret)
		goto err_bus;

	return 0;

err_bus:
	bus_unregister(&msm_subsys_bus);
err_class:
	class_destroy(msm_subsys_class);
err_chrdev:
	unregister_chrdev_region(msm_subsys_devt, SUBSYS_NAME_MAX);

	return ret;
}
module_init(msm_subsys_compat_init);

static void __exit msm_subsys_compat_exit(void)
{
	platform_driver_unregister(&msm_subsys_compat_driver);
	bus_unregister(&msm_subsys_bus);
	class_destroy(msm_subsys_class);
	unregister_chrdev_region(msm_subsys_devt, SUBSYS_NAME_MAX);
}
module_exit(msm_subsys_compat_exit);

MODULE_DESCRIPTION("Legacy msm_subsys bus and char nodes backed by remoteproc");
MODULE_LICENSE("GPL v2");
