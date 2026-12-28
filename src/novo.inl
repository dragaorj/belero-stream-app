// ---------- o visual novo ----------
// Barra de ícones do lado, um bloco por assunto e a prévia no meio. O visual de antes continua inteiro no Modo legado.
enum { NB_SRC = 60, NB_LIVE, NB_USE, NB_PRE, NB_RAIL };
static void NvMenu(int s);
static void NvPick(int b);
static void NvFirst();
static void BarForm(int d);
enum { POP_NONE, POP_MORE, POP_USE, POP_LIVE, POP_COLOR, POP_ONE, POP_BAR, POP_SCN };
struct NvBlk { int b, side, at; RectF r; }; // side: 0 esquerda, 1 embaixo, 2 direita
static std::vector<int> nvB[3];
static std::wstring nvOrd; // a ordem dos ícones da barra
static std::vector<NvBlk> nvAt; // onde cada bloco está agora
static RectF nvRailR, nvPreR, nvSecView, nvTileView;
static bool nvEdit; // arrumando os blocos
static int nvTab = 0; // em tela de celular, qual bloco está à vista
static int nvPulse = -1;
static double nvPulseAt = -1e9;
static int nvSecOff, nvSecMax, nvTileOff, nvTileMax;
static int nvLiveOff, nvLiveMax; // a lista de plataformas da confirmação da live
static RectF nvLiveView;
static bool nvFull; // este desenho é da janela inteira

// Tudo o que pode ir na barra. kind: 0 próprio, 1 uma página dos ajustes (v é o lugar dela em SECS), 2 um bloco da tela inicial.
struct NvIcon { wchar_t k; const wchar_t *icon, *t; int kind, v; };
static const NvIcon NVI[] = {
	{L'h', L"\uE80F", L"Início", 0, 0}, {L'w', L"\uE714", L"Webcam", 1, 8}, {L's', L"\uE767", L"Som", 1, 10}, {L't', L"\uE790", L"Temas", 1, 13}, {L'k', L"\uE8B2", L"Clipes", 1, 6},
	{L'o', L"\uE7F4", L"Um monitor", 0, 0}, {L'j', L"\uE713", L"Ajustes", 0, 0}, {L'a', L"\uE897", L"Ajuda", 1, 26}, {L'f', L"\uE0FF", L"Café", 1, 27},
	{L'l', L"\uE93E", L"Transmitir", 1, 0}, {L'i', L"\uE716", L"Convidados", 1, 2}, {L'x', L"\uE75F", L"Deck", 1, 15}, {L'v', L"\uE771", L"Overlays", 1, 12}, {L'r', L"\uE8AB", L"Transições", 1, 11},
	{L'b', L"\uE99A", L"Bot do chat", 1, 3}, {L'p', L"\uE9D2", L"Painel da live", 1, 1}, {L'q', L"\uE77B", L"Perfil", 1, 16},
	{L'G', L"\uEB42", L"Fundo embaçado", 0, 0},
	{L'c', L"\uE8BD", L"Chat", 2, 4}, {L'e', L"\uE8A9", L"Cenas", 2, 0}, {L'n', L"\uE81E", L"Nesta cena", 2, NB_SRC}, {L'u', L"\uE9D9", L"Números", 2, NB_USE},
	{L'g', L"\uE70F", L"Organizar", 0, 0}, {L'm', L"\uE720", L"Simone", 0, 0}, {L'd', L"\uE706", L"Claro", 0, 0}, {L'y', L"\uE9A6", L"Tela cheia", 0, 0}, {L'z', L"\uE7B3", L"Esconder", 0, 0}, {L'+', L"\uE710", L"Adicionar bloco", 0, 0}, {L'@', L"\uE939", L"Mandar feedback", 0, 0}};
static const wchar_t *NV_LAY = L";0,60,1;4;"; // a prévia grande, com cenas, nesta cena e som embaixo, e o chat na direita, de cima a baixo
static const wchar_t *NV_BAR = L"qhwstkGa"; // a barra de quem ainda não mexeu nela
static const NvIcon *NvIconOf(wchar_t k) { for (auto &q : NVI) if (q.k == k) return &q; return nullptr; }
static const wchar_t *NvName(int b) { return b == NB_SRC ? L"Nesta cena" : b == NB_LIVE ? L"Live" : b == NB_USE ? L"Números" : b == NB_PRE ? L"Prévia" : !b ? L"Cenas" : b == 4 ? L"Chat" : PanName(b); }
static const wchar_t *NvPic(int b) { if (b == NB_LIVE) return L"\uE93E"; for (auto &q : NVI) if (q.kind == 2 && q.v == b) return q.icon; return b == 1 ? L"\uE767" : b < PAN_N ? PanIcon(b) : L"\uE8A9"; }
static std::wstring NvKey(int b) { return b == NB_LIVE ? L"p2" : PKey(b); }
static bool NvReal(int b) { return (b >= 0 && b < PAN_N) || b == NB_SRC || b == NB_LIVE || b == NB_USE; }

// ---------- os lugares ----------
static void NvLoad()
{
	static std::wstring seen = L"?";
	if (seen == cfg.nvLay) return;
	seen = cfg.nvLay;
	for (auto &v : nvB) v.clear();
	int part = 0;
	std::wstring n;
	std::vector<int> had;
	auto put = [&] {
		if (!n.empty() && part < 3) { const int b = _wtoi(n.c_str()); if (NvReal(b) && std::find(had.begin(), had.end(), b) == had.end()) { nvB[part].push_back(b); had.push_back(b); } }
		n.clear();
	};
	for (wchar_t c : cfg.nvLay) {
		if (part < 3 && iswdigit(c)) { n += c; continue; }
		put();
		if (c == L';') part++;
	}
	put();
}
static bool NvFixed(wchar_t k) { return k == L'o' || k == L'd' || k == L'f' || k == L'j'; } // têm lugar certo: um monitor, claro ou escuro e ajustes junto da pausa, o café junto do nome de quem fez
static void NvBarLoad()
{
	static std::wstring seen = L"?";
	if (seen == cfg.nvBar) return;
	seen = cfg.nvBar;
	nvOrd.clear();
	for (wchar_t c : cfg.nvBar.empty() ? std::wstring(NV_BAR) : cfg.nvBar) if (!NvFixed(c) && NvIconOf(c) && nvOrd.find(c) == nvOrd.npos) nvOrd += c;
}
static void NvBarSave() { if (NvShut()) return; cfg.nvBar = nvOrd == NV_BAR ? L"" : nvOrd.empty() ? L"-" : nvOrd; SaveCfg(); Redraw(); }
static bool NvHas(int b) { for (auto &v : nvB) for (int k : v) if (k == b) return true; return false; }
static void NvSave()
{
	if (NvHas(NB_LIVE)) for (auto &v : nvB) v.erase(std::remove_if(v.begin(), v.end(), [](int k) { return k == 2 || k == 3; }), v.end()); // o bloco Live já traz o título e as plataformas
	std::wstring s;
	for (auto &v : nvB) { for (size_t i = 0; i < v.size(); i++) s += (i ? L"," : L"") + std::to_wstring(v[i]); s += L";"; }
	cfg.nvLay = s;
	SaveCfg();
	Redraw();
}
static bool NvFind(int b, int &s, int &i)
{
	NvLoad();
	for (s = 0; s < 3; s++) for (i = 0; i < (int)nvB[s].size(); i++) if (nvB[s][i] == b) return true;
	return false;
}
static bool NvOn(int b)
{
	int s, i;
	return NvFind(b, s, i) || (b == 2 || b == 3 ? NvFind(NB_LIVE, s, i) : false);
}
static void NvTake(int b) { if (NvShut()) return; int s, i; if (NvFind(b, s, i)) { nvB[s].erase(nvB[s].begin() + i); NvSave(); } }
static void NvPulse(int b) { nvPulse = NvHas(b) ? b : NB_LIVE; nvPulseAt = Now(); Redraw(); }
static void NvPut(int b, int s, int i)
{
	if (NvShut()) return;
	int s0, i0;
	if (NvFind(b, s0, i0)) { nvB[s0].erase(nvB[s0].begin() + i0); if (s0 == s && i0 < i) i--; }
	nvB[s].insert(nvB[s].begin() + min(max(0, i), (int)nvB[s].size()), b);
	NvSave();
}
static void NvAdd(int b)
{
	if (page != PG_STUDIO || fxOn || nvOneTab) Go(PG_STUDIO);
	picker = 0;
	if (CW < 600) nvTab = b == 4 ? 0 : !b ? 1 : b == 1 ? 2 : 100 + b; // na janela estreita só cabe um bloco: é ele que aparece
	if (b < PAN_N && b >= HOST0) hostOff[b] = 0;
	if (NvOn(b)) { NvPulse(b); return; }
	// Do lado em que os blocos já estão: a prévia fica onde a pessoa deixou. Com três ali, começa o outro lado.
	const int l = (int)nvB[0].size(), r = (int)nvB[2].size();
	NvPut(b, !l && !r ? 0 : !r ? (l < 3 ? 0 : 2) : !l ? (r < 3 ? 2 : 0) : l <= r ? 0 : 2, 99);
	NvPulse(b);
}
static void NvSwap(int a, int b)
{
	if (NvShut()) return;
	int s, i, s2, i2;
	if (a == b || !NvFind(a, s, i)) return;
	if (!NvFind(b, s2, i2)) return;
	std::swap(nvB[s][i], nvB[s2][i2]);
	NvSave();
}
// O cadeado: fechado, nenhum painel anda nem muda de tamanho.
static bool OneTell();
static void OneToggle();
static void NvOneSwap() { OneToggle(); if (cfg.one && !cfg.nvKnow) OneTell(); Redraw(); } // liga e desliga; na primeira vez, explica
static bool NvShut()
{
	if (!Locked()) return false;
	Say(L"O cadeado está fechado. Abra para mudar os painéis.");
	return true;
}
static bool NvStd() { return cfg.nvLay == NV_LAY; }
static bool NvPlain() // os painéis estão como o Belero vem?
{
	for (int z : cfg.nvSz) if (z) return false;
	return NvStd() && !cfg.nvFlip && cfg.nvH.empty() && cfg.blockZ.empty();
}
// A coluna da live: a prévia em cima e o chat embaixo. 0 ela está na esquerda, 1 no meio, 2 na direita.
static int NvPreSpot() { return nvB[0].empty() && !nvB[2].empty() ? 0 : !nvB[0].empty() && !nvB[2].empty() ? 1 : 2; }
static void NvPreAt(int at, bool low)
{
	if (NvShut()) return;
	NvLoad();
	if (at != NvPreSpot()) { // os outros blocos passam para o lado que sobrou
		std::vector<int> all = nvB[0];
		all.insert(all.end(), nvB[2].begin(), nvB[2].end());
		nvB[0].clear();
		nvB[2].clear();
		if (const auto q = std::find(all.begin(), all.end(), 4); q != all.end()) { // o chat fica embaixo da prévia
			all.erase(q);
			if (all.empty()) all.swap(nvB[1]);
			nvB[1].push_back(4);
		}
		if (!at) nvB[2] = all;
		else if (at == 2 || all.size() < 2) nvB[0] = all;
		else { const size_t h = (all.size() + 1) / 2; nvB[0].assign(all.begin(), all.begin() + h); nvB[2].assign(all.begin() + h, all.end()); }
		cfg.nvSz[0] = cfg.nvSz[1] = 0;
	}
	cfg.nvFlip = low;
	NvSave();
}
static void NvPreItems(MenuB &b, int m)
{
	NvLoad();
	const size_t n = nvB[0].size() + nvB[2].size();
	static const wchar_t *T[] = {L"Esquerda", L"No meio", L"Direita"};
	if (CH <= CW * 1.05f && n) { for (int i = 0; i < 3; i++) if (i != 1 || n > 1) b.add(m, T[i], [i] { NvPreAt(i, cfg.nvFlip); }, NvPreSpot() == i); b.line(m); }
	b.add(m, L"Em cima", [] { NvPreAt(NvPreSpot(), false); }, !cfg.nvFlip);
	b.add(m, L"Embaixo", [] { NvPreAt(NvPreSpot(), true); }, cfg.nvFlip);
}
static void NvPreMenu() { MenuB b; b.head(L"Lugar da prévia"); NvPreItems(b, b.m); b.show(); }
static void NvReset()
{
	if (NvShut()) return;
	if (NvPlain()) { Say(L"Os painéis já estão no padrão."); return; }
	cfg.nvLay = NV_LAY;
	for (int &z : cfg.nvSz) z = 0;
	cfg.nvH.clear();
	cfg.nvFlip = false;
	cfg.nvUp = true;
	cfg.blockZ.clear();
	SaveCfg();
	Say(L"Tudo voltou para o lugar.");
	Redraw();
}

// ---------- entradas, saídas e mudanças de lugar ----------
static Dib nvPrev;
static bool nvHave;
static std::map<std::wstring, double> nvBorn;
static std::map<std::wstring, RectF> nvLast, nvNow;
struct NvGo { RectF from, to; double t0; };
static std::map<std::wstring, NvGo> nvGo;
struct NvLeave { std::shared_ptr<Bitmap> b; RectF r; double t0; float dx, dy; bool quiet; };
static std::vector<NvLeave> nvOut;
static float nvCW, nvCH;
static bool NvStill() { return !motion || cfg.calm; }
static float NvEase(float p) { p = 1 - p; return 1 - p * p * p; }
// Guarda o quadro de antes: quem sair da tela agora ainda precisa aparecer indo embora.
static void NvKeep()
{
	nvFull = dirty.Width > 9e5f;
	if (!nvFull) return;
	nvHave = false;
	if (NvStill() || Now() - nvTouch > 900 || !now_.bits || now_.w < 8) return;
	nvPrev.size(now_.w, now_.h);
	GdiFlush();
	memcpy(nvPrev.bits, now_.bits, (size_t)now_.w * now_.h * 4);
	nvHave = true;
}
static bool NvSame() { return fabsf(nvCW - CW) < .5f && fabsf(nvCH - CH) < .5f; }
static RectF NvSlide(const std::wstring &id, RectF to, float dur = 340)
{
	auto it = nvGo.find(id);
	const bool snap = NvStill() || !NvSame() || !dragId.compare(0, 6, L"divisa") || nvLast.find(id) == nvLast.end();
	if (it == nvGo.end() || snap) { nvGo[id] = {to, to, -1e9}; return to; }
	NvGo &g = it->second;
	const float p = NvEase(Prog(g.t0, dur));
	auto mix = [&](const RectF &a, const RectF &b, float t) { return RectF(a.X + (b.X - a.X) * t, a.Y + (b.Y - a.Y) * t, a.Width + (b.Width - a.Width) * t, a.Height + (b.Height - a.Height) * t); };
	const RectF now = mix(g.from, g.to, p);
	if (fabsf(g.to.X - to.X) + fabsf(g.to.Y - to.Y) + fabsf(g.to.Width - to.Width) + fabsf(g.to.Height - to.Height) > .5f) { g = {now, to, Now()}; moving = true; return now; }
	if (p < 1) moving = true;
	return p < 1 ? now : to;
}
// Quem estava no quadro de antes e não está mais vira uma foto que desliza e some.
static void NvGone(const std::map<std::wstring, RectF> &now, std::function<PointF(const std::wstring &, const RectF &)> way)
{
	if (nvFull) {
		if (nvHave && NvSame()) for (auto &q : nvLast) if (now.find(q.first) == now.end()) {
			const int x = max(0, Px(q.second.X)), y = max(0, Px(q.second.Y)), w = min(nvPrev.w - x, Px(q.second.Width)), h = min(nvPrev.h - y, Px(q.second.Height));
			if (w < 4 || h < 4) continue;
			NvLeave l;
			l.b = std::make_shared<Bitmap>(w, h, PixelFormat32bppPARGB);
			BitmapData d;
			Rect all(0, 0, w, h);
			if (l.b->LockBits(&all, ImageLockModeWrite, PixelFormat32bppPARGB, &d) != Ok) continue;
			const bool glass = Glass();
			for (int j = 0; j < h; j++) {
				const DWORD *a = (const DWORD *)nvPrev.bits + (size_t)(y + j) * nvPrev.w + x;
				DWORD *b = (DWORD *)((BYTE *)d.Scan0 + (size_t)j * d.Stride);
				if (glass) memcpy(b, a, (size_t)w * 4); else for (int i = 0; i < w; i++) b[i] = a[i] | 0xFF000000;
			}
			l.b->UnlockBits(&d);
			l.r = q.second;
			l.t0 = Now();
			const PointF v = way(q.first, q.second);
			l.dx = v.X; l.dy = v.Y;
			l.quiet = q.first != L"pop" && q.first != L"aviso"; // só as janelinhas passavam por cima da prévia
			nvOut.push_back(l);
		}
		nvLast = now;
		for (auto i = nvBorn.begin(); i != nvBorn.end();) i = now.find(i->first) == now.end() ? nvBorn.erase(i) : std::next(i);
	}
	for (size_t i = 0; i < nvOut.size();) {
		NvLeave &l = nvOut[i];
		const float t = Prog(l.t0, 260), a = 1 - NvEase(t), z = 1 - .03f * (1 - a);
		if (t >= 1 || !NvSame()) { nvOut.erase(nvOut.begin() + i); continue; }
		moving = true;
		ColorMatrix m = {{{1, 0, 0, 0, 0}, {0, 1, 0, 0, 0}, {0, 0, 1, 0, 0}, {0, 0, 0, a * a, 0}, {0, 0, 0, 0, 1}}};
		ImageAttributes at;
		at.SetColorMatrix(&m);
		TextureBrush br(l.b.get(), Rect(0, 0, l.b->GetWidth(), l.b->GetHeight()), &at);
		const GraphicsState s = G->Save();
		G->TranslateTransform(l.r.X + l.r.Width / 2 + l.dx * (1 - a), l.r.Y + l.r.Height / 2 + l.dy * (1 - a));
		G->ScaleTransform(z, z);
		G->TranslateTransform(-l.r.Width / 2, -l.r.Height / 2);
		br.ScaleTransform(1 / K, 1 / K);
		GraphicsPath p;
		RoundPath(p, RectF(0, 0, l.r.Width, l.r.Height), 22);
		G->FillPath(&br, &p);
		G->Restore(s);
		i++;
	}
}
// Enquanto existe, o que é desenhado aparece aos poucos: sobe, clareia e assenta.
struct NvIn {
	GraphicsState s = 0;
	std::vector<DWORD> was;
	int x = 0, y = 0, w = 0, h = 0;
	float a = 1;
	NvIn(const std::wstring &id, RectF r, float dx, float dy, float late = 0, float dur = 380)
	{
		auto it = nvBorn.find(id);
		if (it == nvBorn.end()) it = nvBorn.emplace(id, NvStill() ? -1e9 : Now() + late).first;
		start(Prog(it->second, dur), r, dx, dy);
	}
	NvIn(float t, RectF r, float dx, float dy) { start(t, r, dx, dy); }
	void start(float t, RectF r, float dx, float dy)
	{
		if (t >= 1 || !now_.bits) return;
		moving = true;
		const float e = NvEase(t);
		a = min(1.f, e * 1.15f);
		r.Inflate(fabsf(dx) + 8, fabsf(dy) + 8);
		x = max(0, Px(r.X)); y = max(0, Px(r.Y));
		w = min(now_.w, Px(r.GetRight())) - x; h = min(now_.h, Px(r.GetBottom())) - y;
		if (w > 0 && h > 0) {
			G->Flush(FlushIntentionSync);
			GdiFlush();
			was.resize((size_t)w * h);
			for (int j = 0; j < h; j++) memcpy(&was[(size_t)j * w], (DWORD *)now_.bits + (size_t)(y + j) * now_.w + x, (size_t)w * 4);
		}
		s = G->Save();
		G->TranslateTransform(dx * (1 - e), dy * (1 - e));
	}
	~NvIn()
	{
		if (s) G->Restore(s);
		if (was.empty()) return;
		G->Flush(FlushIntentionSync);
		GdiFlush();
		const DWORD k = (DWORD)(a * 256), q = 256 - k;
		for (int j = 0; j < h; j++) {
			DWORD *n = (DWORD *)now_.bits + (size_t)(y + j) * now_.w + x;
			const DWORD *o = &was[(size_t)j * w];
			for (int i = 0; i < w; i++) if (n[i] != o[i]) n[i] = (((n[i] & 0xFF00FF) * k + (o[i] & 0xFF00FF) * q) >> 8 & 0xFF00FF) | (((n[i] >> 8 & 0xFF00FF) * k + (o[i] >> 8 & 0xFF00FF) * q) & 0xFF00FF00);
		}
	}
	NvIn(const NvIn &) = delete;
};
// Dentro disto ninguém desenha o próprio fundo: o bloco já desenhou o dele.
struct NvBare {
	const bool z = zoneOn;
	const float a = zoneX, b = zoneY, c = zoneS;
	NvBare() { zoneOn = true; zoneX = zoneY = 0; zoneS = 1; }
	~NvBare() { zoneOn = z; zoneX = a; zoneY = b; zoneS = c; }
};

// ---------- peças ----------
static DWORD nvFace; // a cor dos botões soltos, fora de um bloco
static DWORD NvPill() { return (nvFace ? nvFace : M().raised); }
static void NvRound(const std::wstring &id, RectF r, const wchar_t *icon, bool on, std::function<void()> fn, float size = 17)
{
	Shrink z(id, r);
	const float v = Anim(id + L"~on", on ? 1.f : 0.f, 240);
	Fill(r, r.Width / 2, Mix(NvPill(), SelBg(), v));
	if (v < .5f) Hover(id, r, r.Width / 2); else hovNow.push_back(id);
#ifdef FYW_MEDIR
	hovSeen.push_back(id);
#endif
	Icon(icon, r, size * Pop(id) * (1 + .25f * sinf(3.1416f * v)), Mix(M().text, SelFg(), v));
	Ring(id, r, r.Width / 2);
	Add(id, r, fn);
}
static float NvWord(const std::wstring &id, RectF r, const std::wstring &t, const wchar_t *icon, std::function<void()> fn, bool arrow = false)
{
	Shrink z(id, r);
	Fill(r, r.Height / 2, NvPill());
	Hover(id, r, r.Height / 2);
	float x = r.X + 14;
	if (icon) { Icon(icon, RectF(x, r.Y, 18, r.Height), 14, M().text); x += 26; }
	Txt(t, RectF(x, r.Y, r.GetRight() - x - (arrow ? 24 : 8), r.Height), 13.5f, SEMI, M().text);
	if (arrow) Icon(L"\uE76C", RectF(r.GetRight() - 25 + 2 * Anim(id + L"~h", hoverId == id ? 1.f : 0.f, 170), r.Y, 14, r.Height), 10, M().soft);
	Ring(id, r, r.Height / 2);
	Add(id, r, fn);
	return r.GetRight();
}
static float NvWordW(const std::wstring &t, bool icon, bool arrow = false) { return TextW(t, 13.5f, SEMI) + 30 + (icon ? 26 : 0) + (arrow ? 16 : 0); }
// O título do bloco, com os três pontinhos do menu dele.
static float NvHead(int b, RectF r, float right)
{
	const std::wstring id = L"nvb" + std::to_wstring(b);
	const RectF d(r.GetRight() - 14 - 32, r.Y + 13, 32, 32);
	NvRound(id, d, L"\uE712", false, [b] { NvMenu(b); }, 14);
	Txt(NvName(b), RectF(r.X + 20, r.Y + 13, d.X - r.X - 28 - right, 32), 18, SEMI, M().text);
	return d.X - 8;
}

