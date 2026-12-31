# GPS no Android 9 (em andamento)

Feito com ajuda de IA. **No tablet, o chip respondeu e recebeu
sinal de 3 satélites dentro de casa. Posição ainda não confirmada.**

O GPS do SM-T285 é um chip próprio, o Samsung S5N6420, ligado em `/dev/ttyS3`. Ele não depende do modem.
O kernel do teste 7 já o alimenta. O que faltava era o programa: a biblioteca da Samsung
(`gps.default.so`, Android 5.1) não abre no Android 9.

`t285-gps.c` é um serviço `android.hardware.gnss@1.0` novo, em processo próprio, para que uma falha não
derrube o `system_server`. A biblioteca da Samsung roda num segundo processo, que só existe enquanto o GPS
é usado e por mais 30 s; se ele cair, o serviço abre outro. A biblioteca da Samsung continua fazendo a conversa com o chip, porque não
achamos documentação pública de como carregar o firmware dele. O serviço resolve:

| Problema | Solução |
|---|---|
| `androidGetTid` não existe mais | o serviço oferece a função |
| a ICU antiga usa o mesmo nome interno da nova | carrega a nova antes |
| `gnss_cfg.xml`, `HARRIER_ASIC_PATCH.bin` e `ca.pem` procurados em `/system/etc` | aponta para `/system/vendor/etc` |
| lista de satélites com 24 bytes por item, e não 20 | converte, com GLONASS, Galileo, BeiDou e QZSS |
| `init` não volta enquanto o chip não responde, e travaria o Android | o Android fala com o serviço, que nunca espera pelo chip |
| chip mudo faria a biblioteca tentar para sempre | segura o chip em reset e sai depois de 120 s |
| uma thread pede dados móveis e antenas a cada 3 s, mesmo com o GPS parado | não é iniciada; GPS assistido fica de fora |
| a biblioteca gasta uns 8% de um núcleo depois de parar | o processo dela é encerrado |

**Internet:** a biblioteca da Samsung baixa previsões de órbita (SGEE) de `sgee.ssi.samsung.com`, porta 80, sem
criptografia. O pedido leva o caminho de um arquivo fixo e uma credencial genérica do `gnss_cfg.xml`; no código, não
há posição nem identificador do tablet nele. O servidor vê o endereço IP. `OperationMode` 2 ou 3 no `gnss_cfg.xml`
deveria desligar o download; ainda não testado.

Se o serviço não estiver no ar quando o Android inicia, o tablet só fica sem GPS, como no teste 7.

    build.sh <system extraído> <saída>        # clang + lld, sem NDK
    zip/pack.sh    <system extraído> <zip>    # ZIP para o TWRP; outra versão atualiza, a mesma desfaz
    test/run.sh <system extraído> <chroot>    # biblioteca simulada: normal, queda e chip mudo
    t285-gps-teste1.sh <pasta> <segundos>     # no tablet, como root, sem instalar

Não publique registros com coordenadas.
