// ---------- acessibilidade: ler em voz alta ----------
static Hit *ById(const std::wstring &id);
static void ReadTick()
{
	static std::wstring was, done;
	static double since;
	if (!cfg.read || Away()) { was.clear(); done.clear(); return; }
	const std::wstring id = showFocus && !focusId.empty() ? focusId : hoverId;
	if (id != was) { was = id; since = Now(); tipSaid.clear(); return; }
	if (id.empty()) { done.clear(); return; }
	if (id == done || Now() - since < .42) return;
	Hit *t = ById(id);
	if (!t) return;
	std::wstring all;
	std::map<std::pair<int, int>, std::wstring> in; // de cima para baixo, da esquerda para a direita
	for (auto &q : said) if (t->r.Contains(q.first.second / K, q.first.first / K)) in[{q.first.first / max(1, Px(8)), q.first.second}] = q.second;
	for (auto &q : in) all += (all.empty() ? L"" : L". ") + q.second;
	if (all.empty()) all = tipSaid;
	if (all.empty()) { if (Now() - since > 1.5) done = id; return; }
	done = id;
	ReadSay(all, cfg.lang);
}
static void MotionSync()
{
	SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &motion, 0);
	if (cfg.calm) motion = FALSE;
}
// ---------- teclado virtual ----------
// As letras vêm do teclado que a pessoa já usa no Windows: serve em qualquer idioma, com os acentos. Nada do que é digitado fica guardado.
static HWND kbW;
struct KbKey { RectF r; int sc; const wchar_t *icon; std::wstring name; int act; }; // act: 1 trava (Shift, Ctrl, AltGr), 2 menor, 3 maior, 4 fechar, 5 arrastar
static std::vector<KbKey> kbKeys;
static int kbHot = -1, kbDown = -1;
static bool kbShift, kbCtrl, kbAlt;
static double kbAt;
static float KbZ() { static const float Z[] = {.8f, 1.f, 1.25f, 1.55f}; return dpiK * Z[max(0, min(3, cfg.kbZ))]; }
static HKL KbLayout() { HWND f = GetForegroundWindow(); return GetKeyboardLayout(f ? GetWindowThreadProcessId(f, nullptr) : 0); }
static std::wstring KbChar(int sc)
{
	const HKL l = KbLayout();
	const UINT vk = MapVirtualKeyExW(sc, MAPVK_VSC_TO_VK_EX, l);
	if (!vk) return L"";
	BYTE s[256]{};
	if (kbShift) s[VK_SHIFT] = s[VK_LSHIFT] = 0x80;
	if (kbAlt) s[VK_CONTROL] = s[VK_MENU] = 0x80;
	if (GetKeyState(VK_CAPITAL) & 1) s[VK_CAPITAL] = 1;
	wchar_t b[8]{};
	const int n = ToUnicodeEx(vk, sc, s, b, 8, 4, l); // 4: só pergunta, sem mexer no acento que está esperando
	return n == 0 || b[0] < 33 ? L"" : std::wstring(b, n < 0 ? 1 : n);
}
// Letras com acento para quem usa o Windows em português, espanhol, francês ou alemão com um teclado que não tem essas teclas.
static const wchar_t *KbMore()
{
	const std::wstring l = cfg.lang.empty() ? L"pt" : cfg.lang.substr(0, 2);
	const wchar_t *t = l == L"pt" ? L"áàâãéêíóôõúç" : l == L"es" ? L"áéíóúüñ¿¡" : l == L"fr" ? L"àâçéèêëîïôùû" : l == L"de" ? L"äöüß" : L"";
	const wchar_t own = l == L"pt" ? L'ç' : l == L"es" ? L'ñ' : l == L"fr" ? L'é' : L'ö';
	const HKL k = KbLayout();
	const SHORT v = VkKeyScanExW(own, k);
	return v != -1 && !(v >> 8) ? L"" : t;
}
static SizeF KbBuild()
{
	kbKeys.clear();
	const float k = 48, g = 6, p = 14, W = 15 * k + 14 * g;
	float x = p, y = 48;
	auto add = [&](float u, int sc, const wchar_t *icon = nullptr, const std::wstring &name = L"", int act = 0) {
		const float w = u * k + (u - 1) * g;
		const std::wstring t = icon || !name.empty() ? name : KbChar(sc);
		if (icon || !t.empty() || act) kbKeys.push_back({RectF(x, y, w, k), sc, icon, t, act});
		x += w + g;
	};
	auto row = [&] { x = p; y += k + g; };
	if (const wchar_t *t = KbMore(); *t) {
		const float n = (float)wcslen(t), u = (W - (n - 1) * g) / n;
		for (; *t; t++) { wchar_t c = *t; if (kbShift || GetKeyState(VK_CAPITAL) & 1) CharUpperBuffW(&c, 1); kbKeys.push_back({RectF(x, y, u, k), -(int)c, nullptr, std::wstring(1, c), 0}); x += u + g; }
		row();
	}
	add(1, 0x29); for (int s = 0x02; s <= 0x0D; s++) add(1, s); add(2, 0x0E, L"\uE750"); row();
	add(1.5f, 0x0F, L"\uE7FD"); for (int s = 0x10; s <= 0x1B; s++) add(1, s); add(1.5f, 0x1C, L"\uE751"); row();
	add(1.75f, 0x3A, L"\uE8E9", L"", 6); for (int s = 0x1E; s <= 0x28; s++) add(1, s); add(1, 0x2B); add(1.25f, 0x01, nullptr, L"Esc"); row();
	add(1.5f, 0x2A, L"\uE752", L"", 1); add(1, 0x56); for (int s = 0x2C; s <= 0x35; s++) add(1, s); if (!KbChar(0x73).empty()) add(1, 0x73); else x += k + g;
	add(1.5f, 0x148, L"\uE70E"); row();
	add(1.5f, 0x1D, nullptr, L"Ctrl", 1); add(1.5f, 0x138, nullptr, L"AltGr", 1); add(7, 0x39, nullptr, L" ", 0); add(1.25f, 0x153, nullptr, L"Del"); add(1.25f, 0x14B, L"\uE76B"); add(1.25f, 0x150, L"\uE70D"); add(1.25f, 0x14D, L"\uE76C");
	const float T = W + 2 * p, r = 34;
	kbKeys.push_back({RectF(T - 44, 7, r, r), 0, L"\uE711", L"", 4});
	kbKeys.push_back({RectF(T - 82, 7, r, r), 0, L"\uE710", L"", 3});
	kbKeys.push_back({RectF(T - 120, 7, r, r), 0, L"\uE738", L"", 2});
	return SizeF(T, y + k + p);
}
static bool KbLit(const KbKey &q) { return q.sc == 0x2A ? kbShift : q.sc == 0x1D ? kbCtrl : q.sc == 0x138 ? kbAlt : q.act == 6 && GetKeyState(VK_CAPITAL) & 1; }
static void KbDraw()
{
	if (!kbW || !IsWindowVisible(kbW)) return;
	static Dib d;
	const SizeF z = KbBuild();
	const float s = KbZ();
	d.size((int)ceilf(z.Width * s), (int)ceilf(z.Height * s));
	memset(d.bits, 0, (size_t)d.w * d.h * 4);
	{
		Bitmap bmp(d.w, d.h, d.w * 4, PixelFormat32bppPARGB, (BYTE *)d.bits);
		Graphics g(&bmp), *keep = G;
		const RectF seen = dirty;
		const bool was = moving, raw = rawText;
		dirty = RectF(-9999, -9999, 99999, 99999);
		g.ScaleTransform(s, s);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.SetTextRenderingHint(TextRenderingHintAntiAlias);
		G = &g;
		const RectF all(.5f, .5f, z.Width - 1, z.Height - 1);
		Fill(all, 22, (Glass() ? PopTint() : M().panel) | 0xFF000000);
		Stroke(all, 22, cfg.contrast ? M().text : M().border, 1);
		Fill(RectF(z.Width / 2 - 24, 21, 48, 5), 2.5f, M().faint);
		Txt(L"Teclado virtual", RectF(18, 7, 260, 34), 14, SEMI, M().soft);
		rawText = true;
		for (int i = 0; i < (int)kbKeys.size(); i++) {
			const KbKey &q = kbKeys[i];
			const bool on = KbLit(q), hot = i == kbHot, dn = i == kbDown;
			RectF r = q.r;
			if (dn) r.Inflate(-1.5f, -1.5f);
			const float rad = q.act >= 2 && q.act <= 4 ? 17.f : 11.f;
			Fill(r, rad, on || dn ? A().bg : M().block);
			if (hot && !on && !dn) { Fill(r, rad, 0x38000000 | (A().bg & 0xFFFFFF)); Stroke(r, rad, A().bg, 1.5f); }
			else if (cfg.contrast) Stroke(r, rad, M().border, 1);
			const DWORD c = on || dn ? A().fg : M().text;
			if (q.icon) Icon(q.icon, r, 16, c); else Txt(q.name, r, q.name.size() > 2 ? 13.f : 19.f, SEMI, c, 1);
		}
		rawText = raw;
		moving = was;
		dirty = seen;
		G = keep;
	}
	GdiFlush();
	POINT p{};
	SIZE sz{d.w, d.h};
	BLENDFUNCTION bf{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
	UpdateLayeredWindow(kbW, nullptr, nullptr, &sz, d.dc, &p, 0, &bf, ULW_ALPHA);
}
static void KbPlace(bool keep)
{
	const SizeF z = KbBuild();
	const int w = (int)ceilf(z.Width * KbZ()), h = (int)ceilf(z.Height * KbZ());
	RECT r;
	GetWindowRect(kbW, &r);
	HMONITOR m = MonitorFromWindow(keep ? kbW : wnd, MONITOR_DEFAULTTONEAREST);
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(m, &mi);
	int x = keep ? (r.left + r.right - w) / 2 : (mi.rcWork.left + mi.rcWork.right - w) / 2, y = keep ? r.bottom - h : mi.rcWork.bottom - h - Px(12);
	HWND f = GetFocus();
	if (!keep && f && EditIx(f) >= 0 && GetWindowRect(f, &r) && r.bottom > y - Px(8) && r.right > x && r.left < x + w) y = r.top - Px(16) - h; // nunca tapa o campo em que a pessoa está escrevendo
	x = max((int)mi.rcWork.left, min(x, (int)mi.rcWork.right - w));
	y = max((int)mi.rcWork.top, min(y, (int)mi.rcWork.bottom - h));
	SetWindowPos(kbW, HWND_TOPMOST, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
	KbDraw();
}
static void KbShow(bool on)
{
	if (!kbW) return;
	if (!on) { KillTimer(kbW, 1); KillTimer(kbW, 2); kbShift = kbCtrl = kbAlt = false; kbHot = kbDown = -1; ShowWindow(kbW, SW_HIDE); return; }
	if (IsWindowVisible(kbW)) return;
	SetWindowDisplayAffinity(kbW, NoHide(kbW) ? 0 : 0x11); // nunca aparece na live: dá para ver o que está sendo digitado
	Veil(kbW);
	KbPlace(false);
	SetTimer(kbW, 2, 300, nullptr);
}
static void KbSend(int sc, bool up)
{
	INPUT i{};
	i.type = INPUT_KEYBOARD;
	i.ki.wScan = (WORD)(sc & 0xFF);
	i.ki.dwFlags = KEYEVENTF_SCANCODE | (sc & 0x100 ? KEYEVENTF_EXTENDEDKEY : 0) | (up ? KEYEVENTF_KEYUP : 0);
	SendInput(1, &i, sizeof i);
}
static void KbHit(const KbKey &q)
{
	if (q.sc < 0) {
		HWND f = GetFocus();
		if (testing) { if (f && f != wnd) PostMessageW(f, WM_CHAR, -q.sc, 0); return; }
		INPUT i[2]{};
		for (int n = 0; n < 2; n++) { i[n].type = INPUT_KEYBOARD; i[n].ki.wScan = (WORD)-q.sc; i[n].ki.dwFlags = KEYEVENTF_UNICODE | (n ? KEYEVENTF_KEYUP : 0); }
		SendInput(2, i, sizeof *i);
		return;
	}
	if (testing) { // no teste as teclas vão só para o próprio app
		HWND f = GetFocus();
		if (f && f != wnd) { if (q.sc == 0x0E) PostMessageW(f, WM_CHAR, 8, 0); else if (q.sc == 0x39) PostMessageW(f, WM_CHAR, L' ', 0); else for (wchar_t c : KbChar(q.sc)) PostMessageW(f, WM_CHAR, c, 0); }
	} else {
		if (kbCtrl) KbSend(0x1D, false);
		if (kbAlt) KbSend(0x138, false);
		if (kbShift) KbSend(0x2A, false);
		KbSend(q.sc, false);
		KbSend(q.sc, true);
		if (kbShift) KbSend(0x2A, true);
		if (kbAlt) KbSend(0x138, true);
		if (kbCtrl) KbSend(0x1D, true);
	}
}
static LRESULT CALLBACK KbProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	static bool drag;
	static POINT from;
	static RECT was;
	auto at = [&] {
		const float x = GET_X_LPARAM(l) / KbZ(), y = GET_Y_LPARAM(l) / KbZ();
		for (int i = 0; i < (int)kbKeys.size(); i++) { RectF r = kbKeys[i].r; r.Inflate(3, 3); if (r.Contains(x, y)) return i; }
		return -1;
	};
	switch (m) {
	case WM_ERASEBKGND: return 1;
	case WM_MOUSEACTIVATE: return MA_NOACTIVATE; // o campo continua com o foco
	case WM_SETCURSOR: SetCursor(Cur(kbHot >= 0 ? IDC_HAND : IDC_ARROW)); return TRUE;
	case WM_PAINT: { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); return 0; }
	case WM_TIMER:
		if (w == 1) { // segurando a tecla
			if (kbDown >= 0 && kbDown < (int)kbKeys.size() && Now() - kbAt > 480) KbHit(kbKeys[kbDown]);
			return 0;
		}
		{
			static std::wstring sig;
			const std::wstring s = std::to_wstring((ULONG_PTR)KbLayout()) + (GetKeyState(VK_CAPITAL) & 1 ? L"M" : L"m") + std::to_wstring(cfg.mode * 1000 + cfg.blend) + L"," + std::to_wstring(cfg.accent) + L"," + std::to_wstring(cfg.contrast * 10 + cfg.blind) + L"," + std::to_wstring(lookSeq) + cfg.lang;
			if (s != sig) { sig = s; KbDraw(); }
		}
		return 0;
	case WM_LBUTTONDBLCLK:
	case WM_LBUTTONDOWN: {
		SetCapture(h);
		const int i = at();
		if (i < 0) { drag = true; from = {GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &from); GetWindowRect(h, &was); return 0; }
		const KbKey q = kbKeys[i];
		kbDown = i;
		kbAt = Now();
		if (q.act == 1) { bool &b = q.sc == 0x2A ? kbShift : q.sc == 0x1D ? kbCtrl : kbAlt; b = !b; }
		else if (!q.act || q.act == 6) {
			KbHit(q);
			if (!q.act) SetTimer(h, 1, 45, nullptr);
		}
		KbDraw();
		return 0;
	}
	case WM_MOUSEMOVE: {
		if (drag) { POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &p); SetWindowPos(h, nullptr, was.left + p.x - from.x, was.top + p.y - from.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
		const int i = at();
		if (i != kbHot) { kbHot = i; KbDraw(); TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); }
		return 0;
	}
	case WM_MOUSELEAVE: if (kbHot >= 0) { kbHot = -1; KbDraw(); } return 0;
	case WM_CAPTURECHANGED: KillTimer(h, 1); drag = false; if (kbDown >= 0) { kbDown = -1; KbDraw(); } return 0;
	case WM_LBUTTONUP: {
		const int i = at(), d = kbDown;
		const KbKey q = d >= 0 && d < (int)kbKeys.size() ? kbKeys[d] : KbKey{};
		ReleaseCapture();
		if (d < 0) return 0;
		if (!q.act && (kbShift || kbCtrl || kbAlt)) { kbShift = kbCtrl = kbAlt = false; KbDraw(); } // Shift, Ctrl e AltGr valem para uma tecla
		if (i == d && q.act == 4) KbShow(false);
		if (i == d && (q.act == 2 || q.act == 3)) { cfg.kbZ = max(0, min(3, cfg.kbZ + (q.act == 3 ? 1 : -1))); SaveCfg(); KbPlace(true); }
		return 0;
	}
	}
	return DefWindowProcW(h, m, w, l);
}
static void KbMake(HINSTANCE inst)
{
	WNDCLASSEXW c{sizeof c};
	c.lpfnWndProc = KbProc;
	c.hInstance = inst;
	c.lpszClassName = L"FywTeclado";
	c.hCursor = LoadCursor(nullptr, IDC_ARROW);
	RegisterClassExW(&c);
	kbW = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_LAYERED, c.lpszClassName, L"Belero teclado", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, inst, nullptr);
}
// ---------- a página ----------
static void CareRedo() { StartFade(); SetMode(cfg.mode, -1); MakeEditFont(); SaveCfg(); Redraw(); }
static void AccessPage(float x, float y, float w)
{
	Group(x, y, w, L"", {
		{98, [](RectF q) {
			const std::wstring t = L"Cores para daltonismo";
			Txt(t, RectF(q.X + 16, q.Y, q.Width - 32, 46), 15, SEMI, M().text);
			Help(t, q.X + 24 + TextW(t, 15, SEMI), q.Y + 23);
		// Amostra: as três cores que avisam alguma coisa, do jeito que ficam com a opção escolhida.
		static const wchar_t *S[] = {L"Ligado", L"Atenção", L"Ao vivo"};
		const DWORD c[] = {M().ok, M().warn, M().live};
		float r = q.GetRight() - 16;
		for (int i = 2; i >= 0 && q.Width > 440; i--) {
			const float t = TextW(S[i], 12, SEMI);
			Txt(S[i], RectF(r - t - 2, q.Y + 13, t + 4, 20), 12, SEMI, M().soft);
			SolidBrush b((Color(c[i])));
			G->FillEllipse(&b, r - t - 18, q.Y + 18, 11.f, 11.f);
			r -= t + 34;
		}
			Seg(L"acor", RectF(q.X + 12, q.Y + 46, q.Width - 24, 40), {L"Normais", L"Protanopia", L"Deuteranopia", L"Tritanopia", L"Cinza"}, cfg.blind, [](int i) { cfg.blind = i; CareRedo(); });
		}},
		Pick(w, L"atxt", L"Tamanho do texto", {L"Normal", L"Maior", L"Bem maior"}, cfg.txt, [](int i) { cfg.txt = i; CareRedo(); }),
		Pick(w, L"acur", L"Cursor do mouse", {L"Do Windows", L"Grande", L"Enorme"}, cfg.curZ, [](int i) { cfg.curZ = i; for (HWND q : {preview[0], oneBar, deckW}) CurSync(q); SaveCfg(); Redraw(); })});
	auto sw = [w](const wchar_t *id, const wchar_t *t, bool &v, std::function<void()> fn) { return Sw(w, id, t, L"", v, [&v, fn] { v = !v; fn(); }); };
	Group(x, y, w, L"", {
		sw(L"acon", L"Alto contraste", cfg.contrast, CareRedo),
		sw(L"abol", L"Letra mais grossa", cfg.bold, CareRedo),
		sw(L"avid", L"Sem transparência", cfg.solid, CareRedo),
		sw(L"acal", L"Menos animação", cfg.calm, [] { MotionSync(); SaveCfg(); Redraw(); }),
		sw(L"afoc", L"Contorno mais forte", cfg.ring, [] { SaveCfg(); Redraw(); })});
#ifdef _WIN32
	const bool lens = true;
#else
	const bool lens = false; // a lupa é um programa do Windows
#endif
	std::vector<Line> aid = {
		sw(L"aler", L"Ler em voz alta", cfg.read, [] { if (cfg.read && Falta(L"Ler em voz alta")) cfg.read = false; if (!cfg.read) ReadSay(L"", cfg.lang); SaveCfg(); Redraw(); }),
#ifdef _WIN32
		sw(L"atec", L"Teclado virtual", cfg.kb, [] { KbShow(cfg.kb); SaveCfg(); Redraw(); }),
#else
		sw(L"atec", L"Teclado virtual", cfg.kb, [] { KbShow(cfg.kb); if (cfg.kb) Say(L"O Belero Stream aparece na live.", true); SaveCfg(); Redraw(); }), // aqui a captura vê o que é digitado
#endif
		To(L"alup", L"Lupa do Windows", [] { ShellExecuteW(nullptr, L"open", L"magnify.exe", nullptr, nullptr, SW_SHOWNORMAL); }, L"\uE8A3"),
		To(L"aint", L"Tamanho da interface", [] { StartFade(); confTab = 6; Redraw(); })};
	if (!lens) aid.erase(aid.begin() + 2);
	Group(x, y, w, L"", aid);
	Group(x, y, w, L"", {To(L"anor", L"Voltar ao normal", [] {
		cfg.blind = cfg.txt = cfg.curZ = 0;
		cfg.contrast = cfg.bold = cfg.solid = cfg.calm = cfg.ring = cfg.read = cfg.kb = false;
		KbShow(false); MotionSync(); ReadSay(L"", cfg.lang); CareRedo();
	}, L"\uE72C", true)});
	pageEnd = y - 22;
}
