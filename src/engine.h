// Motor do Fyw Studio: tudo que fala com o OBS (libobs) fica aqui.
#pragma once
#include <memory>
#include "versao.h"
#include <winsock2.h>
#include <windows.h>
#include <atomic>
#include <map>
#include <string>
#include <vector>
namespace Gdiplus { class GraphicsPath; class RectF; }

enum { WM_ENGINE = WM_APP + 1, WM_CHAT = WM_APP + 2, WM_VOICE = WM_APP + 3, WM_TRAY = WM_APP + 4, WM_BALL = WM_APP + 5, WM_TWITCH = WM_APP + 14, WM_GUEST = WM_APP + 15, WM_SIMONE = WM_APP + 16, WM_ARTE = WM_APP + 17 };
enum { P_TWITCH, P_YOUTUBE, P_KICK, P_TIKTOK, P_INSTA, P_FACE, P_KWAI, P_X, P_LINKED, P_OTHER, P_COUNT, O_REC = P_COUNT, O_CLIP, O_RECV, O_CLIPV, O_MARK, O_MARKV, O_COUNT }; // V: a mesma coisa, em pé
enum { EV_START = 1, EV_STOP, EV_RECONNECT, EV_BACK, EV_SAVED };
enum { ST_OFF, ST_CONNECTING, ST_ON, ST_RECONNECTING };
enum { SHAPE_ROUND, SHAPE_SOFT, SHAPE_SQUARE, SHAPE_PLAY, SHAPE_TV, SHAPE_HEX, SHAPE_RECT, SHAPE_TALL, SHAPE_CUTS, SHAPE_COUNT }; // TALL: em pé; CUTS: retangular. Nas duas, cada canto tem o seu corte
#include "frases.h"