// ---------- miniaturas das cenas ----------
static std::map<int, std::shared_ptr<Bitmap>> nvPics; // cena vezes dois, mais um para a de pé; 1000: a webcam; 1010: a tela
static void NvPicsOff() { nvPics.erase(nvPics.lower_bound(8), nvPics.lower_bound(1000)); }
static bool nvTiles; // as cenas estão à vista
static void NvTick()
{
	static double at;
	static int turn;
	if (!nvTiles || Away() || !Novo()) return;
	int what, k, w, h, tag;
	std::vector<unsigned char> px;
	if (ThumbGet(what, k, tag, px, w, h)) {
		auto b = std::make_shared<Bitmap>(w, h, PixelFormat32bppRGB);
		BitmapData d;
		Rect r(0, 0, w, h);
		if (b->LockBits(&r, ImageLockModeWrite, PixelFormat32bppRGB, &d) == Ok) {
			for (int y = 0; y < h; y++) memcpy((BYTE *)d.Scan0 + (size_t)y * d.Stride, &px[(size_t)y * w * 4], (size_t)w * 4);
			b->UnlockBits(&d);
			const int now = SceneAir();
			if (what) nvPics[(what == 1 ? 1000 : 1010) + k] = b;
			else if (now == tag) nvPics[now * 2 + k] = b;
			if (dragId.empty()) Redraw();
		}
	}
	const double each = cfg.ultra ? 8000 : nvPics.size() < 3 ? 350 : 1500;
	if (Now() - at < each) return;
	at = Now();
	const int v = cfg.view == 1;
	turn = (turn + 1) % 4;
	if (turn == 2 && CamShown()) ThumbAsk(1, v);
	else if (turn == 3 && cfg.screenOn) ThumbAsk(2, v);
	else ThumbAsk(0, v, SceneAir());
}
static void NvPhoto(Bitmap *b, RectF r, float rad)
{
	const float z = max(r.Width / b->GetWidth(), r.Height / b->GetHeight());
	TextureBrush t(b, WrapModeTileFlipXY);
	t.TranslateTransform(r.X + (r.Width - b->GetWidth() * z) / 2, r.Y + (r.Height - b->GetHeight() * z) / 2);
	t.ScaleTransform(z, z);
	GraphicsPath p;
	RoundPath(p, r, rad);
	G->FillPath(&t, &p);
}
static void NvThumb(int i, RectF r)
{
	const float rad = min(12.f, r.Height * .16f);
	const int k = cfg.view == 1;
	Fill(r, rad, M().raised);
	auto has = [&](int n) -> Bitmap * { auto q = nvPics.find(n); return q == nvPics.end() ? nullptr : q->second.get(); };
	if (i == 3) { Icon(L"\uE769", r, min(24.f, r.Height * .3f), M().soft); return; }
	if (Bitmap *b = has(i * 2 + k)) { NvPhoto(b, r, rad); return; }
	Bitmap *cam_ = has(1000 + k), *scr = has(1010 + k);
	if (i == 1 && cam_) { NvPhoto(cam_, r, rad); return; }
	if ((i == 0 || i == 2) && scr) {
		NvPhoto(scr, r, rad);
		if (!i && cam_) { const float w = r.Width * (k ? .44f : .3f), h = w * (k ? 1.f : 9 / 16.f); const RectF c(r.GetRight() - w - 6, r.GetBottom() - h - 6, w, h); NvPhoto(cam_, c, 6); }
		return;
	}
	if (i == 0) { const RectF q(r.X + r.Width / 2 - 14, r.Y + r.Height / 2 - 10, 28, 20); Stroke(q, 4, M().soft, 1.6f); Fill(RectF(q.GetRight() - 13, q.GetBottom() - 10, 11, 8), 2, M().soft); }
	else Icon(i < 4 ? ic[i] : L"\uE734", r, min(22.f, r.Height * .3f), M().soft);
}
// ---------- cenas ----------
// A lista reduzida: uma linha por cena, em uma ou mais colunas. Sem espaço, ela rola.
static int NvListCols(float w) { return w >= 900 ? 3 : w >= 560 ? 2 : 1; }
static void NvSceneAs(int k) { if (NvShut()) return; cfg.nvGrid = k == 2; cfg.nvStack = k == 1; nvTileOff = 0; SaveCfg(); Redraw(); } // 0 lado a lado, 1 uma embaixo da outra, 2 miniaturas
static void NvSceneAsItems(MenuB &b)
{
	const int k = cfg.nvGrid ? 2 : cfg.nvStack ? 1 : 0;
	b.add(b.m, L"Cenas em lista", [] { NvSceneAs(0); }, k == 0);
	b.add(b.m, L"Cenas uma embaixo da outra", [] { NvSceneAs(1); }, k == 1);
	b.add(b.m, L"Cenas com miniaturas", [] { NvSceneAs(2); }, k == 2);
}
static void NvSceneAsMenu() { if (NvShut()) return; MenuB b; NvSceneAsItems(b); b.show(); }
static void NvSceneList(RectF v)
{
	const auto rows = SceneRows();
	const int n = (int)rows.size(), all = n + 1, cur = SceneCur();
	const float gap = 8;
	float step = 50;
	int cols = cfg.nvStack ? 1 : NvListCols(v.Width);
	const int most = cfg.nvStack ? 1 : max(cols, min(3, (int)(v.Width / 148)));
	while (cols < most && (all + cols - 1) / cols * step - 6 > v.Height) cols++;
	step = min(66.f, max(50.f, (v.Height + 6) / ((all + cols - 1) / cols))); // com espaço, as linhas crescem
	const float rh = step - 6, cw = (v.Width - (cols - 1) * gap) / cols;
	nvTileView = v;
	nvTileMax = max(0, (int)ceilf((all + cols - 1) / cols * step - 6 - v.Height));
	nvTileOff = min(nvTileMax, max(0, nvTileOff));
	const float off = Glide(L"cenasn", nvTileOff);
	auto place = [&](float i) {
		auto at = [&](int k) { return PointF(v.X + (k % cols) * (cw + gap), v.Y + (k / cols) * step - off); };
		const int a = (int)floorf(i);
		const float q = i - a;
		const PointF p = at(a), z = at(min(all - 1, a + 1));
		return RectF(p.X + (z.X - p.X) * q, p.Y + (z.Y - p.Y) * q, cw, rh);
	};
	const size_t from = hits.size();
	Region was;
	G->GetClip(&was);
	RectF clip(v.X - 3, v.Y - 3, v.Width + 6, v.Height + 6);
	G->SetClip(clip, CombineModeIntersect);
	int at = -1;
	for (int i = 0; i < n; i++) if (const int s = rows[i].key; s == cur || (s < 0 && cfg.scFold[-s - 1].shut && SceneFold(cur) == -s)) at = i;
	auto spot = [&](int i) { RectF q = place(Anim(L"nvce" + std::to_wstring(rows[i].key), (float)i, 320)); if (rows[i].in) { q.X += 14; q.Width -= 14; } return q; };
	for (int i = 0; i < n; i++) if (i != at) Fill(spot(i), 13, M().raised);
	const float here = at >= 0 ? Anim(L"nvcena~l", (float)at, 300) : -9;
	if (at >= 0) { RectF q = place(here); if (rows[at].in) { q.X += 14; q.Width -= 14; } Fill(q, 13, SelBg()); }
	for (int i = 0; i < n; i++) {
		const int s = rows[i].key;
		const RectF q = spot(i);
		if (q.GetBottom() < v.Y - 4 || q.Y > v.GetBottom() + 4) continue;
		const float on = i == at ? max(0.f, 1 - fabsf(here - i)) : 0.f;
		const DWORD fg = Mix(M().text, SelFg(), on), sub = Mix(M().soft, SelFg(), on);
		if (rows[i].in) Fill(RectF(q.X - 9, q.Y - 3, 2, rh + 6), 1, M().raised);
		if (s < 0) {
			SceneFolder(-s, q, 13, 1, fg, sub);
			if (!cfg.nvLock) GrabPut(1, s, 0, q, L"cpas" + std::to_wstring(-s), cols > 1, !cfg.scFold[-s - 1].shut);
			GrabDim(1, s, q, 13);
			continue;
		}
		const std::wstring id = L"cena" + std::to_wstring(s);
		if (i != at) Hover(id, q, 13);
		Icon(!s ? L"\uE7F4" : s < 4 ? ic[s] : L"\uE734", RectF(q.X + 12, q.Y, 22, rh), 15 * Pop(id), sub);
		const bool air = cfg.two && SceneAir() == s, shut = SceneShut(s);
		Txt(SceneName(s), RectF(q.X + 46, q.Y, q.Width - 54 - (air ? 16 : 0) - (shut ? 22 : 0), rh), 14, SEMI, fg);
		if (air) Fill(RectF(q.GetRight() - 18, q.Y + rh / 2 - 4, 8, 8), 4, M().live);
		if (shut) Icon(L"\uE72E", RectF(q.GetRight() - (air ? 42 : 28), q.Y, 18, rh), 10, sub);
		Ring(id, q, 13);
		Add(id, q, [s] { PickScene(s); });
		if (!cfg.nvLock) GrabPut(1, s, rows[i].in, q, id, cols > 1);
		GrabDim(1, s, q, 13);
	}
	NewSceneAt(place((float)n), 13);
	G->SetClip(&was);
	HitClip(from, clip);
	if (nvTileMax) Roll(L"cenasn", RectF(v.GetRight() + 5, v.Y, 4, v.Height), nvTileOff / (float)nvTileMax, v.Height / (v.Height + nvTileMax), [](float f) { nvTileOff = (int)(f * nvTileMax + .5f); });
}
static void NvScenes(RectF r)
{
	nvTiles = cfg.nvGrid;
	const float hx = NvHead(0, r, 60);
	float x = hx;
	{
		const float w = NvWordW(L"Nesta cena", false, true);
		if (x - w > r.X + 30 + TextW(L"Cenas", 18, SEMI)) { NvWord(L"nvnesta", RectF(x - w, r.Y + 13, w, 32), L"Nesta cena", nullptr, [] { NvPick(NB_SRC); }, true); x -= w + 8; }
		if (x - 32 > r.X + 30 + TextW(L"Cenas", 18, SEMI)) { NvRound(L"nvgrade", RectF(x - 32, r.Y + 13, 32, 32), cfg.nvGrid ? L"\uE8A9" : L"\uE8FD", false, NvSceneAsMenu, 14); x -= 40; }
		if (x - 32 > r.X + 30 + TextW(L"Cenas", 18, SEMI)) { NvRound(L"trocab", RectF(x - 32, r.Y + 13, 32, 32), L"\uE8AB", false, [] { confTab = 10; Go(PG_CONF); }, 14); x -= 40; }
		if (cfg.scHide && x - 32 > r.X + 30 + TextW(L"Cenas", 18, SEMI)) NvRound(L"cenavolta", RectF(x - 32, r.Y + 13, 32, 32), L"\uED1A", false, MenuScenesBack, 14);
	}
	if (!cfg.nvGrid) { NvSceneList(RectF(r.X + 14, r.Y + 58, r.Width - 28, max(20.f, r.Height - 72))); return; }
	const auto rows = SceneRows();
	const int n = (int)rows.size(), all = n + 1, cur = SceneCur();
	const RectF v(r.X + 16, r.Y + 56, r.Width - 32, max(20.f, r.Height - 66));
	const float asp = cfg.view == 1 ? 9 / 16.f : 16 / 9.f, name = 26, gap = 12, least = cfg.view == 1 ? 62.f : 92.f;
	// Quantas linhas deixam as miniaturas maiores? Se não couber tudo, a lista anda de lado.
	int best = 1;
	float tw = 0;
	for (int q = 1; q <= 6; q++) {
		const float h = (v.Height - (q - 1) * gap) / q - name;
		if (h < 34) break;
		const int c = (all + q - 1) / q;
		const float w = min(min(h * asp, (v.Width - (c - 1) * gap) / c), cfg.view == 1 ? 190.f : 250.f);
		if (w > tw + 2) { tw = w; best = q; }
	}
	const bool roll = tw < least;
	if (roll) { best = max(1, (int)((v.Height + gap) / (least / asp + name + gap))); tw = max(40.f, min(cfg.view == 1 ? 120.f : 160.f, ((v.Height - (best - 1) * gap) / best - name) * asp)); }
	const float th = tw / asp, step = tw + gap;
	const int cols = (all + best - 1) / best;
	nvTileView = v;
	nvTileMax = max(0, (int)ceilf(cols * step - gap - v.Width));
	nvTileOff = min(nvTileMax, max(0, nvTileOff));
	const float off = Glide(L"cenasn", nvTileOff), top = v.Y + max(0.f, (v.Height - best * (th + name) - (best - 1) * gap) / 2);
	auto place = [&](float i) { const int a = (int)floorf(i); const float q = i - a; auto at = [&](int k) { return PointF(v.X + (k % cols) * step - off, top + (k / cols) * (th + name + gap)); }; const PointF p = at(a), z = at(min(all - 1, a + 1)); return RectF(p.X + (z.X - p.X) * q, p.Y + (z.Y - p.Y) * q, tw, th); };
	const size_t from = hits.size();
	Region was;
	G->GetClip(&was);
	RectF clip(v.X - 5, v.Y - 5, v.Width + 10, v.Height + 10);
	G->SetClip(clip, CombineModeIntersect);
	int at = -1;
	for (int i = 0; i < n; i++) {
		const int s = rows[i].key;
		const RectF q = place(Anim(L"nvce" + std::to_wstring(s), (float)i, 320));
		if (s == cur || (s < 0 && cfg.scFold[-s - 1].shut && SceneFold(cur) == -s)) at = i;
		if (q.GetRight() < v.X - 8 || q.X > v.GetRight() + 8) continue;
		const RectF full(q.X, q.Y, q.Width, q.Height + name), label(q.X + 2, q.GetBottom() + 5, q.Width - 4, 20);
		if (s < 0) {
			const std::wstring id = L"cpas" + std::to_wstring(-s);
			Fill(q, 12, M().raised);
			Icon(L"\uE8B7", q, min(24.f, th * .32f) * Pop(id), M().soft);
			Hover(id, q, 12);
			if (naming == NAME_SCF - s) EditAt(E_NAME, RectF(q.X, q.GetBottom() - 14, q.Width, 40));
			else { rawText = !cfg.scFold[-s - 1].name.empty(); Txt(SceneFoldName(-s), label, 13, SEMI, M().text); rawText = false; }
			Ring(id, q, 12);
			Add(id, full, [s] { if (-s <= (int)cfg.scFold.size()) cfg.scFold[-s - 1].shut = !cfg.scFold[-s - 1].shut; SaveCfg(); Redraw(); });
			if (!cfg.nvLock) GrabPut(1, s, 0, full, id, true, !cfg.scFold[-s - 1].shut);
			GrabDim(1, s, full, 12);
			continue;
		}
		const std::wstring id = L"cena" + std::to_wstring(s);
		{
			Shrink z(id, q);
			NvThumb(s, q);
			Hover(id, q, 12);
			if (cfg.two && SceneAir() == s) { Fill(RectF(q.X + 8, q.Y + 8, 10, 10), 5, 0xFFFFFFFF); Fill(RectF(q.X + 10, q.Y + 10, 6, 6), 3, M().live); }
			if (SceneShut(s)) { const RectF k(q.GetRight() - 26, q.Y + 6, 20, 20); Fill(k, 10, M().panel | 0xFF000000); Icon(L"\uE72E", k, 10, M().text); }
			Ring(id, q, 12);
		}
		if (rows[i].in) Fill(RectF(q.X + 2, label.Y + 17, 18, 2), 1, M().faint);
		Txt(SceneName(s), label, 13, SEMI, Mix(M().soft, M().text, Anim(id + L"~sel", s == cur ? 1.f : 0.f, 200)));
		Add(id, full, [s] { PickScene(s); });
		if (!cfg.nvLock) GrabPut(1, s, rows[i].in, full, id, true);
		GrabDim(1, s, full, 12);
	}
	if (at >= 0) { // o contorno anda de uma cena para a outra
		RectF q = place(Anim(L"nvcena~x", (float)at, 340));
		q.Inflate(2.5f, 2.5f);
		Stroke(q, 14, SelBg(), 2.5f);
	}
	{
		const RectF q = place((float)n);
		if ((naming >= 0 && naming < 100) || (naming >= 200 && naming < 204)) EditAt(E_NAME, RectF(q.X, q.Y + (th - 42) / 2, max(tw, 120.f), 42));
		else {
			Shrink z(L"cenanova", q);
			Fill(q, 12, Fade(M().raised, .55f));
			Hover(L"cenanova", q, 12);
			Icon(L"\uE710", q, 16 * Pop(L"cenanova"), M().soft);
			Txt(L"Nova cena", RectF(q.X + 2, q.GetBottom() + 5, q.Width - 4, 20), 13, SEMI, M().soft);
			Ring(L"cenanova", q, 12);
			Add(L"cenanova", RectF(q.X, q.Y, q.Width, q.Height + name), SceneAsk);
		}
	}
	G->SetClip(&was);
	HitClip(from, clip);
	if (nvTileMax) Roll(L"cenasn", RectF(v.X, r.GetBottom() - 9, v.Width, 4), nvTileOff / (float)nvTileMax, v.Width / (v.Width + nvTileMax), [](float f) { nvTileOff = (int)(f * nvTileMax + .5f); });
}
// ---------- som ----------
static void NvBar(const std::wstring &id, RectF r, float v, float db, bool on, std::function<void(float)> fn)
{
	const float y = r.Y + r.Height / 2, h = 8 + 2 * Anim(id + L"~g", Bare(hoverId) == id || Bare(dragId) == id ? 1.f : 0.f, 160);
	const DWORD c = on ? SelBg() : M().faint;
	Fill(RectF(r.X, y - h / 2, r.Width, h), h / 2, M().raised);
	const float x = r.X + 9 + (r.Width - 18) * v;
	Fill(RectF(r.X, y - h / 2, x - r.X, h), h / 2, c);
	// O som que está passando agora, dentro da própria barra.
	const RectF m(r.X, y + h / 2 + 4, r.Width, 3);
	meterRects.push_back(m);
	const float p = on ? min(1.f, max(0.f, (db + 60) / 60)) : 0;
	if (p > .02f) Fill(RectF(m.X, m.Y, m.Width * p, 3), 1.5f, p > .95f ? M().live : p > .86f ? M().warn : M().ok);
	const float k = 18 + 3 * (h - 8) / 2;
	Fill(RectF(x - k / 2, y - k / 2, k, k), k / 2, M().panel | 0xFF000000);
	Fill(RectF(x - k / 2 + 2, y - k / 2 + 2, k - 4, k - 4), k / 2 - 2, c);
	Ring(id, RectF(x - k / 2, y - k / 2, k, k), k / 2);
	hits.push_back({RectF(r.X, y - 18, r.Width, 36), nullptr, fn, v, id});
}
static void NvSound(RectF r)
{
	const float hx = NvHead(1, r, 0), name = r.X + 28 + TextW(L"Som", 18, SEMI);
	float x = hx;
	auto tool = [&](const wchar_t *id, const wchar_t *icon, bool on, std::function<void()> fn) { if (x - 32 < name) return; NvRound(id, RectF(x - 32, r.Y + 13, 32, 32), icon, on, fn, 14); x -= 40; };
	tool(L"sadd", L"\uE710", false, MenuAddSound);
	tool(L"duck", L"\uE992", cfg.duck, [] { cfg.duck = !cfg.duck; ApplyAudio(); SaveCfg(); Redraw(); });
	if (SndGone()) tool(L"svolta", L"\uED1A", false, MenuSndBack);
	tool(L"nvpe", cfg.nvUp ? L"\uE76F" : L"\uE784", false, [] { if (NvShut()) return; cfg.nvUp = !cfg.nvUp; SaveCfg(); Redraw(); });
	const RectF in(r.X + 14, r.Y + 54, r.Width - 28, r.Height - 64);
	if (cfg.nvUp && in.Height >= 150) { SoundList(in, true); return; } // baixo demais para as barras em pé: elas deitam
	const auto v = Snds();
	const int n = (int)v.size();
	sndArea = in;
	if (!n) { sndMax = 0; Txt(L"Nenhum som aqui. Use o + para mostrar ou adicionar.", RectF(in.X + 8, in.Y + 8, in.Width - 16, 60), 13, REG, M().soft, 0, true); return; }
	const int cols = max(1, min(n, in.Width >= 560 ? 2 : 1)), rows = (n + cols - 1) / cols;
	const float rh = in.Height / max(1.f, floorf(in.Height / (in.Height / max(1, rows) >= 50 ? max(50.f, min(78.f, in.Height / rows)) : 54.f))), cw = (in.Width - (cols - 1) * 18) / cols;
	const int see = max(1, (int)(in.Height / rh + .01f));
	sndMax = max(0, rows - see);
	sndOff = min(sndOff, sndMax);
	const float off = Anim(L"som~desliza", (float)sndOff, Bare(dragId) == L"rolasom" ? 1.f : ROLLMS) * rh;
	const size_t from = hits.size(), fs = sndSpots.size();
	Region was;
	G->GetClip(&was);
	if (sndMax) G->SetClip(in, CombineModeIntersect);
	for (int i = 0; i < n; i++) {
		const int e = v[i];
		const RectF q(in.X + (i % cols) * (cw + 18), in.Y + (i / cols) * rh - off, cw, rh);
		if (q.GetBottom() < in.Y || q.Y > in.GetBottom()) continue;
		bool *p = SndOn(e);
		float *vol = SndVol(e);
		if (!p || !vol) continue;
		const std::wstring id = SndId(e);
		sndSpots.push_back({q, e});
		const float d = min(44.f, rh - 12), y = q.Y + (rh - d) / 2;
		const RectF b(q.X, y, d, d);
		{
			Shrink z(id + L"m", b);
			const float off_ = Bloom(id + L"m", b, d / 2, !*p, M().live, M().raised);
			Hover(id + L"m", b, d / 2);
			// A bolinha respira com o som.
			const float sing = *p ? min(1.f, max(0.f, (SndDb(e) + 46) / 46)) : 0;
			Icon(SndIcon(e, *p), b, d * .38f * (1 + .28f * sinf(3.1416f * off_)) * (1 + .1f * sing) * Pop(id + L"m"), Mix(M().text, 0xFFFFFFFF, off_));
			Ring(id + L"m", b, d / 2);
			Add(id + L"m", b, [e] { SndMute(e); });
		}
		const float bx = b.GetRight() + 12, bw = q.GetRight() - bx - (sndMax ? 8 : 0);
		SndTitle(RectF(bx, q.Y + rh / 2 - 22, bw - 48, 20), e, 0);
		Txt(SndText(e), RectF(bx, q.Y + rh / 2 - 22, bw, 20), 12.5f, REG, M().soft, 2);
		NvBar(id + L"v", RectF(bx, q.Y + rh / 2 - 2, bw, 22), *vol, SndDb(e), *p, [e](float t) { SndSet(e, t); });
	}
	G->SetClip(&was);
	HitClip(from, in);
	for (size_t i = fs; i < sndSpots.size(); i++) sndSpots[i].first.Intersect(in);
	if (sndMax) Roll(L"som", RectF(r.GetRight() - 9, in.Y + 2, 4, in.Height - 4), sndOff / (float)sndMax, see / (float)rows, [](float f) { sndOff = (int)(f * sndMax + .5f); });
}
// ---------- live ----------
static void NvLine(const std::wstring &id, RectF r, const wchar_t *icon, const std::wstring &t, const std::wstring &val, std::function<void()> fn)
{
	Shrink z(id, r);
	Hover(id, r, 12);
	Icon(icon, RectF(r.X + 10, r.Y, 22, r.Height), 15, M().text);
	const float vw = val.empty() ? 0 : TextW(val, 13, REG);
	Txt(t, RectF(r.X + 44, r.Y, r.Width - 44 - 30 - vw, r.Height), 14, SEMI, M().text);
	if (vw > 0) Txt(val, RectF(r.GetRight() - 34 - vw, r.Y, vw + 4, r.Height), 13, REG, M().soft);
	Icon(L"\uE76C", RectF(r.GetRight() - 26 + 2 * Anim(id + L"~h", hoverId == id ? 1.f : 0.f, 170), r.Y, 14, r.Height), 10, M().soft);
	Ring(id, r, 12);
	Add(id, r, fn);
}
static void NvLineOn(const std::wstring &id, RectF r, const wchar_t *icon, const std::wstring &t, bool on, std::function<void()> fn)
{
	Hover(id, r, 12);
	Glow(id, r, 12, on);
	Icon(icon, RectF(r.X + 10, r.Y, 22, r.Height), 15, M().text);
	Txt(t, RectF(r.X + 44, r.Y, r.Width - 44 - 64, r.Height), 14, SEMI, M().text);
	Switch(id, RectF(r.X, r.Y, r.Width - 8, r.Height), on);
	Ring(id, r, 12);
	Add(id, r, fn);
}
static void NvLive(RectF r)
{
	NvHead(NB_LIVE, r, 0);
	NvBare bare;
	if (platCfg >= 0 && platSide) platSide = false;
	const float foot = 5 * 42.f + 8, y = r.Y + 48;
	TitlePanel(RectF(r.X, y, r.Width, titH));
	const bool room = r.Height - 48 - titH - foot > 150;
	PlatPanel(RectF(r.X, y + titH - 4, r.Width, r.GetBottom() - y - titH + 4 - (room ? foot : 50)));
	const float x = r.X + 12, w = r.Width - 24;
	float fy = r.GetBottom() - (room ? foot : 50);
	if (room) {
		NvLine(L"nvatraso", RectF(x, fy, w, 42), L"\uE916", L"Atraso da live", DelayText(), MenuDelay); fy += 42;
		NvLineOn(L"nvteste", RectF(x, fy, w, 42), L"\uE7B3", L"Testar sem aparecer", liveTest, [] { if (AnyLive()) return; liveTest = !liveTest; Say(liveTest ? L"Teste ligado: só a Twitch recebe, e ninguém vê." : L"Teste desligado: a próxima live é de verdade."); Redraw(); }); fy += 42;
		NvLine(L"nvconv", RectF(x, fy, w, 42), L"\uE716", L"Convidados", L"", [] { Go(PG_GUEST); }); fy += 42;
		NvLine(L"nvdash", RectF(x, fy, w, 42), L"\uE9D2", L"Painel da live", L"", [] { Go(PG_DASH); }); fy += 42;
	}
	const Qual q = LiveQual();
	NvLine(L"nvtransm", RectF(x, fy, w, 42), L"\uE713", L"Qualidade e chaves", std::to_wstring(q.h) + L"p " + std::to_wstring(q.fps), [] { Go(PG_LIVE); });
}
// ---------- números ----------
static void NvUseRows(RectF r)
{
	const auto v = UseCells(true);
	const auto see = ViewPlats();
	const int n = (int)v.size() + !see.empty();
	const float rh = min(52.f, r.Height / n);
	float y = r.Y;
	if (!see.empty()) {
		Icon(L"\uE716", RectF(r.X + 6, y, 22, rh), 15, M().text);
		Txt(L"Pessoas na live", RectF(r.X + 38, y, r.Width - 110, rh), 14, SEMI, M().text);
		rawText = true;
		Txt(ViewText(ViewAll(see)), RectF(r.X, y, r.Width - 6, rh), 15, SEMI, M().text, 2);
		rawText = false;
		y += rh;
	}
	static const wchar_t *IC[] = {L"\uE950", L"\uE7F4", L"\uE964", L"\uE9D9", L"\uE774"};
	for (size_t i = 0; i < v.size(); i++, y += rh) {
		const auto &c = v[i];
		const DWORD ink = c.bad == 2 ? M().live : c.bad ? M().warn : M().text;
		Icon(IC[min<size_t>(i, 4)], RectF(r.X + 6, y, 22, rh), 15, M().text);
		Txt(c.bit == 2 ? L"Processador" : c.bit == 4 ? L"Placa de vídeo" : c.t, RectF(r.X + 38, y, r.Width - 130, rh), 14, SEMI, M().text);
		Txt(c.v, RectF(r.X, y, r.Width - 6, rh), 14, SEMI, ink, 2);
		if (c.bit == 2 || c.bit == 4) {
			const float p = min(1.f, max(0.f, (float)_wtof(c.v.c_str()) / 100.f)), k = Anim(L"nvuse" + std::to_wstring(i), p, 700);
			Fill(RectF(r.X + 38, y + rh - 9, r.Width - 44, 4), 2, M().raised);
			if (k > .01f) Fill(RectF(r.X + 38, y + rh - 9, max(4.f, (r.Width - 44) * k), 4), 2, c.bad ? ink : SelBg());
		}
	}
}
static void NvUse(RectF r)
{
	NvHead(NB_USE, r, 0);
	useRect = r;
	NvUseRows(RectF(r.X + 14, r.Y + 54, r.Width - 28, r.Height - 54 - 56));
	NvWord(L"consumo", RectF(r.X + 14, r.GetBottom() - 50, r.Width - 28, 38), L"Ver tudo e escolher", L"\uE9D9", UseOpen, true);
}
static void NvSrc(RectF r)
{
	if (picker) { NvBare b; PickPanel(r); return; }
	const bool rest = SceneCur() == 3;
	const float foot = rest ? 0.f : 50.f;
	NvBare b;
	Sources(RectF(r.X, r.Y, r.Width, r.Height - foot), r.Y + 14);
	if (rest) return;
	const float w = (r.Width - 32) / 2, y = r.GetBottom() - 48;
	NvWord(L"nvtroca", RectF(r.X + 12, y, w, 38), L"Transição", L"\uE8AB", [] { confTab = 10; Go(PG_CONF); });
	const RectF q(r.X + 20 + w, y, w, 38);
	Fill(q, 19, cfg.two ? SelBg() : NvPill());
	if (!cfg.two) Hover(L"doislados", q, 19);
	Icon(L"\uE89F", RectF(q.X + 14, q.Y, 18, 38), 14, cfg.two ? SelFg() : M().text);
	Txt(L"Modo estúdio", RectF(q.X + 40, q.Y, q.Width - 48, 38), 13.5f, SEMI, cfg.two ? SelFg() : M().text);
	Ring(L"doislados", q, 19);
	Add(L"doislados", q, [] { TwoSet(!cfg.two); });
}

