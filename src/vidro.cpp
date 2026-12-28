// Vidro fosco de verdade: o que está atrás da janela, bem desfocado, pelo compositor do Windows.
// O desfoque comum do Windows é fraco e deixa ver riscos e bordas do papel de parede; este é escolhido aqui.
#include <string>
#include <windows.h>
#include <unknwn.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <d2d1_1.h>
#include <vector>
#include <algorithm>
using std::max;
using std::min;
#include <d2d1effects_2.h>
#include <DispatcherQueue.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.Numerics.h>
#include <winrt/Windows.Graphics.Effects.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.Composition.h>
#include <winrt/Windows.UI.Composition.Desktop.h>
#include <windows.graphics.effects.interop.h>
#include <windows.ui.composition.interop.h>
#pragma comment(lib, "CoreMessaging.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d2d1.lib")

namespace wf = winrt::Windows::Foundation;
namespace wg = winrt::Windows::Graphics::Effects;
namespace wc = winrt::Windows::UI::Composition;
namespace ab = ABI::Windows::Graphics::Effects;

// Um efeito do Direct2D com uma entrada, no formato que o compositor entende.
struct Effect : winrt::implements<Effect, wg::IGraphicsEffect, wg::IGraphicsEffectSource, ab::IGraphicsEffectD2D1Interop> {
	GUID id;
	winrt::hstring name = L"";
	wg::IGraphicsEffectSource src{nullptr};
	std::vector<wf::IInspectable> v;
	winrt::hstring Name() { return name; }
	void Name(winrt::hstring const &n) { name = n; }
	IFACEMETHODIMP GetEffectId(GUID *g) noexcept override { *g = id; return S_OK; }
	IFACEMETHODIMP GetNamedPropertyMapping(LPCWSTR, UINT *, ab::GRAPHICS_EFFECT_PROPERTY_MAPPING *) noexcept override { return E_INVALIDARG; }
	IFACEMETHODIMP GetPropertyCount(UINT *n) noexcept override { *n = (UINT)v.size(); return S_OK; }
	IFACEMETHODIMP GetProperty(UINT i, ABI::Windows::Foundation::IPropertyValue **o) noexcept override
	{
		if (i >= v.size()) return E_BOUNDS;
		return v[i].as(__uuidof(ABI::Windows::Foundation::IPropertyValue), (void **)o);
	}
	IFACEMETHODIMP GetSource(UINT i, ab::IGraphicsEffectSource **o) noexcept override
	{
		if (i) return E_BOUNDS;
		return winrt::get_unknown(src)->QueryInterface(__uuidof(ab::IGraphicsEffectSource), (void **)o);
	}
	IFACEMETHODIMP GetSourceCount(UINT *n) noexcept override { *n = 1; return S_OK; }
};
static wg::IGraphicsEffect Make(const GUID &id, wg::IGraphicsEffectSource const &src, std::vector<wf::IInspectable> v)
{
	auto e = winrt::make_self<Effect>();
	e->id = id;
	e->src = src;
	e->v = std::move(v);
	return e.as<wg::IGraphicsEffect>();
}

static void Accent(HWND h, int state)
{
	struct { int state, flags; DWORD color; int anim; } a{state, 0, 0, 0};
	struct { int attr; void *data; SIZE_T n; } d{19, &a, sizeof a};
	auto set = (BOOL(WINAPI *)(HWND, void *))GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetWindowCompositionAttribute");
	if (set) set(h, &d);
}

// A interface vai por cima do vidro como uma imagem com transparência; as janelas filhas (a prévia e os campos) ficam acima dela.
static wc::Compositor comp{nullptr};
static wc::CompositionDrawingSurface face{nullptr};
static winrt::com_ptr<ID3D11Device> dev;
static winrt::com_ptr<ID3D11DeviceContext> ctx;
static SIZE faceSz;
static bool on_;
static wc::Desktop::DesktopWindowTarget target{nullptr};
static HWND win;
static float blur_;
bool Backdrop(HWND h, bool on, float blur);
void EngineLog(const std::string &s);
bool BackdropOn() { return on_; }
// Envia só o pedaço que mudou.
static bool Send(const void *bits, int w, int h, RECT r)
{
	auto in = face.as<ABI::Windows::UI::Composition::ICompositionDrawingSurfaceInterop>();
	if (faceSz.cx != w || faceSz.cy != h) {
		if (FAILED(in->Resize({w, h}))) return false;
		faceSz = {w, h};
		r = {0, 0, w, h};
	}
	r.left = max(0L, r.left); r.top = max(0L, r.top); r.right = min((LONG)w, r.right); r.bottom = min((LONG)h, r.bottom);
	if (r.right <= r.left || r.bottom <= r.top) return true;
	winrt::com_ptr<ID3D11Texture2D> t;
	POINT o{};
	if (FAILED(in->BeginDraw(&r, __uuidof(ID3D11Texture2D), t.put_void(), &o))) return false;
	D3D11_BOX b{(UINT)o.x, (UINT)o.y, 0, (UINT)(o.x + r.right - r.left), (UINT)(o.y + r.bottom - r.top), 1};
	ctx->UpdateSubresource(t.get(), 0, &b, (const DWORD *)bits + (size_t)r.top * w + r.left, w * 4, 0);
	return SUCCEEDED(in->EndDraw());
}
bool BackdropPaint(const void *bits, int w, int h, RECT r)
{
	if (!on_) return false;
	if (Send(bits, w, h, r)) return true;
	// O driver da placa de vídeo reiniciou: a folha antiga não aceita mais desenho. Faz tudo de novo, senão a tela fica parada.
	static ULONGLONG at;
	if (GetTickCount64() - at < 3000) return false;
	at = GetTickCount64();
	try {
		if (target) { target.Root(nullptr); target.Close(); }
		if (comp) comp.Close();
	} catch (...) {}
	target = nullptr; face = nullptr; comp = nullptr; ctx = nullptr; dev = nullptr;
	on_ = false;
	const bool ok = Backdrop(win, true, blur_) && Send(bits, w, h, {0, 0, w, h});
	EngineLog(ok ? "o vidro da janela foi refeito" : "o vidro da janela nao voltou");
	return ok;
}

