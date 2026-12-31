# Bluetooth que reinicia sem parar

**Sintoma:** o processo `com.android.bluetooth` fecha e volta cerca de duas vezes por segundo.

    get_local_address: Trying /efs/bluetooth/bt_addr
    android.hardware.bluetooth@1.0-impl: Open: No Bluetooth Address!

**Causa:** o arquivo com o endereço de fábrica só pode ser lido pelo grupo `net_bt_stack`, que não
existe mais no Android 9. O `chown` do `init.sc8830.rc` falha, o serviço não lê o arquivo e aborta.

**Correção no tablet:** `t285-bluetooth.rc` passa o arquivo para o grupo `bluetooth` a cada boot.
O conteúdo do arquivo não muda.

**Na compilação completa:** patch 0039 de `device_samsung_gtexslte`. Ainda não compilado.
