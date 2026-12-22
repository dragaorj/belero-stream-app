#include <deque>
#include <map>
// ---------- bot do chat da Twitch ----------
// Roda aqui mesmo, com o app aberto: responde comandos, põe avisos e apaga o que não pode. Fala com a conta da pessoa,
// e só depois que ela permite na Twitch. Só age no canal dela.
struct BotCmd { bool on; std::wstring name, say; };
struct BotNote { bool on; int min; std::wstring say; ULONGLONG at = 0; };
static struct {
	bool on = false, ok = false, bad = true, link = false, loud = false, warn = true, hi = false;
	std::wstring login, words, hello;
	std::vector<BotCmd> cmd;
	std::vector<BotNote> note;
} bot;
static int botErr; // 0 tudo certo, 1 a Twitch segurou a última mensagem
static int botIx; // 1 comando, 2 aviso, 3 palavras, 4 boas-vindas; botIx -1 é um novo
static int botMin = 15;

static std::wstring BotClean(std::wstring s, size_t most)
{
	for (wchar_t &c : s) if (c < 32 || (c >= 0x202A && c <= 0x202E)) c = L' ';
	s.erase(std::unique(s.begin(), s.end(), [](wchar_t p, wchar_t q) { return p == L' ' && q == L' '; }), s.end()); // a Twitch junta os espaços; igual aqui, para reconhecer o que é do bot
	while (!s.empty() && iswspace(s.back())) s.pop_back();
	size_t a = 0;
	while (a < s.size() && iswspace(s[a])) a++;
	return s.substr(a, most);
}
static std::wstring BotFile() { return dataDir + L"\\bot.txt"; }
static void BotSave()
{
	std::wstring t = L"bot\t" + std::to_wstring(bot.on | bot.ok << 1 | bot.bad << 2 | bot.link << 3 | bot.loud << 4 | bot.warn << 5 | bot.hi << 6) + L"\t" + bot.login + L"\n";
	t += L"palavras\t" + bot.words + L"\noi\t" + bot.hello + L"\n";
	for (auto &c : bot.cmd) t += L"comando\t" + std::to_wstring(c.on) + L"\t" + c.name + L"\t" + c.say + L"\n";
	for (auto &n : bot.note) t += L"aviso\t" + std::to_wstring(n.on) + L"\t" + std::to_wstring(n.min) + L"\t" + n.say + L"\n";
	const std::string u = U8(t);
	const std::wstring tmp = BotFile() + L".novo";
	FILE *f = _wfopen(tmp.c_str(), L"wb");
	if (!f) return;
	const bool good = fwrite(u.data(), 1, u.size(), f) == u.size();
	if (fclose(f) == 0 && good) MoveFileExW(tmp.c_str(), BotFile().c_str(), MOVEFILE_REPLACE_EXISTING);
}
static void BotLoad()
{
	bot.hello = Tr(L"Boas-vindas, {nome}! Fica à vontade.");
	if (FILE *f = _wfopen(BotFile().c_str(), L"rb")) {
		std::string u;
		char b[4096];
		for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0 && u.size() < 1 << 20;) u.append(b, n);
		fclose(f);
		std::wistringstream in(W(u));
		for (std::wstring l; std::getline(in, l);) {
			std::vector<std::wstring> p;
			std::wistringstream q(l);
			for (std::wstring one; std::getline(q, one, L'\t');) p.push_back(one);
			while (p.size() < 4) p.push_back(L"");
			if (p[0] == L"bot") {
				const int v = _wtoi(p[1].c_str());
				bot.on = v & 1; bot.ok = v & 2; bot.bad = v & 4; bot.link = v & 8; bot.loud = v & 16; bot.warn = v & 32; bot.hi = v & 64;
				bot.login = p[2];
			}
			else if (p[0] == L"palavras") bot.words = p[1];
			else if (p[0] == L"oi" && !p[1].empty()) bot.hello = p[1];
			else if (p[0] == L"comando" && bot.cmd.size() < 40 && !p[2].empty()) bot.cmd.push_back({p[1] == L"1", p[2], p[3]});
			else if (p[0] == L"aviso" && bot.note.size() < 12) bot.note.push_back({p[1] == L"1", min(120, max(5, _wtoi(p[2].c_str()))), p[3]});
		}
	} else {
		// Vem pronto; os que precisam de um link esperam a pessoa escrever.
		const bool pt = !wcsncmp(LANGS[lang].code, L"pt", 2);
		bot.cmd = {{true, pt ? L"!comandos" : L"!commands", Tr(L"Comandos: {comandos}")}, {true, pt ? L"!tempo" : L"!uptime", Tr(L"Estou ao vivo há {tempo}.")}, {true, pt ? L"!jogo" : L"!game", Tr(L"Jogando agora: {jogo}")},
			   {false, L"!discord", L""}, {false, pt ? L"!redes" : L"!social", L""}, {false, pt ? L"!pix" : L"!donate", L""}};
		bot.note = {{false, 15, Tr(L"Está gostando? Segue o canal para não perder a próxima live.")}};
	}
	TwChat(bot.on || bot.ok); // quem já deixou escrever no chat continua podendo
}
// ---------- palavras ----------
// Tira acento e troca número por letra, para "p0rr4" e "PÔRRA" serem a mesma palavra.
static std::wstring BotFlat(const std::wstring &s)
{
	std::wstring d(s.size() * 3 + 8, 0), o;
	int n = NormalizeString(NormalizationD, s.c_str(), (int)s.size(), d.data(), (int)d.size());
	d.resize(max(0, n));
	for (wchar_t c : d) {
		if (c >= 0x300 && c < 0x370) continue;
		c = towlower(c);
		static const wchar_t *FROM = L"4@301!5$7", *TO = L"aaeoiisst";
		if (const wchar_t *p = wcschr(FROM, c); c && p) c = TO[p - FROM];
		if (!iswalnum(c)) c = L' ';
		o += c;
	}
	return o;
}
static std::vector<std::wstring> BotSplit(const std::wstring &s) { std::vector<std::wstring> v; std::wistringstream q(s); for (std::wstring w; q >> w;) v.push_back(w); return v; }
// O * no fim pega a palavra e tudo o que começa com ela.
static const wchar_t *BOT_BAD = L"caralho* krl crl porra* pora poha puta putas putaria puto putos merda* bosta bostas buceta* boceta* xoxota* xereca* cacete piroca* foder fodase foda fodido* fodeu cu cuzao cuzona cuzinho "
	L"arrombad* fdp filhodaputa pqp vsf vtnc tnc vagabund* viado* viadinho* bicha bixa traveco* sapatao retardad* mongoloide otari* corno* corna babaca* desgracad* escrot* punhet* siririca* gozei boquete* "
	L"hitler estupr* fuck* shit* bitch* asshole* cunt* nigger* nigga* faggot* fag pussy whore* slut* motherfuck* mierda* cabron* pendej* gilipollas coño joder verga maricon*";
