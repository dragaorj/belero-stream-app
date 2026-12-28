// ---------- botão direito em cada lugar ----------
// Cada botão e cada página abre as opções do que está debaixo do mouse.
static void PlatItems(MenuB &b)
{
	int p = b.sub(L"Mandar a live para cá");
	for (int i = 0; i < P_COUNT; i++) if (PlatSee(i)) b.add(p, PLAT[i], [i] { PlatToggle(i); }, cfg.plat[i]);
	b.add(b.m, L"Testar sem aparecer", [] { liveTest = !liveTest; Say(liveTest ? L"Teste ligado: só a Twitch recebe, e ninguém vê." : L"Teste desligado: a próxima live é de verdade."); }, liveTest, !AnyLive());
	b.add(b.m, L"Conferir tudo antes da live", CkOpen, false, !AnyLive());
	b.add(b.m, L"Esconder o Belero Stream da live", [] { HideApp(!cfg.hideApp); }, cfg.hideApp);
	b.line();
	b.add(b.m, L"Qualidade e atraso", [] { Go(PG_LIVE); });
}
static void MenuLive()
{
	MenuB b;
	b.add(b.m, AnyLive() ? L"Encerrar live" : L"Entrar ao vivo", ToggleLive);
	PlatItems(b);
	b.show();
}
static void MenuPause()
{
	MenuB b;
	b.add(b.m, paused ? L"Voltei" : L"Pausar", [] { SetPause(!paused); });
	b.line();
	b.add(b.m, L"Minha tela rolando atrás", [] { cfg.pauseScreen = true; ApplyScene(); }, cfg.pauseScreen);
	b.add(b.m, L"Fundo liso, sem a minha tela", [] { cfg.pauseScreen = false; ApplyScene(); }, !cfg.pauseScreen);
	b.add(b.m, L"Microfone mudo", [] { cfg.pauseMute = !cfg.pauseMute; ApplyAudio(); }, cfg.pauseMute);
	b.add(b.m, L"Escrever a frase", [] { Go(PG_PAUSE); });
	b.show();
}
static void MenuClips()
{
	MenuB b;
	b.add(b.m, L"Clipar agora", Clip);
	b.add(b.m, L"Comando de voz", VoiceToggle, cfg.voice);
	b.add(b.m, L"Abrir a pasta dos vídeos", [] { OpenDir(RecDir()); });
	b.add(b.m, L"Ajustes dos clipes", [] { Go(PG_CLIPS); });
	b.show();
}
static void MenuSnds()
{
	MenuB b;
	b.add(b.m, L"Microfone", [] { SndMute(-1); }, cfg.micOn);
	b.add(b.m, L"Som do PC", [] { SndMute(-2); }, cfg.deskOn);
	b.add(b.m, L"Tirar ruído do microfone", [] { cfg.denoise = !cfg.denoise; ApplyAudio(); }, cfg.denoise);
	b.add(b.m, L"Abaixar o som do PC quando falo", [] { cfg.duck = !cfg.duck; ApplyAudio(); }, cfg.duck);
	b.line();
	b.add(b.m, L"Adicionar som", [] { MenuAddSound(); });
	b.add(b.m, L"Mais ajustes", [] { Go(PG_SOUND); });
	b.show();
}
static void MenuLook()
{
	MenuB b;
	const int c = b.sub(L"Meus temas");
	for (auto &t : cfg.looks) b.add(c, t.name, [id = t.id] { MyUse(id); }, cfg.blend >= MY_B && (cfg.blend - MY_B) / 2 == t.id);
	if (!cfg.looks.empty()) b.line(c);
	b.add(c, L"Criar tema", [] { MyNew(true); });
	b.line();
	for (int i = OWN_B; i < OWN_B + OWN_N * 2; i += 2) b.add(b.m, BLENDS[i].a, [i] { cfg.sysMode = false; BlendSet(BlendDark(i) == AppDark() ? i : i + 1); SaveCfg(); }, cfg.blend == i || cfg.blend == i + 1);
	for (int i = 0; i < MODE_N; i++) b.add(b.m, MODES[i].name, [i] { ThemeSet(i); }, cfg.blend < 0 && cfg.mode == i);
	b.line();
	b.add(b.m, L"Temas", [] { Go(PG_LOOK); });
	b.show();
}
static void MenuSecs()
{
	MenuB b;
	for (int i = 0; i < SEC_N; i++) if (SECS[i].page == PG_CONF) b.add(b.m, SECS[i].name, [i] { SecGo(i); }, i == SecAt());
	b.show();
}
static void MenuPage(int p)
{
	switch (p) {
	case PG_LIVE: MenuLive(); break;
	case PG_CAM: MenuCam(cfg.view == 1); break;
	case PG_SOUND: MenuSnds(); break;
	case PG_PAUSE: MenuPause(); break;
	case PG_CLIPS: MenuClips(); break;
	case PG_DECK: DeckMenu(-1); break;
	case PG_LOOK: MenuLook(); break;
	case PG_GUEST: MenuGuests(); break;
	case PG_CONF: MenuSecs(); break;
	default: MenuApp(-1);
	}
}
static void MenuField(int i)
{
	MenuB b;
	auto all = [](int i, UINT m) { ShowWindow(edits[i], SW_SHOWNA); SetFocus(edits[i]); SendMessageW(edits[i], EM_SETSEL, 0, -1); SendMessageW(edits[i], m, 0, 0); };
	b.add(b.m, L"Colar", [=] { all(i, WM_PASTE); }, false, IsClipboardFormatAvailable(CF_UNICODETEXT) != 0);
	if (!(GetWindowLongPtrW(edits[i], GWL_STYLE) & ES_PASSWORD)) b.add(b.m, L"Copiar", [=] { all(i, WM_COPY); });
	b.add(b.m, L"Limpar", [=] { all(i, WM_CLEAR); });
	b.show();
}
// Devolve false quando não há nada próprio ali.
static bool MenuHere(const std::wstring &id)
{
	auto num = [&](const wchar_t *p) { size_t n = wcslen(p); return !id.compare(0, n, p) && id.size() > n && iswdigit(id[n]) ? _wtoi(id.c_str() + n) : -1; };
	int i;
	if ((i = num(L"dk")) >= 0) { DeckMenu(i); return true; }
	if ((GuestTip(id).size() || !id.compare(0, 4, L"glis")) && (MenuGuest(_wtoi(id.c_str() + 4)), true)) return true;
	if ((i = num(L"dkb")) >= 0) { DeckMenu(i); return true; }
	if (id == L"pegadeck") { DeckMenu(-1); return true; }
	if (id == L"dkmais") { DeckNew(-1); return true; }
	if ((i = num(L"menu")) >= 0) { MenuPage(i); return true; }
	if (id == L"ummon") {
		MenuB b;
		b.add(b.m, L"Modo um monitor", OneStart);
		b.add(b.m, L"Deck flutuante", [] { DeckShow(!cfg.deckOn); }, cfg.deckOn);
		b.show();
		return true;
	}
	if (id == L"live") { MenuLive(); return true; }
	if (id == L"consumo") { MenuUse(); return true; }
	if (id == L"pausa") { MenuPause(); return true; }
	if ((i = num(L"mttema")) >= 0 && i < (int)cfg.looks.size()) {
		const int t = cfg.looks[i].id;
		MenuB b;
		b.add(b.m, L"Aplicar", [t] { MyUse(t); }, cfg.blend >= MY_B && (cfg.blend - MY_B) / 2 == t);
		b.add(b.m, L"Mudar o nome", [t] { MyUse(t); MyName(t); });
		b.add(b.m, L"Duplicar", [t] { MyCopy(t); });
		b.add(b.m, L"Apagar", [t] { MyAsk(t); });
		b.show();
		return true;
	}
	if (id == L"claro" || num(L"modo") >= 0) { MenuLook(); return true; }
	if (id == L"estabre") { MenuStudios(); return true; }
	if (id == L"clipar" || id == L"clipja") { MenuClips(); return true; }
	if ((i = num(L"campo")) >= 0 && i < E_COUNT) { MenuField(i); return true; }
	if ((i = num(L"est")) >= 0 && i < (int)StudioAll().size()) {
		const StudioInfo s = StudioAll()[i];
		MenuB b;
		b.add(b.m, L"Abrir", [s] { StudioOpen(s.id); }, s.id == cfg.studio);
		b.add(b.m, L"Mudar o nome", [i, s] { NameStart(4000 + i, s.name); });
		b.add(b.m, L"Salvar num arquivo", [s] { StudioOut(s); });
		b.add(b.m, L"Apagar", [s] { if (NvShut()) return; Confirm(L"Apagar este estúdio?", L"Apagar", [s] { naming = -1; StudioDrop(s.id); if (cfg.studio == s.id) { cfg.studio.clear(); SaveCfg(); } studioOld = true; Say(L"Estúdio apagado."); }); });
		b.show();
		return true;
	}
	if ((i = num(L"meu")) >= 0) {
		MenuB b;
		b.add(b.m, L"Aplicar", [i] { LookUse(i); SaveCfg(); Say(L"Filtro aplicado."); });
		b.add(b.m, L"Apagar", [i] { Confirm(L"Apagar este filtro?", L"Apagar", [i] { LookDrop(i); lookVer++; Say(L"Filtro apagado."); }); });
		b.show();
		return true;
	}
	if ((i = num(L"fil")) >= 0) {
		MenuB b;
		b.add(b.m, L"Voltar ao padrão", [i] { cfg.fil[i] = 0; ApplyFilters(); });
		b.show();
		return true;
	}
	if (page != PG_STUDIO && !fxOn) { MenuPage(page); return true; }
	return false;
}
