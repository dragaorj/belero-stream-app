// Quanto do PC está em uso (no Windows, uso.cpp). Mede numa linha separada, a cada 1,5 s, e só enquanto aparece na tela.
// Processador e memória: /proc no Linux, o próprio sistema no Mac. Placa de vídeo: NVML (NVIDIA), gpu_busy_percent (AMD) e o fdinfo do DRM (Intel e AMD).
// Quando nada disso existe a placa fica em -1, e a tela mostra um traço em vez de 0%.
#include "porta.h"
#include "../engine.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <map>
#include <string>
#include <thread>
#include <unistd.h>
#ifdef __APPLE__
#include <mach/mach.h>
#include <sys/resource.h>
#include <sys/sysctl.h>
#else
#include <dirent.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#endif

static std::atomic<float> cpuA{0}, cpuP{0}, gpuA{-1}, gpuP{-1}, memA{0}, memP{0};
static std::atomic<ULONGLONG> asked{0};
static std::atomic<bool> stop{false};
static std::thread th;

static const double GB = 1073741824.0;
// Tempo de todos os núcleos juntos, o parado, e o deste programa. Na mesma unidade.
static bool Times(double &all, double &idle, double &me);
static void Cpu()
{
	static double was[3];
	double all = 0, idle = 0, me = 0;
	if (!Times(all, idle, me)) return;
	if (was[0] > 0 && all > was[0]) {
		const double d = all - was[0];
		cpuP = (float)(100 * std::min(1., std::max(0., 1 - (idle - was[1]) / d)));
		cpuA = (float)(100 * std::min(1., std::max(0., (me - was[2]) / d)));
	}
	was[0] = all; was[1] = idle; was[2] = me;
}

#ifdef __APPLE__
static bool Times(double &all, double &idle, double &me)
{
	host_cpu_load_info_data_t c;
	mach_msg_type_number_t n = HOST_CPU_LOAD_INFO_COUNT;
	const mach_port_t host = mach_host_self();
	const bool ok = host_statistics(host, HOST_CPU_LOAD_INFO, (host_info_t)&c, &n) == KERN_SUCCESS;
	mach_port_deallocate(mach_task_self(), host);
	if (!ok) return false;
	for (int i = 0; i < CPU_STATE_MAX; i++) all += c.cpu_ticks[i];
	idle = c.cpu_ticks[CPU_STATE_IDLE];
	rusage u;
	getrusage(RUSAGE_SELF, &u);
	me = (u.ru_utime.tv_sec + u.ru_stime.tv_sec + (u.ru_utime.tv_usec + u.ru_stime.tv_usec) / 1e6) * sysconf(_SC_CLK_TCK);
	return true;
}
static void Mem()
{
	uint64_t total = 0;
	size_t z = sizeof total;
	vm_statistics64_data_t v;
	mach_msg_type_number_t n = HOST_VM_INFO64_COUNT;
	const mach_port_t host = mach_host_self();
	if (!sysctlbyname("hw.memsize", &total, &z, nullptr, 0) && host_statistics64(host, HOST_VM_INFO64, (host_info64_t)&v, &n) == KERN_SUCCESS)
		memP = (float)(((double)v.internal_page_count - v.purgeable_count + v.wire_count + v.compressor_page_count) * getpagesize() / GB); // a conta do Monitor de Atividade
	mach_port_deallocate(mach_task_self(), host);
	task_vm_info_data_t t;
	n = TASK_VM_INFO_COUNT;
	if (task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&t, &n) == KERN_SUCCESS) memA = (float)(t.phys_footprint / GB);
}
static void Gpu() {} // sem leitura pública no Mac: fica o traço
#else
static std::string Text(const std::string &f, size_t most = 1 << 16)
{
	std::string s;
	if (FILE *h = fopen(f.c_str(), "re")) {
		s.resize(most);
		s.resize(fread(&s[0], 1, most, h));
		fclose(h);
	}
	return s;
}
// O número logo depois do nome, no começo de uma linha. -1 se não há.
static double Line(const std::string &s, const char *k)
{
	const size_t n = strlen(k);
	for (size_t p = 0; p < s.size();) {
		if (!s.compare(p, n, k)) return strtod(s.c_str() + p + n, nullptr);
		p = s.find('\n', p);
		if (p == std::string::npos) break;
		p++;
	}
	return -1;
}
static bool Times(double &all, double &idle, double &me)
{
	const std::string s = Text("/proc/stat", 512), q = Text("/proc/self/stat", 4096);
	unsigned long long v[8] = {}, u = 0, k = 0;
	if (sscanf(s.c_str(), "cpu %llu %llu %llu %llu %llu %llu %llu %llu", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7) < 4) return false;
	for (auto x : v) all += (double)x; // o tempo das máquinas virtuais já está dentro do primeiro
	idle = (double)(v[3] + v[4]);
	const size_t p = q.rfind(')'); // o nome do programa pode ter espaço e parênteses
	if (p == std::string::npos || sscanf(q.c_str() + p + 1, " %*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu", &u, &k) != 2) return false;
	me = (double)(u + k);
	return true;
}
static void Mem()
{
	const std::string m = Text("/proc/meminfo"), s = Text("/proc/self/status");
	const double all = Line(m, "MemTotal:"), av = Line(m, "MemAvailable:");
	if (all > 0 && av >= 0) memP = (float)((all - av) * 1024 / GB);
	const double a = Line(s, "RssAnon:"), w = Line(s, "VmSwap:"); // só o que é dele, como no Windows
	if (a >= 0) memA = (float)((a + std::max(0., w)) * 1024 / GB);
}

