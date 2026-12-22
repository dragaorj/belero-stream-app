// Cortar os silêncios da gravação (no Windows, editar.cpp, com o Media Foundation). Fora dele ainda não há.
// A tela não deixa ligar. Se mesmo assim chegar um pedido, ele volta como falha, e o vídeo original fica como está.
#include "porta.h"
#include "../engine.h"
#include "../editar.h"
#include <thread>
bool EditMain(int &) { return false; }
void EditAdd(const std::wstring &file, int, int, EditDone done)
{
	if (done) std::thread([=] { done(new EditResult{ED_FAIL, file, L"", 0, 0, "ainda nao existe nesta plataforma"}); }).detach(); // em outra linha, como o original
}
void EditCancel() {}
void EditPause(bool) {}
bool EditWaiting() { return false; }
int EditPercent() { return -1; }
int EditLeft() { return 0; }
