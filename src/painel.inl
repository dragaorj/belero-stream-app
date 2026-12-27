// ---------- painel da live ----------
// Tudo da live num lugar só: câmera, sons, pessoas, chat, subs, doações e a saúde da transmissão.
// Cada live fica guardada num arquivo na pasta do app, para consultar depois.
struct Smp { int t, v, m; }; // segundos desde o começo, pessoas (-1: não veio) e mensagens até ali
struct LiveLog { std::wstring file, title; long long a = 0; int len = 0; std::vector<Smp> s; std::vector<LiveEv> ev; ChatSum c; NumSum n; int fol0 = -1, fol1 = -1; };
static LiveLog logNow;
static std::vector<LiveLog> logs; // da mais nova para a mais antiga
static bool logsRead;
static int dashSel = -1, dashTw = -1, dashFol = -1, dashMet, dashSpan;
static float selA, selB; // período escolhido no gráfico, em segundos
static RectF dashR[8];
static int DashView() { const int y = NumGet().ytView; return dashTw < 0 && y < 0 ? -1 : max(0, dashTw) + max(0, y); }
// Quantas pessoas em cada plataforma. -1: ela não informa, ou a conta ainda não foi ligada.
static int ViewOf(int p)
{
#ifdef FYW_MEDIR
	if (const wchar_t *g = _wgetenv(L"FYW_GENTE")) { for (int i = 0; i < p && g; i++) if ((g = wcschr(g, L','))) g++; return g ? _wtoi(g) : -1; }
#endif
	return p == P_TWITCH ? dashTw : p == P_YOUTUBE ? NumGet().ytView : -1;
}
static void ViewLink() { dashLink = true; Go(PG_DASH); }
static std::wstring LogDir() { std::wstring d = dataDir + L"\\lives"; CreateDirectoryW(d.c_str(), nullptr); return d; }
static bool FolShown();
static std::wstring Num(long long n)
{
	std::wstring t = std::to_wstring(n < 0 ? -n : n);
	static const wchar_t *DOT[] = {L"en", L"zh", L"ja", L"ko", L"hi"};
	const bool en = std::any_of(std::begin(DOT), std::end(DOT), [](const wchar_t *q) { return !cfg.lang.compare(0, 2, q); });
	for (int i = (int)t.size() - 3; i > 0; i -= 3) t.insert(i, en ? L"," : L".");
	return n < 0 ? L"-" + t : t;
}
static std::wstring Money(long long cents, const std::wstring &cur = L"BRL")
{
	wchar_t b[8];
	const bool dot = Num(1000)[1] == L',';
	swprintf(b, 8, dot ? L".%02d" : L",%02d", (int)(cents % 100));
	return (cur == L"BRL" || cur.empty() ? L"R$" : cur == L"USD" ? L"US$" : cur) + (L" " + Num(cents / 100)) + b;
}
static std::wstring DayTime(long long t, bool day = false)
{
	tm q{};
	_localtime64_s(&q, &t);
	wchar_t b[32];
	if (day) swprintf(b, 32, L"%02d/%02d/%d, %02d:%02d", q.tm_mday, q.tm_mon + 1, q.tm_year + 1900, q.tm_hour, q.tm_min);
	else swprintf(b, 32, L"%02d:%02d", q.tm_hour, q.tm_min);
	return b;
}
static std::wstring Span(int s)
{
	if (s < 3600) return std::to_wstring(s / 60) + L" min";
	wchar_t b[24];
	swprintf(b, 24, L"%d h %02d min", s / 3600, s / 60 % 60);
	return b;
}
static void LogSave(const LiveLog &q)
{
	auto clean = [](std::wstring s) { for (wchar_t &c : s) if (c < 32) c = L' '; return s; };
	std::wostringstream o;
	o << L"inicio\t" << q.a << L"\ntitulo\t" << clean(q.title) << L"\nduracao\t" << q.len << L"\nchat\t" << q.c.msgs << L'\t' << q.c.people << L'\t' << q.c.mods << L'\t' << q.c.subs << L'\t' << q.c.gifts << L'\t' << q.c.bits << L'\t' << q.c.raids << L'\t' << q.c.raiders
	  << L"\nlivepix\t" << q.n.pixState << L'\t' << q.n.pixN << L'\t' << q.n.pixCents << L"\nsuperchat\t" << q.n.ytState << L'\t' << q.n.scN << L'\t' << (long long)llround(q.n.scSum * 100) << L'\t' << q.n.members << L'\t' << clean(q.n.scCur)
	  << L"\nseguidores\t" << q.fol0 << L'\t' << q.fol1 << L"\n";
	for (auto &e : q.ev) o << L"evento\t" << e.kind << L'\t' << e.at << L'\t' << e.n << L'\t' << clean(e.who) << L'\t' << clean(e.text) << L"\n";
	for (auto &s : q.s) o << L"ponto\t" << s.t << L'\t' << s.v << L'\t' << s.m << L"\n";
	const std::wstring f = LogDir() + L"\\" + q.file;
	if (FILE *t = _wfopen((f + L".novo").c_str(), L"wb")) {
		const std::string u = U8(o.str());
		const bool ok = fwrite(u.data(), 1, u.size(), t) == u.size();
		if (!fclose(t) && ok) MoveFileExW((f + L".novo").c_str(), f.c_str(), MOVEFILE_REPLACE_EXISTING);
	}
}
static void LogsRead()
{
	logsRead = true;
	logs.clear();
	std::vector<std::wstring> fs;
	WIN32_FIND_DATAW d;
	HANDLE h = FindFirstFileW((LogDir() + L"\\*.txt").c_str(), &d);
	if (h != INVALID_HANDLE_VALUE) { do fs.push_back(d.cFileName); while (FindNextFileW(h, &d)); FindClose(h); }
	std::sort(fs.rbegin(), fs.rend());
	if (fs.size() > 60) fs.resize(60);
	for (auto &f : fs) {
		if (liveSince && f == logNow.file) continue;
		FILE *t = _wfopen((LogDir() + L"\\" + f).c_str(), L"rb");
		if (!t) continue;
		std::string u;
		char b[8192];
		for (size_t n; (n = fread(b, 1, sizeof b, t)) > 0;) u.append(b, n);
		fclose(t);
		LiveLog q;
		q.file = f;
		std::wstringstream in(W(u));
		for (std::wstring l; std::getline(in, l);) {
			std::vector<std::wstring> v;
			std::wstringstream p(l);
			for (std::wstring w; std::getline(p, w, L'\t');) v.push_back(w);
			v.resize(9);
			auto n = [&](int i) { return _wtoi(v[i].c_str()); };
			if (v[0] == L"ponto") q.s.push_back({n(1), n(2), n(3)});
			else if (v[0] == L"evento") q.ev.push_back({min(7, max(0, n(1))), v[4], n(3), v[5], _wtoi64(v[2].c_str())});
			else if (v[0] == L"inicio") q.a = _wtoi64(v[1].c_str());
			else if (v[0] == L"titulo") q.title = v[1];
			else if (v[0] == L"duracao") q.len = n(1);
			else if (v[0] == L"chat") { int *c[] = {&q.c.msgs, &q.c.people, &q.c.mods, &q.c.subs, &q.c.gifts, &q.c.bits, &q.c.raids, &q.c.raiders}; for (int i = 0; i < 8; i++) *c[i] = n(i + 1); }
			else if (v[0] == L"livepix") { q.n.pixState = n(1); q.n.pixN = n(2); q.n.pixCents = _wtoi64(v[3].c_str()); }
			else if (v[0] == L"superchat") { q.n.ytState = n(1); q.n.scN = n(2); q.n.scSum = _wtoi64(v[3].c_str()) / 100.; q.n.members = n(4); q.n.scCur = v[5]; }
			else if (v[0] == L"seguidores") { q.fol0 = n(1); q.fol1 = n(2); }
		}
		if (q.a) logs.push_back(q);
	}
}
// A live de agora, com os números deste segundo.
static LiveLog DashLog()
{
	if (dashSel >= 0 && dashSel < (int)logs.size()) return logs[dashSel];
	LiveLog q = logNow;
	q.c = ChatTotals();
	q.n = NumGet();
	q.ev = ChatEvents();
	q.fol1 = dashFol;
	if (liveSince) q.len = (int)((GetTickCount64() - liveSince) / 1000);
	return q;
}
static LiveLog byeLog; // o resumo que sobe quando a live acaba
static bool byeOn;
static double byeUp;
static void DashTick()
{
	static ULONGLONG was, ask, smp, save, paint;
	static bool test;
	const ULONGLONG now = GetTickCount64();
#ifdef FYW_MEDIR
	if (const wchar_t *p = _wgetenv(L"FYW_LIVE")) { static const ULONGLONG t0 = now; liveSince = now - t0 < (ULONGLONG)_wtoi(p) * 1000 ? t0 : 0; } // nos testes, uma live de mentira por alguns segundos
#endif
	const bool dash = Shown(PG_DASH, -1) && !Away(), seen = dash || (HelloOn() && !Away());
	NumWant(liveSince || seen);
	if (liveSince && liveSince != was) {
		was = liveSince;
		test = liveTest;
		if (!test) ChatAuto();
		logNow = {};
		logNow.a = _time64(nullptr);
		logNow.title = cfg.title;
		logNow.fol0 = dashFol;
		tm q{};
		_localtime64_s(&q, &logNow.a);
		wchar_t b[40];
		wcsftime(b, 40, L"%Y%m%d-%H%M%S.txt", &q);
		logNow.file = b;
		ChatZero();
		NumZero(logNow.a);
		dashSel = -1;
		selA = selB = 0;
		smp = ask = 0;
		save = now;
	}
	auto keep = [&] { LiveLog q = logNow; q.c = ChatTotals(); q.n = NumGet(); q.ev = ChatEvents(); q.fol1 = dashFol; LogSave(q); };
	if (!liveSince && was) {
		logNow.len = (int)((now - was) / 1000);
		was = 0;
		if (!test) { keep(); LogsRead(); dashSel = logs.empty() ? -1 : 0; if (logNow.len >= (testing ? 3 : 60)) { byeLog = logs.empty() ? logNow : logs[0]; byeOn = true; byeUp = 0; Redraw(); } }
		selA = selB = 0;
	}
	static bool folWas;
	const bool fol = FolShown();
	if (fol && !folWas) ask = 0; // acabou de entrar na live: busca o número já
	folWas = fol;
	if ((liveSince || seen || fol) && !cfg.twPass.empty() && now - ask > (testing ? 2000u : liveSince ? 30000u : 60000u)) {
		ask = now;
		TwJob j;
		j.kind = TW_NOW;
		j.pass = cfg.twPass;
		TwAsk(wnd, j);
	}
	if (cfg.twPass.empty()) dashTw = dashFol = -1;
	if (liveSince && now - smp >= (testing ? 1000u : 15000u)) {
		smp = now;
		logNow.len = (int)((now - liveSince) / 1000);
		if (logNow.fol0 < 0) logNow.fol0 = dashFol;
		logNow.s.push_back({logNow.len, DashView(), ChatTotals().msgs});
		if (!test && now - save >= (testing ? 3000u : 60000u)) { save = now; keep(); }
	}
	if ((dash || (seen && liveSince)) && now - paint >= 1000) { paint = now; Redraw(); }
}

