#!/bin/bash
# Adds every fix since teste 2, and F-Droid, to a system image that already has teste 1 and 2.
# usage: edit5.sh system.img build.prop F-Droid.apk
set -e
IMG=$1 PROP=$2 APK=$3
HERE=$(dirname "$(readlink -f "$0")")/..
T=$(mktemp -d)
CERT=43238d512c1e5eb2d6569f4a3afbf5523418b82e0a3ed1552770abb9a9c9ccab
SIGNERS=$(apksigner verify --min-sdk-version 28 --print-certs "$APK" 2>/dev/null)
[ "$(echo "$SIGNERS" | sed -n 's/.*certificate SHA-256 digest: //p')" = $CERT ] || { echo "F-Droid signature does not match"; exit 1; }

run() { debugfs -w -R "$1" "$IMG" 2>&1 | grep -vE '^(debugfs|Allocated inode)' || true; }
meta() { # path mode gid context
    for f in "mode $2" "uid 0" "gid $3" "mtime @1230768000" "atime @1230768000" "ctime @1230768000"; do run "sif $1 $f"; done
    printf '%s\0' "$4" > "$T/ctx"; run "ea_set -f $T/ctx $1 security.selinux"
}
put() { run "rm $2" | grep -v 'File not found' || true; run "write $1 $2"; meta "$2" "0100$3" "$4" "$5"; }
dir() { run "mkdir $1"; meta "$1" 040755 0 u:object_r:system_file:s0; }
S=u:object_r:system_file:s0

put "$PROP" /build.prop 600 0 $S
for n in configure calibration; do
    run "symlink /etc/connectivity_$n.ini /vendor/etc/connectivity_$n.ini"
    meta /etc/connectivity_$n.ini 0120777 0 $S
done
put "$HERE/wifi-teste4/t285-rota.sh" /bin/t285-rota.sh 755 2000 $S
put "$HERE/wifi-teste4/t285-rota.rc" /etc/init/t285-rota.rc 644 0 $S
put "$HERE/navegador-fix/t285-navegador.rc" /etc/init/t285-navegador.rc 644 0 $S
put "$HERE/bluetooth-fix/t285-bluetooth.rc" /etc/init/t285-bluetooth.rc 644 0 $S

# A normal system app, not a privileged one: this ROM refuses to boot when a privileged app
# asks for a permission that is not on its list.
unzip -p "$APK" lib/armeabi-v7a/libandroidx.graphics.path.so > "$T/lib.so"
for d in /app/FDroid /app/FDroid/lib /app/FDroid/lib/arm; do dir $d; done
put "$APK" /app/FDroid/FDroid.apk 644 0 $S
put "$T/lib.so" /app/FDroid/lib/arm/libandroidx.graphics.path.so 644 0 $S