// Liga ou desliga o vidro na janela. Devolve false se este Windows não aceitar, e aí vale o desfoque comum.
bool Backdrop(HWND h, bool on, float blur)
{
	static winrt::Windows::System::DispatcherQueueController queue{nullptr};
	static bool bad;
	win = h; blur_ = blur;
	MARGINS none{}, all{-1, -1, -1, -1};
	if (!on) {
		on_ = false;
		if (target) { target.Root(nullptr); Accent(h, 0); DwmExtendFrameIntoClientArea(h, &none); }
		return true;
	}
	if (bad) return false;
	try {
		if (!comp) {
			if (!winrt::Windows::System::DispatcherQueue::GetForCurrentThread()) {
				DispatcherQueueOptions o{sizeof o, DQTYPE_THREAD_CURRENT, DQTAT_COM_NONE};
				winrt::check_hresult(CreateDispatcherQueueController(o, (ABI::Windows::System::IDispatcherQueueController **)winrt::put_abi(queue)));
			}
			comp = wc::Compositor();
			auto in = comp.as<ABI::Windows::UI::Composition::Desktop::ICompositorDesktopInterop>();
			winrt::check_hresult(in->CreateDesktopWindowTarget(h, FALSE, (ABI::Windows::UI::Composition::Desktop::IDesktopWindowTarget **)winrt::put_abi(target)));
			winrt::check_hresult(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, dev.put(), nullptr, ctx.put()));
			wc::CompositionGraphicsDevice gd{nullptr};
			winrt::check_hresult(comp.as<ABI::Windows::UI::Composition::ICompositorInterop>()->CreateGraphicsDevice(dev.get(), (ABI::Windows::UI::Composition::ICompositionGraphicsDevice **)winrt::put_abi(gd)));
			face = gd.CreateDrawingSurface({64, 64}, winrt::Windows::Graphics::DirectX::DirectXPixelFormat::B8G8R8A8UIntNormalized, winrt::Windows::Graphics::DirectX::DirectXAlphaMode::Premultiplied);
		}
		auto num = [](float x) { return wf::PropertyValue::CreateSingle(x); };
		auto en = [](uint32_t x) { return wf::PropertyValue::CreateUInt32(x); };
		auto soft = Make(CLSID_D2D1GaussianBlur, wc::CompositionEffectSourceParameter(L"fundo"), {num(blur), en(D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED), en(D2D1_BORDER_MODE_HARD)});
		auto rich = Make(CLSID_D2D1Saturation, soft, {num(1.6f)}); // as cores de trás ficam mais vivas
		auto fac = comp.CreateEffectFactory(rich);
		auto brush = fac.CreateBrush();
		brush.SetSourceParameter(L"fundo", comp.CreateHostBackdropBrush());
		auto vis = comp.CreateSpriteVisual();
		vis.RelativeSizeAdjustment({1, 1});
		vis.Brush(brush);
		auto top = comp.CreateSpriteVisual();
		top.RelativeSizeAdjustment({1, 1});
		auto ui = comp.CreateSurfaceBrush(face);
		ui.Stretch(wc::CompositionStretch::None);
		ui.HorizontalAlignmentRatio(0);
		ui.VerticalAlignmentRatio(0);
		top.Brush(ui);
		vis.Children().InsertAtTop(top);
		target.Root(vis);
		faceSz = {};
		on_ = true;
		BOOL yes = TRUE;
		DwmSetWindowAttribute(h, 17, &yes, sizeof yes); // deixa o compositor ver o que está atrás
		Accent(h, 5);
		DwmExtendFrameIntoClientArea(h, &all);
		return true;
	} catch (...) {
		bad = true;
		on_ = false;
		return false;
	}
}
