# Belero Stream (Windows)

App de live feito em cima do motor do OBS (libobs). Tudo roda no PC, de graça.

## Como abrir

Use o atalho "Belero Stream" da Área de Trabalho ou do menu Iniciar. Se eles sumirem, rode `criar-atalhos.ps1`. O programa fica em `build\Release\BeleroStream.exe`.

Quem usa o instalador não precisa do OBS Studio, porque o motor já vai junto. Quem compila o app precisa dele instalado em `C:\Program Files\obs-studio`.

## Telas

- **Estúdio:** quatro cenas (Tela e webcam, Só webcam, Só tela, Intervalo), o que aparece em cada uma, prévia horizontal, vertical ou as duas, som, título, qualidade, plataformas e chat da Twitch. Clique em Tela ou Webcam para trocar o monitor, a janela ou a câmera.
- **Adicionar:** em "Nesta cena" ou no menu Fontes: página da web (alertas, metas, widgets), imagem ou GIF, vídeo ou música, texto, janela, jogo, outro monitor, outra webcam, apresentação de imagens, cor e som.
- **Na prévia:** arraste qualquer item e puxe um canto para mudar o tamanho. O botão direito abre maior, menor, mover, frente e trás, trancar, mostrar e remover.
- **Encaixe:** arraste uma peça para perto do lado de outra e aparece a sombra de onde ela vai ficar; solte para colar. Se não couber, a vizinha abre espaço (menos se estiver trancada). Segurando Ctrl, move livre.
- **Se o app travar:** ele anota sozinho o horário e o ponto do programa em `travadas.txt`, na pasta de dados (`%APPDATA%\Belero Stream`). Não guarda nada do que aparece na tela.
- **Painéis:** puxe as divisórias para mudar o tamanho. Nenhum painel some: cada um para no menor tamanho em que o texto ainda dá para ler. O botão direito num espaço vazio tem "Painéis coladinhos" e "Todos os painéis no automático".
- **Plataformas:** clique no nome para pôr a chave sem sair da tela. "Pegar minha chave" abre o site e guarda a chave quando você copia. Na Twitch, "Testar sem aparecer" manda a live sem ninguém ver.
- **Entrar com a Twitch:** o botão abre o navegador; confira o código e autorize. O app pega a chave da live e o nome do canal sozinho. O app não vê a sua senha. A autorização fica guardada neste PC, protegida pelo Windows, e é apagada e cancelada em Sair.
- **Música tocando:** em "Adicionar", mostra na live a capa, a música, o cantor, o álbum e o tempo do que toca no Spotify ou no YouTube. Some na pausa. Com o botão direito dá para escolher de onde vem a música e o jeito de mostrar: barra, disco girando, disco com o nome, só a capa, capa com o nome, só o nome ou capa redonda com o tempo.
- **Título e jogo na Twitch:** no painel "Título da live", escreva e aperte Enter (ou o botão do lado). Muda na Twitch na hora, até ao vivo. Na primeira vez, o navegador pede autorização; a autorização fica neste PC, cifrada pelo Windows, e "Sair" cancela.
- **Mouse na live:** com o app escondido da live, a setinha some enquanto você mexe nele.
- **Alinhar:** ao mover ou aumentar uma peça, ela encosta nas bordas, no meio e nas outras peças, com uma linha de guia. Segure Ctrl para mover livre.
- **Cortar:** puxe o meio de um lado da peça, ou segure Alt e puxe qualquer ponto do lado. "Tirar o corte" fica no menu do botão direito.
- **Zoom da prévia:** botões de menos e mais, com a porcentagem no meio. Só muda o que você vê, não a live. A rodinha do mouse aumenta as peças; Ctrl e rodinha dá zoom. No Completo, a versão deitada e a em pé têm cada uma o seu zoom.
- **Ordem e grupos:** em Nesta cena, arraste pelos pontinhos; o que está em cima fica na frente. Em "Agrupar com", as peças passam a andar e mudar de tamanho juntas (a moldura com a webcam, por exemplo).
- **Consumo:** CPU, placa de vídeo, memória e quadros ao lado do Pausar. Clique para escolher o que aparece, ou esconda em Opções, Geral. Some quando a janela é estreita.
- **Modo estúdio:** botão embaixo da prévia. De um lado fica a prévia, do outro o que está na live. O que você mexe só entra na live quando aperta Transição; o botão de baixo escolhe o efeito. A pausa vale na hora. Também dá para pôr no Deck e nos atalhos.
- **Painéis da home:** "+ Painel", no alto, põe qualquer menu do app na home.
- **Tela cheia do app:** F11 ou o botão no alto. F11 ou Esc volta.
- **Atalhos:** a tela com o teclado, embaixo, lista os que já vêm prontos (Ctrl + Shift + F1 a F11, e F9 para clipar). Clique na tecla para trocar.
- **Exportar o estúdio:** "Meus estúdios", "Exportar para um arquivo". Imagens e vídeos não vão dentro do arquivo, só o caminho deles.
- **Transmitir:** Twitch, YouTube, Kick, TikTok, Instagram, Facebook, Kwai, X, LinkedIn e outra ao mesmo tempo. "Avançado", na lista das Opções, tem resolução, quadros, bitrate, codificador, controle da taxa, quadro-chave, predefinição, perfil, quadros B, filtro de escala e reconexão. "Gravação" tem qualidade, bitrate, H.264, HEVC ou AV1, MP4 ou MKV e a pasta.
- **Tela e Webcam:** em "Nesta cena", clique no nome e as opções abrem para baixo: monitor, janela, câmera, enquadrar, preencher, lugar da câmera e "Adicionar outra".
- **Enquadrar a tela:** arraste na prévia e use a roda do mouse para aproximar ou afastar. Esc ou "Pronto" termina.
- **Menus (bolinhas embaixo, sempre à vista):** Estúdio, Painel da live, Transmitir, Webcam, Som, Pausa, Clipes, Deck, Temas, Opções e Um monitor. O nome aparece ao passar o mouse. Em Opções ficam Gravação, Edição, Tela, Transições, Painéis, Geral, Meus estúdios, Atalhos, Idioma, Plugins e Avançado.
- **Centro da versão vertical:** arraste a imagem na prévia vertical para escolher o que fica no centro. Em Enquadrar dá para aproximar e afastar; no Completo, escolha Horizontal ou Vertical.
- **Experimentar filtros:** no botão direito da webcam, as listas de filtros, formato, fundo e efeitos de voz ficam abertas; clique em um atrás do outro e feche clicando fora.
- **Webcam melhorada:** "Melhorar para 4K" já vem ligado. Abre a câmera no maior tamanho dela, tira o chuvisco, recupera detalhe e amplia. Fica em Webcam > Filtros > Ajustar e no botão direito da webcam, em Filtros.
- **Sons escondidos:** o olhinho tira o som só do painel. Para voltar, clique no olho riscado no alto do Som.
- **Consumo na barrinha:** no modo um monitor, o botão de consumo mostra CPU, placa de vídeo, memória, quadros e internet embaixo dos botões. Clique nos números para escolher.
- **Botão direito:** cada bolinha, botão e página abre as opções daquele lugar.
- **Meus estúdios (em cima, à esquerda):** guarda painéis, cenas, tema, letra, Deck e ajustes com um nome. O aberto se guarda sozinho. Dá para trocar, renomear, apagar, salvar num arquivo e trazer de um arquivo. Fica em `%APPDATA%\Belero Stream\estudios`, sem as chaves das lives.
- **Deck:** botões de atalho numa janelinha flutuante com o tema do app: cenas, live, gravação, pausa, clipe, sons, webcam, itens, vídeo de intro, abrir e fechar programas, sites e teclas. Cada botão pode ter um atalho no teclado. Para adicionar, clique no "+" (na página ou no Deck flutuante). Botão direito num botão remove, troca o que ele faz ou muda de lugar.
- **Transições:** 16 efeitos para a troca de cena, de 0,1 a 2 segundos.
- **Versão vertical:** webcam solta, em cima ou embaixo. Arraste a linha do meio para dividir do seu jeito.
- **Mudar um texto:** clique nele na prévia, escreva e aperte Enter. Esc volta como estava.
- **Tamanho da saída:** em Transmitir, cada plataforma recebe a versão horizontal ou vertical.
- **Gravação em 4K:** em Opções > Gravação, escolha 1080p, 1440p ou 4K. A live continua no tamanho dela. Quando a gravação termina, a pasta abre com o vídeo selecionado (dá para desligar em "Ao terminar").
- **Cortar silêncios:** em Opções > Edição, ligue "Cortar os silêncios sozinho". Quando a gravação termina, sai também um vídeo sem as partes em silêncio, com "editado" no nome; o original fica guardado. "Escolher um vídeo para cortar" serve para vídeos antigos. "Gravar toda live" grava junto com a live. Vem desligado.
- **Idioma:** em Opções > Idioma, 25 idiomas. A troca é na hora. Os comandos de voz continuam só em português.
- **Nova cena:** guarda o que está na tela com um nome. Até seis.
- **Organizar:** arraste os pontinhos do título de um painel para trocar de lugar. A setinha recolhe.
- **Filtros:** 12 prontos, os seus (salvar com nome), LUT e os filtros do OBS na webcam, na tela e nos sons.
- **Som:** cada programa que toca som aparece sozinho, com volume e mudo próprios; mudo ali não sai na live. Os sons do Windows só entram quando nenhum programa está tocando. Botão + para música, som de um app, outro microfone ou outra saída, com medidor em dB.
- **Webcam na versão vertical:** clique na webcam da prévia vertical (ou no botão do celular, em "Completo") e escolha solta, em cima ou embaixo.
- **Menus separados por versão:** o botão direito e a página Webcam têm os grupos "Versão horizontal" e "Versão vertical". O que você muda num grupo não mexe no outro. "Nas duas versões" vale para as duas.
- **Formatos da webcam:** redonda, arredondada, quadrada, retangular (cantos retos), play, TV e hexágono.
- **Trancar no lugar:** a tela, a webcam e cada item têm um cadeado na lista "Nesta cena" (e no botão direito). Ele vale só para a versão que você está vendo; no Completo, ele pergunta se é na deitada, na em pé ou nas duas.
- **Mudar painéis de lugar:** segure os pontinhos ao lado do nome do painel e solte em cima de outro. No meio, os dois trocam. Na beirada, dividem o espaço.
- **Modo um monitor:** clique na última bolinha de baixo, "Um monitor". Ao minimizar, ficam na tela a webcam (só no formato dela, sem moldura), uma miniatura da live e uma barrinha com os controles. Dá para arrastar e esconder. O microfone e o som do PC têm um anel que enche com o volume: clique para deixar mudo (fica vermelho e riscado), role a rodinha para o volume e use o botão direito para trocar o microfone ou escolher de onde vem o som do PC. Nada disso aparece na live.
- **Webcam:** câmera, nove formatos, tamanho, lugar e filtros (luz, contraste, cor, frio ou quente, nitidez, espelhar e tirar fundo verde). Com "Webcam sempre pronta" (Webcam > Câmera), ela abre junto com o app e aparece na hora; a luz da câmera fica acesa, mas a imagem só entra na live se você mostrar.
- **Pausa:** a sua frase com a tela rolando atrás ou com fundo liso. Liga pelo botão, por F8 (se você ativar) ou por voz: "modo pausa", "voltei pra live".
- **Clipes:** guarda os últimos 15, 30 ou 60 s na memória e salva com F9, Ctrl + Shift + C, pelo botão ou por voz: "clipa isso".
- **Simone, assistente de voz:** em Opções > Comando de voz. Diga o nome e o pedido: "Simone, clipa isso", "Simone, próxima música", "Simone, que horas são", "Simone, abaixa o som do PC", "Simone, tela cheia", "Simone, muda para" e o nome de uma cena sua. Dizendo só "Simone", ela espera o pedido por 8 segundos. Na mesma tela dá para mudar o nome (de 3 a 20 letras) e escolher voz de mulher ou de homem; com a IA ligada são três vozes de cada. Responde falando com a voz do Windows; ao vivo ou gravando, só na tela. Escuta o microfone padrão do Windows, entende só português e só as frases da lista, e nada sai do computador. Ela não entra ao vivo por voz.
- **Temas:** 60 temas (18 de uma cor ou de vidro, 38 mesclados e o par claro e escuro de Ladrão de Carro e Exílio), oito letras e a cor de destaque, com a opção "Sua cor" para escolher qualquer uma. Os de vidro mostram, embaçadas, as janelas que estão atrás.

