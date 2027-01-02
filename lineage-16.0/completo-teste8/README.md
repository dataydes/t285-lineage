# teste 8

Made with AI help. teste 7 plus:

- the modem: `libril`, the `rild` wrapper that keeps `/efs` read-only and the telephony declarations (`../modem`).
  Tried on the tablet without a SIM only: signal, LTE, SMS and calls are untested;
- the GPS service, which does not use the internet (`../gps`);
- sound in videos: `audio_policy_configuration.xml` no longer lists the back microphone, which the SM-T285 does not have;
- `ro.radio.noril=yes` leaves `build.prop`.

These pieces ran on the tablet one by one, on top of teste 7. The whole ZIP was
then installed over teste 7 without a wipe (2027-01-01): it boots, the modem and GPS services run, and there were no new
crashes in the first minutes. The same day, video with sound on both cameras, wired and Bluetooth
headphones and a GPS position passed, and the IMEI matches the label. Still to check: a SIM (signal, LTE, SMS, calls),
and several days of use. A clean install was done later, with the v4 kernel, and it boots.
The kernel is still the one of the v3 release. No test-only access (SMB, remote agent) is included.

    edit8.sh <copy of the teste 7 system.img> <build.prop> <system directory of the modem ZIP> <system directory of the GPS ZIP>
    ../wifi-teste1/pack.py <teste 7 system.img> <new system.img> <teste 7 ZIP> <output ZIP> <build.prop> "teste 8"

`../modem/instalador` and `../gps/zip` make those two ZIPs. Do not install them over teste 8: they only accept teste 7.
