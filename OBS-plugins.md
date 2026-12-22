# Plugins para o nosso OBS (pesquisa de 20/12/2026)

O OBS é GPL-2.0 ou posterior. Plugins GPL-2.0 podem ir de fábrica. Se entrar um GPL-3.0 (Background Removal), o app inteiro passa a ser GPL-3.0. Plugin proprietário não pode ser embutido.

| Recurso | Plugin | Licença | Win / Mac | Observação |
|---|---|---|---|---|
| Legenda ao vivo | LocalVocal — github.com/locaal-ai/obs-localvocal | GPL-2.0 | sim / sim | Whisper no próprio PC, 100 idiomas, traduz, gera .srt. Modelos grandes pesam. |
| Abaixar música quando fala | Compressor nativo do OBS com sidechain | GPL (nativo) | sim / sim | Vem com preset pronto: mic como sidechain, ~10:1, ~−30 dB, liberação 300–600 ms. |
| Tela vertical (TikTok) | Aitum Vertical — github.com/Aitum/obs-vertical-canvas | GPL-2.0 | sim / sim | Muito ativo. Não converte sozinho: o app traz um modelo de cena vertical pronto. |
| Multistream | Aitum Multistream — github.com/Aitum/obs-aitum-multistream | GPL-2.0 | sim / sim | Junta horizontal e vertical. Alternativa: obs-multi-rtmp. |
| Webcam arredondada | Advanced Masks — github.com/FiniteSingularity/obs-advanced-masks | GPL-2.0 | sim / sim | Retângulo com cantos arredondados, círculo etc. |
| Tirar fundo / pouca luz | Background Removal — github.com/royshil/obs-backgroundremoval | GPL-3.0 | sim / sim | Exige GPL-3.0 no app. |
| Ruído do mic | RNNoise + gate + compressor + limitador (nativos) | GPL | sim / sim | NVIDIA só no Windows com placa compatível. |
| Backup / perfis | StreamUP, Scene Collection Manager, Source Clone | GPL-2.0 | variam | Servem de base; "entrar e tudo volta" tem que ser feito no app. |
| Transições, gravar fonte, automação | Move Transition, Source Record, Advanced Scene Switcher | GPL-2.0 | sim / sim (Source Record: Win e Mac) | |
| Chat unificado | Social Stream Ninja — github.com/steveseguin/social_stream | GPL-3.0 | app separado | Junta YouTube, Twitch, Kick, TikTok. |

## O que não existe pronto e precisa ser feito no app

- **Título em todas as plataformas:** usar as APIs do YouTube (Data API) e da Twitch (Helix). A da Kick (`stream_title`) só foi confirmada por fontes de terceiros. O TikTok não tem API para isso.
- **Login com tudo salvo na nuvem:** enviar perfis, cenas e configurações dos plugins para a conta.
- **Vertical automático:** modelo pronto com o jogo cortado no centro e a webcam em cima.
- **Clipes automáticos:** replay buffer (nativo) mais detecção de "chat explodiu" e "comemorou alto".
- **Bitrate automático:** o OBS já tem bitrate dinâmico nativo; é só ligar no preset.

## Limite importante: TikTok

O TikTok não tem API pública. Só transmite quem tem acesso liberado à chave de transmissão (livecenter.tiktok.com/producer). Guias de terceiros falam em 18 anos ou mais e cerca de 1.000 seguidores, mas isso não foi confirmado no site oficial. Sem essa chave, nenhum programa consegue transmitir para o TikTok.
