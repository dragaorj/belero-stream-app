// A música que está tocando, por MPRIS: Spotify, navegadores e quase todo tocador do Linux contam por ali, sem login.
// O desenho e a fonte "fyw_musica" são os mesmos do Windows: o ../musica.cpp entra inteiro aqui embaixo, e só o Reader é outro.
// A libdbus é aberta na hora. Sem ela, ou no Mac (que não tem um jeito público de saber), nada aparece e o registro diz por quê.
#include "porta.h"
namespace Gdiplus { enum { StringFormatFlagsMeasureTrailingSpaces = 0x800 }; } // o mesmo valor do original
#include "../musica.cpp"
#include <cstring>
#include <dlfcn.h>
#include <sys/stat.h>

// ---------- libdbus, só o que se usa ----------
struct DBusConnection;
struct DBusMessage;
struct It { void *room[16]; }; // DBusMessageIter tem 72 bytes
struct Err { const char *name, *message; unsigned bits; void *pad; }; // DBusError
namespace {
struct Bus {
	void *l = nullptr;
	void (*errInit)(Err *), (*errFree)(Err *), (*noExit)(DBusConnection *, unsigned), (*close)(DBusConnection *), (*unref)(DBusConnection *), (*drop)(DBusMessage *), (*recurse)(It *, It *), (*basic)(It *, void *);
	unsigned (*threads)(), (*start)(DBusMessage *, It *), (*next)(It *), (*add)(It *, int, const void *), (*alive)(DBusConnection *);
	void (*addStart)(DBusMessage *, It *);
	int (*kind)(It *);
	DBusConnection *(*get)(int, Err *);
	DBusMessage *(*call)(const char *, const char *, const char *, const char *), *(*send)(DBusConnection *, DBusMessage *, int, Err *);
	bool on = false;
	Bus()
	{
		for (const char *n : {"libdbus-1.so.3", "libdbus-1.3.dylib"}) if (!l) l = dlopen(n, RTLD_NOW | RTLD_LOCAL);
		if (!l) return;
		bool ok = true;
		auto g = [&](const char *n, auto &f) { ok &= (f = (std::remove_reference_t<decltype(f)>)dlsym(l, n)) != nullptr; };
		g("dbus_error_init", errInit); g("dbus_error_free", errFree); g("dbus_connection_set_exit_on_disconnect", noExit);
		g("dbus_connection_close", close); g("dbus_connection_unref", unref); g("dbus_connection_get_is_connected", alive);
		g("dbus_message_unref", drop); g("dbus_message_iter_recurse", recurse); g("dbus_message_iter_get_basic", basic);
		g("dbus_threads_init_default", threads); g("dbus_message_iter_init", start); g("dbus_message_iter_next", next);
		g("dbus_message_iter_append_basic", add); g("dbus_message_iter_init_append", addStart); g("dbus_message_iter_get_arg_type", kind);
		g("dbus_bus_get_private", get); g("dbus_message_new_method_call", call); g("dbus_connection_send_with_reply_and_block", send);
		on = ok && threads();
	}
};
}
static Bus &B() { static Bus b; return b; }

struct Mpris {
	DBusConnection *c = nullptr;
	std::wstring key;
	std::string cover;
	int tries = 0;
	double artAt = 0;
	bool said = false;
	~Mpris() { Bye(); }
	void Bye()
	{
		if (c) { B().close(c); B().unref(c); }
		c = nullptr;
	}
	bool Open()
	{
		if (!B().on) { if (!said) blog(LOG_WARNING, "Musica: falta a libdbus neste computador"); said = true; return false; }
		if (c && B().alive(c)) return true;
		Bye();
		Err e;
		B().errInit(&e);
		c = B().get(0, &e); // 0: o da sessão da pessoa
		if (!c && !said) { blog(LOG_WARNING, "Musica: sem o D-Bus da sessao: %s", e.message ? e.message : "?"); said = true; }
		B().errFree(&e);
		if (c) B().noExit(c, 0); // senão a libdbus fecha o app quando a sessão cai
		return c != nullptr;
	}
	DBusMessage *Ask(const char *to, const char *path, const char *iface, const char *what, const char *arg = nullptr)
	{
		DBusMessage *m = B().call(to, path, iface, what);
		if (!m) return nullptr;
		if (arg) { It i; B().addStart(m, &i); B().add(&i, 's', &arg); }
		Err e;
		B().errInit(&e);
		DBusMessage *r = B().send(c, m, 400, &e); // um tocador travado não segura a plaquinha
		B().errFree(&e);
		B().drop(m);
		return r;
	}
};
Reader::~Reader() { delete d; }

