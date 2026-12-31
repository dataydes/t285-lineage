#!/bin/sh
# ./run-bt.sh <extracted system> <chroot with qemu as /q> : builds and runs the Bluetooth test
set -e
D=$(cd "$(dirname "$0")" && pwd); SYS=$1 R=$2; T=$R/data/t; mkdir -p "$T"
CFLAGS_BT='-DORIG_LIB="/data/t/chip.so" -DBTWRITE="/data/t/btwrite"' "$D/../build.sh" "$SYS" "$T"
C="clang --target=armv7a-linux-androideabi28 -mfloat-abi=softfp -mthumb -Os -Wno-unused-result -ffreestanding -fPIC -nostdlib -fuse-ld=lld"
L="$SYS/lib/libc.so $SYS/lib/libdl.so $SYS/lib/liblog.so"
$C -shared -o "$T/chip.so" "$D/bt-chip.c" $L
$C -pie -Wl,--dynamic-linker=/system/bin/linker -o "$T/bt-test" "$D/bt-test.c" $L
: > "$T/btwrite"
echo "== without the shim"; chroot "$R" /q /data/t/bt-test /data/t/chip.so || true
echo "== with the shim"; chroot "$R" /q /data/t/bt-test /data/t/libbt-vendor.so
echo "btwrite: $(cat "$T/btwrite")"
