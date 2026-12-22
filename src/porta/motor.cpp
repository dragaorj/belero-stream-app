// Troca os nomes das fontes do OBS do Windows pelos da plataforma. O contrato de cada função está no motor.h.
//  Linux: X11 (xshm_input_v2, xcomposite_input) ou, numa sessão Wayland, a escolha de tela do sistema (PipeWire); v4l2, PulseAudio.
//  Mac: screen_capture, macos-avcapture, CoreAudio. Escrito pelos nomes do OBS 32, sem Mac para testar.
//  O texto não usa o text_ft2: ele não tem fundo, caixa, alinhamento nem contorno com medida. O "fyw_texto" daqui desenha igual ao do Windows.
#define PORTA_MOTOR_CPP // aqui os nomes do OBS são os de verdade
#include "motor.h"
#include "porta.h"
#include <algorithm>
#include <atomic>
#include <cairo-ft.h>
#include <cairo.h>
#include <cmath>
#include <csignal>
#include <cstring>
#include <graphics/vec2.h>
#include <dirent.h>
#include <map>
#include <memory>
#include <mutex>
#include <chrono>
#include <thread>
#include <set>
#include <sys/stat.h>
#include <unistd.h>
#include <util/platform.h>
#ifdef __APPLE__
#include <CoreGraphics/CoreGraphics.h>
#include <mach-o/dyld.h>
#include <IOSurface/IOSurface.h>
#else
#include <fcntl.h>
#include <linux/videodev2.h>
#include <obs-nix-platform.h>
#include <sys/ioctl.h>
#ifdef TEM_X11
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#undef None
#undef Bool
#undef Status
#undef Success
#endif
#endif
using std::max;
using std::min;
using std::string;

std::wstring TrOut(const std::wstring &s); // main.cpp

// ---------- o motivo ----------
static std::mutex whyMx;
static std::wstring why;
static void Why(const wchar_t *t)
{
	std::lock_guard<std::mutex> g(whyMx);
	why = t;
}
std::wstring PxMotivo()
{
	std::wstring t;
	{ std::lock_guard<std::mutex> g(whyMx); t.swap(why); }
	return t.empty() ? t : TrOut(t);
}

// ---------- onde está o motor ----------
static bool There(const string &f) { return !f.empty() && !access(f.c_str(), R_OK); }
static string AppDir()
{
	char b[4096];
#ifdef __APPLE__
	uint32_t n = sizeof b;
	if (_NSGetExecutablePath(b, &n)) return ".";
	char *r = realpath(b, nullptr);
	string s = r ? r : b;
	free(r);
#else
	const ssize_t n = readlink("/proc/self/exe", b, sizeof b);
	string s(b, n > 0 ? n : 0);
#endif
	const size_t c = s.rfind('/');
	return c == s.npos ? "." : s.substr(0, c);
}
#ifdef __APPLE__
// O motor é um OBS.app inteiro, ou as mesmas pastas dentro do nosso.
static string Core(const string &base) { return base + "/Contents/Frameworks/libobs.framework/Versions/A/Resources/"; }
static string Inside(const string &base, const string &n) { return base + "/Contents/PlugIns/" + n + ".plugin/Contents/MacOS/" + n; }
static string DataOf(const string &base, const string &n) { return base + "/Contents/PlugIns/" + n + ".plugin/Contents/Resources/"; }
#else
// O motor tem a mesma arrumação de um /usr: lib/obs-plugins, lib/libobs-opengl.so e share/obs.
static string Core(const string &base) { return base + "/share/obs/libobs/"; }
static const std::vector<string> &Libs()
{
	static const std::vector<string> v = [] {
		std::vector<string> o;
		const string b = PxMotorDir();
		for (const char *t : {"/lib/" 
#ifdef __aarch64__
			"aarch64-linux-gnu"
#else
			"x86_64-linux-gnu"
#endif
			, "/lib64", "/lib"}) if (There(b + t + "/obs-plugins")) o.push_back(b + t);
		return o;
	}();
	return v;
}
static string Inside(const string &, const string &n)
{
	for (auto &l : Libs()) if (There(l + "/obs-plugins/" + n + ".so")) return l + "/obs-plugins/" + n + ".so";
	return "";
}
static string DataOf(const string &base, const string &n) { return base + "/share/obs/obs-plugins/" + n + "/"; }
#endif
string PxMotorDir()
{
	static const string d = [] {
#ifdef __APPLE__
		const string a = AppDir(), own = a.substr(0, a.rfind("/Contents/"));
		if (There(Core(own))) return own;
#endif
		const string m = AppDir() + "/motor";
		return There(Core(m)) ? m : string(OBS_DIR_U8);
	}();
	return d;
}
const char *PxGraficos()
{
	// Com o caminho inteiro: o nome sem número só existe em quem tem as peças de desenvolvimento.
	static const string f = [] {
#ifdef __APPLE__
		for (const char *t : {"/Contents/Frameworks/libobs-opengl.dylib"}) if (There(PxMotorDir() + t)) return PxMotorDir() + t;
#else
		for (auto &l : Libs()) for (const char *t : {"/libobs-opengl.so.30", "/libobs-opengl.so"}) if (There(l + t)) return l + t;
#endif
		return string("libobs-opengl");
	}();
	return f.c_str();
}
static string cfgAt;
#if !defined(__APPLE__) && defined(TEM_X11)
static Display *dpy; // só do motor: a janela do app tem a dela
#endif
bool PxInicia(const char *lang, const char *cfgDir)
{
	cfgAt = PxBarra(cfgDir);
	os_mkdirs(cfgAt.c_str()); // as peças criam a pasta delas aqui dentro, mas não esta
	signal(SIGPIPE, SIG_IGN); // se o programa que junta o mkv cair, o app continua
#ifndef __APPLE__
#ifdef TEM_X11
	XInitThreads();
	if (!dpy) dpy = XOpenDisplay(nullptr);
	if (!dpy) { blog(LOG_ERROR, "Belero: sem tela X11 (DISPLAY)"); return false; }
	// Uma janela de outro programa pode sumir no meio da pergunta; de fábrica, isso fecharia o app.
	XSetErrorHandler([](Display *, XErrorEvent *e) {
		static std::atomic<int> n{0};
		if (n++ < 20) blog(LOG_INFO, "X11: erro %d no pedido %d", e->error_code, e->request_code);
		return 0;
	});
	obs_set_nix_platform(OBS_NIX_PLATFORM_X11_EGL);
	obs_set_nix_platform_display(dpy);
#else
	blog(LOG_ERROR, "Belero: feito sem X11, o motor nao tem onde desenhar");
	return false;
#endif
#endif
	if (!(obs_startup)(lang, cfgAt.c_str(), nullptr)) return false;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
	obs_add_data_path(Core(PxMotorDir()).c_str());
#pragma GCC diagnostic pop
	return true;
}
bool PxTela(HWND h, gs_window &w)
{
	PxNativa n;
	if (!PxJanelaNativa(h, n)) { blog(LOG_ERROR, "Belero: previa sem janela do sistema"); return false; }
#ifdef __APPLE__
	w.view = (__bridge decltype(w.view))n.view;
	return n.view != nullptr;
#else
	if (!n.id) { blog(LOG_ERROR, "Belero: previa sem janela X11"); return false; }
#ifdef TEM_X11
	// O motor fala por outra conexão: a janela precisa já ter chegado ao servidor.
	if (n.display) XSync((Display *)n.display, False);
	w.display = dpy;
#endif
	w.id = (uint32_t)n.id;
	return true;
#endif
}

