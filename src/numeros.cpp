// Números que vêm de fora da Twitch: LivePix e YouTube. Só leitura, com a chave da própria pessoa.
#include "engine.h"
#include <obs.h>
#include <windows.h>
#include <algorithm>
#include <ctime>
#include <mutex>
#include <set>
#include <thread>

static std::mutex mx;
static NumSum sum;
static std::wstring keys[4];
static long long since = _time64(nullptr);
static int era; // muda quando uma live começa: o que estava a caminho não conta mais
static std::atomic<bool> want{false};

NumSum NumGet() { std::lock_guard<std::mutex> l(mx); return sum; }
void NumWant(bool on) { want = on; }
void NumZero(long long at)
{
	std::lock_guard<std::mutex> l(mx);
	since = at;
	era++;
	sum.pixN = sum.scN = sum.members = 0;
	sum.pixCents = 0;
	sum.scSum = 0;
}

struct Obj {
	obs_data_t *d;
	Obj(obs_data_t *q) : d(q) {}
	Obj(const std::string &s) : d(obs_data_create_from_json(s.c_str())) {}
	Obj(const Obj &) = delete;
	~Obj() { obs_data_release(d); }
	std::string s(const char *k) const { return d ? obs_data_get_string(d, k) : ""; }
	long long n(const char *k) const { return d ? obs_data_get_int(d, k) : 0; }
	bool has(const char *k) const { return d && obs_data_has_user_value(d, k); }
	Obj o(const char *k) const { return Obj(d ? obs_data_get_obj(d, k) : nullptr); }
	template<class F> int each(const char *k, F f) const
	{
		obs_data_array_t *a = d ? obs_data_get_array(d, k) : nullptr;
		const int c = a ? (int)obs_data_array_count(a) : 0;
		for (int i = 0; i < c; i++) { Obj q(obs_data_array_item(a, i)); f(q); }
		obs_data_array_release(a);
		return c;
	}
};
// "2026-12-21T18:00:05.123Z" ou com -03:00 no fim.
static long long When(const std::string &t)
{
	tm q{};
	if (sscanf(t.c_str(), "%d-%d-%dT%d:%d:%d", &q.tm_year, &q.tm_mon, &q.tm_mday, &q.tm_hour, &q.tm_min, &q.tm_sec) != 6) return 0;
	q.tm_year -= 1900;
	q.tm_mon--;
	long long v = _mkgmtime64(&q);
	const size_t z = t.find_last_of("+-");
	int h = 0, m = 0;
	if (z != t.npos && z > 18 && sscanf(t.c_str() + z + 1, "%d:%d", &h, &m) >= 1) v -= (t[z] == '-' ? -1 : 1) * (h * 3600 + m * 60);
	return v;
}
static std::string Safe(const std::string &s)
{
	std::string o;
	char b[4];
	for (unsigned char c : s) if (isalnum(c) || (c && strchr("-_.~", c))) o += c; else { sprintf(b, "%%%02X", c); o += b; }
	return o;
}
static int Bad(int c) { return c && c < 500 && c != 429 ? 3 : 4; }

// ---------- LivePix ----------
static std::string pixTok;
static ULONGLONG pixTill;
static std::set<std::string> pixSeen;
static int Pix(const std::string &id, const std::string &key, long long from, int my, HWND h)
{
	std::string out;
	if (pixTok.empty() || GetTickCount64() > pixTill) {
		const std::string form = "grant_type=client_credentials&client_id=" + Safe(id) + "&client_secret=" + Safe(key) + "&scope=messages%3Aread";
		const int c = WebCall(L"oauth.livepix.gg", L"/oauth2/token", &form, L"", out);
		Obj j(out);
		pixTok = j.s("access_token");
		if (c != 200 || pixTok.empty()) { pixTok.clear(); blog(LOG_WARNING, "LivePix: nao entrou (%d)", c); return Bad(c); }
		pixTill = GetTickCount64() + (ULONGLONG)std::max(60LL, j.n("expires_in") - 120) * 1000;
	}
	for (int page = 1; page <= 10; page++) {
		const int c = WebCall(L"api.livepix.gg", L"/v2/messages?limit=100&page=" + std::to_wstring(page), nullptr, L"Authorization: Bearer " + W(pixTok) + L"\r\n", out);
		if (c == 401) pixTok.clear();
		if (c != 200) { blog(LOG_WARNING, "LivePix: mensagens recusadas (%d)", c); return Bad(c); }
		int fresh = 0;
		const int all = Obj(out).each("data", [&](Obj &q) {
			const long long at = When(q.s("createdAt"));
			if (at < from || !pixSeen.insert(q.s("id")).second) return;
			const long long cents = q.n("amount");
			const std::string cur = q.s("currency");
			std::lock_guard<std::mutex> l(mx);
			if (my != era) return;
			fresh++;
			sum.pixN++;
			if (cur == "BRL" || cur.empty()) sum.pixCents += cents;
			EvAdd({EV_PIX, W(q.s("username")), (int)cents, W(q.s("message")), at});
		});
		if (fresh) PostMessageW(h, WM_CHAT, 0, 0);
		if (all < 100 || !fresh) break;
	}
	return 2;
}

