// Janelas, mensagens, mouse, teclado, campo de texto e desenho simples, sobre SDL3. Notas de cada função: nos cabeçalhos.
// Só a linha de execução que criou as janelas mexe nelas; das outras valem PostMessageW, SendMessageW, InvalidateRect, SetTimer,
// GetCursorPos, GetCursorInfo, os monitores e o que é só de desenho (DC, bitmap).
//
// Como cada janela existe aqui:
//  - a principal e as que recebem o teclado: janela do SDL sem moldura, cuidada pelo sistema;
//  - as que ficam por cima sem tomar o foco (WS_POPUP + WS_EX_NOACTIVATE): janela do SDL que o sistema não organiza;
//  - as filhas: só um pedaço de desenho da de cima. Viram janela de verdade (X11 ou NSView) quando o motor pede, em PxJanelaNativa.
// O X11 é usado direto para o que o SDL não faz: recorte, transparência por ponto, as janelas dos outros programas, atalhos e teclas.
#include "porta.h"
#include <shellapi.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <SDL3/SDL.h>
#include <cairo.h>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#ifdef TEM_X11
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/XKBlib.h>
#ifdef TEM_XEXT
#include <X11/extensions/shape.h>
#include <X11/extensions/XShm.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#endif
#ifdef TEM_XFIXES
#include <X11/extensions/Xfixes.h>
#endif
#ifdef TEM_XTST
#include <X11/extensions/XTest.h>
#endif
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#endif
#include <spawn.h>
#include <sys/wait.h>
extern char **environ;

// O tradutor do main.cpp. Enquanto ninguém põe o Tr aqui, os textos saem em português.
static std::wstring Igual(const std::wstring &s) { return s; }
std::wstring (*PxTr)(const std::wstring &) = Igual;

// ---------- desenho simples ----------
enum { O_BMP = 1, O_PINCEL, O_LETRA, O_REG };
namespace { // os nomes daqui se repetem em outros arquivos: sem isto o ligador mistura um com o outro
struct Obj { int kind; explicit Obj(int k) : kind(k) {} virtual ~Obj() {} };
struct Bmp : Obj {
	int w, h, bpp;
	bool up; // de baixo para cima
	uint32_t *px;
	cairo_surface_t *s;
	Bmp(int W, int H, int bits = 32, bool Up = false) : Obj(O_BMP), w(W), h(H), bpp(bits), up(Up)
	{
		px = (uint32_t *)calloc((size_t)w * h + 1, 4);
		s = cairo_image_surface_create_for_data((unsigned char *)(up ? px + (size_t)w * (h - 1) : px), CAIRO_FORMAT_ARGB32, w, h, up ? -w * 4 : w * 4);
	}
	~Bmp() override { cairo_surface_finish(s); cairo_surface_destroy(s); free(px); }
	uint32_t *row(int y) { return px + (size_t)w * (up ? h - 1 - y : y); }
};
struct Pincel : Obj { COLORREF c; explicit Pincel(COLORREF q) : Obj(O_PINCEL), c(q) {} };
struct Letra : Obj {
	cairo_scaled_font_t *f = nullptr;
	int asc = 0, desc = 0, weight = 400;
	double max = 0;
	Letra() : Obj(O_LETRA) {}
	~Letra() override { if (f) cairo_scaled_font_destroy(f); }
};
struct Regiao : Obj { cairo_region_t *r; explicit Regiao(cairo_region_t *q) : Obj(O_REG), r(q) {} ~Regiao() override { cairo_region_destroy(r); } };
struct Win;
struct Dc {
	int kind = 0; // 0 memória, 1 janela, 2 a tela
	Bmp *b = nullptr, *own = nullptr;
	Letra *f = nullptr;
	COLORREF tc = 0, bc = 0xFFFFFF;
	Win *w = nullptr;
	RECT mud{0, 0, 0, 0}; // o que mudou e ainda não foi para a tela
	Dc() { std::lock_guard<std::mutex> g(M()); Vivos().insert(this); }
	~Dc() { std::lock_guard<std::mutex> g(M()); Vivos().erase(this); }
	// O código comum às vezes solta o HDC antes do Graphics que desenhava nele; o Windows aceita isso.
	static bool Vivo(Dc *d) { std::lock_guard<std::mutex> g(M()); return Vivos().count(d) != 0; }
	static std::set<Dc *> &Vivos() { static auto &s = *new std::set<Dc *>; return s; }
	static std::mutex &M() { static auto &m = *new std::mutex; return m; }
};
}
static Bmp *Vazio() { static Bmp *b = new Bmp(1, 1, 1); return b; }
static Letra *LetraFaz(const wchar_t *name, int h, int weight, bool it)
{
	Letra *l = new Letra;
	l->weight = weight;
	cairo_font_face_t *face = PxLetra(name, weight, it);
	cairo_font_options_t *o = cairo_font_options_create();
	cairo_font_options_set_antialias(o, CAIRO_ANTIALIAS_GRAY);
	cairo_font_options_set_hint_style(o, CAIRO_HINT_STYLE_SLIGHT);
	cairo_font_options_set_hint_metrics(o, CAIRO_HINT_METRICS_OFF);
	cairo_matrix_t m, one;
	cairo_matrix_init_identity(&one);
	double size = h < 0 ? -h : h ? h : 12;
	for (int i = 0; i < 2; i++) {
		cairo_matrix_init_scale(&m, size, size);
		l->f = cairo_scaled_font_create(face, &m, &one, o);
		cairo_font_extents_t e{};
		cairo_scaled_font_extents(l->f, &e);
		l->asc = (int)ceil(e.ascent - .01);
		l->desc = (int)ceil(e.descent - .01);
		l->max = e.max_x_advance;
		if (h <= 0 || i || e.ascent + e.descent <= 0) break;
		size *= h / (e.ascent + e.descent); // altura positiva: a da linha, não a da letra
		cairo_scaled_font_destroy(l->f);
	}
	cairo_font_options_destroy(o);
	return l;
}
static void Junta(RECT &a, const RECT &b)
{
	if (b.right <= b.left || b.bottom <= b.top) return;
	if (a.right <= a.left || a.bottom <= a.top) { a = b; return; }
	a = {std::min(a.left, b.left), std::min(a.top, b.top), std::max(a.right, b.right), std::max(a.bottom, b.bottom)};
}
static RECT Cruza(const RECT &a, const RECT &b) { return {std::max(a.left, b.left), std::max(a.top, b.top), std::min(a.right, b.right), std::min(a.bottom, b.bottom)}; }
static bool Tem(const RECT &r) { return r.right > r.left && r.bottom > r.top; }

// ---------- janelas: os dados ----------
namespace {
struct Icone { int std = 0, w = 0, h = 0, hx = 0, hy = 0; std::vector<uint32_t> px; SDL_Cursor *c = nullptr; bool share = false; }; // cor sem multiplicar pela transparência
struct Classe { std::wstring name; WNDPROC proc; UINT style; HICON icon, low; HCURSOR cur; HBRUSH bg; };
struct Escrita { // o campo de texto
	int a = 0, c = 0, ml = 0, mr = 0, ua = 0, uc = 0; // âncora e cursor da seleção, margens; os do desfazer
	double x = 0; // quanto o texto andou para a esquerda
	Letra *f = nullptr;
	std::wstring undo;
	bool can = false, drag = false, typed = false;
};
struct Palco { // a imagem pronta que vai para o servidor
	uint32_t *px = nullptr;
	int w = 0, h = 0;
#ifdef TEM_X11
	XImage *im = nullptr;
	GC gc = nullptr;
#ifdef TEM_XEXT
	XShmSegmentInfo shm{};
#endif
	bool shared = false, flying = false;
#endif
};
enum { SELO = 0x4E414A50 };
struct Win {
	int seal = SELO;
	Classe *cls = nullptr;
	WNDPROC proc = nullptr;
	LONG_PTR user = 0;
	DWORD style = 0, ex = 0;
	std::wstring text;
	Win *up = nullptr, *owner = nullptr;
	std::vector<Win *> kids; // a última fica por cima
	int id = 0, x = 0, y = 0, w = 0, h = 0;
	RECT normal{}, before{}; // o lugar quando não está maximizada, e o anterior
	double normalAt = 0;
	bool shown = false, iconic = false, zoomed = false, full = false, told = false, dead = false, junto = false; // junto: escondida porque a dona foi minimizada
	SDL_Window *sw = nullptr;
	SDL_WindowID sid = 0;
	unsigned long xid = 0;
	void *view = nullptr; // Mac
	bool argb = false, loose = false, x11 = false;
	Palco st;
	Bmp *back = nullptr;
	std::atomic<bool> inval{false};
	bool erase = false, ulw = false, leave = false, ncLeave = false;
	RECT bad{};
	int alpha = 255, round = 0;
	COLORREF edge = 0xFFFFFFFE;
	cairo_region_t *rgn = nullptr;
	std::vector<RECT> spans; // onde a janela transparente tem desenho
	std::map<std::wstring, HANDLE> props;
	HICON big = nullptr, low = nullptr;
	Escrita *ed = nullptr;
};
}
static std::map<std::wstring, Classe *> classes;
static std::vector<Win *> tops; // a última fica por cima
static Win *foc, *cap, *hov, *modal;
static std::thread::id ui;
static std::recursive_mutex mx; // fila, relógios e áreas a desenhar
static bool wm; // há um programa cuidando das janelas
static struct { Win *h; HBITMAP b; int x, y, w, hh; bool on; } caret;
static struct { Win *h = nullptr; int hit = 0; POINT at{}; RECT was{}; int state = 0; } mv; // 2: o sistema conduz; 3: conduzida aqui, sem ninguém cuidando das janelas
static BYTE ks[256]; // teclas e botões como estavam na mensagem de agora
static double Agora() { return SDL_GetTicksNS() / 1e6; }
static HWND H(Win *w) { return (HWND)w; }
// As janelas nunca saem da memória: uma mensagem atrasada encontra a marca de fechada em vez de lixo.
static Win *J(HWND h) { return h && !((uintptr_t)h & 7) && ((Win *)h)->seal == SELO && !((Win *)h)->dead ? (Win *)h : nullptr; }
static Win *Topo(Win *w) { while (w && w->up) w = w->up; return w; }
static bool Visivel(Win *w) { for (; w; w = w->up) if (!w->shown) return false; return true; }
static bool Dentro(Win *w, Win *of) { for (; w; w = w->up) if (w == of) return true; return false; }
static POINT Origem(Win *w) { POINT p{0, 0}; for (; w; w = w->up) { p.x += w->x; p.y += w->y; } return p; }
static void Acorda();
static LRESULT Manda(Win *w, UINT m, WPARAM a, LPARAM b) { return w && !w->dead && w->proc ? w->proc(H(w), m, a, b) : 0; }
static LRESULT EscritaProc(HWND h, UINT m, WPARAM w, LPARAM l);

// ---------- X11: uma conexão só nossa, que outras linhas de execução também podem usar ----------
#ifdef TEM_X11
static std::recursive_mutex xm;
static std::atomic<int> xerr{0};
static int XErro(Display *, XErrorEvent *e) { xerr = e->error_code; return 0; } // janela que fechou no meio do caminho não pode derrubar o app
// O X11 só tem um tratador de erro por programa, e o motor e o próprio OBS põem os deles depois. Quem vai olhar o xerr põe o nosso enquanto espera a resposta.
struct ComErro { XErrorHandler was; ComErro() { was = XSetErrorHandler(XErro); xerr = 0; } ~ComErro() { XSetErrorHandler(was); } };
static Display *Xis()
{
	static Display *d;
	static bool tried;
	std::lock_guard<std::recursive_mutex> g(xm);
	if (!tried) { tried = true; XSetErrorHandler(XErro); d = XOpenDisplay(nullptr); }
	return d;
}
static Display *sd; // a conexão do SDL, só na linha de execução das janelas
static Atom At(const char *n)
{
	static std::map<std::string, Atom> all;
	std::lock_guard<std::recursive_mutex> g(xm);
	auto i = all.find(n);
	if (i != all.end()) return i->second;
	return all[n] = XInternAtom(Xis(), n, False);
}
static std::vector<unsigned long> XNums(Window w, const char *k)
{
	std::vector<unsigned long> v;
	std::lock_guard<std::recursive_mutex> g(xm);
	if (!Xis()) return {};
	Atom t; int f = 0; unsigned long n = 0, more = 0; unsigned char *p = nullptr;
	if (XGetWindowProperty(Xis(), w, At(k), 0, 4096, False, AnyPropertyType, &t, &f, &n, &more, &p) == Success && p && f == 32) v.assign((unsigned long *)p, (unsigned long *)p + n);
	if (p) XFree(p);
	return v;
}
static std::string XStr(Window w, const char *k)
{
	std::string s;
	std::lock_guard<std::recursive_mutex> g(xm);
	if (!Xis()) return {};
	Atom t; int f = 0; unsigned long n = 0, more = 0; unsigned char *p = nullptr;
	if (XGetWindowProperty(Xis(), w, At(k), 0, 4096, False, AnyPropertyType, &t, &f, &n, &more, &p) == Success && p && f == 8) s.assign((char *)p, n);
	if (p) XFree(p);
	return s;
}
static bool XTem(Window w, const char *k, const char *a) { for (unsigned long v : XNums(w, k)) if (v == At(a)) return true; return false; }
static Window Raiz() { Display *d = Xis(); return d ? DefaultRootWindow(d) : 0; }
static bool Compoe() // há quem misture as janelas transparentes
{
	Display *d = Xis();
	if (!d) return false;
	std::lock_guard<std::recursive_mutex> g(xm);
	return XGetSelectionOwner(d, At(("_NET_WM_CM_S" + std::to_string(DefaultScreen(d))).c_str())) != 0;
}
// Janela de outro programa: o número dela com uma marca que nenhuma nossa tem.
static HWND DeFora(Window x) { for (Win *t : tops) if (t->xid == x) return H(t); return x ? (HWND)((uintptr_t)x << 4 | 1) : nullptr; }
static Window Fora(HWND h) { const uintptr_t v = (uintptr_t)h; return (v & 15) == 1 && v >> 4 <= 0xFFFFFFFFu ? (Window)(v >> 4) : 0; }
static void RaizMsg(Window w, const char *what, long a, long b, long c, long d, long e)
{
	std::lock_guard<std::recursive_mutex> g(xm);
	XEvent v{};
	v.xclient.type = ClientMessage; v.xclient.window = w; v.xclient.message_type = At(what); v.xclient.format = 32;
	const long q[5] = {a, b, c, d, e};
	memcpy(v.xclient.data.l, q, sizeof q);
	XSendEvent(Xis(), Raiz(), False, SubstructureNotifyMask | SubstructureRedirectMask, &v);
	XFlush(Xis());
}
// Tudo que está na tela, da frente para trás, já com o número da janela do programa e não o da moldura.
static std::vector<Window> Pilha()
{
	std::vector<Window> out;
	Display *d = Xis();
	if (!d) return out;
	std::lock_guard<std::recursive_mutex> g(xm);
	Window r, p, *k = nullptr;
	unsigned n = 0;
	if (!XQueryTree(d, Raiz(), &r, &p, &k, &n)) return out;
	for (unsigned i = n; i--;) {
		XWindowAttributes a{};
		if (!XGetWindowAttributes(d, k[i], &a) || a.map_state != IsViewable || a.c_class != InputOutput) continue;
		Window hit = 0;
		std::vector<Window> now{k[i]};
		for (int deep = 0; deep < 3 && !hit; deep++) {
			std::vector<Window> next;
			for (Window w : now) {
				if (!XNums(w, "WM_STATE").empty()) { hit = w; break; }
				Window *q = nullptr; unsigned m = 0;
				if (deep < 2 && XQueryTree(d, w, &r, &p, &q, &m) && q) { next.insert(next.end(), q, q + m); XFree(q); }
			}
			now = next;
		}
		out.push_back(hit ? hit : k[i]);
	}
	if (k) XFree(k);
	return out;
}
static bool ForaRect(Window x, RECT *r)
{
	std::lock_guard<std::recursive_mutex> g(xm);
	XWindowAttributes a{};
	Window c;
	int ox = 0, oy = 0;
	if (!Xis() || !XGetWindowAttributes(Xis(), x, &a) || !XTranslateCoordinates(Xis(), x, a.root, 0, 0, &ox, &oy, &c)) return false;
	*r = {ox, oy, ox + a.width, oy + a.height};
	return true;
}
static bool ForaVe(Window x)
{
	std::lock_guard<std::recursive_mutex> g(xm);
	XWindowAttributes a{};
	return Xis() && XGetWindowAttributes(Xis(), x, &a) && a.map_state == IsViewable;
}
static bool Wayland() { const char *s = getenv("WAYLAND_DISPLAY"); return s && *s; } // o app roda pelo XWayland, que não enxerga nem comanda os outros programas
#else
static HWND DeFora(unsigned long) { return nullptr; }
static unsigned long Fora(HWND) { return 0; }
#endif

// ---------- Mac: o pouco que precisa falar com o Cocoa. Os cabeçalhos dele brigam com os nomes do Windows, por isso é chamado pelo C ----------
#ifdef __APPLE__
namespace {
struct MacRect { double x, y, w, h; };
}
template <class R = void *, class... A> static R Oc(void *o, const char *sel, A... a) { return ((R(*)(void *, SEL, A...))objc_msgSend)(o, sel_registerName(sel), a...); }
static void *MacJanela(Win *t) { return t && t->sw ? SDL_GetPointerProperty(SDL_GetWindowProperties(t->sw), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr) : nullptr; }
#endif

// ---------- monitores ----------
namespace {
struct Mon { SDL_DisplayID id; RECT r, work; std::wstring name; float hz, scale; };
}
static std::vector<Mon> mons;
static float dens = 1; // pontos da tela em cada ponto do SDL: 1 no Linux, 2 no Mac de tela fina
static int Pt(int px) { return (int)lroundf(px / dens); }
static int Pn(float pt) { return (int)lroundf(pt * dens); }
static void Monitores()
{
	std::vector<Mon> v;
	const SDL_DisplayID first = SDL_GetPrimaryDisplay();
	const SDL_DisplayMode *dm = SDL_GetDesktopDisplayMode(first);
	dens = dm && dm->pixel_density > 0 ? dm->pixel_density : 1;
	int n = 0;
	SDL_DisplayID *all = SDL_GetDisplays(&n);
	for (int i = 0; i < n; i++) {
		Mon m{};
		SDL_Rect r{}, u{};
		m.id = all[i];
		SDL_GetDisplayBounds(m.id, &r);
		if (!SDL_GetDisplayUsableBounds(m.id, &u) || u.w < 1) u = r;
		m.r = {Pn(r.x), Pn(r.y), Pn(r.x + r.w), Pn(r.y + r.h)};
		m.work = {Pn(u.x), Pn(u.y), Pn(u.x + u.w), Pn(u.y + u.h)};
		const char *s = SDL_GetDisplayName(m.id);
		m.name = PxW(s ? s : "Monitor");
		const SDL_DisplayMode *q = SDL_GetCurrentDisplayMode(m.id);
		m.hz = q ? q->refresh_rate : 60;
		m.scale = SDL_GetDisplayContentScale(m.id) * dens;
		if (m.scale <= 0) m.scale = 1;
		if (m.id == first) v.insert(v.begin(), m); else v.push_back(m);
	}
	SDL_free(all);
	std::lock_guard<std::recursive_mutex> g(mx);
	mons = v;
}
static bool Liga();
static std::vector<Mon> Mons()
{
	if (ui == std::thread::id()) Liga();
	std::lock_guard<std::recursive_mutex> g(mx);
	return mons;
}
static HMONITOR Perto(const RECT &r, DWORD fl)
{
	const std::vector<Mon> v = Mons();
	long long best = 0, near = LLONG_MAX;
	const Mon *in = nullptr, *by = nullptr;
	for (auto &m : v) {
		const RECT c = Cruza(r, m.r);
		if (Tem(c)) { const long long a = (long long)(c.right - c.left) * (c.bottom - c.top); if (a > best) { best = a; in = &m; } }
		const long long dx = std::max(0, std::max(m.r.left - r.right, r.left - m.r.right)), dy = std::max(0, std::max(m.r.top - r.bottom, r.top - m.r.bottom));
		if (dx * dx + dy * dy < near) { near = dx * dx + dy * dy; by = &m; }
	}
	if (!in) in = fl == MONITOR_DEFAULTTONULL || v.empty() ? nullptr : fl == MONITOR_DEFAULTTOPRIMARY ? &v[0] : by;
	return in ? (HMONITOR)(uintptr_t)in->id : nullptr;
}
HMONITOR MonitorFromRect(const RECT *r, DWORD fl) { return Perto(*r, fl); }
HMONITOR MonitorFromPoint(POINT p, DWORD fl) { return Perto({p.x, p.y, p.x + 1, p.y + 1}, fl); }
HMONITOR MonitorFromWindow(HWND h, DWORD fl)
{
	RECT r{};
	if (!GetWindowRect(h, &r)) return Perto({INT_MIN / 4, INT_MIN / 4, INT_MIN / 4 + 1, INT_MIN / 4 + 1}, fl);
	return Perto(r, fl);
}
BOOL GetMonitorInfoW(HMONITOR h, MONITORINFO *i)
{
	const std::vector<Mon> v = Mons();
	for (size_t k = 0; k < v.size(); k++) if ((uintptr_t)v[k].id == (uintptr_t)h) { i->rcMonitor = v[k].r; i->rcWork = v[k].work; i->dwFlags = !k; return TRUE; }
	return FALSE;
}
BOOL EnumDisplayDevicesW(LPCWSTR dev, DWORD i, DISPLAY_DEVICEW *d, DWORD)
{
	const std::vector<Mon> v = Mons();
	const DWORD k = dev ? (DWORD)_wtoi(dev + std::min<size_t>(11, wcslen(dev))) - 1 : i;
	if (k >= v.size() || (dev && i)) return FALSE;
	const Mon &m = v[k];
	swprintf_s(d->DeviceName, L"\\\\.\\DISPLAY%d", (int)k + 1);
	wcsncpy_s(d->DeviceString, m.name.c_str(), _TRUNCATE);
	// O nome e o lugar: vale depois de reiniciar e separa dois monitores iguais.
	std::wstring id = m.name + L"@" + std::to_wstring(m.r.left) + L"," + std::to_wstring(m.r.top);
	wcsncpy_s(d->DeviceID, id.c_str(), _TRUNCATE);
	d->DeviceKey[0] = 0;
	d->StateFlags = DISPLAY_DEVICE_ATTACHED_TO_DESKTOP | (k ? 0 : DISPLAY_DEVICE_PRIMARY_DEVICE);
	return TRUE;
}
BOOL EnumDisplaySettingsW(LPCWSTR dev, DWORD mode, DEVMODEW *d)
{
	const std::vector<Mon> v = Mons();
	const DWORD k = dev ? (DWORD)_wtoi(dev + std::min<size_t>(11, wcslen(dev))) - 1 : 0;
	if (k >= v.size() || (mode && mode != ENUM_CURRENT_SETTINGS)) return FALSE;
	const Mon &m = v[k];
	d->dmPosition = {m.r.left, m.r.top};
	d->dmPelsWidth = m.r.right - m.r.left;
	d->dmPelsHeight = m.r.bottom - m.r.top;
	d->dmDisplayFrequency = (DWORD)lroundf(m.hz);
	return TRUE;
}

// ---------- ligar ----------
#ifdef TEM_X11
static void Entrega(HWND h, UINT m, WPARAM w, LPARAM l);
static bool SDLCALL Espia(void *, XEvent *e) // recado da outra cópia do app
{
	if (e->type != ClientMessage || e->xclient.message_type != At("_BELERO_RECADO")) return true;
	const long *q = e->xclient.data.l;
	// Só o "abra a janela": nenhuma outra mensagem de fora é aceita.
	if (q[0] >= WM_APP && q[0] < 0xC000 && !q[1] && q[2] == WM_LBUTTONUP) for (Win *t : tops) if (t->xid == e->xclient.window) Entrega(H(t), (UINT)q[0], 0, q[2]);
	return false;
}
#endif
static bool Liga()
{
	static int ok = -1;
	if (ok >= 0) return ok != 0;
	ui = std::this_thread::get_id();
	SDL_SetAppMetadata("Belero Stream", nullptr, "com.belero.stream");
	SDL_SetHint(SDL_HINT_APP_ID, "com.belero.stream");
	SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
	SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");
	SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
	SDL_SetHint(SDL_HINT_MOUSE_AUTO_CAPTURE, "0");
#ifndef __APPLE__ // no Mac o SDL só sabe pintar a janela pela placa: com "0" ela ficava vazia
	SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
#endif
#ifdef TEM_X11
	Xis();
	if (!getenv("SDL_VIDEODRIVER") && !getenv("SDL_VIDEO_DRIVER")) SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "x11"); // o motor desenha em janelas do X11
	SDL_SetX11EventHook(Espia, nullptr);
#endif
	ok = SDL_Init(SDL_INIT_VIDEO);
	if (!ok) { fprintf(stderr, "Belero Stream: não deu para abrir a tela (%s).\n", SDL_GetError()); return false; }
#ifdef TEM_X11
	if (Xis()) { const auto v = XNums(Raiz(), "_NET_SUPPORTING_WM_CHECK"); wm = !v.empty() && !XNums(v[0], "_NET_SUPPORTING_WM_CHECK").empty(); }
#else
	wm = true;
