# 0_chrdev - 传统字符设备驱动

本节演示最基础的传统字符设备注册方式（`register_chrdev`），加载后需要手动 `mknod` 创建设备节点。

## 驱动内创建设备的步骤

1. 定义并实现 `file_operations` 结构体（`open`、`read`、`write`、`release`）。
2. 在模块入口调用 `register_chrdev(200, "chrdev", &s_ops)`，静态申请主设备号 `200` 并注册字符设备。
3. 在模块出口调用 `unregister_chrdev(200, "chrdev")` 注销设备。

## 编译与上板操作

```bash
# 主机编译并安装到 NFS/lab/modules/
make install

# 开发板加载驱动并手动创建设备节点
insmod /mnt/nfs/modules/chrdev.ko
mknod /dev/chrdev c 200 0

# 卸载驱动并清理节点
rm /dev/chrdev
rmmod chrdev
```
