// Publicidade: um retângulo em cima das mensagens do chat, só na tela de quem faz a live. Nunca aparece para quem assiste.
// A lista vem de belerostream.live/anuncios.txt, uma vez por abertura. Nada sobre a pessoa é enviado. Sem lista, o espaço oferece o próprio lugar.
// Cada linha: título, texto, endereço https e, se tiver, a imagem em /anuncio/, separados por tabulação.
struct Ad { std::wstring t, s, url, img; std::shared_ptr<Bitmap> pic; };
static std::vector<Ad> ads;
static std::mutex adMx;
static bool AdsOff() { return false; } // a compra que tira a propaganda entra aqui
static void AdsLoad()
{
	std::thread([] {
		std::string b;
#ifdef FYW_MEDIR
		if (testing) { std::ifstream f(std::filesystem::path(dataDir + L"\\anuncios.txt"), std::ios::binary); b.assign(std::istreambuf_iterator<char>(f), {}); } else
#endif
		if (WebCall(L"belerostream.live", L"/anuncios.txt", nullptr, L"", b) != 200 || b.size() > 20000) return;
		std::vector<Ad> v;
		std::wstringstream in(W(b));
		for (std::wstring l; v.size() < 8 && std::getline(in, l);) {
			while (!l.empty() && l.back() < 33) l.pop_back();
			std::wstringstream c(l);
			Ad a;
			std::getline(c, a.t, L'\t'); std::getline(c, a.s, L'\t'); std::getline(c, a.url, L'\t'); std::getline(c, a.img, L'\t');
			if (a.t.empty() || a.t.size() > 60 || a.s.size() > 80 || a.url.compare(0, 8, L"https://")) continue;
			std::string p;
			if (!a.img.compare(0, 9, L"/anuncio/") && WebCall(L"belerostream.live", a.img, nullptr, L"", p) == 200 && p.size() < 1 << 20) {
				a.img = dataDir + L"\\anuncio_" + std::to_wstring(v.size()) + L".img";
				std::ofstream f(std::filesystem::path(a.img), std::ios::binary);
				if (!f.write(p.data(), p.size())) a.img.clear();
			} else a.img.clear();
			v.push_back(a);
		}
		{ std::lock_guard<std::mutex> g(adMx); ads = v; }
		Redraw();
	}).detach();
}
static size_t AdAt(size_t n) { return n ? GetTickCount64() / 20000 % n : 0; }
static void AdTick()
{
	static ULONGLONG open = GetTickCount64();
	static bool asked;
	static size_t was;
	if (!asked && GetTickCount64() - open > 8000) { asked = true; 
#ifndef FYW_MEDIR
		if (testing) return;
#endif
		if (!AdsOff()) AdsLoad();
	}
	size_t n;
	{ std::lock_guard<std::mutex> g(adMx); n = ads.size(); }
	if (const size_t at = AdAt(n); at != was) { was = at; Redraw(); }
}
// Tira do lugar das mensagens o espaço do anúncio e desenha. Painel baixo e largo: fica do lado direito.
static void AdDraw(RectF &m)
{
	if (AdsOff()) return;
	RectF r;
	if (m.Height >= 190) { r = RectF(m.X - 8, m.Y, m.Width + 16, 74); m.Y += 86; m.Height -= 86; }
	else if (m.Width >= 620 && m.Height >= 50) { r = RectF(m.GetRight() - 312, m.Y, 320, min(74.f, m.Height)); m.Width -= 330; }
	else return;
	Ad a;
	{
		std::lock_guard<std::mutex> g(adMx);
		if (!ads.empty()) {
			Ad &q = ads[AdAt(ads.size())];
			if (!q.pic && !q.img.empty()) { q.pic = std::make_shared<Bitmap>(q.img.c_str()); if (q.pic->GetLastStatus() != Ok || !q.pic->GetWidth()) { q.pic.reset(); q.img.clear(); } }
			a = q;
		}
	}
	const bool own = a.t.empty();
	if (own) a = {L"Anuncie aqui", L"Mostre sua marca para quem faz live.", L"mailto:belerostream@gmail.com?subject=Anunciar%20no%20Belero%20Stream"};
	Fill(r, 14, M().raised);
	if (Glass()) Rim(r, 14, .6f);
	Hover(L"anuncio", r, 14);
	const float q = r.Height - 20;
	const RectF p(r.X + 10, r.Y + 10, q, q);
	if (a.pic) {
		const float w = (float)a.pic->GetWidth(), h = (float)a.pic->GetHeight(), k = min(q / w, q / h);
		if (!Skip(p)) G->DrawImage(a.pic.get(), RectF(p.X + (q - w * k) / 2, p.Y + (q - h * k) / 2, w * k, h * k));
	} else {
		Fill(p, 12, A().bg);
		Icon(L"\uE734", p, min(22.f, q * .45f), A().fg);
	}
	const float x = p.GetRight() + 12, tag = TextW(L"Publicidade", 11, REG), w = r.GetRight() - 12 - x;
	Txt(L"Publicidade", RectF(r.GetRight() - 12 - tag, r.Y + 8, tag + 4, 16), 11, REG, M().soft);
	const bool raw = rawText;
	rawText = !own;
	Txt(a.t, RectF(x, r.Y + 8, w - tag - 10, 22), 15, SEMI, M().text);
	Txt(a.s, RectF(x, r.Y + 30, w, r.Height - 34), 13, REG, M().soft, 0, r.Height >= 70);
	rawText = raw;
	Ring(L"anuncio", r, 14);
	Add(L"anuncio", r, [u = a.url] { ShellExecuteW(wnd, L"open", u.c_str(), nullptr, nullptr, SW_SHOWNORMAL); });
}
