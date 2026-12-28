// Chat da Twitch só para leitura: entra como visitante, sem login e de graça.
#include "engine.h"
#include <obs.h>
#include <ws2tcpip.h>
#ifdef _WIN32
#define SECURITY_WIN32
#include <security.h>
#include <schannel.h>
#pragma comment(lib, "secur32.lib")
#endif
#include <iphlpapi.h>
#include <netioapi.h>
#pragma comment(lib, "iphlpapi.lib")
#include <algorithm>
#include <atomic>
#include <deque>
#include <ctime>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <thread>

static std::mutex mx;
static std::deque<ChatMsg> msgs;
static std::atomic<int> state{0};

std::vector<ChatMsg> ChatGet()
{
	std::lock_guard<std::mutex> l(mx);
	return {msgs.begin(), msgs.end()};
}
int ChatState() { return state; }
static std::deque<ChatIn> fresh;
std::vector<ChatIn> ChatNew() { std::lock_guard<std::mutex> l(mx); std::vector<ChatIn> v(fresh.begin(), fresh.end()); fresh.clear(); return v; }
void ChatDrop(const std::wstring &id) { if (id.empty()) return; std::lock_guard<std::mutex> l(mx); msgs.erase(std::remove_if(msgs.begin(), msgs.end(), [&](auto &m) { return m.id == id; }), msgs.end()); }

// Guarda as 60 últimas de cada tipo: as de mentira não empurram as de verdade para fora.
static void Trim(bool sim)
{
	auto is = [&](const ChatMsg &m) { return (m.id == L"sim") == sim; };
	if (std::count_if(msgs.begin(), msgs.end(), is) > 60) msgs.erase(std::find_if(msgs.begin(), msgs.end(), is));
}
void ChatFake(const std::wstring &who, const std::wstring &text) { std::lock_guard<std::mutex> l(mx); msgs.push_back({who, text, L"sim"}); Trim(true); }
void ChatFakeEnd() { std::lock_guard<std::mutex> l(mx); msgs.erase(std::remove_if(msgs.begin(), msgs.end(), [](auto &m) { return m.id == L"sim"; }), msgs.end()); }
void ChatWipe() { std::lock_guard<std::mutex> l(mx); msgs.clear(); }

// ---------- números da live ----------
static ChatSum sum;
static std::set<std::string> people, mods;
static std::deque<LiveEv> evs;
ChatSum ChatTotals() { std::lock_guard<std::mutex> l(mx); ChatSum s = sum; s.people = (int)people.size(); s.mods = (int)mods.size(); return s; }
std::vector<LiveEv> ChatEvents() { std::lock_guard<std::mutex> l(mx); return {evs.begin(), evs.end()}; }
void ChatZero() { std::lock_guard<std::mutex> l(mx); sum = {}; people.clear(); mods.clear(); evs.clear(); }
static void EvPut(const LiveEv &e)
{
	auto at = evs.end();
	while (at != evs.begin() && std::prev(at)->at > e.at) --at;
	evs.insert(at, e);
	if (evs.size() > 200) evs.pop_front();
}
void EvAdd(const LiveEv &e) { std::lock_guard<std::mutex> l(mx); EvPut(e); }
void ChatAdd(const std::wstring &who) { std::lock_guard<std::mutex> l(mx); sum.msgs++; people.insert("yt:" + U8(who)); }
// Os dados que vêm antes de cada linha: "@mod=1;bits=100;...". \s é espaço, \: é ponto e vírgula.
static std::map<std::string, std::string> Tags(const std::string &t)
{
	std::map<std::string, std::string> m;
	for (size_t i = 0; i < t.size();) {
		size_t e = std::min(t.find(';', i), t.size()), q = t.find('=', i);
		if (q != t.npos && q < e) {
			std::string v;
			for (size_t k = q + 1; k < e; k++)
				if (t[k] == '\\' && k + 1 < e) { const char c = t[++k]; v += c == 's' ? ' ' : c == ':' ? ';' : c; }
				else v += t[k];
			m[t.substr(i, q - i)] = v;
		}
		i = e + 1;
	}
	return m;
}
static void Notice(std::map<std::string, std::string> &t, const std::atomic<bool> &stop)
{
	const std::string id = t["msg-id"];
	const std::wstring who = W(t["display-name"].empty() ? t["login"] : t["display-name"]);
	const long long now = _time64(nullptr);
	std::lock_guard<std::mutex> g(mx);
	if (stop) return;
	if (id == "sub" || id == "resub") {
		sum.subs++;
		EvPut({id == "sub" ? EV_SUB : EV_RESUB, who, atoi(t["msg-param-cumulative-months"].c_str()), L"", now});
	} else if (id == "subgift") {
		// Quem dá vários de uma vez aparece numa linha só.
		sum.gifts++;
		if (!evs.empty() && evs.back().kind == EV_GIFT && evs.back().who == who && now - evs.back().at < 15) evs.back().n++;
		else EvPut({EV_GIFT, who, 1, L"", now});
	} else if (id == "raid") {
		const int n = atoi(t["msg-param-viewerCount"].c_str());
		sum.raids++;
		sum.raiders += n;
		EvPut({EV_RAID, who, n, L"", now});
	}
}

