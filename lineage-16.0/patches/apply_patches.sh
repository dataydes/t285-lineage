#!/usr/bin/env bash
# Apply the LineageOS 16.0 (Android 9 Pie, gtexslte) patch series onto a synced LineageOS 16.0 tree.
# Usage: ./apply_patches.sh /path/to/lineage16-source [/path/to/lineage15-source]
#        The optional second argument (a working LineageOS 15.1 tree) is used to copy the real
#        arm webview.apk if external/chromium-webview/prebuilt/arm/webview.apk is an LFS pointer.
set -euo pipefail

ROOT="${1:?Usage: $0 /path/to/lineage16-source [/path/to/lineage15-source]}"
HERE="$(cd "$(dirname "$0")" && pwd)"

apply_series() {
    local name="$1" relpath="$2" url="$3" base="$4"
    local dest="$ROOT/$relpath"
    echo "=== $name ($relpath) ==="
    if [ ! -d "$dest/.git" ] && [ ! -f "$dest/.git" ]; then
        mkdir -p "$dest"
        git -C "$dest" init -q
        git -C "$dest" remote add origin "$url"
    fi
    if [ -n "$(git -C "$dest" status --porcelain 2>/dev/null)" ]; then
        echo "ERROR: $dest has uncommitted changes; aborting." >&2
        exit 1
    fi
    git -C "$dest" fetch --depth=1 "$url" "$base"
    git -C "$dest" checkout -q -B gtexslte-pie FETCH_HEAD
    # Some upstream files (kernel, hardware/sprd) use CRLF line endings, but the patches were
    # saved with LF, so their context lines only match when whitespace differences are ignored.
    git -C "$dest" -c user.name="gtexslte-port" -c user.email="port@localhost" am -q --ignore-whitespace "$HERE/$name"/*.patch
    echo "Applied $(ls "$HERE/$name"/*.patch | wc -l) patches."
}

apply_series kernel_samsung_gtexslte kernel/samsung/gtexslte https://github.com/smt285/kernel_samsung_gtexslte f5ec431ee2969eda3df9eca0c722a12768ae88cf
apply_series device_samsung_gtexslte device/samsung/gtexslte https://github.com/smt285/device_samsung_gtexslte 041d21a87f9d30e435717d5d99df2e2f1cbf8c25
apply_series hardware_sprd hardware/sprd https://github.com/smt285/hardware_sprd 4b2822902786e9c901e51171fd95fb53010da5de
apply_series vendor_samsung_gtexslte vendor/samsung/gtexslte https://github.com/smt285/vendor_samsung_gtexslte 072f20caed4b26e596e3c0688bd1bddef3b2d8dd
apply_series bionic bionic https://github.com/LineageOS/android_bionic b91dfc8b9dcb1ffbf9572fc0406878e599c45ccc
apply_series build_soong build/soong https://github.com/LineageOS/android_build_soong c27467148be7a09251ebbefd59759066e3f1aa42
apply_series prebuilts_misc prebuilts/misc https://android.googlesource.com/platform/prebuilts/misc 7fd1a9ce2311bc2121275131624ea10f20ac1276
apply_series hardware_interfaces hardware/interfaces https://github.com/LineageOS/android_hardware_interfaces 247f33da70920c5d79765faab67ee3191133723c
apply_series system_core system/core https://github.com/LineageOS/android_system_core 976019d07ad1c007043b78450857f428a1440f06
apply_series frameworks_native frameworks/native https://github.com/LineageOS/android_frameworks_native 38be48f36da1acd812670fbecb75bffca9b4cd98
apply_series frameworks_av frameworks/av https://github.com/LineageOS/android_frameworks_av eac6eea54ae27809316e8bdefa69e998dc345620
apply_series frameworks_opt_net_wifi frameworks/opt/net/wifi https://github.com/LineageOS/android_frameworks_opt_net_wifi 7e910fab73e5dbb3ca58fc3512ab91d15dbe96d8

# WebView prebuilt (arm): the LineageOS 16.0 LFS checkout on our build host had a 133-byte pointer.
# We used the real 90 MB webview.apk from the 15.1 tree (Chromium 138, minSdk 26).
WV="$ROOT/external/chromium-webview/prebuilt/arm/webview.apk"
if [ ! -f "$WV" ] || [ "$(stat -c%s "$WV")" -lt 1000000 ]; then
    if [ -n "${2:-}" ] && [ -f "$2/external/chromium-webview/prebuilt/arm/webview.apk" ]; then
        cp "$2/external/chromium-webview/prebuilt/arm/webview.apk" "$WV"
        echo "Copied webview.apk from $2"
    else
        echo "NOTE: $WV looks like an LFS pointer; copy a real ~90 MB arm webview.apk into it before building."
    fi
fi

# Pie kati requires a mkbootimg executable in out/host/linux-x86/bin when packing recovery.
mkdir -p "$ROOT/out/host/linux-x86/bin"
cp -f "$ROOT/system/core/mkbootimg/mkbootimg" "$ROOT/out/host/linux-x86/bin/mkbootimg"
chmod 755 "$ROOT/out/host/linux-x86/bin/mkbootimg"

echo "All LineageOS 16.0 patch series applied."

