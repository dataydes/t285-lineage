#!/system/bin/sh
# The ROM ships its apps without compiled code, so on this slow CPU they are translated while they
# run. This compiles the most used ones, once, with Android's own compiler, and measures how long
# three of them take to open before and after. To undo it, create a folder called
# t285-velocidade-desfazer in the internal storage and restart.
CMD=${CMD:-/system/bin/cmd}
AM=${AM:-/system/bin/am}
DUMPSYS=${DUMPSYS:-/system/bin/dumpsys}
D=${D:-/data/local/t285-velocidade}
SD=${SD:-/data/media/0}
REL=$SD/t285-velocidade.txt
ESPERA=${ESPERA:-120}
PAUSA=${PAUSA:-4}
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
# "am start -W" only reports a time when it is given the exact screen
MEDIDOS="com.android.settings/.Settings org.lineageos.jelly/.MainActivity
com.android.gallery3d/.app.GalleryActivity"

diz() { echo "$*" >> "$REL"; chown 1023:1023 "$REL"; chmod 0664 "$REL"; }

# Opens each app three times, but only when the user is looking at the home screen.
medir() {
    $DUMPSYS power | grep -q "mWakefulness=Awake" &&
        $DUMPSYS activity activities | grep "mResumedActivity" | grep -q "launcher3" ||
        { diz "$1: sem medida (a tela inicial não estava aberta)"; return; }
    for p in $MEDIDOS; do
        t=
        for i in 1 2 3; do
            n=$(timeout 30 $AM start -W -S -n "$p" < /dev/null 2>&1 | sed -n 's/^TotalTime: //p')
            t="$t ${n:-?}"
            sleep "$PAUSA"
        done
        diz "$1: ${p%%/*} abriu em$t ms"
    done
    $AM start -a android.intent.action.MAIN -c android.intent.category.HOME > /dev/null 2>&1
}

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

diz "=== $(date '+%d/%m %H:%M') tempos para abrir, em milésimos de segundo"
medir antes
for p in $APPS; do
    r=$($CMD package compile -m speed -f "$p" < /dev/null 2>&1 | tail -n 1)
    diz "compilar $p: $r"
done
medir depois
diz "=== $(date '+%d/%m %H:%M') fim. Reinicie uma vez para a barra e a tela inicial usarem o código novo."
echo feito > "$D/estado"
sync
