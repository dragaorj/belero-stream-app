// A Simone (no Windows, voice.cpp). Fora dele ainda não há quem escute nem quem fale: VoiceStart e SimStart devolvem o aviso, que a tela mostra,
// SimHas é false (a parte da IA nem aparece) e nada aqui abre o microfone.
#include "porta.h"
#include "../engine.h"
#include <util/base.h>
std::atomic<int> voiceSt{0}, simGet{-1};
std::atomic<bool> simCheck{false};
std::wstring simDir, voiceLang = L"pt-BR", voiceName = L"Simone";
int voiceWho = 0;
void SimTry(const std::wstring &) {}
static const wchar_t *NAO = L"“Comando de voz” ainda não funciona neste sistema.";
std::wstring VoiceStart(HWND, const std::vector<std::wstring> &) { return NAO; }
void VoiceStop() { voiceSt = 0; }
void VoiceNames(HWND, const std::vector<std::wstring> &) {}
// Só existem para responder a um comando de voz ou com "Ler em voz alta", que a tela não deixa ligar aqui.
void VoiceSay(const std::wstring &) { blog(LOG_DEBUG, "Voz: sem fala nesta plataforma"); }
void ReadSay(const std::wstring &t, const std::wstring &)
{
	static bool said;
	if (!t.empty() && !said) { said = true; blog(LOG_WARNING, "Voz: ler em voz alta ainda nao existe nesta plataforma"); }
}
bool SimHas() { return false; }
bool SimReady(bool) { return false; }
bool SimFits() { return false; }
bool SimUp() { return false; }
std::wstring SimStart(HWND, const std::vector<std::wstring> &, const std::wstring &) { return NAO; }
void SimSend(const std::wstring &) {}
void SimGet(HWND) { simGet = -1; }
void SimStop() { simGet = -1; voiceSt = 0; }
void SimDrop() { SimStop(); }
