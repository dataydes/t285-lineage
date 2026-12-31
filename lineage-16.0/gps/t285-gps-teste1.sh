#!/system/bin/sh
# Runs the GPS driver without installing it.   sh t285-gps-teste1.sh <folder with t285-gps> <seconds>
# Writes only inside that folder and in /data/system/gps, the driver's own folder. Never shows the position.
D=$1; N=${2:-60}; P=/sys/class/sec/gps/GPS_PWR_EN/value; R=/sys/class/sec/gps/GPS_RESET/value
[ -x "$D/t285-gps" ] && [ -e $P ] || { echo "PAROU: falta o programa ou o chip"; exit 1; }
[ -n "$(pidof t285-gps)" ] && { echo "PAROU: ja esta rodando"; exit 1; }
estado() { echo "== $1: energia=$(cat $P) reset=$(cat $R)"; grep -iE 'ttyS3|serial_sprd|uart' /proc/interrupts; cat /proc/tty/driver/* 2>/dev/null | grep '^3:'; }
limpa() { grep -vE '\$G[A-Z]{4}|[Ll]at|[Ll]on[^g]|LLA' | sed -E 's/-?[0-9]+\.[0-9]{4,}/<n>/g; s/[0-9]{10,}/<n>/g'; }
estado antes
timeout $((N + 85)) "$D/t285-gps" --teste $N > "$D/saida.txt" 2>&1 &
W=$!
sleep 10; echo "== threads aos 10 s"
for p in $(pidof t285-gps); do for t in /proc/$p/task/*; do echo "$(cat $t/comm) $(cat $t/wchan 2>/dev/null)"; done; ls -l /proc/$p/fd | grep -E 'ttyS|gpio'; done
estado "aos 10 s"
gasto() { for t in /proc/$1/task/*; do echo "${t##*/} $(cut -d' ' -f14,15 $t/stat) $(cat $t/wchan)"; done; }
i=0; while ! grep -q 'stop =' $D/saida.txt && [ $i -lt $((N + 20)) ]; do sleep 1; i=$((i + 1)); done
sleep 3; p=$(pidof t285-gps); echo "== parado: thread, ticks user e system"; gasto $p; sleep 12; echo "== 12 s depois"; gasto $p
wait $W; echo "== codigo de saida $?"
cat "$D/saida.txt" | limpa
estado "logo depois"
# GPS_PWR_EN only wakes the chip up, so the serial counters are what shows whether it is quiet
sleep 5; estado "5 s depois"
echo "== registros"; logcat -d -v time -s GNSS t285-gps DEBUG libc | limpa | tail -150
echo "== kernel"; dmesg | grep -iE 'gps|gnss|s5n6420|ttyS3|serial_sprd' | tail -30
chown system:system /data/system/gps/NVM* 2>/dev/null # the service runs as system
echo "== pasta do driver"; ls -l /data/system/gps
estado fim
