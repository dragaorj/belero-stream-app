// O que as partes da camada emprestam umas às outras, e as poucas funções nossas que o código comum chama fora do Windows.
// Tudo que começa com Px não existe no Windows.
#pragma once
#ifndef _WIN32
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>
typedef struct _cairo_surface cairo_surface_t;
typedef struct _cairo_font_face cairo_font_face_t;

int wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show); // main.cpp

// ---------- sistema.cpp (que também tem o main: ajusta LC_CTYPE para UTF-8, deixa LC_NUMERIC em "C" e chama wWinMain com SW_SHOWNORMAL) ----------
std::string PxU8(LPCWSTR s, int n = -1);
std::wstring PxW(const char *s, int n = -1);
std::string PxCaminho(LPCWSTR f); // UTF-8 com / no lugar de \ e sem o \\?\ do começo
std::wstring PxCaminhoW(const std::string &f); // o contrário: com \, como o código comum espera
std::wstring PxMostra(std::wstring f); // o caminho como a pessoa conhece, com /
int PxPilha(HANDLE thread, DWORD64 *out, int most); // onde a outra linha de execução está; 0 se não deu

// ---------- feito pelo CMake (cmake/recursos.cmake) a partir do app.rc ----------
const void *PxRecurso(int id, size_t &n); // RCDATA pelo número; os ícones (1 a 6) são o arquivo .ico. nullptr se não existe

// ---------- janela.cpp ----------
std::wstring PxEscolhe(HWND h, bool folder, const wchar_t *what, const wchar_t *ext); // "*.png;*.jpg"; vazio se a pessoa desistiu. Mensagens continuam andando
struct PxNativa { unsigned long id = 0; void *display = nullptr, *view = nullptr; }; // X11: id e display; Mac: view (NSView)
bool PxJanelaNativa(HWND h, PxNativa &o); // vale também para as janelas filhas, onde o motor desenha
cairo_surface_t *PxSuperficie(HDC d); // onde esse DC desenha; continua sendo dele
void PxSuperficieMudou(HDC d); // depois de desenhar nela
extern std::wstring (*PxTr)(const std::wstring &); // o Tr do main.cpp, que ele põe aqui; até lá, os textos da camada saem em português

// ---------- gdip.cpp ----------
// A letra com esse nome: primeiro as privadas (AddMemoryFont), depois as do sistema. Nunca nulo; continua sendo do gdip.cpp.
cairo_font_face_t *PxLetra(const wchar_t *name, int weight, bool italic = false);

// ---------- imagens_px.cpp ----------
// Abre a imagem em BGRA com a cor já multiplicada pela transparência. orient: quanto ainda falta girar, de 1 a 8 (EXIF). Hoje é sempre 1: a imagem já sai de pé.
bool PxImagem(LPCWSTR f, std::vector<uint32_t> &px, int &w, int &h, int &orient);
bool PxSvg(const std::wstring &f, int side, std::vector<uint32_t> &px, int &w, int &h); // side: o lado maior
bool PxImagemMem(const void *b, size_t n, std::vector<uint32_t> &px, int &w, int &h, int &orient);

// ---------- motor.cpp ----------
std::wstring PxMotivo(); // por que a última fonte não pôde ser criada nesta plataforma, já em Tr(); vazio se foi outro erro

// ---------- apps_px.cpp ----------
bool PxIcone(const std::wstring &prog, int side, std::vector<uint32_t> &px, int &w, int &h); // o ícone de um programa, no mesmo formato
#endif
