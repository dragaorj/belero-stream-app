// ---------- Atalhos ----------
// Teclas que funcionam com qualquer programa aberto. Já vêm prontas, e cada uma pode ser trocada.
static bool keyBad[KEY_MAX];        // outro programa já usa
static void Hotkeys()
{
	for (int i = 0; i < KEY_MAX; i++) {
		UnregisterHotKey(wnd, 200 + i);
		keyBad[i] = false;
		if (keyCap >= 0 || deckCap || i >= (int)cfg.keys.size() || !cfg.keys[i].vk) continue;
		if (cfg.keys[i].act == DK_CLIP && !cfg.clips) continue; // sem clipes ligados, a tecla fica livre para os outros programas
		keyBad[i] = !RegisterHotKey(wnd, 200 + i, MOD_NOREPEAT | cfg.keys[i].mod, cfg.keys[i].vk);
	}
}
static void KeyCapture(int i)
{
	keyCap = i;
	DeckHotkeys(i < 0 && !deckCap);
	Hotkeys();
	SetFocus(wnd);
	Redraw();
}
// Serve para o Deck e para os atalhos: confere as teclas e tira de quem já usava.
static bool KeyFree(int vk, int mod)
{
	bool alone = (vk >= VK_F1 && vk <= VK_F24) || (vk >= VK_NUMPAD0 && vk <= VK_DIVIDE);
	if (!alone && !(mod & (MOD_CONTROL | MOD_ALT))) { Say(L"Use junto com Ctrl ou Alt, para não atrapalhar quando você escreve.", true); return false; }
	for (auto *v : {&cfg.deck, &cfg.keys}) for (auto &k : *v) if (k.vk == vk && k.mod == mod) k.vk = k.mod = 0;
	return true;
}
static void KeyGo()
{
	for (int i = 0; i < SEC_N; i++) if (SECS[i].tab == 5) SecGo(i);
}
static void KeyPut(int act, const std::wstring &arg)
{
	if (cfg.keys.size() >= KEY_MAX) { Say(L"A lista de atalhos já está cheia.", true); return; }
	DeckKey k;
	k.act = act;
	k.arg = arg;
	cfg.keys.push_back(k);
	KeyGo();
	KeyCapture((int)cfg.keys.size() - 1);
	SaveCfg();
}
static bool KeyDown(int vk, int mod)
{
	if (keyCap < 0) return false;
	int i = keyCap;
	if (!Shown(PG_CONF, 5) || i >= (int)cfg.keys.size()) { KeyCapture(-1); return false; }
	if (vk == VK_ESCAPE && !mod) { KeyCapture(-1); return true; }
	if (!KeyFree(vk, mod)) return true;
	cfg.keys[i].vk = vk;
	cfg.keys[i].mod = mod;
	KeyCapture(-1);
	SaveCfg();
	if (keyBad[i]) Say(L"Outro programa já usa esse atalho.", true);
	else Say(L"Atalho guardado.");
	return true;
}
static std::wstring KeyLabel(const DeckKey &k)
{
	if (k.act == DK_BACK) return Tr(k.arg == L"2" ? L"Fundo recortado" : L"Fundo desfocado");
	if (k.act == DK_CAM) return Tr(L"Webcam");
	return DeckName(k);
}
// Nas páginas de clipes e de pausa: mostra a tecla e leva para a lista.
static void KeyRow(const std::wstring &id, RectF r, const wchar_t *t, int act)
{
	int at = -1;
	for (size_t i = 0; i < cfg.keys.size() && at < 0; i++) if (cfg.keys[i].act == act) at = (int)i;
	if (!flat) Fill(r, 14, M().block);
	Hover(id, Soft(r), 14);
	Txt(t, RectF(r.X + 16, r.Y, r.Width * .5f - 16, r.Height), flat ? 15.f : 14.f, SEMI, M().text);
	std::wstring s = at < 0 || !cfg.keys[at].vk ? std::wstring(Tr(L"Escolher atalho")) : KeyText(cfg.keys[at].vk, cfg.keys[at].mod);
	Txt(s, RectF(r.X + r.Width * .5f, r.Y, r.Width * .5f - 16, r.Height), 14, SEMI, M().soft, 2);
	Ring(id, Soft(r), 14);
	Add(id, r, [at, act] { if (at < 0) KeyPut(act, L""); else { KeyGo(); KeyCapture(at); } });
}
static void KeysReset()
{
	Confirm(L"Voltar aos atalhos que já vêm prontos?", L"Voltar", [] {
		cfg.keys = Cfg().keys;
		for (auto &d : cfg.deck) for (auto &k : cfg.keys) if (d.vk && d.vk == k.vk && d.mod == k.mod) k.vk = k.mod = 0; // o Deck fica como está
		KeyCapture(-1);
		SaveCfg();
		Say(L"Atalhos de volta ao normal.");
	});
}
static void KeysPage(RectF R)
{
	if (keyCap >= (int)cfg.keys.size()) keyCap = -1;
	const float x = R.X + 20, w = R.Width - 40;
	float y = R.Y + 60;
	Txt(L"Funcionam com qualquer programa aberto. Clique na tecla para trocar.", RectF(x + 4, y, w - 8, 36), 13, REG, M().soft, 0, true);
	y += 40;
	const int n = (int)cfg.keys.size(), cols = w >= 620 ? 2 : 1, rows = max(1, (n + cols - 1) / cols);
	const float cw = (w - (cols - 1) * 12) / cols, rh = min(50.f, max(30.f, (R.GetBottom() - 78 - y) / rows)), bh = rh;
	for (int c = 0; c * rows < n; c++) Rules(x + c * (cw + 12), y, cw, std::vector<float>(min(rows, n - c * rows), rh));
	for (int i = 0; i < n; i++) {
		DeckKey &k = cfg.keys[i];
		RectF r(x + (i / rows) * (cw + 12), y + (i % rows) * rh, cw, bh);
		const std::wstring id = L"atalho" + std::to_wstring(i);
		const bool cap = keyCap == i;
		Icon(DeckIcon(k), RectF(r.X + 12, r.Y, 20, bh), 15, M().text);
		RectF q(r.GetRight() - 40 - min(170.f, cw * .46f), r.Y + 6, min(170.f, cw * .46f), bh - 12);
		bool was = rawText;
		rawText = true;
		const std::wstring name = KeyLabel(k);
		const float room = q.X - r.X - 50, tw = TextW(name, 14, SEMI);
		Txt(name, RectF(r.X + 42, r.Y, room, bh), tw > room ? max(11.f, 14 * room / tw) : 14, SEMI, M().text);
		rawText = was;
		Fill(q, 9, cap ? A().bg : M().raised);
		if (!cap) Hover(id, q, 9);
		const std::wstring s = cap ? std::wstring(Tr(L"Aperte as teclas agora")) : k.vk ? KeyText(k.vk, k.mod) : std::wstring(Tr(L"Escolher atalho"));
		const float sw = TextW(s, 13, SEMI);
		Txt(s, RectF(q.X + 6, q.Y, q.Width - 12, q.Height), sw > q.Width - 12 ? max(10.f, 13 * (q.Width - 12) / sw) : 13, SEMI, cap ? A().fg : keyBad[i] ? M().live : k.vk ? M().text : M().faint, 1);
		Ring(id, q, 9);
		Add(id, q, [i, cap] { KeyCapture(cap ? -1 : i); });
		RoundIcon(id + L"x", RectF(r.GetRight() - 36, r.Y + (bh - 32) / 2, 32, 32), L"\uE711", [i] {
			if (i >= (int)cfg.keys.size()) return;
			cfg.keys.erase(cfg.keys.begin() + i);
			KeyCapture(-1);
			SaveCfg();
			Say(L"Atalho removido.");
		});
	}
	const float by = R.GetBottom() - 62, bw = min(260.f, (w - 12) / 2);
	Button(L"atnovo", RectF(x, by, bw, 44), L"Novo atalho", 1, [] { DeckNew(-2); }, L"\uE710");
	Button(L"atvolta", RectF(x + bw + 12, by, bw, 44), L"Voltar ao normal", 0, KeysReset, L"\uE72C");
}
