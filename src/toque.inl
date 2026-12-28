// ---------- cursores do Fyw ----------
// Desenhados aqui: pretos no tema claro, brancos no escuro, sempre com um contorno da cor oposta para aparecer em cima de tudo.
static HCURSOR CurMake(int id, bool light, float z)
{
	const int n = max(20, (int)lroundf(30 * dpiK * z));
	const DWORD ink = light ? 0xFFFFFFFF : 0xFF0B0B0D, rim = light ? 0xFF0B0B0D : 0xFFFFFFFF;
	float hx = 13, hy = 13;
	Bitmap b(n, n, PixelFormat32bppARGB);
	{
		Graphics g(&b);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.ScaleTransform(n / 26.f, n / 26.f);
		GraphicsPath p;
		float turn = 0;
		bool line = false;
		const wchar_t *two = L"M1.8 13 L7.2 7.8 L7.2 11.5 L18.8 11.5 L18.8 7.8 L24.2 13 L18.8 18.2 L18.8 14.5 L7.2 14.5 L7.2 18.2 Z";
		switch (id) {
		case 32512: SvgPath(p, L"M4 2.6 L4 19.4 L8.5 15.5 L11.2 21.6 L14.4 20.2 L11.7 14.3 L17.7 13.9 Z"); hx = 4; hy = 2.6f; break;
		case 32649: SvgPath(p, L"M9 13 L9 4.4 C9 3.3 9.9 2.4 11 2.4 C12.1 2.4 13 3.3 13 4.4 L13 9.6 C13.3 8.9 14 8.5 14.8 8.6 C15.8 8.7 16.5 9.5 16.6 10.4 C17 9.9 17.6 9.7 18.3 9.9 C19.2 10.1 19.8 10.9 19.8 11.8 C20.2 11.6 20.8 11.6 21.3 12 C21.8 12.4 22 13 22 13.8 L22 17 C22 20.8 19.4 23.4 15.8 23.4 C13 23.4 11.3 22.3 9.8 20.2 L5.5 14.5 C4.9 13.6 5 12.5 5.8 11.9 C6.6 11.3 7.7 11.4 8.4 12.2 Z"); hx = 11; hy = 2.6f; break;
		case 32513: line = true; SvgPath(p, L"M9.6 3.4 C11.6 3.4 13 4 13 5.8 L13 20.2 C13 22 11.6 22.6 9.6 22.6"); SvgPath(p, L"M16.4 3.4 C14.4 3.4 13 4 13 5.8 L13 20.2 C13 22 14.4 22.6 16.4 22.6"); break;
		case 32515: line = true; SvgPath(p, L"M13 3.5 L13 10.4 M13 15.6 L13 22.5 M3.5 13 L10.4 13 M15.6 13 L22.5 13"); break;
		case 32646: SvgPath(p, L"M13 1.6 L17 6 L14.4 6 L14.4 11.6 L20 11.6 L20 9 L24.4 13 L20 17 L20 14.4 L14.4 14.4 L14.4 20 L17 20 L13 24.4 L9 20 L11.6 20 L11.6 14.4 L6 14.4 L6 17 L1.6 13 L6 9 L6 11.6 L11.6 11.6 L11.6 6 L9 6 Z"); break;
		case 32645: turn = 90; SvgPath(p, two); break;
		case 32642: turn = 45; SvgPath(p, two); break;
		case 32643: turn = -45; SvgPath(p, two); break;
		default: SvgPath(p, two);
		}
		if (turn) { Matrix m; m.RotateAt(turn, PointF(13, 13)); p.Transform(&m); }
		auto pen = [&](DWORD c, float w, float dx, float dy) {
			Pen q(Color(c), w);
			q.SetLineJoin(LineJoinRound); q.SetStartCap(LineCapRound); q.SetEndCap(LineCapRound);
			g.TranslateTransform(dx, dy);
			g.DrawPath(&q, &p);
			g.TranslateTransform(-dx, -dy);
		};
		pen(0x2A000000, line ? 4.8f : 3.6f, .3f, 1.f); // sombra leve
		pen(rim, line ? 4.2f : 2.8f, 0, 0);
		if (line) pen(ink, 1.9f, 0, 0);
		else { SolidBrush f((Color(ink))); g.FillPath(&f, &p); pen(ink, .5f, 0, 0); }
	}
#ifdef FYW_MEDIR
	if (FILE *f = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\cur_" + std::to_wstring(id) + (light ? L"b" : L"p") + L".txt").c_str(), L"w")) {
		for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { Color c; b.GetPixel(x, y, &c); fprintf(f, "%u ", c.GetValue()); }
		fclose(f);
	}
#endif
	HICON i = nullptr;
	if (b.GetHICON(&i) != Ok) return nullptr;
	ICONINFO q{};
	GetIconInfo(i, &q);
	q.fIcon = FALSE;
	q.xHotspot = (DWORD)(hx * n / 26); q.yHotspot = (DWORD)(hy * n / 26);
	HCURSOR c = CreateIconIndirect(&q);
	DeleteObject(q.hbmColor);
	DeleteObject(q.hbmMask);
	DestroyIcon(i);
	return c;
}
static bool CurLight() { return cfg.mode == 0 || (cfg.mode >= 6 && cfg.mode <= 13); }
static float CurZ() { return cfg.curZ == 2 ? 2.2f : cfg.curZ == 1 ? 1.5f : 1.f; }
static bool handHeld; // o botão do mouse está apertado
static HCURSOR Hand(bool shut);
static HCURSOR Cur(LPCWSTR id)
{
	if (id == IDC_SIZEALL) return Hand(handHeld); // tudo o que se leva pela mão mostra a mãozinha
	if (!cfg.curZ) return LoadCursor(nullptr, id); // o do Windows; o do app só existe para quem pede um maior em Acessibilidade
	static std::map<int, HCURSOR> now, old; // os da vez anterior só somem na próxima troca: um deles pode estar na tela
	static int key = -1;
	const int k = (int)lroundf(dpiK * 100) * 10 + cfg.curZ * 2 + CurLight();
	if (k != key) {
		key = k;
		for (auto &q : old) if (q.second) DestroyCursor(q.second);
		old = std::move(now);
		now.clear();
#ifdef FYW_MEDIR
		for (int q : {32512, 32513, 32515, 32642, 32643, 32644, 32645, 32646, 32649}) now[q] = CurMake(q, CurLight(), CurZ());
#endif
	}
	const int n = (int)(ULONG_PTR)id;
	auto i = now.find(n);
	if (i == now.end()) i = now.emplace(n, CurMake(n, CurLight(), CurZ())).first;
	return i->second ? i->second : LoadCursor(nullptr, id);
}
static void CurSync(HWND h) { if (h) SetClassLongPtrW(h, GCLP_HCURSOR, (LONG_PTR)Cur(IDC_ARROW)); }
// ---------- campos de escrever ----------
// O risquinho de escrever é desenhado junto com o texto, na cor do texto. O do Windows não acompanhava a tela animada nem o vidro.
static void KbShow(bool on);
static double editAt; // última vez que a pessoa mexeu no texto
static const UINT_PTR BLINK = 0xCA;
static float BlinkNow()
{
	const UINT every = GetCaretBlinkTime();
	const double t = Now() - editAt;
	// Como em todo programa: aceso enquanto a pessoa mexe, depois meio segundo aceso e meio apagado, sem esmaecer.
	return every == INFINITE || !every || fmod(t, every * 2.) < every ? 1.f : 0.f;
}
// O risquinho do próprio Windows fica invisível (um desenho todo preto não muda nada na tela): só existe um, o nosso.
static void NoCaret(HWND h)
{
	static HBITMAP none;
	if (GetFocus() != h) return;
	if (!none) { const BYTE zero[64] = {}; none = CreateBitmap(1, 16, 1, 1, zero); }
	POINT p{};
	GetCaretPos(&p);
	if (CreateCaret(h, none, 0, 0)) { SetCaretPos(p.x, p.y); ShowCaret(h); }
}
static void EditBuf(HWND h, WNDPROC old, HBRUSH br)
{
	static Dib d;
	PAINTSTRUCT ps;
	RECT rc;
	HDC dc = BeginPaint(h, &ps);
	GetClientRect(h, &rc);
	if (rc.right > 0 && rc.bottom > 0) {
		d.size(rc.right, rc.bottom);
		FillRect(d.dc, &rc, br);
		CallWindowProcW(old, h, WM_PRINTCLIENT, (WPARAM)d.dc, PRF_CLIENT | PRF_ERASEBKGND);
		GdiFlush();
		DWORD *px = (DWORD *)d.bits;
		GUITHREADINFO g{sizeof g};
		if (GetFocus() == h && GetGUIThreadInfo(GetCurrentThreadId(), &g) && g.hwndCaret == h) {
			DWORD a = 0, b = 0;
			SendMessageW(h, EM_GETSEL, (WPARAM)&a, (LPARAM)&b);
			POINT p;
			const float v = BlinkNow();
			LOGBRUSH lb{};
			GetObjectW(br, sizeof lb, &lb);
			const DWORD back = 0xFF000000 | GetRValue(lb.lbColor) << 16 | GetGValue(lb.lbColor) << 8 | GetBValue(lb.lbColor);
			DWORD c = M().text | 0xFF000000;
			if (Contrast(c, back) < 2.2f) c = Lumi(back) > .4f ? 0xFF111216 : 0xFFFFFFFF;
			if (a == b && v > 0 && GetCaretPos(&p)) {
				DWORD own = 1; // a grossura que a pessoa escolheu no Windows
				SystemParametersInfoW(SPI_GETCARETWIDTH, 0, &own, 0);
				const int w = max((int)own, (int)lroundf(rc.bottom / 20.f)), x0 = max(0, min((int)p.x - (w - 1) / 2, d.w - w));
				for (int y = 0; y < d.h; y++) for (int x = x0; x < x0 + w && x < d.w; x++) {
					const bool tip = (!y || y == d.h - 1) && w > 2 && (x == x0 || x == x0 + w - 1);
					DWORD &q = px[y * d.w + x];
					q = Mix(q | 0xFF000000, c, tip ? v * .4f : v);
				}
			}
		}
		for (DWORD *p = px, *e = p + d.w * d.h; p < e; p++) *p |= 0xFF000000;
		BitBlt(dc, 0, 0, d.w, d.h, d.dc, 0, 0, SRCCOPY);
	}
	EndPaint(h, &ps);
}
static HBRUSH EditBr(HWND h) { for (int i = 0; i < E_COUNT; i++) if (edits[i] == h && editBr[i]) return editBr[i]; return editBrush; }
// O que todo campo faz: se desenha inteiro, sem piscar, e usa o cursor do Fyw. false: segue o caminho normal.
static bool EditCare(HWND h, WNDPROC old, UINT m, WPARAM w, LPARAM l, LRESULT &res)
{
	switch (m) {
	case WM_PAINT: EditBuf(h, old, EditBr(h)); res = 0; return true;
	case WM_ERASEBKGND: res = 1; return true;
	case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(Cur(IDC_IBEAM)); res = TRUE; return true; } return false;
	case WM_TIMER: {
		if (w != BLINK) return false;
		static float was = -1;
		const float v = BlinkNow();
		POINT p;
		if (v != was && GetFocus() == h && GetCaretPos(&p)) {
			RECT r;
			GetClientRect(h, &r);
			r.left = p.x - r.bottom / 5 - 2; r.right = p.x + r.bottom / 5 + 2;
			InvalidateRect(h, &r, FALSE);
		}
		was = v;
		res = 0;
		return true;
	}
	}
	return false;
}
static void EditAfter(HWND h, UINT m, WPARAM w)
{
	const bool in = m == WM_SETFOCUS;
	if (in) { SetTimer(h, BLINK, 30, nullptr); NoCaret(h); if (cfg.kb) KbShow(true); }
	if (m == WM_SETFONT) NoCaret(h);
	if (m == WM_KILLFOCUS) KillTimer(h, BLINK);
	if (in || m == WM_KILLFOCUS || m == WM_CHAR || m == WM_KEYDOWN || m == WM_KEYUP || m == WM_LBUTTONDOWN || m == WM_LBUTTONUP || m == WM_LBUTTONDBLCLK || (m == WM_MOUSEMOVE && w & MK_LBUTTON) || m == WM_PASTE || m == WM_CUT || m == WM_CLEAR || m == WM_UNDO || m == EM_UNDO || m == EM_SETSEL || m == EM_REPLACESEL || m == WM_SETTEXT || m == WM_SETFONT || m == WM_IME_COMPOSITION || m == WM_SIZE || m == WM_CONTEXTMENU) {
		if (m != WM_KEYUP) editAt = Now();
		InvalidateRect(h, nullptr, FALSE);
		if (IsWindowVisible(h)) UpdateWindow(h); // o Windows acabou de escrever direto na tela: cobre na hora
	}
}
static int FontH(HFONT f)
{
	HDC dc = GetDC(nullptr);
	const HGDIOBJ was = SelectObject(dc, f);
	TEXTMETRICW t{};
	GetTextMetricsW(dc, &t);
	SelectObject(dc, was);
	ReleaseDC(nullptr, dc);
	return max<LONG>(8, t.tmHeight);
}
