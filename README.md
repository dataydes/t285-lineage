> ⚠ Este é um fork de estudo do projeto [Simi4/t285-lineage](https://github.com/Simi4/t285-lineage), desenvolvido com ajuda de inteligência artificial (Claude). Use por sua conta e risco.


## A proposta

Reduzir a obsolescência dos aparelhos eletrônicos. Muito equipamento ainda funciona, mas é deixado de lado porque o fabricante parou de atualizar o sistema. Este projeto tenta dar mais tempo de uso a um tablet de 2016.

Todos podem ajudar, mesmo sem experiência com firmware: a inteligência artificial ajuda a entender o código, encontrar defeitos e modernizar o sistema. Testar no seu aparelho, relatar o que falhou e melhorar a documentação também contam.

*Our goal is to reduce electronics obsolescence. Anyone can help improve and modernize older devices, using AI as a helper.*

## O que este fork acrescenta (até o teste 11)

Correções para o Android 9 (`lineage-16.0-v3`), testadas em um único **SM-T285M**, onde o pacote completo do teste 8 foi instalado por cima do teste 7 e também do zero, e iniciou sem travamentos. O teste 11 junta a ele um kernel modificado, que rodou uma noite nesse tablet, um ajuste no script de velocidade e uma correção na busca de redes Wi-Fi. Ele foi instalado por cima do teste 8 e iniciou sem travamentos.

**Para instalar ou atualizar, siga o [passo a passo](INSTALAR.md), por sua conta e risco.**

| Área | O que mudou | Pasta |
|---|---|---|
| Wi-Fi | conecta, navega e deixa de cair; funciona em instalação limpa | [`wifi-teste1`](lineage-16.0/wifi-teste1) a [`wifi-teste4`](lineage-16.0/wifi-teste4) |
| Navegador | as páginas abrem (antes paravam em 10%) | [`navegador-fix`](lineage-16.0/navegador-fix) |
| Bluetooth | não reinicia mais sem parar | [`bluetooth-fix`](lineage-16.0/bluetooth-fix), [`hal-shims`](lineage-16.0/hal-shims) |
| Câmera | grava vídeo com as câmeras traseira e frontal; vídeos com som | [`completo-teste7`](lineage-16.0/completo-teste7), [`completo-teste8`](lineage-16.0/completo-teste8) |
| GPS | acha a posição só com satélites, sem internet | [`gps`](lineage-16.0/gps) |
| Modem | o Android conversa com o modem, enxerga a rede e mantém o IMEI original; **testado só sem chip** | [`modem`](lineage-16.0/modem) |
| Velocidade | a memória RAM fica na velocidade máxima com a tela ligada | [`ram-rapida`](lineage-16.0/ram-rapida), [`velocidade`](lineage-16.0/velocidade) |
| Bateria | com a tela apagada, o tablet dormiu 92% do tempo e gastou 29 mA em média, numa noite de quase 7 horas; com o kernel original foram 35% e 111 mA, mas em só 17 minutos | [`kernel-desempenho`](lineage-16.0/kernel-desempenho), [`bateria`](lineage-16.0/bateria) |
| Sistema enxuto | ZIP separado que desativa aplicativos dispensáveis em 1,5 GB, e dá para desfazer | [`enxuto`](lineage-16.0/enxuto) |
| Loja | F-Droid incluído no pacote | [`completo-teste5`](lineage-16.0/completo-teste5) |

**Publicado sem testar, e sem previsão de teste por aqui:** sinal, 4G, SMS e ligações com chip; instalação vindo direto do sistema da Samsung; alguns dias de uso contínuo; GPS em movimento.

**Defeitos conhecidos:** com a tela apagada e o Wi-Fi ligado, mas sem rede conhecida por perto, o tablet acordava a cada 2 segundos e gastava mais bateria; [`wifi-espera`](lineage-16.0/wifi-espera) traz a correção, que funcionou em duas reconexões, mas não foi testada por muitas horas sem rede. Com ela, o tablet pode demorar até uns 16 minutos para voltar ao Wi-Fi com a tela apagada. O atalho do navegador já falhou uma vez depois de uma instalação do zero, e a causa não foi provada.

*In short: a study fork, made with AI help, that fixes Wi-Fi, browser, Bluetooth, video recording, GPS, battery use and RAM speed on the Android 9 port. The modem starts, but SIM, LTE, SMS and calls are untested, and so are several days of use.*

# LineageOS 14.1 (Android 7.1.2) for the Galaxy Tab A 7.0 LTE 2016 — SM-T285 (`gtexslte`)

An up-to-date, unofficial LineageOS 14.1 build for the **SM-T285** (the Spreadtrum SC9830 LTE
model; not the Wi-Fi-only SM-T280). It starts from the smt285 / jedld device trees and carries
2026 security backports, a CVE-patched kernel, a camera fix and a user charge limit.

> **Status: beta.** Built and tested on one SM-T285 (EUR, bootloader T285XXS0ARJ2).
> Not yet confirmed: **SIM / LTE / calls**, GPS fix, and the final `orig-kernel` fallback package.

## Work in progress: LineageOS 16.0 (Android 9 Pie) — `gtexslte`

An experimental **LineageOS 16.0 (Android 9 Pie)** port on top of our 15.1 v31 work. On the test SM-T285 it boots to a working desktop with **correct screen orientation, working touchscreen and hardware keys, stable USB ADB, sound/music playback, and working camera preview + JPEG photo saving**; Wi-Fi turns on and brings up `wlan0` (re-adding the Wi-Fi network manually). SELinux runs permissive; LTE/Bluetooth are out of scope.

- Status, fixes explanation, build instructions & patch table: **[lineage-16.0/README.md](lineage-16.0/README.md)**
- Full source patch series (12 repositories): `lineage-16.0/patches/`

## New in this fork: LineageOS 15.1 (Android 8.1) — v31

Alongside the LineageOS 14.1 kit below, this fork documents our experimental **LineageOS 15.1 (Android 8.1 Oreo)** build **v31** for the same **SM-T285 (`gtexslte`)** — featuring a zero-copy direct display scanout path, **working back-camera preview and photo capture**, tuned interactive governor and VNSWAP swap.

- Details, benchmarks, install instructions & source patch table: **[lineage-15.1/README.md](lineage-15.1/README.md)**
- All source patches (kernel 3.10.107, device tree, gralloc/sprdfb, Wi-Fi HAL, build fixes): `lineage-15.1/patches/`
- Downloads: https://github.com/Simi4/t285-lineage/releases

---

## Why this build

| | this build | smt285 LOS 14.1 / diOS / /e/ | jedld LOS 14.1 | chunbug LOS 19.1 (A12) |
|---|---|---|---|---|
| Last update | Nov 2026 | 2021 (deprecated) | 2017–18 (alpha) | Nov 2026 (source only) |
| Android framework fixes | LineageOS cm-14.1 backports merged up to Oct 2026 | ~mid 2021 | 2018 | A12 |
| Kernel CVE backports | +727 CVEs (AXP.OS) | – | – | – |
| Camera | ✅ both, fixed HAL | ? | ? | ❌ disabled |
| SIM / LTE | stack present, untested | reported working | reported working | ❌ removed |
| Smoothness | 7.1 | 7.1 | 7.1 | very janky (author's numbers) |

## What works (tested on hardware)

- Boots in ~45 s; Wi-Fi; audio; accelerometer / auto-rotate; both cameras (Snap app);
  USB/MTP/adb; charge limit (kernel side + app).
- Untested: SIM/LTE/calls/SMS, GPS fix, Bluetooth audio, video recording quality.

## Extras

- **Charge limit** — *Charge limit* app (launcher, also **Settings → Device**, plus a Quick Settings
  tile). Pick 40–95 %: charging pauses there while the tablet keeps running from the charger and
  resumes 5 % lower. Off by default; survives reboots; not applied while charging powered-off.
- **Camera fix** — the prebuilt camera HAL read the wrong gralloc field and crashed ~1 s after
  opening; it is binary-patched at build time ([camfix/](camfix/README.md)). The camera app is
  **Snap** (Camera1 API), because AOSP Camera2 cannot see the front camera on this HAL1 device.
- **No build-time dexpreopt** — on purpose: the host-built boot image breaks certificate parsing on this
  ART version (system_server crash loop on the first HTTPS connection, see the device tree commit).
  The tablet compiles its own boot image on first boot (slower first boot), and apps get optimized
  in the background while charging.
- **TWRP 3.1.1 recovery** (optional, separate download) — install the `-TWRP.zip` updates and GApps,
  make backups (including the modem and NV/IMEI partitions), ADB sideload, file manager. Built from
  TeamWin's android-7.1 source with this device tree; tested on hardware.
- **No phone-home** — no OTA server; the LineageOS Updater is removed. New builds appear as
  [GitHub releases](../../releases).

## Security notes (read these)

- **Settings shows security patch `2021-06-05`.** LineageOS stopped bumping that label, but
  cm-14.1 kept receiving backported fixes (framework fixes authored up to Sep 2025, merged up to
  Oct 2026). No single date is accurate, so the label is left as is.
- **Kernel**: Linux 3.10.107 + 727 CVE backports from
  [AXP.OS kernel_patches](https://codeberg.org/AXP-OS/kernel_patches). 14 more could not be used
  (they need newer kernel APIs): [kernel-cve/drop-list.txt](kernel-cve/drop-list.txt).
- **Bluetooth** uses the device's prebuilt stack (~2018–2020) and does not get the new BT fixes.
  Keep Bluetooth off when you are not using it.
- **SELinux is permissive** (inherited from the device tree; its policy was never finished).
- Bootloader and modem firmware come from Samsung's last stock release; flash the latest stock
  firmware for your region before installing (see [FLASHING.md](FLASHING.md)).
- Release builds are signed with private release keys (not the public AOSP test-keys).
- `userdebug` build: adb root is available but **off by default** (Developer options → Root access).
- WebView is Chromium 119 — the last version that supports Android 7.

## Install

See **[FLASHING.md](FLASHING.md)** (Odin or Heimdall, data wipe, fallback, TWRP, GApps, back to stock).
Two packages per release:

- `…-cve-kernel` — recommended.
- `…-orig-kernel` — same system, kernel without the CVE backports (fallback if the other misbehaves).
- `twrp-3.1.1-…-gtexslte.tar.md5` / `.img` — TWRP recovery (optional).

**Google apps:** not included. Play services still supports Android 7.0+ (as of mid 2026), so
OpenGApps **arm / 7.1 / pico** can be flashed with TWRP — see FLASHING.md.

Coming from stock, another ROM, or a build signed with different keys requires a data wipe.

## Build it yourself

Needs Linux, Docker, ~150 GB disk, 16 GB+ RAM.

```sh
git clone https://github.com/t-shock/t285-lineage && cd t285-lineage
./run.sh image            # Ubuntu 20.04 build container (Java 8, python2, heimdall)
./run.sh sync             # pinned sources from default.xml into ./src  (~35 GB)
./run.sh patches          # framework patches + camera HAL fix (idempotent)
./run.sh build cve-kernel # -> dist/cve-kernel/  (Odin tar, TWRP zip, images, SHA256SUMS)
./run.sh twrp             # -> dist/twrp/  TWRP recovery (separate out-twrp/ dir)
```

- Signing: put your own `releasekey/platform/shared/media/cyngn-app/cyngn-priv-app` `.pk8` +
  `.x509.pem` in `./keys/` (AOSP `development/tools/make_key`). Without them the build uses the
  public test-keys and says so.
- Fallback kernel: `git -C src/kernel/samsung/gtexslte checkout t285-orig-chglimit` then
  `./run.sh build orig-kernel`.
- `local_manifests/gtexslte.xml` builds on top of the *latest* LineageOS cm-14.1 instead of the
  pinned snapshot.

## Sources

| Repo | Branch | What |
|---|---|---|
| [t-shock/device_samsung_gtexslte](https://github.com/t-shock/device_samsung_gtexslte) | `lineage-14.1-t285` | device tree (fork of smt285) |
| [t-shock/kernel_samsung_gtexslte](https://github.com/t-shock/kernel_samsung_gtexslte) | `t285-cve-chglimit`, `t285-orig-chglimit` | kernel (GPL source of the released kernels) |
| [smt285/vendor_samsung_gtexslte](https://github.com/smt285/vendor_samsung_gtexslte) | `android-7.1` | proprietary blobs (unchanged; not redistributed here) |
| [smt285/hardware_sprd](https://github.com/smt285/hardware_sprd), [android_patches](https://github.com/smt285/android_patches), [degas-mkbootimg](https://github.com/smt285/degas-mkbootimg) | | unchanged |
| [TeamWin/android_bootable_recovery](https://github.com/TeamWin/android_bootable_recovery/tree/android-7.1) | `android-7.1` | TWRP 3.1.1 source |
| [LineageOS](https://github.com/LineageOS/android/tree/cm-14.1) | `cm-14.1` | everything else |

## Changelog

- **lineage-14.1-20261130-r2** — fixes a restart loop: in r1, Android restarted (system_server
  crash) as soon as Wi-Fi connected. Cause: the build-time precompiled boot image (dexpreopt)
  stored a reflection pointer used by X.509 certificate parsing at the wrong address, so the first
  HTTPS connection in any process crashed. r2 disables build-time dexpreopt; the tablet compiles
  its own boot image on first boot (~3 min). Same signing keys, so r1 → r2 needs no wipe.
- **lineage-14.1-20261130** (r1) — withdrawn; its ROM files were removed from the release.

## Credits

- **jedld** (Joseph Emmanuel Dayo) — original SM-T285 device tree and LineageOS 14.1 bring-up.
- **steadfasterX / smt285** — device, kernel and vendor trees, framework patches, diOS / /e/.
- **LineageOS** — cm-14.1 and its ongoing security backports.
- **AXP.OS / DivestOS (Divested Computing Group)** — kernel CVE patch database and cve_checker.
- **TeamWin** — TWRP.

## License

Scripts and the ChargeLimit app: Apache-2.0 ([LICENSE](LICENSE)). Kernel: GPL-2.0 (see the kernel
fork). Samsung/Spreadtrum proprietary files are not part of this repository; release images contain
them as every ROM for this device does. Not affiliated with Samsung or LineageOS.
