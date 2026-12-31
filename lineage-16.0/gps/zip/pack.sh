#!/bin/sh
# ./pack.sh <extracted system of teste 7> <output.zip>
set -e
H=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); M=$W/META-INF/com/google/android
mkdir -p $W/system $M
sh $H/../build.sh "$1" $W/system/t285-gps
cp $H/t285-gps.rc $W/system/
(cd $W/system && md5sum t285-gps t285-gps.rc > lista.md5)
cp $H/update-binary $M/; echo '# dummy' > $M/updater-script
find $W -exec touch -d '2009-01-01 00:00:00 UTC' {} +
Z=$(readlink -f "$2"); rm -f "$Z"
(cd $W && TZ=UTC zip -qXD9 "$Z" META-INF/com/google/android/update-binary META-INF/com/google/android/updater-script system/*)
rm -rf $W
