// Overlays animados: moldura da webcam, nome, redes sociais, texto solto e tela cheia.
// Tudo é desenhado na placa de vídeo, a partir da distância até a borda de cada letra ou forma.
#include "pacote.h"
#include "engine.h"
#include <algorithm>
using std::max;
using std::min;
#include <objidl.h>
#include <gdiplus.h>
#include "arte.h"
#include <cmath>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <atomic>
#include <vector>
#include <obs.h>
#include <util/platform.h>
#include <graphics/matrix4.h>
#include <graphics/vec2.h>
#include <graphics/vec4.h>
using namespace Gdiplus;

void (*arteIcone)(int id, Graphics &g, float s) = nullptr;
FontCollection *arteFontes = nullptr;

static const char *FX = R"(
uniform float4x4 ViewProj;
uniform texture2d image;
uniform float t;
uniform float sty;
uniform float4 c1;
uniform float4 c2;
uniform float4 c3;
uniform float glow;
uniform float al;
uniform float aa;
uniform float ph;
uniform float thick;
uniform float pad;
uniform float wid;
uniform float fill;
uniform float faixa;
uniform float2 org;
uniform float2 size;
uniform float2 box;
sampler_state S { Filter = Linear; AddressU = Clamp; AddressV = Clamp; };
struct V { float4 pos : POSITION; float2 uv : TEXCOORD0; };
V Vs(V i) { V o; o.pos = mul(float4(i.pos.xyz, 1.0), ViewProj); o.uv = i.uv; return o; }
float Rnd(float2 p) { float3 q = frac(float3(p.x, p.y, p.x) * 0.1031); q += dot(q, float3(q.y, q.z, q.x) + 33.33); return frac((q.x + q.y) * q.z); }
float Noi(float2 p)
{
	float2 a = floor(p);
	float2 f = p - a;
	f = f * f * (3.0 - 2.0 * f);
	return lerp(lerp(Rnd(a), Rnd(a + float2(1.0, 0.0)), f.x), lerp(Rnd(a + float2(0.0, 1.0)), Rnd(a + float2(1.0, 1.0)), f.x), f.y);
}
float Fbm(float2 p) { return Noi(p) * 0.55 + Noi(p * 2.1 + 7.3) * 0.3 + Noi(p * 4.3 + 3.1) * 0.15; }
float D(float2 q) { return image.Sample(S, q).r; }
float Cov(float d) { return 1.0 - smoothstep(-aa, aa, d); }
float Lin(float d, float w) { return 1.0 - smoothstep(w - aa, w + aa, abs(d)); }
float4 Over(float4 a, float4 b) { return a + b * (1.0 - a.a); }
// A cor nunca passa do tanto de tinta: senão a miniatura estoura.
float4 Conter(float4 r) { float a = clamp(r.a, 0.0, 1.0); return float4(clamp(r.rgb, float3(0.0, 0.0, 0.0), float3(a, a, a)), a); }
float4 Ink(float3 c, float a) { float k = clamp(a, 0.0, 1.0); return float4(c * k, k); }
float Star(float2 p, float n)
{
	float2 c = floor(p);
	float r = Rnd(c + n);
	float2 o = p - c - 0.5 - (float2(Rnd(c + n + 3.7), Rnd(c + n + 9.1)) - 0.5) * 0.5;
	float k = max(0.0, sin(t * (1.0 + 2.5 * r) + r * 40.0));
	float s = 0.10 + 0.22 * r;
	float b = max(0.0, 1.0 - (abs(o.x) + abs(o.y)) / s);
	float e = max(0.0, 1.0 - sqrt(abs(o.x * o.y)) * 26.0) * max(0.0, 1.0 - length(o) / (s * 1.5));
	return step(0.45, r) * k * max(b * b, e);
}
)"
#include "arte_novos.inl"
R"(float4 Letra(V i) : TARGET
{
	float2 uv = i.uv;
	float2 p = org + uv * size;
	float2 q = uv;
	if (sty > 3.5 && sty < 4.5) {
		float s0 = floor(t * 9.0);
		float l0 = floor(p.y * 9.0);
		q.x += (Rnd(float2(l0, s0)) - 0.5) * 0.34 * step(0.86, Rnd(float2(s0, l0 + 7.0))) / size.x;
	}
	if (sty > 5.5 && sty < 6.5) q = ((floor(p * 15.0) + 0.5) / 15.0 - org) / size;
	if (sty > 7.5 && sty < 8.5) q.y += sin(p.x * 5.0 + t * 3.0) * 0.022 / size.y;
	float d = D(q);
	float o = max(d, 0.0);
	float win = clamp(1.0 - o / pad, 0.0, 1.0);
	win = win * win * (3.0 - 2.0 * win);
	float in0 = Cov(d);
	float4 r = float4(0.0, 0.0, 0.0, 0.0);
	if (sty > 9.5 && sty < 29.5) return Conter(LetraN(p, q, d, win)) * al;
	if (sty > 29.5) {
		r = Ink(c3.rgb, in0);
		r = Over(r, Ink(float3(0.0, 0.0, 0.0), exp(-o * 9.0) * 0.45 * win));
	} else if (sty < 0.5) {
		float f = 1.0 - 0.6 * step(0.965, Rnd(float2(ph, floor(t * 11.0))));
		float3 core = lerp(c3.rgb, c1.rgb, smoothstep(-0.055, 0.0, d));
		r = Ink(core, in0 * (0.35 + 0.65 * f));
		float g = (exp(-o * 13.0) * 0.95) * glow * win * f;
		r = Over(r, Ink(c1.rgb, g));
		r = Over(r, Ink(c2.rgb, exp(-o * 5.0) * 0.5 * glow * win * f));
	} else if (sty < 1.5) {
		float x = frac(t * 0.22) * (wid + 5.0) - 2.5;
		float k = p.x + p.y * 0.35 - x;
		float l = k > 0.0 ? exp(-k * 9.0) : exp(k * 1.5);
		r = Ink(lerp(c3.rgb, c1.rgb, l), in0);
		r = Over(r, Ink(lerp(c2.rgb, c1.rgb, l), Lin(d - 0.035, 0.012) * (0.35 + l)));
		r = Over(r, Ink(c1.rgb, exp(-o * 8.0) * l * glow * win));
	} else if (sty < 2.5) {
		float3 g3 = lerp(c1.rgb, c2.rgb, 0.5 + 0.5 * sin(p.x * 1.25 - t * 1.5 + p.y));
		r = Ink(lerp(g3, c3.rgb, 0.28 * (1.0 - smoothstep(0.1, 0.55, p.y))), in0);
		r = Over(r, Ink(g3, exp(-o * 7.0) * 0.6 * glow * win));
	} else if (sty < 3.5) {
		float n = Noi(p * 8.0 + float2(t * 3.0, floor(t * 14.0) * 5.1)) - 0.5;
		float n2 = Noi(p * 6.0 + float2(floor(t * 11.0) * 3.7, t * 2.0)) - 0.5;
		float gate = smoothstep(0.35, 0.75, Noi(float2(p.x * 1.6 + 3.0, t * 2.6)));
		r = Ink(c3.rgb, in0);
		float b = 0.010 / (abs(d - 0.07 + n * 0.22) + 0.012) * gate;
		float b2 = 0.008 / (abs(d - 0.10 + n2 * 0.26) + 0.012) * (1.0 - gate);
		r = Over(r, Ink(lerp(c1.rgb, float3(1.0, 1.0, 1.0), clamp(b * 0.7, 0.0, 0.8)), b * win));
		r = Over(r, Ink(c2.rgb, b2 * win));
		r = Over(r, Ink(c1.rgb, exp(-o * 8.0) * 0.6 * glow * win));
	} else if (sty < 4.5) {
		float j = 0.026 + 0.05 * step(0.88, Rnd(float2(floor(t * 7.0), 2.0)));
		float a1 = Cov(D(q + float2(j / size.x, 0.0)));
		float a2 = Cov(D(q - float2(j / size.x, 0.012 / size.y)));
		r = Ink(c3.rgb, in0);
		r = Over(r, Ink(c1.rgb, a1));
		r = Over(r, Ink(c2.rgb, a2));
		r = Over(r, Ink(c1.rgb, exp(-o * 10.0) * 0.35 * glow * win));
	} else if (sty < 5.5) {
		float n = Fbm(float2(p.x * 4.5, p.y * 3.6 + t * 2.4));
		float up = D(q + float2((n - 0.5) * 0.10 / size.x, 0.15 * n / size.y));
		float e = clamp(1.0 - max(up, 0.0) / (pad * 0.85), 0.0, 1.0);
		float f = clamp(e * 2.0 - n * 1.75, 0.0, 1.0) * win;
		r = Ink(lerp(c3.rgb, c1.rgb, smoothstep(0.15, 0.9, p.y)), in0);
		r = Over(r, Ink(lerp(c2.rgb, c1.rgb, smoothstep(0.2, 0.9, f)), f * (0.5 + 0.5 * glow)));
	} else if (sty < 6.5) {
		float2 sh = float2(0.0667, 0.0667) / size;
		r = Ink(c3.rgb, step(d, 0.0));
		r = Over(r, Ink(c1.rgb, step(d, 0.055)));
		r = Over(r, Ink(c2.rgb, step(D(q - sh), 0.055)));
		r = Over(r, Ink(c2.rgb, exp(-o * 9.0) * 0.4 * glow * win));
	} else if (sty < 7.5) {
		float s1 = 0.80 + 0.20 * step(0.5, frac(p.y * 16.0 - t * 0.8));
		float y = frac(t * 0.35) * 2.2 - 0.5;
		float l = exp(-abs(p.y - y) * 14.0);
		r = Ink(lerp(c3.rgb * s1, c1.rgb, l), in0);
		r = Over(r, Ink(c1.rgb, Lin(d - 0.055, 0.007) * (0.55 + l)));
		r = Over(r, Ink(c1.rgb, exp(-o * 9.0) * 0.4 * glow * win));
	} else if (sty < 8.5) {
		float lv = 0.42 + 0.09 * sin(p.x * 3.1 + t * 2.3) + 0.05 * sin(p.x * 5.7 - t * 3.1);
		float w0 = smoothstep(lv - aa, lv + aa, p.y);
		float3 wa = lerp(c1.rgb, c2.rgb, smoothstep(lv, 1.05, p.y));
		wa = lerp(wa, float3(1.0, 1.0, 1.0), 0.6 * Lin(p.y - lv, 0.012));
		r = Ink(lerp(c3.rgb, wa, w0), in0);
		r = Over(r, Ink(c1.rgb, exp(-o * 8.0) * 0.55 * glow * win));
	} else {
		float s2 = Star(p * 5.0 + float2(0.0, -t * 0.12), 1.0) + Star(p * 8.0 + float2(t * 0.1, 0.0), 21.0);
		r = Ink(lerp(c3.rgb, c1.rgb, smoothstep(0.25, 1.0, p.y)), in0);
		r = r * (1.0 - clamp(s2, 0.0, 1.0) * in0 * 0.5) + Ink(float3(1.0, 1.0, 1.0), s2 * in0 * 0.5);
		r = Over(r, Ink(lerp(c2.rgb, float3(1.0, 1.0, 1.0), 0.6), s2 * win));
		r = Over(r, Ink(c2.rgb, exp(-o * 6.0) * 0.55 * glow * win));
	}
	return r * al;
}
)"
R"(// A linha viva em volta de uma forma. d: distância da borda; s: a volta, de 0 a 1; per: o tamanho da volta.
float4 Borda(float d, float2 p, float2 b, float s, float per)
{
	float o = abs(d);
	float w = thick;
	float win = clamp(1.0 - max(d, -d * 2.5) / pad, 0.0, 1.0);
	win = win * win * (3.0 - 2.0 * win);
	float4 r = float4(0.0, 0.0, 0.0, 0.0);
	if (sty < 0.5) {
		float f = 1.0 - 0.45 * step(0.97, Rnd(float2(floor(t * 13.0), 4.0)));
		float e = abs(d - w * 1.2);
		float e2 = abs(d - w * 5.2);
		r = Ink(lerp(float3(1.0, 1.0, 1.0), c1.rgb, smoothstep(w * 0.15, w, e)), Lin(d - w * 1.2, w) * f);
		r = Over(r, Ink(lerp(float3(1.0, 1.0, 1.0), c2.rgb, smoothstep(0.0, w * 0.55, e2)), Lin(d - w * 5.2, w * 0.5)));
		r = Over(r, Ink(c1.rgb, exp(-e * 24.0) * 0.8 * glow * win * f));
		r = Over(r, Ink(c2.rgb, exp(-e2 * 20.0) * 0.55 * glow * win));
	} else if (sty < 1.5) {
		float a = frac(s - t * 0.13);
		float b2 = frac(s + 0.5 - t * 0.13);
		float l1 = pow(a, 5.0);
		float l2 = pow(b2, 5.0);
		float l = max(l1, l2);
		float3 c = lerp(c2.rgb, c1.rgb, step(l2, l1));
		r = Ink(lerp(c, float3(1.0, 1.0, 1.0), smoothstep(0.75, 1.0, l)), Lin(d - w, w * (0.55 + l)) * (0.28 + l));
		r = Over(r, Ink(c, exp(-abs(d - w) * 15.0) * l * 1.2 * glow * win));
	} else if (sty < 2.5) {
		float3 c = lerp(c1.rgb, c2.rgb, 0.5 + 0.5 * cos(6.28318 * (s * 2.0 - t * 0.22)));
		r = Ink(c, Lin(d - w * 1.6, w * 1.8));
		r = Over(r, Ink(c, exp(-max(d, 0.0) * 13.0) * 0.6 * glow * win * step(0.0, d)));
	} else if (sty < 3.5) {
		float n = Noi(p * 9.0 + float2(t * 2.0, floor(t * 15.0) * 3.3)) - 0.5;
		float n2 = Noi(p * 6.5 + float2(floor(t * 12.0) * 5.7, -t)) - 0.5;
		float g = smoothstep(0.3, 0.7, Noi(p * 1.4 + float2(t * 1.7, 0.0)));
		float b3 = 0.0045 / (abs(d - 0.03 + n * 0.16) + 0.004) * (0.35 + g);
		float b4 = 0.0040 / (abs(d - 0.045 + n2 * 0.20) + 0.004) * (1.1 - g);
		r = Ink(lerp(c1.rgb, float3(1.0, 1.0, 1.0), clamp(b3 * 0.8, 0.0, 0.85)), b3 * win);
		r = Over(r, Ink(lerp(c2.rgb, float3(1.0, 1.0, 1.0), clamp(b4 * 0.5, 0.0, 0.6)), b4 * win));
		r = Over(r, Ink(c1.rgb, Lin(d - w * 0.5, w * 0.7)));
		r = Over(r, Ink(c1.rgb, exp(-o * 14.0) * 0.7 * glow * win));
	} else if (sty < 4.5) {
		float s0 = floor(t * 8.0);
		float l0 = floor(p.y * 14.0);
		float hit = step(0.78, Rnd(float2(l0, s0)));
		float j = w * 1.4 + hit * w * 5.0 * Rnd(float2(s0, l0));
		r = Ink(c3.rgb, Lin(d - w * 0.8, w * 0.9) * (1.0 - hit));
		r = Over(r, Ink(c1.rgb, Lin(d - w * 0.8 - j * sign(p.x + 0.001), w * 0.9)));
		r = Over(r, Ink(c2.rgb, Lin(d - w * 0.8 + j * sign(p.x + 0.001), w * 0.9)));
		r = Over(r, Ink(lerp(c1.rgb, c2.rgb, step(0.5, frac(s0 * 0.5))), hit * step(0.7, Rnd(float2(floor(p.x * 22.0), l0 + s0))) * step(0.0, d) * step(d, w * 7.0)));
		r = Over(r, Ink(c1.rgb, exp(-o * 20.0) * 0.4 * glow * win));
	} else if (sty < 5.5) {
		float n = Fbm(float2(p.x * 7.0, p.y * 5.0 + t * 1.9));
		float hi = pad * (0.62 + 0.38 * clamp(0.5 - p.y / (2.0 * b.y), 0.0, 1.0));
		float f = clamp((1.0 - max(d, 0.0) / hi) * 1.9 - n * 1.9, 0.0, 1.0) * smoothstep(-w * 1.5, 0.0, d);
		r = Ink(lerp(c1.rgb, float3(1.0, 1.0, 1.0), 0.45), Lin(d - w * 0.5, w * 0.6));
		r = Over(r, Ink(lerp(c2.rgb, lerp(c1.rgb, float3(1.0, 1.0, 1.0), smoothstep(0.75, 1.0, f) * 0.6), smoothstep(0.1, 0.65, f)), f * (0.6 + 0.4 * glow)));
	} else if (sty < 6.5) {
		float z = w * 2.2;
		float2 c = floor(p / z);
		float r0 = Rnd(c + 3.0);
		float k = floor(max(d, 0.0) / z);
		float on = step(0.0, d) * (1.0 - step(0.5, k)) + step(0.0, d) * step(0.5, k) * (1.0 - step(3.5, k)) * step(0.35 + 0.17 * k, frac(r0 + floor(t * 3.0 + r0 * 5.0) * 0.37));
		float2 g2 = abs(p / z - c - 0.5);
		on *= step(max(g2.x, g2.y), 0.44);
		r = Ink(lerp(c1.rgb, c2.rgb, step(0.5, frac(r0 * 7.0 + floor(t * 2.0) * 0.31))), on);
		r = Over(r, Ink(c1.rgb, exp(-o * 18.0) * 0.4 * glow * win));
	} else if (sty < 7.5) {
		float m = min(b.x, b.y);
		float cx = step(b.x - m * 0.42, abs(p.x));
		float cy = step(b.y - m * 0.42, abs(p.y));
		float cor = cx * cy;
		float e = frac(s - t * 0.09);
		r = Ink(c1.rgb, Lin(d - w * 2.4, w * 1.3) * cor);
		r = Over(r, Ink(c3.rgb, Lin(d - w * 0.4, w * 0.28) * 0.75));
		r = Over(r, Ink(c2.rgb, Lin(d - w * 6.0, w * 0.35) * step(0.5, frac(s * per * 9.0)) * (1.0 - cor)));
		r = Over(r, Ink(c1.rgb, Lin(d - w * 4.2, w * 0.7) * smoothstep(0.93, 0.95, e)));
		r = Over(r, Ink(c1.rgb, exp(-abs(d - w * 2.4) * 18.0) * 0.55 * cor * glow * win));
	} else if (sty < 8.5) {
		float n0 = max(3.0, floor(per * 1.6));
		float a = w * 2.2;
		float y1 = w * 2.4 + a * sin(6.28318 * n0 * s + t * 2.2);
		float y2 = w * 3.6 + a * 1.3 * sin(6.28318 * (n0 + 1.0) * s - t * 1.7);
		float y3 = w * 1.6 + a * 0.8 * sin(6.28318 * (n0 + 2.0) * s + t * 2.9);
		float3 g3 = lerp(c1.rgb, c2.rgb, 0.5 + 0.5 * sin(6.28318 * s + t));
		r = Ink(c3.rgb, Lin(d - y3, w * 0.35));
		r = Over(r, Ink(g3, step(0.0, d) * (1.0 - smoothstep(y1 - aa, y1 + aa, d))));
		r = Over(r, Ink(c2.rgb, step(0.0, d) * (1.0 - smoothstep(y2 - aa, y2 + aa, d)) * 0.45));
		r = Over(r, Ink(c1.rgb, exp(-max(d, 0.0) * 12.0) * 0.5 * glow * win * step(0.0, d)));
	} else {
		float k = smoothstep(-0.01, 0.01, d) * (1.0 - smoothstep(pad * 0.45, pad * 0.95, d));
		float s3 = Star(p * 13.0 + float2(t * 0.25, -t * 0.15), 1.0) + Star(p * 21.0 + float2(-t * 0.2, t * 0.1), 31.0);
		float sh = 0.55 + 0.45 * sin(6.28318 * (s * 3.0 - t * 0.3));
		r = Ink(lerp(c1.rgb, c3.rgb, sh * 0.6), Lin(d - w * 0.6, w * 0.6));
		r = Over(r, Ink(lerp(float3(1.0, 1.0, 1.0), c2.rgb, 0.35), s3 * k));
		r = Over(r, Ink(c1.rgb, exp(-o * 13.0) * 0.65 * glow * win));
	}
	return r;
}
)"
R"(float Volta(float2 p, float2 b)
{
	float2 q = p / b;
	float per = 4.0 * (b.x + b.y);
	float a = max(abs(q.x), abs(q.y)) + 0.00001;
	float2 e = q / a * b;
	float s = 0.0;
	if (abs(q.y) >= abs(q.x)) s = q.y < 0.0 ? e.x + b.x : 2.0 * b.x + 2.0 * b.y + b.x - e.x;
	else s = q.x > 0.0 ? 2.0 * b.x + e.y + b.y : 4.0 * b.x + 2.0 * b.y + b.y - e.y;
	return frac(s / per);
}
float4 Moldura(V i) : TARGET
{
	float2 p = (i.uv - 0.5) * size;
	if (sty > 9.5) return Conter(BordaN(D(i.uv), D(i.uv - thick * 4.0 / size), p, box, Volta(p, box), 4.0 * (box.x + box.y))) * al;
	return Borda(D(i.uv), p, box, Volta(p, box), 4.0 * (box.x + box.y)) * al;
}
float Caixa(float2 p, float rad)
{
	float2 q = abs(p) - box + rad;
	float d = min(max(q.x, q.y), 0.0) + length(max(q, float2(0.0, 0.0))) - rad;
	if (sty > 14.5 && sty < 15.5) {
		float2 e = p.x * p.y > 0.0 ? abs(p) - box : float2(-9.0, -9.0);
		d = max(d, (e.x + e.y + box.y * 0.5) * 0.7071);
	}
	return d;
}
// O fundo do nome e das redes: a mesma linha viva, em volta de uma placa.
float4 Placa(V i) : TARGET
{
	float2 p = (i.uv - 0.5) * size;
	if (sty > 9.5) {
		float rn = sty < 10.5 ? box.y : sty < 11.5 ? box.y * 0.62 : sty < 12.5 ? box.y : sty < 13.5 ? box.y * 0.45 : sty < 15.5 ? 0.0 : sty < 16.5 ? box.y * 0.34 : sty < 17.5 ? box.y : sty < 18.5 ? 0.0 : box.y * 0.36;
		if (sty > 13.5 && sty < 14.5) p.x += p.y * 0.26;
		float dn = Caixa(p, rn);
		float4 rr = BordaN(dn, Caixa(p - thick * 4.0, rn), p, box, Volta(p, box), 4.0 * (box.x + box.y));
		return Conter(Over(rr, PlacaN(p, i.uv, box) * Cov(dn))) * al;
	}
	float rad = sty < 0.5 || sty > 8.5 ? box.y : sty > 1.5 && sty < 2.5 ? box.y * 0.5 : sty > 7.5 ? box.y * 0.7 : sty > 3.5 && sty < 7.5 ? 0.0 : box.y * 0.25;
	float2 q = abs(p) - box + rad;
	float d = min(max(q.x, q.y), 0.0) + length(max(q, float2(0.0, 0.0))) - rad;
	if ((sty > 2.5 && sty < 3.5) || (sty > 6.5 && sty < 7.5)) {
		float2 e = p.x * p.y > 0.0 ? abs(p) - box : float2(-9.0, -9.0);
		d = max(d, (e.x + e.y + box.y * 0.5) * 0.7071);
	}
	float3 bg = lerp(float3(0.035, 0.035, 0.05), c1.rgb, 0.10);
	float k = 0.86;
	if (sty > 1.5 && sty < 2.5) { bg = lerp(c1.rgb, c2.rgb, clamp(i.uv.x + 0.12 * sin(t + p.y * 3.0), 0.0, 1.0)); k = 1.0; }
	if (sty > 7.5 && sty < 8.5) {
		float lv = box.y * (0.25 + 0.18 * sin(p.x * 3.0 + t * 1.8));
		bg = lerp(bg, lerp(c1.rgb, c2.rgb, i.uv.x) * 0.55, smoothstep(lv - aa, lv + aa, p.y));
	}
	if (sty > 0.5 && sty < 1.5) bg += c1.rgb * 0.22 * exp(-abs(p.x + p.y - (frac(t * 0.2) * 3.0 - 1.5) * box.x) * 3.0);
	float4 r = Borda(d, p, box, Volta(p, box), 4.0 * (box.x + box.y));
	r = Over(r, Ink(bg, Cov(d) * k));
	return r * al;
}
float Bolt(float2 p, float x, float n)
{
	float k = (Fbm(float2(p.y * 5.0 + n, floor(t * 9.0) * 1.7 + n)) - 0.5) * 0.5;
	float on = step(0.72, Rnd(float2(floor(t * 2.3 + n), n)));
	return on * (0.004 / (abs(p.x - x - k) + 0.0025) + 0.25 * exp(-abs(p.x - x - k) * 6.0));
}
float4 Fundo(V i) : TARGET
{
	float2 u = i.uv;
	float2 p = float2((u.x - 0.5) * size.x / size.y, u.y - 0.5);
	float3 dk = lerp(c1.rgb, c2.rgb, u.y) * 0.07 + 0.012;
	float3 c = dk;
	if (sty > 9.5) c = FundoN(p, u, size.x / size.y);
	else if (sty < 0.5) {
		float h = 0.12;
		c = lerp(float3(0.02, 0.01, 0.05), c2.rgb * 0.32, clamp((p.y + 0.5) / 0.62, 0.0, 1.0) * clamp((p.y + 0.5) / 0.62, 0.0, 1.0));
		if (p.y > h) {
			float z = 0.09 / (p.y - h + 0.004);
			float2 g = float2(p.x * z * 5.0, z * 3.0 + t * 1.1);
			float2 e = abs(frac(g) - 0.5);
			float2 wd = float2(0.012 * z + 0.012, 0.03 * z + 0.02);
			float l = max(smoothstep(0.5 - wd.x * 2.0, 0.5, e.x), smoothstep(0.5 - wd.y * 1.6, 0.5, e.y));
			c = c2.rgb * 0.05 + c1.rgb * l * clamp(1.6 - z * 0.12, 0.0, 1.0);
		}
		float r = length(p - float2(0.0, -0.06));
		float st = step(0.42, frac((p.y + 0.02 * t) * 22.0)) + step(p.y, -0.08);
		if (p.y < h) c = lerp(c, lerp(c2.rgb, c1.rgb, clamp((p.y + 0.3) * 2.2, 0.0, 1.0)), 0.55 * (1.0 - smoothstep(0.268, 0.272, r)) * clamp(st, 0.0, 1.0));
		c += c1.rgb * exp(-abs(p.y - h) * 40.0) * 0.8 + c2.rgb * exp(-max(r - 0.27, 0.0) * 7.0) * 0.16 * step(p.y, h);
	} else if (sty < 1.5) {
		for (int k = 0; k < 9; k++) {
			float n = float(k);
			float v = 0.12 + 0.2 * Rnd(float2(n, 1.0));
			float a = p.x * 0.94 + p.y * 0.34;
			float b = p.y * 0.94 - p.x * 0.34;
			float h = (frac(t * v + Rnd(float2(n, 5.0))) - 0.5) * 4.4;
			float y = (Rnd(float2(n, 9.0)) - 0.5) * 1.6;
			float e = h - a;
			float l = e > 0.0 ? exp(-e * 2.6) : exp(e * 90.0);
			c += lerp(c1.rgb, c2.rgb, step(0.5, frac(n * 0.5))) * l * (0.0035 / (abs(b - y) + 0.003) + 0.10 * exp(-abs(b - y) * 22.0)) * 0.8;
		}
	} else if (sty < 2.5) {
		float a = sin(p.x * 1.7 + t * 0.35 + sin(p.y * 2.1 - t * 0.27) * 1.4);
		float b = sin(p.y * 2.3 - t * 0.31 + sin(p.x * 1.3 + t * 0.22) * 1.7);
		c = lerp(lerp(c1.rgb, c2.rgb, 0.5 + 0.5 * a), float3(0.03, 0.03, 0.05), 0.42 + 0.34 * b);
	} else if (sty < 3.5) {
		float n = Fbm(p * 2.2 + float2(t * 0.10, 0.0));
		c = lerp(dk, c2.rgb * 0.34, n * n * 1.4);
		float b = Bolt(p, -0.5, 1.0) + Bolt(p, 0.42, 14.0) + Bolt(p, 0.05, 31.0);
		c += lerp(c1.rgb, float3(1.0, 1.0, 1.0), clamp(b * 0.35, 0.0, 0.8)) * min(b, 1.6);
)"
R"(	} else if (sty < 4.5) {
		float s0 = floor(t * 7.0);
		float2 g = floor(p * float2(9.0, 26.0));
		float r = Rnd(g + s0 * 3.0);
		c = dk + lerp(c1.rgb, c2.rgb, step(0.5, Rnd(g + 5.0))) * step(0.93, r) * 0.5 * step(0.5, Rnd(float2(g.y, s0)));
		c += c1.rgb * 0.10 * exp(-abs(p.y - frac(t * 0.17) * 1.4 + 0.7) * 12.0);
		c *= 0.82 + 0.18 * step(0.5, frac(u.y * 150.0));
	} else if (sty < 5.5) {
		float n = Fbm(float2(p.x * 3.0, p.y * 2.2 + t * 0.85));
		float f = clamp((u.y - 0.38) * 2.1 - n * 1.15 + 0.22, 0.0, 1.0);
		c = dk + lerp(c2.rgb * 0.8, lerp(c1.rgb, float3(1.0, 1.0, 0.9), smoothstep(0.75, 1.0, f) * 0.25), smoothstep(0.05, 0.6, f)) * f * 0.68;
		float2 q = float2(p.x * 16.0 + sin(p.y * 7.0 + t) * 0.6, p.y * 16.0 + t * 2.2);
		float2 a = floor(q);
		float r = Rnd(a);
		c += c1.rgb * step(0.93, r) * max(0.0, 1.0 - length(q - a - 0.5) * 5.0) * 1.3 * u.y;
	} else if (sty < 6.5) {
		float2 a = floor(p * 26.0) / 26.0;
		float v = sin(a.x * 5.0 + t * 0.8) + sin(a.y * 7.0 - t * 0.6) + sin((a.x + a.y) * 6.0 + t * 0.5);
		float r = Rnd(a * 26.0 + 2.0);
		float k = floor(clamp(v * 0.17 + 0.5 + (r - 0.5) * 0.25, 0.0, 0.99) * 5.0) / 5.0;
		c = lerp(float3(0.03, 0.03, 0.05), lerp(c2.rgb, c1.rgb, k), k * k * 0.75);
		float2 e = abs(frac(p * 26.0) - 0.5);
		c *= 1.0 - 0.35 * step(0.44, max(e.x, e.y));
	} else if (sty < 7.5) {
		float2 g = abs(frac(p * 12.0) - 0.5);
		float l = smoothstep(0.485, 0.5, max(g.x, g.y));
		float2 m = abs(frac(p * 3.0) - 0.5);
		float x = step(max(0.5 - m.x, 0.5 - m.y), 0.045) * step(0.4955, max(m.x, m.y));
		float r = length(p);
		float a = frac(atan2(p.y, p.x) / 6.28318 + 0.5 - t * 0.09);
		c = dk + c1.rgb * (l * 0.10 + x * 0.55);
		c += c1.rgb * pow(a, 7.0) * 0.38 * step(r, 0.44);
		c += c1.rgb * 0.5 * (1.0 - smoothstep(0.0012, 0.0032, abs(r - 0.44))) + c1.rgb * 0.22 * (1.0 - smoothstep(0.001, 0.003, abs(r - 0.29)));
		c += c2.rgb * 0.5 * (1.0 - smoothstep(0.003, 0.006, abs(r - 0.465))) * step(0.5, frac(atan2(p.y, p.x) * 11.459 + t * 0.4));
	} else if (sty < 8.5) {
		c = lerp(float3(0.02, 0.02, 0.05), c1.rgb * 0.18, u.y);
		for (int k = 0; k < 5; k++) {
			float n = float(k);
			float y = -0.02 + n * 0.115 + 0.05 * sin(p.x * (2.2 + n * 0.5) + t * (0.5 + n * 0.12) + n * 1.9) + 0.022 * sin(p.x * (5.0 - n * 0.4) - t * 0.8 + n);
			float3 w = lerp(c1.rgb, c2.rgb, n / 4.0) * (0.34 + 0.13 * n);
			float k2 = smoothstep(y - 0.0012, y + 0.0012, p.y);
			c = lerp(c, w * (1.0 - 0.55 * clamp((p.y - y) * 2.4, 0.0, 1.0)), k2 * 0.86);
			c += lerp(c1.rgb, float3(1.0, 1.0, 1.0), 0.5) * exp(-abs(p.y - y) * 260.0) * 0.4;
		}
	} else {
		float n = Fbm(p * 1.8 + float2(t * 0.03, 0.0));
		float n2 = Fbm(p * 2.6 - float2(0.0, t * 0.025) + 9.0);
		c = dk + c1.rgb * n * n * n * 0.7 + c2.rgb * n2 * n2 * n2 * 0.8;
		float s = Star(p * 9.0 + float2(t * 0.05, 0.0), 1.0) + Star(p * 17.0 + float2(t * 0.09, 0.0), 11.0) * 0.8 + Star(p * 30.0 + float2(t * 0.13, 0.0), 21.0) * 0.6;
		c += lerp(c2.rgb, float3(1.0, 1.0, 1.0), 0.75) * s;
	}
	c *= 1.0 - 0.42 * dot(p, p);
	c += (Rnd(u * 1931.0 + frac(t)) - 0.5) / 200.0;
	return float4(clamp(c, 0.0, 1.0), 1.0) * al;
}
technique Letra { pass { vertex_shader = Vs(i); pixel_shader = Letra(i); } }
technique Moldura { pass { vertex_shader = Vs(i); pixel_shader = Moldura(i); } }
technique Placa { pass { vertex_shader = Vs(i); pixel_shader = Placa(i); } }
technique Fundo { pass { vertex_shader = Vs(i); pixel_shader = Fundo(i); } }
)";

