// ---------- qualquer menu como painel da home ----------
// A página do menu é desenhada dentro do painel: encolhe um pouco para caber na largura e rola na altura.
static int SecOf(int p)
{
	const HostP &h = HOSTS[p - HOST0];
	for (int i = 0; i < SEC_N; i++) if (SECS[i].page == h.page && SECS[i].tab == h.tab) return i;
	return 0;
}
static const wchar_t *PanName(int p) { if (p >= PAN_N) return p == P_PREV ? L"Prévia" : p == P_SCN ? L"Cenas" : L"Barra principal"; if (!p && tallOn) return L"Nesta cena";  return p < HOST0 ? PANELS[p] : SECS[SecOf(p)].name; }
static const wchar_t *PanIcon(int p)
{
	static const wchar_t *IC[] = {L"\uE7F4", L"\uE767", L"\uE8D2", L"\uE93E", L"\uE8BD"};
	return p < HOST0 ? IC[p] : SECS[SecOf(p)].icon;
}
static bool NvOn(int b);
static void NvAdd(int b), NvTake(int b), NvPutMenu(), NvEdit(bool on);
static bool PanOn(int p) { if (Novo()) return NvOn(p); int s, q, c; return GrpIn(0, 4, p, s, q, c); }
static bool Shown(int pg, int tab)
{
	if (page == pg && (tab < 0 || confTab == tab)) return true;
	if (page != PG_STUDIO) return false;
	for (int p = HOST0; p < PAN_N; p++) if (HOSTS[p - HOST0].page == pg && HOSTS[p - HOST0].tab == tab) return PanOn(p);
	return false;
}
static float hostOff[PAN_N], hostMax[PAN_N];
static void HostDraw(int p, RectF v, float need, float high, float cut, const std::function<void(RectF)> &fn)
{
	static decltype(anim) mine[PAN_N];
	const float s = min(1.f, v.Width / need);
	hostMax[p] = max(0.f, (high - cut) * s - v.Height);
	hostOff[p] = min(hostMax[p], max(0.f, hostOff[p]));
	const float ox = v.X, oy = v.Y - hostOff[p] - cut * s;
	const GraphicsState gs = G->Save();
	G->SetClip(v, CombineModeIntersect);
	G->TranslateTransform(ox, oy);
	G->ScaleTransform(s, s);
	// Lá dentro tudo tem nome próprio, para não se misturar com o mesmo botão em outro painel.
	const std::wstring pre = L"@" + std::to_wstring(p) + L"|";
	const std::wstring hw = hoverId, fw = focusId, dw = dragId;
	auto own = [&](std::wstring &id) { if (id.compare(0, pre.size(), pre)) id.clear(); else id.erase(0, pre.size()); };
	own(hoverId); own(focusId); own(dragId);
	const RectF seen = dirty;
	const bool tw = tiles;
	const int pw = page, cw = confTab;
	const float hp = headPad;
	dirty.Intersect(v);
	dirty = RectF((dirty.X - ox) / s, (dirty.Y - oy) / s, dirty.Width / s, dirty.Height / s);
	tiles = false;
	headPad = 0;
	std::swap(anim, mine[p]);
	page = HOSTS[p - HOST0].page;
	if (HOSTS[p - HOST0].tab >= 0) confTab = HOSTS[p - HOST0].tab;
	hostOn = true; hostX = ox; hostY = oy; hostS = s; hostView = v;
	const size_t from = hits.size();
	fn(RectF(0, 0, v.Width / s, max(high, v.Height / s + cut)));
	hostOn = false;
	page = pw; confTab = cw; headPad = hp;
	std::swap(anim, mine[p]);
	tiles = tw;
	dirty = seen;
	hoverId = hw; focusId = fw; dragId = dw;
	G->Restore(gs);
	for (size_t i = from; i < hits.size(); i++) {
		Hit &h = hits[i];
		h.r = RectF(ox + h.r.X * s, oy + h.r.Y * s, h.r.Width * s, h.r.Height * s);
		h.id = pre + h.id;
		if (h.grab) h.grab = [g = h.grab, ox, oy, s](float x, float y) { g((x - ox) / s, (y - oy) / s); };
	}
	HitClip(from, v);
	if (hostMax[p] > 1) {
		Roll(L"casa" + std::to_wstring(p), RectF(v.GetRight() - 5, v.Y + 4, 4, v.Height - 8), hostOff[p] / hostMax[p], v.Height / (v.Height + hostMax[p]), [p](float f) { hostOff[p] = f * hostMax[p]; });
	}
}
// O Deck na home: um clique já faz a ação; o botão direito edita.
static void DeckSmall(RectF a)
{
	const int n = (int)cfg.deck.size(), cells = n + (n < DECK_MAX), cols = max(2, (int)((a.Width - 20) / 98));
	const float gw = (a.Width - 24 - (cols - 1) * 8) / cols, gh = 74;
	for (int i = 0; i < cells; i++) {
		RectF r(a.X + 12 + (i % cols) * (gw + 8), a.Y + (i / cols) * (gh + 8), gw, gh);
		const std::wstring id = i < n ? L"dk" + std::to_wstring(i) : L"dkmais";
		if (i < n) DeckTile(r, cfg.deck[i], hoverId == id, dragId == id);
		else {
			Fill(r, 16, M().block);
			Hover(id, r, 16);
			Icon(L"\uE710", r, 16, M().text);
		}
		Ring(id, r, 16);
		if (i < n) Add(id, r, [i] { DeckRun(i); Redraw(); });
		else Add(id, r, [] { DeckNew(-1); });
	}
}
static float HostHigh(int p, float w)
{
	const HostP &h = HOSTS[p - HOST0];
	if (h.page == PG_DECK) { const int cells = min((int)DECK_MAX, (int)cfg.deck.size() + 1), cols = max(2, (int)((w - 20) / 98)); return (cells + cols - 1) / cols * 82.f + 6; }
	if (h.page == PG_GUEST) return GuestHigh(max(w, h.need));
	if (h.page == PG_LOOK) return lookTab == 1 || lookTab == 2 ? 130 + 4 * ((w - 62) * .3f + 48) : lookTab == 3 ? mineHigh : h.high + 54 + (Novo() ? 88 : 0) + (cfg.accent == 8 ? 190 : 0);
	if (h.page == PG_CONF && confHigh[h.tab] > 0) return confHigh[h.tab];
	if (h.page == PG_CONF && h.tab == 11) return h.high + StudioAll().size() * 64.f;
	if (h.page == PG_CONF && h.tab == 5) return h.high + cfg.keys.size() * 44.f;
	if (h.page == PG_CONF && h.tab == 9) return h.high + Plugs().size() * 52.f;
	return h.high;
}
static void HostPanel(int p, RectF b)
{
	const HostP &h = HOSTS[p - HOST0];
	static bool ready[PAN_N];
	if (!ready[p]) {
		ready[p] = true;
		if (h.page == PG_CAM) devs[0] = Devices(0);
		if (h.page == PG_CONF && h.tab == 4) devs[2] = Devices(2);
	}
	Panel(b);
	Txt(PanName(p), RectF(b.X + 24, b.Y + 12, b.Width - 36 - headPad, 30), 20, SEMI, M().text);
	if (b.Width - headPad > 80 + TextW(PanName(p), 20, SEMI)) Help(PanName(p), b.X + 34 + TextW(PanName(p), 20, SEMI), b.Y + 28);
	RectF v(b.X + 2, b.Y + 50, b.Width - 4, b.Height - 60);
	if (v.Height < 20) return;
	HostDraw(p, v, h.need, HostHigh(p, v.Width), h.cut, [&](RectF a) {
		switch (h.page) {
		case PG_DECK: DeckSmall(a); break;
		case PG_LIVE: Live(a); break;
		case PG_CAM: Cam(a); break;
		case PG_PAUSE: Pause(a); break;
		case PG_CLIPS: Clips(a); break;
		case PG_LOOK: Look(a); break;
		case PG_DASH: Dash(a); break;
		case PG_GUEST: Guests(a); break;
		default: Config(a);
		}
	});
}
static void PanAdd(int p)
{
	if (Novo()) { NvAdd(p); return; }
	GrpLoad();
	if (page != PG_STUDIO || fxOn) Go(PG_STUDIO);
	picker = 0;
	usedAt[p] = Now();
	if (PanOn(p)) { Redraw(); return; }
	StartFade();
	// Entra na coluna com mais espaço; dali a pessoa arrasta para onde quiser.
	const int d = grp[3].empty() ? 3 : grp[0].empty() ? 0 : GrpH(grp[0]) <= GrpH(grp[3]) ? 0 : 3;
	grp[d].push_back({{{p, 1}}});
	cfg.fold &= d ? ~4 : ~1;
	if (p >= HOST0) hostOff[p] = 0;
	GrpKeep();
	SaveCfg();
	Say(L"Painel na home. Arraste pelos pontinhos para mudar de lugar.");
}
static void PanDrop(int p)
{
	if (Novo()) { NvTake(p); return; }
	int s, q, c;
	if (!GrpIn(0, 4, p, s, q, c)) return;
	StartFade();
	auto &row = grp[s][q].c;
	row.erase(row.begin() + c);
	if (row.empty()) grp[s].erase(grp[s].begin() + q);
	if (p == 3) platCfg = -1;
	GrpKeep();
	SaveCfg();
	Redraw();
}
// ---------- Deck na barra principal ----------
// Uma faixa grudada na barra: deitada tem ícone e nome; na lateral, ou com muitos botões, só o ícone.
struct StripFit { std::vector<float> w; int per, rows; bool names; };
static StripFit StripOf(float len, bool side)
{
	const int n = (int)cfg.deck.size() + (cfg.deck.size() < DECK_MAX);
	const float room = len - 38, g = 6;
	StripFit s{{}, max(1, (int)((room + g) / (44 + g))), 1, false};
	// Os nomes só aparecem quando todos cabem inteiros.
	if (!side) {
		float all = 44;
		const bool was = rawText;
		rawText = true;
		for (auto &k : cfg.deck) { s.w.push_back(ceilf(TextW(DeckName(k), 13, SEMI)) + 50); all += s.w.back() + g; }
		rawText = was;
		s.names = all <= room;
		if (s.names) { s.per = n; const float more = min(28.f, (room - all) / max(1, n - 1)); for (float &w : s.w) w += more; }
	}
	if (!s.names) s.w.assign(cfg.deck.size(), 44.f);
	s.rows = (n + s.per - 1) / s.per;
	return s;
}
static float DeckStripT(float len, bool side) { return StripOf(len, side).rows * 50.f + 6 + 4; }
static void DeckTo(int where, bool on);
static void DeckStrip(RectF f, bool side)
{
	Dye dye(L"barra");
	Panel(f);
	deckBarR = f;
	const StripFit s = StripOf(side ? f.Height : f.Width, side);
	const int n = (int)cfg.deck.size(), cells = n + (n < DECK_MAX);
	// Puxar pelos pontinhos solta o Deck da barra: ele volta a flutuar embaixo do mouse.
	{
		const std::wstring id = L"pegadeck";
		const RectF g = side ? RectF(f.X, f.Y, f.Width, 28) : RectF(f.X, f.Y, 28, f.Height);
		const float t = Anim(id + L"~h", hoverId == id || dragId == id ? 1.f : 0.f, 160), z = 2.8f + .8f * t, cx = g.X + g.Width / 2, cy = g.Y + g.Height / 2;
		SolidBrush b(Color(Mix(M().faint, A().bg, t)));
		for (int i = 0; i < 6; i++) { const float u = (i % 3 - 1) * 5.f, v = (i / 3 - .5f) * 5.f; G->FillEllipse(&b, RectF(cx + (side ? u : v) - z / 2, cy + (side ? v : u) - z / 2, z, z)); }
		Hit h{g, nullptr, nullptr, 0, id};
		h.grab = [](float x, float y) {
			if (hypotf(x - slotDown.X, y - slotDown.Y) < 10 || !cfg.deckBar) return;
			POINT p{Px(x), Px(y)};
			ClientToScreen(wnd, &p);
			StartFade();
			cfg.deckBar = false;
			cfg.deckOn = true;
			cfg.deckX = p.x - Px(40); cfg.deckY = p.y - Px(20);
			dragId.clear();
			ReleaseCapture();
			DeckPlace();
			SaveCfg();
			PostMessageW(deckW, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(Px(40), Px(20)));
			Redraw();
		};
		hits.push_back(h);
	}
	float a = 32;
	for (int i = 0; i < cells; i++) {
		if (i && i % s.per == 0) a = 32;
		const float b = 7 + (i / s.per) * 50.f, w = i < n ? s.w[i] : 44;
		const RectF r = side ? RectF(f.X + b, f.Y + a, 44, 44) : RectF(f.X + a, f.Y + b, w, 44);
		a += w + 6;
		const std::wstring id = i < n ? L"dkb" + std::to_wstring(i) : L"dkmais";
		if (i == n) {
			Fill(r, 14, M().block);
			Hover(id, r, 14);
			Icon(L"\uE710", r, 14, M().text);
			Ring(id, r, 14);
			Add(id, r, [] { DeckNew(-1); });
			break;
		}
		const DeckKey &k = cfg.deck[i];
		const int st = DeckState(k);
		Bloom(id, r, 14, st != 0, st == 2 ? M().live : SelBg(), M().block);
		if (!st) Hover(id, r, 14);
		const DWORD fg = st == 2 ? 0xFFFFFFFF : st ? SelFg() : M().text;
		const RectF ic(r.X + (s.names ? 8 : 0), r.Y, s.names ? 28 : r.Width, 44);
		Bitmap *own = k.act == DK_OPEN || k.act == DK_CLOSE ? ProgIcon(k.arg) : nullptr;
		if (own) {
			G->SetInterpolationMode(InterpolationModeHighQualityBicubic);
			const RectF q(ic.X + (ic.Width - 24) / 2, ic.Y + 10, 24, 24);
			G->DrawImage(own, q);
			if (k.act == DK_CLOSE) { RectF e(q.GetRight() - 8, q.GetBottom() - 8, 13, 13); Fill(e, 6.5f, M().live); Icon(L"\uE711", e, 6, 0xFFFFFFFF); }
		} else Icon(DeckIcon(k), ic, 17, fg);
		if (s.names) {
			const bool was = rawText;
			rawText = true;
			const std::wstring t = DeckName(k);
			Txt(t, RectF(r.X + 38, r.Y, r.Width - 40, 44), 13, SEMI, fg);
			rawText = was;
		}
		Ring(id, r, 14);
		Add(id, r, [i] { DeckRun(i); Redraw(); });
	}
}
static int DeckHost() { for (int p = HOST0; p < PAN_N; p++) if (HOSTS[p - HOST0].page == PG_DECK) return p; return HOST0; }
static bool DeckHome() { return PanOn(DeckHost()); }
// Em cima de qual painel ele está. No meio do painel ou da imagem continua flutuando; perto de uma beirada, encaixa.
static bool DeckFind(float x, float y)
{
	dropS = -1;
	if (page != PG_STUDIO || fxOn || picker) return false;
	if (freeOn) {
		if (!freeA.Contains(x, y)) return false;
		const int p = DeckHost();
		const float w = max(PanW(p), 360.f), h = max(PanH(p), 240.f);
		deckDrop = FreeFit(p, RectF(x - w / 2, y - 24, w, h), 0);
		dropS = EDGE;
		return true;
	}
	SlotFind(x, y);
	if (dropS == DeckHost() || !dropZ) dropS = -1;
	return dropS >= 0;
}
// Põe o Deck na home, já no lugar escolhido: encostado em um painel ou numa beirada da imagem.
static void DeckPut2(int to, int z)
{
	const int p = DeckHost();
	GrpLoad();
	if (page != PG_STUDIO || fxOn) Go(PG_STUDIO);
	picker = 0;
	if (!PanOn(p)) {
		grp[3].push_back({{{p, 1}}});
		hostOff[p] = 0;
		GrpKeep();
		if (tallOn) TallSync();
	}
	SlotMove(p, to, z);
	int s, q, c;
	if (GrpIn(0, 4, p, s, q, c)) cfg.fold &= ~(!s ? 1 : s < 3 ? 2 : 4);
	SaveCfg();
	Say(L"Deck na home. Arraste pelos pontinhos para mudar de lugar.");
	Redraw();
}
static void DeckInto()
{
	const int p = DeckHost();
	GrpLoad();
	auto &v = freeV[FreeK()];
	v.erase(std::remove_if(v.begin(), v.end(), [p](const FreeB &b) { return b.p == p; }), v.end());
	v.push_back({p, FreeF(deckDrop)});
	FreeKeep();
	PanAdd(p);
	SaveCfg();
	Redraw();
}
// Tirado da home: volta a flutuar onde foi solto.
static void DeckOut(POINT o)
{
	PanDrop(DeckHost());
	cfg.deckX = o.x - Px(40); cfg.deckY = o.y - Px(20);
	DeckShow(true);
	SaveCfg();
}
// 0 flutuando, 1 na barra principal, 2 na home. Pode ficar em mais de um lugar.
static void DeckTo(int where, bool on)
{
	if (where == 0) DeckShow(on);
	else if (where == 1) { StartFade(); cfg.deckBar = on; }
	else if (on) PanAdd(DeckHost());
	else PanDrop(DeckHost());
	SaveCfg();
	Redraw();
}
// Lista de tudo que pode ficar na home. Marcado é o que já está lá; clicar de novo tira.
static void MenuAddPan()
{
	if (Novo()) { NvPutMenu(); return; }
	GrpLoad();
	MenuB b;
	b.add(b.m, L"Modo livre", [] { FreeSet(!cfg.free[FreeK()]); }, cfg.free[FreeK()]);
	b.head(L"Painéis da home");
	auto put = [&](int to, int p) { const bool on = PanOn(p); b.add(to, PanName(p), [p, on] { if (on) PanDrop(p); else PanAdd(p); }, on); };
	for (int p = 0; p < PAN_N; p++) if (p < HOST0 || HOSTS[p - HOST0].tab < 0) put(b.m, p);
	const int o = b.sub(L"Opções");
	for (int p = HOST0; p < PAN_N; p++) if (HOSTS[p - HOST0].tab >= 0) put(o, p);
	b.line();
	b.add(b.m, L"Voltar os painéis ao normal", [] { for (int &d : cfg.dock) d = 0; GrpReset(); cfg.fold = 8; });
	b.show();
}