struct Per { int avg = -1, top = -1, low = -1, topAt = 0, msgs = 0; };
static Per PerOf(const LiveLog &q, float a, float b)
{
	Per p;
	long long all = 0;
	int n = 0, m0 = 0, m1 = 0;
	for (auto &s : q.s) {
		if (s.t < a) { m0 = m1 = s.m; continue; }
		if (s.t > b) break;
		m1 = s.m;
		if (s.v < 0) continue;
		all += s.v;
		n++;
		if (s.v > p.top) { p.top = s.v; p.topAt = s.t; }
		if (p.low < 0 || s.v < p.low) p.low = s.v;
	}
	if (n) p.avg = (int)((all + n / 2) / n);
	p.msgs = max(0, m1 - m0);
	return p;
}
static std::wstring Or(int v) { return v < 0 ? L"–" : Num(v); }
// O número anda até o valor novo, em vez de pular.
static std::wstring Roll(const std::wstring &id, long long v)
{
	if (v < 0) return L"–";
	if (dashSel >= 0 || v > 9000000) return Num(v);
	return Num(llroundf(Anim(L"conta" + id, (float)v, 700)));
}
// Uma cor de destaque que sempre aparece em cima do bloco.
static DWORD Ink() { return Contrast(A().bg, M().panel | 0xFF000000) >= 1.8f ? A().bg : M().text; }
static float Nice(float v) { float p = powf(10, floorf(log10f(max(v, 1.f)))), q = v / p; return (q <= 1 ? 1 : q <= 2 ? 2 : q <= 4 ? 4 : q <= 6 ? 6 : 10) * p; }