// ---------- o que a pessoa escolheu, escrito numa linha só ----------
std::wstring ArteTexto(const Arte &a)
{
	auto clean = [](std::wstring s) { for (auto &c : s) if (c == L'|') c = L'/'; else if (c == L'\r') c = L' '; return s; };
	wchar_t b[200];
	swprintf(b, 200, L"k=%d|e=%d|a=%06X|b=%06X|c=%06X|w=%d|i=%d|l=%d|v=%d|g=%d|t=%d|p=%d|z=%d|m=%d", a.k, a.e, a.c[0], a.c[1], a.c[2], a.bold, a.in, a.loop, a.vel, a.glow, a.thick, a.plate, a.again, a.mins);
	std::wstring o = b, r;
	for (auto &q : a.net) { std::wstring n = clean(q.second); for (auto &c : n) if (c == L',' || c == L'\n') c = L' '; r += std::to_wstring(q.first) + L":" + n + L","; }
	return o + L"|f=" + clean(a.font) + L"|n=" + clean(a.text) + L"|s=" + clean(a.sub) + L"|r=" + r;
}
Arte ArteLe(const std::wstring &s)
{
	Arte a;
	for (size_t at = 0; at < s.size();) {
		size_t to = s.find(L'|', at);
		if (to == std::wstring::npos) to = s.size();
		const std::wstring q = s.substr(at, to - at);
		at = to + 1;
		if (q.size() < 2 || q[1] != L'=') continue;
		const std::wstring v = q.substr(2);
		auto n = [&](int lo, int hi) { return min(hi, max(lo, _wtoi(v.c_str()))); };
		auto x = [&] { return (unsigned)wcstoul(v.c_str(), nullptr, 16) & 0xFFFFFF; };
		switch (q[0]) {
		case L'k': a.k = n(0, ARTE_K - 1); break;
		case L'e': a.e = n(0, ARTE_E - 1); break;
		case L'a': a.c[0] = x(); break;
		case L'b': a.c[1] = x(); break;
		case L'c': a.c[2] = x(); break;
		case L'w': a.bold = n(0, 1); break;
		case L'i': a.in = n(0, ARTE_IN - 1); break;
		case L'l': a.loop = n(0, ARTE_LOOP - 1); break;
		case L'v': a.vel = n(0, 100); break;
		case L'g': a.glow = n(0, 100); break;
		case L't': a.thick = n(0, 100); break;
		case L'p': a.plate = n(0, 1); break;
		case L'z': a.again = n(0, 600); break;
		case L'm': a.mins = n(0, 90); break;
		case L'f': a.font = v; break;
		case L'n': a.text = v.substr(0, 160); break;
		case L's': a.sub = v.substr(0, 160); break;
		case L'r':
			for (size_t i = 0; i < v.size() && a.net.size() < 8;) {
				size_t e = v.find(L',', i), c = v.find(L':', i);
				if (e == std::wstring::npos) e = v.size();
				if (c != std::wstring::npos && c < e) a.net.push_back({_wtoi(v.c_str() + i), v.substr(c + 1, min((size_t)60, e - c - 1))});
				i = e + 1;
			}
		}
	}
	return a;
}

