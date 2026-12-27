// ---------- a tela leve, a ordem das cenas, os seguidores na live e as boas-vindas ----------
// O que saiu da vista mora em três menus: Organizar (em cima), Mais (na prévia) e Mais (na barra).
static void TourStart();
// Menos botões: ficam os principais na barra. Cada jeito guarda a sua barra, então ir e voltar não muda a ordem de ninguém.
static void LeanFlip()
{
	StartFade();
	DotsKeep();
	std::swap(cfg.dots, cfg.dotsOff);
	cfg.lean = !cfg.lean;
	if (!cfg.dots.empty()) DotsLoad();
	else if (cfg.lean) DOTN = (int)(std::remove_if(DOTS, DOTS + DOTN, [](int p) { return !DotCore(p); }) - DOTS);
	else for (int p : DOT_ALL) if (p != -1 && (p != -3 || cfg.faceBar) && !DotHas(p)) DOTS[DOTN++] = p;
	DotsKeep();
	SaveCfg();
	Redraw();
}
static void MenuTidy()
{
	MenuB b;
	if (page == PG_STUDIO && !fxOn) {
		b.add(b.m, L"Adicionar painel", MenuAddPan);
		b.add(b.m, L"Modo livre", [] { FreeSet(!cfg.free[FreeK()]); }, cfg.free[FreeK()]);
		if (freeOn) b.add(b.m, L"Trancar no lugar", [] { cfg.freeLock = !cfg.freeLock; SaveCfg(); Redraw(); }, cfg.freeLock);
		else b.add(b.m, (cfg.fold & 7) == 7 ? L"Abrir os painéis" : L"Recolher os painéis", FoldAll);
		b.line();
	}
	b.add(b.m, L"Tela cheia", [] { AppFull(!appFull); }, appFull);
	b.add(b.m, L"Esconder o Belero Stream da live", [] { HideApp(!cfg.hideApp); }, cfg.hideApp);
	b.line();
	b.add(b.m, L"Menos botões na tela", LeanFlip, cfg.lean);
	b.show();
}
static void MenuTools()
{
	MenuB b;
	b.add(b.m, L"Enquadrar", FrameStart);
	if (cfg.view == 2) b.add(b.m, L"Versão vertical", MenuStand);
	b.add(b.m, L"Modo estúdio", [] { TwoSet(!cfg.two); }, cfg.two);
	b.show();
}
static void MenuDots()
{
	MenuB b;
	for (int p : DOT_ALL) if (p != -1 && !DotHas(p)) b.add(b.m, DotName(p), [p] { DotGo(p); });
	b.line();
	b.add(b.m, L"Ver as boas-vindas", TourStart);
	b.show();
}

// ---------- seguidores ----------
static bool FolShown() { for (auto &t : cfg.items) if (t.type == IT_FOLLOW && t.on) return true; return false; }
static std::wstring FolText() { return (dashFol >= 0 ? Num(dashFol) : std::wstring(L"0")) + L" " + Tr(L"seguidores"); }
static void FolSync()
{
	if (dashFol < 0) return;
	for (size_t i = 0; i < cfg.items.size(); i++) if (cfg.items[i].type == IT_FOLLOW) {
		const std::wstring s = FolText();
		if (cfg.items[i].data != s) ItemSet(cfg.items[i].id, s);
	}
}
// Nasce encostado na webcam: em cima dela e, sem espaço, embaixo.
static int folNew = -1; // acabou de nascer: espera o texto ter tamanho
static void FolPlace(int e) { folNew = e; }
static void FolTick()
{
	const int e = folNew;
	float zx, zy, zw, zh;
	if (e < 0 || (ItemOf(e) && (!ElRect(e, 0, zx, zy, zw, zh) || zw < 2))) return;
	folNew = -1;
	if (!ItemOf(e)) return;
	for (int k = 0; k < 2; k++) {
		float x, y, w, h, a, b, c, d;
		if (!ElShown(0) || !ElRect(0, k, x, y, w, h)) continue;
		const float t = CH_[k] * (k ? .03f : .055f), g = CH_[k] * .012f, top = y - t - g >= 0 ? y - t - g : min(CH_[k] - t, y + h + g);
		ElPlaceOne(e, k, x, top, t);
		if (ElRect(e, k, a, b, c, d)) ElPlaceOne(e, k, max(12.f, min(CW_[k] - 12 - c, x + w / 2 - c / 2)), top, t);
	}
	ApplyScene();
	SaveCfg();
}
static Item *FolItem() { for (auto &t : cfg.items) if (t.type == IT_FOLLOW) return &t; return nullptr; }
static void FolFlip()
{
	Item *t = FolItem();
	if (!t) { AddStart(IT_FOLLOW); return; }
	t->on = t->out || !t->on;
	t->out = false;
	ApplyScene();
	SaveCfg();
	Redraw();
}

