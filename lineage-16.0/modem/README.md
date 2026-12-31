# Modem no Android 9 (em andamento)

Feito com ajuda de IA. **No tablet, só o primeiro teste rodou.**

O `rild` do Android 9 não abria porque a `libril.so` da ROM é a original da Samsung (Android 5.1), que
não tem cinco funções nem a interface HIDL que o Android 9 usa. `libril/` é a `libril` do LineageOS 16
para Samsung (`android_hardware_samsung`), com:

- as estruturas no tamanho que o driver do tablet usa, lidas da `libril.so` original por desmontagem
  (`include/telephony/ril.h`, com verificações na compilação);
- o que antes ficava na classe Java `SamsungGtexslteRIL` (`gtexslte_quirks.h`);
- `android_atomic_release_cas`, que o Android 9 removeu e o driver ainda importa;
- `gtexslte_mutexattr.cpp`: o driver cria suas travas com um atributo que nunca inicia. O Android 9 lê o
  lixo que sobra ali, recusa a trava recursiva e o driver se trava sozinho ao iniciar;
- sem acesso ao SIM por Bluetooth (SAP), que este driver não oferece.

`flags.sh`, `link.sh` e `hidl-gen.sh` são os scripts usados na compilação avulsa, com caminhos da máquina
em que foram usados. `t285-modem-teste1.sh` é o primeiro teste: não grava em partições nem liga o rádio.

## Resultados

- **Teste 1, no tablet:** a biblioteca carregou e o driver se registrou, mas parou antes de abrir
  `/dev/spipe_lte9`. A mesma parada apareceu no simulador (qemu), onde a causa foi achada.
- **Teste 2, no tablet:** o driver terminou de iniciar, abriu o canal e o modem respondeu: avisou que
  ligou, informou a versão e disse que não via chip. As mensagens que o driver manda ao iniciar são as do
  sistema de fábrica (é o mesmo arquivo); a de "warranty bit" leva sempre o valor 0.
- **Teste 3, ainda não instalado:** `teste3/` gera um ZIP pequeno para o TWRP que liga a telefonia do
  Android sobre o teste 7. Instalar de novo desfaz. `t285-rild.c` inicia o `rild` com `/efs` somente
  leitura só para ele; se a proteção falhar, o modem não inicia.