// ---------- blocos ----------
static int nvPop, nvPopB = 0; // a janelinha aberta e de que bloco ela fala
static RectF nvPopAt, nvPopR;
static int nvDrag = -1, nvOverB = -1, nvOverS = -1, nvOverI = 0; // o bloco na mão e onde ele vai cair
static wchar_t nvDragI = 0; // o ícone da barra na mão
static int nvPreTo = -1; // a prévia está na mão: 0 a 2 é o lado, mais 4 se for embaixo
static RectF nvHomeR; // a área da tela inicial
static int nvRailAt; // a beirada de agora: 0 esquerda, 1 direita, 2 em cima, 3 embaixo
static bool NvUpright() { return CH > CW * 1.05f; }
static int &NvRailCfg() { return NvUpright() ? cfg.nvRailUp : cfg.nvRail; } // em pé, a barra tem o lugar dela: no topo, até a pessoa mudar
static int nvBarTo = -1; // a barra inteira está na mão: para que beirada ela vai
static void NvItemGo(wchar_t k);
static RectF nvMark;
static PointF nvMouse;
static std::map<std::wstring, PointF> nvWay; // para que lado cada coisa vai embora
static void NvPop(int p, RectF at, int b = 0)
{
	if (nvPop == p && nvPopB == b) p = POP_NONE;
	nvPop = p; nvPopAt = at; nvPopB = b;
	Redraw();
}
static void NvPopEnd() { if (!nvPop) return; if (naming == NAME_HEX) naming = -1; nvPop = POP_NONE; SetFocus(wnd); SaveCfg(); Redraw(); }
static void NvEdit(bool on) { if (on && NvShut()) return; nvPop = POP_NONE; picker = 0; if (on && (page != PG_STUDIO || fxOn || nvOneTab)) Go(PG_STUDIO); nvEdit = on; Redraw(); }
// Clicar na barra troca o bloco da esquerda. O mesmo ícone de novo esconde o bloco.
static void NvPick(int b)
{
	const bool home = page == PG_STUDIO && !fxOn && !nvOneTab;
	if (!home) Go(PG_STUDIO);
	picker = 0;
	NvLoad();
	int s, i;
	if (CW < 600) { nvTab = b == 4 ? 0 : !b ? 1 : b == 1 ? 2 : 100 + b; Redraw(); return; }
	if (NvFind(b, s, i)) { if (home && !cfg.nvLock) NvTake(b); else NvPulse(b); return; }
	NvAdd(b);
}
static void NvLockSet(bool on)
{
	cfg.nvLock = on;
	if (on) { nvEdit = false; nvPop = POP_NONE; picker = srcOpen = 0; if (framing) FrameEnd(); }
	SaveCfg();
	Say(on ? L"Trancado no lugar." : L"Solto para mover.");
	Redraw();
}
static void NvPutMenu()
{
	if (NvShut()) return;
	MenuB b;
	b.head(L"Blocos da tela");
	auto put = [&](int to, int p) { b.live(to, NvName(p), [p] { if (NvHas(p)) NvTake(p); else NvAdd(p); }, [p] { return NvHas(p); }); };
	for (int p : std::initializer_list<int>{0, NB_SRC, 1, NB_LIVE, 2, 3, 4, NB_USE}) put(b.m, p);
	for (int p = HOST0; p < PAN_N; p++) if (HOSTS[p - HOST0].tab < 0) put(b.m, p);
	const int o = b.sub(L"Opções");
	for (int p = HOST0; p < PAN_N; p++) if (HOSTS[p - HOST0].tab >= 0) put(o, p);
	b.line();
	if (CW >= 600) b.add(b.m, L"Organizar os blocos", [] { NvEdit(true); });
	b.add(b.m, L"Voltar ao padrão", NvReset);
	b.show();
}
static void NvMenu(int s)
{
	if (LockedMenu([s](MenuB &b) { // só o que é de usar
		if (s == 1) b.add(b.m, L"Abrir a página inteira", [] { Go(PG_SOUND); });
		else if (s == 2 || s == 3 || s == NB_LIVE) {
			b.add(b.m, L"Mostrar o título na live", [] { cfg.showTitle = !cfg.showTitle; ApplyScene(); }, cfg.showTitle);
			b.add(b.m, L"Qualidade e chaves", [] { Go(PG_LIVE); });
			b.add(b.m, L"Abrir a pasta dos vídeos", [] { OpenDir(RecDir()); });
		} else if (s == 4) b.add(b.m, L"Mostrar o chat na live", [] { cfg.showChat = !cfg.showChat; ApplyScene(); }, cfg.showChat);
		else if (s && s != NB_SRC && s != NB_USE) b.add(b.m, L"Abrir a página inteira", [s] { SecGo(SecOf(s)); });
	})) return;
	MenuB b;
	if (s == 1) { b.add(b.m, L"Adicionar som", MenuAddSound); b.add(b.m, L"Barras em pé", [] { cfg.nvUp = !cfg.nvUp; }, cfg.nvUp); b.add(b.m, L"Abrir a página inteira", [] { Go(PG_SOUND); }); }
	else if (!s || s == NB_SRC) {
		b.add(b.m, L"Nova cena", SceneAsk);
		NvSceneAsItems(b);
		b.add(b.m, L"Adicionar à cena", [] { NvAdd(NB_SRC); OpenPicker(3); });
		b.add(b.m, L"Escolher a tela", [] { NvAdd(NB_SRC); SrcOpen(1, false); });
		b.add(b.m, L"Escolher a webcam", [] { NvAdd(NB_SRC); SrcOpen(2, false); });
		b.add(b.m, L"Transições", [] { confTab = 10; Go(PG_CONF); });
	} else if (s == 2 || s == 3 || s == NB_LIVE) {
		b.add(b.m, L"Mostrar o título na live", [] { cfg.showTitle = !cfg.showTitle; ApplyScene(); }, cfg.showTitle);
		b.add(b.m, L"Adicionar plataforma", PlatAddMenu);
		b.add(b.m, L"Qualidade e chaves", [] { Go(PG_LIVE); });
		b.add(b.m, L"Abrir a pasta dos vídeos", [] { OpenDir(RecDir()); });
	} else if (s == 4) {
		b.add(b.m, L"Mostrar o chat na live", [] { cfg.showChat = !cfg.showChat; ApplyScene(); }, cfg.showChat);
		b.add(b.m, L"Bot do chat", BotGo);
	} else if (s == NB_USE) b.add(b.m, L"Ver tudo e escolher", UseOpen);
	else b.add(b.m, L"Abrir a página inteira", [s] { SecGo(SecOf(s)); });
	b.line();
	b.add(b.m, L"Cor do bloco", [s] { DyePick(NvKey(s)); for (auto &q : nvAt) if (q.b == s) nvPopAt = q.r; nvPop = POP_COLOR; nvPopB = s; });
	if (s < PAN_N) SizeMenu(b, s);
	int c, i;
	if (NvFind(s, c, i)) {
		const int w = b.sub(L"Trocar de lugar com"), v = b.sub(L"Mover");
		for (auto &t : nvB) for (int k : t) if (k != s) b.add(w, NvName(k), [s, k] { NvSwap(s, k); });
		b.add(v, L"Esquerda", [s] { NvPut(s, 0, 99); });
		b.add(v, L"Embaixo", [s] { NvPut(s, 1, 99); });
		b.add(v, L"Direita", [s] { NvPut(s, 2, 99); });
	}
	b.add(b.m, L"Adicionar bloco", NvPutMenu);
	if (CW >= 600) b.add(b.m, L"Organizar os blocos", [] { NvEdit(true); });
	b.line();
	b.add(b.m, L"Esconder este bloco", [s] { NvTake(s); });
	b.add(b.m, L"Trancar os painéis", [] { NvLockSet(true); });
	b.show();
}
// Conteúdo mais estreito do que precisa: desenha num tamanho maior e encolhe.
static void NvFit(RectF b, float s, std::function<void(RectF)> fn)
{
	if (fabsf(s - 1) < .005f) { fn(b); return; }
	const GraphicsState gs = G->Save();
	G->SetClip(b, CombineModeIntersect);
	G->TranslateTransform(b.X, b.Y);
	G->ScaleTransform(s, s);
	const RectF seen = dirty;
	const bool tw = tiles, z0 = zoneOn;
	const float zx = zoneX, zy = zoneY, zs = zoneS;
	dirty.Intersect(b);
	dirty = RectF((dirty.X - b.X) / s, (dirty.Y - b.Y) / s, dirty.Width / s, dirty.Height / s);
	tiles = false;
	zoneOn = true; zoneX = b.X; zoneY = b.Y; zoneS = s;
	const size_t from = hits.size(), fs = sndSpots.size(), fm = meterRects.size();
	const RectF sa = sndArea, pa = platArea, fa = confArea, la = liveArea, ga = gArea, ca = chatR, ta = nvTileView;
	bool pv[5];
	for (int i = 0; i < 5; i++) pv[i] = preVisible[i];
	fn(RectF(0, 0, b.Width / s, b.Height / s));
	auto out = [&](RectF r) { return RectF(b.X + r.X * s, b.Y + r.Y * s, r.Width * s, r.Height * s); };
	for (size_t i = from; i < hits.size(); i++) {
		Hit &h = hits[i];
		h.r = out(h.r);
		if (h.grab) { auto g = h.grab; h.grab = [g, b, s](float x, float y) { g((x - b.X) / s, (y - b.Y) / s); }; }
	}
	for (int i = 0; i < 5; i++) if (preVisible[i] && !pv[i]) preRect[i] = out(preRect[i]);
	for (size_t i = fs; i < sndSpots.size(); i++) sndSpots[i].first = out(sndSpots[i].first);
	for (size_t i = fm; i < meterRects.size(); i++) meterRects[i] = out(meterRects[i]);
	auto moved = [](const RectF &p, const RectF &q) { return p.X != q.X || p.Y != q.Y || p.Width != q.Width || p.Height != q.Height; };
	if (moved(sa, sndArea)) sndArea = out(sndArea);
	if (moved(pa, platArea)) platArea = out(platArea);
	if (moved(fa, confArea)) confArea = out(confArea); // onde a rodinha vale
	if (moved(la, liveArea)) liveArea = out(liveArea);
	if (moved(ga, gArea)) gArea = out(gArea);
	if (moved(ca, chatR)) chatR = out(chatR);
	if (moved(ta, nvTileView)) nvTileView = out(nvTileView);
	zoneOn = z0; zoneX = zx; zoneY = zy; zoneS = zs;
	tiles = tw;
	dirty = seen;
	G->Restore(gs);
}
static void NvInside(int b, RectF r)
{
	switch (b) {
	case 0: NvScenes(r); return;
	case 1: NvSound(r); return;
	case NB_SRC: NvSrc(r); return;
	case NB_LIVE: NvLive(r); return;
	case NB_USE: NvUse(r); return;
	}
	NvBare bare;
	headPad = 0;
	if (b == 2) TitlePanel(r);
	else if (b == 3) PlatPanel(r);
	else if (b == 4) ChatPanel(r);
	else HostPanel(b, r);
}
static void NvSeek(float x, float y);
// O Windows tirou o mouse no meio do arraste: tudo volta como estava.
static void NvStop()
{
	if (nvDrag < 0 && !nvDragI && nvBarTo < 0) return;
	nvDrag = nvOverB = nvOverS = nvBarTo = -1;
	nvDragI = 0;
	ShowWindow(liftW, SW_HIDE);
	Redraw();
}
static void NvGrab(int b, float x, float y, RectF from = RectF())
{
	nvMouse = PointF(x, y);
	if (nvDrag < 0) {
		if (hypotf(x - slotDown.X, y - slotDown.Y) < 5) return;
		if (from.Width > 0) LiftStart(from, min(22.f, from.Height / 2)); // um bloco guardado, que ainda não está na tela
		for (auto &q : nvAt) if (q.b == b) LiftStart(q.r, 22);
		nvDrag = b;
		nvPop = POP_NONE;
	}
	NvSeek(x, y);
	POINT c{Px(x), Px(y)};
	ClientToScreen(wnd, &c);
	SetWindowPos(liftW, nullptr, c.x - liftAt.x, c.y - liftAt.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	Redraw();
}
static void NvBlock(int b, RectF to, int side, int at)
{
	const std::wstring id = L"bl" + std::to_wstring(b);
	if (to.Width < 40 || to.Height < 40) return;
	const RectF r = NvSlide(id, to);
	const PointF w = side == 0 ? PointF(-26, 0) : side == 1 ? PointF(0, 26) : PointF(26, 0);
	nvNow[id] = to;
	nvWay[id] = w;
	nvAt.push_back({b, side, at, to});
	if (b < PAN_N) slotR[b] = r;
	if (b == NB_LIVE) slotR[3] = r;
	// Pegar pelo título leva o bloco. Na mão ele também precisa estar aqui, senão o mouse perde o bloco no primeiro passo.
	Hit hold{RectF(r.X, r.Y, r.Width, 50), nullptr, nullptr, 0, L"pegab" + std::to_wstring(b)};
	hold.grab = [b](float x, float y) { NvGrab(b, x, y); };
	if (!cfg.nvLock) hits.push_back(hold);
	if (nvDrag == b) { // está na mão: o lugar dele fica marcado
		Fill(r, 22, Fade(M().panel | 0xFF000000, .45f));
		RectF q = r;
		q.Inflate(-1, -1);
		Dashed(q, 22, M().faint, 1.6f);
		return;
	}
	NvIn in(id, r, w.X, w.Y, nvLast.empty() ? 60.f + 70 * (side * 2 + at) : 0.f);
	const InPan here(b < PAN_N ? b : -1);
	Dye dye(NvKey(b));
	Panel(r);
	{
		const size_t from = hits.size();
		Region was;
		G->GetClip(&was);
		G->SetClip(r, CombineModeIntersect);
		NvFit(r, b < PAN_N ? PanS(b) : 1.f, [b](RectF q) { NvInside(b, q); });
		G->SetClip(&was);
		HitClip(from, r);
		if (nvEdit) hits.resize(from);
	}
	if (nvPulse == b) {
		const float t = Prog(nvPulseAt, 900);
		if (t < 1) { moving = true; RectF q = r; const float k = 3 * NvEase(t) - 1; q.Inflate(k, k); Stroke(q, 22 + k, Fade(A().bg, sinf(3.1416f * t)), 2.5f); }
		else nvPulse = -1;
	}
	if (nvEdit) {
		for (int i = 0; i < E_COUNT; i++) if (editBox[i].IntersectsWith(r)) editSeen[i] = false;
		Fill(r, 22, Fade(M().panel | 0xFF000000, .5f));
		const std::wstring g = L"pegab" + std::to_wstring(b), x = L"nvtira" + std::to_wstring(b);
		hits.back().r = r;
		Hover(g, r, 22);
		RectF q = r;
		q.Inflate(-1.5f, -1.5f);
		Dashed(q, 21, M().faint, 1.6f);
		const float pw = min(r.Width - 24, TextW(NvName(b), 15, SEMI) + 62);
		const RectF t(r.X + (r.Width - pw) / 2, r.Y + r.Height / 2 - 20, pw, 40);
		Fill(t, 20, SelBg());
		for (int i = 0; i < 6; i++) Fill(RectF(t.X + 18 + (i & 1) * 6.f, t.Y + 12 + (i / 2) * 6.f, 3, 3), 1.5f, SelFg());
		Txt(NvName(b), RectF(t.X + 38, t.Y, pw - 46, 40), 15, SEMI, SelFg());
		NvRound(x, RectF(r.GetRight() - 46, r.Y + 12, 34, 34), L"\uE711", false, [b] { NvTake(b); }, 12);
	}
}
// Onde o bloco na mão vai cair: no meio de outro, troca; numa beirada, entra ao lado.
static void NvSeek(float x, float y)
{
	nvOverB = nvOverS = nvPreTo = -1;
	if (nvDrag == NB_PRE) {
		const RectF a = nvHomeR, p = nvPreR;
		if (!a.Contains(x, y)) return;
		const float u = (x - a.X) / a.Width, v = (y - a.Y) / a.Height;
		const size_t n = nvB[0].size() + nvB[2].size();
		const bool up = CH > CW * 1.05f, tall = up && cfg.view == 1 && !cfg.two; // com a janela em pé, a prévia vertical só troca de lado
		const bool low = tall ? u < .5f : v > (cfg.nvFlip ? .3f : .8f);
		const int at = up || !n ? NvPreSpot() : n < 2 ? (u < .5f ? 0 : 2) : u < .34f ? 0 : u < .66f ? 1 : 2;
		nvPreTo = at + (low ? 4 : 0);
		nvMark = tall ? RectF(low ? a.X : a.GetRight() - p.Width, a.Y, p.Width, p.Height) : RectF(up || !at ? a.X : at == 1 ? a.X + (a.Width - p.Width) / 2 : a.GetRight() - p.Width, low ? a.GetBottom() - p.Height : a.Y, p.Width, p.Height);
		return;
	}
	for (auto &q : nvAt) if (q.b != nvDrag && q.r.Contains(x, y)) {
		const bool row = q.side == 1 && !(CH > CW) && (cfg.view != 1 || cfg.two);
		const float t = row ? (x - q.r.X) / q.r.Width : (y - q.r.Y) / q.r.Height;
		nvMark = q.r;
		int s, i;
		const bool in = NvFind(nvDrag, s, i);
		if (in && t > .16f && t < .84f) { nvOverB = q.b; return; }
		nvOverS = q.side;
		nvOverI = q.at + (t > .5f);
		if (row) { nvMark.Width /= 2; if (t > .5f) nvMark.X += nvMark.Width; }
		else { nvMark.Height /= 2; if (t > .5f) nvMark.Y += nvMark.Height; }
		return;
	}
	if (nvPreR.Contains(x, y)) {
		const float u = (x - nvPreR.X) / nvPreR.Width, v = (y - nvPreR.Y) / nvPreR.Height;
		nvMark = nvPreR;
		if (v > .66f) { nvOverS = 1; nvMark.Y += nvMark.Height * .66f; nvMark.Height *= .34f; }
		else if (u < .5f) { nvOverS = 0; nvMark.Width *= .3f; }
		else { nvOverS = 2; nvMark.X += nvMark.Width * .7f; nvMark.Width *= .3f; }
		nvOverI = 99;
	}
}
static void NvDrop(const std::wstring &id0)
{
	const std::wstring id = Bare(id0);
	const float x = nvMouse.X, y = nvMouse.Y;
	if (nvDrag >= 0) {
		const int b = nvDrag;
		nvDrag = -1;
		ShowWindow(liftW, SW_HIDE);
		if (b == NB_PRE) { if (nvPreTo >= 0) NvPreAt(nvPreTo & 3, nvPreTo > 3); }
		else if (nvOverB >= 0) NvSwap(b, nvOverB); else if (nvOverS >= 0) NvPut(b, nvOverS, nvOverI);
		nvOverB = nvOverS = nvPreTo = -1;
		Redraw();
		return;
	}
	if (id == L"nvmove") { NvPreMenu(); return; }
	if (nvDragI) { nvDragI = 0; NvBarSave(); return; }
	if (id == L"nvbarra") {
		if (nvBarTo >= 0 && nvBarTo != nvRailAt) { NvRailCfg() = nvBarTo; SaveCfg(); }
		nvBarTo = -1;
		Redraw();
		return;
	}
	if (!id.compare(0, 3, L"nvi") && id.size() == 4) if (NvIconOf(id[3])) { NvItemGo(id[3]); return; }
	if (!id.compare(0, 8, L"nvguarda")) { NvAdd(_wtoi(id.c_str() + 8)); return; }
}

// ---------- a barra ----------
// Um lugar só para navegar: cada botão tem nome e abre sempre a mesma coisa. A pessoa escolhe o que aparece e em que beirada ela fica.
static std::wstring nvShown; // os que couberam; o resto aparece em Mais
static bool NvAtPage(const NvIcon &q)
{
	const bool set = page != PG_STUDIO || fxOn;
	if (q.k == L'h') return !set && !nvOneTab;
	if (q.k == L'o') return !set && nvOneTab;
	if (q.kind == 1) return set && !fxOn && SecAt() == q.v;
	if (q.k != L'j' || !set) return false;
	if (!fxOn) for (wchar_t c : nvShown) if (const NvIcon *o = NvIconOf(c)) if (o->kind == 1 && SecAt() == o->v) return false;
	return true;
}
static bool NvFrost() { return !cfg.solid && !cfg.contrast && (cfg.mode == 6 || cfg.mode == 7); } // o app está de vidro, mesmo com este bloco pintado
static bool NvLit(const NvIcon &q) // ligado, para os que são de ligar e desligar
{
	if (q.kind == 2) return NvOn(q.v);
	return q.k == L'o' ? cfg.one : q.k == L'g' ? nvEdit : q.k == L'm' ? cfg.voice : q.k == L'y' ? appFull : q.k == L'z' ? cfg.hideApp : q.k == L'G' ? NvFrost() : false;
}
static const wchar_t *NvIconPic(const NvIcon &q) { return q.k == L'd' && !AppDark() ? L"\uE708" : q.icon; }
static const wchar_t *NvIconName(const NvIcon &q) { return q.k == L'd' && !AppDark() ? L"Escuro" : q.t; }
// O fundo do app: o que está atrás da janela aparecendo embaçado, ou uma cor só. Cada lado lembra do tema em que estava.
static void NvGlass()
{
	const bool on = NvFrost();
	cfg.sysMode = false;
	if (on) {
		cfg.nvGlass = cfg.mode;
		const int m = cfg.nvFlat & 255, b = (cfg.nvFlat >> 8 & 0xFFFFF) - 1;
		cfg.solid = cfg.nvFlat >> 28 & 1; cfg.contrast = cfg.nvFlat >> 29 & 1;
		if (b >= 0 && (b < BLEND_N || MyAt(b))) BlendSet(b);
		else { cfg.blend = -1; SetMode(m >= MODE_N || ((m == 6 || m == 7) && !cfg.solid && !cfg.contrast) ? m == 7 : m); }
	} else {
		cfg.nvFlat = cfg.mode | (cfg.blend + 1) << 8 | (cfg.solid ? 1 << 28 : 0) | (cfg.contrast ? 1 << 29 : 0);
		cfg.solid = cfg.contrast = false;
		cfg.blend = -1;
		SetMode(cfg.nvGlass == 7 ? 7 : 6);
	}
	SaveCfg();
	Say(on ? L"Fundo embaçado desligado." : L"Fundo embaçado ligado.");
}
static void NvItemGo(wchar_t k)
{
	const NvIcon *q = NvIconOf(k);
	if (!q) return;
	nvPop = POP_NONE;
	if (k != L'g' && nvEdit) nvEdit = false;
	if (q->kind == 2) { // um bloco da tela inicial: aparece ou some
		if (page != PG_STUDIO || fxOn || nvOneTab) { Go(PG_STUDIO); if (NvOn(q->v)) { NvPulse(q->v); return; } }
		if (NvHas(q->v)) NvTake(q->v); else NvAdd(q->v);
		return;
	}
	switch (k) {
	case L'h': Go(PG_STUDIO); break;
	case L'o': Go(PG_STUDIO); nvOneTab = true; break;
	case L'j': if (page == PG_STUDIO || fxOn) Go(PG_LIVE); else { Go(PG_CONF); confTab = 0; confOff = 0; } nvList = CW < 600; break;
	case L'f': Coffee(); break;
	case L'a': HelpGo(); break;
	case L'q': DotGo(-3); break;
	case L'g': NvEdit(!nvEdit); break;
	case L'm': VoiceToggle(); break;
	case L'd': cfg.sysMode = false; DarkSet(!AppDark()); SaveCfg(); break;
	case L'y': AppFull(!appFull); break;
	case L'z': if (HideApp(!cfg.hideApp)) Say(cfg.hideApp ? L"O Belero Stream não aparece na live." : L"O Belero Stream aparece na live."); break;
	case L'G': NvGlass(); break;
	case L'+': NvPutMenu(); break;
	case L'@': Feedback(); break;
	default: SecGo(q->v);
	}
	Redraw();
}
// A barra é uma cápsula: as pontas têm o mesmo centro da primeira e da última bolinha, com a mesma folga em volta.
static const float NB_D = 48, NB_PAD = 8, NB_T = NB_D + 2 * NB_PAD, NB_STEP = 56;
static void NvPill(RectF r) { panRad = min(r.Width, r.Height) / 2; Panel(r); panRad = 0; }
// Só o ícone, numa bolinha; o nome aparece ao passar o mouse. sel: a página em que a pessoa está; lit: ligado.
static void NvCell(const std::wstring &id, RectF q, const wchar_t *icon, float sel, bool lit, DWORD tint, bool face)
{
	Shrink z(id, q);
	if (sel < .5f) Hover(id, q, NB_D / 2);
	const DWORD ink = Mix(M().text, SelFg(), sel);
	if (face && (MeFace() || !MeName().empty())) { RectF c = q; c.Inflate(-4, -4); DotFace(c); } // a foto da pessoa; sem conta, o ícone
	else Icon(icon, q, 19 * Pop(id), tint && sel < .5f ? tint : ink);
	const float on = Anim(id + L"~lig", lit ? 1.f : 0.f, 220);
	if (on > .01f) { const float d = 7 * on; Fill(RectF(q.GetRight() - 14 - d / 2, q.Y + 12 - d / 2, d, d), d / 2, A().bg | 0xFF000000); }
	Ring(id, q, NB_D / 2);
}
static void NvLiveButton(RectF r);
static void NvRail(RectF r)
{
	const bool low = nvRailAt > 1;
	NvLoad();
	NvBarLoad();
	struct E { std::wstring id; const wchar_t *icon; std::function<void()> fn; bool on; DWORD tint; };
	std::vector<E> end;
	if (verSt) end.push_back({L"novav", L"\uE896", [] { Go(PG_CONF); confTab = 0; confOff = 0; Redraw(); }, false, M().live});
	const bool zera = page == PG_STUDIO && !fxOn && !nvOneTab && !cfg.nvLock && !NvPlain(); // algum painel mudou: voltar tudo ao padrão fica logo antes dos ajustes
	const int nl = 7 + zera;
	end.push_back({L"nvmais", L"\uE712", nullptr, nvPop == POP_MORE || nvPop == POP_BAR, 0});
	// Quem não cabe vai para Mais: as bolinhas nunca encolhem, para as pontas continuarem encaixando.
	// Os da live ficam na outra ponta, com um respiro antes: do fim para o começo, entrar ao vivo, gravar, clipar, pausar, um monitor, claro ou escuro, ajustes e voltar ao padrão.
	const float gapL = 16, full = (low ? r.Width : r.Height) - 2 * NB_PAD - NB_D - gapL;
	const int fit = max(1, (int)(full / (NB_D + 2)) + 1 - (int)end.size() - nl);
	nvShown = nvOrd.substr(0, fit);
	if (!nvShown.empty() && nvShown.find(L'h') == nvShown.npos && nvOrd.find(L'h') != nvOrd.npos) nvShown.back() = L'h'; // em janela baixa, o Início nunca vai para Mais
	const int n = (int)nvShown.size(), all = n + (int)end.size() + nl;
	const bool span = low && NvUpright(); // em pé, ela ocupa a largura toda e reparte o espaço por igual
	const float step = min(span ? 9e3f : NB_STEP, full / max(1, all - 1));
	const RectF row = r;
	if (low && !span) { const float w = 2 * NB_PAD + NB_D + gapL + (all - 1) * step; r = RectF(r.X + (r.Width - w) / 2, r.Y, w, r.Height); } // deitada, ela tem o tamanho do que tem dentro
	const RectF to = r;
	r = NvSlide(L"barrai", r);
	nvRailR = r;
	nvNow[L"barrai"] = to;
	nvWay[L"barrai"] = nvRailAt == 3 ? PointF(0, 26) : nvRailAt == 2 ? PointF(0, -26) : PointF(nvRailAt ? 26.f : -26.f, 0);
	NvIn in(L"barrai", r, nvWay[L"barrai"].X, nvWay[L"barrai"].Y);
	Dye dye(L"barra");
	NvPill(r);
	slotR[P_NAV] = navR = r;
	if (!cfg.nvLock) { // pelo fundo, a barra inteira muda de beirada
		Hit h{low ? row : r, nullptr, nullptr, 0, L"nvbarra"};
		h.grab = [](float x, float y) {
			nvMouse = PointF(x, y);
			if (nvBarTo < 0 && hypotf(x - slotDown.X, y - slotDown.Y) < 12) return;
			const float d[] = {x, CW - x, y, CH - y};
			nvBarTo = (int)(std::min_element(d, d + 4) - d);
			Redraw();
		};
		hits.push_back(h);
	}
	auto at = [&](float i) { const float p = NB_PAD + i * step; return low ? RectF(r.X + p, r.Y + NB_PAD, NB_D, NB_D) : RectF(r.X + NB_PAD, r.Y + p, NB_D, NB_D); };
	auto wide = [&](RectF q) { const float k = (step - NB_D) / 2; q.Inflate(low ? k : NB_PAD, low ? NB_PAD : k); return q; }; // onde o clique vale: sem buraco entre uma e outra
	int sel = -1;
	for (int i = 0; i < n; i++) if (const NvIcon *q = NvIconOf(nvShown[i])) if (NvAtPage(*q)) { sel = i; break; }
	// A marca do escolhido corre de um botão para o outro, esticando no caminho.
	const float see = Anim(L"nvbar~v", sel >= 0 ? 1.f : 0.f, 220);
	static float last;
	if (sel >= 0) last = (float)sel;
	const float p0 = Anim(L"nvbar~a", last, 240), p1 = Anim(L"nvbar~b", last, 420), a = min(p0, p1), z = max(p0, p1);
	if (see > .01f) {
		RectF u;
		const RectF ra = at(a), rz = at(z);
		RectF::Union(u, ra, rz);
		u.Inflate(-NB_D / 2 * (1 - see), -NB_D / 2 * (1 - see));
		Fill(u, NB_D / 2 * see, SelBg());
	}
	for (int i = 0; i < n; i++) {
		const NvIcon &q = *NvIconOf(nvShown[i]);
		const std::wstring id = std::wstring(L"nvi") + q.k;
		float p = Anim(L"nvp" + id, (float)i, 240);
		if (nvDragI == q.k) p = min(n - 1.f, max(0.f, ((low ? nvMouse.X - r.X : nvMouse.Y - r.Y) - NB_PAD - NB_D / 2) / step));
		const RectF c = at(p);
		NvCell(id, c, NvIconPic(q), see * max(0.f, 1 - fabsf(p1 - (float)i)), NvLit(q), q.k == L'f' ? CafeTone() : 0, q.k == L'q');
		Hit h{wide(c), [id] { NvDrop(id); }, nullptr, 0, id};
		if (!cfg.nvLock) h.grab = [k = q.k, low, r, step, n](float x, float y) {
			nvMouse = PointF(x, y);
			if (!nvDragI) { if (hypotf(x - slotDown.X, y - slotDown.Y) < 7) return; nvDragI = k; }
			const int to = min(n - 1, max(0, (int)(((low ? x - r.X : y - r.Y) - NB_PAD) / step)));
			const size_t was = nvOrd.find(nvDragI);
			if (was != nvOrd.npos && (int)was != to) { nvOrd.erase(was, 1); nvOrd.insert(to, 1, nvDragI); }
			Redraw();
		};
		hits.push_back(h);
	}
	for (size_t i = 0; i < end.size(); i++) { // logo depois deles, sempre à mão
		const E &e = end[i];
		const RectF c = at((float)n + i);
		const float on = Anim(e.id + L"~on", e.on ? 1.f : 0.f, 220);
		if (on > .01f) { RectF u = c; u.Inflate(-NB_D / 2 * (1 - on), -NB_D / 2 * (1 - on)); Fill(u, NB_D / 2 * on, SelBg()); }
		NvCell(e.id, c, e.icon, on, false, e.tint, false);
		Add(e.id, wide(c), e.fn ? e.fn : [c] { if (nvPop == POP_BAR) NvPopEnd(); else NvPop(POP_MORE, nvRailAt > 1 ? c : RectF(nvRailR.X, c.Y - 200, nvRailR.Width, c.Height)); });
	}
	auto live = [&](int k) { const float p = NB_PAD + NB_D + k * step; return low ? RectF(r.GetRight() - p, r.Y + NB_PAD, NB_D, NB_D) : RectF(r.X + NB_PAD, r.GetBottom() - p, NB_D, NB_D); };
	{ // o risquinho que separa os dois grupos
		const RectF c0 = live(6);
		const float go = Anim(L"nvzera~v", zera ? 1.f : 0.f, 260) * step;
		const RectF c(c0.X - (low ? go : 0), c0.Y - (low ? 0 : go), NB_D, NB_D);
		const float d = (step - NB_D + gapL) / 2 + 1;
		Fill(low ? RectF(c.X - d, c.Y + 12, 2, NB_D - 24) : RectF(c.X + 12, c.Y - d, NB_D - 24, 2), 1, M().faint);
	}
	auto act = [&](int k, const wchar_t *id, const wchar_t *icon, bool on, bool hot, std::function<void()> fn) {
		const RectF c = live(k);
		Shrink z(id, c);
		const float v = Anim(std::wstring(id) + L"~on", on ? 1.f : 0.f, 260);
		if (v > .01f) { RectF u = c; u.Inflate(-NB_D / 2 * (1 - v), -NB_D / 2 * (1 - v)); Fill(u, NB_D / 2 * v, hot ? M().live : SelBg()); }
		if (on && hot && !NvStill()) { RectF q = c; const float w = 2 * (.5f + .5f * sinf((float)fmod(Now() / 420, 6.2832))); q.Inflate(w, w); Stroke(q, NB_D / 2 + w, Fade(M().live, .35f), 2); }
		if (v < .5f) Hover(id, c, NB_D / 2);
		Icon(icon, c, 19 * Pop(id), Mix(M().text, hot ? 0xFFFFFFFF : SelFg(), v));
		Ring(id, c, NB_D / 2);
		Add(id, wide(c), fn);
	};
	NvLiveButton(live(0));
	act(1, L"grav", L"\uE7C8", OutState(O_REC) != 0, true, ToggleRec);
	act(2, L"clipe", L"\uE8C6", markSince != 0, true, Clip);
	act(3, L"pausa", paused ? L"\uE768" : L"\uE769", paused, false, [] { SetPause(!paused); });
	act(4, L"nvum", L"\uE7F4", cfg.one || (page == PG_STUDIO && !fxOn && nvOneTab), false, [] { NvItemGo(L'o'); });
	act(5, L"nvluz", AppDark() ? L"\uE706" : L"\uE708", false, false, [] { NvItemGo(L'd'); });
	act(6, L"nvij", L"\uE713", NvAtPage(*NvIconOf(L'j')), false, [] { NvItemGo(L'j'); });
	const float zv = Anim(L"nvzera~v", zera ? 1.f : 0.f, 260);
	if (zera || (zv > .02f && all < fit + (int)end.size() + nl)) { // entra crescendo e sai encolhendo
		const RectF c = live(7);
		const GraphicsState s = G->Save();
		if (zv < .99f) { const float cx = c.X + NB_D / 2, cy = c.Y + NB_D / 2, k = max(.02f, zv); G->TranslateTransform(cx, cy); G->ScaleTransform(k, k); G->TranslateTransform(-cx, -cy); }
		if (zera) act(7, L"nvzera", L"\uE72C", false, false, NvReset);
		else Icon(L"\uE72C", c, 19, M().text);
		G->Restore(s);
	}
}

// ---------- barra de cima ----------
static void NvLiveGo(RectF at)
{
	if (AnyLive() || liveTest || nvPop == POP_LIVE) { nvPop = POP_NONE; ToggleLive(); return; }
	NvPop(POP_LIVE, at);
}
static void NvLiveButton(RectF r)
{
	const bool live = AnyLive();
	const std::wstring t = live ? liveTest ? L"Encerrar teste" : L"Encerrar live" : liveTest ? L"Testar a live" : L"Entrar ao vivo";
	const DWORD c = Mix(A().bg, M().live, Anim(L"live~cor", live ? 1.f : 0.f, 400)), fg = live ? 0xFFFFFFFF : A().fg;
	const float v = Anim(L"live~g", Bare(hoverId) == L"live" ? 1.f : 0.f, 300);
	if (!cfg.contrast && !cfg.calm) for (int i = 1; i <= 4; i++) { RectF q = r; q.Inflate(i * 1.4f * v, i * 1.4f * v); Fill(q, 99, (DWORD)(20 * v) << 24 | (c & 0xFFFFFF)); }
	Shrink z(L"live", r);
	Fill(r, 99, c);
	Hover(L"live", r, 99);
	const float one = TextW(t, 14.5f, SEMI), tw = min(one, r.Width - 44), x = r.X + (r.Width - tw - 24) / 2;
	const wchar_t *icon = live ? L"\uE71A" : L"\uE93E";
	if (r.Width < 100) Icon(icon, r, 17 * Pop(L"live"), fg);
	else {
		Icon(icon, RectF(x, r.Y, 17, r.Height), 15 * Pop(L"live"), fg);
		Txt(t, RectF(x + 25, r.Y, tw + 5, r.Height), one > tw ? 14.5f * tw / one : 14.5f, SEMI, fg);
	}
	Ring(L"live", r, r.Height / 2);
	Add(L"live", r, [r] { NvLiveGo(r); });
}
// O que fica solto em cima do fundo do app precisa aparecer com qualquer tema, cor ou imagem: olho o que está mesmo ali atrás.
struct NvGround { DWORD lo = 0, hi = 0; }; // o ponto mais escuro e o mais claro
static NvGround NvUnder(RectF r)
{
	NvGround g{M().base | 0xFF000000, M().base | 0xFF000000};
	if (Glass() || preGround.empty() || preGW != (now_.w + 5) / 6 || preGH != (now_.h + 5) / 6) return g;
	const int x0 = max(0, Px(r.X) / 6), y0 = max(0, Px(r.Y) / 6), x1 = min(preGW - 1, Px(r.GetRight()) / 6), y1 = min(preGH - 1, Px(r.GetBottom()) / 6);
	float lo = 9, hi = -1;
	for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
		const DWORD c = 0xFF000000 | preGround[(size_t)y * preGW + x];
		const float l = Lumi(c);
		if (l < lo) lo = l, g.lo = c;
		if (l > hi) hi = l, g.hi = c;
	}
	return g;
}
static float NvReads(DWORD c, const NvGround &g) { return min(Contrast(c, g.lo), Contrast(c, g.hi)); }
// A cor pedida, ou a mais parecida com ela que dê para ver ali: vai clareando ou escurecendo só o necessário.
static DWORD NvSee(DWORD want, const NvGround &g, float least)
{
	want |= 0xFF000000;
	if (NvReads(want, g) >= least) return want;
	const DWORD to = NvReads(0xFFFFFFFF, g) > NvReads(0xFF000000, g) ? 0xFFFFFFFF : 0xFF000000;
	for (float t = .1f; t < 1; t += .1f) if (const DWORD c = Mix(want, to, t); NvReads(c, g) >= least) return c;
	return to;
}
// Quem fez e o café, embaixo dos botões da janela. O nome leva para o X.
static const wchar_t *DEV = L"Desenvolvido por DragaoNinja";
static void DevX() { if (!testing) ShellExecuteW(wnd, L"open", L"https://x.com/eudragaorj", nullptr, nullptr, SW_SHOWNORMAL); }
static float NvDev(bool thin)
{
	static const wchar_t *who = L"DragaoNinja"; // só o nome é o link
	std::wstring pre = Tr(DEV);
	pre = pre.substr(0, pre.find(who));
	while (!pre.empty() && pre.back() == L' ') pre.pop_back();
	const bool raw = rawText;
	rawText = true;
	const float m = CW < 1200 ? 12.f : 16.f, one = TextW(pre, 12, REG) + 4 + TextW(who, 12, SEMI), cup = 28, z = thin ? min(12.f, 12 * (150 - cup) / max(1.f, one)) : 12.f, k = z / 12;
	const float nw = TextW(who, 12, SEMI) * k + 2, pw = TextW(pre, 12, REG) * k + 2, R = CW - m - cup - 2;
	const RectF n(R - nw, 42, nw, 18), b(n.X - 3, 40, nw + 8, 22), t(n.X - 2 - pw, 42, pw, 18);
	const float hot = Anim(L"nvdev~on", hoverId == L"nvdev" ? 1.f : 0.f, 160);
	NvGround g = NvUnder(RectF(t.X, 38, CW - m - t.X, 26));
	if (max(NvReads(0xFFFFFFFF, g), NvReads(0xFF000000, g)) < 4.5f) { // claro e escuro no mesmo lugar, como numa foto: nenhuma cor serve sozinha, então vai uma plaquinha atrás
		const DWORD back = DarkMode() ? 0xFF101112 : 0xFFF4F5F6;
		Fill(RectF(t.X - 10, 38, CW - m - t.X + 14, 26), 13, back);
		g = {back, back};
	}
	const DWORD ink = NvSee(M().text, g, 7), soft = NvSee(M().soft, g, 4.5f);
	Txt(pre, t, z, REG, soft, 2);
	Txt(who, n, z, SEMI, ink, 2);
	rawText = raw;
	if (hot > .01f) Fill(RectF(R - (nw - 2) * hot, n.GetBottom() - 1, (nw - 2) * hot, 1), 0, ink);
	hovNow.push_back(L"nvdev"); // o sublinhado já é o destaque: fica sem contorno
	Ring(L"nvdev", b, 6);
	Add(L"nvdev", b, DevX);
	{
		const RectF c(CW - m - cup + 3, 37, cup, cup);
		Shrink sh(L"cafe", c);
		Hover(L"cafe", c, cup / 2);
		Icon(L"\uE0FF", c, 17 * Pop(L"cafe"), NvSee(CafeTone(), g, 3.2f));
		Ring(L"cafe", c, cup / 2);
		Add(L"cafe", c, Coffee);
	}
	return t.X - 6;
}
static void NvTop(bool thin)
{
	std::unique_ptr<Dye> dye = std::make_unique<Dye>(L"fundo"); // os botões da janela, a marca e o crédito ficam direto no fundo do app
	const wchar_t *wi[] = {L"\uE921", IsZoomed(wnd) || appFull ? L"\uE923" : L"\uE922", L"\uE8BB"};
	const int code[] = {HTMINBUTTON, HTMAXBUTTON, HTCLOSE};
	for (int i = 0; i < 3; i++) {
		const RectF b(CW - (3 - i) * 46.f, 0, 46, 40);
		const float hot = Anim(L"jan" + std::to_wstring(i), capHot == code[i] ? 1.f : 0.f, 130);
		if (hot > .01f) Fill(b, 0, Fade(i == 2 ? 0xFFE0241A : DarkMode() ? 0xFF3A3D3D : 0xFFD0D2D3, hot));
		Icon(wi[i], b, 11, hot > .5f && i == 2 ? 0xFFFFFFFF : hot > .5f ? M().text : NvSee(M().text, NvUnder(b), 4.5f));
	}
	const float m = CW < 1200 ? 12.f : 16.f, y = 16, H = 44;
	float x = m + 8;
	logoAt = RectF(x, 24, 28.6f, 26);
	{ const NvGround g = NvUnder(RectF(x, 18, CW > 760 ? 190.f : 34.f, 38)); brandOn = NvReads(0xFFFFFFFF, g) > NvReads(0xFF000000, g); }
	x += DrawLogo(x, 24, 26) + 10;
	const float right = min(CW - 146.f, NvDev(thin) + (thin ? 6.f : -2.f));
	const float tools = thin ? 2 * 46.f : 0.f; // fora do celular, os botões da live ficam na barra
	const bool brand = thin ? CW > 420 : CW >= 900;
	if (brand) { const float bw = BrandWave(x, 19, 36, 21, BrandInk()); brandR = RectF(x - 2, 10, bw + 8, 50); x += bw + 14; } else brandR = RectF();
	brandOn = -1;
	const DWORD loose = M().text;
	dye.reset();
	dye = std::make_unique<Dye>(L"barra"); // daqui em diante, cada um tem o próprio fundo, na cor da barra
	Add(L"marca", RectF(logoAt.X - 4, 14, x - logoAt.X, 46), [] { Web(lang ? L"en/" : L""); });
	if (nvEdit) {
		const float w1 = TextW(L"Pronto", 14.5f, SEMI) + 48, w2 = TextW(L"Voltar ao padrão", 14, SEMI) + 40;
		const RectF a(right - w1, y, w1, H), b(a.X - 8 - w2, y, w2, H);
		NvIn in(L"nvtopo", RectF(x, y, right - x, H), 0, -14);
		nvNow[L"nvtopo"] = RectF(x, y, right - x, H);
		nvWay[L"nvtopo"] = PointF(0, -14);
		{ Shrink z(L"nvpronto", a); Fill(a, H / 2, SelBg()); Hover(L"nvpronto", a, H / 2); Txt(L"Pronto", a, 14.5f, SEMI, SelFg(), 1); Ring(L"nvpronto", a, H / 2); Add(L"nvpronto", a, [] { NvEdit(false); }); }
		if (b.X > x + 40) { Shrink z(L"nvpadrao", b); Fill(b, H / 2, M().panel); Hover(L"nvpadrao", b, H / 2); Txt(L"Voltar ao padrão", b, 14, SEMI, M().text, 1); Ring(L"nvpadrao", b, H / 2); Add(L"nvpadrao", b, NvReset); }
		const wchar_t *how = L"Arraste qualquer bloco. Em cima de outro, eles trocam de lugar.";
		if (const float tw = b.X - 16 - x - 10; tw > 120) Txt(how, RectF(x + 10, y, tw, H), min(15.f, max(11.f, 15 * tw / TextW(how, 15, SEMI))), SEMI, NvSee(loose, NvUnder(RectF(x + 10, y, tw, H)), 4.5f));
		return;
	}
	const std::wstring sn = StudioName(), st = sn.empty() ? Tr(L"Meus estúdios") : sn;
	rawText = true;
	const float sw = min(150.f, TextW(st, 14, SEMI)) + 50;
	if (right - tools - x > sw + (thin ? 8 : 24)) {
		const RectF b(x + 4, 20, sw, 36);
		Shrink z(L"estabre", b);
		Fill(b, 18, M().panel);
		Hover(L"estabre", b, 18);
		Txt(st, RectF(b.X + 16, b.Y, sw - 46, 36), 14, SEMI, M().text);
		Icon(L"\uE70D", RectF(b.GetRight() - 28, b.Y, 14, 36), 10, M().soft);
		Ring(L"estabre", b, 18);
		Add(L"estabre", b, MenuStudios);
		x = b.GetRight();
	}
	rawText = false;
	if (!thin && right - tools - x > 52) {
		const RectF b(x + 8, 20, 36, 36);
		NvRound(L"nvtranca", b, cfg.nvLock ? L"\uE72E" : L"\uE785", cfg.nvLock, [] { NvLockSet(!cfg.nvLock); }, 14);
		x = b.GetRight();
	}
	const bool rec = OutState(O_REC) != 0;
	float tx = right - 8;
	auto tool = [&](const wchar_t *id, const wchar_t *icon, bool on, std::function<void()> fn, bool hot) {
		const RectF b(tx - 40, y + 2, 40, 40);
		tx -= 46;
		Shrink z(id, b);
		const float v = Anim(std::wstring(id) + L"~on", on ? 1.f : 0.f, 260);
		Fill(b, 20, Mix(M().panel, hot ? M().live : SelBg(), v));
		if (on && hot && !NvStill()) { RectF q = b; const float k = 3 * (.5f + .5f * sinf((float)fmod(Now() / 420, 6.2832))); q.Inflate(k, k); Stroke(q, 20 + k, Fade(M().live, .35f), 2); }
		Hover(id, b, 20);
		Icon(icon, b, 16 * Pop(id), Mix(M().text, hot ? 0xFFFFFFFF : SelFg(), v));
		Ring(id, b, 20);
		Add(id, b, fn);
	};
	if (thin) { tool(L"grav", L"\uE7C8", rec, ToggleRec, true); tool(L"clipe", L"\uE8C6", markSince != 0, Clip, true); return; }
	// Quem está assistindo, quando sobra lugar.
	if (const float vw = ViewW(false); vw > 0 && tx - x > vw + 20) ViewPill(RectF(tx - vw, y, vw, H), false);
}