// ---------- boas-vindas ----------
static int tour = -1;
static double tourAt;
static const struct { const wchar_t *t, *s; } TOUR[] = {
	{L"Bem-vindo ao Belero Stream", L"Ele já vem pronto para usar, e você pode deixar do seu jeito. Eu mostro cada parte em um minuto."},
	{L"Suas cenas", L"Cada cena é um jeito de aparecer na live. Clique para trocar e arraste para mudar a ordem."},
	{L"Como a live está saindo", L"O que aparece aqui é o que o público vê. Arraste a webcam e as peças para onde quiser."},
	{L"Seu som", L"Suba e desça o volume do microfone e do computador. Clique no nome para tirar ruído ou mudar a voz."},
	{L"Onde a live aparece", L"Entre com a Twitch ou cole a chave das outras. Tire da lista as que você não usa."},
	{L"Tudo o mais fica aqui", L"Webcam, som, opções e, em Mais, clipes, Deck e convidados."},
	{L"Quando estiver pronto", L"Este botão começa a live. Para testar antes sem ninguém ver, ligue “Testar sem aparecer”."}};
static const wchar_t *TourSay(int i) { return Novo() && i == 5 ? L"Cada botão abre uma parte do Belero. Em Mais fica o resto, e é lá que você escolhe o que aparece na barra." : TOUR[i].s; }
enum { TOUR_N = sizeof TOUR / sizeof *TOUR };
static void TourEnd() { tour = -1; cfg.toured = true; SaveCfg(); StartFade(); Redraw(); }
static void TourGo(int i) { if (i >= TOUR_N) { TourEnd(); return; } tour = max(0, i); tourAt = Now(); focusId = L"tprox"; fade = 0; Redraw(); UpdateWindow(wnd); }
static void TourStart()
{
	if (AnyLive() || OutState(O_REC)) { Say(L"Encerre a live e a gravação para ver as boas-vindas."); return; }
	if (page != PG_STUDIO || fxOn) Go(PG_STUDIO);
	picker = 0;
	TourGo(0);
}
static RectF TourSpot()
{
	RectF r;
	auto hit = [](const wchar_t *id) { for (auto &h : hits) if (Bare(h.id) == id) return h.r; return RectF(); };
	switch (tour) {
	case 1: for (auto &h : hits) { // todas, em qualquer ordem: a primeira da lista pode não ser a cena 0
		const std::wstring q = Bare(h.id);
		if (q != L"cenanova" && !(q.size() > 4 && !q.compare(0, 4, L"cena") && iswdigit(q[4]))) continue;
		if (r.Width < 1) r = h.r; else { RectF u; RectF::Union(u, r, h.r); r = u; }
	}
		if (r.Width > 1) r.Inflate(6, 6);
		break;
	case 2: for (int i = 0; i < 4; i++) if (preVisible[i]) { if (r.Width < 1) r = preRect[i]; else { RectF u; RectF::Union(u, r, preRect[i]); r = u; } } if (r.Width > 1) r.Inflate(9, 9); break; // a prévia é uma janela por cima: a borda passa por fora
	case 3: r = slotR[1]; break;
	case 4: r = slotR[3]; if (Novo() && r.Width < 1) { r = hit(L"nvil"); if (r.Width < 1) r = hit(L"nvij"); if (r.Width > 1) r.Inflate(6, 6); } break;
	case 5: if (Novo()) { r = navR; if (r.Width > 1) r.Inflate(4, 4); break; } else { for (auto &h : hits) if (DotOf(Bare(h.id)) > -9 || Bare(h.id) == L"dotmais") { if (r.Width < 1) r = h.r; else { RectF u; RectF::Union(u, r, h.r); r = u; } } if (r.Width > 1) r.Inflate(8, 8); break; }
	case 6: r = hit(L"live"); if (r.Width > 1) r.Inflate(8, 8); break;
	}
	return r;
}
static void TourDraw()
{
	if (tour < 0) return;
	if (page != PG_STUDIO || fxOn) { tour = -1; return; }
	const RectF want = TourSpot();
	const bool spot = want.Width > 8 && want.Height > 8;
#ifdef FYW_MEDIR
	if (FILE *f = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\volta.txt").c_str(), L"a")) { fprintf(f, "%.0f passo %d ha %.0f luz %.0f %.0f %.0f %.0f parte %.0f %.0f\n", Now(), tour, Now() - tourAt, want.X, want.Y, want.Width, want.Height, dirty.Width, dirty.Height); fclose(f); }
#endif
	for (int i = 0; i < 5; i++) if (preVisible[i] && tour != 2) { Fill(preRect[i], 14, DarkMode() ? 0xFF15161A : M().raised | 0xFF000000); preVisible[i] = false; }
	for (bool &b : editSeen) b = false;
	hits.clear();
	hits.push_back({RectF(0, 0, CW, CH), [] {}, nullptr, 0, L"tfundo"}); // nada embaixo recebe clique
	// A luz, o cartão e o bico já nascem parados no lugar certo: andando pela tela, eles apontavam para o que não era.
	const float in = Anim(L"tour~in", 1.f), mx = CW / 2, my = CH / 2;
	RectF s = spot ? want : RectF(mx, my, 1, 1);
	if (spot) {
		// Em pixels inteiros e sempre dentro da janela: a borda sai igual dos quatro lados e nunca cortada.
		const float x0 = max(3.f, s.X), y0 = max(3.f, s.Y), x1 = min(CW - 3, s.GetRight()), y1 = min(CH - 3, s.GetBottom());
		const float a = roundf(x0 * K) / K, b = roundf(y0 * K) / K;
		s = RectF(a, b, roundf(x1 * K) / K - a, roundf(y1 * K) / K - b);
	}
	{
		GraphicsPath p(FillModeAlternate);
		p.AddRectangle(RectF(-2, -2, CW + 4, CH + 4));
		const float d = min(tour == 2 ? 36.f : 44.f, min(s.Width, s.Height)); // na prévia a curva é menor: mais aberta, a ponta da janela cobria a borda
		if (d > 2) {
			p.StartFigure();
			p.AddArc(s.X, s.Y, d, d, 180, 90);
			p.AddArc(s.GetRight() - d, s.Y, d, d, 270, 90);
			p.AddArc(s.GetRight() - d, s.GetBottom() - d, d, d, 0, 90);
			p.AddArc(s.X, s.GetBottom() - d, d, d, 90, 90);
			p.CloseFigure();
		}
		SolidBrush b(Color((DWORD)(in * 0xB4) << 24));
		G->FillPath(&b, &p);
		if (d > 8) Stroke(s, d / 2, A().bg, 3);
	}
	const bool first = !tour, last = tour == TOUR_N - 1;
	static const wchar_t *PIC[] = {L"", L"\uE8A9", L"\uE7B3", L"\uE767", L"\uE774", L"\uE713", L"\uE93E"};
	const float ix = first ? 24.f : 92.f; // onde o texto começa: ao lado da bolinha com o desenho
	const float w = min(first ? 440.f : 400.f, CW - 32), th = TextH(Tr(TourSay(tour)), w - ix - 24, 15, REG), ex = tour == 4 && cfg.twUser.empty() ? 60.f : 0.f;
	const bool goo = first && GoReady() && cfg.goName.empty(); // na primeira tela dá para entrar já, sem ser obrigatório
	const float h = first ? 96 + 36 + th + 22 + 48 + 22 + (goo ? 60 : 0) : 24 + 28 + th + ex + 18 + 40 + 14;
	// O cartão fica do lado que tem lugar. nib: de que lado sai o bico.
	int nib = -1;
	RectF c(mx - w / 2, my - h / 2, w, h);
	if (spot) {
		if ((tour == 5 || tour == 6) && want.Y > h + 32) nib = 3;
		else if (CW - want.GetRight() > w + 32) nib = 0;
		else if (want.X > w + 32) nib = 2;
		else if (want.Y > h + 32) nib = 3;
		else nib = 1;
		if (nib == 0) c = RectF(want.GetRight() + 20, want.Y + want.Height / 2 - h / 2, w, h);
		if (nib == 2) c = RectF(want.X - 20 - w, want.Y + want.Height / 2 - h / 2, w, h);
		if (nib == 3) c = RectF(want.X + want.Width / 2 - w / 2, want.Y - 20 - h, w, h);
		if (nib == 1) c = RectF(want.X + want.Width / 2 - w / 2, want.GetBottom() + 20, w, h);
	}
	c.X = max(16.f, min(CW - 16 - w, c.X));
	c.Y = max(16.f, min(CH - 16 - h, c.Y));
	// Sem lugar de nenhum lado, o cartão cobre a peça e fica sem bico.
	{ RectF q = c, z = want; z.Inflate(-4, -4); if (spot && q.IntersectsWith(z)) nib = -1; }
	const float px = nib == 0 ? c.X : nib == 2 ? c.GetRight() : max(c.X + 34, min(c.GetRight() - 34, want.X + want.Width / 2));
	const float py = nib == 3 ? c.GetBottom() : nib == 1 ? c.Y : max(c.Y + 34, min(c.GetBottom() - 34, want.Y + want.Height / 2));
	// A prévia é uma janela: onde o cartão passa por cima, ela é recortada.
	if (tour == 2) preCut.push_back(c);
	const float t = Prog(tourAt, 420), rise = (1 - Out4(t)) * 14;
	if (t < 1) moving = true;
	const DWORD face = Mix(M().panel | 0xFF000000, M().text, DarkMode() ? .07f : 0.f);
	if (nib >= 0) {
		const float X = px, Y = py, s1 = 11, s2 = 11;
		PointF q[] = {{X, Y}, {X, Y}, {X, Y}};
		if (nib == 0) { q[0] = {X + 1, Y - s1}; q[1] = {X - s2, Y}; q[2] = {X + 1, Y + s1}; }
		if (nib == 2) { q[0] = {X - 1, Y - s1}; q[1] = {X + s2, Y}; q[2] = {X - 1, Y + s1}; }
		if (nib == 3) { q[0] = {X - s1, Y - 1}; q[1] = {X, Y + s2}; q[2] = {X + s1, Y - 1}; }
		if (nib == 1) { q[0] = {X - s1, Y + 1}; q[1] = {X, Y - s2}; q[2] = {X + s1, Y + 1}; }
		SolidBrush b((Color(face)));
		G->FillPolygon(&b, q, 3);
	}
	Fill(c, 24, face);
	const std::wstring go = first ? L"Começar" : last ? L"Pronto" : L"Próximo";
	if (first) {
		float y = c.Y + 26 + rise;
		DrawLogo(c.X + 24, y, 40);
		y += 70;
		Txt(TOUR[tour].t, RectF(c.X + 24, y, w - 48, 30), 24, SEMI, M().text);
		Txt(TourSay(tour), RectF(c.X + 24, y + 36, w - 48, th + 6), 15, REG, M().soft, 0, true);
		if (goo) GoogleButton(L"tgoo", RectF(c.X + 24, y + 36 + th + 18, w - 48, 46));
		const float by = c.GetBottom() - 22 - 48, gw = max(118.f, TextW(go, 15, SEMI) + 44);
const RectF gb(c.GetRight() - 24 - gw, by, gw, 48);
		{
			Shrink z(L"tprox", gb);
			Fill(gb, 24, A().bg);
			Hover(L"tprox", gb, 24);
			Txt(go, gb, 15, SEMI, A().fg, 1);
			Ring(L"tprox", gb, 24);
			Add(L"tprox", gb, [] { TourGo(tour + 1); });
		}
		Button(L"tpula", RectF(c.X + 24, by, max(100.f, TextW(L"Pular", 15, SEMI) + 40), 48), L"Pular", 0, TourEnd);
		return;
	}
	const float y = c.Y + 24;
	{
		// A bolinha com o desenho cresce um pouco quando o passo troca.
		const float z = .7f + .3f * OutBack(Prog(tourAt, 420)), d = 52 * z;
		const RectF o(c.X + 24 + (52 - d) / 2, y + (52 - d) / 2, d, d);
		const DWORD ink = Contrast(A().bg, face) >= 2.2f ? A().bg : M().text;
		Fill(o, d / 2, Fade(ink, .18f));
		Icon(PIC[tour], o, 22 * z, ink);
	}
	Txt(TOUR[tour].t, RectF(c.X + ix, y + rise, w - ix - 48, 24), 18, SEMI, M().text);
	Txt(TourSay(tour), RectF(c.X + ix, y + 28 + rise, w - ix - 24, th + 6), 15, REG, M().soft, 0, true);
	if (ex) TwitchButton(L"ttw", RectF(c.X + 24, y + 28 + th + 14, w - 48, 44));
	const float by = c.GetBottom() - 14 - 40;
	auto word = [&](const std::wstring &id, float X, const std::wstring &s, DWORD ink, std::function<void()> fn) {
		const float ww = TextW(s, 15, SEMI) + 28;
		const RectF b(X < 0 ? c.GetRight() - 12 + X + 1 - ww : X, by, ww, 40);
		Shrink z(id, b);
		Hover(id, b, 20);
		Txt(s, b, 15, SEMI, ink, 1);
		Ring(id, b, 20);
		Add(id, b, fn);
		return ww;
	};
	// Embaixo: em que passo está e seguir. Pular é o X; voltar é a setinha.
	const std::wstring at = std::to_wstring(tour) + L"/" + std::to_wstring(TOUR_N - 1);
	Txt(at, RectF(c.X + 24, by, 40, 40), 14, REG, M().soft);
	const DWORD act = Contrast(A().bg, face) >= 3 ? A().bg : M().text;
	float dx = c.X + 24 + TextW(at, 14, REG) + 12;
	for (int i = 1; i < TOUR_N; i++) {
		const float on = Anim(L"tour~p" + std::to_wstring(i), i == tour ? 1.f : 0.f, 420), pw = 6 + 14 * on;
		Fill(RectF(dx, by + 17, pw, 6), 3, Mix(Mix(face, M().text, i < tour ? .5f : .2f), act, on));
		dx += pw + 5;
	}
	const float gw = word(L"tprox", -1, go, act, [] { TourGo(tour + 1); });
	if (tour > 1) {
		const RectF b(c.GetRight() - 12 - gw - 40, by, 40, 40);
		Shrink z(L"tvolta", b);
		Hover(L"tvolta", b, 20);
		Icon(L"\uE76B", b, 12, M().soft);
		Ring(L"tvolta", b, 20);
		Add(L"tvolta", b, [] { TourGo(tour - 1); });
	}
	if (!last) {
		const RectF b(c.GetRight() - 44, c.Y + 12, 32, 32);
		Shrink z(L"tpula", b);
		Hover(L"tpula", b, 16);
		Icon(L"\uE711", b, 11, M().soft);
		Ring(L"tpula", b, 16);
		Add(L"tpula", b, TourEnd);
	}
}

// ---------- o consumo aberto no meio da tela ----------
static double useUp;
static void UseOpen() { useOn = true; useUp = Now(); focusId = L"usefecha"; Redraw(); }
static void UseClose() { useOn = false; StartFade(); Redraw(); }
static void UseDraw()
{
	if (!useOn) return;
	if (byeOn || tour >= 0) { useOn = false; return; }
	// A prévia é uma janela: enquanto o painel está aberto, o lugar dela fica liso, para escurecer junto com o resto.
	for (int i = 0; i < 5; i++) if (preVisible[i]) { Fill(preRect[i], 14, DarkMode() ? 0xFF15161A : M().raised | 0xFF000000); preVisible[i] = false; }
	for (bool &b : editSeen) b = false;
	for (bool &b : editDrawn) b = false;
	hits.clear();
	hits.push_back({RectF(0, 0, CW, CH), UseClose, nullptr, 0, L"solofundo"});
	const float t = Prog(useUp, 360), up = Out4(t);
	if (t < 1) moving = true;
	Fill(RectF(-1, -1, CW + 2, CH + 2), 0, (DWORD)(up * 0x9C) << 24);
	const float w = min(640.f, CW - 32), rh = max(48.f, min(66.f, (CH - 32 - 236) / 5)), h = 236 + 5 * rh, in = 24;
	const RectF c((CW - w) / 2, (CH - h) / 2 + (1 - up) * 26, w, h);
	Fill(c, 28, Mix(M().panel | 0xFF000000, M().text, DarkMode() ? .07f : 0.f));
	hits.push_back({c, [] {}, nullptr, 0, L"solofolha"});
	Txt(L"Consumo do PC", RectF(c.X + in, c.Y + 18, w - 2 * in - 48, 36), 22, SEMI, M().text);
	RoundIcon(L"usefecha", RectF(c.GetRight() - in - 32, c.Y + 20, 32, 32), L"\uE711", UseClose);
	Seg(L"usede", RectF(c.X + in, c.Y + 70, w - 2 * in, 42), {L"PC inteiro", L"Só o Belero Stream"}, cfg.useApp ? 1 : 0, [](int i) { cfg.useApp = i == 1; SaveCfg(); Redraw(); });
	Txt(L"O que mostrar", RectF(c.X + in, c.Y + 120, w - 2 * in, 24), 12.5f, REG, M().soft, 2);
	MEMORYSTATUSEX mem{sizeof mem};
	GlobalMemoryStatusEx(&mem);
	const Use u = UseNow(cfg.useApp);
	const float ram = max(1.f, float(mem.ullTotalPhys / 1073741824.0)), fps = (float)max(1, LiveQual().fps);
	float y = c.Y + 146;
	for (auto &q : UseCells(true)) {
		const RectF r(c.X + in - 8, y, w - 2 * in + 16, rh);
		y += rh;
		const std::wstring id = L"usel" + std::to_wstring(q.bit);
		const bool on = cfg.use & 1 && cfg.use & q.bit;
		const DWORD col = q.bad == 2 ? M().live : q.bad ? M().warn : M().text;
		Hover(id, r, 14);
		const std::wstring name = q.bit == 4 ? Tr(L"Placa de vídeo") : Tr(q.t);
		const float nw = min(150.f, w * .26f), tw = TextW(name, 15, SEMI), vw = q.bit == 32 ? 0.f : 104.f, bx = r.X + 16 + nw, bw = r.GetRight() - 74 - vw - bx;
		Txt(name, RectF(r.X + 8, r.Y, nw + 4, rh), tw > nw ? max(11.f, 15 * nw / tw) : 15.f, SEMI, M().text);
		if (q.bit == 32) {
			float a = 0, d = 0;
			NetUse(a, d);
			const int ms = NetMs(), fa = NetFails();
			Txt(Tr(L"Baixando") + L" " + Mbps(d) + L", " + Tr(L"Enviando") + L" " + Mbps(a), RectF(bx, r.Y + rh / 2 - 21, bw, 21), 14, SEMI, M().text);
			Txt(ms < 0 ? Tr(ms == -2 ? L"Caiu" : L"Internet") : Tr(fa >= 2 || ms >= 250 ? L"Ruim" : fa || ms >= 120 ? L"Regular" : L"Boa") + L", " + std::to_wstring(ms) + L" ms", RectF(bx, r.Y + rh / 2, bw, 20), 13, REG, q.bad ? col : M().soft);
		} else {
			const float part = q.bit == 2 ? u.cpu / 100 : q.bit == 4 ? u.gpu / 100 : q.bit == 8 ? u.mem / ram : FpsNow() / fps;
			const float v = Anim(id + L"~v", max(0.f, min(1.f, part)), 500);
			const RectF b(bx, r.Y + rh / 2 - 5, bw, 10);
			Fill(b, 5, Mix(M().raised | 0xFF000000, M().text, .1f));
			if (v > .005f) Fill(RectF(b.X, b.Y, max(10.f, bw * v), 10), 5, q.bad ? col : A().bg);
			const std::wstring val = q.bit == 8 ? q.v.substr(0, q.v.find(L' ')) + L" / " + std::to_wstring((int)ceilf(ram)) + L" GB" : q.v;
			Txt(val, RectF(bx + bw + 4, r.Y, vw - 8, rh), TextW(val, 17, SEMI) > vw - 12 ? 14.f : 17.f, SEMI, col, 2);
		}
		Switch(id, RectF(r.X, r.Y + (rh - 44) / 2, r.Width - 8, 44), on);
		Ring(id, r, 14);
		const int bit = q.bit;
		Add(id, r, [bit] {
			if (!(cfg.use & 1)) cfg.use = 1 | bit; // estava tudo escondido: volta só o que foi pedido
			else if (!((cfg.use ^= bit) & 62)) cfg.use = 62;
			SaveCfg();
			Redraw();
		});
	}
	Fill(RectF(c.X + in, y + 10, w - 2 * in, 1), 0, M().border);
	const RectF m(c.X + in - 8, y + 20, w - 2 * in + 16, 52);
	Hover(L"usetudo", m, 14);
	Txt(L"Mostrar o consumo", RectF(m.X + 8, m.Y, m.Width - 80, m.Height), 15, SEMI, M().text);
	Switch(L"usetudo", RectF(m.X, m.Y + 4, m.Width - 8, 44), cfg.use & 1);
	Ring(L"usetudo", m, 14);
	Add(L"usetudo", m, UseToggle);
}

// ---------- a live acabou ----------
static void ByeEnd(bool see) { byeOn = false; StartFade(); if (see) { dashSel = logs.empty() ? -1 : 0; Go(PG_DASH); } Redraw(); }
static void ByeDraw()
{
	if (!byeOn || tour >= 0 || fxOn) return;
	if (!byeUp) { byeUp = Now(); focusId = L"byever"; }
	for (int i = 0; i < 5; i++) if (preVisible[i]) { Fill(preRect[i], 14, DarkMode() ? 0xFF15161A : M().raised | 0xFF000000); preVisible[i] = false; }
	for (bool &b : editSeen) b = false;
	hits.clear();
	hits.push_back({RectF(0, 0, CW, CH), [] { ByeEnd(false); }, nullptr, 0, L"byefundo"});
	const float t = Prog(byeUp, 620), up = Out4(t);
	if (t < 1) moving = true;
	Fill(RectF(-1, -1, CW + 2, CH + 2), 0, (DWORD)(up * 0x9C) << 24);
	// A folha sobe de baixo, na cor do tema, com os números da live.
	const float w = min(480.f, CW - 32), h = 452;
	const RectF c((CW - w) / 2, (CH - h) / 2 + (1 - up) * (CH * .5f + h * .5f), w, h);
	const DWORD fg = A().fg, soft = Mix(A().fg, A().bg, .28f);
	Fill(c, 34, A().bg);
	{
		const float z = OutBack(Prog(byeUp + 260, 520)), d = 92 * max(.01f, z);
		const RectF o(c.X + (w - d) / 2, c.Y + 34 + (92 - d) / 2, d, d);
		Fill(o, d / 2, Fade(fg, .12f));
		if (z > .1f) Icon(L"\uE93E", o, 40 * z, fg);
	}
	Txt(L"Live encerrada", RectF(c.X + 24, c.Y + 146, w - 48, 38), 28, SEMI, fg, 1);
	if (!byeLog.title.empty()) { rawText = true; Txt(byeLog.title, RectF(c.X + 24, c.Y + 184, w - 48, 24), 15, REG, soft, 1); rawText = false; }
	const Per p = PerOf(byeLog, 0, 1e9f);
	const int more = byeLog.fol0 >= 0 && byeLog.fol1 >= 0 ? max(0, byeLog.fol1 - byeLog.fol0) : 0;
	const float run = Out4(Prog(byeUp + 420, 900)), third = (w - 48) / 3;
	if (run < 1) moving = true;
	const wchar_t *N[] = {L"Duração", L"Pico de pessoas", more ? L"Seguidores" : L"Mensagens"};
	const std::wstring V[] = {Span(byeLog.len), p.top < 0 ? L"–" : Num(lroundf(p.top * run)), more ? L"+" + Num(lroundf(more * run)) : Num(lroundf(byeLog.c.msgs * run))};
	for (int i = 0; i < 3; i++) {
		const RectF q(c.X + 24 + i * third, c.Y + 230, third, 60);
		Txt(V[i], RectF(q.X, q.Y, q.Width, 34), TextW(V[i], 26, SEMI) > third - 6 ? 18.f : 26.f, SEMI, fg, 1);
		Txt(N[i], RectF(q.X, q.Y + 36, q.Width, 20), 13, REG, soft, 1);
	}
	{
		const RectF b(c.X + 24, c.Y + 316, w - 48, 54);
		Shrink z(L"byever", b);
		Fill(b, 27, fg);
		Hover(L"byever", b, 27);
		Txt(L"Ver o painel da live", b, 16, SEMI, A().bg, 1);
		Ring(L"byever", b, 27);
		Add(L"byever", b, [] { ByeEnd(true); });
		const RectF f(c.X + 24, c.Y + 380, w - 48, 48);
		Hover(L"byefecha", f, 24);
		Txt(L"Fechar", f, 15, SEMI, fg, 1);
		Ring(L"byefecha", f, 24);
		Add(L"byefecha", f, [] { ByeEnd(false); });
	}
	// Papel picado: uma vez só, e nada com as animações desligadas.
	const float s = (float)(Now() - byeUp - 420) / 1000;
	if (motion && s < 2.6f) {
		moving = true;
		if (s > 0) for (int i = 0; i < 90; i++) {
			auto rnd = [i](int k) { unsigned v = i * 6u + k + 1; v = (v ^ 61) ^ (v >> 16); v *= 9; v ^= v >> 4; v *= 0x27d4eb2du; v ^= v >> 15; return (v & 1023) / 1023.f; };
			const float vx = (rnd(1) - .5f) * 900, vy = -380 - rnd(2) * 520, x = c.X + w / 2 + vx * s * (1 - s * .12f), y = c.Y + 90 + vy * s + 620 * s * s, d = 5 + rnd(3) * 6;
			const DWORD k = i % 3 == 0 ? 0xFFFFFFFF : i % 3 == 1 ? A().bg : Mix(A().bg, 0xFFFFFFFF, .5f);
			const GraphicsState g = G->Save();
			G->TranslateTransform(x, y);
			G->RotateTransform(rnd(4) * 360 + s * (rnd(5) - .5f) * 900);
			Fill(RectF(-d / 2, -d / 4, d, d / 2), 1.5f, Fade(k, min(1.f, (2.6f - s) * 1.6f)));
			G->Restore(g);
		}
	}
}