- **Bandeja:** fechar no X fecha o app de vez (ao vivo ou gravando, ele pergunta antes). Em Opções > Geral dá para trocar: "Ao fechar, deixar na bandeja" mantém o app nos ícones do lado do relógio, e a live ou a gravação continua. Clique no ícone para abrir. Para sair, botão direito no ícone e "Sair do Belero Stream". Guardado sem live nem gravação, o app solta a câmera em 2 minutos.

Em monitor em pé, tudo se arruma de cima para baixo sozinho.

As letras Inter, Google Sans e Montserrat vão dentro do programa (licença livre SIL OFL). As outras já vêm no Windows. A lista completa está em `LICENCAS.md`.

## Novidades de 21/12/2026

- **Bot do chat:** em Opções, "Bot do chat". Responde comandos (!discord, !pix, !jogo e os seus), põe avisos de tempo em tempo, dá boas-vindas e apaga palavrão, link e repetição no chat da Twitch. Fala com a sua conta e só funciona com o app aberto. Na primeira vez, autorize na Twitch.
- **Pastas na cena:** em Adicionar, "Pasta". Arraste a webcam, o título e o resto para dentro: tudo anda, aparece e some junto. Cada cena tem as suas pastas. Nas cenas que você criou, "Remover da cena" tira até a webcam e a tela. As cenas prontas podem ser ocultadas com o botão direito.
- **Convidados:** chame pessoas para a live. Crie um link para cada uma; ela entra pelo navegador, com câmera e voz. Em "Lugar na live" escolha Livre, Grade, Destaque, Do lado ou Duo (metade da tela para cada um), e em cada pessoa mude o volume, tire o som, esconda ou remova. Para os convidados ouvirem você, use "Falar com os convidados" (abre uma aba do seu navegador, só com o microfone). O botão de balão guarda o nome da pessoa no chat da Twitch: o que ela escrever aparece em destaque, no app e no chat da live. Usa o serviço grátis VDO.Ninja. Funciona bem até umas 10 pessoas; cada pessoa a mais pesa na internet de todo mundo.
- **Barrinha no modo dock:** clique com o botão direito na barrinha, ou no botão de quadradinhos dela, e escolha "Lugar da barrinha": na lateral, no topo, embaixo ou ao lado do Iniciar, dentro da barra do Windows. Dá para arrastar para os lados. No topo e embaixo, "Reservar o espaço dela" faz as outras janelas pararem antes da barrinha. Também fica em Configurações, Geral.
- **Tamanho dos blocos:** botão direito num bloco, "Tamanho do bloco", ou segure Ctrl e gire a rodinha em cima dele. Assim cabem mais blocos na tela.
- **Tamanho da interface:** Ctrl + e Ctrl − mudam o app inteiro; Ctrl 0 volta ao normal. Também em Configurações, Painéis.
- **Bloco flutuante:** outro formato do modo um monitor, além da barrinha. Arraste para qualquer lugar e qualquer monitor, puxe os cantos para mudar o tamanho e recolha numa bolinha. Troque pelo botão na barrinha, pelo botão direito ("Lugar da barrinha") ou em Configurações, Geral.
- **Deck onde você quiser:** o Deck flutuante muda de tamanho puxando as beiradas e os cantos, e os botões se ajeitam. Arraste ele até a barra principal para grudar ali; puxe pelos pontinhos para soltar. Em "Lugar do Deck" (engrenagem ou botão direito) dá para ligar flutuante, barra e home, juntos ou não.
- **Título e jogo por plataforma:** no painel "Título da live", o globo vale para todas e cada logo abre o título e o jogo só dela (bolinha = tem o seu próprio; vazio = usa o geral). Na Twitch a troca é na hora, até ao vivo. YouTube, Kick e TikTok: o botão copia o texto e abre o site da plataforma para colar.
- **Modo livre (botão no topo da home):** arraste qualquer bloco, inclusive a prévia, para onde quiser e puxe as beiradas para mudar o tamanho. Pode ficar um por cima do outro. Perto de outro bloco ele encaixa sozinho; com Ctrl, anda solto. O cadeado tranca tudo, e desligar o modo volta ao jeito normal sem perder o seu desenho. Deitado e em pé guardam desenhos separados.
- **Botões da barra:** arraste para mudar a ordem; botão direito tira ou devolve cada um. Início e Opções sempre ficam.
- **Barra principal em qualquer lugar**: arraste pelos seis pontinhos para baixo, para cima, para o meio ou para os lados. A beirada muda o tamanho; larga na lateral, ela mostra os nomes. A janela deitada e a janela em pé guardam cada uma o seu lugar.
- **Painéis no monitor em pé**: prévia, chat, som, cenas e os outros também saem do lugar pelos pontinhos e mudam de altura pela divisa.
- **Painel da live (segunda bolinha embaixo):** pessoas agora, pico, mensagens e seguidores em números grandes; gráfico de pessoas ou de mensagens (live toda, 1 h ou 15 min; arraste para ver a média, o pico e o mínimo só daquele período); subs, subs de presente, bits, raids, LivePix, Super Chat, pessoas e mods no chat; o que está acontecendo agora; saúde da live; sons; chat e câmera. Clique na câmera para abrir na janela inteira, com fundo, luz, contraste e cor. O botão "Agora" abre as lives passadas (as últimas 60, guardadas em `lives` na pasta de dados do app). Também dá para pôr o painel na tela inicial.
- **Conectar contas (ícone de corrente no painel):** Twitch pelo login de sempre; LivePix com o ID e o segredo de um aplicativo criado na conta da própria pessoa; YouTube com o @canal e uma chave gratuita do Google. As chaves ficam cifradas neste PC. A Twitch demora alguns minutos para contar quem está vendo. Kick e TikTok ainda não mandam números.
- **Botão direito por versão:** no Horizontal só aparecem as opções da versão horizontal, no Vertical só as da vertical e no Completo as duas.
- **Tela na versão vertical:** puxe os cantos para mudar o tamanho, arraste para enquadrar e use a rodinha para aproximar.
- **Temas mesclados e em degradê:** abas novas em Temas. Em "Blocos" (ou no botão direito, "Cor do bloco") cada bloco pode ter a sua cor; a letra se ajusta para continuar legível.
- **Tema claro e escuro em par:** todo tema mesclado ou em degradê tem as duas versões. O botão de sol e lua troca uma pela outra.
- **Acessibilidade (em Opções):** cores para daltonismo (protanopia, deuteranopia, tritanopia e cinza), tamanho do texto, cursor maior, alto contraste, letra mais grossa, sem transparência, menos animação, contorno mais forte, ler em voz alta (voz do Windows), teclado virtual e a Lupa do Windows.
- **Teclado virtual:** abre quando você clica para escrever, digita em qualquer programa, usa as letras do seu teclado do Windows e nunca aparece na live. Nada do que é digitado fica guardado.
- **Cursor:** é o do Windows. Só quem escolhe Grande ou Enorme em Acessibilidade vê o cursor desenhado pelo app.
- **Modo livre:** os painéis param de diminuir quando a letra ainda está boa de ler.
- **Perfil (bolinha no alto, à direita):** sua foto e seu nome, guardados só neste PC, e a escolha da interface: Original (o tema que você já usava), Névoa (degradê, clara ou escura) e Simples (lisa, clara ou escura). "Saudação na home" vem desligada; os números das lives ficam no Painel da live.
- **Tela em pé:** CPU, GPU, memória, quadros e internet têm uma linha própria embaixo. As cenas ficam juntas com o que tem nelas.
- **Cena Intervalo:** agora é uma cena completa. Em "Nesta cena" dá para mostrar webcam, chat, título, contador e o que você adicionar, com lugar e tamanho só dela, além da frase, do fundo e do microfone.

