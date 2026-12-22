// Fundo da webcam: acha a pessoa sem pano verde e desfoca ou recorta o resto.
// Quem acha a pessoa são dois modelos rodando no Windows, sem internet: um leve (MediaPipe, Apache 2.0) e um de vídeo (Robust Video Matting, GPL 3).
#include "engine.h"
#include <algorithm>
#include <atomic>
#include <cmath>
using std::max;
using std::min;
#include <chrono>
#include <condition_variable>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.AI.MachineLearning.h>
#include <obs.h>
#include <graphics/vec2.h>
#include <graphics/matrix4.h>

static const int MW = 512, MH = 288, NW = 256, NH = 144; // a máscara, e a entrada do modelo leve
static const char *FX = R"(
uniform float4x4 ViewProj;
uniform texture2d image;
uniform texture2d mask;
uniform texture2d soft;
uniform float2 stepv;
uniform float2 mpx;
uniform float2 lim;
uniform float4 zone;
sampler_state S { Filter = Linear; AddressU = Clamp; AddressV = Clamp; };
struct V { float4 pos : POSITION; float2 uv : TEXCOORD0; };
V Vs(V i) { V o; o.pos = mul(float4(i.pos.xyz, 1.0), ViewProj); o.uv = i.uv; return o; }
// Média de 16 pontos: encolher pulando pontos dava chuvisco, e a máscara tremia.
float4 Small(V i) : TARGET
{
	float4 s = float4(0.0, 0.0, 0.0, 0.0);
	for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) s += image.Sample(S, i.uv + stepv * float2(x - 1.5, y - 1.5));
	return s / 16.0;
}
// O pedaço que a pessoa escolheu para ficar sempre nítido (o microfone na frente, por exemplo).
float Keep(float2 uv)
{
	if (zone.z <= 0.0) return 0.0;
	float2 d = abs(uv - zone.xy) / zone.zw;
	d *= d;
	return 1.0 - smoothstep(0.7, 1.0, dot(d, d));
}
float4 Back(V i) : TARGET { float k = (1.0 - smoothstep(0.1, 0.6, mask.Sample(S, i.uv).r)) * (1.0 - Keep(i.uv)); return float4(image.Sample(S, i.uv).rgb * k, k); }
float4 Blur(V i) : TARGET
{
	float4 s = float4(0.0, 0.0, 0.0, 0.0);
	float n = 0.0;
	for (int k = -8; k <= 8; k++) { float w = exp(-k * k / 32.0); s += image.Sample(S, i.uv + stepv * k) * w; n += w; }
	return s / n;
}
float Person(float2 uv)
{
	float3 c = image.Sample(S, uv).rgb;
	float s = 0.0;
	float n = 0.0001;
	for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
		float2 q = uv + float2(x, y) * mpx;
		float3 d = image.Sample(S, q).rgb - c;
		float w = exp(-(x * x + y * y) * 0.3 - dot(d, d) * 45.0);
		s += mask.Sample(S, q).r * w;
		n += w;
	}
	return max(smoothstep(lim.x, lim.y, s / n), Keep(uv));
}
float4 Soft(V i) : TARGET
{
	float4 c = image.Sample(S, i.uv);
	float4 b = soft.Sample(S, i.uv);
	return float4(lerp(b.rgb / max(b.a, 0.004), c.rgb, max(Person(i.uv), 1.0 - smoothstep(0.004, 0.03, b.a))), c.a);
}
float4 Cut(V i) : TARGET { float4 c = image.Sample(S, i.uv); return float4(c.rgb, c.a * Person(i.uv)); }
technique TSmall { pass { vertex_shader = Vs(i); pixel_shader = Small(i); } }
technique TBack { pass { vertex_shader = Vs(i); pixel_shader = Back(i); } }
technique TBlur { pass { vertex_shader = Vs(i); pixel_shader = Blur(i); } }
technique TSoft { pass { vertex_shader = Vs(i); pixel_shader = Soft(i); } }
technique TCut { pass { vertex_shader = Vs(i); pixel_shader = Cut(i); } }
)";

