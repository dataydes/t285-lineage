# Mede o sono e o gasto com a tela apagada, fora da tomada, e testa alarmes silenciosos. Uso: noite.sh <segundos> <alarmes>
# Roda solto do adb, para nao cair se a conexao cair. Nao instala nem apaga nada do sistema.
DUR=$1; AL=$2; P=/data/local/tmp/t285-noite; cd $P; trap '' HUP; echo $$ > pid
B=/sys/class/power_supply; W=/proc/wakelocks; K=/sys/class/rtc/rtc0
T() { am startservice --user 0 -n com.termux/.app.TermuxService -a com.termux.service_wake_$1 > /dev/null 2>&1; }
fim() { [ -n "$J" ] && kill $J; T lock; input keyevent KEYCODE_WAKEUP; echo t285-medida > /sys/power/wake_unlock; echo "fim $(date)"; rm -f pid; }
carregando() { ! grep -q "^POWER_SUPPLY_STATUS=Discharging" $B/battery/uevent; }
acesa() { [ "$(cat /sys/class/backlight/panel/brightness)" != 0 ]; }
acordado() { sed -n 's/^now at \([0-9]*\) nsecs.*/\1/p' /proc/timer_list | head -1 | awk '{printf "%d", $1/1e9}'; }
carga() { cat $B/sec-fuelgauge/capacity > /dev/null; dmesg | sed -n 's/.*sprdfgu_read_soc delta \(-*[0-9]*\)mAh,.*clbcnt:\([0-9]*\).*/\1 \2/p' | tail -1; }
sono() { sed -nE 's/^(success|fail): *//p' /sys/kernel/debug/suspend_stats | tr '\n' ' '; }
linha() { echo "$(date +%H:%M:%S) acordado=$(acordado) carga=$(carga) bateria=$(cat $B/battery/capacity)% suspensoes=$(sono)"; }
carregando && { echo "ERRO: o tablet esta na tomada"; rm -f pid; exit 1; }
trap fim EXIT; echo t285-medida > /sys/power/wake_lock
CLASSPATH=$P/alarme.jar app_process /system/bin Alarme $AL > alarmes.txt 2>&1 & J=$!
T unlock; sleep 8; cat alarmes.txt
echo "wifi $(settings get global wifi_on) | apaga a tela em $(settings get system screen_off_timeout) ms"
s0=$(date +%s); fim0=$((s0+DUR)); cat $W > w0.txt; linha; a0=$(acordado)
echo 0 > $K/wakealarm; echo $(($(cat $K/since_epoch)+DUR)) > $K/wakealarm && echo "relogio marcado para daqui a $DUR s" || echo "AVISO: o relogio nao aceitou"
input keyevent KEYCODE_SLEEP; i=0; while acesa; do i=$((i+1)); [ $i -gt 25 ] && { echo "ERRO: a tela nao apagou"; exit 1; }; sleep 0.2; done
echo t285-medida > /sys/power/wake_unlock; prox=$((s0+1800)); luz=0
while n=$(date +%s); [ $n -lt $fim0 ]; do sleep 0.5
 if acesa; then [ $luz = 0 ] && { luz=$n; echo "$(date +%H:%M:%S) a tela acendeu"; }; [ $((n-luz)) -gt 120 ] && { echo "tela em uso, encerrando"; break; }; else luz=0; fi
 carregando && { echo "$(date +%H:%M:%S) foi para a tomada, encerrando"; break; }
 [ $n -ge $prox ] && { linha; prox=$((n+1800)); }
done
echo t285-medida > /sys/power/wake_lock; s1=$(date +%s); echo "voltou $((s1-fim0)) s depois do previsto"
linha; a1=$(acordado); cat $W > w1.txt; s=$((s1-s0)); a=$((a1-a0)); [ $s -gt 0 ] || s=1
echo "medida: $s s | acordado $a s | dormindo $((s-a)) s ($(((s-a)*100/s))%)"
sleep 10; echo "== alarmes"; cat alarmes.txt
echo "== travas (segundos, vezes)"
awk -F'\t' 'NR==FNR{t[$1]=$6;n[$1]=$2;next} FNR>1{d=($6-t[$1])/1e9; if(d>=1) printf "%.0f s %d x %s\n", d, $2-n[$1], $1}' w0.txt w1.txt | sort -rn | head -15
echo "== kernel"; cat /sys/kernel/debug/suspend_time; dmesg | grep -oE "last active wakeup source: .*|Some devices failed.*|PM: Device .* failed.*" | sort | uniq -c | sort -rn | head
echo "== falhas de aplicativos: $(logcat -b crash -d 2>/dev/null | grep -c FATAL) | tombstones: $(ls /data/tombstones | wc -l)"
