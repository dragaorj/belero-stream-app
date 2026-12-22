// Abrir e converter imagens. A parte sem Windows do ../imagens.cpp entra inteira aqui embaixo.
// PNG, JPG, BMP, GIF, WebP, TIFF, TGA, PSD e ICO: pelo leitor do próprio libobs. SVG: librsvg. HEIC e AVIF: libheif. WebP que se mexe: libwebpdemux.
// As três últimas são abertas na hora: sem elas, só aquele tipo de arquivo deixa de abrir.
#include "porta.h"
#include "../engine.h"
#include <algorithm>
#include <cairo.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <graphics/graphics.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <util/bmem.h>
#include "../imagens.cpp"

typedef std::vector<uint32_t> Px32;
static void *Lib(std::initializer_list<const char *> names)
{
	for (const char *n : names) if (void *l = dlopen(n, RTLD_NOW | RTLD_LOCAL)) return l;
	return nullptr;
}
template <class F> static bool Sym(void *l, const char *n, F &f) { return l && (f = (F)dlsym(l, n)); }
static uint32_t Mul(uint32_t r, uint32_t g, uint32_t b, uint32_t a) { return a << 24 | (r * a + 127) / 255 << 16 | (g * a + 127) / 255 << 8 | (b * a + 127) / 255; }

// ---------- arquivos ----------
// O leitor do libobs só abre pelo caminho. O que está na memória vira um arquivo sem nome, que some sozinho.
namespace {
struct Tmp {
	int fd = -1;
	std::string at;
	Tmp(const void *b, size_t n)
	{
#ifdef __linux__
		fd = memfd_create("imagem", MFD_CLOEXEC);
		at = "/proc/self/fd/" + std::to_string(fd);
#else
		char p[] = "/tmp/belero-XXXXXX";
		fd = mkstemp(p);
		at = p;
#endif
		for (size_t k = 0; fd >= 0 && k < n;) {
			const ssize_t w = write(fd, (const char *)b + k, n - k);
			if (w <= 0) { Drop(); break; }
			k += (size_t)w;
		}
	}
	void Drop()
	{
		if (fd < 0) return;
		close(fd);
		fd = -1;
#ifndef __linux__
		unlink(at.c_str());
#endif
	}
	~Tmp() { Drop(); }
};
}
static std::string Whole(const std::string &f, size_t most = 256u << 20)
{
	std::string s;
	struct stat t;
	if (stat(f.c_str(), &t) || !S_ISREG(t.st_mode) || t.st_size <= 0 || (size_t)t.st_size > most) return s;
	if (FILE *h = fopen(f.c_str(), "rb")) {
		s.resize((size_t)t.st_size);
		s.resize(fread(&s[0], 1, s.size(), h));
		fclose(h);
	}
	return s;
}
// Um ícone guarda vários tamanhos: fica só o maior, num .ico de uma imagem. Vazio se não é um ícone.
static std::string Biggest(const std::string &s)
{
	const auto *b = (const unsigned char *)s.data();
	if (s.size() < 22 || b[0] || b[1] || (b[2] != 1 && b[2] != 2) || b[3]) return "";
	const int n = b[4] | b[5] << 8;
	int best = -1, size = 0;
	for (int i = 0; i < n && 6 + (size_t)i * 16 + 16 <= s.size(); i++) {
		const unsigned char *e = b + 6 + i * 16;
		const int w = (e[0] ? e[0] : 256) * 256 + e[6]; // no mesmo tamanho, o de mais cores
		if (w > size) { size = w; best = i; }
	}
	if (best < 0) return "";
	const unsigned char *e = b + 6 + best * 16;
	const size_t len = e[8] | e[9] << 8 | e[10] << 16 | (size_t)e[11] << 24, at = e[12] | e[13] << 8 | e[14] << 16 | (size_t)e[15] << 24;
	if (!len || at > s.size() || len > s.size() - at) return "";
	std::string o("\0\0\1\0\1\0", 6);
	o.append((const char *)e, 12);
	o.append("\x16\0\0\0", 4);
	return o.append(s, at, len);
}

