// Desenho simples do Windows (GDI): bitmaps, pincéis, regiões e letra do campo de texto. Tudo do janela.cpp.
#pragma once
#include "winuser.h"
#define RGB(r, g, b) ((COLORREF)((BYTE)(r) | (WORD)(BYTE)(g) << 8 | (DWORD)(BYTE)(b) << 16))
#define GetRValue(c) ((BYTE)(c))
#define GetGValue(c) ((BYTE)((c) >> 8))
#define GetBValue(c) ((BYTE)((c) >> 16))
#define CLR_INVALID 0xFFFFFFFFu
#define BI_RGB 0
#define DIB_RGB_COLORS 0
#define SRCCOPY 0x00CC0020u
#define RGN_AND 1
#define RGN_OR 2
#define RGN_DIFF 4
#define FW_NORMAL 400
#define FW_SEMIBOLD 600
#define DEFAULT_CHARSET 1
#define CLEARTYPE_QUALITY 5
#define GGO_METRICS 0
#define GDI_ERROR 0xFFFFFFFFu
struct BITMAP { LONG bmType, bmWidth, bmHeight, bmWidthBytes; WORD bmPlanes, bmBitsPixel; void *bmBits; };
struct BITMAPINFOHEADER { DWORD biSize; LONG biWidth, biHeight; WORD biPlanes, biBitCount; DWORD biCompression, biSizeImage; LONG biXPelsPerMeter, biYPelsPerMeter; DWORD biClrUsed, biClrImportant; };
struct RGBQUAD { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; };
struct BITMAPINFO { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; };
struct LOGBRUSH { UINT lbStyle; COLORREF lbColor; ULONG_PTR lbHatch; };
struct TEXTMETRICW { LONG tmHeight, tmAscent, tmDescent, tmInternalLeading, tmExternalLeading, tmAveCharWidth, tmMaxCharWidth, tmWeight; };
struct GLYPHMETRICS { UINT gmBlackBoxX, gmBlackBoxY; POINT gmptGlyphOrigin; short gmCellIncX, gmCellIncY; };
struct FIXED { WORD fract; short value; };
struct MAT2 { FIXED eM11, eM12, eM21, eM22; };
HDC GetDC(HWND h); // nulo: a tela inteira, para ler o que está atrás
int ReleaseDC(HWND h, HDC d);
HDC CreateCompatibleDC(HDC d);
BOOL DeleteDC(HDC d);
HGDIOBJ SelectObject(HDC d, HGDIOBJ o);
BOOL DeleteObject(HGDIOBJ o);
int GetObjectW(HGDIOBJ o, int n, void *out); // BITMAP e LOGBRUSH
HBITMAP CreateBitmap(int w, int h, UINT planes, UINT bits, const void *px);
HBITMAP CreateDIBSection(HDC d, const BITMAPINFO *b, UINT, void **bits, HANDLE, DWORD); // altura negativa: de cima para baixo
int GetDIBits(HDC d, HBITMAP b, UINT from, UINT n, void *out, BITMAPINFO *i, UINT);
BOOL BitBlt(HDC d, int x, int y, int w, int h, HDC s, int sx, int sy, DWORD op);
BOOL AlphaBlend(HDC d, int x, int y, int w, int h, HDC s, int sx, int sy, int sw, int sh, BLENDFUNCTION f);
COLORREF GetPixel(HDC d, int x, int y);
BOOL GdiFlush();
HBRUSH CreateSolidBrush(COLORREF c);
int FillRect(HDC d, const RECT *r, HBRUSH b);
COLORREF SetTextColor(HDC d, COLORREF c);
COLORREF SetBkColor(HDC d, COLORREF c);
HRGN CreateRectRgn(int l, int t, int r, int b);
HRGN CreateRoundRectRgn(int l, int t, int r, int b, int w, int h);
int CombineRgn(HRGN out, HRGN a, HRGN b, int how);
HFONT CreateFontW(int h, int w, int esc, int ori, int weight, DWORD it, DWORD un, DWORD st, DWORD set, DWORD op, DWORD cp, DWORD q, DWORD pf, LPCWSTR name);
BOOL GetTextMetricsW(HDC d, TEXTMETRICW *t);
DWORD GetGlyphOutlineW(HDC d, UINT c, UINT f, GLYPHMETRICS *m, DWORD n, void *b, const MAT2 *t); // só GGO_METRICS
// gdip.cpp: a fonte entra na mesma lista privada do desenho.
HANDLE AddFontMemResourceEx(void *b, DWORD n, void *, DWORD *count);
