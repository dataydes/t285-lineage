# Android 9 enxuto (1,5 GB)

ZIP para o TWRP. A primeira instalação desativa 12 aplicativos; a segunda desfaz. É separado das
correções de Wi-Fi e não apaga aplicativos nem dados. A troca acontece 3 minutos depois de o
Android ligar, então não impede o tablet de iniciar. Um aplicativo reativado em *Configurações >
Apps* continua ativo.

O script grava `t285-memoria.txt` na memória interna, com a memória antes e depois.

## O que desativa

PSS (memória real) medido no tablet logo depois de ligar.

| Pacote | MB | O que se perde |
| --- | --- | --- |
| `com.android.email`, `com.android.exchange` | 11,9 | app de e-mail da ROM |
| `com.android.traceur` | 4,9 | gravação de rastros para desenvolvedores |
| `org.lineageos.audiofx` | 4,6 | equalizador; fica sempre na memória |
| `org.lineageos.lockclock`, `weather.provider` | 4,4 | widget de relógio e clima |
| `org.lineageos.updater` | 4,3 | atualizador, que não atende esta ROM não oficial |
| `com.android.managedprovisioning` | 3,7 | criação de perfil de trabalho |
| `com.android.se` | 3,2 | acesso a elemento seguro; fica sempre na memória |
| `com.android.smspush` | 2,9 | mensagens WAP push da operadora |
| `com.android.onetimeinitializer` | 2,8 | só age na primeira inicialização |
| `com.android.printservice.recommendation` | não medido | sugestões de impressoras |

O total medido é de cerca de 43 MB, e esse é o teto. Só 8 MB ficam presos o tempo todo; o Android
já fecha os outros quando falta memória. O outro ganho é ter menos processos iniciando ao ligar.

## O que ficou como está

- **Memória comprimida:** já ativa (786 MB de swap com zswap/LZO, swappiness 130).
- **lowmemorykiller:** os valores baixos do `init.board.rc` são trocados pelo `ProcessList.java`
  do Android conforme a RAM e a tela (até 180 MB pela fórmula, sem overlay). A confirmar em
  `t285-memoria.txt`.
- **`ro.lmk.use_minfree_levels`:** está quebrada no `build.prop`, mas só importa sem o
  lowmemorykiller do kernel, que existe aqui.
- **`ro.config.low_ram`:** é a mudança com maior efeito e maior risco. Tira tela dividida e outras
  funções. Só vale testar com a medição em mãos.
- **Telefone, mensagens, alertas de emergência, KeyChain, instalador de pacotes, WebView, login de
  rede e serviço de impressão:** outros componentes dependem deles, ou fazem falta com um chip.