#endif
	Monitores();
	return true;
}

// ---------- da memória para a tela ----------
static void PalcoFecha(Win *t)
{
	Palco &p = t->st;
#ifdef TEM_X11
	if (sd && p.flying) XSync(sd, False);
	if (p.gc) XFreeGC(sd, p.gc);
	if (p.im) {
#ifdef TEM_XEXT
		if (p.shared) { XShmDetach(sd, &p.shm); XSync(sd, False); shmdt(p.shm.shmaddr); p.px = nullptr; }
#endif
		p.im->data = nullptr;
		XDestroyImage(p.im);
	}
#endif
	free(p.px);
	p = Palco();
}
static bool PalcoAbre(Win *t)
{
	Palco &p = t->st;
	if (p.px && p.w >= t->w && p.h >= t->h && p.w - t->w < 512 && p.h - t->h < 512) return true;
	PalcoFecha(t);
	p.w = std::max(1, (t->w + 63) / 64 * 64);
	p.h = std::max(1, (t->h + 63) / 64 * 64);
#ifdef TEM_X11
	if (t->x11) {
		XWindowAttributes a{};
		if (!XGetWindowAttributes(sd, t->xid, &a) || (a.depth != 24 && a.depth != 32) || a.visual->red_mask != 0xFF0000 || a.visual->blue_mask != 0xFF) { t->x11 = false; return PalcoAbre(t); }
		p.gc = XCreateGC(sd, t->xid, 0, nullptr);
#ifdef TEM_XEXT
		if (XShmQueryExtension(sd) && (p.im = XShmCreateImage(sd, a.visual, a.depth, ZPixmap, nullptr, &p.shm, p.w, p.h))) {
			p.shm.shmid = shmget(IPC_PRIVATE, (size_t)p.im->bytes_per_line * p.h, IPC_CREAT | 0600);
			p.shm.shmaddr = p.shm.shmid < 0 ? (char *)-1 : (char *)shmat(p.shm.shmid, nullptr, 0);
			bool ok = p.shm.shmaddr != (char *)-1;
			if (ok) { p.shm.readOnly = True; XSync(sd, False); ComErro e; XShmAttach(sd, &p.shm); XSync(sd, False); ok = !xerr; }
			if (p.shm.shmid >= 0) shmctl(p.shm.shmid, IPC_RMID, nullptr); // some sozinha quando os dois lados soltarem
			if (ok) { p.im->data = p.shm.shmaddr; p.px = (uint32_t *)p.im->data; p.shared = true; return true; }
			if (p.shm.shmaddr != (char *)-1) shmdt(p.shm.shmaddr);
			p.im->data = nullptr;
			XDestroyImage(p.im);
		}
#endif
		p.px = (uint32_t *)calloc((size_t)p.w * p.h, 4);
		p.im = XCreateImage(sd, a.visual, a.depth, ZPixmap, 0, (char *)p.px, p.w, p.h, 32, p.w * 4);
		return p.im != nullptr;
	}
#endif
	p.px = (uint32_t *)calloc((size_t)p.w * p.h, 4);
	return p.px != nullptr;
}
static void Fundo(Win *w)
{
	const int W = std::max(1, w->w), H_ = std::max(1, w->h);
	if (w->back && w->back->w == W && w->back->h == H_) return;
	Bmp *b = new Bmp(W, H_);
	if (w->back) { for (int y = 0; y < std::min(H_, w->back->h); y++) memcpy(b->row(y), w->back->row(y), (size_t)std::min(W, w->back->w) * 4); delete w->back; }
	w->back = b;
}
static uint32_t Vezes(uint32_t c, unsigned a) // de 0 a 255, nos quatro canais
{
	const uint32_t p = (c & 0xFF00FF) * a + 0x800080, q = (c >> 8 & 0xFF00FF) * a + 0x800080;
	return (p + (p >> 8 & 0xFF00FF)) >> 8 & 0xFF00FF | (q + (q >> 8 & 0xFF00FF)) & 0xFF00FF00;
}
static void Filhas(Win *w, int ox, int oy, const RECT &r, uint32_t *px, int stride)
{
	for (Win *k : w->kids) {
		if (!k->shown || k->xid || k->view) continue;
		const RECT c = Cruza(r, {ox + k->x, oy + k->y, ox + k->x + k->w, oy + k->y + k->h});
		if (!Tem(c)) continue;
		if (k->back) for (int y = c.top; y < c.bottom && y - oy - k->y < k->back->h; y++) {
			const uint32_t *s = k->back->row(y - oy - k->y);
			for (int x = c.left; x < c.right && x - ox - k->x < k->back->w; x++) px[(size_t)y * stride + x] = s[x - ox - k->x] | 0xFF000000;
		}
		Filhas(k, ox + k->x, oy + k->y, c, px, stride);
	}
}
static void Mostra(Win *w, RECT r)
{
	Win *t = w;
	for (; t->up; t = t->up) { if (t->xid || t->view || !t->shown) return; r = Cruza(r, {0, 0, t->w, t->h}); OffsetRect(&r, t->x, t->y); }
	r = Cruza(r, {0, 0, t->w, t->h});
	if (!t->sw || !t->shown || t->iconic || !t->back || !Tem(r) || !PalcoAbre(t)) return;
	Palco &p = t->st;
#ifdef TEM_X11
	if (p.flying) { XSync(sd, False); p.flying = false; } // o servidor ainda podia estar lendo a imagem anterior
#endif
	for (int y = r.top; y < r.bottom; y++) {
		uint32_t *o = p.px + (size_t)y * p.w;
		const int e = y < t->back->h ? std::min((int)r.right, t->back->w) : r.left;
		const uint32_t *s = e > r.left ? t->back->row(y) : nullptr;
		if (t->ulw) for (int x = r.left; x < e; x++) o[x] = s[x];
		else for (int x = r.left; x < e; x++) o[x] = s[x] | 0xFF000000;
		for (int x = std::max(e, (int)r.left); x < r.right; x++) o[x] = t->ulw ? 0 : 0xFF000000;
	}
	Filhas(t, 0, 0, r, p.px, p.w);
	if (t->argb) {
		const bool edge = t->edge != 0xFFFFFFFE;
		const uint32_t ec = 0xFF000000 | GetRValue(t->edge) << 16 | GetGValue(t->edge) << 8 | GetBValue(t->edge);
		const int q = std::max(t->round, 1);
		if (t->round || edge) for (int y = r.top; y < r.bottom; y++) {
			uint32_t *o = p.px + (size_t)y * p.w;
			const bool band = y < q || y >= t->h - q;
			for (int x = r.left; x < r.right; x++) {
				if (!band && x >= q && x < t->w - q) { x = std::min(t->w - q, (int)r.right) - 1; continue; }
				// Distância até a beirada, com o canto redondo.
				const float dx = std::max(0.f, q - std::min(x + .5f, t->w - x - .5f)), dy = std::max(0.f, q - std::min(y + .5f, t->h - y - .5f));
				const float in = q - (dx > 0 && dy > 0 ? sqrtf(dx * dx + dy * dy) : std::max(dx, dy));
				if (edge) { const float k = std::min(1.f, std::max(0.f, 1.5f - in)); if (k > 0) o[x] = Vezes(ec, (unsigned)(k * 255)) + Vezes(o[x], 255 - (unsigned)(k * 255)); }
				if (in < .5f) o[x] = Vezes(o[x], (unsigned)(std::max(0.f, in + .5f) * 255));
			}
		}
		if (t->alpha < 255) for (int y = r.top; y < r.bottom; y++) for (uint32_t *o = p.px + (size_t)y * p.w + r.left, *e = o + (r.right - r.left); o < e; o++) *o = Vezes(*o, t->alpha);
	}
#ifdef TEM_X11
	if (t->x11) {
#ifdef TEM_XEXT
		if (p.shared) { XShmPutImage(sd, t->xid, p.gc, p.im, r.left, r.top, r.left, r.top, r.right - r.left, r.bottom - r.top, False); p.flying = true; }
		else
#endif
		XPutImage(sd, t->xid, p.gc, p.im, r.left, r.top, r.left, r.top, r.right - r.left, r.bottom - r.top);
		XFlush(sd);
		return;
	}
#endif
	SDL_Surface *s = SDL_GetWindowSurface(t->sw);
	if (!s) { static bool told; if (!told) { told = true; fprintf(stderr, "Belero Stream: não deu para pintar a janela (%s).\n", SDL_GetError()); } return; }
	r = Cruza(r, {0, 0, s->w, s->h});
	if (!Tem(r)) return;
	SDL_ConvertPixels(r.right - r.left, r.bottom - r.top, SDL_PIXELFORMAT_ARGB8888, p.px + (size_t)r.top * p.w + r.left, p.w * 4, s->format, (BYTE *)s->pixels + (size_t)r.top * s->pitch + r.left * SDL_BYTESPERPIXEL(s->format), s->pitch);
	const SDL_Rect q{r.left, r.top, r.right - r.left, r.bottom - r.top};
	SDL_UpdateWindowSurfaceRects(t->sw, &q, 1);
}
static void MostraToda(Win *w) { Mostra(w, {0, 0, w->w, w->h}); }
// ---------- recorte ----------
#if defined TEM_X11 && defined TEM_XEXT
static std::vector<XRectangle> Pedacos(cairo_region_t *r)
{
	std::vector<XRectangle> v;
	for (int i = 0, n = cairo_region_num_rectangles(r); i < n; i++) {
		cairo_rectangle_int_t q;
		cairo_region_get_rectangle(r, i, &q);
		v.push_back({(short)q.x, (short)q.y, (unsigned short)q.width, (unsigned short)q.height});
	}
	return v;
}
#endif
static cairo_region_t *Redondo(int l, int t, int r, int b, int w, int h)
{
	cairo_region_t *g = cairo_region_create();
	const double rx = std::min(w, r - l) / 2., ry = std::min(h, b - t) / 2.;
	const int top = (int)ry;
	for (int y = t; y < b; y++) {
		const int k = std::min(y - t, b - 1 - y);
		if (k >= top) { cairo_rectangle_int_t q{l, y, r - l, b - top - y}; if (q.width > 0 && q.height > 0) cairo_region_union_rectangle(g, &q); y = b - top - 1; continue; }
		const double d = (ry - k - .5) / ry;
		const int in = (int)lround(rx - rx * sqrt(std::max(0., 1 - d * d)));
		cairo_rectangle_int_t q{l + in, y, r - l - 2 * in, 1};
		if (q.width > 0) cairo_region_union_rectangle(g, &q);
	}
	return g;
}
static void Forma(Win *w)
{
#if defined TEM_X11 && defined TEM_XEXT
	if (!w->xid) return;
	cairo_region_t *own = nullptr, *r = w->rgn;
	const bool see = w->argb && Compoe();
	if (!r && w->round && !w->ulw && !see) r = own = Redondo(0, 0, w->w, w->h, w->round * 2, w->round * 2);
	if (r) { auto v = Pedacos(r); XShapeCombineRectangles(sd, w->xid, ShapeBounding, 0, 0, v.data(), (int)v.size(), ShapeSet, Unsorted); }
	else if (w->ulw && !see) { // sem ninguém misturando, o vazio some pelo recorte
		std::vector<XRectangle> v;
		for (auto &q : w->spans) v.push_back({(short)q.left, (short)q.top, (unsigned short)(q.right - q.left), (unsigned short)(q.bottom - q.top)});
		XShapeCombineRectangles(sd, w->xid, ShapeBounding, 0, 0, v.data(), (int)v.size(), ShapeSet, Unsorted);
	} else XShapeCombineMask(sd, w->xid, ShapeBounding, 0, 0, None, ShapeSet);
	if (!w->up) {
		if (w->ex & WS_EX_TRANSPARENT) XShapeCombineRectangles(sd, w->xid, ShapeInput, 0, 0, nullptr, 0, ShapeSet, Unsorted);
		else if (w->ulw) {
			std::vector<XRectangle> v;
			for (auto &q : w->spans) v.push_back({(short)q.left, (short)q.top, (unsigned short)(q.right - q.left), (unsigned short)(q.bottom - q.top)});
			XShapeCombineRectangles(sd, w->xid, ShapeInput, 0, 0, v.data(), (int)v.size(), ShapeSet, Unsorted);
		} else XShapeCombineMask(sd, w->xid, ShapeInput, 0, 0, None, ShapeSet);
	}
	if (own) cairo_region_destroy(own);
	XFlush(sd);
#elif defined __APPLE__
	if (void *n = w->up ? nullptr : MacJanela(w)) Oc<void>(n, "setIgnoresMouseEvents:", (signed char)(w->ex & WS_EX_TRANSPARENT ? 1 : 0));
#endif
}
// Na janela transparente, clicar no vazio passa para o que está atrás, como no Windows.
static void Vazios(Win *w)
{
	std::vector<RECT> v;
	for (int y = 0; y < w->back->h; y++) {
		const uint32_t *s = w->back->row(y);
		int a = 0, b = w->back->w;
		while (a < b && s[a] >> 24 < 8) a++;
		while (b > a && s[b - 1] >> 24 < 8) b--;
		if (a == b) continue;
		if (!v.empty() && v.back().bottom == y && v.back().left == a && v.back().right == b) v.back().bottom++;
		else v.push_back({a, y, b, y + 1});
	}
	if (v.size() == w->spans.size() && (v.empty() || !memcmp(v.data(), w->spans.data(), v.size() * sizeof(RECT)))) return;
	w->spans = v;
	Forma(w);
}

// ---------- fila de mensagens ----------
namespace {
struct Pedido { HWND h; UINT m; WPARAM w; LPARAM l; LRESULT r = 0; bool done = false; };
struct Relogio { Win *h; UINT_PTR id; UINT ms; double due; };
enum { E_MOVE, E_BUTTON, E_WHEEL, E_HWHEEL, E_KEY, E_TEXT, E_LEAVE };
struct Entrada { int kind; Win *t; int x, y, n = 0; bool down = false, rep = false; std::wstring s = L""; };
}
static std::deque<MSG> fila;
static std::deque<Entrada> entradas;
static std::deque<Pedido *> pedidos;
static std::condition_variable_any respondeu;
static std::vector<Relogio> relogios;
static bool quit, remouse, keyTold = true;
static int quitCode;
static std::atomic<bool> acordando{false};
static POINT ultimo{INT_MIN, INT_MIN};
static bool Minha() { return ui == std::this_thread::get_id(); }
static void Acorda()
{
	if (Minha() || ui == std::thread::id() || acordando.exchange(true)) return;
	SDL_Event e{};
	e.type = SDL_EVENT_USER;
	if (!SDL_PushEvent(&e)) acordando = false;
}
static void Entrega(HWND h, UINT m, WPARAM w, LPARAM l)
{
	{ std::lock_guard<std::recursive_mutex> g(mx); fila.push_back({h, m, w, l, (DWORD)SDL_GetTicks(), {0, 0}}); }
	Acorda();
}
BOOL PostMessageW(HWND h, UINT m, WPARAM w, LPARAM l)
{
#ifdef TEM_X11
	if (const Window x = Fora(h)) {
		if (m == WM_CLOSE) { RaizMsg(x, "_NET_CLOSE_WINDOW", CurrentTime, 2, 0, 0, 0); return TRUE; }
		if (XStr(x, "_BELERO_CLASSE").empty()) return FALSE;
		std::lock_guard<std::recursive_mutex> g(xm);
		XEvent v{};
		v.xclient.type = ClientMessage; v.xclient.window = x; v.xclient.message_type = At("_BELERO_RECADO"); v.xclient.format = 32;
		v.xclient.data.l[0] = m; v.xclient.data.l[1] = (long)w; v.xclient.data.l[2] = l;
		XSendEvent(Xis(), x, False, NoEventMask, &v);
		XSync(Xis(), False); // a outra cópia fecha logo em seguida: o recado tem de sair antes
		return TRUE;
	}
#endif
	if (!J(h)) return FALSE;
	Entrega(h, m, w, l);
	return TRUE;
}
LRESULT SendMessageW(HWND h, UINT m, WPARAM w, LPARAM l)
{
	Win *t = J(h);
	if (!t) return 0;
	if (Minha()) return Manda(t, m, w, l);
	Pedido p{h, m, w, l};
	std::unique_lock<std::recursive_mutex> g(mx);
	pedidos.push_back(&p);
	Acorda();
	respondeu.wait(g, [&] { return p.done; });
	return p.r;
}
static void Atende()
{
	for (;;) {
		Pedido *p = nullptr;
		{ std::lock_guard<std::recursive_mutex> g(mx); if (pedidos.empty()) return; p = pedidos.front(); pedidos.pop_front(); }
		const LRESULT r = Manda(J(p->h), p->m, p->w, p->l);
		{ std::lock_guard<std::recursive_mutex> g(mx); p->r = r; p->done = true; }
		respondeu.notify_all();
	}
}
void PostQuitMessage(int code) { quit = true; quitCode = code; }
UINT_PTR SetTimer(HWND h, UINT_PTR id, UINT ms, void *)
{
	Win *w = J(h);
	if (!w) return 0;
	{
		std::lock_guard<std::recursive_mutex> g(mx);
		ms = std::max(10u, ms);
		const double due = Agora() + ms;
		bool had = false;
		for (auto &r : relogios) if (r.h == w && r.id == id) { r.ms = ms; r.due = due; had = true; }
		if (!had) relogios.push_back({w, id, ms, due});
	}
	Acorda();
	return id ? id : 1;
}
BOOL KillTimer(HWND h, UINT_PTR id)
{
	std::lock_guard<std::recursive_mutex> g(mx);
	const size_t n = relogios.size();
	relogios.erase(std::remove_if(relogios.begin(), relogios.end(), [&](const Relogio &r) { return H(r.h) == h && r.id == id; }), relogios.end());
	return n != relogios.size();
}
BOOL InvalidateRect(HWND h, const RECT *r, BOOL erase)
{
	Win *w = J(h);
	if (!w) return FALSE;
	{
		std::lock_guard<std::recursive_mutex> g(mx);
		RECT all{0, 0, w->w, w->h}, c = r ? Cruza(*r, all) : all;
		if (!Tem(c)) return TRUE;
		if (w->inval) Junta(w->bad, c); else w->bad = c;
		w->inval = true;
		w->erase = w->erase || erase;
	}
	Acorda();
	return TRUE;
}
BOOL GetUpdateRect(HWND h, RECT *r, BOOL)
{
	Win *w = J(h);
	std::lock_guard<std::recursive_mutex> g(mx);
	if (r) *r = w && w->inval ? w->bad : RECT{};
	return w && w->inval;
}
BOOL UpdateWindow(HWND h)
{
	Win *w = J(h);
	if (w && w->inval && !w->ulw && Visivel(w)) Manda(w, WM_PAINT, 0, 0);
	return w != nullptr;
}
BOOL RedrawWindow(HWND h, const RECT *r, HRGN, UINT fl)
{
	if (fl & RDW_INVALIDATE) InvalidateRect(h, r, FALSE);
	if (fl & RDW_UPDATENOW) UpdateWindow(h);
	return J(h) != nullptr;
}

