# GPS no Android 9

Feito com ajuda de IA. **Funciona no tablet (31/12/2026, um aparelho):** a céu aberto, primeira posição em menos de
2 minutos, 8 satélites, precisão média de 7,5 m em 657 posições, sem internet. Não testado: partida a frio sem dados
guardados e navegação em movimento. O contador de erros de quadro da `ttyS3` sobe em rajadas (centenas em milhões de
bytes), sem falha visível de posição.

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

**Internet:** não usa. A biblioteca da Samsung baixaria previsões de órbita (SGEE) de `sgee.ssi.samsung.com`,
porta 80, sem criptografia; no tablet, ela abriu 14 conexões em 14 minutos, sem sinal de que o download terminasse.
O serviço copia o `gnss_cfg.xml` com `OperationMode` 2 (só previsões calculadas), recusa sockets de internet e não
entra no grupo `inet`.

Se o serviço não estiver no ar quando o Android inicia, o tablet só fica sem GPS, como no teste 7.

    build.sh <system extraído> <saída>        # clang + lld, sem NDK
    zip/pack.sh    <system extraído> <zip>    # ZIP para o TWRP; outra versão atualiza, a mesma desfaz
    test/run.sh <system extraído> <chroot>    # biblioteca simulada: normal, queda e chip mudo
    t285-gps-teste1.sh <pasta> <segundos>     # no tablet, como root, sem instalar

Não publique registros com coordenadas.
