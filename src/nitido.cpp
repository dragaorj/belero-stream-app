// Webcam melhorada: tira o chuvisco, recupera o detalhe e só então amplia para 4K.
// A ampliação e a nitidez final seguem o método do FidelityFX Super Resolution 1.0, da AMD (licença MIT):
// Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.
// Permission is hereby granted, free of charge, to any person obtaining a
// copy of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sublicense,
// and/or sell copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
// DEALINGS IN THE SOFTWARE.
#include "engine.h"
#include <algorithm>
#include <obs.h>
#include <graphics/vec2.h>
#include <graphics/vec4.h>

static const char *FX = R"(
uniform float4x4 ViewProj;
uniform texture2d image;
uniform texture2d old;
uniform float2 px;
uniform float2 size;
uniform float keep;
sampler_state S { Filter = Linear; AddressU = Clamp; AddressV = Clamp; };
struct V { float4 pos : POSITION; float2 uv : TEXCOORD0; };
V Vs(V i) { V o; o.pos = mul(float4(i.pos.xyz, 1.0), ViewProj); o.uv = i.uv; return o; }
float Lum(float3 c) { return dot(c, float3(0.299, 0.587, 0.114)); }

// Onde nada se mexe, os quadros se somam e o chuvisco some. Onde há movimento, vale só o quadro novo.
float4 Clean(V i) : TARGET
{
	float4 c = image.Sample(S, i.uv);
	float3 s = c.rgb;
	float n = 1.0;
	float3 far = float3(0.0, 0.0, 0.0);
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		float2 q = i.uv + float2(x, y) * px * 1.5;
		float3 k = image.Sample(S, q).rgb;
		far += k - old.Sample(S, q).rgb;
		float3 d = k - c.rgb;
		float w = exp(-dot(d, d) * 350.0) * 0.6;
		s += k * w;
		n += w;
	}
	// A diferença com sinal: o chuvisco se cancela na média, o movimento não.
	float3 was = old.Sample(S, i.uv).rgb;
	float m = max(Lum(abs(far / 9.0)), Lum(abs(c.rgb - was)) * 0.4);
	return float4(lerp(s / n, was, keep * (1.0 - smoothstep(0.009, 0.026, m))), c.a);
}
// Realça o detalhe fino e o médio, sem deixar halo em volta dos contornos.
float4 Detail(V i) : TARGET
{
	float4 c = image.Sample(S, i.uv);
	float a = Lum(c.rgb);
	float lo = a;
	float hi = a;
	float g1 = a * 4.0;
	float g2 = 0.0;
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		float2 o = float2(x, y);
		float v = Lum(image.Sample(S, i.uv + o * px).rgb);
		float w = 2.0 - 0.5 * dot(o, o);
		if (x != 0 || y != 0) g1 += v * w * 1.0;
		lo = min(lo, v);
		hi = max(hi, v);
		g2 += Lum(image.Sample(S, i.uv + o * px * 3.5).rgb);
	}
	g1 /= 14.0;
	g2 /= 9.0;
	float d = (a - g1) * 1.5 + (g1 - g2) * 0.45;
	d *= smoothstep(0.002, 0.012, abs(d));
	d = clamp(a + d, max(0.0, lo - 0.035), min(1.0, hi + 0.012)) - a;
	return float4(saturate(c.rgb + float3(d, d, d)), c.a);
}
float3 EdgeDir(float w, float lA, float lB, float lC, float lD, float lE)
{
	float x = lD - lB;
	float y = lE - lA;
	float lx = saturate(abs(x) / max(max(abs(lD - lC), abs(lC - lB)), 0.00001));
	float ly = saturate(abs(y) / max(max(abs(lE - lC), abs(lC - lA)), 0.00001));
	return float3(x, y, lx * lx + ly * ly) * w;
}
float4 Tap(float2 off, float2 dir, float2 len, float lob, float clp, float4 c)
{
	float2 v = float2(dot(off, dir), dot(off, float2(-dir.y, dir.x))) * len;
	float d2 = min(dot(v, v), clp);
	float wB = 0.4 * d2 - 1.0;
	float wA = lob * d2 - 1.0;
	wB = 1.5625 * wB * wB - 0.5625;
	float w = wB * wA * wA;
	return float4(c.rgb * w, w);
}
float4 At(float2 p) { return image.Sample(S, (p + float2(0.5, 0.5)) * px); }
// Amplia seguindo a direção de cada contorno, em vez de borrar igual para todo lado.
float4 Big(V i) : TARGET
{
	float2 pp = i.uv * size - float2(0.5, 0.5);
	float2 fp = floor(pp);
	pp -= fp;
	float4 b = At(fp + float2(0.0, -1.0));
	float4 c = At(fp + float2(1.0, -1.0));
	float4 e = At(fp + float2(-1.0, 0.0));
	float4 f = At(fp);
	float4 g = At(fp + float2(1.0, 0.0));
	float4 h = At(fp + float2(2.0, 0.0));
	float4 ii = At(fp + float2(-1.0, 1.0));
	float4 j = At(fp + float2(0.0, 1.0));
	float4 k = At(fp + float2(1.0, 1.0));
	float4 l = At(fp + float2(2.0, 1.0));
	float4 n = At(fp + float2(0.0, 2.0));
	float4 o = At(fp + float2(1.0, 2.0));
	float fL = Lum(f.rgb);
	float gL = Lum(g.rgb);
	float jL = Lum(j.rgb);
	float kL = Lum(k.rgb);
	float3 q = EdgeDir((1.0 - pp.x) * (1.0 - pp.y), Lum(b.rgb), Lum(e.rgb), fL, gL, jL)
	         + EdgeDir(pp.x * (1.0 - pp.y), Lum(c.rgb), fL, gL, Lum(h.rgb), kL)
	         + EdgeDir((1.0 - pp.x) * pp.y, fL, Lum(ii.rgb), jL, kL, Lum(n.rgb))
	         + EdgeDir(pp.x * pp.y, gL, jL, kL, Lum(l.rgb), Lum(o.rgb));
	float r = dot(q.xy, q.xy);
	float2 dir = r < 0.00003 ? float2(1.0, 0.0) : q.xy / sqrt(max(r, 0.00001));
	float len = q.z * 0.5;
	len *= len;
	float st = 1.0 / max(abs(dir.x), abs(dir.y));
	float2 len2 = float2(1.0 + (st - 1.0) * len, 1.0 - 0.5 * len);
	float lob = 0.5 - 0.29 * len;
	float clp = 1.0 / lob;
	float4 s = Tap(float2(0.0, -1.0) - pp, dir, len2, lob, clp, b)
	         + Tap(float2(1.0, -1.0) - pp, dir, len2, lob, clp, c)
	         + Tap(float2(-1.0, 1.0) - pp, dir, len2, lob, clp, ii)
	         + Tap(float2(0.0, 1.0) - pp, dir, len2, lob, clp, j)
	         + Tap(float2(0.0, 0.0) - pp, dir, len2, lob, clp, f)
	         + Tap(float2(-1.0, 0.0) - pp, dir, len2, lob, clp, e)
	         + Tap(float2(1.0, 1.0) - pp, dir, len2, lob, clp, k)
	         + Tap(float2(2.0, 1.0) - pp, dir, len2, lob, clp, l)
	         + Tap(float2(2.0, 0.0) - pp, dir, len2, lob, clp, h)
	         + Tap(float2(1.0, 0.0) - pp, dir, len2, lob, clp, g)
	         + Tap(float2(1.0, 2.0) - pp, dir, len2, lob, clp, o)
	         + Tap(float2(0.0, 2.0) - pp, dir, len2, lob, clp, n);
	float3 lo = min(min(f.rgb, g.rgb), min(j.rgb, k.rgb));
	float3 hi = max(max(f.rgb, g.rgb), max(j.rgb, k.rgb));
	return float4(clamp(s.rgb / s.a, lo, hi), image.Sample(S, i.uv).a);
}
// Nitidez final, já no tamanho grande.
float4 Sharp(V i) : TARGET
{
	float4 e = image.Sample(S, i.uv);
	float3 b = image.Sample(S, i.uv + float2(0.0, -px.y)).rgb;
	float3 d = image.Sample(S, i.uv + float2(-px.x, 0.0)).rgb;
	float3 f = image.Sample(S, i.uv + float2(px.x, 0.0)).rgb;
	float3 h = image.Sample(S, i.uv + float2(0.0, px.y)).rgb;
	float3 lo = min(min(b, d), min(f, h));
	float3 hi = max(max(b, d), max(f, h));
	float3 l3 = max(-lo / max(4.0 * hi, float3(0.0001, 0.0001, 0.0001)), (float3(1.0, 1.0, 1.0) - hi) / min(4.0 * lo - float3(4.0, 4.0, 4.0), float3(-0.0001, -0.0001, -0.0001)));
	float lobe = max(-0.1875, min(max(l3.r, max(l3.g, l3.b)), 0.0)) * 0.85;
	return float4(saturate((lobe * (b + d + f + h) + e.rgb) / (4.0 * lobe + 1.0)), e.a);
}
technique TClean { pass { vertex_shader = Vs(i); pixel_shader = Clean(i); } }
technique TDetail { pass { vertex_shader = Vs(i); pixel_shader = Detail(i); } }
technique TBig { pass { vertex_shader = Vs(i); pixel_shader = Big(i); } }
technique TSharp { pass { vertex_shader = Vs(i); pixel_shader = Sharp(i); } }
)";