// ---------- teclas ----------
// Código de fábrica da tecla (os que começam com E0 têm 0xE0 na frente), nome no Windows, número no Linux e no SDL.
namespace {
struct Tecla { int set1, vk, ev, sdl; const wchar_t *name; };
}
static const Tecla TECLAS[] = {
	{0x01, VK_ESCAPE, 1, SDL_SCANCODE_ESCAPE, L"Esc"}, {0x0E, VK_BACK, 14, SDL_SCANCODE_BACKSPACE, L"Backspace"}, {0x0F, VK_TAB, 15, SDL_SCANCODE_TAB, L"Tab"},
	{0x02, '1', 2, SDL_SCANCODE_1, L"1"}, {0x03, '2', 3, SDL_SCANCODE_2, L"2"}, {0x04, '3', 4, SDL_SCANCODE_3, L"3"}, {0x05, '4', 5, SDL_SCANCODE_4, L"4"}, {0x06, '5', 6, SDL_SCANCODE_5, L"5"},
	{0x07, '6', 7, SDL_SCANCODE_6, L"6"}, {0x08, '7', 8, SDL_SCANCODE_7, L"7"}, {0x09, '8', 9, SDL_SCANCODE_8, L"8"}, {0x0A, '9', 10, SDL_SCANCODE_9, L"9"}, {0x0B, '0', 11, SDL_SCANCODE_0, L"0"},
	{0x0C, VK_OEM_MINUS, 12, SDL_SCANCODE_MINUS, L"-"}, {0x0D, VK_OEM_PLUS, 13, SDL_SCANCODE_EQUALS, L"="},
	{0x10, 'Q', 16, SDL_SCANCODE_Q, L"Q"}, {0x11, 'W', 17, SDL_SCANCODE_W, L"W"}, {0x12, 'E', 18, SDL_SCANCODE_E, L"E"}, {0x13, 'R', 19, SDL_SCANCODE_R, L"R"}, {0x14, 'T', 20, SDL_SCANCODE_T, L"T"},
	{0x15, 'Y', 21, SDL_SCANCODE_Y, L"Y"}, {0x16, 'U', 22, SDL_SCANCODE_U, L"U"}, {0x17, 'I', 23, SDL_SCANCODE_I, L"I"}, {0x18, 'O', 24, SDL_SCANCODE_O, L"O"}, {0x19, 'P', 25, SDL_SCANCODE_P, L"P"},
	{0x1A, VK_OEM_4, 26, SDL_SCANCODE_LEFTBRACKET, L"["}, {0x1B, VK_OEM_6, 27, SDL_SCANCODE_RIGHTBRACKET, L"]"}, {0x1C, VK_RETURN, 28, SDL_SCANCODE_RETURN, L"Enter"}, {0x1D, VK_LCONTROL, 29, SDL_SCANCODE_LCTRL, L"Ctrl"},
	{0x1E, 'A', 30, SDL_SCANCODE_A, L"A"}, {0x1F, 'S', 31, SDL_SCANCODE_S, L"S"}, {0x20, 'D', 32, SDL_SCANCODE_D, L"D"}, {0x21, 'F', 33, SDL_SCANCODE_F, L"F"}, {0x22, 'G', 34, SDL_SCANCODE_G, L"G"},
	{0x23, 'H', 35, SDL_SCANCODE_H, L"H"}, {0x24, 'J', 36, SDL_SCANCODE_J, L"J"}, {0x25, 'K', 37, SDL_SCANCODE_K, L"K"}, {0x26, 'L', 38, SDL_SCANCODE_L, L"L"},
	{0x27, VK_OEM_1, 39, SDL_SCANCODE_SEMICOLON, L";"}, {0x28, VK_OEM_7, 40, SDL_SCANCODE_APOSTROPHE, L"'"}, {0x29, VK_OEM_3, 41, SDL_SCANCODE_GRAVE, L"`"}, {0x2A, VK_LSHIFT, 42, SDL_SCANCODE_LSHIFT, L"Shift"}, {0x2B, VK_OEM_5, 43, SDL_SCANCODE_BACKSLASH, L"\\"},
	{0x2C, 'Z', 44, SDL_SCANCODE_Z, L"Z"}, {0x2D, 'X', 45, SDL_SCANCODE_X, L"X"}, {0x2E, 'C', 46, SDL_SCANCODE_C, L"C"}, {0x2F, 'V', 47, SDL_SCANCODE_V, L"V"}, {0x30, 'B', 48, SDL_SCANCODE_B, L"B"}, {0x31, 'N', 49, SDL_SCANCODE_N, L"N"}, {0x32, 'M', 50, SDL_SCANCODE_M, L"M"},
	{0x33, VK_OEM_COMMA, 51, SDL_SCANCODE_COMMA, L","}, {0x34, VK_OEM_PERIOD, 52, SDL_SCANCODE_PERIOD, L"."}, {0x35, VK_OEM_2, 53, SDL_SCANCODE_SLASH, L"/"}, {0x36, VK_RSHIFT, 54, SDL_SCANCODE_RSHIFT, L"Shift"},
	{0x37, VK_MULTIPLY, 55, SDL_SCANCODE_KP_MULTIPLY, L"Num *"}, {0x38, VK_LMENU, 56, SDL_SCANCODE_LALT, L"Alt"}, {0x39, VK_SPACE, 57, SDL_SCANCODE_SPACE, L"Space"}, {0x3A, VK_CAPITAL, 58, SDL_SCANCODE_CAPSLOCK, L"Caps Lock"},
	{0x3B, VK_F1, 59, SDL_SCANCODE_F1, L"F1"}, {0x3C, VK_F2, 60, SDL_SCANCODE_F2, L"F2"}, {0x3D, VK_F3, 61, SDL_SCANCODE_F3, L"F3"}, {0x3E, VK_F4, 62, SDL_SCANCODE_F4, L"F4"}, {0x3F, VK_F5, 63, SDL_SCANCODE_F5, L"F5"}, {0x40, VK_F6, 64, SDL_SCANCODE_F6, L"F6"},
	{0x41, VK_F7, 65, SDL_SCANCODE_F7, L"F7"}, {0x42, VK_F8, 66, SDL_SCANCODE_F8, L"F8"}, {0x43, VK_F9, 67, SDL_SCANCODE_F9, L"F9"}, {0x44, VK_F10, 68, SDL_SCANCODE_F10, L"F10"}, {0x57, VK_F11, 87, SDL_SCANCODE_F11, L"F11"}, {0x58, VK_F12, 88, SDL_SCANCODE_F12, L"F12"},
	{0x64, VK_F12 + 1, 183, SDL_SCANCODE_F13, L"F13"}, {0x65, VK_F12 + 2, 184, SDL_SCANCODE_F14, L"F14"}, {0x66, VK_F12 + 3, 185, SDL_SCANCODE_F15, L"F15"}, {0x67, VK_F12 + 4, 186, SDL_SCANCODE_F16, L"F16"}, {0x68, VK_F12 + 5, 187, SDL_SCANCODE_F17, L"F17"}, {0x69, VK_F12 + 6, 188, SDL_SCANCODE_F18, L"F18"},
	{0x6A, VK_F12 + 7, 189, SDL_SCANCODE_F19, L"F19"}, {0x6B, VK_F12 + 8, 190, SDL_SCANCODE_F20, L"F20"}, {0x6C, VK_F12 + 9, 191, SDL_SCANCODE_F21, L"F21"}, {0x6D, VK_F12 + 10, 192, SDL_SCANCODE_F22, L"F22"}, {0x6E, VK_F12 + 11, 193, SDL_SCANCODE_F23, L"F23"}, {0x76, VK_F24, 194, SDL_SCANCODE_F24, L"F24"},
	{0x45, VK_NUMLOCK, 69, SDL_SCANCODE_NUMLOCKCLEAR, L"Num Lock"}, {0x46, VK_SCROLL, 70, SDL_SCANCODE_SCROLLLOCK, L"Scroll Lock"},
	{0x47, VK_NUMPAD0 + 7, 71, SDL_SCANCODE_KP_7, L"Num 7"}, {0x48, VK_NUMPAD0 + 8, 72, SDL_SCANCODE_KP_8, L"Num 8"}, {0x49, VK_NUMPAD9, 73, SDL_SCANCODE_KP_9, L"Num 9"}, {0x4A, VK_SUBTRACT, 74, SDL_SCANCODE_KP_MINUS, L"Num -"},
	{0x4B, VK_NUMPAD0 + 4, 75, SDL_SCANCODE_KP_4, L"Num 4"}, {0x4C, VK_NUMPAD0 + 5, 76, SDL_SCANCODE_KP_5, L"Num 5"}, {0x4D, VK_NUMPAD0 + 6, 77, SDL_SCANCODE_KP_6, L"Num 6"}, {0x4E, VK_ADD, 78, SDL_SCANCODE_KP_PLUS, L"Num +"},
	{0x4F, VK_NUMPAD0 + 1, 79, SDL_SCANCODE_KP_1, L"Num 1"}, {0x50, VK_NUMPAD0 + 2, 80, SDL_SCANCODE_KP_2, L"Num 2"}, {0x51, VK_NUMPAD0 + 3, 81, SDL_SCANCODE_KP_3, L"Num 3"}, {0x52, VK_NUMPAD0, 82, SDL_SCANCODE_KP_0, L"Num 0"}, {0x53, VK_DECIMAL, 83, SDL_SCANCODE_KP_PERIOD, L"Num ,"},
	{0x56, VK_OEM_102, 86, SDL_SCANCODE_NONUSBACKSLASH, L"\\"}, {0x73, 0xC1, 89, SDL_SCANCODE_INTERNATIONAL1, L"/"}, {0x7E, 0xC2, 121, SDL_SCANCODE_KP_COMMA, L"Num ."},
	{0xE01C, VK_RETURN, 96, SDL_SCANCODE_KP_ENTER, L"Num Enter"}, {0xE01D, VK_RCONTROL, 97, SDL_SCANCODE_RCTRL, L"Ctrl"}, {0xE035, VK_DIVIDE, 98, SDL_SCANCODE_KP_DIVIDE, L"Num /"}, {0xE037, VK_SNAPSHOT, 99, SDL_SCANCODE_PRINTSCREEN, L"Print Screen"}, {0xE038, VK_RMENU, 100, SDL_SCANCODE_RALT, L"Alt Gr"},
	{0xE047, VK_HOME, 102, SDL_SCANCODE_HOME, L"Home"}, {0xE048, VK_UP, 103, SDL_SCANCODE_UP, L"\u2191"}, {0xE049, VK_PRIOR, 104, SDL_SCANCODE_PAGEUP, L"Page Up"}, {0xE04B, VK_LEFT, 105, SDL_SCANCODE_LEFT, L"\u2190"}, {0xE04D, VK_RIGHT, 106, SDL_SCANCODE_RIGHT, L"\u2192"},
	{0xE04F, VK_END, 107, SDL_SCANCODE_END, L"End"}, {0xE050, VK_DOWN, 108, SDL_SCANCODE_DOWN, L"\u2193"}, {0xE051, VK_NEXT, 109, SDL_SCANCODE_PAGEDOWN, L"Page Down"}, {0xE052, VK_INSERT, 110, SDL_SCANCODE_INSERT, L"Insert"}, {0xE053, VK_DELETE, 111, SDL_SCANCODE_DELETE, L"Delete"},
	{0xE11D, VK_PAUSE, 119, SDL_SCANCODE_PAUSE, L"Pause"}, {0xE05B, VK_LWIN, 125, SDL_SCANCODE_LGUI, L"Win"}, {0xE05C, VK_RWIN, 126, SDL_SCANCODE_RGUI, L"Win"}, {0xE05D, VK_APPS, 127, SDL_SCANCODE_APPLICATION, L"Menu"},
	{0xE019, VK_MEDIA_NEXT_TRACK, 163, SDL_SCANCODE_MEDIA_NEXT_TRACK, L"Media Next"}, {0xE022, VK_MEDIA_PLAY_PAUSE, 164, SDL_SCANCODE_MEDIA_PLAY_PAUSE, L"Media Play"}, {0xE010, VK_MEDIA_PREV_TRACK, 165, SDL_SCANCODE_MEDIA_PREVIOUS_TRACK, L"Media Previous"},
};
static const Tecla *DoSet1(int c) { if (c & 0x100 && c < 0x200) c = 0xE000 | (c & 0xFF); for (auto &t : TECLAS) if (t.set1 == c) return &t; return nullptr; }
static const Tecla *DoSdl(int c) { for (auto &t : TECLAS) if (t.sdl == c) return &t; return nullptr; }
static wchar_t Sai(const Tecla *t, SDL_Keymod mod) // o que a tecla escreve no teclado da pessoa; 0 se nada
{
	const SDL_Keycode k = SDL_GetKeyFromScancode((SDL_Scancode)t->sdl, mod, false);
	return k & (SDLK_SCANCODE_MASK | SDLK_EXTENDED_MASK) || k < 32 || k == 127 ? 0 : (wchar_t)k;
}
// Como no Windows, as letras seguem o teclado da pessoa e o resto segue o lugar da tecla.
static int VkDe(const Tecla *t)
{
	if (t->set1 >= 0xE000 || t->set1 < 0x0C || t->set1 > 0x35 || t->vk == VK_LCONTROL || t->vk == VK_LSHIFT || t->vk < 33) return t->vk;
	const wchar_t c = Sai(t, SDL_KMOD_NONE);
	if (c >= 'a' && c <= 'z') return c - 32;
	if (t->vk < 'A' || t->vk > 'Z') return t->vk;
	return c == ',' ? VK_OEM_COMMA : c == ';' ? VK_OEM_1 : c == '.' ? VK_OEM_PERIOD : c == '\'' ? VK_OEM_7 : c == '/' ? VK_OEM_2 : t->vk;
}
static const Tecla *DoVk(int vk)
{
	if (vk == VK_SHIFT) vk = VK_LSHIFT;
	if (vk == VK_CONTROL) vk = VK_LCONTROL;
	if (vk == VK_MENU) vk = VK_LMENU;
	const bool letter = vk >= 'A' && vk <= 'Z';
	if (letter && ui != std::thread::id()) for (auto &t : TECLAS) if (VkDe(&t) == vk) return &t;
	for (auto &t : TECLAS) if (t.vk == vk) return &t;
	return nullptr;
}
static int Geral(int vk) { return vk == VK_LSHIFT || vk == VK_RSHIFT ? VK_SHIFT : vk == VK_LCONTROL || vk == VK_RCONTROL ? VK_CONTROL : vk == VK_LMENU || vk == VK_RMENU ? VK_MENU : vk; }
SHORT GetKeyState(int vk)
{
	if (vk < 0 || vk > 255) return 0;
	const SDL_Keymod m = SDL_GetModState();
	const bool lit = (vk == VK_CAPITAL && m & SDL_KMOD_CAPS) || (vk == VK_NUMLOCK && m & SDL_KMOD_NUM) || (vk == VK_SCROLL && m & SDL_KMOD_SCROLL);
	return (SHORT)((ks[vk] ? 0x8000 : 0) | lit);
}
SHORT GetAsyncKeyState(int vk)
{
#ifdef TEM_X11
	if (Display *d = Xis()) {
		std::lock_guard<std::recursive_mutex> g(xm);
		Window r, c; int a, b, x, y; unsigned m = 0;
		if (vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON) {
			XQueryPointer(d, Raiz(), &r, &c, &a, &b, &x, &y, &m);
			return m & (vk == VK_LBUTTON ? Button1Mask : vk == VK_RBUTTON ? Button3Mask : Button2Mask) ? (SHORT)0x8000 : 0;
		}
		char k[32] = {};
		XQueryKeymap(d, k);
		auto on = [&](int q) { const Tecla *t = DoVk(q); return t && k[(t->ev + 8) / 8] >> ((t->ev + 8) % 8) & 1; };
		return on(vk) || (vk == VK_SHIFT && on(VK_RSHIFT)) || (vk == VK_CONTROL && on(VK_RCONTROL)) || (vk == VK_MENU && on(VK_RMENU)) ? (SHORT)0x8000 : 0;
	}
#endif
	const SDL_MouseButtonFlags m = SDL_GetGlobalMouseState(nullptr, nullptr);
	if (vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON) return m & SDL_BUTTON_MASK(vk == VK_LBUTTON ? SDL_BUTTON_LEFT : vk == VK_RBUTTON ? SDL_BUTTON_RIGHT : SDL_BUTTON_MIDDLE) ? (SHORT)0x8000 : 0;
	return (SHORT)(GetKeyState(vk) & 0x8000);
}
UINT MapVirtualKeyExW(UINT c, UINT how, HKL)
{
	const Tecla *t = how == MAPVK_VSC_TO_VK_EX ? DoSet1((int)c) : how == MAPVK_VK_TO_VSC_EX ? DoVk((int)c) : nullptr;
	return !t ? 0 : how == MAPVK_VSC_TO_VK_EX ? VkDe(t) : t->set1;
}
UINT MapVirtualKeyW(UINT c, UINT how) { return MapVirtualKeyExW(c, how, nullptr); }
static const SDL_Keymod CAMADA[] = {SDL_KMOD_NONE, SDL_KMOD_SHIFT, SDL_KMOD_MODE};
SHORT VkKeyScanExW(WCHAR c, HKL)
{
	for (int m = 0; m < 3; m++) for (auto &t : TECLAS) if (t.set1 < 0x47 && t.name[0] && !t.name[1] && Sai(&t, CAMADA[m]) == c) return (SHORT)(VkDe(&t) | (m == 1 ? 0x100 : m == 2 ? 0x600 : 0));
	return -1;
}
int ToUnicodeEx(UINT vk, UINT sc, const BYTE *st, LPWSTR b, int n, UINT, HKL)
{
	const Tecla *t = sc ? DoSet1((int)sc) : DoVk((int)vk);
	if (!t || n < 1) return 0;
	const bool shift = st[VK_SHIFT] & 0x80, alt = st[VK_CONTROL] & 0x80 && st[VK_MENU] & 0x80;
	if (!alt && st[VK_CONTROL] & 0x80) return 0;
	const wchar_t c = Sai(t, (SDL_Keymod)((shift ? SDL_KMOD_SHIFT : 0) | (alt ? SDL_KMOD_MODE : 0) | (st[VK_CAPITAL] & 1 ? SDL_KMOD_CAPS : 0)));
	if (!c || (alt && c == Sai(t, shift ? SDL_KMOD_SHIFT : SDL_KMOD_NONE))) return 0;
	b[0] = c;
	if (n > 1) b[1] = 0;
	return 1;
}
int GetKeyNameTextW(LONG l, LPWSTR b, int n)
{
	const Tecla *t = DoSet1((l >> 16 & 0xFF) | (l & 1 << 24 ? 0xE000 : 0));
	if (!t || n < 1) return 0;
	std::wstring s = t->name;
	if (s.size() == 1) if (const wchar_t c = Sai(t, SDL_KMOD_NONE)) s = (wchar_t)towupper(c);
	wcsncpy_s(b, n, s.c_str(), _TRUNCATE);
	return (int)wcslen(b);
}
HKL GetKeyboardLayout(DWORD) // muda quando a pessoa troca de teclado
{
#ifdef TEM_X11
	if (Display *d = Xis()) { std::lock_guard<std::recursive_mutex> g(xm); XkbStateRec s{}; if (XkbGetState(d, XkbUseCoreKbd, &s) == Success) return (HKL)(uintptr_t)(s.group + 1); }
#endif
	return (HKL)(uintptr_t)1;
}
#if defined TEM_X11 && defined TEM_XTST
static void Aperta(int code, bool down) { XTestFakeKeyEvent(Xis(), code, down, CurrentTime); }
// Uma letra que o teclado não tem: empresta uma tecla sem uso por um instante.
static bool Digita(wchar_t c, bool up)
{
	static int spare;
	static KeySym was;
	const KeySym want = c < 256 ? c : 0x01000000 | c;
	Display *d = Xis();
	if (!spare) {
		int lo, hi, per;
		XDisplayKeycodes(d, &lo, &hi);
		KeySym *m = XGetKeyboardMapping(d, lo, hi - lo + 1, &per);
		for (int k = hi; k >= lo && !spare; k--) { bool free_ = true; for (int i = 0; i < per; i++) free_ = free_ && !m[(k - lo) * per + i]; if (free_) spare = k; }
		XFree(m);
		if (!spare) return false;
	}
	if (was != want) {
		KeySym two[2] = {want, want};
		XChangeKeyboardMapping(d, spare, 2, two, 1);
		XSync(d, False);
		SDL_Delay(20); // o outro programa precisa saber da troca antes da tecla
		was = want;
	}
	Aperta(spare, !up);
	return true;
}
#endif
UINT SendInput(UINT n, INPUT *in, int)
{
	// Com um campo do app aberto, as letras vão direto para ele.
	if (SDL_GetKeyboardFocus() && foc) {
		bool text = true;
		for (UINT i = 0; i < n; i++) text = text && in[i].type == INPUT_KEYBOARD && in[i].ki.dwFlags & KEYEVENTF_UNICODE;
		if (text) { for (UINT i = 0; i < n; i++) if (!(in[i].ki.dwFlags & KEYEVENTF_KEYUP)) Entrega(H(foc), WM_CHAR, in[i].ki.wScan, 0); return n; }
	}
#if defined TEM_X11 && defined TEM_XTST
	Display *d = Xis();
	int a, b, c, e;
	if (!d || (Wayland() && !SDL_GetKeyboardFocus())) return 0;
	std::lock_guard<std::recursive_mutex> g(xm);
	if (!XTestQueryExtension(d, &a, &b, &c, &e)) return 0;
	UINT done = 0;
	for (UINT i = 0; i < n; i++) {
		if (in[i].type != INPUT_KEYBOARD) continue;
		const KEYBDINPUT &k = in[i].ki;
		const bool up = k.dwFlags & KEYEVENTF_KEYUP;
		if (k.dwFlags & KEYEVENTF_UNICODE) { done += Digita(k.wScan, up); continue; }
		const Tecla *t = k.dwFlags & KEYEVENTF_SCANCODE ? DoSet1(k.wScan | (k.dwFlags & KEYEVENTF_EXTENDEDKEY ? 0xE000 : 0)) : DoVk(k.wVk);
		if (!t) continue;
		Aperta(t->ev + 8, !up);
		done++;
	}
	XFlush(d);
	return done;
#else
	return 0;
#endif
}
void keybd_event(BYTE vk, BYTE sc, DWORD fl, ULONG_PTR)
{
	INPUT i{};
	i.type = INPUT_KEYBOARD;
	i.ki.wVk = vk; i.ki.wScan = sc; i.ki.dwFlags = fl;
	SendInput(1, &i, sizeof i);
}
// ---------- atalhos que valem em qualquer programa ----------
#ifdef TEM_X11
namespace {
struct Atalho { HWND h; int id; UINT mod, vk; int code; unsigned mask; bool down; };
}
static std::mutex hm;
static std::vector<Atalho> atalhos;
static Display *hd;
static int cano[2] = {-1, -1};
static void Ouve()
{
	for (;;) {
		pollfd p[2] = {{ConnectionNumber(hd), POLLIN, 0}, {cano[0], POLLIN, 0}};
		if (poll(p, 2, -1) < 0 && errno != EINTR) return;
		char junk[64];
		if (p[1].revents & POLLIN && read(cano[0], junk, sizeof junk) < 0) return;
		std::lock_guard<std::mutex> g(hm);
		while (XPending(hd)) {
			XEvent e;
			XNextEvent(hd, &e);
			if (e.type != KeyPress && e.type != KeyRelease) continue;
			for (auto &a : atalhos) {
				if (a.code != (int)e.xkey.keycode) continue;
				if (e.type == KeyRelease) { a.down = false; continue; }
				if (a.mask != (e.xkey.state & (ShiftMask | ControlMask | Mod1Mask | Mod4Mask)) || (a.down && a.mod & MOD_NOREPEAT)) continue;
				a.down = true;
				PostMessageW(a.h, WM_HOTKEY, a.id, MAKELPARAM(a.mod & 15, a.vk));
			}
		}
	}
}
static void Solta(const Atalho &a)
{
	int same = 0;
	for (auto &q : atalhos) same += q.code == a.code && q.mask == a.mask;
	if (same > 1) return;
	for (unsigned lock : {0u, (unsigned)LockMask, (unsigned)Mod2Mask, (unsigned)(LockMask | Mod2Mask)}) XUngrabKey(hd, a.code, a.mask | lock, DefaultRootWindow(hd));
	XSync(hd, False);
}
#endif
BOOL UnregisterHotKey(HWND h, int id)
{
#ifdef TEM_X11
	std::lock_guard<std::mutex> g(hm);
	for (size_t i = 0; i < atalhos.size(); i++) if (atalhos[i].h == h && atalhos[i].id == id) { Solta(atalhos[i]); atalhos.erase(atalhos.begin() + i); return TRUE; }
#endif
	return FALSE;
}
BOOL RegisterHotKey(HWND h, int id, UINT mod, UINT vk)
{
#ifdef TEM_X11
	if (!J(h) || !Xis() || Wayland()) return FALSE; // no Wayland os outros programas não deixam ouvir as teclas deles
	UnregisterHotKey(h, id);
	const Tecla *t = DoVk((int)vk);
	if (!t) return FALSE;
	std::lock_guard<std::mutex> g(hm);
	if (!hd) {
		if (!(hd = XOpenDisplay(nullptr)) || pipe2(cano, O_CLOEXEC | O_NONBLOCK)) return FALSE;
		XkbSetDetectableAutoRepeat(hd, True, nullptr);
		std::thread(Ouve).detach();
	}
	Atalho a{h, id, mod, vk, t->ev + 8, (unsigned)((mod & MOD_SHIFT ? ShiftMask : 0) | (mod & MOD_CONTROL ? ControlMask : 0) | (mod & MOD_ALT ? Mod1Mask : 0) | (mod & MOD_WIN ? Mod4Mask : 0)), false};
	XSync(hd, False);
	ComErro e;
	for (unsigned lock : {0u, (unsigned)LockMask, (unsigned)Mod2Mask, (unsigned)(LockMask | Mod2Mask)}) XGrabKey(hd, a.code, a.mask | lock, DefaultRootWindow(hd), True, GrabModeAsync, GrabModeAsync);
	XSync(hd, False);
	atalhos.push_back(a);
	const bool ok = !xerr; // outro programa já usa
	if (!ok) { Solta(a); atalhos.pop_back(); }
	if (write(cano[1], "", 1) < 0) {}
	return ok;
#else
	(void)h; (void)id; (void)mod; (void)vk;
	return FALSE;
#endif
}

