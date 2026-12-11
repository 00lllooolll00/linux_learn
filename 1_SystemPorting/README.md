# i.MX6ULL 阿尔法 V2.4 现代嵌入式 Linux 移植笔记

> 适用环境：正点原子阿尔法 V2.4（`MCIMX6Y2CVM08AB` / 512MB DDR3 / 8GB eMMC）+ CachyOS 宿主机  
> 目标：基于现代 Linux 架构（Device Tree + Driver Model），完整走通 **U-Boot (`lf_v2026.04`) → Linux (`6.12.49`) → BusyBox (`1_38_0`) NFS Rootfs**。

---

## 一、全局架构与硬件/宿主机基准

### 1.1 四大启动组件分工

```text
[Boot ROM] ──▶ [U-Boot (u-boot-dtb.imx)] ──▶ [Linux zImage + *.dtb] ──▶ [BusyBox Rootfs]
                    │                                   │                       │
         初始化 DDR/存储/网卡               接管 CPU/外设驱动          提供 /sbin/init、sh
         通过 TFTP 拉取内核与设备树         依据 bootargs 挂载根文件系统     与常用用户态 CLI 工具
```

- **两阶段 Bootloader**：SoC 片内 SRAM 太小，无法直接装下完整 U-Boot；因此需要第一阶段先运行极小代码（SPL / NXP DCD+Plugin）初始化外部 512MB DDR3，再把完整 U-Boot 搬进 DDR3 运行。
- **TFTP vs NFS**：
  - **TFTP**（单次传输小文件）：开机时 U-Boot 把 `zImage` 和 `.dtb` 拉进板子内存，不支持权限/软链接/挂载。
  - **NFS**（网络文件系统）：Linux 启动后把宿主机 `NFS/rootfs` 整棵树映射成自己的 `/` 根目录，支持软链接、权限及宿主机编译后板端免拷贝直接运行。

### 1.2 阿尔法 V2.4 硬件关键差异（相对 NXP 官方 EVK）

| 模块 | NXP 官方 EVK | 正点原子阿尔法 V2.4 实板 |
| :--- | :--- | :--- |
| 扩展芯片 | 带 `74HC595`（占用 `spi-4`） | **无 `74HC595`**，必须删除 `spi-4` 释放 `GPIO5_IO07/08` |
| 网卡 PHY | Micrel KSZ8081 | **双百兆 `SR8201F`**（RTL8201F 兼容，Realtek PHY 驱动） |
| 网卡复位与地址 | 依赖 74HC595 复位 | `ENET1`: `GPIO5_IO07` 低电平复位，MDIO 地址 **`2`**（⚠️ `0` 是广播地址）<br>`ENET2`: `GPIO5_IO08` 低电平复位，MDIO 地址 **`1`**，共享基址 `0x020b4000`<br>低电平复位建议 `20ms` + `150ms` post-delay |
| 4.3 寸 LCD | EVK 屏幕参数 | **`ATK-4384`** (`800x480@60Hz`, `31MHz`, `H:40/88/48`, `V:32/13/3`, `pixelclk-active=<0>`) |
| 触摸与复位脚 | `GPIO5_IO09` 作 LCD 复位 | **无 LCD 复位脚**，`SNVS_TAMPER9`（`GPIO5_IO09`）实为电容触摸复位 `CT_RST`；背光 `GPIO1_IO08` |

### 1.3 宿主机服务配置（CachyOS）

- **有线直连网卡**：NetworkManager `"有线连接 1"`（`enp55s0`）固定静态 IP **`192.168.1.5/24`**，清空网关/DNS 并开启 `ipv4.never-default yes`（防止抢走宿主默认上网路由）；开发板 IP 为 **`192.168.1.50`**；`ufw` 已放行 `192.168.1.50` 全部流量。
- **TFTP 服务**（`tftpd.service`）：
  - `/etc/conf.d/tftpd` 配置：`TFTPD_ARGS="--user n1netynine99 --secure /home/n1netynine99/WorkSpace/Linux/Learn/TFTP"`
  - *踩坑备注*：因 `/home/n1netynine99` 权限为 `710`，必须显式加 `--user n1netynine99`，否则 `in.tftpd` 默认切到 `nobody` 会无权限访问目录。
- **NFS 服务**（`nfs-server.service`）：
  - `/etc/exports` 追加：`/home/n1netynine99/WorkSpace/Linux/Learn/NFS 192.168.1.0/24(rw,sync,no_subtree_check,no_root_squash)`
  - *踩坑备注*：现代宿主机内核**默认不支持 NFSv2**，U-Boot `bootargs` 里必须明确写 `nfsvers=3,tcp`。

---

## 二、U-Boot 移植（`./NXP_UBoot`）

基于 NXP `lf_v2026.04` 移植（分支 `alientek_imx6ull_emmc`）。

