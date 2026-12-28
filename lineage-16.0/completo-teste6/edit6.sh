#!/bin/bash
# Adds the Bluetooth and camera shims and the app compile service to a teste 5 system image.
# usage: edit6.sh system.img build.prop <directory with the built shims>
set -e
IMG=$1 PROP=$2 SHIM=$3
HERE=$(dirname "$(readlink -f "$0")")/..
T=$(mktemp -d)
run() { debugfs -w -R "$1" "$IMG" 2>&1 | grep -vE '^(debugfs|Allocated inode)' || true; }
ctx() { debugfs -R "ea_get -V $1 security.selinux" "$IMG" 2>/dev/null | tr -d '\0\n'; }
meta() { # path mode gid context
    for f in "mode $2" "uid 0" "gid $3" "mtime @1230768000" "atime @1230768000" "ctime @1230768000"; do run "sif $1 $f"; done
    printf '%s\0' "$4" > "$T/ctx"; run "ea_set -f $T/ctx $1 security.selinux"
}
put() { run "rm $2" | grep -v 'File not found' || true; run "write $1 $2"; meta "$2" "0100$3" "$4" "$5"; }
S=u:object_r:system_file:s0

put "$PROP" /build.prop 600 0 $S
# keep Samsung's library under a new name and put the shim in its place, same label
for p in "libbt-vendor.so libbt-vendor-sprd.so" "hw/camera.sc8830.so hw/camera.sc8830-sprd.so"; do
    set -- $p
    L=$(ctx /vendor/lib/$1); [ -n "$L" ]
    run "dump /vendor/lib/$1 $T/orig"
    ! grep -qa "t285_bt\|t285_camera" "$T/orig" || { echo "shim already in the image"; exit 1; }
    put "$T/orig" /vendor/lib/$2 644 0 "$L"
    put "$SHIM/${1#hw/}" /vendor/lib/$1 644 0 "$L"
done
put "$HERE/velocidade/t285-velocidade.sh" /bin/t285-velocidade.sh 755 2000 $S
put "$HERE/velocidade/t285-velocidade.rc" /etc/init/t285-velocidade.rc 644 0 $S
