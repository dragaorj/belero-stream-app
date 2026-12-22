// "Música tocando": uma plaquinha na live com a capa, a música, quem canta, o álbum e o tempo.
// Quem conta o que está tocando é o próprio Windows (Spotify, YouTube no navegador e outros), sem login e sem internet.
#include "engine.h"
#ifdef _WIN32 // no Linux e no Mac este arquivo entra dentro do porta/musica_px.cpp, que traz o Reader de lá
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>
#endif
#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <mutex>
#include <thread>
#include <objidl.h>
#include <shlwapi.h>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#include <obs.h>

using namespace Gdiplus;
#ifdef _WIN32
using namespace winrt::Windows::Media::Control;
#endif
static const int ART = 600; // lado da capa guardada
static std::atomic<unsigned> look{0x4C6EF5}; // a cor de destaque do app
static std::atomic<bool> dark{true};
static std::atomic<bool> seen[3]; // tem plaquinha à mostra? por origem: Spotify e YouTube, só Spotify, qualquer app
bool MusicSeen(const std::wstring &data) { const std::wstring f = MusicFrom(data); return seen[f == L"spotify" ? 1 : f == L"any" ? 2 : 0]; }
void MusicLook(bool d, unsigned accent) { dark = d; look = accent & 0xFFFFFF; }

struct Song {
	std::wstring app, title, artist, album;
	bool on = false;
	double pos = 0, len = 0, at = 0; // at: quando a posição foi lida
	std::shared_ptr<Bitmap> art;
};
static double Secs() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

