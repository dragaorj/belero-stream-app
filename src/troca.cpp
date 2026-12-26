// Transições: quando a cena muda, a imagem de antes fica guardada e se mistura com a nova.
// E a webcam inteira do modo dividido em pé, sem o recorte da forma.
#include "engine.h"
#include <algorithm>
using std::max;
using std::min;
#include <obs.h>
#ifdef _WIN32
#include <objidl.h>
#endif
#include <gdiplus.h>
#include "arte.h"
#include <util/platform.h>
#include <graphics/vec2.h>
#include <graphics/vec4.h>

static const char *FX = R"(
uniform float4x4 ViewProj;
uniform texture2d image;
uniform texture2d old;
uniform float t;
uniform float kind;
uniform float asp;
uniform float u;
uniform float4 c1;
uniform float4 c2;
sampler_state S { Filter = Linear; AddressU = Clamp; AddressV = Clamp; };
struct V { float4 pos : POSITION; float2 uv : TEXCOORD0; };
V Vs(V i) { V o; o.pos = mul(float4(i.pos.xyz, 1.0), ViewProj); o.uv = i.uv; return o; }
float3 A(float2 p) { return old.Sample(S, p).rgb; }
float3 B(float2 p) { return image.Sample(S, p).rgb; }
float Rnd(float2 p) { return frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453); }
float4 Simple(V i) : TARGET
{
	float2 p = i.uv;
	float3 c = lerp(A(p), B(p), t);
	if (kind > 1.5) c = t < 0.5 ? A(p) * (1.0 - 2.0 * t) : B(p) * (2.0 * t - 1.0);
	if (kind > 2.5) c = t < 0.5 ? lerp(A(p), float3(1.0, 1.0, 1.0), 2.0 * t) : lerp(float3(1.0, 1.0, 1.0), B(p), 2.0 * t - 1.0);
	return float4(c, 1.0);
}
float4 Slide(V i) : TARGET
{
	float2 p = i.uv;
	float3 c = p.x < 1.0 - t ? A(p + float2(t, 0.0)) : B(p - float2(1.0 - t, 0.0));
	if (kind > 4.5) c = p.y < 1.0 - t ? A(p + float2(0.0, t)) : B(p - float2(0.0, 1.0 - t));
	if (kind > 5.5) c = p.x < 1.0 - t ? A(p) * (1.0 - 0.45 * t) : B(p - float2(1.0 - t, 0.0));
	if (kind > 6.5) c = lerp(A(p), B(p), 1.0 - smoothstep(t * 1.08 - 0.08, t * 1.08, p.x));
	if (kind > 7.5) c = lerp(A(p), B(p), 1.0 - smoothstep(t * 1.1 - 0.1, t * 1.1, (p.x + p.y) * 0.5));
	return float4(c, 1.0);
}
float4 Shape(V i) : TARGET
{
	float2 p = i.uv;
	float2 q = (p - 0.5) * float2(asp, 1.0);
	float r = length(q) / (0.5 * sqrt(asp * asp + 1.0));
	float3 c = lerp(A(p), B(p), 1.0 - smoothstep(t * 1.06 - 0.06, t * 1.06, r));
	if (kind > 9.5) c = lerp(A((p - 0.5) / (1.0 + 0.6 * t) + 0.5), B((p - 0.5) / (0.8 + 0.2 * t) + 0.5), smoothstep(0.15, 0.85, t));
	if (kind > 12.5) c = frac(p.x * 10.0) < t ? B(p) : A(p);
	if (kind > 13.5) {
		float a = t * 1.5708;
		float2 u = float2(q.x * cos(a) + q.y * sin(a), q.y * cos(a) - q.x * sin(a)) / (1.0 + 1.4 * t);
		float b = (t - 1.0) * 1.5708;
		float2 v = float2(q.x * cos(b) + q.y * sin(b), q.y * cos(b) - q.x * sin(b)) / (1.0 + 1.4 * (1.0 - t));
		c = lerp(A(u / float2(asp, 1.0) + 0.5), B(v / float2(asp, 1.0) + 0.5), smoothstep(0.25, 0.75, t));
	}
	return float4(c, 1.0);
}
float4 Soft(V i) : TARGET
{
	float2 p = i.uv;
	float k = 0.045 * (1.0 - abs(2.0 * t - 1.0));
	float m = smoothstep(0.2, 0.8, t);
	float3 c = float3(0.0, 0.0, 0.0);
	float n = 0.0;
	for (int y = -4; y <= 4; y++) for (int x = -4; x <= 4; x++) {
		float2 o = p + float2(x / asp, y) * k * 0.25;
		float w = exp(-(x * x + y * y) * 0.09);
		c += lerp(A(o), B(o), m) * w;
		n += w;
	}
	return float4(c / n, 1.0);
}
float4 Block(V i) : TARGET
{
	float2 p = i.uv;
	float h = 1.0 - abs(2.0 * t - 1.0);
	float g = lerp(260.0, 14.0, sqrt(h));
	float2 d = float2(g * asp, g);
	float2 o = (floor(p * d) + 0.5) / d;
	float3 c = t < 0.5 ? A(o) : B(o);
	if (kind > 13.0) {
		float s = floor(t * 14.0);
		float l = floor(p.y * 22.0);
		float j = (Rnd(float2(l, s)) - 0.5) * 0.22 * h * step(0.45, Rnd(float2(s, l + 7.0)));
		float e = 0.014 * h;
		float w = step(Rnd(float2(l, 3.0)) * 0.6 + 0.2, t);
		float2 u = float2(p.x + j, p.y);
		float3 a = float3(A(u + float2(e, 0.0)).r, A(u).g, A(u - float2(e, 0.0)).b);
		float3 b = float3(B(u + float2(e, 0.0)).r, B(u).g, B(u - float2(e, 0.0)).b);
		c = lerp(a, b, w);
	}
	return float4(c, 1.0);
}
float Noi(float2 p)
{
	float2 a = floor(p), f = p - a;
	f = f * f * (3.0 - 2.0 * f);
	return lerp(lerp(Rnd(a), Rnd(a + float2(1.0, 0.0)), f.x), lerp(Rnd(a + float2(0.0, 1.0)), Rnd(a + float2(1.0, 1.0)), f.x), f.y);
}
float Fbm(float2 p) { return Noi(p) * 0.5 + Noi(p * 2.1 + 7.3) * 0.28 + Noi(p * 4.3 + 1.7) * 0.15 + Noi(p * 8.9 + 4.1) * 0.07; }
// As que usam as cores da pessoa. u é o tempo sem aceleração.
float4 Tema(V i) : TARGET
{
	float2 p = i.uv;
	float2 q = float2(p.x * asp, p.y);
	float d = (q.x + (1.0 - p.y) * 0.4) / (asp + 0.4);
	float e = 0.0014;
	float3 c = A(p);
	float3 w = float3(1.0, 1.0, 1.0);
	if (kind < 16.5) {
		float f = t * 1.42;
		c = lerp(c, c1.rgb, smoothstep(-e, e, f - d));
		c = lerp(c, c1.rgb * 0.16, smoothstep(-e, e, f - 0.09 - d));
		c = lerp(c, c2.rgb, smoothstep(-e, e, f - 0.18 - d));
		c = lerp(c, w, smoothstep(-e, e, f - 0.36 - d));
		c = lerp(c, B(p), smoothstep(-e, e, f - 0.385 - d));
	} else if (kind < 17.5) {
		float f = t * 1.3 - 0.15;
		float k = d - f + 0.006 * sin(p.y * 30.0 + u * 40.0);
		c = lerp(B(p + float2(0.02 * exp(-abs(k) * 20.0), 0.0)), c, smoothstep(-e, e, k));
		c = lerp(c, c1.rgb, clamp(exp(-abs(k) * 26.0) * 0.8, 0.0, 1.0));
		c = lerp(c, w, clamp(exp(-abs(k) * 420.0) * 1.6, 0.0, 1.0));
		float k2 = k + 0.055;
		c = lerp(c, c2.rgb, clamp(exp(-abs(k2) * 260.0) * 1.3 + exp(-abs(k2) * 45.0) * 0.5, 0.0, 1.0));
	} else if (kind < 18.5) {
		float n = Fbm(q * 3.6) * 0.62 + (1.0 - p.y) * 0.38;
		float k = (t * 1.12 - 0.03) - n;
		float3 a = c * (1.0 - 0.85 * smoothstep(-0.16, -0.02, k));
		float h = smoothstep(-0.06, -0.012, k) * (1.0 - smoothstep(-0.004, 0.05, k));
		c = lerp(a, B(p), smoothstep(-0.004, 0.004, k));
		float3 g = lerp(c2.rgb, lerp(c1.rgb, w, 0.25), smoothstep(0.35, 1.0, h));
		c = lerp(c, g, clamp(h * 1.25, 0.0, 1.0));
		c += c2.rgb * exp(-abs(k) * 16.0) * 0.35 * (1.0 - smoothstep(0.85, 1.0, u)) * smoothstep(0.0, 0.1, u);
	} else if (kind < 19.5) {
		float s = floor(u * 26.0);
		float z = 0.5 + (Noi(float2(p.y * 4.0, 2.0)) - 0.5) * 0.16 + (Noi(float2(p.y * 17.0, 5.0)) - 0.5) * 0.05 + (Noi(float2(p.y * 48.0, s)) - 0.5) * 0.02;
		float o = smoothstep(0.26, 1.0, u);
		o = o * o * 0.66;
		float k = abs(p.x - z) - o;
		float side = p.x < z ? 1.0 : -1.0;
		c = lerp(B(p), A(p + float2(side * o * 0.5, 0.0)), smoothstep(-e, e, k));
		float down = smoothstep(0.0, 0.05, clamp(u / 0.2, 0.0, 1.0) * 1.05 - p.y);
		float on = down * (1.0 - smoothstep(0.8, 1.0, u));
		c = lerp(c, c2.rgb, clamp(exp(-abs(k) * 22.0) * 0.75 * on, 0.0, 1.0));
		c = lerp(c, lerp(c1.rgb, w, 0.7), clamp(exp(-abs(k) * 230.0) * 1.8 * on, 0.0, 1.0));
		c = lerp(c, lerp(c1.rgb, w, 0.8), 0.75 * smoothstep(0.17, 0.22, u) * (1.0 - smoothstep(0.22, 0.42, u)));
	} else if (kind < 20.5) {
		float y = 1.0 - p.y;
		float f = t * 1.62 - 0.08;
		float amp = 0.05 * (1.0 - 0.5 * t);
		float a1 = f + amp * sin(q.x * 3.6 + u * 9.0) - y;
		float a2 = f - 0.14 + amp * sin(q.x * 4.3 - u * 8.0 + 1.3) - y;
		float a3 = f - 0.28 + amp * sin(q.x * 3.1 + u * 7.0 + 2.6) - y;
		float a4 = f - 0.42 + amp * sin(q.x * 3.9 - u * 9.0 + 4.0) - y;
		c = lerp(c, c1.rgb, smoothstep(-e, e, a1));
		c = lerp(c, lerp(c1.rgb, c2.rgb, 0.5), smoothstep(-e, e, a2));
		c = lerp(c, c2.rgb, smoothstep(-e, e, a3));
		c = lerp(c, w, 0.8 * smoothstep(0.012, 0.0, abs(a4)));
		c = lerp(c, B(p), smoothstep(-e, e, a4));
	} else {
		float a = clamp(u / 0.3, 0.0, 1.0);
		a = 1.0 - (1.0 - a) * (1.0 - a) * (1.0 - a);
		float b = clamp((u - 0.7) / 0.3, 0.0, 1.0);
		b = b * b * b;
		float f = a * 1.3 - 0.02;
		float g = b * 1.3 - 0.02;
		float l = 0.5 + 0.5 * sin(d * 7.0 - u * 6.0);
		float3 m = lerp(c1.rgb, c2.rgb, d) * (0.10 + 0.13 * l);
		m += c1.rgb * 0.10 * step(0.93, frac(d * 9.0 + u * 0.8)) + c2.rgb * 0.10 * step(0.95, frac(d * 5.0 - u * 0.6));
		c = lerp(c, c1.rgb, smoothstep(-e, e, f - d));
		c = lerp(c, c2.rgb, smoothstep(-e, e, f - 0.10 - d));
		c = lerp(c, m, smoothstep(-e, e, f - 0.2 - d));
		c = lerp(c, c2.rgb, smoothstep(-e, e, g - d));
		c = lerp(c, c1.rgb, smoothstep(-e, e, g - 0.10 - d));
		c = lerp(c, B(p), smoothstep(-e, e, g - 0.2 - d));
	}
	return float4(clamp(c, 0.0, 1.0), 1.0);
}
technique TTema { pass { vertex_shader = Vs(i); pixel_shader = Tema(i); } }
technique TSimple { pass { vertex_shader = Vs(i); pixel_shader = Simple(i); } }
technique TSlide { pass { vertex_shader = Vs(i); pixel_shader = Slide(i); } }
technique TShape { pass { vertex_shader = Vs(i); pixel_shader = Shape(i); } }
technique TSoft { pass { vertex_shader = Vs(i); pixel_shader = Soft(i); } }
technique TBlock { pass { vertex_shader = Vs(i); pixel_shader = Block(i); } }
)";

