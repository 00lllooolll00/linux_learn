# 2_led_new_chrdev - 新字符设备 LED 驱动

本节改用新字符设备接口（`cdev`），并配合 `class_create` / `device_create` 由内核自动创建 `/dev/led` 设备节点，无需手动 `mknod`。

## 驱动内创建设备的步骤

1. 调用 `ioremap()` 映射并初始化 GPIO1_IO03 相关寄存器。
2. 调用 `alloc_chrdev_region()` 动态申请设备号。
3. 调用 `cdev_init()` 绑定 `file_operations`，再调用 `cdev_add()` 将字符设备添加到内核。
4. 调用 `class_create("led")` 创建设备类（Linux 6.12 单参数接口）。
5. 调用 `device_create()` 创建设备，内核通过 `devtmpfs` 自动生成 `/dev/led`。
6. 模块出口按逆序释放：`device_destroy()` -> `class_destroy()` -> `cdev_del()` -> `unregister_chrdev_region()` -> `iounmap()`。

## 编译与上板操作

```bash
# 主机编译并安装到 NFS/lab/modules/
make install

# 开发板加载驱动（自动生成 /dev/led）
insmod /mnt/nfs/modules/led_new.ko

# 卸载驱动
rmmod led_new
```