// O que a pessoa adiciona na cena, além das peças prontas.
enum { IT_WEB, IT_IMAGE, IT_VIDEO, IT_TEXT, IT_WIN, IT_MON, IT_CAM, IT_GAME, IT_SLIDES, IT_COLOR, IT_VIS, IT_MUSIC = IT_VIS, IT_MICX, IT_APPSND, IT_OUT, IT_PLUG, IT_NOW, IT_FOLLOW, IT_ART, IT_COUNT };
inline bool SndOnly(int type) { return type >= IT_MUSIC && type < IT_PLUG; } // só som, sem imagem
// Ajustes de uma entrada de som. ch: 0 as duas, 1 só a entrada 1, 2 só a 2, 3 tudo junto em mono.
struct SndOpt { int ch = 0, late = 0, pan = 50, amp = 0, kind = 0, voz = 0; bool hear = false; }; // late em ms; amp e voz: efeito; kind: 1 instrumento
enum { VOZ_COUNT = 9 };
struct Item {
	int id = 0, type = 0;
	std::wstring name, data; // data: endereço, arquivo, texto ou aparelho
	int lock = 0; // 1 na versão deitada, 2 na em pé, 3 nas duas
	bool on = true, hide = false; // hide: fora do painel Som
	bool voice = true; // convidado: o som dele vai para a live
	std::wstring chat; // convidado: o nome dele no chat da Twitch
	bool out = false; // não faz parte da cena aberta: foi posta em outra
	float vol = 1;
	int mus = -1; // é música? -1: vale o tipo dela
	SndOpt so;
	float x[2] = {.3f, .1f}, y[2] = {.3f, .3f}, s[2] = {.4f, .25f}; // canto de cima e altura, de 0 a 1
	float cut[2][4] = {}; // quanto foi cortado de cada lado: esquerda, cima, direita, baixo
};
struct AppSnd { std::wstring exe, name; bool on = true, hide = false; float vol = 1; int mus = -1; }; // mus: é música? -1 deixa o app reconhecer // o som de um programa
enum { F_LIGHT, F_CONTRAST, F_COLOR, F_WARM, F_SHARP, F_COUNT };
// Botões do Deck: o que faz, em quê, com que nome e qual atalho.
enum { DK_SCENE, DK_LIVE, DK_REC, DK_PAUSE, DK_CLIP, DK_MIC, DK_DESK, DK_CAM, DK_BACK, DK_ITEM, DK_VIDEO, DK_SOUND, DK_OPEN, DK_CLOSE, DK_SITE, DK_KEYS, DK_TAKE, DK_TWO, DK_COUNT };
enum { KEY_MAX = 24, DECK_MAX = 24, DECK_AUTO = -100000 };
struct DeckKey { int act = 0; std::wstring arg, name; int vk = 0, mod = 0; };
// Cena criada pela pessoa: guarda o que aparece e onde.
struct MyScene { std::wstring name, mon, win, look, gone, lay; }; // gone: o que o botão de esconder tudo escondeu
// Um tema que a pessoa criou, com o lado claro (0) e o escuro (1). O que ela não escolheu num lado acompanha o outro sozinho.
enum { MY_B = 100, MY_MAX = 12, MY_HOLD = 18, MY_HAND = 0x1000000, MY_TWO = 0x1000000, MY_BG = 1, MY_BLOCK = 2, MY_ACC = 4, MY_LIGHT = 8 }; // em cfg.blend: MY_B + 2 x id, mais 1 no lado escuro
struct MySide { unsigned bg = 0, block = 0, acc = 0, g[3] = {}, own = 0; std::map<std::wstring, unsigned> dye, fx; }; // fx: o efeito de um bloco, com a transparência (0 a 100) em cima, MY_TWO se tem segunda cor, e a segunda cor; own: o que foi escolhido à mão neste lado; dye: os blocos de cor própria, com MY_HAND quando à mão
struct MyLook { int id = 0; bool grad = false; std::wstring name; MySide s[2]; };
struct Cfg {
	int tab = 0; // cena do app que está aberta; scene é o jeito dela: 0 os dois, 1 webcam grande, 2 sem webcam
	MyScene pad[4]; // o que cada cena do app guarda; da quarta, só o nome
	int cornK[2][4] = {{0, 1, 0, 1}, {1, 1, 1, 1}}, cornN[2][4] = {{0, 9, 0, 9}, {8, 28, 8, 28}}; // cantos da webcam (em pé, retangular), em volta desde cima à esquerda: 0 reto, 1 diagonal, 2 redondo; tamanho em % do lado menor
	int scene = 0, shape = SHAPE_SOFT, quality = 1, delay = 0;
	int lockS = 0; // cenas trancadas: 1, 2 e 4 são as do app; 16 em diante, as da pessoa
	int wcZ[2] = {100, 100}; // enquadramento da webcam em tela inteira
	float wcX[2] = {}, wcY[2] = {};
	std::wstring layout; // como os painéis estão divididos
	std::wstring layoutTall; // o mesmo, no monitor em pé
	std::wstring game, titleP[P_COUNT], gameP[P_COUNT]; // jogo geral; título e jogo só de uma plataforma (vazio: o geral)
	bool free[2] = {}, freeLock = false; int curZ = 0; int blind = 0, txt = 0, kbZ = 1; bool contrast = false, bold = false, solid = false, calm = false, ring = false, read = false, kb = false; // modo livre, com a janela deitada e em pé
	std::wstring blockZ; // tamanho de cada bloco da home, em %, quando não é o normal: "bloco tamanho bloco tamanho"
	int ui = 100; // tamanho da interface inteira, em %
	std::wstring dotsOff; // a barra do outro jeito: com menos ou com todos os botões
	std::wstring freeL[2], dots; // onde está cada bloco solto; ordem dos botões da barra (vazio: todos)
	int nav[2] = {}, navT[2] = {76, 76}, navW[2] = {76, 76}; // barra principal, com a janela deitada e em pé: 0 embaixo, 1 em cima, 2 esquerda, 3 direita, 4 no meio; altura e largura
	int trans = 1, transMs = 350; // troca de cena: qual transição e quanto dura
	int vMode = 0, vCut = 32; // em pé: 0 webcam por cima, 1 webcam inteira no alto, 2 embaixo; e quanto da altura é dela
	SndOpt so[2]; // microfone e som do PC
	int spZ[2] = {100, 100}; // enquadramento do modo dividido: webcam e tela
	float spX[2] = {}, spY[2] = {};
	int font = 1; // letra do app: a Google Sans
	std::wstring studio; // qual estúdio da pessoa está aberto
	// Atalhos do teclado que já vêm prontos. 2: Ctrl, 4: Shift.
	std::vector<DeckKey> keys{{DK_LIVE, L"", L"", VK_F10, 6}, {DK_REC, L"", L"", VK_F11, 6}, {DK_PAUSE, L"", L"", VK_F8, 6}, {DK_CLIP, L"", L"", VK_F9, 0}, {DK_MIC, L"", L"", VK_F5, 6}, {DK_DESK, L"", L"", VK_F6, 6}, {DK_CAM, L"", L"", VK_F7, 6},
		{DK_SCENE, L"0", L"", VK_F1, 6}, {DK_SCENE, L"1", L"", VK_F2, 6}, {DK_SCENE, L"2", L"", VK_F3, 6}, {DK_SCENE, L"3", L"", VK_F4, 6}};
	std::vector<DeckKey> deck{{DK_SCENE, L"0"}, {DK_SCENE, L"1"}, {DK_SCENE, L"2"}, {DK_SCENE, L"3"}, {DK_MIC}, {DK_CAM}, {DK_CLIP}, {DK_REC}};
	std::wstring winAt; // janela: 1 se maximizada, e o lugar dela quando não está
	bool faceBar = true; // a foto do perfil mora na barra, e não na linha de cima
	bool deckOn = false, deckLock = false, deckBar = false; // deckBar: grudado na barra principal
	int deckWd = 0, deckHt = 0; // tamanho puxado com o mouse; 0 segue as colunas e o tamanho dos botões
	int deckX = DECK_AUTO, deckY = 0, deckCols = 4, deckSize = 104;
	bool cam4k = false;
	bool sysMode = false; // claro ou escuro como o Windows
	bool lean = true, toured = false; // menos botões à vista; boas-vindas já vistas
	// O visual novo. legado: a pessoa prefere o de antes, com a barra embaixo.
	bool legado = false, nvKnow = false, nvUp = false, nvFlip = false, nvGrid = false, nvStack = false, nvLock = false; int nvGlass = 6, nvFlat = 0; std::map<int, int> nvH; // nvLock: o cadeado está fechado; nvH: altura de cada bloco na coluna dele, em milésimos; nvGrid: cenas com miniaturas em vez da lista; nvKnow: já leu a explicação do Um monitor; nvUp: sons em pé; nvFlip: a prévia embaixo dos blocos
	int nvRail = 0, nvRailUp = 2, nvSz[9] = {}; // a barra (nvRailUp: com a janela em pé): 0 esquerda, 1 direita, 2 em cima, 3 embaixo; nvBar: o que aparece nela, na ordem; tamanhos puxados: colunas da esquerda e da direita, linha de baixo e a divisão dela (milésimos). 0 é automático
	std::wstring nvLay = L";0,60,1;4;", nvBar, nvLook; // os blocos de cada lugar: esquerda; embaixo; direita. nvLook: o tema do outro visual
	int dashZ[3][7] = {}; // tamanhos puxados no painel da live: larga, média e estreita; 0 é o automático
	std::wstring scOrd; // a ordem das cenas na lista: uma letra para cada
	struct SceneFold { std::wstring in, name; bool shut; };
	std::vector<SceneFold> scFold; // pastas de cenas: in são as letras de quem está dentro
	bool bgZone = false, platHide[P_COUNT] = {false, false, false, false, false, false, false, true, true, true}; // um pedaço sempre nítido; plataformas fora da lista
	float bgZ[4] = {.36f, .55f, .64f, 1.f}; // esquerda, alto, direita, baixo, na imagem da câmera
	int sideW[4] = {}; // a prévia ao lado das páginas, do tamanho que a pessoa deixou: largura dela com a live deitada, em pé e nas duas; e a altura da página, com a janela em pé. 0 é automático
	bool ultra = false; // modo ultra leve, para PC fraco
	std::wstring ultraWas; // como estava antes dele, para voltar igual
	bool verTell = true; // avisar quando sair versão nova
	std::wstring verWas; // a versão que abriu da última vez
	int pauseDark = 72, pauseBlur = 60; // a tela atrás do aviso da pausa: quanto escurece e quanto embaça
	int bgMode = 0, bgBlur = 55; // fundo da webcam: 0 normal, 1 desfocado, 2 recortado
	bool showOne = false; // a barrinha e a miniatura aparecem na live
	bool both = true; // gravação e clipes saem na horizontal e na vertical
	int mode = 0, accent = 0, clipLen = 1, clipKey = 0;
	bool camOn = true, micOn = true, deskOn = true, denoise = true, cursor = true, fillScreen = false,
	     hideApp = false, clips = false, pauseMute = true, pauseScreen = true, pauseKey = false, voiceTalk = true, voice = false, voiceAi = false,
	     screenOn = true, showClock = false, showTitle = false, duck = false, soundUp = true, platWide = true;
	std::wstring simName = L"Simone"; int simVoz = 0; // como a pessoa chama a assistente; 0 a 2 voz de mulher, 3 a 5 de homem
	bool preSoft = true; // as prévias saem desfocadas quando o app aparece na live
	bool care = true, micTell = true; // baixar a qualidade sozinho; avisar de quem fala com o microfone mudo
	int cRes = 1, cFps = 1, cBit = 8000, recQ = 1; // qualidade "Minha" (720/1080, 30/60, kbps) e qualidade da gravação
	bool showChat = false;
	int camLock = 0, scrLock = 0; // travas: 1 na versão deitada, 2 na em pé, 3 nas duas
	int slot[5] = {0, 1, 2, 3, 4}; // qual painel está em cada lugar: esquerda, meio, meio direita, direita de cima, direita de baixo
	bool hideMic = false, hidePc = false; // fora do painel Som
	int rail = 2; // menu: 0 esquerda, 1 direita, 2 em cima
	int fold = 8, foldWas = 0; // colunas recolhidas: 1 esquerda, 2 linha de baixo, 4 direita
	int frZ[2] = {100, 100}; // enquadramento da tela: zoom (%) e deslocamento, em cada formato
	float frX[2] = {}, frY[2] = {};
	int blend = -1;             // tema mesclado, ou -1
	std::wstring dye;           // cor de cada bloco: "p0=RRGGBB;barra=x;"
	std::vector<MyLook> looks;  // os temas que a pessoa criou
	unsigned accRgb = 0xFF7A1A; // cor de destaque escolhida pela pessoa
	bool up[P_COUNT] = {false, false, false, true, true, false, true}; // recebe a versão em pé
	std::vector<MyScene> mine;
	MyScene base; // como estava antes de entrar numa cena da pessoa
	int cur = -1; // cena da pessoa que está no ar
	bool tight = false; // painéis coladinhos
	std::wstring musW; // largura da plaquinha da música em cada cena, para ela ficar presa no canto quando o nome muda
	bool camReady = true; // a câmera abre junto com o app e aparece na hora
	bool tray = false, trayTip = false; // ligado, fechar deixa na bandeja; o aviso só aparece na primeira vez
	int dock[10] = {}; // painéis redimensionados: esquerda, direita, linha de baixo, divisão som e título (milésimos); em pé: som, prévia; plataformas; em pé: colunas de baixo e altura delas. 0 é automático
	int view = 0; // prévia: 0 horizontal, 1 vertical, 2 as duas
	// Título, contador e chat: canto de cima (0 a 1), altura e tranca. E a ordem das camadas, de trás para frente.
	float elX[3][2] = {{.02f, .04f}, {.84f, .6f}, {.02f, .04f}}, elY[3][2] = {{.04f, .1f}, {.04f, .05f}, {.57f, .5f}}, elS[3][2] = {{.07f, .04f}, {.07f, .04f}, {.39f, .22f}};
	int elLock[3] = {};
	std::vector<std::wstring> grpName; // nome da pasta, pelo número do grupo; pasta com nome existe mesmo vazia
	int baseOff = 0; // o que foi tirado desta cena: 1 webcam, 2 título, 4 contador, 8 chat, 16 tela
	int scHide = 0; // cenas prontas ocultas, um bit para cada
	int grpShut = 0; // pastinhas fechadas na lista, um bit por grupo
	int barAt = 1;   // barra da prévia: 0 a 2 embaixo (esquerda, meio, direita), 3 a 5 em cima
	std::wstring barOrd = L"10234"; // 0 zoom, 1 versões, 2 enquadrar, 3 em pé, 4 modo estúdio
	std::vector<std::pair<int, int>> grp; // peça e número do grupo: quem está no mesmo anda junto
	std::vector<int> z = {0, 1, 2, 3}; // 0 webcam, 1 título, 2 contador, 3 chat, 10 em diante: itens adicionados
	std::vector<Item> items;
	int fil[F_COUNT] = {}; // filtros da webcam, de -100 a 100
	bool mirror = false, green = false;
	// Opções avançadas de vídeo e som.
	int aEnc = 0, aRate = 0, aKey = 2, aPreset = 4, aBf = 2, aProf = 0, aScale = 1, aAudio = 160, aTries = 20;
	std::wstring lang = L"pt-BR";
	int cut = 0, cutMode = 0, cutMs = 2000, recLive = 0; // edição automática: corta silêncios ao terminar; grava toda live
	int recOpen = 1; // abre a pasta quando a gravação termina
	int rBit = 20000, rCodec = 0, rFmt = 0, rRes = 0; // rRes: 0 1080p, 1 1440p, 2 4K; rFmt: 0 MP4, 1 MKV, 2 MOV
	int rFps = 1, rCut = 0; // quadros da gravação: 0 30, 1 60; e de quantos em quantos minutos começa outro arquivo
	std::wstring recDir;
	// Modo um monitor: o que aparece quando o app é minimizado.
	bool one = false, oneCam = true, oneMini = true, oneHide = false, oneUse = true, oneUseN = false, oneChat = true;
	int ochX = -1, ochY = 1000; // o lugar do chat por cima do jogo, em milésimos da tela; -1 escolhe sozinho
	std::wstring transArte; // as cores, a letra e o nome das transições com tema
	std::wstring arte; // overlays: o nome, as redes e as cores que a pessoa usou por último
	std::wstring me; // o nome da pessoa no perfil; vazio usa o da Twitch. A foto é o perfil.png da pasta do app
	int layV = 2; // a versão da arrumação da home
	std::vector<std::pair<std::wstring, std::wstring>> monName; // o nome que a pessoa deu para cada tela, pelo id dela
	bool chanOff = false; // a pessoa apagou o canal do chat de propósito
	std::wstring goName; // o nome que veio do Google; vazio, não entrou
	bool twFace = true; // sem foto própria, usa a da Twitch
	int lookWas = -1; // o tema de antes da interface nova, para poder voltar: mescla + 1, cor e modo
	bool hello = false; // saudação e números em cima dos painéis da home
	int guestLay = 3, guestBig = -1; // convidados: 0 livre, 1 grade, 2 destaque, 3 do lado, 4 duo; quem está em destaque
	int barDock = 0, dockX = 500, dockT = -1; // barrinha: 0 na lateral, 1 no topo, 2 embaixo, 3 ao lado do Iniciar; onde ela está na linha (-1: colada no Iniciar)
	bool barRes = true; // no topo ou embaixo, as outras janelas não ficam por baixo dela
	bool oneBlock = false; // bloco solto em vez da barrinha
	int blkX = -999999, blkY = 0, blkS = 100; // canto do bloco em pixels e tamanho em %
	int barY = 500, oneX = -1, oneY = -1, oneW = 260; // barrinha em milésimos da altura; webcam em pixels
	// Lugar e tamanho da webcam em cada formato: centro (0 a 1) e altura (parte da tela).
	float camX[2] = {.87f, .5f}, camY[2] = {.81f, .8f}, camS[2] = {.3f, .2f}, camCut[2][4] = {};
	float volMic = 1.0f, volDesk = 1.0f, winVol = 1.0f;
	int use = 63; // consumo na barra: 1 aparece, 2 CPU, 4 GPU, 8 memória, 16 quadros, 32 internet
	bool useApp = false;
	bool two = false; // modo estúdio
	bool inPause = false; // cfg está com as coisas da cena Intervalo; nunca vai para o arquivo
	bool vodMus = false, ytMus = false; // música fora do VOD da Twitch; YouTube sem música
	bool sepSnd = true, winOn = true, winHide = false; // som separado por programa; os sons do próprio Windows
	std::vector<AppSnd> apps;
	bool plat[P_COUNT] = {true, false, false, false};
	std::wstring key[P_COUNT], server[P_COUNT], twUser, twPass, link[4]; // link: LivePix (id e segredo) e YouTube (canal e chave); twUser: a conta que entrou na Twitch; twPass: a autorização dela
	std::wstring deskId; // de onde vem o som do PC; vazio: a saída padrão do Windows
	std::wstring camId, micId, monId, winId, // winId vazio: mostra o monitor
		      channel, pauseText, title;
};
struct Dev { std::wstring id, name; };
// som de cada programa (apps.cpp)
struct obs_source;
void AppsStart(obs_source *desk);
void AppsStop();
// Consumo: processador e placa de vídeo em %, memória em GB.
struct Use { float cpu, gpu, mem; }; // gpu menor que 0: a placa não conta
Use UseNow(bool app); // app: só o Fyw Studio; senão, o PC inteiro
void UseStop();
float FpsNow();
void NetWatch();       // começa a medir a internet
void LiveReady(bool twitch, bool youtube); // deixa prontos os certificados dos servidores da live
void NetUse(float &up, float &down); // o PC inteiro, em Mb/s
int NetMs();           // demora em ms; -1 medindo, -2 sem internet
int NetFails();        // falhas nas últimas 5 medidas
bool NetLive(float &mbps, float &lost); // no ar: quanto está enviando e quanto se perdeu nos últimos segundos
float LostNow();      // quadros perdidos, em %
// Cuidar da live: a qualidade desce quando a internet aperta e volta quando ela melhora.
enum { CARE_NONE, CARE_DOWN, CARE_BACK, CARE_WEAK };
int CareTick();       // de meio em meio segundo; diz o que acabou de mudar
float CareQual();     // 1: a qualidade escolhida; menos que isso, a parte dela que está saindo agora
float MicPeak();      // o mais alto que a voz chegou desde a última pergunta, em dB, mesmo com o microfone mudo
bool MicFlows();      // está chegando som do microfone
void NetProbe(const std::string &host, const std::string &port, std::shared_ptr<std::atomic<int>> to); // demora em ms; -2: não respondeu
void AppsApply();
bool AppsTick();
bool MusicApp(const std::wstring &exe); // programas que só tocam música
bool ItMusic(const Item &t); // este som conta como música
bool AppsOn(); // o som está separado por programa
bool AppHere(const std::wstring &exe);
float AppLevel(const std::wstring &exe); // vazio: os sons do Windows
float AppsLevel(); // tudo junto