struct Troca {
	obs_source_t *self = nullptr, *scene = nullptr;
	gs_effect_t *fx = nullptr;
	gs_texrender_t *old = nullptr, *next = nullptr, *cur = nullptr;
	uint64_t from = 0, len = 0;
	int kind = 1;
	bool fresh = false;
};
static Troca *on[2];
// As cores e o nome das transições com tema, prontos antes da troca.
static std::wstring nomeDe;
static ArteP *nomeP;
static unsigned corDe[2] = {0xC0FF2C, 0x7A3CFF};
static void TemaPronto()
{
	if (cfg.trans >= TROCA_TEMA && cfg.transArte.empty()) {
		// Veio de um ajuste antigo ou copiado, sem passar pela página: começa com o nome da pessoa.
		Arte a;
		a.k = AK_TEXTO; a.e = 0; a.font = L"Montserrat"; a.in = 3; a.vel = 60; a.c[0] = 0xC0FF2C; a.c[1] = 0x7A3CFF; a.c[2] = 0xFFFFFF;
		a.text = cfg.me.empty() ? L"Belero Stream" : cfg.me;
		cfg.transArte = ArteTexto(a);
	}
	if (cfg.trans < TROCA_TEMA || (cfg.transArte == nomeDe && nomeP)) return;
	const Arte a = ArteLe(cfg.transArte);
	ArteP *n = ArteNova(cfg.transArte), *old;
	obs_enter_graphics();
	old = nomeP; nomeP = n; nomeDe = cfg.transArte;
	corDe[0] = a.c[0]; corDe[1] = a.c[1];
	obs_leave_graphics();
	if (old) ArteFim(old);
}

