// Overlays animados: o que cada um guarda e como a tela de escolher conversa com eles.
#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>
enum { AK_MOLDURA, AK_NOME, AK_REDES, AK_TEXTO, AK_TELA, AK_FUNDO, AK_MOLTELA, ARTE_K, ARTE_E = 20, ARTE_IN = 8, ARTE_LOOP = 6, REDE_DISCORD = 100, REDE_SITE = 101 };
struct Arte {
	int k = 0, e = 0;
	unsigned c[3] = {0xC0FF2C, 0x7A3CFF, 0xFFFFFF}; // as duas do tema e a das letras
	int bold = 1, in = 2, loop = 0, vel = 50, glow = 50, thick = 40, plate = 1, again = 0, mins = 5; // again: aparece e some, em segundos
	std::wstring font = L"Montserrat", text, sub;
	std::vector<std::pair<int, std::wstring>> net; // a rede e o @
};
std::wstring ArteTexto(const Arte &a);
Arte ArteLe(const std::wstring &s);
bool ArteCola(const std::wstring &data); // moldura e tela cheia: o lugar não é a pessoa que escolhe
void ArteQuadro(float asp, bool tela = false);              // prepara a moldura para a webcam desta proporção
float ArteFolga();
std::unique_ptr<Gdiplus::FontFamily> ArteFamilia(const std::wstring &name, bool bold); // a letra, das do app ou das do computador
void ArteNaTela(int w, int h);
void RegisterArte();
void ArteEncerra();
struct ArteP;
ArteP *ArteNova(const std::wstring &data);
void ArteFim(ArteP *p);
void ArteTamanho(const ArteP *p, float &w, float &h);
void ArteDesenha(ArteP *p, float w, float h, float px, double T);
struct ArteCard { std::wstring data; int w, h; bool on = true; }; // on: está na parte da tela que aparece
void ArteMinis(const std::vector<ArteCard> &v, HWND to, UINT msg); // vazio: para de desenhar
void ArtePinta(Gdiplus::Graphics *g, int i, const Gdiplus::RectF &r);
void ArteDeNovo(int i);
void ArteSolta();
extern void (*arteIcone)(int id, Gdiplus::Graphics &g, float s);
extern Gdiplus::FontCollection *arteFontes;
