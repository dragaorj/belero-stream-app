// Corta os silêncios de uma gravação e salva outro vídeo. O original nunca é alterado.
// Roda num processo à parte (o próprio programa com /editar), para um arquivo ruim não derrubar o estúdio.
// Usa só o que já vem no Windows (Media Foundation), que lê e grava MP4 com a placa de vídeo.
#include <windows.h>
#include <shellapi.h>
#include <d3d11_4.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <codecapi.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include "editar.h"
#pragma comment(lib, "mfplat")
#pragma comment(lib, "mfreadwrite")
#pragma comment(lib, "mfuuid")
#pragma comment(lib, "d3d11")
#pragma comment(lib, "propsys")
using Microsoft::WRL::ComPtr;
typedef LONGLONG T; // tempo em unidades de 100 ns
static const T SEC = 10000000, STEP = SEC / 50;
static const int RATE = 48000;

// ---------- o processo que edita ----------
static HANDLE goEv, dad;
static void Tell(const std::string &s) { DWORD n; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), (s + "\n").c_str(), (DWORD)s.size() + 1, &n, nullptr); }
static void Percent(double p)
{
	static int last = -1;
	int v = std::clamp((int)(p * 100), 0, 99);
	if (v != last) Tell("P " + std::to_string(last = v));
}
struct Stop { int code; };
static void Ok(HRESULT h, int code = ED_FAIL)
{
	if (SUCCEEDED(h)) return;
	char b[40];
	sprintf_s(b, "L %08lX", (unsigned long)h);
	Tell(b);
	throw Stop{h == HRESULT_FROM_WIN32(ERROR_DISK_FULL) || h == MF_E_INSUFFICIENT_BUFFER ? (h == MF_E_INSUFFICIENT_BUFFER ? code : ED_DISK) : code};
}
// Espera enquanto há live ou gravação; se o app fechou, desiste.
static void Breathe()
{
	HANDLE w[] = {dad, goEv};
	if (WaitForMultipleObjects(2, w, FALSE, INFINITE) == WAIT_OBJECT_0) throw Stop{ED_FAIL};
}
struct Part { T a, b, out; }; // trecho que fica, e onde ele começa no vídeo novo

