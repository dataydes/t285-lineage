# Instalar ou atualizar o Android 9 (teste 11) no Galaxy Tab A 7.0 LTE

> 🛑 **Por sua conta e risco.** Instalar um sistema alternativo pode apagar seus dados, anular a garantia (Knox) e até inutilizar o tablet. Este é um projeto de estudo, feito com ajuda de IA, sem garantia nem suporte. Se você depende do tablet, não instale.

Arquivo: `lineage-16.0-v3-gtexslte-teste11.zip` (439.358.290 bytes), na página de [Releases](../../releases).

## Antes de decidir

**Só para o SM-T285 (`gtexslte`).** Confira o modelo na etiqueta traseira. O SM-T285M, a versão latino-americana, também serve e é o modelo em que tudo foi testado. Depois de instalado, o Android mostra "SM-T285" nos dois casos, então vale o que está na etiqueta. **O ZIP não verifica o modelo**, então não vai impedir você de instalá-lo no aparelho errado. Não use no SM-T280 (só Wi-Fi) nem no SM-T285YD.

**O que foi testado:** um único tablet, um SM-T285M (América Latina, banda base `T285MUBU0ARA1`) com TWRP 3.0.2-1, nos dias 1 e 2 de janeiro de 2027. O teste 11 é o teste 8 com três mudanças: um kernel modificado, um ajuste no script que compila os aplicativos e uma correção na busca de redes Wi-Fi. O teste 11 entrou como atualização do teste 8, sem Wipe, e iniciou sem travamentos, com Wi-Fi, câmeras, som, GPS e modem respondendo. O teste 11 não foi instalado do zero. O teste 8 entrou como atualização do teste 7, sem Wipe, e depois do zero, já com esse kernel; nos dois casos iniciou sem travamentos.

| Aprovado no teste 8 | Detalhe |
|---|---|
| Vídeo | som e imagem nas duas câmeras; o primeiro segundo pode sair mudo |
| Fones | com fio e Bluetooth |
| Wi-Fi e navegador | conectam e abrem páginas |
| GPS | posição em cerca de 3 minutos, precisão média de 11 metros, a céu aberto |
| Modem, sem chip | inicia e enxerga a rede; o IMEI continua igual ao da etiqueta |

Os testes desta tabela foram feitos com o kernel original. Com o kernel do teste 11, o tablet passou uma noite ligado sem travar.

**Bateria:** nessa noite, com a tela apagada, sem chip e com o Wi-Fi ligado, o tablet dormiu 92% do tempo e foi de 97% a 92% em quase 7 horas.

**Publicado sem testar** (não há previsão de teste por aqui; se você testar, conte o resultado):

- **Com chip:** sinal, 4G, SMS e ligações. Nada disso foi testado.
- **Instalação vindo direto do sistema da Samsung.**
- **Uso contínuo** por alguns dias.
- GPS em movimento.

**Defeitos conhecidos:**

- Com a tela apagada e o Wi-Fi ligado, mas sem rede conhecida por perto, o tablet acordava a cada 2 segundos e gastava mais bateria. No teste 11, ele espera entre 1 e 16 minutos de uma busca para outra. A correção funcionou em duas reconexões no tablet, mas **não foi testada por muitas horas sem rede**. Se notar gasto alto fora de casa, desligue o Wi-Fi.
- Por causa dessa espera, com a tela apagada o tablet pode demorar até uns 16 minutos para voltar ao Wi-Fi. Acenda a tela para ele procurar a rede na hora.
- O atalho do navegador que vem na tela inicial já deixou de responder depois de uma instalação do zero, e a causa não foi provada. Se acontecer, abra o Navegador pela lista de aplicativos e arraste um atalho novo.

**Não conte com este tablet para ligações de emergência.** O modem só foi testado sem chip.

**Segurança:** o sistema usa chaves públicas de teste, SELinux em modo permissivo e correções do Android de janeiro de 2022. Não use para banco, compras ou e-mail principal. Não há Google Play.

## 1. Prepare

