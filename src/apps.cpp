// O som de cada programa, separado sozinho. Quem estiver tocando ganha a sua faixa no painel Som.
// O Windows entrega o som de um programa só (process loopback, Windows 10 2004 em diante). Se isso falhar, volta o som do PC inteiro.
#include "engine.h"
#include <algorithm>
#include <string>
#include <vector>
#include <obs.h>
#include <util/platform.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <audioclientactivationparams.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <tlhelp32.h>
#include <atomic>
#include <cmath>
#include <map>
#include <mutex>
#include <set>
#include <thread>
// O som do próprio app não entra na lista. O nome antigo continua valendo para quem ainda tem o programa velho aberto.
static bool Mine(const std::wstring &exe)
{
	static const std::wstring me = [] {
		wchar_t p[MAX_PATH] = L"";
		GetModuleFileNameW(nullptr, p, MAX_PATH);
		std::wstring n = wcsrchr(p, L'\\') ? wcsrchr(p, L'\\') + 1 : p;
		for (auto &c : n) c = towlower(c);
		return n;
	}();
	return exe == me || exe == L"belerostream.exe" || exe == L"fywstudio.exe";
}
#pragma comment(lib, "mmdevapi.lib")
#pragma comment(lib, "version.lib")

// ---------- captura de um programa ----------
struct Cap {
	obs_source_t *src = nullptr;
	DWORD pid = 0;
	HANDLE stop = nullptr;
	std::thread th;
	std::atomic<float> peak{0};
	std::atomic<int> state{0}; // 1 captando, -1 falhou
};
struct Done : IActivateAudioInterfaceCompletionHandler, IAgileObject {
	std::atomic<ULONG> n{1};
	HANDLE ev = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	~Done() { CloseHandle(ev); }
	ULONG STDMETHODCALLTYPE AddRef() override { return ++n; }
	ULONG STDMETHODCALLTYPE Release() override { ULONG r = --n; if (!r) delete this; return r; }
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i, void **p) override
	{
		if (i == __uuidof(IAgileObject)) *p = static_cast<IAgileObject *>(this);
		else if (i == __uuidof(IUnknown) || i == __uuidof(IActivateAudioInterfaceCompletionHandler)) *p = static_cast<IActivateAudioInterfaceCompletionHandler *>(this);
		else { *p = nullptr; return E_NOINTERFACE; }
		AddRef();
		return S_OK;
	}
	HRESULT STDMETHODCALLTYPE ActivateCompleted(IActivateAudioInterfaceAsyncOperation *) override { SetEvent(ev); return S_OK; }
};
static IAudioClient *Open(DWORD pid, HANDLE stop)
{
	AUDIOCLIENT_ACTIVATION_PARAMS a{};
	a.ActivationType = AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
	a.ProcessLoopbackParams.TargetProcessId = pid;
	a.ProcessLoopbackParams.ProcessLoopbackMode = PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;
	PROPVARIANT v{};
	v.vt = VT_BLOB;
	v.blob.cbSize = sizeof a;
	v.blob.pBlobData = (BYTE *)&a;
	Done *d = new Done;
	IActivateAudioInterfaceAsyncOperation *op = nullptr;
	IAudioClient *c = nullptr;
	if (SUCCEEDED(ActivateAudioInterfaceAsync(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK, __uuidof(IAudioClient), &v, d, &op))) {
		HANDLE w[] = {d->ev, stop};
		HRESULT r = E_FAIL;
		IUnknown *u = nullptr;
		if (WaitForMultipleObjects(2, w, FALSE, 4000) == WAIT_OBJECT_0 && SUCCEEDED(op->GetActivateResult(&r, &u)) && SUCCEEDED(r) && u) u->QueryInterface(IID_PPV_ARGS(&c));
		if (u) u->Release();
	}
	if (op) op->Release();
	d->Release();
	return c;
}
static void Listen(Cap *c)
{
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	WAVEFORMATEX f{WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 48000 * 8, 8, 32, 0};
	HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	IAudioClient *a = Open(c->pid, c->stop);
	IAudioCaptureClient *q = nullptr;
	if (a && SUCCEEDED(a->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 200000, 0, &f, nullptr)) && SUCCEEDED(a->SetEventHandle(ev)) &&
	    SUCCEEDED(a->GetService(IID_PPV_ARGS(&q))) && SUCCEEDED(a->Start())) {
		c->state = 1;
		HANDLE w[] = {c->stop, ev};
		bool dead = false;
		while (!dead) {
			DWORD r = WaitForMultipleObjects(2, w, FALSE, 200);
			if (r == WAIT_OBJECT_0) break;
			if (r == WAIT_TIMEOUT) c->peak = 0;
			UINT32 n = 0;
			for (;;) {
				BYTE *b;
				DWORD fl;
				UINT64 pos, qpc;
				HRESULT h = q->GetNextPacketSize(&n);
				if (FAILED(h)) { dead = true; break; }
				if (!n || q->GetBuffer(&b, &n, &fl, &pos, &qpc) != S_OK) break;
				float top = 0;
				const float *s = (const float *)b;
				if (!(fl & AUDCLNT_BUFFERFLAGS_SILENT)) for (UINT32 i = 0; i < n * 2; i++) top = std::max(top, fabsf(s[i]));
				c->peak = std::max(top, c->peak * .9f);
				static const std::vector<float> zero(48000 * 2);
				obs_source_audio o{};
				o.data[0] = fl & AUDCLNT_BUFFERFLAGS_SILENT ? (const uint8_t *)zero.data() : b;
				o.frames = std::min<UINT32>(n, 48000);
				o.speakers = SPEAKERS_STEREO;
				o.format = AUDIO_FORMAT_FLOAT;
				o.samples_per_sec = 48000;
				o.timestamp = fl & AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR ? os_gettime_ns() : qpc * 100;
				obs_source_output_audio(c->src, &o);
				q->ReleaseBuffer(n);
			}
		}
		a->Stop();
		if (dead) c->state = -1;
	} else if (WaitForSingleObject(c->stop, 0) != WAIT_OBJECT_0) c->state = -1;
	c->peak = 0;
	if (q) q->Release();
	if (a) a->Release();
	CloseHandle(ev);
	CoUninitialize();
}
static thread_local Cap *lastCap;
static void Reg()
{
	static obs_source_info i{};
	i.id = "fyw_programa";
	i.type = OBS_SOURCE_TYPE_INPUT;
	i.output_flags = OBS_SOURCE_AUDIO | OBS_SOURCE_DO_NOT_DUPLICATE | OBS_SOURCE_CAP_DISABLED;
	i.get_name = [](void *) { return "Som de um programa"; };
	i.create = [](obs_data_t *d, obs_source_t *s) -> void * {
		Cap *c = new Cap;
		c->src = s;
		c->pid = (DWORD)obs_data_get_int(d, "pid");
		c->stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
		c->th = std::thread(Listen, c);
		return lastCap = c;
	};
	i.destroy = [](void *p) {
		Cap *c = (Cap *)p;
		SetEvent(c->stop);
		c->th.join();
		CloseHandle(c->stop);
		delete c;
	};
	obs_register_source(&i);
}

