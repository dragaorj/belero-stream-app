// O GDI+ que o app usa, sobre Cairo e FreeType. As contas de texto foram conferidas número a número com o GDI+ do Windows:
// a largura é a soma dos avanços da letra, e os pares só se apertam quando a frase não cabe; a altura da linha vem da própria letra; o que sobra ganha reticências.
// Peças que podem faltar, abertas só na hora: fontconfig (letras do sistema) e HarfBuzz (árabe, hebraico, hindi, tailandês, e o aperto dos pares).
#include "porta.h"
#include <gdiplus.h>
#include <cairo.h>
#include <cairo-ft.h>
#include <fontconfig/fontconfig.h>
#include FT_OUTLINE_H
#include FT_SFNT_NAMES_H
#include FT_TRUETYPE_TABLES_H
#include FT_TRUETYPE_IDS_H
#include <dlfcn.h>
#include <algorithm>
#include <map>
#include <memory>
#include <mutex>
#include <unordered_map>
using std::max;
using std::min;

// ---------- peças abertas na hora ----------
static void *Lib(std::initializer_list<const char *> names)
{
	for (auto n : names) if (void *l = dlopen(n, RTLD_NOW | RTLD_LOCAL)) return l;
	return nullptr;
}
struct FcApi {
#define FC(x) decltype(&::x) x = nullptr;
#define FC_ALL FC(FcPatternCreate) FC(FcPatternDestroy) FC(FcPatternAddString) FC(FcPatternAddInteger) FC(FcPatternAddBool) FC(FcPatternAddCharSet) FC(FcCharSetCreate) \
	FC(FcCharSetAddChar) FC(FcCharSetDestroy) FC(FcConfigSubstitute) FC(FcDefaultSubstitute) FC(FcFontMatch) FC(FcPatternGetString) FC(FcPatternGetInteger)
	FC_ALL
#undef FC
	bool ok = false;
	FcApi()
	{
#ifdef __APPLE__
		void *l = Lib({"@executable_path/../Frameworks/libfontconfig.1.dylib", "libfontconfig.1.dylib", "/opt/homebrew/lib/libfontconfig.1.dylib", "/usr/local/lib/libfontconfig.1.dylib"});
#else
		void *l = Lib({"libfontconfig.so.1"});
#endif
		if (!l) { fprintf(stderr, "letras: sem fontconfig, só as que vão no programa\n"); return; }
		ok = true;
#define FC(x) if (!(x = (decltype(x))dlsym(l, #x))) ok = false;
		FC_ALL
#undef FC
	}
};
static FcApi &Fc() { static FcApi a; return a; }
// Só o que se usa do HarfBuzz, com as mesmas medidas do original.
struct HbInfo { uint32_t codepoint, mask, cluster, v1, v2; };
struct HbPos { int32_t xa, ya, xo, yo; uint32_t v; };
struct HbApi {
	void *(*blob)(const char *, unsigned, int, void *, void (*)(void *)) = nullptr;
	void *(*file)(const char *) = nullptr;
	void *(*face)(void *, unsigned) = nullptr;
	void *(*font)(void *) = nullptr;
	void *(*buf)() = nullptr;
	void (*bufDel)(void *) = nullptr;
	void (*add)(void *, const uint32_t *, int, unsigned, int) = nullptr;
	void (*guess)(void *) = nullptr;
	void (*shape)(void *, void *, const uint32_t *, unsigned) = nullptr;
	HbInfo *(*info)(void *, unsigned *) = nullptr;
	HbPos *(*pos)(void *, unsigned *) = nullptr;
	bool ok = false;
	HbApi()
	{
#ifdef __APPLE__
		void *l = Lib({"@executable_path/../Frameworks/libharfbuzz.0.dylib", "libharfbuzz.0.dylib", "/opt/homebrew/lib/libharfbuzz.0.dylib", "/usr/local/lib/libharfbuzz.0.dylib"});
#else
		void *l = Lib({"libharfbuzz.so.0"});
#endif
		if (!l) { fprintf(stderr, "letras: sem HarfBuzz, árabe e hindi saem com as letras soltas\n"); return; }
		ok = true;
		auto get = [&](auto &f, const char *n) { if (!(f = (std::remove_reference_t<decltype(f)>)dlsym(l, n))) ok = false; };
		get(blob, "hb_blob_create"); get(file, "hb_blob_create_from_file"); get(face, "hb_face_create"); get(font, "hb_font_create");
		get(buf, "hb_buffer_create"); get(bufDel, "hb_buffer_destroy"); get(add, "hb_buffer_add_utf32"); get(guess, "hb_buffer_guess_segment_properties");
		get(shape, "hb_shape"); get(info, "hb_buffer_get_glyph_infos"); get(pos, "hb_buffer_get_glyph_positions");
	}
};
static HbApi &Hb() { static HbApi a; return a; }