// ---------- YouTube ----------
static std::string ytList, ytVid, ytChat, ytPage;
static ULONGLONG ytVidAt, ytChatAt;
static std::set<std::string> ytSeen;
static int Tube(const std::wstring &chan, const std::wstring &key, long long from, int my, HWND h)
{
	const std::wstring head = L"X-goog-api-key: " + key + L"\r\n";
	const wchar_t *HOST = L"www.googleapis.com";
	std::string out;
	const ULONGLONG now = GetTickCount64();
	if (now >= ytVidAt) {
		ytVidAt = now + 60000;
		std::string ids = ytVid, in = U8(chan);
		if (ids.empty()) {
			size_t v = in.find("watch?v="), n = 8;
			if (v == in.npos) { v = in.find("youtu.be/"); n = 9; }
			if (v == in.npos) { v = in.find("/live/"); n = 6; }
			if (v != in.npos) ids = Safe(in.substr(v + n, 11));
		}
		if (ids.empty() && ytList.empty()) {
			const size_t sl = in.find_last_of('/');
			if (sl != in.npos) in = in.substr(sl + 1);
			if (in.size() == 24 && !in.compare(0, 2, "UC")) ytList = "UU" + in.substr(2);
			else {
				if (!in.empty() && in[0] == '@') in.erase(0, 1);
				const int c = WebCall(HOST, L"/youtube/v3/channels?part=contentDetails&forHandle=" + W(Safe(in)), nullptr, head, out);
				if (c != 200) { blog(LOG_WARNING, "YouTube: canal recusado (%d)", c); return Bad(c); }
				Obj(out).each("items", [&](Obj &q) { ytList = q.o("contentDetails").o("relatedPlaylists").s("uploads"); });
				if (ytList.empty()) return 6;
			}
		}
		if (ids.empty()) {
			const int c = WebCall(HOST, L"/youtube/v3/playlistItems?part=contentDetails&maxResults=10&playlistId=" + W(Safe(ytList)), nullptr, head, out);
			if (c != 200) return Bad(c);
			Obj(out).each("items", [&](Obj &q) { ids += (ids.empty() ? "" : "%2C") + Safe(q.o("contentDetails").s("videoId")); });
			if (ids.empty()) return 5;
		}
		const int c = WebCall(HOST, L"/youtube/v3/videos?part=liveStreamingDetails&id=" + W(ids), nullptr, head, out);
		if (c != 200) return Bad(c);
		std::string vid, chat;
		int view = -1;
		Obj(out).each("items", [&](Obj &q) {
			Obj d = q.o("liveStreamingDetails");
			if (!vid.empty() || d.s("activeLiveChatId").empty() || !d.s("actualEndTime").empty()) return;
			vid = q.s("id");
			chat = d.s("activeLiveChatId");
			view = d.has("concurrentViewers") ? atoi(d.s("concurrentViewers").c_str()) : -1;
		});
		if (chat != ytChat) { ytPage.clear(); ytChatAt = 0; }
		ytVid = vid;
		ytChat = chat;
		std::lock_guard<std::mutex> l(mx);
		if (my == era) sum.ytView = view;
	}
	if (ytChat.empty()) return 5;
	if (now >= ytChatAt) {
		const int c = WebCall(HOST, L"/youtube/v3/liveChat/messages?part=id,snippet,authorDetails&maxResults=200&liveChatId=" + W(Safe(ytChat)) + (ytPage.empty() ? L"" : L"&pageToken=" + W(Safe(ytPage))), nullptr, head, out);
		if (c == 404 || c == 400) { ytVid.clear(); ytPage.clear(); ytChatAt = now + 15000; return 5; } // o chat fechou: procura de novo
		if (c != 200) { ytChatAt = now + 30000; return Bad(c); }
		Obj j(out);
		ytPage = j.s("nextPageToken");
		// A cota de graça é de 10 mil por dia e cada leitura gasta 5: de 15 em 15 segundos dá para umas 8 horas.
		ytChatAt = now + std::max(15000LL, j.n("pollingIntervalMillis"));
		bool any = false;
		j.each("items", [&](Obj &q) {
			Obj s = q.o("snippet");
			const std::string t = s.s("type");
			const long long at = When(s.s("publishedAt"));
			if (at < from || !ytSeen.insert(q.s("id")).second) return;
			const std::wstring who = W(q.o("authorDetails").s("displayName"));
			std::lock_guard<std::mutex> l(mx);
			if (my != era) return;
			if (t == "superChatEvent" || t == "superStickerEvent") {
				Obj d = s.o(t == "superChatEvent" ? "superChatDetails" : "superStickerDetails");
				const double v = atof(d.s("amountMicros").c_str()) / 1e6;
				const std::wstring cur = W(d.s("currency"));
				if (!sum.scN) sum.scCur = cur;
				sum.scN++;
				if (cur == sum.scCur) sum.scSum += v;
				EvAdd({EV_SUPER, who, 0, W(d.s("amountDisplayString")), at});
				any = true;
			} else if (t == "newSponsorEvent") {
				sum.members++;
				EvAdd({EV_MEMBER, who, 0, L"", at});
				any = true;
			} else if (t == "membershipGiftingEvent") {
				const int n = (int)s.o("membershipGiftingDetails").n("giftMembershipsCount");
				sum.members += n;
				EvAdd({EV_MEMBER, who, n, L"", at});
				any = true;
			} else if (t == "textMessageEvent") { ChatAdd(who); any = true; }
		});
		if (any) PostMessageW(h, WM_CHAT, 0, 0);
	}
	return 2;
}
static void Loop(HWND h)
{
	ULONGLONG pixAt = 0, ytAt = 0;
	int was = -1;
	std::wstring had[4];
	for (;; Sleep(500)) {
		std::wstring k[4];
		long long from;
		int my;
		{ std::lock_guard<std::mutex> l(mx); for (int i = 0; i < 4; i++) k[i] = keys[i]; from = since; my = era; }
		if (k[0] != had[0] || k[1] != had[1]) { pixTok.clear(); pixAt = 0; }
		if (k[2] != had[2] || k[3] != had[3]) { ytList.clear(); ytVid.clear(); ytChat.clear(); ytPage.clear(); ytVidAt = ytChatAt = ytAt = 0; }
		for (int i = 0; i < 4; i++) had[i] = k[i];
		if (my != was) { was = my; pixSeen.clear(); ytSeen.clear(); ytPage.clear(); pixAt = ytAt = ytChatAt = 0; }
		if (!want) continue;
		const ULONGLONG now = GetTickCount64();
		auto put = [&](int NumSum::*f, int v) { bool ch; { std::lock_guard<std::mutex> l(mx); ch = sum.*f != v; sum.*f = v; } if (ch) PostMessageW(h, WM_CHAT, 0, 0); };
		if (k[0].empty() || k[1].empty()) put(&NumSum::pixState, 0);
		else if (now >= pixAt) {
			const int r = Pix(U8(k[0]), U8(k[1]), from, my, h);
			pixAt = GetTickCount64() + (r == 3 ? 120000 : 20000);
			put(&NumSum::pixState, r);
		}
		if (k[2].empty() || k[3].empty()) { put(&NumSum::ytState, 0); put(&NumSum::ytView, -1); }
		else if (now >= ytAt) {
			const int r = Tube(k[2], k[3], from, my, h);
			ytAt = GetTickCount64() + (r == 2 ? 3000 : r == 3 || r == 6 ? 120000 : 15000);
			if (r == 3 || r == 6) ytVidAt = 0;
			if (r != 2) put(&NumSum::ytView, -1);
			put(&NumSum::ytState, r);
		}
	}
}
void NumKeys(const std::wstring k[4], HWND h)
{
	static bool on;
	{
		std::lock_guard<std::mutex> l(mx);
		const bool px = k[0] != keys[0] || k[1] != keys[1], yt = k[2] != keys[2] || k[3] != keys[3];
		for (int i = 0; i < 4; i++) keys[i] = k[i];
		if (px) sum.pixState = !k[0].empty() && !k[1].empty();
		if (yt) sum.ytState = !k[2].empty() && !k[3].empty();
	}
	if (!on) { on = true; std::thread(Loop, h).detach(); }
}
