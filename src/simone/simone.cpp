// A Simone: ouve, entende e fala, tudo neste PC. Roda separada do app: se ela cair, a live continua,
// e quando é desligada a memória volta inteira. Conversa com o app por linhas de texto (stdin/stdout), sem abrir porta de rede.
// O que foi dito nunca é gravado em arquivo nem sai do PC.
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
#include <audioclient.h>
#include <bcrypt.h>
#include <io.h>
#include <fcntl.h>
#include <mmdeviceapi.h>
#include <mmsystem.h>
#include <psapi.h>
#include <winhttp.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#pragma warning(disable : 4996)
#include "llama.h"
#include "sherpa.h"
#include "frases.h"
#include "fala.h"
#include "jogos.h"
#include "linguas.h"

using Str = std::string;
static Str U8(const std::wstring &w) { Str s(WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), 0, 0, 0, 0), 0); WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], (int)s.size(), 0, 0); return s; }
static std::wstring W(const Str &s) { std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), 0, 0), 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size()); return w; }
static std::mutex outM;
static void Out(const Str &s) { std::lock_guard<std::mutex> g(outM); fwrite(s.data(), 1, s.size(), stdout); fputc('\n', stdout); fflush(stdout); }
static double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// Sem acento, sem pontuação e minúsculo, para comparar o que foi dito.
static std::wstring Plain(const std::wstring &t)
{
	std::wstring d(t.size() * 4 + 8, 0), o;
	const int n = NormalizeString(NormalizationD, t.c_str(), (int)t.size(), &d[0], (int)d.size());
	for (int i = 0; i < n; i++) {
		WORD k = 0, k3 = 0;
		GetStringTypeW(CT_CTYPE3, &d[i], 1, &k3);
		if (k3 & C3_NONSPACING) continue;
		GetStringTypeW(CT_CTYPE1, &d[i], 1, &k);
		if (k & (C1_ALPHA | C1_DIGIT)) o += (wchar_t)(uintptr_t)CharLowerW((LPWSTR)(uintptr_t)d[i]);
		else if (!o.empty() && o.back() != L' ') o += L' ';
	}
	while (!o.empty() && o.back() == L' ') o.pop_back();
	return o;
}
static std::vector<std::wstring> Words(const std::wstring &s) { std::vector<std::wstring> v; std::wstring w; for (wchar_t c : s + L" ") if (c == L' ') { if (!w.empty()) v.push_back(w); w.clear(); } else w += c; return v; }
static std::wstring nome = L"Simone"; // o nome que a pessoa escolheu para chamar
static bool homem = false;
static std::vector<std::wstring> apelidos; // os jeitos que o ouvido escreve esse nome
static bool Padrao() { return nome == L"Simone"; }
static bool IsName(const std::wstring &w, bool exact = false)
{
	static const wchar_t *N[] = {L"simone", L"simoni", L"simony", L"simon", L"simona", L"cimone", L"simones", L"symone", L"simonne", L"simonetta"};
	for (auto n : N) if (w == n) return true;
	if (exact) return false;
	// Uma letra trocada, a mais ou a menos ainda é o nome: "semone", "simonee".
	static const std::wstring T = L"simone";
	if (w.size() < 5 || w.size() > 7 || !wcschr(L"scxz", w[0])) return false;
	size_t a = 0, b = 0;
	while (a < w.size() && a < T.size() && w[a] == T[a]) a++;
	while (b < w.size() - std::min(a, w.size()) && b < T.size() - std::min(a, T.size()) && w[w.size() - 1 - b] == T[T.size() - 1 - b]) b++;
	return std::max(w.size(), T.size()) - a - b <= 1;
}
static std::wstring Sound(const std::wstring &t);
static float Alike(const std::wstring &a, const std::wstring &b);
static std::wstring Glue(const std::wstring &t) { std::wstring o; for (wchar_t c : t) if (c != L' ') o += c; return o; }
// Um nome escolhido: "w" já vem sem acento e sem espaço. Nome curto só vale escrito certo ou com o mesmo som.
static std::wstring SemH(const std::wstring &t) { std::wstring o; for (wchar_t c : t) if (c != L'h' || (!o.empty() && wcschr(L"cln", o.back()))) o += c; return o; } // "Thor" e "Tor"
static bool IsOwn(const std::wstring &w, bool exact)
{
	static std::wstring of, N, S;
	if (of != nome) { of = nome; N = Glue(Plain(nome)); S = Sound(SemH(Glue(Plain(nome)))); }
	if (w.empty() || N.empty()) return false;
	if (w == N) return true;
	if (exact) return false;
	for (auto &a : apelidos) if (w == a) return true;
	const std::wstring s = Sound(SemH(w));
	return (N.size() > 3 && s == S) || (N.size() > 4 && w[0] == N[0] && Alike(w, N) >= (N.size() > 6 ? .8f : .83f)) || (N.size() > 6 && Alike(s, S) >= .8f);
}
static bool Calls(const std::wstring &a) { for (auto x : {L"oi", L"ei", L"o", L"e", L"hey", L"ola", L"ou", L"hi", L"fala", L"entao"}) if (a == x) return true; return false; }
// O nome escolhido pode ser uma palavra comum ("Rosa", "Clara"): só vale no começo ou no fim da frase, ou no meio com letra maiúscula.
static std::wstring DropOwn(const std::wstring &t, bool &named)
{
	named = false;
	std::vector<std::wstring> v;
	std::wstring w;
	for (wchar_t c : t + L" ") if (c == L' ') { if (!w.empty()) v.push_back(w); w.clear(); } else w += c;
	const size_t own = std::max<size_t>(1, Words(Plain(nome)).size());
	size_t from = 0, n = 0;
	auto look = [&](size_t i, bool exact, bool cap) {
		for (size_t k = std::min(own + 2, v.size() - i); k; k--) {
			std::wstring j; for (size_t q = 0; q < k; q++) j += Glue(Plain(v[i + q]));
			if ((!cap || iswupper(v[i][0])) && IsOwn(j, exact)) { from = i; n = k; return true; }
		}
		return false;
	};
	size_t lead = 0;
	while (lead < 2 && lead + 1 < v.size() && Calls(Plain(v[lead]))) lead++;
	bool got = !v.empty() && (look(lead, false, false) || (lead && look(0, false, false)));
	for (size_t i = v.size(); !got && i-- > 1;) { got = look(i, true, true) || (i + own + 2 >= v.size() && look(i, false, true) && from + n == v.size()); if (!got) n = 0; }
	std::wstring o;
	if (got) {
		named = true;
		size_t a = from, b = from + n;
		if (a && a <= lead) a = 0; // "oi, fulano"
		const std::wstring end = v[b - 1];
		if (a && b == v.size() && wcschr(L".!?", end.back()) && iswalnum(v[a - 1].back())) v[a - 1] += end.back();
		v.erase(v.begin() + a, v.begin() + b);
	}
	for (auto &x : v) o += (o.empty() ? L"" : L" ") + x;
	while (!o.empty() && wcschr(L" ,.-!?", o.front())) o.erase(o.begin());
	while (!o.empty() && wcschr(L" ,", o.back())) o.pop_back();
	return o;
}
// Tira o "Simone" (e um "oi" ou "ei" colado nele) do começo, do fim ou do meio da frase.
static std::wstring DropName(const std::wstring &t, bool &named)
{
	if (!Padrao()) return DropOwn(t, named);
	named = false;
	std::vector<std::wstring> v;
	std::wstring w;
	for (wchar_t c : t + L" ") if (c == L' ') { if (!w.empty()) v.push_back(w); w.clear(); } else w += c;
	for (size_t i = 0; i < v.size();) {
		if (i + 1 < v.size() && v[i].size() < 4 && IsName(Plain(v[i]) + Plain(v[i + 1]), true)) { v[i] += v[i + 1]; v.erase(v.begin() + i + 1); } // "si mone"; "sim, onde" não é
		if (!IsName(Plain(v[i]))) { i++; continue; }
		named = true;
		const bool stop = i && wcschr(L".!?", v[i].back()); // o nome fechava a frase: a pontuação passa para a palavra de antes
		if (stop && iswalnum(v[i - 1].back())) v[i - 1] += v[i].back();
		v.erase(v.begin() + i);
		if (i == 1 && v.size() >= 1) { const auto a = Plain(v[0]); if (a == L"oi" || a == L"ei" || a == L"o" || a == L"e" || a == L"hey" || a == L"ola") { v.erase(v.begin()); i = 0; } }
	}
	std::wstring o;
	for (auto &x : v) o += (o.empty() ? L"" : L" ") + x;
	while (!o.empty() && wcschr(L" ,.-", o.front())) o.erase(o.begin());
	while (!o.empty() && wcschr(L" ,", o.back())) o.pop_back();
	return o;
}

