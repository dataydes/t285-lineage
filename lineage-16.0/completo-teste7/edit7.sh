#!/bin/bash
# Puts the camera fixes and the DDR speed fix made after teste 6 in a teste 6 system image.
# usage: edit7.sh system.img build.prop <directory with the built shims>
set -e
IMG=$1 PROP=$2 SHIM=$3 HERE=$(dirname "$(readlink -f "$0")") T=$(mktemp -d)
run() { debugfs -w -R "$1" "$IMG" 2>&1 | grep -vE '^(debugfs|Allocated inode)' || true; }
put() { # file path [mode gid]
    local l; l=$(debugfs -R "ea_get -V $2 security.selinux" "$IMG" 2>/dev/null | tr -d '\0\n'); [ -n "$l" ]
    run "rm $2"; run "write $1 $2"
    for f in "mode 0100${3:-644}" "uid 0" "gid ${4:-0}" "mtime @1230768000" "atime @1230768000" "ctime @1230768000"; do run "sif $2 $f"; done
    printf '%s\0' "$l" > "$T/ctx"; run "ea_set -f $T/ctx $2 security.selinux"
    debugfs -R "dump $2 $T/back" "$IMG" 2>/dev/null; cmp "$1" "$T/back"
}
add() { # file path mode gid: a new file, labelled like the rest of /system
    run "write $1 $2"
    for f in "mode 0100$3" "uid 0" "gid $4" "mtime @1230768000" "atime @1230768000" "ctime @1230768000"; do run "sif $2 $f"; done
    printf 'u:object_r:system_file:s0\0' > "$T/ctx"; run "ea_set -f $T/ctx $2 security.selinux"
    debugfs -R "dump $2 $T/back" "$IMG" 2>/dev/null; cmp "$1" "$T/back"
}
put "$PROP" /build.prop 600
put "$SHIM/camera.sc8830.so" /vendor/lib/hw/camera.sc8830.so
put "$HERE/media_profiles.xml" /etc/media_profiles.xml
put "$HERE/../velocidade/t285-velocidade.sh" /bin/t285-velocidade.sh 755 2000
sh "$HERE/../ram-rapida/build.sh" "$T/t285-ram"
add "$T/t285-ram" /bin/t285-ram 755 2000
add "$HERE/../ram-rapida/t285-ram.rc" /etc/init/t285-ram.rc 644 0
