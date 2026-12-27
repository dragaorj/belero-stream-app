// ---------- a barrinha do visual novo ----------
// Só o que se usa jogando: tempo, microfone, webcam, chat, clipe, pausa e o botão da live. O resto fica no menu "Mais opções".
static const float NBH = 54, NBI = 46; // grossura dela e espaço de cada botão
static std::map<std::wstring, float> barGlow; // 0 a 1: quanto cada botão está aceso pelo mouse
static bool BarGlow()
{
	bool go = false;
	if (!barHot.empty()) barGlow.emplace(barHot, 0.f);
	for (auto i = barGlow.begin(); i != barGlow.end();) {
		const float to = i->first == barHot ? 1.f : 0.f, was = i->second;
		i->second = fabsf(to - was) < .04f || cfg.calm ? to : was + (to - was) * .38f;
		go = go || i->second != was;
		if (i->second == 0 && to == 0) i = barGlow.erase(i); else ++i;
	}
	return go;
}
static float Glow(const std::wstring &id) { const auto i = barGlow.find(id); return i == barGlow.end() ? 0.f : i->second; }
static void MenuMore()
{
	MenuB b;
	b.add(b.m, L"Sair e abrir o Belero Stream", [] { OpenApp(); });
	b.add(b.m, OutState(O_REC) ? L"Parar a gravação" : L"Gravar", ToggleRec);
	b.add(b.m, L"Clipar agora", Clip);
	b.add(b.m, paused ? L"Voltei" : L"Pausar", [] { SetPause(!paused); });
	b.add(b.m, L"Som do PC", [] { SndMute(-2); }, *SndOn(-2));
	b.line();
	b.add(b.m, L"Webcam flutuante", [] { cfg.oneCam = !cfg.oneCam; }, cfg.oneCam);
	b.add(b.m, L"Miniatura da live", [] { cfg.oneMini = !cfg.oneMini; }, cfg.oneMini);
	b.add(b.m, L"Chat", [] { cfg.oneChat = !cfg.oneChat; }, cfg.oneChat);
	b.add(b.m, L"Consumo do PC", [] { OneUse() = !OneUse(); }, OneUse());
	b.add(b.m, L"Esconder o Belero Stream da live", [] { HideApp(cfg.showOne); }, !cfg.showOne);
	b.line();
	BarAtItems(b, b.sub(L"Lugar da barrinha"));
	const int c = b.sub(L"Webcam");
	b.add(c, L"Webcam no canto de baixo", [] { cfg.oneX = cfg.oneY = -1; cfg.oneW = Px(260); OnePlace(); OneToLive(); }, false, !cfg.camLock);
	b.add(c, L"Trancar a webcam", [] { cfg.camLock = cfg.camLock ? 0 : 3; }, cfg.camLock != 0);
	const int t = b.sub(L"O que mostrar");
	const auto mons = Devices(2);
	for (size_t i = 0; i < mons.size(); i++) {
		const std::wstring id = mons[i].id;
		const bool on = cfg.winId.empty() && cfg.screenOn && (cfg.monId == id || (cfg.monId.empty() && !i));
		b.add(t, mons[i].name, [id] { cfg.monId = id; cfg.winId.clear(); cfg.screenOn = true; if (cfg.scene == 1) cfg.scene = 0; ApplyMonitor(); }, on);
	}
	b.line();
	b.add(b.m, cfg.oneHide ? L"Mostrar a barrinha" : L"Recolher a barrinha", [] { cfg.oneHide = !cfg.oneHide; oneAt = Now(); });
	b.add(b.m, L"Desligar o modo um monitor", [] { OneToggle(); });
	b.show();
	SaveCfg();
	if (oneOn) OnePlace();
}
// kind: 0 normal, 1 ligado de um jeito que pede atenção, 3 desligado (apagadinho)
static std::vector<BarIt> NvBarItems()
{
	const bool face = CamShown() && cfg.oneCam;
	return {
		{L"", L"", 0, 99, nullptr, 0},
		{L"\uE714", face ? L"Esconder a webcam" : L"Mostrar a webcam", face ? 0 : 3, 95, [face] { cfg.oneCam = true; if (face || !CamShown()) CamToggle(); }},
		{L"\uE8BD", cfg.oneChat ? L"Esconder o chat" : L"Mostrar o chat", cfg.oneChat ? 0 : 3, 90, [] { cfg.oneChat = !cfg.oneChat; }},
		{L"\uE8C6", L"Clipar agora", 0, 94, Clip},
		{paused ? L"\uE768" : L"\uE769", paused ? L"Voltei" : L"Pausar", paused ? 1 : 0, 96, [] { SetPause(!paused); }},
		{L"\uE712", L"Mais opções", 0, 100, MenuMore}};
}
static std::wstring BarClock()
{
	if (!AnyLive() && !OutState(O_REC)) return L"";
	const std::wstring c = Clock(AnyLive() ? liveSince : recSince);
	return c.compare(0, 2, L"00") == 0 ? c.substr(3) : c;
}
static const wchar_t *BarGo() { return AnyLive() ? L"Encerrar" : L"Entrar ao vivo"; }
// Mede um texto fora da hora de desenhar (aí não existe tela aberta para medir).
static float WideOut(const wchar_t *t, float size, int w)
{
	static std::map<std::wstring, float> kept;
	const std::wstring s = Tr(t);
	const auto i = kept.find(s);
	if (i != kept.end()) return i->second;
	static Bitmap &one = *new Bitmap(1, 1, PixelFormat32bppPARGB);
	Graphics g(&one), *was = G;
	G = &g;
	const float v = TextW(t, size, w);
	G = was;
	return kept[s] = v;
}
struct NbFit { std::vector<BarIt> v; std::vector<UseCell> c; float w, head, go; bool words = true; };
static NbFit NvBarFit(float room)
{
	NbFit f{NvBarItems(), OneUse() ? UseCells() : std::vector<UseCell>(), 0, 24, 0};
	const std::wstring c = BarClock();
	if (!c.empty()) f.head = 36 + (c.size() > 5 ? 56.f : 40.f); // largura parada: os números andam e a barrinha não treme
	f.go = WideOut(BarGo(), 14, SEMI) + 36;
	auto wide = [&] { return f.head + f.v.size() * NBI + (f.c.empty() ? 0 : 12 + f.c.size() * FLATC) + 4 + f.go + 6; };
	while (wide() > room && (f.v.size() > 1 || !f.c.empty() || f.words)) {
		if (!f.c.empty()) { f.c.erase(std::min_element(f.c.begin(), f.c.end(), [](const UseCell &a, const UseCell &b) { return a.keep < b.keep; })); continue; }
		if (f.words) { f.words = false; f.go = 42; continue; } // o botão da live vira só o ícone; o que sai daqui continua no menu
		f.v.erase(std::min_element(f.v.begin(), f.v.end(), [](const BarIt &a, const BarIt &b) { return a.keep < b.keep; }));
	}
	f.w = wide();
	return f;
}
static float NvBarTall() { return 40 + NvBarItems().size() * NBI + 4 + 42 + 6; }
static void NvBarBtn(const BarIt &q, RectF r)
{
	if (q.snd >= 0) {
		const int k = q.snd;
		const bool on = *SndOn(-1 - k);
		const std::wstring id = on ? VOZ_ON[k] : VOZ_OFF[k];
		const float v = sndNow[k], h = Glow(id);
		sndSpot[k] = r;
		if (!on) Fill(r, r.Height / 2, Mix(M().live, 0xFFFFFFFF, h * .14f));
		else {
			if (h > 0) Fill(r, r.Height / 2, Fade(M().raised, h));
			if (v > .02f) { // o anel enche com a voz
				const DWORD c = v > .9f ? M().live : v > .7f ? M().warn : M().ok;
				Fill(r, r.Height / 2, Fade(c, .10f + .16f * v));
				Pen lit(Color(c), 2.5f);
				lit.SetStartCap(LineCapRound); lit.SetEndCap(LineCapRound);
				G->DrawArc(&lit, RectF(r.X + 1.5f, r.Y + 1.5f, r.Width - 3, r.Height - 3), -90, 360 * v);
			}
		}
		Icon(SndIcon(-1 - k, on), r, 17, on ? M().text : 0xFFFFFFFF);
		barHits.push_back({r, [k] { SndMute(-1 - k); }, nullptr, 0, id});
		return;
	}
	const float h = Glow(q.tip);
	if (q.kind == 1) Fill(r, r.Height / 2, SelBg());
	else if (h > 0) Fill(r, r.Height / 2, Fade(M().raised, h));
	Icon(q.icon, r, 17, q.kind == 1 ? SelFg() : q.kind == 3 ? Mix(Fade(M().soft, .62f), M().text, h * .5f) : M().text);
	barHits.push_back({r, q.fn, nullptr, 0, q.tip});
}
static void NvBarGo(RectF r, bool words)
{
	const bool live = AnyLive();
	const std::wstring id = live ? L"Encerrar a live" : L"Entrar ao vivo";
	const DWORD bg = live ? SelBg() : A().bg, fg = live ? SelFg() : A().fg;
	Fill(r, min(r.Width, r.Height) / 2, Mix(bg, fg, Glow(id) * .12f));
	if (words) Txt(BarGo(), r, 14, SEMI, fg, 1); else Icon(live ? L"\uE71A" : L"\uE93E", r, live ? 15.f : 18.f, fg);
	barHits.push_back({r, ToggleLive, nullptr, 0, id});
}
static void NvBarCell(const UseCell &q, RectF r)
{
	const float tw = TextW(q.t, 10, REG), vw = TextW(q.v, 12.5f, SEMI), room = r.Width - 6;
	Txt(q.t, RectF(r.X, r.Y, r.Width, 14), tw > room ? 10 * room / tw : 10.f, REG, M().soft, 1);
	Txt(q.v, RectF(r.X, r.Y + 13, r.Width, 17), vw > room ? 12.5f * room / vw : 12.5f, SEMI, q.bad == 2 ? M().live : q.bad ? M().warn : M().text, 1);
}
static void NvBarPaint(float w, float h)
{
	const std::wstring c = BarClock();
	const float pulse = cfg.calm ? 1.f : .72f + .28f * (float)cos(Now() / 420);
	if (BarFlat()) {
		const NbFit f = NvBarFit(w + 1);
		const float y = (h - 42) / 2;
		if (!c.empty()) { Fill(RectF(18, h / 2 - 4, 8, 8), 4, Fade(M().live, pulse)); Txt(c, RectF(34, 0, f.head - 34, h), 14.5f, SEMI, M().text); }
		else for (int i = 0; i < 2; i++) Fill(RectF(12 + i * 5.f, h / 2 - 8, 2, 16), 1, M().faint);
		float x = f.head;
		for (auto &q : f.v) { NvBarBtn(q, RectF(x + 2, y, 42, 42)); x += NBI; }
		if (!f.c.empty()) {
			Fill(RectF(x + 5, h / 2 - 11, 1, 22), 0, M().border);
			x += 12;
			barHits.push_back({RectF(x, 0, f.c.size() * FLATC, h), [] { MenuUse(); OnePlace(); }, nullptr, 0, L"O que mostrar"});
			for (auto &q : f.c) { NvBarCell(q, RectF(x, h / 2 - 15, FLATC, 30)); x += FLATC; }
		}
		NvBarGo(RectF(w - 6 - f.go, y, f.go, 42), f.words);
		return;
	}
	if (!c.empty()) { Fill(RectF(w / 2 - 3.5f, 11, 7, 7), 3.5f, Fade(M().live, pulse)); Txt(c, RectF(0, 20, w, 18), c.size() > 5 ? 11.f : 12.5f, SEMI, M().text, 1); }
	else for (int i = 0; i < 2; i++) Fill(RectF(w / 2 - 8, 17 + i * 5.f, 16, 2), 1, M().faint);
	float y = 40;
	for (auto &q : NvBarItems()) { NvBarBtn(q, RectF(w / 2 - 21, y + 2, 42, 42)); y += NBI; }
	if (const int n = BarUseN()) {
		auto u = UseCells();
		while ((int)u.size() > n) u.erase(std::min_element(u.begin(), u.end(), [](const UseCell &a, const UseCell &b) { return a.keep < b.keep; }));
		Fill(RectF(w / 2 - 12, y + 6, 24, 1), 0, M().border);
		y += 14;
		barHits.push_back({RectF(0, y, w, u.size() * BARC), [] { MenuUse(); OnePlace(); }, nullptr, 0, L"O que mostrar"});
		for (auto &q : u) { NvBarCell(q, RectF(3, y, w - 6, 30)); y += BARC; }
	}
	NvBarGo(RectF(w / 2 - 21, h - 48, 42, 42), false);
}
// ---------- o chat por cima do jogo ----------
static Dib ochD;
static double ochAt; // quando a última mensagem chegou
static float ochSee, ochTall;
static bool ochHeld;
static RECT ochWas; // onde estava antes de arrastar
static RECT OchRect(int h)
{
	const RECT a = OneArea();
	const int w = Px(264), m = Px(16), rw = max<int>(1, a.right - a.left - w - 2 * m), rh = max<int>(1, a.bottom - a.top - h - 2 * m);
	auto at = [&](int px) { const int x = a.left + m + rw * px / 1000, y = a.top + m + rh * cfg.ochY / 1000; return RECT{x, y, x + w, y + h}; };
	if (cfg.ochX >= 0) return at(cfg.ochX);
	// Sem lugar escolhido: embaixo à direita e, se ali já tem alguma coisa, no próximo canto livre.
	RECT busy[3]{};
	auto hits = [](const RECT &a, const RECT &b) { return b.right > b.left && a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom; };
	if (oneBar && IsWindowVisible(oneBar)) GetWindowRect(oneBar, &busy[0]);
	if (cfg.oneCam && CamShown()) busy[1] = BallRect();
	if (card[0] && IsWindowVisible(card[0])) GetWindowRect(card[0], &busy[2]);
	const int tall = max(h, (int)Px(214)), top = a.top + m, low = a.bottom - m, right = a.right - m - w; // conta o chat cheio, para ele não mudar de canto quando chega mensagem
	const POINT spot[] = {{right, low}, {busy[0].left - Px(10) - w, low}, {a.left + m, low}, {a.left + m, top + tall}, {right, top + tall}};
	static int kept; // continua no canto em que está enquanto couber
	auto free = [&](const POINT &q, int t) { const RECT r{q.x, q.y == low ? low - t : top, q.x + w, q.y == low ? low : top + t}; return q.x >= a.left + m && q.x <= right && !hits(r, busy[0]) && !hits(r, busy[1]) && !hits(r, busy[2]); };
	auto put = [&](const POINT &q) { return q.y == low ? RECT{q.x, low - h, q.x + w, low} : RECT{q.x, top, q.x + w, top + h}; };
	if (free(spot[kept], h)) return put(spot[kept]);
	for (int i = 0; i < 5; i++) if (free(spot[i], tall)) { kept = i; return put(spot[i]); }
	return at(1000);
}
static void ChatOver()
{
	if (!oneChatW || ochHeld) return;
	const bool want = Novo() && oneOn && cfg.oneChat && !cfg.oneHide;
	const float was = ochSee;
	ochSee = cfg.calm ? want ? 1.f : 0.f : want ? min(1.f, ochSee + .13f) : max(0.f, ochSee - .16f);
	if (ochSee <= 0) { if (was > 0 || IsWindowVisible(oneChatW)) ShowWindow(oneChatW, SW_HIDE); ochTall = 0; return; }
	// O texto só é lido e medido de novo quando muda alguma coisa.
	struct Ln { std::wstring who, text; float h; };
	static std::vector<Ln> v;
	static std::wstring key, none;
	static float drawn = -1, all, eh;
	static int wait;
	const float W = 264, p = 16, tw = W - 2 * p;
	if (!wait--) {
		wait = 5;
		const auto ms = ChatGet();
		const size_t from = ms.size() > 4 ? ms.size() - 4 : 0;
		std::wstring now = cfg.lang + L"|" + std::to_wstring(ChatState()) + L"|" + std::to_wstring(M().panel) + L"|" + std::to_wstring(M().text) + (cfg.solid ? L"s" : L"") + (cfg.bold ? L"b" : L"");
		for (size_t i = from; i < ms.size(); i++) now += L"\n" + ms[i].id + L"\t" + ms[i].who + L"\t" + ms[i].text;
		if (now != key) {
			static std::wstring last;
			const std::wstring top = ms.empty() ? L"" : ms.back().id + ms.back().who + ms.back().text;
			if (top != last) { last = top; ochAt = Now(); }
			key = now;
			drawn = -1;
			static Bitmap &one = *new Bitmap(1, 1, PixelFormat32bppPARGB);
			Graphics mg(&one), *keep = G;
			G = &mg;
			v.clear();
			all = 0;
			rawText = true;
			for (size_t i = ms.size(); i-- > from;) { const float h = min(TextH(ms[i].text, tw, 14, REG), 60.f); v.push_back({ms[i].who, ms[i].text, h}); all += h + 30; }
			rawText = false;
			none = Tr(ChatState() == 2 ? L"Nenhuma mensagem ainda. Elas aparecem aqui." : L"Escreva o nome do seu canal para ver o chat. Entrando com a Twitch, você também responde por aqui.");
			eh = v.empty() ? TextH(none, tw, 13.5f, REG) + 4 : 0;
			G = keep;
		}
	}
	Graphics *keep = G;
	const float in = cfg.calm ? 1.f : Out4(Prog(ochAt, 320));
	const float to = 2 * p - (v.empty() ? 0 : 10) + (v.empty() ? eh : all);
	ochTall = ochTall <= 0 || cfg.calm || fabsf(to - ochTall) < .6f ? to : ochTall + (to - ochTall) * .3f;
	const float state = ochSee * 1000 + ochTall * 7 + in * 100;
	const RECT r = OchRect(Px(ochTall));
	RECT o;
	GetWindowRect(oneChatW, &o);
	if (state == drawn && EqualRect(&r, &o) && IsWindowVisible(oneChatW)) return;
	drawn = state;
	ochD.size(r.right - r.left, r.bottom - r.top);
	memset(ochD.bits, 0, (size_t)ochD.w * ochD.h * 4);
	{
		Bitmap bmp(ochD.w, ochD.h, ochD.w * 4, PixelFormat32bppPARGB, (BYTE *)ochD.bits);
		Graphics g(&bmp);
		g.ScaleTransform(K, K);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.SetTextRenderingHint(TextRenderingHintAntiAlias);
		G = &g;
		const float h = ochD.h / K;
		Fill(RectF(0, 0, W, h), 18, ((Glass() ? PopTint() : M().panel) & 0xFFFFFF) | 0xEE000000);
		if (v.empty()) Txt(none, RectF(p, p, tw, eh), 13.5f, REG, M().soft, 0, true);
		float y = h - p + 10 + (1 - in) * 14;
		for (size_t i = 0; i < v.size(); i++) {
			y -= v[i].h + 30;
			const float a = i ? 1.f : in;
			rawText = true;
			Txt(v[i].who, RectF(p, y, tw, 17), 12, SEMI, Fade(M().soft, a));
			Txt(v[i].text, RectF(p, y + 17, tw, v[i].h + 2), 14, REG, Fade(M().text, a), 0, true);
			rawText = false;
		}
		G = keep;
	}
	GdiFlush();
	POINT z{}, at{r.left, r.top + (int)((1 - Out4(ochSee)) * Px(18))};
	SIZE sz{ochD.w, ochD.h};
	BLENDFUNCTION bf{AC_SRC_OVER, 0, (BYTE)(255 * ochSee), AC_SRC_ALPHA};
	UpdateLayeredWindow(oneChatW, nullptr, &at, &sz, ochD.dc, &z, 0, &bf, ULW_ALPHA);
	if (!IsWindowVisible(oneChatW)) SetWindowPos(oneChatW, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
#ifndef WM_NCRBUTTONUP
#define WM_NCRBUTTONUP 0x00A5
#endif
// Devolve verdadeiro quando a mensagem do Windows era para o chat.
static bool ChatProc(HWND h, UINT m, WPARAM w, LPARAM l, LRESULT &out)
{
	if (h != oneChatW || !h) return false;
	out = 0;
	switch (m) {
	case WM_NCHITTEST: out = HTCAPTION; return true; // a janelinha inteira arrasta
	case WM_NCLBUTTONDBLCLK: cfg.ochX = -1; cfg.ochY = 1000; SaveCfg(); return true;
	case WM_NCRBUTTONUP: { MenuB b; b.add(b.m, L"Esconder o chat", [] { cfg.oneChat = false; }); b.show(); SaveCfg(); if (oneOn) OnePlace(); return true; }
	case WM_ENTERSIZEMOVE: ochHeld = true; GetWindowRect(h, &ochWas); return true;
	case WM_EXITSIZEMOVE: {
		ochHeld = false;
		RECT r;
		GetWindowRect(h, &r);
		if (EqualRect(&r, &ochWas)) return true; // só clicou, ou desistiu com o Esc
		const RECT a = OneArea();
		const int m2 = Px(16), rw = max<int>(1, a.right - a.left - (r.right - r.left) - 2 * m2), rh = max<int>(1, a.bottom - a.top - (r.bottom - r.top) - 2 * m2);
		cfg.ochX = min(1000, max(0, (int)(r.left - a.left - m2) * 1000 / rw));
		cfg.ochY = min(1000, max(0, (int)(r.top - a.top - m2) * 1000 / rh));
		SaveCfg();
		return true;
	}
	}
	return false;
}
// Saindo do modo um monitor, ele some junto com a barrinha.
static void OchBye(float e)
{
	if (!oneChatW || !IsWindowVisible(oneChatW)) return;
	if (e >= 1) { ShowWindow(oneChatW, SW_HIDE); ochSee = 0; ochTall = 0; return; }
	BLENDFUNCTION bf{AC_SRC_OVER, 0, (BYTE)(255 * ochSee * (1 - e)), AC_SRC_ALPHA};
	UpdateLayeredWindow(oneChatW, nullptr, nullptr, nullptr, nullptr, nullptr, 0, &bf, ULW_ALPHA);
}
