# Teste 6: teste 5 + Bluetooth, gravação de vídeo e velocidade

Imagem do teste 5 mais `hal-shims/` e `velocidade/`. O kernel é o original do v3. Dá para instalar
por cima dos testes 1 a 5 sem Wipe.

## Como refazer

1. Monte a imagem do teste 5 (`completo-teste5/`).
2. `hal-shims/build.sh <system extraído> <shims>`.
3. Em `build.prop`, troque o marcador para `gtexslte-wifi-teste6`.
4. `edit6.sh system-nova.img build.prop <shims>`.
5. Empacote com `wifi-teste1/pack.py`.

SHA-256 do ZIP: `f9b422c893fd04f3b1eb3e53197ece4496d55dc59b62cd747e9b75b5c1c2d55e`

Conferido em simulação com o instalador do próprio ZIP. Estas correções seguem no teste 8, que rodou em um SM-T285M.