static ComPtr<IMFSourceReader> Open(const std::wstring &f, IMFDXGIDeviceManager *gpu)
{
	ComPtr<IMFAttributes> a;
	Ok(MFCreateAttributes(&a, 3));
	if (gpu) {
		a->SetUnknown(MF_SOURCE_READER_D3D_MANAGER, gpu);
		a->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
	}
	a->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE);
	ComPtr<IMFSourceReader> r;
	Ok(MFCreateSourceReaderFromURL(f.c_str(), a.Get(), &r), ED_FORMAT);
	return r;
}
static std::vector<DWORD> Streams(IMFSourceReader *r, const GUID &want)
{
	std::vector<DWORD> v;
	ComPtr<IMFMediaType> t;
	for (DWORD i = 0; SUCCEEDED(r->GetNativeMediaType(i, 0, &t)); i++) {
		GUID g{};
		t->GetMajorType(&g);
		if (g == want) v.push_back(i);
	}
	return v;
}
static void OnlyPcm(IMFSourceReader *r, DWORD s)
{
	r->SetStreamSelection((DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE);
	r->SetStreamSelection(s, TRUE);
	ComPtr<IMFMediaType> t;
	Ok(MFCreateMediaType(&t));
	t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
	t->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
	t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
	t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, RATE);
	t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
	t->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
	t->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, RATE * 4);
	t->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
	Ok(r->SetCurrentMediaType(s, nullptr, t.Get()), ED_FORMAT);
}
static void Seek(IMFSourceReader *r, T at)
{
	PROPVARIANT p;
	PropVariantInit(&p);
	p.vt = VT_I8;
	p.hVal.QuadPart = std::max<T>(0, at);
	Ok(r->SetCurrentPosition(GUID_NULL, p));
}
// Volume de cada 20 ms, em dB.
static std::vector<float> Loud(const std::wstring &f, DWORD s, T dur, double from, double size)
{
	auto r = Open(f, nullptr);
	OnlyPcm(r.Get(), s);
	std::vector<double> sum((size_t)(dur / STEP) + 2);
	std::vector<int> cnt(sum.size());
	for (;;) {
		Breathe();
		DWORD fl = 0;
		T t = 0;
		ComPtr<IMFSample> q;
		Ok(r->ReadSample(s, 0, nullptr, &fl, &t, &q), ED_FORMAT);
		if (q) {
			ComPtr<IMFMediaBuffer> b;
			Ok(q->ConvertToContiguousBuffer(&b));
			BYTE *d;
			DWORD n;
			Ok(b->Lock(&d, nullptr, &n));
			const short *v = (const short *)d;
			for (DWORD i = 0; i < n / 4; i++) {
				size_t k = (size_t)(std::max<T>(0, t + (T)i * SEC / RATE) / STEP);
				if (k >= sum.size()) break;
				double l = v[i * 2] / 32768., g = v[i * 2 + 1] / 32768.;
				sum[k] += std::max(l * l, g * g);
				cnt[k]++;
			}
			b->Unlock();
			Percent(from + size * t / dur);
		}
		if (fl & MF_SOURCE_READERF_ENDOFSTREAM) break;
	}
	std::vector<float> o(sum.size(), -100.f);
	for (size_t i = 0; i < o.size(); i++) if (cnt[i]) o[i] = (float)std::max(-100., 10 * log10(sum[i] / cnt[i] + 1e-12));
	return o;
}
static float At(std::vector<float> v, double p)
{
	std::sort(v.begin(), v.end());
	return v.empty() ? -100.f : v[(size_t)((v.size() - 1) * p)];
}
// Decide o que fica. Vazio: não há nada para ouvir no vídeo inteiro.
static std::vector<Part> Plan(const std::vector<float> &v, bool voice, T gap, T dur, T frame)
{
	float limit = -50;
	if (voice) {
		// A linha entre voz e ruído segue a gravação: microfone baixo e quarto barulhento também funcionam.
		std::vector<float> w;
		for (float x : v) if (x > -75) w.push_back(x);
		if (w.empty()) return {};
		float top = At(w, .95), low = At(v, .1);
		limit = std::clamp(std::max(low + 8, top - 28), -55.f, -28.f);
		if (limit > top - 8) limit = top - 8;
	}
	const T before = SEC / 4, after = SEC * 2 / 5;
	std::vector<Part> p;
	for (size_t i = 0; i < v.size();) {
		if (v[i] <= limit) { i++; continue; }
		size_t e = i, miss = 0, loud = 0;
		for (size_t k = i; k < v.size() && miss < 6; k++) if (v[k] > limit) { e = k; miss = 0; loud++; } else miss++;
		// Um clique de mouse não é fala.
		if (loud >= (voice ? 5u : 1u)) {
			T a = std::max<T>(0, (T)i * STEP - before), b = std::min<T>(dur, (T)(e + 1) * STEP + after);
			if (!p.empty() && a - p.back().b < gap - before - after) p.back().b = std::max(b, p.back().b);
			else p.push_back({a, b, 0});
		}
		i = e + 1;
	}
	if (p.empty()) return p;
	// Encaixa nos quadros, para o vídeo novo sair com ritmo certo e som junto.
	T out = 0;
	std::vector<Part> q;
	for (auto &x : p) {
		T a = (x.a + frame / 2) / frame, b = (x.b + frame / 2) / frame;
		a *= frame; b *= frame;
		if (b <= a) continue;
		if (!q.empty() && a <= q.back().b) { out += b - q.back().b; q.back().b = b; continue; }
		q.push_back({a, b, out});
		out += b - a;
	}
	return q;
}
static void Copy(IMFMediaType *from, IMFMediaType *to, const GUID &k) { UINT32 v; if (SUCCEEDED(from->GetUINT32(k, &v))) to->SetUINT32(k, v); }

