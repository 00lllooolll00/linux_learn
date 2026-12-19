#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/printk.h>
#include <linux/err.h>
#include <linux/cdev.h>
#include <asm/mach/map.h>
#include <linux/of.h>
#include <linux/of_address.h>

#define pr_fmt(fmt)            KBUILD_MODNAME ": " fmt
#define DEV_MJAOR              201
#define DEV_NAME               "led_dts"

#define LED_OFF                0
#define LED_ON                 1

#define DTS_PATH               "/alphaled"

#define CCM_CCGR1_BASE         (0X020C406C)
#define SW_MUX_GPIO1_IO03_BASE (0X020E0068)
#define SW_PAD_GPIO1_IO03_BASE (0X020E02F4)
#define GPIO1_DR_BASE          (0X0209C000)
#define GPIO1_GDIR_BASE        (0X0209C004)

struct led_dev
{
    dev_t devid;
    struct cdev cdev;
    struct class *class;
    struct device *device;
    struct device_node *node;
};

static struct led_dev led;

static void __iomem *IMX6U_CCM_CCGR1;
static void __iomem *SW_MUX_GPIO1_IO03;
static void __iomem *SW_PAD_GPIO1_IO03;
static void __iomem *GPIO1_DR;
static void __iomem *GPIO1_GDIR;

static int _led_open(struct inode *inode, struct file *file)
{
    pr_info("open %s ok\n", DEV_NAME);
    file->private_data = &led;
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

static int __init _led_init(void)
{
    // 获取设备树节点
    led.node = of_find_node_by_path(DTS_PATH);
    if (!led.node)
    {
        pr_err("can not find %s\n", DTS_PATH);
        return -ENOENT;
    }

    pr_info("found %s ok\n", DTS_PATH);

    // 获取 compatible 内容
    struct property *property = of_find_property(led.node, "compatible", NULL);
    if (!property)
    {
        pr_err("can not find property `compatible` from %s\n", DTS_PATH);
        return -ENOENT;
    }

    pr_info("compatible value is %s\n", (char *)property->value);

    // 获取 status
    const char *str;
    int err = of_property_read_string(led.node, "status", &str);
    if (err < 0)
    {
        pr_err("can not read property `status` from %s\n", DTS_PATH);
        return err;
    }

    pr_info("the status value is %s", str);

    // 读取 reg
    uint32_t regdata[14] = { 0 };
    err = of_property_read_u32_array(led.node, "reg", regdata, 10);
    if (err < 0)
    {
        pr_err("can not read property `reg` from %s\n", DTS_PATH);
        return err;
    }

    pr_info("the regdata is:\n");
    for (int i = 0; i < 10; i++)
    {
        printk("%#X", regdata[i]);
    }
    printk("\n");

    // 初始化设备
    // 寄存器地址映射
    IMX6U_CCM_CCGR1 = of_iomap(led.node, 0);
    SW_MUX_GPIO1_IO03 = of_iomap(led.node, 1);
    SW_PAD_GPIO1_IO03 = of_iomap(led.node, 2);
    GPIO1_DR = of_iomap(led.node, 3);
    GPIO1_GDIR = of_iomap(led.node, 4);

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
    err = alloc_chrdev_region(&led.devid, DEV_MJAOR, 1, DEV_NAME);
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
