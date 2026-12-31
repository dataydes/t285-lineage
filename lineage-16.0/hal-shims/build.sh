#!/bin/sh
# Builds the two shims with clang + lld against the libraries of an extracted
# system image.   ./build.sh <extracted system> <output directory>
set -e
SYS=$1 OUT=$2 D=$(dirname "$0")
CC="clang --target=armv7a-linux-androideabi28 -mfloat-abi=softfp -mthumb -Os -Wall -Wextra -Werror
 -ffreestanding -fno-builtin -fPIC -fvisibility=hidden -fstack-protector-strong -nostdlib -shared
 -fuse-ld=lld -Wl,-z,relro,-z,now,--hash-style=both,--no-undefined,--build-id=none,-s -I$D"
LIBS="$SYS/lib/libc.so $SYS/lib/libdl.so $SYS/lib/liblog.so"
$CC $CFLAGS_BT -Wl,-soname,libbt-vendor.so -o "$OUT/libbt-vendor.so" "$D/libbt-vendor.c" $LIBS
[ ! -f "$D/camera.sc8830.c" ] ||
$CC -O2 -mfpu=neon $CFLAGS_CAM -Wl,-soname,camera.sc8830.so -o "$OUT/camera.sc8830.so" "$D/camera.sc8830.c" $LIBS
