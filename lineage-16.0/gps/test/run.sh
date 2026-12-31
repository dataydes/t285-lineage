#!/bin/sh
# ./run.sh <extracted system> <chroot with qemu registered in binfmt_misc>
# Runs the service against test/fake-driver.c in three cases, at the same time.
D=$(cd "$(dirname "$0")" && pwd); SYS=$1 R=$2; T=$R/data/t
CFLAGS_GPS='-DDRIVER="/data/t/fake.so" -DLINGER_S=2 -DREADY_S=4' sh $D/../build.sh $SYS $T/gps-fake || exit 1
clang --target=armv7a-linux-androideabi28 -mfloat-abi=softfp -mthumb -Os -w -ffreestanding -fPIC -nostdlib -shared -fuse-ld=lld \
  -Wl,--unresolved-symbols=ignore-all -o $T/fake.so $D/fake-driver.c $SYS/lib/libc.so $SYS/lib/liblog.so || exit 1
chmod 777 $T
for m in ok crash mudo; do
  echo $m > $T/modo-$m; chmod 666 $T/modo-$m
  MODO=/data/t/modo-$m timeout 60 chroot $R /system/bin/env LD_PRELOAD=/data/t/log.so /data/t/gps-fake --teste 5 > $T/$m.txt 2>&1 &
done
wait
for m in ok crash mudo; do echo "== $m"; cat $T/$m.txt; done
