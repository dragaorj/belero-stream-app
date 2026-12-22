// Caixa-preta: anota em travadas.txt quando a janela ou a imagem param de responder, e em que ponto do código.
// Fica só neste PC. Guarda horários, tamanhos e endereços do programa; nada do que aparece na tela.
#include "engine.h"
#include <atomic>
#include <cstdio>
#include <cwchar>
#include <string>
#ifdef _WIN32
extern "C" __declspec(dllimport) unsigned obs_get_total_frames(void);
#else
#include "porta/porta.h"
#include <mutex>
extern "C" unsigned obs_get_total_frames(void);
// Ao fechar, o motor some com esta vigia ainda rodando. Aqui ela para de perguntar os quadros antes disso.
static std::mutex obsMx;
static bool obsFim;
void BoxStop() { std::lock_guard<std::mutex> g(obsMx); obsFim = true; }
static unsigned Quadros() { std::lock_guard<std::mutex> g(obsMx); return obsFim ? 0 : obs_get_total_frames(); }
#define obs_get_total_frames Quadros
#endif
extern std::wstring dataDir;

static std::atomic<ULONGLONG> beat{0}, actAt{0};
static std::atomic<const char *> act{nullptr};
static HANDLE uiT;

void BoxBeat() { beat = GetTickCount64(); }
void BoxAct(const char *n) { act = n; actAt = GetTickCount64(); }

static void Line(const char *f, ...)
{
	const std::wstring p = dataDir + L"\\travadas.txt";
	WIN32_FILE_ATTRIBUTE_DATA a{};
	const bool big = GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a) && a.nFileSizeLow > 200000;
	FILE *o = _wfopen(p.c_str(), big ? L"w" : L"a");
	if (!o) return;
	SYSTEMTIME t;
	GetLocalTime(&t);
	fprintf(o, "%02d/%02d %02d:%02d:%02d ", t.wDay, t.wMonth, t.wHour, t.wMinute, t.wSecond);
	va_list v;
	va_start(v, f);
	vfprintf(o, f, v);
	va_end(v);
	fputc('\n', o);
	fclose(o);
}
// Onde a janela está presa: só lê a pilha, e solta logo em seguida.
static int Stack(DWORD64 *out, int most)
{
#ifndef _WIN32
	return PxPilha(uiT, out, most);
#else
	int n = 0;
	alignas(16) CONTEXT c{};
	c.ContextFlags = CONTEXT_FULL;
	if (SuspendThread(uiT) == (DWORD)-1) return 0;
	if (GetThreadContext(uiT, &c)) __try {
		while (n < most && c.Rip) {
			out[n++] = c.Rip;
			DWORD64 base, est;
			void *hd;
			if (PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(c.Rip, &base, nullptr)) RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, f, &c, &hd, &est, nullptr);
			else { c.Rip = *(DWORD64 *)c.Rsp; c.Rsp += 8; }
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) {}
	ResumeThread(uiT);
	return n;
#endif
}
static void Where()
{
	DWORD64 a[40];
	const int n = Stack(a, 40);
	std::string s;
	for (int i = 0; i < n; i++) {
		HMODULE m = nullptr;
		char f[MAX_PATH] = "?", b[MAX_PATH + 32];
		if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)a[i], &m)) GetModuleFileNameA(m, f, MAX_PATH);
		const char *k = strrchr(f, '\\');
		if (!k) k = strrchr(f, '/'); // fora do Windows
		snprintf(b, sizeof b, " %s+%llx", k ? k + 1 : f, m ? a[i] - (DWORD64)m : a[i]);
		s += b;
	}
	Line("  ponto:%s", s.c_str());
}
static DWORD WINAPI Loop(void *)
{
	unsigned last = 0;
	ULONGLONG lastAt = GetTickCount64(), prev = lastAt;
	bool ui = false, img = false, filt = false;
	for (;;) {
		Sleep(50);
		const ULONGLONG now = GetTickCount64();
		// O filtro da Elgato some da memória com uma tarefa dele ainda rodando, e isso fechava o app. Preso aqui, ele fica até o fim.
		HMODULE m;
		if (!filt) filt = GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN, L"VideoCaptureFilter.ax", &m) != 0;
		if (now - prev > 3000) { prev = lastAt = now; BoxBeat(); continue; } // o PC dormiu
		prev = now;
		const char *q = act;
		const double since = q ? (now - actAt) / 1000. : 0;
		const ULONGLONG b = beat;
		if (b && now > b + 1500) {
			if (!ui) { ui = true; Line("JANELA parada; ultima acao %s ha %.1f s", q ? q : "nenhuma", since); Where(); }
		} else if (ui) { ui = false; Line("janela voltou"); }
		const unsigned fr = obs_get_total_frames();
#ifndef _WIN32
		if (!fr) continue; // fechando
#endif
		if (fr != last) {
			if (img) { img = false; Line("imagem voltou depois de %.1f s", (now - lastAt) / 1000.); }
			last = fr;
			lastAt = now;
		} else if (last && !img && now - lastAt > 1500) { img = true; Line("IMAGEM parada; ultima acao %s ha %.1f s", q ? q : "nenhuma", since); Where(); }
	}
}
void BoxStart()
{
	if (uiT) return;
	DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &uiT, 0, FALSE, DUPLICATE_SAME_ACCESS);
	BoxBeat();
	CloseHandle(CreateThread(nullptr, 0, Loop, nullptr, 0, nullptr));
}
