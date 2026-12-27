// O chat dentro do app: responder, simular e os ajustes que ficam do lado do campo.
static bool ChatMine() { return bot.ok && !cfg.twPass.empty() && !BotAway(); } // é o chat da própria pessoa, com permissão para escrever
static TwJob chatMode; // como o chat está na Twitch; code 200: já se sabe
static void ChatModeAsk(const std::string &body = "")
{
	TwJob j;
	j.kind = TW_MODE;
	j.pass = cfg.twPass;
	j.pic = body;
	TwAsk(wnd, j);
}
static void ChatAsk()
{
	BotAsk();
	if (botWaits) Say(L"Autorize no navegador para falar e cuidar do chat por aqui.");
}
static std::string chatWant; // o ajuste pedido antes de a Twitch dar a permissão
static bool chatAgain; // já é a segunda tentativa: não abre o navegador de novo
// A permissão chegou (ou não): faz o que a pessoa tinha pedido. Sem pedido, só relê como o chat está.
static void ChatModePend(bool ok)
{
	const std::string b = chatWant;
	chatWant.clear();
	if (!ok || !ChatMine()) return;
	chatAgain = !b.empty();
	ChatModeAsk(b);
}
static void ChatModeGot(const TwJob &j)
{
	const bool again = chatAgain;
	if (!j.pic.empty()) chatAgain = false;
	if (j.code == 200) { chatMode = j; Redraw(); return; }
	if (j.pic.empty()) return; // só estava olhando
	if ((j.code == 401 || j.code == 403) && !again) { chatWant = j.pic; ChatAsk(); return; }
	Say(L"A Twitch não deixou trocar. Tente de novo.", true);
}
static void ChatModeSet(const std::string &body)
{
	if (bot.ok && !cfg.twPass.empty() && BotAway()) { Say(L"Abra o chat do seu canal para mudar isso.", true); return; }
	if (!ChatMine()) { chatWant = body; ChatAsk(); return; }
	ChatModeAsk(body);
}
// ---------- simular ----------
static double chatSimAt;
static int chatSimN;
static void ChatSimSet(bool on)
{
	if (on && AnyLive()) { Say(L"Encerre a live para simular o chat.", true); return; }
	chatSim = on;
	chatSimAt = 0;
	chatSimN = 0;
	if (!on) ChatFakeEnd();
	PostMessageW(wnd, WM_CHAT, 0, 0);
	Redraw();
}
static void ChatSimTick()
{
	if (!chatSim) return;
	if (AnyLive()) { ChatSimSet(false); return; } // ao vivo, só gente de verdade
	if (Now() < chatSimAt) return;
	static const wchar_t *WHO[] = {L"luna_gamer", L"pedrao77", L"nina.live", L"TioDoControle", L"biazinha", L"zeca_plays", L"mari_ok", L"kaue99"};
	static const wchar_t *SAY[] = {L"Boa noite! Cheguei agora.", L"Que jogada!", L"Manda um salve!", L"Qual é o jogo de hoje?", L"A imagem está ótima.", L"KKKKK não acredito", L"Primeira vez aqui, já segui.", L"Dá para ouvir bem daqui.", L"Essa fase é muito difícil.", L"Bora, falta pouco!"};
	const int n = chatSimN++;
	ChatFake(WHO[(n * 5 + n / 8) % 8], Tr(SAY[(n * 3 + n / 10) % 10]));
	static const int GAP[] = {900, 2200, 600, 1700, 3000, 1100, 2500};
	chatSimAt = Now() + (n < 3 ? 350 : GAP[n % 7]);
	PostMessageW(wnd, WM_CHAT, 0, 0);
}
// ---------- responder ----------
static void ChatSay()
{
	const std::wstring s = BotClean(EditText(edits[E_SAY]), 480);
	if (s.empty()) return;
	if (chatSim) ChatFake(cfg.me.empty() ? Tr(L"Você") : cfg.me, s); // na simulação, nada sai do PC
	else {
		if (!ChatMine()) { ChatAsk(); return; }
		TwJob j;
		j.kind = TW_SAY;
		j.only = true; // escrita pela pessoa, e não pelo bot
		j.pass = cfg.twPass;
		j.title = s;
		TwAsk(wnd, j);
	}
	SetWindowTextW(edits[E_SAY], L"");
	PostMessageW(wnd, WM_CHAT, 0, 0);
	Redraw();
}
// ---------- ajustes ----------
static const wchar_t *DELAYS[] = {L"Sem", L"10 s", L"30 s", L"1 min", L"2 min"};
static bool delayAsked; // mudou com a live no ar: avisa quando completar
static void DelayPick(int i)
{
	if (i == cfg.delay || !DelayCan()) return;
	const bool more = i > cfg.delay;
	cfg.delay = i;
	SaveCfg();
	if (AnyLive()) { delayAsked = true; DelayNow(); Say(more ? L"O atraso está aumentando. Quem assiste vê a imagem parada até ele completar." : L"O atraso está diminuindo. Quem assiste pula um pedaço da live."); }
	Redraw();
}
// O que a pastilha do atraso mostra: o valor e, enquanto muda, quantos segundos faltam.
static std::wstring DelayText()
{
	const int n = DelayWait();
	return std::wstring(Tr(DELAYS[min(4, max(0, cfg.delay))])) + (n > 0 ? L" (" + std::to_wstring(n) + L")" : L"");
}
static void DelayBeat()
{
	static int was = -1;
	DelayTick();
	const int n = DelayWait();
	if (n == was) return;
	if (n < 0 && AnyLive() && delayAsked) Say(L"Atraso mudado. A live continuou no ar.");
	if (n < 0) delayAsked = false;
	was = n;
	Redraw();
}
static void DelayItems(MenuB &b, int to) { for (int i = 0; i < 5; i++) b.add(to, DELAYS[i], [i] { DelayPick(i); }, cfg.delay == i, DelayCan()); }
static const struct { int s; const wchar_t *t; } SLOWS[] = {{0, L"Sem"}, {3, L"3 s"}, {10, L"10 s"}, {30, L"30 s"}, {60, L"1 min"}, {120, L"2 min"}};
static void SlowItems(MenuB &b, int to)
{
	for (auto &q : SLOWS) { const int s = q.s; b.add(to, q.t, [s] { ChatModeSet(s ? "{\"slow_mode\":true,\"slow_mode_wait_time\":" + std::to_string(s) + "}" : "{\"slow_mode\":false}"); }, chatMode.code == 200 && chatMode.slow == s); }
}
static void MenuDelay() { MenuB b; b.head(L"Atraso da live"); DelayItems(b, b.m); b.show(); }
static void MenuSlow() { MenuB b; b.head(L"Modo lento"); SlowItems(b, b.m); b.show(); }
static void ChatChan() { chatChan = true; Redraw(); PostMessageW(wnd, WM_APP + 78, 0, 0); }
static void ChatLive() { cfg.showChat = !cfg.showChat; ApplyScene(); SaveCfg(); Say(cfg.showChat ? L"O chat aparece na live." : L"O chat saiu da live."); }
static void MenuChat()
{
	const bool known = chatMode.code == 200;
	MenuB b;
	b.add(b.m, L"Chat na live", ChatLive, cfg.showChat);
	DelayItems(b, b.sub(L"Atraso da live"));
	SlowItems(b, b.sub(L"Modo lento"));
	const int w = b.sub(L"Quem pode falar");
	b.add(w, L"Todo mundo", [] { ChatModeSet("{\"follower_mode\":false,\"subscriber_mode\":false,\"emote_mode\":false}"); }, known && !chatMode.folOnly && !chatMode.subOnly && !chatMode.emotes);
	b.add(w, L"Só seguidores", [] { ChatModeSet(chatMode.folOnly ? "{\"follower_mode\":false}" : "{\"follower_mode\":true,\"follower_mode_duration\":0}"); }, known && chatMode.folOnly);
	b.add(w, L"Só inscritos", [] { ChatModeSet(chatMode.subOnly ? "{\"subscriber_mode\":false}" : "{\"subscriber_mode\":true}"); }, known && chatMode.subOnly);
	b.add(w, L"Só emotes", [] { ChatModeSet(chatMode.emotes ? "{\"emote_mode\":false}" : "{\"emote_mode\":true}"); }, known && chatMode.emotes);
	const int c = b.sub(L"Cuidar do chat");
	auto put = [&](const wchar_t *t, bool *v) { b.add(c, t, [v] { const bool to = !(*v && bot.on); *v = to; BotSave(); if (to && !bot.on) BotFlip(); Redraw(); }, *v && bot.on); }; // quem apaga é o bot: ligar um liga ele
	put(L"Apagar palavrão", &bot.bad);
	put(L"Apagar links", &bot.link);
	put(L"Apagar gritaria e repetição", &bot.loud);
	b.line(c);
	b.add(c, L"Mais ajustes", BotGo);
	b.line();
	b.add(b.m, chatSim ? L"Parar a simulação" : L"Simular o chat", [] { ChatSimSet(!chatSim); });
	b.add(b.m, L"Trocar de canal", ChatChan);
	b.add(b.m, L"Limpar as mensagens daqui", [] { ChatWipe(); PostMessageW(wnd, WM_CHAT, 0, 0); });
	b.show();
}
// Embaixo das mensagens: os ajustes à vista e o campo. Devolve onde as mensagens têm que parar.
static float ChatFoot(RectF H)
{
	const int cs = ChatState();
	const float y = H.GetBottom() - 56, x = H.X + 12, w = H.Width - 24;
	const bool mine = ChatMine();
	static bool asked;
	if (!mine) { asked = false; chatMode.code = 0; } else if (!asked && cs == 2) { asked = true; ChatModeAsk(); }
	// Cabendo, um botão para cada; o que não couber continua nos três pontinhos.
	// Painel baixo e largo (janela em pé): eles sobem para a linha do título.
	float top = y;
	const bool low = H.Height < 250;
	const float from = low ? H.X + 20 + TextW(L"Chat da Twitch", 20, SEMI) + 18 : x, till = low ? H.GetRight() - 12 - headPad - 32 - 96 : x + w, ph = low ? 32.f : 34.f;
	if (!low || till - from > 100) {
		if (!low) top = y - 42;
		const float py = low ? H.Y + 11 : top;
		float px = from;
		auto pill = [&](const std::wstring &id, const std::wstring &name, const std::wstring &val, bool on, std::function<void()> fn) {
			const float nw = TextW(name, 13, SEMI), vw = val.empty() ? 0 : TextW(val, 13, SEMI) + 6, pw = nw + vw + 26;
			if (px + pw > till + 1) return;
			const RectF r(px, py, pw, ph);
			Fill(r, 17, on ? SelBg() : M().raised);
			if (!on) Hover(id, r, 17);
			Txt(name, RectF(r.X + 13, r.Y, nw + 4, ph), 13, SEMI, on ? SelFg() : val.empty() ? M().text : M().soft);
			if (vw > 0) Txt(val, RectF(r.X + 13 + nw + 6, r.Y, vw + 4, ph), 13, SEMI, M().text);
			Ring(id, r, 17);
			Add(id, r, fn);
			px += pw + 6;
		};
		pill(L"chatatr", Tr(L"Atraso"), DelayText(), false, MenuDelay);
		std::wstring slow = L"";
		if (chatMode.code == 200) { slow = std::to_wstring(chatMode.slow) + L" s"; for (auto &q : SLOWS) if (q.s == chatMode.slow) slow = Tr(q.t); }
		pill(L"chatlen", Tr(L"Modo lento"), slow, false, MenuSlow);
		pill(L"chatliv", Tr(L"Na live"), L"", cfg.showChat, ChatLive);
	}
	RoundIcon(L"chatops", RectF(H.GetRight() - 12 - 44, y, 44, 44), L"\uE712", MenuChat);
	RectF f(x, y, w - 52, 44);
	if (GetFocus() == edits[E_CHAN]) chatChan = true;
	const bool chan = chatChan || (!chatSim && (cs == 0 || (bot.ok && !cfg.twPass.empty() && BotAway())));
	if (chan) { EditAt(E_CHAN, f); return top; }
	if (!mine && !chatSim) { Button(L"chatper", f, L"Responder daqui", 0, ChatAsk, L"\uE8BD"); return top; }
	f.Width -= 52;
	EditAt(E_SAY, f);
	RoundIcon(L"chatvai", RectF(f.GetRight() + 8, y, 44, 44), L"\uE724", ChatSay);
	return top;
}