// ---------- criar e mover ----------
static UINT DpiDe(Win *w) { const Mon *b = nullptr; std::vector<Mon> v = Mons(); const uintptr_t id = (uintptr_t)MonitorFromWindow(H(Topo(w)), MONITOR_DEFAULTTONEAREST); for (auto &m : v) if (m.id == id) b = &m; return b ? (UINT)lroundf(b->scale * 96) : 96; }
UINT GetDpiForWindow(HWND h) { Win *w = J(h); return w ? DpiDe(w) : 96; }
static void Sobe(Win *w)
{
	std::vector<Win *> &v = w->up ? w->up->kids : tops;
	auto i = std::find(v.begin(), v.end(), w);
	if (i != v.end()) std::rotate(i, i + 1, v.end());
#ifdef TEM_X11
	if (w->xid && w->shown && (w->up || w->loose)) { XRaiseWindow(sd, w->xid); XFlush(sd); }
#endif
	if (w->sw && !w->loose && w->shown) { SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_RAISED, "0"); SDL_RaiseWindow(w->sw); SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_RAISED, "1"); }
}
static void Cima() // o que é "sempre por cima" volta para cima da janela que acabou de aparecer ou ganhar o foco
{
#ifdef TEM_X11
	if (!sd) return;
	for (Win *t : tops) if (t->loose && t->xid && t->shown && t->ex & WS_EX_TOPMOST) XRaiseWindow(sd, t->xid);
	XFlush(sd);
#endif
}
static SDL_Surface *Pele(const Icone *i) { SDL_Surface *s = SDL_CreateSurface(i->w, i->h, SDL_PIXELFORMAT_ARGB8888); if (s) for (int y = 0; y < i->h; y++) memcpy((BYTE *)s->pixels + y * s->pitch, &i->px[(size_t)y * i->w], (size_t)i->w * 4); return s; }
static void Emblema(Win *w)
{
	const Icone *i = (Icone *)(w->big ? w->big : w->cls->icon);
	if (!w->sw || !i || i->px.empty()) return;
	if (SDL_Surface *s = Pele(i)) { SDL_SetWindowIcon(w->sw, s); SDL_DestroySurface(s); }
}
static void Limites(Win *w)
{
	MINMAXINFO m{};
	Manda(w, WM_GETMINMAXINFO, 0, (LPARAM)&m);
	if (w->sw && m.ptMinTrackSize.x > 0) SDL_SetWindowMinimumSize(w->sw, Pt(m.ptMinTrackSize.x), Pt(m.ptMinTrackSize.y));
}
static SDL_HitTestResult SDLCALL Pega(SDL_Window *s, const SDL_Point *p, void *u)
{
	Win *w = (Win *)u;
	(void)s;
	if (cap || modal || w->full) return SDL_HITTEST_NORMAL;
	POINT q{w->x + Pn(p->x), w->y + Pn(p->y)};
	const LRESULT r = Manda(w, WM_NCHITTEST, 0, MAKELPARAM(q.x, q.y));
	switch (r) {
	case HTCAPTION: return SDL_HITTEST_DRAGGABLE;
	case HTLEFT: return SDL_HITTEST_RESIZE_LEFT;
	case HTRIGHT: return SDL_HITTEST_RESIZE_RIGHT;
	case HTTOP: return SDL_HITTEST_RESIZE_TOP;
	case HTBOTTOM: return SDL_HITTEST_RESIZE_BOTTOM;
	case HTTOPLEFT: return SDL_HITTEST_RESIZE_TOPLEFT;
	case HTTOPRIGHT: return SDL_HITTEST_RESIZE_TOPRIGHT;
	case HTBOTTOMLEFT: return SDL_HITTEST_RESIZE_BOTTOMLEFT;
	case HTBOTTOMRIGHT: return SDL_HITTEST_RESIZE_BOTTOMRIGHT;
	}
	return SDL_HITTEST_NORMAL;
}
static bool Existe(Win *w) // a janela do sistema só nasce quando precisa: aí o estilo dela já está decidido
{
	if (w->sw) return true;
	if (w->up || !Liga()) return false;
	bool native = false;
	for (Win *k : w->kids) native = native || k->xid || k->view;
	w->loose = w->style & WS_POPUP && w->ex & WS_EX_NOACTIVATE;
	w->argb = !native && (w->ex & WS_EX_LAYERED || w->round) && w->style & WS_POPUP;
	SDL_WindowFlags f = SDL_WINDOW_HIDDEN | SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIGH_PIXEL_DENSITY;
	if (w->loose) f |= SDL_WINDOW_UTILITY | SDL_WINDOW_NOT_FOCUSABLE | SDL_WINDOW_ALWAYS_ON_TOP;
	else if (w->style & WS_POPUP) f |= SDL_WINDOW_UTILITY;
	else f |= SDL_WINDOW_RESIZABLE;
	if (w->argb) f |= SDL_WINDOW_TRANSPARENT;
	const SDL_PropertiesID p = SDL_CreateProperties();
	SDL_SetStringProperty(p, SDL_PROP_WINDOW_CREATE_TITLE_STRING, PxU8(w->text.c_str()).c_str());
	SDL_SetNumberProperty(p, SDL_PROP_WINDOW_CREATE_X_NUMBER, Pt(w->x));
	SDL_SetNumberProperty(p, SDL_PROP_WINDOW_CREATE_Y_NUMBER, Pt(w->y));
	SDL_SetNumberProperty(p, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, std::max(1, Pt(w->w)));
	SDL_SetNumberProperty(p, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, std::max(1, Pt(w->h)));
	SDL_SetNumberProperty(p, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, (Sint64)f);
	SDL_SetHint(SDL_HINT_X11_FORCE_OVERRIDE_REDIRECT, w->loose ? "1" : "0");
	w->sw = SDL_CreateWindowWithProperties(p);
	SDL_SetHint(SDL_HINT_X11_FORCE_OVERRIDE_REDIRECT, "0");
	SDL_DestroyProperties(p);
	if (!w->sw) { fprintf(stderr, "Belero Stream: a janela não abriu (%s).\n", SDL_GetError()); return false; }
	w->sid = SDL_GetWindowID(w->sw);
	if (w->owner && !w->loose && Existe(w->owner)) SDL_SetWindowParent(w->sw, w->owner->sw);
#ifdef TEM_X11
	const SDL_PropertiesID q = SDL_GetWindowProperties(w->sw);
	if (Display *d = (Display *)SDL_GetPointerProperty(q, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr)) {
		sd = d;
		w->xid = (unsigned long)SDL_GetNumberProperty(q, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
		w->x11 = true;
		const std::string c = PxU8(w->cls->name.c_str());
		XChangeProperty(sd, w->xid, XInternAtom(sd, "_BELERO_CLASSE", False), XInternAtom(sd, "UTF8_STRING", False), 8, PropModeReplace, (const unsigned char *)c.data(), (int)c.size());
		XSync(sd, False);
	}
#endif
	if (wm && !(w->style & WS_POPUP)) SDL_SetWindowHitTest(w->sw, Pega, w);
	Emblema(w);
	if (!w->loose) { SDL_StartTextInput(w->sw); Limites(w); if (w->ex & WS_EX_TOPMOST) SDL_SetWindowAlwaysOnTop(w->sw, true); }
	Forma(w);
	return true;
}
static void Some(Win *w)
{
	PalcoFecha(w);
	if (w->sw) SDL_DestroyWindow(w->sw);
	w->sw = nullptr;
	w->sid = 0;
	w->xid = 0;
	w->x11 = false;
}
static void Lugar(Win *w) // leva o lugar daqui para o sistema
{
#ifdef TEM_X11
	if (w->xid && (w->up || w->loose)) {
		int x = w->x, y = w->y;
		for (Win *p = w->up; p && !p->xid; p = p->up) { x += p->x; y += p->y; }
		XMoveResizeWindow(sd, w->xid, x, y, std::max(1, w->w), std::max(1, w->h));
		XFlush(sd);
		return;
	}
#endif
#ifdef __APPLE__
	if (w->view) { // no Mac a altura conta de baixo para cima
		Win *t = Topo(w);
		POINT p{0, 0};
		for (Win *q = w; q->up; q = q->up) { p.x += q->x; p.y += q->y; }
		Oc<void>(w->view, "setFrame:", MacRect{p.x / (double)dens, (t->h - p.y - w->h) / (double)dens, w->w / (double)dens, w->h / (double)dens});
		return;
	}
#endif
	if (!w->sw) return;
	int x, y, cw, ch;
	SDL_GetWindowPosition(w->sw, &x, &y);
	SDL_GetWindowSize(w->sw, &cw, &ch);
	if (cw != Pt(w->w) || ch != Pt(w->h)) SDL_SetWindowSize(w->sw, std::max(1, Pt(w->w)), std::max(1, Pt(w->h)));
	if (x != Pt(w->x) || y != Pt(w->y)) SDL_SetWindowPosition(w->sw, Pt(w->x), Pt(w->y));
	if (w->shown && !w->loose) SDL_SyncWindow(w->sw);
}
// Como no Windows: ao minimizar, as janelas que pertencem a ela (dica, menu) somem junto; ao voltar, voltam.
static void Juntas(Win *w)
{
	for (Win *t : std::vector<Win *>(tops)) {
		if (t->owner != w || t->dead) continue;
		if (w->iconic && t->shown) { ShowWindow(H(t), SW_HIDE); t->junto = true; }
		else if (!w->iconic && t->junto) ShowWindow(H(t), SW_SHOWNA);
	}
}
static void Tamanho(Win *w) { if (!w->up) Juntas(w); Manda(w, WM_SIZE, w->iconic ? SIZE_MINIMIZED : w->zoomed ? SIZE_MAXIMIZED : SIZE_RESTORED, w->iconic ? 0 : MAKELPARAM(w->w, w->h)); }
static void Anota(Win *w)
{
	if (w->up || w->zoomed || w->iconic || w->full) return;
	const RECT r{w->x, w->y, w->x + w->w, w->y + w->h};
	if (EqualRect(&r, &w->normal)) return;
	if (Agora() - w->normalAt > 500) w->before = w->normal;
	w->normal = r;
	w->normalAt = Agora();
}
static void Poe(Win *w, int x, int y, int cx, int cy, bool send = true)
{
	cx = std::max(0, cx); cy = std::max(0, cy);
	const bool moved = x != w->x || y != w->y, sized = cx != w->w || cy != w->h;
	if (!moved && !sized) return;
	RECT old{w->x, w->y, w->x + w->w, w->y + w->h};
	w->x = x; w->y = y; w->w = cx; w->h = cy;
	if (sized) { if (!w->ulw) Fundo(w); InvalidateRect(H(w), nullptr, TRUE); }
	if (send) Lugar(w);
	if (sized && w->round) Forma(w);
	if (w->up && !w->xid && !w->view && w->shown) { Mostra(w->up, old); MostraToda(w); }
	Anota(w);
	remouse = true;
	if (moved) Manda(w, WM_MOVE, 0, MAKELPARAM(x, y));
	if (sized && !w->dead) Tamanho(w);
}
static void Confere(Win *w) // o que o sistema decidiu: tamanho, lugar, maximizada, minimizada
{
	if (!w->sw || w->loose || !w->shown) return;
	const SDL_WindowFlags f = SDL_GetWindowFlags(w->sw);
	const bool zoom = wm ? (f & SDL_WINDOW_MAXIMIZED) != 0 : w->zoomed, icon = wm ? (f & SDL_WINDOW_MINIMIZED) != 0 : w->iconic, full = wm ? (f & SDL_WINDOW_FULLSCREEN) != 0 : w->full;
	const bool turn = icon != w->iconic || (zoom != w->zoomed && !full);
	if (zoom && !w->zoomed && !w->full && Agora() - w->normalAt < 500 && Tem(w->before)) w->normal = w->before; // o tamanho grande chegou antes do aviso de maximizada
	w->iconic = icon;
	w->full = full;
	if (!full) w->zoomed = zoom;
	if (icon) { if (turn) Tamanho(w); return; }
	int x, y, cx, cy;
	SDL_GetWindowPosition(w->sw, &x, &y);
	SDL_GetWindowSize(w->sw, &cx, &cy);
	const int pw = w->w, ph = w->h;
	Poe(w, Pn(x), Pn(y), Pn(cx), Pn(cy), false);
	if (turn && !w->dead && pw == w->w && ph == w->h) Tamanho(w);
	if (turn) InvalidateRect(H(w), nullptr, FALSE);
}
static void Mapeia(Win *w, bool on)
{
#ifdef TEM_X11
	if (w->xid && (w->up || w->loose)) { if (on) { w->loose ? XMapRaised(sd, w->xid) : XMapWindow(sd, w->xid); } else XUnmapWindow(sd, w->xid); XFlush(sd); return; }
#endif
#ifdef __APPLE__
	if (w->view) { Oc<void>(w->view, "setHidden:", (signed char)!on); return; }
#endif
	if (w->sw) on ? SDL_ShowWindow(w->sw) : SDL_HideWindow(w->sw);
}
static Win *DaVez() { SDL_Window *s = SDL_GetKeyboardFocus(); if (s) for (Win *t : tops) if (t->sw == s) return t; return nullptr; }
static void Foca(Win *w)
{
	if (w == foc) return;
	Win *old = foc;
	foc = w;
	if (old) Manda(old, WM_KILLFOCUS, (WPARAM)w, 0);
	if (foc == w && w) Manda(w, WM_SETFOCUS, (WPARAM)old, 0);
}
BOOL ShowWindow(HWND h, int how)
{
	Win *w = J(h);
	if (!w) return FALSE;
	const bool was = w->shown;
	w->junto = false;
	if (how == SW_HIDE) {
		if (!was) return FALSE;
		w->shown = false;
		if (w->up && !w->xid && !w->view) Mostra(w->up, {w->x, w->y, w->x + w->w, w->y + w->h});
		else Mapeia(w, false);
		if (!w->up && foc && Dentro(foc, w)) Foca(nullptr);
		remouse = true;
		return TRUE;
	}
	if (w->up) {
		if (was) return TRUE;
		w->shown = true;
		Mapeia(w, true);
		InvalidateRect(h, nullptr, TRUE);
		remouse = true;
		return FALSE;
	}
	if (!Existe(w)) return FALSE;
	const bool quiet = how == SW_SHOWNOACTIVATE || how == SW_SHOWNA || how == SW_MINIMIZE || w->loose;
	const bool big = how == SW_SHOWMAXIMIZED, back = how == SW_RESTORE || how == SW_SHOWNORMAL || how == SW_SHOWNOACTIVATE;
	if (!was) {
		w->shown = true;
		if (big && !w->loose && wm) SDL_MaximizeWindow(w->sw);
		SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, quiet ? "0" : "1");
		Mapeia(w, true);
		SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "1");
		if (w->loose) Sobe(w);
		else { Lugar(w); SDL_SyncWindow(w->sw); }
		InvalidateRect(h, nullptr, TRUE);
		MostraToda(w);
	}
	if (!w->loose) {
		if (how == SW_MINIMIZE && !w->iconic) {
			if (wm) { SDL_MinimizeWindow(w->sw); SDL_SyncWindow(w->sw); } else { w->iconic = true; SDL_HideWindow(w->sw); Tamanho(w); }
		} else if (w->iconic && how != SW_MINIMIZE && how != SW_SHOWNA) {
			if (wm) { SDL_RestoreWindow(w->sw); SDL_SyncWindow(w->sw); } else { w->iconic = false; SDL_ShowWindow(w->sw); Tamanho(w); InvalidateRect(h, nullptr, TRUE); }
		} else if (back && w->zoomed) {
			if (wm) { SDL_RestoreWindow(w->sw); SDL_SyncWindow(w->sw); } else { w->zoomed = false; const RECT r = w->normal; Poe(w, r.left, r.top, r.right - r.left, r.bottom - r.top); }
		}
		if (big && !w->zoomed) {
			if (wm) { SDL_MaximizeWindow(w->sw); SDL_SyncWindow(w->sw); }
			else {
				MONITORINFO mi{sizeof mi};
				GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi);
				w->zoomed = true;
				Poe(w, mi.rcWork.left, mi.rcWork.top, mi.rcWork.right - mi.rcWork.left, mi.rcWork.bottom - mi.rcWork.top);
			}
		}
		Confere(w);
	}
	if (!w->loose) Cima();
	if (!was && !w->dead && !w->told) { w->told = true; Tamanho(w); Manda(w, WM_MOVE, 0, MAKELPARAM(w->x, w->y)); }
	remouse = true;
	return was;
}
BOOL SetWindowPos(HWND h, HWND after, int x, int y, int cx, int cy, UINT fl)
{
	Win *w = J(h);
	if (!w) return FALSE;
	if (fl & SWP_NOMOVE) { x = w->x; y = w->y; }
	if (fl & SWP_NOSIZE) { cx = w->w; cy = w->h; }
	if (!w->up && !w->loose && w->style & WS_OVERLAPPEDWINDOW && !(fl & SWP_NOSIZE)) {
		// Sem moldura e do tamanho do monitor: tela cheia de verdade, por cima do painel do sistema.
		bool all = false;
		for (auto &m : Mons()) all = all || (x == m.r.left && y == m.r.top && cx == m.r.right - x && cy == m.r.bottom - y);
		all = all && !(w->style & WS_THICKFRAME);
		if (wm && w->sw && w->shown && all != w->full) {
			w->full = all;
			SDL_SetWindowFullscreen(w->sw, all);
			SDL_SyncWindow(w->sw);
			if (!all && w->zoomed) { Confere(w); return TRUE; }
		} else if (!wm) w->full = all;
		if (w->full && wm && w->shown) { Confere(w); return TRUE; }
	}
	Poe(w, x, y, cx, cy);
	if (w->dead) return FALSE;
	if (!(fl & SWP_NOZORDER)) {
		if (after == HWND_TOPMOST || after == HWND_NOTOPMOST) {
			const bool on = after == HWND_TOPMOST;
			if (w->sw && !w->loose && on != ((w->ex & WS_EX_TOPMOST) != 0)) SDL_SetWindowAlwaysOnTop(w->sw, on);
			w->ex = on ? w->ex | WS_EX_TOPMOST : w->ex & ~WS_EX_TOPMOST;
		}
		if (w->shown && (w->loose || w->up)) Sobe(w);
	}
	if (fl & SWP_SHOWWINDOW && !w->shown) ShowWindow(h, fl & SWP_NOACTIVATE ? SW_SHOWNA : SW_SHOW);
	if (fl & SWP_HIDEWINDOW) ShowWindow(h, SW_HIDE);
	return TRUE;
}
BOOL MoveWindow(HWND h, int x, int y, int w, int hh, BOOL paint)
{
	if (!SetWindowPos(h, nullptr, x, y, w, hh, SWP_NOZORDER | SWP_NOACTIVATE)) return FALSE;
	if (paint) InvalidateRect(h, nullptr, TRUE);
	return TRUE;
}
WORD RegisterClassExW(const WNDCLASSEXW *c)
{
	if (!c->lpszClassName || !c->lpfnWndProc || classes.count(c->lpszClassName)) return 0;
	classes[c->lpszClassName] = new Classe{c->lpszClassName, c->lpfnWndProc, c->style, c->hIcon, c->hIconSm, c->hCursor, c->hbrBackground};
	return (WORD)(0xC000 + classes.size());
}
HWND CreateWindowExW(DWORD ex, LPCWSTR cls, LPCWSTR text, DWORD style, int x, int y, int cx, int cy, HWND parent, HMENU id, HINSTANCE, void *arg)
{
	if (!Liga()) exit(1); // sem tela não há app; o motivo já saiu no terminal
	if (!classes.count(L"EDIT")) classes[L"EDIT"] = new Classe{L"EDIT", EscritaProc, 8, nullptr, nullptr, LoadCursorW(nullptr, IDC_IBEAM), nullptr};
	auto c = classes.find(!_wcsicmp(cls, L"EDIT") ? L"EDIT" : cls);
	Win *p = J(parent);
	if (c == classes.end() || (style & WS_CHILD && !p)) return nullptr;
	Win *w = new Win;
	w->cls = c->second;
	w->proc = w->cls->proc;
	w->style = style & ~(WS_VISIBLE | WS_MAXIMIZE | WS_MINIMIZE);
	w->ex = ex;
	w->text = text ? text : L"";
	w->id = (int)(intptr_t)id;
	if (style & WS_CHILD) { w->up = p; p->kids.push_back(w); }
	else { w->owner = Topo(p); tops.push_back(w); }
	if (cx == CW_USEDEFAULT) { cx = 1000; cy = 700; }
	if (x == CW_USEDEFAULT) {
		MONITORINFO mi{sizeof mi};
		if (GetMonitorInfoW(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY), &mi)) { x = mi.rcWork.left + std::max<int>(0, (mi.rcWork.right - mi.rcWork.left - cx) / 2); y = mi.rcWork.top + std::max<int>(0, (mi.rcWork.bottom - mi.rcWork.top - cy) / 2); }
		else x = y = 0;
	}
	w->x = x; w->y = y; w->w = std::max(0, cx); w->h = std::max(0, cy);
	Fundo(w);
	Anota(w);
	if (w->cls->name == L"EDIT") { w->ed = new Escrita; w->ed->f = LetraFaz(L"Segoe UI", -15, 400, false); }
	(void)arg;
	Manda(w, WM_NCCREATE, 0, 0);
	if (Manda(w, WM_CREATE, 0, 0) == -1) { DestroyWindow(H(w)); return nullptr; }
	if (style & WS_VISIBLE) ShowWindow(H(w), style & WS_MAXIMIZE ? SW_SHOWMAXIMIZED : SW_SHOW);
	return H(w);
}
BOOL DestroyWindow(HWND h)
{
	Win *w = J(h);
	if (!w) return FALSE;
	if (cap && Dentro(cap, w)) { Win *c = cap; cap = nullptr; Manda(c, WM_CAPTURECHANGED, 0, 0); }
	if (w->shown) ShowWindow(h, SW_HIDE);
	if (w->dead) return TRUE;
	Manda(w, WM_DESTROY, 0, 0);
	const std::vector<Win *> own = tops;
	for (Win *t : own) if (t->owner == w && !t->dead) DestroyWindow(H(t));
	while (!w->kids.empty()) DestroyWindow(H(w->kids.back()));
	Manda(w, WM_NCDESTROY, 0, 0);
	if (foc && Dentro(foc, w)) foc = nullptr;
	if (hov && Dentro(hov, w)) hov = nullptr;
	if (caret.h == w) caret = {};
	if (mv.h == w) mv = {};
	if (modal == w) modal = nullptr;
#ifdef TEM_X11
	if (w->up && w->xid) { XDestroyWindow(sd, w->xid); XFlush(sd); w->xid = 0; }
	{ std::lock_guard<std::mutex> g(hm); for (size_t i = atalhos.size(); i--;) if (atalhos[i].h == h) { Solta(atalhos[i]); atalhos.erase(atalhos.begin() + i); } }
#endif
#ifdef __APPLE__
	if (w->view) { Oc<void>(w->view, "removeFromSuperview"); Oc<void>(w->view, "release"); w->view = nullptr; }
#endif
	{
		std::lock_guard<std::recursive_mutex> g(mx);
		w->dead = true;
		w->inval = false;
		relogios.erase(std::remove_if(relogios.begin(), relogios.end(), [&](const Relogio &r) { return r.h == w; }), relogios.end());
		fila.erase(std::remove_if(fila.begin(), fila.end(), [&](const MSG &m) { return m.hwnd == h; }), fila.end());
	}
	entradas.erase(std::remove_if(entradas.begin(), entradas.end(), [&](const Entrada &e) { return e.t == w; }), entradas.end());
	std::vector<Win *> &v = w->up ? w->up->kids : tops;
	v.erase(std::remove(v.begin(), v.end(), w), v.end());
	if (!w->up) Some(w);
	delete w->back; w->back = nullptr;
	if (w->rgn) cairo_region_destroy(w->rgn);
	w->rgn = nullptr;
	if (w->ed) { delete w->ed; w->ed = nullptr; }
	w->props.clear(); w->spans.clear(); w->text.clear();
	return TRUE;
}
bool PxJanelaNativa(HWND h, PxNativa &o)
{
	Win *w = J(h);
	if (!w || w->ed || !Minha()) return false;
	Win *t = Topo(w);
	if (!Existe(t)) return false;
#ifdef TEM_X11
	if (!t->x11) return false;
	if (w->up && !w->xid) {
		XSetWindowAttributes a{};
		a.background_pixmap = None;
		a.bit_gravity = NorthWestGravity;
		Window p = 0;
		for (Win *q = w->up; q && !p; q = q->up) p = q->xid;
		// O mouse não é ouvido aqui: passa para a janela de cima, e a mensagem certa é escolhida pela posição.
		w->xid = XCreateWindow(sd, p, 0, 0, 1, 1, 0, CopyFromParent, InputOutput, CopyFromParent, CWBackPixmap | CWBitGravity, &a);
		Lugar(w);
		Forma(w);
		if (w->shown) Mapeia(w, true);
		XSync(sd, False);
	}
	o.id = w->xid;
	o.display = sd;
	return w->xid != 0;
#elif defined __APPLE__
	void *n = MacJanela(t);
	if (!n) return false;
	if (w->up && !w->view) {
		SDL_GetWindowSurface(t->sw); // o SDL põe a camada dele agora; se viesse depois, taparia a prévia
		w->view = Oc<void *>(Oc<void *>((void *)objc_getClass("NSView"), "alloc"), "initWithFrame:", MacRect{0, 0, 1, 1});
		Oc<void>(w->view, "setWantsLayer:", (signed char)1);
		Lugar(w);
		Oc<void>(w->view, "setHidden:", (signed char)!w->shown);
		Oc<void>(Oc<void *>(n, "contentView"), "addSubview:", w->view);
	}
	o.view = (decltype(o.view))(w->up ? w->view : Oc<void *>(n, "contentView"));
	return o.view != nullptr;
#else
	return false;
#endif
}