static void DashChart(RectF R, const LiveLog &q)
{
	Dye dye(L"d3");
	Panel(R);
	const float x = R.X + 22, w = R.Width - 44;
	float y = R.Y + 16;
	const bool one = w >= 600;
	Txt(dashMet ? L"Mensagens" : L"Pessoas na live", RectF(x, y, one ? w - 440 : w, 36), 20, SEMI, M().text);
	if (!one) y += 42;
	Seg(L"dmet", RectF(one ? x + w - 432 : x, y, 196, 36), {L"Pessoas", L"Mensagens"}, dashMet, [](int i) { dashMet = i; Redraw(); });
	Seg(L"dspan", RectF(one ? x + w - 228 : x + 204, y, 228, 36), {L"Live toda", L"1 h", L"15 min"}, dashSpan, [](int i) { dashSpan = i; selA = selB = 0; Redraw(); });
	y += 46;
	const float end = (float)max(q.len, 60), beg = dashSpan ? max(0.f, end - (dashSpan == 1 ? 3600 : 900)) : 0;
	const bool pick = fabsf(selB - selA) > (end - beg) * .01f;
	const float pa = pick ? min(selA, selB) : beg, pb = pick ? max(selA, selB) : end;
	const Per p = PerOf(q, pa, pb);
	// Em mensagens, os números de cima também são de mensagens.
	int hot = -1;
	if (dashMet) {
		std::map<int, int> per;
		int was = 0, best = 0;
		for (auto &s : q.s) { if (s.t >= pa && s.t <= pb) per[s.t / 300] += max(0, s.m - was); was = s.m; }
		for (auto &m : per) if (m.second > best) { best = m.second; hot = m.first * 300; }
	}
	const float mins = max(1.f, (pb - pa) / 60);
	const wchar_t *N[] = {dashMet ? L"Mensagens" : L"Média de pessoas", dashMet ? L"Por minuto" : L"Pico", dashMet ? L"Chat mais agitado" : L"Mínimo", dashMet ? L"Média de pessoas" : L"Mensagens"};
	const std::wstring V[] = {dashMet ? Num(p.msgs) : Or(p.avg), dashMet ? Num(lroundf(p.msgs / mins)) : Or(p.top), dashMet ? (hot < 0 || !q.a ? L"–" : DayTime(q.a + hot)) : Or(p.low), dashMet ? Or(p.avg) : Num(p.msgs)};
	for (int i = 0; i < 4; i++) {
		RectF c(x + i * w / 4, y, w / 4 - 8, 52);
		Txt(V[i], RectF(c.X, c.Y, c.Width, 32), 26, REG, M().text);
		Txt(i == 1 && !dashMet && p.top >= 0 && q.a ? Tr(N[i]) + L", " + DayTime(q.a + p.topAt) : N[i], RectF(c.X, c.Y + 32, c.Width, 18), 13, REG, M().soft);
	}
	y += 62;
	// O período escolhido fica escrito, com um botão para voltar.
	const float cap = 22;
	if (pick && q.a) {
		Txt(DayTime(q.a + (int)pa) + L" – " + DayTime(q.a + (int)pb), RectF(x, y, w - 120, cap), 13, SEMI, M().text);
		RectF b(x + w - 112, y - 3, 112, 28);
		Fill(b, 14, M().raised);
		Hover(L"dlimpa", b, 14);
		Txt(L"Ver tudo", b, 13, SEMI, M().text, 1);
		Ring(L"dlimpa", b, 14);
		Add(L"dlimpa", b, [] { selA = selB = 0; Redraw(); });
	} else Txt(L"Arraste no gráfico para ver só um período.", RectF(x, y, w, cap), 13, REG, M().soft);
	y += cap + 8;
	RectF g(x + 40, y, w - 44, R.GetBottom() - y - 38);
	if (g.Height < 40) return;
	// Barras de mensagens: uma a cada pedaço do tempo.
	const int bins = max(6, min(48, (int)(g.Width / 16)));
	std::vector<int> bar(bins, 0);
	float top = 0;
	if (dashMet) {
		int was = 0;
		for (auto &s : q.s) {
			if (s.t >= beg && s.t <= end) bar[min(bins - 1, (int)((s.t - beg) / (end - beg) * bins))] += max(0, s.m - was);
			was = s.m;
		}
		for (int b : bar) top = max(top, (float)b);
	} else for (auto &s : q.s) if (s.t >= beg && s.t <= end) top = max(top, (float)s.v);
	const bool none = q.s.empty() || (!dashMet && PerOf(q, beg, end).avg < 0);
	top = Nice(max(top, 4.f));
	const DWORD line = Fade(M().soft, .22f), ink = Ink();
	for (int i = 0; i <= 2; i++) {
		const float ly = g.GetBottom() - g.Height * i / 2;
		Fill(RectF(g.X, ly - .5f, g.Width, 1), 0, line);
		if (!none) Txt(Num((int)(top * i / 2)), RectF(x - 6, ly - 9, 40, 18), 12, REG, M().soft, 2);
	}
	if (none) {
		const wchar_t *t = !liveSince && dashSel < 0 ? L"O gráfico começa quando você entrar ao vivo." : !dashMet && cfg.twPass.empty() && dashSel < 0 ? L"Entre com a Twitch para contar as pessoas." : dashSel >= 0 ? L"Esta live não tem esse número guardado." : L"Os números ainda não chegaram. Podem demorar alguns minutos.";
		Txt(t, RectF(g.X + 10, g.Y + g.Height / 2 - 34, g.Width - 20, 24), 14, REG, M().soft, 1);
		return;
	}
	auto X = [&](float t) { return g.X + (t - beg) / (end - beg) * g.Width; };
	auto Y = [&](float v) { return g.GetBottom() - v / top * g.Height; };
	std::wstring had;
	for (int i = 0; i <= 4; i++) {
		const float t = beg + (end - beg) * i / 4, w4 = 60;
		if (had == DayTime(q.a + (long long)t)) continue; // live curta: não repete o mesmo horário
		had = DayTime(q.a + (long long)t);
		Txt(DayTime(q.a + (long long)t), RectF(i == 0 ? g.X : i == 4 ? g.GetRight() - w4 : X(t) - w4 / 2, g.GetBottom() + 8, w4, 18), 12, REG, M().soft, i == 0 ? 0 : i == 4 ? 2 : 1);
	}
	if (pick) Fill(RectF(X(max(pa, beg)), g.Y, X(min(pb, end)) - X(max(pa, beg)), g.Height), 6, Fade(ink, .16f));
	const bool over = hoverId == L"corgraf" && dragId.empty();
	const float mx = min(g.GetRight(), max(g.X, hostOn ? (dashMx - hostX) / hostS : dashMx)), mt = beg + (mx - g.X) / g.Width * (end - beg);
	std::wstring say;
	float sx = mx, sy = g.Y + 20;
	if (dashMet) {
		const float bw = g.Width / bins;
		for (int i = 0; i < bins; i++) {
			const float bh = max(bar[i] ? 3.f : 0.f, bar[i] / top * g.Height);
			const bool on = over && mx >= g.X + i * bw && mx < g.X + (i + 1) * bw;
			if (bh > 0) Fill(RectF(g.X + i * bw + 1.5f, g.GetBottom() - bh, bw - 3, bh), min(4.f, bw / 3), on || !over ? ink : Fade(ink, .5f));
			if (on) { say = DayTime(q.a + (long long)(beg + (end - beg) * i / bins)) + L"   " + Num(bar[i]); sx = g.X + (i + .5f) * bw; sy = g.GetBottom() - bh; }
		}
	} else {
		std::vector<PointF> l;
		auto flush = [&] {
			if (l.size() == 1) Fill(RectF(l[0].X - 2, l[0].Y - 2, 4, 4), 2, ink);
			if (l.size() > 1) {
				GraphicsPath f;
				f.AddLines(l.data(), (int)l.size());
				f.AddLine(l.back(), PointF(l.back().X, g.GetBottom()));
				f.AddLine(PointF(l.back().X, g.GetBottom()), PointF(l[0].X, g.GetBottom()));
				f.CloseFigure();
				LinearGradientBrush b(PointF(0, g.Y - 1), PointF(0, g.GetBottom() + 1), Color(Fade(ink, .34f)), Color(Fade(ink, .02f)));
				G->FillPath(&b, &f);
				Pen n(Color(ink), 2.4f);
				n.SetLineJoin(LineJoinRound);
				n.SetStartCap(LineCapRound);
				n.SetEndCap(LineCapRound);
				G->DrawLines(&n, l.data(), (int)l.size());
			}
			l.clear();
		};
		// Muitos pontos num pixel só: fica o maior.
		const Smp *best = nullptr;
		float far_ = 1e9f;
		for (auto &s : q.s) {
			if (s.t < beg || s.t > end) continue;
			if (s.v < 0) { flush(); continue; }
			const PointF c(X((float)s.t), Y((float)s.v));
			if (!l.empty() && c.X - l.back().X < 1) l.back().Y = min(l.back().Y, c.Y);
			else l.push_back(c);
			if (fabsf(s.t - mt) < far_) { far_ = fabsf(s.t - mt); best = &s; }
		}
		flush();
		auto dot = [&](float cx, float cy) { Fill(RectF(cx - 6, cy - 6, 12, 12), 6, M().panel | 0xFF000000); Fill(RectF(cx - 4, cy - 4, 8, 8), 4, ink); };
		if (p.top > 0 && p.topAt >= beg) dot(X((float)p.topAt), Y((float)p.top));
		if (over && best) {
			sx = X((float)best->t);
			sy = Y((float)best->v);
			Fill(RectF(sx - .5f, g.Y, 1, g.Height), 0, M().soft);
			dot(sx, sy);
			say = DayTime(q.a + best->t) + L"   " + Num(best->v);
		}
	}
	{
		// A média do período, como uma linha tracejada.
		float av = p.avg > 0 ? (float)p.avg : 0;
		if (dashMet) { const int last = max(1, min(bins, (int)ceilf((min((float)q.len, end) - beg) / (end - beg) * bins))); av = 0; for (int b : bar) av += b; av /= last; }
		if (av > 0 && av < top) {
			const float ly = Y(av);
			Pen d(Color(Fade(ink, .8f)), 1.4f);
			REAL gap[] = {3, 4};
			d.SetDashPattern(gap, 2);
			G->DrawLine(&d, g.X, ly, g.GetRight(), ly);
			const std::wstring t = Tr(L"Média") + L" " + Num(lroundf(av));
			const float w2 = TextW(t, 12, SEMI) + 16;
			const RectF c(g.GetRight() - w2, max(g.Y, ly - 26), w2, 22);
			Fill(c, 11, M().panel | 0xFF000000);
			rawText = true;
			Txt(t, c, 12, SEMI, M().text, 1);
			rawText = false;
		}
	}
	if (over && !say.empty()) {
		const float tw = TextW(say, 13, SEMI) + 24;
		RectF t(min(g.GetRight() - tw, max(g.X, sx - tw / 2)), max(g.Y - 6, sy - 40), tw, 30);
		Fill(t, 10, M().text);
		Txt(say, t, 13, SEMI, M().panel | 0xFF000000, 1);
	}
	// O nome começa com "cor" para ter a mira e valer desde o primeiro clique.
	static bool drag;
	if (Bare(dragId) != L"corgraf") drag = false;
	Hit h{RectF(g.X, g.Y - 6, g.Width, g.Height + 34), nullptr, nullptr, 0, L"corgraf"};
	h.grab = [g, beg, end](float mx, float) {
		const float t = beg + (min(g.GetRight(), max(g.X, mx)) - g.X) / g.Width * (end - beg);
		if (!drag) { selA = t; drag = true; }
		selB = t;
		Redraw();
	};
	hits.push_back(h);
}

