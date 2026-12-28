// ---------- escrever direto na prévia ----------
// Um clique no texto da live abre um campo colado nele; o que se escreve aparece na hora.
static HWND typeW, typeE;
static int typeWhat = -1; // 1 título, 99 aviso da pausa, 10 em diante um texto da pessoa
static std::wstring typeWas;
static bool PauseTyping() { return typeWhat == 99 && typeW && IsWindowVisible(typeW); }
static bool TypeCan(int e) { Item *t = e >= 10 ? ItemOf(e) : nullptr; return e == 1 || e == 99 || (t && t->type == IT_TEXT); }
static void TypeSet(const std::wstring &s)
{
	if (typeWhat == 1 && titOf) TitTab(0);
	if (typeWhat == 1) SetWindowTextW(edits[E_TITLE], s.c_str());
	else if (typeWhat == 99) SetWindowTextW(edits[E_PAUSE], s.c_str());
	else if (Item *t = ItemOf(typeWhat)) {
		if (s.empty()) return; // sem letra nenhuma o texto sumiria da tela e não daria para clicar de novo
		if (t->name == t->data.substr(0, 40)) t->name = s.substr(0, 40);
		ItemSet(typeWhat, s);
	}
	Redraw();
}
static void TypeEnd(bool keep)
{
	if (typeWhat < 0) return;
	if (!keep) TypeSet(typeWas);
	typeWhat = -1;
	ShowWindow(typeW, SW_HIDE);
	SaveCfg();
	if (keep) Say(L"Texto guardado.");
}
static LRESULT CALLBACK TypeKeys(HWND h, UINT m, WPARAM w, LPARAM l)
{
	WNDPROC old = (WNDPROC)GetWindowLongPtrW(h, GWLP_USERDATA);
	if (m == WM_CHAR && (w == VK_RETURN || w == VK_ESCAPE || w == VK_TAB)) {
		TypeEnd(w != VK_ESCAPE);
		SetFocus(wnd);
		return 0;
	}
	if (m == WM_KILLFOCUS) TypeEnd(true);
	LRESULT res;
	if (EditCare(h, old, m, w, l, res)) return res;
	res = CallWindowProcW(old, h, m, w, l);
	EditAfter(h, m, w);
	return res;
}
static LRESULT CALLBACK TypeProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	switch (m) {
	case WM_COMMAND: if (HIWORD(w) == EN_CHANGE && typeWhat >= 0) TypeSet(EditText((HWND)l)); return 0;
	case WM_CTLCOLOREDIT: {
		DWORD t = M().text, e = EditColor();
		SetTextColor((HDC)w, RGB(t >> 16 & 255, t >> 8 & 255, t & 255));
		SetBkColor((HDC)w, RGB(e >> 16 & 255, e >> 8 & 255, e & 255));
		return (LRESULT)editBrush;
	}
	case WM_ERASEBKGND: {
		RECT r;
		GetClientRect(h, &r);
		FillRect((HDC)w, &r, editBrush);
		return 1;
	}
	}
	return DefWindowProcW(h, m, w, l);
}
static void TypeStart(int e, int k)
{
	if (!TypeCan(e)) return;
	Item *t = e >= 10 ? ItemOf(e) : nullptr;
	if (!typeW) {
		WNDCLASSEXW c{sizeof c};
		c.lpfnWndProc = TypeProc;
		c.hInstance = GetModuleHandleW(nullptr);
		c.hCursor = LoadCursor(nullptr, IDC_ARROW);
		c.lpszClassName = L"FywEscreve";
		RegisterClassExW(&c);
		typeW = CreateWindowExW(WS_EX_TOOLWINDOW, L"FywEscreve", L"", WS_POPUP | WS_CLIPCHILDREN, 0, 0, 10, 10, wnd, nullptr, c.hInstance, nullptr);
		typeE = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, 10, typeW, nullptr, c.hInstance, nullptr);
		SetWindowLongPtrW(typeE, GWLP_USERDATA, SetWindowLongPtrW(typeE, GWLP_WNDPROC, (LONG_PTR)TypeKeys));
		int round = 2;
		DwmSetWindowAttribute(typeW, 33, &round, sizeof round);
		Veil(typeW);
	}
	TypeEnd(true);
	RECT rc;
	GetClientRect(preview[k], &rc);
	float s = rc.right / (float)CW_[k], x = 0, y = 0, w = (float)CW_[k], h = 0;
	if (e == 99) { y = CH_[k] * .62f; x = w * .15f; w *= .7f; }
	else ElRect(e, k, x, y, w, h);
	s *= pvZ[k];
	x -= pvX[k] * CW_[k];
	y -= pvY[k] * CH_[k];
	POINT p{(LONG)(x * s), (LONG)((y + h) * s) + Px(10)};
	ClientToScreen(preview[k], &p);
	int tw = max(Px(280), (int)(w * s)), th = Px(44);
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &mi);
	if (p.y + th > mi.rcWork.bottom) p.y -= (int)(h * s) + th + Px(20); // sem espaço embaixo, fica em cima do texto
	p.x = max(mi.rcWork.left, min(p.x, mi.rcWork.right - tw));
	typeWas = e == 1 ? cfg.title : e == 99 ? cfg.pauseText : t->data;
	SendMessageW(typeE, WM_SETFONT, (WPARAM)editFont, FALSE);
	const int lh = FontH(editFont);
	MoveWindow(typeE, Px(14), (th - lh) / 2, tw - Px(28), lh, FALSE);
	SetWindowTextW(typeE, typeWas.c_str());
	typeWhat = e;
	SetWindowDisplayAffinity(typeW, cfg.hideApp && !NoHide(typeW) ? 0x11 : 0);
	SetWindowPos(typeW, HWND_TOP, p.x, p.y, tw, th, SWP_SHOWWINDOW | (testing ? SWP_NOACTIVATE : 0));
	InvalidateRect(typeW, nullptr, TRUE);
	SetFocus(typeE);
	SendMessageW(typeE, EM_SETSEL, 0, -1);
	Say(L"Escreva e aperte Enter. Esc volta como estava.");
}

