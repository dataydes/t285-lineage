# versao: teste8
# acesso: root
# tempo: 3600
# Mede quanto o tablet dorme e gasta com a tela apagada, fora da tomada. Nao instala nem apaga nada.
# Para o servico t285_agente, que segura outra trava, e o liga de novo no fim.
# Solta a trava do Termux durante a medida (senao o tablet nunca dorme) e a refaz no fim.
# Espera ate 15 min o tablet sair da tomada, apaga a tela e mede 15 min. Acender a tela antes encerra a medida.
MIN=${MIN:-15}; PASSO=${PASSO:-5}; ASSENTA=${ASSENTA:-40}; R=${R:-}
B=$R/sys/class/power_supply; W=$R/proc/wakelocks; T0=$R/data/local/tmp/t285-sono.$$
T() { am startservice --user 0 -n com.termux/.app.TermuxService -a com.termux.service_wake_$1 > /dev/null 2>&1; }
fim() { start t285_agente; T lock; input keyevent KEYCODE_WAKEUP; rm -f $T0; }
carregando() { ! grep -q "^POWER_SUPPLY_STATUS=Discharging" $B/battery/uevent; }
acesa() { [ "$(cat $R/sys/class/backlight/panel/brightness)" != 0 ]; }
acordado() { sed -n 's/^now at \([0-9]*\) nsecs.*/\1/p' $R/proc/timer_list | head -1 | awk '{printf "%d", $1/1e9}'; }
# contador de carga do proprio medidor da bateria, que tambem conta com o tablet dormindo: "mAh referencia"
carga() { cat $B/sec-fuelgauge/capacity > /dev/null; dmesg | sed -n 's/.*sprdfgu_read_soc delta \(-*[0-9]*\)mAh,.*clbcnt:\([0-9]*\).*/\1 \2/p' | tail -1; }
sono() { sed -nE 's/^(success|fail): *//p' $R/sys/kernel/debug/suspend_stats | tr '\n' ' '; }

echo "kernel $(uname -r) | modem $(getprop gsm.version.baseband) | aviao $(settings get global airplane_mode_on) | wifi $(settings get global wifi_on)"
i=0; while carregando; do i=$((i+1)); [ $i -gt $((900/PASSO)) ] && { echo "ERRO: o tablet nao saiu da tomada"; exit 1; }; sleep $PASSO; done
trap fim EXIT
stop t285_agente; T unlock; input keyevent KEYCODE_SLEEP; sleep $ASSENTA
acesa && { echo "ERRO: a tela nao apagou"; exit 1; }
echo "travas de aplicativos: $(cat $R/sys/power/wake_lock)"
cat $W > $T0; set -- $(carga); m0=$1; r0=$2; a0=$(acordado); s0=$(date +%s); k0=$(sono); c0=$(cat $B/battery/capacity)
while [ $(($(date +%s)-s0)) -lt $((MIN*60)) ]; do sleep $PASSO; acesa && { echo "a tela acendeu, encerrando"; break; }; carregando && { echo "voltou para a tomada, encerrando"; break; }; done
set -- $(carga); m1=$1; r1=$2; a1=$(acordado); s1=$(date +%s); k1=$(sono); c1=$(cat $B/battery/capacity)
s=$((s1-s0)); a=$((a1-a0)); [ $s -gt 0 ] || s=1
echo "medida: $s s | acordado $a s | dormindo $((s-a)) s ($(((s-a)*100/s))%)"
echo "suspensoes (certas falhas): antes $k0 depois $k1"
if [ "$r0" = "$r1" ]; then echo "carga: $((m0-m1)) mAh | media $(((m0-m1)*3600/s)) mA | bateria $c0% -> $c1%"
else echo "carga: o medidor se recalibrou no meio, nao vale | bateria $c0% -> $c1%"; fi
echo "o que segurou o tablet acordado (segundos, vezes):"
awk -F'\t' 'NR==FNR{t[$1]=$6;n[$1]=$2;next} FNR>1{d=($6-t[$1])/1e9; if(d>=1) printf "  %.0f s %d x %s\n", d, $2-n[$1], $1}' $T0 $W | sort -rn | head -10
echo "no registro do kernel (pode incluir o que veio antes da medida):"; dmesg | grep -oE "active wake lock [^ ,]*|last active wakeup source: .*|active wakeup source: .*|Some devices failed.*|Suspended for [0-9]*" | sort | uniq -c | sort -rn | head -12