static void DashStats(RectF r, const LiveLog &q, int cols)
{
	const NumSum &n = q.n;
	const bool past = dashSel >= 0;
	struct Card { const wchar_t *icon, *name; std::wstring v, sub; int link; } C[] = {
		{L"\uE735", L"Subs", Num(q.c.subs), L"Twitch", 0},
		{L"\uE7B8", L"Subs de presente", Num(q.c.gifts), L"Twitch", 0},
		{L"\uE945", L"Bits", Num(q.c.bits), L"Twitch", 0},
		{L"\uE7C1", L"Raids", Num(q.c.raids), q.c.raiders ? L"+" + Num(q.c.raiders) + L" " + Tr(L"pessoas") : L"Twitch", 0},
		{L"\uE8C7", L"LivePix", Num(n.pixN), Money(n.pixCents), n.pixState},
		{L"\uE8F2", L"Super Chat", Num(n.scN), Money((long long)llround(n.scSum * 100), n.scCur), n.ytState},
		{L"\uE716", L"Pessoas no chat", Num(q.c.people), L"Falaram na live", 0},
		{L"\uEA18", L"Mods no chat", Num(q.c.mods), L"Falaram na live", 0}};
	static const wchar_t *ST[] = {L"Conectar", L"Conectando", L"", L"Chave recusada", L"Sem resposta", L"Sem live agora", L"Canal não encontrado"};
	const int rows = 8 / cols;
	const float g = Gap(), w = (r.Width - g * (cols - 1)) / cols, h = (r.Height - g * (rows - 1)) / rows;
	Dye dye(L"d4");
	for (int i = 0; i < 8; i++) {
		RectF c(r.X + (i % cols) * (w + g), r.Y + (i / cols) * (h + g), w, h);
		const bool out = i == 4 || i == 5, hot = i == 4 && !Glass(); // o dinheiro ganha a cor de destaque
		if (hot || hostOn) Fill(c, cfg.tight ? 10.f : 22.f, hot ? A().bg : M().block);
		else Panel(c);
		const DWORD fg = hot ? A().fg : M().text, sf = hot ? Mix(A().fg, A().bg, .2f) : M().soft;
		const float ix = c.X + 16;
		// O nome inteiro vale mais que o desenho: se não couberem os dois, fica o nome.
		const bool pic = TextW(C[i].name, 13, SEMI) + 4 <= w - 51;
		if (pic) Icon(C[i].icon, RectF(ix, c.Y + 13, 18, 18), 15, sf);
		Txt(C[i].name, pic ? RectF(ix + 25, c.Y + 12, w - 51, 20) : RectF(ix, c.Y + 12, w - 22, 20), !pic && TextW(C[i].name, 13, SEMI) > w - 22 ? 12.f : 13.f, SEMI, sf);
		if (out && !past && !C[i].link) {
			RectF b(ix, c.GetBottom() - 48, min(w - 32, 124.f), 34);
			const std::wstring id = L"dcon" + std::to_wstring(i);
			Fill(b, 17, hot ? A().fg : M().raised);
			Hover(id, b, 17);
			Txt(L"Conectar", b, 14, SEMI, hot ? A().bg : M().text, 1);
			Ring(id, b, 17);
			Add(id, b, [] { dashLink = true; Redraw(); });
			continue;
		}
		const float vy = c.Y + 34, vh = max(26.f, h - 34 - 26);
		Txt(C[i].v, RectF(ix, vy, w - 32, vh), min(32.f, vh * .92f), REG, fg);
		// Pontinhos: em que pedaço da live aquilo aconteceu, do começo (esquerda) até o fim.
		static const int KIND[] = {1 << EV_SUB | 1 << EV_RESUB, 1 << EV_GIFT, 1 << EV_BITS, 1 << EV_RAID, 1 << EV_PIX, 1 << EV_SUPER, 0, 0};
		const float used = TextW(C[i].v.c_str(), min(32.f, vh * .92f), REG) + 14, room = w - 32 - used;
		const int cols2 = min(12, (int)(room / 8));
		if (cols2 >= 5 && vh >= 30 && q.a) {
			int n2[12] = {}, top = 0;
			for (auto &e : q.ev) if (KIND[i] >> e.kind & 1) {
				int &b = n2[max(0, min(cols2 - 1, (int)((e.at - q.a) * cols2 / max(q.len, 60))))];
				top = max(top, ++b);
			}
			const float dx = c.GetRight() - 16 - cols2 * 8 + 3, dy = vy + vh / 2 + 11;
			const DWORD ink = hot ? A().fg : Ink();
			for (int k = 0; top && k < cols2; k++) {
				const int up = top > 4 ? (n2[k] * 4 + top - 1) / top : n2[k];
				for (int j = 0; j < max(1, up); j++) Fill(RectF(dx + k * 8, dy - j * 8, 5, 5), 2.5f, up ? ink : Fade(sf, .3f));
			}
		}
		Txt(out && !past && C[i].link != 2 ? std::wstring(ST[min(6, max(0, C[i].link))]) : C[i].sub, RectF(ix, c.GetBottom() - 27, w - 32, 18), 13, REG, sf);
	}
}

