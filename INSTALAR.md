# Instalar ou atualizar o Android 9 (teste 8) no Galaxy Tab A 7.0 LTE

> 🛑 **Por sua conta e risco.** Instalar um sistema alternativo pode apagar seus dados, anular a garantia (Knox) e até inutilizar o tablet. Este é um projeto de estudo, feito com ajuda de IA, sem garantia nem suporte. Se você depende do tablet, não instale.

Arquivo: `lineage-16.0-v3-gtexslte-wifi-teste8.zip` (439.461.001 bytes), na página de [Releases](../../releases).

## Antes de decidir

**Só para o SM-T285 (`gtexslte`).** Confira o modelo na etiqueta traseira. O SM-T285M, a versão latino-americana, também serve e é o modelo em que tudo foi testado. Depois de instalado, o Android mostra "SM-T285" nos dois casos, então vale o que está na etiqueta. **O ZIP não verifica o modelo**, então não vai impedir você de instalá-lo no aparelho errado. Não use no SM-T280 (só Wi-Fi) nem no SM-T285YD.

**O que foi testado:** um único tablet, um SM-T285M (América Latina, banda base `T285MUBU0ARA1`) com TWRP 3.0.2-1, no dia 1º de janeiro de 2027. O teste 8 entrou como atualização do teste 7, sem Wipe, e não travou.

| Aprovado no teste 8 | Detalhe |
|---|---|
| Vídeo | som e imagem nas duas câmeras; o primeiro segundo pode sair mudo |
| Fones | com fio e Bluetooth |
| Wi-Fi e navegador | conectam e abrem páginas |
| GPS | posição em cerca de 3 minutos, precisão média de 11 metros, a céu aberto |
| Modem, sem chip | inicia e enxerga a rede; o IMEI continua igual ao da etiqueta |

**Publicado sem testar** (não há previsão de teste por aqui; se você testar, conte o resultado):

- **Com chip:** sinal, 4G, SMS e ligações. Nada disso foi testado.
- **Instalação do zero** do teste 8, ou vindo direto do sistema da Samsung. A última instalação do zero foi a do teste 1, vindo de outra ROM com Android 7.
- **Uso contínuo** por alguns dias. Os testes duraram algumas horas.
- GPS em movimento.

**Bateria:** parado com a tela apagada, o tablet quase não entra em sono profundo, então pode descarregar mais rápido do que deveria. Isso foi visto no teste 7, e o gasto ainda não foi medido.

**Não conte com este tablet para ligações de emergência.** O modem só foi testado sem chip.

**Segurança:** o sistema usa chaves públicas de teste, SELinux em modo permissivo e correções do Android de janeiro de 2022. Não use para banco, compras ou e-mail principal. Não há Google Play.

## 1. Prepare

1. Copie suas fotos e arquivos para outro lugar.
2. Remova sua conta Google do tablet, se houver.
3. Guarde no PC a firmware original da Samsung **do seu modelo e da sua região**. Ela é o caminho de volta. Um SM-T285M precisa da firmware de SM-T285M.
4. Baixe o ZIP e confira se ele chegou inteiro. No PowerShell do Windows:

   ```powershell
   Get-FileHash .\lineage-16.0-v3-gtexslte-wifi-teste8.zip
   ```

   O resultado deve ser exatamente:

   ```
   8725D2FA3578DA45E0E126C28CC702BCC9528AFA3DC7D7B0AF9857B7DF3B8797
   ```

5. Copie o ZIP para um microSD, sem descompactar, e deixe uns 8 GB livres para o backup.
6. Carregue a bateria acima de 70%.

## 2. Entre no TWRP

Desligue o tablet e segure **Volume +, Home e Ligar** até aparecer **TWRP** ou **Team Win**.