// ---------- módulos ----------
static bool Has(const char *id) { return obs_source_get_display_name(id) != nullptr; }
static std::set<string> opened;
static bool Open(const string &n)
{
	if (opened.count(n)) return true;
	const string f = Inside(PxMotorDir(), n);
	obs_module_t *m = nullptr;
	if (!There(f)) { blog(LOG_WARNING, "Belero: falta a peca %s em %s", n.c_str(), PxMotorDir().c_str()); return false; }
	opened.insert(n); // mesmo recusada, não é para tentar de novo como plugin
	if (obs_open_module(&m, f.c_str(), DataOf(PxMotorDir(), n).c_str()) == MODULE_SUCCESS && obs_init_module(m)) return true;
	blog(LOG_WARNING, "Belero: %s nao ligou neste computador", n.c_str());
	return false;
}
static void RegisterText();
static void RegisterPortal();
bool PxCarrega(const char *mod)
{
	const string m = mod;
	if (m == "obs-text") { RegisterText(); return true; }
	if (m == "obs-browser") {
		if (Open(m)) return true;
		Why(L"Página, chat e convidado por link precisam do navegador do OBS, que não veio nesta instalação.");
		return false;
	}
#ifdef __APPLE__
	if (m == "win-capture") return Open("mac-capture"); // tela, janela e som
	if (m == "win-dshow") return Open("mac-avcapture");
	if (m == "win-wasapi") return Open("mac-capture");
	if (m == "obs-nvenc") return Open("mac-videotoolbox");
#else
	if (m == "win-capture") { const bool x = Open("linux-capture"), p = Open("linux-pipewire"); RegisterPortal(); return x || p; }
	if (m == "win-dshow") return Open("linux-v4l2");
	if (m == "win-wasapi") return Open("linux-pulseaudio");
#endif
	return Open(m);
}
std::vector<PxPlug> PxPlugins()
{
	std::vector<PxPlug> v;
	auto names = [](const string &d) {
		std::vector<string> o;
		if (DIR *h = opendir(d.c_str())) {
			while (dirent *e = readdir(h)) if (e->d_name[0] != '.') o.push_back(e->d_name);
			closedir(h);
		}
		std::sort(o.begin(), o.end());
		return o;
	};
	auto put = [&](const string &n, const string &f, const string &d) { if (There(f) && !opened.count(n)) v.push_back({n, f, d}); };
	const char *home = getenv("HOME");
#ifdef __APPLE__
	const string own = string(home ? home : "") + "/Library/Application Support/obs-studio/plugins/";
	for (auto &p : names(own)) if (p.size() > 7 && !p.compare(p.size() - 7, 7, ".plugin")) {
		const string n = p.substr(0, p.size() - 7);
		put(n, own + p + "/Contents/MacOS/" + n, own + p + "/Contents/Resources/");
	}
	for (auto &p : names(PxMotorDir() + "/Contents/PlugIns")) if (p.size() > 7 && !p.compare(p.size() - 7, 7, ".plugin")) {
		const string n = p.substr(0, p.size() - 7);
		put(n, Inside(PxMotorDir(), n), DataOf(PxMotorDir(), n));
	}
#else
	const char *x = getenv("XDG_CONFIG_HOME");
	const string own = (x && *x ? string(x) : string(home ? home : "") + "/.config") + "/obs-studio/plugins/";
	for (auto &n : names(own)) put(n, own + n + "/bin/64bit/" + n + ".so", own + n + "/data/");
	for (auto &l : Libs()) for (auto &p : names(l + "/obs-plugins")) if (p.size() > 3 && !p.compare(p.size() - 3, 3, ".so")) {
		const string n = p.substr(0, p.size() - 3);
		// Só servem dentro da janela do OBS.
		if (n == "frontend-tools" || n == "obs-websocket" || n == "decklink-output-ui" || n == "decklink-captions" || n == "obs-browser") continue;
		put(n, l + "/obs-plugins/" + p, DataOf(PxMotorDir(), n));
	}
#endif
	return v;
}