static void DashEvents(RectF R, const LiveLog &q)
{
	Dye dye(L"d5");
	Panel(R);
	Txt(dashSel >= 0 ? L"Aconteceu na live" : L"Acontecendo agora", RectF(R.X + 20, R.Y + 14, R.Width - 40, 26), 18, SEMI, M().text);
	static const wchar_t *IC[] = {L"\uE735", L"\uE735", L"\uE7B8", L"\uE7C1", L"\uE945", L"\uE8C7", L"\uE8F2", L"\uE77B"};
	static const wchar_t *NM[] = {L"Sub novo", L"Renovou o sub", L"Subs de presente", L"Raid", L"Bits", L"LivePix", L"Super Chat", L"Virou membro"};
	RectF v(R.X + 12, R.Y + 48, R.Width - 24, R.Height - 58);
	if (q.ev.empty()) { Txt(L"Subs, presentes, raids, bits, LivePix e Super Chats aparecem aqui na hora.", RectF(v.X + 8, v.Y, v.Width - 16, v.Height), 13, REG, M().soft, 0, true); return; }
	const int fit = max(1, (int)((v.Height + 6) / 56));
	float y = v.Y;
	for (int i = (int)q.ev.size() - 1; i >= 0 && i >= (int)q.ev.size() - fit; i--, y += 56) {
		const LiveEv &e = q.ev[i];
		RectF c(v.X, y, v.Width, 50);
		// Cada tipo tem a sua cor, para achar de longe.
		static const DWORD CO[] = {0xFF8B6CF6, 0xFF8B6CF6, 0xFFE8509E, 0xFFF08A24, 0xFF3B82F6, 0xFF12A594, 0xFFE5484D, 0xFF30A46C};
		const DWORD co = CO[e.kind];
		if (!Lean()) Fill(c, 14, M().block);
		RectF b(c.X + 6, c.Y + 5, 40, 40);
		Fill(b, 20, Fade(co, DarkMode() ? .24f : .15f));
		Icon(IC[e.kind], b, 17, Mix(co, DarkMode() ? 0xFFFFFFFF : 0xFF000000, DarkMode() ? .3f : .15f));
		const std::wstring val = e.kind == EV_PIX ? Money(e.n) : e.kind == EV_SUPER ? e.text : e.n > (e.kind == EV_BITS || e.kind == EV_RAID ? 0 : 1) ? Num(e.n) : L"";
		const float vw = val.empty() ? 0 : TextW(val, 15, SEMI) + 10, tx = c.X + 52, tw = c.Width - 66 - max(vw, 46.f);
		rawText = true;
		Txt(e.who, RectF(tx, c.Y + 6, tw, 20), 14, SEMI, M().text);
		if (vw > 0) Txt(val, RectF(c.GetRight() - 14 - vw, c.Y + 6, vw, 20), 15, SEMI, M().text, 2);
		std::wstring d = Tr(NM[e.kind]);
		if (e.kind == EV_PIX && !e.text.empty()) d += L": " + e.text;
		Txt(d, RectF(tx, c.Y + 26, tw, 18), 13, REG, M().soft);
		Txt(DayTime(e.at), RectF(c.GetRight() - 64, c.Y + 26, 50, 18), 12, REG, M().soft, 2);
		rawText = false;
	}
}

static void DashHealth(RectF R)
{
	Dye dye(L"d6");
	Panel(R);
	Txt(L"Saúde da live", RectF(R.X + 20, R.Y + 14, R.Width - 40, 26), 18, SEMI, M().text);
	const float lost = LostNow(), good = max(0.f, 100 - lost), room = R.Height - 62, d = min(min(room, 200.f), max(78.f, R.Width - 184));
	RectF c(R.X + 22, R.Y + 48 + (room - d) / 2, d - 2, d - 2);
	const DWORD state = lost >= 5 ? M().live : lost >= .5f ? M().warn : Ink();
	Pen back(Color(M().raised), 11), front(Color(state), 11);
	front.SetStartCap(LineCapRound);
	front.SetEndCap(LineCapRound);
	RectF arc(c.X + 6, c.Y + 6, c.Width - 12, c.Height - 12);
	G->DrawEllipse(&back, arc);
	if (good > 0) G->DrawArc(&front, arc, -90, min(359.9f, 3.6f * good));
	Txt((lost >= .5f ? std::to_wstring((int)good) : std::wstring(L"100")) + L"%", RectF(c.X, c.Y + c.Height / 2 - 20, c.Width, 24), 18, SEMI, M().text, 1);
	Txt(L"Entregue", RectF(c.X + 14, c.Y + c.Height / 2 + 3, c.Width - 28, 16), 11, REG, M().soft, 1);
	const Use u = UseNow(cfg.useApp);
	NetWatch();
	float up = 0, down = 0, mb = 0, lo = 0;
	NetUse(up, down);
	const bool live = NetLive(mb, lo);
	const Qual ql = LiveQual();
	const float fps = FpsNow();
	struct Bar { const wchar_t *t; std::wstring v; float p; int bad; } B[] = {
		{L"CPU", std::to_wstring((int)lroundf(u.cpu)) + L"%", u.cpu / 100, u.cpu >= 90 ? 2 : u.cpu >= 75 ? 1 : 0},
		{L"GPU", u.gpu < 0 ? std::wstring(L"—") : std::to_wstring((int)lroundf(u.gpu)) + L"%", u.gpu / 100, u.gpu >= 97 ? 2 : u.gpu >= 90 ? 1 : 0},
		{L"Quadros", std::to_wstring((int)lroundf(fps)) + L" fps", fps / max(1, ql.fps), 0},
		{L"Internet", NetMs() == -2 ? Tr(L"Caiu") : Mbps(live ? mb : up), live ? mb * 1000 / max(1, ql.kbps) : 0, NetMs() == -2 || lo >= 5 ? 2 : lo >= .5f ? 1 : 0}};
	const float x = c.GetRight() + 22, w = (R.GetRight() - 20 - x - 16) / 2, h = d / 2;
	for (int i = 0; i < 4; i++) {
		RectF q(x + (i % 2) * (w + 16), c.Y + (i / 2) * h + (h - 40) / 2, w, 40);
		if (i == 2 && TextW(B[i].t, 12, REG) + TextW(B[i].v, 13, SEMI) + 8 > w) B[i].v = std::to_wstring((int)lroundf(fps)); // apertado: fica só o número
		const float vw = TextW(B[i].v, 13, SEMI) + 4, room = w - vw - 4;
		const wchar_t *t = i == 3 && TextW(B[i].t, 12, REG) > room ? L"Rede" : B[i].t;
		const float tw = TextW(t, 12, REG) + 2;
		Txt(t, RectF(q.X, q.Y, w - vw, 18), tw > room ? max(9.f, 12 * room / tw) : 12.f, REG, M().soft);
		Txt(B[i].v, RectF(q.X + w - vw, q.Y, vw, 18), 13, SEMI, M().text, 2);
		Fill(RectF(q.X, q.Y + 24, w, 10), 5, M().raised);
		const float p = Anim(L"dbar" + std::to_wstring(i), min(1.f, max(0.f, B[i].p)), 500);
		if (p > .01f) Fill(RectF(q.X, q.Y + 24, max(10.f, w * p), 10), 5, B[i].bad == 2 ? M().live : B[i].bad ? M().warn : Ink());
	}
}

