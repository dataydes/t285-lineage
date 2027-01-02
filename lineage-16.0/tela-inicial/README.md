# Atalho de fábrica do navegador

Feito com ajuda de IA. **Ainda não testado em um tablet.**

Numa instalação do zero, o atalho do navegador na barra de baixo não reage ao toque, sem nenhum aviso. Um atalho criado à
mão, na posição 5, funciona. A causa ainda não é conhecida. As diferenças entre os dois são o `package=` no intent, que
vem de `getLaunchIntentForPackage`, e a posição (3 no de fábrica).

`hotseat.py` muda só `res/xml/dw_phone_hotseat.xml` do Trebuchet: o atalho passa a citar
`org.lineageos.jelly/.MainActivity` e vai para a posição 5, como o que funcionou.

    hotseat.py original.apk sem-assinatura.apk 5
    zipalign 4 sem-assinatura.apk alinhado.apk
    apksigner sign --key testkey.pk8 --cert testkey.x509.pem --min-sdk-version 21 --out Trebuchet.apk alinhado.apk

A chave é a `testkey` pública do AOSP, a mesma que já assina o aplicativo na ROM. Só vale para uma tela inicial nova:
quem atualiza mantém a sua.
