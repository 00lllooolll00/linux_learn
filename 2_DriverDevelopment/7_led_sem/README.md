# 4_led_gpio - pinctrl 与 gpiod 子系统 LED 驱动

本节使用设备树 `/gpioled` 节点（配合 `pinctrl` 和 `led-gpio` 属性）及 Linux 6.12 `gpiod` 子系统控制 LED，并通过新字符设备接口自动创建 `/dev/led_gpio` 设备节点。

## 驱动内创建设备的步骤

1. 调用 `of_find_node_by_path("/gpioled")` 查找设备树节点。
2. 调用 `fwnode_gpiod_get_index(of_fwnode_handle(node), "led", 0, GPIOD_OUT_LOW, "led_gpio")` 获取 GPIO 描述符并配置为默认低电平输出，随后调用 `of_node_put()` 释放节点引用。
3. 调用 `alloc_chrdev_region()` 动态申请设备号。
4. 调用 `cdev_init()` 和 `cdev_add()` 注册字符设备。
5. 调用 `class_create("led_gpio")` 和 `device_create()` 自动生成 `/dev/led_gpio`。
6. 模块出口按逆序释放：`device_destroy()` -> `class_destroy()` -> `cdev_del()` -> `unregister_chrdev_region()` -> `gpiod_put()`。

## 编译与上板操作

```bash
# 主机编译并安装到 NFS/lab/modules/
make install

# 开发板加载驱动（自动生成 /dev/led_gpio）
insmod /mnt/nfs/modules/led_gpio.ko

# 卸载驱动
rmmod led_gpio
```
