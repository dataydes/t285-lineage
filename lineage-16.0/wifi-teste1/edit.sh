set -e
IMG=$1 B=$2
put(){ # local path mode gid ctx : replace a file and restore mode/owner/time/SELinux label
 debugfs -w -f - "$IMG" >/dev/null 2>/tmp/dbg <<C
rm $2
write $1 $2
sif $2 mode 0100$3
sif $2 uid 0
sif $2 gid $4
sif $2 mtime @1230768000
sif $2 atime @1230768000
sif $2 ctime @1230768000
C
 printf '%s\0' "$5" > /tmp/ctx; debugfs -w -R "ea_set -f /tmp/ctx $2 security.selinux" "$IMG" 2>>/tmp/dbg; grep -v '^debugfs' /tmp/dbg || true; }
put $B/sdcard /bin/sdcard 755 2000 u:object_r:sdcardd_exec:s0
put $B/build.prop /build.prop 600 0 u:object_r:system_file:s0
put $B/manifest.xml /vendor/manifest.xml 644 0 u:object_r:vendor_configs_file:s0
for f in /etc/init/rild.rc /vendor/etc/init/rild.legacy.rc /etc/permissions/android.hardware.telephony.gsm.xml; do debugfs -w -R "rm $f" "$IMG" 2>/dev/null; done