// ---------- embaixo da prévia ----------
static std::wstring NvState(DWORD &c)
{
	c = 0;
	if (AnyLive()) {
		const bool low = CareQual() < 1;
		c = low ? M().warn : M().live;
		return Tr((liveTest ? L"Testando há " : L"Ao vivo há ") + Clock(liveSince)) + (low ? L", " + Tr(L"qualidade reduzida") : L"");
	}
	if (OutState(O_REC)) { c = M().live; return Tr(L"Gravando há " + Clock(recSince)); }
	if (markSince) { c = M().live; return Tr(L"Clipando há " + Clock(markSince)); }
	if (paused) { c = M().warn; return Tr(L"Em pausa há " + Clock(pauseSince)); }
	const int ms = NetMs();
	const bool bad = ms == -2 || NetFails() >= 2 || ms >= 250;
	c = bad ? M().live : M().ok;
	return std::to_wstring((int)lroundf(FpsNow())) + (lang ? L" fps" : L" quadros") + (ms == -1 ? L"" : L", " + Tr(bad ? L"internet ruim" : ms >= 120 ? L"internet regular" : L"internet boa"));
}
static void NvRow(RectF r, bool thin = false)
{
	const bool two = r.Height > 90; // coluna estreita: o seletor em cima e os botões embaixo, sem espremer nenhum
	const float H = min(46.f, r.Height), y = two ? r.Y : r.Y + (r.Height - H) / 2;
	Dye dye(L"barra");
	if (framing) {
		const int was = cfg.barAt;
		cfg.barAt = 1;
		FrameBar(r, y);
		cfg.barAt = was;
		return;
	}
	const DWORD face = DarkMode() ? M().raised : M().panel;
	const bool home = !thin && page == PG_STUDIO && !fxOn && !nvOneTab && !cfg.nvLock;
	auto carry = [](float mx, float my) { NvGrab(NB_PRE, mx, my, RectF(slotDown.X - 60, slotDown.Y - 22, 120, 44)); };
	if (home) { Hit h{r, nullptr, nullptr, 0, L"nvmovel"}; h.grab = carry; hits.push_back(h); } // o vazio da linha também carrega a prévia
	nvFace = face;
	struct Off { ~Off() { nvFace = 0; } } off;
	static const wchar_t *N[] = {L"Horizontal", L"Vertical", L"Ambos"};
	float w[3], all = 8, x[4] = {};
	for (int i = 0; i < 3; i++) all += w[i] = TextW(N[i], 14, SEMI) + 50;
	const float must = two ? 0 : thin ? 52 : 3 * (H + 8) + 8; // ao lado do seletor ficam sempre os três pontinhos, o olho e o atraso
	if (all > r.Width - must) { for (float &q : w) q -= 8; all -= 24; }
	const bool names = all <= r.Width - must;
	if (!names) { all = 8; for (float &q : w) all += q = 52; }
	if (thin || two) { const float more = (r.Width - (two ? 0 : 54) - all) / 3; if (more > 0) { for (float &q : w) q += more; all += 3 * more; } }
	for (int i = 0; i < 3; i++) x[i + 1] = x[i] + w[i];
	const RectF s(r.X, y, all, H);
	const float h = H - 8;
	Fill(s, H / 2, M().panel);
	const int cur = min(2, max(0, cfg.view));
	const float a = Anim(L"nvver~a", x[cur], 240), l = Anim(L"nvver~c", x[cur], 400), b1 = Anim(L"nvver~b", x[cur] + w[cur], 400), e = Anim(L"nvver~d", x[cur] + w[cur], 240), x0 = min(a, l), x1 = max(b1, e);
	Fill(RectF(s.X + 4 + x0, y + 4, x1 - x0, h), h / 2, SelBg());
	for (int k = 0; k < 3; k++) {
		const RectF c(s.X + 4 + x[k], y + 4, w[k], h);
		const std::wstring id = L"vista" + std::to_wstring(k);
		Shrink z(id, c);
		if (k != cur) Hover(id, c, h / 2);
		const DWORD fg = Mix(M().soft, SelFg(), Anim(id + L"~t", k == cur ? 1.f : 0.f, 240));
		const float tw = TextW(N[k], 14, SEMI), tx = names ? c.X + (c.Width - tw - 25) / 2 : c.X + (c.Width - 17) / 2;
		ViewIcon(k + 1, tx, c.Y + h / 2, fg);
		if (names) Txt(N[k], RectF(tx + 25, c.Y, tw + 6, h), 14, SEMI, fg);
		Ring(id, c, h / 2);
		Add(id, c, [k] { cfg.view = k; SaveCfg(); Redraw(); });
	}
	float right = r.GetRight();
	const float ty = two ? r.GetBottom() - H : y, wall = two ? r.X - 8 : s.GetRight();
	// Na linha solta os botões têm a cor dos blocos, como o seletor.
	auto round = [&](const wchar_t *id, const wchar_t *icon, bool on, std::function<void()> fn) {
		if (right - H < wall + 8) return;
		NvRound(id, RectF(right - H, ty, H, H), icon, on, fn, 17);
		right -= H + 8;
	};
	round(L"ferram", L"\uE712", cfg.two, [] {
		MenuB b;
		if (!cfg.nvLock) b.add(b.m, L"Enquadrar", FrameStart);
		if (cfg.view && !cfg.nvLock) b.add(b.m, L"Versão vertical", MenuStand);
		b.add(b.m, L"Modo estúdio", [] { TwoSet(!cfg.two); }, cfg.two);
		if (cfg.nvLock) ;
		else if (CW >= 600 && page == PG_STUDIO) NvPreItems(b, b.sub(L"Lugar da prévia"));
		else b.add(b.m, L"Prévia embaixo dos blocos", [] { cfg.nvFlip = !cfg.nvFlip; }, cfg.nvFlip);
		b.line();
		if (CW >= 600) { if (!cfg.nvLock) b.add(b.m, L"Organizar os blocos", [] { NvEdit(true); }); b.add(b.m, L"Trancar os painéis", [] { NvLockSet(!cfg.nvLock); }, cfg.nvLock); }
		b.show();
	});
	if (thin) return;
	// Linha curta: mudar de lugar e enquadrar ficam só nos três pontinhos, e o olho e o atraso continuam à mão.
	const float need = (cfg.view == 2 ? 180.f : 74.f) + 2 * (H + 8), spare = right - wall - 8;
	if (home && spare - 2 * (H + 8) >= need) { round(L"nvmove", L"\uE7C2", nvDrag == NB_PRE, NvPreMenu); hits.back().grab = carry; }
	if (!cfg.nvLock && spare - (H + 8) >= need) round(L"enquadra", L"\uE799", false, FrameStart);
	float left = two ? r.X : wall + 8; // o quanto da prévia aparece fica ao lado de Ambos
	for (int k = 0; k < 2; k++) {
		if (cfg.view != 2 && k != (cfg.view == 1)) continue;
		const float zw = cfg.view == 2 ? 82.f : 66.f;
		if (left + zw > right - 2 * (H + 8)) break;
		const RectF c(left, ty, zw, H);
		const std::wstring id = L"pvz" + std::to_wstring(k), t = std::to_wstring((int)lroundf(pvZ[k] * 100)) + L"%";
		const bool on = pvZ[k] > 1.001f;
		Shrink z(id, c);
		Fill(c, H / 2, on ? SelBg() : face);
		Hover(id, c, H / 2);
		if (cfg.view == 2) ViewIcon(k ? 2 : 1, c.X + 12, c.Y + H / 2, on ? SelFg() : M().soft);
		rawText = true;
		Txt(t, cfg.view == 2 ? RectF(c.X + 32, c.Y, zw - 36, H) : c, 13, SEMI, on ? SelFg() : M().text, 1);
		rawText = false;
		Ring(id, c, H / 2);
		Add(id, c, [k] { MenuZoom(k); });
		left += zw + 8;
	}
	if (left + H <= right) { // o olho: quem assiste vê a tela como a pessoa vê, com o Belero junto
		NvRound(L"nvolho", RectF(left, ty, H, H), cfg.hideApp ? L"\uED1A" : L"\uE7B3", !cfg.hideApp, [] { HideApp(!cfg.hideApp); Redraw(); }, 17);
		left += H + 8;
		// Com o app aparecendo na live, a gota tira ou põe o desfoque das prévias.
		if (!cfg.hideApp && left + H <= right) { NvRound(L"nvgota", RectF(left, ty, H, H), L"\uEB42", cfg.preSoft, SoftFlip, 17); left += H + 8; }
	}
	DWORD dot = 0;
	std::wstring t = NvState(dot);
	float tw = TextW(t, 13.5f, SEMI) + 44;
	const bool busy = AnyLive() || OutState(O_REC) || markSince || paused; // no ar, o tempo fica à vista mesmo com o consumo escondido
	if (right - tw - 8 - H < left) { // linha curta: só o número, para o atraso caber ao lado
		const size_t a = t.find_first_of(L"0123456789"), z = a == t.npos ? a : t.find_first_not_of(L"0123456789:", a);
		if (a != t.npos) t = t.substr(a, z == t.npos ? z : z - a);
		tw = TextW(t, 13.5f, SEMI) + 44;
	}
	if (((cfg.use & 1) || busy || nvPop == POP_USE) && right - tw - 8 - H >= left) {
		const RectF c(right - tw, ty, tw, H);
		Shrink z(L"nvuso", c);
		Fill(c, H / 2, nvPop == POP_USE ? SelBg() : face);
		Hover(L"nvuso", c, H / 2);
		Fill(RectF(c.X + 16, ty + H / 2 - 4, 8, 8), 4, dot);
		if (AnyLive() && !NvStill()) { const float p = (float)fmod(Now() / 1600, 1); const float k = 4 + 7 * p; Stroke(RectF(c.X + 20 - k, ty + H / 2 - k, 2 * k, 2 * k), k, Fade(dot, .5f * (1 - p)), 1.5f); }
		rawText = true;
		Txt(t, RectF(c.X + 32, ty, tw - 36, H), 13.5f, SEMI, nvPop == POP_USE ? SelFg() : M().text);
		rawText = false;
		Ring(L"nvuso", c, H / 2);
		Add(L"nvuso", c, [c] { NvPop(POP_USE, c); });
		useRect = c;
		right = c.X - 8;
	}
	{ // o atraso da live, ao lado dos quadros: com o nome, só com o valor ou só o reloginho, conforme o espaço
		const std::wstring name = Tr(L"Atraso"), val = DelayText();
		const float nw = TextW(name, 13.5f, SEMI), vw = TextW(val, 13.5f, SEMI), full = 38 + nw + 6 + vw + 16, mid = 38 + vw + 16;
		const int how = right - full >= left ? 2 : right - mid >= left ? 1 : right - H >= left ? 0 : -1;
		const bool on = cfg.delay > 0;
		if (!how) NvRound(L"nvatr", RectF(right - H, ty, H, H), L"\uE916", on, MenuDelay, 17);
		else if (how > 0) {
			const float dw = how == 2 ? full : mid;
			const RectF c(right - dw, ty, dw, H);
			Shrink z(L"nvatr", c);
			Fill(c, H / 2, on ? SelBg() : face);
			Hover(L"nvatr", c, H / 2);
			Icon(L"\uE916", RectF(c.X + 13, ty, 20, H), 16, on ? SelFg() : M().text);
			float tx = c.X + 38;
			rawText = true;
			if (how == 2) { Txt(name, RectF(tx, ty, nw + 4, H), 13.5f, SEMI, on ? SelFg() : M().soft); tx += nw + 6; }
			Txt(val, RectF(tx, ty, vw + 4, H), 13.5f, SEMI, on ? SelFg() : M().text);
			rawText = false;
			Ring(L"nvatr", c, H / 2);
			Add(L"nvatr", c, MenuDelay);
		}
	}
}
static void NvPreview(RectF to)
{
	const RectF r = NvSlide(L"previa", to, 300);
	nvPreR = prevR = r;
	slotR[P_PREV] = RectF();
	const InPan here(PrevPan());
	PreviewArea(r); // sem fundo atrás: o que sobra é só a cor do app
	if (nvEdit || nvDrag >= 0) {
		for (int i = 0; i < 5; i++) if (preVisible[i]) { Fill(preRect[i], 22, DarkMode() ? 0xFF1B1E1E : 0xFFDCDEDF); preVisible[i] = false; }
		Hit g{r, nullptr, nullptr, 0, L"pegapre"};
		g.grab = [](float x, float y) { NvGrab(NB_PRE, x, y, nvPreR); };
		hits.push_back(g);
		if (nvDrag < 0) Txt(L"Prévia", r, 18, SEMI, M().soft, 1);
	}
}