- **Cenas independentes:** o que você esconde, adiciona, move ou remove numa cena não mexe nas outras. "Só webcam" já vem limpa. Botão direito na cena: Esconder tudo, Trazer de outra cena, Mudar o nome, Voltar ao padrão.
- **Pausa:** clique no meio da prévia para mudar a frase; um aviso só para você mostra onde.
- **Internet:** a barra mostra quanto o PC está usando. Clique nela para ver o que baixa, o que envia e a qualidade.
- **Qualquer tela:** o app encolhe junto com a janela, sem cortar nada.
- **Saídas:** em Ajustes, Gravação (1080p a 4K, 30 ou 60 quadros, MP4, MKV ou MOV, dividir o arquivo) e Avançado (live de 480p a 4K). O arquivo não é dividido quando a edição automática está ligada.
- **Som:** clique no nome de um som para filtros, efeitos de voz e "Ouvir minha voz" (use fone). Dá para adicionar guitarra, violão, teclado e outros pela interface de áudio.
- **Formatos de imagem:** PNG, JPEG, GIF, WebP, SVG, TIFF, AVIF e outros. Peças podem ser agrupadas em pastinhas.

## Onde ficam as coisas

- Gravações: pasta Vídeos, em `Belero Stream`. Clipes: em `Belero Stream\Clipes`.
- Configuração: `%APPDATA%\Belero Stream\config.ini`. As chaves ficam protegidas pelo Windows e só abrem neste usuário e neste PC.
- Registro: `%APPDATA%\Belero Stream\log.txt`. Se algo der errado, é o primeiro lugar para olhar.

