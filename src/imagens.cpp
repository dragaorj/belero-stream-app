// Abre qualquer imagem: o que o OBS não lê sozinho (SVG, TIFF, HEIC, AVIF, ícone, foto RAW) vira um PNG guardado na pasta do app.
#include <windows.h>
#include <algorithm>
#include <string>
#ifdef _WIN32 // no Linux e no Mac este arquivo entra dentro do porta/imagens_px.cpp, que abre as imagens de lá
#include <d2d1_3.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl/client.h>
#pragma comment(lib, "d2d1")
#pragma comment(lib, "windowscodecs")
using Microsoft::WRL::ComPtr;

static bool SavePng(IWICImagingFactory *w, IWICBitmapSource *src, const std::wstring &out)
{
	ComPtr<IWICStream> s;
	ComPtr<IWICBitmapEncoder> e;
	ComPtr<IWICBitmapFrameEncode> f;
	WICPixelFormatGUID px = GUID_WICPixelFormat32bppBGRA;
	ComPtr<IWICFormatConverter> c;
	return SUCCEEDED(w->CreateFormatConverter(&c)) &&
	       SUCCEEDED(c->Initialize(src, px, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) &&
	       SUCCEEDED(w->CreateStream(&s)) && SUCCEEDED(s->InitializeFromFilename(out.c_str(), GENERIC_WRITE)) &&
	       SUCCEEDED(w->CreateEncoder(GUID_ContainerFormatPng, nullptr, &e)) && SUCCEEDED(e->Initialize(s.Get(), WICBitmapEncoderNoCache)) &&
	       SUCCEEDED(e->CreateNewFrame(&f, nullptr)) && SUCCEEDED(f->Initialize(nullptr)) && SUCCEEDED(f->SetPixelFormat(&px)) &&
	       SUCCEEDED(f->WriteSource(c.Get(), nullptr)) && SUCCEEDED(f->Commit()) && SUCCEEDED(e->Commit());
}
// Desenhado grande, com 2160 pontos no lado maior: fica nítido até em 4K.
static bool Svg(IWICImagingFactory *w, const std::wstring &in, const std::wstring &out, int side)
{
	ComPtr<IStream> s;
	if (FAILED(SHCreateStreamOnFileEx(in.c_str(), STGM_READ | STGM_SHARE_DENY_WRITE, 0, FALSE, nullptr, &s))) return false;
	ComPtr<ID2D1Factory> d;
	if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d.GetAddressOf()))) return false;
	auto start = [&](UINT W, UINT H, ComPtr<IWICBitmap> &b, ComPtr<ID2D1RenderTarget> &t, ComPtr<ID2D1DeviceContext5> &c) {
		return SUCCEEDED(w->CreateBitmap(W, H, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnDemand, &b)) &&
		       SUCCEEDED(d->CreateWicBitmapRenderTarget(b.Get(), D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96), &t)) &&
		       SUCCEEDED(t.As(&c));
	};
	ComPtr<IWICBitmap> b0, b;
	ComPtr<ID2D1RenderTarget> t0, t;
	ComPtr<ID2D1DeviceContext5> c0, c;
	ComPtr<ID2D1SvgDocument> doc;
	ComPtr<ID2D1SvgElement> root;
	if (!start(8, 8, b0, t0, c0) || FAILED(c0->CreateSvgDocument(s.Get(), D2D1::SizeF(512, 512), &doc))) return false;
	doc->GetRoot(&root);
	if (!root) return false;
	D2D1_SVG_VIEWBOX v{};
	bool box = root->IsAttributeSpecified(L"viewBox") && SUCCEEDED(root->GetAttributeValue(L"viewBox", D2D1_SVG_ATTRIBUTE_POD_TYPE_VIEWBOX, &v, sizeof v)) && v.width > 0 && v.height > 0;
	auto len = [&](const wchar_t *n) {
		D2D1_SVG_LENGTH l{};
		return root->IsAttributeSpecified(n) && SUCCEEDED(root->GetAttributeValue(n, D2D1_SVG_ATTRIBUTE_POD_TYPE_LENGTH, &l, sizeof l)) && l.units == D2D1_SVG_LENGTH_UNITS_NUMBER ? l.value : 0.f;
	};
	float W = len(L"width"), H = len(L"height");
	if (!box) {
		v = {0, 0, W > 0 ? W : 512.f, H > 0 ? H : 512.f};
		root->SetAttributeValue(L"viewBox", D2D1_SVG_ATTRIBUTE_POD_TYPE_VIEWBOX, &v, sizeof v);
	}
	if (W <= 0 || H <= 0) { W = v.width; H = v.height; }
	root->RemoveAttribute(L"width");
	root->RemoveAttribute(L"height");
	float k = side / std::max(W, H);
	UINT pw = std::max(1u, (UINT)(W * k + .5f)), ph = std::max(1u, (UINT)(H * k + .5f));
	ComPtr<ID2D1SvgDocument> big;
	// O documento pertence a quem o criou: abre de novo na tela grande.
	if (!start(pw, ph, b, t, c)) return false;
	LARGE_INTEGER z{};
	s->Seek(z, STREAM_SEEK_SET, nullptr);
	if (FAILED(c->CreateSvgDocument(s.Get(), D2D1::SizeF((float)pw, (float)ph), &big))) return false;
	ComPtr<ID2D1SvgElement> r2;
	big->GetRoot(&r2);
	if (!box) r2->SetAttributeValue(L"viewBox", D2D1_SVG_ATTRIBUTE_POD_TYPE_VIEWBOX, &v, sizeof v);
	if (r2->IsAttributeSpecified(L"width")) r2->RemoveAttribute(L"width");
	if (r2->IsAttributeSpecified(L"height")) r2->RemoveAttribute(L"height");
	c->BeginDraw();
	c->Clear(D2D1::ColorF(0, 0));
	c->DrawSvgDocument(big.Get());
	return SUCCEEDED(c->EndDraw()) && SavePng(w, b.Get(), out);
}
#else
static float Ratio(const std::wstring &f);
static bool Convert(const std::wstring &f, bool svg, int side, const std::wstring &out);
#endif
static std::wstring Ext(const std::wstring &f)
{
	size_t p = f.rfind(L'.');
	std::wstring e = p == std::wstring::npos ? L"" : f.substr(p + 1);
	for (auto &c : e) c = towlower(c);
	return e;
}
// SVG com letra, estilo ou animação precisa do navegador para sair igual.
bool SvgRich(const std::wstring &f)
{
	if (Ext(f) != L"svg") return false;
	FILE *h = _wfopen(f.c_str(), L"rb");
	if (!h) return false;
	std::string s(4 << 20, 0);
	s.resize(fread(&s[0], 1, s.size(), h));
	fclose(h);
	for (const char *t : {"<text", "<style", "<animate", "<foreignObject", "<filter", "<mask", "<image", "<script"}) if (s.find(t) != std::string::npos) return true;
	return false;
}
static std::string Bytes(const std::wstring &f, size_t top)
{
	std::string s;
	if (FILE *h = _wfopen(f.c_str(), L"rb")) {
		std::string b(65536, 0);
		for (size_t n; s.size() < top && (n = fread(&b[0], 1, b.size(), h)) > 0;) s.append(b, 0, n);
		fclose(h);
	}
	return s;
}
// WebP, AVIF e PNG que se mexem: o OBS só mostra o primeiro quadro, o navegador anima.
bool ImageAnim(const std::wstring &f)
{
	const std::wstring e = Ext(f);
	if (e != L"webp" && e != L"avif" && e != L"png" && e != L"apng") return false;
	const std::string s = Bytes(f, 65536);
	if (e == L"webp") return s.size() > 34 && s.substr(8, 8) == "WEBPVP8X" && (s[20] & 2);
	if (e == L"avif") return s.substr(0, 40).find("avis") != std::string::npos;
	const size_t a = s.find("acTL"), d = s.find("IDAT");
	return a != std::string::npos && a < d;
}
// Muitos arquivos mandam tocar uma vez só. Aqui sai uma cópia que repete sempre; o original não muda.
std::wstring LoopFile(const std::wstring &f, const std::wstring &dir)
{
	const std::wstring e = Ext(f);
	WIN32_FILE_ATTRIBUTE_DATA a{};
	if ((e != L"gif" && e != L"webp" && e != L"png" && e != L"apng") || !GetFileAttributesExW(f.c_str(), GetFileExInfoStandard, &a) || a.nFileSizeHigh || a.nFileSizeLow > 256u << 20) return f;
	const std::wstring folder = dir + L"\\imagens", out = folder + L"\\" + std::to_wstring(std::hash<std::wstring>()(f)) + L"_" + std::to_wstring(a.ftLastWriteTime.dwLowDateTime) + L"_volta." + e;
	if (GetFileAttributesW(out.c_str()) != INVALID_FILE_ATTRIBUTES) return out;
	std::string s = Bytes(f, 257u << 20);
	bool ok = false;
	if (e == L"gif" && s.size() > 13) {
		const size_t p = s.find("NETSCAPE2.0");
		if (p != std::string::npos && p + 16 < s.size()) { ok = s[p + 13] || s[p + 14]; s[p + 13] = s[p + 14] = 0; }
		else if (p == std::string::npos) {
			const size_t at = 13 + (s[10] & 0x80 ? 3u << ((s[10] & 7) + 1) : 0);
			if (at < s.size()) { s.insert(at, std::string("\x21\xFF\x0BNETSCAPE2.0\x03\x01\x00\x00\x00", 19)); ok = true; }
		}
	} else if (e == L"webp") {
		const size_t p = s.substr(0, 65536).find("ANIM");
		if (p != std::string::npos && p + 14 <= s.size()) { ok = s[p + 12] || s[p + 13]; s[p + 12] = s[p + 13] = 0; }
	} else if (e == L"png" || e == L"apng") {
		const size_t p = s.substr(0, 65536).find("acTL");
		if (p != std::string::npos && p + 16 <= s.size()) {
			for (int i = 8; i < 12; i++) { ok |= s[p + i] != 0; s[p + i] = 0; }
			unsigned c = ~0u;
			for (size_t i = p; i < p + 12; i++) { c ^= (unsigned char)s[i]; for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0); }
			c = ~c;
			for (int i = 0; i < 4; i++) s[p + 12 + i] = (char)(c >> (24 - 8 * i));
		}
	}
	if (!ok) return f;
	CreateDirectoryW(folder.c_str(), nullptr);
	FILE *h = _wfopen(out.c_str(), L"wb");
	if (!h) return f;
	ok = fwrite(s.data(), 1, s.size(), h) == s.size();
	fclose(h);
	if (!ok) { DeleteFileW(out.c_str()); return f; }
	return out;
}
// Largura dividida pela altura do desenho; 0 quando o arquivo não diz.
float SvgRatio(const std::wstring &f)
{
	if (Ext(f) != L"svg") {
#ifdef _WIN32
		HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		float r = 0;
		{
			ComPtr<IWICImagingFactory> w;
			ComPtr<IWICBitmapDecoder> d;
			ComPtr<IWICBitmapFrameDecode> q;
			UINT W = 0, H = 0;
			if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&w))) && SUCCEEDED(w->CreateDecoderFromFilename(f.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &q)) && SUCCEEDED(q->GetSize(&W, &H)) && H) r = (float)W / H;
		}
		if (SUCCEEDED(co)) CoUninitialize();
		return r;