// ---------- letras e formas viram distância até a borda ----------
static const int EM = 104, PAD = 42;
struct Sdf { // px guarda a distância em pontos, até a placa de vídeo receber
	int w = 0, h = 0;
	std::vector<uint16_t> px;
	gs_texture_t *tex = nullptr;
	gs_texture_t *Tex()
	{
		if (!tex && !px.empty()) {
			const uint8_t *d = (const uint8_t *)px.data();
			tex = gs_texture_create(w, h, GS_R16F, 1, &d, 0);
			std::vector<uint16_t>().swap(px);
		}
		return tex;
	}
};
static uint16_t Half(float f)
{
	union { float f; uint32_t u; } v{f};
	const uint32_t s = v.u >> 16 & 0x8000;
	const int e = (int)(v.u >> 23 & 255) - 112;
	if (e <= 0) return (uint16_t)s;
	return (uint16_t)(e > 30 ? s | 0x7BFF : s | e << 10 | (v.u >> 13 & 0x3FF));
}
static void Edt(std::vector<float> &g, int w, int h)
{
	const int n = max(w, h);
	std::vector<float> f(n), z(n + 1);
	std::vector<int> v(n);
	auto run = [&](size_t at, int step, int len) {
		int k = 0;
		v[0] = 0; z[0] = -1e20f; z[1] = 1e20f;
		for (int q = 0; q < len; q++) f[q] = g[at + (size_t)q * step];
		for (int q = 1; q < len; q++) {
			float s;
			do {
				const int r = v[k];
				s = (f[q] - f[r] + (float)q * q - (float)r * r) / (2.f * (q - r));
			} while (s <= z[k] && --k > -1);
			k++;
			v[k] = q; z[k] = s; z[k + 1] = 1e20f;
		}
		for (int q = 0, i = 0; q < len; q++) {
			while (z[i + 1] < q) i++;
			g[at + (size_t)q * step] = (float)(q - v[i]) * (q - v[i]) + f[v[i]];
		}
	};
	for (int x = 0; x < w; x++) run(x, w, h);
	for (int y = 0; y < h; y++) run((size_t)y * w, 1, w);
}
// a: quanto cada ponto está coberto, de 0 a 1. k: por quanto dividir a distância.
static void Dist(Sdf &o, const std::vector<float> &a, int w, int h, float k)
{
	std::vector<float> out(a.size()), in(a.size());
	for (size_t i = 0; i < a.size(); i++) {
		const float c = a[i], d = .5f - c;
		out[i] = c >= .999f ? 0 : c <= .001f ? 1e12f : d > 0 ? d * d : 0;
		in[i] = c >= .999f ? 1e12f : c <= .001f ? 0 : d < 0 ? d * d : 0;
	}
	Edt(out, w, h);
	Edt(in, w, h);
	o.w = w; o.h = h;
	o.px.resize(a.size());
	for (size_t i = 0; i < a.size(); i++) o.px[i] = Half((sqrtf(min(out[i], 1e8f)) - sqrtf(min(in[i], 1e8f))) / k);
}
static void Alpha(Bitmap &b, std::vector<float> &a, int w, int h)
{
	a.assign((size_t)w * h, 0);
	BitmapData d;
	Rect r(0, 0, w, h);
	if (b.LockBits(&r, ImageLockModeRead, PixelFormat32bppARGB, &d) != Ok) return;
	for (int y = 0; y < h; y++) {
		const uint8_t *q = (const uint8_t *)d.Scan0 + (ptrdiff_t)y * d.Stride;
		for (int x = 0; x < w; x++) a[(size_t)y * w + x] = q[x * 4 + 3] / 255.f;
	}
	b.UnlockBits(&d);
}
struct Glyph { std::shared_ptr<Sdf> s; float x = 0, y = 0, w = 0, h = 0, adv = 0; }; // em ems; y a partir do alto das maiúsculas
struct Tipo { float k = 1, cap = 0; }; // k: quanto aumentar para toda letra ter a mesma altura; cap: onde começam as maiúsculas
static std::recursive_mutex gmx;
static std::map<std::wstring, Glyph> glyphs;
static std::map<std::wstring, Tipo> tipos;
std::unique_ptr<FontFamily> ArteFamilia(const std::wstring &name, bool bold)
{
	std::unique_ptr<FontFamily> f;
	const wchar_t *own = name == L"Montserrat" ? bold ? L"Fyw Mont SemiBold" : L"Fyw Mont" : name == L"Google Sans" ? bold ? L"Fyw GSans SemiBold" : L"Fyw GSans" : name == L"Inter" ? bold ? L"Inter SemiBold" : L"Inter" : nullptr;
	if (own && arteFontes) { f = std::make_unique<FontFamily>(own, arteFontes); if (f->IsAvailable()) return f; }
	f = std::make_unique<FontFamily>(name.c_str());
	if (!f->IsAvailable() && arteFontes) f = std::make_unique<FontFamily>(bold ? L"Fyw Mont SemiBold" : L"Fyw Mont", arteFontes);
	if (!f->IsAvailable()) f = std::make_unique<FontFamily>(L"Segoe UI");
	return f;
}
static void DrawTo(Bitmap &b, const std::wstring &s, const std::wstring &font, int bold, float x, float y, RectF *box = nullptr)
{
	Graphics g(&b);
	g.SetTextRenderingHint(TextRenderingHintAntiAlias);
	auto f = ArteFamilia(font, bold != 0);
	int st = bold ? FontStyleBold : FontStyleRegular;
	if (!f->IsStyleAvailable(st)) st = st == FontStyleBold ? FontStyleRegular : FontStyleBold;
	Font q(f.get(), (REAL)EM, st, UnitPixel);
	StringFormat sf(StringFormat::GenericTypographic());
	sf.SetFormatFlags(sf.GetFormatFlags() | StringFormatFlagsNoWrap | StringFormatFlagsNoClip);
	if (box) { g.MeasureString(s.c_str(), (INT)s.size(), &q, PointF(0, 0), &sf, box); return; }
	SolidBrush w(Color(255, 255, 255, 255));
	g.DrawString(s.c_str(), (INT)s.size(), &q, PointF(x, y), &sf, &w);
}
static const Tipo &TipoOf(const std::wstring &font, int bold)
{
	const std::wstring key = font + (bold ? L"|1" : L"|0");
	auto i = tipos.find(key);
	if (i != tipos.end()) return i->second;
	Tipo t;
	const int n = EM * 4;
	Bitmap b(n, n, PixelFormat32bppARGB);
	DrawTo(b, L"H", font, bold, (float)EM, (float)EM);
	std::vector<float> a;
	Alpha(b, a, n, n);
	int top = n, bot = -1;
	for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) if (a[(size_t)y * n + x] > .5f) { top = min(top, y); bot = max(bot, y); }
	if (bot > top + 8) { t.k = min(2.6f, max(.6f, .72f * EM / (bot - top + 1))); t.cap = (float)(top - EM); }
	return tipos[key] = t;
}
static const Glyph &GlyphOf(const std::wstring &s, const std::wstring &font, int bold)
{
	const std::wstring key = font + (bold ? L"|1|" : L"|0|") + s;
	auto it = glyphs.find(key);
	if (it != glyphs.end()) return it->second;
	const Tipo t = TipoOf(font, bold);
	Glyph g;
	RectF m;
	Bitmap one(8, 8, PixelFormat32bppARGB);
	const bool blank = s.find_first_not_of(L" \t\u00A0") == std::wstring::npos;
	if (blank) { // o espaço sozinho mede zero: ele vale o que afasta duas letras
		RectF a, c;
		DrawTo(one, L"n" + s + L"n", font, bold, 0, 0, &a);
		DrawTo(one, L"nn", font, bold, 0, 0, &c);
		g.adv = max(4.f, a.Width - c.Width) * t.k / EM;
		return glyphs[key] = g;
	}
	DrawTo(one, s, font, bold, 0, 0, &m);
	const float u = t.k / EM; // de pontos para ems
	g.adv = m.Width * u;
	const int side = EM / 2 + PAD, w = min(6000, (int)ceilf(m.Width) + side * 2), h = min(700, (int)ceilf(m.Height) + side * 2);
	Bitmap b(w, h, PixelFormat32bppARGB);
	DrawTo(b, s, font, bold, (float)side, (float)side);
	std::vector<float> a;
	Alpha(b, a, w, h);
	int l = w, r = -1, tp = h, bt = -1;
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (a[(size_t)y * w + x] > .02f) { l = min(l, x); r = max(r, x); tp = min(tp, y); bt = max(bt, y); }
	if (r >= l) {
		// Só o pedaço com tinta, com folga em volta para o brilho.
		const int X = l - PAD, Y = tp - PAD, W = r - l + 1 + PAD * 2, H = bt - tp + 1 + PAD * 2;
		std::vector<float> c((size_t)W * H, 0);
		for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (x + X >= 0 && x + X < w && y + Y >= 0 && y + Y < h) c[(size_t)y * W + x] = a[(size_t)(y + Y) * w + x + X];
		g.s = std::make_shared<Sdf>();
		Dist(*g.s, c, W, H, 1 / u);
		g.x = (X - side) * u; g.y = (Y - side - t.cap) * u; g.w = W * u; g.h = H * u;
	}
	return glyphs[key] = g;
}
static const Glyph &IconOf(int id)
{
	const std::wstring key = L"\x1i" + std::to_wstring(id);
	auto it = glyphs.find(key);
	if (it != glyphs.end()) return it->second;
	Glyph g;
	const int n = EM + PAD * 2;
	Bitmap b(n, n, PixelFormat32bppARGB);
	{
		Graphics q(&b);
		q.SetSmoothingMode(SmoothingModeAntiAlias);
		q.TranslateTransform((REAL)PAD, (REAL)PAD);
		if (arteIcone) arteIcone(id, q, (float)EM);
	}
	std::vector<float> a;
	Alpha(b, a, n, n);
	g.s = std::make_shared<Sdf>();
	Dist(*g.s, a, n, n, (float)EM);
	g.x = g.y = -(float)PAD / EM; g.w = g.h = n / (float)EM; g.adv = 1;
	return glyphs[key] = g;
}
// Uma linha de texto em pedaços: letra por letra, ou inteira nos idiomas em que as letras se ligam.
struct Letra { Glyph g; float x; };
struct Linha { std::vector<Letra> v; float w = 0; };
static Linha LineOf(const std::wstring &s, const std::wstring &font, int bold)
{
	Linha o;
	bool tied = false;
	for (wchar_t c : s) tied |= (c >= 0x590 && c < 0x1100) || (c >= 0x1780 && c < 0x1800) || c == 0x200D || (c >= 0xFB1D && c < 0xFE00) || (c >= 0xFE70 && c < 0xFEFF);
	if (tied) { const Glyph &g = GlyphOf(s, font, bold); o.v.push_back({g, 0}); o.w = g.adv; return o; }
	for (size_t i = 0; i < s.size();) {
		size_t n = s[i] >= 0xD800 && s[i] < 0xDC00 && i + 1 < s.size() ? 2 : 1;
		while (i + n < s.size() && ((s[i + n] >= 0x300 && s[i + n] < 0x370) || (s[i + n] >= 0xFE00 && s[i + n] < 0xFE10))) n++;
		const Glyph &g = GlyphOf(s.substr(i, n), font, bold);
		o.v.push_back({g, o.w});
		o.w += g.adv;
		i += n;
	}
	return o;
}
// A moldura da webcam, uma para cada proporção.
struct Quadro { float asp; std::shared_ptr<Sdf> s; bool tela = false; }; // tela: é a moldura da tela, sempre reta
static std::vector<Quadro> quadros;
static std::wstring quadroDe;
static std::vector<std::shared_ptr<Sdf>> velhos; // quem apaga é o desenho, que já está na placa de vídeo
static const float FOLGA = .2f; // em volta da webcam, em relação ao lado menor
void ArteQuadro(float asp, bool tela)
{
	if (asp < .1f || asp > 10) return;
	std::lock_guard<std::recursive_mutex> g(gmx);
	std::wstring key = std::to_wstring(cfg.shape);
	if (cfg.shape >= SHAPE_TALL) for (int i = 0; i < 4; i++) key += L"," + std::to_wstring(cfg.cornK[cfg.shape - SHAPE_TALL][i]) + L"-" + std::to_wstring(cfg.cornN[cfg.shape - SHAPE_TALL][i]);
	if (key != quadroDe) { quadroDe = key; for (auto &q : quadros) velhos.push_back(q.s); quadros.clear(); }
	for (auto &q : quadros) if (q.tela == tela && fabsf(q.asp / asp - 1) < .006f) return;
	if (quadros.size() > 7) { velhos.push_back(quadros[0].s); quadros.erase(quadros.begin()); }
	const float m = 230, w = asp >= 1 ? m * asp : m, h = asp >= 1 ? m : m / asp, pad = m * FOLGA;
	const int W = min(2600, (int)ceilf(w + pad * 2)), H = min(2600, (int)ceilf(h + pad * 2));
	Bitmap b(W, H, PixelFormat32bppARGB);
	{
		Graphics q(&b);
		q.SetSmoothingMode(SmoothingModeAntiAlias);
		q.SetPixelOffsetMode(PixelOffsetModeHalf);
		GraphicsPath p;
		ShapePath(p, RectF((W - w) / 2, (H - h) / 2, w, h), tela ? SHAPE_RECT : cfg.shape);
		SolidBrush f(Color(255, 255, 255, 255));
		q.FillPath(&f, &p);
	}
	std::vector<float> a;
	Alpha(b, a, W, H);
	Quadro q{asp, std::make_shared<Sdf>(), tela};
	Dist(*q.s, a, W, H, m);
	quadros.push_back(q);
}
float ArteFolga() { return FOLGA; }
bool ArteCola(const std::wstring &data) { return data.compare(0, 3, L"k=0") == 0 || data.compare(0, 3, L"k=4") == 0 || data.compare(0, 3, L"k=5") == 0 || data.compare(0, 3, L"k=6") == 0; }

