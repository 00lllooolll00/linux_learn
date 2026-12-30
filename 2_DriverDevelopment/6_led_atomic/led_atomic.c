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

#define DEV_NAME "led_atomic"

#define LED_OFF  0
#define LED_ON   1

#define DTS_PATH "/gpioled"

struct led_dev
{
    dev_t devid;
    struct cdev cdev;
    struct class *class;
    struct device *device;
    struct device_node *node;
    struct gpio_desc *gpiod;
    atomic_t lock;
};

static struct led_dev led;

static int _led_open(struct inode *inode, struct file *file)
{
#if 0
    // 先拿走再判断
    // 避免两个线程同时打开，互斥会失效
    // 直接用原子减去之后判断是否为 0 可以避免
    if (!atomic_dec_and_test(&led.lock))
    {
        // 不为 0 说明已经有其他线程持有了
        // 将 lock 加回去
        atomic_inc(&led.lock);
        return -EBUSY;
    }
#else
    // 也可以直接使用现代 API 一次解决
    if (!atomic_cmpxchg(&led.lock, 1, 0)) return -EBUSY;
#endif
    pr_info("open %s ok\n", DEV_NAME);
    file->private_data = &led;
    return 0;
}

static int _led_release(struct inode *inode, struct file *file)
{
    atomic_inc(&led.lock);
    pr_info("release %s ok\n", DEV_NAME);
    return 0;
}

static ssize_t _led_write(struct file *file, const char __user *buf, size_t size, loff_t *offset)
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

    gpiod_set_value(((struct led_dev *)(file->private_data))->gpiod, data);

    return 1;
}

static ssize_t _led_read(struct file *file, char __user *buf, size_t size, loff_t *offset)
{
    return -EOPNOTSUPP;
}

static struct file_operations s_ops = {
    .owner = THIS_MODULE,
    .open = _led_open,
    .release = _led_release,
    .write = _led_write,
    .read = _led_read,
};

static int __init _led_init(void)
{
    // 设置锁有一个
    atomic_set(&led.lock, 1);

    // 找到对应节点
    led.node = of_find_node_by_path(DTS_PATH);
    if (!led.node)
    {
        pr_err("fail to find %s\n", DTS_PATH);
        return -ENOENT;
    }
    pr_info("find %s ok\n", DTS_PATH);

    // 获取对应的配置属性，用完立即归还设备树节点引用
    // 并且设置初始化逻辑电平(不是物理电平)
    led.gpiod = fwnode_gpiod_get_index(of_fwnode_handle(led.node), "led", 0, GPIOD_OUT_LOW, DEV_NAME);
    of_node_put(led.node);
    led.node = NULL;
    if (IS_ERR(led.gpiod))
    {
        pr_err("fail to get led-gpio. err: %pe\n", led.gpiod);
        return PTR_ERR(led.gpiod);
    }

    // 注册设备号
    int err = alloc_chrdev_region(&led.devid, 0, 1, DEV_NAME);
    if (err < 0)
    {
        pr_err("fail to alloc chrdev device id: %s. err: %pe\n", DEV_NAME, ERR_PTR(err));
        goto err_gpiod;
    }

    // 添加 cdev 设备
    cdev_init(&led.cdev, &s_ops);
    err = cdev_add(&led.cdev, led.devid, 1);
    if (err < 0)
    {
        pr_err("fail to add cdev: %s. err: %pe\n", DEV_NAME, ERR_PTR(err));
        goto err_region;
    }

    // 注册 class
    led.class = class_create(DEV_NAME);
    if (IS_ERR(led.class))
    {
        err = PTR_ERR(led.class);
        pr_err("fail to create the class %s. err: %pe\n", DEV_NAME, led.class);
        goto err_cdev;
    }

    // 注册 device
    led.device = device_create(led.class, NULL, led.devid, NULL, DEV_NAME);
    if (IS_ERR(led.device))
    {
        err = PTR_ERR(led.device);
        pr_err("fail to create the device %s. err: %pe\n", DEV_NAME, led.device);
        goto err_class;
    }

    pr_info("led init ok.\n MAJOR:%u\n MINOR:%u\n", MAJOR(led.devid), MINOR(led.devid));

    return 0;

err_class:
    class_destroy(led.class);
err_cdev:
    cdev_del(&led.cdev);
err_region:
    unregister_chrdev_region(led.devid, 1);
err_gpiod:
    gpiod_put(led.gpiod);
    return err;
}

static void __exit _led_exit(void)
{
    device_destroy(led.class, led.devid);
    class_destroy(led.class);
    cdev_del(&led.cdev);
    unregister_chrdev_region(led.devid, 1);
    gpiod_put(led.gpiod);

    pr_info("led exit ok\n");
}

module_init(_led_init);
module_exit(_led_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("n1netynine99");
MODULE_DESCRIPTION("GPIO LED character device driver");
