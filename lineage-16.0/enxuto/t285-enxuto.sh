#!/system/bin/sh
# Disables apps this tablet does not need, or enables them again. The installer writes "ligar" or
# "desligar" in t285-enxuto.modo. Each change is applied once, so an app the user enables again in
# Settings stays enabled. App data is never deleted.
PM=${PM:-/system/bin/pm}
MODO=${MODO:-/system/etc/t285-enxuto.modo}
D=${D:-/data/local/t285-enxuto}
REL=${REL:-/data/media/0/t285-memoria.txt}
ESPERA=${ESPERA:-180}

APPS="com.android.email
com.android.exchange
org.lineageos.lockclock
org.lineageos.weather.provider
org.lineageos.audiofx
org.lineageos.updater
com.android.traceur
com.android.se
com.android.smspush
com.android.managedprovisioning
com.android.onetimeinitializer
com.android.printservice.recommendation"

medir() {
    { echo "=== $1 $(date '+%d/%m %H:%M')"
      grep -E "^(MemTotal|MemFree|MemAvailable|Cached|SwapTotal|SwapFree):" /proc/meminfo
      cat /sys/module/lowmemorykiller/parameters/minfree
      timeout 60 dumpsys -t 50 meminfo | sed -n '/by process:/,/by OOM/p;/^Total RAM/,$p'
    } >> "$REL" 2>&1
    chown 1023:1023 "$REL"; chmod 0664 "$REL"
}

mkdir -p "$D" || exit 1
quer=$(cat "$MODO")
feito=$(cat "$D/estado" 2>/dev/null)
sleep "$ESPERA"

if [ "$quer" = "$feito" ]; then
    # one measurement after each change is enough
    [ -f "$D/medir" ] && { rm -f "$D/medir"; medir "depois de $quer"; }
    exit 0
fi

case "$quer" in
ligar)
    medir "antes de ligar"
    ja=$($PM list packages -d) || exit 1
    for p in $APPS; do
        # leave alone what the user had already disabled, so that undoing does not enable it
        echo "$ja" | grep -qx "package:$p" && continue
        $PM disable-user --user 0 "$p" | grep -q "new state: disabled-user" && echo "$p" >> "$D/lista"
    done ;;
desligar)
    [ -f "$D/lista" ] && while read -r p; do
        $PM enable --user 0 "$p" < /dev/null | grep -q "new state: enabled" || echo "$p" >> "$D/falhou"
    done < "$D/lista"
    # keep only what is still disabled, to try again on the next boot
    if [ -f "$D/falhou" ]; then mv "$D/falhou" "$D/lista"; exit 1; fi
    rm -f "$D/lista" ;;
*) exit 1 ;;
esac
echo "$quer" > "$D/estado"
touch "$D/medir"
sync
