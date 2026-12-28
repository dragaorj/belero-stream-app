// A Simone, assistente de voz: comandos com o reconhecimento do próprio Windows: roda no PC, de graça.
// Só entende as frases da lista abaixo; nada do que é dito é gravado.
#include "engine.h"
#include <util/base.h>
#include <atomic>
#include <sapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <mutex>
#include <thread>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Media.SpeechRecognition.h>

using namespace winrt;
using namespace Windows::Media::SpeechRecognition;

static std::thread th;
static std::recursive_mutex lockV;
static HANDLE evStop;
std::atomic<int> voiceSt{0};

static std::atomic<ULONGLONG> talking{0}; // até quando ela está falando: não obedece à própria voz

// Lê o que está sob o mouse. Uma voz só, no idioma do app: a frase nova corta a anterior.
void ReadSay(const std::wstring &t, const std::wstring &lang)
{
	static ISpVoice *v;
	static std::wstring was;
	if (t.empty() && !v) return;
	if (was != lang || !v) {
		if (v) { v->Release(); v = nullptr; }
		was = lang;
		wchar_t want[16];
		swprintf_s(want, L"%x", (unsigned)LANGIDFROMLCID(LocaleNameToLCID(lang.empty() ? L"pt-BR" : lang.c_str(), 0)));
		if (FAILED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&v)))) { v = nullptr; return; }
		const std::wstring root = L"SOFTWARE\\Microsoft\\Speech_OneCore\\Voices\\Tokens";
		HKEY key;
		std::wstring best;
		if (!RegOpenKeyExW(HKEY_LOCAL_MACHINE, root.c_str(), 0, KEY_READ, &key)) {
			for (DWORD i = 0; best.empty(); i++) {
				wchar_t n[256], l[64] = L"";
				DWORD c = 256, z = sizeof l;
				if (RegEnumKeyExW(key, i, n, &c, nullptr, nullptr, nullptr, nullptr)) break;
				RegGetValueW(key, (std::wstring(n) + L"\\Attributes").c_str(), L"Language", RRF_RT_REG_SZ, nullptr, l, &z);
				if (!_wcsnicmp(l, want, wcslen(want))) best = n;
			}
			RegCloseKey(key);
		}
		ISpObjectToken *k = nullptr;
		if (!best.empty() && SUCCEEDED(CoCreateInstance(CLSID_SpObjectToken, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&k)))) {
			if (SUCCEEDED(k->SetId(nullptr, (L"HKEY_LOCAL_MACHINE\\" + root + L"\\" + best).c_str(), FALSE))) v->SetVoice(k);
			k->Release();
		}
		v->SetRate(2);
	}
#ifdef FYW_MEDIR
	if (const wchar_t *d = _wgetenv(L"FYW_DADOS")) { // no teste, sem som: só anota o que seria lido
		if (FILE *f = _wfopen((std::wstring(d) + L"\\lido.txt").c_str(), L"a, ccs=UTF-8")) { fwprintf(f, L"%ls\n", t.c_str()); fclose(f); }
		return;
	}