// ---------- perguntar e mudar ----------
BOOL IsWindow(HWND h)
{
#ifdef TEM_X11
	RECT r;
	if (const Window x = Fora(h)) return ForaRect(x, &r);
#endif
	return J(h) != nullptr;
}
BOOL IsWindowVisible(HWND h)
{
#ifdef TEM_X11
	if (const Window x = Fora(h)) return ForaVe(x) || XTem(x, "_NET_WM_STATE", "_NET_WM_STATE_HIDDEN"); // minimizada continua valendo como aberta
#endif
	Win *w = J(h);
	return w && Visivel(w);
}
BOOL IsIconic(HWND h)
{
#ifdef TEM_X11
	if (const Window x = Fora(h)) return XTem(x, "_NET_WM_STATE", "_NET_WM_STATE_HIDDEN");
#endif
	Win *w = J(h);
	return w && w->iconic;
}
BOOL IsZoomed(HWND h) { Win *w = J(h); return w && w->zoomed; }
BOOL GetWindowRect(HWND h, RECT *r)
{
#ifdef TEM_X11
	if (const Window x = Fora(h)) return ForaRect(x, r);
#endif
	Win *w = J(h);
	if (!w) return FALSE;
	const POINT p = Origem(w);
	*r = {p.x, p.y, p.x + w->w, p.y + w->h};
	return TRUE;
}
BOOL GetClientRect(HWND h, RECT *r) { if (!GetWindowRect(h, r)) return FALSE; *r = {0, 0, r->right - r->left, r->bottom - r->top}; return TRUE; }
int MapWindowPoints(HWND from, HWND to, POINT *p, UINT n)
{
	RECT a{}, b{};
	if (from) GetWindowRect(from, &a);
	if (to) GetWindowRect(to, &b);
	for (UINT i = 0; i < n; i++) { p[i].x += a.left - b.left; p[i].y += a.top - b.top; }
	return MAKELONG(a.left - b.left, a.top - b.top);
}
BOOL ClientToScreen(HWND h, POINT *p) { if (!IsWindow(h)) return FALSE; MapWindowPoints(h, nullptr, p, 1); return TRUE; }
BOOL ScreenToClient(HWND h, POINT *p) { if (!IsWindow(h)) return FALSE; MapWindowPoints(nullptr, h, p, 1); return TRUE; }
BOOL AdjustWindowRectExForDpi(RECT *, DWORD, BOOL, DWORD, UINT) { return TRUE; } // a janela não tem moldura: o de dentro é o tamanho todo
BOOL GetWindowPlacement(HWND h, WINDOWPLACEMENT *p)
{
	Win *w = J(h);
	if (!w) return FALSE;
	p->flags = 0;
	p->showCmd = w->iconic ? 2 : w->zoomed ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
	p->ptMinPosition = p->ptMaxPosition = {-1, -1};
	p->rcNormalPosition = w->normal;
	return TRUE;
}
BOOL SetWindowPlacement(HWND h, const WINDOWPLACEMENT *p)
{
	Win *w = J(h);
	if (!w) return FALSE;
	const RECT r = p->rcNormalPosition;
	w->normal = r;
	if (!w->zoomed && !w->iconic) Poe(w, r.left, r.top, r.right - r.left, r.bottom - r.top);
	if (p->showCmd != SW_HIDE || w->shown) ShowWindow(h, (int)p->showCmd);
	return TRUE;
}
int GetSystemMetrics(int i)
{
	const std::vector<Mon> v = Mons();
	const float s = v.empty() ? 1 : v[0].scale;
	switch (i) {
	case SM_CXSCREEN: return v.empty() ? 0 : v[0].r.right - v[0].r.left;
	case SM_CYSCREEN: return v.empty() ? 0 : v[0].r.bottom - v[0].r.top;
	case SM_CXICON: case SM_CYICON: return (int)lroundf(32 * s);
	case SM_CXSMICON: case SM_CYSMICON: return (int)lroundf(16 * s);
	}
	return 0; // sem moldura
}
int GetSystemMetricsForDpi(int i, UINT dpi) { return i == SM_CXICON || i == SM_CYICON ? (int)(32 * dpi / 96) : i == SM_CXSMICON || i == SM_CYSMICON ? (int)(16 * dpi / 96) : GetSystemMetrics(i); }
LONG_PTR GetWindowLongPtrW(HWND h, int i)
{
#ifdef TEM_X11
	if (const Window x = Fora(h)) {
		if (i == GWL_STYLE) return (LONG_PTR)((ForaVe(x) ? WS_VISIBLE : 0) | (XTem(x, "_NET_WM_STATE", "_NET_WM_STATE_FULLSCREEN") ? 0 : WS_CAPTION));
		if (i != GWL_EXSTYLE) return 0;
		bool tool = XTem(x, "_NET_WM_STATE", "_NET_WM_STATE_SKIP_TASKBAR");
		for (const char *k : {"_NET_WM_WINDOW_TYPE_DOCK", "_NET_WM_WINDOW_TYPE_DESKTOP", "_NET_WM_WINDOW_TYPE_TOOLTIP", "_NET_WM_WINDOW_TYPE_NOTIFICATION"}) tool = tool || XTem(x, "_NET_WM_WINDOW_TYPE", k);
		return tool ? WS_EX_TOOLWINDOW : 0;
	}
#endif
	Win *w = J(h);
	if (!w) return 0;
	switch (i) {
	case GWL_STYLE: return (LONG_PTR)(w->style | (w->shown ? WS_VISIBLE : 0) | (w->zoomed ? WS_MAXIMIZE : 0) | (w->iconic ? WS_MINIMIZE : 0));
	case GWL_EXSTYLE: return (LONG_PTR)w->ex;
	case GWLP_WNDPROC: return (LONG_PTR)w->proc;
	case GWLP_USERDATA: return w->user;
	}
	return 0;
}
LONG_PTR SetWindowLongPtrW(HWND h, int i, LONG_PTR v)
{
	Win *w = J(h);
	if (!w) return 0;
	const LONG_PTR was = GetWindowLongPtrW(h, i);
	switch (i) {
	case GWL_STYLE: w->style = (DWORD)v & ~(WS_VISIBLE | WS_MAXIMIZE | WS_MINIMIZE); break;
	case GWLP_WNDPROC: w->proc = (WNDPROC)v; break;
	case GWLP_USERDATA: w->user = v; break;
	case GWL_EXSTYLE: {
		const DWORD turn = w->ex ^ (DWORD)v;
		w->ex = (DWORD)v;
		if (turn & WS_EX_LAYERED) { w->ulw = false; w->alpha = 255; w->spans.clear(); Fundo(w); }
		if (turn & WS_EX_TOPMOST && w->sw && !w->loose) SDL_SetWindowAlwaysOnTop(w->sw, (v & WS_EX_TOPMOST) != 0);
		bool native = false;
		for (Win *k : w->kids) native = native || k->xid || k->view;
		if (w->sw && !native && w->style & WS_POPUP && v & WS_EX_LAYERED && !w->argb) { // transparência se escolhe ao nascer: nasce de novo
			const bool on = w->shown;
			if (on) ShowWindow(h, SW_HIDE);
			Some(w);
			if (on) ShowWindow(h, SW_SHOWNA);
		} else if (turn & (WS_EX_TRANSPARENT | WS_EX_LAYERED)) { Forma(w); if (w->shown) MostraToda(w); }
		break;
	}
	}
	return was;
}
ULONG_PTR GetClassLongPtrW(HWND h, int i)
{
	Win *w = J(h);
	return !w ? 0 : (ULONG_PTR)(i == GCLP_HCURSOR ? w->cls->cur : i == GCLP_HICON ? w->cls->icon : i == GCLP_HICONSM ? w->cls->low : nullptr);
}
ULONG_PTR SetClassLongPtrW(HWND h, int i, LONG_PTR v)
{
	const ULONG_PTR was = GetClassLongPtrW(h, i);
	if (Win *w = J(h)) { if (i == GCLP_HCURSOR) w->cls->cur = (HCURSOR)v; else if (i == GCLP_HICON) { w->cls->icon = (HICON)v; Emblema(w); } else if (i == GCLP_HICONSM) w->cls->low = (HICON)v; }
	return was;
}
BOOL SetWindowTextW(HWND h, LPCWSTR s) { return J(h) && SendMessageW(h, WM_SETTEXT, 0, (LPARAM)(s ? s : L"")); }
static std::wstring Titulo(HWND h)
{
#ifdef TEM_X11
	if (const Window x = Fora(h)) { std::string s = XStr(x, "_NET_WM_NAME"); return PxW((s.empty() ? XStr(x, "WM_NAME") : s).c_str()); }
#endif
	Win *w = J(h);
	return w ? w->text : L"";
}
int GetWindowTextLengthW(HWND h) { return (int)Titulo(h).size(); }
int GetWindowTextW(HWND h, LPWSTR b, int n) { if (n < 1) return 0; wcsncpy_s(b, n, Titulo(h).c_str(), _TRUNCATE); return (int)wcslen(b); }
int GetClassNameW(HWND h, LPWSTR b, int n)
{
	std::wstring s;
	if (Win *w = J(h)) s = w->cls->name;
#ifdef TEM_X11
	else if (const Window x = Fora(h)) { const std::string c = XStr(x, "WM_CLASS"); const size_t z = c.find('\0'); s = PxW(z == std::string::npos ? c.c_str() : c.c_str() + std::min(z + 1, c.size())); }
#endif
	if (n < 1) return 0;
	wcsncpy_s(b, n, s.c_str(), _TRUNCATE);
	return (int)wcslen(b);
}
HWND GetWindow(HWND h, UINT what)
{
	Win *w = J(h);
	if (what == GW_OWNER) {
		if (w) return w->owner ? H(w->owner) : nullptr;
#ifdef TEM_X11
		if (const Window x = Fora(h)) { const auto v = XNums(x, "WM_TRANSIENT_FOR"); return !v.empty() && v[0] && v[0] != Raiz() ? DeFora(v[0]) : nullptr; }
#endif
		return nullptr;
	}
	if (what != GW_HWNDNEXT) return nullptr;
	if (w && w->up) { auto &k = w->up->kids; for (size_t i = 1; i < k.size(); i++) if (k[i] == w) return H(k[i - 1]); return nullptr; }
#ifdef TEM_X11
	static std::vector<Window> all;
	static double at = -1e9;
	if (Agora() - at > 50) { all = Pilha(); at = Agora(); }
	const Window x = w ? w->xid : Fora(h);
	for (size_t i = 0; i + 1 < all.size(); i++) if (all[i] == x) return DeFora(all[i + 1]);
	return nullptr;
#else
	for (size_t i = 1; i < tops.size(); i++) if (tops[i] == w) return H(tops[i - 1]);
	return nullptr;
#endif
}
HWND FindWindowW(LPCWSTR cls, LPCWSTR text)
{
	for (size_t i = tops.size(); i--;) if ((!cls || tops[i]->cls->name == cls) && (!text || tops[i]->text == text)) return H(tops[i]);
#ifdef TEM_X11
	if (!cls || !Xis()) return nullptr;
	const std::string want = PxU8(cls);
	std::lock_guard<std::recursive_mutex> g(xm);
	std::vector<Window> now{Raiz()};
	for (int deep = 0; deep < 3; deep++) { // a escondida também: ela pode estar guardada do lado do relógio
		std::vector<Window> next;
		for (Window w : now) {
			Window r, p, *k = nullptr; unsigned n = 0;
			if (!XQueryTree(Xis(), w, &r, &p, &k, &n) || !k) continue;
			for (unsigned i = 0; i < n; i++) { if (XStr(k[i], "_BELERO_CLASSE") == want && (!text || Titulo(DeFora(k[i])) == text)) { const Window x = k[i]; XFree(k); return DeFora(x); } next.push_back(k[i]); }
			XFree(k);
		}
		now = next;
	}
#endif
	return nullptr;
}
HWND FindWindowExW(HWND parent, HWND after, LPCWSTR cls, LPCWSTR text)
{
	if (!parent) return after ? nullptr : FindWindowW(cls, text);
	Win *p = J(parent), *a = J(after);
	if (p) for (size_t i = a ? std::find(p->kids.begin(), p->kids.end(), a) - p->kids.begin() : p->kids.size(); i--;) { Win *k = p->kids[i]; if ((!cls || k->cls->name == cls) && (!text || k->text == text)) return H(k); }
	return nullptr;
}
BOOL EnumWindows(WNDENUMPROC f, LPARAM l)
{
	std::vector<HWND> v;
	for (size_t i = tops.size(); i--;) v.push_back(H(tops[i]));
#ifdef TEM_X11
	if (Xis()) {
		std::vector<unsigned long> list = XNums(Raiz(), "_NET_CLIENT_LIST_STACKING");
		if (list.empty()) list = XNums(Raiz(), "_NET_CLIENT_LIST");
		std::reverse(list.begin(), list.end());
		if (list.empty()) for (Window x : Pilha()) list.push_back(x);
		for (unsigned long x : list) { const HWND h = DeFora(x); if (!J(h)) v.push_back(h); }
	}
#endif
	for (HWND h : v) if (!f(h, l)) return FALSE;
	return TRUE;
}
static Win *NoPonto(Win *w, POINT p) // a filha mais de dentro; p na tela
{
	for (size_t i = w->kids.size(); i--;) {
		Win *k = w->kids[i];
		RECT r;
		if (!k->shown || !GetWindowRect(H(k), &r) || !PtInRect(&r, p) || (k->rgn && !cairo_region_contains_point(k->rgn, p.x - r.left, p.y - r.top))) continue;
		if (Manda(k, WM_NCHITTEST, 0, MAKELPARAM(p.x, p.y)) == HTTRANSPARENT) continue;
		return NoPonto(k, p);
	}
	return w;
}
HWND WindowFromPoint(POINT p)
{
#ifdef TEM_X11
	for (Window x : Pilha()) {
		const HWND h = DeFora(x);
		RECT r;
		if (!GetWindowRect(h, &r) || !PtInRect(&r, p)) continue;
		Win *w = J(h);
		if (!w) return h;
		if (w->ex & WS_EX_TRANSPARENT || w->ulw) { bool in = false; for (auto &q : w->spans) in = in || PtInRect(&q, {p.x - r.left, p.y - r.top}); if (!in || w->ex & WS_EX_TRANSPARENT) continue; }
		return H(NoPonto(w, p));
	}
	return nullptr;
#else
	for (size_t i = tops.size(); i--;) { RECT r; Win *w = tops[i]; if (w->shown && !w->iconic && !(w->ex & WS_EX_TRANSPARENT) && GetWindowRect(H(w), &r) && PtInRect(&r, p)) return H(NoPonto(w, p)); }
	return nullptr;
#endif
}
HWND GetForegroundWindow()
{
	if (Win *t = DaVez()) return H(t);
#ifdef TEM_X11
	if (Xis()) { const auto v = XNums(Raiz(), "_NET_ACTIVE_WINDOW"); if (!v.empty() && v[0]) return DeFora(v[0]); }
#endif
	return nullptr;
}
BOOL SetForegroundWindow(HWND h)
{
#ifdef TEM_X11
	if (const Window x = Fora(h)) { RaizMsg(x, "_NET_ACTIVE_WINDOW", 2, CurrentTime, 0, 0, 0); return TRUE; }
#endif
	Win *w = Topo(J(h));
	if (!w || w->loose || !w->sw || !w->shown) return FALSE;
	if (DaVez() != w) SDL_RaiseWindow(w->sw);
	return TRUE;
}
BOOL AllowSetForegroundWindow(DWORD) { return FALSE; } // aqui quem decide é o sistema
DWORD GetWindowThreadProcessId(HWND h, DWORD *pid)
{
	if (pid) *pid = 0;
#ifdef TEM_X11
	if (const Window x = Fora(h)) { const auto v = XNums(x, "_NET_WM_PID"); if (v.empty()) return 0; if (pid) *pid = (DWORD)v[0]; return (DWORD)v[0]; }
#endif
	if (!J(h)) return 0;
	if (pid) *pid = GetCurrentProcessId();
	return GetCurrentThreadId();
}
BOOL SetPropW(HWND h, LPCWSTR k, HANDLE v) { Win *w = J(h); if (!w) return FALSE; w->props[k] = v; return TRUE; }
BOOL SetWindowDisplayAffinity(HWND h, DWORD how) { return J(h) && !how; } // nem o X11 nem o Mac de hoje escondem uma janela da captura
int SetWindowRgn(HWND h, HRGN r, BOOL paint)
{
	Win *w = J(h);
	Regiao *q = (Regiao *)r;
	if (!w) return 0;
	if (w->rgn) cairo_region_destroy(w->rgn);
	w->rgn = q ? cairo_region_reference(q->r) : nullptr;
	delete q;
	Forma(w);
	if (paint) InvalidateRect(h, nullptr, TRUE);
	return 1;
}
BOOL SetLayeredWindowAttributes(HWND h, COLORREF, BYTE alpha, DWORD fl)
{
	Win *w = J(h);
	if (!w || !(w->ex & WS_EX_LAYERED) || !(fl & LWA_ALPHA)) return FALSE;
	if (w->ulw) { w->ulw = false; Fundo(w); Forma(w); }
	if (w->alpha == alpha) return TRUE;
	w->alpha = alpha;
	MostraToda(w);
	return TRUE;
}
BOOL UpdateLayeredWindow(HWND h, HDC, const POINT *at, const SIZE *sz, HDC src, const POINT *from, COLORREF, const BLENDFUNCTION *b, DWORD)
{
	Win *w = J(h);
	Dc *s = (Dc *)src;
	if (!w || !(w->ex & WS_EX_LAYERED) || (s && (!s->b || !sz))) return FALSE;
	if (b) w->alpha = b->SourceConstantAlpha;
	if (s) {
		if (!w->ulw) { w->ulw = true; w->spans.clear(); }
		const int W = std::max(1, (int)sz->cx), H_ = std::max(1, (int)sz->cy), fx = from ? from->x : 0, fy = from ? from->y : 0;
		if (!w->back || w->back->w != W || w->back->h != H_) { delete w->back; w->back = new Bmp(W, H_); }
		for (int y = 0; y < H_; y++) {
			const int n = y + fy < s->b->h ? std::min(W, s->b->w - fx) : 0;
			if (n > 0) memcpy(w->back->row(y), s->b->row(y + fy) + fx, (size_t)n * 4);
			if (n < W) memset(w->back->row(y) + std::max(0, n), 0, (size_t)(W - std::max(0, n)) * 4);
		}
	}
	Poe(w, at ? at->x : w->x, at ? at->y : w->y, s ? sz->cx : w->w, s ? sz->cy : w->h);
	if (w->dead) return FALSE;
	if (s) Vazios(w);
	if (s || b) MostraToda(w);
	return TRUE;
}
BOOL SystemParametersInfoW(UINT what, UINT, void *out, UINT)
{
	if (what == SPI_GETCLIENTAREAANIMATION) *(BOOL *)out = TRUE;
	else if (what == SPI_GETCARETWIDTH) *(DWORD *)out = 1;
	else return FALSE;
	return TRUE;
}
UINT RegisterWindowMessageW(LPCWSTR n)
{
	static std::map<std::wstring, UINT> all;
	return all.emplace(n, 0xC000 + (UINT)all.size()).first->second;
}
HRESULT DwmSetWindowAttribute(HWND h, DWORD a, const void *v, DWORD)
{
	Win *w = J(h);
	if (!w || w->up || !(w->style & WS_POPUP)) return E_FAIL;
	if (a == 33) {
		const int k = *(const int *)v;
		w->round = k == 2 ? (int)lroundf(DpiDe(w) / 12.f) : k == 3 ? (int)lroundf(DpiDe(w) / 24.f) : 0;
		Forma(w);
	} else if (a == 34) w->edge = *(const COLORREF *)v;
	else return E_FAIL;
	if (w->shown) MostraToda(w);
	return S_OK;
}
HRESULT DwmGetWindowAttribute(HWND, DWORD a, void *v, DWORD n)
{
	if (a != 14 || n < 4) return E_FAIL;
	*(int *)v = 0; // escondida pelo sistema: não existe aqui
	return S_OK;
}