static std::string Str(It *i) { const char *s = nullptr; const int k = B().kind(i); if (k == 's' || k == 'o') B().basic(i, &s); return s ? s : ""; }
static double Num(It *i)
{
	union { int64_t x; uint64_t t; double d; int32_t i; uint32_t u; } v{};
	const int k = B().kind(i);
	if (!strchr("xtdiu", k) || !k) return 0;
	B().basic(i, &v);
	return k == 'x' ? (double)v.x : k == 't' ? (double)v.t : k == 'd' ? v.d : k == 'i' ? v.i : v.u;
}
// Anda por um a{sv}: nome e valor de cada item.
template <class F> static void Dict(It *a, F f)
{
	if (B().kind(a) != 'a') return;
	It e;
	B().recurse(a, &e);
	for (; B().kind(&e) == 'e'; B().next(&e)) {
		It p, v;
		B().recurse(&e, &p);
		const std::string k = Str(&p);
		if (!B().next(&p) || B().kind(&p) != 'v') continue;
		B().recurse(&p, &v);
		f(k, &v);
	}
}
struct Toca { std::string bus, status, title, artist, albumArtist, album, art; double len = 0, pos = 0; };
static Toca Look(Mpris &d, const std::string &bus)
{
	Toca p;
	p.bus = bus;
	DBusMessage *r = d.Ask(bus.c_str(), "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties", "GetAll", "org.mpris.MediaPlayer2.Player");
	if (!r) return p;
	It i;
	if (B().start(r, &i)) Dict(&i, [&](const std::string &k, It *v) {
		if (k == "PlaybackStatus") p.status = Str(v);
		else if (k == "Position") p.pos = Num(v) / 1e6;
		else if (k == "Metadata") Dict(v, [&](const std::string &m, It *x) {
			auto list = [&] {
				std::string o;
				if (B().kind(x) != 'a') return Str(x);
				It q;
				B().recurse(x, &q);
				for (; B().kind(&q) == 's'; B().next(&q)) { const std::string t = Str(&q); if (!t.empty()) o += (o.empty() ? "" : ", ") + t; }
				return o;
			};
			if (m == "xesam:title") p.title = Str(x);
			else if (m == "xesam:artist") p.artist = list();
			else if (m == "xesam:albumArtist") p.albumArtist = list();
			else if (m == "xesam:album") p.album = Str(x);
			else if (m == "mpris:length") p.len = Num(x) / 1e6;
			else if (m == "mpris:artUrl") p.art = Str(x);
		});
	});
	B().drop(r);
	return p;
}
static std::string Plain(const std::string &s)
{
	std::string o;
	for (size_t i = 0; i < s.size(); i++) {
		if (s[i] == '%' && i + 2 < s.size() && isxdigit((unsigned char)s[i + 1]) && isxdigit((unsigned char)s[i + 2])) { o += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; }
		else o += s[i];
	}
	return o;
}
static bool Ends(const std::string &s, const char *t) { const size_t n = strlen(t); return s.size() >= n && !s.compare(s.size() - n, n, t); }
// Os bytes da capa: um arquivo que o tocador deixou, ou a capa do Spotify, que ele só entrega pela internet dele. Outros endereços ficam de fora.
static std::string Bytes(const std::string &u)
{
	std::string s;
	if (!u.compare(0, 7, "file://")) {
		const size_t at = u.find('/', 7);
		if (at == std::string::npos) return s;
		const std::string f = Plain(u.substr(at));
		struct stat t;
		if (stat(f.c_str(), &t) || !S_ISREG(t.st_mode) || t.st_size <= 0 || t.st_size > 8 << 20) return s;
		if (FILE *h = fopen(f.c_str(), "rb")) { s.resize((size_t)t.st_size); s.resize(fread(&s[0], 1, s.size(), h)); fclose(h); }
	} else if (!u.compare(0, 8, "https://")) {
		const size_t at = u.find('/', 8);
		if (at == std::string::npos) return s;
		const std::string host = u.substr(8, at - 8);
		if (host.find_first_of(":@") != std::string::npos || (!Ends(host, ".scdn.co") && !Ends(host, ".spotifycdn.com"))) return s;
		if (WebCall(PxW(host.c_str()).c_str(), PxW(u.c_str() + at), nullptr, L"", s) != 200) s.clear();
	}
	return s;
}
static std::shared_ptr<Bitmap> Art(const std::string &u)
{
	const std::string b = Bytes(u);
	std::vector<uint32_t> px;
	int w = 0, h = 0, o = 1;
	if (b.empty() || !PxImagemMem(b.data(), b.size(), px, w, h, o) || w <= 0 || h <= 0) return nullptr;
	Bitmap src(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)px.data());
	auto out = std::make_shared<Bitmap>(ART, ART, PixelFormat32bppARGB);
	Graphics g(out.get());
	g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	ImageAttributes ia;
	ia.SetWrapMode(WrapModeTileFlipXY);
	const float side = (float)std::min(w, h); // sempre quadrada, do meio da imagem
	g.DrawImage(&src, RectF(0, 0, (float)ART, (float)ART), (w - side) / 2, (h - side) / 2, side, side, UnitPixel, &ia);
	return out;
}
// from: 0 Spotify e YouTube, 1 só Spotify, 2 qualquer app. Devolve false quando o sistema não responde.
bool Reader::Read(Song &s, int from)
{
#ifdef FYW_MEDIR
	if (const wchar_t *f = _wgetenv(L"FYW_MUSICA"); f && (!wcscmp(f, L"falsa") || !wcscmp(f, L"curta"))) { // só nos testes, igual ao do Windows
		const bool c = !wcscmp(f, L"curta");
		if (!s.on) s = {L"Spotify", c ? L"Céu azul" : L"Uma música com o nome bem comprido que não cabe inteiro na plaquinha", L"Banda de Teste", c ? L"" : L"Álbum de Exemplo (Ao vivo)", true, 83, 225, Secs(), nullptr};
		return true;
	}
#endif
	if (!d) d = new Mpris;
	if (!d->Open()) return false;
	DBusMessage *r = d->Ask("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "ListNames");
	if (!r) return false;
	std::vector<std::string> who;
	It i, q;
	if (B().start(r, &i) && B().kind(&i) == 'a') {
		B().recurse(&i, &q);
		for (; B().kind(&q) == 's'; B().next(&q)) { const std::string n = Str(&q); if (!n.compare(0, 23, "org.mpris.MediaPlayer2.") && n.compare(23, 10, "playerctld")) who.push_back(n); } // o playerctld só repete os outros
	}
	B().drop(r);
	Toca best;
	int rank = 0;
	for (auto &n : who) {
		std::string low = n.substr(23);
		for (auto &c : low) c = (char)tolower((unsigned char)c);
		const bool sp = low.find("spotify") != std::string::npos;
		if (from == 1 && !sp) continue;
		Toca p = Look(*d, n);
		// Live aberta no navegador (a sua própria, por exemplo) não tem duração: não é música.
		if (p.status != "Playing" || p.title.empty() || (!from && !sp && p.len <= 0)) continue;
		if (1 + sp > rank) { rank = 1 + sp; best = p; } // o Spotify vem na frente de um vídeo aberto no navegador
	}
	if (!rank) { s.on = false; return true; }
	Song n;
	n.app = rank == 2 ? L"Spotify" : PxW(best.bus.c_str() + 23);
	n.title = PxW(best.title.c_str());
	n.artist = PxW((best.artist.empty() ? best.albumArtist : best.artist).c_str());
	n.album = PxW(best.album.c_str());
	const std::wstring k = n.app + L"\n" + n.title + L"\n" + n.artist;
	Tidy(n);
	n.on = true;
	n.len = std::max(0., best.len);
	n.pos = std::max(0., best.pos);
	if (n.len > 0) n.pos = std::min(n.pos, n.len);
	n.at = Secs();
	// Na troca de música a capa chega um pouco depois do nome: procura de novo algumas vezes.
	if (k != d->key || best.art != d->cover) { if (k == d->key) n.art = s.art; d->key = k; d->cover = best.art; d->tries = 0; d->artAt = 0; }
	else n.art = s.art;
	if (!n.art && !best.art.empty() && d->tries < 4 && Secs() > d->artAt) {
		d->tries++;
		d->artAt = Secs() + 1.2;
		n.art = Art(best.art);
	} else if (d->tries == 0 && !best.art.empty()) { d->tries = 1; if (auto a = Art(best.art)) n.art = a; }
	s = n;
	return true;
}