// A imagem da câmera é uma janela do OBS: cabe inteira no espaço, no formato dela mesma.
static void DashCamAt(RectF r)
{
	if (!cfg.camOn) {
		Fill(r, 14, M().block);
		Txt(L"Webcam desligada", RectF(r.X, r.Y + r.Height / 2 - 40, r.Width, 24), 15, SEMI, M().soft, 1);
		Button(L"dligar", RectF(r.X + r.Width / 2 - 70, r.Y + r.Height / 2 - 6, 140, 42), L"Ligar", 1, CamToggle);
		return;
	}
	const float a = CamRaw(), w = min(r.Width, r.Height * a), h = w / a;
	const RectF q(r.X + (r.Width - w) / 2, r.Y + (r.Height - h) / 2, w, h);
	Fill(q, 14, M().block);
	if (dashView.Contains(q)) { preRect[4] = q; preVisible[4] = true; }
}
static void DashCam(RectF R)
{
	Dye dye(L"d1");
	Panel(R);
	Txt(L"Câmera", RectF(R.X + 20, R.Y + 10, R.Width - 140, 32), 18, SEMI, M().text);
	RoundIcon(L"dcheia", RectF(R.GetRight() - 44, R.Y + 10, 32, 32), L"\uE740", [] { dashFull = true; StartFade(); Redraw(); });
	RoundIcon(L"dcam", RectF(R.GetRight() - 82, R.Y + 10, 32, 32), L"\uE714", CamToggle, !cfg.camOn);
	DashCamAt(RectF(R.X + 12, R.Y + 50, R.Width - 24, R.Height - 62));
}
// A câmera na janela inteira, com o principal para ajustar embaixo.
static void DashBig(RectF a)
{
	const float e = Gap();
	const bool two = a.Width < 1240;
	const float bh = two ? 146.f : 84.f;
	dashView = a;
	Dye dye(L"d1");
	DashCamAt(RectF(a.X, a.Y, a.Width, a.Height - bh - e));
	RectF f(a.X, a.GetBottom() - bh, a.Width, bh);
	Panel(f);
	const float x = f.X + 16;
	float y = f.Y + 20;
	Seg(L"dfundo", RectF(x, y, 330, 44), {L"Normal", L"Desfocado", L"Recortado"}, cfg.bgMode, [](int i) { BackSet(i); Redraw(); });
	const float right = f.GetRight() - 16 - 120 - 10 - 160;
	Button(L"dsai", RectF(f.GetRight() - 136, y - 1, 120, 46), L"Fechar", 1, [] { dashFull = false; StartFade(); Redraw(); });
	Button(L"dmais", RectF(right, y - 1, 160, 46), L"Mais ajustes", 0, [] { dashFull = false; Go(PG_CAM); });
	float sx = x + 354, end = right - 24;
	if (two) { sx = x + 8; end = f.GetRight() - 24; y += 68; }
	static const wchar_t *N[] = {L"Luz", L"Contraste", L"Cor"};
	const float w = (end - sx - 40) / 3;
	for (int i = 0; i < 3; i++) {
		const float q = sx + i * (w + 20);
		Txt(N[i], RectF(q, y - 8, w, 18), 13, SEMI, M().soft);
		Txt((cfg.fil[i] > 0 ? L"+" : L"") + std::to_wstring(cfg.fil[i]), RectF(q, y - 8, w, 18), 13, SEMI, M().text, 2);
		Slider(L"dfil" + std::to_wstring(i), RectF(q, y + 14, w, 28), (cfg.fil[i] + 100) / 200.f, [i](float v) { const int n = (int)lroundf(v * 200 - 100); cfg.fil[i] = abs(n) < 5 ? 0 : n; ApplyFilters(); });
	}
}
static void DashSound(RectF R)
{
	Dye dye(L"d2");
	Panel(R);
	Txt(L"Som", RectF(R.X + 20, R.Y + 10, R.Width - 80, 32), 18, SEMI, M().text);
	RoundIcon(L"dsom", RectF(R.GetRight() - 44, R.Y + 10, 32, 32), L"\uE713", [] { Go(PG_SOUND); });
	SoundList(RectF(R.X + 12, R.Y + 50, R.Width - 24, R.Height - 62), false);
}

