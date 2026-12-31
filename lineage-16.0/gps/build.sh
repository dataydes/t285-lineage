#!/bin/sh
# ./build.sh <extracted system> <output file>      clang + lld, no NDK
set -e
SYS=$1 D=$(dirname "$0")
clang $CFLAGS_GPS --target=armv7a-linux-androideabi28 -mfloat-abi=softfp -mthumb -Os -Wall -Wextra -Werror \
  -Wno-builtin-requires-header -Wno-incompatible-library-redeclaration \
  -ffreestanding -fno-builtin -fPIC -fvisibility=hidden -fstack-protector-strong -nostdlib -pie -fuse-ld=lld \
  -Wl,--export-dynamic,--dynamic-linker=/system/bin/linker,-z,relro,-z,now,--hash-style=both,--build-id=none,-s \
  -o "$2" "$D/t285-gps.c" "$SYS"/lib/libc.so "$SYS"/lib/libdl.so "$SYS"/lib/liblog.so \
  "$SYS"/lib/libhidltransport.so "$SYS"/lib/android.hardware.gnss@1.0.so
