#!/bin/bash
# Puts the speed script that opens no app in a teste 8 system image.
# usage: edit9.sh system.img build.prop
set -e
IMG=$1 PROP=$2 HERE=$(dirname "$(readlink -f "$0")") T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
run() { debugfs -w -R "$1" "$IMG" 2>&1 | grep -vE '^(debugfs|Allocated inode)' || true; }
label() { debugfs -R "ea_get -V $1 security.selinux" "$IMG" 2>/dev/null | tr -d '\0\n'; }
exists() { debugfs -R "stat $1" "$IMG" 2>/dev/null | grep -q '^Inode:'; }
grava() { # file path mode gid label
    run "write $1 $2"
    for f in "mode 0100$3" "uid 0" "gid $4" "mtime @1230768000" "atime @1230768000" "ctime @1230768000"; do run "sif $2 $f"; done
    printf '%s\0' "$5" > "$T/ctx"; run "ea_set -f $T/ctx $2 security.selinux"
    debugfs -R "dump $2 $T/back" "$IMG" 2>/dev/null; cmp "$1" "$T/back"
    [ "$(label "$2")" = "$5" ]
}
troca() { # file path mode [gid]: replaces a file and keeps its label
    local l; l=$(label "$2"); [ -n "$l" ]; exists "$2"
    run "rm $2"; grava "$1" "$2" "$3" "${4:-0}" "$l"
}
troca "$PROP" /build.prop 600
troca "$HERE/../velocidade/t285-velocidade.sh" /bin/t285-velocidade.sh 755 2000