// ---------- texto ----------
// Os mesmos ajustes do text_gdiplus: font, text, color, outline*, bk_*, align, valign, extents*.
struct Txt { gs_texture_t *tex = nullptr; int w = 0, h = 0; string was; };
struct TxtGl { cairo_scaled_font_t *f; unsigned long g; float adv; bool space; };
static cairo_scaled_font_t *Scaled(cairo_font_face_t *f, double em)
{
	cairo_matrix_t m, id;
	cairo_matrix_init_scale(&m, em, em);
	cairo_matrix_init_identity(&id);
	cairo_font_options_t *o = cairo_font_options_create();
	cairo_font_options_set_antialias(o, CAIRO_ANTIALIAS_GRAY);
	cairo_font_options_set_hint_style(o, CAIRO_HINT_STYLE_NONE);
	cairo_font_options_set_hint_metrics(o, CAIRO_HINT_METRICS_OFF);
	cairo_scaled_font_t *s = cairo_scaled_font_create(f, &m, &id, o);
	cairo_font_options_destroy(o);
	return s;
}
static uint32_t Next(const string &s, size_t &i)
{
	const unsigned char c = s[i++];
	int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
	uint32_t u = n == 3 ? c & 7 : n == 2 ? c & 15 : n == 1 ? c & 31 : c;
	while (n-- > 0 && i < s.size() && (s[i] & 0xC0) == 0x80) u = u << 6 | (s[i++] & 63);
	return u;
}
// O cairo entrega a cor multiplicada direto; o motor mistura em luz linear, então a conta precisa ser feita lá.
static void Linear(uint32_t *px, size_t n)
{
	static const std::vector<uint8_t> t = [] {
		std::vector<uint8_t> t(65536);
		auto lin = [](float c) { return c <= .04045f ? c / 12.92f : powf((c + .055f) / 1.055f, 2.4f); };
		auto back = [](float c) { return c <= .0031308f ? c * 12.92f : 1.055f * powf(c, 1 / 2.4f) - .055f; };
		for (int a = 1; a < 256; a++) for (int c = 0; c < 256; c++) t[a << 8 | c] = (uint8_t)lroundf(255 * back(lin(min(1.f, c / (float)a)) * a / 255.f));
		return t;
	}();
	for (size_t i = 0; i < n; i++) {
		const uint32_t v = px[i], a = v >> 24;
		if (a && a < 255) px[i] = a << 24 | t[a << 8 | (v >> 16 & 255)] << 16 | t[a << 8 | (v >> 8 & 255)] << 8 | t[a << 8 | (v & 255)];
	}
}
static void TextDraw(Txt &t, obs_data_t *d)
{
	const string all = obs_data_get_json_with_defaults(d);
	if (all == t.was) return; // o relógio e o chat chamam toda hora com o mesmo texto
	t.was = all;
	obs_data_t *f = obs_data_get_obj(d, "font");
	string face = f ? obs_data_get_string(f, "face") : "", style = f ? obs_data_get_string(f, "style") : "";
	int size = f ? (int)obs_data_get_int(f, "size") : 0;
	const long long fl = f ? obs_data_get_int(f, "flags") : 0;
	if (f) obs_data_release(f);
	if (size <= 0) size = 36;
	int weight = fl & 1 || style.find("Bold") != string::npos ? 700 : 400;
	if (face.find("Semibold") != string::npos) weight = max(weight, 600);
	// A Segoe UI é da Microsoft. Aqui entra a Inter, que o app já traz e que é a mais parecida.
	if (face.empty() || !face.compare(0, 8, "Segoe UI")) face = "Inter";
	const string text = obs_data_get_string(d, "text");
	const bool line = obs_data_get_bool(d, "outline"), box = obs_data_get_bool(d, "extents"), wrap = box && obs_data_get_bool(d, "extents_wrap");
	const float ow = line ? (float)obs_data_get_int(d, "outline_size") : 0;
	const int bx = (int)obs_data_get_int(d, "extents_cx"), by = (int)obs_data_get_int(d, "extents_cy");

	// No Windows o tamanho é a altura da linha, não a da letra.
	std::vector<cairo_scaled_font_t *> fonts;
	std::vector<const wchar_t *> more = {
#ifdef __APPLE__
		L"Apple Color Emoji", L"Helvetica Neue", L"Hiragino Sans", L"PingFang SC", L"Apple SD Gothic Neo", L"Geeza Pro", L"Kohinoor Devanagari", L"Apple Symbols"
#else
		L"Noto Color Emoji", L"Noto Sans", L"DejaVu Sans", L"Noto Sans CJK JP", L"Noto Sans Arabic", L"Noto Sans Devanagari", L"Noto Sans Symbols2"
#endif
	};
	cairo_font_extents_t fe{};
	{
		cairo_scaled_font_t *one = Scaled(PxLetra(PxW(face.c_str()).c_str(), weight, (fl & 2) != 0), 100);
		cairo_scaled_font_extents(one, &fe);
		const double em = fe.ascent + fe.descent > 1 ? size * 100 / (fe.ascent + fe.descent) : size * .8;
		cairo_scaled_font_destroy(one);
		fonts.push_back(Scaled(PxLetra(PxW(face.c_str()).c_str(), weight, (fl & 2) != 0), em));
		cairo_scaled_font_extents(fonts[0], &fe);
		size_t next = 0;
		// ---- letras e linhas ----
		auto glyph = [&](const string &s, uint32_t u) {
			auto in = [&](cairo_scaled_font_t *q, TxtGl &g) {
				cairo_glyph_t *v = nullptr;
				int n = 0;
				if (cairo_scaled_font_text_to_glyphs(q, 0, 0, s.c_str(), (int)s.size(), &v, &n, nullptr, nullptr, nullptr) || !n) { cairo_glyph_free(v); return false; }
				cairo_text_extents_t e;
				cairo_scaled_font_glyph_extents(q, v, 1, &e);
				g = {q, v[0].index, (float)e.x_advance, u == ' '};
				cairo_glyph_free(v);
				return g.g != 0;
			};
			TxtGl g{fonts[0], 0, 0, false}, o;
			if (in(fonts[0], g)) return g;
			for (size_t i = 1;; i++) {
				if (i == fonts.size()) {
					if (next == more.size()) return g; // ninguém tem: fica o quadradinho
					fonts.push_back(Scaled(PxLetra(more[next++], 400), em));
				}
				if (in(fonts[i], o)) return o;
			}
		};
		std::vector<std::vector<TxtGl>> lines(1);
		auto wide = [](const std::vector<TxtGl> &l) { float w = 0; for (auto &g : l) w += g.adv; return w; };
		const float room = max(1.f, bx - ow);
		float now = 0;
		for (size_t i = 0; i < text.size();) {
			const size_t at = i;
			const uint32_t u = Next(text, i);
			if (u == '\n') { lines.emplace_back(); now = 0; continue; }
			if (u < 32 || u == 0x200D || (u >= 0xFE00 && u <= 0xFE0F)) continue;
			const TxtGl g = glyph(text.substr(at, i - at), u);
			lines.back().push_back(g);
			now += g.adv;
			if (!wrap || now <= room || g.space || lines.back().size() < 2) continue;
			// Passou da caixa: a última palavra desce; palavra maior que a caixa quebra no meio.
			auto &l = lines.back();
			size_t k = l.size() - 1;
			while (k && !l[k - 1].space) k--;
			if (!k) k = l.size() - 1;
			std::vector<TxtGl> rest(l.begin() + k, l.end());
			l.resize(k);
			now = wide(rest);
			lines.push_back(rest);
		}
		while (lines.size() > 1 && lines.back().empty()) lines.pop_back();
		for (auto &l : lines) while (wrap && !l.empty() && l.back().space) l.pop_back();

		float tw = 0;
		const float lh = (float)(fe.ascent + fe.descent), th = lh * lines.size();
		for (auto &l : lines) tw = max(tw, wide(l));
		const int w = min(8192, max(2, box ? bx : (int)ceilf(tw + ow))), h = min(8192, max(2, box ? by : (int)ceilf(th + ow)));
		cairo_surface_t *sf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
		cairo_t *c = cairo_create(sf);
		auto paint = [&](const char *color, const char *op) {
			const unsigned v = (unsigned)obs_data_get_int(d, color); // 0xBBGGRR
			cairo_set_source_rgba(c, (v & 255) / 255., (v >> 8 & 255) / 255., (v >> 16 & 255) / 255., obs_data_get_int(d, op) / 100.);
		};
		if (obs_data_get_int(d, "bk_opacity") > 0) { paint("bk_color", "bk_opacity"); cairo_paint(c); }
		const string al = obs_data_get_string(d, "align"), va = obs_data_get_string(d, "valign");
		float y = va == "bottom" ? h - th - ow / 2 : va == "center" ? (h - th) / 2 : ow / 2;
		std::vector<cairo_glyph_t> put;
		std::vector<cairo_scaled_font_t *> who;
		for (auto &l : lines) {
			const float lw = wide(l);
			float x = al == "right" ? w - lw - ow / 2 : al == "center" ? (w - lw) / 2 : ow / 2;
			for (auto &g : l) { put.push_back({g.g, x, y + fe.ascent}); who.push_back(g.f); x += g.adv; }
			y += lh;
		}
		if (line && ow > 0) {
			paint("outline_color", "outline_opacity");
			for (size_t i = 0; i < put.size(); i++) { cairo_set_scaled_font(c, who[i]); cairo_glyph_path(c, &put[i], 1); }
			cairo_set_line_width(c, ow);
			cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
			cairo_stroke(c);
		}
		paint("color", "opacity");
		for (size_t i = 0; i < put.size(); i++) { cairo_set_scaled_font(c, who[i]); cairo_show_glyphs(c, &put[i], 1); }
		cairo_destroy(c);
		cairo_surface_flush(sf);
		uint32_t *px = (uint32_t *)cairo_image_surface_get_data(sf);
		if (px) {
			Linear(px, (size_t)w * h);
			const uint8_t *p = (const uint8_t *)px;
			obs_enter_graphics();
			if (t.tex && t.w == w && t.h == h) gs_texture_set_image(t.tex, p, w * 4, false);
			else { gs_texture_destroy(t.tex); t.tex = gs_texture_create(w, h, GS_BGRA, 1, &p, GS_DYNAMIC); }
			t.w = w;
			t.h = h;
			obs_leave_graphics();
		}
		cairo_surface_destroy(sf);
	}
	for (auto *q : fonts) cairo_scaled_font_destroy(q);
}
static void RegisterText()
{
	static bool done;
	if (done) return;
	done = true;
	obs_source_info i{};
	i.id = "fyw_texto";
	i.type = OBS_SOURCE_TYPE_INPUT;
	i.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_SRGB | OBS_SOURCE_CAP_DISABLED; // fora da lista de plugins
	i.get_name = [](void *) { return "Texto"; };
	i.get_defaults = [](obs_data_t *d) {
		for (const char *k : {"color", "gradient_color", "outline_color"}) obs_data_set_default_int(d, k, 0xFFFFFF);
		for (const char *k : {"opacity", "outline_opacity"}) obs_data_set_default_int(d, k, 100);
		obs_data_set_default_int(d, "outline_size", 2);
		obs_data_set_default_string(d, "align", "left");
		obs_data_set_default_string(d, "valign", "top");
		obs_data_set_default_bool(d, "extents_wrap", true);
		obs_data_set_default_int(d, "extents_cx", 100);
		obs_data_set_default_int(d, "extents_cy", 100);
	};
	i.create = [](obs_data_t *d, obs_source_t *) -> void * { Txt *t = new Txt; TextDraw(*t, d); return t; };
	i.destroy = [](void *p) {
		Txt *t = (Txt *)p;
		obs_enter_graphics();
		gs_texture_destroy(t->tex);
		obs_leave_graphics();
		delete t;
	};
	i.update = [](void *p, obs_data_t *d) { TextDraw(*(Txt *)p, d); };
	i.get_width = [](void *p) { return (uint32_t)((Txt *)p)->w; };
	i.get_height = [](void *p) { return (uint32_t)((Txt *)p)->h; };
	i.video_render = [](void *p, gs_effect_t *) {
		Txt &t = *(Txt *)p;
		if (!t.tex) return;
		gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_PREMULTIPLIED_ALPHA);
		const bool was = gs_framebuffer_srgb_enabled();
		gs_enable_framebuffer_srgb(true);
		gs_blend_state_push();
		gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
		gs_effect_set_texture_srgb(gs_effect_get_param_by_name(e, "image"), t.tex);
		while (gs_effect_loop(e, "Draw")) gs_draw_sprite(t.tex, 0, t.w, t.h);
		gs_blend_state_pop();
		gs_enable_framebuffer_srgb(was);
	};
	obs_register_source(&i);
}

