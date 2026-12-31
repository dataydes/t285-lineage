# GPS no Android 9 (em andamento)

Feito com ajuda de IA. **No tablet, o chip respondeu e recebeu
sinal de 3 satélites dentro de casa. Posição ainda não confirmada.**

O GPS do SM-T285 é um chip próprio, o Samsung S5N6420, ligado em `/dev/ttyS3`. Ele não depende do modem.
O kernel do teste 7 já o alimenta. O que faltava era o programa: a biblioteca da Samsung
(`gps.default.so`, Android 5.1) não abre no Android 9.

`t285-gps.c` é um serviço `android.hardware.gnss@1.0` novo, em processo próprio, para que uma falha não
derrube o `system_server`. A biblioteca da Samsung continua fazendo a conversa com o chip, porque não
achamos documentação pública de como carregar o firmware dele. O serviço resolve:

| Problema | Solução |
|---|---|
| `androidGetTid` não existe mais | o serviço oferece a função |
| a ICU antiga usa o mesmo nome interno da nova | carrega a nova antes |
| `gnss_cfg.xml`, `HARRIER_ASIC_PATCH.bin` e `ca.pem` procurados em `/system/etc` | aponta para `/system/vendor/etc` |
| lista de satélites com 24 bytes por item, e não 20 | converte, com GLONASS, Galileo, BeiDou e QZSS |
| `init` não volta enquanto o chip não responde, e travaria o Android | uma thread separada; o Android espera no máximo 3 s |
| chip mudo faria a biblioteca tentar para sempre | segura o chip em reset e sai depois de 120 s |
| uma thread pede dados móveis e antenas a cada 3 s, mesmo com o GPS parado | não é iniciada; GPS assistido fica de fora |
| gasto da biblioteca sem ninguém usar o GPS | ela só é iniciada no primeiro uso |

Se o serviço não estiver no ar quando o Android inicia, o tablet só fica sem GPS, como no teste 7.

    build.sh <system extraído> <saída>        # clang + lld, sem NDK
    teste2/pack.sh <system extraído> <zip>    # ZIP para o TWRP; instalar de novo desfaz
    t285-gps-teste1.sh <pasta> <segundos>     # no tablet, como root, sem instalar

Não publique registros com coordenadas.