// ---------- o que chega do sistema ----------
static Win *DoSdlWin(SDL_WindowID id) { for (Win *t : tops) if (t->sid == id && t->sw) return t; return nullptr; }
static double cliqueAt = -1e9;
static POINT cliqueEm;
static int cliqueQual;
static bool Dobrado(int which, POINT p)
{
	const double t = Agora();
	const bool two = which == cliqueQual && t - cliqueAt < 500 && abs(p.x - cliqueEm.x) <= Pn(4) && abs(p.y - cliqueEm.y) <= Pn(4);
	cliqueAt = two ? -1e9 : t; cliqueEm = p; cliqueQual = which;
	return two;
}
static bool maisTarde; // dois cliques na barra do alto: maximiza quando soltar
static void Evento(const SDL_Event &e)
{
	Win *t = DoSdlWin(e.window.windowID);
	auto at = [&](float x, float y) { return POINT{t->x + Pn(x), t->y + Pn(y)}; };
	switch (e.type) {
	case SDL_EVENT_USER: acordando = false; return;
	case SDL_EVENT_QUIT: // pediram o fim pelo terminal ou pelo sistema: guarda e sai pelo caminho normal
		if (!tops.empty()) { for (Win *w : std::vector<Win *>(tops)) if (!w->owner && !(w->style & WS_POPUP)) Manda(w, WM_ENDSESSION, 1, 0); PostQuitMessage(0); }
		return;
	case SDL_EVENT_CLIPBOARD_UPDATE: for (Win *w : tops) if (w->props.count(L"\1area")) Entrega(H(w), WM_CLIPBOARDUPDATE, 0, 0); return;
	case SDL_EVENT_DISPLAY_ADDED: case SDL_EVENT_DISPLAY_REMOVED: case SDL_EVENT_DISPLAY_MOVED: case SDL_EVENT_DISPLAY_ORIENTATION: case SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED: case SDL_EVENT_DISPLAY_DESKTOP_MODE_CHANGED: case SDL_EVENT_DISPLAY_USABLE_BOUNDS_CHANGED: case SDL_EVENT_DISPLAY_CONTENT_SCALE_CHANGED:
		Monitores();
		return;
	}
	if (!t) return;
	switch (e.type) {
	case SDL_EVENT_WINDOW_CLOSE_REQUESTED: Entrega(H(t), WM_CLOSE, 0, 0); return;
	case SDL_EVENT_WINDOW_EXPOSED: MostraToda(t); return;
	case SDL_EVENT_WINDOW_MOVED: case SDL_EVENT_WINDOW_RESIZED: case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: case SDL_EVENT_WINDOW_MINIMIZED: case SDL_EVENT_WINDOW_MAXIMIZED: case SDL_EVENT_WINDOW_RESTORED:
	case SDL_EVENT_WINDOW_ENTER_FULLSCREEN: case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN: Confere(t); return;
	case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED: {
		static std::map<Win *, UINT> last;
		Monitores();
		const UINT d = DpiDe(t), was = last.count(t) ? last[t] : d;
		last[t] = d;
		if (d == was) return;
		RECT r{t->x, t->y, t->x + (LONG)((long long)t->w * d / was), t->y + (LONG)((long long)t->h * d / was)};
		Manda(t, WM_DPICHANGED, (WPARAM)(DWORD)MAKELONG(d, d), (LPARAM)&r);
		return;
	}
	case SDL_EVENT_WINDOW_FOCUS_GAINED: Cima(); if (!foc || Topo(foc) != t) Foca(t); return;
	case SDL_EVENT_WINDOW_FOCUS_LOST: if (foc && Topo(foc) == t) Foca(nullptr); return;
	case SDL_EVENT_WINDOW_MOUSE_LEAVE: entradas.push_back({E_LEAVE, t, 0, 0}); return;
	case SDL_EVENT_WINDOW_HIT_TEST: { // o sistema começou a arrastar
		POINT p;
		GetCursorPos(&p);
		if (Manda(t, WM_NCHITTEST, 0, MAKELPARAM(p.x, p.y)) == HTCAPTION && Dobrado(-1, p)) maisTarde = true;
		if (mv.state != 2) { mv = {}; mv.h = t; mv.state = 2; Manda(t, WM_ENTERSIZEMOVE, 0, 0); }
		return;
	}
	case SDL_EVENT_MOUSE_MOTION: {
		const POINT p = at(e.motion.x, e.motion.y);
		if (!entradas.empty() && entradas.back().kind == E_MOVE && entradas.back().t == t) { entradas.back().x = p.x; entradas.back().y = p.y; }
		else entradas.push_back({E_MOVE, t, p.x, p.y});
		return;
	}
	case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP: { const POINT p = at(e.button.x, e.button.y); entradas.push_back({E_BUTTON, t, p.x, p.y, e.button.button, e.button.down}); return; }
	case SDL_EVENT_MOUSE_WHEEL: {
		const POINT p = at(e.wheel.mouse_x, e.wheel.mouse_y);
		if (const int n = (int)lroundf(e.wheel.y * 120)) entradas.push_back({E_WHEEL, t, p.x, p.y, n});
		if (const int n = (int)lroundf(e.wheel.x * 120)) entradas.push_back({E_HWHEEL, t, p.x, p.y, n});
		return;
	}
	case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: { Entrada q{E_KEY, t, 0, 0, (int)e.key.scancode, e.key.down, e.key.repeat}; entradas.push_back(q); return; }
	case SDL_EVENT_TEXT_INPUT: { Entrada q{E_TEXT, t, 0, 0}; q.s = PxW(e.text.text); entradas.push_back(q); return; }
	}
}
static void Bombeia()
{
	SDL_Event e;
	while (SDL_PollEvent(&e)) Evento(e);
}
static WPARAM Junto() { return (ks[VK_LBUTTON] ? MK_LBUTTON : 0) | (ks[VK_RBUTTON] ? MK_RBUTTON : 0) | (ks[VK_MBUTTON] ? 0x10 : 0) | (ks[VK_SHIFT] ? MK_SHIFT : 0) | (ks[VK_CONTROL] ? MK_CONTROL : 0); }
static void Pousa(Win *w, int hit) // o mouse trocou de janela: avisa a de antes
{
	if (hov && !hov->dead && (hov != w || hit != HTCLIENT) && hov->leave) { hov->leave = false; Entrega(H(hov), WM_MOUSELEAVE, 0, 0); }
	if (hov && !hov->dead && (hov != w || hit == HTCLIENT) && hov->ncLeave) { hov->ncLeave = false; Entrega(H(hov), WM_NCMOUSELEAVE, 0, 0); }
	hov = w;
}
static void Conduz(POINT p)
{
	const int dx = p.x - mv.at.x, dy = p.y - mv.at.y;
	RECT r = mv.was;
	Win *w = mv.h;
	if (w->zoomed) return;
	if (mv.hit == HTCAPTION) OffsetRect(&r, dx, dy);
	MINMAXINFO m{};
	Manda(w, WM_GETMINMAXINFO, 0, (LPARAM)&m);
	const int mw = std::max(40, (int)m.ptMinTrackSize.x), mh = std::max(40, (int)m.ptMinTrackSize.y);
	if (mv.hit == HTLEFT || mv.hit == HTTOPLEFT || mv.hit == HTBOTTOMLEFT) r.left = std::min(r.left + dx, r.right - mw);
	if (mv.hit == HTRIGHT || mv.hit == HTTOPRIGHT || mv.hit == HTBOTTOMRIGHT) r.right = std::max(r.right + dx, r.left + mw);
	if (mv.hit == HTTOP || mv.hit == HTTOPLEFT || mv.hit == HTTOPRIGHT) r.top = std::min(r.top + dy, r.bottom - mh);
	if (mv.hit == HTBOTTOM || mv.hit == HTBOTTOMLEFT || mv.hit == HTBOTTOMRIGHT) r.bottom = std::max(r.bottom + dy, r.top + mh);
	Poe(w, r.left, r.top, r.right - r.left, r.bottom - r.top);
}
static bool Tranca(Win *t) { return modal && t && Topo(t) != modal && (t == Topo(modal->owner) || !t->loose); } // uma pergunta aberta: o resto espera
static bool ProximaEntrada(MSG &m)
{
	while (!entradas.empty() || remouse) {
		Entrada e;
		if (entradas.empty()) { // uma janela apareceu, sumiu ou andou embaixo do mouse
			remouse = false;
			SDL_Window *s = SDL_GetMouseFocus();
			Win *t = nullptr;
			for (Win *q : tops) if (q->sw && q->sw == s) t = q;
			POINT p;
			if (!GetCursorPos(&p)) continue;
			if (!t && !cap) { Pousa(nullptr, HTNOWHERE); continue; }
			e = {E_MOVE, t ? t : Topo(cap), p.x, p.y};
		} else { e = entradas.front(); entradas.pop_front(); }
		m = {};
		m.time = (DWORD)SDL_GetTicks();
		m.pt = {e.x, e.y};
		if (e.kind == E_LEAVE) { if (!cap) Pousa(nullptr, HTNOWHERE); continue; }
		if (e.kind == E_KEY) {
			const Tecla *k = DoSdl(e.n);
			if (!k) continue;
			const int vk = VkDe(k), g = Geral(vk);
			const bool was = ks[vk] != 0;
			ks[vk] = e.down;
			if (g != vk) ks[g] = g == VK_SHIFT ? ks[VK_LSHIFT] | ks[VK_RSHIFT] : g == VK_CONTROL ? ks[VK_LCONTROL] | ks[VK_RCONTROL] : ks[VK_LMENU] | ks[VK_RMENU];
			if (!e.down) keyTold = true;
			Win *t = foc ? foc : e.t;
			if (Tranca(t)) continue;
			const bool sys = (ks[VK_MENU] && !ks[VK_CONTROL]) || vk == VK_F10;
			m.hwnd = H(t);
			m.message = e.down ? sys ? WM_SYSKEYDOWN : WM_KEYDOWN : sys ? WM_SYSKEYUP : WM_KEYUP;
			m.wParam = g;
			m.lParam = 1 | (k->set1 & 0xFF) << 16 | (k->set1 >= 0xE000 ? 1 << 24 : 0) | (sys && ks[VK_MENU] ? 1 << 29 : 0) | (was ? 1 << 30 : 0);
			if (e.down) keyTold = false;
			return true;
		}
		if (e.kind == E_TEXT) { // o app engoliu a tecla: a letra dela não chega
			Win *t = foc ? foc : e.t;
			if (!keyTold || Tranca(t)) continue;
			for (size_t i = 0; i < e.s.size(); i++) { if (e.s[i] < 32) continue; std::lock_guard<std::recursive_mutex> g(mx); fila.push_back({H(t), WM_CHAR, (WPARAM)e.s[i], 1, m.time, m.pt}); }
			std::lock_guard<std::recursive_mutex> g(mx);
			if (fila.empty()) continue;
			m = fila.front();
			fila.pop_front();
			return true;
		}
		POINT p{e.x, e.y};
		if (e.kind == E_MOVE && (cap || mv.state == 3)) GetCursorPos(&p); // a janela pode ter andado depois deste aviso
		ultimo = p;
		const int vk = e.kind != E_BUTTON ? 0 : e.n == SDL_BUTTON_LEFT ? VK_LBUTTON : e.n == SDL_BUTTON_RIGHT ? VK_RBUTTON : e.n == SDL_BUTTON_MIDDLE ? VK_MBUTTON : e.n == SDL_BUTTON_X1 ? 5 : 6;
		if (vk && !e.down && !ks[vk]) continue; // já contada como solta
		if (vk && !e.rep) ks[vk] = e.down;
		if (mv.state == 3) {
			if (e.kind == E_MOVE) { Conduz(p); continue; }
			if (vk == VK_LBUTTON && !e.down) { Win *w = mv.h; mv = {}; Manda(w, WM_EXITSIZEMOVE, 0, 0); continue; }
		}
		Win *t = cap ? cap : NoPonto(e.t, p);
		if (Tranca(t)) continue;
		int hit = HTCLIENT;
		const LPARAM scr = MAKELPARAM(p.x, p.y);
		if (!cap && t) hit = (int)Manda(t, WM_NCHITTEST, 0, scr);
		if (!t || t->dead || hit == HTTRANSPARENT || hit == HTNOWHERE) continue;
		m.hwnd = H(t);
		m.pt = p;
		if (e.kind == E_WHEEL || e.kind == E_HWHEEL) { m.message = e.kind == E_WHEEL ? WM_MOUSEWHEEL : WM_MOUSEHWHEEL; m.wParam = (DWORD)MAKELONG(Junto(), e.n); m.lParam = scr; return true; }
		if (!cap) Pousa(t, hit);
		POINT c = p;
		ScreenToClient(H(t), &c);
		const LPARAM in = MAKELPARAM(c.x, c.y);
		if (e.kind == E_MOVE) {
			m.message = hit == HTCLIENT ? WM_MOUSEMOVE : WM_NCMOUSEMOVE;
			m.wParam = hit == HTCLIENT ? Junto() : hit;
			m.lParam = hit == HTCLIENT ? in : scr;
			if (!cap) Manda(t, WM_SETCURSOR, (WPARAM)m.hwnd, MAKELPARAM(hit, m.message));
			if (t->dead) continue;
			return true;
		}
		const bool two = e.down && Dobrado(vk, p) && (hit != HTCLIENT || t->cls->style & 8);
		if (hit != HTCLIENT) {
			if (vk != VK_LBUTTON) continue;
			m.message = !e.down ? WM_NCLBUTTONUP : two ? WM_NCLBUTTONDBLCLK : WM_NCLBUTTONDOWN;
			m.wParam = hit; m.lParam = scr;
			return true;
		}
		m.message = vk == VK_LBUTTON ? !e.down ? WM_LBUTTONUP : two ? WM_LBUTTONDBLCLK : WM_LBUTTONDOWN : vk == VK_RBUTTON ? e.down ? WM_RBUTTONDOWN : WM_RBUTTONUP : vk == VK_MBUTTON ? e.down ? WM_MBUTTONDOWN : WM_MBUTTONUP : e.down ? WM_XBUTTONDOWN : WM_XBUTTONUP;
		m.wParam = Junto() | (vk == 5 || vk == 6 ? (WPARAM)(vk - 4) << 16 : 0);
		m.lParam = in;
		return true;
	}
	return false;
}
// Com o mouse preso (arrastando, menu aberto), o que acontece fora das nossas janelas não chega sozinho: pergunta.
static void Sonda()
{
	if (mv.state == 2) {
		if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) return;
		Win *w = mv.h;
		mv = {};
		SDL_PumpEvents();
		Confere(w);
		if (maisTarde) { maisTarde = false; ShowWindow(H(w), w->zoomed ? SW_RESTORE : SW_MAXIMIZE); }
		Manda(w, WM_EXITSIZEMOVE, 0, 0);
		return;
	}
	if (!cap && mv.state != 3) return;
	Win *t = Topo(cap ? cap : mv.h);
	POINT p;
	if (!GetCursorPos(&p)) return;
	if (p.x != ultimo.x || p.y != ultimo.y) entradas.push_back({E_MOVE, t, p.x, p.y});
	const SDL_MouseButtonFlags now = SDL_GetGlobalMouseState(nullptr, nullptr);
	static SDL_MouseButtonFlags was;
	for (int b : {SDL_BUTTON_LEFT, SDL_BUTTON_MIDDLE, SDL_BUTTON_RIGHT}) {
		const int vk = b == SDL_BUTTON_LEFT ? VK_LBUTTON : b == SDL_BUTTON_RIGHT ? VK_RBUTTON : VK_MBUTTON;
		const bool on = now & SDL_BUTTON_MASK(b), before = was & SDL_BUTTON_MASK(b);
		if (ks[vk] && !on) entradas.push_back({E_BUTTON, t, p.x, p.y, b, false});
		else if (!ks[vk] && on && !before && !SDL_GetMouseFocus()) entradas.push_back({E_BUTTON, t, p.x, p.y, b, true, true}); // clique fora do app
	}
	was = now;
}
static bool ProximoDesenho(MSG &m)
{
	struct L { static Win *in(Win *w) { if (!w->shown) return nullptr; if (w->inval && !w->ulw) return w; for (Win *k : w->kids) if (Win *r = in(k)) return r; return nullptr; } };
	for (Win *t : tops) if (t->sw && !t->iconic) if (Win *w = L::in(t)) { m = {H(w), WM_PAINT, 0, 0, (DWORD)SDL_GetTicks(), {0, 0}}; return true; }
	return false;
}
static bool ProximoRelogio(MSG &m, double &wait)
{
	std::lock_guard<std::recursive_mutex> g(mx);
	const double t = Agora();
	Relogio *b = nullptr;
	for (auto &r : relogios) if (!b || r.due < b->due) b = &r;
	wait = b ? b->due - t : 1e9;
	if (!b || b->due > t) return false;
	b->due = t + b->ms;
	m = {H(b->h), WM_TIMER, b->id, 0, (DWORD)SDL_GetTicks(), {0, 0}};
	return true;
}
BOOL GetMessageW(MSG *m, HWND, UINT, UINT)
{
	for (;;) {
		Atende();
		{ std::lock_guard<std::recursive_mutex> g(mx); if (!fila.empty()) { *m = fila.front(); fila.pop_front(); return m->message != WM_QUIT; } }
		if (quit) { quit = false; *m = {nullptr, WM_QUIT, (WPARAM)quitCode, 0, 0, {0, 0}}; return FALSE; }
		Bombeia();
		if (entradas.empty()) Sonda();
		if (ProximaEntrada(*m)) return TRUE;
		{ std::lock_guard<std::recursive_mutex> g(mx); if (!fila.empty() || quit) continue; }
		double wait;
		if (ProximoDesenho(*m)) return TRUE;
		if (ProximoRelogio(*m, wait)) return TRUE;
		if (cap || mv.state) wait = std::min(wait, 10.);
		SDL_WaitEventTimeout(nullptr, wait > 1e8 ? -1 : std::max(1, (int)ceil(wait)));
	}
}
BOOL TranslateMessage(const MSG *m)
{
	if (m->message != WM_KEYDOWN && m->message != WM_SYSKEYDOWN) return FALSE;
	keyTold = m->message == WM_KEYDOWN || !ks[VK_LMENU] || ks[VK_CONTROL];
	if (m->message == WM_SYSKEYDOWN) return TRUE;
	const int vk = (int)m->wParam;
	int c = vk == VK_BACK ? (ks[VK_CONTROL] ? 127 : 8) : vk == VK_RETURN ? 13 : vk == VK_ESCAPE ? 27 : vk == VK_TAB ? 9 : 0;
	if (ks[VK_CONTROL] && !ks[VK_MENU] && vk >= 'A' && vk <= 'Z') c = vk - 64;
	if (c) { std::lock_guard<std::recursive_mutex> g(mx); fila.push_front({m->hwnd, WM_CHAR, (WPARAM)c, m->lParam, m->time, m->pt}); }
	return TRUE;
}
LRESULT DispatchMessageW(const MSG *m) { return Manda(J(m->hwnd), m->message, m->wParam, m->lParam); }
LRESULT CallWindowProcW(WNDPROC f, HWND h, UINT m, WPARAM w, LPARAM l) { return f ? f(h, m, w, l) : 0; }
LRESULT DefWindowProcW(HWND h, UINT m, WPARAM w, LPARAM l)
{
	Win *t = J(h);
	if (!t) return 0;
	const POINT p{(short)LOWORD(l), (short)HIWORD(l)};
	switch (m) {
	case WM_NCCREATE: case WM_NCACTIVATE: return TRUE;
	case WM_PAINT: { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); return 0; }
	case WM_ERASEBKGND:
		if (!t->cls->bg) return 0;
		{ RECT r; GetClientRect(h, &r); FillRect((HDC)w, &r, t->cls->bg); }
		return 1;
	case WM_CLOSE: DestroyWindow(h); return 0;
	case WM_SETTEXT:
		t->text = (LPCWSTR)l;
		if (t->sw) SDL_SetWindowTitle(t->sw, PxU8(t->text.c_str()).c_str());
		return TRUE;
	case WM_GETTEXT: return GetWindowTextW(h, (LPWSTR)l, (int)w);
	case WM_SETICON: { HICON &i = w == ICON_BIG ? t->big : t->low; const LRESULT was = (LRESULT)i; i = (HICON)l; if (w == ICON_BIG) Emblema(t); return was; }
	case WM_SETCURSOR: {
		if (t->up && Manda(t->up, m, w, l)) return TRUE;
		LPCWSTR id = nullptr;
		switch ((short)LOWORD(l)) {
		case HTCLIENT: if (Win *q = J((HWND)w)) if (q->cls->cur) SetCursor(q->cls->cur); return FALSE;
		case HTLEFT: case HTRIGHT: id = IDC_SIZEWE; break;
		case HTTOP: case HTBOTTOM: id = IDC_SIZENS; break;
		case HTTOPLEFT: case HTBOTTOMRIGHT: id = IDC_SIZENWSE; break;
		case HTTOPRIGHT: case HTBOTTOMLEFT: id = IDC_SIZENESW; break;
		default: id = IDC_ARROW;
		}
		SetCursor(LoadCursorW(nullptr, id));
		return TRUE;
	}
	case WM_NCHITTEST: {
		if (t->up || t->style & WS_POPUP || !(t->style & WS_THICKFRAME) || t->zoomed || t->full || t->iconic) return HTCLIENT;
		// A beirada que muda o tamanho fica para dentro: a janela não tem moldura em volta.
		const int e = std::max(3, (int)(DpiDe(t) / 19)), c = e * 3, x = p.x - t->x, y = p.y - t->y;
		const bool L = x < e, R = x >= t->w - e, B = y >= t->h - e, lc = x < c, rc = x >= t->w - c, bc = y >= t->h - c;
		if (B) return lc ? HTBOTTOMLEFT : rc ? HTBOTTOMRIGHT : HTBOTTOM;
		if (L) return bc ? HTBOTTOMLEFT : y < e ? HTTOPLEFT : HTLEFT;
		if (R) return bc ? HTBOTTOMRIGHT : y < e ? HTTOPRIGHT : HTRIGHT;
		return y < e ? HTTOP : HTCLIENT;
	}
	case WM_NCLBUTTONDOWN:
		if (((int)w == HTCAPTION || ((int)w >= HTLEFT && (int)w <= HTBOTTOMRIGHT)) && !t->full && !t->zoomed && ks[VK_LBUTTON]) { mv = {t, (int)w, p, {t->x, t->y, t->x + t->w, t->y + t->h}, 3}; Manda(t, WM_ENTERSIZEMOVE, 0, 0); }
		return 0;
	case WM_NCLBUTTONDBLCLK: if ((int)w == HTCAPTION && t->style & WS_THICKFRAME) ShowWindow(h, t->zoomed ? SW_RESTORE : SW_MAXIMIZE); return 0;
	case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL: return t->up ? Manda(t->up, m, w, l) : 0;
	case WM_RBUTTONUP: { POINT q = p; ClientToScreen(h, &q); Manda(t, WM_CONTEXTMENU, (WPARAM)h, MAKELPARAM(q.x, q.y)); return 0; }
	case WM_CONTEXTMENU: return t->up ? Manda(t->up, m, w, l) : 0;
	case WM_CTLCOLOREDIT: { static HBRUSH white = CreateSolidBrush(0xFFFFFF); return (LRESULT)white; }
	}
	return 0;
}
// ---------- mouse e foco ----------
HWND SetCapture(HWND h)
{
	Win *old = cap;
	cap = J(h);
	if (cap && !old) GetCursorPos(&ultimo);
	if (old && old != cap) Manda(old, WM_CAPTURECHANGED, 0, (LPARAM)h);
	return old ? H(old) : nullptr;
}
HWND GetCapture() { return cap ? H(cap) : nullptr; }
BOOL ReleaseCapture()
{
	Win *old = cap;
	cap = nullptr;
	remouse = true;
	if (old) Manda(old, WM_CAPTURECHANGED, 0, 0);
	return TRUE;
}
BOOL TrackMouseEvent(TRACKMOUSEEVENT *t)
{
	Win *w = J(t->hwndTrack);
	if (!w) return FALSE;
	(t->dwFlags & TME_NONCLIENT ? w->ncLeave : w->leave) = true;
	if (hov != w && !cap) remouse = true;
	return TRUE;
}
BOOL GetCursorPos(POINT *p)
{
#ifdef TEM_X11
	if (Display *d = Xis()) {
		std::lock_guard<std::recursive_mutex> g(xm);
		Window r, c; int x = 0, y = 0, a, b; unsigned m;
		XQueryPointer(d, DefaultRootWindow(d), &r, &c, &x, &y, &a, &b, &m);
		*p = {x, y};
		return TRUE;
	}
#endif
	float x = 0, y = 0;
	SDL_GetGlobalMouseState(&x, &y);
	*p = {Pn(x), Pn(y)};
	return TRUE;
}
BOOL GetCursorInfo(CURSORINFO *o)
{
#if defined TEM_X11 && defined TEM_XFIXES
	Display *d = Xis();
	if (!d) return FALSE;
	std::lock_guard<std::recursive_mutex> g(xm);
	static int has = -1;
	if (has < 0) { int a, b; has = XFixesQueryExtension(d, &a, &b); }
	XFixesCursorImage *c = has ? XFixesGetCursorImage(d) : nullptr;
	if (!c) return FALSE;
	static std::map<unsigned long, Icone *> all;
	Icone *&i = all[c->cursor_serial];
	if (!i) {
		if (all.size() > 300) { for (auto &q : all) if (q.second) std::vector<uint32_t>().swap(q.second->px); all.clear(); XFree(c); return FALSE; } // setinha animada demais: solta os desenhos e recomeça no próximo quadro
		i = new Icone;
		i->w = c->width; i->h = c->height; i->hx = c->xhot; i->hy = c->yhot; i->share = true;
		i->px.resize((size_t)i->w * i->h);
		for (size_t k = 0; k < i->px.size(); k++) {
			const uint32_t v = (uint32_t)c->pixels[k], a = v >> 24;
			i->px[k] = !a ? 0 : a << 24 | std::min(255u, (v >> 16 & 255) * 255 / a) << 16 | std::min(255u, (v >> 8 & 255) * 255 / a) << 8 | std::min(255u, (v & 255) * 255 / a);
		}
	}
	o->flags = CURSOR_SHOWING;
	o->hCursor = (HCURSOR)i;
	o->ptScreenPos = {c->x, c->y};
	XFree(c);
	return TRUE;
#else
	(void)o;
	return FALSE;
#endif
}
HCURSOR LoadCursorW(HINSTANCE, LPCWSTR id)
{
	static std::map<int, Icone *> all;
	Icone *&i = all[(int)(uintptr_t)id];
	if (!i) { i = new Icone; i->std = (int)(uintptr_t)id; i->share = true; }
	return (HCURSOR)i;
}
static Icone *&Setinha() { static Icone *now = (Icone *)LoadCursorW(nullptr, IDC_ARROW); return now; }
HCURSOR GetCursor() { return (HCURSOR)Setinha(); }
HCURSOR SetCursor(HCURSOR c)
{
	Icone *&now = Setinha();
	Icone *i = (Icone *)c, *was = now;
	if (i == now && i && i->c) return c;
	now = i;
	if (!i) { SDL_HideCursor(); return (HCURSOR)was; }
	if (!i->c) {
		if (!i->px.empty()) { if (SDL_Surface *s = Pele(i)) { i->c = SDL_CreateColorCursor(s, i->hx, i->hy); SDL_DestroySurface(s); } }
		else {
			const int k = i->std;
			const wchar_t *q = MAKEINTRESOURCEW(k);
			i->c = SDL_CreateSystemCursor(q == IDC_IBEAM ? SDL_SYSTEM_CURSOR_TEXT : q == IDC_CROSS ? SDL_SYSTEM_CURSOR_CROSSHAIR : q == IDC_SIZENWSE ? SDL_SYSTEM_CURSOR_NWSE_RESIZE : q == IDC_SIZENESW ? SDL_SYSTEM_CURSOR_NESW_RESIZE : q == IDC_SIZEWE ? SDL_SYSTEM_CURSOR_EW_RESIZE : q == IDC_SIZENS ? SDL_SYSTEM_CURSOR_NS_RESIZE : q == IDC_SIZEALL ? SDL_SYSTEM_CURSOR_MOVE : q == IDC_HAND ? SDL_SYSTEM_CURSOR_POINTER : SDL_SYSTEM_CURSOR_DEFAULT);
		}
	}
	if (i->c) SDL_SetCursor(i->c);
	SDL_ShowCursor();
	return (HCURSOR)was;
}
BOOL DestroyCursor(HCURSOR c)
{
	Icone *i = (Icone *)c;
	if (!i || i->share) return FALSE;
	if (i->c) { if (SDL_GetCursor() == i->c) SetCursor(LoadCursorW(nullptr, IDC_ARROW)); SDL_DestroyCursor(i->c); }
	delete i;
	return TRUE;
}
BOOL DestroyIcon(HICON i) { return DestroyCursor(i); }
HWND SetFocus(HWND h)
{
	Win *old = foc, *w = J(h);
	if (w == old) return old ? H(old) : nullptr;
	Win *t = Topo(w), *a = DaVez();
	Foca(w);
	if (t && a && a != t && !t->loose && t->shown && t->sw) SDL_RaiseWindow(t->sw);
	return old ? H(old) : nullptr;
}
HWND GetFocus() { return foc ? H(foc) : nullptr; }
BOOL GetGUIThreadInfo(DWORD, GUITHREADINFO *g)
{
	Win *a = DaVez();
	g->flags = caret.h && caret.on ? 1 : 0;
	g->hwndActive = a ? H(a) : foc ? H(Topo(foc)) : nullptr;
	g->hwndFocus = GetFocus();
	g->hwndCapture = GetCapture();
	g->hwndMenuOwner = nullptr;
	g->hwndMoveSize = mv.h ? H(mv.h) : nullptr;
	g->hwndCaret = caret.h ? H(caret.h) : nullptr;
	g->rcCaret = {caret.x, caret.y, caret.x + caret.w, caret.y + caret.hh};
	return TRUE;
}
BOOL CreateCaret(HWND h, HBITMAP b, int w, int hh)
{
	if (b) { w = ((Bmp *)b)->w; hh = ((Bmp *)b)->h; }
	caret = {J(h), b, 0, 0, w, hh, false};
	return caret.h != nullptr;
}
BOOL ShowCaret(HWND h) { if (!caret.h || (h && caret.h != J(h))) return FALSE; caret.on = true; return TRUE; }
BOOL SetCaretPos(int x, int y)
{
	caret.x = x; caret.y = y;
	Win *t = Topo(caret.h);
	if (t && t->sw) { // onde a janelinha dos acentos e dos ideogramas abre
		const POINT o = Origem(caret.h);
		const SDL_Rect r{Pt(o.x - t->x), Pt(o.y - t->y), std::max(1, Pt(caret.h->w)), std::max(1, Pt(caret.h->h))};
		SDL_SetTextInputArea(t->sw, &r, Pt(x));
	}
	return TRUE;
}
BOOL GetCaretPos(POINT *p) { *p = {caret.x, caret.y}; return TRUE; }
UINT GetCaretBlinkTime() { return 530; }
// ---------- área de transferência ----------
static HGLOBAL colado;
static bool aberta;
static bool AreaPoe(const std::wstring &t) { return SDL_SetClipboardText(PxU8(t.c_str(), (int)t.size()).c_str()); }
static std::wstring AreaPega() { std::wstring t; if (char *s = SDL_GetClipboardText()) { t = PxW(s); SDL_free(s); } return t; }
BOOL OpenClipboard(HWND) { if (aberta || !Minha()) return FALSE; return aberta = true; }
BOOL EmptyClipboard() { return aberta && SDL_ClearClipboardData(); }
BOOL CloseClipboard() { aberta = false; if (colado) GlobalFree(colado); colado = nullptr; return TRUE; }
BOOL IsClipboardFormatAvailable(UINT f) { return f == CF_UNICODETEXT && SDL_HasClipboardText(); }
HANDLE SetClipboardData(UINT f, HANDLE m)
{
	if (f != CF_UNICODETEXT || !aberta || !m) return nullptr;
	const wchar_t *p = (const wchar_t *)GlobalLock(m);
	const bool ok = p && AreaPoe(std::wstring(p, wcsnlen(p, GlobalSize(m) / sizeof(wchar_t))));
	GlobalUnlock(m);
	if (!ok) return nullptr;
	if (colado) GlobalFree(colado);
	return colado = m;
}
HANDLE GetClipboardData(UINT f)
{
	if (f != CF_UNICODETEXT || !aberta || !SDL_HasClipboardText()) return nullptr;
	const std::wstring t = AreaPega();
	if (colado) GlobalFree(colado);
	colado = GlobalAlloc(GMEM_MOVEABLE, (t.size() + 1) * sizeof(wchar_t));
	if (void *p = colado ? GlobalLock(colado) : nullptr) { memcpy(p, t.c_str(), (t.size() + 1) * sizeof(wchar_t)); GlobalUnlock(colado); }
	return colado;
}
BOOL AddClipboardFormatListener(HWND h) { return SetPropW(h, L"\1area", (HANDLE)1); }

