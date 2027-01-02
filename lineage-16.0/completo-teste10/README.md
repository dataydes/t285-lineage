# teste 10

Made with AI help. teste 9 with the v4 kernel (`../kernel-desempenho`), which lets the tablet sleep with the screen off.

The v4 kernel ran for a night on a clean teste 8. **This ZIP as a whole has not been installed on a tablet yet.**

    ../completo-teste9/edit9.sh <copy of the teste 8 system.img> <build.prop>
    ../wifi-teste1/pack.py <teste 8 system.img> <new system.img> <teste 8 ZIP> <output ZIP> <build.prop> "teste 10" <boot.img v4>

Known issues: for about an hour of that night the tablet woke up every 2 to 4 seconds, because Wi-Fi had dropped
and the driver has no PNO scan, which Android retries every 2 seconds while disconnected. The factory browser icon did not respond after a clean
installation, and worked later. The cause of the icon failure is not proven.
