#!/bin/bash
# Puts the modem, the GPS and the video sound fix in a teste 7 system image.
# usage: edit8.sh system.img build.prop <system directory of the modem ZIP> <system directory of the GPS ZIP>
set -e
IMG=$1 PROP=$2 MODEM=$3 GPS=$4 HERE=$(dirname "$(readlink -f "$0")") T=$(mktemp -d)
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
troca() { # file path mode: replaces a file and keeps its label
    local l; l=$(label "$2"); [ -n "$l" ]; exists "$2"
    run "rm $2"; grava "$1" "$2" "$3" 0 "$l"
}
novo() { # file path mode gid label: the file must not exist yet
    if exists "$2"; then echo "$2 already exists" >&2; exit 1; fi
    grava "$@"
}
SF=u:object_r:system_file:s0
troca "$PROP" /build.prop 600
troca "$HERE/audio_policy_configuration.xml" /etc/audio_policy_configuration.xml 644
# modem
troca "$MODEM/libril.so" /vendor/lib/libril.so 644
troca "$MODEM/manifest.xml" /vendor/manifest.xml 644
novo "$MODEM/telephony.gsm.xml" /etc/permissions/android.hardware.telephony.gsm.xml 644 0 $SF
novo "$MODEM/t285-rild" /bin/t285-rild 755 2000 $SF
novo "$MODEM/t285-rild.rc" /etc/init/t285-rild.rc 644 0 $SF
# GPS
novo "$GPS/t285-gps" /vendor/bin/hw/android.hardware.gnss@1.0-service 755 2000 u:object_r:hal_gnss_default_exec:s0
novo "$GPS/t285-gps.rc" /etc/init/t285-gps.rc 644 0 $SF