// ---------- placa de vídeo ----------
namespace {
struct Nvml {
	struct Rate { unsigned gpu, mem; };
	struct Proc { unsigned pid; unsigned long long at; unsigned sm, mem, enc, dec; };
	void *l = nullptr;
	int (*init)() = nullptr, (*count)(unsigned *) = nullptr, (*dev)(unsigned, void **) = nullptr, (*rate)(void *, Rate *) = nullptr;
	int (*enc)(void *, unsigned *, unsigned *) = nullptr, (*proc)(void *, Proc *, unsigned *, unsigned long long) = nullptr;
	bool on = false;
	Nvml()
	{
		if (!(l = dlopen("libnvidia-ml.so.1", RTLD_NOW | RTLD_LOCAL))) return;
		auto get = [&](const char *n, auto &f) { f = (std::remove_reference_t<decltype(f)>)dlsym(l, n); return f != nullptr; };
		get("nvmlDeviceGetEncoderUtilization", enc);
		get("nvmlDeviceGetProcessUtilization", proc);
		on = get("nvmlInit_v2", init) && get("nvmlDeviceGetCount_v2", count) && get("nvmlDeviceGetHandleByIndex_v2", dev) && get("nvmlDeviceGetUtilizationRates", rate) && !init();
	}
	// all: a placa mais ocupada. mine: só este programa; -1 quando a placa não conta.
	void Read(double &all, double &mine)
	{
		static unsigned long long last;
		unsigned n = 0;
		if (!on || count(&n)) return;
		unsigned long long top = last;
		for (unsigned i = 0; i < n; i++) {
			void *d = nullptr;
			Rate r{};
			if (dev(i, &d) || rate(d, &r)) continue;
			unsigned e = 0, us = 0;
			if (enc && enc(d, &e, &us)) e = 0;
			all = std::max(all, (double)std::max(r.gpu, e));
			unsigned k = 0;
			if (!proc) continue;
			const int c = proc(d, nullptr, &k, last);
			if (c == 6) mine = std::max(mine, 0.); // sem nenhum programa medido desde a última vez
			if (c != 7 || !k) continue; // 7: falta espaço, e k diz quanto
			std::vector<Proc> v(k);
			if (proc(d, v.data(), &k, last)) continue;
			mine = std::max(mine, 0.);
			for (unsigned j = 0; j < k && j < v.size(); j++) {
				top = std::max(top, v[j].at);
				if (v[j].pid == (unsigned)getpid()) mine = std::max(mine, (double)std::max({v[j].sm, v[j].enc, v[j].dec}));
			}
		}
		last = top;
	}
};
}
// Tempo que cada programa usou em cada motor da placa, em nanossegundos. pid 0: todos os que dá para ver.
typedef std::map<std::string, double> Eng;
static bool Drm(int pid, Eng &sum, std::map<std::string, bool> &seen)
{
	const std::string base = "/proc/" + (pid ? std::to_string(pid) : std::string("self"));
	DIR *d = opendir((base + "/fd").c_str());
	if (!d) return false;
	bool any = false;
	while (dirent *e = readdir(d)) {
		char to[64];
		const ssize_t n = readlink((base + "/fd/" + e->d_name).c_str(), to, sizeof to - 1);
		if (n < 9 || strncmp(to, "/dev/dri/", 9)) continue;
		const std::string s = Text(base + "/fdinfo/" + e->d_name, 8192);
		const double id = Line(s, "drm-client-id:");
		if (id < 0) continue;
		const size_t c = s.find("drm-pdev:");
		const std::string card = c == std::string::npos ? "" : s.substr(c + 9, s.find('\n', c) - c - 9);
		if (seen[card + std::to_string((long long)id)]) continue; // o mesmo uso, aberto duas vezes
		seen[card + std::to_string((long long)id)] = true;
		for (size_t p = 0; (p = s.find("drm-engine-", p)) != std::string::npos; p++) {
			const size_t q = s.find(':', p);
			if (q == std::string::npos) break;
			const std::string k = s.substr(p + 11, q - p - 11);
			if (!k.compare(0, 9, "capacity-")) continue;
			const double cap = Line(s, ("drm-engine-capacity-" + k + ":").c_str());
			sum[card + k] += strtod(s.c_str() + q + 1, nullptr) / std::max(1., cap);
			any = true;
		}
	}
	closedir(d);
	return any;
}
static double Busy(const Eng &now, Eng &was, double ns)
{
	double top = 0;
	if (ns > 0) for (auto &x : now) { auto i = was.find(x.first); if (i != was.end()) top = std::max(top, 100 * (x.second - i->second) / ns); }
	was = now;
	return std::min(100., std::max(0., top));
}
static void Gpu()
{
	static Nvml nv;
	double all = -1, mine = -1;
	nv.Read(all, mine);
	for (int i = 0; i < 4; i++) {
		const std::string s = Text("/sys/class/drm/card" + std::to_string(i) + "/device/gpu_busy_percent", 16);
		if (!s.empty()) all = std::max(all, atof(s.c_str()));
	}
	static Eng wasA, wasP;
	static ULONGLONG at;
	const ULONGLONG t = GetTickCount64();
	const double ns = at ? (t - at) * 1e6 : 0;
	at = t;
	Eng a, p;
	std::map<std::string, bool> sa, sp;
	if (Drm(0, a, sa)) mine = std::max(mine, Busy(a, wasA, ns));
	if (all < 0) if (DIR *d = opendir("/proc")) {
		// A placa não diz o total: soma os programas que esta pessoa pode ver.
		bool any = false;
		while (dirent *e = readdir(d)) if (const int id = atoi(e->d_name)) any |= Drm(id, p, sp);
		closedir(d);
		if (any) all = Busy(p, wasP, ns);
	}
	gpuP = (float)all;
	gpuA = (float)mine;
}
#endif

static void Run()
{
#ifdef __linux__
	setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10); // no Linux vale só para esta linha de execução
#endif
	while (!stop) {
		if (GetTickCount64() - asked < 4000) { Cpu(); Mem(); Gpu(); }
		for (int i = 0; i < 15 && !stop; i++) Sleep(100);
	}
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
