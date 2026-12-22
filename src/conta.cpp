// Entrar com a Twitch: a pessoa autoriza no navegador e o app recebe a chave da live e o nome do canal.
// Também troca o título e o jogo da live. A autorização fica neste PC, cifrada pelo Windows, e "Sair" a cancela na Twitch.
#include "engine.h"
#include <obs.h>
#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#include <algorithm>
#include <mutex>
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
