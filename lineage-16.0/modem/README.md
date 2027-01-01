# Modem no Android 9 (em andamento)

Feito com ajuda de IA. **Testado no tablet só sem chip**, por último no teste 8, com o IMEI igual ao da etiqueta.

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
em que foram usados. `t285-modem-teste1.sh` e `t285-modem-teste2.sh` são os primeiros testes: não gravam em partições nem ligam o rádio.

## Resultados

- **Teste 1, no tablet:** a biblioteca carregou e o driver se registrou, mas parou antes de abrir
  `/dev/spipe_lte9`. A mesma parada apareceu no simulador (qemu), onde a causa foi achada.
- **Teste 2, no tablet:** o driver terminou de iniciar, abriu o canal e o modem respondeu: avisou que
  ligou, informou a versão e disse que não via chip. As mensagens que o driver manda ao iniciar são as do
  sistema de fábrica (é o mesmo arquivo); a de "warranty bit" leva sempre o valor 0.
- **Teste 3, no tablet e sem chip:** a telefonia do Android conversa com o modem, lê a versão e o IMEI e
  enxerga uma rede móvel (só emergência, o normal sem chip). `/efs` ficou somente leitura para o `rild`.
- **Teste 4, no tablet:** igual ao 3 na prática. Ele tentava avisar o modem quando a tela apaga, mas a
  `libril` do LineageOS já fazia isso (`sendDeviceState` em `ril_service.cpp`), então o código novo nunca
  era chamado e foi retirado. O registro confirma que o aviso chega ao modem. O erro 6 em
  `SET_UNSOLICITED_RESPONSE_FILTER` é esperado: o driver não tem um pedido equivalente.

**Som das ligações, lido no código e sem teste:** o áudio fala com o modem direto por `/dev/spipe_lte6`
(`audio_hw.xml`) e não depende do `modemd`. O aviso `vbc_ctl_modem_monitor_routine: socket_local_client
failed 111` a cada 2 s só trata de queda do modem. Volume e mudo vão por comandos AT, que podem não ter
quem os atenda aqui; é o primeiro ponto a olhar se a ligação sair com volume errado.

`instalador/` gera o ZIP do TWRP. Instalar o mesmo ZIP de novo desfaz; por cima de um teste mais antigo,
atualiza. `t285-rild.c` inicia o `rild` com `/efs` somente leitura só para ele; se a proteção falhar, o
modem não inicia.