1. Copie suas fotos e arquivos para outro lugar.
2. Remova sua conta Google do tablet, se houver.
3. Guarde no PC a firmware original da Samsung **do seu modelo e da sua região**. Ela é o caminho de volta. Um SM-T285M precisa da firmware de SM-T285M.
4. Baixe o ZIP e confira se ele chegou inteiro. No PowerShell do Windows:

   ```powershell
   Get-FileHash .\lineage-16.0-v3-gtexslte-teste11.zip
   ```

   O resultado deve ser exatamente:

   ```
   7F182FF52F72CC801ADA85EE901489ED065F48289061D7F4EE0A63C38836F9C4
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

## 4a. Atualizar (quem já usa os testes 1 a 10)

**Não faça Wipe.** Seus aplicativos e configurações continuam. O GPS e o modem já estão neste pacote: não instale depois os ZIPs separados deles. Os outros ZIPs auxiliares saem com a atualização; se quiser um deles de volta, instale de novo, na versão que aceita o teste 11.

1. No TWRP, toque em **Install**, escolha o microSD e o ZIP, e deslize.
2. A tela deve mostrar `dataydes: v3 corrigido + F-Droid (teste 11)`.
3. Se terminar sem erro, toque em **Reboot System**. Se o TWRP oferecer instalar um aplicativo, recuse.

## 4b. Instalar do zero (quem vem da Samsung ou de outra ROM)

**Isto apaga aplicativos, contas e configurações.** Quem usa a v3 do autor original também deve seguir por aqui, porque manter os dados dela não foi testado.

1. No TWRP, toque em **Wipe** e deslize em **Swipe to Factory Reset**.
2. Volte e siga os três passos de "Atualizar".

A mensagem `E:unknown command [log]` é inofensiva. **Com qualquer outro erro, não reinicie:** tire uma foto e restaure o backup (parte 6).

## 5. Primeiro início

- O primeiro início demora mais que o normal, também na atualização. Se passar de 20 minutos no logotipo, vá para a parte 6.
- Nos primeiros minutos o tablet pode ficar lento, porque compila os aplicativos mais usados.
- A loja é o **F-Droid**. Cada instalação ou atualização pede uma confirmação.

## 6. Voltar atrás

**Só para o kernel original**, se o tablet não ligar ou a tela falhar: instale no TWRP o `t285-kernel-original-v4.zip`, da mesma página. Ele não mexe no sistema nem nos seus dados.

**Para o sistema que você tinha:** no TWRP, faça **Wipe > Swipe to Factory Reset**, abra **Restore**, escolha o backup e marque **Boot, System e Data**. Só restaure EFS, Modem e NV se eles tiverem sido danificados, e apenas no mesmo tablet de onde saíram.

**Para o sistema da Samsung (apaga tudo e remove o TWRP):**

1. Com o tablet desligado, segure **Volume −, Home e Ligar**, e aperte **Volume +** no aviso.
2. No Odin, coloque os arquivos da firmware do seu modelo em BL, AP, CP e CSC.
3. Deixe **Re-Partition** desligado, clique em **Start** e espere **PASS**.

## Créditos

A base é o LineageOS 16.0 v3 de [Simi4/t285-lineage](https://github.com/Simi4/t285-lineage), que por sua vez parte dos trabalhos de smt285 e jedld. Problemas desta versão são deste fork: por favor, não os relate ao autor original.

---

**English summary.** Install at your own risk; this is a study project made with AI help, tested on a single SM-T285M. SM-T285 (`gtexslte`) only, and the ZIP does **not** check the model. teste 11 was installed over teste 8 without a wipe and starts without crashes; it was not installed clean. It is teste 8 plus a modified kernel that ran for one night and a Wi-Fi scan fix that had no long test. Video with sound, wired and Bluetooth headphones, Wi-Fi and outdoor GPS passed on teste 8, and the IMEI is unchanged. Still untested: anything with a SIM (signal, LTE, SMS, calls), installing straight from Samsung firmware, and several days of use. Do not rely on it for emergency calls. In TWRP: back up Boot, System, Data, EFS, Modem and NV; then flash the ZIP. Do a factory reset first unless you are updating from teste 1–10. SHA-256: `7f182ff52f72cc801ada85ee901489ed065f48289061d7f4ee0a63c38836f9c4`.