// ---------- a conexão ----------
// Sempre cifrada, e só depois de o sistema conferir o certificado e o nome do servidor: sem isso, alguém no meio da rede
// poderia inventar mensagens, e o bot responderia ou apagaria em nome da pessoa.
struct Wire {
	const std::atomic<bool> &stop;
	SOCKET s = INVALID_SOCKET;
	explicit Wire(const std::atomic<bool> &q) : stop(q) {}
	Wire(const Wire &) = delete;
	// Desiste em 8 segundos ou quando pedem para parar. Só a busca do nome não dá para cortar no meio: por isso ninguém espera
	// esta tarefa (veja ChatStop).
	bool dial(const char *host, const char *port)
	{
		addrinfo hint{}, *res = nullptr;
		hint.ai_socktype = SOCK_STREAM;
		if (getaddrinfo(host, port, &hint, &res)) return false;
		for (addrinfo *a = res; a && !stop; a = a->ai_next) {
			s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
			if (s == INVALID_SOCKET) continue;
			u_long nb = 1;
			ioctlsocket(s, FIONBIO, &nb);
			int ok = !connect(s, a->ai_addr, (int)a->ai_addrlen) ? 1 : WSAGetLastError() == 10035 ? 0 : -1; // 10035: ainda conectando
			for (int i = 0; !ok && i < 40 && !stop; i++) {
				fd_set w, e;
				FD_ZERO(&w); FD_SET(s, &w);
				FD_ZERO(&e); FD_SET(s, &e);
				timeval t{0, 200000};
				if (select(0, nullptr, &w, &e, &t) > 0) ok = FD_ISSET(s, &w) ? 1 : -1;
			}
			if (ok > 0) {
				nb = 0;
				ioctlsocket(s, FIONBIO, &nb);
				DWORD in = 300, out = 5000;
				setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&in, sizeof in);
				setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (char *)&out, sizeof out);
				break;
			}
			closesocket(s);
			s = INVALID_SOCKET;
		}
		freeaddrinfo(res);
		return s != INVALID_SOCKET;
	}
	// >0: quantos vieram; 0: a conexão acabou; -1: ainda nada.
	int raw(char *b, int n)
	{
		n = recv(s, b, n, 0);
		return n > 0 ? n : n < 0 && WSAGetLastError() == WSAETIMEDOUT ? -1 : 0;
	}
	bool rawPut(const char *p, int n)
	{
		while (n > 0) { const int k = send(s, p, n, 0); if (k <= 0) return false; p += k; n -= k; }
		return true;
	}
#ifdef FYW_MEDIR
	bool plain = false; // só nos testes: o chat de mentira deste mesmo PC
