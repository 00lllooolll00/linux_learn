#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/printk.h>
#include <linux/err.h>
#include <linux/cdev.h>
#include <asm/mach/map.h>

#define pr_fmt(fmt)            KBUILD_MODNAME ": " fmt
#define DEV_MJAOR              201
#define DEV_NAME               "led"

#define LED_OFF                0
#define LED_ON                 1

#define CCM_CCGR1_BASE         (0X020C406C)
#define SW_MUX_GPIO1_IO03_BASE (0X020E0068)
#define SW_PAD_GPIO1_IO03_BASE (0X020E02F4)
#define GPIO1_DR_BASE          (0X0209C000)
#define GPIO1_GDIR_BASE        (0X0209C004)

static void __iomem *IMX6U_CCM_CCGR1;
static void __iomem *SW_MUX_GPIO1_IO03;
static void __iomem *SW_PAD_GPIO1_IO03;
static void __iomem *GPIO1_DR;
static void __iomem *GPIO1_GDIR;

static int _led_open(struct inode *inode, struct file *file)
{
    pr_info("open %s ok\n", DEV_NAME);
    return 0;
}

static int _led_release(struct inode *inode, struct file *file)
{
    pr_info("release %s ok\n", DEV_NAME);
    return 0;
}

static void _led_swtich(uint8_t state)
{
    uint32_t val = readl(GPIO1_DR);
    if (state == LED_ON) val &= ~(1 << 3);
    else if (state == LED_OFF) val |= (1 << 3);
    else return;

    writel(val, GPIO1_DR);
}

static ssize_t _led_write(struct file *file, const char __user *buf, size_t size, loff_t *offset)
{
    if (size != 1 || !buf) return -EINVAL;
    char data = 0;

    int err = copy_from_user(&data, buf, 1);
    if (err < 0)
    {
        pr_err("fail to copy from userspace. err: %pe\n", ERR_PTR(err));
        return err;
    }

    if (data < 0) return -EINVAL;

    _led_swtich(data);

    return 0;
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

struct led_dev
{
    dev_t devid;
    struct cdev cdev;
    struct class *class;
    struct device *device;
};

static struct led_dev led;

static int __init _led_init(void)
{
    // 初始化设备
    // 寄存器地址映射
    IMX6U_CCM_CCGR1 = ioremap(CCM_CCGR1_BASE, 4);
    SW_MUX_GPIO1_IO03 = ioremap(SW_MUX_GPIO1_IO03_BASE, 4);
    SW_PAD_GPIO1_IO03 = ioremap(SW_PAD_GPIO1_IO03_BASE, 4);
    GPIO1_DR = ioremap(GPIO1_DR_BASE, 4);
    GPIO1_GDIR = ioremap(GPIO1_GDIR_BASE, 4);

    // 使能时钟
    uint32_t val = readl(IMX6U_CCM_CCGR1);
    val |= (3 << 26);
    writel(val, IMX6U_CCM_CCGR1);

    // 设置引脚复用功能
    writel(5, SW_MUX_GPIO1_IO03);

    // 设置 IO 属性
    writel(0x10B0, SW_PAD_GPIO1_IO03);

    // 设置为输出模式
    val = readl(GPIO1_GDIR);
    val |= 1 << 3;
    writel(val, GPIO1_GDIR);

    // led 关闭
    val = readl(GPIO1_DR);
    val |= (1 << 3);
    writel(val, GPIO1_DR);

    // 注册设备号
    int err = alloc_chrdev_region(&led.devid, DEV_MJAOR, 1, DEV_NAME);
    if (err < 0)
    {
        pr_err("fail to alloc chrdev device id: %s. err: %pe\n", DEV_NAME, ERR_PTR(err));
        return err;
    }

    // 添加 cdev 设备
    cdev_init(&led.cdev, &s_ops);
    cdev_add(&led.cdev, led.devid, 1);

    // 注册 class
    led.class = class_create(DEV_NAME);
    if (IS_ERR(led.class))
    {
        pr_err("fail to create the class %s.\n", DEV_NAME);

        unregister_chrdev_region(led.devid, 1);
        return -PTR_ERR(led.class);
    }

    // 注册 device
    led.device = device_create(led.class, NULL, led.devid, NULL, DEV_NAME);
    if (IS_ERR(led.device))
    {
        pr_err("fail to create the device %s.\n", DEV_NAME);

        unregister_chrdev_region(led.devid, 1);
        class_destroy(led.class);
        return -PTR_ERR(led.class);
    }

    pr_info("led init ok.\n MAJOR:%u\n MINOR:%u\n", MAJOR(led.devid), MINOR(led.devid));

    return 0;
}

static void __exit _led_exit(void)
{
    iounmap(IMX6U_CCM_CCGR1);
    iounmap(SW_MUX_GPIO1_IO03);
    iounmap(SW_PAD_GPIO1_IO03);
    iounmap(GPIO1_DR);
    iounmap(GPIO1_GDIR);

    cdev_del(&led.cdev);
    unregister_chrdev_region(led.devid, 1);
    device_destroy(led.class, led.devid);
    class_destroy(led.class);

    pr_info("led exit ok\n");
}

module_init(_led_init);
module_exit(_led_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("n1netynine99");
