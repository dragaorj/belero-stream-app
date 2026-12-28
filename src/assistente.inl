// Nome e voz da assistente: a pessoa troca "Simone" pelo nome que quiser e escolhe entre três vozes de mulher e três de homem.
static const int NAME_SIM = 6001; // naming
static const wchar_t *const SIM_VOZES[6] = {L"Dora", L"Clara", L"Lia", L"Alex", L"Caio", L"Nico"}; // na ordem de src/simone/vozes.h
static void SimQuem() // o que o resto do app usa
{
	if (cfg.simName.empty()) cfg.simName = L"Simone";
	cfg.simVoz = min(5, max(0, cfg.simVoz));
	voiceName = trNome = cfg.simName;
	voiceWho = cfg.simVoz;
	trHomem = cfg.simVoz > 2;
}
static bool SimSeis() { return cfg.voiceAi && SimHas() && SimReady(); } // as seis vozes são da IA; sem ela, a do Windows
static void SimAmostra()
{
	if (Busy()) { Say(L"A amostra da voz não toca ao vivo nem gravando."); return; }
	const std::wstring t = Tr(L"Oi! Pode me chamar de " + cfg.simName + L".");
	if (SimSeis() && !SimUp()) SimTry(t);
	else VoiceSay(t);
}
static void SimMuda(bool who) // who: mudou o nome, ou de mulher para homem
{
	SimQuem();
	SaveCfg();
	if (SimUp()) {
		SimSend(L"voz\t" + std::to_wstring(cfg.simVoz));
		if (who) { simAprende = true; voiceSt = 4; SimSend((cfg.simVoz > 2 ? L"nome\th\t" : L"nome\tm\t") + cfg.simName); }
	} else if (who && cfg.voice) VoiceNames(wnd, VoiceScenes());
	Redraw();
}
static void SimVoz(int v)
{
	if (v == cfg.simVoz) { SimAmostra(); return; }
	const bool who = (v > 2) != (cfg.simVoz > 2);
	// Com o nome de fábrica, ele acompanha; o nome que a pessoa escolheu não muda.
	if (who && v > 2 && cfg.simName == L"Simone") cfg.simName = L"Bruno";
	else if (who && v < 3 && cfg.simName == L"Bruno") cfg.simName = L"Simone";
	cfg.simVoz = v;
	SimMuda(who);
	if (!Busy()) SimAmostra();
}
static std::wstring Baixo(std::wstring s) { for (auto &c : s) c = (wchar_t)(uintptr_t)CharLowerW((LPWSTR)(uintptr_t)c); return s; }
static void SimNamed(std::wstring t)
{
	std::wstring o;
	int n = 0;
	for (wchar_t c : t) {
		if (c < 0x2E80 && iswalpha(c)) { o += c; n++; }
		else if ((c == L' ' || c == L'-' || c == L'_') && !o.empty() && o.back() != L' ') o += L' ';
	}
	while (!o.empty() && o.back() == L' ') o.pop_back();
	if (t.empty()) { o = cfg.simVoz > 2 ? L"Bruno" : L"Simone"; n = 6; } // vazio volta ao de fábrica
	if (n < 3 || o.size() > 20) { Say(L"O nome precisa ter de 3 a 20 letras.", true); Redraw(); return; } // o campo continua aberto
	const std::wstring q = Baixo(o);
	bool taken = false;
	for (auto w : {L"sim", L"não", L"nao", L"live", L"clip", L"música", L"musica", L"belero", L"cena", L"cenas", L"volume", L"pronto", L"pronta"}) taken |= q == w;
	for (auto &f : FRASES) for (auto s : f.say) if (s) {
		std::wstringstream in(s);
		for (std::wstring w; in >> w;) taken |= Baixo(w) == q;
		taken |= Baixo(s) == q;
	}
	if (taken) { Say(L"Esse nome é igual a um comando. Escolha outro.", true); Redraw(); return; }
	naming = -1;
	SetFocus(wnd);
	o[0] = (wchar_t)(uintptr_t)CharUpperW((LPWSTR)(uintptr_t)o[0]);
	if (o == cfg.simName) { Redraw(); return; }
	cfg.simName = o;
	SimMuda(true);
	Say(L"Pronto, trocado.");
}
// Nome de gente: nestes idiomas a palavra não é a mesma do nome de uma coisa.
static const wchar_t *SimNome()
{
	static const wchar_t *N[][2] = {{L"cs", L"Jméno"}, {L"pl", L"Imię"}, {L"ru", L"Имя"}, {L"uk", L"Ім’я"}, {L"zh", L"名字"}};
	for (auto &n : N) if (!wcsncmp(LANGS[lang].code, n[0], 2)) return n[1];
	return L"Nome";
}
static void SimPanel(float x, float &y, float w)
{
	std::vector<Line> v;
	v.push_back({naming == NAME_SIM ? 62.f : 52.f, [](RectF r) {
		if (naming == NAME_SIM) {
			EditAt(E_NAME, RectF(r.X + 14, r.Y + 9, r.Width - 126, 44));
			Button(L"simnok", RectF(r.GetRight() - 104, r.Y + 9, 90, 44), L"Salvar", 1, NameDone);
			return;
		}
		Hover(L"simnome", Soft(r), 14);
		const float tw = TextW(SimNome(), 15, SEMI);
		Txt(SimNome(), RectF(r.X + 16, r.Y, tw + 8, r.Height), 15, SEMI, M().text);
		const bool was = rawText;
		rawText = true;
		Txt(cfg.simName, RectF(r.X + 40 + tw, r.Y, r.Width - 88 - tw, r.Height), 15, REG, M().soft, 2);
		rawText = was;
		Icon(L"\uE70F", RectF(r.GetRight() - 36, r.Y, 20, r.Height), 14, M().soft);
		Ring(L"simnome", Soft(r), 14);
		Add(L"simnome", r, [] { NameStart(NAME_SIM, cfg.simName); });
	}});
	v.push_back(Pick(w, L"simquem", L"Voz", {L"Mulher", L"Homem"}, cfg.simVoz > 2, [](int i) { if (i != (cfg.simVoz > 2)) SimVoz(i ? 3 : 0); }));
	if (SimSeis()) {
		const int from = cfg.simVoz > 2 ? 3 : 0;
		v.push_back({54, [from](RectF r) { Seg(L"simvoz", RectF(r.X + 12, r.Y + 8, r.Width - 24, 38), {SIM_VOZES[from], SIM_VOZES[from + 1], SIM_VOZES[from + 2]}, cfg.simVoz - from, [from](int i) { SimVoz(from + i); }); }});
	}
	v.push_back(To(L"simouve", L"Ouvir a voz", SimAmostra, L"\uE767"));
	Group(x, y, w, L"", v);
	if (!SimSeis() && SimHas()) {
		const std::wstring n = L"Com a IA ligada, são 6 vozes: 3 de mulher e 3 de homem.";
		const float nh = TextH(n, w - 16, 13, REG);
		Txt(n, RectF(x + 8, y - 14, w - 16, nh + 4), 13, REG, M().soft, 0, true);
		y += nh + 4;
	}
}
