// Overlays: escolher um tema animado, trocar as cores, as letras e o movimento, e pôr na live.
static const wchar_t *ARTK[] = {L"Moldura da webcam", L"Nome na tela", L"Redes sociais", L"Texto animado", L"Tela cheia", L"Fundo animado", L"Moldura da tela"};
static const wchar_t *ARTKS[] = {L"Moldura", L"Nome", L"Redes", L"Texto", L"Tela cheia", L"Fundo animado", L"Moldura da tela"};
struct ArtStyle { const wchar_t *name; unsigned a, b; const wchar_t *font; int in, loop; };
static const ArtStyle ARTE[ARTE_E] = {
	{L"Neon", 0xC0FF2C, 0x7A3CFF, L"Montserrat", 2, 0}, {L"Cometa", 0x22E0FF, 0xFF2BD6, L"Bahnschrift", 6, 0}, {L"Degradê", 0xFF7A18, 0xAF2BFF, L"Montserrat", 3, 1},
	{L"Raio", 0x5CC8FF, 0x8A5CFF, L"Impact", 7, 0}, {L"Falha", 0x00F0FF, 0xFF1E56, L"Arial Black", 1, 0}, {L"Fogo", 0xFFC02E, 0xFF3B1F, L"Impact", 2, 0},
	{L"Pixels", 0xFFD23F, 0xFF4FA0, L"Consolas", 1, 0}, {L"Tático", 0x39FF9C, 0x19B8FF, L"Bahnschrift", 6, 0}, {L"Ondas", 0x2BE3FF, 0x2B5BFF, L"Segoe Print", 2, 1},
	{L"Estrelas", 0xFFE27A, 0xFF8AD8, L"Segoe Script", 4, 4},
	// Os com corpo, desenhados por inteiro.
	{L"Aurora", 0x5EF0C8, 0x7B5CFF, L"Montserrat", 7, 0}, {L"Vidro", 0x9FC5FF, 0xFFB3E6, L"Google Sans", 2, 0}, {L"Cromo", 0xCFDCF5, 0x4E6BA8, L"Montserrat", 4, 0},
	{L"Holográfico", 0x7DEBFF, 0xFF8FE8, L"Montserrat", 3, 0}, {L"Arena", 0xFF3448, 0xFFC23B, L"Arial Black", 6, 0}, {L"Cyber", 0xF5EC2A, 0x00E0FF, L"Bahnschrift", 1, 0},
	{L"Gibi", 0xFFD21F, 0xFF3D7F, L"Arial Black", 4, 3}, {L"Líquido", 0xFF7A3D, 0xF0278C, L"Montserrat", 4, 1}, {L"Fino", 0xF1D49A, 0xFFFFFF, L"Georgia", 7, 0},
	{L"Pulso", 0x37F59B, 0x2C8CFF, L"Montserrat", 2, 2}};
