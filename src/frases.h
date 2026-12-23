// Os comandos de voz e as frases que valem sempre, com ou sem a IA.
#pragma once
enum { VOICE_PAUSE = 1, VOICE_BACK, VOICE_CLIP, VOICE_REC, VOICE_RECOFF, VOICE_CAM, VOICE_SCREEN, VOICE_BOTH, VOICE_CAMON, VOICE_CAMOFF, VOICE_BLUR, VOICE_CUT, VOICE_BACKN, VOICE_MUTE, VOICE_UNMUTE, VOICE_MARK, VOICE_MARKEND,
	// Daqui em diante só valem com o nome dela na frente.
	VOICE_WAKE, VOICE_PLAY, VOICE_NEXT, VOICE_PREV, VOICE_TIME, VOICE_LIVE, VOICE_PCDOWN, VOICE_PCUP, VOICE_PCMUTE, VOICE_PCON, VOICE_FULL, VOICE_UNFULL, VOICE_FOLD, VOICE_UNFOLD, VOICE_UNDO, VOICE_HELP,
	// Só a Simone com IA entende: título, jogo, volume com número, entrar e sair da live, sim ou não, conversa, e o que ela não faz.
	VOICE_TITLE, VOICE_GAME, VOICE_VOL, VOICE_GOLIVE, VOICE_ENDLIVE, VOICE_YES, VOICE_NO, VOICE_CHAT, VOICE_NOPE, VOICE_SCENE = 100 };
enum { VOICE_HUH = 9999, VOICE_STATE }; // ouviu e não entendeu; mudou o estado da escuta
struct Frase { int id; const wchar_t *say[10]; };
static const Frase FRASES[] = {
	{VOICE_PAUSE, {L"modo pausa", L"pausar a live", L"pausa a live"}},
	{VOICE_BACK, {L"voltei pra live", L"voltei para a live", L"tirar pausa"}},
	{VOICE_CLIP, {L"clipa isso", L"clipa aí", L"clipar agora", L"clipa agora", L"faz um clipe", L"salva o clipe", L"clipa isso aí", L"clipar isso", L"clipa essa", L"clipa isso agora"}},
	{VOICE_REC, {L"gravar agora", L"começar a gravar", L"inicia a gravação"}},
	{VOICE_RECOFF, {L"parar de gravar", L"para a gravação", L"parar a gravação"}},
	{VOICE_CAM, {L"só webcam", L"só a webcam", L"mostra só a webcam"}},
	{VOICE_SCREEN, {L"só tela", L"só a tela", L"mostra só a tela"}},
	{VOICE_BOTH, {L"tela e webcam", L"webcam e tela"}},
	{VOICE_CAMON, {L"mostrar webcam", L"liga a webcam", L"ligar webcam"}},
	{VOICE_CAMOFF, {L"esconder webcam", L"desliga a webcam", L"desligar webcam"}},
	{VOICE_BLUR, {L"desfocar o fundo", L"desfoca o fundo", L"embaçar o fundo"}},
	{VOICE_CUT, {L"recortar o fundo", L"recorta o fundo", L"tirar o fundo"}},
	{VOICE_BACKN, {L"fundo normal", L"voltar o fundo"}},
	{VOICE_MUTE, {L"mutar microfone", L"muta o microfone", L"desligar microfone"}},
	{VOICE_UNMUTE, {L"ligar microfone", L"liga o microfone", L"abrir microfone"}},
	{VOICE_MARK, {L"iniciar clipe", L"iniciar o clipe", L"inicia o clipe", L"começar clipe", L"começar o clipe", L"começa o clipe"}},
	{VOICE_MARKEND, {L"terminar clipe", L"terminar o clipe", L"termina o clipe", L"encerrar clipe", L"encerrar o clipe", L"parar clipe", L"parar o clipe", L"finalizar clipe", L"finalizar o clipe"}},
	{VOICE_WAKE, {L"oi", L"ei", L"tá me ouvindo", L"você está aí", L"tá aí", L"está aí", L"cê tá aí", L"me ouve", L"acorda"}},
	{VOICE_PLAY, {L"aperta o play", L"dá o play", L"toca a música", L"pausa a música", L"para a música"}},
	{VOICE_NEXT, {L"próxima música", L"passa a música", L"pula essa música"}},
	{VOICE_PREV, {L"música anterior", L"volta a música"}},
	{VOICE_TIME, {L"que horas são", L"me diz as horas"}},
	{VOICE_LIVE, {L"como está a live", L"como tá a live", L"estou ao vivo", L"tô ao vivo"}},
	{VOICE_PCDOWN, {L"abaixa o som do PC", L"diminui o som do PC", L"abaixa a música"}},
	{VOICE_PCUP, {L"aumenta o som do PC", L"aumenta a música"}},
	{VOICE_PCMUTE, {L"muta o som do PC", L"desliga o som do PC"}},
	{VOICE_PCON, {L"liga o som do PC", L"volta o som do PC"}},
	{VOICE_FULL, {L"tela cheia", L"coloca em tela cheia"}},
	{VOICE_UNFULL, {L"sai da tela cheia", L"tira da tela cheia"}},
	{VOICE_FOLD, {L"recolhe os painéis", L"esconde os painéis"}},
	{VOICE_UNFOLD, {L"abre os painéis", L"mostra os painéis"}},
	{VOICE_UNDO, {L"desfaz", L"desfaz isso", L"desfazer"}},
	{VOICE_HELP, {L"o que você sabe fazer", L"me ajuda"}},
};