extern Cfg cfg;
extern void (*cfgPlain)(); // devolve cfg à cena de baixo antes de salvar
extern bool paused; // modo pausa: aviso na tela inteira da live
extern std::wstring dataDir, videoDir;
extern std::vector<std::pair<std::wstring, std::wstring>> movedDirs; // pasta antiga e nova
void PathFix(std::wstring &s);
extern std::atomic<float> levelMic, levelDesk; // em dB

std::string U8(const std::wstring &w);
std::wstring W(const std::string &s);
void LoadCfg();
void SaveCfg();

const std::string &MotorDir(); // pasta do motor (libobs)
bool EngineStart(HWND notify);
void EngineStop();
// k: 0 prévia horizontal, 1 prévia vertical, 2 miniatura da live, 3 webcam flutuante
void DisplayCreate(int k, HWND h);
void DisplayResize(int k, int w, int h);
void DisplayShow(int k, bool on);
bool DisplayFresh(int k); // já desenhou depois de ligada?
void DisplayRound(int k, int r, const unsigned c[4]); // cantos lisos, na cor do que está atrás; r 0 tira
void DisplayDestroy();
void ApplyScene();
void ScreenSpare(int k, float &mx, float &my);
bool ShotFull(int k, float &x, float &y, float &w, float &h); // a imagem da tela inteira, mesmo o que passa da borda
bool ShotRect(int k, float &x, float &y, float &w, float &h); // só o que aparece dela
int ShotFit(int k); // zoom em que ela cabe inteira
// Modo estúdio: o que se mexe fica só na prévia até a transição.
void StudioMode(bool on);
void StudioTake();
bool StudioOn();
void CamRect(int k, float &x, float &y, float &w, float &h); // em pontos da live
struct GuestCam { bool on = false; float x = 0, y = 0, s = 0; bool crop = false; float cut[4] = {}; };
extern GuestCam guestCam[2]; // lugar da webcam enquanto ela divide a tela com os convidados; o lugar da pessoa fica guardado
void CamPlace(int k, float x, float y, float h);
// Peças da live: 0 webcam, 1 título, 2 contador, 3 chat, 10 em diante: itens adicionados
Item *ItemOf(int e); // nulo se não for um item
int ItemAdd(int type, const std::wstring &name, const std::wstring &data); // devolve o número da peça
void ItemSet(int e, const std::wstring &data);
void ItemRemove(int e);
void ItemReload(int e); // abre a página da web de novo
bool ItSound(int type); // tem som para aparecer no painel Som
float ItemLevel(int e); // em dB
// Filtros do OBS. Alvo: 0 webcam, -1 microfone, -2 som do PC, -3 tela, 10 em diante: itens adicionados.
struct FiltKind { std::string id; std::wstring name; };
struct FiltInfo { std::wstring name; bool on; };
enum { FP_BOOL, FP_NUM, FP_LIST, FP_COLOR, FP_FILE, FP_INFO };
struct FiltProp { int kind; std::string key; std::wstring name, text; double v = 0, lo = 0, hi = 1, step = 1; std::vector<std::wstring> opts; int sel = -1; };
std::vector<FiltKind> FiltKinds(int t);
std::vector<FiltInfo> FiltList(int t);
void FiltAdd(int t, const std::string &id);
void FiltRemove(int t, int i);
void FiltToggle(int t, int i);
void FiltMove(int t, int i, int d);
void FiltReset(int t, int i);
std::vector<FiltProp> FiltProps(int t, int i);
void FiltSet(int t, int i, const FiltProp &p, double v, const std::wstring &text = L"");
// Filtros salvos da webcam: ajustes e filtros do OBS juntos.
std::vector<std::wstring> LookNames();
void LookSave(const std::wstring &name);
void LookUse(int i);
void LookDrop(int i);
void FiltLut(int t, const std::wstring &file);
void ApplyFilters();
#ifdef FYW_MEDIR
// Só na versão de teste: anota quanto cada coisa demorou.
void TookLog(const char *n, double ms);
struct Relo {
	const char *n; LARGE_INTEGER a;
	Relo(const char *n) : n(n) { QueryPerformanceCounter(&a); }
	~Relo() { LARGE_INTEGER b, f; QueryPerformanceCounter(&b); QueryPerformanceFrequency(&f); const double ms = (b.QuadPart - a.QuadPart) * 1000. / f.QuadPart; if (ms > 4) TookLog(n, ms); }
};
#define TOOK(n) Relo relo_(n)
#else
#define TOOK(n)
#endif
bool HasCodec(int codec); // 0 H.264, 1 HEVC, 2 AV1 na placa de vídeo
bool ElShown(int e);
bool ElRect(int e, int k, float &x, float &y, float &w, float &h);
void ElPlace(int e, int k, float x, float y, float h); // leva o grupo junto
void ElPlaceOne(int e, int k, float x, float y, float h);
bool ElSpot(int e, int k, int c); // uma das nove posições; falso: a webcam já ocupa a tela toda e não tem para onde ir
void ElLayer(int e, bool front);
void ElOrder(int e, int to); // passa e para o outro lado de to na pilha; negativo é o grupo inteiro
int GrpOf(int e);            // 0: sozinha
void GrpJoin(int e, int with);
void GrpLeave(int e);
void ElGrow(int e, int k, float f); // aumenta ou diminui, com o grupo junto, sem travar na borda
void GrpUndo(int g); // desfaz o grupo inteiro
int GrpNew(const std::wstring &name); // pasta vazia; 0: já tem muitas
void OrdSet(const std::vector<int> &front, int e, int g); // a pilha inteira, da frente para trás; g: a pasta da peça e, 0 nenhuma, -1 não mexe
int GrpInto(int e, int g); // devolve o número da pasta depois de arrumar
std::wstring LayNow(); // camadas, pastas e o que foi tirado: cada cena tem os seus
void LayRead(const std::wstring &s);
int LayOff(const std::wstring &s);
std::wstring LayFull(const std::wstring &s); // a mesma cena, sem nada tirado
static const int E_SHOT = 3000; // a imagem da tela, para as travas
static int &ElLock(int e)
{
	static int none;
	if (e == E_SHOT) return cfg.scrLock;
	if (e >= 10) { Item *i = ItemOf(e); return i ? i->lock : none; }
	return e ? cfg.elLock[e - 1] : cfg.camLock;
}
inline int SceneBit() { return 1 << (cfg.cur >= 0 ? 4 + cfg.cur : cfg.tab); }
inline bool SceneLocked() { return (cfg.nvLock && !cfg.legado) || (cfg.lockS & SceneBit()) != 0; } // o cadeado dos painéis segura também as peças
// Uma peça trancada segura o grupo inteiro.
// k: 0 deitada, 1 em pé, -1 qualquer uma.
inline bool ElFixed(int e, int k = -1)
{
	const int bit = k < 0 ? 3 : 1 << k;
	if (ElLock(e) & bit || SceneLocked()) return true;
	if (e == E_SHOT) return false;
	const int g = GrpOf(e);
	if (g) for (auto &q : cfg.grp) if (q.second == g && ElLock(q.first) & bit) return true;
	return false;
}
extern std::atomic<int> selEl;
extern bool itemAway; // a próxima peça nasce fora da cena aberta
bool ElStuck(int e); // moldura animada e tela cheia: o lugar é sempre o mesmo
// Plugins do OBS instalados no PC.
struct PlugInfo { std::wstring name; bool on; };
std::vector<PlugInfo> Plugs();
std::vector<FiltKind> PlugKinds();
// Onde as prévias do app estão na tela (em pontos do monitor capturado), para a live não se repetir dentro dela mesma.
struct CoverBox { RECT r; int rad; }; // onde a prévia está no monitor e o raio dos cantos dela
void CoverSet(const std::vector<CoverBox> &r, const RECT &mon);
void RegisterBack();
bool BackLook(std::vector<uint8_t> &q, int &w, int &h);
void RegisterNitido();
void CamBetter(); // liga e desliga a webcam melhorada
void RegisterMusic();
void MusicLook(bool dark, unsigned accent); // cores da plaquinha da música
bool MusicSeen(const std::wstring &data); // a plaquinha está aparecendo? Com a música pausada, não
bool ElSeen(int e); // aparece agora, de verdade: música pausada não conta
bool MusicNow(); // tem música tocando agora
// Jeitos de mostrar a música. Ordem fixa: vai guardada no item, depois do "|" (ex.: "spotify|1").
enum { MU_BAR, MU_DISC, MU_DISCNAME, MU_COVER, MU_CARD, MU_NAME, MU_RING, MU_COUNT };
int MusicStyle(const std::wstring &data);
std::wstring MusicFrom(const std::wstring &data);
void MusicSize(int style, int &w, int &h);
int MusicWide(int e); // largura de agora do jeito "Só o nome"
bool MusicStay(int e, float was);
float MusicTall(int style, int k); // altura padrão, em parte da tela
bool SvgRich(const std::wstring &f);
std::wstring ImageFile(const std::wstring &f, const std::wstring &dir, int side = 2160);
float SvgRatio(const std::wstring &f);
bool ImageAnim(const std::wstring &f); // WebP, AVIF ou PNG que se mexe
std::wstring LoopFile(const std::wstring &f, const std::wstring &dir); // o mesmo arquivo, repetindo sem parar
extern std::atomic<int> camSel;          // qual prévia mostra as alças da webcam, ou -1
// Zoom da prévia: só muda o que a pessoa vê. X e Y são o canto de cima, de 0 a 1.
extern std::atomic<float> pvZ[2], pvX[2], pvY[2];
// Linhas-guia que aparecem quando uma peça encosta em outra; -1 esconde.
extern std::atomic<float> guideX[2], guideY[2];
// Encaixe sugerido enquanto a pessoa arrasta: onde a peça vai ficar e, se precisar abrir espaço, onde fica a vizinha.
struct DockBox { float x, y, w, h; };
extern std::atomic<DockBox> dockMe[2], dockTo[2]; // largura 0 esconde
// Caixa-preta (caixa.cpp): anota travadas.
void BoxStart();
void BoxBeat();
void BoxAct(const char *n);
struct SnapLine { float at; bool mid, piece = false; }; // piece: borda de outra peça, não da tela
void SnapLines(int e, int k, std::vector<SnapLine> &x, std::vector<SnapLine> &y);
extern std::atomic<unsigned> camSelColor; // 0xRRGGBB
extern std::wstring pauseOver;           // frase das cenas de espera, no lugar da sua
void LiveClock(const std::wstring &s);
void ChatOverlay(const std::wstring &s);
struct Qual { int h, fps, kbps; };
Qual LiveQual();
Qual RecQual(); // o que vai para o arquivo
static const int CW_[2] = {1920, 1080}, CH_[2] = {1080, 1920};
void ApplyAudio();
void ApplyMonitor();
void CursorLive(bool show); // a setinha do mouse na live
bool WebReady();
bool IsGuest(const Item &t); // peça que é uma pessoa convidada
bool GuestOn(const std::string &id); // já entrou pelo link
std::wstring SourceName(int what); // 0 webcam, 2 tela
void ApplyCamera();
void ApplyPause(unsigned bg, unsigned fg); // cores 0xRRGGBB do tema
void EngineTick();
void CamPoll(); // roda rápido: mostra a webcam no primeiro quadro
extern bool camRest; // app guardado na bandeja: sem live nem gravação, a câmera descansa
std::vector<Dev> Devices(int what); // 0 webcam, 1 microfone, 2 monitor, 3 janela, 4 saída de som
bool CamHasImage();
static const float TALL = .845f; // largura pela altura da webcam em pé
float CamAspect();
float CamRaw(); // o formato da imagem que a câmera manda
float *ElCut(int e, int k); // nulo quando a peça não pode ser cortada
// Webcam flutuante: o motor desenha só a câmera, já no formato escolhido, e entrega os pontos prontos.
void EngineLang(); // nomes que vêm do próprio OBS
void EngineLog(const std::string &s); // uma linha no log.txt
extern std::wstring recFile, recFileV; // última gravação
void BallSet(bool on, int w, int h);
SndOpt *SndOf(int e); // -1 microfone, -2 som do PC, de 10 em diante os adicionados
void SndApply(int e);
void SndAll();
void CfgSet(const Cfg &n);
void BallAround(int k, float m[4]); // moldura e grupo da webcam: beiradas, medidas em larguras da webcam
void BallPlace(int k, float x, float y, float h); // muda a webcam e leva junto o que está com ela
void HintIcon(const std::vector<unsigned char> &px, int w, int h); // o aviso de que a frase da pausa se edita com um clique
void HintShow(bool on);
void LockIcon(const std::vector<unsigned char> &px, int n); // o cadeado da webcam trancada, já desenhado
void LockSpot(float x, float y, float w, float h, float s, float &lx, float &ly);
bool BallGet(std::vector<unsigned char> &px, int &w, int &h);
// Uma foto pequena para as miniaturas das cenas. what: 0 a live, 1 só a webcam, 2 só a tela; k: deitada ou em pé.
void ThumbAsk(int what, int k, int tag = -1); // tag: volta junto com a foto
bool ThumbGet(int &what, int &k, int &tag, std::vector<unsigned char> &px, int &w, int &h);

