// ---------- Deck ----------
// Um painel de botões que fica por cima de tudo, em qualquer lugar da área de trabalho.
// Cada botão faz uma coisa da live ou do PC e pode ter um atalho no teclado.
struct DeckAct { const wchar_t *icon, *name; };
static const DeckAct ACT[DK_COUNT] = {
	{L"\uE8B9", L"Trocar de cena"}, {L"\uE93E", L"Entrar ao vivo"}, {L"\uE7C8", L"Gravar"}, {L"\uE769", L"Pausar"},
	{L"\uE8C6", L"Clipar"}, {L"\uE720", L"Microfone"}, {L"\uE767", L"Som do PC"}, {L"\uE714", L"Webcam"},
	{L"\uE790", L"Fundo da webcam"}, {L"\uE7B3", L"Mostrar um item"}, {L"\uE768", L"Tocar a intro"}, {L"\uE8D6", L"Tocar um som"},
	{L"\uE8A7", L"Abrir programa"}, {L"\uE711", L"Fechar programa"}, {L"\uE774", L"Abrir um site"}, {L"\uE765", L"Apertar teclas"},
	{L"\uE8AB", L"Transição"}, {L"\uE89F", L"Modo estúdio"}};
static const wchar_t *DSCENE[] = {L"Tela e webcam", L"Só webcam", L"Só tela", L"Intervalo"};
static const wchar_t *DSICON[] = {L"\uE8A9", L"\uE77B", L"\uE7F4", L"\uE769"};
static int deckSel = -1, deckCap; // deckCap: 1 espera o atalho, 2 espera as teclas que o botão vai apertar
static int deckHot = -1, deckDown = -1;
static std::wstring deckSig;

static int DeckScene(const DeckKey &k) // 0 a 3 prontas, 4 em diante as da pessoa, -1 sumiu
{
	if (k.arg.empty()) return -1;
	if (k.arg[0] != L'm') return min(3, max(0, _wtoi(k.arg.c_str())));
	for (size_t i = 0; i < cfg.mine.size(); i++) if (cfg.mine[i].name == k.arg.substr(1)) return 4 + (int)i;
	return -1;
}
static std::wstring KeyText(int vk, int mod)
{
	if (!vk) return L"";
	std::wstring s;
	if (mod & MOD_CONTROL) s += L"Ctrl + ";
	if (mod & MOD_ALT) s += L"Alt + ";
	if (mod & MOD_SHIFT) s += L"Shift + ";
	if (mod & MOD_WIN) s += L"Win + ";
	if (vk >= VK_F1 && vk <= VK_F24) return s + L"F" + std::to_wstring(vk - VK_F1 + 1);
	wchar_t n[40] = {};
	LONG sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC_EX);
	GetKeyNameTextW((sc & 0xFF) << 16 | (sc & 0xFF00 ? 1 << 24 : 0), n, 40);
	return s + (n[0] ? n : L"?");
}
static std::wstring DeckName(const DeckKey &k)
{
	if (!k.name.empty()) return k.name;
	if (k.act == DK_SCENE) { int s = DeckScene(k); return s < 0 ? Tr(ACT[0].name) : s < 4 ? (cfg.pad[s].name.empty() ? Tr(DSCENE[s]) : cfg.pad[s].name) : cfg.mine[s - 4].name; }
	if (k.act == DK_ITEM) if (Item *t = ItemOf(_wtoi(k.arg.c_str()))) return t->name;
	if (k.act == DK_BACK) return Tr(k.arg == L"2" ? L"Recortado" : L"Desfocado");
	if (k.act == DK_KEYS) { int vk = 0, mod = 0; swscanf_s(k.arg.c_str(), L"%d:%d", &vk, &mod); if (vk) return KeyText(vk, mod); }
	return Tr(ACT[k.act].name);
}
static int DeckState(const DeckKey &k) // 0 normal, 1 ligado, 2 vermelho
{
	switch (k.act) {
	case DK_SCENE: { int s = DeckScene(k); return s == 3 ? paused : (!paused || cfg.two) && s >= 0 && (s < 4 ? cfg.cur < 0 && cfg.tab == s : cfg.cur == s - 4); }
	case DK_LIVE: return AnyLive() ? 2 : 0;
	case DK_REC: return OutState(O_REC) ? 2 : 0;
	case DK_PAUSE: return paused;
	case DK_TWO: return cfg.two;
	case DK_MIC: return cfg.micOn ? 0 : 2;
	case DK_DESK: return cfg.deskOn ? 0 : 2;
	case DK_CAM: return CamShown();
	case DK_BACK: return cfg.bgMode == _wtoi(k.arg.c_str());
	case DK_ITEM: { Item *t = ItemOf(_wtoi(k.arg.c_str())); return t && t->on; }
	case DK_VIDEO: case DK_SOUND: return Playing(k.arg);
	}
	return 0;
}
static const wchar_t *DeckIcon(const DeckKey &k)
{
	if (k.act == DK_SCENE) { int s = DeckScene(k); if (s >= 0 && s < 4) return DSICON[s]; }
	if (k.act == DK_MIC) return SndIcon(-1, cfg.micOn);
	if (k.act == DK_DESK) return SndIcon(-2, cfg.deskOn);
	if (k.act == DK_PAUSE && paused) return L"\uE768";
	return ACT[k.act].icon;
}
// O ícone do próprio programa, para achar o botão de longe.
static Bitmap *ProgIcon(const std::wstring &f)
{
	static std::map<std::wstring, Bitmap *> all;
	auto i = all.find(f);
	if (i != all.end()) return i->second;
	Bitmap *out = nullptr;
#ifdef _WIN32
	IShellItemImageFactory *q = nullptr;
	if (SUCCEEDED(SHCreateItemFromParsingName(f.c_str(), nullptr, IID_PPV_ARGS(&q)))) {
		HBITMAP h = nullptr;
		if (SUCCEEDED(q->GetImage({96, 96}, SIIGBF_ICONONLY, &h))) {
			BITMAP b{};
			GetObjectW(h, sizeof b, &b);
			if (b.bmWidth > 0 && b.bmHeight > 0) {
				out = new Bitmap(b.bmWidth, b.bmHeight, PixelFormat32bppPARGB);
				BitmapData d;
				Rect r(0, 0, b.bmWidth, b.bmHeight);
				if (out->LockBits(&r, ImageLockModeWrite, PixelFormat32bppPARGB, &d) == Ok) {
					BITMAPINFO bi{};
					bi.bmiHeader = {sizeof(BITMAPINFOHEADER), b.bmWidth, -b.bmHeight, 1, 32, BI_RGB};
					HDC dc = GetDC(nullptr);
					GetDIBits(dc, h, 0, b.bmHeight, d.Scan0, &bi, DIB_RGB_COLORS);
					ReleaseDC(nullptr, dc);
					out->UnlockBits(&d);
				}
			}
			DeleteObject(h);
		}
		q->Release();
	}
#else
	std::vector<uint32_t> px;
	int w = 0, h = 0;
	if (PxIcone(f, 96, px, w, h)) {
		out = new Bitmap(w, h, PixelFormat32bppPARGB);
		BitmapData d;
		Rect r(0, 0, w, h);
		if (out->LockBits(&r, ImageLockModeWrite, PixelFormat32bppPARGB, &d) == Ok) {
			for (int y = 0; y < h; y++) memcpy((BYTE *)d.Scan0 + y * d.Stride, &px[(size_t)y * w], w * 4);
			out->UnlockBits(&d);
		}
	}
#endif
	return all[f] = out;
}
static void DeckTile(RectF r, const DeckKey &k, bool hot, bool down)
{
	int st = DeckState(k);
	if (down) r.Inflate(-2, -2);
	float rad = min(18.f, r.Height * .22f);
	Fill(r, rad, st == 2 ? M().live : st ? SelBg() : M().block);
	if (hot && !st) Fill(r, rad, M().raised);
	DWORD fg = st == 2 ? 0xFFFFFFFF : st ? SelFg() : M().text;
	float lab = min(16.f, max(11.5f, r.Height * .155f)), top = r.Height - lab * 2.1f;
	Bitmap *own = k.act == DK_OPEN || k.act == DK_CLOSE ? ProgIcon(k.arg) : nullptr;
	if (own) {
		float s = min(top * .74f, 72.f);
		G->SetInterpolationMode(InterpolationModeHighQualityBicubic);
		RectF q(r.X + (r.Width - s) / 2, r.Y + (top - s) / 2 + 3, s, s);
		G->DrawImage(own, q);
		if (k.act == DK_CLOSE) { RectF e(q.GetRight() - 9, q.GetBottom() - 9, 16, 16); Fill(e, 8, M().live); Icon(L"\uE711", e, 7, 0xFFFFFFFF); }
	} else Icon(DeckIcon(k), RectF(r.X, r.Y + 3, r.Width, top), min(54.f, r.Height * .4f), fg);
	bool was = rawText;
	rawText = true;
	// O nome inteiro cabe no botão: a letra encolhe um pouco antes de cortar.
	const std::wstring nome = DeckName(k);
	const float tw = TextW(nome, lab, SEMI), cabe = r.Width - 8;
	const float ls = tw > cabe ? max(lab * .7f, lab * cabe / tw * .95f) : lab;
	Txt(nome, RectF(r.X + 3, r.GetBottom() - lab * 2.1f, r.Width - 6, lab * 1.7f), ls, SEMI, fg, 1);
	rawText = was;
}