### 2.1 核心移植文件清单

- **板级与配置文件**：
  - `board/alientek/common/{Makefile,mmc.c}`（从 `board/nxp/common/` 复制）
  - `board/alientek/mx6ull_alientek_emmc/`（`Kconfig`, `MAINTAINERS`, `Makefile`, `imximage.cfg`, `imximage_lpddr2.cfg`, `mx6ull_alientek_emmc.c`, `plugin.S`）
  - `arch/arm/mach-imx/mx6/Kconfig`：挂载 `board/alientek/mx6ull_alientek_emmc/Kconfig`
  - `include/configs/mx6ull_alientek_emmc.h`、`configs/mx6ull_alientek_emmc_defconfig`
- **设备树采用“引用 EVK + 局部覆写/删除”**：
  - `arch/arm/dts/imx6ull-alientek-emmc.dts`：`#include "imx6ull-14x14-evk-emmc.dts"`
    - `/delete-node/ spi-4`、`regulator-can-3v3`，禁用 `can1`、`can2`、`ov5640`、`csi`；
    - 重写 `&fec1`、`&fec2` 加入 `GPIO5_IO07/08` 低电平复位与 `&iomuxc` 引脚组；
    - 覆写 `&timing0` 为 `ATK-4384`（`800x480@60Hz`）时序。
    - *注意*：若要让 `ENET1`（`eth0`）稳定独立识别，需确保 `ethphy0` 使用真实 MDIO 地址 `@2`（`reg = <2>`，避免 `@0` 广播冲突）。
  - `arch/arm/dts/imx6ull-alientek-emmc-u-boot.dtsi`：`#include "imx6ull-14x14-evk-u-boot.dtsi"`
    - *U-Boot 专属概念*：`bootph-all;` 标记节点在重定位/早期阶段不能被 `fdtgrep` 裁剪（需同时标注祖先总线节点如 `&soc`、`&aips2`、`&iomuxc`）。
- **板级 C 代码与 `defconfig` 关键改动**：
  - `mx6ull_alientek_emmc.c`：`board_phy_config()` 中移除向 `0x1f` 写入 `0x8190`（`SR8201F` 中 `0x1f` 是页选择寄存器，误写会导致 PHY 失灵）；`setup_lcd()` 中注释 `IMX_GPIO_NR(5, 9)` 复位，仅保留 `IMX_GPIO_NR(1, 8)` 背光。
  - `mx6ull_alientek_emmc_defconfig`：启用 `CONFIG_PHY_REALTEK=y`、`CONFIG_NET_RANDOM_ETHADDR=y`、`CONFIG_CMD_MII=y`、`CONFIG_CMD_MDIO=y`、`CONFIG_FEC_MXC_SHARE_MDIO=y`、`CONFIG_FEC_MXC_MDIO_BASE=0x020b4000`、`CONFIG_ETHPRIME="eth1"`。

### 2.2 构建与烧录（`./NXP_UBoot/justfile`）

```bash
cd ./NXP_UBoot

# 宿主机若装有 OpenSSL 4，构建 U-Boot 工具链需注入 OpenSSL 3 pkgconfig（已写进 justfile）
just rebuild          # clean -> mx6ull_alientek_emmc_defconfig -> bear -- make -j...
just flash /dev/sdX   # 安全检查后以 bs=1k seek=1 烧录 build/u-boot-dtb.imx
```

---

## 三、Linux 内核配置与调试流（`./NXP_Linux`）

基于 NXP 下游内核 `lf-6.12.y`（`6.12.49`，tag `lf-6.12.49-2.2.0`，分支 `alientek_imx6ull_emmc`）。

### 3.1 常见概念快速回顾

- **为什么 ARM DTS 在 `arch/arm/boot/dts/nxp/imx/`？**
  - `boot/` 存放所有“启动交付物”（`zImage` 与不编进镜像的 `.dtb`）；社区在 6.5 后将扁平的 `arch/arm/boot/dts/` 改为按厂商 + 芯片家族分目录（NXP 下有 `imx/`、`lpc/`、`ls/`、`mxs/`、`vf/`）。
