#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/printk.h>
#include <linux/err.h>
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

    int err = register_chrdev(DEV_MJAOR, DEV_NAME, &s_ops);
    if (err < 0)
    {
        pr_err("fail to register chrdev: %s. err: %pe\n", DEV_NAME, ERR_PTR(err));
        return err;
    }

    pr_info("led init ok\n");
    return 0;
}

static void __exit _led_exit(void)
{
    iounmap(IMX6U_CCM_CCGR1);
    iounmap(SW_MUX_GPIO1_IO03);
    iounmap(SW_PAD_GPIO1_IO03);
    iounmap(GPIO1_DR);
    iounmap(GPIO1_GDIR);

    unregister_chrdev(DEV_MJAOR, DEV_NAME);
    pr_info("led exit ok\n");
}

module_init(_led_init);
module_exit(_led_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("n1netynine99");
