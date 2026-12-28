# Licenças do Belero Stream

Copyright (C) 2026 Fyw. O Belero Stream é software livre, sob a **GNU GPL versão 3** ([LICENSE](LICENSE)). O nome e a logo Belero Stream não fazem parte dessa permissão.

Tudo o que o app usa é gratuito. Este arquivo diz de onde vem cada peça e o que ela pede em troca. É um resumo para ajudar, não é parecer de um advogado: antes de vender ou distribuir o app, vale confirmar com um.

## Pode usar no seu PC e nas suas lives

Sim, sem pagar nada, inclusive em live que dá dinheiro.

## Para distribuir o app

- O motor é o do OBS (libobs), com licença **GPL versão 2 ou posterior**. Quem distribui um programa feito em cima dele precisa oferecer também o **código-fonte do Belero Stream**, com a mesma licença. Pode cobrar pelo app, mas não pode fechar o código.
- O modelo de recorte de vídeo (Robust Video Matting) é **GPL versão 3**. Com ele dentro, o app inteiro é distribuído pela **GPL 3**, o que a licença do OBS permite ("ou posterior"). Sem ele, volta a valer a GPL 2.
- Leve junto este arquivo, `assets/GPL-2.0.txt`, `assets/GPL-3.0.txt`, `assets/OFL-1.1.txt` e `assets/licencas-terceiros.txt`, que tem os avisos das outras peças.
- Não use o nome nem a logo do OBS como se o app fosse deles.

## Peças que vão dentro do app