// ---------- a tela inicial ----------
static float NvNeed(int b, float w)
{
	if (!b && !cfg.nvGrid) { const int c = cfg.nvStack ? 1 : NvListCols(w - 28); return 72 + ((int)SceneRows().size() + c) / c * 50.f; }
	return b == 1 ? 72 + max(1, (int)Snds().size()) * 60.f : b == NB_USE ? 330.f : b == DeckHost() ? 250.f : b == 0 ? 220.f : b == 2 ? 200.f : 0.f; // 0: pega o que sobrar
}
static void NvGrip(int i, RectF r, std::function<void(float, float)> fn) { if (!cfg.nvLock && !nvEdit && nvDrag < 0) Grip(i, r, fn); }
static void NvColumn(const std::vector<int> &v, RectF r, int side, float g)
{
	const int n = (int)v.size();
	if (!n) return;
	std::vector<float> h(n);
	float fix = 0;
	int flex = 0;
	for (int i = 0; i < n; i++) { h[i] = NvNeed(v[i], r.Width); if (h[i] > 0) fix += h[i]; else flex++; }
	const float room = r.Height - (n - 1) * g;
	bool own = n > 1;
	int sum = 0;
	for (int b : v) { const auto q = cfg.nvH.find(b); if (q == cfg.nvH.end()) own = false; else sum += q->second; }
	if (own) for (int i = 0; i < n; i++) h[i] = room * cfg.nvH[v[i]] / max(1, sum); // do tamanho que a pessoa puxou
	else if (flex) {
		const float least = min(260.f, room / n), k = fix > 0 ? min(1.f, max(min(.35f, max(.05f, (room - flex * min(120.f, room / n)) / fix)), (room - flex * least) / fix)) : 1;
		float used = 0;
		for (float &q : h) if (q > 0) used += q *= k;
		for (float &q : h) if (q <= 0) q = (room - used) / flex;
	} else for (float &q : h) q *= room / fix;
	float y = r.Y;
	for (int i = 0; i < n; i++) { NvBlock(v[i], RectF(r.X, y, r.Width, h[i]), side, i); y += h[i] + g; }
	y = r.Y;
	for (int i = 0; i + 1 < n; i++) {
		NvGrip(80 + side * 20 + i, RectF(r.X, y + h[i], r.Width, g), [=](float, float my) {
			const float two = h[i] + h[i + 1], least = min(110.f, two * .4f), a = min(two - least, max(least, my - g / 2 - y));
			for (int k = 0; k < n; k++) cfg.nvH[v[k]] = max(1, (int)lroundf((k == i ? a : k == i + 1 ? two - a : h[k]) / room * 1000));
		});
		y += h[i] + g;
	}
}
static void NvLine2(const std::vector<int> &v, RectF r, float g)
{
	const int n = (int)v.size();
	if (!n) return;
	std::vector<float> w(n);
	float all = 0;
	for (int i = 0; i < n; i++) all += w[i] = v[i] == 0 ? 1.9f : 1.f;
	const float room = r.Width - (n - 1) * g;
	for (float &q : w) q *= room / all;
	if (n == 2) {
		if (cfg.nvSz[3]) w[0] = room * cfg.nvSz[3] / 1000;
		w[0] = min(room - 230, max(230.f, w[0]));
		w[1] = room - w[0];
	} else {
		int sum = 0;
		bool own = n > 2;
		for (int b : v) { const auto q = cfg.nvH.find(1000 + b); if (q == cfg.nvH.end()) own = false; else sum += q->second; }
		if (own) for (int i = 0; i < n; i++) w[i] = room * cfg.nvH[1000 + v[i]] / max(1, sum); // da largura que a pessoa puxou
	}
	float x = r.X;
	for (int i = 0; i < n; i++) { NvBlock(v[i], RectF(x, r.Y, w[i], r.Height), 1, i); x += w[i] + g; }
	x = r.X;
	if (n > 2) for (int i = 0; i + 1 < n; i++) {
		NvGrip(160 + i, RectF(x + w[i], r.Y, g, r.Height), [=](float mx, float) {
			const float two = w[i] + w[i + 1], least = min(200.f, two * .4f), a = min(two - least, max(least, mx - g / 2 - x));
			for (int k = 0; k < n; k++) cfg.nvH[1000 + v[k]] = max(1, (int)lroundf((k == i ? a : k == i + 1 ? two - a : w[k]) / room * 1000));
		});
		x += w[i] + g;
	}
	if (n == 2) NvGrip(74, RectF(r.X + w[0], r.Y, g, r.Height), [=](float mx, float) { cfg.nvSz[3] = min(850, max(150, (int)((mx - r.X - g / 2) / room * 1000))); });
}
// O app em miniatura para a página dos temas: os blocos onde a pessoa deixou, num app de 1440 x 900.
static void NvMini(std::vector<std::pair<std::wstring, RectF>> &out, RectF &prev, RectF &rail)
{
	NvLoad();
	const int at = cfg.nvRail;
	const float g = 16, top = at == 2 ? 72 + 64 + g : 72, low = at == 3 ? 884 - 64 - g : 884, h = low - top;
	rail = at == 1 ? RectF(1360, top, 64, h) : at == 2 ? RectF(436, 72, 568, 64) : at == 3 ? RectF(436, 820, 568, 64) : RectF(16, top, 64, h);
	float x = at == 0 ? 96.f : 16.f, r = at == 1 ? 1344.f : 1424.f;
	auto col = [&](const std::vector<int> &v, float cx) { const float bh = v.empty() ? 0 : (h - g * (v.size() - 1)) / v.size(); for (size_t i = 0; i < v.size(); i++) out.push_back({NvKey(v[i]), RectF(cx, top + i * (bh + g), 320, bh)}); };
	if (!nvB[0].empty()) { col(nvB[0], x); x += 320 + g; }
	if (!nvB[2].empty()) { r -= 320; col(nvB[2], r); r -= g; }
	const auto &b = nvB[1];
	const float ph = min(b.empty() ? h - 56 : h - 56 - g - 170, (r - x) * 9 / 16);
	prev = RectF(x, top, r - x, ph);
	const float y = top + ph + 56 + g - 2;
	float all = 0, bx = x;
	for (int k : b) all += k ? 1.f : 1.7f; // as cenas ficam mais largas
	for (int k : b) { const float w = (r - x - g * (b.size() - 1)) * (k ? 1.f : 1.7f) / all; out.push_back({NvKey(k), RectF(bx, y, w, low - y)}); bx += w + g; }
}
static void NvHome(RectF a)
{
	NvLoad();
	const float g = CW < 1200 ? 12.f : 16.f;
	float bar = 46;
	std::vector<int> L = nvB[0], B = nvB[1], R = nvB[2];
	if (nvEdit) { // os blocos guardados, no pé
		const RectF t(a.X, a.GetBottom() - 60, a.Width, 60);
		a.Height -= 60 + g;
		NvIn in(L"nvguard", t, 0, 26);
		nvNow[L"nvguard"] = t;
		nvWay[L"nvguard"] = PointF(0, 26);
		Dye d(L"barra");
		Panel(t);
		float x = t.X + 20;
		const float tw = TextW(L"Blocos guardados", 14, SEMI);
		if (t.Width > 640) { Txt(L"Blocos guardados", RectF(x, t.Y, tw + 6, 60), 14, SEMI, M().soft); x += tw + 18; }
		for (int b : std::initializer_list<int>{NB_LIVE, 4, NB_SRC, 0, 1, HOST0 + 2, NB_USE, HOST0 + 1, HOST0, HOST0 + 18, HOST0 + 4, 2, 3}) {
			int s, i;
			if (NvFind(b, s, i)) continue;
			const float w = TextW(NvName(b), 14, SEMI) + 54;
			if (x + w > t.GetRight() - 64) break;
			const std::wstring id = L"nvguarda" + std::to_wstring(b);
			NvWord(id, RectF(x, t.Y + 11, w, 38), NvName(b), NvPic(b), [b] { NvAdd(b); });
			hits.back().grab = [b, q = RectF(x, t.Y + 11, w, 38)](float mx, float my) { NvGrab(b, mx, my, q); }; // um clique põe na tela; arrastando, a pessoa escolhe o lugar
			x += w + 8;
		}
		NvRound(L"painelmais", RectF(t.GetRight() - 50, t.Y + 11, 38, 38), L"\uE710", false, NvPutMenu, 14);
	}
	nvHomeR = a;
	auto top = [&](RectF &q, float ph) { // a prévia e a linha dela; o resto fica em q
		const float all = ph + g + bar;
		if (!cfg.nvFlip) { NvPreview(RectF(q.X, q.Y, q.Width, ph)); NvRow(RectF(q.X, q.Y + ph + g, q.Width, bar)); q.Y += all + g; q.Height -= all + g; }
		else { NvPreview(RectF(q.X, q.GetBottom() - ph, q.Width, ph)); NvRow(RectF(q.X, q.GetBottom() - ph - g - bar, q.Width, bar)); q.Height -= all + g; }
	};
	if (CH > CW * 1.05f) {
		// Tela em pé: a prévia de ponta a ponta e os blocos embaixo.
		// O chat fica embaixo dela, do lado em que a prévia estaria com a janela deitada.
		const bool turn = L.empty() && !R.empty();
		const int sL = turn ? 1 : 0, sD = turn ? 2 : 1;
		std::vector<int> D = B, S = L;
		S.insert(S.end(), R.begin(), R.end());
		if (turn) { L = B; D = S; } else L = S;
		RectF q = a;
		if (cfg.view == 1 && !cfg.two) {
			const float ph = cfg.nvSz[4] ? min(min(a.Height * .75f, (a.Width - 240 - g) * 16 / 9), max(240.f, a.Height * cfg.nvSz[4] / 1000)) : min(a.Height * .56f, a.Width * .5f * 16 / 9), pw = ph * 9 / 16;
			const float px = cfg.nvFlip ? a.X : a.GetRight() - pw, sx = cfg.nvFlip ? a.X + pw + g : a.X, sw = a.Width - pw - g;
			if (sw < 640) bar = 102;
			std::vector<int> side;
			auto &one = (turn ? D : L).empty() ? (turn ? L : D) : (turn ? D : L); // ao lado vai um dos outros; o chat continua embaixo
			const int so = &one == &L ? sL : sD;
			if (!one.empty()) { side.push_back(one[0]); one.erase(one.begin()); }
			NvColumn(side, RectF(sx, a.Y, sw, ph - bar - g), so, g);
			NvRow(RectF(sx, a.Y + ph - bar, sw, bar));
			NvPreview(RectF(px, a.Y, pw, ph));
			q.Y += ph + g; q.Height -= ph + g;
			if (!L.empty() || !D.empty()) NvGrip(77, RectF(a.X, q.Y - g, a.Width, g), [=](float, float my) { cfg.nvSz[4] = min(750, max(150, (int)((my - g / 2 - a.Y) / a.Height * 1000))); });
		} else {
			const float asp = cfg.two ? 1.5f : cfg.view == 2 ? 16 / 9.f + 9 / 16.f : 16 / 9.f;
			float ph = cfg.view == 2 && !cfg.two ? (a.Width - 12) / asp : a.Width / asp;
			const bool some = !L.empty() || !D.empty();
			ph = min(ph, a.Height * (some ? .52f : 1.f) - (some ? 0 : bar + g));
			if (some && cfg.nvSz[4]) ph = min(a.Height * .7f, max(140.f, a.Height * cfg.nvSz[4] / 1000));
			else if (some) { // muitos blocos numa janela baixa: a prévia cede um pouco
				const int most = max((int)L.size(), (int)D.size()), rows = (L.empty() || D.empty()) && a.Width >= 540 ? (most + 1) / 2 : most;
				ph = min(ph, max(a.Height * .34f, a.Height - bar - 2 * g - rows * 160 - (rows - 1) * g));
			}
			const float in = cfg.view == 2 && !cfg.two ? 12.f : 0.f, whole = (a.Width - in) / asp;
			if (!cfg.two && some && ph < whole - 1) {
				const float pw = ph * asp + in, left = a.Width - pw - g;
				if (left < 236) { ph = min(whole, a.Height * .7f); top(q, ph); }
				else {
					auto &one = L.empty() ? D : L;
					const float h = ph + g + bar, y = cfg.nvFlip ? a.GetBottom() - h : a.Y;
					NvBlock(one[0], RectF(a.X, y, left, h), &one == &L ? sL : sD, 0);
					one.erase(one.begin());
					RectF t(a.X + left + g, a.Y, pw, a.Height);
					top(t, ph);
					q.Y = t.Y; q.Height = t.Height;
				}
			} else top(q, ph);
			if (some) NvGrip(77, RectF(a.X, cfg.nvFlip ? q.GetBottom() : q.Y - g, a.Width, g), [=](float, float my) { cfg.nvSz[4] = min(700, max(120, (int)(((cfg.nvFlip ? a.GetBottom() - my : my - a.Y) - g / 2 - bar - g) / a.Height * 1000))); });
		}
		if (L.empty() && D.empty()) return;
		if (a.Width > 860 && q.Height > 760 && !D.empty() && D[0] == 0) { NvBlock(0, RectF(q.X, q.Y, q.Width, 236), sD, 0); D.erase(D.begin()); q.Y += 236 + g; q.Height -= 236 + g; }
		if (L.empty() || D.empty()) {
			const auto &v = L.empty() ? D : L;
			const int n = (int)v.size(), side = L.empty() ? sD : sL, rows = (n + 1) / 2;
			if (n < 2 || q.Width < 540 || (q.Height - (n - 1) * g) / n >= 170) { NvColumn(v, q, side, g); return; }
			const float w = (q.Width - g) / 2, h = (q.Height - (rows - 1) * g) / rows; // baixo demais para um embaixo do outro: de dois em dois
			for (int i = 0; i < n; i++) NvBlock(v[i], RectF(q.X + (i % 2) * (w + g), q.Y + (i / 2) * (h + g), i == n - 1 && n % 2 ? q.Width : w, h), side, i);
			return;
		}
		float lw = cfg.nvSz[0] ? a.Width * cfg.nvSz[0] / 1000 : (q.Width - g) * .46f;
		lw = min(q.Width - g - 270, max(270.f, lw));
		NvColumn(L, RectF(q.X, q.Y, lw, q.Height), sL, g);
		NvColumn(D, RectF(q.X + lw + g, q.Y, q.Width - lw - g, q.Height), sD, g);
		NvGrip(71, RectF(q.X + lw, q.Y, g, q.Height), [=](float mx, float) { cfg.nvSz[0] = min(700, max(200, (int)((mx - a.X - g / 2) / a.Width * 1000))); });
		return;
	}
	const float full = a.Width, least = CW < 1200 ? 262.f : 290.f;
	auto side = [&](int k, bool has) { return !has ? 0.f : cfg.nvSz[k] ? min(full * .55f, max(220.f, full * cfg.nvSz[k] / 1000)) : min(full * .45f, max(least, min(344.f, full * .27f))); };
	float lw = side(0, !L.empty()), rw = side(1, !R.empty());
	if (lw + rw > full - 420) { const float k = max(.5f, (full - 420) / (lw + rw)); lw *= k; rw *= k; }
	const float gl = lw > 0 ? g : 0, gr = rw > 0 ? g : 0;
	const bool chat = std::find(B.begin(), B.end(), 4) != B.end();
	float low = B.empty() ? 0.f : max(cfg.nvSz[2] ? a.Height * cfg.nvSz[2] / 1000 : chat ? min(280.f, a.Height * .29f) : max(188.f, min(300.f, a.Height * .31f)), 150.f), most = max(140.f, a.Height - bar - g - (low > 0 ? low + g : 0));
	auto pull = [&](RectF c) { // puxar a divisa entre a prévia e o que está embaixo dela
		if (B.empty()) return;
		const float y = cfg.nvFlip ? c.GetBottom() : c.Y - g;
		NvGrip(73, RectF(c.X, y, c.Width, g), [=](float, float my) { cfg.nvSz[2] = min(600, max(150, (int)((cfg.nvFlip ? my - a.Y : a.GetBottom() - my) / a.Height * 1000))); });
	};
	if (cfg.view == 1 && !cfg.two) {
		// Vertical: os outros blocos ficam do tamanho que tinham. A prévia em pé ganha uma coluna nova, da altura da tela, e é o chat que encolhe.
		const float up = a.Height, low1 = CW < 1200 ? 220.f : 262.f, thinnest = 290;
		float pw1 = cfg.nvSz[5] ? min(up * 9 / 16, min(full * .6f, max(260.f, full * cfg.nvSz[5] / 1000))) : min(up * 9 / 16, full * .42f), l1 = lw, r1 = rw, mid = full - pw1 - l1 - r1 - gl - gr - g;
		if (!B.empty() && mid < thinnest) { // apertado: os lados cedem um pouco, depois a prévia
			const float give = max(0.f, l1 - low1) + max(0.f, r1 - low1), k = give > 0 ? min(1.f, (thinnest - mid) / give) : 0;
			l1 -= max(0.f, l1 - low1) * k;
			r1 -= max(0.f, r1 - low1) * k;
			mid = full - pw1 - l1 - r1 - gl - gr - g;
			if (mid < thinnest) { pw1 = max(up * .4f, pw1 - (thinnest - mid)); mid = full - pw1 - l1 - r1 - gl - gr - g; }
		}
		if (!B.empty() && mid >= thinnest - 1) {
			const int spot = NvPreSpot();
			const float x0 = a.X + l1 + gl, px = spot < 2 ? x0 : a.GetRight() - pw1, mx0 = spot < 2 ? x0 + pw1 + g : x0;
			float ph = up;
			bool under = false; // estreita demais para a altura toda: a linha dela, e às vezes um bloco, vão para baixo
			RectF spare;
			if (pw1 < up * 9 / 16 - 1) {
				under = true;
				const float b2 = pw1 < 640 ? 102.f : 46.f, left = up - pw1 * 16 / 9 - b2 - g;
				ph = left < 0 ? up - b2 - g : pw1 * 16 / 9;
				if (left >= 170 + g && B.size() > 1) spare = RectF(px, a.Y + ph + b2 + 2 * g, pw1, left - g);
				bar = b2;
			} else if (mid < 640) bar = 102;
			NvPreview(RectF(px, a.Y, pw1, ph));
			if (under) {
				NvRow(RectF(px, a.Y + ph + g, pw1, bar));
				if (spare.Height > 0) { NvBlock(B.back(), spare, 1, (int)B.size() - 1); B.pop_back(); }
				bar = -g;
			}
			const float ry = cfg.nvFlip ? a.GetBottom() - bar : a.Y, by = cfg.nvFlip || under ? a.Y : a.Y + bar + g;
			if (!under) NvRow(RectF(mx0, ry, mid, bar));
			NvColumn(B, RectF(mx0, by, mid, up - bar - g), 1, g);
			NvColumn(L, RectF(a.X, a.Y, l1, up), 0, g);
			NvColumn(R, RectF(a.GetRight() - r1, a.Y, r1, up), 2, g);
			if (l1 > 0) NvGrip(71, RectF(a.X + l1, a.Y, g, up), [=](float mx, float) { cfg.nvSz[0] = min(550, max(150, (int)((mx - a.X - g / 2) / full * 1000))); });
			if (r1 > 0) NvGrip(72, RectF(a.GetRight() - r1 - g, a.Y, g, up), [=](float mx, float) { cfg.nvSz[1] = min(550, max(150, (int)((a.GetRight() - mx - g / 2) / full * 1000))); });
			NvGrip(75, RectF(spot < 2 ? px + pw1 : px - g, a.Y, g, up), [=](float mx, float) { cfg.nvSz[5] = min(600, max(150, (int)(((spot < 2 ? mx - px : px + pw1 - mx) - g / 2) / full * 1000))); });
			return;
		}
		// Sem largura para isso, o chat vai embaixo dela.
		bar = 102;
		most = max(140.f, a.Height - bar - g - (low > 0 ? low + g : 0));
		// a coluna da live é estreita, com o chat embaixo da prévia, e os outros blocos ficam com o resto.
		const bool some = lw + rw > 0;
		const float auto_ = max(CW < 1200 ? 270.f : 320.f, most * 9 / 16), pw = !some ? full : cfg.nvSz[5] ? min(full * .7f, max(240.f, full * cfg.nvSz[5] / 1000)) : min(full * .45f, auto_), rest = full - pw - gl - gr;
		const float part = lw > 0 && rw > 0 ? cfg.nvSz[6] ? min(.8f, max(.2f, cfg.nvSz[6] / 1000.f)) : lw / (lw + rw) : lw > 0 ? 1.f : 0.f, w0 = some ? rest * part : 0, w2 = rest - w0;
		RectF c(a.X + w0 + gl, a.Y, pw, a.Height);
		top(c, B.empty() || cfg.nvSz[2] ? most : min(most, max(160.f, pw * 16 / 9)));
		NvColumn(B, c, 1, g);
		pull(c);
		NvColumn(L, RectF(a.X, a.Y, w0, a.Height), 0, g);
		NvColumn(R, RectF(a.X + w0 + gl + pw + gr, a.Y, w2, a.Height), 2, g);
		auto keep = [=](float l, float r) { l = lw > 0 ? max(200.f, l) : 0; r = rw > 0 ? max(200.f, r) : 0; const float p = full - gl - gr - l - r; if (p < 240) return; cfg.nvSz[5] = min(700, max(150, (int)(p / full * 1000))); cfg.nvSz[6] = lw > 0 && rw > 0 ? (int)(l / (l + r) * 1000) : 0; };
		if (lw > 0) NvGrip(75, RectF(a.X + w0, a.Y, g, a.Height), [=](float mx, float) { keep(mx - g / 2 - a.X, w2); });
		if (rw > 0) NvGrip(76, RectF(a.GetRight() - w2 - g, a.Y, g, a.Height), [=](float mx, float) { keep(w0, a.GetRight() - mx - g / 2); });
		return;
	}
	const float asp = cfg.view == 2 ? 16 / 9.f + 9 / 16.f : cfg.view ? 9 / 16.f : 16 / 9.f, in = cfg.view == 2 ? 12.f : 0.f;
	float cw = full - lw - rw - gl - gr, ph = min(most, (cw - in) / asp);
	// A largura e a altura da prévia andam juntas. O que sobra vai para os lados e para baixo, nunca para uma faixa em volta dela.
	if (cfg.two) ph = most;
	else if (const float sides = lw + rw; sides > 0) {
		const bool own = cfg.nvSz[0] || cfg.nvSz[1];
		const float base = own ? min(low, 190.f) : low, roof = most + (!B.empty() && !cfg.nvSz[2] ? max(0.f, low - base) : 0);
		const float room = full - gl - gr, thin = min(sides, (lw > 0 ? 220.f : 0) + (rw > 0 ? 220.f : 0));
		const float few = min(room - thin, max(room * .45f, B.size() * 210.f)); // embaixo, os blocos ainda precisam caber
		cw = cfg.nvSz[2] && !B.empty() ? min(room - thin, max(few, most * asp + in)) : min(cw, max(few, roof * asp + in));
		ph = min((cw - in) / asp, max(roof, a.Height - bar - 2 * g - 150));
		const float k = (room - cw) / sides;
		lw *= k;
		rw *= k;
	}
	RectF c(a.X + lw + gl, a.Y, cw, a.Height);
	top(c, ph);
	NvLine2(B, c, g);
	pull(c);
	NvColumn(L, RectF(a.X, a.Y, lw, a.Height), 0, g);
	NvColumn(R, RectF(a.GetRight() - rw, a.Y, rw, a.Height), 2, g);
	if (lw > 0) NvGrip(71, RectF(a.X + lw, a.Y, g, a.Height), [=](float mx, float) { cfg.nvSz[2] = 0; if (rw > 0) cfg.nvSz[1] = (int)(rw / full * 1000); cfg.nvSz[0] = min(550, max(150, (int)((mx - a.X - g / 2) / full * 1000))); });
	if (rw > 0) NvGrip(72, RectF(a.GetRight() - rw - g, a.Y, g, a.Height), [=](float mx, float) { cfg.nvSz[2] = 0; if (lw > 0) cfg.nvSz[0] = (int)(lw / full * 1000); cfg.nvSz[1] = min(550, max(150, (int)((a.GetRight() - mx - g / 2) / full * 1000))); });
}

