# wifi-teste3: o Wi-Fi lista redes, mas não conecta

**Sintoma:** toda tentativa de associação termina em `CTRL-EVENT-ASSOC-REJECT status_code=1`
após 2 a 5 s, em redes com senha e abertas, mesmo com sinal de -20 dBm.

**Causa:** `/vendor/bin/download` carrega o firmware do chip SC2331 e depois envia os ajustes de
rádio. Ele procura `connectivity_configure.ini` e `connectivity_calibration.ini` em `/system/etc`,
mas a ROM os instala em `/vendor/etc`. O log mostra:

    RF_PARA: access to configure.ini in both /productinfo/... and /system/etc/... failed
    RF_PARA: get_connectivity_rf_param(),get config param fail

Nesse caso o programa envia 4096 bytes zerados, sem tabela de potência nem calibração.
Rodando a função dele em emulação: 0 bytes úteis sem os arquivos, 2554 com eles.

**Correção:** dois links em `/system/etc` apontando para `/vendor/etc`, como já é feito com
`/system/etc/firmware`. `fix-update-binary` é o instalador para o TWRP (teste 2 -> teste 3).

**Na compilação completa:** criar os mesmos links no device tree.
