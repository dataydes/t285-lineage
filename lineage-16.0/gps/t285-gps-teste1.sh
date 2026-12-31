#!/system/bin/sh
# Runs the GPS without installing it.   sh t285-gps-teste1.sh <folder with t285-gps> <seconds>
# Writes only inside that folder and in /data/system/gps, the driver's own folder. Never shows the position.
D=$(realpath "$1"); N=${2:-60}; G=/sys/class/sec/gps
[ -x "$D/t285-gps" ] && [ -e $G/GPS_RESET/value ] || { echo "PAROU: falta o programa ou o chip"; exit 1; }
pids() { for p in /proc/[0-9]*; do [ "$(readlink $p/exe 2>/dev/null)" = "$D/t285-gps" ] && echo ${p#/proc/}; done; }
[ -z "$(pids)" ] || { echo "PAROU: ja esta rodando"; exit 1; }
estado() { echo "== $1: acordar=$(cat $G/GPS_PWR_EN/value) reset=$(cat $G/GPS_RESET/value) $(cat /proc/tty/driver/* 2>/dev/null | grep '^3:')"; }
limpa() { grep -vE '\$G[A-Z]{4}|[Ll]at|[Ll]on[^g]|LLA' | sed -E 's/-?[0-9]+\.[0-9]{4,}/<n>/g; s/[0-9]{10,}/<n>/g'; }
gasto() { for p in $(pids); do echo "$(tr '\0' ' ' < /proc/$p/cmdline) ticks: $(cut -d' ' -f14,15 /proc/$p/stat) threads: $(ls /proc/$p/task | wc -l)"; done; }
chown system:system /data/system/gps/NVM* 2>/dev/null
logcat -c; estado antes
timeout $((N + 110)) "$D/t285-gps" --teste $N > "$D/saida.txt" 2>&1 &
W=$!
i=0; while ! grep -q 'stop =' $D/saida.txt && [ $i -lt $((N + 20)) ]; do sleep 1; i=$((i + 1)); done
sleep 3; estado "3 s depois de parar"; gasto; sleep 12; echo "== 12 s depois"; gasto
sleep 21; estado "36 s depois de parar, o driver ja deve ter saido"; gasto; sleep 3; gasto
wait $W; echo "== codigo de saida $?"
cat "$D/saida.txt" | limpa
estado fim
echo "== registros"; logcat -d -v time -s GNSS t285-gps DEBUG libc | limpa | tail -80
echo "== pasta do driver"; ls -l /data/system/gps
