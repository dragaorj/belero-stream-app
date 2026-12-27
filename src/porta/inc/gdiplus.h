// gdip.cpp: o GDI+ que o app usa, sobre Cairo e FreeType. Mesmas contas e mesmos padrões do original:
//  - Graphics começa em SmoothingModeNone, InterpolationModeBilinear, PixelOffsetModeDefault (metade de pixel: PixelOffsetModeHalf);
//  - a ordem das transformações é MatrixOrderPrepend; o traço da caneta fica no centro da linha;
//  - PARGB guarda a cor já multiplicada pela transparência (igual ao CAIRO_FORMAT_ARGB32), ARGB não.
#pragma once
#include "windows.h"
namespace Gdiplus {
typedef float REAL;
typedef DWORD ARGB;
typedef int PixelFormat;
#define PixelFormat32bppRGB 0x22009
#define PixelFormat32bppARGB 0x26200A
#define PixelFormat32bppPARGB 0xE200B
#define PropertyTagOrientation 0x0112
enum Status { Ok, GenericError, InvalidParameter, OutOfMemory, ObjectBusy, InsufficientBuffer, NotImplemented, Win32Error, WrongState, Aborted, FileNotFound };
enum Unit { UnitWorld, UnitDisplay, UnitPixel, UnitPoint };
enum FillMode { FillModeAlternate, FillModeWinding };
enum SmoothingMode { SmoothingModeDefault, SmoothingModeHighSpeed, SmoothingModeHighQuality, SmoothingModeNone, SmoothingModeAntiAlias };
enum PixelOffsetMode { PixelOffsetModeDefault, PixelOffsetModeHighSpeed, PixelOffsetModeHighQuality, PixelOffsetModeNone, PixelOffsetModeHalf };
enum InterpolationMode { InterpolationModeDefault, InterpolationModeLowQuality, InterpolationModeHighQuality, InterpolationModeBilinear, InterpolationModeBicubic, InterpolationModeNearestNeighbor, InterpolationModeHighQualityBilinear, InterpolationModeHighQualityBicubic };
enum CompositingMode { CompositingModeSourceOver, CompositingModeSourceCopy };
enum TextRenderingHint { TextRenderingHintSystemDefault, TextRenderingHintSingleBitPerPixelGridFit, TextRenderingHintSingleBitPerPixel, TextRenderingHintAntiAliasGridFit, TextRenderingHintAntiAlias, TextRenderingHintClearTypeGridFit };
enum FlushIntention { FlushIntentionFlush, FlushIntentionSync };
enum CombineMode { CombineModeReplace, CombineModeIntersect, CombineModeUnion, CombineModeXor, CombineModeExclude, CombineModeComplement };
enum LineCap { LineCapFlat, LineCapSquare, LineCapRound, LineCapTriangle };
enum LineJoin { LineJoinMiter, LineJoinBevel, LineJoinRound, LineJoinMiterClipped };
enum WrapMode { WrapModeTile, WrapModeTileFlipX, WrapModeTileFlipY, WrapModeTileFlipXY, WrapModeClamp };
enum LinearGradientMode { LinearGradientModeHorizontal, LinearGradientModeVertical, LinearGradientModeForwardDiagonal, LinearGradientModeBackwardDiagonal };
enum MatrixOrder { MatrixOrderPrepend, MatrixOrderAppend };
enum FontStyle { FontStyleRegular = 0, FontStyleBold = 1, FontStyleItalic = 2 };
enum StringAlignment { StringAlignmentNear, StringAlignmentCenter, StringAlignmentFar };
enum StringTrimming { StringTrimmingNone, StringTrimmingCharacter, StringTrimmingWord, StringTrimmingEllipsisCharacter, StringTrimmingEllipsisWord };
enum StringFormatFlags { StringFormatFlagsNoWrap = 0x1000, StringFormatFlagsNoClip = 0x4000 };
enum ImageLockMode { ImageLockModeRead = 1, ImageLockModeWrite = 2 };
enum RotateFlipType { RotateNoneFlipNone, Rotate90FlipNone, Rotate180FlipNone, Rotate270FlipNone, RotateNoneFlipX, Rotate90FlipX, Rotate180FlipX, Rotate270FlipX };
typedef DWORD GraphicsState;

// ---------- medidas e cores (prontos aqui) ----------
class SizeF { public: REAL Width = 0, Height = 0; SizeF() {} SizeF(REAL w, REAL h) : Width(w), Height(h) {} };
class PointF {
public:
	REAL X = 0, Y = 0;
	PointF() {}
	PointF(REAL x, REAL y) : X(x), Y(y) {}
	PointF operator+(const PointF &p) const { return PointF(X + p.X, Y + p.Y); }
	PointF operator-(const PointF &p) const { return PointF(X - p.X, Y - p.Y); }
	BOOL Equals(const PointF &p) const { return X == p.X && Y == p.Y; }
};
class Rect {
public:
	INT X = 0, Y = 0, Width = 0, Height = 0;
	Rect() {}
	Rect(INT x, INT y, INT w, INT h) : X(x), Y(y), Width(w), Height(h) {}
	INT GetLeft() const { return X; }
	INT GetTop() const { return Y; }
	INT GetRight() const { return X + Width; }
	INT GetBottom() const { return Y + Height; }
};
class RectF {
public:
	REAL X = 0, Y = 0, Width = 0, Height = 0;
	RectF() {}
	RectF(REAL x, REAL y, REAL w, REAL h) : X(x), Y(y), Width(w), Height(h) {}
	RectF(const PointF &p, const SizeF &s) : X(p.X), Y(p.Y), Width(s.Width), Height(s.Height) {}
	REAL GetLeft() const { return X; }
	REAL GetTop() const { return Y; }
	REAL GetRight() const { return X + Width; }
	REAL GetBottom() const { return Y + Height; }
	BOOL IsEmptyArea() const { return Width <= 0 || Height <= 0; }
	BOOL Equals(const RectF &r) const { return X == r.X && Y == r.Y && Width == r.Width && Height == r.Height; }
	BOOL Contains(REAL x, REAL y) const { return x >= X && x < X + Width && y >= Y && y < Y + Height; }
	BOOL Contains(const PointF &p) const { return Contains(p.X, p.Y); }
	BOOL Contains(const RectF &r) const { return X <= r.X && r.GetRight() <= GetRight() && Y <= r.Y && r.GetBottom() <= GetBottom(); }
	void Inflate(REAL dx, REAL dy) { X -= dx; Y -= dy; Width += 2 * dx; Height += 2 * dy; }
	void Offset(REAL dx, REAL dy) { X += dx; Y += dy; }
	void Offset(const PointF &p) { Offset(p.X, p.Y); }
	static BOOL Intersect(RectF &c, const RectF &a, const RectF &b)
	{
		const REAL r = fminf(a.GetRight(), b.GetRight()), q = fminf(a.GetBottom(), b.GetBottom()), l = fmaxf(a.X, b.X), t = fmaxf(a.Y, b.Y);
		c = RectF(l, t, r - l, q - t);
		return !c.IsEmptyArea();
	}
	BOOL Intersect(const RectF &r) { return Intersect(*this, *this, r); }
	static BOOL Union(RectF &c, const RectF &a, const RectF &b)
	{
		const REAL r = fmaxf(a.GetRight(), b.GetRight()), q = fmaxf(a.GetBottom(), b.GetBottom()), l = fminf(a.X, b.X), t = fminf(a.Y, b.Y);
		c = RectF(l, t, r - l, q - t);
		return !c.IsEmptyArea();
	}
	BOOL IntersectsWith(const RectF &r) const { return X < r.GetRight() && Y < r.GetBottom() && GetRight() > r.X && GetBottom() > r.Y; }
};
class Color {
	ARGB v = 0xFF000000;
public:
	Color() {}
	Color(ARGB c) : v(c) {}
	Color(BYTE r, BYTE g, BYTE b) : v(0xFF000000 | (DWORD)r << 16 | (DWORD)g << 8 | b) {}
	Color(BYTE a, BYTE r, BYTE g, BYTE b) : v((DWORD)a << 24 | (DWORD)r << 16 | (DWORD)g << 8 | b) {}
	ARGB GetValue() const { return v; }
	void SetValue(ARGB c) { v = c; }
	BYTE GetA() const { return v >> 24; }
	BYTE GetR() const { return v >> 16; }
	BYTE GetG() const { return v >> 8; }
	BYTE GetB() const { return v; }
};
struct BitmapData { UINT Width, Height; INT Stride; int PixelFormat; void *Scan0; UINT_PTR Reserved; };
struct PropertyItem { DWORD id; ULONG length; WORD type; void *value; }; // SHORT é o tipo 3

// ---------- objetos: por dentro, um ponteiro que só o gdip.cpp conhece ----------
#define PX_SO_UM(C) C(const C &) = delete; C &operator=(const C &) = delete
class Graphics; class Image; class Bitmap; class Matrix;
class Matrix {
public:
	double m[6] = {1, 0, 0, 1, 0, 0}; // na ordem de Matrix(m11, m12, m21, m22, dx, dy)
	Matrix() {}
	Matrix(REAL a, REAL b, REAL c, REAL d, REAL x, REAL y) : m{a, b, c, d, x, y} {}
	PX_SO_UM(Matrix);
	Status Translate(REAL x, REAL y, MatrixOrder o = MatrixOrderPrepend);
	Status Scale(REAL x, REAL y, MatrixOrder o = MatrixOrderPrepend);
	Status Rotate(REAL deg, MatrixOrder o = MatrixOrderPrepend);
	Status RotateAt(REAL deg, const PointF &c, MatrixOrder o = MatrixOrderPrepend);
	Status Multiply(const Matrix *q, MatrixOrder o = MatrixOrderPrepend);
	Status Invert();
	Status TransformPoints(PointF *p, INT n = 1) const;
	Status GetElements(REAL *o) const { for (int i = 0; i < 6; i++) o[i] = (REAL)m[i]; return Ok; }
};
class GraphicsPath {
public:
	struct Px; Px *d;
	GraphicsPath(FillMode f = FillModeAlternate);
	~GraphicsPath();
	PX_SO_UM(GraphicsPath);
	Status Reset();
	Status StartFigure();
	Status CloseFigure();
	Status AddArc(REAL x, REAL y, REAL w, REAL h, REAL from, REAL sweep); // ligado ao ponto de antes por uma linha
	Status AddArc(const RectF &r, REAL from, REAL sweep) { return AddArc(r.X, r.Y, r.Width, r.Height, from, sweep); }
	Status AddBezier(REAL x1, REAL y1, REAL x2, REAL y2, REAL x3, REAL y3, REAL x4, REAL y4);
	Status AddEllipse(REAL x, REAL y, REAL w, REAL h);
	Status AddEllipse(const RectF &r) { return AddEllipse(r.X, r.Y, r.Width, r.Height); }
	Status AddLine(REAL x1, REAL y1, REAL x2, REAL y2);
	Status AddLine(const PointF &a, const PointF &b) { return AddLine(a.X, a.Y, b.X, b.Y); }
	Status AddLines(const PointF *p, INT n);
	Status AddPolygon(const PointF *p, INT n);
	Status AddRectangle(const RectF &r);
	Status AddPath(const GraphicsPath *p, BOOL connect);
	Status AddString(const WCHAR *s, INT n, const class FontFamily *f, INT style, REAL em, const PointF &at, const class StringFormat *sf);
	Status AddString(const WCHAR *s, INT n, const class FontFamily *f, INT style, REAL em, const RectF &r, const class StringFormat *sf);
	Status Transform(const Matrix *m);
	Status GetBounds(RectF *r, const Matrix *m = nullptr, const class Pen *p = nullptr) const;
	INT GetPointCount() const;
};
class Region {
public:
	struct Px; Px *d;
	Region();
	~Region();
	PX_SO_UM(Region);
};
class Brush {
public:
	struct Px; Px *d = nullptr;
	virtual ~Brush();
	PX_SO_UM(Brush);
protected:
	Brush() {}
};
class SolidBrush : public Brush { public: SolidBrush(const Color &c); Status SetColor(const Color &c); };
struct ColorMatrix { REAL m[5][5]; };
class TextureBrush : public Brush { // guarda uma cópia da imagem
public:
	TextureBrush(Image *i, WrapMode w = WrapModeTile);
	TextureBrush(Image *i, const Rect &part, const class ImageAttributes *a);
	Status SetTransform(const Matrix *m);
	Status TranslateTransform(REAL x, REAL y, MatrixOrder o = MatrixOrderPrepend);
	Status ScaleTransform(REAL x, REAL y, MatrixOrder o = MatrixOrderPrepend);
};
class LinearGradientBrush : public Brush { // repete dos dois lados: WrapModeTile
public:
	LinearGradientBrush(const PointF &a, const PointF &b, const Color &c1, const Color &c2);
	LinearGradientBrush(const RectF &r, const Color &c1, const Color &c2, LinearGradientMode m);
	LinearGradientBrush(const RectF &r, const Color &c1, const Color &c2, REAL deg);
	Status SetInterpolationColors(const Color *c, const REAL *at, INT n);
	Status SetBlend(const REAL *f, const REAL *at, INT n);
	Status SetWrapMode(WrapMode w);
};
class PathGradientBrush : public Brush { // só de elipse; com outra forma não pinta e devolve NotImplemented
public:
	PathGradientBrush(const GraphicsPath *p);
	Status SetCenterColor(const Color &c);
	Status SetCenterPoint(const PointF &p);
	Status SetSurroundColors(const Color *c, INT *n);
	Status SetBlend(const REAL *f, const REAL *at, INT n); // 0 é a borda, 1 o centro
	Status SetInterpolationColors(const Color *c, const REAL *at, INT n);
};
class Pen {
public:
	struct Px; Px *d;
	Pen(const Color &c, REAL w = 1);
	Pen(const Brush *b, REAL w = 1);
	~Pen();
	PX_SO_UM(Pen);
	Status SetColor(const Color &c);
	Status SetWidth(REAL w);
	Status SetStartCap(LineCap c);
	Status SetEndCap(LineCap c);
	Status SetLineJoin(LineJoin j);
	Status SetDashPattern(const REAL *v, INT n); // em larguras da caneta
};
class FontCollection { public: struct Px; Px *d = nullptr; virtual ~FontCollection() {} protected: FontCollection() {} };
class PrivateFontCollection : public FontCollection { public: PrivateFontCollection(); ~PrivateFontCollection(); Status AddMemoryFont(const void *b, INT n); };
class FontFamily {
public:
	struct Px; Px *d;
	FontFamily(const WCHAR *name, const FontCollection *c = nullptr);
	~FontFamily();
	PX_SO_UM(FontFamily);
	BOOL IsAvailable() const; // o app testa isto antes de usar uma letra
	BOOL IsStyleAvailable(INT) const { return IsAvailable(); } // sem o peso pedido, vale o mais perto
	Status GetLastStatus() const;
};
class Font {
public:
	struct Px; Px *d;
	Font(const WCHAR *name, REAL size, INT style = FontStyleRegular, Unit u = UnitPoint, const FontCollection *c = nullptr); // nome que não existe: sai com a letra padrão (Inter), mas GetLastStatus devolve erro e o app pode escolher outra
	Font(const FontFamily *f, REAL size, INT style = FontStyleRegular, Unit u = UnitPoint);
	~Font();
	PX_SO_UM(Font);
	REAL GetHeight(const Graphics *g) const;
	REAL GetSize() const;
	BOOL IsAvailable() const;
	Status GetLastStatus() const;
};
class StringFormat {
public:
	struct Px; Px *d;
	StringFormat(INT flags = 0);
	StringFormat(const StringFormat *f);
	~StringFormat();
	PX_SO_UM(StringFormat);
	static const StringFormat *GenericTypographic(); // sem folga dos lados e sem cortar
	static const StringFormat *GenericDefault();
	Status SetAlignment(StringAlignment a);
	Status SetLineAlignment(StringAlignment a);
	Status SetFormatFlags(INT f);
	INT GetFormatFlags() const;
	Status SetTrimming(StringTrimming t);
};
class ImageAttributes { public: struct Px; Px *d; ImageAttributes(); ~ImageAttributes(); PX_SO_UM(ImageAttributes); Status SetWrapMode(WrapMode w); Status SetColorMatrix(const ColorMatrix *m); }; // da matriz só vale a transparência, que é o que o app usa
class Image {
public:
	struct Px; Px *d = nullptr;
	virtual ~Image();
	PX_SO_UM(Image);
	UINT GetWidth() const;
	UINT GetHeight() const;
	Status GetLastStatus() const;
	Status Save(const WCHAR *f, const CLSID *enc, const void * = nullptr); // só PNG
	Status RotateFlip(RotateFlipType t);
	UINT GetPropertyItemSize(DWORD id); // só a orientação da foto (EXIF)
	Status GetPropertyItem(DWORD id, UINT n, PropertyItem *p);
protected:
	Image() {}
};
class Bitmap : public Image {
public:
	Bitmap(INT w, INT h, PixelFormat f = PixelFormat32bppARGB);
	Bitmap(INT w, INT h, INT stride, PixelFormat f, BYTE *px); // desenha direto na memória de quem chamou
	Bitmap(const WCHAR *f); // png, jpg, bmp e gif, com PxImagem (imagens_px.cpp)
	Status LockBits(const Rect *r, UINT mode, PixelFormat f, BitmapData *o); // converte entre ARGB e PARGB
	Status UnlockBits(BitmapData *o);
	Status GetPixel(INT x, INT y, Color *c);
	Status SetPixel(INT x, INT y, const Color &c);
	Status GetHICON(HICON *i); // CreateIconIndirect
};
class Graphics {
public:
	struct Px; Px *d;
	Graphics(HDC h); // PxSuperficie, em porta.h
	Graphics(Image *i);
	~Graphics();
	PX_SO_UM(Graphics);
	void Flush(FlushIntention f = FlushIntentionFlush);
	Status SetSmoothingMode(SmoothingMode m);
	Status SetPixelOffsetMode(PixelOffsetMode m);
	Status SetInterpolationMode(InterpolationMode m);
	Status SetCompositingMode(CompositingMode m);
	Status SetTextRenderingHint(TextRenderingHint h);
	GraphicsState Save();
	Status Restore(GraphicsState s);
	Status ResetTransform();
	Status TranslateTransform(REAL x, REAL y, MatrixOrder o = MatrixOrderPrepend);
	Status ScaleTransform(REAL x, REAL y, MatrixOrder o = MatrixOrderPrepend);
	Status RotateTransform(REAL deg, MatrixOrder o = MatrixOrderPrepend);
	Status MultiplyTransform(const Matrix *m, MatrixOrder o = MatrixOrderPrepend);
	Status SetTransform(const Matrix *m);
	Status GetTransform(Matrix *m) const;
	Status SetClip(const RectF &r, CombineMode m = CombineModeReplace);
	Status SetClip(const Rect &r, CombineMode m = CombineModeReplace) { return SetClip(RectF((REAL)r.X, (REAL)r.Y, (REAL)r.Width, (REAL)r.Height), m); }
	Status SetClip(const GraphicsPath *p, CombineMode m = CombineModeReplace);
	Status SetClip(const Region *r, CombineMode m = CombineModeReplace);
	Status IntersectClip(const RectF &r) { return SetClip(r, CombineModeIntersect); }
	Status ResetClip();
	Status GetClip(Region *r) const;
	Status GetClipBounds(RectF *r) const;
	BOOL IsVisible(const RectF &r) const { RectF c; return GetClipBounds(&c) != Ok || c.IntersectsWith(r); }
	Status Clear(const Color &c); // troca, sem misturar; respeita o recorte
	Status DrawLine(const Pen *p, REAL x1, REAL y1, REAL x2, REAL y2);
	Status DrawLine(const Pen *p, const PointF &a, const PointF &b) { return DrawLine(p, a.X, a.Y, b.X, b.Y); }
	Status DrawLines(const Pen *p, const PointF *v, INT n);
	Status DrawPolygon(const Pen *p, const PointF *v, INT n);
	Status DrawBezier(const Pen *p, REAL x1, REAL y1, REAL x2, REAL y2, REAL x3, REAL y3, REAL x4, REAL y4);
	Status DrawCurve(const Pen *p, const PointF *v, INT n);
	Status DrawArc(const Pen *p, REAL x, REAL y, REAL w, REAL h, REAL from, REAL sweep);
	Status DrawArc(const Pen *p, const RectF &r, REAL from, REAL sweep) { return DrawArc(p, r.X, r.Y, r.Width, r.Height, from, sweep); }
	Status DrawEllipse(const Pen *p, REAL x, REAL y, REAL w, REAL h);
	Status DrawEllipse(const Pen *p, const RectF &r) { return DrawEllipse(p, r.X, r.Y, r.Width, r.Height); }
	Status DrawRectangle(const Pen *p, const RectF &r);
	Status DrawPath(const Pen *p, const GraphicsPath *g);
	Status FillRectangle(const Brush *b, REAL x, REAL y, REAL w, REAL h);
	Status FillRectangle(const Brush *b, const RectF &r) { return FillRectangle(b, r.X, r.Y, r.Width, r.Height); }
	Status FillPie(const Brush *b, const RectF &r, REAL from, REAL sweep);
	Status FillEllipse(const Brush *b, REAL x, REAL y, REAL w, REAL h);
	Status FillEllipse(const Brush *b, const RectF &r) { return FillEllipse(b, r.X, r.Y, r.Width, r.Height); }
	Status FillPolygon(const Brush *b, const PointF *v, INT n);
	Status FillPath(const Brush *b, const GraphicsPath *g);
	Status DrawImage(Image *i, REAL x, REAL y);
	Status DrawImage(Image *i, REAL x, REAL y, REAL w, REAL h);
	Status DrawImage(Image *i, INT x, INT y) { return DrawImage(i, (REAL)x, (REAL)y); }
	Status DrawImage(Image *i, INT x, INT y, INT w, INT h) { return DrawImage(i, (REAL)x, (REAL)y, (REAL)w, (REAL)h); }
	Status DrawImage(Image *i, const RectF &r) { return DrawImage(i, r.X, r.Y, r.Width, r.Height); }
	Status DrawImage(Image *i, const Rect &r) { return DrawImage(i, (REAL)r.X, (REAL)r.Y, (REAL)r.Width, (REAL)r.Height); }
	Status DrawImage(Image *i, const PointF *at, INT n); // 3 pontos: onde caem o alto à esquerda, o alto à direita e o baixo à esquerda (pode espelhar)
	Status DrawImage(Image *i, const RectF &to, REAL sx, REAL sy, REAL sw, REAL sh, Unit u, const ImageAttributes *a = nullptr);
	Status DrawImage(Image *i, const Rect &to, INT sx, INT sy, INT sw, INT sh, Unit u, const ImageAttributes *a = nullptr) { return DrawImage(i, RectF((REAL)to.X, (REAL)to.Y, (REAL)to.Width, (REAL)to.Height), (REAL)sx, (REAL)sy, (REAL)sw, (REAL)sh, u, a); }
	Status DrawString(const WCHAR *s, INT n, const Font *f, const RectF &r, const StringFormat *sf, const Brush *b);
	Status DrawString(const WCHAR *s, INT n, const Font *f, const PointF &p, const StringFormat *sf, const Brush *b);
	Status DrawString(const WCHAR *s, INT n, const Font *f, const PointF &p, const Brush *b) { return DrawString(s, n, f, p, nullptr, b); }
	Status MeasureString(const WCHAR *s, INT n, const Font *f, const RectF &r, const StringFormat *sf, RectF *out, INT *chars = nullptr, INT *lines = nullptr) const;
	Status MeasureString(const WCHAR *s, INT n, const Font *f, const PointF &p, const StringFormat *sf, RectF *out) const;
};
#undef PX_SO_UM
struct GdiplusStartupInput { UINT GdiplusVersion = 1; };
Status GdiplusStartup(ULONG_PTR *token, const GdiplusStartupInput *in, void *);
void GdiplusShutdown(ULONG_PTR token);
}