#endif
	if (!t.empty()) talking = GetTickCount64() + 600 + t.size() * 75; // a Simone não obedece a esta voz
	v->Speak(t.c_str(), SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_NOT_XML, nullptr);
}
std::wstring voiceLang = L"pt-BR", voiceName = L"Simone";
int voiceWho = 0;
// Fala com a voz da Simone ou, nos idiomas que ela não fala, com uma voz do Windows.
void VoiceSay(const std::wstring &t)
{
	if (t.empty()) return;
	bool hers = false;
	for (auto l : {L"pt", L"en", L"es", L"fr", L"it", L"hi"}) hers |= !voiceLang.compare(0, 2, l);
	if (hers && SimUp()) { std::wstring q = t; for (auto &c : q) if (c < 32) c = L' '; SimSend(L"diz\t" + q); return; }
	talking = GetTickCount64() + 15000;
	std::thread([t, man = voiceWho > 2] {
		CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		ISpVoice *v = nullptr;
		ISpObjectToken *k = nullptr;
		const std::wstring root = L"SOFTWARE\\Microsoft\\Speech_OneCore\\Voices\\Tokens";
		HKEY key;
		std::wstring best;
		int most = -1;
		if (!RegOpenKeyExW(HKEY_LOCAL_MACHINE, root.c_str(), 0, KEY_READ, &key)) {
			for (DWORD i = 0;; i++) {
				wchar_t n[256], l[64] = L"", sex[32] = L"";
				DWORD c = 256, z = sizeof l, zs = sizeof sex;
				if (RegEnumKeyExW(key, i, n, &c, nullptr, nullptr, nullptr, nullptr)) break;
				RegGetValueW(key, (std::wstring(n) + L"\\Attributes").c_str(), L"Language", RRF_RT_REG_SZ, nullptr, l, &z);
				RegGetValueW(key, (std::wstring(n) + L"\\Attributes").c_str(), L"Gender", RRF_RT_REG_SZ, nullptr, sex, &zs);
				// Primeiro a de homem ou de mulher, como a pessoa escolheu; depois, a Maria.
				const int k = (!_wcsicmp(sex, man ? L"Male" : L"Female") ? 2 : 0) + (wcsstr(n, L"Maria") ? 1 : 0);
				if (PRIMARYLANGID(wcstoul(l, nullptr, 16)) == PRIMARYLANGID(LocaleNameToLCID(voiceLang.c_str(), 0)) && k > most) { best = n; most = k; }
			}
			RegCloseKey(key);
		}
		// Sem voz neste idioma, a resposta fica só na tela.
		if (!best.empty() && SUCCEEDED(CoCreateInstance(CLSID_SpObjectToken, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&k))) &&
		    SUCCEEDED(k->SetId(nullptr, (L"HKEY_LOCAL_MACHINE\\" + root + L"\\" + best).c_str(), FALSE)) &&
		    SUCCEEDED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&v))) && SUCCEEDED(v->SetVoice(k))) {
			v->SetRate(1);
#ifdef FYW_MEDIR
			// No teste a fala vai para um arquivo, sem fazer barulho.
			ISpStream *f = nullptr;
			WAVEFORMATEX w{WAVE_FORMAT_PCM, 1, 16000, 32000, 2, 16, 0};
			static const GUID WAV = {0xC31ADBAE, 0x527F, 0x4ff5, {0xA2, 0x30, 0xF6, 0x2B, 0xB6, 0x1F, 0xF7, 0x0C}};
			static std::atomic<int> num{0};
			if (_wgetenv(L"FYW_DADOS") && SUCCEEDED(CoCreateInstance(CLSID_SpStream, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&f)))) {
				f->BindToFile((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\fala" + std::to_wstring(num++) + L".wav").c_str(), SPFM_CREATE_ALWAYS, &WAV, &w, 0);
				v->SetOutput(f, TRUE);
			}
#endif
			v->Speak(t.c_str(), SPF_DEFAULT, nullptr);
#ifdef FYW_MEDIR
			if (f) { f->Close(); f->Release(); }
#endif
		}
		if (v) v->Release();
		if (k) k->Release();
		CoUninitialize();
		talking = GetTickCount64() + 500;
	}).detach();
}

