# Wi-Fi: no wakeup every 2 seconds without a connection

Made with AI help. Tested in a simulation that runs the changed class with a fake clock. On the
tablet (teste 11) it was seen in two reconnections with the screen off, with no 2 s alarms: one scan came 60 s after the
drop, the other 4 minutes after the network was restored. In the second case the saved networks had just changed twice,
and each change probably counts as a retry and doubles the delay. Many hours without a network were not tested.

The sprdwl driver has no PNO (scan by the chip while the system sleeps) and `config_wifi_background_scan_support` is
false. With the screen off, a saved network and no connection, `WifiConnectivityManager` asks for PNO anyway, is told
"not supported" and sets an alarm to ask again 2 seconds later. The limit of 5 retries never applies, because each retry
resets the counter. It only stops on a connection or in deep doze. None of these retries scans: only the 20 minute
watchdog does.

Overnight on 2027-01-02, `dumpsys wifi` shows the "not supported" answers until the Wi-Fi reconnected. The connection
dropped twice and took 20 and 35 minutes to come back; 620 alarms and 589 sleeps of 2 to 4 s match.

`../patches/frameworks_opt_net_wifi/0002-*` scans instead, 1, 2, 4, 8 and then 16 minutes apart. Turning the screen on or
connecting resets the delay. One hour without a network in the simulation: 9 wakeups and 9 scans, against 1803 and 3.

The ZIP has the same change made with smali 2.5.2 in the `wifi-service.jar` of teste 8 (identical in teste 9). The
precompiled code in `/system/framework/oat` no longer matches, so Android compiles the file again on the first start.

    pack.sh <new wifi-service.jar> <original wifi-service.jar> <title> <output ZIP>