#else
		return Ratio(f);
#endif
	}
	FILE *h = _wfopen(f.c_str(), L"rb");
	if (!h) return 0;
	std::string s(256 << 10, 0);
	s.resize(fread(&s[0], 1, s.size(), h));
	fclose(h);
	size_t a = s.find("<svg"), b = a == std::string::npos ? a : s.find('>', a);
	if (b == std::string::npos) return 0;
	s = s.substr(a, b - a);
	auto get = [&](const char *n) {
		for (size_t p = 0; (p = s.find(n, p)) != std::string::npos; p++) {
			size_t q = p + strlen(n);
			if (!isspace((unsigned char)s[p - 1])) continue;
			while (q < s.size() && (isspace((unsigned char)s[q]) || s[q] == '=')) q++;
			if (q >= s.size() || (s[q] != '"' && s[q] != '\'')) continue;
			size_t e = s.find(s[q], q + 1);
			return e == std::string::npos ? std::string() : s.substr(q + 1, e - q - 1);
		}
		return std::string();
	};
	std::string w = get("width"), t = get("height"), v = get("viewBox");
	float W = (float)atof(w.c_str()), H = (float)atof(t.c_str());
	if (W > 0 && H > 0 && w.find('%') == std::string::npos && t.find('%') == std::string::npos) return W / H;
	for (auto &c : v) if (c == ',') c = ' ';
	float x, y;
	return sscanf(v.c_str(), "%f %f %f %f", &x, &y, &W, &H) == 4 && W > 0 && H > 0 ? W / H : 0;
}
// side: o lado maior de um SVG, em pontos.
std::wstring ImageFile(const std::wstring &f, const std::wstring &dir, int side)
{
	std::wstring e = Ext(f);
	if (e == L"gif") return LoopFile(f, dir);
	if (!ImageAnim(f)) for (const wchar_t *n : {L"png", L"jpg", L"jpeg", L"gif", L"bmp", L"webp", L"tga", L"psd"}) if (e == n) return f;
	WIN32_FILE_ATTRIBUTE_DATA a{};
	if (!GetFileAttributesExW(f.c_str(), GetFileExInfoStandard, &a)) return f;
	std::wstring folder = dir + L"\\imagens", out = folder + L"\\" + std::to_wstring(std::hash<std::wstring>()(f)) + L"_" + std::to_wstring(a.ftLastWriteTime.dwLowDateTime) + (e == L"svg" ? L"_" + std::to_wstring(side) : L"") + L".png";
	if (GetFileAttributesW(out.c_str()) != INVALID_FILE_ATTRIBUTES) return out;
	CreateDirectoryW(folder.c_str(), nullptr);
#ifdef _WIN32
	HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	bool ok = false;
	{
		ComPtr<IWICImagingFactory> w;
		if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&w)))) {
			if (e == L"svg") ok = Svg(w.Get(), f, out, side);
			else {
				ComPtr<IWICBitmapDecoder> d;
				if (SUCCEEDED(w->CreateDecoderFromFilename(f.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d))) {
					// Um ícone guarda vários tamanhos: fica o maior.
					UINT n = 0, best = 0, size = 0;
					d->GetFrameCount(&n);
					ComPtr<IWICBitmapFrameDecode> q;
					for (UINT i = 0; i < n; i++) {
						ComPtr<IWICBitmapFrameDecode> t;
						UINT W = 0, H = 0;
						if (SUCCEEDED(d->GetFrame(i, &t)) && SUCCEEDED(t->GetSize(&W, &H)) && W * H > size && (i == 0 || e == L"ico")) { size = W * H; best = i; q = t; }
					}
					ok = q && SavePng(w.Get(), q.Get(), out);
				}
			}
		}
	}
	if (SUCCEEDED(co)) CoUninitialize();
#else
	const bool ok = Convert(f, e == L"svg", side, out);
#endif
	if (!ok) { DeleteFileW(out.c_str()); return L""; }
	return out;
}