// O nome escrito como soa em português, sem espaços: "Rocket League" e "roquete ligue" ficam quase iguais.
static std::wstring Sound(const std::wstring &t)
{
	std::wstring s = Plain(t), o;
	static const wchar_t *R[][2] = {{L"ph", L"f"}, {L"ck", L"k"}, {L"qu", L"k"}, {L"th", L"d"}, {L"gh", L""}, {L"ee", L"i"}, {L"ea", L"i"}, {L"oo", L"u"}, {L"sh", L"x"}, {L"ch", L"x"}, {L"gue", L"g"}, {L"ce", L"se"}, {L"ci", L"si"}, {L"c", L"k"}, {L"y", L"i"}, {L"w", L"u"}, {L"z", L"s"}, {L"h", L""}};
	for (auto &r : R) for (size_t p = 0; (p = s.find(r[0], p)) != std::wstring::npos; p += wcslen(r[1])) s.replace(p, wcslen(r[0]), r[1]);
	for (auto &w : Words(s)) { std::wstring q = w; if (q.size() > 3 && q.back() == L'e') q.pop_back(); for (wchar_t c : q) if (o.empty() || o.back() != c) o += c; }
	return o;
}
static float Alike(const std::wstring &a, const std::wstring &b)
{
	if (a.empty() || b.empty()) return 0;
	std::vector<int> p(b.size() + 1), q(b.size() + 1);
	for (size_t j = 0; j <= b.size(); j++) p[j] = (int)j;
	for (size_t i = 1; i <= a.size(); i++) {
		q[0] = (int)i;
		for (size_t j = 1; j <= b.size(); j++) q[j] = std::min({p[j] + 1, q[j - 1] + 1, p[j - 1] + (a[i - 1] != b[j - 1])});
		std::swap(p, q);
	}
	return 1 - (float)p[b.size()] / std::max(a.size(), b.size());
}
// Só troca pelo nome da lista quando o som é bem parecido; na dúvida, fica o que a pessoa disse.
static Str Game(const Str &said)
{
	const std::wstring s = Sound(W(said));
	float best = 0, next = 0;
	const wchar_t *g = nullptr;
	auto num = [](const std::wstring &t) { std::wstring o; for (wchar_t c : t) if (iswdigit(c)) o += c; return o; };
	const std::wstring n = num(s);
	for (auto j : JOGOS) if (num(j) == n) { const float a = Alike(s, Sound(j)); if (a > best) { next = best; best = a; g = j; } else if (a > next) next = a; }
	return g && best >= (s.size() < 7 ? .8f : .66f) && (best > .95f || best - next > .08f) ? U8(g) : said;
}

// ---------- As bibliotecas, carregadas só quando ligam ----------
#define SHERPA(X) X(CreateOfflineRecognizer) X(DestroyOfflineRecognizer) X(CreateOfflineStream) X(DestroyOfflineStream) X(AcceptWaveformOffline) X(DecodeOfflineStream) \
	X(GetOfflineStreamResult) X(DestroyOfflineRecognizerResult) X(CreateVoiceActivityDetector) X(VoiceActivityDetectorAcceptWaveform) X(VoiceActivityDetectorEmpty) \
	X(VoiceActivityDetectorDetected) X(VoiceActivityDetectorPop) X(VoiceActivityDetectorFront) X(DestroySpeechSegment) X(VoiceActivityDetectorReset) X(VoiceActivityDetectorFlush) \
	X(CreateOfflineTts) X(OfflineTtsGenerate) X(DestroyOfflineTtsGeneratedAudio)
#define LLAMA(X) X(backend_init) X(model_default_params) X(context_default_params) X(sampler_chain_default_params) X(model_load_from_file) X(init_from_model) X(model_get_vocab) \
	X(tokenize) X(token_to_piece) X(vocab_is_eog) X(get_memory) X(memory_clear) X(state_seq_get_size) X(state_seq_get_data) X(state_seq_set_data) X(batch_get_one) X(decode) \
	X(sampler_chain_init) X(sampler_chain_add) X(sampler_init_greedy) X(sampler_init_grammar) X(sampler_sample) X(sampler_free) X(log_set) X(free) X(model_free)
#define X(n) static decltype(&SherpaOnnx##n) S_##n;
SHERPA(X)
#undef X
#define X(n) static decltype(&llama_##n) L_##n;
LLAMA(X)
#undef X
static decltype(&ggml_backend_load_all_from_path) loadBackends;
static bool Libs()
{
	wchar_t p[MAX_PATH];
	GetModuleFileNameW(nullptr, p, MAX_PATH);
	*wcsrchr(p, L'\\') = 0;
	SetDllDirectoryW(p);
	const std::wstring d = p;
	auto open = [&](const wchar_t *n) { return LoadLibraryExW((d + L"\\" + n).c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32); };
	HMODULE s = open(L"sherpa-onnx-c-api.dll"), g = open(L"ggml.dll"), l = open(L"llama.dll");
	if (!s || !g || !l) return false;
	bool ok = true;
#define X(n) ok &= !!(S_##n = (decltype(S_##n))GetProcAddress(s, "SherpaOnnx" #n));
	SHERPA(X)
#undef X
#define X(n) ok &= !!(L_##n = (decltype(L_##n))GetProcAddress(l, "llama_" #n));
	LLAMA(X)
#undef X
	loadBackends = (decltype(loadBackends))GetProcAddress(g, "ggml_backend_load_all_from_path");
	if (!ok || !loadBackends) return false;
	loadBackends(U8(d).c_str());
	return true;
}

// ---------- Entender ----------
static const Lingua *fala_ = &LINGUAS[0]; // o idioma do app, em que ela responde
struct Act { const char *k; int id; const char *say; };
static const Act ACTS[] = {
	{"titulo", VOICE_TITLE, "trocar o título da live; depois vem o título novo"},
	{"jogo", VOICE_GAME, "trocar o jogo ou a categoria da live; depois vem o nome do jogo, igual ao que foi dito"},
	{"pausar", VOICE_PAUSE, "colocar o aviso de pausa: a pessoa vai sair, ir ao banheiro, buscar algo, já volta; depois vem a frase do aviso, só se ela disser uma"},
	{"voltar", VOICE_BACK, "tirar o aviso de pausa: a pessoa voltou"},
	{"live_iniciar", VOICE_GOLIVE, "entrar ao vivo"},
	{"live_encerrar", VOICE_ENDLIVE, "encerrar a live"},
	{"gravar", VOICE_REC, "começar a gravar"},
	{"gravar_parar", VOICE_RECOFF, "parar de gravar"},
	{"clipe", VOICE_CLIP, "salvar o que acabou de acontecer (os últimos segundos)"},
	{"clipe_iniciar", VOICE_MARK, "começar um clipe a partir de agora"},
	{"clipe_terminar", VOICE_MARKEND, "terminar o clipe que começou"},
	{"webcam_mostrar", VOICE_CAMON, "mostrar a webcam"},
	{"webcam_esconder", VOICE_CAMOFF, "esconder a webcam"},
	{"fundo_desfocar", VOICE_BLUR, "desfocar, borrar ou embaçar o fundo da webcam"},
	{"fundo_recortar", VOICE_CUT, "tirar, remover ou recortar o fundo da webcam"},
	{"fundo_normal", VOICE_BACKN, "voltar o fundo da webcam"},
	{"mic_mutar", VOICE_MUTE, "deixar o microfone mudo"},
	{"mic_ligar", VOICE_UNMUTE, "ligar o microfone"},
	{"som_volume", VOICE_VOL, "colocar o som do PC ou da música num volume de 0 a 100; depois vem o número"},
	{"som_aumentar", VOICE_PCUP, "aumentar o som do PC ou da música"},
	{"som_abaixar", VOICE_PCDOWN, "abaixar o som do PC ou da música"},
	{"som_mutar", VOICE_PCMUTE, "deixar o som do PC mudo"},
	{"som_ligar", VOICE_PCON, "ligar o som do PC"},
	{"musica_tocar", VOICE_PLAY, "dar play ou pausar a música"},
	{"musica_proxima", VOICE_NEXT, "próxima música"},
	{"musica_anterior", VOICE_PREV, "música anterior"},
	{"horas", VOICE_TIME, "dizer que horas são"},
	{"estado", VOICE_LIVE, "dizer se está ao vivo e há quanto tempo"},
	{"tela_cheia", VOICE_FULL, "colocar o app em tela cheia"},
	{"tela_cheia_sair", VOICE_UNFULL, "sair da tela cheia"},
	{"desfazer", VOICE_UNDO, "desfazer a última mudança"},
	{"ajuda", VOICE_HELP, "dizer o que ela sabe fazer"},
};
static const char *EX[][2] = {
	{"troca o jogo pra Fortnite", "jogo: Fortnite"}, {"vou jogar Roblox agora", "jogo: Roblox"}, {"muda pra blaque torne", "jogo: blaque torne"}, {"troca a categoria pra Música", "jogo: Música"},
	{"título novo, sexta do terror", "titulo: sexta do terror"}, {"já volto, vou pegar um café", "pausar"}, {"vou ali, escreve volto já", "pausar: volto já"},
	{"tô de volta", "voltar"}, {"oi, voltei gente", "voltar"}, {"já cheguei", "voltar"}, {"embaça meu fundo", "fundo_desfocar"}, {"borra o fundo que tá feio", "fundo_desfocar"}, {"some com o meu fundo", "fundo_recortar"},
	{"esconde minha câmera", "webcam_esconder"}, {"mostra a câmera", "webcam_mostrar"}, {"deixa a música em vinte", "som_volume: 20"}, {"e bota o som em 40%", "som_volume: 40"}, {"abaixa um pouco isso", "som_abaixar"},
	{"passa essa música", "musica_proxima"}, {"guarda essa jogada", "clipe"}, {"não grava não", "nada: Tudo bem, não vou gravar."}, {"me empresta dinheiro", "nada: Isso eu não sei fazer."},
	{"compra esse jogo pra mim", "nada: Isso eu não consigo fazer."}, {"tudo bem com você", "conversar: Tudo ótimo por aqui! E você, bora fazer uma live?"}, {"quanto é dois mais dois", "conversar: Dois mais dois dá quatro."},
	{"I'll be right back", "pausar"}, {"hide my camera", "webcam_esconder"}, {"change the game to Minecraft", "jogo: Minecraft"}, {"sube la música", "som_aumentar"}, {"cambia el título a noche de terror", "titulo: noche de terror"},
	{"je reviens dans cinq minutes", "pausar"}, {"stell die Lautstärke auf dreißig", "som_volume: 30"}, {"zaraz wracam", "pausar"}, {"schowaj kamerę", "webcam_esconder"}, {"сделай музыку тише", "som_abaixar"}, {"wat is de tijd", "horas"},
	{"conta uma piada", "conversar: Por que o jogo foi ao médico? Porque estava com bug!"}};
