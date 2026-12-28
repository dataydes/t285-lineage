#!/system/bin/sh
# Kernel 3.10 checks a new route's gateway without "iif lo", so none of Android 9's per-network
# rules match and netd's default route is refused ("Network is unreachable"). This adds the rule
# LineageOS creates when TARGET_NEEDS_NETD_DIRECT_CONNECT_RULE := true.
# netd clears all rules when it starts, so keep checking for a minute.
IP=${IP:-/system/bin/ip}
i=0
while [ $i -lt 30 ]; do
    case "$($IP rule)" in
        *23000:*) ;;
        *32000:*) $IP rule add pref 23000 fwmark 0x0/0xffff lookup main ;;
    esac
    i=$((i + 1))
    sleep 2
done
