// O motor do OBS fora do Windows. O engine.cpp continua falando com os nomes do Windows ("dshow_input", "monitor_id"...)
// e o motor.cpp troca pelos da plataforma. Só o engine.cpp inclui este arquivo, depois do obs.h.
#pragma once
#ifndef _WIN32
#include <windows.h>
#include <obs.h>
#include <string>
#include <vector>
#include "../engine.h"

// ---------- motor.cpp ----------
std::string PxMotorDir(); // onde está o motor: a pasta "motor" ao lado do app ou, sem ela, OBS_DIR_U8
bool PxInicia(const char *lang, const char *cfgDir); // obs_startup, com obs_set_nix_platform antes e as pastas de dados
const char *PxGraficos(); // o módulo de vídeo: "libobs-opengl"
bool PxCarrega(const char *mod); // "win-capture", "obs-text"... abre o par da plataforma; true também quando aqui ele não é preciso. Anota no log o que faltou
struct PxPlug { std::string name, file, data; };
std::vector<PxPlug> PxPlugins(); // os instalados pela pessoa no OBS; sem os que PxCarrega já abriu
bool PxTela(HWND h, gs_window &w);
// O mesmo que Devices: 0 webcam, 1 microfone, 2 monitor, 3 janela, 4 saída de som. src pode ser nulo.
// Monitor: id igual ao DeviceID de EnumDisplayDevicesW, o principal em primeiro. Janela: "título:classe:programa", com # e : trocados por #22 e #3A,
// para o que está salvo valer depois de reiniciar; o número da janela de agora é achado em PxAtualiza.
std::vector<Dev> PxAparelhos(int what, obs_source_t *src);
std::string PxCamTamanho(const std::string &dev, bool big); // o melhor tamanho 16:9 com 30 quadros; "1280x720" se não souber

// Cria com o id e os ajustes do Windows. Sem par na plataforma: anota no log, guarda o motivo para PxMotivo e devolve nullptr.
// Os ajustes com os nomes do Windows continuam guardados junto dos traduzidos: quem lê "monitor_id" ainda acha.
obs_source_t *PxCria(const char *id, const char *name, obs_data_t *d, obs_data_t *hot, bool priv);
void PxAtualiza(obs_source_t *s, obs_data_t *d);
const char *PxId(const obs_source_t *s); // o id do Windows, se a fonte nasceu com ele; senão, o de verdade

const char *PxTipo(const char *id); // o mesmo que obs_get_latest_input_type_id, que no Linux derruba o app quando o tipo não existe
// Codificadores: o engine.cpp pede o da NVIDIA; sem ele, vale o da placa que houver (VAAPI no Linux, VideoToolbox no Mac). nullptr se não há nenhum.
const char *PxCodec(const char *id);
obs_encoder_t *PxVideo(const char *id, const char *name, obs_data_t *d, obs_data_t *hot);

// Até o libobs 32 só havia o tipo; o ligado e desligado veio depois.
#if LIBOBS_API_MAJOR_VER < 33
inline void obs_source_set_monitoring_enabled(obs_source_t *s, bool on) { obs_source_set_monitoring_type(s, on ? OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT : OBS_MONITORING_TYPE_NONE); }
#endif

// Os caminhos vão para o OBS com /.
inline std::string PxBarra(const char *f) { std::string s = f ? f : ""; for (char &c : s) if (c == '\\') c = '/'; return s; }
inline void PxTexto(obs_data_t *d, const char *k, const char *v)
{
	for (const char *q : {"path", "directory", "file", "local_file", "image_path", "value"}) if (!strcmp(k, q)) { obs_data_set_string(d, k, PxBarra(v).c_str()); return; }
	obs_data_set_string(d, k, v);
}
inline obs_data_t *PxLe(const char *f) { return obs_data_create_from_json_file(PxBarra(f).c_str()); }
inline obs_data_t *PxLeSeguro(const char *f, const char *bak) { return obs_data_create_from_json_file_safe(PxBarra(f).c_str(), bak); }
inline bool PxGuarda(obs_data_t *d, const char *f, const char *tmp, const char *bak) { return obs_data_save_json_safe(d, PxBarra(f).c_str(), tmp, bak); }
#ifndef PORTA_MOTOR_CPP
#define obs_startup(lang, dir, store) PxInicia(lang, dir)
#define obs_source_create(id, name, d, hot) PxCria(id, name, d, hot, false)
#define obs_source_create_private(id, name, d) PxCria(id, name, d, nullptr, true)
#define obs_video_encoder_create(id, name, d, hot) PxVideo(id, name, d, hot)
#define obs_get_latest_input_type_id(id) PxTipo(id)
#define obs_source_update(s, d) PxAtualiza(s, d)
#define obs_source_get_id(s) PxId(s)
#define obs_source_get_unversioned_id(s) PxId(s)
#define obs_data_set_string(d, k, v) PxTexto(d, k, v)
#define obs_data_create_from_json_file(f) PxLe(f)
#define obs_data_create_from_json_file_safe(f, bak) PxLeSeguro(f, bak)
#define obs_data_save_json_safe(d, f, tmp, bak) PxGuarda(d, f, tmp, bak)
#endif
#endif