static void Run(HWND h, HANDLE ready, std::wstring *err, std::vector<std::wstring> scenes)
{
	init_apartment();
	const std::wstring who = voiceName;
	try {
		SpeechRecognizer r{Windows::Globalization::Language(L"pt-BR")};
		// Cada frase vale sozinha ou com o nome na frente. As que só existem com o nome são conferidas por quem recebe.
		auto add = [&](std::vector<hstring> v, const wchar_t *tag) {
			for (size_t i = 0, n = v.size(); i < n; i++) v.push_back(hstring(who + L" ") + v[i]);
			r.Constraints().Append(SpeechRecognitionListConstraint(single_threaded_vector(std::move(v)), tag));
		};
		for (auto &f : FRASES) {
			std::vector<hstring> q;
			for (auto t : f.say) if (t) q.push_back(t);
			add(std::move(q), f.id == VOICE_PAUSE ? L"pausa" : f.id == VOICE_BACK ? L"volta" : f.id == VOICE_CLIP ? L"clipe" : std::to_wstring(f.id).c_str());
		}
		r.Constraints().Append(SpeechRecognitionListConstraint(single_threaded_vector(std::vector<hstring>{hstring(who), hstring(L"oi " + who), hstring(L"ei " + who)}), L"nome"));
		// As cenas criadas pela pessoa, pelo nome.
		for (size_t i = 0; i < scenes.size() && i < 60; i++) if (!scenes[i].empty())
			add({hstring(L"cena " + scenes[i]), hstring(L"muda para " + scenes[i]), hstring(L"vai para " + scenes[i])}, std::to_wstring(VOICE_SCENE + (int)i).c_str());
		if (r.CompileConstraintsAsync().get().Status() != SpeechRecognitionResultStatus::Success)
			throw hresult_error(E_FAIL);
		auto s = r.ContinuousRecognitionSession();
		s.AutoStopSilenceTimeout(std::chrono::hours(24));
		s.ResultGenerated([h, who](auto &&, SpeechContinuousRecognitionResultGeneratedEventArgs const &a) {
			auto res = a.Result();
			const auto c = res.Confidence();
			const double raw = res.RawConfidence();
			const hstring t = res.Constraint() ? res.Constraint().Tag() : hstring();
			// No registro fica só qual comando foi e a certeza do Windows, nunca o que foi dito.
			blog(LOG_INFO, "Voz: comando \"%ls\", certeza %d (%.2f)%s", t.c_str(), (int)c, raw, GetTickCount64() < talking ? ", era a voz do app" : "");
			if (GetTickCount64() < talking) return;
			if (!res.Constraint() || c == SpeechRecognitionConfidence::Rejected) { PostMessageW(h, WM_VOICE, VOICE_HUH, 0); return; }
			std::wstring say(res.Text());
			const bool name = FindNLSStringEx(LOCALE_NAME_INVARIANT, FIND_FROMSTART | LINGUISTIC_IGNORECASE | LINGUISTIC_IGNOREDIACRITIC, say.c_str(), -1, who.c_str(), -1, nullptr, nullptr, nullptr, 0) >= 0;
			// Com a certeza baixa do Windows ainda vale: um pouco menos exigente quando a pessoa disse o nome.
			// "Iniciar clipe" e "terminar clipe" soam como conversa comum ("quando terminar..."): sem o nome, só com certeza boa.
			const int id = _wtoi(t.c_str());
			if (c == SpeechRecognitionConfidence::Low && !name && (id == VOICE_MARK || id == VOICE_MARKEND)) { PostMessageW(h, WM_VOICE, VOICE_HUH, 0); return; }
			if (c == SpeechRecognitionConfidence::Low && raw < (name ? .3 : .4)) { PostMessageW(h, WM_VOICE, VOICE_HUH, name); return; }
			PostMessageW(h, WM_VOICE, t == L"pausa" ? VOICE_PAUSE : t == L"volta" ? VOICE_BACK : t == L"clipe" ? VOICE_CLIP : t == L"nome" ? VOICE_WAKE : _wtoi(t.c_str()), name);
		});
		// Se o Windows encerrar a escuta sozinho, ela recomeça.
		HANDLE ended = CreateEventW(nullptr, FALSE, FALSE, nullptr);
		s.Completed([ended, h](auto &&, SpeechContinuousRecognitionCompletedEventArgs const &a) {
			blog(LOG_INFO, "Voz: a escuta parou, motivo %d", (int)a.Status());
			voiceSt = 3;
			PostMessageW(h, WM_VOICE, VOICE_STATE, 0);
			SetEvent(ended);
		});
		r.StateChanged([h](auto &&, SpeechRecognizerStateChangedEventArgs const &a) {
			const auto q = a.State();
			const int v = q == winrt::Windows::Media::SpeechRecognition::SpeechRecognizerState::SoundStarted || q == winrt::Windows::Media::SpeechRecognition::SpeechRecognizerState::SpeechDetected ? 2 : q == winrt::Windows::Media::SpeechRecognition::SpeechRecognizerState::Idle ? voiceSt.load() : 1;
			if (v != voiceSt) { voiceSt = v; PostMessageW(h, WM_VOICE, VOICE_STATE, 0); }
		});
		r.RecognitionQualityDegrading([](auto &&, SpeechRecognitionQualityDegradingEventArgs const &a) { blog(LOG_INFO, "Voz: som difícil de entender, motivo %d", (int)a.Problem()); });
#ifdef FYW_MEDIR
		if (_wgetenv(L"FYW_DADOS")) { SetEvent(ready); WaitForSingleObject(evStop, INFINITE); r.Close(); return; } // no teste as frases são conferidas, mas o microfone não abre
#endif
		s.StartAsync().get();
		voiceSt = 1;
		blog(LOG_INFO, "Voz: ouvindo");
		SetEvent(ready);
		HANDLE w[] = {evStop, ended};
		while (WaitForMultipleObjects(2, w, FALSE, INFINITE) == WAIT_OBJECT_0 + 1) {
			if (WaitForSingleObject(evStop, 1000) == WAIT_OBJECT_0) break;
			try { s.StartAsync().get(); voiceSt = 1; PostMessageW(h, WM_VOICE, VOICE_STATE, 0); } catch (...) { SetEvent(ended); }
		}
		try { s.CancelAsync().get(); } catch (...) {}
		r.Close();
		CloseHandle(ended);
	} catch (hresult_error const &e) {
		voiceSt = 3;
		blog(LOG_WARNING, "Voz: não ligou (%08x)", (unsigned)(int)e.code());
		*err = e.code() == hresult(0x80070005)
			       ? L"O Windows bloqueou o microfone. Libere em Privacidade > Microfone."
			       : L"O Windows não ligou o comando de voz em português.";
		SetEvent(ready);
	}
}