// ---------- ajustes ----------
static bool nvRight; // a prévia e o chat ao lado dos ajustes
static int NvHostOf(int i) { for (int p = HOST0; p < PAN_N; p++) if (HOSTS[p - HOST0].page == SECS[i].page && HOSTS[p - HOST0].tab == SECS[i].tab) return p; return -1; }
static bool NvAskable() { return !(page == PG_CONF && confTab == 19 && !fxOn); } // a página Ajuda já tem a busca dela
static void NvSecs(RectF r)
{
	Dye dye(L"nav");
	Panel(r);
	float y = r.Y + 14;
	std::wstring q;
	if (NvAskable()) {
		EditAt(E_FIND, RectF(r.X + 12, y, r.Width - 24, 42));
		q = EditText(edits[E_FIND]);
		if (q.empty() && !editSeen[E_FIND] && r.Width < 300) {} // estreito: a dica usa a linha toda
		else if (q.empty() && !editSeen[E_FIND]) Icon(L"\uE721", RectF(r.GetRight() - 44, y, 24, 42), 14, M().soft);
		else NvRound(L"nvlimpa", RectF(r.GetRight() - 48, y + 5, 32, 32), L"\uE711", false, [] { SetWindowTextW(edits[E_FIND], L""); SetFocus(wnd); Redraw(); }, 10);
		y += 54;
	}
	const RectF v(r.X + 4, y, r.Width - 8, r.GetBottom() - y - 10);
	nvSecView = v;
	std::wstring need = Naked(q);
	need.pop_back(); // basta o começo da palavra: "grava" já acha Gravação
	const int cur = fxOn ? -1 : SecAt();
	const size_t from = hits.size();
	Region was;
	G->GetClip(&was);
	G->SetClip(v, CombineModeIntersect);
	const float off = Glide(L"nvsec", nvSecOff);
	float h = v.Y - off;
	static float ys[SEC_N];
	int n = 0;
	const bool all = q.empty();
	const wchar_t *g = nullptr;
	float sel = -1e6f; // onde está o escolhido; pode estar acima do que se vê
	for (int pass = 0; pass < 2; pass++) { // primeiro o fundo do escolhido, depois os nomes
		if (pass && sel > -1e5f) { const float at = Anim(L"nvsec~y", sel - v.Y + off, 280); Fill(RectF(r.X + 10, v.Y - off + at, r.Width - 20, 40), 14, SelBg()); }
		h = v.Y - off;
		n = 0;
		for (int i = 0; i < SEC_N; i++) {
			if (SECS[i].group) g = SECS[i].group;
			if (!all && Naked(Tr(SECS[i].name)).find(need) == std::wstring::npos && Naked(Tr(g)).find(need) == std::wstring::npos) continue;
			if (all && SECS[i].group) { if (n) h += 10; if (pass) Txt(g, RectF(r.X + 22, h, r.Width - 40, 26), 12.5f, SEMI, M().soft); h += 28; }
			n++;
			ys[i] = h;
			if (i == cur) sel = h;
			if (pass) {
				const RectF b(r.X + 10, h, r.Width - 20, 40);
				const std::wstring id = L"sec" + std::to_wstring(i);
				Shrink z(id, b);
				if (i != cur) Hover(id, b, 14);
				const DWORD c = Mix(M().text, SelFg(), Anim(id + L"~s", i == cur ? 1.f : 0.f, 200));
				Icon(SECS[i].icon, RectF(b.X + 12, h, 20, 40), 15 * Pop(id), c);
				Txt(SECS[i].name, RectF(b.X + 44, h, b.Width - 50, 40), 14, SEMI, c);
				Ring(id, b, 14);
				Add(id, b, [i] { nvList = false; SecGo(i); nvList = false; });
			}
			h += 42;
		}
	}
	if (!all) {
		const auto f = GlossFind(q);
		if (!f.empty()) { h += 8; Txt(L"Na ajuda", RectF(r.X + 22, h, r.Width - 40, 26), 12.5f, SEMI, M().soft); h += 28; }
		for (size_t k = 0; k < f.size() && k < 8; k++, h += 42) {
			const RectF b(r.X + 10, h, r.Width - 20, 40);
			const std::wstring id = L"nvgl" + std::to_wstring(k);
			Shrink z(id, b);
			Hover(id, b, 14);
			Icon(L"\uE897", RectF(b.X + 12, h, 20, 40), 14, M().soft);
			Txt(GLOSS[f[k]].name, RectF(b.X + 44, h, b.Width - 50, 40), 14, SEMI, M().text);
			Ring(id, b, 14);
			Add(id, b, [i = f[k]] { const std::wstring s = Tr(GLOSS[i].name); confTab = 19; confOff = 0; Go(PG_CONF); SetWindowTextW(edits[E_FIND], s.c_str()); });
		}
		if (!n && f.empty()) Txt(L"Nada com esse nome. Tente outra palavra.", RectF(r.X + 22, h, r.Width - 44, 60), 14, REG, M().soft, 0, true);
	}
	G->SetClip(&was);
	HitClip(from, v);
	const float tall = h + off - v.Y;
	nvSecMax = max(0, (int)ceilf(tall - v.Height));
	static int seen = -2; // mudou de página por outro caminho: a lista anda até ela
	if (all && cur != seen) { seen = cur; if (sel > -1e5f) { const float at = sel + off - v.Y; if (at < nvSecOff + 40) nvSecOff = (int)max(0.f, at - 60); else if (at + 60 > nvSecOff + v.Height) nvSecOff = (int)min((float)nvSecMax, at + 100 - v.Height); Redraw(); } }
	if (nvSecOff > nvSecMax) nvSecOff = nvSecMax;
	if (nvSecMax) Roll(L"nvsec", RectF(r.GetRight() - 8, v.Y + 4, 4, v.Height - 8), nvSecOff / (float)nvSecMax, v.Height / tall, [](float f) { nvSecOff = (int)(f * nvSecMax + .5f); });
}
static void NvPage(RectF a)
{
	void (*pages[])(RectF) = {Studio, Live, Config, Cam, Sound, Pause, Clips, Look, DeckPage, Dash, Guests};
	const int s = SecAt();
	const std::wstring id = fxOn ? std::wstring(L"pgfx") : L"pg" + std::to_wstring(s < 0 ? 100 + page : s);
	nvNow[id] = a;
	nvWay[id] = PointF(0, -14);
	NvIn in(id, a, 0, 20);
	Dye dye(L"pag");
	pageR = a;
	const int p = s < 0 || fxOn ? -1 : NvHostOf(s);
	if (a.Width < 600 && p >= 0) { slotR[p] = a; headPad = 0; HostPanel(p, a); return; }
	const float need = fxOn || page == PG_CAM || page == PG_PAUSE ? 560.f : page == PG_DASH ? 700.f : page == PG_CONF && a.Width < 600 ? 440.f : 600.f;
	const float tall = fxOn ? 0.f : page == PG_LOOK ? 730.f : page == PG_CAM ? (cfg.view == 2 ? 750.f : 640.f) + (a.Height > a.Width * 1.15f ? 460 : 0) : 0.f, k = min(tall > 0 ? min(1.f, max(page == PG_CAM ? .64f : .7f, a.Height / tall)) : 1.f, max(.6f, a.Width / need));
	backTop = false;
	NvFit(a, k, [&](RectF q) { if (fxOn) FxPage(q); else pages[page](q); });
}
// A prévia pequena que acompanha as páginas: a altura dela para esta largura.
static float NvAsideH(float w, float most)
{
	const float asp = cfg.view == 2 ? 16 / 9.f + 9 / 16.f : cfg.view ? 9 / 16.f : 16 / 9.f;
	return min(most, cfg.two ? w : (cfg.view == 2 ? w - 12 : w) / asp);
}
// A coluna da live nas outras telas: a prévia em cima, o chat embaixo, do lado em que ela está na tela inicial.
static void NvChatIn(RectF r)
{
	nvNow[L"bl4"] = r;
	nvWay[L"bl4"] = PointF(26, 0);
	const RectF q = NvSlide(L"bl4", r);
	NvIn in(L"bl4", q, 26, 0);
	headPad = 0;
	ChatPanel(q);
}
// A prévia e o chat enchendo um espaço, sem sobra em volta. Quando a prévia fica estreita demais para ele, o chat vai para o lado dela.
static void NvLiveBox(RectF b, bool row, float g, float most, bool talk = true)
{
	const float asp = cfg.view == 2 ? 16 / 9.f + 9 / 16.f : cfg.view ? 9 / 16.f : 16 / 9.f, in = cfg.view == 2 && !cfg.two ? 12.f : 0.f;
	const float bar = !row ? 0.f : 46.f, line = row ? bar + g : 0, whole = cfg.two ? b.Width * .6f : (b.Width - in) / asp;
	if (const float pw = b.Height * asp + in, left = b.Width - pw - g; !cfg.two && left >= 250 && b.Height < whole) {
		NvPreview(RectF(b.GetRight() - pw, b.Y, pw, b.Height));
		const float bh = row ? 102.f : 0.f;
		if (row) NvRow(RectF(b.X, b.Y, left, bh), left < 420);
		NvChatIn(RectF(b.X, b.Y + (row ? bh + g : 0), left, b.Height - (row ? bh + g : 0)));
		return;
	}
	float ph = min(min(whole, most), b.Height - line);
	const bool chat = talk && b.Height - line - g - 170 >= 150;
	if (chat) ph = min(ph, b.Height - line - g - max(170.f, min(b.Height * .28f, 260.f)));
	NvPreview(RectF(b.X, b.Y, b.Width, ph));
	if (row) NvRow(RectF(b.X, b.Y + ph + g, b.Width, bar), b.Width < 420);
	if (chat) NvChatIn(RectF(b.X, b.Y + ph + line + g, b.Width, b.Height - ph - line - g));
}
static void NvLiveCol(RectF &a, float sw, float g, float rest) // rest: o que as outras colunas precisam
{
	NvLoad();
	if (cfg.nvSz[7]) sw = min(max(280.f, a.Width - g - rest), max(280.f, CW * cfg.nvSz[7] / 1000));
	if (cfg.view == 1 && !cfg.two) sw = max(280.f, min(sw, a.Height * .62f * 9 / 16)); // em pé, a coluna fica da largura da prévia
	const bool left = false; // nos menus, a prévia e o chat ficam sempre na direita, onde quer que estejam no Início
	const RectF v(left ? a.X : a.GetRight() - sw, a.Y, sw, NvAsideH(sw, a.Height * .62f));
	NvPreview(v);
	const RectF h(v.X, v.GetBottom() + g, sw, a.Height - v.Height - g);
	if (h.Height > 120) {
		nvNow[L"bl4"] = h;
		nvWay[L"bl4"] = PointF(left ? -26.f : 26.f, 0);
		const RectF hr = NvSlide(L"bl4", h);
		NvIn in(L"bl4", hr, left ? -26.f : 26.f, 0);
		headPad = 0;
		ChatPanel(hr);
	}
	NvGrip(78, RectF(left ? v.GetRight() : v.X - g, a.Y, g, a.Height), [=](float mx, float) { cfg.nvSz[7] = min(700, max(150, (int)(((left ? mx - v.X : v.GetRight() - mx) - g / 2) / CW * 1000))); });
	a.Width -= sw + g;
	if (left) a.X += sw + g;
}
static void NvSet(RectF a)
{
	const float g = CW < 1200 ? 12.f : 16.f;
	const bool thin = CW < 600;
	nvRight = false;
	const bool own = fxOn || page == PG_CAM || page == PG_PAUSE; // estas já trazem a prévia grande
	if (thin && (nvList || !own)) { const float ph = NvAsideH(a.Width, a.Height * .27f); NvPreview(RectF(a.X, a.Y, a.Width, ph)); a.Y += ph + g; a.Height -= ph + g; }
	if (thin && nvList) { const std::wstring id = L"secs"; nvNow[id] = a; nvWay[id] = PointF(-40, 0); NvIn in(id, a, -40, 0); NvSecs(a); return; }
	if (thin) {
		const RectF b(a.X, a.Y, a.Width, 44);
		Shrink z(L"nvlista", b);
		Fill(b, 22, M().panel);
		Hover(L"nvlista", b, 22);
		Icon(L"\uE76B", RectF(b.X + 14, b.Y, 18, 44), 12, M().text);
		Txt(L"Todos os ajustes", RectF(b.X + 40, b.Y, b.Width - 50, 44), 14.5f, SEMI, M().text);
		Ring(L"nvlista", b, 22);
		Add(L"nvlista", b, [] { nvList = true; Redraw(); });
		NvPage(RectF(a.X, a.Y + 44 + g, a.Width, a.Height - 44 - g));
		return;
	}
	const float lw = a.Width < 760 ? 196.f : a.Width < 1000 ? 224.f : 264.f;
	// A live nunca some: sobrando largura ela fica do lado, com o chat embaixo; faltando, em cima da lista.
	const bool tall = a.Height > a.Width * 1.15f, side = !own && !tall && a.Width - lw - 2 * g - 280 >= 420 && a.Height >= 440, over = !own && !side && a.Height >= 640;
	if (side) { NvLiveCol(a, min(640.f, max(a.Width - lw < 860 ? 280.f : 300.f, (a.Width - lw - g) * .38f - g)), g, lw + g + min(460.f, a.Width - lw - g - 280)); nvRight = true; }
	RectF c(a.X + lw + g, a.Y, a.Width - lw - g, a.Height), l(a.X, a.Y, lw, a.Height);
	if (over) { // em pé: a prévia em cima da página e o chat embaixo dela, ainda na direita
		const float ph = NvAsideH(c.Width, a.Height * .27f), room = a.Height - ph - 2 * g - 620, ch = room >= 170 && !(cfg.view == 1 && !cfg.two) ? min(room, max(200.f, a.Height * .2f)) + g : 0;
		NvLiveBox(RectF(c.X, c.Y, c.Width, ph + ch), false, g, 9999);
		c.Y += ph + ch + g; c.Height -= ph + ch + g;
	} else if (!own && !side) {
		const float ph = NvAsideH(lw, a.Height * .34f);
		NvPreview(RectF(l.X, l.Y, lw, ph));
		l.Y += ph + g; l.Height -= ph + g;
	}
	{
		nvNow[L"secs"] = l;
		nvWay[L"secs"] = PointF(-26, 0);
		const RectF r = NvSlide(L"secs", l);
		NvIn in(L"secs", r, -26, 0);
		sideR = r;
		NvSecs(r);
	}
	NvPage(c);
}

// Webcam, Pausa e filtros: os ajustes de um lado e, do outro, a prévia com o chat embaixo, até o pé da tela.
static void NvSide(RectF &a, float lw)
{
	const float g = 14, bar = 46;
	const bool up = a.Height > a.Width * 1.15f || a.Width < lw + 330, thin = cfg.view == 1 && !cfg.two;
	const float asp = cfg.view == 2 ? 16 / 9.f + 9 / 16.f : cfg.view ? 9 / 16.f : 16 / 9.f, in = cfg.view == 2 && !cfg.two ? 12.f : 0.f;
	if (up) {
		const float ph = min(a.Height * (thin ? .32f : .42f), cfg.two ? a.Width * .6f : (a.Width - in) / asp), ch = min(a.Height * .24f, a.Height - ph - bar - 3 * g - 700);
		const float h = thin && a.Width - ph * asp - g >= 250 ? max(ph, 300.f) : ph + bar + g + (ch >= 170 ? ch + g : 0);
		NvLiveBox(RectF(a.X, a.Y, a.Width, h), true, g, 9999, ch >= 170);
		a.Y += h + g; a.Height -= h + g;
		return;
	}
	lw = cfg.nvSz[8] ? min(a.Width - g - 300, max(340.f, a.Width * cfg.nvSz[8] / 1000)) : min(560.f, max(lw, a.Width * .4f));
	if (!cfg.two && !thin) { // baixa demais para a largura toda: os ajustes ficam com o que sobraria em volta da prévia
		const float most = a.Height - bar - g, ph = most >= 430 ? most - g - max(180.f, most * .28f) : most, w = ph * asp + in;
		lw = max(lw, a.Width - g - w);
	}
	NvGrip(79, RectF(a.X + lw, a.Y, g, a.Height), [=, all = a](float mx, float) { cfg.nvSz[8] = min(800, max(150, (int)((mx - g / 2 - all.X) / all.Width * 1000))); });
	NvLiveBox(RectF(a.X + lw + g, a.Y, a.Width - lw - g, a.Height), true, g, 9999);
	a.Width = lw;
}
// Ajustes, Painéis: o que dá para mudar no desenho do visual novo.
static void NvPanels(float x, float &y, float w)
{
	const wchar_t *how = L"Arraste qualquer bloco. Em cima de outro, eles trocam de lugar.";
	const float h = TextH(Tr(how), w - 8, 14, REG) + 4;
	Txt(how, RectF(x + 4, y, w - 8, h), 14, REG, M().soft, 0, true);
	y += h + 12;
	if (CW >= 600) { Button(L"nvorg", RectF(x, y, w, 46), L"Organizar os blocos", 1, [] { NvEdit(true); }, L"\uE8A9"); y += 66; }
	static const int Z[] = {60, 70, 80, 90, 100, 110, 125};
	std::vector<std::wstring> o;
	for (int v : Z) o.push_back(std::to_wstring(v) + L"%");
	Group(x, y, w, L"Interface", {
		Sw(w, L"nvptra", L"Trancar os painéis", L"", cfg.nvLock, [] { NvLockSet(!cfg.nvLock); }),
		Pick(w, L"nvplug", L"Lugar da barra", {L"Esquerda", L"Direita", L"Em cima", L"Embaixo"}, nvRailAt, [](int i) { if (!NvShut()) NvRailCfg() = i; SaveCfg(); Redraw(); }),
		To(L"nvpbar", L"O que fica na barra", [] { if (!NvShut()) NvPop(POP_BAR, nvRailR); }, L"\uE8A9"),
		Pick(w, L"nvpprev", L"Lugar da prévia", {L"Esquerda", L"No meio", L"Direita"}, NvPreSpot(), [](int i) { NvPreAt(i, cfg.nvFlip); }),
		Sw(w, L"nvpbai", L"Prévia embaixo dos blocos", L"", cfg.nvFlip, [] { if (!NvShut()) cfg.nvFlip = !cfg.nvFlip; SaveCfg(); Redraw(); }),
		Sw(w, L"nvpgra", L"Cenas com miniaturas", L"", cfg.nvGrid, [] { NvSceneAs(cfg.nvGrid ? 0 : 2); }),
		Sw(w, L"nvpemp", L"Cenas uma embaixo da outra", L"", cfg.nvStack && !cfg.nvGrid, [] { NvSceneAs(cfg.nvStack && !cfg.nvGrid ? 0 : 1); }),
		Pick(w, L"uitam", L"Tamanho da interface", o, (int)(std::min_element(Z, Z + 7, [](int p, int q) { return abs(p - cfg.ui) < abs(q - cfg.ui); }) - Z), [](int i) { UiSet(Z[i]); }),
		Sw(w, L"nvpsom", L"Barras do som em pé", L"", cfg.nvUp, [] { if (NvShut()) return; cfg.nvUp = !cfg.nvUp; SaveCfg(); Redraw(); })});
	Group(x, y, w, L"", {To(L"nvpnor", L"Voltar ao padrão", NvReset, L"\uE72C", true)});
}

// ---------- um monitor ----------
// O desenho do monitor usa o papel de parede e a webcam da pessoa. Nada é guardado nem sai do PC.
static std::mutex nvWallMx;
static std::shared_ptr<Bitmap> nvWall; // pequeno, já no formato do monitor; com nvWallMx
static bool nvWallNew; // com nvWallMx
static std::atomic<bool> nvWallBusy{false};
static RECT NvMon() // o monitor em que a barrinha vai ficar
{
	const RECT a = OneArea();
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(MonitorFromRect(&a, MONITOR_DEFAULTTONEAREST), &mi);
	return mi.rcMonitor;
}
// Lê a imagem do Windows em outra linha de execução: ela pode ser grande ou estar num disco lento.
static void NvWallLoad()
{
	if (nvWallBusy.exchange(true)) return;
	std::thread([m = NvMon()] {
		const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
		std::unique_ptr<Bitmap> b;
		bool whole = false; // a imagem inteira, com sobra nos lados
		COLORREF bg = RGB(38, 44, 42);
#ifdef _WIN32
		std::wstring file;
		bg = GetSysColor(COLOR_DESKTOP);
		DESKTOP_WALLPAPER_POSITION how = DWPOS_FILL;
		IDesktopWallpaper *d = nullptr;
		if (com && SUCCEEDED(CoCreateInstance(CLSID_DesktopWallpaper, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&d)))) {
			UINT n = 0;
			d->GetMonitorDevicePathCount(&n);
			for (UINT i = 0; i < n && file.empty(); i++) {
				LPWSTR id = nullptr, p = nullptr;
				RECT r{};
				if (FAILED(d->GetMonitorDevicePathAt(i, &id))) continue;
				if (d->GetMonitorRECT(id, &r) == S_OK && EqualRect(&r, &m) && SUCCEEDED(d->GetWallpaper(id, &p)) && p) file = p;
				CoTaskMemFree(p);
				CoTaskMemFree(id);
			}
			d->GetPosition(&how);
			d->GetBackgroundColor(&bg);
			d->Release();
		}
		whole = how == DWPOS_FIT;
		wchar_t p[MAX_PATH] = L"";
		if (file.empty()) { SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, p, 0); file = p; }
		if (!file.empty()) {
			b.reset(Bitmap::FromFile(file.c_str()));
			if (!b || b->GetLastStatus() != Ok || !b->GetWidth()) { // formato que o app não abre, ou disco desligado: a cópia que o Windows guarda
				GetEnvironmentVariableW(L"APPDATA", p, MAX_PATH);
				b.reset(Bitmap::FromFile((std::wstring(p) + L"\\Microsoft\\Windows\\Themes\\TranscodedWallpaper").c_str()));
				if (b && (b->GetLastStatus() != Ok || !b->GetWidth())) b.reset();
			}
		}
#endif
		const float asp = (m.right - m.left) / (float)max(1, (int)(m.bottom - m.top));
		const int w = asp >= 1 ? 1280 : max(2, (int)(1280 * asp)), h = max(2, (int)(w / asp));
		auto out = std::make_shared<Bitmap>(w, h, PixelFormat32bppRGB);
		{
			Graphics g(out.get());
			g.Clear(Color(GetRValue(bg), GetGValue(bg), GetBValue(bg)));
			if (b) {
				g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
				g.SetPixelOffsetMode(PixelOffsetModeHalf);
				const float iw = (float)b->GetWidth(), ih = (float)b->GetHeight(), z = whole ? min(w / iw, h / ih) : max(w / iw, h / ih);
				g.DrawImage(b.get(), RectF((w - iw * z) / 2, (h - ih * z) / 2, iw * z, ih * z));
			}
		}
		b.reset();
		if (com) CoUninitialize();
		{ std::lock_guard<std::mutex> g(nvWallMx); nvWall = out; nvWallNew = true; }
		nvWallBusy = false;
		Redraw();
	}).detach();
}
// O papel de parede no tamanho exato em que aparece: esticar a cada quadro da webcam pesaria.
static bool NvWallDraw(RectF r, float rad)
{
	static std::shared_ptr<Bitmap> fit;
	std::shared_ptr<Bitmap> b;
	bool fresh;
	{ std::lock_guard<std::mutex> g(nvWallMx); b = nvWall; fresh = nvWallNew; nvWallNew = false; }
	if (!b) return false;
	const int w = max(2, (int)ceilf(r.Width * K)), h = max(2, (int)ceilf(r.Height * K));
	if (fresh || !fit || (int)fit->GetWidth() != w || (int)fit->GetHeight() != h) {
		fit = std::make_shared<Bitmap>(w, h, PixelFormat32bppRGB);
		Graphics g(fit.get());
		g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.DrawImage(b.get(), RectF(-1, -1, w + 2.f, h + 2.f));
	}
	NvPhoto(fit.get(), r, rad);
	return true;
}
// A webcam no desenho é a mesma da tela: mesmo formato, mesma moldura, ao vivo. Só com ela já ligada no app.
static bool nvBall; // o desenho está pedindo quadros
static bool nvBallSeen; // ele apareceu neste quadro da janela
static RECT nvBallR;
static void NvBallStop()
{
	if (!nvBall) return;
	nvBall = false;
	if (!oneOn) { BallSet(false, 0, 0); ballLast.clear(); }
}
static void NvBallTick() // chegou um quadro da câmera e o modo um monitor está desligado
{
	if (!nvBall) return;
	if (IsIconic(wnd) || !IsWindowVisible(wnd)) { NvBallStop(); return; } // volta no próximo desenho
	static double at;
	if (Now() - at < (cfg.ultra ? 200 : GetForegroundWindow() == wnd ? 30 : 95)) return;
	at = Now();
	InvalidateRect(wnd, &nvBallR, FALSE);
}
static void NvBallDraw(RectF t)
{
	const int w = max(2, Px(t.Width)), h = max(2, Px(t.Height));
	PointF p[2] = {{t.X, t.Y}, {t.GetRight(), t.GetBottom()}};
	Matrix m;
	G->GetTransform(&m);
	m.TransformPoints(p, 2);
	nvBallR = {(LONG)floorf(p[0].X) - 2, (LONG)floorf(p[0].Y) - 2, (LONG)ceilf(p[1].X) + 2, (LONG)ceilf(p[1].Y) + 2};
	nvBall = true;
	if (!oneOn) BallSet(true, w, h); // com a barrinha na tela, a webcam flutuante já pede os quadros
	if (ballLast.empty() || ballLw < 2 || ballLh < 2) {
		const float z = min(t.Width, t.Height);
		const RectF c(t.X + (t.Width - z) / 2, t.Y + (t.Height - z) / 2, z, z);
		Fill(c, z / 2, 0xE0101213);
		Icon(L"\uE714", c, z * .3f, 0xFFFFFFFF);
		return;
	}
	Bitmap b(ballLw, ballLh, ballLw * 4, PixelFormat32bppPARGB, ballLast.data());
	G->DrawImage(&b, t);
}
static void NvDrawScreen(RectF r)
{
	Dye dye(L"pag");
	Panel(r);
	RectF q = r;
	q.Inflate(-28, -28);
	const RECT mon = NvMon();
	const float mw = (float)max(1, (int)(mon.right - mon.left)), asp = min(2.4f, max(.5f, mw / max(1, (int)(mon.bottom - mon.top))));
	const float h = min(q.Height - 44, q.Width / asp), w = h * asp;
	if (h < 60) return;
	const RectF s(q.X + (q.Width - w) / 2, q.Y + (q.Height - 44 - h) / 2, w, h);
	const float u = min(w / 900, h / 506);
	static double seen = -1e9; // a pessoa pode ter trocado o papel de parede: confere cada vez que a página abre
	if (Now() - seen > 1500) NvWallLoad();
	seen = Now();
	Fill(s, 18 * u + 4, DarkMode() ? 0xFF050606 : 0xFFD5D8DA);
	RectF game = s;
	game.Inflate(-10 * u, -10 * u);
	if (!NvWallDraw(game, 12 * u + 2)) {
		GraphicsPath p;
		RoundPath(p, game, 12 * u + 2);
		LinearGradientBrush b(RectF(game.X - 1, game.Y - 1, game.Width + 2, game.Height + 2), Color(0xFF1E3A4C), Color(0xFF3B2A57), LinearGradientModeForwardDiagonal);
		G->FillPath(&b, &p);
	}
	// A barrinha vai para o lugar escolhido na hora.
	const int d = cfg.oneBlock ? 4 : min(3, max(0, cfg.barDock));
	const float L = 330 * u, T = 46 * u, m = 14 * u;
	RectF b = d == 0 ? RectF(game.GetRight() - T - m, game.Y + (game.Height - L) / 2, T, L) : d == 1 ? RectF(game.X + (game.Width - L) / 2, game.Y + m, L, T) : d == 2 ? RectF(game.X + (game.Width - L) / 2, game.GetBottom() - T - m, L, T) : d == 3 ? RectF(game.X + m, game.GetBottom() - T - m, L, T) : RectF(game.GetRight() - 190 * u - m, game.GetBottom() - 120 * u - m, 190 * u, 120 * u);
	b = RectF(Anim(L"umdesenho~x", b.X, 420), Anim(L"umdesenho~y", b.Y, 420), Anim(L"umdesenho~w", b.Width, 420), Anim(L"umdesenho~h", b.Height, 420));
	RectF face; // no lugar e no tamanho em que ela vai aparecer de verdade
	if (cfg.oneCam) {
		const float z = game.Width / mw;
		const bool on = CamShown() && !paused;
		if (on) BallAround(OneScale().k, ballBox);
		const float bw = cfg.oneW * z, x0 = on ? ballBox[0] : 0, y0 = on ? ballBox[1] : 0, x1 = on ? ballBox[2] : 1, y1 = on ? ballBox[3] : BallH(1000) / 1000.f;
		float cx = game.X + (cfg.oneX - mon.left) * z, cy = game.Y + (cfg.oneY - mon.top) * z;
		if (cfg.oneX == -1 && cfg.oneY == -1) { cx = game.X + m; cy = game.GetBottom() - m - bw * y1; }
		face = RectF(cx + bw * x0, cy + bw * y0, bw * (x1 - x0), bw * (y1 - y0));
		face.X = max(game.X + 4, min(game.GetRight() - 4 - face.Width, face.X));
		face.Y = max(game.Y + 4, min(game.GetBottom() - 4 - face.Height, face.Y));
	}
	const bool right = face.Width > 0 && face.X + face.Width / 2 > game.X + game.Width / 2;
	if (cfg.oneMini) {
		RectF t(game.X + m, game.Y + m, 170 * u, 96 * u);
		if (face.Width > 0 && face.IntersectsWith(t)) t.X = game.GetRight() - m - t.Width - (d == 0 ? T + m : 0);
		auto live = nvPics.find(SceneAir() * 2 + (cfg.view == 1));
		if (live != nvPics.end()) NvPhoto(live->second.get(), t, 10 * u); else { Fill(t, 10 * u, 0xFF0B0F10); Icon(L"\uE93E", t, 22 * u, 0xFFFFFFFF); }
		Stroke(t, 10 * u, 0x50FFFFFF, 1);
	}
	if (face.Width > 0) {
		if (CamShown() && !paused) { nvBallSeen = true; NvBallDraw(face); }
		else {
			const float z = min(face.Width, face.Height);
			const RectF c(face.X + (face.Width - z) / 2, face.Y + (face.Height - z) / 2, z, z);
			Fill(c, z / 2, 0xE0101213);
			Icon(L"\uE714", c, z * .3f, 0xFF8B918F);
		}
	}
	if (const float v = Anim(L"umdesenho~chat", cfg.oneChat ? 1.f : 0.f, 320); v > .01f) { // o chat, do lado que a webcam deixa livre
		const float cw = 168 * u, ch = 104 * u, side = Anim(L"umdesenho~lado", d == 0 ? T + 10 * u : 0, 420);
		const RectF t(right ? game.X + m : game.GetRight() - cw - m - side, game.GetBottom() - ch - m - (right && d == 3 ? T + m : 0) + (1 - v) * 14, cw, ch);
		Fill(t, 12 * u, Fade(0xF0101213, v));
		static const float ln[] = {.62f, .8f, .5f};
		for (int i = 0; i < 3; i++) { const float y = t.Y + (14 + i * 29) * u; Fill(RectF(t.X + 14 * u, y, t.Width * .24f, 6 * u), 3 * u, Fade(0xFF8B918F, v)); Fill(RectF(t.X + 14 * u, y + 11 * u, t.Width * ln[i], 7 * u), 3.5f * u, Fade(0xFFF3F5F4, v)); }
	}
	Fill(b, min(b.Width, b.Height) / 2, 0xF0101213);
	static const wchar_t *IC[] = {L"\uE720", L"\uE714", L"\uE8BD", L"\uE8C6", L"\uE769", L"\uE93E"};
	const bool up = b.Height > b.Width;
	const int n = 6;
	if (d < 4) for (int i = 0; i < n; i++) {
		const float k = (up ? b.Height : b.Width) / n, z = min(b.Width, b.Height);
		const RectF c = up ? RectF(b.X, b.Y + i * k, z, k) : RectF(b.X + i * k, b.Y, k, z);
		if (i == 5) { const float e = z * .72f; Fill(RectF(c.X + (c.Width - e) / 2, c.Y + (c.Height - e) / 2, e, e), e / 2, 0xFFC0FF2C); }
		Icon(IC[i], c, 17 * u + 2, i < 5 ? 0xFFFFFFFF : 0xFF0B0F00);
	} else Icon(L"\uE8A9", b, 30 * u, 0xFFFFFFFF);
	Txt(L"Só você vê a barrinha. Quem assiste vê o jogo.", RectF(q.X, s.GetBottom() + 14, q.Width, 26), 14, SEMI, M().soft, 1);
}
static void NvOne(RectF a)
{
	const float g = CW < 1200 ? 12.f : 16.f;
	float up = 0;
	const bool wide = a.Width >= 760, col = a.Width >= 940 && a.Height >= 440 && a.Height <= a.Width * 1.15f, tall = !col && wide && a.Height >= 760;
	if (col) NvLiveCol(a, min(480.f, max(300.f, a.Width * .29f)), g, min(760.f, a.Width - 316));
	else if (!tall) { // a live continua à vista
		const float w = wide ? min(420.f, a.Width * .42f) : a.Width, ph = NvAsideH(w, wide ? max(96.f, min(a.Height * .4f, a.Height - g - 540)) : a.Height * .25f);
		NvPreview(RectF(a.X, a.Y, w, ph));
		if (!wide) { a.Y += ph + g; a.Height -= ph + g; }
		up = wide ? ph + g : 0;
	}
	const RectF l = wide ? RectF(a.X, a.Y + up, min(420.f, a.Width * .42f), a.Height - up) : RectF(a.X, a.Y, a.Width, a.Height > 800 ? 560.f : a.Height);
	if (tall) { // em pé: prévia e chat na direita, e o desenho embaixo
		const RectF c(l.GetRight() + g, a.Y, a.Width - l.Width - g, a.Height);
		const float ph = NvAsideH(c.Width, c.Height * .3f), ch = max(200.f, c.Height * .3f);
		NvLiveBox(RectF(c.X, c.Y, c.Width, ph + g + ch), false, g, 9999);
		up = ph + ch + 2 * g;
	}
	const RectF s = wide ? RectF(l.GetRight() + g, a.Y + (tall ? up : 0), a.Width - l.Width - g, a.Height - (tall ? up : 0)) : RectF(a.X, l.GetBottom() + g, a.Width, a.Height - l.Height - g);
	if (s.Height > 180) { nvNow[L"umtela"] = s; nvWay[L"umtela"] = PointF(26, 0); NvIn in(L"umtela", s, 26, 0, 60); NvDrawScreen(s); }
	nvNow[L"umlista"] = l;
	nvWay[L"umlista"] = PointF(-26, 0);
	NvIn in(L"umlista", l, -26, 0);
	Dye dye(L"pag");
	Panel(l);
	const float x = l.X + 20, w = l.Width - 40;
	float y = l.Y + 16;
	Txt(L"Um monitor", RectF(x, y, w, 32), 20, SEMI, M().text);
	y += 36;
	const wchar_t *how = L"O Belero vira uma barrinha em cima do jogo. Só você vê.";
	const float hh = TextH(Tr(how), w, 14, REG) + 4;
	Txt(how, RectF(x, y, w, hh), 14, REG, M().soft, 0, true);
	y += hh + 12;
	Fill(RectF(x - 6, y, w + 12, 52), 16, M().block);
	NvLineOn(L"gone", RectF(x - 6, y + 2, w + 12, 48), L"\uE7F4", L"Modo um monitor", cfg.one, NvOneSwap);
	y += 64;
	const float y1 = y;
	Txt(L"Lugar da barrinha", RectF(x, y, w, 22), 13, SEMI, M().soft);
	y += 26;
	const int at = cfg.oneBlock || cfg.barDock > 2 ? 3 : cfg.barDock == 1 ? 0 : cfg.barDock == 0 ? 1 : 2;
	Seg(L"nvlugar", RectF(x, y, w, 42), {L"Em cima", L"Do lado", L"Embaixo", L"Outro"}, at, [](int i) { if (i == 3) { MenuBarAt(); return; } BarForm(i == 0 ? 1 : i == 1 ? 0 : 2); SaveCfg(); Redraw(); });
	y += 54;
	const float foot = 60, tip = 96, row = max(36.f, min(48.f, (l.GetBottom() - foot - tip - y) / 4));
	auto sw = [&](const wchar_t *id, const wchar_t *icon, const wchar_t *t, bool on, std::function<void()> fn) { NvLineOn(id, RectF(x - 8, y, w + 16, row), icon, t, on, fn); y += row; };
	sw(L"onec", L"\uE714", L"Webcam na tela", cfg.oneCam, [] { cfg.oneCam = !cfg.oneCam; SaveCfg(); Redraw(); });
	sw(L"onem", L"\uE7F4", L"Miniatura da live", cfg.oneMini, [] { cfg.oneMini = !cfg.oneMini; SaveCfg(); Redraw(); });
	sw(L"onech", L"\uE8BD", L"Chat", cfg.oneChat, [] { cfg.oneChat = !cfg.oneChat; SaveCfg(); Redraw(); });
	sw(L"oneu", L"\uE9D9", L"Consumo do PC", OneUse(), [] { OneUse() = !OneUse(); SaveCfg(); Redraw(); });
	if (const float off = Anim(L"umlig~", cfg.one ? 0.f : 1.f, 220); off > .01f) Fill(RectF(x - 10, y1 - 2, w + 20, y - y1 + 4), 0, Fade(M().panel | 0xFF000000, .55f * off)); // desligado: as escolhas ficam apagadas, mas ainda dá para mexer
	const float by = l.GetBottom() - foot, th = by - 12 - (y + 8);
	if (th > 60) {
		const RectF c(x, y + 8, w, min(th, TextH(L"Em tela cheia, o jogo cobre a barrinha. Use janela sem borda.", w - 58, 13, REG) + 50));
		Fill(c, 16, M().block);
		Icon(L"\uE946", RectF(c.X + 14, c.Y + 14, 20, 20), 15, M().text);
		Txt(L"Jogo em janela", RectF(c.X + 44, c.Y + 12, w - 56, 22), 14, SEMI, M().text);
		Txt(L"Em tela cheia, o jogo cobre a barrinha. Use janela sem borda.", RectF(c.X + 44, c.Y + 35, w - 58, c.Height - 40), 13, REG, M().soft, 0, true);
	}
	const RectF b(x, by, w, 46);
	Shrink z(L"nvusar", b);
	Fill(b, 23, SelBg());
	Hover(L"nvusar", b, 23);
	Txt(L"Usar agora", b, 15, SEMI, SelFg(), 1);
	Ring(L"nvusar", b, 23);
	Add(L"nvusar", b, [] { // as escolhas desta página valem como estão
		if (!cfg.nvKnow && OneTell()) return;
		cfg.one = true;
		cfg.oneHide = false;
		SaveCfg();
		ShowWindow(wnd, SW_MINIMIZE);
	});
}
static bool nvPass, nvNever;
static bool OneTell()
{
	if (nvPass || Away()) return false;
	if (!Novo()) { Confirm(L"Deixe o jogo em janela sem borda: em tela cheia, ele cobre a barrinha.", L"Entendi, usar agora", [] { cfg.nvKnow = true; OneStart(); }); return true; }
	nvNever = false;
	nvPop = POP_ONE;
	Redraw();
	return true;
}