static std::wstring outDir; // no teste a fala vai para arquivo, sem som
static double folga = 120; // segundos sem pergunta até soltar a memória
struct Mind {
	llama_model *m = nullptr;
	llama_context *c = nullptr;
	const llama_vocab *v = nullptr;
	std::vector<uint8_t> base; // o estado depois de ler as regras: cada pedido parte daqui, sem reler tudo
	Str grammar;
	std::vector<Str> scenes, want; // want: as cenas pedidas pelo app
	std::wstring file;
	int threads = 2;
	double used = 0;
	// Parada, ela devolve uns 3 GB ao PC. As regras já lidas ficam guardadas, então voltar é só abrir o arquivo.
	void Free()
	{
		if (c) L_free(c);
		if (m) L_model_free(m);
		c = nullptr; m = nullptr; v = nullptr;
	}
	// Com memória sobrando no PC ela fica pronta: abrir de novo demora, e quem chamou espera.
	static bool Room() { MEMORYSTATUSEX q{sizeof q}; return GlobalMemoryStatusEx(&q) && q.ullAvailPhys > 5ull << 30; }
	void Rest() { if (m && Now() - used > folga && (folga < 60 || !Room() || Now() - used > folga * 10)) { Free(); if (!outDir.empty()) Out("teste\tsoltou"); } }
	bool Ready()
	{
		used = Now();
		if (!m && !Load()) { Free(); return false; }
		return !base.empty() || Rules(want);
	}
	void Scenes(const std::vector<Str> &s) { if (s != want) { want = s; base.clear(); } }
	std::vector<llama_token> Tok(const Str &s, bool special)
	{
		std::vector<llama_token> t(s.size() + 8);
		t.resize(std::max(0, L_tokenize(v, s.data(), (int)s.size(), t.data(), (int)t.size(), false, special)));
		return t;
	}
	bool Feed(std::vector<llama_token> t)
	{
		for (size_t i = 0; i < t.size(); i += 256)
			if (L_decode(c, L_batch_get_one(t.data() + i, (int)std::min<size_t>(256, t.size() - i)))) return false;
		return true;
	}
	bool Load()
	{
		auto mp = L_model_default_params();
		mp.load_mode = LLAMA_LOAD_MODE_NONE; // sem mapear o arquivo: a memória não fica com o modelo duas vezes
		mp.n_gpu_layers = 0; // a placa de vídeo fica livre para o jogo e para a live
		static ggml_backend_dev_t none[] = {nullptr};
		mp.devices = none;
		m = L_model_load_from_file(U8(file).c_str(), mp);
		if (!m) return false;
		auto cp = L_context_default_params();
		cp.n_ctx = 3072; cp.n_batch = cp.n_ubatch = 256; cp.n_seq_max = 1; cp.n_threads = cp.n_threads_batch = threads;
		c = L_init_from_model(m, cp);
		v = L_model_get_vocab(m);
		return c && v;
	}
	static Str Safe(const Str &s) { Str o; for (char k : s) if (k != '"' && k != '\\' && (unsigned char)k >= 32) o += k; return o; }
	bool Rules(const std::vector<Str> &sc)
	{
		scenes.clear();
		for (auto &x : sc) scenes.push_back(Safe(x));
		const Str eu = Safe(U8(nome));
		Str p = "<|im_start|>system\nVocê é " + Str(homem ? "o " : "a ") + eu + ", assistente de voz de um app de live. O texto veio de reconhecimento de voz e pode ter erros: escolha a ação mais provável pelo som. A pessoa pode falar em qualquer idioma; as ações são as mesmas. "
			"Responda com UMA linha: a ação, e depois de dois-pontos o conteúdo quando houver.\nAções:\ncena: trocar para uma cena da lista; depois vem o nome exato da cena\n";
		Str g = "root ::= ";
		for (auto &a : ACTS) {
			p += Str(a.k) + ": " + a.say + "\n";
			g += '"' + Str(a.k) + '"' + (a.id == VOICE_TITLE || a.id == VOICE_GAME ? " \": \" t" : a.id == VOICE_PAUSE ? " (\": \" t)?" : a.id == VOICE_VOL ? " \": \" n" : "") + " | ";
		}
		Str list, ex;
		for (auto &s : scenes) if (!s.empty()) { list += (list.empty() ? "" : "; ") + s; g += "\"cena: " + s + "\" | "; if (ex.empty()) ex = s; }
		p += "conversar: pergunta ou conversa com a assistente; depois vem a resposta verdadeira, como se fala em voz alta: uma frase inteira, simpática e sem abreviar\nnada: não é um pedido, é um pedido para NÃO fazer, ou é algo fora desta lista; depois vem o que dizer\n"
			"Cenas da pessoa: " + list + "\nPara mostrar uma tela ou câmera sozinha, use cena. Nunca diga que fez algo.\n";
		if (fala_ != LINGUAS) p += Str("As respostas de conversar e nada são sempre em ") + fala_->name + ", mesmo que os exemplos estejam em outro idioma.\n";
		if (homem) p += "Ao falar de você, use o masculino.\n";
		p += "Exemplos:\n";
		if (!ex.empty()) p += "bota a cena " + ex + " => cena: " + ex + "\n";
		static const char *ALL[][2] = {{"don't record", "nada: Okay, I won't record."}, {"lend me some money", "nada: That's something I can't do."}, {"how are you", "conversar: I'm doing great! How about you, ready to stream?"}, {"what is two plus two", "conversar: Two plus two is four."},
			{"tell me a joke", "conversar: Why did the game go to the doctor? Because it had a bug!"}};
		for (auto &e : EX) if (fala_ == LINGUAS || (strncmp(e[1], "nada", 4) && strncmp(e[1], "conversar", 9))) p += Str(e[0]) + " => " + e[1] + "\n";
		if (fala_ != LINGUAS) for (auto &e : ALL) p += Str(e[0]) + " => " + e[1] + "\n";
		p += fala_ == LINGUAS ? "qual o seu nome => conversar: Sou " + Str(homem ? "o " : "a ") + eu + (homem ? ", seu" : ", sua") + " assistente de live.\n" : "what's your name => conversar: I'm " + eu + ", your streaming assistant.\n";
		p.pop_back();
		grammar = g + "\"conversar: \" t | \"nada: \" t\nt ::= [^\\n\"]{1,140}\nn ::= [0-9] | [1-9] [0-9] | \"100\"\n";
		L_memory_clear(L_get_memory(c), true);
		if (!Feed(Tok(p + "<|im_end|>\n<|im_start|>user\n", true))) return false;
		base.resize(L_state_seq_get_size(c, 0));
		return L_state_seq_get_data(c, base.data(), base.size(), 0) > 0;
	}
	Str Ask(const Str &said)
	{
		if (!Ready()) return "";
		L_memory_clear(L_get_memory(c), true);
		if (!L_state_seq_set_data(c, base.data(), base.size(), 0)) return "";
		auto t = Tok(said.substr(0, 600), false), e = Tok("<|im_end|>\n<|im_start|>assistant\n<think>\n\n</think>\n\n", true);
		t.insert(t.end(), e.begin(), e.end());
		if (!Feed(t)) return "";
		auto *s = L_sampler_chain_init(L_sampler_chain_default_params());
		auto *gr = L_sampler_init_grammar(v, grammar.c_str(), "root");
		if (!gr) { L_sampler_free(s); return ""; }
		L_sampler_chain_add(s, gr);
		L_sampler_chain_add(s, L_sampler_init_greedy());
		Str o;
		for (int i = 0; i < 70; i++) {
			llama_token k = L_sampler_sample(s, c, -1);
			if (L_vocab_is_eog(v, k)) break;
			char b[256];
			const int n = L_token_to_piece(v, k, b, sizeof b, 0, false);
			if (n > 0) o.append(b, n);
			if (L_decode(c, L_batch_get_one(&k, 1))) break;
		}
		L_sampler_free(s);
		return o;
	}
};