#endif
#ifdef _WIN32
	CredHandle cred{};
	CtxtHandle ctx{};
	bool hasCred = false, hasCtx = false;
	SecPkgContext_StreamSizes sz{};
	std::string in, out; // in: chegou cifrado; out: já aberto, esperando ser lido
	int pull()
	{
		char b[16384];
		const int n = raw(b, sizeof b);
		if (n > 0) in.append(b, n);
		return n;
	}
	bool shake(const std::wstring &host)
	{
		SCHANNEL_CRED c{};
		c.dwVersion = SCHANNEL_CRED_VERSION;
		c.grbitEnabledProtocols = SP_PROT_TLS1_2_CLIENT;
		c.dwFlags = SCH_CRED_AUTO_CRED_VALIDATION | SCH_CRED_NO_DEFAULT_CREDS | SCH_USE_STRONG_CRYPTO; // o Windows confere tudo
		if (AcquireCredentialsHandleW(nullptr, (LPWSTR)UNISP_NAME_W, SECPKG_CRED_OUTBOUND, nullptr, &c, nullptr, nullptr, &cred, nullptr) != SEC_E_OK) return false;
		hasCred = true;
		ULONGLONG until = GetTickCount64() + 10000;
		for (bool more = false;;) {
			if (more) {
				int n;
				do { if (stop || GetTickCount64() > until) return false; n = pull(); } while (n < 0); // toda vez: quem manda um byte por vez não prende ninguém aqui
				if (!n || in.size() > 1 << 20) return false;
			}
			SecBuffer i[2] = {{(ULONG)in.size(), SECBUFFER_TOKEN, in.data()}, {0, SECBUFFER_EMPTY, nullptr}}, o{0, SECBUFFER_TOKEN, nullptr};
			SecBufferDesc id{SECBUFFER_VERSION, 2, i}, od{SECBUFFER_VERSION, 1, &o};
			DWORD got = 0;
			const ULONGLONG at = GetTickCount64();
			const SECURITY_STATUS r = InitializeSecurityContextW(&cred, hasCtx ? &ctx : nullptr, (LPWSTR)host.c_str(), ISC_REQ_SEQUENCE_DETECT | ISC_REQ_REPLAY_DETECT | ISC_REQ_CONFIDENTIALITY | ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_STREAM,
				0, 0, hasCtx ? &id : nullptr, 0, &ctx, &od, &got, nullptr);
			until += GetTickCount64() - at; // o tempo que o Windows leva para buscar um certificado que falta não conta
			if (r == SEC_E_INCOMPLETE_MESSAGE) { more = true; continue; }
			if (r != SEC_E_OK && r != SEC_I_CONTINUE_NEEDED) { if (!stop) blog(LOG_WARNING, "Conexao cifrada recusada (%08lx)", (unsigned long)r); return false; }
			hasCtx = true;
			if (o.pvBuffer) {
				const bool ok = rawPut((char *)o.pvBuffer, (int)o.cbBuffer);
				FreeContextBuffer(o.pvBuffer);
				if (!ok) return false;
			}
			in.erase(0, i[1].BufferType == SECBUFFER_EXTRA ? in.size() - i[1].cbBuffer : in.size());
			if (r == SEC_E_OK) return QueryContextAttributesW(&ctx, SECPKG_ATTR_STREAM_SIZES, &sz) == SEC_E_OK;
			more = in.empty();
		}
	}
	bool open(const char *host, const char *port) { return dial(host, port) && shake(W(host)); }
	int get(char *b, int n)
	{
#ifdef FYW_MEDIR
		if (plain) return raw(b, n);
#endif
		for (;;) {
			if (!out.empty()) {
				n = std::min(n, (int)out.size());
				memcpy(b, out.data(), n);
				out.erase(0, n);
				return n;
			}
			if (!in.empty()) {
				SecBuffer q[4] = {{(ULONG)in.size(), SECBUFFER_DATA, in.data()}};
				SecBufferDesc d{SECBUFFER_VERSION, 4, q};
				const SECURITY_STATUS r = DecryptMessage(&ctx, &d, 0, nullptr);
				if (r == SEC_E_OK) {
					size_t left = 0;
					for (auto &k : q) if (k.BufferType == SECBUFFER_DATA) out.append((char *)k.pvBuffer, k.cbBuffer); else if (k.BufferType == SECBUFFER_EXTRA) left = k.cbBuffer;
					in.erase(0, in.size() - left);
					continue;
				}
				if (r != SEC_E_INCOMPLETE_MESSAGE) return 0; // o servidor encerrou, ou mexeram no caminho: conecta de novo
			}
			const int g = stop ? 0 : pull();
			if (g <= 0) return g;
		}
	}
	bool put(const std::string &t)
	{
#ifdef FYW_MEDIR
		if (plain) return rawPut(t.data(), (int)t.size());
#endif
		std::string m = std::string(sz.cbHeader, 0) + t + std::string(sz.cbTrailer, 0);
		char *p = m.data();
		SecBuffer q[4] = {{sz.cbHeader, SECBUFFER_STREAM_HEADER, p}, {(ULONG)t.size(), SECBUFFER_DATA, p + sz.cbHeader}, {sz.cbTrailer, SECBUFFER_STREAM_TRAILER, p + sz.cbHeader + t.size()}, {0, SECBUFFER_EMPTY, nullptr}};
		SecBufferDesc d{SECBUFFER_VERSION, 4, q};
		return EncryptMessage(&ctx, 0, &d, 0) == SEC_E_OK && rawPut(p, (int)(q[0].cbBuffer + q[1].cbBuffer + q[2].cbBuffer));
	}
	~Wire()
	{
		if (hasCtx) DeleteSecurityContext(&ctx);
		if (hasCred) FreeCredentialsHandle(&cred);
		if (s != INVALID_SOCKET) closesocket(s);
	}
