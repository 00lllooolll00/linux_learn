# 3_led_devicetree - 设备树 LED 驱动

本节从设备树 `/alphaled` 节点获取寄存器地址并通过 `of_iomap()` 完成映射，结合新字符设备接口自动创建 `/dev/led_dts` 设备节点。

## 驱动内创建设备的步骤

1. 调用 `of_find_node_by_path("/alphaled")` 查找设备树节点，读取 `compatible`、`status`、`reg` 等属性。
2. 调用 `of_iomap()` 按 `reg` 属性顺序映射 5 组寄存器并初始化 GPIO1_IO03。
3. 调用 `alloc_chrdev_region()` 动态申请设备号。
4. 调用 `cdev_init()` 和 `cdev_add()` 注册字符设备。
5. 调用 `class_create("led_dts")` 和 `device_create()` 自动生成 `/dev/led_dts`。
6. 模块出口按逆序释放：`device_destroy()` -> `class_destroy()` -> `cdev_del()` -> `unregister_chrdev_region()` -> `iounmap()`。

## 编译与上板操作

```bash
# 主机编译并安装到 NFS/lab/modules/
make install

# 开发板加载驱动（自动生成 /dev/led_dts）
insmod /mnt/nfs/modules/led_dts.ko

# 卸载驱动
rmmod led_dts
```