// ---------- Estado ----------
static std::wstring dir, micId;
static Mind mind;
static const SherpaOnnxOfflineRecognizer *ear;
static const SherpaOnnxOfflineTts *mouth;
static std::atomic<bool> quit{false};
static std::atomic<double> mute{0}, armed{-1e9}, asked{-1e9}; // até quando não ouve a própria voz; chamou pelo nome; o app fez uma pergunta de sim ou não
static std::mutex qM;
static std::condition_variable qC;
struct Job { std::vector<float> pcm; Str text; std::vector<Str> scenes; int kind; double at; }; // 0 som, 1 texto pronto (teste), 2 cenas novas, 3 nome novo
static std::deque<Job> jobs;
static std::atomic<bool> hot{false}; // tem alguém falando agora
static void Push(Job j) { { std::lock_guard<std::mutex> g(qM); if (j.kind == 0 && jobs.size() > 4) return; jobs.push_back(std::move(j)); } qC.notify_one(); }

// Voz baixa ou microfone longe: sobe o som até um nível bom antes de ouvir.
static std::vector<float> Level(std::vector<float> p)
{
	float top = 0;
	std::vector<float> e;
	for (size_t i = 0; i + 320 <= p.size(); i += 320) { float q = 0; for (int k = 0; k < 320; k++) q = std::max(q, fabsf(p[i + k])); e.push_back(q); }
	if (e.empty()) return p;
	std::sort(e.begin(), e.end());
	top = e[(size_t)(e.size() * .95f)]; // um estalo sozinho não conta
	const float g = top > 0 ? std::clamp(.5f / top, .5f, 60.f) : 1;
	for (float &x : p) x = std::clamp(x * g, -1.f, 1.f);
	return p;
}
static Str Hear(const std::vector<float> &in)
{
	const auto p = Level(in);
	auto *s = S_CreateOfflineStream(ear);
	S_AcceptWaveformOffline(s, 16000, p.data(), (int)p.size());
	S_DecodeOfflineStream(ear, s);
	auto *r = S_GetOfflineStreamResult(s);
	Str t = r && r->text ? r->text : "";
	S_DestroyOfflineRecognizerResult(r);
	S_DestroyOfflineStream(s);
	return t;
}
static void Tell(int id, bool named, const Str &arg = "") { Out("faz\t" + std::to_string(id) + "\t" + (named ? "1" : "0") + "\t" + arg); }
// "Clipa isso" no meio de qualquer frase: "nossa, clipa isso aí!". É o pedido que mais importa sair na hora, e um clipe a mais não atrapalha.
static bool ClipSaid(const std::wstring &p)
{
	const auto v = Words(p);
	auto in = [](const std::wstring &w, std::initializer_list<const wchar_t *> l) { for (auto x : l) if (w == x) return true; return false; };
	for (size_t i = 0; i < v.size(); i++) {
		const std::wstring &w = v[i], a = i ? v[i - 1] : L"", b = i + 1 < v.size() ? v[i + 1] : L"", c = i + 2 < v.size() ? v[i + 2] : L"";
		// O ouvido troca letras: "flipa isso", "klipa isso", "clip eyes" (clipa aí).
		const bool verb = in(w, {L"clipa", L"clipar", L"clip", L"klipa", L"flipa", L"glipa", L"eclipa", L"clipe", L"clipo", L"clippa", L"clipei", L"clipea", L"clippe"});
		if (in(w, {L"clipaisso", L"clipaiso", L"clipeisso"})) return true;
		if (verb && !in(a, {L"nao", L"o", L"um", L"esse", L"este", L"no", L"do", L"meu", L"seu", L"os", L"video"})) {
			if (v.size() == 1 && w != L"clipe" && w != L"clipei") return true;
			if (in(b, {L"isso", L"isto", L"iso", L"essa", L"esse", L"esta", L"ai", L"eyes", L"agora", L"la", L"pra", L"tudo", L"simone", L"that", L"this", L"it", L"eso", L"esto", L"ca", L"das", L"questo"})) return true;
			if (b == L"a" && c == L"live") return true;
		}
		if (in(w, {L"faz", L"faca", L"salva", L"cria", L"guarda", L"tira"}) && a != L"nao" && in(b, {L"um", L"o", L"esse", L"este"}) && in(c, {L"clipe", L"clip", L"klipe"})) return true;
	}
	return false;
}
// "Então", "aí", "por favor": o que sobra em volta de um pedido não muda o pedido.
static std::wstring Core(const std::wstring &p)
{
	auto v = Words(p);
	auto cut = [](const std::wstring &w) { for (auto x : {L"o", L"oh", L"e", L"ei", L"ai", L"entao", L"ta", L"ah", L"agora", L"beleza", L"gente", L"por", L"favor", L"la"}) if (w == x) return true; return false; };
	while (v.size() > 2 && cut(v.front())) v.erase(v.begin());
	while (v.size() > 2 && cut(v.back())) v.pop_back();
	std::wstring o;
	for (auto &w : v) o += (o.empty() ? L"" : L" ") + w;
	return o;
}
// O que o ouvido costuma trocar volta a ser o que a pessoa disse. O texto vem sem acento e sem pontuação.
static std::wstring Fix(const std::wstring &p)
{
	std::wstring s = L" " + p + L" ";
	for (auto &o : OUVE) { const std::wstring a = L" " + std::wstring(o[0]) + L" ", b = L" " + std::wstring(o[1]) + L" "; for (size_t i; (i = s.find(a)) != std::wstring::npos;) s.replace(i, a.size(), b); }
	for (size_t i; (i = s.find(L" o webcam ")) != std::wstring::npos;) s.replace(i, 10, L" a webcam ");
	for (size_t i; (i = s.find(L" ao webcam ")) != std::wstring::npos;) s.replace(i, 11, L" a webcam ");
	for (size_t i; (i = s.find(L" o o ")) != std::wstring::npos;) s.replace(i, 5, L" o ");
	return s.substr(1, s.size() - 2);
}
// A frase mais parecida da lista, em qualquer idioma. Devolve 0 quando fica em dúvida entre dois pedidos.
static int Close(const std::wstring &p, float need)
{
	for (auto &w : Words(p)) for (auto n : {L"nao", L"not", L"dont", L"don", L"no", L"non", L"pas", L"nicht", L"nunca", L"never"}) if (w == n) return 0; // "não grava": quem entende é o modelo
	static std::vector<std::pair<int, std::wstring>> all;
	if (all.empty()) {
		for (auto &d : DITOS) { std::wstring x; for (const wchar_t *c = d.say;; c++) if (*c == L'|' || !*c) { all.push_back({d.id, Sound(x)}); x.clear(); if (!*c) break; } else x += *c; }
		for (auto &f : FRASES) if (f.id != VOICE_WAKE) for (auto t : f.say) if (t) all.push_back({f.id, Sound(t)});
	}
	const std::wstring s = Sound(p);
	if (s.size() < 4) return 0;
	float best = 0, other = 0;
	int id = 0;
	for (auto &a : all) {
		const float q = Alike(s, a.second);
		if (q > best) { if (a.first != id) other = best; best = q; id = a.first; } else if (a.first != id && q > other) other = q;
	}
	return (best >= std::max(need, s.size() < 9 ? .88f : 0.f) && (best > .99f || best - other >= .05f)) || (need < .85f && s.size() > 13 && best >= .76f && best - other >= .12f) ? id : 0;
}
static Str held; // a frase parou no meio ("troca o jogo pra…"): espera o resto
static double heldAt = -1e9;
static bool Ouvido();
static void Aprende();
static bool late;
static bool Hangs(const std::wstring &p)
{
	const auto v = Words(p);
	if (v.empty()) return false;
	for (auto x : {L"pra", L"para", L"pro", L"o", L"a", L"de", L"do", L"da", L"e", L"em", L"no", L"na", L"to", L"the", L"my", L"and", L"el", L"la", L"le", L"il", L"den", L"die", L"das", L"titulo", L"jogo", L"cena", L"title", L"game"}) if (v.back() == x) return v.size() > 1;
	return false;
}
static void Heard(Str raw)
{
	const bool rest = !held.empty();
	if (rest) { raw = held + " " + raw; held.clear(); }
	Out("escutei\t" + raw); // só para a tela do comando de voz, quando ela está aberta
	bool named = false;
	std::wstring said = DropName(W(raw), named), p = Fix(Plain(said));
	bool open = named || Now() < armed;
	if (Now() < asked) { // sim ou não: só vale resposta clara
		static const wchar_t *Y[] = {L"yes", L"yeah", L"yes please", L"sure", L"si", L"si claro", L"oui", L"ja", L"da", L"tak", L"да", L"так", L"ναι", L"evet", L"igen", L"ano", L"go", L"do it", L"sim", L"pode", L"pode sim", L"confirma", L"confirmo", L"quero", L"quero sim", L"isso", L"isso mesmo", L"com certeza", L"claro", L"pode encerrar", L"pode comecar", L"encerra", L"comeca", L"vai", L"manda", L"sim pode", L"sim quero", L"ta bom", L"beleza"};
		static const wchar_t *N[] = {L"no", L"nope", L"no thanks", L"cancel", L"non", L"nein", L"nej", L"nee", L"nie", L"ne", L"nu", L"nem", L"hayir", L"нет", L"ні", L"οχι", L"nao", L"nao quero", L"cancela", L"deixa", L"deixa pra la", L"agora nao", L"ainda nao", L"espera", L"nao nao", L"para"};
		for (auto y : Y) if (p == y) { asked = -1e9; Tell(VOICE_YES, true); return; }
		for (auto n : N) if (p == n) { asked = -1e9; Tell(VOICE_NO, true); return; }
	}
	if (p.empty()) { if (named) { armed = Now() + 8; Tell(VOICE_WAKE, true); mind.Ready(); } return; } // já vai se preparando para o que vem

	if (!open) { // "Mone, encerra a live", "Demo, next song": o nome chegou torto, mas o pedido está inteiro
		const auto v = Words(p);
		if (v.size() > 2 && v[0].size() > 2 && v[0].size() < 9 && Alike(v[0], Glue(Plain(nome))) >= .5f) {
			const std::wstring q = p.substr(v[0].size() + 1);
			if (Close(Core(q), .86f)) { open = named = true; p = q; const size_t k = said.find(L' '); if (k != std::wstring::npos) said = said.substr(k + 1); }
		}
	}
	if (open && !rest && !late && Hangs(p) && !Close(Core(p), .9f)) { held = raw; heldAt = Now(); return; }
	const std::wstring core = Core(p);
	for (auto &f : FRASES) for (auto t : f.say) if (t && (p == Plain(t) || core == Plain(t))) {
		// Estas são curtas demais e aparecem em conversa comum: sem o nome, não valem.
		if ((f.id >= VOICE_WAKE || f.id == VOICE_CAM || f.id == VOICE_SCREEN || f.id == VOICE_BOTH || f.id == VOICE_BACKN) && !open) return;
		armed = f.id == VOICE_WAKE ? Now() + 8 : -1e9;
		Tell(f.id, open);
		return;
	}
	if (ClipSaid(open ? p : Plain(said))) { armed = -1e9; Tell(VOICE_CLIP, open); return; }
	if (!open) return;
	if (const int id = Close(core, .82f)) { armed = -1e9; Tell(id, true); return; } // sai na hora, sem precisar pensar
	armed = -1e9;
	Out("ouvi\t" + U8(said)); // para a pessoa conferir na tela; não fica guardado
	Out("pensa");
	SetPriorityClass(GetCurrentProcess(), NORMAL_PRIORITY_CLASS); // quem perguntou está esperando
	const std::wstring fixed = Fix(Plain(said));
	const Str r = mind.Ask(U8(fixed != Plain(said) ? fixed : said)); // com a palavra trocada já consertada
	SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
	const size_t c = r.find(": ");
	const Str k = r.substr(0, c);
	Str a = c == Str::npos ? "" : r.substr(c + 2);
	for (char &x : a) if (x == '\t') x = ' ';
	while (!a.empty() && a.back() == ' ') a.pop_back();
	if (k == "cena") { for (size_t i = 0; i < mind.scenes.size(); i++) if (mind.scenes[i] == a) { Tell(VOICE_SCENE, true, std::to_string(i)); return; } }
	else if (k == "conversar") { armed = Now() + 8; Tell(VOICE_CHAT, true, a); return; }
	else if (k == "nada") { Tell(VOICE_NOPE, true, a); return; }
	else for (auto &x : ACTS) if (k == x.k) {
		if ((x.id == VOICE_GAME || x.id == VOICE_TITLE) && Hangs(L"x " + Plain(W(a)))) break; // faltou o nome: melhor perguntar de novo
		 Tell(x.id, true, x.id == VOICE_GAME ? Game(a) : a); return; }
	Tell(VOICE_HUH, true);
}
static void Think()
{
	for (;;) {
		Job j;
		{
			std::unique_lock<std::mutex> l(qM);
			const bool some = qC.wait_for(l, std::chrono::milliseconds(!held.empty() ? 200 : folga < 20 ? 1000 : 10000), [] { return quit || !jobs.empty(); });
			if (quit) return;
			if (!some && !held.empty()) { // o resto não veio: vale o que foi dito
				if (Now() - heldAt < 2.2 || hot) continue;
				l.unlock();
				const Str t = held; held.clear(); late = true; Heard(t); late = false;
				continue;
			}
			if (!some) { l.unlock(); mind.Rest(); continue; }
			j = std::move(jobs.front());
			jobs.pop_front();
		}
		if (j.kind == 3) { // outro nome, com ela aberta
			homem = j.text[0] == 'h';
			const std::wstring n = W(j.text.substr(1));
			if (!Plain(n).empty() && n != nome) { nome = n; if (!Ouvido()) { Out("erro\tabrir"); _exit(1); } Aprende(); }
			mind.base.clear();
			Out("chama");
			if (mind.m && !mind.Ready()) Out("erro\tregras"); // as regras têm o nome: lê de novo
			continue;
		}
		if (j.kind == 2) { mind.Scenes(j.scenes); if (mind.m && !mind.Ready()) Out("erro\tregras"); continue; }
		const double t0 = Now();
		const Str t = j.kind ? j.text : Hear(j.pcm);
		const double t1 = Now();
		if (!outDir.empty()) Out("teste\touviu\t" + t); // só no teste
		if (!t.empty()) Heard(t);
		mind.Rest(); // conversa sem chamar a Simone não segura a memória
		if (!outDir.empty()) { char b[80]; sprintf_s(b, "teste\ttempo\t%.2f\t%.2f", t1 - t0, Now() - t1); Out(b); }
	}
}

