// Internet: WinHTTP sobre a libcurl do sistema (aberta com dlopen) e o que os sockets do Windows fazem diferente.
#ifndef _WIN32
#include <algorithm>
#include <csignal>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <dirent.h>
#include <dlfcn.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <poll.h>
#ifdef __APPLE__
#include <net/if_dl.h>
#endif
#include "porta.h"
#include <winhttp.h>
#include <ws2tcpip.h>
#include <netioapi.h>
#undef select
#undef setsockopt

// ---------- libcurl ----------
// Os números são os do curl.h, que nunca mudam. Assim o app compila e abre mesmo num PC sem ela.
namespace {
enum { C_WRITEDATA = 10001, C_URL = 10002, C_XFERDATA = 10057, C_XFERINFO = 20219, C_NOPROGRESS = 43, C_CONNECT_ONLY = 141, C_ALPN = 226, C_ERRORBUFFER = 10010, C_POSTFIELDS = 10015, C_USERAGENT = 10018, C_HTTPHEADER = 10023, C_CUSTOMREQUEST = 10036, C_NOPROXY = 10177,
	C_PROTOCOLS_STR = 10318, C_REDIR_STR = 10319, C_WRITEFUNCTION = 20011, C_BIGPOSTSIZE = 30120, C_LOWLIMIT = 19, C_LOWTIME = 20, C_NOBODY = 44, C_POST = 47, C_FOLLOW = 52,
	C_VERIFYPEER = 64, C_MAXREDIRS = 68, C_HTTPGET = 80, C_VERIFYHOST = 81, C_NOSIGNAL = 99, C_CONNECTMS = 156, C_PROTOCOLS = 181, C_REDIR = 182, C_PATHASIS = 234,
	I_CODE = 0x200002, I_SOCKET = 0x50002C };
struct Curl {
	int (*global)(long) = nullptr;
	void *(*init)() = nullptr;
	int (*set)(void *, int, ...) = nullptr;
	int (*perform)(void *) = nullptr;
	int (*info)(void *, int, ...) = nullptr;
	void (*clean)(void *) = nullptr;
	void *(*add)(void *, const char *) = nullptr;
	void (*drop)(void *) = nullptr;
	int (*send)(void *, const void *, size_t, size_t *) = nullptr;
	int (*recv)(void *, void *, size_t, size_t *) = nullptr;
	bool ok = false;
	Curl()
	{
		void *d = nullptr;
#ifdef __APPLE__
		for (const char *n : {"/usr/lib/libcurl.4.dylib", "libcurl.4.dylib"})
#else
		for (const char *n : {"libcurl.so.4", "libcurl-gnutls.so.4", "libcurl.so"})
#endif
			if (!d) d = dlopen(n, RTLD_NOW | RTLD_LOCAL);
		ok = d;
		auto g = [&](auto &p, const char *n) { p = d ? (std::decay_t<decltype(p)>)dlsym(d, n) : nullptr; if (!p) ok = false; };
		g(global, "curl_global_init"); g(init, "curl_easy_init"); g(set, "curl_easy_setopt"); g(perform, "curl_easy_perform");
		g(info, "curl_easy_getinfo"); g(clean, "curl_easy_cleanup"); g(add, "curl_slist_append"); g(drop, "curl_slist_free_all");
		g(send, "curl_easy_send"); g(recv, "curl_easy_recv");
		if (ok) ok = !global(3);
		if (!ok) fprintf(stderr, "Belero: falta a libcurl neste sistema; entrar nas contas e trocar o titulo da live nao funcionam sem ela\n");
	}
};
// Sessão, conexão e pedido são o mesmo tipo: cada um nasce com uma cópia do anterior e vive sozinho.
struct Pedido {
	unsigned marca = 0x48545450;
	int nivel = 0; // 0 sessão, 1 conexão, 2 pedido
	std::string agent, host, verb, path;
	int port = 0, resolve = 0, connect = 60000, receive = 30000;
	bool secure = false, done = false, cut = false;
	long code = 0;
	std::string body;
	size_t at = 0;
};
}
static Curl &C() { static Curl c; return c; }
static const size_t MUITO = 32u << 20; // resposta maior que isto é erro, não memória cheia
static Pedido *Ped(HINTERNET h, int nivel)
{
	Pedido *p = (Pedido *)h;
	if (p && p->marca == 0x48545450 && (nivel < 0 || p->nivel == nivel)) return p;
	SetLastError(6);
	return nullptr;
}
static BOOL Nao(DWORD e) { SetLastError(e); return FALSE; }
HINTERNET WinHttpOpen(LPCWSTR agent, DWORD, LPCWSTR proxy, LPCWSTR, DWORD)
{
	if (proxy) { Nao(87); return nullptr; } // só o proxy do sistema
	if (!C().ok) { Nao(12004); return nullptr; }
	auto *p = new Pedido;
	p->agent = PxU8(agent);
	return p;
}
BOOL WinHttpSetTimeouts(HINTERNET h, int resolve, int connect, int, int receive)
{
	Pedido *p = Ped(h, -1);
	if (!p) return FALSE;
	if (resolve < -1 || connect < -1 || receive < -1) return Nao(87);
	p->resolve = std::max(0, resolve); p->connect = std::max(0, connect); p->receive = std::max(0, receive); // 0 e -1: sem limite
	return TRUE;
}
HINTERNET WinHttpConnect(HINTERNET s, LPCWSTR host, INTERNET_PORT port, DWORD)
{
	const Pedido *p = Ped(s, 0);
	const std::string n = PxU8(host);
	if (!p) return nullptr;
	if (n.empty() || n.find_first_of("/?#@\\ \r\n\t") != std::string::npos) { Nao(12005); return nullptr; }
	auto *o = new Pedido(*p);
	o->nivel = 1; o->host = n; o->port = port;
	return o;
}
HINTERNET WinHttpOpenRequest(HINTERNET c, LPCWSTR verb, LPCWSTR path, LPCWSTR, LPCWSTR, LPCWSTR *, DWORD fl)
{
	const Pedido *p = Ped(c, 1);
	if (!p) return nullptr;
	auto *o = new Pedido(*p);
	o->nivel = 2;
	o->secure = fl & WINHTTP_FLAG_SECURE;
	o->verb = verb && *verb ? PxU8(verb) : "GET";
	for (char &q : o->verb) q = (char)toupper((unsigned char)q);
	// O que não cabe num endereço vai em %XX, como o Windows faz. O % que já veio fica.
	for (unsigned char q : PxU8(path)) if (q > 0x20 && q < 0x7F && !strchr("\"<>\\^`{|}#", q)) o->path += (char)q; else { char h[4]; snprintf(h, 4, "%%%02X", q); o->path += h; }
	if (o->path.empty() || o->path[0] != '/') o->path = "/" + o->path;
	return o;
}
static size_t Chega(char *b, size_t a, size_t n, void *q)
{
	Pedido *p = (Pedido *)q;
	if (p->body.size() + a * n > MUITO) { p->cut = true; return 0; }
	p->body.append(b, a * n);
	return a * n;
}
// O pedido inteiro acontece aqui; ReceiveResponse e ReadData só entregam o que chegou.
BOOL WinHttpSendRequest(HINTERNET h, LPCWSTR heads, DWORD headLen, void *body, DWORD bodyLen, DWORD total, DWORD_PTR)
{
	Pedido *p = Ped(h, 2);
	if (!p) return FALSE;
	if (total != bodyLen || (bodyLen && !body)) return Nao(87); // mandar o corpo aos pedaços ninguém usa
	Curl &c = C();
	void *e = c.init();
	if (!e) return Nao(12004);
	p->body.clear();
	p->at = 0; p->code = 0; p->done = p->cut = false;
	void *list = c.add(nullptr, "Expect:"); // sem esperar licença para mandar o corpo
	if (heads) {
		const std::string t = PxU8(heads, headLen == (DWORD)-1 ? -1 : (int)headLen);
		for (size_t a = 0, z; a < t.size(); a = z + 1) {
			if ((z = t.find('\n', a)) == std::string::npos) z = t.size();
			std::string l = t.substr(a, z - a);
			while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back();
			if (l.size() > 1 && l.back() == ':') l.back() = ';'; // na libcurl, "Nome:" tira o cabeçalho e "Nome;" manda vazio
			if (!l.empty()) if (void *n = c.add(list, l.c_str())) list = n;
		}
	}
	const bool v6 = p->host.find(':') != std::string::npos && p->host[0] != '[';
	const std::string url = std::string(p->secure ? "https://" : "http://") + (v6 ? "[" + p->host + "]" : p->host) + ":" + std::to_string(p->port) + p->path;
	char why[256] = "";
	auto num = [&](int o, long v) { return c.set(e, o, v); };
	auto ptr = [&](int o, const void *v) { return c.set(e, o, v); };
	int r = ptr(C_URL, url.c_str());
	ptr(C_ERRORBUFFER, why);
	ptr(C_USERAGENT, p->agent.c_str());
	r |= ptr(C_HTTPHEADER, list);
	r |= c.set(e, C_WRITEFUNCTION, Chega);
	r |= ptr(C_WRITEDATA, p);
	num(C_NOSIGNAL, 1); num(C_PATHASIS, 1);
	r |= num(C_VERIFYPEER, 1); r |= num(C_VERIFYHOST, 2);
	const long ways = p->secure ? 2 : 3; // de um endereço seguro nunca se passa para um aberto, nem para outro protocolo
	if (ptr(C_PROTOCOLS_STR, p->secure ? "https" : "http,https")) r |= num(C_PROTOCOLS, ways);
	if (ptr(C_REDIR_STR, p->secure ? "https" : "http,https")) r |= num(C_REDIR, ways);
	if (p->host == "127.0.0.1" || p->host == "localhost" || p->host == "::1") ptr(C_NOPROXY, "*");
	if (p->connect) num(C_CONNECTMS, (long)p->resolve + p->connect);
	if (p->receive) { num(C_LOWLIMIT, 1); num(C_LOWTIME, (p->receive + 999) / 1000); }
	const bool get = p->verb == "GET" && !bodyLen, post = p->verb == "POST";
	if (get) num(C_HTTPGET, 1);
	else if (p->verb == "HEAD") num(C_NOBODY, 1);
	else {
		if (post || bodyLen) {
			num(C_POST, 1);
			r |= c.set(e, C_BIGPOSTSIZE, (long long)bodyLen);
			r |= ptr(C_POSTFIELDS, bodyLen ? body : "");
		}
		if (!post) r |= ptr(C_CUSTOMREQUEST, p->verb.c_str());
	}
	if (get || post || p->verb == "HEAD") { num(C_FOLLOW, 1); num(C_MAXREDIRS, 10); }
	const int k = r ? 2 : c.perform(e);
	if (!k) c.info(e, I_CODE, &p->code);
	c.clean(e);
	c.drop(list);
	if (p->cut) return Nao(ERROR_DISK_FULL);
	if (k) {
		// O motivo por extenso não leva endereço nem cabeçalho nosso: só o código vai para o registro.
		fprintf(stderr, "Belero: a internet respondeu com o erro %d da libcurl\n", k);
		return Nao(k == 6 || k == 5 ? 12007 : k == 7 ? 12029 : k == 28 ? 12002 : k == 35 || k == 51 || k == 58 || k == 60 || k == 77 || k == 83 || k == 90 || k == 91 ? 12175 : k == 2 || k == 27 ? 12004 : k == 47 ? 12156 : 12030);
	}
	p->done = true;
	return TRUE;
}
BOOL WinHttpReceiveResponse(HINTERNET h, void *) { const Pedido *p = Ped(h, 2); return p ? p->done ? TRUE : Nao(12019) : FALSE; }
BOOL WinHttpQueryHeaders(HINTERNET h, DWORD what, LPCWSTR, void *out, DWORD *n, DWORD *)
{
	const Pedido *p = Ped(h, 2);
	if (!p) return FALSE;
	if (!p->done) return Nao(12019);
	if ((what & 0xFFFF) != WINHTTP_QUERY_STATUS_CODE) return Nao(12150); // só o código da resposta é usado
	const bool num = what & WINHTTP_QUERY_FLAG_NUMBER;
	const std::wstring t = std::to_wstring(p->code);
	const DWORD need = num ? sizeof(DWORD) : (DWORD)((t.size() + 1) * sizeof(wchar_t));
	if (!out || *n < need) { *n = need; return Nao(122); }
	if (num) { *(DWORD *)out = (DWORD)p->code; *n = need; }
	else { memcpy(out, t.c_str(), need); *n = need - sizeof(wchar_t); }
	return TRUE;
}
BOOL WinHttpReadData(HINTERNET h, void *b, DWORD n, DWORD *got)
{
	if (got) *got = 0;
	Pedido *p = Ped(h, 2);
	if (!p) return FALSE;
	if (!p->done) return Nao(12019);
	const size_t k = std::min((size_t)n, p->body.size() - p->at);
	memcpy(b, p->body.data() + p->at, k);
	p->at += k;
	if (got) *got = (DWORD)k;
	return TRUE;
}
BOOL WinHttpCloseHandle(HINTERNET h)
{
	Pedido *p = Ped(h, -1);
	if (!p) return FALSE;
	p->marca = 0;
	delete p;
	return TRUE;
}