// ---------- fontes que nasceram com o nome do Windows ----------
struct Rec { const char *win; bool off; };
static std::mutex recMx;
static std::map<const obs_source_t *, Rec> recs;
static thread_local const char *birth; // o sinal "source_create" chega antes de a fonte entrar em recs
const char *PxId(const obs_source_t *s)
{
	{
		std::lock_guard<std::mutex> g(recMx);
		auto i = recs.find(s);
		if (i != recs.end()) return i->second.win;
	}
	return birth ? birth : obs_source_get_id(s);
}
const char *PxTipo(const char *id)
{
	const char *q, *u;
	for (size_t i = 0; id && obs_enum_input_types2(i, &q, &u); i++) if (!strcmp(u, id)) return (obs_get_latest_input_type_id)(id);
	return nullptr;
}
struct Opt { string name, id; long long n; };
// As opções de uma lista de ajustes da fonte. As de imagem só respondem com uma fonte aberta: sem ela, abre uma de passagem.
static std::vector<Opt> List(const char *id, const char *prop, obs_source_t *src)
{
	std::vector<Opt> v;
	obs_source_t *own = nullptr;
	if (src && strcmp(obs_source_get_id(src), id)) src = nullptr; // nos testes a tela é um desenho
	if (!src && !strstr(id, "input_capture") && !strstr(id, "output_capture")) src = own = (obs_source_create_private)(id, "lista", nullptr);
	obs_properties_t *ps = src ? obs_source_properties(src) : obs_get_source_properties(id);
	obs_property_t *p = ps ? obs_properties_get(ps, prop) : nullptr;
	if (p && obs_property_get_type(p) == OBS_PROPERTY_LIST) for (size_t i = 0; i < obs_property_list_item_count(p); i++) {
		if (obs_property_list_item_disabled(p, i)) continue;
		const char *n = obs_property_list_item_name(p, i);
		const bool text = obs_property_list_format(p) == OBS_COMBO_FORMAT_STRING;
		const char *s = text ? obs_property_list_item_string(p, i) : nullptr;
		v.push_back({n ? n : "", s ? s : "", text ? 0 : obs_property_list_item_int(p, i)});
	}
	obs_properties_destroy(ps);
	if (own) obs_source_release(own);
	return v;
}
static string Enc(const string &s) { string o; for (char c : s) c == '#' ? o += "#22" : c == ':' ? o += "#3A" : o += c; return o; }
static string Dec(string s)
{
	for (size_t p; (p = s.find("#3A")) != s.npos;) s.replace(p, 3, ":");
	for (size_t p; (p = s.find("#22")) != s.npos;) s.replace(p, 3, "#");
	return s;
}
struct Mon { std::wstring id, name; int x, y, w, h; bool first; };
static std::vector<Mon> Mons()
{
	std::vector<Mon> v;
	for (DWORD i = 0;; i++) {
		DISPLAY_DEVICEW a{}, b{};
		DEVMODEW d{};
		a.cb = b.cb = sizeof a;
		d.dmSize = sizeof d;
		if (!EnumDisplayDevicesW(nullptr, i, &a, 0)) break;
		if (!(a.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP)) continue;
		if (!EnumDisplayDevicesW(a.DeviceName, 0, &b, EDD_GET_DEVICE_INTERFACE_NAME) || !b.DeviceID[0]) continue;
		if (!EnumDisplaySettingsW(a.DeviceName, ENUM_CURRENT_SETTINGS, &d)) continue;
		v.push_back({b.DeviceID, b.DeviceString[0] ? b.DeviceString : a.DeviceName, (int)d.dmPosition.x, (int)d.dmPosition.y, (int)d.dmPelsWidth, (int)d.dmPelsHeight, !d.dmPosition.x && !d.dmPosition.y});
	}
	std::stable_sort(v.begin(), v.end(), [](const Mon &a, const Mon &b) { return a.first > b.first; });
	return v;
}
// "DP-1 (1920x1080 @ 0,0)" no Linux e "Tela: 1920x1080 @ 0,0" no Mac: o que casa é o lugar.
static const Opt *MonOpt(const std::vector<Opt> &all, const Mon &m)
{
	const Opt *near = nullptr;
	for (auto &o : all) {
		const size_t at = o.name.rfind(" @ ");
		int x, y, w = 0;
		if (at == o.name.npos || sscanf(o.name.c_str() + at, " @ %d,%d", &x, &y) != 2) continue;
		const size_t c = o.name.find_last_of(" (:", at - 1);
		w = atoi(o.name.c_str() + (c == o.name.npos ? 0 : c + 1));
		if (x == m.x && y == m.y) { if (w == m.w) return &o; near = &o; }
	}
	return near;
}

#ifndef __APPLE__
// ---------- Wayland: quem escolhe a tela ou a janela é a caixa do sistema ----------
// As duas capturas de tela do app dividem uma escolha só, e a caixa só aparece quando a tela vai ser mostrada.
// O sistema devolve uma chave; com ela guardada, a caixa não aparece de novo ao abrir o app.
struct Son { obs_source_t *src; int uses; };
static std::map<string, Son> sons;
static std::recursive_mutex sonMx;
static const char *PortalId(bool win)
{
#ifdef FYW_MEDIR
	if (const char *q = getenv("FYW_PORTAL")) return q; // uma fonte de mentira no lugar da caixa do sistema
#endif
	const char *one = win ? "pipewire-window-capture-source" : "pipewire-desktop-capture-source";
	return Has(one) ? one : "pipewire-screen-capture-source";
}
static bool Wayland()
{
#ifdef FYW_MEDIR
	if (getenv("FYW_PORTAL")) return true;
#endif
	const char *t = getenv("XDG_SESSION_TYPE");
	return t && !strcmp(t, "wayland");
}
static obs_data_t *Keys() { obs_data_t *d = obs_data_create_from_json_file_safe((cfgAt + "/portal.json").c_str(), "bak"); return d ? d : obs_data_create(); }
static void KeysSave(obs_data_t *d)
{
	const string f = cfgAt + "/portal.json";
	obs_data_save_json_safe(d, f.c_str(), "tmp", "bak");
	chmod(f.c_str(), 0600); // a chave deixa ver a tela sem perguntar
}
struct Portal { obs_source_t *me; string key; bool shown = false; obs_source_t *son = nullptr; float t = 0; bool cur = false; };
static void SonDrop(Portal &p)
{
	std::lock_guard<std::recursive_mutex> g(sonMx);
	if (!p.son) return;
	obs_source_dec_showing(p.son);
	for (auto i = sons.begin(); i != sons.end(); ++i) if (i->second.src == p.son) { if (!--i->second.uses) { obs_source_release(p.son); sons.erase(i); } break; }
	p.son = nullptr;
}
static void SonTake(Portal &p)
{
	std::lock_guard<std::recursive_mutex> g(sonMx);
	if (p.son || p.key.empty() || !p.shown) return;
	Son &s = sons[p.key];
	if (!s.src) {
		obs_data_t *k = Keys(), *d = obs_data_create();
		obs_data_set_string(d, "RestoreToken", obs_data_get_string(k, p.key.c_str()));
		obs_data_set_bool(d, "ShowCursor", p.cur = cfg.cursor);
		s = {(obs_source_create_private)(PortalId(p.key[0] == 'j'), p.key.c_str(), d), 0};
		obs_data_release(d);
		obs_data_release(k);
	}
	if (!s.src) { sons.erase(p.key); p.key.clear(); return; }
	s.uses++;
	p.son = s.src;
	obs_source_inc_showing(p.son);
}
// Mede e desenha sem segurar a trava: quem cria a fonte segura a trava e espera pelos gráficos.
static obs_source_t *SonRef(void *q) { std::lock_guard<std::recursive_mutex> g(sonMx); Portal &p = *(Portal *)q; return p.son ? obs_source_get_ref(p.son) : nullptr; }
static void PortalSet(void *q, obs_data_t *d)
{
	Portal &p = *(Portal *)q;
	const string mon = obs_data_get_string(d, "monitor_id"), win = obs_data_get_string(d, "window");
	string key;
	if (!mon.compare(0, 7, "portal:")) key = "tela" + mon.substr(7);
	else if (const size_t a = win.find(":portal"); a != win.npos) key = "janela" + std::to_string(atoi(win.c_str() + a + 7));
	std::lock_guard<std::recursive_mutex> g(sonMx);
	if (key == p.key) return;
	SonDrop(p);
	p.key = key;
	SonTake(p);
	if (key.empty()) return;
	// O número mais novo fica anotado: é ele que a lista mostra como a escolha de agora.
	obs_data_t *k = Keys();
	const bool tela = key[0] == 't';
	const int n = atoi(key.c_str() + (tela ? 4 : 6));
	if (n > obs_data_get_int(k, tela ? "telas" : "janelas")) { obs_data_set_int(k, tela ? "telas" : "janelas", n); KeysSave(k); }
	obs_data_release(k);
}
static void RegisterPortal()
{
	obs_source_info i{};
	i.id = "fyw_portal";
	i.type = OBS_SOURCE_TYPE_INPUT;
	i.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_SRGB | OBS_SOURCE_CAP_DISABLED;
	i.get_name = [](void *) { return "Tela"; };
	i.create = [](obs_data_t *d, obs_source_t *s) -> void * { Portal *p = new Portal; p->me = s; PortalSet(p, d); return p; };
	i.destroy = [](void *q) { SonDrop(*(Portal *)q); delete (Portal *)q; };
	i.update = PortalSet;
	i.show = [](void *q) { ((Portal *)q)->shown = true; SonTake(*(Portal *)q); };
	i.hide = [](void *q) { ((Portal *)q)->shown = false; }; // a escolha continua aberta: reabrir chamaria a caixa outra vez
	i.get_width = [](void *q) { obs_source_t *s = SonRef(q); const uint32_t n = s ? obs_source_get_width(s) : 0; obs_source_release(s); return n; };
	i.get_height = [](void *q) { obs_source_t *s = SonRef(q); const uint32_t n = s ? obs_source_get_height(s) : 0; obs_source_release(s); return n; };
	i.video_render = [](void *q, gs_effect_t *) { if (obs_source_t *s = SonRef(q)) { obs_source_video_render(s); obs_source_release(s); } };
	i.video_tick = [](void *q, float sec) {
		Portal &p = *(Portal *)q;
		if ((p.t += sec) < 2) return;
		p.t = 0;
		std::lock_guard<std::recursive_mutex> g(sonMx);
		if (!p.son) return;
		if (p.cur != cfg.cursor) {
			obs_data_t *d = obs_data_create();
			obs_data_set_bool(d, "ShowCursor", p.cur = cfg.cursor);
			(obs_source_update)(p.son, d);
			obs_data_release(d);
		}
		obs_source_save(p.son);
		obs_data_t *d = obs_source_get_settings(p.son), *k = Keys();
		const string t = obs_data_get_string(d, "RestoreToken");
		if (!t.empty() && t != obs_data_get_string(k, p.key.c_str())) { obs_data_set_string(k, p.key.c_str(), t.c_str()); KeysSave(k); }
		obs_data_release(k);
		obs_data_release(d);
	};
	obs_register_source(&i);
}