// ---------- janelinhas ----------
static RectF NvPopBox(float w, float h, int from) // from: 0 ao lado, 1 embaixo, 2 em cima, 3 no meio
{
	w = min(w, CW - 24); h = min(h, CH - 24);
	RectF r;
	if (from == 0) { // ao lado da barra, em qualquer beirada
		const float cx = nvPopAt.X + (nvPopAt.Width - w) / 2;
		r = nvRailAt == 3 ? RectF(cx, nvPopAt.Y - h - 14, w, h) : nvRailAt == 2 ? RectF(cx, nvPopAt.GetBottom() + 14, w, h) : RectF(nvRailAt == 1 ? nvPopAt.X - w - 16 : nvPopAt.GetRight() + 16, nvPopAt.Y - 60, w, h);
	}
	else if (from == 1) r = RectF(nvPopAt.GetRight() - w, nvPopAt.GetBottom() + 10, w, h);
	else if (from == 2) r = RectF(nvPopAt.GetRight() - w, nvPopAt.Y - h - 10, w, h);
	else r = RectF((CW - w) / 2, (CH - h) / 2, w, h);
	r.X = max(12.f, min(CW - 12 - w, r.X));
	r.Y = max(12.f, min(CH - 12 - h, r.Y));
	return r;
}
// Um quadradinho com ícone e nome. on: -1 é um botão comum; 0 e 1 são desligado e ligado.
static void NvTile(const std::wstring &id, RectF q, const wchar_t *icon, const wchar_t *name, int on, DWORD tint, bool face, std::function<void()> fn)
{
	Shrink z(id, q);
	const float v = Anim(id + L"~on", on > 0 ? 1.f : 0.f, 220);
	Fill(q, 14, Mix(on < 0 ? M().block : Mix(M().panel | 0xFF000000, M().block, .5f), SelBg(), on < 0 ? 0 : v));
	Hover(id, q, 14);
	const DWORD ink = on < 0 ? M().text : Mix(M().soft, SelFg(), v);
	const float ih = 22, y = q.Y + (q.Height - ih - 20) / 2;
	if (face) DotFace(RectF(q.X + (q.Width - 22) / 2, y, 22, 22));
	else Icon(icon, RectF(q.X, y, q.Width, ih), 17 * Pop(id), tint && v < .5f ? tint : ink);
	const float room = q.Width - 10, tw = TextW(name, 12, SEMI), fs = tw > room ? max(9.f, 12 * room / tw) : 12.f;
	Txt(name, RectF(q.X + 5, y + ih + 3, room, 18), fs, SEMI, ink, 1);
	Ring(id, q, 14);
	Add(id, q, fn);
}
static void NvTiles(RectF a, float gap, int cols, float th, const std::wstring &keys, bool pick)
{
	const float w = (a.Width - gap * (cols - 1)) / cols;
	for (size_t i = 0; i < keys.size(); i++) {
		const NvIcon &q = *NvIconOf(keys[i]);
		const RectF c(a.X + (i % cols) * (w + gap), a.Y + (i / cols) * (th + gap), w, th);
		NvIn in(Prog(nvBorn[L"pop"] + 14. * i, 280), c, 0, 8);
		const std::wstring id = (pick ? L"nvtem" : L"nvmt") + std::wstring(1, q.k);
		if (pick) NvTile(id, c, NvIconPic(q), NvIconName(q), nvOrd.find(q.k) != nvOrd.npos, 0, false, [k = q.k] { const size_t i = nvOrd.find(k); if (i == nvOrd.npos) nvOrd += k; else nvOrd.erase(i, 1); NvBarSave(); });
		else NvTile(id, c, NvIconPic(q), NvIconName(q), NvLit(q) ? 1 : -1, q.k == L'f' ? CafeTone() : 0, q.k == L'q', [k = q.k] { NvItemGo(k); });
	}
}
// Mais: tudo o que não está na barra, com o mesmo ícone e o mesmo nome.
static void NvPopMore()
{
	std::wstring keys;
	for (auto &q : NVI) if (nvShown.find(q.k) == nvShown.npos && (!NvFixed(q.k) || (CW < 600 && q.k != L'f'))) keys += q.k;
	const bool back = !undo.empty();
	const int cols = CW < 700 ? 3 : 4, rows = ((int)keys.size() + cols - 1) / cols;
	const float gap = 8, foot = 58.f + (back ? 46 : 0), th = min(66.f, (CH - 60 - 32 - foot) / max(1, rows) - gap), w = min(CW - 24, cols * 104.f + 32);
	const RectF r = NvPopBox(w, 32 + rows * (th + gap) - gap + foot, 0);
	nvPopR = r;
	Fill(r, 22, Mix(M().panel | 0xFF000000, M().text, DarkMode() ? .05f : 0.f));
	hits.push_back({r, [] {}, nullptr, 0, L"solonv"});
	NvTiles(RectF(r.X + 16, r.Y + 16, w - 32, 0), gap, cols, th, keys, false);
	float y = r.GetBottom() - foot + 2;
	if (back) { NvLine(L"desfaz", RectF(r.X + 10, y, w - 20, 44), L"\uE7A7", L"Desfazer", L"", [] { nvPop = POP_NONE; UndoGo(true); }); y += 46; }
	NvLine(L"nvbarop", RectF(r.X + 10, y, w - 20, 44), L"\uE8A9", L"O que fica na barra", L"", [] { nvPop = POP_NONE; if (!NvShut()) NvPop(POP_BAR, nvRailR); });
}
// A barra do jeito da pessoa: em que beirada ela fica e o que aparece nela. Cada clique já vale.
static void NvPopBar()
{
	std::wstring keys;
	for (auto &q : NVI) if (!NvFixed(q.k)) keys += q.k;
	const int cols = CW < 700 ? 4 : 6, rows = ((int)keys.size() + cols - 1) / cols;
	const wchar_t *how = L"Clique para pôr ou tirar. Na barra, arraste para mudar a ordem.";
	const float gap = 8, w = min(CW - 24, cols * 98.f + 40), hh = TextH(Tr(how), w - 40, 13, REG) + 4, top = 62 + 26 + 42 + 18 + 26 + hh + 8, foot = 68;
	const float th = min(62.f, (CH - 40 - top - foot) / rows - gap);
	RectF at = nvPopAt;
	at.Y += 60 + 8;
	nvPopAt = nvRailR;
	const RectF r = NvPopBox(w, top + rows * (th + gap) - gap + foot, 0);
	(void)at;
	nvPopR = r;
	Fill(r, 24, Mix(M().panel | 0xFF000000, M().text, DarkMode() ? .05f : 0.f));
	hits.push_back({r, [] {}, nullptr, 0, L"solonv"});
	const float x = r.X + 20, in = w - 40;
	float y = r.Y + 16;
	Txt(L"Lugar da barra", RectF(x, y, in, 30), 18, SEMI, M().text);
	y += 42;
	static const int SIDE[] = {0, 1, 2, 3};
	Fill(RectF(x, y, in, 42), 21, M().block);
	Seg(L"nvbarlado", RectF(x, y, in, 42), {L"Esquerda", L"Direita", L"Em cima", L"Embaixo"}, nvRailAt, [](int i) { NvRailCfg() = SIDE[i & 3]; SaveCfg(); Redraw(); });
	y += 42 + 22;
	Txt(L"O que fica na barra", RectF(x, y, in, 26), 18, SEMI, M().text);
	y += 28;
	Txt(how, RectF(x, y, in, hh), 13, REG, M().soft, 0, true);
	y += hh + 10;
	NvTiles(RectF(x, y, in, 0), gap, cols, th, keys, true);
	const float bw = (in - 10) / 2, by = r.GetBottom() - 58;
	const RectF a(x + bw + 10, by, bw, 42), b(x, by, bw, 42);
	{ Shrink z(L"nvbarzera", b); Fill(b, 21, M().raised); Hover(L"nvbarzera", b, 21); Txt(L"Voltar ao padrão", b, 14, SEMI, M().text, 1); Ring(L"nvbarzera", b, 21); Add(L"nvbarzera", b, [] { cfg.nvBar.clear(); cfg.nvRail = 0; cfg.nvRailUp = 2; SaveCfg(); Redraw(); }); }
	{ Shrink z(L"nvbarok", a); Fill(a, 21, SelBg()); Hover(L"nvbarok", a, 21); Txt(L"Pronto", a, 14.5f, SEMI, SelFg(), 1); Ring(L"nvbarok", a, 21); Add(L"nvbarok", a, NvPopEnd); }
}
static void NvPopUse()
{
	const float n = 5.f + !ViewPlats().empty();
	const RectF r = NvPopBox(310, 66 + n * 48 + 56, 2);
	nvPopR = r;
	Fill(r, 22, Mix(M().panel | 0xFF000000, M().text, DarkMode() ? .05f : 0.f));
	hits.push_back({r, [] {}, nullptr, 0, L"solonv"});
	Txt(L"Consumo do PC", RectF(r.X + 20, r.Y + 14, r.Width - 40, 30), 17, SEMI, M().text);
	NvUseRows(RectF(r.X + 14, r.Y + 52, r.Width - 28, n * 48));
	NvWord(L"consumo", RectF(r.X + 14, r.GetBottom() - 52, r.Width - 28, 38), L"Ver tudo e escolher", L"\uE9D9", [] { nvPop = POP_NONE; UseOpen(); }, true);
	useRect = r;
}
static void NvPopLive()
{
	std::vector<int> ps;
	for (int i = 0; i < P_COUNT; i++) if (PlatSee(i)) ps.push_back(i);
	const bool room = std::none_of(nvAt.begin(), nvAt.end(), [](const NvBlk &q) { return q.b == 2 || q.b == NB_LIVE; }); // com o título já à vista, ele não repete
	const float w = 380, rh = 48, th = room ? max(titH, 150.f) : 0;
	float h = 60 + th + 30 + ps.size() * rh + 44 + 2 * rh + 76;
	const RectF r = NvPopBox(w, h, CW < 600 ? 1 : 0); // ao lado da barra
	nvPopR = r;
	Fill(r, 24, Mix(M().panel | 0xFF000000, M().text, DarkMode() ? .05f : 0.f));
	hits.push_back({r, [] {}, nullptr, 0, L"solonv"});
	Txt(L"Tudo pronto?", RectF(r.X + 20, r.Y + 16, w - 80, 32), 20, SEMI, M().text);
	NvRound(L"nvpfecha", RectF(r.GetRight() - 48, r.Y + 16, 32, 32), L"\uE711", false, NvPopEnd, 11);
	float y = r.Y + 54;
	if (room) { NvBare b; headPad = 0; TitlePanel(RectF(r.X, y, r.Width, th)); y += th; }
	Txt(L"Onde vai passar", RectF(r.X + 20, y + 2, w - 40, 24), 13, SEMI, M().soft);
	y += 28;
	// Janela baixa ou muitas plataformas: a lista rola.
	const float high = min(ps.size() * rh, max(rh, r.GetBottom() - 76 - 2 * rh - 44 - y));
	const RectF list(r.X + 6, y, w - 12, high);
	nvLiveView = list;
	nvLiveMax = max(0, (int)ceilf(ps.size() * rh - high));
	nvLiveOff = min(nvLiveMax, max(0, nvLiveOff));
	const float end = y + high;
	y -= Glide(L"nvplr", nvLiveOff);
	const size_t from = hits.size();
	Region was;
	G->GetClip(&was);
	if (nvLiveMax) G->SetClip(list, CombineModeIntersect);
	for (int i : ps) {
		const RectF q(r.X + 12, y, w - 24, rh);
		const std::wstring id = L"nvpl" + std::to_wstring(i);
		Hover(id, q, 12);
		PlatformBadge(i, q.X + 8, q.Y + 9, 30);
		Txt(PLAT[i], RectF(q.X + 50, q.Y, 130, rh), 14.5f, SEMI, M().text);
		if (cfg.plat[i] && cfg.key[i].empty()) Txt(L"Falta a chave", RectF(q.X + 150, q.Y, q.Width - 214, rh), 12.5f, REG, M().live, 2);
		Switch(id, RectF(q.X, q.Y, q.Width - 8, rh), cfg.plat[i]);
		Ring(id, q, 12);
		Add(id, q, [i] { PlatToggle(i); });
		y += rh;
	}
	if (nvLiveMax) {
		G->SetClip(&was);
		HitClip(from, list);
		const float k = high * high / (ps.size() * rh);
		Fill(RectF(r.GetRight() - 9, list.Y + (high - k) * nvLiveOff / nvLiveMax, 4, k), 2, M().faint);
	}
	y = end;
	NvLine(L"nvpmais", RectF(r.X + 12, y, w - 24, 42), L"\uE710", L"Adicionar plataforma", L"", PlatAddMenu);
	NvLineOn(L"nvprec", RectF(r.X + 12, r.GetBottom() - 72 - rh, w - 24, rh), L"\uE7C8", L"Gravar também no PC", cfg.recLive, [] { cfg.recLive = !cfg.recLive; SaveCfg(); Redraw(); });
	NvLine(L"nvpconf", RectF(r.X + 12, r.GetBottom() - 72 - 2 * rh, w - 24, rh), L"\uE73E", L"Conferir tudo antes", L"", [] { nvPop = POP_NONE; CkOpen(); });
	const RectF b(r.X + 16, r.GetBottom() - 66, w - 32, 50);
	Shrink z(L"nvpvai", b);
	Fill(b, 25, A().bg);
	Hover(L"nvpvai", b, 25);
	const float tw = TextW(L"Entrar ao vivo", 16, SEMI), tx = b.X + (b.Width - tw - 28) / 2;
	Icon(L"\uE93E", RectF(tx, b.Y, 18, 50), 17 * Pop(L"nvpvai"), A().fg);
	Txt(L"Entrar ao vivo", RectF(tx + 28, b.Y, tw + 6, 50), 16, SEMI, A().fg);
	Ring(L"nvpvai", b, 25);
	Add(L"nvpvai", b, [] { nvPop = POP_NONE; if (!AnyLive()) ToggleLive(); Redraw(); });
}
static void NvPopColor()
{
	const bool can = FxCan(), clear = can && FxNow() >> 25;
	const float w = 340, h = 60 + (can ? 50 : 0) + 96 + 132 + 54 + 96 + (clear ? 50 : 0);
	RectF r = NvPopBox(w, h, 3);
	r.X = nvPopAt.GetRight() + 12 + w < CW ? nvPopAt.GetRight() + 12 : nvPopAt.X - 12 - w > 0 ? nvPopAt.X - 12 - w : r.X;
	r.Y = max(12.f, min(CH - 12 - r.Height, nvPopAt.Y));
	nvPopR = r;
	Fill(r, 24, Mix(M().panel | 0xFF000000, M().text, DarkMode() ? .05f : 0.f));
	hits.push_back({r, [] {}, nullptr, 0, L"solonv"});
	Txt(Tr(L"Cor do bloco") + L": " + Tr(NvName(nvPopB)), RectF(r.X + 18, r.Y + 14, w - 74, 32), 17, SEMI, M().text);
	NvRound(L"nvpfecha", RectF(r.GetRight() - 48, r.Y + 14, 32, 32), L"\uE711", false, NvPopEnd, 11);
	const float x = r.X + 18, in = w - 36;
	float y = r.Y + 56;
	if (can) {
		const int now = clear ? 2 : FxNow() & MY_TWO ? 1 : 0;
		Seg(L"nvcjeito", RectF(x, y, in, 40), {L"Lisa", L"Degradê", L"Vidro"}, now, [](int i) {
			if (dyeKey.back() == L':') DyePick(dyeKey.substr(0, dyeKey.size() - 1));
			FxTwo(i == 1);
			FxClear(i == 2 ? 45 : 0);
			if (i == 1) DyePick(dyeKey + L":");
			SaveCfg(); Redraw();
		});
		y += 50;
	}
	if (clear) {
		const float v = min(100u, FxNow() >> 25) / 100.f;
		Txt(L"Transparência", RectF(x, y, in - 50, 20), 13, SEMI, M().text);
		Txt(std::to_wstring((int)roundf(v * 100)) + L"%", RectF(x, y, in, 20), 13, REG, M().soft, 2);
		Slider(L"mtclaro", RectF(x, y + 20, in, 24), v, [](float q) { FxClear(max(5, (int)roundf(q * 20) * 5)); });
		y += 50;
	}
	const unsigned now = PartColor(dyeKey);
	if (dragId.empty()) dyePick = now;
	const float st = in / 8, d = min(32.f, st - 7);
	for (int i = 0; i < 16; i++) {
		const RectF q(x + (i % 8) * st + (st - d) / 2, y + (i / 8) * 42, d, d);
		const std::wstring id = L"amostra" + std::to_wstring(i);
		Shrink z(id, q);
		Fill(q, d / 2, 0xFF000000 | SWATCH[i].c);
		Stroke(q, d / 2, M().border, 1);
		const float on = Anim(id + L"~on", now == SWATCH[i].c ? 1.f : 0.f, 220);
		if (on > .01f) { RectF o = q; o.Inflate(3.5f * on, 3.5f * on); Stroke(o, d / 2 + 3.5f * on, Fade(M().text, on), 2.2f); }
		Ring(id, q, d / 2);
		Add(id, q, [i] { PartSet((int)SWATCH[i].c); DyePick(dyeKey); SaveCfg(); Redraw(); });
	}
	y += 92;
	hueOf = &dyePick;
	HueBox(x, y, in - 42, 120);
	y += 132;
	HexField(RectF(x, y, in, 42), now);
	y += 52;
	NvLine(L"nvctema", RectF(x - 8, y, in + 16, 40), L"\uE7A7", L"Voltar à do tema", L"", [] { std::wstring k = dyeKey; if (k.back() == L':') k.pop_back(); DyeSet(k, -1); if (MyAt(cfg.blend)) { FxTwo(false); FxClear(0); } DyePick(k); SaveCfg(); Redraw(); });
	NvLine(L"nvctodos", RectF(x - 8, y + 42, in + 16, 40), L"\uE8A9", L"Usar em todos", L"", [] { const unsigned c = PartColor(dyeKey); const std::wstring k = dyeKey; DyePick(L"blocos"); PartSet((int)c); DyePick(k); SaveCfg(); Redraw(); });
}
static void NvPopOne()
{
	for (int i = 0; i < 5; i++) if (preVisible[i]) { Fill(preRect[i], 22, DarkMode() ? 0xFF15161A : M().raised | 0xFF000000); preVisible[i] = false; }
	const float up = NvEase(Prog(nvBorn[L"pop"], 300));
	Fill(RectF(-1, -1, CW + 2, CH + 2), 0, (DWORD)(up * 0x9C) << 24);
	const float w = min(560.f, CW - 24), in = 28;
	const wchar_t *how = L"Com um monitor só, o Belero vira uma barrinha em cima do jogo. Ela só aparece se o jogo estiver em janela ou em janela sem borda.", *where = L"Onde mudar: abra o jogo, vá em Vídeo ou Gráficos e troque o modo de tela.";
	const float h1 = TextH(Tr(how), w - 2 * in, 15, REG) + 6, h2 = TextH(Tr(where), w - 2 * in, 14, REG) + 6, ih = min(170.f, (w - 2 * in - 16) / 2 * .66f), stack = w < 460 ? 54.f : 0.f;
	const RectF r = NvPopBox(w, 24 + 40 + h1 + 16 + ih + 34 + h2 + 16 + 44 + 14 + 48 + stack + 24, 3);
	nvPopR = r;
	Fill(r, 28, Mix(M().panel | 0xFF000000, M().text, DarkMode() ? .05f : 0.f));
	hits.push_back({r, [] {}, nullptr, 0, L"solonv"});
	float y = r.Y + 22;
	Txt(L"Deixe o jogo em janela", RectF(r.X + in, y, w - 2 * in, 34), 22, SEMI, M().text);
	y += 40;
	Txt(how, RectF(r.X + in, y, w - 2 * in, h1), 15, REG, M().soft, 0, true);
	y += h1 + 14;
	const float iw = (w - 2 * in - 16) / 2;
	for (int i = 0; i < 2; i++) {
		const RectF c(r.X + in + i * (iw + 16), y, iw, ih);
		Fill(c, 16, i ? M().block : DarkMode() ? 0xFF0B0C0C : 0xFFDDE0E2);
		RectF g = c;
		if (i) g.Inflate(-4, -4); else g.Inflate(-14, -14);
		GraphicsPath p;
		RoundPath(p, g, i ? 13.f : 8.f);
		LinearGradientBrush b(RectF(g.X - 1, g.Y - 1, g.Width + 2, g.Height + 2), Color(0xFF1E3A4C), Color(0xFF3B2A57), LinearGradientModeForwardDiagonal);
		G->FillPath(&b, &p);
		if (!i) { // a barrinha aparece em cima do jogo, chegando de lado
			const float k = NvStill() ? 1.f : NvEase(Prog(nvBorn[L"pop"] + 350, 600)), bw = 26, bh = g.Height * .7f;
			Fill(RectF(g.GetRight() - (bw + 8) * k, g.Y + (g.Height - bh) / 2, bw, bh), 13, Fade(0xFF101213, k));
			Fill(RectF(g.GetRight() - (bw + 8) * k + 5, g.Y + (g.Height - bh) / 2 + 6, 16, 16), 8, Fade(0xFFC0FF2C, k));
		}
		const RectF o(c.GetRight() - 34, c.Y + 10, 24, 24);
		Fill(o, 12, i ? M().live : 0xFF2FB36A);
		Icon(i ? L"\uE711" : L"\uE73E", o, 11, 0xFFFFFFFF);
		Txt(i ? L"Tela cheia" : L"Janela sem borda", RectF(c.X, c.GetBottom() + 6, iw, 24), 14, SEMI, M().text, 1);
	}
	y += ih + 38;
	Txt(where, RectF(r.X + in, y, w - 2 * in, h2), 14, REG, M().soft, 0, true);
	y += h2 + 8;
	{
		const RectF q(r.X + in - 8, y, w - 2 * in + 16, 44);
		NvLineOn(L"nvnunca", q, L"\uE7B3", L"Não mostrar de novo", nvNever, [] { nvNever = !nvNever; Redraw(); });
	}
	y += 56;
	auto go = [] { if (nvNever) cfg.nvKnow = true; nvPop = POP_NONE; nvPass = true; OneStart(); nvPass = false; };
	const float bw = stack > 0 ? w - 2 * in : (w - 2 * in - 12) / 2;
	const RectF a(stack > 0 ? r.X + in : r.X + in + bw + 12, y, bw, 48), b(r.X + in, stack > 0 ? y + 54 : y, bw, 48);
	{ Shrink z(L"nvumnao", b); Fill(b, 24, M().raised); Hover(L"nvumnao", b, 24); Txt(L"Agora não", b, 15, SEMI, M().text, 1); Ring(L"nvumnao", b, 24); Add(L"nvumnao", b, NvPopEnd); }
	{ Shrink z(L"nvumsim", a); Fill(a, 24, SelBg()); Hover(L"nvumsim", a, 24); Txt(L"Entendi, usar agora", a, 15, SEMI, SelFg(), 1); Ring(L"nvumsim", a, 24); Add(L"nvumsim", a, go); }
}
// Nova cena: a que está na tela agora ou uma pronta. Um clique e ela já entra.
static void NvPopScene()
{
	const int all = PRONTA_N + 1;
	int cols = CW < 700 ? 2 : 5;
	while (cols < 5 && 90 + (all + cols - 1) / cols * (((min(CW - 24, cols * 196.f + 40) - 40 - 12 * (cols - 1)) / cols) * 9 / 16 + 42) > CH) cols++; // janela baixa: mais por linha
	const int rows = (all + cols - 1) / cols;
	const float gap = 12, in = 20, top = 58, name = 30, room = min(CW - 24, cols * 196.f + 2 * in) - 2 * in;
	float tw = (room - gap * (cols - 1)) / cols;
	tw = min(tw, max(70.f, ((CH - 40 - top - in + gap) / rows - gap - name) * 16 / 9));
	const float th = tw * 9 / 16, w = max(300.f, tw * cols + gap * (cols - 1) + 2 * in), h = top + rows * (th + name + gap) - gap + in - 6;
	const RectF r = NvPopBox(w, h, 3);
	nvPopR = r;
	Fill(r, 24, Mix(M().panel | 0xFF000000, M().text, DarkMode() ? .05f : 0.f));
	hits.push_back({r, [] {}, nullptr, 0, L"solonv"});
	Txt(L"Nova cena", RectF(r.X + in, r.Y + 14, r.Width - 2 * in - 44, 34), 18, SEMI, M().text);
	RoundIcon(L"nvpfecha", RectF(r.GetRight() - in - 34, r.Y + 14, 34, 34), L"\uE711", NvPopEnd);
	const float x0 = r.X + (r.Width - (tw * cols + gap * (cols - 1))) / 2;
	for (int i = 0; i < all; i++) {
		const RectF q(x0 + (i % cols) * (tw + gap), r.Y + top + (i / cols) * (th + name + gap), tw, th);
		NvIn at(Prog(nvBorn[L"pop"] + 18. * i, 300), q, 0, 10);
		const std::wstring id = L"nvcenap" + std::to_wstring(i);
		Shrink z(id, q);
		ReadyDraw(q, i - 1);
		const float v = Anim(id + L"~h", hoverId == id ? 1.f : 0.f, 200);
		if (v > .01f) { RectF o = q; o.Inflate(2, 2); Stroke(o, 14, Fade(SelBg() | 0xFF000000, v), 2); }
		const std::wstring t = Tr(i ? PRONTAS[i - 1].name : L"Como está agora");
		const float one = TextW(t, 13, SEMI);
		rawText = true;
		Txt(t, RectF(q.X, q.GetBottom() + 5, q.Width, 20), one > tw ? max(9.f, 13 * tw / one) : 13.f, SEMI, M().text, 1);
		rawText = false;
		Ring(id, q, 12);
		Add(id, RectF(q.X, q.Y, q.Width, q.Height + name), [i] { nvPop = POP_NONE; if (i) SceneReady(i - 1); else NewScene(); });
	}
}
static void SceneAsk()
{
	if (NvShut()) return;
	if (cfg.mine.size() >= 6) { NewScene(); return; } // ela avisa que não cabe mais
	if (Novo()) { if (CW >= 600 && page != PG_STUDIO) Go(PG_STUDIO); nvPop = POP_NONE; NvPop(POP_SCN, RectF()); return; }
	MenuB b;
	b.head(L"Nova cena");
	b.add(b.m, L"Como está agora", NewScene);
	b.line();
	for (int i = 0; i < PRONTA_N; i++) b.add(b.m, PRONTAS[i].name, [i] { SceneReady(i); });
	b.show();
}
static void NvPopDraw()
{
	static int was;
	if (nvPop != was) { was = nvPop; nvBorn.erase(L"pop"); }
	if (!nvPop) return;
	if (nvBorn.find(L"pop") == nvBorn.end()) nvBorn[L"pop"] = NvStill() ? -1e9 : Now();
	// Com o menu embaixo do mouse, o resto da tela só fecha ele.
	hits.push_back({RectF(0, 0, CW, CH), NvPopEnd, nullptr, 0, L"solofundo"});
	if (nvPop != POP_LIVE && nvPop != POP_COLOR) for (bool &b : editSeen) b = false;
	else for (int i = 0; i < E_COUNT; i++) if (editBox[i].IntersectsWith(nvPopR)) editSeen[i] = false;
	const size_t from = hits.size();
	{
		const float dy = nvPop == POP_USE ? 12.f : nvPop == POP_MORE || nvPop == POP_BAR || nvPop == POP_COLOR ? 0.f : nvPop == POP_ONE || nvPop == POP_SCN ? 26.f : -12.f, dx = nvPop == POP_MORE || nvPop == POP_BAR || nvPop == POP_COLOR ? -14.f : 0.f;
		NvIn in(L"pop", nvPop == POP_ONE ? RectF(0, 0, CW, CH) : nvPopR.Width > 1 ? nvPopR : RectF(0, 0, CW, CH), dx, dy, 0, 260);
		switch (nvPop) {
		case POP_MORE: NvPopMore(); break;
		case POP_BAR: NvPopBar(); break;
		case POP_USE: NvPopUse(); break;
		case POP_LIVE: NvPopLive(); break;
		case POP_COLOR: NvPopColor(); break;
		case POP_ONE: NvPopOne(); break;
		case POP_SCN: NvPopScene(); break;
		}
		nvWay[L"pop"] = PointF(dx, dy);
	}
	(void)from;
	nvNow[L"pop"] = nvPopR;
	preCut.push_back(nvPopR);
	if (nvPop != POP_ONE && !NvStill()) {}
	Stroke(nvPopR, 23, Fade(M().border, .8f), 1);
}
// O aviso do que acabou de acontecer: sobe do pé da tela e vai embora sozinho.
static int nvToastN;
static double nvToastAt = -1e9;
static bool NvToastOn() { return !toast.empty() && !toastBad && toast != L"Tudo pronto." && Now() - nvToastAt < 2600; }
static void NvToast()
{
	if (nvToastN != sayN) { nvToastN = sayN; nvToastAt = Now(); nvBorn.erase(L"aviso"); }
	if (!NvToastOn()) return;
	const float one = TextW(toast, 14.5f, SEMI), w = min(CW - 32, one + 44), fs = one + 44 > w ? max(11.f, 14.5f * (w - 44) / one) : 14.5f;
	const RectF r((CW - w) / 2, CH - (nvRailAt == 3 ? 140.f : CW < 600 ? 120.f : 74.f), w, 44);
	NvIn in(L"aviso", r, 0, 18, 0, 300);
	nvNow[L"aviso"] = r;
	nvWay[L"aviso"] = PointF(0, 14);
	preCut.push_back(r);
	Fill(r, 22, SelBg());
	Txt(toast, RectF(r.X + 16, r.Y, r.Width - 32, 44), fs, SEMI, SelFg(), 1);
}

