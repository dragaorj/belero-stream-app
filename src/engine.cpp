#include "pacote.h"
#include "engine.h"
#include <thread>
#include <map>
#include <memory>
#include <list>
#include <functional>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <random>
#include <objbase.h>
#ifdef _WIN32
#include <dshow.h>
#endif
#include <algorithm>
using std::max;
using std::min;
#include <objidl.h>
#include <gdiplus.h>
#include <shlobj.h>
#include <wincrypt.h>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include "arte.h"
#include "atraso.h"
#include <obs.h>
#include <graphics/matrix4.h>
#include <obs-audio-controls.h>
#ifndef _WIN32
#include "porta/motor.h"
#endif

Cfg cfg;
bool paused = false;
void (*cfgPlain)() = nullptr;
std::wstring dataDir, videoDir;
std::atomic<float> levelMic{-100.f}, levelDesk{-100.f};

static const int BW = 1920, BH = 1080;
static HWND wnd;
static FILE *logf_;
static obs_display_t *display[7]; // 0 e 1 prévias, 2 miniatura, 4 e 5 o que está no ar (modo estúdio)
std::atomic<int> camSel{-1}, selEl{0};
std::atomic<unsigned> camSelColor{0xFFFFFF};
std::atomic<float> pvZ[2]{1.f, 1.f}, pvX[2], pvY[2];
std::atomic<DockBox> dockMe[2], dockTo[2];
std::atomic<float> guideX[2] = {-1.f, -1.f}, guideY[2] = {-1.f, -1.f};
std::wstring pauseOver;
// A live deitada e a em pé usam as mesmas fontes, arrumadas de dois jeitos.
struct Set { obs_scene_t *sc; obs_sceneitem_t *win[2], *screen[2], *cam, *back, *text, *title, *clock, *chat, *whole; };
// 0 e 1: o que vai para a live, deitado e em pé. 2 e 3: a prévia do modo estúdio.
static Set sets[4];
static std::atomic<bool> studio{false};
static int edSlot, liveSlot; // qual das duas capturas de tela cada lado usa
static bool livePaused, liveSee, liveCam;
static obs_source_t *screens[2], *wins[2], *camE, *maskE, *camV[2], *maskV[2]; // V: a versão em pé tem a sua forma, porque o recorte dela é outro (0 no ar, 1 na prévia)
static bool Resting2() { return paused && !studio; } // na prévia do modo estúdio a pausa não aparece
static Set &Ed(int k) { return sets[studio ? k + 2 : k]; }
bool StudioOn() { return studio; }
struct Live { obs_source_t *src; obs_sceneitem_t *it[4]; };
static std::map<int, Live> made;    // fontes dos itens adicionados
static std::recursive_mutex itemsMx; // a prévia lê a lista em outra linha de execução
static std::wstring NamesNow() { std::wstring s; for (size_t g = 1; g < cfg.grpName.size(); g++) s += cfg.grpName[g] + L";"; return s; }
static void NamesRead(const std::wstring &s)
{
	cfg.grpName.assign(1, L"");
	std::wstring q;
	for (wchar_t c : s) if (c == L';') { cfg.grpName.push_back(q); q.clear(); } else q += c;
	if (!q.empty()) cfg.grpName.push_back(q);
}
static obs_source_t *colorF, *sharpF, *greenF;
static obs_source_t *screen, *cam, *mic, *desk, *text, *back, *titleS, *clockS, *chatS, *winS, *duckF, *maskF, *noiseF, *countF, *bigF, *backF;
static obs_fader_t *fMic, *fDesk;
static obs_volmeter_t *mMic, *mDesk;
static obs_encoder_t *venc, *aenc, *aencVoz, *aencSem, *vencV, *vencR;
static obs_view_t *viewV, *viewR, *viewL;
static obs_source_t *bigS[2]; // a cena desenhada em 1440p ou 4K: para o arquivo e para a live
static int bigH[2] = {2160, 2160};
static obs_video_info ovi;
static bool forceX264;
static int camFallback; // 0 o melhor tamanho da câmera, 1 o 720p, 2 o que ela preferir
static int camW, camH, camWait;
static std::atomic<bool> camTried{true}; // a câmera já respondeu ao último pedido, com imagem ou com recusa
static int camBack, camTries; // meios segundos na imagem reduzida e quantas vezes já tentou voltar para a melhor
static void GrpTidy();
struct Out { obs_output_t *out; obs_service_t *svc; int state; bool cut; }; // cut: já foi cortada, só falta o aviso de que parou
static Out outs[O_COUNT];

// ---------- texto e configurações ----------
std::string U8(const std::wstring &w)
{
	int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
	std::string s(n, 0);
	WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), s.data(), n, nullptr, nullptr);
	return s;
}
std::wstring W(const std::string &s)
{
	int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
	std::wstring w(n, 0);
	MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), w.data(), n);
	return w;
}
static bool SvgFit(Item &t);
static obs_data_t *ItemData(const Item &t);
static void CutRead(const std::wstring &s, float *c)
{
	int v[4] = {};
	swscanf_s(s.c_str(), L"%d,%d,%d,%d", v, v + 1, v + 2, v + 3);
	for (int i = 0; i < 4; i++) c[i] = min(950, max(0, v[i])) / 1000.f;
	if (c[0] + c[2] > .95f || c[1] + c[3] > .95f) c[0] = c[1] = c[2] = c[3] = 0;
}
static std::wstring CutText(const float *c)
{
	std::wstring s;
	for (int i = 0; i < 4; i++) s += (i ? L"," : L"") + std::to_wstring((int)lroundf(c[i] * 1000));
	return s;
}
static std::wstring iniOther; // com ele, LoadCfg lê de outro arquivo
static std::wstring Ini() { return iniOther.empty() ? dataDir + L"\\config.ini" : iniOther; }
// A pasta do app mudou de nome. O que foi salvo com o caminho antigo passa a apontar para o novo, em caminho comum ou em endereço file:///.
std::vector<std::pair<std::wstring, std::wstring>> movedDirs;
void PathFix(std::wstring &s)
{
	auto put = [&](const std::wstring &a, const std::wstring &b) {
		for (size_t p = 0; s.size() >= a.size() && p + a.size() <= s.size(); p++) {
			if (_wcsnicmp(s.c_str() + p, a.c_str(), a.size())) continue;
			const wchar_t next = p + a.size() < s.size() ? s[p + a.size()] : 0;
			if (next && next != L'\\' && next != L'/') continue; // "Fyw Studio 2" é outra pasta
			s.replace(p, a.size(), b);
			p += b.size() - 1;
		}
	};
	for (auto &m : movedDirs) {
		std::wstring a = m.first, b = m.second;
		put(a, b);
		for (auto *q : {&a, &b}) for (auto &c : *q) if (c == L'\\') c = L'/';
		put(a, b);
		for (auto *q : {&a, &b}) for (size_t p = 0; (p = q->find(L' ', p)) != std::wstring::npos;) q->replace(p, 1, L"%20");
		put(a, b);
	}
}
static std::wstring OptText(const SndOpt &o);
static void OptRead(const wchar_t *sec, const std::wstring &k, SndOpt &o);
static int GI(const wchar_t *k, int d) { return (int)GetPrivateProfileIntW(L"app", k, d, Ini().c_str()); }
// Um texto com várias linhas não cabe numa linha do arquivo de ajustes: a quebra vai como um sinal e volta ao ler.
static std::wstring Linhas(std::wstring s, bool le) { for (auto &c : s) if (c == (le ? L'\x1f' : L'\n')) c = le ? L'\n' : L'\x1f'; return s; }
static std::wstring GS(const wchar_t *sec, const wchar_t *k)
{
	std::vector<wchar_t> b(8192);
	GetPrivateProfileStringW(sec, k, L"", b.data(), (DWORD)b.size(), Ini().c_str());
	return b.data();
}
static thread_local std::map<std::wstring, std::wstring> *sink; // com ele, SaveCfg só anota em vez de gravar
// Cada gravação do Windows reescreve o arquivo inteiro. Lendo ele uma vez antes, só o que mudou é gravado.
static thread_local std::map<std::wstring, std::wstring> *known;
static std::wstring Low(std::wstring s) { for (auto &c : s) c = towlower(c); return s; }
static bool KnownRead(std::map<std::wstring, std::wstring> &m)
{
	FILE *f = _wfopen(Ini().c_str(), L"rb");
	if (!f) return false;
	std::vector<wchar_t> b;
	wchar_t part[4096];
	for (size_t n; (n = fread(part, 2, 4096, f)) > 0;) b.insert(b.end(), part, part + n);
	fclose(f);
	if (b.empty() || b[0] != 0xFEFF) return false;
	std::wstring sec;
	bool use = false;
	for (size_t i = 1; i < b.size();) {
		size_t e = i;
		while (e < b.size() && b[e] != L'\n') e++;
		std::wstring l(b.begin() + i, b.begin() + e);
		i = e + 1;
		if (!l.empty() && l.back() == L'\r') l.pop_back();
		if (!l.empty() && l[0] == L'[') {
			sec = Low(l.substr(1, l.find(L']') - 1)) + L"|";
			use = m.emplace(sec, L"").second; // repetida: para o Windows só a primeira existe
			continue;
		}
		const size_t q = l.find(L'=');
		if (!use || q == std::wstring::npos || l[0] == L';') continue;
		m.emplace(sec + Low(l.substr(0, q)), l.substr(q + 1));
	}
	return true;
}
static void PS(const wchar_t *sec, const wchar_t *k, const std::wstring &v)
{
	if (sink) { (*sink)[std::wstring(sec) + L"|" + k] = v; return; }
	if (known) {
		const std::wstring at = Low(sec) + L"|" + Low(k);
		auto i = known->find(at);
		if (i != known->end() && i->second == v) return;
		(*known)[at] = v;
	}
	WritePrivateProfileStringW(sec, k, v.c_str(), Ini().c_str());
}
static void PI(const wchar_t *k, int v) { PS(L"app", k, std::to_wstring(v)); }
// ---------- temas da pessoa ----------
// No arquivo: número|degradê|lado claro|lado escuro|nome. Cada lado: fundo, blocos, destaque, as três luzes, o que foi à mão e os blocos de cor própria (com * quando à mão).
MyLook *MyAt(int b)
{
	if (b >= MY_B) for (auto &t : cfg.looks) if (t.id == (b - MY_B) / 2) return &t;
	return nullptr;
}
int MyId(const std::vector<MyLook> &v)
{
	static std::random_device r;
	for (;;) {
		const int id = 1 + (int)(r() % 16000);
		bool has = false;
		for (auto &t : v) has |= t.id == id;
		if (!has) return id;
	}
}
static std::wstring MyText(const MyLook &t)
{
	std::wstring o = std::to_wstring(t.id) + (t.grad ? L"|1" : L"|0");
	for (const MySide &s : t.s) {
		wchar_t n[80];
		swprintf_s(n, L"|%06X %06X %06X %06X %06X %06X %X", s.bg, s.block, s.acc, s.g[0], s.g[1], s.g[2], s.own);
		o += n;
		for (auto &q : s.dye) { swprintf_s(n, L"%06X", q.second & 0xFFFFFF); o += L" " + q.first + (q.second & MY_HAND ? L"=*" : L"=") + n; }
		for (auto &q : s.fx) if (q.second & 0xFF000000) { swprintf_s(n, L"%08X", q.second); o += L" " + q.first + L":=" + n; }
	}
	return o + L"|" + t.name;
}
static bool MyRead(const std::wstring &s, MyLook &t)
{
	size_t at[5] = {0};
	for (int i = 1; i < 5; i++) if ((at[i] = s.find(L'|', at[i - 1]) + 1) == 0) return false;
	t.id = _wtoi(s.c_str());
	t.grad = s[at[1]] == L'1';
	t.name = s.substr(at[4], 24);
	if (t.id < 1 || t.id > 16000 || t.name.empty()) return false;
	for (int k = 0; k < 2; k++) {
		MySide &d = t.s[k];
		std::wistringstream q(s.substr(at[2 + k], at[3 + k] - at[2 + k] - 1));
		for (unsigned *p : {&d.bg, &d.block, &d.acc, &d.g[0], &d.g[1], &d.g[2], &d.own}) { if (!(q >> std::hex >> *p)) return false; *p &= 0xFFFFFF; }
		for (std::wstring w; d.dye.size() < 80 && q >> w;) {
			const size_t e = w.find(L'=');
			if (e == w.npos) continue;
			std::wstring b = w.substr(0, e);
			const bool fx = !b.empty() && b.back() == L':';
			if (fx) b.pop_back();
			if (!(fx && b == L"blocos") && b != L"barra" && b != L"pag" && b != L"nav" && !(b.size() > 1 && b.size() < 4 && (b[0] == L'p' || b[0] == L'd') && b.find_first_not_of(L"0123456789", 1) == b.npos)) continue;
			if (fx) { const unsigned v = wcstoul(w.c_str() + e + 1, nullptr, 16); if (v >> 25 <= 100) d.fx[b] = v; continue; }
			const bool hand = w[e + 1] == L'*';
			d.dye[b] = (unsigned)(wcstoul(w.c_str() + e + 1 + hand, nullptr, 16) & 0xFFFFFF) | (hand ? MY_HAND : 0);
		}
	}
	return true;
}
static void MySave()
{
	PI(L"temas_meus", (int)cfg.looks.size());
	for (size_t i = 0; i < cfg.looks.size(); i++) PS(L"app", (L"tema_meu" + std::to_wstring(i)).c_str(), MyText(cfg.looks[i]));
}

// As chaves ficam cifradas pelo Windows: só abrem neste usuário e neste PC.
static std::wstring Seal(const std::wstring &v)
{
	if (v.empty()) return L"";
	std::string k = U8(v);
	DATA_BLOB in{(DWORD)k.size(), (BYTE *)k.data()}, out{};
	if (!CryptProtectData(&in, L"Belero Stream", nullptr, nullptr, nullptr, 0, &out)) return L"";
	std::wstring hex;
	wchar_t h[3];
	for (DWORD i = 0; i < out.cbData; i++) { swprintf(h, 3, L"%02x", out.pbData[i]); hex += h; }
	LocalFree(out.pbData);
	return hex;
}
static std::wstring Unseal(const std::wstring &hex)
{
	std::vector<BYTE> b(hex.size() / 2);
	if (b.empty()) return L"";
	for (size_t i = 0; i < b.size(); i++) b[i] = (BYTE)wcstoul(hex.substr(i * 2, 2).c_str(), nullptr, 16);
	DATA_BLOB in{(DWORD)b.size(), b.data()}, out{};
	if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, 0, &out)) return L"";
	std::string s((char *)out.pbData, out.cbData);
	LocalFree(out.pbData);
	return W(s);
}
static const wchar_t *SEC[P_COUNT] = {L"twitch", L"youtube", L"kick", L"tiktok", L"instagram", L"facebook", L"kwai", L"x", L"linkedin", L"outra"};
static std::wstring CornText(int s);
static int Clamp(int v, int n) { return v < 0 || v >= n ? 0 : v; }

void LoadCfg()
{
	// Sem este começo, o Windows grava o arquivo sem acentos.
	if (GetFileAttributesW(Ini().c_str()) == INVALID_FILE_ATTRIBUTES)
		if (FILE *f = _wfopen(Ini().c_str(), L"wb")) { fwrite("\xFF\xFE", 1, 2, f); fclose(f); }
	cfg.scene = Clamp(GI(L"cena", 0), 3);
	cfg.shape = Clamp(GI(L"forma", SHAPE_SOFT), SHAPE_COUNT);
	for (int s = 0; s < 2; s++) {
		std::wstring t = GS(L"app", (L"cam_cantos" + std::to_wstring(s)).c_str());
		int v[8];
		if (swscanf(t.c_str(), L"%d-%d-%d-%d-%d-%d-%d-%d", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7) == 8)
			for (int i = 0; i < 4; i++) { cfg.cornK[s][i] = Clamp(v[i * 2], 3); cfg.cornN[s][i] = min(50, max(0, v[i * 2 + 1])); }
	}
	for (int k = 0; k < 2; k++) {
		std::wstring n = std::to_wstring(k);
		cfg.camX[k] = GI((L"cam_x" + n).c_str(), (int)(cfg.camX[k] * 1000)) / 1000.f;
		cfg.camY[k] = GI((L"cam_y" + n).c_str(), (int)(cfg.camY[k] * 1000)) / 1000.f;
		CutRead(GS(L"app", (L"cam_corte" + n).c_str()), cfg.camCut[k]);
		cfg.camS[k] = min(1.f, max(.08f, GI((L"cam_t" + n).c_str(), (int)(cfg.camS[k] * 1000)) / 1000.f));
	}
	cfg.view = Clamp(GI(L"previa", 2), 3);
	cfg.screenOn = GI(L"tela", 1); cfg.showClock = GI(L"contador", 0); cfg.showTitle = GI(L"mostra_titulo", 0);
	cfg.tight = GI(L"coladinho", 0);
	cfg.musW = GS(L"app", L"musica_larg");
	cfg.camReady = GI(L"webcam_pronta", 1);
	cfg.hideMic = GI(L"som_sem_mic", 0);
	cfg.hidePc = GI(L"som_sem_pc", 0);
	{
		int seen = 0, v[5];
		for (int i = 0; i < 5; i++) { v[i] = Clamp(GI((L"lugar" + std::to_wstring(i)).c_str(), i), 5); seen |= 1 << v[i]; }
		if (seen == 31) memcpy(cfg.slot, v, sizeof v);
	}
	cfg.layout = GS(L"app", L"arrumacao"); cfg.layV = GI(L"arrumacao_versao", 0);
	cfg.freeLock = GI(L"livre_trancado", 0) != 0;
	cfg.curZ = max(0, min(2, GI(L"cursor_grande", 0)));
	cfg.blind = max(0, min(4, GI(L"daltonismo", 0))); cfg.txt = max(0, min(2, GI(L"texto_tamanho", 0))); cfg.kbZ = max(0, min(3, GI(L"teclado_tamanho", 1)));
	cfg.contrast = GI(L"alto_contraste", 0) != 0; cfg.bold = GI(L"letra_grossa", 0) != 0; cfg.solid = GI(L"sem_transparencia", 0) != 0; cfg.calm = GI(L"menos_animacao", 0) != 0;
	cfg.ring = GI(L"contorno_forte", 0) != 0; cfg.read = GI(L"ler_em_voz_alta", 0) != 0; cfg.kb = GI(L"teclado_virtual", 0) != 0;
	cfg.dots = GS(L"app", L"barra_botoes"); cfg.dotsOff = GS(L"app", L"barra_outra");
	cfg.blockZ = GS(L"app", L"blocos_tamanho");
	cfg.ui = min(140, max(60, GI(L"interface_tamanho", 100)));
	cfg.layoutTall = GS(L"app", L"arrumacao_pe");
	for (int k = 0; k < 2; k++) {
		const std::wstring n = std::to_wstring(k);
		cfg.free[k] = GI((L"livre" + n).c_str(), 0) != 0;
		cfg.freeL[k] = GS(L"app", (L"livre_blocos" + n).c_str());
		cfg.nav[k] = min(4, max(0, GI((L"barra_lugar" + n).c_str(), 0)));
		cfg.navT[k] = min(112, max(60, GI((L"barra_altura" + n).c_str(), 76)));
		cfg.navW[k] = min(220, max(60, GI((L"barra_largura" + n).c_str(), 76)));
	}
	cfg.lang = GS(L"app", L"idioma");
	if (cfg.lang.empty()) {
		// Primeira vez: usa o idioma do Windows, se tiver.
		wchar_t w[85] = L"";
		GetUserDefaultLocaleName(w, 85);
		cfg.lang = w;
	}
	cfg.tray = GI(L"fechar_na_bandeja", 0);
	cfg.recOpen = GI(L"grava_abrir", 1) != 0;
	cfg.cut = GI(L"cortar", 0) != 0; cfg.cutMode = GI(L"cortar_modo", 0) != 0; cfg.cutMs = min(10000, max(1000, GI(L"cortar_ms", 2000))); cfg.recLive = GI(L"grava_live", 0) != 0;
	cfg.trayTip = GI(L"bandeja_aviso", 0);
	for (int i = 0; i < 10; i++) cfg.dock[i] = max(0, GI((L"painel" + std::to_wstring(i)).c_str(), 0));
	cfg.use = (GI(L"consumo", 31) & 31) | (GI(L"consumo_net", 1) ? 32 : 0); cfg.useApp = GI(L"consumo_app", 0) != 0; cfg.two = GI(L"modo_estudio", 0); cfg.sepSnd = GI(L"som_separado", 1); cfg.vodMus = GI(L"vod_sem_musica", 0) != 0; cfg.ytMus = GI(L"youtube_sem_musica", 0) != 0; cfg.winOn = GI(L"som_windows", 1); cfg.winHide = GI(L"som_windows_fora", 0);
	cfg.winVol = min(100, max(0, GI(L"vol_windows", 100))) / 100.f;
	{
		// programa|ligado|escondido|volume|nome, só dos que foram mexidos
		cfg.apps.clear();
		std::wstringstream ls(GS(L"app", L"programas"));
		for (std::wstring one; std::getline(ls, one, L'<') && cfg.apps.size() < 60;) {
			std::wstringstream f(one);
			std::wstring a, b, c, d, e, m;
			std::getline(f, a, L'|'); std::getline(f, b, L'|'); std::getline(f, c, L'|'); std::getline(f, d, L'|'); std::getline(f, e, L'|'); std::getline(f, m, L'|');
			if (a.empty()) continue;
			AppSnd s;
			s.exe = a; s.on = b != L"0"; s.hide = c == L"1"; s.vol = min(1.f, max(0.f, _wtoi(d.c_str()) / 1000.f)); s.name = e; s.mus = m.empty() ? -1 : m != L"0";
			cfg.apps.push_back(s);
		}
	}
	cfg.preSoft = GI(L"previas_desfocadas", 1) != 0; cfg.care = GI(L"cuidar_da_live", 1) != 0; cfg.micTell = GI(L"avisar_mudo", 1) != 0;
	cfg.duck = GI(L"abaixar", 0); cfg.soundUp = GI(L"som_em_pe", 1); cfg.platWide = GI(L"plataformas_largas", 1);
	cfg.title = GS(L"app", L"titulo");
	cfg.game = GS(L"app", L"jogo");
	for (int i = 0; i < P_COUNT; i++) { cfg.titleP[i] = GS(L"app", (L"titulo" + std::to_wstring(i + 1)).c_str()); cfg.gameP[i] = GS(L"app", (L"jogo" + std::to_wstring(i + 1)).c_str()); }
	cfg.cRes = Clamp(GI(L"minha_res", 1), 6); cfg.cFps = Clamp(GI(L"minha_fps", 1), 2); cfg.cBit = GI(L"minha_kbps", 8000);
	cfg.recQ = Clamp(GI(L"gravacao", 1), 4); cfg.showChat = GI(L"chat_na_live", 0);
	cfg.camLock = GI(L"trava_webcam", GI(L"webcam_trancada", 0) ? 3 : 0) & 3;
	cfg.scrLock = GI(L"trava_tela", 0) & 3;
	for (int e = 0; e < 3; e++) {
		cfg.elLock[e] = GI((L"trava_peca" + std::to_wstring(e)).c_str(), GI((L"peca_trancada" + std::to_wstring(e)).c_str(), 0) ? 3 : 0) & 3;
		for (int k = 0; k < 2; k++) {
			std::wstring n = std::to_wstring(e) + std::to_wstring(k);
			cfg.elX[e][k] = GI((L"peca_x" + n).c_str(), (int)(cfg.elX[e][k] * 1000)) / 1000.f;
			cfg.elY[e][k] = GI((L"peca_y" + n).c_str(), (int)(cfg.elY[e][k] * 1000)) / 1000.f;
			cfg.elS[e][k] = min(1.f, max(.02f, GI((L"peca_t" + n).c_str(), (int)(cfg.elS[e][k] * 1000)) / 1000.f));
		}
	}
	const bool vOld = GI(L"novo_versao", 0) == 4;
	int n = min(24, GI(L"itens", 0));
	cfg.items.clear();
	for (int i = 0; i < n; i++) {
		std::wstring sec = L"item" + std::to_wstring(i);
		auto gi = [&](const wchar_t *k, int d) { return (int)GetPrivateProfileIntW(sec.c_str(), k, d, Ini().c_str()); };
		Item t;
		t.id = gi(L"id", 0);
		t.type = gi(L"tipo", -1);
		t.name = GS(sec.c_str(), L"nome");
		t.data = GS(sec.c_str(), L"dado");
		for (size_t p; (p = t.data.find(L"\x1f")) != std::wstring::npos;) t.data.replace(p, 1, L"\n");
		PathFix(t.data);
		t.on = gi(L"ligado", 1) != 0;
		t.lock = gi(L"trava", gi(L"trancado", 0) ? 3 : 0) & 3;
		t.out = gi(L"fora", 0) != 0;
		t.voice = gi(L"voz", 1) != 0;
		t.chat = GS(sec.c_str(), L"chat");
		t.hide = gi(L"sem_painel", 0) != 0;
		t.mus = min(1, max(-1, _wtoi(GS(sec.c_str(), L"musica").empty() ? L"-1" : GS(sec.c_str(), L"musica").c_str())));
		t.vol = min(1.f, max(0.f, gi(L"volume", 1000) / 1000.f));
		t.so.hear = t.type == IT_MUSIC || t.type == IT_VIDEO || IsGuest(t);
		OptRead(sec.c_str(), L"som", t.so);
		for (int k = 0; k < 2; k++) {
			std::wstring q = std::to_wstring(k);
			t.x[k] = gi((L"x" + q).c_str(), 300) / 1000.f;
			t.y[k] = gi((L"y" + q).c_str(), 300) / 1000.f;
			t.s[k] = min(1.f, max(.02f, gi((L"t" + q).c_str(), 300) / 1000.f));
			CutRead(GS(sec.c_str(), (L"corte" + q).c_str()), t.cut[k]);
		}
		// As cenas prontas de 27/12 vinham com fundo e molduras, e agora vêm limpas: sai só o que elas criaram.
		if (vOld && t.type == IT_ART && (!t.data.compare(0, 4, L"k=5|") || !t.data.compare(0, 4, L"k=6|") || (t.name == L"Moldura" && !t.data.compare(0, 4, L"k=0|")))) continue;
		if (t.id >= 10 && t.type >= 0 && t.type < IT_COUNT) {
			if (iniOther.empty()) SvgFit(t); // abre o arquivo da página: num estúdio, só depois da limpeza, em StudioRead
			cfg.items.push_back(t);
		}
	}
	{
		// Camadas: aproveita a ordem guardada e completa com o que faltar.
		std::vector<int> z;
		std::wstring v = GS(L"app", L"camadas2");
		auto put = [&](int e) {
			bool ok = e >= 0 && e < 4;
			for (auto &t : cfg.items) ok |= t.id == e;
			for (int q : z) if (q == e) ok = false;
			if (ok) z.push_back(e);
		};
		for (const wchar_t *p = v.c_str(); *p;) {
			wchar_t *e;
			long q = wcstol(p, &e, 10);
			if (e == p) break;
			put((int)q);
			p = *e ? e + 1 : e;
		}
		for (int e = 0; e < 4; e++) put(e);
		for (auto &t : cfg.items) put(t.id);
		cfg.z = z;
		cfg.grpShut = GI(L"grupos_fechados", 0);
		cfg.barAt = min(5, max(0, GI(L"barra_previa", 1)));
		cfg.barOrd = GS(L"app", L"barra_ordem");
		{ std::wstring o = cfg.barOrd; std::sort(o.begin(), o.end()); if (o != L"01234") cfg.barOrd = L"10234"; }
		cfg.baseOff = GI(L"tirados", 0);
		NamesRead(GS(L"app", L"grupos_nomes"));
		cfg.grp.clear();
		const std::wstring gs = GS(L"app", L"grupos");
		int a, b, n;
		for (const wchar_t *p = gs.c_str(); swscanf_s(p, L"%d:%d%n", &a, &b, &n) == 2; p += n) { if (!GrpOf(a)) cfg.grp.push_back({a, b}); if (p[n] == L',') n++; }
		GrpTidy();
	}
	static const wchar_t *FN[] = {L"filtro_luz", L"filtro_contraste", L"filtro_cor", L"filtro_quente", L"filtro_nitidez"};
	for (int i = 0; i < F_COUNT; i++) cfg.fil[i] = min(100, max(-100, GI(FN[i], 0)));
	cfg.mirror = GI(L"espelhar", 0); cfg.green = GI(L"fundo_verde", 0);
	cfg.aEnc = Clamp(GI(L"av_codificador", 0), 3); cfg.aRate = Clamp(GI(L"av_taxa", 0), 2);
	cfg.aKey = min(10, max(1, GI(L"av_quadro_chave", 2))); cfg.aPreset = min(6, max(0, GI(L"av_preset", 4)));
	cfg.aBf = min(4, max(0, GI(L"av_quadros_b", 2))); cfg.aProf = Clamp(GI(L"av_perfil", 0), 3);
	cfg.aScale = Clamp(GI(L"av_escala", 1), 3); cfg.aAudio = min(320, max(64, GI(L"av_som", 160))); cfg.aTries = min(100, max(0, GI(L"av_religar", 20)));
	cfg.rBit = min(150000, max(1000, GI(L"grav_kbps", 20000))); cfg.rCodec = Clamp(GI(L"grav_codec", 0), 3); cfg.rFmt = Clamp(GI(L"grav_formato", 0), 3);
	cfg.rFps = Clamp(GI(L"grav_fps", 1), 2); cfg.rCut = min(240, max(0, GI(L"grav_dividir", 0)));
	cfg.recDir = GS(L"app", L"grav_pasta"); PathFix(cfg.recDir);
	cfg.oneUse = GI(L"um_consumo", 1); cfg.oneUseN = GI(L"novo_um_consumo", 0); cfg.oneChat = GI(L"um_chat", 1); cfg.ochX = min(1000, max(-1, GI(L"um_chat_x", -1))); cfg.ochY = min(1000, max(0, GI(L"um_chat_y", 1000)));
	cfg.one = GI(L"um_monitor", 0); cfg.oneCam = GI(L"um_webcam", 1); cfg.oneMini = GI(L"um_miniatura", 1); cfg.oneHide = GI(L"um_recolhida", 0);
	cfg.guestLay = min(4, max(0, GI(L"convidados", 3))); cfg.guestBig = GI(L"convidado_destaque", -1);
	cfg.arte = Linhas(GS(L"app", L"overlays"), true); cfg.transArte = Linhas(GS(L"app", L"troca_tema"), true); cfg.me = GS(L"app", L"meu_nome"); cfg.simName = GS(L"app", L"assistente_nome"); if (cfg.simName.empty()) cfg.simName = L"Simone"; cfg.simVoz = GI(L"assistente_voz", 0); cfg.goName = GS(L"app", L"google_nome"); cfg.chanOff = GI(L"canal_fora", 0) != 0; cfg.hello = GI(L"saudacao", 0) != 0; cfg.lookWas = GI(L"tema_antes", -1); cfg.twFace = GI(L"foto_twitch", 1) != 0;
	cfg.monName.clear();
	for (int i = 0; i < 16; i++) {
		const std::wstring q = std::to_wstring(i), a = GS(L"telas", (L"id" + q).c_str()), b = GS(L"telas", (L"nome" + q).c_str());
		if (!a.empty() && !b.empty()) cfg.monName.push_back({a, b});
	}
	cfg.barDock = min(3, max(0, GI(L"um_dock", 0))); cfg.dockX = min(1000, max(0, GI(L"um_dock_x", 500))); cfg.dockT = min(1000, max(-1, GI(L"um_dock_t", -1))); cfg.barRes = GI(L"um_dock_reserva", 1) != 0;
	cfg.oneBlock = GI(L"um_bloco", 0) != 0; cfg.blkS = min(170, max(75, GI(L"um_bloco_s", 100)));
	cfg.blkX = GS(L"app", L"um_bloco_x").empty() ? -999999 : (int)wcstol(GS(L"app", L"um_bloco_x").c_str(), nullptr, 10); cfg.blkY = (int)wcstol(GS(L"app", L"um_bloco_y").c_str(), nullptr, 10);
	cfg.barY = min(1000, max(0, GI(L"um_barra_y", 500))); cfg.oneX = GI(L"um_x", -1); cfg.oneY = GI(L"um_y", -1); cfg.oneW = min(900, max(120, GI(L"um_w", 260)));
	cfg.quality = Clamp(GI(L"qualidade", 1), 4);
	cfg.delay = Clamp(GI(L"atraso", 0), 5);
	cfg.mode = Clamp(GI(L"modo", 0), MODE_N);
	cfg.accent = Clamp(GI(L"tema", 0), ACC_N);
	cfg.accRgb = GI(L"minha_cor", 0xFF7A1A) & 0xFFFFFF;
	cfg.looks.clear();
	for (int i = 0, n = min((int)MY_HOLD, GI(L"temas_meus", 0)); i < n; i++) {
		MyLook t;
		if (MyRead(GS(L"app", (L"tema_meu" + std::to_wstring(i)).c_str()), t) && !MyAt(MY_B + 2 * t.id)) cfg.looks.push_back(t);
	}
	{ const int b = GI(L"mescla", -1); cfg.blend = b >= MY_B ? MyAt(b) ? b : -1 : max(-1, min(BLEND_N - 1, b)); }
	if (!GI(L"preto_verde", 0) && cfg.mode == 0 && cfg.blend < 0 && cfg.accent == 6) cfg.accent = 0; // o preto com verde entra uma vez; depois vale a escolha de quem usa
	cfg.dye = GS(L"app", L"cor_blocos");
	cfg.fold = GI(L"recolhido", 8) & 15; cfg.foldWas = GI(L"recolhido_antes", 0) & 7;
	if (!GI(L"menu_curto", 0)) cfg.fold |= 8; // o menu de cima começa recolhido
	cfg.lockS = GI(L"cenas_trancadas", 0);
	cfg.cam4k = GI(L"webcam_nitida", 0) != 0; // só para quem liga: usa umas 6 vezes mais placa de vídeo
	cfg.studio = GS(L"app", L"estudio");
	cfg.winAt = GS(L"app", L"janela_lugar");
	cfg.faceBar = GI(L"foto_barra", 1) != 0;
	cfg.deckBar = GI(L"deck_na_barra", 0) != 0; cfg.deckWd = min(1600, max(0, GI(L"deck_larg", 0))); cfg.deckHt = min(1200, max(0, GI(L"deck_alt", 0)));
	if (!cfg.deckWd || !cfg.deckHt) cfg.deckWd = cfg.deckHt = 0;
	cfg.deckOn = GI(L"deck_ligado", 0) != 0; cfg.deckLock = GI(L"deck_trancado", 0) != 0;
	cfg.deckX = (int)wcstol(GS(L"app", L"deck_x").c_str(), nullptr, 10); cfg.deckY = (int)wcstol(GS(L"app", L"deck_y").c_str(), nullptr, 10);
	if (GS(L"app", L"deck_x").empty()) cfg.deckX = DECK_AUTO;
	cfg.deckCols = min(8, max(1, GI(L"deck_colunas", 4))); cfg.deckSize = min(180, max(92, GI(L"deck_tamanho", 104)));
	if (!GS(L"app", L"deck").empty()) {
		cfg.deck.clear();
		for (int i = 0; i < min((int)DECK_MAX, GI(L"deck", 0)); i++) {
			std::wstring sec = L"deck" + std::to_wstring(i);
			auto num = [&](const wchar_t *k) { return (int)wcstol(GS(sec.c_str(), k).c_str(), nullptr, 10); };
			cfg.deck.push_back({Clamp(num(L"faz"), DK_COUNT), GS(sec.c_str(), L"alvo"), GS(sec.c_str(), L"nome"), num(L"tecla") & 0xFF, num(L"junto") & 15});
			PathFix(cfg.deck.back().arg);
		}
	}
	if (!GS(L"app", L"atalhos").empty()) {
		cfg.keys.clear();
		for (int i = 0; i < min((int)KEY_MAX, GI(L"atalhos", 0)); i++) {
			std::wstring sec = L"atalho" + std::to_wstring(i);
			auto num = [&](const wchar_t *k) { return (int)wcstol(GS(sec.c_str(), k).c_str(), nullptr, 10); };
			cfg.keys.push_back({Clamp(num(L"faz"), DK_COUNT), GS(sec.c_str(), L"alvo"), GS(sec.c_str(), L"nome"), num(L"tecla") & 0xFF, num(L"junto") & 15});
			PathFix(cfg.keys.back().arg);
		}
	} else {
		// Primeira vez: respeita as teclas de antes e as que já estão em algum botão do Deck.
		cfg.keys = Cfg().keys;
		for (auto &k : cfg.keys) {
			if (k.act == DK_CLIP && GI(L"clipe_tecla", 0) == 1) { k.vk = 'C'; k.mod = 6; }
			if (k.act == DK_PAUSE && GI(L"pausa_tecla", 0)) k.mod = 0;
			for (auto &d : cfg.deck) if (d.vk && d.vk == k.vk && d.mod == k.mod) k.vk = k.mod = 0;
		}
	}
	cfg.trans = Clamp(GI(L"troca_tipo", 1), TROCA_N); cfg.transMs = min(2000, max(100, GI(L"troca_tempo", 350)));
	cfg.vMode = Clamp(GI(L"em_pe_modo", 0), 3); cfg.vCut = min(75, max(15, GI(L"em_pe_corte", 32))); cfg.font = max(0, GI(L"letra", 1));
	if (!cfg.font && !GI(L"letra_nova", 0)) cfg.font = 1; // a Google Sans virou a letra do app: quem estava na de antes passa para ela, uma vez só
	for (int k = 0; k < 2; k++) {
		std::wstring n = std::to_wstring(k);
		cfg.spZ[k] = min(500, max(100, GI((L"em_pe_zoom" + n).c_str(), 100))); cfg.spX[k] = GI((L"em_pe_x" + n).c_str(), 0) / 1000.f; cfg.spY[k] = GI((L"em_pe_y" + n).c_str(), 0) / 1000.f;
	}
	cfg.bgMode = Clamp(GI(L"fundo_modo", 0), 3);
	cfg.bgBlur = min(100, max(0, GI(L"fundo_desfoque", 55)));
	cfg.bgZone = GI(L"nitido", 0) != 0;
	cfg.scOrd = GS(L"app", L"ordem_cenas"); cfg.scHide = GI(L"cenas_ocultas", 0) & 15;
	cfg.scFold.clear();
	{
		const std::wstring f = GS(L"app", L"cenas_pastas");
		for (size_t i = 0; i < f.size();) {
			const size_t e = min(f.find(L';', i), f.size()), a = f.find(L'|', i), b = a == f.npos ? a : f.find(L'|', a + 1);
			if (b != f.npos && b < e) cfg.scFold.push_back({f.substr(i, a - i), f.substr(b + 1, e - b - 1), f[a + 1] == L'1'});
			i = e + 1;
		}
	}
	for (int k = 0; k < 3; k++) {
		const std::wstring z = GS(L"app", (L"painel_tam" + std::to_wstring(k)).c_str());
		const wchar_t *p = z.c_str();
		for (int &v : cfg.dashZ[k]) { v = min(4000, max(0, _wtoi(p))); while (*p && *p != L',') p++; if (*p) p++; }
	}
	cfg.sysMode = GI(L"tema_windows", 0) != 0;
	cfg.toured = GI(L"boas_vindas", _wgetenv(L"FYW_DADOS") ? 1 : 0) != 0;
	if (const int lv = GI(L"tela_leve", -1); lv < 0) {
		// Primeira vez com a tela leve: da ordem que a pessoa montou ficam só os principais; o resto vai para "Mais".
		cfg.lean = true;
		std::wstring o;
		for (wchar_t c : cfg.dots) if (wcschr(L"abdeik", c)) o += c;
		cfg.dots = o;
	} else cfg.lean = lv != 0;
	cfg.legado = GI(L"visual_legado", 0) != 0; cfg.nvKnow = GI(L"novo_um_monitor", 0) != 0; cfg.nvUp = GI(L"novo_som_em_pe", 1) != 0; cfg.nvFlip = GI(L"novo_previa_baixo", 0) != 0;
	std::wstring nvHs;
	cfg.nvRail = Clamp(GI(L"novo_barra", 0), 4); cfg.nvRailUp = Clamp(GI(L"novo_barra_em_pe", 2), 4); cfg.nvBar = GS(L"app", L"novo_itens");
	if (const std::wstring z = GS(L"app", L"novo_blocos"); !z.empty()) cfg.nvLay = z;
	cfg.nvGrid = GI(L"novo_cenas_miniaturas", 0) != 0; cfg.nvStack = GI(L"novo_cenas_empilhadas", 0) != 0;
	if (GI(L"novo_versao", 0) < 4 && (!cfg.nvLay.compare(0, 6, L"4;0,1;") || cfg.nvLay == L";0,1;4;" || cfg.nvLay == L"0,1;4;;")) { cfg.nvLay = L";0,60,1;4;"; cfg.nvUp = true; } // o padrão mudou; quem mexeu nos blocos fica como deixou
	cfg.nvLook = GS(L"app", L"novo_tema");
	cfg.nvLock = GI(L"novo_trancado", 0) != 0; cfg.nvGlass = GI(L"novo_vidro", 6); cfg.nvFlat = max(0, GI(L"novo_liso", 0));
	cfg.nvH.clear();
	for (const wchar_t *p = nullptr, *q = (nvHs = GS(L"app", L"novo_alturas")).c_str(); *q && q != p;) { p = q; int b = 0, h = 0, n = 0; if (swscanf(q, L"%d:%d%n", &b, &h, &n) < 2) break; cfg.nvH[b] = min(1000, max(1, h)); q += n; if (*q == L',') q++; }
	for (int k = 0; k < 9; k++) cfg.nvSz[k] = min(4000, max(0, GI((L"novo_tam" + std::to_wstring(k)).c_str(), 0)));
	{
		const int d[] = {360, 550, 640, 1000};
		for (int i = 0; i < 4; i++) cfg.bgZ[i] = min(1000, max(0, GI((L"nitido" + std::to_wstring(i)).c_str(), d[i]))) / 1000.f;
		if (cfg.bgZ[2] - cfg.bgZ[0] < .05f || cfg.bgZ[3] - cfg.bgZ[1] < .05f) for (int i = 0; i < 4; i++) cfg.bgZ[i] = d[i] / 1000.f;
	}
	for (int i = 0; i < P_COUNT; i++) cfg.platHide[i] = GI((L"plataforma_fora" + std::to_wstring(i)).c_str(), i >= P_X) != 0;
	for (int k = 0; k < 2; k++) {
		std::wstring n = std::to_wstring(k);
		cfg.wcZ[k] = min(500, max(25, GI((L"webcam_zoom" + n).c_str(), 100)));
		cfg.wcX[k] = GI((L"webcam_px" + n).c_str(), 0) / 1000.f;
		cfg.wcY[k] = GI((L"webcam_py" + n).c_str(), 0) / 1000.f;
	}
	cfg.showOne = GI(L"um_na_live", 0) != 0;
	cfg.both = GI(L"duas_versoes", 1) != 0;
	cfg.rail = Clamp(GI(L"menu_onde", 2), 3);
	cfg.rRes = Clamp(GI(L"grav_res", 0), 3);
	for (int k = 0; k < 2; k++) {
		std::wstring n = std::to_wstring(k);
		cfg.frZ[k] = min(500, max(25, GI((L"tela_zoom" + n).c_str(), 100)));
		cfg.frX[k] = GI((L"tela_x" + n).c_str(), 0) / 1000.f;
		cfg.frY[k] = GI((L"tela_y" + n).c_str(), 0) / 1000.f;
	}
	for (int i = 0; i < P_COUNT; i++) cfg.up[i] = GI((L"em_pe" + std::to_wstring(i)).c_str(), i == P_TIKTOK ? GI(L"tiktok_em_pe", 1) : i == P_INSTA || i == P_KWAI) != 0;
	for (int i = -1; i < min(6, GI(L"minhas_cenas", 0)); i++) {
		std::wstring sec = i < 0 ? L"cena_base" : L"cena" + std::to_wstring(i);
		MyScene m{GS(sec.c_str(), L"nome"), GS(sec.c_str(), L"monitor"), GS(sec.c_str(), L"janela"), GS(sec.c_str(), L"jeito"), GS(sec.c_str(), L"escondido"), GS(sec.c_str(), L"camadas")};
		if (i < 0) cfg.base = m;
		else cfg.mine.push_back(m);
	}
	for (int i = 0; i < 4; i++) {
		const std::wstring sec = L"cena_padrao" + std::to_wstring(i);
		cfg.pad[i] = {GS(sec.c_str(), L"nome"), GS(sec.c_str(), L"monitor"), GS(sec.c_str(), L"janela"), GS(sec.c_str(), L"jeito"), GS(sec.c_str(), L"escondido"), GS(sec.c_str(), L"camadas")};
	}
	cfg.tab = Clamp(GI(L"aba", min(2, cfg.scene)), 3);
	cfg.cur = GI(L"minha_cena", -1);
	if (cfg.cur >= (int)cfg.mine.size()) cfg.cur = -1;
	cfg.clipLen = Clamp(GI(L"clipe_tempo", 1), 3);
	cfg.clipKey = Clamp(GI(L"clipe_tecla", 0), 2);
	cfg.camOn = GI(L"webcam", 0); cfg.micOn = GI(L"mic", 1); cfg.deskOn = GI(L"pc", 1);
	cfg.denoise = GI(L"ruido", 1); cfg.cursor = GI(L"cursor", 1); cfg.fillScreen = GI(L"preencher", 0);
	cfg.hideApp = GI(L"esconder", 0); cfg.clips = GI(L"clipes", 0);
	cfg.pauseMute = GI(L"pausa_mudo", 1); for (int i = 0; i < 4; i++) cfg.sideW[i] = max(0, GI((L"previa_lado" + std::to_wstring(i)).c_str(), 0)); cfg.ultra = GI(L"ultra_leve", 0) != 0; cfg.ultraWas = GS(L"app", L"ultra_antes"); cfg.verTell = GI(L"avisa_versao", 1) != 0; cfg.verWas = GS(L"app", L"versao"); cfg.pauseScreen = GI(L"pausa_fundo", 1); cfg.pauseDark = min(95, max(0, GI(L"pausa_escuro", 72))); cfg.pauseBlur = min(100, max(0, GI(L"pausa_embacado", 60))); cfg.pauseKey = GI(L"pausa_tecla", 0); cfg.voice = GI(L"voz", 0); cfg.voiceTalk = GI(L"voz_fala", 1) != 0; cfg.voiceAi = GI(L"voz_ia", 0) != 0;
	cfg.volMic = min(100, GI(L"vol_mic", 100)) / 100.f;
	for (int i = 0; i < 2; i++) { cfg.so[i] = {}; OptRead(L"app", L"som_ajuste" + std::to_wstring(i), cfg.so[i]); }
	cfg.volDesk = min(100, GI(L"vol_pc", 100)) / 100.f;
	cfg.camId = GS(L"app", L"camera"); cfg.micId = GS(L"app", L"microfone"); cfg.deskId = GS(L"app", L"saida_som"); cfg.monId = GS(L"app", L"monitor"); cfg.winId = GS(L"app", L"janela");
	cfg.channel = GS(L"app", L"canal"); cfg.twUser = GS(L"twitch", L"conta"); cfg.twPass = Unseal(GS(L"twitch", L"passe")); cfg.link[0] = GS(L"livepix", L"id"); cfg.link[1] = Unseal(GS(L"livepix", L"segredo")); cfg.link[2] = GS(L"youtube", L"canal"); cfg.link[3] = Unseal(GS(L"youtube", L"api")); cfg.pauseText = GS(L"app", L"pausa_texto");
	if (cfg.pauseText.empty()) cfg.pauseText = L"Fui no banheiro, já volto!";
	for (int i = 0; i < P_COUNT; i++) {
		cfg.plat[i] = GetPrivateProfileIntW(SEC[i], L"ligada", i == 0, Ini().c_str()) != 0;
		if (cfg.plat[i]) cfg.platHide[i] = false; // ligada, sempre aparece na lista
		cfg.key[i] = Unseal(GS(SEC[i], L"chave"));
		cfg.server[i] = GS(SEC[i], L"servidor");
	}
}
#ifdef FYW_MEDIR
void TookLog(const char *n, double ms) { blog(LOG_INFO, "DEMOROU %s %.1f ms", n, ms); }
#endif
static void CfgWrite();
void SaveCfg()
{
	TOOK("SaveCfg");
	if (!cfg.inPause || !cfgPlain) { CfgWrite(); return; }
	// O Intervalo é por um tempo: no arquivo fica a cena que estava aberta antes dele.
	std::lock_guard<std::recursive_mutex> g(itemsMx);
	const Cfg keep = cfg;
	cfgPlain();
	CfgWrite();
	cfg = keep;
}
static void CfgWrite2();
static void CfgWrite()
{
	std::map<std::wstring, std::wstring> m;
	bool quick = !sink;
#ifdef FYW_MEDIR
	if (_wgetenv(L"FYW_LENTO")) quick = false; // para comparar com o jeito antigo
#endif
	bool read = quick && KnownRead(m);
#ifdef _WIN32
	// Na primeira vez são mais de mil ajustes, e gravar um por um parava a janela por alguns segundos: o arquivo vai inteiro, e só as chaves vão depois.
	if (read && !m.count(L"app|cena")) {
		std::map<std::wstring, std::wstring> all;
		sink = &all;
		CfgWrite2();
		sink = nullptr;
		for (auto &i : all) m[Low(i.first)] = i.second;
		std::wstring t = L"\xFEFF", last;
		for (auto &i : m) {
			const size_t b = i.first.find(L'|');
			const std::wstring sec = i.first.substr(0, b);
			if (sec != last) t += L"[" + sec + L"]\r\n";
			last = sec;
			if (b + 1 < i.first.size()) t += i.first.substr(b + 1) + L"=" + i.second + L"\r\n";
		}
		if (FILE *f = _wfopen(Ini().c_str(), L"wb")) { fwrite(t.data(), sizeof(wchar_t), t.size(), f); fclose(f); }
		m.clear();
		read = KnownRead(m);
	}
#endif
	if (read) known = &m;
	CfgWrite2();
	known = nullptr;
}
static void CfgWrite2()
{
	PI(L"cena", cfg.scene); PI(L"forma", cfg.shape);
	for (int s = 0; s < 2; s++) PS(L"app", (L"cam_cantos" + std::to_wstring(s)).c_str(), CornText(s));
	for (int k = 0; k < 2; k++) {
		std::wstring n = std::to_wstring(k);
		PI((L"cam_x" + n).c_str(), (int)(cfg.camX[k] * 1000 + .5f));
		PI((L"cam_y" + n).c_str(), (int)(cfg.camY[k] * 1000 + .5f));
		PI((L"cam_t" + n).c_str(), (int)(cfg.camS[k] * 1000 + .5f));
		PS(L"app", (L"cam_corte" + n).c_str(), CutText(cfg.camCut[k]));
	}
	PI(L"minha_res", cfg.cRes); PI(L"minha_fps", cfg.cFps); PI(L"minha_kbps", cfg.cBit); PI(L"gravacao", cfg.recQ); PI(L"chat_na_live", cfg.showChat); PI(L"trava_webcam", cfg.camLock); PI(L"trava_tela", cfg.scrLock);
	{
		std::wstring z;
		for (int e : cfg.z) z += (z.empty() ? L"" : L",") + std::to_wstring(e);
		PS(L"app", L"camadas2", z);
		std::wstring gs;
		for (auto &q : cfg.grp) gs += (gs.empty() ? L"" : L",") + std::to_wstring(q.first) + L":" + std::to_wstring(q.second);
		PS(L"app", L"grupos", gs); PS(L"app", L"grupos_nomes", NamesNow()); PI(L"tirados", cfg.baseOff); PI(L"cenas_ocultas", cfg.scHide);
		{ std::wstring f; for (auto &q : cfg.scFold) f += q.in + (q.shut ? L"|1|" : L"|0|") + q.name + L";"; PS(L"app", L"cenas_pastas", f); }
		PI(L"grupos_fechados", cfg.grpShut); PI(L"barra_previa", cfg.barAt); PS(L"app", L"barra_ordem", cfg.barOrd);
		int n = (int)cfg.items.size();
		for (int i = 0; i < n; i++) {
			const Item &t = cfg.items[i];
			std::wstring sec = L"item" + std::to_wstring(i), data = t.data;
			auto pi = [&](const std::wstring &k, int v) { PS(sec.c_str(), k.c_str(), std::to_wstring(v)); };
			for (auto &c : data) if (c == L'\n') c = L'\x1f'; else if (c == L'\r') c = L' ';
			pi(L"id", t.id); pi(L"tipo", t.type); pi(L"ligado", t.on); pi(L"trava", t.lock); pi(L"fora", t.out); pi(L"voz", t.voice);
			pi(L"sem_painel", t.hide); pi(L"musica", t.mus); pi(L"volume", (int)(t.vol * 1000 + .5f));
			PS(sec.c_str(), L"nome", t.name); PS(sec.c_str(), L"chat", t.chat); PS(sec.c_str(), L"dado", data); PS(sec.c_str(), L"som", OptText(t.so));
			for (int k = 0; k < 2; k++) {
				std::wstring q = std::to_wstring(k);
				pi(L"x" + q, (int)(t.x[k] * 1000 + .5f)); pi(L"y" + q, (int)(t.y[k] * 1000 + .5f)); pi(L"t" + q, (int)(t.s[k] * 1000 + .5f)); PS(sec.c_str(), (L"corte" + q).c_str(), CutText(t.cut[k]));
			}
		}
		if (!sink && (!known || known->count(L"item" + std::to_wstring(n) + L"|"))) WritePrivateProfileStringW((L"item" + std::to_wstring(n)).c_str(), nullptr, nullptr, Ini().c_str());
		PI(L"itens", n);
	}
	static const wchar_t *FN[] = {L"filtro_luz", L"filtro_contraste", L"filtro_cor", L"filtro_quente", L"filtro_nitidez"};
	for (int i = 0; i < F_COUNT; i++) PI(FN[i], cfg.fil[i]);
	PI(L"espelhar", cfg.mirror); PI(L"fundo_verde", cfg.green);
	PI(L"av_codificador", cfg.aEnc); PI(L"av_taxa", cfg.aRate); PI(L"av_quadro_chave", cfg.aKey); PI(L"av_preset", cfg.aPreset); PI(L"av_quadros_b", cfg.aBf);
	PI(L"av_perfil", cfg.aProf); PI(L"av_escala", cfg.aScale); PI(L"av_som", cfg.aAudio); PI(L"av_religar", cfg.aTries);
	PI(L"grav_kbps", cfg.rBit); PI(L"grav_codec", cfg.rCodec); PI(L"grav_formato", cfg.rFmt); PI(L"grav_fps", cfg.rFps); PI(L"grav_dividir", cfg.rCut); PS(L"app", L"grav_pasta", cfg.recDir);
	PI(L"um_consumo", cfg.oneUse); PI(L"novo_um_consumo", cfg.oneUseN); PI(L"um_chat", cfg.oneChat); PI(L"um_chat_x", cfg.ochX); PI(L"um_chat_y", cfg.ochY); PI(L"um_monitor", cfg.one); PI(L"um_webcam", cfg.oneCam); PI(L"um_miniatura", cfg.oneMini); PI(L"um_recolhida", cfg.oneHide);
	PI(L"convidados", cfg.guestLay); PI(L"convidado_destaque", cfg.guestBig);
	PS(L"app", L"overlays", Linhas(cfg.arte, false)); PS(L"app", L"troca_tema", Linhas(cfg.transArte, false)); PS(L"app", L"meu_nome", cfg.me); PS(L"app", L"assistente_nome", cfg.simName); PI(L"assistente_voz", cfg.simVoz); PS(L"app", L"google_nome", cfg.goName); PI(L"canal_fora", cfg.chanOff); PI(L"saudacao", cfg.hello); PI(L"tema_antes", cfg.lookWas); PI(L"foto_twitch", cfg.twFace);
	for (int i = 0; i < 16; i++) {
		const std::wstring q = std::to_wstring(i);
		const bool has = i < (int)cfg.monName.size();
		PS(L"telas", (L"id" + q).c_str(), has ? cfg.monName[i].first : L""); PS(L"telas", (L"nome" + q).c_str(), has ? cfg.monName[i].second : L"");
	}
	PI(L"um_dock", cfg.barDock); PI(L"um_dock_x", cfg.dockX); PI(L"um_dock_t", cfg.dockT); PI(L"um_dock_reserva", cfg.barRes);
	PI(L"um_bloco", cfg.oneBlock); PI(L"um_bloco_x", cfg.blkX); PI(L"um_bloco_y", cfg.blkY); PI(L"um_bloco_s", cfg.blkS);
	PI(L"um_barra_y", cfg.barY); PI(L"um_x", cfg.oneX); PI(L"um_y", cfg.oneY); PI(L"um_w", cfg.oneW);
	for (int e = 0; e < 3; e++) {
		PI((L"trava_peca" + std::to_wstring(e)).c_str(), cfg.elLock[e]);
		for (int k = 0; k < 2; k++) {
			std::wstring n = std::to_wstring(e) + std::to_wstring(k);
			PI((L"peca_x" + n).c_str(), (int)(cfg.elX[e][k] * 1000 + .5f));
			PI((L"peca_y" + n).c_str(), (int)(cfg.elY[e][k] * 1000 + .5f));
			PI((L"peca_t" + n).c_str(), (int)(cfg.elS[e][k] * 1000 + .5f));
		}
	}
	PI(L"previa", cfg.view); PI(L"tela", cfg.screenOn); PI(L"contador", cfg.showClock); PI(L"mostra_titulo", cfg.showTitle);
	PI(L"minha_cor", (int)cfg.accRgb); PI(L"mescla", cfg.blend); MySave(); PI(L"preto_verde", 1); PS(L"app", L"cor_blocos", cfg.dye); PI(L"recolhido", cfg.fold); PI(L"recolhido_antes", cfg.foldWas); PI(L"menu_curto", 1); PI(L"menu_onde", cfg.rail); PI(L"grav_res", cfg.rRes);
	for (int k = 0; k < 2; k++) {
		std::wstring n = std::to_wstring(k);
		PI((L"tela_zoom" + n).c_str(), cfg.frZ[k]); PI((L"tela_x" + n).c_str(), (int)lroundf(cfg.frX[k] * 1000)); PI((L"tela_y" + n).c_str(), (int)lroundf(cfg.frY[k] * 1000));
	}
	for (int i = 0; i < P_COUNT; i++) PI((L"em_pe" + std::to_wstring(i)).c_str(), cfg.up[i]);
	PI(L"minhas_cenas", (int)cfg.mine.size()); PI(L"minha_cena", cfg.cur); PI(L"aba", cfg.tab);
	for (int i = 0; i < 4; i++) {
		const std::wstring sec = L"cena_padrao" + std::to_wstring(i);
		const MyScene &m = cfg.pad[i];
		PS(sec.c_str(), L"nome", m.name); PS(sec.c_str(), L"monitor", m.mon); PS(sec.c_str(), L"janela", m.win); PS(sec.c_str(), L"jeito", m.look); PS(sec.c_str(), L"escondido", m.gone); PS(sec.c_str(), L"camadas", m.lay);
	}
	for (int i = -1; i < (int)cfg.mine.size(); i++) {
		std::wstring sec = i < 0 ? L"cena_base" : L"cena" + std::to_wstring(i);
		const MyScene &m = i < 0 ? cfg.base : cfg.mine[i];
		PS(sec.c_str(), L"nome", m.name); PS(sec.c_str(), L"monitor", m.mon); PS(sec.c_str(), L"janela", m.win); PS(sec.c_str(), L"jeito", m.look); PS(sec.c_str(), L"escondido", m.gone); PS(sec.c_str(), L"camadas", m.lay);
	}
	PI(L"coladinho", cfg.tight);
	PS(L"app", L"musica_larg", cfg.musW);
	PI(L"webcam_pronta", cfg.camReady);
	PI(L"som_sem_mic", cfg.hideMic);
	PI(L"som_sem_pc", cfg.hidePc);
	for (int i = 0; i < 5; i++) PI((L"lugar" + std::to_wstring(i)).c_str(), cfg.slot[i]);
	PS(L"app", L"idioma", cfg.lang);
	PI(L"fechar_na_bandeja", cfg.tray);
	PI(L"grava_abrir", cfg.recOpen);
	PI(L"cortar", cfg.cut); PI(L"cortar_modo", cfg.cutMode); PI(L"cortar_ms", cfg.cutMs); PI(L"grava_live", cfg.recLive);
	PI(L"bandeja_aviso", cfg.trayTip);
	for (int i = 0; i < 10; i++) PI((L"painel" + std::to_wstring(i)).c_str(), cfg.dock[i]);
	PI(L"consumo", cfg.use & 31); PI(L"consumo_net", (cfg.use & 32) != 0); PI(L"consumo_app", cfg.useApp); PI(L"modo_estudio", cfg.two); PI(L"som_separado", cfg.sepSnd); PI(L"vod_sem_musica", cfg.vodMus); PI(L"youtube_sem_musica", cfg.ytMus); PI(L"som_windows", cfg.winOn); PI(L"som_windows_fora", cfg.winHide); PI(L"vol_windows", (int)(cfg.winVol * 100 + .5f));
	{
		std::wstring v;
		for (auto &a : cfg.apps) if (!a.on || a.hide || a.vol < .9995f || a.mus >= 0) {
			std::wstring n = a.name;
			for (auto &c : n) if (c == L'|' || c == L'<') c = L' ';
			v += a.exe + L"|" + (a.on ? L"1|" : L"0|") + (a.hide ? L"1|" : L"0|") + std::to_wstring((int)(a.vol * 1000 + .5f)) + L"|" + n + (a.mus < 0 ? L"" : a.mus ? L"|1" : L"|0") + L"<";
		}
		PS(L"app", L"programas", v);
	}
	PI(L"previas_desfocadas", cfg.preSoft); PI(L"cuidar_da_live", cfg.care); PI(L"avisar_mudo", cfg.micTell);
	PI(L"abaixar", cfg.duck); PI(L"som_em_pe", cfg.soundUp); PI(L"plataformas_largas", cfg.platWide); PS(L"app", L"titulo", cfg.title); PS(L"app", L"jogo", cfg.game);
	for (int i = 0; i < P_COUNT; i++) { PS(L"app", (L"titulo" + std::to_wstring(i + 1)).c_str(), cfg.titleP[i]); PS(L"app", (L"jogo" + std::to_wstring(i + 1)).c_str(), cfg.gameP[i]); }
	PI(L"qualidade", cfg.quality); PI(L"atraso", cfg.delay); PI(L"modo", cfg.mode); PI(L"tema", cfg.accent);
	PS(L"app", L"janela_lugar", cfg.winAt); PI(L"foto_barra", cfg.faceBar); PI(L"cenas_trancadas", cfg.lockS); PI(L"webcam_nitida", cfg.cam4k); PS(L"app", L"estudio", cfg.studio); PI(L"deck_ligado", cfg.deckOn); PI(L"deck_na_barra", cfg.deckBar); PI(L"deck_larg", cfg.deckWd); PI(L"deck_alt", cfg.deckHt); PI(L"deck_trancado", cfg.deckLock); PI(L"deck_x", cfg.deckX); PI(L"deck_y", cfg.deckY); PI(L"deck_colunas", cfg.deckCols); PI(L"deck_tamanho", cfg.deckSize);
	PI(L"deck", (int)cfg.deck.size());
	for (size_t i = 0; i < cfg.deck.size(); i++) {
		std::wstring sec = L"deck" + std::to_wstring(i);
		const DeckKey &q = cfg.deck[i];
		PS(sec.c_str(), L"faz", std::to_wstring(q.act)); PS(sec.c_str(), L"alvo", q.arg); PS(sec.c_str(), L"nome", q.name); PS(sec.c_str(), L"tecla", std::to_wstring(q.vk)); PS(sec.c_str(), L"junto", std::to_wstring(q.mod));
	}
	PI(L"atalhos", (int)cfg.keys.size());
	for (size_t i = 0; i < cfg.keys.size(); i++) {
		std::wstring sec = L"atalho" + std::to_wstring(i);
		const DeckKey &q = cfg.keys[i];
		PS(sec.c_str(), L"faz", std::to_wstring(q.act)); PS(sec.c_str(), L"alvo", q.arg); PS(sec.c_str(), L"nome", q.name); PS(sec.c_str(), L"tecla", std::to_wstring(q.vk)); PS(sec.c_str(), L"junto", std::to_wstring(q.mod));
	}
	PI(L"troca_tipo", cfg.trans); PI(L"troca_tempo", cfg.transMs); PI(L"em_pe_modo", cfg.vMode); PI(L"em_pe_corte", cfg.vCut); PI(L"letra", cfg.font); PI(L"letra_nova", 1);
	for (int k = 0; k < 2; k++) {
		std::wstring n = std::to_wstring(k);
		PI((L"em_pe_zoom" + n).c_str(), cfg.spZ[k]); PI((L"em_pe_x" + n).c_str(), (int)lroundf(cfg.spX[k] * 1000)); PI((L"em_pe_y" + n).c_str(), (int)lroundf(cfg.spY[k] * 1000));
	}
	 PS(L"app", L"arrumacao", cfg.layout); PI(L"arrumacao_versao", cfg.layV); PS(L"app", L"arrumacao_pe", cfg.layoutTall); PI(L"livre_trancado", cfg.freeLock); PI(L"cursor_grande", cfg.curZ);
	PI(L"daltonismo", cfg.blind); PI(L"texto_tamanho", cfg.txt); PI(L"teclado_tamanho", cfg.kbZ); PI(L"alto_contraste", cfg.contrast); PI(L"letra_grossa", cfg.bold); PI(L"sem_transparencia", cfg.solid);
	PI(L"menos_animacao", cfg.calm); PI(L"contorno_forte", cfg.ring); PI(L"ler_em_voz_alta", cfg.read); PI(L"teclado_virtual", cfg.kb); PS(L"app", L"barra_botoes", cfg.dots); PS(L"app", L"barra_outra", cfg.dotsOff); PS(L"app", L"blocos_tamanho", cfg.blockZ); PI(L"interface_tamanho", cfg.ui);
	for (int k = 0; k < 2; k++) {
		const std::wstring n = std::to_wstring(k);
		PI((L"livre" + n).c_str(), cfg.free[k]); PS(L"app", (L"livre_blocos" + n).c_str(), cfg.freeL[k]);
		PI((L"barra_lugar" + n).c_str(), cfg.nav[k]); PI((L"barra_altura" + n).c_str(), cfg.navT[k]); PI((L"barra_largura" + n).c_str(), cfg.navW[k]);
	}
	 PI(L"fundo_modo", cfg.bgMode); PI(L"fundo_desfoque", cfg.bgBlur); PI(L"nitido", cfg.bgZone); PI(L"tela_leve", cfg.lean); PI(L"visual_legado", cfg.legado); PI(L"novo_um_monitor", cfg.nvKnow); PI(L"novo_som_em_pe", cfg.nvUp); PI(L"novo_previa_baixo", cfg.nvFlip); PI(L"novo_barra", cfg.nvRail); PI(L"novo_barra_em_pe", cfg.nvRailUp); PS(L"app", L"novo_itens", cfg.nvBar); PI(L"novo_versao", 5); PI(L"novo_cenas_miniaturas", cfg.nvGrid); PI(L"novo_cenas_empilhadas", cfg.nvStack); PS(L"app", L"novo_blocos", cfg.nvLay); PS(L"app", L"novo_tema", cfg.nvLook); PI(L"novo_trancado", cfg.nvLock); PI(L"novo_vidro", cfg.nvGlass); PI(L"novo_liso", cfg.nvFlat); { std::wstring z; for (auto &q : cfg.nvH) z += (z.empty() ? L"" : L",") + std::to_wstring(q.first) + L":" + std::to_wstring(q.second); PS(L"app", L"novo_alturas", z); } for (int k = 0; k < 9; k++) PI((L"novo_tam" + std::to_wstring(k)).c_str(), cfg.nvSz[k]); PI(L"boas_vindas", cfg.toured); PI(L"tema_windows", cfg.sysMode); PS(L"app", L"ordem_cenas", cfg.scOrd);
	for (int k = 0; k < 3; k++) {
		std::wstring z;
		bool any = false;
		for (int v : cfg.dashZ[k]) { z += (z.empty() ? L"" : L",") + std::to_wstring(v); any |= v != 0; }
		PS(L"app", (L"painel_tam" + std::to_wstring(k)).c_str(), any ? z : std::wstring());
	}
	for (int i = 0; i < 4; i++) PI((L"nitido" + std::to_wstring(i)).c_str(), (int)(cfg.bgZ[i] * 1000 + .5f));
	for (int i = 0; i < P_COUNT; i++) PI((L"plataforma_fora" + std::to_wstring(i)).c_str(), cfg.platHide[i]);
	for (int k = 0; k < 2; k++) {
		std::wstring n = std::to_wstring(k);
		PI((L"webcam_zoom" + n).c_str(), cfg.wcZ[k]); PI((L"webcam_px" + n).c_str(), (int)lroundf(cfg.wcX[k] * 1000)); PI((L"webcam_py" + n).c_str(), (int)lroundf(cfg.wcY[k] * 1000));
	}
	PI(L"um_na_live", cfg.showOne); PI(L"duas_versoes", cfg.both); PI(L"clipe_tempo", cfg.clipLen); PI(L"clipe_tecla", cfg.clipKey); PI(L"webcam", cfg.camOn);
	PI(L"mic", cfg.micOn); PI(L"pc", cfg.deskOn); PI(L"ruido", cfg.denoise); PI(L"cursor", cfg.cursor);
	PI(L"preencher", cfg.fillScreen); PI(L"esconder", cfg.hideApp); PI(L"clipes", cfg.clips);
	PI(L"pausa_mudo", cfg.pauseMute); for (int i = 0; i < 4; i++) PI((L"previa_lado" + std::to_wstring(i)).c_str(), cfg.sideW[i]); PI(L"ultra_leve", cfg.ultra); PS(L"app", L"ultra_antes", cfg.ultraWas); PI(L"avisa_versao", cfg.verTell); PS(L"app", L"versao", cfg.verWas); PI(L"pausa_fundo", cfg.pauseScreen); PI(L"pausa_escuro", cfg.pauseDark); PI(L"pausa_embacado", cfg.pauseBlur); PI(L"pausa_tecla", cfg.pauseKey); PI(L"voz", cfg.voice); PI(L"voz_fala", cfg.voiceTalk); PI(L"voz_ia", cfg.voiceAi);
	for (int i = 0; i < 2; i++) PS(L"app", (L"som_ajuste" + std::to_wstring(i)).c_str(), OptText(cfg.so[i]));
	PI(L"vol_mic", (int)(cfg.volMic * 100 + .5f)); PI(L"vol_pc", (int)(cfg.volDesk * 100 + .5f));
	PS(L"app", L"camera", cfg.camId); PS(L"app", L"microfone", cfg.micId); PS(L"app", L"saida_som", cfg.deskId); PS(L"app", L"monitor", cfg.monId); PS(L"app", L"janela", cfg.winId);
	PS(L"app", L"canal", cfg.channel); PS(L"twitch", L"conta", cfg.twUser); PS(L"app", L"pausa_texto", cfg.pauseText);
	for (int i = 0; i < P_COUNT; i++) {
		PS(SEC[i], L"ligada", cfg.plat[i] ? L"1" : L"0");
		if (!i && !sink) { PS(L"twitch", L"passe", Seal(cfg.twPass)); PS(L"livepix", L"id", cfg.link[0]); PS(L"livepix", L"segredo", Seal(cfg.link[1])); PS(L"youtube", L"canal", cfg.link[2]); PS(L"youtube", L"api", Seal(cfg.link[3])); }
		if (sink) continue; // as chaves não entram no desfazer
		PS(SEC[i], L"chave", Seal(cfg.key[i]));
		PS(SEC[i], L"servidor", cfg.server[i]);
	}
}

// ---------- formas da webcam ----------
static void CornerPath(Gdiplus::GraphicsPath &p, const Gdiplus::RectF &r, const int *kind, const int *size, bool flip)
{
	using namespace Gdiplus;
	const float X[] = {r.X, r.GetRight(), r.GetRight(), r.X}, Y[] = {r.Y, r.Y, r.GetBottom(), r.GetBottom()}, m = min(r.Width, r.Height) / 100;
	const float U[] = {0, 1, 0, -1}, V[] = {-1, 0, 1, 0}; // por onde o contorno chega em cada canto
	p.StartFigure();
	for (int i = 0; i < 4; i++) {
		const int q = flip ? i ^ 1 : i; // imagem espelhada: esquerda e direita trocam
		const float d = kind[q] ? size[q] * m : 0;
		if (d < .5f) { p.AddLine(X[i], Y[i], X[i], Y[i]); continue; }
		const PointF a(X[i] - U[i] * d, Y[i] - V[i] * d), b(X[i] + U[(i + 1) % 4] * d, Y[i] + V[(i + 1) % 4] * d);
		if (kind[q] == 1) p.AddLine(a, b);
		else p.AddArc(RectF(X[i] - (i == 1 || i == 2 ? 2 * d : 0), Y[i] - (i > 1 ? 2 * d : 0), 2 * d, 2 * d), 180.f + 90 * i, 90);
	}
	p.CloseFigure();
}
void ShapePath(Gdiplus::GraphicsPath &p, const Gdiplus::RectF &r, int shape)
{
	using namespace Gdiplus;
	float cx = r.X + r.Width / 2, cy = r.Y + r.Height / 2, m = min(r.Width, r.Height);
	if (shape == SHAPE_ROUND) {
		p.AddEllipse(cx - m / 2, cy - m / 2, m, m);
	} else if (shape == SHAPE_SOFT) {
		float d = m * .2f;
		p.AddArc(r.X, r.Y, d, d, 180, 90);
		p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
		p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
		p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
		p.CloseFigure();
	} else if (shape == SHAPE_SQUARE) {
		p.AddRectangle(RectF(cx - m / 2, cy - m / 2, m, m));
	} else if (shape == SHAPE_RECT) {
		p.AddRectangle(r);
	} else if (shape >= SHAPE_TALL) {
		const int s = shape - SHAPE_TALL;
		const float w = s ? r.Width : min(r.Width, r.Height * TALL);
		CornerPath(p, RectF(cx - w / 2, r.Y, w, r.Height), cfg.cornK[s], cfg.cornN[s], false);
	} else if (shape == SHAPE_HEX) {
		PointF q[6];
		for (int i = 0; i < 6; i++) {
			float a = 3.14159265f * (i / 3.f - .5f);
			q[i] = PointF(cx + cosf(a) * m / 2, cy + sinf(a) * m / 2);
		}
		p.AddPolygon(q, 6);
	} else {
		float n = shape == SHAPE_PLAY ? 3.4f : 6.f;
		std::vector<PointF> q;
		for (int i = 0; i < 120; i++) {
			float a = i * 6.2831853f / 120, c = cosf(a), s = sinf(a);
			q.push_back(PointF(cx + copysignf(powf(fabsf(c), 2 / n), c) * r.Width / 2,
					   cy + copysignf(powf(fabsf(s), 2 / n), s) * r.Height / 2));
		}
		p.AddPolygon(q.data(), (int)q.size());
	}
}
static std::wstring CornText(int s)
{
	std::wstring o;
	for (int i = 0; i < 4; i++) o += (i ? L"-" : L"") + std::to_wstring(cfg.cornK[s][i]) + L"-" + std::to_wstring(cfg.cornN[s][i]);
	return o;
}
static bool Squareish(int s) { return s == SHAPE_ROUND || s == SHAPE_SQUARE || s == SHAPE_HEX; }

static float *CamCut(int k);
static float CutW(const float *c);
static float CutH(const float *c);
static std::wstring MaskFile(int w, int h, int shape, int k)
{
	using namespace Gdiplus;
	std::wstring f = dataDir + L"\\forma_" + std::to_wstring(shape) + L"_" + std::to_wstring(w) + L"x" +
			 std::to_wstring(h);
	// O corte vale para a parte da câmera que aparece, do jeito que a pessoa vê.
	RectF part(0, 0, (float)w, (float)h);
	const float *c = CamCut(k);
	const bool cut = c[0] + c[1] + c[2] + c[3] > .001f;
	if (shape >= SHAPE_TALL || (cut && !Squareish(shape))) {
		if (shape == SHAPE_TALL && w > h * TALL) { part.Width = h * TALL; part.X = (w - part.Width) / 2; }
		const float W = part.Width;
		part.X += W * c[cfg.mirror ? 2 : 0]; part.Width = W * CutW(c);
		part.Y = h * c[1]; part.Height = h * CutH(c);
		if (shape >= SHAPE_TALL) f += L"_" + CornText(shape - SHAPE_TALL);
		f += cfg.mirror ? L"_e" : L"_d";
		for (int i = 0; i < 4; i++) f += L"_" + std::to_wstring(lroundf(c[i] * 1000));
	}
	f += L".png";
	if (GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES) return f;
	Bitmap b(w, h, PixelFormat32bppARGB);
	Graphics g(&b);
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.Clear(Color(0, 255, 255, 255));
	GraphicsPath p;
	if (shape >= SHAPE_TALL) CornerPath(p, part, cfg.cornK[shape - SHAPE_TALL], cfg.cornN[shape - SHAPE_TALL], cfg.mirror);
	else ShapePath(p, part, shape);
	SolidBrush br(Color(255, 255, 255, 255));
	g.FillPath(&br, &p);
	CLSID png;
	CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &png);
	b.Save(f.c_str(), &png, nullptr);
	return f;
}

// ---------- OBS ----------
// A página de cada convidado avisa por aqui quando a pessoa entra e sai. Esses avisos não vão para o log.txt.
static std::mutex guestMx;
static std::map<std::string, bool> guestOn;
bool GuestOn(const std::string &id) { std::lock_guard<std::mutex> g(guestMx); auto i = guestOn.find(id); return i != guestOn.end() && i->second; }
bool IsGuest(const Item &t) { return t.type == IT_WEB && t.data.find(L"/convidado.html?") != std::wstring::npos; }
static void GuestPage()
{
	FILE *h = _wfopen((dataDir + L"\\convidado.html").c_str(), L"wb");
	if (!h) return;
	fputs(R"H(<!doctype html><meta charset="utf-8"><title>Convidado</title>
<style>html,body{margin:0;height:100%;background:transparent;overflow:hidden}iframe{border:0;position:absolute;inset:0;width:100%;height:100%}</style>
<body><script>
const p=new URLSearchParams(location.search),id=p.get('id'),f=document.createElement('iframe'),say=t=>console.error('FYWG '+id+' '+t+' .');
f.allow='autoplay';
f.src='https://vdo.ninja/?cleanoutput&transparent&cover&solo#room='+p.get('r')+'&view='+id+'&p='+p.get('p');
addEventListener('message',e=>{if(e.source===f.contentWindow&&e.data&&e.data.action==='view-connection'&&e.data.streamID===id)say(e.data.value?'on':'off')});
say('off');
document.body.append(f);
</script>
)H", h);
	fclose(h);
}
static void Log(int lvl, const char *fmt, va_list a, void *)
{
	if (!logf_) return;
	char b[4096];
	vsnprintf(b, sizeof b, fmt, a);
	if (const char *p = strstr(b, "FYWG ")) {
		char id[64], st[8];
		if (sscanf(p + 5, "%63s %7s", id, st) == 2) {
			const bool on = !strcmp(st, "on");
			bool was;
			{ std::lock_guard<std::mutex> g(guestMx); was = guestOn[id]; guestOn[id] = on; }
			if (was != on && wnd) PostMessageW(wnd, WM_GUEST, on, 0);
		}
		return;
	}
	if (strstr(b, "DShow Device: 'Webcam'") || (strstr(b, "Webcam: ") && strstr(b, "failed"))) camTried = true;
	SYSTEMTIME t;
	GetLocalTime(&t);
	fprintf(logf_, "%02d:%02d:%02d.%03d [%d] %s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, lvl, b);
	fflush(logf_);
}
// O motor vem na pasta "motor", ao lado do app. Sem ela, vale o OBS instalado no PC.
const std::string &MotorDir()
{
	static const std::string d = [] {
#ifndef _WIN32
		return PxMotorDir();
#else
		wchar_t p[MAX_PATH] = L"";
		GetModuleFileNameW(nullptr, p, MAX_PATH);
		if (wchar_t *b = wcsrchr(p, L'\\')) *b = 0;
		std::wstring m = std::wstring(p) + L"\\motor";
		if (GetFileAttributesW((m + L"\\bin\\64bit\\obs.dll").c_str()) == INVALID_FILE_ATTRIBUTES) return std::string(OBS_DIR_U8);
		for (auto &c : m) if (c == L'\\') c = L'/';
		return U8(m);
#endif
	}();
	return d;
}
#ifdef FYW_MEDIR
// Imagens e vídeos de mentira dos testes: a pasta vem de FYW_TESTES.
static const char *TestFile(const char *n)
{
	static std::list<std::string> all;
	const char *d = getenv("FYW_TESTES");
	return all.emplace_back(std::string(d ? d : ".") + "/" + n).c_str();
}
#endif
static void Load(const char *n)
{
#ifndef _WIN32
	if (!PxCarrega(n)) blog(LOG_WARNING, "Belero: nao abriu %s", n);
#else
	std::string base = MotorDir() + "/core/" + n + "/";
	obs_module_t *m = nullptr;
	if (obs_open_module(&m, (base + n + ".dll").c_str(), (base + "data/").c_str()) != MODULE_SUCCESS ||
	    !obs_init_module(m))
		blog(LOG_WARNING, "Belero: nao abriu %s", n);
#endif
}
// ---------- plugins do OBS ----------
static std::vector<PlugInfo> plugs;
static std::vector<std::string> plugIds;
std::vector<PlugInfo> Plugs() { return plugs; }
std::vector<FiltKind> PlugKinds()
{
	std::vector<FiltKind> v;
	for (auto &id : plugIds) {
		const char *n = obs_source_get_display_name(id.c_str());
		if (n && *n) v.push_back({id, W(n)});
	}
	return v;
}
static bool HasText(const std::wstring &file, const char *t)
{
	FILE *f = _wfopen(file.c_str(), L"rb");
	if (!f) return false;
	std::string s;
	char b[65536];
	for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) s.append(b, n);
	fclose(f);
	return s.find(t) != std::string::npos;
}
static std::set<std::string> InputIds()
{
	std::set<std::string> v;
	const char *id;
	for (size_t i = 0; obs_enum_input_types(i, &id); i++) if (!(obs_get_source_output_flags(id) & OBS_SOURCE_CAP_DISABLED)) v.insert(id);
	return v;
}
// Os mesmos plugins instalados no OBS. Os que só abrem janelas dentro do OBS ficam de fora.
// Antes de abrir cada um, o nome fica anotado: se ele derrubar o app, na próxima vez é pulado.
static void LoadPlugins()
{
	std::wstring mark = dataDir + L"\\plugin_abrindo.txt", bad = dataDir + L"\\plugins_pulados.txt";
	auto read = [](const std::wstring &p) {
		std::string s;
		if (FILE *f = _wfopen(p.c_str(), L"rb")) { char b[4096]; s.assign(b, fread(b, 1, sizeof b, f)); fclose(f); }
		return s;
	};
	std::string crash = read(mark), skip = read(bad);
	if (!crash.empty()) {
		skip += crash + "\n";
		if (FILE *f = _wfopen(bad.c_str(), L"wb")) { fwrite(skip.data(), 1, skip.size(), f); fclose(f); }
		DeleteFileW(mark.c_str());
	}
	struct P { std::string name, dll, data; };
	std::vector<P> v;
	std::set<std::string> seen;
	auto there = [](const std::string &p) { return GetFileAttributesW(W(p).c_str()) != INVALID_FILE_ATTRIBUTES; };
#ifndef _WIN32
	for (auto &p : PxPlugins()) if (there(p.file) && seen.insert(p.name).second) v.push_back({p.name, p.file, p.data});
	const char *const QT = "libQt6Widgets.so";
#else
	const char *const QT = "Qt6Widgets.dll";
	auto each = [](const std::string &pat, std::function<void(std::string)> fn) {
		WIN32_FIND_DATAW d;
		HANDLE h = FindFirstFileW(W(pat).c_str(), &d);
		if (h == INVALID_HANDLE_VALUE) return;
		do if (d.cFileName[0] != L'.') fn(U8(d.cFileName)); while (FindNextFileW(h, &d));
		FindClose(h);
	};
	wchar_t pd[MAX_PATH] = L"";
	GetEnvironmentVariableW(L"ProgramData", pd, MAX_PATH);
	std::string a = U8(pd) + "/obs-studio/plugins/", o = MotorDir();
	for (auto &c : a) if (c == '\\') c = '/';
	auto put = [&](P p) { if (there(p.dll) && !there(o + "/core/" + p.name) && seen.insert(p.name).second) v.push_back(p); };
	each(a + "*", [&](std::string n) {
		put({n, a + n + "/bin/64bit/" + n + ".dll", a + n + "/data/"});
		put({n, a + n + "/" + n + ".dll", a + n + "/data/"});
	});
	each(o + "/obs-plugins/64bit/*.dll", [&](std::string n) { n.resize(n.size() - 4); put({n, o + "/obs-plugins/64bit/" + n + ".dll", o + "/data/obs-plugins/" + n + "/"}); });
#endif
	std::set<std::string> before = InputIds();
	for (auto &p : v) {
		bool own = p.name == "svg-source" || p.name.find("logi_") == 0 || skip.find(p.name + "\n") != std::string::npos || HasText(W(p.dll), QT);
		obs_module_t *m = nullptr;
		bool ok = false;
		if (!own) {
			if (FILE *f = _wfopen(mark.c_str(), L"wb")) { fwrite(p.name.data(), 1, p.name.size(), f); fclose(f); }
			ok = obs_open_module(&m, p.dll.c_str(), p.data.c_str()) == MODULE_SUCCESS && obs_init_module(m);
			DeleteFileW(mark.c_str());
		}
		const char *n = m ? obs_get_module_name(m) : nullptr;
		plugs.push_back({W(n && *n ? n : p.name.c_str()), ok});
		blog(LOG_INFO, "Plugin %s: %s", p.name.c_str(), ok ? "ligado" : own ? "so no OBS" : "nao abriu");
	}
	for (auto &id : InputIds()) if (!before.count(id)) plugIds.push_back(id);
}
// Navegador (o mesmo do OBS). Demora para abrir, então só entra quando há uma página na cena ou quando pedem uma.
static bool webOn;
static void LoadWeb(bool force = false)
{
	if (webOn || (webOn = obs_source_get_display_name("browser_source") != nullptr)) return;
	for (auto &t : cfg.items) force |= t.type == IT_WEB;
	if (!force) return;
#ifndef _WIN32
	Load("obs-browser");
	webOn = obs_source_get_display_name("browser_source") != nullptr;
#else
	std::wstring dir = W(MotorDir() + "/core/obs-browser");
	for (auto &c : dir) if (c == L'/') c = L'\\';
	AddDllDirectory(dir.c_str());
	std::wstring bin = W(MotorDir() + "/bin/64bit");
	for (auto &c : bin) if (c == L'/') c = L'\\';
	AddDllDirectory(bin.c_str());
	// Ele precisa de peças de duas pastas; quando o OBS abre sozinho, só olha uma. Aberto aqui antes, acha todas.
	if (!LoadLibraryExW((dir + L"\\obs-browser.dll").c_str(), nullptr, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS | LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR)) blog(LOG_WARNING, "Belero: navegador nao carregou, erro %lu", GetLastError());
	SetDllDirectoryW(dir.c_str());
	Load("obs-browser");
	webOn = obs_source_get_display_name("browser_source") != nullptr;
	SetDllDirectoryW(bin.c_str());
#endif
}
bool WebReady() { LoadWeb(true); return webOn; }
static void Box(obs_sceneitem_t *i, float x, float y, float w, float h, obs_bounds_type t)
{
	vec2 p, b;
	vec2_set(&p, x, y);
	vec2_set(&b, w, h);
	obs_sceneitem_set_bounds_type(i, t);
	obs_sceneitem_set_bounds(i, &b);
	obs_sceneitem_set_pos(i, &p);
}
static float MaxDb(const float v[MAX_AUDIO_CHANNELS]) { return max(v[0], v[1]); }
static std::atomic<float> micTop{-100.f};
static std::atomic<ULONGLONG> micAt{0};
// raw: como o som chega, sem o volume e sem o mudo. Só o tamanho dele; o som em si não é guardado.
static void OnMic(void *, const float *, const float *peak, const float *raw)
{
	levelMic = MaxDb(peak);
	const float v = MaxDb(raw);
	if (v > micTop) micTop = v;
	micAt = GetTickCount64();
}
#ifdef FYW_MEDIR
static int FakeVoice() { static const int k = _wgetenv(L"FYW_FALA") ? _wtoi(_wgetenv(L"FYW_FALA")) : 0; return k; } // 1: alguém falando; 2: teclado; 3: silêncio
#endif
float MicPeak()
{
#ifdef FYW_MEDIR
	if (const int k = FakeVoice()) {
		static int n;
		n++;
		return k == 1 ? (n % 9 < 7 ? -18.f - n % 5 : -55.f) : k == 2 ? (n % 5 < 2 ? -30.f : -58.f) : -62.f;
	}
#endif
	return micTop.exchange(-100.f);
}
bool MicFlows()
{
#ifdef FYW_MEDIR
	if (FakeVoice()) return true;
#endif
	return GetTickCount64() - micAt < 1500;
}
static void OnDesk(void *, const float *, const float *peak, const float *) { levelDesk = MaxDb(peak); }

static const char *PropOf(int what)
{
	return what == 0 ? "video_device_id" : what == 1 || what == 4 ? "device_id" : what == 2 ? "monitor_id" : "window";
}
// Lista as webcams direto do Windows. A lista do OBS abre câmera por câmera e trava uns 5 segundos.
static std::vector<Dev> Cams()
{
#ifndef _WIN32
	return PxAparelhos(0, cam);
#else
	std::vector<Dev> v;
	ICreateDevEnum *en = nullptr;
	IEnumMoniker *it = nullptr;
	if (FAILED(CoCreateInstance(CLSID_SystemDeviceEnum, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&en)))) return v;
	// Mesmo formato de nome que o plugin do OBS usa: "nome:caminho", com # e : trocados.
	auto enc = [](const std::wstring &s) {
		std::wstring o;
		for (wchar_t c : s) c == L'#' ? o += L"#22" : c == L':' ? o += L"#3A" : o += c;
		return o;
	};
	if (en->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &it, 0) == S_OK) {
		IMoniker *m = nullptr;
		while (it->Next(1, &m, nullptr) == S_OK) {
			IPropertyBag *b = nullptr;
			if (SUCCEEDED(m->BindToStorage(nullptr, nullptr, IID_PPV_ARGS(&b)))) {
				VARIANT n, p;
				VariantInit(&n);
				VariantInit(&p);
				if (SUCCEEDED(b->Read(L"FriendlyName", &n, nullptr)) && n.vt == VT_BSTR) {
					b->Read(L"DevicePath", &p, nullptr);
					v.push_back({enc(n.bstrVal) + L":" + (p.vt == VT_BSTR ? enc(p.bstrVal) : L""), n.bstrVal});
				}
				VariantClear(&n);
				VariantClear(&p);
				b->Release();
			}
			m->Release();
		}
		it->Release();
	}
	en->Release();
	return v;
#endif
}
std::wstring TrOut(const std::wstring &s); // traduz; está no main.cpp
static std::wstring MonOwn(const std::wstring &id) { for (auto &m : cfg.monName) if (m.first == id) return m.second; return L""; }
std::vector<Dev> Devices(int what)
{
	if (what == 0) return Cams();
#ifndef _WIN32
	std::vector<Dev> got = PxAparelhos(what, what == 1 ? mic : what == 2 ? screen : what == 4 ? desk : winS);
	if (what == 2) for (auto &m : got) if (const std::wstring own = MonOwn(m.id); !own.empty()) { const size_t c = m.name.find(L": "); m.name = own + L": " + (c == m.name.npos ? m.name : m.name.substr(c + 2)); }
	return got;
#else
	std::vector<Dev> v;
	obs_source_t *s = what == 1 ? mic : what == 2 ? screen : what == 4 ? desk : winS;
	if (!s) return v;
	obs_properties_t *ps = obs_source_properties(s);
	obs_property_t *p = obs_properties_get(ps, PropOf(what));
	size_t total = p ? obs_property_list_item_count(p) : 0;
#ifdef FYW_MEDIR
	// Nos testes a tela é um desenho: dois monitores de mentira.
	static const char *FAKE[][2] = {{"\\\\?\\DISPLAY#AAA1#x", "LG ULTRAGEAR: 2560x1440 @ 0,0"}, {"\\\\?\\DISPLAY#BBB2#y", "DELL P2419H: 1080x1920 @ 2560,0"}};
	const bool fake = what == 2 && !p;
	if (fake) total = 2;
#else
	const bool fake = false;
	static const char *FAKE[1][2] = {};
#endif
	for (size_t i = 0; i < total; i++) {
		const char *id = fake ? FAKE[i][0] : obs_property_list_item_string(p, i), *nm = fake ? FAKE[i][1] : obs_property_list_item_name(p, i);
		if (id && *id && strcmp(id, "DUMMY")) {
			std::wstring n = W(nm ? nm : id);
			// "LG: 3440x1440 @ 0,0" vira "LG: 3440x1440".
			size_t at = what == 2 ? n.find(L" @ ") : std::wstring::npos;
			// O principal fica sempre em 0,0: vem marcado e em primeiro, e é o usado quando ninguém escolheu.
			if (at != std::wstring::npos) {
				bool main = n.compare(at, 6, L" @ 0,0") == 0 && (at + 6 == n.size() || n[at + 6] == L' ');
				n = n.substr(0, at);
				if (const std::wstring own = MonOwn(W(id)); !own.empty()) { const size_t c = n.find(L": "); n = own + L": " + (c == n.npos ? n : n.substr(c + 2)); }
				if (main) { v.insert(v.begin(), {W(id), n + L" (" + TrOut(L"Principal") + L")"}); continue; }
			}
			// "[chrome.exe]: Título" vira só o título, e o próprio app fica fora.
			if (what == 3) {
				size_t e = n.find(L"]: ");
				if (e != std::wstring::npos) n = n.substr(e + 3);
				if (n.empty() || n == L"Belero Stream") continue;
			}
			v.push_back({W(id), n});
		}
	}
	obs_properties_destroy(ps);
	return v;
#endif
}
static std::string Pick(int what, const std::wstring &want)
{
	auto v = Devices(what);
	for (auto &d : v)
		if (d.id == want) return U8(d.id);
	if (what == 0 && !want.empty()) return "";
	return v.empty() ? "" : U8(v[0].id);
}

// Nome curto do que está em uso agora, para mostrar ao lado de "Tela" e "Webcam".
std::wstring SourceName(int what)
{
	obs_source_t *s = what == 0 ? cam : screen;
	if (what == 2 && !cfg.winId.empty()) {
		std::wstring n = cfg.winId.substr(cfg.winId.rfind(L':') + 1); // "título:classe:programa.exe"
		n = n.substr(0, n.rfind(L'.'));
		if (!n.empty()) n[0] = (wchar_t)towupper(n[0]);
		return n;
	}
	std::string id;
	if (s) {
		obs_data_t *d = obs_source_get_settings(s);
		id = obs_data_get_string(d, PropOf(what));
		obs_data_release(d);
	}
	if (what == 0) {
		std::wstring n = id.empty() ? cfg.camId : W(id.c_str());
		n = n.substr(0, n.find(L':'));
		for (size_t p; (p = n.find(L"#3A")) != n.npos;) n.replace(p, 3, L":");
		for (size_t p; (p = n.find(L"#22")) != n.npos;) n.replace(p, 3, L"#");
		return n;
	}
	static std::string last;
	static std::wstring name, own;
	if (const std::wstring now = MonOwn(W(id.c_str())); id != last || now != own) {
		own = now;
		name.clear();
		for (auto &d : Devices(2)) if (U8(d.id) == id) name = d.name.substr(0, d.name.find(L": "));
		last = id;
	}
	return name;
}

// Mudou o que aparece? Então a imagem de antes entra na transição.
static void FadeWatch()
{
	static std::wstring last;
	std::wstringstream o;
	o << cfg.scene << L'|' << cfg.cur << paused << cfg.camOn << cfg.screenOn << cfg.showClock << cfg.showTitle << cfg.showChat << StandNow() << L'|' << cfg.winId << L'|' << cfg.monId;
	for (auto &t : cfg.items) if (!SndOnly(t.type)) o << L'|' << t.id << t.on;
	std::wstring now = o.str();
	if (now == last) return;
	if (!last.empty() && sets[0].sc && !studio) SceneFade();
	last = now;
}
// Como o monitor é capturado. O jeito antigo (0) se desliga e religa quando uma janela escondida da live abre ou fecha, e quem
// assiste vê a tela piscar preto. O novo (2) segue sem parar. No Windows 10 ele desenha uma borda amarela no monitor: lá, fica o antigo.
static void MonHow(obs_data_t *d)
{
#ifdef _WIN32
	static const int how = [] {
#ifdef FYW_MEDIR
		if (const wchar_t *p = _wgetenv(L"FYW_TELA")) return _wtoi(p);
#endif
		OSVERSIONINFOW v{sizeof v};
		const auto f = (LONG(WINAPI *)(OSVERSIONINFOW *))GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
		return f && !f(&v) && v.dwBuildNumber >= 22000 ? 2 : 0;
	}();
	obs_data_set_int(d, "method", how);
#endif
}
static bool curOff; // a pessoa está mexendo no app, que não aparece na live: a setinha some junto
void ApplyMonitor()
{
	if (!screen) return;
	FadeWatch();
	{
		// No modo estúdio, outra tela ou janela entra pela segunda captura: a que está no ar continua igual.
		static std::wstring mon[2], win[2];
		auto same = [&](int i) { return mon[i] == cfg.monId && win[i] == cfg.winId; };
		if (studio && !same(edSlot)) { if (edSlot == liveSlot) edSlot = 1 - liveSlot; else if (same(liveSlot)) edSlot = liveSlot; }
		screen = screens[edSlot];
		winS = wins[edSlot];
		mon[edSlot] = cfg.monId;
		win[edSlot] = cfg.winId;
	}
	obs_data_t *d = obs_data_create();
	obs_data_set_string(d, "monitor_id", Pick(2, cfg.monId).c_str());
	MonHow(d);
	obs_data_set_bool(d, "capture_cursor", false); // quem desenha é o filtro da setinha
	obs_source_update(screen, d);
	obs_data_release(d);
	if (winS) {
		d = obs_data_create();
		obs_data_set_string(d, "window", U8(cfg.winId).c_str());
		obs_data_set_int(d, "method", 2);
		obs_data_set_bool(d, "cursor", cfg.cursor);
		obs_data_set_bool(d, "client_area", true);
		obs_source_update(winS, d);
		obs_data_release(d);
	}
	ApplyScene();
}
// A setinha é desenhada pelo app, por cima da captura. Assim ela some e volta sem religar a captura, que piscava a tela.
static std::atomic<bool> curShow{true};
void CursorLive(bool show) { curOff = !show; curShow = show; }
struct CurF { obs_source_t *me; std::mutex mx; std::wstring mon; RECT r; ULONGLONG when; HCURSOR was; gs_texture_t *tex; int w, h, hx, hy; };
static RECT MonRect(const std::wstring &id)
{
	RECT r{};
	for (DWORD i = 0;; i++) {
		DISPLAY_DEVICEW a{sizeof a}, b{sizeof b};
		if (!EnumDisplayDevicesW(nullptr, i, &a, 0)) break;
		if (!(a.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP)) continue;
		EnumDisplayDevicesW(a.DeviceName, 0, &b, EDD_GET_DEVICE_INTERFACE_NAME);
		DEVMODEW d{};
		d.dmSize = sizeof d;
		if (id == b.DeviceID && EnumDisplaySettingsW(a.DeviceName, ENUM_CURRENT_SETTINGS, &d)) r = {d.dmPosition.x, d.dmPosition.y, d.dmPosition.x + (LONG)d.dmPelsWidth, d.dmPosition.y + (LONG)d.dmPelsHeight};
	}
	return r;
}
static bool CurLoad(CurF &f, HCURSOR c)
{
	ICONINFO ii{};
	if (!GetIconInfo(c, &ii)) return false;
	BITMAP b{};
	GetObjectW(ii.hbmColor ? ii.hbmColor : ii.hbmMask, sizeof b, &b);
	const int w = b.bmWidth, h = ii.hbmColor ? b.bmHeight : b.bmHeight / 2;
	bool ok = w > 0 && h > 0 && w <= 512 && h <= 512;
	if (ok) {
		BITMAPINFO bi{};
		auto read = [&](HBITMAP q, int lines) {
			std::vector<uint32_t> px((size_t)w * lines);
			bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -lines, 1, 32, BI_RGB};
			HDC dc = GetDC(nullptr);
			GetDIBits(dc, q, 0, lines, px.data(), &bi, DIB_RGB_COLORS);
			ReleaseDC(nullptr, dc);
			return px;
		};
		std::vector<uint32_t> out((size_t)w * h), mask = read(ii.hbmMask, ii.hbmColor ? h : 2 * h);
		if (ii.hbmColor) {
			out = read(ii.hbmColor, h);
			bool alpha = false;
			for (uint32_t v : out) alpha = alpha || v >> 24;
			if (!alpha) for (size_t i = 0; i < out.size(); i++) out[i] = mask[i] & 0xFFFFFF ? 0 : out[i] | 0xFF000000;
		} else {
			// Setinha de duas cores. O pedaço que inverte o fundo (a barrinha de texto) sai branco com contorno preto.
			std::vector<char> inv(out.size());
			for (size_t i = 0; i < out.size(); i++) {
				bool a = mask[i] & 0xFFFFFF, x = mask[i + out.size()] & 0xFFFFFF;
				inv[i] = a && x;
				out[i] = inv[i] ? 0xFFFFFFFF : a ? 0 : x ? 0xFFFFFFFF : 0xFF000000;
			}
			for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
				if (out[y * w + x]) continue;
				bool by = false;
				for (int j = max(0, y - 1); j <= min(h - 1, y + 1); j++) for (int i = max(0, x - 1); i <= min(w - 1, x + 1); i++) by = by || inv[j * w + i];
				if (by) out[y * w + x] = 0xFF000000;
			}
		}
		gs_texture_destroy(f.tex);
		const uint8_t *d = (const uint8_t *)out.data();
		f.tex = gs_texture_create(w, h, GS_BGRA, 1, &d, 0);
		f.w = w; f.h = h; f.hx = ii.xHotspot; f.hy = ii.yHotspot;
	}
	if (ii.hbmColor) DeleteObject(ii.hbmColor);
	if (ii.hbmMask) DeleteObject(ii.hbmMask);
	return ok;
}
static void RegisterCursor()
{
	obs_source_info i{};
	i.id = "fyw_setinha";
	i.type = OBS_SOURCE_TYPE_FILTER;
	i.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_SRGB;
	i.get_name = [](void *) { return "Setinha"; };
	i.create = [](obs_data_t *, obs_source_t *s) -> void * { CurF *f = new CurF(); f->me = s; return f; };
	i.destroy = [](void *p) {
		CurF *f = (CurF *)p;
		obs_enter_graphics();
		gs_texture_destroy(f->tex);
		obs_leave_graphics();
		delete f;
	};
	i.video_render = [](void *p, gs_effect_t *) {
		CurF &f = *(CurF *)p;
		obs_source_t *t = obs_filter_get_target(f.me), *top = obs_filter_get_parent(f.me);
		obs_source_skip_video_filter(f.me);
		CURSORINFO ci{sizeof ci};
		if (!t || !curShow || ((top == screens[0] || top == screens[1]) && !cfg.cursor) || !GetCursorInfo(&ci) || !(ci.flags & CURSOR_SHOWING)) return;
		const float sw = (float)obs_source_get_base_width(t), sh = (float)obs_source_get_base_height(t);
		if (sw < 1 || sh < 1) return;
		if (!f.when || GetTickCount64() - f.when > 2000) {
			f.when = GetTickCount64();
			obs_data_t *d = obs_source_get_settings(top);
			f.r = MonRect(W(obs_data_get_string(d, "monitor_id")));
			obs_data_release(d);
		}
		const float rw = (float)(f.r.right - f.r.left), rh = (float)(f.r.bottom - f.r.top);
		if (rw < 1 || rh < 1 || !PtInRect(&f.r, ci.ptScreenPos)) return;
		if (ci.hCursor != f.was) { f.was = ci.hCursor; if (!CurLoad(f, ci.hCursor)) return; }
		if (!f.tex) return;
		// Só a parte que cabe na tela: a setinha não vaza para fora da imagem.
		int x = ci.ptScreenPos.x - f.r.left - f.hx, y = ci.ptScreenPos.y - f.r.top - f.hy, l = max(0, -x), u = max(0, -y), cw = min(f.w, (int)rw - x) - l, ch = min(f.h, (int)rh - y) - u;
		if (cw <= 0 || ch <= 0) return;
		gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_DEFAULT);
		const bool lin = gs_get_linear_srgb(), was = gs_framebuffer_srgb_enabled();
		gs_enable_framebuffer_srgb(lin);
		gs_eparam_t *im = gs_effect_get_param_by_name(e, "image");
		if (lin) gs_effect_set_texture_srgb(im, f.tex); else gs_effect_set_texture(im, f.tex);
		gs_blend_state_push();
		gs_blend_function_separate(GS_BLEND_SRCALPHA, GS_BLEND_INVSRCALPHA, GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
		gs_matrix_push();
		gs_matrix_scale3f(sw / rw, sh / rh, 1);
		gs_matrix_translate3f((float)(x + l), (float)(y + u), 0);
		while (gs_effect_loop(e, "Draw")) gs_draw_sprite_subregion(f.tex, 0, l, u, cw, ch);
		gs_matrix_pop();
		gs_blend_state_pop();
		gs_enable_framebuffer_srgb(was);
	};
	obs_register_source(&i);
}
static void CursorOn(obs_source_t *s)
{
	if (!s) return;
	obs_source_t *f = obs_source_create_private("fyw_setinha", "Setinha", nullptr);
	if (!f) return;
	obs_source_filter_add(s, f);
	obs_source_release(f);
}
static std::atomic<int> camFrames{0};
// ---------- entrada de som: qual entrada da interface, e efeito de guitarra ----------
// Muda o tom sem mudar a velocidade: lê a voz mais devagar ou mais depressa e, de tempos em tempos,
// pula para um trecho parecido, com uma emenda suave.
struct Pitch {
	static const int N = 16384;
	std::vector<float> b = std::vector<float>(N);
	int w = 0, fade = 0;
	double d = 1200, old = 0;
	float at(double back) const
	{
		const double p = w - back + N * 4.0;
		const int i = (int)p;
		const float f = (float)(p - i);
		return b[i & (N - 1)] * (1 - f) + b[(i + 1) & (N - 1)] * f;
	}
	float run(float x, float r)
	{
		const int FADE = 384, LO = 200, HI = 2200;
		b[w & (N - 1)] = x;
		const double go = 1 - r;
		if (!fade && ((go > 0 && d > HI) || (go < 0 && d < LO + FADE * -go + 8))) {
			// Procura o pulo que combina melhor com o que está tocando.
			const int sg = go > 0 ? -1 : 1;
			float best = -1e9f;
			int jump = 700;
			for (int L = 240; L <= 1500; L += 3) {
				const double q = d + sg * L;
				if (q < LO) break;
				float c = 0, e = 1e-9f;
				for (int k = 0; k < 400; k += 5) { const float u = at(d + k), v = at(q + k); c += u * v; e += v * v; }
				c /= sqrtf(e);
				if (c > best) { best = c; jump = L; }
			}
			old = d;
			d = d + sg * jump;
			fade = FADE;
		}
		float y = at(d);
		if (fade) {
			const float t = fade / (float)FADE, k = t * t * (3 - 2 * t);
			y = y * (1 - k) + at(old) * k;
			old += go;
			fade--;
		}
		d += go;
		if (++w >= N * 1024) w = 0;
		return y;
	}
};
struct Pedal {
	std::atomic<int> ch{0}, amp{0}, voz{0};
	int vNow = 0;
	Pitch pit;
	double osc = 0;
	float v1 = 0, v2 = 0, v3 = 0, v4 = 0, env = 0;
	std::vector<float> cave;
	size_t cAt = 0;
	int rate = 48000;
	float hp[2] = {}, hx[2] = {}, l1[2] = {}, l2[2] = {};
	std::vector<float> echo[2];
	size_t at = 0;
};
static void PedalSet(void *p, obs_data_t *d) { ((Pedal *)p)->ch = (int)obs_data_get_int(d, "ch"); ((Pedal *)p)->amp = (int)obs_data_get_int(d, "amp"); ((Pedal *)p)->voz = (int)obs_data_get_int(d, "voz"); }
static void PedalRun(Pedal &p, float **c, uint32_t n, int amp)
{
	// Ganho, corte de agudos em Hz, volume de saída, eco (mistura e repetição) e tempo do eco em segundos.
	static const float SET[][6] = {{1, 9000, 1, .22f, .30f, .28f}, {5, 5200, .55f, .06f, .15f, .09f}, {22, 4300, .38f, .05f, .10f, .07f}, {30, 4800, .36f, .28f, .38f, .36f}};
	const float *s = SET[min(4, max(1, amp)) - 1], pi2 = 6.2831853f;
	const float a = 1 - expf(-pi2 * s[1] / p.rate), h = expf(-pi2 * 85 / p.rate);
	const size_t len = max<size_t>(1, (size_t)(s[5] * p.rate));
	for (int k = 0; k < 2; k++) if (p.echo[k].size() != len) { p.echo[k].assign(len, 0); p.at = 0; }
	for (uint32_t i = 0; i < n; i++) {
		for (int k = 0; k < 2; k++) {
			if (!c[k]) continue;
			const float x = c[k][i];
			float y = h * (p.hp[k] + x - p.hx[k]); // tira o ronco grave
			p.hx[k] = x;
			p.hp[k] = fabsf(y) < 1e-15f ? 0 : y;
			if (amp > 1) y = tanhf(y * s[0] + .12f) - .1194f; // a válvula: um lado aperta antes do outro
			p.l1[k] += a * (y - p.l1[k]);
			p.l2[k] += a * (p.l1[k] - p.l2[k]);
			y = p.l2[k] * s[2];
			float &e = p.echo[k][p.at], o = e;
			e = fabsf(y + o * s[4]) < 1e-15f ? 0 : y + o * s[4];
			c[k][i] = min(1.f, max(-1.f, y + o * s[3]));
		}
		if (++p.at >= len) p.at = 0;
	}
}
// 1 locutor, 2 grossa, 3 fina, 4 monstro, 5 robô, 6 rádio antigo, 7 caverna, 8 alienígena
static void VozRun(Pedal &p, float *l, float *r, uint32_t n, int v)
{
	const float RATIO[VOZ_COUNT] = {1, 1, .80f, 1.42f, .62f, 1, 1, 1, 1.18f}, pi2 = 6.2831853f, rate = (float)p.rate;
	if (v != p.vNow) { p.vNow = v; p.v1 = p.v2 = p.v3 = p.v4 = p.env = 0; p.cave.assign((size_t)(rate * .5f), 0); p.cAt = 0; }
	auto lp = [&](float hz) { return 1 - expf(-pi2 * hz / rate); };
	const float grave = lp(180), hi = lp(v == 6 ? 2600.f : 4200.f), lo = lp(v == 6 ? 480.f : 70.f);
	for (uint32_t i = 0; i < n; i++) {
		float x = r ? (l[i] + r[i]) / 2 : l[i], y = x;
		if (RATIO[v] != 1) y = p.pit.run(x, RATIO[v]);
		if (v == 1 || v == 2 || v == 4) {
			// Mais corpo embaixo, e o volume fica mais parelho.
			p.v1 += grave * (y - p.v1);
			y += p.v1 * (v == 1 ? .9f : .5f);
			const float a = fabsf(y);
			p.env += (a > p.env ? .004f : .0002f) * (a - p.env);
			y *= p.env > .06f ? powf(.06f / p.env, .35f) * 1.25f : 1.25f;
			if (v == 4) y = tanhf(y * 2.2f) * .7f;
		} else if (v == 5 || v == 8) {
			p.osc += (v == 5 ? 55 : 32) / rate;
			if (p.osc >= 1) p.osc -= 1;
			const float s = sinf((float)p.osc * pi2);
			y = v == 5 ? y * (s > 0 ? 1.f : -.25f) : y * (.35f + .65f * s);
			float &c = p.cave[(p.cAt + p.cave.size() - (size_t)(rate * .009f)) % p.cave.size()];
			p.v2 += lp(5000) * (y + c * .55f - p.v2);
			p.cave[p.cAt] = y + c * .55f;
			y = p.v2 * .8f;
			if (++p.cAt >= p.cave.size()) p.cAt = 0;
		} else if (v == 6) {
			p.v1 += lo * (y - p.v1); p.v2 += lo * (y - p.v1 - p.v2);
			y = tanhf((y - p.v1 - p.v2) * 6) * .5f;
			p.v3 += hi * (y - p.v3); p.v4 += hi * (p.v3 - p.v4);
			y = p.v4;
		} else if (v == 7) {
			static const float T[] = {.0297f, .0371f, .0411f, .0437f, .137f, .281f}, A[] = {.32f, .30f, .28f, .26f, .20f, .14f};
			float w = 0;
			const size_t m = p.cave.size();
			for (int k = 0; k < 6; k++) w += p.cave[(p.cAt + m - (size_t)(T[k] * rate)) % m] * A[k];
			p.v1 += lp(3200) * (w - p.v1);
			p.cave[p.cAt] = y * .5f + p.v1 * .62f;
			if (++p.cAt >= m) p.cAt = 0;
			y = y * .75f + p.v1 * 1.1f;
		}
		for (float *q : {&p.v1, &p.v2, &p.v3, &p.v4, &p.env}) if (fabsf(*q) < 1e-15f) *q = 0;
		y = min(1.f, max(-1.f, y));
		l[i] = y;
		if (r) r[i] = y;
	}
}
static obs_audio_data *PedalAudio(void *q, obs_audio_data *d)
{
	Pedal &p = *(Pedal *)q;
	const int ch = p.ch, amp = p.amp;
	float *l = (float *)d->data[0], *r = (float *)d->data[1];
	if (ch && l && r) for (uint32_t i = 0; i < d->frames; i++) l[i] = r[i] = ch == 1 ? l[i] : ch == 2 ? r[i] : (l[i] + r[i]) / 2;
	if (amp > 0 && l) { float *c[2] = {l, r}; PedalRun(p, c, d->frames, amp); }
	const int voz = p.voz;
	if (voz > 0 && voz < VOZ_COUNT && l) VozRun(p, l, r, d->frames, voz);
	else p.vNow = 0;
	return d;
}
static void RegisterPedal()
{
	obs_source_info i{};
	i.id = "fyw_entrada";
	i.type = OBS_SOURCE_TYPE_FILTER;
	i.output_flags = OBS_SOURCE_AUDIO;
	i.get_name = [](void *) { return "Entrada"; };
	i.create = [](obs_data_t *d, obs_source_t *) -> void * { Pedal *p = new Pedal; p->rate = (int)audio_output_get_sample_rate(obs_get_audio()); PedalSet(p, d); return p; };
	i.destroy = [](void *p) { delete (Pedal *)p; };
	i.update = PedalSet;
	i.filter_audio = PedalAudio;
	obs_register_source(&i);
}
SndOpt *SndOf(int e)
{
	if (e == -1 || e == -2) return &cfg.so[-1 - e];
	Item *t = ItemOf(e);
	return t && ItSound(t->type) ? &t->so : nullptr;
}
static obs_source_t *SndSrc(int e);
void SndApply(int e)
{
	SndOpt *o = SndOf(e);
	obs_source_t *s = o ? SndSrc(e) : nullptr;
	if (!s) return;
	obs_source_set_sync_offset(s, (int64_t)o->late * 1000000);
	obs_source_set_balance_value(s, o->pan / 100.f);
	// O som do PC já sai no fone; ouvir de novo daria eco.
	obs_source_set_monitoring_enabled(s, o->hear && e != -2 && !_wgetenv(L"FYW_DADOS")); // teste não toca no fone de ninguém
	obs_source_t *f = obs_source_get_filter_by_name(s, "Entrada do som");
	obs_data_t *d = obs_data_create();
	obs_data_set_int(d, "ch", o->ch);
	obs_data_set_int(d, "amp", o->amp);
	if (f) obs_source_update(f, d);
	else if (o->ch || o->amp) {
		f = obs_source_create_private("fyw_entrada", "Entrada do som", d);
		if (f) { obs_source_filter_add(s, f); obs_source_filter_set_order(s, f, OBS_ORDER_MOVE_BOTTOM); } // a primeira a agir
	}
	if (f) obs_source_release(f);
	obs_data_release(d);
	// O efeito de voz vem depois do Tirar ruído, para não estragar a limpeza.
	f = obs_source_get_filter_by_name(s, "Efeito de voz");
	d = obs_data_create();
	obs_data_set_int(d, "voz", o->voz);
	if (f) obs_source_update(f, d);
	else if (o->voz && (f = obs_source_create_private("fyw_entrada", "Efeito de voz", d))) obs_source_filter_add(s, f);
	if (f) obs_source_release(f);
	obs_data_release(d);
}
static std::wstring OptText(const SndOpt &o)
{
	std::wstring s;
	for (int v : {o.ch, o.late, o.pan, o.amp, o.kind, (int)o.hear, o.voz}) s += (s.empty() ? L"" : L",") + std::to_wstring(v);
	return s;
}
// Filtro que não muda a imagem: só conta os quadros da webcam, para saber se ela travou.
static const char *CountName(void *) { return "Contador"; }
static void *CountCreate(obs_data_t *, obs_source_t *s) { return s; }
static void CountDestroy(void *) {}
static obs_source_frame *CountFrame(void *, obs_source_frame *f)
{
	static uint64_t last;
	if (f && f->timestamp != last) {
		last = f->timestamp;
		camFrames++;
	}
	return f;
}
static void RegisterBig();
static void RegisterCounter()
{
	obs_source_info i{};
	i.id = "fyw_contador";
	i.type = OBS_SOURCE_TYPE_FILTER;
	i.output_flags = OBS_SOURCE_ASYNC_VIDEO;
	i.get_name = CountName;
	i.create = CountCreate;
	i.destroy = CountDestroy;
	i.filter_video = CountFrame;
	obs_register_source(&i);
}
// Aberta na primeira vez que você liga e mantida pronta: esconder e mostrar é na hora.
static bool camWarm, camClosed;
bool camRest;
static bool Resting()
{
	for (int i = 0; i < O_COUNT; i++) if (OutState(i)) return false;
	return camRest;
}
static void CamPower(bool on)
{
	calldata_t c = {0};
	calldata_set_bool(&c, "active", on);
	proc_handler_call(obs_source_get_proc_handler(cam), "activate", &c);
	calldata_free(&c);
	camClosed = !on;
}
// Os maiores tamanhos que a câmera entrega a 30 quadros: até 1080p no uso normal e até 4K na webcam melhorada. Fica anotado, porque perguntar demora.
static std::string CamSize(bool big)
{
	const std::string plain = "1280x720";
	if (!cam || strcmp(obs_source_get_unversioned_id(cam), "dshow_input")) return plain;
	const std::string dev = Pick(0, cfg.camId);
	const std::wstring id = W(dev.c_str());
	if (id.empty()) return plain;
#ifndef _WIN32
	return PxCamTamanho(dev, big);
#endif
	if (GS(L"app", L"webcam_30_de") != id) {
		obs_properties_t *ps = obs_source_properties(cam);
		obs_data_t *d = obs_data_create();
		obs_data_set_string(d, "video_device_id", dev.c_str());
		obs_data_set_int(d, "res_type", 1);
		obs_property_t *v = ps ? obs_properties_get(ps, "video_device_id") : nullptr, *r = nullptr;
		if (v) { obs_property_modified(v, d); r = obs_properties_get(ps, "resolution"); }
		std::string best[2], list;
		int top[2] = {};
		// Muita câmera anuncia tamanhos grandes que só dão 2 ou 5 quadros por segundo.
		auto smooth = [&](const std::string &t) {
			obs_data_set_string(d, "resolution", t.c_str());
			obs_data_set_int(d, "frame_interval", 333333);
			obs_property_modified(r, d);
			obs_property_t *q = obs_properties_get(ps, "frame_interval");
			for (size_t i = 0; q && i < obs_property_list_item_count(q); i++) if (llabs(obs_property_list_item_int(q, i) - 333333) < 700) return !obs_property_list_item_disabled(q, i);
			return false;
		};
		std::vector<std::string> all;
		const size_t n = r ? obs_property_list_item_count(r) : 0;
		for (size_t i = 0; i < n; i++) if (const char *t = obs_property_list_item_string(r, i)) all.push_back(t);
		for (auto &t : all) {
			int w = 0, h = 0;
			if (sscanf_s(t.c_str(), "%dx%d", &w, &h) != 2 || abs(w * 9 - h * 16) > h || h > 2160 || h < 480) continue;
			const bool ok = smooth(t);
			list += " " + t + (ok ? "" : "(lento)");
			for (int k = 0; ok && k < 2; k++) if (h <= (k ? 2160 : 1080) && h > top[k]) { top[k] = h; best[k] = t; }
		}
		obs_data_release(d);
		obs_properties_destroy(ps);
		blog(LOG_INFO, "Webcam: melhor %s, maior %s, de%s", best[0].c_str(), best[1].c_str(), list.c_str());
		if (best[0].empty()) best[0] = plain;
		if (best[1].empty()) best[1] = best[0];
		PS(L"app", L"webcam_tam0", W(best[0].c_str()));
		PS(L"app", L"webcam_tam1", W(best[1].c_str()));
		PS(L"app", L"webcam_30_de", id);
	}
	const std::string s = U8(GS(L"app", big ? L"webcam_tam1" : L"webcam_tam0"));
	return s.empty() ? plain : s;
}
static void CamUpdate(int back)
{
	if (!camWarm) return;
	obs_data_t *d = obs_data_create();
	obs_data_set_string(d, "video_device_id", Pick(0, cfg.camId).c_str());
	obs_data_set_int(d, "res_type", back > 1 ? 0 : 1);
	obs_data_set_string(d, "resolution", back ? "1280x720" : CamSize(cfg.cam4k).c_str());
	obs_data_set_int(d, "frame_interval", 333333); // 30 por segundo: toda câmera aguenta
#ifdef _WIN32
	camTried = false; // só no Windows a câmera avisa quando respondeu
#endif
	if (camClosed) {
		// Desligada: só anota o ajuste e liga. Atualizar e ligar abriria a câmera duas vezes seguidas.
		obs_data_t *q = obs_source_get_settings(cam);
		obs_data_apply(q, d);
		obs_data_release(q);
		CamPower(true);
	} else obs_source_update(cam, d);
	obs_data_release(d);
}
void ApplyCamera()
{
	if (!cam) return;
	camW = camH = camWait = 0;
	camFallback = camBack = camTries = 0;
	CamUpdate(0);
}
void CamBetter()
{
	cfg.cam4k = !cfg.cam4k;
	ApplyFilters();
	// Só reabre a câmera se o tamanho mudar: assim dá para comparar na hora.
	if (CamSize(true) != CamSize(false)) ApplyCamera();
}
bool CamHasImage() { return camW > 0; }

static unsigned pauseBg = 0x0E0F12, pauseFg = 0xFFFFFF;
// see: a tela segue rolando atrás do aviso, escurecida para dar leitura. A webcam some sempre.
static void PauseLook(bool see)
{
	auto abgr = [](unsigned c, unsigned a) {
		return (long long)(a << 24 | (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF));
	};
	if (back) {
		obs_data_t *d = obs_data_create();
		obs_data_set_int(d, "color", see ? abgr(0, (unsigned)min(255, max(0, cfg.pauseDark * 255 / 100))) : abgr(pauseBg, 0xFF));
		obs_data_set_int(d, "width", BW);
		obs_data_set_int(d, "height", BH);
		obs_source_update(back, d);
		obs_data_release(d);
	}
	if (text) {
		obs_data_t *d = obs_data_create();
		obs_data_set_string(d, "text", U8(pauseOver.empty() ? cfg.pauseText : pauseOver).c_str());
		obs_data_set_int(d, "color", abgr(see ? 0xFFFFFF : pauseFg, 0xFF));
		obs_source_update(text, d);
		obs_data_release(d);
	}
}

static bool chatHas;
static HWND ballWnd;
static void BallFrame(void *);
static void ThumbFrame(void *);
static float CutW(const float *c) { return 1 - c[0] - c[2]; }
static float CutH(const float *c) { return 1 - c[1] - c[3]; }
GuestCam guestCam[2];
// No duo, a webcam ganha um corte só dela enquanto divide a tela.
static float *CamCut(int k) { return guestCam[k].on && guestCam[k].crop ? guestCam[k].cut : cfg.camCut[k]; }
float *ElCut(int e, int k) { if (!e) return CamCut(k); Item *t = e >= 10 ? ItemOf(e) : nullptr; return t ? t->cut[k] : nullptr; }
float CamRaw() { return camW ? camW / (float)camH : 16 / 9.f; }
float CamAspect() { return Squareish(cfg.shape) ? 1 : cfg.shape == SHAPE_TALL ? min(TALL, CamRaw()) : CamRaw(); }
void CamRect(int k, float &x, float &y, float &w, float &h)
{
	const GuestCam q = guestCam[k].on ? guestCam[k] : GuestCam{true, cfg.camX[k], cfg.camY[k], cfg.camS[k]};
	float W = (float)CW_[k], H = (float)CH_[k], a = CamAspect() * CutW(CamCut(k)) / CutH(CamCut(k));
	h = min(min(H * q.s, H), W / a);
	w = h * a;
	x = min(W - w, max(0.f, W * q.x - w / 2));
	y = min(H - h, max(0.f, H * q.y - h / 2));
}
void CamPlace(int k, float x, float y, float h)
{
	float W = (float)CW_[k], H = (float)CH_[k], a = CamAspect() * CutW(CamCut(k)) / CutH(CamCut(k));
	h = min(min(h, H), W / a);
	h = max(h, H * .08f);
	float w = h * a;
	x = min(W - w, max(0.f, x));
	y = min(H - h, max(0.f, y));
	GuestCam &q = guestCam[k];
	(q.on ? q.s : cfg.camS[k]) = h / H;
	(q.on ? q.x : cfg.camX[k]) = (x + w / 2) / W;
	(q.on ? q.y : cfg.camY[k]) = (y + h / 2) / H;
	ApplyScene();
}
Item *ItemOf(int e)
{
	for (auto &t : cfg.items) if (t.id == e) return &t;
	return nullptr;
}
static const char *KIND[] = {"browser_source", "image_source", "ffmpeg_source", "text_gdiplus_v3", "window_capture", "monitor_capture", "dshow_input", "game_capture", "slideshow", "color_source",
			     "ffmpeg_source", "wasapi_input_capture", "wasapi_process_output_capture", "wasapi_output_capture", "", "fyw_musica", "text_gdiplus_v3", "fyw_arte"};
bool ItSound(int type) { return type == IT_WEB || type == IT_VIDEO || SndOnly(type); }
struct Vu { obs_volmeter_t *m = nullptr; std::atomic<float> db{-100}; };
static std::map<int, Vu> vus;
float ItemLevel(int e) { auto i = vus.find(e); return i == vus.end() ? -100 : i->second.db.load(); }
// A faixa 3 leva tudo menos a música: é a que a Twitch guarda no VOD e a que o YouTube recebe, quando a pessoa pede.
// Uma saída inteira do PC conta como música, porque a música pode estar no meio.
bool ItMusic(const Item &t)
{
	if (t.mus >= 0) return t.mus != 0;
	return t.type == IT_MUSIC || t.type == IT_OUT || (t.type == IT_APPSND && MusicApp(Low(t.data.substr(t.data.rfind(L':') + 1))));
}
static void ItemAudio()
{
	for (auto &t : cfg.items) {
		if (!ItSound(t.type) || !made.count(t.id)) continue;
		obs_source_t *s = made[t.id].src;
		obs_source_set_volume(s, t.vol * t.vol * t.vol);
		obs_source_set_audio_mixers(s, ItMusic(t) ? obs_source_get_audio_mixers(s) & ~4u : obs_source_get_audio_mixers(s) | 4u);
		const bool air = studio && !SndOnly(t.type) && made[t.id].it[0] && obs_sceneitem_visible(made[t.id].it[0]);
		obs_source_set_muted(s, (!t.on && !air) || (t.type == IT_MICX && paused && cfg.pauseMute) || !t.voice);
	}
}
static void FiltLoad(int t);
static void FiltSave();
static void FiltDrop(int t, bool forget);
std::string FiltFile();
// Um SVG aberto pelo navegador: a página diz qual é o arquivo, e dele sai a proporção. 0 para qualquer outra página.
static float SvgPage(const std::wstring &data)
{
	static std::map<std::wstring, float> all;
	if (data.compare(0, 8, L"file:///") || data.find(L"/imagens/") == std::wstring::npos) return 0;
	std::wstring page = data.substr(8, data.find(L'?') == std::wstring::npos ? std::wstring::npos : data.find(L'?') - 8);
	auto i = all.find(page);
	if (i != all.end()) return i->second;
	float r = 0;
	if (FILE *h = _wfopen(page.c_str(), L"rb")) {
		std::string s(8192, 0), f;
		s.resize(fread(&s[0], 1, s.size(), h));
		fclose(h);
		size_t a = s.find("src=\"file:///"), b = a == std::string::npos ? a : s.find('"', a + 13);
		if (b != std::string::npos) {
			for (size_t p = a + 13; p < b; p++) {
				int c;
				if (s[p] == '%' && p + 2 < b && sscanf(s.c_str() + p + 1, "%2x", &c) == 1) { f += (char)c; p += 2; } else f += s[p];
			}
			r = SvgRatio(W(f));
		}
	}
	return all[page] = r;
}
// Antes o SVG ficava dentro de uma caixa 16:9; agora a caixa tem o formato dele. Encaixa no mesmo lugar da tela.
static bool SvgFit(Item &t)
{
	float r = t.type == IT_WEB && t.data.find(L'?') == std::wstring::npos ? SvgPage(t.data) : 0;
	if (r <= 0) return false;
	for (int k = 0; k < 2; k++) {
		float W = (float)CW_[k], H = (float)CH_[k], h = min(H * t.s[k], W * 9 / 16), w = h * 16 / 9;
		float x = min(W - w, max(0.f, W * t.x[k])), y = min(H - h, max(0.f, H * t.y[k])), nw = min(w, h * r), nh = nw / r;
		t.x[k] = (x + (w - nw) / 2) / W;
		t.y[k] = (y + (h - nh) / 2) / H;
		t.s[k] = max(.02f, nh / H);
	}
	t.data += L"?v=2";
	return true;
}
// O desenho é refeito com o dobro dos pontos que ocupa na tela: nunca estica, por maior que fique.
static void SvgNeed(const Item &t, float r, int &w, int &h)
{
	float need = 64;
	for (int k = 0; k < 2; k++) need = max(need, 2 * min(CH_[k] * t.s[k], CW_[k] / r));
	need = min(need, min(2160.f, 3840 / r));
	h = max(8, (int)lroundf(need));
	w = max(8, (int)lroundf(h * r));
}
static int SvgSide(const Item &t)
{
	float r = SvgRatio(t.data), side = 0;
	if (r <= 0) return 2160;
	for (int k = 0; k < 2; k++) { float h = min(CH_[k] * t.s[k], CW_[k] / r); side = max(side, 2 * max(h, h * r)); }
	return side <= 512 ? 512 : side <= 1080 ? 1080 : side <= 2160 ? 2160 : 3840;
}
static bool IsSvg(const std::wstring &f) { return f.size() > 4 && !_wcsicmp(f.c_str() + f.size() - 4, L".svg"); }
// Mudou de tamanho e parou de mexer: desenha de novo.
static void SvgTick()
{
	static std::map<int, std::pair<long long, long long>> was; // pedido na última olhada, em uso
	for (auto &t : cfg.items) {
		float r = t.type == IT_WEB ? SvgPage(t.data) : 0;
		if (!made.count(t.id) || (r <= 0 && !(t.type == IT_IMAGE && IsSvg(t.data)))) continue;
		int w = 0, h;
		if (r > 0) SvgNeed(t, r, w, h); else h = SvgSide(t);
		long long want = (long long)w << 32 | h;
		auto &q = was[t.id];
		if (!q.second) q = {want, r > 0 ? (long long)obs_source_get_width(made[t.id].src) << 32 | obs_source_get_height(made[t.id].src) : want};
		if (want == q.first && want != q.second) {
			obs_data_t *d = ItemData(t);
			obs_source_update(made[t.id].src, d);
			obs_data_release(d);
			q.second = want;
		}
		q.first = want;
	}
}
static obs_data_t *ItemData(const Item &t)
{
	obs_data_t *d = obs_data_create();
	std::string v = U8(t.data);
	if (t.type == IT_WEB) {
		obs_data_set_string(d, "url", v.c_str());
		int w = 1280, h = 720;
		if (float r = SvgPage(t.data); r > 0) SvgNeed(t, r, w, h);
		obs_data_set_int(d, "width", w);
		obs_data_set_int(d, "height", h);
		obs_data_set_bool(d, "reroute_audio", true); // o som da página vai para a live
	} else if (t.type == IT_IMAGE) {
		obs_data_set_string(d, "file", U8(ImageFile(t.data, dataDir, IsSvg(t.data) ? SvgSide(t) : 2160)).c_str());
	} else if (t.type == IT_PLUG) {
		// Os ajustes de cada fonte de plugin moram junto com os filtros.
		obs_data_t *all = obs_data_create_from_json_file_safe(FiltFile().c_str(), "bak"), *set = all ? obs_data_get_obj(all, ("fonte" + std::to_string(t.id)).c_str()) : nullptr;
		if (set) { obs_data_apply(d, set); obs_data_release(set); }
		if (all) obs_data_release(all);
	} else if (t.type == IT_VIDEO || t.type == IT_MUSIC) {
		obs_data_set_bool(d, "is_local_file", true);
		obs_data_set_string(d, "local_file", v.c_str());
		obs_data_set_bool(d, "looping", true);
		obs_data_set_bool(d, "restart_on_activate", false);
		obs_data_set_bool(d, "hw_decode", true);
	} else if (t.type == IT_TEXT || t.type == IT_FOLLOW) {
		obs_data_t *f = obs_data_create();
		obs_data_set_string(f, "face", "Segoe UI Semibold");
		obs_data_set_int(f, "size", 120);
		obs_data_set_obj(d, "font", f);
		obs_data_release(f);
		obs_data_set_string(d, "text", v.c_str());
		obs_data_set_bool(d, "outline", true);
		obs_data_set_int(d, "outline_size", 6);
		obs_data_set_int(d, "outline_color", 0);
	} else if (t.type == IT_WIN) {
		obs_data_set_string(d, "window", v.c_str());
		obs_data_set_int(d, "method", 2);
		obs_data_set_bool(d, "client_area", true);
	} else if (t.type == IT_GAME) {
		obs_data_set_string(d, "capture_mode", "any_fullscreen");
	} else if (t.type == IT_NOW) {
		const std::wstring from = MusicFrom(t.data);
		obs_data_set_int(d, "from", from == L"spotify" ? 1 : from == L"any" ? 2 : 0);
		obs_data_set_int(d, "style", MusicStyle(t.data));
	} else if (t.type == IT_ART) {
		obs_data_set_string(d, "dado", v.c_str());
	} else if (t.type == IT_COLOR) {
		unsigned c = (unsigned)strtoul(v.c_str(), nullptr, 10);
		obs_data_set_int(d, "color", 0xFF000000LL | c);
		obs_data_set_int(d, "width", 1280);
		obs_data_set_int(d, "height", 720);
	} else if (t.type == IT_SLIDES) {
		// A pasta inteira vira a apresentação.
		obs_data_array_t *a = obs_data_array_create();
		obs_data_t *f = obs_data_create();
		obs_data_set_string(f, "value", v.c_str());
		obs_data_array_push_back(a, f);
		obs_data_set_array(d, "files", a);
		obs_data_release(f);
		obs_data_array_release(a);
		obs_data_set_int(d, "slide_time", 6000);
	} else if (t.type == IT_MICX || t.type == IT_OUT) {
		obs_data_set_string(d, "device_id", v.c_str());
	} else if (t.type == IT_APPSND) {
		obs_data_set_string(d, "window", v.c_str());
		obs_data_set_int(d, "priority", 2); // acha pelo programa, mesmo se o título mudar
	} else if (t.type == IT_MON) {
		obs_data_set_string(d, "monitor_id", v.c_str());
		MonHow(d);
	} else {
		obs_data_set_string(d, "video_device_id", v.c_str());
	}
	return d;
}
static void ItemMake(const Item &t)
{
	if (made.count(t.id)) return;
	if (t.type == IT_WEB) LoadWeb(true);
	obs_data_t *d = ItemData(t);
	Live l{};
	std::string pk = t.type == IT_PLUG ? U8(t.data) : KIND[t.type];
	const char *kind = obs_get_latest_input_type_id(pk.c_str());
	if (t.type == IT_WEB && !webOn) { obs_data_release(d); return; }
	if (t.type == IT_PLUG && !kind) { obs_data_release(d); return; } // o plugin saiu do PC
	l.src = obs_source_create(kind ? kind : pk.c_str(), (U8(t.name) + " " + std::to_string(t.id)).c_str(), d, nullptr);
	obs_data_release(d);
	if (!l.src) return;
	if (t.type == IT_MON) CursorOn(l.src);
	for (int k = 0; k < 4; k++) {
		l.it[k] = obs_scene_add(sets[k].sc, l.src);
		if (!l.it[k]) continue;
		obs_sceneitem_set_scale_filter(l.it[k], t.type == IT_ART ? OBS_SCALE_DISABLE : OBS_SCALE_LANCZOS); // o overlay já se desenha no tamanho certo
		if (studio && k < 2 && !SndOnly(t.type)) obs_sceneitem_set_visible(l.it[k], false); // só entra na live com a transição
	}
	if (ItSound(t.type)) {
		// A música toca também no seu fone; o OBS cuida de não repetir o som do PC na live.
		Vu &u = vus[t.id];
		u.m = obs_volmeter_create(OBS_FADER_CUBIC);
		obs_volmeter_add_callback(u.m, [](void *p, const float *, const float *peak, const float *) { ((Vu *)p)->db = MaxDb(peak); }, &u);
		obs_volmeter_attach_source(u.m, l.src);
	}
	{
		std::lock_guard<std::recursive_mutex> g(itemsMx);
		made[t.id] = l;
	}
	FiltLoad(t.id);
	if (ItSound(t.type)) SndApply(t.id);
}
static void VuDrop(int e)
{
	auto i = vus.find(e);
	if (i == vus.end()) return;
	obs_volmeter_destroy(i->second.m);
	vus.erase(i);
}
bool itemAway;
int ItemAdd(int type, const std::wstring &name, const std::wstring &data)
{
	if (cfg.items.size() >= 24) return -1;
	Item t;
	t.type = type;
	t.name = name;
	t.data = data;
	for (t.id = 10; ItemOf(t.id); t.id++) {}
	if (type == IT_TEXT || type == IT_FOLLOW) { t.s[0] = .1f; t.s[1] = .06f; }
	if (itemAway) { t.on = false; t.out = true; }
	t.so.hear = type == IT_MUSIC || type == IT_VIDEO || IsGuest(t);
	// Na versão deitada, embaixo à esquerda; na em pé, em cima e no meio.
	if (type == IT_NOW) { t.s[0] = .13f; t.s[1] = .1f; t.x[0] = .025f; t.y[0] = .83f; t.x[1] = .096f; t.y[1] = .07f; }
	{
		std::lock_guard<std::recursive_mutex> g(itemsMx);
		cfg.items.push_back(t);
		cfg.z.push_back(t.id);
	}
	FadeWatch();
	ItemMake(t);
	if (!made.count(t.id)) { ItemRemove(t.id); return -1; }
	ApplyScene();
	return t.id;
}
void ItemSet(int e, const std::wstring &data)
{
	Item *t = ItemOf(e);
	if (!t || !made.count(e)) return;
	t->data = data;
	obs_data_t *d = ItemData(*t);
	obs_source_update(made[e].src, d);
	obs_data_release(d);
	ApplyScene();
}
void ItemReload(int e)
{
	if (!made.count(e)) return;
	obs_properties_t *p = obs_source_properties(made[e].src);
	if (obs_property_t *b = p ? obs_properties_get(p, "refreshnocache") : nullptr) obs_property_button_clicked(b, made[e].src);
	obs_properties_destroy(p);
}
static bool fxDirty;
void ItemRemove(int e)
{
	Live l{};
	VuDrop(e);
	FiltDrop(e, true);
	fxDirty = true;
	{
		std::lock_guard<std::recursive_mutex> g(itemsMx);
		if (selEl == e) selEl = 0;
		for (size_t i = 0; i < cfg.items.size(); i++) if (cfg.items[i].id == e) { cfg.items.erase(cfg.items.begin() + i); break; }
		for (size_t i = 0; i < cfg.z.size(); i++) if (cfg.z[i] == e) { cfg.z.erase(cfg.z.begin() + i); break; }
		if (made.count(e)) { l = made[e]; made.erase(e); }
		GrpLeave(e);
	}
	for (auto *i : l.it) if (i) obs_sceneitem_remove(i);
	if (l.src) { obs_source_remove(l.src); obs_source_release(l.src); }
	ApplyScene();
}
static obs_source_t *ElSrc(int e)
{
	if (e >= 10) { auto i = made.find(e); return i == made.end() ? nullptr : i->second.src; }
	return e == 1 ? titleS : e == 2 ? clockS : chatS;
}
bool ElShown(int e)
{
	if (e >= 10) if (Item *q = ItemOf(e)) if (SndOnly(q->type)) return true; // som não some na pausa
	if (Resting2() && !cfg.inPause) return false; // na pausa, só o que a cena Intervalo mostra
	if (e >= 10 && Resting2()) if (Item *q = ItemOf(e)) if (IsGuest(*q)) return false; // no Intervalo os convidados ficam nos bastidores
	if (e >= 10) {
		Item *t = ItemOf(e);
		if (t && t->type == IT_ART && t->data.compare(0, 4, L"k=0|") == 0 && !ElShown(0)) return false; // sem webcam, sem moldura
		if (t && t->type == IT_ART && t->data.compare(0, 4, L"k=6|") == 0 && (!cfg.screenOn || cfg.scene == 1)) return false; // sem tela, sem a moldura dela
		return t && (t->on || SndOnly(t->type));
	}
	return e == 0 ? cfg.camOn && cfg.scene == 0 : e == 1 ? cfg.showTitle && !cfg.title.empty() : e == 2 ? cfg.showClock : cfg.showChat && chatHas;
}
bool ElSeen(int e)
{
	if (!ElShown(e)) return false;
	const Item *t = e >= 10 ? ItemOf(e) : nullptr;
	return !t || t->type != IT_NOW || MusicSeen(t->data);
}
bool ElStuck(int e)
{
	const Item *t = e >= 10 ? ItemOf(e) : nullptr;
	return t && t->type == IT_ART && ArteCola(t->data);
}
bool ElRect(int e, int k, float &x, float &y, float &w, float &h)
{
	if (ElStuck(e)) {
		const wchar_t kind = ItemOf(e)->data[2];
		if (kind == L'4' || kind == L'5') { x = y = 0; w = (float)CW_[k]; h = (float)CH_[k]; return true; }
		if (kind == L'6' ? (k && SplitOn()) || !ShotFull(k, x, y, w, h) : !ElRect(0, k, x, y, w, h)) return false;
		if (w < 2 || h < 2) return false;
		const float m = min(w, h) * ArteFolga();
		x -= m; y -= m; w += m * 2; h += m * 2;
		return true;
	}
	if (!e) { if (k && SplitOn()) return false; CamRect(k, x, y, w, h); return true; }
	obs_source_t *o = ElSrc(e);
	float sw = o ? (float)obs_source_get_width(o) : 0, sh = o ? (float)obs_source_get_height(o) : 0, W = (float)CW_[k], H = (float)CH_[k];
	if (sw < 1 || sh < 1) return false;
	Item *t = e >= 10 ? ItemOf(e) : nullptr;
	if (e >= 10 && !t) return false;
	if (t) { sw *= CutW(t->cut[k]); sh *= CutH(t->cut[k]); }
	h = min(min(H, H * (t ? t->s[k] : cfg.elS[e - 1][k])), W * sh / sw);
	w = h * sw / sh;
	x = min(W - w, max(0.f, W * (t ? t->x[k] : cfg.elX[e - 1][k])));
	y = min(H - h, max(0.f, H * (t ? t->y[k] : cfg.elY[e - 1][k])));
	return true;
}
int GrpOf(int e)
{
	for (auto &q : cfg.grp) if (q.first == e) return q.second;
	return 0;
}
// Grupo sem nome precisa de duas peças; pasta com nome fica até vazia. Os números são sempre 1, 2, 3.
static void GrpTidy()
{
	std::lock_guard<std::recursive_mutex> k(itemsMx); // a prévia lê os grupos enquanto desenha: quem muda um grupo segura esta trava
	auto &v = cfg.grp;
	v.erase(std::remove_if(v.begin(), v.end(), [](const std::pair<int, int> &q) { return q.second < 1 || q.second > 30 || (q.first >= 10 ? !ItemOf(q.first) : q.first < 0 || q.first > 3); }), v.end());
	auto &nm = cfg.grpName;
	std::vector<int> to(31);
	std::vector<std::wstring> nn(1);
	int n = 0, shut = 0;
	for (int g = 1; g <= 30; g++) {
		const bool named = g < (int)nm.size() && !nm[g].empty();
		if (!named && std::count_if(v.begin(), v.end(), [g](const std::pair<int, int> &q) { return q.second == g; }) < 2) continue;
		to[g] = ++n;
		nn.push_back(named ? nm[g] : L"");
		if (cfg.grpShut >> g & 1) shut |= 1 << n;
	}
	v.erase(std::remove_if(v.begin(), v.end(), [&](const std::pair<int, int> &q) { return !to[q.second]; }), v.end());
	for (auto &q : v) q.second = to[q.second];
	nm = nn;
	cfg.grpShut = shut;
	// As peças de um grupo ficam juntas na pilha, no lugar da que está mais na frente.
	for (int g = 1; g <= n; g++) {
		std::vector<int> in, out;
		int below = 0; // quantas de fora ficam atrás da mais alta
		for (int e : cfg.z) if (GrpOf(e) == g) { in.push_back(e); below = (int)out.size(); } else out.push_back(e);
		out.insert(out.begin() + below, in.begin(), in.end());
		cfg.z = out;
	}
}
void GrpUndo(int g)
{
	std::lock_guard<std::recursive_mutex> k(itemsMx);
	auto &v = cfg.grp;
	v.erase(std::remove_if(v.begin(), v.end(), [g](const std::pair<int, int> &q) { return q.second == g; }), v.end());
	if (g < (int)cfg.grpName.size()) cfg.grpName[g].clear();
	GrpTidy();
}
void GrpLeave(int e)
{
	std::lock_guard<std::recursive_mutex> k(itemsMx);
	auto &v = cfg.grp;
	v.erase(std::remove_if(v.begin(), v.end(), [e](const std::pair<int, int> &q) { return q.first == e; }), v.end());
	GrpTidy();
}
static int GrpTop() { int g = max(0, (int)cfg.grpName.size() - 1); for (auto &q : cfg.grp) g = max(g, q.second); return g; }
int GrpNew(const std::wstring &name)
{
	const int g = GrpTop() + 1;
	if (g > 20) return 0;
	cfg.grpName.resize(g + 1);
	cfg.grpName[g] = name;
	return g;
}
int GrpInto(int e, int g)
{
	std::lock_guard<std::recursive_mutex> k(itemsMx);
	auto &v = cfg.grp;
	v.erase(std::remove_if(v.begin(), v.end(), [e](const std::pair<int, int> &q) { return q.first == e; }), v.end());
	v.push_back({e, g});
	GrpTidy();
	return GrpOf(e);
}
void OrdSet(const std::vector<int> &front, int e, int g)
{
	std::lock_guard<std::recursive_mutex> k(itemsMx);
	cfg.z.assign(front.rbegin(), front.rend());
	if (g >= 0) {
		auto &v = cfg.grp;
		v.erase(std::remove_if(v.begin(), v.end(), [e](const std::pair<int, int> &q) { return q.first == e; }), v.end());
		if (g) v.push_back({e, g});
	}
	GrpTidy();
}
std::wstring LayNow()
{
	std::wstring s;
	for (int e : cfg.z) s += std::to_wstring(e) + L",";
	s += L"|";
	for (auto &q : cfg.grp) s += std::to_wstring(q.first) + L":" + std::to_wstring(q.second) + L",";
	return s + L"|" + std::to_wstring(cfg.grpShut) + L"|" + std::to_wstring(cfg.baseOff) + L"|" + NamesNow();
}
static std::vector<std::wstring> LayCut(const std::wstring &s)
{
	std::vector<std::wstring> f(1);
	for (wchar_t c : s) if (c == L'|') f.emplace_back(); else f.back() += c;
	return f;
}
int LayOff(const std::wstring &s) { const auto f = LayCut(s); return f.size() < 5 ? 0 : _wtoi(f[3].c_str()); }
std::wstring LayFull(const std::wstring &s)
{
	auto f = LayCut(s);
	if (f.size() < 5) return s;
	f[3] = L"0";
	std::wstring o;
	for (size_t i = 0; i < f.size(); i++) o += (i ? L"|" : L"") + f[i];
	return o;
}
// Cena guardada antes das pastas não tem isto: fica com a ordem e os grupos de agora.
void LayRead(const std::wstring &s)
{
	const auto f = LayCut(s);
	std::lock_guard<std::recursive_mutex> k(itemsMx);
	cfg.baseOff = 0;
	if (f.size() < 5) return;
	std::vector<int> z;
	auto put = [&](int e) { if ((e >= 0 && e < 4 || e >= 10 && ItemOf(e)) && std::find(z.begin(), z.end(), e) == z.end()) z.push_back(e); };
	for (const wchar_t *p = f[0].c_str(); *p;) { wchar_t *e; const long q = wcstol(p, &e, 10); if (e == p) break; put((int)q); p = *e ? e + 1 : e; }
	for (int e : cfg.z) put(e);
	cfg.z = z;
	cfg.grp.clear();
	int a, b, n;
	for (const wchar_t *p = f[1].c_str(); swscanf_s(p, L"%d:%d,%n", &a, &b, &n) == 2; p += n) if (!GrpOf(a)) cfg.grp.push_back({a, b});
	cfg.grpShut = _wtoi(f[2].c_str());
	cfg.baseOff = _wtoi(f[3].c_str());
	NamesRead(f[4]);
	GrpTidy();
}
void GrpJoin(int e, int with)
{
	std::lock_guard<std::recursive_mutex> k(itemsMx);
	int g = GrpOf(with);
	if (!g) { g = GrpTop() + 1; if (g > 30) return; cfg.grp.push_back({with, g}); }
	auto &v = cfg.grp;
	v.erase(std::remove_if(v.begin(), v.end(), [e](const std::pair<int, int> &q) { return q.first == e; }), v.end());
	v.push_back({e, g});
	GrpTidy();
}
void ElOrder(int e, int to)
{
	{
		std::lock_guard<std::recursive_mutex> g(itemsMx);
		auto &z = cfg.z;
		auto is = [](int q, int k) { return k < 0 ? GrpOf(q) == -k : q == k; };
		std::vector<int> go, out;
		int a = -1, b = -1;
		for (int i = 0; i < (int)z.size(); i++) {
			if (is(z[i], e)) { if (a < 0) a = i; go.push_back(z[i]); }
			else { if (b < 0 && is(z[i], to)) b = i; out.push_back(z[i]); }
		}
		if (a < 0 || b < 0) return;
		int at = 0;
		for (int i = 0; i < (int)out.size(); i++) if (is(out[i], to)) { at = a < b ? i + 1 : i; if (a > b) break; }
		out.insert(out.begin() + at, go.begin(), go.end());
		z = out;
	}
	ApplyScene();
}
static bool holdScene; // várias mudanças, uma arrumação só
static void ManyPlace(const std::vector<int> &all, int e, int k, float x, float y, float h)
{
	float x0, y0, w0, h0;
	if (all.size() < 2 || !ElRect(e, k, x0, y0, w0, h0)) { ElPlaceOne(e, k, x, y, h); return; }
	struct P { int e; float x, y, w, h; };
	std::vector<P> v;
	const float W = (float)CW_[k], H = (float)CH_[k];
	float l = W, t = H, r = 0, b = 0;
	for (int q : all) {
		P p{q};
		if (ElStuck(q)) continue; // a moldura vai junto sozinha, e passa da borda: contando com ela, a webcam travava
		if (!ElRect(p.e, k, p.x, p.y, p.w, p.h)) continue;
		v.push_back(p);
		l = min(l, p.x); t = min(t, p.y); r = max(r, p.x + p.w); b = max(b, p.y + p.h);
	}
	// O grupo para quando qualquer peça encosta na borda: assim ninguém sai do lugar em relação aos outros.
	float f = h / h0;
	if (fabsf(f - 1) < 1e-4f) {
		f = 1;
		x = x0 + min(W - r, max(-l, x - x0));
		y = y0 + min(H - b, max(-t, y - y0));
	} else {
		auto ok = [&](float m) {
			const float X = x0 + (x - x0) * m, Y = y0 + (y - y0) * m, F = 1 + (f - 1) * m;
			if (X + (l - x0) * F < -.5f || Y + (t - y0) * F < -.5f || X + (r - x0) * F > W + .5f || Y + (b - y0) * F > H + .5f) return false;
			for (auto &p : v) if (F < 1 && p.h * F < H * (p.e ? .02f : .08f)) return false;
			return true;
		};
		float m = 1;
		if (!ok(1)) { float a = 0, c = 1; for (int i = 0; i < 14; i++) (ok((a + c) / 2) ? a : c) = (a + c) / 2; m = a; }
		x = x0 + (x - x0) * m; y = y0 + (y - y0) * m; f = 1 + (f - 1) * m;
	}
	holdScene = true;
	for (auto &p : v) ElPlaceOne(p.e, k, x + (p.x - x0) * f, y + (p.y - y0) * f, p.h * f);
	holdScene = false;
	ApplyScene();
}
void ElGrow(int e, int k, float f)
{
	struct P { int e; float x, y, w, h; };
	std::vector<P> v;
	P me{e};
	if (!ElRect(e, k, me.x, me.y, me.w, me.h)) return;
	const int g = GrpOf(e);
	const float W = (float)CW_[k], H = (float)CH_[k];
	float l = me.x, t = me.y, r = me.x + me.w, b = me.y + me.h, low = 0;
	auto put = [&](P p) { v.push_back(p); l = min(l, p.x); t = min(t, p.y); r = max(r, p.x + p.w); b = max(b, p.y + p.h); low = max(low, H * (p.e ? .02f : .08f) / max(1.f, p.h)); };
	put(me);
	if (g) for (auto &q : cfg.grp) if (P p{q.first}; q.second == g && q.first != e && !ElStuck(q.first) && ElRect(p.e, k, p.x, p.y, p.w, p.h)) put(p);
	f = min(f, min(W / max(1.f, r - l), H / max(1.f, b - t)));
	if (f < 1) f = min(1.f, max(f, low));
	// Cresce do meio dela; o que passaria da borda volta para dentro.
	const float cx = me.x + me.w / 2, cy = me.y + me.h / 2, L = cx + (l - cx) * f, R = cx + (r - cx) * f, T = cy + (t - cy) * f, B = cy + (b - cy) * f;
	const float dx = L < 0 ? -L : R > W ? W - R : 0, dy = T < 0 ? -T : B > H ? H - B : 0;
	holdScene = true;
	for (auto &p : v) ElPlaceOne(p.e, k, cx + (p.x - cx) * f + dx, cy + (p.y - cy) * f + dy, p.h * f);
	holdScene = false;
	ApplyScene();
}
void ElPlace(int e, int k, float x, float y, float h)
{
	const int g = GrpOf(e);
	std::vector<int> v;
	if (g) for (auto &q : cfg.grp) if (q.second == g) v.push_back(q.first);
	ManyPlace(v, e, k, x, y, h);
}
// Leva a peça para uma das nove posições. Num grupo, o conjunto que aparece vai inteiro: quem está escondido não segura ninguém.
bool ElSpot(int e, int k, int c)
{
	const float W = (float)CW_[k], H = (float)CH_[k], edge = 40;
	const int cx = c % 3 - 1, cy = c / 3 - 1; // -1 esquerda ou em cima, 0 meio, 1 direita ou embaixo
	if (!e && cfg.scene == 1 && !guestCam[0].on) { // cena só com a webcam: quem manda é o enquadramento dela
		obs_source_t *s = Ed(k).cam ? obs_sceneitem_get_source(Ed(k).cam) : nullptr;
		const float w = s ? (float)obs_source_get_width(s) : 0, h = s ? (float)obs_source_get_height(s) : 0;
		if (w < 1 || h < 1) return true;
		const float q = (k ? max(W / w, H / h) : min(W / w, H / h)) * cfg.wcZ[k] / 100, dx = (W - w * q) / 2, dy = (H - h * q) / 2;
		if (fabsf(dx) < 2 && fabsf(dy) < 2) return false;
		auto to = [&](float room, int side, float all) { return side * (room > edge * 2 ? room - edge : room) / all; };
		cfg.wcX[k] = to(dx, cx, W);
		cfg.wcY[k] = to(dy, cy, H);
		ApplyScene();
		return true;
	}
	struct P { int e; float x, y, w, h; };
	std::vector<P> v;
	P me{e};
	if (!ElRect(e, k, me.x, me.y, me.w, me.h)) return true;
	v.push_back(me);
	float l = me.x, t = me.y, r = me.x + me.w, b = me.y + me.h;
	if (const int g = GrpOf(e)) for (auto &q : cfg.grp) if (P p{q.first}; q.second == g && q.first != e && !ElStuck(q.first) && ElRect(p.e, k, p.x, p.y, p.w, p.h)) {
		v.push_back(p);
		const Item *i = p.e >= 10 ? ItemOf(p.e) : nullptr;
		if (!ElSeen(p.e) || (i && SndOnly(i->type))) continue;
		l = min(l, p.x); t = min(t, p.y); r = max(r, p.x + p.w); b = max(b, p.y + p.h);
	}
	auto to = [&](float room, int side) { const float m = min(edge, room / 2); return side < 0 ? m : side ? room - m : room / 2; };
	if (r - l > W - 2 || b - t > H - 2) { v = {me}; l = me.x; t = me.y; r = l + me.w; b = t + me.h; } // o grupo já toma a tela: anda só a escolhida
	const float dx = to(max(0.f, W - (r - l)), cx) - l, dy = to(max(0.f, H - (b - t)), cy) - t;
	holdScene = true;
	for (auto &p : v) ElPlaceOne(p.e, k, p.x + dx, p.y + dy, p.h);
	holdScene = false;
	ApplyScene();
	return true;
}
// O que anda com a webcam: o grupo dela e, mesmo sem grupo, a moldura ou o enfeite que está em cima dela.
// all: também o que é do grupo mas está longe; esse anda junto, só não aparece na janelinha.
static std::vector<int> CamWith(int k, bool all)
{
	const int g = GrpOf(0);
	struct Q { int e; float x, y, w, h; bool in; };
	std::vector<Q> v;
	float L, T, W, H;
	CamRect(k, L, T, W, H);
	const float area = W * H;
	for (int e : cfg.z) {
		Q q{e, L, T, W, H, !e};
		Item *t = e >= 10 ? ItemOf(e) : nullptr;
		if (e && ((t && SndOnly(t->type)) || !ElSeen(e) || !ElRect(e, k, q.x, q.y, q.w, q.h) || (GrpOf(e) != g && (GrpOf(e) || e < 10)) || (!g && e < 10))) continue;
		v.push_back(q);
	}
	float R = L + W, B = T + H;
	// Primeiro a moldura; depois o que encosta nela, como um nome ou um enfeite.
	for (bool more = true; more;) {
		more = false;
		for (Q &q : v) {
			if (q.in) continue;
			const float both = max(0.f, min(q.x + q.w, R) - max(q.x, L)) * max(0.f, min(q.y + q.h, B) - max(q.y, T)), a = q.w * q.h;
			const bool mine = g && GrpOf(q.e) == g;
			if (a > area * 5 || !(mine ? both > 0 : both >= a * .5f || both >= area * .6f)) continue;
			q.in = more = true;
			L = min(L, q.x); T = min(T, q.y); R = max(R, q.x + q.w); B = max(B, q.y + q.h);
		}
	}
	std::vector<int> out;
	for (Q &q : v) if (q.in || (all && g && GrpOf(q.e) == g)) out.push_back(q.e);
	return out;
}
void BallPlace(int k, float x, float y, float h) { ManyPlace(CamWith(k, true), 0, k, x, y, h); }
void ElPlaceOne(int e, int k, float x, float y, float h)
{
	if (!e) { if (!(k && SplitOn())) CamPlace(k, x, y, h); return; }
	float a, b, w0, h0, W = (float)CW_[k], H = (float)CH_[k];
	if (ElStuck(e) || !ElRect(e, k, a, b, w0, h0)) return;
	h = max(H * .02f, min(min(h, H), W * h0 / w0));
	float w = h * w0 / h0;
	Item *t = e >= 10 ? ItemOf(e) : nullptr;
	(t ? t->s[k] : cfg.elS[e - 1][k]) = h / H;
	(t ? t->x[k] : cfg.elX[e - 1][k]) = min(W - w, max(0.f, x)) / W;
	(t ? t->y[k] : cfg.elY[e - 1][k]) = min(H - h, max(0.f, y)) / H;
	ApplyScene();
}
// Onde uma peça pode encostar: bordas e meio da tela, das outras peças e da imagem capturada.
void SnapLines(int e, int k, std::vector<SnapLine> &X, std::vector<SnapLine> &Y)
{
	std::lock_guard<std::recursive_mutex> g(itemsMx);
	float W = (float)CW_[k], H = (float)CH_[k];
	X = {{0, false}, {W / 2, true}, {W, false}, {40, false}, {W - 40, false}};
	Y = {{0, false}, {H / 2, true}, {H, false}, {40, false}, {H - 40, false}};
	auto put = [&](float x, float y, float w, float h) {
		for (float v : {x, x + w}) if (v > 1 && v < W - 1) X.push_back({v, false, true});
		for (float v : {y, y + h}) if (v > 1 && v < H - 1) Y.push_back({v, false, true});
		X.push_back({x + w / 2, true});
		Y.push_back({y + h / 2, true});
	};
	float x, y, w, h;
	const int mine = GrpOf(e);
	for (int o : cfg.z) if (o != e && !ElStuck(o) && !(mine && GrpOf(o) == mine) && ElSeen(o) && ElRect(o, k, x, y, w, h)) put(x, y, w, h);
	if (k && SplitOn()) { const float c = roundf(H * cfg.vCut / 100); put(0, StandNow() == 1 ? 0 : H - c, W, c); } // a webcam da versão em pé dividida
	Set &z = Ed(k);
	for (obs_sceneitem_t *it : {z.screen[0], z.win[0], z.screen[1], z.win[1]}) {
		if (!it || !obs_sceneitem_visible(it)) continue;
		obs_source_t *s = obs_sceneitem_get_source(it);
		obs_sceneitem_crop c;
		obs_sceneitem_get_crop(it, &c);
		matrix4 m;
		obs_sceneitem_get_draw_transform(it, &m);
		w = ((float)obs_source_get_width(s) - c.left - c.right) * m.x.x;
		h = ((float)obs_source_get_height(s) - c.top - c.bottom) * m.y.y;
		if (w > 1 && h > 1) put(m.t.x, m.t.y, w, h);
	}
}
int MusicWide(int e) { obs_source_t *s = ElSrc(e); return s ? (int)obs_source_get_width(s) : 0; }
// O nome da música mudou de tamanho: a ponta que estava encostada em alguma coisa continua encostada. was: a largura de antes.
bool MusicStay(int e, float was)
{
	Item *t = ItemOf(e);
	const float now = (float)MusicWide(e);
	if (!t || now < 1 || was < 1) return false;
	for (int k = 0; k < 2; k++) {
		float x, y, w, h;
		if (CutW(t->cut[k]) < .999f || !ElRect(e, k, x, y, w, h)) continue;
		const float W = (float)CW_[k], w0 = min(W, w * was / now), x0 = min(W - w0, max(0.f, W * t->x[k]));
		std::vector<SnapLine> X, Y;
		SnapLines(e, k, X, Y);
		auto on = [&](float v, bool mid) { for (auto &q : X) if (q.mid == mid && fabsf(q.at - v) < 4) return true; return false; };
		const float to = on(x0, false) ? x0 : on(x0 + w0, false) ? x0 + w0 - w : on(x0 + w0 / 2, true) ? x0 + (w0 - w) / 2 : x0;
		t->x[k] = min(W - w, max(0.f, to)) / W;
	}
	ApplyScene();
	return true;
}
void ElLayer(int e, bool front)
{
	{
		std::lock_guard<std::recursive_mutex> g(itemsMx);
		// O grupo vai inteiro, na mesma ordem de antes.
		const int g_ = GrpOf(e);
		std::vector<int> go, stay;
		for (int q : cfg.z) (q == e || (g_ && GrpOf(q) == g_) ? go : stay).push_back(q);
		cfg.z = front ? stay : go;
		const auto &rest = front ? go : stay;
		cfg.z.insert(cfg.z.end(), rest.begin(), rest.end());
	}
	ApplyScene();
}

// Espelha e devolve a peça para o mesmo lugar. sum: soma das bordas esquerda e direita que ela deve ter.
static void Mirror(obs_sceneitem_t *it, float sum)
{
	vec2 sc, pos;
	vec2_set(&sc, cfg.mirror ? -1.f : 1.f, 1);
	obs_sceneitem_set_scale(it, &sc);
	if (!cfg.mirror) return;
	matrix4 m;
	obs_sceneitem_get_draw_transform(it, &m);
	obs_source_t *s = obs_sceneitem_get_source(it);
	obs_sceneitem_crop c;
	obs_sceneitem_get_crop(it, &c);
	float w = (float)obs_source_get_width(s) - c.left - c.right;
	if (w < 1) return;
	float a = m.t.x, b = m.t.x + m.x.x * w;
	obs_sceneitem_get_pos(it, &pos);
	pos.x += (sum - a - b) / 2;
	obs_sceneitem_set_pos(it, &pos);
}
void ApplyFilters()
{
	TOOK("ApplyFilters");
	if (colorF) {
		obs_data_t *d = obs_data_create();
		float w = cfg.fil[F_WARM] / 100.f;
		int R = (int)(255 * (w < 0 ? 1 + w * .28f : 1)), B = (int)(255 * (w > 0 ? 1 - w * .32f : 1)), Gr = (int)(255 * (1 - fabsf(w) * .05f));
		obs_data_set_double(d, "gamma", cfg.fil[F_LIGHT] / 100.0 * .9);
		obs_data_set_double(d, "contrast", cfg.fil[F_CONTRAST] / 100.0 * .8);
		obs_data_set_double(d, "saturation", cfg.fil[F_COLOR] / 100.0);
		obs_data_set_int(d, "color_multiply", (long long)(B << 16 | Gr << 8 | R));
		obs_source_update(colorF, d);
		obs_data_release(d);
		obs_source_set_enabled(colorF, cfg.fil[F_LIGHT] || cfg.fil[F_CONTRAST] || cfg.fil[F_COLOR] || cfg.fil[F_WARM]);
	}
	if (sharpF) {
		obs_data_t *d = obs_data_create();
		obs_data_set_double(d, "sharpness", max(0, cfg.fil[F_SHARP]) / 100.0 * .6);
		obs_source_update(sharpF, d);
		obs_data_release(d);
		obs_source_set_enabled(sharpF, cfg.fil[F_SHARP] > 0);
	}
	if (greenF) obs_source_set_enabled(greenF, cfg.green);
	if (bigF) obs_source_set_enabled(bigF, cfg.cam4k);
	// A imagem grande encolhida na live: somando a área, o contorno não serrilha.
	for (Set &t : sets) for (auto *i : {t.cam, t.whole}) if (i) obs_sceneitem_set_scale_filter(i, cfg.cam4k ? OBS_SCALE_AREA : OBS_SCALE_LANCZOS);
	if (backF) obs_source_set_enabled(backF, cfg.bgMode != 0);
}

// Quanto a tela sobra para cada lado depois de preencher: até aí dá para arrastar sem aparecer faixa preta.
void ScreenSpare(int k, float &mx, float &my)
{
	mx = my = 0;
	const float w = screen ? (float)obs_source_get_width(screen) : 0, h = screen ? (float)obs_source_get_height(screen) : 0, W = (float)CW_[k], H = (float)CH_[k];
	if (w < 1 || h < 1) return;
	const float a = W / w, b = H / h, q = (k || cfg.fillScreen ? max(a, b) : min(a, b)) * cfg.frZ[k] / 100;
	mx = fabsf(w * q - W) / 2 / W;
	my = fabsf(h * q - H) / 2 / H;
}
bool ShotFull(int k, float &x, float &y, float &w, float &h)
{
	w = screen ? (float)obs_source_get_width(screen) : 0; h = screen ? (float)obs_source_get_height(screen) : 0;
	const float W = (float)CW_[k], H = (float)CH_[k];
	if (w < 1 || h < 1) { w = 1920; h = 1080; }
	const float a = W / w, b = H / h, q = (k || cfg.fillScreen ? max(a, b) : min(a, b)) * cfg.frZ[k] / 100;
	w *= q; h *= q;
	x = (W - w) / 2 + cfg.frX[k] * W; y = (H - h) / 2 + cfg.frY[k] * H;
	return true;
}
bool ShotRect(int k, float &x, float &y, float &w, float &h)
{
	ShotFull(k, x, y, w, h);
	const float r = min((float)CW_[k], x + w), b = min((float)CH_[k], y + h);
	x = max(0.f, x); y = max(0.f, y); w = r - x; h = b - y;
	return w > 8 && h > 8;
}
int ShotFit(int k)
{
	float x, y, w, h;
	ShotFull(k, x, y, w, h);
	return min(100, max(25, (int)lroundf(cfg.frZ[k] * min(CW_[k] / w, CH_[k] / h))));
}
static bool Frame(obs_sceneitem_t *it, int k, bool cover, int zoom, float &px, float &py, bool hold)
{
	obs_source_t *s = obs_sceneitem_get_source(it);
	float w = (float)obs_source_get_width(s), h = (float)obs_source_get_height(s), W = (float)CW_[k], H = (float)CH_[k];
	if (w < 1 || h < 1) return false;
	float a = W / w, b = H / h, q = (cover ? max(a, b) : min(a, b)) * zoom / 100;
	w *= q;
	h *= q;
	if (hold) { // a webcam não solta da borda
		float mx = fabsf(w - W) / 2 / W, my = fabsf(h - H) / 2 / H;
		px = min(mx, max(-mx, px));
		py = min(my, max(-my, py));
	}
	Box(it, (W - w) / 2 + px * W, (H - h) / 2 + py * H, w, h, OBS_BOUNDS_STRETCH);
	return true;
}
// Intro e sons do Deck: entram nas duas cenas e saem sozinhos quando acabam.
struct Play { std::wstring file; bool intro = false; obs_source_t *src = nullptr; obs_sceneitem_t *it[2] = {}; std::atomic<bool> end{false}; uint64_t since = 0; };
static std::list<Play> plays;
static void PlayEnd(void *p, calldata_t *) { ((Play *)p)->end = true; }
static void PlayDrop(std::list<Play>::iterator i, bool soft)
{
	if (i->intro && soft) SceneFade();
	signal_handler_disconnect(obs_source_get_signal_handler(i->src), "media_ended", PlayEnd, &*i);
	for (auto *t : i->it) if (t) obs_sceneitem_remove(t);
	obs_source_remove(i->src);
	obs_source_release(i->src);
	plays.erase(i);
}
bool Playing(const std::wstring &file) { for (auto &p : plays) if (p.file == file) return true; return false; }
bool PlayMedia(const std::wstring &file, bool intro)
{
	for (auto i = plays.begin(); i != plays.end(); ++i) if (i->file == file) { PlayDrop(i, true); return true; }
	if (intro) for (auto i = plays.begin(); i != plays.end(); ++i) if (i->intro) { PlayDrop(i, false); break; }
	obs_data_t *d = obs_data_create();
	obs_data_set_bool(d, "is_local_file", true);
	obs_data_set_string(d, "local_file", U8(file).c_str());
	obs_data_set_bool(d, "looping", false);
	obs_data_set_bool(d, "restart_on_activate", false);
	obs_data_set_bool(d, "clear_on_media_end", false); // o último quadro fica até a transição
	obs_data_set_bool(d, "hw_decode", true);
	obs_source_t *s = obs_source_create_private("ffmpeg_source", "Deck", d);
	if (s) obs_source_set_audio_mixers(s, obs_source_get_audio_mixers(s) & ~2u);
	obs_data_release(d);
	if (!s) return false;
	if (intro) SceneFade();
	plays.emplace_back();
	Play &p = plays.back();
	p.file = file;
	p.intro = intro;
	p.src = s;
	p.since = GetTickCount64();
	signal_handler_connect(obs_source_get_signal_handler(s), "media_ended", PlayEnd, &p);
	obs_source_set_monitoring_enabled(s, !_wgetenv(L"FYW_DADOS")); // você também ouve; o OBS não repete na live
	for (int k = 0; k < 2; k++) {
		p.it[k] = obs_scene_add(sets[k].sc, s);
		if (!p.it[k]) continue;
		Box(p.it[k], intro ? 0.f : -20000.f, 0, intro ? (float)CW_[k] : 16, intro ? (float)CH_[k] : 9, OBS_BOUNDS_SCALE_OUTER);
		obs_sceneitem_set_order(p.it[k], OBS_ORDER_MOVE_TOP);
	}
	return true;
}
void PlayTick()
{
	for (auto i = plays.begin(); i != plays.end();) {
		auto n = std::next(i);
		auto st = obs_source_media_get_state(i->src);
		bool dead = GetTickCount64() - i->since > 4000 && (st == OBS_MEDIA_STATE_ERROR || st == OBS_MEDIA_STATE_ENDED || st == OBS_MEDIA_STATE_STOPPED || st == OBS_MEDIA_STATE_NONE);
		if (i->end || dead) PlayDrop(i, true);
		i = n;
	}
}
// Preenche uma faixa da tela em pé com a imagem, cortando o que sobra dos lados.
static void Region(obs_sceneitem_t *it, int k, int part, float y, float h)
{
	obs_source_t *s = obs_sceneitem_get_source(it);
	float w = (float)obs_source_get_width(s), g = (float)obs_source_get_height(s), W = (float)CW_[k];
	if (w < 1 || g < 1) return;
	float q = max(W / w, h / g) * cfg.spZ[part] / 100, mx = max(0.f, w * q - W) / 2, my = max(0.f, g * q - h) / 2, H = (float)CH_[k];
	float &px = cfg.spX[part], &py = cfg.spY[part];
	px = min(mx / W, max(-mx / W, px));
	py = min(my / H, max(-my / H, py));
	float ox = (part == 0 && cfg.mirror ? -px : px) * W;
	obs_sceneitem_crop c;
	c.left = (int)((mx - ox) / q); c.right = (int)((mx + ox) / q);
	c.top = (int)((my - py * H) / q); c.bottom = (int)((my + py * H) / q);
	obs_sceneitem_set_crop(it, &c);
	Box(it, 0, y, W, h, OBS_BOUNDS_STRETCH);
	if (!part) Mirror(it, W);
}
// Arruma um par de cenas com o que está escolhido agora: g 0 é a live, 2 a prévia do modo estúdio.
static void Layout(int g)
{
	const bool paused = Resting2();
	bool s = cfg.scene != 1 && cfg.screenOn, full = cfg.scene == 1 && !guestCam[0].on, see = cfg.pauseScreen && s;
	if (!g) { liveSee = s; liveCam = cfg.camOn && cfg.scene < 2; }
	if (studio) see = cfg.pauseScreen && liveSee;
	PauseLook(see);
	SoftSet((studio ? livePaused || paused : paused) && see ? cfg.pauseBlur : 0);
	if ((cfg.camOn || cfg.camReady) && cam && !camWarm && !Resting()) {
		camWarm = true;
		CamUpdate(camFallback);
	}
	int w = camW ? camW : 1280, h = camH ? camH : 720;
	for (int k = 0; k < 2; k++) if (obs_source_t *mk = k ? maskV[g != 0] : g ? maskE : maskF) {
		bool on = cfg.shape != SHAPE_SQUARE && cfg.shape != SHAPE_RECT && !full;
		static std::wstring lasts[4];
		std::wstring &last = lasts[(g != 0) * 2 + k];
		std::wstring file = on ? MaskFile(w, h, cfg.shape, k) : last;
		if (on && file != last) {
			std::wstring old = file;
			std::swap(old, last);
			obs_data_t *d = obs_data_create();
			obs_data_set_string(d, "type", "mask_alpha_filter.effect");
			obs_data_set_string(d, "image_path", U8(file).c_str());
			obs_data_set_bool(d, "stretch", true);
			obs_source_update(mk, d);
			obs_data_release(d);
			// Puxar o tamanho de um canto faz um desenho por passo: o anterior não fica no disco.
			if (old.size() > 5 && old.find(L'_', old.rfind(L'x')) != old.npos && std::find(std::begin(lasts), std::end(lasts), old) == std::end(lasts)) DeleteFileW(old.c_str());
		}
		if (g || k) obs_source_set_enabled(mk, on); else WholeMask(on);
	}
	static std::wstring lastTitle = L"\n";
	if (titleS && lastTitle != cfg.title) {
		lastTitle = cfg.title;
		obs_data_t *d = obs_data_create();
		obs_data_set_string(d, "text", (" " + U8(cfg.title) + " ").c_str());
		obs_source_update(titleS, d);
		obs_data_release(d);
	}
	ItemAudio();
	for (int k = 0; k < 2; k++) {
		Set &t = sets[k + g];
		float W = (float)CW_[k], H = (float)CH_[k];
		if (t.back) { obs_sceneitem_set_visible(t.back, paused); Box(t.back, 0, 0, W, H, OBS_BOUNDS_STRETCH); }
		if (t.text) { obs_sceneitem_set_visible(t.text, paused); Box(t.text, W * .08f, H * .3f, W * .84f, H * .4f, OBS_BOUNDS_MAX_ONLY); }
		for (obs_sceneitem_t *it : {t.screen[1 - edSlot], t.win[1 - edSlot]}) if (it) obs_sceneitem_set_visible(it, false);
		for (obs_sceneitem_t *it : {t.screen[edSlot], t.win[edSlot]}) {
			if (!it) continue;
			obs_sceneitem_set_visible(it, s && (!paused || see) && (it == t.win[edSlot]) == !cfg.winId.empty());
			if (k && SplitOn()) { float ch = roundf(H * cfg.vCut / 100); Region(it, k, 1, StandNow() == 1 ? ch : 0, H - ch); continue; }
			obs_sceneitem_crop none{};
			obs_sceneitem_set_crop(it, &none);
			// O zoom vale para a imagem inteira: afastando, aparece mais dela dos lados.
			if (Frame(it, k, k || cfg.fillScreen, cfg.frZ[k], cfg.frX[k], cfg.frY[k], false)) continue;
			{ float z = cfg.frZ[k] / 100.f; Box(it, (W - W * z) / 2 + cfg.frX[k] * W, (H - H * z) / 2 + cfg.frY[k] * H, W * z, H * z, k || cfg.fillScreen ? OBS_BOUNDS_SCALE_OUTER : OBS_BOUNDS_SCALE_INNER); }
		}
		obs_sceneitem_t *el[] = {t.cam, t.title, t.clock, t.chat};
		for (int e = 1; e < 4; e++) {
			if (!el[e]) continue;
			float x, y, w, h;
			bool on = ElShown(e) && ElRect(e, k, x, y, w, h);
			obs_sceneitem_set_visible(el[e], on);
			if (on) Box(el[e], x, y, w, h, OBS_BOUNDS_SCALE_INNER);
		}
		for (auto &m : made) {
			obs_sceneitem_t *o = m.second.it[k + g];
			if (!o) continue;
			float x, y, w, h;
			bool on = ElShown(m.first), size = on && ElRect(m.first, k, x, y, w, h);
			const bool stuck = ElStuck(m.first);
			if (stuck && !size) on = false; // a webcam não está nesta versão
			if (float a, b, c, d; stuck && size && ItemOf(m.first)->data[2] == L'0' && ElRect(0, k, a, b, c, d)) {
				ArteQuadro(c / d);
				if (!k) ArteNaTela((int)w, (int)h);
			}
			if (float a, b, c, d; stuck && size && ItemOf(m.first)->data[2] == L'6' && ShotFull(k, a, b, c, d) && d > 1) ArteQuadro(c / d, true);
			obs_sceneitem_set_visible(o, on);
			if (size) {
				const float *c = ItemOf(m.first)->cut[k], sw = (float)obs_source_get_width(m.second.src), sh = (float)obs_source_get_height(m.second.src);
				obs_sceneitem_crop cr{(int)lroundf(c[0] * sw), (int)lroundf(c[1] * sh), (int)lroundf(c[2] * sw), (int)lroundf(c[3] * sh)};
				obs_sceneitem_set_crop(o, &cr);
				// A música muda de largura com o nome: a altura fica, e a sobra vai para a direita até ser arrumada.
				const bool name = ItemOf(m.first)->type == IT_NOW;
				if (name) obs_sceneitem_set_bounds_alignment(o, OBS_ALIGN_LEFT);
				Box(o, x, y, w, h, stuck ? OBS_BOUNDS_STRETCH : name ? OBS_BOUNDS_SCALE_TO_HEIGHT : OBS_BOUNDS_SCALE_INNER);
			}
		}
		static std::vector<int> zNow[4];
		std::vector<int> zKey = cfg.z;
		zKey.push_back(paused ? -1 : -2);
		auto under = [](int e) { const Item *t = e >= 10 ? ItemOf(e) : nullptr; return t && t->type == IT_ART && t->data.compare(0, 3, L"k=5") == 0; }; // o fundo animado fica atrás até da tela
		for (int e : cfg.z) if (under(e)) zKey.push_back(1000 + e);
		if (zKey != zNow[k + g]) {
			zNow[k + g] = zKey;
			int n = 0;
			for (int e : cfg.z) if (under(e) && made.count(e) && made[e].it[k + g]) obs_sceneitem_set_order_position(made[e].it[k + g], n++);
			for (int i = 0; i < 2; i++) n += (t.screen[i] != nullptr) + (t.win[i] != nullptr);
			if (t.whole) obs_sceneitem_set_order_position(t.whole, n++);
			// O fundo do aviso cobre a tela; por cima dele, só o que a cena Intervalo mostra.
			if (t.back && paused) obs_sceneitem_set_order_position(t.back, n++);
			for (int e : cfg.z) {
				if (under(e)) continue;
				obs_sceneitem_t *o = e < 4 ? el[e] : made.count(e) ? made[e].it[k + g] : nullptr;
				if (o) obs_sceneitem_set_order_position(o, n++);
			}
			if (t.back && !paused) obs_sceneitem_set_order(t.back, OBS_ORDER_MOVE_TOP);
			if (t.text) obs_sceneitem_set_order(t.text, OBS_ORDER_MOVE_TOP);
			if (!g) for (auto &p : plays) if (p.it[k]) obs_sceneitem_set_order(p.it[k], OBS_ORDER_MOVE_TOP);
		}
		if (t.whole) {
			bool sp = SplitOn();
			obs_sceneitem_set_visible(t.whole, sp);
			if (sp) {
				float ch = roundf(H * cfg.vCut / 100);
				Region(t.whole, k, 0, StandNow() == 1 ? 0 : H - ch, ch);
				if (t.cam) obs_sceneitem_set_visible(t.cam, false);
				continue;
			}
		}
		if (!t.cam) continue;
		obs_sceneitem_set_visible(t.cam, cfg.camOn && cfg.scene < 2 && (!paused || cfg.inPause));
		obs_sceneitem_crop crop{};
		if (full) {
			obs_sceneitem_set_crop(t.cam, &crop);
			if (Frame(t.cam, k, k != 0, cfg.wcZ[k], cfg.wcX[k], cfg.wcY[k], true)) { Mirror(t.cam, W + 2 * cfg.wcX[k] * W); continue; }
			Box(t.cam, 0, 0, W, H, k ? OBS_BOUNDS_SCALE_OUTER : OBS_BOUNDS_SCALE_INNER);
			Mirror(t.cam, W);
			continue;
		}
		if (const float a = CamAspect(); w > h * a + 1) crop.left = crop.right = (int)lroundf((w - h * a) / 2);
		{
			// O corte é guardado como a pessoa vê; com a imagem espelhada, os lados trocam.
			const float *c = CamCut(k), ew = (float)(w - crop.left - crop.right);
			crop.left += (int)lroundf(ew * c[cfg.mirror ? 2 : 0]);
			crop.right += (int)lroundf(ew * c[cfg.mirror ? 0 : 2]);
			crop.top = (int)lroundf(h * c[1]);
			crop.bottom = (int)lroundf(h * c[3]);
		}
		obs_sceneitem_set_crop(t.cam, &crop);
		float x, y, cw, ch;
		CamRect(k, x, y, cw, ch);
		Box(t.cam, x, y, cw, ch, OBS_BOUNDS_SCALE_INNER);
		Mirror(t.cam, x * 2 + cw);
	}
}
// Modo estúdio: a pausa vale na hora para quem assiste, sem mexer no resto da cena que está no ar.
static void PauseLive(bool on)
{
	static std::vector<std::pair<obs_sceneitem_t *, bool>> was[2];
	livePaused = on;
	for (int k = 0; k < 2; k++) {
		Set &t = sets[k];
		if (on) {
			was[k].clear();
			std::vector<obs_sceneitem_t *> v = {t.cam, t.whole, t.title, t.clock, t.chat};
			for (int i = 0; i < 2; i++) if (!cfg.pauseScreen) { v.push_back(t.screen[i]); v.push_back(t.win[i]); }
			for (auto &m : made) { Item *q = ItemOf(m.first); if (!q || !SndOnly(q->type)) v.push_back(m.second.it[k]); }
			for (auto *i : v) if (i) { was[k].push_back({i, obs_sceneitem_visible(i)}); obs_sceneitem_addref(i); obs_sceneitem_set_visible(i, false); }
		} else {
			for (auto &q : was[k]) { obs_sceneitem_set_visible(q.first, q.second); obs_sceneitem_release(q.first); }
			was[k].clear();
		}
		const float W = (float)CW_[k], H = (float)CH_[k];
		if (t.back) { obs_sceneitem_set_visible(t.back, on); Box(t.back, 0, 0, W, H, OBS_BOUNDS_STRETCH); }
		if (t.text) { obs_sceneitem_set_visible(t.text, on); Box(t.text, W * .08f, H * .3f, W * .84f, H * .4f, OBS_BOUNDS_MAX_ONLY); }
	}
}
void ApplyScene()
{
	if (!sets[0].sc || holdScene) return;
	FadeWatch();
	Layout(studio ? 2 : 0);
	static bool see;
	if (studio && (paused != livePaused || (paused && see != cfg.pauseScreen))) {
		SceneFade();
		obs_enter_graphics(); // nenhum quadro sai no meio da mudança
		if (livePaused) PauseLive(false);
		if (paused) PauseLive(true);
		obs_leave_graphics();
	}
	see = cfg.pauseScreen;
}
void StudioMode(bool on)
{
	if (on == studio || !sets[2].sc) return;
	obs_enter_graphics();
	if (on) {
		studio = true;
		edSlot = liveSlot;
		livePaused = false;
		Layout(0);
		Layout(2);
		if (paused) PauseLive(true);
	} else {
		if (livePaused) PauseLive(false);
		studio = false;
		edSlot = liveSlot;
		screen = screens[edSlot];
		winS = wins[edSlot];
		Layout(0);
	}
	obs_leave_graphics();
	for (int k = 2; k < 4; k++) (on ? obs_source_inc_showing : obs_source_dec_showing)(obs_scene_get_source(sets[k].sc));
	if (!on) ApplyMonitor();
	ItemAudio();
}
// Manda a prévia para a live, com a transição escolhida.
void StudioTake()
{
	if (!studio) return;
	SceneFade();
	obs_enter_graphics();
	if (livePaused) PauseLive(false);
	liveSlot = edSlot;
	Layout(0);
	if (paused) PauseLive(true);
	obs_leave_graphics();
	ItemAudio();
}
void ChatOverlay(const std::wstring &v)
{
	if (!chatS) return;
	obs_data_t *d = obs_data_create();
	obs_data_set_string(d, "text", U8(v).c_str());
	obs_source_update(chatS, d);
	obs_data_release(d);
	if (chatHas != !v.empty()) {
		chatHas = !v.empty();
		ApplyScene();
	}
}
void LiveClock(const std::wstring &v)
{
	if (!clockS || !cfg.showClock) return;
	obs_data_t *d = obs_data_create();
	obs_data_set_string(d, "text", (" " + U8(v) + " ").c_str());
	obs_source_update(clockS, d);
	obs_data_release(d);
}

void ApplyPause(unsigned bg, unsigned fg)
{
	pauseBg = bg;
	pauseFg = fg;
	ApplyScene();
	ApplyAudio();
}
// Só troca o aparelho quando ele muda mesmo: trocar corta o som por um instante.
static void AudioFrom(obs_source_t *s, const std::wstring &id)
{
	obs_data_t *cur = obs_source_get_settings(s);
	std::string want = id.empty() ? "default" : U8(id);
	if (want != obs_data_get_string(cur, "device_id")) {
		obs_data_t *d = obs_data_create();
		obs_data_set_string(d, "device_id", want.c_str());
		obs_source_update(s, d);
		obs_data_release(d);
	}
	obs_data_release(cur);
}
void ApplyAudio()
{
	ItemAudio();
	AppsApply();
	if (mic) {
		obs_source_set_muted(mic, !cfg.micOn || (paused && cfg.pauseMute));
		obs_fader_set_deflection(fMic, cfg.volMic);
		if (noiseF) {
			// Microfone mudo não precisa de limpeza. No ultra leve ela é a mais simples, que quase não gasta.
			static int way = -1;
			if (way != (int)cfg.ultra) {
				way = cfg.ultra;
				obs_data_t *q = obs_data_create();
				obs_data_set_string(q, "method", way ? "speex" : "rnnoise");
				obs_source_update(noiseF, q);
				obs_data_release(q);
			}
			obs_source_set_enabled(noiseF, cfg.denoise && !obs_source_muted(mic));
		}
		AudioFrom(mic, cfg.micId);
	}
	if (desk) {
		// Separado por programa, a saída inteira só entra para os sons do Windows.
		const bool sep = AppsOn();
		obs_source_set_muted(desk, !cfg.deskOn || (sep && !cfg.winOn));
		obs_fader_set_deflection(fDesk, cfg.volDesk * (sep ? cfg.winVol : 1));
		if (duckF) obs_source_set_enabled(duckF, cfg.duck);
		AudioFrom(desk, cfg.deskId);
	}
}

// ---------- filtros do OBS ----------
struct Fx { std::string id; std::wstring name; bool on = true; std::vector<obs_source_t *> src; };
static std::map<int, std::vector<Fx>> fx;

static std::vector<obs_source_t *> FiltOn(int t)
{
	std::vector<obs_source_t *> v;
	auto add = [&](obs_source_t *s) { if (s) v.push_back(s); };
	if (t == 0) add(cam);
	else if (t == -1) add(mic);
	else if (t == -2) add(desk);
	else if (t == -3) for (int i = 0; i < 2; i++) { add(screens[i]); add(wins[i]); }
	else if (made.count(t)) add(made[t].src);
	return v;
}
std::string FiltFile() { return U8(dataDir) + "/filtros.json"; }
// Tudo que está ligado agora, junto com o que é de itens que ainda não abriram.
static obs_data_t *FiltData()
{
	obs_data_t *d = obs_data_create();
	for (auto &q : fx) {
		obs_data_array_t *a = obs_data_array_create();
		for (auto &f : q.second) {
			if (f.src.empty()) continue;
			obs_data_t *o = obs_data_create(), *cur = obs_source_get_settings(f.src[0]);
			obs_data_set_string(o, "id", f.id.c_str());
			obs_data_set_bool(o, "on", f.on);
			obs_data_set_obj(o, "set", cur);
			obs_data_array_push_back(a, o);
			obs_data_release(cur);
			obs_data_release(o);
		}
		obs_data_set_array(d, std::to_string(q.first).c_str(), a);
		obs_data_array_release(a);
	}
	for (auto &t : cfg.items) {
		if (t.type != IT_PLUG || !made.count(t.id)) continue;
		obs_data_t *cur = obs_source_get_settings(made[t.id].src);
		obs_data_set_obj(d, ("fonte" + std::to_string(t.id)).c_str(), cur);
		obs_data_release(cur);
	}
	return d;
}
static std::string fxText; // os filtros como estão agora, para o desfazer
static void FiltSave()
{
	if (!fxDirty) return;
	fxDirty = false;
	obs_data_t *d = FiltData();
	fxText = obs_data_get_json(d);
	obs_data_save_json_safe(d, FiltFile().c_str(), "tmp", "bak");
	obs_data_release(d);
}
static bool FiltMake(int t, Fx &f, obs_data_t *set)
{
	const char *n = obs_source_get_display_name(f.id.c_str());
	if (!n) return false;
	f.name = W(n);
	for (obs_source_t *s : FiltOn(t)) {
		obs_source_t *q = obs_source_create_private(f.id.c_str(), n, set);
		if (!q) continue;
		obs_source_set_enabled(q, f.on);
		obs_source_filter_add(s, q);
		f.src.push_back(q);
	}
	return !f.src.empty();
}
// Na webcam, o recorte da forma vem sempre por último, senão o filtro vazaria para fora dela.
static void FiltShape(int t)
{
	if (t || !cam) return;
	for (obs_source_t *q : {backF, bigF, maskF, countF}) if (q) { obs_source_filter_remove(cam, q); obs_source_filter_add(cam, q); }
}
static void FiltDrop(int t, bool forget)
{
	auto i = fx.find(t);
	if (i == fx.end()) return;
	auto on = FiltOn(t);
	for (auto &f : i->second)
		for (size_t k = 0; k < f.src.size(); k++) {
			if (k < on.size()) obs_source_filter_remove(on[k], f.src[k]);
			obs_source_release(f.src[k]);
		}
	fx.erase(i);
	if (forget) fxDirty = true;
}
static void FiltLoad(int t)
{
	obs_data_t *d = obs_data_create_from_json_file_safe(FiltFile().c_str(), "bak");
	if (!d) return;
	obs_data_array_t *a = obs_data_get_array(d, std::to_string(t).c_str());
	for (size_t i = 0; a && i < obs_data_array_count(a); i++) {
		obs_data_t *o = obs_data_array_item(a, i), *set = obs_data_get_obj(o, "set");
		Fx f;
		f.id = obs_data_get_string(o, "id");
		f.on = obs_data_get_bool(o, "on");
		if (FiltMake(t, f, set)) fx[t].push_back(f);
		if (set) obs_data_release(set);
		obs_data_release(o);
	}
	if (a) obs_data_array_release(a);
	obs_data_release(d);
	if (fx.count(t)) FiltShape(t);
}
std::vector<FiltKind> FiltKinds(int t)
{
	std::vector<FiltKind> v;
	auto on = FiltOn(t);
	if (on.empty()) return v;
	uint32_t sf = obs_source_get_output_flags(on[0]);
	const char *id;
	for (size_t i = 0; obs_enum_filter_types(i, &id); i++) {
		uint32_t f = obs_get_source_output_flags(id);
		if (f & OBS_SOURCE_CAP_DISABLED || !strncmp(id, "fyw_", 4)) continue;
		// A mesma regra do OBS: filtro de som só em quem tem som, filtro de quadro só em vídeo ao vivo.
		bool ok = f & OBS_SOURCE_AUDIO ? (sf & OBS_SOURCE_AUDIO) != 0
			: f & OBS_SOURCE_ASYNC ? (sf & OBS_SOURCE_ASYNC) && (sf & OBS_SOURCE_VIDEO) : (sf & OBS_SOURCE_VIDEO) != 0;
		const char *n = obs_source_get_display_name(id);
		if (ok && n && *n) v.push_back({id, W(n)});
	}
	std::sort(v.begin(), v.end(), [](const FiltKind &a, const FiltKind &b) { return lstrcmpiW(a.name.c_str(), b.name.c_str()) < 0; });
	return v;
}
std::vector<FiltInfo> FiltList(int t)
{
	std::vector<FiltInfo> v;
	if (fx.count(t)) for (auto &f : fx[t]) v.push_back({f.name, f.on});
	return v;
}
static Fx *FiltAt(int t, int i)
{
	// -1 são os ajustes da própria fonte, no lugar de um filtro.
	static Fx own;
	if (i == -1 && t >= 10 && made.count(t)) { own.id = "fonte"; own.on = true; own.src.assign(1, made[t].src); return &own; }
	auto q = fx.find(t);
	return q == fx.end() || i < 0 || i >= (int)q->second.size() ? nullptr : &q->second[i];
}
void FiltAdd(int t, const std::string &id)
{
	Fx f;
	f.id = id;
	if (!FiltMake(t, f, nullptr)) return;
	fx[t].push_back(f);
	FiltShape(t);
	fxDirty = true;
}
void FiltRemove(int t, int i)
{
	Fx *f = i < 0 ? nullptr : FiltAt(t, i);
	if (!f) return;
	auto on = FiltOn(t);
	for (size_t k = 0; k < f->src.size(); k++) {
		if (k < on.size()) obs_source_filter_remove(on[k], f->src[k]);
		obs_source_release(f->src[k]);
	}
	fx[t].erase(fx[t].begin() + i);
	fxDirty = true;
}
void FiltToggle(int t, int i)
{
	Fx *f = FiltAt(t, i);
	if (!f) return;
	f->on = !f->on;
	for (auto *q : f->src) obs_source_set_enabled(q, f->on);
	fxDirty = true;
}
void FiltMove(int t, int i, int d)
{
	if (i < 0 || i + d < 0 || !FiltAt(t, i) || !FiltAt(t, i + d)) return;
	std::swap(fx[t][i], fx[t][i + d]);
	auto on = FiltOn(t);
	for (auto &f : fx[t]) for (size_t k = 0; k < f.src.size() && k < on.size(); k++) { obs_source_filter_remove(on[k], f.src[k]); obs_source_filter_add(on[k], f.src[k]); }
	FiltShape(t);
	fxDirty = true;
}
void FiltReset(int t, int i)
{
	Fx *f = FiltAt(t, i);
	if (!f) return;
	for (auto *q : f->src) {
		obs_data_t *d = obs_source_get_settings(q);
		obs_data_clear(d);
		obs_data_release(d);
		obs_source_update(q, nullptr);
	}
	fxDirty = true;
}
static void FiltWalk(obs_properties_t *ps, obs_data_t *d, std::vector<FiltProp> &v)
{
	for (obs_property_t *p = obs_properties_first(ps); p; obs_property_next(&p)) {
		if (!obs_property_visible(p) || !obs_property_enabled(p)) continue;
		FiltProp q;
		const char *k = obs_property_name(p), *n = obs_property_description(p);
		q.key = k ? k : "";
		q.name = W(n ? n : "");
		switch (obs_property_get_type(p)) {
		case OBS_PROPERTY_BOOL: q.kind = FP_BOOL; q.v = obs_data_get_bool(d, k); break;
		case OBS_PROPERTY_INT:
			q.kind = FP_NUM;
			q.v = (double)obs_data_get_int(d, k);
			q.lo = obs_property_int_min(p); q.hi = obs_property_int_max(p); q.step = obs_property_int_step(p);
			q.text = W(obs_property_int_suffix(p) ? obs_property_int_suffix(p) : "");
			q.sel = 0; // número inteiro
			break;
		case OBS_PROPERTY_FLOAT:
			q.kind = FP_NUM;
			q.v = obs_data_get_double(d, k);
			q.lo = obs_property_float_min(p); q.hi = obs_property_float_max(p); q.step = obs_property_float_step(p);
			q.text = W(obs_property_float_suffix(p) ? obs_property_float_suffix(p) : "");
			break;
		case OBS_PROPERTY_LIST: {
			q.kind = FP_LIST;
			auto fmt = obs_property_list_format(p);
			for (size_t i = 0; i < obs_property_list_item_count(p); i++) {
				const char *t = obs_property_list_item_name(p, i), *w = fmt == OBS_COMBO_FORMAT_STRING ? obs_property_list_item_string(p, i) : "";
				q.opts.push_back(W(t ? t : ""));
				bool on = fmt == OBS_COMBO_FORMAT_INT ? obs_property_list_item_int(p, i) == obs_data_get_int(d, k)
					: fmt == OBS_COMBO_FORMAT_FLOAT ? obs_property_list_item_float(p, i) == obs_data_get_double(d, k)
					: fmt == OBS_COMBO_FORMAT_BOOL ? obs_property_list_item_bool(p, i) == obs_data_get_bool(d, k)
					: !strcmp(w ? w : "", obs_data_get_string(d, k));
				if (on) q.sel = (int)i;
			}
			break;
		}
		case OBS_PROPERTY_COLOR: case OBS_PROPERTY_COLOR_ALPHA: q.kind = FP_COLOR; q.v = (double)obs_data_get_int(d, k); break;
		case OBS_PROPERTY_PATH: q.kind = FP_FILE; q.text = W(obs_data_get_string(d, k)); q.sel = obs_property_path_type(p) == OBS_PATH_DIRECTORY; break;
		case OBS_PROPERTY_TEXT:
			if (obs_property_text_type(p) != OBS_TEXT_INFO) continue;
			q.kind = FP_INFO;
			break;
		case OBS_PROPERTY_GROUP:
			if (obs_property_group_type(p) == OBS_GROUP_CHECKABLE) {
				q.kind = FP_BOOL;
				q.v = obs_data_get_bool(d, k);
				v.push_back(q);
				if (!q.v) continue;
			}
			FiltWalk(obs_property_group_content(p), d, v);
			continue;
		default: continue;
		}
		v.push_back(q);
	}
}
std::vector<FiltProp> FiltProps(int t, int i)
{
	std::vector<FiltProp> v;
	Fx *f = FiltAt(t, i);
	if (!f || f->src.empty()) return v;
	obs_properties_t *ps = obs_source_properties(f->src[0]);
	if (!ps) return v;
	obs_data_t *d = obs_source_get_settings(f->src[0]);
	FiltWalk(ps, d, v);
	obs_data_release(d);
	obs_properties_destroy(ps);
	return v;
}
void FiltSet(int t, int i, const FiltProp &p, double val, const std::wstring &text)
{
	Fx *f = FiltAt(t, i);
	if (!f || f->src.empty()) return;
	obs_data_t *d = obs_data_create();
	const char *k = p.key.c_str();
	if (p.kind == FP_BOOL) obs_data_set_bool(d, k, val != 0);
	else if (p.kind == FP_FILE) obs_data_set_string(d, k, U8(text).c_str());
	else if (p.kind == FP_COLOR || (p.kind == FP_NUM && p.sel == 0)) obs_data_set_int(d, k, (long long)val);
	else if (p.kind == FP_NUM) obs_data_set_double(d, k, val);
	else if (p.kind == FP_LIST) {
		obs_properties_t *ps = obs_source_properties(f->src[0]);
		obs_property_t *q = ps ? obs_properties_get(ps, k) : nullptr;
		size_t n = (size_t)val;
		if (q && n < obs_property_list_item_count(q)) {
			auto fmt = obs_property_list_format(q);
			if (fmt == OBS_COMBO_FORMAT_INT) obs_data_set_int(d, k, obs_property_list_item_int(q, n));
			else if (fmt == OBS_COMBO_FORMAT_FLOAT) obs_data_set_double(d, k, obs_property_list_item_float(q, n));
			else if (fmt == OBS_COMBO_FORMAT_BOOL) obs_data_set_bool(d, k, obs_property_list_item_bool(q, n));
			else obs_data_set_string(d, k, obs_property_list_item_string(q, n));
		}
		obs_properties_destroy(ps);
	}
	for (auto *q : f->src) obs_source_update(q, d);
	obs_data_release(d);
	fxDirty = true;
}
// Filtro de cor pronto (.cube ou .png): troca o que já houver ou põe um novo.
void FiltLut(int t, const std::wstring &file)
{
	int at = -1;
	if (fx.count(t)) for (size_t i = 0; i < fx[t].size(); i++) if (fx[t][i].id == "clut_filter") at = (int)i;
	if (at < 0) { FiltAdd(t, "clut_filter"); at = fx.count(t) ? (int)fx[t].size() - 1 : -1; }
	FiltProp p;
	p.kind = FP_FILE;
	p.key = "image_path";
	FiltSet(t, at, p, 0, file);
}

// ---------- filtros salvos ----------
static std::string LookFile() { return U8(dataDir) + "/meus_filtros.json"; }
static obs_data_t *LookOpen(obs_data_array_t *&a)
{
	obs_data_t *d = obs_data_create_from_json_file_safe(LookFile().c_str(), "bak");
	if (!d) d = obs_data_create();
	a = obs_data_get_array(d, "filtros");
	if (!a) { a = obs_data_array_create(); obs_data_set_array(d, "filtros", a); }
	return d;
}
std::vector<std::wstring> LookNames()
{
	obs_data_array_t *a;
	obs_data_t *d = LookOpen(a);
	std::vector<std::wstring> v;
	for (size_t i = 0; i < obs_data_array_count(a); i++) {
		obs_data_t *o = obs_data_array_item(a, i);
		v.push_back(W(obs_data_get_string(o, "nome")));
		obs_data_release(o);
	}
	obs_data_array_release(a);
	obs_data_release(d);
	return v;
}
void LookSave(const std::wstring &name)
{
	obs_data_array_t *a, *l = obs_data_array_create();
	obs_data_t *d = LookOpen(a), *o = obs_data_create();
	obs_data_set_string(o, "nome", U8(name).c_str());
	for (int i = 0; i < F_COUNT; i++) obs_data_set_int(o, ("f" + std::to_string(i)).c_str(), cfg.fil[i]);
	obs_data_set_bool(o, "verde", cfg.green);
	if (fx.count(0)) for (auto &f : fx[0]) {
		if (f.src.empty()) continue;
		obs_data_t *q = obs_data_create(), *cur = obs_source_get_settings(f.src[0]);
		obs_data_set_string(q, "id", f.id.c_str());
		obs_data_set_bool(q, "on", f.on);
		obs_data_set_obj(q, "set", cur);
		obs_data_array_push_back(l, q);
		obs_data_release(cur);
		obs_data_release(q);
	}
	obs_data_set_array(o, "obs", l);
	obs_data_array_push_back(a, o);
	obs_data_save_json_safe(d, LookFile().c_str(), "tmp", "bak");
	obs_data_array_release(l);
	obs_data_release(o);
	obs_data_array_release(a);
	obs_data_release(d);
}
void LookUse(int i)
{
	TOOK("LookUse");
	obs_data_array_t *a;
	obs_data_t *d = LookOpen(a);
	if (i >= 0 && i < (int)obs_data_array_count(a)) {
		obs_data_t *o = obs_data_array_item(a, i);
		for (int k = 0; k < F_COUNT; k++) cfg.fil[k] = min(100, max(-100, (int)obs_data_get_int(o, ("f" + std::to_string(k)).c_str())));
		cfg.green = obs_data_get_bool(o, "verde");
		FiltDrop(0, true);
		obs_data_array_t *l = obs_data_get_array(o, "obs");
		for (size_t k = 0; l && k < obs_data_array_count(l); k++) {
			obs_data_t *q = obs_data_array_item(l, k), *set = obs_data_get_obj(q, "set");
			Fx f;
			f.id = obs_data_get_string(q, "id");
			f.on = obs_data_get_bool(q, "on");
			if (FiltMake(0, f, set)) fx[0].push_back(f);
			if (set) obs_data_release(set);
			obs_data_release(q);
		}
		if (l) obs_data_array_release(l);
		obs_data_release(o);
		FiltShape(0);
		ApplyFilters();
	}
	obs_data_array_release(a);
	obs_data_release(d);
}
void LookDrop(int i)
{
	obs_data_array_t *a;
	obs_data_t *d = LookOpen(a);
	if (i >= 0 && i < (int)obs_data_array_count(a)) {
		obs_data_array_erase(a, i);
		obs_data_save_json_safe(d, LookFile().c_str(), "tmp", "bak");
	}
	obs_data_array_release(a);
	obs_data_release(d);
}

void CamPoll()
{
	if (!cam || !camWarm) return;
	int w = (int)obs_source_get_width(cam), h = (int)obs_source_get_height(cam);
	if (!w || !h || (w == camW && h == camH)) return;
	blog(LOG_INFO, "Webcam com imagem: %dx%d", w, h);
	camW = w;
	camH = h;
	ApplyScene();
}

// Roda 2x por segundo: quando a câmera começa a mandar imagem, acerta o recorte dela.
void EngineTick()
{
	if (!cam) return;
	// Vigia: se a webcam ligada parar de mandar imagem por 3 segundos, ela é religada.
	static int still, off;
	// Webcam desligada há mais de 2 minutos: solta a câmera e apaga a luz dela.
	// O mesmo vale para o app guardado na bandeja sem live nem gravação.
	bool want = (cfg.camOn || cfg.camReady || (studio && liveCam) || (paused && camWarm)) && !Resting();
	if (want && !camWarm) ApplyScene();
	off = want || !camWarm ? 0 : off + 1;
	if (off > 240) {
		off = 0;
		camWarm = false;
		CamPower(false);
	}
	{
		// Item novo ou apagado, ou o Windows recusou a separação: acerta quem entra.
		static int sep = -1;
		AppsApply();
		if (sep != (int)AppsOn()) { sep = AppsOn(); ApplyAudio(); }
	}
	SvgTick();
	// A página, o vídeo ou a janela só diz o tamanho depois de abrir.
	static std::map<int, uint64_t> sizes;
	bool grew = false;
	for (auto &m : made) {
		uint64_t q = (uint64_t)obs_source_get_width(m.second.src) << 32 | obs_source_get_height(m.second.src);
		if (sizes[m.first] != q) { sizes[m.first] = q; grew = true; }
	}
	static uint64_t scr;
	uint64_t now = 0;
	for (obs_source_t *q : {screen, winS}) if (q) now = now * 31 + ((uint64_t)obs_source_get_width(q) << 32 | obs_source_get_height(q));
	if (now != scr) { scr = now; grew = true; }
	if (grew) ApplyScene();
	bool on = cfg.camOn && camWarm && cfg.scene != 2 && (!paused || cfg.inPause);
	still = on && camW && !camFrames.exchange(0) && camTried ? still + 1 : 0;
	if (still == 6) {
		blog(LOG_WARNING, "Webcam parada; religando");
		still = -10;
		CamUpdate(camFallback);
	}
	FiltSave();
	CamPoll();
	int w = (int)obs_source_get_width(cam);
	// Câmera que não abriu nesse tamanho: tenta 720p e depois o que ela preferir.
	// Só desiste de um tamanho depois que a câmera respondeu. Antes disso, o Windows pode estar perguntando se o app pode usá-la.
	static bool tried;
	if (camTried != tried && (tried = camTried)) camWait = 0;
	if (!camWarm) camWait = 0;
	else if (w) camWait = 0;
	else if (camFallback < 2 && ++camWait > (camTried ? 12 : 240)) {
		camWait = 0;
		CamUpdate(++camFallback);
	} else if (camFallback == 2 && ++camWait > 40) {
		// Outro programa está com a câmera: recomeça do melhor tamanho a cada 20 segundos, até ela ficar livre.
		camWait = camFallback = 0;
		CamUpdate(0);
	}
#ifdef FYW_MEDIR
	// O teste do convidado: cria a página só depois que as câmeras já entraram.
	if (static int late = GI(L"web_tarde", 0); late && !--late) {
		const std::wstring u = GS(L"app", L"web_tarde_url");
		blog(LOG_INFO, "Teste: pagina %d, navegador %d", ItemAdd(IT_WEB, L"Teste", u), (int)webOn);
	}
#endif
	// Ficou na imagem reduzida: volta para a melhor sozinha, em 5 segundos, 1 minuto e 5 minutos. Nunca no meio de live ou gravação.
	bool busy = false;
	for (int i = 0; i < O_COUNT; i++) busy |= i != O_CLIP && i != O_CLIPV && OutState(i);
	static const int gap[] = {10, 120, 600};
	camBack = camWarm && w && camFallback && !busy ? camBack + 1 : 0;
	if (camTries < 3 && camBack > gap[camTries]) {
		blog(LOG_INFO, "Webcam em %dx%d; tentando a melhor imagem de novo", w, (int)obs_source_get_height(cam));
		camTries++;
		camBack = camWait = camFallback = 0;
		still = -10;
		CamUpdate(0);
	}
}

static bool HasEncoder(const char *want);
static void DisplayPace(void *, float);
// O modo ultra leve monta a imagem 30 vezes por segundo e já entrega em 720p; o normal, 60 vezes em 1080p.
static void VideoSize(obs_video_info &v)
{
	v.fps_num = cfg.ultra ? 30 : 60;
	v.output_width = cfg.ultra ? 1280 : BW;
	v.output_height = cfg.ultra ? 720 : BH;
#ifndef _WIN32
	if (const char *q = getenv("BELERO_QUADROS")) v.fps_num = min((int)v.fps_num, max(5, atoi(q))); // máquina de teste sem placa de vídeo
#endif
}
bool EngineStart(HWND notify)
{
	wnd = notify;
	logf_ = _wfopen((dataDir + L"\\log.txt").c_str(), L"w");
	base_set_log_handler(Log, nullptr);
	GuestPage();
	if (!obs_startup(U8(cfg.lang).c_str(), (U8(dataDir) + "/plugin_config").c_str(), nullptr)) return false;
	blog(LOG_INFO, "Belero Stream " VERSAO);
	obs_add_data_path((MotorDir() + "/data/libobs/").c_str());
	obs_audio_info ai{};
	ai.samples_per_sec = 48000;
	ai.speakers = SPEAKERS_STEREO;
	if (!obs_reset_audio(&ai)) return false;
	obs_video_info vi{};
#ifdef _WIN32
	vi.graphics_module = "libobs-d3d11";
#else
	vi.graphics_module = PxGraficos();
#endif
	vi.fps_den = 1;
	vi.base_width = BW;
	vi.base_height = BH;
	VideoSize(vi);
	vi.output_format = VIDEO_FORMAT_NV12;
	vi.gpu_conversion = true;
	vi.colorspace = VIDEO_CS_709;
	vi.range = VIDEO_RANGE_PARTIAL;
	vi.scale_type = OBS_SCALE_BICUBIC;
#ifdef FYW_MEDIR
	if (_wgetenv(L"FYW_AMD")) vi.adapter = _wtoi(_wgetenv(L"FYW_AMD"));
#endif
	ovi = vi;
	if (obs_reset_video(&vi) != OBS_VIDEO_SUCCESS) return false;
#ifdef _WIN32
	// O Elgato Game Capture e outros programas de câmera trazem uma libcef própria. Se ela entrar antes, o nosso navegador não abre mais.
	{
		std::wstring cef = W(MotorDir() + "/core/obs-browser/libcef.dll");
		for (auto &c : cef) if (c == L'/') c = L'\\';
		if (!LoadLibraryExW(cef.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS | LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR)) blog(LOG_WARNING, "Belero: libcef nao carregou, erro %lu", GetLastError());
	}
#endif
	for (const char *m : {"win-capture", "win-dshow", "win-wasapi", "obs-x264", "obs-nvenc", "obs-ffmpeg",
			      "obs-outputs", "rtmp-services", "obs-filters", "obs-text", "image-source"})
		Load(m);
#ifdef _WIN32
	if (!HasEncoder("obs_nvenc_h264_tex")) Load("obs-qsv11"); // sem NVIDIA: a placa da Intel também codifica. A da AMD já vem no obs-ffmpeg
#endif
	LoadWeb();
	if (!InPackage()) LoadPlugins(); // a Microsoft Store não aceita código de fora do pacote
	obs_post_load_modules();

	// A faixa 2 do som é só dos microfones; todo o resto fica fora dela.
	signal_handler_connect(obs_get_signal_handler(), "source_create", [](void *, calldata_t *c) {
		obs_source_t *s = (obs_source_t *)calldata_ptr(c, "source");
		if (s && s != mic && obs_source_get_type(s) == OBS_SOURCE_TYPE_INPUT && strcmp(obs_source_get_id(s), "wasapi_input_capture")) obs_source_set_audio_mixers(s, obs_source_get_audio_mixers(s) & ~2u);
	}, nullptr);
	RegisterCursor();
	RegisterPedal();
	RegisterTroca();
	RegisterArte();
	for (int i = 0; i < 2; i++) {
		screens[i] = obs_source_create("monitor_capture", i ? "Tela 2" : "Tela", nullptr, nullptr);
#ifdef FYW_MEDIR
		if (GI(L"tela_falsa", 0)) {
			obs_source_release(screens[i]);
			obs_data_t *q = obs_data_create();
			obs_data_set_string(q, "file", TestFile("telafalsa.png"));
			if (GI(L"tela_falsa", 0) == 2) { // na gravação do site, o jogo se mexe
				obs_data_set_string(q, "local_file", TestFile("jogo_anda.mp4"));
				obs_data_set_bool(q, "looping", true);
				screens[i] = obs_source_create("ffmpeg_source", "Tela", q, nullptr);
			} else screens[i] = obs_source_create("image_source", "Tela", q, nullptr);
			obs_data_release(q);
		}
#endif
		CursorOn(screens[i]);
		wins[i] = obs_source_create("window_capture", i ? "Janela 2" : "Janela", nullptr, nullptr);
		SoftAdd(screens[i]);
		SoftAdd(wins[i]);
	}
	screen = screens[0];
	winS = wins[0];
	{
		// Nasce desligada: ligada desde já, ela abria sem ajuste e logo abria de novo, uns 4 segundos cada vez.
		obs_data_t *q = obs_data_create();
		obs_data_set_bool(q, "active", false);
		cam = obs_source_create("dshow_input", "Webcam", q, nullptr);
		obs_data_release(q);
		camClosed = true;
	}
#ifdef FYW_MEDIR
	camFallback = GI(L"cam_reduzida", 0); // começa como se a câmera não tivesse aberto na melhor imagem
	if (GI(L"falsa", 0)) {
		obs_source_release(cam);
		obs_data_t *q = obs_data_create();
		obs_data_set_string(q, "file", GI(L"pessoa", 0) ? GI(L"pessoa", 0) == 5 ? TestFile("pessoa_mic.png") : TestFile("pessoa.png") : TestFile("falsa.png"));
		if (GI(L"pessoa", 0) >= 2 && GI(L"pessoa", 0) != 5) {
			obs_data_set_string(q, "local_file", TestFile("anda.mp4"));
			obs_data_set_bool(q, "looping", true);
			cam = obs_source_create("ffmpeg_source", "Webcam", q, nullptr);
		} else cam = obs_source_create("image_source", "Webcam", q, nullptr);
		obs_data_release(q);
	}
#endif
	back = obs_source_create("color_source_v3", "Fundo da pausa", nullptr, nullptr);
	obs_data_t *t = obs_data_create(), *f = obs_data_create();
	obs_data_set_string(f, "face", "Segoe UI");
	obs_data_set_string(f, "style", "Bold");
	obs_data_set_int(f, "size", 160);
	obs_data_set_int(f, "flags", 1);
	obs_data_set_obj(t, "font", f);
	obs_data_set_string(t, "align", "center");
	text = obs_source_create("text_gdiplus_v3", "Aviso da pausa", t, nullptr);
	if (!text) text = obs_source_create("text_gdiplus", "Aviso da pausa", t, nullptr);
	obs_data_release(f);
	obs_data_release(t);
	auto label = [&](const char *name) {
		obs_data_t *d = obs_data_create(), *fo = obs_data_create();
		obs_data_set_string(fo, "face", "Segoe UI Semibold");
		obs_data_set_int(fo, "size", 72);
		obs_data_set_obj(d, "font", fo);
		obs_data_set_int(d, "bk_opacity", 60);
		obs_data_set_int(d, "bk_color", 0);
		obs_source_t *o = obs_source_create("text_gdiplus_v3", name, d, nullptr);
		if (!o) o = obs_source_create("text_gdiplus", name, d, nullptr);
		obs_data_release(fo);
		obs_data_release(d);
		return o;
	};
	titleS = label("Título");
	clockS = label("Contador ao vivo");
	chatS = label("Chat na live");
	if (chatS) {
		obs_data_t *d = obs_data_create(), *fo = obs_data_create();
		obs_data_set_string(fo, "face", "Segoe UI Semibold");
		obs_data_set_int(fo, "size", 34);
		obs_data_set_obj(d, "font", fo);
		obs_data_set_int(d, "bk_opacity", 45);
		obs_data_set_string(d, "valign", "bottom");
		obs_data_set_bool(d, "extents", true);
		obs_data_set_bool(d, "extents_wrap", true);
		obs_data_set_int(d, "extents_cx", 640);
		obs_data_set_int(d, "extents_cy", 420);
		obs_source_update(chatS, d);
		obs_data_release(fo);
		obs_data_release(d);
	}
	if (cam) {
		// Fundo verde e cor vêm antes do recorte da forma.
		greenF = obs_source_create_private("chroma_key_filter_v2", "Fundo verde", nullptr);
		colorF = obs_source_create_private("color_filter_v2", "Cor", nullptr);
		sharpF = obs_source_create_private("sharpness_filter_v2", "Nitidez", nullptr);
		for (obs_source_t *f : {greenF, colorF, sharpF}) if (f) obs_source_filter_add(cam, f);
		ApplyFilters();
		maskF = obs_source_create_private("mask_filter_v2", "Forma", nullptr);
		RegisterBack();
		RegisterMusic();
		// já registrado mais cedo, antes das telas
		backF = obs_source_create_private("fyw_fundo", "Fundo", nullptr);
		if (backF) { obs_source_filter_add(cam, backF); obs_source_set_enabled(backF, cfg.bgMode != 0); }
		RegisterNitido();
		bigF = obs_source_create_private("fyw_nitido", "Webcam em 4K", nullptr);
		if (bigF) { obs_source_filter_add(cam, bigF); obs_source_set_enabled(bigF, cfg.cam4k); }
		if (maskF) obs_source_filter_add(cam, maskF);
	}
	if (cam) {
		// A webcam da prévia do modo estúdio tem a sua própria forma.
		camE = WholeMake(cam, maskF);
		maskE = obs_source_create_private("mask_filter_v2", "Forma da prévia", nullptr);
		if (camE && maskE) obs_source_filter_add(camE, maskE);
		for (int i = 0; i < 2; i++) {
			camV[i] = WholeMake(cam, maskF);
			maskV[i] = obs_source_create_private("mask_filter_v2", i ? "Forma da prévia em pé" : "Forma em pé", nullptr);
			if (camV[i] && maskV[i]) obs_source_filter_add(camV[i], maskV[i]);
		}
	}
	for (int n = 0; n < 4; n++) {
		const int k = n & 1;
		Set &z = sets[n];
		static const char *NM[] = {"Belero", "Belero em pé", "Belero prévia", "Belero prévia em pé"};
		z.sc = obs_scene_create(NM[n]);
		auto add = [&](obs_source_t *o) { return o ? obs_scene_add(z.sc, o) : nullptr; };
		for (int i = 0; i < 2; i++) {
			z.screen[i] = add(screens[i]);
			z.win[i] = add(wins[i]);
			// Monitor grande encolhido para 1080p: o Lanczos deixa as letras nítidas.
			for (auto *q : {z.screen[i], z.win[i]}) if (q) obs_sceneitem_set_scale_filter(q, OBS_SCALE_LANCZOS);
		}
		if (k && cam) z.whole = add(WholeMake(cam, maskF));
		z.cam = add(k ? camV[n > 1] : n ? camE : cam);
		z.title = add(titleS);
		z.clock = add(clockS);
		z.chat = add(chatS);
		z.back = add(back);
		z.text = add(text);
		if (n < 2) TrocaAdd(k, obs_scene_get_source(z.sc));
	}
	ApplyFilters();
	for (auto &i : cfg.items) ItemMake(i);
	obs_set_output_source(0, obs_scene_get_source(sets[0].sc));
	// Nasce já no aparelho escolhido: o microfone padrão não abre à toa quando a pessoa usa outro.
	// Cada som com os seus ajustes: o OBS guarda este mesmo objeto, e dividido entre os dois o aparelho de um entrava no do outro.
	auto born = [](const char *kind, const char *name, const std::wstring &id) {
		obs_data_t *a = obs_data_create();
		obs_data_set_string(a, "device_id", id.empty() ? "default" : U8(id).c_str());
#ifdef FYW_MEDIR
		if (GI(L"falsa", 0)) obs_data_set_string(a, "device_id", "nenhum"); // teste não abre o microfone de verdade
#endif
		obs_source_t *s = obs_source_create(kind, name, a, nullptr);
		obs_data_release(a);
		return s;
	};
	desk = born("wasapi_output_capture", "Som do PC", cfg.deskId);
	mic = born("wasapi_input_capture", "Microfone", cfg.micId);
#ifdef FYW_MEDIR
	if (GI(L"falsa", 0) && GI(L"pessoa", 0) == 2) {
		obs_source_release(mic);
		obs_data_t *q = obs_data_create();
		obs_data_set_string(q, "local_file", TestFile("anda.mp4"));
		obs_data_set_bool(q, "looping", true);
		mic = obs_source_create("ffmpeg_source", "Microfone", q, nullptr);
		obs_data_release(q);
		obs_source_set_audio_mixers(mic, 0x3f);
	}
#endif
	fMic = obs_fader_create(OBS_FADER_CUBIC);
	fDesk = obs_fader_create(OBS_FADER_CUBIC);
	mMic = obs_volmeter_create(OBS_FADER_CUBIC);
	mDesk = obs_volmeter_create(OBS_FADER_CUBIC);
	obs_volmeter_add_callback(mMic, OnMic, nullptr);
	obs_volmeter_add_callback(mDesk, OnDesk, nullptr);
	if (desk) {
		obs_set_output_source(1, desk);
		obs_fader_attach_source(fDesk, desk);
		obs_volmeter_attach_source(mDesk, desk);
	}
	if (mic) {
		noiseF = obs_source_create_private("noise_suppress_filter_v2", "Tirar ruído", nullptr);
		if (noiseF) obs_source_filter_add(mic, noiseF);
		obs_set_output_source(2, mic);
		obs_fader_attach_source(fMic, mic);
		obs_volmeter_attach_source(mMic, mic);
	}
	// Abaixa o som do PC enquanto o microfone fala.
	duckF = desk ? obs_source_create_private("compressor_filter", "Abaixar quando falo", nullptr) : nullptr;
	if (duckF) {
		obs_data_t *d = obs_data_create();
		obs_data_set_double(d, "ratio", 12);
		obs_data_set_double(d, "threshold", -38);
		obs_data_set_int(d, "attack_time", 20);
		obs_data_set_int(d, "release_time", 700);
		obs_data_set_string(d, "sidechain_source", "Microfone");
		obs_source_update(duckF, d);
		obs_data_release(d);
		obs_source_filter_add(desk, duckF);
	}
	ballWnd = notify;
	AppsStart(desk);
	obs_add_main_rendered_callback(BallFrame, nullptr);
	obs_add_main_rendered_callback(ThumbFrame, nullptr);
	obs_add_tick_callback(DisplayPace, nullptr);
	RegisterCounter();
	SndApply(-1);
	SndApply(-2);
	RegisterBig();
	countF = obs_source_create_private("fyw_contador", "Contador", nullptr);
	if (cam && countF) obs_source_filter_add(cam, countF);
	obs_set_audio_monitoring_device("Default", "default");
	for (int t = -3; t <= 0; t++) FiltLoad(t);
	ApplyMonitor();
	ApplyScene(); // também liga a webcam, uma vez só
	ApplyAudio();
	return true;
}

// ---------- prévia ----------
static void Bar(float x, float y, float w, float h)
{
	gs_matrix_push();
	gs_matrix_translate3f(x, y, 0);
	gs_matrix_scale3f(w, h, 1);
	gs_draw_sprite(nullptr, 0, 1, 1);
	gs_matrix_pop();
}
// Contorno e alças da webcam: só na prévia, quem assiste não vê.
// Tudo cai em pontos inteiros da tela e fica dentro da imagem: os quatro lados têm a mesma grossura e nenhum some na borda.
static void Handles(int k, float px, float ox, float oy)
{
	float x, y, w, h;
	if (selEl == E_SHOT ? !ShotRect(k, x, y, w, h) : !ElRect(selEl, k, x, y, w, h)) return;
	const float W = (float)CW_[k], H = (float)CH_[k];
	auto sx = [&](float v, float in) { return ox + roundf((min(W - in * px, max(in * px, v)) - ox) / px) * px; };
	auto sy = [&](float v, float in) { return oy + roundf((min(H - in * px, max(in * px, v)) - oy) / px) * px; };
	const float l = sx(x, 5), r = sx(x + w, 5), t = sy(y, 5), b = sy(y + h, 5);
	if (r - l < 4 * px || b - t < 4 * px) return;
	gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_SOLID);
	const unsigned c = camSelColor;
	// Primeiro uma sombra fina, para o contorno aparecer em cima de qualquer cor; depois o contorno.
	for (int pass = 0; pass < 2; pass++) {
		const float g = pass ? 0 : px, d = px + g, n = 2 * d;
		vec4 v;
		if (pass) vec4_set(&v, (c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f, 1);
		else vec4_set(&v, 0, 0, 0, .55f);
		gs_effect_set_vec4(gs_effect_get_param_by_name(e, "color"), &v);
		while (gs_effect_loop(e, "Solid")) {
			Bar(l - d, t - d, r - l + n, n); Bar(l - d, b - d, r - l + n, n);
			Bar(l - d, t + d, n, b - t - n); Bar(r - d, t + d, n, b - t - n);
			const float q = 6 * px + g;
			for (int i = 0; i < 4; i++) Bar(sx(i & 1 ? x + w : x, 10) - q, sy(i & 2 ? y + h : y, 10) - q, 2 * q, 2 * q);
			// No meio de cada lado: puxar corta.
			if (selEl != E_SHOT && ElCut(selEl, k)) {
				const float u = 13 * px + g, z = 3 * px + g, mx = sx((l + r) / 2, 0), my = sy((t + b) / 2, 0);
				if (r - l > 78 * px) { Bar(mx - u, t - z, 2 * u, 2 * z); Bar(mx - u, b - z, 2 * u, 2 * z); }
				if (b - t > 78 * px) { Bar(l - z, my - u, 2 * z, 2 * u); Bar(r - z, my - u, 2 * z, 2 * u); }
			}
		}
	}
}
// Só a webcam, preenchendo a janelinha.
static void DrawCam(int px, int py, uint32_t cx, uint32_t cy, const float *c, obs_source_t *from = nullptr)
{
	float w = cam ? (float)obs_source_get_width(cam) : 0, h = cam ? (float)obs_source_get_height(cam) : 0;
	if (w < 1 || h < 1 || !cy) return;
	const float r = cx / (float)cy * CutH(c) / CutW(c); // formato antes do corte
	float vw = min(w, h * r), vh = min(h, w / r), l = (w - vw) / 2, t = (h - vh) / 2;
	l += vw * c[cfg.mirror ? 2 : 0]; t += vh * c[1]; vw *= CutW(c); vh *= CutH(c);
	gs_viewport_push();
	gs_projection_push();
	if (cfg.mirror) gs_ortho(l + vw, l, t, t + vh, -100, 100);
	else gs_ortho(l, l + vw, t, t + vh, -100, 100);
	gs_set_viewport(px, py, cx, cy);
	gs_cull_mode cull = gs_get_cull_mode();
	gs_set_cull_mode(GS_NEITHER);
	obs_source_video_render(from ? from : cam);
	gs_set_cull_mode(cull);
	gs_projection_pop();
	gs_viewport_pop();
}
static std::mutex ballMx;
static std::atomic<int> ballW{0}, ballH{0};
static std::atomic<bool> ballWait{false};
static std::vector<unsigned char> ballPx;
static int ballPw, ballPh;
struct BallP { std::shared_ptr<obs_source_t> s; float x, y, w, h, c[4]; }; // sem s: a própria webcam
static std::vector<BallP> ballPs; // de trás para a frente
static float ballM[4] = {0, 0, 1, 1};
void BallAround(int k, float m[4])
{
	float X, Y, W, H, x, y, w, h;
	CamRect(k, X, Y, W, H);
	std::vector<BallP> v;
	m[0] = m[1] = 0; m[2] = 1; m[3] = H / W;
	if (cfg.scene == 0 && !(k && SplitOn())) for (int e : CamWith(k, false)) {
		const float *c = ElCut(e, k);
		BallP p{nullptr, 0, 0, 1, H / W, {}};
		if (c) memcpy(p.c, c, sizeof p.c);
		if (e) {
			obs_source_t *s = ElSrc(e);
			if (!s || !ElRect(e, k, x, y, w, h) || !(s = obs_source_get_ref(s))) continue;
			p.s = std::shared_ptr<obs_source_t>(s, obs_source_release);
			p.x = (x - X) / W; p.y = (y - Y) / W; p.w = w / W; p.h = h / W;
			m[0] = min(m[0], p.x); m[1] = min(m[1], p.y); m[2] = max(m[2], p.x + p.w); m[3] = max(m[3], p.y + p.h);
		}
		v.push_back(p);
	}
	if (v.empty()) { v.push_back({nullptr, 0, 0, 1, H / W, {}}); memcpy(v[0].c, CamCut(k), sizeof v[0].c); }
	std::lock_guard<std::mutex> g(ballMx);
	ballPs.swap(v);
	memcpy(ballM, m, sizeof ballM);
}
static void DrawBall(int cx, int cy)
{
	std::vector<BallP> v;
	float m[4];
	{ std::lock_guard<std::mutex> g(ballMx); v = ballPs; memcpy(m, ballM, sizeof m); }
	const float u = cx / (m[2] - m[0]);
	for (auto &p : v) {
		const int x = (int)lroundf((p.x - m[0]) * u), y = (int)lroundf((p.y - m[1]) * u), w = max(1, (int)lroundf(p.w * u)), h = max(1, (int)lroundf(p.h * u));
		if (!p.s) { DrawCam(x, y, w, h, p.c); continue; }
		const float sw = (float)obs_source_get_width(p.s.get()), sh = (float)obs_source_get_height(p.s.get());
		if (sw < 1 || sh < 1) continue;
		gs_projection_push();
		gs_ortho(0, (float)cx, 0, (float)cy, -100, 100);
		gs_blend_state_push();
		gs_reset_blend_state();
		gs_matrix_push();
		gs_matrix_identity();
		gs_matrix_translate3f((float)x, (float)y, 0);
		gs_matrix_scale3f(w / (sw * CutW(p.c)), h / (sh * CutH(p.c)), 1);
		gs_matrix_translate3f(-p.c[0] * sw, -p.c[1] * sh, 0);
		const gs_rect box{x, y, w, h};
		gs_set_scissor_rect(&box);
		obs_source_video_render(p.s.get());
		gs_set_scissor_rect(nullptr);
		gs_matrix_pop();
		gs_blend_state_pop();
		gs_projection_pop();
	}
}
static void BallFrame(void *)
{
	static gs_texrender_t *tr;
	static gs_stagesurf_t *st;
	static int sw, sh, n;
	static bool full;
	int w = ballW, h = ballH;
	if (!w || !h) {
		if (tr) { gs_texrender_destroy(tr); tr = nullptr; }
		if (st) { gs_stagesurface_destroy(st); st = nullptr; sw = sh = 0; }
		full = false;
		return;
	}
	if (n++ & 1) return; // 30 por segundo bastam
	if (st && full && !ballWait) {
		uint8_t *p;
		uint32_t line;
		if (gs_stagesurface_map(st, &p, &line)) {
			{
				std::lock_guard<std::mutex> g(ballMx);
				ballPx.resize((size_t)sw * sh * 4);
				for (int y = 0; y < sh; y++) memcpy(&ballPx[(size_t)y * sw * 4], p + (size_t)y * line, (size_t)sw * 4);
				ballPw = sw;
				ballPh = sh;
			}
			gs_stagesurface_unmap(st);
			ballWait = true;
			PostMessageW(ballWnd, WM_BALL, 0, 0);
		}
		full = false;
	}
	if (sw != w || sh != h) {
		if (st) gs_stagesurface_destroy(st);
		st = gs_stagesurface_create(w, h, GS_BGRA);
		sw = w;
		sh = h;
		full = false;
	}
	if (full || !st || !cam || !obs_source_get_width(cam)) return;
	if (!tr) tr = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
	gs_texrender_reset(tr);
	if (!gs_texrender_begin(tr, w, h)) return;
	vec4 zero;
	vec4_zero(&zero);
	gs_clear(GS_CLEAR_COLOR, &zero, 0, 0);
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
	DrawBall(w, h);
	gs_blend_state_pop();
	gs_texrender_end(tr);
	gs_stage_texture(st, gs_texrender_get_texture(tr));
	full = true;
}
// As miniaturas das cenas: uma foto pequena por pedido, só na memória.
static int thumbWant = -1, thumbTag; // com ballMx, junto com a fonte segurada
static obs_source_t *thumbSrc;
static std::vector<unsigned char> thumbPx;
static int thumbGot = -1, thumbGotTag, thumbW, thumbH;
static void ThumbFrame(void *)
{
	static gs_texrender_t *tr;
	static gs_stagesurf_t *st;
	static int now = -1, sw, sh, age, tag;
	if (now >= 0) { // a foto pedida no quadro de antes já chegou na memória
		if (++age < 3) return;
		uint8_t *p;
		uint32_t line;
		if (gs_stagesurface_map(st, &p, &line)) {
			std::lock_guard<std::mutex> g(ballMx);
			thumbPx.resize((size_t)sw * sh * 4);
			for (int y = 0; y < sh; y++) memcpy(&thumbPx[(size_t)y * sw * 4], p + (size_t)y * line, (size_t)sw * 4);
			thumbW = sw; thumbH = sh; thumbGot = now; thumbGotTag = tag;
			gs_stagesurface_unmap(st);
		}
		now = -1;
		return;
	}
	int want;
	obs_source_t *src;
	{
		std::lock_guard<std::mutex> g(ballMx);
		want = thumbWant; tag = thumbTag; src = thumbSrc;
		thumbWant = -1; thumbSrc = nullptr;
	}
	if (want < 0 || !src) return;
	struct Drop { obs_source_t *s; ~Drop() { obs_source_release(s); } } drop{src};
	const int k = want & 1, what = want >> 1, w = k ? 162 : 288, h = k ? 288 : 162;
	obs_source_t *one = what ? src : nullptr;
	const float ow = one ? (float)obs_source_get_width(one) : (float)CW_[k], oh = one ? (float)obs_source_get_height(one) : (float)CH_[k];
	if (ow < 2 || oh < 2) return;
	if (sw != w || sh != h) {
		if (st) gs_stagesurface_destroy(st);
		st = gs_stagesurface_create(w, h, GS_BGRA);
		sw = w; sh = h;
	}
	if (!tr) tr = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
	gs_texrender_reset(tr);
	if (!st || !gs_texrender_begin(tr, w, h)) return;
	vec4 zero;
	vec4_zero(&zero);
	gs_clear(GS_CLEAR_COLOR, &zero, 0, 0);
	const float z = one ? max(w / ow, h / oh) : w / ow, vw = w / z, vh = h / z; // a câmera e a tela enchem a foto; o que sobra fica fora
	gs_ortho((ow - vw) / 2, (ow + vw) / 2, (oh - vh) / 2, (oh + vh) / 2, -100, 100);
	gs_blend_state_push();
	gs_reset_blend_state();
	obs_source_video_render(src);
	gs_blend_state_pop();
	gs_texrender_end(tr);
	gs_stage_texture(st, gs_texrender_get_texture(tr));
	now = want;
	age = 0;
}
// A fonte vai segurada: se a webcam for trocada antes da foto, o motor não desenha uma que já foi embora.
void ThumbAsk(int what, int k, int tag)
{
	obs_source_t *s = what == 1 ? cam : what == 2 ? obs_sceneitem_get_source(sets[k].screen[0]) : obs_scene_get_source(sets[k].sc);
	s = s ? obs_source_get_ref(s) : nullptr;
	std::unique_lock<std::mutex> g(ballMx);
	std::swap(s, thumbSrc);
	thumbWant = thumbSrc ? what * 2 + k : -1;
	thumbTag = tag;
	g.unlock();
	if (s) obs_source_release(s);
}
bool ThumbGet(int &what, int &k, int &tag, std::vector<unsigned char> &px, int &w, int &h)
{
	std::lock_guard<std::mutex> g(ballMx);
	if (thumbGot < 0) return false;
	what = thumbGot >> 1; k = thumbGot & 1; tag = thumbGotTag;
	thumbGot = -1;
	px = thumbPx; w = thumbW; h = thumbH;
	return true;
}
void BallSet(bool on, int w, int h)
{
	static bool was;
	if (on != was && cam) {
		was = on;
		if (on) obs_source_inc_showing(cam); else obs_source_dec_showing(cam);
	}
	if (!on) { std::vector<BallP> v; std::lock_guard<std::mutex> g(ballMx); ballPs.swap(v); }
	ballW = on ? w : 0;
	ballH = on ? h : 0;
}
bool BallGet(std::vector<unsigned char> &px, int &w, int &h)
{
	std::lock_guard<std::mutex> g(ballMx);
	ballWait = false;
	if (ballPx.empty()) return false;
	px = ballPx;
	w = ballPw;
	h = ballPh;
	return true;
}
// Cadeado no cantinho da webcam trancada: só na prévia, quem assiste não vê.
static std::mutex lockMx;
static std::vector<unsigned char> lockPx;
static int lockN;
static bool lockNew;
static gs_texture_t *lockTex;
void LockIcon(const std::vector<unsigned char> &px, int n)
{
	std::lock_guard<std::mutex> g(lockMx);
	lockPx = px;
	lockN = n;
	lockNew = true;
}
// Na redonda, o canto do retângulo fica fora da imagem: o cadeado vai para a borda do círculo.
void LockSpot(float x, float y, float w, float h, float s, float &lx, float &ly)
{
	bool r = cfg.shape == SHAPE_ROUND || cfg.shape == SHAPE_HEX;
	lx = r ? x + w * .85f - s / 2 : x + w - s * 1.35f;
	ly = r ? y + h * .85f - s / 2 : y + h - s * 1.35f;
	if (cfg.shape >= SHAPE_TALL && cfg.cornK[cfg.shape - SHAPE_TALL][2]) { const float d = cfg.cornN[cfg.shape - SHAPE_TALL][2] * min(w, h) / 250; lx -= d; ly -= d; }
}
static void DrawLock(int k, float px)
{
	std::lock_guard<std::mutex> g(lockMx);
	if (lockNew) {
		gs_texture_destroy(lockTex);
		const uint8_t *d = lockPx.data();
		lockTex = gs_texture_create(lockN, lockN, GS_BGRA, 1, &d, 0);
		lockNew = false;
	}
	float x, y, w, h, lx, ly;
	if (!lockTex || !ElRect(0, k, x, y, w, h)) return;
	float s = min(lockN * px, min(w, h) * .4f);
	LockSpot(x, y, w, h, s, lx, ly);
	gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	gs_effect_set_texture(gs_effect_get_param_by_name(e, "image"), lockTex);
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
	gs_matrix_push();
	gs_matrix_translate3f(lx, ly, 0);
	gs_matrix_scale3f(s / lockN, s / lockN, 1);
	while (gs_effect_loop(e, "Draw")) gs_draw_sprite(lockTex, 0, lockN, lockN);
	gs_matrix_pop();
	gs_blend_state_pop();
}
// Aviso embaixo da frase da pausa: só na prévia.
static std::vector<unsigned char> hintPx;
static int hintW, hintH;
static bool hintNew;
static std::atomic<bool> hintOn{false};
static gs_texture_t *hintTex;
void HintIcon(const std::vector<unsigned char> &px, int w, int h)
{
	std::lock_guard<std::mutex> g(lockMx);
	hintPx = px;
	hintW = w; hintH = h;
	hintNew = true;
}
void HintShow(bool on) { hintOn = on; }
static void DrawHint(int k, float px)
{
	std::lock_guard<std::mutex> g(lockMx);
	if (hintNew) {
		gs_texture_destroy(hintTex);
		const uint8_t *d = hintPx.data();
		hintTex = gs_texture_create(hintW, hintH, GS_BGRA, 1, &d, 0);
		hintNew = false;
	}
	if (!hintTex) return;
	const float s = min(px, CW_[k] * .92f / hintW), w = hintW * s, h = hintH * s;
	gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	gs_effect_set_texture(gs_effect_get_param_by_name(e, "image"), hintTex);
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
	gs_matrix_push();
	gs_matrix_translate3f((CW_[k] - w) / 2, min(CH_[k] * .72f, CH_[k] - h * 1.3f), 0);
	gs_matrix_scale3f(s, s, 1);
	while (gs_effect_loop(e, "Draw")) gs_draw_sprite(hintTex, 0, hintW, hintH);
	gs_matrix_pop();
	gs_blend_state_pop();
}
static std::mutex coverMx;
static std::vector<CoverBox> coverR;
static RECT coverMon;
void CoverSet(const std::vector<CoverBox> &r, const RECT &mon)
{
	std::lock_guard<std::mutex> g(coverMx);
	coverR = r;
	coverMon = mon;
#ifdef FYW_MEDIR
	if (GI(L"tampa", 0) && cfg.preSoft) { coverMon = {0, 0, 1920, 1080}; coverR = {{{900, 120, 1800, 620}, 22}, {{1200, 700, 1500, 1000}, 22}}; } // teste: finge que as prévias estão aqui
#endif
}
// Um pedaço da fonte, bem desfocado: encolhe pela metade várias vezes e volta crescendo, que é leve e sai liso.
static bool DrawSoft(obs_source_t *src, float sx, float sy, float sw, float sh, float x, float y, float w, float h)
{
	static gs_texrender_t *down[6], *up[6];
	uint32_t tw[6], th[6];
	int n = 0;
	for (float a = sw / 2, c = sh / 2; n < 6; n++, a /= 2, c /= 2) {
		tw[n] = max(2, (int)lroundf(a)); th[n] = max(2, (int)lroundf(c));
		if (n && min(tw[n], th[n]) < 9) break;
	}
	if (n < 2) return false;
	gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	auto in = [&](gs_texrender_t *&t, int i) {
		if (!t) t = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
		gs_texrender_reset(t);
		if (!gs_texrender_begin(t, tw[i], th[i])) return false;
		vec4 zero;
		vec4_zero(&zero);
		gs_clear(GS_CLEAR_COLOR, &zero, 0, 0);
		return true;
	};
	auto copy = [&](gs_texture_t *t, uint32_t a, uint32_t c) {
		gs_effect_set_texture(gs_effect_get_param_by_name(e, "image"), t);
		while (gs_effect_loop(e, "Draw")) gs_draw_sprite(t, 0, a, c);
	};
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_ZERO);
	bool ok = in(down[0], 0);
	if (ok) {
		gs_ortho(sx, sx + sw, sy, sy + sh, -100, 100);
		obs_source_video_render(src);
		gs_texrender_end(down[0]);
	}
	gs_texture_t *t = ok ? gs_texrender_get_texture(down[0]) : nullptr;
	for (int i = 1; i < 2 * n - 1 && t && ok; i++) { // desce até o menor e sobe de volta
		const int q = i < n ? i : 2 * n - 2 - i;
		gs_texrender_t *&to = i < n ? down[q] : up[q];
		if (!(ok = in(to, q))) break;
		gs_ortho(0, (float)tw[q], 0, (float)th[q], -100, 100);
		copy(t, tw[q], th[q]);
		gs_texrender_end(to);
		t = gs_texrender_get_texture(to);
	}
	ok = ok && t;
	if (ok) {
		gs_matrix_push();
		gs_matrix_translate3f(x, y, 0);
		gs_matrix_scale3f(w, h, 1);
		copy(t, 1, 1);
		gs_matrix_pop();
	}
	gs_blend_state_pop();
	return ok;
}
// Um círculo cheio, para arredondar os cantos do desfoque.
static gs_texture_t *CoverCorner(int n)
{
	static std::map<int, gs_texture_t *> made;
	if (auto i = made.find(n); i != made.end()) return i->second;
	if (made.size() > 12) { for (auto &i : made) gs_texture_destroy(i.second); made.clear(); }
	const int d2 = 2 * n;
	std::vector<unsigned> px((size_t)d2 * d2);
	for (int y = 0; y < d2; y++) for (int x = 0; x < d2; x++) {
		const float X = n - x - .5f, Y = n - y - .5f;
		px[(size_t)y * d2 + x] = (unsigned)lroundf(255 * min(1.f, max(0.f, n - sqrtf(X * X + Y * Y) + .5f))) * 0x01010101u;
	}
	const uint8_t *d = (const uint8_t *)px.data();
	return made[n] = gs_texture_create(d2, d2, GS_BGRA, 1, &d, 0);
}
// Com o app à mostra, a tela capturada traz a própria prévia. Aqui ela aparece desfocada, e a webcam volta por cima.
static void DrawCover(int k, bool air)
{
	Set &t = air ? sets[k] : Ed(k);
	const int sl = air ? liveSlot : edSlot;
	if (air && studio && liveSlot != edSlot) return; // outra tela: o recorte guardado é o da prévia
	obs_sceneitem_t *scr = t.screen[sl];
	std::lock_guard<std::mutex> g(coverMx);
	if (coverR.empty() || !scr || !obs_sceneitem_visible(scr)) return;
	float sw = (float)obs_source_get_width(screen), sh = (float)obs_source_get_height(screen), mw = (float)(coverMon.right - coverMon.left), mh = (float)(coverMon.bottom - coverMon.top);
	if (sw < 1 || sh < 1 || mw < 1 || mh < 1) return;
	matrix4 m;
	obs_sceneitem_get_draw_transform(scr, &m);
	obs_sceneitem_crop sc;
	obs_sceneitem_get_crop(scr, &sc);
	gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_SOLID), *img = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	gs_eparam_t *color = gs_effect_get_param_by_name(e, "color"), *image = gs_effect_get_param_by_name(img, "image");
	static gs_texrender_t *whole;
	if (!whole) whole = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
	for (const CoverBox &b : coverR) {
		// O lugar inteiro da prévia na fonte e, dele, a parte que aparece na cena.
		const float fx = (b.r.left - coverMon.left) * sw / mw - sc.left, fy = (b.r.top - coverMon.top) * sh / mh - sc.top;
		const float gx = (b.r.right - coverMon.left) * sw / mw - sc.left, gy = (b.r.bottom - coverMon.top) * sh / mh - sc.top;
		const float x0 = max(0.f, fx), y0 = max(0.f, fy), x1 = min(sw - sc.right - sc.left, gx), y1 = min(sh - sc.bottom - sc.top, gy);
		if (x1 <= x0 || y1 <= y0) continue;
		const float w = (x1 - x0) * m.x.x, h = (y1 - y0) * m.y.y;
		if (w < 1 || h < 1) continue;
		// Montado à parte, para os cantos saírem lisos e com a mesma curva da prévia.
		gs_texrender_reset(whole);
		if (!gs_texrender_begin(whole, (uint32_t)ceilf(w), (uint32_t)ceilf(h))) continue;
		gs_ortho(0, w, 0, h, -100, 100);
		const bool soft = DrawSoft(screen, x0 + sc.left, y0 + sc.top, x1 - x0, y1 - y0, 0, 0, w, h);
		vec4 v;
		vec4_set(&v, .055f, .06f, .075f, soft ? .2f : 1.f); // um pouco mais escuro a cada volta: a prévia dentro da prévia se apaga em vez de se repetir
		gs_effect_set_vec4(color, &v);
		gs_blend_state_push();
		gs_blend_function(GS_BLEND_SRCALPHA, GS_BLEND_INVSRCALPHA);
		while (gs_effect_loop(e, "Solid")) Bar(0, 0, w, h);
		v.w = 1;
		gs_effect_set_vec4(color, &v);
		gs_blend_function_separate(GS_BLEND_ZERO, GS_BLEND_ONE, GS_BLEND_ONE, GS_BLEND_ZERO); // daqui em diante, tudo opaco
		while (gs_effect_loop(e, "Solid")) Bar(0, 0, w, h);
		const float rx = min(b.rad * sw / mw * m.x.x, (gx - fx) * m.x.x / 2), ry = min(b.rad * sh / mh * m.y.y, (gy - fy) * m.y.y / 2);
		gs_texture_t *q = max(rx, ry) >= 1 ? CoverCorner((int)lroundf(max(rx, ry))) : nullptr;
		gs_blend_function(GS_BLEND_ZERO, GS_BLEND_SRCALPHA);
		for (int i = 0; i < 4 && q; i++) {
			gs_effect_set_texture(image, q);
			gs_matrix_push();
			gs_matrix_translate3f(i & 1 ? (gx - x0) * m.x.x - rx : (fx - x0) * m.x.x, i & 2 ? (gy - y0) * m.y.y - ry : (fy - y0) * m.y.y, 0);
			const uint32_t n = gs_texture_get_width(q) / 2;
			gs_matrix_scale3f(rx / n, ry / n, 1);
			while (gs_effect_loop(img, "Draw")) gs_draw_sprite_subregion(q, 0, i & 1 ? n : 0, i & 2 ? n : 0, n, n);
			gs_matrix_pop();
		}
		gs_blend_state_pop();
		gs_texrender_end(whole);
		gs_texture_t *all = gs_texrender_get_texture(whole);
		if (!all) continue;
		gs_effect_set_texture(image, all);
		gs_blend_state_push();
		gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
		gs_matrix_push();
		gs_matrix_translate3f(m.t.x + x0 * m.x.x, m.t.y + y0 * m.y.y, 0);
		gs_matrix_scale3f(w, h, 1);
		while (gs_effect_loop(img, "Draw")) gs_draw_sprite(all, 0, 1, 1);
		gs_matrix_pop();
		gs_blend_state_pop();
	}
	// A frase da pausa fica por cima da tampa, como fica para quem assiste.
	if (t.text && obs_sceneitem_visible(t.text)) {
		obs_sceneitem_get_draw_transform(t.text, &m);
		gs_matrix_push();
		gs_matrix_mul(&m);
		obs_source_video_render(obs_sceneitem_get_source(t.text));
		gs_matrix_pop();
	}
	for (int i = 0; i < 4; i++) if (CamCut(k)[i] > 0) return;
	if (!t.cam || !obs_sceneitem_visible(t.cam)) return;
	obs_sceneitem_crop c;
	obs_sceneitem_get_crop(t.cam, &c);
	obs_sceneitem_get_draw_transform(t.cam, &m);
	gs_matrix_push();
	gs_matrix_mul(&m);
	gs_matrix_translate3f(-(float)c.left, -(float)c.top, 0);
	gs_cull_mode cu = gs_get_cull_mode();
	gs_set_cull_mode(GS_NEITHER);
	obs_source_video_render(obs_sceneitem_get_source(t.cam));
	gs_set_cull_mode(cu);
	gs_matrix_pop();
}
static void Docks(int k, float px)
{
	const DockBox a = dockMe[k], b = dockTo[k];
	if (a.w <= 0) return;
	const unsigned c = camSelColor;
	gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_SOLID);
	for (const DockBox *q : {&b, &a}) {
		if (q->w <= 0) continue;
		const float t = 3 * px;
		vec4 v;
		vec4_set(&v, (c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f, q == &a ? .35f : .12f);
		gs_effect_set_vec4(gs_effect_get_param_by_name(e, "color"), &v);
		while (gs_effect_loop(e, "Solid")) Bar(q->x, q->y, q->w, q->h);
		v.w = q == &a ? 1.f : .7f;
		gs_effect_set_vec4(gs_effect_get_param_by_name(e, "color"), &v);
		while (gs_effect_loop(e, "Solid")) { Bar(q->x, q->y, q->w, t); Bar(q->x, q->y + q->h - t, q->w, t); Bar(q->x, q->y, t, q->h); Bar(q->x + q->w - t, q->y, t, q->h); }
	}
}
static void Guides(int k, float px)
{
	Docks(k, px);
	float x = guideX[k], y = guideY[k];
	if (x < 0 && y < 0) return;
	vec4 v;
	vec4_set(&v, 1, .23f, .48f, 1);
	gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_SOLID);
	gs_effect_set_vec4(gs_effect_get_param_by_name(e, "color"), &v);
	const float t = 1.5f * px;
	while (gs_effect_loop(e, "Solid")) {
		if (x >= 0) Bar(min(CW_[k] - t, max(0.f, x - t / 2)), 0, max(1.f, t), (float)CH_[k]);
		if (y >= 0) Bar(0, min(CH_[k] - t, max(0.f, y - t / 2)), (float)CW_[k], max(1.f, t));
	}
}
// Os cantos redondos da prévia. O recorte de janela do Windows deixava eles em degraus.
struct Round { int r = 0; unsigned c[4] = {}; bool fresh = false; gs_texture_t *t[4] = {}; };
static Round rounds[7];
static std::mutex roundMx;
static std::atomic<int> drawn[7];
static ULONGLONG shownAt[7];
void DisplayRound(int k, int r, const unsigned c[4])
{
	std::lock_guard<std::mutex> g(roundMx);
	Round &q = rounds[k];
	if (q.r == r && (!r || !memcmp(q.c, c, sizeof q.c))) return;
	q.r = r;
	if (r) memcpy(q.c, c, sizeof q.c);
	q.fresh = true;
}
bool DisplayFresh(int k) { return drawn[k] >= 2 || GetTickCount64() - shownAt[k] > 150; }
// No fundo escuro, um fio claro em volta: sem ele, cena preta some no preto. Só na prévia; não vai para a live.
static float RimOf(unsigned c) { return (c >> 16 & 255) + (c >> 8 & 255) + (c & 255) < 150 ? .2f : 0.f; }
static void DrawRound(int k, uint32_t cx, uint32_t cy)
{
	std::lock_guard<std::mutex> g(roundMx);
	Round &q = rounds[k];
	if (q.fresh) {
		q.fresh = false;
		for (auto &t : q.t) { gs_texture_destroy(t); t = nullptr; }
		std::vector<unsigned> px((size_t)q.r * q.r);
		for (int i = 0; i < 4 && q.r; i++) {
			for (int y = 0; y < q.r; y++) for (int x = 0; x < q.r; x++) {
				const float X = i & 1 ? x + .5f : q.r - x - .5f, Y = i & 2 ? y + .5f : q.r - y - .5f;
				const float a = min(1.f, max(0.f, sqrtf(X * X + Y * Y) - q.r + .5f));
				const float l = RimOf(q.c[i]) * min(1.f, max(0.f, sqrtf(X * X + Y * Y) - q.r + 1.5f)) * (1 - a);
				auto p = [&](int s) { return (unsigned)lroundf((q.c[i] >> s & 255) * a + 255 * l) << s; };
				px[(size_t)y * q.r + x] = (unsigned)lroundf(255 * (a + l)) << 24 | p(16) | p(8) | p(0);
			}
			const uint8_t *d = (const uint8_t *)px.data();
			q.t[i] = gs_texture_create(q.r, q.r, GS_BGRA, 1, &d, 0);
		}
	}
	if (!q.r) return;
	gs_viewport_push();
	gs_projection_push();
	gs_ortho(0, (float)cx, 0, (float)cy, -100, 100);
	gs_set_viewport(0, 0, cx, cy);
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
	gs_effect_t *e = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	for (int i = 0; i < 4; i++) if (q.t[i]) {
		gs_effect_set_texture(gs_effect_get_param_by_name(e, "image"), q.t[i]);
		gs_matrix_push();
		gs_matrix_translate3f(i & 1 ? (float)cx - q.r : 0.f, i & 2 ? (float)cy - q.r : 0.f, 0);
		while (gs_effect_loop(e, "Draw")) gs_draw_sprite(q.t[i], 0, q.r, q.r);
		gs_matrix_pop();
	}
	if (const float l = RimOf(q.c[0]); l > 0 && (int)cx > 2 * q.r && (int)cy > 2 * q.r) {
		const float R = (float)q.r, W = (float)cx, H = (float)cy;
		vec4 v;
		vec4_set(&v, l, l, l, l);
		gs_effect_t *s = obs_get_base_effect(OBS_EFFECT_SOLID);
		gs_effect_set_vec4(gs_effect_get_param_by_name(s, "color"), &v);
		while (gs_effect_loop(s, "Solid")) { Bar(R, 0, W - 2 * R, 1); Bar(R, H - 1, W - 2 * R, 1); Bar(0, R, 1, H - 2 * R); Bar(W - 1, R, 1, H - 2 * R); }
	}
	gs_blend_state_pop();
	gs_projection_pop();
	gs_viewport_pop();
}
static void DrawIn(void *p, uint32_t cx, uint32_t cy);
static void Draw(void *p, uint32_t cx, uint32_t cy)
{
	const int k = (int)(intptr_t)p;
	DrawIn(p, cx, cy);
	if (k >= 0 && k < 7) { DrawRound(k, cx, cy); drawn[k]++; }
}
// A imagem da live diminuída para o tamanho da prévia: o jeito comum mistura os pontos e deixa as letras e os rostos macios demais.
static void DrawMain(float s)
{
	gs_texture_t *t = obs_get_main_texture();
	gs_effect_t *e = s < .97f && s >= .5f ? obs_get_base_effect(OBS_EFFECT_LANCZOS) : nullptr;
	if (!t || !e) { obs_render_main_texture(); return; }
	const uint32_t w = gs_texture_get_width(t), h = gs_texture_get_height(t);
	vec2 d, i;
	vec2_set(&d, (float)w, (float)h);
	vec2_set(&i, 1.f / w, 1.f / h);
	if (auto *q = gs_effect_get_param_by_name(e, "base_dimension")) gs_effect_set_vec2(q, &d);
	if (auto *q = gs_effect_get_param_by_name(e, "base_dimension_i")) gs_effect_set_vec2(q, &i);
	const bool was = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(true);
	gs_effect_set_texture_srgb(gs_effect_get_param_by_name(e, "image"), t);
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_ZERO);
	while (gs_effect_loop(e, "Draw")) gs_draw_sprite(t, 0, w, h);
	gs_blend_state_pop();
	gs_enable_framebuffer_srgb(was);
}
static void DrawIn(void *p, uint32_t cx, uint32_t cy)
{
	int k = (int)(intptr_t)p;
	// A câmera inteira, sem corte nem forma: o painel da live.
	if (k == 6) { static const float whole[4] = {}; if (cam && cx && cy) DrawCam(0, 0, cx, cy, whole, sets[1].whole ? obs_sceneitem_get_source(sets[1].whole) : nullptr); return; } // sem a forma
	const bool air = k > 3, mini = k == 2 || air; // só mostra, não dá para mexer
	if (air) k -= 4;
	else if (mini) k = 0;
	int W = CW_[k], H = CH_[k];
	float s = min(cx / (float)W, cy / (float)H);
	int w = (int)(W * s), h = (int)(H * s);
	// Sobra de arredondamento não pode virar uma linha preta na borda.
	if ((int)cx - w <= 2) w = cx;
	if ((int)cy - h <= 2) h = cy;
	gs_viewport_push();
	gs_projection_push();
	const float z = mini ? 1.f : max(1.f, pvZ[k].load()), zx = z > 1 ? pvX[k] * W : 0, zy = z > 1 ? pvY[k] * H : 0;
	gs_ortho(zx, zx + W / z, zy, zy + H / z, -100, 100);
	s *= z;
	gs_set_viewport(((int)cx - w) / 2, ((int)cy - h) / 2, w, h);
	// De perto, a cena é desenhada de novo no tamanho da prévia, para aparecer nítida.
	if (k || z > 1 || (studio && !mini)) obs_source_video_render(obs_scene_get_source((mini ? sets[k] : Ed(k)).sc));
	else if (mini) obs_render_main_texture();
	else DrawMain(s);
	std::lock_guard<std::recursive_mutex> g(itemsMx);
	DrawCover(k, mini);
	if (!mini && camSel == k && (selEl == E_SHOT || ElSeen(selEl)) && !ElFixed(selEl, k)) Handles(k, 1 / s, zx, zy);
	if (!mini && ElFixed(0, k) && ElShown(0)) DrawLock(k, 1 / s);
	if (!mini && hintOn) DrawHint(k, 1 / s);
	if (!mini) Guides(k, 1 / s);
	gs_projection_pop();
	gs_viewport_pop();
}
void DisplayCreate(int k, HWND h)
{
	RECT r;
	GetClientRect(h, &r);
	gs_init_data d{};
#ifdef _WIN32
	d.window.hwnd = h;
#else
	if (!PxTela(h, d.window)) return;
#endif
	d.cx = max<LONG>(r.right, 1);
	d.cy = max<LONG>(r.bottom, 1);
	d.format = GS_BGRA;
	d.zsformat = GS_ZS_NONE;
	display[k] = obs_display_create(&d, 0);
	if (!display[k]) return;
	obs_display_set_enabled(display[k], false);
	obs_display_add_draw_callback(display[k], Draw, (void *)(intptr_t)k);
}
void DisplayResize(int k, int w, int h)
{
	if (display[k]) obs_display_resize(display[k], max(w, 1), max(h, 1));
}
// No ultra leve, a prévia mostra 10 quadros por segundo. A live e a gravação continuam em 30.
static std::atomic<bool> dispOn[7];
static void DisplayPace(void *, float)
{
	static int n;
	static bool was;
	const bool slow = cfg.ultra;
	if (!slow && !was) return;
	was = slow;
	n = (n + 1) % 3;
	for (int k = 0; k < 7; k++) if (display[k] && dispOn[k]) obs_display_set_enabled(display[k], !slow || !n || drawn[k] < 3);
}
void DisplayShow(int k, bool on)
{
	static bool cur[7];
	if (!display[k] || cur[k] == on) return;
	cur[k] = on;
	drawn[k] = 0;
	shownAt[k] = GetTickCount64();
	dispOn[k] = on;
	obs_display_set_enabled(display[k], on);
	if (k != 1 && k != 5) return;
	if (on) obs_source_inc_showing(obs_scene_get_source(sets[1].sc));
	else obs_source_dec_showing(obs_scene_get_source(sets[1].sc));
}
void DisplayDestroy()
{
	for (int k = 0; k < 7; k++) {
		DisplayShow(k, false);
		if (display[k]) obs_display_destroy(display[k]);
		display[k] = nullptr;
	}
	obs_enter_graphics();
	for (auto &q : rounds) for (auto &t : q.t) { gs_texture_destroy(t); t = nullptr; }
	obs_leave_graphics();
}

// ---------- saídas: plataformas, gravação e clipes usam o mesmo vídeo codificado ----------
// O aviso diz também de qual vez ele é: um atrasado, da live que já acabou, não pode encerrar a nova.
static int outRun[O_COUNT];
bool OutLate(int i, int run) { return i < 0 || i >= O_COUNT || run != outRun[i]; }
static void Post(void *p, int ev, int code) { const intptr_t v = (intptr_t)p; PostMessageW(wnd, WM_ENGINE, (WPARAM)((v >> 8) << 16 | ((v & 255) * 16 + ev)), code); }
static void SigStart(void *p, calldata_t *) { Post(p, EV_START, 0); }
static void SigStop(void *p, calldata_t *c) { Post(p, EV_STOP, (int)calldata_int(c, "code")); }
static void SigRe(void *p, calldata_t *c) { DelayAgain((obs_output_t *)calldata_ptr(c, "output")); Post(p, EV_RECONNECT, 0); }
static void SigBack(void *p, calldata_t *) { Post(p, EV_BACK, 0); }
static void SigSaved(void *p, calldata_t *) { Post(p, EV_SAVED, 0); }

static bool HasEncoder(const char *want)
{
#ifndef _WIN32
	return PxCodec(want) != nullptr;
#else
	const char *id;
	for (size_t i = 0; obs_enum_encoder_types(i, &id); i++)
		if (!strcmp(id, want)) return true;
	return false;
#endif
}
#ifdef FYW_MEDIR
static bool TestAmd() { return _wgetenv(L"FYW_AMD") != nullptr; } // nos testes, como se só houvesse a placa da AMD
#else
static bool TestAmd() { return false; }
#endif
static bool UseNvenc() { return !TestAmd() && !forceX264 && cfg.aEnc != 2 && HasEncoder("obs_nvenc_h264_tex"); }
// A placa de vídeo faz o trabalho pesado, seja NVIDIA, AMD ou Intel. Sem nenhuma, fica com o processador.
const char *HwEncoder()
{
	if (UseNvenc()) return "obs_nvenc_h264_tex";
#ifdef _WIN32
	if (!forceX264 && cfg.aEnc != 2) for (const char *q : {"h264_texture_amf", "obs_qsv11_v2"}) if (HasEncoder(q)) return q;
#endif
	return nullptr;
}
bool HasCodec(int c) { return c == 0 || HasEncoder(c == 1 ? "obs_nvenc_hevc_tex" : "obs_nvenc_av1_tex"); }
std::wstring EncoderName() { return HwEncoder() ? L"placa de vídeo" : L"processador"; }

static obs_encoder_t *vencRV; // arquivos em pé, com a qualidade da gravação
static video_t *vidV;
static void FreeVert()
{
	if (outs[O_RECV].out || outs[O_CLIPV].out || outs[O_MARKV].out) return;
	for (int i = 0; i < P_COUNT; i++)
		if (outs[i].out && cfg.up[i]) return;
	if (vencV) obs_encoder_release(vencV);
	vencV = nullptr;
	if (vencRV) obs_encoder_release(vencRV);
	vencRV = nullptr;
	vidV = nullptr;
	if (viewV) {
		obs_view_set_source(viewV, 0, nullptr);
		obs_view_remove(viewV);
		obs_view_destroy(viewV);
	}
	viewV = nullptr;
}
static void FreeEncoders()
{
	FreeVert();
	if (EncoderBusy()) return;
	if (vencR) obs_encoder_release(vencR);
	vencR = nullptr;
	if (viewR) {
		obs_view_set_source(viewR, 0, nullptr);
		obs_view_remove(viewR);
		obs_view_destroy(viewR);
		viewR = nullptr;
	}
	if (viewL) {
		obs_view_set_source(viewL, 0, nullptr);
		obs_view_remove(viewL);
		obs_view_destroy(viewL);
		viewL = nullptr;
	}
	if (venc) obs_encoder_release(venc);
	if (aenc) obs_encoder_release(aenc);
	if (aencVoz) obs_encoder_release(aencVoz);
	if (aencSem) obs_encoder_release(aencSem);
	venc = aenc = aencVoz = aencSem = nullptr;
}
Qual LiveQual()
{
	static const Qual Q[] = {{720, 30, 3000}, {720, 60, 4500}, {1080, 60, 6000}};
	if (cfg.ultra) return Q[0];
	if (cfg.quality < 3) return Q[cfg.quality];
	static const int RES[] = {720, 1080, 900, 480, 1440, 2160};
	return {RES[cfg.cRes], cfg.cFps ? 60 : 30, min(60000, max(500, cfg.cBit))};
}
Qual RecQual()
{
	if (!cfg.recQ || cfg.ultra) return LiveQual();
	static const int H[] = {1080, 1440, 2160};
	static const float F[] = {1, 1.75f, 3};
	int b = cfg.recQ == 3 ? cfg.rBit : (int)((cfg.recQ == 1 ? 20000 : 40000) * F[cfg.rRes]);
	return {H[cfg.rRes], cfg.rFps ? 60 : 30, b};
}
// Desenha a cena de novo no tamanho grande. Como cada peça sai do original, um monitor 4K fica 4K no arquivo.
static int RecQ() { return cfg.ultra ? 0 : cfg.recQ; } // no ultra leve, live e gravação dividem o mesmo codificador
static void RegisterBig()
{
	obs_source_info i{};
	i.id = "fyw_grande";
	i.type = OBS_SOURCE_TYPE_INPUT;
	i.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_SRGB | OBS_SOURCE_CAP_DISABLED;
	i.get_name = [](void *) { return "Cena grande"; };
	i.create = [](obs_data_t *d, obs_source_t *) -> void * { return &bigH[obs_data_get_int(d, "live") ? 1 : 0]; };
	i.destroy = [](void *) {};
	i.get_width = [](void *p) { return (uint32_t)(*(int *)p * 16 / 9); };
	i.get_height = [](void *p) { return (uint32_t)*(int *)p; };
	i.video_render = [](void *p, gs_effect_t *) {
		float k = *(int *)p / (float)BH;
		gs_matrix_push();
		gs_matrix_scale3f(k, k, 1);
		obs_source_video_render(obs_scene_get_source(sets[0].sc));
		gs_matrix_pop();
	};
	obs_register_source(&i);
}
static video_t *BigVideo(int h, int live)
{
	bigH[live] = h;
	if (!bigS[live]) {
		obs_data_t *d = obs_data_create();
		obs_data_set_int(d, "live", live);
		bigS[live] = obs_source_create_private("fyw_grande", live ? "Cena grande da live" : "Cena grande", d);
		obs_data_release(d);
	}
	if (!bigS[live]) return nullptr;
	obs_video_info vi = ovi;
	vi.base_width = vi.output_width = h * 16 / 9;
	vi.base_height = vi.output_height = h;
	obs_view_t *&view = live ? viewL : viewR;
	view = obs_view_create();
	obs_view_set_source(view, 0, bigS[live]);
	return obs_view_add2(view, &vi);
}
static obs_encoder_t *MakeVideo(const char *name, video_t *video, bool up, Qual q, bool file)
{
	bool nv = UseNvenc();
	const char *hw = HwEncoder();
	const bool amd = hw && strstr(hw, "amf"), intel = hw && strstr(hw, "qsv");
	int codec = file && nv && !forceX264 && HasCodec(cfg.rCodec) ? cfg.rCodec : 0;
	obs_data_t *v = obs_data_create();
	// Live pede taxa fixa; arquivo no PC pode variar e gastar só o que precisa.
	obs_data_set_string(v, "rate_control", file || cfg.aRate ? "VBR" : "CBR");
	obs_data_set_int(v, "bitrate", q.kbps);
	obs_data_set_int(v, "max_bitrate", q.kbps * 3 / 2);
	obs_data_set_int(v, "keyint_sec", cfg.aKey);
	int bf = cfg.ultra || (cfg.aProf == 2 && !codec) ? 0 : cfg.aBf; // o perfil simples não aceita quadros B
	obs_data_set_int(v, "bf", bf);
	static const char *PX[] = {"ultrafast", "superfast", "veryfast", "faster", "veryfast", "fast", "medium"}, *PF[] = {"high", "main", "baseline"};
	// Clipes e gravação têm taxa alta de sobra: com menos trabalho por quadro a imagem fica igual, e a placa de vídeo fica livre para o resto do PC.
	const bool calm = file && nv && cfg.aPreset <= 4;
	const int ps = calm || cfg.ultra ? min(cfg.aPreset, 1) : cfg.aPreset;
	if (calm || (cfg.ultra && nv)) { obs_data_set_string(v, "multipass", "disabled"); obs_data_set_bool(v, "lookahead", false); }
	if (!hw) obs_data_set_string(v, "x264opts", ("bframes=" + std::to_string(bf)).c_str());
	if (intel) { obs_data_set_string(v, "target_usage", ("TU" + std::to_string(7 - ps)).c_str()); obs_data_set_int(v, "bframes", bf); }
	else obs_data_set_string(v, "preset", nv ? ("p" + std::to_string(ps + 1)).c_str() : amd ? (ps < 2 ? "speed" : ps < 5 ? "balanced" : "quality") : PX[ps]);
	if (!codec) obs_data_set_string(v, "profile", PF[cfg.aProf]);
	static const char *NV[] = {"obs_nvenc_h264_tex", "obs_nvenc_hevc_tex", "obs_nvenc_av1_tex"};
	obs_encoder_t *e = obs_video_encoder_create(nv ? NV[codec] : hw ? hw : "obs_x264", name, v, nullptr);
	obs_data_release(v);
	if (!e) return nullptr;
	if (q.h < BH && !(video == obs_get_video() && (int)ovi.output_height == q.h)) {
		int b = q.h, a = b * 16 / 9;
		obs_encoder_set_scaled_size(e, up ? b : a, up ? a : b);
		static const obs_scale_type SC[] = {OBS_SCALE_BILINEAR, OBS_SCALE_BICUBIC, OBS_SCALE_LANCZOS};
		obs_encoder_set_gpu_scale_type(e, SC[cfg.aScale]);
	}
	obs_encoder_set_video(e, video);
	if (q.fps == 30 && ovi.fps_num > 30) obs_encoder_set_frame_rate_divisor(e, 2);
	return e;
}
static int careFull[2], careNow[2]; // a taxa escolhida e a de agora, em kbps: deitado e em pé
static bool Encoders()
{
	if (!venc) {
		Qual q = LiveQual();
		video_t *v = q.h > BH ? BigVideo(q.h, 1) : nullptr;
		if (q.h > BH && !v) q.h = BH;
		venc = MakeVideo("Vídeo", v ? v : obs_get_video(), false, q, false);
		careFull[0] = careNow[0] = q.kbps;
	}
	// Gravação e clipes têm qualidade própria, bem acima da live.
	if (!vencR && RecQ()) {
		Qual q = RecQual();
		video_t *v = q.h > BH ? BigVideo(q.h, 0) : nullptr;
		if (q.h > BH && !v) q.h = BH;
		vencR = MakeVideo("Vídeo do arquivo", v ? v : obs_get_video(), false, q, true);
	}
	if (!aenc) {
		obs_data_t *a = obs_data_create();
		obs_data_set_int(a, "bitrate", cfg.aAudio);
		aenc = obs_audio_encoder_create("ffmpeg_aac", "Áudio", a, 0, nullptr);
		obs_data_release(a);
		if (aenc) obs_encoder_set_audio(aenc, obs_get_audio());
	}
	// Só o microfone, numa segunda faixa: é por ela que a edição automática sabe quando há fala.
	if (!aencVoz && cfg.cut) {
		obs_data_t *a = obs_data_create();
		obs_data_set_int(a, "bitrate", 96);
		aencVoz = obs_audio_encoder_create("ffmpeg_aac", "Voz", a, 1, nullptr);
		obs_data_release(a);
		if (aencVoz) obs_encoder_set_audio(aencVoz, obs_get_audio());
	}
	// Sem a música. Se ela não puder ser criada, a live não sai: melhor avisar do que mandar a música sem querer.
	const bool sem = cfg.vodMus || cfg.ytMus;
	if (!aencSem && sem) {
		obs_data_t *a = obs_data_create();
		obs_data_set_int(a, "bitrate", cfg.aAudio);
		aencSem = obs_audio_encoder_create("ffmpeg_aac", "Sem música", a, 2, nullptr);
		obs_data_release(a);
		if (aencSem) obs_encoder_set_audio(aencSem, obs_get_audio());
	}
	return venc && aenc && (aencSem || !sem);
}
// A live em pé é outro vídeo, montado só enquanto o TikTok está no ar.
static bool VertView()
{
	if (!viewV) {
		obs_video_info vi = ovi;
		vi.base_width = vi.output_width = CW_[1];
		vi.base_height = vi.output_height = CH_[1];
		viewV = obs_view_create();
		obs_view_set_source(viewV, 0, obs_scene_get_source(sets[1].sc));
		vidV = obs_view_add2(viewV, &vi);
	}
	return vidV != nullptr;
}
static bool Vertical()
{
	if (!vencV && VertView()) { vencV = MakeVideo("Vídeo em pé", vidV, true, LiveQual(), false); careFull[1] = careNow[1] = LiveQual().kbps; }
	return vencV != nullptr;
}
static bool VerticalFile()
{
	if (!RecQ()) return Vertical();
	if (!vencRV && VertView()) vencRV = MakeVideo("Vídeo em pé do arquivo", vidV, true, {BH, cfg.rFps ? 60 : 30, min(RecQual().kbps, 40000)}, true);
	return vencRV != nullptr;
}
static obs_output_t *chkO; // o teste antes de entrar
static obs_service_t *chkS;
bool EncoderBusy()
{
	if (chkO) return true;
	for (auto &o : outs)
		if (o.out) return true;
	return false;
}
bool VideoRedo()
{
	if (EncoderBusy()) return false;
	FreeEncoders();
	obs_video_info v = ovi;
	VideoSize(v);
	if (v.fps_num == ovi.fps_num && v.output_height == ovi.output_height) return true;
	int r = obs_reset_video(&v);
	if (r == OBS_VIDEO_CURRENTLY_ACTIVE) return false;
	if (r == OBS_VIDEO_SUCCESS) ovi = v;
	else { blog(LOG_WARNING, "Belero: a imagem nao mudou (%d)", r); obs_reset_video(&ovi); }
	return true;
}
void OutputEnded(int i)
{
	if (outs[i].out) { obs_output_t *const o = outs[i].out; obs_output_release(o); DelayFree(o); }
	if (outs[i].svc) obs_service_release(outs[i].svc);
	outs[i] = {};
	FreeEncoders();
}
int OutState(int i) { return outs[i].state; }
float FpsNow() { return (float)obs_get_active_fps(); }
bool NetLive(float &mbps, float &lost)
{
	struct Sp { ULONGLONG t; uint64_t by; int all, drop; };
	static std::vector<Sp> h;
	uint64_t by = 0;
	int all = 0, drop = 0;
	bool on = false;
	for (int i = 0; i < P_COUNT; i++) {
		if (!outs[i].out || !outs[i].state) continue;
		on = true;
		by += obs_output_get_total_bytes(outs[i].out);
		all += obs_output_get_total_frames(outs[i].out);
		drop += obs_output_get_frames_dropped(outs[i].out);
	}
	if (!on) { h.clear(); return false; }
	const ULONGLONG now = GetTickCount64();
	if (!h.empty() && (by < h.back().by || all < h.back().all)) h.clear();
	if (h.empty() || now - h.back().t >= 900) h.push_back({now, by, all, drop});
	while (h.size() > 2 && now - h.front().t > 10000) h.erase(h.begin());
	if (h.size() < 2) { mbps = lost = 0; return true; }
	const Sp &a = h.front(), &b = h.back();
	mbps = (float)((b.by - a.by) * 8.0 / (b.t - a.t)) / 1000;
	lost = b.all > a.all ? 100.f * (b.drop - a.drop) / (b.all - a.all) : 0;
	return true;
}
// O pior entre as saídas ligadas: internet que não deu conta ou PC que não codificou a tempo.
float LostNow()
{
	float w = 0;
	for (auto &o : outs) {
		if (!o.out || !o.state) continue;
		const int all = obs_output_get_total_frames(o.out);
		if (all > 0) w = max(w, 100.f * obs_output_get_frames_dropped(o.out) / all);
	}
	video_t *v = obs_get_video();
	const uint32_t t = v ? video_output_get_total_frames(v) : 0;
	static uint32_t t0, s0; // conta a partir do começo da live ou da gravação
	const uint32_t s = v ? video_output_get_skipped_frames(v) : 0;
	bool on = false;
	for (auto &o : outs) on |= o.state != 0;
	if (!on || t < t0) { t0 = t; s0 = s; return 0; }
	if (t > t0) w = max(w, 100.f * (s - s0) / (t - t0));
	return w;
}
static const int DELAY_S[] = {0, 10, 30, 60, 120};
// Baixar a taxa é o que mantém a live no ar: sem isso, a fila de envio enche, a imagem trava e a conexão acaba caindo.
// Desce rápido, para caber no que a internet está levando de verdade. Sobe devagar, e cada vez mais devagar se não deu certo.
static bool CareSet(int g, int kbps)
{
	obs_encoder_t *e = g ? vencV : venc;
	if (!e || kbps == careNow[g]) return false;
	obs_data_t *d = obs_data_create();
	obs_data_set_int(d, "bitrate", kbps);
	obs_data_set_int(d, "max_bitrate", kbps * 3 / 2);
	obs_encoder_update(e, d);
	obs_data_release(d);
	blog(LOG_INFO, "Belero: internet, taxa %s de %d para %d kbps", g ? "em pe" : "deitada", careNow[g], kbps);
	careNow[g] = kbps;
	return true;
}
float CareQual()
{
	float k = 1;
	for (int g = 0; g < 2; g++) if (AnyLive() && careFull[g]) k = min(k, careNow[g] / (float)careFull[g]);
	return k;
}
int CareTick()
{
	struct Flow { ULONGLONG on = 0; int drop = 0; std::vector<std::pair<ULONGLONG, uint64_t>> by; };
	struct Side { ULONGLONG calm = 0, next = 0, rose = 0, weak = 0, told = 0; int bad = 0; ULONGLONG wait = 20000; };
	static Flow flow[P_COUNT];
	static Side side[2];
	const ULONGLONG now = GetTickCount64();
	int what = CARE_NONE;
	for (int g = 0; g < 2; g++) {
		Side &s = side[g];
		bool any = false;
		float jam = 0, rate = 1e9f;
		int lost = 0;
		for (int i = 0; i < P_COUNT; i++) {
			if ((int)cfg.up[i] != g) continue;
			Flow &f = flow[i];
			obs_output_t *o = outs[i].out;
			if (!o || outs[i].state != ST_ON || outs[i].cut) { f = {}; continue; }
			any = true;
			const uint64_t by = obs_output_get_total_bytes(o);
			const int drop = obs_output_get_frames_dropped(o);
			if (!f.on || by < f.by.back().second || drop < f.drop) { f = {}; f.on = now; f.drop = drop; }
			f.by.push_back({now, by});
			while (f.by.size() > 2 && now - f.by.front().first > 2600) f.by.erase(f.by.begin());
			if (now - f.on < 4000) { f.drop = drop; continue; } // o começo sempre sai aos trancos
			const float c = obs_output_get_congestion(o);
			const ULONGLONG t = f.by.back().first - f.by.front().first;
			if ((c > .35f || drop > f.drop) && t > 900) rate = min(rate, (f.by.back().second - f.by.front().second) * 8.f / t);
			jam = max(jam, c);
			lost += drop - f.drop;
			f.drop = drop;
		}
		obs_encoder_t *e = g ? vencV : venc;
		if (!any) { // a live acabou: quem ainda usa este vídeo, como os clipes, volta à qualidade inteira
			if (e && careFull[g] && careNow[g] < careFull[g]) CareSet(g, careFull[g]);
			s = {};
			continue;
		}
		const bool bad = lost > 0 || jam > .35f;
		s.bad = bad ? s.bad + 1 : 0;
		if (bad || jam > .15f) s.calm = now;
		if (!s.calm) s.calm = now;
		const bool can = cfg.care && e && obs_encoder_get_caps(e) & OBS_ENCODER_CAP_DYN_BITRATE;
		const int full = careFull[g], low = min(full, max(400, full / 5));
		if (!can && e && careNow[g] < full) { CareSet(g, full); what = CARE_BACK; } // desligaram o ajuste no meio
		// O que já está na fila do atraso saiu com a taxa antiga: espera ele passar para julgar de novo.
		const ULONGLONG late = 1000ULL * DELAY_S[cfg.delay];
		if (can && now >= s.next && (s.bad >= 2 || lost > 0 || jam > .6f) && careNow[g] > low) {
			int to = (int)(careNow[g] * .75f);
			if (rate < 1e8f) to = min(to, (int)(rate * .85f) - cfg.aAudio);
			to = max(low, max((int)(careNow[g] * .45f), to)) / 50 * 50;
			if (s.rose && now - s.rose < 20000 + late) s.wait = min<ULONGLONG>(s.wait * 2, 240000); // a última subida não coube
			if (careNow[g] == full) what = CARE_DOWN;
			CareSet(g, to);
			s.next = now + 4000 + late;
			s.rose = 0;
			s.weak = 0;
		} else if (can && careNow[g] < full && now - s.calm > s.wait && now >= s.next) {
			const int to = min(full, careNow[g] + max(150, full / 8));
			CareSet(g, to);
			s.rose = now;
			s.next = now + 8000 + late;
			if (to == full && what == CARE_NONE) what = CARE_BACK;
		} else if (careNow[g] == full && s.rose && now - s.rose > 120000) { s.wait = 20000; s.rose = 0; }
		// Não dá para baixar mais, ou o ajuste está desligado, e ainda está perdendo imagem.
		if (lost > 0 && (!can || careNow[g] <= low)) {
			if (!s.weak) s.weak = now;
			if (now - s.weak > 3000 && (!s.told || now - s.told > 120000)) { s.told = now; what = CARE_WEAK; }
		} else if (s.weak && !bad && now - s.calm > 10000) s.weak = 0;
	}
	return what;
}
void SetOutState(int i, int s)
{
	if (outs[i].out) outs[i].state = s;
}
bool AnyLive()
{
	for (int i = 0; i < P_COUNT; i++)
		if (outs[i].state) return true;
	return false;
}

bool DelayCan() { for (int i = 0; i < P_COUNT; i++) if (outs[i].out && !DelayHas(outs[i].out)) return false; return true; }
void DelayNow() { DelayTo(DELAY_S[cfg.delay]); }
int DelayWait() { return DelayLeft(); }
bool DelayEnding() { for (int i = 0; i < P_COUNT; i++) if (outs[i].out && !outs[i].cut && DelayStill(outs[i].out)) return true; return false; }
void DelayTick() { for (int i = 0; i < P_COUNT; i++) if (outs[i].out && !outs[i].cut && DelayDone(outs[i].out)) obs_output_stop(outs[i].out); }
static bool Begin(int i, const char *type, obs_data_t *settings, obs_service_t *svc)
{
	const bool x264 = forceX264;
	for (int attempt = 0; attempt < 2; attempt++) {
		bool up = i < P_COUNT && cfg.up[i], file = i == O_RECV || i == O_CLIPV || i == O_MARKV;
		if (Encoders() && (!up || Vertical()) && (!file || VerticalFile())) {
			obs_output_t *o = obs_output_create(type, ("saida" + std::to_string(i)).c_str(), settings, nullptr);
			if (o) {
				outs[i].out = o;
				outs[i].state = ST_CONNECTING;
				obs_output_set_video_encoder(o, file ? (vencRV ? vencRV : vencV) : up ? vencV : i >= P_COUNT && vencR ? vencR : venc);
				obs_output_set_audio_encoder(o, i == P_YOUTUBE && cfg.ytMus ? aencSem : aenc, 0);
				if (i == P_TWITCH && cfg.vodMus) obs_output_set_audio_encoder(o, aencSem, 1); // a segunda faixa é a do VOD
				if ((i == O_REC || i == O_RECV) && cfg.cut && aencVoz) obs_output_set_audio_encoder(o, aencVoz, 1);
				if (svc) {
					obs_output_set_service(o, svc);
					if (!DelayHook(o, DELAY_S[cfg.delay])) { blog(LOG_WARNING, "Belero: o atraso so muda parado"); obs_output_set_delay(o, DELAY_S[cfg.delay], 0); }
					obs_output_set_reconnect_settings(o, cfg.aTries, 3);
				}
				signal_handler_t *sh = obs_output_get_signal_handler(o);
				outRun[i] = (outRun[i] + 1) & 0x3FFF;
				void *p = (void *)((intptr_t)outRun[i] << 8 | i);
				signal_handler_connect(sh, "start", SigStart, p);
				signal_handler_connect(sh, "stop", SigStop, p);
				signal_handler_connect(sh, "reconnect", SigRe, p);
				signal_handler_connect(sh, "reconnect_success", SigBack, p);
				if (i == O_CLIP) signal_handler_connect(sh, "saved", SigSaved, p);
				if (obs_output_start(o)) {
					outs[i].svc = svc;
					return true;
				}
				const char *e = obs_output_get_last_error(o);
				blog(LOG_ERROR, "Belero: saida %d nao iniciou: %s", i, e ? e : "");
				OutputEnded(i);
			}
		}
		FreeEncoders();
		// A placa de vídeo recusou: tenta de novo pelo processador.
		if (EncoderBusy() || !HwEncoder()) break;
		forceX264 = true;
	}
	forceX264 = x264; // nem pelo processador deu: o problema não era a placa
	if (svc) obs_service_release(svc);
	return false;
}

static std::wstring Trim(std::wstring s)
{
	while (!s.empty() && iswspace(s.back())) s.pop_back();
	while (!s.empty() && iswspace(s.front())) s.erase(s.begin());
	return s;
}
bool liveTest;
static const char *const SRV[] = {"rtmps://live.twitch.tv:443/app", "rtmps://a.rtmps.youtube.com:443/live2"}; // cifrado; as outras dão o endereço junto com a chave
static std::string LiveUrl(int i)
{
#ifdef FYW_MEDIR
	if (const wchar_t *q = _wgetenv(L"FYW_RTMP")) return "rtmp://127.0.0.1:" + std::to_string(_wtoi(q) + i) + "/app";
#endif
	return i < P_KICK ? SRV[i] : U8(Trim(cfg.server[i]));
}
void LiveHost(int i, std::string &host, std::string &port)
{
	const std::string u = LiveUrl(i);
	const size_t a = u.find("://"), b = a == u.npos ? 0 : a + 3, c = u.find('/', b);
	host = u.substr(b, c == u.npos ? c : c - b);
	port = !u.compare(0, 6, "rtmps:") ? "443" : "1935";
	if (const size_t p = host.rfind(':'); p != host.npos) { port = host.substr(p + 1); host.resize(p); }
}
static std::atomic<int> chkAt{CHK_NONE}, chkWhy{0};
static ULONGLONG chkT;
static uint64_t chkBy;
static float chkLate;
bool CheckStart()
{
	if (chkO || AnyLive() || Trim(cfg.key[P_TWITCH]).empty() || !Encoders()) { if (!EncoderBusy()) FreeEncoders(); return false; }
	obs_data_t *d = obs_data_create();
	obs_data_set_string(d, "server", LiveUrl(P_TWITCH).c_str());
	obs_data_set_string(d, "key", (U8(Trim(cfg.key[P_TWITCH])) + "?bandwidthtest=true").c_str());
	chkS = obs_service_create_private("rtmp_custom", "servico do teste", d);
	obs_data_release(d);
	chkO = chkS ? obs_output_create("rtmp_output", "teste", nullptr, nullptr) : nullptr;
	if (!chkO) { if (chkS) obs_service_release(chkS); chkS = nullptr; FreeEncoders(); return false; }
	chkT = 0; chkBy = 0; chkLate = 0; chkWhy = 0;
	chkAt = CHK_OPEN;
	obs_output_set_video_encoder(chkO, venc);
	obs_output_set_audio_encoder(chkO, aenc, 0);
	obs_output_set_service(chkO, chkS);
	obs_output_set_reconnect_settings(chkO, 0, 1);
	signal_handler_t *sh = obs_output_get_signal_handler(chkO);
	signal_handler_connect(sh, "start", [](void *, calldata_t *) { int was = CHK_OPEN; chkAt.compare_exchange_strong(was, CHK_SEND); }, nullptr);
	signal_handler_connect(sh, "stop", [](void *, calldata_t *c) { chkWhy = (int)calldata_int(c, "code"); chkAt = CHK_END; }, nullptr);
	if (!obs_output_start(chkO)) { if (!chkWhy) chkWhy = -1; chkAt = CHK_END; }
	return true;
}
int CheckState()
{
	if (chkO && chkAt == CHK_END) {
		obs_output_release(chkO);
		obs_service_release(chkS);
		chkO = nullptr;
		chkS = nullptr;
		FreeEncoders();
	}
	return chkAt;
}
int CheckCode() { return chkWhy; }
void CheckMeter(float &mbps, float &want, float &late, int &lost)
{
	want = (LiveQual().kbps + cfg.aAudio) / 1000.f;
	mbps = 0; late = chkLate; lost = 0;
	if (!chkO || chkAt != CHK_SEND) return;
	const ULONGLONG now = GetTickCount64();
	const uint64_t by = obs_output_get_total_bytes(chkO);
	if (!chkT) { chkT = now; chkBy = by; }
	if (now > chkT + 500) mbps = (by - chkBy) * 8.f / (now - chkT) / 1000;
	if (now > chkT + 1500) late = chkLate = max(chkLate, obs_output_get_congestion(chkO));
	lost = obs_output_get_frames_dropped(chkO);
}
void CheckStop()
{
	if (!chkO || chkAt == CHK_END) return;
	// Cortar pode esperar a rede responder: fora da linha da janela, o app não congela.
	if (obs_output_t *o = obs_output_get_ref(chkO)) std::thread([o] { obs_output_force_stop(o); obs_output_release(o); }).detach();
}
std::wstring GoLive()
{
	auto use = [](int i) { return liveTest ? i == P_TWITCH : cfg.plat[i]; };
	static const wchar_t *NAME[] = {L"Twitch", L"YouTube", L"Kick", L"TikTok", L"Instagram", L"Facebook", L"Kwai", L"X", L"LinkedIn", L"Outra"};
	bool any = false;
	for (int i = 0; i < P_COUNT; i++) {
		if (!use(i)) continue;
		any = true;
		if (Trim(cfg.key[i]).empty()) return std::wstring(L"Falta a chave: ") + NAME[i] + L". Cole ela em Transmitir.";
		if (i >= P_KICK && Trim(cfg.server[i]).empty())
			return std::wstring(L"Falta o endereço do servidor: ") + NAME[i] + L".";
	}
	if (!any) return L"Escolha pelo menos uma plataforma em Transmitir.";
	std::wstring bad;
	for (int i = 0; i < P_COUNT; i++) {
		if (!use(i) || outs[i].out) continue;
		obs_data_t *d = obs_data_create();
		obs_data_set_string(d, "server", LiveUrl(i).c_str());
		obs_data_set_string(d, "key", (U8(Trim(cfg.key[i])) + (liveTest ? "?bandwidthtest=true" : "")).c_str());
		obs_service_t *s = obs_service_create_private("rtmp_custom", "servico", d);
		obs_data_release(d);
		if (!s || !Begin(i, "rtmp_output", nullptr, s)) bad += (bad.empty() ? L"" : L", ") + std::wstring(NAME[i]);
	}
	return bad.empty() ? L"" : L"Não iniciou: " + bad + L".";
}
static std::atomic<int> cutting{0}; // quantas estão sendo cortadas agora
void EndLive()
{
	for (int i = 0; i < P_COUNT; i++) {
		if (!outs[i].out || outs[i].cut) continue;
		if (outs[i].state == ST_ON) { if (!DelayEnd(outs[i].out)) obs_output_stop(outs[i].out); continue; }
		// Enquanto conecta não há nada para terminar de enviar: corta na hora.
		// Sem internet, o corte espera a conexão desistir, o que leva vários segundos: fora da linha da janela, o app não congela.
		obs_output_t *o = obs_output_get_ref(outs[i].out);
		if (!o) continue;
		outs[i].cut = true;
		cutting++;
		std::thread([o] { obs_output_force_stop(o); obs_output_release(o); cutting--; }).detach();
	}
}
static std::wstring Stamp()
{
	SYSTEMTIME t;
	GetLocalTime(&t);
	wchar_t b[64];
	swprintf(b, 64, L"%04d-%02d-%02d %02d-%02d-%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
	return b;
}
void EngineLang() { obs_set_locale(U8(cfg.lang).c_str()); }
void EngineLog(const std::string &s) { blog(LOG_INFO, "Belero: %s", s.c_str()); }
std::wstring recFile, recFileV;
std::wstring StartRec()
{
	if (outs[O_REC].out) return L"";
	std::wstring dir = cfg.recDir.empty() ? videoDir : cfg.recDir;
	SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
	{ // o HD de fora pode estar desligado, ou a pasta pode não deixar gravar
		const std::wstring f = dir + L"\\belero-teste.tmp";
		FILE *h = _wfopen(f.c_str(), L"wb");
		if (!h) return L"A pasta das gravações não abre. Escolha outra e grave de novo.";
		fclose(h);
		DeleteFileW(f.c_str());
	}
	obs_data_t *d = obs_data_create();
	static const wchar_t *EXT[] = {L".mp4", L".mkv", L".mov"};
	const char *how = cfg.rFmt == 1 ? "ffmpeg_muxer" : cfg.rFmt == 2 ? "mov_output" : "mp4_output";
	recFile = dir + L"\\Gravação " + Stamp() + EXT[cfg.rFmt];
	// Dividida em partes: a primeira usa o nome acima; as outras, a hora em que começam. A edição automática precisa do arquivo inteiro.
	auto parts = [&](obs_data_t *q, const char *tail) {
		if (!cfg.rCut || cfg.cut) return;
		obs_data_set_bool(q, "split_file", true);
		obs_data_set_int(q, "max_time_sec", cfg.rCut * 60);
		obs_data_set_int(q, "max_size_mb", 0);
		obs_data_set_bool(q, "allow_spaces", true);
		obs_data_set_string(q, "directory", U8(dir).c_str());
		obs_data_set_string(q, "format", (U8(L"Gravação %CCYY-%MM-%DD %hh-%mm-%ss") + tail).c_str());
		obs_data_set_string(q, "extension", U8(EXT[cfg.rFmt] + 1).c_str());
	};
	parts(d, "");
	obs_data_set_string(d, "path", U8(recFile).c_str());
	recFileV.clear();
	bool ok = Begin(O_REC, how, d, nullptr);
	if (ok && cfg.both) {
		std::wstring v = recFile;
		v.insert(v.size() - 4, L" vertical");
		obs_data_t *q = obs_data_create();
		recFileV = v;
		obs_data_set_string(q, "path", U8(v).c_str());
		parts(q, " vertical");
		if (!Begin(O_RECV, how, q, nullptr)) recFileV.clear();
		obs_data_release(q);
	}
	obs_data_release(d);
	return ok ? L"" : L"A gravação não iniciou. Veja o log.txt.";
}
void StopRec()
{
	for (int i : {O_REC, O_RECV}) if (outs[i].out) obs_output_stop(outs[i].out);
}
std::wstring ClipsOn()
{
	if (outs[O_CLIP].out) return L"";
	static const int LEN[] = {15, 30, 60};
	std::wstring dir = videoDir + L"\\Clipes";
	SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
	obs_data_t *d = obs_data_create();
	obs_data_set_string(d, "directory", U8(dir).c_str());
	obs_data_set_string(d, "format", "Clipe %CCYY-%MM-%DD %hh-%mm-%ss");
	obs_data_set_string(d, "extension", "mp4");
	obs_data_set_bool(d, "allow_spaces", true);
	obs_data_set_int(d, "max_time_sec", LEN[cfg.clipLen]);
	obs_data_set_int(d, "max_size_mb", 1200);
	bool ok = Begin(O_CLIP, "replay_buffer", d, nullptr);
	if (ok && cfg.both) {
		obs_data_t *q = obs_data_create();
		obs_data_apply(q, d);
		obs_data_set_string(q, "format", "Clipe %CCYY-%MM-%DD %hh-%mm-%ss vertical");
		Begin(O_CLIPV, "replay_buffer", q, nullptr);
		obs_data_release(q);
	}
	obs_data_release(d);
	return ok ? L"" : L"Os clipes não ligaram. Veja o log.txt.";
}
void ClipsOff()
{
	for (int i : {O_CLIP, O_CLIPV}) if (outs[i].out) obs_output_stop(outs[i].out);
}
bool SaveClip()
{
	if (outs[O_CLIP].state != ST_ON) return false;
	calldata_t c = {0};
	bool ok = proc_handler_call(obs_output_get_proc_handler(outs[O_CLIP].out), "save", &c);
	if (outs[O_CLIPV].state == ST_ON) proc_handler_call(obs_output_get_proc_handler(outs[O_CLIPV].out), "save", &c);
	calldata_free(&c);
	return ok;
}
// Do "iniciar clipe" ao "terminar clipe": um arquivo próprio, do tamanho que a pessoa quiser. Não depende dos últimos segundos guardados.
std::wstring MarkOn()
{
	if (outs[O_MARK].out) return L"";
	const std::wstring dir = videoDir + L"\\Clipes";
	SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
	const std::wstring f = dir + L"\\Clipe " + Stamp();
	obs_data_t *d = obs_data_create();
	obs_data_set_string(d, "path", U8(f + L".mp4").c_str());
	const bool ok = Begin(O_MARK, "mp4_output", d, nullptr);
	obs_data_release(d);
	if (ok && cfg.both) {
		d = obs_data_create();
		obs_data_set_string(d, "path", U8(f + L" vertical.mp4").c_str());
		Begin(O_MARKV, "mp4_output", d, nullptr);
		obs_data_release(d);
	}
	return ok ? L"" : L"O clipe não começou. Veja o log.txt.";
}
void MarkOff()
{
	for (int i : {O_MARK, O_MARKV}) if (outs[i].out) obs_output_stop(outs[i].out);
}
// Vale para o próximo arquivo; com nada ligado não há o que trocar agora.
void BothSet(bool on)
{
	cfg.both = on;
	if (!on && outs[O_CLIPV].out) obs_output_stop(outs[O_CLIPV].out);
}

void EngineStop()
{
	// Primeiro as gravações: o arquivo precisa fechar direito antes de sair.
	for (int i : {O_REC, O_RECV, O_MARK, O_MARKV}) {
		if (!outs[i].out) continue;
		obs_output_stop(outs[i].out);
		for (int k = 0; k < 100 && obs_output_active(outs[i].out); k++) Sleep(50);
	}
	FiltSave();
	// Arquivos fechados e tudo salvo. Se a internet, um fone ou uma câmera prender a saída, o app fecha assim mesmo.
	std::thread([] { Sleep(6000); TerminateProcess(GetCurrentProcess(), 0); }).detach();
	for (int i = 0; i < O_COUNT; i++) {
		if (!outs[i].out) continue;
		if (!outs[i].cut && obs_output_active(outs[i].out)) obs_output_force_stop(outs[i].out);
		OutputEnded(i);
	}
	while (cutting) Sleep(20); // ainda conectava quando mandaram encerrar
	CheckStop();
	while (chkO && CheckState() != CHK_END) Sleep(20);
	// O motor desenha em outra linha de execução: para de desenhar antes de soltar a webcam.
	BallSet(false, 0, 0);
	obs_remove_tick_callback(DisplayPace, nullptr);
	obs_remove_main_rendered_callback(BallFrame, nullptr);
	obs_remove_main_rendered_callback(ThumbFrame, nullptr);
	if (thumbSrc) { obs_source_release(thumbSrc); thumbSrc = nullptr; }
	while (!plays.empty()) PlayDrop(plays.begin(), false);
	while (!vus.empty()) VuDrop(vus.begin()->first);
	while (!fx.empty()) FiltDrop(fx.begin()->first, false);
	for (obs_source_t *&q : bigS) if (q) { obs_source_release(q); q = nullptr; }
	AppsStop();
	UseStop();
	for (int c = 0; c < 3; c++) obs_set_output_source(c, nullptr);
	for (auto &m : made) {
		for (auto *i : m.second.it) if (i) obs_sceneitem_remove(i);
		obs_source_remove(m.second.src);
		obs_source_release(m.second.src);
	}
	made.clear();
	if (mMic) {
		obs_volmeter_destroy(mMic);
		obs_volmeter_destroy(mDesk);
		obs_fader_destroy(fMic);
		obs_fader_destroy(fDesk);
	}
	SoftEnd();
	ArteEncerra();
	for (obs_source_t *s : {countF, maskF, bigF, backF, colorF, sharpF, greenF, noiseF, duckF, maskE, camE, maskV[0], camV[0], maskV[1], camV[1], screens[0], screens[1], wins[0], wins[1], cam, mic, desk, text, back, titleS, clockS, chatS})
		if (s) obs_source_release(s);
	// A cena também fica presa ao "canvas" do OBS; sem o remove, ela só seria solta no desligamento.
	for (Set &z : sets) {
		if (!z.sc) continue;
		obs_source_remove(obs_scene_get_source(z.sc));
		obs_scene_release(z.sc);
		z = {};
	}
	// As fontes são destruídas em outra linha de execução; espera terminar antes de desligar.
	while (obs_wait_for_destroy_queue()) {}
	obs_enter_graphics();
	gs_texture_destroy(lockTex);
	lockTex = nullptr;
	gs_texture_destroy(hintTex);
	hintTex = nullptr;
	obs_leave_graphics();
	obs_shutdown();
	base_set_log_handler(nullptr, nullptr);
	if (logf_) fclose(logf_);
	logf_ = nullptr;
}

// ---------- desfazer ----------
void PastTake(Past &p)
{
	FiltSave();
	if (fxText.empty()) { obs_data_t *d = FiltData(); fxText = obs_data_get_json(d); obs_data_release(d); }
	p.c = cfg;
	p.fx = fxText;
	p.m.clear();
	sink = &p.m;
	SaveCfg();
	sink = nullptr;
}
// O atraso, o lado, o efeito de voz e o ouvir no fone de todos os sons, como estão nos ajustes.
void CfgSet(const Cfg &n) { std::lock_guard<std::recursive_mutex> g(itemsMx); cfg = n; }
void SndAll()
{
	SndApply(-1);
	SndApply(-2);
	for (auto &t : cfg.items) if (made.count(t.id)) SndApply(t.id);
}
// Volta tudo para como estava, inclusive um item ou filtro que foi apagado.
void PastGo(const Past &p)
{
	const Cfg was = cfg;
	const bool filt = p.fx != fxText;
	std::vector<int> gone;
	for (auto &q : made) {
		bool keep = false;
		for (auto &t : p.c.items) if (t.id == q.first && ItemOf(t.id) && ItemOf(t.id)->type == t.type) keep = true;
		if (!keep) gone.push_back(q.first);
	}
	for (int e : gone) ItemRemove(e);
	if (filt) {
		if (obs_data_t *d = obs_data_create_from_json(p.fx.c_str())) { obs_data_save_json_safe(d, FiltFile().c_str(), "tmp", "bak"); obs_data_release(d); }
	}
	{
		std::lock_guard<std::recursive_mutex> g(itemsMx);
		cfg = p.c;
		for (int i = 0; i < P_COUNT; i++) { cfg.key[i] = was.key[i]; cfg.server[i] = was.server[i]; if (AnyLive()) { cfg.plat[i] = was.plat[i]; cfg.up[i] = was.up[i]; } } // no ar, a saída em pé continua em pé
		cfg.twUser = was.twUser; cfg.twPass = was.twPass; for (int i = 0; i < 4; i++) cfg.link[i] = was.link[i];
		cfg.two = was.two; cfg.voice = was.voice; cfg.voiceAi = was.voiceAi; cfg.simName = was.simName; cfg.simVoz = was.simVoz; cfg.clips = was.clips; cfg.hideApp = was.hideApp; cfg.showOne = was.showOne; cfg.trayTip = was.trayTip; cfg.goName = was.goName; cfg.chanOff = was.chanOff;
		if (AnyLive() || outs[O_REC].out || outs[O_RECV].out || outs[O_MARK].out) { cfg.ultra = was.ultra; cfg.ultraWas = was.ultraWas; } // o tamanho da imagem não muda no meio de uma gravação
	}
	for (auto &t : cfg.items) {
		bool had = made.count(t.id) != 0;
		std::wstring data = t.data;
		for (auto &o : was.items) if (o.id == t.id) data = o.data;
		ItemMake(t);
		if (had && made.count(t.id) && (data != t.data || (filt && t.type == IT_PLUG))) {
			obs_data_t *d = ItemData(t);
			obs_source_update(made[t.id].src, d);
			obs_data_release(d);
		}
	}
	if (filt) {
		std::vector<int> on = {0, -1, -2, -3};
		for (auto &q : made) on.push_back(q.first);
		for (int t : on) { FiltDrop(t, false); FiltLoad(t); }
		fxText = p.fx;
	}
	fxDirty = false;
	ApplyMonitor();
	if (was.camId != cfg.camId || was.cam4k != cfg.cam4k) ApplyCamera();
	ApplyFilters();
	ApplyAudio();
	SndAll();
	ApplyScene();
	SaveCfg();
}

// ---------- estúdios da pessoa ----------
static std::wstring StudioDir() { std::wstring d = dataDir + L"\\estudios"; CreateDirectoryW(d.c_str(), nullptr); return d; }
std::wstring StudioFile(const std::wstring &id)
{
	const std::wstring d = StudioDir() + L"\\";
	static bool done;
	if (!done) {
		// Os estúdios de quando o app tinha outro nome trocam só a extensão. Sem REPLACE: um arquivo novo nunca é coberto.
		done = true;
		for (int i = 1; i < 100; i++) for (const wchar_t *e : {L"", L".bak"}) {
			const std::wstring n = d + std::to_wstring(i);
			MoveFileExW((n + L".fywstudio" + e).c_str(), (n + L".belero" + e).c_str(), 0);
		}
	}
	return d + id + L".belero";
}
static bool GoodId(const std::wstring &id) { if (id.empty() || id.size() > 6) return false; for (wchar_t c : id) if (c < L'0' || c > L'9') return false; return true; }
static bool StudioWrite(const std::wstring &id, const std::wstring &name)
{
	Past p;
	PastTake(p); // já vem sem as chaves das lives
	obs_data_t *d = obs_data_create(), *v = obs_data_create(), *f = obs_data_create_from_json(p.fx.c_str());
	for (auto &q : p.m) obs_data_set_string(v, U8(q.first).c_str(), U8(q.second).c_str());
	obs_data_set_string(d, "belero_estudio", "1");
	obs_data_set_string(d, "nome", U8(name).c_str());
	obs_data_set_obj(d, "ajustes", v);
	if (f) { obs_data_set_obj(d, "filtros", f); obs_data_release(f); }
	bool ok = obs_data_save_json_safe(d, U8(StudioFile(id)).c_str(), "tmp", "bak");
	obs_data_release(v);
	obs_data_release(d);
	return ok;
}
static obs_data_t *StudioData(const std::wstring &file)
{
	obs_data_t *d = obs_data_create_from_json_file(U8(file).c_str());
	if (d && strcmp(obs_data_get_string(d, "belero_estudio"), "1") && strcmp(obs_data_get_string(d, "fyw_estudio"), "1")) // o segundo é o nome antigo
	 { obs_data_release(d); return nullptr; }
	return d;
}
std::vector<StudioInfo> Studios()
{
	std::vector<StudioInfo> v;
	for (int i = 1; i < 100; i++) {
		std::wstring id = std::to_wstring(i);
		if (GetFileAttributesW(StudioFile(id).c_str()) == INVALID_FILE_ATTRIBUTES) continue;
		obs_data_t *d = StudioData(StudioFile(id));
		if (!d) continue;
		obs_data_t *a = obs_data_get_obj(d, "ajustes");
		StudioInfo s{id, W(obs_data_get_string(d, "nome"))};
		if (a) { s.mode = Clamp(atoi(obs_data_get_string(a, "app|modo")), MODE_N); s.accent = Clamp(atoi(obs_data_get_string(a, "app|tema")), ACC_N); obs_data_release(a); }
		v.push_back(s);
		obs_data_release(d);
	}
	return v;
}
static std::wstring StudioTitle(const std::wstring &id)
{
	std::wstring n;
	if (obs_data_t *d = StudioData(StudioFile(id))) { n = W(obs_data_get_string(d, "nome")); obs_data_release(d); }
	return n;
}
std::wstring StudioNew(const std::wstring &name)
{
	for (int i = 1; i < 100; i++) {
		std::wstring id = std::to_wstring(i), was = cfg.studio;
		if (GetFileAttributesW(StudioFile(id).c_str()) != INVALID_FILE_ATTRIBUTES) continue;
		cfg.studio = id;
		if (StudioWrite(id, name.substr(0, 30))) return id;
		cfg.studio = was;
		return L"";
	}
	return L"";
}
bool StudioKeep()
{
	if (!GoodId(cfg.studio)) return false;
	std::wstring n = StudioTitle(cfg.studio);
	return !n.empty() && StudioWrite(cfg.studio, n);
}
// Um caminho de rede num arquivo de outra pessoa faria o Windows se identificar para o computador dela, e há muitos jeitos de disfarçar um.
// Por isso nada aqui procura o que é proibido: só passa o que é conhecido, conferido no texto inteiro.
static bool OwnFile(const std::wstring &s) // um arquivo ou pasta deste PC: C:\pasta\nome
{
#ifdef _WIN32
	const int d = s.size() > 2 && s[1] == L':' && (s[2] == L'\\' || s[2] == L'/') ? s[0] | 32 : 0;
	if (d < 'a' || d > 'z') return false;
	size_t i = 3;
	const wchar_t *const bad = L":*?\"<>|";
#else
	if (s.empty() || (s[0] != L'\\' && s[0] != L'/')) return false;
	size_t i = 1;
	const wchar_t *const bad = L""; // aqui esses sinais cabem num nome
#endif
	for (size_t e; i < s.size(); i = e + 1) {
		e = min(s.find_first_of(L"\\/", i), s.size());
		bool name = false;
		for (size_t k = i; k < e; k++) {
			if (s[k] < 32 || wcschr(bad, s[k])) return false;
			name |= s[k] != L'.' && s[k] != L' ';
		}
		if (!name) return false; // duas barras seguidas, "." ou ".."
	}
	return true;
}
// No navegador do OBS, http://absolute/ é outro nome para os arquivos do PC e da rede: o site precisa ter ponto, ser localhost ou um número entre [ ].
static bool OwnSite(const std::wstring &s)
{
	for (wchar_t c : s) if (c < 32) return false; // o navegador tira a quebra de linha do meio do endereço
	const size_t a = !_wcsnicmp(s.c_str(), L"https://", 8) ? 8 : !_wcsnicmp(s.c_str(), L"http://", 7) ? 7 : 0;
	if (!a) return false;
	std::wstring h = s.substr(a, s.find_first_of(L"\\/?#", a) - a);
	h.erase(0, h.rfind(L'@') + 1); // antes do @ não é o site
	return h.find(L'.') != h.npos || h[0] == L'[' || (!_wcsnicmp(h.c_str(), L"localhost", 9) && (h.size() == 9 || h[9] == L':')); // localhostx já seria outro computador da rede
}
static bool OwnPage(const std::wstring &s) // um site ou uma página deste PC, como as que o app cria: file:///C:/pasta/nome.html?v=2
{
	if (OwnSite(s)) return true;
	if (_wcsnicmp(s.c_str(), L"file:///", 8)) return false;
	std::wstring f = s.substr(8, s.find_first_of(L"?#", 8) - 8);
#ifndef _WIN32
	if (f.compare(0, 1, L"/")) f = L"/" + f;
#endif
	return OwnFile(f);
}
// Nos ajustes de um filtro o texto é livre. Com barra, só passa se for inteiro um arquivo deste PC ou uma página.
static bool OwnText(const std::wstring &s) { return s.find_first_of(L"\\/") == s.npos || OwnFile(s) || OwnPage(s); }
// Com o nome de uma fonte no lugar do de um filtro, o OBS abriria o microfone ou uma página sem aparecer no painel. Os do próprio app não vêm num arquivo.
static bool OwnFilt(const char *id)
{
	const char *q;
	for (size_t i = 0; obs_enum_filter_types(i, &q); i++) if (!strcmp(q, id)) return strncmp(id, "fyw_", 4) != 0;
	return false;
}
static void FarDrop(obs_data_t *d, int deep = 0)
{
	std::vector<std::string> gone;
	for (obs_data_item_t *i = obs_data_first(d); i; obs_data_item_next(&i)) {
		const auto t = obs_data_item_gettype(i);
		if (t == OBS_DATA_STRING && !OwnText(W(obs_data_item_get_string(i)))) gone.push_back(obs_data_item_get_name(i));
		else if (t == OBS_DATA_OBJECT || t == OBS_DATA_ARRAY) {
			if (deep > 20) { gone.push_back(obs_data_item_get_name(i)); continue; }
			if (t == OBS_DATA_OBJECT) {
				if (obs_data_t *o = obs_data_item_get_obj(i)) { FarDrop(o, deep + 1); obs_data_release(o); }
			} else if (obs_data_array_t *a = obs_data_item_get_array(i)) {
				for (size_t k = obs_data_array_count(a); k-- > 0;) {
					obs_data_t *o = obs_data_array_item(a, k);
					const char *id = obs_data_get_string(o, "id");
					// O filtro VST carrega um programa do disco: só entra o que a própria pessoa escolher. No primeiro nível, cada lista é a dos filtros de uma peça.
					if (strstr(id, "vst") || (!deep && !OwnFilt(id))) obs_data_array_erase(a, k);
					else FarDrop(o, deep + 1);
					obs_data_release(o);
				}
				obs_data_array_release(a);
			}
		}
	}
	for (auto &k : gone) obs_data_erase(d, k.c_str());
}
// Estúdio que veio de um arquivo: nada de atalho de teclado, de botão que abre programa ou aperta teclas, de caminho de rede nem de microfone aberto.
// Confere depois de ler, com os valores que o app vai mesmo usar. Quando a pessoa guarda o estúdio, a marca some.
static void StudioClean(Cfg &c)
{
	auto ok = [](const DeckKey &k) {
		if (k.act == DK_VIDEO || k.act == DK_SOUND) return OwnFile(k.arg);
		if (k.act == DK_SITE) return OwnSite(k.arg);
		return k.act != DK_OPEN && k.act != DK_CLOSE && k.act != DK_KEYS; // nos outros, é só o número ou o nome de uma cena
	};
	for (auto *v : {&c.deck, &c.keys}) for (auto &k : *v) {
		k.vk = k.mod = 0; // o atalho vale no PC inteiro: um que veio no arquivo poderia começar a live ou abrir o microfone sem a pessoa querer
		if (!ok(k)) k.arg.clear();
	}
	std::set<std::string> plug;
	for (auto &k : PlugKinds()) plug.insert(k.id);
	std::set<int> ids;
	for (size_t i = 0; i < c.items.size();) {
		Item &t = c.items[i];
		const bool twin = !ids.insert(t.id).second; // dois com o mesmo número: o som ligado de um abriria o microfone do outro
		// Um convidado do arquivo é da sala de outra pessoa: a voz de quem abriu o estúdio iria parar lá.
		// E um plugin com o nome de uma peça do OBS abriria qualquer uma delas, até o microfone, sem aparecer no painel Som.
		if (twin || IsGuest(t) || (t.type == IT_PLUG && !plug.count(U8(t.data)))) {
			if (!twin) c.z.erase(std::remove(c.z.begin(), c.z.end(), t.id), c.z.end());
			c.items.erase(c.items.begin() + i);
			continue;
		}
		if (t.type == IT_WEB && !OwnPage(t.data)) t.data.clear();
		if ((t.type == IT_IMAGE || t.type == IT_VIDEO || t.type == IT_MUSIC || t.type == IT_SLIDES) && !OwnFile(t.data)) t.data.clear();
		if (t.type == IT_WIN || t.type == IT_MON || t.type == IT_CAM) t.data.clear(); // é do outro PC; aqui poderia abrir a janela do mesmo programa
		if (t.type == IT_MICX || t.type == IT_OUT) t.on = false; // o mudo do microfone não vale para eles: a pessoa liga se quiser
		t.hide = false; // nenhum som do arquivo fica fora do painel
		i++;
	}
	c.hideMic = c.hidePc = c.winHide = false; // nem o microfone, nem o som do PC, nem o de um programa
	for (auto &a : c.apps) a.hide = false;
}
bool StudioRead(const std::wstring &id, Past &p)
{
	if (!GoodId(id)) return false;
	obs_data_t *d = StudioData(StudioFile(id));
	if (!d) return false;
	obs_data_t *a = obs_data_get_obj(d, "ajustes"), *f = obs_data_get_obj(d, "filtros");
	const bool other = *obs_data_get_string(d, "importado") != 0;
	if (f) {
		if (other) FarDrop(f);
		p.fx = obs_data_get_json(f);
		obs_data_release(f);
	}
	else p.fx = "{}";
	std::map<std::wstring, std::map<std::wstring, std::wstring>> sec;
	if (a) {
		for (obs_data_item_t *i = obs_data_first(a); i; obs_data_item_next(&i)) {
			std::wstring k = W(obs_data_item_get_name(i)), v = W(obs_data_item_get_string(i));
			size_t b = k.find(L'|');
			if (b == std::wstring::npos) continue;
			for (auto *q : {&k, &v}) for (auto &ch : *q) if (ch == L'\r' || ch == L'\n') ch = L' ';
			sec[k.substr(0, b)][k.substr(b + 1)] = v;
		}
		obs_data_release(a);
	}
	obs_data_release(d);
	if (sec[L"app"].empty()) return false;
	std::wstring t = L"\xFEFF", tmp = dataDir + L"\\abrindo.ini";
	for (auto &q : sec) {
		t += L"[" + q.first + L"]\r\n";
		for (auto &k : q.second) t += k.first + L"=" + k.second + L"\r\n";
	}
	FILE *o = _wfopen(tmp.c_str(), L"wb");
	if (!o) return false;
	fwrite(t.data(), sizeof(wchar_t), t.size(), o);
	fclose(o);
	{
		// Lê os ajustes do outro arquivo com o mesmo código que lê os seus, e devolve os de agora.
		std::lock_guard<std::recursive_mutex> g(itemsMx);
		const Cfg keep = cfg;
		cfg = Cfg();
		iniOther = tmp;
		LoadCfg();
		iniOther.clear();
		if (other) { StudioClean(cfg); GrpTidy(); }
		for (auto &t : cfg.items) SvgFit(t);
		p.c = cfg;
		cfg = keep;
	}
	DeleteFileW(tmp.c_str());
	Cfg &n = p.c;
	for (int i = 0; i < P_COUNT; i++) {
		n.key[i] = cfg.key[i]; n.server[i] = cfg.server[i];
		if (!other) continue;
		n.plat[i] = cfg.plat[i]; // onde a live sai é escolha da pessoa, não do arquivo
		if (n.plat[i]) n.platHide[i] = false;
	}
	if (other) {
		// Os aparelhos são os deste PC, e toda cena mostra a tela ou a janela que a pessoa já mostra agora. O monitor do arquivo não existe aqui:
		// no lugar dele entraria o principal. E sem janela apareceria o monitor inteiro de quem mostra só uma.
		n.camId = cfg.camId; n.micId = cfg.micId; n.deskId = cfg.deskId; n.monId = cfg.monId; n.winId = cfg.winId;
		auto here = [](MyScene &m) { m.mon = cfg.monId; m.win = cfg.winId; };
		for (auto &m : n.pad) here(m);
		for (auto &m : n.mine) here(m);
		here(n.base);
		n.micOn = cfg.micOn; n.pauseMute = cfg.pauseMute; // o mudo do microfone também continua como estava
		// E o que a pessoa calou no som do PC não volta para a live: nem a conversa de um programa mudo, nem a música que ela tirou do VOD.
		n.deskOn &= cfg.deskOn; n.winOn &= cfg.winOn; n.sepSnd |= cfg.sepSnd; n.vodMus |= cfg.vodMus; n.ytMus |= cfg.ytMus;
		for (auto &a : cfg.apps) if (!a.on) {
			bool has = false;
			for (auto &q : n.apps) if (q.exe == a.exe) { has = true; q.on = false; }
			if (!has) n.apps.insert(n.apps.begin(), a);
			for (auto &t : n.items) if (t.type == IT_APPSND && Low(t.data.substr(t.data.rfind(L':') + 1)) == a.exe) t.on = false;
		}
	}
	n.monName = cfg.monName; n.lang = cfg.lang; n.recDir = cfg.recDir; n.channel = cfg.channel; n.twUser = cfg.twUser; n.twPass = cfg.twPass; for (int i = 0; i < 4; i++) n.link[i] = cfg.link[i];
	n.one = cfg.one; n.oneX = cfg.oneX; n.oneY = cfg.oneY; n.oneW = cfg.oneW; n.me = cfg.me; n.simName = cfg.simName; n.simVoz = cfg.simVoz; n.goName = cfg.goName; n.chanOff = cfg.chanOff; n.oneBlock = cfg.oneBlock; n.barDock = cfg.barDock; n.dockX = cfg.dockX; n.dockT = cfg.dockT; n.barRes = cfg.barRes; n.blkX = cfg.blkX; n.blkY = cfg.blkY; n.blkS = cfg.blkS; n.tray = cfg.tray;
	n.studio = id;
	{
		// Os temas da pessoa são do app, e não do estúdio. Dele só vem o que ele está usando, quando não está mais na lista.
		const std::vector<MyLook> his = n.looks;
		n.looks = cfg.looks;
		if (n.blend >= MY_B) {
			int now = 0;
			for (auto &t : his) if (t.id == (n.blend - MY_B) / 2) {
				auto same = [&](const MyLook &q) { const std::wstring a = MyText(q), b = MyText(t); return other ? a.substr(a.find(L'|')) == b.substr(b.find(L'|')) : q.id == t.id; };
				for (auto &q : cfg.looks) if (!now && same(q)) now = q.id;
				if (now) break;
				if (n.looks.size() >= MY_HOLD) { p.full = true; return false; } // sem lugar, o estúdio perderia o tema dele
				n.looks.push_back(t);
				now = t.id;
				for (auto &q : cfg.looks) if (q.id == t.id) now = n.looks.back().id = MyId(cfg.looks); // de outra pessoa, com o número de um que já existe aqui
			}
			n.blend = now ? MY_B + 2 * now + (n.blend & 1) : -1;
		}
	}
	return true;
}
void StudioRename(const std::wstring &id, const std::wstring &name)
{
	if (!GoodId(id)) return;
	obs_data_t *d = StudioData(StudioFile(id));
	if (!d) return;
	obs_data_set_string(d, "nome", U8(name.substr(0, 30)).c_str());
	obs_data_save_json_safe(d, U8(StudioFile(id)).c_str(), "tmp", "bak");
	obs_data_release(d);
}
void StudioDrop(const std::wstring &id)
{
	if (!GoodId(id)) return;
	DeleteFileW(StudioFile(id).c_str());
	DeleteFileW((StudioFile(id) + L".bak").c_str());
}
bool StudioImport(const std::wstring &file)
{
	obs_data_t *d = StudioData(file);
	if (!d) return false;
	obs_data_t *a = obs_data_get_obj(d, "ajustes");
	bool ok = false;
	if (a) {
		// Arquivo de outra pessoa: com esta marca, StudioRead tira o que é perigoso ao abrir e usa os aparelhos deste PC.
		obs_data_set_string(d, "importado", "1");
		obs_data_release(a);
		std::wstring n = W(obs_data_get_string(d, "nome")).substr(0, 30);
		obs_data_set_string(d, "nome", U8(n.empty() ? L"Estúdio" : n).c_str());
		for (int i = 1; i < 100 && !ok; i++) {
			std::wstring f = StudioFile(std::to_wstring(i));
			if (GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES) continue;
			ok = obs_data_save_json_safe(d, U8(f).c_str(), "tmp", "bak");
			break;
		}
	}
	obs_data_release(d);
	return ok;
}
// O arquivo que vai para outra pessoa: sem os convidados (o endereço deles leva a senha da sala) e sem o que só vale neste PC.
bool StudioCopy(const std::wstring &id, const std::wstring &to)
{
	if (!GoodId(id) || GetFileAttributesW(to.c_str()) != INVALID_FILE_ATTRIBUTES) return false;
	obs_data_t *d = StudioData(StudioFile(id));
	if (!d) return false;
	bool ok = false;
	if (obs_data_t *a = obs_data_get_obj(d, "ajustes")) {
		std::set<std::string> mine = {"app|meu_nome", "app|canal", "twitch|conta", "app|grav_pasta", "app|camera", "app|microfone", "app|saida_som", "app|monitor", "app|janela", "app|estudio"};
		std::set<std::string> sec = {"telas|"};
		std::vector<std::string> all;
		auto part = [](const std::string &k) { return k.substr(0, k.find('|') + 1); };
		for (obs_data_item_t *i = obs_data_first(a); i; obs_data_item_next(&i)) {
			const std::string k = obs_data_item_get_name(i), v = obs_data_item_get_string(i), at = part(k), what = k.substr(at.size());
			const bool item = at.rfind("item", 0) == 0;
			all.push_back(k);
			if (v.find("/convidado.html?") != v.npos) { if (item) sec.insert(at); else mine.insert(k); }
			// Cada cena guarda a sua tela, e um item de monitor, webcam ou som guarda o aparelho: o de uma webcam pode ter até o número de série.
			if (at.rfind("cena", 0) == 0 && (what == "monitor" || what == "janela")) mine.insert(k);
			const int t = item && what == "tipo" ? atoi(v.c_str()) : -1;
			if ((t == IT_MON || t == IT_CAM || t == IT_MICX || t == IT_OUT) && strcmp(obs_data_get_string(a, (at + "dado").c_str()), "default")) mine.insert(at + "dado"); // o padrão existe em todo PC
		}
		for (auto &k : all) if (mine.count(k) || sec.count(part(k))) obs_data_erase(a, k.c_str());
		obs_data_release(a);
		ok = obs_data_save_json(d, U8(to).c_str());
	}
	obs_data_release(d);
	return ok;
}
static void OptRead(const wchar_t *sec, const std::wstring &k, SndOpt &o)
{
	int v[7] = {};
	if (swscanf_s(GS(sec, k.c_str()).c_str(), L"%d,%d,%d,%d,%d,%d,%d", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6) < 6) return;
	o.ch = min(3, max(0, v[0]));
	o.late = min(5000, max(-950, v[1]));
	o.pan = min(100, max(0, v[2]));
	o.amp = min(4, max(0, v[3]));
	o.kind = min(1, max(0, v[4]));
	o.hear = v[5] != 0;
	o.voz = min(VOZ_COUNT - 1, max(0, v[6]));
}
static obs_source_t *SndSrc(int e) { if (e == -1) return mic; if (e == -2) return desk; auto i = made.find(e); return i == made.end() ? nullptr : i->second.src; }