// O teste antes de entrar: manda alguns segundos para a Twitch no modo de teste dela, que ninguém vê.
enum { CHK_NONE, CHK_OPEN, CHK_SEND, CHK_END };
bool CheckStart();
int CheckState();
int CheckCode();      // por que parou; 0 se foi a gente
void CheckMeter(float &mbps, float &want, float &late, int &lost); // want: quanto a live vai pedir; late: 0 folgado, 1 no limite
void CheckStop();
void LiveHost(int i, std::string &host, std::string &port); // o servidor desta plataforma
extern bool liveTest; // live de teste: só a Twitch recebe e ninguém vê
std::wstring GoLive(); // devolve o erro, ou vazio
void EndLive();
bool DelayCan(); // dá para mudar o atraso agora, mesmo com a live no ar
void DelayNow(); // aplica cfg.delay na live que está no ar
int DelayWait(); // segundos até o atraso novo valer; -1: nada mudando
void DelayTick();
bool DelayEnding(); // encerrando, mas ainda mandando o que o atraso segurou
std::wstring StartRec();
void StopRec();
std::wstring ClipsOn();
void ClipsOff();
bool SaveClip();
std::wstring MarkOn(); // clipe com começo e fim escolhidos
void MarkOff();
void BothSet(bool on);
bool VideoRedo(); // refaz a imagem depois de ligar ou desligar o modo ultra leve; false: ainda há vídeo saindo
const char *HwEncoder(); // o codificador da placa de vídeo, ou nulo
void OutputEnded(int idx);
bool OutLate(int idx, int run); // aviso atrasado, de uma vez que já acabou
int OutState(int idx);
void SetOutState(int idx, int st);
bool AnyLive();
bool EncoderBusy();
std::wstring EncoderName();
void ShapePath(Gdiplus::GraphicsPath &p, const Gdiplus::RectF &r, int shape);