// ---------- desenhar ----------
static Dc *DcDe(Win *w) { Dc *d = new Dc; d->kind = 1; d->w = w; if (w->ulw && (w->back->w != w->w || w->back->h != w->h)) d->own = d->b = new Bmp(std::max(1, w->w), std::max(1, w->h)); else d->b = w->back; return d; }
HDC GetDC(HWND h)
{
	if (Win *w = J(h)) return (HDC)DcDe(w);
	if (h) return nullptr;
	Dc *d = new Dc;
	d->kind = 2;
	d->own = d->b = new Bmp(1, 1);
	return (HDC)d;
}
int ReleaseDC(HWND, HDC h)
{
	Dc *d = (Dc *)h;
	if (!d) return 0;
	if (d->kind == 1 && d->w && !d->w->dead && !d->own && Tem(d->mud)) Mostra(d->w, d->mud);
	delete d->own;
	delete d;
	return 1;
}
HDC BeginPaint(HWND h, PAINTSTRUCT *p)
{
	Win *w = J(h);
	*p = {};
	if (!w) return nullptr;
	bool erase;
	{ std::lock_guard<std::recursive_mutex> g(mx); if (w->inval) p->rcPaint = Cruza(w->bad, {0, 0, w->w, w->h}); if (!Tem(p->rcPaint)) p->rcPaint = {}; erase = w->erase; w->inval = false; w->erase = false; w->bad = {}; }
	Dc *d = DcDe(w);
	p->hdc = (HDC)d;
	if (erase) p->fErase = !Manda(w, WM_ERASEBKGND, (WPARAM)d, 0);
	return p->hdc;
}
BOOL EndPaint(HWND h, const PAINTSTRUCT *p)
{
	Dc *d = (Dc *)p->hdc;
	if (d && J(h)) Junta(d->mud, p->rcPaint);
	ReleaseDC(h, p->hdc);
	return TRUE;
}
cairo_surface_t *PxSuperficie(HDC h) { Dc *d = (Dc *)h; return d && d->b ? d->b->s : nullptr; }
static void Mudou(Dc *d, int x, int y, int w, int h) { if (d->kind == 1) Junta(d->mud, Cruza({x, y, x + w, y + h}, {0, 0, d->b->w, d->b->h})); }
void PxSuperficieMudou(HDC h) { Dc *d = (Dc *)h; if (d && Dc::Vivo(d) && d->b) { cairo_surface_flush(d->b->s); Mudou(d, 0, 0, d->b->w, d->b->h); } }
HDC CreateCompatibleDC(HDC) { Dc *d = new Dc; d->b = Vazio(); return (HDC)d; }
BOOL DeleteDC(HDC h) { Dc *d = (Dc *)h; if (!d) return FALSE; delete d->own; delete d; return TRUE; }
HGDIOBJ SelectObject(HDC h, HGDIOBJ o)
{
	Dc *d = (Dc *)h;
	Obj *q = (Obj *)o;
	if (!d || !q) return nullptr;
	if (q->kind == O_BMP) { if (d->kind) return nullptr; Obj *was = d->b; d->b = (Bmp *)q; return was; }
	static Letra *sys = LetraFaz(L"Segoe UI", -12, 400, false);
	if (q->kind == O_LETRA) { Obj *was = d->f ? d->f : sys; d->f = (Letra *)q; return was; }
	return nullptr; // o app não usa pincel nem região escolhidos no DC
}
BOOL DeleteObject(HGDIOBJ o)
{
	Obj *q = (Obj *)o;
	if (!q || q == Vazio()) return FALSE;
	if (q->kind == O_LETRA) { // um campo pode estar usando
		struct L { static bool in(Win *w, Obj *f) { if (w->ed && w->ed->f == f) return true; for (Win *k : w->kids) if (in(k, f)) return true; return false; } };
		static std::vector<Obj *> later;
		later.push_back(q);
		for (size_t i = later.size(); i--;) { bool used = false; for (Win *t : tops) used = used || L::in(t, later[i]); if (!used) { delete later[i]; later.erase(later.begin() + i); } }
		return TRUE;
	}
	delete q;
	return TRUE;
}
int GetObjectW(HGDIOBJ o, int n, void *out)
{
	Obj *q = (Obj *)o;
	if (q && q->kind == O_BMP && n >= (int)sizeof(BITMAP)) { Bmp *b = (Bmp *)q; *(BITMAP *)out = {0, b->w, b->h, b->w * 4, 1, (WORD)b->bpp, b->bpp == 32 ? b->px : nullptr}; return sizeof(BITMAP); }
	if (q && q->kind == O_PINCEL && n >= (int)sizeof(LOGBRUSH)) { *(LOGBRUSH *)out = {0, ((Pincel *)q)->c, 0}; return sizeof(LOGBRUSH); }
	return 0;
}
HBITMAP CreateBitmap(int w, int h, UINT, UINT bits, const void *px)
{
	if (w < 1 || h < 1 || (bits != 1 && bits != 32)) return nullptr;
	Bmp *b = new Bmp(w, h, (int)bits);
	if (px && bits == 32) memcpy(b->px, px, (size_t)w * h * 4);
	if (px && bits == 1) for (int y = 0, pitch = (w + 15) / 16 * 2; y < h; y++) for (int x = 0; x < w; x++) b->px[(size_t)y * w + x] = ((const BYTE *)px)[y * pitch + x / 8] >> (7 - x % 8) & 1 ? 0xFFFFFF : 0;
	return (HBITMAP)(Obj *)b;
}
HBITMAP CreateDIBSection(HDC, const BITMAPINFO *i, UINT, void **bits, HANDLE, DWORD)
{
	const BITMAPINFOHEADER &q = i->bmiHeader;
	if (bits) *bits = nullptr;
	if (q.biWidth < 1 || !q.biHeight || q.biBitCount != 32) return nullptr;
	Bmp *b = new Bmp(q.biWidth, abs(q.biHeight), 32, q.biHeight > 0);
	if (!b->px) { delete b; return nullptr; }
	if (bits) *bits = b->px;
	return (HBITMAP)(Obj *)b;
}
int GetDIBits(HDC, HBITMAP h, UINT from, UINT n, void *out, BITMAPINFO *i, UINT)
{
	Bmp *b = (Bmp *)(Obj *)h;
	if (!b || !i) return 0;
	if (!out) { i->bmiHeader.biWidth = b->w; i->bmiHeader.biHeight = b->h; i->bmiHeader.biPlanes = 1; i->bmiHeader.biBitCount = 32; return b->h; }
	if (i->bmiHeader.biBitCount != 32) return 0;
	const int W = i->bmiHeader.biWidth;
	int done = 0;
	for (UINT k = 0; k < n && (int)(from + k) < b->h; k++, done++) {
		const int src = i->bmiHeader.biHeight < 0 ? (int)(from + k) : b->h - 1 - (int)(from + k);
		memcpy((uint32_t *)out + (size_t)k * W, b->row(src), (size_t)std::min(W, b->w) * 4);
	}
	return done;
}
static bool Fotografa(int x, int y, int w, int h, Bmp *to, int tx, int ty) // a tela, com tudo que está nela
{
#ifdef TEM_X11
	Display *d = Xis();
	if (!d) return false;
	std::lock_guard<std::recursive_mutex> g(xm);
	const RECT r = Cruza({x, y, x + w, y + h}, {0, 0, DisplayWidth(d, DefaultScreen(d)), DisplayHeight(d, DefaultScreen(d))});
	if (!Tem(r)) return false;
	XImage *im = XGetImage(d, DefaultRootWindow(d), r.left, r.top, r.right - r.left, r.bottom - r.top, AllPlanes, ZPixmap);
	if (!im) return false;
	for (int j = 0; j < im->height; j++) for (int i = 0; i < im->width; i++) {
		const int ox = tx + r.left - x + i, oy = ty + r.top - y + j;
		if (ox >= 0 && oy >= 0 && ox < to->w && oy < to->h) to->row(oy)[ox] = im->bits_per_pixel == 32 ? *(uint32_t *)(im->data + (size_t)j * im->bytes_per_line + i * 4) & 0xFFFFFF : (uint32_t)XGetPixel(im, i, j) & 0xFFFFFF;
	}
	XDestroyImage(im);
	return true;
#else
	return false;
#endif
}
BOOL BitBlt(HDC dh, int x, int y, int w, int h, HDC sh, int sx, int sy, DWORD op)
{
	Dc *d = (Dc *)dh, *s = (Dc *)sh;
	if (!d || !s || !d->b || !s->b || op != SRCCOPY || d->kind == 2) return FALSE;
	if (s->kind == 2) { const bool ok = Fotografa(sx, sy, w, h, d->b, x, y); Mudou(d, x, y, w, h); return ok; }
	const int l = std::max({0, -x, -sx}), t = std::max({0, -y, -sy}), r = std::min({w, d->b->w - x, s->b->w - sx}), b = std::min({h, d->b->h - y, s->b->h - sy});
	if (r <= l || b <= t) return TRUE;
	cairo_surface_flush(s->b->s);
	cairo_surface_flush(d->b->s);
	const bool down = d->b == s->b && y > sy; // a mesma imagem: a ordem importa
	for (int k = 0; k < b - t; k++) { const int j = down ? b - 1 - k : t + k; memmove(d->b->row(y + j) + x + l, s->b->row(sy + j) + sx + l, (size_t)(r - l) * 4); }
	cairo_surface_mark_dirty(d->b->s);
	Mudou(d, x + l, y + t, r - l, b - t);
	return TRUE;
}
BOOL AlphaBlend(HDC dh, int x, int y, int w, int h, HDC sh, int sx, int sy, int sw, int shh, BLENDFUNCTION f)
{
	Dc *d = (Dc *)dh, *s = (Dc *)sh;
	if (!d || !s || !d->b || !s->b || d->kind == 2 || s->kind == 2 || w <= 0 || h <= 0 || sw <= 0 || shh <= 0 || sx < 0 || sy < 0 || sx + sw > s->b->w || sy + shh > s->b->h) return FALSE;
	cairo_surface_t *src = s->b->s;
	const bool plain = !(f.AlphaFormat & AC_SRC_ALPHA);
	if (plain) src = cairo_image_surface_create_for_data(cairo_image_surface_get_data(s->b->s), CAIRO_FORMAT_RGB24, s->b->w, s->b->h, cairo_image_surface_get_stride(s->b->s));
	cairo_surface_mark_dirty(s->b->s);
	cairo_surface_mark_dirty(d->b->s);
	cairo_t *c = cairo_create(d->b->s);
	cairo_rectangle(c, x, y, w, h);
	cairo_clip(c);
	cairo_translate(c, x, y);
	cairo_scale(c, w / (double)sw, h / (double)shh);
	cairo_set_source_surface(c, src, -sx, -sy);
	if (w == sw && h == shh) cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_NEAREST);
	if (f.SourceConstantAlpha == 255) cairo_paint(c); else cairo_paint_with_alpha(c, f.SourceConstantAlpha / 255.);
	cairo_destroy(c);
	cairo_surface_flush(d->b->s);
	if (plain) { cairo_surface_finish(src); cairo_surface_destroy(src); }
	Mudou(d, x, y, w, h);
	return TRUE;
}
COLORREF GetPixel(HDC h, int x, int y)
{
	Dc *d = (Dc *)h;
	uint32_t v;
	if (d && d->kind == 2) { if (!Fotografa(x, y, 1, 1, d->b, 0, 0)) return CLR_INVALID; v = d->b->px[0]; }
	else { if (!d || !d->b || x < 0 || y < 0 || x >= d->b->w || y >= d->b->h) return CLR_INVALID; cairo_surface_flush(d->b->s); v = d->b->row(y)[x]; }
	return RGB(v >> 16 & 255, v >> 8 & 255, v & 255);
}
BOOL GdiFlush() { return TRUE; } // o desenho já é na hora
HBRUSH CreateSolidBrush(COLORREF c) { return (HBRUSH)(Obj *)new Pincel(c); }
int FillRect(HDC h, const RECT *r, HBRUSH b)
{
	Dc *d = (Dc *)h;
	Pincel *q = (Pincel *)(Obj *)b;
	if (!d || !d->b || !q || q->kind != O_PINCEL) return 0;
	const RECT c = Cruza(*r, {0, 0, d->b->w, d->b->h});
	const uint32_t v = GetRValue(q->c) << 16 | GetGValue(q->c) << 8 | GetBValue(q->c);
	cairo_surface_flush(d->b->s);
	for (int y = c.top; y < c.bottom; y++) if (c.right > c.left) std::fill(d->b->row(y) + c.left, d->b->row(y) + c.right, v);
	cairo_surface_mark_dirty(d->b->s);
	Mudou(d, c.left, c.top, c.right - c.left, c.bottom - c.top);
	return 1;
}
COLORREF SetTextColor(HDC h, COLORREF c) { Dc *d = (Dc *)h; if (!d) return CLR_INVALID; std::swap(d->tc, c); return c; }
COLORREF SetBkColor(HDC h, COLORREF c) { Dc *d = (Dc *)h; if (!d) return CLR_INVALID; std::swap(d->bc, c); return c; }
HRGN CreateRectRgn(int l, int t, int r, int b)
{
	const cairo_rectangle_int_t q{std::min(l, r), std::min(t, b), abs(r - l), abs(b - t)};
	return (HRGN)(Obj *)new Regiao(cairo_region_create_rectangle(&q));
}
HRGN CreateRoundRectRgn(int l, int t, int r, int b, int w, int h) { return (HRGN)(Obj *)new Regiao(Redondo(l, t, r - 1, b - 1, w, h)); } // como no Windows, a última linha e a última coluna ficam de fora
int CombineRgn(HRGN o, HRGN a, HRGN b, int how)
{
	Regiao *q = (Regiao *)(Obj *)o, *x = (Regiao *)(Obj *)a, *y = (Regiao *)(Obj *)b;
	if (!q || !x || !y || (how != RGN_AND && how != RGN_OR && how != RGN_DIFF)) return 0;
	cairo_region_t *r = cairo_region_copy(x->r);
	if (how == RGN_AND) cairo_region_intersect(r, y->r); else if (how == RGN_OR) cairo_region_union(r, y->r); else cairo_region_subtract(r, y->r);
	cairo_region_destroy(q->r);
	q->r = r;
	const int n = cairo_region_num_rectangles(r);
	return !n ? 1 : n == 1 ? 2 : 3;
}
HFONT CreateFontW(int h, int, int, int, int weight, DWORD it, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCWSTR name) { return (HFONT)(Obj *)LetraFaz(name ? name : L"", h, weight ? weight : 400, it != 0); }
static double Largura(cairo_scaled_font_t *f, const std::wstring &s, std::vector<cairo_glyph_t> *out = nullptr)
{
	const std::string u = PxU8(s.c_str(), (int)s.size());
	cairo_glyph_t *g = nullptr;
	int n = 0;
	if (s.empty() || cairo_scaled_font_text_to_glyphs(f, 0, 0, u.c_str(), (int)u.size(), &g, &n, nullptr, nullptr, nullptr) != CAIRO_STATUS_SUCCESS) return 0;
	cairo_text_extents_t e;
	cairo_scaled_font_glyph_extents(f, g, n, &e);
	if (out) out->assign(g, g + n);
	cairo_glyph_free(g);
	return e.x_advance;
}
BOOL GetTextMetricsW(HDC h, TEXTMETRICW *t)
{
	Dc *d = (Dc *)h;
	*t = {};
	if (!d) return FALSE;
	static Letra *sys = LetraFaz(L"Segoe UI", -12, 400, false);
	Letra *f = d->f ? d->f : sys;
	t->tmAscent = f->asc; t->tmDescent = f->desc; t->tmHeight = f->asc + f->desc;
	t->tmAveCharWidth = (LONG)lround(Largura(f->f, L"x"));
	t->tmMaxCharWidth = (LONG)ceil(f->max);
	t->tmWeight = f->weight;
	return TRUE;
}
DWORD GetGlyphOutlineW(HDC h, UINT c, UINT f, GLYPHMETRICS *m, DWORD, void *, const MAT2 *)
{
	Dc *d = (Dc *)h;
	if (!d || !d->f || f != GGO_METRICS) return GDI_ERROR;
	std::vector<cairo_glyph_t> g;
	Largura(d->f->f, std::wstring(1, (wchar_t)c), &g);
	if (g.empty()) return GDI_ERROR;
	cairo_text_extents_t e;
	cairo_scaled_font_glyph_extents(d->f->f, g.data(), 1, &e);
	m->gmBlackBoxX = (UINT)lround(e.width); m->gmBlackBoxY = (UINT)lround(e.height);
	m->gmptGlyphOrigin = {(LONG)lround(e.x_bearing), (LONG)lround(-e.y_bearing)};
	m->gmCellIncX = (short)lround(e.x_advance); m->gmCellIncY = 0;
	return 0;
}

// ---------- ícones ----------
static HBITMAP Copia(const std::vector<uint32_t> &px, int w, int h, int bits) { Bmp *b = new Bmp(w, h, bits); memcpy(b->px, px.data(), px.size() * 4); return (HBITMAP)(Obj *)b; }
HICON CreateIconIndirect(ICONINFO *i)
{
	Bmp *c = (Bmp *)(Obj *)i->hbmColor, *m = (Bmp *)(Obj *)i->hbmMask;
	if (!c && !m) return nullptr;
	Icone *o = new Icone;
	o->w = (c ? c : m)->w;
	o->h = c ? c->h : m->h / 2;
	o->hx = i->fIcon ? o->w / 2 : (int)i->xHotspot;
	o->hy = i->fIcon ? o->h / 2 : (int)i->yHotspot;
	o->px.resize((size_t)o->w * o->h);
	bool alpha = false;
	for (int y = 0; y < o->h; y++) for (int x = 0; x < o->w; x++) {
		uint32_t &q = o->px[(size_t)y * o->w + x];
		if (c) { q = c->row(y)[x]; alpha = alpha || q >> 24; }
		else { const bool a = m->row(y)[x] & 1, k = m->row(y + o->h)[x] & 1; q = a ? 0 : k ? 0xFFFFFFFF : 0xFF000000; }
	}
	if (c && !alpha) for (int y = 0; y < o->h; y++) for (int x = 0; x < o->w; x++) { uint32_t &q = o->px[(size_t)y * o->w + x]; q = m && y < m->h && x < m->w && m->row(y)[x] & 1 ? 0 : q | 0xFF000000; }
	return (HICON)o;
}
BOOL GetIconInfo(HICON h, ICONINFO *o)
{
	Icone *i = (Icone *)h;
	if (!i || i->px.empty()) return FALSE; // a setinha do sistema só tem desenho quando vem de GetCursorInfo
	std::vector<uint32_t> m(i->px.size());
	for (size_t k = 0; k < m.size(); k++) m[k] = i->px[k] >> 24 ? 0 : 0xFFFFFF;
	*o = {TRUE, (DWORD)i->hx, (DWORD)i->hy, Copia(m, i->w, i->h, 1), Copia(i->px, i->w, i->h, 32)};
	return TRUE;
}
HANDLE LoadImageW(HINSTANCE, LPCWSTR id, UINT type, int w, int h, UINT)
{
	static std::map<std::tuple<int, int, int>, Icone *> all;
	if (type != IMAGE_ICON || (uintptr_t)id >> 16) return nullptr;
	if (w < 1) w = GetSystemMetrics(SM_CXICON);
	if (h < 1) h = w;
	Icone *&o = all[{(int)(uintptr_t)id, w, h}];
	if (o) return o;
	size_t n = 0;
	const BYTE *b = (const BYTE *)PxRecurso((int)(uintptr_t)id, n);
	if (!b || n < 6 || b[2] != 1) return nullptr;
	auto u16 = [&](size_t a) { return (int)(b[a] | b[a + 1] << 8); };
	auto u32 = [&](size_t a) { return (uint32_t)(b[a] | b[a + 1] << 8 | b[a + 2] << 16) | (uint32_t)b[a + 3] << 24; };
	// O menor que cobre o pedido; sem ele, o maior que houver.
	std::vector<std::pair<int, size_t>> v;
	for (int i = 0, c = u16(4); i < c && 6 + 16 * (size_t)(i + 1) <= n; i++) { const size_t e = 6 + 16 * (size_t)i; const int s = b[e] ? b[e] : 256; v.push_back({s >= w ? s : 100000 - s, e}); }
	std::sort(v.begin(), v.end());
	for (auto &q : v) {
		const size_t len = u32(q.second + 8), at = u32(q.second + 12);
		if (at > n || len > n - at || len < 40) continue;
		std::vector<uint32_t> px; // cor já multiplicada
		int pw = 0, ph = 0, turn;
		if (b[at] == 0x89 && b[at + 1] == 'P') { if (!PxImagemMem(b + at, len, px, pw, ph, turn)) continue; }
		else {
			pw = (int)u32(at + 4); ph = (int)u32(at + 8) / 2;
			const size_t d = at + u32(at);
			if (u16(at + 14) != 32 || pw < 1 || ph < 1 || pw > 1024 || ph > 1024 || d > n || (size_t)pw * ph * 4 > n - d) continue;
			px.resize((size_t)pw * ph);
			for (int y = 0; y < ph; y++) for (int x = 0; x < pw; x++) { const uint32_t c = u32(d + ((size_t)(ph - 1 - y) * pw + x) * 4), a = c >> 24; px[(size_t)y * pw + x] = Vezes(c | 0xFF000000, a); }
		}
		Bmp out(w, h);
		cairo_surface_t *s = cairo_image_surface_create_for_data((unsigned char *)px.data(), CAIRO_FORMAT_ARGB32, pw, ph, pw * 4);
		cairo_t *c = cairo_create(out.s);
		cairo_scale(c, w / (double)pw, h / (double)ph);
		cairo_set_source_surface(c, s, 0, 0);
		cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_GOOD);
		cairo_paint(c);
		cairo_destroy(c);
		cairo_surface_destroy(s);
		o = new Icone;
		o->w = w; o->h = h; o->share = true;
		o->px.assign(out.px, out.px + (size_t)w * h);
		for (uint32_t &p : o->px) { const uint32_t a = p >> 24; p = !a ? 0 : a << 24 | std::min(255u, (p >> 16 & 255) * 255 / a) << 16 | std::min(255u, (p >> 8 & 255) * 255 / a) << 8 | std::min(255u, (p & 255) * 255 / a); }
		return o;
	}
	return nullptr;
}
HICON LoadIconW(HINSTANCE in, LPCWSTR id) { return (HICON)LoadImageW(in, id, IMAGE_ICON, 0, 0, LR_SHARED); }

