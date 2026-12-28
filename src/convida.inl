// ---------- modo convidado ----------
// Cada convidado tem um link só dele e entra pelo navegador. Na live, ele é uma peça de página da web (convidado.html),
// então mover, cortar, trancar e pôr filtro funcionam igual às outras peças. A conexão é feita pelo VDO.Ninja, que é grátis.
static const wchar_t *GPAGE = L"/convidado.html?";
static std::wstring GuestArg(const Item &t, const wchar_t *k)
{
	size_t p = t.data.find(GPAGE);
	if (p == std::wstring::npos) return L"";
	p = t.data.find(std::wstring(k) + L"=", p + wcslen(GPAGE));
	if (p == std::wstring::npos) return L"";
	p += wcslen(k) + 1;
	return t.data.substr(p, t.data.find(L'&', p) - p);
}
static bool GuestHere(const Item &t)
{
#ifdef FYW_MEDIR
	if (GetEnvironmentVariableW(L"FYW_CONVIDA", nullptr, 0)) return true;
#endif
	return GuestOn(U8(GuestArg(t, L"id")));
}
static std::vector<int> GuestIds() { std::vector<int> v; for (auto &t : cfg.items) if (IsGuest(t)) v.push_back(t.id); return v; }
static std::wstring GuestRnd(int n)
{
	std::random_device r; // no Windows, sorteio seguro
	std::wstring s;
	while (n--) s += L"abcdefghijkmnpqrstuvwxyz23456789"[r() & 31];
	return s;
}
static std::wstring UrlText(const std::wstring &t)
{
	std::wstring s;
	char hex[4];
	for (unsigned char c : U8(t)) if (isalnum(c)) s += (wchar_t)c; else { sprintf(hex, "%%%02X", c); s += W(hex); }
	return s;
}
static std::wstring GuestData(const std::wstring &room, const std::wstring &pass)
{
	std::wstring d = dataDir;
	std::string url;
	char hex[4];
	for (unsigned char c : U8(d)) { if (isalnum(c) || strchr("/:.-_", c)) url += c; else if (c == '\\') url += '/'; else { sprintf(hex, "%%%02X", c); url += hex; } }
	return L"file:///" + W(url) + GPAGE + L"r=" + room + L"&p=" + pass + L"&id=" + GuestRnd(20);
}
static std::wstring GuestLang()
{
	const std::wstring l = cfg.lang.substr(0, 2);
	if (cfg.lang.empty() || cfg.lang == L"pt-BR") return L"pt-br";
	if (l == L"zh") return L"cn";
	for (const wchar_t *k : {L"pt", L"es", L"fr", L"de", L"it", L"ja", L"nl", L"ru", L"tr", L"uk", L"cs"}) if (l == k) return l;
	return L"en";
}
// Tudo depois do #: o navegador não manda essa parte para site nenhum.
static std::wstring GuestLink(const Item &t)
{
	return L"https://vdo.ninja/#room=" + GuestArg(t, L"r") + L"&push=" + GuestArg(t, L"id") + L"&webcam&label=" + UrlText(t.name) + L"&ln=" + GuestLang() + L"&p=" + GuestArg(t, L"p");
}
static bool CopyOut(const std::wstring &t)
{
	if (testing) return true; // o teste não mexe no que a pessoa copiou
	if (!OpenClipboard(wnd)) return false;
	EmptyClipboard();
	bool ok = false;
	if (HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, (t.size() + 1) * sizeof(wchar_t))) {
		memcpy(GlobalLock(m), t.c_str(), (t.size() + 1) * sizeof(wchar_t));
		GlobalUnlock(m);
		ok = SetClipboardData(CF_UNICODETEXT, m) != nullptr;
		if (!ok) GlobalFree(m);
	}
	CloseClipboard();
	return ok;
}
static void GuestCopy(int e)
{
	Item *t = ItemOf(e);
	if (!t) return;
	const bool ok = CopyOut(GuestLink(*t));
	Say(ok ? L"Link copiado. Mande só para essa pessoa." : L"Não deu para copiar. Tente de novo.", !ok);
}
// Põe quem entrou nos lugares do jeito escolhido, nas duas versões da live.
static void GuestLayout()
{
	const bool had = guestCam[0].on;
	guestCam[0].on = guestCam[1].on = false; // a webcam volta para o lugar dela
	guestCam[0].crop = guestCam[1].crop = false;
	const bool me = cfg.guestLay > 0 && cfg.guestLay != 3 && CamShown();
	std::vector<int> who;
	if (me) who.push_back(0);
	for (auto &t : cfg.items) if (IsGuest(t) && t.on && !t.out && GuestHere(t)) who.push_back(t.id);
	if (!cfg.guestLay || who.size() == (size_t)me) { if (had) ApplyScene(); return; } // sem convidado, a webcam fica onde a pessoa deixou
	for (int k = 0; k < 2; k++) {
		const float W = (float)CW_[k], H = (float)CH_[k], g = min(W, H) * .02f, R = 16 / 9.f;
		auto put = [&](int e, RectF r) {
			// Cabe inteiro no espaço, no meio dele.
			if (!e) {
				float x, y, w, h;
				CamRect(k, x, y, w, h);
				guestCam[k].on = true;
				const float a = w / max(1.f, h), nh = min(r.Height, r.Width / a);
				CamPlace(k, r.X + (r.Width - nh * a) / 2, r.Y + (r.Height - nh) / 2, nh);
				return;
			}
			Item *t = ItemOf(e);
			const float w = min(r.Width, r.Height * R), h = w / R;
			t->x[k] = (r.X + (r.Width - w) / 2) / W;
			t->y[k] = (r.Y + (r.Height - h) / 2) / H;
			t->s[k] = h / H;
			for (float &c : t->cut[k]) c = 0;
		};
		auto grid = [&](std::vector<int> v, RectF a, int ay) {
			const int n = (int)v.size();
			int cols = 1;
			float best = 0;
			for (int c = 1; c <= n; c++) {
				const int rows = (n + c - 1) / c;
				const float w = min((a.Width - (c - 1) * g) / c, (a.Height - (rows - 1) * g) / rows * R);
				if (w > best + .5f) { best = w; cols = c; }
			}
			const int rows = (n + cols - 1) / cols;
			const float h = best / R, th = rows * h + (rows - 1) * g, y0 = a.Y + (ay ? 0 : (a.Height - th) / 2);
			for (int i = 0; i < n; i++) {
				const int row = i / cols, in = min(cols, n - row * cols);
				const float x0 = a.X + (a.Width - in * best - (in - 1) * g) / 2;
				put(v[i], RectF(x0 + i % cols * (best + g), y0 + row * (h + g), best, h));
			}
		};
		if (cfg.guestLay == 4 && who.size() == 2) {
			// Duo: metade para cada um, sem sobrar borda. Em pé, um em cima do outro.
			for (int i = 0; i < 2; i++) {
				const RectF r = W > H ? RectF(i * W / 2, 0, W / 2, H) : RectF(0, i * H / 2, W, H / 2);
				Item *t = who[i] ? ItemOf(who[i]) : nullptr;
				GuestCam &q = guestCam[k];
				float *c = t ? t->cut[k] : q.cut;
				const float from = t ? R : CamAspect(), to = r.Width / r.Height;
				c[0] = c[2] = from > to ? (1 - to / from) / 2 : 0;
				c[1] = c[3] = from > to ? 0 : (1 - from / to) / 2;
				if (t) { t->x[k] = r.X / W; t->y[k] = r.Y / H; t->s[k] = r.Height / H; }
				else { q.on = q.crop = true; q.x = (r.X + r.Width / 2) / W; q.y = (r.Y + r.Height / 2) / H; q.s = r.Height / H; }
			}
			continue;
		}
		if (cfg.guestLay == 1 || cfg.guestLay == 4) { grid(who, RectF(g, g, W - 2 * g, H - 2 * g), 0); continue; }
		if (cfg.guestLay == 2) {
			int big = who[me ? 1 : 0];
			for (int e : who) if (e == cfg.guestBig) big = e;
			std::vector<int> rest;
			for (int e : who) if (e != big) rest.push_back(e);
			if (rest.empty()) { put(big, RectF(0, 0, W, H)); continue; }
			if (W > H) {
				const float bw = W * .77f - 1.5f * g;
				put(big, RectF(g, g, bw, H - 2 * g));
				grid(rest, RectF(bw + 2 * g, g, W - bw - 3 * g, H - 2 * g), 0);
			} else {
				const float bh = (W - 2 * g) / R, y0 = H * .12f;
				put(big, RectF(g, y0, W - 2 * g, bh));
				grid(rest, RectF(g, y0 + bh + g, W - 2 * g, H * .88f - y0 - bh - g), 1);
			}
			continue;
		}
		// Do lado: pequenos na beirada, sem tapar o jogo nem a webcam.
		const int n = (int)who.size();
		if (W > H) {
			const float room = H * (CamShown() && cfg.scene == 0 ? .6f : 1) - 2 * g, h = min(H * .2f, (room - (n - 1) * g) / n), w = h * R;
			for (int i = 0; i < n; i++) put(who[i], RectF(W - g - w, g + i * (h + g), w, h));
		} else {
			const int per = n < 3 ? n : 3;
			const float w = min(W * .46f, (W - (per + 1) * g) / per), h = w / R;
			for (int i = 0; i < n; i++) put(who[i], RectF(g + i % per * (w + g), H * .07f + i / per * (h + g), w, h));
		}
	}
	ApplyScene();
}
static void GuestLaySet(int i)
{
	StartFade();
	cfg.guestLay = i;
	GuestLayout();
	SaveCfg();
	Redraw();
}
static void GuestBig(int e)
{
	const bool off = cfg.guestLay == 2 && cfg.guestBig == e;
	cfg.guestBig = off ? -1 : e;
	GuestLaySet(off ? 1 : 2);
	Say(off ? L"Todos do mesmo tamanho." : L"Em destaque");
}
static void GuestAdd()
{
	std::wstring n = EditText(edits[E_GUEST]);
	while (!n.empty() && iswspace(n.back())) n.pop_back();
	while (!n.empty() && iswspace(n[0])) n.erase(0, 1);
	const std::vector<int> v = GuestIds();
	if (n.empty()) n = std::wstring(Tr(L"Convidado")) + L" " + std::to_wstring(v.size() + 1);
	if (cfg.items.size() >= 24) { Say(L"Esta live já tem o máximo de itens. Tire um para chamar mais gente.", true); return; }
	if (!WebReady()) { Say(L"O navegador interno não abriu. Feche e abra o Belero Stream.", true); return; }
	const Item *f = v.empty() ? nullptr : ItemOf(v[0]);
	const std::wstring d = GuestData(f ? GuestArg(*f, L"r") : L"belero" + GuestRnd(20), f ? GuestArg(*f, L"p") : GuestRnd(16));
	const int e = ItemAdd(IT_WEB, n.substr(0, 40), d);
	if (e < 0) { Say(L"Não deu para adicionar. Veja o log.txt.", true); return; }
	// Cada um começa num lugar, para não ficarem empilhados.
	if (Item *t = ItemOf(e)) for (int k = 0; k < 2; k++) { t->s[k] = k ? .14f : .25f; t->x[k] = .03f + .04f * (v.size() % 6); t->y[k] = .06f + .06f * (v.size() % 6); }
	SetWindowTextW(edits[E_GUEST], L"");
	SetFocus(wnd);
	GuestLayout();
	ApplyScene();
	GuestCopy(e);
	SaveCfg();
	Redraw();
}
static void GuestDrop(int e)
{
	if (NvShut()) return;
	Item *t = ItemOf(e);
	if (!t) return;
	if (cfg.guestBig == e) cfg.guestBig = -1;
	ItemRemove(e);
	GuestLayout();
	SaveCfg();
	Say(L"Convidado removido. O link dele não entra mais na live.");
}
static void GuestFlip(int e, bool voice)
{
	Item *t = ItemOf(e);
	if (!t) return;
	bool &b = voice ? t->voice : t->on;
	b = !b;
	if (!voice && b) t->out = false;
	ApplyAudio();
	GuestLayout();
	ApplyScene();
	SaveCfg();
	if (GuestHere(*t)) Say(voice ? b ? L"Na live" : L"Na live, sem som" : b ? L"Na live" : L"Fora da live");
}
// Sala e links novos: os antigos param de funcionar.
static void GuestRenew()
{
	const std::wstring room = L"belero" + GuestRnd(20), pass = GuestRnd(16);
	for (int e : GuestIds()) ItemSet(e, GuestData(room, pass));
	SaveCfg();
	Say(L"Links trocados. Copie e mande de novo para cada pessoa.");
}
// A sua voz vai por uma aba do navegador, só com o microfone; os convidados você ouve por aqui.
static void GuestTalk()
{
	const std::vector<int> v = GuestIds();
	if (v.empty()) { Say(L"Chame alguém primeiro.", true); SetFocus(edits[E_GUEST]); return; }
	const Item *f = ItemOf(v[0]);
	const std::wstring r = GuestArg(*f, L"r");
	if (r.size() < 10) { GuestRenew(); return; } // endereço estragado: sala nova
	const std::wstring u = L"https://vdo.ninja/#room=" + r + L"&push=host" + r.substr(3, 16) + L"&webcam&videodevice=0&view&label=" + UrlText(cfg.channel.empty() ? std::wstring(L"Live") : cfg.channel) + L"&ln=" + GuestLang() + L"&p=" + GuestArg(*f, L"p");
	if (!testing) ShellExecuteW(wnd, L"open", u.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	Say(L"Libere o microfone na aba que abriu e deixe ela aberta.");
}
// O nome da pessoa no chat: quem escreve com ele ganha destaque. É a pessoa da live que diz qual é, para ninguém se passar por convidado.
static const Item *GuestChat(const std::wstring &who)
{
	if (who.empty()) return nullptr;
	for (auto &t : cfg.items) if (!t.chat.empty() && IsGuest(t) && !_wcsicmp(t.chat.c_str(), who.c_str())) return &t;
	return nullptr;
}
static void GuestNamed(int e, std::wstring t)
{
	Item *q = ItemOf(e);
	if (!q) return;
	if (const size_t p = t.rfind(L'/'); p != std::wstring::npos) t = t.substr(p + 1); // colou o endereço do canal
	std::wstring n;
	for (wchar_t c : t) if (c != L'@' && !iswspace(c)) n += (wchar_t)towlower(c);
	q->chat = n.substr(0, 40);
	SaveCfg();
	PostMessageW(wnd, WM_CHAT, 0, 0);
	Say(q->chat.empty() ? L"Sem destaque no chat." : L"Pronto. As mensagens dessa pessoa ganham destaque no chat.");
}
static void GuestNick(int e)
{
	const Item *t = ItemOf(e);
	if (!t) return;
	if (page != PG_GUEST && !hostOn) Go(PG_GUEST);
	NameStart(5000 + e, t->chat);
	Say(L"Escreva o nome dessa pessoa no chat da Twitch.");
}
static void MenuGuest(int e)
{
	Item *t = ItemOf(e);
	if (!t) return;
	MenuB b;
	b.add(b.m, L"Copiar o link", [e] { GuestCopy(e); });
	b.add(b.m, L"Em destaque", [e] { GuestBig(e); }, cfg.guestLay == 2 && cfg.guestBig == e);
	b.add(b.m, L"Som na live", [e] { GuestFlip(e, true); }, t->voice);
	b.add(b.m, L"Mostrar na live", [e] { GuestFlip(e, false); }, t->on);
	b.add(b.m, L"Ouvir no seu fone", [e] { if (Item *q = ItemOf(e)) { q->so.hear = !q->so.hear; SndApply(e); SaveCfg(); } }, t->so.hear);
	b.add(b.m, L"Nome no chat", [e] { GuestNick(e); }, !t->chat.empty());
	b.line();
	b.add(b.m, L"Conectar de novo", [e] { ItemReload(e); });
	b.add(b.m, L"Filtros", [e] { FxOpen(e); });
	b.add(b.m, L"Remover o convidado", [e] { GuestDrop(e); });
	b.show();
}
static void MenuGuests()
{
	MenuB b;
	static const wchar_t *N[] = {L"Livre", L"Grade", L"Destaque", L"Do lado", L"Duo"};
	const int m = b.sub(L"Lugar na live");
	for (int i = 0; i < 5; i++) b.add(m, N[i], [i] { GuestLaySet(i); }, cfg.guestLay == i);
	b.add(b.m, L"Falar com os convidados", GuestTalk);
	b.add(b.m, L"Trocar todos os links", GuestRenew, false, !GuestIds().empty());
	b.show();
}
static int gOff, gMax; // rolagem da lista
static RectF gArea;
static float GuestHigh(float w) { return 296 + (w < 520 ? 60 : 0) + max(1, (int)GuestIds().size()) * (w < 520 ? 108.f : 72.f) + 60; }
static void Guests(RectF a)
{
	Panel(a);
	const float x = a.X + 16, w = a.Width - 32;
	const bool slim = w < 488;
	float y = a.Y + 66;
	Title(L"Convidados", x + 8, a.Y + 20, w);
	EditAt(E_GUEST, RectF(x, y, w - 148, 46));
	Button(L"gcria", RectF(x + w - 140, y, 140, 46), L"Criar link", 1, GuestAdd, L"\uE71B");
	y += 54;
	Txt(L"Cada pessoa recebe um link só dela e entra pelo navegador, sem instalar nada.", RectF(x + 4, y, w - 8, slim ? 36.f : 20.f), 13, REG, M().soft, 0, true);
	y += slim ? 46 : 32;
	Label(L"Lugar na live", x + 8, y, w); y += 26;
	Seg(L"glug", RectF(x, y, w, 42), {L"Livre", L"Grade", L"Destaque", L"Do lado", L"Duo"}, cfg.guestLay, GuestLaySet);
	y += 56;
	const std::vector<int> v = GuestIds();
	const float rh = slim ? 100.f : 64.f, foot = slim ? 104.f : 52.f, end = a.GetBottom() - 16 - foot;
	const int fit = hostOn ? 99 : max(1, (int)((end - y + 4) / (rh + 8)));
	gMax = max(0, (int)v.size() - fit);
	gOff = min(gOff, gMax);
	gArea = RectF(x, y, w, end - y);
	if (v.empty()) {
		Fill(RectF(x, y, w, 72), 18, M().block);
		Txt(L"Ninguém ainda. Escreva um nome e crie o primeiro link.", RectF(x + 16, slim ? y + 18 : y, w - 32, slim ? 40.f : 72.f), 14, REG, M().soft, 1, slim);
		y += 80;
	}
	for (int i = gOff; i < (int)v.size() && i < gOff + fit; i++, y += rh + 8) {
		const int e = v[i];
		Item &t = *ItemOf(e);
		const bool here = GuestHere(t), big = cfg.guestLay == 2 && cfg.guestBig == e, talk = here && ItemLevel(e) > -45;
		const std::wstring n = std::to_wstring(e);
		Fill(RectF(x, y, w, rh), 18, M().block);
		Add(L"glis" + n, RectF(x, y, w, rh), [] {}); // o botão direito abre o menu da pessoa
		const RectF av(x + 12, y + 12, 40, 40);
		Fill(av, 20, here ? A().bg : M().raised);
		if (talk) { RectF o = av; o.Inflate(3, 3); Stroke(o, 23, M().ok, 2.5f); }
		if (naming == 5000 + e) {
			EditAt(E_NAME, RectF(x + 64, y + (rh - 44) / 2, w - 64 - 106, 44));
			Button(L"gnok", RectF(x + w - 98, y + (rh - 44) / 2, 86, 44), L"Salvar", 1, NameDone);
			Icon(L"\uE8BD", av, 16, here ? A().fg : M().soft);
			continue;
		}
		const bool was = rawText;
		rawText = true;
		Txt(t.name.substr(0, 1), av, 17, SEMI, here ? A().fg : M().soft, 1);
		const float bx = slim ? x + 12 : x + w - 12 - 6 * 42, sl = !slim && w > 680 ? 130.f : 0, nw = (slim ? x + w - 12 : bx - sl - 12) - (x + 64);
		Txt(t.name, RectF(x + 64, y + 11, nw, 22), 15, SEMI, M().text);
		rawText = was;
		Txt(!here ? L"Esperando entrar" : !t.on ? L"Fora da live" : !t.voice ? L"Na live, sem som" : talk ? L"Falando" : L"Na live", RectF(x + 64, y + 32, nw, 18), 12.5f, REG, talk ? M().ok : M().soft);
		if (sl) Slider(L"gvol" + n, RectF(bx - sl - 4, y + 12, sl - 12, 40), t.vol, [e](float q) { SndSet(e, q); });
		if (slim) Slider(L"gvol" + n, RectF(x + 12 + 6 * 42, y + 56, w - 24 - 6 * 42, 36), t.vol, [e](float q) { SndSet(e, q); });
		const float by = slim ? y + 57 : y + 14;
		auto bt = [&](int k, const wchar_t *id, const wchar_t *icon, int kind, std::function<void()> fn) {
			const RectF q(bx + k * 42, by, 36, 36);
			Fill(q, 18, kind == 2 ? M().live : kind ? A().bg : M().raised);
			if (!kind) Hover(id + n, q, 18);
			Icon(icon, q, 15, kind == 2 ? 0xFFFFFFFF : kind ? A().fg : M().text);
			Ring(id + n, q, 18);
			Add(id + n, q, fn);
		};
		bt(0, L"glin", L"\uE71B", 0, [e] { GuestCopy(e); });
		bt(1, L"gdes", L"\uE734", big, [e] { GuestBig(e); });
		bt(2, L"gmic", t.voice ? L"\uE720" : L"\uF781", t.voice ? 0 : 2, [e] { GuestFlip(e, true); });
		bt(3, L"gver", t.on ? L"\uE7B3" : L"\uED1A", 0, [e] { GuestFlip(e, false); });
		bt(4, L"gcha", L"\uE8BD", !t.chat.empty(), [e] { GuestNick(e); });
		bt(5, L"gtir", L"\uE711", 0, [e] { GuestDrop(e); });
	}
	if (gMax) { // quanto da lista está à vista
		Roll(L"conv", RectF(x + w + 5, gArea.Y, 4, gArea.Height), gOff / (float)gMax, fit / (float)v.size(), [](float f) { gOff = (int)(f * gMax + .5f); });
	}
	if (hostOn) y += 4; else y = end + 4;
	const float bw = slim ? w : (w - 8) / 2;
	Button(L"gfala", RectF(x, y, bw, 46), L"Falar com os convidados", 0, GuestTalk, L"\uE720");
	Button(L"gnovo", RectF(slim ? x : x + bw + 8, slim ? y + 54 : y, bw, 46), L"Trocar todos os links", 0, GuestRenew, L"\uE72C");
}
// Trocou de cena, ligou a webcam ou pausou: os lugares são refeitos.
static void GuestWatch()
{
	static int was = -1;
	const int now = cfg.scene | cfg.camOn << 4 | cfg.inPause << 5 | (cfg.cur + 1) << 6;
	if (now == was) return;
	was = now;
	if (!GuestIds().empty()) GuestLayout();
}
// Entrou ou saiu alguém.
static void GuestEvent(bool on)
{
	GuestLayout();
	Say(on ? L"Um convidado entrou." : L"Um convidado saiu.");
	Redraw();
}
static std::wstring GuestTip(const std::wstring &at)
{
	const int e = at.size() > 4 ? _wtoi(at.c_str() + 4) : 0;
	const Item *t = e >= 10 ? ItemOf(e) : nullptr;
	if (!t || !IsGuest(*t)) return L"";
	const std::wstring k = at.substr(0, 4);
	return k == L"glin" ? L"Copiar o link" : k == L"gdes" ? L"Em destaque" : k == L"gmic" ? t->voice ? L"Deixar mudo" : L"Ligar o som" : k == L"gver" ? t->on ? L"Esconder" : L"Mostrar na live" : k == L"gcha" ? L"Nome no chat" : k == L"gtir" ? L"Remover o convidado" : L"";
}
