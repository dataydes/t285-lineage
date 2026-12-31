# Modem no Android 9 (em andamento)

Feito com ajuda de IA. **Ainda não testado em um tablet.**

O `rild` do Android 9 não abria porque a `libril.so` da ROM é a original da Samsung (Android 5.1), que
não tem cinco funções nem a interface HIDL que o Android 9 usa. `libril/` é a `libril` do LineageOS 16
para Samsung (`android_hardware_samsung`), com:

- as estruturas no tamanho que o driver do tablet usa, lidas da `libril.so` original por desmontagem
  (`include/telephony/ril.h`, com verificações na compilação);
- o que antes ficava na classe Java `SamsungGtexslteRIL` (`gtexslte_quirks.h`);
- `android_atomic_release_cas`, que o Android 9 removeu e o driver ainda importa;
- sem acesso ao SIM por Bluetooth (SAP), que este driver não oferece.

`flags.sh`, `link.sh` e `hidl-gen.sh` são os scripts usados na compilação avulsa, com caminhos da máquina
em que foram usados. `t285-modem-teste1.sh` é o primeiro teste: não grava em partições nem liga o rádio.
