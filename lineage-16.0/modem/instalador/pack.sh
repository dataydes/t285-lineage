#!/bin/sh
# ./pack.sh <libril.so> <system directory of teste 7> <telephony.gsm.xml from v3> <output.zip>
set -e
H=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); N=$W/system; M=$W/META-INF/com/google/android
mkdir -p $N $M
clang --target=armv7a-linux-androideabi28 -marm -Os -Wall -Wextra -Werror -ffreestanding -fno-builtin -fno-stack-protector \
  -nostdlib -static -fuse-ld=lld -Wl,--build-id=none,-s -o $N/t285-rild $H/t285-rild.c
cp "$1" $N/libril.so; cp $H/manifest.xml $H/t285-rild.rc $N/; cp "$3" $N/telephony.gsm.xml
md5sum < "$2/vendor/lib/libril.so" > $N/libril-original.md5
md5sum < "$2/vendor/manifest.xml" > $N/manifest-original.md5
(cd $N && md5sum * > $W/l && mv $W/l lista.md5)
cp $H/update-binary $M/; echo '# dummy' > $M/updater-script
find $W -exec touch -d '2009-01-01 00:00:00 UTC' {} +
Z=$(readlink -f "$4"); (cd $W && TZ=UTC zip -qXD9 "$Z" META-INF/com/google/android/update-binary META-INF/com/google/android/updater-script system/*)