- **NXP 仓库 vs Torvalds 主线**：NXP 仓库以主线 `6.12.49` 为底座，叠加原厂补丁（`LF-*`）、细分 EVK 设备树与部分下游框架（如 `FB_MXC_DISP_FRAMEWORK`）。
- **Bootlin `i.MX93 (arm64)` 手册与 `i.MX6ULL (arm32)` 对照**：
  - `arm64` 共用巨型 `defconfig` 需逐个关闭别家 SoC；ARM32 的 `imx_v7_defconfig` 已精简为 i.MX 专用，直接派生 `arch/arm/configs/imx6ull_alientek_defconfig` 即可。
  - 网口驱动：`DWMAC_IMX8` ➜ **`CONFIG_FEC=y` + `CONFIG_REALTEK_PHY=y`**。
  - 熔丝驱动：`NVMEM_IMX_OCOTP_ELE` ➜ **`CONFIG_NVMEM_IMX_OCOTP=y`**。
  - NFS 启动必须内置 **`<*>`（`=y`）** 而非 `<M>`：`CONFIG_IP_PNP=y`、`CONFIG_IP_PNP_DHCP=y`、`CONFIG_NFS_FS=y`、`CONFIG_ROOT_NFS=y`、`CONFIG_DEVTMPFS=y`、`CONFIG_DEVTMPFS_MOUNT=y`。
  - 显示保留：`CONFIG_FB=y`、`CONFIG_FB_MXS=y`、`CONFIG_DRM=y`、`CONFIG_BACKLIGHT_PWM=y`（关闭 `MEDIA_SUPPORT` 与 `BT` 均不影响 LCD）。
- **U-Boot DTS vs Linux DTS**：U-Boot 只关注启动必需硬件；Linux 需逐步描述全板外设且 Binding 校验更严，但不必一天全写完，应先保串口 + 存储 + 网卡通畅，再逐个外设增量点亮。

### 3.2 配置文件规则与 `NXP_Linux/justfile` 日常闭环

- **三态符号**：`<*>` / `=y`（编进 `zImage`），`<M>` / `=m`（编成 `.ko` 模块），`< >` / `# CONFIG_XXX is not set`（不编译；**千万不要手写 `=n` 或直接删行**）。
- **`olddefconfig` vs `savedefconfig`**：
  - `olddefconfig`：基于当前 `build/.config` 整理依赖、新项静默取默认值，输出合法的完整 `build/.config`。
  - `savedefconfig`：将完整 `build/.config`（7000+ 行）浓缩为只含最小差异的 `build/defconfig`（~540 行），方便拷回 `arch/arm/configs/imx6ull_alientek_defconfig` 存进 Git。
- **注意隔离构建**：所有命令均使用 `O=build`；若误在源码根目录漏加 `O=build` 跑了 `make`，会污染根目录 `.config` 和 `include/config/` 导致 `O=build` 拒绝构建，在源码根执行 `make mrproper` 即可安全清理（不会删 `build/` 与 `arch/arm/configs/`）。

```bash
cd ./NXP_Linux

# 1. 配置修改（二选一：命令行工具或 GUI）
just set --disable CONFIG_MEDIA_SUPPORT --disable CONFIG_BT   # 自动处理 "=y" / "is not set"
just set --enable CONFIG_REALTEK_PHY
just set --state CONFIG_REALTEK_PHY
# 或: just xconfig （Ctrl+F 查找，Options 里可勾 Show All Options / Show Debug Info）

# 2. 整理依赖并增量编译 zImage + compile_commands.json
just olddefconfig && just build

# 3. 导出最小 defconfig 存档
just savedefconfig
cp build/defconfig arch/arm/configs/imx6ull_alientek_defconfig

# 4. 单编某一颗设备树（比全量 dtbs 快得多，自动先跑 gcc -E 展开宏再调用 dtc）
make O=build ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- nxp/imx/imx6ull-14x14-evk-emmc.dtb
```

---

## 四、BusyBox 编译与 Rootfs 制作（`./BusyBox` → `../NFS/rootfs`）

采用官网源码 `1_38_0`（分支 `alientek_imx6ull_emmc`），通过工具链动态库方式构建。

### 4.1 为什么选动态链接 + 拷贝 `.so`？

1. CachyOS 上安装的 `arm-linux-gnueabihf-gcc-bin 15.2` 工具链默认只带动态 `.so`（无 `libc.a`、`libm.a`、`libresolv.a`），因此 `CONFIG_STATIC=y` 会链接失败。
2. 每次调用 `make` 都必须带上 `ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf-`（否则会误用宿主机 x86-64 GCC 编出 x86 目标文件并在新内核头文件 `pkt_sched.h` 下报错）；现已封装在 `./BusyBox/justfile` 中：

```bash
cd ./BusyBox
just rebuild && just install   # 使用 defconfig 编出动态版并安装至 ../NFS/rootfs
```
*(安装结束提示 `setuid root` 为正常提醒：开发板默认以 root 运行可忽略，将来多用户量产打包再设 `4755`。)*

### 4.2 补齐 `../NFS/rootfs` 骨架与运行库

1. **拷贝交叉工具链动态运行库**（解决 `Kernel panic: No working init found`）并建立挂载点目录：
   ```bash
   cd ../NFS/rootfs
   mkdir -p lib dev proc sys tmp mnt root etc/init.d
   cp -a /usr/arm-none-linux-gnueabihf/libc/lib/*.so* lib/
   ```
