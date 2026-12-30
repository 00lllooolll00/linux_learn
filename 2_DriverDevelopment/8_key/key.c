#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/of.h>
#include <linux/gpio.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/printk.h>
#include <linux/fs.h>

#define DEV_NAME  "key"
#define DTS_PATH  "/key"

#define KEY0VALUE 0xF0
#define INVAKEY   0x00

struct key_dev
{
    dev_t devid;
    struct cdev cdev;
    struct class *class;
    struct device *device;
    struct device_node *node;
    struct gpio_desc *gpiod;
    atomic_t key_value;
};

static struct key_dev key;

static int _key_open(struct inode *inode, struct file *file)
{
    pr_info("open %s ok\n", DEV_NAME);
    file->private_data = &key;
    return 0;
}

static int _key_release(struct inode *inode, struct file *file)
{
    pr_info("release %s ok\n", DEV_NAME);
    return 0;
}

static ssize_t _key_write(struct file *file, const char __user *buf, size_t size, loff_t *offset)
{
    return -EOPNOTSUPP;
}

static ssize_t _key_read(struct file *file, char __user *buf, size_t size, loff_t *offset)
{
    if (!buf || !size) return -EINVAL;

    struct key_dev *dev = file->private_data;

    atomic_set(&dev->key_value, 0);

    if (gpiod_get_value(dev->gpiod))
    {
        while (gpiod_get_value(dev->gpiod));
        atomic_set(&dev->key_value, 1);
    }

    if (copy_to_user(buf, &dev->key_value, sizeof(dev->key_value))) return -EFAULT;

    return sizeof(dev->key_value);
}

static struct file_operations s_ops = {
    .owner = THIS_MODULE,
    .open = _key_open,
    .release = _key_release,
    .write = _key_write,
    .read = _key_read,
};

static int __init _key_init(void)
{
    // 利用设备树找到对应节点
    key.node = of_find_node_by_path(DTS_PATH);
    if (!key.node)
    {
        pr_err("fail to find %s\n", DTS_PATH);
        return -ENOENT;
    }
    pr_info("find dts node ok\n");

    // 配置 GPIO
    key.gpiod = fwnode_gpiod_get_index(of_fwnode_handle(key.node), "key", 0, GPIOD_IN, DEV_NAME);
    if (IS_ERR(key.gpiod))
    {
        pr_err("fail to get key-gpio. err: %pe\n", key.gpiod);
        return PTR_ERR(key.gpiod);
    }
    pr_info("gpiod config ok\n");
    of_node_put(key.node);
    key.node = NULL;

    // 分配设备号
    int err = alloc_chrdev_region(&key.devid, 0, 1, DEV_NAME);
    if (err < 0)
    {
        pr_err("fail to alloc device id. err: %pe\n", ERR_PTR(err));
        goto err_gpiod;
    }

    // 添加 cdev
    cdev_init(&key.cdev, &s_ops);
    err = cdev_add(&key.cdev, key.devid, 1);
    if (err < 0)
    {
        pr_err("fail to add cdev: %s. err: %pe\n", DEV_NAME, ERR_PTR(err));
        goto err_region;
    }

    // 注册 class
    key.class = class_create(DEV_NAME);
    if (IS_ERR(key.class))
    {
        err = PTR_ERR(key.class);
        pr_err("fail to create the class %s. err: %pe\n", DEV_NAME, key.class);
        goto err_cdev;
    }

    // 注册 device
    key.device = device_create(key.class, NULL, key.devid, NULL, DEV_NAME);
    if (IS_ERR(key.device))
    {
        err = PTR_ERR(key.device);
        pr_err("fail to create the device %s. err: %pe\n", DEV_NAME, key.device);
        goto err_class;
    }

    pr_info("key init ok.\n MAJOR:%u\n MINOR:%u\n", MAJOR(key.devid), MINOR(key.devid));
    return 0;

err_class:
    class_unregister(key.class);

err_cdev:
    cdev_del(&key.cdev);

err_region:
    unregister_chrdev_region(key.devid, 1);

err_gpiod:
    gpiod_put(key.gpiod);
    key.gpiod = NULL;

    return err;
}

static void __exit _key_exit(void)
{
    class_unregister(key.class);
    cdev_del(&key.cdev);
    unregister_chrdev_region(key.devid, 1);
    gpiod_put(key.gpiod);
    key.gpiod = NULL;

    pr_info("key exit ok\n");
}

module_init(_key_init);
module_exit(_key_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("n1netynine99");