## Como compilar de novo

Com o Visual Studio Build Tools 2022 instalado:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Estas peças são de outros projetos e ficam fora do repositório. Sem elas, não compila:

| Onde fica | O que é | De onde vem |
|---|---|---|
| `deps\obs-studio\libobs` | cabeçalhos do OBS | código do [OBS Studio](https://github.com/obsproject/obs-studio), da mesma versão instalada no PC |
| `deps\lib\obs.lib` | ligação com o motor | gerado a partir do `obs.dll` instalado: `dumpbin /exports obs.dll`, os nomes num `obs.def` e `lib /def:obs.def /machine:x64 /out:obs.lib` |
| `deps\simone` | bibliotecas e cabeçalhos da Simone | [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) v1.13.8 e [llama.cpp](https://github.com/ggml-org/llama.cpp) b13595. O `sherpa.h` é o `c-api.h` do sherpa-onnx, com outro nome |
| `src\pessoa_video.onnx` | recorte da webcam, modelo de vídeo | `rvm_mobilenetv3_fp32.onnx`, do [Robust Video Matting](https://github.com/PeterL1n/RobustVideoMatting) v1.0.0 |
| `src\pessoa.onnx` | recorte da webcam, modelo leve | já vem no repositório. MediaPipe Selfie Segmentation, do Google (Apache 2.0), convertido para ONNX com o tf2onnx 1.7.2 |

Para testar sem mexer na sua configuração, abra o app com a variável `FYW_DADOS` apontando para outra pasta.

## Tela leve, boas-vindas e seguidores

- **Menos botões na tela**: a barra fica com Home, Painel, Webcam, Som, Temas e Opções. O resto mora em **Mais** (os três pontinhos). Em cima, **Organizar** guarda painéis, modo livre, tela cheia e esconder da live. Para ter tudo de volta, desligue "Menos botões na tela" dentro de Organizar.
- **Boas-vindas**: aparece na primeira vez que o app abre. Para ver de novo: Mais > Ver as boas-vindas.
- **Ordem das cenas**: arraste pelos pontinhos da cena, ou botão direito > Mover para cima / Mover para baixo.
- **Seguidores na live**: em "Nesta cena", clique em Seguidores (precisa estar com a Twitch conectada). Nasce em cima da webcam e dá para arrastar.
- **Microfone nítido**: Webcam > Fundo > Manter o microfone nítido. Tudo dentro do quadro fica sem desfoque, inclusive o fundo dali.
- **Tirar uma plataforma**: abra a plataforma e clique em Tirar da lista. Para voltar: Adicionar plataforma.
- **Assistente de voz**: Opções > Comando de voz mostra se ela está ouvindo e se entendeu. O registro guarda só o comando e a certeza, nunca o que foi dito.

## Tamanho dos blocos do Painel da live

- Puxe os tracinhos entre os blocos do Painel da live para mudar o tamanho de cada um. Os vizinhos se ajustam, e nenhum fica pequeno demais para ler.
- Botão direito num tracinho > Voltar ao padrão desfaz todos os tamanhos. O botão Desfazer também funciona.
- A barra da prévia virou uma só: Horizontal, Vertical, Completo, o zoom (clique na porcentagem) e os três pontinhos.

## Live no Instagram

- Em "Para onde vai", abra o Instagram e clique em Pegar minha chave. No site, vá em Criar > Vídeo ao vivo e copie o servidor e a chave: eles entram no app sozinhos.
- Clique em Entrar ao vivo no Belero Stream e depois em Transmitir ao vivo no site do Instagram. Sem esse segundo clique, o público não vê.
- Segundo a ajuda do Restream, a conta precisa ser profissional, pública e ter 1.000 seguidores ou mais, e a live dura até 1 hora.
- A live sai em pé. O chat do Instagram não aparece no app.

## Mais plataformas

- Facebook e Kwai já aparecem na lista. X, LinkedIn e Outra ficam em Adicionar plataforma. Quem não usa uma plataforma abre ela e clica em Tirar da lista.
- "Outra" serve para qualquer site que dê um servidor e uma chave de transmissão.
- No Facebook, no Instagram, no X e no LinkedIn, depois de Entrar ao vivo no app ainda é preciso começar a live no site.

## Tema Laranja e os pontinhos do painel

- O tema Laranja + Cinza fica em Temas, na aba Degradê, em versão clara e escura.
- No Painel da live, os pontinhos ao lado dos números mostram em que parte da live aconteceram os subs, bits, raids, LivePix e Super Chats: da esquerda (começo) para a direita (agora).

## Visual mais limpo

- Com "Menos botões na tela" ligado, as alças, os "?" e as divisórias só aparecem no painel em que o mouse está. As listas ficam sem caixa em volta de cada linha.
- Temas: no alto, Claro, Escuro e Automático (acompanha o Windows, conferido a cada 2 segundos). Usar o sol/lua ou escolher um tema desliga o automático. No arquivo de configuração é `tema_windows`.
- Boas-vindas: cartão com bico apontando para a peça, passo 1/6 e botões em texto.
- Painel da live: os números andam até o valor novo, o gráfico tem a média tracejada, e quando uma live de mais de 1 minuto acaba sobe um resumo (não aparece em teste da Twitch).
- Plataformas: enquanto a chave não foi colada, o app diz o que cada uma pede para fazer live (`PlatNeed` em `main.cpp`). As regras foram pesquisadas em dezembro de 2026 e podem mudar. Do Kick não achamos regra.
- Home (arrumação 3): embaixo da prévia ficam o som, com a largura natural dele (`SndNat`), e as plataformas; à direita, só o título com o jogo e o chat. Quem usava a arrumação antiga é mudado uma vez. Os ajustes de uma plataforma abrem na coluna da direita (`PlatSide`), para a prévia não encolher.
- Rolagem: toda lista usa `Roll`, que engrossa com o mouse em cima e dá para puxar.
- Destaque do mouse: `Hover` pinta a linha; `Ring` dá pelo menos o contorno a tudo o que se clica.
- Cor forte: na interface leve, só Entrar ao vivo e as chaves ligadas usam a cor de destaque cheia. Escolhas marcadas e botões principais usam `SelBg`/`SelFg`.
- Títulos: 20 nos painéis da home, 22 nas páginas, 18 no painel da live.
- Interface leve: a cena, as plataformas e o título mostram só o que está em uso (`ElList`, `PlatSee`); o resto entra pelo Adicionar. Nas Opções, as páginas menos usadas ficam atrás do Mais (`SecRare`), e os Temas saíram da barra.
- Boas-vindas (`TourDraw`): um balão por passo, "1/6" com pontinhos, Próximo à direita, setinha para voltar e X para pular; as setas do teclado também andam. Janela com 1400 ou mais de largura usa 16 de espaço entre os painéis (`Gap`).
- Microanimações: `Bloom` (o cartão escolhido se enche de cor a partir do clique), `Glow` (o que foi ligado brilha uma vez) e o certinho que salta. Com as animações desligadas, tudo troca na hora.
- **Páginas de dentro:** `Group` junta as opções num cartão só (`Sw` liga e desliga, `Pick` escolhe, `To` abre outra coisa). Nelas a escolha é neutra; a cor do tema fica para o que está ligado e para Entrar ao vivo. As páginas de Opções rolam quando não cabem.