struct ChatMsg { std::wstring who, text, id; };
struct ChatIn { std::wstring login, name, text, id, room; bool owner, mod, vip, first; }; // para o bot
std::vector<ChatIn> ChatNew(); // o que chegou desde a última vez
void ChatFake(const std::wstring &who, const std::wstring &text); // simulação: só aparece aqui
void ChatFakeEnd();
void ChatWipe();
void ChatDrop(const std::wstring &id); // tira uma mensagem da tela
// O que conta na live: chega pelo chat da Twitch, pelo LivePix e pelo YouTube.
enum { EV_SUB, EV_RESUB, EV_GIFT, EV_RAID, EV_BITS, EV_PIX, EV_SUPER, EV_MEMBER };
struct LiveEv { int kind; std::wstring who; int n; std::wstring text; long long at; };
struct ChatSum { int msgs = 0, people = 0, mods = 0, subs = 0, gifts = 0, bits = 0, raids = 0, raiders = 0; };
ChatSum ChatTotals();
std::vector<LiveEv> ChatEvents(); // do mais antigo para o mais novo
void ChatZero();
void EvAdd(const LiveEv &e);
void ChatAdd(const std::wstring &who); // uma mensagem do YouTube
// Estados: 0 sem chave, 1 tentando, 2 certo, 3 recusado, 4 sem resposta, 5 sem live agora, 6 canal não encontrado
struct NumSum { int pixState = 0, pixN = 0; long long pixCents = 0; int ytState = 0, ytView = -1, scN = 0, members = 0; double scSum = 0; std::wstring scCur; };
NumSum NumGet();
void NumWant(bool on);
void NumZero(long long at); // começa a contar deste segundo em diante
void NumKeys(const std::wstring k[4], HWND notify);
int WebCall(const wchar_t *host, const std::wstring &path, const std::string *form, const std::wstring &head, std::string &out);
void ChatConnect(const std::wstring &channel, HWND notify);
void ChatStop();
std::vector<ChatMsg> ChatGet();
int ChatState(); // 0 parado, 1 conectando, 2 conectado

