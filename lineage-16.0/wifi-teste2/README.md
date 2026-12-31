# Teste 2: Wi-Fi em instalação limpa

No teste 1, o Wi-Fi tentava ligar e parava. O `wpa_supplicant` é iniciado com
`-c/data/misc/wifi/wpa_supplicant.conf` e encerra se esse arquivo não existe. No Android 8.1,
a `libwifi_system` criava o arquivo a partir do modelo em `/vendor/etc/wifi`. No Android 9, isso
foi removido. O tablet do autor veio do 8.1 sem apagar os dados, por isso já tinha o arquivo.

Correção: `sprdwl_load.sh` copia o modelo no início do sistema, se o arquivo não existir.
`fix-update-binary` é o instalador do ZIP pequeno, para quem já está no teste 1.
