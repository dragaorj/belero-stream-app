// Quanto o PC e o app estão gastando agora. Mede numa linha separada, a cada 1,5 s, e só enquanto aparece na tela.
#include "engine.h"
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <thread>
#include <atomic>
#include <map>
#include <algorithm>
using std::max;
using std::min;

static std::atomic<float> cpuA{0}, cpuP{0}, gpuA{0}, gpuP{0}, memA{0}, memP{0};
static std::atomic<ULONGLONG> asked{0};
static std::atomic<bool> stop{false};
static std::thread th;

static ULONGLONG T(const FILETIME &f) { return ULONGLONG(f.dwHighDateTime) << 32 | f.dwLowDateTime; }
static void Cpu()
{
	static ULONGLONG was[3];
	FILETIME idle, ker, usr, a, b, pk, pu;
	if (!GetSystemTimes(&idle, &ker, &usr) || !GetProcessTimes(GetCurrentProcess(), &a, &b, &pk, &pu)) return;
	const ULONGLONG all = T(ker) + T(usr), id = T(idle), me = T(pk) + T(pu);
	if (was[0] && all > was[0]) {
		const float d = float(all - was[0]);
		cpuP = 100 * (1 - float(id - was[1]) / d);
		cpuA = 100 * float(me - was[2]) / d;
	}
	was[0] = all; was[1] = id; was[2] = me;
}
static void Mem()
{
	MEMORYSTATUSEX m{sizeof m};
	if (GlobalMemoryStatusEx(&m)) memP = float((m.ullTotalPhys - m.ullAvailPhys) / 1073741824.0);
	PROCESS_MEMORY_COUNTERS_EX p{};
	if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&p, sizeof p)) memA = float(p.PrivateUsage / 1073741824.0);
}
// Igual ao Gerenciador de Tarefas: soma os programas em cada motor da placa e mostra o motor mais ocupado.
static void Gpu(PDH_HQUERY q, PDH_HCOUNTER c)
{
	if (PdhCollectQueryData(q) != ERROR_SUCCESS) return;
	DWORD size = 0, n = 0;
	if (PdhGetFormattedCounterArrayW(c, PDH_FMT_DOUBLE, &size, &n, nullptr) != (PDH_STATUS)PDH_MORE_DATA) return;
	std::vector<BYTE> buf(size);
	auto *it = (PDH_FMT_COUNTERVALUE_ITEM_W *)buf.data();
	if (PdhGetFormattedCounterArrayW(c, PDH_FMT_DOUBLE, &size, &n, it) != ERROR_SUCCESS) return;
	const std::wstring me = L"pid_" + std::to_wstring(GetCurrentProcessId()) + L"_";
	std::map<std::wstring, double> all, mine;
	for (DWORD i = 0; i < n; i++) {
		if (it[i].FmtValue.CStatus != PDH_CSTATUS_VALID_DATA && it[i].FmtValue.CStatus != PDH_CSTATUS_NEW_DATA) continue;
		const std::wstring s = it[i].szName;
		const size_t at = s.find(L"_luid");
		const std::wstring e = at == std::wstring::npos ? s : s.substr(at);
		all[e] += it[i].FmtValue.doubleValue;
		if (!s.compare(0, me.size(), me)) mine[e] += it[i].FmtValue.doubleValue;
	}
	double a = 0, b = 0;
	for (auto &x : all) a = max(a, x.second);
	for (auto &x : mine) b = max(b, x.second);
	gpuP = (float)min(100., a);
	gpuA = (float)min(100., b);
}
static void Run()
{
	PDH_HQUERY q = nullptr;
	PDH_HCOUNTER c = nullptr;
	if (PdhOpenQueryW(nullptr, 0, &q) != ERROR_SUCCESS || PdhAddEnglishCounterW(q, L"\\GPU Engine(*)\\Utilization Percentage", 0, &c) != ERROR_SUCCESS) c = nullptr;
	if (c) PdhCollectQueryData(q);
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
	while (!stop) {
		if (GetTickCount64() - asked < 4000) {
			Cpu();
			Mem();
			if (c) Gpu(q, c);
		}
		for (int i = 0; i < 15 && !stop; i++) Sleep(100);
	}
	if (q) PdhCloseQuery(q);
}
Use UseNow(bool app)
{
	asked = GetTickCount64();
	if (!th.joinable()) th = std::thread(Run);
	return app ? Use{cpuA, gpuA, memA} : Use{cpuP, gpuP, memP};
}
void UseStop()
{
	stop = true;
	if (th.joinable()) th.join();
}
