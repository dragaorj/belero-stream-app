// Versão nova: o app avisa, baixa e se atualiza com um clique. Pela Microsoft Store, quem atualiza é a loja.
static NewVer verNew;
static int verSt; // 0 nada, 1 saiu, 2 baixando, 3 fechando para atualizar
static const wchar_t *SITE = L"https://belerostream.live/";
static void Web(const wchar_t *path) { if (!testing) ShellExecuteW(wnd, L"open", (std::wstring(SITE) + path).c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
static void News() { Web(lang ? L"en/novidades.html" : L"novidades.html"); }
static void CoffeeWeb() { Web(lang ? L"coffee" : L"cafe"); }
static void Coffee() { if (page == PG_CONF && confTab == 20 && !fxOn) { Go(PG_STUDIO); return; } StartFade(); confTab = 20; Go(PG_CONF); }
// O endereço leva a versão, para a resposta já saber de qual app veio.
static void Feedback() { Web(lang ? L"en/feedback.html?v=" VERSAO : L"feedback.html?v=" VERSAO); }
static std::wstring VerDir() { return dataDir + L"\\atualizacao"; }
static std::wstring VerFile() { return VerDir() + L"\\Belero-Stream-" + verNew.v + L"-Windows.exe"; }
static bool VerOwn() { return !InPackage(); }
static void VerAsk(bool asked)
{
#ifdef FYW_MEDIR
	if (testing && !_wgetenv(L"FYW_TWITCH")) return;
#endif
	if (VerOwn() && verSt < 2 && (asked || cfg.verTell)) VerCheck(wnd, asked);
}
static void VerGo()
{
	if (verSt != 1) return;
	if (Busy()) { Say(L"Termine a live ou a gravação para atualizar.", true); return; }
#ifdef _WIN32
	CreateDirectoryW(VerDir().c_str(), nullptr);
	verSt = 2;
	VerGet(wnd, verNew, VerFile());
	Redraw();
#else
	Web(L"#baixar");
#endif
}
static void OnVer(NewVer *p)
{
	const std::unique_ptr<NewVer> n(p);
	if (verSt > 1) return;
	if (n->v.empty()) { Say(n->size < 0 ? L"Não consegui procurar agora. Tente de novo daqui a pouco." : L"Você já tem a versão mais nova.", n->size < 0); return; }
	const bool first = verNew.v != n->v;
	verNew = *n;
	verSt = 1;
	if (first && !AnyLive()) Say(Tr(L"Saiu a versão") + L" " + verNew.v + L".");
	Redraw();
}
static void OnVerGot(bool ok)
{
	if (verSt != 2) return;
	verSt = 1;
	if (!ok) Say(L"O download não terminou. Tente de novo.", true);
	else if (Busy()) Say(L"Já baixei. Termine a live ou a gravação para atualizar.");
	else {
		SaveCfg();
#ifdef FYW_MEDIR
		if (testing) { verSt = 3; Say(L"(teste) aqui o instalador abriria"); return; }
#endif
#ifdef _WIN32
		// O instalador espera o app fechar, troca os arquivos e abre a versão nova.
		SHELLEXECUTEINFOW s{sizeof s};
		const std::wstring f = VerFile();
		s.fMask = SEE_MASK_NOASYNC; s.hwnd = wnd; s.lpFile = f.c_str(); s.lpParameters = L"/atualiza"; s.nShow = SW_SHOWNORMAL;
		if (ShellExecuteExW(&s)) { verSt = 3; PostMessageW(wnd, WM_CLOSE, 76, 0); } else Say(L"A atualização não abriu. Tente de novo.", true);
#endif
	}
	Redraw();
}
// O cartão no alto de Ajustes > Geral.
static void VerCard(float x, float &y, float w)
{
	if (!verSt) return;
	const RectF r(x, y, w, 104);
	Fill(r, 16, M().raised);
	Stroke(RectF(r.X + 1, r.Y + 1, r.Width - 2, r.Height - 2), 15, A().bg, 2);
	const DWORD c = M().text;
	rawText = true;
	Txt(Tr(L"Saiu a versão") + L" " + verNew.v, RectF(r.X + 18, r.Y + 12, w - 36, 26), 18, SEMI, c);
	rawText = false;
	if (verSt == 1) {
		Txt(L"O app fecha, atualiza e abre de novo. Seus ajustes ficam.", RectF(r.X + 18, r.Y + 36, w - 36, 22), 13, REG, c);
		const float a = TextW(L"Atualizar agora", 15, SEMI) + 40, b = TextW(L"Ver o que mudou", 15, SEMI) + 40;
		Button(L"nvgo", RectF(r.X + 14, r.Y + 62, a, 34), L"Atualizar agora", 1, VerGo);
		Button(L"nvler", RectF(r.X + 22 + a, r.Y + 62, b, 34), L"Ver o que mudou", 0, News);
	} else {
		moving = true;
		const int p = verPart;
		Txt(verSt == 3 ? L"Abrindo a versão nova…" : L"Baixando…", RectF(r.X + 18, r.Y + 38, w - 100, 22), 14, REG, c);
		if (verSt == 2) Txt(std::to_wstring(p / 10) + L"%", RectF(r.GetRight() - 78, r.Y + 38, 60, 22), 14, SEMI, c, 2);
		Fill(RectF(r.X + 18, r.Y + 74, w - 36, 6), 3, Fade(c, .2f));
		Fill(RectF(r.X + 18, r.Y + 74, max(6.f, (w - 36) * (verSt == 3 ? 1.f : p / 1000.f)), 6), 3, A().bg);
	}
	y += 104 + 18;
}
// Ao abrir: apaga o instalador que já serviu e conta que atualizou.
static void VerBoot()
{
#ifdef _WIN32
	if (VerOwn()) {
		WIN32_FIND_DATAW f;
		const HANDLE h = FindFirstFileW((VerDir() + L"\\Belero-Stream-*").c_str(), &f);
		if (h != INVALID_HANDLE_VALUE) { do DeleteFileW((VerDir() + L"\\" + f.cFileName).c_str()); while (FindNextFileW(h, &f)); FindClose(h); }
		RemoveDirectoryW(VerDir().c_str());
	}
#endif
	if (cfg.verWas != L"" VERSAO) {
		if (!cfg.verWas.empty()) Say(Tr(L"Belero Stream atualizado para a versão") + L" " + L"" VERSAO + L".");
		cfg.verWas = L"" VERSAO;
	}
	if (VerOwn()) SetTimer(wnd, 7, testing ? 1500 : 20000, nullptr);
}
