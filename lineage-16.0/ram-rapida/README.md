# DDR speed fix (Android 9, original kernel)

Made with AI help.

The kernel lowers the DDR from 640 to 192 MHz in `early_suspend` and raises it in `late_resume`. Android 9 writes
`mem` to `/sys/power/state` about ten times a second even with the screen on, so the DDR stayed at 192 MHz from boot.
Measured on an SM-T285, two rounds each:

| | 192 MHz | 640 MHz |
|---|---|---|
| `dd` zero to null | 670 MB/s | 1817 MB/s |
| Settings opens in | 1450-1770 ms | 570-730 ms |
| Browser opens in | 2930-3180 ms | 1420-1785 ms |
| Janky frames while scrolling | 99% | under 1% |

`t285-ram` asks for 640 MHz at boot, when the screen comes on and every 10 s while it is on, and for 192 MHz after
10 s with the screen off. 640 MHz is the driver's own maximum, so this is not an overclock.

The proper fix is kernel patch 0074 (see `../kernel-desempenho`). With that kernel this service is redundant, but does no harm.

`./build.sh <output>` builds it; `test/run.sh` runs the ARM binary with a fake backlight and DDR node.