// ---------- janelas no X11 ----------
struct Jan { unsigned long id; string title, cls, prog; };
static std::vector<Jan> Jans()
{
	std::vector<Jan> v;
#ifdef TEM_X11
	if (!dpy) return v;
	auto prop = [](Window w, const char *n, Atom type, unsigned long &count) {
		Atom t = 0;
		int f = 0;
		unsigned long left = 0;
		unsigned char *b = nullptr;
		count = 0;
		if (XGetWindowProperty(dpy, w, XInternAtom(dpy, n, False), 0, 65536, False, type, &t, &f, &count, &left, &b)) { count = 0; return (unsigned char *)nullptr; }
		return b;
	};
	unsigned long n = 0, c = 0;
	unsigned char *all = prop(DefaultRootWindow(dpy), "_NET_CLIENT_LIST", XA_WINDOW, n);
	for (unsigned long i = 0; all && i < n; i++) {
		const Window w = ((Window *)all)[i];
		Jan j{w};
		if (unsigned char *b = prop(w, "_NET_WM_NAME", XInternAtom(dpy, "UTF8_STRING", False), c)) { j.title.assign((char *)b, c); XFree(b); }
		if (char *b = nullptr; j.title.empty() && XFetchName(dpy, w, &b) && b) { j.title = b; XFree(b); }
		if (unsigned char *b = prop(w, "WM_CLASS", XA_STRING, c)) { j.cls = (char *)b; XFree(b); }
		if (unsigned char *b = prop(w, "_NET_WM_PID", XA_CARDINAL, c)) {
			const long pid = c ? *(long *)b : 0;
			XFree(b);
			if (pid == (long)getpid()) continue; // o próprio app
			char p[4096];
			const ssize_t k = pid > 0 ? readlink(("/proc/" + std::to_string(pid) + "/exe").c_str(), p, sizeof p) : -1;
			if (k > 0) { j.prog.assign(p, k); j.prog.erase(0, j.prog.rfind('/') + 1); }
		}
		if (j.title.empty()) continue;
		if (j.prog.empty()) j.prog = j.cls;
		v.push_back(j);
	}
	if (all) XFree(all);
#endif
	return v;
}
// "título:classe:programa" vira o que o xcomposite_input espera. Título de navegador muda toda hora: se não achar, vale a classe e o programa.
static string JanNow(const string &want)
{
	const size_t b = want.rfind(':'), a = b == want.npos || !b ? want.npos : want.rfind(':', b - 1);
	if (a == want.npos) return "";
	const string t = Dec(want.substr(0, a)), c = Dec(want.substr(a + 1, b - a - 1)), p = Dec(want.substr(b + 1));
	const auto all = Jans();
	for (int pass = 0; pass < 2; pass++) for (auto &j : all) if (j.cls == c && j.prog == p && (pass || j.title == t)) return std::to_string(j.id) + "\r\n" + j.title + "\r\n" + j.cls;
	return "0\r\n" + t + "\r\n" + c; // ainda fechada: o plugin espera por ela
}

// ---------- webcam ----------
struct ModoCam { uint32_t fmt; int w, h; };
static int CamOpen(const string &dev) { return open(dev.c_str(), O_RDWR | O_NONBLOCK | O_CLOEXEC); }
static int Ask(int f, unsigned long what, void *p) { int r; do r = ioctl(f, what, p); while (r < 0 && errno == EINTR); return r; }
// Os tamanhos que a câmera promete a 30 quadros, só nos formatos que o OBS sabe ler.
static std::vector<ModoCam> CamModes(const string &dev)
{
	std::vector<ModoCam> v;
	const int f = CamOpen(dev);
	if (f < 0) return v;
	for (uint32_t fmt : {V4L2_PIX_FMT_NV12, V4L2_PIX_FMT_YUYV, V4L2_PIX_FMT_UYVY, V4L2_PIX_FMT_YUV420, V4L2_PIX_FMT_MJPEG}) {
		bool has = false;
		for (v4l2_fmtdesc d{0, V4L2_BUF_TYPE_VIDEO_CAPTURE}; !has && !Ask(f, VIDIOC_ENUM_FMT, &d); d.index++) has = d.pixelformat == fmt;
		if (!has) continue;
		auto fast = [&](int w, int h) {
			v4l2_frmivalenum i{};
			i.pixel_format = fmt;
			i.width = w;
			i.height = h;
			for (; !Ask(f, VIDIOC_ENUM_FRAMEINTERVALS, &i); i.index++) {
				const v4l2_fract &q = i.type == V4L2_FRMIVAL_TYPE_DISCRETE ? i.discrete : i.stepwise.min;
				const double fps = q.numerator ? q.denominator / (double)q.numerator : 0;
				if (i.type == V4L2_FRMIVAL_TYPE_DISCRETE ? fabs(fps - 30) < .1 : fps > 29.9) return true;
				if (i.type != V4L2_FRMIVAL_TYPE_DISCRETE) break;
			}
			return false;
		};
		v4l2_frmsizeenum s{};
		s.pixel_format = fmt;
		for (; !Ask(f, VIDIOC_ENUM_FRAMESIZES, &s); s.index++) {
			if (s.type == V4L2_FRMSIZE_TYPE_DISCRETE) { if (fast(s.discrete.width, s.discrete.height)) v.push_back({fmt, (int)s.discrete.width, (int)s.discrete.height}); continue; }
			for (int h : {480, 720, 1080, 1440, 2160}) {
				const int w = h * 16 / 9 / 2 * 2;
				if (w <= (int)s.stepwise.max_width && h <= (int)s.stepwise.max_height && fast(w, h)) v.push_back({fmt, w, h});
			}
			break;
		}
	}
	close(f);
	return v;
}
static string CamPath(const string &id) { const size_t c = id.rfind(':'); return c == id.npos ? "" : Dec(id.substr(c + 1)); }
static std::vector<Dev> CamList()
{
	std::vector<Dev> v;
	// O /dev/video muda de número quando a câmera troca de porta; o nome em by-id não.
	std::map<string, string> fixed;
	if (DIR *d = opendir("/dev/v4l/by-id")) {
		while (dirent *e = readdir(d)) {
			const string p = string("/dev/v4l/by-id/") + e->d_name;
			if (char *r = e->d_name[0] == '.' ? nullptr : realpath(p.c_str(), nullptr)) { fixed.emplace(r, p); free(r); }
		}
		closedir(d);
	}
	std::vector<int> num;
	if (DIR *d = opendir("/dev")) {
		int n;
		while (dirent *e = readdir(d)) if (sscanf(e->d_name, "video%d", &n) == 1) num.push_back(n);
		closedir(d);
	}
	std::sort(num.begin(), num.end());
	for (int n : num) {
		const string p = "/dev/video" + std::to_string(n);
		const int f = CamOpen(p);
		if (f < 0) { blog(LOG_INFO, "Webcam %s: %s", p.c_str(), strerror(errno)); continue; }
		v4l2_capability c{};
		v4l2_fmtdesc q{0, V4L2_BUF_TYPE_VIDEO_CAPTURE};
		const bool ok = !Ask(f, VIDIOC_QUERYCAP, &c) && ((c.capabilities & V4L2_CAP_DEVICE_CAPS ? c.device_caps : c.capabilities) & V4L2_CAP_VIDEO_CAPTURE) && !Ask(f, VIDIOC_ENUM_FMT, &q);
		close(f);
		if (!ok) continue; // câmera tem uma segunda entrada que só leva dados
		const string name = (const char *)c.card;
		v.push_back({PxW((Enc(name) + ":" + Enc(fixed.count(p) ? fixed[p] : p)).c_str()), PxW(name.c_str())});
	}
	return v;
}
#else
static void RegisterPortal() {}
static bool Wayland() { return false; }
#endif

