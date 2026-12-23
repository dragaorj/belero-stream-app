// Transições: quando a cena muda, a imagem de antes fica guardada e se mistura com a nova.
// E a webcam inteira do modo dividido em pé, sem o recorte da forma.
#include "engine.h"
#include <algorithm>
using std::max;
using std::min;
#include <obs.h>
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
	x = x < .5f ? 4 * x * x * x : 1 - (float)pow(-2 * x + 2, 3) / 2;
	auto par = [&](const char *n) { return gs_effect_get_param_by_name(f->fx, n); };
	gs_effect_set_texture(par("image"), b);
	gs_effect_set_texture(par("old"), a);
	gs_effect_set_float(par("t"), x);
	gs_effect_set_float(par("kind"), (float)f->kind);
	gs_effect_set_float(par("asp"), w / (float)h);
	const int k = f->kind;
	const char *tech = k <= 3 ? "TSimple" : k <= 8 ? "TSlide" : k == 11 ? "TSoft" : k == 12 || k == 15 ? "TBlock" : "TShape";
	while (gs_effect_loop(f->fx, tech)) gs_draw_sprite(b, 0, w, h);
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