// ---------- celular em pé ----------
// A barra do pé, sempre à vista: o bloco embaixo da prévia, os Ajustes e o resto.
static void NvFoot(RectF tabs)
{
	Dye dye(L"barra");
	NvPill(tabs);
	nvRailR = navR = tabs;
	static const wchar_t *PI_[] = {L"\uE8BD", L"\uE8A9", L"\uE767", L"\uE713", L"\uE712"};
	const bool set = page != PG_STUDIO || fxOn;
	const float w = (tabs.Width - 2 * NB_PAD - NB_D) / 4; // a primeira e a última encaixam nas pontas
	const int cur = set ? 3 : nvOneTab || nvTab >= 100 ? 4 : min(2, max(0, nvTab));
	Fill(RectF(tabs.X + NB_PAD + Anim(L"nvpe~a", (float)cur, 320) * w, tabs.Y + NB_PAD, NB_D, NB_D), NB_D / 2, SelBg());
	for (int i = 0; i < 5; i++) {
		const RectF q(tabs.X + NB_PAD + i * w, tabs.Y + NB_PAD, NB_D, NB_D);
		const std::wstring id = L"nvpe" + std::to_wstring(i);
		NvCell(id, q, PI_[i], Anim(id + L"~t", i == cur ? 1.f : 0.f, 220), false, 0, false);
		Add(id, q, [i, set] {
			if (i < 3) { if (set || nvOneTab) Go(PG_STUDIO); nvTab = i; Redraw(); return; }
			if (i == 3) { if (!set) Go(PG_LIVE); nvList = true; Redraw(); return; }
			auto home = [](int k) { if (page != PG_STUDIO || fxOn || nvOneTab) Go(PG_STUDIO); nvTab = 100 + k; if (k < PAN_N) hostOff[k] = 0; };
			MenuB m;
			for (int k : std::initializer_list<int>{HOST0 + 2, NB_LIVE, NB_SRC, NB_USE, HOST0 + 1, HOST0 + 4, DeckHost(), HOST0 + 18}) m.add(m.m, NvName(k), [home, k] { home(k); }, !set && !nvOneTab && nvTab == 100 + k);
			m.line();
			m.add(m.m, L"Perfil", [] { DotGo(-3); });
			m.add(m.m, L"Um monitor", [] { Go(PG_STUDIO); nvOneTab = true; }, nvOneTab);
			m.add(m.m, L"Painel da live", [] { Go(PG_DASH); });
			m.add(m.m, L"Bot do chat", [] { confTab = 16; Go(PG_CONF); });
			m.add(m.m, L"Simone por voz", VoiceToggle, cfg.voice);
			m.add(m.m, L"Esconder o Belero na live", [] { HideApp(!cfg.hideApp); }, cfg.hideApp);
			m.add(m.m, L"Pausa", [] { SetPause(!paused); }, paused);
			m.line();
			m.add(m.m, L"Ajuda", HelpGo);
			m.add(m.m, L"Me pague um café", Coffee);
			m.add(m.m, DarkMode() ? L"Claro" : L"Escuro", [] { cfg.sysMode = false; DarkSet(!DarkMode()); });
			m.add(m.m, L"Mandar feedback", Feedback);
			m.show();
		});
	}
}
static void NvSmall(RectF a)
{
	const float g = 10;
	float y = a.Y;
	const bool head = nvRailAt == 2; // a barra em cima
	RectF tabs(a.X, head ? a.Y : a.GetBottom() - NB_T, a.Width, NB_T);
	if (head) y += NB_T + g;
	const float base = head ? a.GetBottom() + g : tabs.Y;
	const bool set = page != PG_STUDIO || fxOn;
	if (set || nvOneTab) {
		const RectF q(a.X, y, a.Width, base - g - y);
		if (set) NvSet(q); else NvOne(q);
		NvFoot(tabs);
		return;
	}
	const RectF live(a.X, base - g - 48, a.Width, 48);
	const float left = live.Y - g - y, asp = cfg.two ? 1.f : cfg.view == 2 ? 16 / 9.f + 9 / 16.f : cfg.view ? 9 / 16.f : 16 / 9.f, ph = min(left * (cfg.view == 1 || cfg.two ? .5f : .42f), a.Width / asp);
	float foot = live.Y - g;
	if (cfg.nvFlip) { NvPreview(RectF(a.X, foot - ph, a.Width, ph)); foot -= ph + g + 44; NvRow(RectF(a.X, foot, a.Width, 44), true); foot -= g; }
	else { NvPreview(RectF(a.X, y, a.Width, ph)); y += ph + g; NvRow(RectF(a.X, y, a.Width, 44), true); y += 44 + g; }
	static const int PB[] = {4, 0, 1};
	const int b = nvTab >= 100 ? nvTab - 100 : PB[min(2, max(0, nvTab))];
	NvBlock(b, RectF(a.X, y, a.Width, foot - y), 1, 0);
	NvLiveButton(live);
	NvFoot(tabs);
}

// ---------- tudo junto ----------
static void NvPaint()
{
	PreBack();
	NvFirst();
	nvNow.clear();
	nvAt.clear();
	preCut.clear();
	freeOn = tallOn = false;
	slotOn = false;
	navR = slotR[P_NAV] = useRect = prevR = nvPreR = nvTileView = nvSecView = RectF();
	pageR = sideR = platArea = sndArea = confArea = liveArea = gArea = RectF();
	SlotClear();
	nvBallSeen = false;
	nvTiles = false;
	headPad = 0;
	platSide = platRoom = false;
	sideMax = 0;
	nvTileMax = 0;
	const bool thin = CW < 600, up = CH > CW * 1.05f;
	const float m = CW < 1200 ? 12.f : 16.f, top = 72;
	nvRailAt = NvRailCfg();
	if (up && CW < 900 && nvRailAt < 2) nvRailAt = 2; // do lado ela tiraria largura demais
	if (thin && !up) nvRailAt = 3;
	if (nvEdit && (page != PG_STUDIO || fxOn || nvOneTab || thin)) nvEdit = false;
	if (nvPop == POP_LIVE && AnyLive()) nvPop = POP_NONE; // começou por um atalho
	if (nvPop && nvPop != POP_ONE && (tour >= 0 || useOn || byeOn || ckOn)) nvPop = POP_NONE;
	NvTop(thin);
	if (dashFull && page == PG_DASH && !fxOn) { DashBig(RectF(m, top, CW - 2 * m, CH - top - m)); }
	else if (thin) NvSmall(RectF(m, top - 4, CW - 2 * m, CH - top + 4 - m));
	else {
		RectF a(m, top, CW - 2 * m, CH - top - m);
		const float g = m, rt = NB_T;
		if (nvRailAt == 3) { NvRail(RectF(a.X, a.GetBottom() - rt, a.Width, rt)); a.Height -= rt + g; }
		else if (nvRailAt == 2) { NvRail(RectF(a.X, a.Y, a.Width, rt)); a.Y += rt + g; a.Height -= rt + g; }
		else if (nvRailAt == 1) { NvRail(RectF(a.GetRight() - rt, a.Y, rt, a.Height)); a.Width -= rt + g; }
		else { NvRail(RectF(a.X, a.Y, rt, a.Height)); a.X += rt + g; a.Width -= rt + g; }
		if (page != PG_STUDIO || fxOn) NvSet(a);
		else if (nvOneTab) NvOne(a);
		else NvHome(a);
	}
	if (nvDrag >= 0 && (nvOverB >= 0 || nvOverS >= 0 || nvPreTo >= 0)) {
		RectF q = nvMark;
		q = RectF(Anim(L"nvmarca~x", q.X, 180), Anim(L"nvmarca~y", q.Y, 180), Anim(L"nvmarca~w", q.Width, 180), Anim(L"nvmarca~h", q.Height, 180));
		Fill(q, 22, (A().bg & 0xFFFFFF) | 0x30000000);
		q.Inflate(-1.5f, -1.5f);
		Dashed(q, 21, A().bg, 2.2f);
		const std::wstring t = nvOverB >= 0 ? Tr(L"Solte para trocar com {}") : Tr(L"Solte aqui");
		std::wstring s = t;
		if (const size_t p = s.find(L"{}"); p != s.npos) s.replace(p, 2, Tr(NvName(nvOverB)));
		const float w = min(q.Width - 12, TextW(s, 14.5f, SEMI) + 36);
		const RectF b(q.X + (q.Width - w) / 2, q.Y + q.Height / 2 - 19, w, 38);
		Fill(b, 19, A().bg);
		Txt(s, b, 14.5f, SEMI, A().fg, 1);
	}
	if (!nvBallSeen) NvBallStop();
	if (nvBarTo >= 0) { // para onde a barra vai
		RectF q = nvBarTo == 0 ? RectF(8, 66, 88, CH - 74) : nvBarTo == 1 ? RectF(CW - 96, 66, 88, CH - 74) : nvBarTo == 2 ? RectF(8, 66, CW - 16, 72) : RectF(8, CH - 80, CW - 16, 72);
		q = RectF(Anim(L"nvmarca~x", q.X, 180), Anim(L"nvmarca~y", q.Y, 180), Anim(L"nvmarca~w", q.Width, 180), Anim(L"nvmarca~h", q.Height, 180));
		Fill(q, 22, (A().bg & 0xFFFFFF) | 0x30000000);
		Dashed(q, 22, A().bg, 2.2f);
	}
	skin = nullptr;
	GrabDraw();
	NvPopDraw();
	NvToast();
	NvGone(nvNow, [](const std::wstring &id, const RectF &) { auto i = nvWay.find(id); return i == nvWay.end() ? PointF(0, 14) : i->second; });
	for (auto &l : nvOut) if (!l.quiet) preCut.push_back(l.r);
	TourDraw();
	UseDraw();
	ByeDraw();
	CkDraw();
	if (nvFull) { nvCW = CW; nvCH = CH; }
	Tip();
	if (!warm) Kids();
	camSelColor = A().bg & 0xFFFFFF;
	if (camSel < 0 && page == PG_CAM) camSel = cfg.view == 1;
	else if (page != PG_CAM && !camHover) {
		if (rowEl >= 0 && page == PG_STUDIO) { selEl = rowEl; camSel = cfg.view == 1; }
		else camSel = -1;
	}
	rowEl = -1;
}

// ---------- mouse e teclado ----------
static bool NvWheel(POINT q, int dir)
{
	const PointF p(q.x / K, q.y / K);
	if (nvPop) { if (nvPop == POP_LIVE && nvLiveMax && nvLiveView.Contains(p)) { nvLiveOff = max(0, min(nvLiveMax, nvLiveOff + dir * 48)); Redraw(); } return true; }
	if (nvTileMax && nvTileView.Contains(p)) { nvTileOff = max(0, min(nvTileMax, nvTileOff + dir * 130)); Redraw(); return true; }
	if (nvSecMax && nvSecView.Contains(p)) { nvSecOff = max(0, min(nvSecMax, nvSecOff + dir * 84)); Redraw(); return true; }
	if (page != PG_STUDIO && !fxOn) for (int i = HOST0; i < PAN_N; i++) if (slotR[i].Contains(p)) { if (hostMax[i] > 0) { hostOff[i] = min(hostMax[i], max(0.f, hostOff[i] + dir * 64)); Redraw(); } return true; }
	return false;
}
static bool NvKey(WPARAM w)
{
	if (w != VK_ESCAPE || tour >= 0 || useOn || byeOn || ckOn || grabDown || framing) return false;
	if (nvDrag >= 0 || nvBarTo >= 0) { dragId.clear(); NvStop(); if (GetCapture() == wnd) ReleaseCapture(); return true; } // desistiu no meio do caminho
	if (nvPop) { NvPopEnd(); return true; }
	if (nvEdit) { NvEdit(false); return true; }
	if (nvOneTab) { nvOneTab = false; Redraw(); return true; }
	return false;
}
static bool NvClick(PointF p) { (void)p; if (nvPop) { NvPopEnd(); return true; } return false; }
static bool NvRight(PointF p, const std::wstring &id)
{
	if (nvPop) { NvPopEnd(); return true; }
	if (!id.compare(0, 6, L"divisa")) { // o botão direito na divisa volta ao automático
		const int n = _wtoi(id.c_str() + 6);
		if (n < 71 || n > 200) return false;
		if (n >= 80) { for (auto q = cfg.nvH.begin(); q != cfg.nvH.end();) if ((q->first >= 1000) == (n >= 160)) q = cfg.nvH.erase(q); else ++q; }
		else if (n < 75) cfg.nvSz[n - 71] = 0;
		else if (n < 77) cfg.nvSz[5] = cfg.nvSz[6] = 0;
		else cfg.nvSz[n == 77 ? 4 : n == 78 ? 7 : 8] = 0;
		SaveCfg();
		Redraw();
		return true;
	}
	if (id == L"nvolho" || id == L"nvgota") {
		MenuB b;
		b.add(b.m, L"Esconder o Belero Stream da live", [] { HideApp(!cfg.hideApp); }, cfg.hideApp);
		b.add(b.m, L"Desfocar as prévias", SoftFlip, cfg.preSoft, !cfg.hideApp);
		b.show();
		return true;
	}
	if (nvRailR.Contains(p) && id == L"nvum") {
		MenuB b;
		b.add(b.m, L"Modo um monitor", NvOneSwap, cfg.one);
		b.show();
		return true;
	}
	if (cfg.nvLock && nvRailR.Contains(p) && CW >= 600 && (id.empty() || !id.compare(0, 3, L"nvi") || id == L"nvmais")) {
		MenuB b;
		b.add(b.m, L"Destrancar os painéis", [] { NvLockSet(false); });
		b.show();
		return true;
	}
	if (nvRailR.Contains(p) && CW >= 600 && (id.empty() || !id.compare(0, 3, L"nvi") || id == L"nvbarra" || id == L"nvmais")) {
		MenuB b;
		b.add(b.m, L"O que fica na barra", [] { NvPop(POP_BAR, nvRailR); });
		if (id.size() == 4 && !id.compare(0, 3, L"nvi") && !NvFixed(id[3])) b.add(b.m, L"Tirar da barra", [k = id[3]] { const size_t i = nvOrd.find(k); if (i != nvOrd.npos) { nvOrd.erase(i, 1); NvBarSave(); } });
		const int w = b.sub(L"Lugar da barra");
		static const wchar_t *T[] = {L"Esquerda", L"Direita", L"Em cima", L"Embaixo"};
		for (int i = 0; i < 4; i++) b.add(w, T[i], [i] { NvRailCfg() = i; }, nvRailAt == i);
		b.line();
		b.add(b.m, L"Cor do bloco", [] { DyePick(L"barra"); nvPopAt = nvRailR; nvPop = POP_COLOR; nvPopB = NB_RAIL; });
		b.add(b.m, L"Organizar os blocos", [] { NvEdit(true); });
		b.show();
		return true;
	}
	if (page == PG_STUDIO && !fxOn && (id.empty() || !id.compare(0, 5, L"pegab") || !id.compare(0, 3, L"nvb")))
		for (auto &q : nvAt) if (q.r.Contains(p)) { NvMenu(q.b); return true; }
	return false;
}
static int NvTipSide(const std::wstring &at, RectF &bar)
{
	if (!Novo() || nvDragI || nvBarTo >= 0) return -1;
	bar = nvRailR;
	if (at.size() == 5 && !at.compare(0, 4, L"nvpe") && iswdigit(at[4])) return nvRailAt;
	return (at.size() == 4 && !at.compare(0, 3, L"nvi")) || at == L"nvmais" || at == L"nvzera" || at == L"novav" || (CW >= 600 && (at == L"live" || at == L"grav" || at == L"clipe" || at == L"pausa" || at == L"nvum" || at == L"nvluz")) ? nvRailAt : -1;
}
static const wchar_t *NvTip(const std::wstring &at)
{
	if (!Novo()) return nullptr;
	if (const bool pop = at.size() == 5 && !at.compare(0, 4, L"nvmt") || at.size() == 6 && !at.compare(0, 5, L"nvtem"); pop || (at.size() == 4 && !at.compare(0, 3, L"nvi"))) switch (at.back()) {
		case L'f': return L"Me pague um café";
		case L'd': return L"Claro ou escuro";
		case L'z': return L"Esconder o Belero na live";
		case L'm': return L"Simone por voz";
		case L'g': return L"Organizar os blocos";
		default: if (at.size() > 4) return nullptr; // na janelinha o nome já está escrito
			if (const NvIcon *q = NvIconOf(at.back())) return NvIconName(*q);
			return nullptr;
	}
	if (at == L"live") return AnyLive() ? liveTest ? L"Encerrar teste" : L"Encerrar live" : liveTest ? L"Testar a live" : L"Entrar ao vivo";
	if (at == L"grav" && OutState(O_REC)) return L"Parar";
	if (at == L"clipe" && markSince) return L"Terminar clipe";
	if (at == L"pausa") return paused ? L"Voltei" : L"Pausar";
	if (at == L"nvatr") return L"Atraso da live";
	if (at == L"nvgota") return cfg.preSoft ? L"Tirar o desfoque das prévias" : L"Desfocar as prévias";
	if (at == L"nvolho") return cfg.hideApp ? L"Mostrar o Belero Stream na live" : L"Esconder o Belero Stream da live";
	if (at == L"nvgrade") return L"Mudar o jeito das cenas";
	if (at == L"nvtranca") return cfg.nvLock ? L"Destrancar os painéis" : L"Trancar os painéis";
	if (at == L"nvmove") return L"Mudar a prévia de lugar";
	if (at.size() == 5 && !at.compare(0, 4, L"nvpe") && iswdigit(at[4])) { static const wchar_t *PN[] = {L"Chat", L"Cenas", L"Som", L"Ajustes", L"Mais"}; return PN[(at[4] - L'0') % 5]; }
	static const struct { const wchar_t *id, *t; } T[] = {{L"nvzera", L"Voltar os painéis ao padrão"}, {L"nvmais", L"Mais"}, {L"cafe", L"Me pague um café"}, {L"ajuda", L"Ajuda"}, {L"claro", L"Claro ou escuro"}, {L"nvluz", L"Claro ou escuro"}, {L"menueu", L"Perfil"}, {L"novav", L"Atualizar"}, {L"enquadra", L"Enquadrar"},
		{L"ferram", L"Mais opções"}, {L"grav", L"Gravar no PC"}, {L"clipe", L"Clipar"}, {L"pausa", L"Pausa"}, {L"nvum", L"Um monitor"}, {L"duck", L"Baixar a música quando eu falo"}, {L"nvpe", L"Barras em pé ou deitadas"}, {L"sadd", L"Adicionar som"}, {L"trocab", L"Transições"}, {L"nvuso", L"Consumo do PC"}, {L"nvpfecha", L"Fechar"}};
	for (auto &q : T) if (at == q.id) return q.t;
	return nullptr;
}

// ---------- visual novo e modo legado ----------
static std::wstring NvLookNow()
{
	std::wstring d = cfg.dye;
	for (wchar_t &c : d) if (c == L'|') c = L' ';
	return std::to_wstring(cfg.mode) + L"|" + std::to_wstring(cfg.accent) + L"|" + std::to_wstring(cfg.accRgb) + L"|" + std::to_wstring(cfg.blend) + L"|" + std::to_wstring((int)cfg.sysMode) + L"|" + d;
}
static void NvLookPut(const std::wstring &s)
{
	std::vector<std::wstring> v(1);
	for (wchar_t c : s) if (c == L'|' && v.size() < 6) v.emplace_back(); else v.back() += c;
	if (v.size() < 6) return;
	cfg.dye = v[5];
	cfg.sysMode = _wtoi(v[4].c_str()) != 0;
	cfg.accRgb = (unsigned)_wtoi(v[2].c_str());
	const int b = _wtoi(v[3].c_str());
	if (b >= 0 && (b < BLEND_N || MyAt(b))) BlendSet(b);
	else { cfg.blend = -1; SetMode(min((int)MODE_N - 1, max(0, _wtoi(v[0].c_str()))), _wtoi(v[1].c_str())); }
}
// Na primeira vez do visual novo, o tema de antes fica guardado para o Modo legado, e entra o Limpo.
static void NvFirst()
{
	if (!cfg.nvLook.empty() || cfg.legado) return;
	const bool dark = DarkMode(), sys = cfg.sysMode;
	cfg.nvLook = NvLookNow();
	cfg.dye.clear();
	const float f = fade;
	BlendSet(LIMPO + dark);
	fade = f;
	cfg.sysMode = sys;
	SaveCfg();
	if (cfg.toured) Say(L"Visual novo! O de antes está em Ajustes, Temas, Modo legado."); // quem já usava
}
static void NvLegacy(bool old)
{
	if (cfg.legado == old) return;
	StartFade(true);
	const std::wstring now = NvLookNow();
	nvPop = POP_NONE; nvEdit = false; nvOneTab = false; picker = 0;
	cfg.legado = old;
	if (cfg.nvLook.empty()) { if (!old) NvFirst(); } else { const std::wstring to = cfg.nvLook; cfg.nvLook = now; NvLookPut(to); }
	GrpLoad();
	UiFit();
	nvLast.clear(); nvBorn.clear(); nvOut.clear();
	SaveCfg();
	Say(old ? L"Modo legado: o visual de antes." : L"Visual novo.");
	Redraw();
}
static void NvAppMenu()
{
	MenuB b;
	b.add(b.m, L"Adicionar bloco", NvPutMenu);
	if (CW >= 600) b.add(b.m, L"Organizar os blocos", [] { NvEdit(true); });
	b.add(b.m, L"Trocar o tema", [] { Go(PG_LOOK); });
	DyeMenu(b, L"fundo");
	UiMenu(b);
	b.add(b.m, L"Modo um monitor", NvOneSwap, cfg.one);
	b.add(b.m, L"Deck flutuante", [] { DeckShow(!cfg.deckOn); }, cfg.deckOn);
	b.add(b.m, L"Desfazer (Ctrl+Z)", [] { UndoGo(true); });
	b.add(b.m, L"Refazer (Ctrl+Y)", [] { UndoGo(false); });
	b.line();
	StudioMenu(&b);
	b.add(b.m, L"Voltar ao padrão", NvReset);
	b.add(b.m, L"Modo legado", [] { NvLegacy(true); });
	b.show();
}
