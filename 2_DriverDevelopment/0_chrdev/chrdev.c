#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/fs.h>
#include <linux/string.h>

#define BUF_SIZE     1024

#define DEVICE_MAJOR 200
#define DEVICE_NAME  "chrdev"

static uint8_t s_rd_buf[BUF_SIZE];
static uint8_t s_wr_buf[BUF_SIZE];
static char s_kernel_msg[] = "kernel msg";

static int _open(struct inode *inode, struct file *file)
{
    printk("open chrdev\r\n");
    return 0;
}

static int _release(struct inode *inode, struct file *file)
{
    printk("release chrdev\r\n");
    return 0;
}

static ssize_t _read(struct file *file, char __user *buf, size_t size, loff_t *offset)
{
    memcpy(s_kernel_msg, s_wr_buf, sizeof(s_kernel_msg));
    int ret = copy_to_user(buf, s_rd_buf, size);
    if (!ret) printk("kernel data send ok\r\n");
    else printk("kernel data send fail\r\n");
    return 0;
}

static ssize_t _write(struct file *file, const char __user *buf, size_t size, loff_t *offset)
{
    if (size > BUF_SIZE) size = BUF_SIZE;
    int ret = copy_from_user(s_wr_buf, buf, size);
    if (!ret) printk("user data recv ok. %s\r\n", s_wr_buf);
    else printk("user data recv fail\r\n");
    return 0;
}

static struct file_operations s_ops = {
    .owner = THIS_MODULE,
    .read = _read,
    .write = _write,
    .open = _open,
    .release = _release,
};

static int __init _chrdev_init(void)
{
    memset(s_rd_buf, 0, BUF_SIZE);
    memset(s_wr_buf, 0, BUF_SIZE);

    int err = register_chrdev(DEVICE_MAJOR, DEVICE_NAME, &s_ops);
    if (err < 0)
    {
        printk("chrdev init fail\r\n");
        return err;
    }

    printk("chrdev init ok\r\n");

    return 0;
}

static void __exit _chrdev_exit(void)
{
    unregister_chrdev(DEVICE_MAJOR, DEVICE_NAME);
    printk("chrdev exit ok\r\n");
}

module_init(_chrdev_init);
module_exit(_chrdev_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("n1netynine99");
