// Cuidar da live: o aviso de microfone mudo, a qualidade que acompanha a internet e o teste antes de entrar ao vivo.

// O aviso que não pode passar batido: com um jogo na frente, ele aparece por cima do jogo. Só a pessoa vê; na live ele não sai.
static void Warn(const std::wstring &s) { Say(s, true); noteTop = true; }

static float ckTop; // o mais alto que a voz chegou durante o teste
static int ckHot;   // quantas vezes ela bateu no teto

// ---------- falando com o microfone mudo ----------
// Só o tamanho do som é olhado. O som em si não é ouvido, gravado nem enviado.
static void MicWatch() // 15 vezes por segundo
{
	static std::vector<bool> ring;
	static double since, told;
	static float hush = -60;
	static int times;
	const float v = MicPeak();
	if (ckOn) { ckTop = max(ckTop, v); if (v > -1) ckHot++; }
	bool other = false; // está usando outro microfone no lugar deste
	for (auto &t : cfg.items) other |= t.type == IT_MICX && t.on;
	if (!cfg.micTell || cfg.micOn || paused || other || !Busy()) { ring.clear(); since = 0; times = 0; return; }
	if (!since) { since = Now(); told = -1e9; hush = min(-45.f, max(-70.f, v)); }
	if (Now() - since < 1500) return; // terminou a frase enquanto desligava: não conta
	hush = max(-70.f, v < hush ? v : hush + .05f); // o barulho do quarto
	ring.push_back(v > max(-40.f, hush + 15));
	if (ring.size() > 45) ring.erase(ring.begin());
	// Teclado e batidas são curtos; a fala enche quase todos os pedacinhos de 3 segundos.
	if (ring.size() < 45 || std::count(ring.begin(), ring.end(), true) < 30 || times >= 3 || Now() - told < 45000) return;
	told = Now();
	times++;
	ring.clear();
	Warn(L"Você está falando com o microfone mudo.");
}
static void MicTellFlip() { cfg.micTell = !cfg.micTell; SaveCfg(); Redraw(); }

// ---------- a qualidade acompanha a internet ----------
static void CareWatch()
{
	switch (CareTick()) {
	case CARE_DOWN: Warn(L"A internet ficou fraca. Baixei a qualidade para a live não cair."); break;
	case CARE_BACK: Done(L"A internet melhorou. A qualidade voltou ao normal."); break;
	case CARE_WEAK: Warn(cfg.care ? L"A internet não está dando conta, e a live pode travar." : L"A internet está fraca e a live está travando."); break;
	}
}
static void CareFlip() { cfg.care = !cfg.care; SaveCfg(); Redraw(); }

