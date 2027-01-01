# Battery with the screen off

Made with AI help. The kernel v4 of `../kernel-desempenho` is **not tested on a tablet yet**.

Baseline, original kernel, from the discharge history that Android keeps (64 steps of 1%, screen off, before the
remote test agent was installed): 16.3 minutes per 1%, or 3.7% per hour, about 147 mA on average for 4000 mAh.
The last 15 steps, one minute each, are the gauge correcting itself and are left out.

Original kernel on teste 8, unplugged, no SIM card, 1005 s: asleep 357 s (35%) in a single sleep, 1 suspend and 13
failures, 31 mAh, 111 mA on average. One run only.

Cause: any aborted suspend ran the late_resume handlers with the screen off. They powered the panel on and sent a
command to the Wi-Fi chip, whose wakelock (about 0.5 s) aborted the next suspend. Patches 0077 and 0078 fix it.

When measuring:

- Unplugged. On the charger the battery driver polls every 10 to 30 s, so the tablet never sleeps longer than that.
- Without an application wakelock. `termux-wake-lock` alone keeps the tablet awake all the time.
- The modem holds `sipc-smsg` for 0.5 s per message. Without a SIM card it keeps searching for a network.

`medir-sono.sh` (root) waits for the tablet to be unplugged, turns the screen off, measures 15 minutes and prints the
time asleep, the charge used according to the gauge's own counter, and what kept the tablet awake.
