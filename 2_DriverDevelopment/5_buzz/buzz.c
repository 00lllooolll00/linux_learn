#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/printk.h>
#include <linux/err.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/gpio/consumer.h>
#include <linux/of.h>
#include <linux/uaccess.h>

#define DEV_NAME "buzz"

#define LED_OFF  0
#define LED_ON   1

#define DTS_PATH "/buzz"

struct buzz_dev
{
    dev_t devid;
    struct cdev cdev;
    struct class *class;
    struct device *device;
    struct device_node *node;
    struct gpio_desc *gpiod;
};

static struct buzz_dev buzz;

static int _buzz_open(struct inode *inode, struct file *file)
{
    pr_info("open %s ok\n", DEV_NAME);
    file->private_data = &buzz;
    return 0;
}

static int _buzz_release(struct inode *inode, struct file *file)
{
    pr_info("release %s ok\n", DEV_NAME);
    return 0;
}

static ssize_t _buzz_write(struct file *file, const char __user *buf, size_t size, loff_t *offset)
{
    if (size != 1 || !buf) return -EINVAL;
    char data = 0;

    if (copy_from_user(&data, buf, 1))
    {
        pr_err("fail to copy from userspace\n");
        return -EFAULT;
    }

    if (data < 0) return -EINVAL;
    if (data > 1) data = 1;

    gpiod_set_value(((struct buzz_dev *)(file->private_data))->gpiod, data);

    return 1;
}

static ssize_t _buzz_read(struct file *file, char __user *buf, size_t size, loff_t *offset)
{
    return -EOPNOTSUPP;
}

static struct file_operations s_ops = {
    .owner = THIS_MODULE,
    .open = _buzz_open,
    .release = _buzz_release,
    .write = _buzz_write,
    .read = _buzz_read,
};

static int __init _buzz_init(void)
{
    // 从 dts 里找到对应的节点
    buzz.node = of_find_node_by_path(DTS_PATH);
    if (!buzz.node)
    {
        pr_err("fail to find %s\n", DTS_PATH);
        return -ENOENT;
    }
    pr_info("find %s ok\n", DTS_PATH);

    // 配置基础配置
    buzz.gpiod = fwnode_gpiod_get_index(of_fwnode_handle(buzz.node), "buzz", 0, GPIOD_OUT_LOW, DEV_NAME);
    of_node_put(buzz.node);
    buzz.node = NULL;
    if (IS_ERR(buzz.gpiod))
    {
        pr_err("fail to get buzz-gpio. err: %pe\n", buzz.gpiod);
        return PTR_ERR(buzz.gpiod);
    }

    // 申请设备号
    int err = alloc_chrdev_region(&buzz.devid, 0, 1, DEV_NAME);
    if (err < 0)
    {
        pr_err("fail to alloc chrdev device id: %s. err: %pe\n", DEV_NAME, ERR_PTR(err));
        goto err_gpiod;
    }

    // 添加 cdev
    cdev_init(&buzz.cdev, &s_ops);
    err = cdev_add(&buzz.cdev, buzz.devid, 1);
    if (err < 0)
    {
        pr_err("fail to add cdev: %s. err: %pe\n", DEV_NAME, ERR_PTR(err));
        goto err_region;
    }

    // 注册 class
    buzz.class = class_create(DEV_NAME);
    if (IS_ERR(buzz.class))
    {
        err = PTR_ERR(buzz.class);
        pr_err("fail to create the class %s. err: %pe\n", DEV_NAME, buzz.class);
        goto err_cdev;
    }

    // 注册 device
    buzz.device = device_create(buzz.class, NULL, buzz.devid, NULL, DEV_NAME);
    if (IS_ERR(buzz.device))
    {
        err = PTR_ERR(buzz.device);
        pr_err("fail to create the device %s. err: %pe\n", DEV_NAME, buzz.device);
        goto err_class;
    }

    pr_info("buzz init ok.\n MAJOR:%u\n MINOR:%u\n", MAJOR(buzz.devid), MINOR(buzz.devid));

    return 0;

err_class:
    class_destroy(buzz.class);

err_cdev:
    cdev_del(&buzz.cdev);

err_region:
    unregister_chrdev_region(buzz.devid, 1);

err_gpiod:
    gpiod_put(buzz.gpiod);
    buzz.gpiod = NULL;

    return err;
}

static void __exit _buzz_exit(void)
{
    device_destroy(buzz.class, buzz.devid);
    class_destroy(buzz.class);
    cdev_del(&buzz.cdev);
    unregister_chrdev_region(buzz.devid, 1);

    gpiod_put(buzz.gpiod);
    buzz.gpiod = NULL;

    pr_info("buzz exit ok\n");
}

module_init(_buzz_init);
module_exit(_buzz_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("n1netynine99");
MODULE_DESCRIPTION("GPIO buzz character device driver");
