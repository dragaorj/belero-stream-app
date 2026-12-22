# Pacotes do Belero Stream

| Sistema | Como fazer | Sai | Situação |
|---|---|---|---|
| Windows | `windows/junta.py` e `windows/monta.bat` | instalador .exe com o motor junto | ver a pasta `windows` |
| Linux | `bash pacotes/linux/pacote.sh` | `.deb` | instalado, aberto e removido no Ubuntu 26.04 (WSL, tela virtual) |
| Mac | aba Actions do GitHub, "Mac", "Run workflow" | `.dmg` para Apple Silicon | compila, abre, troca de cena, grava e fecha na máquina do GitHub (Apple Silicon); **falta um Mac de verdade** |

A versão vem de `src/versao.h`. Os ícones em `icones/` são a logo original ("Belero verde bola preta"), só reduzida.

## Linux

- Instalar: `sudo apt install ./belero-stream_0.9.0_amd64.deb`. O apt traz o que faltar. Remover: `sudo apt remove belero-stream`.
- O motor é o OBS do próprio sistema (`obs-studio` 32.1 ou mais novo), que não vai dentro do pacote.
- Serve para o Ubuntu em que foi montado e para os mais novos com as mesmas bibliotecas. Para outra versão, monte nela.
- Antes de publicar, defina o contato do pacote: `MANTENEDOR="Nome <email>"`.
- Falta testar em computador de verdade: placa de vídeo, webcam, microfone, Wayland.

## Mac

- O script baixa o OBS 33.0.3 oficial, confere o hash e leva só as peças usadas. Não usa senha nem chave.
- `python3 pacotes/mac/testa.py` confere a montagem com ferramentas de mentira. Não substitui um Mac.
- O app exige o macOS da máquina que compilou (15) ou mais novo.
- A assinatura é "ad-hoc", sem conta da Apple. Na primeira vez o Mac recusa; a pessoa libera em Ajustes do Sistema, Privacidade e Segurança, "Abrir Mesmo Assim". Sem esse aviso, só com a conta paga de desenvolvedor da Apple.
- As versões das bibliotecas do Homebrew não são fixas; o registro da rodada mostra quais entraram.
- A máquina do GitHub não tem placa de vídeo e entrega a tela em branco no formato do motor. A imagem da tela na gravação só dá para conferir num Mac de verdade.
- Mac com Intel ainda não tem pacote: o Homebrew parou de entregar as bibliotecas prontas para ele.
- O navegador do OBS (páginas, chat na live e convidados) não vai junto.

## Ao distribuir

O motor é GPL: ofereça também o código-fonte da mesma versão, no mesmo lugar do download.