// ---------- quem está tocando ----------
struct Run { obs_source_t *src; Cap *cap; std::wstring exe; int slot; float was = -1; int tries = 0; int mus = -1; };
struct Mix { float mul = 1; bool heard = false, here = false; unsigned long long gone = 0; float level = 0; std::wstring name; int mus = -1; };
static std::mutex mx;
static std::map<DWORD, Run> runs;
static std::map<std::wstring, Mix> mixes; // pelo nome do programa, em minúsculas
static std::set<std::wstring> skip; // programas que a pessoa já adicionou à mão
static std::map<DWORD, int> refused;
static std::string fxSig;
static float allMul = 1;
static std::atomic<float> winLevel{0};
static std::atomic<bool> sep{false}, works{true}, quit{false}, dirtyList{false};
static std::wstring device;
static obs_source_t *deskSrc;
static std::thread watcher;
static const wchar_t *WIN = L"windows";

static std::wstring Low(std::wstring s) { for (auto &c : s) c = towlower(c); return s; }
static ULONGLONG Born(DWORD pid, std::wstring *path = nullptr)
{
	HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
	if (!h) return 0;
	FILETIME a{}, b, c, d;
	GetProcessTimes(h, &a, &b, &c, &d);
	if (path) { wchar_t s[MAX_PATH * 2]; DWORD n = MAX_PATH * 2; if (QueryFullProcessImageNameW(h, 0, s, &n)) *path = s; }
	CloseHandle(h);
	return (ULONGLONG)a.dwHighDateTime << 32 | a.dwLowDateTime;
}
// "Brave Browser" em vez de "brave.exe".
static std::wstring Nice(const std::wstring &path, const std::wstring &exe)
{
	std::wstring o = exe.substr(0, exe.rfind(L'.'));
	if (!o.empty()) o[0] = towupper(o[0]);
	DWORD z, n = path.empty() ? 0 : GetFileVersionInfoSizeW(path.c_str(), &z);
	if (!n) return o;
	std::vector<BYTE> b(n);
	struct { WORD l, c; } *t;
	UINT k;
	if (!GetFileVersionInfoW(path.c_str(), 0, n, b.data()) || !VerQueryValueW(b.data(), L"\\VarFileInfo\\Translation", (void **)&t, &k) || k < 4) return o;
	wchar_t q[80];
	swprintf_s(q, L"\\StringFileInfo\\%04x%04x\\FileDescription", t->l, t->c);
	wchar_t *s;
	if (VerQueryValueW(b.data(), q, (void **)&s, &k) && k > 2 && k < 26 && *s > L' ') o = s;
	return o;
}
struct Ses { DWORD pid; std::wstring exe; IAudioMeterInformation *m; bool sys, own; };
static void Drop(std::vector<Ses> &v) { for (auto &s : v) if (s.m) s.m->Release(); v.clear(); }
static void Scan(IMMDeviceEnumerator *en, const std::wstring &want, std::vector<Ses> &v, std::map<DWORD, DWORD> &up, std::map<DWORD, std::wstring> &nm)
{
	Drop(v);
	nm.clear();
	up.clear();
	HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	PROCESSENTRY32W e{sizeof e};
	for (BOOL k = Process32FirstW(h, &e); k; k = Process32NextW(h, &e)) { up[e.th32ProcessID] = e.th32ParentProcessID; nm[e.th32ProcessID] = Low(e.szExeFile); }
	CloseHandle(h);
	std::set<std::wstring> seen;
	for (int i = 0; i < 2; i++) {
		// A saída escolhida; sem escolha, a padrão e a de chamadas (Discord e outros).
		IMMDevice *d = nullptr;
		if (!want.empty() && want != L"default") { if (i || FAILED(en->GetDevice(want.c_str(), &d))) continue; }
		else if (FAILED(en->GetDefaultAudioEndpoint(eRender, i ? eCommunications : eConsole, &d))) continue;
		LPWSTR id = nullptr;
		IAudioSessionManager2 *m = nullptr;
		IAudioSessionEnumerator *q = nullptr;
		if (SUCCEEDED(d->GetId(&id)) && seen.insert(id).second && SUCCEEDED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, (void **)&m)) && SUCCEEDED(m->GetSessionEnumerator(&q))) {
			int n = 0;
			q->GetCount(&n);
			for (int j = 0; j < n; j++) {
				IAudioSessionControl *a = nullptr;
				IAudioSessionControl2 *b = nullptr;
				if (FAILED(q->GetSession(j, &a))) continue;
				if (SUCCEEDED(a->QueryInterface(IID_PPV_ARGS(&b)))) {
					Ses s{};
					b->GetProcessId(&s.pid);
					s.sys = b->IsSystemSoundsSession() == S_OK;
					s.exe = nm.count(s.pid) ? nm[s.pid] : L"";
					s.own = Mine(s.exe);
					if (s.sys || (s.pid && !s.exe.empty())) { a->QueryInterface(IID_PPV_ARGS(&s.m)); v.push_back(s); }
					b->Release();
				}
				a->Release();
			}
		}
		if (id) CoTaskMemFree(id);
		if (q) q->Release();
		if (m) m->Release();
		d->Release();
	}
}
static bool Shell(const std::wstring &e) { return e == L"explorer.exe" || e == L"shellexperiencehost.exe" || e == L"shellhost.exe" || e == L"sihost.exe" || e == L"systemsettings.exe" || e == L"startmenuexperiencehost.exe"; }
// Captar um programa traz junto os que ele abriu. Então, de uma família, fica só um: ninguém entra duas vezes.
static std::map<DWORD, std::wstring> Choose(std::vector<Ses> &v, const std::map<DWORD, DWORD> &up, const std::map<DWORD, std::wstring> &nm, std::set<DWORD> &loose)
{
	std::map<DWORD, std::wstring> w;
	loose.clear();
	for (auto &s : v) if (!s.sys && !s.own) w[s.pid] = s.exe;
	std::set<DWORD> out, mine;
	for (auto &q : w) {
		DWORD x = q.first;
		ULONGLONG b = Born(x);
		for (int n = 0; n < 12; n++) {
			auto i = up.find(x);
			if (i == up.end() || !i->second || i->second == x) break;
			const DWORD p = i->second;
			const ULONGLONG pb = Born(p);
			if (pb && b && pb > b) break; // o número foi reaproveitado por outro programa
			auto pn = nm.find(p);
			if (pn != nm.end() && Mine(pn->second)) { mine.insert(q.first); break; } // página aberta pelo próprio app: já entra pela cena
			if (w.count(p)) { if (w[p] == q.second) out.insert(q.first); else { out.insert(p); loose.insert(p); } }
			x = p;
			if (pb) b = pb;
		}
	}
	for (DWORD p : out) w.erase(p);
	for (DWORD p : mine) { w.erase(p); for (auto &s : v) if (s.pid == p) s.own = true; }
	return w;
}
// Os filtros do som do PC (e o de abaixar quando você fala) valem para cada programa.
static std::string Sig(obs_source_t *s)
{
	std::string o;
	obs_source_enum_filters(s, [](obs_source_t *, obs_source_t *f, void *p) {
		obs_data_t *d = obs_source_get_settings(f);
		*(std::string *)p += std::string(obs_source_get_id(f)) + (obs_source_enabled(f) ? "+" : "-") + obs_data_get_json(d);
		obs_data_release(d);
	}, &o);
	return o;
}
static void Filters(obs_source_t *s)
{
	std::vector<obs_source_t *> a;
	obs_source_enum_filters(s, [](obs_source_t *, obs_source_t *f, void *p) { ((std::vector<obs_source_t *> *)p)->push_back(obs_source_get_ref(f)); }, &a);
	for (auto *f : a) { obs_source_filter_remove(s, f); obs_source_release(f); }
	obs_source_copy_filters(s, deskSrc);
}
static void Gate(bool open)
{
	static int was = -1;
	if (!deskSrc || was == (int)open) return;
	was = open;
	obs_source_set_audio_mixers(deskSrc, open ? 0xFF & ~6u : 0); // a faixa 2 é só dos microfones; na 3 não entra, porque a música pode estar no meio
}
bool MusicApp(const std::wstring &exe)
{
	static const std::set<std::wstring> all = {L"spotify.exe", L"deezer.exe", L"tidal.exe", L"tidalplayer.exe", L"applemusic.exe", L"itunes.exe", L"amazon music.exe", L"youtube music.exe",
		L"youtube-music.exe", L"qobuz.exe", L"soundcloud.exe", L"foobar2000.exe", L"aimp.exe", L"winamp.exe", L"musicbee.exe", L"cider.exe", L"microsoft.media.player.exe", L"wmplayer.exe"};
	return all.count(exe) != 0;
}
static void Level()
{
	// Volume e mudo de cada um, já com o geral do PC.
	for (auto &r : runs) {
		Mix &m = mixes[r.second.exe];
		const int mus = m.mus < 0 ? MusicApp(r.second.exe) : m.mus;
		if (mus != r.second.mus) { r.second.mus = mus;
#ifdef FYW_MEDIR
			if (r.second.exe == L"spotify.exe" || r.second.exe == L"tomteste.exe") blog(LOG_INFO, "MUSICA %ls %d", r.second.exe.c_str(), mus);
#endif
			obs_source_set_audio_mixers(r.second.src, 0xFF & ~(mus ? 6u : 2u)); }
		float want = m.mul;
		if (want != r.second.was) { r.second.was = want; obs_source_set_volume(r.second.src, want); obs_source_set_muted(r.second.src, want <= 0); }
	}
}
static void Watch()
{
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	IMMDeviceEnumerator *en = nullptr;
	CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en));
	std::vector<Ses> v;
	std::map<DWORD, DWORD> up;
	std::map<DWORD, std::wstring> nm;
	std::set<DWORD> loose;
	bool ever = false;
	ULONGLONG next = 0, sysAt = 0, appAt = 0;
	while (!quit && en) {
		const ULONGLONG now = GetTickCount64();
		if (!sep || !works) {
			std::vector<obs_source_t *> old;
			{
				std::lock_guard<std::mutex> g(mx);
				for (auto &r : runs) { obs_set_output_source(10 + r.second.slot, nullptr); old.push_back(r.second.src); }
				if (!runs.empty()) dirtyList = true;
				runs.clear();
				for (auto &m : mixes) m.second.here = false;
			}
			for (auto *s : old) obs_source_release(s);
			Drop(v);
			winLevel = 0;
			Gate(true);
			next = 0;
			Sleep(60);
			continue;
		}
		if (now >= next) {
			next = now + 300;
			std::wstring dev;
			{ std::lock_guard<std::mutex> g(mx); dev = device; }
			Scan(en, dev, v, up, nm);
			auto want = Choose(v, up, nm, loose);
			const std::string sg = deskSrc ? Sig(deskSrc) : "";
			std::vector<obs_source_t *> old;
			std::set<int> slots;
			std::lock_guard<std::mutex> g(mx);
			for (auto i = want.begin(); i != want.end();) {
				if (refused[i->first] >= 2) { loose.insert(i->first); i = want.erase(i); }
				else if (skip.count(i->second)) i = want.erase(i);
				else ++i;
			}
			if (sg != fxSig) { fxSig = sg; for (auto &r : runs) Filters(r.second.src); }
			for (auto i = runs.begin(); i != runs.end();) {
				const bool bad = i->second.cap->state < 0;
				if (i->second.cap->state > 0) ever = true;
				if (want.count(i->first) && !bad) { slots.insert(i->second.slot); ++i; continue; }
				if (bad && want.count(i->first) && ++refused[i->first] >= 2) {
					blog(LOG_WARNING, "Som separado: o Windows recusou um programa");
					if (!ever) works = false; // nenhum funcionou: volta o som do PC inteiro
				}
				obs_set_output_source(10 + i->second.slot, nullptr);
				old.push_back(i->second.src);
				i = runs.erase(i);
			}
			for (auto &w : want) {
				if (runs.count(w.first) || runs.size() >= 24) continue;
				Run r{};
				while (slots.count(r.slot)) r.slot++;
				slots.insert(r.slot);
				r.exe = Shell(w.second) ? WIN : w.second;
				r.was = -1;
				if (!mixes.count(r.exe)) mixes[r.exe].mul = allMul;
				Mix &m = mixes[r.exe];
				if (m.name.empty()) { std::wstring path; Born(w.first, &path); m.name = Nice(path, w.second); }
				obs_data_t *d = obs_data_create();
				obs_data_set_int(d, "pid", w.first);
				char nm[64];
				sprintf_s(nm, "Programa %lu", w.first);
				r.src = obs_source_create_private("fyw_programa", nm, d);
				obs_data_release(d);
				if (!r.src) continue;
				r.cap = lastCap;
				obs_source_set_audio_mixers(r.src, 0xFF & ~2u);
				Filters(r.src);
				runs[w.first] = r;
				Level();
				obs_set_output_source(10 + r.slot, r.src);
			}
			for (auto &m : mixes) {
				bool here = false;
				for (auto &r : runs) here |= r.second.exe == m.first;
				// Quem fecha o som por um instante continua no painel: sumir e voltar parecia a tela piscando.
				if (here) m.second.gone = 0;
				else if (m.second.here) { if (!m.second.gone) m.second.gone = GetTickCount64(); here = GetTickCount64() - m.second.gone < 60000; }
				if (here != m.second.here) { m.second.here = here; dirtyList = true; }
			}
			for (auto *s : old) obs_source_release(s);
		}
		float sys = 0, apps = 0;
		for (auto &s : v) {
			float p = 0;
			if (s.m) s.m->GetPeakValue(&p);
			if (s.own) continue;
			float &to = s.sys || loose.count(s.pid) ? sys : apps;
			to = std::max(to, p);
		}
		if (sys > .0005f) sysAt = now;
		if (apps > .001f) appAt = now;
		winLevel = sys;
		// O aviso do Windows só sai pela saída inteira do PC: ela abre enquanto ele toca e nenhum programa está tocando.
		Gate(sysAt && now - sysAt < 400 && now - appAt > 250);
		{
			std::lock_guard<std::mutex> g(mx);
			for (auto &m : mixes) m.second.level = 0;
			for (auto &r : runs) {
				Mix &m = mixes[r.second.exe];
				m.level = std::max(m.level, r.second.cap->peak.load());
				if (m.level > .002f && !m.heard) { m.heard = true; dirtyList = true; }
			}
		}
		Sleep(20);
	}
	Drop(v);
	if (en) en->Release();
	CoUninitialize();
}
static float Db(float x) { return x <= .00001f ? -100.f : 20 * log10f(x); }
static float Cube(float v) { return v * v * v; } // a mesma curva dos outros volumes
bool AppsOn() { return sep && works; }
void AppsApply()
{
	std::lock_guard<std::mutex> g(mx);
	const float all = cfg.deskOn ? Cube(cfg.volDesk) : 0;
	device = cfg.deskId;
	allMul = all;
	skip.clear();
	for (auto &t : cfg.items) if (t.type == IT_APPSND) skip.insert(Low(t.data.substr(t.data.rfind(L':') + 1)));
	for (auto &m : mixes) m.second.mul = all;
	mixes[WIN].mul = cfg.winOn ? all * Cube(cfg.winVol) : 0;
	for (auto &a : cfg.apps) mixes[a.exe].mul = a.on ? all * Cube(a.vol) : 0;
	for (auto &m : mixes) m.second.mus = -1;
	for (auto &a : cfg.apps) mixes[a.exe].mus = a.mus;
	Level();
	sep = cfg.sepSnd && !cfg.ultra; // no ultra leve, o som do PC vem inteiro
	for (auto &m : mixes) if (m.second.heard && m.first != WIN) {
		bool has = false;
		for (auto &a : cfg.apps) has |= a.exe == m.first;
		if (!has) dirtyList = true;
	}
}
// Junta à lista os programas que tocaram agora. Devolve true quando o painel precisa mudar.
bool AppsTick()
{
	if (!dirtyList.exchange(false)) return false;
	std::lock_guard<std::mutex> g(mx);
	for (auto &m : mixes) {
		if (m.first == WIN || !m.second.heard) continue;
		bool has = false;
		for (auto &a : cfg.apps) if (a.exe == m.first) { has = true; if (!m.second.name.empty()) a.name = m.second.name; }
		if (!has && cfg.apps.size() < 200) { AppSnd a; a.exe = m.first; a.name = m.second.name; cfg.apps.push_back(a); }
	}
	return true;
}
bool AppHere(const std::wstring &exe) { std::lock_guard<std::mutex> g(mx); auto i = mixes.find(exe); return i != mixes.end() && i->second.here && i->second.heard; }
float AppLevel(const std::wstring &exe)
{
	std::lock_guard<std::mutex> g(mx);
	if (exe.empty()) return cfg.winOn && cfg.deskOn ? Db(std::max(winLevel.load(), mixes[WIN].level) * Cube(cfg.winVol)) : -100;
	auto i = mixes.find(exe);
	return i == mixes.end() ? -100 : Db(i->second.level * i->second.mul);
}
float AppsLevel()
{
	std::lock_guard<std::mutex> g(mx);
	float v = winLevel * mixes[WIN].mul;
	for (auto &m : mixes) v = std::max(v, m.second.level * m.second.mul);
	return Db(v);
}
void AppsStart(obs_source_t *desk)
{
	Reg();
	deskSrc = desk;
	quit = false;
	if (!desk) return;
	watcher = std::thread(Watch);
}
void AppsStop()
{
	quit = true;
	if (watcher.joinable()) watcher.join();
	for (auto &r : runs) { obs_set_output_source(10 + r.second.slot, nullptr); obs_source_release(r.second.src); }
	runs.clear();
	deskSrc = nullptr;
}
