# Atalho de fábrica do navegador

Feito com ajuda de IA. **Ainda não testado em um tablet.**

Numa instalação do zero, o atalho do navegador na barra de baixo não reagiu ao dedo, sem nenhum aviso. Um atalho criado à
mão, na posição 5, funciona. A causa ainda não é conhecida, e **o atalho em si é válido**: tocado por `input tap` no mesmo
sistema, abriu o navegador nas duas vezes. No horário da reclamação, o registro não mostra nenhuma abertura pedida pela
tela inicial. Falta saber se o toque do dedo chega ao Android na posição 3.

`hotseat.py` muda só `res/xml/dw_phone_hotseat.xml` do Trebuchet: o atalho passa a citar
`org.lineageos.jelly/.MainActivity` e vai para a posição 5, como o que funcionou.

    hotseat.py original.apk sem-assinatura.apk 5
    zipalign 4 sem-assinatura.apk alinhado.apk
    apksigner sign --key testkey.pk8 --cert testkey.x509.pem --min-sdk-version 21 --out Trebuchet.apk alinhado.apk

A chave é a `testkey` pública do AOSP, a mesma que já assina o aplicativo na ROM. Só vale para uma tela inicial nova:
quem atualiza mantém a sua.
