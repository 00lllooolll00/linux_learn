# 9_timer - Linux 内核定时器与 ioctl 控制 LED 驱动

本节基于设备树 `/gpioled` 节点（`led-gpio`，低电平有效）及 Linux 6.12 新版内核定时器 API（`timer_setup` / `from_timer` / `mod_timer` / `timer_delete_sync` / `timer_shutdown_sync`），配合 `unlocked_ioctl` 控制 LED 按可调周期闪烁，并自动创建 `/dev/timer` 设备节点。当前内核 `CONFIG_HZ=100`，1 个 jiffy 为 10 ms。

## 驱动内创建设备的步骤

1. 调用 `of_find_node_by_path("/gpioled")` 查找设备树节点。
2. 调用 `fwnode_gpiod_get_index(of_fwnode_handle(node), "led", 0, GPIOD_OUT_LOW, "timer")` 获取 GPIO 描述符并默认输出逻辑低电平（灯灭），随后调用 `of_node_put()` 释放节点引用。
3. 调用 `alloc_chrdev_region()` 动态申请设备号。
4. 调用 `cdev_init()` 和 `cdev_add()` 注册字符设备。
5. 调用 `class_create("timer")` 和 `device_create()` 自动生成 `/dev/timer`。
6. 调用 `timer_setup(&timer.timer, _timer_cb, 0)` 初始化内核定时器，回调 `_timer_cb()` 中用 `from_timer()` 取回设备结构体、加 `spin_lock_irqsave()` 翻转 LED 状态并读取周期，最后调用 `mod_timer()` 实现周期触发。
7. 实现 `unlocked_ioctl` 响应三个命令（`MAGIC = 0xEF`）：`CMD_CLOSE`（`_IO`）调用 `timer_delete_sync()` 停止定时器、`CMD_OPEN`（`_IO`）按当前周期调用 `mod_timer()` 启动、`CMD_SET`（`_IOW`）通过 `copy_from_user()` 更新周期（>= 10 ms）并重装定时器。
8. `_timer_release()` 在关闭设备时调用 `timer_delete_sync()` 停止定时器并灭灯；模块出口调用 `timer_shutdown_sync()` 彻底销毁定时器，再依次执行 `class_destroy()` -> `cdev_del()` -> `unregister_chrdev_region()` -> `gpiod_put()`。

## 编译与上板操作

```bash
# 主机编译并安装到 NFS/lab/modules/
make install

# 交叉编译用户态测试程序（在 2_DriverDevelopment/test_app/timer/ 下）
arm-linux-gnueabihf-gcc -O2 -Wall timer.c -o timer

# 开发板加载驱动（自动生成 /dev/timer）
insmod /mnt/nfs/modules/timer.ko

# 运行交互式测试程序（支持 open | close | set <ms> | exit）
/mnt/nfs/timer /dev/timer

# 卸载驱动
rmmod timer
```

## 注意事项

- 若出现 `modprobe: short read`，通常是重新编译覆盖 `.ko` 后 NFS 缓存未同步，重新挂载 NFS 或直接用 `insmod` 验证即可。
- `9_timer/timer.c` 中 `_timer_init()` 需确保已调用 `spin_lock_init(&timer.lock)`；`test_app/timer/timer.c` 的 `argc` 检查应与实际传参个数保持一致（常驻交互模式传 `<dev_path>` 即可）。