struct Nitido {
	obs_source_t *self;
	gs_effect_t *fx = nullptr;
	gs_texrender_t *raw = nullptr, *hist[2] = {}, *mid = nullptr, *big = nullptr, *out = nullptr;
	int at = 0;
	uint32_t w = 0, h = 0;
	bool fresh = true, had = false;
};
static void Size(uint32_t w, uint32_t h, uint32_t &W, uint32_t &H)
{
	W = w; H = h;
	if (!w || !h) return;
	const double k = std::min(3840. / w, 2160. / h);
	if (k > 1) { W = (uint32_t)(w * k / 2 + .5) * 2; H = (uint32_t)(h * k / 2 + .5) * 2; }
}
static gs_eparam_t *Par(Nitido *f, const char *n) { return gs_effect_get_param_by_name(f->fx, n); }
static gs_texture_t *Pass(Nitido *f, gs_texrender_t *to, gs_texture_t *from, uint32_t w, uint32_t h, const char *tech)
{
	gs_texrender_reset(to);
	if (!from || !gs_texrender_begin(to, w, h)) return nullptr;
	const float iw = (float)gs_texture_get_width(from), ih = (float)gs_texture_get_height(from);
	vec2 v;
	gs_ortho(0, (float)w, 0, (float)h, -100, 100);
	gs_effect_set_texture(Par(f, "image"), from);
	vec2_set(&v, 1 / iw, 1 / ih);
	gs_effect_set_vec2(Par(f, "px"), &v);
	vec2_set(&v, iw, ih);
	gs_effect_set_vec2(Par(f, "size"), &v);
	while (gs_effect_loop(f->fx, tech)) gs_draw_sprite(from, 0, w, h);
	gs_texrender_end(to);
	return gs_texrender_get_texture(to);
}
static void Render(void *p, gs_effect_t *)
{
	Nitido *f = (Nitido *)p;
	obs_source_t *t = obs_filter_get_target(f->self);
	const uint32_t w = obs_source_get_base_width(t), h = obs_source_get_base_height(t);
	if (!w || !h || !f->fx) { obs_source_skip_video_filter(f->self); return; }
	uint32_t W, H;
	Size(w, h, W, H);
	if (f->fresh || w != f->w || h != f->h) {
		if (w != f->w || h != f->h) f->had = false;
		f->w = w; f->h = h;
		f->fresh = false;
#ifdef FYW_MEDIR
		static gs_timer_t *tm; static gs_timer_range_t *tr; static int tn;
		if (!tm) { tm = gs_timer_create(); tr = gs_timer_range_create(); }
		const bool tw = ++tn % 120 == 1;
		if (tn % 120 == 20) { bool dj; uint64_t hz, tk; if (gs_timer_range_get_data(tr, &dj, &hz) && !dj && gs_timer_get_data(tm, &tk)) blog(LOG_INFO, "NITIDO %.3f ms %ux%u -> %ux%u", tk * 1000. / hz, w, h, W, H); }
		if (tw) { gs_timer_range_begin(tr); gs_timer_begin(tm); }
#endif
		gs_blend_state_push();
		gs_reset_blend_state();
		gs_enable_blending(false);
		gs_texrender_reset(f->raw);
		if (gs_texrender_begin(f->raw, w, h)) {
			vec4 z;
			vec4_zero(&z);
			gs_clear(GS_CLEAR_COLOR, &z, 0, 0);
			gs_ortho(0, (float)w, 0, (float)h, -100, 100);
			obs_source_video_render(t);
			gs_texrender_end(f->raw);
		}
		if (gs_texture_t *im = gs_texrender_get_texture(f->raw)) {
			gs_texture_t *was = f->had ? gs_texrender_get_texture(f->hist[f->at]) : nullptr;
			gs_effect_set_texture(Par(f, "old"), was ? was : im);
			gs_effect_set_float(Par(f, "keep"), was ? .8f : 0);
			f->at ^= 1;
			gs_texture_t *q = Pass(f, f->hist[f->at], im, w, h, "TClean");
			f->had = q != nullptr;
			q = Pass(f, f->mid, q, w, h, "TDetail");
			if (W != w) q = Pass(f, f->big, q, W, H, "TBig");
			Pass(f, f->out, q, W, H, "TSharp");
		}
		gs_blend_state_pop();
#ifdef FYW_MEDIR
		if (tw) { gs_timer_end(tm); gs_timer_range_end(tr); }
#endif
	}
	gs_texture_t *im = gs_texrender_get_texture(f->out);
	if (!im) return;
	gs_effect_t *d = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	gs_effect_set_texture(gs_effect_get_param_by_name(d, "image"), im);
	while (gs_effect_loop(d, "Draw")) gs_draw_sprite(im, 0, W, H);
}
static void *Create(obs_data_t *, obs_source_t *s)
{
	Nitido *f = new Nitido;
	f->self = s;
	obs_enter_graphics();
	char *err = nullptr;
	f->fx = gs_effect_create(FX, "fyw_nitido", &err);
	if (!f->fx) blog(LOG_WARNING, "Webcam em 4K: %s", err ? err : "?");
	bfree(err);
	for (auto *&t : f->hist) t = gs_texrender_create(GS_RGBA16F, GS_ZS_NONE);
	for (auto **t : {&f->raw, &f->mid, &f->big, &f->out}) *t = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	obs_leave_graphics();
	return f;
}
static void Destroy(void *p)
{
	Nitido *f = (Nitido *)p;
	obs_enter_graphics();
	gs_effect_destroy(f->fx);
	for (auto *t : {f->raw, f->hist[0], f->hist[1], f->mid, f->big, f->out}) gs_texrender_destroy(t);
	obs_leave_graphics();
	delete f;
}
static uint32_t Side(void *p, bool tall)
{
	obs_source_t *t = obs_filter_get_target(((Nitido *)p)->self);
	uint32_t W = 0, H = 0;
	if (t) Size(obs_source_get_base_width(t), obs_source_get_base_height(t), W, H);
	return tall ? H : W;
}
void RegisterNitido()
{
	static obs_source_info i{};
	i.id = "fyw_nitido";
	i.type = OBS_SOURCE_TYPE_FILTER;
	i.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CAP_DISABLED;
	i.get_name = [](void *) { return "Webcam em 4K"; };
	i.create = Create;
	i.destroy = Destroy;
	i.get_width = [](void *p) { return Side(p, false); };
	i.get_height = [](void *p) { return Side(p, true); };
	i.video_tick = [](void *p, float) { ((Nitido *)p)->fresh = true; };
	i.video_render = Render;
	obs_register_source(&i);
}