enum { TW_IDLE, TW_OPEN, TW_WAIT, TW_OK, TW_FAIL, TW_LATE, TW_NOKEY };
struct TwResult { std::wstring code, login, name, key, pass; bool chat = false; /* deixou escrever no chat */ };
void TwChat(bool want); // a próxima entrada pede também para escrever e apagar no chat
enum { TW_READ, TW_SEND, TW_FIND, TW_NOW, TW_FACE, TW_SAY /* title: o texto; volta view 1 se saiu */, TW_DEL /* gameId: a mensagem */, TW_MODE /* pic: o que mudar no chat, em json; vazio só olha */ };
// Um pedido para a Twitch. Volta em WM_TWITCH com w = 1; quem recebe apaga. code: 200/204 deu certo, 401 precisa entrar de novo.
struct TwJob { bool only = false; /* só da Twitch, não o geral */ int kind = 0, view = -1, fol = -1, slow = 0; bool folOnly = false, subOnly = false, emotes = false; std::wstring ask, was; /* a autorização que a janela mandou e a que valeu no pedido */ std::wstring pass, title, gameId, game; std::string pic; /* TW_FACE: a foto, como veio */ int code = 0; std::vector<std::pair<std::wstring, std::wstring>> found; };
void TwAsk(HWND notify, const TwJob &j);
void TwLeave(const std::wstring &pass);
void TwStart(HWND notify); // avisa com WM_TWITCH a cada mudança
void TwStop();
int TwState();
TwResult TwGet();
// Entrar com o Google: só o nome e a foto. Volta em WM_TWITCH com w = 2; quem recebe apaga.
enum { GO_OK, GO_FAIL, GO_LATE, GO_NO };
struct GoResult { int state = GO_FAIL; std::wstring name; std::string pic; };
// Versão nova: pergunta ao GitHub, que é onde ficam os downloads. Volta em WM_TWITCH com w = 3 (achou; quem recebe apaga) ou 4 (o download acabou: l diz se deu certo).
struct NewVer { std::wstring v, url; std::string sha; long long size = 0; };
void VerCheck(HWND notify, bool asked); // asked: a pessoa pediu, então responde mesmo sem novidade
void VerGet(HWND notify, const NewVer &n, const std::wstring &file);
extern std::atomic<int> verPart; // 0 a 1000 enquanto baixa
bool GoReady(); // esta versão tem o número do app no Google
bool GoBusy();
void GoStart(HWND notify, const std::string &page); // page: o que o navegador mostra no fim
void GoStop();

