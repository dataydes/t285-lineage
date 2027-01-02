# Wi-Fi: no wakeup every 2 seconds without a connection

Made with AI help. **Not tested on a tablet yet.**

The sprdwl driver has no PNO (scan by the chip while the system sleeps) and `config_wifi_background_scan_support` is
false. With the screen off, a saved network and no connection, `WifiConnectivityManager` asks for PNO anyway, is told
"not supported" and sets an alarm to ask again 2 seconds later. The limit of 5 retries never applies, because each retry
resets the counter. It only stops when Android enters deep doze. In the overnight run of 2027-01-02 there were 620 of
these alarms and 589 sleeps of 2 to 4 s; that the Wi-Fi was disconnected at that time is inferred, not recorded.

`../patches/frameworks_opt_net_wifi/0002-*` drops the retry. No scan is lost: the retries never scanned. Android still
scans every 20 minutes without a connection, and as soon as the screen turns on.

The ZIP has the same change made with smali 2.5.2 in the `wifi-service.jar` of teste 8 (identical in teste 9). The
precompiled code in `/system/framework/oat` no longer matches, so Android compiles the file again on the first start.

    pack.sh <new wifi-service.jar> <original wifi-service.jar> <title> <output ZIP>
