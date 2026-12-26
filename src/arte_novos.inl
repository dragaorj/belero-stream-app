// Os temas com corpo: aurora, vidro, cromo, holográfico, arena, cyber, gibi, líquido, fino e pulso (de 10 a 19).
// Entra no meio do texto do arte.cpp, antes das letras.
R"(
float3 Tri(float x)
{
	float a = frac(x) * 3.0;
	float3 w = lerp(c1.rgb, c2.rgb, 0.5) * 0.35 + 0.65;
	float3 r = lerp(c1.rgb, w, clamp(a, 0.0, 1.0));
	r = lerp(r, c2.rgb, clamp(a - 1.0, 0.0, 1.0));
	return lerp(r, c1.rgb, clamp(a - 2.0, 0.0, 1.0));
}
float3 Crom(float v)
{
	float m = 0.5 + 0.5 * sin(v);
	float3 c = lerp(c2.rgb * 0.30, lerp(c1.rgb, c2.rgb, 0.30), smoothstep(0.05, 0.60, m));
	c = lerp(c, lerp(c1.rgb, float3(1.0, 1.0, 1.0), 0.45), smoothstep(0.55, 0.95, m));
	return c + 0.45 * pow(abs(m), 14.0);
}
float Bola(float2 p, float n) { float2 g = float2(p.x + p.y, p.x - p.y) * n; return length(frac(g) - 0.5); }
float4 LetraN(float2 p, float2 q, float d, float win)
{
	float3 br = float3(1.0, 1.0, 1.0);
	float3 pt = float3(0.03, 0.03, 0.05);
	float o = max(d, 0.0);
	float in0 = Cov(d);
	float y = clamp(p.y / 0.72, 0.0, 1.0);
	float bri = exp(-abs(p.x + p.y * 0.6 - frac(t * 0.17) * (wid + 4.0) + 1.5) * 7.0);
	float4 r = float4(0.0, 0.0, 0.0, 0.0);
	if (sty < 10.5) {
		float3 c = lerp(c1.rgb, c2.rgb, smoothstep(0.2, 0.8, Noi(float2(p.x * 0.9 - t * 0.35, p.y + t * 0.1))));
		float n = Fbm(p * 2.2 + float2(t * 0.4, -t * 0.6));
		r = Ink(lerp(c3.rgb, c, 0.08 + 0.5 * smoothstep(0.25, 1.0, y)), in0);
		r = Over(r, Ink(lerp(c, br, 0.2), exp(-o / (0.03 + 0.17 * n * n)) * 0.75 * glow * win));
		r = Over(r, Ink(pt, exp(-o * 6.0) * 0.35 * win));
	} else if (sty < 11.5) {
		float3 c = lerp(c1.rgb, c2.rgb, 0.5 + 0.5 * sin(p.x * 1.1 + t * 0.5));
		r = Ink(br, Lin(d + 0.013, 0.008) * 0.95);
		r = Over(r, Ink(lerp(lerp(c3.rgb, c, 0.55 * y), br, 0.7 * bri), in0 * (0.90 - 0.34 * y + 0.3 * bri)));
		r = Over(r, Ink(c, exp(-o * 9.0) * 0.38 * glow * win));
		r = Over(r, Ink(pt, exp(-max(D(q - float2(0.0, 0.05) / size), 0.0) * 9.0) * 0.55 * win));
	} else if (sty < 12.5) {
		float hz = 0.50 + 0.05 * sin(p.x * 2.2 + t * 1.3) + 0.03 * sin(p.x * 5.1 - t);
		float3 up = lerp(lerp(c1.rgb, c2.rgb, 0.45), br, smoothstep(0.0, hz, y));
		float3 lo = lerp(c2.rgb * 0.62, lerp(c1.rgb, br, 0.45), smoothstep(hz, 0.95, y));
		float3 f = lerp(up, lo, smoothstep(hz - 0.012, hz + 0.012, y)) * c3.rgb;
		f = lerp(f, br, 0.85 * bri + 0.75 * Lin(d + 0.018, 0.009));
		r = Ink(f, in0);
		r = Over(r, Ink(c2.rgb * 0.16, Cov(d - 0.040)));
		r = Over(r, Ink(lerp(c1.rgb, br, 0.5), Cov(d - 0.056)));
		r = Over(r, Ink(pt, exp(-max(D(q - float2(0.03, 0.06) / size) - 0.05, 0.0) * 11.0) * 0.6 * win));
	} else if (sty < 13.5) {
		float3 f = lerp(Tri(p.x * 0.30 + p.y * 0.55 - t * 0.14), c3.rgb, 0.30);
		f = lerp(f, br, 0.8 * pow(0.5 + 0.5 * sin((p.x - p.y * 1.3) * 5.0 + t * 1.5), 12.0));
		f *= 0.93 + 0.07 * step(0.5, frac((p.x + p.y) * 17.0));
		r = Ink(f, in0);
		r = Over(r, Ink(c2.rgb * 0.14 + 0.02, Cov(d - 0.045)));
		r = Over(r, Ink(Tri(p.x * 0.3 - t * 0.2 + 0.4), Cov(d - 0.064)));
		r = Over(r, Ink(Tri(p.x * 0.2 - t * 0.14), exp(-o * 7.0) * 0.5 * glow * win));
	} else if (sty < 14.5) {
		float e = 9.0;
		float k0 = 0.0;
		for (int k = 1; k < 7; k++) {
			float a = D(q - float2(0.017, 0.017) * float(k) / size);
			k0 += step(a, 0.028) * step(e, 8.0) * 0.0;
			e = min(e, a);
		}
		float3 f = lerp(c3.rgb, c3.rgb * 0.80, step(0.52, y - p.x * 0.0));
		r = Ink(lerp(f, br, bri), in0);
		r = Over(r, Ink(pt, Cov(d - 0.026)));
		r = Over(r, Ink(lerp(c1.rgb, c1.rgb * 0.55, y), Cov(e)));
		r = Over(r, Ink(pt, Cov(e - 0.026)));
		r = Over(r, Ink(c1.rgb, exp(-o * 8.0) * 0.35 * glow * win) + k0);
	} else if (sty < 15.5) {
		float s0 = floor(t * 6.0);
		float hit = step(0.80, Rnd(float2(s0, 4.0)));
		float g = Cov(D(q + float2(0.045 + 0.05 * hit, 0.0) / size));
		float cut = step(0.014, abs(p.y - 0.42));
		r = Ink(lerp(c3.rgb, c1.rgb, step(0.42, p.y)), in0 * cut);
		r = Over(r, Ink(c2.rgb, g * (1.0 - in0) * step(0.3, frac(p.y * 13.0 + t * 0.7))));
		r = Over(r, Ink(pt, Cov(d - 0.035) * 0.85));
		r = Over(r, Ink(c1.rgb, exp(-o * 9.0) * 0.45 * glow * win));
	} else if (sty < 16.5) {
		float w0 = (Noi(p * 5.0 + floor(t * 5.0) * 3.7) - 0.5) * 0.022;
		float e = D(q - float2(0.075, 0.075) / size) + w0;
		float dt = smoothstep(-0.05, 0.05, 0.10 + 0.34 * y - Bola(p, 8.0));
		r = Ink(lerp(c3.rgb, lerp(c3.rgb, c1.rgb, 0.85), dt * step(0.25, y)), Cov(d + w0));
		r = Over(r, Ink(pt, Cov(d + w0 - 0.050)));
		r = Over(r, Ink(c2.rgb, Cov(e - 0.040)));
		r = Over(r, Ink(pt, Cov(e - 0.066)));
	} else if (sty < 17.5) {
		float g = d - 0.055 - 0.095 * Noi(p * 2.6 + float2(t * 0.45, -t * 0.7)) * clamp(0.6 + y, 0.0, 1.4);
		float3 c = lerp(c1.rgb, c2.rgb, 0.5 + 0.5 * sin(p.x * 1.5 - t * 0.8 + p.y * 2.0));
		r = Ink(c3.rgb, in0);
		r = Over(r, Ink(lerp(c * 0.55, c, smoothstep(0.0, 0.05, d)), Cov(d - 0.05)));
		r = Over(r, Ink(lerp(c, br, 0.65 * exp(-abs(g + 0.028) * 90.0) * step(p.y, 0.35)), Cov(g)));
		r = Over(r, Ink(c, exp(-max(g, 0.0) * 10.0) * 0.45 * glow * win));
	} else if (sty < 18.5) {
		r = Ink(lerp(lerp(c3.rgb, c1.rgb, 0.75 * smoothstep(0.15, 1.0, y)), br, bri), in0);
		r = Over(r, Ink(c1.rgb, exp(-o * 9.0) * bri * 0.8 * glow * win));
		r = Over(r, Ink(float3(0.0, 0.0, 0.0), exp(-max(D(q - float2(0.0, 0.035) / size), 0.0) * 9.0) * 0.55 * win));
	} else {
		float bt = pow(1.0 - frac(t * 0.8), 3.0);
		r = Ink(lerp(c3.rgb, c1.rgb, 0.45 * bt), in0);
		for (int k = 0; k < 3; k++) {
			float u = frac(t * 0.4 + float(k) / 3.0);
			r = Over(r, Ink(lerp(c1.rgb, c2.rgb, u), Lin(d - u * pad * 0.8 - 0.02, 0.011) * (1.0 - u) * (1.0 - u)));
		}
		r = Over(r, Ink(c1.rgb, exp(-o * 9.0) * (0.35 + 0.55 * bt) * glow * win));
		r = Over(r, Ink(pt, exp(-o * 9.0) * 0.35 * win));
	}
	return r;
}
)"
R"(// d e ds: a distância da borda, e a mesma com a forma andada para baixo e para a direita (a sombra dura).
float4 BordaN(float d, float ds, float2 p, float2 b, float s, float per)
{
	float w = thick;
	float3 br = float3(1.0, 1.0, 1.0);
	float3 pt = float3(0.03, 0.03, 0.05);
	float ou = max(d, 0.0);
	float fora = smoothstep(-aa, aa, d);
	float win = clamp(1.0 - max(d, -d * 2.5) / pad, 0.0, 1.0);
	win = win * win * (3.0 - 2.0 * win);
	float m = min(b.x, b.y);
	float4 r = float4(0.0, 0.0, 0.0, 0.0);
	if (sty < 10.5) {
		float2 e = p * 1.7 / (0.4 + m);
		float n = Fbm(e * 1.5 + float2(-t * 0.35, t * 0.28));
		float3 c = lerp(c1.rgb, c2.rgb, smoothstep(0.28, 0.72, Noi(e + float2(t * 0.30, -t * 0.22))));
		c = lerp(c, br, 0.45 * smoothstep(0.55, 0.85, n));
		r = Ink(lerp(c, br, 0.65), Lin(d - w * 0.4, w * 0.5));
		r = Over(r, Ink(c, (fora * exp(-ou / (pad * (0.10 + 0.62 * n * n))) + (1.0 - fora) * exp(min(d, 0.0) * 26.0) * 0.7) * win * (0.35 + 0.65 * glow)));
	} else if (sty < 11.5) {
		float l = w * 6.5;
		float x = clamp(d / l, 0.0, 1.0);
		float lig = 0.5 + 0.5 * cos(6.28318 * (s - 0.04 - t * 0.05));
		float sh = pow(0.5 + 0.5 * sin((p.x - p.y) * 4.0 - t * 1.1), 10.0);
		float3 c = lerp(c1.rgb, c2.rgb, 0.5 + 0.5 * sin(p.x * 2.2 + p.y * 2.6 + t * 0.6));
		float bo = Cov(d - l) * fora;
		r = Ink(br, Lin(d - l + w * 0.25, w * 0.26) * (0.35 + 0.65 * lig));
		r = Over(r, Ink(br, Lin(d - w * 0.2, w * 0.20) * (0.30 + 0.6 * (1.0 - lig))));
		r = Over(r, Ink(lerp(c, br, clamp(0.12 + 0.65 * sh + 0.45 * pow(abs(2.0 * x - 1.0), 4.0), 0.0, 1.0)), bo * (0.42 + 0.40 * sh)));
		r = Over(r, Ink(c, exp(-max(d - l, 0.0) * 18.0) * 0.45 * glow * win * fora));
		r = Over(r, Ink(pt, exp(-max(d - l, 0.0) * 15.0) * 0.45 * win * fora));
	} else if (sty < 12.5) {
		float l = w * (6.6 + 0.8 * sin(6.28318 * s * 3.0 + t * 0.9) + 0.4 * sin(6.28318 * s * 5.0 - t * 1.3));
		float nx = clamp(d / l, 0.0, 1.0) * 2.0 - 1.0;
		float h = sqrt(max(0.0, 1.0 - nx * nx));
		float3 c = Crom(nx * 2.6 + 1.5 * sin(6.28318 * s * 3.0 + t * 0.7) + 4.0 * Noi(p * 1.9 + t * 0.20));
		c = c * (0.45 + 0.55 * h) + pow(clamp(h * (0.62 - 0.55 * nx), 0.0, 1.0), 10.0) * 0.6;
		r = Ink(c, Cov(d - l) * fora);
		r = Over(r, Ink(c1.rgb, exp(-max(d - l, 0.0) * 20.0) * 0.40 * glow * win * fora));
		r = Over(r, Ink(pt, exp(-max(d - l, 0.0) * 14.0) * 0.55 * win * fora));
	} else if (sty < 13.5) {
		float l = w * 5.2;
		float bo = Cov(d - l) * fora;
		float3 c = Tri((p.x + p.y) * 0.55 - t * 0.12);
		c = lerp(c, br, 0.8 * pow(0.5 + 0.5 * sin((p.x * 1.0 - p.y * 1.3) * 7.0 + t * 1.5), 12.0));
		c *= 0.90 + 0.10 * step(0.5, frac((p.x + p.y) * 24.0));
		c += Star(p * 11.0, 3.0) * 0.9;
		r = Ink(br, (Lin(d - l, w * 0.45) + Lin(d - w * 0.2, w * 0.35) * 0.8));
		r = Over(r, Ink(c, bo));
		r = Over(r, Ink(Tri((p.x + p.y) * 0.4 - t * 0.12), exp(-max(d - l, 0.0) * 15.0) * 0.70 * glow * win * fora));
	} else if (sty < 14.5) {
		float l = w * 6.6;
		float k = b.x + b.y + 2.0 * l - abs(p.x) - abs(p.y);
		float cut = smoothstep(l - aa, l + aa, k);
		float lim = p.x * p.y > 0.0 ? m * 1.02 + l : m * 0.55 + l;
		float a1 = 1.0 - smoothstep(lim - aa, lim + aa, k);
		float a2 = smoothstep(lim + w * 2.0 - aa, lim + w * 2.0 + aa, k) * (1.0 - smoothstep(lim + w * 5.5 - aa, lim + w * 5.5 + aa, k));
		float3 c = pt * 1.6 + 0.035 * step(0.5, frac((p.x + p.y) * 14.0));
		c = lerp(c, lerp(c1.rgb, c1.rgb * 0.62, clamp(d / l, 0.0, 1.0)), a1);
		c = lerp(c, c2.rgb, a2);
		c += 0.60 * exp(-abs(p.x + p.y - (frac(t * 0.20) * 3.2 - 1.6) * (b.x + b.y)) * 9.0);
		r = Ink(c1.rgb, Lin(d - w * 0.3, w * 0.35) * cut);
		r = Over(r, Ink(c, Cov(d - l) * fora * cut));
		r = Over(r, Ink(c1.rgb, exp(-max(d - l, 0.0) * 20.0) * 0.35 * glow * win * fora));
		r = Over(r, Ink(pt, exp(-max(d - l, 0.0) * 16.0) * 0.50 * win * fora));
	} else if (sty < 15.5) {
		float l = w * 6.6;
		float k = b.x + b.y + 2.0 * l - abs(p.x) - abs(p.y);
		float cut = smoothstep(l * 0.9 - aa, l * 0.9 + aa, k);
		float q = p.x * sign(p.y) / b.x;
		float hz = step(b.y, abs(p.y)) * step(-0.05, q) * step(q, 0.70);
		float bo = Cov(d - l) * fora * cut;
		float ls = step(0.5, frac((p.x + abs(p.y)) * 9.0 - t * 0.45));
		float co = step(b.x - m * 0.10, abs(p.x)) * step(b.y - m * 0.10, abs(p.y));
		float u = floor(s * per * 3.0);
		float sg = step(0.22, frac(s * per * 3.0)) * step(0.45, Rnd(float2(u, floor(t * 1.4 + Rnd(float2(u, 2.0))))));
		r = Ink(lerp(pt, c1.rgb, ls), bo * hz);
		r = Over(r, Ink(c1.rgb, bo * co));
		r = Over(r, Ink(c1.rgb, Lin(d - w * 1.2, w * 0.9)));
		r = Over(r, Ink(c2.rgb, Lin(d - w * 4.6, w * 1.3) * sg * (1.0 - co) * cut));
		r = Over(r, Ink(pt * 1.5, bo * 0.72));
		r = Over(r, Ink(c1.rgb, exp(-max(d - l * 0.4, 0.0) * 16.0) * 0.45 * glow * win * fora));
	} else if (sty < 16.5) {
		float l = w * 5.0;
		float n = (Noi(p * 6.0 + floor(t * 5.0) * 3.7) - 0.5) * w * 2.0;
		float e = ds + n;
		float d1 = d + n;
		float dt = smoothstep(-0.05, 0.05, 0.16 + 0.24 * clamp(0.5 + p.y / (2.0 * b.y), 0.0, 1.0) - Bola(p, 9.0));
		r = Ink(pt, Lin(d1 - w * 0.2, w * 0.7));
		r = Over(r, Ink(c3.rgb, Cov(d1 - l) * fora));
		r = Over(r, Ink(pt, Cov(d1 - l - w * 1.5) * fora));
		r = Over(r, Ink(lerp(c1.rgb, c2.rgb, dt), Cov(e - l - w * 0.6) * fora));
		r = Over(r, Ink(pt, Cov(e - l - w * 2.1) * fora));
	} else if (sty < 17.5) {
		float2 e = p / (0.5 + m) * 1.0;
		float n = Noi(e * 4.2 + float2(t * 0.35, -t * 0.55));
		float n2 = Noi(e * 7.5 + float2(-t * 0.45, t * 0.30));
		float l = w * 2.6 + pad * 0.62 * smoothstep(0.25, 0.95, n * 0.7 + n2 * 0.3);
		float x = clamp(d / l, 0.0, 1.0);
		float3 c = lerp(c1.rgb, c2.rgb, 0.5 + 0.5 * sin(6.28318 * s * 2.0 + t * 0.6 + n * 3.0));
		c = lerp(c * 0.62, lerp(c, br, 0.18), smoothstep(0.0, 0.75, x));
		c = lerp(c, br, 0.80 * smoothstep(0.60, 0.72, x) * (1.0 - smoothstep(0.74, 0.86, x)) * smoothstep(0.45, 0.7, n2));
		r = Ink(c, (1.0 - smoothstep(l - aa * 1.6, l + aa * 1.6, d)) * fora);
		r = Over(r, Ink(lerp(c1.rgb, c2.rgb, n), exp(-max(d - l, 0.0) * 18.0) * 0.55 * glow * win * fora));
	} else if (sty < 18.5) {
		float k = b.x + b.y - abs(p.x) - abs(p.y);
		float e = frac(s - t * 0.07);
		float g = exp(-abs(e - 0.5) * 34.0) + exp(-min(e, 1.0 - e) * 34.0);
		float3 c = lerp(c1.rgb, br, clamp(g, 0.0, 1.0));
		float a1 = 1.0 - smoothstep(m * 0.86 - aa, m * 0.86 + aa, k);
		float a2 = 1.0 - smoothstep(m * 0.46 - aa, m * 0.46 + aa, k);
		r = Ink(c, Lin(d - w * 0.9, w * 0.34));
		r = Over(r, Ink(c2.rgb, Lin(d - w * 3.4, w * 0.24) * a1 * 0.95));
		r = Over(r, Ink(c, Lin(d - w * 5.9, w * 0.34) * a2));
		r = Over(r, Ink(c1.rgb, exp(-abs(d - w * 0.9) * 20.0) * (0.10 + g) * glow * win));
		r = Over(r, Ink(float3(0.0, 0.0, 0.0), exp(-ou * 13.0) * 0.45 * win * fora));
	} else {
		float n = floor(per * 12.0);
		float u = floor(s * n);
		float v = Noi(float2(u * 0.45, t * 2.4)) * 0.65 + Noi(float2(u * 1.7 + 9.0, t * 4.6)) * 0.35;
		float h = w * 2.6 + pad * 0.80 * pow(abs(v), 2.2);
		float bar = (1.0 - smoothstep(0.27, 0.34, abs(frac(s * n) - 0.5))) * step(w * 1.9, d) * (1.0 - smoothstep(h - aa, h + aa, d));
		float3 c = lerp(c1.rgb, c2.rgb, clamp(d / (pad * 0.55), 0.0, 1.0));
		r = Ink(lerp(c1.rgb, br, 0.45), Lin(d - w * 0.5, w * 0.5));
		r = Over(r, Ink(c, bar));
		r = Over(r, Ink(c, exp(-ou * 15.0) * (0.35 + 0.5 * v) * glow * win));
	}
	return r;
}
)"
R"(// O recheio da placa do nome e das redes. faixa: tem a frase de baixo.
float4 PlacaN(float2 p, float2 uv, float2 b)
{
	float3 br = float3(1.0, 1.0, 1.0);
	float3 c = float3(0.035, 0.035, 0.05);
	float k = 0.92;
	float bx = step(0.035, p.y) * faixa;
	if (sty < 10.5) {
		float n = Fbm(p * float2(0.9, 1.6) + float2(t * 0.22, -t * 0.12));
		c += lerp(c1.rgb, c2.rgb, smoothstep(0.2, 0.8, Noi(p * 0.8 - t * 0.15))) * 0.62 * smoothstep(0.42, 0.85, n);
	} else if (sty < 11.5) {
		float sh = pow(0.5 + 0.5 * sin((p.x - p.y) * 1.6 - t * 0.9), 14.0);
		c = lerp(c1.rgb, c2.rgb, uv.x) * (0.34 - 0.20 * uv.y) + 0.20 * sh + 0.05;
		k = 0.70;
	} else if (sty < 12.5) {
		c = c2.rgb * 0.16 + 0.035 + 0.045 * Noi(float2(p.x * 1.5, p.y * 70.0)) + 0.10 * pow(0.5 + 0.5 * sin(p.x * 1.4 - p.y - t * 0.7), 8.0);
	} else if (sty < 13.5) {
		c = Tri(p.x * 0.22 + p.y * 0.35 - t * 0.07) * 0.30 + 0.02;
		c += 0.10 * pow(0.5 + 0.5 * sin((p.x - p.y * 1.3) * 2.4 + t * 1.2), 12.0);
	} else if (sty < 14.5) {
		c += 0.03 * step(0.5, frac((p.x + p.y) * 7.0));
		c = lerp(c, lerp(c1.rgb, c1.rgb * 0.70, clamp(p.y * 2.0, 0.0, 1.0)), bx);
		c = lerp(c, c1.rgb, 1.0 - step(0.15, p.x + b.x));
		c = lerp(c, c2.rgb, step(0.15, p.x + b.x) * (1.0 - step(0.21, p.x + b.x)));
		c += 0.40 * exp(-abs(p.x + p.y * 0.5 - (frac(t * 0.20) * 3.4 - 1.7) * b.x) * 5.0);
	} else if (sty < 15.5) {
		c += c1.rgb * 0.05 * step(0.5, frac(p.y * 22.0 - t * 0.8));
		c = lerp(c, c1.rgb, bx);
		c = lerp(c, c2.rgb * 0.9, step(b.x - 0.16, p.x) * (1.0 - bx) * step(0.5, frac((p.x + p.y) * 6.5 - t * 0.4)));
	} else if (sty < 16.5) {
		c = lerp(c1.rgb, c2.rgb, smoothstep(-0.05, 0.05, 0.42 * clamp(uv.x * 0.7 + uv.y * 0.6 - 0.55, 0.0, 1.0) - Bola(p, 5.0)));
		k = 1.0;
	} else if (sty < 17.5) {
		c = lerp(c1.rgb, c2.rgb, smoothstep(0.2, 0.8, Noi(p * 1.1 + float2(-t * 0.25, t * 0.2)))) * 0.50;
		k = 0.97;
	} else if (sty < 18.5) {
		c = float3(0.02, 0.02, 0.025);
		k = 0.80;
	} else {
		float u = floor(p.x * 9.0);
		float h = 0.55 * pow(abs(Noi(float2(u * 0.45, t * 2.4))), 1.5);
		c += lerp(c1.rgb, c2.rgb, uv.x) * 0.24 * step(0.5 - h, p.y) * step(abs(frac(p.x * 9.0) - 0.5), 0.32);
	}
	return float4(c * k, k);
}
)"
R"(float3 FundoN(float2 p, float2 u, float asp)
{
	float3 br = float3(1.0, 1.0, 1.0);
	float3 c = float3(0.02, 0.02, 0.035);
	if (sty < 10.5) {
		c = lerp(float3(0.01, 0.012, 0.03), c2.rgb * 0.10, u.y);
		for (int k = 0; k < 4; k++) {
			float n = float(k);
			float x = p.x * (0.9 + 0.25 * n) + 0.5 * Noi(float2(p.x * 1.4 + n * 7.0, t * 0.16)) + t * 0.03 * (n - 1.5);
			float y = -0.05 + 0.10 * n + 0.22 * (Noi(float2(x * 1.5 + n * 3.1, t * 0.13)) - 0.5);
			float ray = 0.35 + 0.65 * Noi(float2(x * 15.0, t * 0.5 + n * 4.0));
			float a = p.y < y ? exp((p.y - y) * (3.2 + n)) : exp((y - p.y) * 26.0);
			c += lerp(c1.rgb, c2.rgb, clamp((y - p.y) * 2.4 + 0.15 * n, 0.0, 1.0)) * a * ray * 0.46;
		}
		c += 0.7 * Star(p * 22.0, 5.0) * step(p.y, 0.1);
	} else if (sty < 11.5) {
		float a = 0.0;
		float3 e = float3(0.0, 0.0, 0.0);
		for (int k = 0; k < 5; k++) {
			float n = float(k);
			float2 o = float2(0.75 * sin(t * (0.10 + 0.03 * n) + n * 2.1), 0.36 * cos(t * (0.13 + 0.02 * n) + n * 1.3));
			float g = exp(-dot(p - o, p - o) * (6.0 + 2.0 * n));
			e += lerp(c1.rgb, c2.rgb, frac(n * 0.6)) * g;
			a += g;
		}
		c = float3(0.05, 0.05, 0.08) + e * 0.55;
		float2 b = float2(asp * 0.5 - 0.055, 0.445);
		float2 q = abs(p) - b + 0.07;
		float d = min(max(q.x, q.y), 0.0) + length(max(q, float2(0.0, 0.0))) - 0.07;
		float i0 = 1.0 - smoothstep(-0.0012, 0.0012, d);
		c *= 1.0 - 0.45 * exp(-max(d, 0.0) * 14.0) * (1.0 - i0);
		c = lerp(c, c * 0.52 + 0.07 + 0.05 * pow(0.5 + 0.5 * sin((p.x - p.y) * 3.0 - t * 0.6), 10.0), i0);
		c += br * (1.0 - smoothstep(0.0008, 0.0028, abs(d))) * (0.25 + 0.55 * (0.5 - 0.5 * sin(atan2(p.y, p.x) + 0.8 + t * 0.2)));
	} else if (sty < 12.5) {
		float2 q = p * 1.3;
		q += 0.55 * float2(sin(q.y * 2.1 + t * 0.21), cos(q.x * 1.8 - t * 0.17));
		q += 0.30 * float2(sin(q.y * 4.3 - t * 0.26), cos(q.x * 3.9 + t * 0.19));
		float v = sin(q.x * 3.0 + q.y * 2.0) * 2.4 + q.y * 5.0;
		c = Crom(v) * (0.50 + 0.20 * sin(q.x * 2.0 + 1.0));
		c *= 1.0 - 0.72 * exp(-dot(p * float2(0.62, 1.7), p * float2(0.62, 1.7)) * 3.2);
	} else if (sty < 13.5) {
		float2 q = p + 0.16 * float2(Noi(p * 2.2 + t * 0.10), Noi(p * 2.2 - t * 0.12 + 5.0));
		c = Tri((q.x + q.y * 1.3) * 0.75 - t * 0.05) * 0.42;
		c += 0.30 * lerp(c1.rgb, br, 0.6) * pow(0.5 + 0.5 * sin((q.x - q.y * 1.3) * 6.0 + t * 0.7), 14.0);
		c *= 0.88 + 0.12 * step(0.5, frac((p.x + p.y) * 60.0));
		c += 0.8 * Star(p * 12.0, 8.0);
		c *= 1.0 - 0.45 * exp(-dot(p * float2(0.7, 1.9), p * float2(0.7, 1.9)) * 3.0);
	} else if (sty < 14.5) {
		float x = p.x + p.y * 0.55;
		c = float3(0.03, 0.03, 0.045) + 0.018 * step(0.5, frac(x * 24.0));
		for (int k = 0; k < 5; k++) {
			float n = float(k);
			float sd = step(0.5, frac(n * 0.5)) * 2.0 - 1.0;
			float o = sd * (asp * 0.5 - 0.02 - 0.15 * floor(n * 0.5) + 0.035 * sin(t * (0.5 + 0.13 * n) + n));
			float w = 0.075 - 0.012 * n;
			float g = 1.0 - smoothstep(w - 0.0015, w + 0.0015, abs(x - o));
			float3 e = lerp(c1.rgb, c2.rgb, step(1.5, n) * step(n, 3.5));
			c = lerp(c, e * (0.95 - 0.45 * u.y), g * (0.95 - 0.12 * n));
		}
		c += lerp(c1.rgb, br, 0.4) * 0.35 * exp(-abs(x - frac(t * 0.12) * 5.0 + 2.5) * 12.0);
		float h = abs(p.y) - 0.445;
		c = lerp(c, c1.rgb, step(0.0, h) * step(h, 0.007));
	} else if (sty < 15.5) {
		float2 g = abs(frac(p * 9.0) - 0.5);
		c = float3(0.025, 0.027, 0.035) + c1.rgb * 0.05 * smoothstep(0.485, 0.5, max(g.x, g.y));
		float2 a = floor(p * 9.0);
		c += c2.rgb * 0.13 * step(0.90, Rnd(a + floor(t * 1.2 + Rnd(a) * 4.0)));
		float h = abs(p.y);
		float dir = sign(p.y);
		c = lerp(c, lerp(float3(0.03, 0.03, 0.04), c1.rgb, step(0.5, frac((p.x + p.y) * 7.0 + dir * t * 0.25))), step(0.425, h) * step(h, 0.468));
		c = lerp(c, c1.rgb, step(0.407, h) * step(h, 0.412));
		float2 e = float2(abs(p.x) - asp * 0.5 + 0.09, h - 0.33);
		float k = step(abs(e.x), 0.035) * step(abs(e.y), 0.035) * (1.0 - step(abs(e.x + 0.005), 0.030) * step(abs(e.y + 0.005), 0.030));
		c = lerp(c, c2.rgb, k);
		c += c1.rgb * 0.10 * exp(-abs(p.y - frac(t * 0.13) * 1.2 + 0.6) * 24.0);
	} else if (sty < 16.5) {
		float an = atan2(p.y + 0.02, p.x) / 6.28318;
		float r0 = length(p);
		float ra = step(0.5, frac(an * 16.0 + t * 0.03));
		c = lerp(c1.rgb, lerp(c1.rgb, br, 0.32), ra);
		c = lerp(c, c2.rgb, smoothstep(-0.04, 0.04, 0.60 * smoothstep(0.35, 1.15, r0) - Bola(p + t * 0.006, 17.0)));
		float n = 0.035 * abs(frac(an * 15.0) - 0.5) * 2.0;
		float ex = length(p * float2(0.62, 1.0)) - 0.27 - n * 1.4 - 0.008 * sin(t * 2.0);
		c = lerp(c, float3(0.03, 0.03, 0.05), 1.0 - smoothstep(-0.001, 0.001, ex - 0.012));
		c = lerp(c, c2.rgb * 0.55, 1.0 - smoothstep(-0.001, 0.001, ex));
	} else if (sty < 17.5) {
		float f = 0.0;
		for (int k = 0; k < 8; k++) {
			float n = float(k);
			float2 o = float2((Rnd(float2(n, 3.0)) - 0.5) * asp * 1.05 + 0.10 * sin(t * 0.3 + n), 0.62 * sin(t * (0.09 + 0.05 * Rnd(float2(n, 8.0))) + n * 2.4));
			float z = 0.09 + 0.09 * Rnd(float2(n, 6.0));
			f += z * z / (dot(p - o, p - o) + 0.0008);
		}
		float bd = 0.5 + 0.5 * sin(p.x * 2.0 + p.y * 3.0 + t * 0.3);
		float3 g = lerp(c1.rgb, c2.rgb, bd);
		c = lerp(c1.rgb, c2.rgb, 1.0 - bd) * 0.13 + 0.015;
		c += g * 0.16 * smoothstep(0.2, 1.0, f);
		float i0 = smoothstep(0.98, 1.03, f);
		c = lerp(c, lerp(g * 0.85, g * 0.42, smoothstep(1.0, 2.6, f)), i0);
		c += 0.50 * smoothstep(1.02, 1.10, f) * (1.0 - smoothstep(1.12, 1.30, f)) * step(p.y, 0.6);
	} else if (sty < 18.5) {
		float h = Fbm(p * 1.5 + float2(t * 0.025, t * 0.018)) * 11.0;
		float l = abs(frac(h) - 0.5);
		float z = 1.0 - smoothstep(0.0, 0.055, 0.5 - l);
		float gl = exp(-abs(p.x + p.y * 0.4 - frac(t * 0.06) * 3.6 + 1.8) * 3.5);
		c = float3(0.018, 0.018, 0.022) + lerp(c1.rgb, c2.rgb, step(0.5, frac(floor(h + 0.5) * 0.5))) * z * (0.13 + 0.65 * gl);
		c *= 1.0 - 0.6 * exp(-dot(p * float2(0.7, 1.9), p * float2(0.7, 1.9)) * 3.0);
		float2 q = float2(asp * 0.5 - 0.045, 0.455) - abs(p);
		float ed = min(q.x, q.y);
		c = lerp(c, c1.rgb * (0.65 + 0.6 * gl), 1.0 - smoothstep(0.0008, 0.0024, abs(ed)));
		c = lerp(c, c1.rgb * 0.8, (1.0 - smoothstep(0.0006, 0.0020, abs(ed - 0.014))) * step(q.x + q.y, 0.30));
	} else {
		float n = 64.0;
		float x = (p.x / asp + 0.5) * n;
		float i0 = floor(x);
		float v = Noi(float2(i0 * 0.35, t * 1.9)) * 0.65 + Noi(float2(i0 * 1.3 + 9.0, t * 4.0)) * 0.35;
		float h = 0.05 + 0.40 * pow(abs(v), 1.7) * (0.22 + 0.98 * abs(p.x / asp) * 2.0);
		float bar = step(abs(frac(x) - 0.5), 0.33);
		float y = 0.5 - p.y;
		float3 g = lerp(c1.rgb, c2.rgb, clamp(y * 2.2, 0.0, 1.0));
		float r0 = length(p);
		float bt = pow(1.0 - frac(t * 0.8), 3.0);
		c += lerp(c1.rgb, c2.rgb, u.x) * 0.16 * (1.0 + 0.6 * bt) * exp(-r0 * 2.2);
		for (int k = 0; k < 3; k++) {
			float w = frac(t * 0.16 + float(k) / 3.0);
			c += c2.rgb * 0.30 * (1.0 - w) * (1.0 - smoothstep(0.001, 0.006, abs(r0 - 0.15 - w * 0.75)));
		}
		c = lerp(c, g * 0.90, bar * step(y, h));
		c += g * 0.22 * exp(-max(y - h, 0.0) * 13.0) + g * bar * step(1.0 - y, h * 0.45) * 0.30;
	}
	return c;
}
)"