std::wstring VoiceStart(HWND notify, const std::vector<std::wstring> &scenes = {}); // devolve o erro, ou vazio
void VoiceSay(const std::wstring &t); // a Simone fala
void ReadSay(const std::wstring &t, const std::wstring &lang); // acessibilidade: lê em voz alta; vazio cala
void VoiceStop();
extern std::atomic<int> voiceSt;      // 0 parada, 1 ouvindo, 2 entrando som, 3 o Windows encerrou a escuta, 4 a IA está abrindo, 5 a IA está pensando
// A Simone com IA: o programa à parte (pasta "simone"), que só existe na memória enquanto está ligada. Avisa com WM_SIMONE e uma linha de texto.
extern std::wstring simDir;
bool SimHas();   // o programa veio junto com o app
bool SimReady(bool now = false); // a IA já foi baixada
bool SimFits();  // este PC tem memória para ela
bool SimUp();    // está aberta
extern std::wstring voiceName; // o nome por que ela atende
extern int voiceWho; // a voz: 0 a 2 mulher, 3 a 5 homem
void SimTry(const std::wstring &t); // fala uma frase com a voz escolhida, com ela desligada
extern std::wstring voiceLang; // o idioma do app, em que a Simone responde: "pt-BR", "en-US"…
std::wstring SimStart(HWND notify, const std::vector<std::wstring> &scenes, const std::wstring &mic);
void SimSend(const std::wstring &line);
void SimGet(HWND notify); // baixa a IA; se parar no meio, continua de onde estava
void SimStop();
void SimDrop();  // apaga a IA baixada
extern std::atomic<int> simGet; // -1 não está baixando; 0 a 1000 quanto já veio
extern std::atomic<bool> simCheck; // conferindo e abrindo o que chegou
void VoiceNames(HWND notify, const std::vector<std::wstring> &scenes);
// Uma foto de tudo que a pessoa pode mudar, para desfazer e refazer.
struct Past { Cfg c; std::string fx; std::map<std::wstring, std::wstring> m; bool full = false; }; // full: o tema do estúdio não coube na lista
void PastTake(Past &p);
void PastGo(const Past &p);
// Estúdios da pessoa: um arquivo para cada, na pasta do app.
enum { MODE_N = 18, ACC_N = 25 }; // temas e cores de destaque
static const int BLEND_N = 44; // temas mesclados
MyLook *MyAt(int b); // o tema da pessoa que está nesse número de cfg.blend, ou nulo
int MyId(const std::vector<MyLook> &v); // um número que nenhum tema da lista usa
struct StudioInfo { std::wstring id, name; int mode = 0, accent = 0; };
std::vector<StudioInfo> Studios();
std::wstring StudioFile(const std::wstring &id);
std::wstring StudioNew(const std::wstring &name); // guarda o de agora com esse nome; vazio se falhou
bool StudioKeep(); // guarda o de agora no estúdio aberto; falso se nenhum está aberto ou se não deu
bool StudioRead(const std::wstring &id, Past &p);
void StudioRename(const std::wstring &id, const std::wstring &name);
void StudioDrop(const std::wstring &id);
bool StudioImport(const std::wstring &file);
bool StudioCopy(const std::wstring &id, const std::wstring &to); // o arquivo para mandar a outra pessoa
bool Backdrop(HWND h, bool on, float blur);
bool BackdropPaint(const void *bits, int w, int h, RECT r);
bool BackdropOn();
// Transições e webcam inteira (troca.cpp).
enum { TROCA_TEMA = 16, TROCA_NOME = 21, TROCA_N = 22 }; // de TEMA em diante, com as cores da pessoa
struct obs_source;
// Toca um vídeo por cima da live (intro) ou um som, uma vez só. Tocando de novo, para.
bool PlayMedia(const std::wstring &file, bool intro);
bool Playing(const std::wstring &file);
void PlayTick();
void SceneFade();
void RegisterTroca();
struct obs_source;
void SoftAdd(struct obs_source *to); // a tela embaçada atrás do aviso da pausa
void SoftSet(int by);
void SoftEnd();

void TrocaAdd(int k, obs_source *scene);
obs_source *WholeMake(obs_source *cam, obs_source *mask);
void WholeMask(bool want);
static const int SOLTA = 64; // em baseOff: esta cena monta a versão em pé do jeito dela, sem a divisão
inline int StandNow() { return cfg.baseOff & SOLTA ? 0 : cfg.vMode; }
inline bool SplitOn() { return StandNow() && cfg.scene == 0 && cfg.camOn && cfg.screenOn && !paused; }