#else
	void *tls = nullptr; // rede.cpp, com a libcurl do sistema
	bool open(const char *host, const char *port) { return (tls = PxTls(host, port, stop)) != nullptr; }
	int get(char *b, int n)
	{
#ifdef FYW_MEDIR
		if (plain) return raw(b, n);
#endif
		return PxTlsGet(tls, b, n, 300);
	}
	bool put(const std::string &t)
	{
#ifdef FYW_MEDIR
		if (plain) return rawPut(t.data(), (int)t.size());
#endif
		return PxTlsPut(tls, t.data(), (int)t.size());
	}
	~Wire()
	{
		if (tls) PxTlsEnd(tls);
		if (s != INVALID_SOCKET) closesocket(s);
	}
#endif
};
// O Windows só busca certos certificados quando um programa como este pede, e o motor da live só usa os que já estão no PC.
// Uma visita a cada servidor escolhido deixa tudo pronto antes da live. Se ela falhar (o PC ainda sem internet, um Wi-Fi com
// página de entrada), outra sai 30 segundos depois, até uma dar certo.
void LiveReady(bool twitch, bool youtube)
{
#ifdef _WIN32
	static std::atomic<bool> did[2]; // já foi, está lá ou esperando para voltar
	static const std::atomic<bool> never{false};
	const bool want[2] = {twitch, youtube};
	for (int i = 0; i < 2; i++) {
		if (!want[i] || did[i].exchange(true)) continue;
		std::thread([i] {
			WSADATA d;
			WSAStartup(MAKEWORD(2, 2), &d);
			if (Wire(never).open(i ? "a.rtmps.youtube.com" : "live.twitch.tv", "443")) return;
			blog(LOG_WARNING, "O servidor da live %d nao respondeu ao teste", i);
			Sleep(30000);
			did[i] = false;
		}).detach();
	}
#endif
}

// O estado na tela é o da conexão de agora: a que já saiu não muda mais nada.
static void StateSet(int s, const std::atomic<bool> &stop) { std::lock_guard<std::mutex> l(mx); if (!stop) state = s; }
static void Line(std::string l, Wire &w, HWND h)
{
	std::map<std::string, std::string> t;
	if (!l.empty() && l[0] == '@') {
		const size_t e = l.find(' ');
		if (e == l.npos) return;
		t = Tags(l.substr(1, e - 1));
		l.erase(0, e + 1);
	}
	// Num chat dividido com outro canal, o que é de lá não conta aqui.
	const bool ours = t["source-room-id"].empty() || t["source-room-id"] == t["room-id"];
	if (l.rfind("PING", 0) == 0) {
		w.put("PONG" + l.substr(4) + "\r\n");
		return;
	}
	// O comando é a palavra logo depois de quem mandou. Procurar na linha inteira deixava o texto de um espectador ("entra em tal
	// site 366 vagas") passar por comando: sumia do app e escapava do bot.
	const size_t c = l.find(' ') + 1, ex = l.find('!'), tx = l.find(" :", c);
	const std::string cmd = l.substr(c, l.find(' ', c) - c);
	if (cmd == "366") { StateSet(2, w.stop); PostMessageW(h, WM_CHAT, 0, 0); return; }
	if (cmd == "USERNOTICE") { if (ours) Notice(t, w.stop); PostMessageW(h, WM_CHAT, 0, 0); return; }
	if (cmd == "CLEARMSG") { ChatDrop(W(t["target-msg-id"])); PostMessageW(h, WM_CHAT, 0, 0); return; } // alguém apagou na Twitch: some daqui também
	if (cmd != "PRIVMSG" || l[0] != ':' || ex > c || tx == std::string::npos) return;
	{
		std::lock_guard<std::mutex> g(mx);
		if (w.stop) return;
		msgs.push_back({W(l.substr(1, ex - 1)), W(l.substr(tx + 2)), W(t["id"])});
		Trim(false);
		if (ours) {
			const std::string who = l.substr(1, ex - 1), bd = "," + t["badges"];
			fresh.push_back({W(who), W(t["display-name"].empty() ? who : t["display-name"]), W(l.substr(tx + 2)), W(t["id"]), W(t["room-id"]), bd.find(",broadcaster/") != bd.npos, t["mod"] == "1", bd.find(",vip/") != bd.npos, t["first-msg"] == "1"});
			if (fresh.size() > 300) fresh.pop_front();
			sum.msgs++;
			people.insert(who);
			if (t["mod"] == "1") mods.insert(who);
			if (const int b = atoi(t["bits"].c_str())) { sum.bits += b; EvPut({EV_BITS, W(t["display-name"].empty() ? who : t["display-name"]), b, L"", _time64(nullptr)}); }
		}
	}
	PostMessageW(h, WM_CHAT, 0, 0);
}

