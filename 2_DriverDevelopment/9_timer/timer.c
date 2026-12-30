#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/of.h>
#include <linux/gpio.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/printk.h>
#include <linux/fs.h>
#include <linux/jiffies.h>
#include <linux/ioctl.h>

#define DEV_NAME  "timer"
#define DTS_PATH  "/gpioled"

#define MAGIC     0xEF
#define CMD_CLOSE _IO(MAGIC, 0x1)
#define CMD_OPEN  _IO(MAGIC, 0x2)
#define CMD_SET   _IOW(MAGIC, 0x3, int)

struct timer_dev
{
    dev_t devid;
    struct cdev cdev;
    struct class *class;
    struct device *device;
    struct gpio_desc *gpiod;
    struct timer_list timer;
    spinlock_t lock;
    int period;
    bool led_state;
};

static struct timer_dev timer;

static void _timer_cb(struct timer_list *t)
{
    struct timer_dev *dev = from_timer(dev, t, timer);
    unsigned long flags;
    int period;

    spin_lock_irqsave(&dev->lock, flags);

    dev->led_state = !dev->led_state;
    gpiod_set_value(dev->gpiod, dev->led_state);
    period = dev->period;

    spin_unlock_irqrestore(&dev->lock, flags);

    mod_timer(t, jiffies + msecs_to_jiffies(period));
}

static int _timer_open(struct inode *inode, struct file *file)
{
    unsigned long flags;
    file->private_data = &timer;

    spin_lock_irqsave(&timer.lock, flags);
    timer.period = 500;
    spin_unlock_irqrestore(&timer.lock, flags);

    pr_info("open %s ok\n", DEV_NAME);

    return 0;
}

static int _timer_release(struct inode *inode, struct file *file)
{
    struct timer_dev *t = file->private_data;

    timer_delete_sync(&t->timer);
    gpiod_set_value(t->gpiod, 0);
    t->led_state = false;

    pr_info("release %s ok\n", DEV_NAME);
    return 0;
}

static long _timer_unlocked_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    struct timer_dev *t = file->private_data;
    unsigned long flags;
    int period;

    switch (cmd)
    {
        case CMD_CLOSE:
            timer_delete_sync(&t->timer);
            break;

        case CMD_OPEN:
            spin_lock_irqsave(&t->lock, flags);
            period = t->period;
            spin_unlock_irqrestore(&t->lock, flags);

            mod_timer(&t->timer, jiffies + msecs_to_jiffies(period));
            break;

        case CMD_SET:
            {
                if (copy_from_user(&period, (int __user *)arg, sizeof(period))) return -EFAULT;

                if (period < 10) return -EINVAL;

                spin_lock_irqsave(&t->lock, flags);
                t->period = period;
                spin_unlock_irqrestore(&t->lock, flags);

                mod_timer(&t->timer, jiffies + msecs_to_jiffies(period));
                break;
            }
        default:
            return -ENOTTY;
    }

    return 0;
}

static ssize_t _timer_write(struct file *file, const char __user *buf, size_t size, loff_t *offset)
{
    return -EOPNOTSUPP;
}

static ssize_t _timer_read(struct file *file, char __user *buf, size_t size, loff_t *offset)
{
    return -EOPNOTSUPP;
}

static struct file_operations ops = {
    .owner = THIS_MODULE,
    .open = _timer_open,
    .release = _timer_release,
    .unlocked_ioctl = _timer_unlocked_ioctl,
    .write = _timer_write,
    .read = _timer_read,
};

static int __init _timer_init(void)
{
    int err = 0;

    // 先初始化 led
    struct device_node *node = of_find_node_by_path(DTS_PATH);
    if (IS_ERR_OR_NULL(node))
    {
        pr_err("fail to find path: %s\n. err: %pe", DTS_PATH, node);
        return PTR_ERR(node);
    }
    pr_info("find path: %s ok\n", DTS_PATH);

    // gpiod config
    timer.gpiod = fwnode_gpiod_get_index(of_fwnode_handle(node), "led", 0, GPIOD_OUT_LOW, DEV_NAME);
    if (IS_ERR_OR_NULL(timer.gpiod))
    {
        pr_err("fail to config gpiod. err: %pe\n", timer.gpiod);
        err = PTR_ERR(timer.gpiod);
        goto err_node;
    }
    of_node_put(node);
    gpiod_set_value(timer.gpiod, 0);
    timer.led_state = false;
    pr_info("config gpiod ok\n");

    // devid
    err = alloc_chrdev_region(&timer.devid, 0, 1, DEV_NAME);
    if (err < 0)
    {
        pr_err("fail to alloc a chrdev device id. err: %pe\n", ERR_PTR(err));
        goto err_gpiod;
    }
    pr_info("alloc devid ok. major: %d. minor: %d\n", MAJOR(timer.devid), MINOR(timer.devid));

    // cdev
    cdev_init(&timer.cdev, &ops);
    err = cdev_add(&timer.cdev, timer.devid, 1);
    if (err < 0)
    {
        pr_err("fail to add a chrdev device. err: %pe\n", ERR_PTR(err));
        goto err_devid;
    }
    pr_info("add cdev ok\n");

    // class
    timer.class = class_create(DEV_NAME);
    if (IS_ERR_OR_NULL(timer.class))
    {
        pr_err("fail to create a %s class. err: %pe\n", DEV_NAME, timer.class);
        goto err_cdev;
    }
    pr_info("class %s create ok\n", DEV_NAME);

    // device
    timer.device = device_create(timer.class, NULL, timer.devid, NULL, DEV_NAME);
    if (IS_ERR_OR_NULL(timer.device))
    {
        pr_err("fail to create a %s device. err: %pe\n", DEV_NAME, timer.device);
        goto err_class;
    }
    pr_info("device %s create ok\n", DEV_NAME);

    timer_setup(&timer.timer, _timer_cb, 0);
    pr_info("timer init ok\n");

    return 0;

err_class:
    class_destroy(timer.class);
    timer.class = NULL;

err_cdev:
    cdev_del(&timer.cdev);

err_devid:
    unregister_chrdev_region(timer.devid, 1);

err_gpiod:
    gpiod_put(timer.gpiod);
    timer.gpiod = NULL;

err_node:
    of_node_put(node);

    return err;
}

static void __exit _timer_exit(void)
{
    timer_shutdown_sync(&timer.timer);

    class_destroy(timer.class);
    timer.class = NULL;

    cdev_del(&timer.cdev);

    unregister_chrdev_region(timer.devid, 1);

    gpiod_put(timer.gpiod);
    timer.gpiod = NULL;

    pr_info("timer exit ok\n");
}

module_init(_timer_init);
module_exit(_timer_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("n1netynine99");