// ---------- o teste antes de entrar ----------
enum { CK_WAIT, CK_OK, CK_WARN, CK_BAD, CK_OFF };
struct CkRow { const wchar_t *icon, *name; int st = CK_WAIT; std::wstring say; };
static double ckUp, ckAt; // quando abriu e quando começou a conferir
static bool ckGo, ckSend, ckSent; // entrar ao vivo assim que o teste soltar a conexão; a Twitch faz parte do teste; ela já respondeu
static double ckSince; // desde quando está enviando
static float ckMb, ckWant, ckLate;
static int ckLost, ckWhy;
static std::shared_ptr<std::atomic<int>> ckSrv[P_COUNT]; // -1 esperando, -2 não respondeu, senão a demora
static bool CkUse(int i) { return liveTest ? i == P_TWITCH : cfg.plat[i]; }
static bool CkNoKey(int i) { return cfg.key[i].empty() || (i >= P_KICK && cfg.server[i].empty()); }
static void CkStart()
{
	SaveCfg();
	ckAt = Now();
	ckTop = -100; ckHot = 0; ckMb = ckWant = ckLate = 0; ckLost = ckWhy = 0; ckSince = 0;
	ckSent = false;
	ckSend = CkUse(P_TWITCH) && !CkNoKey(P_TWITCH) && CheckStart();
	for (int i = 0; i < P_COUNT; i++) {
		ckSrv[i] = nullptr;
		if (!CkUse(i) || CkNoKey(i) || (i == P_TWITCH && ckSend)) continue;
		std::string h, p;
		LiveHost(i, h, p);
		ckSrv[i] = std::make_shared<std::atomic<int>>(-1);
		NetProbe(h, p, ckSrv[i]);
	}
	NetWatch();
	Redraw();
}
static void CkClose() { ckOn = false; CheckStop(); StartFade(); Redraw(); }
static void CkOpen()
{
	if (AnyLive()) { Say(L"Você já está ao vivo."); return; }
	if (ckOn) return;
	if (Away()) OpenApp();
	ckOn = true;
	ckGo = false;
	ckUp = Now();
	focusId = L"ckfecha";
	CkStart();
}
static void CkEnter()
{
	ckOn = false;
	StartFade();
	if (CheckState() == CHK_OPEN || CheckState() == CHK_SEND) { ckGo = true; CheckStop(); Say(L"Conectando…"); }
	else if (!AnyLive()) ToggleLive();
	Redraw();
}
// O teste usa a chave da Twitch: a live de verdade espera ele soltar. true: já vai entrar sozinha.
static bool CkHold()
{
	const int s = CheckState();
	if (s != CHK_OPEN && s != CHK_SEND) return false;
	ckOn = false;
	ckGo = true;
	CheckStop();
	Say(L"Conectando…");
	return true;
}
static void CkTick() // 15 vezes por segundo
{
	const int s = CheckState();
	if (ckGo && s != CHK_OPEN && s != CHK_SEND) { ckGo = false; if (!AnyLive()) ToggleLive(); return; }
	if (!ckOn) return;
	if (AnyLive()) { ckOn = false; Redraw(); return; } // começou por um atalho
	if (ckSend && !ckSent) {
		if (s == CHK_SEND) {
			if (!ckSince) ckSince = Now();
			float mb = 0;
			CheckMeter(mb, ckWant, ckLate, ckLost);
			if (mb > 0) ckMb = mb;
			if (Now() - ckSince > 7000) { ckSent = true; CheckStop(); }
		} else if (s == CHK_END) { ckWhy = CheckCode(); if (!ckWhy) ckWhy = -5; ckSent = true; }
		else if (Now() - ckAt > 15000) { ckWhy = -2; ckSent = true; CheckStop(); }
	}
	NetWatch();
	if (!Away()) Redraw();
}
static std::wstring CkFill(const wchar_t *t, const std::wstring &v) { std::wstring s = Tr(t); if (const size_t p = s.find(L"{}"); p != s.npos) s.replace(p, 2, v); return s; }
static std::vector<CkRow> CkRows()
{
	CkRow net{L"\uE774", L"Internet"}, mic{L"\uE720", L"Microfone"}, cam{L"\uE714", L"Webcam"}, key{L"\uE72E", L"Chave da live"};
	int n = 0;
	std::wstring none, dead, wait;
	for (int i = 0; i < P_COUNT; i++) {
		if (!CkUse(i)) continue;
		n++;
		auto put = [&](std::wstring &t) { t += (t.empty() ? L"" : L", ") + std::wstring(PLAT[i]); };
		if (CkNoKey(i)) put(none);
		else if (ckSrv[i] && *ckSrv[i] == -2) put(dead);
		else if (ckSrv[i] && *ckSrv[i] == -1) put(wait);
	}
	const int ms = NetMs(), fa = NetFails();
	const bool on = ckSend && ckSent && !ckWhy;
	if (ms == -2) net.st = CK_BAD, net.say = Tr(L"Sem internet.");
	else if (on) {
		const float all = ckWant * n;
		if (ckLost > 0 || ckLate > .5f) net.st = CK_BAD, net.say = CkFill(L"Fraca: não aguentou {}. Baixe a qualidade.", Mbps(ckWant));
		else if (ckLate > .2f || fa >= 2) net.st = CK_WARN, net.say = CkFill(L"No limite para {}. Uma qualidade menor fica mais segura.", Mbps(ckWant));
		else if (n > 1) net.st = CK_OK, net.say = CkFill(L"Aguentou {}. Com todas as plataformas, são", Mbps(ckWant)) + L" " + Mbps(all) + L".";
		else net.st = CK_OK, net.say = CkFill(L"Boa: enviou {} sem falhar.", Mbps(ckWant));
	} else if (ckSend && !ckSent) net.say = CheckState() == CHK_SEND ? CkFill(L"Enviando {}…", Mbps(ckMb)) : Tr(L"Conectando…");
	else if (ms >= 0 && Now() - ckAt > (fa || ms >= 250 ? 11000 : 1500)) { // uma medida ruim pode ser só azar: espera outras
		// Sem a Twitch não há onde medir a força do envio: só dá para dizer se responde bem.
		net.st = fa >= 2 || ms >= 250 ? CK_WARN : CK_OK;
		net.say = CkFill(net.st == CK_OK ? L"Responde bem, em {} ms." : L"Responde devagar, em {} ms.", std::to_wstring(ms));
	} else if (Now() - ckAt > 12000) net.st = CK_WARN, net.say = Tr(L"Não deu para medir.");
	else net.say = Tr(L"Medindo…");

	if (!cfg.micOn) mic.st = CK_WARN, mic.say = Tr(L"Está mudo.");
	else if (!MicFlows()) { if (Now() - ckAt > 2500) mic.st = CK_BAD, mic.say = Tr(L"Não chega som. Escolha outro em Som."); else mic.say = Tr(L"Fale alguma coisa…"); }
	else if (ckHot > 3) mic.st = CK_WARN, mic.say = Tr(L"Está estourando. Abaixe o volume dele.");
	else if (ckTop > -42) mic.st = CK_OK, mic.say = Tr(L"Ouvi você.");
	else if (Now() - ckAt > 9000) mic.st = CK_WARN, mic.say = Tr(L"Ainda não ouvi você. Fale alguma coisa.");
	else mic.say = Tr(L"Fale alguma coisa…");

	if (!CamShown()) cam.st = CK_OFF, cam.say = Tr(L"Não aparece nesta cena.");
	else if (CamHasImage()) cam.st = CK_OK, cam.say = Tr(L"Com imagem.");
	else if (Now() - ckAt > 7000) cam.st = CK_BAD, cam.say = Tr(L"Sem imagem. Feche outros programas que usam ela.");
	else cam.say = Tr(L"Ligando…");

	if (!n) key.st = CK_BAD, key.say = Tr(L"Escolha onde a live vai passar.");
	else if (!none.empty()) key.st = CK_BAD, key.say = Tr(L"Falta a chave") + L": " + none + L".";
	else if (ckSend && ckSent && ckWhy == -3) key.st = CK_BAD, key.say = Tr(L"A Twitch recusou a chave.");
	else if (ckSend && ckSent && ckWhy) key.st = CK_BAD, key.say = Tr(L"A Twitch não respondeu.");
	else if (!dead.empty()) key.st = CK_BAD, key.say = Tr(L"Não respondeu") + L": " + dead + L".";
	else if ((ckSend && !ckSent && CheckState() != CHK_SEND) || !wait.empty()) key.say = Tr(L"Conferindo…");
	else if (!ckSend) key.st = CK_OK, key.say = Tr(L"Preenchida, e o servidor responde.");
	else key.st = CK_OK, key.say = Tr(L"A Twitch aceitou.");
	return {net, mic, cam, key};
}
static void CkFix(int i) // o que resolve cada linha
{
	if (i == 1 && !cfg.micOn) { SndMute(-1); return; }
	CkClose();
	if (i == 3) { if (!PlatMissing()) Go(PG_LIVE); return; }
	Go(i == 0 ? PG_LIVE : i == 1 ? PG_SOUND : PG_CAM);
}
static void CkDraw()
{
	if (!ckOn) return;
	if (tour >= 0 || byeOn || useOn) { CkClose(); return; }
	for (int i = 0; i < 5; i++) if (preVisible[i]) { Fill(preRect[i], 14, DarkMode() ? 0xFF15161A : M().raised | 0xFF000000); preVisible[i] = false; }
	for (bool &b : editSeen) b = false;
	for (bool &b : editDrawn) b = false;
	hits.clear();
	hits.push_back({RectF(0, 0, CW, CH), CkClose, nullptr, 0, L"solofundo"});
	const float t = Prog(ckUp, 360), up = Out4(t);
	if (t < 1) moving = true;
	Fill(RectF(-1, -1, CW + 2, CH + 2), 0, (DWORD)(up * 0x9C) << 24);
	const auto rows = CkRows();
	int bad = 0, warn = 0, wait = 0;
	for (auto &q : rows) { bad += q.st == CK_BAD; warn += q.st == CK_WARN; wait += q.st == CK_WAIT; }
	const float in = 24, w = min(520.f, CW - 24), rh = min(70.f, max(54.f, (CH - 24 - 164) / 4)), h = 164 + 4 * rh;
	const RectF c((CW - w) / 2, (CH - h) / 2 + (1 - up) * 26, w, h);
	Fill(c, 28, Mix(M().panel | 0xFF000000, M().text, DarkMode() ? .07f : 0.f));
	hits.push_back({c, [] {}, nullptr, 0, L"solofolha"});
	const wchar_t *head = wait ? L"Conferindo tudo…" : bad ? L"Falta acertar uma coisa" : warn ? L"Dá para entrar, mas olhe isto" : L"Tudo certo para a live";
	if (bad > 1 && !wait) head = L"Falta acertar algumas coisas";
	const float hw = w - 2 * in - 44, tw = TextW(head, 21, SEMI);
	Txt(head, RectF(c.X + in, c.Y + 18, hw, 36), tw > hw ? max(14.f, 21 * hw / tw) : 21.f, SEMI, M().text);
	RoundIcon(L"ckfecha", RectF(c.GetRight() - in - 32, c.Y + 20, 32, 32), L"\uE711", CkClose);
	float y = c.Y + 72;
	for (int i = 0; i < 4; i++) {
		const CkRow &q = rows[i];
		const std::wstring id = L"ck" + std::to_wstring(i);
		const RectF r(c.X + in - 8, y, w - 2 * in + 16, rh);
		y += rh;
		const DWORD col = q.st == CK_OK ? M().ok : q.st == CK_WARN ? M().warn : q.st == CK_BAD ? M().live : M().faint;
		const RectF o(r.X + 8, r.Y + rh / 2 - 19, 38, 38);
		Fill(o, 19, M().block);
		Icon(q.icon, o, 17, M().text);
		const bool fix = q.st == CK_WARN || q.st == CK_BAD;
		const wchar_t *ft = i == 1 && !cfg.micOn ? L"Ligar" : L"Resolver";
		const float fw = fix ? TextW(ft, 13.5f, SEMI) + 28 : 0, tx = o.GetRight() + 14, room = r.GetRight() - 44 - (fix ? fw + 8 : 0) - tx;
		const float sw = TextW(q.say, 13, REG);
		const bool two = sw > room && rh > 60;
		Txt(q.name, RectF(tx, r.Y + rh / 2 - (two ? 31 : 22), room, 22), 15, SEMI, M().text);
		rawText = true;
		if (two) Txt(q.say, RectF(tx, r.Y + rh / 2 - 9, room, 38), TextH(q.say, room, 13, REG) > 40 ? 11.5f : 13.f, REG, M().soft, 0, true);
		else Txt(q.say, RectF(tx, r.Y + rh / 2, room, 20), sw > room ? max(10.5f, 13 * room / sw) : 13.f, REG, M().soft);
		rawText = false;
		if (fix) Button(id, RectF(r.GetRight() - 40 - fw, r.Y + rh / 2 - 17, fw, 34), ft, 0, [i] { CkFix(i); });
		// O sinal: roda enquanto confere e vira a resposta.
		const RectF s(r.GetRight() - 32, r.Y + rh / 2 - 12, 24, 24);
		if (q.st == CK_WAIT) {
			moving = true;
			Pen a(Color(Fade(M().text, .14f)), 2.6f), b(Color(A().bg), 2.6f);
			b.SetStartCap(LineCapRound); b.SetEndCap(LineCapRound);
			const RectF z(s.X + 2, s.Y + 2, 20, 20);
			G->DrawEllipse(&a, z);
			G->DrawArc(&b, z, cfg.calm || !motion ? -90.f : (float)fmod(Now() * .36, 360.), 90.f);
		} else if (q.st == CK_OFF) Txt(L"–", s, 16, SEMI, M().faint, 1);
		else {
			const float k = OutBack(Anim(id + L"~sinal", 1.f, 260)), d = 24 * max(.4f, k);
			const RectF z(s.X + 12 - d / 2, s.Y + 12 - d / 2, d, d);
			Fill(z, d / 2, col);
			if (q.st == CK_OK) Icon(L"\uE73E", z, 12, DarkMode() ? 0xFF101114 : 0xFFFFFFFF);
			else Txt(L"!", z, 15, SEMI, q.st == CK_WARN ? 0xFF101114 : 0xFFFFFFFF, 1);
		}
	}
	const float by = y + 18, again = TextW(L"Conferir de novo", 14.5f, SEMI) + 36, a2 = min(again, (w - 2 * in - 10) / 2);
	Button(L"ckdenovo", RectF(c.X + in, by, a2, 48), wait ? L"Cancelar" : L"Conferir de novo", 0, wait ? CkClose : CkStart);
	const RectF b(c.X + in + a2 + 10, by, w - 2 * in - a2 - 10, 48);
	const wchar_t *go = liveTest ? L"Testar a live" : L"Entrar ao vivo";
	Shrink z(L"ckvai", b);
	Fill(b, 24, A().bg);
	Hover(L"ckvai", b, 24);
	Txt(go, b, min(15.5f, 15.5f * (b.Width - 20) / TextW(go, 15.5f, SEMI)), SEMI, A().fg, 1);
	Ring(L"ckvai", b, 24);
	Add(L"ckvai", b, CkEnter);
}
