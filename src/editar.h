// Edição automática: corta os silêncios e salva outro vídeo.
#pragma once
#include <functional>
#include <string>
enum { ED_OK, ED_FAIL, ED_FORMAT, ED_DISK, ED_MUTE, ED_NONE, ED_CANCEL };
struct EditResult { int code; std::wstring in, out; int was, now; std::string log; }; // tempos em segundos
typedef void (*EditDone)(EditResult *); // chamado em outra linha de execução; quem recebe apaga
bool EditMain(int &code); // verdadeiro quando este processo é o que edita
void EditAdd(const std::wstring &file, int mode, int ms, EditDone done); // mode 0: sem voz, 1: sem som nenhum
void EditCancel();
void EditPause(bool on); // segura enquanto há live ou gravação
bool EditWaiting();
int EditPercent(); // -1: nada em andamento
int EditLeft();
