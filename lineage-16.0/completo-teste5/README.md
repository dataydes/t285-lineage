# Teste 5: ZIP único com todas as correções e F-Droid

Junta, sobre a imagem pronta do `lineage-16.0-v3`, os testes 1 a 4, a correção do navegador, a do
Bluetooth e o F-Droid. O kernel é o original do v3. O ajuste de memória (`enxuto/`) fica de fora.

Dá para instalar por cima dos testes 1 a 4 sem Wipe: o ZIP só regrava `/system` e o kernel.

## F-Droid

- APK oficial 1.23.2 (1023052), baixado da página de versões do projeto no GitLab.
- SHA-256 do arquivo: `985f5181d48bb6bafd54083a048b391271e0ab28385881cc41294fb01a222762`.
- O certificado (`43238d51...a9c9ccab`) é igual ao que o próprio F-Droid fixa no código da
  *Privileged Extension*. O `edit5.sh` para se for outro.
- Se o F-Droid já estiver instalado, o Android 9 mantém os dados e a versão mais nova das duas
  (`PackageManagerService`, trecho "A new system app appeared"). As atualizações vão para `/data`.
- Vai em `/system/app`, sem privilégio. Cada atualização pede uma confirmação. Instalar sem
  perguntar exigiria a *Privileged Extension*.

## Como refazer

1. Faça as etapas 1 a 3 de `wifi-teste1/` e aplique `wifi-teste2/edit2.sh`.
2. Em `build.prop`, troque o marcador para `gtexslte-wifi-teste5`.
3. `edit5.sh system-nova.img build.prop F-Droid.apk` (precisa de `debugfs` e `apksigner`).
4. Empacote com `wifi-teste1/pack.py`.

SHA-256 do ZIP: `e548975f496a28cd406320a17ef2b43fad6ab07f2135f4e5215000c8ed68ae2a`

Conferido em simulação com o instalador do próprio ZIP. Estas correções seguem no teste 8, que rodou em um SM-T285M.
