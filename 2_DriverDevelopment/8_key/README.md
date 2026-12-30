# 8_key - 设备树与 gpiod 按键输入驱动

本节使用设备树 `/key` 节点（`key-gpio`，`GPIO1_IO18` 低电平有效）及 Linux 6.12 `gpiod` 子系统读取 `KEY0` 按键状态，并通过新字符设备接口自动创建 `/dev/key` 设备节点。

## 驱动内创建设备的步骤

1. 调用 `of_find_node_by_path("/key")` 查找设备树节点。
2. 调用 `fwnode_gpiod_get_index(of_fwnode_handle(node), "key", 0, GPIOD_IN, "key")` 获取 GPIO 描述符并配置为输入模式，随后调用 `of_node_put()` 释放节点引用。
3. 调用 `alloc_chrdev_region()` 动态申请设备号。
4. 调用 `cdev_init()` 和 `cdev_add()` 注册字符设备。
5. 调用 `class_create("key")` 和 `device_create()` 自动生成 `/dev/key`。
6. 在 `read()` 中通过 `gpiod_get_value()` 读取逻辑电平（按下为 `1`，松开后置位 `atomic_t key_value`）并 `copy_to_user()` 返回给应用层；`write()` 返回 `-EOPNOTSUPP`。
7. 模块出口按逆序释放：`class_unregister()` -> `cdev_del()` -> `unregister_chrdev_region()` -> `gpiod_put()`。

## 编译与上板操作

```bash
# 主机编译并安装到 NFS/lab/modules/
make install

# 交叉编译用户态测试程序（在 2_DriverDevelopment/test_app/key/ 下）
arm-linux-gnueabihf-gcc -O2 -Wall key_test.c -o key_test

# 开发板加载驱动（自动生成 /dev/key）
insmod /mnt/nfs/modules/key.ko

# 运行测试程序（按下 KEY0 会打印 key 0 pressed）
/mnt/nfs/key_test /dev/key

# 卸载驱动
rmmod key
```
