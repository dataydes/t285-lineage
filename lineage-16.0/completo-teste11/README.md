# teste 11

Made with AI help. teste 10 with the Wi-Fi scan change of `../wifi-espera`.

Installed over teste 8 without a wipe on 2027-01-02: it boots, Android compiles the new `wifi-service.jar`, Wi-Fi
connects and there were no crashes. No clean install was done. The Wi-Fi change worked in two reconnections but had no long test. teste 10 was never
installed; the v4 kernel it brought ran for a night on a clean teste 8.

    edit11.sh <copy of the teste 10 system.img> <build.prop> <new wifi-service.jar>
    ../wifi-teste1/pack.py <teste 8 system.img> <new system.img> <teste 8 ZIP> <output ZIP> <build.prop> "teste 11" <boot.img v4>

The precompiled code of `wifi-service.jar` stays in the image and no longer matches it, so Android compiles the file
again on the first start.
