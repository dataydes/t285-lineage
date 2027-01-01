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

## Atalho de fábrica que não funciona (em aberto)

Em 01/01/2027, numa instalação do zero do teste 8, o atalho da barra de baixo voltou a falhar. A explicação anterior
(defeito das páginas, já corrigido) não se sustenta. O que se sabe:

- `APP_BROWSER` não resolve para nada, e o layout padrão cai na segunda opção, `http://www.example.com/`, que resolve
  para `org.lineageos.jelly/.MainActivity`. O atalho de 28/12 tinha esse alvo, igual ao do atalho criado à mão, a menos
  de `package=`;
- nessa instalação, `t285-velocidade.sh` abria e encerrava o navegador à força. Não está provado que seja a causa.

Falta o registro do sistema no momento do toque.