// ---------- campo de texto ----------
static std::wstring Visto(Win *w) { return w->style & ES_PASSWORD ? std::wstring(w->text.size(), L'\u2022') : w->text; }
static std::vector<double> Passos(Win *w, std::vector<cairo_glyph_t> *g = nullptr) // onde cada letra começa, e no fim a largura toda
{
	std::vector<cairo_glyph_t> k;
	const std::wstring t = Visto(w);
	const double all = Largura(w->ed->f->f, t, &k);
	std::vector<double> v(t.size() + 1, all);
	for (size_t i = 0; i < k.size() && i < t.size(); i++) v[i] = k[i].x;
	if (g) *g = k;
	return v;
}
static void Segue(Win *w) // o cursor sempre à vista
{
	Escrita &e = *w->ed;
	const std::vector<double> v = Passos(w);
	const double room = std::max(1, w->w - e.ml - e.mr - 1), at = v[e.c];
	if (at - e.x > room) e.x = at - room;
	if (at < e.x) e.x = std::max(0., at - room / 4);
	e.x = std::max(0., std::min(e.x, v.back() - room));
	if (caret.h == w) SetCaretPos((int)lround(e.ml + at - e.x), 0);
	InvalidateRect(H(w), nullptr, FALSE);
}
static int Letra_(Win *w, int x) // a letra mais perto desse ponto
{
	const std::vector<double> v = Passos(w);
	const double at = x - w->ed->ml + w->ed->x;
	size_t i = 0;
	while (i + 1 < v.size() && (v[i] + v[i + 1]) / 2 < at) i++;
	return (int)i;
}
static bool Miolo(wchar_t c) { return iswalnum(c) || c == L'_'; }
static int Palavra(const std::wstring &t, int i, int d)
{
	const int n = (int)t.size();
	if (d < 0) { while (i > 0 && iswspace(t[i - 1])) i--; if (i > 0) { const bool k = Miolo(t[i - 1]); while (i > 0 && !iswspace(t[i - 1]) && Miolo(t[i - 1]) == k) i--; } }
	else { if (i < n && !iswspace(t[i])) { const bool k = Miolo(t[i]); while (i < n && !iswspace(t[i]) && Miolo(t[i]) == k) i++; } while (i < n && iswspace(t[i])) i++; }
	return i;
}
static void Avisa(Win *w, int what) { if (w->up) Manda(w->up, WM_COMMAND, (WPARAM)(DWORD)MAKELONG(w->id, what), (LPARAM)H(w)); }
static void Troca(Win *w, const std::wstring &put, bool typed = false) // no lugar do que está escolhido
{
	Escrita &e = *w->ed;
	std::wstring in;
	for (wchar_t c : put) { if (c == L'\r' || c == L'\n') break; if (c >= 32 && c != 127 && (!(w->style & ES_NUMBER) || (c >= L'0' && c <= L'9'))) in += c == L'\t' ? L' ' : c; }
	const int a = std::min(e.a, e.c), b = std::max(e.a, e.c);
	if (a == b && in.empty()) return;
	if (!typed || !e.typed || a != b) { e.undo = w->text; e.ua = e.a; e.uc = e.c; } // digitar seguido desfaz de uma vez
	e.can = true;
	e.typed = typed;
	w->text.replace(a, b - a, in);
	e.a = e.c = a + (int)in.size();
	Segue(w);
	Avisa(w, EN_CHANGE);
}
static void Pinta(Win *w, Dc *d)
{
	Escrita &e = *w->ed;
	HBRUSH br = (HBRUSH)Manda(w->up ? w->up : w, WM_CTLCOLOREDIT, (WPARAM)d, (LPARAM)H(w));
	const RECT all{0, 0, w->w, w->h};
	if (br) FillRect((HDC)d, &all, br);
	std::vector<cairo_glyph_t> g;
	const std::vector<double> v = Passos(w, &g);
	const double x0 = e.ml - e.x;
	for (auto &q : g) { q.x += x0; q.y = e.f->asc; }
	cairo_surface_mark_dirty(d->b->s);
	cairo_t *c = cairo_create(d->b->s);
	cairo_rectangle(c, e.ml, 0, std::max(0, w->w - e.ml - e.mr), w->h);
	cairo_clip(c);
	cairo_set_scaled_font(c, e.f->f);
	auto ink = [&](COLORREF q) { cairo_set_source_rgb(c, GetRValue(q) / 255., GetGValue(q) / 255., GetBValue(q) / 255.); };
	ink(d->tc);
	cairo_show_glyphs(c, g.data(), (int)g.size());
	const int a = std::min(e.a, e.c), b = std::max(e.a, e.c);
	if (a != b && foc == w) {
		cairo_rectangle(c, x0 + v[a], 0, v[b] - v[a], w->h);
		cairo_clip(c);
		ink(RGB(0, 120, 215));
		cairo_paint(c);
		ink(0xFFFFFF);
		cairo_show_glyphs(c, g.data(), (int)g.size());
	}
	cairo_destroy(c);
	if (caret.h == w && caret.on && !caret.b) { const RECT r{caret.x, 0, caret.x + std::max(1, caret.w), w->h}; HBRUSH q = CreateSolidBrush(d->tc); FillRect((HDC)d, &r, q); DeleteObject(q); }
	cairo_surface_flush(d->b->s);
	Mudou(d, 0, 0, w->w, w->h);
}
static LRESULT EscritaProc(HWND h, UINT m, WPARAM wp, LPARAM l)
{
	Win *w = J(h);
	if (!w || !w->ed) return DefWindowProcW(h, m, wp, l);
	Escrita &e = *w->ed;
	const int n = (int)w->text.size();
	const bool shift = GetKeyState(VK_SHIFT) < 0, ctrl = GetKeyState(VK_CONTROL) < 0;
	auto go = [&](int to, bool keep) { e.c = std::max(0, std::min(n, to)); if (!keep) e.a = e.c; e.typed = false; Segue(w); };
	auto copy = [&] { return e.a != e.c && !(w->style & ES_PASSWORD) && AreaPoe(w->text.substr(std::min(e.a, e.c), abs(e.a - e.c))); }; // senha não sai do campo
	switch (m) {
	case WM_PAINT: { PAINTSTRUCT ps; Dc *d = (Dc *)BeginPaint(h, &ps); Pinta(w, d); EndPaint(h, &ps); return 0; }
	case WM_PRINTCLIENT: if (!wp || !((Dc *)wp)->b) return 0; Pinta(w, (Dc *)wp); return 0;
	case WM_ERASEBKGND: return 1;
	case WM_SETFONT: if (wp) e.f = (Letra *)(Obj *)wp; if (l) InvalidateRect(h, nullptr, TRUE); Segue(w); return 0;
	case WM_SIZE: Segue(w); return 0;
	case WM_SETTEXT: w->text = l ? (LPCWSTR)l : L""; e.a = e.c = 0; e.x = 0; e.can = e.typed = false; Segue(w); Avisa(w, EN_CHANGE); return TRUE;
	case WM_SETFOCUS: CreateCaret(h, nullptr, 1, w->h); ShowCaret(h); Segue(w); Avisa(w, EN_SETFOCUS); return 0;
	case WM_KILLFOCUS: if (caret.h == w) caret = {}; e.typed = false; InvalidateRect(h, nullptr, FALSE); Avisa(w, EN_KILLFOCUS); return 0;
	case EM_GETSEL: { const DWORD a = std::min(e.a, e.c), b = std::max(e.a, e.c); if (wp) *(DWORD *)wp = a; if (l) *(DWORD *)l = b; return MAKELONG(a, b); }
	case EM_SETSEL:
		if ((int)wp == -1) e.a = e.c;
		else { e.a = std::max(0, std::min(n, (int)wp)); e.c = (int)l < 0 ? n : std::min(n, (int)l); }
		e.typed = false;
		Segue(w);
		return 0;
	case EM_REPLACESEL: Troca(w, (LPCWSTR)l); if (!wp && w->ed) w->ed->can = false; return 0;
	case EM_SETMARGINS: if (wp & EC_LEFTMARGIN) e.ml = LOWORD(l); if (wp & EC_RIGHTMARGIN) e.mr = HIWORD(l); Segue(w); return 0;
	case EM_CANUNDO: return e.can;
	case EM_UNDO: case WM_UNDO: {
		if (!e.can) return FALSE;
		std::swap(e.undo, w->text); // desfazer de novo refaz
		std::swap(e.ua, e.a); std::swap(e.uc, e.c);
		e.a = std::min(e.a, (int)w->text.size()); e.c = std::min(e.c, (int)w->text.size());
		e.typed = false;
		Segue(w);
		Avisa(w, EN_CHANGE);
		return TRUE;
	}
	case WM_COPY: copy(); return 0;
	case WM_CUT: if (copy()) Troca(w, L""); return 0;
	case WM_CLEAR: Troca(w, L""); return 0;
	case WM_PASTE: { const std::wstring t = AreaPega(); if (!t.empty()) Troca(w, t); return 0; }
	case WM_KEYDOWN:
		switch (wp) {
		case VK_LEFT: go(!shift && !ctrl && e.a != e.c ? std::min(e.a, e.c) : ctrl ? Palavra(w->text, e.c, -1) : e.c - 1, shift); break;
		case VK_RIGHT: go(!shift && !ctrl && e.a != e.c ? std::max(e.a, e.c) : ctrl ? Palavra(w->text, e.c, 1) : e.c + 1, shift); break;
		case VK_HOME: case VK_UP: if (wp == VK_HOME || !shift) go(wp == VK_HOME ? 0 : e.c - 1, shift); break;
		case VK_END: case VK_DOWN: if (wp == VK_END || !shift) go(wp == VK_END ? n : e.c + 1, shift); break;
		case VK_DELETE:
			if (shift && e.a != e.c) { SendMessageW(h, WM_CUT, 0, 0); break; }
			if (e.a == e.c) { e.c = ctrl ? Palavra(w->text, e.a, 1) : std::min(n, e.a + 1); }
			Troca(w, L"");
			break;
		case VK_INSERT: if (shift) SendMessageW(h, WM_PASTE, 0, 0); else if (ctrl) SendMessageW(h, WM_COPY, 0, 0); break;
		}
		return 0;
	case WM_CHAR:
		switch (wp) {
		case 1: SendMessageW(h, EM_SETSEL, 0, -1); return 0;
		case 3: SendMessageW(h, WM_COPY, 0, 0); return 0;
		case 22: SendMessageW(h, WM_PASTE, 0, 0); return 0;
		case 24: SendMessageW(h, WM_CUT, 0, 0); return 0;
		case 26: SendMessageW(h, EM_UNDO, 0, 0); return 0;
		case 8: case 127: if (e.a == e.c) e.c = wp == 127 ? Palavra(w->text, e.a, -1) : std::max(0, e.a - 1); Troca(w, L""); return 0;
		}
		if (wp >= 32) Troca(w, std::wstring(1, (wchar_t)wp), true);
		return 0;
	case WM_LBUTTONDOWN:
		SetFocus(h);
		if (w->dead) return 0;
		SetCapture(h);
		e.drag = true;
		go(Letra_(w, (short)LOWORD(l)), wp & MK_SHIFT);
		return 0;
	case WM_MOUSEMOVE: if (e.drag && wp & MK_LBUTTON) go(Letra_(w, (short)LOWORD(l)), true); return 0;
	case WM_LBUTTONUP: if (e.drag) { e.drag = false; ReleaseCapture(); } return 0;
	case WM_CAPTURECHANGED: e.drag = false; return 0;
	case WM_LBUTTONDBLCLK: {
		const int i = Letra_(w, (short)LOWORD(l));
		if (w->style & ES_PASSWORD) { e.a = 0; e.c = n; }
		else { e.a = Palavra(w->text, std::min(n, i + 1), -1); if (e.a > i) e.a = i; e.c = e.a; while (e.c < n && Miolo(w->text[e.c]) == Miolo(w->text[e.a]) && !iswspace(w->text[e.c])) e.c++; }
		Segue(w);
		return 0;
	}
	}
	return DefWindowProcW(h, m, wp, l);
}

// ---------- escolher arquivo ----------
static bool Volta() // uma volta das mensagens, para o app continuar vivo enquanto a pessoa escolhe; false: pediram o fim
{
	MSG m;
	if (!GetMessageW(&m, nullptr, 0, 0)) { PostQuitMessage((int)m.wParam); return false; }
	TranslateMessage(&m);
	DispatchMessageW(&m);
	return true;
}
std::wstring PxEscolhe(HWND h, bool folder, const wchar_t *what, const wchar_t *ext)
{
	struct Q { std::mutex m; bool done = false, bad = false; std::string got, name, why; std::vector<std::string> ext; std::vector<SDL_DialogFileFilter> f; };
	auto *q = new std::shared_ptr<Q>(std::make_shared<Q>()); // a resposta pode chegar depois de o app desistir
	std::shared_ptr<Q> s = *q;
	Win *w = Topo(J(h));
	std::string all;
	for (const wchar_t *p = ext ? ext : L""; *p; p++) if (*p != L'*' && *p != L'.' && *p != L' ') all += (char)*p;
	s->name = PxU8(what ? what : L"");
	s->ext.push_back(all);
	if (!all.empty()) s->f.push_back({s->name.c_str(), s->ext[0].c_str()});
	auto cb = [](void *u, const char *const *list, int) {
		auto *q = (std::shared_ptr<Q> *)u;
		{ std::lock_guard<std::mutex> g((*q)->m); (*q)->done = true; if (!list) { (*q)->bad = true; (*q)->why = SDL_GetError(); } else if (*list) (*q)->got = *list; }
		delete q;
		SDL_Event e{};
		e.type = SDL_EVENT_USER;
		SDL_PushEvent(&e);
	};
	if (folder) SDL_ShowOpenFolderDialog(cb, q, w ? w->sw : nullptr, nullptr, false);
	else SDL_ShowOpenFileDialog(cb, q, w ? w->sw : nullptr, s->f.data(), (int)s->f.size(), nullptr, false);
	const UINT_PTR tick = 0xE5C0;
	if (w) SetTimer(H(w), tick, 50, nullptr); // garante uma volta de tempos em tempos
	for (;;) {
		{ std::lock_guard<std::mutex> g(s->m); if (s->done) break; }
		if (!Volta()) break;
	}
	if (w) KillTimer(H(w), tick);
	if (s->bad) { fprintf(stderr, "Belero Stream: %s\n", s->why.c_str()); MessageBoxW(h, PxTr(L"Não deu para abrir a escolha de arquivos. Instale o zenity ou o portal do seu sistema (xdg-desktop-portal).").c_str(), L"Belero Stream", MB_ICONERROR); }
	return s->got.empty() ? L"" : PxCaminhoW(s->got);
}

// ---------- escolher cor ----------
static struct { double h, s, v; int drag; bool done, ok; Letra *f; } cor;
static uint32_t Hsv(double h, double s, double v)
{
	auto k = [&](double n) { const double q = fmod(n + h * 6, 6); return (uint32_t)lround(255 * (v - v * s * std::max(0., std::min({q, 4 - q, 1.})))); };
	return 0xFF000000 | k(5) << 16 | k(3) << 8 | k(1);
}
static LRESULT CorProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	const float z = GetDpiForWindow(h) / 96.f;
	auto R = [&](float x, float y, float cx, float cy) { return RECT{(LONG)(x * z), (LONG)(y * z), (LONG)((x + cx) * z), (LONG)((y + cy) * z)}; };
	const RECT sq = R(16, 48, 240, 180), hue = R(272, 48, 24, 180), show = R(16, 244, 60, 36), no = R(92, 244, 92, 36), yes = R(192, 244, 104, 36);
	const POINT p{(short)LOWORD(l), (short)HIWORD(l)};
	auto pull = [&] {
		if (cor.drag == 1) { cor.s = std::max(0., std::min(1., (p.x - sq.left) / (double)(sq.right - sq.left))); cor.v = 1 - std::max(0., std::min(1., (p.y - sq.top) / (double)(sq.bottom - sq.top))); }
		if (cor.drag == 2) cor.h = std::max(0., std::min(.9999, (p.y - hue.top) / (double)(hue.bottom - hue.top)));
		InvalidateRect(h, nullptr, FALSE);
	};
	switch (m) {
	case WM_ERASEBKGND: return 1;
	case WM_CLOSE: cor.done = true; return 0;
	case WM_KEYDOWN: if (w == VK_ESCAPE || w == VK_RETURN) { cor.done = true; cor.ok = w == VK_RETURN; } return 0;
	case WM_LBUTTONDOWN:
		cor.drag = PtInRect(&sq, p) ? 1 : PtInRect(&hue, p) ? 2 : 0;
		if (cor.drag) { SetCapture(h); pull(); }
		if (PtInRect(&no, p)) cor.done = true;
		if (PtInRect(&yes, p)) cor.done = cor.ok = true;
		return 0;
	case WM_MOUSEMOVE: if (cor.drag) pull(); return 0;
	case WM_LBUTTONUP: if (cor.drag) { cor.drag = 0; ReleaseCapture(); } return 0;
	case WM_PAINT: {
		PAINTSTRUCT ps;
		Dc *d = (Dc *)BeginPaint(h, &ps);
		auto box = [&](const RECT &r, uint32_t c) { HBRUSH b = CreateSolidBrush(RGB(c >> 16 & 255, c >> 8 & 255, c & 255)); FillRect((HDC)d, &r, b); DeleteObject(b); };
		RECT all;
		GetClientRect(h, &all);
		box(all, 0x3A3F4A);
		box({1, 1, all.right - 1, all.bottom - 1}, 0x1B1E24);
		for (int y = sq.top; y < sq.bottom; y++) for (int x = sq.left; x < sq.right; x++) d->b->row(y)[x] = Hsv(cor.h, (x - sq.left) / (double)(sq.right - sq.left - 1), 1 - (y - sq.top) / (double)(sq.bottom - sq.top - 1));
		for (int y = hue.top; y < hue.bottom; y++) std::fill(d->b->row(y) + hue.left, d->b->row(y) + hue.right, Hsv((y - hue.top) / (double)(hue.bottom - hue.top), 1, 1));
		box(show, Hsv(cor.h, cor.s, cor.v));
		box(no, 0x2B3039);
		box(yes, 0xE8EAEE);
		const int hy = hue.top + (int)(cor.h * (hue.bottom - hue.top));
		box({hue.left - 3, hy - 1, hue.right + 3, hy + 2}, 0xFFFFFF);
		cairo_surface_mark_dirty(d->b->s);
		cairo_t *c = cairo_create(d->b->s);
		cairo_arc(c, sq.left + cor.s * (sq.right - sq.left), sq.top + (1 - cor.v) * (sq.bottom - sq.top), 6 * z, 0, 6.2832);
		cairo_set_source_rgb(c, 0, 0, 0); cairo_set_line_width(c, 4 * z); cairo_stroke_preserve(c);
		cairo_set_source_rgb(c, 1, 1, 1); cairo_set_line_width(c, 2 * z); cairo_stroke(c);
		auto say = [&](const wchar_t *t, const RECT &r, double ink, bool mid) {
			const std::wstring s = PxTr(t);
			std::vector<cairo_glyph_t> g;
			const double tw = Largura(cor.f->f, s, &g), x = mid ? (r.left + r.right - tw) / 2 : r.left, y = (r.top + r.bottom + cor.f->asc - cor.f->desc) / 2;
			for (auto &q : g) { q.x += x; q.y = y; }
			cairo_set_scaled_font(c, cor.f->f);
			cairo_set_source_rgb(c, ink, ink, ink);
			cairo_show_glyphs(c, g.data(), (int)g.size());
		};
		say(L"Escolha a cor", R(16, 8, 280, 32), .93, false);
		say(L"Cancelar", no, .93, true);
		say(L"Usar esta cor", yes, .08, true);
		cairo_destroy(c);
		EndPaint(h, &ps);
		return 0;
	}
	}
	return DefWindowProcW(h, m, w, l);
}
BOOL ChooseColorW(CHOOSECOLORW *o)
{
	Win *own = Topo(J(o->hwndOwner));
	WNDCLASSEXW c{sizeof c};
	c.lpfnWndProc = CorProc;
	c.lpszClassName = L"PxCor";
	c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	RegisterClassExW(&c);
	const float z = own ? GetDpiForWindow(H(own)) / 96.f : 1;
	const int W = (int)(312 * z), H_ = (int)(296 * z);
	RECT r{0, 0, 0, 0};
	if (own) GetWindowRect(H(own), &r);
	const double R = GetRValue(o->rgbResult) / 255., G = GetGValue(o->rgbResult) / 255., B = GetBValue(o->rgbResult) / 255., hi = std::max({R, G, B}), d = hi - std::min({R, G, B});
	cor = {};
	cor.v = hi;
	cor.s = hi > 0 ? d / hi : 0;
	cor.h = d <= 0 ? 0 : fmod((hi == R ? (G - B) / d : hi == G ? 2 + (B - R) / d : 4 + (R - G) / d) + 6, 6) / 6;
	cor.f = LetraFaz(L"Segoe UI", -(int)(14 * z), 600, false);
	const HWND h = CreateWindowExW(WS_EX_TOOLWINDOW, L"PxCor", PxTr(L"Escolha a cor").c_str(), WS_POPUP, (r.left + r.right - W) / 2, (r.top + r.bottom - H_) / 2, W, H_, own ? H(own) : nullptr, nullptr, nullptr, nullptr);
	if (!h) { delete cor.f; return FALSE; }
	Win *was = modal;
	const HWND f = GetFocus();
	modal = J(h);
	ShowWindow(h, SW_SHOW);
	SetFocus(h);
	while (!cor.done && J(h) && Volta()) {}
	modal = was;
	DestroyWindow(h);
	delete cor.f;
	if (J(f)) { SetForegroundWindow(H(Topo(J(f)))); SetFocus(f); }
	if (!cor.ok) return FALSE;
	const uint32_t v = Hsv(cor.h, cor.s, cor.v);
	o->rgbResult = RGB(v >> 16 & 255, v >> 8 & 255, v & 255);
	return TRUE;
}

// ---------- aviso com um botão ----------
// Janela nossa: a do SDL para o programa inteiro enquanto está aberta e escreve com uma letra de terminal.
static struct { std::vector<std::wstring> l; Letra *f, *b; bool done; } aviso;
static LRESULT AvisoProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	const float z = GetDpiForWindow(h) / 96.f;
	RECT all;
	GetClientRect(h, &all);
	const RECT ok{all.right - (LONG)(112 * z), all.bottom - (LONG)(52 * z), all.right - (LONG)(16 * z), all.bottom - (LONG)(16 * z)};
	const POINT p{(short)LOWORD(l), (short)HIWORD(l)};
	switch (m) {
	case WM_ERASEBKGND: return 1;
	case WM_CLOSE: aviso.done = true; return 0;
	case WM_KEYDOWN: if (w == VK_ESCAPE || w == VK_RETURN || w == VK_SPACE) aviso.done = true; return 0;
	case WM_LBUTTONUP: if (PtInRect(&ok, p)) aviso.done = true; return 0;
	case WM_PAINT: {
		PAINTSTRUCT ps;
		Dc *d = (Dc *)BeginPaint(h, &ps);
		auto box = [&](const RECT &r, COLORREF c) { HBRUSH b = CreateSolidBrush(c); FillRect((HDC)d, &r, b); DeleteObject(b); };
		box(all, RGB(58, 63, 74));
		box({1, 1, all.right - 1, all.bottom - 1}, RGB(27, 30, 36));
		box(ok, RGB(232, 234, 238));
		cairo_surface_mark_dirty(d->b->s);
		cairo_t *c = cairo_create(d->b->s);
		auto say = [&](const std::wstring &s, Letra *f, double x, double y, double ink) {
			std::vector<cairo_glyph_t> g;
			const double tw = Largura(f->f, s, &g);
			if (x < 0) x = (ok.left + ok.right - tw) / 2;
			for (auto &q : g) { q.x += x; q.y = y; }
			cairo_set_scaled_font(c, f->f);
			cairo_set_source_rgb(c, ink, ink, ink);
			cairo_show_glyphs(c, g.data(), (int)g.size());
		};
		double y = 20 * z;
		for (size_t i = 0; i < aviso.l.size(); i++) { Letra *f = i ? aviso.f : aviso.b; say(aviso.l[i], f, 20 * z, y + f->asc, i ? .8 : .95); y += f->asc + f->desc + (i ? 3 : 10) * z; }
		say(L"OK", aviso.b, -1, (ok.top + ok.bottom + aviso.b->asc - aviso.b->desc) / 2., .08);
		cairo_destroy(c);
		EndPaint(h, &ps);
		return 0;
	}
	}
	return DefWindowProcW(h, m, w, l);
}
int MessageBoxW(HWND o, LPCWSTR text, LPCWSTR title, UINT)
{
	const std::wstring t = text ? text : L"", name = title ? title : L"Belero Stream";
	fprintf(stderr, "%s: %s\n", PxU8(name.c_str()).c_str(), PxU8(t.c_str()).c_str()); // se a janela não abrir, ao menos fica no terminal
	if (!Liga() || !Minha() || aviso.b) return 0;
	Win *own = Topo(J(o));
	RECT r{};
	if (own && own->shown) GetWindowRect(H(own), &r);
	else { MONITORINFO mi{sizeof mi}; if (GetMonitorInfoW(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY), &mi)) r = mi.rcWork; }
	const float z = own ? GetDpiForWindow(H(own)) / 96.f : dens * std::max(1.f, Mons().empty() ? 1.f : Mons()[0].scale);
	aviso.f = LetraFaz(L"Segoe UI", -(int)(14 * z), 400, false);
	aviso.b = LetraFaz(L"Segoe UI", -(int)(15 * z), 600, false);
	aviso.l = {name};
	aviso.done = false;
	std::wstring line;
	for (size_t i = 0; i <= t.size();) { // quebra nos espaços
		size_t e = t.find_first_of(L" \n", i);
		if (e == std::wstring::npos) e = t.size();
		const std::wstring word = t.substr(i, e - i), more = line.empty() ? word : line + L" " + word;
		if (!line.empty() && Largura(aviso.f->f, more) > 380 * z) { aviso.l.push_back(line); line = word; } else line = more;
		if (e == t.size() || t[e] == L'\n') { aviso.l.push_back(line); line.clear(); }
		i = e + 1;
	}
	const int W = (int)(420 * z), H_ = (int)(20 * z + aviso.b->asc + aviso.b->desc + 10 * z + (aviso.l.size() - 1) * (aviso.f->asc + aviso.f->desc + 3 * z) + 68 * z);
	WNDCLASSEXW c{sizeof c};
	c.lpfnWndProc = AvisoProc;
	c.lpszClassName = L"PxAviso";
	c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	RegisterClassExW(&c);
	const HWND h = CreateWindowExW(WS_EX_TOOLWINDOW, L"PxAviso", name.c_str(), WS_POPUP, (r.left + r.right - W) / 2, (r.top + r.bottom - H_) / 2, W, H_, own ? H(own) : nullptr, nullptr, nullptr, nullptr);
	if (h) {
		Win *was = modal;
		const HWND f = GetFocus();
		if (cap) ReleaseCapture();
		modal = J(h);
		ShowWindow(h, SW_SHOW);
		SetFocus(h);
		while (!aviso.done && J(h) && Volta()) {}
		modal = was;
		DestroyWindow(h);
		if (J(f)) { SetForegroundWindow(H(Topo(J(f)))); SetFocus(f); }
	}
	delete aviso.f;
	delete aviso.b;
	aviso.f = aviso.b = nullptr;
	return h ? 1 : 0;
}

// ---------- ícone do lado do relógio e faixa da tela ----------
static SDL_Tray *bandeja;
static HWND trayW;
static UINT trayM;
static bool Recado(const std::string &title, const std::string &text) // o aviso do sistema, sem passar por shell
{
	const char *a[] = {"notify-send", "-a", "Belero Stream", "--", title.c_str(), text.c_str(), nullptr};
	pid_t p;
	if (posix_spawnp(&p, a[0], nullptr, nullptr, (char *const *)a, environ)) return false;
	std::thread([p] { int s; waitpid(p, &s, 0); }).detach();
	return true;
}
BOOL Shell_NotifyIconW(DWORD what, NOTIFYICONDATAW *d)
{
	if (what == NIM_DELETE) { if (!bandeja) return FALSE; SDL_DestroyTray(bandeja); bandeja = nullptr; return TRUE; }
	if (!Liga()) return FALSE;
	const Icone *i = d->uFlags & NIF_ICON ? (Icone *)d->hIcon : nullptr;
	SDL_Surface *s = i && !i->px.empty() ? Pele(i) : nullptr;
	const std::string tip = d->uFlags & NIF_TIP ? PxU8(d->szTip) : "Belero Stream";
	if (what == NIM_ADD && !bandeja) {
		trayW = d->hWnd;
		trayM = d->uCallbackMessage;
		bandeja = SDL_CreateTray(s, tip.c_str());
		SDL_TrayMenu *m = bandeja ? SDL_CreateTrayMenu(bandeja) : nullptr;
		// Aqui o ícone só abre uma lista; o clique simples do Windows vira a primeira linha.
		if (m) {
			if (SDL_TrayEntry *e = SDL_InsertTrayEntryAt(m, -1, PxU8(PxTr(L"Abrir o Belero Stream").c_str()).c_str(), SDL_TRAYENTRY_BUTTON)) SDL_SetTrayEntryCallback(e, [](void *, SDL_TrayEntry *) { PostMessageW(trayW, trayM, 0, WM_LBUTTONUP); }, nullptr);
			if (SDL_TrayEntry *e = SDL_InsertTrayEntryAt(m, -1, PxU8(PxTr(L"Mais opções").c_str()).c_str(), SDL_TRAYENTRY_BUTTON)) SDL_SetTrayEntryCallback(e, [](void *, SDL_TrayEntry *) { PostMessageW(trayW, trayM, 0, WM_RBUTTONUP); }, nullptr);
		} else if (bandeja) { SDL_DestroyTray(bandeja); bandeja = nullptr; }
	} else if (bandeja) { if (s) SDL_SetTrayIcon(bandeja, s); SDL_SetTrayTooltip(bandeja, tip.c_str()); }
	if (s) SDL_DestroySurface(s);
	bool told = true;
	if (d->uFlags & NIF_INFO) told = Recado(PxU8(d->szInfoTitle), PxU8(d->szInfo));
	return bandeja && told;
}
UINT_PTR SHAppBarMessage(DWORD, APPBARDATA *) { return 0; }