Se aparecer o recovery da Samsung, você ainda não tem o TWRP. Siga a parte "Optional: TWRP recovery" do [guia do autor original](FLASHING.md), que explica a instalação com o Odin. O arquivo do TWRP fica nas [releases dele](https://github.com/Simi4/t285-lineage/releases).

## 3. Faça o backup (não pule)

1. Toque em **Backup** e escolha o microSD em **Select Storage**.
2. Marque **Boot**, **System** e **Data**.
3. Marque também **EFS**, **Modem** e tudo que tiver **NV** no nome, se aparecer. Ali ficam o IMEI e a calibração do rádio, que são únicos do seu aparelho.
4. Deslize e espere terminar sem erro em vermelho.
5. Copie a pasta `TWRP` do cartão para o PC. Não publique nem compartilhe esse backup.

## 4a. Atualizar (quem já usa os testes 1 a 7)

**Não faça Wipe.** Seus aplicativos e configurações continuam. O GPS e o modem já estão neste pacote: não instale depois os ZIPs separados deles. Os outros ZIPs auxiliares saem com a atualização; se quiser um deles de volta, instale de novo, na versão que aceita o teste 8.

1. No TWRP, toque em **Install**, escolha o microSD e o ZIP, e deslize.
2. A tela deve mostrar `dataydes: v3 corrigido + F-Droid (teste 8)`.
3. Se terminar sem erro, toque em **Reboot System**. Se o TWRP oferecer instalar um aplicativo, recuse.

## 4b. Instalar do zero (quem vem da Samsung ou de outra ROM)

**Isto apaga aplicativos, contas e configurações.** Quem usa a v3 do autor original também deve seguir por aqui, porque manter os dados dela não foi testado.

1. No TWRP, toque em **Wipe** e deslize em **Swipe to Factory Reset**.
2. Volte e siga os três passos de "Atualizar".

A mensagem `E:unknown command [log]` é inofensiva. **Com qualquer outro erro, não reinicie:** tire uma foto e restaure o backup (parte 6).

## 5. Primeiro início

- O primeiro início demora mais que o normal. Se passar de 20 minutos no logotipo, vá para a parte 6.
- Nos primeiros minutos o tablet pode ficar lento, porque compila os aplicativos mais usados.
- A loja é o **F-Droid**. Cada instalação ou atualização pede uma confirmação.

## 6. Voltar atrás

**Para o sistema que você tinha:** no TWRP, faça **Wipe > Swipe to Factory Reset**, abra **Restore**, escolha o backup e marque **Boot, System e Data**. Só restaure EFS, Modem e NV se eles tiverem sido danificados, e apenas no mesmo tablet de onde saíram.

**Para o sistema da Samsung (apaga tudo e remove o TWRP):**

1. Com o tablet desligado, segure **Volume −, Home e Ligar**, e aperte **Volume +** no aviso.
2. No Odin, coloque os arquivos da firmware do seu modelo em BL, AP, CP e CSC.
3. Deixe **Re-Partition** desligado, clique em **Start** e espere **PASS**.

## Créditos

A base é o LineageOS 16.0 v3 de [Simi4/t285-lineage](https://github.com/Simi4/t285-lineage), que por sua vez parte dos trabalhos de smt285 e jedld. Problemas desta versão são deste fork: por favor, não os relate ao autor original.

---

**English summary.** Install at your own risk; this is a study project made with AI help, tested on a single SM-T285M. SM-T285 (`gtexslte`) only, and the ZIP does **not** check the model. Video with sound, wired and Bluetooth headphones, Wi-Fi and outdoor GPS work, and the IMEI is unchanged. Still untested: anything with a SIM (signal, LTE, SMS, calls), a clean install of this version, and several days of use. Do not rely on it for emergency calls. In TWRP: back up Boot, System, Data, EFS, Modem and NV; then flash the ZIP. Do a factory reset first unless you are updating from teste 1–7. SHA-256: `8725d2fa3578da45e0e126c28cc702bcc9528afa3dc7d7b0af9857b7df3b8797`.
