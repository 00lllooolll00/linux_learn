# 1_led - 传统字符设备 LED 驱动

本节在传统字符设备注册（`register_chrdev`）的基础上，通过 `ioremap` 直接映射物理寄存器控制 LED，加载后需要手动 `mknod` 创建设备节点。

## 驱动内创建设备的步骤

1. 调用 `ioremap()` 映射 GPIO1_IO03 相关的时钟、复用、电气属性以及数据/方向寄存器。
2. 初始化外设时钟、引脚复用（`5`）、电气属性（`0x10B0`）和输出方向，默认关闭 LED。
3. 调用 `register_chrdev(201, "led", &s_ops)` 静态注册主设备号 `201`。
4. 在模块出口调用 `iounmap()` 取消寄存器映射，并调用 `unregister_chrdev(201, "led")` 注销设备。

## 编译与上板操作

```bash
# 主机编译并安装到 NFS/lab/modules/
make install

# 开发板加载驱动并手动创建设备节点
insmod /mnt/nfs/modules/led.ko
mknod /dev/led c 201 0

# 卸载驱动并清理节点
rm /dev/led
rmmod led
```