// ---------- a tabela ----------
static bool Is(const char *a, const char *b) { return !strcmp(a, b); }
// O id daqui; nulo quando não há par, com o motivo já anotado. Quem não é do Windows passa direto.
static const char *Pair(const char *id)
{
	if (!strncmp(id, "text_gdiplus", 12)) return "fyw_texto";
#ifdef __APPLE__
	if (Is(id, "monitor_capture") || Is(id, "window_capture")) return "screen_capture";
	if (Is(id, "dshow_input")) return "macos-avcapture";
	if (Is(id, "wasapi_input_capture")) return "coreaudio_input_capture";
	if (Is(id, "wasapi_output_capture") || Is(id, "wasapi_process_output_capture")) return "sck_audio_capture";
	if (Is(id, "game_capture")) { Why(L"A captura de jogo só existe no Windows. Adicione a tela ou a janela do jogo."); return nullptr; }
#else
	if (Is(id, "monitor_capture")) return Wayland() ? "fyw_portal" : "xshm_input_v2";
	if (Is(id, "window_capture")) return Wayland() ? "fyw_portal" : "xcomposite_input";
	if (Is(id, "dshow_input")) return "v4l2_input";
	if (Is(id, "wasapi_input_capture")) return "pulse_input_capture";
	if (Is(id, "wasapi_output_capture")) return "pulse_output_capture";
	if (Is(id, "wasapi_process_output_capture")) { Why(L"O som de um programa só ainda não funciona no Linux. Use o som do PC."); return nullptr; }
	if (Is(id, "game_capture")) {
		if (Has("vkcapture-source")) return "vkcapture-source"; // plugin obs-vkcapture
		Why(L"A captura de jogo só existe no Windows. Adicione a tela ou a janela do jogo.");
		return nullptr;
	}
#endif
	return id;
}
static const wchar_t *Missing(const char *id)
{
	return Is(id, "monitor_capture") ? L"A captura de tela do OBS não abriu neste computador."
#ifdef __APPLE__
	  : Is(id, "window_capture") ? L"A captura de janela do OBS não abriu neste computador."
#else
	  : Is(id, "window_capture") ? L"Este ambiente de trabalho não deixa capturar janela. Use a tela inteira."
#endif
	  : Is(id, "dshow_input") ? L"A peça da webcam do OBS não abriu neste computador."
	  : !strncmp(id, "wasapi_", 7) ? L"A peça de som do OBS não abriu neste computador." : L"Esta fonte não existe nesta instalação do OBS.";
}
// Acrescenta em d os ajustes com o nome daqui. Só olha o que veio em d; full é tudo que a fonte tem.
static void Turn(const char *win, obs_data_t *d, obs_data_t *full, bool off, obs_source_t *me)
{
	auto has = [&](const char *k) { return obs_data_has_user_value(d, k); };
	auto str = [&](const char *k) { return string(obs_data_get_string(full, k)); };
	if (Is(win, "monitor_capture")) {
#ifdef __APPLE__
		obs_data_set_int(d, "type", 0);
		if (has("capture_cursor")) obs_data_set_bool(d, "show_cursor", obs_data_get_bool(d, "capture_cursor"));
#else
		if (Wayland()) return; // o fyw_portal lê o monitor_id
		obs_data_set_bool(d, "show_cursor", obs_data_get_bool(full, "capture_cursor")); // quem desenha a setinha é o app
#endif
		if (!has("monitor_id")) return;
		const std::wstring id = PxW(str("monitor_id").c_str());
#ifdef __APPLE__
		const auto all = List("screen_capture", "display_uuid", me);
#else
		const auto all = List("xshm_input_v2", "screen", me);
#endif
		for (auto &m : Mons()) if (m.id == id) {
			const Opt *o = MonOpt(all, m);
			if (!o) { blog(LOG_WARNING, "Belero: o motor nao ve o monitor em %d,%d", m.x, m.y); return; }
#ifdef __APPLE__
			obs_data_set_string(d, "display_uuid", o->id.c_str());
#else
			obs_data_set_int(d, "screen", o->n);
#endif
			return;
		}
		if (!id.empty()) blog(LOG_WARNING, "Belero: o monitor escolhido nao esta ligado");
	} else if (Is(win, "window_capture")) {
		if (has("cursor")) obs_data_set_bool(d, "show_cursor", obs_data_get_bool(d, "cursor"));
		const string w = str("window");
#ifdef __APPLE__
		obs_data_set_int(d, "type", 1);
		if (!has("window") || w.empty()) return;
		// Aqui "window" é o número da janela. O texto do Windows muda de nome para não se perder.
		obs_data_erase(d, "window");
		obs_data_set_string(d, "belero_janela", w.c_str());
		const size_t b = w.rfind(':'), a = b == w.npos || !b ? w.npos : w.rfind(':', b - 1);
		if (a == w.npos) return;
		const string t = Dec(w.substr(0, a)), p = "[" + Dec(w.substr(b + 1)) + "] ";
		const auto all = List("screen_capture", "window", me);
		for (int pass = 0; pass < 2; pass++) for (auto &o : all) if (pass ? !o.name.compare(0, p.size(), p) : o.name == p + t) { obs_data_set_int(d, "window", o.n); return; }
#else
		if (Wayland()) return;
		if (has("client_area")) obs_data_set_bool(d, "include_border", !obs_data_get_bool(d, "client_area"));
		if (has("window")) obs_data_set_string(d, "capture_window", w.empty() ? "" : JanNow(w).c_str());
#endif
	} else if (Is(win, "dshow_input")) {
#ifdef __APPLE__
		if (has("video_device_id")) { const string v = str("video_device_id"); obs_data_set_string(d, "device", off ? "" : Dec(v.substr(v.rfind(':') + 1)).c_str()); }
		else if (off) obs_data_set_string(d, "device", "");
		obs_data_set_bool(d, "use_preset", true);
		if (has("resolution") || has("res_type")) {
			const int h = atoi(str("resolution").c_str() + str("resolution").find('x') + 1);
			obs_data_set_string(d, "preset", !obs_data_get_int(full, "res_type") ? "AVCaptureSessionPresetHigh" : h > 1080 ? "AVCaptureSessionPreset3840x2160" : h > 720 ? "AVCaptureSessionPreset1920x1080" : "AVCaptureSessionPreset1280x720");
		}
#else
		const string dev = CamPath(str("video_device_id"));
		obs_data_set_string(d, "device_id", off ? "" : dev.c_str());
		if (!has("video_device_id") && !has("resolution") && !has("res_type")) return;
		int w = 0, h = 0;
		long long fmt = -1, size = -1, fps = -1;
		// No Windows "resolution" é um texto; aqui é um número com o mesmo nome. O texto fica guardado à parte.
		if (*obs_data_get_string(d, "resolution")) { obs_data_set_string(d, "belero_tam", obs_data_get_string(d, "resolution")); obs_data_set_string(full, "belero_tam", obs_data_get_string(d, "resolution")); }
		if (obs_data_get_int(full, "res_type") == 1 && sscanf(str("belero_tam").c_str(), "%dx%d", &w, &h) == 2 && !off) {
			for (auto &m : CamModes(dev)) if (m.w == w && m.h == h) { fmt = m.fmt; break; }
			size = (long long)w << 16 | h;
			fps = 1 << 16 | 30; // um trinta avos de segundo por quadro
		}
		obs_data_set_int(d, "pixelformat", fmt);
		obs_data_set_int(d, "resolution", size);
		obs_data_set_int(d, "framerate", fps);
#endif
	}
#ifdef __APPLE__
	else if (Is(win, "wasapi_output_capture")) obs_data_set_int(d, "type", 0); // o som do Mac inteiro
	else if (Is(win, "wasapi_process_output_capture")) {
		obs_data_set_int(d, "type", 1);
		if (has("window")) { const string w = str("window"); obs_data_set_string(d, "application", Dec(w.substr(w.rfind(':') + 1)).c_str()); obs_data_erase(d, "window"); }
	}
#endif
}
static obs_data_t *Copy(obs_data_t *a, obs_data_t *b)
{
	obs_data_t *d = obs_data_create();
	if (a) obs_data_apply(d, a);
	if (b) obs_data_apply(d, b);
	return d;
}
// A webcam do Windows abre e fecha por este pedido; aqui, fechar é ficar sem aparelho.
static void CamActive(void *q, calldata_t *c)
{
	obs_source_t *s = (obs_source_t *)q;
	const bool on = calldata_bool(c, "active");
	{ std::lock_guard<std::mutex> g(recMx); auto i = recs.find(s); if (i == recs.end()) return; i->second.off = !on; }
	obs_data_t *cur = obs_source_get_settings(s), *d = Copy(cur, nullptr);
	Turn("dshow_input", d, d, !on, s);
	(obs_source_update)(s, d);
	obs_data_release(d);
	obs_data_release(cur);
	if (!on) obs_source_output_video(s, nullptr);
}
obs_source_t *PxCria(const char *id, const char *name, obs_data_t *d, obs_data_t *hot, bool priv)
{
#ifdef __APPLE__
	// Sem a permissão, a imagem da tela vem preta e sem aviso. O pedido é do próprio Mac e leva até o ajuste; vale depois de reabrir o app.
	static bool asked;
	if (!asked && !strcmp(id, "monitor_capture")) { asked = true; if (!CGPreflightScreenCaptureAccess()) { blog(LOG_WARNING, "Belero: o Mac ainda nao deixou ver a tela"); CGRequestScreenCaptureAccess(); } }
#endif
	const char *mine = Pair(id);
	if (!mine) { blog(LOG_WARNING, "Belero: %s nao tem par aqui", id); return nullptr; }
#ifdef __APPLE__
	static bool diag; // TEMPORARIO: so para a maquina de teste
	if (!diag && getenv("BELERO_DIAG")) {
		diag = true;
		std::thread([] {
			for (int i = 0; i < 25; i++) {
				std::this_thread::sleep_for(std::chrono::seconds(3));
				if (!obs_initialized()) return;
				obs_source_t *t = obs_get_source_by_name("Tela");
				obs_data_t *c = t ? obs_source_get_settings(t) : nullptr;
				blog(LOG_WARNING, "diag: Tela %ux%u ativa %d mostrando %d fps %.1f quadro %.0f ms atrasos %u ajustes %s", t ? obs_source_get_width(t) : 0, t ? obs_source_get_height(t) : 0, t ? obs_source_active(t) : -1, t ? obs_source_showing(t) : -1, obs_get_active_fps(), obs_get_average_frame_time_ns() / 1e6, obs_get_lagged_frames(), c ? obs_data_get_json(c) : "-");
				// A imagem da fonte pura (sem filtros), com filtros e de um retangulo feito na hora.
				if (t && i % 4 == 1) {
					string say;
					obs_enter_graphics();
					gs_texrender_t *r = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
					gs_stagesurf_t *st = gs_stagesurface_create(256, 192, GS_BGRA);
					// [3]: uma imagem do sistema (IOSurface) pintada por nos, sem captura nenhuma. Vazia aqui = a maquina nao sabe desenhar nenhuma delas.
					gs_texture_t *mine4s[2] = {}, *&mine4 = mine4s[0];
					for (int q = 0; q < 2; q++) {
						int w4 = 256, h4 = 192, b4 = q ? 8 : 4; uint32_t f4 = q ? 'RGhA' : 'BGRA';
						CFNumberRef n[4] = {CFNumberCreate(nullptr, kCFNumberIntType, &w4), CFNumberCreate(nullptr, kCFNumberIntType, &h4), CFNumberCreate(nullptr, kCFNumberIntType, &b4), CFNumberCreate(nullptr, kCFNumberSInt32Type, &f4)};
						const void *ks[4] = {kIOSurfaceWidth, kIOSurfaceHeight, kIOSurfaceBytesPerElement, kIOSurfacePixelFormat};
						CFDictionaryRef dd = CFDictionaryCreate(nullptr, ks, (const void **)n, 4, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
						IOSurfaceRef io = IOSurfaceCreate(dd);
						if (io) {
							IOSurfaceLock(io, 0, nullptr);
							for (int y = 0; y < h4; y++) for (int x = 0; x < w4; x++) {
								uint8_t *ln4 = (uint8_t *)IOSurfaceGetBaseAddress(io) + y * IOSurfaceGetBytesPerRow(io);
								if (q) ((uint64_t *)ln4)[x] = 0x3C00380034003A00ull; // meio-real: 0,75 0,25 0,5 1
								else ((uint32_t *)ln4)[x] = 0xFF1060F0u;
							}
							IOSurfaceUnlock(io, 0, nullptr);
							mine4s[q] = gs_texture_create_from_iosurface(io);
						}
					}
					for (int k = 0; k < 6; k++) {
						gs_texrender_reset(r);
						if (!gs_texrender_begin(r, 256, 192)) { say += " sem alvo"; continue; }
						vec4 cl; vec4_set(&cl, 0.2f, 0.f, 0.f, 1.f);
						gs_clear(GS_CLEAR_COLOR, &cl, 0, 0);
						gs_ortho(0, 1024, 0, 768, -100, 100);
						gs_blend_state_push(); gs_blend_function(GS_BLEND_ONE, GS_BLEND_ZERO);
						if (k == 0) obs_source_default_render(t);
						else if (k == 1) obs_source_video_render(t);
						else if (k == 5) { // sem os filtros
							auto liga = [](obs_source_t *, obs_source_t *f, void *v) { obs_source_set_enabled(f, v != nullptr); };
							obs_source_enum_filters(t, liga, nullptr); obs_source_video_render(t); obs_source_enum_filters(t, liga, t);
						}
						else if (k >= 3) { gs_texture_t *mine4 = mine4s[k - 3]; gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_DEFAULT_RECT); gs_effect_set_texture(gs_effect_get_param_by_name(e, "image"), mine4); while (mine4 && gs_effect_loop(e, "Draw")) gs_draw_sprite(mine4, 0, 1024, 768); }
						else { gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_SOLID); vec4 v; vec4_set(&v, 0, 1, 0, 1); gs_effect_set_vec4(gs_effect_get_param_by_name(e, "color"), &v); while (gs_effect_loop(e, "Solid")) gs_draw_sprite(nullptr, 0, 1024, 768); }
						gs_blend_state_pop();
						gs_texrender_end(r);
						gs_stage_texture(st, gs_texrender_get_texture(r));
						uint8_t *px; uint32_t ln;
						std::set<uint32_t> cs; char b[99] = "";
						if (gs_stagesurface_map(st, &px, &ln)) {
							for (int y = 0; y < 192; y++) for (int x = 0; x < 256; x++) cs.insert(((uint32_t *)(px + y * ln))[x]);
							snprintf(b, sizeof b, " [%d] %d cores, meio %08x canto %08x", k, (int)cs.size(), ((uint32_t *)(px + 96 * ln))[128], ((uint32_t *)px)[0]);
							gs_stagesurface_unmap(st);
						}
						say += b;
					}
					gs_stagesurface_destroy(st);
					gs_texrender_destroy(r);
					if (mine4s[1]) gs_texture_destroy(mine4s[1]); else say += " sem RGhA";
					if (mine4) gs_texture_destroy(mine4); else say += " sem IOSurface";
					obs_leave_graphics();
					blog(LOG_WARNING, "diag: imagem%s", say.c_str());
				}
				obs_data_release(c);
				obs_source_release(t);
			}
		}).detach();
	}
