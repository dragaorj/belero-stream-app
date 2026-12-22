// Chat da Twitch só para leitura: entra como visitante, sem login e de graça.
#include "engine.h"
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <netioapi.h>
#pragma comment(lib, "iphlpapi.lib")
#include <algorithm>
#include <atomic>
#include <deque>
#include <ctime>
#include <map>
#include <mutex>
#include <set>
#include <thread>

static std::mutex mx;
static std::deque<ChatMsg> msgs;
static std::thread th;
static std::atomic<bool> quit{false};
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
static void Notice(std::map<std::string, std::string> &t)
{
	const std::string id = t["msg-id"];
	const std::wstring who = W(t["display-name"].empty() ? t["login"] : t["display-name"]);
	const long long now = _time64(nullptr);
	std::lock_guard<std::mutex> g(mx);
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

static void Line(std::string l, SOCKET s, HWND h)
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
		std::string p = "PONG" + l.substr(4) + "\r\n";
		send(s, p.c_str(), (int)p.size(), 0);
		return;
	}
	if (l.find(" 366 ") != std::string::npos) { state = 2; PostMessageW(h, WM_CHAT, 0, 0); return; }
	if (l.find(" USERNOTICE #") != std::string::npos) { if (ours) Notice(t); PostMessageW(h, WM_CHAT, 0, 0); return; }
	if (l.find(" CLEARMSG #") != std::string::npos) { ChatDrop(W(t["target-msg-id"])); PostMessageW(h, WM_CHAT, 0, 0); return; } // alguém apagou na Twitch: some daqui também
	size_t pm = l.find(" PRIVMSG #");
	if (pm == std::string::npos || l[0] != ':') return;
	size_t ex = l.find('!'), tx = l.find(" :", pm);
	if (ex == std::string::npos || ex > pm || tx == std::string::npos) return;
	{
		std::lock_guard<std::mutex> g(mx);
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

static void Run(std::string chan, HWND h)
{
	while (!quit) {
		state = 1;
		addrinfo hint{}, *res = nullptr;
		hint.ai_socktype = SOCK_STREAM;
		SOCKET s = INVALID_SOCKET;
		const char *host = "irc.chat.twitch.tv", *port = "6667";
#ifdef FYW_MEDIR
		if (const char *p = getenv("FYW_CHAT")) { host = "127.0.0.1"; port = p; } // nos testes, um chat de mentira
#endif
		if (!getaddrinfo(host, port, &hint, &res)) {
			for (addrinfo *a = res; a; a = a->ai_next) {
				s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
				if (s == INVALID_SOCKET) continue;
				if (!connect(s, a->ai_addr, (int)a->ai_addrlen)) break;
				closesocket(s);
				s = INVALID_SOCKET;
			}
			freeaddrinfo(res);
		}
		if (s != INVALID_SOCKET) {
			DWORD ms = 300;
			setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&ms, sizeof ms);
			std::string hi = "NICK justinfan" + std::to_string(10000 + GetTickCount() % 80000) + "\r\nCAP REQ :twitch.tv/tags twitch.tv/commands\r\nJOIN #" +
					 chan + "\r\n";
			send(s, hi.c_str(), (int)hi.size(), 0);
			std::string buf;
			char b[4096];
			while (!quit) {
				int n = recv(s, b, sizeof b, 0);
				if (n == 0 || (n < 0 && WSAGetLastError() != WSAETIMEDOUT)) break;
				if (n < 0) continue;
				buf.append(b, n);
				size_t e;
				while ((e = buf.find("\r\n")) != std::string::npos) {
					if (e) Line(buf.substr(0, e), s, h);
					buf.erase(0, e + 2);
				}
			}
			closesocket(s);
		}
		for (int i = 0; i < 25 && !quit; i++) Sleep(200);
	}
	state = 0;
}

void ChatStop()
{
	quit = true;
	if (th.joinable()) th.join();
	quit = false;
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
	th = std::thread(Run, c, h);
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
			int ms = NetTry(L"live.twitch.tv", L"1935");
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