// ---------- Falar ----------
static std::mutex sM;
static std::condition_variable sC;
static std::deque<std::pair<Str, Str>> says; // o texto e, no teste, o arquivo
static bool mix = false; // as vozes misturadas abriram
static std::atomic<int> voz{0}; // 0 a 2 mulher, 3 a 5 homem
static int Sid() { static const char *t = outDir.empty() ? nullptr : getenv("FYW_VOZES"); return t ? voz.load() : mix ? (fala_->kokoro ? (int)(fala_ - LINGUAS) : 0) * 6 + voz : voz > 2 ? 43 : fala_->kokoro ? fala_->voice : 42; }
static auto Faz(const Str &t, int sid) { static std::mutex m; std::lock_guard<std::mutex> g(m); return S_OfflineTtsGenerate(mouth, t.c_str(), sid, 1.0f); } // uma fala por vez
static void Wav(std::vector<char> &o, const std::vector<float> &a, DWORD sr)
{
	const DWORD n = (DWORD)a.size() * 2;
	o.resize(44 + n);
	auto d = [&](int i, DWORD x) { memcpy(&o[i], &x, 4); };
	memcpy(&o[0], "RIFF", 4); d(4, 36 + n); memcpy(&o[8], "WAVEfmt ", 8); d(16, 16); d(20, 1 | 1 << 16); d(24, sr); d(28, sr * 2); d(32, 2 | 16 << 16); memcpy(&o[36], "data", 4); d(40, n);
	for (size_t i = 0; i < a.size(); i++) { const short v = (short)(std::clamp(a[i], -1.f, 1.f) * 32767); memcpy(&o[44 + i * 2], &v, 2); }
}
static void Speak()
{
	int num = 0;
	for (;;) {
		std::pair<Str, Str> t;
		{
			std::unique_lock<std::mutex> l(sM);
			sC.wait(l, [] { return quit || !says.empty(); });
			if (quit) return;
			t = says.front();
			says.pop_front();
		}
		if (t.first[0] == 1) { const size_t e = t.first.find('\x01', 1); voz = atoi(t.first.substr(1, e - 1).c_str()); t.first.erase(0, e + 1); } // teste: a voz desta frase
		const double t0 = Now();
		const auto parts = fala::Partes(fala_ == LINGUAS ? fala::Dizer(W(t.first)) : W(t.first));
		std::vector<float> all;
		std::thread play;
		double first = 0;
		int rate = 24000;
		SetPriorityClass(GetCurrentProcess(), NORMAL_PRIORITY_CLASS); // quem perguntou está esperando
		for (size_t k = 0; k < parts.size() && !quit; k++) {
			auto *a = Faz(U8(parts[k]), Sid());
			if (!a || !a->n) { Out("erro\tfala"); if (a) S_DestroyOfflineTtsGeneratedAudio(a); continue; }
			std::vector<float> f(a->samples, a->samples + a->n);
			rate = a->sample_rate;
			S_DestroyOfflineTtsGeneratedAudio(a);
			fala::Pausas(f, rate, k + 1 == parts.size());
			if (!first) first = Now() - t0;
			if (!outDir.empty()) { all.insert(all.end(), f.begin(), f.end()); continue; }
			// Enquanto esta toca, a próxima já vai sendo feita.
			if (play.joinable()) play.join();
			mute = Now() + 60; // não obedece à própria voz
			play = std::thread([f = std::move(f), rate] { std::vector<char> w; Wav(w, f, rate); PlaySoundA(w.data(), nullptr, SND_MEMORY | SND_SYNC | SND_NODEFAULT); });
		}
		SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
		if (play.joinable()) { play.join(); mute = Now() + .5; if (armed > t0) armed = Now() + 8; } // o tempo de responder conta do fim da fala
		if (outDir.empty()) Out("calou");
		if (!outDir.empty() && !all.empty()) {
			std::vector<char> w;
			Wav(w, all, rate);
			const std::wstring f = outDir + L"\\" + (t.second.empty() ? L"simone" + std::to_wstring(num++) + L".wav" : W(t.second));
			if (FILE *q = _wfopen(f.c_str(), L"wb")) { fwrite(w.data(), 1, w.size(), q); fclose(q); }
			char b[80]; sprintf_s(b, "teste\tfalou\t%.2f\t%.2f", first, (double)all.size() / rate); Out(b);
		}
	}
}

