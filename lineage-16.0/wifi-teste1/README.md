# Android 9 v3, somente Wi-Fi, teste 1

Correções aplicadas sobre a imagem pronta do `lineage-16.0-v3`, sem recompilar o Android.
Feito com ajuda de IA (Claude). Estas correções seguem no teste 8, que rodou em um SM-T285M.

| Mudança | Onde | Por quê |
|---|---|---|
| Montar as pastas de fotos diretamente | `/system/bin/sdcard`, 2 instruções (`patch_sdcard.py`) | É a correção `sdcard.cpp` do autor, que ficou fora do ZIP v3 |
| `ro.radio.noril=yes` | `/system/build.prop` | O app Telefone deixa de esperar por um modem que não responde |
| Remover `IRadio` e `IOemHook` | `/system/vendor/manifest.xml` | O sistema não anuncia mais um modem inexistente |
| Remover `rild.rc`, `rild.legacy.rc` e `android.hardware.telephony.gsm.xml` | `/system` | O serviço do modem não inicia, e o tablet não se declara telefone |
| `ro.adb.secure=1`, `ro.secure=1` | `/system/build.prop` | Alinha com o `default.prop` do boot, que já usava 1 e prevalece |

O `boot.img` (kernel) é o original do v3.

## Como refazer

1. Extraia `system.new.dat.br` do ZIP v3 para `system.img` (brotli + sdat2img).
2. Gere `sdcard` com `patch_sdcard.py`, e edite `build.prop` e `manifest.xml` como na tabela.
3. Em uma cópia da imagem: `edit.sh system-nova.img pasta-com-os-3-arquivos`.
4. `pack.py system.img system-nova.img v3.zip saida.zip build.prop`.

## Fora deste teste

Modem, GPS, chaves de assinatura próprias, SELinux e as correções de kernel da versão 7.1.