// ---------- letras ----------
// O Cairo mexe na face dele por conta própria (outra linha de execução pode estar desenhando): as medidas usam uma face separada.
static std::recursive_mutex &ftLock = *new std::recursive_mutex; // estes ficam até o fim: outra linha de execução pode desenhar enquanto o programa fecha
struct Glyph { unsigned id; float adv; }; // avanço em frações do tamanho da letra
struct LetraFt {
	std::shared_ptr<std::string> data; // letra privada: a memória é nossa
	std::string file; // letra do sistema
	int index = 0;
	FT_Face ft = nullptr;
	cairo_font_face_t *cf = nullptr, *cb = nullptr; // normal e engrossada
	void *hb = nullptr;
	bool hbTried = false;
	std::string n1, n4, n16; // nomes, em minúsculas
	int weight = 400;
	bool italic = false;
	double asc = 1, line = 1.2;
	std::unordered_map<char32_t, Glyph> map;
	std::map<std::pair<char32_t, char32_t>, float> pairs;
	FT_Error Open(FT_Face *f) const;
	cairo_font_face_t *Cairo(bool fat);
	Glyph Get(char32_t c);
	void *Shape();
	float Kern(char32_t a, char32_t b); // quanto o par se aperta, em frações do tamanho
};
static FT_Library Ft() { static FT_Library l = [] { FT_Library q = nullptr; if (FT_Init_FreeType(&q)) fprintf(stderr, "letras: o FreeType não abriu\n"); return q; }(); return l; }
static std::vector<std::unique_ptr<LetraFt>> &own = *new std::vector<std::unique_ptr<LetraFt>>; // as que vão no programa
static std::map<std::pair<std::string, int>, std::unique_ptr<LetraFt>> &sys = *new std::map<std::pair<std::string, int>, std::unique_ptr<LetraFt>>; // as do sistema, pelo arquivo
static std::string Low(std::string s) { for (char &c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static std::string U8(const wchar_t *s)
{
	std::string o;
	for (; s && *s; s++) {
		const uint32_t c = (uint32_t)*s;
		if (c < 0x80) o += (char)c;
		else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); }
		else if (c < 0x10000) { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
		else { o += (char)(0xF0 | c >> 18); o += (char)(0x80 | (c >> 12 & 63)); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
	}
	return o;
}
FT_Error LetraFt::Open(FT_Face *f) const
{
	if (!Ft()) return 1;
	return data ? FT_New_Memory_Face(Ft(), (const FT_Byte *)data->data(), (FT_Long)data->size(), index, f) : FT_New_Face(Ft(), file.c_str(), index, f);
}
cairo_font_face_t *LetraFt::Cairo(bool fat)
{
	std::lock_guard<std::recursive_mutex> q(ftLock);
	fat = fat && weight < 600;
	cairo_font_face_t *&o = fat ? cb : cf;
	if (!o) {
		FT_Face f;
		if (Open(&f)) return nullptr;
		o = cairo_ft_font_face_create_for_ft_face(f, FT_LOAD_NO_HINTING);
		if (fat) cairo_ft_font_face_set_synthesize(o, CAIRO_FT_SYNTHESIZE_BOLD);
	}
	return o;
}
Glyph LetraFt::Get(char32_t c)
{
	std::lock_guard<std::recursive_mutex> q(ftLock);
	auto i = map.find(c);
	if (i != map.end()) return i->second;
	Glyph g{FT_Get_Char_Index(ft, c), 0};
	if (FT_IS_SCALABLE(ft)) { if (!FT_Load_Glyph(ft, g.id, FT_LOAD_NO_SCALE)) g.adv = (float)ft->glyph->metrics.horiAdvance / ft->units_per_EM; }
	else if (cairo_font_face_t *f = Cairo(false)) { // desenhos prontos (emoji colorido)
		cairo_matrix_t a, b;
		cairo_matrix_init_scale(&a, 100, 100); cairo_matrix_init_identity(&b);
		cairo_font_options_t *o = cairo_font_options_create();
		cairo_font_options_set_hint_metrics(o, CAIRO_HINT_METRICS_OFF);
		cairo_scaled_font_t *s = cairo_scaled_font_create(f, &a, &b, o);
		cairo_glyph_t k{g.id, 0, 0};
		cairo_text_extents_t e{};
		cairo_scaled_font_glyph_extents(s, &k, 1, &e);
		g.adv = (float)e.x_advance / 100;
		cairo_scaled_font_destroy(s); cairo_font_options_destroy(o);
	}
	return map[c] = g;
}
void *LetraFt::Shape()
{
	if (hbTried) return hb;
	hbTried = true;
	HbApi &h = Hb();
	if (!h.ok || !FT_IS_SCALABLE(ft)) return nullptr;
	void *b = data ? h.blob(data->data(), (unsigned)data->size(), 1, nullptr, nullptr) : h.file(file.c_str());
	return hb = h.font(h.face(b, index & 0xFFFF)); // na medida de sempre: unidades da própria letra
}
float LetraFt::Kern(char32_t a, char32_t b)
{
	void *f = Shape();
	if (!f) return 0;
	auto i = pairs.find({a, b});
	if (i != pairs.end()) return i->second;
	HbApi &h = Hb();
	const uint32_t t[] = {a, b};
	int w[2] = {};
	for (uint32_t on = 0; on < 2; on++) {
		const uint32_t kern[] = {0x6B65726E, on, 0, 0xFFFFFFFF};
		void *q = h.buf();
		h.add(q, t, 2, 0, 2);
		h.guess(q);
		h.shape(f, q, kern, 1);
		unsigned n = 0;
		const HbPos *p = h.pos(q, &n);
		for (unsigned k = 0; k < n; k++) w[on] += p[k].xa;
		h.bufDel(q);
	}
	return pairs[{a, b}] = (float)(w[1] - w[0]) / ft->units_per_EM;
}
static std::string NameOf(FT_Face f, int id)
{
	std::string best;
	for (FT_UInt i = 0; i < FT_Get_Sfnt_Name_Count(f); i++) {
		FT_SfntName n;
		if (FT_Get_Sfnt_Name(f, i, &n) || n.name_id != id) continue;
		std::wstring w;
		if (n.platform_id == TT_PLATFORM_MICROSOFT || n.platform_id == TT_PLATFORM_APPLE_UNICODE) for (FT_UInt k = 0; k + 1 < n.string_len; k += 2) w += (wchar_t)(n.string[k] << 8 | n.string[k + 1]);
		else for (FT_UInt k = 0; k < n.string_len; k++) w += (wchar_t)(n.string[k] & 127);
		const bool en = n.platform_id == TT_PLATFORM_MICROSOFT && n.language_id == 0x409;
		if (en || best.empty()) best = Low(U8(w.c_str()));
		if (en) break;
	}
	return best;
}
static bool Ready(LetraFt &f) // abre para medir
{
	if (f.Open(&f.ft)) return false;
	FT_Select_Charmap(f.ft, FT_ENCODING_UNICODE);
	f.n1 = NameOf(f.ft, TT_NAME_ID_FONT_FAMILY); f.n4 = NameOf(f.ft, TT_NAME_ID_FULL_NAME); f.n16 = NameOf(f.ft, TT_NAME_ID_TYPOGRAPHIC_FAMILY);
	if (f.n1.empty() && f.ft->family_name) f.n1 = Low(f.ft->family_name);
	f.italic = f.ft->style_flags & FT_STYLE_FLAG_ITALIC;
	f.weight = f.ft->style_flags & FT_STYLE_FLAG_BOLD ? 700 : 400;
	const double u = f.ft->units_per_EM ? f.ft->units_per_EM : 1000;
	const TT_OS2 *o = (const TT_OS2 *)FT_Get_Sfnt_Table(f.ft, FT_SFNT_OS2);
	const TT_HoriHeader *h = (const TT_HoriHeader *)FT_Get_Sfnt_Table(f.ft, FT_SFNT_HHEA);
	double a = f.ft->ascender, d = -f.ft->descender, gap = 0;
	if (h && (h->Ascender || h->Descender)) { a = h->Ascender; d = -h->Descender; gap = h->Line_Gap; }
	if (o && o->version != 0xFFFF) {
		if (o->usWeightClass) f.weight = o->usWeightClass;
		if (o->fsSelection & 128) { a = o->sTypoAscender; d = -o->sTypoDescender; gap = o->sTypoLineGap; } // a letra pede as medidas tipográficas
		else if (o->usWinAscent + o->usWinDescent) { gap = max(0., gap - (o->usWinAscent + o->usWinDescent - (a + d))); a = o->usWinAscent; d = o->usWinDescent; }
	}
	f.asc = a / u;
	f.line = max(.1, (a + d + gap) / u);
	return true;
}
static bool AddOwn(const void *b, size_t n)
{
	if (!b || !n) return false;
	std::lock_guard<std::recursive_mutex> q(ftLock);
	for (auto &f : own) if (f->data->size() == n && !memcmp(f->data->data(), b, n)) return true;
	auto f = std::make_unique<LetraFt>();
	f->data = std::make_shared<std::string>((const char *)b, n);
	if (!Ready(*f)) return false;
	own.push_back(std::move(f));
	return true;
}
static LetraFt *OwnFind(const std::string &name, int weight, bool italic)
{
	LetraFt *best = nullptr;
	int far_ = INT_MAX;
	for (auto &f : own) {
		if (f->n1 != name && f->n16 != name && f->n4 != name) continue;
		const int d = abs(f->weight - weight) * 4 + (f->italic != italic ? 400 : 0) + (f->n1 == name ? 0 : f->n4 == name ? 1 : 2);
		if (d < far_) { far_ = d; best = f.get(); }
	}
	return best;
}
// Letra do sistema. need: precisa ter esta letra. exact: só serve se tiver o nome pedido.
static LetraFt *SysFind(const std::string &name, int weight, bool italic, char32_t need, const char *lang, bool exact)
{
	FcApi &c = Fc();
	if (!c.ok) return nullptr;
	FcPattern *p = c.FcPatternCreate();
	if (!name.empty()) c.FcPatternAddString(p, FC_FAMILY, (const FcChar8 *)name.c_str());
	if (!exact) c.FcPatternAddString(p, FC_FAMILY, (const FcChar8 *)"sans-serif");
	c.FcPatternAddInteger(p, FC_WEIGHT, weight >= 700 ? FC_WEIGHT_BOLD : weight >= 600 ? FC_WEIGHT_DEMIBOLD : weight >= 500 ? FC_WEIGHT_MEDIUM : FC_WEIGHT_REGULAR);
	c.FcPatternAddInteger(p, FC_SLANT, italic ? FC_SLANT_ITALIC : FC_SLANT_ROMAN);
	c.FcPatternAddBool(p, FC_VARIABLE, FcFalse);
	if (lang && *lang) c.FcPatternAddString(p, FC_LANG, (const FcChar8 *)lang);
	if (need) { FcCharSet *s = c.FcCharSetCreate(); c.FcCharSetAddChar(s, need); c.FcPatternAddCharSet(p, FC_CHARSET, s); c.FcCharSetDestroy(s); }
	c.FcConfigSubstitute(nullptr, p, FcMatchPattern);
	c.FcDefaultSubstitute(p);
	FcResult r;
	FcPattern *m = c.FcFontMatch(nullptr, p, &r);
	c.FcPatternDestroy(p);
	if (!m) return nullptr;
	LetraFt *out = nullptr;
	FcChar8 *s = nullptr;
	int idx = 0;
	bool same = !exact;
	for (int i = 0; !same && c.FcPatternGetString(m, FC_FAMILY, i, &s) == FcResultMatch; i++) same = Low((const char *)s) == name;
	if (same && c.FcPatternGetString(m, FC_FILE, 0, &s) == FcResultMatch) {
		c.FcPatternGetInteger(m, FC_INDEX, 0, &idx);
		auto &f = sys[{(const char *)s, idx}];
		if (!f) { f = std::make_unique<LetraFt>(); f->file = (const char *)s; f->index = idx; if (!Ready(*f)) f->ft = nullptr; }
		if (f->ft && (!need || FT_Get_Char_Index(f->ft, need))) out = f.get();
	}
	c.FcPatternDestroy(m);
	return out;
}
static LetraFt *Find(const std::string &name, int weight, bool italic) // nulo: não existe letra com esse nome
{
	std::lock_guard<std::recursive_mutex> q(ftLock);
	if (LetraFt *f = OwnFind(name, weight, italic)) return f;
	static auto &seen = *new std::map<std::string, LetraFt *>;
	const std::string key = name + "/" + std::to_string(weight * 2 + italic);
	auto i = seen.find(key);
	return i != seen.end() ? i->second : seen[key] = SysFind(name, weight, italic, 0, nullptr, true);
}
static LetraFt *Plain(int weight, bool italic) // a letra padrão
{
	std::lock_guard<std::recursive_mutex> q(ftLock);
	if (LetraFt *f = OwnFind("inter", weight, italic)) return f;
	if (LetraFt *f = SysFind("", weight, italic, 0, nullptr, false)) return f;
	return own.empty() ? nullptr : own[0].get();
}
// Quem tem a letra que falta nesta: primeiro as do programa (é onde uma letra livre de ícones entra), depois as do sistema.
static LetraFt *Other(char32_t c, int weight, bool italic, const char *lang)
{
	static auto &seen = *new std::map<std::tuple<char32_t, int, std::string>, LetraFt *>;
	auto &o = seen[{c, weight * 2 + italic, lang}];
	if (o) return o;
	LetraFt *best = nullptr;
	for (auto &f : own) if (FT_Get_Char_Index(f->ft, c) && (!best || abs(f->weight - weight) < abs(best->weight - weight))) best = f.get();
	const bool icon = (c >= 0xE000 && c <= 0xF8FF) || c >= 0xF0000; // área particular: cada letra do sistema tem um desenho diferente ali
	static auto &none = *new std::map<std::tuple<char32_t, int, std::string>, bool>;
	if (!best && !icon && !none[{c, weight * 2 + italic, lang}]) { best = SysFind("", weight, italic, c, lang, false); if (!best) none[{c, weight * 2 + italic, lang}] = true; }
	return o = best;
}
cairo_font_face_t *PxLetra(const wchar_t *name, int weight, bool italic)
{
	LetraFt *f = Find(Low(U8(name)), weight, italic);
	if (!f) f = Plain(weight, italic);
	if (f) if (cairo_font_face_t *c = f->Cairo(weight >= 600)) return c;
	static cairo_font_face_t *last = cairo_toy_font_face_create("sans-serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL); // nenhuma letra no computador
	return last;
}
HANDLE AddFontMemResourceEx(void *b, DWORD n, void *, DWORD *count)
{
	const bool ok = AddOwn(b, n);
	if (count) *count = ok;
	return ok ? b : nullptr;
}

namespace Gdiplus {
// ---------- contas com matrizes, na ordem de m11, m12, m21, m22, dx, dy ----------
struct M6 { double v[6] = {1, 0, 0, 1, 0, 0}; };
static M6 Mul(const M6 &a, const M6 &b) // primeiro a, depois b
{
	M6 o;
	for (int i = 0; i < 3; i++) for (int k = 0; k < 2; k++) o.v[i * 2 + k] = a.v[i * 2] * b.v[k] + a.v[i * 2 + 1] * b.v[2 + k] + (i == 2 ? b.v[4 + k] : 0);
	return o;
}
static M6 Move(double x, double y) { return {{1, 0, 0, 1, x, y}}; }
static M6 Grow(double x, double y) { return {{x, 0, 0, y, 0, 0}}; }
static M6 Turn(double deg)
{
	double q = fmod(deg, 360), s = sin(q * M_PI / 180), c = cos(q * M_PI / 180);
	if (fmod(q, 90) == 0) { s = round(s); c = round(c); }
	return {{c, s, -s, c, 0, 0}};
}
static bool Inv(const M6 &a, M6 &o)
{
	const double d = a.v[0] * a.v[3] - a.v[1] * a.v[2];
	if (!std::isfinite(d) || fabs(d) < 1e-14) return false;
	o = {{a.v[3] / d, -a.v[1] / d, -a.v[2] / d, a.v[0] / d, (a.v[2] * a.v[5] - a.v[3] * a.v[4]) / d, (a.v[1] * a.v[4] - a.v[0] * a.v[5]) / d}};
	return true;
}
static void At(const M6 &a, double &x, double &y) { const double X = x, Y = y; x = X * a.v[0] + Y * a.v[2] + a.v[4]; y = X * a.v[1] + Y * a.v[3] + a.v[5]; }
static cairo_matrix_t Cm(const M6 &a) { return {a.v[0], a.v[1], a.v[2], a.v[3], a.v[4], a.v[5]}; }
static M6 Of(const Matrix &m) { M6 o; memcpy(o.v, m.m, sizeof o.v); return o; }
static Status Put(M6 &t, const M6 &q, MatrixOrder o) { t = o == MatrixOrderAppend ? Mul(t, q) : Mul(q, t); return Ok; }
static Status Put(Matrix &m, const M6 &q, MatrixOrder o) { M6 t = Of(m); Put(t, q, o); memcpy(m.m, t.v, sizeof t.v); return Ok; }
Status Matrix::Translate(REAL x, REAL y, MatrixOrder o) { return Put(*this, Move(x, y), o); }
Status Matrix::Scale(REAL x, REAL y, MatrixOrder o) { return Put(*this, Grow(x, y), o); }
Status Matrix::Rotate(REAL deg, MatrixOrder o) { return Put(*this, Turn(deg), o); }
Status Matrix::RotateAt(REAL deg, const PointF &c, MatrixOrder o) { return Put(*this, Mul(Mul(Move(-c.X, -c.Y), Turn(deg)), Move(c.X, c.Y)), o); }
Status Matrix::Multiply(const Matrix *q, MatrixOrder o) { return q ? Put(*this, Of(*q), o) : InvalidParameter; }
Status Matrix::Invert()
{
	M6 o;
	if (!Inv(Of(*this), o)) return InvalidParameter;
	memcpy(m, o.v, sizeof o.v);
	return Ok;
}
Status Matrix::TransformPoints(PointF *p, INT n) const
{
	if (!p) return InvalidParameter;
	const M6 t = Of(*this);
	for (int i = 0; i < n; i++) { double x = p[i].X, y = p[i].Y; At(t, x, y); p[i] = PointF((REAL)x, (REAL)y); }
	return Ok;
}

// ---------- caminhos ----------
struct Seg { char op; double x[6]; }; // M, L, C (curva) e Z (fecha)
struct GraphicsPath::Px {
	std::vector<Seg> v;
	FillMode fill = FillModeAlternate;
	bool on = false; // há uma figura aberta, e o que vier se liga a ela
	bool oval = false; // só uma elipse
	RectF r; // a elipse
	void To(double x, double y) { v.push_back({on ? 'L' : 'M', {x, y}}); on = true; oval = false; }
	void Curve(double a, double b, double c, double d, double e, double f) { v.push_back({'C', {a, b, c, d, e, f}}); }
	void Close() { if (!v.empty() && v.back().op != 'Z' && on) v.push_back({'Z', {}}); on = false; }
};
static void Arc(GraphicsPath::Px &p, double x, double y, double w, double h, double from, double sweep)
{
	const double rx = w / 2, ry = h / 2, cx = x + rx, cy = y + ry;
	sweep = max(-360., min(360., sweep));
	// O ângulo é o que se vê; numa elipse, o da conta é outro.
	auto in = [&](double deg) { double a = deg * M_PI / 180, k = floor(a / (2 * M_PI) + .5) * 2 * M_PI; return rx == ry || fmod(deg, 90) == 0 ? a : atan2(rx * sin(a), ry * cos(a)) + k; };
	double a = in(from), b = in(from + sweep);
	if (fabs(sweep) >= 360) b = a + (sweep > 0 ? 2 : -2) * M_PI;
	else if (sweep > 0 && b < a) b += 2 * M_PI;
	else if (sweep < 0 && b > a) b -= 2 * M_PI;
	const int n = max(1, (int)ceil(fabs(b - a) / (M_PI / 2) - 1e-6));
	const double s = (b - a) / n, k = 4. / 3 * tan(s / 4);
	p.To(cx + rx * cos(a), cy + ry * sin(a));
	for (int i = 0; i < n; i++, a += s) {
		const double c0 = cos(a), s0 = sin(a), c1 = cos(a + s), s1 = sin(a + s);
		p.Curve(cx + rx * (c0 - k * s0), cy + ry * (s0 + k * c0), cx + rx * (c1 + k * s1), cy + ry * (s1 - k * c1), cx + rx * c1, cy + ry * s1);
	}
}
static void Emit(cairo_t *c, const GraphicsPath::Px &p)
{
	for (const Seg &s : p.v) switch (s.op) {
	case 'M': cairo_move_to(c, s.x[0], s.x[1]); break;
	case 'L': cairo_line_to(c, s.x[0], s.x[1]); break;
	case 'C': cairo_curve_to(c, s.x[0], s.x[1], s.x[2], s.x[3], s.x[4], s.x[5]); break;
	default: cairo_close_path(c);
	}
}
GraphicsPath::GraphicsPath(FillMode f) : d(new Px) { d->fill = f; }
GraphicsPath::~GraphicsPath() { delete d; }
Status GraphicsPath::Reset() { *d = Px(); return Ok; }
Status GraphicsPath::StartFigure() { d->on = false; return Ok; }
Status GraphicsPath::CloseFigure() { d->Close(); return Ok; }
Status GraphicsPath::AddArc(REAL x, REAL y, REAL w, REAL h, REAL from, REAL sweep) { if (!(w > 0 && h > 0)) return InvalidParameter; Arc(*d, x, y, w, h, from, sweep); return Ok; }
Status GraphicsPath::AddBezier(REAL x1, REAL y1, REAL x2, REAL y2, REAL x3, REAL y3, REAL x4, REAL y4) { d->To(x1, y1); d->Curve(x2, y2, x3, y3, x4, y4); return Ok; }
Status GraphicsPath::AddEllipse(REAL x, REAL y, REAL w, REAL h)
{
	const bool first = d->v.empty();
	d->on = false;
	Arc(*d, x, y, w, h, 0, 360);
	d->Close();
	d->oval = first;
	d->r = RectF(x, y, w, h);
	return Ok;
}
Status GraphicsPath::AddLine(REAL x1, REAL y1, REAL x2, REAL y2) { d->To(x1, y1); d->To(x2, y2); return Ok; }
Status GraphicsPath::AddLines(const PointF *p, INT n) { if (!p || n < 1) return InvalidParameter; for (int i = 0; i < n; i++) d->To(p[i].X, p[i].Y); return Ok; }
Status GraphicsPath::AddPolygon(const PointF *p, INT n)
{
	if (!p || n < 3) return InvalidParameter;
	d->on = false;
	AddLines(p, n);
	d->Close();
	return Ok;
}
Status GraphicsPath::AddRectangle(const RectF &r) { const PointF q[] = {{r.X, r.Y}, {r.GetRight(), r.Y}, {r.GetRight(), r.GetBottom()}, {r.X, r.GetBottom()}}; return AddPolygon(q, 4); }
Status GraphicsPath::AddPath(const GraphicsPath *p, BOOL connect)
{
	if (!p) return InvalidParameter;
	const std::vector<Seg> from = p->d->v; // cópia: pode ser ele mesmo
	const bool on = p->d->on, join = connect && d->on && !from.empty();
	const size_t n = d->v.size();
	d->v.insert(d->v.end(), from.begin(), from.end());
	if (join) d->v[n].op = 'L';
	if (!from.empty()) { d->on = on; d->oval = false; }
	return Ok;
}
Status GraphicsPath::Transform(const Matrix *m)
{
	if (!m) return InvalidParameter;
	const M6 t = Of(*m);
	for (Seg &s : d->v) for (int i = 0; i < (s.op == 'C' ? 6 : s.op == 'Z' ? 0 : 2); i += 2) At(t, s.x[i], s.x[i + 1]);
	d->oval = false;
	return Ok;
}

// ---------- imagens ----------
struct Image::Px {
	cairo_surface_t *s = nullptr;
	int w = 0, h = 0, orient = 0;
	bool rgb = false;
	std::vector<uint32_t> mem;
	Status st = Ok;
	~Px() { if (s) cairo_surface_destroy(s); }
	void Wrap(void *px, int stride)
	{
		s = cairo_image_surface_create_for_data((unsigned char *)px, rgb ? CAIRO_FORMAT_RGB24 : CAIRO_FORMAT_ARGB32, w, h, stride);
		if (cairo_surface_status(s)) { cairo_surface_destroy(s); s = nullptr; st = InvalidParameter; }
	}
	void Make(int W, int H)
	{
		if (s) { cairo_surface_destroy(s); s = nullptr; }
		w = W; h = H;
		if (w < 1 || h < 1 || w > 32767 || h > 32767) { st = InvalidParameter; w = h = 0; return; }
		mem.assign((size_t)w * h, rgb ? 0xFF000000 : 0);
		Wrap(mem.data(), w * 4);
	}
	uint32_t *Row(int y) const { return (uint32_t *)(cairo_image_surface_get_data(s) + (ptrdiff_t)y * cairo_image_surface_get_stride(s)); }
};
static uint32_t Pre(uint32_t c)
{
	const uint32_t a = c >> 24;
	if (a == 255) return c;
	auto k = [&](int sh) { return ((c >> sh & 255) * a + 127) / 255 << sh; };
	return a << 24 | k(16) | k(8) | k(0);
}
static uint32_t Unpre(uint32_t c)
{
	const uint32_t a = c >> 24;
	if (a == 255 || !a) return a ? c : 0;
	auto k = [&](int sh) { return min(255u, ((c >> sh & 255) * 255 + a / 2) / a) << sh; };
	return a << 24 | k(16) | k(8) | k(0);
}
Image::~Image() { delete d; }
UINT Image::GetWidth() const { return d ? d->w : 0; }
UINT Image::GetHeight() const { return d ? d->h : 0; }
Status Image::GetLastStatus() const { return d ? d->st : InvalidParameter; }
Status Image::Save(const WCHAR *f, const CLSID *enc, const void *)
{
	static const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
	if (!d || !d->s || !f) return InvalidParameter;
	if (!enc || !(*enc == png)) return NotImplemented;
	FILE *o = fopen(PxCaminho(f).c_str(), "wb");
	if (!o) return Win32Error;
	cairo_surface_flush(d->s);
	bool ok = cairo_surface_write_to_png_stream(d->s, [](void *q, const unsigned char *b, unsigned n) { return fwrite(b, 1, n, (FILE *)q) == n ? CAIRO_STATUS_SUCCESS : CAIRO_STATUS_WRITE_ERROR; }, o) == CAIRO_STATUS_SUCCESS;
	if (fclose(o)) ok = false;
	return ok ? Ok : Win32Error;
}
Status Image::RotateFlip(RotateFlipType t)
{
	if (!d || !d->s) return InvalidParameter;
	const int turn = t & 3, w = d->w, h = d->h, W = turn & 1 ? h : w, H = turn & 1 ? w : h;
	const bool flip = t & 4;
	std::vector<uint32_t> o((size_t)w * h);
	cairo_surface_flush(d->s);
	for (int y = 0; y < h; y++) {
		const uint32_t *p = d->Row(y);
		for (int x = 0; x < w; x++) {
			int X = turn == 0 ? x : turn == 1 ? h - 1 - y : turn == 2 ? w - 1 - x : y;
			const int Y = turn == 0 ? y : turn == 1 ? x : turn == 2 ? h - 1 - y : w - 1 - x;
			if (flip) X = W - 1 - X;
			o[(size_t)Y * W + X] = p[x];
		}
	}
	d->Make(W, H);
	if (!d->s) return d->st;
	d->mem.swap(o); // a troca muda o endereço: a superfície é refeita em cima do novo
	cairo_surface_destroy(d->s);
	d->Wrap(d->mem.data(), W * 4);
	d->orient = 0;
	return d->st;
}
UINT Image::GetPropertyItemSize(DWORD id) { return d && id == PropertyTagOrientation && d->orient ? sizeof(PropertyItem) + 2 : 0; }
Status Image::GetPropertyItem(DWORD id, UINT n, PropertyItem *p)
{
	const UINT need = GetPropertyItemSize(id);
	if (!need) return GenericError;
	if (!p || n < need) return InsufficientBuffer;
	const WORD v = (WORD)d->orient;
	*p = {id, 2, 3, p + 1};
	memcpy(p + 1, &v, 2);
	return Ok;
}
Bitmap::Bitmap(INT w, INT h, PixelFormat f) { d = new Px; d->rgb = f == PixelFormat32bppRGB; d->Make(w, h); }
Bitmap::Bitmap(INT w, INT h, INT stride, PixelFormat f, BYTE *px)
{
	d = new Px;
	d->rgb = f == PixelFormat32bppRGB;
	if (f == PixelFormat32bppARGB) { d->st = NotImplemented; return; } // o Cairo só desenha na memória dos outros com a cor já multiplicada
	if (w < 1 || h < 1 || !px || stride < w * 4) { d->st = InvalidParameter; return; }
	d->w = w; d->h = h;
	d->Wrap(px, stride);
}
Bitmap::Bitmap(const WCHAR *f)
{
	d = new Px;
	std::vector<uint32_t> px;
	int w = 0, h = 0, o = 0;
	if (!f || !PxImagem(f, px, w, h, o) || w < 1 || h < 1 || px.size() < (size_t)w * h) { d->st = f ? GenericError : InvalidParameter; return; }
	d->mem.swap(px);
	d->w = w; d->h = h; d->orient = o >= 1 && o <= 8 ? o : 0;
	d->Wrap(d->mem.data(), w * 4);
}
struct Lent { std::vector<uint32_t> px; Rect r; UINT mode; bool straight; };
Status Bitmap::LockBits(const Rect *r, UINT mode, PixelFormat f, BitmapData *o)
{
	if (!d || !d->s || !o) return InvalidParameter;
	const Rect q = r ? *r : Rect(0, 0, d->w, d->h);
	if (q.X < 0 || q.Y < 0 || q.Width < 1 || q.Height < 1 || q.GetRight() > d->w || q.GetBottom() > d->h) return InvalidParameter;
	if (f != PixelFormat32bppARGB && f != PixelFormat32bppPARGB && f != PixelFormat32bppRGB) return NotImplemented;
	cairo_surface_flush(d->s);
	*o = {(UINT)q.Width, (UINT)q.Height, cairo_image_surface_get_stride(d->s), f, d->Row(q.Y) + q.X, 0};
	if (f != PixelFormat32bppARGB && (d->rgb ? f == PixelFormat32bppRGB : f == PixelFormat32bppPARGB)) return Ok; // direto na memória
	auto *l = new Lent{std::vector<uint32_t>((size_t)q.Width * q.Height), q, mode, f == PixelFormat32bppARGB};
	if (mode & ImageLockModeRead) for (int y = 0; y < q.Height; y++) {
		const uint32_t *s = d->Row(q.Y + y) + q.X;
		uint32_t *t = &l->px[(size_t)y * q.Width];
		for (int x = 0; x < q.Width; x++) { const uint32_t c = d->rgb ? s[x] | 0xFF000000 : s[x]; t[x] = l->straight || f == PixelFormat32bppRGB ? Unpre(c) : c; }
	}
	o->Stride = q.Width * 4;
	o->Scan0 = l->px.data();
	o->Reserved = (UINT_PTR)l;
	return Ok;
}
Status Bitmap::UnlockBits(BitmapData *o)
{
	if (!d || !d->s || !o || !o->Scan0) return InvalidParameter;
	if (auto *l = (Lent *)o->Reserved) {
		if (l->mode & ImageLockModeWrite) for (int y = 0; y < l->r.Height; y++) {
			uint32_t *t = d->Row(l->r.Y + y) + l->r.X;
			const uint32_t *s = &l->px[(size_t)y * l->r.Width];
			for (int x = 0; x < l->r.Width; x++) t[x] = l->straight ? Pre(s[x]) : o->PixelFormat == PixelFormat32bppRGB ? s[x] | 0xFF000000 : s[x];
		}
		delete l;
	}
	o->Reserved = 0;
	o->Scan0 = nullptr;
	cairo_surface_mark_dirty(d->s);
	return Ok;
}
Status Bitmap::GetPixel(INT x, INT y, Color *c)
{
	if (!d || !d->s || !c || x < 0 || y < 0 || x >= d->w || y >= d->h) return InvalidParameter;
	cairo_surface_flush(d->s);
	const uint32_t v = d->Row(y)[x];
	*c = Color(d->rgb ? v | 0xFF000000 : Unpre(v));
	return Ok;
}
Status Bitmap::SetPixel(INT x, INT y, const Color &c)
{
	if (!d || !d->s || x < 0 || y < 0 || x >= d->w || y >= d->h) return InvalidParameter;
	cairo_surface_flush(d->s);
	d->Row(y)[x] = d->rgb ? c.GetValue() | 0xFF000000 : Pre(c.GetValue());
	cairo_surface_mark_dirty_rectangle(d->s, x, y, 1, 1);
	return Ok;
}
Status Bitmap::GetHICON(HICON *i)
{
	if (!d || !d->s || !i) return InvalidParameter;
	std::vector<uint32_t> px((size_t)d->w * d->h); // cor sem multiplicar, como no Windows
	cairo_surface_flush(d->s);
	for (int y = 0; y < d->h; y++) for (int x = 0; x < d->w; x++) { const uint32_t c = d->Row(y)[x]; px[(size_t)y * d->w + x] = d->rgb ? c | 0xFF000000 : Unpre(c); }
	const std::vector<BYTE> zero((size_t)(d->w + 15) / 16 * 2 * d->h);
	ICONINFO q{};
	q.fIcon = TRUE;
	q.hbmColor = CreateBitmap(d->w, d->h, 1, 32, px.data());
	q.hbmMask = CreateBitmap(d->w, d->h, 1, 1, zero.data());
	*i = q.hbmColor && q.hbmMask ? CreateIconIndirect(&q) : nullptr;
	if (q.hbmColor) DeleteObject(q.hbmColor);
	if (q.hbmMask) DeleteObject(q.hbmMask);
	return *i ? Ok : Win32Error;
}
struct ImageAttributes::Px { WrapMode wrap = WrapModeClamp; double see = 1; };
ImageAttributes::ImageAttributes() : d(new Px) {}
ImageAttributes::~ImageAttributes() { delete d; }
Status ImageAttributes::SetWrapMode(WrapMode w) { d->wrap = w; return Ok; }
Status ImageAttributes::SetColorMatrix(const ColorMatrix *m) { if (!m) return InvalidParameter; d->see = std::min(1., std::max(0., (double)m->m[3][3])); return Ok; }

// ---------- pincéis ----------
struct Stop { double at, c[4]; }; // azul, verde, vermelho (já multiplicados pela transparência) e transparência
static Stop Mark(double at, ARGB q)
{
	const double a = (q >> 24) / 255.;
	return {at, {(q & 255) / 255. * a, (q >> 8 & 255) / 255. * a, (q >> 16 & 255) / 255. * a, a}};
}
struct Brush::Px {
	enum { SOLID, IMAGE, LINE, OVAL, NONE } kind = SOLID;
	ARGB c = 0, c2 = 0; // cor; no degradê, a do começo e a do fim (na elipse: borda e centro)
	std::shared_ptr<cairo_surface_t> img;
	WrapMode wrap = WrapModeTile;
	M6 t; // da imagem para o desenho
	PointF a, b; // começo e fim do degradê
	RectF r; // a elipse
	std::vector<Stop> stops; // vazio: só as duas cores
	std::shared_ptr<cairo_pattern_t> made;
	// O GDI+ mistura as cores já multiplicadas pela transparência, e o Cairo não: entre duas transparências diferentes vão paradas a mais.
	void Paint(cairo_pattern_t *p) const
	{
		std::vector<Stop> v = stops;
		if (v.empty()) v = {Mark(0, c), Mark(1, c2)};
		if (kind == OVAL) { std::reverse(v.begin(), v.end()); for (Stop &q : v) q.at = 1 - q.at; } // aqui 0 é o centro, e no GDI+ é a borda
		auto put = [&](double at, const double *q) { const double a = q[3] > 0 ? q[3] : 1; cairo_pattern_add_color_stop_rgba(p, at, q[2] / a, q[1] / a, q[0] / a, q[3]); };
		for (size_t i = 0; i < v.size(); i++) {
			if (i && fabs(v[i].c[3] - v[i - 1].c[3]) > .001) for (int k = 0; k <= 16; k++) {
				// Na ponta transparente vale a cor do vizinho: ela não tem cor própria.
				const double t = k == 0 ? 1e-4 : k == 16 ? 1 - 1e-4 : k / 16.;
				double q[4];
				for (int z = 0; z < 4; z++) q[z] = v[i - 1].c[z] + (v[i].c[z] - v[i - 1].c[z]) * t;
				put(v[i - 1].at + (v[i].at - v[i - 1].at) * (k / 16.), q);
			}
			else put(v[i].at, v[i].c);
		}
	}
	cairo_pattern_t *Get(cairo_filter_t f, bool half)
	{
		if (kind == NONE) return nullptr;
		if (!made) {
			cairo_pattern_t *p;
			if (kind == SOLID) p = cairo_pattern_create_rgba((c >> 16 & 255) / 255., (c >> 8 & 255) / 255., (c & 255) / 255., (c >> 24) / 255.);
			else if (kind == IMAGE) p = cairo_pattern_create_for_surface(img.get());
			else if (kind == LINE) p = cairo_pattern_create_linear(a.X, a.Y, b.X, b.Y);
			else p = cairo_pattern_create_radial(a.X, a.Y, 0, 0, 0, 1);
			if (kind == LINE || kind == OVAL) Paint(p);
			if (kind == OVAL) {
				M6 q;
				if (Inv(Mul(Grow(r.Width / 2, r.Height / 2), Move(r.X + r.Width / 2, r.Y + r.Height / 2)), q)) { cairo_matrix_t m = Cm(q); cairo_pattern_set_matrix(p, &m); }
			}
			cairo_pattern_set_extend(p, kind == OVAL || wrap == WrapModeClamp ? CAIRO_EXTEND_NONE : wrap == WrapModeTile ? CAIRO_EXTEND_REPEAT : CAIRO_EXTEND_REFLECT);
			made.reset(p, cairo_pattern_destroy);
		}
		if (kind == IMAGE) {
			M6 q;
			if (!Inv(t, q)) return nullptr;
			if (!half) q = Mul(q, Move(.5, .5));
			cairo_matrix_t m = Cm(q);
			cairo_pattern_set_matrix(made.get(), &m);
			cairo_pattern_set_filter(made.get(), f);
		}
		return made.get();
	}
	Status Blend(const REAL *f, const REAL *at, INT n)
	{
		if (!f || !at || n < 2) return InvalidParameter;
		stops.clear();
		const Stop x = Mark(0, c), y = Mark(0, c2);
		for (int i = 0; i < n; i++) { Stop q = x; q.at = at[i]; for (int k = 0; k < 4; k++) q.c[k] += (y.c[k] - x.c[k]) * f[i]; stops.push_back(q); }
		made.reset();
		return Ok;
	}
	Status Many(const Color *q, const REAL *at, INT n)
	{
		if (!q || !at || n < 2) return InvalidParameter;
		stops.clear();
		for (int i = 0; i < n; i++) stops.push_back(Mark(at[i], q[i].GetValue()));
		made.reset();
		return Ok;
	}
};
Brush::~Brush() { delete d; }
SolidBrush::SolidBrush(const Color &c) { d = new Px; d->c = c.GetValue(); }
Status SolidBrush::SetColor(const Color &c) { d->c = c.GetValue(); d->made.reset(); return Ok; }
TextureBrush::TextureBrush(Image *i, WrapMode w)
{
	d = new Px;
	d->kind = Px::NONE;
	d->wrap = w;
	if (!i || !i->d || !i->d->s) return;
	const auto &q = *i->d;
	cairo_surface_flush(q.s);
	cairo_surface_t *s = cairo_image_surface_create(q.rgb ? CAIRO_FORMAT_RGB24 : CAIRO_FORMAT_ARGB32, q.w, q.h);
	if (cairo_surface_status(s)) { cairo_surface_destroy(s); return; }
	for (int y = 0; y < q.h; y++) memcpy(cairo_image_surface_get_data(s) + (ptrdiff_t)y * cairo_image_surface_get_stride(s), q.Row(y), (size_t)q.w * 4);
	cairo_surface_mark_dirty(s);
	d->img.reset(s, cairo_surface_destroy);
	d->kind = Px::IMAGE;
}
TextureBrush::TextureBrush(Image *i, const Rect &part, const ImageAttributes *a)
{
	d = new Px;
	d->kind = Px::NONE;
	if (!i || !i->d || !i->d->s) return;
	const auto &q = *i->d;
	const int x0 = std::max(0, (int)part.X), y0 = std::max(0, (int)part.Y), w = std::min((int)part.Width, q.w - x0), h = std::min((int)part.Height, q.h - y0), see = a ? (int)(a->d->see * 256 + .5) : 256;
	if (w < 1 || h < 1) return;
	cairo_surface_flush(q.s);
	cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
	if (cairo_surface_status(s)) { cairo_surface_destroy(s); return; }
	for (int y = 0; y < h; y++) {
		const uint32_t *from = (const uint32_t *)q.Row(y0 + y) + x0;
		uint32_t *to = (uint32_t *)(cairo_image_surface_get_data(s) + (ptrdiff_t)y * cairo_image_surface_get_stride(s));
		for (int x = 0; x < w; x++) {
			const uint32_t c = q.rgb ? from[x] | 0xFF000000 : from[x];
			to[x] = ((c & 0xFF00FF) * see >> 8 & 0xFF00FF) | ((c >> 8 & 0xFF00FF) * see & 0xFF00FF00); // já multiplicada: os quatro canais encolhem juntos
		}
	}
	cairo_surface_mark_dirty(s);
	d->img.reset(s, cairo_surface_destroy);
	d->kind = Px::IMAGE;
}
Status TextureBrush::SetTransform(const Matrix *m) { if (!m) return InvalidParameter; d->t = Of(*m); return Ok; }
Status TextureBrush::TranslateTransform(REAL x, REAL y, MatrixOrder o) { return Put(d->t, Move(x, y), o); }
Status TextureBrush::ScaleTransform(REAL x, REAL y, MatrixOrder o) { return Put(d->t, Grow(x, y), o); }
LinearGradientBrush::LinearGradientBrush(const PointF &a, const PointF &b, const Color &c1, const Color &c2)
{
	d = new Px;
	d->kind = a.Equals(b) ? Px::NONE : Px::LINE;
	d->a = a; d->b = b; d->c = c1.GetValue(); d->c2 = c2.GetValue();
}
LinearGradientBrush::LinearGradientBrush(const RectF &r, const Color &c1, const Color &c2, LinearGradientMode m)
{
	d = new Px;
	d->kind = r.IsEmptyArea() ? Px::NONE : Px::LINE;
	d->c = c1.GetValue(); d->c2 = c2.GetValue();
	d->a = PointF(r.X, r.Y);
	d->b = m == LinearGradientModeHorizontal ? PointF(r.GetRight(), r.Y) : PointF(r.X, r.GetBottom());
	if (m == LinearGradientModeForwardDiagonal || m == LinearGradientModeBackwardDiagonal) {
		// A cor do meio passa pelos outros dois cantos, mesmo num retângulo comprido.
		const float w = r.Width, h = r.Height, k = 2 * w * h / (w * w + h * h), s = m == LinearGradientModeForwardDiagonal ? 1.f : -1.f;
		d->a = PointF(s > 0 ? r.X : r.GetRight(), r.Y);
		d->b = PointF(d->a.X + s * h * k, d->a.Y + w * k);
	}
}
LinearGradientBrush::LinearGradientBrush(const RectF &r, const Color &c1, const Color &c2, REAL deg)
{
	d = new Px;
	d->kind = r.IsEmptyArea() ? Px::NONE : Px::LINE;
	d->c = c1.GetValue(); d->c2 = c2.GetValue();
	// A linha passa pelo meio e vai até onde os cantos alcançam.
	const float k = deg * 3.14159265f / 180, x = cosf(k), y = sinf(k), half = (fabsf(r.Width * x) + fabsf(r.Height * y)) / 2, mx = r.X + r.Width / 2, my = r.Y + r.Height / 2;
	d->a = PointF(mx - x * half, my - y * half);
	d->b = PointF(mx + x * half, my + y * half);
}
Status LinearGradientBrush::SetInterpolationColors(const Color *c, const REAL *at, INT n) { return d->Many(c, at, n); }
Status LinearGradientBrush::SetBlend(const REAL *f, const REAL *at, INT n) { return d->Blend(f, at, n); }
Status LinearGradientBrush::SetWrapMode(WrapMode w) { if (w == WrapModeClamp) return InvalidParameter; d->wrap = w; d->made.reset(); return Ok; }
PathGradientBrush::PathGradientBrush(const GraphicsPath *p) // só elipses, que é o que o app usa: outra forma não pinta e devolve erro
{
	d = new Px;
	d->kind = p && p->d->oval && !p->d->r.IsEmptyArea() ? Px::OVAL : Px::NONE;
	d->c = d->c2 = 0xFFFFFFFF;
	if (p) d->r = p->d->r;
}
Status PathGradientBrush::SetCenterColor(const Color &c) { d->c2 = c.GetValue(); d->made.reset(); return d->kind == Px::NONE ? NotImplemented : Ok; }
Status PathGradientBrush::SetCenterPoint(const PointF &p)
{
	if (d->kind == Px::NONE) return NotImplemented;
	d->a = PointF((p.X - d->r.X) * 2 / d->r.Width - 1, (p.Y - d->r.Y) * 2 / d->r.Height - 1);
	d->made.reset();
	return Ok;
}
Status PathGradientBrush::SetSurroundColors(const Color *c, INT *n)
{
	if (!c || !n || *n < 1) return InvalidParameter;
	if (*n > 1 || d->kind == Px::NONE) return NotImplemented;
	d->c = c[0].GetValue();
	d->made.reset();
	return Ok;
}
Status PathGradientBrush::SetBlend(const REAL *f, const REAL *at, INT n) { return d->Blend(f, at, n); }
Status PathGradientBrush::SetInterpolationColors(const Color *c, const REAL *at, INT n) { return d->Many(c, at, n); }

struct Pen::Px { Brush::Px b; REAL w = 1; LineCap from = LineCapFlat, to = LineCapFlat; LineJoin join = LineJoinMiter; std::vector<double> dash; };
Pen::Pen(const Color &c, REAL w) : d(new Px) { d->b.c = c.GetValue(); d->w = w; }
Pen::Pen(const Brush *b, REAL w) : d(new Px) { if (b && b->d) d->b = *b->d; else d->b.kind = Brush::Px::NONE; d->w = w; }
Pen::~Pen() { delete d; }
Status Pen::SetColor(const Color &c) { d->b = Brush::Px(); d->b.c = c.GetValue(); return Ok; }
Status Pen::SetWidth(REAL w) { d->w = w; return Ok; }
Status Pen::SetStartCap(LineCap c) { d->from = c; return c == LineCapTriangle ? NotImplemented : Ok; }
Status Pen::SetEndCap(LineCap c) { d->to = c; return c == LineCapTriangle ? NotImplemented : Ok; }
Status Pen::SetLineJoin(LineJoin j) { d->join = j; return Ok; }
Status Pen::SetDashPattern(const REAL *v, INT n)
{
	if (!v || n < 1) return InvalidParameter;
	for (int i = 0; i < n; i++) if (!(v[i] > 0)) return InvalidParameter;
	d->dash.assign(v, v + n);
	return Ok;
}
Status GraphicsPath::GetBounds(RectF *r, const Matrix *m, const Pen *p) const // pelos pontos de controle, como o original
{
	if (!r) return InvalidParameter;
	const M6 t = m ? Of(*m) : M6();
	double l = 1e300, u = 1e300, e = -1e300, b = -1e300;
	for (const Seg &s : d->v) for (int i = 0; i < (s.op == 'C' ? 6 : s.op == 'Z' ? 0 : 2); i += 2) {
		double x = s.x[i], y = s.x[i + 1];
		At(t, x, y);
		l = min(l, x); u = min(u, y); e = max(e, x); b = max(b, y);
	}
	if (l > e) { *r = RectF(); return Ok; }
	*r = RectF((REAL)l, (REAL)u, (REAL)(e - l), (REAL)(b - u));
	if (p) { const REAL k = p->d->w / 2 * (p->d->join == LineJoinMiter || p->d->join == LineJoinMiterClipped ? 10 : 1); r->Inflate(k, k); }
	return Ok;
}
INT GraphicsPath::GetPointCount() const { INT n = 0; for (const Seg &s : d->v) n += s.op == 'C' ? 3 : s.op == 'Z' ? 0 : 1; return n; }

// ---------- letra, família e formato ----------
PrivateFontCollection::PrivateFontCollection() {}
PrivateFontCollection::~PrivateFontCollection() {} // as letras ficam: o Cairo ainda pode estar usando
Status PrivateFontCollection::AddMemoryFont(const void *b, INT n) { return n > 0 && AddOwn(b, n) ? Ok : InvalidParameter; }
struct Kind { std::string name; LetraFt *f = nullptr; bool found = false; const char *lang = ""; }; // sem o nome pedido, f é a letra padrão
static Kind Look(const WCHAR *name, int weight, bool italic, bool privately)
{
	Kind k;
	k.name = Low(U8(name));
	std::lock_guard<std::recursive_mutex> q(ftLock);
	k.f = privately ? OwnFind(k.name, weight, italic) : Find(k.name, weight, italic);
	k.found = k.f;
	if (!k.f) k.f = Plain(weight, italic);
	// O mesmo sinal chinês tem desenho diferente em cada país: o nome da letra do Windows diz qual é.
	static const struct { const char *in, *lang; } L[] = {{"yu gothic", "ja"}, {"meiryo", "ja"}, {"malgun", "ko"}, {"yahei", "zh-cn"}, {"jhenghei", "zh-tw"}, {"nirmala", "hi"}};
	for (auto &l : L) if (k.name.find(l.in) != std::string::npos) k.lang = l.lang;
	return k;
}
struct FontFamily::Px { Kind k; std::wstring name; bool privately; };
FontFamily::FontFamily(const WCHAR *name, const FontCollection *c) : d(new Px{Look(name, 400, false, c), name ? name : L"", c != nullptr}) {}
FontFamily::~FontFamily() { delete d; }
BOOL FontFamily::IsAvailable() const { return d->k.found; }
Status FontFamily::GetLastStatus() const { return d->k.found ? Ok : GenericError; }
struct Font::Px { Kind k; REAL size; double em; bool bold, italic; };
static Font::Px *MakeFont(Kind k, REAL size, INT style, Unit u) { return new Font::Px{k, size, u == UnitPoint ? size * 96. / 72 : size, (style & FontStyleBold) != 0, (style & FontStyleItalic) != 0}; }
Font::Font(const WCHAR *name, REAL size, INT style, Unit u, const FontCollection *c) : d(MakeFont(Look(name, style & FontStyleBold ? 700 : 400, style & FontStyleItalic, c), size, style, u)) {}
Font::Font(const FontFamily *f, REAL size, INT style, Unit u) : d(MakeFont(f ? Look(f->d->name.c_str(), style & FontStyleBold ? 700 : 400, style & FontStyleItalic, f->d->privately) : Kind(), size, style, u)) {}
Font::~Font() { delete d; }
REAL Font::GetHeight(const Graphics *) const { return d->k.f ? (REAL)(d->em * d->k.f->line) : 0; }
REAL Font::GetSize() const { return d->size; }
BOOL Font::IsAvailable() const { return d->k.found; }
Status Font::GetLastStatus() const { return d->k.found ? Ok : GenericError; }

enum { TYPO_FIT = 4, LINE_LIMIT = 0x2000 };
struct StringFormat::Px { INT flags = 0; StringAlignment x = StringAlignmentNear, y = StringAlignmentNear; StringTrimming trim = StringTrimmingCharacter; bool tight = false; }; // tight: sem folga
StringFormat::StringFormat(INT flags) : d(new Px) { d->flags = flags; }
StringFormat::StringFormat(const StringFormat *f) : d(f ? new Px(*f->d) : new Px) {}
StringFormat::~StringFormat() { delete d; }
const StringFormat *StringFormat::GenericTypographic()
{
	static StringFormat *f = [] { auto *q = new StringFormat(TYPO_FIT | LINE_LIMIT | StringFormatFlagsNoClip); q->d->trim = StringTrimmingNone; q->d->tight = true; return q; }();
	return f;
}
const StringFormat *StringFormat::GenericDefault() { static StringFormat *f = new StringFormat; return f; }
Status StringFormat::SetAlignment(StringAlignment a) { d->x = a; return Ok; }
Status StringFormat::SetLineAlignment(StringAlignment a) { d->y = a; return Ok; }
Status StringFormat::SetFormatFlags(INT f) { d->flags = f; return Ok; }
INT StringFormat::GetFormatFlags() const { return d->flags; }
Status StringFormat::SetTrimming(StringTrimming t) { d->trim = t; return Ok; }

// ---------- arrumar o texto em linhas ----------
struct Gl { int at, len; LetraFt *f; unsigned id; float adv, dx, dy; int word; bool space, brk, glue, rtl; char32_t c = 0; }; // brk: a linha pode quebrar depois; glue: não separa do seguinte
struct Line { std::vector<Gl> g; double w = 0, x = 0; int end = 0; }; // w sem os espaços do fim; end: até onde do texto
struct Laid { std::vector<Line> l; double x = 0, y = 0, w = 0, h = 0, em = 0, asc = 0, line = 0, track = 1; int shown = 0, chars = 0; bool clip = false; };
static bool Rtl(char32_t c) { return (c >= 0x590 && c <= 0x8FF) || (c >= 0xFB1D && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFE); }
static bool Tied(char32_t c) { return Rtl(c) || (c >= 0x900 && c <= 0xDFF) || (c >= 0xE00 && c <= 0xEFF) || (c >= 0x1780 && c <= 0x17FF); } // as letras mudam conforme a vizinha
static bool Cjk(char32_t c) { return (c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7AF) || (c >= 0xF900 && c <= 0xFAFF) || (c >= 0xFF00 && c <= 0xFF60) || (c >= 0x20000 && c <= 0x3FFFF); }
static bool NoStart(char32_t c) { return wcschr(L"、。，．・：；？！」』）】〕》〉ーぁぃぅぇぉっゃゅょァィゥェォッャュョ,.!?:;)]}%…", (wchar_t)c) != nullptr; } // não começa linha
static bool Mute(char32_t c) { return c < 32 || (c >= 0x200B && c <= 0x200F) || (c >= 0x202A && c <= 0x202E) || (c >= 0x2060 && c <= 0x206F) || (c >= 0xFE00 && c <= 0xFE0F) || c == 0xFEFF || (c >= 0x7F && c < 0xA0); }
static char32_t Next(const WCHAR *s, int n, int &i, int &len)
{
	char32_t c = (char32_t)s[i];
	len = 1;
	if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && (char32_t)s[i + 1] >= 0xDC00 && (char32_t)s[i + 1] < 0xE000) { c = 0x10000 + ((c - 0xD800) << 10) + ((char32_t)s[i + 1] - 0xDC00); len = 2; } // par do Windows
	i += len;
	return c;
}
static LetraFt *Pick(const Kind &k, char32_t c, int weight, bool italic, Glyph &g)
{
	LetraFt *f = k.f;
	g = f->Get(c);
	if (!g.id && !Mute(c)) if (LetraFt *o = Other(c, weight, italic, k.lang)) { f = o; g = f->Get(c); }
	return f;
}
static bool Shape(const std::vector<std::pair<char32_t, int>> &w, int end, LetraFt *f, int word, std::vector<Gl> &o)
{
	void *font = f->Shape();
	if (!font) return false;
	HbApi &h = Hb();
	std::vector<uint32_t> t;
	bool rtl = false;
	for (auto &q : w) { t.push_back(q.first); rtl = rtl || Rtl(q.first); }
	void *b = h.buf();
	h.add(b, t.data(), (int)t.size(), 0, (int)t.size());
	h.guess(b);
	h.shape(font, b, nullptr, 0);
	unsigned n = 0, m = 0;
	HbInfo *in = h.info(b, &n);
	HbPos *p = h.pos(b, &m);
	const float u = f->ft->units_per_EM;
	for (unsigned i = 0; i < n && i < m; i++) { const int at = w[min((size_t)in[i].cluster, w.size() - 1)].second; o.push_back({at, 0, f, in[i].codepoint, p[i].xa / u, p[i].xo / u, p[i].yo / u, word, false, false, i + 1 < n, rtl}); }
	h.bufDel(b);
	if (n) o.back().len = 1;
	(void)end;
	return n > 0;
}
static bool Lay(const WCHAR *s, INT n, const Font::Px &f, const RectF &r, const StringFormat::Px &q, Laid &o)
{
	if (!f.k.f || !s) return false;
	if (n < 0) n = (INT)wcslen(s);
	std::lock_guard<std::recursive_mutex> lock(ftLock);
	const int weight = f.bold ? 700 : f.k.f->weight;
	o.em = f.em;
	o.asc = f.k.f->asc * f.em;
	o.line = f.k.f->line * f.em;
	o.track = q.tight ? 1 : 1.03; // sem GenericTypographic, o GDI+ solta um pouco as letras e deixa folga dos lados
	const double pad = q.tight ? 0 : f.em / 6, W = r.Width > 0 ? max(0., r.Width - 2 * pad) : 1e9, H = r.Height > 0 ? r.Height : 1e9;
	const bool wrap = !(q.flags & StringFormatFlagsNoWrap) && r.Width > 0;
	auto width = [&](const std::vector<Gl> &g, size_t a, size_t b) { while (b > a && g[b - 1].space) b--; double w = 0; for (; a < b; a++) w += g[a].adv; return w * o.em * o.track; };
	auto pair = [&](const std::vector<Gl> &g, size_t b) { return b && g[b - 1].c && g[b].c && g[b - 1].f == g[b].f ? g[b].f->Kern(g[b - 1].c, g[b].c) : 0.f; };
	auto squeeze = [&](std::vector<Gl> &g) { for (size_t b = 1; b < g.size(); b++) g[b - 1].adv += pair(g, b); };
	int word = 0;
	for (int i = 0; i < n && (double)o.l.size() * o.line < H;) { // um parágrafo por vez, e só os que aparecem
		std::vector<Gl> g;
		std::vector<std::pair<char32_t, int>> tie;
		auto flush = [&] {
			if (tie.empty()) return;
			word++;
			Glyph k{};
			LetraFt *a = f.k.f;
			for (auto &t : tie) if (Tied(t.first)) { a = Pick(f.k, t.first, weight, f.italic, k); break; }
			if (!Shape(tie, 0, a, word, g)) for (auto &t : tie) { LetraFt *b = Pick(f.k, t.first, weight, f.italic, k); g.push_back({t.second, 1, b, k.id, Mute(t.first) ? 0 : k.adv, 0, 0, word, false, false, false, false}); }
			tie.clear();
		};
		char32_t c = 0;
		while (i < n) {
			const int at = i;
			int len;
			c = Next(s, n, i, len);
			if (c == '\n') break;
			if (Tied(c) || (!tie.empty() && (c == 0x200C || c == 0x200D || (c >= 0x300 && c < 0x370)))) { tie.push_back({c, at}); continue; }
			flush();
			if (Mute(c)) continue; // tabulação também: nesta configuração ela não ocupa lugar
			Glyph k;
			LetraFt *a = Pick(f.k, c, weight, f.italic, k);
			const bool sp = c == ' ' || c == 0x3000, brk = sp || c == '-' || c == 0x2010 || c == 0x2013 || c == 0x2014 || Cjk(c);
			if (Cjk(c) && !g.empty() && !NoStart(c)) g.back().brk = true;
			if (NoStart(c) && !g.empty() && !g.back().space && Cjk(c)) g.back().brk = false;
			g.push_back({at, len, a, k.id, k.adv, 0, 0, sp || c < 0x80 && !iswalnum((wint_t)c) ? ++word : word, sp, brk, false, false, c});
		}
		flush();
		const int stop = i;
		size_t a = 0;
		do {
			size_t b = a, cut = 0;
			double w = 0, less = 0;
			bool tight = false; // a linha só cabe com os pares apertados
			if (!wrap) b = g.size();
			else for (; b < g.size(); b++) {
				const double x = g[b].adv * o.em * o.track;
				if (tight && b > a) less += pair(g, b) * o.em * o.track;
				if (!tight && !g[b].space && w + x > W + 1e-3) { tight = true; for (size_t k = a + 1; k <= b; k++) less += pair(g, k) * o.em * o.track; }
				if (!g[b].space && w + x + less > W + 1e-3) {
					if (cut > a) b = cut;
					else { size_t k = b; while (k > a && g[k - 1].glue) k--; if (k > a) b = k; else { b = max(b, a + 1); while (b < g.size() && g[b - 1].glue) b++; } } // a palavra sozinha não cabe: corta no meio
					break;
				}
				w += x;
				if (g[b].brk) cut = b + 1;
			}
			Line l;
			while (wrap && b < g.size() && g[b].space) b++; // os espaços da quebra ficam no fim da linha de cima
			l.g.assign(g.begin() + a, g.begin() + b);
			l.end = b < g.size() ? g[b].at : stop;
			l.w = width(l.g, 0, l.g.size());
			if (l.w > W + 1e-3) { squeeze(l.g); l.w = width(l.g, 0, l.g.size()); }
			o.l.push_back(std::move(l));
			a = b;
		} while (a < g.size() && (double)o.l.size() * o.line < H + o.line);
	}
	if (o.l.empty()) return true;
	// Quantas linhas aparecem: a última pode sair pela metade, menos quando o formato pede linhas inteiras.
	const double k = (H + 1e-3) / o.line;
	o.shown = (int)min((double)o.l.size(), max(1., q.flags & LINE_LIMIT ? floor(k) : ceil(k - 1e-3)));
	Glyph dots;
	LetraFt *df = Pick(f.k, 0x2026, weight, f.italic, dots);
	for (int i = 0; i < o.shown; i++) {
		Line &l = o.l[i];
		const bool more = i == o.shown - 1 && l.end < n && (i + 1 < (int)o.l.size());
		if (!(l.w > W + 1e-3 || more) || q.trim == StringTrimmingNone) continue;
		const bool ell = q.trim == StringTrimmingEllipsisCharacter || q.trim == StringTrimmingEllipsisWord;
		const double room = W - (ell ? dots.adv * o.em * o.track : 0);
		size_t b = 0;
		for (double w = 0; b < l.g.size() && (w += l.g[b].adv * o.em * o.track) <= room + 1e-3; b++) {}
		while (b > 0 && l.g[b - 1].glue) b--;
		if (q.trim == StringTrimmingEllipsisWord || q.trim == StringTrimmingWord) { size_t e = b; while (e > 0 && !l.g[e - 1].brk) e--; if (e) b = e; }
		if (b < l.g.size()) l.end = l.g[b].at;
		l.g.resize(b);
		while (!l.g.empty() && l.g.back().space) l.g.pop_back();
		if (ell) l.g.push_back({l.end, 0, df, dots.id, dots.adv, 0, 0, ++word, false, false, false, false});
		l.w = width(l.g, 0, l.g.size());
	}
	o.l.resize(o.shown);
	o.chars = o.l.back().end;
	for (Line &l : o.l) { // árabe e hebraico: as palavras seguidas trocam de lado
		for (size_t a = 0; a < l.g.size(); a++) {
			if (!l.g[a].rtl) continue;
			size_t b = a, e = a;
			for (; b < l.g.size() && (l.g[b].rtl || l.g[b].space); b++) if (l.g[b].rtl) e = b;
			std::vector<Gl> t;
			for (size_t z = e + 1; z > a;) { size_t y = z - 1; while (y > a && l.g[y - 1].word == l.g[z - 1].word) y--; t.insert(t.end(), l.g.begin() + y, l.g.begin() + z); z = y; }
			std::copy(t.begin(), t.end(), l.g.begin() + a);
			a = e;
		}
	}
	double left = 1e300, right = -1e300;
	const double all = o.shown * o.line, side = r.Width > 0 ? r.Width : 0;
	for (Line &l : o.l) {
		l.x = r.X + (q.x == StringAlignmentNear ? pad : q.x == StringAlignmentCenter ? (side - l.w) / 2 : side - pad - l.w);
		left = min(left, l.x - pad); right = max(right, l.x + l.w + pad);
	}
	const double tall = all + (q.tight ? 0 : f.em / 8), room = r.Height > 0 ? r.Height : 0;
	o.y = r.Y + (q.y == StringAlignmentNear ? 0 : q.y == StringAlignmentCenter ? (room - all) / 2 : room - all);
	o.x = left; o.w = right - left; o.h = tall;
	o.clip = !(q.flags & StringFormatFlagsNoClip) && ((r.Height > 0 && all > r.Height) || (r.Width > 0 && right - left > r.Width + .01));
	return true;
}
static const StringFormat::Px &Fmt(const StringFormat *f) { return *(f ? f : StringFormat::GenericDefault())->d; }
static Status Outline(GraphicsPath::Px &p, const Laid &o)
{
	std::lock_guard<std::recursive_mutex> lock(ftLock);
	struct Pen_ { GraphicsPath::Px *p; double x, y, k, cx, cy; } q{&p, 0, 0, 0, 0, 0};
	FT_Outline_Funcs fn{};
	fn.move_to = [](const FT_Vector *a, void *u) { auto &z = *(Pen_ *)u; z.p->Close(); z.p->To(z.cx = z.x + a->x * z.k, z.cy = z.y - a->y * z.k); return 0; };
	fn.line_to = [](const FT_Vector *a, void *u) { auto &z = *(Pen_ *)u; z.p->To(z.cx = z.x + a->x * z.k, z.cy = z.y - a->y * z.k); return 0; };
	fn.conic_to = [](const FT_Vector *c, const FT_Vector *a, void *u) {
		auto &z = *(Pen_ *)u;
		const double X = z.x + c->x * z.k, Y = z.y - c->y * z.k, x = z.x + a->x * z.k, y = z.y - a->y * z.k;
		z.p->Curve(z.cx + (X - z.cx) * 2 / 3, z.cy + (Y - z.cy) * 2 / 3, x + (X - x) * 2 / 3, y + (Y - y) * 2 / 3, x, y);
		z.cx = x; z.cy = y;
		return 0;
	};
	fn.cubic_to = [](const FT_Vector *c, const FT_Vector *e, const FT_Vector *a, void *u) {
		auto &z = *(Pen_ *)u;
		z.p->Curve(z.x + c->x * z.k, z.y - c->y * z.k, z.x + e->x * z.k, z.y - e->y * z.k, z.cx = z.x + a->x * z.k, z.cy = z.y - a->y * z.k);
		return 0;
	};
	bool bad = false;
	double y = o.y + o.asc;
	p.on = false;
	for (const Line &l : o.l) {
		double x = l.x;
		for (const Gl &g : l.g) {
			if (!FT_IS_SCALABLE(g.f->ft)) bad = true; // emoji colorido não tem contorno
			else if (!FT_Load_Glyph(g.f->ft, g.id, FT_LOAD_NO_SCALE) && g.f->ft->glyph->format == FT_GLYPH_FORMAT_OUTLINE) {
				q.k = o.em / g.f->ft->units_per_EM;
				q.x = x + g.dx * o.em; q.y = y - g.dy * o.em;
				FT_Outline_Decompose(&g.f->ft->glyph->outline, &fn, &q);
				p.Close();
			}
			x += g.adv * o.em * o.track;
		}
		y += o.line;
	}
	p.oval = false;
	return bad ? GenericError : Ok;
}
Status GraphicsPath::AddString(const WCHAR *s, INT n, const FontFamily *f, INT style, REAL em, const RectF &r, const StringFormat *sf)
{
	if (!s || !f) return InvalidParameter;
	Font q(f, em, style, UnitWorld);
	Laid o;
	if (!Lay(s, n, *q.d, r, Fmt(sf), o)) return GenericError;
	return Outline(*d, o);
}
Status GraphicsPath::AddString(const WCHAR *s, INT n, const FontFamily *f, INT style, REAL em, const PointF &at, const StringFormat *sf) { return AddString(s, n, f, style, em, RectF(at.X, at.Y, 0, 0), sf); }

// ---------- recorte ----------
// Fica em pontos da tela, como no GDI+: mudar a escala depois não mexe nele. Um retângulo inteiro e, se houver, formas.
struct Clip {
	bool any = false; // há retângulo
	int l = 0, t = 0, r = 0, b = 0;
	struct Shape { std::shared_ptr<cairo_path_t> p; bool alt, soft; };
	std::vector<Shape> s;
	void And(int L, int T, int R, int B)
	{
		if (any) { L = max(L, l); T = max(T, t); R = min(R, r); B = min(B, b); }
		any = true; l = L; t = T; r = max(L, R); b = max(T, B);
	}
};
struct Region::Px { Clip c; };
Region::Region() : d(new Px) {}
Region::~Region() { delete d; }

// ---------- o desenho ----------
struct State { M6 m; Clip clip; SmoothingMode smooth = SmoothingModeNone; PixelOffsetMode off = PixelOffsetModeDefault; InterpolationMode inter = InterpolationModeBilinear; CompositingMode mix = CompositingModeSourceOver; TextRenderingHint text = TextRenderingHintSystemDefault; };
struct Graphics::Px {
	cairo_t *c = nullptr;
	cairo_surface_t *s = nullptr;
	HDC dc = nullptr;
	State now;
	std::vector<State> kept;
	bool Half() const { return now.off == PixelOffsetModeHalf || now.off == PixelOffsetModeHighQuality; }
	bool Soft() const { return now.smooth == SmoothingModeAntiAlias || now.smooth == SmoothingModeHighQuality; }
	// No padrão antigo o meio do ponto fica no número inteiro; no Cairo fica no ,5.
	M6 Dev() const { return Half() ? now.m : Mul(now.m, Move(.5, .5)); }
	double Scale() const { return sqrt(fabs(now.m.v[0] * now.m.v[3] - now.m.v[1] * now.m.v[2])); }
	cairo_filter_t Filter(double grow = 1) const // grow: quanto a imagem cresce na tela
	{
		switch (now.inter) {
		case InterpolationModeNearestNeighbor: return CAIRO_FILTER_NEAREST;
		case InterpolationModeHighQuality: case InterpolationModeHighQualityBicubic: return grow < 1 ? CAIRO_FILTER_BEST : CAIRO_FILTER_BILINEAR; // ao aumentar, o melhor do Cairo deixa os pontos quadrados
		case InterpolationModeHighQualityBilinear: case InterpolationModeBicubic: return CAIRO_FILTER_GOOD;
		default: return CAIRO_FILTER_BILINEAR;
		}
	}
	bool Begin()
	{
		M6 q;
		if (!c || !Inv(now.m, q)) return false;
		const cairo_matrix_t m = Cm(Dev());
		cairo_set_matrix(c, &m);
		cairo_new_path(c);
		cairo_set_antialias(c, Soft() ? CAIRO_ANTIALIAS_DEFAULT : CAIRO_ANTIALIAS_NONE);
		cairo_set_operator(c, now.mix == CompositingModeSourceCopy ? CAIRO_OPERATOR_SOURCE : CAIRO_OPERATOR_OVER);
		return true;
	}
	void Reclip()
	{
		if (!c) return;
		cairo_reset_clip(c);
		cairo_identity_matrix(c);
		cairo_new_path(c);
		if (now.clip.any) { cairo_rectangle(c, now.clip.l, now.clip.t, now.clip.r - now.clip.l, now.clip.b - now.clip.t); cairo_clip(c); }
		for (auto &q : now.clip.s) {
			cairo_append_path(c, q.p.get());
			cairo_set_fill_rule(c, q.alt ? CAIRO_FILL_RULE_EVEN_ODD : CAIRO_FILL_RULE_WINDING);
			cairo_set_antialias(c, q.soft ? CAIRO_ANTIALIAS_DEFAULT : CAIRO_ANTIALIAS_NONE);
			cairo_clip(c);
		}
	}
	Status Done()
	{
		const cairo_status_t s = cairo_status(c);
		return s == CAIRO_STATUS_SUCCESS ? Ok : s == CAIRO_STATUS_NO_MEMORY ? OutOfMemory : GenericError;
	}
	Status Fill(const Brush *b, FillMode f = FillModeAlternate)
	{
		cairo_pattern_t *p = b && b->d ? b->d->Get(Filter(), Half()) : nullptr;
		if (!p) return InvalidParameter;
		cairo_set_source(c, p);
		cairo_set_fill_rule(c, f == FillModeAlternate ? CAIRO_FILL_RULE_EVEN_ODD : CAIRO_FILL_RULE_WINDING);
		cairo_fill(c);
		return Done();
	}
	Status Line(const Pen *q)
	{
		cairo_pattern_t *p = q ? q->d->b.Get(Filter(), Half()) : nullptr;
		if (!p) return InvalidParameter;
		const Pen::Px &e = *q->d;
		const double k1 = Scale(), w = e.dash.empty() && e.w * k1 <= 1.5 ? 1 / k1 : max((double)e.w, 1 / k1); // como no GDI+: até um ponto e meio da tela, a linha cheia sai com um ponto só
		cairo_set_source(c, p);
		cairo_set_line_width(c, w);
		// Com tracinhos, a ponta de cada um é reta. Pontas diferentes nos dois lados: vale a mais redonda.
		const LineCap k = e.dash.empty() ? max(e.from, e.to) : LineCapFlat;
		cairo_set_line_cap(c, k == LineCapRound ? CAIRO_LINE_CAP_ROUND : k == LineCapSquare ? CAIRO_LINE_CAP_SQUARE : CAIRO_LINE_CAP_BUTT);
		cairo_set_line_join(c, e.join == LineJoinRound ? CAIRO_LINE_JOIN_ROUND : e.join == LineJoinBevel ? CAIRO_LINE_JOIN_BEVEL : CAIRO_LINE_JOIN_MITER);
		cairo_set_miter_limit(c, 10);
		std::vector<double> dash = e.dash;
		for (double &d : dash) d *= w;
		cairo_set_dash(c, dash.data(), (int)dash.size(), 0);
		cairo_stroke(c);
		return Done();
	}
	Status Picture(Image::Px &i, const M6 &t, double sx, double sy, double sw, double sh, WrapMode w); // t: da imagem para o desenho
	Status Shape(Clip::Shape q, CombineMode m);
};
Graphics::Graphics(HDC h) : d(new Px) { d->dc = h; if (cairo_surface_t *s = PxSuperficie(h)) { d->s = cairo_surface_reference(s); d->c = cairo_create(s); } }
Graphics::Graphics(Image *i) : d(new Px) { if (i && i->d && i->d->s) { d->s = cairo_surface_reference(i->d->s); d->c = cairo_create(d->s); } }
Graphics::~Graphics()
{
	if (d->c) { Flush(); cairo_destroy(d->c); cairo_surface_destroy(d->s); }
	delete d;
}
void Graphics::Flush(FlushIntention) { if (!d->c) return; cairo_surface_flush(d->s); if (d->dc) PxSuperficieMudou(d->dc); }
Status Graphics::SetSmoothingMode(SmoothingMode m) { d->now.smooth = m; return Ok; }
Status Graphics::SetPixelOffsetMode(PixelOffsetMode m) { d->now.off = m; return Ok; }
Status Graphics::SetInterpolationMode(InterpolationMode m) { d->now.inter = m; return Ok; }
Status Graphics::SetCompositingMode(CompositingMode m) { d->now.mix = m; return Ok; }
Status Graphics::SetTextRenderingHint(TextRenderingHint h) { d->now.text = h; return Ok; }
GraphicsState Graphics::Save() { d->kept.push_back(d->now); return (GraphicsState)d->kept.size(); }
Status Graphics::Restore(GraphicsState s)
{
	if (!s || s > d->kept.size()) return InvalidParameter;
	d->now = d->kept[s - 1];
	d->kept.resize(s - 1);
	d->Reclip();
	return Ok;
}
Status Graphics::ResetTransform() { d->now.m = M6(); return Ok; }
Status Graphics::TranslateTransform(REAL x, REAL y, MatrixOrder o) { return Put(d->now.m, Move(x, y), o); }
Status Graphics::ScaleTransform(REAL x, REAL y, MatrixOrder o) { if (!x || !y) return InvalidParameter; return Put(d->now.m, Grow(x, y), o); }
Status Graphics::RotateTransform(REAL deg, MatrixOrder o) { return Put(d->now.m, Turn(deg), o); }
Status Graphics::MultiplyTransform(const Matrix *m, MatrixOrder o) { return m ? Put(d->now.m, Of(*m), o) : InvalidParameter; }
Status Graphics::SetTransform(const Matrix *m) { if (!m) return InvalidParameter; d->now.m = Of(*m); return Ok; }
Status Graphics::GetTransform(Matrix *m) const { if (!m) return InvalidParameter; memcpy(m->m, d->now.m.v, sizeof m->m); return Ok; }
Status Graphics::Px::Shape(Clip::Shape q, CombineMode m)
{
	if (m != CombineModeReplace && m != CombineModeIntersect) return NotImplemented;
	if (m == CombineModeReplace) now.clip = Clip();
	now.clip.s.push_back(q);
	Reclip();
	return Done();
}
Status Graphics::SetClip(const RectF &r, CombineMode m)
{
	if (!d->c) return WrongState;
	if (m != CombineModeReplace && m != CombineModeIntersect) return NotImplemented;
	const M6 t = d->Dev();
	if (t.v[1] || t.v[2]) { GraphicsPath p; p.AddRectangle(r); return SetClip(&p, m); }
	double x = r.X, y = r.Y, X = r.GetRight(), Y = r.GetBottom();
	At(t, x, y); At(t, X, Y);
	if (x > X) std::swap(x, X);
	if (y > Y) std::swap(y, Y);
	auto px = [](double v) { return (int)ceil(max(-1e6, min(1e6, v)) - .5 - 1e-6); }; // vale o ponto cujo meio está dentro
	if (m == CombineModeReplace) d->now.clip = Clip();
	d->now.clip.And(px(x), px(y), px(X), px(Y));
	d->Reclip();
	return d->Done();
}
Status Graphics::SetClip(const GraphicsPath *p, CombineMode m)
{
	if (!d->c || !p) return InvalidParameter;
	if (!d->Begin()) return GenericError;
	Emit(d->c, *p->d);
	cairo_identity_matrix(d->c);
	std::shared_ptr<cairo_path_t> q(cairo_copy_path(d->c), cairo_path_destroy);
	return d->Shape({q, p->d->fill == FillModeAlternate, d->Soft()}, m);
}
Status Graphics::SetClip(const Region *r, CombineMode m)
{
	if (!d->c || !r) return InvalidParameter;
	const Clip &q = r->d->c;
	if (m == CombineModeReplace) d->now.clip = q;
	else if (m == CombineModeIntersect) { if (q.any) d->now.clip.And(q.l, q.t, q.r, q.b); d->now.clip.s.insert(d->now.clip.s.end(), q.s.begin(), q.s.end()); }
	else return NotImplemented;
	d->Reclip();
	return d->Done();
}
Status Graphics::ResetClip() { d->now.clip = Clip(); d->Reclip(); return Ok; }
Status Graphics::GetClip(Region *r) const { if (!r) return InvalidParameter; r->d->c = d->now.clip; return Ok; }
Status Graphics::GetClipBounds(RectF *r) const
{
	M6 q;
	if (!r || !d->c || !Inv(d->Dev(), q)) return InvalidParameter;
	double l = 0, t = 0, e = 0, b = 0;
	if (d->now.clip.s.empty() && !d->now.clip.any) { *r = RectF(-4194304, -4194304, 8388608, 8388608); return Ok; }
	cairo_identity_matrix(d->c);
	cairo_clip_extents(d->c, &l, &t, &e, &b);
	double x[] = {l, e, l, e}, y[] = {t, t, b, b};
	for (int i = 0; i < 4; i++) At(q, x[i], y[i]);
	const double X = *std::min_element(x, x + 4), Y = *std::min_element(y, y + 4);
	*r = RectF((REAL)X, (REAL)Y, (REAL)(*std::max_element(x, x + 4) - X), (REAL)(*std::max_element(y, y + 4) - Y));
	return Ok;
}
Status Graphics::Clear(const Color &c)
{
	if (!d->c) return WrongState;
	cairo_set_operator(d->c, CAIRO_OPERATOR_SOURCE);
	cairo_set_source_rgba(d->c, c.GetR() / 255., c.GetG() / 255., c.GetB() / 255., c.GetA() / 255.);
	cairo_paint(d->c);
	return d->Done();
}
// Quanto a letra cobre de cada ponto vira a força dele por esta curva, medida no GDI+: sem ela, o texto pequeno sai mais grosso.
static const BYTE *Force()
{
	static const std::vector<BYTE> t = [] {
		static const double v[] = {0, .7, 1.6, 2.3, 3.3, 4, 4.9, 5.8, 6.7, 7.6, 8.7, 9.8, 10.9, 12.2, 13.7, 16};
		std::vector<BYTE> o(256);
		for (int i = 0; i < 256; i++) { const double x = i / 17.; const int k = min(14, (int)x); o[i] = (BYTE)lround((v[k] + (v[k + 1] - v[k]) * (x - k)) / 16 * 255); }
		return o;
	}();
	return t.data();
}
#define PX_PRONTO if (!d->Begin()) return d->c ? GenericError : WrongState
Status Graphics::DrawLine(const Pen *p, REAL x1, REAL y1, REAL x2, REAL y2) { const PointF v[] = {{x1, y1}, {x2, y2}}; return DrawLines(p, v, 2); }
Status Graphics::DrawLines(const Pen *p, const PointF *v, INT n)
{
	if (!v || n < 2) return InvalidParameter;
	PX_PRONTO;
	for (int i = 0; i < n; i++) cairo_line_to(d->c, v[i].X, v[i].Y);
	return d->Line(p);
}
Status Graphics::DrawPolygon(const Pen *p, const PointF *v, INT n) { GraphicsPath g; const Status s = g.AddPolygon(v, n); return s ? s : DrawPath(p, &g); }
Status Graphics::DrawBezier(const Pen *p, REAL x1, REAL y1, REAL x2, REAL y2, REAL x3, REAL y3, REAL x4, REAL y4) { GraphicsPath g; g.AddBezier(x1, y1, x2, y2, x3, y3, x4, y4); return DrawPath(p, &g); }
Status Graphics::DrawCurve(const Pen *p, const PointF *v, INT n) // passa por todos os pontos, com a tensão de fábrica (0,5)
{
	if (!v || n < 2) return InvalidParameter;
	GraphicsPath g;
	auto pull = [&](int i) { const PointF &a = v[std::max(0, i - 1)], &b = v[std::min(n - 1, i + 1)]; return PointF((b.X - a.X) / 6, (b.Y - a.Y) / 6); };
	for (int i = 0; i + 1 < n; i++) { const PointF a = pull(i), b = pull(i + 1); g.AddBezier(v[i].X, v[i].Y, v[i].X + a.X, v[i].Y + a.Y, v[i + 1].X - b.X, v[i + 1].Y - b.Y, v[i + 1].X, v[i + 1].Y); }
	return DrawPath(p, &g);
}
Status Graphics::DrawArc(const Pen *p, REAL x, REAL y, REAL w, REAL h, REAL from, REAL sweep) { GraphicsPath g; const Status s = g.AddArc(x, y, w, h, from, sweep); return s ? s : DrawPath(p, &g); }
Status Graphics::DrawEllipse(const Pen *p, REAL x, REAL y, REAL w, REAL h) { GraphicsPath g; g.AddEllipse(x, y, w, h); return DrawPath(p, &g); }
Status Graphics::DrawRectangle(const Pen *p, const RectF &r) { GraphicsPath g; g.AddRectangle(r); return DrawPath(p, &g); }
Status Graphics::DrawPath(const Pen *p, const GraphicsPath *g)
{
	if (!g) return InvalidParameter;
	PX_PRONTO;
	Emit(d->c, *g->d);
	return d->Line(p);
}
Status Graphics::FillRectangle(const Brush *b, REAL x, REAL y, REAL w, REAL h)
{
	if (!(w > 0 && h > 0)) return Ok; // o GDI+ também não pinta nada
	PX_PRONTO;
	cairo_rectangle(d->c, x, y, w, h);
	return d->Fill(b);
}
Status Graphics::FillPie(const Brush *b, const RectF &r, REAL from, REAL sweep)
{
	if (r.IsEmptyArea()) return Ok;
	const float k = from * 3.14159265f / 180, x = r.X + r.Width / 2, y = r.Y + r.Height / 2;
	GraphicsPath g;
	g.AddLine(x, y, x + cosf(k) * r.Width / 2, y + sinf(k) * r.Height / 2);
	g.AddArc(r, from, sweep);
	g.CloseFigure();
	return FillPath(b, &g);
}
Status Graphics::FillEllipse(const Brush *b, REAL x, REAL y, REAL w, REAL h) { if (!(w > 0 && h > 0)) return Ok; GraphicsPath g; g.AddEllipse(x, y, w, h); return FillPath(b, &g); }
Status Graphics::FillPolygon(const Brush *b, const PointF *v, INT n) { GraphicsPath g; const Status s = g.AddPolygon(v, n); return s ? s : FillPath(b, &g); }
Status Graphics::FillPath(const Brush *b, const GraphicsPath *g)
{
	if (!g) return InvalidParameter;
	PX_PRONTO;
	Emit(d->c, *g->d);
	return d->Fill(b, g->d->fill);
}
Status Graphics::Px::Picture(Image::Px &i, const M6 &t, double sx, double sy, double sw, double sh, WrapMode w)
{
	M6 q;
	if (!Inv(t, q)) return Ok; // achatada: não aparece
	if (!Begin()) return c ? GenericError : WrongState;
	const M6 all = Mul(t, now.m);
	cairo_surface_t *from = i.s;
	cairo_surface_flush(from);
	cairo_pattern_t *p = cairo_pattern_create_for_surface(from);
	if (!Half()) q = Mul(q, Move(.5, .5));
	const cairo_matrix_t m = Cm(q);
	cairo_pattern_set_matrix(p, &m);
	const bool same = all.v[0] == 1 && all.v[3] == 1 && !all.v[1] && !all.v[2] && fabs(all.v[4] - round(all.v[4])) < 1e-4 && fabs(all.v[5] - round(all.v[5])) < 1e-4;
	cairo_pattern_set_filter(p, same ? CAIRO_FILTER_NEAREST : Filter(sqrt(fabs(all.v[0] * all.v[3] - all.v[1] * all.v[2])))); // ponto por ponto: cópia exata
	cairo_pattern_set_extend(p, w == WrapModeTile ? CAIRO_EXTEND_REPEAT : w == WrapModeClamp ? CAIRO_EXTEND_PAD : CAIRO_EXTEND_REFLECT);
	double x[] = {sx, sx + sw, sx + sw, sx}, y[] = {sy, sy, sy + sh, sy + sh};
	if (!Half()) { M6 z; Inv(now.m, z); cairo_matrix_t e = Cm(now.m); cairo_set_matrix(c, &e); } // a borda cai no ponto inteiro; só a amostra anda meio ponto
	for (int k = 0; k < 4; k++) { At(t, x[k], y[k]); cairo_line_to(c, x[k], y[k]); }
	cairo_close_path(c);
	if (!Half()) { cairo_matrix_t e = Cm(Dev()); cairo_set_matrix(c, &e); }
	cairo_set_source(c, p);
	cairo_fill(c);
	cairo_pattern_destroy(p);
	return Done();
}
Status Graphics::DrawImage(Image *i, REAL x, REAL y) { return DrawImage(i, x, y, (REAL)(i ? i->GetWidth() : 0), (REAL)(i ? i->GetHeight() : 0)); }
Status Graphics::DrawImage(Image *i, REAL x, REAL y, REAL w, REAL h) { return DrawImage(i, RectF(x, y, w, h), 0, 0, (REAL)(i ? i->GetWidth() : 0), (REAL)(i ? i->GetHeight() : 0), UnitPixel); }
Status Graphics::DrawImage(Image *i, const PointF *at, INT n)
{
	if (!i || !i->d || !i->d->s || !at) return InvalidParameter;
	if (n != 3) return NotImplemented;
	const double w = i->d->w, h = i->d->h;
	const M6 t{{(at[1].X - at[0].X) / w, (at[1].Y - at[0].Y) / w, (at[2].X - at[0].X) / h, (at[2].Y - at[0].Y) / h, at[0].X, at[0].Y}};
	return d->Picture(*i->d, t, 0, 0, w, h, WrapModeClamp);
}
Status Graphics::DrawImage(Image *i, const RectF &to, REAL sx, REAL sy, REAL sw, REAL sh, Unit u, const ImageAttributes *a)
{
	if (!i || !i->d || !i->d->s || !sw || !sh) return InvalidParameter;
	if (u != UnitPixel) return NotImplemented;
	const double kx = to.Width / (double)sw, ky = to.Height / (double)sh;
	return d->Picture(*i->d, {{kx, 0, 0, ky, to.X - sx * kx, to.Y - sy * ky}}, sx, sy, sw, sh, a ? a->d->wrap : WrapModeClamp);
}
Status Graphics::DrawString(const WCHAR *s, INT n, const Font *f, const RectF &r, const StringFormat *sf, const Brush *b)
{
	if (!s || !f || !b || !b->d) return InvalidParameter;
	Laid o;
	if (!Lay(s, n, *f->d, r, Fmt(sf), o)) return GenericError;
	PX_PRONTO;
	cairo_pattern_t *p = b->d->Get(d->Filter(), d->Half());
	if (!p) return InvalidParameter;
	cairo_t *c = d->c;
	cairo_save(c);
	cairo_matrix_t m = Cm(d->now.m);
	cairo_set_matrix(c, &m);
	if (o.clip) { cairo_rectangle(c, r.X, r.Y, r.Width > 0 ? r.Width : 1e6, r.Height > 0 ? r.Height : 1e6); cairo_clip(c); }
	cairo_set_source(c, p);
	// O GDI+ põe a letra meio ponto antes quando o meio do ponto é ,5, e arredonda a altura dela para pontos inteiros da tela.
	double asc = o.asc;
	const M6 &t = d->now.m;
	if (!t.v[1] && !t.v[2] && t.v[3] > 0) asc = round(o.asc * t.v[3]) / t.v[3];
	if (d->Half()) { const M6 z = Mul(t, Move(-.5, -.5)); m = Cm(z); cairo_set_matrix(c, &m); }
	static cairo_font_options_t *opt[2] = {};
	static std::once_flag once;
	std::call_once(once, [] { for (int i = 0; i < 2; i++) { opt[i] = cairo_font_options_create(); cairo_font_options_set_hint_style(opt[i], CAIRO_HINT_STYLE_NONE); cairo_font_options_set_hint_metrics(opt[i], CAIRO_HINT_METRICS_OFF); cairo_font_options_set_antialias(opt[i], i ? CAIRO_ANTIALIAS_NONE : CAIRO_ANTIALIAS_GRAY); } });
	const bool hard = d->now.text == TextRenderingHintSingleBitPerPixel || d->now.text == TextRenderingHintSingleBitPerPixelGridFit;
	cairo_set_operator(c, CAIRO_OPERATOR_OVER);
	cairo_set_font_options(c, opt[hard]);
	// As letras vão primeiro para uma máscara do tamanho do texto, onde a curva é aplicada. Só o pedaço que vai aparecer.
	double bx[4] = {o.x - o.em, o.x + o.w + o.em, o.x - o.em, o.x + o.w + o.em}, by[4] = {o.y - o.em / 2, o.y - o.em / 2, o.y + o.h + o.em / 2, o.y + o.h + o.em / 2}, cl, ct, cr, cb;
	cairo_identity_matrix(c);
	cairo_clip_extents(c, &cl, &ct, &cr, &cb);
	cairo_set_matrix(c, &m);
	for (int i = 0; i < 4; i++) cairo_matrix_transform_point(&m, &bx[i], &by[i]);
	const int L = (int)floor(max(cl, *std::min_element(bx, bx + 4))), T = (int)floor(max(ct, *std::min_element(by, by + 4)));
	const int W = (int)ceil(min(cr, *std::max_element(bx, bx + 4))) - L, H = (int)ceil(min(cb, *std::max_element(by, by + 4))) - T;
	if (W < 1 || H < 1) { cairo_restore(c); return d->Done(); }
	static thread_local std::vector<BYTE> mem;
	const int stride = cairo_format_stride_for_width(CAIRO_FORMAT_A8, W);
	mem.assign((size_t)stride * H, 0);
	cairo_surface_t *as = cairo_image_surface_create_for_data(mem.data(), CAIRO_FORMAT_A8, W, H, stride);
	cairo_t *a = cairo_create(as);
	cairo_translate(a, -L, -T);
	cairo_transform(a, &m);
	cairo_set_font_options(a, opt[hard]);
	LetraFt *was = nullptr;
	std::vector<cairo_glyph_t> v;
	auto put = [&] {
		if (!v.empty()) if (cairo_font_face_t *q = was->Cairo(f->d->bold)) { // emoji colorido vai direto, com as cores dele
			cairo_t *to = FT_HAS_COLOR(was->ft) ? c : a;
			cairo_set_font_face(to, q);
			cairo_set_font_size(to, o.em);
			cairo_show_glyphs(to, v.data(), (int)v.size());
		}
		v.clear();
	};
	double y = o.y + asc;
	for (const Line &l : o.l) {
		double x = l.x;
		for (const Gl &g : l.g) {
			if (g.f != was) { put(); was = g.f; }
			if (!g.space) v.push_back({g.id, x + g.dx * o.em, y - g.dy * o.em});
			x += g.adv * o.em * o.track;
		}
		y += o.line;
	}
	put();
	cairo_destroy(a);
	cairo_surface_flush(as);
	const BYTE *k = Force();
	for (BYTE &q : mem) if (q) q = k[q];
	cairo_surface_mark_dirty(as);
	cairo_identity_matrix(c);
	cairo_mask_surface(c, as, L, T);
	cairo_surface_destroy(as);
	cairo_restore(c);
	return d->Done();
}
Status Graphics::DrawString(const WCHAR *s, INT n, const Font *f, const PointF &p, const StringFormat *sf, const Brush *b) { return DrawString(s, n, f, RectF(p.X, p.Y, 0, 0), sf, b); }
Status Graphics::MeasureString(const WCHAR *s, INT n, const Font *f, const RectF &r, const StringFormat *sf, RectF *out, INT *chars, INT *lines) const
{
	if (!s || !f || !out) return InvalidParameter;
	Laid o;
	*out = RectF();
	if (chars) *chars = 0;
	if (lines) *lines = 0;
	const StringFormat::Px &q = Fmt(sf);
	if (!Lay(s, n, *f->d, r, q, o)) return GenericError;
	if (o.l.empty()) return Ok; // texto vazio: tudo zero, como no original
	*out = RectF((REAL)o.x, (REAL)o.y, (REAL)o.w, (REAL)o.h);
	if (!(q.flags & StringFormatFlagsNoClip)) { // o que passa do retângulo não aparece, então não conta
		if (r.Width > 0) { const REAL e = min(out->GetRight(), r.GetRight()); out->X = max(out->X, r.X); out->Width = e - out->X; }
		if (r.Height > 0) { const REAL e = min(out->GetBottom(), r.GetBottom()); out->Y = max(out->Y, r.Y); out->Height = e - out->Y; }
	}
	if (chars) *chars = o.chars;
	if (lines) *lines = o.shown;
	return Ok;
}
Status Graphics::MeasureString(const WCHAR *s, INT n, const Font *f, const PointF &p, const StringFormat *sf, RectF *out) const { return MeasureString(s, n, f, RectF(p.X, p.Y, 0, 0), sf, out); }

Status GdiplusStartup(ULONG_PTR *token, const GdiplusStartupInput *in, void *)
{
	if (!token || !in || in->GdiplusVersion != 1) return InvalidParameter;
	*token = 1;
	return Ft() ? Ok : GenericError;
}
void GdiplusShutdown(ULONG_PTR) {} // as letras ficam até o programa fechar
}
