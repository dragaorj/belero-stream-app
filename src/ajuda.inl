// Ajuda: o passeio pelo app e o glossário com busca. Cada assunto diz como usar e leva até o lugar.
static void HelpSec(int pg, int tab) { for (int i = 0; i < SEC_N; i++) if (SECS[i].page == pg && SECS[i].tab == tab) { SecGo(i); return; } }
struct Gloss { const wchar_t *group, *name, *say, *keys; void (*go)(); };
// keys: outras palavras que a pessoa pode escrever na busca. Não aparecem na tela.
static const Gloss GLOSS[] = {
	{L"Deu problema?", L"A live está travando", L"Olhe os quadros e a internet na barra principal. Em Transmitir, baixe a qualidade para Leve. Num PC fraco, ligue o Modo ultra leve, em Geral.", L"lag travada engasgando lenta frame drop fps quadros perdidos pc fraco slow stutter", [] { HelpSec(PG_LIVE, -1); }},
	{nullptr, L"Ninguém me ouve", L"No painel Som, veja se o microfone está mudo e se a luzinha dele mexe quando você fala. Se não mexer, clique no nome e escolha outro microfone.", L"microfone mudo sem som voz mic nao funciona muted", [] { HelpSec(PG_SOUND, -1); }},
	{nullptr, L"A webcam não aparece", L"Feche outros programas que usam a webcam e escolha a câmera certa em Webcam. Veja também se ela está ligada em Nesta cena.", L"camera preta sumiu nao funciona cam black", [] { HelpSec(PG_CAM, -1); }},
	{nullptr, L"O jogo aparece preto", L"No jogo, use o modo janela sem borda. Se continuar, mostre a tela inteira em vez de só o jogo.", L"tela preta captura jogo fullscreen black screen game", [] { HelpSec(PG_CONF, 4); }},
	{L"Entrar ao vivo", L"Entrar ao vivo", L"Em Transmitir, entre com a sua conta ou cole a chave. Depois aperte Entrar ao vivo. Para encerrar, aperte o mesmo botão.", L"live transmitir comecar iniciar stream go start twitch youtube kick tiktok", [] { HelpSec(PG_LIVE, -1); }},
	{nullptr, L"Chave da live", L"É o código que liga o Belero à sua conta. Copie no site da plataforma e cole em Transmitir. Nunca mostre a chave para ninguém.", L"stream key codigo senha servidor rtmp", [] { HelpSec(PG_LIVE, -1); }},
	{nullptr, L"Testar sem aparecer", nullptr, L"teste privado escondido test", [] { HelpSec(PG_LIVE, -1); }},
	{nullptr, L"Qualidade da live", nullptr, L"resolucao bitrate 1080p 720p quality", [] { HelpSec(PG_LIVE, -1); }},
	{nullptr, L"Atraso da live", nullptr, L"delay stream sniper latencia", [] { HelpSec(PG_LIVE, -1); }},
	{nullptr, L"Título da live", nullptr, L"nome jogo categoria title game", nullptr},
	{nullptr, L"Plataformas", nullptr, L"twitch youtube kick tiktok facebook instagram multistream varias", [] { HelpSec(PG_LIVE, -1); }},
	{nullptr, L"VOD", L"É a live guardada pela plataforma, para quem quiser ver depois.", L"replay gravada video", nullptr},
	{L"Cenas e peças", L"Cenas", nullptr, L"trocar cena scene montagem criar nova", nullptr},
	{nullptr, L"Nesta cena", nullptr, L"fontes camadas esconder mostrar layers sources adicionar imagem texto video site", nullptr},
	{nullptr, L"Mover e mudar o tamanho", L"Clique na webcam ou na peça dentro da prévia e arraste. Para mudar o tamanho, puxe pelos cantos. Ctrl+Z desfaz.", L"posicao lugar aumentar diminuir arrastar resize move", nullptr},
	{nullptr, L"Prévia", nullptr, L"preview imagem", nullptr},
	{nullptr, L"Versão vertical", L"A mesma live em pé, para TikTok, Shorts e Reels. Na prévia, escolha Completo para ver e arrumar as duas.", L"em pe celular 9:16 portrait vertical tiktok shorts reels", nullptr},
	{nullptr, L"Modo estúdio", L"Você prepara a próxima cena de um lado e só mostra quando quiser. Do outro lado fica o que o público está vendo.", L"studio mode preparar", nullptr},
	{nullptr, L"Transições", L"É o efeito entre uma cena e outra. Escolha o efeito e a duração.", L"transition fade corte stinger animacao", [] { HelpSec(PG_CONF, 10); }},
	{nullptr, L"Overlays", L"São molduras, nomes, redes sociais e telas animadas. Escolha um tema e aperte Usar. Para trocar a moldura na hora, clique na webcam com o botão direito.", L"moldura borda neon tema banner frame nome rede social texto animado", [] { HelpSec(PG_CONF, 18); }},
	{L"Webcam", L"Webcam", L"Arraste na prévia para mudar de lugar. O botão direito em cima dela muda o formato, a moldura e o fundo.", L"camera formato redonda circulo cam shape", [] { HelpSec(PG_CAM, -1); }},
	{nullptr, L"Fundo da webcam", L"Borra ou troca o que está atrás de você, sem precisar de pano verde.", L"desfoque blur background remover fundo", [] { HelpSec(PG_CAM, -1); }},
	{nullptr, L"Tirar fundo verde", nullptr, L"chroma key green screen tela verde pano", [] { HelpSec(PG_CAM, -1); }},
	{nullptr, L"Webcam flutuante", nullptr, L"janelinha floating", [] { HelpSec(PG_CONF, 0); }},
	{L"Som", L"Som", nullptr, L"audio volume mixer mesa", [] { HelpSec(PG_SOUND, -1); }},
	{nullptr, L"Microfone", L"Arraste a barrinha para mudar o volume. O ícone deixa mudo. Clique no nome para tirar o ruído ou mudar a voz.", L"mic voz volume audio", [] { HelpSec(PG_SOUND, -1); }},
	{nullptr, L"Filtros do microfone", nullptr, L"ruido noise barulho ventilador teclado chiado", [] { HelpSec(PG_SOUND, -1); }},
	{nullptr, L"Efeito de voz", nullptr, L"robo monstro voice changer mudar voz", [] { HelpSec(PG_SOUND, -1); }},
	{nullptr, L"Abaixar o som do PC quando falo", nullptr, L"ducking musica baixa", [] { HelpSec(PG_SOUND, -1); }},
	{nullptr, L"Separar o som de cada programa", nullptr, L"discord spotify jogo volume app", [] { HelpSec(PG_SOUND, -1); }},
	{nullptr, L"Música fora do VOD", nullptr, L"direitos autorais copyright strike dmca musica", [] { HelpSec(PG_LIVE, -1); }},
	{L"Gravar e clipar", L"Gravação", L"Aperte Gravar para salvar um vídeo no seu PC, com ou sem live. Aperte de novo para parar.", L"gravar record video salvar pasta", [] { HelpSec(PG_CONF, 2); }},
	{nullptr, L"Clipes", nullptr, L"clipar clip replay melhores momentos corte deitado em pe", [] { HelpSec(PG_CLIPS, -1); }},
	{nullptr, L"Tamanho do clipe", nullptr, L"segundos duracao", [] { HelpSec(PG_CLIPS, -1); }},
	{nullptr, L"Edição", L"Corte o começo e o fim do vídeo e tire os silêncios sozinho, sem sair do app.", L"editar cortar editor silencio edit", [] { HelpSec(PG_CONF, 12); }},
	{L"Chat e público", L"Chat", L"Escreva o nome do seu canal para ver o chat. Entrando com a Twitch, você também responde por aqui.", L"mensagem conversa twitch responder", nullptr},
	{nullptr, L"Modo lento", L"Cada pessoa espera um tempo entre uma mensagem e outra. Bom para quando o chat está rápido demais.", L"slow mode spam", nullptr},
	{nullptr, L"Bot do chat", L"Responde sozinho no chat da Twitch. Crie um comando, como !discord, e escreva a resposta.", L"comando automatico aviso robo command", [] { HelpSec(PG_CONF, 16); }},
	{nullptr, L"Convidados", nullptr, L"amigo entrevista chamar guest link vdo", [] { HelpSec(PG_GUEST, -1); }},
	{L"Pausa", L"Modo pausa", nullptr, L"intervalo ja volto brb pausar", [] { HelpSec(PG_PAUSE, -1); }},
	{nullptr, L"Microfone mudo na pausa", nullptr, L"intervalo mudo", [] { HelpSec(PG_PAUSE, -1); }},
	{L"Atalhos rápidos", L"Deck", nullptr, L"stream deck botoes streamdeck", [] { HelpSec(PG_DECK, -1); }},
	{nullptr, L"Lugar do Deck", L"Arraste o Deck para perto da beirada de um painel, como o Som, e solte onde a marca aparecer. Para ele flutuar de novo, puxe para fora do app.", L"stream deck mover encaixar lado som streamdeck", [] { HelpSec(PG_DECK, -1); }},
	{nullptr, L"Atalhos", L"São teclas que funcionam até dentro do jogo. Escolha a ação e aperte a tecla que quiser.", L"teclado tecla hotkey shortcut", [] { HelpSec(PG_CONF, 5); }},
	{nullptr, L"Comando de voz", L"Chame a Simone e peça do seu jeito, como “Simone, clipa isso”. A sua voz não sai do seu PC.", L"simone assistente falar ia voice", [] { HelpSec(PG_CONF, 13); }},
	{L"Do seu jeito", L"Painéis", L"Arraste pelos seis pontinhos para mudar um painel de lugar. O botão direito mostra como tirar ou adicionar outros.", L"organizar mover layout tela principal home", nullptr},
	{nullptr, L"Modo livre", nullptr, L"organizar mover layout livre", nullptr},
	{nullptr, L"Temas", nullptr, L"cor cores escuro claro theme dark light", [] { HelpSec(PG_LOOK, -1); }},
	{nullptr, L"Tamanho da interface", nullptr, L"letra pequena grande zoom fonte", [] { HelpSec(PG_CONF, 6); }},
	{nullptr, L"Meus estúdios", L"Guardam o app do seu jeito: cenas, painéis e cores. Tenha um para cada tipo de live e troque com um clique.", L"perfil salvar backup profile colecao", [] { HelpSec(PG_CONF, 11); }},
	{nullptr, L"Modo um monitor", nullptr, L"uma tela so barrinha single", [] { HelpSec(PG_CONF, 0); }},
	{nullptr, L"Esconder o Belero na live", L"Quem assiste não vê a janela do app, mesmo quando você mostra a tela inteira.", L"invisivel ocultar hide janela", [] { HelpSec(PG_CONF, 0); }},
	{nullptr, L"Modo ultra leve", L"Para PC fraco: tira os efeitos e usa 720p a 30 quadros, para sobrar força para o jogo.", L"pc fraco desempenho performance lento leve fps", [] { HelpSec(PG_CONF, 0); }},
	{L"Palavras difíceis", L"Bitrate do vídeo", nullptr, L"kbps taxa qualidade", [] { HelpSec(PG_CONF, 7); }},
	{nullptr, L"Resolução", nullptr, L"1080p 720p 4k tamanho", [] { HelpSec(PG_CONF, 7); }},
	{nullptr, L"Quadros por seg.", nullptr, L"fps 60 30 frames", [] { HelpSec(PG_CONF, 7); }},
	{nullptr, L"Codificador", nullptr, L"encoder nvenc x264 placa de video", [] { HelpSec(PG_CONF, 7); }},
	{nullptr, L"Controle da taxa", nullptr, L"cbr vbr rate control", [] { HelpSec(PG_CONF, 7); }},
	{nullptr, L"Quadro-chave", nullptr, L"keyframe gop", [] { HelpSec(PG_CONF, 7); }},
	{nullptr, L"Formato do vídeo", nullptr, L"codec h264 hevc av1 mp4 mkv", [] { HelpSec(PG_CONF, 2); }},
	{nullptr, L"Tentar reconectar", nullptr, L"internet caiu queda reconnect", [] { HelpSec(PG_CONF, 7); }},
};
enum { GLOSS_N = sizeof GLOSS / sizeof *GLOSS };
static const wchar_t *GlossSay(int i) { if (Novo() && !wcscmp(GLOSS[i].name, L"Versão vertical")) return L"A mesma live em pé, para TikTok, Shorts e Reels. Na prévia, escolha Ambos para ver e arrumar as duas."; if (GLOSS[i].say) return GLOSS[i].say; const int k = HelpOf(GLOSS[i].name); return k < 0 ? L"" : AJUDA[k].say; }
// Minúsculas e sem acento: "microfóne" acha "Microfone".
static std::wstring Naked(const std::wstring &t)
{
	std::wstring o;
	for (wchar_t c : t) {
		c = (wchar_t)towlower(c);
		static const wchar_t *A = L"áàâãäåéèêëíìîïóòôõöúùûüçñýěšžřčťďňůąćęłńśźżğışțăîşţőű", *B = L"aaaaaaeeeeiiiiooooouuuucnyeszrctdnuacelnszzgistaistou";
		if (const wchar_t *p = wcschr(A, c)) if (c && p - A < (int)wcslen(B)) c = B[p - A];
		o += iswalnum(c) || c > 0x2E7F ? c : L' ';
	}
	return L" " + o + L" ";
}
// 0 não achou; quanto maior, mais perto do que a pessoa quer.
static int GlossHit(int i, const std::vector<std::wstring> &q)
{
	static std::vector<std::wstring> nm, all;
	static std::wstring of;
	if (of != cfg.lang || nm.size() != GLOSS_N) {
		of = cfg.lang;
		nm.clear(); all.clear();
		for (auto &g : GLOSS) {
			const int k = (int)nm.size();
			nm.push_back(Naked(Tr(g.name)));
			all.push_back(nm.back() + Naked(Tr(GlossSay(k))) + Naked(g.name) + Naked(g.keys));
		}
	}
	int s = 0;
	for (auto &w : q) {
		if (nm[i].find(L" " + w) != std::wstring::npos) s += 100;
		else if (Naked(GLOSS[i].keys).find(L" " + w) != std::wstring::npos) s += 40;
		else if (all[i].find(L" " + w) != std::wstring::npos) s += 12;
		else if (w.size() > 2 && all[i].find(w) != std::wstring::npos) s += 4;
		else return 0;
	}
	return s;
}
static std::vector<int> GlossFind(const std::wstring &text)
{
	std::vector<std::wstring> q;
	std::wistringstream in(Naked(text));
	static const wchar_t *VAZIAS[] = {L"o", L"a", L"os", L"as", L"de", L"do", L"da", L"no", L"na", L"em", L"um", L"uma", L"para", L"pra", L"como", L"que", L"eu", L"meu", L"minha", L"e", L"the", L"how", L"to", L"my"};
	std::vector<std::wstring> every;
	for (std::wstring w; in >> w;) {
		every.push_back(w);
		if (std::none_of(std::begin(VAZIAS), std::end(VAZIAS), [&](const wchar_t *v) { return w == v; })) q.push_back(w);
	}
	if (q.empty()) q = every;
	std::vector<std::pair<int, int>> v;
	for (int i = 0; i < GLOSS_N; i++) if (const int s = GlossHit(i, q)) v.push_back({-s, i});
	std::sort(v.begin(), v.end());
	std::vector<int> o;
	for (auto &p : v) o.push_back(p.second);
	return o;
}
static float GlossRow(int i, float x, float y, float w, bool paint)
{
	const Gloss &g = GLOSS[i];
	const std::wstring go = L"Abrir";
	const float bw = g.go ? max(76.f, TextW(Tr(L"Abrir"), 14, SEMI) + 34) : 0, tw = w - 32 - (g.go ? bw + 14 : 0), th = TextH(Tr(GlossSay(i)), tw, 14, REG), h = max(64.f, 14 + 22 + 4 + th + 16);
	if (!paint) return h;
	const RectF r(x, y, w, h);
	Fill(r, 16, M().block);
	Txt(g.name, RectF(x + 16, y + 13, tw, 22), 15, SEMI, M().text);
	Txt(GlossSay(i), RectF(x + 16, y + 38, tw, th + 6), 14, REG, M().soft, 0, true);
	if (g.go) Button(L"gls" + std::to_wstring(i), RectF(r.GetRight() - 14 - bw, y + (h - 38) / 2, bw, 38), go, 0, g.go);
	return h;
}
static void HelpPage(float x, float y, float w)
{
	EditAt(E_FIND, RectF(x, y, w - 56, 48));
	const std::wstring s = EditText(edits[E_FIND]);
	RoundIcon(L"glslimpa", RectF(x + w - 48, y, 48, 48), s.empty() ? L"\uE721" : L"\uE711", [] { SetWindowTextW(edits[E_FIND], L""); SetFocus(edits[E_FIND]); Redraw(); });
	y += 62;
	if (s.find_first_not_of(L" ") == std::wstring::npos) {
		// Sem busca: o passeio pelo app em cima e todos os assuntos, em grupos.
		const float bw = max(110.f, TextW(Tr(L"Começar"), 15, SEMI) + 40), th = TextH(Tr(L"Eu mostro cada parte do app em um minuto."), w - bw - 48, 14, REG), h = max(72.f, 40 + th + 14);
		Fill(RectF(x, y, w, h), 18, M().block);
		Txt(L"Passeio pelo app", RectF(x + 16, y + 13, w - bw - 48, 22), 16, SEMI, M().text);
		Txt(L"Eu mostro cada parte do app em um minuto.", RectF(x + 16, y + 37, w - bw - 48, th + 6), 14, REG, M().soft, 0, true);
		Button(L"glstour", RectF(x + w - 14 - bw, y + (h - 42) / 2, bw, 42), L"Começar", 1, TourStart);
		y += h + 22;
		for (int i = 0; i < GLOSS_N; i++) {
			if (GLOSS[i].group) { if (i) y += 14; Label(GLOSS[i].group, x + 4, y, w); y += 28; }
			y += GlossRow(i, x, y, w, true) + 8;
		}
		pageEnd = y;
		return;
	}
	const std::vector<int> v = GlossFind(s);
	if (v.empty()) {
		Txt(L"Não achei nada com essas palavras", RectF(x + 4, y + 4, w - 8, 24), 16, SEMI, M().text);
		const float th = TextH(Tr(L"Tente uma palavra só, como “som” ou “clipe”. Se a dúvida continuar, mande para a gente."), w - 8, 14, REG);
		Txt(L"Tente uma palavra só, como “som” ou “clipe”. Se a dúvida continuar, mande para a gente.", RectF(x + 4, y + 32, w - 8, th + 6), 14, REG, M().soft, 0, true);
		Button(L"glsfeed", RectF(x, y + 32 + th + 18, max(170.f, TextW(Tr(L"Mandar feedback"), 15, SEMI) + 44), 42), L"Mandar feedback", 0, Feedback);
		pageEnd = y + 32 + th + 70;
		return;
	}
	for (int i : v) y += GlossRow(i, x, y, w, true) + 8;
	pageEnd = y;
}
static void HelpGo()
{
	if (page == PG_CONF && confTab == 19 && !fxOn) { Go(PG_STUDIO); return; }
	SetWindowTextW(edits[E_FIND], L"");
	SendMessageW(edits[E_FIND], 0x1501, TRUE, (LPARAM)Tr(L"Buscar: microfone, clipe, chave…").c_str()); // a dica continua à vista com o cursor dentro
	HelpSec(PG_CONF, 19);
	UpdateWindow(wnd);
	ShowWindow(edits[E_FIND], SW_SHOWNA);
	SetFocus(edits[E_FIND]); // já dá para escrever a dúvida
}
// Me pague um café: quem fez, por que fez e o que cada café conserta.
static void CafePage(float x, float y, float w)
{
	auto text = [&](const wchar_t *t, float size, DWORD c, float gap) {
		const float h = TextH(Tr(t), w - 8, size, REG);
		Txt(t, RectF(x + 4, y, w - 8, h + 6), size, REG, c, 0, true);
		y += h + gap;
	};
	const DWORD tone = CafeTone() | 0xFF000000;
	Fill(RectF(x + 4, y + 2, 64, 64), 32, Fade(tone, .2f));
	Icon(L"\uE0FF", RectF(x + 4, y + 2, 64, 64), 30, DarkMode() ? tone : M().text);
	const float th = TextH(Tr(L"Este app é movido a café"), w - 88, 24, SEMI);
	Txt(L"Este app é movido a café", RectF(x + 84, y + max(0.f, (68 - th) / 2), w - 88, th + 8), 24, SEMI, M().text, 0, true);
	y += max(68.f, th) + 20;
	text(L"Oi! Aqui é Marlon Dias. Meu trabalho é desenhar telas. Minha folga é fazer live de jogos.", 15, M().text, 12);
	text(L"O Belero nasceu porque eu queria cortar um clipe rápido, na horizontal e na vertical. Era só um botão. Agora tem até fumacinha saindo da xícara.", 15, M().text, 12);
	text(L"Eu dou a ideia, o Claude programa e nós dois fingimos que foi fácil.", 15, M().text, 12);
	text(L"Ele é grátis, sem anúncio e sem pegadinha. Se já te ajudou numa live, um café me deixa feliz. E de olho aberto.", 15, M().text, 22);
	static const struct { const wchar_t *n, *t; } C[] = {
		{L"1 café", L"Conserto um bug. Com sorte, sem criar outro."},
		{L"2 cafés", L"Conserto o bug que o primeiro café criou."},
		{L"3 cafés", L"Mexo um botão dois pixels para o lado e chamo de versão nova."},
		{L"1 balde", L"Prometo que é só mais um ajuste e vou dormir. Às três da manhã, prometo de novo."}};
	Label(L"O que cada café faz", x + 4, y, w);
	y += 28;
	for (int i = 0; i < 4; i++) {
		const float a = 104, hh = TextH(Tr(C[i].t), w - a - 32, 15, REG), h = max(52.f, hh + 30);
		Fill(RectF(x, y, w, h), 16, M().block);
		Txt(C[i].n, RectF(x + 16, y, a - 8, h), 15, SEMI, M().text);
		Txt(C[i].t, RectF(x + 16 + a, y + (h - hh) / 2 - 1, w - a - 32, hh + 6), 15, REG, M().soft, 0, true);
		y += h + 8;
	}
	y += 14;
	const float bw = max(190.f, TextW(Tr(L"Pagar um café"), 15, SEMI) + 70);
	Button(L"cafepg", RectF(x, y, bw, 48), L"Pagar um café", 1, CoffeeWeb, L"\uE0FF");
	y += 66;
	text(L"Sem grana? Tranquilo, de verdade. Usar o Belero e contar para alguém já vale um café. E eu nem preciso lavar a xícara.", 14, M().soft, 10);
	pageEnd = y;
}
