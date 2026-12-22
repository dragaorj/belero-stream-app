// Privacidade, termos de uso e licenças. Os textos moram em src/textos: os mesmos arquivos viram as páginas do site.
struct DocLine { wchar_t kind; std::wstring t, url; float y = 0, h = 0; };
static int docAt;
static std::vector<DocLine> &Doc(int k)
{
	static std::vector<DocLine> d[3];
	if (!d[k].empty()) return d[k];
	auto file = [](int id) {
		HRSRC q = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
		return q ? W(std::string((const char *)LockResource(LoadResource(nullptr, q)), SizeofResource(nullptr, q))) : std::wstring();
	};
	std::wstring s = file(300 + k), who = file(303);
#ifndef _WIN32
	// O que muda fora do Windows, para o texto continuar dizendo a verdade.
	for (auto &t : std::vector<std::pair<std::wstring, std::wstring>>{{L"de live para Windows", std::wstring(L"de live para ") + SISTEMA},
		{L"ficam protegidos pelo Windows e só abrem no seu usuário deste computador", L"ficam cifrados com uma chave guardada só no seu usuário deste computador"},
		{L"Sem a IA, quem reconhece as frases é o Windows. Com", L"Neste sistema ele ainda não funciona. Onde funciona, com"},
		{L"vêm do Windows", L"vêm do tocador de música, pelo próprio sistema"},
		{L"Se o histórico do Windows (tecla Windows + V) estiver ligado", L"Se o seu sistema guarda o histórico do que você copia"}})
		for (size_t p = 0; (p = s.find(t.first, p)) != std::wstring::npos; p += t.second.size()) s.replace(p, t.first.size(), t.second);
#endif
	while (!who.empty() && who.back() < 33) who.pop_back();
	if (const size_t p = s.find(L"{CONTATO}"); p != std::wstring::npos) s.replace(p, 9, who);
	std::wstringstream in(s);
	for (std::wstring l; std::getline(in, l);) {
		while (!l.empty() && l.back() < 33) l.pop_back();
		if (l.empty() || l.compare(0, 2, L"# ") == 0) continue; // o título já está em cima
		DocLine q{L'p', l};
		if (l.compare(0, 3, L"## ") == 0) q = {L'h', l.substr(3)};
		else if (l.compare(0, 2, L"- ") == 0) q = {L'-', l.substr(2)};
		else if (l.compare(0, 2, L"@ ") == 0) { const size_t b = l.find(L'|'); if (b == std::wstring::npos) continue; q = {L'@', l.substr(2, b - 2), l.substr(b + 1)}; }
		d[k].push_back(q);
	}
	return d[k];
}
static void DocPage(float x, float y, float w)
{
	Seg(L"doc", RectF(x, y, min(w, 520.f), 42), {L"Privacidade", L"Termos de uso", L"Licenças"}, docAt, [](int i) { docAt = i; confOff = 0; StartFade(); Redraw(); });
	y += 58;
	if (lang) { Txt(L"Este texto está em português.", RectF(x + 4, y, w - 8, 22), 13, REG, M().soft); y += 30; }
	const float tw = min(w - 8, 680.f); // linha curta cansa menos
	auto &d = Doc(docAt);
	// Medir texto é lento: só mede de novo quando a página, a largura ou a letra mudam.
	static std::wstring was;
	const std::wstring now = std::to_wstring(docAt) + L"|" + std::to_wstring((int)tw) + L"|" + std::to_wstring(FaceAt()) + L"|" + std::to_wstring(cfg.txt) + std::to_wstring(cfg.bold) + L"|" + std::to_wstring((int)(K * 100));
	if (now != was) {
		was = now;
		float at = 0;
		for (auto &q : d) {
			const bool h = q.kind == L'h', b = q.kind == L'-', u = q.kind == L'@';
			if (h) at += 18;
			q.y = at;
			q.h = u ? 40 : TextH(q.t, tw - (b ? 20 : 0), h ? 18.f : 15.f, h ? SEMI : REG) + 4;
			at += q.h + (u ? 6 : b ? 8 : h ? 6 : 12);
		}
	}
	rawText = true;
	int n = 0;
	float end = y;
	for (auto &q : d) {
		const float at = y + q.y;
		end = at + q.h;
		if (q.kind == L'@') {
			const std::wstring id = L"docl" + std::to_wstring(n++), url = q.url;
			Button(id, RectF(x, at, min(tw, TextW(q.t, 14, SEMI) + 72), 38), q.t, 0, [url] { ShellExecuteW(wnd, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }, L"\uE8A7");
			continue;
		}
		if (q.kind == L'-') { SolidBrush b(Color(M().soft)); if (!Skip(RectF(x + 4, at, 20, q.h))) G->FillEllipse(&b, x + 7, at + 8, 5.f, 5.f); }
		const float in = q.kind == L'-' ? 20.f : 0.f;
		Txt(q.t, RectF(x + 4 + in, at, tw - in, q.h + 2), q.kind == L'h' ? 18.f : 15.f, q.kind == L'h' ? SEMI : REG, M().text, 0, true);
	}
	rawText = false;
	y = end + 24;
	if (docAt == 0) Group(x, y, w, L"", {To(L"docpas", L"Abrir a pasta do app", [] { OpenDir(dataDir); }, L"\uE8B7")});
	pageEnd = y;
}