// ---------- o que cada botão faz ----------
static bool OwnerOf(HWND h, std::wstring &path)
{
	DWORD pid = 0;
	GetWindowThreadProcessId(h, &pid);
	if (!pid || pid == GetCurrentProcessId()) return false;
	HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
	if (!p) return false;
	wchar_t b[1024];
	DWORD n = 1024;
	bool ok = QueryFullProcessImageNameW(p, 0, b, &n) != 0;
	CloseHandle(p);
	if (ok) path = b;
	return ok;
}
static bool RealWindow(HWND h)
{
	int cloak = 0;
	DwmGetWindowAttribute(h, 14, &cloak, sizeof cloak);
	return IsWindowVisible(h) && !cloak && !GetWindow(h, GW_OWNER) && GetWindowTextLengthW(h) > 0 && !(GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW);
}
static std::vector<std::wstring> OpenApps()
{
	std::vector<std::wstring> v;
	EnumWindows([](HWND h, LPARAM l) -> BOOL {
		auto &v = *(std::vector<std::wstring> *)l;
		std::wstring p;
		if (RealWindow(h) && OwnerOf(h, p) && _wcsicmp(PathFindFileNameW(p.c_str()), L"explorer.exe") && _wcsicmp(PathFindFileNameW(p.c_str()), L"ApplicationFrameHost.exe") && std::find(v.begin(), v.end(), p) == v.end()) v.push_back(p);
		return TRUE;
	}, (LPARAM)&v);
	return v;
}
static std::wstring Stem(const std::wstring &f)
{
	std::wstring n = PathFindFileNameW(f.c_str());
	size_t d = n.rfind(L'.');
	if (d != std::wstring::npos && d) n.resize(d);
	if (!n.empty()) n[0] = towupper(n[0]);
	return n.substr(0, 24);
}
// Pede para o programa fechar, como o X da janela: ele ainda pode perguntar se quer salvar.
static int CloseApp(const std::wstring &exe)
{
	struct Q { std::wstring exe; int n; } q{exe, 0};
	EnumWindows([](HWND h, LPARAM l) -> BOOL {
		Q &q = *(Q *)l;
		std::wstring p;
		if (RealWindow(h) && OwnerOf(h, p) && !_wcsicmp(p.c_str(), q.exe.c_str())) { PostMessageW(h, WM_CLOSE, 0, 0); q.n++; }
		return TRUE;
	}, (LPARAM)&q);
	return q.n;
}
static void PressKeys(const std::wstring &arg)
{
	int vk = 0, mod = 0;
	swscanf_s(arg.c_str(), L"%d:%d", &vk, &mod);
	if (!vk) return;
	std::vector<WORD> ks;
	if (mod & MOD_CONTROL) ks.push_back(VK_CONTROL);
	if (mod & MOD_ALT) ks.push_back(VK_MENU);
	if (mod & MOD_SHIFT) ks.push_back(VK_SHIFT);
	if (mod & MOD_WIN) ks.push_back(VK_LWIN);
	ks.push_back((WORD)vk);
	std::vector<INPUT> in;
	auto put = [&](WORD k, bool up) {
		INPUT i{};
		i.type = INPUT_KEYBOARD;
		i.ki.wVk = k;
		UINT sc = MapVirtualKeyW(k, MAPVK_VK_TO_VSC_EX);
		i.ki.wScan = (WORD)(sc & 0xFF);
		i.ki.dwFlags = (up ? KEYEVENTF_KEYUP : 0) | (sc & 0xFF00 ? KEYEVENTF_EXTENDEDKEY : 0);
		in.push_back(i);
	};
	for (WORD k : ks) put(k, false);
	for (size_t i = ks.size(); i--;) put(ks[i], true);
	SendInput((UINT)in.size(), in.data(), sizeof(INPUT));
}
static bool WebUrl(const std::wstring &u) { return !_wcsnicmp(u.c_str(), L"https://", 8) || !_wcsnicmp(u.c_str(), L"http://", 7); }
static void KeyRun(const DeckKey k)
{
	switch (k.act) {
	case DK_SCENE: { int s = DeckScene(k); if (s < 0) Say(L"Essa cena não existe mais.", true); else if (s == 3 && paused) SetPause(false); else PickScene(s); break; }
	case DK_LIVE: ToggleLive(); break;
	case DK_REC: ToggleRec(); break;
	case DK_PAUSE: SetPause(!paused); break;
	case DK_TAKE: Take(); break;
	case DK_TWO: TwoSet(!cfg.two); break;
	case DK_CLIP: Clip(); break;
	case DK_MIC: SndMute(-1); break;
	case DK_DESK: SndMute(-2); break;
	case DK_CAM: CamToggle(); break;
	case DK_BACK: { int m = _wtoi(k.arg.c_str()); BackSet(cfg.bgMode == m ? 0 : m); break; }
	case DK_ITEM:
		if (Item *t = ItemOf(_wtoi(k.arg.c_str()))) { t->on = !t->on; ApplyScene(); }
		else Say(L"Esse item não existe mais.", true);
		break;
	case DK_VIDEO: case DK_SOUND:
		if (GetFileAttributesW(k.arg.c_str()) == INVALID_FILE_ATTRIBUTES) Say(L"Não achei o arquivo desse botão.", true);
		else if (!PlayMedia(k.arg, k.act == DK_VIDEO)) Say(L"Não deu para tocar esse arquivo.", true);
		break;
	case DK_OPEN:
		if ((INT_PTR)ShellExecuteW(nullptr, L"open", k.arg.c_str(), nullptr, nullptr, SW_SHOWNORMAL) <= 32) Say(L"Não deu para abrir esse programa.", true);
		break;
	case DK_CLOSE: if (!CloseApp(k.arg)) Say(L"Esse programa já está fechado."); break;
	case DK_SITE:
		if (WebUrl(k.arg)) ShellExecuteW(nullptr, L"open", k.arg.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		else Say(L"Escreva o endereço do site nesse botão.", true);
		break;
	case DK_KEYS: PressKeys(k.arg); break;
	}
	SaveCfg();
	Redraw();
	DeckDraw();
}
static void DeckRun(int i) { if (i >= 0 && i < (int)cfg.deck.size()) KeyRun(cfg.deck[i]); }
static int keyCap = -1; // atalhos.inl: qual linha espera as teclas
static bool KeyFree(int vk, int mod);
static bool KeyDown(int vk, int mod);
static void KeyPut(int act, const std::wstring &arg);
static void DeckHotkeys(bool on)
{
	bool bad = false;
	for (int i = 0; i < DECK_MAX; i++) {
		UnregisterHotKey(wnd, 100 + i);
		if (!on || i >= (int)cfg.deck.size() || !cfg.deck[i].vk) continue;
		if (!RegisterHotKey(wnd, 100 + i, MOD_NOREPEAT | cfg.deck[i].mod, cfg.deck[i].vk)) bad = true;
	}
	if (bad) Say(L"Outro programa já usa esse atalho.", true);
}
static void DeckSaved() { SaveCfg(); DeckHotkeys(!deckCap); DeckPlace(); Redraw(); }

// ---------- janela flutuante ----------
static const float DPAD = 10, DGAP = 8, DHEAD = 42;
static int DeckCols() { return max(1, min(cfg.deckCols, max(1, (int)cfg.deck.size()))); }
static float DeckKeyH() { return roundf(cfg.deckSize * .86f); }
// Com uma coluna só, o botão alarga até a largura da barra de cima.
static float DeckKeyW() { int c = DeckCols(); return max((float)cfg.deckSize, (184 - 2 * DPAD - (c - 1) * DGAP) / c); }
static const float KMINW = 56, KMINH = 48; // o menor botão em que ainda dá para ler
// No tamanho puxado com o mouse, a altura nunca fica menor do que os botões precisam.
static float DeckLow(float w)
{
	const int n = max(1, (int)cfg.deck.size()), c = max(1, min(n, (int)((w - 2 * DPAD + DGAP) / (KMINW + DGAP)))), rows = (n + c - 1) / c;
	return DHEAD + 4 + rows * KMINH + (rows - 1) * DGAP + DPAD;
}
static SizeF DeckDim();
struct DeckG { int c; float w, h; };
static DeckG DeckGrid()
{
	if (!cfg.deckWd) return {DeckCols(), DeckKeyW(), DeckKeyH()};
	// Escolhe quantas colunas deixam os botões maiores no espaço que tem.
	const SizeF z = DeckDim();
	const int n = max(1, (int)cfg.deck.size());
	DeckG best{1, 0, 0};
	float top = -1;
	for (int c = 1; c <= n; c++) {
		const int rows = (n + c - 1) / c;
		const float w = (z.Width - 2 * DPAD - (c - 1) * DGAP) / c, h = (z.Height - DHEAD - 4 - DPAD - (rows - 1) * DGAP) / rows, s = min(w, h * 1.16f);
		if (w >= KMINW - .5f && h >= KMINH - .5f && s > top) { top = s; best = {c, w, h}; }
	}
	return best;
}
static RectF DeckSpot(int i) { const DeckG g = DeckGrid(); return RectF(DPAD + (i % g.c) * (g.w + DGAP), DHEAD + 4 + (i / g.c) * (g.h + DGAP), g.w, g.h); }
static SizeF DeckDim()
{
	if (cfg.deckWd) { const float w = max(184.f, (float)cfg.deckWd); return SizeF(w, max(DeckLow(w), (float)cfg.deckHt)); }
	int c = DeckCols(), n = max(1, (int)cfg.deck.size()), rows = (n + c - 1) / c;
	return SizeF(max(184.f, 2 * DPAD + c * cfg.deckSize + (c - 1) * DGAP), DHEAD + 4 + rows * DeckKeyH() + (rows - 1) * DGAP + DPAD);
}
static RectF DeckHead(int i, float w) { return RectF(w - 43 - i * 38, 7, 32, 32); } // 0 esconder, 1 ajustes, 2 trancar, 3 adicionar
static void DeckDraw()
{
	if (!deckW || !cfg.deckOn) return;
	static Dib d;
	SizeF z = DeckDim();
	d.size(Px(z.Width), Px(z.Height));
	memset(d.bits, 0, (size_t)d.w * d.h * 4);
	{
		Bitmap bmp(d.w, d.h, d.w * 4, PixelFormat32bppPARGB, (BYTE *)d.bits);
		Graphics g(&bmp), *keep = G;
		RectF seen = dirty;
		dirty = RectF(-9999, -9999, 99999, 99999);
		g.ScaleTransform(K, K);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.SetTextRenderingHint(TextRenderingHintAntiAlias);
		G = &g;
		bool was = moving;
		RectF all(.5f, .5f, z.Width - 1, z.Height - 1);
		DWORD base = (Glass() ? PopTint() : M().panel) & 0xFFFFFF;
		Fill(all, 22, base | (Glass() ? (cfg.mode == 6 ? 0xB8000000 : 0xB0000000) : 0xF8000000));
		if (Glass()) Rim(all, 22, 1);
		else Stroke(all, 22, M().border, 1);
		for (int i = 0; i < 6 && z.Width > 220; i++) Fill(RectF(16 + (i % 3) * 7.f, 18 + (i / 3) * 7.f, 3.5f, 3.5f), 1.7f, M().faint);
		if (z.Width > 260) Txt(L"Deck", RectF(42, 6, z.Width - 210, 34), 15, SEMI, M().soft);
		const wchar_t *ic[] = {L"\uE711", L"\uE713", cfg.deckLock ? L"\uE72E" : L"\uE785", L"\uE710"};
		for (int i = 0; i < 4; i++) {
			RectF r = DeckHead(i, z.Width);
			Fill(r, 17, deckHot == 100 + i ? M().raised : M().block);
			Icon(ic[i], r, i ? 15.f : 12.f, i == 2 && cfg.deckLock ? M().text : M().soft);
		}
		if (cfg.deck.empty()) Txt(L"Sem botões", RectF(DPAD, DHEAD, z.Width - 2 * DPAD, z.Height - DHEAD - DPAD), 13, SEMI, M().soft, 1);
		for (int i = 0; i < (int)cfg.deck.size(); i++) DeckTile(DeckSpot(i), cfg.deck[i], deckHot == i, deckDown == i);
		moving = was;
		dirty = seen;
		G = keep;
	}
	GdiFlush();
	POINT p{};
	SIZE sz{d.w, d.h};
	BLENDFUNCTION bf{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
	UpdateLayeredWindow(deckW, nullptr, nullptr, &sz, d.dc, &p, 0, &bf, ULW_ALPHA);
}
static void DeckPlace()
{
	if (!deckW) return;
	if (!cfg.deckOn) { KillTimer(deckW, 1); ShowWindow(deckW, SW_HIDE); return; }
	SizeF z = DeckDim();
	int w = Px(z.Width), h = Px(z.Height);
	RECT r{cfg.deckX, cfg.deckY, cfg.deckX + w, cfg.deckY + h};
	HMONITOR m = cfg.deckX == DECK_AUTO ? nullptr : MonitorFromRect(&r, MONITOR_DEFAULTTONULL);
	bool fresh = !m && !(testing && cfg.deckX != DECK_AUTO); // primeira vez, ou o monitor em que ele estava sumiu
	if (fresh) m = MonitorFromWindow(wnd, MONITOR_DEFAULTTOPRIMARY);
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(m, &mi);
	if (fresh) { cfg.deckX = mi.rcWork.right - w - Px(20); cfg.deckY = mi.rcWork.bottom - h - Px(20); }
	SetWindowDisplayAffinity(deckW, NoHide(deckW) || cfg.showOne ? 0 : 0x11);
	SetWindowPos(deckW, HWND_TOPMOST, cfg.deckX, cfg.deckY, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
	DeckDraw();
	SetTimer(deckW, 1, 200, nullptr);
}
static void DeckShow(bool on)
{
	cfg.deckOn = on;
	DeckPlace();
	SaveCfg();
	Redraw();
}
static void DeckEdit(int i) { OpenApp(); if (page != PG_DECK) Go(PG_DECK); deckSel = i; Redraw(); }
static void DeckDrop(int i)
{
	if (NvShut()) return;
	if (i < 0 || i >= (int)cfg.deck.size()) return;
	cfg.deck.erase(cfg.deck.begin() + i);
	deckSel = -1;
	naming = -1;
	DeckSaved();
	Say(L"Botão removido. Ctrl+Z traz de volta.");
}
static void DeckNew(int at);
static void DeckSwap(int a, int b);
static void DeckTo(int where, bool on);
static bool DeckHome();
static int DeckHost();
static void DeckPut2(int to, int z);
static bool DeckFind(float x, float y);
static void DeckInto();
static void DeckAuto() { cfg.deckWd = cfg.deckHt = 0; }
static void DeckMenu(int i)
{
	MenuB b;
	if (i >= 0) {
		b.add(b.m, L"Remover este botão", [i] { DeckDrop(i); });
		b.add(b.m, L"Trocar o que ele faz", [i] { DeckNew(i); });
		b.add(b.m, L"Nome e atalho", [i] { DeckEdit(i); });
		b.add(b.m, L"Antes", [i] { DeckSwap(i, i - 1); }, false, i > 0);
		b.add(b.m, L"Depois", [i] { DeckSwap(i, i + 1); }, false, i + 1 < (int)cfg.deck.size());
		b.line();
	}
	b.add(b.m, L"Adicionar botão", [] { DeckNew(-1); });
	int c = b.sub(L"Colunas"), s = b.sub(L"Tamanho");
	for (int n = 1; n <= 8; n++) b.add(c, std::to_wstring(n), [n] { cfg.deckCols = n; DeckAuto(); DeckSaved(); }, !cfg.deckWd && cfg.deckCols == n);
	const wchar_t *sn[] = {L"Pequeno", L"Médio", L"Grande"};
	const int sv[] = {92, 116, 150};
	for (int n = 0; n < 3; n++) b.add(s, sn[n], [v = sv[n]] { cfg.deckSize = v; DeckAuto(); DeckSaved(); }, !cfg.deckWd && cfg.deckSize == sv[n]);
	b.add(b.m, L"Trancar no lugar", [] { cfg.deckLock = !cfg.deckLock; DeckSaved(); }, cfg.deckLock);
	const int o = b.sub(L"Lugar do Deck");
	b.live(o, L"Flutuando por cima de tudo", [] { DeckTo(0, !cfg.deckOn); }, [] { return cfg.deckOn; });
	if (!Novo()) b.live(o, L"Na barra principal", [] { DeckTo(1, !cfg.deckBar); }, [] { return cfg.deckBar; });
	b.live(o, L"Na home", [] { DeckTo(2, !DeckHome()); }, DeckHome);
	if (!Novo() && !cfg.free[FreeK()]) { // esses lugares são do modo legado
		b.line(o);
		if (PanOn(1)) b.add(o, L"Ao lado do som", [] { DeckPut2(1, 3); });
		b.add(o, L"À esquerda", [] { DeckPut2(EDGE, 1); });
		b.add(o, L"À direita", [] { DeckPut2(EDGE, 3); });
		b.add(o, L"Embaixo da live", [] { DeckPut2(EDGE, 4); });
	}
	b.show();
}
// Segurando o Deck em cima do app, sem outra janela na frente: soltar ali gruda ele. 1 na barra principal, 2 na home.
static int DeckOver(POINT p)
{
	if (Novo()) return 0; // no visual novo o Deck entra na home pela chave dele; solto em cima do app, só flutua
	auto bar = [&] { ScreenToClient(wnd, &p); return navR.Contains(p.x / K, p.y / K) ? 1 : DeckFind(p.x / K, p.y / K) ? 2 : 0; };
	if (testing) return bar(); // no teste a janela fica escondida atrás de tudo
	for (HWND h = GetWindow(deckW, GW_HWNDNEXT); h; h = GetWindow(h, GW_HWNDNEXT)) {
		RECT r;
		if (!IsWindowVisible(h) || GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TRANSPARENT || !GetWindowRect(h, &r) || !PtInRect(&r, p)) continue;
		int cloak = 0;
		DwmGetWindowAttribute(h, 14, &cloak, sizeof cloak);
		if (cloak) continue;
		if (h != wnd) return 0;
		return bar();
	}
	return 0;
}
// 1 esquerda, 2 cima, 4 direita, 8 baixo.
static int DeckEdge(POINT q)
{
	if (cfg.deckLock) return 0;
	const SizeF z = DeckDim();
	const float x = q.x / K, y = q.y / K, e = 6, c = 16;
	int d = (x < e ? 1 : x > z.Width - e ? 4 : 0) | (y < e ? 2 : y > z.Height - e ? 8 : 0);
	if (d) d |= (x < c ? 1 : x > z.Width - c ? 4 : 0) | (y < c ? 2 : y > z.Height - c ? 8 : 0);
	return d;
}
static LRESULT CALLBACK DeckProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	static int drag, side;
	static POINT from;
	static RECT was;
	POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
	auto at = [&](POINT q) {
		float x = q.x / K, y = q.y / K;
		for (int i = 0; i < 4; i++) if (DeckHead(i, DeckDim().Width).Contains(x, y)) return 100 + i;
		for (int i = 0; i < (int)cfg.deck.size(); i++) if (DeckSpot(i).Contains(x, y)) return i;
		return -1;
	};
	switch (m) {
	case WM_ERASEBKGND: return 1;
	case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
	case WM_SETCURSOR: {
		POINT q;
		GetCursorPos(&q);
		ScreenToClient(h, &q);
		const int d = drag == 4 ? side : drag ? 0 : DeckEdge(q);
		SetCursor(Cur(d == 3 || d == 12 ? IDC_SIZENWSE : d == 6 || d == 9 ? IDC_SIZENESW : d & 5 ? IDC_SIZEWE : d ? IDC_SIZENS : IDC_ARROW));
		return TRUE;
	}
	case WM_PAINT: {
		// Só o BeginPaint encerra o pedido que o Windows faz ao esconder a janela da captura: com ValidateRect ele volta sem parar e trava o app.
		PAINTSTRUCT ps;
		BeginPaint(h, &ps);
		EndPaint(h, &ps);
		return 0;
	}
	case WM_TIMER: {
		// Redesenha só quando algo mudou: cena, mudo, tema, letra…
		std::wstring s = std::to_wstring(cfg.mode) + L"," + std::to_wstring(cfg.accent) + L"," + std::to_wstring(lookSeq) + L"," + std::to_wstring(cfg.font) + L"," + cfg.lang;
		for (auto &k : cfg.deck) s += L"|" + std::to_wstring(DeckState(k)) + DeckName(k);
		if (s != deckSig) { deckSig = s; DeckDraw(); }
		return 0;
	}
	case WM_LBUTTONDOWN:
		from = p;
		ClientToScreen(h, &from);
		GetWindowRect(h, &was);
		side = DeckEdge(p);
		drag = side ? 4 : 1;
		deckDown = side ? -1 : at(p);
		SetCapture(h);
		DeckDraw();
		return 0;
	case WM_MOUSEMOVE: {
		if (drag) {
			ClientToScreen(h, &p);
			int dx = p.x - from.x, dy = p.y - from.y;
			if (drag == 4) {
				// A beirada do outro lado fica parada; os botões se ajeitam sozinhos.
				if (abs(dx) + abs(dy) < Px(3) && !cfg.deckWd) return 0;
				const float w0 = (was.right - was.left) / K, h0 = (was.bottom - was.top) / K;
				const float w = min(1600.f, max(184.f, w0 + (side & 4 ? dx : side & 1 ? -dx : 0) / K));
				const float hh = min(1200.f, max(DeckLow(w), h0 + (side & 8 ? dy : side & 2 ? -dy : 0) / K));
				cfg.deckWd = (int)lroundf(w); cfg.deckHt = (int)lroundf(hh);
				const SizeF z = DeckDim();
				cfg.deckX = side & 1 ? was.right - Px(z.Width) : was.left;
				cfg.deckY = side & 2 ? was.bottom - Px(z.Height) : was.top;
				SetWindowPos(h, nullptr, cfg.deckX, cfg.deckY, Px(z.Width), Px(z.Height), SWP_NOZORDER | SWP_NOACTIVATE);
				DeckDraw();
				return 0;
			}
			if (drag == 1 && !cfg.deckLock && abs(dx) + abs(dy) > Px(6)) {
				// Pegou um botão: muda ele de lugar. Pegou a barra de cima ou o fundo: muda o Deck de lugar.
				if (deckDown >= 0 && deckDown < 100 && NvShut()) { drag = 5; deckDown = deckHot = -1; DeckDraw(); return 0; } // painéis trancados: o botão fica onde está
				if (deckDown >= 0 && deckDown < 100) drag = 3; else { drag = 2; deckDown = deckHot = -1; }
				SetCursor(Hand(true));
				DeckDraw();
			}
			if (drag == 3) {
				ScreenToClient(h, &p);
				const int n = at(p);
				if (n >= 0 && n < 100 && n != deckDown && deckDown >= 0 && deckDown < (int)cfg.deck.size()) {
					auto &v = cfg.deck;
					if (n > deckDown) std::rotate(v.begin() + deckDown, v.begin() + deckDown + 1, v.begin() + n + 1);
					else std::rotate(v.begin() + n, v.begin() + deckDown, v.begin() + deckDown + 1);
					deckDown = n;
					deckSel = -1;
					DeckDraw();
				}
				return 0;
			}
			if (drag == 2) {
				SetWindowPos(h, nullptr, cfg.deckX = was.left + dx, cfg.deckY = was.top + dy, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
				const int s0 = dropS, z0 = dropZ, on = DeckOver(p);
				if (on != 2) dropS = -1;
				if ((on == 1) != deckNear || (on == 2) != deckDock || (on == 2 && (freeOn || dropS != s0 || dropZ != z0))) { deckNear = on == 1; deckDock = on == 2; Redraw(); }
			}
			return 0;
		}
		int n = at(p);
		if (n != deckHot) { deckHot = n; DeckDraw(); }
		TRACKMOUSEEVENT te{sizeof te, TME_LEAVE, h, 0};
		TrackMouseEvent(&te);
		return 0;
	}
	case WM_MOUSELEAVE: if (deckHot >= 0) { deckHot = -1; DeckDraw(); } return 0;
	case WM_LBUTTONUP: {
		int d = drag, n = deckDown;
		if (d == 2) { // a tela pode ter mudado com o Deck parado na mão: vale o lugar de agora
			POINT q = p;
			ClientToScreen(h, &q);
			const int on = DeckOver(q);
			deckNear = on == 1; deckDock = on == 2;
			if (on != 2) dropS = -1;
		}
		const bool dock = deckNear, home = deckDock; // soltar a captura apaga essas marcas
		const int to = dropS, z = dropZ;
		drag = 0;
		deckDown = -1;
		ReleaseCapture();
		if (d == 2 && dock) {
			cfg.deckX = was.left; cfg.deckY = was.top; // se voltar a flutuar pelo menu, volta para onde estava
			DeckShow(false);
			DeckTo(1, true);
			Say(L"Deck na barra. Puxe pelos pontinhos para ele flutuar de novo.");
			return 0;
		}
		if (d == 2 && home) {
			cfg.deckX = was.left; cfg.deckY = was.top;
			DeckShow(false);
			if (freeOn) DeckInto(); else DeckPut2(to, z);
			return 0;
		}
		if (d == 2 || d == 4) { SaveCfg(); return 0; }
		if (d == 3) { DeckSaved(); Hotkeys(); return 0; }
		DeckDraw();
		if (!d || n < 0 || at(p) != n) return 0;
		if (n == 100) { DeckShow(false); Say(L"Deck escondido. Ele volta pela página Deck."); }
		else if (n == 101) DeckMenu(-1);
		else if (n == 103) DeckNew(-1);
		else if (n == 102) { cfg.deckLock = !cfg.deckLock; SaveCfg(); DeckDraw(); }
		else DeckRun(n);
		return 0;
	}
	case WM_CAPTURECHANGED: drag = 0; if (deckNear || deckDock) { deckNear = deckDock = false; dropS = -1; Redraw(); } if (deckDown >= 0) { deckDown = -1; DeckDraw(); } return 0;
	case WM_RBUTTONUP: { int n = at(p); DeckMenu(n < 100 ? n : -1); return 0; }
	case WM_MOUSEWHEEL:
		if (cfg.deckWd) {
			const float z = GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1.05f : 1 / 1.05f, nw = min(1600.f, max(184.f, cfg.deckWd * z));
			cfg.deckHt = (int)lroundf(min(1200.f, max(DeckLow(nw), cfg.deckHt * z)));
			cfg.deckWd = (int)lroundf(nw);
			DeckPlace();
			SaveCfg();
			return 0;
		}
		cfg.deckSize = min(180, max(92, cfg.deckSize + (GET_WHEEL_DELTA_WPARAM(w) > 0 ? 6 : -6)));
		DeckPlace();
		SaveCfg();
		return 0;
	}
	return DefWindowProcW(h, m, w, l);
}

// ---------- página do Deck ----------
static void DeckCapture(int what)
{
	deckCap = what;
	DeckHotkeys(!what);
	Hotkeys();
	SetFocus(wnd);
	Redraw();
}
// Chamado pelo laço de mensagens enquanto a página espera uma tecla.
static bool DeckKeyDown(int vk)
{
	if (!deckCap && keyCap < 0) return false;
	if (deckCap && page != PG_DECK) { DeckCapture(0); return false; }
	if (vk == VK_CONTROL || vk == VK_SHIFT || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN || vk == VK_CAPITAL) return true;
	int mod = (GetKeyState(VK_CONTROL) < 0 ? MOD_CONTROL : 0) | (GetKeyState(VK_MENU) < 0 ? MOD_ALT : 0) | (GetKeyState(VK_SHIFT) < 0 ? MOD_SHIFT : 0) | (GetKeyState(VK_LWIN) < 0 || GetKeyState(VK_RWIN) < 0 ? MOD_WIN : 0);
	if (!deckCap) return KeyDown(vk, mod);
	if (deckSel < 0 || deckSel >= (int)cfg.deck.size() || (vk == VK_ESCAPE && !mod)) { DeckCapture(0); return true; }
	DeckKey &k = cfg.deck[deckSel];
	if (deckCap == 2) { k.arg = std::to_wstring(vk) + L":" + std::to_wstring(mod); deckCap = 0; DeckSaved(); Hotkeys(); return true; }
	if (!KeyFree(vk, mod)) return true;
	k.vk = vk;
	k.mod = mod;
	deckCap = 0;
	Say(L"Atalho guardado.");
	DeckSaved();
	Hotkeys();
	return true;
}
static void DeckPut(int at, int act, const std::wstring &arg, const std::wstring &name)
{
	if (at == -2) { KeyPut(act, arg); return; }
	if (at < 0) {
		if (cfg.deck.size() >= DECK_MAX) { Say(L"O Deck já está cheio. Remova um botão para pôr outro.", true); return; }
		cfg.deck.push_back({});
		at = (int)cfg.deck.size() - 1;
	}
	if (at >= (int)cfg.deck.size()) return;
	DeckKey &k = cfg.deck[at];
	k.act = act; k.arg = arg; k.name = name;
	cfg.deckOn = true;
	if (act == DK_SITE || act == DK_KEYS) { OpenApp(); if (page != PG_DECK) Go(PG_DECK); } // falta escrever o endereço ou apertar as teclas
	deckSel = at;
	naming = -1;
	Say(L"Botão guardado.");
	DeckSaved();
	if (act == DK_SITE) NameStart(3000 + at, arg);
	if (act == DK_KEYS) DeckCapture(2);
}
static void DeckPick(int at, int act)
{
	MenuB b;
	switch (act) {
	case DK_SCENE:
		for (int i = 0; i < 4; i++) b.add(b.m, DSCENE[i], [=] { DeckPut(at, act, std::to_wstring(i), L""); });
		if (!cfg.mine.empty()) b.line();
		for (auto &c : cfg.mine) b.add(b.m, c.name, [=, n = c.name] { DeckPut(at, act, L"m" + n, L""); });
		b.show();
		return;
	case DK_BACK:
		b.add(b.m, L"Desfocado", [=] { DeckPut(at, act, L"1", L""); });
		b.add(b.m, L"Recortado", [=] { DeckPut(at, act, L"2", L""); });
		b.show();
		return;
	case DK_ITEM:
		if (cfg.items.empty()) { Say(L"Adicione um item na cena primeiro, na página Estúdio.", true); return; }
		for (auto &t : cfg.items) b.add(b.m, t.name.substr(0, 40), [=, id = t.id] { DeckPut(at, act, std::to_wstring(id), L""); });
		b.show();
		return;
	case DK_CLOSE: {
		auto v = OpenApps();
		if (v.empty()) { Say(L"Abra o programa primeiro, para ele aparecer na lista.", true); return; }
		for (size_t i = 0; i < v.size() && i < 18; i++) b.add(b.m, Stem(v[i]), [=, f = v[i]] { DeckPut(at, act, f, Tr(L"Fechar") + L" " + Stem(f)); });
		b.show();
		return;
	}
	case DK_VIDEO: case DK_SOUND: case DK_OPEN: {
		std::wstring f = act == DK_VIDEO ? PickFile(false, L"Vídeos", L"*.mp4;*.mkv;*.mov;*.webm;*.avi;*.gif") : act == DK_SOUND ? PickFile(false, L"Sons", L"*.mp3;*.wav;*.ogg;*.m4a;*.flac;*.aac") : PickFile(false, L"Programas e arquivos", L"*.*");
		if (!f.empty()) DeckPut(at, act, f, Stem(f));
		return;
	}
	case DK_SITE: DeckPut(at, act, L"https://", L""); return;
	}
	DeckPut(at, act, L"", L"");
}
// Tudo o que um botão pode fazer, separado por assunto. at -1 cria um botão; senão troca o que ele faz.
static void DeckNew(int at)
{
	if (at == -1 && cfg.deck.size() >= DECK_MAX) { Say(L"O Deck já está cheio. Remova um botão para pôr outro.", true); return; }
	MenuB b;
	auto one = [&](int to, int act, const std::wstring &arg = L"") { b.add(to, act == DK_BACK ? (arg == L"2" ? L"Fundo recortado" : L"Fundo desfocado") : ACT[act].name, [=] { DeckPut(at, act, arg, L""); }); };
	int m = b.sub(L"Trocar de cena");
	for (int i = 0; i < 4; i++) b.add(m, DSCENE[i], [=] { DeckPut(at, DK_SCENE, std::to_wstring(i), L""); });
	for (auto &c : cfg.mine) b.add(m, c.name, [=, n = c.name] { DeckPut(at, DK_SCENE, L"m" + n, L""); });
	m = b.sub(L"Live e gravação");
	for (int a : {DK_LIVE, DK_REC, DK_PAUSE, DK_CLIP, DK_TAKE, DK_TWO}) one(m, a);
	m = b.sub(L"Webcam");
	b.add(m, L"Mostrar ou esconder", [=] { DeckPut(at, DK_CAM, L"", L""); });
	one(m, DK_BACK, L"1");
	one(m, DK_BACK, L"2");
	m = b.sub(L"Som");
	for (int a : {DK_MIC, DK_DESK}) one(m, a);
	b.add(m, ACT[DK_SOUND].name, [=] { DeckPick(at, DK_SOUND); });
	if (!cfg.items.empty()) {
		m = b.sub(L"Mostrar um item");
		for (size_t i = 0; i < cfg.items.size() && i < 16; i++) b.add(m, cfg.items[i].name.substr(0, 40), [=, id = cfg.items[i].id] { DeckPut(at, DK_ITEM, std::to_wstring(id), L""); });
	}
	b.add(b.m, L"Tocar a intro", [=] { DeckPick(at, DK_VIDEO); });
	if (at == -2) { b.show(); return; }
	b.line();
	// Os programas abertos agora já aparecem na lista; os outros são escolhidos no computador.
	const auto open = OpenApps();
	for (int act : {DK_OPEN, DK_CLOSE}) {
		m = b.sub(ACT[act].name);
		b.add(m, L"Procurar no computador", [=] {
			std::wstring f = PickFile(false, L"Programas e arquivos", act == DK_OPEN ? L"*.*" : L"*.exe");
			if (!f.empty()) DeckPut(at, act, f, act == DK_OPEN ? Stem(f) : (Tr(L"Fechar") + L" " + Stem(f)).substr(0, 24));
		});
		for (size_t i = 0; i < open.size() && i < 15; i++) b.add(m, Stem(open[i]), [=, f = open[i]] { DeckPut(at, act, f, act == DK_OPEN ? Stem(f) : (Tr(L"Fechar") + L" " + Stem(f)).substr(0, 24)); });
	}
	one(b.m, DK_KEYS);
	b.add(b.m, ACT[DK_SITE].name, [=] { DeckPut(at, DK_SITE, L"https://", L""); });
	b.show();
}
static void DeckSwap(int a, int b)
{
	if (NvShut()) return;
	if (a < 0 || b < 0 || a >= (int)cfg.deck.size() || b >= (int)cfg.deck.size()) return;
	std::swap(cfg.deck[a], cfg.deck[b]);
	deckSel = b;
	naming = -1;
	DeckSaved();
}
static void DeckPage(RectF a)
{
	float lw = roundf((a.Width - 12) * .56f);
	RectF L(a.X, a.Y, lw, a.Height), R(a.X + lw + 12, a.Y, a.Width - lw - 12, a.Height);
	if (deckSel >= (int)cfg.deck.size()) deckSel = -1;
	Panel(L);
	Panel(R);
	float x = L.X + 20, w = L.Width - 40, y = L.Y + 20;
	Title(L"Deck", x + 4, y, w); y += 46;
	Txt(L"Clique no + para adicionar. Clique com o botão direito para trocar ou remover.", RectF(x + 4, y - 6, w - 8, 36), 13, REG, M().soft, 0, true); y += 38;
	// As colunas do Deck flutuante, sem deixar os botões pequenos demais para acertar.
	const int n = (int)cfg.deck.size(), cells = n + (n < DECK_MAX);
	const float room = L.GetBottom() - 20 - y;
	int cols = max(1, min(max(3, (int)((w + 8) / 112)), cfg.deckCols)), rows;
	float gw, gh;
	for (;; cols++) {
		rows = (cells + cols - 1) / cols;
		gw = min(150.f, (w - (cols - 1) * 8) / cols);
		gh = min(gw * .86f, (room - (rows - 1) * 8) / rows);
		if (gh >= 62 || cols >= 8) break;
	}
	for (int i = 0; i < cells; i++) {
		RectF r(x + (i % cols) * (gw + 8), y + (i / cols) * (gh + 8), gw, gh);
		std::wstring id = i < n ? L"dk" + std::to_wstring(i) : L"dkmais";
		if (i < n) {
			DeckTile(r, cfg.deck[i], hoverId == id, false);
			if (deckSel == i) { RectF o = r; o.Inflate(2.5f, 2.5f); Stroke(o, min(18.f, gh * .22f) + 2, M().text, 2); }
		} else {
			Fill(r, min(18.f, gh * .22f), M().block);
			Stroke(RectF(r.X + .5f, r.Y + .5f, r.Width - 1, r.Height - 1), min(18.f, gh * .22f), M().faint, 1);
			Hover(id, r, min(18.f, gh * .22f));
			Icon(L"\uE710", r, 16, M().text);
		}
		Ring(id, r, 16);
		if (i < n) Add(id, r, [i] { naming = -1; if (deckCap) DeckCapture(0); deckSel = deckSel == i ? -1 : i; Redraw(); });
		else Add(id, r, [] { DeckNew(-1); });
	}
	x = R.X + 20; w = R.Width - 40; y = R.Y + 20;
	if (deckSel < 0) {
		Title(L"Ajustes do Deck", x + 4, y, w); y += 46;
		Button(L"dkmais2", RectF(x, y, w, 48), L"Adicionar botão", 1, [] { DeckNew(-1); }, L"\uE710"); y += 64;
		std::vector<Line> pl = {
			Sw(w, L"deckon", L"Deck flutuante", L"Fica por cima de tudo, onde você quiser.", cfg.deckOn, [] { DeckShow(!cfg.deckOn); }),
			Sw(w, L"deckbar", L"Na barra principal", L"", cfg.deckBar, [] { DeckTo(1, !cfg.deckBar); }),
			Sw(w, L"deckcasa", L"Na home", L"", DeckHome(), [] { const bool on = !DeckHome(); DeckTo(2, on); }),
			Sw(w, L"decktr", L"Trancar no lugar", L"", cfg.deckLock, [] { cfg.deckLock = !cfg.deckLock; DeckSaved(); })};
		if (Novo()) pl.erase(pl.begin() + 1); // a barra principal é do modo legado
		Group(x, y, w, L"", pl);
		Label(L"Colunas", x + 4, y, w); y += 26;
		Seg(L"dkcol", RectF(x, y, w, 42), {L"1", L"2", L"3", L"4", L"5", L"6", L"7", L"8"}, max(1, min(8, cfg.deckCols)) - 1, [](int i) { cfg.deckCols = i + 1; DeckAuto(); DeckSaved(); }); y += 56;
		Label(L"Tamanho", x + 4, y, w); y += 26;
		Slider(L"dktam", RectF(x + 4, y, w - 8, 40), (cfg.deckSize - 92) / 88.f, [](float v) { cfg.deckSize = 92 + (int)lroundf(v * 88); DeckAuto(); DeckPlace(); });
		return;
	}
	const int s = deckSel;
	const DeckKey k = cfg.deck[s];
	RoundIcon(L"dkfecha", RectF(R.GetRight() - 50, R.Y + 17, 32, 32), L"\uE711", [] { naming = -1; if (deckCap) DeckCapture(0); deckSel = -1; Redraw(); });
	Title(L"Botão", x + 4, y, w - 60); y += 46;
	Label(L"Nome", x + 4, y, w); y += 26;
	auto field = [&](int code, const wchar_t *id, const std::wstring &t) {
		if (naming == code) { EditAt(E_NAME, RectF(x, y, w - 98, 44)); Button(L"dkok", RectF(x + w - 90, y, 90, 44), L"Salvar", 1, NameDone); }
		else {
			RectF r(x, y, w, 44);
			Fill(r, 12, M().block);
			Hover(id, r, 12);
			rawText = true;
			Txt(t, RectF(r.X + 14, r.Y, w - 54, 44), 14, SEMI, M().text);
			rawText = false;
			Icon(L"\uE70F", RectF(r.GetRight() - 36, r.Y, 20, 44), 12, M().soft);
			Ring(id, r, 12);
			Add(id, r, [code, t] { NameStart(code, t); });
		}
		y += 60;
	};
	field(2000 + s, L"dknome", DeckName(k));
	if (k.act == DK_SITE) { Label(L"Endereço", x + 4, y, w); y += 26; field(3000 + s, L"dksite", k.arg); }
	Label(L"Atalho no teclado", x + 4, y, w); y += 26;
	{
		bool cap = deckCap == 1;
		RectF r(x, y, w - (k.vk ? 52 : 0), 44);
		Fill(r, 12, cap ? A().bg : M().block);
		if (!cap) Hover(L"dkatalho", r, 12);
		Icon(L"\uE765", RectF(r.X + 14, r.Y, 18, 44), 14, cap ? A().fg : M().text);
		Txt(cap ? std::wstring(L"Aperte as teclas agora") : k.vk ? KeyText(k.vk, k.mod) : std::wstring(L"Escolher atalho"), RectF(r.X + 44, r.Y, r.Width - 54, 44), 14, SEMI, cap ? A().fg : M().text);
		Ring(L"dkatalho", r, 12);
		Add(L"dkatalho", r, [cap] { DeckCapture(cap ? 0 : 1); });
		if (k.vk) RoundIcon(L"dksem", RectF(x + w - 42, y + 1, 42, 42), L"\uE74D", [s] { cfg.deck[s].vk = cfg.deck[s].mod = 0; DeckSaved(); Say(L"Atalho removido."); });
		y += 60;
	}
	if (k.act == DK_KEYS) { bool cap = deckCap == 2; Button(L"dkteclas", RectF(x, y, w, 44), cap ? L"Aperte as teclas agora" : L"Trocar as teclas", cap, [cap] { DeckCapture(cap ? 0 : 2); }); y += 54; }
	else if (k.act == DK_SCENE || k.act == DK_BACK || (k.act >= DK_ITEM && k.act <= DK_CLOSE)) {
		const wchar_t *t = k.act == DK_SCENE ? L"Trocar a cena" : k.act == DK_BACK ? L"Trocar o fundo" : k.act == DK_ITEM ? L"Trocar o item" : k.act <= DK_SOUND ? L"Trocar o arquivo" : L"Trocar o programa";
		Button(L"dktroca", RectF(x, y, w, 44), t, 0, [s, act = k.act] { DeckPick(s, act); });
		y += 54;
	}
	Button(L"dkfaz", RectF(x, y, w, 44), L"Trocar o que ele faz", 0, [s] { DeckNew(s); }); y += 54;
	Button(L"dktesta", RectF(x, y, w, 44), L"Testar", 1, [s] { DeckRun(s); }, L"\uE768"); y += 54;
	float hw = (w - 8) / 2;
	Button(L"dkantes", RectF(x, y, hw, 44), L"Antes", 0, [s] { DeckSwap(s, s - 1); }, L"\uE76B");
	Button(L"dkdepois", RectF(x + hw + 8, y, hw, 44), L"Depois", 0, [s] { DeckSwap(s, s + 1); }, L"\uE76C"); y += 54;
	Button(L"dktira", RectF(x, y, w, 44), L"Remover este botão", 0, [s] { DeckDrop(s); }, L"\uE74D");
}
// Nome ou endereço escrito na página. i vem de NameStart.
static void DeckNamed(int i, const std::wstring &t)
{
	int n = i % 1000;
	if (n >= (int)cfg.deck.size()) return;
	if (i < 3000) cfg.deck[n].name = t.substr(0, 24);
	else {
		std::wstring u = t;
		if (!u.empty() && u.find(L"://") == std::wstring::npos) u = L"https://" + u;
		if (!u.empty() && !WebUrl(u)) { Say(L"Use um endereço que comece com https://", true); return; }
		cfg.deck[n].arg = u;
		if (cfg.deck[n].name.empty() && u.size() > 8) {
			size_t b = u.find(L"://") + 3, e = u.find_first_of(L"/?#", b);
			std::wstring host = u.substr(b, e == std::wstring::npos ? e : e - b);
			if (!host.compare(0, 4, L"www.")) host = host.substr(4);
			cfg.deck[n].name = host.substr(0, 24);
		}
	}
	DeckSaved();
	Say(L"Botão guardado.");
}
