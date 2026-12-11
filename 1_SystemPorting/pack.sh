#!/usr/bin/env bash
set -euo pipefail

# 定位目录，保证在任意工作路径下执行均可找到工程文件
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
LEARN_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

UBOOT_IMX="${UBOOT_IMX:-$SCRIPT_DIR/NXP_UBoot/build/u-boot-dtb.imx}"
ZIMAGE="${ZIMAGE:-$SCRIPT_DIR/NXP_Linux/build/arch/arm/boot/zImage}"
# 默认先使用当前验证通过的设备树；待 Linux DTS 改完后可通过 DTB=... 或第一参数指定
DTB="${1:-${DTB:-$LEARN_DIR/TFTP/uboot.dtb}}"
ROOTFS_DIR="${ROOTFS_DIR:-$LEARN_DIR/NFS/rootfs}"
OUT_IMG="${OUT_IMG:-$SCRIPT_DIR/alientek-system.img}"

for f in "$UBOOT_IMX" "$ZIMAGE" "$DTB"; do
    if [ ! -f "$f" ]; then
        echo "错误：找不到输入文件 $f" >&2
        exit 1
    fi
done
if [ ! -d "$ROOTFS_DIR" ]; then
    echo "错误：找不到 rootfs 目录 $ROOTFS_DIR" >&2
    exit 1
fi

echo "输入镜像:"
echo "  U-Boot : $UBOOT_IMX"
echo "  zImage : $ZIMAGE"
echo "  DTB    : $DTB"
echo "  Rootfs : $ROOTFS_DIR"

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

# 1. 制作 FAT32 启动分区镜像 (64MiB = 131072 扇区，避免不满足 FAT32 最小簇数)
truncate -s 64M "$WORK/boot.vfat"
mkfs.vfat -F 32 -n BOOT "$WORK/boot.vfat" >/dev/null
mcopy -i "$WORK/boot.vfat" "$ZIMAGE" ::zImage
mcopy -i "$WORK/boot.vfat" "$DTB"    ::imx6ull-alientek-emmc.dtb

# 2. 用 tar 跳过运行时 root 权限历史文件，再通过 fakeroot 打成 root:root 属主的 EXT4 镜像 (128MiB)
mkdir -p "$WORK/rootfs"
tar -C "$ROOTFS_DIR" --exclude='./.ash_history' --exclude='./.helix' -cf - . | tar -C "$WORK/rootfs" -xf -
truncate -s 128M "$WORK/rootfs.ext4"
fakeroot bash -c "
    chown -R 0:0 '$WORK/rootfs'
    [ -f '$WORK/rootfs/bin/busybox' ] && chmod 4755 '$WORK/rootfs/bin/busybox'
    mkfs.ext4 -q -F -d '$WORK/rootfs' -L rootfs '$WORK/rootfs.ext4'
"

# 3. 拼装 200MiB 整盘镜像: 8MiB 保留区(含 MBR + 1KB处 U-Boot) + 64MiB FAT32 + 128MiB EXT4
truncate -s 200M "$OUT_IMG"
sfdisk -q "$OUT_IMG" <<'EOF'
label: dos
unit: sectors

start=16384,  size=131072, type=c, bootable
start=147456, size=262144, type=83
EOF

dd if="$UBOOT_IMX"        of="$OUT_IMG" bs=1k  seek=1      conv=notrunc status=none
dd if="$WORK/boot.vfat"   of="$OUT_IMG" bs=512 seek=16384  conv=notrunc status=none
dd if="$WORK/rootfs.ext4" of="$OUT_IMG" bs=512 seek=147456 conv=notrunc status=none

echo "打包完成: $OUT_IMG ($(du -h "$OUT_IMG" | cut -f1))"
