// Modo ultra leve, para PC fraco: 720p a 30 quadros, uma versão só, sem animação, sem vidro, sem clipes e sem a Simone.
// Ao desligar, tudo volta como estava antes.
static void BackSet(int i);
static bool ultraRedo; // falta refazer a imagem: os clipes ainda estão terminando
static bool ultraClips, ultraVoice; // religam depois da imagem pronta
static std::vector<std::pair<const wchar_t *, std::function<int(int)>>> &UltraKeys()
{
	// Cada item: lê com -1, grava com o resto.
	static std::vector<std::pair<const wchar_t *, std::function<int(int)>>> v;
	auto b = [](const wchar_t *n, bool &q) { v.push_back({n, [&q](int k) { if (k >= 0) q = k != 0; return (int)q; }}); };
	if (v.empty()) {
		b(L"clipes", cfg.clips); b(L"voz", cfg.voice); b(L"duas", cfg.both); b(L"calmo", cfg.calm); b(L"solido", cfg.solid); b(L"camera", cfg.camReady);
		v.push_back({L"fundo", [](int k) { if (k >= 0) cfg.bgMode = k; return (int)cfg.bgMode; }});
		v.push_back({L"consumo", [](int k) { if (k >= 0) cfg.use = k; return (int)cfg.use; }});
		v.push_back({L"previa", [](int k) { if (k >= 0) cfg.view = k; return (int)cfg.view; }});
	}
	return v;
}
static void UltraSet(bool on)
{
	if (on == cfg.ultra || ultraRedo) return;
	if (Busy()) { Say(L"Termine a live ou a gravação para mudar.", true); return; }
	auto &keys = UltraKeys();
	if (cfg.clips) ClipsOff();
	if (cfg.voice) { VoiceStop(); if (simGet < 0) SimStop(); }
	std::map<std::wstring, int> to;
	if (on) {
		cfg.ultraWas.clear();
		for (auto &k : keys) cfg.ultraWas += std::wstring(k.first) + L"=" + std::to_wstring(k.second(-1)) + L",";
		to = {{L"clipes", 0}, {L"voz", 0}, {L"duas", 0}, {L"calmo", 1}, {L"solido", 1}, {L"camera", 0}, {L"fundo", 0}, {L"consumo", cfg.use & ~1}, {L"previa", 0}};
	} else {
		std::wstringstream in(cfg.ultraWas);
		for (std::wstring q; std::getline(in, q, L',');) if (const size_t e = q.find(L'='); e != q.npos) to[q.substr(0, e)] = max(0, _wtoi(q.c_str() + e + 1));
		cfg.ultraWas.clear();
	}
	cfg.ultra = on;
	for (auto &k : keys) if (auto i = to.find(k.first); i != to.end()) k.second(i->second);
	cfg.bgMode = min(max(cfg.bgMode, 0), 3); cfg.view = min(max(cfg.view, 0), 3);
	ultraClips = cfg.clips; ultraVoice = cfg.voice;
	cfg.clips = cfg.voice = false; // religam em UltraTick
	BackSet(cfg.bgMode);
	MotionSync();
	SetMode(cfg.mode, -1);
	ApplyScene();
	ApplyAudio();
	ultraRedo = true;
	Redraw();
}
// O desfazer ou o Redefinir tudo mudaram o modo: a imagem também precisa mudar de tamanho.
static void UltraAgain(bool clips, bool voice)
{
	if (cfg.clips) ClipsOff();
	if (cfg.voice) { VoiceStop(); if (simGet < 0) SimStop(); }
	cfg.clips = cfg.voice = false;
	ultraClips = clips; ultraVoice = voice;
	MotionSync();
	ultraRedo = true;
}
static void UltraTick()
{
	if (!ultraRedo || !VideoRedo()) return;
	ultraRedo = false;
	if (ultraClips) cfg.clips = ClipsOn().empty();
	if (ultraVoice) cfg.voice = VoiceOn().empty();
	ultraClips = ultraVoice = false;
	Hotkeys();
	SaveCfg();
	Say(cfg.ultra ? L"Modo ultra leve ligado." : L"Modo ultra leve desligado. Tudo voltou como estava.");
	Redraw();
}
static void UltraCard(float &x, float &y, float w)
{
	Group(x, y, w, L"PC fraco", {Sw(w, L"gultra", L"Modo ultra leve", L"720p a 30 quadros, sem animação, clipes nem Simone. Desligue e tudo volta.", cfg.ultra, [] { UltraSet(!cfg.ultra); })});
}
