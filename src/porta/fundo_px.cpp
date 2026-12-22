// Trocar o fundo da webcam (no Windows, fundo.cpp). Quem acha a pessoa são redes que hoje rodam no Windows ML; fora dele ainda não há.
// O filtro "fyw_fundo" não é registrado e BackLook devolve false. A escolha guardada volta para "Normal", para a tela não dizer
// que o quarto está desfocado quando ele está aparecendo.
#include "porta.h"
#include "../engine.h"
#include <util/base.h>
void RegisterBack()
{
	if (cfg.bgMode) blog(LOG_WARNING, "Fundo: a webcam sai com o fundo normal, porque desfocar e recortar ainda nao existem nesta plataforma");
	cfg.bgMode = 0;
}
bool BackLook(std::vector<uint8_t> &, int &w, int &h) { w = h = 0; return false; }