struct Fundo {
	obs_source_t *self = nullptr;
	gs_effect_t *fx = nullptr;
	// Os últimos quadros ficam guardados até a máscara de cada um ficar pronta.
	enum { SLOTS = 6 };
	gs_texrender_t *full[SLOTS] = {}, *small_ = nullptr, *a = nullptr, *b = nullptr;
	gs_stagesurf_t *stage = nullptr;
	gs_texture_t *mask = nullptr;
	bool fresh = false;
	int staged = -1, show = -1;
	std::thread th;
	std::mutex mx;
	std::condition_variable cv;
	std::vector<uint8_t> in, out, seen;
	bool fine = false, fineNow = false; // de qual modelo é a máscara
	int ask = -1, work = -1, done = -1; // de qual quadro é cada passo
	bool quit = false;
	std::atomic<bool> bad{false};
};

static Fundo *one;
// O último quadro pequeno da câmera, para escolher o pedaço nítido em cima dele.
bool BackLook(std::vector<uint8_t> &q, int &w, int &h)
{
	w = MW, h = MH;
	if (!one) return false;
	std::lock_guard<std::mutex> l(one->mx);
	if (one->seen.size() != (size_t)MW * MH * 4) return false;
	q = one->seen;
	return true;
}
static std::wstring ModelFile(int id, const wchar_t *name)
{
	std::wstring f = dataDir + L"\\" + name;
	HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA);
	if (!r) return f;
	DWORD n = SizeofResource(nullptr, r);
	WIN32_FILE_ATTRIBUTE_DATA a{};
	if (GetFileAttributesExW(f.c_str(), GetFileExInfoStandard, &a) && a.nFileSizeLow == n) return f;
	if (FILE *h = _wfopen(f.c_str(), L"wb")) { fwrite(LockResource(LoadResource(nullptr, r)), 1, n, h); fclose(h); }
	return f;
}
// Tira pedaços soltos do fundo e fecha buraquinhos dentro da pessoa.
static void Clean(const std::vector<float> &m, std::vector<float> &o)
{
	o = m;
	std::vector<int> tag(MW * MH, -1), pile;
	struct Blob { bool in, edge; int n; float sum; };
	std::vector<Blob> all;
	int big = 0;
	for (int i = 0; i < MW * MH; i++) {
		if (tag[i] >= 0) continue;
		const int id = (int)all.size();
		Blob b{m[i] > .5f, false, 0, 0};
		tag[i] = id;
		pile.assign(1, i);
		while (!pile.empty()) {
			const int p = pile.back(), x = p % MW, y = p / MW;
			pile.pop_back();
			b.n++;
			b.sum += m[p];
			if (!x || !y || x == MW - 1 || y == MH - 1) b.edge = true;
			auto go = [&](bool ok, int q) { if (ok && tag[q] < 0 && (m[q] > .5f) == b.in) { tag[q] = id; pile.push_back(q); } };
			go(x > 0, p - 1); go(x < MW - 1, p + 1); go(y > 0, p - MW); go(y < MH - 1, p + MW);
		}
		if (b.in) big = max(big, b.n);
		all.push_back(b);
	}
	for (int i = 0; i < MW * MH; i++) {
		const Blob &b = all[tag[i]];
		const bool drop = b.in && b.n < big * .015f, fill = !b.in && !b.edge && b.n < 600 && b.sum > b.n * .12f;
		if (!drop && !fill) continue;
		// A beirada do pedaço vai junto, senão sobra um contorno.
		for (int y = max(0, i / MW - 1); y <= min(MH - 1, i / MW + 1); y++) for (int x = max(0, i % MW - 1); x <= min(MW - 1, i % MW + 1); x++) {
			float &v = o[y * MW + x];
			v = drop ? min(v, .05f) : max(v, 1.f);
		}
	}
}
using namespace winrt::Windows::AI::MachineLearning;
using Clk = std::chrono::steady_clock;
static double Since(Clk::time_point t) { return std::chrono::duration<double, std::milli>(Clk::now() - t).count(); }
// Modelo leve, no processador: abre na hora, borda mais simples.
struct Light {
	LearningModel m = LearningModel::LoadFromFilePath(ModelFile(200, L"pessoa.onnx"));
	LearningModelSession s{m, LearningModelDevice(LearningModelDeviceKind::Cpu)};
	winrt::hstring in = m.InputFeatures().GetAt(0).Name(), out = m.OutputFeatures().GetAt(0).Name();
	std::vector<float> px = std::vector<float>(NW * NH * 3), old = std::vector<float>(NW * NH, 0.f), o;
	void run(const std::vector<uint8_t> &q, std::vector<float> &to)
	{
		for (int y = 0; y < NH; y++) for (int x = 0; x < NW; x++) for (int c = 0; c < 3; c++) {
			const uint8_t *p = &q[(y * 2 * MW + x * 2) * 4 + c];
			px[(y * NW + x) * 3 + c] = (p[0] + p[4] + p[MW * 4] + p[MW * 4 + 4]) / 1020.f;
		}
		LearningModelBinding b(s);
		b.Bind(in, TensorFloat::CreateFromArray({1, NH, NW, 3}, px));
		auto v = s.Evaluate(b, L"").Outputs().Lookup(out).as<TensorFloat>().GetAsVectorView();
		o.resize(v.Size());
		v.GetMany(0, o);
		const int ch = (int)o.size() / (NW * NH);
		if (ch < 1) throw winrt::hresult_error(E_FAIL);
		for (int i = 0; i < NW * NH; i++) {
			// Dois canais: fundo e pessoa.
			float p = ch == 1 ? o[i] : 1 / (1 + expf(o[i * ch] - o[i * ch + 1]));
			// Entre um quadro e outro muda aos poucos onde há dúvida, para a borda não piscar.
			old[i] += (p - old[i]) * (fabsf(p - old[i]) > .35f ? .85f : .5f);
		}
		for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
			const float fx = min(NW - 1.f, max(0.f, x / 2.f - .25f)), fy = min(NH - 1.f, max(0.f, y / 2.f - .25f));
			const int a = (int)fx, b2 = (int)fy, c = min(NW - 1, a + 1), d = min(NH - 1, b2 + 1);
			const float u = fx - a, w = fy - b2;
			to[y * MW + x] = (old[b2 * NW + a] * (1 - u) + old[b2 * NW + c] * u) * (1 - w) + (old[d * NW + a] * (1 - u) + old[d * NW + c] * u) * w;
		}
	}
};
// Modelo feito para vídeo (Robust Video Matting, GPL 3), na placa de vídeo: lembra dos quadros anteriores e segue cabelo e mãos.
struct Fine {
	LearningModel m = LearningModel::LoadFromFilePath(ModelFile(201, L"pessoa_video.onnx"));
	LearningModelSession s{m, LearningModelDevice(LearningModelDeviceKind::DirectXHighPerformance)};
	TensorFloat mem[4] = {nullptr, nullptr, nullptr, nullptr};
	std::vector<float> px = std::vector<float>(MW * MH * 3);
	Fine() { for (auto &t : mem) t = TensorFloat::CreateFromArray({1, 1, 1, 1}, std::vector<float>{0.f}); }
	void run(const std::vector<uint8_t> &q, std::vector<float> &to)
	{
		static const wchar_t *from[] = {L"r1i", L"r2i", L"r3i", L"r4i"}, *back[] = {L"r1o", L"r2o", L"r3o", L"r4o"};
		for (int c = 0; c < 3; c++) for (int i = 0; i < MW * MH; i++) px[c * MW * MH + i] = q[i * 4 + c] / 255.f;
		LearningModelBinding b(s);
		b.Bind(L"src", TensorFloat::CreateFromArray({1, 3, MH, MW}, px));
		for (int k = 0; k < 4; k++) b.Bind(from[k], mem[k]);
		b.Bind(L"downsample_ratio", TensorFloat::CreateFromArray({1}, std::vector<float>{1.f}));
		auto r = s.Evaluate(b, L"").Outputs();
		for (int k = 0; k < 4; k++) mem[k] = r.Lookup(back[k]).as<TensorFloat>();
		auto v = r.Lookup(L"pha").as<TensorFloat>().GetAsVectorView();
		if (v.Size() != to.size()) throw winrt::hresult_error(E_FAIL);
		v.GetMany(0, to);
	}
};
static void Work(Fundo *f)
{
	using namespace winrt;
	try {
		init_apartment(apartment_type::multi_threaded);
		Light light;
		std::unique_ptr<Fine> fine;
		// O modelo de vídeo leva um ou dois segundos para abrir; até lá vale o leve.
		auto opening = std::async(std::launch::async, []() -> std::unique_ptr<Fine> {
			try {
				init_apartment(apartment_type::multi_threaded);
				auto t0 = Clk::now();
				auto p = std::make_unique<Fine>();
				std::vector<uint8_t> q(MW * MH * 4, 90);
				std::vector<float> o(MW * MH);
				for (int i = 0; i < 3; i++) p->run(q, o);
				for (auto &t : p->mem) t = TensorFloat::CreateFromArray({1, 1, 1, 1}, std::vector<float>{0.f});
				blog(LOG_INFO, "Fundo da webcam: modelo de video pronto em %.0f ms", Since(t0));
				return p;
			} catch (const hresult_error &e) {
				blog(LOG_WARNING, "Fundo da webcam: sem o modelo de video: %s", winrt::to_string(e.message()).c_str());
			} catch (...) {}
			return nullptr;
		});
		std::vector<float> m(MW * MH), o;
		std::vector<uint8_t> q, r(MW * MH);
		double cost = 0;
		int n = 0;
		for (;;) {
			{
				std::unique_lock<std::mutex> l(f->mx);
				f->cv.wait(l, [&] { return f->ask >= 0 || f->quit; });
				if (f->quit) break;
				f->work = f->ask;
				f->ask = -1;
				q.swap(f->in);
			}
			if (opening.valid() && opening.wait_for(std::chrono::seconds(0)) == std::future_status::ready) { fine = opening.get(); cost = n = 0; }
			auto t0 = Clk::now();
			bool good = false;
			if (fine) try { fine->run(q, m); good = true; } catch (const hresult_error &e) {
				blog(LOG_WARNING, "Fundo da webcam: o modelo de video parou: %s", winrt::to_string(e.message()).c_str());
				fine.reset();
			}
			if (!good) light.run(q, m);
			Clean(m, o);
			for (int i = 0; i < MW * MH; i++) r[i] = (uint8_t)(255 * min(1.f, max(0.f, o[i])) + .5f);
			cost += Since(t0);
			if (++n == 90) {
				static int told = -1;
				if (told != (int)good) { told = good; blog(LOG_INFO, "Fundo da webcam: %.1f ms por quadro, modelo %s", cost / n, good ? "de video" : "leve"); }
				// Placa de vídeo ocupada demais (jogo pesado): a webcam não pode ficar lenta.
				if (good && cost / n > 30) { blog(LOG_INFO, "Fundo da webcam: %.1f ms, voltando para o modelo leve", cost / n); fine.reset(); }
				cost = n = 0;
			}
			std::lock_guard<std::mutex> l(f->mx);
			f->out = r;
			f->fine = good;
			f->done = f->work;
			f->work = -1;
		}
	} catch (const hresult_error &e) {
		blog(LOG_WARNING, "Fundo da webcam nao abriu: %s", winrt::to_string(e.message()).c_str());
		f->bad = true;
	} catch (...) { f->bad = true; }
}
static void *Create(obs_data_t *, obs_source_t *s)
{
	Fundo *f = new Fundo;
	f->self = s;
	obs_enter_graphics();
	char *err = nullptr;
	f->fx = gs_effect_create(FX, "fyw_fundo", &err);
	if (!f->fx) blog(LOG_WARNING, "Fundo: %s", err ? err : "?");
	bfree(err);
	for (auto *&t : f->full) t = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	f->small_ = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	f->a = gs_texrender_create(GS_RGBA16F, GS_ZS_NONE);
	f->b = gs_texrender_create(GS_RGBA16F, GS_ZS_NONE);
	f->stage = gs_stagesurface_create(MW, MH, GS_RGBA);
	f->mask = gs_texture_create(MW, MH, GS_R8, 1, nullptr, GS_DYNAMIC);
	obs_leave_graphics();
	one = f;
	return f;
}
static void Destroy(void *p)
{
	Fundo *f = (Fundo *)p;
	if (one == f) one = nullptr;
	{ std::lock_guard<std::mutex> l(f->mx); f->quit = true; }
	f->cv.notify_all();
	if (f->th.joinable()) f->th.join();
	obs_enter_graphics();
	gs_effect_destroy(f->fx);
	for (auto *t : f->full) gs_texrender_destroy(t);
	for (auto *t : {f->small_, f->a, f->b}) gs_texrender_destroy(t);
	gs_stagesurface_destroy(f->stage);
	gs_texture_destroy(f->mask);
	obs_leave_graphics();
	delete f;
}
static void Set(Fundo *f, const char *n, gs_texture_t *t) { gs_effect_set_texture(gs_effect_get_param_by_name(f->fx, n), t); }
// Vale para um desenho só: o libobs esquece os valores depois de cada um.
static void SetZone(Fundo *f)
{
	vec4 v;
	const float *z = cfg.bgZ;
	vec4_set(&v, (z[0] + z[2]) / 2, (z[1] + z[3]) / 2, cfg.bgZone ? max(.01f, (z[2] - z[0]) / 2) : 0.f, max(.01f, (z[3] - z[1]) / 2));
	gs_effect_set_vec4(gs_effect_get_param_by_name(f->fx, "zone"), &v);
}
static void Pass(Fundo *f, gs_texrender_t *to, gs_texture_t *from, int w, int h, const char *tech)
{
	gs_texrender_reset(to);
	if (!gs_texrender_begin(to, w, h)) return;
	gs_ortho(0, (float)w, 0, (float)h, -100, 100);
	Set(f, "image", from);
	Set(f, "mask", f->mask);
	SetZone(f);
	while (gs_effect_loop(f->fx, tech)) gs_draw_sprite(from, 0, w, h);
	gs_texrender_end(to);
}
static void Render(void *p, gs_effect_t *)
{
	Fundo *f = (Fundo *)p;
	obs_source_t *t = obs_filter_get_target(f->self);
	uint32_t w = obs_source_get_base_width(t), h = obs_source_get_base_height(t);
	if (!w || !h || !f->fx || f->bad) { obs_source_skip_video_filter(f->self); return; }
	if (!f->th.joinable()) f->th = std::thread(Work, f);
	if (f->fresh) {
		f->fresh = false;
		gs_blend_state_push();
		gs_reset_blend_state();
		gs_enable_blending(false);
		// Lê o quadro pequeno pedido na vez passada: assim a placa de vídeo não para para esperar.
		uint8_t *d;
		uint32_t line;
		if (f->staged >= 0 && gs_stagesurface_map(f->stage, &d, &line)) {
			{
				std::lock_guard<std::mutex> l(f->mx);
				f->in.resize(MW * MH * 4);
				for (int y = 0; y < MH; y++) memcpy(&f->in[y * MW * 4], d + y * line, MW * 4);
				// A câmera dá 30 quadros e a live 60: quadro repetido não gasta a placa de novo.
				if (f->in != f->seen) { f->seen = f->in; f->ask = f->staged; }
			}
			gs_stagesurface_unmap(f->stage);
			f->cv.notify_one();
			f->staged = -1;
		}
		bool now = false;
		int busy[4];
		{
			std::lock_guard<std::mutex> l(f->mx);
			// A máscara só vale para o quadro de onde ela saiu: os dois aparecem juntos.
			if (f->done >= 0) { gs_texture_set_image(f->mask, f->out.data(), MW, false); f->show = f->done; f->fineNow = f->fine; f->done = -1; now = true; }
			busy[0] = f->show, busy[1] = f->ask, busy[2] = f->work, busy[3] = f->done;
		}
		int k = 0;
		while (k < Fundo::SLOTS - 1 && (k == busy[0] || k == busy[1] || k == busy[2] || k == busy[3])) k++;
		gs_texrender_reset(f->full[k]);
		if (gs_texrender_begin(f->full[k], w, h)) {
			vec4 z;
			vec4_zero(&z);
			gs_clear(GS_CLEAR_COLOR, &z, 0, 0);
			gs_ortho(0, (float)w, 0, (float)h, -100, 100);
			obs_source_video_render(t);
			gs_texrender_end(f->full[k]);
		}
		if (gs_texture_t *im = gs_texrender_get_texture(f->full[k])) {
			vec2 v;
			vec2_set(&v, .25f / MW, .25f / MH);
			gs_effect_set_vec2(gs_effect_get_param_by_name(f->fx, "stepv"), &v);
			Pass(f, f->small_, im, MW, MH, "TSmall");
			if (gs_texture_t *q = gs_texrender_get_texture(f->small_)) { gs_stage_texture(f->stage, q); f->staged = k; }
		}
		if (now && cfg.bgMode == 1) if (gs_texture_t *im = gs_texrender_get_texture(f->full[f->show])) {
			int bw = 480, bh = max(1, (int)(480 * h / w));
			float r = .3f + 2.2f * cfg.bgBlur / 100.f;
			Pass(f, f->a, im, bw, bh, "TBack");
			for (int i = 0; i < 2; i++) {
				vec2 v;
				vec2_set(&v, r / bw, 0);
				gs_effect_set_vec2(gs_effect_get_param_by_name(f->fx, "stepv"), &v);
				Pass(f, f->b, gs_texrender_get_texture(f->a), bw, bh, "TBlur");
				vec2_set(&v, 0, r / bh);
				gs_effect_set_vec2(gs_effect_get_param_by_name(f->fx, "stepv"), &v);
				Pass(f, f->a, gs_texrender_get_texture(f->b), bw, bh, "TBlur");
			}
		}
		gs_blend_state_pop();
	}
	const bool has = f->show >= 0;
	// Enquanto o modelo abre, nada: nem recortado nem desfocado o quarto pode aparecer sem querer.
	if (!has) return;
	gs_texture_t *im = gs_texrender_get_texture(f->full[f->show]);
	if (!im) return;
	vec2 m;
	vec2_set(&m, f->fineNow ? .15f : .32f, f->fineNow ? .9f : .72f);
	gs_effect_set_vec2(gs_effect_get_param_by_name(f->fx, "lim"), &m);
	vec2_set(&m, 1.f / (f->fineNow ? MW : NW), 1.f / (f->fineNow ? MH : NH));
	gs_effect_set_vec2(gs_effect_get_param_by_name(f->fx, "mpx"), &m);
	Set(f, "image", im);
	Set(f, "mask", f->mask);
	if (gs_texture_t *q = gs_texrender_get_texture(f->a)) Set(f, "soft", q);
	SetZone(f);
	const char *tech = cfg.bgMode == 2 ? "TCut" : "TSoft";
	while (gs_effect_loop(f->fx, tech)) gs_draw_sprite(im, 0, w, h);
}
void RegisterBack()
{
	static obs_source_info i{};
	i.id = "fyw_fundo";
	i.type = OBS_SOURCE_TYPE_FILTER;
	i.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CAP_DISABLED;
	i.get_name = [](void *) { return "Fundo"; };
	i.create = Create;
	i.destroy = Destroy;
	i.video_tick = [](void *p, float) { ((Fundo *)p)->fresh = true; };
	i.video_render = Render;
	obs_register_source(&i);
}
