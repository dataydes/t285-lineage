# wifi-teste4: conecta, mas fica "sem internet"

**Sintoma:** o tablet recebe IP e DNS, mas nenhum site abre. O log mostra:

    Netd: Error adding route 0.0.0.0/0 -> 192.168.0.1 wlan0 to table 1012: Network is unreachable

**Causa:** ao criar uma rota, o kernel confere se alcança o roteador consultando as regras de
roteamento. No Android 9, as regras do `netd` valem só para `iif lo` (tráfego do próprio aparelho).
O kernel 3.10 faz essa consulta sem informar `iif` (`fib_check_nh` em `net/ipv4/fib_semantics.c`),
então nenhuma regra serve e a rota padrão é recusada.

**Correção no tablet:** `t285-rota.rc` e `t285-rota.sh` criam a regra 23000, que consulta a tabela
`main`. É a mesma regra que o LineageOS cria com a opção abaixo.

**Na compilação completa:** `TARGET_NEEDS_NETD_DIRECT_CONNECT_RULE := true`, no patch 0038 de
`device_samsung_gtexslte`. Com ele, os dois arquivos deixam de ser necessários. Ainda não compilado.
