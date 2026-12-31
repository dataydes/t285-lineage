#!/system/bin/sh
# Offers the GPS to the running Android without installing it.   sh t285-gps-teste2.sh <folder> [android]
# With "android" it also restarts the interface (not the tablet), which is when Android looks for the GPS.
# A reboot undoes everything. Never shows the position.
D=$(realpath "$1"); B=$D/t285-gps
pids() { for p in /proc/[0-9]*; do [ "$(readlink $p/exe 2>/dev/null)" = "$B" ] && echo ${p#/proc/}; done; }
[ -x $B ] || { echo "PAROU: falta o programa"; exit 1; }
[ -n "$(pids)" ] && { echo "PAROU: ja esta rodando"; exit 1; }
limpa() { grep -vE '\$G[A-Z]{4}|[Ll]at|[Ll]on[^g]|LLA' | sed -E 's/-?[0-9]+\.[0-9]{4,}/<n>/g; s/[0-9]{10,}/<n>/g'; }
chown system:system /data/system/gps/NVM* 2>/dev/null
setsid $B > $D/servico.txt 2>&1 < /dev/null &
sleep 3; P=$(pids)
[ -n "$P" ] || { echo "PAROU: o servico nao ficou no ar"; cat $D/servico.txt; logcat -d -s t285-gps GNSS libc DEBUG | tail -40; exit 1; }
echo "== servico"; grep -E '^(Name|Uid|Gid|Groups)' /proc/$P/status; cat /proc/$P/attr/current; echo
echo "== lshal"; timeout 20 lshal 2>/dev/null | grep -i gnss
if [ "$2" = android ]; then
    A=$(pidof system_server); logcat -c; stop; start; sleep 75
    echo "== system_server antes $A depois $(pidof system_server) boot=$(getprop sys.boot_completed)"
    sleep 45; echo "== 45 s depois: $(pidof system_server) gps=$(pids)"
fi
echo "== registros"; logcat -d -v time -s t285-gps GNSS GnssLocationProvider GnssHAL_GnssInterface HidlServiceManagement hwservicemanager DEBUG AndroidRuntime Watchdog | limpa | tail -120
echo "== location"; dumpsys location 2>/dev/null | grep -iE 'capabilit|mStarted|native internal|hardware model|enabled provider' | limpa | cut -c1-160
[ "$2" = android ] || { kill $P; echo "servico encerrado"; }