// ---------- A Simone com IA ----------
std::atomic<int> simGet{-1};
std::atomic<bool> simCheck{false};
std::wstring simDir;
static std::mutex simM;
static HANDLE simP[3], simIn[3]; // 0 a assistente, 1 o que baixa, 2 a amostra da voz
static std::atomic<int> simGen[3];
static std::wstring SimExe()
{
	wchar_t p[MAX_PATH];
	GetModuleFileNameW(nullptr, p, MAX_PATH);
	*wcsrchr(p, L'\\') = 0;
	return std::wstring(p) + L"\\simone\\BeleroSimone.exe";
}
static bool There(const std::wstring &p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static std::wstring SimPath()
{
#ifdef FYW_MEDIR
	if (const wchar_t *d = _wgetenv(L"FYW_SIMONE")) return d;
#endif
	return simDir;
}
bool SimHas() { static const bool q = There(SimExe()); return q; }
bool SimReady(bool now)
{
	static ULONGLONG at;
	static bool q;
	if (!now && at && GetTickCount64() - at < 2000) return q;
	at = GetTickCount64();
	const std::wstring d = SimPath() + L"\\";
	return q = There(d + L"silero_vad.onnx") && There(d + L"kokoro-multi-lang-v1_0\\model.onnx") && There(d + L"sherpa-onnx-nemo-parakeet-tdt-0.6b-v3-int8\\encoder.int8.onnx") && There(d + L"Qwen3.5-4B-Q4_K_M.gguf");
}
bool SimFits() { MEMORYSTATUSEX m{sizeof m}; return GlobalMemoryStatusEx(&m) && m.ullTotalPhys > 11ull << 30; }
bool SimUp() { std::lock_guard<std::mutex> g(simM); return simP[0] != nullptr; }
static void SimWrite(int k, const std::wstring &l)
{
	std::string s(WideCharToMultiByte(CP_UTF8, 0, l.data(), (int)l.size(), nullptr, 0, nullptr, nullptr), 0);
	WideCharToMultiByte(CP_UTF8, 0, l.data(), (int)l.size(), &s[0], (int)s.size(), nullptr, nullptr);
	s += '\n';
	std::lock_guard<std::mutex> g(simM);
	DWORD n;
	if (simIn[k]) WriteFile(simIn[k], s.data(), (DWORD)s.size(), &n, nullptr);
}
void SimSend(const std::wstring &l) { SimWrite(0, l); }
static void SimEnd(int k)
{
	simGen[k]++; // as linhas que ainda vierem dela não valem mais
	HANDLE p, i;
	{ std::lock_guard<std::mutex> g(simM); p = simP[k]; i = simIn[k]; simP[k] = simIn[k] = nullptr; }
	if (i) CloseHandle(i); // sem o cano ela sai sozinha
	if (p) { if (WaitForSingleObject(p, 1500) == WAIT_TIMEOUT) TerminateProcess(p, 0); CloseHandle(p); }
}
static bool SimOpen(int k, HWND h, const std::wstring &args)
{
	SimEnd(k);
	SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
	HANDLE ir = nullptr, iw = nullptr, or_ = nullptr, ow = nullptr;
	if (!CreatePipe(&ir, &iw, &sa, 0) || !CreatePipe(&or_, &ow, &sa, 0)) return false;
	SetHandleInformation(iw, HANDLE_FLAG_INHERIT, 0);
	SetHandleInformation(or_, HANDLE_FLAG_INHERIT, 0);
	HANDLE nul = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
	// Ela só recebe estes três canos, nada mais do app.
	HANDLE give[] = {ir, ow, nul};
	SIZE_T z = 0;
	InitializeProcThreadAttributeList(nullptr, 1, 0, &z);
	std::vector<BYTE> mem(z);
	STARTUPINFOEXW si{};
	si.StartupInfo.cb = sizeof si;
	si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
	si.StartupInfo.hStdInput = ir; si.StartupInfo.hStdOutput = ow; si.StartupInfo.hStdError = nul;
	si.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)mem.data();
	InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &z);
	UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, give, sizeof give, nullptr, nullptr);
	std::wstring cmd = L"\"" + SimExe() + L"\" --pasta \"" + SimPath() + L"\"" + args;
	PROCESS_INFORMATION pi{};
	const bool ok = CreateProcessW(SimExe().c_str(), &cmd[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &si.StartupInfo, &pi) != 0;
	DeleteProcThreadAttributeList(si.lpAttributeList);
	CloseHandle(ir); CloseHandle(ow); CloseHandle(nul);
	if (!ok) { CloseHandle(iw); CloseHandle(or_); return false; }
	CloseHandle(pi.hThread);
	{ std::lock_guard<std::mutex> g(simM); simP[k] = pi.hProcess; simIn[k] = iw; }
	const int gen = simGen[k];
	std::thread([=] {
		std::string l;
		char b[2048];
		DWORD n;
		auto tell = [&](const std::string &s) {
			if (gen != simGen[k]) return;
			if (k == 2) { // a amostra: fala e fecha
				if (s != "calou" && s.compare(0, 4, "erro") && s != "fim") return;
				HANDLE p, i;
				{ std::lock_guard<std::mutex> g(simM); if (gen != simGen[k]) return; p = simP[k]; i = simIn[k]; simP[k] = simIn[k] = nullptr; }
				if (i) CloseHandle(i);
				if (p) CloseHandle(p);
				return;
			}
			// No registro fica só qual comando foi, nunca o que foi dito.
			if (!s.compare(0, 4, "faz\t")) blog(LOG_INFO, "Voz: a Simone entendeu o comando %d", atoi(s.c_str() + 4));
			else if (!s.compare(0, 6, "pronta") || !s.compare(0, 4, "erro") || s == "fim") blog(LOG_INFO, "Voz: Simone, %s", s.c_str());
			std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), 0);
			MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size());
			auto *p = new std::wstring(std::move(w));
			if (!PostMessageW(h, WM_SIMONE, k, (LPARAM)p)) delete p;
		};
		while (ReadFile(or_, b, sizeof b, &n, nullptr) && n)
			for (DWORD i = 0; i < n; i++) if (b[i] == '\n') { tell(l); l.clear(); } else l += b[i];
		CloseHandle(or_);
		tell("fim");
	}).detach();
	return true;
}
static std::wstring Who() { return L" --idioma " + voiceLang + L" --nome \"" + voiceName + L"\" --voz " + std::to_wstring(voiceWho); }
void SimTry(const std::wstring &t)
{
	std::wstring a = L" --so-fala", q = t;
#ifdef FYW_MEDIR
	if (const wchar_t *d = _wgetenv(L"FYW_DADOS")) a += L" --teste \"" + std::wstring(d) + L"\"";
#endif
	bool hers = false;
	for (auto l : {L"pt", L"en", L"es", L"fr", L"it", L"hi"}) hers |= !voiceLang.compare(0, 2, l);
	if (!hers) { VoiceSay(t); return; }
	for (auto &c : q) if (c < 32) c = L' ';
	if (SimOpen(2, nullptr, a + Who())) SimWrite(2, L"diz\t" + q);
}
std::wstring SimStart(HWND h, const std::vector<std::wstring> &scenes, const std::wstring &mic)
{
	std::wstring a;
	if (!mic.empty() && mic != L"default" && mic.find(L'"') == std::wstring::npos) a = L" --mic \"" + mic + L"\"";
#ifdef FYW_MEDIR
	if (const wchar_t *d = _wgetenv(L"FYW_DADOS")) a = L" --teste \"" + std::wstring(d) + L"\""; // no teste: sem microfone e sem som
#endif
	a += Who();
	SimEnd(2);
	voiceSt = 4;
	if (!SimOpen(0, h, a)) { voiceSt = 0; return L"A Simone não abriu. Tente de novo."; }
	std::wstring c = L"cenas";
	for (auto &s : scenes) c += L"\t" + s;
	SimSend(c);
	blog(LOG_INFO, "Voz: a Simone com IA está abrindo");
#ifdef FYW_MEDIR
	// Teste: frases com hora marcada, no lugar do microfone. Cada linha: segundos|frase.
	if (const wchar_t *d = _wgetenv(L"FYW_DIZ")) std::thread([f = std::wstring(d)] {
		FILE *q = _wfopen(f.c_str(), L"r, ccs=UTF-8");
		wchar_t b[400];
		const ULONGLONG t0 = GetTickCount64();
		while (q && fgetws(b, 400, q)) {
			wchar_t *p = wcschr(b, L'|');
			if (!p) continue;
			while (GetTickCount64() - t0 < (ULONGLONG)(_wtof(b) * 1000)) Sleep(50);
			std::wstring t = p + 1;
			while (!t.empty() && t.back() < 32) t.pop_back();
			SimSend(L"texto\t" + t);
		}
		if (q) fclose(q);
	}).detach();
#endif
	return L"";
}
void SimGet(HWND h) { simGet = 0; simCheck = false; SHCreateDirectoryExW(nullptr, SimPath().c_str(), nullptr); if (!SimOpen(1, h, L" --baixar")) simGet = -1; }
void SimStop() { SimEnd(0); SimEnd(1); SimEnd(2); simGet = -1; voiceSt = 0; }
void SimDrop()
{
	SimStop();
	std::wstring p = SimPath();
	if (p.size() < 8 || p.find(L"simone") == std::wstring::npos) return; // só a pasta dela
	p.push_back(0);
	SHFILEOPSTRUCTW o{nullptr, FO_DELETE, p.c_str(), nullptr, FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI};
	SHFileOperationW(&o);
}

std::wstring VoiceStart(HWND h, const std::vector<std::wstring> &scenes)
{
	std::lock_guard<std::recursive_mutex> g(lockV);
	VoiceStop();
	static std::wstring err;
	err.clear();
	evStop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	th = std::thread(Run, h, ready, &err, scenes);
	WaitForSingleObject(ready, INFINITE);
	CloseHandle(ready);
	if (!err.empty()) VoiceStop();
	return err;
}
void VoiceStop()
{
	std::lock_guard<std::recursive_mutex> g(lockV);
	if (!th.joinable()) return;
	SetEvent(evStop);
	th.join();
	voiceSt = 0;
	CloseHandle(evStop);
}
// As cenas mudaram de nome: aprende os nomes novos sem parar a tela.
void VoiceNames(HWND h, const std::vector<std::wstring> &scenes)
{
	std::thread([h, scenes] {
		std::lock_guard<std::recursive_mutex> g(lockV);
		if (th.joinable()) VoiceStart(h, scenes);
	}).detach();
}