static void Shot(gs_texrender_t *to, obs_source_t *s, int w, int h)
{
	gs_blend_state_push();
	gs_reset_blend_state();
	gs_texrender_reset(to);
	if (gs_texrender_begin(to, w, h)) {
		vec4 z;
		vec4_zero(&z);
		z.w = 1;
		gs_clear(GS_CLEAR_COLOR, &z, 0, 0);
		gs_ortho(0, (float)w, 0, (float)h, -100, 100);
		obs_source_video_render(s);
		gs_texrender_end(to);
	}
	gs_blend_state_pop();
}
// Chame antes de mudar a cena: guarda a imagem de agora e começa a mistura.
void SceneFade()
{
	if (cfg.trans <= 0 || cfg.trans >= TROCA_N) return;
	TemaPronto();
	obs_enter_graphics();
	for (Troca *f : on) {
		if (!f || !f->fx) continue;
		int w = (int)obs_source_get_width(f->scene), h = (int)obs_source_get_height(f->scene);
		if (w < 1 || h < 1) continue;
		Shot(f->next, f->scene, w, h); // no meio de outra troca, começa de onde ela está
		std::swap(f->next, f->old);
		f->kind = cfg.trans;
		f->from = os_gettime_ns();
		f->len = (uint64_t)max(50, cfg.transMs) * 1000000ull;
	}
	obs_leave_graphics();
}
static void Render(void *p, gs_effect_t *)
{
	Troca *f = (Troca *)p;
	uint64_t now = os_gettime_ns();
	gs_texture_t *a = f->from ? gs_texrender_get_texture(f->old) : nullptr;
	if (!a || now >= f->from + f->len) {
		f->from = 0;
		obs_source_skip_video_filter(f->self);
		return;
	}
	obs_source_t *t = obs_filter_get_target(f->self);
	int w = (int)obs_source_get_base_width(t), h = (int)obs_source_get_base_height(t);
	if (w < 1 || h < 1) return;
	if (f->fresh) { f->fresh = false; Shot(f->cur, t, w, h); }
	gs_texture_t *b = gs_texrender_get_texture(f->cur);
	if (!b) { obs_source_skip_video_filter(f->self); return; }
	float x = min(1.f, (now - f->from) / (float)f->len);
	const float raw = x;
	x = x < .5f ? 4 * x * x * x : 1 - (float)pow(-2 * x + 2, 3) / 2;
	auto par = [&](const char *n) { return gs_effect_get_param_by_name(f->fx, n); };
	gs_effect_set_texture(par("image"), b);
	gs_effect_set_texture(par("old"), a);
	gs_effect_set_float(par("t"), x);
	gs_effect_set_float(par("kind"), (float)f->kind);
	gs_effect_set_float(par("asp"), w / (float)h);
	gs_effect_set_float(par("u"), raw);
	for (int q = 0; q < 2; q++) { vec4 c; vec4_set(&c, (corDe[q] >> 16 & 255) / 255.f, (corDe[q] >> 8 & 255) / 255.f, (corDe[q] & 255) / 255.f, 1); gs_effect_set_vec4(par(q ? "c2" : "c1"), &c); }
	const int k = f->kind;
	const char *tech = k >= TROCA_TEMA ? "TTema" : k <= 3 ? "TSimple" : k <= 8 ? "TSlide" : k == 11 ? "TSoft" : k == 12 || k == 15 ? "TBlock" : "TShape";
	while (gs_effect_loop(f->fx, tech)) gs_draw_sprite(b, 0, w, h);
	if (k != TROCA_NOME || !nomeP || raw < .16f || raw > .97f) return;
	// O nome entra com a cor cobrindo a tela e vai embora junto com ela.
	float nw, nh, go = max(0.f, (raw - .7f) / .3f);
	ArteTamanho(nomeP, nw, nh);
	const float s = min(w * .78f / nw, h * .42f / nh);
	go = go * go * go * 1.3f * w;
	gs_matrix_push();
	gs_matrix_translate3f((w - nw * s) / 2 + go, (h - nh * s) / 2, 0);
	ArteDesenha(nomeP, nw * s, nh * s, 1, (raw - .16f) * f->len / 1e9 * 1.4);
	gs_matrix_pop();
}
void TrocaAdd(int k, obs_source_t *scene)
{
	obs_source_t *q = obs_source_create_private("fyw_troca", "Troca", nullptr);
	if (!q) return;
	obs_source_filter_add(scene, q);
	on[k] = (Troca *)obs_obj_get_data(q);
	if (on[k]) on[k]->scene = scene;
	obs_source_release(q);
}

