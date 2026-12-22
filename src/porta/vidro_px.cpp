// O fundo de vidro (no Windows, vidro.cpp, pelo compositor de lá). No Linux e no Mac ainda não há: quem desfoca o que está atrás de
// uma janela é o ambiente da pessoa, e cada um tem o seu jeito. Backdrop devolve false, e o app desenha o tema de vidro sem o desfoque.
#include "porta.h"
#include "../engine.h"
#include <util/base.h>
bool BackdropOn() { return false; }
bool BackdropPaint(const void *, int, int, RECT) { return false; }
bool Backdrop(HWND, bool on, float)
{
	static bool said;
	if (on && !said) { said = true; blog(LOG_INFO, "Vidro: sem desfoque do fundo nesta plataforma"); }
	return !on;
}
