# Battery with the screen off

Made with AI help. The kernel v4 of `../kernel-desempenho` was measured for 391 s and then for a whole
night, on one tablet.

Baseline, original kernel, from the discharge history that Android keeps (64 steps of 1%, screen off, before the
remote test agent was installed): 16.3 minutes per 1%, or 3.7% per hour, about 147 mA on average for 4000 mAh.
The last 15 steps, one minute each, are the gauge correcting itself and are left out.

Original kernel on teste 8, unplugged, no SIM card, 1005 s: asleep 357 s (35%) in a single sleep, 1 suspend and 13
failures, 31 mAh, 111 mA on average. One run only.

Kernel v4, same conditions, 391 s (cut short when the screen was turned on): asleep 380 s (97%), 3 suspends and 1
failure, 2 mAh, about 18 mA on average. The counter has steps of 1 mAh, so read it as 9 to 28 mA. One run only.
`wlan_sc2331_lock` and `sipc-smsg` were held for 4 s and 2 s, against 157 s and 168 s in 1005 s before.

Kernel v4, one night, clean teste 8, unplugged, Wi-Fi on, no SIM card, 24,934 s: asleep 23,149 s (92%), 665 suspends and
38 failures, 199 mAh, 29 mA on average (0.7% per hour), from 97% to 92%. No crash. Two alarms went off 29 and 30 ms
late. From 23:25 to 00:25 the tablet woke up every 2 to 4 seconds and used about 42 mAh in that hour. Cause, from the
system logs: Wi-Fi dropped at 23:16 and 23:51 (driver reason 196, unexplained). While disconnected with the screen off,
Android asks for a PNO scan, which this driver does not support, and `WifiConnectivityManager` retries it every 2 s. Only
its 20-minute watchdog reconnects. `../wifi-espera` changes that; its effect on battery was not measured. The original kernel was only measured for 17
minutes, so the two averages are not a controlled comparison.

Cause: any aborted suspend ran the late_resume handlers with the screen off. They powered the panel on and sent a
command to the Wi-Fi chip, whose wakelock (about 0.5 s) aborted the next suspend. Patches 0077 and 0078 fix it.

When measuring:

- Unplugged. On the charger the battery driver polls every 10 to 30 s, so the tablet never sleeps longer than that.
- Without an application wakelock. `termux-wake-lock` alone keeps the tablet awake all the time.
- The modem holds `sipc-smsg` for 0.5 s per message. Without a SIM card it keeps searching for a network.

`medir-sono.sh` (root, kernel v4 only, started from Termux) refuses to run on the charger, sets an RTC alarm, turns the
screen off, measures 16 minutes and prints the time asleep, the charge used according to the gauge's own counter, what
kept the tablet awake and how late the alarm was. It needs the alarm because `sleep` stops counting during suspend.

`noite.sh <seconds> <alarms>` with `Alarme.java` is the overnight version, with silent alarms, run from adb.