// ---------- webcam inteira ----------
static obs_source_t *camSrc, *maskSrc;
static std::atomic<bool> maskWant{true};
void WholeMask(bool want) { maskWant = want; if (maskSrc) obs_source_set_enabled(maskSrc, want); }
obs_source_t *WholeMake(obs_source_t *cam, obs_source_t *mask)
{
	camSrc = cam;
	maskSrc = mask;
	return obs_source_create_private("fyw_cam_inteira", "Webcam inteira", nullptr);
}

// ---------- a tela embaçada atrás do aviso da pausa ----------
// A imagem encolhe pela metade algumas vezes e volta: fica macia e quase não pesa na placa de vídeo.
static const char *FXD = R"(
uniform float4x4 ViewProj;
uniform texture2d image;
uniform float2 px;
sampler_state S { Filter = Linear; AddressU = Clamp; AddressV = Clamp; };
struct V { float4 pos : POSITION; float2 uv : TEXCOORD0; };
V Vs(V i) { V o; o.pos = mul(float4(i.pos.xyz, 1.0), ViewProj); o.uv = i.uv; return o; }
float4 Down(V i) : TARGET
{
	float2 p = i.uv;
	float4 c = image.Sample(S, p) * 4.0;
	c += image.Sample(S, p - px) + image.Sample(S, p + px);
	c += image.Sample(S, p + float2(px.x, -px.y)) + image.Sample(S, p + float2(-px.x, px.y));
	return c / 8.0;
}
float4 Up(V i) : TARGET
{
	float2 p = i.uv;
	float4 c = image.Sample(S, p + float2(-px.x * 2.0, 0.0)) + image.Sample(S, p + float2(px.x * 2.0, 0.0));
	c += image.Sample(S, p + float2(0.0, -px.y * 2.0)) + image.Sample(S, p + float2(0.0, px.y * 2.0));
	c += (image.Sample(S, p + float2(-px.x, px.y)) + image.Sample(S, p + px)) * 2.0;
	c += (image.Sample(S, p + float2(px.x, -px.y)) + image.Sample(S, p - px)) * 2.0;
	return c / 12.0;
}
technique TDown { pass { vertex_shader = Vs(i); pixel_shader = Down(i); } }
technique TUp { pass { vertex_shader = Vs(i); pixel_shader = Up(i); } }
)";
struct Soft { obs_source_t *self = nullptr; gs_effect_t *fx = nullptr; gs_texrender_t *t[6] = {}; bool fresh = false; };
static std::vector<obs_source_t *> softs;
static std::atomic<int> softBy{0};
// by: 0 a 100. Desligado, o filtro sai do caminho e não custa nada.
void SoftSet(int by)
{
	softBy = max(0, min(100, by));
	for (auto *s : softs) if (obs_source_enabled(s) != (by > 0)) obs_source_set_enabled(s, by > 0);
}
void SoftAdd(obs_source_t *to)
{
	obs_source_t *q = to ? obs_source_create_private("fyw_embaca", "Tela da pausa", nullptr) : nullptr;
	if (!q) return;
	obs_source_set_enabled(q, false);
	obs_source_filter_add(to, q);
	softs.push_back(q); // fica com o app até o fim
}
void SoftEnd() { for (auto *s : softs) obs_source_release(s); softs.clear(); }
static void SoftDraw(void *p, gs_effect_t *)
{
	Soft *f = (Soft *)p;
	obs_source_t *t = obs_filter_get_target(f->self);
	const int w = t ? (int)obs_source_get_base_width(t) : 0, h = t ? (int)obs_source_get_base_height(t) : 0, by = softBy;
	if (!f->fx || by < 1 || w < 64 || h < 64) { obs_source_skip_video_filter(f->self); return; }
	const float deep = 1 + by / 100.f * 3.99f;
	const int n = (int)deep;
	const float off = .7f + .6f * (deep - n);
	auto par = [&](const char *q) { return gs_effect_get_param_by_name(f->fx, q); };
	auto pass = [&](gs_texture_t *from, const char *tech, int W, int H) {
		vec2 d;
		vec2_set(&d, off / gs_texture_get_width(from), off / gs_texture_get_height(from));
		gs_effect_set_texture(par("image"), from);
		gs_effect_set_vec2(par("px"), &d);
		while (gs_effect_loop(f->fx, tech)) gs_draw_sprite(from, 0, W, H);
	};
	if (f->fresh) {
		f->fresh = false;
		Shot(f->t[0], t, w, h);
		gs_blend_state_push();
		gs_blend_function(GS_BLEND_ONE, GS_BLEND_ZERO);
		auto to = [&](int i, int from, const char *tech) {
			gs_texture_t *a = gs_texrender_get_texture(f->t[from]);
			const int W = max(2, w >> i), H = max(2, h >> i);
			gs_texrender_reset(f->t[i]);
			if (!a || !gs_texrender_begin(f->t[i], W, H)) return;
			gs_ortho(0, (float)W, 0, (float)H, -100, 100);
			pass(a, tech, W, H);
			gs_texrender_end(f->t[i]);
		};
		for (int i = 1; i <= n; i++) to(i, i - 1, "TDown");
		for (int i = n - 1; i >= 1; i--) to(i, i + 1, "TUp");
		gs_blend_state_pop();
	}
	if (gs_texture_t *a = gs_texrender_get_texture(f->t[1])) pass(a, "TUp", w, h);
}

