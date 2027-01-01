# Navegador para em 10%

**Sintoma:** com a internet funcionando, nenhuma página abre no navegador da ROM.

    webview_zygote: JNI FatalError called: (com.android.webview:sandboxed_process0)
    Failed open(/sys/kernel/debug/tracing/trace_marker, 1): Permission denied

**Causa:** o WebView mostra cada página em um processo separado e sem privilégios, que precisa
reabrir esse arquivo. O `atrace.rc` do Android libera o acesso em `late-init`, mas neste aparelho
o `/system` só é montado depois disso (late-init aos 3,07 s; `atrace.rc` lido aos 3,36 s). A ação
nunca roda e o processo da página aborta.

**Correção no tablet:** `t285-navegador.rc` libera o arquivo em `on boot`.

**Na compilação completa:** patch 0040 de `device_samsung_gtexslte`. Ainda não compilado.

## Atalho de fábrica que "não respondia"

Relatado em 01/01/2027. O atalho da barra de baixo aponta para o lugar certo (`org.lineageos.jelly/.MainActivity`, lido
no `launcher.db-wal` do tablet), e é o mesmo alvo do atalho que o substituiu. Ele foi trocado em 28/12/2026 às 15:39,
quando esta correção ainda não estava instalada. A causa mais provável é, portanto, o defeito acima, e não o atalho.
Nenhuma mudança na tela inicial foi necessária. Falta confirmar em uma instalação do zero, pois a atualização preserva
a tela inicial antiga.