static void MenuLives()
{
	MenuB b;
	b.add(b.m, L"Agora", [] { dashSel = -1; selA = selB = 0; Redraw(); }, dashSel < 0);
	if (!logs.empty()) { b.line(); b.head(L"Lives passadas"); }
	for (int i = 0; i < (int)logs.size() && i < 30; i++) b.add(b.m, DayTime(logs[i].a, true) + L"   " + Span(logs[i].len), [i] { dashSel = i; selA = selB = 0; Redraw(); }, dashSel == i);
	b.show();
}
static std::wstring MeName();
static const wchar_t *Hello()
{
	SYSTEMTIME t;
	GetLocalTime(&t);
	return t.wHour >= 5 && t.wHour < 12 ? L"Bom dia" : t.wHour >= 12 && t.wHour < 18 ? L"Boa tarde" : L"Boa noite";
}
static float DashHead(RectF r, const LiveLog &q, bool row)
{
	const bool past = dashSel >= 0;
	const float lw = row ? r.Width * .36f : r.Width;
	const std::wstring hi = past ? DayTime(q.a, true) : Tr(Hello()) + (MeName().empty() ? L"" : L", " + MeName());
	rawText = true;
	Txt(hi, RectF(r.X + 8, r.Y + 4, lw - 16, 46), 34, REG, M().text);
	rawText = false;
	const std::wstring st = past ? Span(q.len) + (q.title.empty() ? L"" : L"   " + q.title) : liveSince ? std::wstring(liveTest ? L"Testando há " : L"Ao vivo há ") + Clock(liveSince) : L"Fora do ar";
	float x = r.X + 10;
	const float y = r.Y + 56;
	if (!past) { Fill(RectF(x, y + 14, 9, 9), 4.5f, liveSince ? M().live : M().faint); x += 18; }
	const wchar_t *pick = past ? L"Lives passadas" : L"Agora";
	const float pw = TextW(pick, 14, SEMI) + 58, tw = max(20.f, min(TextW(st, 15, SEMI) + 4, lw - pw - 70 - (x - r.X)));
	Txt(st, RectF(x, y, tw, 36), 15, SEMI, M().soft);
	x += tw + 14;
	RectF b(x, y, pw, 36);
	Fill(b, 18, M().raised);
	Hover(L"dqual", b, 18);
	Txt(pick, RectF(b.X + 18, b.Y, pw - 40, 36), 14, SEMI, M().text);
	Icon(L"\uE70D", RectF(b.GetRight() - 32, b.Y, 18, 36), 11, M().text);
	Ring(L"dqual", b, 18);
	Add(L"dqual", b, [] { if (!logsRead) LogsRead(); MenuLives(); });
	RoundIcon(L"dliga", RectF(b.GetRight() + 8, y, 36, 36), L"\uE71B", [] { dashLink = !dashLink; Redraw(); });
	const Per p = PerOf(q, 0, 1e9f);
	const int now = DashView(), more = q.fol0 >= 0 && q.fol1 >= 0 ? q.fol1 - q.fol0 : 0;
	const wchar_t *N[] = {past ? L"Média de pessoas" : L"Pessoas agora", L"Pico de pessoas", L"Mensagens", L"Seguidores"}, *I[] = {L"\uE716", L"\uE9D2", L"\uE8BD", L"\uEB51"};
	const std::wstring V[] = {Roll(L"agora", past ? p.avg : now), Roll(L"pico", past ? p.top : max(p.top, now)), Roll(L"msg", q.c.msgs), Roll(L"seg", q.fol1)};
	const float sx = row ? r.X + lw : r.X + 10, sy = row ? r.Y + 6 : r.Y + 104, w = (r.GetRight() - sx) / 4;
	for (int i = 0; i < 4; i++) {
		RectF c(sx + i * w, sy, w - 10, 84);
		Txt(V[i], RectF(c.X, c.Y, c.Width, 52), 46, REG, M().text);
		if (i == 3 && more) {
			const std::wstring t = (more > 0 ? L"+" : L"") + Num(more);
			const float vx = c.X + TextW(V[i], 46, REG) + 8, vw = TextW(t, 13, SEMI) + 18;
			if (vx + vw < c.GetRight()) { Fill(RectF(vx, c.Y + 8, vw, 24), 12, A().bg); Txt(t, RectF(vx, c.Y + 8, vw, 24), 13, SEMI, A().fg, 1); }
		}
		Icon(I[i], RectF(c.X, c.Y + 58, 18, 20), 15, M().soft);
		Txt(N[i], RectF(c.X + 26, c.Y + 58, c.Width - 26, 20), 14, REG, M().soft);
	}
	return row ? 100.f : 194.f;
}
static void DashLinks(RectF R)
{
	Dye dye(L"d3");
	Panel(R);
	const float x = R.X + 22, w = R.Width - 44;
	float y = R.Y + 14;
	Txt(L"Conectar contas", RectF(x, y, w - 130, 36), 20, SEMI, M().text);
	Button(L"dlfim", RectF(x + w - 110, y, 110, 38), L"Pronto", 1, [] { dashLink = false; NumKeys(cfg.link, wnd); SaveCfg(); Redraw(); });
	y += 48;
	static const wchar_t *ST[] = {L"Falta conectar", L"Conectando", L"Conectado", L"Chave recusada", L"Sem resposta", L"Conectado, sem live agora", L"Canal não encontrado"};
	const NumSum n = NumGet();
	auto head = [&](const wchar_t *t, int s, const wchar_t *d, float dw) {
		Txt(t, RectF(x, y, 100, 24), 16, SEMI, M().text);
		Txt(ST[s], RectF(x + 104, y, dw - 104, 24), 13, SEMI, s == 2 || s == 5 ? M().ok : s == 3 || s == 6 ? M().live : M().soft);
		Txt(d, RectF(x, y + 26, dw, 40), 13, REG, M().soft, 0, true);
	};
	const float hw = (w - 10) / 2, bw = 190;
	head(L"Twitch", cfg.twPass.empty() ? 0 : 2, L"Pessoas ao vivo e seguidores.", w - bw - 14);
	TwitchButton(L"dtw", RectF(x + w - bw, y + 4, bw, 42));
	y += 74;
	head(L"LivePix", n.pixState, L"Crie um aplicativo na área de desenvolvedor do LivePix e cole aqui o ID e o segredo.", w - bw - 14);
	Button(L"dpx", RectF(x + w - bw, y + 4, bw, 42), L"Como fazer", 0, [] { ShellExecuteW(wnd, L"open", L"https://docs.livepix.gg/api", nullptr, nullptr, SW_SHOWNORMAL); });
	EditAt(E_PIXID, RectF(x, y + 68, hw, 42));
	EditAt(E_PIXKEY, RectF(x + hw + 10, y + 68, hw, 42));
	y += 128;
	head(L"YouTube", n.ytState, L"Super Chat, membros e pessoas. A chave é de graça, no site do Google.", w - bw - 14);
	Button(L"dyt", RectF(x + w - bw, y + 4, bw, 42), L"Criar a chave", 0, [] { ShellExecuteW(wnd, L"open", L"https://console.cloud.google.com/apis/library/youtube.googleapis.com", nullptr, nullptr, SW_SHOWNORMAL); });
	EditAt(E_YTCH, RectF(x, y + 68, hw, 42));
	EditAt(E_YTKEY, RectF(x + hw + 10, y + 68, hw, 42));
	y += 122;
	if (R.GetBottom() - y > 40) Txt(L"As chaves ficam cifradas neste PC. As outras plataformas ainda não mostram números aqui.", RectF(x, y, w, 36), 13, REG, M().soft, 0, true);
}
// Tamanhos do painel. Na janela larga são milésimos do espaço; nas outras, pontos de altura.
static int DashKind(float w) { return hostOn || w < 700 ? 2 : w >= 1160 ? 0 : 1; }
static float DashZ(int k, int i, float def, float lo, float hi, float of = 1)
{
	const int v = hostOn ? 0 : cfg.dashZ[k][i];
	return floorf(max(lo, min(hi, v ? v * of : def)));
}
struct DashH { float v[4]; }; // média: câmera, pessoas, números, saúde. Estreita: pessoas, números, saúde
static DashH DashHs(float w, int k, float spare = 0)
{
	const float g = Gap();
	if (k == 2) return {{0, DashZ(2, 0, 380, 300, 900), DashZ(2, 1, 200, 184, 500), DashZ(2, 2, 170, 140, 300)}};
	return {{DashZ(1, 1, ((w - g) / 2 - 24) * 9 / 16 + 62, 190, 900), DashZ(1, 2, 370 + spare * .4f, 300, 900), DashZ(1, 3, 200 + spare * .1f, 184, 500), DashZ(1, 4, 170, 140, 300)}};
}
// Quanto a página mede inteira, para poder rolar.
static float DashTall(float w)
{
	const float g = Gap();
	const int k = DashKind(w);
	if (!k) return 100 + g + 600;
	const DashH q = DashHs(w, k);
	return 194 + q.v[0] + q.v[1] + q.v[2] + q.v[3] + (k == 1 ? DashZ(1, 5, 330, 180, 1200) + 5 * g : DashZ(2, 3, 300, 160, 1200) + 4 * g);
}
static void DashReset() { for (auto &k : cfg.dashZ) for (int &v : k) v = 0; SaveCfg(); StartFade(); Redraw(); }
static void Dash(RectF a)
{
	if (!logsRead) LogsRead();
	if (dashSel >= (int)logs.size()) dashSel = -1;
	const LiveLog q = DashLog();
	const float g = Gap(), all = DashTall(a.Width);
	for (auto &r : dashR) r = RectF();
	if (!hostOn) {
		dashView = a;
		dashMax = (int)max(0.f, all - a.Height);
		dashOff = max(0, min(dashOff, dashMax));
	}
	const bool roll = !hostOn && dashMax > 0;
	const size_t from = hits.size();
	const GraphicsState gs = G->Save();
	if (roll) { G->SetClip(a, CombineModeIntersect); editIn = &dashView; }
	const bool wide = !hostOn && a.Width >= 1160;
	const float H = max(all, a.Height), x = a.X, W = a.Width - (roll ? 12 : 0), top = a.Y - (roll ? dashOff : 0), end = top + H;
	float y = top;
	if (hostOn) y += DashHead(RectF(x + 12, y, W - 24, 200), q, wide) + g;
	else { Dye dye(L"fundo"); y += DashHead(RectF(x, y, W, 200), q, wide) + g; }
	auto mid = [&](RectF r, float sh) {
		dashR[3] = r;
		if (dashLink) { DashLinks(r); return; }
		dashR[3].Height = r.Height - sh - g;
		dashR[4] = RectF(r.X, r.GetBottom() - sh, r.Width, sh);
		DashChart(dashR[3], q);
		DashStats(hostOn ? RectF(r.X + 14, dashR[4].Y, r.Width - 28, sh) : dashR[4], q, 4);
	};
	// As divisórias entram depois dos blocos, para ficarem por cima. Puxar uma guarda todas como estão: só ela anda.
	const int kind = DashKind(a.Width);
	std::array<int, 7> now{};
	std::vector<std::function<void()>> grips;
	auto grip = [&](int i, RectF r, std::function<float(float, float)> f) {
		if (hostOn || dashLink) return;
		grips.push_back([=, &now] { Grip(60 + i, r, [=, z = now](float mx, float my) { for (int n = 0; n < 7; n++) cfg.dashZ[kind][n] = z[n]; cfg.dashZ[kind][i] = max(1, (int)lroundf(f(mx, my))); }); });
	};
	if (wide) {
		const float h = end - y, room = W - 2 * g - 480;
		float lw = DashZ(0, 0, W * .27f, 250, room - 290, W / 1000), rw = DashZ(0, 1, W * .27f, 290, room - 250, W / 1000);
		if (lw + rw > room) { const float k = (room - 540) / (lw + rw - 540); lw = floorf(250 + (lw - 250) * k); rw = floorf(290 + (rw - 290) * k); }
		const float bw = W - lw - rw - 2 * g, hx = x + lw + bw + 2 * g;
		const float ch = DashZ(0, 2, min((lw - 24) * 9 / 16 + 62, h * .55f), 170, h - g - 190, h / 1000);
		const float sh = DashZ(0, 3, 200 + min(40.f, (h - 600) * .3f), 184, h - g - 300, h / 1000);
		const float hh = DashZ(0, 4, 160, 140, 300, h / 1000), left = h - hh - 2 * g;
		const float eh = DashZ(0, 5, left * .5f, 118, left - 160, h / 1000);
		dashR[1] = RectF(x, y, lw, ch);
		dashR[2] = RectF(x, y + ch + g, lw, h - ch - g);
		mid(RectF(x + lw + g, y, bw, h), sh);
		dashR[6] = RectF(hx, y, rw, hh);
		dashR[5] = RectF(hx, y + hh + g, rw, eh);
		dashR[7] = RectF(hx, dashR[5].GetBottom() + g, rw, left - eh);
		const float px = W / 1000, py = h / 1000, Y = y, E = end;
		now = {(int)lroundf(lw / px), (int)lroundf(rw / px), (int)lroundf(ch / py), (int)lroundf(sh / py), (int)lroundf(hh / py), (int)lroundf(eh / py)};
		grip(0, RectF(x + lw, y, g, h), [=](float mx, float) { return min(room - rw, max(250.f, mx - g / 2 - x)) / px; });
		grip(1, RectF(hx - g, y, g, h), [=](float mx, float) { return min(room - lw, max(290.f, x + W - mx - g / 2)) / px; });
		grip(2, RectF(x, y + ch, lw, g), [=](float, float my) { return min(h - g - 190, max(170.f, my - g / 2 - Y)) / py; });
		grip(3, RectF(x + lw + g, end - sh - g, bw, g), [=](float, float my) { return min(h - g - 300, max(184.f, E - my - g / 2)) / py; });
		// Mexer na saúde empurra os outros dois: o "Acontecendo" cede primeiro, depois o chat.
		grip(4, RectF(hx, y + hh, rw, g), [=](float, float my) { return min(300.f, max(140.f, my - g / 2 - Y)) / py; });
		grip(5, RectF(hx, dashR[5].GetBottom(), rw, g), [=](float, float my) { return min(left - 160, max(118.f, my - g / 2 - Y - hh - g)) / py; });
	} else if (kind == 2) {
		const DashH t = DashHs(a.Width, 2);
		const float Y = y;
		mid(RectF(x, y, W, t.v[1] + g + t.v[2]), t.v[2]);
		y += t.v[1] + t.v[2] + 2 * g;
		const float y2 = y;
		dashR[6] = RectF(x, y, W, t.v[3]);
		y += t.v[3] + g;
		dashR[5] = RectF(x, y, W, hostOn ? 300 : end - y);
		const float y3 = y;
		now = {(int)t.v[1], (int)t.v[2], (int)t.v[3], (int)DashZ(2, 3, 300, 160, 1200)};
		grip(0, RectF(x, Y + t.v[1], W, g), [=](float, float my) { return min(900.f, max(300.f, my - g / 2 - Y)); });
		grip(1, RectF(x, y2 - g, W, g), [=](float, float my) { return min(500.f, max(184.f, my - g / 2 - Y - t.v[1] - g)); });
		grip(2, RectF(x, y3 - g, W, g), [=](float, float my) { return min(300.f, max(140.f, my - g / 2 - y2)); });
	} else {
		const DashH t = DashHs(a.Width, 1, max(0.f, H - all));
		const float px = W / 1000, lw = DashZ(1, 0, (W - g) / 2, 270, W - g - 270, px), dw = DashZ(1, 6, (W - g) / 2, 270, W - g - 270, px), y1 = y, y2 = y1 + t.v[0] + g, y3 = y2 + t.v[1] + g, y4 = y3 + t.v[2] + g, y5 = y4 + t.v[3] + g;
		dashR[1] = RectF(x, y1, lw, t.v[0]);
		dashR[2] = RectF(x + lw + g, y1, W - lw - g, t.v[0]);
		mid(RectF(x, y2, W, t.v[1] + g + t.v[2]), t.v[2]);
		dashR[6] = RectF(x, y4, W, t.v[3]);
		dashR[5] = RectF(x, y5, dw, end - y5);
		dashR[7] = RectF(x + dw + g, y5, W - dw - g, end - y5);
		now = {(int)lroundf(lw / px), (int)t.v[0], (int)t.v[1], (int)t.v[2], (int)t.v[3], (int)DashZ(1, 5, 330, 180, 1200), (int)lroundf(dw / px)};
		grip(0, RectF(x + lw, y1, g, t.v[0]), [=](float mx, float) { return min(W - g - 270, max(270.f, mx - g / 2 - x)) / px; });
		grip(1, RectF(x, y2 - g, W, g), [=](float, float my) { return min(900.f, max(190.f, my - g / 2 - y1)); });
		grip(2, RectF(x, y3 - g, W, g), [=](float, float my) { return min(900.f, max(300.f, my - g / 2 - y2)); });
		grip(3, RectF(x, y4 - g, W, g), [=](float, float my) { return min(500.f, max(184.f, my - g / 2 - y3)); });
		grip(4, RectF(x, y5 - g, W, g), [=](float, float my) { return min(300.f, max(140.f, my - g / 2 - y4)); });
		grip(6, RectF(x + dw, y5, g, end - y5), [=](float mx, float) { return min(W - g - 270, max(270.f, mx - g / 2 - x)) / px; });
	}
	if (dashR[1].Width) DashCam(dashR[1]);
	if (dashR[2].Width) DashSound(dashR[2]);
	DashHealth(dashR[6]);
	DashEvents(dashR[5], q);
	if (dashR[7].Width) { headPad = 0; ChatPanel(dashR[7]); }
	for (auto &f : grips) f();
	editIn = nullptr;
	G->Restore(gs);
	if (roll) {
		HitClip(from, a);
		Roll(L"dash", RectF(a.GetRight() - 5, a.Y + 4, 4, a.Height - 8), dashOff / (float)dashMax, a.Height / all, [](float f) { dashOff = decltype(dashOff)(f * dashMax + .5f); });
	}
}
// Botão direito: em qual bloco do painel está?
static std::wstring DashAt(float x, float y)
{
	for (int i = 1; i < 8; i++) if (dashR[i].Contains(x, y)) return i == 7 ? L"p4" : L"d" + std::to_wstring(i);
	return L"fundo";
}