// ---------- Ouvir ----------
static const SherpaOnnxVoiceActivityDetector *vad;
static std::vector<float> pend, past; // past: os últimos segundos do microfone, sem mexer no volume
static long long pastAt, took; // onde começa o "past" e até onde já foi ouvido, contando do último recomeço
static float loud = .02f; // o volume da pessoa nos últimos segundos
static void Audio(const float *p, size_t n)
{
	if (Now() < mute) { if (!pend.empty() || !past.empty() || hot) { S_VoiceActivityDetectorReset(vad); pend.clear(); past.clear(); pastAt = took = 0; hot = false; Out("ouve\t1"); } return; }
	pend.insert(pend.end(), p, p + n);
	past.insert(past.end(), p, p + n);
	size_t i = 0;
	float b[512];
	for (; i + 512 <= pend.size(); i += 512) {
		// Quem fala baixo também conta: o detector ouve com o volume ajustado.
		float top = 0;
		for (int k = 0; k < 512; k++) top = std::max(top, fabsf(pend[i + k]));
		loud = top > loud ? loud + (top - loud) * .5f : std::max(.004f, loud * .996f);
		const float g = std::clamp(.35f / loud, 1.f, 24.f);
		for (int k = 0; k < 512; k++) b[k] = std::clamp(pend[i + k] * g, -1.f, 1.f);
		S_VoiceActivityDetectorAcceptWaveform(vad, b, 512);
	}
	pend.erase(pend.begin(), pend.begin() + i);
	const bool h = S_VoiceActivityDetectorDetected(vad) != 0;
	if (h != hot) { hot = h; Out(h ? "ouve\t2" : "ouve\t1"); }
	while (!S_VoiceActivityDetectorEmpty(vad)) {
		auto *s = S_VoiceActivityDetectorFront(vad);
		// O detector demora a perceber que alguém começou a falar, e o nome dela se perdia: volta um pouco no tempo e pega do começo.
		const long long end = s->start + s->n, from = std::max({s->start - 11200ll, took, pastAt}), to = std::min(end + 1600, pastAt + (long long)past.size());
		Job j{{}, "", {}, 0, Now()};
		if (to > from) j.pcm.assign(past.begin() + (size_t)(from - pastAt), past.begin() + (size_t)(to - pastAt));
		took = to;
		S_DestroySpeechSegment(s);
		S_VoiceActivityDetectorPop(vad);
		if (!j.pcm.empty()) Push(std::move(j));
	}
	if (past.size() > 16000 * 24) { const size_t cut = past.size() - 16000 * 18; past.erase(past.begin(), past.begin() + cut); pastAt += cut; }
}
static const wchar_t *Mic() // devolve o motivo quando o microfone para
{
	IMMDeviceEnumerator *e = nullptr; IMMDevice *d = nullptr; IAudioClient *c = nullptr; IAudioCaptureClient *r = nullptr;
	WAVEFORMATEX f{WAVE_FORMAT_IEEE_FLOAT, 1, 16000, 64000, 4, 32, 0};
	const wchar_t *why = L"mic";
	HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&e));
	if (SUCCEEDED(hr)) {
		if (micId.empty() || FAILED(e->GetDevice(micId.c_str(), &d))) hr = e->GetDefaultAudioEndpoint(eCapture, eConsole, &d);
		if (SUCCEEDED(hr)) hr = d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **)&c);
		if (SUCCEEDED(hr)) hr = c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 2000000, 0, &f, nullptr);
		if (SUCCEEDED(hr)) hr = c->GetService(IID_PPV_ARGS(&r));
		if (SUCCEEDED(hr)) hr = c->Start();
		if (hr == E_ACCESSDENIED) why = L"bloqueado";
		if (SUCCEEDED(hr)) Out("ouve\t1");
		std::vector<float> zero;
		while (SUCCEEDED(hr) && !quit) {
			Sleep(30);
			UINT32 n = 0;
			while (SUCCEEDED(hr = r->GetNextPacketSize(&n)) && n) {
				BYTE *b; DWORD fl;
				if (FAILED(hr = r->GetBuffer(&b, &n, &fl, nullptr, nullptr))) break;
				if (fl & AUDCLNT_BUFFERFLAGS_SILENT) { zero.assign(n, 0); Audio(zero.data(), n); } else Audio((float *)b, n);
				r->ReleaseBuffer(n);
			}
		}
	}
	if (r) r->Release(); if (c) c->Release(); if (d) d->Release(); if (e) e->Release();
	return why;
}
static void Listen()
{
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	for (bool told = false; !quit;) {
		const wchar_t *w = Mic();
		if (quit) break;
		if (!told) Out("erro\t" + U8(w));
		told = true;
		for (int i = 0; i < 20 && !quit; i++) Sleep(100);
	}
	CoUninitialize();
}
static void File(const std::wstring &p) // teste: um arquivo no lugar do microfone
{
	FILE *f = _wfopen(p.c_str(), L"rb");
	if (!f) { Out("erro\tarquivo"); return; }
	std::vector<char> b(20 << 20);
	b.resize(fread(b.data(), 1, b.size(), f));
	fclose(f);
	DWORD sr = 16000;
	size_t at = 12, n = 0;
	while (at + 8 <= b.size()) { DWORD z; memcpy(&z, &b[at + 4], 4); if (!memcmp(&b[at], "fmt ", 4)) memcpy(&sr, &b[at + 12], 4); if (!memcmp(&b[at], "data", 4)) { at += 8; n = std::min<size_t>(z, b.size() - at) / 2; break; } at += 8 + z + (z & 1); }
	std::vector<float> o;
	for (double x = 0; x + 1 < (double)n; x += sr / 16000.) { short s; memcpy(&s, &b[at + (size_t)x * 2], 2); o.push_back(s / 32768.f); }
	o.insert(o.begin(), 8000, 0.f);
	o.insert(o.end(), 16000, 0.f);
	Audio(o.data(), o.size());
}

// ---------- Baixar ----------
struct Need { const wchar_t *host, *path, *file; long long size; const char *sha; const wchar_t *has; }; // has: o que prova que já foi aberto
static const Need NEEDS[] = {
	{L"github.com", L"/k2-fsa/sherpa-onnx/releases/download/asr-models/silero_vad.onnx", L"silero_vad.onnx", 643854, "9e2449e1087496d8d4caba907f23e0bd3f78d91fa552479bb9c23ac09cbb1fd6", nullptr},
	{L"github.com", L"/k2-fsa/sherpa-onnx/releases/download/tts-models/kokoro-multi-lang-v1_0.tar.bz2", L"voz.tar.bz2", 349886476, "60703707bc05ccd48d60e1eb723f38b07d6e474795a0b6a588d7220400e0f7a4", L"kokoro-multi-lang-v1_0"},
	{L"github.com", L"/k2-fsa/sherpa-onnx/releases/download/asr-models/sherpa-onnx-nemo-parakeet-tdt-0.6b-v3-int8.tar.bz2", L"ouvido.tar.bz2", 488251891, "a2bc508667e1016024d4a335627c1f3d866a0b9e70a2279fed299b18e756e3d1", L"sherpa-onnx-nemo-parakeet-tdt-0.6b-v3-int8"},
	{L"huggingface.co", L"/unsloth/Qwen3.5-4B-GGUF/resolve/main/Qwen3.5-4B-Q4_K_M.gguf", L"Qwen3.5-4B-Q4_K_M.gguf", 2740937888, "00fe7986ff5f6b463e62455821146049db6f9313603938a70800d1fb69ef11a4", nullptr}};
