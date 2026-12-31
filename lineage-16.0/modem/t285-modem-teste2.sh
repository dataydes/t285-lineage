#!/system/bin/sh
# Segundo contato com o modem do SM-T285 no Android 9 (teste 7). Rode como root:
#   sh t285-modem-teste2.sh <pasta com libril.so> [segundos]
# Inicia por pouco tempo o rild da ROM com a libril.so nova e grava o que o modem responde.
#  - nao grava em /system, no kernel nem em nenhuma particao; /efs fica somente leitura no teste
#  - nao inicia modemd, modem_control nem cp_diskserver
#  - nao liga o radio (nada transmite), porque o Android nao se conecta a este rild
#  - ao terminar, fecha o rild; REINICIE o tablet antes de repetir (o aviso de "modem ligado" so vem uma vez)
# Numeros longos (IMEI, IMSI, ICCID, telefone) sao apagados antes de gravar.
D=$1; S=${2:-60}; O=$D/saida
LIB=/system/vendor/lib/libsec-ril.so
RILD=/system/vendor/bin/hw/rild
SHA=93a0c271822d14186fa0d55cc1b0f5bbe12931acf668ceff4aa730241725c25a
P=; L=; RO=

falha() { echo "PAROU: $1"; exit 1; }
limpa() { sed -E 's/[0-9]{7,}/<NUM>/g; s/([0-9A-Fa-f]{1,2}[ :,]+){7,}[0-9A-Fa-f]{0,2}/<HEX> /g; s/([0-9A-Fa-f]{2}){8,}/<HEX>/g'; }
efs() { grep ' /efs ' /proc/mounts; }
acordos() { cat /sys/power/wake_lock 2>/dev/null; }

fim() {
    trap - EXIT INT TERM HUP
    [ -n "$P" ] && kill "$P" 2>/dev/null && sleep 1 && kill -9 "$P" 2>/dev/null
    [ -n "$L" ] && kill "$L" 2>/dev/null
    for w in $(acordos); do
        case " $ANTES " in *" $w "*) ;; *) echo "$w" > /sys/power/wake_unlock ;; esac
    done
    if [ -n "$RO" ]; then
        mount -o remount,rw /efs || echo "AVISO: /efs continua somente leitura ate reiniciar"
    fi
    chown -R radio:radio /data/misc/radio 2>/dev/null
    for f in "$O"/*.cru; do
        [ -f "$f" ] || continue
        limpa < "$f" > "${f%.cru}.txt"
        rm "$f"
    done
    echo "efs depois: $(efs)"
    echo "FIM"
}

[ "$(id -u)" = 0 ] || falha "precisa de root"
[ -f "$D/libril.so" ] || falha "falta libril.so em $D"
[ "$(sha256sum < "$D/libril.so" | cut -c1-64)" = "$SHA" ] || falha "libril.so diferente da esperada"
grep -q 'wifi-teste7' /system/build.prop || falha "este teste e para o teste 7"
[ -f $LIB ] && [ -f $RILD ] || falha "a ROM nao tem os arquivos do modem"
pidof rild >/dev/null && falha "ja existe um rild rodando"
case "$(cat /proc/cptl/status)" in started*) ;; *) falha "o processador do modem nao esta ligado" ;; esac
[ -d /data/misc/radio ] || falha "falta /data/misc/radio"

mkdir -p "$O"
ANTES=$(acordos | tr '\n' ' ')
trap fim EXIT INT TERM HUP
if efs | grep -q ' rw,'; then
    mount -o remount,ro /efs || falha "nao consegui proteger /efs"
    RO=1
fi
efs | grep -q ' ro,' || falha "/efs nao ficou somente leitura"
echo "efs durante: $(efs)"

estado() {
    echo "== $1"
    cat /proc/cptl/status /d/sipc/smsg 2>/dev/null
    getprop | grep -E '^\[(gsm|ril|persist\.radio)\.'
}
estado antes > "$O/estado.cru"

logcat -b radio -b main -b crash -v time -T 1 > "$O/log.cru" 2>/dev/null &
L=$!
LD_LIBRARY_PATH=$D $RILD -l $LIB > "$O/rild.cru" 2>&1 &
P=$!
i=0
while [ $i -lt "$S" ] && kill -0 $P 2>/dev/null; do sleep 1; i=$((i + 1)); done
{
    if kill -0 $P 2>/dev/null; then echo "rild vivo depois de $i s"; else echo "rild fechou depois de $i s"; fi
    estado depois
    echo "== bibliotecas e arquivos abertos"
    grep -E 'libril|libsec-ril' /proc/$P/maps
    ls -l /proc/$P/fd
    echo "== lshal"
    timeout 20 lshal 2>/dev/null | grep -i radio
    echo "== kernel"
    dmesg | grep -iE 'sipc|spipe|cptl|smsg|sbuf|rmnet|modem' | tail -80
} >> "$O/estado.cru" 2>&1
grep -E '^rild ' "$O/estado.cru"
grep -cE "RILD.*RX:" "$O/log.cru" | sed "s/^/mensagens recebidas do modem: /"
grep -oE "Succeeded to init SEC RIL|Modem boot failure|failed to open /dev/spipe_lte9|Fatal signal.*" "$O/log.cru" | sort | uniq -c