// ---------- chat ----------
// A libcurl abre a conexão cifrada, confere o certificado e o nome, e entrega os bytes sem mexer neles.
static int Para(void *q, long long, long long, long long, long long) { return *(const std::atomic<bool> *)q; }
void *PxTls(const char *host, const char *port, const std::atomic<bool> &stop)
{
	Curl &c = C();
	void *e = c.ok ? c.init() : nullptr;
	if (!e) return nullptr;
	const std::string url = std::string("https://") + host + ":" + port + "/";
	int r = c.set(e, C_URL, url.c_str()) | c.set(e, C_CONNECT_ONLY, 1L) | c.set(e, C_VERIFYPEER, 1L) | c.set(e, C_VERIFYHOST, 2L);
	c.set(e, C_NOSIGNAL, 1L); c.set(e, C_CONNECTMS, 10000L); c.set(e, C_ALPN, 0L);
	c.set(e, C_XFERINFO, Para); c.set(e, C_XFERDATA, &stop); c.set(e, C_NOPROGRESS, 0L); // para na hora quando o app pede; na busca do nome, só depois que ela acaba
	if (!r) r = c.perform(e);
	if (!r) return e;
	if (!stop) fprintf(stderr, "Belero: o chat nao conectou (erro %d da libcurl)\n", r);
	c.clean(e);
	return nullptr;
}
int PxTlsGet(void *e, char *b, int n, int ms)
{
	for (bool again = false;; again = true) {
		size_t k = 0;
		const int r = C().recv(e, b, (size_t)n, &k);
		if (!r) return (int)k;
		if (r != 81) return 0; // 81: ainda não chegou nada
		int s = -1;
		if (again) return -1;
		if (C().info(e, I_SOCKET, &s) || s < 0) return 0;
		pollfd p{s, POLLIN, 0};
		poll(&p, 1, ms);
	}
}
bool PxTlsPut(void *e, const char *b, int n)
{
	for (int go = 0; n > 0 && go < 50;) {
		size_t k = 0;
		const int r = C().send(e, b, (size_t)n, &k);
		if (r && r != 81) return false;
		b += k; n -= (int)k;
		int s = -1;
		if (r) { go++; if (C().info(e, I_SOCKET, &s) || s < 0) return false; pollfd p{s, POLLOUT, 0}; poll(&p, 1, 100); }
	}
	return n <= 0;
}
void PxTlsEnd(void *e) { C().clean(e); }

