# Bibliotecas de apoio: Bluetooth e gravação de vídeo

Duas bibliotecas pequenas que ficam na frente das originais da Samsung/Spreadtrum. As originais
continuam na ROM, sem alteração, com outro nome.

| Nome que o Android procura | Original, agora com o nome |
|---|---|
| `/vendor/lib/libbt-vendor.so` | `libbt-vendor-sprd.so` |
| `/vendor/lib/hw/camera.sc8830.so` | `camera.sc8830-sprd.so` |

## Bluetooth (`libbt-vendor.c`)

No relatório do tablet, o firmware carregava, o chip respondia ao reset e nunca respondia ao comando
seguinte (`0x1005`). O Android desistia em 2 s, reiniciava o Bluetooth e tentava de novo, sem parar.

O chip SC2331 fica surdo por cerca de meio segundo depois do reset. Dois projetos independentes no
mesmo chip mediram isso: [SM-T280deb](https://github.com/maskelog/SM-T280deb)
(`sm-t280-bt-init`) e
[Samsung_Galaxy_J320FN_iOS](https://github.com/Master2388/Samsung_Galaxy_J320FN_iOS)
(`docs/BLUETOOTH.md`). Depois disso ainda haveria outro obstáculo, encontrado no Android 10 do
SM-T280 por [porting-galaxy-tab-a](https://github.com/YIRMELSANCHEZ/porting-galaxy-tab-a): o
LineageOS pergunta por `0xFD53` e só aceita um tipo de resposta que este chip não dá.

A biblioteca segura a resposta do reset por 600 ms, traduz a recusa do `0xFD53`, acorda o chip depois
de uma pausa e repete uma vez um comando padrão que ficou sem resposta.

## Vídeo (`camera.sc8830.c`)

A câmera original só entrega, na gravação, um registro com o endereço do quadro. O codificador H.264
por software do Android 9 precisa do quadro em si e recusava ("Buffer size is too small", depois
"start failed"). A biblioteca avisa ao Android que não aceita registros e copia cada quadro para o
formato que o codificador pede. Prévia e fotos passam direto.

## Compilar e testar

    ./build.sh <system extraído> <pasta de saída>       # clang + lld, sem NDK
    test/run-bt.sh  <system extraído> <chroot com qemu>  # chip simulado
    test/run-cam.sh <system extraído> <chroot com qemu>  # câmera simulada

`test/real-libs.c` carrega as bibliotecas reais da Samsung pela imagem pronta.
Estas correções seguem no teste 8, que rodou em um SM-T285M.