static long long Size(const std::wstring &p) { WIN32_FILE_ATTRIBUTE_DATA a; return GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a) ? (long long)a.nFileSizeHigh << 32 | a.nFileSizeLow : -1; }
static Str Sha(const std::wstring &p)
{
	BCRYPT_ALG_HANDLE a; BCRYPT_HASH_HANDLE h; BYTE d[32]; Str o;
	FILE *f = _wfopen(p.c_str(), L"rb");
	if (!f) return "";
	BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, nullptr, 0);
	BCryptCreateHash(a, &h, nullptr, 0, nullptr, 0, 0);
	std::vector<BYTE> b(4 << 20);
	while (size_t n = fread(b.data(), 1, b.size(), f)) BCryptHashData(h, b.data(), (ULONG)n, 0);
	fclose(f);
	BCryptFinishHash(h, d, 32, 0); BCryptDestroyHash(h); BCryptCloseAlgorithmProvider(a, 0);
	for (BYTE x : d) { char t[3]; sprintf_s(t, "%02x", x); o += t; }
	return o;
}
static bool Get(const Need &n, const std::wstring &to, long long before, long long total)
{
	long long have = std::max(0ll, Size(to));
	if (have > n.size) { DeleteFileW(to.c_str()); have = 0; }
	if (have == n.size) return true;
	HINTERNET s = WinHttpOpen(L"BeleroStream", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0), c = WinHttpConnect(s, n.host, 443, 0), r = WinHttpOpenRequest(c, L"GET", n.path, nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE);
	const std::wstring h = L"Range: bytes=" + std::to_wstring(have) + L"-";
	DWORD code = 0, z = 4;
	bool ok = r && WinHttpSendRequest(r, have ? h.c_str() : nullptr, (DWORD)-1, nullptr, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr) &&
		  WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &z, nullptr) && (code == 206 || code == 200);
	FILE *f = ok ? _wfopen(to.c_str(), have && code == 206 ? L"ab" : L"wb") : nullptr;
	if (f && code == 200) have = 0;
	std::vector<char> b(1 << 20);
	int was = -1;
	while (f && !quit) {
		DWORD k = 0;
		if (!WinHttpReadData(r, b.data(), (DWORD)b.size(), &k) || !k) break;
		if (fwrite(b.data(), 1, k, f) != k || (have += k) > n.size) break;
		const int pc = (int)((before + have) * 1000 / total);
		if (pc != was) { was = pc; Out("baixa\t" + std::to_string(pc)); }
	}
	if (f) fclose(f);
	WinHttpCloseHandle(r); WinHttpCloseHandle(c); WinHttpCloseHandle(s);
	return have == n.size;
}
static int Download()
{
	long long total = 0, done = 0;
	for (auto &n : NEEDS) total += n.size;
	CreateDirectoryW(dir.c_str(), nullptr);
	ULARGE_INTEGER fr{};
	if (GetDiskFreeSpaceExW(dir.c_str(), &fr, nullptr, nullptr) && fr.QuadPart < 6ull << 30) { Out("erro\tdisco"); return 1; }
	for (auto &n : NEEDS) {
		const std::wstring f = dir + L"\\" + n.file, part = f + L".parte", ok = dir + L"\\" + (n.has ? n.has : n.file);
		if (GetFileAttributesW(ok.c_str()) == INVALID_FILE_ATTRIBUTES) {
			bool got = false;
			for (int t = 0; t < 6 && !got && !quit; t++) { if (t) Sleep(2000); got = Get(n, part, done, total); }
			if (quit) return 1;
			if (!got) { Out("erro\tinternet"); return 1; }
			Out("confere");
			if (Sha(part) != n.sha) { DeleteFileW(part.c_str()); Out("erro\tassinatura"); return 1; } // veio diferente do original: não usa
			if (!n.has) { if (!MoveFileExW(part.c_str(), f.c_str(), MOVEFILE_REPLACE_EXISTING)) { Out("erro\tdisco"); return 1; } }
			else { // abre numa pasta à parte e só depois põe no lugar: se parar no meio, nada fica pela metade
				const std::wstring tmp = dir + L"\\abrindo";
				CreateDirectoryW(tmp.c_str(), nullptr);
				wchar_t sys[MAX_PATH]; GetSystemDirectoryW(sys, MAX_PATH);
				std::wstring cmd = L"\"" + std::wstring(sys) + L"\\tar.exe\" -xf \"" + part + L"\" -C \"" + tmp + L"\"";
				// Se o download for parado, quem está abrindo o pacote para junto.
				HANDLE job = CreateJobObjectW(nullptr, nullptr);
				JOBOBJECT_EXTENDED_LIMIT_INFORMATION li{};
				li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
				SetInformationJobObject(job, JobObjectExtendedLimitInformation, &li, sizeof li);
				STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{}; DWORD ex = 1;
				if (CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, nullptr, &si, &pi)) { AssignProcessToJobObject(job, pi.hProcess); ResumeThread(pi.hThread); WaitForSingleObject(pi.hProcess, INFINITE); GetExitCodeProcess(pi.hProcess, &ex); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
				CloseHandle(job);
				if (ex || !MoveFileExW((tmp + L"\\" + n.has).c_str(), ok.c_str(), 0)) { Out("erro\tabrir"); return 1; }
				RemoveDirectoryW(tmp.c_str());
				DeleteFileW(part.c_str());
			}
		}
		done += n.size;
		Out("baixa\t" + std::to_string((int)(done * 1000 / total)));
	}
	Out("baixou");
	return 0;
}