static const int ARTORD[ARTE_E] = {11, 10, 14, 12, 16, 17, 15, 13, 19, 18, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9}; // a ordem na tela; o número salvo não muda
static std::vector<std::wstring> ArtNames() { std::vector<std::wstring> o; for (int i : ARTORD) o.push_back(ARTE[i].name); return o; }
static int ArtPos(int e) { for (int i = 0; i < ARTE_E; i++) if (ARTORD[i] == e) return i; return 0; }
static const wchar_t *ARTIN[ARTE_IN] = {L"Sem entrada", L"Digitando", L"Subindo", L"Caindo", L"Crescendo", L"Girando", L"Deslizando", L"Desembaçando"};
static const wchar_t *ARTLO[ARTE_LOOP] = {L"Parado", L"Em onda", L"Pulsando", L"Balançando", L"Flutuando", L"Piscando"};
static const wchar_t *ARTPH[] = {L"Já vai começar", L"Volto já", L"Valeu por assistir"};
static const unsigned ARTDUO[][2] = {{0xC0FF2C, 0x7A3CFF}, {0x22E0FF, 0xFF2BD6}, {0xFF7A18, 0xAF2BFF}, {0xFF3B5C, 0xFFB02E}, {0x39FF9C, 0x19B8FF}, {0xFFFFFF, 0x8C93A6}, {0xFF8AD8, 0x8A5CFF}};
static const int ARTNET[] = {P_TWITCH, P_YOUTUBE, P_KICK, P_TIKTOK, P_INSTA, REDE_DISCORD, P_X, P_FACE, P_KWAI, P_LINKED, REDE_SITE};
static const int ARTAGAIN[] = {0, 20, 60, 180, 600}, ARTMIN[] = {0, 1, 3, 5, 10, 15, 30};
static const int NAME_ART = 5600; // naming: +0 o texto, +1 o de baixo, +2 a cor, de +10 em diante cada rede
static int arK = -1, arE = -1, arDot, arPh; // -1 em arK é o pacote; arE é o overlay aberto para editar
static bool arFree = false, arFonts, arHue; // arFree: a pessoa escolheu as cores, em vez das de cada tema
static Arte arBase, arNow;
static bool arReady;
static double arSeen;
static RectF arBox; // onde estão as animações, em pixels da janela
static float arMid;  // onde o meio da prévia fica parado
static const wchar_t *NetName(int id) { return id == REDE_DISCORD ? L"Discord" : id == REDE_SITE ? L"Site" : id >= 0 && id < P_COUNT ? PLAT[id] : L"Site"; }
static void ArtKeep() { cfg.arte = std::to_wstring(arFree) + L"~" + ArteTexto(arBase); }
static void ArtLoad()
{
	if (arReady) return;
	arReady = true;
	if (const size_t p = cfg.arte.find(L'~'); p != cfg.arte.npos) { arFree = cfg.arte[0] == L'1'; arBase = ArteLe(cfg.arte.substr(p + 1)); return; }
	arBase.text = !cfg.me.empty() ? cfg.me : !cfg.channel.empty() ? cfg.channel : Tr(L"Seu nome");
	arBase.sub = Tr(L"Ao vivo agora");
	std::wstring me = cfg.channel;
	for (auto &c : me) if (c == L'@' || c == L',' || c == L' ') c = L'_';
	if (me.empty()) me = L"seunome";
	arBase.net = {{P_TWITCH, L"@" + me}, {P_INSTA, L"@" + me}, {P_YOUTUBE, L"@" + me}};
}
// Um overlay novo: o tema dá as cores, a letra e o movimento; o nome e as redes são os últimos que a pessoa usou.
static Arte ArtMake(int k, int e)
{
	ArtLoad();
	Arte a = arBase;
	a.k = k; a.e = e;
	if (!arFree) { a.c[0] = ARTE[e].a; a.c[1] = ARTE[e].b; a.c[2] = 0xFFFFFF; }
	a.font = ARTE[e].font; a.in = ARTE[e].in; a.loop = k == AK_REDES || k == AK_NOME ? 0 : ARTE[e].loop;
	a.bold = 1; a.plate = 1; a.again = 0; a.vel = a.glow = 50; a.thick = 40; a.mins = 0;
	if (k == AK_TELA) { a.text = Tr(ARTPH[arPh]); a.sub = arBase.text; a.mins = arPh ? 0 : 5; }
	if (k == AK_TEXTO) a.sub.clear();
	if (k >= AK_FUNDO) { a.text.clear(); a.sub.clear(); a.net.clear(); a.loop = 0; }
	if (k == AK_FUNDO) a.vel = 30; // atrás de tudo, sem chamar atenção
	return a;
}
static void ArtGo(int e)
{
	ArtLoad();
	StartFade();
	arE = e;
	arHue = arFonts = false;
	arDot = 0;
	if (const Item *t = ItemOf(e)) { arNow = ArteLe(t->data); arK = arNow.k; }
	confOff = 0;
	confTab = 18;
	if (page != PG_CONF) Go(PG_CONF);
	Redraw();
}
static bool ArtHere(const Item &t) { return t.type == IT_ART && (t.on || !t.out); }
static int ArtFind(int k) { for (auto &t : cfg.items) if (ArtHere(t) && t.data.size() > 2 && t.data[2] == L'0' + k) return t.id; return -1; }
// Um lugar livre: num canto que não fique em cima da webcam nem de outro overlay.
static void ArtPlace(int e, int k)
{
	for (int v = 0; v < 2; v++) {
		const float W = (float)CW_[v], H = (float)CH_[v], m = W * .025f;
		float x, y, w, h;
		if (!ElRect(e, v, x, y, w, h) || h < 1) continue;
		const float nh = H * (v ? .085f : k == AK_TEXTO ? .17f : k == AK_NOME ? .19f : .15f), nw = min(W * .9f, w / h * nh), hh = nw * h / w;
		float bx = m, by = H - m - hh;
		// Em pé, o lugar logo acima da webcam vem antes do topo.
		float ca, cb, cc, cd;
		const bool cam = v && ElSeen(0) && ElRect(0, v, ca, cb, cc, cd) && cd < H * .5f && cb > H * .3f;
		for (int i = 0; i < 8; i++) {
			if ((i == 2 || i == 3) && !cam) continue;
			const float px = i % 2 ? W - m - nw : m, py = i < 2 ? H - m - hh : i < 4 ? cb - W * .05f - hh : i < 6 ? m : (H - hh) / 2;
			bool ok = true;
			for (int o : cfg.z) {
				float a, b, c, d;
				const Item *t = ItemOf(o);
				if (o == e || (o && !(t && t->type == IT_ART)) || !ElSeen(o) || ElStuck(o) || !ElRect(o, v, a, b, c, d) || c > W * .8f) continue;
				const float g = o ? 0 : W * .02f; // a webcam pode ter moldura
				if (px < a + c + g && a - g < px + nw && py < b + d + g && b - g < py + hh) ok = false;
			}
			if (ok) { bx = px; by = py; break; }
		}
		ElPlaceOne(e, v, bx, by, hh);
	}
}
// Põe na cena aberta. A tela cheia ganha uma cena só dela, para não cobrir a live de surpresa.
static int ArtPut(const Arte &a)
{
	const std::wstring data = ArteTexto(a);
	if (a.k != AK_TEXTO && a.k != AK_TELA) if (const int was = ArtFind(a.k); was >= 0) { if (Item *t = ItemOf(was)) t->on = true; ItemSet(was, data); return was; } // o que estava escondido volta
	if (a.k == AK_TELA) {
		for (auto &t : cfg.items) if (t.type == IT_ART && t.data.size() > 2 && t.data[2] == L'4' && ArteLe(t.data).text == a.text) { ItemSet(t.id, data); return t.id; }
		if (cfg.mine.size() >= 6) { Say(L"Dá para ter até seis cenas suas. Remova uma para criar outra.", true); return -1; }
	}
	PadsInit();
	itemAway = a.k == AK_TELA;
	const int e = ItemAdd(IT_ART, a.k == AK_TELA ? a.text : Tr(ARTK[a.k]), data);
	itemAway = false;
	if (e < 0) { Say(L"Não deu para adicionar. Veja o log.txt.", true); return -1; }
	if (a.k != AK_TELA) { if (a.k != AK_MOLDURA && a.k < AK_FUNDO) ArtPlace(e, a.k); return e; }
	// A cena nova leva só ela. As outras peças voltam a ficar como estavam.
	std::vector<std::pair<bool, bool>> was;
	for (auto &t : cfg.items) { was.push_back({t.on, t.out}); if (!ItSound(t.type)) { t.on = t.id == e; t.out = t.id != e; } }
	MyScene m = SceneNow();
	for (size_t i = 0; i < was.size(); i++) { cfg.items[i].on = was[i].first; cfg.items[i].out = was[i].second; }
	m.name = a.text.substr(0, 40);
	for (wchar_t &c : m.name) if (c == L'\n' || c == L';') c = L' ';
	cfg.mine.push_back(m);
	return e;
}
static void ArtAdd(int e)
{
	if (arK < 0) {
		const int have = arPh;
		arPh = 0;
		int n = 0;
		for (int k : {AK_MOLDURA, AK_NOME, AK_REDES, AK_TELA}) n += ArtPut(ArtMake(k, e)) >= 0;
		arPh = have;
		ApplyScene();
		SaveCfg();
		if (n == 4) { Go(PG_STUDIO); Done(L"Pacote aplicado. Clique em cada peça para mudar."); }
		Redraw();
		return;
	}
	const int id = ArtPut(ArtMake(arK, e));
	if (id < 0) return;
	ApplyScene();
	SaveCfg();
	Done(arK == AK_TELA ? L"Criei uma cena com ela. Escolha essa cena na hora de mostrar." : arK == AK_MOLDURA && !CamShown() ? L"Moldura pronta. Ela aparece junto com a webcam." : L"Entrou na live. Mude o que quiser aqui.");
	ArtGo(id);
}
// Mostra na cena aberta e leva para a prévia: o resultado fica à vista.
static void ArtApply()
{
	Item *t = ItemOf(arE);
	if (!t) return;
	if (naming >= NAME_ART && naming < NAME_ART + 50) SetFocus(wnd);
	ArtKeep();
	const int k = arNow.k;
	if (k != AK_TELA) { t->on = true; t->out = false; }
	ApplyScene();
	SaveCfg();
	arE = -1;
	Go(PG_STUDIO);
	Done(k == AK_TELA ? L"Pronta na cena dela. Escolha essa cena na hora de mostrar." : k == AK_MOLDURA && !CamShown() ? L"Moldura pronta. Ela aparece junto com a webcam." : L"Overlay aplicado na cena.");
}
// Troca o tema de um overlay que já existe. Cor que a pessoa escolheu continua.
static void ArtStyleSet(int id, int e)
{
	const Item *t = ItemOf(id);
	if (!t) return;
	ArtLoad();
	Arte a = ArteLe(t->data);
	if (!arFree && a.c[0] == (unsigned)ARTE[a.e].a && a.c[1] == (unsigned)ARTE[a.e].b) { a.c[0] = ARTE[e].a; a.c[1] = ARTE[e].b; }
	if (a.font == ARTE[a.e].font) a.font = ARTE[e].font;
	a.e = e;
	ItemSet(id, ArteTexto(a));
	SaveCfg();
	Redraw();
}
static void ArtMenuItem(MenuB &b, int e)
{
	const int s = b.sub(L"Tema");
	for (int i : ARTORD) b.live(s, ARTE[i].name, [e, i] { ArtStyleSet(e, i); }, [e, i] { const Item *t = ItemOf(e); return t && ArteLe(t->data).e == i; });
}
// No botão direito da webcam: a moldura, uma embaixo da outra para experimentar, e as outras peças.
static void ArtMenuCam(MenuB &b)
{
	auto here = [](int k) { const Item *t = ItemOf(ArtFind(k)); return t && t->on ? t : nullptr; };
	const int s = b.sub(L"Overlays");
	b.live(s, L"Sem moldura", [] { for (auto &t : cfg.items) if (ArtHere(t) && t.data.compare(0, 4, L"k=0|") == 0) t.on = false; ApplyScene(); SaveCfg(); Redraw(); }, [here] { return !here(AK_MOLDURA); });
	for (int i : ARTORD) b.live(s, ARTE[i].name, [i] {
		if (const int id = ArtFind(AK_MOLDURA); id >= 0) { if (Item *t = ItemOf(id)) t->on = true; ArtStyleSet(id, i); }
		else ArtPut(ArtMake(AK_MOLDURA, i));
		ApplyScene();
		SaveCfg();
		Redraw();
	}, [here, i] { const Item *t = here(AK_MOLDURA); return t && ArteLe(t->data).e == i; });
	b.line(s);
	for (int k : {AK_NOME, AK_REDES}) b.live(s, ARTK[k], [k] {
		const Item *m = ItemOf(ArtFind(AK_MOLDURA));
		if (Item *t = ItemOf(ArtFind(k))) t->on = !t->on;
		else ArtPut(ArtMake(k, m ? ArteLe(m->data).e : ARTORD[0]));
		ApplyScene();
		SaveCfg();
		Redraw();
	}, [here, k] { return here(k) != nullptr; });
	b.add(s, L"Mais overlays", [] { arK = AK_MOLDURA; ArtGo(-1); });
}
static void ArtSave(bool keep = true) // o que mudou no editor vai para a live na hora
{
	if (!ItemOf(arE)) return;
	ItemSet(arE, ArteTexto(arNow));
	if (arNow.k == AK_NOME) { arBase.text = arNow.text; arBase.sub = arNow.sub; }
	if (arNow.k == AK_REDES || arNow.k == AK_TELA) arBase.net = arNow.net;
	ArtKeep();
	if (keep) SaveCfg();
	Redraw();
}
static int arWho; // de quem são as cores que estão mudando: 0 as da pessoa, 1 o overlay aberto, 2 as transições
static Arte trNow;
static Arte &ArtWho() { return arWho == 2 ? trNow : arWho ? arNow : arBase; }
static unsigned &ArtColor() { return ArtWho().c[arDot]; }
static void TransKeep(bool show = true)
{
	cfg.transArte = ArteTexto(trNow);
	if (show) { SceneFade(); SaveCfg(); }
	Redraw();
}
static void TransLoad()
{
	if (!cfg.transArte.empty()) { trNow = ArteLe(cfg.transArte); return; }
	ArtLoad();
	trNow = arBase;
	trNow.k = AK_TEXTO; trNow.e = 0; trNow.sub.clear(); trNow.net.clear();
	trNow.font = L"Montserrat"; trNow.in = 3; trNow.loop = 0; trNow.glow = 50; trNow.vel = 60;
	cfg.transArte = ArteTexto(trNow);
}
static unsigned TransCor(int i) { if (cfg.transArte.empty()) TransLoad(); static std::wstring of; static Arte a; if (of != cfg.transArte) { of = cfg.transArte; a = ArteLe(of); } return i < 0 ? 0 : a.c[i]; }
static std::wstring TransText() { if (cfg.transArte.empty()) TransLoad(); static std::wstring of; static Arte a; if (of != cfg.transArte) { of = cfg.transArte; a = ArteLe(of); } return a.text; }
// As com tema pedem mais tempo para dar para ver. Voltando para uma simples, o tempo de antes volta.
static void TransSet(int i)
{
	static int was, put;
	const int need = i == TROCA_NOME ? 1800 : i >= TROCA_TEMA ? 900 : 0;
	if (i >= TROCA_TEMA && cfg.transArte.empty()) TransLoad();
	if (need > cfg.transMs) { if (!was) was = cfg.transMs; cfg.transMs = put = need; }
	else if (!need && was && cfg.transMs == put) { cfg.transMs = was; was = 0; }
	cfg.trans = i;
}
static void ArtColored(unsigned c, bool keep)
{
	ArtColor() = arDye = c;
	if (arWho == 2) { TransKeep(keep); return; }
	if (arWho) { ArtSave(keep); return; }
	arFree = true;
	ArtKeep();
	if (keep) SaveCfg();
	Redraw();
}
static void ArtDyed() { grabNew = false; ArtColored(arDye, false); }
static void ArtNamed(int i, std::wstring t)
{
	naming = -1;
	SetFocus(wnd);
	i -= NAME_ART;
	if (i == 2) {
		std::wstring h;
		for (wchar_t c : t) if (c != L'#' && !iswspace(c)) h += c;
		if (h.size() == 3) h = {h[0], h[0], h[1], h[1], h[2], h[2]};
		if (h.size() != 6 || h.find_first_not_of(L"0123456789abcdefABCDEF") != h.npos) { Say(L"Escreva a cor assim: #C0FF2C", true); return; }
		hueWas = 0xFFFFFFFF;
		ArtColored((unsigned)wcstoul(h.c_str(), nullptr, 16), true);
		return;
	}
	if (i == 3) { for (wchar_t &c : t) if (c < 32 || c == L'|') c = L' '; if (!t.empty()) trNow.text = t.substr(0, 40); TransKeep(); return; }
	if (arE < 0) { Redraw(); return; }
	for (wchar_t &c : t) if (c == L'|') c = L'\n'; else if (c < 32) c = L' ';
	if (i == 0) arNow.text = t.substr(0, 120);
	if (i == 1) arNow.sub = t.substr(0, 120);
	if (i >= 10 && i - 10 < (int)arNow.net.size()) {
		if (t.empty()) arNow.net.erase(arNow.net.begin() + i - 10);
		else arNow.net[i - 10].second = t.substr(0, 60);
	}
	ArtSave();
}
static void ArtTick() // chegou um quadro novo das animações
{
	if (Now() - arSeen > 1500) { ArteMinis({}, wnd, WM_ARTE); return; }
	if (hostOn || arBox.Width < 1) { ArteSolta(); return; }
	const RECT q{(int)arBox.X - 1, (int)arBox.Y - 1, (int)arBox.GetRight() + 2, (int)arBox.GetBottom() + 2};
	InvalidateRect(wnd, &q, FALSE);
}
// Onde um pedaço da página cai na janela, em pixels.
static RectF ArtPix(RectF r)
{
	const float s = hostOn ? hostS : 1;
	if (hostOn) r = RectF(hostX + r.X * s, hostY + r.Y * s, r.Width * s, r.Height * s);
	return RectF((float)Px(r.X), (float)Px(r.Y), (float)max(2, Px(r.Width)), (float)max(2, Px(r.Height)));
}
static std::vector<ArteCard> arCards;
static std::vector<RectF> arCardR;
static void ArtCard(const Arte &a, RectF r) // guarda um cartão animado para desenhar depois
{
	const RectF p = ArtPix(r);
	arCards.push_back({ArteTexto(a), (int)p.Width, (int)p.Height, true});
	arCardR.push_back(r);
	RectF u;
	if (arCards.size() == 1) arBox = p; else { RectF::Union(u, arBox, p); arBox = u; }
}
static void ArtShow(RectF view)
{
	const RectF seen = ArtPix(view);
	for (size_t i = 0; i < arCards.size(); i++) arCards[i].on = ArtPix(arCardR[i]).IntersectsWith(seen);
	ArteMinis(arCards, wnd, WM_ARTE);
	for (size_t i = 0; i < arCards.size(); i++) if (!Skip(arCardR[i])) {
		if (arCards[i].data[2] != L'4' && arCards[i].data[2] != L'5') { ArtePinta(G, (int)i, arCardR[i]); continue; }
		// A tela cheia ganha os cantos redondos do cartão: a sobra é pintada por cima com a cor do painel.
		ArtePinta(G, (int)i, arCardR[i]);
		GraphicsPath p(FillModeAlternate);
		RectF o = arCardR[i];
		o.Inflate(1, 1);
		p.AddRectangle(o);
		RoundPath(p, arCardR[i], 14);
		SolidBrush b(Color(M().panel | 0xFF000000));
		G->FillPath(&b, &p);
	}
	ArteSolta();
	arBox.Intersect(ArtPix(view));
	arSeen = Now();
}
// O fundo dos cartões: escuro, com um pouco das cores do tema, para o brilho aparecer.
static void ArtBack(RectF r, float rad, unsigned a, unsigned b)
{
	Fill(r, rad, 0xFF0B0C10);
	if (Skip(r)) return;
	GraphicsPath p;
	RoundPath(p, r, rad);
	LinearGradientBrush g(RectF(r.X - 1, r.Y - 1, r.Width + 2, r.Height + 2), Color(56, a >> 16 & 255, a >> 8 & 255, a & 255), Color(56, b >> 16 & 255, b >> 8 & 255, b & 255), 35.f);
	G->FillPath(&g, &p);
}
static void ArtFrameFit(int shapeW, int shapeH, RectF r, RectF &o) // a moldura inteira, com a folga, dentro do cartão
{
	const float f = ArteFolga(), asp = shapeW / (float)max(1, shapeH), kw = asp >= 1 ? asp + 2 * f : 1 + 2 * f, kh = asp >= 1 ? 1 + 2 * f : 1 / asp + 2 * f, k = min(r.Width / kw, r.Height / kh);
	o = RectF(r.X + (r.Width - kw * k) / 2, r.Y + (r.Height - kh * k) / 2, kw * k, kh * k);
}
static void ArtFace(RectF r) // alguém no lugar da webcam
{
	RectF q = r;
	const float m = min(r.Width, r.Height) * ArteFolga() / (1 + 2 * ArteFolga());
	q.Inflate(-m, -m);
	if (Skip(q)) return;
	Region was;
	G->GetClip(&was);
	GraphicsPath p;
	ShapePath(p, q, cfg.shape);
	SolidBrush b(Color(255, 38, 41, 50)), s(Color(255, 86, 92, 108));
	G->FillPath(&b, &p);
	G->SetClip(&p, CombineModeIntersect);
	const float d = q.Height * .36f, cx = q.X + q.Width / 2;
	G->FillEllipse(&s, cx - d / 2, q.Y + q.Height * .2f, d, d);
	G->FillEllipse(&s, cx - d * .95f, q.Y + q.Height * .64f, d * 1.9f, d * 1.9f);
	G->SetClip(&was);
}
static void ArtDraw(const Arte &a, RectF r)
{
	if (a.k != AK_MOLDURA) { ArtCard(a, r); return; }
	float x, y, w = 16, h = 9;
	if (!ElRect(0, 0, x, y, w, h) || w < 2 || h < 2 || w > CW_[0] * .95f) { w = 16; h = 9; if (cfg.shape == SHAPE_ROUND || cfg.shape == SHAPE_HEX) w = 9; }
	ArteQuadro(w / h);
	RectF o;
	ArtFrameFit((int)(w * 100), (int)(h * 100), r, o);
	ArtFace(o);
	ArtCard(a, o);
}
// Botões pequenos lado a lado, que descem para outra linha quando não cabem.
static void ArtChips(const std::wstring &id0, float x, float &y, float w, const std::vector<std::wstring> &o, int sel, std::function<void(int)> fn, bool raw = false)
{
	float at = x;
	for (int i = 0; i < (int)o.size(); i++) {
		rawText = raw;
		const float cw = min(w, TextW(o[i], 13, SEMI) + 30);
		if (at > x && at + cw > x + w) { at = x; y += 42; }
		const RectF r(at, y, cw, 36);
		const std::wstring id = id0 + std::to_wstring(i);
		Fill(r, 18, i == sel ? SelBg() : M().raised);
		if (i != sel) Hover(id, r, 18);
		Txt(o[i], RectF(r.X + 8, r.Y, r.Width - 16, r.Height), 13, SEMI, i == sel ? SelFg() : M().text, 1);
		rawText = false;
		Ring(id, r, 18);
		Add(id, r, [fn, i] { fn(i); });
		at += cw + 6;
	}
	y += 42;
}
static void ArtDot2(RectF r, unsigned a, unsigned b)
{
	if (Skip(r)) return;
	SolidBrush p(Color(0xFF000000 | a)), q(Color(0xFF000000 | b));
	G->FillPie(&p, r, 135, 180);
	G->FillPie(&q, r, 315, 180);
	Stroke(r, r.Width / 2, M().border, 1);
}
// As cores: as bolinhas de cada parte, cores prontas e o quadro para escolher qualquer uma.
static void ArtColors(float x, float &y, float w, int dots, int who)
{
	const Arte &of = who == 2 ? trNow : who ? arNow : arBase;
	static int last = -1; // o quadro aberto numa página não aparece na outra
	if (last != who && !hostOn) { last = who; arHue = false; if (naming == NAME_ART + 2) naming = -1; }
	static const wchar_t *N[] = {L"Cor principal", L"Segunda cor", L"Cor das letras"};
	std::vector<std::wstring> o(N, N + dots);
	float at = x;
	for (int i = 0; i < dots; i++) {
		const unsigned c = of.c[i];
		const std::wstring id = L"arcor" + std::to_wstring(i);
		const float cw = TextW(N[i], 13, SEMI) + 56;
		if (at > x && at + cw > x + w) { at = x; y += 46; }
		const RectF r(at, y, cw, 40);
		const bool on = arHue && arDot == i;
		Fill(r, 20, on ? SelBg() : M().raised);
		if (!on) Hover(id, r, 20);
		Fill(RectF(r.X + 8, r.Y + 8, 24, 24), 12, 0xFF000000 | c);
		Stroke(RectF(r.X + 8, r.Y + 8, 24, 24), 12, M().border, 1);
		Txt(N[i], RectF(r.X + 40, r.Y, r.Width - 48, r.Height), 13, SEMI, on ? SelFg() : M().text);
		Ring(id, r, 20);
		Add(id, r, [i, on, who] { arWho = who; if (naming == NAME_ART + 2) naming = -1; arHue = !on; arDot = i; arDye = ArtColor(); hueWas = 0xFFFFFFFF; Redraw(); });
		at += cw + 6;
	}
	y += 50;
	if (!arHue || arDot >= dots || arWho != who) return;
	static const unsigned C[] = {0xFFFFFF, 0x0B0B0C, 0xC0FF2C, 0x39FF9C, 0x22E0FF, 0x2B7BFF, 0x7A3CFF, 0xFF2BD6, 0xFF3B5C, 0xFF7A18, 0xFFD23F};
	const float d = 30, gap = min(10.f, (w - 11 * d) / 10);
	const unsigned now = ArtColor();
	for (int i = 0; i < 11; i++) {
		const float s = gap < 3 ? 42 : d + gap;
		const int per = gap < 3 ? 6 : 11;
		const RectF r(x + (i % per) * s, y + (i / per) * 40, d, d);
		const std::wstring id = L"arsw" + std::to_wstring(i);
		Fill(r, 15, 0xFF000000 | C[i]);
		Stroke(r, 15, M().border, 1);
		if (now == C[i]) { RectF q = r; q.Inflate(3, 3); Stroke(q, 18, M().text, 2); }
		Ring(id, r, 15);
		Add(id, r, [c = C[i]] { hueWas = 0xFFFFFFFF; ArtColored(c, true); });
	}
	y += gap < 3 ? 84 : 44;
	if (dragId.empty()) arDye = now;
	hueOf = &arDye;
	HueBox(x, y, min(360.f, w - 46), 120);
	y += 134;
	const RectF r(x, y, 130, 42);
	if (naming == NAME_ART + 2) EditAt(E_NAME, r);
	else {
		wchar_t hex[16];
		swprintf_s(hex, L"#%06X", now);
		Fill(r, 12, M().raised);
		Hover(L"arhex", r, 12);
		Fill(RectF(r.X + 10, r.Y + 10, 22, 22), 11, 0xFF000000 | now);
		Txt(hex, RectF(r.X + 42, r.Y, r.Width - 48, 42), 14, SEMI, M().text);
		Ring(L"arhex", r, 12);
		Add(L"arhex", r, [t = std::wstring(hex)] { NameStart(NAME_ART + 2, t); });
	}
	y += 54;
}
static void ArtField(const wchar_t *id, int n, const std::wstring &val, const wchar_t *hint, RectF r)
{
	if (naming == NAME_ART + n) { EditAt(E_NAME, r); return; }
	Fill(r, 12, M().raised);
	Hover(id, r, 12);
	std::wstring s = val;
	for (wchar_t &c : s) if (c == L'\n') c = L'|';
	rawText = !s.empty();
	Txt(s.empty() ? std::wstring(hint) : s, RectF(r.X + 14, r.Y, r.Width - 46, r.Height), 15, REG, s.empty() ? M().soft : M().text);
	rawText = false;
	Icon(L"\uE70F", RectF(r.GetRight() - 34, r.Y, 20, r.Height), 13, M().soft);
	Ring(id, r, 12);
	Add(id, r, [n, s] { NameStart(NAME_ART + n, s); });
}
// As letras do computador da pessoa. As primeiras são as que mais combinam com live.
static const std::vector<std::wstring> &ArtFontList()
{
	static std::vector<std::wstring> v;
	if (!v.empty()) return v;
	std::set<std::wstring> all;
#ifdef _WIN32
	InstalledFontCollection in;
	std::vector<FontFamily> f(max(1, in.GetFamilyCount()));
	int n = 0;
	in.GetFamilies((INT)f.size(), f.data(), &n);
	for (int i = 0; i < n; i++) {
		wchar_t s[LF_FACESIZE] = {};
		f[i].GetFamilyName(s);
		std::wstring q = s;
		bool sign = q.empty() || q[0] == L'@';
		for (const wchar_t *b : {L"Webdings", L"Wingdings", L"Marlett", L"MDL2", L"Fluent Icons", L"Symbol", L"HoloLens", L"Emoji", L"MT Extra", L"Fyw ", L"Belero Icones", L"Bookshelf"}) sign |= q.find(b) != q.npos;
		if (!sign && (f[i].IsStyleAvailable(FontStyleRegular) || f[i].IsStyleAvailable(FontStyleBold))) all.insert(q);
	}
#endif
	v = {L"Montserrat", L"Google Sans"};
	for (const wchar_t *q : {L"Impact", L"Bahnschrift", L"Arial Black", L"Segoe Script", L"Ink Free", L"Segoe Print", L"Gabriola", L"Consolas", L"Comic Sans MS", L"Georgia", L"Cascadia Code", L"Trebuchet MS", L"Courier New", L"Franklin Gothic Medium", L"Palatino Linotype", L"Sitka Text"})
		if (all.count(q)) { v.push_back(q); all.erase(q); }
	all.erase(L"Montserrat"); all.erase(L"Google Sans");
	v.insert(v.end(), all.begin(), all.end());
	return v;
}
static void ArtFonts(float x, float &y, float w, const std::wstring &now, std::function<void(const std::wstring &)> set)
{
	const auto &f = ArtFontList();
	const int cols = w > 420 ? 3 : 2, few = cols * 4;
	int n = arFonts ? (int)f.size() : min((int)f.size(), few);
	if (!arFonts) for (int i = few; i < (int)f.size(); i++) if (f[i] == now) n = few + 1; // a escolhida lá de baixo entra na lista curta
	const float cw = (w - (cols - 1) * 8) / cols;
	for (int j = 0; j < n; j++) {
		const int i = !arFonts && j == few ? (int)(std::find(f.begin(), f.end(), now) - f.begin()) : j;
		const RectF r(x + (j % cols) * (cw + 8), y + (j / cols) * 54, cw, 46);
		if (Skip(r) && !hostOn) { Add(L"arfo" + std::to_wstring(i), r, [q = f[i], set] { set(q); }); continue; }
		const std::wstring id = L"arfo" + std::to_wstring(i);
		const bool on = now == f[i];
		Fill(r, 12, on ? SelBg() : M().raised);
		if (!on) Hover(id, r, 12);
		{
			// Cada nome escrito com a letra dele, diminuindo até caber.
			auto fam = ArteFamilia(f[i], true);
			const int st = fam->IsStyleAvailable(FontStyleRegular) ? FontStyleRegular : FontStyleBold;
			StringFormat sf(StringFormat::GenericTypographic());
			sf.SetAlignment(StringAlignmentCenter);
			sf.SetLineAlignment(StringAlignmentCenter);
			sf.SetFormatFlags(StringFormatFlagsNoWrap);
			float z = 18;
			RectF m;
			{ Font q(fam.get(), z, st, UnitPixel); G->MeasureString(f[i].c_str(), (INT)f[i].size(), &q, PointF(0, 0), &sf, &m); }
			if (m.Width > r.Width - 16) z = max(9.f, z * (r.Width - 16) / m.Width);
			Font q(fam.get(), z, st, UnitPixel);
			SolidBrush b(Color(on ? SelFg() : M().text));
			G->DrawString(f[i].c_str(), (INT)f[i].size(), &q, r, &sf, &b);
		}
		Ring(id, r, 12);
		Add(id, r, [q = f[i], set] { set(q); });
	}
	y += (n + cols - 1) / cols * 54;
	if ((int)f.size() > few) {
		Button(L"arfomais", RectF(x, y, w, 40), arFonts ? L"Mostrar menos letras" : L"Todas as letras do computador", 0, [] { arFonts = !arFonts; Redraw(); });
		y += 48;
	}
}
static void ArtHead(const wchar_t *t, float x, float &y, float w);
// Embaixo das transições com tema: as cores, o nome e o estilo dele.
static float TransTheme(float x, float y, float w)
{
	if (cfg.transArte.empty()) TransLoad();
	if (dragId.empty() && (naming < NAME_ART || naming >= NAME_ART + 50)) trNow = ArteLe(cfg.transArte);
	if (cfg.trans == TROCA_NOME) {
		ArtHead(L"Nome que aparece", x, y, w);
		ArtField(L"trnome", 3, trNow.text, L"Seu nome", RectF(x, y, min(w, 420.f), 44));
		y += 56;
	}
	ArtHead(L"Cores", x, y, w);
	ArtColors(x, y, w, cfg.trans == TROCA_NOME ? 3 : 2, 2);
	if (cfg.trans == TROCA_NOME) {
		ArtHead(L"Tema", x, y, w);
		ArtChips(L"trtema", x, y, w, ArtNames(), ArtPos(trNow.e), [](int i) { i = ARTORD[i]; trNow.e = i; trNow.font = ARTE[i].font; TransKeep(); });
		y += 14;
		ArtHead(L"Como entra", x, y, w);
		ArtChips(L"trin", x, y, w, std::vector<std::wstring>(ARTIN, ARTIN + ARTE_IN), trNow.in, [](int i) { trNow.in = i; TransKeep(); });
		y += 14;
		ArtHead(L"Letra", x, y, w);
		ArtFonts(x, y, w, trNow.font, [](const std::wstring &f) { trNow.font = f; TransKeep(); });
	}
	return y;
}
static void ArtHead(const wchar_t *t, float x, float &y, float w) { Label(t, x, y, w); y += 28; }
static void ArtEdit(float x, float &y, float w, float top, float high)
{
	const Item *t = ItemOf(arE);
	const bool side = !hostOn && w >= 680;
	const float lw = side ? roundf(w * .46f) : w;
	RoundIcon(L"arvolta", RectF(x, y, 40, 40), L"\uE72B", [] { ArtGo(-1); });
	Txt(ARTK[arNow.k], RectF(x + 52, y, lw - 52 - 96, 40), 18, SEMI, M().text);
	RoundIcon(L"arvede", RectF(x + lw - 88, y, 40, 40), L"\uE768", [] { ArteDeNovo(0); ArtSave(false); });
	RoundIcon(L"arapaga", RectF(x + lw - 40, y, 40, 40), L"\uE74D", [e = arE, out = t->out] { if (NvShut()) return; if (out) { ItemRemove(e); Say(L"Removido de todas as cenas."); } else ItemLeave(e); ArtGo(-1); });
	const float py = side ? max(y + 52, top) : y + 52, ph = side ? min(lw * .72f, high - 174) : min(w * .5f, 250.f);
	const RectF pr(x, py, lw, ph);
	ArtBack(pr, 16, arNow.c[0], arNow.c[1]);
	RectF in = pr;
	in.Inflate(-10, -10);
	if (arNow.k == AK_TELA || arNow.k == AK_FUNDO) { in = pr; const float k = min(pr.Width / 16, pr.Height / 9); in = RectF(pr.X + (pr.Width - 16 * k) / 2, pr.Y + (pr.Height - 9 * k) / 2, 16 * k, 9 * k); }
	ArtDraw(arNow, in);
	float yy = py + ph + 12;
	Button(L"araplica", RectF(x, yy, lw, 46), L"Aplicar", 1, ArtApply, L"\uE73E");
	yy += 54;
	int more = 0;
	for (auto &q : cfg.items) more += q.type == IT_ART && q.id != arE;
	if (more) Button(L"artodos", RectF(x, yy, lw, 42), L"Usar estas cores e letras em todos", 0, [] {
		int n = 0;
		for (auto &q : cfg.items) if (q.type == IT_ART && q.id != arE) {
			Arte a = ArteLe(q.data);
			a.e = arNow.e; a.font = arNow.font; a.bold = arNow.bold; a.glow = arNow.glow; a.vel = arNow.vel;
			for (int i = 0; i < 3; i++) a.c[i] = arNow.c[i];
			ItemSet(q.id, ArteTexto(a));
			n++;
		}
		for (int i = 0; i < 3; i++) arBase.c[i] = arNow.c[i];
		ArtKeep();
		SaveCfg();
		if (n) Done(L"Pronto, todos iguais.");
	});
	const float gx = side ? x + lw + 24 : x, gw = side ? w - lw - 24 : w;
	if (side) y += 4; else y = yy + (more ? 60 : 6);
	const int k = arNow.k;
	if (k == AK_NOME || k == AK_TEXTO || k == AK_TELA) {
		ArtHead(k == AK_NOME ? L"Seu nome" : L"Texto", gx, y, gw);
		ArtField(L"arnome", 0, arNow.text, L"Escreva o texto", RectF(gx, y, gw, 44));
		y += 52;
		if (k == AK_TEXTO || k == AK_TELA) { Txt(L"Use | para pular de linha.", RectF(gx + 4, y - 4, gw - 8, 20), 13, REG, M().soft); y += 24; }
		if (k != AK_TEXTO) { ArtField(L"arsub", 1, arNow.sub, L"Frase de baixo", RectF(gx, y, gw, 44)); y += 60; }
	}
	if (k == AK_REDES || k == AK_TELA) {
		ArtHead(L"Redes sociais", gx, y, gw);
		for (int i = 0; i < (int)arNow.net.size(); i++) {
			const int id = arNow.net[i].first;
			const std::wstring s = std::to_wstring(i);
			const float d = 28, by = y + 8;
			if (id < P_COUNT && id != P_OTHER) PlatformBadge(id, gx + 4, by, d);
			else {
				Fill(RectF(gx + 4, by, d, d), 8, id == REDE_DISCORD ? 0xFF5865F2 : 0xFF4A5060);
				if (!Skip(RectF(gx + 4, by, d, d))) { const GraphicsState st = G->Save(); G->TranslateTransform(gx + 4 + d * .2f, by + d * .2f); ArtIcon(id, *G, d * .6f); G->Restore(st); }
			}
			ArtField((L"arrede" + s).c_str(), 10 + i, arNow.net[i].second, NetName(id), RectF(gx + 42, y, gw - 42 - 48, 44));
			RoundIcon(L"arredex" + s, RectF(gx + gw - 40, y + 2, 40, 40), L"\uE711", [i] { if (naming >= NAME_ART + 10) naming = -1; if (i < (int)arNow.net.size()) arNow.net.erase(arNow.net.begin() + i); ArtSave(); });
			y += 52;
		}
		if (arNow.net.size() < 8) {
			Button(L"arredemais", RectF(gx, y, gw, 42), L"Adicionar rede", 0, [] {
				MenuB b;
				for (int id : ARTNET) b.add(b.m, NetName(id), [id] {
					std::wstring u = id == REDE_SITE ? L"meusite.com" : L"@seunome";
					for (auto &q : arNow.net) if (id != REDE_SITE && id != REDE_DISCORD && !q.second.empty() && q.second[0] == L'@') { u = q.second; break; }
					arNow.net.push_back({id, u});
					ArtSave();
					NameStart(NAME_ART + 10 + (int)arNow.net.size() - 1, u);
				});
				b.show();
			}, L"\uE710");
			y += 54;
		}
		y += 8;
	}
	ArtHead(L"Tema", gx, y, gw);
	ArtChips(L"artema", gx, y, gw, ArtNames(), ArtPos(arNow.e), [](int i) { ArtStyleSet(arE, ARTORD[i]); if (const Item *t = ItemOf(arE)) arNow = ArteLe(t->data); });
	y += 14;
	ArtHead(L"Cores", gx, y, gw);
	{
		const float d = 32;
		float at = gx;
		for (int i = 0; i < (int)(sizeof ARTDUO / sizeof *ARTDUO) + 1; i++) { // a primeira é a do próprio tema
			if (i && ARTDUO[i - 1][0] == ARTE[arNow.e].a && ARTDUO[i - 1][1] == ARTE[arNow.e].b) continue;
			if (at + d > gx + gw) { at = gx; y += 42; }
			const unsigned a = i ? ARTDUO[i - 1][0] : ARTE[arNow.e].a, b = i ? ARTDUO[i - 1][1] : ARTE[arNow.e].b;
			const RectF r(at, y, d, d);
			const std::wstring id = L"arduo" + std::to_wstring(i);
			ArtDot2(r, a, b);
			if (arNow.c[0] == a && arNow.c[1] == b) { RectF q = r; q.Inflate(3, 3); Stroke(q, 19, M().text, 2); }
			Ring(id, r, 16);
			Add(id, r, [a, b] { arNow.c[0] = a; arNow.c[1] = b; hueWas = 0xFFFFFFFF; ArtSave(); });
			at += d + 11;
		}
		y += 46;
	}
	const bool mute = k == AK_MOLDURA || k >= AK_FUNDO; // sem letras
	ArtColors(gx, y, gw, mute ? 2 : 3, 1);
	y += 10;
	if (!mute) {
		ArtHead(L"Letra", gx, y, gw);
		ArtFonts(gx, y, gw, arNow.font, [](const std::wstring &f) { arNow.font = f; ArtSave(); });
		y += 14;
		ArtHead(L"Como entra", gx, y, gw);
		ArtChips(L"arin", gx, y, gw, std::vector<std::wstring>(ARTIN, ARTIN + ARTE_IN), arNow.in, [](int i) { arNow.in = i; ArteDeNovo(0); ArtSave(); });
		y += 14;
		if (k != AK_REDES || arNow.net.size()) {
			ArtHead(L"Movimento", gx, y, gw);
			ArtChips(L"arlo", gx, y, gw, std::vector<std::wstring>(ARTLO, ARTLO + ARTE_LOOP), arNow.loop, [](int i) { arNow.loop = i; ArtSave(); });
			y += 14;
		}
	}
	if (k == AK_TELA) {
		ArtHead(L"Contagem regressiva", gx, y, gw);
		std::vector<std::wstring> v;
		int sel = 0;
		for (int i = 0; i < 7; i++) { std::wstring m = Tr(ARTMIN[i] == 1 ? L"1 min" : i ? L"10 min" : L"Sem contagem"); if (ARTMIN[i] > 1) { const size_t q = m.find(L"10"); if (q != m.npos) m.replace(q, 2, std::to_wstring(ARTMIN[i])); } v.push_back(m); if (ARTMIN[i] == arNow.mins) sel = i; }
		ArtChips(L"armin", gx, y, gw, v, sel, [](int i) { arNow.mins = ARTMIN[i]; ArtSave(); }, true);
		y += 14;
	} else if (!mute) {
		ArtHead(L"Aparecer e sumir", gx, y, gw);
		const std::wstring v[] = {Tr(L"Sempre na tela"), L"20 s", L"1 min", L"3 min", L"10 min"};
		int sel = 0;
		for (int i = 0; i < 5; i++) if (ARTAGAIN[i] == arNow.again) sel = i;
		ArtChips(L"arsome", gx, y, gw, std::vector<std::wstring>(v, v + 5), sel, [](int i) { arNow.again = ARTAGAIN[i]; ArteDeNovo(0); ArtSave(); }, true);
		if (arNow.again) { Txt(L"Fica oito segundos e some até a próxima vez.", RectF(gx + 4, y - 2, gw - 8, 20), 13, REG, M().soft); y += 24; }
		y += 14;
	}
	std::vector<Line> v;
	auto slide = [&](const wchar_t *id, const wchar_t *name, int Arte::*f) {
		v.push_back({54, [=](RectF r) {
			Txt(name, RectF(r.X + 16, r.Y, r.Width * .36f - 16, r.Height), 15, SEMI, M().text);
			Slider(id, RectF(r.X + r.Width * .38f, r.Y, r.Width * .62f - 18, r.Height), arNow.*f / 100.f, [f](float q) { const int n = (int)lroundf(q * 100); if (arNow.*f != n) { arNow.*f = n; ArtSave(false); } });
		}});
	};
	slide(L"arvel", L"Velocidade", &Arte::vel);
	slide(L"arluz", L"Brilho", &Arte::glow);
	if (k == AK_MOLDURA || k == AK_MOLTELA || ((k == AK_NOME || k == AK_REDES) && arNow.plate)) slide(L"argro", L"Grossura", &Arte::thick);
	if (k == AK_NOME || k == AK_REDES) v.push_back(Sw(gw, L"arfundo", L"Fundo atrás das letras", L"", arNow.plate != 0, [] { arNow.plate = !arNow.plate; ArtSave(); }));
	if (!mute) v.push_back(Sw(gw, L"argrossa", L"Letra grossa", L"", arNow.bold != 0, [] { arNow.bold = !arNow.bold; ArtSave(); }));
	ArtHead(L"Ajustes", gx, y, gw);
	Group(gx, y, gw, L"", v);
	if (y < yy + 54) y = yy + 54;
}
static void ArtGallery(float x, float &y, float w)
{
	std::vector<std::wstring> o{L"Pacote completo"};
	for (auto *s : ARTKS) o.push_back(s);
	ArtChips(L"arpeca", x, y, w, o, arK + 1, [](int i) { StartFade(); arK = i - 1; ArteDeNovo(0); Redraw(); });
	y += 4;
	static const wchar_t *TIP[] = {L"Moldura, nome, redes e tela de início, tudo combinando.", L"Acompanha a webcam, no formato que ela tiver.", L"O seu nome com uma frase embaixo.", L"Mostra uma rede de cada vez.", L"Letras soltas, sem fundo.", L"Entra numa cena só dela.", L"Fica atrás da tela e da webcam. Diminua a tela para ele aparecer.", L"Acompanha a tela, no tamanho que ela tiver."};
	Txt(TIP[arK + 1], RectF(x + 4, y, w - 8, 22), 14, REG, M().soft);
	y += 34;
	if (arK == AK_TELA) { ArtChips(L"arfrase", x, y, w, {ARTPH[0], ARTPH[1], ARTPH[2]}, arPh, [](int i) { arPh = i; Redraw(); }); y += 6; }
	{
		// As cores antes de escolher: as de cada tema, ou as da pessoa em todos.
		ArtChips(L"arlivre", x, y, w, {L"Cores de cada tema", L"Minhas cores"}, arFree, [](int i) { arFree = i; if (!i) arHue = false; ArtKeep(); SaveCfg(); Redraw(); });
		if (arFree) { y += 4; ArtColors(x, y, w, 3, 0); }
		y += 8;
	}
	const int cols = w >= 760 ? 3 : 2;
	const float gap = 12, cw = (w - gap * (cols - 1)) / cols, ch = roundf(cw * 9 / 16), st = ch + 50;
	for (int n = 0; n < ARTE_E; n++) {
		const int i = ARTORD[n];
		const RectF r(x + (n % cols) * (cw + gap), y + (n / cols) * st, cw, ch);
		const std::wstring id = L"arcard" + std::to_wstring(i);
		Arte a = ArtMake(arK < 0 ? AK_TELA : arK, i);
		if (arK < 0) { a.text = arBase.text; a.sub = arBase.sub; a.mins = 0; }
		const bool full = a.k == AK_TELA || a.k == AK_FUNDO;
		ArtBack(r, 14, a.c[0], a.c[1]);
		RectF in = r;
		if (!full) in.Inflate(-8, -6);
		ArtDraw(a, in);
		if (hoverId == id) { RectF q = r; q.Inflate(2, 2); Stroke(q, 16, A().bg, 2.5f); }
		const float uw = TextW(Tr(L"Usar"), 13, SEMI) + 26;
		const RectF u(r.GetRight() - uw, r.GetBottom() + 6, uw, 28);
		Txt(ARTE[i].name, RectF(r.X + 4, r.GetBottom() + 7, cw - uw - 10, 26), 14, SEMI, M().text);
		Fill(u, 14, hoverId == id ? A().bg : M().raised);
		Txt(L"Usar", u, 13, SEMI, hoverId == id ? A().fg : M().text, 1);
		const RectF all(r.X, r.Y, cw, ch + 38);
		Ring(id, all, 14);
		Add(id, all, [i] { ArtAdd(i); });
	}
	y += (ARTE_E + cols - 1) / cols * st + 6;
}
static void ArtMine(float x, float &y, float w)
{
	std::vector<Line> v;
	for (auto &t : cfg.items) if (t.type == IT_ART) v.push_back({58, [id = t.id](RectF r) {
		const Item *t = ItemOf(id);
		if (!t) return;
		const std::wstring q = L"arlista" + std::to_wstring(id);
		const Arte a = ArteLe(t->data);
		Hover(q, Soft(r), 14);
		ArtDot2(RectF(r.X + 16, r.Y + 17, 24, 24), a.c[0], a.c[1]);
		rawText = true;
		Txt(t->name, RectF(r.X + 52, r.Y + 8, r.Width - 160, 22), 15, SEMI, M().text);
		rawText = false;
		Txt(ArtHere(*t) ? L"Nesta cena" : L"Em outra cena", RectF(r.X + 52, r.Y + 30, r.Width - 160, 20), 13, REG, M().soft);
		Ring(q, Soft(r), 14);
		Add(q, r, [id] { ArtGo(id); });
		if (ArtHere(*t)) RoundIcon(q + L"o", RectF(r.GetRight() - 96, r.Y + 10, 38, 38), t->on ? L"\uE7B3" : L"\uED1A", [id] { if (Item *q = ItemOf(id)) q->on = !q->on; ApplyScene(); SaveCfg(); Redraw(); });
		RoundIcon(q + L"x", RectF(r.GetRight() - 50, r.Y + 10, 38, 38), L"\uE74D", [id] { if (NvShut()) return; if (Item *q = ItemOf(id)) { if (q->out) { ItemRemove(id); Say(L"Removido de todas as cenas."); } else ItemLeave(id); } Redraw(); });
	}});
	if (!v.empty()) Group(x, y, w, L"Seus overlays", v);
}
static void ArtPage(RectF R, float x, float y, float w)
{
	ArtLoad();
	arCards.clear();
	arCardR.clear();
	arBox = RectF();
	if (arE >= 0) {
		const Item *t = ItemOf(arE);
		if (!t || t->type != IT_ART) arE = -1; // desfizeram ou tiraram
		else if (naming < NAME_ART || naming >= NAME_ART + 50) if (dragId.empty()) arNow = ArteLe(t->data);
	}
	const RectF view(R.X + 2, R.Y + 58, R.Width - 4, R.Height - 62);
	if (arE >= 0) ArtEdit(x, y, w, view.Y + 12, view.Height);
	else { ArtMine(x, y, w); ArtGallery(x, y, w); }
	ArtShow(hostOn ? hostView : view);
	pageEnd = y;
}
