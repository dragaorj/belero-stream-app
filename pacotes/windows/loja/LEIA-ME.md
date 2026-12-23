# Belero Stream na Microsoft Store

A loja recebe um pacote `.msix`. Quem assina é a Microsoft, sem custo, e quem instala pela loja não vê o aviso de app desconhecido.
Nada daqui publica nada: o envio é feito à mão, no Partner Center.

## O que só o dono da empresa faz

1. Ter um e-mail no domínio da empresa. A Microsoft não aceita Gmail no cadastro de empresa.
2. Separar o cartão CNPJ e o contrato social, com nome e endereço iguais aos do cadastro.
3. Entrar em https://storedeveloper.microsoft.com, escolher **Empresa** e fazer o cadastro. Por esse endereço é grátis. A conta individual não serve e não vira empresa depois.
4. Reservar o nome “Belero Stream”. A reserva vale 3 meses sem publicar.
5. Copiar os três dados de **Identidade do produto**: Name, Publisher e PublisherDisplayName.

## Montar o pacote

A loja não aceita versão que começa com 0. A 1.0.0 já está em `src/versao.h`. Compile do zero antes do envio (`cmake --build build --config Release --clean-first`).

```
python pacotes/windows/junta.py <pasta Release> <pasta do OBS> <pasta do Visual C++> <pasta junta, nova>
python pacotes/windows/loja.py <pasta junta> <saída, nova> --nome "<Name>" --editor "<Publisher>" --mostra "<PublisherDisplayName>"
python pacotes/windows/loja/imagens.py <pasta das capturas>
python pacotes/windows/loja/confere.py
```

Sem `--nome` e `--editor` sai um pacote de teste. Com `--so-pasta` ele não comprime, e dá para registrar neste PC com `Add-AppxPackage -Register <saída>\pacote\AppxManifest.xml` (Modo de Desenvolvedor ligado).

## Preencher no Partner Center

- **Categoria:** Foto e vídeo. **Preço:** grátis.
- **Política de privacidade:** o endereço público da página de privacidade do site.
- **Dados pessoais:** Sim.
- **Classificação indicativa:** aplicativo, não jogo. Tem chat, vídeo ao vivo e acesso à internet.
- **IA:** marcar que o app gera conteúdo com IA. A denúncia fica em Configurações, Comando de voz, “Denunciar uma resposta da IA”.
- **Licença adicional:** o endereço da GPL 3 e o do código-fonte da mesma versão. Sem isso valem os termos padrão da loja, que contrariam a GPL.
- **Textos e imagens:** `textos.md` e a pasta feita pelo `imagens.py`.

### Motivo do runFullTrust

> Belero Stream is a classic Win32 C++ desktop app (medium IL) packaged as MSIX. It uses the OBS Studio engine (libobs, Direct3D 11, FFmpeg, DirectShow, WASAPI) to compose, encode, record and stream video, and starts its own helper processes. It never requests elevation and installs no driver or service.

### Notas para quem vai revisar

> No account is needed to test the main features: open the app, pick a scene, and use “Gravar” to record to the Videos folder. Going live requires the user's own account and stream key on a third-party platform.
> The camera and microphone open with the app to show the preview. Video and audio leave the PC only when the user goes live, runs a stream test or talks to guests.
> The “Game” source uses the OBS Studio game capture (open source, GPL, signed by OBS Project). It is loaded into a game only when the user adds that source.
> The optional AI assistant runs on the device. The 3.6 GB download is model weights only, verified by SHA-256, with no executable code.
> OBS plugins installed on the PC are not loaded in this version.

## O que muda na versão da loja

- Os ajustes ficam na pasta do pacote. Na primeira vez, o app copia os da versão do instalador, sem apagar os antigos. Desinstalar apaga os da loja.
- Os plugins do OBS instalados no PC não são carregados.
- Jogos em Vulkan podem não aparecer na captura de jogo em PC sem o OBS. Tela e janela funcionam.

## Conferido em 22/12/2026, com pacote de teste neste PC

Abrir e fechar, codificar pela placa de vídeo, gravar em MKV e salvar clipe (horizontal e vertical), e copiar os ajustes da versão do instalador.

O teste `prova-loja.ps1` roda no GitHub, num Windows sem OBS: instala o pacote, abre com os ajustes da versão do instalador, grava, remove e passa o conferidor da Microsoft. Para usar, ponha o pacote no ramo `pacotes-prontos` como `Loja.msix`, em pedaços de menos de 100 MB, com o `SOMAS.txt`, e rode o fluxo Windows.

Em 23/12/2026 a 1.0.0 passou nesse teste, com resultado geral PASS no conferidor. O único aviso é opcional (“Blocked executables”): o app abre os próprios programas auxiliares, e isso só importa para o Windows no modo S.

No mesmo dia, com o pacote registrado num PC de verdade, gravaram certo: a webcam (30 quadros por segundo, sem pular depois dos 3 primeiros segundos), o som do PC, a música do app, a plaquinha de música tocando, a captura de janela e a captura de jogo (um programa de teste em Direct3D 11, em tela cheia).

Falta testar: um jogo de verdade, o microfone e baixar a IA pela versão da loja.