// As seis vozes de cada idioma: cada uma é uma voz do modelo ou a mistura de duas ou três, na ordem de Sid(). O peso é em décimos.
struct Mistura { int a, pa, b, pb; };
#include "vozes.h"
static Str Vozes(const Str &K)
{
	if (const char *t = outDir.empty() ? nullptr : getenv("FYW_VOZES")) return t;
	const Str was = K + "voices.bin", now = K + "vozes-1.bin";
	const long long size = Size(W(was));
	if (Size(W(now)) == size) return now;
	std::vector<float> v((size_t)std::max(0ll, size) / 4), o;
	FILE *f = _wfopen(W(was).c_str(), L"rb");
	const bool ok = f && fread(v.data(), 4, v.size(), f) == v.size();
	if (f) fclose(f);
	const size_t one = 510 * 256;
	if (!ok || v.size() != one * 54) return was;
	o = v;
	for (int k = 0; k < 36; k++) { const auto &m = MISTURAS[k]; for (size_t i = 0; i < one; i++) o[k * one + i] = (v[m.a * one + i] * m.pa + v[m.b * one + i] * m.pb) / (m.pa + m.pb); }
	const std::wstring tmp = W(now) + L".novo";
	f = _wfopen(tmp.c_str(), L"wb");
	const bool put = f && fwrite(o.data(), 4, o.size(), f) == o.size();
	if (f && fclose(f)) return was;
	return put && MoveFileExW(tmp.c_str(), W(now).c_str(), MOVEFILE_REPLACE_EXISTING) ? now : was;
}
static bool Boca(int threads)
{
	const Str K = U8(dir) + "\\kokoro-multi-lang-v1_0\\";
	const Str km = K + "model.onnx", kv = Vozes(K), kt = K + (fala_ == LINGUAS && fala::Sons(W(K)) ? "tokens-pt.txt" : "tokens.txt"), kd = K + "espeak-ng-data";
	SherpaOnnxOfflineTtsConfig tc{};
	tc.model.kokoro.model = km.c_str(); tc.model.kokoro.voices = kv.c_str(); tc.model.kokoro.tokens = kt.c_str(); tc.model.kokoro.data_dir = kd.c_str(); tc.model.kokoro.lang = fala_->kokoro ? fala_->kokoro : "pt-br"; tc.model.kokoro.length_scale = 1;
	tc.model.num_threads = std::min(4, threads); tc.model.provider = "cpu"; tc.max_num_sentences = 1; tc.silence_scale = 1; // as pausas quem ajusta é a fala.h
	for (auto &f : {km, kv, kt}) if (Size(W(f)) <= 0) { Out("erro\tfalta"); return false; }
	mix = kv.size() > 10 && kv.find("vozes-") != Str::npos;
	return (mouth = S_CreateOfflineTts(&tc)) != nullptr;
}
static int nucleos = 2;
static bool Ouvido() // abre quem escuta, já com a ajuda para o nome escolhido
{
	const Str D = U8(dir), A = D + "\\sherpa-onnx-nemo-parakeet-tdt-0.6b-v3-int8\\";
	const Str enc = A + "encoder.int8.onnx", dec = A + "decoder.int8.onnx", joi = A + "joiner.int8.onnx", tok = A + "tokens.txt";
	SherpaOnnxOfflineRecognizerConfig rc{};
	rc.feat_config.sample_rate = 16000; rc.feat_config.feature_dim = 80;
	rc.model_config.transducer.encoder = enc.c_str(); rc.model_config.transducer.decoder = dec.c_str(); rc.model_config.transducer.joiner = joi.c_str();
	rc.model_config.tokens = tok.c_str(); rc.model_config.num_threads = std::min(4, nucleos); rc.model_config.provider = "cpu"; rc.model_config.model_type = "nemo_transducer";
	rc.decoding_method = "greedy_search";
	// Uma ajuda para as palavras daqui, que ele quase nunca escreve certo sozinho.
	const Str hw = D + "\\palavras.txt", bv = A + "bpe.vocab";
	if (Size(W(bv)) > 0 && !getenv("FYW_SEM_AJUDA")) if (FILE *f = _wfopen(W(hw).c_str(), L"wb")) {
		fputs((U8(nome) + " :1.5\n").c_str(), f);
		fputs("webcam :1.5\nmuta o microfone :1.5\nclipa isso :1.5\nclipa :1.0\nclip that :1.0\nend the stream :1.5\n", f);
		fclose(f);
		rc.decoding_method = "modified_beam_search"; rc.max_active_paths = 4; rc.hotwords_file = hw.c_str(); rc.hotwords_score = 1.5f;
		rc.model_config.modeling_unit = "bpe"; rc.model_config.bpe_vocab = bv.c_str();
	}
	for (auto &f : {enc, dec, joi, tok}) if (Size(W(f)) <= 0) { Out("erro\tfalta"); return false; }
	if (ear) S_DestroyOfflineRecognizer(ear);
	ear = S_CreateOfflineRecognizer(&rc);
	return ear != nullptr;
}
// Nome novo: ela mesma fala o nome com as seis vozes, ouve e guarda como o ouvido escreve. Fica num arquivo, para fazer uma vez só.
static void Aprende()
{
	apelidos.clear();
	if (Padrao() || !ear || !mouth) return;
	const std::wstring f = dir + L"\\nome.txt";
	const Str key = "1 " + Str(fala_->code) + " " + U8(nome);
	{
		const Str was = fala::Le(f);
		std::vector<Str> l(1);
		for (char c : was) if (c == '\n') l.emplace_back(); else l.back() += c;
		if (l[0] == key && outDir.empty()) { for (size_t i = 1; i < l.size(); i++) if (!l[i].empty()) apelidos.push_back(W(l[i])); return; }
	}
	static const char *POR[][3] = {{"pt", "abaixa o som", "próxima música"}, {"en", "next song", "what time is it"}, {"es", "siguiente canción", "qué hora es"}, {"fr", "chanson suivante", "quelle heure est-il"}, {"it", "prossima canzone", "che ore sono"}};
	const char **q = POR[0];
	for (auto &x : POR) if (!strcmp(x[0], fala_->code)) q = x;
	const std::wstring N = Glue(Plain(nome));
	Str all = key + "\n";
	for (int k = 0; k < 6 && !quit; k++) {
		const Str say = U8(nome) + ", " + q[1 + k % 2] + ".";
		auto *a = Faz(U8(fala_ == LINGUAS ? fala::Dizer(W(say)) : W(say)), mix ? (fala_->kokoro ? (int)(fala_ - LINGUAS) : 0) * 6 + k : Sid());
		if (!a) continue;
		std::vector<float> p(4000, 0.f); // de 24 mil para 16 mil amostras por segundo
		for (int i = 0; i + 2 < a->n; i += 3) { p.push_back(a->samples[i]); p.push_back((a->samples[i + 1] + a->samples[i + 2]) / 2); }
		p.insert(p.end(), 4000, 0.f);
		S_DestroyOfflineTtsGeneratedAudio(a);
		const std::wstring t = Plain(W(Hear(p))), e = Plain(W(q[1 + k % 2]));
		if (!outDir.empty()) Out("teste\tnome\t" + U8(t));
		if (t.size() <= e.size() + 1 || t.compare(t.size() - e.size(), e.size(), e)) continue;
		const std::wstring g = Glue(t.substr(0, t.size() - e.size()));
		static const wchar_t *COMUM[] = {L"voce", L"agora", L"isso", L"vamos", L"gente", L"cara", L"mano", L"tipo", L"para", L"entao", L"beleza", L"olha", L"nossa", L"hoje", L"aqui", L"muito", L"porque", L"quando", L"como", L"esse", L"essa", L"okay", L"well", L"what", L"this", L"that", L"there"};
		bool no = g.size() < 4 || g == N || Alike(Sound(g), Sound(nome)) < .4f;
		for (auto c : COMUM) no |= g == c;
		for (auto &x : apelidos) no |= x == g;
		if (!no) { apelidos.push_back(g); all += U8(g) + "\n"; }
	}
	if (!quit && outDir.empty()) fala::Poe(f, all);
}
static bool Open(int threads)
{
	if (!Libs()) { Out("erro\tprograma"); return false; }
	L_log_set([](ggml_log_level, const char *, void *) {}, nullptr);
	L_backend_init();
	nucleos = threads;
	const Str D = U8(dir);
	const Str vm = D + "\\silero_vad.onnx";
	SherpaOnnxVadModelConfig vc{};
	vc.silero_vad.model = vm.c_str(); vc.silero_vad.threshold = .5f; vc.silero_vad.min_silence_duration = .45f; vc.silero_vad.min_speech_duration = .2f; vc.silero_vad.window_size = 512; vc.silero_vad.max_speech_duration = 14;
	vc.sample_rate = 16000; vc.num_threads = 1; vc.provider = "cpu";
	if (Size(W(vm)) <= 0) { Out("erro\tfalta"); return false; }
	if (!Ouvido()) return false;
	if (!Boca(threads)) return false;
	vad = S_CreateVoiceActivityDetector(&vc, 30);
	Aprende();
	return ear && mouth && vad && (mind.file = dir + L"\\Qwen3.5-4B-Q4_K_M.gguf", mind.threads = threads, mind.Load());
}
static std::vector<Str> Tabs(const Str &s) { std::vector<Str> v(1); for (char c : s) if (c == '\t') v.emplace_back(); else v.back() += c; return v; }
int wmain(int n, wchar_t **a)
{
	_setmode(_fileno(stdin), _O_BINARY); _setmode(_fileno(stdout), _O_BINARY);
	bool down = false, noMic = false, only = false; // only: só fala, para a pessoa ouvir uma voz antes de escolher
	for (int i = 1; i < n; i++) {
		const std::wstring k = a[i];
		if (k == L"--pasta" && i + 1 < n) dir = a[++i];
		else if (k == L"--mic" && i + 1 < n) micId = a[++i];
		else if (k == L"--teste" && i + 1 < n) { outDir = a[++i]; noMic = true; }
		else if (k == L"--idioma" && i + 1 < n) { const Str q = U8(a[++i]).substr(0, 2); for (auto &x : LINGUAS) if (q == x.code) fala_ = &x; }
		else if (k == L"--nome" && i + 1 < n) nome = a[++i];
		else if (k == L"--voz" && i + 1 < n) { voz = std::clamp(_wtoi(a[++i]), 0, 5); homem = voz > 2; }
		else if (k == L"--so-fala") only = true;
		else if (k == L"--baixar") down = true;
	}
	if (dir.empty() || Plain(nome).empty()) return 2;
	// A vez é sempre da live e do jogo.
	SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
	std::vector<Str> first;
	std::thread(([&, down] {
		Str l;
		for (int c;;) { // o app fechou o cano: sai junto com ele
			if ((c = fgetc(stdin)) == EOF) { quit = true; Sleep(down ? 400 : 100); _exit(0); }
			if (c == '\r') continue;
			if (c != '\n') { l += (char)c; continue; }
			auto v = Tabs(l);
			l.clear();
			if (v[0] == "sai") { quit = true; Sleep(down ? 400 : 50); _exit(0); }
			else if (v[0] == "cenas") { v.erase(v.begin()); Push({{}, "", v, 2, 0}); }
			else if (v[0] == "diz" && v.size() > 1) { { std::lock_guard<std::mutex> g(sM); says.clear(); says.push_back({v[1], v.size() > 2 ? v[2] : ""}); } mute = Now() + 6; sC.notify_one(); }
			else if (v[0] == "voz" && v.size() > 1) voz = outDir.empty() ? std::clamp(atoi(v[1].c_str()), 0, 5) : atoi(v[1].c_str());
			else if (v[0] == "nome" && v.size() > 2 && !v[1].empty()) Push({{}, v[1].substr(0, 1) + v[2], {}, 3, 0}); // "h" ou "m" e o nome
			else if (v[0] == "pergunta") asked = Now() + 14;
			else if (!outDir.empty() && v[0] == "falar" && v.size() > 2) { { std::lock_guard<std::mutex> g(sM); says.push_back({(v.size() > 3 ? "\x01" + v[3] + "\x01" : Str()) + v[1], v[2]}); } sC.notify_one(); }
			else if (!outDir.empty() && v[0] == "jogo" && v.size() > 1) Out("teste\tjogo\t" + Game(v[1]));
			else if (!outDir.empty() && v[0] == "texto" && v.size() > 1) Push({{}, v[1], {}, 1, 0});
			else if (!outDir.empty() && v[0] == "arquivo" && v.size() > 1) { mute = 0; File(W(v[1])); }
		}
	})).detach();
	if (down) { const int r = Download(); fflush(stdout); _exit(r); }
	const int cores = (int)std::thread::hardware_concurrency();
	if (const char *f = outDir.empty() ? nullptr : getenv("FYW_FOLGA")) folga = atof(f);
	if (only) {
		if (!Libs() || !Boca(std::clamp(cores / 3, 2, 6))) { Out("erro\tabrir"); _exit(1); }
		std::thread(Speak).detach();
		Out("pronta\t0");
		Sleep(INFINITE);
	}
	const double t0 = Now();
	if (!Open(std::clamp(cores / 3, 2, 6))) { Out("erro\tabrir"); _exit(1); }
	{ // as cenas chegam antes de tudo; sem elas, começa com nenhuma
		Job j; bool got = false;
		for (int i = 0; i < 30 && !got; i++) { { std::lock_guard<std::mutex> g(qM); for (auto q = jobs.begin(); q != jobs.end(); ++q) if (q->kind == 2) { j = *q; jobs.erase(q); got = true; break; } } if (!got) Sleep(50); }
		mind.want = j.scenes;
		if (!mind.Ready()) { Out("erro\tregras"); _exit(1); }
	}
	std::thread(Speak).detach();
	std::thread(Think).detach();
	char b[64]; sprintf_s(b, "pronta\t%.1f", Now() - t0);
	Out(b);
	if (!noMic) Listen();
	Sleep(INFINITE);
}