static void Run(std::shared_ptr<std::atomic<bool>> mine, std::string chan, HWND h)
{
	const std::atomic<bool> &quit = *mine;
	while (!quit) {
		StateSet(1, quit);
		{
			Wire w(quit);
			bool on;
#ifdef FYW_MEDIR
			if (const char *p = getenv("FYW_CHAT")) on = w.plain = w.dial("127.0.0.1", p); // nos testes, um chat de mentira
			else
#endif
				on = w.open("irc.chat.twitch.tv", "6697");
			if (on && w.put("NICK justinfan" + std::to_string(10000 + GetTickCount() % 80000) + "\r\nCAP REQ :twitch.tv/tags twitch.tv/commands\r\nJOIN #" + chan + "\r\n")) {
				std::string buf;
				char b[4096];
				ULONGLONG seen = GetTickCount64();
				while (!quit) {
					const int n = w.get(b, sizeof b);
					if (!n) break;
					if (n < 0) { if (GetTickCount64() - seen > 600000) break; continue; } // a Twitch dá sinal a cada 5 minutos: 10 sem nada, a conexão morreu (o PC dormiu)
					seen = GetTickCount64();
					buf.append(b, n);
					size_t e;
					while ((e = buf.find("\r\n")) != std::string::npos) {
						if (e) Line(buf.substr(0, e), w, h);
						buf.erase(0, e + 2);
					}
				}
			}
		}
		for (int i = 0; i < 25 && !quit; i++) Sleep(200);
	}
}

// Cada conexão tem o seu sinal de parar, e a janela nunca espera a antiga acabar: ela pode ficar uns 10 s presa num DNS que não
// responde, ou no Windows buscando um certificado. Com o sinal ligado ela não põe mais nada aqui, e sai sozinha quando se solta.
static std::shared_ptr<std::atomic<bool>> cur;
void ChatStop()
{
	std::lock_guard<std::mutex> l(mx);
	if (cur) *cur = true;
	state = 0;
}
void ChatConnect(const std::wstring &channel, HWND h)
{
	ChatStop();
	{
		std::lock_guard<std::mutex> g(mx);
		msgs.clear();
		fresh.clear();
	}
	// O nome do canal só tem letras, números e _: o resto (espaço, @, link) sai.
	std::string c;
	std::wstring in = channel;
	size_t sl = in.find_last_of(L'/');
	if (sl != std::wstring::npos) in = in.substr(sl + 1);
	for (wchar_t w : in)
		if (w < 128 && (isalnum(w) || w == L'_')) c += (char)tolower(w);
	if (c.empty()) return;
	static bool ws = false;
	if (!ws) {
		WSADATA d;
		ws = !WSAStartup(MAKEWORD(2, 2), &d);
	}
	cur = std::make_shared<std::atomic<bool>>(false);
	std::thread(Run, cur, c, h).detach();
}