#endif
	if (!Has(mine)) {
		Why(Missing(id));
		blog(LOG_WARNING, "Belero: %s (%s) nao existe nesta instalacao", id, mine);
		return nullptr;
	}
	const bool win = mine != id;
	static const char *const WIN[] = {"monitor_capture", "window_capture", "game_capture", "dshow_input", "wasapi_input_capture", "wasapi_output_capture", "wasapi_process_output_capture", "text_gdiplus", "text_gdiplus_v2", "text_gdiplus_v3"};
	const char *fixed = id;
	for (const char *w : WIN) if (Is(w, id)) fixed = w; // o id que veio pode não durar tanto quanto a fonte
	const bool cam = Is(fixed, "dshow_input"), off = cam && d && obs_data_has_user_value(d, "active") && !obs_data_get_bool(d, "active");
	obs_data_t *all = win ? Copy(d, nullptr) : d;
	if (win) { Turn(fixed, all, all, off, nullptr); birth = fixed; }
	obs_source_t *s = priv ? (obs_source_create_private)(mine, name, all) : (obs_source_create)(mine, name, all, hot);
	birth = nullptr;
	if (win) obs_data_release(all);
	if (!s) { blog(LOG_WARNING, "Belero: %s nao foi criada", mine); return nullptr; }
	if (win) {
		{ std::lock_guard<std::mutex> g(recMx); recs[s] = {fixed, off}; }
		signal_handler_connect(obs_source_get_signal_handler(s), "destroy", [](void *q, calldata_t *) { std::lock_guard<std::mutex> g(recMx); recs.erase((obs_source_t *)q); }, s);
		if (cam) proc_handler_add(obs_source_get_proc_handler(s), "void activate(bool active)", CamActive, s);
	}
	Why(L"");
	return s;
}
void PxAtualiza(obs_source_t *s, obs_data_t *d)
{
	Rec r{};
	{ std::lock_guard<std::mutex> g(recMx); auto i = recs.find(s); if (i != recs.end()) r = i->second; }
	if (!r.win || !d) { (obs_source_update)(s, d); return; }
	obs_data_t *cur = obs_source_get_settings(s), *own = Copy(d, nullptr), *full = Copy(cur, d);
	Turn(r.win, own, full, r.off, s);
	(obs_source_update)(s, own);
	obs_data_release(full);
	obs_data_release(own);
	obs_data_release(cur);
}