// ---------- sockets ----------
int WSAStartup(WORD ver, WSADATA *d)
{
	struct sigaction a{};
	if (!sigaction(SIGPIPE, nullptr, &a) && !(a.sa_flags & SA_SIGINFO) && a.sa_handler == SIG_DFL) signal(SIGPIPE, SIG_IGN);
	if (d) d->wVersion = d->wHighVersion = ver;
	return 0;
}
int WSAGetLastError()
{
	switch (errno) {
	// EINTR: um sinal cortou a espera. Para quem lê em volta, é o mesmo que o tempo ter acabado.
	case EAGAIN: case ETIMEDOUT: case EINTR: return WSAETIMEDOUT;
	case EINPROGRESS: return 10035;
	case EBADF: return 10038;
	case ECONNREFUSED: return 10061;
	case ECONNRESET: case EPIPE: return 10054;
	case ENOTCONN: return 10057;
	case ENETUNREACH: return 10051;
	case EHOSTUNREACH: return 10065;
	case EADDRINUSE: return 10048;
	}
	return errno;
}
int closesocket(SOCKET s)
{
	shutdown(s, SHUT_RDWR);
	return close(s);
}
int ioctlsocket(SOCKET s, long cmd, u_long *v)
{
	int n = (int)*v; // aqui o número tem 4 bytes; no u_long de 8 a metade errada seria lida em alguns processadores
	const int r = ioctl(s, (unsigned long)cmd, &n);
	if (!r) *v = (u_long)n;
	return r;
}
int PxSockOpt(SOCKET s, int level, int opt, const char *v, int n)
{
	if (level != SOL_SOCKET || (opt != SO_RCVTIMEO && opt != SO_SNDTIMEO)) return setsockopt(s, level, opt, v, (socklen_t)n);
	DWORD ms;
	if (!v || n != sizeof ms) { errno = EINVAL; return SOCKET_ERROR; }
	memcpy(&ms, v, sizeof ms);
	timeval t{};
	t.tv_sec = ms / 1000;
	t.tv_usec = ms % 1000 * 1000;
	return setsockopt(s, level, opt, &t, sizeof t);
}
// Uma conexão que falhou fica "pronta para escrever" aqui; no Windows ela aparece em e, e não em w. Quem mede a internet depende disso.
static bool Falhou(int s)
{
	int kind = 0, hears = 0;
	socklen_t n = sizeof kind, m = sizeof hears;
	if (getsockopt(s, SOL_SOCKET, SO_TYPE, &kind, &n) || kind != SOCK_STREAM) return false;
	if (!getsockopt(s, SOL_SOCKET, SO_ACCEPTCONN, &hears, &m) && hears) return false;
	sockaddr_storage a;
	n = sizeof a;
	return getpeername(s, (sockaddr *)&a, &n) && errno == ENOTCONN;
}
int PxSelect(fd_set *r, fd_set *w, fd_set *e, timeval *t)
{
	int top = -1;
	for (int i = 0; i < FD_SETSIZE; i++) if ((r && FD_ISSET(i, r)) || (w && FD_ISSET(i, w)) || (e && FD_ISSET(i, e))) top = i;
	if (top < 0) { errno = EINVAL; return SOCKET_ERROR; }
	fd_set in[3];
	fd_set *const all[3] = {r, w, e};
	for (int k = 0; k < 3; k++) if (all[k]) in[k] = *all[k];
	const ULONGLONG end = t ? GetTickCount64() + (ULONGLONG)t->tv_sec * 1000 + t->tv_usec / 1000 : 0;
	timeval left = t ? *t : timeval{};
	int n;
	while ((n = select(top + 1, r, w, e, t ? &left : nullptr)) < 0 && errno == EINTR) {
		for (int k = 0; k < 3; k++) if (all[k]) *all[k] = in[k];
		if (!t) continue;
		const ULONGLONG now = GetTickCount64(), ms = end > now ? end - now : 0;
		left.tv_sec = (time_t)(ms / 1000);
		left.tv_usec = (int)(ms % 1000) * 1000;
	}
	if (n <= 0 || !w) return n;
	n = 0;
	for (int i = 0; i <= top; i++) {
		if (FD_ISSET(i, w) && Falhou(i)) { FD_CLR(i, w); if (e && FD_ISSET(i, &in[2])) FD_SET(i, e); }
		n += (r && FD_ISSET(i, r)) + !!FD_ISSET(i, w) + (e && FD_ISSET(i, e));
	}
	return n;
}
int GetAddrInfoW(LPCWSTR host, LPCWSTR port, const ADDRINFOW *hint, ADDRINFOW **out)
{
	*out = nullptr;
	addrinfo h{}, *r = nullptr;
	if (hint) { h.ai_flags = hint->ai_flags; h.ai_family = hint->ai_family; h.ai_socktype = hint->ai_socktype; h.ai_protocol = hint->ai_protocol; }
	const std::string a = PxU8(host), b = PxU8(port);
	if (const int e = getaddrinfo(host ? a.c_str() : nullptr, port ? b.c_str() : nullptr, &h, &r)) {
		const int o = e == EAI_AGAIN ? 11002 : e == EAI_FAIL ? 11003 : e == EAI_MEMORY ? 8 : e == EAI_FAMILY ? 10047 : e == EAI_SERVICE ? 10109 : 11001;
		SetLastError(o);
		return o;
	}
	ADDRINFOW **at = out;
	for (const addrinfo *q = r; q; q = q->ai_next) {
		auto *n = new ADDRINFOW{q->ai_flags, q->ai_family, q->ai_socktype, q->ai_protocol, (size_t)q->ai_addrlen, nullptr, nullptr, nullptr};
		if (q->ai_canonname) n->ai_canonname = wcsdup(PxW(q->ai_canonname).c_str());
		if (q->ai_addr) { n->ai_addr = (sockaddr *)malloc(q->ai_addrlen); memcpy(n->ai_addr, q->ai_addr, q->ai_addrlen); }
		*at = n;
		at = &n->ai_next;
	}
	freeaddrinfo(r);
	return 0;
}
void FreeAddrInfoW(ADDRINFOW *a)
{
	while (a) {
		ADDRINFOW *n = a->ai_next;
		free(a->ai_canonname);
		free(a->ai_addr);
		delete a;
		a = n;
	}
}

