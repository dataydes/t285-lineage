#!/bin/sh
# ./build.sh <output file>
clang --target=armv7a-linux-androideabi28 -marm -Os -Wall -Wextra -Werror -ffreestanding -fno-builtin -fno-stack-protector \
  -nostdlib -static -fuse-ld=lld -Wl,--build-id=none,-s -o "$1" "$(dirname "$0")/t285-ram.c"