2. **创建 `etc/inittab`**（`/sbin/init` 总调度表，绑定 `ttymxc0` 以支持 `Ctrl+C` 作业控制，避免 `can't access tty` 警告）：
   ```ini
   ::sysinit:/etc/init.d/rcS
   ttymxc0::respawn:-/bin/sh
   ::ctrlaltdel:/sbin/reboot
   ::shutdown:/bin/umount -a -r
   ```
3. **创建 `etc/init.d/rcS`**（开机初始化脚本，务必 `chmod +x etc/init.d/rcS`）：
   ```sh
   #!/bin/sh
   mount -t proc proc /proc
   mount -t sysfs sysfs /sys
   ```

### 4.3 宿主机交叉编译应用程序直跑测试

```bash
arm-linux-gnueabihf-gcc -O2 -Wall hello.c -o /home/n1netynine99/WorkSpace/Linux/Learn/NFS/rootfs/root/hello
file /home/n1netynine99/WorkSpace/Linux/Learn/NFS/rootfs/root/hello
arm-linux-gnueabihf-readelf -d /home/n1netynine99/WorkSpace/Linux/Learn/NFS/rootfs/root/hello | grep NEEDED
```
随后直接在开发板串口终端运行 `/root/hello`（若有新依赖 `.so`，从工具链目录补拷进 `NFS/rootfs/lib/` 即可）。

---

## 五、常用命令行与踩坑备忘

### 5.1 U-Boot 串口联调命令

```text
# 配置板子网络与环境变量
=> setenv ipaddr 192.168.1.50
=> setenv serverip 192.168.1.5
=> setenv bootargs "console=ttymxc0,115200 root=/dev/nfs nfsroot=192.168.1.5:/home/n1netynine99/WorkSpace/Linux/Learn/NFS/rootfs,nfsvers=3,tcp rw ip=192.168.1.50:192.168.1.5:192.168.1.1:255.255.255.0::eth0:off"
=> saveenv

# TFTP 拉取内核与设备树并启动（⚠️ i.MX6ULL 串口是 ttymxc0，不要误写 i.MX93 的 ttyLP0）
=> tftp 0x80800000 zImage
=> tftp 0x83000000 <你的板卡>.dtb
=> bootz 0x80800000 - 0x83000000
```
*(小技巧：网线插在 ENET2 时把 `bootargs` 里的 `eth0` 改为 `eth1`；把 `tftp ...; bootz ...` 存进 `bootcmd` 后，改完 `.dtb` 在板端执行 `reboot` 约 5 秒自动拉取新树重进系统。)*

### 5.2 开发板 Linux 常用排错与 `/sys` 实操

- **虚文件系统分工**：
  - `/dev`：数据流/块设备通道（串口 `/dev/ttymxc0`、显存 `/dev/fb0`、eMMC `/dev/mmcblk1`）
  - `/proc`：内核运行状态与进程信息（`ps`、`/proc/interrupts`）
  - `/sys`：硬件拓扑与单值参数面板（`bus/` 查驱动绑定、`firmware/devicetree/base/model` 验设备树、`class/` 直接读写外设）
- **通过 `sysfs` 直接控硬件**：写特权文件时不要用 `sudo echo >`（重定向由普通 shell 打开），要用管道 **`echo 3 | sudo tee ...`**（误敲 `>` 会把 `sudo ...` 写进本地同名文件）。
- **消除开机 60 秒固件等待**：最小 BusyBox 无 `udev` 时，`CONFIG_FW_LOADER_USER_HELPER_FALLBACK=y` 会触发 `sysfs fallback` 干等 60 秒才退回 ROM 固件；在内核里禁用它（和 `FW_LOADER_USER_HELPER`）即可消除等待。
- **不重启调试驱动**：驱动代码（非 `.dtb` 硬件拓扑）编译成 `<M>`（`.ko`）放进 `NFS/rootfs/root/`，在板端用 `rmmod` / `insmod` 毫秒级热更新。

### 5.3 宿主机 CLI 与 Git 备忘

- **终端突然变成 `├ ─ ┐ ≤ ±` VT100 框线乱码**：执行 **`reset`** 或 **`printf '\017\033(B'`** 恢复。
- **`fd` 搜索编译产物**：`build/` 默认被 `.gitignore` 忽略，必须加 `-I` 且路径放模式之后，如 `fd -t f -I zImage build`。
- **Git 子模块坑**：
  - `git submodule add --depth 1 -b <branch>` 会忽略 `-b` 错拉默认分支，应先 `git clone --depth 1 -b <branch>` 再 `git submodule add`；
  - 将本地 `--depth 1` 浅克隆推向空 GitHub 仓库会因缺父对象报 `did not receive expected object`，需用 `git checkout --orphan` 建无历史起点提交，或 `git fetch --unshallow` 补齐历史后再推；
  - `git add <submodule路径>` **末尾不能带斜杠 `/`**。