// ---------- aparelhos ----------
std::vector<Dev> PxAparelhos(int what, obs_source_t *src)
{
	std::vector<Dev> v;
	if (what == 0) {
#ifdef __APPLE__
		if (src) for (auto &o : List("macos-avcapture", "device", src)) if (!o.id.empty()) v.push_back({PxW((Enc(o.name) + ":" + Enc(o.id)).c_str()), PxW(o.name.c_str())});
#else
		v = CamList();
#endif
	} else if (what == 1 || what == 4) {
#ifdef __APPLE__
		if (what == 4) return {{L"default", TrOut(L"Som do Mac")}}; // o Mac só entrega o som inteiro
		const char *id = "coreaudio_input_capture";
#else
		const char *id = what == 1 ? "pulse_input_capture" : "pulse_output_capture";
#endif
		if (Has(id)) for (auto &o : List(id, "device_id", src)) if (!o.id.empty()) v.push_back({PxW(o.id.c_str()), PxW(o.name.c_str())});
	} else if (what == 2) {
#ifndef __APPLE__
		if (Wayland()) {
			obs_data_t *k = Keys();
			const long long n = max(1LL, obs_data_get_int(k, "telas"));
			obs_data_release(k);
			return {{L"portal:" + std::to_wstring(n), TrOut(L"Tela escolhida no sistema")}, {L"portal:" + std::to_wstring(n + 1), TrOut(L"Escolher outra tela")}};
		}
#endif
		for (auto &m : Mons()) v.push_back({m.id, m.name + L": " + std::to_wstring(m.w) + L"x" + std::to_wstring(m.h) + (m.first ? L" (" + TrOut(L"Principal") + L")" : L"")});
	} else {
#ifdef __APPLE__
		for (auto &o : List("screen_capture", "window", src)) {
			const size_t e = o.name.find("] ");
			if (o.name[0] != '[' || e == o.name.npos || e + 2 >= o.name.size()) continue;
			const string app = Enc(o.name.substr(1, e - 1)), t = o.name.substr(e + 2);
			if (t != "Belero Stream") v.push_back({PxW((Enc(t) + ":" + app + ":" + app).c_str()), PxW(t.c_str())});
		}
#else
		if (Wayland()) {
			obs_data_t *k = Keys();
			const std::wstring n = std::to_wstring(obs_data_get_int(k, "janelas") + 1), t = TrOut(L"Janela escolhida no sistema");
			obs_data_release(k);
			return {{t + L":portal" + n + L":" + TrOut(L"Janela"), t}};
		}
		for (auto &j : Jans()) v.push_back({PxW((Enc(j.title) + ":" + Enc(j.cls) + ":" + Enc(j.prog)).c_str()), PxW(j.title.c_str())});
#endif
	}
	return v;
}
string PxCamTamanho(const string &dev, bool big)
{
#ifndef __APPLE__
	int top = 0, wide = 0;
	for (auto &m : CamModes(CamPath(dev))) if (abs(m.w * 9 - m.h * 16) <= m.h && m.h >= 480 && m.h <= (big ? 2160 : 1080) && m.h > top) { top = m.h; wide = m.w; }
	if (top) return std::to_string(wide) + "x" + std::to_string(top);
#endif
	return "1280x720";
}

// ---------- codificadores ----------
const char *PxCodec(const char *id)
{
	auto there = [](const char *want) {
		const char *q;
		for (size_t i = 0; obs_enum_encoder_types(i, &q); i++) if (Is(q, want)) return true;
		return false;
	};
	if (there(id)) return id;
	const int c = Is(id, "obs_nvenc_h264_tex") ? 0 : Is(id, "obs_nvenc_hevc_tex") ? 1 : Is(id, "obs_nvenc_av1_tex") ? 2 : -1;
	if (c < 0) return nullptr;
#ifdef __APPLE__
	static const char *MY[] = {"com.apple.videotoolbox.videoencoder.ave.avc", "com.apple.videotoolbox.videoencoder.ave.hevc", ""};
#else
	static const char *MY[] = {"ffmpeg_vaapi_tex", "hevc_ffmpeg_vaapi_tex", "av1_ffmpeg_vaapi_tex"}; // AMD e Intel
#endif
	return there(MY[c]) ? MY[c] : nullptr;
}
obs_encoder_t *PxVideo(const char *id, const char *name, obs_data_t *d, obs_data_t *hot)
{
	const char *mine = PxCodec(id);
	if (!mine) { blog(LOG_WARNING, "Belero: codificador %s nao existe aqui", id); return nullptr; }
	if (mine == id) return (obs_video_encoder_create)(id, name, d, hot);
	obs_data_t *q = Copy(d, nullptr);
	const string pf = obs_data_get_string(d, "profile");
#ifdef __APPLE__
	obs_data_set_bool(q, "bframes", obs_data_get_int(d, "bf") > 0);
	if (string(obs_data_get_string(d, "rate_control")) == "VBR") obs_data_set_string(q, "rate_control", "ABR");
#else
	obs_data_set_int(q, "maxrate", obs_data_get_int(d, "max_bitrate"));
	obs_data_set_int(q, "bf", 0); // muita placa AMD recusa quadros B
	obs_data_erase(q, "profile"); // aqui é número
	if (!pf.empty()) obs_data_set_int(q, "profile", pf == "high" ? 100 : pf == "main" ? 77 : 578);
#endif
	obs_encoder_t *e = (obs_video_encoder_create)(mine, name, q, hot);
	obs_data_release(q);
	return e;
}