static void Render(const std::wstring &in, const std::wstring &out, DWORD vs, DWORD as, const std::vector<Part> &p, T dur, UINT num, UINT den, bool hard)
{
	ComPtr<IMFDXGIDeviceManager> gpu;
	if (hard) {
		ComPtr<ID3D11Device> dev;
		UINT tok;
		if (SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_VIDEO_SUPPORT | D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &dev, nullptr, nullptr))) {
			ComPtr<ID3D11Multithread> mt;
			if (SUCCEEDED(dev.As(&mt))) mt->SetMultithreadProtected(TRUE);
			if (SUCCEEDED(MFCreateDXGIDeviceManager(&tok, &gpu))) gpu->ResetDevice(dev.Get(), tok);
		}
	}
	auto rv = Open(in, gpu.Get()), ra = Open(in, nullptr);
	rv->SetStreamSelection((DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE);
	rv->SetStreamSelection(vs, TRUE);
	ComPtr<IMFMediaType> nat, t, vin, ain, vout, aout;
	Ok(rv->GetNativeMediaType(vs, 0, &nat));
	UINT32 W = 0, H = 0, bits = 0;
	MFGetAttributeSize(nat.Get(), MF_MT_FRAME_SIZE, &W, &H);
	// O arquivo pode guardar 2176 linhas e mandar mostrar só 2160.
	const UINT32 fullW = W, fullH = H;
	MFVideoArea see{};
	if (SUCCEEDED(nat->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE, (UINT8 *)&see, sizeof see, nullptr)) && see.Area.cx > 0 && see.Area.cy > 0 && (UINT32)see.Area.cx <= W && (UINT32)see.Area.cy <= H)
		W = see.Area.cx, H = see.Area.cy;
	see = {};
	see.Area = {(LONG)W, (LONG)H};
	GUID kind{};
	nat->GetGUID(MF_MT_SUBTYPE, &kind);
	nat->GetUINT32(MF_MT_AVG_BITRATE, &bits);
	if (bits < 100000) {
		WIN32_FILE_ATTRIBUTE_DATA fa{};
		GetFileAttributesExW(in.c_str(), GetFileExInfoStandard, &fa);
		bits = (UINT32)std::min(4e9, ((double)fa.nFileSizeHigh * 4294967296. + fa.nFileSizeLow) * 8 / ((double)dur / SEC));
	}
	// HEVC e AV1 rendem mais por bit; no H.264 precisa de um pouco mais para ficar igual.
	double k = kind == MFVideoFormat_H264 ? 1.15 : 1.6;
	bits = (UINT32)std::clamp(bits * k, 4e6, 2e8);
	Ok(MFCreateMediaType(&t));
	t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
	MFSetAttributeSize(t.Get(), MF_MT_FRAME_SIZE, fullW, fullH);
	Ok(rv->SetCurrentMediaType(vs, nullptr, t.Get()), ED_FORMAT);
	Ok(rv->GetCurrentMediaType(vs, &vin));
	if (fullW != W || fullH != H) for (const GUID &g : {MF_MT_MINIMUM_DISPLAY_APERTURE, MF_MT_GEOMETRIC_APERTURE}) vin->SetBlob(g, (UINT8 *)&see, sizeof see);
	OnlyPcm(ra.Get(), as);
	Ok(ra->GetCurrentMediaType(as, &ain));

	ComPtr<IMFAttributes> a;
	Ok(MFCreateAttributes(&a, 3));
	a->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, hard);
	a->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_MPEG4);
	if (gpu) a->SetUnknown(MF_SINK_WRITER_D3D_MANAGER, gpu.Get());
	ComPtr<IMFSinkWriter> w;
	Ok(MFCreateSinkWriterFromURL(out.c_str(), nullptr, a.Get(), &w), ED_DISK);
	DWORD wv, wa;
	Ok(MFCreateMediaType(&vout));
	vout->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
	vout->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
	vout->SetUINT32(MF_MT_AVG_BITRATE, bits);
	vout->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
	vout->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High);
	MFSetAttributeSize(vout.Get(), MF_MT_FRAME_SIZE, W, H);
	MFSetAttributeRatio(vout.Get(), MF_MT_FRAME_RATE, num, den);
	MFSetAttributeRatio(vout.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
	MFSetAttributeRatio(vin.Get(), MF_MT_FRAME_RATE, num, den);
	for (const GUID &g : {MF_MT_VIDEO_PRIMARIES, MF_MT_TRANSFER_FUNCTION, MF_MT_YUV_MATRIX, MF_MT_VIDEO_NOMINAL_RANGE}) Copy(vin.Get(), vout.Get(), g);
	Ok(w->AddStream(vout.Get(), &wv));
	ComPtr<IMFAttributes> e;
	Ok(MFCreateAttributes(&e, 3));
	e->SetUINT32(CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_UnconstrainedVBR);
	e->SetUINT32(CODECAPI_AVEncCommonMeanBitRate, bits);
	e->SetUINT32(CODECAPI_AVEncMPVGOPSize, 2 * num / den);
	if (FAILED(w->SetInputMediaType(wv, vin.Get(), e.Get()))) Ok(w->SetInputMediaType(wv, vin.Get(), nullptr));
	Ok(MFCreateMediaType(&aout));
	aout->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
	aout->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC);
	aout->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
	aout->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, RATE);
	aout->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
	aout->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 24000);
	Ok(w->AddStream(aout.Get(), &wa));
	Ok(w->SetInputMediaType(wa, ain.Get(), nullptr));
	Ok(w->BeginWriting());

	const T frame = SEC * den / num, total = p.back().out + p.back().b - p.back().a;
	size_t iv = 0, ia = 0;
	T nowV = 0, nowA = 0;            // até onde cada fluxo já foi, no vídeo novo
	T count = -1;                    // amostra de som em que o leitor está
	bool endV = false, endA = false;
	if (p[0].a > 5 * SEC) { Seek(rv.Get(), p[0].a); Seek(ra.Get(), p[0].a - SEC); }
	auto smp = [](T x) { return (x * RATE + SEC / 2) / SEC; };
	while (!endV || !endA) {
		Breathe();
		DWORD fl = 0;
		T at = 0;
		ComPtr<IMFSample> q;
		if (!endV && (endA || nowV <= nowA)) {
			Ok(rv->ReadSample(vs, 0, nullptr, &fl, &at, &q));
			if (fl & MF_SOURCE_READERF_ENDOFSTREAM) endV = true;
			if (fl & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) {
				// Detalhes da cor podem chegar só no primeiro quadro; outro tamanho no meio do arquivo não dá para juntar.
				ComPtr<IMFMediaType> c;
				UINT32 cw = 0, ch = 0;
				Ok(rv->GetCurrentMediaType(vs, &c));
				MFGetAttributeSize(c.Get(), MF_MT_FRAME_SIZE, &cw, &ch);
				if ((cw != W || ch != H) && cw >= W && ch >= H && cw - W < 64 && ch - H < 64) {
					// O decodificador arredonda para blocos (1088 linhas em vez de 1080): a parte útil é a do vídeo original.
					c->SetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE, (UINT8 *)&see, sizeof see);
					c->SetBlob(MF_MT_GEOMETRIC_APERTURE, (UINT8 *)&see, sizeof see);
					MFSetAttributeRatio(c.Get(), MF_MT_FRAME_RATE, num, den);
					HRESULT h = w->SetInputMediaType(wv, c.Get(), nullptr);
					Tell("L tamanho " + std::to_string(cw) + "x" + std::to_string(ch) + " aceito " + std::to_string(h));
					Ok(h, ED_FORMAT);
				} else if (cw != W || ch != H) { Tell("L tamanho " + std::to_string(cw) + "x" + std::to_string(ch)); throw Stop{ED_FORMAT}; }
			}
			if (!q) continue;
			while (iv < p.size() && at >= p[iv].b - frame / 2) {
				if (++iv < p.size() && p[iv].a - at > 5 * SEC) { Seek(rv.Get(), p[iv].a); q.Reset(); break; }
			}
			if (iv >= p.size()) { endV = true; continue; }
			if (!q) continue;
			if (at < p[iv].a - frame / 2) continue;
			nowV = p[iv].out + (at - p[iv].a + frame / 2) / frame * frame;
			q->SetSampleTime(nowV);
			q->SetSampleDuration(frame);
			Ok(w->WriteSample(wv, q.Get()));
			Percent(.1 + .9 * nowV / total);
		} else {
			Ok(ra->ReadSample(as, 0, nullptr, &fl, &at, &q));
			if (fl & MF_SOURCE_READERF_ENDOFSTREAM) endA = true;
			if (!q) continue;
			ComPtr<IMFMediaBuffer> b;
			Ok(q->ConvertToContiguousBuffer(&b));
			BYTE *d;
			DWORD n;
			Ok(b->Lock(&d, nullptr, &n));
			const T len = n / 4;
			T s0 = smp(at);
			// Arredondamento do relógio não pode virar buraco de uma amostra no som.
			if (count >= 0 && std::abs(s0 - count) < 480) s0 = count;
			count = s0 + len;
			bool jump = false;
			while (ia < p.size()) {
				const T a0 = smp(p[ia].a), a1 = smp(p[ia].b), x = std::max(s0, a0), y = std::min(s0 + len, a1);
				if (y > x) {
					ComPtr<IMFSample> o;
					ComPtr<IMFMediaBuffer> m;
					Ok(MFCreateSample(&o));
					Ok(MFCreateMemoryBuffer((DWORD)(y - x) * 4, &m));
					BYTE *to;
					Ok(m->Lock(&to, nullptr, nullptr));
					const short *src = (const short *)d + (x - s0) * 2;
					short *dst = (short *)to;
					// Sobe e desce em 5 ms na emenda, senão estala.
					for (T i = 0; i < y - x; i++) {
						float g = std::min(1.f, std::min(ia ? (x + i - a0 + 1) / 240.f : 1.f, (a1 - x - i) / 240.f));
						dst[i * 2] = (short)(src[i * 2] * g);
						dst[i * 2 + 1] = (short)(src[i * 2 + 1] * g);
					}
					m->Unlock();
					m->SetCurrentLength((DWORD)(y - x) * 4);
					o->AddBuffer(m.Get());
					T pos = smp(p[ia].out) + x - a0;
					nowA = pos * SEC / RATE;
					o->SetSampleTime(nowA);
					o->SetSampleDuration((y - x) * SEC / RATE);
					HRESULT h = w->WriteSample(wa, o.Get());
					if (FAILED(h)) { b->Unlock(); Ok(h); }
					nowA += (y - x) * SEC / RATE;
				}
				if (s0 + len < a1) break;
				if (++ia < p.size() && smp(p[ia].a) - s0 - len > 5 * RATE) { jump = true; break; }
			}
			b->Unlock();
			if (ia >= p.size()) endA = true;
			else if (jump) { Seek(ra.Get(), p[ia].a - SEC); count = -1; }
		}
	}
	Ok(w->Finalize());
}
// Quadros por segundo de verdade, pela hora dos primeiros quadros: o MKV não diz esse número.
static double Rhythm(IMFSourceReader *r, DWORD s)
{
	r->SetStreamSelection((DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE);
	r->SetStreamSelection(s, TRUE);
	std::vector<T> at;
	for (int i = 0; i < 260 && at.size() < 240; i++) {
		DWORD fl = 0;
		T t = 0;
		ComPtr<IMFSample> q;
		if (FAILED(r->ReadSample(s, 0, nullptr, &fl, &t, &q)) || fl & MF_SOURCE_READERF_ENDOFSTREAM) break;
		if (q) at.push_back(t);
	}
	if (at.size() < 10) return 0;
	std::sort(at.begin(), at.end());
	at.resize(at.size() - 4); // os últimos podem estar fora de ordem
	std::vector<T> d;
	for (size_t i = 1; i < at.size(); i++) d.push_back(at[i] - at[i - 1]);
	std::nth_element(d.begin(), d.begin() + d.size() / 2, d.end());
	const double mid = (double)d[d.size() / 2], mean = (double)(at.back() - at[0]) / (at.size() - 1);
	const double one = std::fabs(mean / mid - 1) < .1 ? mean : mid; // quadro perdido no meio não conta
	return one > 0 ? SEC / one : 0;
}
static int Edit(const std::wstring &in, const std::wstring &out, int mode, T gap)
{
	try {
		T dur = 0;
		UINT num = 60, den = 1;
		std::vector<DWORD> vs, as;
		{
			auto r = Open(in, nullptr);
			vs = Streams(r.Get(), MFMediaType_Video);
			as = Streams(r.Get(), MFMediaType_Audio);
			PROPVARIANT v;
			PropVariantInit(&v);
			if (SUCCEEDED(r->GetPresentationAttribute((DWORD)MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &v))) dur = (T)v.uhVal.QuadPart;
			if (vs.empty() || dur <= 0) return ED_FORMAT;
			if (as.empty()) return ED_MUTE;
			ComPtr<IMFMediaType> t;
			r->GetNativeMediaType(vs[0], 0, &t);
			if (FAILED(MFGetAttributeRatio(t.Get(), MF_MT_FRAME_RATE, &num, &den)) || !num || !den) { num = 60; den = 1; }
			// O arquivo pode dizer 59,9 por arredondamento.
			double fps = (double)num / den;
			if (double real = Rhythm(r.Get(), vs[0])) fps = real;
			num = (UINT)std::lround(fps * 1000);
			den = 1000;
			double best = .004;
			for (UINT f : {24, 25, 30, 48, 50, 60, 120, 144, 240}) for (UINT d : {1000, 1001}) {
				double off = std::fabs(fps / (f * 1000. / d) - 1);
				if (off < best) { best = off; num = d == 1000 ? f : f * 1000; den = d == 1000 ? 1 : d; }
			}
		}
		std::vector<Part> p;
		const T frame = SEC * den / num;
		// A segunda faixa das nossas gravações é só o microfone. Sem fala nela, vale o som inteiro.
		if (!mode && as.size() > 1) p = Plan(Loud(in, as[1], dur, 0, .05), true, gap, dur, frame);
		if (p.empty()) p = Plan(Loud(in, as[0], dur, .05, .05), !mode, gap, dur, frame);
		if (p.empty()) return ED_MUTE;
		T kept = p.back().out + p.back().b - p.back().a;
		if (dur - kept < SEC) return ED_NONE;
		Tell("L " + std::to_string(p.size()) + " trechos");
		try {
			Render(in, out, vs[0], as[0], p, dur, num, den, true);
		} catch (Stop &e) {
			if (e.code != ED_FAIL || WaitForSingleObject(dad, 0) == WAIT_OBJECT_0) throw;
			// A placa de vídeo recusou: de novo, só pelo processador.
			Tell("L processador");
			DeleteFileW(out.c_str());
			Render(in, out, vs[0], as[0], p, dur, num, den, false);
		}
		Tell("R " + std::to_string(dur / SEC) + " " + std::to_string(kept / SEC));
		return ED_OK;
	} catch (Stop &e) {
		return e.code;
	}
}
bool EditMain(int &code)
{
	int n = 0;
	LPWSTR *v = CommandLineToArgvW(GetCommandLineW(), &n);
	bool mine = v && n == 8 && !wcscmp(v[1], L"/editar");
	if (mine) {
		dad = OpenProcess(SYNCHRONIZE, FALSE, _wtoi(v[2]));
		goEv = OpenEventW(SYNCHRONIZE, FALSE, v[3]);
		code = ED_FAIL;
		if (dad && goEv) {
			CoInitializeEx(nullptr, COINIT_MULTITHREADED);
			MFStartup(MF_VERSION);
			code = Edit(v[4], v[5], _wtoi(v[6]), (T)_wtoi(v[7]) * SEC / 1000);
			if (code != ED_OK) DeleteFileW(v[5]);
			// Sai direto: o que faltar soltar, o Windows solta.
			TerminateProcess(GetCurrentProcess(), code);
		}
	}
	LocalFree(v);
	return mine;
}

// ---------- no app: uma fila, um vídeo por vez ----------
#include <deque>
#include <mutex>
struct Job { std::wstring in, out; int mode, ms; };
static std::mutex mx;
static std::deque<Job> jobs;
static HANDLE evt, child;
static std::wstring evName;
static bool working, stopAll;
static int pct;
static EditDone say;
static bool idle = true;
static const wchar_t *PART = L".parte.mp4"; // o vídeo enquanto ainda não ficou pronto

int EditPercent() { std::lock_guard<std::mutex> g(mx); return working ? pct : -1; }
int EditLeft() { std::lock_guard<std::mutex> g(mx); return (int)jobs.size(); }
bool EditWaiting() { return !idle; }
void EditPause(bool on)
{
	if (idle != on) return;
	idle = !on;
	if (evt) on ? ResetEvent(evt) : SetEvent(evt);
}
void EditCancel()
{
	std::lock_guard<std::mutex> g(mx);
	jobs.clear();
	stopAll = true;
	if (child) TerminateProcess(child, ED_CANCEL);
}
static void Run()
{
	for (;;) {
		Job j;
		{
			std::lock_guard<std::mutex> g(mx);
			if (jobs.empty()) { working = false; return; }
			j = jobs.front();
			jobs.pop_front();
			pct = 0;
			stopAll = false;
		}
		wchar_t me[MAX_PATH];
		GetModuleFileNameW(nullptr, me, MAX_PATH);
		std::wstring part = j.out + PART;
		std::wstring cmd = L"\"" + std::wstring(me) + L"\" /editar " + std::to_wstring(GetCurrentProcessId()) + L" " + evName + L" \"" + j.in + L"\" \"" + part + L"\" " + std::to_wstring(j.mode) + L" " + std::to_wstring(j.ms);
		SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
		HANDLE rd = nullptr, wr = nullptr;
		CreatePipe(&rd, &wr, &sa, 0);
		SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
		// Só esta ponta passa para o outro processo; o resto do app não pode ir junto.
		STARTUPINFOEXW si{};
		si.StartupInfo.cb = sizeof si;
		si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
		si.StartupInfo.hStdOutput = wr;
		SIZE_T sz = 0;
		InitializeProcThreadAttributeList(nullptr, 1, 0, &sz);
		std::vector<BYTE> mem(sz);
		si.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)mem.data();
		InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &sz);
		UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, &wr, sizeof wr, nullptr, nullptr);
		PROCESS_INFORMATION pi{};
		bool ok = CreateProcessW(me, cmd.data(), nullptr, nullptr, TRUE, BELOW_NORMAL_PRIORITY_CLASS | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &si.StartupInfo, &pi);
		DeleteProcThreadAttributeList(si.lpAttributeList);
		CloseHandle(wr);
		DWORD code = ED_FAIL;
		int was = 0, now = 0;
		std::string log;
		if (ok) {
			{ std::lock_guard<std::mutex> g(mx); child = pi.hProcess; if (stopAll) TerminateProcess(child, ED_CANCEL); }
			std::string line;
			char b[256];
			for (DWORD n; ReadFile(rd, b, sizeof b, &n, nullptr) && n;)
				for (DWORD i = 0; i < n; i++) {
					if (b[i] != '\n') { line += b[i]; continue; }
					if (line[0] == 'P') { std::lock_guard<std::mutex> g(mx); pct = atoi(line.c_str() + 2); }
					else if (line[0] == 'R') sscanf_s(line.c_str(), "R %d %d", &was, &now);
					else log += line.substr(std::min<size_t>(2, line.size())) + "; ";
					line.clear();
				}
			WaitForSingleObject(pi.hProcess, INFINITE);
			GetExitCodeProcess(pi.hProcess, &code);
			{ std::lock_guard<std::mutex> g(mx); child = nullptr; }
			CloseHandle(pi.hThread);
			CloseHandle(pi.hProcess);
		}
		CloseHandle(rd);
		if (code == ED_OK && !MoveFileExW(part.c_str(), j.out.c_str(), 0)) code = ED_FAIL;
		if (code != ED_OK) DeleteFileW(part.c_str());
		say(new EditResult{(int)code, j.in, j.out, was, now, log});
	}
}
void EditAdd(const std::wstring &file, int mode, int ms, EditDone done)
{
	size_t dot = file.rfind(L'.');
	std::wstring base = file.substr(0, dot) + L" editado", out = base + L".mp4";
	std::lock_guard<std::mutex> g(mx);
	auto there = [](const std::wstring &f) { return GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES; };
	auto taken = [&] { for (auto &j : jobs) if (j.out == out) return true; return there(out) || there(out + PART); }; // nenhum arquivo que já existe é coberto nem apagado
	for (int i = 2; taken(); i++) out = base + L" " + std::to_wstring(i) + L".mp4";
	say = done;
	if (!evt) {
		evName = L"Local\\FywEdita" + std::to_wstring(GetCurrentProcessId());
		evt = CreateEventW(nullptr, TRUE, idle, evName.c_str());
	}
	jobs.push_back({file, out, mode, ms});
	if (working) return;
	working = true;
	pct = 0;
	std::thread(Run).detach();
}