// ---------- desenho ----------
static gs_effect_t *fx;
static bool fxBad;
static std::map<std::string, gs_eparam_t *> pars;
static gs_eparam_t *Par(const char *n) { auto i = pars.find(n); return i != pars.end() ? i->second : pars[n] = gs_effect_get_param_by_name(fx, n); }
// Preparar o desenho leva uns segundos e pararia a live. É feito à parte, numa placa só dele, e o OBS guarda o resultado no disco.
static std::atomic<bool> pronto{false};
static std::thread preparo;
static const char *Fonte0()
{
	const char *src = FX;
#ifdef FYW_MEDIR
	static std::string mine;
	if (mine.empty()) if (const char *f = getenv("FYW_FX")) if (char *t = os_quick_read_utf8_file(f)) { mine = t; bfree(t); }
	if (!mine.empty()) src = mine.c_str();
#endif
	return src;
}
static bool Compila()
{
	if (fx || fxBad) return fx != nullptr;
	char *err = nullptr;
	fx = gs_effect_create(Fonte0(), "fyw_arte", &err);
	if (!fx) { fxBad = true; blog(LOG_WARNING, "Overlay nao compilou: %s", err ? err : ""); }
	bfree(err);
	return fx != nullptr;
}
static void Prepara()
{
#ifdef _WIN32
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
	const uint64_t at = os_gettime_ns();
	graphics_t *g = nullptr;
	bool ok = false;
	if (gs_create(&g, "libobs-d3d11", 0) == GS_SUCCESS && g) {
		gs_enter_context(g);
		char *err = nullptr;
		if (gs_effect_t *e = gs_effect_create(Fonte0(), "fyw_arte", &err)) { gs_effect_destroy(e); ok = true; }
		bfree(err);
		gs_leave_context();
	}
	if (g) gs_destroy(g);
#ifdef FYW_MEDIR
	if (getenv("FYW_LENTO")) Sleep(20000);
	if (getenv("FYW_FALHA")) ok = false;
#endif
	// Não deu à parte: monta aqui mesmo, com o app abrindo, para a espera não cair no meio da live.
	if (!ok) { obs_enter_graphics(); Compila(); obs_leave_graphics(); }
	blog(LOG_INFO, "Overlays prontos em %d ms", (int)((os_gettime_ns() - at) / 1000000));
#endif
	pronto = true;
}
static bool Ready()
{
	return fx || (pronto && Compila());
}
// Tela cheia enquanto o desenho não fica pronto: a cor do tema, bem escura, no lugar de nada.
static void Reserva(unsigned c, float w, float h)
{
	gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_SOLID);
	vec4 v;
	vec4_set(&v, (c >> 16 & 255) / 1500.f, (c >> 8 & 255) / 1500.f, (c & 255) / 1500.f, 1);
	gs_effect_set_vec4(gs_effect_get_param_by_name(e, "color"), &v);
	while (gs_effect_loop(e, "Solid")) gs_draw_sprite(nullptr, 0, (uint32_t)w, (uint32_t)h);
}
static void F(const char *n, float v) { gs_effect_set_float(Par(n), v); }
static void F2(const char *n, float x, float y) { vec2 v; vec2_set(&v, x, y); gs_effect_set_vec2(Par(n), &v); }
static void FC(const char *n, unsigned c) { vec4 v; vec4_set(&v, (c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f, 1); gs_effect_set_vec4(Par(n), &v); }
// O OBS esquece os valores a cada desenho: os de sempre vão de novo em todos.
static struct { float t, sty, glow, wid, pad; unsigned c[3]; } base;
static void Quad(const char *tech, gs_texture_t *t, float cx, float cy, float w, float h, float rot = 0)
{
	F("t", base.t); F("sty", base.sty); F("glow", base.glow); F("wid", base.wid); F("pad", base.pad);
	FC("c1", base.c[0]); FC("c2", base.c[1]); FC("c3", base.c[2]);
	if (t) gs_effect_set_texture(Par("image"), t);
	gs_matrix_push();
	gs_matrix_translate3f(cx, cy, 0);
	if (rot) gs_matrix_rotaa4f(0, 0, 1, rot);
	const float tw = t ? (float)gs_texture_get_width(t) : 8, th = t ? (float)gs_texture_get_height(t) : 8;
	gs_matrix_scale3f(w / tw, h / th, 1);
	gs_matrix_translate3f(-tw / 2, -th / 2, 0);
	while (gs_effect_loop(fx, tech)) gs_draw_sprite(t, 0, (uint32_t)tw, (uint32_t)th);
	gs_matrix_pop();
}
static float Ease(float x) { x = min(1.f, max(0.f, x)); return 1 - (1 - x) * (1 - x) * (1 - x); }
static float Back(float x) { x = min(1.f, max(0.f, x)); const float c = 1.9f; return 1 + (c + 1) * powf(x - 1, 3) + c * powf(x - 1, 2); }
struct ArteP {
	Arte a;
	std::vector<Linha> main; // uma por linha de texto
	Linha sub, digit[11];    // 0 a 9 e os dois pontos
	std::vector<Linha> net;
	float w = 100, h = 100;
};
static const float LH = 1.25f;
static std::vector<std::wstring> Lines(const std::wstring &s)
{
	std::vector<std::wstring> v(1);
	for (wchar_t c : s) if (c == L'\n') { if (v.size() < 6) v.push_back(L""); } else v.back() += c;
	return v;
}
ArteP *ArteNova(const std::wstring &data)
{
	ArteP *p = new ArteP;
	Arte &a = p->a = ArteLe(data);
	std::lock_guard<std::recursive_mutex> g(gmx);
	float w = 0;
	if (a.k != AK_MOLDURA && a.k != AK_REDES && a.k < AK_FUNDO) for (auto &l : Lines(a.text)) { p->main.push_back(LineOf(l, a.font, a.bold)); w = max(w, p->main.back().w); }
	if (a.k == AK_NOME || a.k == AK_TELA) p->sub = LineOf(a.sub, a.font, 0);
	if (a.k == AK_TELA && a.mins) for (int i = 0; i < 11; i++) p->digit[i] = LineOf(std::wstring(1, L"0123456789:"[i]), a.font, a.bold);
	if (a.k == AK_REDES || a.k == AK_TELA) for (auto &q : a.net) { IconOf(q.first); p->net.push_back(LineOf(q.second, a.font, a.bold)); }
	const float pad = .42f;
	if (a.k == AK_NOME) { w = max(w, p->sub.w * .5f) + (a.plate ? 1.3f : 0); p->w = w + pad * 2; p->h = (a.sub.empty() ? 1.25f : 1.75f) + (a.plate ? .35f : 0) + pad * 2 - .1f; }
	else if (a.k == AK_REDES) { for (auto &l : p->net) w = max(w, l.w); p->w = w + 1.35f + (a.plate ? 1.1f : 0) + pad * 2; p->h = (a.plate ? 1.5f : 1.f) + pad * 2; }
	else if (a.k == AK_TEXTO) { p->w = max(.5f, w) + pad * 2; p->h = .82f + LH * (p->main.size() - 1) + pad * 2; }
	else { p->w = 19.2f; p->h = 10.8f; }
	return p;
}
void ArteFim(ArteP *p) { delete p; }
void ArteTamanho(const ArteP *p, float &w, float &h) { w = p->w * 100; h = p->h * 100; }

// O jeito de uma letra entrar (k de 0 a 1) e de se mexer depois.
struct Pose { float dx = 0, dy = 0, s = 1, rot = 0, al = 1, blur = 0; };
static Pose PoseOf(const Arte &a, float in, int i, int n, float t)
{
	Pose p;
	const float each = min(.055f, .7f / max(1, n)), x = (in - i * each) / .5f, k = Ease(x);
	switch (a.in) {
	case 1: p.al = x > .1f ? 1.f : 0.f; break;
	case 2: p.dy = (1 - k) * .9f; p.al = k; break;
	case 3: p.dy = -(1 - Back(x)) * .9f; p.al = min(1.f, max(0.f, x * 4)); break;
	case 4: p.s = max(.01f, Back(x)); p.al = min(1.f, max(0.f, x * 3)); break;
	case 5: p.rot = (1 - k) * -2.4f; p.s = .3f + .7f * k; p.al = k; break;
	case 6: p.dx = (1 - k) * -2.2f; p.al = k; break;
	case 7: p.blur = (1 - k) * .3f; p.s = 1 + (1 - k) * .35f; p.al = k; break;
	}
	switch (a.loop) {
	case 1: p.dy += sinf(t * 3 - i * .55f) * .085f; break;
	case 2: p.s *= 1 + .055f * sinf(t * 3.2f); break;
	case 3: p.rot += sinf(t * 2.6f + i * .8f) * .1f; break;
	case 4: p.dy += sinf(t * 1.4f) * .07f; p.dx += cosf(t * 1.05f) * .04f; break;
	case 5: p.al *= .3f + .7f * (.5f + .5f * cosf(t * 4.4f)); break;
	}
	return p;
}
struct Pincel { float px, t; float em; }; // px: pontos da tela em cada unidade; em: o tamanho da letra em unidades
static void Glyphs(const ArteP *p, const Linha &l, float x, float y, const Pincel &b, float in, float out, int first, int all, unsigned ink)
{
	base.c[2] = ink;
	base.wid = l.w;
	base.pad = (float)PAD / EM * .92f;
	int i = first;
	for (auto &q : l.v) {
		const Pose z = PoseOf(p->a, in, i, all, b.t);
		i++;
		if (!q.g.s || z.al * out < .004f) continue;
		gs_texture_t *tx = q.g.s->Tex();
		if (!tx) continue;
		F("aa", .6f / max(1.f, b.em * b.px * z.s) + z.blur);
		F("al", min(1.f, z.al * out));
		F("ph", (float)i);
		F2("org", q.x + q.g.x, q.g.y);
		F2("size", q.g.w, q.g.h);
		// Gira e cresce em volta do meio da letra.
		const float mx = x + (q.x + q.g.adv / 2) * b.em, my = y + .36f * b.em, ox = (q.g.x + q.g.w / 2 - q.g.adv / 2) * b.em * z.s, oy = (q.g.y + q.g.h / 2 - .36f) * b.em * z.s, c = cosf(z.rot), s = sinf(z.rot);
		Quad("Letra", tx, mx + z.dx * b.em + ox * c - oy * s, my + z.dy * b.em + ox * s + oy * c, q.g.w * b.em * z.s, q.g.h * b.em * z.s, z.rot);
	}
}
static void Icone(const ArteP *p, int id, float x, float y, float s, const Pincel &b, float al, float rot, unsigned ink)
{
	auto it = glyphs.find(L"\x1i" + std::to_wstring(id));
	gs_texture_t *tx = it != glyphs.end() && it->second.s ? it->second.s->Tex() : nullptr;
	if (!tx || al < .004f) return;
	const Glyph &g = it->second;
	base.c[2] = ink;
	base.wid = 1; base.pad = (float)PAD / EM * .92f;
	F("aa", .6f / max(1.f, s * b.px)); F("al", al); F("ph", 50);
	F2("org", g.x, g.y); F2("size", g.w, g.h);
	Quad("Letra", tx, x + s / 2, y + s / 2, g.w * s, g.h * s, rot);
}
static void Placa(const ArteP *p, float x, float y, float w, float h, const Pincel &b, float al)
{
	if (w < h * .25f || al < .004f) return;
	const float u = h, pad = .32f;
	F("aa", .6f / max(1.f, u * b.px));
	F("al", al);
	base.pad = pad;
	base.c[2] = p->a.c[2];
	F("thick", p->a.e > 9 ? .005f + p->a.thick / 100.f * .022f : .012f + p->a.thick / 100.f * .04f);
	F("faixa", p->a.k == AK_NOME && !p->sub.v.empty() ? 1.f : 0.f);
	F2("size", w / u + pad * 2, 1 + pad * 2);
	F2("box", w / u / 2, .5f);
	Quad("Placa", nullptr, x + w / 2, y + h / 2, w + pad * 2 * u, h + pad * 2 * u);
}
// Desenha dentro de w × h unidades. T: há quanto tempo está na tela, em segundos.
void ArteDesenha(ArteP *p, float w, float h, float px, double T)
{
	std::lock_guard<std::recursive_mutex> g(gmx);
	if (w < 2 || h < 2) return;
	if (!Ready()) { if (p->a.k == AK_TELA || p->a.k == AK_FUNDO) Reserva(p->a.c[0], w, h); return; }
	for (auto &q : velhos) if (q->tex) { gs_texture_destroy(q->tex); q->tex = nullptr; }
	velhos.clear();
	const Arte &a = p->a;
	const float vel = a.vel <= 50 ? .25f + a.vel / 50.f * .75f : 1 + (a.vel - 50) / 50.f * 1.5f;
	Pincel b{px, (float)fmod(T, 900.) * vel + 20, 100};
	const bool srgb = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(false);
	gs_blend_state_push();
	gs_enable_blending(true);
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
	base = {b.t, (float)a.e, a.glow / 50.f, 1, 1, {a.c[0], a.c[1], a.c[2]}};
	// Aparece e some: entra, fica oito segundos e sai, de tempos em tempos.
	float in = (float)min(T, 100.) * vel, out = 1;
	if (a.again && a.k != AK_MOLDURA && a.k < AK_TELA) {
		const float c = (float)fmod(T, (double)max(12, a.again));
		in = c * vel;
		out = 1 - Ease((c - 8) / .6f);
	}
	if (a.k == AK_MOLDURA || a.k == AK_MOLTELA) {
		const bool tela = a.k == AK_MOLTELA;
		Quadro *q = nullptr;
		// A folga em volta é um quinto do lado menor: dela sai a proporção da webcam.
		const float m = min(w, h) / (1 + 2 * FOLGA), asp = (w - 2 * FOLGA * m) / (h - 2 * FOLGA * m);
		for (auto &e : quadros) if (!q || (e.tela == tela) > (q->tela == tela) || ((e.tela == tela) == (q->tela == tela) && fabsf(logf(e.asp / asp)) < fabsf(logf(q->asp / asp)))) q = &e;
		gs_texture_t *tx = q ? q->s->Tex() : nullptr;
		if (tx) {
			F("aa", .7f / max(1.f, m * px));
			F("al", Ease(in * 1.4f));
			base.pad = FOLGA * .96f;
			F("thick", .004f + a.thick / 100.f * .02f);
			F2("size", w / m, h / m);
			F2("box", (w / m - 2 * FOLGA) / 2, (h / m - 2 * FOLGA) / 2);
			Quad("Moldura", tx, w / 2, h / 2, w, h);
		}
	} else if (a.k == AK_FUNDO) {
		F("al", 1);
		F2("size", w, h);
		Quad("Fundo", nullptr, w / 2, h / 2, w, h);
	} else if (a.k == AK_TELA) {
		F("al", 1);
		F2("size", w, h);
		Quad("Fundo", nullptr, w / 2, h / 2, w, h);
		if (a.e == 2) base.sty = 30; // letra em degradê sumiria no fundo em degradê
		float tw = .1f;
		int all = 0;
		for (auto &l : p->main) { tw = max(tw, l.w); all += (int)l.v.size(); }
		const int n = (int)p->main.size();
		const float em = min(min(h * .17f, w * .84f / tw), h * .4f / (n * LH)), sm = min(em * .5f, w * .8f / max(.1f, p->sub.w)), clock = min(em * 1.15f, w * .2f);
		const bool sub = !p->sub.v.empty();
		const float high = em * (.72f + LH * (n - 1)) + (sub ? sm * 1.25f : 0) + (a.mins ? clock * 1.35f : 0);
		float y = h * .47f - high / 2;
		int i = 0;
		b.em = em;
		for (auto &l : p->main) { Glyphs(p, l, (w - l.w * em) / 2, y, b, in, 1, i, all, a.c[2]); i += (int)l.v.size(); y += em * LH; }
		y += em * (.72f - LH);
		const float big = base.sty;
		if (a.e == 3 || a.e == 5 || a.e > 9) base.sty = 30; // faísca e fogo embolam a letra pequena
		if (sub) { b.em = sm; y += sm * .53f; Glyphs(p, p->sub, (w - p->sub.w * sm) / 2, y, b, in - .5f, .92f, 0, (int)p->sub.v.size(), a.c[2]); y += sm * .72f; }
		base.sty = big;
		if (a.mins) {
			const int left = (int)max(0., ceil(a.mins * 60 - T)), d[] = {left / 600, left / 60 % 10, 10, left % 60 / 10, left % 10};
			float cell = 0;
			for (int q = 0; q < 10; q++) cell = max(cell, p->digit[q].w);
			const float colon = p->digit[10].w;
			b.em = clock;
			y += clock * .55f;
			float x = (w - (cell * 4 + colon) * clock) / 2;
			for (int q = 0; q < 5; q++) { const float c = q == 2 ? colon : cell; Glyphs(p, p->digit[d[q]], x + (c - p->digit[d[q]].w) / 2 * clock, y, b, 9, 1, q, 5, a.c[2]); x += c * clock; }
		}
		if (!p->net.empty()) {
			// As redes embaixo, em uma ou mais linhas, conforme a largura.
			float s = min(h * .042f, w * .05f);
			base.sty = 30;
			const unsigned nk = a.e == 16 ? 0x0B0B10 : a.c[2]; // o fundo do gibi é claro
			std::vector<std::pair<float, std::vector<int>>> rows(1);
			for (int q = 0; q < (int)p->net.size(); q++) {
				const float c = (p->net[q].w + 1.35f) * s;
				if (!rows.back().second.empty() && rows.back().first + s * 1.4f + c > w * .88f) rows.push_back({0, {}});
				rows.back().first += c + (rows.back().second.empty() ? 0 : s * 1.4f);
				rows.back().second.push_back(q);
			}
			float ry = h * .93f - rows.size() * s * 1.9f;
			b.em = s;
			for (auto &r : rows) {
				float x = (w - r.first) / 2;
				for (int q : r.second) {
					Icone(p, a.net[q].first, x, ry - s * .14f, s, b, Ease(in - .8f - q * .12f), 0, nk);
					Glyphs(p, p->net[q], x + s * 1.35f, ry, b, in - .8f - q * .12f, 1, 0, (int)p->net[q].v.size(), nk);
					x += (p->net[q].w + 1.35f + 1.4f) * s;
				}
				ry += s * 1.9f;
			}
		}
	} else {
		// Desenhado em unidades próprias e esticado para caber.
		const float k = min(w / (p->w * 100), h / (p->h * 100)), pad = 42;
		gs_matrix_push();
		gs_matrix_translate3f((w - p->w * 100 * k) / 2, (h - p->h * 100 * k) / 2, 0);
		gs_matrix_scale3f(k, k, 1);
		b.px = px * k;
		const float W = p->w * 100, H = p->h * 100;
		if (a.k == AK_TEXTO) {
			int all = 0, i = 0;
			for (auto &l : p->main) all += (int)l.v.size();
			float y = pad + 5;
			for (auto &l : p->main) { Glyphs(p, l, (W - l.w * 100) / 2, y, b, in, out, i, all, a.c[2]); i += (int)l.v.size(); y += LH * 100; }
		} else if (a.k == AK_NOME) {
			const bool sub = !p->sub.v.empty();
			const float open = a.in ? Ease(in / .6f) * (out > .999f ? 1 : out) : out, side = a.plate ? 65.f : 0;
			if (a.plate) Placa(p, pad, pad, (W - pad * 2) * open, H - pad * 2, b, min(1.f, open * 3));
			if (a.plate && a.e == 2) base.sty = 30; // letra em degradê sumiria no fundo em degradê
			const float y = a.plate ? (sub ? pad + 26 : H / 2 - 36) : pad + 8, late = a.plate ? .28f : 0;
			for (auto &l : p->main) { Glyphs(p, l, pad + side, y, b, in - late, out, 0, (int)l.v.size(), a.c[2]); break; }
			unsigned ink = a.e == 2 && a.plate ? a.c[2] : a.c[0];
			if (a.e > 9) {
				base.sty = 30; // as novas têm muito desenho para uma letra tão pequena
				if (a.plate && a.e > 13 && a.e < 17) ink = (a.c[0] >> 16 & 255) * .3f + (a.c[0] >> 8 & 255) * .59f + (a.c[0] & 255) * .11f > 120 ? 0x0B0B10 : 0xFFFFFF; // em cima da cor cheia
				else if (a.e == 17 && a.plate) ink = a.c[2];
			}
			if (sub) { b.em = 50; Glyphs(p, p->sub, pad + side + 3, y + 100, b, in - late - .25f, out * .95f, 0, (int)p->sub.v.size(), ink); }
		} else if (!p->net.empty()) {
			// Uma rede de cada vez, quatro segundos cada.
			const int n = (int)p->net.size();
			const float each = 4, at = (float)fmod(T, (double)each * n);
			const int i = min(n - 1, (int)(at / each));
			float q = at - i * each, go = n > 1 ? 1 - Ease((q - each + .35f) / .3f) : 1;
			if (n == 1) q = (float)min(T, 100.);
			const float side = a.plate ? 55.f : 0, first = T < each ? Ease(in / .6f) : 1, y = H / 2 - 36;
			if (a.plate) Placa(p, pad, pad, (W - pad * 2) * (a.in ? first : 1) * out, H - pad * 2, b, out);
			if (a.plate && a.e == 2) base.sty = 30;
			const float k2 = a.in ? Back(q / .45f) : 1;
			Icone(p, a.net[i].first, pad + side + 50 - 50 * k2, H / 2 - 50 * k2, 100 * max(.02f, k2), b, min(1.f, max(0.f, q * 5)) * go * out, a.loop == 3 ? sinf(b.t * 2.6f) * .12f : 0, a.c[2]);
			Glyphs(p, p->net[i], pad + side + 135, y, b, (a.in ? q : 9) * vel - .12f, go * out, 0, (int)p->net[i].v.size(), a.c[2]);
		}
		gs_matrix_pop();
	}
	gs_blend_state_pop();
	gs_enable_framebuffer_srgb(srgb);
}

// ---------- a fonte do OBS ----------
struct Fonte { std::mutex mx; ArteP *p = nullptr; std::atomic<uint64_t> from{0}; std::atomic<uint32_t> w{2}, h{2}; };
static std::atomic<int> quadroW{560}, quadroH{440};
void ArteNaTela(int w, int h) { quadroW = max(2, w); quadroH = max(2, h); }
static void Troca(Fonte *f, obs_data_t *d)
{
	const char *s = obs_data_get_string(d, "dado");
	std::wstring v(strlen(s) + 1, 0);
	v.resize(MultiByteToWideChar(CP_UTF8, 0, s, -1, v.data(), (int)v.size()) - 1);
	ArteP *n = ArteNova(v), *old;
	float w, h;
	ArteTamanho(n, w, h);
	f->w = (uint32_t)max(2.f, w); f->h = (uint32_t)max(2.f, h);
	{
		std::lock_guard<std::mutex> g(f->mx);
		old = f->p;
		f->p = n;
		// Mudou o jeito de entrar: mostra de novo, para a pessoa ver.
		if (!old || old->a.in != n->a.in || old->a.again != n->a.again || old->a.mins != n->a.mins || old->a.k != n->a.k) f->from = os_gettime_ns();
	}
	ArteFim(old);
}
static bool Cerca(int k) { return k == AK_MOLDURA || k == AK_MOLTELA; } // em volta de outra peça
static bool Cheia(int k) { return k == AK_TELA || k == AK_FUNDO; }      // a imagem inteira
void RegisterArte()
{
	static obs_source_info i{};
	i.id = "fyw_arte";
	i.type = OBS_SOURCE_TYPE_INPUT;
	i.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_CAP_DISABLED;
	i.get_name = [](void *) { return "Overlay animado"; };
	i.create = [](obs_data_t *d, obs_source_t *) -> void * { Fonte *f = new Fonte; Troca(f, d); return f; };
	i.update = [](void *p, obs_data_t *d) { Troca((Fonte *)p, d); };
	i.destroy = [](void *p) { Fonte *f = (Fonte *)p; ArteFim(f->p); delete f; };
	i.show = [](void *p) { ((Fonte *)p)->from = os_gettime_ns(); };
	i.get_width = [](void *p) { Fonte *f = (Fonte *)p; std::lock_guard<std::mutex> g(f->mx); return Cerca(f->p->a.k) ? (uint32_t)quadroW : Cheia(f->p->a.k) ? 1920u : f->w.load(); };
	i.get_height = [](void *p) { Fonte *f = (Fonte *)p; std::lock_guard<std::mutex> g(f->mx); return Cerca(f->p->a.k) ? (uint32_t)quadroH : Cheia(f->p->a.k) ? 1080u : f->h.load(); };
	i.video_render = [](void *p, gs_effect_t *) {
		Fonte *f = (Fonte *)p;
		std::lock_guard<std::mutex> g(f->mx);
		const int k = f->p->a.k;
		float w = Cerca(k) ? (float)quadroW : Cheia(k) ? 1920.f : (float)f->w, h = Cerca(k) ? (float)quadroH : Cheia(k) ? 1080.f : (float)f->h;
		// A mesma peça aparece deitada e em pé, com proporções diferentes: o tamanho de verdade vem de onde ela está sendo desenhada.
		matrix4 m;
		gs_matrix_get(&m);
		const float sx = max(.0001f, hypotf(m.x.x, m.x.y)), sy = max(.0001f, hypotf(m.y.x, m.y.y));
		const double T = (os_gettime_ns() - f->from) / 1e9;
		gs_matrix_push();
		if (Cerca(k) || Cheia(k)) { gs_matrix_scale3f(1 / sx, 1 / sy, 1); ArteDesenha(f->p, w * sx, h * sy, 1, T); }
		else ArteDesenha(f->p, w, h, min(sx, sy), T);
		gs_matrix_pop();
	};
	obs_register_source(&i);
	preparo = std::thread(Prepara);
}

// ---------- as miniaturas da tela de escolher ----------
struct Mini { std::wstring data; ArteP *p; int x, y, w, h; double from; bool on; };
static std::mutex mmx;
static std::vector<Mini> minis;
static int atlasW, atlasH, atlasV;
static std::atomic<bool> miniOn{false}, miniWait{false};
static std::vector<uint8_t> miniPx;
static int miniW, miniH, miniV = -1;
static HWND miniWnd;
static UINT miniMsg;
static bool miniHook;
static void MiniFrame(void *);
static void MiniFrame(void *)
{
	static gs_texrender_t *tr;
	static gs_stagesurf_t *st;
	static int sw, sh, sv, n;
	static bool full;
	if (!miniOn) {
		if (tr) { gs_texrender_destroy(tr); tr = nullptr; }
		if (st) { gs_stagesurface_destroy(st); st = nullptr; }
		sw = sh = 0;
		full = false;
		return;
	}
	if (n++ & 1) return;
	std::lock_guard<std::mutex> g(mmx);
	if (st && full && !miniWait) {
		uint8_t *p;
		uint32_t line;
		if (gs_stagesurface_map(st, &p, &line)) {
			miniPx.resize((size_t)sw * sh * 4);
			for (int y = 0; y < sh; y++) memcpy(&miniPx[(size_t)y * sw * 4], p + (size_t)y * line, (size_t)sw * 4);
			miniW = sw; miniH = sh; miniV = sv;
			gs_stagesurface_unmap(st);
			miniWait = true;
			PostMessageW(miniWnd, miniMsg, 0, 0);
		}
		full = false;
	}
	if (full || minis.empty() || atlasW < 2 || atlasH < 2) return;
	if (sw != atlasW || sh != atlasH || !st) {
		if (st) gs_stagesurface_destroy(st);
		st = gs_stagesurface_create(atlasW, atlasH, GS_BGRA);
		sw = atlasW; sh = atlasH;
	}
	if (!tr) tr = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
	gs_texrender_reset(tr);
	if (!st || !gs_texrender_begin(tr, sw, sh)) return;
	vec4 zero;
	vec4_zero(&zero);
	gs_clear(GS_CLEAR_COLOR, &zero, 0, 0);
	const double now = os_gettime_ns() / 1e9;
	for (auto &m : minis) if (m.on) {
		gs_viewport_push();
		gs_projection_push();
		gs_set_viewport(m.x, m.y, m.w, m.h);
		gs_ortho(0, (float)m.w, 0, (float)m.h, -100, 100);
		const gs_rect box{m.x, m.y, m.w, m.h};
		gs_set_scissor_rect(&box);
		ArteDesenha(m.p, (float)m.w, (float)m.h, 1, now - m.from);
		gs_set_scissor_rect(nullptr);
		gs_projection_pop();
		gs_viewport_pop();
	}
	gs_texrender_end(tr);
	gs_stage_texture(st, gs_texrender_get_texture(tr));
	sv = atlasV;
	full = true;
}
void ArteMinis(const std::vector<ArteCard> &v, HWND to, UINT msg)
{
	static bool hook;
	if (!hook) { hook = true; obs_add_main_rendered_callback(MiniFrame, nullptr); miniHook = true; }
	miniWnd = to;
	miniMsg = msg;
	const double now = os_gettime_ns() / 1e9;
	std::vector<Mini> n;
	{
		std::lock_guard<std::mutex> g(mmx);
		bool same = v.size() == minis.size();
		for (size_t i = 0; same && i < v.size(); i++) same = v[i].data == minis[i].data && v[i].w == minis[i].w && v[i].h == minis[i].h;
		if (same) { for (size_t i = 0; i < v.size(); i++) minis[i].on = v[i].on; miniOn = !v.empty(); return; }
	}
	// Prepara fora da trava: rasterizar as letras pode levar uns milésimos.
	int x = 0, y = 0, line = 0, W = 0;
	std::vector<ArteP *> old;
	for (size_t i = 0; i < v.size(); i++) {
		if (x && x + v[i].w > 2400) { x = 0; y += line; line = 0; }
		Mini m{v[i].data, nullptr, x, y, v[i].w, v[i].h, now, v[i].on};
		x += v[i].w; line = max(line, v[i].h); W = max(W, x);
		const Mini *was = i < minis.size() ? &minis[i] : nullptr;
		m.p = ArteNova(m.data);
		if (was && was->p->a.in == m.p->a.in && was->p->a.k == m.p->a.k && was->p->a.again == m.p->a.again) m.from = was->from;
		n.push_back(m);
	}
	{
		std::lock_guard<std::mutex> g(mmx);
		for (auto &m : minis) old.push_back(m.p);
		minis.swap(n);
		atlasW = W; atlasH = y + line; atlasV++;
	}
	for (auto *p : old) ArteFim(p);
	miniOn = !v.empty();
}
void ArteDeNovo(int i) { std::lock_guard<std::mutex> g(mmx); if (i < (int)minis.size()) minis[i].from = os_gettime_ns() / 1e9; }
void ArtePinta(Graphics *g, int i, const RectF &r)
{
	std::lock_guard<std::mutex> k(mmx);
	miniWait = false;
	if (i >= (int)minis.size() || miniV != atlasV) return;
	const Mini &m = minis[i];
	if (m.x + m.w > miniW || m.y + m.h > miniH) return;
	Bitmap b(m.w, m.h, miniW * 4, PixelFormat32bppPARGB, miniPx.data() + ((size_t)m.y * miniW + m.x) * 4);
	const GraphicsState was = g->Save();
	g->SetInterpolationMode(InterpolationModeNearestNeighbor);
	g->DrawImage(&b, r);
	g->Restore(was);
}
void ArteSolta() { miniWait = false; }
void ArteEncerra()
{
	if (preparo.joinable()) preparo.join();
	miniOn = false;
	if (miniHook) obs_remove_main_rendered_callback(MiniFrame, nullptr);
	obs_enter_graphics();
	std::lock_guard<std::recursive_mutex> g(gmx);
	for (auto &q : glyphs) if (q.second.s && q.second.s->tex) gs_texture_destroy(q.second.s->tex);
	for (auto &q : quadros) velhos.push_back(q.s);
	for (auto &q : velhos) if (q->tex) gs_texture_destroy(q->tex);
	velhos.clear();
	glyphs.clear();
	quadros.clear();
	if (fx) gs_effect_destroy(fx);
	fx = nullptr;
	fxBad = true;
	pars.clear();
	obs_leave_graphics();
}