#ifdef _WIN32
static std::shared_ptr<Bitmap> Art(const winrt::Windows::Storage::Streams::IRandomAccessStreamReference &ref, bool spotify)
{
	if (!ref) return nullptr;
	auto s = ref.OpenReadAsync().get();
	const uint32_t n = (uint32_t)std::min<uint64_t>(s.Size(), 8 << 20);
	if (!n) return nullptr;
	winrt::Windows::Storage::Streams::Buffer b(n);
	auto r = s.ReadAsync(b, n, winrt::Windows::Storage::Streams::InputStreamOptions::None).get();
	IStream *m = SHCreateMemStream(r.data(), r.Length());
	if (!m) return nullptr;
	std::shared_ptr<Bitmap> out;
	{
		Bitmap src(m);
		int w = (int)src.GetWidth(), h = (int)src.GetHeight();
		if (src.GetLastStatus() == Ok && w > 0 && h > 0) {
			// Sempre quadrada, do meio da imagem. A do Spotify vem com uma margem em volta: fica só a capa.
			float side = (float)std::min(w, h), x = (w - side) / 2, y = (h - side) / 2;
			if (spotify && w == 300 && h == 300) { x = 34; y = 1; side = 232; }
			out = std::make_shared<Bitmap>(ART, ART, PixelFormat32bppARGB);
			Graphics g(out.get());
			g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
			g.SetPixelOffsetMode(PixelOffsetModeHalf);
			ImageAttributes ia;
			ia.SetWrapMode(WrapModeTileFlipXY);
			g.DrawImage(&src, RectF(0, 0, (float)ART, (float)ART), x, y, side, side, UnitPixel, &ia);
		}
	}
	m->Release();
	return out;
}
#endif
// "Artista - Música (Official Video)" no YouTube: separa os dois e tira o que não é nome.
static void Tidy(Song &s)
{
	auto trim = [](std::wstring t) {
		while (!t.empty() && iswspace(t.back())) t.pop_back();
		while (!t.empty() && iswspace(t[0])) t.erase(0, 1);
		return t;
	};
	const std::wstring topic = L" - Topic";
	if (s.artist.size() > topic.size() && !s.artist.compare(s.artist.size() - topic.size(), topic.size(), topic)) s.artist.resize(s.artist.size() - topic.size());
	if (s.album.empty() && s.app.find(L"Spotify") == std::wstring::npos) {
		size_t a = s.title.find(L" - ");
		if (a != std::wstring::npos && a && a + 3 < s.title.size()) { s.artist = s.title.substr(0, a); s.title = s.title.substr(a + 3); }
		for (wchar_t open : {L'(', L'['}) {
			size_t p = s.title.find(open), q = p == std::wstring::npos ? p : s.title.find(open == L'(' ? L')' : L']', p);
			if (q == std::wstring::npos || !p) continue;
			std::wstring in = s.title.substr(p, q - p);
			for (auto &c : in) c = (wchar_t)towlower(c);
			for (const wchar_t *k : {L"official", L"oficial", L"lyric", L"letra", L"audio", L"video", L"vídeo", L"clipe", L"visualizer"})
				if (in.find(k) != std::wstring::npos) { s.title = trim(s.title.substr(0, p) + s.title.substr(q + 1)); break; }
		}
	}
	s.title = trim(s.title);
	s.artist = trim(s.artist);
}
#ifdef _WIN32
struct Reader {
	GlobalSystemMediaTransportControlsSessionManager man{nullptr};
	std::wstring key;
	int tries = 0;
	double artAt = 0;
	// from: 0 Spotify e YouTube, 1 só Spotify, 2 qualquer app.
	bool Read(Song &s, int from)
	{
		bool any = false; // só nos testes: vale também o que está em pausa
#ifdef FYW_MEDIR
		if (const wchar_t *f = _wgetenv(L"FYW_MUSICA")) {
			any = !wcscmp(f, L"parada");
			const bool stops = !wcscmp(f, L"pausa"); // toca e pausa sozinha
			static const double t0 = Secs();
			if (stops && Secs() - t0 > 7) { s.on = false; return true; }
			if (stops || !wcscmp(f, L"falsa") || !wcscmp(f, L"curta")) {
				const bool c = wcscmp(f, L"falsa") != 0;
				if (s.on) return true;
				s = {L"Spotify.exe", c ? L"Céu azul" : L"Uma música com o nome bem comprido que não cabe inteiro na plaquinha", L"Banda de Teste", c ? L"" : L"Álbum de Exemplo (Ao vivo)", true, 83, 225, Secs(), nullptr};
				if (const wchar_t *cp = _wgetenv(L"FYW_CAPA"); cp && *cp == L'1') {
					s.art = std::make_shared<Bitmap>(ART, ART, PixelFormat32bppARGB);
					Graphics g(s.art.get());
					LinearGradientBrush lg(PointF(0, 0), PointF((float)ART, (float)ART), Color(255, 255, 94, 58), Color(255, 80, 60, 220));
					g.FillRectangle(&lg, 0, 0, ART, ART);
					SolidBrush w(Color(255, 255, 240, 200));
					g.FillEllipse(&w, 330, 90, 170, 170);
				}
				return true;
			}
		}
#endif
		if (!man) man = GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
		GlobalSystemMediaTransportControlsSession best{nullptr};
		int rank = 0;
		auto cur = man.GetCurrentSession();
		for (auto const &q : man.GetSessions()) {
			auto info = q.GetPlaybackInfo();
			const bool play = info && info.PlaybackStatus() == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing;
			if (!play && !any) continue;
			const std::wstring app(q.SourceAppUserModelId());
			const bool sp = app.find(L"Spotify") != std::wstring::npos;
			if (from == 1 && !sp) continue;
			// Live aberta no navegador (a sua própria, por exemplo) não tem duração: não é música.
			if (!from && !sp) {
				auto t = q.GetTimelineProperties();
				if (!t || (t.EndTime() - t.StartTime()).count() <= 0) continue;
			}
			// O Spotify vem na frente de um vídeo aberto no navegador.
			int v = 1 + sp * 4 + (cur && cur.SourceAppUserModelId() == q.SourceAppUserModelId()) + play * 8;
			if (v > rank) { rank = v; best = q; }
		}
		if (!best) { s.on = false; return true; }
		auto p = best.TryGetMediaPropertiesAsync().get();
		auto t = best.GetTimelineProperties();
		Song n;
		n.app = best.SourceAppUserModelId();
		n.title = p.Title();
		n.artist = p.Artist();
		if (n.artist.empty()) n.artist = p.AlbumArtist();
		n.album = p.AlbumTitle();
		const std::wstring k = n.app + L"\n" + n.title + L"\n" + n.artist;
		if (n.title.empty()) { s.on = false; return true; }
		Tidy(n);
		n.on = true;
		using D = std::chrono::duration<double>;
		n.len = D(t.EndTime() - t.StartTime()).count();
		n.pos = D(t.Position() - t.StartTime()).count();
		// O Windows só atualiza a posição de vez em quando: soma o que passou desde então.
		const double ago = D(winrt::clock::now() - t.LastUpdatedTime()).count();
		if (!any && ago > 0 && ago < 86400) n.pos += ago;
		if (n.len > 0) n.pos = std::min(n.pos, n.len);
		n.at = Secs();
		// Na troca de música a capa chega um pouco depois do nome: procura de novo algumas vezes.
		if (k != key) { key = k; tries = 0; artAt = 0; }
		else n.art = s.art;
		if (tries < 4 && Secs() > artAt) {
			tries++;
			artAt = Secs() + 1.2;
			try { if (auto a = Art(p.Thumbnail(), n.app.find(L"Spotify") != std::wstring::npos)) n.art = a; } catch (const winrt::hresult_error &) {}
		}
		s = n;
		return true;
	}
};
#else
struct Reader {
	struct Mpris *d = nullptr;
	~Reader();
	bool Read(Song &s, int from);
};
#endif
// ---------- desenho ----------
static void Round(GraphicsPath &p, RectF r, float q)
{
	q = std::min(q * 2, std::min(r.Width, r.Height));
	p.AddArc(r.X, r.Y, q, q, 180, 90);
	p.AddArc(r.GetRight() - q, r.Y, q, q, 270, 90);
	p.AddArc(r.GetRight() - q, r.GetBottom() - q, q, q, 0, 90);
	p.AddArc(r.X, r.GetBottom() - q, q, q, 90, 90);
	p.CloseFigure();
}
static std::wstring Time(double s)
{
	int t = (int)std::max(0., s);
	wchar_t b[32];
	if (t >= 3600) swprintf(b, 32, L"%d:%02d:%02d", t / 3600, t / 60 % 60, t % 60);
	else swprintf(b, 32, L"%d:%02d", t / 60, t % 60);
	return b;
}
static const int MW[MU_COUNT] = {1200, 600, 1240, 600, 600, 1000, 600}, MH[MU_COUNT] = {264, 600, 300, 600, 800, 112, 690};
void MusicSize(int s, int &w, int &h) { w = MW[s]; h = MH[s]; }
float MusicTall(int s, int k)
{
	static const float T[MU_COUNT][2] = {{.13f, .1f}, {.3f, .2f}, {.16f, .11f}, {.28f, .18f}, {.4f, .25f}, {.065f, .045f}, {.34f, .22f}};
	return T[s][k];
}
int MusicStyle(const std::wstring &d)
{
	const size_t p = d.find(L'|');
	const int v = p == std::wstring::npos ? 0 : _wtoi(d.c_str() + p + 1);
	return v > 0 && v < MU_COUNT ? v : 0;
}
std::wstring MusicFrom(const std::wstring &d) { return d.substr(0, d.find(L'|')); }
// A capa no tamanho pedido, guardada: reduzir a cada quadro pesa.
static std::shared_ptr<Bitmap> Fit(const std::shared_ptr<Bitmap> &a, int size)
{
	static thread_local std::shared_ptr<Bitmap> from, out;
	if (!a || size == ART) return a;
	if (from != a || !out || (int)out->GetWidth() != size) {
		from = a;
		out = std::make_shared<Bitmap>(size, size, PixelFormat32bppARGB);
		Graphics g(out.get());
		g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		ImageAttributes ia;
		ia.SetWrapMode(WrapModeTileFlipXY);
		g.DrawImage(a.get(), RectF(0, 0, (float)size, (float)size), 0, 0, (float)ART, (float)ART, UnitPixel, &ia);
	}
	return out;
}
static void Nice(Graphics &g)
{
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	g.SetTextRenderingHint(TextRenderingHintAntiAlias);
}
// Capa quadrada (round = raio do canto) ou redonda (round < 0). Sem capa, uma nota na cor do app.
static void Cover(Graphics &g, const Song &s, RectF c, float round)
{
	GraphicsPath p;
	if (round < 0) p.AddEllipse(c);
	else Round(p, c, round);
	if (s.art) {
		auto a = Fit(s.art, (int)c.Width + 4);
		TextureBrush b(a.get());
		b.TranslateTransform(c.X - 2, c.Y - 2);
		g.FillPath(&b, &p);
		return;
	}
	const unsigned k = look;
	SolidBrush b(Color(0xFF000000 | k));
	g.FillPath(&b, &p);
	const bool light = (k >> 16 & 255) * .3 + (k >> 8 & 255) * .59 + (k & 255) * .11 > 150;
	SolidBrush w(light ? Color(255, 16, 18, 24) : Color(255, 255, 255, 255));
	FontFamily fam(L"Segoe UI Symbol");
	Font f(&fam, c.Width * .52f, FontStyleRegular, UnitPixel);
	StringFormat sf;
	sf.SetAlignment(StringAlignmentCenter);
	sf.SetLineAlignment(StringAlignmentCenter);
	g.DrawString(L"\u266B", -1, &f, c, &sf, &w);
}
// O disco de vinil com a capa no meio. Quem gira é a placa de vídeo, então fica liso e leve.
static const int DISC = 600;
static void DrawDisc(Bitmap &bm, const Song &s)
{
	Graphics g(&bm);
	g.Clear(Color(0, 0, 0, 0));
	Nice(g);
	const float m = DISC / 2.f;
	SolidBrush body(Color(255, 17, 17, 20)), dead(Color(255, 24, 24, 28)), hole(Color(255, 8, 8, 10));
	g.FillEllipse(&body, 3.f, 3.f, DISC - 6.f, DISC - 6.f);
	for (float r = 190; r < 290; r += 6) {
		Pen q(Color((int)(r / 6) % 5 ? 20 : 44, 255, 255, 255), 1.6f);
		g.DrawEllipse(&q, m - r, m - r, r * 2, r * 2);
	}
	g.FillEllipse(&dead, m - 182, m - 182, 364.f, 364.f);
	Cover(g, s, RectF(m - 170, m - 170, 340, 340), -1);
	g.FillEllipse(&hole, m - 15, m - 15, 30.f, 30.f);
	Pen edge(Color(90, 255, 255, 255), 2);
	g.DrawEllipse(&edge, m - 15, m - 15, 30.f, 30.f);
}
// O brilho fica parado enquanto o disco gira.
static void DrawShine(std::vector<uint8_t> &px)
{
	px.assign(DISC * DISC * 4, 255);
	for (int y = 0; y < DISC; y++) for (int x = 0; x < DISC; x++) {
		const double dx = x + .5 - DISC / 2., dy = y + .5 - DISC / 2., r = sqrt(dx * dx + dy * dy);
		const double in = std::min(1., std::max(0., (r - 182) / 3)) * std::min(1., std::max(0., (294 - r) / 3)), c = fabs(cos(atan2(dy, dx) + 2.3));
		px[(y * DISC + x) * 4 + 3] = (uint8_t)(in * 62 * pow(c, 14));
	}
}
// Desenha a parte que não gira. Devolve true se algum nome não coube e está passando.
static bool Pale(unsigned k) { return (k >> 16 & 255) * .3 + (k >> 8 & 255) * .59 + (k & 255) * .11 > 150; }
static bool Draw(Bitmap &bm, const Song &s, double since, int style, float &used)
{
	Graphics g(&bm);
	const bool d = dark;
	const float W = (float)MW[style], H = (float)MH[style];
	const Color ink = d ? Color(255, 255, 255, 255) : Color(255, 20, 22, 28), soft = d ? Color(255, 196, 200, 210) : Color(255, 84, 88, 98), acc = !d && Pale(look) ? ink : Color(0xFF000000 | look), back = d ? Color(232, 16, 18, 24) : Color(238, 250, 250, 252);
	g.Clear(Color(0, 0, 0, 0));
	Nice(g);
	auto card = [&](RectF r, float round) {
		GraphicsPath p;
		Round(p, r, round);
		SolidBrush b(back);
		g.FillPath(&b, &p);
	};
	bool runs = false;
	FontFamily semi(L"Segoe UI Semibold"), reg(L"Segoe UI");
	StringFormat typo(StringFormat::GenericTypographic());
	typo.SetFormatFlags(typo.GetFormatFlags() | StringFormatFlagsNoWrap | StringFormatFlagsMeasureTrailingSpaces);
	auto wide = [&](const std::wstring &t, float size, bool bold) {
		Font f(bold ? &semi : &reg, size, FontStyleRegular, UnitPixel);
		RectF m;
		g.MeasureString(t.c_str(), -1, &f, PointF(0, 0), &typo, &m);
		return m.Width;
	};
	auto line = [&](const std::wstring &t, float x, float y, float w, float size, bool bold, const Color &col, bool mid = false) {
		if (t.empty()) return;
		Font f(bold ? &semi : &reg, size, FontStyleRegular, UnitPixel);
		const float tw = wide(t, size, bold);
		SolidBrush b(col);
		GraphicsState st = g.Save();
		g.SetClip(RectF(x - 2, y, w + 4, size * 1.5f));
		if (tw <= w) g.DrawString(t.c_str(), -1, &f, PointF(mid ? x + (w - tw) / 2 : x, y), &typo, &b);
		else {
			// Não cabe: espera um pouco e passa devagar, dando a volta.
			runs = true;
			const double gap = 90, lap = tw + gap, v = 70, stop = 2.5, u = fmod(since, stop + lap / v);
			const float o = u < stop ? 0 : (float)((u - stop) * v);
			g.DrawString(t.c_str(), -1, &f, PointF(x - o, y), &typo, &b);
			g.DrawString(t.c_str(), -1, &f, PointF(x - o + (float)lap, y), &typo, &b);
		}
		g.Restore(st);
	};
	const bool bar = s.len >= 1;
	const double pos = bar ? std::max(0., std::min(s.len, s.pos + Secs() - s.at)) : 0;
	const Color rail = d ? Color(70, 255, 255, 255) : Color(50, 0, 0, 0);
	auto times = [&](float x, float y, float w) {
		if (!bar) return;
		Font f(&reg, 28, FontStyleRegular, UnitPixel);
		SolidBrush b(soft), t(rail), a(acc);
		StringFormat sf(StringFormat::GenericTypographic());
		const std::wstring l = Time(pos), r = Time(s.len);
		// Largura fixa para o número correndo não mexer na barra.
		const float tw = wide(s.len >= 3600 ? L"0:00:00" : s.len >= 600 ? L"00:00" : L"0:00", 28, false), bx = x + tw + 20, bw = w - 2 * tw - 40;
		g.DrawString(l.c_str(), -1, &f, PointF(x, y), &sf, &b);
		sf.SetAlignment(StringAlignmentFar);
		g.DrawString(r.c_str(), -1, &f, PointF(x + w, y), &sf, &b);
		GraphicsPath p, q;
		Round(p, RectF(bx, y + 15, bw, 10), 5);
		g.FillPath(&t, &p);
		Round(q, RectF(bx, y + 15, std::max(10.f, (float)(bw * pos / s.len)), 10), 5);
		g.FillPath(&a, &q);
	};
	if (style == MU_BAR || style == MU_DISCNAME) {
		const bool disc = style == MU_DISCNAME;
		card(RectF(1, 1, W - 2, H - 2), disc ? H / 2 : 46);
		if (!disc) Cover(g, s, RectF(26, 26, 212, 212), 26);
		const float x = disc ? 316.f : 270.f, w = W - (disc ? 96.f : 40.f) - x, up = (s.album.empty() ? 24.f : 0) + (bar ? 0 : 22.f) + (disc ? 18.f : 0);
		line(s.title, x, 20 + up, w, 54, true, ink);
		line(s.artist, x, 92 + up, w, 38, false, ink);
		line(s.album, x, 142 + up, w, 30, false, soft);
		times(x, disc ? 214.f : 198.f, w);
	} else if (style == MU_COVER) Cover(g, s, RectF(1, 1, W - 2, H - 2), 44);
	else if (style == MU_CARD) {
		card(RectF(1, 1, W - 2, H - 2), 52);
		Cover(g, s, RectF(32, 32, 536, 536), 30);
		const float up = bar ? 0 : 20.f;
		line(s.title, 40, 584 + up, 520, 50, true, ink);
		line(s.artist, 40, 654 + up, 520, 36, false, soft);
		times(40, 728, 520);
	} else if (style == MU_NAME) {
		// Só do tamanho do texto, até o limite.
		const float a = wide(s.title, 46, true), b = s.artist.empty() ? 0 : wide(s.artist, 38, false) + 24, most = W - 150;
		const float bw = std::min(b, most * .4f), aw = std::min(a, most - bw), all = 96 + aw + bw + 44;
		card(RectF(1, 1, all, H - 2), H / 2);
		used = all + 2;
		{
			FontFamily fam(L"Segoe UI Symbol");
			Font f(&fam, 52, FontStyleRegular, UnitPixel);
			StringFormat sf;
			sf.SetAlignment(StringAlignmentCenter);
			sf.SetLineAlignment(StringAlignmentCenter);
			SolidBrush n(acc);
			g.DrawString(L"\u266B", -1, &f, RectF(14, 0, 80, H), &sf, &n);
		}
		line(s.title, 96, 22, aw + 1, 46, true, ink);
		line(s.artist, 96 + aw + 24, 28, bw - 23, 38, false, soft);
	} else if (style == MU_RING) {
		SolidBrush b(back);
		g.FillEllipse(&b, 1.f, 1.f, 598.f, 598.f);
		Cover(g, s, RectF(44, 44, 512, 512), -1);
		if (bar) {
			Pen t(rail, 16), a(acc, 16);
			a.SetStartCap(LineCapRound);
			a.SetEndCap(LineCapRound);
			g.DrawEllipse(&t, 22.f, 22.f, 556.f, 556.f);
			g.DrawArc(&a, RectF(22, 22, 556, 556), -90, (float)std::max(.5, 360 * pos / s.len));
			const std::wstring q = Time(pos) + L" / " + Time(s.len);
			const float w = wide(q, 40, true) + 64;
			card(RectF((W - w) / 2, 616, w, 72), 36);
			line(q, 0, 624, W, 40, true, ink, true);
		}
	}
	return runs;
}
// ---------- a fonte do OBS ----------
struct Layer {
	std::vector<uint8_t> px;
	int w = 0, h = 0, style = -1; // o que o desenho trouxe
	bool fresh = false;
	gs_texture_t *tex = nullptr;
	int tw = 0, th = 0, ts = -1; // o que está na placa de vídeo
};
struct Card {
	std::mutex mx;
	Layer base, disc, shine;
	std::atomic<bool> quit{false};
	std::atomic<int> from{0}, style{0}, wide{MW[MU_NAME]}; // wide: a largura da plaquinha no jeito "Só o nome"
	std::thread th;
};
static void Put(Card *c, Layer &l, const uint8_t *src, int stride, int w, int h, int style, float a)
{
	std::lock_guard<std::mutex> g(c->mx);
	l.px.resize(w * h * 4);
	for (int y = 0; y < h; y++) memcpy(&l.px[y * w * 4], src + y * stride, w * 4);
	if (a < 1) for (size_t i = 3; i < l.px.size(); i += 4) l.px[i] = (uint8_t)(l.px[i] * a);
	l.w = w; l.h = h; l.style = style;
	l.fresh = true;
}
static void PutBitmap(Card *c, Layer &l, Bitmap &bm, int style, float a)
{
	BitmapData bd;
	Rect all(0, 0, bm.GetWidth(), bm.GetHeight());
	if (bm.LockBits(&all, ImageLockModeRead, PixelFormat32bppARGB, &bd) != Ok) return;
	Put(c, l, (uint8_t *)bd.Scan0, bd.Stride, all.Width, all.Height, style, a);
	bm.UnlockBits(&bd);
}
static void Work(Card *c)
{
#ifdef _WIN32
	try { winrt::init_apartment(winrt::apartment_type::multi_threaded); } catch (...) {}
#endif
	Reader rd;
	Song s;
	std::unique_ptr<Bitmap> bm, disc;
	std::vector<uint8_t> shine;
	std::shared_ptr<Bitmap> discArt;
	unsigned discLook = 0;
	std::wstring shown;
	double readAt = 0, since = Secs(), last = Secs(), drawn = 0;
	float a = 0;
	int was = -1;
	bool runs = false, warned = false;
	while (!c->quit) {
		const double now = Secs();
		if (now >= readAt) {
			readAt = now + .5;
#ifdef _WIN32
			try { rd.Read(s, c->from); } catch (const winrt::hresult_error &e) {
				if (!warned) blog(LOG_WARNING, "Musica: o Windows nao respondeu: %s", winrt::to_string(e.message()).c_str());
				warned = true;
				rd.man = nullptr;
				s.on = false;
				readAt = now + 3;
			} catch (...) { s.on = false; }
#else
			if (!rd.Read(s, c->from)) {
				if (!warned) blog(LOG_WARNING, "Musica: o sistema nao respondeu");
				warned = true;
				s.on = false;
				readAt = now + 3;
			}
#endif
			if (s.on && shown != s.title + s.artist) { shown = s.title + s.artist; since = now; }
		}
		// Aparece e some suave.
		const float to = s.on ? 1.f : 0.f, step = (float)((now - last) / .35);
		last = now;
		const bool fade = a != to;
		if (fade) a = a < to ? std::min(to, a + step) : std::max(to, a - step);
		seen[std::min(2, std::max(0, c->from.load()))] = s.on || a > 0;
		const int st = c->style;
		const bool fresh = st != was;
		if (fresh || fade || (a > 0 && (runs || now - drawn > .2))) {
			drawn = now;
			was = st;
			if (fresh) bm = std::make_unique<Bitmap>(MW[st], MH[st], PixelFormat32bppARGB);
			float used = 0;
			runs = Draw(*bm, s, now - since, st, used);
			if (used > 0 && s.on) c->wide = (int)ceilf(used);
			PutBitmap(c, c->base, *bm, st, a);
			if (st == MU_DISC || st == MU_DISCNAME) {
				const bool redo = !disc || discArt != s.art || (!s.art && discLook != look);
				if (redo) {
					if (!disc) disc = std::make_unique<Bitmap>(DISC, DISC, PixelFormat32bppARGB);
					DrawDisc(*disc, s);
					discArt = s.art;
					discLook = look;
				}
				if (shine.empty()) DrawShine(shine);
				if (redo || fresh || fade) {
					PutBitmap(c, c->disc, *disc, st, a);
					Put(c, c->shine, shine.data(), DISC * 4, DISC, DISC, st, a);
				}
			}
		}
		Sleep(a != to || runs ? 16 : 100);
	}
}
bool MusicNow()
{
	// Pergunta rápida, para avisar quem adicionou sem nada tocando.
	bool on = false;
	std::thread([&] {
#ifdef _WIN32
		try { winrt::init_apartment(winrt::apartment_type::multi_threaded); Reader r; Song s; r.Read(s, 0); on = s.on; } catch (...) {}
#else
		Reader r; Song s;
		on = r.Read(s, 0) && s.on;
#endif
	}).join();
	return on;
}
void RegisterMusic()
{
	static obs_source_info i{};
	i.id = "fyw_musica";
	i.type = OBS_SOURCE_TYPE_INPUT;
	i.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CAP_DISABLED;
	i.get_name = [](void *) { return "Musica tocando"; };
	i.create = [](obs_data_t *d, obs_source_t *) -> void * {
		Card *c = new Card;
		c->from = (int)obs_data_get_int(d, "from");
		c->style = std::min(MU_COUNT - 1, std::max(0, (int)obs_data_get_int(d, "style")));
		c->th = std::thread(Work, c);
		return c;
	};
	i.update = [](void *p, obs_data_t *d) {
		((Card *)p)->from = (int)obs_data_get_int(d, "from");
		((Card *)p)->style = std::min(MU_COUNT - 1, std::max(0, (int)obs_data_get_int(d, "style")));
	};
	i.destroy = [](void *p) {
		Card *c = (Card *)p;
		c->quit = true;
		c->th.join();
		seen[std::min(2, std::max(0, c->from.load()))] = false;
		obs_enter_graphics();
		for (Layer *l : {&c->base, &c->disc, &c->shine}) gs_texture_destroy(l->tex);
		obs_leave_graphics();
		delete c;
	};
	i.get_width = [](void *p) { const Card *c = (Card *)p; return (uint32_t)(c->style == MU_NAME ? c->wide.load() : MW[c->style]); };
	i.get_height = [](void *p) { return (uint32_t)MH[((Card *)p)->style]; };
	i.video_render = [](void *p, gs_effect_t *) {
		Card *c = (Card *)p;
		const int st = c->style;
		{
			std::lock_guard<std::mutex> g(c->mx);
			for (Layer *l : {&c->base, &c->disc, &c->shine}) {
				if (!l->fresh) continue;
				if (l->tex && (l->tw != l->w || l->th != l->h)) { gs_texture_destroy(l->tex); l->tex = nullptr; }
				if (!l->tex) l->tex = gs_texture_create(l->w, l->h, GS_BGRA, 1, nullptr, GS_DYNAMIC);
				if (l->tex) gs_texture_set_image(l->tex, l->px.data(), l->w * 4, false);
				l->tw = l->w; l->th = l->h; l->ts = l->style;
				l->fresh = false;
			}
		}
		// Logo depois de trocar o jeito, o desenho velho não serve no tamanho novo.
		if (!c->base.tex || c->base.ts != st) return;
		obs_source_draw(c->base.tex, 0, 0, 0, 0, false);
		if ((st != MU_DISC && st != MU_DISCNAME) || !c->disc.tex || c->disc.ts != st || !c->shine.tex) return;
		const float side = st == MU_DISC ? 600.f : 268.f, at = st == MU_DISC ? 0.f : 16.f;
		const double turn = (obs_get_video_frame_time() % 6000000000ULL) / 6e9; // uma volta a cada 6 segundos
		gs_matrix_push();
		gs_matrix_translate3f(at + side / 2, at + side / 2, 0);
		gs_matrix_push();
		gs_matrix_rotaa4f(0, 0, 1, (float)(turn * 6.283185307));
		gs_matrix_translate3f(-side / 2, -side / 2, 0);
		obs_source_draw(c->disc.tex, 0, 0, (uint32_t)side, (uint32_t)side, false);
		gs_matrix_pop();
		gs_matrix_translate3f(-side / 2, -side / 2, 0);
		obs_source_draw(c->shine.tex, 0, 0, (uint32_t)side, (uint32_t)side, false);
		gs_matrix_pop();
	};
	obs_register_source(&i);
}