// ---------- leitores ----------
// O do libobs, o mesmo das fontes de imagem. Ele já entrega a foto do jeito certo, girada pelo EXIF.
static bool ByObs(const std::string &f, Px32 &px, int &w, int &h)
{
	gs_color_format k = GS_UNKNOWN;
	gs_color_space sp = GS_CS_SRGB;
	uint32_t W = 0, H = 0;
	uint8_t *d = gs_create_texture_file_data3(f.c_str(), GS_IMAGE_ALPHA_STRAIGHT, &k, &W, &H, &sp);
	bool ok = d && W && H && W <= 32768 && H <= 32768;
	if (ok) {
		w = (int)W;
		h = (int)H;
		px.resize((size_t)W * H);
		const auto *s = (const uint16_t *)d;
		for (size_t i = 0; ok && i < px.size(); i++) {
			const uint8_t *p = d + i * 4;
			switch (k) {
			case GS_BGRX: px[i] = Mul(p[2], p[1], p[0], 255); break;
			case GS_BGRA: px[i] = Mul(p[2], p[1], p[0], p[3]); break;
			case GS_RGBA: px[i] = Mul(p[0], p[1], p[2], p[3]); break;
			case GS_RGBA16: px[i] = Mul(s[i * 4] / 257, s[i * 4 + 1] / 257, s[i * 4 + 2] / 257, s[i * 4 + 3] / 257); break;
			default: ok = false;
			}
		}
		if (!ok) blog(LOG_WARNING, "Imagem: formato de cor %d sem leitura", (int)k);
	}
	bfree(d);
	return ok;
}
static bool ByHeif(const std::string &f, Px32 &px, int &w, int &h)
{
	struct Err { int code, sub; const char *msg; };
	static void *l = Lib({"libheif.so.1", "libheif.1.dylib", "/opt/homebrew/lib/libheif.1.dylib"});
	static void *(*alloc)();
	static Err (*read)(void *, const char *, const void *), (*first)(void *, void **), (*decode)(const void *, void **, int, int, const void *);
	static const uint8_t *(*plane)(const void *, int, int *);
	static int (*wide)(const void *, int), (*tall)(const void *, int);
	static void (*freeC)(void *), (*freeH)(const void *), (*freeI)(const void *);
	static const bool has = Sym(l, "heif_context_alloc", alloc) && Sym(l, "heif_context_read_from_file", read) && Sym(l, "heif_context_get_primary_image_handle", first) &&
		Sym(l, "heif_decode_image", decode) && Sym(l, "heif_image_get_plane_readonly", plane) && Sym(l, "heif_image_get_width", wide) && Sym(l, "heif_image_get_height", tall) &&
		Sym(l, "heif_context_free", freeC) && Sym(l, "heif_image_handle_release", freeH) && Sym(l, "heif_image_release", freeI);
	if (!has) return false;
	enum { RGB = 1, RGBA = 11, JUNTO = 10 };
	void *c = alloc(), *q = nullptr, *im = nullptr;
	Err e = read(c, f.c_str(), nullptr);
	if (!e.code) e = first(c, &q);
	if (!e.code) e = decode(q, &im, RGB, RGBA, nullptr);
	bool ok = false;
	if (!e.code && im) {
		int line = 0;
		const uint8_t *d = plane(im, JUNTO, &line);
		w = wide(im, JUNTO);
		h = tall(im, JUNTO);
		if (d && w > 0 && h > 0) {
			px.resize((size_t)w * h);
			for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const uint8_t *p = d + (size_t)y * line + x * 4; px[(size_t)y * w + x] = Mul(p[0], p[1], p[2], p[3]); }
			ok = true;
		}
	} else blog(LOG_WARNING, "Imagem: a libheif recusou, erro %d.%d", e.code, e.sub);
	if (im) freeI(im);
	if (q) freeH(q);
	freeC(c);
	return ok;
}
// O primeiro quadro de um WebP que se mexe, que o leitor do libobs não abre.
static bool ByWebp(const std::string &s, Px32 &px, int &w, int &h)
{
	struct Data { const uint8_t *b; size_t n; } in{(const uint8_t *)s.data(), s.size()};
	struct Info { uint32_t w, h, loop, back, frames, pad[4]; } o{};
	static void *l = Lib({"libwebpdemux.so.2", "libwebpdemux.2.dylib", "/opt/homebrew/lib/libwebpdemux.2.dylib"});
	static void *(*open)(const Data *, const void *, int);
	static int (*info)(const void *, Info *), (*next)(void *, uint8_t **, int *);
	static void (*del)(void *);
	static const bool has = Sym(l, "WebPAnimDecoderNewInternal", open) && Sym(l, "WebPAnimDecoderGetInfo", info) && Sym(l, "WebPAnimDecoderGetNext", next) && Sym(l, "WebPAnimDecoderDelete", del);
	void *d = has ? open(&in, nullptr, 0x0107) : nullptr;
	if (!d) return false;
	uint8_t *p = nullptr;
	int t = 0;
	const bool ok = info(d, &o) && o.w && o.h && next(d, &p, &t) && p;
	if (ok) {
		w = (int)o.w;
		h = (int)o.h;
		px.resize((size_t)w * h);
		for (size_t i = 0; i < px.size(); i++, p += 4) px[i] = Mul(p[0], p[1], p[2], p[3]);
	}
	del(d);
	return ok;
}
// Desenhado no tamanho pedido, com side pontos no lado maior. A librsvg não busca nada na internet.
static bool BySvg(const std::string &f, float ratio, int side, Px32 &px, int &w, int &h)
{
	struct Box { double x, y, w, h; };
	static void *l = Lib({"librsvg-2.so.2", "@executable_path/../Frameworks/librsvg-2.2.dylib", "librsvg-2.2.dylib", "/opt/homebrew/lib/librsvg-2.2.dylib", "/usr/local/lib/librsvg-2.2.dylib"});
	static void *(*open)(const char *, void **);
	static int (*draw)(void *, cairo_t *, const Box *, void **);
	static void (*unref)(void *);
	static const bool has = Sym(l, "rsvg_handle_new_from_file", open) && Sym(l, "rsvg_handle_render_document", draw) && Sym(l, "g_object_unref", unref);
	if (!has) { blog(LOG_WARNING, "Imagem: falta a librsvg neste computador, e o SVG nao abre"); return false; }
	void *q = open(f.c_str(), nullptr);
	if (!q) return false;
	const bool bare = !(ratio > 0); // sem tamanho nenhum no arquivo: vale 512 por 512, como no Windows
	if (bare) ratio = 1;
	side = std::min(16384, std::max(1, side));
	w = std::max(1, (int)(ratio >= 1 ? side : side * ratio + .5f));
	h = std::max(1, (int)(ratio >= 1 ? side / ratio + .5f : side));
	px.assign((size_t)w * h, 0);
	cairo_surface_t *s = cairo_image_surface_create_for_data((unsigned char *)px.data(), CAIRO_FORMAT_ARGB32, w, h, w * 4);
	cairo_t *c = cairo_create(s);
	if (bare) cairo_scale(c, w / 512., h / 512.);
	const Box b{0, 0, bare ? 512. : w, bare ? 512. : h};
	const bool ok = draw(q, c, &b, nullptr) && cairo_status(c) == CAIRO_STATUS_SUCCESS;
	cairo_destroy(c);
	cairo_surface_finish(s);
	cairo_surface_destroy(s);
	unref(q);
	return ok;
}
static bool AtOf(const std::string &s, size_t at, const char *t) { return s.size() >= at + strlen(t) && !s.compare(at, strlen(t), t); }
static bool Raster(const std::string &f, const std::string &s, Px32 &px, int &w, int &h, int &orient)
{
	orient = 1; // os leitores já giram
	if (s.empty()) return false;
	const std::string one = Biggest(s);
	if (!one.empty()) { Tmp t(one.data(), one.size()); return t.fd >= 0 && ByObs(t.at, px, w, h); }
	if (AtOf(s, 4, "ftyp") && ByHeif(f, px, w, h)) return true; // HEIC e AVIF, já com a transparência e na posição certa
	if (AtOf(s, 8, "WEBPVP8X") && s.size() > 20 && s[20] & 2) return ByWebp(s, px, w, h);
	if (s.find_first_not_of(" \t\r\n") != std::string::npos && s[s.find_first_not_of(" \t\r\n")] == '<') return false; // desenho em texto só pelo nome .svg: o leitor de vídeo o abre torto
	return ByObs(f, px, w, h);
}
bool PxSvg(const std::wstring &f, int side, std::vector<uint32_t> &px, int &w, int &h) { return BySvg(PxCaminho(f.c_str()), SvgRatio(f), side, px, w, h); }
bool PxImagem(LPCWSTR f, std::vector<uint32_t> &px, int &w, int &h, int &orient)
{
	if (!f || !*f) return false;
	const std::string p = PxCaminho(f);
	if (Ext(f) == L"svg") { orient = 1; return PxSvg(f, 1024, px, w, h); }
	return Raster(p, Whole(p), px, w, h, orient);
}
bool PxImagemMem(const void *b, size_t n, std::vector<uint32_t> &px, int &w, int &h, int &orient)
{
	if (!b || !n) return false;
	Tmp t(b, n);
	return t.fd >= 0 && Raster(t.at, std::string((const char *)b, n), px, w, h, orient);
}

// ---------- o que o imagens.cpp pede ----------
// Sempre um arquivo inteiro: escreve ao lado e só então troca o nome.
static bool Convert(const std::wstring &f, bool svg, int side, const std::wstring &out)
{
	const std::string in = PxCaminho(f.c_str()), to = PxCaminho(out.c_str()), part = to + ".parte";
	Px32 px;
	int w = 0, h = 0, turn = 1;
	if (svg ? !BySvg(in, SvgRatio(f), side, px, w, h) : !Raster(in, Whole(in), px, w, h, turn)) return false;
	cairo_surface_t *s = cairo_image_surface_create_for_data((unsigned char *)px.data(), CAIRO_FORMAT_ARGB32, w, h, w * 4);
	const bool ok = cairo_surface_write_to_png(s, part.c_str()) == CAIRO_STATUS_SUCCESS && !rename(part.c_str(), to.c_str());
	cairo_surface_destroy(s);
	if (!ok) unlink(part.c_str());
	return ok;
}
static float Ratio(const std::wstring &f)
{
	Px32 px;
	int w = 0, h = 0, turn = 1;
	const std::string p = PxCaminho(f.c_str());
	return Raster(p, Whole(p), px, w, h, turn) && h ? (float)w / h : 0;
}