void RegisterTroca()
{
	static obs_source_info m{};
	m.id = "fyw_embaca";
	m.type = OBS_SOURCE_TYPE_FILTER;
	m.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CAP_DISABLED;
	m.get_name = [](void *) { return "Tela da pausa"; };
	m.create = [](obs_data_t *, obs_source_t *s) -> void * {
		Soft *f = new Soft;
		f->self = s;
		obs_enter_graphics();
		char *err = nullptr;
		f->fx = gs_effect_create(FXD, "embaca", &err);
		if (!f->fx) blog(LOG_WARNING, "Tela da pausa nao compilou: %s", err ? err : "");
		bfree(err);
		for (auto *&t : f->t) t = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
		obs_leave_graphics();
		return f;
	};
	m.destroy = [](void *p) {
		Soft *f = (Soft *)p;
		obs_enter_graphics();
		gs_effect_destroy(f->fx);
		for (auto *t : f->t) gs_texrender_destroy(t);
		obs_leave_graphics();
		delete f;
	};
	m.video_tick = [](void *p, float) { ((Soft *)p)->fresh = true; };
	m.video_render = SoftDraw;
	obs_register_source(&m);

	static obs_source_info i{};
	i.id = "fyw_troca";
	i.type = OBS_SOURCE_TYPE_FILTER;
	i.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CAP_DISABLED;
	i.get_name = [](void *) { return "Troca"; };
	i.create = [](obs_data_t *, obs_source_t *s) -> void * {
		Troca *f = new Troca;
		f->self = s;
		obs_enter_graphics();
		char *err = nullptr;
		f->fx = gs_effect_create(FX, "troca", &err);
		if (!f->fx) blog(LOG_WARNING, "Transicao nao compilou: %s", err ? err : "");
		bfree(err);
		for (auto **t : {&f->old, &f->next, &f->cur}) *t = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
		obs_leave_graphics();
		return f;
	};
	i.destroy = [](void *p) {
		Troca *f = (Troca *)p;
		obs_enter_graphics();
		for (Troca *&q : on) if (q == f) q = nullptr;
		gs_effect_destroy(f->fx);
		for (auto *t : {f->old, f->next, f->cur}) gs_texrender_destroy(t);
		obs_leave_graphics();
		delete f;
	};
	i.video_tick = [](void *p, float) { ((Troca *)p)->fresh = true; };
	i.video_render = Render;
	obs_register_source(&i);

	static obs_source_info c{};
	c.id = "fyw_cam_inteira";
	c.type = OBS_SOURCE_TYPE_INPUT;
	c.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_CAP_DISABLED;
	c.get_name = [](void *) { return "Webcam inteira"; };
	c.create = [](obs_data_t *, obs_source_t *s) -> void * { return s; };
	c.destroy = [](void *) {};
	c.get_width = [](void *) { return camSrc ? obs_source_get_width(camSrc) : 0u; };
	c.get_height = [](void *) { return camSrc ? obs_source_get_height(camSrc) : 0u; };
	c.video_render = [](void *, gs_effect_t *) {
		if (!camSrc) return;
		bool off = maskSrc && obs_source_enabled(maskSrc);
		if (off) obs_source_set_enabled(maskSrc, false);
		obs_source_video_render(camSrc);
		if (off) obs_source_set_enabled(maskSrc, maskWant);
	};
	obs_register_source(&c);
}