// ---------- quanto passou pelas placas de rede ----------
DWORD GetIfTable2(MIB_IF_TABLE2 **t)
{
	*t = nullptr;
	std::vector<MIB_IF_ROW2> v;
#ifdef __APPLE__
	ifaddrs *all = nullptr;
	if (getifaddrs(&all)) return 31;
	for (ifaddrs *a = all; a; a = a->ifa_next) {
		if (!a->ifa_addr || a->ifa_addr->sa_family != AF_LINK || !a->ifa_data || a->ifa_flags & IFF_LOOPBACK) continue;
		const if_data *d = (const if_data *)a->ifa_data; // contadores de 32 bits: quando dão a volta, quem soma pula uma medida
		MIB_IF_ROW2 r{};
		r.InterfaceAndOperStatusFlags.HardwareInterface = !strncmp(a->ifa_name, "en", 2);
		r.OperStatus = a->ifa_flags & IFF_RUNNING ? IfOperStatusUp : IfOperStatusDown;
		r.InOctets = d->ifi_ibytes;
		r.OutOctets = d->ifi_obytes;
		v.push_back(r);
	}
	freeifaddrs(all);
#else
	FILE *f = _wfopen(L"/proc/net/dev", L"r");
	if (!f) return 31;
	char l[1024];
	bool any = false;
	while (fgets(l, sizeof l, f)) {
		char *c = strrchr(l, ':');
		unsigned long long in, out;
		if (!c || sscanf(c + 1, "%llu %*u %*u %*u %*u %*u %*u %*u %llu", &in, &out) != 2) continue;
		*c = 0;
		const char *n = l + strspn(l, " ");
		if (!strcmp(n, "lo")) continue;
		const std::string d = std::string("/sys/class/net/") + n;
		char s[32] = "";
		if (FILE *o = _wfopen(PxW((d + "/operstate").c_str()).c_str(), L"r")) { if (!fgets(s, sizeof s, o)) *s = 0; fclose(o); }
		MIB_IF_ROW2 r{};
		r.InterfaceAndOperStatusFlags.HardwareInterface = !access((d + "/device").c_str(), F_OK); // VPN, ponte e máquina virtual não têm: contariam duas vezes
		r.OperStatus = !strncmp(s, "up", 2) || !strncmp(s, "unknown", 7) ? IfOperStatusUp : IfOperStatusDown;
		r.InOctets = in;
		r.OutOctets = out;
		any = any || r.InterfaceAndOperStatusFlags.HardwareInterface;
		v.push_back(r);
	}
	fclose(f);
	if (!any) for (auto &r : v) r.InterfaceAndOperStatusFlags.HardwareInterface = true; // dentro de um contêiner nenhuma tem
#endif
	auto *o = (MIB_IF_TABLE2 *)calloc(1, sizeof(MIB_IF_TABLE2) + v.size() * sizeof(MIB_IF_ROW2));
	if (!o) return 8;
	o->NumEntries = (ULONG)v.size();
	if (!v.empty()) memcpy((void *)o->Table, v.data(), v.size() * sizeof(MIB_IF_ROW2));
	*t = o;
	return 0;
}
void FreeMibTable(void *t) { free(t); }
#endif
