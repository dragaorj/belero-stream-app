# Belero Stream: tudo de graça

Regra do projeto: o Belero Stream usa só o que é grátis para rodar. O que exige servidor pago fica fora, ou só entra como opção paga mais tarde.

Antes de construir, confira os termos e limites de cada item. Eles mudam com o tempo e não foram verificados aqui.

## O que roda no PC da pessoa (custo zero)

| Recurso | De onde vem |
|---|---|
| Transmitir, gravar, cenas, fontes, mixer | libobs (motor do OBS, GPL) |
| Atraso da live (anti-ghost) | atraso de saída que o próprio libobs já tem |
| Clipes (guardar os últimos minutos) | gravação em memória (replay buffer) do libobs |
| Clipe vertical 9:16 | recorte e montagem no próprio app, com ffmpeg |
| Comando de voz ("clipa isso") | reconhecimento de voz local (whisper.cpp ou Vosk), sem internet |
| Legenda ao vivo | whisper.cpp local (o plugin LocalVocal usa ele) |
| Tirar o fundo da webcam | MediaPipe Selfie Segmentation (licença Apache 2.0) |
| Upscale da webcam | NVIDIA Video Super Resolution (só em placas RTX) ou AMD FSR 1 (código aberto) |
| Clipe automático (momento do jogo) | pico de som do jogo + voz animada, analisados no PC |
| Troca do celular para o PC | o celular para e o PC reconecta com a mesma chave (pausa de alguns segundos) |

## APIs gratuitas

| Para quê | API | Observação |
|---|---|---|
| Capas e nomes dos jogos | Twitch Helix (`/games`, `/search/categories`) | grátis com uma conta de desenvolvedor da Twitch |
| Mais dados de jogos | IGDB (usa a mesma conta da Twitch) | ler os termos para uso comercial |
| Título, categoria e descrição no YouTube | YouTube Data API v3 | cota grátis diária: guardar em cache e evitar chamadas repetidas |
| Título e categoria na Twitch | Twitch Helix (`/channels`) | grátis |
| Kick | API oficial da Kick | confirmar o que ela permite antes de construir |
| TikTok | sem API para isso | a chave é colada à mão; título e categoria ficam no próprio TikTok |
| Login | Google (OAuth) | grátis |

## O que custaria dinheiro (fora por enquanto)

- Versão no navegador transmitindo para as plataformas: precisa de um servidor no meio, e isso gasta banda.
- Troca do celular para o PC sem nenhuma pausa: também precisa desse servidor.
- Guardar clipes na nuvem.

As capas dos jogos pertencem às empresas dos jogos. Use só como a API permite: mostrar a capa ao lado do nome, sem revender.
