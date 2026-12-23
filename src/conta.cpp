// Entrar com a Twitch: a pessoa autoriza no navegador e o app recebe a chave da live e o nome do canal.
// Também troca o título e o jogo da live. A autorização fica neste PC, cifrada pelo Windows, e "Sair" a cancela na Twitch.
#include "engine.h"
#include <obs.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#include <algorithm>
#include <mutex>
#include <random>
#include <thread>
#pragma comment(lib, "winhttp.lib")

// Identifica o app na Twitch. Não é segredo.
static const char *CLIENT = "qg8qneivkav9nvhoadkf4y4s5novry";
static std::mutex mx;
static std::atomic<int> state{TW_IDLE};
static std::atomic<int> turn{0}; // cada tentativa tem um número: cancelar é passar para o próximo
static TwResult res;

int TwState() { return state; }
TwResult TwGet() { std::lock_guard<std::mutex> l(mx); return res; }

struct Http { HINTERNET h; ~Http() { if (h) WinHttpCloseHandle(h); } };
// Devolve o código da resposta, ou 0 se não conectou.
static int Req(const wchar_t *host, const std::wstring &path, const std::string *form, std::wstring head, std::string &out, const std::string *json = nullptr, const wchar_t *verb = nullptr)
{
	out.clear();
	INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
	DWORD flag = WINHTTP_FLAG_SECURE;
#ifdef FYW_MEDIR
	// Nos testes, uma Twitch de mentira neste mesmo PC.
	if (const wchar_t *p = _wgetenv(L"FYW_TWITCH")) { host = L"127.0.0.1"; port = (INTERNET_PORT)_wtoi(p); flag = 0; }
#endif
	Http s{WinHttpOpen(L"BeleroStream", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0)};
	if (!s.h) return 0;
	WinHttpSetTimeouts(s.h, 8000, 8000, 10000, 10000);
	Http c{WinHttpConnect(s.h, host, port, 0)};
	if (!c.h) return 0;
	Http r{WinHttpOpenRequest(c.h, verb ? verb : json ? L"PATCH" : form ? L"POST" : L"GET", path.c_str(), nullptr, nullptr, nullptr, flag)};
	if (!r.h) return 0;
	if (form) head += L"Content-Type: application/x-www-form-urlencoded\r\n";
	if (json) { head += L"Content-Type: application/json\r\n"; form = json; }
	DWORD n = form ? (DWORD)form->size() : 0, code = 0, sz = sizeof code;
	if (!WinHttpSendRequest(r.h, head.c_str(), (DWORD)-1, form ? (void *)form->data() : nullptr, n, n, 0) || !WinHttpReceiveResponse(r.h, nullptr)) return 0;
	WinHttpQueryHeaders(r.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &sz, nullptr);
	char b[4096];
	DWORD got = 0;
	while (out.size() < 1 << 22 && WinHttpReadData(r.h, b, sizeof b, &got) && got) out.append(b, got);
	return (int)code;
}
static int Call(const wchar_t *host, const std::wstring &path, const std::string *form, const std::string &token, std::string &out, const std::string *json = nullptr, const wchar_t *verb = nullptr)
{
	return Req(host, path, form, form ? L"" : L"Authorization: Bearer " + W(token) + L"\r\nClient-Id: " + W(CLIENT) + L"\r\n", out, json, verb);
}
int WebCall(const wchar_t *host, const std::wstring &path, const std::string *form, const std::wstring &head, std::string &out) { return Req(host, path, form, head, out); }
struct Json {
	obs_data_t *d;
	Json(const std::string &s) : d(obs_data_create_from_json(s.c_str())) {}
	~Json() { obs_data_release(d); }
	std::string str(const char *k) { return d ? obs_data_get_string(d, k) : ""; }
	int num(const char *k) { return d ? (int)obs_data_get_int(d, k) : 0; }
	// As respostas da Twitch vêm em "data", uma lista com um item.
	std::string first(const char *k, bool number = false)
	{
		std::string v;
		if (!d) return v;
		obs_data_array_t *a = obs_data_get_array(d, "data");
		if (a && obs_data_array_count(a)) {
			obs_data_t *i = obs_data_array_item(a, 0);
			v = number ? std::to_string(obs_data_get_int(i, k)) : obs_data_get_string(i, k);
			obs_data_release(i);
		}
		obs_data_array_release(a);
		return v;
	}
};
static std::string Esc(const std::string &s)
{
	std::string o;
	char b[4];
	for (unsigned char c : s) if (isalnum(c) || strchr("-_.~", c)) o += c; else { sprintf(b, "%%%02X", c); o += b; }
	return o;
}
static std::atomic<bool> chatWant{false};
void TwChat(bool want) { chatWant = want; }
static void Work(HWND h, int me, bool chat)
{
	auto end = [h, me](int s) { if (turn == me) { state = s; PostMessageW(h, WM_TWITCH, 0, 0); } };
	const std::string id = std::string("client_id=") + CLIENT, scope = "&scopes=" + Esc(std::string("channel:read:stream_key channel:manage:broadcast") + (chat ? " user:write:chat moderator:manage:chat_messages moderator:manage:chat_settings" : "")); // o chat só quando a pessoa liga o bot
	std::string out, form = id + scope, device, token, fresh;
	int wait, left;
	{
		int c = Call(L"id.twitch.tv", L"/oauth2/device", &form, "", out);
		Json j(out);
		device = j.str("device_code");
		wait = std::max(1, j.num("interval"));
		left = std::min(1800, std::max(60, j.num("expires_in")));
		std::string url = j.str("verification_uri");
		// Só abre endereço da própria Twitch.
		if (c != 200 || device.empty() || url.rfind("https://www.twitch.tv/", 0)) { blog(LOG_WARNING, "Twitch: nao comecou o login (%d)", c); end(TW_FAIL); return; }
		if (turn != me) return;
		{ std::lock_guard<std::mutex> l(mx); res = {}; res.code = W(j.str("user_code")); }
		if (!_wgetenv(L"FYW_DADOS")) ShellExecuteW(h, L"open", W(url).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		end(TW_WAIT);
	}
	form = id + scope + "&device_code=" + Esc(device) + "&grant_type=" + Esc("urn:ietf:params:oauth:grant-type:device_code");
	const ULONGLONG until = GetTickCount64() + left * 1000ull;
	while (token.empty()) {
		for (int i = 0; i < wait * 10 && turn == me; i++) Sleep(100);
		if (turn != me) return;
		if (GetTickCount64() > until) { end(TW_LATE); return; }
		int c = Call(L"id.twitch.tv", L"/oauth2/token", &form, "", out);
		if (c == 200) { Json j(out); token = j.str("access_token"); fresh = j.str("refresh_token"); if (token.empty()) { end(TW_FAIL); return; } }
		// Sem resposta é internet que piscou: tenta de novo.
		else if (c && c < 500 && c != 429 && Json(out).str("message") != "authorization_pending") { blog(LOG_WARNING, "Twitch: login recusado (%d)", c); end(TW_LATE); return; }
	}
	TwResult r;
	r.chat = chat;
	Call(L"api.twitch.tv", L"/helix/users", nullptr, token, out);
	std::string uid;
	{ Json j(out); uid = j.first("id"); r.login = W(j.first("login")); r.name = W(j.first("display_name")); }
	int c = uid.empty() ? 0 : Call(L"api.twitch.tv", L"/helix/streams/key?broadcaster_id=" + W(Esc(uid)), nullptr, token, out);
	r.key = W(Json(out).first("stream_key"));
	if (!uid.empty()) r.pass = W(uid + "\n" + token + "\n" + fresh);
	if (r.name.empty()) r.name = r.login;
	const bool good = c == 200 && !r.key.empty();
	if (!good) blog(LOG_WARNING, "Twitch: a chave nao veio (%d)", c);
	if (turn == me) { std::lock_guard<std::mutex> l(mx); res = r; }
	end(good ? TW_OK : TW_NOKEY);
}
// ---------- título e jogo da live ----------
static std::mutex passMx; // uma conversa por vez: a renovação só vale uma vez
static void Ask(HWND h, TwJob *j)
{
	std::lock_guard<std::mutex> l(passMx);
	// Dois pedidos na fila com a autorização vencida: o segundo usa a que o primeiro já renovou.
	static std::wstring oldPass, newPass;
	const std::wstring given = j->pass;
	if (!oldPass.empty() && given == oldPass) j->pass = newPass;
	j->ask = given;
	j->was = j->pass;
	std::string p = U8(j->pass), uid, token, fresh, out;
	size_t a = p.find('\n'), b = a == std::string::npos ? a : p.find('\n', a + 1);
	if (b != std::string::npos) { uid = p.substr(0, a); token = p.substr(a + 1, b - a - 1); fresh = p.substr(b + 1); }
	const std::wstring chan = L"/helix/channels?broadcaster_id=" + W(Esc(uid));
	std::string body;
	if (j->kind == TW_SEND) {
		obs_data_t *d = obs_data_create();
		if (!j->title.empty()) obs_data_set_string(d, "title", U8(j->title).c_str());
		if (!j->gameId.empty()) obs_data_set_string(d, "game_id", U8(j->gameId).c_str());
		body = obs_data_get_json(d);
		obs_data_release(d);
	}
	if (j->kind == TW_SAY) {
		obs_data_t *d = obs_data_create();
		obs_data_set_string(d, "broadcaster_id", uid.c_str());
		obs_data_set_string(d, "sender_id", uid.c_str());
		obs_data_set_string(d, "message", U8(j->title).c_str());
		body = obs_data_get_json(d);
		obs_data_release(d);
	}
	for (int go = 0; go < 2 && !token.empty(); go++) {
		j->code = j->kind == TW_FIND ? Call(L"api.twitch.tv", L"/helix/search/categories?first=12&query=" + W(Esc(U8(j->game))), nullptr, token, out)
			  : j->kind == TW_SAY  ? Call(L"api.twitch.tv", L"/helix/chat/messages", nullptr, token, out, &body, L"POST")
			  : j->kind == TW_DEL  ? Call(L"api.twitch.tv", L"/helix/moderation/chat?broadcaster_id=" + W(Esc(uid)) + L"&moderator_id=" + W(Esc(uid)) + L"&message_id=" + W(Esc(U8(j->gameId))), nullptr, token, out, nullptr, L"DELETE")
			  : j->kind == TW_MODE ? Call(L"api.twitch.tv", L"/helix/chat/settings?broadcaster_id=" + W(Esc(uid)) + L"&moderator_id=" + W(Esc(uid)), nullptr, token, out, j->pic.empty() ? nullptr : &j->pic, j->pic.empty() ? nullptr : L"PATCH")
			  : j->kind == TW_FACE ? Call(L"api.twitch.tv", L"/helix/users", nullptr, token, out)
			  : j->kind == TW_NOW  ? Call(L"api.twitch.tv", L"/helix/streams?user_id=" + W(Esc(uid)), nullptr, token, out)
					     : Call(L"api.twitch.tv", chan, nullptr, token, out, j->kind == TW_SEND ? &body : nullptr);
		if (j->code != 401 || go || fresh.empty()) break;
		// Venceu: tenta renovar sem pedir nada para a pessoa.
		std::string form = std::string("client_id=") + CLIENT + "&grant_type=refresh_token&refresh_token=" + Esc(fresh);
		if (const int c = Call(L"id.twitch.tv", L"/oauth2/token", &form, "", out); c != 200) { if (!c || c >= 500) j->code = c; break; } // internet que piscou não é autorização negada
		Json q(out);
		token = q.str("access_token");
		fresh = q.str("refresh_token");
		j->pass = W(uid + "\n" + token + "\n" + fresh);
		oldPass = given;
		newPass = j->pass;
	}
	if (token.empty()) j->code = 401;
	if (j->code == 200) {
		Json q(out);
		if (j->kind == TW_READ) { j->title = W(q.first("title")); j->game = W(q.first("game_name")); }
		else if (j->kind == TW_SAY) {
			obs_data_array_t *v = obs_data_get_array(q.d, "data");
			obs_data_t *d = obs_data_array_item(v, 0);
			j->view = d && obs_data_get_bool(d, "is_sent");
			obs_data_release(d);
			obs_data_array_release(v);
		}
		else if (j->kind == TW_MODE) {
			obs_data_array_t *v = obs_data_get_array(q.d, "data");
			obs_data_t *d = obs_data_array_item(v, 0);
			if (d) {
				j->slow = obs_data_get_bool(d, "slow_mode") ? (int)obs_data_get_int(d, "slow_mode_wait_time") : 0;
				j->folOnly = obs_data_get_bool(d, "follower_mode"); j->subOnly = obs_data_get_bool(d, "subscriber_mode"); j->emotes = obs_data_get_bool(d, "emote_mode");
			} else j->code = 0;
			obs_data_release(d);
			obs_data_array_release(v);
		}
		else if (j->kind == TW_FACE) {
			// A foto mora no servidor de imagens da Twitch. Só busca lá, e sem mandar a autorização da pessoa.
			const std::string u = q.first("profile_image_url"), own = "https://static-cdn.jtvnw.net/";
			if (u.rfind(own, 0) || u.size() > 400 || Req(L"static-cdn.jtvnw.net", W(u.substr(own.size() - 1)), nullptr, L"", j->pic) != 200) j->pic.clear();
		}
		else if (j->kind == TW_NOW) {
			const std::string v = q.first("viewer_count", true);
			j->view = v.empty() ? -1 : atoi(v.c_str());
			std::string more;
			if (Call(L"api.twitch.tv", L"/helix/channels/followers?first=1&broadcaster_id=" + W(Esc(uid)), nullptr, token, more) == 200) j->fol = Json(more).num("total");
		} else if (obs_data_array_t *v = obs_data_get_array(q.d, "data")) {
			for (size_t i = 0; i < obs_data_array_count(v); i++) {
				obs_data_t *d = obs_data_array_item(v, i);
				j->found.push_back({W(obs_data_get_string(d, "id")), W(obs_data_get_string(d, "name"))});
				obs_data_release(d);
			}
			obs_data_array_release(v);
		}
	} else if (j->code != 204 && j->kind != TW_NOW && j->kind != TW_FACE) blog(LOG_WARNING, "Twitch: pedido %d recusado (%d)", j->kind, j->code);
	if (!PostMessageW(h, WM_TWITCH, 1, (LPARAM)j)) delete j;
}
void TwAsk(HWND h, const TwJob &j) { std::thread(Ask, h, new TwJob(j)).detach(); }
void TwLeave(const std::wstring &pass)
{
	std::string p = U8(pass);
	size_t a = p.find('\n'), b = a == std::string::npos ? a : p.find('\n', a + 1);
	if (b == std::string::npos) return;
	std::thread([t = p.substr(a + 1, b - a - 1)] {
		std::string out, form = std::string("client_id=") + CLIENT + "&token=" + Esc(t);
		Call(L"id.twitch.tv", L"/oauth2/revoke", &form, "", out);
	}).detach();
}
void TwStop()
{
	turn++;
	state = TW_IDLE;
	std::lock_guard<std::mutex> l(mx);
	res = {};
}
void TwStart(HWND h)
{
	TwStop();
	state = TW_OPEN;
	std::thread(Work, h, (int)turn, (bool)chatWant).detach();
}

// ---------- Google ----------
// Entrar com o Google serve só para o nome e a foto. A pessoa autoriza no navegador dela, e a resposta volta por um endereço
// deste mesmo PC (127.0.0.1). O app lê o nome e a foto uma vez e joga a autorização fora: nada fica guardado além dos dois.
// O número do app no Google entra na hora de montar (CMake: GOOGLE_ID e GOOGLE_CHAVE). Sem ele, o botão não aparece.
#ifndef GOOGLE_ID
#define GOOGLE_ID ""
#endif
#ifndef GOOGLE_CHAVE
#define GOOGLE_CHAVE ""
#endif
static std::string GoId()
{
#ifdef FYW_MEDIR
	if (_wgetenv(L"FYW_GOOGLE")) return "teste.apps.googleusercontent.com";
#endif
	return GOOGLE_ID;
}
static std::atomic<int> goTurn{0};
static std::atomic<bool> goOn{false};
bool GoReady() { return !GoId().empty(); }
bool GoBusy() { return goOn; }
void GoStop() { goTurn++; goOn = false; }
static std::string B64(const unsigned char *d, size_t n) // o base64 dos endereços, sem o = do fim
{
	static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
	std::string o;
	unsigned v = 0;
	int bits = 0;
	for (size_t i = 0; i < n; i++) { v = v << 8 | d[i]; for (bits += 8; bits >= 6;) { bits -= 6; o += T[v >> bits & 63]; } }
	if (bits) o += T[v << (6 - bits) & 63];
	return o;
}
static std::string UnB64(const std::string &s)
{
	std::string o;
	unsigned v = 0;
	int bits = 0;
	for (char c : s) {
		const int k = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '-' || c == '+' ? 62 : c == '_' || c == '/' ? 63 : -1;
		if (k < 0) break;
		v = v << 6 | k;
		if ((bits += 6) >= 8) { bits -= 8; o += (char)(v >> bits & 255); }
	}
	return o;
}
static std::string Sha256(std::string m)
{
	static const unsigned K[64] = {
		0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
		0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
		0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
		0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
	unsigned h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
	const unsigned long long n = m.size() * 8ull;
	m += (char)0x80;
	while (m.size() % 64 != 56) m += (char)0;
	for (int i = 7; i >= 0; i--) m += (char)(n >> i * 8 & 255);
	auto r = [](unsigned x, int k) { return x >> k | x << (32 - k); };
	for (size_t b = 0; b < m.size(); b += 64) {
		unsigned w[64], v[8];
		for (int i = 0; i < 16; i++) { const unsigned char *q = (const unsigned char *)&m[b + i * 4]; w[i] = q[0] << 24 | q[1] << 16 | q[2] << 8 | q[3]; }
		for (int i = 16; i < 64; i++) w[i] = w[i - 16] + w[i - 7] + (r(w[i - 15], 7) ^ r(w[i - 15], 18) ^ w[i - 15] >> 3) + (r(w[i - 2], 17) ^ r(w[i - 2], 19) ^ w[i - 2] >> 10);
		for (int i = 0; i < 8; i++) v[i] = h[i];
		for (int i = 0; i < 64; i++) {
			const unsigned a = v[7] + (r(v[4], 6) ^ r(v[4], 11) ^ r(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
			const unsigned c = (r(v[0], 2) ^ r(v[0], 13) ^ r(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
			for (int k = 7; k; k--) v[k] = v[k - 1];
			v[4] += a;
			v[0] = a + c;
		}
		for (int i = 0; i < 8; i++) h[i] += v[i];
	}
	std::string o;
	for (unsigned x : h) for (int i = 3; i >= 0; i--) o += (char)(x >> i * 8 & 255);
	return o;
}
static std::string Dice() // 32 bytes sorteados pelo sistema
{
	std::random_device d;
	unsigned char b[32];
	for (int i = 0; i < 32; i += 4) { const unsigned v = d(); memcpy(b + i, &v, 4); }
	return B64(b, 32);
}
static std::string UnEsc(const std::string &s)
{
	std::string o;
	for (size_t i = 0; i < s.size(); i++) {
		if (s[i] == '%' && i + 2 < s.size() && isxdigit((unsigned char)s[i + 1]) && isxdigit((unsigned char)s[i + 2])) { o += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; }
		else o += s[i] == '+' ? ' ' : s[i];
	}
	return o;
}
// Um valor do endereço que o navegador trouxe de volta: /?code=...&state=...
static std::string Arg(const std::string &path, const std::string &name)
{
	size_t a = path.find('?');
	while (a != path.npos) {
		const size_t b = path.find('&', ++a);
		if (!path.compare(a, name.size() + 1, name + "=")) return UnEsc(path.substr(a + name.size() + 1, b == path.npos ? b : b - a - name.size() - 1));
		a = b;
	}
	return "";
}
static void GoWork(HWND h, int me, std::string page)
{
	auto end = [&](GoResult r) {
		if (goTurn != me) return;
		goOn = false;
		GoResult *p = new GoResult(std::move(r));
		if (!PostMessageW(h, WM_TWITCH, 2, (LPARAM)p)) delete p;
	};
	WSADATA wd;
	const bool ws = !WSAStartup(MAKEWORD(2, 2), &wd);
	struct Sock { SOCKET s; bool ws; ~Sock() { if (s != INVALID_SOCKET) closesocket(s); if (ws) WSACleanup(); } } L{socket(AF_INET, SOCK_STREAM, 0), ws};
	sockaddr_in at{};
	at.sin_family = AF_INET;
	at.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // só este PC alcança
	socklen_t len = sizeof at;
	if (L.s == INVALID_SOCKET || bind(L.s, (sockaddr *)&at, sizeof at) || listen(L.s, 4) || getsockname(L.s, (sockaddr *)&at, &len)) { blog(LOG_WARNING, "Google: a volta do navegador nao abriu"); end({GO_FAIL}); return; }
	const std::string back = "http://127.0.0.1:" + std::to_string(ntohs(at.sin_port)), pass = Dice(), state = Dice(), sum = Sha256(pass);
	const std::string url = "https://accounts.google.com/o/oauth2/v2/auth?response_type=code&scope=openid%20profile&prompt=select_account&code_challenge_method=S256&client_id=" + Esc(GoId()) +
		"&redirect_uri=" + Esc(back) + "&state=" + state + "&code_challenge=" + B64((const unsigned char *)sum.data(), sum.size());
#ifdef FYW_MEDIR
	if (const wchar_t *f = _wgetenv(L"FYW_GOOGLE")) { if (FILE *o = _wfopen(f, L"wb")) { fwrite(url.data(), 1, url.size(), o); fclose(o); } } else
#endif
	if (!_wgetenv(L"FYW_DADOS")) ShellExecuteW(h, L"open", W(url).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	std::string code;
	const ULONGLONG until = GetTickCount64() + 300000;
	while (code.empty()) {
		if (goTurn != me) return;
		if (GetTickCount64() > until) { end({GO_LATE}); return; }
		fd_set q;
		FD_ZERO(&q); FD_SET(L.s, &q);
		timeval tv{0, 200000};
		if (select((int)L.s + 1, &q, nullptr, nullptr, &tv) <= 0) continue;
		const SOCKET c = accept(L.s, nullptr, nullptr);
		if (c == INVALID_SOCKET) continue;
		// O navegador às vezes abre uma conexão à toa: quem não falar em 2 segundos sai da frente.
		std::string in;
		char b[2048];
		for (const ULONGLONG t = GetTickCount64() + 2000; in.find("\r\n\r\n") == in.npos && in.size() < 16384 && GetTickCount64() < t && goTurn == me;) {
			FD_ZERO(&q); FD_SET(c, &q);
			tv = {0, 100000};
			if (select((int)c + 1, &q, nullptr, nullptr, &tv) <= 0) continue;
			const int n = recv(c, b, sizeof b, 0);
			if (n <= 0) break;
			in.append(b, n);
		}
		const size_t e = in.find(' ', 4);
		const std::string path = !in.compare(0, 4, "GET ") && e != in.npos ? in.substr(4, e - 4) : "";
		const bool mine = !path.compare(0, 2, "/?") && Arg(path, "state") == state; // só vale a volta deste pedido
		const std::string body = mine ? page : "", out = std::string(mine ? "HTTP/1.1 200 OK" : "HTTP/1.1 404 Not Found") + "\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nConnection: close\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
		send(c, out.data(), (int)out.size(), 0);
		shutdown(c, SD_SEND);
		closesocket(c);
		if (!mine) continue;
		code = Arg(path, "code");
		if (code.empty()) { end({GO_NO}); return; } // a pessoa não quis autorizar
	}
	std::string form = "grant_type=authorization_code&code=" + Esc(code) + "&client_id=" + Esc(GoId()) + "&code_verifier=" + pass + "&redirect_uri=" + Esc(back), out;
	if (*GOOGLE_CHAVE) form += "&client_secret=" + Esc(GOOGLE_CHAVE);
	const int c = Req(L"oauth2.googleapis.com", L"/token", &form, L"", out);
	GoResult r;
	r.state = GO_FAIL;
	std::string pic;
	if (c == 200) {
		// O cartão vem direto do Google, por conexão segura: basta conferir se é para este app.
		const std::string t = Json(out).str("id_token");
		const size_t a = t.find('.'), z = a == t.npos ? a : t.find('.', a + 1);
		if (z != t.npos) {
			Json j(UnB64(t.substr(a + 1, z - a - 1)));
			if (j.str("aud") == GoId()) { r.name = W(j.str("name")); pic = j.str("picture"); r.state = GO_OK; }
		}
	}
	if (r.state != GO_OK) { blog(LOG_WARNING, "Google: login recusado (%d)", c); end(r); return; }
	// A foto só é buscada no servidor de fotos do Google, e sem mandar nada da pessoa.
	const std::string own = "https://lh3.googleusercontent.com/";
	if (!pic.rfind(own, 0) && pic.size() < 1000) {
		if (const size_t k = pic.rfind("=s"); k != pic.npos && pic.size() - k < 12) pic.replace(k, pic.npos, "=s256-c");
		if (Req(L"lh3.googleusercontent.com", W(pic.substr(own.size() - 1)), nullptr, L"", r.pic) != 200) r.pic.clear();
	}
	end(r);
}
void GoStart(HWND h, const std::string &page)
{
	GoStop();
	goOn = true;
	std::thread(GoWork, h, (int)goTurn, page).detach();
}

// ---------- versão nova ----------
#include "versao.h"
#ifdef _WIN32
#include <bcrypt.h>
#pragma comment(lib, "bcrypt")
static const char *VER_FILE = "-Windows.exe";
#elif defined(__APPLE__)
static const char *VER_FILE = "-mac-arm64.dmg";
#else
static const char *VER_FILE = "_amd64.deb";
#endif
std::atomic<int> verPart{0};
static long long VerNum(const char *s)
{
	int a = 0, b = 0, c = 0;
	return sscanf(*s == 'v' ? s + 1 : s, "%d.%d.%d", &a, &b, &c) < 2 ? 0 : a * 1000000ll + b * 1000 + c;
}
void VerCheck(HWND h, bool asked)
{
	std::thread([h, asked] {
		std::string out;
		NewVer *n = new NewVer;
		const int code = Req(L"api.github.com", L"/repos/dragaorj/belero-stream-app/releases?per_page=10", nullptr, L"Accept: application/vnd.github+json\r\n", out);
		long long best = VerNum(VERSAO);
		Json all("{\"r\":" + (code == 200 ? out : "[]") + "}");
		static const std::string own = "https://github.com/dragaorj/belero-stream-app/releases/download/"; // só daqui
		if (obs_data_array_t *r = all.d ? obs_data_get_array(all.d, "r") : nullptr) {
			for (size_t i = 0; i < obs_data_array_count(r); i++) {
				obs_data_t *v = obs_data_array_item(r, i);
				const std::string tag = obs_data_get_string(v, "tag_name");
				if (obs_data_array_t *as = !obs_data_get_bool(v, "draft") && VerNum(tag.c_str()) > best ? obs_data_get_array(v, "assets") : nullptr) {
					for (size_t k = 0; k < obs_data_array_count(as); k++) {
						obs_data_t *f = obs_data_array_item(as, k);
						const std::string name = obs_data_get_string(f, "name"), url = obs_data_get_string(f, "browser_download_url"), sha = obs_data_get_string(f, "digest");
						const size_t e = strlen(VER_FILE);
						// Sem a conferência que o GitHub publica junto, a versão não é oferecida.
						if (name.size() > e && !name.compare(name.size() - e, e, VER_FILE) && !url.rfind(own, 0) && url.find("..") == url.npos && sha.size() == 71 && !sha.rfind("sha256:", 0)) {
							best = VerNum(tag.c_str());
							*n = {W(tag.substr(tag[0] == 'v')), W(url), sha.substr(7), obs_data_get_int(f, "size")};
						}
						obs_data_release(f);
					}
					obs_data_array_release(as);
				}
				obs_data_release(v);
			}
			obs_data_array_release(r);
		}
		if (n->v.empty() && !asked) { delete n; return; }
		if (code != 200) n->size = -1; // não deu para perguntar
		if (!PostMessageW(h, WM_TWITCH, 3, (LPARAM)n)) delete n;
	}).detach();
}
#ifdef _WIN32
// Baixa para um arquivo provisório e só dá o nome certo depois de conferir o tamanho e a soma.
static bool VerPull(const NewVer &n, const std::wstring &file)
{
	const std::wstring part = file + L".parte";
	URL_COMPONENTS u{sizeof u};
	wchar_t host[256] = {}, path[2048] = {};
	u.lpszHostName = host; u.dwHostNameLength = 256; u.lpszUrlPath = path; u.dwUrlPathLength = 2048;
	if (!WinHttpCrackUrl(n.url.c_str(), 0, 0, &u)) return false;
	INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
	DWORD flag = WINHTTP_FLAG_SECURE;
#ifdef FYW_MEDIR
	if (const wchar_t *p = _wgetenv(L"FYW_TWITCH")) { wcscpy_s(host, L"127.0.0.1"); port = (INTERNET_PORT)_wtoi(p); flag = 0; }
#endif
	Http s{WinHttpOpen(L"BeleroStream", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0)};
	if (!s.h) return false;
	WinHttpSetTimeouts(s.h, 8000, 8000, 20000, 20000);
	Http c{WinHttpConnect(s.h, host, port, 0)};
	Http r{c.h ? WinHttpOpenRequest(c.h, L"GET", path, nullptr, nullptr, nullptr, flag) : nullptr};
	DWORD code = 0, sz = sizeof code;
	if (!r.h || !WinHttpSendRequest(r.h, nullptr, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(r.h, nullptr)) return false;
	WinHttpQueryHeaders(r.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &sz, nullptr);
	FILE *f = code == 200 ? _wfopen(part.c_str(), L"wb") : nullptr;
	if (!f) return false;
	BCRYPT_ALG_HANDLE alg = nullptr;
	BCRYPT_HASH_HANDLE hash = nullptr;
	bool ok = !BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) && !BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0);
	std::vector<char> b(1 << 16);
	long long at = 0;
	for (DWORD got = 0; ok; at += got) {
		if (!WinHttpReadData(r.h, b.data(), (DWORD)b.size(), &got)) { ok = false; break; }
		if (!got) break;
		ok = at + got <= n.size && fwrite(b.data(), 1, got, f) == got && !BCryptHashData(hash, (PUCHAR)b.data(), got, 0);
		verPart = (int)((at + got) * 1000 / std::max(1ll, n.size));
	}
	unsigned char sum[32] = {};
	ok = ok && at == n.size && !BCryptFinishHash(hash, sum, 32, 0);
	if (hash) BCryptDestroyHash(hash);
	if (alg) BCryptCloseAlgorithmProvider(alg, 0);
	ok = !fclose(f) && ok;
	std::string hex;
	for (unsigned char q : sum) { char t[3]; sprintf(t, "%02x", q); hex += t; }
	if (ok && hex != n.sha) { blog(LOG_WARNING, "Versao nova: o arquivo baixado nao confere"); ok = false; }
	if (!ok || !MoveFileExW(part.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING)) { DeleteFileW(part.c_str()); return false; }
	return true;
}
void VerGet(HWND h, const NewVer &n, const std::wstring &file)
{
	verPart = 0;
	std::thread([h, n, file] { PostMessageW(h, WM_TWITCH, 4, VerPull(n, file)); }).detach();
}
#endif
