#!/bin/sh
# ./run-cam.sh <extracted system> <chroot with qemu as /q>
set -e
D=$(cd "$(dirname "$0")" && pwd); SYS=$1 R=$2; T=$R/data/t; mkdir -p "$T"
CFLAGS_CAM='-DORIG_LIB="/data/t/cam-hal.so"' "$D/../build.sh" "$SYS" "$T"
C="clang --target=armv7a-linux-androideabi28 -mfloat-abi=softfp -mthumb -Os -w -ffreestanding -fPIC -nostdlib -fuse-ld=lld"
L="$SYS/lib/libc.so $SYS/lib/libdl.so $SYS/lib/liblog.so"
$C -shared -o "$T/cam-hal.so" "$D/cam-hal.c" $L
$C -pie -Wl,--dynamic-linker=/system/bin/linker -o "$T/cam-test" "$D/cam-test.c" $L
chroot "$R" /q /data/t/cam-test /data/t/camera.sc8830.so /data/t/cam-hal.so