// ---------- meus estúdios ----------
// Cada estúdio guarda painéis, cenas, tema, letra, Deck e ajustes. O aberto se guarda sozinho.
static std::vector<StudioInfo> &StudioAll()
{
	static std::vector<StudioInfo> v;
	if (studioOld) { v = Studios(); studioOld = false; }
	return v;
}
static void PastApply(const Past &p);
static void StudioOpen(const std::wstring &id)
{
	if (id == cfg.studio) return;
	if (Busy()) { Say(L"Encerre a live ou a gravação para trocar de estúdio.", true); return; }
	Past p;
	if (!StudioRead(id, p)) { Say(p.full ? L"O tema deste estúdio não cabe na sua lista. Apague um dos seus e abra de novo." : L"Não deu para abrir esse estúdio.", true); return; }
	SetFocus(wnd);
	if (framing) FrameEnd();
	UndoWatch();
	// O outro entra por cima do que está aberto. Quem ainda não tem um estúdio com nome ganha um agora: sem ele, as cenas da pessoa sumiriam.
	if (!StudioKeep()) {
		if (StudioNew(Tr(L"Meu estúdio")).empty()) { Say(L"Não deu para salvar o estúdio.", true); return; }
		PastNow(false); // o desfazer volta para ele
	}
	if (paused) SetPause(false);
	StartFade();
	if (presentOk) { undo.push_back(present); redo.clear(); }
	PastApply(p);
	NvPicsOff();
	studioOld = true;
	std::wstring n;
	for (auto &q : StudioAll()) if (q.id == id) n = q.name;
	Say(Tr(L"Estúdio aberto:") + L" " + n);
}
static void StudioCreate()
{
	if (StudioAll().size() >= 12) { Say(L"Dá para ter até 12 estúdios. Apague um para criar outro.", true); return; }
	NameStart(4999, L"");
}
static void StudioNamed(int i, const std::wstring &t)
{
	if (i == 4999) {
		if (t.empty()) { Redraw(); return; }
		StudioKeep();
		if (StudioNew(t).empty()) { Say(L"Não deu para salvar o estúdio.", true); return; }
		SaveCfg();
		Say(L"Estúdio criado. O que você mudar agora fica guardado nele.");
	} else if (i - 4000 < (int)StudioAll().size() && !t.empty()) {
		StudioRename(StudioAll()[i - 4000].id, t);
		Say(L"Pronto, trocado.");
	}
	studioOld = true;
	Redraw();
}
static void StudioOut(const StudioInfo &s)
{
	if (s.id == cfg.studio) StudioKeep();
	std::wstring dir = PickFile(true);
	if (dir.empty()) return;
	std::wstring n = s.name;
	for (auto &c : n) if (wcschr(L"\\/:*?\"<>|", c) || c < 32) c = L'-';
	bool ok = StudioCopy(s.id, dir + L"\\" + n + L".belero");
	Say(ok ? L"Arquivo salvo. Ele leva os endereços dos seus alertas: mande só para quem você confia." : L"Não deu para salvar aí. Já existe um arquivo com esse nome?", !ok);
}
// O estúdio aberto vira um arquivo. Quem ainda não criou nenhum dá um nome primeiro.
static void StudioExport()
{
	for (auto &q : StudioAll()) if (q.id == cfg.studio) { StudioOut(q); return; }
	confTab = 11;
	Go(PG_CONF);
	Say(L"Dê um nome para o seu estúdio. Depois aperte Exportar.");
	NameStart(4999, L"");
}
static void StudioIn()
{
	if (StudioAll().size() >= 12) { Say(L"Dá para ter até 12 estúdios. Apague um para criar outro.", true); return; }
	std::wstring f = PickFile(false, L"Estúdio do Belero Stream", L"*.belero;*.fywstudio");
	if (f.empty()) return;
	bool ok = StudioImport(f);
	studioOld = true;
	Say(ok ? L"Estúdio adicionado. Todos os atalhos e os botões do Deck que abrem programas ficaram de fora, por segurança." : L"Esse arquivo não é um estúdio.", !ok);
}
static void StudioPage(float x, float y, float w, float end)
{
	Txt(L"Guarda painéis, cenas, tema, letra, Deck e ajustes. Fica salvo no seu usuário do Windows, e as chaves das lives não vão junto.", RectF(x + 4, y - 4, w - 8, 40), 13, REG, M().soft, 0, true);
	y += 44;
	auto &v = StudioAll();
	const float foot = 52, rh = min(64.f, (end - 20 - foot - y) / (max(1, (int)v.size() + (naming == 4999 ? 1 : 0))));
	for (int i = 0; i < (int)v.size(); i++) {
		const StudioInfo s = v[i];
		RectF r(x, y, w, rh - 8);
		std::wstring id = L"est" + std::to_wstring(i);
		bool on = s.id == cfg.studio;
		if (naming == 4000 + i) { EditAt(E_NAME, RectF(x, y, w - 98, rh - 8)); Button(L"estok", RectF(x + w - 90, y, 90, rh - 8), L"Salvar", 1, NameDone); y += rh; continue; }
		Fill(r, 14, M().block);
		if (on) Stroke(r, 14, A().bg, 2);
		else Hover(id, r, 14);
		// Uma amostra do tema desse estúdio.
		const Mode &m = MODES[on ? cfg.mode : s.mode];
		RectF q(r.X + 12, r.Y + (r.Height - 32) / 2, 52, 32);
		Fill(q, 9, m.base | 0xFF000000);
		Fill(RectF(q.X + 5, q.Y + 5, 24, 22), 6, m.panel | 0x60000000);
		Fill(RectF(q.X + 33, q.Y + 5, 14, 22), 6, on ? A().bg : AccentOf(s.accent).bg);
		rawText = true;
		Txt(s.name, RectF(r.X + 78, r.Y, w - 78 - (on ? 296 : 212), r.Height), 15, SEMI, M().text);
		rawText = false;
		if (on) Txt(L"Aberto", RectF(r.GetRight() - 292, r.Y, 80, r.Height), 13, SEMI, M().soft, 2);
		Ring(id, r, 14);
		Add(id, r, [s] { StudioOpen(s.id); });
		float by = r.Y + (r.Height - 32) / 2;
		RoundIcon(id + L"n", RectF(r.GetRight() - 200, by, 32, 32), L"\uE70F", [i, s] { NameStart(4000 + i, s.name); });
		Button(id + L"s", RectF(r.GetRight() - 162, by - 2, 112, 36), L"Exportar", 0, [s] { StudioOut(s); }, L"\uE898");
		RoundIcon(id + L"x", RectF(r.GetRight() - 44, by, 32, 32), L"\uE74D", [s] {
			if (NvShut()) return;
			Confirm(L"Apagar este estúdio?", L"Apagar", [s] { naming = -1; StudioDrop(s.id); if (cfg.studio == s.id) { cfg.studio.clear(); SaveCfg(); } studioOld = true; Say(L"Estúdio apagado."); });
		});
		y += rh;
	}
	if (naming == 4999) {
		EditAt(E_NAME, RectF(x, y, w - 98, 44));
		Button(L"estok", RectF(x + w - 90, y, 90, 44), L"Salvar", 1, NameDone);
		y += 52;
	}
	float hw = (w - 8) / 2;
	Button(L"estnovo", RectF(x, y, hw, 44), L"Criar meu estúdio", 1, StudioCreate, L"\uE710");
	Button(L"estarq", RectF(x + hw + 8, y, hw, 44), L"Trazer de um arquivo", 0, StudioIn, L"\uE896");
	// Sem estúdio salvo, a lista não tem o botão de exportar: ele fica aqui.
	if (v.empty() && naming != 4999) Button(L"estexp", RectF(x, y + 52, w, 44), L"Exportar para um arquivo", 0, StudioExport, L"\uE898");
}
