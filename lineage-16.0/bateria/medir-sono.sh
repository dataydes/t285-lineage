# versao: teste8
# acesso: root
# tempo: 2400
# Mede quanto o tablet dorme e gasta com a tela apagada, fora da tomada. Nao instala nem apaga nada.
# Para o servico t285_agente, que segura outra trava, e o liga de novo no fim.
# Solta a trava do Termux durante a medida (senao o tablet nunca dorme) e a refaz no fim.
# Recusa se o tablet estiver na tomada. Apaga a tela e mede 16 min. Acender a tela antes encerra a medida.
R=${R:-}
B=$R/sys/class/power_supply; W=$R/proc/wakelocks; T0=$R/data/local/tmp/t285-sono.$$
T() { am startservice --user 0 -n com.termux/.app.TermuxService -a com.termux.service_wake_$1 > /dev/null 2>&1; }
fim() { start t285_agente; T lock; input keyevent KEYCODE_WAKEUP; rm -f $T0; }
carregando() { ! grep -q "^POWER_SUPPLY_STATUS=Discharging" $B/battery/uevent; }
acesa() { [ "$(cat $R/sys/class/backlight/panel/brightness)" != 0 ]; }
acordado() { sed -n 's/^now at \([0-9]*\) nsecs.*/\1/p' $R/proc/timer_list | head -1 | awk '{printf "%d", $1/1e9}'; }
# contador de carga do proprio medidor da bateria, que tambem conta com o tablet dormindo: "mAh referencia"
carga() { cat $B/sec-fuelgauge/capacity > /dev/null; dmesg | sed -n 's/.*sprdfgu_read_soc delta \(-*[0-9]*\)mAh,.*clbcnt:\([0-9]*\).*/\1 \2/p' | tail -1; }
sono() { sed -nE 's/^(success|fail): *//p' $R/sys/kernel/debug/suspend_stats | tr '\n' ' '; }

[ "$(dd if=/dev/block/platform/sdio_emmc/by-name/KERNEL bs=4096 count=1996 2>/dev/null | md5sum | cut -c1-32)" = 2c98d9bd8b22361d7721b86d086e6139 ] || { echo "ERRO: o kernel v4 nao esta instalado"; exit 1; }
while [ $(cut -d. -f1 /proc/uptime) -lt 300 ]; do sleep 5; done
uname -v; ls /data/tombstones | wc -l
echo "kernel $(uname -r) | modem $(getprop gsm.version.baseband) | aviao $(settings get global airplane_mode_on) | wifi $(settings get global wifi_on)"
carregando && { echo "ERRO: o tablet esta na tomada"; exit 1; }
# Um alarme do relogio do aparelho acorda o tablet no fim: o comando sleep para de contar quando ele dorme.
K=/sys/class/rtc/rtc0; DUR=960
trap 'echo t285-medida > /sys/power/wake_unlock 2>/dev/null; fim' EXIT
stop t285_agente; T unlock; sleep 2
cat $W > $T0; set -- $(carga); m0=$1; r0=$2; a0=$(acordado); k0=$(sono); c0=$(cat $B/battery/capacity); s0=$(date +%s)
echo 0 > $K/wakealarm; echo $(($(cat $K/since_epoch)+DUR)) > $K/wakealarm && echo "alarme marcado: $(cat $K/wakealarm)" || echo "AVISO: o alarme nao foi aceito"
input keyevent KEYCODE_SLEEP; i=0; while acesa; do i=$((i+1)); [ $i -gt 15 ] && { echo "ERRO: a tela nao apagou"; exit 1; }; sleep 0.2; done
fim0=$((s0+DUR)); while [ $(date +%s) -lt $fim0 ]; do sleep 0.5; acesa && { echo "a tela acendeu, encerrando"; break; }; carregando && { echo "voltou para a tomada, encerrando"; break; }; done
echo t285-medida > /sys/power/wake_lock; s1=$(date +%s); echo "acordou $((s1-fim0)) s depois do alarme"
echo "travas de aplicativos: $(cat /sys/power/wake_lock)"
a1=$(acordado); set -- $(carga); m1=$1; r1=$2; k1=$(sono); c1=$(cat $B/battery/capacity)
s=$((s1-s0)); a=$((a1-a0)); [ $s -gt 0 ] || s=1
echo "medida: $s s | acordado $a s | dormindo $((s-a)) s ($(((s-a)*100/s))%)"
echo "suspensoes (certas falhas): antes $k0 depois $k1"
if [ "$r0" = "$r1" ]; then echo "carga: $((m0-m1)) mAh | media $(((m0-m1)*3600/s)) mA | bateria $c0% -> $c1%"
else echo "carga: o medidor se recalibrou no meio, nao vale | bateria $c0% -> $c1%"; fi
echo "o que segurou o tablet acordado (segundos, vezes):"
awk -F'\t' 'NR==FNR{t[$1]=$6;n[$1]=$2;next} FNR>1{d=($6-t[$1])/1e9; if(d>=1) printf "  %.0f s %d x %s\n", d, $2-n[$1], $1}' $T0 $W | sort -rn | head -10
echo "no registro do kernel (pode incluir o que veio antes da medida):"; dmesg | grep -oE "active wake lock [^ ,]*|last active wakeup source: .*|active wakeup source: .*|Some devices failed.*|Suspended for [0-9]*" | sort | uniq -c | sort -rn | head -12
echo "== detalhe"; cat /sys/kernel/debug/suspend_time; dmesg | grep -E "Suspended for" | tail -20 | cut -c1-90
logcat -b events -d -v time | grep -E "screen_toggled" | tail -3; dumpsys alarm | grep -iE "Last wakeup|Next wakeup alarm"
ls /data/tombstones | wc -l; cat /proc/uptime
