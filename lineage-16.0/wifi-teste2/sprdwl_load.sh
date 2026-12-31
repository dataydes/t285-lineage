#!/system/bin/sh

# wpa_supplicant exits when its -c file is missing, and nothing else creates it on a clean
# install (Android 8.1 did it in libwifi_system; Android 9 does not).
CONF=/data/misc/wifi/wpa_supplicant.conf
if [ ! -s $CONF ]; then
    cp /vendor/etc/wifi/wpa_supplicant.conf $CONF
    chown wifi:wifi $CONF
    chmod 0660 $CONF
fi

for i in $(seq 1 40); do
    if [ -d /sys/class/net/wlan0 ]; then
        exit 0
    fi
    if [ -d /sys/module/sprdwl ]; then
        rmmod sprdwl
    fi
    insmod /lib/modules/sprdwl.ko
    sleep 0.5
done

[ -d /sys/class/net/wlan0 ] && exit 0
exit 1