// Como está a internet: de 5 em 5 segundos mede quanto demora para chegar no servidor da live.
static std::atomic<int> netMs{-1}, netBad{0};
static std::atomic<bool> netRun{false};
static std::atomic<ULONGLONG> netAsk{0}; // última vez que alguém olhou o medidor
static int NetTry(const wchar_t *host, const wchar_t *port)
{
	ADDRINFOW h{}, *r = nullptr;
	h.ai_family = AF_INET;
	h.ai_socktype = SOCK_STREAM;
	if (GetAddrInfoW(host, port, &h, &r) || !r) return -1;
	int ms = -1;
	SOCKET s = socket(r->ai_family, r->ai_socktype, r->ai_protocol);
	if (s != INVALID_SOCKET) {
		u_long nb = 1;
		ioctlsocket(s, FIONBIO, &nb);
		LARGE_INTEGER f, a, b;
		QueryPerformanceFrequency(&f);
		QueryPerformanceCounter(&a);
		connect(s, r->ai_addr, (int)r->ai_addrlen);
		fd_set w, e;
		FD_ZERO(&w); FD_SET(s, &w);
		FD_ZERO(&e); FD_SET(s, &e);
		timeval t{2, 0};
		if (select(0, nullptr, &w, &e, &t) > 0 && FD_ISSET(s, &w)) {
			QueryPerformanceCounter(&b);
			ms = (int)((b.QuadPart - a.QuadPart) * 1000 / f.QuadPart);
		}
		closesocket(s);
	}
	FreeAddrInfoW(r);
	return ms;
}
// Uma tentativa só, para saber se o servidor da live responde.
void NetProbe(const std::string &host, const std::string &port, std::shared_ptr<std::atomic<int>> to)
{
	std::thread([to, h = std::wstring(host.begin(), host.end()), p = std::wstring(port.begin(), port.end())] {
		WSADATA d;
		WSAStartup(MAKEWORD(2, 2), &d);
		int ms = NetTry(h.c_str(), p.c_str());
		if (ms < 0) ms = NetTry(h.c_str(), p.c_str());
		*to = ms < 0 ? -2 : ms;
	}).detach();
}
static std::atomic<float> netUp{0}, netDown{0};
// Soma o que passou pelas placas de rede de verdade desde a última vez.
static void NetCount()
{
	static ULONG64 in0, out0;
	static ULONGLONG t0;
	MIB_IF_TABLE2 *t = nullptr;
	if (GetIfTable2(&t) || !t) return;
	ULONG64 in = 0, out = 0;
	for (ULONG i = 0; i < t->NumEntries; i++) {
		const MIB_IF_ROW2 &r = t->Table[i];
		if (!r.InterfaceAndOperStatusFlags.HardwareInterface || r.InterfaceAndOperStatusFlags.FilterInterface || r.OperStatus != IfOperStatusUp) continue;
		in += r.InOctets;
		out += r.OutOctets;
	}
	FreeMibTable(t);
	const ULONGLONG now = GetTickCount64();
	if (t0 && now > t0 && in >= in0 && out >= out0) {
		netDown = (float)((in - in0) * 8.0 / (now - t0)) / 1000;
		netUp = (float)((out - out0) * 8.0 / (now - t0)) / 1000;
	}
	in0 = in; out0 = out; t0 = now;
}
void NetUse(float &up, float &down) { up = netUp; down = netDown; }
void NetWatch()
{
	netAsk = GetTickCount64();
	if (netRun.exchange(true)) return;
	std::thread([] {
		WSADATA d;
		WSAStartup(MAKEWORD(2, 2), &d);
		std::vector<int> last;
		for (;;) {
			// Medidor fora da tela: nenhuma conexão até ele voltar.
			if (GetTickCount64() - netAsk > 15000) { last.clear(); netMs = -1; netBad = 0; Sleep(500); continue; }
#ifdef FYW_MEDIR
			if (_wgetenv(L"FYW_REDE")) if (FILE *f = _wfopen(_wgetenv(L"FYW_REDE"), L"a")) { fprintf(f, "%llu\n", GetTickCount64()); fclose(f); }
#endif
			int ms = NetTry(L"live.twitch.tv", L"443");
			if (ms < 0) ms = NetTry(L"www.twitch.tv", L"443");
			last.push_back(ms);
			if (last.size() > 5) last.erase(last.begin());
			std::vector<int> ok;
			for (int v : last) if (v >= 0) ok.push_back(v);
			std::sort(ok.begin(), ok.end());
			netBad = (int)(last.size() - ok.size());
			netMs = ms < 0 && (last.size() < 2 || last[last.size() - 2] < 0) ? -2 : ok.empty() ? -1 : ok[ok.size() / 2];
			for (int i = 0; i < 5; i++) { NetCount(); Sleep(1000); }
		}
	}).detach();
}
int NetMs() { return netMs; }
int NetFails() { return netBad; }