| Peça | Para quê | Licença |
|---|---|---|
| libobs, do projeto OBS | cenas, live e gravação | GPL 2 ou posterior |
| obs-ffmpeg-mux, obs-nvenc-test, obs-amf-test e obs-qsv-test, do OBS | clipes, gravação e codificação na placa de vídeo | GPL 2 ou posterior |
| MediaPipe Selfie Segmentation, do Google | fundo da webcam, modelo leve | Apache 2.0 |
| Robust Video Matting (rvm_mobilenetv3_fp32.onnx, v1.0.0), de Peter Lin e outros, github.com/PeterL1n/RobustVideoMatting | fundo da webcam, modelo de vídeo | GPL 3 |
| Método do FidelityFX Super Resolution 1.0, © 2021 Advanced Micro Devices, escrito de novo em src/nitido.cpp | webcam melhorada para 4K | MIT |
| Parakeet TDT 0.6B v3 (int8), da NVIDIA, convertido pelo projeto sherpa-onnx | ouvido da Simone (baixado só se a pessoa quiser) | CC BY 4.0: pede o crédito |
| Qwen3.5 4B (Q4_K_M), da equipe Qwen, convertido pela Unsloth | entendimento da Simone (baixado só se a pessoa quiser) | Apache 2.0 |
| Kokoro v1.0, de hexgrad | as seis vozes da Simone (baixado só se a pessoa quiser). Duas são do próprio Kokoro, pf_dora e pm_alex; as outras quatro são misturas de vozes dele, feitas no PC da pessoa (`src/simone/vozes.h`) | Apache 2.0 |
| eSpeak NG (código, dentro do sherpa-onnx, e dados) | pronúncia da voz | GPL 3 ou posterior. Código-fonte: [a cópia que o sherpa-onnx v1.13.8 usa](https://github.com/csukuangfj/espeak-ng/tree/ed530aa113046142eb5115cf2fc9157854d0ffe1), do [projeto original](https://github.com/espeak-ng/espeak-ng) |
| Silero VAD | percebe quando alguém fala | MIT |
| [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx/tree/v1.13.8) v1.13.8, do k2-fsa | roda o ouvido e a voz | Apache 2.0 |
| llama.cpp e ggml b13595 | roda o entendimento | MIT |
| ONNX Runtime, da Microsoft | roda os modelos | MIT |
| LLVM OpenMP (libomp.dll) | usa vários núcleos do processador | Apache 2.0 com exceções do LLVM |
| Inter, © 2020 The Inter Project Authors | letra | SIL OFL 1.1 |
| Google Sans, © 2025 The Google Sans Project Authors | letra | SIL OFL 1.1 |
| Montserrat, © 2011 The Montserrat Project Authors | letra | SIL OFL 1.1 |
| Phosphor Icons 2.1, © 2020 Phosphor Icons (assets/icones) | ícones da interface no Linux e no Mac | MIT |
| Banco de dados do Unicode 15.0.0, © Unicode, Inc. (src/porta/acentos.inl) | letras com acento no Linux e no Mac | Unicode 3 |
| Simple Icons | logos das plataformas | CC0 1.0 |

O commit "Voz nova da Simone (Beatriz)" do histórico guarda dados de português compilados do eSpeak NG, com seis sons renomeados na `phontab` em 22/12/2026. Eles também são GPL 3 ou posterior, com o código-fonte nos endereços da tabela.

## O que vai junto no instalador (pasta "motor")

O instalador leva o motor do OBS Studio 33.0.3 sem nenhuma mudança, para ninguém precisar instalar o OBS à parte.

| Peça | Para quê | Licença | Código-fonte |
|---|---|---|---|
| OBS Studio 33.0.3 (libobs e plugins) | cenas, live e gravação | GPL 2 ou posterior | https://github.com/obsproject/obs-studio |
| FFmpeg | vídeo e som | LGPL 2.1 / GPL 2 ou posterior | https://ffmpeg.org |
| libaom, libvpx, SVT-AV1, Opus, Ogg, Vorbis e Theora, dentro do FFmpeg | formatos de vídeo e som | BSD | https://github.com/obsproject/obs-deps |
| AMF, da AMD, e libvpl, da Intel, dentro dos plugins do OBS | codificação nas placas AMD e Intel | MIT | https://github.com/GPUOpen-LibrariesAndSDKs/AMF e https://github.com/intel/libvpl |
| x264 | codificação de vídeo no processador | GPL 2 ou posterior | https://www.videolan.org/developers/x264.html |
| Qt 6 | janelas das fontes de navegador | LGPL 3 | https://code.qt.io |
| CEF e Chromium | fonte de navegador | BSD 3 cláusulas | https://github.com/chromiumembedded/cef |
| libcurl | rede | licença curl (tipo MIT) | https://curl.se |
| SRT | envio de vídeo | MPL 2.0 | https://github.com/Haivision/srt |
| librist | envio de vídeo | BSD 2 cláusulas | https://code.videolan.org/rist/librist |
| zlib | compressão | zlib | https://zlib.net |
| Visual C++ Runtime, da Microsoft | base do Windows para o app abrir | redistribuição permitida pela Microsoft | não se aplica |

## O que vai junto no Mac

O `.dmg` leva o motor do OBS Studio e estas bibliotecas, com as outras de que elas dependem. O texto da licença de cada uma vai dentro do app, em `Contents/Resources/licencas/homebrew`.

| Peça | Para quê | Licença | Código-fonte |
|---|---|---|---|
| SDL 3 | janela, teclado e mouse | zlib | https://github.com/libsdl-org/SDL |
| Cairo | desenho da interface | LGPL 2.1 ou MPL 1.1 | https://cairographics.org |
| Fontconfig | achar as letras | tipo MIT | https://www.freedesktop.org/wiki/Software/fontconfig |
| HarfBuzz | montar o texto | tipo MIT | https://github.com/harfbuzz/harfbuzz |
| librsvg | imagens SVG | LGPL 2.1 ou posterior | https://gitlab.gnome.org/GNOME/librsvg |
| libwebp | imagens WebP | BSD 3 cláusulas | https://chromium.googlesource.com/webm/libwebp |

No Linux, essas peças não vão no pacote: o sistema instala as dele.

## Página na internet

- **GSAP 3.15.1 e ScrollTrigger**, da GreenSock/Webflow: animações da página. Licença padrão gratuita da GSAP (https://gsap.com/standard-license), que permite uso comercial em sites. Não entra no app.
- **Simple Icons**: logos das plataformas. CC0 1.0; as marcas são dos donos delas.
- Fotos e vídeos da abertura: criados por computador para este projeto.

As letras Google Sans e Montserrat foram reduzidas aos sinais que o app usa e, dentro dele, têm outro nome ("Fyw GSans" e "Fyw Mont"), como a OFL pede quando o nome original é reservado. Elas não podem ser vendidas sozinhas.

## Peças que já estão no seu PC e não vão junto

- Letras Cascadia Code, Segoe UI, Bahnschrift, Trebuchet MS e Verdana, e os ícones Segoe Fluent Icons: são do Windows. O app só usa as que já estão instaladas.
- Plugins do OBS que você instalou: cada um tem a licença dele.

## Marcas

- Twitch, YouTube, Kick, TikTok, Instagram, Facebook, Kwai, X, LinkedIn, Spotify, Windows, Mac, Linux e OBS são marcas dos donos delas. As logos aparecem só para mostrar para onde a live vai.
- O painel de atalhos se chama **Deck**. "Stream Deck" é marca da Elgato e não é usada no app.

## Vídeo H.264 e HEVC

Os formatos são cobertos por patentes. Usar no seu PC não pede nada de você; distribuir um programa que codifica nesses formatos em grande escala pode pedir licença. O AV1 foi feito para ser livre dessa cobrança.

## O que você coloca na live

Músicas, vídeos, imagens, LUTs e sons do Deck são por sua conta: use só o que você pode usar.

## Serviço usado pelos convidados

- **VDO.Ninja** (https://vdo.ninja): a página é aberta direto do site, que é grátis e não pede conta. Nenhum código dele vai junto com o Belero Stream (o código é AGPL-3.0). Não há parceria nem garantia de que o serviço fique sempre no ar, e quem entra precisa ter 16 anos ou mais. A conexão é direta entre as pessoas, então o endereço de internet (IP) de cada uma fica visível para as outras.
