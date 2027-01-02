# Performance kernel for the SM-T285 (Android 9)

Made with AI help. v4 boots on one SM-T285 with Wi-Fi, Bluetooth, modem, GPS, microphone and rear
camera responding. Battery results are in `../bateria`.

Patches 0074 to 0078 in `../patches/kernel_samsung_gtexslte`:

| Patch | What it does |
|---|---|
| 0074 | The DDR clock follows the screen (640 MHz on, 192 MHz off) instead of `early_suspend`, which Android 9 triggers with the screen on. This halved the speed of the tablet; see `../ram-rapida` for the measurements. |
| 0075 | Builds with `-O2` instead of `-Os`. |
| 0076 | Drops `CONFIG_AUDITSYSCALL`, which puts every app's system calls on the slow path. SELinux denials are still logged. |
| 0077 | A failed suspend no longer runs the wake-up hooks. They powered the panel on and sent a Wi-Fi command, whose wakelock aborted the next suspend. The hooks now follow the screen. |
| 0078 | Leaves the panel power to `fb_blank()` alone. In v3, turning the screen back on right after turning it off could power the panel off again. Also drops `CONFIG_FB_EARLYSUSPEND`, which waited one second on every screen off for an answer that Android 9 never gives. |

No overclock: CPU, GPU and DDR keep the limits of the original kernel.

## Building

- Source: `smt285/kernel_samsung_gtexslte` at `f5ec431e` plus every patch of that folder.
- Compiler: branch `lineage-17.1` of `LineageOS/android_prebuilts_gcc_linux-x86_arm_arm-linux-androideabi-4.9`.
- Host tools on a recent Linux need `HOSTCFLAGS="-O2 -fcommon -w"`.
- Build `gtexslte_defconfig`, `zImage`, then `external_module/wifi` against the same tree. The Wi-Fi module of the old kernel does not load in this one (73 of 154 symbol checksums differ).

Up to patch 0073 this setup, in the author's folder layout, gives an image of exactly the size of the v3 release
(11,718,320 bytes), and the released Wi-Fi module matches it in all 154 symbols.

## Packing

    python3 -I mkboot.py <boot.img of v3> <zImage> <sprdwl.ko> boot-novo.img
    ./pack.sh boot-novo.img "kernel de desempenho v4 (dorme com a tela apagada)" t285-kernel-desempenho-v4.zip \
        <boot.img of teste 7> <boot.img of v3> boot-novo.img
    ./pack.sh <boot.img of v3> "volta ao kernel original" t285-kernel-original-v4.zip

The files after the title are the kernels the ZIP may replace; over any other one it stops without writing.

`mkboot.py` keeps the header, device tree and ramdisk of v3 and swaps the kernel and `sprdwl.ko`. The ZIPs write only
the KERNEL partition and read it back. TWRP lives in another partition, so the undo ZIP works even if the new kernel
does not start.