static bool BotBad(const std::wstring &text)
{
	static std::vector<std::wstring> list;
	static std::wstring own = L"\n";
	if (own != bot.words) {
		own = bot.words;
		list.clear();
		auto put = [&](std::wstring w) {
			const bool star = !w.empty() && w.back() == L'*';
			if (star) w.pop_back();
			w = BotFlat(w);
			w.erase(std::remove(w.begin(), w.end(), L' '), w.end());
			if (!w.empty()) list.push_back(star ? w + L'*' : w);
		};
		for (auto &w : BotSplit(BOT_BAD)) put(w);
		std::wstring o = own;
		for (wchar_t &c : o) if (c == L',' || c == L';') c = L' ';
		for (auto &w : BotSplit(o)) put(w);
	}
	// Letra a mais não engana ("puuuta"), letra a menos é outra palavra: "porão" não é "porra".
	auto like = [](const std::wstring &t, const std::wstring &b) {
		const bool star = b.back() == L'*';
		const size_t n = b.size() - star;
		size_t i = 0, j = 0;
		while (j < n) {
			const wchar_t c = b[j];
			size_t want = 0, got = 0;
			while (j < n && b[j] == c) { j++; want++; }
			while (i < t.size() && t[i] == c) { i++; got++; }
			if (got < want) return false;
		}
		return star || i == t.size();
	};
	auto hit = [&](const std::wstring &t) { for (auto &b : list) if (like(t, b)) return true; return false; };
	// Letras soltas viram uma palavra: "p u t a".
	std::wstring loose;
	for (auto &t : BotSplit(BotFlat(text))) {
		if (t.size() == 1) { loose += t; continue; }
		if (loose.size() > 2 && hit(loose)) return true;
		loose.clear();
		if (hit(t)) return true;
	}
	return loose.size() > 2 && hit(loose);
}
static bool BotLink(const std::wstring &text)
{
	static const wchar_t *END[] = {L"com", L"net", L"org", L"br", L"gg", L"tv", L"io", L"me", L"ly", L"co", L"app", L"xyz", L"link", L"site", L"shop", L"store", L"online", L"info", L"be", L"dev", L"live", L"club", L"top", L"bet", L"ru", L"pt", L"gl"};
	for (auto w : BotSplit(text)) {
		for (wchar_t &c : w) c = towlower(c);
		if (w.find(L"http://") != w.npos || w.find(L"https://") != w.npos || !w.compare(0, 4, L"www.")) return true;
		w = w.substr(0, w.find_first_of(L"/?#:"));
		while (!w.empty() && !iswalnum(w.back())) w.pop_back();
		const size_t p = w.rfind(L'.');
		if (p == w.npos || !p || !iswalnum(w[p - 1])) continue;
		const std::wstring e = w.substr(p + 1);
		for (auto *k : END) if (e == k) return true;
	}
	return false;
}
static bool BotLoud(const std::wstring &who, const std::wstring &text)
{
	int up = 0, all = 0;
	for (wchar_t c : text) if (iswalpha(c)) { all++; up += iswupper(c) != 0; }
	if (all >= 15 && up * 10 >= all * 8) return true;
	struct Last { std::wstring text; int n; ULONGLONG at; };
	static std::map<std::wstring, Last> last;
	const ULONGLONG now = GetTickCount64();
	if (last.size() > 2000) last.clear();
	Last &l = last[who];
	const std::wstring f = BotFlat(text);
	l.n = l.text == f && now - l.at < 30000 ? l.n + 1 : 1;
	l.text = f;
	l.at = now;
	return l.n >= 3 && f.size() > 11; // risada e emote curto podem repetir
}
// ---------- falar ----------
static ULONGLONG botLive; // quando a live começou; 0 fora do ar
static std::deque<std::pair<ULONGLONG, std::wstring>> botSaid;
static std::wstring BotTime()
{
	const ULONGLONG m = botLive ? (GetTickCount64() - botLive) / 60000 : 0;
	return m >= 60 ? std::to_wstring(m / 60) + L" h " + std::to_wstring(m % 60) + L" min" : std::to_wstring(m) + L" min";
}
static std::wstring BotFill(std::wstring s, const std::wstring &who)
{
	std::wstring all;
	for (auto &c : bot.cmd) if (c.on && !c.say.empty() && c.say.find(L"{comandos}") == c.say.npos) all += (all.empty() ? L"" : L", ") + c.name;
	const std::wstring game = cfg.gameP[P_TWITCH].empty() ? cfg.game : cfg.gameP[P_TWITCH];
	const std::pair<const wchar_t *, std::wstring> K[] = {{L"{nome}", who.empty() ? L"" : L"@" + who}, {L"{jogo}", game}, {L"{tempo}", BotTime()}, {L"{comandos}", all}, {L"{titulo}", TitFor(P_TWITCH)}};
	std::wstring o;
	for (size_t i = 0; i < s.size();) {
		bool got = false;
		for (auto &k : K) if (!s.compare(i, wcslen(k.first), k.first)) { o += k.second; i += wcslen(k.first); got = true; break; }
		if (!got) o += s[i++];
	}
	return BotClean(o, 480);
}
static bool BotSay(const std::wstring &s)
{
	const ULONGLONG now = GetTickCount64();
	while (!botSaid.empty() && now - botSaid.front().first > 30000) botSaid.pop_front();
	if (s.empty() || !bot.on || !bot.ok || cfg.twPass.empty() || botSaid.size() >= 15) return false; // abaixo do limite da Twitch
	botSaid.push_back({now, s});
	TwJob j;
	j.kind = TW_SAY;
	j.pass = cfg.twPass;
	j.title = s;
	TwAsk(wnd, j);
	return true;
}
static void BotDrop(const ChatIn &m)
{
	ChatDrop(m.id);
	TwJob j;
	j.kind = TW_DEL;
	j.pass = cfg.twPass;
	j.gameId = m.id;
	TwAsk(wnd, j);
}
static void BotRun()
{
	auto v = ChatNew();
	if (!bot.on || !bot.ok || cfg.twPass.empty()) return;
	const std::wstring me = cfg.twPass.substr(0, cfg.twPass.find(L'\n'));
	static std::map<std::wstring, ULONGLONG> told, used;
	const ULONGLONG now = GetTickCount64();
	for (auto &m : v) {
		if (m.room.empty() || m.room != me) continue; // só no canal da própria pessoa
		if (m.owner) { bool mine = false; for (auto &s : botSaid) mine |= s.second == m.text; if (mine) continue; }
		else if (!m.mod) {
			const wchar_t *why = bot.bad && BotBad(m.text) ? L"{nome}, sem palavrão aqui, por favor." : bot.link && !m.vip && BotLink(m.text) ? L"{nome}, links só com permissão." :
					     bot.loud && BotLoud(m.login, m.text) ? L"{nome}, sem gritar e sem repetir, por favor." : nullptr;
			if (why) {
				BotDrop(m);
				if (told.size() > 2000) told.clear();
				ULONGLONG &t = told[m.login];
				if (bot.warn && (!t || now - t > 120000)) { t = now; BotSay(BotFill(Tr(why), m.name)); }
				continue;
			}
		}
		for (auto &n : bot.note) if (n.at & 1) n.at &= ~1ull; // houve conversa desde o último aviso
		if (bot.hi && m.first && !m.owner) BotSay(BotFill(bot.hello, m.name));
		if (m.text.size() < 2 || m.text[0] != L'!') continue;
		const std::wstring word = m.text.substr(0, m.text.find(L' '));
		for (auto &c : bot.cmd) if (c.on && !c.say.empty() && !_wcsicmp(c.name.c_str(), word.c_str())) {
			ULONGLONG &t = used[c.name];
			if (t && now - t < 5000) break; // muita gente pedindo junto: uma resposta basta
			t = now;
			std::wstring s = c.say;
			if (!botLive && s.find(L"{tempo}") != s.npos) s = Tr(L"A live ainda não começou.");
			BotSay(BotFill(s, m.name));
			break;
		}
	}
}
// Avisos automáticos: só ao vivo, e nunca dois seguidos sem ninguém ter falado no meio.
static void BotTick()
{
	bool live = AnyLive();
#ifdef FYW_MEDIR
	if (_wgetenv(L"FYW_BOT")) live = true;
#endif
	const ULONGLONG now = GetTickCount64();
	if (!live) { botLive = 0; for (auto &n : bot.note) n.at = 0; return; }
	if (!botLive) botLive = now;
	if (!bot.on || !bot.ok) return;
	ULONGLONG unit = 60000;
#ifdef FYW_MEDIR
	if (_wgetenv(L"FYW_BOT")) unit = 200; // no teste, os minutos passam depressa
#endif
	static ULONGLONG last;
	for (auto &n : bot.note) {
		if (!n.on || n.say.empty()) continue;
		if (!n.at) n.at = now & ~1ull;
		if (n.at & 1 || now - n.at < n.min * unit || now - last < unit) continue;
		if (BotSay(BotFill(n.say, L""))) { last = now; n.at = now | 1; }
	}
}
// ---------- permissão ----------
static void BotAsk()
{
	if (OutState(P_TWITCH) && cfg.twPass.empty()) { Say(L"Encerre a live para mudar isso."); return; }
	botWaits = true;
	TwChat(true);
	TwStart(wnd);
	Say(L"Autorize a Twitch no navegador para o bot escrever no chat.");
}
static void BotGot(const TwResult &r)
{
	bot.ok = r.chat;
	if (!r.login.empty()) bot.login = r.login;
	botErr = 0;
	BotSave();
}
static void BotFlip()
{
	bot.on = !bot.on;
	TwChat(bot.on || bot.ok); // quem já deixou escrever no chat continua podendo
	BotSave();
	if (!bot.on) { if (botWaits) { botWaits = false; TwStop(); } Say(L"Bot desligado."); return; }
	if (!bot.ok || cfg.twPass.empty()) { BotAsk(); return; }
	Say(L"Bot ligado.");
}
static void BotJob(const TwJob &j)
{
	if (j.kind == TW_SAY && j.only && (j.code != 200 || !j.view) && !GetWindowTextLengthW(edits[E_SAY])) SetWindowTextW(edits[E_SAY], j.title.c_str()); // não foi: o texto volta para o campo
	if (j.code == 401) {
		if (bot.ok) { bot.ok = false; BotSave(); Say(L"A Twitch não liberou o bot. Permita de novo.", true); }
		Redraw();
		return;
	}
	if (j.only) { if (j.code != 200 || !j.view) Say(L"A Twitch segurou essa mensagem.", true); return; }
	if (j.kind == TW_SAY) botErr = j.code == 200 && j.view ? 0 : 1;
	Redraw();
}
static void BotLeft() { bot.ok = false; bot.login.clear(); BotSave(); }
static bool BotAway() // o chat aberto é de outra pessoa
{
	std::wstring c = cfg.channel;
	if (const size_t p = c.rfind(L'/'); p != c.npos) c = c.substr(p + 1);
	c.erase(std::remove_if(c.begin(), c.end(), [](wchar_t w) { return w == L'@' || iswspace(w); }), c.end());
	return !bot.login.empty() && _wcsicmp(c.c_str(), bot.login.c_str());
}
static void BotGo() { for (int i = 0; i < SEC_N; i++) if (SECS[i].page == PG_CONF && SECS[i].tab == 16) { SecGo(i); return; } }
// ---------- tela ----------
static void BotEdit(int kind, int ix)
{
	botEdit = kind;
	botIx = ix;
	std::wstring a, b;
	if (kind == 1) { if (ix >= 0) { a = bot.cmd[ix].name; b = bot.cmd[ix].say; } else a = L"!"; }
	else if (kind == 2) { if (ix >= 0) { b = bot.note[ix].say; botMin = bot.note[ix].min; } else botMin = 15; }
	else b = kind == 3 ? bot.words : bot.hello;
	const int e = kind == 1 && ix < 0 ? E_BOTA : E_BOTB;
	for (int i : {E_BOTA, E_BOTB}) {
		SetWindowTextW(edits[i], L"");
		MoveWindow(edits[i], 0, 0, Px(300), Px(22), FALSE);
	}
	SetWindowTextW(edits[E_BOTA], a.c_str());
	SetWindowTextW(edits[E_BOTB], b.c_str());
	ShowWindow(edits[e], SW_SHOWNA);
	SetFocus(edits[e]);
	SendMessageW(edits[e], EM_SETSEL, GetWindowTextLengthW(edits[e]), -1);
	Redraw();
}
static void BotShut() { botEdit = 0; SetFocus(wnd); Redraw(); }
static void BotDone()
{
	const std::wstring b = BotClean(EditText(edits[E_BOTB]), 400);
	std::wstring a = BotClean(EditText(edits[E_BOTA]), 25);
	if (botEdit == 1) {
		a = a.substr(0, a.find(L' '));
		while (!a.empty() && a[0] == L'!') a.erase(0, 1);
		if (a.empty() || b.empty()) { Say(L"Escreva o comando e a resposta.", true); return; }
		a = L"!" + a;
		for (int i = 0; i < (int)bot.cmd.size(); i++) if (i != botIx && !_wcsicmp(bot.cmd[i].name.c_str(), a.c_str())) { Say(L"Esse comando já existe.", true); return; }
		if (botIx >= 0 && botIx < (int)bot.cmd.size()) { BotCmd &c = bot.cmd[botIx]; if (c.say.empty()) c.on = true; c.name = a; c.say = b; }
		else bot.cmd.push_back({true, a, b});
	} else if (botEdit == 2) {
		if (b.empty()) { Say(L"Escreva o aviso", true); return; }
		if (botIx >= 0 && botIx < (int)bot.note.size()) { BotNote &n = bot.note[botIx]; n.say = b; n.min = botMin; }
		else bot.note.push_back({true, botMin, b});
	} else if (botEdit == 3) bot.words = b;
	else if (botEdit == 4 && !b.empty()) bot.hello = b;
	BotSave();
	Say(L"Pronto, trocado.");
	BotShut();
}
static void BotCut()
{
	if (botEdit == 1 && botIx >= 0) bot.cmd.erase(bot.cmd.begin() + botIx);
	if (botEdit == 2 && botIx >= 0) bot.note.erase(bot.note.begin() + botIx);
	BotSave();
	BotShut();
}
static void BotPage(float x, float &y, float w)
{
	static const int MINS[] = {5, 10, 15, 30, 60};
	const bool slim = w < 460;
	// Os campos abrem no lugar da própria linha.
	auto form = [&](bool cut) -> Line {
		const bool two = botEdit == 1, every = botEdit == 2;
		const float h = 12 + 44 + (two && slim ? 52.f : 0) + (every ? 50.f : 0) + 10 + 40 + 12;
		return {h, [=](RectF r) {
			const float fx = r.X + 14, fw = r.Width - 28;
			float fy = r.Y + 12;
			if (two) { EditAt(E_BOTA, RectF(fx, fy, slim ? fw : 150.f, 44)); if (slim) fy += 52; }
			EditAt(E_BOTB, RectF(fx + (two && !slim ? 158.f : 0), fy, fw - (two && !slim ? 158.f : 0), 44));
			fy += 54;
			if (every) {
				std::vector<std::wstring> o;
				for (int m : MINS) o.push_back(std::to_wstring(m) + L" min");
				Seg(L"botmin", RectF(fx, fy, fw, 38), o, (int)(std::find(MINS, MINS + 5, botMin) - MINS), [](int i) { botMin = MINS[i]; Redraw(); });
				fy += 50;
			}
			const int n = cut ? 3 : 2;
			const float bw = min(140.f, (fw - 8 * (n - 1)) / n);
			Button(L"botok", RectF(r.GetRight() - 14 - bw, fy, bw, 40), L"Salvar", 1, BotDone);
			Button(L"botnao", RectF(r.GetRight() - 22 - 2 * bw, fy, bw, 40), L"Cancelar", 0, BotShut);
			if (cut) Button(L"bottira", RectF(fx, fy, bw, 40), L"Remover", 0, BotCut);
		}};
	};
	// Uma linha com nome, texto e chave: a chave liga, o resto abre para escrever.
	auto row = [&](const std::wstring &id, const std::wstring &t, bool raw, const std::wstring &sub, bool on, std::function<void()> flip, std::function<void()> open) -> Line {
		return {60, [=](RectF r) {
			const bool was = rawText, none = sub.empty();
			const RectF a(r.X, r.Y, r.Width - 76, r.Height), s(r.GetRight() - 76, r.Y, 60, r.Height);
			Hover(id + L"e", Soft(a), 14);
			rawText = raw;
			Txt(t, RectF(r.X + 16, r.Y + 10, a.Width - 20, 20), 15, SEMI, M().text);
			rawText = !none;
			Txt(none ? std::wstring(L"Toque para escrever a resposta") : sub, RectF(r.X + 16, r.Y + 31, a.Width - 20, 19), 13, REG, M().soft);
			rawText = was;
			Ring(id + L"e", Soft(a), 14);
			Add(id + L"e", a, open);
			Switch(id, s, on);
			Ring(id, RectF(s.X + 8, s.Y + 10, 60, s.Height - 20), 14);
			Add(id, RectF(s.X, s.Y, 76, s.Height), flip);
		}};
	};
	const bool wait = botWaits && TwBusy(), need = bot.on && (!bot.ok || cfg.twPass.empty()), away = bot.on && !need && BotAway();
	std::vector<Line> v{Sw(w, L"boton", L"Bot do chat", L"Responde comandos, põe avisos e cuida do chat da Twitch.", bot.on, BotFlip)};
	if (bot.on) {
		const wchar_t *t = wait ? L"Aprove no navegador" : need ? L"Falta permitir que ele escreva no seu chat." : away ? L"O chat aberto é de outro canal." : botErr ? L"A Twitch segurou a última mensagem do bot." : ChatState() == 2 ? L"Pronto. Ele fala com a sua conta." : L"Conectando";
		const DWORD c = need || away || botErr ? M().warn : ChatState() == 2 ? M().ok : M().faint;
		v.push_back({46, [=](RectF r) {
			SolidBrush b{Color(c)};
			G->FillEllipse(&b, r.X + 19, r.Y + r.Height / 2 - 5, 10.f, 10.f);
			Txt(t, RectF(r.X + 42, r.Y, r.Width - 54, r.Height), 14, SEMI, M().text);
		}});
		if (need && !wait) v.push_back(To(L"botper", L"Permitir na Twitch", BotAsk));
		if (away) v.push_back(To(L"botcan", L"Abrir o chat do meu canal", [] { SetWindowTextW(edits[E_CHAN], bot.login.c_str()); ChatGo(); SaveCfg(); Redraw(); }));
	}
	Group(x, y, w, L"", v);
	auto sw = [&](const wchar_t *id, const wchar_t *t, const wchar_t *s, bool *b) { return Sw(w, id, t, s, *b, [b] { *b = !*b; BotSave(); Redraw(); }); };
	v = {sw(L"botbad", L"Apagar palavrão", L"Já vem com uma lista em português, inglês e espanhol.", &bot.bad)};
	if (botEdit == 3) v.push_back(form(false)); else v.push_back(To(L"botwords", L"Outras palavras proibidas", [] { BotEdit(3, -1); }));
	v.push_back(sw(L"botlink", L"Apagar links", L"Você, os moderadores e os VIPs continuam podendo.", &bot.link));
	v.push_back(sw(L"botloud", L"Apagar gritaria e repetição", L"Tudo em maiúsculas, ou a mesma mensagem várias vezes.", &bot.loud));
	v.push_back(sw(L"botwarn", L"Avisar no chat quando apagar", L"", &bot.warn));
	Group(x, y, w, L"Cuidar do chat", v);
	v.clear();
	for (int i = 0; i < (int)bot.cmd.size(); i++) {
		if (botEdit == 1 && botIx == i) { v.push_back(form(true)); continue; }
		const BotCmd &c = bot.cmd[i];
		v.push_back(row(L"botc" + std::to_wstring(i), c.name, true, c.say, c.on, [i] { BotCmd &c = bot.cmd[i]; if (c.say.empty()) { BotEdit(1, i); return; } c.on = !c.on; BotSave(); Redraw(); }, [i] { BotEdit(1, i); }));
	}
	if (botEdit == 1 && botIx < 0) v.push_back(form(false));
	else if (bot.cmd.size() < 40) v.push_back(To(L"botcn", L"Novo comando", [] { BotEdit(1, -1); }, L"\uE710"));
	Group(x, y, w, L"Comandos", v);
	Txt(L"Na resposta, {nome}, {jogo} e {tempo} viram o que vale na hora.", RectF(x + 16, y - 14, w - 32, slim ? 36.f : 20.f), 13, REG, M().soft, 0, true);
	y += slim ? 34 : 18;
	v.clear();
	for (int i = 0; i < (int)bot.note.size(); i++) {
		if (botEdit == 2 && botIx == i) { v.push_back(form(true)); continue; }
		const BotNote &n = bot.note[i];
		v.push_back(row(L"botn" + std::to_wstring(i), Tr(L"A cada") + L" " + std::to_wstring(n.min) + L" min", true, n.say, n.on, [i] { bot.note[i].on = !bot.note[i].on; bot.note[i].at = 0; BotSave(); Redraw(); }, [i] { BotEdit(2, i); }));
	}
	if (botEdit == 2 && botIx < 0) v.push_back(form(false));
	else if (bot.note.size() < 12) v.push_back(To(L"botnn", L"Novo aviso", [] { BotEdit(2, -1); }, L"\uE710"));
	Group(x, y, w, L"Avisos automáticos", v);
	Txt(L"Só saem ao vivo e com gente conversando.", RectF(x + 16, y - 14, w - 32, 20), 13, REG, M().soft);
	y += 18;
	if (botEdit == 4) v = {form(false)};
	else v = {row(L"bothi", L"Boas-vindas", false, bot.hello, bot.hi, [] { bot.hi = !bot.hi; BotSave(); Redraw(); }, [] { BotEdit(4, -1); })};
	Group(x, y, w, L"Primeira vez no canal", v);
	pageEnd = y - 22;
}
