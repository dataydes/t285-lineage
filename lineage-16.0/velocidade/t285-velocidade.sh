#!/system/bin/sh
# The ROM ships its apps without compiled code, so on this slow CPU they are translated while they
# run. This compiles the most used ones, once, with Android's own compiler. It never opens an app:
# up to teste 8 it did, to measure, and on a new installation that looked like ghost touches.
# To undo it, create a folder called t285-velocidade-desfazer in the internal storage and restart.
CMD=${CMD:-/system/bin/cmd}
D=${D:-/data/local/t285-velocidade}
SD=${SD:-/data/media/0}
REL=$SD/t285-velocidade.txt
ESPERA=${ESPERA:-120}
MINIMO=${MINIMO:-1000000} # KB that must stay free in /data

APPS="com.android.systemui
com.android.launcher3
com.android.inputmethod.latin
com.android.settings
org.lineageos.jelly
org.fdroid.fdroid
com.android.documentsui
com.android.packageinstaller
com.android.camera2
com.android.gallery3d
com.android.bluetooth"

diz() { echo "$*" >> "$REL"; chown 1023:1023 "$REL"; chmod 0664 "$REL"; }

mkdir -p "$D" || exit 1
sleep "$ESPERA"
feito=$(cat "$D/estado" 2>/dev/null)

if [ -d "$SD/t285-velocidade-desfazer" ]; then
    [ "$feito" = desfeito ] && exit 0
    for p in $APPS; do $CMD package compile --reset "$p" < /dev/null > /dev/null 2>&1; done
    echo desfeito > "$D/estado"
    diz "$(date '+%d/%m %H:%M') compilação desfeita"
    exit 0
fi
[ "$feito" = feito ] && exit 0

livre=$(df -k /data | tail -n 1 | while read -r a b c l r; do echo "$l"; done)
if [ "${livre:-9999999}" -lt "$MINIMO" ]; then
    diz "$(date '+%d/%m %H:%M') pouco espaço livre (${livre} KB), nada foi feito"
    exit 0
fi

diz "=== $(date '+%d/%m %H:%M') compilando os aplicativos mais usados"
for p in $APPS; do
    r=$($CMD package compile -m speed -f "$p" < /dev/null 2>&1 | tail -n 1)
    diz "compilar $p: $r"
done
diz "=== $(date '+%d/%m %H:%M') fim. Reinicie uma vez para a barra e a tela inicial usarem o código novo."
echo feito > "$D/estado"
sync
