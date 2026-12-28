#include <thread>
#include <atomic>
#include <mutex>
#include <array>
#include <set>
// Belero Stream: janela, menus e desenho. As cores e medidas vêm do sistema de design no Figma.
#include <random>
#include "pacote.h"
#include "engine.h"
#include "editar.h"
#include "homem.h"
#include "idioma.h"
#include <windowsx.h>
#include <algorithm>
using std::max;
using std::min;
#include <objidl.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <commdlg.h>
#include <sstream>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <functional>
#include <map>
#include <cmath>
#include <cwctype>
#include <regex>
#ifndef _WIN32
#include "porta/porta.h"
#include <sys/stat.h>
#endif
using namespace Gdiplus;
#include "arte.h"

// ---------- sistema de design ----------
struct Mode { const wchar_t *name; DWORD base, panel, block, raised, text, soft, faint, border, live, ok, warn, edit; };
static const Mode MODES[] = {
	{L"Escuro", 0xFF000000, 0xFF0D0E0E, 0xFF181A1A, 0xFF262929, 0xFFF4F5F2, 0xFFA3A69F, 0xFF686B64, 0xFF262929, 0xFFFF3B30, 0xFF30D158, 0xFFFFB020, 0xFF181A1A},
	{L"Claro", 0xFFE9EAEE, 0xFFF4F4F7, 0xFFFFFFFF, 0xFFE2E3E9, 0xFF111216, 0xFF5B5E68, 0xFF9A9DA6, 0xFFDCDDE3, 0xFFE0241A, 0xFF18A243, 0xFFC27400, 0xFFFFFFFF},
	{L"Rosa", 0xFFF9D3E4, 0xFFFBE0EC, 0xFFFDEDF4, 0xFFF5BFD7, 0xFF3A1028, 0xFF7A3F5C, 0xFFA86E8B, 0xFFF0B3CE, 0xFFE0241A, 0xFF18A243, 0xFFC27400, 0xFFFDEDF4},
	{L"Rosinha", 0xFFF3DCE5, 0xFFF8E6ED, 0xFFFCF1F5, 0xFFEFD0DC, 0xFF33242C, 0xFF705361, 0xFF9A7F8B, 0xFFEBCBD8, 0xFFE0241A, 0xFF18A243, 0xFFC27400, 0xFFFCF1F5},
	{L"Cinza", 0xFFD6D8DE, 0xFFE1E3E8, 0xFFECEDF1, 0xFFCBCED6, 0xFF0E0F14, 0xFF4F525C, 0xFF7C808C, 0xFFC6C9D2, 0xFFE0241A, 0xFF18A243, 0xFFC27400, 0xFFECEDF1},
	{L"Roxo", 0xFFDFD3F6, 0xFFE9E0FA, 0xFFF3EDFD, 0xFFD5C6F2, 0xFF17122B, 0xFF564F6D, 0xFF7F7699, 0xFFD3C4F0, 0xFFE0241A, 0xFF18A243, 0xFFC27400, 0xFFF3EDFD},
	{L"Vidro claro", 0xFF3A4654, 0x24FFFFFF, 0x1FFFFFFF, 0x38FFFFFF, 0xFFFFFFFF, 0xE0FFFFFF, 0xB3FFFFFF, 0x33FFFFFF, 0xFFFF3B30, 0xFF30D158, 0xFFFFB020, 0xFF5A6674},
	{L"Vidro escuro", 0xFF0A0F17, 0x4D000000, 0x14FFFFFF, 0x26FFFFFF, 0xFFFFFFFF, 0xD9FFFFFF, 0xA6FFFFFF, 0x26FFFFFF, 0xFFFF3B30, 0xFF30D158, 0xFFFFB020, 0xFF1C2330},
	{L"Preto total", 0xFF000000, 0xFF0A0A0B, 0xFF151517, 0xFF232326, 0xFFF5F5F6, 0xFFA6A7AD, 0xFF6A6B72, 0xFF232326, 0xFFFF3B30, 0xFF30D158, 0xFFFFB020, 0xFF151517},
	{L"Oceano", 0xFF07131F, 0xFF0C1C2C, 0xFF13283B, 0xFF1D3750, 0xFFEAF5FC, 0xFF9DB8CB, 0xFF64829A, 0xFF1D3750, 0xFFFF3B30, 0xFF30D158, 0xFFFFB020, 0xFF13283B},
	{L"Floresta", 0xFF0B1510, 0xFF111E17, 0xFF192B21, 0xFF253C2F, 0xFFEDF6EF, 0xFFA3BAAA, 0xFF6B8574, 0xFF253C2F, 0xFFFF3B30, 0xFF30D158, 0xFFFFB020, 0xFF192B21},
	{L"Vinho", 0xFF190A10, 0xFF231018, 0xFF321923, 0xFF482532, 0xFFFBEEF1, 0xFFCBA5AF, 0xFF95707B, 0xFF482532, 0xFFFF3B30, 0xFF30D158, 0xFFFFB020, 0xFF321923},
	{L"Neon", 0xFF0D0818, 0xFF150E25, 0xFF20163A, 0xFF302253, 0xFFF4F0FF, 0xFFB0A3D4, 0xFF7A6CA3, 0xFF302253, 0xFFFF3B30, 0xFF30D158, 0xFFFFB020, 0xFF20163A},
	{L"Café", 0xFF17110D, 0xFF211913, 0xFF2F241C, 0xFF433429, 0xFFF8F1EA, 0xFFC3AE9C, 0xFF8E7867, 0xFF433429, 0xFFFF3B30, 0xFF30D158, 0xFFFFB020, 0xFF2F241C},
	{L"Céu", 0xFFCFE4F7, 0xFFDDEDFA, 0xFFEEF6FD, 0xFFBAD7F1, 0xFF0C2136, 0xFF3E5871, 0xFF728DA6, 0xFFB5D3EE, 0xFFE0241A, 0xFF18A243, 0xFFB86E00, 0xFFEEF6FD},
	{L"Menta", 0xFFCDEBDD, 0xFFDBF2E7, 0xFFEDF9F3, 0xFFB8DFCD, 0xFF0D2A1E, 0xFF3B5D51, 0xFF6F9384, 0xFFB3DBC8, 0xFFE0241A, 0xFF18A243, 0xFFB86E00, 0xFFEDF9F3},
	{L"Pêssego", 0xFFFADCC9, 0xFFFCE7DA, 0xFFFEF3EC, 0xFFF5C9AF, 0xFF3A1B0C, 0xFF714935, 0xFFA67E68, 0xFFF2C4A8, 0xFFE0241A, 0xFF18A243, 0xFFB86E00, 0xFFFEF3EC},
	{L"Areia", 0xFFE8DECB, 0xFFF0E9DB, 0xFFF9F5EC, 0xFFDCCFB6, 0xFF2A2214, 0xFF5D523C, 0xFF91856C, 0xFFD9CBB1, 0xFFE0241A, 0xFF18A243, 0xFFB86E00, 0xFFF9F5EC},
};
static_assert(sizeof MODES / sizeof *MODES == MODE_N);
struct Accent { const wchar_t *name; DWORD bg, fg; };
static const Accent ACCENTS[] = {
	{L"Lima", 0xFFC0FF2C, 0xFF0C1002}, {L"Azul", 0xFF4A6CF7, 0xFFFFFFFF}, {L"Violeta", 0xFFA78BFA, 0xFF170B30},
	{L"Coral", 0xFFFF7A59, 0xFF1E0A04}, {L"Rosa", 0xFFFF4FA3, 0xFFFFFFFF}, {L"Rosa suave", 0xFFEFA9C4, 0xFF4A1A30},
	{L"Sem cor", 0xFF0E0F1A, 0xFFFFFFFF}, {L"Roxo", 0xFF7B2FF2, 0xFFFFFFFF},
	{L"Sua cor", 0, 0}, // a 8 é a que a pessoa escolhe; daqui em diante, a cor de cada tema
	{L"Preto total", 0xFFF4F4F5, 0xFF0E0F12},
	{L"Oceano", 0xFF38D3E8, 0xFF04222A},
	{L"Floresta", 0xFF6FDB8B, 0xFF08210F},
	{L"Vinho", 0xFFFF7C93, 0xFF34060F},
	{L"Neon", 0xFFFF5CD6, 0xFF2E0526},
	{L"Café", 0xFFF0B26B, 0xFF2C1804},
	{L"Céu", 0xFF0B66D0, 0xFFFFFFFF},
	{L"Menta", 0xFF0A7550, 0xFFFFFFFF},
	{L"Pêssego", 0xFFC2410C, 0xFFFFFFFF},
	{L"Areia", 0xFF7A5A17, 0xFFFFFFFF},
	{L"Sol", 0xFFFFD02E, 0xFF1B1505},
	{L"Laranja", 0xFFFF6B1A, 0xFF1F0B00},
	{L"Ladrão de Carro", 0xFFDB2479, 0xFFFFFFFF}, {L"Ladrão de Carro", 0xFFFF5FA8, 0xFF2B0718},
	{L"Exílio", 0xFF8E2F1B, 0xFFFFFFFF}, {L"Exílio", 0xFFC79A55, 0xFF1C1104},
};
static_assert(sizeof ACCENTS / sizeof *ACCENTS == ACC_N);
// A cor de destaque que cada tema já traz; -1 fica com a que a pessoa escolheu.
static const int DEF[MODE_N] = {-1, -1, 4, 5, 6, 7, -1, -1, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18};
// O que está sendo desenhado agora num bloco com cor própria; nulo é a cor do tema.
struct Skin { Mode m; bool dark; Accent a; DWORD to = 0; }; // to: a segunda cor de um bloco em degradê
static const Skin *skin;
static void Care(Mode &m, bool dark);
static Accent CareA(Accent a);
static int ModeNow() { return (cfg.solid || cfg.contrast) && (cfg.mode == 6 || cfg.mode == 7) ? 0 : cfg.mode; } // sem transparência, o vidro vira o tema escuro
static const Mode &M()
{
	if (skin) return skin->m;
	const int i = ModeNow();
	if (!cfg.contrast && !cfg.blind) return MODES[i];
	static Mode m;
	static int key = -1;
	if (const int k = i * 100 + cfg.contrast * 10 + cfg.blind; k != key) { key = k; m = MODES[i]; Care(m, i == 0 || (i >= 6 && i <= 13)); }
	return m;
}
static bool Glass() { return !skin && !cfg.solid && !cfg.contrast && (cfg.mode == 6 || cfg.mode == 7); }
static bool AppDark() { return cfg.mode == 0 || (cfg.mode >= 6 && cfg.mode <= 13); } // o app inteiro
static bool DarkMode() { return skin ? skin->dark : AppDark(); } // o bloco que está sendo desenhado: a pessoa pode ter pintado ele de outra cor
static void ThemeSet(int i);
static bool WinDark();
static void SysSync();
static void BlendSet(int i);
enum { NEVOA = 16 };
// "Sem cor" é preto no claro e branco no escuro.
enum { ACC_RGB = 0x1000000 }; // com isto, o número já é a cor: a de um tema da pessoa
static float Contrast(DWORD a, DWORD b);
static const Accent &AccentOf(int i)
{
	static const Accent white = {L"Sem cor", 0xFFF4F4F5, 0xFF0E0F12};
	static Accent own_[2] = {{L"Sua cor", 0, 0}, {L"Sua cor", 0, 0}};
	if (i == 8 || i & ACC_RGB) {
		Accent &own = own_[i == 8];
		const unsigned c = i == 8 ? cfg.accRgb : i & 0xFFFFFF;
		own.bg = 0xFF000000 | c;
		own.fg = Contrast(own.bg, 0xFFFFFFFF) < 3.6f ? 0xFF12140A : 0xFFFFFFFF;
		return own;
	}
	return i == 6 && DarkMode() ? white : ACCENTS[i];
}
static const Accent &A()
{
	if (skin) return skin->a;
	if (!cfg.contrast && cfg.blind != 4) return AccentOf(cfg.accent);
	static Accent a;
	return a = CareA(AccentOf(cfg.accent));
}
// Temas mesclados: cada bloco com uma cor. Ordem: fundo, barra de baixo, os cinco painéis, páginas e menu das opções.
struct Blend { const wchar_t *a, *b; int mode, accent; unsigned c[9], g[3]; }; // g: as luzes do degradê, em cima à esquerda, à direita e embaixo
static const Blend BLENDS[] = {
	{L"Lima", L"Violeta", 1, 0, {0xE4E4E6, 0x0B0B0C, 0x0B0B0C, 0xFFFFFF, 0xA69BF0, 0xFFFFFF, 0x0B0B0C, 0xFFFFFF, 0x0B0B0C}},
	{L"Coral", L"Vinho", 12, 3, {0x210A14, 0x3D1424, 0xFF7A59, 0x3D1424, 0xFFC9A6, 0x3D1424, 0x7A1F3D, 0x3D1424, 0xFF7A59}},
	{L"Oceano", L"Areia", 17, 10, {0xE8DECB, 0x0C2B3E, 0x0C2B3E, 0xF9F5EC, 0x8AD6E3, 0xF9F5EC, 0x14506B, 0xF9F5EC, 0x0C2B3E}},
	{L"Menta", L"Floresta", 10, 11, {0x0B1510, 0x16271D, 0xA5E8CB, 0x16271D, 0x14532D, 0x16271D, 0xDDF6EA, 0x16271D, 0xA5E8CB}},
	{L"Rosa", L"Vinho", 2, 4, {0xF9D3E4, 0x5A1230, 0x5A1230, 0xFDEDF4, 0xFF9CC8, 0xFDEDF4, 0xA3164E, 0xFDEDF4, 0x5A1230}},
	{L"Azul", L"Coral", 9, 3, {0x0A1026, 0x141C3D, 0x2A4BE8, 0x141C3D, 0xFF8A5C, 0x141C3D, 0xD3DEFF, 0x141C3D, 0x2A4BE8}},
	{L"Céu", L"Pêssego", 1, 6, {0xF1F2F6, 0xFFFFFF, 0xBFE0FA, 0xFFFFFF, 0xFFD3B8, 0xFFFFFF, 0xDCD2FB, 0xFFFFFF, 0xBFE0FA}},
	{L"Preto total", L"Claro", 1, 6, {0xDFE0E4, 0x0B0B0C, 0x0B0B0C, 0xFFFFFF, 0x0B0B0C, 0xFFFFFF, 0x0B0B0C, 0xFFFFFF, 0x0B0B0C}},
	// Daqui em diante, o fundo é um degradê e os blocos neutros deixam ele passar.
	{L"Lima", L"Coral", 1, 19, {0xE0DFDD, 0x0B0B0C, 0xFFFFFF, 0xF6EC35, 0xFF9A52, 0x0B0B0C, 0xFFFFFF, 0xFFFFFF, 0x0B0B0C}, {0xD6E08A, 0xFFB9A2, 0xEFE3D2}},
	{L"Areia", L"Cinza", 1, 19, {0xE6E4E2, 0x29292B, 0xFFFFFF, 0xFFFFFF, 0xFFD54A, 0x29292B, 0xFFFFFF, 0xFFFFFF, 0x29292B}, {0xDADCE3, 0xFFE7A0, 0xFFD24F}},
	{L"Violeta", L"Rosa", 1, 7, {0xF0E8F8, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xC9B8FF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF}, {0xBFA8FF, 0xFFB5D6, 0xAFCBFF}},
	{L"Céu", L"Menta", 1, 15, {0xE6F3F6, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0x9FE3C8, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF}, {0x8FCBFF, 0xA6EBCB, 0xC9DAFF}},
	{L"Pêssego", L"Rosa", 1, 17, {0xFBE9E1, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFA9C2, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF}, {0xFFB987, 0xFF9DBB, 0xFFDC9A}},
	{L"Roxo", L"Azul", 0, 2, {0x0C0A1E, 0x12102A, 0x12102A, 0x12102A, 0x5B2BD9, 0x12102A, 0x12102A, 0x12102A, 0x12102A}, {0x5426CC, 0x1B4FD8, 0xA02A90}},
	{L"Oceano", L"Menta", 0, 10, {0x06141B, 0x0A1D26, 0x0A1D26, 0x0A1D26, 0xA5E8CB, 0x0A1D26, 0x0A1D26, 0x0A1D26, 0x0A1D26}, {0x0F7C90, 0x118A62, 0x144A86}},
	{L"Vinho", L"Coral", 0, 3, {0x16080F, 0x220D18, 0x220D18, 0x220D18, 0xFF7A59, 0x220D18, 0x220D18, 0x220D18, 0x220D18}, {0x9A2151, 0xD9583C, 0x55216A}},
	// Névoa: a interface nova, clara e escura. O botão de sol e lua troca uma pela outra.
	{L"Névoa", L"Claro", 1, 6, {0xE3E3EA, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF}, {0xDCDBE6, 0xF7F4EE, 0xB9ADF2}},
	{L"Névoa", L"Escuro", 0, 6, {0x14141A, 0x1B1A22, 0x1B1A22, 0x1B1A22, 0x1B1A22, 0x1B1A22, 0x1B1A22, 0x1B1A22, 0x1B1A22}, {0x1B1A24, 0x33323F, 0x5A4AA8}},
	// Simples: a mesma ideia, lisa, sem degradê nem cor.
	{L"Simples", L"Claro", 1, 6, {0xF1F1F4, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF}, {}},
	{L"Simples", L"Escuro", 0, 6, {0x0E0E10, 0x19191C, 0x19191C, 0x19191C, 0x19191C, 0x19191C, 0x19191C, 0x19191C, 0x19191C}, {}},
	// O par de cada um dos 16 primeiros, na mesma ordem: quem é claro tem aqui a versão escura, e quem é escuro, a clara.
	{L"Lima", L"Violeta", 0, 0, {0x0B0B0D, 0x1A1A1D, 0x1A1A1D, 0x1A1A1D, 0x5A4CC0, 0x1A1A1D, 0x1A1A1D, 0x1A1A1D, 0x1A1A1D}},
	{L"Coral", L"Vinho", 1, 3, {0xFBEDE7, 0x5A1230, 0xFF7A59, 0xFFFFFF, 0xFFC9A6, 0xFFFFFF, 0x7A1F3D, 0xFFFFFF, 0x5A1230}},
	{L"Oceano", L"Areia", 0, 10, {0x07161F, 0x0F2B3B, 0x0F2B3B, 0x12232C, 0x1B6A7A, 0x12232C, 0xE8DECB, 0x12232C, 0x0F2B3B}},
	{L"Menta", L"Floresta", 1, 11, {0xE9F6EF, 0x14532D, 0x14532D, 0xFFFFFF, 0xA5E8CB, 0xFFFFFF, 0x16271D, 0xFFFFFF, 0x14532D}},
	{L"Rosa", L"Vinho", 0, 4, {0x1A0710, 0x38111F, 0x38111F, 0x2A0D19, 0xFF9CC8, 0x2A0D19, 0xA3164E, 0x2A0D19, 0x38111F}},
	{L"Azul", L"Coral", 1, 3, {0xE8ECFA, 0x141C3D, 0x2A4BE8, 0xFFFFFF, 0xFF8A5C, 0xFFFFFF, 0xC3D2FF, 0xFFFFFF, 0x2A4BE8}},
	{L"Céu", L"Pêssego", 0, 6, {0x0F1116, 0x1B1E26, 0x1D3B57, 0x1B1E26, 0x5C3522, 0x1B1E26, 0x3B2F63, 0x1B1E26, 0x1D3B57}},
	{L"Preto total", L"Claro", 0, 6, {0x050506, 0xF4F4F5, 0xF4F4F5, 0x161618, 0xF4F4F5, 0x161618, 0xF4F4F5, 0x161618, 0xF4F4F5}},
	{L"Lima", L"Coral", 0, 19, {0x131210, 0x1D1C1A, 0x1D1C1A, 0xE3D92F, 0xE07A35, 0x1D1C1A, 0x1D1C1A, 0x1D1C1A, 0x1D1C1A}, {0x5E6A14, 0xB5502F, 0x4A3B22}},
	{L"Areia", L"Cinza", 0, 19, {0x161617, 0x212123, 0x212123, 0x212123, 0xFFD54A, 0x0C0C0D, 0x212123, 0x212123, 0x212123}, {0x34363D, 0x6B5316, 0x8A6A12}},
	{L"Violeta", L"Rosa", 0, 7, {0x120C1C, 0x1D1530, 0x1D1530, 0x1D1530, 0x5B3FC4, 0x1D1530, 0x1D1530, 0x1D1530, 0x1D1530}, {0x4A2FA8, 0x9A2F66, 0x27479E}},
	{L"Céu", L"Menta", 0, 15, {0x08141A, 0x0F2029, 0x0F2029, 0x0F2029, 0x1C6E53, 0x0F2029, 0x0F2029, 0x0F2029, 0x0F2029}, {0x17508A, 0x17694A, 0x2B3C86}},
	{L"Pêssego", L"Rosa", 0, 17, {0x1A0E0C, 0x2A1715, 0x2A1715, 0x2A1715, 0xA83558, 0x2A1715, 0x2A1715, 0x2A1715, 0x2A1715}, {0x8A4318, 0x952A50, 0x7A5614}},
	{L"Roxo", L"Azul", 1, 2, {0xECEBFB, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xC4B2FF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF}, {0xB39DFF, 0x9DBBFF, 0xF0A8E4}},
	{L"Oceano", L"Menta", 1, 10, {0xE4F3F3, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xA5E8CB, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF}, {0x8FD8E3, 0xA9EBC9, 0xA9C6F0}},
	{L"Vinho", L"Coral", 1, 3, {0xFAE8E6, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFF7A59, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF}, {0xE79AB4, 0xFFB39C, 0xD7B3E6}},
	// Laranja e cinza: blocos brancos, pretos e um laranja forte. O par claro e escuro fica junto, como na Névoa.
	{L"Laranja", L"Cinza", 1, 20, {0xE4E4E6, 0x1B1B1D, 0xFFFFFF, 0x1B1B1D, 0xFF6B1A, 0xFFFFFF, 0x1F3A30, 0xFFFFFF, 0x1B1B1D}},
	{L"Laranja", L"Cinza", 0, 20, {0x0C0C0D, 0x1A1A1C, 0x1A1A1C, 0x1A1A1C, 0xFF6B1A, 0x1A1A1C, 0x1F3A30, 0x1A1A1C, 0x1A1A1C}},
	// Os temas com nome próprio, também em par: ficam na primeira página dos temas, junto com os de uma cor só.
	{L"Ladrão de Carro", L"", 1, 21, {0xF9D0E2, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFF86B8, 0xFFFFFF, 0x9CCBFF, 0xFFFFFF, 0xFFFFFF}, {0xFF7DB6, 0xFFBB88, 0x62A8F7}},
	{L"Ladrão de Carro", L"", 0, 22, {0x1A0A2A, 0x1D0F32, 0x1D0F32, 0x1D0F32, 0xC92F76, 0x1D0F32, 0x1D3F9C, 0x1D0F32, 0x1D0F32}, {0xC22F78, 0xA34438, 0x2559D0}},
	{L"Exílio", L"", 1, 23, {0xDAD6D0, 0xF7F4EF, 0xF7F4EF, 0xF7F4EF, 0x6A2015, 0xF7F4EF, 0xF7F4EF, 0xF7F4EF, 0xF7F4EF}, {0xA8A49E, 0xE8B48A, 0x8C8A8C}},
	{L"Exílio", L"", 0, 24, {0x08080A, 0x131215, 0x131215, 0x131215, 0x6E1F14, 0x131215, 0x131215, 0x131215, 0x131215}, {0x50545D, 0x9A3A12, 0x1A1512}},
	// Limpo: o tema do visual novo, claro e escuro. É o Claro e o Escuro da página Temas.
	{L"Limpo", L"Claro", 1, 0, {0xE8E9EA, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF}, {}},
	{L"Limpo", L"Escuro", 0, 0, {0x0A0B0B, 0x151717, 0x151717, 0x151717, 0x151717, 0x151717, 0x151717, 0x151717, 0x151717}, {}},
};
static_assert(sizeof BLENDS / sizeof *BLENDS == BLEND_N);
static int lookSeq; // muda a cada troca de cor: quem guarda um desenho pronto sabe que precisa refazer
// A outra versão do mesmo tema: clara vira escura e o contrário.
static int Twin(int b) { return b >= 36 ? b ^ 1 : b < NEVOA ? b + 20 : b < 20 ? b ^ 1 : b - 20; }
static std::wstring BlendName(int b) { if (const MyLook *t = MyAt(b)) return t->name; const Blend &q = BLENDS[b]; return *q.b ? Tr(q.a) + L" + " + Tr(q.b) : Tr(q.a); }
enum { LIMPO = 42 }; // o par do visual novo
enum { OWN_B = 36 + 2, OWN_N = 2 }; // onde começam os pares de nome próprio e quantos são
static bool BlendDark(int b) { if (b >= MY_B) return b & 1; const int m = BLENDS[b].mode; return m == 0 || (m >= 6 && m <= 13); }
// A cor de uma parte num lado de um tema da pessoa. Bloco sem cor própria usa a dos blocos.
static unsigned MyFx(const MySide &s, const std::wstring &k) // o efeito de um bloco; sem um próprio, vale o de todos os blocos
{
	auto i = s.fx.find(k);
	if (i == s.fx.end()) i = s.fx.find(L"blocos");
	return i == s.fx.end() || k == L"fundo" || k == L"cor" || k == L"tudo" || k[0] == L'l' ? 0 : i->second;
}
static unsigned MyColor(const MySide &s, const std::wstring &k)
{
	if (k.back() == L':') return MyFx(s, k.substr(0, k.size() - 1)) & 0xFFFFFF; // a segunda cor do bloco
	if (k == L"fundo") return s.bg;
	if (k == L"cor" || k == L"tudo") return s.acc;
	if (!k.compare(0, 3, L"luz")) return s.g[(k[3] - L'0') % 3];
	const auto i = s.dye.find(k);
	return i == s.dye.end() ? s.block : i->second & 0xFFFFFF;
}
// O tema desse número, pronto ou da pessoa, no mesmo formato.
static unsigned AccSee(unsigned c, unsigned block);
static Blend Bl(int b)
{
	const MyLook *t = MyAt(b);
	if (!t) return BLENDS[b >= 0 && b < BLEND_N ? b : NEVOA + 1];
	static const wchar_t *K9[] = {L"fundo", L"barra", L"p0", L"p1", L"p2", L"p3", L"p4", L"blocos", L"nav"};
	const MySide &s = t->s[b & 1];
	Blend q = {t->name.c_str(), L"", b & 1 ? 0 : 1, (int)(ACC_RGB | AccSee(s.acc, s.block))};
	for (int i = 0; i < 9; i++) q.c[i] = MyColor(s, K9[i]);
	for (int i = 0; t->grad && i < 3; i++) q.g[i] = max(1u, s.g[i]); // zero quer dizer sem degradê
	return q;
}
static float Lumi(DWORD c)
{
	auto f = [](int v) { float x = v / 255.f; return x <= .03928f ? x / 12.92f : powf((x + .055f) / 1.055f, 2.4f); };
	return .2126f * f(c >> 16 & 255) + .7152f * f(c >> 8 & 255) + .0722f * f(c & 255);
}
static float Contrast(DWORD a, DWORD b) { float x = Lumi(a), y = Lumi(b); return (max(x, y) + .05f) / (min(x, y) + .05f); }
static DWORD Mix(DWORD a, DWORD b, float t);
static DWORD Over(DWORD back, DWORD c);
static const std::map<std::wstring, int> &Dyes() // as cores que a pessoa pôs em cima de um tema pronto; -1 é "a do tema"
{
	static std::map<std::wstring, int> m, none;
	if (cfg.blend >= MY_B) return none; // no tema dela, a cor de cada bloco já faz parte
	static std::wstring was;
	if (was != cfg.dye) {
		was = cfg.dye;
		m.clear();
		std::wstringstream q(was);
		for (std::wstring t; std::getline(q, t, L';');) if (size_t n = t.find(L'='); n != t.npos && n) m[t.substr(0, n)] = t[n + 1] == L'x' ? -1 : (int)(wcstoul(t.c_str() + n + 1, nullptr, 16) & 0xFFFFFF);
	}
	return m;
}
static int BlendColor(int i, const std::wstring &k)
{
	if (i < 0) return -1;
	if (const MyLook *t = MyAt(i)) return MyColor(t->s[i & 1], k);
	if (i >= BLEND_N) return -1;
	const unsigned *c = BLENDS[i].c;
	if (k == L"fundo") return c[0];
	if (k == L"barra") return c[1];
	if (k == L"pag") return c[7];
	if (k == L"nav") return c[8];
	return c[2 + _wtoi(k.c_str() + 1) % 5];
}
static int DyeOf(const std::wstring &k) { auto &m = Dyes(); auto i = m.find(k); return i != m.end() ? i->second : BlendColor(cfg.blend, k); }
static void MySet(const std::wstring &k, int c);
static bool NvShut(); // o cadeado dos painéis está fechado? Então avisa, e quem chamou não muda nada
static void NvLockSet(bool on);
static void NvPicsOff(); // as cenas próprias mudaram de posição: as miniaturas delas se refazem
static bool Locked() { return cfg.nvLock && !cfg.legado; }
static void SceneAsk(); // Nova cena: a de agora ou uma pronta
static void DyeSet(const std::wstring &k, int c)
{
	if (MyAt(cfg.blend)) { MySet(k, c); return; }
	auto m = Dyes();
	if (c < 0 && cfg.blend < 0) m.erase(k);
	else m[k] = c;
	std::wstring o;
	for (auto &q : m) { wchar_t t[16]; swprintf_s(t, L"%06X", q.second & 0xFFFFFF); o += q.first + L"=" + (q.second < 0 ? L"x" : t) + L";"; }
	cfg.dye = o;
}
static DWORD Gray(DWORD c) { const DWORD g = (DWORD)lroundf((c >> 16 & 255) * .299f + (c >> 8 & 255) * .587f + (c & 255) * .114f); return (c & 0xFF000000) | g << 16 | g << 8 | g; }
// Acessibilidade: troca as cores que avisam alguma coisa por pares que cada daltonismo distingue, e reforça o contraste.
static void Care(Mode &m, bool dark)
{
	if (cfg.contrast) {
		m.base = m.panel = dark ? 0xFF000000 : 0xFFFFFFFF;
		m.block = m.edit = dark ? 0xFF121214 : 0xFFF4F4F6;
		m.raised = dark ? 0xFF303034 : 0xFFD8D8DD;
		m.text = dark ? 0xFFFFFFFF : 0xFF000000;
		m.soft = dark ? 0xFFE2E2E6 : 0xFF26262A;
		m.faint = dark ? 0xFFB4B4BA : 0xFF4C4C52;
		m.border = dark ? 0xFF9A9AA2 : 0xFF5E5E66;
		m.live = dark ? 0xFFFF5A4F : 0xFFB3160D; m.ok = dark ? 0xFF4BE676 : 0xFF0B6B2A; m.warn = dark ? 0xFFFFC94D : 0xFF7A4A00;
	}
	switch (cfg.blind) {
	case 1: case 2: m.ok = dark ? 0xFF4DA8FF : 0xFF0A58B8; m.live = 0xFFDB4A00; m.warn = dark ? 0xFFFFE066 : 0xFF7A6200; break; // azul, laranja e amarelo
	case 3: m.ok = dark ? 0xFF1FC7AE : 0xFF00756A; m.live = 0xFFD9203A; m.warn = dark ? 0xFFFFB3CC : 0xFF9A2F63; break; // verde-água, vermelho e rosa
	case 4:
		for (DWORD *c = &m.base; c <= &m.edit; c++) *c = Gray(*c);
		m.ok = dark ? 0xFFF2F2F2 : 0xFF3A3A3A; m.warn = dark ? 0xFFB0B0B0 : 0xFF6E6E6E; m.live = dark ? 0xFF6A6A6A : 0xFF0A0A0A;
	}
}
static Accent CareA(Accent a)
{
	if (cfg.blind == 4) { a.bg = Gray(a.bg); a.fg = Contrast(a.bg, 0xFF000000) > Contrast(a.bg, 0xFFFFFFFF) ? 0xFF000000 : 0xFFFFFFFF; }
	if (cfg.contrast && Contrast(a.bg, M().panel | 0xFF000000) < 4.5f) { a.bg = M().text; a.fg = M().panel | 0xFF000000; }
	if (cfg.contrast) a.fg = Contrast(a.bg, 0xFF000000) > Contrast(a.bg, 0xFFFFFFFF) ? 0xFF000000 : 0xFFFFFFFF;
	return a;
}
// De uma cor só saem todas as outras do bloco, sempre com o texto legível.
// O efeito de um bloco pronto para usar: transparência, segunda cor, a cor da letra e a pior cor que passa atrás dela.
struct FxLook { bool on = false, white = false; BYTE a = 255; unsigned to = 0; DWORD light = 0; };
static const FxLook &FxAt(const std::wstring &k, unsigned c)
{
	static std::map<std::wstring, FxLook> kept;
	static int seq = -1, at = -1, flat = -1;
	if (const int f = cfg.solid + cfg.contrast * 2; seq != lookSeq || at != cfg.blend || flat != f) { kept.clear(); seq = lookSeq; at = cfg.blend; flat = f; }
	auto i = kept.find(k);
	if (i != kept.end()) return i->second;
	FxLook &o = kept[k];
	const MyLook *t = MyAt(cfg.blend);
	if (!t || cfg.contrast) return o;
	const MySide &s = t->s[cfg.blend & 1];
	const unsigned v = MyFx(s, k);
	const bool two = v & MY_TWO;
	int a = cfg.solid ? 255 : 255 * (100 - min(100, (int)(v >> 25))) / 100;
	if (!two && a == 255) return o;
	std::vector<DWORD> back{0xFF000000 | s.bg};
	if (t->grad) for (unsigned g : s.g) back.push_back(0xFF000000 | g);
	unsigned to = two ? v & 0xFFFFFF : c;
	DWORD worst = 0;
	auto low = [&](int alpha, DWORD ink) { // o pior contraste da letra em qualquer ponto do bloco
		float m = 99;
		for (DWORD b : back) for (unsigned q : {c, to}) { const DWORD z = Over(b, q | (DWORD)alpha << 24); if (const float n = Contrast(z, ink); n < m) m = n, worst = z; }
		return m;
	};
	const DWORD W = 0xFFFFFFFF, B = 0xFF111216;
	const DWORD own = Contrast(0xFF000000 | c, W) >= Contrast(0xFF000000 | c, B) ? W : B;
	for (int n = 0; n < 12 && two && max(low(255, W), low(255, B)) < 4.6f; n++) to = Mix(0xFF000000 | to, 0xFF000000 | c, .2f) & 0xFFFFFF; // a segunda cor só vai até onde a letra continua legível
	DWORD ink = own;
	for (;; a = min(255, a + 6)) { ink = low(a, W) >= low(a, B) ? W : B; if (a == 255 || low(a, ink) >= 4.6f) break; } // e a transparência também
	low(a, ink);
	o.on = true; o.white = ink == W; o.a = (BYTE)a; o.to = two ? to : 0; o.light = worst;
	if (two) o.to |= 0xFF000000;
	return o;
}
static void SkinMake(Skin &s, unsigned rgb, int accent, bool airy = false, DWORD light = 0, const FxLook *fx = nullptr) // light: a luz mais forte que passa atrás do texto
{
	if (cfg.blind == 4) rgb = Gray(rgb);
	if (cfg.solid || cfg.contrast) airy = false;
	const DWORD c = 0xFF000000 | rgb, ink = 0xFF111216, white = 0xFFFFFFFF, black = 0xFF000000;
	const float l = Lumi(c);
	s.dark = Contrast(c, white) >= Contrast(c, ink);
	if (fx) { s.dark = fx->white; airy = true; light = fx->light; }
	s.m = MODES[s.dark ? 0 : 1];
	Mode &m = s.m;
	m.base = m.panel = c;
	m.text = s.dark ? white : ink;
	if (s.dark) { const bool deep = l < .035f; m.block = Mix(c, deep ? white : black, deep ? .08f : .18f); m.raised = Mix(c, deep ? white : black, deep ? .16f : .34f); }
	else { m.block = l > .88f ? Mix(c, black, .045f) : Mix(c, white, .4f); m.raised = Mix(c, black, .1f); }
	m.border = m.raised;
	m.edit = m.block;
	if (airy) {
		// O degradê aparece através do bloco: por dentro também, só que mais fraco.
		m.panel = (c & 0xFFFFFF) | (s.dark ? 0x99000000 : 0x94000000);
		m.block = s.dark ? 0x16FFFFFF : 0x85FFFFFF;
		m.raised = s.dark ? 0x28FFFFFF : 0x17000000;
		m.border = s.dark ? 0x26FFFFFF : 0x17000000;
		m.edit = Mix(c, s.dark ? white : black, s.dark ? .1f : .03f);
	}
	s.to = 0;
	if (fx) {
		m.panel = (c & 0xFFFFFF) | (DWORD)fx->a << 24;
		if (fx->to) s.to = ((cfg.blind == 4 ? Gray(fx->to) : fx->to) & 0xFFFFFF) | (DWORD)fx->a << 24;
		m.edit = Mix(fx->light, s.dark ? white : black, s.dark ? .1f : .3f) | 0xFF000000;
	}
	const DWORD worst = airy && light ? light : Mix(c, s.dark ? white : black, .16f);
	auto dim = [&](float t, float need) { for (; t > .05f; t -= .05f) { DWORD q = Mix(m.text, c, t); if ((airy ? Contrast(q, worst) : min(Contrast(q, c), min(Contrast(q, m.block), Contrast(q, m.raised) + .6f))) >= need) return q; } return m.text; };
	m.soft = dim(.4f, 4.5f);
	m.faint = dim(.6f, 2.6f);
	Care(m, s.dark);
	const Skin *was = skin;
	skin = &s;
	s.a = CareA(AccentOf(accent));
	skin = was;
	// A cor de destaque que sumiria no bloco vira preto ou branco.
	const int hi = max(c >> 16 & 255, max(c >> 8 & 255, c & 255)), lo = min(c >> 16 & 255, min(c >> 8 & 255, c & 255));
	const bool vivid = hi - lo > 40;
	if (Contrast(s.a.bg, fx ? fx->light : c) < (vivid ? 2.4f : s.dark ? 1.8f : 1.08f)) s.a = {s.a.name, m.text, s.dark ? ink : white};
}
// Num tema da pessoa as luzes e os blocos podem ter qualquer cor: esta é a pior luz para a letra, vista através do bloco.
static DWORD WorstLight(const Blend &q, unsigned c)
{
	const DWORD b = 0xFF000000 | c;
	const bool dark = Contrast(b, 0xFFFFFFFF) >= Contrast(b, 0xFF111216);
	DWORD o = 0;
	for (unsigned g : {q.c[0], q.g[0], q.g[1], q.g[2]}) if (!o || (Lumi(g) > Lumi(o)) == dark) o = 0xFF000000 | g;
	return Over(o, c | (dark ? 0x99000000 : 0x94000000));
}
// No degradê os blocos deixam a luz passar, desde que continue dando para ler.
static bool Airy(const Blend &q)
{
	const DWORD b = 0xFF000000 | q.c[7];
	return q.g[0] && Contrast(WorstLight(q, q.c[7]), Contrast(b, 0xFFFFFFFF) >= Contrast(b, 0xFF111216) ? 0xFFFFFFFF : 0xFF111216) >= 4.6f;
}
// Enquanto existe, tudo o que é desenhado usa a cor daquele bloco.
struct Dye {
	Skin s;
	const Skin *was = skin;
	Dye(const std::wstring &k)
	{
		skin = nullptr;
		const int c = DyeOf(k);
		if (c < 0) return;
		DWORD light = 0;
		bool airy = false;
		if (cfg.blend >= MY_B) if (const FxLook &fx = FxAt(k, (unsigned)c); fx.on) { SkinMake(s, c, cfg.accent, true, 0, &fx); skin = &s; return; }
		if (cfg.blend >= 0) {
			const Blend q = Bl(cfg.blend);
			auto worst = [&](unsigned g, bool dark) { if (!light || (Lumi(g) > Lumi(light)) == dark) light = 0xFF000000 | g; };
			airy = q.g[0] && !cfg.contrast && !cfg.solid && Dyes().find(L"fundo") == Dyes().end() && (k == L"fundo" || c == (int)q.c[7]);
			if (q.g[0] && cfg.blend >= OWN_B && k == L"fundo") for (unsigned g : {q.c[0], q.g[0], q.g[1], q.g[2]}) worst(g, BlendDark(cfg.blend));
			else if (airy && cfg.blend >= MY_B) { airy = Airy(q); if (airy) light = WorstLight(q, c); }
		}
		SkinMake(s, c, cfg.accent, airy, light);
		skin = &s;
	}
	Dye(unsigned c, int accent, bool airy = false) { skin = nullptr; SkinMake(s, c, accent, airy); skin = &s; }
	~Dye() { skin = was; }
	Dye(const Dye &) = delete;
};
static std::wstring PKey(int p) { return L"p" + std::to_wstring(p); }

enum { PG_STUDIO, PG_LIVE, PG_CONF, PG_CAM, PG_SOUND, PG_PAUSE, PG_CLIPS, PG_LOOK, PG_DECK, PG_DASH, PG_GUEST, PG_COUNT };
static const wchar_t *PAGE[] = {L"Estúdio", L"Transmitir", L"Opções", L"Webcam", L"Som", L"Pausa", L"Clipes", L"Temas", L"Deck", L"Painel da live", L"Convidados"};
static const wchar_t *PICON[] = {L"\uE80F", L"\uE93E", L"\uE713", L"\uE714", L"\uE767", L"\uE769", L"\uE8C6", L"\uE790", L"\uE75F", L"\uE9D2", L"\uE716"};
static const wchar_t *PLAT[] = {L"Twitch", L"YouTube", L"Kick", L"TikTok", L"Instagram", L"Facebook", L"Kwai", L"X", L"LinkedIn", L"Outra"};
static const DWORD PLATC[] = {0xFF9146FF, 0xFFFF0033, 0xFF0B0E0F, 0xFF000000, 0xFFD62976, 0xFF0866FF, 0xFFFF7705, 0xFF000000, 0xFF0A66C2, 0xFF6B7280};
static_assert(sizeof PLAT / sizeof *PLAT == P_COUNT && sizeof PLATC / sizeof *PLATC == P_COUNT, "plataforma sem nome ou sem cor");

enum { E_KEY0 = 0, E_SRV_KICK = P_COUNT, E_CHAN = E_SRV_KICK + P_COUNT - P_KICK, E_PAUSE, E_TITLE, E_BIT, E_ADD, E_NAME, E_GAME, E_PIXID, E_PIXKEY, E_YTCH, E_YTKEY, E_GUEST, E_BOTA, E_BOTB, E_SAY, E_FIND, E_COUNT };

struct Hit { RectF r; std::function<void()> fn; std::function<void(float)> drag; float val; std::wstring id; bool up = false; std::function<void(float, float)> grab = nullptr; bool row = false; };

static int SrvEdit(int p) { return E_SRV_KICK + p - P_KICK; } // o campo do servidor de quem pede um
static HWND wnd, preview[5], edits[E_COUNT];
static bool editSeen[E_COUNT], editPut[E_COUNT];
static RectF editBox[E_COUNT]; // o campo inteiro, com a margem em volta do texto
static int page = PG_STUDIO;
static float dpiK = 1; // a escala do monitor, sem o tamanho que a pessoa escolheu
static const float FIT_MIN = .6f;
static float K = 1, CW = 1360, CH = 800; // escala do monitor e tamanho em pontos
static std::vector<Hit> hits;
static std::wstring focusId, dragId, hoverId;
static bool showFocus, preVisible[5], camHover;
static RectF preRect[5]; // 4: a câmera no painel da live; 0 e 1 a prévia; 2 e 3 o que está no ar, no modo estúdio
static std::vector<RectF> meterRects;
static RectF useRect; // onde está o consumo do PC
static bool useRow; // o consumo está numa linha só dele, em cima da barra
static void UseToggle();
static Bitmap *canvas;
// Imagem que o GDI e o GDI+ enxergam juntos: copiar e misturar fica rápido.
struct Dib {
	HDC dc = nullptr;
	HBITMAP b = nullptr;
	void *bits = nullptr;
	int w = 0, h = 0;
	void size(int W, int H)
	{
		if (w == W && h == H) return;
		if (dc) { DeleteDC(dc); DeleteObject(b); }
		BITMAPINFO i{};
		i.bmiHeader = {sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB};
		dc = CreateCompatibleDC(nullptr);
		b = CreateDIBSection(dc, &i, DIB_RGB_COLORS, &bits, nullptr, 0);
		SelectObject(dc, b);
		w = W;
		h = H;
	}
};
static Dib now_, before, blend; // tela atual, tela anterior e a mistura das duas
static int fade; // 0 parado, 1 vai começar, 2 trocando
static ULONGLONG fadeAt;
static PrivateFontCollection *fonts;
static HBRUSH editBrush, editBr[E_COUNT];
static DWORD editBg[E_COUNT], editFg[E_COUNT]; // cada campo tem a cor do bloco em que está
static int EditIx(HWND h) { for (int i = 0; i < E_COUNT; i++) if (edits[i] == h) return i; return 0; }
static HFONT editFont;
static float editZ[E_COUNT]; // escala da letra de cada campo, quando ele está num bloco menor
static std::map<int, HFONT> zFont;
static int editH[E_COUNT]; // altura da linha
static int editM[E_COUNT]; // do alto da linha ao meio das letras: há fontes com muito mais espaço embaixo do que em cima
static bool editDrawn[E_COUNT]; // o texto está desenhado, e a janela do campo só aparece ao clicar
static int FontH(HFONT f);
static int FontMid(HFONT f)
{
	HDC d = GetDC(nullptr);
	HGDIOBJ was = SelectObject(d, f);
	TEXTMETRICW t{};
	GLYPHMETRICS m{};
	const MAT2 one{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
	GetTextMetricsW(d, &t);
	const DWORD ok = GetGlyphOutlineW(d, L'H', GGO_METRICS, &m, 0, nullptr, &one);
	SelectObject(d, was);
	ReleaseDC(nullptr, d);
	return ok == GDI_ERROR ? t.tmHeight / 2 : t.tmAscent - (int)m.gmBlackBoxY / 2;
}
static void UiFit();
static void UiSet(int v);
static std::wstring toast = L"Tudo pronto.";
static bool toastBad;
static ULONGLONG liveSince, recSince, pauseSince, markSince; // markSince: clipe com começo e fim
static std::vector<Dev> devs[4];
static bool ready, testing; // testing: aberto por um teste, não mexe no foco nem usa o mouse de verdade

#pragma comment(lib, "msimg32.lib")
// ---------- animação ----------
// Curvas como as do GSAP: arranca rápido, assenta macio e termina sempre na mesma hora.
struct Tween { float from, to; double t0; };
static std::map<std::wstring, Tween> anim;
static void MotionSync();
static BOOL motion = TRUE; // segue a opção de animações do Windows
static bool moving;
static double Now()
{
	static LARGE_INTEGER f;
	if (!f.QuadPart) QueryPerformanceFrequency(&f);
	LARGE_INTEGER q;
	QueryPerformanceCounter(&q);
	return q.QuadPart * 1000.0 / f.QuadPart;
}
static float Prog(double t0, float dur) { return !motion ? 1 : (float)min(1.0, max(0.0, (Now() - t0) / dur)); }
static double enterAt; // quando a tela atual entrou
static float Out4(float p) { p = 1 - p; return 1 - p * p * p * p; }                    // power4.out
static float OutBack(float p) { p -= 1; return 1 + 2.6f * p * p * p + 1.6f * p * p; } // back.out(1.6)
#ifdef FYW_MEDIR
// Dois desenhos com o mesmo nome puxam a animação cada um para um lado, sem parar. O teste anota quem fizer isso.
static int animTurn;
static void AnimMeet(const std::wstring &id, float to)
{
	static std::map<std::wstring, std::pair<int, float>> seen;
	auto &q = seen[id];
	const wchar_t *d = _wgetenv(L"FYW_DADOS");
	if (d && q.first == animTurn && animTurn && fabsf(q.second - to) > .001f)
		if (FILE *f = _wfopen((std::wstring(d) + L"\\briga.txt").c_str(), L"a, ccs=UTF-8")) { fwprintf(f, L"%ls %.1f %.1f\n", id.c_str(), q.second, to); fclose(f); }
	q = {animTurn, to};
}
#endif
static float Anim(const std::wstring &id, float to, float dur = 260)
{
#ifdef FYW_MEDIR
	AnimMeet(id, to);
#endif
	auto it = anim.find(id);
	if (it == anim.end()) { anim[id] = {to, to, -1e9}; return to; }
	Tween &w = it->second;
	float p = Prog(w.t0, dur), v = w.from + (w.to - w.from) * Out4(p);
	if (w.to != to) { w = {v, to, Now()}; p = 0; }
	if (p >= 1 || !motion) return to;
	moving = true;
	return v;
}
static DWORD Fade(DWORD c, float a) { return (c & 0xFFFFFF) | (DWORD)((c >> 24) * a) << 24; }
static DWORD Mix(DWORD a, DWORD b, float t)
{
	DWORD o = 0;
	for (int k = 0; k < 32; k += 8) o |= (DWORD)((a >> k & 255) + ((int)(b >> k & 255) - (int)(a >> k & 255)) * t) << k;
	return o;
}
// c por cima de um fundo opaco.
static DWORD Over(DWORD back, DWORD c) { return Mix(back, c | 0xFF000000, (c >> 24) / 255.f) | 0xFF000000; }
static float glassDark = .3f;           // quanto escurecer o que está atrás, de 0 a 1
static DWORD glassEdit = 0xFF5A6674;   // cor dos campos de texto, que não podem ser transparentes
static DWORD GlassTint() { return cfg.mode == 6 ? 0x14202A38 : 0x2205080E; }
static DWORD PopTint() { return cfg.mode == 6 ? 0xB0303A46 : 0xA0060A10; } // menus e janelinhas, que ficam em cima de qualquer coisa
static DWORD EditColor() { return Glass() ? glassEdit : M().edit; }
static bool Tall() { return CH >= 1300 && CH > CW; } // monitor em pé
static float Gap() { return cfg.tight ? 4.f : cfg.lean && CW >= 1400 ? 16.f : 12.f; } // espaço entre os painéis
// Nos testes automáticos a janela existe e desenha, mas a pessoa não a vê.
static void Veil(HWND h)
{
	BOOL on = TRUE;
	if (testing && !_wgetenv(L"FYW_AQUI")) DwmSetWindowAttribute(h, 13, &on, sizeof on);
}
static int Px(float v) { return (int)lroundf(v * K); }
#ifdef FYW_MEDIR
#define SetWindowDisplayAffinity(h, a) (_wgetenv(L"FYW_FOTO") ? TRUE : SetWindowDisplayAffinity(h, a)) // nas fotos de teste a janela escondida sairia preta
#endif
// Esconde a janela da live, ou mostra. Só mexe quando muda: repetir o pedido à toa também atrapalha a captura.
static void HideSet(HWND h, bool on)
{
	DWORD was = 0;
	if (!GetWindowDisplayAffinity(h, &was) || was != (on ? 0x11u : 0u)) SetWindowDisplayAffinity(h, on ? 0x11 : 0);
}
static void Redraw() { InvalidateRect(wnd, nullptr, FALSE); }
static std::wstring noteT; // o aviso grande que está na tela
static ULONGLONG noteAt;
static bool noteOk; // o aviso grande é uma boa notícia
static bool noteTop; // aparece até por cima do jogo
static int sayN; // quantos avisos já saíram
static void Say(const std::wstring &s, bool bad = false)
{
	sayN++;
	toast = s;
	toastBad = bad;
	if (bad && !s.empty()) { noteT = s; noteAt = GetTickCount64(); noteOk = noteTop = false; } // erro também aparece grande, perto da barra
	Redraw();
}
// Deu certo, em letra grande: para quando a mudança pode não estar à vista.
static void Done(const std::wstring &s)
{
	Say(s);
	noteT = Tr(s);
	noteAt = GetTickCount64();
	noteOk = true;
	noteTop = false;
}

// ---------- desenho ----------
static Graphics *G;
static RectF dirty(0, 0, 1e6f, 1e6f); // parte da tela que está sendo redesenhada
// O escolhido usa um tom leve da cor do tema: a cor cheia fica para o botão da live.
static bool Lean() { return cfg.lean && !cfg.contrast; }
// Na tela simples, as alças, o "?" e as divisórias só aparecem no painel em que o mouse está.
static int overPan = -1, curPan = -1; // o painel embaixo do mouse e o que está sendo desenhado
static int PrevPan();
struct InPan { int was; InPan(int p) : was(curPan) { curPan = p; } ~InPan() { curPan = was; } };
static float Anim(const std::wstring &id, float to, float dur);
static float Near(int p)
{
	if (!Lean() || showFocus || p < 0) return 1;
	return Anim(L"perto" + std::to_wstring(p), overPan == p || !dragId.empty() ? 1.f : 0.f, 200);
}
// Mistura uma cor transparente com uma cheia sem puxar para o cinza: cada uma pesa pelo que cobre.
static DWORD MixSee(DWORD a, DWORD b, float t)
{
	const float x = (a >> 24) / 255.f * (1 - t), y = (b >> 24) / 255.f * t, s = max(.001f, x + y);
	DWORD o = (DWORD)lroundf(s * 255) << 24;
	for (int i = 0; i < 24; i += 8) o |= (DWORD)lroundf(((a >> i & 255) * x + (b >> i & 255) * y) / s) << i;
	return o;
}
static bool Novo() { return !cfg.legado; } // o visual novo está valendo
static bool &OneUse() { return Novo() ? cfg.oneUseN : cfg.oneUse; } // o consumo na barrinha: cada visual guarda o seu
// No visual novo o escolhido é liso: branco no escuro, preto no claro. A cor do tema fica para o que está ligado e para Entrar ao vivo.
static DWORD SelBg() { if (Novo()) return DarkMode() ? 0xFFF3F5F4 : 0xFF141616; if (Lean() && cfg.blend >= OWN_B) return MixSee(M().raised, A().bg, DarkMode() ? .3f : .34f); return Lean() ? Mix(M().raised, A().bg, DarkMode() ? .26f : .42f) : A().bg; }
static DWORD SelFg() { if (Novo()) return DarkMode() ? 0xFF111313 : 0xFFFFFFFF; return Lean() ? M().text : A().fg; }
static bool Skip(const RectF &r) { return !dirty.IntersectsWith(r); }
// Luz na beirada do vidro: vem do canto de cima à esquerda, some no meio e volta fraquinha no canto oposto.
static void RimDraw(RectF r, float rad, float k);
static bool onMain; // desenhando na tela principal
static bool tiles; // só a tela principal usa as peças prontas
static RECT tileClip; // o pedaço que está sendo redesenhado, em pixels
// Peças de vidro prontas: desenhar luz e degradê a cada quadro é lento, copiar é rápido.
static void Tile(int kind, RectF r, int extra, std::function<void(RectF)> draw)
{
	struct Piece { Dib d; };
	static std::map<std::array<int, 7>, Piece> all;
	const int x = Px(r.X) - 1, y = Px(r.Y) - 1, w = Px(r.Width) + 3, h = Px(r.Height) + 3;
	if (w < 4 || h < 4) return;
	std::array<int, 7> key{kind, w, h, extra, cfg.mode, cfg.tight, (int)(K * 100)};
	if (all.size() > 90) { for (auto &i : all) { DeleteDC(i.second.d.dc); DeleteObject(i.second.d.b); } all.clear(); }
	Dib &d = all[key].d;
	if (!d.dc) {
		d.size(w, h);
		if (!d.bits) { all.erase(key); draw(r); return; }
		memset(d.bits, 0, (size_t)w * h * 4);
		Bitmap bmp(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)d.bits);
		Graphics g(&bmp), *keep = G;
		RectF seen = dirty;
		dirty = RectF(-9999, -9999, 99999, 99999);
		g.ScaleTransform(K, K);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		G = &g;
		draw(RectF(1 / K, 1 / K, r.Width, r.Height));
		g.Flush(FlushIntentionSync);
		G = keep;
		dirty = seen;
	}
	G->Flush(FlushIntentionSync);
	const RECT &c = tileClip;
	const int l = max(x, (int)c.left), t = max(y, (int)c.top), e = min(min(x + w, (int)c.right), now_.w), b = min(min(y + h, (int)c.bottom), now_.h);
	if (e > max(l, 0) && b > max(t, 0)) {
		const int L = max(l, 0), T = max(t, 0);
		AlphaBlend(now_.dc, L, T, e - L, b - T, d.dc, L - x, T - y, e - L, b - T, {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA});
		GdiFlush();
	}
}
// O degradê do fundo: três luzes largas em cima da cor. Pronto uma vez por tamanho, depois é só copiar.
static void GroundMake(DWORD *px, int w, int h, const Blend &q)
{
	static const float at[3][4] = {{.02f, .05f, .42f, .6f}, {.8f, .02f, .5f, .62f}, {.92f, 1.f, .5f, .6f}}; // onde fica e o tamanho de cada luz
	std::vector<float> ex[3], ey[3];
	for (int i = 0; i < 3; i++) {
		ex[i].resize(w); ey[i].resize(h);
		for (int x = 0; x < w; x++) { float d = (x / (float)w - at[i][0]) / at[i][2]; ex[i][x] = expf(-d * d * 1.6f); }
		for (int y = 0; y < h; y++) { float d = (y / (float)h - at[i][1]) / at[i][3]; ey[i][y] = expf(-d * d * 1.6f); }
	}
	float c0[3], g[3][3];
	for (int k = 0; k < 3; k++) { c0[k] = (float)(q.c[0] >> k * 8 & 255); for (int i = 0; i < 3; i++) g[i][k] = (float)(q.g[i] >> k * 8 & 255); }
	auto rows = [&](int from, int to) {
		for (int y = from; y < to; y++) {
			unsigned seed = 7 + y * 2654435761u;
			DWORD *o = px + (size_t)y * w;
			for (int x = 0; x < w; x++) {
				float v[3] = {c0[0], c0[1], c0[2]};
				for (int i = 0; i < 3; i++) { const float t = ex[i][x] * ey[i][y] * .92f; for (int k = 0; k < 3; k++) v[k] += (g[i][k] - v[k]) * t; }
				seed = seed * 1664525u + 1013904223u;
				const float n = (seed >> 24) / 255.f; // um grão fininho, para o degradê não formar degraus
				*o++ = 0xFF000000 | (DWORD)min(255.f, v[2] + n) << 16 | (DWORD)min(255.f, v[1] + n) << 8 | (DWORD)min(255.f, v[0] + n);
			}
		}
	};
	// Tela grande: cada núcleo faz uma faixa. Arrastar no quadro de cor refaz o fundo a cada passo.
	const int n = w * h < 300000 ? 1 : (int)min(8u, max(1u, std::thread::hardware_concurrency()));
	std::vector<std::thread> t;
	for (int i = 1; i < n; i++) t.emplace_back(rows, h * i / n, h * (i + 1) / n);
	rows(0, h / n);
	for (auto &q : t) q.join();
}
static bool Ground()
{
	if (!onMain || cfg.solid || cfg.contrast || cfg.blend < 0 || Dyes().find(L"fundo") != Dyes().end()) return false;
	const Blend q = Bl(cfg.blend);
	if (!q.g[0]) return false;
	static Dib d;
	static unsigned was[4];
	const unsigned now[4] = {q.c[0], q.g[0], q.g[1], q.g[2]};
	const bool fit = d.w == now_.w && d.h == now_.h;
	if (!fit || memcmp(was, now, sizeof was)) { d.size(now_.w, now_.h); if (!d.bits) return false; memcpy(was, now, sizeof was); GroundMake((DWORD *)d.bits, d.w, d.h, q); }
	G->Flush(FlushIntentionSync);
	const RECT &c = tileClip;
	BitBlt(now_.dc, c.left, c.top, c.right - c.left, c.bottom - c.top, d.dc, c.left, c.top, SRCCOPY);
	GdiFlush();
	return true;
}
static void Rim(RectF r, float rad, float k)
{
	if (Skip(r)) return;
	if (tiles) Tile(1, r, (int)(k * 100) * 1000 + (int)min(999.f, rad), [=](RectF q) { RimDraw(q, rad, k); });
	else RimDraw(r, rad, k);
}
static void RimDraw(RectF r, float rad, float k)
{
	bool clear = cfg.mode == 6;
	r.Inflate(-.5f, -.5f);
	rad = min(rad, min(r.Width, r.Height) / 2);
	GraphicsPath p;
	float d = max(rad * 2, 1.f);
	p.AddArc(r.X, r.Y, d, d, 180, 90);
	p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
	p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
	p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
	p.CloseFigure();
	auto w = [&](float a) { return Color((BYTE)(255 * a * k), 255, 255, 255); };
	float reach = min(r.Width, r.Height);
	LinearGradientBrush b(PointF(r.X - 1, r.Y - 1), PointF(r.X + 1 + (r.Width + reach) / 2, r.Y + 1 + (r.Height + reach) / 2), w(1), w(1));
	b.SetWrapMode(WrapModeTileFlipXY);
	Color c[] = {w(clear ? .75f : .6f), w(clear ? .26f : .2f), w(clear ? .16f : .12f), w(clear ? .4f : .32f)};
	REAL at[] = {0, .3f, .75f, 1};
	b.SetInterpolationColors(c, at, 4);
	Pen q(&b, 1);
	G->DrawPath(&q, &p);
}
static void Fill(RectF r, float rad, DWORD c)
{
	if (Skip(r)) return;
	SolidBrush b((Color(c)));
	rad = min(rad, min(r.Width, r.Height) / 2);
	if (rad < 1) { G->FillRectangle(&b, r); return; }
	GraphicsPath p;
	float d = rad * 2;
	p.AddArc(r.X, r.Y, d, d, 180, 90);
	p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
	p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
	p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
	p.CloseFigure();
	G->FillPath(&b, &p);
}
static void Stroke(RectF r, float rad, DWORD c, float w)
{
	rad = min(rad, min(r.Width, r.Height) / 2);
	GraphicsPath p;
	float d = max(rad * 2, 1.f);
	p.AddArc(r.X, r.Y, d, d, 180, 90);
	p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
	p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
	p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
	p.CloseFigure();
	Pen pen(Color(c), w);
	G->DrawPath(&pen, &p);
}
enum { REG, SEMI };
// Letras do app. As três primeiras vão junto (licença livre OFL); as outras já vêm no Windows.
struct Face { const wchar_t *name, *reg, *semi; float k; bool own; };
static const Face FACES[] = {
	{L"Inter", L"Inter", L"Inter SemiBold", .95f, true},
	{L"Google Sans", L"Fyw GSans", L"Fyw GSans SemiBold", .98f, true},
	{L"Montserrat", L"Fyw Mont", L"Fyw Mont SemiBold", .88f, true},
	{L"Cascadia Code", L"Cascadia Code", nullptr, .85f, false},
	{L"Segoe UI", L"Segoe UI", L"Segoe UI Semibold", .98f, false},
	{L"Bahnschrift", L"Bahnschrift", nullptr, .98f, false},
	{L"Trebuchet MS", L"Trebuchet MS", nullptr, .95f, false},
	{L"Verdana", L"Verdana", nullptr, .84f, false},
	{L"Google Sans", L"Fyw GSans", L"Fyw GSans SemiBold", .98f, true}, // o nome do app: é sempre esta, em qualquer letra e idioma
};
enum { FACE_N = 8, FACE_MARCA = 8 };
static int faceNow = -1; // só para desenhar o nome de cada letra com ela mesma
static int FaceAt() { int i = faceNow >= 0 ? faceNow : cfg.font; return i < 0 || i > FACE_MARCA || (i == FACE_MARCA && faceNow != i) ? 1 : i; }
static float TxtZ() { return cfg.txt == 2 ? 1.28f : cfg.txt ? 1.14f : 1.f; }
static Font *F(float size, int w)
{
	static std::map<int, Font *> cache;
	if (cfg.bold) w = 1;
	if (cfg.txt) size *= TxtZ();
	const int fc = FaceAt();
	int key = (((int)(size * 10) * 2 + w) * 2 + (LANGS[lang].font != nullptr)) + (LANGS[lang].font ? lang * 100000 : 0) + fc * 10000000;
	auto c = cache.find(key);
	if (c != cache.end()) return c->second;
	const Lang &l = LANGS[fc == FACE_MARCA ? 0 : lang];
	const Face &q = FACES[fc];
	// Estas letras não têm japonês, coreano, chinês, hindi nem árabe: nesses entram as fontes do Windows.
	Font *f = l.font ? new Font(w && l.bold ? l.bold : l.font, size * .92f, w && !l.bold ? FontStyleBold : FontStyleRegular, UnitPixel)
			 : new Font(w && q.semi ? q.semi : q.reg, size * q.k, w && !q.semi ? FontStyleBold : FontStyleRegular, UnitPixel, q.own ? fonts : nullptr);
	if (!l.font && f->GetLastStatus() != Ok) { delete f; f = new Font(w ? L"Inter SemiBold" : L"Inter", size * .95f, FontStyleRegular, UnitPixel, fonts); }
	return cache[key] = f;
}
// ax: 0 esquerda, 1 centro, 2 direita. wrap: quebra linha e começa no topo.
// Em outros idiomas a frase pode ser mais comprida: a letra encolhe um pouco até caber, em vez de cortar.
static float FitSize(const std::wstring &s, RectF r, float size, int w, bool wrap)
{
	static std::map<std::wstring, float> seen;
	std::wstring key = std::to_wstring(lang * 8 + cfg.txt * 2 + cfg.bold) + L"/" + std::to_wstring(FaceAt()) + L"," + std::to_wstring((int)(size * 10)) + L"," + std::to_wstring(w) + L"," + std::to_wstring((int)r.Width) + L"," + std::to_wstring(wrap ? (int)r.Height : 0) + L"," + s;
	auto i = seen.find(key);
	if (i != seen.end()) return i->second;
	if (seen.size() > 3000) seen.clear();
	float z = size, low = max(9.f, size * .62f);
	for (; z > low; z -= .5f) {
		RectF o;
		G->MeasureString(s.c_str(), (int)s.size(), F(z, w), wrap ? RectF(0, 0, r.Width, 2000) : RectF(0, 0, 9999, 99), StringFormat::GenericTypographic(), &o);
		if (wrap ? o.Height <= r.Height + 2 : o.Width <= r.Width - 1.5f) break; // com menos folga, o Windows põe reticências
	}
#ifdef FYW_MEDIR
	if (z < size * .8f)
		if (FILE *t = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\apertado.txt").c_str(), L"a, ccs=UTF-8")) {
			fwprintf(t, L"%ls | %.1f de %.1f | largura %.0f\n", s.c_str(), z, size, r.Width);
			fclose(t);
		}
#endif
	return seen[key] = z;
}
static bool rawText; // o que a pessoa digitou não é traduzido
static std::map<std::pair<int, int>, std::wstring> said; // o que está escrito na tela e onde, para ler em voz alta
static std::wstring tipSaid;
static std::wstring Nome(const std::wstring &pt, bool raw = false)
{
#ifdef FYW_MEDIR
	// Só no teste: nomes de aparelhos e programas deste PC saem trocados nas fotos ("de=para|de=para").
	static const std::map<std::wstring, std::wstring> swap = [] { std::map<std::wstring, std::wstring> m; const wchar_t *e = _wgetenv(L"FYW_TROCA"); std::wstringstream in(e ? e : L""); for (std::wstring l; std::getline(in, l, L'|');) if (const size_t q = l.find(L'='); q != std::wstring::npos) m[l.substr(0, q)] = l.substr(q + 1); return m; }();
	if (const auto hit = swap.find(pt); hit != swap.end()) return hit->second;
#endif
	return raw ? pt : Tr(pt);
}
static void Txt(const std::wstring &pt, RectF r, float size, int w, DWORD c, int ax = 0, bool wrap = false)
{
	if (Skip(r)) return;
	const std::wstring s = Nome(pt, rawText);
	if (lang || cfg.txt || cfg.bold || FaceAt()) { RectF q = r; if (cfg.txt && ax == 1 && q.Width > 40) q.Width -= 12; size = FitSize(s, q, size, w, wrap); }
	if (cfg.read && onMain && G) { Matrix m; G->GetTransform(&m); PointF p(ax == 1 ? r.X + r.Width / 2 : ax ? r.GetRight() - 6 : r.X + 6, r.Y + min(r.Height / 2, 14.f)); m.TransformPoints(&p); said[{(int)p.Y, (int)p.X}] = s; }
	StringFormat f(StringFormat::GenericTypographic());
	f.SetAlignment(ax == 0 ? StringAlignmentNear : ax == 1 ? StringAlignmentCenter : StringAlignmentFar);
	f.SetLineAlignment(wrap ? StringAlignmentNear : StringAlignmentCenter);
	f.SetTrimming(StringTrimmingEllipsisCharacter);
	f.SetFormatFlags(wrap ? 0 : StringFormatFlagsNoWrap);
#ifdef FYW_MEDIR
	{
		// Teste: anota todo texto que não cabe no lugar dele.
		static std::set<std::wstring> seen;
		RectF o;
		G->MeasureString(s.c_str(), (int)s.size(), F(size, w), wrap ? RectF(0, 0, r.Width, 2000) : RectF(0, 0, 9999, 99), StringFormat::GenericTypographic(), &o);
		if ((wrap ? o.Height > r.Height + 2 : o.Width > r.Width - .5f) && seen.insert(s).second)
			if (FILE *t = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\cortado.txt").c_str(), L"a, ccs=UTF-8")) {
				fwprintf(t, L"%ls | %.0f em %.0f | x %.0f y %.0f pag %d\n", s.c_str(), wrap ? o.Height : o.Width, wrap ? r.Height : r.Width, r.X, r.Y, wrap);
				fclose(t);
			}
	}
#endif
	SolidBrush b((Color(c)));
	G->DrawString(s.c_str(), (int)s.size(), F(size, w), r, &f, &b);
}
static float TextH(const std::wstring &pt, float width, float size, int w)
{
	const std::wstring s = Tr(pt);
	RectF o;
	StringFormat f(StringFormat::GenericTypographic());
	G->MeasureString(s.c_str(), (int)s.size(), F(size, w), RectF(0, 0, width, 2000), &f, &o);
	return ceilf(o.Height);
}
static float TextW(const std::wstring &pt, float size, int w)
{
	const std::wstring s = Nome(pt, rawText);
	RectF o;
	G->MeasureString(s.c_str(), (int)s.size(), F(size, w), PointF(0, 0), StringFormat::GenericTypographic(), &o);
	return ceilf(o.Width);
}
// Onde há fumaça de café na tela: só esses pedacinhos são redesenhados.
static std::vector<RECT> steam;
static void SteamAt(const RectF &r)
{
	if (!G->IsVisible(r)) return;
	Matrix m;
	G->GetTransform(&m);
	PointF p[2] = {{r.X, r.Y}, {r.GetRight(), r.GetBottom()}};
	m.TransformPoints(p, 2);
	const RECT q{(LONG)floorf(p[0].X), (LONG)floorf(p[0].Y), (LONG)ceilf(p[1].X), (LONG)ceilf(p[1].Y)};
	for (auto &s : steam) if (EqualRect(&s, &q)) return;
	if (steam.size() < 6) steam.push_back(q);
	if (steam.size() == 1) SetTimer(wnd, 9, 50, nullptr);
}
static void SteamTick()
{
	if (steam.empty() || !motion || cfg.calm) { KillTimer(wnd, 9); steam.clear(); return; }
	if (IsIconic(wnd) || !IsWindowVisible(wnd)) { KillTimer(wnd, 9); steam.clear(); return; } // volta sozinha no próximo desenho
	static int n;
	if (GetForegroundWindow() != wnd && ++n % 2) return; // com outro programa na frente, mais devagar
	const auto v = steam;
	for (auto &q : v) { if (GetUpdateRect(wnd, nullptr, FALSE)) return; InvalidateRect(wnd, &q, FALSE); UpdateWindow(wnd); }
}
static void Icon(const wchar_t *s, RectF r, float size, DWORD c)
{
	if (Skip(r)) return;
	if (*s == 0xE0FF) { // xícara de café, com a fumacinha
		const float u = size / 24, x = r.X + r.Width / 2 - 12 * u, y = r.Y + r.Height / 2 - 12 * u;
		Pen p(Color(c), max(1.3f, size * .075f));
		p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound); p.SetLineJoin(LineJoinRound);
		GraphicsPath q;
		q.AddLine(x + 4 * u, y + 10 * u, x + 17 * u, y + 10 * u);
		q.AddBezier(x + 17 * u, y + 10 * u, x + 17 * u, y + 17 * u, x + 15.5f * u, y + 20 * u, x + 12.5f * u, y + 20 * u);
		q.AddLine(x + 12.5f * u, y + 20 * u, x + 8.5f * u, y + 20 * u);
		q.AddBezier(x + 8.5f * u, y + 20 * u, x + 5.5f * u, y + 20 * u, x + 4 * u, y + 17 * u, x + 4 * u, y + 10 * u);
		q.CloseFigure();
		G->DrawPath(&p, &q);
		G->DrawBezier(&p, x + 17 * u, y + 11.5f * u, x + 22 * u, y + 10.5f * u, x + 21.5f * u, y + 16.5f * u, x + 16 * u, y + 16.5f * u);
		if (!motion || cfg.calm) { for (int i = 0; i < 2; i++) { const float a = x + (8.5f + i * 4) * u; G->DrawBezier(&p, a, y + 7 * u, a - 1.6f * u, y + 5.6f * u, a + 1.6f * u, y + 4.6f * u, a, y + 3 * u); } return; }
		// A fumaça sobe ondulando, sem parar.
		if (onMain) SteamAt(RectF(x + 5 * u, y - 2 * u, 11.5f * u, 10.2f * u));
		for (int i = 0; i < 2; i++) {
			const float a = x + (8.5f + i * 4) * u, t = (float)fmod(Now() / 3000 + i * .37, 1.) * 6.2831853f, top = 1.1f - .9f * sinf(t);
			PointF q[7];
			for (int k = 0; k < 7; k++) { const float s = k / 6.f; q[k] = {a + sinf(s * 5.f - t) * (.35f + .85f * s) * u, y + (7 - (7 - top) * s) * u}; }
			LinearGradientBrush b(PointF(0, y + 7.6f * u), PointF(0, y + (top - .8f) * u), Color(c), Color(Fade(c, .35f)));
			Pen w(&b, max(1.3f, size * .075f));
			w.SetStartCap(LineCapRound); w.SetEndCap(LineCapRound); w.SetLineJoin(LineJoinRound);
			G->DrawCurve(&w, q, 7);
		}
		return;
	}
	// Voltar e recolher: traço próprio, de pontas redondas, igual em todo lugar.
	int dir = *s == 0xE72B ? 4 : *s == 0xE76B ? 0 : *s == 0xE76C ? 1 : *s == 0xE70D ? 2 : *s == 0xE70E ? 3 : -1;
	if (dir >= 0) {
		float x = r.X + r.Width / 2, y = r.Y + r.Height / 2, a = max(3.6f, size * .34f), b = a / 2;
		Pen p(Color(c), max(1.7f, size * .12f));
		p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound); p.SetLineJoin(LineJoinRound);
		PointF v[5][3] = {{{x + b, y - a}, {x - b, y}, {x + b, y + a}}, {{x - b, y - a}, {x + b, y}, {x - b, y + a}}, {{x - a, y - b}, {x, y + b}, {x + a, y - b}}, {{x - a, y + b}, {x, y - b}, {x + a, y + b}},
				  {{x - a * .3f, y - a}, {x - a * 1.3f, y}, {x - a * .3f, y + a}}};
		G->DrawLines(&p, v[dir], 3);
		if (dir == 4) G->DrawLine(&p, x - a * 1.25f, y, x + a * 1.3f, y);
		return;
	}
	// A gota do fundo embaçado: só o contorno, como os outros da barra.
	if (*s == 0xEB42) {
		const float x = r.X + r.Width / 2, y = r.Y + r.Height / 2, a = size * .36f, top = y - size * .5f, mid = y + size * .13f;
		GraphicsPath p;
		p.AddBezier(x, top, x + a * .35f, top + a * .75f, x + a, mid - a * .75f, x + a, mid);
		p.AddArc(x - a, mid - a, a * 2, a * 2, 0, 180);
		p.AddBezier(x - a, mid, x - a, mid - a * .75f, x - a * .35f, top + a * .75f, x, top);
		p.CloseFigure();
		Pen w(Color(c), max(1.2f, size * .075f));
		w.SetLineJoin(LineJoinRound);
		G->DrawPath(&w, &p);
		return;
	}
	// Mais, menos e fechar: riscos próprios, exatamente no meio.
	if (*s == 0xE710 || *s == 0xE738 || *s == 0xE711) {
		const float x = r.X + r.Width / 2, y = r.Y + r.Height / 2, a = size * (*s == 0xE711 ? .33f : .44f);
		Pen p(Color(c), max(1.4f, size * .105f));
		p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
		if (*s == 0xE711) { G->DrawLine(&p, x - a, y - a, x + a, y + a); G->DrawLine(&p, x - a, y + a, x + a, y - a); return; }
		G->DrawLine(&p, x - a, y, x + a, y);
		if (*s == 0xE710) G->DrawLine(&p, x, y - a, x, y + a);
		return;
	}
	// O desenho da fonte nem sempre está no meio da letra: mede a tinta uma vez e acerta.
	static std::map<wchar_t, PointF> off;
	auto it = off.find(*s);
	if (it == off.end()) {
		GraphicsPath gp;
		FontFamily fam(L"Segoe Fluent Icons");
		StringFormat q(StringFormat::GenericTypographic());
		q.SetAlignment(StringAlignmentCenter);
		q.SetLineAlignment(StringAlignmentCenter);
		RectF b;
		PointF d;
		if (gp.AddString(s, 1, &fam, FontStyleRegular, 100, RectF(0, 0, 400, 400), &q) == Ok && gp.GetBounds(&b) == Ok && b.Width > 1)
			d = PointF(min(.12f, max(-.12f, (200 - b.X - b.Width / 2) / 100)), min(.12f, max(-.12f, (200 - b.Y - b.Height / 2) / 100)));
		it = off.emplace(*s, d).first;
	}
	r.Offset(it->second.X * size, it->second.Y * size);
	static std::vector<std::pair<int, Font *>> cache;
	Font *f = nullptr;
	for (auto &k : cache) if (k.first == (int)size) f = k.second;
	if (!f) cache.push_back({(int)size, f = new Font(L"Segoe Fluent Icons", size, FontStyleRegular, UnitPixel)});
	StringFormat sf(StringFormat::GenericTypographic());
	sf.SetAlignment(StringAlignmentCenter);
	sf.SetLineAlignment(StringAlignmentCenter);
	SolidBrush b((Color(c)));
	G->DrawString(s, 1, f, r, &sf, &b);
}

// ---------- peças ----------
static void Add(const std::wstring &id, RectF r, std::function<void()> fn) { hits.push_back({r, fn, nullptr, 0, id}); }
// ---------- resposta ao clique ----------
static std::wstring pressId;
static double pressAt = -1e9;
static PointF pressPt;
static bool hostOn;
static float hostX, hostY, hostS = 1;
static bool zoneOn; // desenhando um bloco no tamanho que a pessoa escolheu
static float zoneX, zoneY, zoneS = 1;
static PointF PressIn() // o ponto do clique no espaço em que o botão está sendo desenhado
{
	PointF p = pressPt;
	if (zoneOn) p = PointF((p.X - zoneX) / zoneS, (p.Y - zoneY) / zoneS);
	if (hostOn) p = PointF((p.X - hostX) / hostS, (p.Y - hostY) / hostS);
	return p;
}
static bool Pressed(const std::wstring &id, RectF r) { return pressId == id && r.Contains(PressIn()); }
// O botão afunda um pouco e volta.
static float PressZ(const std::wstring &id, RectF r)
{
	// Como uma mola: afunda, passa um tiquinho do ponto e assenta.
	const float t = Prog(pressAt, 460);
	if (t >= 1 || !Pressed(id, r)) return 1;
	moving = true;
	return 1 - .085f * sinf(6.2832f * powf(t, .62f)) * expf(-2.4f * t) * (1 - t);
}
// Uma onda sai de onde a pessoa clicou.
static void Ripple(const std::wstring &id, RectF r, float rad)
{
	const float t = Prog(pressAt, 480);
	if (t >= 1 || !Pressed(id, r)) return;
	moving = true;
	const PointF p = PressIn();
	const float far_ = hypotf(max(p.X - r.X, r.GetRight() - p.X), max(p.Y - r.Y, r.GetBottom() - p.Y)), R = 8 + (far_ * 1.25f) * Out4(t);
	GraphicsPath e, b;
	e.AddEllipse(RectF(p.X - R, p.Y - R, 2 * R, 2 * R));
	PathGradientBrush q(&e);
	const DWORD c = DarkMode() ? 0xFFFFFF : A().bg & 0xFFFFFF;
	const BYTE a = (BYTE)((DarkMode() ? 92 : 120) * (1 - t));
	const Color edge[] = {Color((DWORD)a / 2 << 24 | c)};
	int n = 1;
	q.SetCenterColor(Color((DWORD)a << 24 | c));
	q.SetSurroundColors(edge, &n);
	rad = max(.5f, min(rad, min(r.Width, r.Height) / 2));
	const float d = rad * 2;
	b.AddArc(r.X, r.Y, d, d, 180, 90);
	b.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
	b.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
	b.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
	b.CloseFigure();
	G->FillPath(&q, &b);
}
// Uma mancha de cor que cresce de um ponto até tomar o cartão inteiro. grow: de 0 a 1.
static void Spread(const std::wstring &id, RectF r, float rad, DWORD c, float grow)
{
	const PointF p = Pressed(id, r) ? PressIn() : PointF(r.X + r.Width / 2, r.Y + r.Height / 2);
	const float R = 6 + 1.12f * grow * hypotf(max(p.X - r.X, r.GetRight() - p.X), max(p.Y - r.Y, r.GetBottom() - p.Y));
	GraphicsPath e, b;
	e.AddEllipse(RectF(p.X - R, p.Y - R, 2 * R, 2 * R));
	PathGradientBrush q(&e);
	const Color edge[] = {Color(c & 0xFFFFFF)};
	int n = 1;
	q.SetCenterColor(Color(c));
	q.SetSurroundColors(edge, &n);
	const REAL f[] = {0, 1, 1}, at[] = {0, .1f, 1}; // a beirada é macia
	q.SetBlend(f, at, 3);
	const float d = 2 * max(.5f, min(rad, min(r.Width, r.Height) / 2));
	b.AddArc(r.X, r.Y, d, d, 180, 90);
	b.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
	b.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
	b.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
	b.CloseFigure();
	G->FillPath(&q, &b);
}
// Linhas dentro de um cartão só, como nos Ajustes do iPhone: quem está nele não desenha o próprio fundo.
static bool flat;
static RectF Soft(RectF r) { if (flat) r.Inflate(-4, -4); return r; }
// O cartão escolhido se enche de cor a partir do clique; o que deixou de ser escolhido apaga. Devolve o quanto está cheio.
static float Bloom(const std::wstring &id, RectF r, float rad, bool on, DWORD c, DWORD base)
{
	const float v = Anim(id + L"~b", on ? 1.f : 0.f, on ? 460.f : 220.f);
	if (v >= .999f) { Fill(r, rad, c); return 1; }
	Fill(r, rad, base);
	if (v > .001f) { if (on) Spread(id, r, rad, c, v); else Fill(r, rad, Fade(c, v)); }
	return v;
}
// O que acabou de ser ligado brilha uma vez, na cor do tema.
static void Glow(const std::wstring &id, RectF r, float rad, bool on)
{
	const float v = Anim(id + L"~g", on ? 1.f : 0.f, on ? 1000.f : 1.f);
	if (on && v > .001f && v < .999f) Spread(id, r, rad, Fade(A().bg | 0xFF000000, .42f * (1 - v)), min(1.f, v * 1.3f));
}
// O desenho do botão cresce um pouco com o mouse em cima.
static float Pop(const std::wstring &id) { return 1 + .16f * Anim(id + L"~p", hoverId == id ? 1.f : 0.f, 340); }
static std::vector<std::wstring> hovNow; // quem já ganhou o destaque do mouse nesta pintura
static void Ring(const std::wstring &id, RectF r, float rad)
{
	Ripple(id, r, rad);
	// Tudo o que se clica acende: quem não tem o destaque cheio ganha pelo menos o contorno.
	if (std::find(hovNow.begin(), hovNow.end(), id) == hovNow.end())
		if (const float t = Anim(id + L"~h", hoverId == id ? 1.f : 0.f, 170); t > 0) {
			RectF q = r;
			q.Inflate(-.75f, -.75f);
			const DWORD c = A().bg & 0xFFFFFF;
			if (q.Width > 4 && q.Height > 4) { Stroke(q, max(0.f, rad - .75f), Fade(M().panel, t * .9f), 3.5f); Stroke(q, max(0.f, rad - .75f), Fade(0xE0000000 | c, t), 1.5f); }
		}
	if (showFocus && focusId == id) {
		r.Inflate(3, 3);
		Stroke(r, rad + 3, cfg.ring ? A().bg : M().text, cfg.ring ? 4.f : 2.f);
	}
}
#ifdef FYW_MEDIR
static std::vector<std::wstring> hovSeen; // só no teste: quem tem destaque ao passar o mouse
#endif
static void HoverOn(const std::wstring &id, bool on, RectF r, float rad)
{
#ifdef FYW_MEDIR
	hovSeen.push_back(id);
#endif
	if (on) hovNow.push_back(id);
	if (cfg.contrast) Stroke(RectF(r.X + .5f, r.Y + .5f, r.Width - 1, r.Height - 1), rad, M().border, 1);
	const float t = Anim(id + L"~h", on ? 1.f : 0.f, 170);
	if (t <= 0) return;
	if (!on) hovNow.push_back(id);
	// A cor do tema acende por cima, com a beirada mais viva. Em cima da própria cor do tema, quem aparece é o clarão.
	const DWORD c = A().bg & 0xFFFFFF;
	const bool dark = DarkMode();
	Fill(r, rad, Fade(dark ? 0x16FFFFFF : 0x0E000000, t));
	Fill(r, rad, Fade((dark ? 0x30000000 : 0x3A000000) | c, t));
	RectF q = r;
	q.Inflate(-.75f, -.75f);
	if (q.Width > 4 && q.Height > 4) Stroke(q, max(0.f, rad - .75f), Fade(0xC8000000 | c, t), 1.5f);
}
static void Hover(const std::wstring &id, RectF r, float rad) { HoverOn(id, hoverId == id, r, rad); }
// Vidro fosco: o papel de parede do Windows desfocado, no lugar exato em que ele está.
// Uma página desenhada dentro de um painel da home: onde ela começa, a escala e o pedaço à vista.
static RectF hostView;
static std::wstring Bare(const std::wstring &id) { size_t n; return id.empty() || id[0] != L'@' || (n = id.find(L'|')) == id.npos ? id : id.substr(n + 1); }
static void Frost(RectF r, float rad) { if (Glass()) Fill(r, rad, GlassTint()); }
static void PanelGlass(RectF r);
static void Body(RectF r, float rad) // o fundo de um bloco: liso ou com as duas cores dele
{
	if (!skin || !skin->to) { Fill(r, rad, M().panel); return; }
	if (Skip(r)) return;
	GraphicsPath p;
	const float d = max(1.f, min(rad * 2, min(r.Width, r.Height)));
	p.AddArc(r.X, r.Y, d, d, 180, 90);
	p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
	p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
	p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
	p.CloseFigure();
	const float lean = min(r.Width, r.Height) * .5f; // na diagonal, sem virar risco num bloco comprido
	LinearGradientBrush b(r.Width > r.Height ? PointF(r.X - 1, r.Y) : PointF(r.X, r.Y - 1), r.Width > r.Height ? PointF(r.GetRight() + 1, r.Y + lean) : PointF(r.X + lean, r.GetBottom() + 1), Color(M().panel), Color(skin->to));
	b.SetWrapMode(WrapModeTileFlipXY);
	G->FillPath(&b, &p);
}
static float panRad; // o canto do próximo painel, quando não é o de sempre: a barra é redonda como as bolinhas dela
static void Panel(RectF r)
{
	if (hostOn || zoneOn) return; // o fundo do painel já foi desenhado
	float q = panRad > 0 ? panRad : cfg.tight ? 10.f : 22.f;
	if (!Glass()) { Body(r, q); if (cfg.contrast) Stroke(RectF(r.X + .5f, r.Y + .5f, r.Width - 1, r.Height - 1), q, M().border, 1); return; }
	if (Skip(r)) return;
	// Vidro: uma camada lisa e fina, e o que está atrás aparece embaçado através dela.
	if (tiles) { Tile(0, r, (int)(panRad * 10), PanelGlass); return; }
	PanelGlass(r);
}
static void PanelGlass(RectF r)
{
	const float q = panRad > 0 ? panRad : cfg.tight ? 10.f : 22.f;
	Frost(r, q);
	GraphicsPath p;
	const float d = min(q, min(r.Width, r.Height) / 2) * 2;
	p.AddArc(r.X, r.Y, d, d, 180, 90);
	p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
	p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
	p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
	p.CloseFigure();
	// A luz entra por cima e vai sumindo, como numa placa de vidro.
	const bool clear = cfg.mode == 6;
	LinearGradientBrush b(PointF(0, r.Y - 1), PointF(0, r.GetBottom() + 1), Color(clear ? 0x36FFFFFF : 0x1EFFFFFF), Color(clear ? 0x1CFFFFFF : 0x0AFFFFFF));
	G->FillPath(&b, &p);
	RimDraw(r, q, 1);
}
static float HelpW(const std::wstring &t);
static void Help(const std::wstring &t, float x, float cy, DWORD bg);
struct Shrink { // enquanto vive, tudo é desenhado levemente menor em volta do meio do botão
	GraphicsState s = 0;
	Shrink(const std::wstring &id, RectF r)
	{
		const float z = PressZ(id, r);
		if (z > .999f) return;
		s = G->Save();
		const float x = r.X + r.Width / 2, y = r.Y + r.Height / 2;
		G->TranslateTransform(x, y);
		G->ScaleTransform(z, z);
		G->TranslateTransform(-x, -y);
	}
	~Shrink() { if (s) G->Restore(s); }
};
static void Button(const std::wstring &id, RectF r, const std::wstring &s, int kind, std::function<void()> fn,
		   const wchar_t *icon = nullptr)
{
	// kind: 0 discreto, 1 destaque, 2 vermelho
	DWORD bg = kind == 1 ? SelBg() : kind == 2 ? M().live : M().raised;
	DWORD fg = kind == 1 ? SelFg() : kind == 2 ? 0xFFFFFFFF : M().text;
	Shrink z(id, r);
	Fill(r, 99, bg);
	Hover(id, r, 99);
	float tw = TextW(s, 15, SEMI), ts = 15;
	if (icon && tw + 24 > r.Width - 16) icon = nullptr; // não coube: sai o desenho e, se precisar, a letra diminui
	if (!icon) while (ts > 11 && tw > r.Width - 16) tw = TextW(s, --ts, SEMI);
	if (icon) {
		float x = r.X + (r.Width - tw - 24) / 2;
		// Com o "?" no canto, o nome vai um pouco para a esquerda para os dois respirarem.
		if (HelpW(s) && r.Width > tw + 88) x = min(x, r.GetRight() - 52 - tw - 24);
		Icon(icon, RectF(x, r.Y, 16, r.Height), 15, fg);
		Txt(s, RectF(x + 24, r.Y, tw + 4, r.Height), 15, SEMI, fg);
	} else
		Txt(s, r, ts, SEMI, fg, 1);
	Ring(id, r, r.Height / 2);
	Add(id, r, fn);
	if (HelpW(s) && r.Width > tw + (icon ? 24 : 0) + 64) Help(s, r.GetRight() - 30, r.Y + r.Height / 2, M().block);
}
static void Switch(const std::wstring &id, RectF r, bool on)
{
	RectF t(r.GetRight() - 44, r.Y + (r.Height - 26) / 2, 44, 26);
	float v = Anim(id + L"~s", on ? 1.f : 0.f);
	Fill(t, 13, Mix(M().raised, A().bg, v));
	// No meio do caminho a bolinha estica, e assenta redonda.
	const float len = 20 + 24 * max(0.f, v * (1 - v));
	Fill(RectF(t.X + 3 + (38 - len) * v, t.Y + 3, len, 20), 10, Mix(M().faint, A().fg, v));
}
// Nomes difíceis ganham um "?" que explica em uma frase, ao passar o mouse ou clicar.
static const struct { const wchar_t *name, *say; } AJUDA[] = {
	{L"Cores para daltonismo", L"Protanopia e deuteranopia: vermelho e verde se confundem. Tritanopia: azul e amarelo."},
	{L"Contorno mais forte", L"Destaca bem o botão escolhido quando você anda com a tecla Tab."},
	{L"Ler em voz alta", L"Lê o que está embaixo do mouse. A voz sai no som do PC e pode entrar na live."},
#ifdef _WIN32
	{L"Teclado virtual", L"Abre quando você clica para escrever. Nunca aparece na live."},
#else
	{L"Teclado virtual", L"Abre quando você clica para escrever."}, // aqui nenhuma janela se esconde da captura
#endif
	{L"Bitrate do vídeo", L"Quanta imagem é enviada por segundo. Maior fica mais bonito, mas pede mais internet."},
	{L"Bitrate", L"Maior fica mais bonito, mas o arquivo ocupa mais espaço."},
	{L"Bitrate do som", L"Quanto som é enviado por segundo. 160 já fica ótimo."},
	{L"Resolução", L"O tamanho da imagem. Maior é mais nítido, mas pesa mais."},
	{L"Quadros por seg.", L"60 deixa o movimento liso. 30 pesa menos no PC e na internet."},
	{L"Dividir o arquivo", L"Começa um arquivo novo de tempos em tempos. Bom para gravações longas."},
	{L"Codificador", L"Quem prepara o vídeo. Usar a placa de vídeo deixa o jogo mais leve."},
	{L"Controle da taxa", L"Fixa é a que as plataformas pedem. Variável economiza quando a cena está parada."},
	{L"Quadro-chave", L"De quanto em quanto tempo vai uma imagem inteira. Twitch e YouTube pedem 2 s."},
	{L"Predefinição", L"P1 pesa menos. P7 fica mais bonito e pesa mais."},
	{L"Perfil", L"O jeito de comprimir o vídeo. High serve para quase todo mundo."},
	{L"Quadros B", L"Imagens intermediárias que melhoram a qualidade sem gastar mais internet. 2 é o comum."},
	{L"Filtro de escala", L"Como a imagem é diminuída. Lanczos é o mais nítido e Bilinear é o mais leve."},
	{L"Tentar reconectar", L"Se a internet cair, o app tenta voltar para a live sozinho."},
	{L"Formato do vídeo", L"H.264 abre em tudo. HEVC e AV1 deixam o arquivo menor."},
	{L"Arquivo", L"MP4 abre em tudo. MKV não se perde se o PC desligar no meio."},
	{L"Abaixar o som do PC quando falo", L"Quando você fala, o jogo e a música abaixam sozinhos."},
	{L"Abaixar quando falo", L"Quando você fala, o jogo e a música abaixam sozinhos."},
	{L"Baixar ao falar", L"Quando você fala, o jogo e a música abaixam sozinhos."},
	{L"Separar o som de cada programa", L"Cada programa ganha o seu volume. Dá para tirar só a música da live."},
	{L"Melhorar para 4K", L"Aumenta a imagem da webcam e deixa mais nítida. Pesa mais na placa de vídeo."},
	{L"Tirar fundo verde", L"Para quem tem um pano verde atrás. O verde some da imagem."},
	{L"Música fora do VOD", L"A música toca na live e não fica no VOD da Twitch."},
	{L"Live sem música", L"O YouTube guarda a live como ela foi ao ar. Por isso, a música não vai para lá, mas você continua ouvindo."},
	{L"Este som é música", L"Este som sai do VOD e do YouTube quando essa opção está ligada em Plataformas."},
	{L"Testar sem aparecer", L"Faz uma live de teste na Twitch. Ninguém vê."},
	{L"Conferir tudo antes da live", L"Vê se a internet, o microfone, a webcam e a chave estão prontos. Ninguém vê o teste."},
	{L"Atraso da live", L"Quem assiste vê tudo atrasado. Ajuda contra quem usa a sua live para achar você no jogo."},
	{L"Qualidade da live", L"Leve é para internet fraca. Equilibrado serve para a maioria. Máximo pede internet boa."},
	{L"Qualidade", L"Leve é para internet fraca. Equilibrado serve para a maioria. Máximo pede internet boa."},
	{L"Miniatura da live", L"Uma janelinha que mostra como a live está saindo."},
#ifdef _WIN32
	{L"Webcam flutuante", L"A sua webcam numa janelinha por cima de tudo. Só você vê."},
#else
	{L"Webcam flutuante", L"A sua webcam numa janelinha por cima de tudo."},
#endif
	{L"Silêncio a partir de", L"Pausas mais curtas que isso continuam no vídeo."},
	// Com fk: na frente, os filtros do OBS.
	{L"Cenas", L"Cada cena é uma montagem da sua live. Clique para trocar. O botão direito mostra mais opções."},
	{L"Nesta cena", L"Tudo o que faz parte desta cena. O olho mostra ou esconde. As outras cenas não mudam."},
	{L"Convidados", L"A conexão vai direto do computador da pessoa para o seu, pelo VDO.Ninja, um serviço grátis. Use fone para não dar eco."},
	{L"Som", L"Os sons que vão para a live. Clique no nome de um som para ver filtros e efeitos."},
	{L"Título da live", L"O globo vale para todas. Clique numa plataforma para ter título e jogo só dela."},
	{L"Plataformas", L"Onde a sua live aparece. Dá para ligar mais de uma plataforma."},
	{L"Bem juntinhos", L"Tira os espaços entre os blocos, para caber mais coisa."},
	{L"Clipes", L"Guarda os últimos segundos num vídeo curto, com um clique, um atalho ou a sua voz."},
	{L"Vídeos", L"As suas gravações e os seus clipes, prontos para ver e editar."},
	{L"Modo livre", L"Arraste cada bloco para onde quiser e mude o tamanho dele."},
	{L"Modo pausa", L"O que aparece na live enquanto você sai um pouco."},
	{L"Microfone mudo na pausa", L"Ninguém ouve você enquanto a pausa está na tela."},
	{L"Modo um monitor", L"O app vira uma barrinha, para jogar e cuidar da live na mesma tela."},
	{L"Webcam sempre pronta", L"Aparece na hora. A luz da câmera fica acesa."},
	{L"Espelhar a webcam", L"Vira a imagem, como num espelho."},
	{L"Desfoque", L"Quanto o fundo atrás de você fica borrado."},
	{L"Tamanho da interface", L"Aumenta ou diminui tudo no app. A live não muda."},
	{L"Cor de destaque", L"A cor dos botões principais e do que está escolhido."},
	{L"Temas", L"Mudam as cores do app. A live não muda."},
	{L"Qual microfone", L"O microfone que leva a sua voz para a live."},
	{L"Manter o microfone nítido", L"Arraste o quadro até cobrir o microfone ou o que estiver na sua frente. Tudo dentro dele fica nítido."},
	{L"Prévia", L"Aqui você vê como a live está saindo. Arraste as peças para mudar de lugar."},
	{L"Deck", L"Botões grandes que fazem tudo com um clique: trocar de cena, tocar um som, gravar."},
	{L"Tamanho do clipe", L"Quantos segundos para trás entram no clipe."},
	{L"Mostrar na live", L"O título aparece escrito em cima da imagem."},
	{L"Filtros do microfone", L"Ajustes para a sua voz sair mais limpa, como tirar ruído e igualar o volume."},
	{L"Filtros do som do PC", L"Os mesmos ajustes, para o som do jogo, da música e dos programas."},
	{L"Efeito de voz", L"Muda a sua voz na live: grossa, fina, robô, monstro e outras."},
	{L"Ouvir minha voz", L"Você se ouve enquanto ajusta. Use fone para não dar eco."},
	{L"Parar de ouvir", L"Você se ouve enquanto ajusta. Use fone para não dar eco."},
	{L"Adicionar LUT", L"Um arquivo de cor pronto, que muda o clima da imagem."},
	{L"Filtros do OBS", L"Os mesmos filtros do OBS: corte, nitidez, cor, chroma key e outros."},
	{L"Meus filtros", L"Ajustes de cor que você salvou. Clique para usar de novo."},
	{L"fk:noise_suppress_filter", L"Tira ventilador, teclado e barulho de fundo."},
	{L"fk:noise_gate_filter", L"Corta o som quando você não está falando."},
	{L"fk:compressor_filter", L"Deixa o volume parecido: abaixa o que está alto demais."},
	{L"fk:limiter_filter", L"Não deixa o som estourar."},
	{L"fk:expander_filter", L"Abaixa ainda mais os barulhos baixinhos entre as falas."},
	{L"fk:upward_compressor_filter", L"Levanta o que está baixo demais."},
	{L"fk:gain_filter", L"Aumenta ou diminui o volume."},
	{L"fk:basic_eq_filter", L"Ajusta graves, médios e agudos."},
	{L"fk:vst_filter", L"Usa um efeito de som instalado no PC."},
	{L"fk:color_filter", L"Muda brilho, contraste e cor."},
	{L"fk:crop_filter", L"Corta as beiradas da imagem."},
	{L"fk:chroma_key_filter", L"Tira o fundo verde ou azul."},
	{L"fk:color_key_filter", L"Tira da imagem a cor que você escolher."},
	{L"fk:luma_key_filter", L"Tira as partes mais escuras ou mais claras."},
	{L"fk:mask_filter", L"Usa outra imagem para recortar ou misturar."},
	{L"fk:sharpness_filter", L"Deixa a imagem mais nítida."},
	{L"fk:scroll_filter", L"Faz a imagem andar sem parar."},
	{L"fk:scale_filter", L"Muda o tamanho ou a proporção."},
	{L"fk:async_delay_filter", L"Atrasa um pouco, para a imagem e o som saírem juntos."},
	{L"fk:invert_polarity_filter", L"Inverte a onda do som. Ajuda quando dois microfones se anulam."},
	{L"fk:hdr_tonemap_filter", L"Arruma as cores de uma imagem em HDR."},
	{L"fk:clut_filter", L"Um arquivo de cor pronto, que muda o clima da imagem."},
	{L"fk:gpu_delay", L"Atrasa um pouco, para a imagem e o som saírem juntos."},
};
static int HelpOf(const std::wstring &t)
{
	for (int i = 0; i < (int)(sizeof AJUDA / sizeof *AJUDA); i++) if (t == AJUDA[i].name) return i;
	return -1;
}
static float HelpW(const std::wstring &t) { return HelpOf(t) < 0 ? 0.f : 26.f; }
// Chame depois do Add da linha: o "?" fica por cima dela.
static void Help(const std::wstring &t, float x, float cy, DWORD bg = 0)
{
	const int i = HelpOf(t);
	if (i < 0) return;
	const std::wstring id = L"aj" + std::to_wstring(i) + L"_" + std::to_wstring((int)x) + L"_" + std::to_wstring((int)cy);
	RectF b(x, cy - 9, 18, 18), z(x - 4, cy - 14, 26, 28);
	const bool h = Bare(hoverId) == id;
	const float near_ = h ? 1.f : Near(curPan);
	if (near_ > .01f) {
		Fill(b, 9, Fade(h ? M().text : bg ? bg : M().raised, near_));
		Txt(L"?", b, 12, SEMI, Fade(h ? M().panel : M().soft, near_), 1);
	}
	Ring(id, b, 9);
	Add(id, z, [] {});
}
static void ToggleRow(const std::wstring &id, RectF r, const std::wstring &t, const std::wstring &sub, bool on,
		      std::function<void()> fn)
{
	if (!flat) Fill(r, 16, M().block);
	Hover(id, Soft(r), flat ? 14.f : 16.f);
	const int hq = HelpOf(t);
	const bool told = hq >= 0 && sub == AJUDA[hq].say; // a frase já está escrita embaixo do nome
	RectF in(r.X + 16, r.Y, r.Width - 32, r.Height);
	if (sub.empty())
		Txt(t, RectF(in.X, in.Y, in.Width - 56 - HelpW(t), in.Height), 15, SEMI, M().text);
	else {
		// Uma frase de uma linha fica centralizada na altura; a comprida começa em cima.
		const float up = TextW(sub, 13, REG) <= in.Width - 60 ? max(10.f, (in.Height - 40) / 2) : 10.f;
		Txt(t, RectF(in.X, in.Y + up, in.Width - 56 - HelpW(t), 20), 15, SEMI, M().text);
		Txt(sub, RectF(in.X, in.Y + up + 21, in.Width - 56, in.Height - up - 26), 13, REG, M().soft, 0, true);
	}
	Switch(id, in, on);
	Ring(id, Soft(r), flat ? 14.f : 16.f);
	Add(id, r, fn);
	if (!told) Help(t, in.X + min(TextW(t, 15, SEMI), in.Width - 56 - HelpW(t)) + 8, sub.empty() ? in.Y + in.Height / 2 : in.Y + 20);
}
// Desenhos da prévia deitada, em pé e completa, como no Figma. 4 é sol e 5 é lua.
static void ViewIcon(int k, float x, float cy, DWORD c)
{
	if (k > 3) { Icon(k == 4 ? L"\uE706" : L"\uE708", RectF(x, cy - 9, 18, 18), 14, c); return; }
	RectF b = k == 2 ? RectF(x + 4, cy - 8, 10, 16) : RectF(x, cy - 6, 17, 12);
	Stroke(b, 3, c, 1.6f);
	if (k == 3) Fill(RectF(x + 10.5f, cy - 6, 1.6f, 12), 0, c);
}
static float segIn = 4; // folga em volta da opção escolhida; 0 na barra da prévia, para tudo ter a mesma grossura
static void Seg(const std::wstring &id, RectF r, std::vector<std::wstring> opt, int sel, std::function<void(int)> fn,
		bool enabled = true)
{
	// Nas páginas de dentro a escolha é neutra, como no iPhone: a cor fica para o que está ligado e para Entrar ao vivo.
	const bool calm = Lean() && segIn && (flat || hostOn || page != PG_STUDIO);
	Fill(r, 99, segIn && !flat && !calm ? M().block : M().raised);
	const float fs = r.Height < 42 ? 13.f : 14.f;
	// Todas do mesmo tamanho; se um nome não couber, cada uma fica do tamanho do seu nome.
	std::vector<float> pos{0}, tw;
	float need = 0, most = 0, eq = (r.Width - 2 * segIn) / opt.size();
	for (auto &o : opt) { bool ic = !o.empty() && o[0] < 8; tw.push_back(TextW(ic ? o.substr(1) : o, fs, SEMI) + (ic ? 23 : 0)); need += tw.back(); most = max(most, tw.back()); }
	for (size_t i = 0; i < opt.size(); i++) pos.push_back(pos.back() + (most + 10 > eq && need < r.Width - 2 * segIn ? tw[i] + (r.Width - 2 * segIn - need) / opt.size() : eq));
	float at = Anim(id + L"~x", (float)sel);
	{
		int a0 = min((int)opt.size() - 1, max(0, (int)at)), a1 = min((int)opt.size() - 1, a0 + 1);
		float q = at - a0, px = pos[a0] + (pos[a1] - pos[a0]) * q, w0 = pos[a0 + 1] - pos[a0], w1 = pos[a1 + 1] - pos[a1];
		Fill(RectF(r.X + segIn + px, r.Y + segIn, w0 + (w1 - w0) * q, r.Height - 2 * segIn), 99, calm && !Novo() ? DarkMode() ? Mix(M().raised, M().text, .24f) : 0xFFFFFFFF : SelBg());
	}
	for (int i = 0; i < (int)opt.size(); i++) {
		RectF c(r.X + segIn + pos[i], r.Y + segIn, pos[i + 1] - pos[i], r.Height - 2 * segIn);
		std::wstring cid = id + std::to_wstring(i);
		if (i != sel && enabled) Hover(cid, c, 99);
		DWORD fg = Mix(enabled ? M().text : M().faint, SelFg(), max(0.f, 1 - fabsf(at - i)));
		if (!opt[i].empty() && opt[i][0] < 8) {
			std::wstring t = opt[i].substr(1);
			float tw = TextW(t, fs, SEMI), x = c.X + (c.Width - tw - 23) / 2;
			ViewIcon(opt[i][0], x, c.Y + c.Height / 2, fg);
			Txt(t, RectF(x + 23, c.Y, tw + 4, c.Height), fs, SEMI, fg);
		} else Txt(opt[i], c, fs, SEMI, fg, 1);
		if (!enabled) continue;
		Ring(cid, c, c.Height / 2);
		Add(cid, c, [fn, i] { fn(i); });
	}
}
static void Choice(const std::wstring &id, RectF r, const std::wstring &s, bool sel, std::function<void()> fn)
{
	Bloom(id, Soft(r), 14, sel, SelBg(), flat ? 0 : M().block);
	if (!sel) Hover(id, Soft(r), 14);
	Txt(s, RectF(r.X + 16, r.Y, r.Width - 52, r.Height), 14, SEMI, sel ? SelFg() : M().text);
	if (sel) Icon(L"\uE73E", RectF(r.GetRight() - 34, r.Y, 20, r.Height), 14 * max(.05f, OutBack(Anim(id + L"~b", 1.f, 460.f))), SelFg());
	Ring(id, Soft(r), 14);
	Add(id, r, fn);
}
static void Slider(const std::wstring &id, RectF r, float v, std::function<void(float)> fn)
{
	float y = r.Y + r.Height / 2;
	Fill(RectF(r.X, y - 3, r.Width, 6), 3, M().raised);
	Fill(RectF(r.X, y - 3, max(6.f, r.Width * v), 6), 3, A().bg);
	SolidBrush b(Color(DarkMode() ? 0xFFFFFFFF : A().bg));
	float x = r.X + 10 + (r.Width - 20) * v;
	RectF k(x - 10, y - 10, 20, 20);
	G->FillEllipse(&b, k);
	Ring(id, k, 10);
	hits.push_back({RectF(r.X, y - 20, r.Width, 40), nullptr, fn, v, id});
}
static void Meter(RectF r, float db, bool on)
{
	meterRects.push_back(r);
	bool up = r.Height > r.Width;
	float v = on ? min(1.f, max(0.f, (db + 60) / 60)) : 0;
	// Três faixas sempre à mostra, apagadas; o som acende de baixo para cima.
	auto seg = [&](float a, float b, DWORD c) {
		float len = up ? r.Height : r.Width, gap = b < 1 ? 2.f : 0;
		auto part = [&](float p, float q) { return up ? RectF(r.X, r.GetBottom() - len * q + gap, r.Width, len * (q - p) - gap) : RectF(r.X + len * p, r.Y, len * (q - p) - gap, r.Height); };
		Fill(part(a, b), 2, Fade(c, .28f));
		float q = min(v, b);
		if (q > a + .01f) Fill(part(a, q), 2, c);
	};
	seg(0, .67f, M().ok);
	seg(.67f, .86f, M().warn);
	seg(.86f, 1, M().live);
}
static void Fader(const std::wstring &id, RectF r, float v, std::function<void(float)> fn)
{
	float x = r.X + r.Width / 2, y = r.GetBottom() - 10 - (r.Height - 20) * v;
	Fill(RectF(x - 3, r.Y, 6, r.Height), 3, M().raised);
	Fill(RectF(x - 3, y, 6, r.GetBottom() - y), 3, A().bg);
	SolidBrush b(Color(DarkMode() ? 0xFFFFFFFF : A().bg));
	RectF k(x - 10, y - 10, 20, 20);
	G->FillEllipse(&b, k);
	Ring(id, k, 10);
	hits.push_back({RectF(x - 18, r.Y, 36, r.Height), nullptr, fn, v, id, true});
}
static bool grabNew; // o primeiro movimento de um arrasto
static const float ROLLMS = 200;
// A lista desliza até o lugar novo, em vez de pular.
static float Glide(const wchar_t *name, int off) { return roundf(Anim(std::wstring(name) + L"~desliza", (float)off, Bare(dragId) == std::wstring(L"rola") + name ? 1.f : ROLLMS)); }
// As linhas somem aos poucos na beirada quando a lista continua para aquele lado.
static void Veil(RectF v, bool up, bool down)
{
	if (Glass() || (skin && (skin->to || M().panel >> 24 < 0xFF))) return; // no vidro e no degradê o fundo não é uma cor só: viraria uma faixa
	const float h = min(22.f, v.Height / 4);
	const Color a(0xFF000000 | (M().panel & 0xFFFFFF)), b(M().panel & 0xFFFFFF);
	for (int k = 0; k < 2; k++) if (k ? down : up) {
		const RectF r(v.X, k ? v.GetBottom() - h : v.Y, v.Width, h);
		LinearGradientBrush g(PointF(0, r.Y - 1), PointF(0, r.GetBottom() + 1), k ? b : a, k ? a : b);
		G->FillRectangle(&g, r);
	}
}
// A barra de rolagem do app inteiro: fininha, engrossa com o mouse em cima e dá para puxar.
// at é onde a lista está, de 0 a 1; part é o pedaço dela que aparece. Chame depois do HitClip.
static void Roll(const std::wstring &name, RectF t, float at, float part, std::function<void(float)> set)
{
	if (part >= 1 || (t.Width > t.Height ? t.Width : t.Height) < 40) return;
	const std::wstring id = L"rola" + name;
	t.Offset(t.Width > t.Height ? PointF(0, -1) : PointF(-1, 0));
	const bool row = t.Width > t.Height, on = Bare(hoverId) == id || Bare(dragId) == id;
	const float len = row ? t.Width : t.Height, k = min(len * .8f, max(32.f, len * part)), go = len - k, h = Anim(id + L"~r", on ? 1.f : 0.f, 160);
	at = Anim(id + L"~a", min(1.f, max(0.f, at)), Bare(dragId) == id ? 1.f : ROLLMS);
	// Quase some quando o mouse está longe do painel; perto, aparece; em cima, engrossa só para dentro.
	const float see = max(h, .3f + .55f * (curPan < 0 ? 1.f : Anim(id + L"~v", overPan == curPan ? 1.f : 0.f, 260)));
	const float th = 4 + 3 * h, out = row ? t.GetBottom() : t.GetRight(), p = (row ? t.X : t.Y) + go * at;
	if (h > .01f) Fill(row ? RectF(t.X, out - th, len, th) : RectF(out - th, t.Y, th, len), th / 2, Fade(M().raised, h * .7f));
	Fill(row ? RectF(p, out - th, k, th) : RectF(out - th, p, th, k), th / 2, Fade(Mix(M().soft, M().text, h * .35f), see * .75f));
	const float o = row ? t.X : t.Y;
	Hit z{row ? RectF(t.X, out - 10, len, 13) : RectF(out - 9, t.Y, 12, len), nullptr, nullptr, 0, id};
	z.grab = [=](float x, float y) {
		static float hold;
		const float m = (row ? x : y) - o;
		if (grabNew) { grabNew = false; hold = m >= go * at && m <= go * at + k ? m - go * at : k / 2; }
		set(go > 0 ? min(1.f, max(0.f, (m - hold) / go)) : 0.f);
	};
	hits.push_back(z);
}
static bool backTop; // a página ainda não mostrou o nome: o primeiro título leva o botão de voltar do lado
static void RoundIcon(const std::wstring &id, RectF r, const wchar_t *icon, std::function<void()> fn, bool alert);
static void Back();
static void Title(const std::wstring &s, float x, float y, float w)
{
	const float z = s == L"Prévia" || s == L"Cenas" ? 20.f : 22.f;
	if (backTop && s != L"Prévia" && s != L"Cenas") { backTop = false; RoundIcon(L"voltop", RectF(x - 8, y - 1, 32, 32), L"\uE72B", Back, false); x += 36; w -= 36; }
	Txt(s, RectF(x, y, w, 30), z, SEMI, M().text);
	if (s != L"Prévia" || !liveSince) Help(s, x + min(TextW(s, z, SEMI), w) + 10, y + 16);
}
static void Label(const std::wstring &s, float x, float y, float w)
{
	Txt(s, RectF(x, y, w - HelpW(s), 20), 14, SEMI, M().soft);
	Help(s, x + min(TextW(s, 14, SEMI), w - HelpW(s)) + 8, y + 10);
}
// Um grupo de opções: nome em cima, um cartão só e uma linha fina entre uma opção e outra.
struct Line { float h; std::function<void(RectF)> draw; };
static void Rules(float x, float y, float w, const std::vector<float> &h)
{
	float all = 0;
	for (float q : h) all += q;
	Fill(RectF(x, y, w, all), 18, M().block);
	if (!cfg.contrast) for (size_t i = 0; i + 1 < h.size(); i++) { y += h[i]; Fill(RectF(x + 16, y - .5f, w - 32, 1), 0, Fade(M().text, .07f)); } // no alto contraste cada linha já tem o contorno dela
}
static void Group(float x, float &y, float w, const std::wstring &t, const std::vector<Line> &v)
{
	if (!t.empty()) { Label(t, x + 16, y, w - 16); y += 28; }
	std::vector<float> h;
	for (auto &l : v) h.push_back(l.h);
	Rules(x, y, w, h);
	const bool was = flat;
	flat = true;
	for (auto &l : v) { l.draw(RectF(x, y, w, l.h)); y += l.h; }
	flat = was;
	y += 22;
}
static Line Sw(float w, const wchar_t *id, const wchar_t *t, const std::wstring &sub, bool on, std::function<void()> fn)
{
	return {sub.empty() ? 52.f : TextW(sub, 13, REG) > w - 92 ? 84.f : 66.f, [=](RectF r) { ToggleRow(id, r, t, sub, on, fn); }};
}
// Uma linha que abre outra coisa. A vermelha apaga ou desfaz.
static Line To(const wchar_t *id, const std::wstring &t, std::function<void()> fn, const wchar_t *icon = L"\uE76C", bool red = false)
{
	return {52, [=](RectF r) {
		Hover(id, Soft(r), 14);
		Txt(t, RectF(r.X + 16, r.Y, r.Width - 60 - HelpW(t), r.Height), 15, SEMI, red ? M().live : M().text);
		Icon(icon, RectF(r.GetRight() - 36, r.Y, 20, r.Height), icon[0] == 0xE76C ? 11.f : 15.f, red ? M().live : M().soft);
		Ring(id, Soft(r), 14);
		Add(id, r, fn);
		Help(t, r.X + 24 + min(TextW(t, 15, SEMI), r.Width - 60 - HelpW(t)), r.Y + r.Height / 2);
	}};
}
// Nome na esquerda e as escolhas na direita. Se não couber, as escolhas descem para a largura toda.
static Line Pick(float w, const wchar_t *id, const wchar_t *t, const std::vector<std::wstring> &o, int sel, std::function<void(int)> fn, bool enabled = true)
{
	float most = 0;
	for (auto &s : o) most = max(most, TextW(s, 13, SEMI));
	const float need = max(150.f, o.size() * (most + 28) + 8), name = TextW(t, 15, SEMI) + HelpW(t);
	const bool low = need > w - 32 - name - 20;
	return {low ? 94.f : 54.f, [=](RectF r) {
		Txt(t, RectF(r.X + 16, r.Y, r.Width - 32 - HelpW(t), low ? 46.f : r.Height), 15, SEMI, M().text);
		Help(t, r.X + 24 + min(TextW(t, 15, SEMI), r.Width - 32 - HelpW(t)), r.Y + (low ? 23.f : r.Height / 2));
		Seg(id, low ? RectF(r.X + 12, r.Y + 44, r.Width - 24, 38) : RectF(r.GetRight() - 14 - need, r.Y + 8, need, 38), o, sel, fn, enabled);
	}};
}
static float pageEnd; // onde a página de Opções terminou, para ela rolar quando não cabe
static int addType, addId = -1;     // o que está sendo adicionado, ou a peça que está sendo editada
static bool editOwn;
static void TitleSend();
static void GameFind();
static void TitleSite(int i);
static std::wstring EditText(HWND h);
static int warm; // 1 desenhando antes da troca de tamanho, 2 pronto para mostrar
// Título e jogo: o geral vale para todas; cada plataforma pode ter o seu.
// Na interface leve a lista mostra só as que a pessoa usa: ligadas, com chave ou acabadas de escolher. As outras esperam no Adicionar.
static bool platNew[P_COUNT];
static int platCfg = -1;
static bool PlatUsed(int i) { return cfg.plat[i] || !cfg.key[i].empty() || platNew[i] || platCfg == i; }
static bool PlatSee(int i)
{
	if (cfg.platHide[i]) return false;
	if (!cfg.lean || PlatUsed(i)) return true;
	for (int k = 0; k < P_COUNT; k++) if (!cfg.platHide[k] && PlatUsed(k)) return false;
	return i <= P_KICK; // quem ainda não usa nenhuma vê as três primeiras
}
static int PlatShown() { int n = 0; for (int i = 0; i < P_COUNT; i++) n += PlatSee(i); return n; }
static int titOf; // 0 geral, 1 em diante uma plataforma
static std::wstring &TitSlot(int k) { return k ? cfg.titleP[k - 1] : cfg.title; }
static std::wstring &GameSlot(int k) { return k ? cfg.gameP[k - 1] : cfg.game; }
static std::wstring TitFor(int i) { return cfg.titleP[i].empty() ? cfg.title : cfg.titleP[i]; }
static std::wstring GameFor(int i) { return cfg.gameP[i].empty() ? cfg.game : cfg.gameP[i]; }
static void TitSync()
{
	const std::wstring t = TitSlot(titOf), g = GameSlot(titOf);
	if (EditText(edits[E_TITLE]) != t) SetWindowTextW(edits[E_TITLE], t.c_str());
	if (EditText(edits[E_GAME]) != g) SetWindowTextW(edits[E_GAME], g.c_str());
}
static void TitTab(int k) { titOf = k; TitSync(); Redraw(); }
static int naming = -1; // cena que está ganhando nome; 100 é um filtro novo
static const RectF *editIn; // numa página que rola, só o que está à vista
static int botEdit;
static void EditAt(int i, RectF r)
{
	RectF q = hostOn ? RectF(hostX + r.X * hostS, hostY + r.Y * hostS, r.Width * hostS, r.Height * hostS) : r;
	// O campo é uma janela do Windows: só um lugar por vez, e nunca saindo pela borda do painel.
	const bool cut = editPut[i] || (hostOn && !hostView.Contains(q)) || (editIn && !editIn->Contains(r));
	const float ez = (hostOn ? hostS : 1) * (zoneOn ? zoneS : 1);
	if (zoneOn) q = RectF(zoneX + q.X * zoneS, zoneY + q.Y * zoneS, q.Width * zoneS, q.Height * zoneS);
	if (!cut && fabsf(ez - editZ[i]) > .01f) {
		editZ[i] = ez;
		HFONT f = editFont;
		if (fabsf(ez - 1) > .01f) {
			HFONT &z = zFont[(int)lroundf(ez * 100)];
			if (!z) z = CreateFontW(-Px(15 * ez), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, FACES[FaceAt()].reg);
			f = z;
		}
		SendMessageW(edits[i], WM_SETFONT, (WPARAM)f, TRUE);
		SendMessageW(edits[i], EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(Px(2 * ez), Px(2 * ez)));
		editH[i] = FontH(f);
		editM[i] = FontMid(f);
	}
	if (cut && !editPut[i] && GetFocus() == edits[i]) PostMessageW(wnd, WM_APP + 77, 0, 0);
	if (!cut) {
		editPut[i] = true;
		const DWORD bg = EditColor(), fg = M().text;
		if (!editBr[i] || editBg[i] != bg || editFg[i] != fg) {
			if (editBr[i]) DeleteObject(editBr[i]);
			editBr[i] = CreateSolidBrush(RGB(bg >> 16 & 255, bg >> 8 & 255, bg & 255));
			editBg[i] = bg; editFg[i] = fg;
			InvalidateRect(edits[i], nullptr, TRUE);
		}
	}
	// Sem o cursor dentro, o texto é desenhado aqui: a janela do Windows por cima do desenho podia ficar uma barra preta.
	const bool own = cut || GetFocus() != edits[i];
	Fill(r, 12, own && Glass() ? M().block : EditColor());
	if (GetFocus() == edits[i]) Stroke(r, 12, A().bg, 2);
	else Stroke(r, 12, M().border, 1);
	static const wchar_t *CK[] = {L"Chave da Twitch", L"Chave do YouTube", L"Chave da Kick", L"Chave do TikTok", L"Chave do Instagram", L"Chave do Facebook", L"Chave do Kwai", L"Chave do X", L"Chave do LinkedIn", L"Chave da live"};
	static const wchar_t *CS[] = {L"Servidor da Kick", L"Servidor do TikTok", L"Servidor do Instagram", L"Servidor do Facebook", L"Servidor do Kwai", L"Servidor do X", L"Servidor do LinkedIn", L"Servidor da live"};
	static_assert(sizeof CK / sizeof *CK == P_COUNT && sizeof CS / sizeof *CS == E_CHAN - E_SRV_KICK, "campo sem dica");
	const wchar_t *CUE[] = {L"Nome do canal", L"Seu aviso", L"Escreva o título", L"8000", addType == IT_TEXT ? L"Escreva o texto" : L"Cole o endereço", naming == 6000 ? L"Seu nome" : naming == 5701 || naming == 5602 ? L"#C0FF2C" : naming >= 5600 && naming < 5700 ? L"Escreva o texto" : naming > 6000 || naming == 5700 ? L"Dê um nome" : naming >= 5000 ? L"Nome no chat" : L"Dê um nome", L"Jogo ou categoria", L"ID do LivePix", L"Segredo do LivePix", L"Seu canal, tipo @nome", L"Chave do Google", L"Nome do convidado", L"!comando", botEdit == 2 ? L"Escreva o aviso" : botEdit == 3 ? L"Palavras separadas por vírgula" : L"Escreva a resposta", L"Escreva no chat", L"Buscar: microfone, clipe, chave…"};
	bool empty = !GetWindowTextLengthW(edits[i]) && GetFocus() != edits[i];
	if (!cut) { editSeen[i] = !empty && !own; editDrawn[i] = !editSeen[i]; editBox[i] = q; }
	RECT o{};
	const bool stay = warm != 0;
	GetWindowRect(edits[i], &o);
	MapWindowPoints(nullptr, wnd, (POINT *)&o, 2);
	const int top = max(Px(q.Y + 3), Px(q.Y + q.Height / 2) - editM[i]);
	RECT n{Px(q.X + 12 * ez), top, Px(q.X + q.Width - 12 * ez), min(top + editH[i], (int)Px(q.GetBottom() - 3))};
	if (!stay && !cut && !EqualRect(&o, &n)) {
		MoveWindow(edits[i], n.left, n.top, n.right - n.left, n.bottom - n.top, FALSE);
		InvalidateRect(edits[i], nullptr, FALSE); // sem isto, o lugar novo podia ficar preto
	}
	if (empty) {
		std::wstring id = L"campo" + std::to_wstring(i);
		// Sem título próprio, a plataforma mostra apagado o que vem do geral.
		const std::wstring from = titOf && i == E_TITLE ? cfg.title : titOf && i == E_GAME ? cfg.game : L"";
		rawText = !from.empty();
		Txt(from.empty() ? std::wstring((i < P_COUNT ? CK[i] : i < E_CHAN ? CS[i - E_SRV_KICK] : CUE[i - E_CHAN])) : from, RectF(r.X + 14, r.Y, r.Width - 28, r.Height), 15, REG, M().soft);
		rawText = false;
		Ring(id, r, 12);
		Add(id, r, [i] { ShowWindow(edits[i], SW_SHOWNA); SetFocus(edits[i]); });
	} else if (own) {
		std::wstring id = L"campo" + std::to_wstring(i), t = EditText(edits[i]);
		if (GetWindowLongPtrW(edits[i], GWL_STYLE) & ES_PASSWORD) t = std::wstring(min(t.size(), (size_t)18), L'\u2022');
		rawText = true;
		Txt(t, RectF(r.X + 14, r.Y, r.Width - 28, r.Height), 15, REG, M().text);
		rawText = false;
		Ring(id, r, 12);
		Add(id, r, [i] { ShowWindow(edits[i], SW_SHOWNA); SetFocus(edits[i]); });
	} else if (!stay && !IsWindowVisible(edits[i])) ShowWindow(edits[i], SW_SHOWNA);
}
static std::wstring Clock(ULONGLONG since)
{
	ULONGLONG s = since ? (GetTickCount64() - since) / 1000 : 0;
	wchar_t b[32];
	swprintf(b, 32, L"%02llu:%02llu:%02llu", s / 3600, s / 60 % 60, s % 60);
	return b;
}

// ---------- ações ----------
static void Err(const std::wstring &e, const std::wstring &good) { Say(e.empty() ? good : e, !e.empty()); }
static void Go(int i);
static void OpenDir(const std::wstring &d);
static std::wstring RecDir() { return cfg.recDir.empty() ? videoDir : cfg.recDir; }
static int hold; // 3: intervalo no ar
static void PauseSync();
static bool voiceOver; // a frase da pausa veio pela voz
static void SetPause(bool on, int scene = 3)
{
	hold = on ? scene : 0;
	paused = on;
	if (!on && voiceOver) { voiceOver = false; pauseOver.clear(); }
	PauseSync();
	pauseSince = on ? GetTickCount64() : 0;
	ApplyPause(cfg.mode > 7 && DarkMode() ? M().panel & 0xFFFFFF : DarkMode() ? 0x0E0F12 : M().raised & 0xFFFFFF, DarkMode() ? 0xFFFFFF : M().text & 0xFFFFFF);
	Say(on ? L"Pausa ligada: quem assiste vê o seu aviso." : L"Você voltou.");
}
static void Confirm(const std::wstring &ask, const std::wstring &yes, std::function<void()> fn);
static bool ckOn; // o teste antes de entrar está aberto
static void CkOpen();
static void CkDraw();
static bool CkHold();
static void CareFlip();
static void MicTellFlip();
// Minimizado ou guardado na bandeja.
static void BallPaint();
static bool Away() { return IsIconic(wnd) || !IsWindowVisible(wnd); }
static void OpenApp()
{
	camRest = false;
	ShowWindow(wnd, IsIconic(wnd) ? SW_RESTORE : SW_SHOW);
	SetForegroundWindow(wnd);
	ApplyScene();
}
static bool PlatMissing();
static void ToggleLive()
{
	if (AnyLive()) {
		Confirm(liveTest ? L"Encerrar o teste agora?" : L"Encerrar a live agora?", L"Encerrar", [] { EndLive(); Say(DelayEnding() ? L"Encerrando quando o atraso terminar de sair. Para encerrar já, clique em encerrar de novo." : L"Encerrando a live…"); });
		return;
	}
	SaveCfg();
	if (PlatMissing() || CkHold()) return;
	Say(L"Conectando…");
	std::wstring e = GoLive();
	if (!e.empty()) {
		if (Away()) OpenApp();
		if (e[0] == L'F' || e[0] == L'E') Go(PG_LIVE);
		Say(e, true);
	}
}
static void ToggleRec()
{
	if (OutState(O_REC)) StopRec();
	else Err(StartRec(), L"Gravando.");
	Redraw();
}
static void Hotkeys();
// O primeiro toque já liga os clipes; ninguém precisa procurar a chave.
// Live ou gravação em andamento. Os clipes não contam: eles religam sozinhos com a qualidade nova.
static bool recMine; // a gravação que está rodando começou junto com a live
static void DelayPick(int i);
static bool Busy() { return AnyLive() || OutState(O_REC) || OutState(O_RECV) || OutState(O_MARK) || OutState(O_MARKV); }
static std::wstring QualKey()
{
	std::wstring k;
	for (int v : {(int)cfg.quality, (int)cfg.cRes, (int)cfg.cFps, (int)cfg.cBit, (int)cfg.recQ, (int)cfg.rFps, (int)cfg.rRes, (int)cfg.rBit, (int)cfg.rCodec, (int)cfg.aEnc, (int)cfg.aRate, (int)cfg.aKey, (int)cfg.aProf, (int)cfg.aBf, (int)cfg.aPreset, (int)cfg.aScale, (int)cfg.aAudio, (int)cfg.clipLen, (int)cfg.both}) k += std::to_wstring(v) + L" ";
	return k;
}
static std::wstring clipKeyWas, clipKeyNow;
static bool clipAgain;
// Na abertura o microfone ou a placa podem ainda não estar prontos: tenta por um minuto antes de desligar, e aí avisa.
static int lateClips, lateVoice;
static std::wstring VoiceOn();
static void LateTick()
{
	static ULONGLONG at;
	if (!lateClips && !lateVoice || GetTickCount64() - at < 5000) return;
	const bool first = !at;
	at = GetTickCount64();
	if (first) return;
	std::wstring e;
	if (lateClips) { if (!cfg.clips || (e = ClipsOn()).empty()) lateClips = 0; else if (!--lateClips) { cfg.clips = false; Say(e, true); } }
	if (lateVoice) { if (!cfg.voice || (e = VoiceOn()).empty()) lateVoice = 0; else if (!--lateVoice) { cfg.voice = false; Say(e, true); } }
}
static void ClipsWatch()
{
	if (clipAgain) {
		if (OutState(O_CLIP) || OutState(O_CLIPV) || Busy()) return;
		clipAgain = false;
		if (cfg.clips && !ClipsOn().empty()) cfg.clips = false;
		return;
	}
	if (!cfg.clips || OutState(O_CLIP) != ST_ON || Busy()) return;
	std::wstring k = QualKey();
	bool still = k == clipKeyNow; // espera a pessoa parar de mexer
	clipKeyNow = k;
	if (clipKeyWas.empty()) clipKeyWas = k;
	if (k == clipKeyWas || !still) return;
	clipAgain = true;
	clipKeyWas.clear();
	ClipsOff();
}
static void Clip()
{
	if (SaveClip()) { Say(L"Salvando o clipe…"); return; }
	if (OutState(O_CLIP) != ST_OFF) { Say(L"Os clipes ainda estão ligando. Tente de novo em um instante."); return; }
	cfg.clips = true;
	Hotkeys();
	std::wstring e = ClipsOn();
	if (!e.empty()) cfg.clips = false;
	Err(e, L"Clipes ligados. No próximo toque eu salvo os últimos segundos.");
	SaveCfg();
}
static std::wstring Clock(ULONGLONG t);
static void MarkSet(bool on, bool said = false)
{
	if (!on) {
		if (!OutState(O_MARK)) { if (said) Say(L"Nenhum clipe começou. Diga “iniciar clipe”."); return; }
		MarkOff();
		Say(L"Salvando o clipe…");
		return;
	}
	if (!OutState(O_MARK)) {
		const std::wstring e = MarkOn();
		if (!e.empty()) { Say(e, true); return; }
	}
	Say(cfg.voice ? L"Clipando. Para acabar, diga “terminar clipe”." : L"Clipando.");
}
static std::vector<std::wstring> VoiceScenes();
static std::vector<std::wstring> SimScenes();
static void SimQuem(); // assistente.inl
static std::wstring VoiceOn()
{
	voiceLang = LANGS[lang].code;
	SimQuem();
	if (cfg.voiceAi && SimHas() && SimReady()) return SimStart(wnd, SimScenes(), cfg.micId);
	return VoiceStart(wnd, VoiceScenes());
}
static double voiceHuh = -1e9, voiceGot = -1e9; // ouviu e não entendeu; entendeu
static std::wstring voiceSaid; // a última frase ouvida: só na memória, para a pessoa conferir na tela
static double voiceSaidAt = -1e9;
// O que ainda não existe fora do Windows: a tela diz, em vez de ligar e não fazer nada.
#ifdef _WIN32
static bool Falta(const wchar_t *) { return false; }
#else
static bool Falta(const wchar_t *what) { Say(L"“" + std::wstring(what) + L"” ainda não funciona neste sistema.", true); Redraw(); return true; }
#endif
static void SimPanel(float x, float &y, float w); // assistente.inl
static void SimNamed(std::wstring t);
static bool simAprende; // está aprendendo a ouvir o nome novo
static void VoiceToggle()
{
	if (cfg.voice) { VoiceStop(); if (simGet < 0) SimStop(); cfg.voice = false; Say(L"Comando de voz desligado."); return; }
	std::wstring e = VoiceOn();
	cfg.voice = e.empty();
	if (cfg.voice && !cfg.clips && !Busy()) { cfg.clips = true; Hotkeys(); if (!ClipsOn().empty()) cfg.clips = false; } // "clipa isso" já funciona na primeira vez
	Err(e, SimUp() ? L"Abrindo a Simone…" : L"Comando de voz ligado. Diga “clipa isso”.");
	SaveCfg();
}
// A IA da Simone, ligada ou não. Sem ela valem as frases prontas, pelo Windows.
static void SimSwitch()
{
	cfg.voiceAi = !cfg.voiceAi;
	SaveCfg();
	if (cfg.voice) { VoiceStop(); if (simGet < 0) SimStop(); const std::wstring e = VoiceOn(); if (!e.empty()) { cfg.voice = false; Say(e, true); } }
	Redraw();
}
static void SetMode(int m, int accent = -1);
// A tela antiga some por cima da nova.
static void StartFade(bool all = false) // all: a tela inteira muda, como numa troca de tema. No visual novo, o resto tem as próprias entradas e saídas
{
	if (!canvas || (Novo() && !all)) return;
	before.size(now_.w, now_.h);
	BitBlt(before.dc, 0, 0, now_.w, now_.h, now_.dc, 0, 0, SRCCOPY);
	fade = 1; // o tempo só conta quando a tela nova estiver pronta
}
static bool fxOn, framing, dashFull; // dashFull: a câmera do painel da live na janela inteira
static bool nvOneTab, nvList; // a aba Um monitor; em tela estreita, a lista dos Ajustes no lugar da página
static void Go(int i)
{
	nvOneTab = nvList = false;
	fxOn = framing = dashFull = false;
	SaveCfg();
	if (i == PG_CONF) { devs[2] = Devices(2); devs[1] = Devices(1); }
	if (i == PG_CAM) devs[0] = Devices(0);
	if (i == PG_SOUND) devs[1] = Devices(1);
	if (page != i) { StartFade(); enterAt = Now() + 60; for (int k = 0; k < 2; k++) { pvZ[k] = 1; pvX[k] = pvY[k] = 0; } }
	page = i;
	Redraw();
}
// "Só a tela" não tem webcam: ligar a webcam por lá volta para a cena com ela.
static bool CamShown() { return cfg.camOn && cfg.scene != 2; }
static void CamToggle()
{
	bool on = !CamShown();
	cfg.camOn = on;
	if (on && cfg.scene == 2) cfg.scene = 0;
	ApplyScene();
	Say(on ? L"Webcam ligada." : L"Webcam escondida.");
}

// ---------- telas ----------
// Logos oficiais em vetor (caminhos SVG de 24x24, do Simple Icons, que é livre).
static void SvgPath(GraphicsPath &g, const wchar_t *s)
{
	float x = 0, y = 0, sx = 0, sy = 0;
	wchar_t c = 0;
	auto num = [&] {
		while (*s == L' ' || *s == L',') s++;
		wchar_t *e;
		float v = (float)wcstod(s, &e);
		s = e;
		return v;
	};
	while (*s) {
		if (*s == L' ') { s++; continue; }
		if (iswalpha(*s)) c = *s++;
		bool rel = iswlower(c) != 0;
		float ox = rel ? x : 0, oy = rel ? y : 0, nx = x, ny = y;
		switch (towlower(c)) {
		case L'z': g.CloseFigure(); x = sx; y = sy; continue;
		case L'm':
			x = sx = ox + num(); y = sy = oy + num();
			g.StartFigure();
			c = rel ? L'l' : L'L';
			continue;
		case L'h': nx = ox + num(); break;
		case L'v': ny = oy + num(); break;
		case L'l': nx = ox + num(); ny = oy + num(); break;
		case L'c': {
			float p[6];
			for (int k = 0; k < 6; k++) p[k] = num() + (k % 2 ? oy : ox);
			g.AddBezier(x, y, p[0], p[1], p[2], p[3], p[4], p[5]);
			x = p[4]; y = p[5];
			continue;
		}
		default: return;
		}
		g.AddLine(x, y, nx, ny);
		x = nx; y = ny;
	}
}
static const wchar_t *LOGO[] = {
		L"M11.571 4.714h1.715v5.143H11.57zm4.715 0H18v5.143h-1.714zM6 0L1.714 4.286v15.428h5.143V24l4.286-4.286h3.428L22.286 12V0zm14.571 11.143l-3.428 3.428h-3.429l-3 3v-3H6.857V1.714h13.714Z",
		L"M9.2 7.2v9.6l8.2-4.8z",
		L"M1.333 0h8v5.333H12V2.667h2.667V0h8v8H20v2.667h-2.667v2.666H20V16h2.667v8h-8v-2.667H12v-2.666H9.333V24h-8Z",
		L"M12.525.02c1.31-.02 2.61-.01 3.91-.02.08 1.53.63 3.09 1.75 4.17 1.12 1.11 2.7 1.62 4.24 1.79v4.03c-1.44-.05-2.89-.35-4.2-.97-.57-.26-1.1-.59-1.62-.93-.01 2.92.01 5.84-.02 8.75-.08 1.4-.54 2.79-1.35 3.94-1.31 1.92-3.58 3.17-5.91 3.21-1.43.08-2.86-.31-4.08-1.03-2.02-1.19-3.44-3.37-3.65-5.71-.02-.5-.03-1-.01-1.49.18-1.9 1.12-3.72 2.58-4.96 1.66-1.44 3.98-2.13 6.15-1.72.02 1.48-.04 2.96-.04 4.44-.99-.32-2.15-.23-3.02.37-.63.41-1.11 1.04-1.36 1.75-.21.51-.15 1.07-.14 1.61.24 1.64 1.82 3.02 3.5 2.87 1.12-.01 2.19-.66 2.77-1.61.19-.33.4-.67.41-1.06.1-1.79.06-3.57.07-5.36.01-4.03-.01-8.05.02-12.07z",
		L"", // Instagram: desenhado acima
		L"M10.5 24v-9.294H7.371v-3.621h3.129V8.41c0-3.099 1.894-4.785 4.659-4.785 1.325 0 2.464.097 2.796.141v3.24h-1.921c-1.5 0-1.792.721-1.792 1.771v2.311h3.584l-.465 3.63H14.242V24z",
		L"", // Kwai: desenhado acima
		L"M18.901 1.153h3.68l-8.04 9.19L24 22.846h-7.406l-5.8-7.584-6.638 7.584H.474l8.6-9.83L0 1.154h7.594l5.243 6.932zM17.61 20.644h2.039L6.486 3.24H4.298z",
		L"M20.447 20.452h-3.554v-5.569c0-1.328-.027-3.037-1.852-3.037-1.853 0-2.136 1.445-2.136 2.939v5.667H9.351V9h3.414v1.561h.046c.477-.9 1.637-1.85 3.37-1.85 3.601 0 4.267 2.37 4.267 5.455v6.286zM5.337 7.433c-1.144 0-2.063-.926-2.063-2.065 0-1.138.92-2.063 2.063-2.063 1.14 0 2.064.925 2.064 2.063 0 1.139-.925 2.065-2.064 2.065zm1.782 13.019H3.555V9h3.564v11.452z",
};
// O desenho de uma rede em branco, do tamanho s, a partir do ponto zero: é o que os overlays animados usam.
static void ArtIcon(int id, Graphics &g, float s)
{
	SolidBrush b(Color(255, 255, 255, 255));
	Pen p(Color(255, 255, 255, 255), s * .085f);
	auto box = [&](float x, float y, float w, float h, float d, bool fill) {
		GraphicsPath q;
		q.AddArc(x, y, d, d, 180, 90); q.AddArc(x + w - d, y, d, d, 270, 90); q.AddArc(x + w - d, y + h - d, d, d, 0, 90); q.AddArc(x, y + h - d, d, d, 90, 90);
		q.CloseFigure();
		if (fill) g.FillPath(&b, &q); else g.DrawPath(&p, &q);
	};
	if (id == P_INSTA) {
		box(s * .06f, s * .06f, s * .88f, s * .88f, s * .5f, false);
		g.DrawEllipse(&p, s * .29f, s * .29f, s * .42f, s * .42f);
		g.FillEllipse(&b, s * .7f, s * .19f, s * .11f, s * .11f);
		return;
	}
	if (id == P_KWAI) {
		g.DrawEllipse(&p, s * .1f, s * .08f, s * .32f, s * .32f);
		g.DrawEllipse(&p, s * .54f, s * .08f, s * .32f, s * .32f);
		GraphicsPath q(FillModeAlternate);
		const float x = s * .04f, y = s * .47f, w = s * .9f, h = s * .47f, d = s * .26f;
		q.AddArc(x, y, d, d, 180, 90); q.AddArc(x + w - d, y, d, d, 270, 90); q.AddArc(x + w - d, y + h - d, d, d, 0, 90); q.AddArc(x, y + h - d, d, d, 90, 90);
		q.CloseFigure();
		const PointF t[] = {{s * .41f, s * .58f}, {s * .62f, s * .705f}, {s * .41f, s * .83f}};
		q.AddPolygon(t, 3);
		g.FillPath(&b, &q);
		return;
	}
	if (id < 0 || (id >= P_OTHER && id != REDE_DISCORD)) { // um globo
		g.DrawEllipse(&p, s * .06f, s * .06f, s * .88f, s * .88f);
		g.DrawEllipse(&p, s * .3f, s * .06f, s * .4f, s * .88f);
		g.DrawLine(&p, s * .1f, s * .35f, s * .9f, s * .35f);
		g.DrawLine(&p, s * .1f, s * .65f, s * .9f, s * .65f);
		return;
	}
	static const wchar_t *DISCORD = L"M20.32 4.37C18.76 3.66 17.12 3.15 15.43 2.86C15.4 2.85 15.37 2.86 15.35 2.89C15.14 3.27 14.91 3.76 14.74 4.14C12.93 3.87 11.08 3.87 9.26 4.14C9.07 3.71 8.87 3.3 8.64 2.89C8.62 2.87 8.59 2.85 8.56 2.86C6.87 3.15 5.23 3.65 3.68 4.37C3.66 4.38 3.65 4.39 3.65 4.4C0.53 9.05 -0.32 13.58 0.1 18.06C0.1 18.08 0.11 18.1 0.13 18.11C1.94 19.46 3.97 20.48 6.12 21.14C6.15 21.15 6.19 21.14 6.21 21.12C6.67 20.49 7.08 19.82 7.43 19.12C7.44 19.1 7.44 19.08 7.44 19.06C7.43 19.04 7.41 19.02 7.39 19.02C6.75 18.77 6.12 18.47 5.52 18.12C5.5 18.11 5.48 18.09 5.48 18.06C5.48 18.04 5.49 18.01 5.51 18C5.64 17.9 5.76 17.8 5.88 17.7C5.91 17.69 5.94 17.68 5.96 17.69C9.89 19.49 14.14 19.49 18.02 17.69C18.05 17.68 18.08 17.68 18.1 17.7C18.22 17.8 18.35 17.9 18.47 18C18.49 18.01 18.51 18.04 18.5 18.06C18.5 18.09 18.49 18.11 18.47 18.12C17.87 18.47 17.24 18.77 16.59 19.01C16.57 19.02 16.56 19.04 16.55 19.06C16.54 19.08 16.54 19.1 16.55 19.12C16.91 19.82 17.33 20.48 17.78 21.11C17.8 21.14 17.83 21.15 17.86 21.14C20.02 20.48 22.05 19.46 23.86 18.11C23.88 18.1 23.89 18.08 23.9 18.06C24.4 12.88 23.06 8.38 20.35 4.4C20.34 4.39 20.33 4.37 20.32 4.37ZM8.02 15.33C6.84 15.33 5.86 14.25 5.86 12.91C5.86 11.58 6.82 10.49 8.02 10.49C9.23 10.49 10.2 11.59 10.18 12.91C10.18 14.24 9.22 15.33 8.02 15.33ZM15.99 15.33C14.81 15.33 13.84 14.24 13.84 12.91C13.84 11.58 14.79 10.49 15.99 10.49C17.2 10.49 18.17 11.59 18.15 12.91C18.15 14.24 17.21 15.33 16 15.33Z"; // Simple Icons, CC0
	GraphicsPath q(FillModeAlternate);
	if (id == P_YOUTUBE) {
		const float y = s * .15f, h = s * .7f, d = s * .36f;
		q.AddArc(0.f, y, d, d, 180, 90); q.AddArc(s - d, y, d, d, 270, 90); q.AddArc(s - d, y + h - d, d, d, 0, 90); q.AddArc(0.f, y + h - d, d, d, 90, 90);
		q.CloseFigure();
		const PointF t[] = {{s * .4f, s * .34f}, {s * .68f, s * .5f}, {s * .4f, s * .66f}};
		q.AddPolygon(t, 3);
	} else {
		SvgPath(q, id == REDE_DISCORD ? DISCORD : LOGO[id]);
		Matrix m(s / 24, 0, 0, s / 24, 0, 0);
		q.Transform(&m);
	}
	g.FillPath(&b, &q);
}
static void PlatformBadge(int i, float x, float y, float s)
{
	if (Skip(RectF(x, y, s, s))) return;
	if (i == P_INSTA) {
		// O quadradinho com a lente, no degradê da marca.
		GraphicsPath q;
		const float d = s * .56f;
		q.AddArc(x, y, d, d, 180, 90); q.AddArc(x + s - d, y, d, d, 270, 90); q.AddArc(x + s - d, y + s - d, d, d, 0, 90); q.AddArc(x, y + s - d, d, d, 90, 90);
		q.CloseFigure();
		LinearGradientBrush gb(PointF(x, y + s), PointF(x + s, y), Color(0xFFFEDA75), Color(0xFF4F5BD5));
		const Color c[] = {Color(0xFFFEDA75), Color(0xFFFA7E1E), Color(0xFFD62976), Color(0xFF962FBF), Color(0xFF4F5BD5)};
		const REAL at[] = {0, .25f, .5f, .75f, 1};
		gb.SetInterpolationColors(c, at, 5);
		gb.SetWrapMode(WrapModeTileFlipXY);
		G->FillPath(&gb, &q);
		const float t = max(1.f, s * .068f), a = s * .23f;
		Stroke(RectF(x + a, y + a, s - 2 * a, s - 2 * a), s * .16f, 0xFFFFFFFF, t);
		Stroke(RectF(x + s * .37f, y + s * .37f, s * .26f, s * .26f), s * .13f, 0xFFFFFFFF, t);
		Fill(RectF(x + s * .62f, y + s * .315f, s * .066f, s * .066f), s * .033f, 0xFFFFFFFF);
		return;
	}
	if (i == P_KWAI) {
		// A câmera com as duas lentes.
		Fill(RectF(x, y, s, s), s * .28f, PLATC[i]);
		const float t = max(1.2f, s * .085f);
		Stroke(RectF(x + s * .25f, y + s * .19f, s * .22f, s * .22f), s * .11f, 0xFFFFFFFF, t);
		Stroke(RectF(x + s * .53f, y + s * .19f, s * .22f, s * .22f), s * .11f, 0xFFFFFFFF, t);
		Fill(RectF(x + s * .2f, y + s * .47f, s * .6f, s * .34f), s * .11f, 0xFFFFFFFF);
		SolidBrush b((Color(PLATC[i])));
		PointF q[] = {{x + s * .44f, y + s * .55f}, {x + s * .59f, y + s * .64f}, {x + s * .44f, y + s * .73f}};
		G->FillPolygon(&b, q, 3);
		return;
	}
	if (i == P_OTHER) { Fill(RectF(x, y, s, s), s * .28f, PLATC[i]); Icon(L"\uE774", RectF(x, y, s, s), s * .62f, 0xFFFFFFFF); return; }
	Fill(RectF(x, y, s, s), s * .28f, PLATC[i]);
	float z = i == P_YOUTUBE ? s * .8f : i == P_FACE ? s * .8f : s * .56f;
	GraphicsPath p(FillModeAlternate);
	SvgPath(p, LOGO[i]);
	Matrix m(z / 24, 0, 0, z / 24, x + (s - z) / 2, i == P_FACE ? y + s - z : y + (s - z) / 2); // o f encosta embaixo
	p.Transform(&m);
	SolidBrush b(Color(i == P_KICK ? 0xFF53FC18 : 0xFFFFFFFF));
	if (i == P_YOUTUBE) {
		Fill(RectF(x + s * .16f, y + s * .26f, s * .68f, s * .48f), s * .13f, 0xFFFFFFFF);
		b.SetColor(Color(PLATC[i]));
	}
	G->FillPath(&b, &p);
}
static int platBad[P_COUNT]; // por que a última live parou nesta plataforma; 0 é nada
static int platAsk = -1;     // a pessoa pediu para ver a explicação desta, mesmo com a chave pronta
static std::wstring StateText(int i, DWORD &c)
{
	int s = OutState(i);
	if (!s && platBad[i]) { c = M().live; return L"Não deu certo"; }
	c = s == ST_ON ? M().ok : s ? M().warn : M().soft;
	return s == ST_ON ? (liveTest ? L"Testando" : L"Ao vivo") : s == ST_CONNECTING ? L"Conectando" : s == ST_RECONNECTING ? L"Reconectando" : cfg.key[i].empty() ? L"Falta a chave" : L"Pronta";
}
// Um som do painel: -1 microfone, -2 som do PC, 10 em diante: o que foi adicionado.
// -50 sons do Windows; de -100 para baixo, cada programa que toca.
static AppSnd *AppOf(int e) { size_t i = (size_t)(-100 - e); return e <= -100 && i < cfg.apps.size() ? &cfg.apps[i] : nullptr; }
static bool *SndOn(int e) { if (e == -50) return &cfg.winOn; if (auto *a = AppOf(e)) return &a->on; if (e == -1) return &cfg.micOn; if (e == -2) return &cfg.deskOn; Item *t = ItemOf(e); return t ? IsGuest(*t) ? &t->voice : &t->on : nullptr; }
static float *SndVol(int e) { if (e == -50) return &cfg.winVol; if (auto *a = AppOf(e)) return &a->vol; if (e == -1) return &cfg.volMic; if (e == -2) return &cfg.volDesk; Item *t = ItemOf(e); return t ? &t->vol : nullptr; }
static float SndDb(int e)
{
#ifdef FYW_MEDIR
	if (GetEnvironmentVariableW(L"FYW_VOZ", nullptr, 0)) return e == -1 ? -14.f : -28.f; // voz de mentira, só na versão de teste
#endif
	if (e == -50) return AppLevel(L"");
	if (auto *a = AppOf(e)) return AppLevel(a->exe);
	if (e == -2 && AppsOn()) return AppsLevel();
	return e == -1 ? levelMic.load() : e == -2 ? levelDesk.load() : ItemLevel(e);
}
static std::wstring SndName(int e) { if (e == -50) return L"Windows"; if (auto *a = AppOf(e)) return a->name; if (e == -1) return L"Microfone"; if (e == -2) return L"Som do PC"; Item *t = ItemOf(e); return t ? t->name : L""; }
static std::wstring SndId(int e) { if (e <= -50) return L"sa" + std::to_wstring(-e); return e == -1 ? L"mic" : e == -2 ? L"pc" : L"sn" + std::to_wstring(e); }
static const wchar_t *SndIcon(int e, bool on) { Item *t = ItemOf(e); if (t && t->type == IT_MICX && t->so.kind) return on ? L"\uE8D6" : L"\uE74F"; return e == -1 || (t && t->type == IT_MICX) ? on ? L"\uE720" : L"\uF781" : on ? L"\uE767" : L"\uE74F"; }
static std::vector<int> Snds()
{
	std::vector<int> v;
	if (!cfg.hideMic) v.push_back(-1);
	if (!cfg.hidePc) v.push_back(-2);
	if (AppsOn()) {
		for (size_t i = 0; i < cfg.apps.size(); i++) if (!cfg.apps[i].hide && AppHere(cfg.apps[i].exe)) v.push_back(-100 - (int)i);
		if (!cfg.winHide) v.push_back(-50);
	}
	for (auto &t : cfg.items) if (ItSound(t.type) && !t.hide) v.push_back(t.id);
	return v;
}
static std::wstring SndText(int e)
{
	bool *on = SndOn(e);
	float *v = SndVol(e);
	if (!on || !*on || !v || *v < .02f) return L"Mudo";
	int db = (int)lroundf(60 * log10f(*v)); // a mesma curva do OBS
	return (db < 0 ? L"\u2212" + std::to_wstring(-db) : std::to_wstring(db)) + L" dB";
}
static void SndMute(int e)
{
	bool *on = SndOn(e);
	if (!on) return;
	*on = !*on;
	ApplyAudio();
	ApplyScene();
	Say(SndName(e) + (*on ? L" ligado." : L" mudo."));
}
static void SndSet(int e, float v) { if (float *q = SndVol(e)) { *q = v; ApplyAudio(); } }
static void SndHide(int e)
{
	if (NvShut()) return;
	if (e == -1) cfg.hideMic = true;
	else if (e == -2) cfg.hidePc = true;
	else if (e == -50) cfg.winHide = true;
	else if (auto *a = AppOf(e)) a->hide = true;
	else if (Item *t = ItemOf(e)) t->hide = true;
	SaveCfg();
	Say(L"Saiu só do painel; o som continua. Para voltar, clique no olho riscado no alto do Som.");
}
static void MenuSnd(int e);
static void MenuSound(bool isMic);
static void MenuAppSnd(int e);
static void SndOpen(int e) { if (e == -1 || e == -2) MenuSound(e == -1); else if (e <= -50) MenuAppSnd(e); else MenuSnd(e); }
static bool PauseTyping();
static std::vector<std::pair<RectF, int>> sndSpots; // onde está cada som: botão direito abre o menu dele
// O nome abre os ajustes, com a setinha do lado para dar a dica.
static void SndTitle(RectF t, int e, int al)
{
	const std::wstring s = SndName(e), id = SndId(e) + L"n";
	const float full = TextW(s, 13, SEMI), tip = full + 16 <= t.Width ? 14.f : 0.f, w = min(t.Width - tip, full), x = al ? t.X + (t.Width - w - tip) / 2 : t.X;
	Txt(s, RectF(x, t.Y, w + 2, t.Height), 13, SEMI, M().text);
	if (tip) Icon(L"\uE70D", RectF(x + w + 4, t.Y, 10, t.Height), 8, M().soft);
	Add(id, RectF(t.X, t.Y - 4, t.Width, t.Height + 8), [e] { SndOpen(e); });
	Ring(id, RectF(t.X, t.Y - 4, t.Width, t.Height + 8), 8);
}
static void RoundIcon(const std::wstring &id, RectF r, const wchar_t *icon, std::function<void()> fn, bool alert = false);
static void SoundStrip(RectF r, int e)
{
	sndSpots.push_back({r, e});
	bool *p = SndOn(e);
	float *q = SndVol(e);
	if (!p || !q) return;
	bool on = *p;
	std::wstring id = SndId(e);
	Fill(r, 16, M().block);
	const RectF b(r.X + 12, r.Y + 14, 32, 32);
	RoundIcon(id + L"m", b, SndIcon(e, on), [e] { SndMute(e); }, !on);
	float x = b.GetRight() + 12, w = r.GetRight() - 16 - x;
	SndTitle(RectF(x, r.Y + 8, w - 52, 20), e, 0);
	Txt(SndText(e), RectF(x, r.Y + 8, w, 20), 13, REG, M().soft, 2);
	Slider(id + L"v", RectF(x, r.Y + 28, w, 26), *q, [e](float v) { SndSet(e, v); });
	Meter(RectF(x, r.Y + min(60.f, r.Height - 14), w, 6), SndDb(e), on);
}
static const float THEMEW = 92;
// O fundo de uma linha de lista: na tela simples ela fica solta dentro do painel, sem caixa em volta.
static void RowBg(RectF r, float rad) { if (!Lean() || curPan < 0) Fill(r, rad, M().block); }
static int Twin(int b);
static void DarkSet(bool on)
{
	if (on == DarkMode()) return;
	if (cfg.blend >= 0) BlendSet(Twin(cfg.blend));
	else if (Glass()) SetMode(on ? 7 : 6);
	else SetMode(on ? 0 : 1, cfg.accent >= 4 && cfg.accent != 6 && cfg.accent != 8 ? 0 : -1);
}
static bool WinDark()
{
	DWORD v = 1, n = sizeof v;
	RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &n);
	return !v;
}
static void SysSync() { if (cfg.sysMode && WinDark() != DarkMode()) DarkSet(WinDark()); }
// Um interruptor só: sol no claro, lua no escuro.
static void ThemeSwitch(float right, float y)
{
	RectF t(right - THEMEW, y, THEMEW, 46);
	bool dark = AppDark();
	float v = Anim(L"claro~s", dark ? 1.f : 0.f, 320);
	Frost(t, 23);
	Fill(t, 23, M().raised);
	Hover(L"claro", t, 23);
	Icon(L"\uE706", RectF(t.X + 4, t.Y + 4, 38, 38), 18, Fade(M().soft, v));
	Icon(L"\uE708", RectF(t.GetRight() - 42, t.Y + 4, 38, 38), 18, Fade(M().soft, 1 - v));
	RectF k(t.X + 4 + (THEMEW - 46) * v, t.Y + 4, 38, 38);
	Fill(k, 19, SelBg());
	Icon(dark ? L"\uE708" : L"\uE706", k, 18, SelFg());
	Ring(L"claro", t, 23);
	Add(L"claro", t, [] {
		cfg.sysMode = false;
		DarkSet(!DarkMode());
		SaveCfg();
	});
}
static void RoundIcon(const std::wstring &id, RectF r, const wchar_t *icon, std::function<void()> fn, bool alert)
{
	Shrink z(id, r);
	const float v = Bloom(id, r, 99, alert, M().live, M().raised);
	Hover(id, r, 99);
	Icon(icon, r, r.Width * .4f * (1 + .28f * sinf(3.1416f * v)), Mix(M().text, 0xFFFFFFFF, v));
	Ring(id, r, r.Width / 2);
	Add(id, r, fn);
}
static float PreRad() { return Novo() ? 22.f : 14.f; } // os cantos da prévia
static void PreviewOne(int k, RectF r)
{
	preRect[k] = r;
	preVisible[k] = true;
	Fill(r, PreRad(), M().block);
}
// Deitada, em pé ou as duas, sempre na proporção certa.
static void PreviewPair(RectF r, int to)
{
	float g = 12, h = r.Height;
	if (cfg.view == 2) {
		h = min(h, (r.Width - g) / (16 / 9.f + 9 / 16.f));
		float w = h * 16 / 9, v = h * 9 / 16, x = r.X + (r.Width - w - v - g) / 2, y = r.Y + (r.Height - h) / 2;
		PreviewOne(to, RectF(x, y, w, h));
		PreviewOne(to + 1, RectF(x + w + g, y, v, h));
		return;
	}
	float asp = cfg.view ? 9 / 16.f : 16 / 9.f;
	h = min(h, r.Width / asp);
	PreviewOne(to + (cfg.view == 1), RectF(r.X + (r.Width - h * asp) / 2, r.Y + (r.Height - h) / 2, h * asp, h));
}
static void Take();
static void MenuTrans();
static const wchar_t *TransName();
static void PreviewArea(RectF r)
{
	if (!cfg.two) { PreviewPair(r, 0); return; }
	// Modo estúdio: a prévia de um lado, a live do outro e a transição no meio.
	const float asp = cfg.view == 2 ? 16 / 9.f + 9 / 16.f : cfg.view ? 9 / 16.f : 16 / 9.f, cap = 26;
	auto side = [&](RectF q, int to) {
		Fill(RectF(q.X + 4, q.Y + 6, 8, 8), 4, to ? M().live : M().soft);
		Txt(to ? L"Na live" : L"Prévia", RectF(q.X + 20, q.Y, q.Width - 24, 20), 13, SEMI, to ? M().text : M().soft);
		PreviewPair(RectF(q.X, q.Y + cap, q.Width, q.Height - cap), to);
	};
	auto mid = [&](RectF q, bool row) {
		const float w = row ? (q.Width - 10) / 2 : q.Width;
		RectF a(q.X, q.Y, w, 44), b(row ? q.X + w + 10 : q.X, row ? q.Y : q.Y + 52, w, row ? 44.f : 36.f);
		Button(L"tomar", a, L"Transição", 1, Take);
		Button(L"tomarqual", b, TransName(), 0, MenuTrans);
	};
	const float mw = 128, g = 12, sw = (r.Width - mw - 2 * g) / 2, sh = (r.Height - 44 - 2 * g) / 2;
	if (min(sw, (r.Height - cap) * asp) >= min(r.Width, (sh - cap) * asp)) {
		// Encolhe as duas juntas, para os lados ficarem do mesmo tamanho e na mesma altura.
		const float h = min(r.Height, sw / asp + cap), y = r.Y + (r.Height - h) / 2, w = min(sw, (h - cap) * asp), x = r.X + (r.Width - 2 * w - mw - 2 * g) / 2;
		side(RectF(x, y, w, h), 0);
		mid(RectF(x + w + g, y + cap + (h - cap - 88) / 2, mw, 88), false);
		side(RectF(x + w + mw + 2 * g, y, w, h), 2);
	} else {
		const float w = min(r.Width, max(260.f, (sh - cap) * asp)), x = r.X + (r.Width - w) / 2;
		side(RectF(x, r.Y, w, sh), 0);
		mid(RectF(x, r.Y + sh + g, w, 44), true);
		side(RectF(x, r.Y + sh + 44 + 2 * g, w, sh), 2);
	}
}
// Na cena só com a webcam, o enquadramento mexe nela; nas outras, na tela. No modo dividido em pé, na parte debaixo do mouse.
static int frPart;
static int frK; // no modo Completo, em qual das duas versões os botões mexem: a última tocada
static int FrK() { return cfg.view == 2 ? frK : cfg.view == 1; }
static bool FrSplit(int k) { return k == 1 && SplitOn(); }
static bool FrCam() { return cfg.scene == 1; }
static int &FrZ(int k) { return FrSplit(k) ? cfg.spZ[frPart] : FrCam() ? cfg.wcZ[k] : cfg.frZ[k]; }
static float &FrX(int k) { return FrSplit(k) ? cfg.spX[frPart] : FrCam() ? cfg.wcX[k] : cfg.frX[k]; }
static float &FrY(int k) { return FrSplit(k) ? cfg.spY[frPart] : FrCam() ? cfg.wcY[k] : cfg.frY[k]; }
// Em qual parte está este ponto (0 a 1 na altura)? 0 é a webcam, 1 é a tela.
static int SplitPart(float y) { float c = cfg.vCut / 100.f; return StandNow() == 1 ? y > c : y < 1 - c; }
static void LockFlip(int e, int k);
static bool FrFixed(int k) { return ElFixed(FrCam() || (FrSplit(k) && !frPart) ? 0 : E_SHOT, k); }
static const wchar_t *FrText() { return FrK() == 1 && SplitOn() ? L"Arraste a webcam ou a tela" : FrCam() ? L"Arraste a webcam" : L"Arraste a tela"; }
static void FrameEnd() { if (framing) { framing = false; SaveCfg(); Say(L"Enquadramento guardado."); } }
static void FrameReset()
{
	for (int k = 0; k < 2; k++) if (k == FrK()) {
		if (FrSplit(k)) for (int p = 0; p < 2; p++) { cfg.spZ[p] = 100; cfg.spX[p] = cfg.spY[p] = 0; }
		else { FrZ(k) = 100; FrX(k) = FrY(k) = 0; }
	}
	ApplyScene();
	Redraw();
}
static void FrameZoom(int k, float f)
{
	if (FrFixed(k)) { Say(L"Trancado no lugar.", true); return; }
	const int low = FrSplit(k) ? 100 : 25;
	int z = min(500, max(low, (int)lroundf(FrZ(k) * f)));
	if (z == FrZ(k)) z += f > 1 ? 1 : -1;
	z = min(500, max(low, z));
	float q = z / (float)FrZ(k);
	FrZ(k) = z;
	FrX(k) = min(3.f, max(-3.f, FrX(k) * q));
	FrY(k) = min(3.f, max(-3.f, FrY(k) * q));
	ApplyScene();
	Redraw();
}
static void Go(int i);
static void FrameStart()
{
	if (page != PG_STUDIO) Go(PG_STUDIO);
	if (SceneLocked()) { Say(L"Trancado no lugar.", true); return; }
	framing = true;
	if (!FrCam()) cfg.screenOn = true;
	ApplyScene();
	Say(FrCam() || (FrK() == 1 && SplitOn()) ? FrText() : L"Arraste a tela na prévia. A roda do mouse aproxima e afasta.");
}
static void StandSet(int i)
{
	if (NvShut()) return;
	if (!i && cfg.baseOff & SOLTA) return; // já é solta nesta cena
	cfg.baseOff &= ~SOLTA;
	cfg.vMode = i;
	if (i && !paused) { cfg.camOn = cfg.screenOn = true; if (cfg.scene) cfg.scene = 0; }
	ApplyScene();
	SaveCfg();
	Say(i ? L"Arraste a linha do meio para dividir do seu jeito." : L"Webcam solta em cima da tela.");
}
static void MenuStand();
static const wchar_t *STANDS[] = {L"Webcam solta", L"Webcam em cima", L"Webcam embaixo"};
// Como a versão em pé é montada: três desenhos do lado da prévia.
static void StandPick(RectF r)
{
	float h = min(96.f, (r.Height - 3 * 24 - 16) / 3), w = h * 9 / 16, y = r.Y;
	if (h < 40) return;
	for (int i = 0; i < 3; i++) {
		RectF q(r.X, y, w, h), hit(r.X, y, min(r.Width, 118.f), h + 20);
		std::wstring id = L"pe" + std::to_wstring(i);
		bool on = StandNow() == i;
		Fill(q, 9, M().raised);
		DWORD c = on ? A().bg : M().faint;
		if (i == 0) Fill(RectF(q.X + w * .46f, q.Y + h * .7f, w * .44f, h * .16f), 3, c);
		else {
			RectF z(q.X + 4, i == 1 ? q.Y + 4 : q.GetBottom() - 4 - h * .3f, w - 8, h * .3f);
			Fill(z, 5, c);
		}
		if (on) { RectF o = q; o.Inflate(3, 3); Stroke(o, 12, A().bg, 2); }
		else Hover(id, q, 9);
		Txt(STANDS[i], RectF(r.X, y + h + 4, r.Width, 18), 12, on ? SEMI : REG, on ? M().text : M().soft);
		Ring(id, q, 9);
		Add(id, hit, [i] { StandSet(i); });
		y += h + 32;
	}
}
// O cabeçalho tem sempre a mesma largura da prévia: as bordas ficam alinhadas.
static const int ZOOMS[] = {100, 125, 150, 200, 300, 400, 600, 800};
// fx e fy: o ponto da prévia que fica parado, de 0 a 1.
// Cada versão tem o seu zoom: aproximar a em pé não mexe na deitada.
static void ZoomSet(float z, int k, float fx = .5f, float fy = .5f)
{
	const float was = pvZ[k];
	z = min(8.f, max(1.f, z));
	const float top = 1 - 1 / z;
	pvX[k] = min(top, max(0.f, pvX[k] + fx / was - fx / z));
	pvY[k] = min(top, max(0.f, pvY[k] + fy / was - fy / z));
	pvZ[k] = z;
	Redraw();
}
static void ZoomStep(int d, int k)
{
	const int now = (int)lroundf(pvZ[k] * 100), n = sizeof ZOOMS / sizeof *ZOOMS;
	if (d > 0) { for (int v : ZOOMS) if (v > now) { ZoomSet(v / 100.f, k); return; } }
	else for (int i = n; i--;) if (ZOOMS[i] < now) { ZoomSet(ZOOMS[i] / 100.f, k); return; }
}
static void MenuZoom(int k);
// Zoom da prévia: menos, porcentagem e mais. Sem lugar, vira uma lupa com as mesmas opções. Devolve onde começou.
static bool zoomBig;
static float ZoomPill(float right, float left, float y, int k = -1)
{
	const float ph = zoomBig ? 46.f : 40.f;
	if (k < 0 && cfg.view == 2) {
		// As duas à vista: um controle para cada, com o desenho da versão.
		if (right - left >= 170) {
			const float half = zoomBig ? min((right - left) / 2, 196.f) : (right - left) / 2;
			right = ZoomPill(right, right - half, y, 1);
			return ZoomPill(right, right - half, y, 0);
		}
		if (right - left < 48) return right;
		RoundIcon(L"pvlupa", RectF(right - 40, y, 40, 40), L"\uE71E", [] { MenuZoom(-1); });
		return right - 48;
	}
	const bool two = k >= 0;
	if (k < 0) k = cfg.view == 1;
	const std::wstring t = std::to_wstring((int)lroundf(pvZ[k] * 100)) + L"%", n = std::to_wstring(k);
	const bool on = pvZ[k] > 1.001f;
	if (right - left < 48) return right;
	if (two && right - left < 166) {
		// Só a porcentagem; o clique abre as opções.
		RectF c(right - 82, y, 82, ph);
		Frost(c, 20);
		Fill(c, 20, on ? A().bg : M().raised);
		if (!on) Hover(L"pvz" + n, c, 20);
		ViewIcon(k ? 2 : 1, c.X + 11, c.Y + ph / 2, on ? A().fg : M().text);
		rawText = true;
		Txt(t, RectF(c.X + 30, c.Y, 48, ph), 13, SEMI, on ? A().fg : M().text, 1);
		rawText = false;
		Ring(L"pvz" + n, c, 20);
		Add(L"pvz" + n, c, [k] { MenuZoom(k); });
		return c.X - 6;
	}
	if (right - left < 142) {
		RoundIcon(L"pvlupa", RectF(right - 40, y, 40, 40), L"\uE71E", [k] { MenuZoom(k); });
		return right - 48;
	}
	const float more = two ? 32.f : 0.f, bs = ph - 6, base = 58 + 2 * bs + (zoomBig ? 6 : 8);
	if (two && right - left < base + more) {
		RectF c(right - 82, y, 82, ph);
		Fill(c, ph / 2, on ? A().bg : M().raised);
		ViewIcon(k ? 2 : 1, c.X + 11, c.Y + ph / 2, on ? A().fg : M().text);
		rawText = true;
		Txt(t, RectF(c.X + 30, c.Y, 48, ph), 13, SEMI, on ? A().fg : M().text, 1);
		rawText = false;
		Ring(L"pvz" + n, c, ph / 2);
		Add(L"pvz" + n, c, [k] { MenuZoom(k); });
		return c.X - 6;
	}
	RectF b(right - base - more, y, base + more, ph);
	Frost(b, 20);
	Fill(b, 20, M().raised);
	if (two) ViewIcon(k ? 2 : 1, b.X + 14, b.Y + ph / 2, M().text);
	RoundIcon(L"pvmenos" + n, RectF(b.X + 3 + more, y + 3, bs, bs), L"\uE738", [k] { ZoomStep(-1, k); });
	RoundIcon(L"pvmais" + n, RectF(b.GetRight() - bs - 3, y + 3, bs, bs), L"\uE710", [k] { ZoomStep(1, k); });
	RectF c(b.X + 6 + bs + more, y + 4, base - 2 * bs - 12, ph - 8);
	if (on) Fill(c, 16, A().bg);
	Hover(L"pvz" + n, c, 16);
	rawText = true;
	Txt(t, c, 13, SEMI, on ? A().fg : M().text, 1);
	rawText = false;
	Ring(L"pvz" + n, c, 16);
	Add(L"pvz" + n, c, [k] { MenuZoom(k); });
	return b.X - 8;
}
static void TwoSet(bool on);
// Barra da prévia: 0 zoom, 1 versões, 2 enquadrar, 3 em pé, 4 modo estúdio.
static RectF barRects[5];
static int barDown = -1;
static bool barDrag;
static float barLeft, barRight, preMid; // onde a barra está; meio da prévia
static int BarPiece(float x, float y)
{
	for (int i = 0; i < 5; i++) if (barRects[i].Width > 0 && barRects[i].Contains(x, y)) return i;
	return -1;
}
static std::vector<int> BarOn()
{
	std::vector<int> on;
	for (wchar_t c : cfg.barOrd) if (barRects[c - L'0'].Width > 0) on.push_back(c - L'0');
	return on;
}
static void BarMove(int i, int d)
{
	const std::vector<int> on = BarOn();
	const int at = (int)(std::find(on.begin(), on.end(), i) - on.begin()), to = at + d;
	if (at >= (int)on.size() || to < 0 || to >= (int)on.size()) return;
	std::wstring &o = cfg.barOrd;
	const wchar_t c = (wchar_t)(L'0' + i);
	o.erase(o.find(c), 1);
	o.insert(o.find((wchar_t)(L'0' + on[to])) + (d > 0 ? 1 : 0), 1, c);
	SaveCfg();
	Redraw();
}
static void BarOver(float x)
{
	const RectF me = barRects[barDown];
	const std::vector<int> on = BarOn();
	const int at = (int)(std::find(on.begin(), on.end(), barDown) - on.begin());
	// Passa quando já cabe do outro lado do vizinho.
	if (at + 1 < (int)on.size() && x > barRects[on[at + 1]].GetRight() - me.Width / 2) { BarMove(barDown, 1); return; }
	if (at > 0 && at < (int)on.size() && x < barRects[on[at - 1]].X + me.Width / 2) BarMove(barDown, -1);
}
static void MenuTools();
// Uma barra só: as três versões pelo nome, o zoom e os três pontinhos. Tudo o que é ajuste mora nos menus.
static void BarLean(RectF r, float y)
{
	const float H = 48, in = 4, h = H - 2 * in;
	const wchar_t *N[] = {L"Horizontal", L"Vertical", Novo() ? L"Ambos" : L"Completo"};
	const int zn = cfg.view == 2 ? 2 : 1;
	const float zw = zn == 2 ? 84.f : 64.f;
	float w[5] = {zn * zw, 0, 0, 0, 44}, all = 0, tw[3];
	bool names = true;
	for (;; names = false) {
		w[1] = 0;
		for (int i = 0; i < 3; i++) w[1] += tw[i] = names ? TextW(N[i], 14, SEMI) + 23 + 32 : 52;
		all = 22 + 2 * in + w[0] + w[1] + w[4] + 2 * 13;
		if (all <= r.Width || !names) break;
	}
	const int side = cfg.barAt % 3;
	float x = max(r.X, side == 0 ? r.X : side == 1 ? r.X + (r.Width - all) / 2 : r.GetRight() - all);
	barLeft = x;
	barRight = x + all;
	const RectF bar(x, y - 1, all, H);
	Frost(bar, H / 2);
	Fill(bar, H / 2, Contrast(M().panel | 0xFF000000, M().base | 0xFF000000) < 1.06f ? Mix(M().panel, M().raised, .55f) : M().panel);
	{
		RectF b(x + 2, y, 22, 46);
		const DWORD c = Bare(hoverId) == L"barpega" || dragId == L"barpega" ? M().text : Fade(M().faint, Near(PrevPan()));
		for (int i = 0; i < 6; i++) Fill(RectF(b.X + 9 + (i & 1) * 5.f, b.Y + 15 + (i / 2) * 6.f, 3, 3), 1.5f, c);
		Hit g{b, nullptr, nullptr, 0, L"barpega"};
		g.grab = [r](float mx, float my) { cfg.barAt = (my < preMid ? 3 : 0) + (mx < r.X + r.Width / 3 ? 0 : mx > r.X + r.Width * 2 / 3 ? 2 : 1); };
		hits.push_back(g);
	}
	x += 22 + in;
	bool first = true;
	for (wchar_t ch : cfg.barOrd) {
		const int i = ch - L'0';
		if (i != 0 && i != 1 && i != 4) continue;
		if (!first) { Fill(RectF(x + 6, y + 14, 1, 18), 0, M().faint); x += 13; }
		first = false;
		const RectF b(x, y - 1 + in, w[i], h);
		barRects[i] = b;
		if (i == 1) {
			float pos[4] = {0, tw[0], tw[0] + tw[1], tw[0] + tw[1] + tw[2]};
			const float at = Anim(L"vista~x", (float)cfg.view);
			const int a0 = min(2, max(0, (int)at)), a1 = min(2, a0 + 1);
			const float q = at - a0;
			Fill(RectF(b.X + pos[a0] + (pos[a1] - pos[a0]) * q, b.Y, tw[a0] + (tw[a1] - tw[a0]) * q, h), h / 2, SelBg());
			for (int k = 0; k < 3; k++) {
				const RectF c(b.X + pos[k], b.Y, tw[k], h);
				const std::wstring id = L"vista" + std::to_wstring(k);
				if (k != cfg.view) Hover(id, c, h / 2);
				const DWORD fg = Mix(M().soft, SelFg(), max(0.f, 1 - fabsf(at - k)));
				ViewIcon(k + 1, names ? c.X + 16 : c.X + (c.Width - 16) / 2, c.Y + h / 2, fg);
				if (names) Txt(N[k], RectF(c.X + 39, c.Y, c.Width - 44, h), 14, SEMI, fg);
				Ring(id, c, h / 2);
				Add(id, c, [k] { cfg.view = k; Redraw(); });
			}
		} else if (i == 0) {
			for (int n = 0; n < zn; n++) {
				const int k = zn == 2 ? n : cfg.view == 1;
				const RectF c(b.X + n * zw, b.Y, zw, h);
				const std::wstring id = L"pvz" + std::to_wstring(k);
				const bool on = pvZ[k] > 1.001f;
				if (on) Fill(c, h / 2, SelBg());
				Hover(id, c, h / 2);
				if (zn == 2) ViewIcon(k ? 2 : 1, c.X + 12, c.Y + h / 2, on ? SelFg() : M().soft);
				rawText = true;
				Txt(std::to_wstring((int)lroundf(pvZ[k] * 100)) + L"%", zn == 2 ? RectF(c.X + 32, c.Y, zw - 38, h) : c, 13, SEMI, on ? SelFg() : M().text, 1);
				rawText = false;
				Ring(id, c, h / 2);
				Add(id, c, [k] { MenuZoom(k); });
			}
		} else {
			if (cfg.two) Fill(b, h / 2, SelBg());
			else Hover(L"ferram", b, h / 2);
			Icon(L"\uE712", b, 17, cfg.two ? SelFg() : M().text);
			Ring(L"ferram", b, h / 2);
			Add(L"ferram", b, MenuTools);
		}
		if (barDrag && barDown == i) Stroke(b, h / 2, A().bg, 2);
		x += w[i];
	}
}
static void BarDraw(RectF r, float y, float gap)
{
	if (cfg.lean) { BarLean(r, y); return; }
	auto on = [](int i) { return cfg.lean ? i < 2 || i == 4 : i != 3 || cfg.view == 2; };
	struct T { const wchar_t *id, *icon, *t; void (*f)(); bool on; };
	const T tool[] = {{L"enqua", L"\uE7A8", L"Enquadrar", FrameStart, false}, {L"empe", L"\uE8EA", L"Versão vertical", MenuStand, false}, {L"doislados", L"\uE89F", L"Modo estúdio", [] { TwoSet(!cfg.two); }, cfg.two}, {L"ferram", L"\uE712", L"", MenuTools, cfg.two}};
	float w[5] = {cfg.view == 2 ? 372.f : 150.f, 0, 0, 0, 0}, big = 0, all = 0;
	for (const wchar_t *t : {L"Horizontal", L"Vertical", Novo() ? L"Ambos" : L"Completo"}) big = max(big, TextW(t, 14, SEMI));
	const float full = 3 * (big + 43) + 8;
	// Falta lugar: primeiro somem os nomes dos botões, depois os das versões, e por fim o zoom encolhe.
	int lv = 0;
	for (;; lv++) {
		w[1] = lv < 2 ? full : 152;
		for (int i = 0; i < 3; i++) w[2 + i] = lv < 1 && !cfg.lean ? TextW(tool[i].t, 14, SEMI) + 60 : 46;
		all = 22 - gap;
		for (int i = 0; i < 5; i++) if (on(i)) all += w[i] + gap;
		if (all <= r.Width || lv == 2) break;
	}
	if (all > r.Width) { const float z = max(48.f, w[0] - (all - r.Width)); all -= w[0] - z; w[0] = z; }
	const int side = cfg.barAt % 3;
	float x = max(r.X, side == 0 ? r.X : side == 1 ? r.X + (r.Width - all) / 2 : r.GetRight() - all);
	barLeft = x;
	{
		RectF b(x, y, 18, 46);
		const DWORD c = Bare(hoverId) == L"barpega" || dragId == L"barpega" ? M().text : Fade(M().faint, Near(PrevPan()));
		for (int i = 0; i < 6; i++) Fill(RectF(b.X + 4 + (i & 1) * 5.f, b.Y + 15 + (i / 2) * 6.f, 3, 3), 1.5f, c);
		Hit h{b, nullptr, nullptr, 0, L"barpega"};
		h.grab = [r](float mx, float my) { cfg.barAt = (my < preMid ? 3 : 0) + (mx < r.X + r.Width / 3 ? 0 : mx > r.X + r.Width * 2 / 3 ? 2 : 1); };
		hits.push_back(h);
		x += 22;
	}
	const std::wstring ord = cfg.barOrd;
	for (wchar_t c : ord) {
		const int i = c - L'0';
		if (!on(i)) continue;
		const RectF b(x, y, w[i], 46);
		x += w[i] + gap;
		barRects[i] = b;
		if (i == 0) { zoomBig = true; ZoomPill(b.GetRight(), b.X, y); zoomBig = false; }
		else if (i == 1) {
			Frost(b, 23);
			segIn = 0;
			if (lv < 2) Seg(L"vista", b, {L"\1Horizontal", L"\2Vertical", L"\3Completo"}, cfg.view, [](int i) { cfg.view = i; Redraw(); });
			else Seg(L"vista", b, {L"\1", L"\2", L"\3"}, cfg.view, [](int i) { cfg.view = i; Redraw(); });
			segIn = 4;
		} else {
			const T &q = tool[cfg.lean ? 3 : i - 2];
			const bool name = lv < 1 && !cfg.lean;
			Frost(b, 23);
			Fill(b, 23, q.on ? SelBg() : M().raised);
			if (!q.on) Hover(q.id, b, 23);
			Icon(q.icon, name ? RectF(b.X + 16, b.Y, 20, 46) : b, 17, q.on ? SelFg() : M().text);
			if (name) Txt(q.t, RectF(b.X + 43, b.Y, b.Width - 48, 46), 14, SEMI, q.on ? SelFg() : M().text);
			Ring(q.id, b, 23);
			Add(q.id, b, q.f);
		}
		if (barDrag && barDown == i) Stroke(b, 23, A().bg, 2);
	}
	barRight = x - gap;
}
// Enquadrando: os controles ficam embaixo da imagem, no mesmo lugar da barra de sempre.
static void FrameBar(RectF r, float y)
{
	struct B { const wchar_t *id, *t; float w; int kind; std::function<void()> fn; };
	std::vector<B> v = {{L"fmenos", nullptr, 46, 0, [] { FrameZoom(FrK(), 1 / 1.1f); }}, {L"fmais", nullptr, 46, 0, [] { FrameZoom(FrK(), 1.1f); }}};
	auto put = [&](const wchar_t *id, const wchar_t *t, int kind, std::function<void()> fn) { v.push_back({id, t, TextW(t, 15, SEMI) + 44, kind, fn}); };
	if (cfg.view == 2 && r.Width > 760) {
		put(L"fver0", L"Horizontal", 2 + (frK == 0), [] { frK = 0; Redraw(); });
		put(L"fver1", L"Vertical", 2 + (frK == 1), [] { frK = 1; Redraw(); });
		std::rotate(v.begin(), v.end() - 2, v.end());
	}
	if (!FrCam() && FrK() == 0) put(L"fcheia", cfg.fillScreen ? L"Inteira" : L"Preencher", 0, [] { cfg.fillScreen = !cfg.fillScreen; FrameReset(); });
	v.push_back({L"ftranca", nullptr, 46, 0, [] { LockFlip(FrCam() || (FrSplit(FrK()) && !frPart) ? 0 : E_SHOT, FrK()); SaveCfg(); Redraw(); }});
	put(L"fnormal", L"Normal", 0, [] { FrameReset(); });
	put(L"fpronto", L"Pronto", 1, FrameEnd);
	float all = -8;
	for (auto &b : v) all += b.w + 8;
	const int side = cfg.barAt % 3;
	float x = max(r.X, side == 0 ? r.X : side == 1 ? r.X + (r.Width - all) / 2 : r.GetRight() - all);
	for (auto &b : v) {
		RectF q(x, y, b.w, 46);
		if (b.t) Button(b.id, q, b.t, b.kind == 3 || b.kind == 1, b.fn);
		else if (b.id[1] == L't') RoundIcon(b.id, q, FrFixed(FrK()) ? L"\uE72E" : L"\uE785", b.fn, FrFixed(FrK()));
		else RoundIcon(b.id, q, b.id[2] == L'a' ? L"\uE710" : L"\uE738", b.fn);
		x += b.w + 8;
	}
}
static bool tallOn, freeOn; // monitor em pé; modo livre
static RectF preGrab; // onde pegar a prévia para mudar de lugar
static void PreviewBox(RectF r)
{
	const InPan here(PrevPan());
	const bool pick = (freeOn && !cfg.freeLock) || (tallOn && !freeOn && page == PG_STUDIO && !fxOn);
	const float hp = pick ? 22.f : 0.f;
	preGrab = RectF();
	const RectF r0 = r;
	float pw = cfg.two ? r.Width : min(r.Width, (r.Height - 52) * (cfg.view == 2 ? 16 / 9.f + 9 / 16.f : 16 / 9.f));
	if (pw < 490) pw = min(r.Width, 490.f);
	r.X += (r.Width - pw) / 2;
	r.Width = pw;
	if (framing && r.Height < 330) {
		// Enquadrar a tela: arrasta na prévia, a roda do mouse aproxima.
		float x = r.GetRight();
		auto bt = [&](const wchar_t *id, const wchar_t *t, float w, int kind, std::function<void()> fn) { x -= w; Button(id, RectF(x, r.Y, w, 40), t, kind, fn); x -= 6; };
		bt(L"fpronto", L"Pronto", 84, 1, FrameEnd);
		bt(L"fnormal", L"Normal", 82, 0, [] { FrameReset(); });
		if (!FrCam() && !(cfg.view == 1 && SplitOn())) bt(L"fcheia", cfg.fillScreen ? L"Inteira" : L"Preencher", 98, 0, [] { cfg.fillScreen = !cfg.fillScreen; FrameReset(); });
		x -= 40; RoundIcon(L"fmais", RectF(x, r.Y, 40, 40), L"\uE710", [] { FrameZoom(FrK(), 1.1f); }); x -= 6;
		x -= 40; RoundIcon(L"fmenos", RectF(x, r.Y, 40, 40), L"\uE738", [] { FrameZoom(FrK(), 1 / 1.1f); });
		Txt(!FrCam() && !(cfg.view == 1 && SplitOn()) && x - r.X > 250 ? L"Arraste a tela. A roda aproxima." : FrText(), RectF(r.X + 4, r.Y, x - r.X - 8, 40), 14, SEMI, M().text);
		PreviewArea(RectF(r.X, r.Y + 52, r.Width, r.Height - 52));
		return;
	}
	// Com altura, os controles ficam grandes numa barra só, no canto que a pessoa escolher.
	if (r.Height >= 330) {
		const bool up = cfg.barAt > 2;
		const float low0 = !up && Lean() ? 8.f : 0.f; // o nome fica na linha dos nomes dos lados
		// Na tela simples a imagem começa no topo: o nome "Prévia" sai e ela ganha a altura.
		const bool bare = !up && Lean() && !pick && !framing && page == PG_STUDIO;
		RectF area(r.X, r.Y + (bare ? 0 : up ? 58 : 42 + low0), r.Width, r.Height - (bare ? 58 : up ? 58 : 100 + low0));
		preMid = area.Y + area.Height / 2;
		PreviewArea(area);
		if (cfg.view == 1 && !cfg.two && !framing && preRect[1].X - r.X >= 84) StandPick(RectF(preRect[1].GetRight() + 16, area.Y, r.GetRight() - preRect[1].GetRight() - 16, area.Height));
		float low = area.Y;
		for (int i = 0; i < 4; i++) if (preVisible[i]) low = max(low, preRect[i].GetBottom());
		const float by = up ? r.Y : min(low + 12, r.GetBottom() - 46);
		if (framing) {
			FrameBar(r0, by);
			const std::wstring s = !FrCam() && !(FrK() == 1 && SplitOn()) ? L"Arraste a tela. A roda aproxima." : FrText();
			Txt(s, RectF(r0.X + 8, up ? low + 10 : r.Y + 4, r0.Width - 16, 30), 15, SEMI, M().text);
			return;
		}
		BarDraw(r0, by, 8);
		if (bare) return;
		const float need = (liveSince ? 240.f : 90.f) + hp, ty = r.Y + (up ? 4.f : low0);
		// Com a barra em cima, o nome vai para o lado que sobrou; sem lugar, ele sai.
		float left = r.X;
		if (!up && Lean()) for (int i = 3; i >= 0; i--) if (preVisible[i] && preRect[i].X >= r.X && preRect[i].X + need < r.GetRight()) left = max(r0.X, preRect[i].X - 4 - hp);
		const float tx = !up ? left : barLeft - r0.X > need ? r0.X : r0.GetRight() - barRight > need ? r0.GetRight() - need : -1;
		if (tx >= 0) {
			if (pick) preGrab = RectF(tx - 8, ty - 8, 30, 46);
			Title(L"Prévia", tx + 4 + hp, ty + 3, 90);
			if (liveSince) {
				RectF b(tx + 94 + hp, ty + 5, 142, 26);
				Fill(b, 99, M().live);
				Txt((liveTest ? L"TESTE  " : L"AO VIVO  ") + Clock(liveSince), b, 12, SEMI, 0xFFFFFFFF, 1);
			}
		}
		return;
	}
	float vw = r.Width >= 850 ? 372.f : 302.f;
	if (r.Width >= vw + 158) {
		if (!cfg.two || r.Width >= vw + 260) if (r.Width >= vw + 206) { if (pick) preGrab = RectF(r.X - 8, r.Y - 6, 30, 46); Title(L"Prévia", r.X + 4 + hp, r.Y + 5, 90); }
		if (liveSince && r.Width >= vw + 308) {
			RectF b(r.X + 94 + hp, r.Y + 7, 142, 26);
			Fill(b, 99, M().live);
			Txt((liveTest ? L"TESTE  " : L"AO VIVO  ") + Clock(liveSince), b, 12, SEMI, 0xFFFFFFFF, 1);
		}
	}
	RectF v(r.GetRight() - vw, r.Y, vw, 40);
	if (r.Width >= vw + 48) RoundIcon(L"enqua", RectF(v.X - 48, r.Y, 40, 40), L"\uE7A8", FrameStart);
	// No Completo não sobra lugar para os três desenhos da versão em pé: um botão abre as mesmas opções.
	if (cfg.view == 2 && r.Width >= vw + 206) RoundIcon(L"empe", RectF(v.X - 96, r.Y, 40, 40), L"\uE8EA", MenuStand);
	const float two = r.Width >= vw + 48 + (cfg.view == 2 ? 158 : 48) + 48 ? 48.f : 0.f;
	if (two) {
		RectF b(v.X - (cfg.view == 2 ? 144 : 96), r.Y, 40, 40);
		RoundIcon(L"doislados", b, L"\uE89F", [] { TwoSet(!cfg.two); });
		if (cfg.two) { Fill(b, 20, A().bg); Icon(L"\uE89F", b, 16, A().fg); }
	}
	Frost(v, 20);
	Seg(L"vista", v, {L"\1Horizontal", L"\2Vertical", L"\3Completo"}, cfg.view, [](int i) { cfg.view = i; Redraw(); });
	{
		float right = v.X - (r.Width >= vw + 48 ? 56 : 8), left = r.X;
		if (cfg.view == 2 && r.Width >= vw + 206) right -= 48;
		right -= two;
		if (r.Width >= vw + 158) left += 94;
		if (liveSince && r.Width >= vw + 308) left += 150;
		ZoomPill(right, left, r.Y);
	}
	RectF area(r.X, r.Y + 52, r.Width, r.Height - 52);
	PreviewArea(area);
	if (cfg.view == 1 && !cfg.two && preRect[1].X - r.X >= 84) StandPick(RectF(preRect[1].GetRight() + 16, area.Y, r.GetRight() - preRect[1].GetRight() - 16, area.Height));
}
static int confTab;
static int srcOpen; // 1 tela aberta, 2 webcam aberta
// A ordem em que os formatos aparecem; o número guardado de cada um não muda.
static const struct { int id; const wchar_t *name; } SHAPES[] = {{SHAPE_ROUND, L"Redonda"}, {SHAPE_SOFT, L"Arredondada"}, {SHAPE_SQUARE, L"Quadrada"}, {SHAPE_RECT, L"Retangular"},
	{SHAPE_TALL, L"Retrato"}, {SHAPE_CUTS, L"Recortada"}, {SHAPE_PLAY, L"Play"}, {SHAPE_TV, L"TV"}, {SHAPE_HEX, L"Hexágono"}};
static int camTab; // 0 formato, 1 filtros, 2 câmera, 3 fundo, 4 cantos (dentro do formato)
static void FxOpen(int t);
std::wstring TrOut(const std::wstring &s) { return Tr(s); }
static const int NOGRIP = -99;
static int gripAt = NOGRIP; // peça que pode ser arrastada na lista
static void GrabMark(int e, RectF r, const std::wstring &id);
static void GripPut(RectF r);
static void MenuLock(int e);
// Vista uma versão só, o cadeado é dela; no Completo, ele pergunta em qual.
static bool LockSeen(int e) { return cfg.view == 2 ? ElLock(e) != 0 : (ElLock(e) >> (cfg.view == 1) & 1) != 0; }
static void LockFlip(int e, int k)
{
	if (NvShut()) return;
	int &l = ElLock(e);
	l ^= 1 << k;
	Say(l >> k & 1 ? L"Trancado no lugar." : L"Solto para mover.");
}
static void LockClick(int e)
{
	if (cfg.view == 2) { MenuLock(e); return; }
	LockFlip(e, cfg.view == 1);
	SaveCfg();
	Redraw();
}
static int lockAt = -1; // peça que ganha o cadeado na lista
static int preEl = -1; // a peça embaixo do mouse na prévia
static int rowEl = -1; // a peça da linha embaixo do mouse na lista
static void Eye(const std::wstring &id, RectF r, const wchar_t *icon, const std::wstring &t, bool on, std::function<void()> fn, std::function<void()> open = nullptr, const std::wstring &sub = L"")
{
	RowBg(r, 12);
	Glow(id, r, 12, on);
	const std::wstring over = Bare(hoverId);
	hovNow.push_back(id + L"a");
	if (gripAt >= 0 && gripAt != NOGRIP && on && (over == id || over == id + L"a" || over == id + L"k")) rowEl = gripAt;
	HoverOn(id, over == id || over == id + L"a" || over == id + L"k" || (gripAt < 0 && gripAt != NOGRIP && over == L"gdes" + std::to_wstring(-gripAt)) || (gripAt >= 0 && gripAt != NOGRIP && gripAt == preEl), r, 12);
	float v = Anim(id + L"~e", on ? 1.f : 0.f);
	DWORD c = Mix(M().soft, M().text, v);
	const float in = gripAt != NOGRIP && !cfg.legado ? 14.f : 0.f; // os seis pontos têm o lugar deles, dentro da linha: fora dela, quem anda é o painel inteiro
	Icon(icon, RectF(r.X + (in > 0 ? 26 : Lean() ? 7 : gripAt != NOGRIP ? 15 : 10), r.Y, 20, r.Height), 15, c);
	const RectF all = r;
	if (gripAt != NOGRIP && !Locked()) {
		const DWORD d = over == id + L"a" ? M().text : Fade(M().faint, Near(curPan));
		GripPut(RectF(r.X + (in > 0 ? 4 : Lean() ? -10 : -1), r.Y, 20, r.Height));
		for (int i = 0; i < 6; i++) Fill(RectF(r.X + (in > 0 ? 10 : Lean() ? -5 : 5) + (i & 1) * 4.5f, r.Y + r.Height / 2 - 7 + (i / 2) * 5.f, 2.6f, 2.6f), 1.3f, d);
	}
	// Qual aparelho está em uso: ao lado quando cabe inteiro, embaixo quando não cabe.
	float tw = min(TextW(t, 14, SEMI), r.Width - in - (lockAt >= 0 ? 134 : 104)), room = r.Width - in - 44 - 68 - tw - (lockAt >= 0 ? 30 : 0);
	bool two = !sub.empty() && TextW(sub, 12, REG) > room;
	float ty = two ? r.Y - 7 : r.Y;
	Txt(t, RectF(r.X + in + 40, ty, r.Width - in - (open ? 104 : 80) - (lockAt >= 0 ? 30 : 0), r.Height), 14, SEMI, c);
	if (two) Txt(sub, RectF(r.X + in + 40, r.Y + 20, r.Width - in - 88 - (lockAt >= 0 ? 30 : 0), 15), 11, REG, M().soft);
	else if (!sub.empty()) Txt(sub, RectF(r.X + in + 68 + tw, r.Y, room, r.Height), 12, REG, M().soft);
	if (open) {
		// A setinha gira quando a lista está aberta.
		float q = Anim(id + L"~s", (id == L"fTela" && srcOpen == 1) || (id == L"fCam" && srcOpen == 2) || (gripAt < 0 && gripAt != NOGRIP && !(cfg.grpShut >> -gripAt & 1)) ? 1.f : 0.f, 320), cx = r.X + in + 54 + tw, cy = ty + r.Height / 2, dd = 2.2f - 4.4f * q;
		Pen pn(Color(M().soft), 1.6f);
		PointF pt[] = {{cx - 4, cy - dd}, {cx, cy + dd}, {cx + 4, cy - dd}};
		G->DrawLines(&pn, pt, 3);
		Ring(id + L"a", r, 12);
		Add(id + L"a", r, open);
		if (gripAt < 0 && gripAt != NOGRIP) {
			// Pastinha: o elo cortado desfaz o grupo.
			const int g = -gripAt;
			const std::wstring gid = L"gdes" + std::to_wstring(g);
			RectF q(r.GetRight() - 72, r.Y + 3, 30, r.Height - 6);
			const DWORD d = Bare(hoverId) == gid ? M().text : M().soft;
			Hover(gid, q, 10);
			Icon(L"\uE71B", q, 13, d);
			Pen cut(Color(d), 1.5f);
			G->DrawLine(&cut, q.X + 9, q.Y + 9, q.GetRight() - 9, q.GetBottom() - 9);
			Ring(gid, q, 10);
			Add(gid, q, [g] { GrpUndo(g); SaveCfg(); Say(L"Grupo desfeito."); Redraw(); });
		}
		if (lockAt >= 0) {
			int e = lockAt;
			bool shut = LockSeen(e);
			RectF q(r.GetRight() - 72, r.Y + 3, 30, r.Height - 6);
			Hover(id + L"k", q, 10);
			Icon(shut ? L"\uE72E" : L"\uE785", q, 13, shut ? A().bg : M().faint);
			Ring(id + L"k", q, 10);
			Add(id + L"k", q, [e] { LockClick(e); });
		}
		r = RectF(r.GetRight() - 44, r.Y, 44, r.Height);
	}
	Icon(on ? L"\uE7B3" : L"\uED1A", RectF(r.GetRight() - (Lean() ? 28 : 34), r.Y, 24, r.Height), 15, c);
	Ring(id, r, 12);
	Add(id, r, fn);
	if (gripAt != NOGRIP) GrabMark(gripAt, all, id + L"a");
}
static void SoundTall(RectF r, int e)
{
	sndSpots.push_back({r, e});
	bool *p = SndOn(e);
	float *q = SndVol(e);
	if (!p || !q) return;
	bool on = *p;
	std::wstring id = SndId(e);
	Fill(r, 16, M().block);
	SndTitle(RectF(r.X + 6, r.Y + 8, r.Width - 12, 18), e, 1);
	Txt(SndText(e), RectF(r.X, r.Y + 26, r.Width, 16), 12, REG, M().soft, 1);
	float cx = r.X + r.Width / 2, y = r.Y + 50, h = r.Height - 50 - 48;
	Fader(id + L"v", RectF(cx - 32, y, 36, h), *q, [e](float v) { SndSet(e, v); });
	Meter(RectF(cx + 12, y, 8, h), SndDb(e), on);
	RoundIcon(id + L"m", RectF(cx - (cfg.lean ? 16 : 36), r.GetBottom() - 39, 32, 32), SndIcon(e, on), [e] { SndMute(e); }, !on);
	if (!cfg.lean) RoundIcon(id + L"h", RectF(cx + 4, r.GetBottom() - 39, 32, 32), L"\uE7B3", [e] { SndHide(e); });
}
static int sndOff, sndMax;
static RectF sndArea;
static void MenuAddSound();
// Os sons lado a lado ou empilhados. O que não couber rola com a roda do mouse.
// A largura natural do som de pé: um cartão por som e o de abaixar quando fala.
static float SndCount() { return Anim(L"som~quantos", (float)Snds().size(), 320); } // cresce e encolhe suave quando um som entra ou sai
static bool SndGone();
static float SndSegW() { return TextW(Tr(L"Vertical"), 13, SEMI) + TextW(Tr(L"Horizontal"), 13, SEMI) + 84; }
// O alto do painel com tudo: nome, abaixar quando falo, em pé ou deitado, adicionar e recolher.
static float SndHead() { return 20 + TextW(L"Som", 20, SEMI) + 14 + 66 + SndSegW() + 12 + 32 + (SndGone() ? 40 : 0) + 12 + 40; }
static const float LISTW = 460; // largura da lista compacta de plataformas embaixo da prévia
static bool platRoom; // há lugar para a lista larga, então a escolha aparece no painel
static float SndNat() { return max(SndHead(), 24 + min(10.f, SndCount()) * 96.f - 8); }
static float sndW = 340; // largura em que o painel foi desenhado
// cfg.dock[9] guarda quantos sons havia quando a pessoa acertou o tamanho na mão (altura * 100 + largura).
// Com mais sons que isso, o painel cresce o que falta; tirando, volta para o tamanho dela.
static int SndBase(bool tall) { const int n = tall ? cfg.dock[9] / 100 : cfg.dock[9] % 100; return n ? n : 2; }
// A pessoa já puxou a divisa do som? Então vale a largura dela, mesmo sobrando espaço em volta dos sons.
static bool SndFree() { return cfg.dock[9] % 100 != 0; }
static void SndBaseSet(bool tall)
{
	const int n = min(99, max(1, (int)Snds().size())), w = cfg.dock[9] % 100, h = cfg.dock[9] / 100;
	cfg.dock[9] = tall ? n * 100 + w : h * 100 + n;
}
// Largura para ver todos os sons de pé, partindo da que a pessoa escolheu.
static float SndWide(float w, float k)
{
	const float more = SndCount() - SndBase(false), head = SndHead() * k;
	if (!SndFree() && w < head && w > head - 60 * k) w = head; // por pouco os botões de cima não cabem inteiros: completa o que falta
	return !cfg.soundUp || more <= 0 ? w : max(w, min(w + more * 96 * k, SndNat() * k));
}
// Deitado: um embaixo do outro; com mais de dois, duas colunas assim que couberem.
static int SndCols(float in, int n) { return in > 676 || (n > 2 && in >= 520) ? 2 : 1; }
// O painel nunca fica mais largo que os sons que tem dentro: a sobra vai para o vizinho.
static float SndCap(float k, float room) { return (cfg.soundUp ? SndNat() : Anim(L"som~teto", Snds().size() > 2 && room >= 544 * k ? 620.f : max(360.f, SndHead()), 320)) * k; }
// Altura para ver todos os sons sem rolar. De pé, só quando nem a largura inteira dá conta.
static float SndHigh()
{
	static float to = 152;
	const int n = (int)Snds().size();
	auto now = [&] { const float v = Anim(L"som~alto", to, 320); return v > 153 ? v : 0.f; };
	if (fabsf(SndCount() - n) > .01f) return now(); // a largura ainda está mudando: a altura espera por ela
	if (n < 2) { to = 152; return now(); }
	const int cols = cfg.soundUp ? max(1, (int)((sndW - 24 + 8.5f) / 82)) : SndCols(sndW - 24, n), rows = min(cfg.soundUp ? 2 : 5, (n + cols - 1) / cols);
	to = rows < 2 ? 152.f : 66.f + (cfg.soundUp ? rows * 164 - 8 : rows * 82 - 8);
	return now();
}
static void SoundList(RectF in, bool up)
{
	auto v = Snds();
	int n = (int)v.size();
	sndArea = in;
	if (!n) { sndMax = 0; Txt(L"Nenhum som aqui. Use o + para mostrar ou adicionar.", RectF(in.X + 8, in.Y + 8, in.Width - 16, 60), 13, REG, M().soft, 0, true); return; }
	int cols = up ? min(n, max(1, (int)((in.Width + 8.5f) / 82))) : SndCols(in.Width, n);
	int rows = max(1, min((int)((in.Height + 8) / (up ? 160 : 82)), (n + cols - 1) / cols));
	int fit = cols * rows;
	sndMax = max(0, n - fit);
	sndOff = min(sndOff, sndMax);
	if (sndMax) in.Height -= 8;
	float w = (in.Width - 8 * (cols - 1)) / cols, h = up ? (in.Height - 8 * (rows - 1)) / rows : min(86.f, (in.Height - 8 * (rows - 1)) / rows);
	const float top = tallOn ? up ? 168.f : 1e9f : up ? 136.f : 340.f;
	if (w > top) { const float all = cols * (top + 8) - 8; in.X += (in.Width - all) / 2; in.Width = all; w = top; } // sobrando lugar, só o painel estica: os cartões ficam no meio
	for (int i = 0; i < fit && i + sndOff < n; i++) {
		RectF r(in.X + (i % cols) * (w + 8), in.Y + (i / cols) * (h + 8), w, h);
		if (up) SoundTall(r, v[i + sndOff]); else SoundStrip(r, v[i + sndOff]);
	}
	if (sndMax) Roll(L"som", RectF(in.X, in.GetBottom() + 4, in.Width, 4), sndOff / (float)sndMax, fit / (float)n, [](float f) { sndOff = (int)(f * sndMax + .5f); });
}
static std::wstring Kbps(int k)
{
	std::wstring t = std::to_wstring(k);
	if (t.size() > 3) t.insert(t.size() - 3, L".");
	return t + L" kbps";
}
static void QualitySeg(const std::wstring &id, RectF r, bool jump)
{
	auto pick = [jump](int i) {
		cfg.quality = i;
		if (i == 3 && jump) { Go(PG_LIVE); Say(L"Escolha a resolução e o bitrate do seu jeito."); }
		else Redraw();
	};
	const wchar_t *N[] = {L"Leve", L"Equilibrado", L"Máximo", L"Personalizado"};
	if (r.Width > 300) { Seg(id, r, {N[0], N[1], N[2], N[3]}, cfg.quality, pick, !Busy() && !cfg.ultra); return; }
	// Painel estreito: dois em cima, dois embaixo, com o nome inteiro.
	float w = (r.Width - 6) / 2;
	for (int i = 0; i < 4; i++) {
		RectF c(r.X + (i % 2) * (w + 6), r.Y + (i / 2) * (r.Height + 2), w, r.Height - 4);
		std::wstring cid = id + std::to_wstring(i);
		bool on = cfg.quality == i;
		Fill(c, 99, on ? A().bg : M().block);
		if (!on && !Busy()) Hover(cid, c, 99);
		Txt(N[i], c, 13, SEMI, on ? A().fg : Busy() ? M().faint : M().text, 1);
		if (Busy()) continue;
		Ring(cid, c, c.Height / 2);
		Add(cid, c, [pick, i] { pick(i); });
	}
}
static const wchar_t *nm[] = {L"Tela e webcam", L"Só webcam", L"Só tela", L"Intervalo"},
		      *sb[] = {L"Os dois juntos", L"Webcam grande", L"Sem webcam", L"Volto já"},
		      *ic[] = {L"", L"\uE77B", L"\uE7F4", L"\uE769"};
static int lookVer; // muda quando a lista de filtros salvos muda
static void NameStart(int i, const std::wstring &now);
static MyScene SceneNow()
{
	std::wostringstream o;
	o << cfg.scene << L' ' << cfg.camOn << L' ' << cfg.screenOn << L' ' << cfg.showClock << L' ' << cfg.showTitle << L' ' << cfg.showChat << L' ' << cfg.shape << L' ' << cfg.fillScreen << L' ' << cfg.view;
	auto n = [&](float f) { o << L' ' << (int)lroundf(f * 1000); };
	for (int k = 0; k < 2; k++) {
		for (float f : {cfg.camX[k], cfg.camY[k], cfg.camS[k], cfg.frZ[k] / 100.f, cfg.frX[k], cfg.frY[k]}) n(f);
		for (int e = 0; e < 3; e++) for (float f : {cfg.elX[e][k], cfg.elY[e][k], cfg.elS[e][k]}) n(f);
	}
	for (auto &t : cfg.items) if (!ItSound(t.type) && t.on) o << L' ' << t.id;
	// Depois do #, tudo o que é desta cena, mesmo escondido, com lugar, tamanho e corte.
	o << L" #";
	auto put = [&](int id, const float *x, const float *y, const float *s, const float (*c)[4]) {
		o << L' ' << id;
		for (int k = 0; k < 2; k++) { n(x[k]); n(y[k]); n(s[k]); for (int i = 0; i < 4; i++) n(c[k][i]); }
	};
	put(0, cfg.camX, cfg.camY, cfg.camS, cfg.camCut);
	for (auto &t : cfg.items) if (!ItSound(t.type) && (t.on || !t.out)) put(t.id, t.x, t.y, t.s, t.cut);
	MyScene m{L"", cfg.monId, cfg.winId, o.str()};
	m.lay = LayNow();
	return m;
}
// Só lê a cena para cfg. Devolve se a tela escolhida é outra.
static bool SceneRead(const MyScene &m)
{
	std::wistringstream in(m.look);
	int v[9];
	for (int &q : v) if (!(in >> q)) return false;
	cfg.scene = min(2, max(0, v[0])); cfg.camOn = v[1]; cfg.screenOn = v[2]; cfg.showClock = v[3]; cfg.showTitle = v[4]; cfg.showChat = v[5];
	cfg.shape = min((int)SHAPE_COUNT - 1, max(0, v[6])); cfg.fillScreen = v[7]; // v[8] era o formato da prévia: trocar de cena não mexe nele
	auto n = [&](float &f) { int q; if (in >> q) f = q / 1000.f; };
	for (int k = 0; k < 2; k++) {
		float z = 1;
		n(cfg.camX[k]); n(cfg.camY[k]); n(cfg.camS[k]); n(z); n(cfg.frX[k]); n(cfg.frY[k]);
		cfg.frZ[k] = min(500, max(25, (int)lroundf(z * 100)));
		for (int e = 0; e < 3; e++) { n(cfg.elX[e][k]); n(cfg.elY[e][k]); n(cfg.elS[e][k]); }
	}
	std::set<int> on;
	for (int q; in >> q;) on.insert(q);
	for (auto &t : cfg.items) if (!ItSound(t.type)) t.on = on.count(t.id) != 0;
	in.clear();
	std::wstring mark;
	if (in >> mark && mark == L"#") {
		for (auto &t : cfg.items) if (!ItSound(t.type)) t.out = true;
		for (int id; in >> id;) {
			float f[14] = {};
			for (float &q : f) n(q);
			if (!id) { for (int k = 0; k < 2; k++) for (int i = 0; i < 4; i++) cfg.camCut[k][i] = f[k * 7 + 3 + i]; continue; }
			if (Item *t = ItemOf(id)) {
				t->out = false;
				for (int k = 0; k < 2; k++) {
					t->x[k] = f[k * 7]; t->y[k] = f[k * 7 + 1]; t->s[k] = min(1.f, max(.02f, f[k * 7 + 2]));
					for (int i = 0; i < 4; i++) t->cut[k][i] = f[k * 7 + 3 + i];
				}
			}
		}
	} else for (auto &t : cfg.items) t.out = false;
	LayRead(m.lay);
	bool move = cfg.monId != m.mon || cfg.winId != m.win;
	cfg.monId = m.mon;
	cfg.winId = m.win;
	return move;
}
static void SceneUse(const MyScene &m) { if (SceneRead(m)) ApplyMonitor(); }
// Enquanto a cena da pessoa está no ar, o que ela mexer fica guardado nela.
static void SceneKeep()
{
	MyScene &m = cfg.inPause ? cfg.pad[3] : cfg.cur < 0 ? cfg.pad[cfg.tab] : cfg.mine[cfg.cur];
	const std::wstring n = m.name, g = m.gone;
	m = SceneNow();
	m.name = n;
	m.gone = g;
}
// O Intervalo é uma cena com as coisas dela. Ao entrar, a de baixo fica guardada; ao sair, volta como estava.
static void PausePlain()
{
	if (!cfg.inPause) return;
	SceneKeep();
	cfg.inPause = false;
	SceneRead(cfg.cur < 0 ? cfg.pad[cfg.tab] : cfg.mine[cfg.cur]);
}
static std::vector<std::wstring> LookSplit(const std::wstring &s)
{
	std::vector<std::wstring> v;
	std::wistringstream in(s);
	for (std::wstring q; in >> q;) v.push_back(q);
	return v;
}
static std::wstring LookJoin(const std::vector<std::wstring> &v)
{
	std::wstring s;
	for (auto &q : v) s += (s.empty() ? L"" : L" ") + q;
	return s;
}
static const size_t LOOK_IDS = 39; // os números fixos; daí até o # vêm as peças à mostra
// Some com tudo que não é a tela nem a webcam, numa cena que não está aberta.
static std::wstring LookBare(const std::wstring &s)
{
	auto v = LookSplit(s);
	if (v.size() < LOOK_IDS) return s;
	v[3] = v[4] = v[5] = L"0";
	auto end = std::find(v.begin(), v.end(), L"#");
	v.erase(v.begin() + LOOK_IDS, end);
	return LookJoin(v);
}
static bool LookHas(const std::wstring &s, int id)
{
	const auto v = LookSplit(s);
	const size_t at = std::find(v.begin(), v.end(), L"#") - v.begin();
	for (size_t i = at + 1; i < v.size(); i += 15) if (v[i] == std::to_wstring(id)) return true;
	return false;
}
// As cenas do app nascem prontas, cada uma do seu jeito, e daí em diante são da pessoa.
static void PadsInit()
{
	const MyScene now = SceneNow();
	const size_t at = now.look.find(L'#');
	auto full = [&](std::wstring &s) { if (!s.empty() && s.find(L'#') == std::wstring::npos) s += L" " + now.look.substr(at); };
	for (auto &m : cfg.mine) full(m.look);
	full(cfg.base.look);
	const MyScene from = cfg.cur >= 0 && !cfg.base.look.empty() ? cfg.base : now;
	for (int i = 0; i < 4; i++) {
		if (!cfg.pad[i].look.empty()) continue;
		auto v = LookSplit(from.look);
		if (v.size() < LOOK_IDS) return;
		const std::wstring n = cfg.pad[i].name;
		cfg.pad[i] = from;
		cfg.pad[i].name = n;
		const bool open = cfg.cur < 0 && i == cfg.tab;
		if (open && i != 1) continue; // a que está aberta fica como está
		cfg.pad[i].lay = LayFull(cfg.pad[i].lay); // o que foi tirado da outra não falta nesta
		if (i == 3) { v[0] = v[1] = L"0"; v[2] = L"1"; cfg.pad[3].look = LookBare(LookJoin(v)); continue; } // o Intervalo nasce só com o aviso
		v[0] = std::to_wstring(i);
		if (i == 1) v[1] = L"1"; else v[2] = L"1";
		cfg.pad[i].look = i == 1 ? LookBare(LookJoin(v)) : LookJoin(v);
		if (open) { const MyScene m = cfg.pad[i]; SceneUse(m); ApplyScene(); }
	}
}
static void PauseSync()
{
	const bool want = paused && !cfg.two;
	if (want == cfg.inPause) return;
	if (!want) { PausePlain(); return; }
	PadsInit();
	SceneKeep();
	if (cfg.pad[3].look.empty()) return;
	// Atrás do aviso rola a mesma tela da cena de baixo, do jeito que ela estava. Sem tela lá, sem tela aqui.
	const bool scr = cfg.screenOn && cfg.scene != 1, fill = cfg.fillScreen;
	int z[2]; float x[2], y[2];
	for (int k = 0; k < 2; k++) { z[k] = cfg.frZ[k]; x[k] = cfg.frX[k]; y[k] = cfg.frY[k]; }
	MyScene m = cfg.pad[3];
	m.mon = cfg.monId; m.win = cfg.winId;
	SceneRead(m);
	cfg.screenOn = scr; cfg.fillScreen = fill;
	if (cfg.scene) cfg.scene = 0;
	for (int k = 0; k < 2; k++) { cfg.frZ[k] = z[k]; cfg.frX[k] = x[k]; cfg.frY[k] = y[k]; }
	cfg.inPause = true;
}
static void PickMine(int i)
{
	if (i >= (int)cfg.mine.size()) return;
	PausePlain();
	PadsInit();
	SceneKeep();
	if (paused && !cfg.two) SetPause(false);
	SceneUse(cfg.mine[i]);
	cfg.cur = i;
	ApplyScene();
	SaveCfg();
	if (cfg.two || !Novo()) Say(cfg.two ? L"Cena na prévia. Aperte Transição para ela entrar." : L"Cena trocada.");
}
static void NewScene()
{
	if (NvShut()) return;
	if (cfg.mine.size() >= 6) { Say(L"Dá para ter até seis cenas suas. Remova uma para criar outra.", true); return; }
	PausePlain();
	PadsInit();
	SceneKeep();
	MyScene m = SceneNow();
	for (int n = (int)cfg.mine.size() + 5;; n++) { m.name = L"Cena " + std::to_wstring(n); if (std::none_of(cfg.mine.begin(), cfg.mine.end(), [&](const MyScene &q) { return q.name == m.name; })) break; }
	cfg.mine.push_back(m);
	cfg.cur = (int)cfg.mine.size() - 1;
	PauseSync();
	SaveCfg();
	Say(L"Cena criada com o que está na tela. Escreva o nome e aperte Enter.");
	NameStart(cfg.cur, m.name);
}
static MyScene airSc; // a cena que está na live, no modo estúdio
static int airCur = -1, airScene;
static void SceneTidy();
static void DropScene(int i)
{
	if (NvShut()) return;
	if (i >= (int)cfg.mine.size()) return;
	PausePlain();
	if (cfg.cur == i) { PadsInit(); SceneUse(cfg.pad[cfg.tab]); cfg.cur = -1; ApplyScene(); }
	else if (cfg.cur > i) cfg.cur--;
	if (airCur == i) airCur = -1; else if (airCur > i) airCur--;
	cfg.mine.erase(cfg.mine.begin() + i);
	NvPicsOff();
	{
		std::wstring o;
		for (wchar_t c : cfg.scOrd) if (c != L'e' + i) o += c > L'e' + i ? (wchar_t)(c - 1) : c;
		cfg.scOrd = o;
		for (auto &f : cfg.scFold) { o.clear(); for (wchar_t c : f.in) if (c != L'e' + i) o += c > L'e' + i ? (wchar_t)(c - 1) : c; f.in = o; }
		SceneTidy();
	}
	{ int low = (1 << (4 + i)) - 1; cfg.lockS = (cfg.lockS & low) | (cfg.lockS >> 1 & ~low); }
	naming = -1;
	PauseSync();
	ApplyScene();
	SaveCfg();
	Say(L"Cena removida.");
}
static void PickScene(int i)
{
	if (i >= 4) { PickMine(i - 4); return; }
	if (i >= 3) { SetPause(true, i); return; }
	PausePlain();
	PadsInit();
	SceneKeep();
	SceneUse(cfg.pad[i]);
	cfg.cur = -1;
	cfg.tab = i;
	if (paused && !cfg.two) SetPause(false);
	ApplyScene();
	SaveCfg();
	if (cfg.two || !Novo()) Say(cfg.two ? L"Cena na prévia. Aperte Transição para ela entrar." : L"Cena trocada.");
}
// ---------- modo estúdio ----------
static void AirKeep() { airSc = SceneNow(); airCur = cfg.cur; airScene = cfg.tab; }
static void TwoSet(bool on)
{
	if (on == cfg.two) return;
	if (framing) FrameEnd();
	if (on) {
		cfg.two = true;
		PauseSync();
		AirKeep();
		StudioMode(true);
	} else {
		// A live continua como está; o que ficou só na prévia fica guardado na cena.
		PadsInit();
		SceneKeep();
		if (airCur >= (int)cfg.mine.size()) airCur = -1;
		const int view = cfg.view;
		SceneUse(airSc);
		cfg.view = view;
		cfg.cur = airCur;
		cfg.tab = airScene;
		cfg.two = false;
		PauseSync();
		StudioMode(false);
	}
	SaveCfg();
	Say(on ? L"Modo estúdio ligado. Monte a cena na prévia e aperte Transição." : L"Modo estúdio desligado.");
}
static void Take()
{
	if (!cfg.two) { Say(L"Ligue o modo estúdio para usar a transição.", true); return; }
	if (paused) { hold = 0; paused = false; pauseSince = 0; }
	StudioTake();
	ApplyAudio();
	AirKeep();
	SaveCfg();
	Say(L"A prévia entrou na live.");
}
static int picker, pickOff, pickMax; // 1 escolhe a tela, 2 a webcam, 3 o que adicionar, 4 detalhes do que vai entrar
static bool platSide; // com as plataformas embaixo, os ajustes abrem na coluna da direita e a prévia não encolhe
// platCfg: plataforma aberta para configurar na tela inicial
static int srcOff, srcMax;
static bool ClosePick()
{
	if (!picker && platCfg < 0) return false;
	StartFade();
	picker = picker == 4 && addId < 0 ? 3 : 0;
	platCfg = -1;
	SetFocus(wnd);
	SaveCfg();
	Redraw();
	return true;
}
static HWND oneBar, oneTip, card[2], deckW, oneChatW;
static void DeckPage(RectF a);
static void DeckShow(bool on);
static void DeckDraw();
static void Guests(RectF a);
static void GuestAdd();
static void GuestEvent(bool on);
static void GuestWatch();
static void MenuGuests();
static void MenuGuest(int e);
static std::wstring GuestTip(const std::wstring &at);
static float GuestHigh(float w);
static const Item *GuestChat(const std::wstring &who);
static void GuestNamed(int e, std::wstring t);
static void DeckPlace();
static bool deckNear; // o Deck flutuante está em cima da barra principal
static bool deckDock; // o Deck flutuante está em cima da home: a marca mostra onde ele encaixa
static RectF deckBarR;
static float DeckStripT(float len, bool side);
static void DeckStrip(RectF f, bool side);
static void DeckHotkeys(bool on);
static void DeckNamed(int i, const std::wstring &t);
static void StudioNamed(int i, const std::wstring &t);
static void StudioPage(float x, float y, float w, float end);
static void StudioMenu(void *b);
static bool NoHide(HWND h);
// A janela, a barrinha e a miniatura aparecem ou somem juntas da live. A webcam flutuante nunca entra: a live já tem a dela.
static void CursorTick()
{
	POINT p;
	DWORD who = 0;
	bool mine = false;
	if (cfg.hideApp && GetCursorPos(&p)) {
		if (HWND h = WindowFromPoint(p)) GetWindowThreadProcessId(h, &who);
		mine = who == GetCurrentProcessId() || GetCapture();
	}
#ifdef FYW_MEDIR
	if (_wgetenv(L"FYW_MOUSE")) mine = GetTickCount64() / 1500 % 2;
#endif
	CursorLive(!mine);
}
static void SoftFlip()
{
	cfg.preSoft = !cfg.preSoft;
	SaveCfg();
	Say(cfg.preSoft ? L"As prévias saem desfocadas na live." : L"Sem desfoque: as prévias aparecem nítidas na live.");
}
static bool HideApp(bool on)
{
#ifndef _WIN32
	if (on && !SetWindowDisplayAffinity(wnd, 0x11)) { Falta(L"Esconder o Belero Stream da live"); return false; }
#endif
	cfg.showOne = !on;
	for (HWND h : {oneBar, oneTip, card[0], deckW, oneChatW}) if (h) SetWindowDisplayAffinity(h, on && !NoHide(h) ? 0x11 : 0);
	cfg.hideApp = on;
	SetWindowDisplayAffinity(wnd, on ? 0x11 : 0);
	SaveCfg();
	Say(on ? L"O Belero Stream não aparece mais na live nem na gravação." : L"O Belero Stream aparece na live de novo.");
	return true;
}
static void OpenPicker(int p)
{
	if (picker != p && NvShut()) return;
	StartFade();
	picker = picker == p ? 0 : p;
	pickOff = 0;
	if (p == 1) { devs[2] = Devices(2); devs[3] = Devices(3); }
	else if (p == 2) devs[0] = Devices(0);
	Redraw();
}
static const struct { const wchar_t *icon, *name, *sub; } KINDS[] = {
	{L"\uE774", L"Página da web", L"Alertas, metas e widgets"}, {L"\uE8B9", L"Imagem ou GIF", L"Logo, moldura, figurinha"},
	{L"\uE8B2", L"Vídeo ou música", L"Toca em repetição"}, {L"\uE8D2", L"Texto", L"Uma frase na live"},
	{L"\uE737", L"Janela ou jogo", L"Mais uma janela junto"}, {L"\uE7F4", L"Outro monitor", L"Mais uma tela junto"},
	{L"\uE714", L"Outra webcam", L"Mais uma câmera junto"},
	{L"\uE7FC", L"Captura de jogo", L"O jogo em tela cheia"}, {L"\uE8B9", L"Apresentação", L"Uma pasta de imagens"}, {L"\uE790", L"Cor", L"Um fundo de uma cor só"},
	{L"\uE8D6", L"Música", L""}, {L"\uE720", L"Outro microfone", L""}, {L"\uE767", L"Som de um app", L""}, {L"\uE7F5", L"Outra saída de som", L""}, {L"\uEA86", L"Plugin do OBS", L"Plugins"},
	{L"\uE8D6", L"Música tocando", L"Do Spotify ou do YouTube"},
	{L"\uE716", L"Seguidores", L"O número da sua Twitch"}, {L"\uE771", L"Overlay animado", L"Moldura, nome, redes e textos"}};
// A ordem em que aparecem na lista de adicionar.
static const int KORDER[] = {IT_WEB, IT_IMAGE, IT_VIDEO, IT_TEXT, IT_ART, IT_FOLLOW, IT_NOW, IT_WIN, IT_MON, IT_CAM, IT_GAME, IT_SLIDES, IT_COLOR, IT_VIS, IT_PLUG};
static std::wstring PickFile(bool folder, const wchar_t *what = nullptr, const wchar_t *ext = nullptr)
{
	std::wstring out;
	if (testing) { wchar_t t[600]; if (GetEnvironmentVariableW(L"FYW_PEGA", t, 600)) return t; } // teste: sem abrir a janela do Windows
#ifndef _WIN32
	return PxEscolhe(wnd, folder, what, ext);
#else
	IFileOpenDialog *d = nullptr;
	if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&d)))) return out;
	COMDLG_FILTERSPEC f{what, ext};
	if (folder) d->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
	else d->SetFileTypes(1, &f);
	IShellItem *i = nullptr;
	if (SUCCEEDED(d->Show(wnd)) && SUCCEEDED(d->GetResult(&i))) {
		PWSTR p = nullptr;
		if (SUCCEEDED(i->GetDisplayName(SIGDN_FILESYSPATH, &p))) out = p;
		CoTaskMemFree(p);
		i->Release();
	}
	d->Release();
	return out;
#endif
}
static std::wstring FolText();
static void FolPlace(int e);
static Item *FolItem();
static void FolFlip();
static void AddDone(const std::wstring &name, const std::wstring &data)
{
	if (NvShut()) return;
	if (addId >= 10) {
		if (Item *t = ItemOf(addId)) t->name = name;
		ItemSet(addId, data);
		Say(L"Pronto, trocado.");
	} else {
		if (addType == IT_WEB) { Say(L"Abrindo a página…"); UpdateWindow(wnd); }
		PadsInit(); // o que entra agora é só da cena aberta
		int e = ItemAdd(addType, name, data);
#ifndef _WIN32
		if (const std::wstring q = PxMotivo(); e < 0 && !q.empty()) { Say(q, true); return; }
#endif
		if (e < 0) { Say(L"Não deu para adicionar. Veja o log.txt.", true); return; }
		if (SndOnly(addType)) Say(L"Som adicionado. O volume fica no painel Som.");
		else selEl = e;
		if (addType == IT_FOLLOW) FolPlace(e);
		if (addType == IT_NOW && !MusicNow()) Say(L"Entrou na live. Aparece quando uma música tocar no Spotify ou no YouTube.");
		else if (addType == IT_NOW) Say(L"Entrou na live. O botão direito muda o jeito de mostrar a música.");
		else if (!SndOnly(addType)) Say(L"Entrou na live. Arraste na prévia e puxe um canto para mudar o tamanho.");
	}
	StartFade();
	picker = 0;
	addId = -1;
	SetFocus(wnd);
	SaveCfg();
}
static const int NAME_FOLD = 5900; // naming: daqui em diante, o nome de uma pasta
static const int NAME_LOOK = 5700, NAME_HEX = 5701; // o nome de um tema da pessoa e uma cor escrita
static void MyNamed(int i, std::wstring t);
static void ArtNamed(int i, std::wstring t);
static void NameStart(int i, const std::wstring &now)
{
	if (((i >= 0 && i < 100) || (i >= 200 && i < 204) || (i >= 1000 && i < 3000) || (i >= 5800 && i < 6000)) && NvShut()) return; // cenas, peças, sons e pastas
	naming = i;
	SetWindowTextW(edits[E_NAME], L"");
	MoveWindow(edits[E_NAME], 0, 0, Px(300), Px(22), FALSE); // com largura antes do texto, para ele não rolar
	SetWindowTextW(edits[E_NAME], now.c_str());
	ShowWindow(edits[E_NAME], SW_SHOWNA);
	SetFocus(edits[E_NAME]);
	SendMessageW(edits[E_NAME], EM_SETSEL, now.size(), 0); // cursor no começo, para o nome aparecer inteiro
	Redraw();
}
static void NameDone()
{
	std::wstring t(GetWindowTextLengthW(edits[E_NAME]) + 1, 0);
	t.resize(GetWindowTextW(edits[E_NAME], t.data(), (int)t.size()));
	while (!t.empty() && iswspace(t.back())) t.pop_back();
	int i = naming;
	if (i >= 5600 && i < 5700) { ArtNamed(i, t); return; } // um campo dos overlays
	if (i == NAME_LOOK || i == NAME_HEX) { MyNamed(i, t); return; }
	if (i > 5800 && i < NAME_FOLD) { // pasta de cenas
		naming = -1;
		SetFocus(wnd);
		for (wchar_t &c : t) if (c == L';' || c == L'|' || c < 32) c = L' ';
		if (i - 5801 < (int)cfg.scFold.size()) cfg.scFold[i - 5801].name = t.substr(0, 24);
		SaveCfg();
		Say(L"Pronto, trocado.");
		Redraw();
		return;
	}
	if (i >= NAME_FOLD && i < 6000) {
		naming = -1;
		SetFocus(wnd);
		for (wchar_t &c : t) if (c == L';' || c == L'|' || c < 32) c = L' ';
		const int g = i - NAME_FOLD;
		if (!t.empty() && g < (int)cfg.grpName.size()) cfg.grpName[g] = t.substr(0, 40);
		SaveCfg();
		Say(L"Pronto, trocado.");
		Redraw();
		return;
	}
	if (i == 6001) { SimNamed(t); return; }
	if (i == 6000) {
		cfg.me = t.substr(0, 40);
		naming = -1;
		SetFocus(wnd);
		SaveCfg();
		Say(L"Pronto, trocado.");
		return;
	}
	if (i >= 6100) {
		// Uma tela: vazio volta ao nome que o Windows dá.
		naming = -1;
		SetFocus(wnd);
		for (wchar_t &c : t) if (c == L':') c = L' '; // os dois pontos separam o nome do tamanho
		t = t.substr(0, 40);
		if (i - 6100 < (int)devs[2].size()) {
			const std::wstring id = devs[2][i - 6100].id;
			auto &v = cfg.monName;
			v.erase(std::remove_if(v.begin(), v.end(), [&](auto &m) { return m.first == id; }), v.end());
			if (!t.empty()) v.insert(v.begin(), {id, t});
			if (v.size() > 16) v.pop_back();
			SaveCfg();
			devs[2] = Devices(2);
			Say(L"Pronto, trocado.");
		}
		Redraw();
		return;
	}
	t = t.substr(0, i >= 3000 ? 500 : i >= 1000 ? 40 : 24);
	naming = -1;
	SetFocus(wnd);
	if (i >= 5000) {
		GuestNamed(i - 5000, t);
	} else if (i == 100) {
		if (t.empty()) t = L"Meu filtro " + std::to_wstring(LookNames().size() + 1);
		LookSave(t);
		lookVer++;
		Say(L"Filtro salvo em Meus filtros.");
	} else if (i >= 4000) {
		StudioNamed(i, t);
	} else if (i >= 2000) {
		DeckNamed(i, t);
	} else if (i >= 200 && i < 204) {
		cfg.pad[i - 200].name = t == Tr(nm[i - 200]) ? L"" : t;
		SaveCfg();
		Say(L"Nome da cena guardado.");
	} else if (i >= 1000 && !t.empty()) {
		if (Item *q = ItemOf(i - 1000)) q->name = t;
		SaveCfg();
		Say(L"Pronto, trocado.");
	} else if (i >= 0 && i < (int)cfg.mine.size() && !t.empty()) {
		for (auto *v : {&cfg.deck, &cfg.keys}) for (auto &k : *v) if (k.act == DK_SCENE && k.arg == L"m" + cfg.mine[i].name) k.arg = L"m" + t; // os botões do Deck e os atalhos acham a cena pelo nome
		cfg.mine[i].name = t;
		SaveCfg();
		Say(L"Nome da cena guardado.");
	} else Redraw();
}
static void AddText()
{
	std::wstring t(GetWindowTextLengthW(edits[E_ADD]) + 1, 0);
	t.resize(GetWindowTextW(edits[E_ADD], t.data(), (int)t.size()));
	while (!t.empty() && iswspace(t.back())) t.pop_back();
	while (!t.empty() && iswspace(t[0])) t.erase(0, 1);
	if (t.empty()) { Say(addType == IT_WEB ? L"Cole o endereço da página primeiro." : L"Escreva o texto primeiro.", true); return; }
	if (addType == IT_TEXT) { AddDone(t.substr(0, 40), t); return; }
	if (t.find(L"://") == std::wstring::npos) t = L"https://" + t;
	size_t a = t.find(L"://") + 3;
	std::wstring host = t.substr(a, t.find_first_of(L"/?#", a) - a);
	if (host.compare(0, 4, L"www.") == 0) host = host.substr(4);
	AddDone(host.empty() ? L"Página da web" : host, t);
}
static void FxOpen(int t);
static void ArtGo(int e);
static void AddStart(int type, int id = -1)
{
	if (NvShut()) return;
	if (type == IT_ART) { addId = -1; picker = 0; ArtGo(id); return; }
	addType = type;
	addId = id;
	Item *t = ItemOf(id);
	if (type == IT_IMAGE || type == IT_VIDEO || type == IT_MUSIC) {
		std::wstring f = type == IT_IMAGE ? PickFile(false, L"Imagens", L"*.png;*.apng;*.jpg;*.jpeg;*.jfif;*.gif;*.bmp;*.webp;*.svg;*.tga;*.psd;*.tif;*.tiff;*.ico;*.heic;*.heif;*.avif;*.jxl;*.jxr;*.dds;*.dng;*.cr2;*.cr3;*.nef;*.arw;*.orf;*.rw2") : type == IT_MUSIC ? PickFile(false, L"Músicas e efeitos", L"*.mp3;*.wav;*.ogg;*.flac;*.m4a;*.aac;*.opus;*.wma") : PickFile(false, L"Vídeos e músicas", L"*.mp4;*.m4v;*.mkv;*.mov;*.webm;*.avi;*.wmv;*.mpg;*.mpeg;*.3gp;*.ogv;*.ts;*.m2ts;*.flv;*.gif;*.mp3;*.wav;*.ogg;*.flac;*.m4a;*.aac");
		std::wstring name = f.substr(f.find_last_of(L'\\') + 1);
		if (f.empty()) addId = -1;
		else if (type == IT_IMAGE && addId < 10 && (SvgRich(f) || ImageAnim(f)) && WebReady()) {
			// Com letra ou animação dentro, o navegador do OBS desenha igualzinho.
			std::wstring u, page = dataDir + L"\\imagens";
			CreateDirectoryW(page.c_str(), nullptr);
			page += L"\\" + std::to_wstring(std::hash<std::wstring>()(f)) + L".html";
			char hex[4];
			std::string url;
			for (unsigned char c : U8(LoopFile(f, dataDir))) { if (isalnum(c) || strchr("/:.-_", c)) url += c; else if (c == '\\') url += '/'; else { sprintf(hex, "%%%02X", c); url += hex; } }
			if (FILE *h = _wfopen(page.c_str(), L"wb")) { fprintf(h, "<body style=\"margin:0;background:transparent\"><img src=\"file:///%s\" style=\"width:100vw;height:100vh;object-fit:contain\">", url.c_str()); fclose(h); }
			for (auto &c : page) if (c == L'\\') c = L'/';
			addType = IT_WEB;
			AddDone(name, L"file:///" + page + L"?v=2");
		} else if (type == IT_IMAGE && f.size() > 4 && (!_wcsicmp(f.c_str() + f.size() - 4, L".tif") || !_wcsicmp(f.c_str() + f.size() - 5, L".tiff")) && ImageFile(f, dataDir).empty()) {
			addType = IT_VIDEO; // TIFF que o Windows não lê: o leitor de vídeo abre
			AddDone(name, f);
		} else if (type == IT_IMAGE && ImageFile(f, dataDir).empty()) { addId = -1; Say(L"O Windows não conseguiu abrir essa imagem.", true); }
		else AddDone(name, f);
		return;
	}
	if (type == IT_NOW) { AddDone(L"Música tocando", L""); return; }
	if (type == IT_GAME) { AddDone(L"Jogo", L"auto"); return; }
	if (type == IT_FOLLOW) {
		if (cfg.twPass.empty()) { addId = -1; Say(L"Entre com a Twitch para mostrar os seguidores.", true); return; }
		AddDone(L"Seguidores", FolText());
		return;
	}
	if (type == IT_SLIDES) {
		std::wstring f = PickFile(true);
		if (f.empty()) addId = -1;
		else AddDone(f.substr(f.find_last_of(L'\\') + 1), f);
		return;
	}
	if (type == IT_COLOR) {
		static COLORREF mine[16];
		CHOOSECOLORW c{sizeof c, wnd, nullptr, t ? (COLORREF)_wtoi(t->data.c_str()) : RGB(20, 20, 26), mine, CC_FULLOPEN | CC_RGBINIT};
		if (ChooseColorW(&c)) AddDone(L"Cor", std::to_wstring(c.rgbResult));
		else addId = -1;
		return;
	}
	StartFade();
	picker = 4;
	pickOff = 0;
	if (type == IT_WIN) devs[3] = Devices(3);
	if (type == IT_MON) devs[2] = Devices(2);
	if (type == IT_CAM) devs[0] = Devices(0);
	if (type == IT_WEB || type == IT_TEXT) {
		SetWindowTextW(edits[E_ADD], t ? t->data.c_str() : L"");
		ShowWindow(edits[E_ADD], SW_SHOWNA);
		SetFocus(edits[E_ADD]);
	}
	Redraw();
}
static void MenuAddSound();
static void MenuAddPlug();
static bool ElList(int e);
static bool &ElFlag(int e);
static bool BaseGone(int e);
static std::wstring FolderText(int g) { return g < (int)cfg.grpName.size() && !cfg.grpName[g].empty() ? cfg.grpName[g] : L"Grupo " + std::to_wstring(g); }
// e: a peça que já entra nela; -1 nasce vazia.
static void FolderNew(int e)
{
	if (NvShut()) return;
	PadsInit();
	int g = GrpNew(Tr(L"Pasta"));
	if (!g) { Say(L"Não deu para adicionar. Veja o log.txt.", true); return; }
	if (e >= 0) g = GrpInto(e, g);
	cfg.grpShut &= ~(1 << g);
	if (page != PG_STUDIO) Go(PG_STUDIO);
	cfg.fold &= ~1;
	picker = 0;
	if (e < 0) srcOff = 0; // a vazia nasce no topo da lista
	SaveCfg();
	Say(L"Pasta criada. Escreva o nome e aperte Enter.");
	NameStart(NAME_FOLD + g, FolderText(g));
}
static void AddPanel(RectF L)
{
	RoundIcon(L"pvolta", RectF(L.X + 14, L.Y + 14, 32, 32), L"\uE72B", [] { ClosePick(); });
	Txt(picker == 3 ? L"Adicionar à cena" : KINDS[addType].name, RectF(L.X + 58, L.Y + 12, L.Width - 70, 36), 17, SEMI, M().text);
	float x = L.X + 12, w = L.Width - 24, y = L.Y + 58, end = L.GetBottom() - 54;
	if (picker == 3) {
		// Em duas colunas quando a altura é pouca, como no monitor em pé.
		std::vector<int> list(KORDER, KORDER + sizeof KORDER / sizeof *KORDER - PlugKinds().empty());
		static const wchar_t *EL[][2] = {{}, {L"\uE8D2", L"Título da live"}, {L"\uE916", L"Contador ao vivo"}, {L"\uE8BD", L"Chat na live"}, {L"\uE7F4", L"Tela"}, {L"\uE714", L"Webcam"}, {L"\uE8B7", L"Pasta"}};
		for (int e : {2, 1, 3}) if (!ElList(e)) list.insert(list.begin() + 4, -e);
		list.insert(list.begin(), -6);
		for (int e : {4, 0}) if (BaseGone(e)) list.insert(list.begin(), e ? -4 : -5);
		const int all = (int)list.size();
		int cols = (end - y) / 48 < all ? 2 : 1;
		float st = cols == 1 ? min(60.f, (end - y) / all) : min(60.f, (end - y) / ((all + 1) / 2)), rh = st - 6;
		const bool twoL = cols == 1 || w > 420; // sem largura, fica só o nome
		float cw = (w - (cols - 1) * 8) / cols;
		for (int n = 0; n < all; n++) {
			int i = list[n];
			bool snd = i == IT_VIS;
			const int e = i < 0 ? -i : 0;
			RectF r(x + (n % cols) * (cw + 8), y + (n / cols) * st, cw, rh);
			std::wstring id = e ? L"adde" + std::to_wstring(e) : L"add" + std::to_wstring(i);
			Fill(r, 14, M().block);
			Hover(id, r, 14);
			Icon(e ? EL[e][0] : snd ? L"\uE767" : KINDS[i].icon, RectF(r.X + 10, r.Y, 24, r.Height), 17, M().text);
			const bool two = twoL && !e;
			Txt(e ? EL[e][1] : snd ? L"Som" : KINDS[i].name, RectF(r.X + (twoL ? 44 : 38), two ? r.Y + rh / 2 - 18 : r.Y, r.Width - (two ? 50 : 42), two ? 19 : rh), twoL ? 14.f : 13.f, SEMI, M().text);
			if (two) Txt(snd ? L"Música, microfone ou app" : KINDS[i].sub, RectF(r.X + 44, r.Y + rh / 2 + 1, r.Width - 50, 17), 12, REG, M().soft);
			Ring(id, r, 14);
			if (e == 6) Add(id, r, [] { ClosePick(); FolderNew(-1); });
			else if (e == 5) Add(id, r, [] { if (!CamShown()) CamToggle(); SaveCfg(); ClosePick(); });
			else if (e == 4) Add(id, r, [] { cfg.screenOn = true; if (cfg.scene == 1) cfg.scene = 0; ApplyScene(); SaveCfg(); ClosePick(); });
			else if (e) Add(id, r, [e] {
				ElFlag(e) = true;
				ApplyScene();
				SaveCfg();
				ClosePick();
				if (e == 3 && ChatState() != 2) Say(L"Escreva o canal da Twitch no Chat para as mensagens aparecerem na live.");
			});
			else if (snd) Add(id, r, MenuAddSound);
			else if (i == IT_PLUG) Add(id, r, MenuAddPlug);
			else Add(id, r, [i] { AddStart(i); });
		}
	} else if (addType == IT_WEB || addType == IT_TEXT) {
		EditAt(E_ADD, RectF(x, y, w, 44));
		y += 52;
		Button(L"addok", RectF(x, y, w, 44), addId < 0 ? L"Adicionar" : L"Salvar", 1, AddText);
		y += 56;
		Txt(addType == IT_WEB ? L"Cole o endereço de um alerta, meta ou widget. Serve o de qualquer site, como LivePix, StreamElements e Streamlabs." : L"O texto aparece na live. Depois é só arrastar na prévia.", RectF(x + 8, y, w - 16, 90), 13, REG, M().soft, 0, true);
	} else {
		int what = addType == IT_WIN ? 3 : addType == IT_MON ? 2 : 0;
		auto &v = devs[what];
		int rows = max(1, (int)((end - y) / 46));
		pickMax = max(0, (int)v.size() - rows);
		pickOff = min(pickOff, pickMax);
		Item *t = ItemOf(addId);
		for (int i = pickOff; i < (int)v.size() && i < pickOff + rows; i++, y += 46) {
			Dev d = v[i];
			Choice(L"esc" + std::to_wstring(i), RectF(x, y, w, 40), d.name, t && t->data == d.id, [d] { AddDone(d.name.substr(0, 40), d.id); });
		}
		if (v.empty()) Txt(L"Nada encontrado agora.", RectF(x + 8, y, w - 16, 40), 13, REG, M().soft);
	}
	Button(L"pvoltab", RectF(x, L.GetBottom() - 52, w, 40), L"Voltar", 0, [] { ClosePick(); }, L"\uE72B");
}
static void LineSwitch(const std::wstring &id, RectF r, const std::wstring &t, bool on, std::function<void()> fn);
static void OneToggle();
static void MenuBarAt();
static bool OneTell();
static const wchar_t *NvTip(const std::wstring &at);
static void OneStart()
{
	if (!cfg.nvKnow && OneTell()) return; // primeiro explica: só funciona com o jogo em janela
	cfg.one = cfg.oneCam = cfg.oneMini = true;
	cfg.oneHide = false;
	SaveCfg();
	ShowWindow(wnd, SW_MINIMIZE);
}
static void PickPanel(RectF L)
{
	Dye dye(L"p0");
	Panel(L);
	if (picker >= 3) { AddPanel(L); return; }
	RoundIcon(L"pvolta", RectF(L.X + 14, L.Y + 14, 32, 32), L"\uE72B", [] { ClosePick(); });
	Txt(picker == 1 ? L"O que mostrar" : L"Qual webcam", RectF(L.X + 58, L.Y + 12, L.Width - 70, 36), 17, SEMI, M().text);
	struct Row { std::wstring name, id; int what; };
	std::vector<Row> v;
	for (int w : picker == 1 ? std::vector<int>{2, 3} : std::vector<int>{0}) {
		if (picker == 1) v.push_back({w == 2 ? L"Monitores" : L"Janelas abertas", L"", -1});
		for (auto &d : devs[w]) v.push_back({d.name, d.id, w});
	}
	if (picker == 2) { v.push_back({L"Filtros", L"", -3}); v.push_back({L"Formato e tamanho", L"", -2}); }
	float y = L.Y + 58;
	int rows = max(1, (int)((L.GetBottom() - 12 - y) / 46) - (picker == 1 ? 3 : 1));
	pickMax = max(0, (int)v.size() - rows);
	pickOff = min(pickOff, pickMax);
	for (int i = pickOff; i < (int)v.size() && i < pickOff + rows; i++, y += 46) {
		const Row &t = v[i];
		RectF r(L.X + 12, y, L.Width - 24, 40);
		if (t.what == -1) { Label(t.name, r.X + 8, r.Y + 14, r.Width); continue; }
		std::wstring id = L"esc" + std::to_wstring(i), did = t.id;
		int w = t.what;
		if (w <= -2) { Button(id, r, t.name, 0, [w] { picker = 0;  Go(PG_CAM); }); continue; }
		bool sel = w == 3 ? cfg.winId == did : w == 2 ? cfg.winId.empty() && (cfg.monId == did || (cfg.monId.empty() && i == 1)) : cfg.camId == did;
		Choice(id, r, t.name, sel, [w, did] {
			if (w == 0) {
				cfg.camId = did;
				ApplyCamera();
				if (!CamShown()) CamToggle();
			} else {
				if (w == 2) cfg.monId = did;
				cfg.winId = w == 3 ? did : L"";
				cfg.screenOn = true;
				if (cfg.scene == 1) cfg.scene = 0;
				ApplyMonitor();
			}
			SaveCfg();
			picker = 0;
			Say(w == 0 ? L"Webcam trocada." : w == 2 ? L"Mostrando o monitor." : L"Mostrando só essa janela.");
		});
	}
	if (picker == 1) {
		LineSwitch(L"pone", RectF(L.X + 12, y, L.Width - 24, 40), L"Modo um monitor", cfg.one, [] { OneToggle(); });
		y += 46;
		RectF r(L.X + 12, y, L.Width - 24, 40);
		Fill(r, 14, M().block);
		Hover(L"phide", r, 14);
		Txt(L"Esconder este app", RectF(r.X + 16, r.Y, r.Width - 76, 40), 14, SEMI, M().text);
		Switch(L"phide", RectF(r.X, r.Y, r.Width - 10, 40), cfg.hideApp);
		Ring(L"phide", r, 14);
		Add(L"phide", r, [] { HideApp(!cfg.hideApp); });
		y += 46;
	}
	Button(L"pvoltab", RectF(L.X + 12, y, L.Width - 24, 40), L"Voltar", 0, [] { ClosePick(); }, L"\uE72B");
}
static void MakeEditFont();
// ---------- desfazer ----------
static std::vector<Past> undo, redo;
static Past present;
static bool presentOk;
// Anota cada mudança. Trocar de cena, mexer só no volume da janela flutuante e coisas assim não contam como edição.
static void GrpLoad();
static bool typing();
static void UndoWatch()
{
	if (!ready || GetCapture() || !dragId.empty() || framing) return;
	if (typing()) return;
	for (HWND e : edits) if (e && GetFocus() == e) return; // escrevendo: o campo tem o seu próprio desfazer
	GrpLoad();
	Past p;
	PastTake(p);
	if (presentOk) {
		auto a = present.m, b = p.m;
		for (auto *q : {&a, &b}) for (const wchar_t *k : {L"cena", L"aba", L"minha_cena", L"modo_estudio", L"bandeja_aviso", L"voz", L"clipes", L"esconder", L"um_na_live", L"previa", L"janela_lugar", L"um_monitor", L"um_x", L"um_y", L"um_w", L"um_barra_y", L"um_recolhida", L"um_bloco", L"um_bloco_x", L"um_bloco_y", L"um_bloco_s", L"deck_ligado", L"deck_x", L"deck_y", L"deck_larg", L"deck_alt"}) q->erase(std::wstring(L"app|") + k);
		if (a != b || present.fx != p.fx) {
			undo.push_back(present);
			if (undo.size() > 60) undo.erase(undo.begin());
			redo.clear();
			if (undo.size() == 1) Redraw();
		}
	}
	present = std::move(p);
	presentOk = true;
}
// Uma arrumação do próprio app não entra no desfazer. Abrindo, ainda não há de onde partir: quem marca é o relógio de sempre.
static void PastNow(bool before) { if (!presentOk) return; if (before) UndoWatch(); else PastTake(present); }
static bool studioOld = true; // a lista de estúdios precisa ser lida de novo
static void UltraAgain(bool clips, bool voice);
static void PastApply(const Past &p)
{
	if (naming == NAME_LOOK || naming == NAME_HEX) naming = -1; // o tema do campo aberto pode não ser mais o que está em uso
	std::wstring lang = cfg.lang;
	const bool dOn = cfg.deckOn;
	const int dx = cfg.deckX, dy = cfg.deckY, dw = cfg.deckWd, dh = cfg.deckHt;
	const size_t had = cfg.mine.size();
	const bool ultra = cfg.ultra;
	PastGo(p);
	if (cfg.ultra != ultra) UltraAgain(p.c.clips, p.c.voice);
	if (cfg.mine.size() != had) NvPicsOff();
	cfg.deckOn = dOn; cfg.deckX = dx; cfg.deckY = dy; cfg.deckWd = dw; cfg.deckHt = dh; // o Deck fica onde está
	DeckHotkeys(true);
	DeckPlace();
	SetWindowTextW(edits[E_BIT], std::to_wstring(cfg.cBit).c_str());
	TitSync();
	SetWindowTextW(edits[E_PAUSE], cfg.pauseText.c_str());
	if (cfg.lang != lang) { LangLoad(cfg.lang); EngineLang(); }
	UiFit();
	Hotkeys();
	SetMode(cfg.mode, cfg.accent);
	GrpLoad();
	PadsInit();
	if (paused && !cfg.two) { PauseSync(); ApplyScene(); }
	PastTake(present);
}
static void UndoGo(bool back)
{
	if (NvShut()) return;
	if (GetCapture() == wnd) ReleaseCapture(); // no meio de um arraste: solta antes, porque a lista vai mudar
	BoxAct(back ? "desfazer" : "refazer");
	SetFocus(wnd);
	if (framing) FrameEnd();
	UndoWatch();
	auto &from = back ? undo : redo, &to = back ? redo : undo;
	if (from.empty()) { Say(back ? L"Nada para desfazer." : L"Nada para refazer."); return; }
	StartFade();
	Past p = from.back();
	from.pop_back();
	to.push_back(present);
	PastApply(p);
	studioOld = true;
	Say(back ? L"Desfeito. Ctrl+Y refaz." : L"Refeito.");
}
// Modo organizar: pegue o painel pelos pontinhos. No meio de outro, os dois trocam de lugar;
// numa beirada, o espaço é dividido: em cima, embaixo ou de um dos lados.
struct Cell { int p; float w; };
struct Row { std::vector<Cell> c; float h = 0; int at = -1; }; // h: altura guardada (0 é automática); at: linha de origem
// As larguras de uma linha ficam sempre com média 1.
static void CellEven(Row &q)
{
	float sum = 0;
	for (auto &c : q.c) sum += c.w;
	if (sum > 0) for (auto &c : q.c) c.w *= q.c.size() / sum;
}
static std::vector<Row> grp[5]; // 0 esquerda, 1 e 2 embaixo, 3 direita; 4: a tela em pé, uma linha embaixo da outra
// Painéis da home: os cinco de sempre e, a partir daqui, qualquer menu do app. A ordem é a que fica salva: novos só no fim.
// need: largura em que a página fica boa; high: altura dela inteira; cut: o título de cima, que o painel já mostra.
struct HostP { int page, tab; float need, high, cut; };
static const HostP HOSTS[] = {
	{PG_DECK, -1, 220, 0, 0}, {PG_CLIPS, -1, 360, 928, 56}, {PG_CAM, -1, 372, 790, 6}, {PG_PAUSE, -1, 350, 680, 46}, {PG_LOOK, -1, 360, 1474, 62},
	{PG_LIVE, -1, 400, 1190, 12}, {PG_CONF, 2, 430, 640, 54}, {PG_CONF, 12, 390, 560, 54}, {PG_CONF, 4, 370, 490, 54}, {PG_CONF, 10, 340, 1010, 54},
	{PG_CONF, 0, 380, 592, 54}, {PG_CONF, 11, 440, 250, 54}, {PG_CONF, 5, 380, 190, 52}, {PG_CONF, 13, 380, 330, 54}, {PG_CONF, 8, 340, 810, 54},
	{PG_CONF, 9, 340, 140, 54}, {PG_CONF, 7, 440, 740, 54}, {PG_DASH, -1, 720, 1300, 0}, {PG_GUEST, -1, 400, 0, 54}, {PG_CONF, 16, 380, 1300, 54}};
enum { HOST0 = 5, PAN_N = HOST0 + sizeof HOSTS / sizeof *HOSTS, P_PREV = PAN_N, P_SCN, P_NAV, PAN_ALL, EDGE = 100 }; // em pé, a prévia, as cenas e a barra também mudam de lugar
static int PrevPan() { return P_PREV; }
static const wchar_t *PanName(int p), *PanIcon(int p);
static void HostPanel(int p, RectF r);
static bool PanOn(int p);
static void MenuAddPan();
static int SecOf(int p);
static void PanDrop(int p);
static bool Shown(int pg, int tab);
static std::vector<RectF> preCut; // pedaços da prévia que ficam embaixo de outro bloco
static float slotS[PAN_ALL]; // tamanho em que cada bloco foi desenhado
static RectF slotR[PAN_ALL], prevR;   // onde está cada painel, e a prévia
static RectF slotWas[PAN_ALL]; // no desenho anterior: o painel de Temas mostra a home enquanto ela ainda está sendo montada
static void SlotClear() { for (int i = 0; i < PAN_ALL; i++) { slotWas[i] = slotR[i]; slotR[i] = RectF(); } }
static RectF navR, navHome;   // a barra principal, e onde ela fica na home
static int navDrop = -1;
static bool slotOn;
static int moveP = -1, dropS = -1, dropZ = 0; // dropS EDGE: beirada da prévia
static double usedAt[PAN_ALL];
static int NavRows(float w) { return w < 900 ? 2 : 1; }
static const wchar_t *PANELS[] = {L"Cenas", L"Som", L"Título da live", L"Plataformas", L"Chat"};
static bool GrpIn(int from, int to, int p, int &s, int &q, int &c);
static void GrpDefault()
{
	const int *P = cfg.slot;
	for (int i = 0; i < 4; i++) grp[i].clear();
	// Embaixo da prévia, o som e as plataformas. À direita, só o título com o jogo e o chat.
	grp[0].push_back({{{P[0], 1}}});
	grp[1].push_back({{{P[1], 1}}});
	grp[2].push_back({{{P[3], 1}}});
	for (int i : {2, 4}) grp[3].push_back({{{P[i], 1}}});
}
// Quem já tinha a home montada ganha a prévia maior uma vez: plataformas e título sobem para cima do chat. O resto fica como estava.
static bool GrpBigger()
{
	int s, q, c;
	if (!GrpIn(0, 4, 4, s, q, c) || s == 1 || s == 2) return false;
	bool any = false;
	for (int p : {2, 3}) {
		int s2, q2, c2;
		if (!GrpIn(1, 3, p, s2, q2, c2)) continue;
		auto &r = grp[s2][q2].c;
		r.erase(r.begin() + c2);
		if (r.empty()) grp[s2].erase(grp[s2].begin() + q2); else grp[s2][q2].h = 0;
		GrpIn(s, s + 1, p == 3 && GrpIn(s, s + 1, 2, s2, q2, c2) ? 2 : 4, s2, q2, c2);
		grp[s].insert(grp[s].begin() + q2, Row{{{p, 1}}});
		any = true;
	}
	if (any) cfg.dock[s ? 1 : 0] = cfg.dock[2] = cfg.dock[6] = 0;
	return any;
}
// As larguras de uma linha são guardadas com média 1000: arredondar a cada puxada nunca encolhe a conta.
static int CellKeep(const Row &q, float w)
{
	float sum = 0;
	for (auto &c : q.c) sum += c.w;
	return sum > 0 ? max(1, (int)(w / sum * q.c.size() * 1000 + .5f)) : 1000;
}
static void GrpKeep()
{
	std::wostringstream o;
	for (int i = 0; i < 4; i++) {
		auto &g = grp[i];
		o << g.size() << L' ';
		for (auto &q : g) { o << (int)q.h << L' ' << q.c.size() << L' '; for (auto &c : q.c) o << c.p << L' ' << CellKeep(q, c.w) << L' '; }
	}
	cfg.layout = o.str();
	cfg.layout.pop_back(); // sem o espaço do fim
}
static void GrpLoad()
{
	static std::wstring seen = L"?";
	if (seen == cfg.layout && !grp[0].empty() + !grp[1].empty() + !grp[2].empty() + !grp[3].empty()) return;
	std::wistringstream in(cfg.layout);
	int have = 0, n, m, h, p, w, all = 0;
	bool ok = !cfg.layout.empty();
	for (int i = 0; i < 4; i++) {
		auto &g = grp[i];
		g.clear();
		if (!ok || !(in >> n) || n < 0 || n > PAN_N) { ok = false; break; }
		while (ok && n--) {
			Row q;
			if (!(in >> h >> m) || m < 1 || m > PAN_N) { ok = false; break; }
			q.h = (float)min(3000, max(0, h));
			while (m--) { if (!(in >> p >> w) || p < 0 || p >= PAN_N || have >> p & 1) { ok = false; break; } q.c.push_back({p, max(1, w) / 1000.f}); have |= 1 << p; all++; }
			CellEven(q);
			g.push_back(q);
		}
	}
	if (!ok || !all) GrpDefault();
	else {
		if (cfg.layV < 2) GrpBigger();
		// Uma vez só: as plataformas saem da coluna do chat e vão para o lado do som.
		int s, q, c;
		if (cfg.layV < 3 && grp[2].empty() && grp[1].size() == 1 && GrpIn(3, 4, 4, s, q, c) && GrpIn(3, 4, 3, s, q, c)) {
			grp[3][q].c.erase(grp[3][q].c.begin() + c);
			if (grp[3][q].c.empty()) grp[3].erase(grp[3].begin() + q);
			for (auto &r : grp[3]) r.h = 0;
			grp[2].push_back({{{3, 1}}});
			cfg.dock[2] = cfg.dock[3] = 0;
		}
	}
	cfg.layV = max(3, cfg.layV);
	GrpKeep();
	seen = cfg.layout;
}
static void GrpReset() { for (int i = 0; i < 5; i++) cfg.slot[i] = i; cfg.dock[6] = 0; GrpDefault(); GrpKeep(); cfg.layoutTall.clear(); for (int k = 0; k < 2; k++) { cfg.nav[k] = 0; cfg.navT[k] = cfg.navW[k] = 76; cfg.free[k] = false; cfg.freeL[k].clear(); } cfg.dots.clear(); cfg.freeLock = false; }
static bool GrpIn(int from, int to, int p, int &s, int &q, int &c)
{
	for (s = from; s < to; s++) for (q = 0; q < (int)grp[s].size(); q++) for (c = 0; c < (int)grp[s][q].c.size(); c++) if (grp[s][q].c[c].p == p) return true;
	return false;
}
static bool GrpFind(int p, int &s, int &q, int &c) { return tallOn ? GrpIn(4, 5, p, s, q, c) : GrpIn(0, 4, p, s, q, c); }
// Em pé, tudo é uma pilha de linhas. O que está na home é o mesmo da tela deitada; a ordem e as alturas são só daqui.
static void TallKeep()
{
	std::wostringstream o;
	for (auto &q : grp[4]) { o << (int)q.h << L' ' << q.c.size() << L' '; for (auto &c : q.c) o << (c.p < PAN_N ? c.p : 100 + c.p - PAN_N) << L' ' << CellKeep(q, c.w) << L' '; }
	cfg.layoutTall = o.str();
	if (!cfg.layoutTall.empty()) cfg.layoutTall.pop_back();
}
static void LayKeep() { if (tallOn) TallKeep(); else GrpKeep(); }
static void TallSync()
{
	static std::wstring seen = L"?";
	auto &g = grp[4];
	int s, q, c;
	if (seen != cfg.layoutTall || g.empty()) {
		g.clear();
		std::wistringstream in(cfg.layoutTall);
		int h, m, p, w, have = 0;
		while (in >> h >> m && m > 0 && m <= PAN_ALL) {
			Row r;
			r.h = (float)min(3000, max(0, h));
			while (m-- && in >> p >> w) if (p = p >= 100 ? PAN_N + p - 100 : p; p >= 0 && p < PAN_ALL && !(have >> p & 1)) { r.c.push_back({p, max(1, w) / 1000.f}); have |= 1 << p; }
			CellEven(r);
			if (!r.c.empty()) g.push_back(r);
		}
		if (g.empty()) {
			const int *D = cfg.dock;
			const float a = D[7] ? D[7] / 1000.f : 1 / 3.f, b = D[8] ? D[8] / 1000.f : (1 - a) / 2;
			g = {{{{P_PREV, 1}}, D[5] ? D[5] + 52.f : 0.f}, {{{4, 1}}}, {{{1, 1}}, (float)D[4]}, {{{P_SCN, 1}}}, {{{0, a}, {3, b}, {2, max(.1f, 1 - a - b)}}, (float)D[9]}};
		}
		seen = cfg.layoutTall;
	}
	// Tirado da home sai daqui também; o que entrou ganha lugar.
	auto want = [&](int p) { return p == P_PREV || p == P_SCN || (p == P_NAV ? cfg.nav[1] == 4 : GrpIn(0, 4, p, s, q, c) || (!p && picker) || (p == 3 && platCfg >= 0)); };
	for (size_t i = 0; i < g.size();) {
		auto &r = g[i].c;
		r.erase(std::remove_if(r.begin(), r.end(), [&](const Cell &k) { return !want(k.p); }), r.end());
		if (r.empty()) g.erase(g.begin() + i); else i++;
	}
	for (int p = 0; p < PAN_ALL; p++) {
		if (!want(p) || GrpIn(4, 5, p, s, q, c)) continue;
		if (p == P_PREV) { g.insert(g.begin(), Row{{{p, 1}}}); continue; }
		int at = -1;
		if (p == P_NAV && GrpIn(4, 5, P_PREV, s, q, c)) at = q + 1;
		else if (p >= HOST0 && p < PAN_N && GrpIn(4, 5, 4, s, q, c) && g[q].c.size() < 4) { g[q].c.push_back({p, 1}); continue; }
		else if (p == 4 && GrpIn(4, 5, P_PREV, s, q, c)) at = q + 1;
		g.insert(at < 0 ? g.end() : g.begin() + at, Row{{{p, 1}}});
	}
	usedAt[P_PREV] = usedAt[P_SCN] = usedAt[P_NAV] = 1e18;
}
// Sobe ou desce um painel. Se ele divide a linha, ganha uma linha só dele.
static void TallShift(int p, int by)
{
	int s, q, c;
	auto &g = grp[4];
	if (!GrpIn(4, 5, p, s, q, c)) return;
	StartFade();
	if (g[q].c.size() > 1) {
		g[q].c.erase(g[q].c.begin() + c);
		g[q].h = 0;
		g.insert(g.begin() + q + (by > 0), Row{{{p, 1}}});
	} else if (q + by >= 0 && q + by < (int)g.size()) std::swap(g[q], g[q + by]);
	TallKeep();
	SaveCfg();
	Redraw();
}
static int RegionOf(int p) { int s, q, c; return GrpFind(p, s, q, c) ? s : 0; }
static int FoldBit(int p) { int s = RegionOf(p); return !s ? 1 : s < 3 ? 2 : 4; }
static void SlotFind(float x, float y)
{
	dropS = -1;
	dropZ = 0;
	for (int i = 0; i < PAN_ALL; i++) if (slotR[i].Contains(x, y) && (i < PAN_N || tallOn) && (i != P_NAV || cfg.nav[1] == 4)) {
		dropS = i;
		float u = (x - slotR[i].X) / slotR[i].Width, v = (y - slotR[i].Y) / slotR[i].Height, d[] = {u, v, 1 - u, 1 - v};
		int k = (int)(std::min_element(d, d + 4) - d);
		if (d[k] < .3f) dropZ = k + 1;
		if (i == P_NAV || moveP == P_NAV) dropZ = v < .5f ? 2 : 4; // a barra sempre fica numa linha só dela
		return;
	}
	if (prevR.Contains(x, y)) {
		float u = (x - prevR.X) / prevR.Width, v = (y - prevR.Y) / prevR.Height;
		dropS = EDGE;
		dropZ = v > .7f ? 4 : u < .3f ? 1 : u > .7f ? 3 : 0;
		if (!dropZ) dropS = -1;
	}
}
static int FreeAt(float x, float y);
static int SlotAt(float x, float y)
{
	if (freeOn && page == PG_STUDIO) { const int p = FreeAt(x, y); return p < PAN_N ? p : -1; }
	for (int i = 0; i < PAN_N; i++) if (slotR[i].Contains(x, y)) return i;
	return -1;
}
// O pedaço que o painel vai ocupar.
static RectF ZoneRect(RectF r, int z)
{
	if (z == 1 || z == 3) { r.Width /= 2; if (z == 3) r.X += r.Width; }
	if (z == 2 || z == 4) { r.Height /= 2; if (z == 4) r.Y += r.Height; }
	return r;
}
static void SlotMove(int p, int to, int z)
{
	int s, q, c, s2, q2, c2;
	if (p < 0 || to < 0 || p == to || !GrpFind(p, s, q, c)) return;
	StartFade();
	if (to < EDGE && !z) {
		if (GrpFind(to, s2, q2, c2)) { std::swap(grp[s][q].c[c].p, grp[s2][q2].c[c2].p); if (tallOn) grp[s][q].h = grp[s2][q2].h = 0; }
	} else {
		float half = to < EDGE ? slotR[to].Height / 2 : 0;
		auto &row = grp[s][q].c;
		row.erase(row.begin() + c);
		if (row.empty()) grp[s].erase(grp[s].begin() + q);
		if (to >= EDGE) {
			int d = z == 1 ? 0 : z == 3 ? 3 : grp[1].empty() ? 1 : 2;
			if (z == 4 && !grp[d].empty()) grp[d][0].c.push_back({p, 1});
			else grp[d].push_back({{{p, 1}}});
		} else if (GrpFind(to, s2, q2, c2)) {
			auto &g = grp[s2];
			if (tallOn) half = 0;
			if (z == 1 || z == 3) {
				float w = g[q2].c[c2].w /= 2;
				g[q2].c.insert(g[q2].c.begin() + c2 + (z == 3), {p, w});
			} else {
				if (!tallOn) g[q2].h = half;
				g.insert(g.begin() + q2 + (z == 4), Row{{{p, 1}}, half});
			}
		}
	}
	if (p < PAN_N) usedAt[p] = Now();
	LayKeep();
	SaveCfg();
	Redraw();
}
static void SlotSwap(int a, int b) { SlotMove(a, b, 0); }
static void Dashed(RectF r, float rad, DWORD c, float w = 1.5f);
static RectF slotDown; // de onde a mão pegou, em pontos
static HWND liftW;     // o painel solto, seguindo o mouse
#include "toque.inl"
static POINT liftAt;   // da ponta da janela solta até o mouse
static HCURSOR handOpen, handShut;
#ifdef FYW_MEDIR
static POINT handTest;
#endif
// Mãozinha: aberta em cima dos pontinhos, fechada segurando.
static bool HandLight() { return !cfg.curZ || CurLight(); } // sem o cursor grande, ela acompanha a seta do Windows, que é branca
static HCURSOR HandMake(const wchar_t *body, const wchar_t *lines)
{
	int n = max(18, (int)lroundf(28 * dpiK * CurZ()));
	Bitmap b(n, n, PixelFormat32bppARGB);
	{
		Graphics g(&b);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.ScaleTransform(n / 26.f, n / 26.f);
		g.TranslateTransform(1, 1);
		GraphicsPath f, l;
		SvgPath(f, body);
		SvgPath(l, lines);
		SolidBrush w(Color(HandLight() ? 0xFFFFFFFF : 0xFF101115));
		g.FillPath(&w, &f);
		Pen p(Color(HandLight() ? 0xFF101115 : 0xFFFFFFFF), 1.5f);
		p.SetLineJoin(LineJoinRound);
		p.SetStartCap(LineCapRound);
		p.SetEndCap(LineCapRound);
		g.DrawPath(&p, &l);
	}
#ifdef FYW_MEDIR
	if (FILE *f = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + (handOpen ? L"\\mao2.txt" : L"\\mao1.txt")).c_str(), L"w")) {
		for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { Color c; b.GetPixel(x, y, &c); fprintf(f, "%u ", c.GetValue()); }
		fclose(f);
	}
#endif
	HICON i = nullptr;
	if (b.GetHICON(&i) != Ok) return LoadCursor(nullptr, IDC_SIZEALL);
	ICONINFO q{};
	GetIconInfo(i, &q);
	q.fIcon = FALSE;
	q.xHotspot = q.yHotspot = n / 2;
	HCURSOR c = CreateIconIndirect(&q);
	DeleteObject(q.hbmColor);
	DeleteObject(q.hbmMask);
	DestroyIcon(i);
	return c;
}
static HCURSOR Hand(bool shut)
{
	static float at;
	const float z = dpiK * CurZ() * 10 + HandLight();
	if (at != z) {
		at = z;
		if (handOpen) { DestroyCursor(handOpen); DestroyCursor(handShut); handOpen = nullptr; }
		handOpen = HandMake(L"M6 14L6 6C6 4.895 6.895 4 8 4C9.105 4 10 4.895 10 6L10 4C10 2.895 10.895 2 12 2C13.105 2 14 2.895 14 4L14 6C14 4.895 14.895 4 16 4C17.105 4 18 4.895 18 6L18 8C18 6.895 18.895 6 20 6C21.105 6 22 6.895 22 8L22 14C22 18.418 18.418 22 14 22L12 22C9.2 22 7.5 21.14 6.01 19.66L2.41 16.06C1.695 15.269 1.727 14.056 2.483 13.303C3.238 12.55 4.451 12.523 5.24 13.24L6 14Z", L"M18 11L18 6C18 4.895 17.105 4 16 4C14.895 4 14 4.895 14 6M14 10L14 4C14 2.895 13.105 2 12 2C10.895 2 10 2.895 10 4L10 6M10 10.5L10 6C10 4.895 9.105 4 8 4C6.895 4 6 4.895 6 6L6 14M18 8C18 6.895 18.895 6 20 6C21.105 6 22 6.895 22 8L22 14C22 18.418 18.418 22 14 22L12 22C9.2 22 7.5 21.14 6.01 19.66L2.41 16.06C1.695 15.269 1.727 14.056 2.483 13.303C3.238 12.55 4.451 12.523 5.24 13.24L7 15");
		handShut = HandMake(L"M2 14C2 12.895 2.895 12 4 12C5.105 12 6 12.895 6 14L6 9C6 7.895 6.895 7 8 7C9.105 7 10 7.895 10 9L10 8C10 6.895 10.895 6 12 6C13.105 6 14 6.895 14 8L14 9C14 7.895 14.895 7 16 7C17.105 7 18 7.895 18 9L18 11C18 9.895 18.895 9 20 9C21.105 9 22 9.895 22 11L22 14C22 18.418 18.418 22 14 22L10 22C5.582 22 2 18.418 2 14Z", L"M18 11.5L18 9C18 7.895 17.105 7 16 7C14.895 7 14 7.895 14 9L14 10.4M14 10L14 8C14 6.895 13.105 6 12 6C10.895 6 10 6.895 10 8L10 10M10 9.9L10 9C10 7.895 9.105 7 8 7C6.895 7 6 7.895 6 9L6 14M6 14C6 12.895 5.105 12 4 12C2.895 12 2 12.895 2 14M18 11C18 9.895 18.895 9 20 9C21.105 9 22 9.895 22 11L22 14C22 18.418 18.418 22 14 22L10 22C5.582 22 2 18.418 2 14");
	}
	return shut ? handShut : handOpen;
}
// A mão fecha no mesmo instante do clique e abre quando solta, em qualquer janela do app.
static void HandSync(const MSG &q)
{
	const UINT m = q.message;
	const bool down = m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK || m == WM_MBUTTONDOWN, up = m == WM_LBUTTONUP || m == WM_MBUTTONUP;
	if (m == WM_MOUSEMOVE) handHeld = (q.wParam & (MK_LBUTTON | MK_MBUTTON)) != 0;
	if (down || up) handHeld = down;
}
static void HandShow(const MSG &q)
{
	const UINT m = q.message;
	if (m != WM_LBUTTONDOWN && m != WM_LBUTTONDBLCLK && m != WM_MBUTTONDOWN && m != WM_LBUTTONUP && m != WM_MBUTTONUP) return;
	const HCURSOR c = GetCursor();
	if (handOpen && (c == handOpen || c == handShut)) SetCursor(Hand(handHeld));
}
// O painel sai do lugar: vira um cartão levemente inclinado, com sombra, preso no mouse.
static void LiftStart(RectF r, float rad)
{
	static Dib d;
	if (!canvas || r.Width < 8 || r.Height < 8) return;
	float fx = min(r.Width, max(0.f, slotDown.X - r.X)), fy = min(r.Height, max(0.f, slotDown.Y - r.Y)), m = 44;
	Matrix t;
	t.Rotate(3);
	PointF q[4] = {{-fx, -fy}, {r.Width - fx, -fy}, {-fx, r.Height - fy}, {r.Width - fx, r.Height - fy}};
	t.TransformPoints(q, 4);
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	for (PointF &p : q) { x0 = min(x0, p.X); y0 = min(y0, p.Y); x1 = max(x1, p.X); y1 = max(y1, p.Y); }
	int w = Px(x1 - x0 + 2 * m), h = Px(y1 - y0 + 2 * m);
	d.size(w, h);
	memset(d.bits, 0, (size_t)w * h * 4);
	liftAt = {Px(m - x0), Px(m - y0)};
	{
		// Cópia do painel como ele está na tela.
		Bitmap shot(Px(r.Width), Px(r.Height), PixelFormat32bppPARGB);
		Graphics *was = G;
		{
			Graphics g(&shot);
			g.Clear(Color(DarkMode() ? 0xFF15161A : 0xFFF4F5F8));
			g.DrawImage(canvas, Rect(0, 0, shot.GetWidth(), shot.GetHeight()), Px(r.X), Px(r.Y), shot.GetWidth(), shot.GetHeight(), UnitPixel);
			// Os campos são janelas do Windows por cima do desenho: o texto entra à parte.
			g.ScaleTransform(K, K);
			g.TranslateTransform(-r.X, -r.Y);
			g.SetTextRenderingHint(TextRenderingHintAntiAlias);
			G = &g;
			for (int i = P_COUNT; i < E_COUNT; i++) {
				RECT o;
				if (!editSeen[i]) continue;
				GetWindowRect(edits[i], &o);
				MapWindowPoints(nullptr, wnd, (POINT *)&o, 2);
				RectF e(o.left / K, o.top / K, (o.right - o.left) / K, (o.bottom - o.top) / K);
				wchar_t s[256];
				GetWindowTextW(edits[i], s, 256);
				if (r.Contains(e)) Txt(s, e, 15, REG, M().text);
			}
		}
		Bitmap out(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)d.bits);
		Graphics g(&out);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.TranslateTransform((float)liftAt.x, (float)liftAt.y);
		g.ScaleTransform(K, K);
		g.RotateTransform(3);
		G = &g;
		for (int i = 14; i > 0; i--) {
			RectF s(-fx, -fy + 12, r.Width, r.Height);
			s.Inflate(i * 2.f - 6, i * 2.f - 6);
			Fill(s, rad + i * 2, 0x09000000);
		}
		TextureBrush b(&shot, WrapModeClamp);
		b.TranslateTransform(-fx, -fy);
		b.ScaleTransform(1 / K, 1 / K);
		GraphicsPath p;
		float D = rad * 2, X = -fx, Y = -fy, R = X + r.Width, B = Y + r.Height;
		p.AddArc(X, Y, D, D, 180, 90); p.AddArc(R - D, Y, D, D, 270, 90);
		p.AddArc(R - D, B - D, D, D, 0, 90); p.AddArc(X, B - D, D, D, 90, 90);
		p.CloseFigure();
		g.FillPath(&b, &p);
		G = was;
	}
	GdiFlush();
	POINT c{Px(slotDown.X), Px(slotDown.Y)}, z{};
	ClientToScreen(wnd, &c);
	POINT to{c.x - liftAt.x, c.y - liftAt.y};
	SIZE sz{w, h};
	BLENDFUNCTION b{AC_SRC_OVER, 0, 245, AC_SRC_ALPHA};
	UpdateLayeredWindow(liftW, nullptr, &to, &sz, d.dc, &z, 0, &b, ULW_ALPHA);
	Veil(liftW);
	SetWindowPos(liftW, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void SlotGrab(int s, float x, float y, float rad)
{
	if (moveP < 0) {
		if (hypotf(x - slotDown.X, y - slotDown.Y) < 4) return; // só um clique
		moveP = s;
		LiftStart(slotR[s], rad);
	}
	SlotFind(x, y);
	POINT c{Px(x), Px(y)};
	ClientToScreen(wnd, &c);
	SetWindowPos(liftW, nullptr, c.x - liftAt.x, c.y - liftAt.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}
static RectF deckDrop; // no modo livre, o pedaço que o Deck vai ocupar
static void SlotDrop() { moveP = dropS = navDrop = -1; ShowWindow(liftW, SW_HIDE); }
// Lugar onde vai cair: tom de destaque com o contorno pontilhado.
static void DropMark(RectF d, float rad, bool text)
{
	Fill(d, rad, (A().bg & 0xFFFFFF) | 0x2E000000);
	d.Inflate(-1, -1);
	Dashed(d, rad, A().bg, 2);
	if (!text) return;
	float w = min(d.Width - 16, TextW(L"Solte aqui", 15, SEMI) + 36);
	RectF t(d.X + (d.Width - w) / 2, d.Y + d.Height / 2 - 18, w, 36);
	Fill(t, 18, A().bg);
	Txt(L"Solte aqui", t, 15, SEMI, A().fg, 1);
}
// As prévias são janelas por cima do desenho: a que taparia a marca some enquanto a pessoa segura.
static void MarkClear(RectF m)
{
	for (int i = 0; i < 5; i++) if (preVisible[i] && preRect[i].IntersectsWith(m)) { Fill(preRect[i], 14, 0xFF15161A); preVisible[i] = false; }
}
static float slotW = 1, slotH = 1; // tamanho da janela quando a home foi desenhada
static void Handles(void)
{
	slotW = CW; slotH = CH;
	for (int s = 0; s < P_NAV; s++) {
		int bit = tallOn ? 0 : FoldBit(s);
		if (tallOn && !s && picker) continue;
		if ((bit == 1 && (picker || cfg.fold & 1)) || (bit == 4 && cfg.fold & 4 && platCfg < 0) || slotR[s].Width < 1) continue;
		const float k = s == P_PREV ? 1.f : max(.5f, slotS[s]);
		RectF L = s == P_PREV ? preGrab : slotR[s], h(L.X, L.Y + 8 * k, 26 * k, 38 * k);
		if (L.Width < 1) continue;
		Dye dye(s == P_PREV ? L"fundo" : s == P_SCN ? L"p0" : PKey(s));
		std::wstring id = L"pega" + std::to_wstring(s);
		float t = Anim(id + L"~h", hoverId == id || dragId == id ? 1.f : 0.f, 160), z = (2.8f + .8f * t) * k;
		SolidBrush b(Color(Fade(Mix(M().faint, A().bg, t), max(t, Near(s)))));
		for (int i = 0; i < 6; i++) G->FillEllipse(&b, RectF(L.X + (8.4f + (i % 2) * 5.f) * k - z / 2, L.Y + (22.4f + (i / 2) * 5.f) * k - z / 2, z, z));
		Hit q{h, nullptr, nullptr, 0, id};
		q.grab = [s](float x, float y) { SlotGrab(s, x, y, 22); };
		hits.push_back(q);
		// Qualquer pedaço vazio do painel também serve para pegar: entra atrás de todos, e os botões continuam na frente.
		if (s != P_PREV) { q.r = L; hits.insert(hits.begin(), q); }
	}
	if (deckDock && moveP < 0 && dropS >= 0) {
		const RectF m = freeOn ? RectF(deckDrop) : ZoneRect(dropS < EDGE ? slotR[dropS] : prevR, dropZ);
		MarkClear(m);
		DropMark(m, 22, true);
	}
	if (moveP < 0 || moveP == P_NAV) return;
	int to = dropS == moveP ? -1 : dropS;
	// O lugar de onde ele saiu fica apagado; os campos do Windows ali somem junto.
	Fill(slotR[moveP], 22, (M().base & 0xFFFFFF) | 0xB3000000);
	for (int i = 0; i < E_COUNT; i++) {
		RECT o;
		if (!editSeen[i]) continue;
		GetWindowRect(edits[i], &o);
		MapWindowPoints(nullptr, wnd, (POINT *)&o, 2);
		PointF c((o.left + o.right) / 2 / K, (o.top + o.bottom) / 2 / K);
		if (slotR[moveP].Contains(c) || (to >= 0 && to < EDGE && slotR[to].Contains(c))) editSeen[i] = false;
	}
	if (to >= 0) {
		const RectF m = ZoneRect(to < EDGE ? slotR[to] : prevR, dropZ);
		MarkClear(m);
		DropMark(m, 22, true);
	}
}
static int SceneAir() { return hold ? hold : airCur >= 0 ? 4 + airCur : airScene; } // no modo estúdio, a que está na live
static int SceneCur() { return hold && !cfg.two ? hold : cfg.cur >= 0 ? 4 + cfg.cur : cfg.tab; }
static bool SceneShut(int i);
static int SceneAll() { return 4 + (int)cfg.mine.size(); }
// Cena pronta que a pessoa ocultou. Enquanto está em uso ela aparece, para nunca sumir a que está no ar.
static bool SceneOut(int i) { return i < 4 && cfg.scHide >> i & 1 && i != SceneCur() && !(cfg.two && i == SceneAir()); }
// A ordem que a pessoa deu; as que faltam entram no fim.
static std::vector<int> SceneSeq(bool all = false)
{
	std::vector<int> v;
	auto put = [&](int i) { if (i >= 0 && i < SceneAll() && (all || !SceneOut(i)) && std::find(v.begin(), v.end(), i) == v.end()) v.push_back(i); };
	for (wchar_t c : cfg.scOrd) put(c - L'a');
	for (int i = 0; i < SceneAll(); i++) put(i);
	return v;
}
static int SceneFold(int i) { for (size_t f = 0; f < cfg.scFold.size(); f++) if (cfg.scFold[f].in.find((wchar_t)(L'a' + i)) != std::wstring::npos) return (int)f + 1; return 0; }
// Quem está na mesma pasta fica junto. Pasta com uma cena só e sem nome dado deixa de existir.
static void SceneTidy()
{
	for (auto &f : cfg.scFold) {
		std::wstring o;
		for (wchar_t c : f.in) if (c >= L'a' && c - L'a' < SceneAll() && o.find(c) == o.npos) o += c;
		f.in = o;
	}
	auto dead = [](const auto &f) { return f.in.empty() || (f.in.size() < 2 && f.name.empty()); };
	if (naming > 5800 && naming < NAME_FOLD) { // a pasta que está ganhando nome pode mudar de número
		const int k = naming - 5801;
		if (k >= (int)cfg.scFold.size() || dead(cfg.scFold[k])) naming = -1;
		else naming -= (int)std::count_if(cfg.scFold.begin(), cfg.scFold.begin() + k, dead);
	}
	cfg.scFold.erase(std::remove_if(cfg.scFold.begin(), cfg.scFold.end(), dead), cfg.scFold.end());
	const std::vector<int> all = SceneSeq(true);
	std::wstring o;
	for (int i : all) {
		if (o.find((wchar_t)(L'a' + i)) != o.npos) continue;
		const int f = SceneFold(i);
		for (int k : all) if (k == i || (f && SceneFold(k) == f)) o += (wchar_t)(L'a' + k);
	}
	cfg.scOrd = o;
}
// As linhas da lista: cenas soltas, pastas e o que está dentro das abertas. key negativo é a pasta.
struct SceneRow { int key, in; };
static std::vector<SceneRow> SceneRows()
{
	std::vector<SceneRow> v;
	const std::vector<int> all = SceneSeq();
	std::vector<bool> put(cfg.scFold.size() + 1);
	for (int i : all) {
		const int f = SceneFold(i);
		if (!f) { v.push_back({i, 0}); continue; }
		if (put[f]) continue;
		put[f] = true;
		v.push_back({-f, 0});
		if (!cfg.scFold[f - 1].shut) for (int k : all) if (SceneFold(k) == f) v.push_back({k, f});
	}
	return v;
}
static int SceneRowOf(int i) // a linha da cena; na pasta fechada, a linha dela
{
	const auto v = SceneRows();
	const int f = SceneFold(i);
	for (size_t n = 0; n < v.size(); n++) if (v[n].key == i || (f && v[n].key == -f && cfg.scFold[f - 1].shut)) return (int)n;
	return 0;
}
static std::wstring SceneFoldName(int f) { const std::wstring &n = cfg.scFold[f - 1].name; return n.empty() ? Tr(L"Pasta") + L" " + std::to_wstring(f) : n; }
static void SceneShow(int i, bool on)
{
	if (NvShut()) return;
	if (on) { cfg.scHide &= ~(1 << i); SaveCfg(); Say(L"Cena de volta na lista."); Redraw(); return; }
	if (i == SceneCur() || (cfg.two && i == SceneAir())) {
		if (Busy() || cfg.two || i == 3) { Say(L"Troque de cena antes de ocultar esta.", true); return; }
		int to = -1;
		for (int k : SceneSeq()) if (k != i && k != 3 && to < 0) to = k;
		if (to < 0) { Say(L"Crie uma cena sua primeiro, para ter para onde ir.", true); return; }
		PickScene(to);
	}
	cfg.scHide |= 1 << i;
	SaveCfg();
	Say(L"Cena oculta. O botão direito em qualquer cena traz ela de volta.");
	Redraw();
}
static void MenuScenesBack();
// Os seis pontinhos só avisam que dá para arrastar: a linha inteira serve para pegar.
static void SceneGrip(int i, RectF r)
{
	GripPut(r);
	const bool on = Bare(hoverId) == L"cena" + std::to_wstring(i);
	const DWORD d = on ? M().text : Fade(M().faint, Near(curPan));
	for (int k = 0; k < 6; k++) Fill(RectF(r.X + r.Width / 2 - 4 + (k & 1) * 4.5f, r.Y + r.Height / 2 - 7 + (k / 2) * 5.f, 2.6f, 2.6f), 1.3f, d);
}
// O que entra na tela sobe de leve até o lugar, um depois do outro.
struct Rise {
	GraphicsState s = 0;
	Rise(int n, float from = 16)
	{
		if (n > 90) return;
		const float t = Prog(enterAt + n * 28, 520);
		if (t >= 1) return;
		moving = true;
		s = G->Save();
		G->TranslateTransform(0, (1 - Out4(t)) * from);
	}
	~Rise() { if (s) G->Restore(s); }
};
static std::wstring SceneName(int i) { return i >= 4 ? cfg.mine[i - 4].name : cfg.pad[i].name.empty() ? nm[i] : cfg.pad[i].name; }
static std::wstring ElName(int e);
#include "arrasta.inl"
static std::wstring SceneSub(int i) { return i < 4 ? sb[i] : L"Cena sua"; }
static void Dashed(RectF r, float rad, DWORD c, float w)
{
	GraphicsPath p;
	float d = rad * 2;
	p.AddArc(r.X, r.Y, d, d, 180, 90); p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
	p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90); p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
	p.CloseFigure();
	Pen q(Color(c), w);
	REAL gap[] = {4, 3};
	q.SetDashPattern(gap, 2);
	G->DrawPath(&q, &p);
}
static const int NAME_SCF = 5800; // naming: daqui em diante, o nome de uma pasta de cenas
static void SceneDrop(int key, int to, int how, bool out)
{
	if (NvShut()) return;
	std::vector<int> seq = SceneSeq(true);
	int g;
	bool with;
	if (!GrabPlan(seq, SceneFold, key, to, how, out, g, with)) return;
	cfg.scOrd.clear();
	for (int i : seq) cfg.scOrd += (wchar_t)(L'a' + i);
	const wchar_t me = (wchar_t)(L'a' + max(0, key));
	const int was = key >= 0 ? SceneFold(key) : 0;
	auto leave = [&] { for (auto &f : cfg.scFold) f.in.erase(std::remove(f.in.begin(), f.in.end(), me), f.in.end()); };
	if (with) { leave(); cfg.scFold.push_back({std::wstring(1, (wchar_t)(L'a' + to)) + me, L"", false}); }
	else if (g >= 0 && g != was) { leave(); if (g) cfg.scFold[g - 1].in += me; }
	SceneTidy();
	SaveCfg();
	if (with) Say(L"Agrupadas numa pasta. O botão direito muda o nome.");
	else if (g > 0 && g != was) Say(L"Dentro da pasta.");
	else if (!g && was) Say(L"Fora da pasta.");
}
// Pelo menu, sem arrastar: d é -1 para cima e 1 para baixo.
static bool SceneCan(int i, int d) { const int n = SceneRowOf(i); return SceneFold(i) || (d < 0 ? n > 0 : n < (int)SceneRows().size() - 1); }
static void SceneStep(int i, int d)
{
	const auto v = SceneRows();
	const int n = SceneRowOf(i), f = SceneFold(i);
	if (f && !(n + d >= 0 && n + d < (int)v.size() && v[n + d].in == f)) { SceneDrop(i, -f, d < 0 ? 1 : 2, false); return; }
	if (n + d < 0 || n + d >= (int)v.size()) return;
	const int to = v[n + d].key;
	if (to < 0) { SceneDrop(i, to, d < 0 ? 1 : 2, false); return; }
	SceneDrop(i, v[n + d].in && v[n + d].in != f ? -v[n + d].in : to, d < 0 ? 1 : 2, false);
}
// A linha de uma pasta de cenas. Um clique abre e fecha.
static void SceneFolder(int f, RectF r, float rad, int size, DWORD fg, DWORD sub) // size: 0 pequena, 1 média, 2 grande
{
	const std::wstring id = L"cpas" + std::to_wstring(f);
	auto &q = cfg.scFold[f - 1];
	if (naming == NAME_SCF + f) { EditAt(E_NAME, size == 2 ? RectF(r.X, r.Y + (r.Height - 44) / 2, r.Width, 44) : r); return; }
	Hover(id, r, rad);
	const float at = Anim(id + L"~s", q.shut ? 0.f : 1.f, 260), dd = 2.4f - 4.8f * at, cx = r.GetRight() - 18, cy = r.Y + r.Height / 2;
	const std::wstring n = std::to_wstring(q.in.size());
	rawText = !q.name.empty();
	if (size == 2) {
		RectF th(r.X + 9, r.Y + (r.Height - 38) / 2, 56, 38);
		Fill(th, 9, Fade(M().raised, .7f));
		Icon(L"\uE8B7", th, 18, sub);
		Txt(SceneFoldName(f), RectF(r.X + 76, r.Y + r.Height / 2 - 19, r.Width - 108, 20), 15, SEMI, fg);
		rawText = false;
		const std::wstring t = Tr(L"{} cenas");
		Txt(t.substr(0, t.find(L"{}")) + n + t.substr(min(t.size(), t.find(L"{}") + 2)), RectF(r.X + 76, r.Y + r.Height / 2 + 1, r.Width - 108, 18), 13, REG, sub);
	} else {
		if (size) Icon(L"\uE8B7", RectF(r.X + 12, r.Y, 22, r.Height), 15, sub);
		Txt(SceneFoldName(f), RectF(r.X + (size ? 46 : 14), r.Y, r.Width - (size ? 74 : 40), r.Height), size ? 14.f : 12.f, SEMI, fg);
		rawText = false;
	}
	Pen pn(Color(sub), 1.6f);
	PointF pt[] = {{cx - 4, cy - dd}, {cx, cy + dd}, {cx + 4, cy - dd}};
	G->DrawLines(&pn, pt, 3);
	Ring(id, r, rad);
	Add(id, r, [f] { if (f <= (int)cfg.scFold.size()) cfg.scFold[f - 1].shut = !cfg.scFold[f - 1].shut; SaveCfg(); Redraw(); });
}
// O último lugar: criar uma cena, ou o campo do nome quando ela acaba de nascer.
static void NewSceneAt(RectF r, float rad)
{
	if ((naming >= 0 && naming < 100) || (naming >= 200 && naming < 204)) { EditAt(E_NAME, r); return; }
	Hover(L"cenanova", r, rad);
	if (!Lean()) Dashed(r, rad, M().faint);
	bool slim = r.Width < 120;
	float tw = TextW(slim ? L"Nova" : L"Nova cena", 14, SEMI), x = r.X + (r.Width - tw - 24) / 2;
	Icon(L"\uE710", RectF(x, r.Y, 16, r.Height), 13, M().soft);
	Txt(slim ? L"Nova" : L"Nova cena", RectF(x + 24, r.Y, tw + 4, r.Height), 14, SEMI, M().soft);
	Ring(L"cenanova", r, rad);
	Add(L"cenanova", r, SceneAsk);
}
// Cenas em pouco espaço: botões em duas colunas.
static void ScenesSmall(RectF L)
{
	Dye dye(L"p0");
	Panel(L);
	Txt(L"Cenas", RectF(L.X + 20, L.Y + 12, 160, 30), 20, SEMI, M().text);
	int cur = SceneCur();
	const auto rows = SceneRows();
	const int N = (int)rows.size();
	float w = (L.Width - 32) / 2;
	NewSceneAt(RectF(L.X + 12 + (N % 2) * (w + 8), L.Y + 52 + (N / 2) * 44, w, 38), 12);
	for (int n = 0; n < N; n++) {
		const int i = rows[n].key;
		RectF r(L.X + 12 + (n % 2) * (w + 8), L.Y + 52 + (n / 2) * 44, w, 38);
		if (i < 0) {
			const bool here = cfg.scFold[-i - 1].shut && SceneFold(cur) == -i;
			Fill(r, 12, here ? SelBg() : M().raised);
			SceneFolder(-i, r, 12, 0, here ? SelFg() : M().text, here ? SelFg() : M().soft);
			GrabPut(1, i, 0, r, L"cpas" + std::to_wstring(-i), true, !cfg.scFold[-i - 1].shut);
			GrabDim(1, i, r, 12);
			continue;
		}
		std::wstring id = L"cena" + std::to_wstring(i);
		Fill(r, 12, cur == i ? SelBg() : M().block);
		if (rows[n].in) Fill(RectF(r.X + 5, r.Y + 10, 2, 18), 1, cur == i ? SelFg() : M().faint);
		Hover(id, r, 12);
		Txt(SceneName(i), RectF(r.X + 20, r.Y, w - 28, 38), 12, SEMI, cur == i ? SelFg() : M().text, 1);
		Ring(id, r, 12);
		Add(id, r, [i] { PickScene(i); });
		SceneGrip(i, RectF(r.X, r.Y + 3, 22, 32));
		GrabPut(1, i, rows[n].in, r, id, true);
		GrabDim(1, i, r, 12);
	}
}
static float ScenesPanel(RectF L)
{
	Dye dye(L"p0");
	float lw = L.Width;
	const auto rows = SceneRows();
	int n = (int)rows.size(), cur = SceneCur();
	// Muitas cenas ou pouca altura: as linhas encolhem e, no fim, viram duas colunas.
	bool big = 58 + n * 66 + 50 + 190 <= L.Height;
	if (!big && 58 + n * 48 + 50 + 190 > L.Height) { ScenesSmall(L); return L.Y + 52 + (n / 2 + 1) * 44 + 8; }
	Panel(L);
	Title(L"Cenas", L.X + 20, L.Y + 12, 110);
	RoundIcon(L"trocab", RectF(L.GetRight() - 84, L.Y + 11, 32, 32), L"\uE8AB", [] { confTab = 10; Go(PG_CONF); });
	if (cfg.scHide && lw >= 250) RoundIcon(L"cenavolta", RectF(L.GetRight() - 124, L.Y + 11, 32, 32), L"\uED1A", MenuScenesBack);
	float step = big ? 66.f : 48.f, rh = step - 6, y0 = L.Y + 58, at = Anim(L"cenas~y", (float)SceneRowOf(cur));
	for (int i = 0; i < n; i++) { const float d = rows[i].in ? 14.f : 0.f; RowBg(RectF(L.X + 12 + d, y0 + i * step, lw - 24 - d, rh), big ? 16.f : 13.f); if (d) Fill(RectF(L.X + 17, y0 + i * step - 3, 2, step), 1, M().raised); }
	{ const float d = Anim(L"cenas~d", rows.empty() ? 0.f : rows[SceneRowOf(cur)].in ? 14.f : 0.f); Fill(RectF(L.X + 12 + d, y0 + at * step, lw - 24 - d, rh), big ? 16.f : 13.f, SelBg()); }
	for (int pos = 0; pos < n; pos++) {
		const int i = rows[pos].key;
		Rise up(pos);
		const float in = rows[pos].in ? 14.f : 0.f;
		RectF r(L.X + 12 + in, y0 + Anim(L"cenay" + std::to_wstring(i), (float)pos, 320) * step, lw - 24 - in, rh);
		if (i < 0) {
			const float v = cfg.scFold[-i - 1].shut && SceneFold(cur) == -i ? max(0.f, 1 - fabsf(at - pos)) : 0.f;
			SceneFolder(-i, r, big ? 16.f : 13.f, big ? 2 : 1, Mix(M().text, SelFg(), v), Mix(M().soft, SelFg(), v));
			GrabPut(1, i, 0, r, L"cpas" + std::to_wstring(-i), false, !cfg.scFold[-i - 1].shut);
			GrabDim(1, i, r, big ? 16.f : 13.f);
			continue;
		}
		bool s = cur == i;
		if (Bare(dragId) == L"ordc" + std::to_wstring(i)) Stroke(RectF(r.X + 1, r.Y + 1, r.Width - 2, r.Height - 2), 15, A().bg, 2);
		std::wstring id = L"cena" + std::to_wstring(i);
		Hover(id, r, 16);
		float v = max(0.f, 1 - fabsf(at - pos));
		DWORD fg = Mix(M().text, SelFg(), v), sub = Mix(M().soft, SelFg(), v);
		if (big) {
			RectF th(r.X + 9, r.Y + 11, 56, 38);
			Fill(th, 9, s ? (SelFg() & 0xFFFFFF) | 0x30000000 : M().raised);
			if (i == 0) Fill(RectF(th.X + 32, th.Y + 20, 19, 13), 3, sub);
			else Icon(i < 4 ? ic[i] : L"\uE734", th, 18, sub);
			Txt(SceneName(i), RectF(r.X + 76, r.Y + 11, r.Width - 84, 20), 15, SEMI, fg);
			Txt(cfg.two && SceneAir() == i ? L"No ar agora" : s ? cfg.two ? L"Na prévia" : L"No ar agora" : SceneSub(i), RectF(r.X + 76, r.Y + 31, r.Width - 84, 18), 13, REG, sub);
		} else {
			Icon(i == 0 ? L"\uE7F4" : i < 4 ? ic[i] : L"\uE734", RectF(r.X + 12, r.Y, 22, rh), 15, sub);
			Txt(SceneName(i), RectF(r.X + 46, r.Y, r.Width - 54, rh), 14, SEMI, fg);
		}
		if (cfg.two && SceneAir() == i) Fill(RectF(r.GetRight() - 20, r.GetBottom() - 20, 8, 8), 4, M().live);
		if (SceneShut(i)) Icon(L"\uE72E", RectF(r.GetRight() - 46, r.Y + r.Height / 2 - 9, 18, 18), 10, cur == i ? SelFg() : M().soft);
		Ring(id, r, 16);
		Add(id, r, [i] { PickScene(i); });
		SceneGrip(i, RectF(r.GetRight() - 28, r.Y + (big ? 14.f : 8.f), 28, r.Height - (big ? 28.f : 16.f)));
		GrabPut(1, i, rows[pos].in, r, id);
		GrabDim(1, i, r, big ? 16.f : 13.f);
	}
	NewSceneAt(RectF(L.X + 12, y0 + n * step, lw - 24, 42), 14);
	return y0 + n * step + 54;
}
// Cenas lado a lado, para o monitor em pé.
static void ScenesRow(RectF L)
{
	Dye dye(L"p0");
	Panel(L);
	Txt(L"Cenas", RectF(L.X + 20, L.Y + 12, 160, 30), 20, SEMI, M().text);
	int cur = SceneCur();
	const auto rows = SceneRows();
	int n = (int)rows.size();
	float w = (L.Width - 24 - n * 8) / (n + 1), y = L.Y + 52, ch = min(120.f, max(60.f, L.Height - 64)), cy = (ch - 60) / 2, at = Anim(L"cenas~x", (float)SceneRowOf(cur));
	for (int i = 0; i < n; i++) RowBg(RectF(L.X + 12 + i * (w + 8), y, w, ch), 16);
	Fill(RectF(L.X + 12 + at * (w + 8), y, w, ch), 16, SelBg());
	for (int pos = 0; pos < n; pos++) {
		const int i = rows[pos].key;
		RectF r(L.X + 12 + Anim(L"cenax" + std::to_wstring(i), (float)pos, 320) * (w + 8), y, w, ch);
		if (i < 0) {
			const float v = cfg.scFold[-i - 1].shut && SceneFold(cur) == -i ? max(0.f, 1 - fabsf(at - pos)) : 0.f;
			SceneFolder(-i, r, 16, 0, Mix(M().text, SelFg(), v), Mix(M().soft, SelFg(), v));
			GrabPut(1, i, 0, r, L"cpas" + std::to_wstring(-i), true, !cfg.scFold[-i - 1].shut);
			GrabDim(1, i, r, 16);
			continue;
		}
		if (rows[pos].in) Fill(RectF(r.X + 14, r.Y + 5, r.Width - 28, 2), 1, M().faint);
		std::wstring id = L"cena" + std::to_wstring(i);
		Hover(id, r, 16);
		float v = max(0.f, 1 - fabsf(at - pos));
		Txt(SceneName(i), RectF(r.X + 12, r.Y + cy + 11, w - 16, 20), w < 150 ? 13.f : 15.f, SEMI, Mix(M().text, SelFg(), v));
		Txt(cfg.two && SceneAir() == i ? L"No ar agora" : cur == i ? cfg.two ? L"Na prévia" : L"No ar agora" : SceneSub(i), RectF(r.X + 12, r.Y + cy + 31, w - 16, 18), w < 150 ? 12.f : 13.f, REG, Mix(M().soft, SelFg(), v));
		if (SceneShut(i)) Icon(L"\uE72E", RectF(r.GetRight() - 46, r.Y + r.Height / 2 - 9, 18, 18), 10, cur == i ? SelFg() : M().soft);
		Ring(id, r, 16);
		Add(id, r, [i] { PickScene(i); });
		SceneGrip(i, RectF(r.GetRight() - 26, r.Y + ch / 2 - 16, 26, 32));
		GrabPut(1, i, rows[pos].in, r, id, true);
		GrabDim(1, i, r, 16);
	}
	NewSceneAt(RectF(L.X + 12 + n * (w + 8), y, w, ch), 16);
}
static void MenuItem(int e, int k);
static void MenuGrp(int e);
static void MenuText(int e, int k);
static void SrcOpen(int k, bool toggle = true)
{
	if (NvShut()) return;
	if (page != PG_STUDIO) Go(PG_STUDIO);
	picker = 0;
	cfg.fold &= ~1;
	srcOpen = toggle && srcOpen == k ? 0 : k;
	if (srcOpen == 1) { devs[2] = Devices(2); devs[3] = Devices(3); }
	if (srcOpen == 2) devs[0] = Devices(0);
	Redraw();
}
// O que passar da área visível não aparece nem recebe clique.
static void HitClip(size_t from, RectF v)
{
	for (size_t i = from; i < hits.size();) {
		if (hits[i].r.IntersectsWith(v)) { hits[i].r.Intersect(v); i++; }
		else hits.erase(hits.begin() + i);
	}
}
static void SpotGrid(const std::wstring &id0, RectF r, DWORD back, int k);
static void MenuCam(int k);
static void ScreenPick(int w, const std::wstring &id)
{
	if (w == 2) cfg.monId = id;
	cfg.winId = w == 3 ? id : L"";
	cfg.screenOn = true;
	if (cfg.scene == 1) cfg.scene = 0;
	ApplyMonitor();
	SaveCfg();
	Say(w == 2 ? L"Mostrando o monitor." : L"Mostrando só essa janela.");
}
static void SceneLock()
{
	if (NvShut()) return;
	cfg.lockS ^= SceneBit();
	Say(SceneLocked() ? L"Trancado no lugar." : L"Solto para mover.");
	SaveCfg();
	Redraw();
}
static bool GrpSeen(int g);
static void GrabMark(int e, RectF r, const std::wstring &id)
{
	GrabPut(0, e, e < 0 ? 0 : GrpOf(e), r, id, false, e < 0 && GrpSeen(-e) && !(cfg.grpShut >> -e & 1));
	GrabDim(0, e, r, 12);
}
static void PieceDrop(int key, int to, int how, bool out)
{
	if (NvShut()) return;
	std::vector<int> seq(cfg.z.rbegin(), cfg.z.rend()); // na lista, em cima fica na frente
	int g;
	bool with;
	const int was = key >= 0 ? GrpOf(key) : 0;
	if (!GrabPlan(seq, GrpOf, key, to, how, out, g, with)) return;
	OrdSet(seq, key, with ? 0 : g); // sai do grupo de antes, para ele não vir junto
	if (with) { GrpJoin(key, to); Say(L"Agrupados. Agora eles andam juntos."); }
	else if (g > 0 && g != was) Say(L"Dentro da pasta. Agora elas andam juntas.");
	else if (!g && was) Say(L"Fora da pasta.");
	ApplyScene();
	SaveCfg();
}
static std::wstring ElName(int e)
{
	if (Item *t = e >= 10 ? ItemOf(e) : nullptr) return t->name;
	return e == 0 ? L"Webcam" : e == 1 ? L"Título da live" : e == 2 ? L"Contador ao vivo" : L"Chat na live";
}
static bool ElOn(int e);
static bool SceneBare(int i);
static void SceneHide(int i);
static void GrpShow(int g, bool on);
static bool SceneShut(int i) { return i != 3 && (cfg.lockS >> i & 1); }
static bool PanOn(int p);
// O que só o Intervalo tem, no fim da lista dele: o fundo, o microfone e as frases prontas.
static void PauseList(float x, float &y, float w)
{
	const bool roll = cfg.pauseScreen && cfg.screenOn;
	LineSwitch(L"plfun", RectF(x, y, w, 38), L"Tela rolando atrás", roll, [roll] { cfg.pauseScreen = !roll; if (!roll) cfg.screenOn = true; ApplyScene(); SaveCfg(); Redraw(); });
	y += 44;
	LineSwitch(L"plmic", RectF(x, y, w, 38), L"Microfone mudo na pausa", cfg.pauseMute, [] { cfg.pauseMute = !cfg.pauseMute; ApplyAudio(); SaveCfg(); Redraw(); });
	y += 44;
	const wchar_t *p[] = {L"Fui no banheiro, já volto!", L"Fui beber água, já volto!", L"Volto em 5 minutos", L"Já volto!"};
	for (int i = 0; i < 4; i++) {
		std::wstring s = Tr(p[i]);
		Choice(L"pl" + std::to_wstring(i), RectF(x, y, w, 38), s, cfg.pauseText == s, [s] { SetWindowTextW(edits[E_PAUSE], s.c_str()); });
		y += 44;
	}
	Button(L"plmais", RectF(x, y, w, 38), L"Mais ajustes", 0, [] { Go(PG_PAUSE); });
	y += 44;
}
// O título, o contador e o chat só ocupam a lista depois de entrar em uma cena. Antes disso, esperam no Adicionar.
static bool elSeen[4];
static bool &ElFlag(int e) { return e == 1 ? cfg.showTitle : e == 2 ? cfg.showClock : cfg.showChat; }
// Em qualquer cena, a webcam, a tela e os textos também podem sair de vez. Ligar de novo por qualquer lugar traz de volta.
static bool BaseGone(int e)
{
	const int bit = 1 << e;
	if (!(cfg.baseOff & bit)) return false;
	if (e == 0 ? CamShown() : e == 4 ? cfg.screenOn && cfg.scene != 1 : ElFlag(e)) { cfg.baseOff &= ~bit; return false; }
	return true;
}
static void BaseLeave(int e)
{
	if (NvShut()) return;
	if (e == 0) cfg.camOn = false;
	else if (e == 4) cfg.screenOn = false;
	else { ElFlag(e) = false; elSeen[e] = false; }
	cfg.baseOff |= 1 << e;
	if (e < 4) GrpLeave(e);
	srcOpen = 0;
	ApplyScene();
	SaveCfg();
	Say(L"Removido da cena.");
	Redraw();
}
static bool ElList(int e) { if (BaseGone(e)) return elSeen[e] = false; return elSeen[e] = elSeen[e] || ElFlag(e) || (!cfg.lean && e != 2); } // o contador só entra pelo Adicionar
static bool Listed(int e) // aparece na lista desta cena?
{
	if (Item *q = e >= 10 ? ItemOf(e) : nullptr) return !SndOnly(q->type) && (q->on || !q->out);
	return e == 0 ? !BaseGone(0) : e < 4 && ElList(e);
}
static bool GrpSeen(int g) { for (auto &q : cfg.grp) if (q.second == g && Listed(q.first)) return true; return false; }
static void Sources(RectF L, float y)
{
	const bool rest = SceneCur() == 3; // o Intervalo tem as camadas dele, mais a frase e o fundo
	float lw = L.Width;
	if (!rest) RoundIcon(L"trancac", RectF(L.GetRight() - 12 - (lw < 290 ? 32 : 100) - 38, y, 32, 32), SceneLocked() ? L"\uE72E" : L"\uE785", SceneLock, SceneLocked());
	{
		const float ex = L.GetRight() - 12 - (lw < 290 ? 32 : 100) - 76;
		const bool room = ex - 6 > L.X + 20 + TextW(L"Nesta cena", 15, SEMI);
		if (room) { const bool bare = SceneBare(SceneCur()); RoundIcon(L"olhotudo", RectF(ex, y, 32, 32), bare ? L"\uED1A" : L"\uE7B3", [] { SceneHide(SceneCur()); }); }
		Txt(L"Nesta cena", RectF(L.X + 20, y + 6, lw - (lw < 290 ? 108 : 176) - (room ? 38 : 0), 20), 15, SEMI, M().text);
		if (const float hx = L.X + 27 + TextW(L"Nesta cena", 15, SEMI); hx + 18 < ex - 2) Help(L"Nesta cena", hx, y + 17);
	}
	{
		const float bw = lw < 290 ? 32.f : 100.f;
		RectF b(L.GetRight() - 12 - bw, y, bw, 32);
		if (bw < 40) RoundIcon(L"addb", b, L"\uE710", [] { OpenPicker(3); });
		else {
			Fill(b, 99, M().raised);
			Hover(L"addb", b, 99);
			Icon(L"\uE710", RectF(b.X + 9, b.Y, 16, 32), 10, M().text);
			Txt(L"Adicionar", RectF(b.X + 28, b.Y, 70, 32), 13, SEMI, M().text);
			Ring(L"addb", b, 16);
			Add(L"addb", b, [] { OpenPicker(3); });
		}
	}
	y += 40;
	if (rest && !PanOn(HOST0 + 3)) { EditAt(E_PAUSE, RectF(L.X + 12, y, lw - 24, 42)); y += 48; } // com o painel Pausa na home, o campo já está lá
	RectF view(L.X + 4, y, lw - 8, max(1.f, L.GetBottom() - 8 - y));
	grabView = GrabWin(view);
	size_t from = hits.size();
	Region was;
	G->GetClip(&was);
	G->SetClip(view, CombineModeIntersect);
	const float x0 = L.X + 12, w0 = lw - 24, top = y;
	float x = x0, w = w0;
	const float srcAt = Glide(L"cena", srcOff);
	y -= srcAt;
	bool shotRow = false;
	auto row = [&](const std::wstring &id, const wchar_t *icon, const std::wstring &t, bool on, std::function<void()> fn, std::function<void()> open = nullptr, const std::wstring &sub = L"") {
		int e = id == L"fCam" ? 0 : id.compare(0, 2, L"it") == 0 ? _wtoi(id.c_str() + 2) : -1;
		const int who = id == L"fTit" ? 1 : id == L"fCont" ? 2 : id == L"fChat" ? 3 : e;
		Item *mine = e >= 10 ? ItemOf(e) : nullptr;
		if (y + 38 > view.Y && y < view.GetBottom()) {
			if (e >= 10 && naming == 1000 + e) EditAt(E_NAME, RectF(x, y, w, 38));
			else {
				lockAt = shotRow ? E_SHOT : e >= 0 && !(mine && SndOnly(mine->type)) ? e : -1;
				gripAt = who >= 0 && !(mine && SndOnly(mine->type)) ? who : NOGRIP;
				Eye(id, RectF(x, y, w, 38), icon, t, on, fn, open, sub);
				lockAt = -1;
				gripAt = NOGRIP;
			}
		}
		y += 44;
	};
	// A parte que abre para baixo: cresce com uma curva suave e as linhas entram uma depois da outra.
	auto drop = [&](int k, float full, std::function<void(float, std::function<float(int)>)> fn) {
		float t = Anim(L"abre" + std::to_wstring(k), srcOpen == k ? 1.f : 0.f, 420);
		if (t < .004f) return;
		Region keep;
		G->GetClip(&keep);
		RectF in(x, y - 2, w, (full + 4) * t);
		G->SetClip(in, CombineModeIntersect);
		Fill(RectF(x, y - 2, w, full), 12, Fade(M().block, .55f));
		size_t h0 = hits.size();
		fn(y + 4 - (1 - t) * 14, [t](int i) { return min(1.f, max(0.f, t * 1.9f - i * .09f)); });
		HitClip(h0, in);
		if (srcOpen != k) hits.erase(hits.begin() + h0, hits.end());
		G->SetClip(&keep);
		y += (full + 6) * t;
	};
	auto opt = [&](const std::wstring &id, float yy, const wchar_t *icon, const std::wstring &t, bool sel, float a, std::function<void()> fn, const std::wstring &sub = L"") {
		RectF r(x + 6, yy, w - 12, sub.empty() ? 34.f : 42.f);
		float dx = (1 - a) * 12;
		if (sel) Fill(r, 10, Fade(A().bg, a));
		Hover(id, r, 10);
		DWORD c = sel ? A().fg : M().text;
		Icon(icon, RectF(r.X + 8 - dx, r.Y, 20, r.Height), 13, Fade(c, a));
		if (sub.empty()) Txt(t, RectF(r.X + 34 - dx, r.Y, r.Width - 40, 34), 13, SEMI, Fade(c, a));
		else {
			Txt(t, RectF(r.X + 34 - dx, r.Y + 5, r.Width - 40, 17), 13, SEMI, Fade(c, a));
			Txt(sub, RectF(r.X + 34 - dx, r.Y + 22, r.Width - 40, 15), 11, REG, Fade(sel ? c : M().soft, a));
		}
		Ring(id, r, 10);
		Add(id, r, fn);
	};
	// A lista mostra as camadas: o que está em cima fica na frente. A tela é sempre o fundo; os sons vêm por último.
	auto item = [&](int id) {
		const Item *q0 = ItemOf(id);
		if (!q0) return;
		const bool rests = q0->type == IT_NOW && q0->on && !MusicSeen(q0->data); // música pausada: o olhinho fecha até ela voltar
		row(L"it" + std::to_wstring(id), KINDS[q0->type].icon, q0->name, q0->on && !rests, [id] {
			if (Item *q = ItemOf(id)) q->on = !q->on;
			ApplyScene();
			SaveCfg();
			Redraw();
		}, [id] { MenuItem(id, cfg.view == 1); }, rests ? L"Pausada" : L"");
	};
	auto folder = [&](int gr, bool on, bool none) {
		if (y + 38 > view.Y && y < view.GetBottom()) {
			if (naming == NAME_FOLD + gr) EditAt(E_NAME, RectF(x, y, w, 38));
			else {
				gripAt = -gr;
				Eye(L"gru" + std::to_wstring(gr), RectF(x, y, w, 38), L"\uE8B7", FolderText(gr), on, [gr, on] { GrpShow(gr, !on); }, [gr] { cfg.grpShut ^= 1 << gr; SaveCfg(); Redraw(); }, none ? L"Arraste para cá" : L"");
				gripAt = NOGRIP;
			}
		}
		y += 44;
	};
	for (int g = 1; g < (int)cfg.grpName.size(); g++) if (!GrpSeen(g)) folder(g, false, true);
	const std::vector<int> order = cfg.z;
	std::vector<int> low; // o fundo animado fica atrás da tela: na lista, vem depois dela
	int inGrp = 0;
	for (size_t i = order.size(); i--;) {
	if (Item *q = order[i] >= 10 ? ItemOf(order[i]) : nullptr) if (q->out && !q->on && !SndOnly(q->type)) continue; // é de outra cena
	const int gr = Listed(order[i]) ? GrpOf(order[i]) : 0;
	if (Item *q = order[i] >= 10 && !gr && !rest && !BaseGone(4) ? ItemOf(order[i]) : nullptr; q && q->type == IT_ART && q->data.compare(0, 4, L"k=5|") == 0) { low.push_back(order[i]); continue; }
	x = x0; w = w0;
	if (gr) {
		if (gr != inGrp) {
			// A pastinha: move, esconde e abre o grupo inteiro.
			bool on = false;
			for (auto &q : cfg.grp) on |= q.second == gr && ElOn(q.first);
			folder(gr, on, false);
		}
		inGrp = gr;
		if (cfg.grpShut >> gr & 1) continue;
		Fill(RectF(x + 8, y - 3, 2, 44), 1, M().raised);
		x += 16; w -= 16;
	} else inGrp = 0;
	switch (order[i]) {
	case 0: {
		if (BaseGone(0)) break;
		row(L"fCam", L"\uE714", L"Webcam", CamShown(), CamToggle, [] { SrcOpen(2); }, SourceName(0));
		{
			int nc = (int)devs[0].size();
			drop(2, 8 + (nc + 6) * 36.f + 108 + (SplitOn() ? 60 : 98), [&](float yy, std::function<float(int)> a) {
				int n = 0;
				for (int i = 0; i < nc; i++, yy += 36) {
					std::wstring id = devs[0][i].id;
					opt(L"dc" + std::to_wstring(i), yy, L"\uE714", devs[0][i].name, cfg.camId == id || (cfg.camId.empty() && !i), a(n++), [id] {
						cfg.camId = id;
						ApplyCamera();
						if (!CamShown()) CamToggle();
						SaveCfg();
						Say(L"Webcam trocada.");
					});
				}
				opt(L"dac", yy, L"\uE710", L"Adicionar outra", false, a(n++), [] { AddStart(IT_CAM); }); yy += 36;
				opt(L"dff", yy, L"\uE8A9", L"Formato e tamanho", false, a(n++), [] { camTab = 0; Go(PG_CAM); }); yy += 36;
				opt(L"dfc", yy, L"\uE71C", L"Filtros", false, a(n++), [] { camTab = 1; Go(PG_CAM); }); yy += 36;
				opt(L"dgru", yy, L"\uE71B", L"Agrupar com", GrpOf(0) != 0, a(n++), [] { MenuGrp(0); }); yy += 36;
				opt(L"dtir", yy, L"\uE74D", L"Remover da cena", false, a(n++), [] { BaseLeave(0); }); yy += 36;
				opt(L"dmir", yy, L"\uE895", L"Espelhar", cfg.mirror, a(n++), [] { cfg.mirror = !cfg.mirror; ApplyScene(); SaveCfg(); Redraw(); });
				yy += 40;
				Label(L"Versão horizontal", x + 12, yy, w - 24);
				SpotGrid(L"lugar", RectF(x + 10, yy + 22, w - 20, 70), M().raised, 0);
				yy += 98;
				Label(L"Versão vertical", x + 12, yy, w - 24);
				if (SplitOn()) opt(L"denqp", yy + 20, L"\uE7A8", L"Enquadrar", false, a(n++), FrameStart);
				else SpotGrid(L"lugarp", RectF(x + 10, yy + 22, w - 20, 70), M().raised, 1);
			});
		}
		break;
	}
	case 1:
		if (ElList(1)) row(L"fTit", L"\uE8D2", L"Título da live", cfg.showTitle, [] { cfg.showTitle = !cfg.showTitle; ApplyScene(); Redraw(); }, [] { MenuText(1, cfg.view == 1); });
		break;
	case 2:
		if (ElList(2)) row(L"fCont", L"\uE916", L"Contador ao vivo", cfg.showClock, [] { cfg.showClock = !cfg.showClock; ApplyScene(); Redraw(); }, [] { MenuText(2, cfg.view == 1); });
		break;
	case 3:
		if (ElList(3)) row(L"fChat", L"\uE8BD", L"Chat na live", cfg.showChat, [] {
			cfg.showChat = !cfg.showChat;
			ApplyScene();
			if (cfg.showChat && ChatState() != 2) Say(L"Escreva o canal da Twitch no Chat para as mensagens aparecerem na live.");
			else Redraw();
		}, [] { MenuText(3, cfg.view == 1); });
		break;
	default: if (Item *t = ItemOf(order[i]); t && !SndOnly(t->type)) item(order[i]);
	}
	}
	x = x0; w = w0;
	if (rest) PauseList(x, y, w);
	else if (!BaseGone(4)) { shotRow = true; row(L"fTela", L"\uE7F4", cfg.winId.empty() ? L"Tela" : L"Janela", cfg.screenOn && cfg.scene != 1, [] {
		cfg.screenOn = !(cfg.screenOn && cfg.scene != 1);
		if (cfg.screenOn && cfg.scene == 1) cfg.scene = 0;
		ApplyScene();
		Redraw();
	}, [] { SrcOpen(1); }, SourceName(2)); shotRow = false; }
	if (!rest) {
		int nm_ = (int)devs[2].size(), nw = min(12, (int)devs[3].size());
		drop(1, 8 + (nm_ + nw) * 44.f + 9 * 36.f, [&](float yy, std::function<float(int)> a) {
			int n = 0;
			for (int i = 0; i < nm_; i++, yy += 44) {
				std::wstring id = devs[2][i].id, n1 = devs[2][i].name;
				// "MONITOR: 1920x1080" vira duas linhas.
				size_t c = n1.find(L": ");
				std::wstring n2 = c == std::wstring::npos ? L"Monitor" : n1.substr(c + 2);
				n1 = n1.substr(0, c);
				opt(L"dm" + std::to_wstring(i), yy, L"\uE7F4", n1, cfg.winId.empty() && (cfg.monId == id || (cfg.monId.empty() && !i)), a(n++), [id] { ScreenPick(2, id); }, n2);
			}
			for (int i = 0; i < nw; i++, yy += 44) {
				std::wstring id = devs[3][i].id, app = id.substr(id.rfind(L':') + 1);
				app = app.substr(0, app.rfind(L'.'));
				if (!app.empty()) app[0] = (wchar_t)towupper(app[0]);
				opt(L"dj" + std::to_wstring(i), yy, L"\uE737", app, cfg.winId == id, a(n++), [id] { ScreenPick(3, id); }, devs[3][i].name);
			}
			struct Q { const wchar_t *id, *ic, *t; bool on; std::function<void()> f; };
			for (const Q &q : {Q{L"dam", L"\uE710", L"Adicionar outra tela", false, [] { AddStart(IT_MON); }}, Q{L"daj", L"\uE710", L"Adicionar outra janela", false, [] { AddStart(IT_WIN); }},
					   Q{L"denq", L"\uE7A8", L"Enquadrar a tela", false, FrameStart},
					   Q{L"dfill", L"\uE740", L"Preencher sem faixas", cfg.fillScreen, [] { cfg.fillScreen = !cfg.fillScreen; ApplyScene(); SaveCfg(); Redraw(); }},
					   Q{L"dmouse", L"\uE7C9", L"Mostrar o mouse", cfg.cursor, [] { cfg.cursor = !cfg.cursor; ApplyMonitor(); SaveCfg(); Redraw(); }},
					   Q{L"dhide", L"\uED1A", L"Esconder este app", cfg.hideApp, [] { HideApp(!cfg.hideApp); }},
					   Q{L"dftela", L"\uE71C", L"Filtros da tela", false, [] { FxOpen(-3); }},
					   Q{L"dgrava", L"\uE7C8", L"Gravar no PC", OutState(O_REC) != 0, ToggleRec}}) {
				opt(q.id, yy, q.ic, q.t, q.on, a(n++), q.f);
				yy += 36;
			}
			opt(L"dtirt", yy, L"\uE74D", L"Remover da cena", false, a(n++), [] { BaseLeave(4); });
		});
	}
	for (int e : low) item(e);
	for (int i = (int)cfg.items.size() - 1; i >= 0; i--) if (SndOnly(cfg.items[i].type)) item(cfg.items[i].id);
	G->SetClip(&was);
	HitClip(from, view);
	float all = y + srcAt - top - 6;
	srcMax = max(0, (int)ceilf(all - view.Height));
	if (srcOff > srcMax) { srcOff = srcMax; moving = true; }
	if (srcMax) Veil(view, srcAt > 1, srcAt < srcMax - 1);
	if (srcMax) Roll(L"cena", RectF(L.GetRight() - 7, view.Y + 4, 4, view.Height - 8), srcOff / (float)srcMax, view.Height / all, [](float f) { srcOff = (int)(f * srcMax + .5f); });
}
static bool SndGone() // tem algum som escondido do painel?
{
	if (cfg.hideMic || cfg.hidePc) return true;
	if (AppsOn()) { if (cfg.winHide) return true; for (auto &a : cfg.apps) if (a.hide) return true; }
	for (auto &t : cfg.items) if (ItSound(t.type) && t.hide) return true;
	return false;
}
static void MenuSndBack();
static float headPad; // espaço da seta de recolher no cabeçalho
static bool sndTwo; // deitado e estreito: dois sons, um embaixo do outro
static bool duckIcon; // sem largura para o nome, a chave de abaixar vira um botão redondo
static void SoundPanel(RectF S)
{
	Dye dye(L"p1");
	float half = S.Width, sh = S.Height;
	if (fabsf(sndW - half) > .5f) { sndW = half; moving = true; }
	Panel(S);
	Txt(L"Som", RectF(S.X + 20, S.Y + 12, 60, 30), 20, SEMI, M().text);
	const bool gone = SndGone();
	const float name = S.X + 20 + TextW(L"Som", 20, SEMI), sw = SndSegW();
	float hx = S.GetRight() - 12 - headPad;
	RoundIcon(L"sadd", RectF(hx - 32, S.Y + 11, 32, 32), L"\uE710", MenuAddSound);
	hx -= 44;
	if (gone) { RoundIcon(L"svolta", RectF(hx - 32, S.Y + 11, 32, 32), L"\uED1A", MenuSndBack); hx -= 40; }
	const bool wide = hx - sw - 44 > name + 8;
	if (wide) { Seg(L"somp", RectF(hx - sw, S.Y + 11, sw, 32), {L"Vertical", L"Horizontal"}, cfg.soundUp ? 0 : 1, [](int i) { cfg.soundUp = i == 0; Redraw(); }); hx -= sw + 12; }
	else { 
		// Três controles em pé ou deitados, como estão agora.
		RoundIcon(L"somg", RectF(hx - 32, S.Y + 11, 32, 32), L"", [] { cfg.soundUp = !cfg.soundUp; SaveCfg(); Redraw(); });
		Pen pn(Color(M().text), 1.6f);
		pn.SetStartCap(LineCapRound); pn.SetEndCap(LineCapRound);
		SolidBrush kb(Color(M().text));
		const float mx = hx - 16, my = S.Y + 27, kn[] = {-2.5f, 2.5f, -.5f};
		for (int i = 0; i < 3; i++) {
			const float o = (i - 1) * 5.5f;
			if (cfg.soundUp) G->DrawLine(&pn, mx + o, my - 6, mx + o, my + 6); else G->DrawLine(&pn, mx - 6, my + o, mx + 6, my + o);
			G->FillEllipse(&kb, (cfg.soundUp ? mx + o : mx + kn[i]) - 2.2f, (cfg.soundUp ? my + kn[i] : my + o) - 2.2f, 4.4f, 4.4f);
		}
		hx -= 40;
	}
	// Abaixar quando falo: sempre aqui em cima. Com largura, tem nome e chave; apertado, é um botão redondo.
	const wchar_t *dt = L"Abaixar quando falo";
	const float dw = TextW(dt, 14, SEMI) + 68 + HelpW(dt);
	auto flip = [] { cfg.duck = !cfg.duck; ApplyAudio(); SaveCfg(); Redraw(); };
	duckIcon = hx - dw - 8 < name + 40;
	if (!duckIcon) {
		const RectF dk(hx - 8 - dw, S.Y + 7, dw, 40);
		Txt(dt, RectF(dk.X + 8, dk.Y, dk.Width - 60 - HelpW(dt), 40), 14, SEMI, M().text);
		Switch(L"duck", RectF(dk.X, dk.Y, dk.Width - 4, 40), cfg.duck);
		Ring(L"duck", dk, 12);
		Add(L"duck", dk, flip);
		Help(dt, dk.X + 18 + TextW(dt, 14, SEMI), dk.Y + 20);
		hx = dk.X;
	} else {
		// O microfone conta que é a fala que abaixa; sem lugar para os dois, fica só o alto-falante.
		const bool both = hx - 54 > name + 8;
		const RectF q(hx - (both ? 54 : 32), S.Y + 11, both ? 54.f : 32.f, 32);
		Shrink z(L"duck", q);
		const float v = Bloom(L"duck", q, 99, cfg.duck, A().bg, M().raised);
		Hover(L"duck", q, 99);
		// Um alto-falante e a setinha para baixo.
		const DWORD c = Mix(M().text, A().fg, v);
		if (both) Icon(L"\uE720", RectF(q.X + 7, q.Y, 16, 32), 14, c);
		const float sx = q.GetRight() - 32;
		Icon(L"\uE992", RectF(sx - 3, q.Y, 32, 32), 14, c);
		Pen pn(Color(c), 1.6f);
		pn.SetStartCap(LineCapRound); pn.SetEndCap(LineCapRound); pn.SetLineJoin(LineJoinRound);
		const float ax = sx + 23.5f, ay = q.Y + 16;
		G->DrawLine(&pn, ax, ay - 4.5f, ax, ay + 4.5f);
		PointF pt[] = {{ax - 3, ay + 1.5f}, {ax, ay + 4.5f}, {ax + 3, ay + 1.5f}};
		G->DrawLines(&pn, pt, 3);
		Ring(L"duck", q, 16);
		Add(L"duck", q, flip);
		hx = q.X;
	}
	if (hx > name + 40) Help(L"Som", name + 10, S.Y + 28);
	const bool two = !tallOn && !cfg.soundUp && Snds().size() > 1 && SndCols(half - 24, (int)Snds().size()) == 1;
	if (two != sndTwo) { sndTwo = two; moving = true; }
	SoundList(RectF(S.X + 12, S.Y + 54, half - 24, sh - 66), cfg.soundUp);

}
static void TitleSend();
static void GameFind();
static RectF gameR;
static void TitleCopy(bool game);
static float titH = 164; // altura do título com os dois campos
static void TitlePanel(RectF T)
{
	Dye dye(L"p2");
	float half = T.Width;
	Panel(T);
	Txt(L"Título da live", RectF(T.X + 20, T.Y + 12, half - 40, 30), 20, SEMI, M().text);
	const float hw = TextW(L"Título da live", 20, SEMI), room = half - headPad - 12 - 20 - hw;
	// Sem lugar para todas, ficam as que estão ligadas.
	std::vector<int> tabs{0};
	for (int pass = 0; pass < 2; pass++) {
		tabs.resize(1);
		for (int i = 0; i < P_OTHER; i++) if (!cfg.platHide[i] && ((!pass && !cfg.lean) || cfg.plat[i] || titOf == i + 1)) tabs.push_back(i + 1);
		if (tabs.size() * 34.f - 4 <= half - 24) break;
	}
	if (cfg.lean && !titOf && tabs.size() < 3) tabs.clear(); // com uma só, o título já é o dela
	const float cw = tabs.size() * 34.f - 4, tabStep = min(34.f, (half - 24 + 4) / max((size_t)1, tabs.size()));
	const bool up = room > cw + 8; // cabe ao lado do nome?
	if (room - (up ? cw + 8 : 0) > 40) Help(L"Título da live", T.X + 30 + hw, T.Y + 28);
	float tx = T.X + 12, tw = half - 24, ty = T.Y + (up ? 54 : 48);
	const float fh = up ? 42.f : 40.f, st_ = up ? (Lean() ? 52.f : 48.f) : 44.f; // com os logos embaixo do nome, tudo fica um pouco mais junto
	// O globo é o geral; cada logo abre o título e o jogo só daquela plataforma.
	for (int nth = 0; nth < (int)tabs.size(); nth++) {
		const int k = tabs[nth];
		const std::wstring id = L"titp" + std::to_wstring(k);
		const RectF c((up ? T.GetRight() - headPad - 12 - cw : tx) + nth * tabStep, up ? T.Y + 12 : ty, 30, 30);
		if (!k) { Fill(c, 10, M().raised); Icon(L"\uE774", c, 16, titOf ? M().soft : M().text); }
		else PlatformBadge(k - 1, c.X + 4, c.Y + 4, 22);
		Hover(id, c, 10);
		if (titOf == k) Stroke(c, 10, A().bg, 2);
		if (k && (!cfg.titleP[k - 1].empty() || !cfg.gameP[k - 1].empty())) { Fill(RectF(c.X + 21, c.Y - 1, 10, 10), 5, M().panel); Fill(RectF(c.X + 23, c.Y + 1, 6, 6), 3, A().bg); }
		Ring(id, c, 10);
		Add(id, c, [k] { if (GetFocus() != wnd) SetFocus(wnd); TitTab(k); });
	}
	if (!up) ty += 35;
	// Com a Twitch ligada, o título e o jogo mudam lá na hora, até ao vivo: Enter ou o botão do lado.
	// Nas outras, o botão copia e abre o site da plataforma.
	const bool site = titOf > 1, tv = site || titOf == 1 || cfg.plat[P_TWITCH];
	EditAt(E_TITLE, RectF(tx, ty, tv ? tw - 50 : tw, fh));
	if (tv) RoundIcon(L"titvai", RectF(tx + tw - 42, ty + (fh - 42) / 2, 42, 42), site ? L"\uE8C8" : L"\uE724", TitleSend);
	ty += st_;
	gameR = RectF(tx, ty, tv ? tw - 50 : tw, fh);
	EditAt(E_GAME, gameR);
	if (tv) RoundIcon(L"jogovai", RectF(tx + tw - 42, ty + (fh - 42) / 2, 42, 42), site ? L"\uE8C8" : L"\uE721", GameFind);
	ty += st_;
	// Só título e jogo: mostrar na live e a qualidade ficam no botão direito, na cena e em Transmitir.
	const float high = ty - st_ + fh + 14 - T.Y;
	if (fabsf(titH - high) > .5f) { titH = high; moving = true; }
}
// "Pegar minha chave": abre o site da plataforma. Só enquanto espera, o app olha o que você copia e guarda a chave.
static int grabKey = -1;
static bool grabSrv, grabGot; // o servidor e a chave que a pessoa já copiou nesta espera
static ULONGLONG grabAt;
static bool GrabOn(int i) { return i >= 0 && grabKey == i && GetTickCount64() - grabAt < 300000; } // o botão mostra a espera enquanto ela dura: o app nunca olha o que você copia sem avisar
static void GrabKey(int i)
{
	static const wchar_t *URL[] = {L"https://dashboard.twitch.tv/settings/stream", L"https://www.youtube.com/live_dashboard", L"https://dashboard.kick.com/channel/stream", L"https://livecenter.tiktok.com/producer", L"https://www.instagram.com/", L"https://www.facebook.com/live/producer", L"https://www.kwai.com/", L"https://studio.x.com/", L"https://www.linkedin.com/events-admin/?ownerType=member", nullptr};
	if (!URL[i]) return;
	// A chave destas não tem um desenho certo: pegar sozinho poderia guardar outra coisa que a pessoa copiou.
	const bool own = i > P_FACE;
	grabKey = own ? -1 : i;
	grabSrv = grabGot = false;
	grabAt = GetTickCount64();
	if (!testing) ShellExecuteW(wnd, L"open", URL[i], nullptr, nullptr, SW_SHOWNORMAL);
	Say(own ? L"No site, copie o servidor e a chave. Depois, cole os dois aqui." : i == P_INSTA ? L"No Instagram, clique em Criar e em Vídeo ao vivo. Depois copie o servidor e a chave." : i < P_KICK ? L"No site, clique em copiar a chave. Ela entra aqui sozinha." : L"No site, copie o servidor e depois a chave. Eles entram aqui sozinhos.");
}
// Entra ou sai da Twitch. Enquanto espera a autorização no navegador, clicar de novo cancela.
static bool TwBusy() { return TwState() == TW_OPEN || TwState() == TW_WAIT; }
static void TwFaceGot(const std::string &pic);
static void BotJob(const TwJob &j);
static void ChatModePend(bool ok);
static bool chatChan; // trocando de canal
static std::wstring chatOn; // o canal que está aberto no chat
static void ChatGo() { chatChan = false; chatOn = cfg.channel; ChatConnect(cfg.channel, wnd); }
// Sem canal escrito, abre o chat da conta da Twitch. Quem apagou o canal de propósito continua sem ele.
static void ChatAuto()
{
	if (!cfg.channel.empty() || cfg.chanOff || cfg.twUser.empty()) return;
	std::wstring c = cfg.twUser;
	for (wchar_t &q : c) { if (q > 127 || !(iswalnum(q) || q == L'_')) return; q = towlower(q); }
	cfg.channel = c;
	SetWindowTextW(edits[E_CHAN], c.c_str());
	ChatGo();
	SaveCfg();
}
static void BotGot(const TwResult &r);
static void BotLeft();
static void BotPage(float x, float &y, float w);
static void BotGo();
static void BotDone();
static bool botWaits;
static bool twEnter; // a pessoa pediu para entrar com a conta: só aí a autorização troca a chave da live que já está aqui
static std::wstring twLive; // a chave foi trocada na mão no meio da live: esta é a de antes, que continua no ar até a live acabar
// A chave da Twitch leva o número da conta: live_<número>_... Diz se ela é de outra conta, e não da que foi autorizada.
// Vazia, pela metade ou em outro formato, não dá para saber: fica tudo como está.
static bool TwOther(const std::wstring &key, const std::wstring &pass)
{
	const size_t a = key.find(L"live_"), b = a == key.npos ? a : key.find_first_not_of(L"0123456789", a + 5);
	return b != key.npos && b > a + 5 && key[b] == L'_' && !pass.empty() && key.compare(a + 5, b - a - 5, pass, 0, pass.find(L'\n'));
}
// Esquece a conta da Twitch aqui e cancela a autorização lá.
static void TwitchOff()
{
	if (cfg.twUser.empty() && cfg.twPass.empty()) return;
	cfg.twUser.clear();
	TwLeave(cfg.twPass);
	TwFaceGot("");
	cfg.twPass.clear();
	BotLeft();
}
static void TwitchLogin()
{
	const bool in = !cfg.twUser.empty() && !cfg.twPass.empty(); // só o nome, sem a autorização, ainda não é estar dentro
	if (OutState(P_TWITCH) && (in || cfg.twUser.empty())) { Say(L"Encerre a live para mudar isso."); return; }
	if (TwBusy()) { TwStop(); Say(L"Entrada cancelada."); return; }
	if (in) {
		TwitchOff();
		SetWindowTextW(edits[E_KEY0 + P_TWITCH], L"");
		SaveCfg();
		Say(L"Você saiu da Twitch.");
		return;
	}
	twEnter = !OutState(P_TWITCH); // ao vivo, a autorização vem e a chave que está no ar não muda
	botWaits = false; // o pedido do bot que ela cancelou antes não conta mais
	TwStart(wnd);
	Redraw();
}
// Título e jogo na Twitch. Sem autorização (ou vencida), abre o navegador e termina o pedido quando voltar.
static TwJob twWant;
static bool twWaits;
static double voiceWait = -1e9; // pedido de voz esperando a Twitch
static void TwDo(const TwJob &j)
{
	TwJob q = j;
	q.pass = cfg.twPass;
	if (q.pass.empty()) {
		twWant = q;
		twWaits = true;
		if (!TwBusy()) { twEnter = false; TwStart(wnd); }
		Say(L"Autorize a Twitch no navegador para trocar o título e o jogo.");
		return;
	}
	TwAsk(wnd, q);
}
static void TitleSend()
{
	SaveCfg();
	if (titOf > 1) { TitleCopy(false); return; }
	if (!titOf && !cfg.plat[P_TWITCH]) return;
	if (!titOf && !cfg.titleP[P_TWITCH].empty()) { Say(L"Título geral guardado. A Twitch continua com o título dela."); return; }
	std::wstring t = TitFor(P_TWITCH);
	while (!t.empty() && iswspace(t.back())) t.pop_back();
	if (t.empty()) return;
	TwJob j;
	j.kind = TW_SEND;
	j.title = t.substr(0, 140); // o máximo da Twitch
	TwDo(j);
}
static void GameFind()
{
	SaveCfg();
	if (titOf > 1) { TitleCopy(true); return; }
	if (!titOf && !cfg.plat[P_TWITCH]) return;
	if (!titOf && !cfg.gameP[P_TWITCH].empty()) { Say(L"Jogo geral guardado. A Twitch continua com o jogo dela."); return; }
	TwJob j;
	j.kind = TW_FIND;
	j.only = titOf == 1;
	j.game = GameFor(P_TWITCH);
	if (j.game.empty()) { SetFocus(edits[E_GAME]); return; }
	TwDo(j);
}
static void GameMenu(const TwJob &j);
static void DashGot(int view, int fol);
static void TwFaceAsk() { TwJob j; j.kind = TW_FACE; j.pass = cfg.twPass; TwAsk(wnd, j); }
static void VoiceTalk(const std::wstring &t);
static void OnTwJobDo(TwJob *p);
static void ChatModeGot(const TwJob &j);
// Pedido feito por voz: quando a Twitch responde, a Simone também responde.
static void OnTwJob(TwJob *p)
{
	const bool mine = Now() - voiceWait < 15000 && (p->kind == TW_SEND || p->kind == TW_FIND);
	const std::wstring was = toast;
	OnTwJobDo(p);
	if (mine && toast != was && Now() - voiceWait >= 15000) VoiceTalk(toast);
}
static void OnTwJobDo(TwJob *p)
{
	TwJob j = *p;
	delete p;
	if (cfg.twPass.empty() || (cfg.twPass != j.ask && cfg.twPass != j.was && cfg.twPass != j.pass)) return; // saiu da conta no meio, entrou em outra ou já autorizou de novo
	if (cfg.twPass != j.pass) { cfg.twPass = j.pass; SaveCfg(); }
	if (j.kind == TW_SAY || j.kind == TW_DEL) { BotJob(j); return; }
	if (j.kind == TW_MODE) { ChatModeGot(j); return; }
	if (j.kind == TW_NOW && j.code == 200) { DashGot(j.view, j.fol); return; }
	if (j.kind == TW_FACE && j.code != 401) { if (!j.pic.empty()) TwFaceGot(j.pic); return; }
	if (j.code == 401) {
		cfg.twPass.clear();
		if (!twLive.empty()) cfg.twUser.clear(); // a chave já foi trocada na mão: sem autorização, o nome não diz de quem ela é
		SaveCfg();
		if (j.kind != TW_READ && j.kind != TW_NOW && j.kind != TW_FACE) TwDo(j);
		return;
	}
	if (j.code != 200 && j.code != 204) { if (j.kind != TW_READ && j.kind != TW_NOW) Say(L"A Twitch não deixou trocar. Tente de novo.", true); return; }
	const bool byVoice = Now() - voiceWait < 15000;
	if (j.kind == TW_SEND || (j.kind == TW_FIND && j.found.empty())) voiceWait = -1e9;
	if (j.kind == TW_READ) {
		if (GetFocus() != edits[E_GAME] && !j.game.empty()) (cfg.gameP[P_TWITCH].empty() ? cfg.game : cfg.gameP[P_TWITCH]) = j.game;
		if (cfg.title.empty() && GetFocus() != edits[E_TITLE]) { cfg.title = j.title; ApplyScene(); }
		TitSync();
		Redraw();
	} else if (j.kind == TW_SEND) {
		if (j.gameId.empty()) Say(L"Título trocado na Twitch.");
		else { (j.only ? cfg.gameP[P_TWITCH] : cfg.game) = j.game; TitSync(); SaveCfg(); Say(L"Jogo trocado na Twitch: " + j.game); }
		Redraw();
	} else if (j.found.empty()) Say(L"Nenhum jogo com esse nome.", true);
	else if (byVoice) {
		// O nome igual primeiro; senão, o primeiro que a Twitch trouxe.
		size_t at = 0;
		for (size_t i = j.found.size(); i--;) if (!_wcsicmp(j.found[i].second.c_str(), j.game.c_str())) at = i;
		TwJob q;
		q.kind = TW_SEND; q.only = j.only; q.gameId = j.found[at].first; q.game = j.found[at].second;
		voiceWait = Now();
		TwDo(q);
	} else GameMenu(j);
}
static void TwitchButton(const std::wstring &id, RectF r)
{
	const bool in = !cfg.twUser.empty() && !cfg.twPass.empty(), busy = TwBusy();
	Button(id, r, busy ? std::wstring(L"Aprove no navegador") : in ? L"Sair de " + cfg.twUser : std::wstring(L"Entrar com a Twitch"), busy || in ? 0 : 1, TwitchLogin);
}
static void OnTwitch()
{
	const int s = TwState();
	TwResult r = TwGet();
	if (s == TW_WAIT) { Say(L"Confira o código " + r.code + L" no navegador e autorize."); return; }
	if (s == TW_OPEN || s == TW_IDLE) return;
	TwStop();
	// enter: a pessoa pediu para entrar com a conta, fora da live. in: e a chave veio. Só aí a chave que já está aqui muda.
	const bool got = !r.pass.empty(), say = twWaits, go = twWaits || botWaits, enter = twEnter && !botWaits && !OutState(P_TWITCH), in = enter && s == TW_OK;
	twEnter = twWaits = botWaits = false;
	if (got && !in && TwOther(twLive.empty() ? cfg.key[P_TWITCH] : twLive, r.pass)) {
		// Outra conta não serve: o título, o jogo e o bot iriam para um canal e a live para outro. Fica tudo como estava.
		TwLeave(r.pass);
		ChatModePend(false);
		Say(enter ? L"A Twitch não liberou a chave. Cole ela aqui." : go ? L"A chave da live é de outra conta. Troque de conta no navegador e tente de novo." : L"Encerre a live para mudar isso.", true);
		if (IsWindowVisible(wnd)) SetForegroundWindow(wnd);
		return;
	}
	if (got) { cfg.twPass = r.pass; BotGot(r); }
	if (got && !enter) {
		// Veio do título, do jogo ou do bot, e pode estar ao vivo: a chave que já está aqui não muda. Sem nenhuma, entra a dessa conta, para ela não ter que autorizar de novo antes da live.
		if (s == TW_OK && cfg.key[P_TWITCH].empty() && !OutState(P_TWITCH)) { cfg.key[P_TWITCH] = r.key; SetWindowTextW(edits[E_KEY0 + P_TWITCH], r.key.c_str()); }
		// O nome só fica se a chave daqui é a dessa conta.
		if (s == TW_OK && cfg.key[P_TWITCH] == r.key) cfg.twUser = r.name; else if (cfg.twUser != r.name) cfg.twUser.clear();
		SaveCfg();
		if (IsWindowVisible(wnd)) SetForegroundWindow(wnd);
		if (cfg.channel.empty() && !r.login.empty()) { SetWindowTextW(edits[E_CHAN], r.login.c_str()); ChatGo(); SaveCfg(); }
		ChatModePend(go);
		if (say) TwDo(twWant); else Say(go ? std::wstring(L"Bot ligado.") : L"Twitch ligada: " + r.name);
		return;
	}
	ChatModePend(false);
	if (s == TW_FAIL) Say(L"A Twitch não respondeu. Tente de novo.", true);
	else if (s == TW_LATE) Say(L"A Twitch não autorizou. Entre de novo.", true);
	else {
		if (!r.login.empty() && cfg.channel.empty()) {
			SetWindowTextW(edits[E_CHAN], r.login.c_str());
			ChatGo();
		}
		if (in) {
			cfg.key[P_TWITCH] = r.key; // antes do campo: assim ele não acha que foi trocada na mão
			SetWindowTextW(edits[E_KEY0 + P_TWITCH], r.key.c_str());
			cfg.twUser = r.name;
			cfg.plat[P_TWITCH] = true;
			Say(L"Twitch ligada: " + r.name);
			{ TwJob j; j.pass = cfg.twPass; TwAsk(wnd, j); }
			cfg.twFace = true;
			TwFaceAsk();
		} else Say(L"A Twitch não liberou a chave. Cole ela aqui.", true);
		SaveCfg();
		if (got && say) TwDo(twWant); // o título esperava esta mesma autorização
	}
	if (IsWindowVisible(wnd)) SetForegroundWindow(wnd);
}
static void TitleSite(int i)
{
	static const wchar_t *URL[] = {L"https://dashboard.twitch.tv/stream-manager", L"https://studio.youtube.com", L"https://dashboard.kick.com/stream", L"https://livecenter.tiktok.com/producer", L"https://www.instagram.com/", L"https://www.facebook.com/live/producer", L"https://www.kwai.com/", L"https://studio.x.com/", L"https://www.linkedin.com/events-admin/?ownerType=member", nullptr};
	if (!testing && URL[i]) ShellExecuteW(wnd, L"open", URL[i], nullptr, nullptr, SW_SHOWNORMAL);
}
// Essas plataformas só deixam trocar no site delas: o texto já vai copiado.
static void TitleCopy(bool game)
{
	const int i = titOf - 1;
	const std::wstring t = game ? GameFor(i) : TitFor(i);
	if (t.empty()) { SetFocus(edits[game ? E_GAME : E_TITLE]); return; }
	if (!testing) {
		if (!OpenClipboard(wnd)) { Say(L"Não deu para copiar. Tente de novo.", true); return; }
		EmptyClipboard();
		if (HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, (t.size() + 1) * sizeof(wchar_t))) {
			memcpy(GlobalLock(m), t.c_str(), (t.size() + 1) * sizeof(wchar_t));
			GlobalUnlock(m);
			if (!SetClipboardData(CF_UNICODETEXT, m)) GlobalFree(m);
		}
		CloseClipboard();
	}
	TitleSite(i);
	Say(game ? L"Jogo copiado. Cole no site que abriu." : L"Título copiado. Cole no site que abriu.");
}
// Abre o título e o jogo de uma plataforma, com o cursor já no campo.
static void TitleOpen(int i)
{
	if (!PanOn(2)) { TitleSite(i); return; }
	if (page != PG_STUDIO || fxOn) Go(PG_STUDIO);
	cfg.fold &= ~FoldBit(2);
	if (platSide) platCfg = -1; // o título volta para a coluna
	TitTab(i + 1);
	ShowWindow(edits[E_TITLE], SW_SHOWNA);
	SetFocus(edits[E_TITLE]);
}
static void OnClipboard()
{
	if (!GrabOn(grabKey)) { grabKey = -1; return; }
	if (!IsClipboardFormatAvailable(CF_UNICODETEXT) || !OpenClipboard(wnd)) return;
	std::wstring t;
	if (HANDLE h = GetClipboardData(CF_UNICODETEXT))
		if (const wchar_t *p = (const wchar_t *)GlobalLock(h)) {
			if (GlobalSize(h) < 2048) t = p;
			GlobalUnlock(h);
		}
	while (!t.empty() && iswspace(t.back())) t.pop_back();
	while (!t.empty() && iswspace(t[0])) t.erase(0, 1);
	int i = grabKey;
	static const std::wregex KEY[] = {std::wregex(L"live_[0-9]+_[A-Za-z0-9]+"), std::wregex(L"[a-z0-9]{4}(-[a-z0-9]{4}){3,4}"),
					  std::wregex(L"sk_[A-Za-z0-9_-]+"), std::wregex(L"stream-[0-9]+\\?[^\\s]+"), std::wregex(L"IG-[^\\s]{12,}|[0-9]{8,}[?-][^\\s]{8,}"), std::wregex(L"FB-[^\\s]{12,}|[0-9]{8,}[?-][^\\s]{8,}")};
	// O que já entrou nesta espera não troca mais: o que vem depois pode ser de outra plataforma.
	const bool srv = i >= P_KICK && !grabSrv && std::regex_match(t, std::wregex(L"rtmps?://[^\\s]+")), key = !grabGot && std::regex_match(t, KEY[i]);
	if (key) EmptyClipboard(); // a chave não fica solta na área de transferência
	CloseClipboard();
	if (!srv && !key) return;
	if (srv) {
		SetWindowTextW(edits[SrvEdit(i)], t.c_str());
		grabSrv = true;
	} else {
		SetWindowTextW(edits[E_KEY0 + i], t.c_str());
		cfg.plat[i] = true;
		grabGot = true;
	}
	// Termina quando a chave entrou e há um servidor no campo, o copiado agora ou o de antes. Para trocar também o servidor, copie ele primeiro.
	const bool fim = grabGot && (i < P_KICK || !cfg.server[i].empty());
	if (fim) grabKey = -1;
	Say(grabGot ? std::wstring(L"Chave guardada: ") + PLAT[i] + (fim ? L"." : L". Agora copie o servidor.") : std::wstring(L"Servidor guardado. Agora copie a chave."));
	SaveCfg();
}
static void PlatToggle(int i)
{
	if (OutState(i)) { Say(L"Encerre a live para mudar as plataformas."); return; }
	cfg.plat[i] = !cfg.plat[i];
	platBad[i] = 0;
	if (cfg.plat[i]) cfg.platHide[i] = false;
	SaveCfg();
	Redraw();
}
// Quem não usa uma plataforma tira ela da lista. A chave continua guardada.
static void PlatOut(int i, bool out)
{
	if (out && NvShut()) return;
	if (OutState(i)) { Say(L"Encerre a live para mudar as plataformas."); return; }
	cfg.platHide[i] = out;
	if (out) {
		platNew[i] = false;
		cfg.plat[i] = false;
		if (platCfg == i) platCfg = -1;
		if (titOf == i + 1) TitTab(0);
	}
	SaveCfg();
	Redraw();
}
// Abre a plataforma onde está escrito o que ela pede: na home, se o painel dela estiver lá; senão, em Transmitir.
static void PlatShow(int i)
{
	if (PanOn(3) || tallOn) {
		if (page != PG_STUDIO || fxOn) Go(PG_STUDIO);
		cfg.platHide[i] = false;
		if (cfg.fold & FoldBit(3)) { cfg.fold &= ~FoldBit(3); SaveCfg(); }
		usedAt[3] = Now();
		platCfg = i;
	} else Go(PG_LIVE);
	Redraw();
}
// Falta a chave de alguma plataforma ligada: em vez de só avisar, mostra onde ela entra e como conseguir.
static bool PlatMissing()
{
	for (int i = 0; i < P_COUNT; i++) {
		platBad[i] = 0;
		if (liveTest ? i != P_TWITCH : !cfg.plat[i]) continue;
		const bool key = cfg.key[i].empty();
		if (!key && (i < P_KICK || !cfg.server[i].empty())) continue;
		if (Away()) OpenApp();
		platAsk = i;
		PlatShow(i);
		Say(key ? Tr(L"Falta a chave") + L": " + PLAT[i] + L"." : std::wstring(L"Falta o endereço do servidor: ") + PLAT[i] + L".", true);
		return true;
	}
	return false;
}
static void PlatFail(int i, int code)
{
	platBad[i] = code;
	if (page == PG_STUDIO && !fxOn && (PanOn(3) || tallOn)) PlatShow(i);
}
static void PlatAddMenu();
static void LineSwitch(const std::wstring &id, RectF r, const std::wstring &t, bool on, std::function<void()> fn)
{
	if (!flat) Fill(r, 14, M().block);
	Hover(id, Soft(r), 14);
	Txt(t, RectF(r.X + 16, r.Y, r.Width - 80 - HelpW(t), r.Height), flat ? 15.f : 14.f, SEMI, M().text);
	Switch(id, RectF(r.X, r.Y, r.Width - (r.Width < 150 ? 10 : 16), r.Height), on);
	Ring(id, Soft(r), 14);
	Add(id, r, fn);
	Help(t, r.X + 16 + min(TextW(t, flat ? 15.f : 14.f, SEMI), r.Width - 80 - HelpW(t)) + 8, r.Y + r.Height / 2);
}
static void UpSet(int i, bool v)
{
	if (OutState(i)) { Say(L"Encerre a live para mudar isso."); return; }
	cfg.up[i] = v;
	SaveCfg();
	Say(std::wstring(PLAT[i]) + (v ? L" recebe a live vertical." : L" recebe a live horizontal."));
}
static int platOff, platMax;
static RectF platArea;
// O que cada plataforma pede para deixar a pessoa fazer live, o caminho até lá e, se a live não entrou, o motivo.
// Aparece enquanto a chave não foi colada, quando algo deu errado e pelo botão direito.
static float platW = 320;
static bool PlatTold(int i) { return cfg.key[i].empty() || platBad[i] || platAsk == i; }
static float PlatNeed(int i, RectF q, bool draw)
{
	static const wchar_t *RULE[P_COUNT] = {
		L"A Twitch pode pedir a verificação em duas etapas da sua conta.",
		L"Ter 16 anos e o canal verificado por telefone. Na primeira vez, a liberação pode demorar.",
		L"A Kick pode pedir a verificação em duas etapas da sua conta.",
		L"Ter 18 anos, o mínimo de seguidores da sua região e a chave liberada pelo TikTok. A chave muda a cada live.",
		L"Conta pública com pelo menos 1.000 seguidores. A chave fica no site, pelo computador.",
		L"Conta com 60 dias ou mais. Página ou perfil profissional com pelo menos 100 seguidores.",
		L"Pelo menos 500 seguidores e a permissão de live pedida ao Kwai.",
		L"O X pode pedir a assinatura Premium.",
		L"Mais de 150 seguidores ou conexões e o acesso ao LinkedIn Live aprovado.",
		nullptr};
	if (!PlatTold(i)) return 0;
	float y = q.Y + 4;
	auto head = [&](const wchar_t *t, DWORD c) { if (draw) Txt(t, RectF(q.X, y, q.Width, 20), 13, SEMI, c); y += 22; };
	auto body = [&](const std::wstring &t) {
		const float h = TextH(t, q.Width, 13, REG);
		if (draw) { rawText = true; Txt(t, RectF(q.X, y, q.Width, h + 4), 13, REG, M().soft, 0, true); rawText = false; }
		y += h + 8;
	};
	if (const int c = platBad[i]) {
		head(L"Por que não deu certo", M().live);
		body(Tr(c == -3 ? L"A plataforma recusou a chave. Ela pode ter mudado, ou a sua conta ainda não pode fazer live. Pegue a chave de novo."
			: c == -5 ? L"A internet caiu no meio da live e não voltou. Veja a conexão e entre ao vivo de novo."
			: c == -1 || c == -2 ? L"O app não chegou até a plataforma. Veja se a internet está funcionando e se o servidor está certo."
			: L"A live parou por um erro. Entre ao vivo de novo. Se repetir, confira abaixo o que a plataforma pede."));
	}
	head(L"O que precisa para fazer live", M().text);
	if (RULE[i]) body(Tr(RULE[i]) + L" " + Tr(L"A plataforma pode mudar essas regras."));
	body(Tr(i == P_TWITCH ? L"Entre com a Twitch ou cole a chave. Depois, aperte Entrar ao vivo."
		: i == P_YOUTUBE ? L"Aperte Pegar minha chave e copie a chave no site. O app guarda ela sozinho."
		: i <= P_FACE ? L"Aperte Pegar minha chave e copie, no site, o servidor e a chave. O app guarda os dois sozinho."
		: L"Copie o servidor e a chave no site da plataforma e cole os dois aqui."));
	return y - q.Y + 2;
}
static float NeedH(int i) { return PlatNeed(i, RectF(0, 0, platW - 24 - 16 - 16, 1), false); }
// A música toca na live e fica fora do que é guardado. O YouTube guarda a própria live, então lá ela nem vai.
static bool NoMus(int i) { return i == P_TWITCH ? cfg.vodMus : cfg.ytMus; }
static const wchar_t *NoMusName(int i) { return i == P_TWITCH ? L"Música fora do VOD" : L"Live sem música"; }
static void NoMusSet(int i)
{
	if (EncoderBusy()) { Say(L"Encerre a live para mudar isso."); return; }
	bool &on = i == P_TWITCH ? cfg.vodMus : cfg.ytMus;
	on = !on;
	if (on && !cfg.sepSnd) cfg.sepSnd = true;
	ApplyAudio();
	SaveCfg();
	Say(on && !AppsOn() ? L"Sem separar os programas, o som do PC inteiro fica de fora."
		: i == P_TWITCH ? on ? L"A música toca na live e não fica no VOD da Twitch." : L"A música volta a ficar no VOD."
		: on ? L"O YouTube guarda a live como ela foi ao ar. Por isso, a música não vai para lá, mas você continua ouvindo." : L"A música volta a ir para o YouTube.");
}
static void MusSaid(bool on) { Say(on ? L"Este som sai do VOD e do YouTube quando essa opção está ligada em Plataformas." : L"Este som não conta mais como música."); }
static float PlatFull0(int i) { if (i == P_OTHER) return 16 + 48 * 2.f + 46 + 46; return 16 + 48 * (i >= P_KICK ? 2.f : 1.f) + 48 + 46 + (i == P_TWITCH ? 46 + 46 + 48 : i == P_YOUTUBE ? 46 : 0) + 46 + 46; }
static float PlatFull(int i) { return PlatFull0(i) + NeedH(i); }
static RectF sideArea;
static int sideOff, sideMax;
static float PlatT(int i) { return Anim(L"platabre" + std::to_wstring(i), platCfg == i ? 1.f : 0.f, 420); }
// Quanto o painel precisa crescer para a plataforma aberta caber.
static float PlatExtra() { float h = 0; for (int i = 0; i < P_COUNT; i++) h += (PlatFull(i) + 6) * PlatT(i); return h; }
// Ajustes da plataforma, logo embaixo dela.
static void PlatSetup(RectF D, int i, std::function<float(int)> show)
{
	float x = D.X + 8, w = D.Width - 16, y = D.Y + 8;
	std::wstring n = std::to_wstring(i);
	int k = 0;
	auto at = [&](float h, float step) { RectF q(x, y + (1 - show(k++)) * -10, w, h); y += step; return q; };
	if (const float nh = NeedH(i); nh > 0) {
		const RectF q = at(nh, nh);
		PlatNeed(i, RectF(q.X + 8, q.Y, q.Width - 16, nh), true);
	}
	if (i >= P_KICK) EditAt(SrvEdit(i), at(42, 48));
	if (i == P_TWITCH) TwitchButton(L"cfentra", at(42, 48));
	EditAt(E_KEY0 + i, at(42, 48));
	const bool wait = GrabOn(i);
	if (i != P_OTHER) Button(L"cfpega" + n, at(42, 48), i > P_FACE ? L"Abrir o site" : wait ? L"Esperando você copiar" : L"Pegar minha chave", i != P_TWITCH, [i] { GrabKey(i); }, L"\uE8C8");
	Seg(L"cfup" + n, at(40, 46), {L"\1Horizontal", L"\2Vertical"}, cfg.up[i], [i](int v) { UpSet(i, v != 0); });
	if (i == P_TWITCH)
		LineSwitch(L"cftest", at(40, 46), L"Testar sem aparecer", liveTest, [] {
			if (AnyLive()) { Say(L"Encerre a live para mudar isso."); return; }
			liveTest = !liveTest;
			Say(liveTest ? L"Teste ligado: só a Twitch recebe, e ninguém vê." : L"Teste desligado: a próxima live é de verdade.");
		});
	if (i <= P_YOUTUBE) LineSwitch(L"cfmus" + n, at(40, 46), NoMusName(i), NoMus(i), [i] { NoMusSet(i); });
	if (i != P_OTHER) Button(L"cftit" + n, at(40, 46), PanOn(2) ? L"Título e jogo" : L"Trocar o título no site", 0, [i] { TitleOpen(i); });
	Button(L"cffora" + n, at(40, 46), L"Tirar da lista", 0, [i] { PlatOut(i, true); }, L"\uE74D");
}
static void PlatPanel(RectF P)
{
	Dye dye(L"p3");
	Panel(P);
	float rw = P.Width;
	platW = rw;
	const bool more = !cfg.platWide && PlatShown() > 0 && PlatShown() < P_COUNT; // com a lista vazia, o botão grande convida a começar
	float hx = P.GetRight() - 12 - headPad;
	if (more) { RoundIcon(L"pmaisr", RectF(hx - 32, P.Y + 11, 32, 32), L"\uE710", PlatAddMenu); hx -= 40; }
	if (platRoom) {
		const float sw = 2 * max(TextW(L"Larga", 13, SEMI), TextW(L"Compacta", 13, SEMI)) + 40;
		if (hx - sw > P.X + 44 + TextW(L"Plataformas", 20, SEMI) + HelpW(L"Plataformas")) { Seg(L"platj", RectF(hx - sw, P.Y + 11, sw, 32), {L"Larga", L"Compacta"}, cfg.platWide ? 0 : 1, [](int i) { cfg.platWide = i == 0; SaveCfg(); Redraw(); }); hx -= sw + 8; }
		else { RoundIcon(L"platk", RectF(hx - 32, P.Y + 11, 32, 32), cfg.platWide ? L"\uE73F" : L"\uE740", [] { cfg.platWide = !cfg.platWide; SaveCfg(); Redraw(); }); hx -= 40; }
	}
	Txt(L"Plataformas", RectF(P.X + 20, P.Y + 12, hx - P.X - 20, 30), 20, SEMI, M().text);
	Help(L"Plataformas", P.X + 30 + TextW(L"Plataformas", 20, SEMI), P.Y + 28);
	const int cols = 1; // sempre uma embaixo da outra
	const float cw = (rw - 24 - 6 * (cols - 1)) / cols;
	auto rec = [&](RectF r) {
		RectF fo(r.GetRight() - 40, r.Y + 6, 32, 32);
		const bool on = OutState(O_REC) != 0, slim = r.Width < 246;
		RowBg(r, 14);
		Hover(L"recl", r, 14);
		SolidBrush b(Color(Mix(M().faint, M().live, Anim(L"recl~e", on ? 1.f : 0.f))));
		G->FillEllipse(&b, r.X + 12, r.Y + 12, 20.f, 20.f);
		Txt(!slim ? L"Gravação no PC" : on ? L"Gravando" : L"Gravar", RectF(r.X + 44, r.Y, slim ? r.Width - 88 : 130, 44), 14, SEMI, M().text);
		if (!slim) Txt(on ? Clock(recSince) : L"Gravar", RectF(r.X + 100, r.Y, r.Width - 150, 44), 12, on ? SEMI : REG, on ? M().text : M().soft, 2);
		Ring(L"recl", r, 14);
		Add(L"recl", r, ToggleRec);
		RoundIcon(L"pasta", fo, L"\uE8B7", [] { OpenDir(RecDir()); });
	};
	const float head = cols > 1 ? 50.f : 100.f;
	if (cols == 1) rec(RectF(P.X + 12, P.Y + 50, rw - 24, 44));
	RectF view(P.X + 4, P.Y + head - 2, rw - 8, max(1.f, P.GetBottom() - 6 - P.Y - head + 2));
	platArea = view;
	size_t from = hits.size();
	Region was;
	G->GetClip(&was);
	G->SetClip(view, CombineModeIntersect);
	const float platAt = platCfg < 0 ? Glide(L"plat", platOff) : (float)platOff;
	float y = P.Y + head - platAt, openY = 0, openB = 0;
	std::vector<int> cell; // -1 a gravação, -2 adicionar
	if (cols > 1) cell.push_back(-1);
	for (int i = 0; i < P_COUNT; i++) if (PlatSee(i)) cell.push_back(i);
	if (cfg.platWide ? PlatShown() < P_COUNT : !PlatShown()) cell.push_back(-2);
	for (size_t at = 0; at < cell.size(); at += cols) {
		const float top = y;
		for (size_t k = at; k < min(cell.size(), at + cols); k++) {
			const int i = cell[k];
			RectF r(P.X + 12 + (k - at) * (cw + 6), y, cw, 44);
			if (i >= 0 && platSide && platCfg == i) { openY = top + platAt; openB = openY + 50; }
			if (r.GetBottom() <= view.Y || r.Y >= view.GetBottom()) continue;
			if (i == -1) { rec(r); continue; }
			if (i == -2) { Button(L"pmais", r, cols > 1 && TextW(L"Adicionar plataforma", 15, SEMI) + 40 > cw ? L"Adicionar" : L"Adicionar plataforma", 0, PlatAddMenu, L"\uE710"); continue; }
			const std::wstring id = L"plat" + std::to_wstring(i);
			const float t = PlatT(i);
			RowBg(r, 14);
			Glow(L"plat" + std::to_wstring(i), r, 14, cfg.plat[i]);
			const bool slim = cols > 1 && cw < 200; // sem lugar para a setinha: a linha inteira já abre
			const float nx = r.X + (slim ? 38 : 44);
			PlatformBadge(i, r.X + (slim ? 7 : 10), r.Y + 10, 24);
			DWORD c;
			const std::wstring st = StateText(i, c);
			const bool under = (cols > 1 || rw < 340) && (cfg.plat[i] || platBad[i]); // sem largura, a situação vai embaixo do nome
			const float nw = min(TextW(PLAT[i], 14, SEMI), cols > 1 ? cw - 124 : 90.f);
			Txt(PLAT[i], RectF(nx, r.Y + (under ? 5 : 0), slim ? cw - 98 : cols > 1 ? cw - 122 : 90.f, under ? 20.f : 44.f), 14, SEMI, cfg.plat[i] ? M().text : M().soft);
			if (under) Txt(st, RectF(nx, r.Y + 23, r.GetRight() - 58 - nx, 16), 11, REG, c);
			else if (cols == 1 && cfg.plat[i]) Txt(rw > 270 ? st : L"", RectF(r.X + 122, r.Y, r.Width - 186, 44), 12, REG, c, 2);
			// A setinha gira quando os ajustes estão abertos.
			float cx = r.X + 58 + nw, cy = r.Y + (under ? 15 : 22), dd = 2.2f - 4.4f * t;
			Pen pn(Color(M().soft), 1.6f);
			PointF pt[] = {{cx - 4, cy - dd}, {cx, cy + dd}, {cx + 4, cy - dd}};
			if (!slim) G->DrawLines(&pn, pt, 3);
			const std::wstring over = Bare(hoverId);
			HoverOn(id + L"c", over == id + L"c" || over == id, r, 14);
			if (platSide && platCfg == i) Stroke(RectF(r.X + 1, r.Y + 1, r.Width - 2, r.Height - 2), 13, A().bg, 2);
			Ring(id + L"c", r, 14);
			Add(id + L"c", r, [i] { if (GetFocus() != wnd) SetFocus(wnd); platCfg = platCfg == i ? -1 : i; platAsk = -1; SaveCfg(); Redraw(); });
			RectF sw(r.GetRight() - 62, r.Y, 62, 44);
			Switch(id, RectF(r.X, r.Y, r.Width - 10, 44), cfg.plat[i]);
			Ring(id, RectF(r.GetRight() - 54, r.Y + 9, 44, 26), 13);
			Add(id, sw, [i] { PlatToggle(i); });
		}
		y += 50;
		// Os ajustes abrem na largura toda, logo embaixo da linha dela.
		for (size_t k = at; k < min(cell.size(), at + cols); k++) {
			const int i = cell[k];
			if (i < 0 || platSide) continue;
			const float t = PlatT(i), full = PlatFull(i);
			if (t < .004f) continue;
			if (platCfg == i) { openY = top + platAt; openB = y + full + 6 + platAt; }
			RectF in(P.X + 12, y - 2, rw - 24, full * t), all(in.X, in.Y, in.Width, full);
			Region keep;
			G->GetClip(&keep);
			G->SetClip(in, CombineModeIntersect);
			Fill(all, 14, Fade(M().block, .55f));
			size_t h0 = hits.size();
			bool moved = t < .996f || all.Y < view.Y || all.GetBottom() > view.GetBottom() + 1;
			editOwn = moved; // andando ou meio escondido, o campo é só desenho
			PlatSetup(all, i, [t](int k) { return min(1.f, max(0.f, t * 1.9f - k * .09f)); });
			editOwn = false;
			HitClip(h0, in);
			if (platCfg != i) hits.erase(hits.begin() + h0, hits.end());
			G->SetClip(&keep);
			y += (full + 6) * t;
		}
	}
	float tall = y + platAt - P.Y - head - 6;
	platMax = max(0, (int)(tall - (view.Height - 2)));
	// Ao abrir, a lista anda até a plataforma aparecer inteira.
	static int lastOpen = -1;
	static double openAt;
	if (lastOpen != platCfg) { lastOpen = platCfg; openAt = Now(); }
	if (platCfg >= 0 && openB > 0 && Now() - openAt < 600) platOff = (int)max(0.f, min(openY - view.Y - 2, openB - view.GetBottom()));
	platOff = max(0, min(platOff, platMax));
	HitClip(from, view);
	G->SetClip(&was);
	if (platMax) Veil(view, platAt > 1, platAt < platMax - 1);
	if (platMax) Roll(L"plat", RectF(P.GetRight() - 7, view.Y + 4, 4, view.Height - 12), platOff / (float)platMax, view.Height / tall, [](float f) { platOff = (int)(f * platMax + .5f); });
}
// Os ajustes de uma plataforma, no lugar do título e do chat enquanto estão abertos.
static void PlatSide(RectF P)
{
	const int i = platCfg;
	Dye dye(L"p3");
	platW = P.Width;
	Panel(P);
	PlatformBadge(i, P.X + 18, P.Y + 15, 26);
	Txt(PLAT[i], RectF(P.X + 54, P.Y + 13, P.Width - 110, 30), 18, SEMI, M().text);
	RoundIcon(L"platfecha", RectF(P.GetRight() - 44, P.Y + 11, 32, 32), L"\uE711", [] { if (GetFocus() != wnd) SetFocus(wnd); platCfg = -1; Redraw(); });
	const RectF view(P.X + 4, P.Y + 54, P.Width - 8, max(1.f, P.Height - 62));
	const float full = PlatFull(i), t = PlatT(i);
	static int last = -1;
	if (last != i) { last = i; sideOff = 0; }
	sideArea = view;
	sideMax = max(0, (int)ceilf(full - view.Height));
	sideOff = min(sideOff, sideMax);
	const size_t from = hits.size();
	Region was;
	G->GetClip(&was);
	G->SetClip(view, CombineModeIntersect);
	editOwn = t < .996f || sideMax > 0; // andando ou meio escondido, o campo é só desenho
	PlatSetup(RectF(P.X + 8, view.Y - sideOff, P.Width - 16, full), i, [t](int k) { return min(1.f, max(0.f, t * 1.9f - k * .09f)); });
	editOwn = false;
	HitClip(from, view);
	G->SetClip(&was);
	if (sideMax) Roll(L"lado", RectF(P.GetRight() - 7, view.Y + 4, 4, view.Height - 8), sideOff / (float)sideMax, view.Height / full, [](float f) { sideOff = (int)(f * sideMax + .5f); });
}
static float DrawMark(float x, float y, float h, DWORD c);
static float ChatFoot(RectF H);
static void ChatSimSet(bool on);
static bool chatSim;
static RectF chatR;
static void ChatPanel(RectF H)
{
	chatR = H;
	Dye dye(L"p4");
	float rw = H.Width;
	Panel(H);
	Txt(L"Chat da Twitch", RectF(H.X + 20, H.Y + 12, min(200.f, rw - 40 - headPad), 30), page == PG_DASH ? 18.f : 20.f, SEMI, M().text);
	int cs = ChatState();
	const float hx = H.GetRight() - 12 - headPad - 32;
	RoundIcon(L"chatsim", RectF(hx, H.Y + 11, 32, 32), chatSim ? L"\uE71A" : L"\uE768", [] { ChatSimSet(!chatSim); });
	if ((cs || chatSim) && hx - H.X - 26 > TextW(L"Chat da Twitch", 20, SEMI) + 74) Txt(chatSim ? L"Simulando" : cs == 2 ? L"Conectado" : L"Conectando", RectF(H.X + 20, H.Y + 14, hx - 8 - H.X - 20, 26), 12, REG, cs == 2 && !chatSim ? M().ok : M().warn, 2);
	const float foot = ChatFoot(H);
	RectF msgsR(H.X + 20, H.Y + 48, rw - 40, foot - 12 - H.Y - 48);
	auto ms = ChatGet();
	{
		// A marca grande e bem apagada no fundo; com conversa por cima, mais apagada ainda.
		const bool low = H.Height < 250; // baixo demais: ela ocupa o painel inteiro, atrás de tudo
		const RectF z = low ? RectF(H.X, H.Y, H.Width, H.Height - 64) : msgsR;
		const float h = min(min(z.Width * .72f, 330.f) / 1.0643f, z.Height * (low ? .84f : .74f)), a = Anim(L"chat~marca", ms.empty() ? .05f : .03f, 400);
		if (h > 50) DrawMark(z.X + (z.Width - h * 1.0643f) / 2, z.Y + (z.Height - h) / 2, h, Fade(M().text, a));
	}
	if (ms.empty())
		Txt(cs == 2 ? L"Nenhuma mensagem ainda. Elas aparecem aqui." : L"Escreva o nome do canal embaixo e aperte Enter para ver o chat.", msgsR, 13, REG, M().soft, 0, true);
	float by = msgsR.GetBottom();
	for (int i = (int)ms.size() - 1; i >= 0; i--) {
		float h = min(TextH(ms[i].text, msgsR.Width - 32, 14, REG), 76.f);
		if (by - h - 22 < msgsR.Y) break;
		const bool guest = GuestChat(ms[i].who) != nullptr;
		if (guest) { // quem está na live como convidado aparece em destaque
			const std::wstring tag = L"Convidado";
			const float tw = TextW(tag, 11, SEMI) + 16, nw = min(TextW(ms[i].who, 12, SEMI) + 2, msgsR.Width - 40 - tw);
			const RectF q(msgsR.X - 8, by - h - 24, msgsR.Width + 16, h + 30);
			Fill(q, 12, Mix(M().panel, A().bg, DarkMode() ? .16f : .28f));
			Fill(RectF(q.X + 3, q.Y + 8, 3, q.Height - 16), 1.5f, A().bg);
			Fill(RectF(msgsR.X + 32 + nw + 6, by - h - 19, tw, 18), 9, A().bg);
			Txt(tag, RectF(msgsR.X + 32 + nw + 6, by - h - 19, tw, 18), 11, SEMI, A().fg, 1);
			Txt(ms[i].who, RectF(msgsR.X + 32, by - h - 18, nw, 18), 12, SEMI, M().text);
		}
		PlatformBadge(P_TWITCH, msgsR.X, by - h - 16, 22);
		Txt(ms[i].text, RectF(msgsR.X + 32, by - h, msgsR.Width - 32, h + 2), 14, REG, M().text, 0, true);
		if (!guest) Txt(ms[i].who, RectF(msgsR.X + 32, by - h - 18, msgsR.Width - 32, 18), 12, SEMI, M().soft);
		by -= h + (guest ? 34 : 28);
	}
}
// Divisória entre painéis: arraste para redimensionar, botão direito volta ao automático.
static void Grip(int i, RectF r, std::function<void(float, float)> fn)
{
	std::wstring id = L"divisa" + std::to_wstring(i);
	bool row = r.Width > r.Height;
	float t = Anim(id + L"~h", hoverId == id || dragId == id ? 1.f : 0.f, 160), len = 36 + 28 * t;
	RectF b = row ? RectF(r.X + (r.Width - len) / 2, r.Y + r.Height / 2 - 2, len, 4) : RectF(r.X + r.Width / 2 - 2, r.Y + (r.Height - len) / 2, 4, len);
	float see = 1;
	if (Lean() && page == PG_STUDIO && !showFocus) {
		bool by = !dragId.empty();
		RectF z = r;
		z.Inflate(6, 6);
		if (overPan >= 0) by |= (overPan == P_PREV ? prevR : slotR[overPan]).IntersectsWith(z) != 0;
		see = max(t, Anim(id + L"~v", by ? 1.f : 0.f, 200));
	}
	if (!cfg.legado) see = max(see, .6f);
	if (see > .01f) Fill(b, 2, Fade(Mix(M().raised, A().bg, t), see));
	// Coladinho ou não, a área para pegar tem sempre pelo menos 12 pontos.
	if (row) r.Inflate(0, max(0.f, (12 - r.Height) / 2));
	else r.Inflate(max(0.f, (12 - r.Width) / 2), 0);
	Hit h{r, nullptr, nullptr, 0, id};
	h.grab = fn;
	h.row = row;
	hits.push_back(h);
}
// Tamanho que a divisória guarda. O painel nunca some: para no menor tamanho em que tudo ainda dá para ler.
static int Pull(float v, float least) { return (int)max(least, v); }
// O cantinho da prévia: puxe para mudar o tamanho, botão direito volta ao automático.
static void Corner(PointF at, std::function<void(float, float)> fn)
{
	const std::wstring id = L"cantop";
	const float t = Anim(id + L"~h", hoverId == id || dragId == id ? 1.f : 0.f, 160), o = 7, n = 18 + 8 * t;
	Pen p(Color(Mix(M().soft, A().bg, t)), 3 + t);
	p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
	GraphicsPath g;
	g.AddLine(at.X - o, at.Y - n, at.X - o, at.Y - 8);
	g.AddBezier(at.X - o, at.Y - 8, at.X - o, at.Y + 2, at.X - 2, at.Y + o, at.X + 8, at.Y + o);
	g.AddLine(at.X + 8, at.Y + o, at.X + n, at.Y + o);
	G->DrawPath(&p, &g);
	Hit h{RectF(at.X - 18, at.Y - 26, 46, 44), nullptr, nullptr, 0, id};
	h.grab = fn;
	hits.push_back(h);
}
static void PreviewBox(RectF r);
static void ScenesRow(RectF L);
static void PickPanel(RectF L);
static void NavBar(RectF f, int rows);
static float PanS(int p), PanW0(int p), PanH0(int p);
static void Chev(int s, RectF r, const wchar_t *icon, int bit);
static void PanDraw(int p, RectF r);
// Desenha o bloco no tamanho dele: por dentro ele acha que tem mais espaço, e tudo aparece menor.
static void SlotPanel(int p, RectF b, const wchar_t *icon = nullptr, int bit = 0)
{
	float s = p == P_PREV || p == P_NAV ? 1.f : PanS(p);
	// No modo livre, puxar o bloco para menos que o mínimo encolhe o que está dentro.
	if (freeOn && p != P_PREV && p != P_NAV) s = max(.5f, min(s, min(b.Width / PanW0(p), b.Height / PanH0(p))));
	slotS[p] = s;
	const InPan here(p);
	Rise up(p == P_PREV || p == P_NAV ? 99 : p < 5 ? p * 2 : 5, 22);
	if (fabsf(s - 1) < .005f) { PanDraw(p, b); if (icon) Chev(p, b, icon, bit); return; }
	{
		Dye dye(p == P_SCN ? L"p0" : PKey(p));
		Panel(b);
	}
	const GraphicsState gs = G->Save();
	G->SetClip(b, CombineModeIntersect);
	G->TranslateTransform(b.X, b.Y);
	G->ScaleTransform(s, s);
	const RectF seen = dirty;
	const bool tw = tiles;
	dirty.Intersect(b);
	dirty = RectF((dirty.X - b.X) / s, (dirty.Y - b.Y) / s, dirty.Width / s, dirty.Height / s);
	tiles = false;
	zoneOn = true; zoneX = b.X; zoneY = b.Y; zoneS = s;
	const size_t from = hits.size(), fs = sndSpots.size(), fm = meterRects.size();
	const RectF in(0, 0, b.Width / s, b.Height / s);
	PanDraw(p, in);
	if (icon) Chev(p, in, icon, bit);
	zoneOn = false;
	tiles = tw;
	dirty = seen;
	G->Restore(gs);
	auto out = [&](RectF &r) { r = RectF(b.X + r.X * s, b.Y + r.Y * s, r.Width * s, r.Height * s); };
	for (size_t i = from; i < hits.size(); i++) {
		Hit &h = hits[i];
		out(h.r);
		if (h.grab) h.grab = [g = h.grab, x0 = b.X, y0 = b.Y, s](float x, float y) { g((x - x0) / s, (y - y0) / s); };
	}
	for (size_t i = fs; i < sndSpots.size(); i++) out(sndSpots[i].first);
	for (size_t i = fm; i < meterRects.size(); i++) out(meterRects[i]);
	if (p == 1) out(sndArea);
	if (p == 2) out(gameR);
	if (p == 3) out(platArea);
}
static void PanDraw(int p, RectF r)
{
	if (p == P_PREV) { PreviewBox(r); return; }
	if (p == P_SCN) { ScenesRow(r); return; }
	if (p == P_NAV) { NavBar(r, NavRows(r.Width)); return; }
	Dye dye(PKey(p));
	if (p == 0 && freeOn && picker) { PickPanel(r); return; }
	if (p == 0 && tallOn) {
		if (picker) { PickPanel(r); return; }
		Panel(r);
		Sources(r, r.Y + 16);
	} else if (p == 0) {
		Sources(r, ScenesPanel(r));
	} else if (p == 1) SoundPanel(r);
	else if (p == 2) TitlePanel(r);
	else if (p == 3) PlatPanel(r);
	else if (p == 4) ChatPanel(r);
	else HostPanel(p, r);
}
static void FoldSet(int bit)
{
	cfg.fold ^= bit;
	picker = 0;
	platCfg = -1;
	SetFocus(wnd);
	SaveCfg();
	Redraw();
}
static void Chev(int s, RectF r, const wchar_t *icon, int bit) { RoundIcon(L"dobra" + std::to_wstring(s), RectF(r.GetRight() - 44, r.Y + 11, 32, 32), icon, [bit] { FoldSet(bit); }); }
// Coluna recolhida: uma tirinha com atalhos. Clicar em qualquer um abre de novo.
static void FoldCol(RectF r, bool left)
{
	const auto &gs = grp[left ? 0 : 3];
	Dye dye(PKey(gs.empty() || gs[0].c.empty() ? 0 : gs[0].c[0].p));
	Panel(r);
	float x = r.X + (r.Width - 36) / 2, y = r.Y + 60;
	RoundIcon(left ? L"dobra0" : L"dobra3", RectF(x + 2, r.Y + 11, 32, 32), left ? L"\uE76C" : L"\uE76B", [left] { FoldSet(left ? 1 : 4); });
	for (auto &gq : grp[left ? 0 : 3]) for (auto &gc : gq.c) {
		const int s = gc.p;
		if (s == 0) {
			for (int i : SceneSeq()) {
				RectF b(x, y, 36, 28);
				y += 36;
				std::wstring id = L"cena" + std::to_wstring(i);
				bool on = SceneCur() == i;
				Fill(b, 8, on ? SelBg() : M().block);
				if (!on) Hover(id, b, 8);
				Icon(i == 0 ? L"\uE7F4" : i < 4 ? ic[i] : L"\uE734", b, 13, on ? SelFg() : M().soft);
				Ring(id, b, 8);
				Add(id, b, [i] { PickScene(i); });
			}
			continue;
		}
		RoundIcon(L"dobrai" + std::to_wstring(s), RectF(x + 2, y + 2, 32, 32), PanIcon(s), [left] { FoldSet(left ? 1 : 4); });
		y += 44;
	}
}
// Cada painel tem o menor tamanho em que tudo dá para ler, esteja em que lugar estiver.
static float NavH(float w);
static const float PAN_MIN = .6f;
static const std::map<int, int> &PanZs()
{
	static std::wstring seen;
	static std::map<int, int> m;
	if (seen != cfg.blockZ) {
		seen = cfg.blockZ;
		m.clear();
		std::wistringstream in(seen);
		for (int p, z; in >> p >> z;) m[p] = min(130, max(60, z));
	}
	return m;
}
static int PanKeyOf(int p) { return p < PAN_N ? p : 100 + p - PAN_N; }
static int PanZ(int p) { auto &m = PanZs(); auto i = m.find(PanKeyOf(p)); return p == P_PREV || p == P_NAV || i == m.end() ? 100 : i->second; }
// Com a interface toda já pequena, o bloco para antes: a letra não pode sumir.
static float PanS(int p) { return max(PanZ(p) / 100.f, min(1.f, .5f * dpiK / max(K, .01f))); }
static void PanZSet(int p, int z)
{
	auto m = PanZs();
	z = min(130, max(60, z));
	if (z == PanZ(p)) return;
	if (z == 100) m.erase(PanKeyOf(p)); else m[PanKeyOf(p)] = z;
	std::wstring s;
	for (auto &q : m) s += (s.empty() ? L"" : L" ") + std::to_wstring(q.first) + L" " + std::to_wstring(q.second);
	cfg.blockZ = s;
	SaveCfg();
	Redraw();
}
static float PanW0(int p) { if (p >= PAN_N) return p == P_PREV ? 500.f : 620.f; if (p >= HOST0) return max(236.f, HOSTS[p - HOST0].need * .8f); static const float W[] = {218, 226, 258, 240, 240}; return W[p]; }
// A lista de plataformas mostra todas as que a pessoa usa, sem precisar rolar.
static float PlatH()
{
	// Embaixo da prévia, ela tem a altura do som; aberta, cresce até caber sem espremer a imagem.
	if (const int s = tallOn ? 0 : RegionOf(3); s == 1 || s == 2) return platSide ? 216.f : min(430.f, 216 + PlatExtra());
	const int n = PlatShown();
	const float all = 108 + 50.f * max(3, n + (cfg.platWide && n < P_COUNT));
	const float h = min(all, max(308.f, CH * (tallOn ? .3f : .34f))) + PlatExtra();
	return tallOn ? min(h, max(308.f, CH * .42f)) : h; // em pé, a plataforma aberta rola por dentro; com muitas, a lista rola e sobra lugar para o chat
}
static float PanH0(int p)
{
	if (p == P_PREV) return 212;
	if (p == P_SCN) return 124;
	if (p == P_NAV) return NavH(CW - 2 * Gap());
	if (tallOn && p < HOST0) { const float H[] = {308, cfg.soundUp ? 220.f : 152.f, titH, PlatH(), 170}; return H[p]; }
	if (p >= HOST0) return p == HOST0 ? 150.f : 230.f;
	const float H[] = {288, cfg.soundUp || sndTwo ? 216.f : 152.f, titH, 0, 170};
	return p == 3 ? PlatH() : H[p];
}
static float PanW(int p) { return PanW0(p) * PanS(p); }
static float PanH(int p) { return PanH0(p) * PanS(p); }
static float GrpS(const std::vector<Row> &v) { float s = 0; for (auto &q : v) for (auto &c : q.c) s = max(s, PanS(c.p)); return s > 0 ? s : 1; }
static float RowW(const Row &q) { float w = Gap() * (q.c.size() - 1); for (auto &c : q.c) w += PanW(c.p); return w; }
static float RowH(const Row &q) { float h = 0; for (auto &c : q.c) h = max(h, PanH(c.p)); return h; }
// A altura que a linha gostaria de ter: a do som cresce com os sons. 0 quando não muda nada.
static float RowWant(const Row &q)
{
	for (auto &c : q.c) if (c.p == 1 && (q.h <= 0 || (int)Snds().size() > SndBase(true))) return SndHigh() * PanS(1);
	return 0;
}
static float GrpWant(const std::vector<Row> &v) { float h = 0; bool any = false; for (auto &q : v) { const float w = RowWant(q); any |= w > 0; h += max(RowH(q), w); } return any ? h + Gap() * (v.size() - 1) : 0; }
static float GrpW(const std::vector<Row> &v) { float w = 0; for (auto &q : v) w = max(w, RowW(q)); return w; }
static float GrpH(const std::vector<Row> &v) { float h = v.empty() ? 0 : Gap() * (v.size() - 1); for (auto &q : v) h += RowH(q); return h; }
// O mínimo com um painel aberto e os outros recolhidos numa tirinha.
static float GrpLow(const std::vector<Row> &v) { float h = 0; for (auto &q : v) h = max(h, RowH(q)); return v.empty() ? 0 : h + (v.size() - 1) * (52 + Gap()); }
// Sem largura para ficar lado a lado, os painéis da linha vão um embaixo do outro.
static std::vector<Row> Flat(int s, float room)
{
	std::vector<Row> v;
	for (int i = 0; i < (int)grp[s].size(); i++) {
		Row q = grp[s][i];
		q.at = i;
		if (RowW(q) <= room || q.c.size() < 2) { v.push_back(q); continue; }
		for (auto &c : q.c) v.push_back({{{c.p, 1}}, 0, -1});
	}
	return v;
}
static void Chev(int s, RectF r, const wchar_t *icon, int bit);
static bool RowHas(const Row &q, int p) { for (auto &c : q.c) if (c.p == p) return true; return false; }
// Em pé: a altura natural de cada linha. Zero é a que fica com a sobra: o chat e os menus.
static float TallNat(const Row &q, float W)
{
	float h = 0, sum = 0;
	bool flex = false;
	for (auto &c : q.c) sum += c.w;
	for (auto &c : q.c) {
		if (c.p == P_PREV) { const float pw = (W - Gap() * (q.c.size() - 1)) * c.w / sum; h = max(h, 52 + (cfg.view == 2 ? pw / (16 / 9.f + 9 / 16.f) : pw * 9 / 16)); }
		else if (c.p == 4 || (c.p >= HOST0 && c.p < PAN_N)) flex = true;
		else h = max(h, c.p == 1 ? (cfg.soundUp ? 238.f : 152.f) * PanS(1) : c.p == 0 || c.p == 3 ? (432 + PlatExtra()) * PanS(c.p) : PanH(c.p));
	}
	return flex && !RowHas(q, P_PREV) ? 0 : h;
}
static void NavSize(float h, int rows);
static void GrpDraw(int s, const std::vector<Row> &v, RectF r, const wchar_t *icon, int bit)
{
	const float g = Gap(), strip = 52;
	const int n = (int)v.size();
	if (!n) return;
	// Não cabe tudo aberto? Os menos usados viram uma tirinha com o nome; um clique abre.
	std::vector<char> open(n, 1);
	std::vector<float> h(n), low(n);
	auto when = [&](int i) { double t = 0; for (auto &c : v[i].c) t = max(t, max(c.p == 3 && platCfg >= 0 ? 1e17 : usedAt[c.p], s > 3 ? 0. : c.p == 4 ? .3 : c.p == 3 ? .2 : c.p == 2 ? .1 : 0.)); return t; }; // sem uso ainda, o título fecha antes e o chat por último
	float room = r.Height - g * (n - 1);
	for (int i = 0; i < n; i++) low[i] = RowH(v[i]);
	for (int left = n;;) {
		float need = 0;
		for (int i = 0; i < n; i++) need += open[i] ? low[i] : strip;
		if (need <= room + 1 || left < 2) break;
		int k = -1;
		for (int i = 0; i < n; i++) if (open[i] && (k < 0 || when(i) <= when(k))) k = i;
		open[k] = 0;
		left--;
	}
	// O título tem sempre a altura dos dois campos; quem estica é o vizinho, como o chat.
	auto tit = [&](int i) { return n > 1 && v[i].c.size() == 1 && v[i].c[0].p == 2; };
	float sum = 0;
	int last = -1;
	for (int i = 0; i < n; i++) {
		h[i] = open[i] ? max(low[i], tit(i) ? 0.f : v[i].h) : strip;
		sum += h[i];
		if (open[i] && (last < 0 || tit(last) || (!tit(i) && (v[last].h > 0 || v[i].h <= 0)))) last = i;
	}
	for (int i = n - 1; i >= 0 && sum > room; i--) if (open[i]) { float d = min(sum - room, h[i] - low[i]); if (d > 0) { h[i] -= d; sum -= d; } }
	// O som pega primeiro o que sobra, depois a folga dos vizinhos. A prévia não perde nada.
	for (int i = 0; i < n; i++) if (open[i] && RowHas(v[i], 1)) {
		float d = RowWant(v[i]) - h[i];
		if (d <= 0) break;
		const float a = min(d, max(0.f, room - sum));
		h[i] += a; sum += a; d -= a;
		for (int j = n - 1; j >= 0 && d > 0; j--) if (j != i && open[j] && !RowHas(v[j], P_PREV)) { const float b = min(d, max(0.f, h[j] - low[j])); h[j] -= b; h[i] += b; d -= b; }
	}
	if (last >= 0) h[last] += room - sum;
	float y = r.Y;
	for (int i = 0; i < n; i++) {
		const Row &q = v[i];
		const int m = (int)q.c.size();
		float all = r.Width - g * (m - 1), tw = 0, x = r.X, over = 0, spare = 0;
		for (auto &c : q.c) tw += c.w;
		std::vector<float> w(m);
		for (int k = 0; k < m; k++) { w[k] = all * q.c[k].w / tw; over += max(0.f, PanW(q.c[k].p) - w[k]); spare += max(0.f, w[k] - PanW(q.c[k].p)); }
		for (int k = 0; k < m; k++) { float lo = PanW(q.c[k].p); w[k] = w[k] < lo ? lo : w[k] - (spare > 0 ? (w[k] - lo) * min(1.f, over / spare) : 0); }
		// Entrou um som: o painel dele alarga, e os vizinhos dão o lugar até o mínimo deles.
		for (int k = 0; k < m && m > 1; k++) if (q.c[k].p == 1) {
			float room2 = 0;
			for (int j = 0; j < m; j++) if (j != k) room2 += max(0.f, w[j] - PanW(q.c[j].p));
			const float d = min(room2, SndWide(w[k], PanS(1)) - w[k]);
			if (d <= 0) break;
			for (int j = 0; j < m; j++) if (j != k) w[j] -= d * max(0.f, w[j] - PanW(q.c[j].p)) / room2;
			w[k] += d;
		}
		// Sobrando largura, o som fica do tamanho dele e os vizinhos ganham o resto.
		int si = -1;
		for (int k = 0; k < m && m > 1; k++) if (q.c[k].p == 1) si = k;
		const float cap = si < 0 ? 0 : max(PanW(1), SndCap(PanS(1), all + PanW(1) - RowW(q) + g * (m - 1)));
		if (si >= 0 && !SndFree() && w[si] > cap) {
			float rest = 0;
			for (int j = 0; j < m; j++) if (j != si) rest += w[j];
			for (int j = 0; j < m; j++) if (j != si) w[j] += (w[si] - cap) * w[j] / rest;
			w[si] = cap;
		}
		if (si >= 0 && !SndFree() && !cfg.soundUp && w[si] > 360 * PanS(1) && w[si] < 544 * PanS(1)) { // largo demais para uma coluna, estreito para duas
			const float d = w[si] - 360 * PanS(1);
			w[si] -= d;
			w[si ? si - 1 : si + 1] += d;
		}
		// As plataformas são uma lista curta: não esticam. A sobra vai para um vizinho que não seja o som ou centraliza a fileira.
		if ((s == 1 || s == 2) && n == 1) for (int k = 0; k < m && m > 1; k++) if (q.c[k].p == 3) {
			const float d = w[k] - max(PanW(3), LISTW * PanS(3));
			if (d <= 0) break;
			platRoom = true;
			if (cfg.platWide) break;
			w[k] -= d;
			int to = -1;
			for (int j = 0; j < m; j++) if (j != k && j != si) to = j;
			if (to >= 0) w[to] += d; else x += d / 2;
		}
		const bool hasSnd = RowHas(q, 1);
		for (int k = 0; k < m; k++) {
			const int p = q.c[k].p;
			RectF b(x, y, w[k], h[i]);
			slotR[p] = b;
			Dye dye(PKey(p));
			if (open[i]) SlotPanel(p, b, s < 4 ? icon : nullptr, bit);
			else {
				std::wstring id = L"abre" + std::to_wstring(p);
				Panel(b);
				Hover(id, b, 22);
				Txt(PanName(p), RectF(b.X + 28, b.Y, b.Width - 70, b.Height), 16, SEMI, M().text);
				Icon(L"\uE70D", RectF(b.GetRight() - 40, b.Y, 24, b.Height), 13, M().soft);
				Ring(id, b, 22);
				Add(id, b, [p] { usedAt[p] = Now(); StartFade(); Redraw(); });
			}
			x += w[k];
			if (k + 1 < m && q.at >= 0) {
				const float x0 = b.X, a0 = w[k] + w[k + 1], lo = PanW(p), hi = a0 - PanW(q.c[k + 1].p), sw = tw * a0 / all;
				const int at = q.at;
				Grip(1000 + s * 1000 + i * 30 + k, RectF(x, y, g, h[i]), [=](float mx, float) {
					if (at >= (int)grp[s].size() || k + 1 >= (int)grp[s][at].c.size()) return;
					float f = min(hi, max(lo, mx - g / 2 - x0)) / a0;
					if ((int)grp[s][at].c.size() == m) for (int j = 0; j < m; j++) grp[s][at].c[j].w = tw * w[j] / all; // guarda o que está na tela
					if (hasSnd) SndBaseSet(false);
					grp[s][at].c[k].w = sw * f; grp[s][at].c[k + 1].w = sw * (1 - f);
					LayKeep();
				});
			}
			x += g;
		}
		y += h[i];
		if (i + 1 < n && open[i] && open[i + 1] && q.at >= 0 && v[i + 1].at >= 0 && (s == 4 || (!tit(i) && !tit(i + 1)))) {
			const float y0 = y - h[i], a0 = h[i] + h[i + 1], lo = low[i], hi = a0 - low[i + 1];
			const int at = q.at, bt = v[i + 1].at;
			Grip(5000 + s * 100 + i, RectF(r.X, y, r.Width, g), [=](float, float my) {
				if (at >= (int)grp[s].size() || bt >= (int)grp[s].size()) return;
				float f = min(hi, max(lo, my - g / 2 - y0));
				Row &u = grp[s][at], &d = grp[s][bt];
				if (RowHas(u, 1) || RowHas(d, 1)) SndBaseSet(true);
				if (s == 4) {
					// A barra tem o tamanho dela, as cenas têm altura fixa, e a linha do chat fica com a sobra.
					const float W = CW - 2 * Gap();
					auto put = [&](Row &q, float h) { if (RowHas(q, P_NAV)) NavSize(h, NavRows(W)); else if (!(q.c.size() == 1 && q.c[0].p == P_SCN) && !(q.h <= 0 && TallNat(q, W) <= 0)) q.h = h; };
					f = my - g / 2 - y0;
					put(u, min(a0 - 60, max(60.f, f))); put(d, min(a0 - 60, max(60.f, a0 - f)));
					LayKeep();
					return;
				}
				u.h = f; d.h = a0 - f;
				GrpKeep();
			});
		}
		y += g;
	}
}
static int NavAt();
static float NavT(bool side);
static void NavBar(RectF f, int rows);
// ---------- modo livre ----------
// Cada bloco vai para onde a pessoa quiser, do tamanho que quiser, até por cima dos outros. A ordem da lista é a das camadas.
struct FreeB { int p; RectF f; }; // f: pedaço da área livre, de 0 a 1, para acompanhar o tamanho da janela
static std::vector<FreeB> freeV[2];
static RectF freeA;
static int freeP = -1;
static RectF freeFrom;
static std::vector<RectF> guides;
static int FreeK() { return CH > CW; }
static bool FreeWant(int p)
{
	int s, q, c;
	if (p == P_PREV) return true;
	if (p == P_SCN) return tallOn;
	if (p == P_NAV) return cfg.nav[FreeK()] == 4;
	return GrpIn(0, 4, p, s, q, c) || (!p && picker) || (p == 3 && platCfg >= 0);
}
static void FreeKeep()
{
	std::wostringstream o;
	for (auto &b : freeV[FreeK()]) o << (b.p < PAN_N ? b.p : 100 + b.p - PAN_N) << L' ' << (int)lroundf(b.f.X * 20000) << L' ' << (int)lroundf(b.f.Y * 20000) << L' ' << (int)lroundf(b.f.Width * 20000) << L' ' << (int)lroundf(b.f.Height * 20000) << L' ';
	cfg.freeL[FreeK()] = o.str();
	if (!cfg.freeL[FreeK()].empty()) cfg.freeL[FreeK()].pop_back();
}
static bool Wide(RectF r) { return r.Width >= r.Height; }
// O menor tamanho em que o bloco ainda dá para ler. A beirada que a pessoa não puxou fica parada.
static float FreeMin(int p) { return p == P_PREV || p == P_NAV ? 1.f : min(PanS(p), max(PAN_MIN, min(1.f, .5f * dpiK / max(K, .01f)))); }
// Puxando pela beirada, o painel para quando a letra ainda está boa de ler. Quem já era menor que isso não cresce à força.
static RectF FreeLeast(int p, RectF r, RectF was, int dir)
{
	if (p == P_NAV || !dir) return r;
	const float s = p == P_PREV ? 1.f : max(FreeMin(p), min(PanS(p), .85f)), lw = min(was.Width, (p == P_PREV ? 420.f : PanW0(p)) * s), lh = min(was.Height, PanH0(p) * s), R = r.GetRight(), B = r.GetBottom();
	if (r.Width < lw) { r.Width = lw; if (dir & 1) r.X = R - lw; }
	if (r.Height < lh) { r.Height = lh; if (dir & 2) r.Y = B - lh; }
	return r;
}
static RectF FreeFit(int p, RectF r, int dir)
{
	const RectF o = r;
	float lw, lh, hw = freeA.Width, hh = freeA.Height;
	if (p == P_NAV) {
		if (Wide(r)) { lw = 480; const bool two = NavRows(max(lw, r.Width)) == 2; lh = two ? 96.f : 60.f; hh = two ? 200.f : 112.f; }
		else { lw = 60; hw = 220; lh = 520; }
	} else { lw = p == P_PREV ? 360.f : PanW0(p) * FreeMin(p); lh = PanH0(p) * FreeMin(p); }
	r.Width = min(freeA.Width, min(hw, max(lw, r.Width)));
	r.Height = min(freeA.Height, min(hh, max(lh, r.Height)));
	if (dir & 1) r.X = o.GetRight() - r.Width;
	if (dir & 2) r.Y = o.GetBottom() - r.Height;
	r.X = max(freeA.X, min(freeA.GetRight() - r.Width, r.X));
	r.Y = max(freeA.Y, min(freeA.GetBottom() - r.Height, r.Y));
	return r;
}
static RectF FreeR(const FreeB &b) { return FreeFit(b.p, RectF(freeA.X + b.f.X * freeA.Width, freeA.Y + b.f.Y * freeA.Height, b.f.Width * freeA.Width, b.f.Height * freeA.Height), 0); }
static RectF FreeF(RectF r) { return RectF((r.X - freeA.X) / freeA.Width, (r.Y - freeA.Y) / freeA.Height, r.Width / freeA.Width, r.Height / freeA.Height); }
static void FreeSync()
{
	static std::wstring seen[2] = {L"?", L"?"};
	const int k = FreeK();
	auto &v = freeV[k];
	if (seen[k] != cfg.freeL[k]) {
		v.clear();
		std::wistringstream in(cfg.freeL[k]);
		int p, x, y, w, h, have = 0;
		while (in >> p >> x >> y >> w >> h) {
			p = p >= 100 ? PAN_N + p - 100 : p;
			if (p < 0 || p >= PAN_ALL || have >> p & 1) continue;
			have |= 1 << p;
			v.push_back({p, RectF(x / 20000.f, y / 20000.f, w / 20000.f, h / 20000.f)});
		}
		if (v.empty()) { cfg.freeL[k].clear(); Redraw(); } // anotação estragada: recomeça de onde os blocos estavam
		seen[k] = cfg.freeL[k];
	}
	// O que acabou de entrar na home aparece por cima, perto do meio.
	for (int p = 0; p < PAN_ALL; p++) {
		if (!FreeWant(p) || std::any_of(v.begin(), v.end(), [p](const FreeB &b) { return b.p == p; })) continue;
		const float w = p == P_NAV ? 960.f : max(PanW(p), p == P_PREV ? 720.f : 320.f), h = p == P_NAV ? 76.f : max(PanH(p), p == P_PREV ? 480.f : 340.f), off = (v.size() % 5) * 26.f;
		const RectF r = FreeFit(p, RectF(freeA.X + (freeA.Width - w) / 2 + off, freeA.Y + (freeA.Height - h) / 2 + off, w, h), 0);
		v.push_back({p, FreeF(r)});
	}
}
static int FreeAt(float x, float y)
{
	auto &v = freeV[FreeK()];
	for (size_t i = v.size(); i--;) if (slotR[v[i].p].Contains(x, y)) return v[i].p;
	return -1;
}
static void FreeTop(int p, bool top = true)
{
	auto &v = freeV[FreeK()];
	for (size_t i = 0; i < v.size(); i++) if (v[i].p == p) {
		const FreeB b = v[i];
		v.erase(v.begin() + i);
		v.insert(top ? v.end() : v.begin(), b);
		FreeKeep();
		return;
	}
}
static bool FreeUnder(int p) // tem alguém por cima?
{
	bool past = false;
	for (auto &b : freeV[FreeK()]) {
		if (b.p == p) { past = true; continue; }
		if (past && slotR[b.p].Width > 1 && slotR[b.p].IntersectsWith(slotR[p])) return true;
	}
	return false;
}
// dir: 0 anda; 1 esquerda, 2 cima, 4 direita, 8 baixo.
static void FreeGrab(int p, int dir, float x, float y)
{
	if (freeP != p) {
		if (hypotf(x - slotDown.X, y - slotDown.Y) < 4) return; // só um clique
		freeP = p;
		freeFrom = slotR[p];
		FreeTop(p);
	}
	const float dx = x - slotDown.X, dy = y - slotDown.Y, g = Gap();
	RectF r = freeFrom;
	guides.clear();
	if (!dir) { r.X += dx; r.Y += dy; }
	if (dir & 1) { r.X += dx; r.Width -= dx; }
	if (dir & 4) r.Width += dx;
	if (dir & 2) { r.Y += dy; r.Height -= dy; }
	if (dir & 8) r.Height += dy;
	// Perto de outro bloco ou da beirada, encaixa sozinho. Segurando Ctrl, anda solto.
	if (GetKeyState(VK_CONTROL) >= 0) {
		std::vector<float> X{freeA.X, freeA.GetRight()}, Y{freeA.Y, freeA.GetBottom()};
		for (auto &b : freeV[FreeK()]) if (const RectF q = slotR[b.p]; b.p != p && q.Width > 1) {
			for (float v : {q.X, q.GetRight(), q.X - g, q.GetRight() + g}) X.push_back(v);
			for (float v : {q.Y, q.GetBottom(), q.Y - g, q.GetBottom() + g}) Y.push_back(v);
		}
		auto pull = [](const std::vector<float> &v, std::initializer_list<float> at, float &line) {
			float best = 8, d = 0;
			for (float a : at) for (float q : v) if (fabsf(q - a) < best) { best = fabsf(q - a); d = q - a; line = q; }
			return d;
		};
		float lx = -1, ly = -1;
		if (!dir) {
			r.X += pull(X, {r.X, r.GetRight()}, lx);
			r.Y += pull(Y, {r.Y, r.GetBottom()}, ly);
		} else {
			if (dir & 1) { const float d = pull(X, {r.X}, lx); r.X += d; r.Width -= d; }
			if (dir & 4) r.Width += pull(X, {r.GetRight()}, lx);
			if (dir & 2) { const float d = pull(Y, {r.Y}, ly); r.Y += d; r.Height -= d; }
			if (dir & 8) r.Height += pull(Y, {r.GetBottom()}, ly);
		}
		if (lx >= 0) guides.push_back(RectF(lx - .75f, freeA.Y, 1.5f, freeA.Height));
		if (ly >= 0) guides.push_back(RectF(freeA.X, ly - .75f, freeA.Width, 1.5f));
	}
	if (p == P_NAV && dir && r.Width < 60) r.Width = 60;
	r = FreeFit(p, FreeLeast(p, r, freeFrom, dir), dir);
	for (auto &b : freeV[FreeK()]) if (b.p == p) b.f = FreeF(r);
	FreeKeep();
}
static void FreeDrop() { if (freeP >= 0 || !guides.empty()) { freeP = -1; guides.clear(); Redraw(); } }
static void NvEdit(bool on);
static void FreeSet(bool on)
{
	if (Novo()) { NvEdit(on); return; }
	const int k = FreeK();
	StartFade();
	cfg.free[k] = on;
	if (on) { cfg.fold &= ~7; picker = 0; }
	if (page != PG_STUDIO || fxOn) Go(PG_STUDIO);
	SaveCfg();
	Say(on ? L"Modo livre: arraste qualquer bloco e puxe pelas beiradas." : L"Modo livre desligado. O seu desenho ficou guardado.");
	Redraw();
}
// Na primeira vez, o modo livre começa com tudo onde já estava.
static void FreeSeed(RectF a)
{
	freeA = a;
	auto &v = freeV[FreeK()];
	v.clear();
	if (prevR.Width > 1) slotR[P_PREV] = prevR;
	for (int p : {(int)P_PREV, (int)P_SCN, 0, 1, 2, 3, 4}) if (slotR[p].Width > 1) v.push_back({p, FreeF(slotR[p])});
	for (int p = HOST0; p < PAN_N; p++) if (slotR[p].Width > 1) v.push_back({p, FreeF(slotR[p])});
	if (NavAt() == 4 && navR.Width > 1) v.push_back({P_NAV, FreeF(navR)});
	FreeKeep();
	SaveCfg();
	Redraw();
}
// O que está embaixo não pode aparecer através do bloco de cima.
static void FreeHole(RectF r)
{
	if (!Glass()) { Fill(r, cfg.tight ? 10.f : 22.f, M().base); return; }
	G->SetCompositingMode(CompositingModeSourceCopy);
	SolidBrush b(Color((DWORD)(max(glassDark, .55f) * 255) << 24));
	G->FillRectangle(&b, r);
	G->SetCompositingMode(CompositingModeSourceOver);
}
static void FreeDots(int p, RectF L)
{
	Dye dye(p == P_PREV ? L"fundo" : p == P_SCN ? L"p0" : PKey(p));
	const std::wstring id = L"pega" + std::to_wstring(p);
	const float t = Anim(id + L"~h", hoverId == id || dragId == id ? 1.f : 0.f, 160), k = p == P_PREV ? 1.f : max(.5f, slotS[p]), z = (2.8f + .8f * t) * k;
	SolidBrush b(Color(Fade(Mix(M().faint, A().bg, t), max(t, Near(p)))));
	for (int i = 0; i < 6; i++) G->FillEllipse(&b, RectF(L.X + (8.4f + (i % 2) * 5.f) * k - z / 2, L.Y + (22.4f + (i / 2) * 5.f) * k - z / 2, z, z));
}
// Janela menor que a do dia em que a pessoa arrumou: quem não estava por cima de ninguém continua sem estar. Cede quem tem folga.
static void FreeApart()
{
	auto &v = freeV[FreeK()];
	for (int turn = 0; turn < 3; turn++) for (size_t i = 0; i < v.size(); i++) for (size_t j = 0; j < v.size(); j++) {
		if (i == j) continue;
		RectF &a = slotR[v[i].p], &b = slotR[v[j].p];
		if (a.Width < 1 || b.Width < 1 || !a.IntersectsWith(b)) continue;
		const RectF &x = v[i].f, &y = v[j].f;
		auto least = [](int p, bool tall) { return p == P_NAV ? 1e6f : tall ? PanH0(p) * FreeMin(p) : p == P_PREV ? 360.f : PanW0(p) * FreeMin(p); };
		if (x.GetBottom() <= y.Y + .001f) {
			float d = a.GetBottom() - b.Y;
			const float ca = min(d, max(0.f, a.Height - least(v[i].p, true))); a.Height -= ca; d -= ca;
			const float cb = min(d, max(0.f, b.Height - least(v[j].p, true))); b.Y += cb; b.Height -= cb;
		} else if (x.GetRight() <= y.X + .001f) {
			float d = a.GetRight() - b.X;
			const float ca = min(d, max(0.f, a.Width - least(v[i].p, false))); a.Width -= ca; d -= ca;
			const float cb = min(d, max(0.f, b.Width - least(v[j].p, false))); b.X += cb; b.Width -= cb;
		}
	}
}
static void FreeStudio(RectF a)
{
	freeA = a;
	GrpLoad();
	FreeSync();
	headPad = 0;
	slotOn = false;
	SlotClear();
	auto &v = freeV[FreeK()];
	for (auto &b : v) if (FreeWant(b.p)) slotR[b.p] = FreeR(b);
	FreeApart();
	prevR = slotR[P_PREV];
	preCut.clear();
	for (size_t i = 0; i < v.size(); i++) {
		const int p = v[i].p;
		const RectF r = slotR[p];
		if (r.Width < 1) continue;
		bool on = false, under = false; // por cima de alguém; embaixo de alguém
		for (size_t j = 0; j < v.size(); j++) if (j != i && slotR[v[j].p].Width > 1 && slotR[v[j].p].IntersectsWith(r)) (j < i ? on : under) = true;
		const float rad = cfg.tight ? 10.f : 22.f;
		if (on) {
			// Sombra leve e contorno: dá para ver onde um termina e o outro começa.
			for (int k = 6; k > 0; k--) { RectF q = r; q.Inflate(k * 1.5f, k * 1.5f); q.Y += 3; Fill(q, rad + k * 1.5f, 0x0E000000); }
			FreeHole(r);
		}
		sndSpots.erase(std::remove_if(sndSpots.begin(), sndSpots.end(), [&](auto &q) { return r.IntersectsWith(q.first); }), sndSpots.end());
		if (p != P_PREV) for (int k = 0; k < 5; k++) if (preVisible[k] && preRect[k].IntersectsWith(r)) preCut.push_back(r);
		// O bloco inteiro serve para pegar; os botões dele ficam por cima e continuam funcionando.
		auto hand = [&](RectF q, const std::wstring &id, int dir) {
			Hit h{q, nullptr, nullptr, 0, id};
			h.grab = [p, dir](float x, float y) { FreeGrab(p, dir, x, y); };
			hits.push_back(h);
		};
		const std::wstring n = std::to_wstring(p);
		if (cfg.freeLock) Add(L"solo" + n, r, [] {});
		else hand(r, L"pega" + n, 0);
		editOwn = under;
		SlotPanel(p, r);
		editOwn = false;
		if (on) Stroke(r, rad, DarkMode() ? 0x40FFFFFF : 0x30000000, 1);
		if (cfg.freeLock) continue;
		if (p != P_NAV) { const RectF q = p == P_PREV ? preGrab : r; if (q.Width > 1) { FreeDots(p, q); hand(RectF(q.X, q.Y + 8, 26, 38), L"pega" + n, 0); } }
		// Beiradas e cantos: puxar muda o tamanho.
		const float z = 6, c = 18;
		const std::wstring w = L"puxa" + n + L"_";
		hand(RectF(r.X, r.Y + c, z, r.Height - 2 * c), w + L"1", 1);
		hand(RectF(r.GetRight() - z, r.Y + c, z, r.Height - 2 * c), w + L"4", 4);
		hand(RectF(r.X + c, r.Y, r.Width - 2 * c, z), w + L"2", 2);
		hand(RectF(r.X + c, r.GetBottom() - z, r.Width - 2 * c, z), w + L"8", 8);
		for (int d : {3, 6, 9, 12}) {
			const RectF q(d & 1 ? r.X : r.GetRight() - 12, d & 2 ? r.Y : r.GetBottom() - 12, 12, 12);
			hand(q, w + std::to_wstring(d), d);
		}
		const std::wstring id = L"puxa" + n + L"_";
		const bool hot = !hoverId.compare(0, id.size(), id) || !dragId.compare(0, id.size(), id), held = freeP == p || !dragId.compare(L"pega" + n);
		const float t = Anim(L"livre~" + n, hot || held ? 1.f : 0.f, 140);
		if (t > .02f) Stroke(r, cfg.tight ? 10.f : 22.f, Mix(M().panel, A().bg, t), 1.5f);
	}
	for (RectF q : guides) Fill(q, 0, A().bg);
}
static bool freeSeed; // a próxima pintura guarda onde está cada bloco
// O café mora em cima da coluna do chat, com um tom que não é o do tema. Sem essa coluna na tela, ele fica na linha de cima.
static void Coffee();
static int CafeCol()
{
	if (page != PG_STUDIO || fxOn || tallOn || freeOn) return -1;
	GrpLoad();
	int s, q, c;
	for (int p : {4, 2}) if (GrpIn(0, 4, p, s, q, c) && (s == 0 || s == 3)) return s == 0 && picker ? -1 : cfg.fold & (s ? 4 : 1) ? -1 : s;
	return grp[3].empty() || cfg.fold & 4 ? -1 : 3;
}
static float Hue(DWORD c, float &sat)
{
	const float r = (c >> 16 & 255) / 255.f, g = (c >> 8 & 255) / 255.f, b = (c & 255) / 255.f, hi = max(r, max(g, b)), lo = min(r, min(g, b)), d = hi - lo;
	sat = hi > 0 ? d / hi : 0;
	if (d < .001f) return 0;
	const float h = hi == r ? (g - b) / d : hi == g ? 2 + (b - r) / d : 4 + (r - g) / d;
	return h < 0 ? h * 60 + 360 : h * 60;
}
// Âmbar, que é cor de café. Se o tema já for quente, entra um lilás ou um verde-água: sempre dá para notar, sem gritar.
static DWORD CafeTone()
{
	auto far_ = [](DWORD a, DWORD b) { float sa, sb; const float d = fabsf(Hue(a, sa) - Hue(b, sb)); return sb < .22f ? 180.f : min(d, 360 - d); };
	DWORD best = 0;
	float most = -1;
	for (DWORD t : {0xFFF0A23Cu, 0xFFB69CFFu, 0xFF52C9C0u}) {
		const float d = min(far_(t, A().bg), far_(t, M().panel));
		if (d > 36) return t;
		if (d > most) most = d, best = t;
	}
	return best;
}
static RectF cafeR; // onde ela está na home, para a miniatura dos temas
static void CafeStrip(RectF r)
{
	cafeR = r;
	const float rad = cfg.tight ? 10.f : 22.f;
	const DWORD t = CafeTone();
	Shrink z(L"cafe", r);
	Panel(r);
	Fill(r, rad, (t & 0xFFFFFF) | (DarkMode() ? 0x2E000000 : 0x52000000));
	Hover(L"cafe", r, rad);
	const wchar_t *n = L"Me pague um café";
	const float w = min(TextW(n, 16, SEMI), r.Width - 62), x = r.X + (r.Width - w - 30) / 2;
	Icon(L"\uE0FF", RectF(x, r.Y, 20, r.Height), 18, DarkMode() ? t : Mix(t, 0xFF000000, .55f));
	Txt(n, RectF(x + 30, r.Y, w + 6, r.Height), 16, SEMI, M().text);
	Ring(L"cafe", r, rad);
	Add(L"cafe", r, Coffee);
}
static void Studio(RectF a)
{
	platSide = platRoom = false;
	sideMax = 0;
	if (freeOn) { FreeStudio(a); return; }
	freeSeed = cfg.free[FreeK()];
	headPad = Tall() ? 0.f : 40.f;
	slotOn = !Tall();
	float g = Gap(), head = 52;
	int *D = cfg.dock;
	if (Tall()) {
		// Monitor em pé: tudo empilhado. Cada parte sai do lugar pelos pontinhos e muda de altura pela divisa.
		GrpLoad();
		TallSync();
		SlotClear();
		prevR = RectF();
		auto v = Flat(4, a.Width);
		for (auto &q : v) if (q.h <= 0 || RowHas(q, P_NAV) || (q.c.size() == 1 && q.c[0].p == P_SCN)) q.h = TallNat(q, a.Width);
		GrpDraw(4, v, a, L"", 0);
		Handles();
		return;
	}
	// Barra no meio: fica entre a prévia e os painéis de baixo.
	const bool mid = NavAt() == 4;
	const int rows = a.Width >= 1900 ? 1 : 2;
	const float nh = mid ? rows == 2 ? 2 * NavT(false) - 24 : NavT(false) : 0, nb = mid ? nh + g : 0, H = a.Height - nb;
	// A prévia manda no tamanho: o espaço que sobra vai para as colunas, nunca vira buraco em volta dela.
	bool tight = a.Width < 1080;
	GrpLoad();
	const bool low3 = RegionOf(3) == 1 || RegionOf(3) == 2;
	platSide = low3 && !grp[3].empty();
	const float zl = GrpS(grp[0]), zr = GrpS(grp[3]);
	const bool roomy = a.Width >= 1900;
	float lw = (tight ? 218.f : roomy ? 270.f : 236.f) * zl, rw = (tight ? 240.f : roomy ? 330.f : 292.f) * zr;
	SlotClear();
	const bool le = grp[0].empty() && !picker, re = grp[3].empty(), be = grp[1].empty() && grp[2].empty(), two = !grp[1].empty() && !grp[2].empty();
	const float gl = le ? 0 : g, gr = re ? 0 : g, gb = be ? 0 : g, side = a.Width - gl - gr - 496;
	auto Rr = Flat(3, side - (le ? 0 : 218.f * zl));
	const float rmin = GrpW(Rr);
	auto Ll = Flat(0, side - rmin);
	const float lmin = max(picker ? 218.f : 0.f, GrpW(Ll)), most = a.Width - gl - gr - lmin - rmin;
	auto B1 = Flat(1, two ? (most - g) / 2 : most), B2 = Flat(2, two ? (most - g) / 2 : most);
	// Painéis empilhados embaixo não podem espremer a prévia: antes disso, os menos usados se recolhem.
	const float zb = max(grp[1].empty() ? 0.f : GrpS(grp[1]), grp[2].empty() ? 0.f : GrpS(grp[2]));
	const float minSh = be ? 0 : min(H - head - g - 160, max(max(GrpLow(B1), GrpLow(B2)), min(H - head - g - 300, max(GrpH(B1), GrpH(B2)))));
	lw = le ? 0 : max(lw, lmin);
	rw = re ? 0 : max(rw, rmin);
	float ph = H - head - gb - minSh, cw = a.Width - lw - rw - gl - gr, extra = cw - ph * (cfg.view == 2 && !cfg.two ? 16 / 9.f + 9 / 16.f : 16 / 9.f);
	if (extra > 0) {
		float l = le ? 0 : min(extra * .4f, 100.f), q = re ? 0 : min(extra - l, 230.f);
		lw += l;
		rw += q;
	}
	if (D[0] && !le) lw = max(lmin, (float)D[0]);
	if (D[1] && !re) rw = max(rmin, (float)D[1]);
	// A prévia é sempre a maior: nenhuma coluna puxada passa da metade que é dela.
	const float cmin = max(max(496.f, a.Width * .5f), GrpW(B1) + GrpW(B2) + (two ? g : 0)); // o som e o título lado a lado precisam disso
	cw = a.Width - lw - rw - gl - gr;
	if (cw < cmin) { float d = min(cmin - cw, rw - rmin); rw -= d; cw += d; }
	if (cw < cmin) { float d = min(cmin - cw, lw - lmin); lw -= d; cw += d; }
	bool fl = cfg.fold & 1 && !picker && !le, fb = cfg.fold & 2 && !be && !(low3 && !platSide && platCfg >= 0), fr = cfg.fold & 4 && (platCfg < 0 || (low3 && !platSide)) && !re;
	const float lfull = lw, rfull = rw;
	float tl = Anim(L"dobra~l", fl ? 1.f : 0.f, 380), tb = Anim(L"dobra~b", fb ? 1.f : 0.f, 380), tr = Anim(L"dobra~r", fr ? 1.f : 0.f, 380);
	if (freeSeed) tl = tb = tr = 0;
	if (!le) lw += (64 - lw) * tl;
	if (!re) rw += (64 - rw) * tr;
	cw = a.Width - lw - rw - gl - gr;
	// O que a imagem não usa em altura vai para os painéis de baixo, também no Completo, que é mais baixo.
	const float need = cfg.two ? ph : (cfg.view == 1 ? ph : cw / (cfg.view == 2 ? 16 / 9.f + 9 / 16.f : 16 / 9.f)) + 48;
	ph = min(ph, need);
	float sh = be ? 0 : max(minSh, min(H - head - g - ph, 460.f * min(1.f, zb)));
	if (D[2] && !be) sh = max(minSh, min(H * .46f, max(sh, (float)D[2])));
	// O som deitado, com mais sons do que cabem, empurra a divisa para cima; a prévia guarda o lugar dela.
	if (!be && (!D[2] || (int)Snds().size() > SndBase(true))) {
		const float want = max(GrpWant(B1), GrpWant(B2)), top = H - head - g - 300;
		if (want <= top || !cfg.soundUp) sh = max(sh, min(top, want)); // de pé, meia fileira a mais não ajuda ninguém
	}
	const float sfull = sh;
	if (!be) sh += (56 - sh) * tb;
	RectF L(a.X, a.Y, lw, a.Height), C(a.X + lw + gl, a.Y, cw, a.Height), R(a.GetRight() - rw, a.Y, rw, a.Height);
	// Enquanto a coluna abre ou fecha, o conteúdo fica do tamanho final e é só revelado.
	auto part = [&](RectF seen, RectF full, std::function<void(RectF)> fn) {
		if (seen.Width > full.Width - 1 && seen.Height > full.Height - 1) { fn(full); return; }
		Region was;
		G->GetClip(&was);
		G->SetClip(seen, CombineModeIntersect);
		size_t from = hits.size();
		fn(full);
		HitClip(from, seen);
		G->SetClip(&was);
	};
	const int cafeAt = CafeCol();
	cafeR = RectF();
	auto cafe = [&](int s, RectF &q) { if (cafeAt != s) return; CafeStrip(RectF(q.X, q.Y, q.Width, 48)); q.Y += 48 + g; q.Height -= 48 + g; };
	if (picker) PickPanel(L);
	else if (fl) FoldCol(L, true);
	else if (!le) part(L, RectF(L.X, L.Y, lfull, L.Height), [&](RectF q) { cafe(0, q); GrpDraw(0, Ll, q, L"\uE76B", 1); });
	prevR = RectF(C.X, C.Y, C.Width, C.Height - sh - gb - nb);
	PreviewBox(prevR);
	if (mid) {
		NavBar(RectF(C.X, prevR.GetBottom() + g, C.Width, nh), rows);
		const float yb = prevR.GetBottom() + g + nh;
		Grip(90, RectF(C.X, prevR.GetBottom(), C.Width, g), [=](float, float my) { NavSize(yb - my - g / 2, rows); });
	}
	float all = C.Width - (two ? g : 0), top = C.GetBottom() - sh;
	// Sem ninguém mexer na divisa, o som de pé fica compacto e o vizinho ganha o resto.
	auto snd = [](const std::vector<Row> &v) { return v.size() == 1 && v[0].c.size() == 1 && v[0].c[0].p == 1; };
	const float cap = SndCap(PanS(1), all - (snd(B1) ? GrpW(B2) : GrpW(B1)));
	float want = D[3] ? (snd(B1) ? SndWide(all * D[3] / 1000.f, PanS(1)) : snd(B2) ? all - SndWide(all - all * D[3] / 1000.f, PanS(1)) : all * D[3] / 1000.f) : snd(B1) ? cap : snd(B2) ? all - cap : all * .5f;
	if (SndFree() && D[3]) {} else if (snd(B1)) want = min(want, cap); else if (snd(B2)) want = max(want, all - cap);
	float half = grp[1].empty() ? 0 : grp[2].empty() ? all : min(all - GrpW(B2), max(GrpW(B1), want));
	// As plataformas são uma lista curta: num lugar largo ela não estica, e o conjunto fica no meio, embaixo da prévia.
	auto lone = [](const std::vector<Row> &v) { return v.size() == 1 && v[0].c.size() == 1 && v[0].c[0].p == 3; };
	const float list = LISTW * PanS(3);
	float sideA = half, sideB = all - half;
	for (int s : {0, 1}) {
		float &w = s ? sideB : sideA;
		const float lo = max(list, GrpW(s ? B2 : B1));
		if (!lone(s ? B2 : B1) || w <= lo) continue;
		platRoom = true;
		if (!cfg.platWide) w = lo;
	}
	const float inset = (all - sideA - sideB) / 2;
	if (fb) {
		std::vector<int> ps;
		for (int s : {1, 2}) for (auto &q : grp[s]) for (auto &c : q.c) ps.push_back(c.p);
		float w1 = (C.Width - g * (ps.size() - 1)) / ps.size();
		for (size_t i = 0; i < ps.size(); i++) {
			RectF q(C.X + i * (w1 + g), top, w1, sh);
			slotR[ps[i]] = q;
			Dye dye(PKey(ps[i]));
			Panel(q);
			Txt(PanName(ps[i]), RectF(q.X + 28, q.Y + 12, q.Width - 80, 30), 18, SEMI, M().text);
			Chev(ps[i], q, L"\uE70E", 2);
		}
	} else if (!be) part(RectF(C.X, top, C.Width, sh), RectF(C.X, top, C.Width, sfull), [&](RectF q) {
		GrpDraw(1, B1, RectF(q.X + inset, q.Y, sideA, q.Height), L"\uE70D", 2);
		GrpDraw(2, B2, RectF(q.GetRight() - inset - sideB, q.Y, sideB, q.Height), L"\uE70D", 2);
	});
	if (platSide && platCfg >= 0) PlatSide(R);
	else if (fr) FoldCol(R, false);
	else if (!re) part(R, RectF(R.X, R.Y, rfull, R.Height), [&](RectF q) { cafe(3, q); GrpDraw(3, Rr, q, L"\uE76C", 4); });
	if (!fl && !le) Grip(0, RectF(C.X - g, a.Y, g, a.Height), [a, D, g, lmin](float x, float) { D[0] = Pull(x - a.X - g / 2, lmin); });
	if (!fr && !re) Grip(1, RectF(R.X - g, a.Y, g, a.Height), [a, D, g, rmin](float x, float) { D[1] = Pull(a.GetRight() - x - g / 2, rmin); });
	if (!fb && !be) Grip(2, RectF(C.X, top - g, C.Width, g), [C, D, g, zb](float, float y) { D[2] = Pull(C.GetBottom() - y - g / 2, 270 * zb); SndBaseSet(true); });
	if (two && !fb) Grip(3, RectF(C.X + inset + sideA, top, g, sh), [x0 = C.X + inset, D, all](float x, float) { D[3] = (int)max(1.f, min(1000.f, (x - x0) / all * 1000)); SndBaseSet(false); });
	Handles();
}
// As opções de saída do OBS, com o nome de cada uma. Valem na próxima vez que a live ou a gravação começar.
static void NavPut(int at, int near_, int z);
static void Advanced(float x, float y, float w, int tab)
{
	const bool busy = Busy() || cfg.ultra;
	auto pick = [&](const wchar_t *id, const wchar_t *t, std::vector<std::wstring> o, std::vector<int> v, int &val) {
		int sel = 0;
		for (int i = 0; i < (int)v.size(); i++) if (v[i] == val) sel = i;
		return Pick(w, id, t, o, sel, [&val, v](int i) {
			if (&val == &cfg.cRes || &val == &cfg.cFps) {
				if (cfg.quality != 3) SetWindowTextW(edits[E_BIT], std::to_wstring(LiveQual().kbps).c_str());
				cfg.quality = 3;
			}
			val = v[i];
			Redraw();
		}, !busy);
	};
	auto rate = [&](const wchar_t *id, const wchar_t *t, int val, float top, std::function<void(int)> fn) -> Line {
		return {54, [=](RectF r) {
			const float name = min(TextW(t, 15, SEMI), r.Width * .4f);
			Txt(t, RectF(r.X + 16, r.Y, name + 2, r.Height), 15, SEMI, M().text);
			Help(t, r.X + 24 + name, r.Y + r.Height / 2);
			const float sx = r.X + max(200.f, name + HelpW(t) + 36), sw = r.GetRight() - 124 - sx;
			if (!busy && sw > 60) Slider(id, RectF(sx, r.Y + 7, sw, 40), sqrtf(min(1.f, max(0.f, (val - 1000) / top))), [fn, top](float v) { fn(1000 + (int)(v * v * top / 500 + .5f) * 500); });
			Txt(Kbps(val), RectF(r.GetRight() - 116, r.Y, 100, r.Height), 14, SEMI, M().soft, 2);
		}};
	};
	if (tab == 1) {
		// Mexer aqui passa a qualidade para "Minha".
		Qual q = LiveQual();
		if (cfg.quality != 3) { cfg.cRes = q.h == 720 ? 0 : 1; cfg.cFps = q.fps == 60; }
		Group(x, y, w, L"Vídeo", {
			pick(L"avres", L"Resolução", {L"480p", L"720p", L"900p", L"1080p", L"1440p", L"4K"}, {3, 0, 2, 1, 4, 5}, cfg.cRes),
			pick(L"avfps", L"Quadros por seg.", {L"30", L"60"}, {0, 1}, cfg.cFps),
			rate(L"avbit", L"Bitrate do vídeo", q.kbps, 49000, [](int k) { cfg.quality = 3; SetWindowTextW(edits[E_BIT], std::to_wstring(k).c_str()); }),
			pick(L"avesc", L"Filtro de escala", {L"Bilinear", L"Bicúbico", L"Lanczos"}, {0, 1, 2}, cfg.aScale)});
		Group(x, y, w, L"Áudio", {pick(L"avaud", L"Bitrate do som", {L"96", L"128", L"160", L"192", L"256", L"320"}, {96, 128, 160, 192, 256, 320}, cfg.aAudio)});
		Group(x, y, w, L"", {
			pick(L"avenc", L"Codificador", {L"Automático", L"Placa de vídeo", L"Processador"}, {0, 1, 2}, cfg.aEnc),
			pick(L"avrc", L"Controle da taxa", {L"CBR, fixa", L"VBR, variável"}, {0, 1}, cfg.aRate),
			pick(L"avkey", L"Quadro-chave", {L"1 s", L"2 s", L"3 s", L"4 s"}, {1, 2, 3, 4}, cfg.aKey),
			pick(L"avpre", L"Predefinição", {L"P1", L"P2", L"P3", L"P4", L"P5", L"P6", L"P7"}, {0, 1, 2, 3, 4, 5, 6}, cfg.aPreset),
			pick(L"avpro", L"Perfil", {L"high", L"main", L"baseline"}, {0, 1, 2}, cfg.aProf),
			pick(L"avbf", L"Quadros B", {L"0", L"1", L"2", L"3", L"4"}, {0, 1, 2, 3, 4}, cfg.aBf)});
		Group(x, y, w, L"Internet", {pick(L"avrec", L"Tentar reconectar", {L"Não", L"10 vezes", L"20 vezes", L"50 vezes"}, {0, 10, 20, 50}, cfg.aTries)});
		Txt(cfg.ultra ? L"O modo ultra leve usa 720p a 30 quadros. Desligue em Geral para mudar." : busy ? L"Para mudar, encerre a live, a gravação e os clipes." : cfg.quality == 3 && cfg.cRes > 3 ? L"1440p e 4K são para o YouTube. Nas outras plataformas, prefira 1080p." : L"Na dúvida, deixe como está. P1 é mais leve, P7 é mais bonito.", RectF(x + 16, y - 10, w - 32, 36), 13, REG, busy || (cfg.quality == 3 && cfg.cRes > 3) ? M().warn : M().soft, 0, true);
		pageEnd = y + 30;
		return;
	}
	if (cfg.rRes && !cfg.recQ) cfg.recQ = 1;
	std::vector<std::wstring> cn{L"H.264"};
	std::vector<int> cv{0};
	if (HasCodec(1)) { cn.push_back(L"HEVC"); cv.push_back(1); }
	if (HasCodec(2)) { cn.push_back(L"AV1"); cv.push_back(2); }
	Group(x, y, w, L"Vídeo", {
		pick(L"rgres", L"Resolução", {L"1080p", L"1440p", L"4K"}, {0, 1, 2}, cfg.rRes),
		pick(L"rgfp", L"Quadros por seg.", {L"30", L"60"}, {0, 1}, cfg.rFps),
		pick(L"rgq", L"Qualidade", {L"Leve", L"Equilibrado", L"Máximo", L"Personalizado"}, {0, 1, 2, 3}, cfg.recQ),
		rate(L"rgb", L"Bitrate", RecQual().kbps, 149000, [](int k) { cfg.recQ = 3; cfg.rBit = k; }),
		Sw(w, L"duasg", L"Salvar também na vertical", L"Cada gravação e cada clipe viram dois arquivos.", cfg.both, [] { BothSet(!cfg.both); SaveCfg(); Redraw(); })});
	Group(x, y, w, L"Arquivos", {
		pick(L"rgc", L"Formato do vídeo", cn, cv, cfg.rCodec),
		pick(L"rgf", L"Arquivo", {L"MP4", L"MKV", L"MOV"}, {0, 1, 2}, cfg.rFmt),
		pick(L"rgdv", L"Dividir o arquivo", {L"Não", L"15 min", L"30 min", L"60 min"}, {0, 15, 30, 60}, cfg.rCut),
		pick(L"rgo", L"Ao terminar", {L"Abrir a pasta", L"Não abrir"}, {1, 0}, cfg.recOpen),
		{66, [](RectF p) {
			const float room = p.Width - 150;
			Txt(L"Pasta das gravações", RectF(p.X + 16, p.Y + 13, room, 20), 15, SEMI, M().text);
			// Caminho comprido: tira o começo, porque o nome da pasta está no fim.
			std::wstring dir = RecDir();
#ifndef _WIN32
			dir = PxMostra(dir);
#endif
			for (size_t at; TextW(dir, 13, REG) > room && (at = dir.find_first_of(L"\\/", 2)) != std::wstring::npos;) dir = L"\u2026" + dir.substr(at);
			Txt(dir, RectF(p.X + 16, p.Y + 34, room, 18), 13, REG, M().soft);
			Button(L"rgp", RectF(p.GetRight() - 114, p.Y + 14, 100, 38), L"Trocar", 0, [] {
				std::wstring d = PickFile(true);
				if (!d.empty()) { cfg.recDir = d; SaveCfg(); Say(L"As próximas gravações vão para essa pasta."); }
			});
		}}});
	Txt(busy ? L"Para mudar, encerre a live, a gravação e os clipes." : L"HEVC e AV1 deixam o arquivo menor com a mesma qualidade, mas alguns programas não abrem. MKV não se perde se o PC desligar no meio. O 4K fica mais nítido quando o monitor ou o jogo passa de 1080p.", RectF(x + 16, y - 10, w - 32, 60), 13, REG, busy ? M().warn : M().soft, 0, true);
	pageEnd = y + 50;
}
static RectF liveArea;
static int liveOff, liveMax;
static void Live(RectF a)
{
	float g = Gap(), lw = (a.Width - g) * .54f;
	RectF L(a.X, a.Y, lw, a.Height), R(a.X + lw + g, a.Y, a.Width - lw - g, a.Height);
	if (hostOn) { lw = a.Width; L = RectF(a.X, a.Y, lw, 630); R = RectF(a.X, a.Y + 630, lw, a.Height - 630); }
	Panel(L);
	Title(L"Plataformas", L.X + 24, L.Y + 20, 300);
	Txt(L"Ligue quantas quiser. Todas recebem a live ao mesmo tempo.", RectF(L.X + 24, L.Y + 52, lw - 48, 20), 14, REG, M().soft);
	const bool more = PlatShown() < P_COUNT;
	// Os campos aparecem só nas ligadas: a lista fica curta e rola se precisar.
	const RectF view(L.X + 6, L.Y + 84, lw - 12, L.Height - 92);
	liveArea = view;
	float tall = more ? 52.f : 0.f;
	auto high = [lw](int i) { return 52 + (62 + PlatNeed(i, RectF(0, 0, lw - 64, 1), false)) * Anim(L"lpalto" + std::to_wstring(i), cfg.plat[i] ? 1.f : 0.f, 300); };
	for (int i = 0; i < P_COUNT; i++) if (PlatSee(i)) tall += high(i) + 8;
	liveMax = max(0, (int)ceilf(tall - view.Height));
	liveOff = max(0, min(liveOff, liveMax));
	float y = view.Y + 2 - liveOff;
	const size_t from = hits.size();
	Region was;
	G->GetClip(&was);
	G->SetClip(view, CombineModeIntersect);
	for (int i = 0; i < P_COUNT; i++) {
		if (!PlatSee(i)) continue;
		const float h = high(i);
		RectF r(L.X + 16, y, lw - 32, h);
		y += h + 8;
		if (r.GetBottom() < view.Y || r.Y > view.GetBottom()) continue;
		Fill(r, 16, M().block);
		PlatformBadge(i, r.X + 14, r.Y + 12, 28);
		Txt(PLAT[i], RectF(r.X + 54, r.Y + 12, 120, 28), 16, SEMI, M().text);
		DWORD c;
		std::wstring st = StateText(i, c);
		if (cfg.plat[i]) Txt(st, RectF(r.X + 150, r.Y + 12, r.Width - 230, 28), 13, REG, c, 2);
		RectF t(r.X, r.Y + 6, r.Width - 14, 40);
		std::wstring id = L"lp" + std::to_wstring(i);
		Switch(id, t, cfg.plat[i]);
		RectF th(t.GetRight() - 44, r.Y + 13, 44, 26);
		Ring(id, th, 13);
		Add(id, RectF(th.X - 8, r.Y + 4, 60, 44), [i] { PlatToggle(i); });
		if (!cfg.plat[i]) continue;
		Region keep;
		G->GetClip(&keep);
		G->SetClip(r, CombineModeIntersect);
		const float ey = r.Y + 60;
		editOwn = h < 113.5f || ey < view.Y || ey + 42 > view.GetBottom(); // abrindo ou meio escondido, o campo é só desenho
		if (i == P_TWITCH) {
			float bw = min(220.f, (r.Width - 38) / 2);
			TwitchButton(L"lentra", RectF(r.X + 14, ey, bw, 42));
			EditAt(E_KEY0 + i, RectF(r.X + 24 + bw, ey, r.Width - 38 - bw, 42));
		} else if (i < P_KICK)
			EditAt(E_KEY0 + i, RectF(r.X + 14, ey, r.Width - 28, 42));
		else {
			float w = (r.Width - 38) / 2;
			EditAt(SrvEdit(i), RectF(r.X + 14, ey, w, 42));
			EditAt(E_KEY0 + i, RectF(r.X + 24 + w, ey, w, 42));
		}
		editOwn = false;
		PlatNeed(i, RectF(r.X + 16, ey + 46, r.Width - 32, 1), true);
		G->SetClip(&keep);
	}
	if (more) Button(L"lmais", RectF(L.X + 16, y, lw - 32, 44), L"Adicionar plataforma", 0, PlatAddMenu, L"\uE710");
	HitClip(from, view);
	G->SetClip(&was);
	if (liveMax) Roll(L"live", RectF(L.GetRight() - 8, view.Y + 4, 4, view.Height - 8), liveOff / (float)liveMax, view.Height / tall, [](float f) { liveOff = decltype(liveOff)(f * liveMax + .5f); });
	bool busy = Busy();
	Panel(R);
	float x = R.X + 16, w = R.Width - 32;
	y = R.Y + 14;
	auto head = [&](const wchar_t *t) { Txt(t, RectF(x + 8, y, w, 26), 18, SEMI, M().text); Help(t, x + 18 + TextW(t, 18, SEMI), y + 14); y += 34; };
	head(L"Qualidade da live");
	QualitySeg(L"qual", RectF(x, y, w, 42), false);
	y += w > 300 ? 48 : 92;
	if (cfg.quality == 3) {
		float h = (w - 8) / 2;
		Seg(L"cres", RectF(x, y, h, 38), {L"720p", L"900p", L"1080p"}, cfg.cRes == 0 ? 0 : cfg.cRes == 2 ? 1 : 2, [](int i) { cfg.cRes = i == 2 ? 1 : i == 1 ? 2 : 0; Redraw(); }, !busy);
		Seg(L"cfps", RectF(x + h + 8, y, h, 38), {L"30 fps", L"60 fps"}, cfg.cFps, [](int i) { cfg.cFps = i; Redraw(); }, !busy);
		y += 44;
		auto setBit = [](float v) { SetWindowTextW(edits[E_BIT], std::to_wstring(1000 + (int)(v * v * 98 + .5f) * 500).c_str()); };
		if (!busy) Slider(L"cbit", RectF(x + 8, y, w - 220, 40), sqrtf(min(1.f, max(0.f, (cfg.cBit - 1000) / 49000.f))), setBit);
		EditAt(E_BIT, RectF(x + w - 196, y, 110, 40));
		Txt(L"kbps", RectF(x + w - 76, y, 70, 40), 14, SEMI, M().text);
		y += 44;
		int n = 0;
		for (bool b : cfg.plat) n += b;
		std::wstring t = cfg.plat[P_TWITCH] && cfg.cBit > 6000 ? L"A Twitch pede até 6.000 kbps. Acima disso, ela pode recusar." : L"Sua internet precisa enviar " + Kbps(max(n, 1) * (LiveQual().kbps + 160)) + L" ao todo.";
		Txt(t, RectF(x + 8, y, w - 16, 20), 13, REG, cfg.plat[P_TWITCH] && cfg.cBit > 6000 ? M().warn : M().soft);
		y += 28;
	} else {
		const wchar_t *q[] = {L"720p, 30 fps, 3.000 kbps. Para internet fraca.", L"720p, 60 fps, 4.500 kbps. Boa para a maioria.", L"1080p, 60 fps, 6.000 kbps. Pede internet boa."};
		Txt(q[cfg.quality], RectF(x + 8, y, w - 16, 20), 13, REG, M().soft);
		y += 28;
	}
	head(L"Atraso da live");
	Seg(L"atr", RectF(x, y, w, 42), {L"Sem", L"10 s", L"30 s", L"1 min", L"2 min"}, cfg.delay, DelayPick, DelayCan());
	y += 48;
	if (AnyLive() && DelayCan()) {
		const wchar_t *const t = L"Dá para mudar com a live no ar. Ao aumentar, a imagem fica parada até completar.";
		const float h = TextH(Tr(t), w - 16, 13, REG);
		Txt(t, RectF(x + 8, y, w - 16, h + 6), 13, REG, M().soft, 0, true);
		y += max(0.f, h - 18);
	}
	else if (AnyLive()) Txt(L"Para mudar, encerre a live, a gravação e os clipes.", RectF(x + 8, y, w - 16, 20), 13, SEMI, M().warn);
	else Txt(L"Contra ghost: quem assiste vê o jogo atrasado.", RectF(x + 8, y, w - 16, 20), 13, REG, M().soft);
	y += 30;
	{
		// Cada plataforma recebe a versão deitada ou em pé.
		const int shown = max(1, PlatShown()), per = shown > 5 ? (shown + 1) / 2 : shown;
		const float cw = (w - 8 * (per - 1)) / per;
		for (int i = 0, at = 0; i < P_COUNT; i++) {
			if (!PlatSee(i)) continue;
			RectF c(x + at % per * (cw + 8), y + at / per * 68.f, cw, 60);
			at++;
			std::wstring id = L"pe" + std::to_wstring(i);
			Fill(c, 14, M().block);
			Hover(id, c, 14);
			PlatformBadge(i, c.X + cw / 2 - 25, c.Y + 9, 22);
			ViewIcon(cfg.up[i] ? 2 : 1, c.X + cw / 2 + 7, c.Y + 20, M().text);
			Txt(cfg.up[i] ? L"Vertical" : L"Horizontal", RectF(c.X, c.Y + 36, cw, 18), 12, SEMI, M().soft, 1);
			Ring(id, c, 14);
			Add(id, c, [i] { UpSet(i, !cfg.up[i]); });
		}
		y += PlatShown() > 5 ? 136 : 68;
	}
	if (R.GetBottom() - y < 130) return;
	RectF kb(x, y, w, min(R.GetBottom() - y - 16, w < 420 ? 172.f : 126.f));
	Fill(kb, 16, M().block);
	Txt(L"Onde pego a chave?", RectF(kb.X + 16, kb.Y + 12, kb.Width - 32, 22), 15, SEMI, M().text);
	Txt(L"Twitch: Painel do criador > Configurações > Transmissão.\nYouTube: Studio > Criar > Transmitir ao vivo.\nAs outras também mostram o endereço do servidor.\nA chave fica só neste PC. Não mostre para ninguém.", RectF(kb.X + 16, kb.Y + 38, kb.Width - 32, kb.Height - 44), 13, REG, M().soft, 0, true);
}
static void DevList(int what, const std::wstring &id, float x, float &y, float w, std::wstring &sel, std::function<void()> apply, int maxN)
{
	auto &v = devs[what];
	bool any = false;
	for (auto &d : v) any |= d.id == sel;
	int n = 0;
	const float top = y;
	if (!v.empty()) Rules(x, y, w, std::vector<float>(max(1, min(maxN, (int)v.size())), 48.f));
	const bool was = flat;
	flat = true;
	for (auto &d : v) {
		if (n >= maxN) break;
		bool s = any ? d.id == sel : n == 0;
		std::wstring did = d.id;
		if (what == 2 && naming == 6100 + n) {
			EditAt(E_NAME, RectF(x + 6, y + 4, w - 118, 40));
			Button(L"menok", RectF(x + w - 104, y + 5, 98, 38), L"Salvar", 1, NameDone);
			y += 48;
			n++;
			continue;
		}
		if (what == 2) RoundIcon(id + std::to_wstring(n) + L"n", RectF(x + w - 43, y + 8, 32, 32), L"\uE70F", [n, now = d.name.substr(0, d.name.find(L": "))] { NameStart(6100 + n, now); });
		Choice(id + std::to_wstring(n), RectF(x, y, what == 2 ? w - 48 : w, 48), d.name, s, [&sel, did, apply] { sel = did; apply(); Redraw(); });
		y += 48;
		n++;
	}
	flat = was;
	if (y > top) y += 10;
	if (v.empty()) { Txt(L"Nada encontrado. Conecte e abra esta tela de novo.", RectF(x, y, w, 40), 14, REG, M().soft, 0, true); y += 44; }
}
static void NvSide(RectF &a, float lw);
static void NvPanels(float x, float &y, float w);
static RectF Split(RectF a, float lw)
{
	if (hostOn) return a;
	if (Novo()) { NvSide(a, lw); Panel(a); return a; }
	if (Tall()) {
		float ph = 52 + a.Width * 9 / 16;
		PreviewBox(RectF(a.X, a.Y, a.Width, ph));
		RectF L(a.X, a.Y + ph + 12, a.Width, a.Height - ph - 12);
		Panel(L);
		return L;
	}
	lw = min(560.f, max(lw, a.Width - 12 - (a.Height - 52) * 16 / 9));
	RectF R(a.X + lw + 12, a.Y, a.Width - lw - 12, a.Height);
	// Prévia colada no cabeçalho, sem flutuar no meio da tela.
	R.Height = min(R.Height, 52 + R.Width * 9 / 16);
	PreviewBox(R);
	RectF L(a.X, a.Y, lw, a.Height);
	Panel(L);
	return L;
}
static void LangSet(int i);
static void ResetAsk();
static void TrayToggle();
static void VoiceToggle();
static void Hotkeys();
static void UpSet(int i, bool v);
static const wchar_t *TRANS[] = {L"Corte", L"Suave", L"Escurecer", L"Clarear", L"Empurrar", L"Subir", L"Cobrir", L"Cortina", L"Diagonal", L"Círculo", L"Zoom", L"Desfocar", L"Pixels", L"Persiana", L"Giro", L"Falha", L"Faixas", L"Neon", L"Fogo", L"Raio", L"Ondas", L"Seu nome"};
static unsigned TransCor(int i);
static std::wstring TransText();
static float TransTheme(float x, float y, float w);
static void TransSet(int i);
static_assert(sizeof TRANS / sizeof *TRANS == TROCA_N, "nomes das transicoes");
// Um desenho pequeno da transição, no instante t. O cinza é a cena que sai; o destaque, a que entra.
static void TransArt(RectF r, int k, float t, bool lit)
{
	const DWORD a = M().raised, b = lit || !Lean() ? A().bg : Mix(M().raised | 0xFF000000, M().text, .34f); // só a escolhida e a que está sob o mouse têm cor
	const float W = r.Width, H = r.Height;
	Region was;
	G->GetClip(&was);
	GraphicsPath clip;
	float d = 20;
	clip.AddArc(r.X, r.Y, d, d, 180, 90); clip.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
	clip.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90); clip.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
	clip.CloseFigure();
	Fill(r, d / 2, a);
	G->SetClip(&clip, CombineModeIntersect);
	auto box = [&](float x, float y, float w, float h, DWORD c) { if (w > .2f && h > .2f) { SolidBrush q((Color(c))); G->FillRectangle(&q, RectF(r.X + x, r.Y + y, w, h)); } };
	SolidBrush fb((Color(b)));
	const float cx = r.X + W / 2, cy = r.Y + H / 2, big = hypotf(W, H) / 2;
	switch (k) {
	case 0: if (t >= .5f) box(0, 0, W, H, b); break;
	case 1: box(0, 0, W, H, Fade(b, t)); break;
	case 2: case 3: {
		DWORD m = k == 2 ? 0xFF000000 : 0xFFFFFFFF;
		if (t > .5f) box(0, 0, W, H, b);
		box(0, 0, W, H, Fade(m, 1 - fabsf(2 * t - 1)));
		break;
	}
	case 4: case 6: case 7: box(k == 7 ? 0 : W * (1 - t), 0, W * t, H, b); if (k == 4) box(W * (1 - t) - 2, 0, 2, H, M().panel | 0xFF000000); break;
	case 5: box(0, H * (1 - t), W, H * t, b); break;
	case 8: { float q = (W + H) * t; PointF p[] = {{r.X, r.Y}, {r.X + q, r.Y}, {r.X, r.Y + q}}; G->FillPolygon(&fb, p, 3); break; }
	case 9: G->FillEllipse(&fb, RectF(cx - big * t, cy - big * t, big * t * 2, big * t * 2)); break;
	case 10: { float z = .35f + .65f * t; box(W * (1 - z) / 2, H * (1 - z) / 2, W * z, H * z, Fade(b, t)); break; }
	case 11: for (int i = 0; i < 6; i++) { float z = min(1.f, max(0.f, t * 1.6f - i * .12f)); box(W * (5 - i) / 12, H * (5 - i) / 12, W * (2 + 2 * i) / 12, H * (2 + 2 * i) / 12, Fade(b, z * .45f)); } if (t > .9f) box(0, 0, W, H, Fade(b, (t - .9f) * 10)); break;
	case 12: for (int y = 0; y < 5; y++) for (int x = 0; x < 9; x++) if (((x * 7 + y * 13 + x * y * 3) % 17) / 17.f < t) box(W * x / 9, H * y / 5, W / 9 + 1, H / 5 + 1, b); break;
	case 13: for (int x = 0; x < 6; x++) box(W * x / 6, 0, W / 6 * t, H, b); break;
	case 14: { GraphicsState st = G->Save(); G->TranslateTransform(cx, cy); G->RotateTransform((t - 1) * 90); float z = .2f + .8f * t; SolidBrush q(Color(Fade(b, min(1.f, t * 1.6f)))); G->FillRectangle(&q, RectF(-W * z / 2, -H * z / 2, W * z, H * z)); G->Restore(st); break; }
	case 16: case 17: case 21: {
		// Faixas na diagonal, com as cores da pessoa. No nome, elas cobrem tudo e depois saem.
		const DWORD c1 = lit || !Lean() ? 0xFF000000 | TransCor(0) : Mix(M().raised | 0xFF000000, M().text, .5f), c2 = lit || !Lean() ? 0xFF000000 | TransCor(1) : Mix(M().raised | 0xFF000000, M().text, .22f);
		const float L = W + H * .5f;
		auto band = [&](float to, DWORD c) { if (to <= 0) return; SolidBrush q((Color(c))); const PointF p[] = {{r.X - 1, r.Y - 1}, {r.X + to, r.Y - 1}, {r.X + to - H * .5f, r.GetBottom() + 1}, {r.X - 1, r.GetBottom() + 1}}; G->FillPolygon(&q, p, 4); };
		if (k == 16) { const float f = L * 1.4f * t; band(f, c1); band(f - L * .12f, c2); band(f - L * .34f, 0xFFFFFFFF); band(f - L * .37f, b); }
		else if (k == 17) { const float f = L * t; band(f + 5, c1); band(f + 2, 0xFFFFFFFF); band(f, b); band(f - 6, c2); band(f - 8, b); }
		else {
			const float f = L * 1.5f * min(1.f, t * 3), g = L * 1.3f * max(0.f, t * 3 - 2);
			band(f, c1); band(f - L * .14f, c2); band(f - L * .28f, 0xFF0C0D12);
			if (t > .26f && t < .74f) { rawText = true; Txt(TransText(), RectF(r.X + 6, r.Y, W - 12, H), min(19.f, H * .36f), SEMI, 0xFFFFFFFF, 1); rawText = false; }
			band(g, c2); band(g - L * .12f, b);
		}
		break;
	}
	case 18: case 20: {
		const DWORD c1 = lit || !Lean() ? 0xFF000000 | TransCor(0) : Mix(M().raised | 0xFF000000, M().text, .5f), c2 = lit || !Lean() ? 0xFF000000 | TransCor(1) : Mix(M().raised | 0xFF000000, M().text, .22f);
		auto wave = [&](float up, DWORD c, float ph) {
			if (up <= -H * .1f) return;
			std::vector<PointF> p{{r.X - 1, r.GetBottom() + 1}};
			for (int i = 0; i <= 24; i++) { const float x = i / 24.f; p.push_back({r.X + x * W, r.GetBottom() - up + (k == 20 ? sinf(x * 9 + ph + t * 7) * H * .07f : (sinf(x * 23 + ph * 3) + sinf(x * 41 + ph * 7 + t * 9)) * H * .07f)}); }
			p.push_back({r.GetRight() + 1, r.GetBottom() + 1});
			SolidBrush q((Color(c)));
			G->FillPolygon(&q, p.data(), (INT)p.size());
		};
		const float f = H * 1.65f * t;
		wave(f, k == 20 ? c1 : c2, 0); wave(f - H * (k == 20 ? .18f : .1f), k == 20 ? c2 : c1, 2); wave(f - H * (k == 20 ? .4f : .2f), b, 4);
		break;
	}
	case 19: {
		const DWORD c1 = lit || !Lean() ? 0xFF000000 | TransCor(0) : Mix(M().raised | 0xFF000000, M().text, .5f);
		static const float Z[] = {.02f, -.05f, .04f, -.03f, .05f, -.02f};
		std::vector<PointF> p, q;
		const float o = W * .6f * max(0.f, t * 1.3f - .3f);
		for (int i = 0; i < 6; i++) { const float x = cx + Z[i] * W, y = r.Y - 1 + (H + 2) * i / 5; p.push_back({x - o, y}); q.insert(q.begin(), {x + o, y}); }
		std::vector<PointF> all = p;
		all.insert(all.end(), q.begin(), q.end());
		if (o > .5f) G->FillPolygon(&fb, all.data(), (INT)all.size());
		Pen e(Color(c1), 2.5f);
		if (t > .05f && o < W * .55f) { G->DrawLines(&e, p.data(), 6); G->DrawLines(&e, q.data(), 6); }
		break;
	}
	case 15: for (int y = 0; y < 7; y++) { float o = ((y * 37 + (int)(t * 9) * 11) % 13 - 6) / 6.f * W * .16f * (1 - fabsf(2 * t - 1)); if ((y * 5 % 7) / 7.f < t) box(o, H * y / 7, W, H / 7 + 1, b); } break;
	}
	G->SetClip(&was);
}
static void TransPage(float x, float y, float w, float end)
{
	const int cols = hostOn ? 2 : 4, lines = (TROCA_N + cols - 1) / cols;
	float cw = (w - (cols - 1) * 10) / cols, gh = min(118.f, max(92.f, (end - y - 60) / lines)), th = gh - 34;
	static std::wstring over;
	static double since;
	if (hoverId != over) { over = hoverId; since = Now(); }
	for (int i = 0; i < TROCA_N; i++) {
		RectF r(x + (i % cols) * (cw + 10), y + (i / cols) * gh, cw, gh - 8);
		std::wstring id = L"troca" + std::to_wstring(i);
		bool on = cfg.trans == i, hot = hoverId == id;
		Fill(r, 14, on ? Mix(M().block | 0xFF000000, A().bg, Glass() ? 0.f : .16f) & (Glass() ? M().block : 0xFFFFFFFF) : M().block);
		float t = .5f;
		if (hot && motion) { t = (float)fmod((Now() - since) / 1000, 1.3); t = min(1.f, t); t = t * t * (3 - 2 * t); moving = true; }
		TransArt(RectF(r.X + 6, r.Y + 6, r.Width - 12, th - 6), i, t, on || hot);
		if (i == 3 && !DarkMode()) Stroke(RectF(r.X + 6.5f, r.Y + 6.5f, r.Width - 13, th - 7), 9, M().raised, 1);
		Txt(TRANS[i], RectF(r.X + 8, r.Y + th + 1, r.Width - 16, 24), 13, SEMI, on ? M().text : M().soft, 1);
		if (on) { RectF o = r; o.Inflate(-1, -1); Stroke(o, 13, A().bg, 2.5f); }
		Ring(id, r, 14);
		Add(id, r, [i] { TransSet(i); SceneFade(); SaveCfg(); Say(i ? L"Troque de cena para ver ao vivo." : L"A cena troca na hora, sem efeito."); });
	}
	y += lines * gh + 10;
	wchar_t s[24];
	swprintf_s(s, L"%.2f s", cfg.transMs / 1000.f);
	for (wchar_t *q = s; *q; q++) if (*q == L'.') *q = L',';
	Txt(L"Duração", RectF(x + 4, y, 120, 40), 14, SEMI, cfg.trans ? M().text : M().faint);
	Slider(L"trocat", RectF(x + 120, y, w - 200, 40), (cfg.transMs - 100) / 1900.f, [](float v) { cfg.transMs = 100 + (int)lroundf(v * 38) * 50; });
	Txt(s, RectF(x + w - 70, y, 66, 40), 14, SEMI, cfg.trans ? M().text : M().faint, 2);
	y += 50;
	if (cfg.trans >= TROCA_TEMA) y = TransTheme(x, y, w);
	pageEnd = y;
}
// Configurações, separadas como no OBS.
// Todas as opções moram nesta lista, em quatro grupos. tab -1 é uma página própria; as outras são abas de Opções.
struct Sec { const wchar_t *group, *name, *icon; int page, tab; };
static const Sec SECS[] = {
	{L"Live", L"Transmitir", L"\uE93E", PG_LIVE, -1},
	{nullptr, L"Painel da live", L"\uE9D2", PG_DASH, -1},
	{nullptr, L"Convidados", L"\uE716", PG_GUEST, -1},
	{nullptr, L"Bot do chat", L"\uE99A", PG_CONF, 16},
	{nullptr, L"Gravação", L"\uE7C8", PG_CONF, 2},
	{nullptr, L"Edição", L"\uE7AC", PG_CONF, 12},
	{nullptr, L"Clipes", L"\uE8C6", PG_CLIPS, -1},
	{nullptr, L"Pausa", L"\uE769", PG_PAUSE, -1},
	{L"Imagem e som", L"Webcam", L"\uE714", PG_CAM, -1},
	{nullptr, L"Tela", L"\uE7F4", PG_CONF, 4},
	{nullptr, L"Som", L"\uE767", PG_SOUND, -1},
	{nullptr, L"Transições", L"\uE8AB", PG_CONF, 10},
	{nullptr, L"Overlays", L"\uE771", PG_CONF, 18},
	{L"Aparência", L"Temas", L"\uE790", PG_LOOK, -1},
	{nullptr, L"Painéis", L"\uE8A9", PG_CONF, 6},
	{nullptr, L"Deck", L"\uE75F", PG_DECK, -1},
	{L"Programa", L"Perfil", L"\uE77B", PG_CONF, 14},
	{nullptr, L"Geral", L"\uE713", PG_CONF, 0},
	{nullptr, L"Meus estúdios", L"\uE80F", PG_CONF, 11},
	{nullptr, L"Atalhos", L"\uE765", PG_CONF, 5},
	{nullptr, L"Comando de voz", L"\uE720", PG_CONF, 13},
	{nullptr, L"Acessibilidade", L"\uE776", PG_CONF, 15},
	{nullptr, L"Idioma", L"\uE774", PG_CONF, 8},
	{nullptr, L"Plugins", L"\uEA86", PG_CONF, 9},
	{nullptr, L"Avançado", L"\uE9E9", PG_CONF, 7},
	{nullptr, L"Privacidade e termos", L"\uEA18", PG_CONF, 17},
	{nullptr, L"Ajuda", L"\uE897", PG_CONF, 19},
	{nullptr, L"Me pague um café", L"\uE0FF", PG_CONF, 20},
};
enum { SEC_N = sizeof SECS / sizeof *SECS };
static int SecAt() { for (int i = 0; i < SEC_N; i++) if (SECS[i].page == page && (SECS[i].tab < 0 || SECS[i].tab == confTab)) return i; return -1; }
static void SecGo(int i) { if (page != SECS[i].page || confTab != SECS[i].tab) StartFade(); if (SECS[i].tab >= 0) confTab = SECS[i].tab; Go(SECS[i].page); }
static bool DotHas(int p);
static bool secMore, secFits; // secFits: o menu inteiro cabe na altura da janela
static bool SecRare(int i) { const int t = SECS[i].tab; return SECS[i].page == PG_CONF && (t == 12 || t == 10 || t == 11 || t == 5 || t == 13 || t == 9 || t == 7 || t == 17); }
static bool SecSee(int i) { return SECS[i].page == PG_CONF ? !cfg.lean || secMore || secFits || !SecRare(i) || i == SecAt() : cfg.lean && SECS[i].page == PG_LOOK && !DotHas(PG_LOOK); }
static void SideNav(RectF L)
{
	Dye dye(L"nav");
	const int cur = SecAt();
	Panel(L);
	// As que têm bolinha própria ficam fora daqui; o resto aparece todo, separado por assunto.
	const wchar_t *head[SEC_N] = {}, *g = nullptr;
	int n = 0, gs = 0;
	// Cabendo tudo, o menu já vem aberto. "Mais" só aparece em janela baixa.
	int every = 0;
	for (int i = 0; i < SEC_N; i++) every += SECS[i].page == PG_CONF || (SECS[i].page == PG_LOOK && !DotHas(PG_LOOK));
	secFits = !cfg.lean || (L.Height - 20 - 4 * (L.Height < 640 ? 22.f : 28.f)) / every >= 27;
	const bool more = cfg.lean && !secFits;
	for (int i = 0; i < SEC_N; i++) {
		if (SECS[i].group) g = SECS[i].group;
		if (!SecSee(i)) continue;
		n++;
		if (g) { head[i] = g; g = nullptr; gs++; }
	}
	const float hh = L.Height < 640 ? 22.f : more ? 32.f : 28.f, ch = min(42.f, (L.Height - 20 - gs * hh) / (n + more));
	float ys[SEC_N] = {}, y = L.Y + 8;
	for (int i = 0; i < SEC_N; i++) if (SecSee(i)) { if (head[i]) y += hh; ys[i] = y; y += ch; }
	const float at = Anim(L"sec~y", cur < 0 ? 0 : ys[cur]);
	if (cur >= 0) Fill(RectF(L.X + 10, at + 1, L.Width - 20, ch - 2), min(12.f, ch / 2 - 1), SelBg());
	for (int i = 0; i < SEC_N; i++) {
		if (!SecSee(i)) continue;
		RectF q(L.X + 10, ys[i] + 1, L.Width - 20, ch - 2);
		if (head[i]) Txt(head[i], RectF(L.X + 20, ys[i] - 20, L.Width - 36, 18), 12, SEMI, M().soft);
		std::wstring id = L"sec" + std::to_wstring(i);
		if (i != cur) Hover(id, q, 12);
		DWORD c = Mix(M().text, SelFg(), cur < 0 ? 0 : max(0.f, 1 - fabsf(at - ys[i]) / ch));
		Icon(SECS[i].icon, RectF(q.X + 12, q.Y, 18, q.Height), 14, c);
		Txt(SECS[i].name, RectF(q.X + 40, q.Y, q.Width - 46, q.Height), 14, SEMI, c);
		Ring(id, q, 12);
		Add(id, q, [i] { SecGo(i); });
	}
	if (more) {
		RectF q(L.X + 10, y + 1, L.Width - 20, ch - 2);
		Hover(L"secmais", q, 12);
		Icon(secMore ? L"\uE70E" : L"\uE70D", RectF(q.X + 12, q.Y, 18, q.Height), 11, M().soft);
		Txt(L"Mais", RectF(q.X + 40, q.Y, q.Width - 46, q.Height), 14, SEMI, M().soft);
		Ring(L"secmais", q, 12);
		Add(L"secmais", q, [] { secMore = !secMore; Redraw(); });
	}
}
// ---------- edição automática ----------
static void ShowFile(std::wstring f);
enum { WM_EDIT = WM_APP + 12 };
static void EditPost(EditResult *r) { if (!PostMessageW(wnd, WM_EDIT, 0, (LPARAM)r)) delete r; }
static void EditFile(const std::wstring &f) { if (Falta(L"Cortar os silêncios sozinho")) return; EditAdd(f, cfg.cutMode, cfg.cutMs, EditPost); EditPause(Busy()); }
static std::wstring Took(int s)
{
	if (s < 60) return std::to_wstring(s) + L" s";
	if (s < 3600) return std::to_wstring((s + 30) / 60) + L" min";
	return std::to_wstring(s / 3600) + L"h" + (s / 60 % 60 < 10 ? L"0" : L"") + std::to_wstring(s / 60 % 60);
}
static void EditEnd(EditResult *r)
{
	EngineLog("edicao " + std::to_string(r->code) + ": " + r->log);
	switch (r->code) {
	case ED_OK:
		Say(L"Vídeo editado salvo: " + Took(r->was) + L" → " + Took(r->now));
		if (cfg.recOpen && !Busy()) ShowFile(r->out);
		break;
	case ED_NONE: Say(L"Não havia silêncio para cortar."); break;
	case ED_MUTE: Say(L"Esse vídeo não tem som para guiar os cortes.", true); break;
	case ED_FORMAT: Say(L"O Windows não abre esse formato. Grave em H.264.", true); break;
	case ED_DISK: Say(L"Sem espaço no disco para o vídeo editado.", true); break;
	case ED_CANCEL: Say(L"Edição cancelada. O original continua lá."); break;
	default: Say(L"A edição falhou. O original continua lá.", true);
	}
	delete r;
	Redraw();
}
static void KeysPage(RectF R);
static void KeyRow(const std::wstring &id, RectF r, const wchar_t *t, int act);
static void EditPage(float x, float y, float w)
{
	static const int MS[] = {1000, 2000, 3000, 5000, 10000};
	int at = 1;
	for (int i = 0; i < 5; i++) if (cfg.cutMs == MS[i]) at = i;
	Group(x, y, w, L"", {
		Sw(w, L"edauto", L"Cortar os silêncios sozinho", L"Quando a gravação termina, sai outro vídeo já cortado. O original fica guardado.", cfg.cut, [] { if (!cfg.cut && Falta(L"Cortar os silêncios sozinho")) return; cfg.cut = !cfg.cut; SaveCfg(); Redraw(); }),
		Pick(w, L"edmodo", L"Cortar quando", {L"Ninguém fala", L"Não há som nenhum"}, cfg.cutMode, [](int i) { cfg.cutMode = i; SaveCfg(); Redraw(); }),
		Pick(w, L"edms", L"Silêncio a partir de", {L"1 s", L"2 s", L"3 s", L"5 s", L"10 s"}, at, [](int i) { cfg.cutMs = MS[i]; SaveCfg(); Redraw(); })});
	Group(x, y, w, L"", {Sw(w, L"edlive", L"Gravar toda live", L"A gravação começa e termina junto com a live.", cfg.recLive, [] { cfg.recLive = !cfg.recLive; SaveCfg(); Redraw(); })});
	const int p = EditPercent();
	if (p < 0) Button(L"edfile", RectF(x, y, w, 48), L"Escolher um vídeo para cortar", 1, [] {
		if (Falta(L"Escolher um vídeo para cortar")) return;
		std::wstring f = PickFile(false, L"Vídeos", L"*.mp4;*.mkv;*.mov");
		if (!f.empty()) { EditFile(f); Say(L"Cortando os silêncios…"); Redraw(); }
	}, L"\uE8C6");
	else {
		RectF q(x, y, w, 64);
		Fill(q, 16, M().block);
		int left = EditLeft();
		Txt(EditWaiting() ? std::wstring(L"Esperando a live ou a gravação acabar") : L"Cortando os silêncios: " + std::to_wstring(p) + L"%", RectF(q.X + 16, q.Y + 10, q.Width - 140, 22), 14, SEMI, M().text);
		if (left) Txt(L"Mais " + std::to_wstring(left) + L" na fila", RectF(q.X + 16, q.Y + 10, q.Width - 140, 22), 13, REG, M().soft, 2);
		RectF b(q.X + 16, q.Y + 42, q.Width - 140, 6);
		Fill(b, 3, M().raised);
		if (p) Fill(RectF(b.X, b.Y, max(6.f, b.Width * p / 100), 6), 3, A().bg);
		Button(L"edstop", RectF(q.GetRight() - 112, q.Y + 13, 100, 38), L"Cancelar", 0, [] { EditCancel(); });
	}
	y += 76;
	Txt(L"O vídeo cortado sai em H.264, na mesma pasta, com “editado” no nome. Durante uma live ou gravação a edição espera, para não pesar no PC.", RectF(x + 16, y - 8, w - 32, 40), 13, REG, M().soft, 0, true);
	pageEnd = y + 36;
}
static void BlkForm(bool block);
static void ProfilePage(float x, float y, float w);
static void AccessPage(float x, float y, float w);
static int confOff, confMax, confWas = -1;
#include "sobre.inl"
#include "nova.inl"
#include "ultra.inl"
static void ArtPage(RectF R, float x, float y, float w);
static void HelpPage(float x, float y, float w);
static void CafePage(float x, float y, float w);
static void ConfPage(RectF R, float x, float y, float w, float h)
{
	switch (confTab) {
	case 0:
		VerCard(x, y, w);
		UltraCard(x, y, w);
		Group(x, y, w, L"Programa", {
			Sw(w, L"gban", L"Ao fechar, deixar na bandeja", L"O app continua ligado, do lado do relógio.", cfg.tray, [] { TrayToggle(); SaveCfg(); Redraw(); }),
			Sw(w, L"ghid", L"Esconder o Belero Stream", L"Esta janela não aparece na live nem na gravação.", cfg.hideApp, [] { HideApp(!cfg.hideApp); SaveCfg(); Redraw(); }),
			Sw(w, L"gsoft", L"Desfocar as prévias", L"Quando o Belero Stream aparece na live, as prévias dele saem desfocadas.", cfg.preSoft, SoftFlip),
			Sw(w, L"guso", L"Mostrar o consumo", Novo() ? L"" : L"CPU, placa de vídeo, memória e quadros, ao lado do Pausar.", (cfg.use & 1) != 0, [] { UseToggle(); SaveCfg(); Redraw(); }),
			Sw(w, L"gpro", L"Webcam sempre pronta", L"Aparece na hora. A luz da câmera fica acesa.", cfg.camReady, [] { cfg.camReady = !cfg.camReady; ApplyScene(); SaveCfg(); Redraw(); })});
		Group(x, y, w, L"Ao vivo", {
			Sw(w, L"gcuida", L"Ajustar a qualidade sozinho", L"Se a internet ficar fraca, a imagem fica mais leve para a live não cair.", cfg.care, CareFlip),
			Sw(w, L"gmudo", L"Avisar do microfone mudo", L"Quando você fala, ao vivo ou gravando, com ele desligado.", cfg.micTell, MicTellFlip),
			To(L"gconf", L"Conferir tudo antes da live", CkOpen, L"\uE73E")});
		Group(x, y, w, L"Um monitor", {
			Sw(w, L"gone", L"Modo um monitor", L"Ao minimizar, ficam só a webcam e a barrinha.", cfg.one, [] { OneToggle(); SaveCfg(); Redraw(); }),
			Sw(w, L"onec", L"Webcam flutuante", L"", cfg.oneCam, [] { cfg.oneCam = !cfg.oneCam; SaveCfg(); Redraw(); }),
			Sw(w, L"onem", L"Miniatura da live", L"", cfg.oneMini, [] { cfg.oneMini = !cfg.oneMini; SaveCfg(); Redraw(); }),
			To(L"oneb", L"Lugar da barrinha", MenuBarAt)});
		Group(x, y, w, L"Ajuda", {
			To(L"glog", L"Ver o registro do app", [] { ShellExecuteW(wnd, L"open", (dataDir + L"\\log.txt").c_str(), nullptr, nullptr, SW_SHOWNORMAL); }),
			To(L"gpas", L"Abrir a pasta do app", [] { OpenDir(dataDir); }),
			To(L"gfeed", L"Mandar feedback", Feedback),
			To(L"gcafe", L"Me pague um café", Coffee, L"\uE0FF"),
			To(L"gpriv", L"Privacidade e termos", [] { confTab = 17; StartFade(); Redraw(); }),
			To(L"gzera", L"Redefinir tudo", ResetAsk, L"\uE72C", true),
			{52, [](RectF r) {
				Txt(L"Versão", RectF(r.X + 16, r.Y, r.Width - 140, r.Height), 15, SEMI, M().text);
				float e = r.GetRight() - 16;
				if (VerOwn() && !verSt) { const float b = TextW(L"Procurar atualização", 14, SEMI) + 32; Button(L"gproc", RectF(r.GetRight() - 10 - b, r.Y + 8, b, 36), L"Procurar atualização", 0, [] { VerAsk(true); Say(L"Procurando…"); }); e -= b + 6; }
				Txt(L"" VERSAO, RectF(e - 100, r.Y, 100, r.Height), 14, REG, M().soft, 2);
			}}});
		if (VerOwn()) {
			Group(x, y, w, L"", {Sw(w, L"gavis", L"Avisar quando sair versão nova", L"", cfg.verTell, [] { cfg.verTell = !cfg.verTell; SaveCfg(); Redraw(); })});
		}
		pageEnd = y - 22;
		break;
	case 2: Advanced(x, y, w, 2); break;
	case 4:
		Label(L"Monitor", x + 16, y, w); y += 28;
		DevList(2, L"mon", x, y, w, cfg.monId, [] { cfg.winId.clear(); ApplyMonitor(); }, 4);
		y += 12;
		Group(x, y, w, L"", {
			Sw(w, L"vfill", L"Preencher a tela, sem faixas pretas", L"", cfg.fillScreen, [] { cfg.fillScreen = !cfg.fillScreen; ApplyScene(); SaveCfg(); Redraw(); }),
			Sw(w, L"vcur", L"Mostrar o mouse", L"", cfg.cursor, [] { cfg.cursor = !cfg.cursor; ApplyMonitor(); SaveCfg(); Redraw(); })});
		Group(x, y, w, L"", {To(L"venq", L"Enquadrar a tela", FrameStart), To(L"vfil", L"Filtros da tela", [] { FxOpen(-3); })});
		pageEnd = y - 22;
		break;
	case 5: KeysPage(R); break;
	case 13:
	{
		std::vector<Line> v{Sw(w, L"avo", L"Simone, assistente de voz", L"Diga “clipa isso” a qualquer hora. Para o resto, chame: “Simone, pausa a live”.", cfg.voice, [] { VoiceToggle(); SaveCfg(); Redraw(); })};
		if (cfg.voice) v.push_back({46, [](RectF s) {
			// Mostra na hora se a voz está chegando: a pessoa fala e vê.
			const int q = voiceSt;
			const bool got = Now() - voiceGot < 4000, huh = !got && Now() - voiceHuh < 4000;
			if (got || huh) moving = true;
			const wchar_t *t = got ? L"Entendi." : huh ? L"Não entendi. Fale de novo." : q == 2 ? L"Ouvindo você…" : q == 1 ? L"Pronta. Pode falar." : q == 4 ? simAprende ? L"Aprendendo o nome…" : L"Abrindo a Simone…" : q == 5 ? L"Pensando…" : L"O Windows parou a escuta. Religando…";
			const float v = Anim(L"vozbola", q == 2 ? 1.f : 0.f, 200), d = 10 + 6 * v, cy = s.Y + s.Height / 2;
			SolidBrush b(Color(got ? M().ok : huh || q == 3 ? M().warn : Mix(M().faint, A().bg, q ? 1.f : 0.f)));
			G->FillEllipse(&b, s.X + 24 - d / 2, cy - d / 2, d, d);
			const float tw = TextW(t, 14, SEMI) + 4;
			Txt(t, RectF(s.X + 42, s.Y, tw, s.Height), 14, SEMI, M().text);
			if (SimUp() && !voiceSaid.empty() && Now() - voiceSaidAt < 12000) {
				moving = true;
				rawText = true;
				Txt(Tr(L"Ouvi:") + L" " + voiceSaid, RectF(s.X + 54 + tw, s.Y, s.Width - 70 - tw, s.Height), 14, REG, M().soft, 2);
				rawText = false;
			}
		}});
		v.push_back(Sw(w, L"avf", L"Responder falando", L"Ao vivo ou gravando, a resposta aparece só na tela.", cfg.voiceTalk, [] { cfg.voiceTalk = !cfg.voiceTalk; SaveCfg(); Redraw(); }));
		Group(x, y, w, L"", v);
#ifdef _WIN32
		SimPanel(x, y, w);
#endif
		if (SimHas()) {
			const int g = simGet;
			std::vector<Line> a;
			if (g >= 0) a.push_back({66, [g](RectF s) {
				Txt(simCheck ? L"Conferindo os arquivos. Leva um minuto…" : L"Baixando a IA da Simone", RectF(s.X + 16, s.Y + 8, s.Width - 150, 28), 15, SEMI, M().text);
				if (!simCheck) Txt(std::to_wstring(g / 10) + L"%", RectF(s.GetRight() - 150, s.Y + 8, 40, 28), 13, SEMI, M().soft, 2);
				Fill(RectF(s.X + 16, s.Y + 44, s.Width - 126, 6), 3, Fade(M().text, .12f));
				Fill(RectF(s.X + 16, s.Y + 44, max(6.f, (s.Width - 126) * min(1000, g) / 1000.f), 6), 3, A().bg);
				Button(L"simx", RectF(s.GetRight() - 96, s.Y + 15, 84, 36), L"Parar", 0, [] { SimStop(); if (cfg.voice) VoiceOn(); Say(L"Parei. O que já baixou fica guardado."); });
			}});
			else if (SimReady()) {
				a.push_back(Sw(w, L"simo", L"Entender do seu jeito, com IA", L"Você fala como quiser e ela entende. Usa 4 GB de memória enquanto está ligada.", cfg.voiceAi, SimSwitch));
				a.push_back(To(L"simr", L"Denunciar uma resposta da IA", [] { if (!testing) ShellExecuteW(wnd, L"open", L"mailto:belerostream@gmail.com?subject=Resposta%20da%20Simone", nullptr, nullptr, SW_SHOWNORMAL); }));
				a.push_back(To(L"simd", L"Apagar a IA do PC", [] { Confirm(L"Apagar a IA da Simone deste PC?", L"Apagar", [] { cfg.voiceAi = false; SaveCfg(); const bool on = cfg.voice; SimDrop(); if (on) VoiceOn(); Say(L"A IA foi apagada. Dá para baixar de novo quando quiser."); }); }, L"\uE74D", true));
			} else a.push_back(To(L"simb", L"Baixar a IA da Simone", [] {
				if (!SimFits()) { Say(L"Este PC tem pouca memória para a IA. As frases prontas continuam funcionando.", true); return; }
				Confirm(L"Baixar 3,6 GB? É grátis.", L"Baixar", [] { SimGet(wnd); Redraw(); });
			}, L"\uE896"));
			y += 4;
			const std::wstring n = L"Com a IA você pede do seu jeito: “Simone, muda o jogo para Valorant”. São 3,6 GB, grátis. Tudo roda no seu PC: a sua voz não vai para a internet.";
			const float nh = TextH(n, w - 16, 13, REG);
			Txt(n, RectF(x + 8, y - 18, w - 16, nh + 4), 13, REG, M().soft, 0, true);
			y += nh;
			Group(x, y, w, L"", a);
		}
			// As frases são em português, porque é assim que o app escuta.
			static const wchar_t *P[] = {L"“Gravar agora”", L"“Parar de gravar”", L"“Só webcam”", L"“Só tela”", L"“Tela e webcam”", L"“Esconder webcam”", L"“Desfocar o fundo”", L"“Recortar o fundo”", L"“Fundo normal”", L"“Mutar microfone”", L"“Ligar microfone”", L"“Mostrar webcam”", L"“Simone, próxima música”", L"“Simone, que horas são”", L"“Simone, como tá a live”", L"“Simone, abaixa o som do PC”", L"“Simone, tela cheia”", L"“Simone, o que você sabe fazer”"};
			const int cols = w > 520 ? 3 : 2, rows = (18 + cols - 1) / cols;
			const float cw = (w - 24) / cols;
			Rules(x, y, w, {rows * 28.f + 24});
			for (int i = 0; i < 18; i++) Txt(!i || !wcsstr(P[i], L"Simone") ? std::wstring(P[i]) : L"“" + cfg.simName + (P[i] + 7), RectF(x + 16 + (i % cols) * cw, y + 12 + (i / cols) * 28, cw - 12, 28), 13, REG, M().soft);
			pageEnd = y + rows * 28 + 24;
		}
		break;
	case 6: {
		if (Novo()) { NvPanels(x, y, w); pageEnd = y - 22; break; }
		Label(L"Arraste um painel para cima de outro", x + 8, y, w); y += 28;
		// Miniatura da tela inicial: arrastar aqui troca os painéis lá.
		float mh = 220, l = w * .22f, rr = w * .25f, top = mh * .52f;
		if (cfg.free[FreeK()] && !cfg.freeL[FreeK()].empty()) {
			// No modo livre, a miniatura só mostra; os blocos se arrastam na home.
			GrpLoad();
			FreeSync();
			for (auto &b : freeV[FreeK()]) if (FreeWant(b.p)) {
				const RectF z(x + b.f.X * w, y + b.f.Y * mh, b.f.Width * w, b.f.Height * mh);
				Fill(z, 8, b.p >= PAN_N ? M().raised : M().block);
				Stroke(z, 8, M().border, 1);
				if (z.Height > 14) Txt(PanName(b.p), RectF(z.X + 4, z.Y, z.Width - 8, z.Height), 12, SEMI, M().soft, 1);
			}
		} else if (tallOn) {
			// Em pé, a miniatura é a pilha de linhas.
			GrpLoad();
			TallSync();
			SlotClear();
			const auto &g = grp[4];
			const float hh = (mh - 6 * (g.size() - 1)) / g.size();
			for (size_t q = 0; q < g.size(); q++) for (size_t k = 0; k < g[q].c.size(); k++) {
				const int i = g[q].c[k].p;
				const float ww = (w - 6 * (g[q].c.size() - 1)) / g[q].c.size();
				const RectF z(x + k * (ww + 6), y + q * (hh + 6), ww, hh);
				const std::wstring id = L"pega" + std::to_wstring(i);
				if (i != P_NAV) slotR[i] = z;
				Fill(z, 10, i >= PAN_N ? M().raised : M().block);
				if (i != P_NAV) Hover(id, z, 10);
				Txt(PanName(i), RectF(z.X + 4, z.Y, ww - 8, hh), 13, SEMI, moveP == i || i == P_NAV ? M().faint : M().text, 1);
				if (i == P_NAV) continue;
				Hit t{z, nullptr, nullptr, 0, id};
				t.grab = [i](float mx, float my) { SlotGrab(i, mx, my, 10); };
				hits.push_back(t);
			}
			if (moveP >= 0 && moveP < P_NAV && dropS >= 0 && dropS != moveP) DropMark(ZoneRect(slotR[dropS], dropZ), 10, false);
		} else {
		GrpLoad();
		bool be = grp[1].empty() && grp[2].empty();
		if (grp[0].empty()) l = 0;
		if (grp[3].empty()) rr = 0;
		if (be) top = mh;
		prevR = RectF(x + (l ? l + 8 : 0), y, w - (l ? l + 8 : 0) - (rr ? rr + 8 : 0), top);
		float bw = grp[1].empty() || grp[2].empty() ? prevR.Width : (prevR.Width - 8) / 2;
		const RectF zone[] = {RectF(x, y, l, mh), RectF(prevR.X, y + top + 8, bw, mh - top - 8), RectF(prevR.GetRight() - bw, y + top + 8, bw, mh - top - 8), RectF(x + w - rr, y, rr, mh)};
		Fill(prevR, 12, M().raised);
		Txt(L"Prévia", prevR, 13, SEMI, M().soft, 1);
		for (int s = 0; s < 4; s++) for (size_t q = 0; q < grp[s].size(); q++) for (size_t k = 0; k < grp[s][q].c.size(); k++) {
			float hh = (zone[s].Height - 6 * (grp[s].size() - 1)) / grp[s].size(), ww = (zone[s].Width - 6 * (grp[s][q].c.size() - 1)) / grp[s][q].c.size();
			int i = grp[s][q].c[k].p;
			slotR[i] = RectF(zone[s].X + k * (ww + 6), zone[s].Y + q * (hh + 6), ww, hh);
			std::wstring id = L"pega" + std::to_wstring(i);
			Fill(slotR[i], 12, M().block);
			Hover(id, slotR[i], 12);
			Txt(PanName(i), RectF(slotR[i].X + 4, slotR[i].Y, ww - 8, hh), 13, SEMI, moveP == i ? M().faint : M().text, 1);
			Hit z{slotR[i], nullptr, nullptr, 0, id};
			z.grab = [i](float mx, float my) { SlotGrab(i, mx, my, 12); };
			hits.push_back(z);
		}
		if (moveP >= 0 && dropS >= 0 && dropS != moveP) DropMark(ZoneRect(dropS < EDGE ? slotR[dropS] : prevR, dropZ), 12, false);
		}
		y += mh + 14;
		Button(L"painelmais", RectF(x, y, w, 44), L"Adicionar painel", 1, MenuAddPan, L"\uE710");
		y += 66;
		static const int V[] = {0, 1, 4, 2, 3}, Z[] = {60, 70, 80, 90, 100, 110, 125};
		std::vector<std::wstring> o;
		for (int v : Z) o.push_back(std::to_wstring(v) + L"%");
		Group(x, y, w, L"Interface", {
			Pick(w, L"plug", L"Lugar da barra", {L"Embaixo", L"Em cima", L"No meio", L"Esquerda", L"Direita"}, (int)(std::find(V, V + 5, cfg.nav[CH > CW]) - V), [](int i) { NavPut(V[i], -1, 0); }),
			Pick(w, L"uitam", L"Tamanho da interface", o, (int)(std::find(Z, Z + 7, cfg.ui) - Z), [](int i) { UiSet(Z[i]); }),
			Sw(w, L"pjun", L"Bem juntinhos", L"", cfg.tight, [] { cfg.tight = !cfg.tight; SaveCfg(); Redraw(); }),
			Sw(w, L"livresw", L"Modo livre", L"", cfg.free[FreeK()], [] { FreeSet(!cfg.free[FreeK()]); })});
		auto fo = [&](const wchar_t *id, const wchar_t *t, int i) { return Sw(w, id, t, L"", (cfg.fold >> i & 1) != 0, [i] { cfg.fold ^= 1 << i; SaveCfg(); Redraw(); }); };
		Group(x, y, w, L"Recolher", {fo(L"pfo0", L"Esquerda", 0), fo(L"pfo1", L"Embaixo", 1), fo(L"pfo2", L"Direita", 2)});
		Group(x, y, w, L"", {To(L"pnor", L"Voltar ao normal", [] { StartFade(); cfg.blockZ.clear(); for (int &d : cfg.dock) d = 0; GrpReset(); cfg.fold = 0; cfg.tight = false; SaveCfg(); Redraw(); }, L"\uE72C", true)});
		pageEnd = y - 22;
		break;
	}
	case 7: Advanced(x, y, w, 1); break;
	case 10: TransPage(x, y, w, R.GetBottom()); break;
	case 12: EditPage(x, y, w); break;
	case 14: ProfilePage(x, y, w); break;
	case 15: AccessPage(x, y, w); break;
	case 16: BotPage(x, y, w); break;
	case 17: DocPage(x, y, w); break;
	case 18: ArtPage(R, x, y, w); break;
	case 19: HelpPage(x, y, w); break;
	case 20: CafePage(x, y, w); break;
	case 11: StudioPage(x, y, w, R.GetBottom()); break;
	case 9: {
		Txt(L"Os plugins que você instala no OBS entram aqui sozinhos.", RectF(x + 4, y, w - 8, 40), 14, REG, M().soft, 0, true);
		y += 52;
		auto v = Plugs();
		int cols = w > 480 ? 2 : 1;
		float cw = (w - 8 * (cols - 1)) / cols;
		if (v.empty()) Txt(L"Nada encontrado agora.", RectF(x + 4, y, w - 8, 24), 14, SEMI, M().text);
		for (int c = 0; c < cols && c < (int)v.size(); c++) Rules(x + c * (cw + 8), y, cw, std::vector<float>((v.size() - c + cols - 1) / cols, 46.f));
		pageEnd = y + (v.size() + cols - 1) / cols * 46.f;
		for (size_t i = 0; i < v.size(); i++) {
			RectF q(x + (i % cols) * (cw + 8), y + (i / cols) * 46.f, cw, 46);
			Txt(v[i].name, RectF(q.X + 14, q.Y, q.Width - 120, 46), 14, SEMI, v[i].on ? M().text : M().soft);
			Txt(v[i].on ? L"Ligado" : L"Só no OBS", RectF(q.X, q.Y, q.Width - 14, 46), 12, SEMI, v[i].on ? M().text : M().soft, 2);
		}
		break;
	}
	case 8: {
		int cols = w > 480 ? 3 : 2;
		float cw = w / cols, st = 48;
		Rules(x, y, w, std::vector<float>((LANG_N + cols - 1) / cols, st));
		pageEnd = y + (LANG_N + cols - 1) / cols * st;
		flat = true;
		for (int i = 0; i < LANG_N; i++)
			Choice(L"lg" + std::to_wstring(i), RectF(x + (i % cols) * cw, y + (i / cols) * st, cw, st), LANGS[i].name, lang == i, [i] { LangSet(i); });
		flat = false;
		break;
	}
	}
}
static float confHigh[21]; // a altura de cada página de Opções, para o painel da home que mostra ela
static RectF confArea;
static void Config(RectF R)
{
	Panel(R);
	float x = R.X + 20, w = min(R.Width - 40, 860.f), y = R.Y + 66, h = (w - 8) / 2;
	Title(SECS[max(0, SecAt())].name, R.X + 24, R.Y + 18, 300);
	// Página mais alta que o painel: rola com a rodinha, sem apertar as opções.
	const RectF view(R.X + 2, R.Y + 58, R.Width - 4, R.Height - 62);
	const size_t from = hits.size();
	Region was;
	if (!hostOn) {
		if (confWas != confTab) { confWas = confTab; confOff = confMax = 0; }
		confArea = view;
		G->GetClip(&was);
		G->SetClip(view, CombineModeIntersect);
		y -= confOff;
	}
	pageEnd = 0;
	ConfPage(R, x, y, w, h);
	if (hostOn) {
		if (pageEnd > 0 && confTab >= 0 && confTab < 21 && fabsf(confHigh[confTab] - pageEnd - 16) > 1) { confHigh[confTab] = pageEnd + 16; Redraw(); }
		return;
	}
	HitClip(from, view);
	G->SetClip(&was);
	const float tall = pageEnd > 0 ? pageEnd + confOff + 14 - view.Y : 0;
	const int most = max(0, (int)ceilf(tall - view.Height));
	if (most != confMax) { confMax = most; if (confOff > confMax) { confOff = confMax; Redraw(); } }
	if (confMax) Roll(L"conf", RectF(R.GetRight() - 8, view.Y + 4, 4, view.Height - 12), confOff / (float)confMax, view.Height / tall, [](float f) { confOff = (int)(f * confMax + .5f); });
}
// Nove posições: cima, meio e embaixo, na esquerda, no centro e na direita.
static const wchar_t *SPOT[] = {L"Em cima, esquerda", L"Em cima, no centro", L"Em cima, direita", L"No meio, esquerda", L"Bem no centro", L"No meio, direita", L"Embaixo, esquerda", L"Embaixo, no centro", L"Embaixo, direita"};
static void ElCorner(int e, int c, int k)
{
	if (NvShut()) return;
	if (ElFixed(e, k)) { Say(L"Trancado no lugar.", true); return; }
	if (!ElSpot(e, k, c)) Say(L"Aqui a webcam ocupa a tela toda. Diminua o tamanho para mudar o lugar.");
	SaveCfg();
}
static void SpotGrid(const std::wstring &id0, RectF r, DWORD back, int k)
{
	float w = (r.Width - 8) / 3, h = (r.Height - 8) / 3;
	for (int i = 0; i < 9; i++) {
		RectF b(r.X + (i % 3) * (w + 4), r.Y + (i / 3) * (h + 4), w, h);
		std::wstring id = id0 + std::to_wstring(i);
		Fill(b, 8, back);
		Hover(id, b, 8);
		// O quadradinho mostra onde a câmera vai ficar.
		Fill(RectF(b.X + 7 + (i % 3) * (w - 28) / 2, b.Y + 5 + (i / 3) * (h - 20) / 2, 14, 10), 3, M().text);
		Ring(id, b, 8);
		Add(id, b, [i, k] { ElCorner(0, i, k); Redraw(); });
	}
}
struct Look5 { const wchar_t *name; int v[F_COUNT]; };
static const Look5 LOOKS[] = {{L"Natural", {0, 0, 0, 0, 0}}, {L"Quente", {5, 5, 10, 35, 10}}, {L"Frio", {0, 5, 5, -30, 10}},
			      {L"Vivo", {5, 15, 30, 5, 20}}, {L"Claro", {30, 5, 5, 5, 10}}, {L"Preto e branco", {0, 15, -100, 0, 15}},
			      {L"Cinema", {-5, 22, -12, 12, 12}}, {L"Retrô", {6, -12, -28, 32, 0}}, {L"Pôr do sol", {5, 10, 22, 62, 6}},
			      {L"Neon", {0, 26, 58, -18, 16}}, {L"Suave", {14, -16, -6, 10, 0}}, {L"Quarto escuro", {42, 8, 8, 6, 8}}};
static bool LookOn(int i) { return !memcmp(cfg.fil, LOOKS[i].v, sizeof cfg.fil); }
static void FxOpen(int t);
static void LookSet(int i) { memcpy(cfg.fil, LOOKS[i].v, sizeof cfg.fil); ApplyFilters(); Redraw(); }
static void FilterTune(float x, float y, float w)
{
	static const wchar_t *N[] = {L"Luz", L"Contraste", L"Cor", L"Frio ou quente", L"Nitidez"};
	for (int i = 0; i < F_COUNT; i++, y += 56) {
		bool half = i == F_SHARP; // nitidez só aumenta
		Label(N[i], x + 8, y, w);
		Txt((cfg.fil[i] > 0 ? L"+" : L"") + std::to_wstring(cfg.fil[i]), RectF(x, y, w - 8, 20), 14, SEMI, M().text, 2);
		Slider(L"fil" + std::to_wstring(i), RectF(x + 8, y + 20, w - 16, 28), half ? cfg.fil[i] / 100.f : (cfg.fil[i] + 100) / 200.f, [i, half](float v) {
			int n = (int)lroundf(half ? v * 100 : v * 200 - 100);
			cfg.fil[i] = !half && abs(n) < 5 ? 0 : n;
			ApplyFilters();
		});
	}
	y += 6;
	LineSwitch(L"esp", RectF(x, y, w, 44), L"Espelhar a webcam", cfg.mirror, [] { cfg.mirror = !cfg.mirror; ApplyScene(); Redraw(); });
	y += 50;
	LineSwitch(L"verde", RectF(x, y, w, 44), L"Tirar fundo verde", cfg.green, [] { cfg.green = !cfg.green; ApplyFilters(); Redraw(); });
	y += 50;
	LineSwitch(L"c4k", RectF(x, y, w, 44), L"Melhorar para 4K", cfg.cam4k, [] { CamBetter(); SaveCfg(); Redraw(); });
	y += 52;
}
static void Filters(float x, float y, float w)
{
	static int tab;
	Seg(L"ftab", RectF(x, y, w, 38), {L"Prontos e meus", L"Ajustar"}, tab, [](int i) { tab = i; Redraw(); });
	y += 48;
	if (tab) { FilterTune(x, y, w); return; }
	float cw = (w - 16) / 3;
	for (int i = 0; i < 12; i++) {
		RectF r(x + (i % 3) * (cw + 8), y + (i / 3) * 48, cw, 40);
		std::wstring id = L"look" + std::to_wstring(i);
		bool s = LookOn(i);
		Bloom(id, r, 12, s, SelBg(), M().block);
		if (!s) Hover(id, r, 12);
		Txt(LOOKS[i].name, r, 13, SEMI, s ? SelFg() : M().text, 1);
		Ring(id, r, 12);
		Add(id, r, [i] { LookSet(i); });
	}
	y += 200;
	Label(L"Meus filtros", x + 8, y, w); y += 26;
	static std::vector<std::wstring> mine;
	static int seen = -1;
	if (seen != lookVer) { seen = lookVer; mine = LookNames(); }
	for (int i = 0; i < (int)mine.size(); i++) {
		const int n = i;
		float hw = (w - 8) / 2;
		RectF r(x + (n % 2) * (hw + 8), y + (n / 2) * 46, hw, 40);
		std::wstring id = L"meu" + std::to_wstring(i);
		Fill(r, 12, M().block);
		Hover(id, r, 12);
		Txt(mine[i], RectF(r.X + 12, r.Y, hw - 48, 40), 13, SEMI, M().text);
		Ring(id, r, 12);
		Add(id, r, [i] { LookUse(i); SaveCfg(); Say(L"Filtro aplicado."); });
		RoundIcon(id + L"x", RectF(r.GetRight() - 36, r.Y + 4, 32, 32), L"\uE74D", [i] { Confirm(L"Apagar este filtro?", L"Apagar", [i] { LookDrop(i); lookVer++; Say(L"Filtro apagado."); }); });
	}
	y += ((int)mine.size() + 1) / 2 * 46.f;
	if (naming == 100) {
		EditAt(E_NAME, RectF(x, y, w - 108, 42));
		Button(L"lsok", RectF(x + w - 100, y, 100, 42), L"Salvar", 1, NameDone);
	} else Button(L"lsnovo", RectF(x, y, w, 42), L"Salvar o filtro de agora", 1, [] { NameStart(100, L"Meu filtro " + std::to_wstring(LookNames().size() + 1)); }, L"\uE74E");
	y += 50;
	float hw = (w - 8) / 2;
	Button(L"lut", RectF(x, y, hw, 42), L"Adicionar LUT", 0, [] {
		std::wstring f = PickFile(false, L"LUT de cor", L"*.cube;*.png");
		if (f.empty()) return;
		FiltLut(0, f);
		Say(L"LUT na webcam.");
	});
	Button(L"fxcam", RectF(x + hw + 8, y, hw, 42), L"Filtros do OBS", 0, [] { FxOpen(0); });
}
// Filtros do OBS em qualquer fonte: a lista, o que dá para adicionar e os ajustes de cada um.
static int fxT, fxI, fxView, fxOff, fxMax; // fxView: 0 lista, 1 adicionar, 2 ajustes
static std::vector<FiltProp> fxP;
static std::vector<FiltKind> fxK;
static void FxOpen(int t)
{
	StartFade();
	fxOn = true;
	fxT = t;
	fxView = fxOff = 0;
	Redraw();
}
static void FxGo(int v, int i = 0)
{
	StartFade();
	fxView = v;
	fxI = i;
	fxOff = 0;
	TOOK("FxGo");
	if (v == 1) fxK = FiltKinds(fxT);
	if (v == 2) fxP = FiltProps(fxT, i);
	Redraw();
}
static bool FxBack()
{
	if (!fxOn) return false;
	if (fxView) FxGo(0);
	else { StartFade(); fxOn = false; Redraw(); }
	return true;
}
// O caminho de volta: cada tela nova guarda a anterior, e o Voltar desfaz um passo por vez até a home.
static const int NOFX = -99999;
struct Spot { int page, conf, cam, fx; };
static std::vector<Spot> trail;
static Spot spot{PG_STUDIO, 0, 0, NOFX};
static bool spotBack;
static bool SpotIs(const Spot &a, const Spot &b) { return a.page == b.page && a.fx == b.fx; }
static void SpotSee()
{
	const Spot now{page, confTab, camTab, fxOn ? fxT : NOFX};
	if (!SpotIs(now, spot)) {
		if (!spotBack) trail.push_back(spot);
		// Voltou para uma tela que já estava no caminho: ele encurta, em vez de dar voltas.
		for (size_t i = 0; i < trail.size(); i++) if (SpotIs(trail[i], now)) { trail.resize(i); break; }
		if (now.page == PG_STUDIO && !fxOn) trail.clear();
	}
	spotBack = false;
	spot = now;
}
static void Back()
{
	if (fxOn && fxView) { FxGo(0); return; }
	if (!fxOn && page == PG_CAM && camTab == 4) { StartFade(); camTab = 0; Redraw(); return; }
	if (trail.empty()) { if (!FxBack()) Go(PG_STUDIO); return; }
	const Spot s = trail.back();
	trail.pop_back();
	spotBack = true;
	StartFade();
	confTab = s.conf;
	camTab = s.cam;
	Go(s.page);
	if (s.fx != NOFX) FxOpen(s.fx);
}
static void FxSet(int i, double v, const std::wstring &text = L"")
{
	if (i >= (int)fxP.size()) return;
	FiltProp p = fxP[i];
	if (p.kind == FP_NUM) {
		if (p.step > 0) v = p.lo + round((v - p.lo) / p.step) * p.step;
		v = min(p.hi, max(p.lo, v));
	}
	FiltSet(fxT, fxI, p, v, text);
	fxP = FiltProps(fxT, fxI);
	Redraw();
}
static void FxList(int i);
static void FxColor(int i)
{
	static COLORREF mine[16];
	CHOOSECOLORW c{sizeof c, wnd, nullptr, (COLORREF)((long long)fxP[i].v & 0xFFFFFF), mine, CC_FULLOPEN | CC_RGBINIT};
	if (ChooseColorW(&c)) FxSet(i, (double)(((long long)fxP[i].v & 0xFF000000) | c.rgbResult));
}
static void FxProp(int i, float x, float y, float w)
{
	const FiltProp &p = fxP[i];
	std::wstring id = L"fp" + std::to_wstring(i);
	if (p.kind == FP_BOOL) { LineSwitch(id, RectF(x, y, w, 44), p.name, p.v != 0, [i] { FxSet(i, fxP[i].v == 0); }); return; }
	if (p.kind == FP_INFO) { Txt(p.name, RectF(x + 8, y, w - 16, 44), 13, REG, M().soft, 0, true); return; }
	Txt(p.name, RectF(x + 8, y, w - (p.kind == FP_NUM ? 164 : 16), 20), 14, SEMI, M().soft);
	if (p.kind == FP_NUM) {
		wchar_t t[40];
		swprintf_s(t, p.sel == 0 || p.step >= 1 ? L"%.0f" : p.step >= .1 ? L"%.1f" : L"%.2f", p.v);
		std::wstring v = t;
		for (auto &c : v) if (c == L'.') c = L',';
		// Menos e mais para acertar no detalhe; a barra para ir rápido.
		RoundIcon(id + L"a", RectF(x + w - 150, y - 8, 32, 32), L"\uE738", [i] { FxSet(i, fxP[i].v - max(fxP[i].step, 1e-3)); });
		Txt(v + p.text, RectF(x + w - 116, y - 2, 82, 20), 13, SEMI, M().text, 1);
		RoundIcon(id + L"b", RectF(x + w - 32, y - 8, 32, 32), L"\uE710", [i] { FxSet(i, fxP[i].v + max(fxP[i].step, 1e-3)); });
		double lo = max(p.lo, -5000.), hi = min(p.hi, 5000.);
		if (hi <= lo) return;
		Slider(id, RectF(x + 8, y + 24, w - 16, 28), (float)min(1., max(0., (p.v - lo) / (hi - lo))), [i, lo, hi](float v) { FxSet(i, lo + (hi - lo) * v); });
		return;
	}
	RectF r(x, y + 22, w, 40);
	if (p.kind == FP_COLOR) {
		static const DWORD C[] = {0x00FF00, 0xFF0000, 0xFF00FF, 0xFFFFFF, 0x000000, 0x0000FF, 0x00FFFF}; // azul, verde, vermelho
		long long now = (long long)p.v & 0xFFFFFF;
		for (int k = 0; k < 8; k++) {
			DWORD c = k < 7 ? C[k] : (DWORD)now;
			RectF b(x + 8 + k * 42.f + (k == 7 ? 8 : 0), y + 24, 34, 34);
			if (k == 7) { Button(id + L"o", RectF(b.X, b.Y, x + w - b.X, 34), L"Outra", 0, [i] { FxColor(i); }); break; }
			SolidBrush br(Color(255, c & 255, c >> 8 & 255, c >> 16 & 255));
			G->FillEllipse(&br, b);
			if (now == c) { b.Inflate(3, 3); Stroke(b, 20, M().text, 2); }
			Add(id + std::to_wstring(k), b, [i, c] { FxSet(i, (double)(((long long)fxP[i].v & 0xFF000000) | c)); });
		}
		return;
	}
	Fill(r, 14, M().block);
	Hover(id, r, 14);
	std::wstring t = p.kind == FP_LIST ? p.sel >= 0 ? p.opts[p.sel] : L"Escolher" : p.text.empty() ? L"Escolher arquivo" : p.text.substr(p.text.find_last_of(L"\\/") + 1);
	Txt(t, RectF(r.X + 14, r.Y, r.Width - 44, 40), 14, SEMI, M().text);
	Icon(p.kind == FP_LIST ? L"\uE70D" : L"\uE8B7", RectF(r.GetRight() - 36, r.Y, 24, 40), 12, M().soft);
	Ring(id, r, 14);
	if (p.kind == FP_LIST) Add(id, r, [i] { FxList(i); });
	else Add(id, r, [i] {
		std::wstring f = PickFile(fxP[i].sel == 1, L"Arquivos", L"*.*");
		if (!f.empty()) FxSet(i, 0, f);
	});
}
static void HearMe();
static void FxPage(RectF a)
{
	RectF L = Split(a, 420);
	float x = L.X + 16, w = L.Width - 32, y = L.Y + 66, end = L.GetBottom() - 14;
	if (fxT == -1) { // no microfone dá para se ouvir enquanto mexe
		Button(L"ouvir", RectF(x, y, w, 44), cfg.so[0].hear ? L"Parar de ouvir" : L"Ouvir minha voz", cfg.so[0].hear ? 1 : 0, HearMe, L"\uE7F6");
		y += 56;
	}
	auto list = FiltList(fxT);
	Item *own = ItemOf(fxT);
	bool plug = own && own->type == IT_PLUG;
	if (fxView == 2 && fxI >= (int)list.size()) fxView = 0;
	std::wstring who = fxT == 0 ? L"da webcam" : fxT == -1 ? L"do microfone" : fxT == -2 ? L"do som do PC" : fxT == -3 ? L"da tela" : L"de " + SndName(fxT);
	RoundIcon(L"fxv", RectF(L.X + 16, L.Y + 16, 32, 32), L"\uE72B", Back);
	Txt(fxView == 2 ? fxI < 0 ? own ? own->name : std::wstring() : list[fxI].name : fxView == 1 ? L"Adicionar filtro" : L"Filtros " + who, RectF(L.X + 60, L.Y + 14, w - 50, 36), 18, SEMI, M().text);
	fxMax = 0;
	if (fxView == 0) {
		Button(L"fxadd", RectF(x, y, w, 44), L"Adicionar filtro", 1, [] { FxGo(1); }, L"\uE710");
		y += 56;
		if (plug) { Button(L"fxown", RectF(x, y, w, 44), L"Ajustar", 0, [] { FxGo(2, -1); }, L"\uE713"); y += 56; }
		if (list.empty()) { Txt(L"Nenhum filtro ainda. São os mesmos do OBS: cor, LUT, corte, chroma key, nitidez, ganho, compressor e outros.", RectF(x + 8, y, w - 16, 70), 14, REG, M().soft, 0, true); return; }
		int fit = max(1, (int)((end - y) / 54));
		fxMax = max(0, (int)list.size() - fit);
		fxOff = min(fxOff, fxMax);
		for (int i = fxOff; i < (int)list.size() && i < fxOff + fit; i++, y += 54) {
			std::wstring id = L"fx" + std::to_wstring(i);
			RectF r(x, y, w, 48);
			Fill(r, 14, M().block);
			Hover(id, r, 14);
			Txt(list[i].name, RectF(r.X + 14, r.Y, w - 190, 48), 14, SEMI, list[i].on ? M().text : M().faint);
			Ring(id, r, 14);
			Add(id, r, [i] { FxGo(2, i); });
			float bx = r.GetRight() - 60;
			Switch(id + L"s", RectF(bx, r.Y, 50, 48), list[i].on);
			Add(id + L"s", RectF(bx, r.Y, 56, 48), [i] { FiltToggle(fxT, i); Redraw(); });
			RoundIcon(id + L"x", RectF(bx - 38, r.Y + 8, 32, 32), L"\uE74D", [i] { FiltRemove(fxT, i); Say(L"Filtro removido."); });
			if (i) RoundIcon(id + L"u", RectF(bx - 76, r.Y + 8, 32, 32), L"\uE70E", [i] { FiltMove(fxT, i, -1); Redraw(); });
		}
	} else if (fxView == 1) {
		int fit = max(1, (int)((end - y) / 46));
		fxMax = max(0, (int)fxK.size() - fit);
		fxOff = min(fxOff, fxMax);
		for (int i = fxOff; i < (int)fxK.size() && i < fxOff + fit; i++, y += 46) {
			FiltKind k = fxK[i];
			Choice(L"fk" + std::to_wstring(i), RectF(x, y, w, 40), k.name, false, [k] {
				size_t n = FiltList(fxT).size();
				{ TOOK("FiltAdd"); FiltAdd(fxT, k.id); }
				if (FiltList(fxT).size() > n) FxGo(2, (int)n);
				else Say(L"Esse filtro não abriu. Veja o log.txt.", true);
			});
			std::wstring kd = L"fk:" + std::wstring(k.id.begin(), k.id.end());
			if (kd.size() > 3 && kd[kd.size() - 3] == L'_' && kd[kd.size() - 2] == L'v') kd.resize(kd.size() - 3);
			Help(kd, x + w - 32, y + 20);
		}
	} else {
		auto tall = [&](int i) { return fxP[i].kind == FP_BOOL || fxP[i].kind == FP_INFO ? 52.f : fxP[i].kind == FP_NUM ? 60.f : 72.f; };
		end -= 56;
		int n = (int)fxP.size();
		float h = 0;
		int i = n;
		while (i > 0 && h + tall(i - 1) <= end - y) h += tall(--i);
		fxMax = i;
		fxOff = min(fxOff, fxMax);
		if (!n) Txt(L"Este filtro não tem ajustes.", RectF(x + 8, y, w - 16, 24), 14, REG, M().soft);
		for (i = fxOff; i < n && y + tall(i) <= end + 1; i++) { FxProp(i, x, y, w); y += tall(i); }
		Button(L"fxr", RectF(x, L.GetBottom() - 58, w, 44), L"Voltar ao padrão", 0, [] { FiltReset(fxT, fxI); fxP = FiltProps(fxT, fxI); Redraw(); });
	}
	if (fxMax) {
		int n = fxView == 0 ? (int)list.size() : fxView == 1 ? (int)fxK.size() : (int)fxP.size();
		float top = L.Y + (fxT == -1 ? 122 : 66), h = end - top;
		Roll(L"fx", RectF(L.GetRight() - 9, top, 4, h), fxOff / (float)fxMax, (n - fxMax) / (float)n, [](float f) { fxOff = (int)(f * fxMax + .5f); });
	}
}
static void BackSet(int i)
{
	if (i && Falta(L"Fundo da webcam")) return;
	cfg.bgMode = i;
	ApplyFilters();
	SaveCfg();
	Say(L"Pronto, trocado.");
}
// A imagem da câmera em pequeno, com o quadro que fica sempre nítido. Dá para arrastar e puxar pelos cantos.
static double zoneSeen;
static float zone0[4];
static void ZoneTick()
{
	static double last;
	const double n = Now();
	if (n - zoneSeen > 700 || n - last < 120 || Away()) return;
	last = n;
	Redraw();
}
static void ZonePick(RectF r)
{
	zoneSeen = Now();
	static std::vector<uint8_t> q;
	int iw = 0, ih = 0;
	Fill(r, 14, M().block);
	if (!BackLook(q, iw, ih)) { Txt(L"Ligue a webcam para escolher.", RectF(r.X + 12, r.Y, r.Width - 24, r.Height), 13, REG, M().soft, 1); return; }
	for (size_t i = 0; i + 3 < q.size(); i += 4) std::swap(q[i], q[i + 2]);
	Bitmap im(iw, ih, iw * 4, PixelFormat32bppRGB, q.data());
	const bool flip = cfg.mirror;
	{
		GraphicsPath p;
		p.AddArc(r.X, r.Y, 28.f, 28.f, 180, 90);
		p.AddArc(r.GetRight() - 28, r.Y, 28.f, 28.f, 270, 90);
		p.AddArc(r.GetRight() - 28, r.GetBottom() - 28, 28.f, 28.f, 0, 90);
		p.AddArc(r.X, r.GetBottom() - 28, 28.f, 28.f, 90, 90);
		p.CloseFigure();
		GraphicsState st = G->Save();
		G->SetClip(&p, CombineModeIntersect);
		PointF at[] = {{flip ? r.GetRight() : r.X, r.Y}, {flip ? r.X : r.GetRight(), r.Y}, {flip ? r.GetRight() : r.X, r.GetBottom()}};
		G->DrawImage(&im, at, 3);
		G->Restore(st);
	}
	const float *z = cfg.bgZ;
	const float a = flip ? 1 - z[2] : z[0], b = flip ? 1 - z[0] : z[2];
	RectF k(r.X + a * r.Width, r.Y + z[1] * r.Height, (b - a) * r.Width, (z[3] - z[1]) * r.Height);
	Stroke(k, 10, 0xFF000000, 4);
	Stroke(k, 10, A().bg, 2);
	// 0 move; 1 a 4 são os cantos, na ordem da tela.
	auto pull = [r, flip](int c) {
		return [r, flip, c](float px, float py) {
			if (grabNew) { grabNew = false; memcpy(zone0, cfg.bgZ, sizeof zone0); }
			float dx = (px - slotDown.X) / r.Width * (flip ? -1 : 1), dy = (py - slotDown.Y) / r.Height;
			float *o = cfg.bgZ;
			const float *s = zone0, tiny = .08f;
			if (!c) {
				dx = min(1 - s[2], max(-s[0], dx)), dy = min(1 - s[3], max(-s[1], dy));
				o[0] = s[0] + dx, o[2] = s[2] + dx, o[1] = s[1] + dy, o[3] = s[3] + dy;
				return;
			}
			if ((c == 1 || c == 3) != flip) o[0] = min(s[2] - tiny, max(0.f, s[0] + dx)); else o[2] = max(s[0] + tiny, min(1.f, s[2] + dx));
			if (c < 3) o[1] = min(s[3] - tiny, max(0.f, s[1] + dy)); else o[3] = max(s[1] + tiny, min(1.f, s[3] + dy));
		};
	};
	auto put = [&](const wchar_t *id, RectF q, int c) { Hit h{q, nullptr, nullptr, 0, id}; h.grab = pull(c); hits.push_back(h); };
	put(L"nitm", k, 0);
	for (int c = 1; c <= 4; c++) {
		PointF p(c % 2 ? k.X : k.GetRight(), c < 3 ? k.Y : k.GetBottom());
		SolidBrush w(Color(0xFFFFFFFF)), d(Color(0x90000000));
		G->FillEllipse(&d, p.X - 8, p.Y - 8, 16.f, 16.f);
		G->FillEllipse(&w, p.X - 6, p.Y - 6, 12.f, 12.f);
		put((L"nitc" + std::to_wstring(c)).c_str(), RectF(p.X - 14, p.Y - 14, 28, 28), c);
	}
}
// Cantos da webcam: cada um pode ser reto, cortado na diagonal ou redondo, com o tamanho que quiser.
static void Corners(float x, float y, float w, float bottom)
{
	static int sel = -1; // -1: todos
	const int s = cfg.shape - SHAPE_TALL;
	static const int PRE[5][8] = {{0, 0, 1, 9, 0, 0, 1, 9}, {1, 12, 1, 12, 1, 12, 1, 12}, {1, 24, 0, 0, 1, 24, 0, 0}, {1, 8, 1, 28, 1, 8, 1, 28}, {1, 20, 1, 20, 2, 16, 2, 16}};
	static const auto put = [](int s, const int *v) { for (int i = 0; i < 4; i++) { cfg.cornK[s][i] = v[i * 2]; cfg.cornN[s][i] = v[i * 2 + 1]; } sel = -1; ApplyScene(); Redraw(); };
	RoundIcon(L"cnvolta", RectF(x, y, 32, 32), L"\uE72B", Back);
	Txt(L"Cantos", RectF(x + 44, y, w - 44, 32), 18, SEMI, M().text);
	y += 44;
	const float pw = (w - 32) / 5;
	for (int k = 0; k < 5; k++) {
		RectF r(x + k * (pw + 8), y, pw, 56);
		std::wstring id = L"cnp" + std::to_wstring(k);
		bool on = true;
		int keepK[4], keepN[4];
		for (int i = 0; i < 4; i++) {
			keepK[i] = cfg.cornK[s][i]; keepN[i] = cfg.cornN[s][i];
			on = on && keepK[i] == PRE[k][i * 2] && (!keepK[i] || keepN[i] == PRE[k][i * 2 + 1]);
		}
		Bloom(id, r, 14, on, SelBg(), M().block);
		if (!on) Hover(id, r, 14);
		for (int i = 0; i < 4; i++) { cfg.cornK[s][i] = PRE[k][i * 2]; cfg.cornN[s][i] = PRE[k][i * 2 + 1]; }
		GraphicsPath p;
		const float ih = 32, iw = min(ih * 16 / 9, pw - 14);
		ShapePath(p, RectF(r.X + (pw - iw) / 2, r.Y + 12, iw, ih), cfg.shape);
		for (int i = 0; i < 4; i++) { cfg.cornK[s][i] = keepK[i]; cfg.cornN[s][i] = keepN[i]; }
		SolidBrush b(Color(on ? SelFg() : M().soft));
		G->FillPath(&b, &p);
		Ring(id, r, 14);
		Add(id, r, [k, s] { put(s, PRE[k]); });
	}
	y += 72;
	// O desenho grande: clicar num canto escolhe só ele.
	const float ph = min(220.f, bottom - y - 220);
	if (ph >= 80) {
		const RectF box(x, y, w, ph);
		Fill(box, 16, M().block);
		float h = ph - 40, sw = h * (s ? 16 / 9.f : TALL);
		if (sw > w - 60) { h *= (w - 60) / sw; sw = w - 60; }
		const RectF r(x + (w - sw) / 2, y + (ph - h) / 2, sw, h);
		GraphicsPath p;
		ShapePath(p, r, cfg.shape);
		SolidBrush b(Color(M().raised));
		G->FillPath(&b, &p);
		Add(L"cntodos", r, [] { sel = -1; Redraw(); });
		for (int i = 0; i < 4; i++) {
			const float cx = i == 1 || i == 2 ? r.GetRight() : r.X, cy = i > 1 ? r.GetBottom() : r.Y;
			std::wstring id = L"cnc" + std::to_wstring(i);
			const RectF t(cx - 22, cy - 22, 44, 44), dot(cx - 9, cy - 9, 18, 18);
			const bool on = sel < 0 || sel == i;
			Fill(dot, 9, on ? SelBg() : M().soft);
			if (!on) Hover(id, dot, 9);
			Ring(id, dot, 9);
			Add(id, t, [i] { sel = sel == i ? -1 : i; Redraw(); });
		}
		y += ph + 10;
		Txt(L"Clique num canto para mudar só ele. No meio, muda todos.", RectF(x + 8, y, w - 16, 20), 13, REG, M().soft);
		y += 30;
	}
	const int a = max(0, sel);
	Seg(L"cntipo", RectF(x, y, w, 42), {L"Reto", L"Diagonal", L"Redondo"}, cfg.cornK[s][a], [s](int v) {
		for (int i = 0; i < 4; i++) if (sel < 0 || sel == i) { cfg.cornK[s][i] = v; if (v && cfg.cornN[s][i] < 4) cfg.cornN[s][i] = 12; }
		ApplyScene(); Redraw();
	});
	y += 54;
	if (cfg.cornK[s][a]) {
		Label(L"Tamanho", x + 8, y, w);
		Txt(std::to_wstring(cfg.cornN[s][a]) + L"%", RectF(x, y, w - 8, 20), 14, SEMI, M().text, 2);
		Slider(L"cntam", RectF(x + 8, y + 24, w - 16, 30), min(1.f, max(0.f, (cfg.cornN[s][a] - 2) / 48.f)), [s](float v) {
			bool was = false;
			for (int i = 0; i < 4; i++) if (sel < 0 || sel == i) { const int n = 2 + (int)lroundf(v * 48); was = was || cfg.cornN[s][i] != n; cfg.cornN[s][i] = n; }
			if (was) ApplyScene();
		});
	}
	y += 66;
	if (y + 40 <= bottom) Button(L"cnpadrao", RectF(x, y, w, 40), L"Voltar ao padrão", 0, [s] { put(s, PRE[s ? 3 : 0]); });
}
static void Cam(RectF a)
{
	RectF L = Split(a, 420);
	float x = L.X + 16, w = L.Width - 32, y = L.Y + 18;
	if (hostOn) Txt(L"Mostrar a webcam", RectF(x + 8, y, w - 80, 30), 15, SEMI, M().text);
	else Title(L"Webcam", x + 8, y, 200);
	Switch(L"cOn", RectF(x, y, w - 8, 30), CamShown());
	RectF t(x + w - 60, y - 7, 60, 44);
	Ring(L"cOn", RectF(x + w - 52, y + 2, 44, 26), 13);
	Add(L"cOn", t, CamToggle);
	y += 44;
	static const int CT[] = {0, 3, 1, 2}, CB[] = {0, 2, 3, 1, 0};
	Seg(L"ctab", RectF(x, y, w, 42), {L"Formato", L"Fundo", L"Filtros", L"Câmera"}, CB[camTab], [](int i) { camTab = CT[i]; Redraw(); });
	y += 56;
	if (camTab == 1) { Filters(x, y, w); return; }
	if (camTab == 4 && cfg.shape < SHAPE_TALL) camTab = 0; // desfazer trocou o formato
	if (camTab == 4) { Corners(x, y, w, L.GetBottom() - 16); return; }
	if (camTab == 3) {
		const wchar_t *n[] = {L"Normal", L"Desfocado", L"Recortado"}, *d[] = {L"", L"Você nítido e o resto embaçado.", L"Só você na live. Não precisa de pano verde."}, *ic[] = {L"\uE714", L"\uE706", L"\uE8C6"};
		const float ch = cfg.bgZone && cfg.bgMode ? 50.f : 64.f; // com o quadro aberto, os três ficam mais baixos
		for (int i = 0; i < 3; i++, y += ch + 8) {
			RectF q(x, y, w, ch);
			std::wstring id = L"fun" + std::to_wstring(i);
			bool on = cfg.bgMode == i;
			Bloom(id, q, 16, on, SelBg(), M().block);
			if (!on) Hover(id, q, 16);
			Icon(ic[i], RectF(q.X + 14, q.Y, 26, ch), 18, on ? SelFg() : M().text);
			Txt(n[i], RectF(q.X + 54, q.Y + (i ? ch / 2 - 20 : ch / 2 - 10), w - 64, 20), 15, SEMI, on ? SelFg() : M().text);
			Txt(d[i], RectF(q.X + 54, q.Y + ch / 2 + 1, w - 64, 18), 13, REG, on ? SelFg() : M().soft);
			Ring(id, q, 16);
			Add(id, q, [i] { BackSet(i); Redraw(); });
		}
		y += 8;
		if (cfg.bgMode == 1) {
			Label(L"Desfoque", x + 8, y, w);
			Txt(std::to_wstring(cfg.bgBlur) + L"%", RectF(x, y, w - 8, 20), 14, SEMI, M().text, 2);
			y += 24;
			Slider(L"desf", RectF(x + 8, y, w - 16, 30), cfg.bgBlur / 100.f, [](float v) { cfg.bgBlur = (int)(v * 100 + .5f); });
			y += 46;
		}
		if (cfg.bgMode) {
			LineSwitch(L"nitido", RectF(x, y, w, 44), L"Manter o microfone nítido", cfg.bgZone, [] { cfg.bgZone = !cfg.bgZone; SaveCfg(); Redraw(); });
			Help(L"Manter o microfone nítido", x + 28 + TextW(L"Manter o microfone nítido", 14, SEMI), y + 22);
			y += 52;
			if (cfg.bgZone) {
				float h = min(w * 9 / 16, L.GetBottom() - y - 64);
				if (h > 80) { ZonePick(RectF(x + (w - h * 16 / 9) / 2, y, h * 16 / 9, h)); y += h + 8; }
			}
		}
		LineSwitch(L"verde", RectF(x, y, w, 44), L"Tirar fundo verde", cfg.green, [] { cfg.green = !cfg.green; ApplyFilters(); Redraw(); });
		return;
	}
	if (camTab == 2) {
		DevList(0, L"cam", x, y, w, cfg.camId, ApplyCamera, max(1, (int)((L.GetBottom() - y - 172) / 50)));
		y += 4;
		y += 8;
		Group(x, y, w, L"", {
			Sw(w, L"pronta", L"Webcam sempre pronta", L"Aparece na hora. A luz da câmera fica acesa.", cfg.camReady, [] { cfg.camReady = !cfg.camReady; SaveCfg(); ApplyScene(); Redraw(); }),
			Sw(w, L"c4k", L"Melhorar para 4K", L"", cfg.cam4k, [] { CamBetter(); SaveCfg(); Say(L"Pronto, trocado."); Redraw(); })});
		return;
	}
	const int per = w >= 400 ? 4 : 3;
	const int rows = (SHAPE_COUNT + per - 1) / per;
	// Janela baixa: os formatos encolhem para as duas versões caberem embaixo.
	float cw = (w - (per - 1) * 8) / per, st = min(88.f, max(60.f, (L.GetBottom() - y - (cfg.shape >= SHAPE_TALL ? 432 : 376)) / rows)), sh = min(34.f, st - 38);
	for (int k = 0; k < SHAPE_COUNT; k++) {
		const int i = SHAPES[k].id;
		RectF r(x + (k % per) * (cw + 8), y + (k / per) * st, cw, st - 8);
		std::wstring id = L"forma" + std::to_wstring(i);
		bool s = cfg.shape == i;
		Bloom(id, r, 14, s, SelBg(), M().block);
		if (!s) Hover(id, r, 14);
		GraphicsPath p;
		ShapePath(p, RectF(r.X + (r.Width - sh * 1.53f) / 2, r.Y + (st - 32 - sh) / 2 + 1, sh * 1.53f, sh), i);
		SolidBrush b(Color(s ? SelFg() : M().soft));
		G->FillPath(&b, &p);
		Txt(SHAPES[k].name, RectF(r.X, r.GetBottom() - 26, r.Width, 20), 13, SEMI, s ? SelFg() : M().text, 1);
		Ring(id, r, 14);
		Add(id, r, [i] { if (NvShut()) return; cfg.shape = i; ApplyScene(); Redraw(); });
	}
	y += rows * st + 8;
	if (cfg.shape >= SHAPE_TALL) { Button(L"cantos", RectF(x, y, w, 40), L"Mudar os cantos", 0, [] { StartFade(); camTab = 4; Redraw(); }, L"\uE7A8"); y += 56; }
	// Uma coluna para cada versão: o que se muda numa não mexe na outra.
	float half = (w - 24) / 2;
	for (int k : {0, 1}) {
		float cx = x + k * (half + 24), cy = y;
		Txt(k ? L"Versão vertical" : L"Versão horizontal", RectF(cx + 4, cy, half - 8, 22), 15, SEMI, M().text);
		cy += 32;
		if (k) {
			for (int i = 0; i < 3; i++, cy += 42) Choice(L"cst" + std::to_wstring(i), RectF(cx, cy, half, 36), STANDS[i], StandNow() == i, [i] { StandSet(i); });
			cy += 6;
			if (SplitOn()) { Button(L"cenq", RectF(cx, cy, half, 40), L"Enquadrar", 0, FrameStart, L"\uE7A8"); continue; }
		}
		Label(L"Tamanho", cx + 4, cy, half);
		const bool all = cfg.scene == 1 && !guestCam[0].on; // cena só com a webcam: o tamanho é o do enquadramento
		Txt(std::to_wstring(all ? cfg.wcZ[k] : (int)(cfg.camS[k] * 100 + .5f)) + L"%", RectF(cx, cy, half - 4, 20), 14, SEMI, M().text, 2);
		cy += 24;
		if (all) Slider(k ? L"tamp" : L"tam", RectF(cx + 4, cy, half - 8, 30), min(1.f, max(0.f, (cfg.wcZ[k] - 25) / 175.f)), [k](float v) { if (!ElFixed(0, k)) FrameZoom(k, (25 + 175 * v) / cfg.wcZ[k]); });
		else
		Slider(k ? L"tamp" : L"tam", RectF(cx + 4, cy, half - 8, 30), min(1.f, max(0.f, (cfg.camS[k] - .08f) / .92f)), [k](float v) {
			float cx, cy, cw, ch, h = CH_[k] * (.08f + .92f * v);
			CamRect(k, cx, cy, cw, ch);
			CamPlace(k, cx + cw / 2 - cw * h / ch / 2, cy + ch / 2 - h / 2, h);
		});
		cy += 40;
		float gh = min(96.f, L.GetBottom() - 16 - cy - 26);
		if (gh < 54) continue;
		Label(L"Lugar da câmera", cx + 4, cy, half);
		SpotGrid(k ? L"cantop" : L"canto", RectF(cx, cy + 26, half, gh), M().block, k);
	}
}
static void FxOpen(int t);
static void SepToggle();
static void MenuVoz(int e);
// Liga e desliga o retorno da própria voz, para testar filtros e efeitos.
static void HearMe()
{
	SndOpt &q = cfg.so[0];
	q.hear = !q.hear;
	SndApply(-1);
	SaveCfg();
	if (q.hear && !*SndOn(-1)) Say(L"O microfone está mudo. Ligue ele para se ouvir.", true);
	else Say(q.hear ? L"Você está se ouvindo. Use fone para não dar eco." : L"Você parou de se ouvir.");
	Redraw();
}
std::wstring VozName();
static void Sound(RectF a)
{
	float g = Gap(), lw = (a.Width - g) / 2;
	RectF L(a.X, a.Y, lw, a.Height), R(a.X + lw + g, a.Y, lw, a.Height);
	Panel(L); Panel(R);
	Title(L"Som", L.X + 24, L.Y + 20, 300);
	RoundIcon(L"sadd", RectF(L.GetRight() - 48, L.Y + 19, 32, 32), L"\uE710", MenuAddSound);
	if (SndGone()) RoundIcon(L"svolta", RectF(L.GetRight() - 88, L.Y + 19, 32, 32), L"\uED1A", MenuSndBack);
	float by = L.GetBottom() - 284;
	SoundList(RectF(L.X + 16, L.Y + 66, lw - 32, by - L.Y - 78), false);
	float bw = (lw - 40) / 2;
	Button(L"fxmic", RectF(L.X + 16, by, bw, 40), L"Filtros do microfone", 0, [] { FxOpen(-1); }, L"\uE9E9");
	Button(L"fxpc", RectF(L.X + 24 + bw, by, bw, 40), L"Filtros do som do PC", 0, [] { FxOpen(-2); }, L"\uE9E9");
	by += 48;
	Button(L"vozef", RectF(L.X + 16, by, bw, 40), cfg.so[0].voz ? VozName() : L"Efeito de voz", cfg.so[0].voz ? 1 : 0, [] { MenuVoz(-1); }, L"\uE720");
	if (cfg.so[0].voz && bw > TextW(VozName(), 15, SEMI) + 88) Help(L"Efeito de voz", L.X + 16 + bw - 30, by + 20, M().block);
	Button(L"ouvir", RectF(L.X + 24 + bw, by, bw, 40), cfg.so[0].hear ? L"Parar de ouvir" : L"Ouvir minha voz", cfg.so[0].hear ? 1 : 0, HearMe, L"\uE7F6");
	by += 56;
	Group(L.X + 16, by, lw - 32, L"", {
		{64, [](RectF r) { ToggleRow(L"ruido", r, L"Tirar ruído do microfone", L"Diminui ventilador, teclado e barulho de fundo.", cfg.denoise, [] { cfg.denoise = !cfg.denoise; ApplyAudio(); Redraw(); }); }},
		{48, [](RectF r) { LineSwitch(L"sabaixa", r, L"Abaixar o som do PC quando falo", cfg.duck, [] { cfg.duck = !cfg.duck; ApplyAudio(); SaveCfg(); Redraw(); }); }},
		{48, [](RectF r) { LineSwitch(L"ssep", r, L"Separar o som de cada programa", cfg.sepSnd, SepToggle); }}});
	Title(L"Qual microfone", R.X + 24, R.Y + 20, 300);
	float y = R.Y + 66;
	DevList(1, L"mic", R.X + 16, y, lw - 32, cfg.micId, ApplyAudio, (int)((R.Height - 80) / 50));
}
static void Pause(RectF a)
{
	RectF L = Split(a, 420);
	float x = L.X + 16, w = L.Width - 32, y = L.Y + 20;
	Title(L"Modo pausa", x + 8, y, w); y += 36;
	Txt(cfg.pauseScreen ? L"Mostra o seu aviso com a tela rolando atrás. A webcam fica escondida." : L"Cobre a live com o seu aviso. A tela e a webcam ficam escondidas.", RectF(x + 8, y, w - 16, 42), 14, REG, M().soft, 0, true);
	y += 54;
	Button(L"pgo", RectF(x, y, w, 48), paused ? L"Voltei" : L"Pausar agora", 1, [] { SetPause(!paused); }, paused ? L"\uE768" : L"\uE769");
	y += 64;
	Label(L"Escreva a sua frase ou escolha uma pronta", x + 8, y, w); y += 26;
	EditAt(E_PAUSE, RectF(x, y, w, 46)); y += 56;
	const wchar_t *p[] = {L"Fui no banheiro, já volto!", L"Fui beber água, já volto!", L"Volto em 5 minutos", L"Já volto!"};
	const bool tight = L.Height < 850; // janela baixa: as frases ficam duas a duas, para tudo caber
	if (!tight) Rules(x, y, w, std::vector<float>(4, 40.f));
	flat = !tight;
	for (int i = 0; i < 4; i++, y += !tight ? 40 : i % 2 ? 0 : 42) {
		std::wstring s = Tr(p[i]);
		if (tight) { Button(L"pt" + std::to_wstring(i), RectF(x + i % 2 * (w / 2 + 3), y, w / 2 - 3, 38), s, cfg.pauseText == s, [s] { SetWindowTextW(edits[E_PAUSE], s.c_str()); }); continue; }
		Choice(L"pt" + std::to_wstring(i), RectF(x, y, w, 40), s, cfg.pauseText == s, [s] { SetWindowTextW(edits[E_PAUSE], s.c_str()); });
	}
	flat = false;
	y += 12;
	Seg(L"pfundo", RectF(x, y, w, 44), {L"Tela rolando atrás", L"Fundo liso"}, cfg.pauseScreen ? 0 : 1, [](int i) { cfg.pauseScreen = i == 0; ApplyScene(); Redraw(); });
	y += 52;
	if (cfg.pauseScreen) { // o quanto a tela some atrás do aviso
		auto bar = [&](const wchar_t *id, const wchar_t *t, int v, float top, void (*fn)(float)) {
			Txt(t, RectF(x + 8, y, 110, 40), 14, SEMI, M().text);
			Slider(id, RectF(x + 118, y, w - 184, 40), v / top, fn);
			Txt(std::to_wstring(v) + L"%", RectF(x + w - 62, y, 54, 40), 14, SEMI, M().text, 2);
			y += tight ? 37 : 42;
		};
		bar(L"pescuro", L"Escurecer", cfg.pauseDark, 95, [](float v) { cfg.pauseDark = (int)(v * 95 + .5f); ApplyScene(); Redraw(); });
		bar(L"pembaca", L"Embaçar", cfg.pauseBlur, 100, [](float v) { cfg.pauseBlur = (int)(v * 100 + .5f); ApplyScene(); Redraw(); });
		if (!paused && !tight) { Txt(L"Aperte Pausar agora para ver como fica.", RectF(x + 8, y - 4, w - 16, 20), 13, REG, M().soft); y += 22; }
		y += 8;
	}
	Group(x, y, w, L"", {
		Sw(w, L"pmute", L"Microfone mudo na pausa", L"", cfg.pauseMute, [] { cfg.pauseMute = !cfg.pauseMute; ApplyAudio(); Redraw(); }),
		{50, [](RectF r) { KeyRow(L"pkey", r, L"Tecla para pausar", DK_PAUSE); }},
		{tight ? 48.f : 62.f, [tight](RectF r) { ToggleRow(L"voz", r, L"Comando de voz", tight ? L"" : L"Diga “modo pausa”, “voltei pra live” ou “clipa isso”.", cfg.voice, VoiceToggle); }}});
}
static void OpenDir(const std::wstring &d)
{
	SHCreateDirectoryExW(nullptr, d.c_str(), nullptr);
	ShellExecuteW(wnd, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}
// Abre a pasta já com o arquivo marcado. Em outra linha de execução, porque o Explorer pode demorar.
static void ShowFile(std::wstring f)
{
	if (testing && !GetEnvironmentVariableW(L"FYW_PASTA", nullptr, 0)) return;
	std::thread([f] {
		if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return;
		if (PIDLIST_ABSOLUTE id = ILCreateFromPathW(f.c_str())) {
			SHOpenFolderAndSelectItems(id, 0, nullptr, 0);
			ILFree(id);
		}
		CoUninitialize();
	}).detach();
}
static void Clips(RectF a)
{
	float g = Gap(), lw = (a.Width - g) / 2;
	RectF L(a.X, a.Y, lw, a.Height), R(a.X + lw + g, a.Y, lw, a.Height);
	if (hostOn) { lw = a.Width; L = RectF(a.X, a.Y, lw, 528); R = RectF(a.X, a.Y + 528, lw, a.Height - 528); }
	Panel(L); Panel(R);
	float x = L.X + 16, w = lw - 32, y = L.Y + 66;
	Title(L"Clipes", x + 8, L.Y + 20, w);
	Group(x, y, w, L"", {
		Sw(w, L"clipOn", L"Guardar os últimos segundos", L"Fica gravando na memória. Quando algo legal acontece, você salva.", cfg.clips, [] {
			cfg.clips = !cfg.clips;
			Hotkeys();
			if (cfg.clips) {
				std::wstring e = ClipsOn();
				if (!e.empty()) cfg.clips = false;
				Err(e, L"Clipes ligados.");
			} else { ClipsOff(); Say(L"Clipes desligados."); }
		}),
		Pick(w, L"clen", L"Tamanho do clipe", {L"15 s", L"30 s", L"60 s"}, cfg.clipLen, [](int i) { cfg.clipLen = i; SaveCfg(); Redraw(); }, !Busy()),
		{52, [](RectF r) { KeyRow(L"ckey", r, L"Tecla para clipar", DK_CLIP); }},
		Sw(w, L"duas", L"Salvar também na vertical", L"Cada gravação e cada clipe viram dois arquivos.", cfg.both, [] { BothSet(!cfg.both); SaveCfg(); Redraw(); })});
	Button(L"clipar", RectF(x, y, w, 48), L"Clipar agora", OutState(O_CLIP) == ST_ON ? 1 : 0, Clip, L"\uE8C6");
	y += 58;
	Button(L"marcar", RectF(x, y, w, 48), OutState(O_MARK) ? L"Terminar clipe" : L"Iniciar clipe", 0, [] { MarkSet(!OutState(O_MARK)); Redraw(); }, OutState(O_MARK) ? L"\uE71A" : L"\uE7C8");
	x = R.X + 16; y = R.Y + 66;
	Title(L"Vídeos", x + 8, R.Y + 20, w);
	Group(x, y, w, L"", {
		Sw(w, L"rec", L"Gravar no PC", OutState(O_REC) ? L"Gravando há " + Clock(recSince) : std::wstring(L"Guarda a live inteira em MP4. Funciona sem estar ao vivo."), OutState(O_REC) != 0, ToggleRec),
		Sw(w, L"vozc", L"Clipar por voz", L"Diga “clipa isso”, “iniciar clipe” ou “terminar clipe”.", cfg.voice, [] {
			VoiceToggle();
			if (cfg.voice && !cfg.clips) Clip();
		})});
	Group(x, y, w, L"", {
		To(L"dv", L"Abrir pasta das gravações", [] { OpenDir(RecDir()); }, L"\uE8B7"),
		To(L"dc", L"Abrir pasta dos clipes", [] { OpenDir(videoDir + L"\\Clipes"); }, L"\uE8B7")});
}
static float hue, sat = 1, val = 1;
static unsigned hueWas = 0xFFFFFFFF, dyePick = 0xA69BF0, *hueOf = &cfg.accRgb; // que cor o quadro está mudando
static unsigned Hsv(float h, float s, float v)
{
	auto f = [&](float n) { float k = fmodf(n + h * 6, 6.f); return (unsigned)lroundf(255 * (v - v * s * max(0.f, min(min(k, 4 - k), 1.f)))); };
	return f(5) << 16 | f(3) << 8 | f(1);
}
static void HueSync(bool check = false)
{
	if (check && hueWas == *hueOf) return;
	hueWas = *hueOf;
	float r = (hueWas >> 16 & 255) / 255.f, g = (hueWas >> 8 & 255) / 255.f, b = (hueWas & 255) / 255.f, M_ = max(r, max(g, b)), d = M_ - min(r, min(g, b));
	val = M_;
	sat = M_ > 0 ? d / M_ : 0;
	if (d > 0) hue = (M_ == r ? fmodf((g - b) / d + 6, 6.f) : M_ == g ? (b - r) / d + 2 : (r - g) / d + 4) / 6;
}
static void ResetAsk();
static void MakeEditFont();
static std::wstring dyeKey = L"tudo"; // a parte escolhida na página Temas
static int lookTab;
static void HueDone();
static void HueBox(float x, float y, float qw, float ph)
{
	// Quadro de cor: em cima mais claro, para a direita mais forte. A barra do lado troca o tom.
	RectF q(x, y, qw, ph), h(x + qw + 16, y, 26, ph);
	HueSync(true);
	{
		Region was;
		G->GetClip(&was);
		GraphicsPath p;
		ShapePath(p, q, SHAPE_SOFT);
		LinearGradientBrush b1(RectF(q.X - 1, q.Y, q.Width + 2, q.Height), Color(255, 255, 255, 255), Color(0xFF000000 | Hsv(hue, 1, 1)), LinearGradientModeHorizontal);
		LinearGradientBrush b2(RectF(q.X, q.Y - 1, q.Width, q.Height + 2), Color(0, 0, 0, 0), Color(255, 0, 0, 0), LinearGradientModeVertical);
		G->FillPath(&b1, &p);
		G->FillPath(&b2, &p);
		LinearGradientBrush b3(RectF(h.X, h.Y - 1, h.Width, h.Height + 2), Color(255, 255, 0, 0), Color(255, 255, 0, 0), LinearGradientModeVertical);
		Color cs[7];
		REAL ps[7];
		for (int i = 0; i < 7; i++) { cs[i] = Color(0xFF000000 | Hsv(i / 6.f, 1, 1)); ps[i] = i / 6.f; }
		b3.SetInterpolationColors(cs, ps, 7);
		G->FillRectangle(&b3, h);
		G->SetClip(&was);
	}
	RectF dot(q.X + sat * q.Width - 9, q.Y + (1 - val) * q.Height - 9, 18, 18);
	Fill(dot, 9, 0xFF000000 | *hueOf);
	Stroke(RectF(dot.X - 2, dot.Y - 2, 22, 22), 11, 0x48000000, 1.5f); // no canto branco, a bolinha branca sumia
	Stroke(dot, 9, 0xFFFFFFFF, 3);
	Stroke(RectF(h.X - 4, h.Y + hue * h.Height - 5, h.Width + 8, 10), 5, M().text, 2.5f);
	auto grab = [&](const wchar_t *id, RectF r, std::function<void(float, float)> f) { Hit z{r, nullptr, nullptr, 0, id}; z.grab = f; hits.push_back(z); };
	grab(L"corsv", q, [q](float mx, float my) { sat = min(1.f, max(0.f, (mx - q.X) / q.Width)); val = min(1.f, max(0.f, 1 - (my - q.Y) / q.Height)); *hueOf = hueWas = Hsv(hue, sat, val); HueDone(); });
	grab(L"corh", h, [h](float, float my) { hue = min(.999f, max(0.f, (my - h.Y) / h.Height)); if (sat < .05f) sat = .8f; if (val < .1f) val = .9f; *hueOf = hueWas = Hsv(hue, sat, val); HueDone(); });
}
static const struct { const wchar_t *name; unsigned c; } SWATCH[] = {
	{L"Preto total", 0x0B0B0C}, {L"Claro", 0xFFFFFF}, {L"Cinza", 0xD6D8DE}, {L"Lima", 0xD9F95F}, {L"Violeta", 0xA69BF0}, {L"Roxo", 0x5B2BD9}, {L"Azul", 0x2A4BE8}, {L"Céu", 0xBFE0FA},
	{L"Oceano", 0x0C2B3E}, {L"Menta", 0xA5E8CB}, {L"Floresta", 0x14532D}, {L"Areia", 0xEFE3C8}, {L"Pêssego", 0xFFC9A6}, {L"Coral", 0xFF7A59}, {L"Rosa", 0xFF9CC8}, {L"Vinho", 0x5A1230}};
static const wchar_t *DASHN[] = {L"Painel da live", L"Câmera", L"Som", L"Pessoas na live", L"Números", L"Acontecendo agora", L"Saúde da live"};
static const wchar_t *DyeName(const std::wstring &k)
{
	if (k.back() == L':') return DyeName(k.substr(0, k.size() - 1));
	return k == L"fundo" || k[0] == L'l' ? L"Fundo do app" : k == L"tudo" ? L"Tema inteiro" : k == L"blocos" ? L"Blocos" : k == L"cor" ? L"Cor de destaque" : k == L"barra" ? L"Barra principal" : k == L"pag" ? L"Páginas" : k == L"nav" ? L"Opções" : k[0] == L'd' ? DASHN[_wtoi(k.c_str() + 1) % 7] : PanName(_wtoi(k.c_str() + 1));
}
static unsigned PartColor(const std::wstring &k);
static void DyePick(const std::wstring &k)
{
	if (naming == NAME_HEX) naming = -1; // o código que estava aberto era de outra parte
	dyeKey = k;
	dyePick = PartColor(k);
	hueWas = 0xFFFFFFFF;
}
// O fundo do cartão de um tema com degradê.
static void RoundPath(GraphicsPath &p, RectF r, float rad)
{
	const float d = min(rad * 2, min(r.Width, r.Height));
	p.AddArc(r.X, r.Y, d, d, 180, 90);
	p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
	p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
	p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
	p.CloseFigure();
}
static void GroundCard(const Blend &q, RectF r)
{
	if (Skip(r)) return;
	struct Pic { std::vector<DWORD> dots; std::unique_ptr<Bitmap> b; };
	std::vector<unsigned> key = {q.c[0], q.g[0], q.g[1], q.g[2]};
	if (r.Width > 200) {
		// Área grande: esticar demora. Ela nasce do tamanho certo, com os cantos já redondos, e é só copiar.
		static std::map<std::vector<unsigned>, Pic> big;
		static size_t sum;
		Matrix m;
		REAL e[6];
		G->GetTransform(&m);
		m.GetElements(e);
		const int w = max(1, (int)lroundf(r.Width * e[0])), h = max(1, (int)lroundf(r.Height * e[3]));
		key.push_back(w); key.push_back(h);
		if (sum > 4000000) { big.clear(); sum = 0; }
		Pic &one = big[key];
		if (!one.b) {
			sum += (size_t)w * h;
			one.dots.resize((size_t)w * h);
			GroundMake(one.dots.data(), w, h, q);
			const float rad = min(16 * e[0], min(w, h) / 2.f);
			for (int y = 0; y < h; y++) {
				const float dy = rad - min(y + .5f, h - y - .5f);
				for (int i = 0; dy > 0 && i + .5f < rad; i++) { // só os cantos: i pontos a partir de cada ponta da linha
					const float dx = rad - i - .5f, in = min(1.f, max(0.f, rad - sqrtf(dx * dx + dy * dy) + .5f));
					if (in < 1) for (int x : {i, w - 1 - i}) { DWORD &c = one.dots[(size_t)y * w + x]; const DWORD k = (DWORD)(in * 255); c = k << 24 | (c >> 16 & 255) * k / 255 << 16 | (c >> 8 & 255) * k / 255 << 8 | (c & 255) * k / 255; }
				}
			}
			one.b = std::make_unique<Bitmap>(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)one.dots.data());
		}
		G->ResetTransform();
		G->DrawImage(one.b.get(), (int)lroundf(r.X * e[0] + e[4]), (int)lroundf(r.Y * e[3] + e[5]), w, h);
		G->SetTransform(&m);
		return;
	}
	static std::map<std::vector<unsigned>, Pic> all; // pequena; esticada fica lisa
	if (all.size() > 120) all.clear(); // escolhendo uma cor com o mouse, cada tom faz uma
	Pic &pic = all[key];
	if (!pic.b) { pic.dots.resize(96 * 60); GroundMake(pic.dots.data(), 96, 60, q); pic.b = std::make_unique<Bitmap>(96, 60, 96 * 4, PixelFormat32bppRGB, (BYTE *)pic.dots.data()); }
	GraphicsPath p;
	RoundPath(p, r, 16);
	TextureBrush tb(pic.b.get(), WrapModeTileFlipXY);
	tb.TranslateTransform(r.X, r.Y);
	tb.ScaleTransform(r.Width / 96, r.Height / 60);
	G->FillPath(&tb, &p);
}
// Os temas em que cada bloco tem a sua cor: o cartão é uma miniatura da home.
static void LookBlends(float x, float y, float w, float end, int from)
{
	const int per = hostOn ? 2 : w < 700 ? 3 : 4;
	const int many = from ? 11 : 8;
	static const int NEW[] = {36, NEVOA, NEVOA + 2};
	const float cw = (w - 14 * (per - 1)) / per, mh = hostOn ? cw * .6f : min(cw * .62f, (end - y) / ((many + per - 1) / per) - 48);
	for (int n = 0; n < many; n++) {
		int i = !from ? n : n < 3 ? NEW[n] : from + n - 3; // os mais novos vêm primeiro
		if (BlendDark(i) != AppDark()) i = Twin(i); // o sol e a lua trocam todos os cartões de uma vez
		const Blend &q = BLENDS[i];
		RectF r(x + (n % per) * (cw + 14), y + (n / per) * (mh + 48), cw, mh);
		const std::wstring id = L"mescla" + std::to_wstring(i);
		if (q.g[0]) GroundCard(q, r);
		else Fill(r, 16, 0xFF000000 | q.c[0]);
		const float g = 5, X = r.X + 8, Y = r.Y + 8, W = r.Width - 16, H = r.Height - 16, bh = H * .16f, h = H - bh - g, lw = W * .23f, rw = W * .25f, mw = W - lw - rw - 2 * g, ph = h * .58f;
		auto box = [&](int n, RectF b) {
			Dye d(q.c[n], q.accent, q.g[0] && q.c[n] == q.c[7]);
			Fill(b, 6, M().panel);
			if (n == 1) { Fill(RectF(b.GetRight() - b.Width * .24f, b.Y + 3, b.Width * .24f - 4, b.Height - 6), 9, A().bg); for (int k = 0; k < 4; k++) Fill(RectF(b.X + 5 + k * (b.Height - 2), b.Y + 4, b.Height - 8, b.Height - 8), 9, k ? M().raised : A().bg); return; }
			Fill(RectF(b.X + 6, b.Y + 6, b.Width * .5f, 4), 2, M().text);
			if (b.Height > 30) Fill(RectF(b.X + 6, b.Y + 14, b.Width - 12, min(9.f, b.Height - 18)), 4, n == 2 ? A().bg : M().raised);
			if (b.Height > 46) Fill(RectF(b.X + 6, b.Y + 27, b.Width - 12, 9), 4, M().raised);
		};
		box(2, RectF(X, Y, lw, h));
		Fill(RectF(X + lw + g, Y, mw, ph), 6, 0xFF15161A);
		box(3, RectF(X + lw + g, Y + ph + g, (mw - g) / 2, h - ph - g));
		box(4, RectF(X + lw + g + (mw + g) / 2, Y + ph + g, (mw - g) / 2, h - ph - g));
		box(5, RectF(X + W - rw, Y, rw, (h - g) / 2));
		box(6, RectF(X + W - rw, Y + (h + g) / 2, rw, (h - g) / 2));
		box(1, RectF(X, Y + h + g, W, bh));
		Hover(id, r, 16);
		if (cfg.blend == i) { RectF o = r; o.Inflate(4, 4); Stroke(o, 20, M().text, 3); }
		rawText = true;
		Txt(BlendName(i), RectF(r.X + 2, r.GetBottom() + 9, cw - 4, 22), 14, SEMI, M().text);
		rawText = false;
		Ring(id, r, 16);
		Add(id, r, [i] { cfg.sysMode = false; BlendSet(i); SaveCfg(); });
	}
}
#include "temas.inl"
static void DyeOpen(const std::wstring &k) { DyePick(k); lookTab = 3; Go(PG_LOOK); }
static float mineHigh = 900; // a altura que os temas da pessoa pedem, no painel da home
static void NvLegacy(bool old);
static void Look(RectF a)
{
	Panel(a);
	float x = a.X + 24, y = a.Y + 20;
	Title(L"Temas", x, y, 300);
	const bool thin = hostOn || a.Width < 640;
	if (thin) y += 54;
	Seg(L"ltab", thin ? RectF(x, y, a.Width - 48, 42) : RectF(a.GetRight() - 24 - 430, a.Y + 16, 430, 42), {L"Temas", L"Mesclados", L"Degradê", L"Meus temas"}, lookTab, [](int i) { StartFade(); lookTab = i; DyePick(dyeKey); Redraw(); });
	y += 54;
	if (lookTab == 1 || lookTab == 2) { LookBlends(x, y + 6, a.Width - 48, a.GetBottom() - 20, lookTab == 2 ? 8 : 0); return; }
	if (lookTab == 3) { mineHigh = LookMine(x, y, a.Width - 48, a.GetBottom() - 20) - a.Y + 20; return; }
	if (hostOn && Novo()) { // estreito: o nome em cima e a escolha embaixo
		Label(L"Visual do app", x, y, a.Width - 48);
		Seg(L"visual", RectF(x, y + 28, a.Width - 48, 42), {L"Novo", L"Modo legado"}, cfg.legado, [](int i) { NvLegacy(i == 1); });
		y += 88;
	}
	if (!hostOn) {
		// O visual novo e o de antes: muda só a aparência, e dá para voltar quando quiser.
		const float sw = min(280.f, (a.Width - 48) * .55f), lw = a.Width - 48 - sw - 12;
		Txt(L"Visual do app", RectF(x, y - 2, lw, 22), 14, SEMI, M().text);
		const wchar_t *how = Novo() ? L"Novo: limpo, com uma barra só." : L"Modo legado: com a barra embaixo.";
		Txt(how, RectF(x, y + 19, lw, 20), min(13.f, max(11.f, 13 * lw / TextW(how, 13, REG))), REG, M().soft);
		Seg(L"visual", RectF(a.GetRight() - 24 - sw, y - 2, sw, 42), {L"Novo", L"Modo legado"}, cfg.legado, [](int i) { NvLegacy(i == 1); });
		y += 54;
	}
	// Claro e escuro são o padrão, com cor de destaque à escolha. Os temas já vêm com a cor deles.
	const int per = hostOn ? 2 : 6, all = MODE_N - 2 + OWN_N, rows = (all + per - 1) / per;
	const bool side = !hostOn && a.Width >= 760;
	const bool tight = !hostOn && !side && a.GetBottom() - y < 760; // janela pequena: a aparência encolhe para as letras não ficarem atrás da barra
	{
		// Claro, escuro ou como o Windows: três telinhas.
		const float gw = side ? min(440.f, a.Width * .44f) : a.Width - 48, mw3 = (gw - 24) / 3, mh3 = tight ? 58.f : 92.f;
		Label(L"Aparência", x, y, gw);
		const int now = cfg.sysMode ? 2 : Novo() && cfg.blend >= LIMPO && cfg.blend < BLEND_N ? cfg.blend - LIMPO : cfg.blend < 0 && cfg.mode < 2 ? cfg.mode == 1 ? 0 : 1 : -1;
		for (int i = 0; i < 3; i++) {
			RectF r(x + i * (mw3 + 12), y + 30, mw3, mh3);
			const std::wstring id = L"apar" + std::to_wstring(i);
			Shrink z(id, r);
			auto half = [&](const Mode &m, RectF clip) {
				Region was;
				G->GetClip(&was);
				G->SetClip(clip, CombineModeIntersect);
				Fill(r, 20, m.raised);
				Fill(RectF(r.X + 14, r.Y + 12, r.Width - 28, 8), 4, Mix(m.raised, m.text, .22f));
				if (!tight) Fill(RectF(r.X + r.Width * .3f, r.Y + 28, r.Width * .4f, 8), 4, Mix(m.raised, m.text, .22f));
				if (!tight) Fill(RectF(r.X + 10, r.Y + 46, r.Width - 20, mh3 - 56), 11, m.panel | 0xFF000000);
				G->SetClip(&was);
			};
			if (i != 1) half(MODES[1], i ? RectF(r.X, r.Y, r.Width / 2, r.Height) : r);
			if (i) half(MODES[0], i == 2 ? RectF(r.X + r.Width / 2, r.Y, r.Width / 2, r.Height) : r);
			Hover(id, r, 20);
			const float on = Anim(id + L"~o", now == i ? 1.f : 0.f, 220);
			if (on > .01f) { RectF o = r; o.Inflate(4, 4); Stroke(o, 24, Fade(A().bg, on), 2.5f); }
			const wchar_t *N[] = {L"Claro", L"Escuro", L"Automático"};
			const float tw = TextW(N[i], 13, SEMI) + 24;
			const RectF chip(r.X + (r.Width - tw) / 2, r.GetBottom() + (tight ? -32.f : 12.f), tw, 26);
			Fill(chip, 13, Mix(tight ? Over(MODES[cfg.mode].base, M().panel) : M().block, A().bg, on));
			Txt(N[i], chip, 13, SEMI, Mix(M().text, A().fg, on), 1);
			Ring(id, r, 20);
			Add(id, RectF(r.X, r.Y, r.Width, r.Height + (tight ? 0 : 38)), [i] {
				if (i == 2) { StartFade(); cfg.sysMode = true; if (cfg.blend < 0 && cfg.mode > 1) ThemeSet(WinDark() ? 0 : 1); cfg.sysMode = true; SysSync(); }
				else if (Novo()) { cfg.sysMode = false; cfg.dye.clear(); BlendSet(LIMPO + i); }
				else ThemeSet(i ? 0 : 1);
				SaveCfg();
				Redraw();
			});
		}
	}
	// A cor de destaque, do lado quando cabe.
	{
		const float ax = side ? x + min(440.f, a.Width * .44f) + 36 : x, aw = side ? a.GetRight() - 24 - ax : a.Width - 48;
		if (!side) y += tight ? 104.f : 184.f;
		Label(L"Cor de destaque", ax, y, aw);
		static const int ORDER[] = {6, 0, 1, 2, 3, 4, 5, 7, 8};
		const int line = side || hostOn ? 5 : 9;
		const float cs = min(side ? 84.f : 76.f, aw / line);
		int myAcc = -1; // num tema da pessoa, qual destes círculos tem a cor dele
		if (MyAt(cfg.blend)) { myAcc = 8; for (int i : ORDER) if (i != 8 && (AccentOf(i).bg & 0xFFFFFF) == PartColor(L"cor")) myAcc = i; }
		for (int k = 0; k < 9; k++) {
			const int i = ORDER[k];
			RectF r(ax + 5 + (k % line) * cs, y + 34 + (k / line) * (side ? 62.f : 58.f), 42, 42);
			const std::wstring id = L"cor" + std::to_wstring(i);
			Shrink z(id, r);
			SolidBrush b(Color(AccentOf(i).bg));
			G->FillEllipse(&b, r);
			if (i == 8) Icon(L"\uE70F", r, 15, AccentOf(8).fg);
			const bool sel = myAcc >= 0 ? myAcc == i : cfg.accent == i;
			const float on = Anim(id + L"~o", sel ? 1.f : 0.f, 220);
			if (on > .01f) { RectF o = r; o.Inflate(2 + 3 * on, 2 + 3 * on); Stroke(o, o.Width / 2, Fade(i == 6 ? M().text : AccentOf(i).bg, on), 2.5f); }
			if (Bare(hoverId) == id && !sel) { RectF o = r; o.Inflate(4, 4); Stroke(o, o.Width / 2, M().faint, 1.5f); }
			Ring(id, r, 24);
			Add(id, r, [i] {
				AccBox();
				if (MyAt(cfg.blend)) { if (i != 8) { StartFade(); MySet(L"cor", (int)(AccentOf(i).bg & 0xFFFFFF)); SaveCfg(); } HueSync(); return; } // num tema da pessoa, a cor é do tema
				if (i == 8) HueSync();
				SetMode(cfg.mode, i);
			});
		}
		y += side ? 190.f : 34 + ((9 + line - 1) / line) * 58.f + 14;
	}
	Label(L"Temas", x, y, 300);
	{
		const float tw = TextW(L"Criar tema", 13, SEMI), bw = min(a.Width - 200, tw + 46);
		const RectF r(a.GetRight() - 24 - bw, y - 9, bw, 34);
		Shrink z(L"mtcria", r);
		Fill(r, 99, M().raised);
		Hover(L"mtcria", r, 99);
		Icon(L"\uE710", RectF(r.X + 13, r.Y, 16, r.Height), 12, M().text);
		Txt(L"Criar tema", RectF(r.X + 33, r.Y, bw - 42, r.Height), 13, SEMI, M().text);
		Ring(L"mtcria", r, 17);
		Add(L"mtcria", r, [go = !hostOn] { MyNew(go); });
	}
	y += 30;
	const float folga = a.GetBottom() - y - 28 - 8 / 4 * 48 - 36; // o que sobra para os cartões e para o quadro da "Sua cor"
	const bool lado = !hostOn && cfg.accent == 8 && folga - rows * 64 < 90; // janela baixa: o quadro fica ao lado das letras, e não embaixo
	const float cw = (a.Width - 48 - 12 * (per - 1)) / per, chh = hostOn ? 76.f : min(112.f, max(52.f, (folga - (cfg.accent == 8 && !lado ? 150 : 0)) / rows - 12));
	auto card = [&](int i, float cx, float cy) {
		const float w = cw;
		const int own = i < MODE_N ? -1 : BlendDark(OWN_B + (i - MODE_N) * 2) == AppDark() ? OWN_B + (i - MODE_N) * 2 : OWN_B + (i - MODE_N) * 2 + 1; // os de nome próprio seguem o sol e a lua
		std::unique_ptr<Dye> d;
		if (own >= 0) d = std::make_unique<Dye>(BLENDS[own].c[7], BLENDS[own].accent, true);
		const Mode &m = own < 0 ? MODES[i] : M();
		RectF r(cx, cy, w, chh);
		std::wstring id = L"modo" + std::to_wstring(i);
		if (own >= 0) GroundCard(BLENDS[own], r);
		else if (i == 6 || i == 7) {
			LinearGradientBrush gb(r, Color(0xFF2EB8C9), Color(0xFF8A4FD8), LinearGradientModeForwardDiagonal);
			GraphicsPath p;
			RoundPath(p, r, 16);
			G->FillPath(&gb, &p);
			if (i == 7) { SolidBrush k(Color(0x80000000)); G->FillPath(&k, &p); }
		} else Fill(r, 16, m.base);
		Fill(RectF(r.X + 10, r.Y + 8, r.Width - 20, chh - 42), 10, m.panel);
		const bool low = chh < 70; // baixinho: só cabe um traço
		Fill(RectF(r.X + 20, r.Y + (low ? 8 + (chh - 42) / 2 - 4 : 17), min(r.Width * .36f, r.Width - 84), low ? 7.f : 9.f), 5, m.text);
		if (!low) Fill(RectF(r.X + 20, r.Y + 31, r.Width * .24f, 7), 4, m.soft);
		Fill(RectF(r.GetRight() - 56, r.Y + 8 + (chh - 42) / 2 - (low ? 5 : 9), 36, low ? 10.f : 18.f), 10, own >= 0 ? A().bg : DEF[i] >= 0 ? ACCENTS[DEF[i]].bg : cfg.accent == 6 ? (i == 1 ? 0xFF0E0F1A : 0xFFF4F4F5) : A().bg);
		const RectF nr(r.X + (w < 110 ? 9 : 12), r.GetBottom() - 31, r.Width - (w < 110 ? 14 : 20), 28);
		const wchar_t *nome = own >= 0 ? BLENDS[own].a : m.name;
		Txt(nome, nr, FitSize(Tr(nome), nr, 13, SEMI, false), SEMI, m.text);
		d.reset();
		if (own >= 0 ? cfg.blend == own : cfg.mode == i && cfg.blend < 0) { RectF o = r; o.Inflate(4, 4); Stroke(o, 20, A().bg, 3); }
		Ring(id, r, 16);
		Add(id, r, [i, own] { if (own < 0) { ThemeSet(i); return; } cfg.sysMode = false; BlendSet(own); SaveCfg(); });
	};
	static const int MO[MODE_N - 2 + OWN_N] = {MODE_N, MODE_N + 1, 4, 17, 16, 3, 2, 5, 14, 15, 6, 7, 12, 8, 9, 10, 11, 13};
	for (int k = 0; k < all; k++) card(MO[k], x + (k % per) * (cw + 12), y + (k / per) * (chh + 12));
	y += rows * (chh + 12) + 6;
	const int fp = hostOn ? 2 : 4;
	const float aw = a.Width - 48, lw = lado ? roundf(aw * (aw < 700 ? .62f : .56f)) : aw;
	Label(L"Letra", x, y, min(lw, 300.f));
	wchar_t hex[16];
	swprintf_s(hex, L"#%06X", MyAt(cfg.blend) ? PartColor(L"cor") : cfg.accRgb);
	if (lado) {
		const float px = x + lw + 24, pw = aw - lw - 24;
		Label(L"Sua cor", px, y, pw - 70);
		Txt(hex, RectF(px, y, pw, 20), 13, SEMI, M().soft, 2);
		AccBox();
		HueBox(px, y + 28, pw - 46, 88);
	}
	y += 28;
	int at = 0; // quantas entraram na lista
	{
		float fx = x, fw = (lw - 8 * (fp - 1)) / fp;
		for (int i : {1, 0, 2, 3, 4, 5, 6, 7}) { // a Google Sans, que é a do app, vem primeiro
#ifndef _WIN32
			static const std::vector<bool> has = [] { std::vector<bool> o; for (auto &q : FACES) o.push_back(q.own || FontFamily(q.reg).IsAvailable()); return o; }();
			if (!has[i]) continue; // letras que vêm no Windows só aparecem se a pessoa tiver
#endif
			RectF r(fx + (at % fp) * (fw + 8), y + (at / fp) * 48, fw, 40);
			at++;
			std::wstring id = L"letra" + std::to_wstring(i);
			bool on = cfg.font == i;
			Bloom(id, r, 14, on, SelBg(), M().block);
			if (!on) Hover(id, r, 14);
			faceNow = i;
			rawText = true;
			const RectF nr(r.X + 5, r.Y, r.Width - 10, r.Height);
			Txt(FACES[i].name, nr, FitSize(FACES[i].name, nr, 14, SEMI, false), SEMI, on ? SelFg() : M().text, 1);
			rawText = false;
			faceNow = -1;
			Ring(id, r, 14);
			Add(id, r, [i] { StartFade(); cfg.font = i; MakeEditFont(); SaveCfg(); Redraw(); });
		}
	}
	y += (at + fp - 1) / fp * 48 + 12;
	float end = a.GetBottom() - 16;
	if (cfg.accent == 8 && !lado && end - y >= 56) {
		const float ph = min(end - y, 170.f);
		AccBox();
		HueBox(x, y, min(300.f, a.Width - 48 - 42), ph);
		if (!hostOn) Fill(RectF(x + 362, y, 120, min(ph, 60.f)), 14, A().bg);
		if (!hostOn) Txt(hex, RectF(x + 362, y, 120, min(ph, 60.f)), 14, SEMI, A().fg, 1);
	}
}
static const float TOP = 66; // barra de cima, desenhada pelo app
static int capHot;
static void OneStart();
static float NavTop();
// O app ocupa o monitor inteiro, por cima da barra do Windows. F11 ou Esc volta.
static bool appFull;
static double fullAt = -1e9;
static void Render(HWND h, HDC dc, RECT rc, RECT area);
static RECT FullRect()
{
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &mi);
	RECT r = mi.rcMonitor, o;
	if (testing) { GetWindowRect(wnd, &o); OffsetRect(&r, o.left - r.left, o.top - r.top); }
	return r;
}
// O navegador para de cuidar do vídeo quando outra janela cobre a dele inteira, e a tela capturada fica com o vídeo ruim ou parado.
// Uma janela com um furo não conta como cobertura: aqui é um ponto só, na borda que fica fora do monitor.
static void Unshade()
{
#ifdef _WIN32
	static auto snap = (BOOL(WINAPI *)(HWND))GetProcAddress(GetModuleHandleW(L"user32.dll"), "IsWindowArranged");
	static int was;
	if (IsIconic(wnd)) return;
	const int is = appFull ? 2 : IsZoomed(wnd) || (snap && snap(wnd)) ? 1 : 0;
	if (is == was) return;
	was = is;
	HRGN all = nullptr;
	if (is) {
		const int x = is == 2 ? 40 : 0; // em tela cheia, longe do canto, onde o mouse costuma parar
		HRGN dot = CreateRectRgn(x, 0, x + 1, 1);
		all = CreateRectRgn(0, 0, 32000, 32000);
		CombineRgn(all, all, dot, RGN_DIFF);
		DeleteObject(dot);
	}
	if (!SetWindowRgn(wnd, all, FALSE) && all) DeleteObject(all);
#endif
}
static void AppFull(bool on)
{
	// Uma mudança só: a janela não sai de maximizada nem passa por tamanhos do meio, que piscavam.
	static RECT was;
	if (on == appFull || IsIconic(wnd)) return;
	BoxAct(on ? "tela cheia" : "sair da tela cheia");
	const LONG_PTR st = GetWindowLongPtrW(wnd, GWL_STYLE);
	const BOOL still = TRUE;
	DwmSetWindowAttribute(wnd, DWMWA_TRANSITIONS_FORCEDISABLED, &still, sizeof still);
	static RECT inside;
	RECT r = was, c = inside;
	if (on) {
		GetWindowRect(wnd, &was);
		GetClientRect(wnd, &inside);
		r = FullRect();
		c = {0, 0, r.right - r.left, r.bottom - r.top};
	}
	appFull = on;
	fullAt = Now();
	hoverId.clear();
	if (on) Say(L"Tela cheia. Aperte F11 para voltar.");
	fade = 0;
	// Primeiro o desenho no tamanho novo, depois a janela: nunca aparece um quadro preto no meio.
#ifdef FYW_MEDIR
	if (!_wgetenv(L"FYW_FRIO"))
#endif
	if (!G) { warm = 1; Render(wnd, nullptr, c, c); warm = 2; }
	SetWindowLongPtrW(wnd, GWL_STYLE, on ? st & ~(WS_CAPTION | WS_THICKFRAME) : st | WS_CAPTION | WS_THICKFRAME);
	const double t0 = Now();
	SetWindowPos(wnd, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOCOPYBITS | (testing ? SWP_NOACTIVATE : 0));
	RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
#ifdef FYW_MEDIR
	if (FILE *f = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\cheia.txt").c_str(), L"a")) { fprintf(f, "%.1f ", Now() - t0); fclose(f); }
#endif
	(void)t0;
	const BOOL normal = FALSE;
	DwmSetWindowAttribute(wnd, DWMWA_TRANSITIONS_FORCEDISABLED, &normal, sizeof normal);
	Redraw();
}
// O app abre maximizado, para a prévia nascer grande. Quem prefere uma janela menor encontra ela como deixou.
static bool winKept; // só depois de aberta
static bool WinTest()
{
#ifdef FYW_MEDIR
	if (_wgetenv(L"FYW_JANELA")) return false;
#endif
	return testing;
}
static void WinKeep()
{
	WINDOWPLACEMENT p{sizeof p};
	if (!winKept || WinTest() || appFull || IsIconic(wnd) || !IsWindowVisible(wnd) || !GetWindowPlacement(wnd, &p)) return;
	const RECT r = p.rcNormalPosition;
	const std::wstring s = std::to_wstring(IsZoomed(wnd) ? 1 : 0) + L" " + std::to_wstring(r.left) + L" " + std::to_wstring(r.top) + L" " + std::to_wstring(r.right) + L" " + std::to_wstring(r.bottom);
	if (s == cfg.winAt) return;
	cfg.winAt = s;
	if (!(GetKeyState(VK_LBUTTON) & 0x8000)) SaveCfg(); // arrastando, só ao soltar
}
static bool WinOpen()
{
	int big = 1;
	RECT r{};
	std::wistringstream in(cfg.winAt);
	if (!(in >> big >> r.left >> r.top >> r.right >> r.bottom)) return true;
	if (r.right - r.left > 300 && r.bottom - r.top > 200 && MonitorFromRect(&r, MONITOR_DEFAULTTONULL)) {
		WINDOWPLACEMENT p{sizeof p};
		GetWindowPlacement(wnd, &p);
		p.showCmd = SW_HIDE;
		p.rcNormalPosition = r;
		SetWindowPlacement(wnd, &p);
	}
	return big != 0;
}
static float TopTools(float left);
static void BarState(float sx, float sw);
static void TourDraw();
static void ByeDraw();
static void UseDraw();
static void TopBar()
{
	const float from = NavTop(), to = TopTools(from);
	BarState(from, to - 16 - from);
	const wchar_t *ic[] = {L"\uE921", IsZoomed(wnd) || appFull ? L"\uE923" : L"\uE922", L"\uE8BB"};
	const int code[] = {HTMINBUTTON, HTMAXBUTTON, HTCLOSE};
	for (int i = 0; i < 3; i++) {
		RectF b(CW - (3 - i) * 46.f, 0, 46, 40);
		bool hot = capHot == code[i];
		if (hot) Fill(b, 0, i == 2 ? 0xFFE0241A : 0x26808080);
		Icon(ic[i], b, 11, hot && i == 2 ? 0xFFFFFFFF : M().text);
	}
}
// Recolhe tudo de uma vez, para a live ficar grande; outro clique abre de novo.
static void FoldAll()
{
	BoxAct("recolher tudo");
	// Expandir devolve os painéis como estavam antes, e não todos abertos.
	const int now = cfg.fold & 7;
	if (now != 7) cfg.foldWas = now;
	cfg.fold = (cfg.fold & 8) | (now != 7 ? 7 : cfg.foldWas == 7 ? 0 : cfg.foldWas);
	picker = 0;
	platCfg = -1;
	SetFocus(wnd);
	SaveCfg();
	Redraw();
}
// Na linha de cima ficam os quatro grupos das Opções, sempre à vista, e depois o estúdio aberto e o modo um monitor.
static std::wstring StudioName();
static void MenuStudios();
// Tempo no ar e avisos do app, em duas linhas.
static void BarState(float sx, float sw)
{
	if (sw < 60) return;
	const float y = 12;
	const bool live = AnyLive(), rec = OutState(O_REC) != 0;
	if (moveP >= 0 || grabOn) {
		// Enquanto segura um painel ou uma linha, a barra explica o que fazer.
		const wchar_t *how = grabOn ? L"Entre duas, muda de lugar. Em cima de outra, agrupa." : L"No meio, troca os dois. Na beirada, divide o espaço.";
		if ((moveP == P_NAV && !grabOn) || TextW(how, 14, SEMI) + 40 > sw) how = L"Solte onde quiser.";
		RectF t(sx, 14, min(sw, TextW(how, 14, SEMI) + 40), 36);
		Fill(t, 18, A().bg);
		Txt(how, RectF(t.X + 14, t.Y, t.Width - 28, 36), 14, SEMI, A().fg, 1);
		return;
	}
	std::wstring st = live ? (liveTest ? L"Testando há " : L"Ao vivo há ") + Clock(liveSince) : rec ? L"Gravando há " + Clock(recSince) : markSince ? L"Clipando há " + Clock(markSince) : paused ? L"Em pausa há " + Clock(pauseSince) : L"";
	if (markSince && (live || rec)) st += L", " + Tr(L"Clipando há {}").replace(Tr(L"Clipando há {}").find(L"{}"), 2, Clock(markSince));
	if (live && paused) st += L", em pausa";
	if (st.empty()) {
		Qual q = LiveQual();
		int n = 0;
		for (bool b : cfg.plat) n += b;
		st = std::to_wstring(n) + (n == 1 ? L" plataforma, " : L" plataformas, ") + std::to_wstring(q.h) + L"p " + std::to_wstring(q.fps) + L" fps, " + Kbps(q.kbps);
	}
	if (live || rec || markSince) { SolidBrush b(Color(M().live)); G->FillEllipse(&b, sx, y + 6, 10.f, 10.f); }
	// "Tudo pronto" só quando está mesmo: plataforma ligada sem chave é avisada aqui.
	std::wstring toast = ::toast;
	if (toast == L"Tudo pronto.") for (int i = 0; i < P_COUNT; i++) if (cfg.plat[i] && cfg.key[i].empty()) { toast = Tr(L"Falta a chave") + L": " + PLAT[i]; break; }
	const float in = live || rec || markSince ? 18.f : 0.f, room = sw - in;
	for (const wchar_t *cut : {L" plataforma, ", L" plataformas, ", L" fps, "}) {
		size_t at = TextW(st, 16, SEMI) > room ? st.find(cut) : std::wstring::npos;
		if (at != std::wstring::npos) st = cut[1] == L'f' ? st.substr(0, at + 4) : st.substr(at + wcslen(cut));
	}
	const float stw = TextW(st, 16, SEMI);
	Txt(st, RectF(sx + in, y, room + 4, 22), stw > room ? max(12.f, 16 * room / stw) : 16.f, SEMI, M().text);
	const int thick = toastBad ? SEMI : REG;
	const float tw = TextW(toast, 14.5f, thick);
	Txt(toast, RectF(sx, y + 23, sw + 4, 20), tw > sw ? max(11.f, 14.5f * sw / tw) : 14.5f, thick, toastBad ? (Glass() ? M().text : M().live) : M().soft);
}
// O menu inteiro em bolinhas, na barra de baixo. O nome aparece ao passar o mouse.
static const int DOT_ALL[] = {PG_STUDIO, PG_DASH, PG_LIVE, PG_CAM, PG_SOUND, PG_PAUSE, PG_CLIPS, PG_DECK, PG_LOOK, -2, PG_CONF, -1, PG_GUEST, -3}; // a letra salva é a posição: novos só no fim
enum { DOT_MAX = sizeof DOT_ALL / sizeof *DOT_ALL };
static int DOTS[DOT_MAX], DOTN; // os que a pessoa deixou, na ordem dela; -3 é a foto do perfil
static int dotDown = -9; // botão da barra sendo segurado (-1 e -2 também são botões)
static bool dotDrag;
// No arquivo cada botão é uma letra. O Estúdio, os Temas e as Opções nunca somem. O Um monitor (-1) mora na linha de cima.
static bool DotCore(int p) { return p == PG_STUDIO || p == PG_DASH || p == PG_CAM || p == PG_SOUND || p == PG_LOOK || p == PG_CONF; }
static bool DotFixed(int p) { return p == PG_STUDIO || p == PG_LOOK || p == PG_CONF || p == -1 || p == -3; }
static int DotsAll() { return DOT_MAX - 1 - !cfg.faceBar; }
static int DotsN() { return DOTN + (DOTN < DotsAll()); } // com o "Mais", que guarda os outros
static void MenuDots();
static void DotsLoad()
{
	DOTN = 0;
	auto put = [](int p) { for (int i = 0; i < DOTN; i++) if (DOTS[i] == p) return; DOTS[DOTN++] = p; };
	if (cfg.layV == 3) cfg.layV = 4; // na versão 3 os painéis já foram arrumados
	// Uma vez só: a prévia ganha o espaço, e as colunas e a parte de baixo voltam ao tamanho automático.
	if (cfg.layV == 4) { cfg.dock[0] = cfg.dock[1] = cfg.dock[2] = 0; cfg.layV = 5; }
	for (wchar_t c : cfg.dots) if (c >= L'a' && c < L'a' + DOT_MAX) put(DOT_ALL[c - L'a']);
	DOTN = (int)(std::remove(DOTS, DOTS + DOTN, -1) - DOTS);
	if (!DOTN) for (int p : DOT_ALL) if (p != -3 && p != -1 && (!cfg.lean || DotCore(p))) put(p);
	put(PG_STUDIO);
	put(PG_CONF);
	// Os temas ficam sempre à vista: onde faltarem, entram antes das Opções.
	if (std::find(DOTS, DOTS + DOTN, (int)PG_LOOK) == DOTS + DOTN) {
		int *conf = std::find(DOTS, DOTS + DOTN, (int)PG_CONF);
		put(PG_LOOK);
		std::rotate(conf, DOTS + DOTN - 1, DOTS + DOTN);
	}
	// A foto fica na linha de cima. Quem preferir na barra: ela entra do lado da casinha e pode ser arrastada.
	if (!cfg.faceBar) DOTN = (int)(std::remove(DOTS, DOTS + DOTN, -3) - DOTS);
	else if (std::find(DOTS, DOTS + DOTN, -3) == DOTS + DOTN) {
		int *home = std::find(DOTS, DOTS + DOTN, (int)PG_STUDIO);
		put(-3);
		std::rotate(home, DOTS + DOTN - 1, DOTS + DOTN);
	}
}
static void DotsKeep()
{
	cfg.dots.clear();
	for (int i = 0; i < DOTN; i++) cfg.dots += (wchar_t)(L'a' + (std::find(DOT_ALL, DOT_ALL + DOT_MAX, DOTS[i]) - DOT_ALL));
}
static bool DotHas(int p) { return std::find(DOTS, DOTS + DOTN, p) != DOTS + DOTN; }
static void DotToggle(int p)
{
	if (DotHas(p)) DOTN = (int)(std::remove(DOTS, DOTS + DOTN, p) - DOTS);
	else DOTS[DOTN++] = p;
	DotsKeep();
	SaveCfg();
	Redraw();
}
static int DotOf(const std::wstring &id) { return id == L"menueu" ? cfg.faceBar ? -3 : -9 : id == L"menutec" ? -2 : id == L"menuum" ? -1 : id.size() > 4 && !id.compare(0, 4, L"menu") && iswdigit(id[4]) ? _wtoi(id.c_str() + 4) : -9; }
static const wchar_t *DotName(int p) { return p == -3 ? L"Perfil" : p == -2 ? L"Atalhos" : p == -1 ? L"Um monitor" : PAGE[p]; }
// Segurando um botão da barra: ele toma o lugar do que está mais perto.
static void DotOver(float x, float y)
{
	int best = -9;
	float d = 1e9f;
	for (auto &h : hits) if (const int p = DotOf(Bare(h.id)); p > -9) {
		const float q = hypotf(h.r.X + h.r.Width / 2 - x, h.r.Y + h.r.Height / 2 - y);
		if (q < d) { d = q; best = p; }
	}
	if (best == -9 || best == dotDown) return;
	int *a = std::find(DOTS, DOTS + DOTN, dotDown), *b = std::find(DOTS, DOTS + DOTN, best);
	if (a == DOTS + DOTN || b == DOTS + DOTN) return;
	if (a < b) std::rotate(a, a + 1, b + 1); else std::rotate(b, a, a + 1);
	DotsKeep();
}
static bool navSlim; // a barra está só com desenhos: os nomes aparecem ao passar o mouse
static const wchar_t *DotIcon(int n) { const int p = DOTS[n]; return p == -3 ? L"" : p == -2 ? L"\uE765" : p < 0 ? L"\uE90D" : fxOn && p == PG_STUDIO ? L"\uE72B" : PICON[p]; }
static std::wstring DotId(int n) { const int p = DOTS[n]; return p == -3 ? L"menueu" : p == -2 ? L"menutec" : p < 0 ? L"menuum" : L"menu" + std::to_wstring(p); }
static int DotCur() { int c = -1; for (int n = 0; n < DOTN; n++) if (DOTS[n] == (page == PG_CONF && confTab == 5 ? -2 : page == PG_CONF && confTab == 14 ? -3 : page)) c = n; return c; }
static void DotGo(int p)
{
	// Clicar de novo no que está aberto fecha.
	if (page != PG_STUDIO && !fxOn && page == (p < 0 ? PG_CONF : p) && (p >= 0 || confTab == (p == -2 ? 5 : p == -3 ? 14 : -1))) { Go(PG_STUDIO); return; }
	if (p == -2) { if (page != PG_CONF || confTab != 5) StartFade(); confTab = 5; Go(PG_CONF); }
	else if (p == -3) { if (page != PG_CONF || confTab != 14) StartFade(); confTab = 14; Go(PG_CONF); }
	else if (p < 0) OneStart();
	else if (p != PG_STUDIO || !FxBack()) Go(p);
}
// big: tamanho máximo da bolinha; mid: no centro do espaço.
static void DotFace(RectF c);
static float DotNav(RectF f, float end, float big, bool mid)
{
	const float gap = end - f.X < 560 ? 5.f : 8.f, d = min(big, (end - f.X - (DotsN() - 1) * gap) / DotsN()), y = f.Y + (f.Height - d) / 2;
	const float x0 = f.X + (mid ? (end - f.X - DotsN() * d - (DotsN() - 1) * gap) / 2 : 0);
	const int cur = DotCur();
	for (int n = 0; n < DOTN; n++) {
		RectF c(x0 + n * (d + gap), y, d, d);
		Fill(c, d / 2, M().raised);
		if (Glass()) Rim(c, d / 2, .8f);
	}
	const float at = cur < 0 ? -1e4f : x0 + Anim(L"bola~n", (float)cur, 320) * (d + gap);
	Fill(RectF(at, y, d, d), d / 2, SelBg());
	for (int n = 0; n < DOTN; n++) {
		const int p = DOTS[n];
		RectF c(x0 + n * (d + gap), y, d, d);
		const std::wstring id = DotId(n);
		const float near_ = max(0.f, 1 - fabsf(at - c.X) / d);
		if (near_ < .5f) Hover(id, c, d / 2);
		Icon(DotIcon(n), c, d * .37f * Pop(id), Mix(M().text, SelFg(), near_));
		if (p == -3) DotFace(c);
		Ring(id, c, d / 2);
		Add(id, c, [p] { DotGo(p); });
	}
	if (DOTN < DotsAll()) {
		const RectF c(x0 + DOTN * (d + gap), y, d, d);
		Fill(c, d / 2, M().raised);
		if (Glass()) Rim(c, d / 2, .8f);
		Hover(L"dotmais", c, d / 2);
		Icon(L"\uE712", c, d * .37f * Pop(L"dotmais"), M().text);
		Ring(L"dotmais", c, d / 2);
		Add(L"dotmais", c, MenuDots);
	}
	return x0 + DotsN() * (d + gap);
}
static float NavT(bool side) { return (float)(side ? cfg.navW : cfg.navT)[CH > CW]; }
static float NavH(float w) { return NavRows(w) == 2 ? 2 * NavT(false) - 24 : NavT(false); }
static void NavSize(float h, int rows) { cfg.navT[CH > CW] = (int)min(112.f, max(60.f, rows == 2 ? (h + 24) / 2 : h)); }
// No meio só existe onde há prévia embaixo ou em cima da barra; nas outras páginas ela desce.
static int NavAt()
{
	const int p = cfg.nav[CH > CW];
	if (p != 4) return p;
	if (fxOn) return 0;
	if (page == PG_STUDIO) return 4;
	return Tall() && page != PG_CAM && page != PG_PAUSE && page != PG_DASH ? 4 : 0;
}
static float navAtX, navAtY; // onde a barra está sendo segurada
static void NavPut(int at, int near_, int z)
{
	if (at < 0) return;
	StartFade();
	cfg.nav[CH > CW] = at;
	int s, q, c;
	if (at == 4 && freeOn && navDrop == 4) {
		// Solta exatamente onde o mouse está.
		POINT m;
		GetCursorPos(&m);
		ScreenToClient(wnd, &m);
		auto &v = freeV[FreeK()];
		v.erase(std::remove_if(v.begin(), v.end(), [](const FreeB &b) { return b.p == P_NAV; }), v.end());
		v.push_back({P_NAV, FreeF(FreeFit(P_NAV, RectF(navAtX - 16, navAtY - 38, min(freeA.Width, 1000.f), 76), 0))});
		FreeKeep();
	} else if (at == 4 && tallOn && near_ >= 0) {
		auto &g = grp[4];
		if (GrpIn(4, 5, P_NAV, s, q, c)) g.erase(g.begin() + q);
		if (GrpIn(4, 5, near_, s, q, c)) g.insert(g.begin() + q + (z == 4), Row{{{P_NAV, 1}}});
		TallKeep();
	}
	SaveCfg();
	Redraw();
}
// Segurando a barra: perto de cada lado da janela ela gruda ali; no meio, entre os painéis.
static void NavGrab(float x, float y)
{
	if (moveP < 0) {
		if (hypotf(x - slotDown.X, y - slotDown.Y) < 4) return;
		moveP = P_NAV;
		LiftStart(RectF(navR.X, navR.Y, min(navR.Width, 230.f), min(navR.Height, 230.f)), 22);
	}
	navDrop = dropS = -1;
	dropZ = 0;
	navAtX = x; navAtY = y;
	if (navR.Contains(x, y)) {}
	else if (y < TOP + 44) navDrop = 1;
	else if (y > CH - 90) navDrop = 0;
	else if (x < 96) navDrop = 2;
	else if (x > CW - 96) navDrop = 3;
	else if (page == PG_STUDIO && !fxOn) {
		if (tallOn && !freeOn) { SlotFind(x, y); if (dropS >= 0 && dropS != P_NAV) navDrop = 4; else dropS = -1; }
		else navDrop = 4;
	}
	POINT c{Px(x), Px(y)};
	ClientToScreen(wnd, &c);
	SetWindowPos(liftW, nullptr, c.x - liftAt.x, c.y - liftAt.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}
// Onde a barra vai cair, por cima de tudo.
static void NavMarks()
{
	if (moveP != P_NAV) return;
	Fill(navR, 22, (M().base & 0xFFFFFF) | 0xB3000000);
	if (navDrop < 0) return;
	const float e = Gap(), t = NavT(false), w = min(NavT(true), 96.f);
	RectF m(e, navDrop == 1 ? TOP : CH - e - t, CW - 2 * e, t);
	if (navDrop == 2 || navDrop == 3) m = RectF(navDrop == 2 ? e : CW - e - w, TOP, w, CH - TOP - e);
	if (navDrop == 4 && freeOn) m = FreeFit(P_NAV, RectF(navAtX - 16, navAtY - 38, min(freeA.Width, 1000.f), 76), 0);
	else if (navDrop == 4) {
		const RectF q = dropS >= 0 ? slotR[dropS] : prevR;
		const float h = min(t, q.Height / 2);
		m = dropS >= 0 ? RectF(e, dropZ == 4 ? q.GetBottom() - h : q.Y, CW - 2 * e, h) : RectF(q.X, q.GetBottom() - h, q.Width, h);
	}
	MarkClear(m);
	DropMark(m, 20, m.Width > 130);
}
// Seis pontinhos para pegar a barra.
static void NavGrabAt(RectF h, bool lying)
{
	const std::wstring id = L"pegabarra";
	const float t = Anim(id + L"~h", hoverId == id || dragId == id ? 1.f : 0.f, 160), z = 2.8f + .8f * t, x = h.X + h.Width / 2, y = h.Y + h.Height / 2;
	SolidBrush b(Color(Fade(Mix(M().faint, A().bg, t), max(t, Near(P_NAV)))));
	for (int i = 0; i < 6; i++) {
		const float u = (i % 2 - .5f) * 5, v = (i / 2 - 1) * 5.f;
		G->FillEllipse(&b, RectF(x + (lying ? v : u) - z / 2, y + (lying ? u : v) - z / 2, z, z));
	}
	Hit q{h, nullptr, nullptr, 0, id};
	if (freeOn && NavAt() == 4) { if (cfg.freeLock) return; q.grab = [](float x, float y) { FreeGrab(P_NAV, 0, x, y); }; }
	else q.grab = NavGrab;
	hits.push_back(q);
}
static float LiveW() { return CW >= 1300 ? 224.f : 196.f; }
// O botão mais forte da tela: cor cheia, maior e com um brilho em volta.
static void LiveButton(RectF r)
{
	const bool live = AnyLive();
	const std::wstring t = live ? liveTest ? L"Encerrar teste" : L"Encerrar live" : liveTest ? L"Testar a live" : L"Entrar ao vivo";
	const DWORD c = live ? M().live : A().bg, fg = live ? 0xFFFFFFFF : A().fg;
	const float v = Anim(L"live~g", Bare(hoverId) == L"live" ? 1.f : 0.f, 380);
	if (!cfg.contrast) for (int i = 1; i <= 5; i++) {
		RectF q = r;
		q.Inflate(i * (1.3f + .5f * v), i * (1.3f + .5f * v));
		Fill(q, 99, (DWORD)(15 + 9 * v) << 24 | (c & 0xFFFFFF));
	}
	Shrink z(L"live", r);
	Fill(r, 99, c);
	Hover(L"live", r, 99);
	const wchar_t *icon = live ? L"\uE71A" : L"\uE93E";
	if (r.Width < 110) Icon(icon, r, 19 * Pop(L"live"), fg);
	else {
		const float one = TextW(t, 17, SEMI), room = r.Width - 62, fs = one > room ? max(11.f, 17 * room / one) : 17.f, tw = min(one, room), x = r.X + (r.Width - tw - 28) / 2;
		Icon(icon, RectF(x, r.Y, 18, r.Height), 17 * Pop(L"live"), fg);
		Txt(t, RectF(x + 28, r.Y, tw + 6, r.Height), fs, SEMI, fg);
	}
	Ring(L"live", r, r.Height / 2);
	Add(L"live", r, ToggleLive);
}
// A foto na barra. Na página do perfil, a cor do tema aparece em volta.
static void Avatar(RectF r);
static Bitmap *MeFace();
static std::wstring MeName();
static void DotFace(RectF c)
{
	if (!MeFace() && MeName().empty()) { // sem conta nem foto, é um botão como os outros
		Icon(L"\uE77B", c, c.Width * (c.Width > 30 ? .37f : .57f), page == PG_CONF && confTab == 14 && !fxOn ? SelFg() : M().text);
		return;
	}
	const float in = Anim(L"eu~n", c.Width > 30 && page == PG_CONF && confTab == 14 && !fxOn ? 4.f : 0.f, 220);
	c.Inflate(-in, -in);
	Avatar(c);
}
static void MenuUse();
static void UseOpen();
static bool useOn; // o consumo está aberto no meio da tela
static bool useHid; // algum número não coube: ele aparece no menu do consumo
static std::vector<int> ViewPlats();
static void ViewPill(RectF r, bool full);
// Na lateral: as páginas de cima para baixo e as ações no pé. Larga, a barra mostra os nomes.
static void NavSide(RectF f)
{
	const bool wide = f.Width >= 150, live = AnyLive(), rec = OutState(O_REC) != 0;
	const float in = wide ? 10.f : max(8.f, (f.Width - 64) / 2), bw = f.Width - 2 * in, bh = f.Height < 640 ? 40.f : 48.f;
	navSlim = !wide;
	NavGrabAt(RectF(f.X + f.Width / 2 - 20, f.Y + 2, 40, 20), true);
	float y = f.GetBottom() - in;
	auto act = [&](const wchar_t *id, const wchar_t *t, const wchar_t *icon, int kind, void (*fn)()) {
		y -= bh;
		RectF r(f.X + in, y, bw, bh);
		if (wide) {
			Button(id, r, t, kind, fn, TextW(t, 15, SEMI) + 40 < bw ? icon : nullptr);
		} else {
			Fill(r, bh / 2, kind == 1 ? SelBg() : kind == 2 ? M().live : M().raised);
			Hover(id, r, bh / 2);
			Icon(icon, r, 17, kind == 1 ? SelFg() : kind == 2 ? 0xFFFFFFFF : M().text);
			Ring(id, r, bh / 2);
			Add(id, r, fn);
		}
		y -= 8;
	};
	y -= bh + 4;
	LiveButton(RectF(f.X + in, y, bw, bh + 4));
	y -= 12;
	act(L"grav", rec ? L"Parar" : L"Gravar", rec ? L"\uE71A" : L"\uE7C8", 0, ToggleRec);
	if (f.Height >= 680) act(L"clipja", L"Clipar", L"\uE8C6", 0, Clip);
	act(L"pausa", paused ? L"Voltei" : L"Pausar", paused ? L"\uE768" : L"\uE769", paused ? 1 : 0, [] { SetPause(!paused); });
	if (!ViewPlats().empty()) { y -= bh; ViewPill(RectF(f.X + in, y, bw, bh), false); y -= 8; }
	if (cfg.use & 1 && !useRow) { useHid = true; act(L"consumo", L"Consumo do PC", L"\uE9D9", 0, UseOpen); }
	if (page != PG_STUDIO || fxOn) act(L"volta", L"Voltar", L"\uE72B", 0, Back);
	y -= 6;
	Fill(RectF(f.X + in + 6, y, bw - 12, 1), 0, M().border);
	const float y0 = f.Y + 26, room = y - 8 - y0, gap = room < 520 ? 4.f : 8.f;
	const float d = min(wide ? 46.f : min(60.f, f.Width - 24), (room - (DotsN() - 1) * gap) / DotsN()), dw = wide ? bw : d, dx = f.X + (f.Width - dw) / 2;
	for (int n = 0; n < DOTN && !wide; n++) { RectF c(dx, y0 + n * (d + gap), dw, d); Fill(c, d / 2, M().raised); if (Glass()) Rim(c, d / 2, .8f); }
	const float at = DotCur() < 0 ? -1e4f : y0 + Anim(L"bola~n", (float)DotCur(), 320) * (d + gap);
	Fill(RectF(dx, at, dw, d), d / 2, SelBg());
	for (int n = 0; n < DOTN; n++) {
		const int p = DOTS[n];
		RectF c(dx, y0 + n * (d + gap), dw, d);
		const std::wstring id = DotId(n);
		const float near_ = max(0.f, 1 - fabsf(at - c.Y) / d);
		const DWORD fg = Mix(M().text, SelFg(), near_);
		if (near_ < .5f) Hover(id, c, d / 2);
		if (wide) {
			const std::wstring t = fxOn && p == PG_STUDIO ? L"Voltar" : DotName(p);
			const float tw = TextW(t, 14, SEMI), rm = c.Width - 52;
			Icon(DotIcon(n), RectF(c.X + 12, c.Y, 20, d), 16, fg);
			Txt(t, RectF(c.X + 42, c.Y, rm + 6, d), tw > rm ? max(11.f, 14 * rm / tw) : 14.f, SEMI, fg);
		} else Icon(DotIcon(n), c, d * .37f, fg);
		if (p == -3) DotFace(wide ? RectF(c.X + 8, c.Y + (d - 28) / 2, 28, 28) : c);
		Ring(id, c, d / 2);
		Add(id, c, [p] { DotGo(p); });
	}
	if (DOTN < DotsAll()) {
		const RectF c(dx, y0 + DOTN * (d + gap), dw, d);
		if (!wide) { Fill(c, d / 2, M().raised); if (Glass()) Rim(c, d / 2, .8f); }
		Hover(L"dotmais", c, d / 2);
		Icon(L"\uE712", wide ? RectF(c.X + 12, c.Y, 20, d) : c, wide ? 16.f : d * .37f, M().text);
		if (wide) Txt(L"Mais", RectF(c.X + 42, c.Y, c.Width - 46, d), 14, SEMI, M().text);
		Ring(L"dotmais", c, d / 2);
		Add(L"dotmais", c, MenuDots);
	}
}
static void UseBar(RectF f, float x0, float end);
static void UseDot(RectF r);
// ---------- quem está assistindo, em cada plataforma ----------
static int ViewOf(int p);
static void ViewLink();
static std::wstring Num(long long n);
static std::vector<int> ViewPlats()
{
	std::vector<int> v;
	for (int i = 0; i < P_COUNT; i++) if (OutState(i) == ST_ON) v.push_back(i);
#ifdef FYW_MEDIR
	if (_wgetenv(L"FYW_GENTE") && liveSince) v = {P_TWITCH, P_YOUTUBE, P_KICK};
#endif
	return v;
}
static std::wstring ViewText(int n) { return n < 0 ? L"—" : Num(n); }
static int ViewAll(const std::vector<int> &v) { int a = -1; for (int p : v) if (const int n = ViewOf(p); n >= 0) a = max(a, 0) + n; return a; }
static void MenuView();
// full: uma plataforma ao lado da outra. Sem lugar, só o total.
static float ViewW(bool full)
{
	const auto v = ViewPlats();
	if (v.empty()) return 0;
	if (!full) return 48 + TextW(ViewText(ViewAll(v)), 15, SEMI) + 16;
	float w = 28;
	for (int p : v) w += 22 + 7 + TextW(ViewText(ViewOf(p)), 15, SEMI) + 16;
	return w;
}
static void ViewPill(RectF r, bool full)
{
	const auto v = ViewPlats();
	if (v.empty()) return;
	const float q = min(r.Height / 2, 25.f);
	Fill(r, q, Mix(M().panel, A().bg, DarkMode() ? .2f : .34f));
	Stroke(r, q, Mix(M().panel, A().bg, DarkMode() ? .6f : .9f), 1.5f);
	Hover(L"gente", r, q);
	if (full) {
		float x = r.X + 16;
		for (int p : v) {
			const std::wstring t = ViewText(ViewOf(p));
			const float tw = TextW(t, 15, SEMI);
			PlatformBadge(p, x, r.Y + (r.Height - 22) / 2, 22);
			Txt(t, RectF(x + 29, r.Y, tw + 6, r.Height), 15, SEMI, M().text);
			x += 29 + tw + 16;
		}
	} else {
		const std::wstring t = ViewText(ViewAll(v));
		const float tw = TextW(t, 15, SEMI), x = r.X + (r.Width - tw - 26) / 2;
		if (r.Width >= tw + 40) { Icon(L"\uE716", RectF(x, r.Y, 20, r.Height), 16, M().text); Txt(t, RectF(x + 26, r.Y, tw + 6, r.Height), 15, SEMI, M().text); }
		else Txt(t, RectF(r.X + 3, r.Y, r.Width - 6, r.Height), min(15.f, 15 * (r.Width - 10) / max(1.f, tw)), SEMI, M().text, 1);
	}
	Ring(L"gente", r, q);
	Add(L"gente", r, MenuView);
}
static void MenuUse();
// A barra principal, em qualquer lugar: uma linha, duas quando falta largura, ou de pé na lateral.
static void NavBar(RectF f, int rows)
{
	Dye dye(L"barra");
	navR = slotR[P_NAV] = f;
	if (page == PG_STUDIO && !fxOn) navHome = f;
	navSlim = false;
	Panel(f);
	if (f.Height > f.Width) { NavSide(f); return; }
	const bool live = AnyLive(), rec = OutState(O_REC) != 0;
	if (rows == 2) {
		const float T = (f.Height + 24) / 2, d = T - 30, bh = T - 26, w = f.Width - 28;
		const bool use = cfg.use & 1 && !useRow;
		const bool back = page != PG_STUDIO || fxOn;
		const float vw = useRow ? 0 : ViewW(false), one = (w - 16 - (use ? bh + 8 : 0) - (back ? bh + 8 : 0) - (vw > 0 ? vw + 8 : 0)) / 3.4f;
		NavGrabAt(RectF(f.X + f.Width / 2 - 20, f.Y, 40, 13), true);
		DotNav(RectF(f.X + 14, f.Y + 13, w, d), f.GetRight() - 14, d, true);
		const float y = f.GetBottom() - 12 - bh;
		float x = f.X + 14;
		if (back) { RoundIcon(L"volta", RectF(x, y, bh, bh), L"\uE72B", Back); x += bh + 8; }
		if (use) { UseDot(RectF(x, y, bh, bh)); x += bh + 8; }
		if (vw > 0) { ViewPill(RectF(x, y, vw, bh), false); x += vw + 8; }
		Button(L"pausa", RectF(x, y, one, bh), paused ? L"Voltei" : L"Pausar", paused ? 1 : 0, [] { SetPause(!paused); }, paused ? L"\uE768" : L"\uE769"); x += one + 8;
		Button(L"grav", RectF(x, y, one, bh), rec ? L"Parar" : L"Gravar", 0, ToggleRec, rec ? L"\uE71A" : L"\uE7C8"); x += one + 8;
		LiveButton(RectF(x, y, f.GetRight() - 14 - x, bh));
		return;
	}
	NavGrabAt(RectF(f.X + 2, f.Y + (f.Height - 40) / 2, 22, 40), false);
	const float bh = min(60.f, f.Height - 26), by = f.Y + (f.Height - bh) / 2, bw = f.Width >= 1276 ? 140.f : 124.f;
	const float lw = LiveW();
	float bx = f.GetRight() - 16 - lw;
	LiveButton(RectF(bx, by - 2, lw, bh + 4));
	bx -= 4;
	bx -= bw + 12;
	Button(L"grav", RectF(bx, by, bw, bh), rec ? L"Parar" : L"Gravar", 0, ToggleRec, rec ? L"\uE71A" : L"\uE7C8");
	bx -= bw + 12;
	if (f.Width >= 1500) { Button(L"clipja", RectF(bx, by, bw, bh), L"Clipar", 0, Clip, L"\uE8C6"); bx -= bw + 12; }
	Button(L"pausa", RectF(bx, by, bw, bh), paused ? L"Voltei" : L"Pausar", paused ? 1 : 0, [] { SetPause(!paused); }, paused ? L"\uE768" : L"\uE769");
	// Voltar com o nome só quando sobra espaço; a primeira bolinha sempre volta para o Estúdio.
	const float big = f.Height - 28;
	if ((page != PG_STUDIO || fxOn) && bx - f.X > 26 + DotsN() * (big + 8) + 134) {
		bx -= 134;
		Button(L"volta", RectF(bx, by, 122, bh), L"Voltar", 0, Back, L"\uE72B");
	} else if (page != PG_STUDIO || fxOn) {
		bx -= bh + 12;
		RoundIcon(L"volta", RectF(bx, by, bh, bh), L"\uE72B", Back);
	}
	const float end = DotNav(RectF(f.X + 26, f.Y, f.Width, f.Height), bx - 12 - (cfg.use & 1 && !useRow ? 62 : 0) - (useRow || ViewPlats().empty() ? 0 : ViewW(false) + 10), big, false); // o ícone do consumo e quem assiste têm lugar garantido
	if (useRow) return;
	// Quem assiste vem primeiro; o consumo se ajeita no que sobra.
	float ue = bx - 12;
	const float dot = cfg.use & 1 ? 60.f : 0.f;
	if (const float all = ViewW(true); all > 0) {
		const bool full = ue - end - 4 >= all + dot;
		const float vw = full ? all : ViewW(false);
		ViewPill(RectF(ue - vw, by, vw, 50), full);
		ue -= vw + 10;
	}
	UseBar(RectF(f.X, by - 13, f.Width, 76), end + 4, ue);
}
static void MenuUse();
static std::wstring Mbps(float v)
{
	wchar_t q[24];
	if (v < .95f) swprintf(q, 24, L"%.0f kb/s", v * 1000);
	else swprintf(q, 24, v >= 9.95f ? L"%.0f Mb/s" : L"%.1f Mb/s", v);
	std::wstring s = q;
	if (cfg.lang.empty() || (cfg.lang.compare(0, 2, L"en") && cfg.lang.compare(0, 2, L"zh") && cfg.lang.compare(0, 2, L"ja") && cfg.lang.compare(0, 2, L"ko") && cfg.lang.compare(0, 2, L"hi"))) std::replace(s.begin(), s.end(), L'.', L',');
	return s;
}
struct UseCell { const wchar_t *t; std::wstring v; int bit, keep; int bad; };
// O que a pessoa escolheu ver do consumo, já em texto. Vale para o app e para a barrinha na tela.
static std::vector<UseCell> UseCells(bool all = false)
{
	const Use u = UseNow(cfg.useApp);
	const float fps = FpsNow(), lost = LostNow();
	wchar_t mem[24];
	swprintf(mem, 24, u.mem < 10 ? L"%.1f GB" : L"%.0f GB", u.mem);
	if (cfg.lang.empty() || (cfg.lang.compare(0, 2, L"en") && cfg.lang.compare(0, 2, L"zh") && cfg.lang.compare(0, 2, L"ja") && cfg.lang.compare(0, 2, L"ko") && cfg.lang.compare(0, 2, L"hi"))) for (wchar_t *c = mem; *c; c++) if (*c == L'.') *c = L',';
	// Internet: quanto está sendo usado agora. A cor avisa quando a conexão não está dando conta.
	std::wstring nt = L"0 kb/s";
	int nbad = 0;
	if (all || cfg.use & 32) {
		NetWatch();
		float up = 0, down = 0, mb = 0, lo = 0;
		NetUse(up, down);
		const bool live = NetLive(mb, lo);
		nt = Mbps(cfg.useApp ? mb : up + down);
		if (live) nbad = lo >= 5 ? 2 : lo >= .5f || CareQual() < 1 ? 1 : 0;
		if (NetMs() == -2) { nt = Tr(L"Caiu"); nbad = 2; }
	}
	const bool drop = lost >= .5f;
	std::vector<UseCell> c = {
		{L"CPU", std::to_wstring((int)lroundf(u.cpu)) + L"%", 2, 5, u.cpu >= 90 ? 2 : u.cpu >= 75 ? 1 : 0},
		{L"GPU", u.gpu < 0 ? std::wstring(L"—") : std::to_wstring((int)lroundf(u.gpu)) + L"%", 4, 3, u.gpu >= 97 ? 2 : u.gpu >= 90 ? 1 : 0},
		{L"Memória", mem, 8, 1, 0},
		{drop ? L"Perdidos" : L"Quadros", drop ? std::to_wstring(max(1, (int)lroundf(lost))) + L"%" : std::to_wstring((int)lroundf(fps)) + L" fps", 16, 2, lost >= 5 ? 2 : drop ? 1 : 0},
		{L"Internet", nt, 32, 4, nbad}};
	if (!all) c.erase(std::remove_if(c.begin(), c.end(), [](const UseCell &q) { return !(cfg.use & q.bit); }), c.end());
	return c;
}
// Sem lugar para os números, um ícone. A cor avisa se algo está pesado.
static void UseDot(RectF r)
{
	int bad = 0;
	for (auto &c : UseCells()) bad = max(bad, c.bad);
	useHid = true;
	const float q = r.Height / 2;
	Fill(r, q, M().raised);
	if (Glass()) Rim(r, q, .6f);
	Hover(L"consumo", r, q);
	Icon(L"\uE9D9", r, 17, bad == 2 ? M().live : bad ? M().warn : M().text);
	Ring(L"consumo", r, q);
	Add(L"consumo", r, UseOpen);
	useRect = r;
}
// Consumo do PC ao lado do Pausar. Quando falta lugar, o que importa menos vira um ícone no fim.
static void UseBar(RectF f, float x0, float end)
{
	if (!(cfg.use & 1)) return;
	std::vector<UseCell> c = UseCells();
	useHid = false;
	if (useRow) {
		// Em pé, a barra de baixo não tem lugar: o consumo ganha uma linha só dele, de ponta a ponta.
		if (c.empty()) return;
		RectF r(f.X, f.Y, f.Width, f.Height);
		if (float vw = ViewW(true); vw > 0) {
			const bool full = vw <= f.Width * .45f;
			if (!full) vw = ViewW(false);
			ViewPill(RectF(r.X, r.Y, vw, r.Height), full);
			r.X += vw + 8; r.Width -= vw + 8;
		}
		Panel(r);
		Hover(L"consumo", r, 20);
		const float each = r.Width / c.size();
		for (size_t i = 0; i < c.size(); i++) {
			const float x = r.X + i * each, tw = TextW(c[i].t, 13, REG), vw = TextW(c[i].v, 15, SEMI), s = max(10.f, (each - tw - vw - 8) / 2);
			if (i) Fill(RectF(x, r.Y + 12, 1, r.Height - 24), 0, M().border);
			Txt(c[i].t, RectF(x + s, r.Y, tw + 4, r.Height), 13, REG, M().soft);
			Txt(c[i].v, RectF(x + s + tw + 8, r.Y, vw + 6, r.Height), 15, SEMI, c[i].bad == 2 ? M().live : c[i].bad ? M().warn : M().text);
		}
		Ring(L"consumo", r, 20);
		Add(L"consumo", r, UseOpen);
		useRect = r;
		return;
	}
	const float cw = 74;
	const size_t full = c.size();
	int bad = 0;
	auto wide = [&] { return c.size() * cw + 12 + (c.size() < full ? 36 : 0); };
	while (!c.empty() && wide() > end - x0) { bad = max(bad, std::min_element(c.begin(), c.end(), [](const UseCell &a, const UseCell &b) { return a.keep < b.keep; })->bad); c.erase(std::min_element(c.begin(), c.end(), [](const UseCell &a, const UseCell &b) { return a.keep < b.keep; })); }
	useHid = c.size() < full;
	if (c.empty()) { if (full && end - x0 >= 50) UseDot(RectF(end - 50, f.Y + 13, 50, 50)); return; }
	const float w = wide();
	RectF r(end - w, f.Y + 13, w, 50);
	Fill(r, 25, M().block);
	if (Glass()) Rim(r, 25, .6f);
	Hover(L"consumo", r, 25);
	for (size_t i = 0; i < c.size(); i++) {
		const float x = r.X + 6 + i * cw;
		if (i) Fill(RectF(x, r.Y + 14, 1, 22), 0, M().border);
		const float tw = TextW(c[i].t, 11.5f, REG);
		Txt(c[i].t, RectF(x + 3, r.Y + 7, cw - 6, 16), tw > cw - 8 ? 11.5f * (cw - 8) / tw : 11.5f, REG, M().soft, 1);
		Txt(c[i].v, RectF(x + 3, r.Y + 23, cw - 6, 19), 14, SEMI, c[i].bad == 2 ? M().live : c[i].bad ? M().warn : M().text, 1);
	}
	if (useHid) {
		Fill(RectF(r.GetRight() - 42, r.Y + 14, 1, 22), 0, M().border);
		Icon(L"\uE9D9", RectF(r.GetRight() - 40, r.Y, 30, 50), 15, bad == 2 ? M().live : bad ? M().warn : M().soft);
	}
	Ring(L"consumo", r, 25);
	Add(L"consumo", r, UseOpen);
	useRect = r;
}
// A marca, desenhada com os números do SVG original: nítida em qualquer tamanho, sem imagem pronta.
// Verde no escuro e preta no claro. Ao vivo, ela inteira pulsa até o vermelho; com menos animação, fica vermelha parada.
static RectF logoAt;
static float LivePulse()
{
	if (!liveSince) return 0;
	if (cfg.calm || !motion) return 1;
	return .5f - .5f * cosf((float)(GetTickCount64() % 1800) / 1800.f * 6.2831853f);
}
static float DrawMark(float x, float y, float h, DWORD c)
{
	const float L = 64.377f, T = 93.858f, W = 337.579f, H = 317.168f, k = h / H; // a caixa do desenho dentro do SVG
	static const PointF P[] = {{229.498f, 164.169f}, {354.962f, 127.151f}, {296.263f, 208.517f}, {363.127f, 261.141f}, {109, 371.362f}};
	auto at = [&](PointF p) { return PointF(x + (p.X - L) * k, y + (p.Y - T) * k); };
	PointF q[5];
	for (int i = 0; i < 5; i++) q[i] = at(P[i]);
	Pen pen(Color(c), 37.2664f * k);
	pen.SetLineJoin(LineJoinMiter);
	G->DrawPolygon(&pen, q, 5);
	const float r = 18.012f * k;
	const PointF o = at(PointF(372.352f, 193.577f));
	SolidBrush b((Color(c)));
	G->FillEllipse(&b, o.X - r, o.Y - r, 2 * r, 2 * r);
	return W * k;
}
// O nome e a logo ficam na linha de cima, direto no fundo da janela: a cor vem dele, e não da cor pintada na barra.
static int brandOn = -1; // o visual novo mede a cor que está mesmo atrás do nome: 1 escura, 0 clara, -1 não mediu
static bool BrandDark()
{
	if (brandOn >= 0) return brandOn != 0;
	const Skin *was = skin;
	skin = nullptr;
	const bool d = Glass() ? AppDark() : Lumi(M().base) < .18f;
	skin = was;
	return d;
}
static DWORD BrandInk() { return BrandDark() ? 0xFFF4F6F5 : 0xFF000000; }
static float DrawLogo(float x, float y, float h)
{
	const float live = Anim(L"marca~vivo", liveSince ? 1.f : 0.f, 400);
	return DrawMark(x, y, h, Mix(BrandDark() ? 0xFFC0FF2C : 0xFF000000, 0xFFFF2C30, live * LivePulse()));
}
// O nome em neon: cada letra é um tubo só, o mesmo desenho do letreiro do site. As medidas são as do desenho.
static const wchar_t *TUBO[] = {
	L"M25.1 74.8L25.1 21.6L71.8 21.6C88 21.6 100.8 32.3 100.8 48.1C100.8 63.2 88.4 74.8 72.2 74.8L25.1 74.8L25.1 135.5L75.2 135.5C92.1 135.5 104.9 123 104.9 105.7C104.9 88.4 91.7 74.8 74.8 74.8",
	L"M146.8 93.2L218.3 93.2C218.3 70.3 204.7 54.5 183.7 54.5C162.6 54.5 146.8 72.6 146.8 96.4C146.8 121.4 162.6 138.9 184.2 138.9C196.7 138.9 206.5 133.6 212.8 125.1",
	L"M264.6 136.9L264.6 9",
	L"M310.8 93.2L382.2 93.2C382.2 70.3 368.7 54.5 347.6 54.5C326.6 54.5 310.8 72.6 310.8 96.4C310.8 121.4 326.6 138.9 348.2 138.9C360.6 138.9 370.5 133.6 376.7 125.1",
	L"M428.5 136.9L428.5 56M428.5 90.8C428.5 69.9 442.2 54.5 461.4 54.5C464.4 54.5 465.9 54.7 467.4 55.1",
	L"M572.9 96.4C572.9 73.2 555.9 54.4 535 54.4C514 54.4 497 73.2 497 96.4C497 119.7 514 138.5 535 138.5C555.9 138.5 572.9 119.7 572.9 96.4",
	L"M737.2 40.5C731.7 27.4 719.9 19 703.5 19C683.9 19 669.3 30.1 669.3 45.5C669.3 62 682.1 68.1 699 73.5L708.8 76.7C728.3 82.7 741.8 91 741.8 108.5C741.8 126 726.8 138.2 705.2 138.2C687.2 138.2 673.3 128.9 666.7 113.1",
	L"M791.8 29L791.8 114.7C791.8 128.6 799.6 136.9 813.1 136.9C815 136.9 816.9 136.5 818.4 136.1M773.2 56.7L816.9 56.7",
	L"M860.9 136.9L860.9 56M860.9 90.8C860.9 69.9 874.6 54.5 893.8 54.5C896.8 54.5 898.3 54.7 899.8 55.1",
	L"M929.3 93.2L1000.7 93.2C1000.7 70.3 987.2 54.5 966.1 54.5C945.1 54.5 929.3 72.6 929.3 96.4C929.3 121.4 945.1 138.9 966.7 138.9C979.2 138.9 989 133.6 995.2 125.1",
	L"M1047.5 67.9C1053.1 59.1 1063.1 53.2 1075.5 53.2C1095.3 53.2 1108.3 64.7 1108.3 82.9L1108.3 136.9M1108.3 96.6C1098.3 95.5 1084.4 94.4 1071.6 94.4C1053.6 94.4 1042.8 103.4 1042.8 117.3C1042.8 130.5 1052.8 139.9 1068.8 139.9C1091.2 139.9 1108.3 125.2 1108.3 105.5",
	L"M1159.1 136.9L1159.1 56M1159.1 89.1C1159.1 68.4 1172.4 54.3 1190.8 54.3C1207.3 54.3 1217.2 64.7 1217.2 82L1217.2 136.9M1217.2 88.9C1217.2 68.4 1230.3 54.3 1249.4 54.3C1265.6 54.3 1275.3 64.7 1275.3 82L1275.3 136.9",
};
static const float TUBO_X = 16.4f, TUBO_W = 1267.6f, TUBO_Y = 9, TUBO_H = 130, TUBO_R = 17;
static float NeonW(float h) { return TUBO_W * h / TUBO_H; }
// h: a altura da letra maiúscula. lit(i): de 0 a 1, o quanto a letra i está acesa a mais.
static float NeonName(float x, float y, float h, DWORD c, std::function<float(int)> lit = nullptr)
{
	static GraphicsPath *P[12];
	const float k = h / TUBO_H;
	const bool dark = DarkMode();
	const GraphicsState s = G->Save();
	G->SetSmoothingMode(SmoothingModeAntiAlias);
	G->SetPixelOffsetMode(PixelOffsetModeHalf);
	G->TranslateTransform(x - TUBO_X * k, y - TUBO_Y * k);
	G->ScaleTransform(k, k);
	auto pen = [](DWORD c, float w, GraphicsPath *p) {
		Pen q(Color(c), w);
		q.SetStartCap(LineCapRound);
		q.SetEndCap(LineCapRound);
		q.SetLineJoin(LineJoinRound);
		G->DrawPath(&q, p);
	};
	for (int i = 0; i < 12; i++) {
		if (!P[i]) { P[i] = new GraphicsPath; SvgPath(*P[i], TUBO[i]); }
		const float v = lit ? lit(i) : 0;
		// A luz em volta do tubo: várias voltas finas, cada vez mais largas e mais fracas.
		if (dark) for (int n = 4; n; n--) pen(Fade(c, (.05f + .05f * v) * (n < 3 ? 1.6f : 1)), TUBO_R + n * 15.f, P[i]);
		pen(c, TUBO_R, P[i]);
		// O miolo é quase branco, como o gás aceso.
		if (dark) pen(Fade(Mix(c, 0xFFFFFFFF, .72f + .28f * v), .85f), TUBO_R * .42f, P[i]);
	}
	G->Restore(s);
	return NeonW(h);
}
// O nome do app, na letra da marca. Devolve a largura.
static float BrandName(float x, float y, float h, float size, DWORD c)
{
	const int was = faceNow;
	const bool raw = rawText;
	faceNow = FACE_MARCA;
	rawText = true;
	const float w = TextW(L"Belero Stream", size, SEMI);
	Txt(L"Belero Stream", RectF(x, y, w + 6, h), size, SEMI, c);
	faceNow = was;
	rawText = raw;
	return w;
}
// Uma onda passa pelo nome: cada letra dá um pulinho e acende na cor do tema. Ao abrir, com o mouse em cima e de vez em quando.
static double brandAt = -1e9;
static RectF brandR;
static const float BRAND_MS = 1500, BRAND_GAP = 12000;
static bool BrandMoves() { return Now() - brandAt < BRAND_MS; }
static float BrandWave(float x, float y, float h, float size, DWORD c)
{
	const std::wstring s = L"Belero Stream";
	const float age = (float)(Now() - brandAt);
	if (age >= BRAND_MS || cfg.calm || !motion) return BrandName(x, y, h, size, c);
	const int was = faceNow;
	const bool raw = rawText;
	faceNow = FACE_MARCA;
	rawText = true;
	const float w = TextW(s, size, SEMI);
	const DWORD lit = DarkMode() ? A().bg | 0xFF000000 : Mix(A().bg | 0xFF000000, 0xFF000000, .45f); // no claro, a cor cheia some no branco
	auto wide = [&](const std::wstring &q) { RectF o; G->MeasureString(q.c_str(), (int)q.size(), F(size, SEMI), PointF(0, 0), StringFormat::GenericTypographic(), &o); return o.Width; }; // sem arredondar: a letra não treme
	for (size_t i = 0; i < s.size(); i++) {
		const float t = (age - i * 70) / 560, k = t <= 0 || t >= 1 ? 0 : sinf(t * 3.1415926f);
		if (s[i] == L' ') continue;
		const float at = i ? wide(s.substr(0, i + 1)) - wide(s.substr(i, 1)) : 0;
		Txt(s.substr(i, 1), RectF(x + at, y - 5 * k * k, size * 1.4f, h), size, SEMI, Mix(c, lit, k));
	}
	faceNow = was;
	rawText = raw;
	return w;
}
// Na barra de cima: o letreiro aceso. Ao abrir, com o mouse em cima e de vez em quando, uma onda de luz passa por ele.
static float BrandNeon(float x, float y, float h)
{
	const DWORD c = DarkMode() ? Mix(0xFFC0FF2C, 0xFFFF2C30, Anim(L"marca~vivo", liveSince ? 1.f : 0.f, 400) * LivePulse()) : 0xFF000000;
	const float age = (float)(Now() - brandAt);
	if (age >= BRAND_MS || cfg.calm || !motion) return NeonName(x, y, h, c);
	return NeonName(x, y, h, c, [age](int i) { const float t = (age - i * 70) / 560; return t <= 0 || t >= 1 ? 0.f : sinf(t * 3.1415926f); });
}
static void BrandTick()
{
	if (cfg.calm || !motion || brandR.Width < 1 || IsIconic(wnd)) return;
	static bool over;
	POINT p{};
	GetCursorPos(&p);
	const bool mine = !testing && WindowFromPoint(p) == wnd;
	ScreenToClient(wnd, &p);
	const bool in = mine && brandR.Contains(p.x / K, p.y / K);
	const bool go = in && !over;
	over = in;
#ifdef FYW_MEDIR
	const bool may = !testing || _wgetenv(L"FYW_NOME");
#else
	const bool may = true;
#endif
	if (may && !BrandMoves() && (go || Now() - brandAt > BRAND_GAP)) { brandAt = Now(); SetTimer(wnd, 6, 16, nullptr); }
}
// Na linha de cima: a marca, o estúdio aberto e como está a live.
static float NavTop()
{
	float x = Gap() + 8, lh = 30;
	logoAt = RectF(x, 18, lh * 1.1f, lh);
	x += DrawLogo(x, 18, lh) + 11;
	const float bw = BrandWave(x, 14, 36, 22, BrandInk());
	brandR = RectF(x - 2, 6, bw + 8, 48);
	Add(L"marca", RectF(logoAt.X - 4, 10, brandR.GetRight() - logoAt.X + 4, 46), [] { Web(lang ? L"en/" : L""); });
	x += bw + 18;
	const std::wstring n = StudioName(), t = n.empty() ? Tr(L"Meus estúdios") : n;
	rawText = true;
	const float tw = min(CW < 1300 ? 130.f : 190.f, TextW(t, 15, SEMI)), H = 46;
	RectF b(x, 10, tw + 60, H);
	Frost(b, H / 2);
	Fill(b, H / 2, M().raised);
	Hover(L"estabre", b, H / 2);
	Txt(t, RectF(b.X + 20, b.Y, tw + 5, H), 15, SEMI, M().text);
	rawText = false;
	Icon(L"\uE70D", RectF(b.GetRight() - 33, b.Y, 16, H), 11, M().soft);
	Ring(L"estabre", b, H / 2);
	Add(L"estabre", b, MenuStudios);
	return b.GetRight() + 20;
}
static void Avatar(RectF r);
static void HomeHead(RectF r);
// À direita, o que vale para o app inteiro. Cada botão mostra o nome; faltando lugar, os nomes somem um a um e fica o desenho.
static void MenuTidy();
static void HelpGo();
static void LeanFlip();
static void OneToggle();
// Ligado, o botão fica aceso; outro clique desliga.
static void OneClick() { if (cfg.one) OneToggle(); else OneStart(); }
// Menos ou mais botões, do mesmo jeito do claro e escuro. Em janela estreita vira um botão só.
static void LeanSwitch(float right, float y, float w)
{
	const RectF t(right - w, y, w, 46);
	const float v = Anim(L"leve~s", cfg.lean ? 0.f : 1.f, 320);
	Frost(t, 23);
	Fill(t, 23, M().raised);
	Hover(L"leve", t, 23);
	if (w > 46) {
		Icon(L"\uE712", RectF(t.X + 4, t.Y + 4, 38, 38), 18, M().soft);
		Icon(L"\uE75F", RectF(t.GetRight() - 42, t.Y + 4, 38, 38), 18, M().soft);
	}
	const RectF k(t.X + 4 + (w - 46) * v, t.Y + 4, 38, 38);
	Fill(k, 19, SelBg());
	Icon(cfg.lean ? L"\uE712" : L"\uE75F", k, 18, SelFg());
	Ring(L"leve", t, 23);
	Add(L"leve", t, LeanFlip);
}
static float TopTools(float left)
{
	const float y = 10, H = 46, gap = 8;
	struct T { const wchar_t *id, *icon, *t; void (*f)(); bool on, hot; };
	std::vector<T> v;
	if (verSt) v.push_back({L"novav", L"\uE896", L"Atualizar", [] { Go(PG_CONF); confTab = 0; confOff = 0; Redraw(); }, true, true});
	v.push_back({L"ummon", L"\uE7F4", L"Um monitor", OneClick, true, cfg.one});
	v.push_back({L"naolive", cfg.hideApp ? L"\uED1A" : L"\uE7B3", cfg.hideApp ? L"Belero escondido na live" : L"Esconder o Belero na live", [] { if (HideApp(!cfg.hideApp)) Say(cfg.hideApp ? L"O Belero Stream não aparece na live." : L"O Belero Stream aparece na live."); }, true, cfg.hideApp});
	if (cfg.lean) {
		if (!undo.empty()) v.push_back({L"desfaz", L"\uE7A7", L"Desfazer", [] { UndoGo(true); }, true});
		v.push_back({L"arruma", L"\uE8A9", L"Organizar", MenuTidy, true});
	} else {
	if (page == PG_STUDIO && !fxOn) v.push_back({L"painelmais", L"\uE710", L"Painel", MenuAddPan, true});
	if (page == PG_STUDIO && !fxOn) v.push_back({L"livre", L"\uE759", L"Modo livre", [] { FreeSet(!cfg.free[FreeK()]); }, true, cfg.free[FreeK()]});
	v.push_back({L"desfaz", L"\uE7A7", L"Desfazer", [] { UndoGo(true); }, !undo.empty()});
	const bool fold = (cfg.fold & 7) == 7;
	v.push_back({L"cheiaapp", appFull ? L"\uE92C" : L"\uE9A6", appFull ? L"Sair da tela cheia" : L"Tela cheia", [] { AppFull(!appFull); }, true});
	// Fora da tela inicial não há painéis para recolher.
	if (freeOn) v.push_back({L"livretr", cfg.freeLock ? L"\uE72E" : L"\uE785", cfg.freeLock ? L"Destrancar" : L"Trancar", [] { cfg.freeLock = !cfg.freeLock; SaveCfg(); Redraw(); }, true, cfg.freeLock});
	else if (page == PG_STUDIO && !fxOn) v.push_back({L"dobrat", fold ? L"\uE740" : L"\uE73F", fold ? L"Expandir" : L"Recolher", FoldAll, true});
	}
	if (CafeCol() < 0) v.push_back({L"cafe", L"\uE0FF", L"Me pague um café", Coffee, true});
	const float face = cfg.faceBar ? 0.f : H + gap, ask = H + gap, leanW = CW < 1300 ? H : THEMEW, right = CW - 150 - face - ask - THEMEW - gap - leanW - gap;
	// Janela estreita: o que não cabe vai para o menu Organizar.
	if (!cfg.lean && v.size() * (H + gap) > right - left - 60) {
		v.erase(std::remove_if(v.begin(), v.end(), [](const T &q) { return wcscmp(q.id, L"ummon") && wcscmp(q.id, L"naolive") && wcscmp(q.id, L"novav") && wcscmp(q.id, L"cafe") && (wcscmp(q.id, L"desfaz") || !q.on); }), v.end());
		v.push_back({L"arruma", L"\uE8A9", L"Organizar", MenuTidy, true});
	}
	const float room = right - left - (CW < 1500 ? 210.f : 330.f); // o começo é do estado da live
	const int n = (int)v.size();
	std::vector<float> w(n);
	float all = 0;
	// Recolher e Expandir ocupam o mesmo lugar, para nada andar embaixo do mouse.
	auto wide = [&](const T &q) { return !wcscmp(q.id, L"naolive") ? max(TextW(L"Belero escondido na live", 15, SEMI), TextW(L"Esconder o Belero na live", 15, SEMI)) : wcscmp(q.id, L"dobrat") ? TextW(q.t, 15, SEMI) : max(TextW(L"Recolher", 15, SEMI), TextW(L"Expandir", 15, SEMI)); };
	for (int i = 0; i < n; i++) all += (w[i] = wide(v[i]) + 60) + gap;
	for (int i = n; i-- && all > room;) { all -= w[i] - H; w[i] = H; }
	ThemeSwitch(CW - 150 - face - ask, y);
	LeanSwitch(CW - 150 - face - ask - THEMEW - gap, y, leanW);
	{
		// Ajuda: o passeio pelo app e o glossário com busca.
		const RectF b(CW - 150 - face - H, y, H, H);
		Shrink z(L"ajuda", b);
		const bool here = page == PG_CONF && confTab == 19 && !fxOn;
		Frost(b, H / 2);
		Fill(b, H / 2, here ? SelBg() : M().raised);
		if (!here) Hover(L"ajuda", b, H / 2);
		Icon(L"\uE897", b, 18, here ? SelFg() : M().text);
		Ring(L"ajuda", b, H / 2);
		Add(L"ajuda", b, HelpGo);
	}
	if (face > 0) {
		// A foto de quem usa, no canto. Na página do perfil, a cor do tema aparece em volta.
		RectF b(CW - 150 - H, y, H, H);
		Shrink z(L"menueu", b);
		const bool here = page == PG_CONF && confTab == 14 && !fxOn;
		Frost(b, H / 2);
		Fill(b, H / 2, here ? SelBg() : M().raised);
		DotFace(b);
		if (!here) Hover(L"menueu", b, H / 2);
		Ring(L"menueu", b, H / 2);
		Add(L"menueu", b, [] { DotGo(-3); });
	}
	float x = right - all + gap;
	const float x0 = x;
	for (int i = 0; i < n; i++) {
		const T &q = v[i];
		RectF b(x, y, w[i], H);
		x += w[i] + gap;
		const bool full = w[i] > H;
		const DWORD c = q.hot ? SelFg() : q.on ? M().text : M().faint;
		Shrink z(q.id, b);
		Frost(b, H / 2);
		Fill(b, H / 2, q.hot ? SelBg() : M().raised);
		if (!wcscmp(q.id, L"cafe")) Fill(b, H / 2, (CafeTone() & 0xFFFFFF) | (DarkMode() ? 0x2E000000 : 0x52000000));
		if (!wcscmp(q.id, L"ummon") && !q.hot) Stroke(b, H / 2, A().bg, 1.6f); // o do monitor se destaca dos outros
		if (q.on) Hover(q.id, b, H / 2);
		Icon(q.icon, full ? RectF(b.X + 16, b.Y, 20, H) : b, full ? 16.f : 18.f, c);
		if (full) Txt(q.t, RectF(b.X + 43, b.Y, b.Width - 46, H), 15, SEMI, c);
		Ring(q.id, b, H / 2);
		Add(q.id, b, q.f);
	}
	return x0;
}
static HWND tipW;
static int NvTipSide(const std::wstring &at, RectF &bar); // -1: não é da barra; 0 esquerda, 1 direita, 2 em cima, 3 embaixo
static bool tipOn;
// A dica é uma janelinha por cima de tudo: a prévia e os campos também são janelas e tapavam o desenho.
// Ela aparece embaixo do botão; sem espaço no app ou no monitor, sobe.
static void TipDraw(const std::wstring &t, RectF at, float v, int side = -1)
{
	static Dib d;
	static std::wstring seen;
	tipSaid = Tr(t);
	const float one = TextW(t, 13, SEMI);
	const bool many = one > 300;
	const float w = many ? 296 : one + 24, H = many ? TextH(t, 270, 13, SEMI) + 18 : 28;
	POINT o{};
	ClientToScreen(wnd, &o);
	RECT lim{o.x + Px(6), o.y + Px(4), o.x + Px(CW - 6), o.y + Px(CH - 6)};
	RECT q{o.x + Px(at.X), o.y + Px(at.Y), o.x + Px(at.GetRight()), o.y + Px(at.GetBottom())};
	if (HMONITOR m = MonitorFromRect(&q, MONITOR_DEFAULTTONULL)) {
		MONITORINFO mi{sizeof mi};
		GetMonitorInfoW(m, &mi);
		const RECT &k = appFull ? mi.rcMonitor : mi.rcWork;
		lim = {max(lim.left, k.left + Px(4)), max(lim.top, k.top + Px(4)), min(lim.right, k.right - Px(4)), min(lim.bottom, k.bottom - Px(4))};
	}
	const int pw = Px(w), ph = Px(H);
	int x = max((int)lim.left, min((int)lim.right - pw, (int)(q.left + q.right - pw) / 2)), y = q.bottom + Px(6);
	if (y + ph > lim.bottom) y = q.top - Px(6) - ph;
	if (side >= 0) { // saindo de trás da barra, no lado de dentro da janela
		const int gap = Px(10 - 8 * (1 - min(1.f, v)));
		if (side < 2) { x = side ? q.left - gap - pw : q.right + gap; y = max((int)lim.top, min((int)lim.bottom - ph, (int)(q.top + q.bottom - ph) / 2)); }
		else y = side == 2 ? q.bottom + gap : q.top - gap - ph;
	}
	const std::wstring key = t + L"/" + std::to_wstring(x) + L"/" + std::to_wstring(y) + L"/" + std::to_wstring((int)(v * 100)) + (DarkMode() ? L"e" : L"c");
	if (tipOn && key == seen) return;
	seen = key;
	d.size(pw, ph);
	memset(d.bits, 0, (size_t)pw * ph * 4);
	Graphics *was = G;
	const RectF dw = dirty;
	dirty = RectF(0, 0, 1e6f, 1e6f);
	{
		Bitmap b(pw, ph, pw * 4, PixelFormat32bppPARGB, (BYTE *)d.bits);
		Graphics g(&b);
		g.ScaleTransform(K, K);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.SetTextRenderingHint(TextRenderingHintAntiAlias);
		G = &g;
		RectF r(0, 0, w, H);
		Fill(r, 9, DarkMode() ? 0xFFF4F4F5 : 0xFF17181C);
		if (many) Txt(t, RectF(12, 9, 274, H), 13, SEMI, DarkMode() ? 0xFF111216 : 0xFFFFFFFF, 0, true);
		else Txt(t, r, 13, SEMI, DarkMode() ? 0xFF111216 : 0xFFFFFFFF, 1);
	}
	G = was;
	dirty = dw;
	GdiFlush();
	POINT p{x, y}, z{};
	SIZE sz{pw, ph};
	BLENDFUNCTION bf{AC_SRC_OVER, 0, (BYTE)(255 * min(1.f, v)), AC_SRC_ALPHA};
	UpdateLayeredWindow(tipW, nullptr, &p, &sz, d.dc, &z, 0, &bf, ULW_ALPHA);
	if (!tipOn) { Veil(tipW); HideSet(tipW, cfg.hideApp); SetWindowPos(tipW, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); }
	tipOn = true;
}
static void TipNow();
static bool tipKept;
static void Tip()
{
	tipKept = false;
	TipNow();
	if (!tipKept && tipOn) { tipOn = false; ShowWindow(tipW, SW_HIDE); }
}
// O erro em letra grande, em cima da barra, por alguns segundos. É uma janelinha para ficar na frente da prévia.
static HWND noteW, noteF; // dentro do app e por cima de tudo
static void NoteDraw()
{
	// O aviso importante vai para onde a pessoa está olhando: com o app escondido ou outro programa na frente, por cima dele.
	bool over = false;
	HWND ahead = noteTop && !noteT.empty() ? GetForegroundWindow() : nullptr;
	if (noteTop && !noteT.empty()) {
		DWORD pid = 0;
		if (ahead) GetWindowThreadProcessId(ahead, &pid);
		over = Away() || pid != GetCurrentProcessId();
	}
	const HWND noteAtW = over ? noteF : noteW, rest = over ? noteW : noteF;
	static Dib d;
	static bool up;
	static std::wstring seen;
	const double t = (GetTickCount64() - noteAt) / 1000., life = noteOk ? 3.5 : max(7., 4 + noteT.size() * .06);
	static HWND at;
	if (up && at != noteAtW) { up = false; ShowWindow(rest, SW_HIDE); seen.clear(); }
	at = noteAtW;
	if (noteT.empty() || t > life || (!over && Away())) {
		if (up) { up = false; ShowWindow(noteAtW, SW_HIDE); }
		if (t > life) noteT.clear();
		return;
	}
	const float v = cfg.calm || !motion ? 1.f : (float)min(1., min(t / .18, (life - t) / .3));
	// Fora do desenho da tela não há onde medir o texto: usa um papel de 1 ponto.
	Graphics *was = G;
	Bitmap mb(1, 1, PixelFormat32bppPARGB);
	Graphics mg(&mb);
	mg.SetTextRenderingHint(TextRenderingHintAntiAlias);
	G = &mg;
	const float full = over ? 620.f : min(620.f, CW - 48.f), in = 62, one = TextW(noteT, 17, SEMI);
	const float w = min(full, one + in + 28), tw = w - in - 24;
	const bool many = one > tw;
	const float th = many ? TextH(noteT, tw, 17, SEMI) : 24, H = max(60.f, th + 32);
	G = was;
	const float base = !NavAt() && navR.Width > 1 ? navR.Y : (float)CH;
	POINT o{};
	ClientToScreen(wnd, &o);
	const int pw = Px(w), ph = Px(H);
	int x = o.x + Px((CW - w) / 2), y = o.y + Px(base - 18 - H);
	if (over) {
		MONITORINFO mi{sizeof mi};
		GetMonitorInfoW(MonitorFromWindow(ahead ? ahead : wnd, MONITOR_DEFAULTTOPRIMARY), &mi);
		x = (mi.rcMonitor.left + mi.rcMonitor.right - pw) / 2;
		y = mi.rcMonitor.top + Px(28);
	}
	const std::wstring key = noteT + L"/" + std::to_wstring(x) + L"/" + std::to_wstring(y) + L"/" + std::to_wstring(pw) + L"/" + std::to_wstring((int)(v * 100)) + (DarkMode() ? L"e" : L"c") + (noteOk ? L"+" : L"");
	if (up && key == seen) return;
	seen = key;
	d.size(pw, ph);
	memset(d.bits, 0, (size_t)pw * ph * 4);
	const RectF dw = dirty;
	dirty = RectF(0, 0, 1e6f, 1e6f);
	{
		Bitmap b(pw, ph, pw * 4, PixelFormat32bppPARGB, (BYTE *)d.bits);
		Graphics g(&b);
		g.ScaleTransform(K, K);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.SetTextRenderingHint(TextRenderingHintAntiAlias);
		G = &g;
		const DWORD ink = DarkMode() ? 0xFFFFFFFF : 0xFF17181C;
		RectF r(1, 1, w - 2, H - 2);
		Fill(r, 22, noteOk ? DarkMode() ? 0xFF16181D : 0xFFFFFFFF : DarkMode() ? 0xFF2A1517 : 0xFFFFF1F0);
		Stroke(r, 22, noteOk ? A().bg : M().live, 2);
		const RectF c(16, H / 2 - 15, 30, 30);
		Fill(c, 15, noteOk ? A().bg : M().live);
		if (noteOk) Icon(L"\uE73E", c, 15, A().fg);
		else Txt(L"!", c, 18, SEMI, 0xFFFFFFFF, 1);
		Txt(noteT, RectF(in, (H - th) / 2 - (many ? 1 : 0), tw + 8, th + 4), 17, SEMI, ink, 0, many);
	}
	G = was;
	dirty = dw;
	GdiFlush();
	POINT p{x, y}, z{};
	SIZE sz{pw, ph};
	BLENDFUNCTION bf{AC_SRC_OVER, 0, (BYTE)(255 * max(0.f, v)), AC_SRC_ALPHA};
	UpdateLayeredWindow(noteAtW, nullptr, &p, &sz, d.dc, &z, 0, &bf, ULW_ALPHA);
#ifdef FYW_MEDIR
	if (v >= 1) { // foto do aviso para os testes
		Bitmap b(pw, ph, pw * 4, PixelFormat32bppPARGB, (BYTE *)d.bits);
		const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
		b.Save((dataDir + L"\\aviso.png").c_str(), &png);
	}
#endif
	if (!up) { Veil(noteAtW); HideSet(noteAtW, over || cfg.hideApp); SetWindowPos(noteAtW, over ? HWND_TOPMOST : HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); }
	up = true;
}
static const wchar_t *MyTip(const std::wstring &id);
// Nome do botão que só tem desenho.
static std::wstring DeckName(const DeckKey &k);
static void TipNow()
{
	static std::wstring whole;
	static double since;
	if (hoverId != whole) { whole = hoverId; since = Now(); }
	const std::wstring at = Bare(whole);
	RectF barR;
	const int side = NvTipSide(at, barR);
	const double wait = side >= 0 ? .02 : !at.compare(0, 2, L"aj") ? .05 : .25; // na barra o nome é a legenda: vem na hora
	std::wstring t;
	if (at == L"dotmais" || at == L"ferram") t = L"Mais";
	else if (at == L"painelmais") t = L"Adicionar painel";
	else if (at == L"livre") t = L"Modo livre: arraste qualquer bloco e puxe pelas beiradas.";
	else if (at == L"livretr") t = cfg.freeLock ? L"Destrancar" : L"Trancar no lugar";
	else if (at == L"marca") t = L"Abrir o site do Belero Stream";
	else if (at == L"nvdev") t = L"x.com/eudragaorj";
	else if (at == L"desfaz") t = L"Desfazer (Ctrl+Z)";
	else if (at == L"dobrat") t = (cfg.fold & 7) == 7 ? L"Abrir os painéis" : L"Recolher os painéis";
	else if (at == L"cantop" && dragId.empty()) t = L"Puxe para mudar o tamanho da prévia. Botão direito volta ao automático.";
	else if (at == L"cafe") t = L"O Belero Stream é grátis. Se quiser ajudar, pague um café.";
	else if (at == L"novav") t = L"Tem versão nova. Clique para ver.";
	else if (at == L"naolive") t = cfg.hideApp ? L"Quem assiste não vê esta janela. Clique para mostrar." : L"Quem assiste vê esta janela quando a tela dela está na live. Clique para esconder.";
	else if (at == L"ajuda") t = L"Ajuda";
	else if (at == L"claro") t = AppDark() ? L"Escuro" : L"Claro";
	else if (at == L"leve") t = cfg.lean ? L"Menos botões. Clique para ver todos." : L"Todos os botões. Clique para deixar só os principais.";
	else if (at == L"ummon") t = cfg.one ? L"Um monitor está ligado: ao minimizar, fica a barrinha. Clique para desligar." : L"O app vira uma barrinha, para jogar e cuidar da live na mesma tela.";
	else if (!at.compare(0, 2, L"mt") && MyTip(at)) t = MyTip(at);
	else if (at == L"enqua") t = L"Enquadrar";
	else if (at == L"doislados") t = L"Modo estúdio: monte a próxima cena sem mudar o que está no ar.";
	else if (!at.compare(0, 4, L"gdes")) t = L"Desagrupar";
	else if (at == L"pegadeck") t = L"Puxe para o Deck flutuar de novo.";
	else if (at.size() > 3 && !at.compare(0, 3, L"dkb") && _wtoi(at.c_str() + 3) < (int)cfg.deck.size()) t = DeckName(cfg.deck[_wtoi(at.c_str() + 3)]);
	else if (at == L"pegabarra") t = L"Arraste para mudar a barra de lugar.";
	else if (navSlim && at == L"live") t = AnyLive() ? liveTest ? L"Encerrar teste" : L"Encerrar live" : liveTest ? L"Testar a live" : L"Entrar ao vivo";
	else if (navSlim && at == L"clipja") t = L"Clipar";
	else if (navSlim && at == L"grav") t = OutState(O_REC) ? L"Parar" : L"Gravar";
	else if (navSlim && at == L"pausa") t = paused ? L"Voltei" : L"Pausar";
	else if (at == L"barpega") t = L"Arraste para mudar a barra de canto. Arraste um botão para mudar a ordem.";
	else if (at.size() > 2 && !at.compare(0, 2, L"aj") && iswdigit(at[2])) t = AJUDA[_wtoi(at.c_str() + 2)].say;
	else if (at == L"cenavolta") t = L"Cenas ocultas. Clique para trazer de volta.";
	else if (at == L"olhotudo") t = L"Esconde ou mostra tudo desta cena. As outras não mudam.";
	else if (at == L"sadd") t = L"Coloca mais um som na live: música, outro microfone, instrumento ou programa.";
	else if (at == L"svolta") t = L"Sons escondidos. Clique para trazer de volta.";
	else if (at == L"platk") t = cfg.platWide ? L"Compacta" : L"Larga";
	else if (at == L"pmaisr") t = L"Adicionar plataforma";
	else if (at == L"duck" && duckIcon) t = L"Abaixar quando falo";
	else if (at == L"somg") t = cfg.soundUp ? L"Horizontal" : L"Vertical";
	else if (at == L"titvai") t = titOf > 1 ? L"Copiar o título e abrir o site" : L"Mandar o título para a live";
	else if (at == L"jogovai") t = titOf > 1 ? L"Copiar o jogo e abrir o site" : L"Procurar o jogo na Twitch";
	else if (at == L"titp0") t = L"Vale para todas as plataformas";
	else if (!at.compare(0, 4, L"titp")) t = PLAT[_wtoi(at.c_str() + 4) - 1];
	else if (at == L"pasta") t = L"Abrir a pasta";
	else if (at == L"trancac") t = L"Trancar a cena";
	else if (at == L"ftranca") t = L"Trancar no lugar";
	else if (at == L"pvolta" || at == L"fxv" || at == L"volta" || at == L"voltop") t = L"Voltar";
	else if (at == L"fechapag") t = L"Fechar";
	else if (at == L"chatsim") t = chatSim ? L"Parar a simulação" : L"Simular o chat";
	else if (at == L"chatops") t = L"Opções do chat";
	else if (at == L"chatatr") t = L"Atraso da live";
	else if (at == L"chatvai") t = L"Enviar";
	else if (at == L"fmais" || !at.compare(0, 6, L"pvmais")) t = L"Aumentar";
	else if (at == L"fmenos" || !at.compare(0, 7, L"pvmenos")) t = L"Diminuir";
	else if (at.size() == 6 && !at.compare(0, 5, L"dobra") && iswdigit(at[5])) t = L"Mostrar ou esconder";
	else if (at.size() > 6 && !at.compare(0, 6, L"dobrai")) t = L"Abrir";
	else if (at == L"empe") t = L"Versão vertical";
	else if (at == L"consumo") t = L"Consumo do PC";
	else if (at == L"gente") t = L"Pessoas na live";
	else if (at.size() > 4 && !at.compare(0, 3, L"mon") && iswdigit(at[3]) && at.back() == L'n') t = L"Mudar nome";
	else if (at.size() > 3 && !at.compare(0, 3, L"ord") && (iswdigit(at[3]) || at[3] == L'-')) t = L"Arraste para mudar a ordem. Em cima fica na frente.";
	else if (at == L"cheiaapp") t = appFull ? L"Sair da tela cheia (F11)" : L"Tela cheia (F11)";
	else if (at == L"menutec") t = L"Atalhos";
	else if (at == L"pvlupa") t = L"Zoom da prévia";
	else if (at == L"trocab") t = L"Transições";
	else if (at == L"menueu") t = L"Perfil";
	else if (at == L"menuum") t = L"Um monitor";
	else if (at == L"menu0" && fxOn) t = L"Voltar";
	else if (DotOf(at) >= 0) t = DotName(DotOf(at));
	else if (at[0] == L'g' && !GuestTip(at).empty()) t = GuestTip(at);
	else if (at == L"dkmais") t = L"Adicionar botão";
	// Os botões de cada som.
	if (t.empty() && at.size() > 2) for (int e : Snds()) if (!at.compare(0, at.size() - 1, SndId(e))) {
		const wchar_t c = at.back();
		if (c == L'm') t = *SndOn(e) ? L"Deixar mudo" : L"Ligar o som";
		else if (c == L'h') t = L"Esconder do painel. O som continua na live.";
		else if (c == L'n') t = L"Clique no nome para ver filtros, efeitos e outros ajustes.";
	}
	if (t.empty()) if (const wchar_t *q = NvTip(at)) t = q;
	if (t.empty()) return;
	Hit *h = nullptr;
	for (auto &q : hits) if (q.id == whole) h = &q;
	if (!h) return;
	float v = Anim(L"dica~" + at, Now() - since > wait ? 1.f : 0.f, 140);
	if (Now() - since <= wait) { SetTimer(wnd, 3, (UINT)(wait * 1000) + 20, nullptr); return; }
	if (v < .02f) return;
	tipKept = true;
	if (side < 0) { TipDraw(t, h->r, v); return; }
	const RectF c = h->r;
	TipDraw(t, side < 2 ? RectF(barR.X, c.Y, barR.Width, c.Height) : RectF(c.X, barR.Y, c.Width, barR.Height), v, side);
}
// Painel da live (painel.inl)
static void Dash(RectF a);
static void DashBig(RectF a);
static void DashTick();
static void DashReset();
static std::wstring DashAt(float x, float y);
static int dashOff, dashMax;
static float dashMx;
static bool dashLink;
static RectF dashView;
// A cor atrás dos cantos da prévia, lida com o fundo do app ainda vazio: no meio de uma animação, o que passa por ali não conta.
static std::vector<unsigned> preGround; // o fundo, um ponto a cada 6
static int preGW, preGH;
static void PreBack()
{
	if (Glass() || !now_.bits || dirty.Width < 1e5f) return;
	if (G) G->Flush(FlushIntentionSync);
	GdiFlush();
	preGW = (now_.w + 5) / 6; preGH = (now_.h + 5) / 6;
	preGround.resize((size_t)preGW * preGH);
	for (int y = 0; y < preGH; y++) for (int x = 0; x < preGW; x++) preGround[(size_t)y * preGW + x] = ((const unsigned *)now_.bits)[(size_t)y * 6 * now_.w + x * 6] & 0xFFFFFF;
}
// Campos e prévias são janelas do Windows: aqui elas vão para o lugar que o desenho pediu.
static void Kids()
{
	for (int i = 0; i < E_COUNT; i++)
		if (!editSeen[i] && IsWindowVisible(edits[i])) ShowWindow(edits[i], SW_HIDE);
	// As prévias são janelas do OBS por cima do desenho.
	for (int i = 0; i < 5; i++) {
		HWND pv = preview[i];
		const int k = i < 2 ? i : i + 2; // 4 e 5: o que está no ar
		if (!preVisible[i]) {
			if (IsWindowVisible(pv)) ShowWindow(pv, SW_HIDE);
			DisplayShow(k, false);
			continue;
		}
		RectF q = preRect[i];
		// Bloco por cima da prévia: a janela dela ganha um recorte ali.
		static std::wstring cutKey[5];
		std::wstring key = std::to_wstring(Px(q.GetRight()) - Px(q.X)) + L"x" + std::to_wstring(Px(q.GetBottom()) - Px(q.Y));
		for (RectF c : preCut) if (c.IntersectsWith(q)) key += L"/" + std::to_wstring(Px(c.X) - Px(q.X)) + L"," + std::to_wstring(Px(c.Y) - Px(q.Y)) + L"," + std::to_wstring(Px(c.Width)) + L"," + std::to_wstring(Px(c.Height));
		// Fora do vidro, os cantos são desenhados lisos, na cor do que está atrás de cada um.
		unsigned under[4] = {};
		bool smooth = !Glass() && now_.bits && Px(q.X) >= 0 && Px(q.Y) >= 0 && Px(q.GetRight()) <= now_.w && Px(q.GetBottom()) <= now_.h && Px(q.Width) > 1;
		if (smooth) {
			if (G) G->Flush(FlushIntentionSync);
			if (Novo() && preGW == (now_.w + 5) / 6 && preGH == (now_.h + 5) / 6)
				for (int c = 0; c < 4; c++) under[c] = preGround[(size_t)(max(0, c & 2 ? Px(q.GetBottom()) - 1 : Px(q.Y)) / 6) * preGW + max(0, c & 1 ? Px(q.GetRight()) - 1 : Px(q.X)) / 6];
			else for (int c = 0; c < 4; c++) under[c] = ((const unsigned *)now_.bits)[(size_t)(c & 2 ? Px(q.GetBottom()) - 1 : Px(q.Y)) * now_.w + (c & 1 ? Px(q.GetRight()) - 1 : Px(q.X))] & 0xFFFFFF;
		}
		DisplayRound(k, smooth ? Px(PreRad()) : 0, under);
		if (smooth) key += L"~";
		const bool cuts = key != cutKey[i];
		cutKey[i] = key;
		RECT o;
		GetWindowRect(pv, &o);
		MapWindowPoints(nullptr, wnd, (POINT *)&o, 2);
		RECT n{Px(q.X), Px(q.Y), Px(q.GetRight()), Px(q.GetBottom())};
		if (!EqualRect(&o, &n)) {
			int w = n.right - n.left, h = n.bottom - n.top;
			MoveWindow(pv, n.left, n.top, w, h, FALSE);
			DisplayResize(k, w, h);
		}
		if (cuts) {
			HRGN all = smooth ? CreateRectRgn(0, 0, n.right - n.left, n.bottom - n.top) : CreateRoundRectRgn(0, 0, n.right - n.left + 1, n.bottom - n.top + 1, Px(2 * PreRad()), Px(2 * PreRad()));
			const int rad = Px(cfg.tight ? 20.f : 44.f);
			for (RectF c : preCut) if (c.IntersectsWith(q)) {
				const int cx = Px(c.X) - n.left, cy = Px(c.Y) - n.top;
				HRGN hole = CreateRoundRectRgn(cx, cy, cx + Px(c.Width) + 1, cy + Px(c.Height) + 1, rad, rad);
				CombineRgn(all, all, hole, RGN_DIFF);
				DeleteObject(hole);
			}
			SetWindowRgn(pv, all, FALSE);
			if (freeOn) Redraw();
		}
		DisplayShow(k, true);
		// Só aparece com a imagem pronta: antes, ela abria preta por um instante.
		if (!IsWindowVisible(pv)) { if (DisplayFresh(k)) ShowWindow(pv, SW_SHOWNA); else { moving = true; SetTimer(wnd, 3, 10, nullptr); } }
	}
}
static RectF pageR, sideR; // a página aberta: clicar fora dela volta para o Estúdio
static bool HelloOn() { return cfg.hello && page == PG_STUDIO && !fxOn && CH >= 760; }
static void NvKeep();
static void NvPaint();
static void NvTick();
static void NvMenu(int s);
static void NvAppMenu();
static bool NvWheel(POINT q, int dir);
static bool NvKey(WPARAM w);
static bool NvClick(PointF p);
static bool NvRight(PointF p, const std::wstring &id);
static void NvDrop(const std::wstring &id);
static const wchar_t *NvTip(const std::wstring &at);
static double nvTouch = -1e9; // a última vez que a pessoa mexeu: só aí guardo o quadro de antes, para as saídas
static void Paint()
{
	TOOK("Paint");
	if (Novo()) NvKeep();
	hovNow.clear();
	MusicLook(DarkMode(), A().bg);
	hits.clear();
	grabRows.clear();
	gripAreas.clear();
	chatR = RectF();
	sndSpots.clear();
	HintShow(paused && !cfg.two && pauseOver.empty() && !PauseTyping());
	meterRects.clear();
	for (auto &q : barRects) q = RectF();
	srcMax = 0;
	for (bool &b : preVisible) b = false;
	for (bool &b : editSeen) b = false;
	for (bool &b : editDrawn) b = false;
	for (bool &b : editPut) b = false;
	// No vidro, o fundo fica transparente e o Windows mostra, embaçado, o que está atrás da janela.
	Dye ground(L"fundo");
	if (Glass()) { G->Clear(Color((DWORD)(glassDark * 255) << 24)); }
	else if (!Ground()) Fill(RectF(0, 0, CW, CH), 0, M().base);

	SpotSee();
	bool tall = tallOn = Tall();
	freeOn = cfg.free[CH > CW] && !cfg.freeL[CH > CW].empty() && page == PG_STUDIO && !fxOn;
	DotsLoad();
	if (Novo()) { NvPaint(); return; }
	float e = Gap();
	navR = slotR[P_NAV] = RectF();
	useRect = RectF();
	TopBar();
	// A barra principal pega o lado dela primeiro; o resto da janela é das páginas.
	RectF all(e, TOP, CW - 2 * e, CH - TOP - e), f;
	if (HelloOn()) { HomeHead(RectF(all.X, all.Y, all.Width, 68)); all.Y += 76; all.Height -= 76; }
	const int navIs = NavAt();
	{
		const float t = NavH(all.Width), w = NavT(true);
		if (navIs == 0) { f = RectF(all.X, all.GetBottom() - t, all.Width, t); all.Height -= t + e; }
		if (navIs == 1) { f = RectF(all.X, all.Y, all.Width, t); all.Y += t + e; all.Height -= t + e; }
		if (navIs == 2) { f = RectF(all.X, all.Y, w, all.Height); all.X += w + e; all.Width -= w + e; }
		if (navIs == 3) { f = RectF(all.GetRight() - w, all.Y, w, all.Height); all.Width -= w + e; }
	}
	// O Deck grudado na barra: uma faixa entre ela e as páginas.
	deckBarR = RectF();
	if (cfg.deckBar && !(dashFull && page == PG_DASH && !fxOn)) {
		const bool side = navIs == 2 || navIs == 3;
		const float t = DeckStripT(side ? all.Height : all.Width, side);
		if (navIs == 1) { deckBarR = RectF(all.X, all.Y, all.Width, t); all.Y += t + e; all.Height -= t + e; }
		else if (navIs == 2) { deckBarR = RectF(all.X, all.Y, t, all.Height); all.X += t + e; all.Width -= t + e; }
		else if (navIs == 3) { deckBarR = RectF(all.GetRight() - t, all.Y, t, all.Height); all.Width -= t + e; }
		else { deckBarR = RectF(all.X, all.GetBottom() - t, all.Width, t); all.Height -= t + e; }
	}
	// O consumo ganha uma linha só dele quando a janela está em pé, ou quando não cabe inteiro na barra e sobra altura.
	int useN = 0;
	for (int b = 2; b <= 32; b *= 2) useN += (cfg.use & b) != 0;
	const float useIn = CW - 2 * e - 20 - LiveW() - 2 * ((CW >= 1300 ? 140.f : 124.f) + 12) - 16 - (26 + DotsN() * (NavT(false) - 20));
	useRow = cfg.use & 1 && useN && (CH > CW || (navIs > 1 ? CH >= 700 : CH >= 900 && useN * 74 + 12 > useIn));
	const RectF useAt(all.X, all.GetBottom() - 44, all.Width, 44);
	if (useRow && !(dashFull && page == PG_DASH && !fxOn)) all.Height -= 44 + e;
	RectF a = all;
	if (tall && page != PG_STUDIO && !fxOn && page != PG_CAM && page != PG_PAUSE) a.Height = cfg.sideW[3] && page != PG_DASH ? min(a.Height - 320, max(420.f, (float)cfg.sideW[3])) : min(a.Height, 860.f);
	if (page == PG_DASH && !fxOn) {
		if (dashFull) {
			DashBig(RectF(e, TOP, CW - 2 * e, CH - TOP - e));
			skin = nullptr;
			Tip();
			if (!warm) Kids();
			return;
		}
		a = all;
	}
	if (page == PG_CONF && !fxOn) {
		const float lw = a.Width < 1100 ? 184.f : 212.f;
		sideR = RectF(a.X, a.Y, lw, a.Height);
		SideNav(sideR);
		a.X += lw + e;
		a.Width -= lw + e;
	}
	void (*pages[])(RectF) = {Studio, Live, Config, Cam, Sound, Pause, Clips, Look, DeckPage, Dash, Guests};
	// Mexer nas opções não tira a live da frente: ela fica do lado, com o chat embaixo.
	if (!fxOn && (page == PG_LIVE || page == PG_CONF || page == PG_SOUND || page == PG_CLIPS || page == PG_LOOK || page == PG_DECK || page == PG_GUEST)) {
		if (tall) {
			float y = a.GetBottom() + e;
			if (navIs == 4) { const float nh = NavH(all.Width); NavBar(RectF(all.X, y, all.Width, nh), NavRows(all.Width)); y += nh + e; }
			if (all.GetBottom() - y > 200) {
				PreviewArea(RectF(all.X, y, all.Width, all.GetBottom() - y));
				if (navIs != 4) Grip(91, RectF(all.X, a.GetBottom(), all.Width, e), [=](float, float my) { cfg.sideW[3] = (int)min(all.Height - 320, max(420.f, my - e / 2 - all.Y)); });
			}
		} else {
			// A prévia usa o que sobra da página; o chat guarda pelo menos 300 pontos embaixo dela.
			float sw = min(860.f, max(300.f, a.Width - e - 700));
			if (!cfg.view) sw = min(sw, max(300.f, (a.Height - e - 300) * 16 / 9));
			if (page == PG_LIVE) sw = min(sw, max(320.f, a.Width - e - 960)); // as chaves precisam de mais lugar
			sw = min(sw, a.Width - e - 640);
			const int v = min(2, max(0, cfg.view));
			auto high = [=](float w) { return v == 2 ? (w - 12) / (16 / 9.f + 9 / 16.f) : v ? w * 16 / 9 : w * 9 / 16; };
			// Do tamanho que a pessoa deixou. A página e o chat sempre ficam com lugar para usar.
			const float most = a.Height - e - 220, wide = min(a.Width - e - 520, v == 2 ? most * (16 / 9.f + 9 / 16.f) + 12 : v ? most * 9 / 16 : most * 16 / 9), least = v == 1 ? 120.f : 240.f;
			const bool own = cfg.sideW[v] > 0 && wide > least;
			float pw = own ? min(wide, max(least, (float)cfg.sideW[v])) : 0;
			if (own) sw = max(300.f, pw);
			if (sw >= 250) {
				float ph = own ? high(pw) : v == 1 ? min(sw * 16 / 9, a.Height * .62f) : high(sw);
				if (!own) pw = v == 1 ? ph * 9 / 16 : sw;
				PreviewArea(RectF(a.GetRight() - sw, a.Y, sw, ph));
				const float right = a.GetRight() - (sw - pw) / 2, top = a.Y;
				Corner(PointF(right - pw, top + ph), [=](float mx, float my) {
					// Segue o ponto da diagonal mais perto do mouse; com a coluna mais larga que a prévia, só a altura conta.
					const float asp = v == 2 ? 16 / 9.f + 9 / 16.f : v ? 9 / 16.f : 16 / 9.f, H = my - 7 - top, W = right - mx - 7;
					cfg.sideW[v] = (int)min(wide, max(least, pw < 300 ? H * asp : (W * asp + H) / (asp * asp + 1) * asp));
				});
				float cy = a.Y + ph + e;
				headPad = 0;
				if (a.GetBottom() - cy >= 170) ChatPanel(RectF(a.GetRight() - sw, cy, sw, a.GetBottom() - cy));
				a.Width -= sw + e;
			}
		}
	}
	preCut.clear();
	freeSeed = false;
	if (!fxOn && page == PG_STUDIO) { Studio(a); if (freeSeed) FreeSeed(all); }
	else if (!fxOn && page == PG_DASH) Dash(a);
	else {
		Dye dye(L"pag");
		Rise up(0, 14);
		if (fxOn) FxPage(a);
		else {
			backTop = page != PG_CONF; // o menu da engrenagem já tem a lista do lado e o X
			pages[page](a);
			backTop = false;
		}
		pageR = a;
		if (page == PG_CONF && !fxOn) {
			pageR = sideR;
			pageR.Width = a.GetRight() - pageR.X;
			RoundIcon(L"fechapag", RectF(a.GetRight() - 46, a.Y + 14, 34, 34), L"\uE711", [] { Go(PG_STUDIO); });
		}
	}

	Dye dye(L"barra");
	if (navIs != 4) {
		NavBar(f, NavRows(f.Width));
		// Puxar a beirada de dentro muda o tamanho.
		const int k = CH > CW;
		if (navIs < 2) Grip(90, RectF(f.X, navIs ? f.GetBottom() : f.Y - e, f.Width, e), [=](float, float my) { NavSize(navIs ? my - e / 2 - f.Y : f.GetBottom() - my - e / 2, NavRows(f.Width)); });
		else Grip(90, RectF(navIs == 2 ? f.GetRight() : f.X - e, f.Y, e, f.Height), [=](float mx, float) { cfg.navW[k] = (int)min(220.f, max(60.f, navIs == 2 ? mx - e / 2 - f.X : f.GetRight() - mx - e / 2)); });
	}
	if (useRow) UseBar(useAt, 0, 0);
	if (deckBarR.Width > 1) DeckStrip(deckBarR, navIs == 2 || navIs == 3);
	if (deckNear && navR.Width > 1) Stroke(navR, 22, A().bg, 3);
	NavMarks();

	skin = nullptr;
	GrabDraw();
	TourDraw();
	UseDraw();
	ByeDraw();
	CkDraw();
	Tip();
	if (!warm) Kids();
	camSelColor = A().bg & 0xFFFFFF;
	if (camSel < 0 && page == PG_CAM) camSel = cfg.view == 1;
	else if (page != PG_CAM && !camHover) {
		// Mouse numa linha da lista: a peça ganha o contorno na prévia.
		if (rowEl >= 0 && page == PG_STUDIO) { selEl = rowEl; camSel = cfg.view == 1; }
		else camSel = -1;
	}
	rowEl = -1;
}

// ---------- botão direito ----------
static std::wstring navId; // em cima de qual botão
static bool navAsk; // o botão direito foi na barra principal
struct MenuB;
static void NavMenu(MenuB &b);
static POINT menuAt{-1, -1}; // onde o próximo menu abre; -1 é no mouse
struct MenuB {
	struct It { std::wstring t; std::function<void()> f; bool check, on, line, stay; int sub; std::function<bool()> now; };
	std::vector<std::vector<It>> L{1};
	int m = 0;
	// stay: o menu continua aberto, para apertar várias vezes seguidas.
	void add(int to, const std::wstring &t, std::function<void()> f, bool check = false, bool on = true, bool stay = false)
	{
		L[to].push_back({t, f, check, on, false, stay, 0});
	}
	// Fica aberto e o sinal de marcado acompanha: para experimentar um atrás do outro.
	void live(int to, const std::wstring &t, std::function<void()> f, std::function<bool()> now)
	{
		L[to].push_back({t, f, false, true, false, true, 0, now});
	}
	int sub(const std::wstring &t)
	{
		L.emplace_back();
		int h = (int)L.size() - 1;
		L[0].push_back({t, nullptr, false, true, false, false, h});
		return h;
	}
	void line(int to = 0) { L[to].push_back({L"", nullptr, false, false, true, false, 0}); }
	// Título de um grupo: não é clicável.
	void head(const wchar_t *t) { L[0].push_back({t, nullptr, false, false, true, false, 0}); }
	void show();
};
static bool LockedMenu(std::function<void(MenuB &)> use)
{
	if (!Locked()) return false;
	MenuB b;
	use(b);
	if (!b.L[b.m].empty()) b.line();
	b.add(b.m, L"Destrancar os painéis", [] { NvLockSet(false); });
	b.show();
	return true;
}
// Uma janelinha do menu. 0 é o menu, 1 é o que abre do lado.
struct MenuWin { HWND h; int list, hot; double t0; Dib d; RECT r; float w; };
static MenuWin mw[2];
static MenuB *menu;
static bool menuOn;
static int menuWant, menuLvl;
static double menuWantAt, menuAim, menuAim0; // menuAim: a última vez que o mouse andou para o submenu; menuAim0: quando começou
static POINT menuAt0; // onde o mouse estava quando o menu abriu
static POINT menuFrom, menuAimP, menuLast; // de onde saiu, e onde está
static std::function<void()> menuPick;
static bool menuDown; // já apertaram dentro deste menu
static int menuDrawn[2]; // o item que já está destacado na tela
static float MenuY(int list, int i)
{
	float y = 8;
	for (int k = 0; k < i; k++) y += !menu->L[list][k].line ? 36 : menu->L[list][k].t.empty() ? 11 : 32;
	return y;
}
static void OneShow(bool on);
static void MenuClose(int n)
{
	if (!mw[n].h) return;
	HWND h = mw[n].h;
	mw[n].h = nullptr;
	DestroyWindow(h);
}
// x e y em pixels da tela; flip é a borda esquerda do menu de origem, para abrir do outro lado se não couber.
static void Blur(HWND h, bool on);
static void MenuOpen(int n, int list, int x, int y, int flip)
{
	auto &v = menu->L[list];
	if (v.empty()) { MenuClose(n); return; }
	const HWND before = mw[n].h; // só sai depois que o novo já está na tela: trocar de submenu não pisca
	HDC dc = GetDC(nullptr);
	float w = 150;
	{
		Graphics g(dc);
		G = &g;
		for (auto &t : v) w = max(w, TextW(t.t, 14, SEMI) + 40 + (t.sub ? 44 : 22));
		G = nullptr;
	}
	ReleaseDC(nullptr, dc);
	w = min(w, 380.f);
	int W = Px(w), H = Px(MenuY(list, (int)v.size()) + 8);
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(MonitorFromPoint({x, y}, MONITOR_DEFAULTTONEAREST), &mi);
	if (x + W > mi.rcWork.right) x = flip - W;
	x = max((int)mi.rcWork.left, x);
	if (!n && y + H > mi.rcWork.bottom && y - H >= mi.rcWork.top) y -= H; // sem lugar embaixo, abre para cima: nunca nasce debaixo do mouse
	y = max((int)mi.rcWork.top, min(y, (int)mi.rcWork.bottom - H));
	MenuWin &q = mw[n];
	q.list = list;
	q.hot = -1;
	q.t0 = before ? 0 : Now(); // trocando de submenu, o novo já entra pronto
	q.r = {x, y, x + W, y + H};
	q.w = w;
	q.d.size(W, H);
	q.h = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | (Glass() ? 0 : WS_EX_LAYERED) | WS_EX_NOACTIVATE, L"FywMenu", L"", WS_POPUP, x, y, W, H, wnd, nullptr, nullptr, nullptr);
	CurSync(q.h);
	if (Glass()) Blur(q.h, true); // o menu também é vidro
	int round = 2;
	COLORREF bd = Glass() ? RGB(120, 128, 140) : RGB(M().border >> 16 & 255, M().border >> 8 & 255, M().border & 255);
	if (FAILED(DwmSetWindowAttribute(q.h, 33, &round, sizeof round))) SetWindowRgn(q.h, CreateRoundRectRgn(0, 0, W + 1, H + 1, Px(16), Px(16)), FALSE);
	DwmSetWindowAttribute(q.h, 34, &bd, sizeof bd);
	if (cfg.hideApp) SetWindowDisplayAffinity(q.h, 0x11);
	Veil(q.h);
	SetLayeredWindowAttributes(q.h, 0, motion && !before ? 0 : 255, LWA_ALPHA);
	ShowWindow(q.h, SW_SHOWNOACTIVATE);
	UpdateWindow(q.h);
	if (before) DestroyWindow(before);
}
#ifdef FYW_MEDIR
static double menuHotT[2];
static int menuHotI[2] = {-9, -9};
static void MenuLag(int n, int hot, bool painted) // nos testes: quanto o destaque demora para acompanhar o mouse
{
	if (!painted) { if (menuHotI[n] != hot) { menuHotI[n] = hot; menuHotT[n] = Now(); } return; }
	if (!menuHotT[n]) return;
	if (FILE *f = _wfopen((dataDir + L"\\menu.txt").c_str(), L"a")) { fprintf(f, "%d %d %.1f\n", n, hot, Now() - menuHotT[n]); fclose(f); }
	menuHotT[n] = 0;
}
static void MenuBusy(const MSG &m, double ms) // nos testes: o que prende o menu
{
	if (ms < 12) return;
	if (FILE *f = _wfopen((dataDir + L"\\trava.txt").c_str(), L"a")) { fprintf(f, "%u %d %.1f\n", m.message, m.hwnd == wnd, ms); fclose(f); }
}
static void MenuPass(int at, int hot) // nos testes: o item embaixo do mouse e o que está destacado
{
	if (FILE *f = _wfopen((dataDir + L"\\passa.txt").c_str(), L"a")) { fprintf(f, "%d %d\n", at, hot); fclose(f); }
}
#else
#define MenuLag(...)
#define MenuBusy(...)
#define MenuPass(...)
#endif
static void MenuPaint(int n, HDC dc)
{
	MenuWin &q = mw[n];
	auto &v = menu->L[q.list];
	menuDrawn[n] = q.hot;
	GdiFlush();
	Bitmap bmp(q.d.w, q.d.h, q.d.w * 4, Glass() ? PixelFormat32bppPARGB : PixelFormat32bppRGB, (BYTE *)q.d.bits);
	{
		Graphics g(&bmp), *keep = G;
		g.ScaleTransform(K, K);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.SetTextRenderingHint(TextRenderingHintAntiAlias);
		G = &g;
		bool was = moving;
		if (Glass()) g.Clear(Color(PopTint()));
		else Fill(RectF(0, 0, q.w, q.d.h / K + 1), 0, M().block);
		// O destaque fica sempre no item do mouse, na hora: deslizando ele chegava atrasado.
		if (q.hot >= 0 && v[q.hot].on) Fill(RectF(6, MenuY(q.list, q.hot), q.w - 12, 36), 9, M().raised);
		for (int i = 0; i < (int)v.size(); i++) {
			auto &t = v[i];
			float y = MenuY(q.list, i), e = Out4(Prog(q.t0 + min(i, 12) * 14, 220)), x = (1 - e) * -10;
			if (t.line && !t.t.empty()) {
				if (i) Fill(RectF(14, y + 4, q.w - 28, 1), 0, Fade(M().border, e));
				Txt(t.t, RectF(14 + x, y + 8, q.w - 28, 22), 13, SEMI, Fade(M().soft, e));
				continue;
			}
			if (t.line) { Fill(RectF(14, y + 5, q.w - 28, 1), 0, Fade(M().border, e)); continue; }
			DWORD c = Fade(t.on ? M().text : M().faint, e);
			if (t.now ? t.now() : t.check) Icon(L"\uE73E", RectF(12 + x, y, 20, 36), 13, c);
			Txt(t.t, RectF(38 + x, y, q.w - 38 - (t.sub ? 34 : 12), 36), 14, SEMI, c);
			if (t.sub) Icon(L"\uE76C", RectF(q.w - 32, y, 20, 36), 10, Fade(M().soft, e));
		}
		moving = was;
		g.Flush(FlushIntentionSync);
		G = keep;
	}
	BitBlt(dc, 0, 0, q.d.w, q.d.h, q.d.dc, 0, 0, SRCCOPY);
	MenuLag(n, q.hot, true);
}
static int MenuAt(int n, POINT p)
{
	MenuWin &q = mw[n];
	if (!q.h || !PtInRect(&q.r, p)) return -2;
	float y = (p.y - q.r.top) / K;
	auto &v = menu->L[q.list];
	for (int i = 0; i < (int)v.size(); i++) {
		float a = MenuY(q.list, i);
		if (!v[i].line && y >= a && y < a + 36) return i;
	}
	return -1;
}
static void MenuSub(int list, int item)
{
	if (list == (mw[1].h ? mw[1].list : 0)) return;
	if (!list) { MenuClose(1); return; }
	MenuOpen(1, list, mw[0].r.right + Px(4), mw[0].r.top + Px(MenuY(0, item) - 8), mw[0].r.left - Px(4));
}
static void MenuDo(int n, int i)
{
	auto t = menu->L[mw[n].list][i];
	if (t.line || !t.on) return;
	if (t.sub) { menuWant = t.sub; MenuSub(t.sub, i); return; }
	if (t.stay) { t.f(); SaveCfg(); Redraw(); for (auto &q : mw) if (q.h) InvalidateRect(q.h, nullptr, FALSE); return; }
	menuPick = t.f;
	menuOn = false;
}
static void MenuKey(WPARAM k)
{
	if (k == VK_ESCAPE || k == VK_LEFT) {
		if (menuLvl == 1 && mw[1].h) { MenuClose(1); menuWant = 0; menuLvl = 0; }
		else if (k == VK_ESCAPE) menuOn = false;
		return;
	}
	if (!mw[menuLvl].h) menuLvl = 0;
	MenuWin &q = mw[menuLvl];
	auto &v = menu->L[q.list];
	int n = (int)v.size();
	if (k == VK_UP || k == VK_DOWN) {
		int d = k == VK_DOWN ? 1 : -1, i = q.hot < 0 ? (d > 0 ? -1 : n) : q.hot;
		for (int c = 0; c < n; c++) { i = (i + d + n) % n; if (!v[i].line && v[i].on) break; }
		q.hot = i;
		if (!menuLvl) { menuWant = 0; MenuClose(1); }
	} else if (q.hot >= 0 && (k == VK_RETURN || k == VK_SPACE || (k == VK_RIGHT && v[q.hot].sub))) {
		bool sub = v[q.hot].sub != 0;
		MenuDo(menuLvl, q.hot);
		if (sub && mw[1].h) { menuLvl = 1; mw[1].hot = 0; }
	}
}
static LRESULT CALLBACK MenuProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	int n = h == mw[1].h;
	if (!menu || h != mw[n].h) return DefWindowProcW(h, m, w, l);
	switch (m) {
	case WM_ERASEBKGND: return 1;
	case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
	case WM_PAINT: {
		PAINTSTRUCT ps;
		MenuPaint(n, BeginPaint(h, &ps));
		EndPaint(h, &ps);
		return 0;
	}
	case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONUP: {
		POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		ClientToScreen(h, &p);
		int b = MenuAt(1, p), a = b == -2 ? MenuAt(0, p) : -2;
		if (m == WM_MOUSEMOVE) {
			if (p.x == menuLast.x && p.y == menuLast.y) return 0;
			menuLast = p;
			if (b != -2) {
				menuLvl = 1;
				mw[1].hot = b;
				MenuLag(1, b, false);
				menuWant = mw[1].list;
				for (int i = 0; i < (int)menu->L[0].size(); i++) if (menu->L[0][i].sub == menuWant) mw[0].hot = i;
			} else if (a >= 0) {
				// Indo para o submenu aberto, passar por cima dos outros itens não troca nada. Só vale andando mais para o lado do que para baixo:
				// quem está descendo pelo menu, mesmo torto, vê cada item se destacar na hora.
				if (mw[1].h && a != mw[0].hot) {
					const bool right = mw[1].r.left >= mw[0].r.right;
					const float ex = (float)(right ? mw[1].r.left : mw[1].r.right), dx = ex - menuFrom.x, at = p.x - (float)menuFrom.x;
					if (at * (right ? 1 : -1) >= 2 && abs(p.y - menuFrom.y) <= fabsf(at) * .75f && (!menuAim || Now() - menuAim0 < 500)) {
						const float f = at / dx, y0 = menuFrom.y + (mw[1].r.top - menuFrom.y) * f - 6, y1 = menuFrom.y + (mw[1].r.bottom - menuFrom.y) * f + 6;
						if (p.y >= y0 && p.y <= y1) { if (!menuAim) menuAim0 = Now(); menuAimP = p; menuAim = Now(); MenuPass(a, mw[0].hot); return 0; }
					}
				}
				menuFrom = p;
				menuAim = 0;
				MenuPass(a, a);
				menuLvl = 0;
				mw[0].hot = a;
				MenuLag(0, a, false);
				if (menuWant != menu->L[0][a].sub) { menuWant = menu->L[0][a].sub; menuWantAt = Now(); }
			}
			for (int k = 0; k < 2; k++) if (mw[k].h && mw[k].hot != menuDrawn[k]) { InvalidateRect(mw[k].h, nullptr, FALSE); UpdateWindow(mw[k].h); } // desenha já, sem esperar a vez do resto do app
		} else if (m == WM_LBUTTONDOWN || m == WM_RBUTTONDOWN) {
			menuDown = true;
			if (a == -2 && b == -2) menuOn = false;
		} else if (m == WM_LBUTTONUP && !menuDown && abs(p.x - menuAt0.x) < Px(6) && abs(p.y - menuAt0.y) < Px(6)) {} // é o fim do clique que abriu o menu: não escolhe nada
		else if (b >= 0) MenuDo(1, b);
		else if (a >= 0) MenuDo(0, a);
		return 0;
	}
	case WM_CAPTURECHANGED: if (!n) menuOn = false; return 0;
	}
	return DefWindowProcW(h, m, w, l);
}
void MenuB::show()
{
		if (navAsk) { navAsk = false; NavMenu(*this); }
	if (menu) return;
	POINT p;
	GetCursorPos(&p);
	if (menuAt.x >= 0) { p = menuAt; menuAt.x = -1; }
	else if (testing) { p = {Px(420), Px(200)}; ClientToScreen(wnd, &p); }
	else if (!Away()) SetForegroundWindow(wnd); // pela barrinha, o jogo continua na frente
	if (!Away()) SetFocus(wnd);
	MotionSync();
	menu = this;
	menuPick = nullptr;
	menuWant = menuLvl = 0;
	menuAim = 0;
	menuDrawn[0] = menuDrawn[1] = -1;
	menuFrom = p;
	GetCursorPos(&menuLast);
	menuAt0 = testing ? p : menuLast;
	menuDown = false;
	MenuOpen(0, 0, p.x, p.y, p.x);
	SetCapture(mw[0].h);
	menuOn = true;
	HWND front = GetForegroundWindow();
	SetTimer(mw[0].h, 1, 10, nullptr);
	MSG msg;
	while (menuOn && mw[0].h && IsWindow(mw[0].h)) {
		int r = GetMessageW(&msg, nullptr, 0, 0);
		if (r <= 0) { PostQuitMessage((int)msg.wParam); break; }
		if (msg.message == WM_KEYDOWN) { MenuKey(msg.wParam); continue; }
		if (msg.message == WM_CHAR || msg.message == WM_KEYUP) continue;
		if (msg.message == WM_MOUSEWHEEL || msg.message == WM_MOUSEHWHEEL) continue; // a rodinha não mexe no que está atrás do menu
		const bool timer = msg.message == WM_TIMER && msg.hwnd == mw[0].h;
		static double tick;
		const double busy = Now();
		if (!timer) { TranslateMessage(&msg); DispatchMessageW(&msg); }
		MenuBusy(msg, Now() - busy);
		// O Windows entrega o mouse por último quando o app tem muito o que desenhar: aqui o menu pergunta onde ele está.
		if (POINT c; !testing && !timer && menuOn && mw[0].h && IsWindow(mw[0].h) && GetCursorPos(&c) && (c.x != menuLast.x || c.y != menuLast.y)) {
			ScreenToClient(mw[0].h, &c);
			SendMessageW(mw[0].h, WM_MOUSEMOVE, 0, MAKELPARAM(c.x, c.y));
		}
		// O relógio do Windows espera o app desenhar tudo; aqui o menu anda mesmo com o app ocupado.
		if (menuOn && mw[0].h && IsWindow(mw[0].h) && (timer || Now() - tick > 10)) {
			tick = Now();
			if (menuAim && Now() - menuAim > 120) { // parou no meio do caminho: vale o item que está embaixo do mouse
				menuAim = 0;
				const int i = MenuAt(0, menuAimP);
				menuFrom = menuAimP;
				if (i >= 0) { mw[0].hot = i; menuLvl = 0; menuWant = L[0][i].sub; menuWantAt = Now(); }
			}
			if (!testing && GetForegroundWindow() != front) menuOn = false;
			if (Away() && !testing && (GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON)) & 0x8000 && Now() - mw[0].t0 > 150) {
				POINT c;
				GetCursorPos(&c);
				if (MenuAt(0, c) == -2 && MenuAt(1, c) == -2) menuOn = false;
			}
			if (menuWant != (mw[1].h ? mw[1].list : 0) && Now() - menuWantAt > 110) {
				int at = 0;
				for (int i = 0; i < (int)L[0].size(); i++) if (menuWant && L[0][i].sub == menuWant) at = i;
				MenuSub(menuWant, at);
			}
			for (int n = 0; n < 2; n++) {
				MenuWin &q = mw[n];
				if (!q.h) continue;
				double age = Now() - q.t0;
				if (age < 330) {
					SetLayeredWindowAttributes(q.h, 0, (BYTE)(255 * Out4(Prog(q.t0, 160))), LWA_ALPHA);
					SetWindowPos(q.h, nullptr, q.r.left, q.r.top + (int)((1 - Out4(Prog(q.t0, 200))) * -Px(6)), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
				}
				if (age < 500 || q.hot != menuDrawn[n]) InvalidateRect(q.h, nullptr, FALSE);
			}
		}
	}
	if (mw[0].h && IsWindow(mw[0].h)) {
		KillTimer(mw[0].h, 1);
		for (int i = 4; i >= 0 && motion; i--) {
			for (auto &q : mw) if (q.h) SetLayeredWindowAttributes(q.h, 0, (BYTE)(i * 50), LWA_ALPHA);
			Sleep(10);
		}
	}
	MenuClose(1);
	MenuClose(0);
	menu = nullptr;
	if (GetCapture()) ReleaseCapture();
	if (menuPick) {
		nvTouch = Now();
		auto f = menuPick;
		menuPick = nullptr;
		f();
		SaveCfg();
	}
	if (ready) Redraw();
}
static void Confirm(const std::wstring &ask, const std::wstring &yes, std::function<void()> fn)
{
	MenuB b;
	b.add(b.m, ask, nullptr, false, false);
	b.line();
	b.add(b.m, yes, fn);
	b.add(b.m, L"Cancelar", [] {});
	b.show();
}
static void MenuStands(MenuB &b)
{
	for (int i = 0; i < 3; i++) b.add(b.m, STANDS[i], [i] { StandSet(i); }, StandNow() == i);
}
// Tamanho e lugar de uma peça numa das versões: 0 deitada, 1 em pé.
static bool Seen(int k) { return cfg.view == 2 || k == (cfg.view == 1); } // esta versão está na prévia?
static void LockItems(MenuB &b, int to, int e)
{
	for (int k = 0; k < 2; k++) if (Seen(k)) b.live(to, k ? L"Versão vertical" : L"Versão horizontal", [e, k] { LockFlip(e, k); }, [e, k] { return (ElLock(e) >> k & 1) != 0; });
}
static void MenuLock(int e)
{
	MenuB b;
	b.head(L"Trancar no lugar");
	LockItems(b, b.m, e);
	b.show();
}
static void MenuSpot(MenuB &b, int e, int k)
{
	// Com a tela em pé dividida, quem manda no lugar da webcam é a divisão.
	const bool split = e == 0 && FrSplit(k), whole = !e && cfg.scene == 1; // dividida ou sozinha na imagem, o tamanho é a parte dela ou a aproximação
	bool on = !ElFixed(e, k) && (split ? cfg.camOn : whole ? cfg.camOn : ElShown(e));
	auto scale = [e, k, split, whole](float f) {
		if (split) { cfg.vCut = min(75, max(15, cfg.vCut + (f > 1 ? 4 : -4))); ApplyScene(); }
		else if (whole) FrameZoom(k, f > 1 ? 1.1f : 1 / 1.1f);
		else ElGrow(e, k, f);
	};
	auto move = [e, k, split, whole](float dx, float dy) {
		if (split || whole) {
			frPart = 0;
			FrX(k) = min(3.f, max(-3.f, FrX(k) + dx / CW_[k]));
			FrY(k) = min(3.f, max(-3.f, FrY(k) + dy / CH_[k]));
			ApplyScene();
			return;
		}
		float x, y, w, h;
		if (ElRect(e, k, x, y, w, h)) ElPlace(e, k, x + dx, y + dy, h);
	};
	int t = b.sub(L"Tamanho");
	b.add(t, L"Maior", [=] { scale(1.2f); }, false, on, true);
	b.add(t, L"Menor", [=] { scale(1 / 1.2f); }, false, on, true);
	int c = b.sub(L"Posição");
	for (int i = 0; i < 9; i++) b.add(c, SPOT[i], [=] { ElCorner(e, i, k); }, false, on && !split);
	b.line(c);
	b.add(c, L"Para cima", [=] { move(0, -60); }, false, on, true);
	b.add(c, L"Para baixo", [=] { move(0, 60); }, false, on, true);
	b.add(c, L"Para a esquerda", [=] { move(-60, 0); }, false, on, true);
	b.add(c, L"Para a direita", [=] { move(60, 0); }, false, on, true);
}
// Opções iguais para toda peça da live, separadas por versão. A versão clicada vem primeiro.
static void ZoomItems(MenuB &b, int to, int k)
{
	const int now = (int)lroundf(pvZ[k] * 100);
	for (int v : ZOOMS) b.add(to, v == 100 ? Tr(L"Ver tudo") + L" (100%)" : std::to_wstring(v) + L"%", [v, k] { ZoomSet(v / 100.f, k); }, v == now);
}
static void MenuZoom(int k)
{
	MenuB b;
	if (k < 0) {
		int d = b.sub(L"Versão horizontal"), u = b.sub(L"Versão vertical");
		ZoomItems(b, d, 0);
		ZoomItems(b, u, 1);
	} else {
		b.head(cfg.view == 2 ? k ? L"Versão vertical" : L"Versão horizontal" : L"Zoom da prévia");
		ZoomItems(b, b.m, k);
	}
	b.show();
}
// Junta peças para andarem e mudarem de tamanho juntas, como a moldura e a webcam.
static bool ElOn(int e)
{
	if (e >= 10) { Item *t = ItemOf(e); return t && t->on; }
	return e == 0 ? cfg.camOn : e == 1 ? cfg.showTitle : e == 2 ? cfg.showClock : cfg.showChat;
}
static void GrpShow(int g, bool on)
{
	for (auto &q : cfg.grp) if (q.second == g) {
		if (Item *t = q.first >= 10 ? ItemOf(q.first) : nullptr) { if (!t->out || t->on) t->on = on; }
		else if (q.first < 4) (q.first == 0 ? cfg.camOn : q.first == 1 ? cfg.showTitle : q.first == 2 ? cfg.showClock : cfg.showChat) = on;
	}
	ApplyScene();
	SaveCfg();
	Redraw();
}
static void GrpItems(MenuB &b, int to, int e)
{
	const int g = GrpOf(e);
	for (size_t i = cfg.z.size(); i--;) {
		const int o = cfg.z[i];
		if (o == e) continue;
		const bool in = g && GrpOf(o) == g;
		b.add(to, ElName(o).substr(0, 40), [e, o, in] { if (in) GrpLeave(o); else GrpJoin(o, e); SaveCfg(); Say(in ? L"Separado do grupo." : L"Agrupados. Agora eles andam juntos."); Redraw(); }, in);
	}
}
static void GrpFolders(MenuB &b, int to, int e)
{
	const int mine = GrpOf(e);
	for (int g = 1; g < (int)cfg.grpName.size(); g++) if (!cfg.grpName[g].empty())
		b.add(to, cfg.grpName[g], [e, g, mine] {
			if (g == mine) GrpLeave(e); else GrpInto(e, g);
			SaveCfg();
			Say(g == mine ? L"Fora da pasta." : L"Dentro da pasta. Agora elas andam juntas.");
			Redraw();
		}, g == mine);
	b.add(to, L"Nova pasta", [e] { FolderNew(e); });
}
static void GrpMore(MenuB &b, int e)
{
	const int g = GrpOf(e);
	if (!g) return;
	bool on = false;
	for (auto &q : cfg.grp) on |= q.second == g && ElOn(q.first);
	b.add(b.m, on ? L"Esconder o grupo" : L"Mostrar o grupo", [g, on] { GrpShow(g, !on); });
	b.add(b.m, L"Tirar do grupo", [e] { GrpLeave(e); SaveCfg(); Say(L"Separado do grupo."); });
	b.add(b.m, L"Desagrupar", [g] { GrpUndo(g); SaveCfg(); Say(L"Grupo desfeito."); });
}
static void MenuGrp(int e)
{
	if (NvShut()) return;
	MenuB b;
	b.head(L"Agrupar com");
	GrpItems(b, b.m, e);
	b.line();
	GrpFolders(b, b.sub(L"Colocar na pasta"), e);
	GrpMore(b, e);
	b.show();
}
static void MenuPlace(MenuB &b, int e, int k)
{
	for (int v : {k, 1 - k}) {
		if (!Seen(v)) continue;
		b.head(v ? L"Versão vertical" : L"Versão horizontal");
		if (v && !e) MenuStands(b);
		MenuSpot(b, e, v);
	}
	if (cfg.view == 2) b.head(L"Nas duas versões"); else b.line();
	b.add(b.m, L"Trazer para a frente", [e] { ElLayer(e, true); }, cfg.z.back() == e);
	b.add(b.m, L"Mandar para trás", [e] { ElLayer(e, false); }, cfg.z.front() == e);
	GrpItems(b, b.sub(L"Agrupar com"), e);
	GrpFolders(b, b.sub(L"Colocar na pasta"), e);
	GrpMore(b, e);
	if (ElCut(e, 0)) {
		bool any = false;
		for (int v = 0; v < 2; v++) for (int i = 0; Seen(v) && i < 4; i++) any = any || ElCut(e, v)[i] > 0;
		if (any) b.add(b.m, L"Tirar o corte", [e] {
			for (int v = 0; v < 2; v++) if (float *c = Seen(v) ? ElCut(e, v) : nullptr) {
				float x, y, w, h;
				const bool ok = ElRect(e, v, x, y, w, h);
				const float t = 1 - c[1] - c[3], l = c[0] * w / (1 - c[0] - c[2]), u = c[1] * h / t;
				c[0] = c[1] = c[2] = c[3] = 0;
				if (ok) ElPlaceOne(e, v, x - l, y - u, h / t);
			}
			SaveCfg();
		});
	}
	LockItems(b, b.sub(L"Trancar no lugar"), e);
}
static void TypeStart(int e, int k);
static void MenuText(int e, int k)
{
	if (LockedMenu([e](MenuB &b) { b.add(b.m, L"Mostrar", [e] { bool &v = ElFlag(e); v = !v; ApplyScene(); SaveCfg(); Redraw(); }, ElFlag(e)); })) return;
	MenuB b;
	MenuPlace(b, e, k);
	bool &v = e == 1 ? cfg.showTitle : e == 2 ? cfg.showClock : cfg.showChat;
	const wchar_t *n[] = {L"", L" o título", L" o contador", L" o chat"};
	if (e == 1) b.add(b.m, L"Mudar o texto", [k] { TypeStart(1, k); });
	b.add(b.m, (v ? L"Esconder" : L"Mostrar") + std::wstring(n[e]), [&v] { v = !v; ApplyScene(); });
	b.add(b.m, L"Remover da cena", [e] { BaseLeave(e); });
	b.show();
}
static void MenuSnd(int e);
static void Rename(int e)
{
	Item *t = ItemOf(e);
	if (!t) return;
	if (page != PG_STUDIO) Go(PG_STUDIO);
	cfg.fold &= ~1;
	picker = 0;
	NameStart(1000 + e, t->name);
}
// A peça também está em outra cena?
static bool ItemElse(int e)
{
	for (int i = 0; i < 4; i++) if ((i == 3 ? !cfg.inPause : cfg.inPause || cfg.cur >= 0 || cfg.tab != i) && LookHas(cfg.pad[i].look, e)) return true;
	for (int i = 0; i < (int)cfg.mine.size(); i++) if ((cfg.inPause || cfg.cur != i) && LookHas(cfg.mine[i].look, e)) return true;
	return cfg.two && LookHas(airSc.look, e);
}
static void ItemLeave(int e)
{
	if (NvShut()) return;
	Item *q = ItemOf(e);
	if (!q) return;
	if (!ItemElse(e)) { ItemRemove(e); Say(L"Removido da cena."); return; }
	q->on = false;
	q->out = true;
	GrpLeave(e);
	ApplyScene();
	SaveCfg();
	Say(L"Removido só desta cena.");
}
// Esconder tudo: some a webcam, a tela, os textos e as peças. Mostrar tudo devolve só o que estava à mostra antes.
// Os sons ficam de fora, e vale só para a cena escolhida.
static bool SceneBare(int i)
{
	int v[6] = {cfg.scene, cfg.camOn, cfg.screenOn, cfg.showClock, cfg.showTitle, cfg.showChat};
	if (i == SceneCur()) {
		for (auto &t : cfg.items) if (!SndOnly(t.type) && t.on) return false;
	} else {
		const auto q = LookSplit(i < 4 ? cfg.pad[i].look : cfg.mine[i - 4].look);
		if (q.size() < LOOK_IDS) return false;
		for (int k = 0; k < 6; k++) v[k] = _wtoi(q[k].c_str());
		if (q.size() > LOOK_IDS && q[LOOK_IDS] != L"#") return false;
	}
	const bool cam = v[1] && v[0] != 2, scr = v[2] && (i == 3 ? cfg.pauseScreen : v[0] != 1);
	return !cam && !scr && !v[3] && !v[4] && !v[5];
}
static void SceneHide(int i)
{
	PadsInit();
	const bool bare = SceneBare(i), cur = i == SceneCur();
	MyScene &m = i < 4 ? cfg.pad[i] : cfg.mine[i - 4];
	auto v = LookSplit(cur ? SceneNow().look : m.look);
	if (v.size() < LOOK_IDS) return;
	const size_t at = std::find(v.begin(), v.end(), L"#") - v.begin();
	std::vector<std::wstring> all, on; // o que é desta cena, e o que está à mostra
	for (size_t q = at + 1; q < v.size(); q += 15) if (v[q] != L"0") all.push_back(v[q]);
	if (cur) { all.clear(); for (auto &t : cfg.items) if (!SndOnly(t.type) && (t.on || !t.out)) { all.push_back(std::to_wstring(t.id)); if (t.on) on.push_back(all.back()); } }
	else on.assign(v.begin() + LOOK_IDS, v.begin() + at);
	if (!bare) {
		std::vector<std::wstring> g(v.begin() + 1, v.begin() + 6);
		g.insert(g.end(), on.begin(), on.end());
		m.gone = LookJoin(g);
		for (int k = 1; k < 6; k++) v[k] = L"0";
		on.clear();
	} else {
		const auto g = LookSplit(m.gone);
		m.gone.clear();
		if (g.size() >= 5) {
			for (int k = 0; k < 5; k++) v[k + 1] = g[k];
			on.clear();
			for (auto &q : all) if (std::find(g.begin() + 5, g.end(), q) != g.end()) on.push_back(q);
		} else {
			// Foi escondendo um por um: mostrar tudo é tudo o que está na lista.
			v[1] = v[2] = L"1";
			if (cur) for (int e = 1; e < 4; e++) if (elSeen[e] && (cfg.lean || e == 2)) v[e == 1 ? 4 : e == 2 ? 3 : 5] = L"1";
			on = all;
		}
		const int off = cur ? cfg.baseOff : LayOff(m.lay);
		static const int AT[] = {1, 4, 3, 5, 2};
		for (int e = 0; e < 5; e++) if (off >> e & 1) v[AT[e]] = L"0"; // o que foi tirado da cena não volta sozinho
	}
	if (cur) {
		cfg.camOn = v[1] != L"0"; cfg.screenOn = v[2] != L"0"; cfg.showClock = v[3] != L"0"; cfg.showTitle = v[4] != L"0"; cfg.showChat = v[5] != L"0";
		for (auto &t : cfg.items) if (!SndOnly(t.type)) t.on = std::find(on.begin(), on.end(), std::to_wstring(t.id)) != on.end();
		ApplyScene();
	} else {
		v.erase(v.begin() + LOOK_IDS, v.begin() + at);
		v.insert(v.begin() + LOOK_IDS, on.begin(), on.end());
		m.look = LookJoin(v);
	}
	SaveCfg();
	Say(bare ? L"Tudo desta cena apareceu de novo." : L"Tudo escondido, só nesta cena.");
}
static void SceneFresh(int i)
{
	if (NvShut()) return;
	if (SceneCur() != i) PickScene(i);
	const Cfg d;
	cfg.scene = i;
	cfg.camOn = cfg.screenOn = true;
	cfg.showClock = cfg.showTitle = cfg.showChat = false;
	cfg.baseOff = 0;
	cfg.shape = d.shape; cfg.fillScreen = d.fillScreen;
	for (int k = 0; k < 2; k++) {
		cfg.camX[k] = d.camX[k]; cfg.camY[k] = d.camY[k]; cfg.camS[k] = d.camS[k];
		cfg.frZ[k] = d.frZ[k]; cfg.frX[k] = d.frX[k]; cfg.frY[k] = d.frY[k];
		for (int q = 0; q < 4; q++) cfg.camCut[k][q] = 0;
		for (int e = 0; e < 3; e++) { cfg.elX[e][k] = d.elX[e][k]; cfg.elY[e][k] = d.elY[e][k]; cfg.elS[e][k] = d.elS[e][k]; }
	}
	for (auto &t : cfg.items) if (!SndOnly(t.type)) t.on = false;
	ApplyScene();
	SaveCfg();
	Say(L"Cena de volta ao padrão.");
}
static std::wstring MusicKey(int e)
{
	std::wstring q = cfg.cur >= 0 && cfg.cur < (int)cfg.mine.size() ? L"m" + cfg.mine[cfg.cur].name : std::to_wstring(cfg.tab);
	for (wchar_t &c : q) if (c == L';' || c == L'=' || c == L'/' || c < 32) c = L'_';
	return q + L"/" + std::to_wstring(e) + L"=";
}
static void MusicForget(int e)
{
	const std::wstring tail = L"/" + std::to_wstring(e) + L"=";
	std::wstring out;
	for (size_t i = 0, p; (p = cfg.musW.find(L';', i)) != std::wstring::npos; i = p + 1)
		if (const std::wstring q = cfg.musW.substr(i, p - i + 1); q.find(tail) == std::wstring::npos) out += q;
	cfg.musW = out;
}
static void PastNow(bool before = false);
// O nome da música cresceu ou encolheu: a plaquinha continua no canto em que foi posta.
static void MusicTick()
{
	if (GetCapture()) return;
	for (size_t i = 0; i < cfg.items.size(); i++) {
		const Item &t = cfg.items[i];
		if (t.type != IT_NOW || !t.on || MusicStyle(t.data) != MU_NAME) continue;
		int full, h;
		MusicSize(MU_NAME, full, h);
		const int e = t.id, w = MusicWide(e);
		if (w < 1 || w == full) continue; // ainda não tocou nada
		const std::wstring key = L";" + MusicKey(e), all = L";" + cfg.musW;
		const size_t p = all.find(key);
		const int was = p == std::wstring::npos ? full : min(full, max(1, _wtoi(all.c_str() + p + key.size())));
		if (was == w) continue;
		PastNow(true); // o que a pessoa mudou antes continua dando para desfazer; isto aqui não conta
		if (!MusicStay(e, (float)was)) continue;
		if (p != std::wstring::npos) {
			const size_t end = cfg.musW.find(L';', p);
			cfg.musW.erase(p, end == std::wstring::npos ? end : end + 1 - p);
		}
		cfg.musW += MusicKey(e) + std::to_wstring(w) + L";";
		SaveCfg();
		PastNow();
		return;
	}
}
// Troca o jeito de mostrar a música. Fica no mesmo canto, no tamanho certo do jeito novo, em todas as cenas.
static void MusicPick(int e, int style)
{
	Item *t = ItemOf(e);
	if (!t || MusicStyle(t->data) == style) return;
	int ow, oh, nw, nh;
	MusicSize(MusicStyle(t->data), ow, oh);
	MusicSize(style, nw, nh);
	if (MusicStyle(t->data) == MU_NAME) ow = MusicWide(e);
	MusicForget(e);
	auto fit = [&](float &x, float &y, float &s, int k) {
		const float wh = k ? 9 / 16.f : 16 / 9.f, w0 = min(1.f, s * ow / oh / wh), s1 = min(MusicTall(style, k), wh * nh / nw), w1 = s1 * nw / nh / wh;
		if (x + w0 / 2 > .5f) x += w0 - w1;
		if (y + s / 2 > .5f) y += s - s1;
		x = max(0.f, min(1 - w1, x));
		y = max(0.f, min(1 - s1, y));
		s = s1;
	};
	auto look = [&](MyScene &m) {
		auto v = LookSplit(m.look);
		size_t i = std::find(v.begin(), v.end(), L"#") - v.begin();
		for (i++; i + 14 < v.size(); i += 15) {
			if (_wtoi(v[i].c_str()) != e) continue;
			for (int k = 0; k < 2; k++) {
				float f[3];
				for (int q = 0; q < 3; q++) f[q] = _wtoi(v[i + 1 + k * 7 + q].c_str()) / 1000.f;
				fit(f[0], f[1], f[2], k);
				for (int q = 0; q < 7; q++) v[i + 1 + k * 7 + q] = std::to_wstring(q < 3 ? (int)lroundf(f[q] * 1000) : 0);
			}
			m.look = LookJoin(v);
			return;
		}
	};
	for (auto &m : cfg.pad) look(m);
	for (auto &m : cfg.mine) look(m);
	for (int k = 0; k < 2; k++) {
		fit(t->x[k], t->y[k], t->s[k], k);
		for (float &c : t->cut[k]) c = 0;
	}
	ItemSet(e, MusicFrom(t->data) + (style ? L"|" + std::to_wstring(style) : L""));
	SaveCfg();
}
static void ArtMenuItem(MenuB &b, int e);
static void MenuItem(int e, int k)
{
	Item *t = ItemOf(e);
	if (!t) return;
	if (SndOnly(t->type)) { MenuSnd(e); return; }
	if (IsGuest(*t)) { MenuGuest(e); return; }
	if (LockedMenu([e, on = t->on](MenuB &b) { b.add(b.m, L"Mostrar", [e] { if (Item *q = ItemOf(e)) q->on = !q->on; ApplyScene(); SaveCfg(); Redraw(); }, on); })) return;
	MenuB b;
	MenuPlace(b, e, k);
	int type = t->type;
	static const wchar_t *CH[] = {L"Trocar o endereço", L"Trocar a imagem", L"Trocar o arquivo", L"Mudar o texto", L"Trocar a janela", L"Trocar o monitor", L"Trocar a câmera", L"Procurar o jogo de novo", L"Trocar a pasta", L"Trocar a cor"};
	if (type == IT_TEXT) b.add(b.m, CH[type], [=] { TypeStart(e, k); });
	else if (type < IT_VIS) b.add(b.m, CH[type], [=] { if (page != PG_STUDIO) Go(PG_STUDIO); AddStart(type, e); });
	if (type == IT_WEB) b.add(b.m, L"Abrir a página de novo", [e] { ItemReload(e); });
	if (type == IT_NOW) {
		static const wchar_t *N[] = {L"Barra", L"Disco girando", L"Disco com o nome", L"Só a capa", L"Capa com o nome", L"Só o nome", L"Capa redonda com o tempo"};
		int s = b.sub(L"Jeito de mostrar a música");
		for (int i = 0; i < MU_COUNT; i++) b.add(s, N[i], [=] { MusicPick(e, i); }, MusicStyle(t->data) == i);
	}
	b.add(b.m, t->on ? L"Esconder" : L"Mostrar", [e] { if (Item *q = ItemOf(e)) q->on = !q->on; ApplyScene(); });
	if (type == IT_NOW) {
		int s = b.sub(L"De onde vem a música");
		const std::wstring from = MusicFrom(t->data);
		const int st = MusicStyle(t->data);
		const std::wstring tail = st ? L"|" + std::to_wstring(st) : L"";
		b.add(s, L"Spotify e YouTube", [=] { ItemSet(e, tail); }, from.empty());
		b.add(s, L"Só do Spotify", [=] { ItemSet(e, L"spotify" + tail); }, from == L"spotify");
		b.add(s, L"Qualquer app", [=] { ItemSet(e, L"any" + tail); }, from == L"any");
	}
	if (type == IT_ART) { ArtMenuItem(b, e); b.add(b.m, L"Ajustar", [e] { ArtGo(e); }); }
	if (type == IT_PLUG) b.add(b.m, L"Ajustar", [e] { FxOpen(e); fxView = 2; fxI = -1; fxP = FiltProps(e, -1); });
	b.add(b.m, L"Filtros", [e] { FxOpen(e); });
	b.add(b.m, L"Mudar o nome", [e] { Rename(e); });
	b.add(b.m, L"Remover da cena", [e] { ItemLeave(e); });
	if (ItemElse(e)) b.add(b.m, L"Remover de todas as cenas", [e] { ItemRemove(e); Say(L"Removido de todas as cenas."); });
	b.show();
}
static void ArtMenuCam(MenuB &b);
static void ArtMenuItem(MenuB &b, int e);
static void MenuCam(int k)
{
	if (LockedMenu([](MenuB &b) { b.add(b.m, CamShown() ? L"Esconder a webcam" : L"Mostrar a webcam", CamToggle); })) return;
	MenuB b;
	MenuPlace(b, 0, k);
	ArtMenuCam(b);
	int f = b.sub(L"Formato");
	for (auto &q : SHAPES) b.live(f, q.name, [i = q.id] { cfg.shape = i; ApplyScene(); }, [i = q.id] { return cfg.shape == i; });
	int q = b.sub(L"Filtros");
	for (int i = 0; i < 12; i++) b.live(q, LOOKS[i].name, [i] { LookSet(i); }, [i] { return LookOn(i); });
	b.live(q, L"Melhorar para 4K", [] { CamBetter(); }, [] { return cfg.cam4k; });
	b.live(q, L"Espelhar", [] { cfg.mirror = !cfg.mirror; ApplyScene(); }, [] { return cfg.mirror; });
	b.live(q, L"Tirar fundo verde", [] { cfg.green = !cfg.green; ApplyFilters(); }, [] { return cfg.green; });
	b.add(q, L"Ajustar do meu jeito", [] { camTab = 1; Go(PG_CAM); });
	b.add(q, L"Filtros do OBS", [] { FxOpen(0); });
	int fu = b.sub(L"Fundo");
	const wchar_t *fn[] = {L"Normal", L"Desfocado", L"Recortado"};
	for (int i = 0; i < 3; i++) b.live(fu, fn[i], [i] { BackSet(i); }, [i] { return cfg.bgMode == i; });
	int d = b.sub(L"Trocar câmera");
	for (auto &v : Devices(0)) {
		std::wstring id = v.id;
		b.add(d, v.name, [id] { cfg.camId = id; ApplyCamera(); if (!CamShown()) CamToggle(); }, cfg.camId == id);
	}
	b.line();
	b.add(b.m, cfg.scene == 1 ? L"Voltar para o jogo" : L"Webcam na tela inteira", [] { cfg.scene = cfg.scene == 1 ? 0 : 1; cfg.camOn = true; ApplyScene(); SaveCfg(); Redraw(); });
	if (cfg.scene == 1 || (k == 1 && SplitOn())) b.add(b.m, L"Enquadrar a webcam", [k] { frK = k; FrameStart(); });
	b.add(b.m, CamShown() ? L"Esconder a webcam" : L"Mostrar a webcam", CamToggle);
	b.add(b.m, L"Mais ajustes", [] { Go(PG_CAM); });
	b.add(b.m, L"Remover da cena", [] { BaseLeave(0); });
	b.show();
}
// Os jogos que a Twitch achou, logo embaixo do campo.
static void GameMenu(const TwJob &j)
{
	MenuB b;
	for (auto &g : j.found) b.add(b.m, g.second, [g, only = j.only] { TwJob q; q.kind = TW_SEND; q.only = only; q.gameId = g.first; q.game = g.second; TwDo(q); });
	POINT at{Px(gameR.X), Px(gameR.GetBottom() + 4)};
	ClientToScreen(wnd, &at);
	if (at.x >= 0) menuAt = at;
	b.show();
}
static const wchar_t *TransName() { return TRANS[cfg.trans]; }
static void MenuTrans()
{
	MenuB b;
	b.head(L"Transições");
	for (int i = 0; i < TROCA_N; i++) b.add(b.m, TRANS[i], [i] { TransSet(i); SaveCfg(); }, cfg.trans == i);
	b.line();
	b.add(b.m, L"Mais ajustes", [] { confTab = 10; Go(PG_CONF); });
	b.show();
}
// Um clique na webcam da prévia em pé: só o jeito de montar.
static void MenuStand()
{
	if (NvShut()) return;
	MenuB b;
	b.head(L"Versão vertical");
	MenuStands(b);
	MenuSpot(b, 0, 1);
	b.line();
	b.add(b.m, L"Enquadrar", [] { frK = 1; FrameStart(); });
	b.add(b.m, L"Mais ajustes", [] { Go(PG_CAM); });
	b.show();
}
// A imagem da tela numa versão: tamanho, lugar e enquadramento.
static void ShotMove(int k, float dx, float dy, bool mid)
{
	frPart = 1;
	float ax = 3, ay = 3;
	if (!FrSplit(k)) ScreenSpare(k, ax, ay);
	FrX(k) = mid ? 0 : min(ax, max(-ax, FrX(k) + dx));
	FrY(k) = mid ? 0 : min(ay, max(-ay, FrY(k) + dy));
	ApplyScene();
}
static void MenuShot(MenuB &b, int k)
{
	b.head(k ? L"Versão vertical" : L"Versão horizontal");
	if (k) MenuStands(b);
	const bool on = cfg.screenOn && cfg.scene != 1 && !ElFixed(E_SHOT, k);
	int t = b.sub(L"Tamanho"), c = b.sub(L"Posição");
	b.add(t, L"Maior", [k] { frPart = 1; FrameZoom(k, 1.1f); }, false, on, true);
	b.add(t, L"Menor", [k] { frPart = 1; FrameZoom(k, 1 / 1.1f); }, false, on, true);
	if (k && !FrSplit(k)) {
		const int fit = ShotFit(k);
		b.line(t);
		b.add(t, L"Ver tudo", [k, fit] { cfg.frZ[k] = fit; cfg.frX[k] = cfg.frY[k] = 0; ApplyScene(); }, cfg.frZ[k] == fit, on);
		b.add(t, L"Preencher sem faixas", [k] { cfg.frZ[k] = 100; cfg.frX[k] = cfg.frY[k] = 0; ApplyScene(); }, cfg.frZ[k] == 100, on);
	}
	b.add(c, L"Centro", [k] { ShotMove(k, 0, 0, true); }, false, on, true);
	b.line(c);
	b.add(c, L"Para cima", [k] { ShotMove(k, 0, -.05f, false); }, false, on, true);
	b.add(c, L"Para baixo", [k] { ShotMove(k, 0, .05f, false); }, false, on, true);
	b.add(c, L"Para a esquerda", [k] { ShotMove(k, -.05f, 0, false); }, false, on, true);
	b.add(c, L"Para a direita", [k] { ShotMove(k, .05f, 0, false); }, false, on, true);
	b.add(b.m, L"Enquadrar a tela", [k] { frK = k; FrameStart(); }, false, cfg.scene != 1);
}
static void MenuScreen(int k)
{
	if (LockedMenu([](MenuB &b) {
		b.add(b.m, L"Modo estúdio", [] { TwoSet(!cfg.two); }, cfg.two);
		if (cfg.two) b.add(b.m, L"Transição", Take);
		b.add(b.m, cfg.screenOn ? L"Esconder a tela" : L"Mostrar a tela", [] { cfg.screenOn = !cfg.screenOn; ApplyScene(); SaveCfg(); });
		b.add(b.m, CamShown() ? L"Esconder a webcam" : L"Mostrar a webcam", CamToggle);
	})) return;
	MenuB b;
	b.add(b.m, L"Modo estúdio", [] { TwoSet(!cfg.two); }, cfg.two);
	if (cfg.two) b.add(b.m, L"Transição", Take);
	// Só a versão que está na tela; no Completo, as duas, com a clicada primeiro.
	k = k < 0 ? cfg.view == 1 : k;
	for (int v : {k, 1 - k}) if (Seen(v)) MenuShot(b, v);
	b.line();
	LockItems(b, b.sub(L"Trancar no lugar"), E_SHOT);
	ZoomItems(b, b.sub(L"Zoom da prévia"), k);
	if (cfg.view == 2) b.head(L"Nas duas versões"); else b.line();
	int m = b.sub(L"Mostrar um monitor"), w = b.sub(L"Mostrar uma janela");
	auto pick = [](int what, std::wstring id) {
		if (what == 2) cfg.monId = id;
		cfg.winId = what == 3 ? id : L"";
		cfg.screenOn = true;
		ApplyMonitor();
	};
	for (int k : {2, 3}) {
		int n = 0;
		for (auto &v : Devices(k)) {
			if (++n > 12) { b.add(w, L"Ver todas", [] { Go(PG_STUDIO); SrcOpen(1, false); }); break; }
			std::wstring id = v.id;
			b.add(k == 2 ? m : w, v.name.substr(0, 60), [=] { pick(k, id); }, k == 2 ? cfg.winId.empty() && cfg.monId == id : cfg.winId == id);
		}
	}
	b.line();
	if (Seen(0)) b.add(b.m, L"Preencher a tela, sem faixas pretas", [] { cfg.fillScreen = !cfg.fillScreen; ApplyScene(); }, cfg.fillScreen);
	b.add(b.m, L"Esconder o Belero Stream da live", [] { HideApp(!cfg.hideApp); }, cfg.hideApp);
	b.add(b.m, L"Desfocar as prévias", SoftFlip, cfg.preSoft, !cfg.hideApp);
	b.add(b.m, L"Mostrar o mouse", [] { cfg.cursor = !cfg.cursor; ApplyMonitor(); }, cfg.cursor);
	b.add(b.m, cfg.screenOn ? L"Esconder a tela" : L"Mostrar a tela", [] { cfg.screenOn = !cfg.screenOn; ApplyScene(); });
	b.line();
	b.add(b.m, CamShown() ? L"Esconder a webcam" : L"Mostrar a webcam", CamToggle);
	b.add(b.m, L"Filtros da tela", [] { FxOpen(-3); });
	b.add(b.m, L"Mais ajustes", [] { SrcOpen(1, false); });
	b.add(b.m, L"Remover da cena", [] { BaseLeave(4); });
	b.show();
}
static void DeckNew(int at);
static void MenuFrom(MenuB &b)
{
	int d = b.sub(L"De onde vem o som do PC");
	for (auto &v : Devices(4)) {
		std::wstring id = v.id;
		b.add(d, v.name, [id] { cfg.deskId = id; ApplyAudio(); }, cfg.deskId == id || (cfg.deskId.empty() && id == L"default"));
	}
}
static void SepToggle()
{
	if (Falta(L"Separar o som de cada programa")) return;
	cfg.sepSnd = !cfg.sepSnd;
	ApplyAudio();
	SaveCfg();
	Say(cfg.sepSnd ? L"Cada programa agora tem o seu volume." : L"O som do PC sai todo junto.");
}
static void MenuAppSnd(int e)
{
	bool *on = SndOn(e);
	if (!on) return;
	if (LockedMenu([e, on](MenuB &b) { b.add(b.m, L"Ligado", [e] { SndMute(e); }, *on); })) return;
	MenuB b;
	b.add(b.m, L"Ligado", [e] { SndMute(e); }, *on);
	if (AppSnd *a = AppOf(e)) {
		const bool mus = a->mus < 0 ? MusicApp(a->exe) : a->mus != 0;
		b.add(b.m, L"Este som é música", [x = a->exe, mus] { for (auto &q : cfg.apps) if (q.exe == x) q.mus = !mus; ApplyAudio(); SaveCfg(); MusSaid(!mus); }, mus);
	}
	b.add(b.m, L"Esconder do painel", [e] { SndHide(e); });
	b.line();
	b.add(b.m, L"Separar o som de cada programa", SepToggle, cfg.sepSnd);
	b.show();
}
static const wchar_t *VOZES[VOZ_COUNT] = {L"Sem efeito", L"Voz de locutor", L"Voz grossa", L"Voz fina", L"Monstro", L"Robô", L"Rádio antigo", L"Caverna", L"Alienígena"};
static void VozList(MenuB &b, int to, int e)
{
	const SndOpt *o = SndOf(e);
	if (o) for (int i = 0; i < VOZ_COUNT; i++) b.live(to, VOZES[i], [e, i] { if (SndOpt *q = SndOf(e)) { q->voz = i; SndApply(e); } }, [e, i] { const SndOpt *q = SndOf(e); return q && q->voz == i; });
}
std::wstring VozName() { return Tr(L"Efeito de voz") + (cfg.so[0].voz ? L": " + Tr(VOZES[cfg.so[0].voz]) : L""); }
static void MenuVoz(int e)
{
	MenuB b;
	VozList(b, b.m, e);
	b.line();
	if (SndOf(e)) b.add(b.m, L"Ouvir no meu fone", [e] { SndOpt *q = SndOf(e); q->hear = !q->hear; SndApply(e); SaveCfg(); Redraw(); }, SndOf(e)->hear, true, true);
	b.L[0].back().now = [e] { const SndOpt *q = SndOf(e); return q && q->hear; };
	b.show();
}
// Os ajustes de uma entrada de som, iguais para o microfone e para os instrumentos.
static void SndMenu(MenuB &b, int e)
{
	SndOpt *o = SndOf(e);
	if (!o) return;
	Item *t = ItemOf(e);
	const bool in = e == -1 || (t && t->type == IT_MICX);
	auto set = [e](auto f) { return [e, f] { if (SndOpt *q = SndOf(e)) { f(*q); SndApply(e); SaveCfg(); Redraw(); } }; };
	if (in) {
		int m = b.sub(L"Entrada da interface");
		static const wchar_t *N[] = {L"As duas, em estéreo", L"Só a entrada 1", L"Só a entrada 2", L"Juntar em mono"};
		for (int i = 0; i < 4; i++) b.add(m, N[i], set([i](SndOpt &q) { q.ch = i; }), o->ch == i);
		if (!t || !t->so.kind) VozList(b, b.sub(L"Efeito de voz"), e);
		else {
		m = b.sub(L"Efeito de guitarra");
		static const wchar_t *P[] = {L"Sem efeito", L"Limpo com eco", L"Rock leve", L"Distorção pesada", L"Solo"};
		for (int i = 0; i < 5; i++) b.live(m, P[i], set([i](SndOpt &q) { q.amp = i; }), [e, i] { const SndOpt *q = SndOf(e); return q && q->amp == i; });
		}
	}
	int l = b.sub(L"Lado do som");
	static const wchar_t *S[] = {L"Esquerda", L"Meio para a esquerda", L"Centro", L"Meio para a direita", L"Direita"};
	for (int i = 0; i < 5; i++) b.add(l, S[i], set([i](SndOpt &q) { q.pan = i * 25; }), o->pan == i * 25);
	int d = b.sub(L"Atrasar o som");
	for (int v : {0, 20, 40, 60, 80, 100, 150, 200, 300, 500}) b.add(d, v ? std::to_wstring(v) + L" ms" : L"Nada", set([v](SndOpt &q) { q.late = v; }), o->late == v);
	if (e != -2) b.add(b.m, L"Ouvir no meu fone", set([](SndOpt &q) { q.hear = !q.hear; }), o->hear);
}
static void MenuSound(bool isMic)
{
	if (LockedMenu([isMic](MenuB &b) { bool &on = isMic ? cfg.micOn : cfg.deskOn; b.add(b.m, L"Ligado", [&on] { on = !on; ApplyAudio(); SaveCfg(); }, on); })) return;
	MenuB b;
	bool &on = isMic ? cfg.micOn : cfg.deskOn;
	b.add(b.m, L"Ligado", [&on] { on = !on; ApplyAudio(); }, on);
	if (isMic) {
		int d = b.sub(L"Trocar microfone");
		for (auto &v : Devices(1)) {
			std::wstring id = v.id;
			b.add(d, v.name, [id] { cfg.micId = id; ApplyAudio(); }, cfg.micId == id);
		}
		b.add(b.m, L"Tirar ruído", [] { cfg.denoise = !cfg.denoise; ApplyAudio(); }, cfg.denoise);
	} else { MenuFrom(b); b.add(b.m, L"Separar o som de cada programa", SepToggle, cfg.sepSnd); }
	b.add(b.m, L"Abaixar o som do PC quando falo", [] { cfg.duck = !cfg.duck; ApplyAudio(); }, cfg.duck);
	SndMenu(b, isMic ? -1 : -2);
	b.line();
	b.add(b.m, L"Filtros", [isMic] { if (Away()) OpenApp(); FxOpen(isMic ? -1 : -2); });
	b.add(b.m, L"Esconder do painel", [isMic] { SndHide(isMic ? -1 : -2); });
	b.add(b.m, L"Mais ajustes", [] { if (Away()) OpenApp(); Go(PG_SOUND); });
	b.show();
}

static void FxList(int i)
{
	MenuB b;
	for (size_t k = 0; k < fxP[i].opts.size(); k++) b.add(b.m, fxP[i].opts[k], [i, k] { FxSet(i, (double)k); }, (int)k == fxP[i].sel);
	b.show();
}
static void PlatAddMenu()
{
	MenuB b;
	for (int i = 0; i < P_COUNT; i++) if (!PlatSee(i)) b.add(b.m, PLAT[i], [i] { PlatOut(i, false); if (cfg.platHide[i]) return; platNew[i] = true; if (cfg.lean && !cfg.plat[i]) PlatToggle(i); platAsk = -1; if (page == PG_STUDIO) platCfg = i; Redraw(); });
	b.show();
}
static void MenuPlat(int i)
{
	MenuB b;
	b.add(b.m, L"Mandar a live para cá", [i] { PlatToggle(i); }, cfg.plat[i]);
	b.add(b.m, L"Configurar", [i] { if (!PanOn(3) && !tallOn) { Go(PG_LIVE); return; } if (page != PG_STUDIO) Go(PG_STUDIO); platCfg = i; });
	b.add(b.m, L"O que precisa para fazer live", [i] { platAsk = i; PlatShow(i); });
	if (i != P_OTHER) b.add(b.m, i > P_FACE ? L"Abrir o site" : L"Pegar minha chave", [i] { GrabKey(i); });
	if (PanOn(2) && i != P_OTHER) b.add(b.m, L"Título e jogo", [i] { TitleOpen(i); });
	if (i != P_OTHER) b.add(b.m, L"Trocar o título no site", [i] {
		TitleSite(i);
	});
	b.add(b.m, L"Tirar da lista", [i] { PlatOut(i, true); });
	if (i <= P_YOUTUBE) b.add(b.m, NoMusName(i), [i] { NoMusSet(i); }, NoMus(i), !EncoderBusy());
	if (i == P_TWITCH) b.add(b.m, L"Testar sem aparecer", [] { liveTest = !liveTest; Say(liveTest ? L"Teste ligado: só a Twitch recebe, e ninguém vê." : L"Teste desligado: a próxima live é de verdade."); }, liveTest, !AnyLive());
	b.line();
	b.add(b.m, L"Conferir tudo antes da live", CkOpen, false, !AnyLive());
	b.add(b.m, L"Qualidade e atraso", [] { Go(PG_LIVE); });
	b.show();
}
static void MenuRec()
{
	MenuB b;
	b.add(b.m, OutState(O_REC) ? L"Parar a gravação" : L"Gravar", ToggleRec);
	b.add(b.m, L"Abrir a pasta dos vídeos", [] { OpenDir(RecDir()); });
	int q = b.sub(L"Qualidade da gravação");
	const wchar_t *n[] = {L"Leve", L"Equilibrado", L"Máximo", L"Personalizado"};
	for (int i = 0; i < 4; i++) b.add(q, n[i], [i] { cfg.recQ = i; if (!i) cfg.rRes = 0; }, cfg.recQ == i, !Busy() && !cfg.ultra);
	int z = b.sub(L"Resolução");
	const wchar_t *rn[] = {L"1080p", L"1440p", L"4K"};
	for (int i = 0; i < 3; i++) b.add(z, rn[i], [i] { cfg.rRes = i; if (i && !cfg.recQ) cfg.recQ = 1; Say(i == 2 ? L"Gravação em 4K." : L"Resolução da gravação trocada."); }, cfg.rRes == i, !Busy() && !cfg.ultra);
	b.show();
}
static void ScenesReady(MenuB &b, int to)
{
	for (int i = 0; i < 4; i++) { const bool on = !(cfg.scHide >> i & 1); b.add(to, SceneName(i), [i, on] { SceneShow(i, !on); }, on); }
}
static void MenuScenesBack()
{
	if (NvShut()) return;
	MenuB b;
	b.head(L"Cenas prontas");
	ScenesReady(b, b.m);
	b.show();
}
static void MenuScene(int i)
{
	if (LockedMenu([i](MenuB &b) { b.add(b.m, L"Mostrar esta cena", [i] { PickScene(i); }, SceneCur() == i); })) return;
	MenuB b;
	b.add(b.m, L"Mostrar esta cena", [i] { PickScene(i); }, SceneCur() == i);
	if (SceneCan(i, -1)) b.add(b.m, L"Mover para cima", [i] { SceneStep(i, -1); });
	if (SceneCan(i, 1)) b.add(b.m, L"Mover para baixo", [i] { SceneStep(i, 1); });
	{
		const int g = b.sub(L"Agrupar com"), f = SceneFold(i);
		for (int o : SceneSeq()) if (o != i) { const bool in = f && SceneFold(o) == f; b.add(g, SceneName(o), [i, o, in, f] { if (in) SceneDrop(o, -f, 2, false); else SceneDrop(i, SceneFold(o) ? -SceneFold(o) : o, 3, false); }, in); }
		if (f) b.add(b.m, L"Tirar do grupo", [i, f] { SceneDrop(i, -f, 2, false); });
	}
	if (i != 3) b.add(b.m, L"Trancar a cena", [i] { cfg.lockS ^= 1 << i; Say(SceneShut(i) ? L"Trancado no lugar." : L"Solto para mover."); }, SceneShut(i));
	{
		b.add(b.m, L"Esconder tudo", [i] { SceneHide(i); }, SceneBare(i));
		if (i == SceneCur()) {
			int m = -1;
			for (auto &t : cfg.items) if (t.out && !t.on && !SndOnly(t.type)) {
				if (m < 0) m = b.sub(L"Trazer de outra cena");
				b.add(m, t.name.substr(0, 60), [id = t.id] { if (Item *q = ItemOf(id)) { q->on = true; q->out = false; ApplyScene(); SaveCfg(); Redraw(); } });
			}
		}
	}
	if (i < 4) b.add(b.m, L"Mudar o nome", [i] { NameStart(200 + i, Tr(SceneName(i))); });
	if (i < 3) b.add(b.m, L"Voltar ao padrão", [i] { SceneFresh(i); });
	if (i < 4) b.add(b.m, L"Ocultar esta cena", [i] { SceneShow(i, false); });
	if (i >= 4) {
		int k = i - 4;
		if (k >= (int)cfg.mine.size()) return;
		b.add(b.m, L"Mudar o nome", [k] { NameStart(k, cfg.mine[k].name); });
		b.add(b.m, L"Remover a cena", [k] { DropScene(k); });
		b.line();
		ScenesReady(b, b.sub(L"Cenas prontas"));
		b.show();
		return;
	}
	ScenesReady(b, b.sub(L"Cenas prontas"));
	b.line();
	if (i >= 3) {
		b.add(b.m, L"Minha tela rolando atrás", [] { cfg.pauseScreen = true; ApplyScene(); Say(L"Sua tela aparece atrás da frase."); }, cfg.pauseScreen);
		b.add(b.m, L"Fundo liso, sem a minha tela", [] { cfg.pauseScreen = false; ApplyScene(); Say(L"Sua tela não aparece nas cenas de espera."); }, !cfg.pauseScreen);
		b.add(b.m, L"Microfone mudo", [] { cfg.pauseMute = !cfg.pauseMute; ApplyAudio(); }, cfg.pauseMute);
		b.add(b.m, L"Escrever a frase", [] { Go(PG_PAUSE); });
	} else {
		if (i != 1) b.add(b.m, L"Escolher a tela", [] { SrcOpen(1, false); });
		if (i != 2) b.add(b.m, L"Escolher a webcam", [] { SrcOpen(2, false); });
	}
	b.show();
}
// Música, outro microfone, o som de um app só ou outra saída.
static void SndAdd(int type, const std::wstring &name, const std::wstring &data)
{
	addType = type;
	addId = -1;
	AddDone(name, data);
}
// Numa interface de áudio, cada tomada é um lado do som: pergunta em qual o instrumento está.
static void InAdd(const std::wstring &name, const Dev &d)
{
	const size_t n = cfg.items.size();
	SndAdd(IT_MICX, name, d.id);
	if (cfg.items.size() <= n) return;
	const int e = cfg.items.back().id;
	cfg.items.back().so.kind = 1;
	SaveCfg();
	MenuB b;
	b.head(L"Onde está ligado?");
	static const wchar_t *N[] = {L"As duas, em estéreo", L"Entrada 1", L"Entrada 2"};
	for (int i : {1, 2, 0}) b.add(b.m, N[i], [e, i] { if (SndOpt *q = SndOf(e)) { q->ch = i; SndApply(e); SaveCfg(); } });
	b.show();
}
static void MenuAddPlug()
{
	if (NvShut()) return;
	MenuB b;
	for (auto &k : PlugKinds()) b.add(b.m, k.name, [k] {
		addType = IT_PLUG;
		addId = -1;
		size_t n = cfg.items.size();
		AddDone(k.name, W(k.id));
		if (cfg.items.size() > n) { FxOpen(cfg.items.back().id); fxView = 2; fxI = -1; fxP = FiltProps(fxT, -1); }
	});
	b.show();
}
// Tudo o que a pessoa tirou do painel de som, com o jeito de voltar.
static std::vector<std::pair<std::wstring, std::function<void()>>> SndLost()
{
	std::vector<std::pair<std::wstring, std::function<void()>>> v;
	if (cfg.hideMic) v.push_back({L"o microfone", [] { cfg.hideMic = false; }});
	if (cfg.hidePc) v.push_back({L"o som do PC", [] { cfg.hidePc = false; }});
	if (AppsOn()) {
		if (cfg.winHide) v.push_back({TrOut(L"Sons do Windows"), [] { cfg.winHide = false; }});
		for (auto &p : cfg.apps) if (p.hide) v.push_back({p.name, [x = p.exe] { for (auto &a : cfg.apps) if (a.exe == x) a.hide = false; }});
	}
	for (auto &t : cfg.items) if (ItSound(t.type) && t.hide) { int e = t.id; v.push_back({t.name, [e] { if (Item *q = ItemOf(e)) q->hide = false; }}); }
	return v;
}
static void MenuSndBack()
{
	if (NvShut()) return;
	auto v = SndLost();
	if (v.empty()) return;
	MenuB b;
	if (v.size() > 1) { b.add(b.m, L"Mostrar todos", [v] { for (auto &q : v) q.second(); SaveCfg(); Redraw(); }); b.line(); }
	for (auto &q : v) b.add(b.m, L"Mostrar " + q.first, [f = q.second] { f(); SaveCfg(); Redraw(); });
	b.show();
}
static void MenuAddSound()
{
	if (NvShut()) return;
	MenuB b;
	b.add(b.m, L"Música ou efeito", [] { AddStart(IT_MUSIC); });
	int m = AppsOn() ? b.m : b.sub(L"Som de um app"), n = b.sub(L"Outro microfone");
	static const wchar_t *INS[] = {L"Guitarra", L"Violão", L"Baixo", L"Teclado", L"Bateria", L"Outro instrumento"};
	int ins[6];
	for (int i = 0; i < 6; i++) ins[i] = b.sub(INS[i]);
	int o = b.sub(L"Outra saída de som");
	std::set<std::wstring> seen;
	if (!AppsOn()) for (auto &v : Devices(3)) { // separado sozinho: não precisa escolher
		// "título:classe:programa.exe": um item por programa.
		size_t p = v.id.rfind(L':');
		std::wstring exe = p == std::wstring::npos ? v.name : v.id.substr(p + 1), id = v.id;
		if (exe.size() > 4 && _wcsicmp(exe.c_str() + exe.size() - 4, L".exe") == 0) exe.resize(exe.size() - 4);
		if (exe.empty() || !seen.insert(exe).second || seen.size() > 16) continue;
		exe[0] = towupper(exe[0]);
		b.add(m, exe, [=] { SndAdd(IT_APPSND, exe, id); });
	}
	for (auto &v : Devices(1)) {
		Dev d = v;
		b.add(n, d.name, [d] { SndAdd(IT_MICX, d.name, d.id); });
		for (int i = 0; i < 6; i++) b.add(ins[i], d.name, [d, i] { InAdd(i == 5 ? Tr(L"Instrumento") : Tr(INS[i]), d); });
	}
	for (auto &v : Devices(4)) { Dev d = v; b.add(o, d.name, [d] { SndAdd(IT_OUT, d.name, d.id); }); }
	bool line = false;
	auto back = [&](const std::wstring &t, std::function<void()> f) { if (!line) { b.line(); line = true; } b.add(b.m, L"Mostrar " + t, f); };
	for (auto &q : SndLost()) back(q.first, q.second);
	b.line();
	b.add(b.m, L"Separar o som de cada programa", SepToggle, cfg.sepSnd);
	b.show();
}
static void MenuSnd(int e)
{
	Item *t = ItemOf(e);
	if (!t) return;
	if (LockedMenu([e, on = t->on](MenuB &b) { b.add(b.m, L"Ligado", [e] { SndMute(e); }, on); })) return;
	MenuB b;
	b.add(b.m, L"Ligado", [e] { SndMute(e); }, t->on);
	b.add(b.m, L"Mudar o nome", [e] { Rename(e); });
	if (t->type == IT_MICX || t->type == IT_OUT) { // veio do estúdio de outro PC, ou o aparelho mudou: escolhe outro sem refazer o cartão
		const bool in = t->type == IT_MICX;
		int d = b.sub(in ? L"Trocar microfone" : L"Outra saída de som");
		for (auto &v : Devices(in ? 1 : 4)) { std::wstring id = v.id; b.add(d, v.name, [e, id] { ItemSet(e, id); ApplyAudio(); SaveCfg(); }, t->data == id); }
	}
	SndMenu(b, e);
	const bool mus = ItMusic(*t);
	b.add(b.m, L"Este som é música", [e, mus] { if (Item *q = ItemOf(e)) q->mus = !mus; ApplyAudio(); SaveCfg(); MusSaid(!mus); }, mus);
	b.line();
	b.add(b.m, L"Filtros", [e] { FxOpen(e); });
	b.add(b.m, L"Esconder do painel", [e] { SndHide(e); });
	b.add(b.m, L"Remover", [e] { ItemRemove(e); Say(L"Som removido."); });
	b.show();
}
static std::wstring dyeHere = L"fundo"; // o que está debaixo do mouse
static void DyeMenu(MenuB &b, const std::wstring &k)
{
	const int c = b.sub(L"Cor do bloco");
	if (k != L"fundo" || !MyAt(cfg.blend)) { // o fundo de um tema da pessoa já é a cor do tema
		b.live(c, L"Cor do tema", [k] { DyeSet(k, -1); }, [k] { const MyLook *t = MyAt(cfg.blend); return t ? !t->s[cfg.blend & 1].dye.count(k) : DyeOf(k) < 0; });
		b.line(c);
	}
	for (auto &q : SWATCH) b.live(c, q.name, [k, n = (int)q.c] { DyeSet(k, n); }, [k, n = (int)q.c] { return DyeOf(k) == n; });
	b.line(c);
	b.add(c, L"Escolher a cor", [k] { DyeOpen(k); });
}
static void SizeMenu(MenuB &b, int p)
{
	if (p == P_PREV || p == P_NAV || p < 0) return;
	const int m = b.sub(L"Tamanho do bloco");
	auto at = [&](const wchar_t *t, int v) { b.live(m, t, [p, v] { PanZSet(p, v); }, [p, v] { return PanZ(p) == v; }); };
	at(L"Bem pequeno", 60); at(L"Pequeno", 80); at(L"Normal", 100); at(L"Grande", 120);
}
static void UiMenu(MenuB &b)
{
	const int m = b.sub(L"Tamanho da interface");
	for (int v : {60, 70, 80, 90, 100, 110, 125}) b.live(m, std::to_wstring(v) + L"%", [v] { UiSet(v); }, [v] { return cfg.ui == v; });
}
static void FreeItems(MenuB &b, int p)
{
	if (p == P_SCN) SizeMenu(b, p);
	b.line();
	b.add(b.m, L"Trazer para a frente", [p] { FreeTop(p); SaveCfg(); });
	b.add(b.m, L"Mandar para trás", [p] { FreeTop(p, false); SaveCfg(); });
	b.add(b.m, L"Trancar no lugar", [] { cfg.freeLock = !cfg.freeLock; SaveCfg(); Redraw(); }, cfg.freeLock);
	b.add(b.m, L"Modo livre", [] { FreeSet(false); }, true);
}
static void MenuPanel(int s)
{
	if (Novo()) { NvMenu(s); return; }
	const int p = s;
	MenuB b;
	if (p == 1) b.add(b.m, L"Adicionar som", MenuAddSound);
	else if (p == 0) {
		b.add(b.m, L"Adicionar à cena", [] { if (picker != 3) OpenPicker(3); });
		b.add(b.m, L"Escolher a tela", [] { SrcOpen(1, false); });
		b.add(b.m, L"Escolher a webcam", [] { SrcOpen(2, false); });
	} else if (p == 2) {
		b.add(b.m, L"Mostrar o título na live", [] { cfg.showTitle = !cfg.showTitle; ApplyScene(); }, cfg.showTitle);
		b.add(b.m, L"Ajustar a qualidade", [] { Go(PG_LIVE); });
	} else if (p == 3) {
		b.add(b.m, L"Configurar as plataformas", [] { Go(PG_LIVE); });
		b.add(b.m, L"Abrir a pasta dos vídeos", [] { OpenDir(RecDir()); });
	} else if (p >= HOST0) {
		b.add(b.m, L"Abrir a página inteira", [p] { SecGo(SecOf(p)); });
	} else {
		b.add(b.m, L"Mostrar o chat na live", [] { cfg.showChat = !cfg.showChat; ApplyScene(); }, cfg.showChat);
	}
	DyeMenu(b, PKey(p));
	SizeMenu(b, p);
	if (slotOn) b.add(b.m, L"Recolher", [s] { FoldSet(FoldBit(s)); });
	if (s == 4) b.add(b.m, L"Bot do chat", BotGo);
	b.add(b.m, L"Tirar da home", [s] { PanDrop(s); });
	b.add(b.m, L"Adicionar painel", MenuAddPan);
	if (freeOn) { FreeItems(b, p); b.show(); return; }
	if (tallOn) {
		int q = b.sub(L"Trocar de lugar com");
		for (int k = 0; k < PAN_N; k++) if (k != s && PanOn(k)) b.add(q, PanName(k), [s, k] { SlotSwap(s, k); });
		const int mv = b.sub(L"Mover");
		b.add(mv, L"Para cima", [s] { TallShift(s, -1); });
		b.add(mv, L"Para baixo", [s] { TallShift(s, 1); });
	}
	if (!slotOn) { b.show(); return; }
	int q = b.sub(L"Trocar de lugar com");
	for (int k = 0; k < PAN_N; k++) if (k != s && PanOn(k)) b.add(q, PanName(k), [s, k] { SlotSwap(s, k); });
	int mv = b.sub(L"Mover");
	b.add(mv, L"Esquerda", [s] { SlotMove(s, EDGE, 1); });
	b.add(mv, L"Embaixo", [s] { SlotMove(s, EDGE, 4); });
	b.add(mv, L"Direita", [s] { SlotMove(s, EDGE, 3); });
	if (s != 1 && PanOn(1)) b.add(mv, L"Ao lado do som", [s] { SlotMove(s, 1, 3); });
	b.show();
}
static void TrayToggle();
static void UseToggle() { cfg.use ^= 1; if (!(cfg.use & 62)) cfg.use |= 62; SaveCfg(); Redraw(); }
static void MenuUse()
{
	MenuB b;
	b.head(L"Consumo do PC");
	if (useHid) {
		static std::wstring all[3];
		for (auto &q : all) q.clear();
		size_t n = 0;
		for (auto &c : UseCells()) { auto &q = all[min<size_t>(2, n++ / 2)]; q += (q.empty() ? L"" : L",  ") + Tr(c.t) + L" " + c.v; }
		for (auto &q : all) if (!q.empty()) b.head(q.c_str());
	}
	auto bit = [&](const wchar_t *t, int m) { b.add(b.m, t, [m] { cfg.use ^= m; if (cfg.use & 62) cfg.use |= 1; else cfg.use = 62; SaveCfg(); Redraw(); }, (cfg.use & m) != 0, true, true); };
	bit(L"CPU", 2);
	bit(L"Placa de vídeo", 4);
	bit(L"Memória", 8);
	bit(L"Quadros", 16);
	bit(L"Internet", 32);
	if (NetMs() >= 0) {
		static std::wstring h[2];
		float up = 0, down = 0;
		NetUse(up, down);
		const int ms = NetMs(), fa = NetFails();
		h[0] = Tr(L"Baixando") + L" " + Mbps(down) + L", " + Tr(L"Enviando") + L" " + Mbps(up);
		h[1] = Tr(L"Internet") + L": " + Tr(fa >= 2 || ms >= 250 ? L"Ruim" : fa || ms >= 120 ? L"Regular" : L"Boa") + L", " + std::to_wstring(ms) + L" ms";
		b.head(h[0].c_str());
		b.head(h[1].c_str());
	}
	b.line();
	b.add(b.m, L"PC inteiro", [] { cfg.useApp = false; SaveCfg(); Redraw(); }, !cfg.useApp);
	b.add(b.m, L"Só o Belero Stream", [] { cfg.useApp = true; SaveCfg(); Redraw(); }, cfg.useApp);
	if (!IsIconic(wnd)) { b.line(); b.add(b.m, L"Mostrar o consumo", UseToggle, (cfg.use & 1) != 0); }
	b.show();
}
static void MenuView()
{
	MenuB b;
	const auto v = ViewPlats();
	b.head((Tr(L"Pessoas na live") + L": " + ViewText(ViewAll(v))).c_str());
	bool miss = false;
	for (int p : v) { b.head((std::wstring(PLAT[p]) + L": " + ViewText(ViewOf(p))).c_str()); miss |= p <= P_YOUTUBE && ViewOf(p) < 0; }
	b.line();
	b.add(b.m, L"Painel da live", [] { Go(PG_DASH); });
	if (miss) b.add(b.m, L"Conectar contas", ViewLink);
	b.show();
}
// Lugar e tamanho da barra principal: entra no fim do menu de tudo que está nela.
static void NavMenu(MenuB &b)
{
	const int k = CH > CW, side = NavAt() == 2 || NavAt() == 3;
	b.line();
	if (const int d = DotOf(navId); d > -9 && !DotFixed(d)) b.add(b.m, L"Tirar da barra", [d] { DotToggle(d); });
	const int o = b.sub(L"Botões da barra");
	for (int d : DOT_ALL) if (!DotFixed(d)) b.live(o, DotName(d), [d] { DotToggle(d); }, [d] { return DotHas(d); });
	b.live(o, L"Foto do perfil na barra", [] { cfg.faceBar = !cfg.faceBar; DotsLoad(); DotsKeep(); SaveCfg(); Redraw(); }, [] { return cfg.faceBar; });
	b.live(o, L"Deck na barra", [] { cfg.deckBar = !cfg.deckBar; SaveCfg(); Redraw(); }, [] { return cfg.deckBar; });
	const int p = b.sub(L"Lugar da barra");
	auto at = [&](const wchar_t *t, int v) { b.live(p, t, [v] { NavPut(v, -1, 0); }, [v, k] { return cfg.nav[k] == v; }); };
	at(L"Embaixo", 0); at(L"Em cima", 1); at(L"No meio", 4); at(L"Esquerda", 2); at(L"Direita", 3);
	const int z = b.sub(L"Tamanho da barra");
	auto size = [&](const wchar_t *t, int v) { b.live(z, t, [=] { (side ? cfg.navW : cfg.navT)[k] = v; SaveCfg(); Redraw(); }, [=] { return (side ? cfg.navW : cfg.navT)[k] == v; }); };
	size(L"Pequeno", 60); size(L"Normal", 76); size(L"Grande", 100);
	if (side) size(L"Com os nomes", 190);
}
static void MenuApp(int grip)
{
	if (Novo() && grip < 0) { NvAppMenu(); return; }
	MenuB b;
	if (grip >= 0) b.add(b.m, L"Tamanho normal aqui", [grip] { cfg.dock[grip] = 0; });
	if (grip < 0) {
		b.add(b.m, L"Adicionar painel", MenuAddPan);
		b.add(b.m, L"Modo livre", [] { FreeSet(!cfg.free[FreeK()]); }, cfg.free[FreeK()]);
		b.add(b.m, L"Trocar o tema", [] { Go(PG_LOOK); });
		DyeMenu(b, dyeHere);
		UiMenu(b);
		b.add(b.m, L"Modo um monitor", OneStart);
		b.add(b.m, L"Deck flutuante", [] { DeckShow(!cfg.deckOn); }, cfg.deckOn);
		b.add(b.m, L"Mostrar o consumo", UseToggle, (cfg.use & 1) != 0);
	}
	if (grip < 0) {
		b.add(b.m, L"Desfazer (Ctrl+Z)", [] { UndoGo(true); });
		b.add(b.m, L"Refazer (Ctrl+Y)", [] { UndoGo(false); });
		b.line();
	}
	if (grip < 0) StudioMenu(&b);
	b.add(b.m, L"Painéis bem juntinhos", [] { cfg.tight = !cfg.tight; }, cfg.tight);
	b.add(b.m, L"Voltar os painéis ao normal", [] { cfg.blockZ.clear(); for (int &d : cfg.dock) d = 0; GrpReset(); cfg.fold = 8; });
	if (grip < 0) {
		b.line();
		b.add(b.m, L"Ao fechar, deixar na bandeja", [] { TrayToggle(); }, cfg.tray);
		b.add(b.m, L"Sair do Belero Stream", [] { PostMessageW(wnd, WM_CLOSE, 76, 0); });
	}
	b.show();
}

// Volta tudo ao começo, sem perder contas, chaves, cenas, itens e filtros salvos.
static void ResetAll()
{
	PausePlain();
	SceneKeep(); // o que mudou na cena aberta também fica
	const bool ultra = cfg.ultra;
	if (cfg.voice) VoiceToggle();
	if (cfg.clips) ClipsOff();
	if (cfg.hideApp) HideApp(false);
	TwoSet(false);
	Cfg n;
	for (int i = 0; i < P_COUNT; i++) { n.key[i] = cfg.key[i]; n.server[i] = cfg.server[i]; n.plat[i] = cfg.plat[i]; }
	n.channel = cfg.channel; n.twUser = cfg.twUser; n.twPass = cfg.twPass; for (int i = 0; i < 4; i++) n.link[i] = cfg.link[i];
	n.camId = cfg.camId; n.micId = cfg.micId; n.deskId = cfg.deskId; n.monId = cfg.monId; n.monName = cfg.monName; n.recDir = cfg.recDir;
	n.title = cfg.title; n.game = cfg.game; for (int i = 0; i < P_COUNT; i++) { n.titleP[i] = cfg.titleP[i]; n.gameP[i] = cfg.gameP[i]; }
	n.pauseText = cfg.pauseText; n.accRgb = cfg.accRgb; n.trayTip = cfg.trayTip;
	n.lang = cfg.lang; n.studio = cfg.studio; n.me = cfg.me; n.goName = cfg.goName; n.chanOff = cfg.chanOff; n.simName = cfg.simName; n.simVoz = cfg.simVoz;
	n.deck = cfg.deck; n.deckOn = cfg.deckOn; n.deckX = cfg.deckX; n.deckY = cfg.deckY; n.deckBar = cfg.deckBar;
	n.items = cfg.items; n.mine = cfg.mine; n.looks = cfg.looks;
	for (auto &t : n.items) { n.z.push_back(t.id); t.hide = false; }
	for (int t = -3; t <= 0; t++) while (!FiltList(t).empty()) FiltRemove(t, 0);
	if (paused) SetPause(false);
	CfgSet(n);
	if (ultra) UltraAgain(false, false);
	DeckHotkeys(true);
	Hotkeys();
	UiFit();
	MakeEditFont();
	PadsInit();
	SetWindowTextW(edits[E_BIT], std::to_wstring(cfg.cBit).c_str());
	SetMode(cfg.mode, cfg.accent);
	ApplyMonitor();
	ApplyCamera();
	ApplyFilters();
	ApplyAudio();
	SndAll();
	ApplyScene();
	SaveCfg();
	Say(L"Tudo voltou ao padrão. Suas contas, cenas e filtros salvos continuam aqui.");
}
static void ResetAsk()
{
	if (AnyLive() || OutState(O_REC)) { Say(L"Encerre a live e a gravação antes.", true); return; }
	Confirm(L"Voltar todas as opções ao padrão?", L"Redefinir tudo", ResetAll);
}
// Os menus de cima, na mesma ordem do OBS.
// ---------- bandeja (ícones do lado do relógio) ----------
static bool trayOn;
static std::wstring trayText;
static void Tray(DWORD what, const wchar_t *tip = nullptr)
{
	NOTIFYICONDATAW n{sizeof n};
	n.hWnd = wnd;
	n.uID = 1;
	n.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
	n.uCallbackMessage = WM_TRAY;
	n.hIcon = (HICON)GetClassLongPtrW(wnd, GCLP_HICONSM);
	trayText = AnyLive() ? L"Belero Stream: ao vivo" : OutState(O_REC) ? L"Belero Stream: gravando" : L"Belero Stream";
	wcscpy_s(n.szTip, Tr(trayText).c_str());
	if (tip) {
		n.uFlags |= NIF_INFO;
		n.dwInfoFlags = NIIF_USER | NIIF_NOSOUND;
		wcsncpy_s(n.szInfoTitle, Tr(L"O Belero Stream continua aberto").c_str(), _TRUNCATE);
		wcsncpy_s(n.szInfo, Tr(tip).c_str(), _TRUNCATE);
	}
	bool ok = testing || Shell_NotifyIconW(what, &n);
	trayOn = what == NIM_DELETE ? false : what == NIM_ADD ? ok : trayOn;
}
// O ícone da barra de tarefas e o do lado do relógio também ficam com a bolinha vermelha ao vivo.
static void LiveIcon()
{
	// 1 é a marca verde, 6 é a vermelha; de 2 a 5, os tons do caminho.
	static int was = -1;
	const int on = 1 + (int)lroundf(LivePulse() * 5);
	if (on == was) return;
	const bool turn = was < 0 || (on == 1 && !liveSince) || (was == 1 && liveSince);
	was = on;
	const HINSTANCE in = GetModuleHandleW(nullptr);
	auto get = [&](int id, int w, int h) { return (HICON)LoadImageW(in, MAKEINTRESOURCEW(id), IMAGE_ICON, GetSystemMetrics(w), GetSystemMetrics(h), LR_SHARED); };
	const HICON big = get(on, SM_CXICON, SM_CYICON), low = get(on, SM_CXSMICON, SM_CYSMICON);
	if (!big || !low) return;
	SendMessageW(wnd, WM_SETICON, ICON_BIG, (LPARAM)big);
	SendMessageW(wnd, WM_SETICON, ICON_SMALL, (LPARAM)low);
	if (!turn) return;
	// O ícone do lado do relógio não pulsa: fica vermelho enquanto durar a live.
	if (const HICON t = get(liveSince ? 6 : 1, SM_CXSMICON, SM_CYSMICON)) SetClassLongPtrW(wnd, GCLP_HICONSM, (LONG_PTR)t);
	if (trayOn) Tray(NIM_MODIFY);
}
static void HintMake();
// A frase pronta da pausa acompanha o idioma. A que a pessoa escreveu fica como está.
static int PauseReady()
{
	const wchar_t *p[] = {L"Fui no banheiro, já volto!", L"Fui beber água, já volto!", L"Volto em 5 minutos", L"Já volto!"};
	for (int i = 0; i < 4; i++) if (cfg.pauseText == p[i] || cfg.pauseText == Tr(p[i])) return i;
	return -1;
}
static void PauseSay(int i)
{
	const wchar_t *p[] = {L"Fui no banheiro, já volto!", L"Fui beber água, já volto!", L"Volto em 5 minutos", L"Já volto!"};
	if (i >= 0) cfg.pauseText = Tr(p[i]);
}
static void LangSet(int i)
{
	StartFade();
	const int ready = PauseReady();
	cfg.lang = LANGS[i].code;
	LangLoad(cfg.lang);
	PauseSay(ready);
	if (ready >= 0) SetWindowTextW(edits[E_PAUSE], cfg.pauseText.c_str());
	EngineLang();
	HintMake();
	SaveCfg();
	if (trayOn) Tray(NIM_MODIFY);
	Say(L"Idioma trocado.");
}
static void TrayToggle()
{
	cfg.tray = !cfg.tray;
	SaveCfg();
	Say(cfg.tray ? L"Ao fechar, o app fica na bandeja, do lado do relógio." : L"Ao fechar, o app sai de vez.");
}
static void ToTray()
{
	SaveCfg();
	camRest = true;
	OneShow(false);
	ShowWindow(wnd, SW_HIDE);
	for (int k : {0, 1, 4, 5, 6}) DisplayShow(k, false);
	if (!cfg.trayTip && !testing) {
		cfg.trayTip = true;
		SaveCfg();
		Tray(NIM_MODIFY, L"Clique neste ícone, do lado do relógio, para abrir de novo. Para sair, use o botão direito.");
	}
}
static void MenuTray()
{
	MenuB b;
	bool live = AnyLive(), rec = OutState(O_REC) != 0;
	b.add(b.m, L"Abrir o Belero Stream", [] { OpenApp(); });
	b.add(b.m, L"Modo um monitor", OneStart);
	b.add(b.m, L"Deck flutuante", [] { DeckShow(!cfg.deckOn); }, cfg.deckOn);
	b.line();
	b.add(b.m, live ? L"Encerrar a live" : L"Entrar ao vivo", ToggleLive);
	b.add(b.m, rec ? L"Parar a gravação" : L"Gravar", ToggleRec);
	b.add(b.m, L"Microfone ligado", [] { cfg.micOn = !cfg.micOn; ApplyAudio(); }, cfg.micOn);
	b.line();
	b.add(b.m, L"Ao fechar, deixar na bandeja", [] { TrayToggle(); }, cfg.tray);
	b.add(b.m, L"Sair do Belero Stream", [] { PostMessageW(wnd, WM_CLOSE, 76, 0); });
	b.show();
}

#include "deck.inl"
#include "atalhos.inl"
#include "estudio.inl"
static bool typing() { return typeWhat >= 0; }
static std::wstring StudioName()
{
	for (auto &q : StudioAll()) if (q.id == cfg.studio) return q.name;
	return L"";
}
static void MenuStudios()
{
	MenuB b;
	for (auto &q : StudioAll()) b.add(b.m, q.name, [id = q.id] { StudioOpen(id); }, q.id == cfg.studio);
	if (!StudioAll().empty()) b.line();
	b.add(b.m, L"Criar meu estúdio", [] { confTab = 11; Go(PG_CONF); StudioCreate(); });
	b.add(b.m, L"Exportar para um arquivo", StudioExport);
	b.add(b.m, L"Trazer de um arquivo", [] { confTab = 11; Go(PG_CONF); StudioIn(); });
	if (!StudioAll().empty()) b.add(b.m, L"Ver todos", [] { confTab = 11; Go(PG_CONF); });
	b.show();
}
static void StudioMenu(void *m)
{
	MenuB &b = *(MenuB *)m;
	int s = b.sub(L"Meus estúdios");
	for (auto &q : StudioAll()) b.add(s, q.name, [id = q.id] { StudioOpen(id); }, q.id == cfg.studio);
	b.add(s, L"Criar meu estúdio", [] { confTab = 11; Go(PG_CONF); StudioCreate(); });
	b.add(s, L"Ver todos", [] { confTab = 11; Go(PG_CONF); });
}
#include "direito.inl"
#include "convida.inl"
#include "paineis.inl"
#include "bot.inl"
#include "conversa.inl"
#include "painel.inl"
#include "perfil.inl"
#include "assistente.inl"
#include "acesso.inl"
#include "leve.inl"
#include "confere.inl"
#include "ajuda.inl"
#include "arte.inl"
#include "cenas.inl"
static bool oneOn;
struct OneMap { float s, mx, my; int k; };
static float ballBox[4] = {0, 0, 1, .5625f}; // webcam e o que está com ela, em larguras da webcam
static std::vector<unsigned char> ballLast; // o último quadro da webcam flutuante
static int ballLw, ballLh;
static RECT OneArea();
static OneMap OneScale();
static int BallH(int w);
#include "novo.inl"
static void FolSync();
static void DashGot(int view, int fol) { dashTw = view; if (fol >= 0) dashFol = fol; FolSync(); Redraw(); }
// ---------- modo um monitor ----------
// Com o app minimizado, ficam por cima de tudo: a barrinha de controles, a miniatura da live e a webcam. Só a pessoa vê.
static const int BLK_AUTO = -999999;
static HWND cardView[2]; // card 0: miniatura, 1: webcam
static std::vector<Hit> barHits;
static std::wstring barHot;
// Os dois sons da barrinha: 0 microfone, 1 som do PC.
static const wchar_t *VOZ_ON[] = {L"mic ligado", L"pc ligado"}, *VOZ_OFF[] = {L"mic mudo", L"pc mudo"};
static RectF sndSpot[2];
static float sndNow[2]; // de 0 a 1, já amaciado
static double oneAt;
static HMONITOR homeMon; // o monitor em que o app estava por último, antes de minimizar
static RECT OneArea()
{
	MONITORINFO last{sizeof last};
	if (homeMon && GetMonitorInfoW(homeMon, &last)) return last.rcWork;
	WINDOWPLACEMENT p{sizeof p};
	GetWindowPlacement(wnd, &p);
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(MonitorFromRect(&p.rcNormalPosition, MONITOR_DEFAULTTONEAREST), &mi);
	return mi.rcWork;
}
static void PaintOver(HWND h, std::function<void(float, float)> fn)
{
	PAINTSTRUCT ps;
	RECT rc;
	HDC dc = BeginPaint(h, &ps);
	GetClientRect(h, &rc);
	if (rc.right > 0 && rc.bottom > 0) {
		Dib d;
		d.size(rc.right, rc.bottom);
		{
			Bitmap bmp(rc.right, rc.bottom, rc.right * 4, Glass() ? PixelFormat32bppPARGB : PixelFormat32bppRGB, (BYTE *)d.bits);
			Graphics g(&bmp), *keep = G;
			g.ScaleTransform(K, K);
			g.SetSmoothingMode(SmoothingModeAntiAlias);
			g.SetPixelOffsetMode(PixelOffsetModeHalf);
			g.SetTextRenderingHint(TextRenderingHintAntiAlias);
			G = &g;
			bool was = moving;
			if (Glass()) g.Clear(Color(PopTint()));
			else Fill(RectF(0, 0, rc.right / K + 1, rc.bottom / K + 1), 0, M().panel);
			fn(rc.right / K, rc.bottom / K);
			moving = was;
			G = keep;
		}
		GdiFlush();
		BitBlt(dc, 0, 0, d.w, d.h, d.dc, 0, 0, SRCCOPY);
		DeleteDC(d.dc);
		DeleteObject(d.b);
	}
	EndPaint(h, &ps);
}
// A webcam flutuante e a da live são a mesma coisa em dois lugares: mexer em uma mexe na outra.
// Conta feita sobre a tela do monitor, do mesmo jeito que ela aparece na live.
static OneMap OneScale()
{
	RECT a = OneArea();
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(MonitorFromRect(&a, MONITOR_DEFAULTTONEAREST), &mi);
	const RECT &m = mi.rcMonitor;
	int k = cfg.view == 1;
	float sx = CW_[k] / (float)(m.right - m.left), sy = CH_[k] / (float)(m.bottom - m.top);
	return {k || cfg.fillScreen ? max(sx, sy) : min(sx, sy), (m.left + m.right) / 2.f, (m.top + m.bottom) / 2.f, k};
}
static float CamForm() { float x, y, w, h; CamRect(OneScale().k, x, y, w, h); return w / h; } // com o corte
static int BallH(int w) { return max(1, (int)(w / CamForm() + .5f)); }
static RECT BallRect()
{
	const float w = (float)cfg.oneW;
	const int x = cfg.oneX + (int)lroundf(w * ballBox[0]), y = cfg.oneY + (int)lroundf(w * ballBox[1]);
	return {x, y, x + max(1, (int)lroundf(w * (ballBox[2] - ballBox[0]))), y + max(1, (int)lroundf(w * (ballBox[3] - ballBox[1])))};
}
static void OneToLive()
{
	if (cfg.camLock) return;
	OneMap q = OneScale();
	float w = cfg.oneW * q.s, h = w / CamForm();
	float cx = CW_[q.k] / 2.f + (cfg.oneX + cfg.oneW / 2.f - q.mx) * q.s, cy = CH_[q.k] / 2.f + (cfg.oneY + BallH(cfg.oneW) / 2.f - q.my) * q.s;
	BallPlace(q.k, cx - w / 2, cy - h / 2, h);
}
static void LiveToOne()
{
	OneMap q = OneScale();
	RECT a = OneArea();
	float x, y, w, h;
	CamRect(q.k, x, y, w, h);
	cfg.oneW = min(Px(1200), max(Px(80), (int)(w / q.s + .5f)));
	int ch = BallH(cfg.oneW);
	cfg.oneX = (int)(q.mx + (x + w / 2 - CW_[q.k] / 2.f) / q.s) - cfg.oneW / 2;
	cfg.oneY = (int)(q.my + (y + h / 2 - CH_[q.k] / 2.f) / q.s) - ch / 2;
	// Fica fora da barra de tarefas.
	BallAround(q.k, ballBox);
	RECT r = BallRect();
	cfg.oneX += max<int>(0, a.left - r.left) - max<int>(0, r.right - max(a.right, a.left + r.right - r.left));
	cfg.oneY += max<int>(0, a.top - r.top) - max<int>(0, r.bottom - max(a.bottom, a.top + r.bottom - r.top));
}
// Chegou um quadro da câmera: troca imagem, lugar e tamanho de uma vez, com a borda lisa.
static bool ballSizing; // a mão está mudando o tamanho
static void BallDraw();
// Durante o ajuste a câmera continua sendo lida no mesmo tamanho; trocar a cada movimento travava.
static void BallAsk()
{
	static int cap;
	if (!ballSizing || !cap || cfg.oneW > cap * 1.3f || cfg.oneW < cap * .4f) cap = cfg.oneW;
	BallAround(OneScale().k, ballBox);
	BallSet(true, max(2, (int)lroundf(cap * (ballBox[2] - ballBox[0]))), max(2, (int)lroundf(cap * (ballBox[3] - ballBox[1]))));
}
static void BallPaint()
{
	if (!BallGet(ballLast, ballLw, ballLh)) return;
	BallDraw();
	NvBallTick();
}
// Estica uma imagem de 32 bits misturando os quatro vizinhos; bem mais rápido que o GDI+.
static void Stretch(const BYTE *src, int sw, int sh, BYTE *dst, int w, int h)
{
	static std::vector<int> x0, x1, fx;
	x0.resize(w); x1.resize(w); fx.resize(w);
	auto at = [](int i, int n, int m, int &a, int &b) {
		int p = max(0, (int)(((2LL * i + 1) * m * 128) / n) - 128);
		a = min(m - 1, p >> 8);
		b = min(m - 1, a + 1);
		return p & 255;
	};
	for (int x = 0; x < w; x++) fx[x] = at(x, w, sw, x0[x], x1[x]);
	for (int y = 0; y < h; y++) {
		int a, b, f = at(y, h, sh, a, b);
		const DWORD *p = (const DWORD *)src + (size_t)a * sw, *q = (const DWORD *)src + (size_t)b * sw;
		DWORD *o = (DWORD *)dst + (size_t)y * w;
		auto mix = [](DWORD c, DWORD d, DWORD t) {
			DWORD rb = ((c & 0xFF00FF) * (256 - t) + (d & 0xFF00FF) * t) >> 8 & 0xFF00FF;
			DWORD ag = ((c >> 8 & 0xFF00FF) * (256 - t) + (d >> 8 & 0xFF00FF) * t) & 0xFF00FF00;
			return rb | ag;
		};
		for (int x = 0; x < w; x++) o[x] = mix(mix(p[x0[x]], p[x1[x]], fx[x]), mix(q[x0[x]], q[x1[x]], fx[x]), f);
	}
}
// Cadeado da webcam trancada: um desenho só, usado na prévia e na flutuante.
static std::vector<unsigned char> lockBits;
static int lockSz;
static void LockMake()
{
	int n = lockSz = Px(28);
	std::vector<unsigned char> &v = lockBits;
	v.assign((size_t)n * n * 4, 0);
	{
		Bitmap b(n, n, n * 4, PixelFormat32bppPARGB, v.data());
		Graphics g(&b), *was = G;
		g.ScaleTransform(n / 28.f, n / 28.f);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetTextRenderingHint(TextRenderingHintAntiAlias);
		G = &g;
		Fill(RectF(0, 0, 28, 28), 14, 0x40FFFFFF);
		Fill(RectF(1, 1, 26, 26), 13, 0xF0101115);
		Icon(L"\uE72E", RectF(0, 0, 28, 28), 14, 0xFFFFFFFF);
		G = was;
	}
	LockIcon(v, n);
}
static void HintMake()
{
	const std::wstring t = Tr(L"Clique aqui para mudar a frase");
	float tw;
	{
		Bitmap one(1, 1, PixelFormat32bppPARGB);
		Graphics g(&one), *was = G;
		G = &g; // ainda não há desenho nenhum quando o app abre
		tw = TextW(t, 14, SEMI);
		G = was;
	}
	const int w = (int)((tw + 62) * K), h = Px(40);
	std::vector<unsigned char> v((size_t)w * h * 4, 0);
	{
		Bitmap b(w, h, w * 4, PixelFormat32bppPARGB, v.data());
		Graphics g(&b), *was = G;
		g.ScaleTransform(K, K);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetTextRenderingHint(TextRenderingHintAntiAlias);
		G = &g;
		const float W = w / K;
		Fill(RectF(0, 0, W, 40), 20, 0x59FFFFFF);
		Fill(RectF(1, 1, W - 2, 38), 19, 0xF01B1C21);
		Icon(L"\uE70F", RectF(18, 0, 18, 40), 14, 0xFFFFFFFF);
		rawText = true;
		Txt(t, RectF(44, 0, tw + 6, 40), 14, SEMI, 0xFFFFFFFF);
		rawText = false;
		G = was;
	}
	HintIcon(v, w, h);
}
static void BallLock(DWORD *o, int w, int h)
{
	int n = lockSz;
	const int cw = cfg.oneW, ch = BallH(cw);
	if (min(cw, ch) < n * 2) return;
	float x, y;
	LockSpot(-ballBox[0] * cw, -ballBox[1] * cw, (float)cw, (float)ch, (float)n, x, y);
	const DWORD *p = (const DWORD *)lockBits.data();
	for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
		int X = (int)x + i, Y = (int)y + j;
		if (X < 0 || Y < 0 || X >= w || Y >= h) continue;
		DWORD s = p[j * n + i], &d = o[Y * w + X], q = 255 - (s >> 24);
		d = s + ((((d & 0xFF00FF) * q + 0x800080) >> 8) & 0xFF00FF) + (((d >> 8 & 0xFF00FF) * q + 0x800080) & 0xFF00FF00);
	}
}
// Mostra o último quadro no tamanho de agora. Se ele ainda é do tamanho antigo, estica:
// assim a imagem acompanha a mão, sem esperar o próximo quadro.
static void BallDraw()
{
	static Dib d;
	if (ballLast.empty() || !oneOn || !cfg.oneCam || !CamShown() || paused) return;
	const RECT br = BallRect();
	const int w = br.right - br.left, h = br.bottom - br.top;
	if (fabsf(ballLw / (float)ballLh * h / w - 1) > .04f) return; // o formato mudou
	d.size(w, h);
	if (w == ballLw && h == ballLh) memcpy(d.bits, ballLast.data(), ballLast.size());
	else {
		Stretch(ballLast.data(), ballLw, ballLh, (BYTE *)d.bits, w, h);
	}
	if (cfg.camLock) BallLock((DWORD *)d.bits, w, h);
	GdiFlush();
	POINT to{br.left, br.top}, z{};
	SIZE sz{w, h};
	BLENDFUNCTION b{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
	UpdateLayeredWindow(card[1], nullptr, &to, &sz, d.dc, &z, 0, &b, ULW_ALPHA);
	if (!IsWindowVisible(card[1])) SetWindowPos(card[1], HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void BarDraw();
static const float BARH = 572, BARC = 35; // altura da barrinha e de cada número do consumo
// Quantos números cabem embaixo dos botões neste monitor.
static float NvBarTall();
static float BarTall() { return Novo() ? NvBarTall() : BARH; }
static int BarUseN()
{
	if (!OneUse() || cfg.oneHide) return 0;
	int n = 0;
	for (int b = 2; b <= 32; b *= 2) n += (cfg.use & b) != 0;
	const RECT a = OneArea();
	return max(0, min(n, (int)(((a.bottom - a.top) / K - BarTall() - 30) / BARC)));
}
static void OnePlace();
static float BlkH();
static RECT BlkRect();
static bool BarFlat();
static RECT FlatRect();
static void BarReserve(bool off);
static void MenuBarAt();
struct MenuB;
static void BarAtItems(MenuB &b, int f);
static bool inWin; // a barrinha está dentro da barra do Windows
static float winK = 1;
static void OnePlace()
{
	if (!oneOn) return;
	BarReserve(false);
	const bool flat = BarFlat();
	RECT a = OneArea();
	float slide = (1 - Out4(Prog(oneAt, 320))) * 110;
	int w = Px(cfg.oneHide ? 18.f : 56.f), h = Px(cfg.oneHide ? 72.f : BarTall() + (BarUseN() ? BarUseN() * BARC + 20 : 0)), gap = cfg.oneHide ? 0 : Px(14);
	// Nunca passa da beirada: do lado pode haver outro monitor.
	int x = min((int)a.right - w, (int)a.right - w - gap + Px(slide)), y = a.top + (int)((a.bottom - a.top - h) * (cfg.barY / 1000.f));
	if (cfg.oneBlock) { const RECT r = BlkRect(); x = r.left; y = r.top; w = r.right - r.left; h = r.bottom - r.top; }
	if (flat) { const RECT r = FlatRect(); x = r.left; y = r.top; w = r.right - r.left; h = r.bottom - r.top; }
	if (w > 0) SetWindowPos(oneBar, HWND_TOPMOST, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
	else { ShowWindow(oneBar, SW_HIDE); x = a.right - Px(290); y = a.bottom; }
	BarDraw();
	bool mini = cfg.oneMini && !cfg.oneHide, face = cfg.oneCam && CamShown() && !paused;
	if (face) {
		int ch = BallH(cfg.oneW);
		if (cfg.oneX == -1 && cfg.oneY == -1) { cfg.oneX = a.left + Px(16); cfg.oneY = a.bottom - ch - Px(16); }
		// Se o monitor sumiu, a webcam volta para a área visível.
		RECT r{cfg.oneX, cfg.oneY, cfg.oneX + cfg.oneW, cfg.oneY + ch};
		if (!MonitorFromRect(&r, MONITOR_DEFAULTTONULL)) { cfg.oneX = a.left + Px(16); cfg.oneY = a.bottom - ch - Px(16); }
		RECT was;
		GetWindowRect(card[1], &was);
		BallAsk();
		const RECT br = BallRect();
		if (was.right - was.left == br.right - br.left) SetWindowPos(card[1], HWND_TOPMOST, br.left, br.top, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
	} else {
		BallSet(false, 0, 0);
		ShowWindow(card[1], SW_HIDE);
	}
	if (mini) {
		int cw = Px(256), pad = Px(8), top = Px(32), vw = cw - 2 * pad, vh = vw * 9 / 16, ch = vh + top + pad;
		RECT o;
		GetClientRect(cardView[0], &o);
		int mx = x - cw - Px(10), my = min(y, (int)a.bottom - ch);
		if (cfg.oneBlock) {
			// Ao lado do bloco, do lado que tiver espaço, no monitor em que ele está.
			const RECT r{x, y, x + w, y + h};
			MONITORINFO mi{sizeof mi};
			GetMonitorInfoW(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &mi);
			if (mx < mi.rcWork.left) mx = x + w + Px(10);
			if (mx + cw > mi.rcWork.right) mx = mi.rcWork.left;
			my = min(y, (int)mi.rcWork.bottom - ch);
		}
		if (flat) {
			mx = max((int)a.left, min((int)a.right - cw, x + (w - cw) / 2));
			my = cfg.barDock == 1 ? y + h + Px(10) : y - ch - Px(10);
		}
		SetWindowPos(card[0], HWND_TOPMOST, mx, my, cw, ch, SWP_NOACTIVATE | SWP_SHOWWINDOW);
		if (o.right != vw || o.bottom != vh) {
			MoveWindow(cardView[0], pad, top, vw, vh, TRUE);
			SetWindowRgn(cardView[0], CreateRoundRectRgn(0, 0, vw + 1, vh + 1, Px(20), Px(20)), TRUE);
			DisplayResize(2, vw, vh);
			InvalidateRect(card[0], nullptr, FALSE);
		}
		ShowWindow(cardView[0], SW_SHOWNA);
		DisplayShow(2, true);
	} else { ShowWindow(card[0], SW_HIDE); DisplayShow(2, false); }
	if (Prog(oneAt, 320) < 1) SetTimer(oneBar, 1, 10, nullptr);
	else KillTimer(oneBar, 1);
}
static bool NoHide(HWND h)
{
#ifdef FYW_MEDIR
	return true; // só na versão de teste, para dar para fotografar
#endif
	return testing && h != card[1];
}
// Saindo do modo um monitor: a barrinha e a webcam escorregam para a beirada mais perto e somem.
static double byeAt;
static RECT byeR[2];
static int byeSide[2];
static HWND ByeW(int i) { return i ? card[1] : oneBar; }
static void OneBye()
{
	byeAt = Now();
	for (int i = 0; i < 2; i++) {
		byeR[i] = {};
		if (!IsWindowVisible(ByeW(i))) continue;
		GetWindowRect(ByeW(i), &byeR[i]);
		MONITORINFO mi{sizeof mi};
		GetMonitorInfoW(MonitorFromWindow(ByeW(i), MONITOR_DEFAULTTONEAREST), &mi);
		const RECT &r = byeR[i], &m = mi.rcMonitor;
		const LONG d[] = {r.left - m.left, r.top - m.top, m.right - r.right, m.bottom - r.bottom};
		byeSide[i] = (int)(std::min_element(d, d + 4) - d);
	}
}
static void OchBye(float e);
static void OneByeStep()
{
	const float t = Prog(byeAt, 240), e = t * t * (3 - 2 * t);
	for (int i = 0; i < 2; i++) {
		HWND h = ByeW(i);
		if (!h) continue;
		if (t >= 1 || byeR[i].right <= byeR[i].left) { ShowWindow(h, SW_HIDE); continue; }
		const int s = Px(46 * e), x = byeSide[i] == 0 ? -s : byeSide[i] == 2 ? s : 0, y = byeSide[i] == 1 ? -s : byeSide[i] == 3 ? s : 0;
		POINT p{byeR[i].left + x, byeR[i].top + y};
		BLENDFUNCTION bf{AC_SRC_OVER, 0, (BYTE)(255 * (1 - e)), AC_SRC_ALPHA};
		UpdateLayeredWindow(h, nullptr, &p, nullptr, nullptr, nullptr, 0, &bf, ULW_ALPHA);
	}
	OchBye(e);
	if (t < 1) SetTimer(oneBar, 3, 10, nullptr); else KillTimer(oneBar, 3);
}
static void OneShow(bool on)
{
	if (on == oneOn || !oneBar) return;
	oneOn = on;
	oneAt = Now();
	if (on) {
		KillTimer(oneBar, 3);
		int round = 2, none = 0xFFFFFFFE;
		for (HWND h : {oneBar, oneTip, card[0], card[1], oneChatW}) {
			int shape = h == card[1] || h == oneBar || h == oneChatW ? 1 : round;
			DwmSetWindowAttribute(h, 33, &shape, sizeof shape);
			DwmSetWindowAttribute(h, 34, &none, sizeof none);
			SetWindowDisplayAffinity(h, NoHide(h) || (cfg.showOne && h != card[1]) ? 0 : 0x11); // só aparece na live se a pessoa pedir
			Veil(h);
		}
		for (HWND h : {card[0], oneTip}) { Blur(h, Glass()); InvalidateRect(h, nullptr, FALSE); }
		SetTimer(oneBar, 2, 33, nullptr);
		LiveToOne();
		OnePlace();
		return;
	}
	KillTimer(oneBar, 1);
	KillTimer(oneBar, 2);
	OneBye();
	BallSet(false, 0, 0);
	DisplayShow(2, false);
	BarReserve(true);
	ShowWindow(card[0], SW_HIDE);
	ShowWindow(oneTip, SW_HIDE);
	OneByeStep();
}
static void BlkForm(bool block);
static void OneToggle()
{
	cfg.one = !cfg.one;
	SaveCfg();
	Say(cfg.one ? L"Ligado. Clique em Um monitor ou minimize o app." : L"Modo um monitor desligado.");
	if (IsIconic(wnd)) OneShow(cfg.one);
}
static void MenuMore();
static void MenuOne()
{
	if (Novo() && !cfg.oneBlock) { MenuMore(); return; }
	MenuB b;
	const int f = b.sub(L"Lugar da barrinha");
	BarAtItems(b, f);
	if (cfg.oneBlock) b.add(b.m, L"Bloco no tamanho normal", [] { cfg.blkS = 100; SaveCfg(); }, false, cfg.blkS != 100);
	b.add(b.m, L"Webcam flutuante", [] { cfg.oneCam = !cfg.oneCam; }, cfg.oneCam);
	b.add(b.m, L"Miniatura da live", [] { cfg.oneMini = !cfg.oneMini; }, cfg.oneMini);
	b.add(b.m, L"Consumo do PC", [] { OneUse() = !OneUse(); SaveCfg(); }, OneUse());
	b.add(b.m, cfg.oneBlock ? cfg.oneHide ? L"Mostrar o bloco" : L"Recolher o bloco" : cfg.oneHide ? L"Mostrar a barrinha" : L"Recolher a barrinha", [] { cfg.oneHide = !cfg.oneHide; oneAt = Now(); });
	b.add(b.m, L"Webcam no canto de baixo", [] { cfg.oneX = cfg.oneY = -1; cfg.oneW = Px(260); OnePlace(); OneToLive(); }, false, !cfg.camLock);
	b.add(b.m, L"Trancar a webcam", [] { cfg.camLock = cfg.camLock ? 0 : 3; SaveCfg(); }, cfg.camLock != 0);
	b.line();
	b.add(b.m, L"Clipar agora", Clip);
	b.add(b.m, L"Sair e abrir o Belero Stream", [] { OpenApp(); });
	int t = b.sub(L"O que mostrar");
	auto mons = Devices(2);
	for (size_t i = 0; i < mons.size(); i++) {
		std::wstring id = mons[i].id;
		bool on = cfg.winId.empty() && cfg.screenOn && (cfg.monId == id || (cfg.monId.empty() && !i));
		b.add(t, mons[i].name, [id] { cfg.monId = id; cfg.winId.clear(); cfg.screenOn = true; if (cfg.scene == 1) cfg.scene = 0; ApplyMonitor(); SaveCfg(); }, on);
	}
	b.add(b.m, L"Desligar o modo um monitor", [] { OneToggle(); });
	b.show();
	OnePlace();
}
// ---------- bloco flutuante ----------
// O modo um monitor em forma de bloco: os mesmos controles da barrinha, soltos, para deixar em qualquer lugar da tela.
static const float BLKW = 320;
static bool blkHeld; // na mão: não puxa de volta para a tela
static float BarK() { return BarFlat() ? inWin ? winK : K : cfg.oneBlock && !cfg.oneHide ? K * cfg.blkS / 100.f : K; }
static float BlkH() { return OneUse() && !UseCells().empty() ? 347.f : 283.f; }
static RECT BlkRect()
{
	const float z = K * cfg.blkS / 100.f;
	const int w = (int)lroundf(BLKW * z), h = (int)lroundf(BlkH() * z), b = Px(56);
	if (cfg.blkX == BLK_AUTO) {
		const RECT a = OneArea();
		cfg.blkX = a.right - w - Px(24);
		cfg.blkY = a.top + ((a.bottom - a.top) - h) / 2;
	}
	// Recolhido, vira uma bolinha no canto de cima, onde estava o botão de recolher.
	auto at = [&] { return cfg.oneHide ? RECT{cfg.blkX + w - b, cfg.blkY, cfg.blkX + w, cfg.blkY + b} : RECT{cfg.blkX, cfg.blkY, cfg.blkX + w, cfg.blkY + h}; };
	RECT r = at();
	if (!blkHeld) {
		// Se o monitor sumiu ou sobrou um pedaço para fora, volta inteiro para a tela mais perto.
		MONITORINFO mi{sizeof mi};
		GetMonitorInfoW(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &mi);
		const RECT &a = mi.rcWork;
		cfg.blkX += min<int>(0, a.right - r.right); cfg.blkY += min<int>(0, a.bottom - r.bottom);
		r = at();
		cfg.blkX += max<int>(0, a.left - r.left); cfg.blkY += max<int>(0, a.top - r.top);
		r = at();
	}
	return r;
}
// 1 esquerda, 2 cima, 4 direita, 8 baixo. Só os cantos mudam o tamanho.
static int BlkCorner(POINT s)
{
	if (!cfg.oneBlock || cfg.oneHide) return 0;
	RECT r;
	GetWindowRect(oneBar, &r);
	const int c = Px(18), x = s.x < r.left + c ? 1 : s.x >= r.right - c ? 4 : 0, y = s.y < r.top + c ? 2 : s.y >= r.bottom - c ? 8 : 0;
	return x && y ? x | y : 0;
}
static void BlkForm(bool block)
{
	cfg.oneBlock = block;
	cfg.oneHide = false;
	oneAt = Now();
	SaveCfg();
	OnePlace();
	Redraw();
}
static void BlkPaint(float w, float h)
{
	const bool live = AnyLive(), rec = OutState(O_REC) != 0;
	const DWORD tile = Glass() ? (DarkMode() ? 0x26FFFFFF : 0x80FFFFFF) : M().block;
	if (cfg.oneHide) {
		Icon(L"\uE8A9", RectF(0, 0, w, h), 18, M().text);
		if (live || rec) Fill(RectF(w - 18, 6, 11, 11), 6, M().live);
		barHits.push_back({RectF(0, 0, w, h), [] { cfg.oneHide = false; oneAt = Now(); OnePlace(); }, nullptr, 0, L"Mostrar o bloco"});
		return;
	}
	const DWORD deep = Glass() ? (DarkMode() ? 0x26FFFFFF : 0x66FFFFFF) : DarkMode() ? 0xFF34363D : 0xFFE4E5EA; // o que fica dentro de um quadro
	auto fit = [](const std::wstring &t, RectF r, float size, int font, DWORD c, int al) {
		const float tw = TextW(t, size, font);
		Txt(t, r, tw > r.Width - 2 ? max(9.f, size * (r.Width - 2) / tw) : size, font, c, al);
	};
	auto put = [&](RectF q, float rad, const wchar_t *tip, int kind, std::function<void()> fn) {
		Fill(q, rad, kind == 2 ? M().live : kind == 1 ? A().bg : kind < 0 ? deep : tile);
		if (barHot == tip) Fill(q, rad, DarkMode() ? 0x1FFFFFFF : 0x14000000);
		barHits.push_back({q, fn, nullptr, 0, tip});
		return kind == 2 ? 0xFFFFFFFF : kind == 1 ? A().fg : M().text;
	};
	auto dot = [&](const wchar_t *icon, float x, float y, float d, const wchar_t *tip, int kind, std::function<void()> fn) {
		const DWORD c = put(RectF(x, y, d, d), d / 2, tip, kind, fn);
		Icon(icon, RectF(x, y, d, d), d * .4f, c);
	};
	const float p = 14, g = 10, in = w - 2 * p, half = (in - g) / 2;
	// Alto: o relógio e os botões da janela.
	if (live || rec) {
		const std::wstring c = Clock(live ? liveSince : recSince);
		Fill(RectF(p + 4, p + 12, 8, 8), 4, M().live);
		Txt(c, RectF(p + 18, p, 90, 32), 14, SEMI, M().text);
	} else for (int i = 0; i < 6; i++) Fill(RectF(p + 6 + i % 3 * 6.f, p + 11 + i / 3 * 6.f, 3, 3), 1.5f, M().soft);
	float x = w - p - 32;
	dot(L"\uE70D", x, p, 32, L"Recolher", 0, [] { cfg.oneHide = true; oneAt = Now(); });
	dot(L"\uE90D", x -= 38, p, 32, L"Trocar para a barrinha", 0, [] { BlkForm(false); });
	dot(L"\uE9D9", x -= 38, p, 32, L"Consumo do PC", OneUse(), [] { OneUse() = !OneUse(); });
	dot(cfg.showOne ? L"\uE7B3" : L"\uED1A", x -= 38, p, 32, cfg.showOne ? L"Esconder o Belero Stream da live" : L"Mostrar o Belero Stream na live", cfg.showOne, [] { HideApp(cfg.showOne); });
	dot(L"\uE73F", x -= 38, p, 32, L"Sair e abrir o Belero Stream", 1, [] { OpenApp(); });
	float y = p + 32 + 12;
	// Os dois que mandam: ao vivo e gravar.
	for (int k = 0; k < 2; k++) {
		const RectF q(p + k * (half + g), y, half, 60);
		const bool on = k ? rec : live;
		const wchar_t *tip = k ? on ? L"Parar a gravação" : L"Gravar" : on ? L"Encerrar a live" : L"Entrar ao vivo";
		const DWORD c = put(q, 22, tip, on ? 2 : k ? 0 : 1, k ? ToggleRec : ToggleLive);
		Icon(k ? on ? L"\uE71A" : L"\uE7C8" : L"\uE93E", RectF(q.X + 8, q.Y, 34, 60), 17, c);
		fit(tip, RectF(q.X + 42, q.Y, q.Width - 52, 60), 14, SEMI, c, 0);
	}
	y += 60 + g;
	// Quatro botões redondos dentro de um quadro.
	const RectF box(p, y, half, half);
	Fill(box, 26, tile);
	const float d = 56, gap = (half - 2 * d) / 3;
	const bool face = CamShown() && cfg.oneCam;
	auto rd = [&](int i, const wchar_t *icon, const wchar_t *tip, bool on, std::function<void()> fn) { dot(icon, box.X + gap + i % 2 * (d + gap), box.Y + gap + i / 2 * (d + gap), d, tip, on ? 1 : -1, fn); };
	rd(0, L"\uE714", face ? L"Esconder a webcam" : L"Mostrar a webcam", face, [face] { cfg.oneCam = true; if (face || !CamShown()) CamToggle(); });
	rd(1, paused ? L"\uE768" : L"\uE769", paused ? L"Voltei" : L"Pausar", paused, [] { SetPause(!paused); });
	rd(2, L"\uE7F4", cfg.oneMini ? L"Esconder a miniatura" : L"Ver a live", cfg.oneMini, [] { cfg.oneMini = !cfg.oneMini; });
	rd(3, L"\uE8C6", L"Clipar agora", false, Clip);
	// Microfone e som do PC: a coluna inteira é o volume. Arrastar muda, clicar deixa mudo.
	for (int k = 0; k < 2; k++) {
		const float cw = (half - g) / 2;
		const RectF q(p + half + g + k * (cw + g), y, cw, half);
		sndSpot[k] = q;
		const bool on = *SndOn(-1 - k);
		const float v = min(1.f, max(0.f, *SndVol(-1 - k))), s = sndNow[k];
		Fill(q, 26, on && !DarkMode() && !Glass() ? deep : tile);
		if (on) {
			GraphicsPath cut;
			const float D = 52;
			cut.AddArc(q.X, q.Y, D, D, 180, 90); cut.AddArc(q.GetRight() - D, q.Y, D, D, 270, 90);
			cut.AddArc(q.GetRight() - D, q.GetBottom() - D, D, D, 0, 90); cut.AddArc(q.X, q.GetBottom() - D, D, D, 90, 90);
			cut.CloseFigure();
			// O cheio é o próprio degradê com um corte seco, para os cantos ficarem lisos.
			const Color no(0x00FFFFFF), full(DarkMode() ? 0xFFF2F3F5 : 0xFFFFFFFF), c4[] = {no, no, full, full};
			const REAL cut4 = min(.998f, max(.001f, 1 - v)), at4[] = {0, cut4, cut4 + .001f, 1};
			LinearGradientBrush b(PointF(0, q.Y - .5f), PointF(0, q.GetBottom() + .5f), no, full);
			b.SetInterpolationColors(c4, at4, 4);
			if (v > .005f) G->FillPath(&b, &cut);
			const float room = q.Height * v - 32; // o som passando
			if (s > .04f && room > 6) Fill(RectF(q.X + 7, q.GetBottom() - 24 - room * s, 4, max(4.f, room * s)), 2, s > .9f ? M().live : s > .7f ? M().warn : M().ok);
		} else Fill(RectF(q.X + (q.Width - 40) / 2, q.GetBottom() - 47, 40, 40), 20, M().live);
		const DWORD c = !on ? 0xFFFFFFFF : v > .24f ? 0xFF15161A : M().text;
		Icon(SndIcon(-1 - k, on), RectF(q.X, q.GetBottom() - 44, q.Width, 34), 18, c);
		fit(on ? std::to_wstring((int)lroundf(v * 100)) + L"%" : std::wstring(L"Mudo"), RectF(q.X + 4, q.Y + 10, q.Width - 8, 18), 11.5f, SEMI, !on ? M().soft : v > .86f ? 0xFF15161A : M().text, 1);
		barHits.push_back({q, [k] { SndMute(-1 - k); }, nullptr, 0, on ? VOZ_ON[k] : VOZ_OFF[k]});
	}
	y += half + g;
	if (!OneUse()) return;
	auto c = UseCells();
	if (c.empty()) return;
	const RectF q(p, y, in, 54);
	Fill(q, 20, tile);
	barHits.push_back({q, [] { MenuUse(); OnePlace(); }, nullptr, 0, L"O que mostrar"});
	const float cw = (in - 12) / c.size();
	for (size_t i = 0; i < c.size(); i++) {
		const float cx = q.X + 6 + i * cw;
		fit(c[i].t, RectF(cx + 1, y + 9, cw - 2, 15), 10.5f, REG, M().soft, 1);
		fit(c[i].v, RectF(cx + 1, y + 24, cw - 2, 20), 13, SEMI, c[i].bad == 2 ? M().live : c[i].bad ? M().warn : M().text, 1);
	}
}
// Os botões da barrinha, na ordem em que aparecem. keep: quando falta espaço, os de número menor somem primeiro.
struct BarIt { const wchar_t *icon; std::wstring tip; int kind, keep; std::function<void()> fn; int snd = -1; };
static std::vector<BarIt> BarItems()
{
	const bool live = AnyLive(), rec = OutState(O_REC) != 0, face = CamShown() && cfg.oneCam;
	const int d = cfg.barDock;
	return {
		{L"\uE73F", L"Sair e abrir o Belero Stream", 1, 100, [] { OpenApp(); }},
		{L"\uE93E", live ? L"Encerrar a live" : L"Entrar ao vivo", live ? 2 : 0, 99, ToggleLive},
		{rec ? L"\uE71A" : L"\uE7C8", rec ? L"Parar a gravação" : L"Gravar", rec ? 2 : 0, 98, ToggleRec},
		{L"", L"", 0, 97, nullptr, 0},
		{L"", L"", 0, 96, nullptr, 1},
		// O botão segue o que se vê aqui: se a flutuante estiver desligada, um clique traz ela de volta.
		{L"\uE714", face ? L"Esconder a webcam" : L"Mostrar a webcam", face ? 1 : 0, 95, [face] { cfg.oneCam = true; if (face || !CamShown()) CamToggle(); }},
		{paused ? L"\uE768" : L"\uE769", paused ? L"Voltei" : L"Pausar", paused ? 1 : 0, 94, [] { SetPause(!paused); }},
		{L"\uE7F4", cfg.oneMini ? L"Esconder a miniatura" : L"Ver a live", cfg.oneMini ? 1 : 0, 80, [] { cfg.oneMini = !cfg.oneMini; }},
		{L"\uE9D9", L"Consumo do PC", OneUse() ? 1 : 0, 60, [] { OneUse() = !OneUse(); SaveCfg(); OnePlace(); }},
		{L"\uE8C6", L"Clipar agora", 0, 93, Clip},
		{cfg.showOne ? L"\uE7B3" : L"\uED1A", cfg.showOne ? L"Esconder o Belero Stream da live" : L"Mostrar o Belero Stream na live", cfg.showOne ? 1 : 0, 70, [] { HideApp(cfg.showOne); SaveCfg(); }},
		{L"\uE8A9", L"Lugar da barrinha", 0, 85, MenuBarAt},
		{d == 1 ? L"\uE70E" : d ? L"\uE70D" : L"\uE76C", L"Recolher", 0, 92, [] { cfg.oneHide = true; oneAt = Now(); }}};
}
static void BarSound(int k, RectF q)
{
	// O anel em volta enche com o som; mudo fica vermelho e riscado.
	const RectF in(q.X + 4, q.Y + 4, 28, 28);
	sndSpot[k] = q;
	const bool on = *SndOn(-1 - k);
	const float v = sndNow[k];
	const wchar_t *id = on ? VOZ_ON[k] : VOZ_OFF[k];
	if (on) {
		const DWORD c = v > .9f ? M().live : v > .7f ? M().warn : M().ok;
		Fill(in, 14, barHot == id ? M().raised : M().block);
		Pen base(Color(M().raised), 3), lit(Color(c), 3);
		const RectF ring(q.X + 2, q.Y + 2, 32, 32);
		G->DrawEllipse(&base, ring);
		if (v > .02f) {
			Fill(in, 14, (DWORD)(40 + 90 * v) << 24 | (c & 0xFFFFFF)); // o botão pisca com o som
			lit.SetStartCap(LineCapRound);
			lit.SetEndCap(LineCapRound);
			G->DrawArc(&lit, ring, -90, 360 * v);
		}
		Icon(SndIcon(-1 - k, true), in, 14, M().text);
	} else {
		Fill(q, 18, M().live);
		Icon(SndIcon(-1 - k, false), q, 15, 0xFFFFFFFF);
	}
	barHits.push_back({q, [k] { SndMute(-1 - k); }, nullptr, 0, id});
}
// ---------- barrinha deitada (dock) ----------
static const float FLATC = 48; // largura de cada número do consumo
static float FlatH() { return Novo() ? 54.f : 46.f; } // altura dela
struct FlatFit { std::vector<BarIt> v; std::vector<UseCell> c; float w; };
static FlatFit FlatOf(float room)
{
	FlatFit f{BarItems(), OneUse() ? UseCells() : std::vector<UseCell>(), 0};
	const float head = AnyLive() || OutState(O_REC) ? 62.f : 20.f;
	auto wide = [&] { return head + f.v.size() * 40.f + (f.c.empty() ? 0 : 10 + f.c.size() * FLATC) + 6; };
	while (wide() > room && (f.v.size() > 3 || !f.c.empty())) {
		auto low = std::min_element(f.v.begin(), f.v.end(), [](const BarIt &a, const BarIt &b) { return a.keep < b.keep; });
		if (!f.c.empty() && (low->keep > 65 || f.v.size() <= 3)) f.c.erase(std::min_element(f.c.begin(), f.c.end(), [](const UseCell &a, const UseCell &b) { return a.keep < b.keep; }));
		else f.v.erase(low);
	}
	f.w = wide();
	return f;
}
static float FlatW(float room);
// A barra do Windows: o lugar dela, onde fica o Iniciar e onde começa o relógio.
struct WinBar { bool ok = false; RECT r{}; int start = 0, apps = 0, tray = 0; };
static WinBar WinBarGet()
{
	WinBar b;
	if (testing) {
		// Teste: barra de mentira, sem encostar na de verdade.
		const wchar_t *e = _wgetenv(L"FYW_BARRA");
		int r, t, s, a, y;
		if (e && swscanf_s(e, L"%d,%d,%d,%d,%d", &r, &t, &s, &a, &y) == 5) { b.ok = true; b.r = {0, y, r, y + 48}; b.start = s; b.apps = a; b.tray = t; }
		return b;
	}
	const HWND h = FindWindowW(L"Shell_TrayWnd", nullptr);
	if (!h || !IsWindowVisible(h) || !GetWindowRect(h, &b.r)) return b;
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(MonitorFromRect(&b.r, MONITOR_DEFAULTTONEAREST), &mi);
	if (b.r.right - b.r.left < b.r.bottom - b.r.top || min(b.r.bottom, mi.rcMonitor.bottom) - max(b.r.top, mi.rcMonitor.top) < 24) return b;
	RECT q;
	b.start = b.apps = b.r.left;
	b.tray = b.r.right;
	if (HWND s = FindWindowExW(h, nullptr, L"Start", nullptr); s && GetWindowRect(s, &q) && q.right > q.left) { b.start = q.left; b.apps = q.right; }
	if (HWND s = FindWindowExW(h, nullptr, L"ReBarWindow32", nullptr); s && GetWindowRect(s, &q)) b.apps = max<int>(b.apps, q.right);
	if (HWND s = FindWindowExW(h, nullptr, L"TrayNotifyWnd", nullptr); s && GetWindowRect(s, &q) && q.right > q.left) b.tray = q.left;
	b.ok = true;
	return b;
}
static bool BarFlat() { return !cfg.oneBlock && cfg.barDock > 0; }
static bool abOn, abFake;
static RECT abRc;
static std::array<int, 6> abKey;
// Reserva a faixa no alto ou embaixo, como a barra do Windows faz: as janelas maximizadas param antes dela.
static void BarReserve(bool off)
{
	const bool want = !off && oneOn && BarFlat() && cfg.barDock < 3 && cfg.barRes && !cfg.oneHide;
	APPBARDATA d{sizeof d, oneBar, WM_APP + 30};
	if (!want) {
		if (abOn && !abFake) SHAppBarMessage(ABM_REMOVE, &d);
		abOn = false;
		return;
	}
	const RECT a = OneArea();
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(MonitorFromRect(&a, MONITOR_DEFAULTTONEAREST), &mi);
	const RECT &m = mi.rcMonitor;
	const int high = Px(FlatH() + 12);
	const std::array<int, 6> key{cfg.barDock, high, (int)m.left, (int)m.top, (int)m.right, (int)m.bottom};
	if (abOn && key == abKey) return;
	abKey = key;
	d.uEdge = cfg.barDock == 1 ? ABE_TOP : ABE_BOTTOM;
	d.rc = m;
	auto cut = [&] { if (d.uEdge == ABE_TOP) d.rc.bottom = d.rc.top + high; else d.rc.top = d.rc.bottom - high; };
	cut();
	abFake = testing; // no teste, a área de trabalho da pessoa não muda
	if (abFake) { d.rc = mi.rcWork; cut(); }
	if (!abFake) {
		if (!abOn && !SHAppBarMessage(ABM_NEW, &d)) return;
		abOn = true;
		SHAppBarMessage(ABM_QUERYPOS, &d);
		cut();
		SHAppBarMessage(ABM_SETPOS, &d);
	}
	abOn = true;
	abRc = d.rc;
}
// Onde a barrinha deitada fica. Vazio: agora ela não aparece (a barra do Windows sumiu).
static RECT FlatRect()
{
	inWin = false;
	if (cfg.barDock == 3) {
		const WinBar b = WinBarGet();
		if (b.ok) {
			inWin = true;
			const int h = (int)(b.r.bottom - b.r.top) - 4, gap = 8;
			winK = min(K * 1.2f, h / FlatH());
			const bool mid = b.start - b.r.left > (b.r.right - b.r.left) / 6; // ícones no meio: o espaço livre é antes do Iniciar
			const int from = mid ? b.r.left + gap : b.apps + gap, to = mid ? b.start - gap : b.tray - gap, y = b.r.top + 2;
			const int w = cfg.oneHide ? (int)(40 * winK) : (int)ceilf(FlatW(max(160.f, (to - from) / winK)) * winK);
			const int x = cfg.dockT >= 0 ? b.r.left + (int)((b.r.right - b.r.left - w) * (cfg.dockT / 1000.f)) : mid ? to - w : from;
			return {x, y, x + w, y + (int)(FlatH() * winK)};
		}
		if (!testing) if (HWND t = FindWindowW(L"Shell_TrayWnd", nullptr)) { RECT q; if (GetWindowRect(t, &q) && q.right - q.left > q.bottom - q.top) return {}; }
	}
	RECT a = OneArea();
	const bool top = cfg.barDock == 1;
	const int w = cfg.oneHide ? Px(72) : (int)ceilf(FlatW((a.right - a.left) / K - 24) * K), h = Px(cfg.oneHide ? 18.f : FlatH());
	const int x = a.left + (int)((a.right - a.left - w) * (cfg.dockX / 1000.f));
	int y = top ? a.top + (cfg.oneHide ? 0 : Px(8)) : a.bottom - h - (cfg.oneHide ? 0 : Px(8));
	if (abOn) y = abRc.top + (abRc.bottom - abRc.top - h) / 2;
	return {x, y, x + w, y + h};
}
// Três vezes por segundo: acompanha a barra do Windows, que muda quando um programa abre, e volta para a frente dela.
static void FlatTick()
{
	if (!oneOn || !BarFlat()) return;
	RECT now, r = FlatRect();
	GetWindowRect(oneBar, &now);
	bool see = r.right > r.left;
	if (see && inWin && !testing) {
		// Jogo ou vídeo em tela cheia cobre a barra do Windows: a barrinha some junto.
		const HWND f = GetForegroundWindow();
		wchar_t c[40] = L"";
		RECT q;
		if (f && f != oneBar) {
			GetClassNameW(f, c, 40);
			MONITORINFO mi{sizeof mi};
			GetMonitorInfoW(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &mi);
			if (GetWindowRect(f, &q) && q.left <= mi.rcMonitor.left && q.top <= mi.rcMonitor.top && q.right >= mi.rcMonitor.right && q.bottom >= mi.rcMonitor.bottom && !(GetWindowLongPtrW(f, GWL_STYLE) & WS_CAPTION) && wcscmp(c, L"WorkerW") && wcscmp(c, L"Progman") && wcsncmp(c, L"Shell_", 6) && wcsncmp(c, L"Windows.UI.Core", 15) && wcsncmp(c, L"XamlExplorer", 12)) see = false;
		}
	}
	if (!see) { if (IsWindowVisible(oneBar)) { ShowWindow(oneBar, SW_HIDE); ShowWindow(oneTip, SW_HIDE); } return; }
	if (!IsWindowVisible(oneBar) || !EqualRect(&now, &r)) OnePlace();
	else if (inWin && !menuOn) SetWindowPos(oneBar, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}
static void FlatPaint(float w, float h)
{
	if (cfg.oneHide) {
		Icon(cfg.barDock == 1 ? L"\uE70D" : L"\uE70E", RectF(0, 0, w, h), 11, M().text);
		if (AnyLive() || OutState(O_REC)) Fill(RectF(w - 14, h / 2 - 3, 6, 6), 3, M().live);
		barHits.push_back({RectF(0, 0, w, h), [] { cfg.oneHide = false; oneAt = Now(); OnePlace(); }, nullptr, 0, L"Mostrar a barrinha"});
		return;
	}
	const bool live = AnyLive(), rec = OutState(O_REC) != 0;
	const FlatFit f = FlatOf(w + 1);
	float x = 18;
	const float y = (h - 36) / 2;
	if (live || rec) {
		const std::wstring c = Clock(live ? liveSince : recSince);
		Fill(RectF(14, h / 2 - 3, 6, 6), 3, M().live);
		Txt(c.compare(0, 2, L"00") == 0 ? c.substr(3) : c, RectF(24, 0, 36, h), 11, SEMI, M().text);
		x = 60;
	} else for (int i = 0; i < 2; i++) Fill(RectF(9 + i * 4.f, h / 2 - 8, 1.6f, 16), 1, M().faint);
	for (auto &q : f.v) {
		const RectF r(x, y, 36, 36);
		x += 40;
		if (q.snd >= 0) { BarSound(q.snd, r); continue; }
		Fill(r, 18, q.kind == 2 ? M().live : q.kind == 1 ? A().bg : barHot == q.tip ? M().raised : M().block);
		Icon(q.icon, r, 15, q.kind == 2 ? 0xFFFFFFFF : q.kind == 1 ? A().fg : M().text);
		barHits.push_back({r, q.fn, nullptr, 0, q.tip});
	}
	if (f.c.empty()) return;
	Fill(RectF(x + 2, h / 2 - 10, 1, 20), 0, M().border);
	x += 7;
	barHits.push_back({RectF(x, 0, f.c.size() * FLATC, h), [] { MenuUse(); OnePlace(); }, nullptr, 0, L"O que mostrar"});
	for (auto &q : f.c) {
		const float tw = TextW(q.t, 10, REG), vw = TextW(q.v, 12.5f, SEMI), room = FLATC - 6;
		Txt(q.t, RectF(x, h / 2 - 15, FLATC, 14), tw > room ? 10 * room / tw : 10.f, REG, M().soft, 1);
		Txt(q.v, RectF(x, h / 2 - 2, FLATC, 17), vw > room ? 12.5f * room / vw : 12.5f, SEMI, q.bad == 2 ? M().live : q.bad ? M().warn : M().text, 1);
		x += FLATC;
	}
}
static void BarForm(int d)
{
	cfg.barDock = d;
	cfg.oneBlock = false;
	cfg.oneHide = false;
	oneAt = Now();
	SaveCfg();
	OnePlace();
	Redraw();
}
static void BarAtItems(MenuB &b, int f)
{
	auto at = [&](const wchar_t *t, int d) { b.add(f, t, [d] { BarForm(d); }, !cfg.oneBlock && cfg.barDock == d); };
	at(L"Barrinha na lateral", 0);
	at(L"Barrinha no topo", 1);
	at(L"Barrinha embaixo", 2);
	at(L"Barrinha ao lado do Iniciar", 3);
	b.add(f, L"Bloco flutuante", [] { BlkForm(true); }, cfg.oneBlock);
	if (!BarFlat()) return;
	b.line(f);
#ifdef _WIN32
	if (cfg.barDock < 3) b.add(f, L"Reservar o espaço dela", [] { cfg.barRes = !cfg.barRes; SaveCfg(); OnePlace(); }, cfg.barRes);
#else
	if (cfg.barDock < 3) b.add(f, L"Reservar o espaço dela", [] { Falta(L"Reservar o espaço dela"); });
#endif
	else b.add(f, L"Colar no Iniciar", [] { cfg.dockT = -1; SaveCfg(); OnePlace(); }, cfg.dockT < 0);
}
static void MenuBarAt()
{
	MenuB b;
	BarAtItems(b, b.m);
	b.show();
	if (oneOn) OnePlace();
}
#include "barra.inl"
static float FlatW(float room) { return Novo() ? NvBarFit(room).w : FlatOf(room).w; }
static void BarPaint(float w, float h)
{
	barHits.clear();
	sndSpot[0] = sndSpot[1] = RectF();
	if (Novo() && !cfg.oneBlock && !cfg.oneHide) { NvBarPaint(w, h); return; }
	if (cfg.oneBlock) { BlkPaint(w, h); return; }
	if (BarFlat()) { FlatPaint(w, h); return; }
	if (cfg.oneHide) {
		Icon(L"\uE76B", RectF(0, 0, w, h), 11, M().text);
		barHits.push_back({RectF(0, 0, w, h), [] { cfg.oneHide = false; oneAt = Now(); OnePlace(); }, nullptr, 0, L"Mostrar a barrinha"});
		return;
	}
	bool live = AnyLive(), rec = OutState(O_REC) != 0;
	if (live || rec) {
		std::wstring c = Clock(live ? liveSince : recSince);
		Fill(RectF(w / 2 - 3, 10, 6, 6), 3, M().live);
		Txt(c.compare(0, 2, L"00") == 0 ? c.substr(3) : c, RectF(0, 18, w, 18), 11, SEMI, M().text, 1);
	} else for (int i = 0; i < 2; i++) Fill(RectF(w / 2 - 10, 16 + i * 6.f, 20, 2), 1, M().faint);
	float y = 42;
	auto btn = [&](const wchar_t *icon, const std::wstring &tip, int kind, std::function<void()> fn) {
		RectF q(w / 2 - 18, y, 36, 36);
		// kind: 0 parado, 1 ligado, 2 vermelho
		Fill(q, 18, kind == 2 ? M().live : kind == 1 ? A().bg : M().block);
		if (barHot == tip && !kind) Fill(q, 18, M().raised);
		Icon(icon, q, 15, kind == 2 ? 0xFFFFFFFF : kind == 1 ? A().fg : M().text);
		barHits.push_back({q, fn, nullptr, 0, tip});
		y += 40;
	};
	const auto items = BarItems();
	for (auto &q : items) {
		if (q.snd < 0) btn(q.icon, q.tip, q.kind, q.fn);
		else { BarSound(q.snd, RectF(w / 2 - 18, y, 36, 36)); y += 40; }
	}
	const int n = BarUseN();
	if (!n) return;
	auto c = UseCells();
	while ((int)c.size() > n) c.erase(std::min_element(c.begin(), c.end(), [](const UseCell &a, const UseCell &b) { return a.keep < b.keep; }));
	Fill(RectF(w / 2 - 14, y + 4, 28, 1), 0, M().border);
	y += 9;
	barHits.push_back({RectF(0, y, w, c.size() * BARC), [] { MenuUse(); OnePlace(); }, nullptr, 0, L"O que mostrar"});
	for (auto &q : c) {
		const float tw = TextW(q.t, 10, REG), vw = TextW(q.v, 12.5f, SEMI), room = w - 12;
		Txt(q.t, RectF(2, y, w - 4, 14), tw > room ? 10 * room / tw : 10.f, REG, M().soft, 1);
		Txt(q.v, RectF(0, y + 13, w, 17), vw > room ? 12.5f * room / vw : 12.5f, SEMI, q.bad == 2 ? M().live : q.bad ? M().warn : M().text, 1);
		y += BARC;
	}
}
// A barrinha é uma pílula lisa com cara de vidro molhado: luz em cima, borda brilhante e cantos de verdade.
static void BarDraw()
{
	static Dib d;
	RECT rc;
	GetClientRect(oneBar, &rc);
	if (!oneOn || rc.right < 12 || rc.bottom < 12) return;
	d.size(rc.right, rc.bottom);
	memset(d.bits, 0, (size_t)d.w * d.h * 4);
	{
		Bitmap bmp(d.w, d.h, d.w * 4, PixelFormat32bppPARGB, (BYTE *)d.bits);
		Graphics g(&bmp), *keep = G;
		const float k = BarK();
		const bool block = cfg.oneBlock && !cfg.oneHide;
		g.ScaleTransform(k, k);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.SetTextRenderingHint(TextRenderingHintAntiAlias);
		G = &g;
		bool was = moving, dark = DarkMode();
		float w = d.w / k, h = d.h / k;
		auto pill = [block](GraphicsPath &p, RectF q) {
			float D = min(min(q.Width, q.Height), block ? 72.f : 9999.f);
			p.AddArc(q.X, q.Y, D, D, 180, 90); p.AddArc(q.GetRight() - D, q.Y, D, D, 270, 90);
			p.AddArc(q.GetRight() - D, q.GetBottom() - D, D, D, 0, 90); p.AddArc(q.X, q.GetBottom() - D, D, D, 90, 90);
			p.CloseFigure();
		};
		if (Novo()) { // lisa: sem reflexo e sem borda brilhante
			Fill(RectF(0, 0, w, h), min(min(w, h) / 2, block ? 36.f : 9999.f), ((Glass() ? PopTint() : M().panel) & 0xFFFFFF) | (block ? 0xFF000000 : 0xF4000000));
		} else {
		DWORD base = (Glass() ? PopTint() : M().panel) | 0xFF000000, thick = Glass() ? (cfg.mode == 6 ? 0xA8000000 : 0x96000000) : 0xF2000000;
		GraphicsPath body, rim, wet;
		pill(body, RectF(.5f, .5f, w - 1, h - 1));
		LinearGradientBrush b(PointF(0, -1), PointF(0, h + 1), Color((Mix(base, 0xFFFFFFFF, dark ? .13f : .5f) & 0xFFFFFF) | thick), Color((base & 0xFFFFFF) | thick));
		REAL f[] = {0, .75f, 1, .8f}, at[] = {0, .22f, .7f, 1};
		b.SetBlend(f, at, 4);
		g.FillPath(&b, &body);
		// Reflexo no alto, como uma gota.
		float gh = min(h * .4f, w * .62f);
		pill(wet, RectF(w * .13f, 2.5f, w * .74f, gh));
		LinearGradientBrush q(PointF(0, 1.5f), PointF(0, gh + 3.5f), Color(dark ? 0x38FFFFFF : 0xB0FFFFFF), Color(0x00FFFFFF));
		if (!block) g.FillPath(&q, &wet);
		// A borda pega luz em cima e um pouco embaixo.
		pill(rim, RectF(1.2f, 1.2f, w - 2.4f, h - 2.4f));
		LinearGradientBrush e(PointF(0, 0), PointF(0, h), Color(dark ? 0x80FFFFFF : 0xFFFFFFFF), Color(dark ? 0x4CFFFFFF : 0x30000000));
		REAL f2[] = {0, .9f, 1, 1}, at2[] = {0, .25f, .8f, 1};
		e.SetBlend(f2, at2, 4);
		Pen p(&e, 1.2f);
		g.DrawPath(&p, &rim);
		}
		BarPaint(w, h);
		moving = was;
		G = keep;
	}
	GdiFlush();
	POINT z{};
	SIZE sz{d.w, d.h};
	BLENDFUNCTION bf{AC_SRC_OVER, 0, (BYTE)(cfg.oneBlock || BarFlat() ? 255 * Out4(Prog(oneAt, 320)) : 255), AC_SRC_ALPHA};
	UpdateLayeredWindow(oneBar, nullptr, nullptr, &sz, d.dc, &z, 0, &bf, ULW_ALPHA);
}
// A live acompanha a mão até 30 vezes por segundo; o lugar final é acertado ao soltar.
static void LiveSoon()
{
	static double last;
	if (Now() - last < 33) return;
	last = Now();
	OneToLive();
}
static std::wstring TipText()
{
	if (cfg.oneBlock) for (int k = 0; k < 2; k++) if (barHot == VOZ_ON[k]) return k ? L"Som do PC. Arraste para o volume, clique para deixar mudo." : L"Microfone. Arraste para o volume, clique para deixar mudo.";
	if (barHot == VOZ_OFF[0]) return L"Microfone mudo. Clique para ligar.";
	if (barHot == VOZ_OFF[1]) return L"Som do PC mudo. Clique para ligar.";
	if (barHot == VOZ_ON[0]) return L"Microfone em " + SndText(-1) + L". Clique para deixar mudo, role para o volume.";
	if (barHot == VOZ_ON[1]) return L"Som do PC em " + SndText(-2) + L". Clique para deixar mudo, role para o volume.";
	return barHot;
}
static void TipPlace()
{
	RectF at;
	for (auto &t : barHits) if (t.id == barHot) at = t.r;
	HDC dc = GetDC(nullptr);
	Graphics g(dc);
	G = &g;
	int tw = Px(TextW(TipText(), 13, SEMI) + 28);
	G = nullptr;
	ReleaseDC(nullptr, dc);
	RECT b;
	GetWindowRect(oneBar, &b);
	int tx = b.left - tw - Px(8), ty = b.top + Px(at.Y + at.Height / 2 - 16);
	if (cfg.oneBlock) {
		// No bloco a dica fica fora dele, em cima ou embaixo, sem tapar os botões.
		MONITORINFO mi{sizeof mi};
		GetMonitorInfoW(MonitorFromWindow(oneBar, MONITOR_DEFAULTTONEAREST), &mi);
		const float k = BarK();
		tx = max<int>(mi.rcWork.left, min<int>(mi.rcWork.right - tw, b.left + (int)((at.X + at.Width / 2) * k) - tw / 2));
		ty = b.top - Px(40);
		if (ty < mi.rcWork.top) ty = b.bottom + Px(8);
	}
	if (BarFlat()) {
		MONITORINFO mi{sizeof mi};
		GetMonitorInfoW(MonitorFromWindow(oneBar, MONITOR_DEFAULTTONEAREST), &mi);
		tx = max<int>(mi.rcMonitor.left, min<int>(mi.rcMonitor.right - tw, b.left + (int)((at.X + at.Width / 2) * BarK()) - tw / 2));
		ty = cfg.barDock == 1 ? b.bottom + Px(8) : b.top - Px(40);
	}
	SetWindowPos(oneTip, HWND_TOPMOST, tx, ty, tw, Px(32), SWP_NOACTIVATE | SWP_SHOWWINDOW);
	InvalidateRect(oneTip, nullptr, FALSE);
}
static LRESULT CALLBACK OneProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	static POINT from;
	static RECT was;
	static int drag; // 1 pode arrastar, 2 arrastando, 3 mudando o tamanho
	static int cam0[3]; // onde a webcam estava e a largura dela
	static int blk0[3], corner, sound; // o mesmo para o bloco; o canto puxado; o som sob o mouse
	bool bar = h == oneBar, tip = h == oneTip;
	int c = h == card[1];
	// Na bolinha, a beirada muda o tamanho e o meio arrasta.
	auto rim = [&](POINT p) {
		RECT r;
		GetWindowRect(h, &r);
		float dx = fabsf(p.x - (r.left + r.right) / 2.f) / max<LONG>(1, r.right - r.left) * 2, dy = fabsf(p.y - (r.top + r.bottom) / 2.f) / max<LONG>(1, r.bottom - r.top) * 2;
		return (cfg.shape == SHAPE_ROUND || cfg.shape == SHAPE_HEX ? sqrtf(dx * dx + dy * dy) : max(dx, dy)) > .84f;
	};
	LRESULT out;
	if (ChatProc(h, m, w, l, out)) return out;
	switch (m) {
	case WM_APP + 30: if (w == ABN_POSCHANGED) { abKey = {}; OnePlace(); } return 0;
	case WM_ERASEBKGND: return 1;
	case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
	case WM_NCHITTEST: if (h == cardView[0] || tip) return HTTRANSPARENT; break;
	case WM_PAINT:
		if (h == cardView[0] || c || h == liftW || h == tipW || h == oneChatW || bar) break;
		PaintOver(h, [&](float cw, float ch) {
			if (tip) { Txt(TipText(), RectF(0, 0, cw, ch), 13, SEMI, M().text, 1); return; }
			Txt(cfg.view == 1 ? L"Na live, horizontal" : L"Na live", RectF(12, 4, cw - 50, 26), 12, SEMI, M().text);
			Icon(L"\uE711", RectF(cw - 32, 4, 24, 26), 10, M().soft);
		});
		return 0;
	case WM_TIMER:
		if (w == 3) { if (oneOn) KillTimer(h, 3); else OneByeStep(); return 0; }
		if (w == 2) {
			// Medidores: sobem na hora e descem macio.
			bool change = false;
			for (int k = 0; k < 2; k++) {
				float now = *SndOn(-1 - k) ? min(1.f, max(0.f, (SndDb(-1 - k) + 50) / 50)) : 0, was = sndNow[k];
				sndNow[k] = max(now, was - .07f);
				change = change || (fabsf(sndNow[k] - was) > .004f && (!k || !Novo() || cfg.oneBlock)); // a barrinha nova só mostra o microfone
			}
			static int tick;
			if (tick % 10 == 0) FlatTick();
			if (++tick % 30 == 0 && OneUse()) change = true; // o consumo anda uma vez por segundo
			if (Novo()) { change = BarGlow() || change || (tick % (cfg.calm ? 15 : 3) == 0 && (AnyLive() || OutState(O_REC))); ChatOver(); }
			if (change && !cfg.oneHide) BarDraw();
			return 0;
		}
		OnePlace();
		return 0;
	case WM_LBUTTONDOWN: {
		if (c && cfg.camLock) return 0; // trancada: não sai do lugar
		GetCursorPos(&from);
		if (testing) { from = {GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &from); }
		GetWindowRect(h, &was);
		cam0[0] = cfg.oneX; cam0[1] = cfg.oneY; cam0[2] = cfg.oneW;
		drag = 1;
		sound = 0;
		if (bar && cfg.oneBlock) {
			blk0[0] = cfg.blkX; blk0[1] = cfg.blkY; blk0[2] = cfg.blkS;
			corner = BlkCorner(from);
			if (corner) drag = 4;
			else if (!cfg.oneHide) for (int k = 0; k < 2; k++) if (*SndOn(-1 - k) && sndSpot[k].Contains(GET_X_LPARAM(l) / BarK(), GET_Y_LPARAM(l) / BarK())) sound = -1 - k;
		}
		if (c && rim(from)) drag = 3;
		SetCapture(h);
		return 0;
	}
	case WM_SETCURSOR:
		if (bar && cfg.oneBlock) {
			POINT p;
			GetCursorPos(&p);
			const int e = drag == 4 ? corner : drag ? 0 : BlkCorner(p);
			SetCursor(Cur(e == 3 || e == 12 ? IDC_SIZENWSE : e ? IDC_SIZENESW : drag == 2 ? IDC_SIZEALL : IDC_ARROW));
			return TRUE;
		}
		if (c && cfg.camLock) { SetCursor(Cur(IDC_ARROW)); return TRUE; }
		if (!bar && c && !drag) {
			POINT p;
			RECT r;
			GetCursorPos(&p);
			GetWindowRect(h, &r);
			SetCursor(Cur(!rim(p) ? IDC_SIZEALL : (p.x > (r.left + r.right) / 2) == (p.y > (r.top + r.bottom) / 2) ? IDC_SIZENWSE : IDC_SIZENESW));
			return TRUE;
		}
		break;
	case WM_MOUSEMOVE: {
		POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}, q = p;
		ClientToScreen(h, &p);
		if (drag) {
			int dx = p.x - from.x, dy = p.y - from.y;
			if (drag == 3) {
				// Cresce e encolhe a partir do centro.
				float cx = cam0[0] + cam0[2] / 2.f, cy = cam0[1] + BallH(cam0[2]) / 2.f;
				float f = hypotf(p.x - cx, p.y - cy) / max(1.f, hypotf(from.x - cx, from.y - cy));
				cfg.oneW = min(Px(1200), max(Px(80), (int)(cam0[2] * f)));
				cfg.oneX = (int)(cx - cfg.oneW / 2.f);
				cfg.oneY = (int)(cy - BallH(cfg.oneW) / 2.f);
				ballSizing = true;
				BallAsk();
				BallDraw();
				LiveSoon();
				return 0;
			}
			if (drag == 4) {
				// Cresce por igual; o canto do outro lado fica parado.
				const int w0 = was.right - was.left, h0 = was.bottom - was.top;
				const float fx = (w0 + (corner & 4 ? dx : -dx)) / (float)w0, fy = (h0 + (corner & 8 ? dy : -dy)) / (float)h0;
				ShowWindow(oneTip, SW_HIDE);
				blkHeld = true;
				cfg.blkS = min(170, max(75, (int)lroundf(blk0[2] * max(fx, fy))));
				const float z = K * cfg.blkS / 100.f;
				cfg.blkX = corner & 1 ? was.right - (int)lroundf(BLKW * z) : was.left;
				cfg.blkY = corner & 2 ? was.bottom - (int)lroundf(BlkH() * z) : was.top;
				OnePlace();
				return 0;
			}
			if (sound && (drag == 5 || abs(dy) > Px(4))) {
				static float from5;
				if (drag != 5) { drag = 5; from5 = min(1.f, max(0.f, *SndVol(sound))); }
				SndSet(sound, min(1.f, max(0.f, from5 - dy / (sndSpot[-1 - sound].Height * BarK()))));
				BarDraw();
				return 0;
			}
			if (drag == 1 && abs(dx) + abs(dy) > Px(5)) { drag = 2; ShowWindow(oneTip, SW_HIDE); SetCursor(Hand(true)); }
			if (drag < 2) return 0;
			if (cfg.oneBlock && !c) {
				if (!bar) return 0;
				blkHeld = true;
				cfg.blkX = blk0[0] + dx;
				cfg.blkY = blk0[1] + dy;
				OnePlace();
				return 0;
			}
			if (bar && BarFlat()) {
				// Deitada, ela anda na linha dela.
				MONITORINFO mi{sizeof mi};
				GetMonitorInfoW(MonitorFromRect(&was, MONITOR_DEFAULTTONEAREST), &mi);
				const RECT a = inWin ? WinBarGet().r : OneArea();
				const int room = max<int>(1, a.right - a.left - (was.right - was.left));
				(inWin ? cfg.dockT : cfg.dockX) = min(1000, max(0, (int)lroundf((was.left + dx - a.left) * 1000.f / room)));
				OnePlace();
				return 0;
			}
			if (bar || !c) {
				RECT a = OneArea(), b;
				GetWindowRect(oneBar, &b);
				int room = max<int>(1, a.bottom - a.top - (b.bottom - b.top));
				static int start;
				static POINT key;
				if (key.x != from.x || key.y != from.y) { key = from; start = cfg.barY; }
				cfg.barY = min(1000, max(0, start + dy * 1000 / room));
			} else {
				cfg.oneX = cam0[0] + dx;
				cfg.oneY = cam0[1] + dy;
				SetWindowPos(h, nullptr, was.left + dx, was.top + dy, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
				LiveSoon();
				return 0;
			}
			OnePlace();
			return 0;
		}
		if (bar) {
			std::wstring hot;
			for (auto &t : barHits) if (t.r.Contains(q.x / BarK(), q.y / BarK())) hot = t.id;
			if (hot != barHot) {
				barHot = hot;
				BarDraw();
				if (hot.empty()) ShowWindow(oneTip, SW_HIDE);
				else TipPlace();
			}
			TRACKMOUSEEVENT te{sizeof te, TME_LEAVE, h, 0};
			TrackMouseEvent(&te);
		}
		return 0;
	}
	case WM_MOUSELEAVE: barHot.clear(); ShowWindow(oneTip, SW_HIDE); if (bar) BarDraw(); return 0;
	case WM_LBUTTONUP: {
		int d = drag;
		drag = 0;
		blkHeld = false;
		ReleaseCapture();
		const float kb = bar ? BarK() : K;
		float x = GET_X_LPARAM(l) / kb, y = GET_Y_LPARAM(l) / kb;
		if (d == 1 && bar) {
			for (auto &t : barHits) if (t.r.Contains(x, y)) { auto fn = t.fn; barHot.clear(); ShowWindow(oneTip, SW_HIDE); fn(); break; }
		} else if (d == 1 && !tip && !c && y < 32 && x > (was.right - was.left) / K - 36) cfg.oneMini = false;
		ballSizing = false;
		if (c && d > 1) {
			OneToLive();
			// Com moldura, tudo para junto na beirada da live: a janelinha volta para onde ficou.
			if (ballBox[2] - ballBox[0] > 1.01f || ballBox[3] - ballBox[1] > BallH(1000) / 1000.f + .01f) LiveToOne();
		}
		SaveCfg();
		OnePlace();
		return 0;
	}
	case WM_CAPTURECHANGED: drag = 0; blkHeld = false; if (c) ballSizing = false; return 0;
	case WM_RBUTTONUP: {
		const float kb = bar ? BarK() : K;
		float x = GET_X_LPARAM(l) / kb, y = GET_Y_LPARAM(l) / kb;
		int s = !bar || cfg.oneHide ? -1 : sndSpot[0].Contains(x, y) ? 0 : sndSpot[1].Contains(x, y) ? 1 : -1;
		if (s >= 0) { ShowWindow(oneTip, SW_HIDE); MenuSound(s == 0); OnePlace(); }
		else if (!tip) MenuOne();
		return 0;
	}
	case WM_LBUTTONDBLCLK: return 0;
	case WM_MOUSEWHEEL:
		if (c) {
			if (cfg.camLock) return 0;
			int o = cfg.oneW, oh = BallH(o);
			cfg.oneW = min(Px(1200), max(Px(80), (int)(o * (GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1.08f : 1 / 1.08f))));
			cfg.oneX += (o - cfg.oneW) / 2;
			cfg.oneY += (oh - BallH(cfg.oneW)) / 2;
			BallDraw();
			OnePlace();
			OneToLive();
		} else if (bar) {
			// Rodinha em cima do microfone ou do som do PC: volume.
			POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
			ScreenToClient(h, &p);
			const float kb = BarK();
			int e = cfg.oneHide ? 0 : sndSpot[0].Contains(p.x / kb, p.y / kb) ? -1 : sndSpot[1].Contains(p.x / kb, p.y / kb) ? -2 : 0;
			if (!e) return 0;
			SndSet(e, min(1.f, max(0.f, *SndVol(e) + (GET_WHEEL_DELTA_WPARAM(w) > 0 ? .05f : -.05f))));
			SaveCfg();
			if (IsWindowVisible(oneTip)) TipPlace();
			InvalidateRect(h, nullptr, FALSE);
		}
		return 0;
	}
	return DefWindowProcW(h, m, w, l);
}

// ---------- webcam arrastada na prévia ----------
// Encaixe: perto do lado de outra peça, a arrastada se oferece para ficar colada nele.
// Se não couber, a vizinha anda o que faltar (ou encolhe um pouco), a não ser que esteja trancada.
static int dockEl = -1; // a vizinha
// Enfeite: fica em cima ou ao lado das outras peças, no canto que a pessoa quiser, e nunca tira a webcam do lugar.
static bool Deco(int e)
{
	const Item *t = e >= 10 ? ItemOf(e) : nullptr;
	return t ? t->type == IT_NOW || t->type == IT_TEXT || t->type == IT_FOLLOW || t->type == IT_IMAGE : e > 0;
}
static bool DockFind(int el, int k, float rx, float ry, float cw, float ch, float thr, DockBox &me, DockBox &to)
{
	const float W = (float)CW_[k], H = (float)CH_[k];
	const int mine = GrpOf(el);
	const bool deco = Deco(el);
	float best = 1e9f;
	int who = -1;
	for (int o : cfg.z) {
		float ox, oy, ow, oh;
		if (o == el || ElStuck(o) || (mine && GrpOf(o) == mine) || !ElSeen(o) || !ElRect(o, k, ox, oy, ow, oh)) continue;
		if (ow > W * .92f && oh > H * .92f) continue; // é um fundo
		const bool fixed = ElFixed(o, k);
		for (int side = 0; side < 4; side++) { // embaixo, em cima, à direita, à esquerda
			const bool tall = side < 2;
			// Tudo no eixo do encaixe: p é a posição, n o tamanho, L o limite; q e m são do outro eixo.
			const float L = tall ? H : W, n = tall ? ch : cw, on = tall ? oh : ow, op = tall ? oy : ox, p = tall ? ry : rx;
			const float q = tall ? rx : ry, m = tall ? cw : ch, oq = tall ? ox : oy, om = tall ? ow : oh, Q = tall ? W : H;
			if (min(q + m, oq + om) - max(q, oq) < .35f * min(m, om)) continue;
			const bool after = !(side & 1);
			// d: quanto falta para encostar; negativo é por cima da vizinha.
			float d = after ? p - (op + on) : op - (p + n);
			const float room = after ? L - op - on : op;
			if (deco && (room < n || fabsf(d) > thr * .4f)) continue; // o enfeite só gruda encostando de verdade
			// Sem espaço daquele lado, puxar contra a borda também vale.
			if (d > thr && room >= n) continue;
			if (room < n && (after ? p > L - .9f * n : p < -.1f * n)) d = 0;
			if (d < -.5f * n) continue;
			if (fabsf(d) >= best) continue;
			float nn = on, np = op;
			if (after ? op + on + n > L : op < n) {
				if (fixed) continue;
				if (on + n > L) {
					if (!tall) continue;
					nn = L - n;
					if (nn < on * .4f) continue;
				}
				np = after ? min(op, L - n - nn) : max(op, n);
			}
			const float f = nn / on, oq2 = oq + om * (1 - f) / 2;
			const float to_ = after ? np + nn : np - n;
			float qq = min(Q - m, max(0.f, q));
			if (deco) {
				// Vale o que estiver mais perto: uma ponta, a outra ou o meio. Longe dos três, fica onde soltou.
				float near_ = thr * .55f;
				for (float v : {oq, oq + om - m}) if (fabsf(q - v) < near_) { near_ = fabsf(q - v); qq = min(Q - m, max(0.f, v)); }
				if (const float v = oq + om / 2 - m / 2; fabsf(q - v) < min(near_, thr * .2f)) qq = min(Q - m, max(0.f, v));
			} else if (fabsf(q + m / 2 - oq - om / 2) < .08f * Q) qq = min(Q - m, max(0.f, oq + om / 2 - m / 2));
			else if (fabsf(q - oq) < thr) qq = oq;
			else if (fabsf(q + m - oq - om) < thr) qq = min(Q - m, max(0.f, oq + om - m));
			best = fabsf(d);
			who = o;
			me = tall ? DockBox{qq, to_, cw, ch} : DockBox{to_, qq, cw, ch};
			to = fabsf(np - op) < 1 && f > .999f ? DockBox{} : tall ? DockBox{oq2, np, om * f, nn} : DockBox{np, oq, nn, om};
		}
	}
	if (who != dockEl) { dockEl = who; if (who >= 0) Say(L"Solte aqui"); }
	return who >= 0;
}
static void PreSet(int e) { if (e != preEl) { preEl = e; Redraw(); } }
static void DockHide(int k) { dockEl = -1; dockMe[k] = DockBox{}; dockTo[k] = DockBox{}; }
// Soltou: abre o espaço e encaixa.
static void DockDrop(int el, int k)
{
	const DockBox a = dockMe[k], b = dockTo[k];
	const int o = dockEl;
	DockHide(k);
	if (o < 0 || a.w <= 0) return;
	if (b.w > 0) ElPlace(o, k, b.x, b.y, b.h);
	ElPlace(el, k, a.x, a.y, a.h);
}
static LRESULT CALLBACK PreviewProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	static int mode = -1; // 0 a 3 puxa um canto, 4 arrasta, 5 a 8 corta um lado: esquerda, cima, direita, baixo
	static float dx, dy;
	if (h == preview[2] || h == preview[3]) { // o que está no ar: só mostra
		if (m == WM_RBUTTONUP) MenuTrans();
		return DefWindowProcW(h, m, w, l);
	}
	if (h == preview[4]) { // a câmera no painel: um clique abre inteira
		if (m == WM_LBUTTONUP) { dashFull = !dashFull; StartFade(); Redraw(); return 0; }
		if (m == WM_RBUTTONUP) { MenuCam(cfg.view == 1); return 0; }
		if (m == WM_SETCURSOR) { SetCursor(Cur(IDC_HAND)); return TRUE; }
		return DefWindowProcW(h, m, w, l);
	}
	int k = h == preview[1];
	RECT rc;
	GetClientRect(h, &rc);
	float s = CW_[k] / (float)max<LONG>(rc.right, 1), x = 0, y = 0, cw = 1, ch = 1;
	s /= pvZ[k];
	const float ox0 = pvX[k] * CW_[k], oy0 = pvY[k] * CH_[k];
	float mx = ox0 + GET_X_LPARAM(l) * s, my = oy0 + GET_Y_LPARAM(l) * s;
	// Zoom: Ctrl com a rodinha. Com zoom, o botão do meio arrasta a prévia.
	static bool pan;
	static POINT panAt;
	if (m == WM_MOUSEWHEEL && GET_KEYSTATE_WPARAM(w) & MK_CONTROL) {
		POINT q{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		ScreenToClient(h, &q);
		ZoomSet(pvZ[k] * (GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1.2f : 1 / 1.2f), k, q.x / (float)max<LONG>(rc.right, 1), q.y / (float)max<LONG>(rc.bottom, 1));
		return 0;
	}
	if (pan) {
		if (m == WM_MOUSEMOVE) {
			const POINT q{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
			const float top = 1 - 1 / pvZ[k];
			pvX[k] = min(top, max(0.f, pvX[k] - (q.x - panAt.x) * s / CW_[k]));
			pvY[k] = min(top, max(0.f, pvY[k] - (q.y - panAt.y) * s / CH_[k]));
			panAt = q;
			SetCursor(Cur(IDC_SIZEALL));
			return 0;
		}
		if (m == WM_LBUTTONUP || m == WM_MBUTTONUP) { pan = false; ReleaseCapture(); return 0; }
		if (m == WM_CAPTURECHANGED) pan = false;
	}
	auto panGo = [&] { pan = true; panAt = {GET_X_LPARAM(l), GET_Y_LPARAM(l)}; SetFocus(wnd); SetCapture(h); };
	if (m == WM_MBUTTONDOWN && pvZ[k] > 1.001f && !GetCapture()) { panGo(); return 0; }
	static int el; // peça debaixo do mouse
	static int press = -1; // onde o clique começou
	static float pressX, pressY;
	auto part = [&] {
		float t = 14 * s;
		for (int i = 0; i < 4; i++)
			if (fabsf(mx - (i & 1 ? x + cw : x)) < t && fabsf(my - (i & 2 ? y + ch : y)) < t) return i;
		// Cortar: puxe o meio de um lado. Segurando Alt, vale o lado inteiro, como no OBS.
		if (ElCut(el, k)) {
			const bool alt = GetKeyState(VK_MENU) < 0;
			const float u = 13 * s, n = 8 * s, X = x + cw / 2, Y = y + ch / 2;
			const bool ax = alt ? mx > x && mx < x + cw : cw > 6 * u && fabsf(mx - X) < u, ay = alt ? my > y && my < y + ch : ch > 6 * u && fabsf(my - Y) < u;
			if (ay && fabsf(mx - x) < n) return 5;
			if (ax && fabsf(my - y) < n) return 6;
			if (ay && fabsf(mx - x - cw) < n) return 7;
			if (ax && fabsf(my - y - ch) < n) return 8;
		}
		return mx > x && mx < x + cw && my > y && my < y + ch ? 4 : -1;
	};
	if (framing) {
		static bool on;
		static float ox, oy;
		switch (m) {
		case WM_SETCURSOR: SetCursor(Cur(IDC_SIZEALL)); return TRUE;
		case WM_LBUTTONDOWN: SetFocus(wnd); if (frK != k) { frK = k; Redraw(); } if (FrSplit(k)) frPart = SplitPart(my / CH_[k]); if (FrFixed(k)) { Say(L"Trancado no lugar.", true); return 0; } on = true; ox = FrX(k) - mx / CW_[k]; oy = FrY(k) - my / CH_[k]; SetCapture(h); return 0;
		case WM_MOUSEMOVE:
			camHover = false;
			camSel = -1;
			if (on && w & MK_LBUTTON) {
				float nx = ox + mx / CW_[k], ny = oy + my / CH_[k];
				// Encosta no meio e nas bordas da imagem.
				const float edge = fabsf(1 - FrZ(k) / 100.f) / 2;
				for (float *v : {&nx, &ny}) { for (float g : {0.f, edge, -edge}) if (fabsf(*v - g) < .012f) { *v = g; break; } }
				FrX(k) = min(3.f, max(-3.f, nx));
				FrY(k) = min(3.f, max(-3.f, ny));
				ApplyScene();
			}
			return 0;
		case WM_LBUTTONUP: if (on) { on = false; ReleaseCapture(); SaveCfg(); } return 0;
		case WM_MOUSEWHEEL: frK = k; if (FrSplit(k)) { POINT q{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ScreenToClient(h, &q); frPart = SplitPart(q.y * s / CH_[k]); } FrameZoom(k, GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1.05f : 1 / 1.05f); return 0;
		case WM_RBUTTONUP: FrameEnd(); return 0;
		}
	}
	// Modo dividido: a linha entre a webcam e a tela sobe e desce.
	static bool cut;
	if (FrSplit(k) && !SceneLocked() && mode < 0) {
		float H = (float)CH_[k], line = H * (StandNow() == 1 ? cfg.vCut : 100 - cfg.vCut) / 100;
		bool near_ = fabsf(my - line) < 12 * s;
		if (m == WM_LBUTTONDOWN && near_) { cut = true; SetFocus(wnd); SetCapture(h); return 0; }
		if (m == WM_LBUTTONUP && cut) { cut = false; ReleaseCapture(); SaveCfg(); return 0; }
		if (m == WM_CAPTURECHANGED) cut = false;
		if (m == WM_MOUSEMOVE && (cut || near_)) {
			SetCursor(Cur(IDC_SIZENS));
			camHover = false;
			if (cut) {
				int v = (int)lroundf(100 * (StandNow() == 1 ? my : H - my) / H);
				if (abs(v - 32) < 2) v = 32; // aqui cabe a webcam inteira
				cfg.vCut = min(75, max(15, v));
				ApplyScene();
			}
			return 0;
		}
	} else cut = false;
	bool can = false;
	int at = -1;
	if (mode >= 0) can = ElRect(el, k, x, y, cw, ch);
	else if (m == WM_MOUSEMOVE || m == WM_LBUTTONDOWN || m == WM_RBUTTONUP)
		for (int i = (int)cfg.z.size() - 1; i >= 0 && !can; i--) {
			int e = cfg.z[i];
			if (ElStuck(e) || !ElSeen(e) || !ElRect(e, k, x, y, cw, ch)) continue;
			const int keep = el;
			el = e;
			if ((at = part()) < 0) { el = keep; continue; }
			can = true;
		}
	bool lock = ElFixed(el, k);
	// Fora do Enquadrar também dá: arrastar o fundo da versão em pé escolhe o que fica no centro.
	static int slide; // 1 apertou, 2 arrastando
	static float sx, sy, px0, py0;
	if (!slide && mode < 0 && FrSplit(k)) frPart = SplitPart(my / CH_[k]);
	// Uma peça trancada não atrapalha: o arrasto passa por ela e pega o fundo.
	const bool slides = (!can || lock) && mode < 0 && !FrFixed(k) && (k == 1 || FrZ(k) != 100) && pvZ[k] < 1.001f && !SceneLocked() && !(paused && !cfg.two) && (FrCam() || FrSplit(k) || cfg.screenOn);
	if (slide) {
		if (m == WM_MOUSEMOVE && w & MK_LBUTTON) {
			if (slide == 1 && fabsf(mx - sx) + fabsf(my - sy) > 8 * s) slide = 2;
			if (slide == 2) {
				float ax = 3, ay = 3;
				if (!FrCam() && !FrSplit(k)) ScreenSpare(k, ax, ay);
				FrX(k) = min(ax, max(-ax, px0 + (mx - sx) / CW_[k]));
				FrY(k) = min(ay, max(-ay, py0 + (my - sy) / CH_[k]));
				ApplyScene();
			}
			SetCursor(Cur(IDC_SIZEALL));
			return 0;
		}
		if (m == WM_LBUTTONUP) {
			const bool moved = slide == 2;
			slide = 0;
			ReleaseCapture();
			if (moved) { press = -1; SaveCfg(); Say(L"Enquadramento guardado."); return 0; }
		}
		if (m == WM_CAPTURECHANGED || m == WM_MOUSEMOVE) slide = 0;
	}
	// A imagem da tela na vertical muda de tamanho pelos cantos, como qualquer outra peça.
	static int grow = -1;
	static float gax, gay, gcx, gcy, gz, gfx, gfy, gfw, gfh;
	const bool shot = (slides || grow >= 0) && k == 1 && !FrCam() && !FrSplit(k);
	float vx, vy, vw, vh;
	auto corner = [&] {
		if (!shot || !ShotRect(k, vx, vy, vw, vh)) return -1;
		for (int i = 0; i < 4; i++) if (fabsf(mx - (i & 1 ? vx + vw : vx)) < 26 * s && fabsf(my - (i & 2 ? vy + vh : vy)) < 26 * s) return i;
		return -1;
	};
	if (grow >= 0) {
		if (m == WM_MOUSEMOVE && w & MK_LBUTTON) {
			// O canto oposto fica parado. Nos lados que passam da borda, só a outra medida conta.
			const bool ox = gfw > CW_[k] + 2, oy = gfh > CH_[k] + 2;
			const float rx = (mx - gax) / (gcx - gax), ry = (my - gay) / (gcy - gay);
			float z = gz * max(.02f, ox && !oy ? ry : oy && !ox ? rx : max(rx, ry));
			for (int to : {100, ShotFit(k)}) if (!(w & MK_CONTROL) && fabsf(z - to) < 2.5f) z = (float)to;
			const int zi = min(500, max(25, (int)lroundf(z)));
			const float q = zi / gz, W = (float)CW_[k], H = (float)CH_[k];
			cfg.frZ[k] = zi;
			float ax = 3, ay = 3;
			ScreenSpare(k, ax, ay);
			cfg.frX[k] = min(ax, max(-ax, (gax - (gax - gfx) * q + gfw * q / 2 - W / 2) / W));
			cfg.frY[k] = min(ay, max(-ay, (gay - (gay - gfy) * q + gfh * q / 2 - H / 2) / H));
			ApplyScene();
			SetCursor(Cur(grow == 0 || grow == 3 ? IDC_SIZENWSE : IDC_SIZENESW));
			return 0;
		}
		grow = -1;
		if (m == WM_LBUTTONUP) { ReleaseCapture(); press = -1; SaveCfg(); Say(L"Enquadramento guardado."); return 0; }
	}
	if (m == WM_LBUTTONDOWN && slides) if (const int g = corner(); g >= 0) {
		grow = g; frK = k;
		gax = g & 1 ? vx : vx + vw; gay = g & 2 ? vy : vy + vh;
		gcx = g & 1 ? vx + vw : vx; gcy = g & 2 ? vy + vh : vy;
		gz = (float)cfg.frZ[k];
		ShotFull(k, gfx, gfy, gfw, gfh);
		SetFocus(wnd);
		SetCapture(h);
		return 0;
	}
	if (m == WM_LBUTTONDOWN && slides) {
		slide = 1; sx = mx; sy = my; px0 = FrX(k); py0 = FrY(k); frK = k;
		SetFocus(wnd);
		press = can ? el : FrSplit(k) && !frPart ? 0 : -1;
		pressX = mx; pressY = my;
		SetCapture(h);
		return 0;
	}
	if (m == WM_MOUSEMOVE && slides) {
		const int g = corner();
		SetCursor(Cur(g < 0 ? IDC_SIZEALL : g == 0 || g == 3 ? IDC_SIZENWSE : IDC_SIZENESW));
		camHover = shot;
		PreSet(can ? el : -1);
		if (shot) { selEl = E_SHOT; camSel = k; TRACKMOUSEEVENT te{sizeof te, TME_LEAVE, h, 0}; if (!testing) TrackMouseEvent(&te); }
		else if (page != PG_CAM) camSel = -1;
		return 0;
	}
	switch (m) {
	case WM_SETCURSOR: return TRUE;
	case WM_MOUSEMOVE: {
		if (mode >= 0) at = mode;
		else if (lock) at = -1;
		SetCursor(Cur(at < 0 && !can && paused && !cfg.two && pauseOver.empty() ? IDC_HAND : at < 0 ? IDC_ARROW : at == 5 || at == 7 ? IDC_SIZEWE : at == 6 || at == 8 ? IDC_SIZENS : at == 4 ? IDC_SIZEALL : at == 0 || at == 3 ? IDC_SIZENWSE : IDC_SIZENESW));
		camHover = can;
		PreSet(can ? el : -1);
		if (can) { selEl = el; camSel = k; }
		else if (page != PG_CAM) camSel = -1;
		else selEl = 0;
		TRACKMOUSEEVENT te{sizeof te, TME_LEAVE, h, 0};
		if (!testing) TrackMouseEvent(&te);
		if (mode == 4) {
			float nx = mx - dx, ny = my - dy;
			const bool deco = Deco(el);
			// Encosta nas bordas e no meio da tela, das outras peças e da imagem. Segurando Ctrl, move livre.
			std::vector<SnapLine> X, Y;
			if (!(w & MK_CONTROL)) SnapLines(el, k, X, Y);
			auto stick = [&](std::vector<SnapLine> &v, float &p, float size) {
				float best = 9 * s, to = p, line = -1;
				const float reach = best;
				for (auto &q : v) for (int i = 0; i < 3; i++) {
					if ((i == 1) != q.mid) continue;
					float d = q.at - size * i / 2 - p;
					if (q.mid && deco && fabsf(d) > 5 * s) continue; // no enfeite, o canto chama mais que o meio
					// Perto da margem da tela e do canto da webcam ao mesmo tempo, ganha a webcam.
					const float far_ = fabsf(d) * (deco && q.piece ? .01f : 1);
					if (fabsf(d) < reach && far_ < best) { best = far_; to = p + d; line = q.at; }
				}
				p = to;
				return line;
			};
			guideX[k] = stick(X, nx, cw);
			guideY[k] = stick(Y, ny, ch);
			DockBox me{}, to{};
			if (w & MK_CONTROL || !DockFind(el, k, mx - dx, my - dy, cw, ch, 26 * s, me, to)) DockHide(k);
			else { dockMe[k] = me; dockTo[k] = to; guideX[k] = guideY[k] = -1; }
			ElPlace(el, k, nx, ny, ch);
		} else if (mode >= 5) {
			// Só o lado puxado anda; o resto da imagem fica onde está.
			float *c = ElCut(el, k);
			if (!c) return 0;
			const int side = mode - 5;
			const bool hor = side == 0 || side == 2, low = side < 2;
			const float full = hor ? cw / (1 - c[0] - c[2]) : ch / (1 - c[1] - c[3]), from = hor ? x - c[0] * full : y - c[1] * full;
			float at_ = min((float)(hor ? CW_[k] : CH_[k]), max(0.f, hor ? mx : my));
			std::vector<SnapLine> X, Y;
			if (!(w & MK_CONTROL)) SnapLines(el, k, X, Y);
			float best = 9 * s, line = -1;
			for (auto &q : hor ? X : Y) if (fabsf(q.at - at_) < best) { best = fabsf(q.at - at_); line = q.at; }
			if (line >= 0) at_ = line;
			(hor ? guideX : guideY)[k] = line;
			// Sobra sempre um pedaço que dá para pegar com o mouse.
			const float keep = max(hor ? 24.f : CH_[k] * (el ? .03f : .085f), full * .06f);
			float a0 = hor ? x : y, a1 = a0 + (hor ? cw : ch);
			if (low) a0 = max(from, min(a1 - keep, at_)); else a1 = min(from + full, max(a0 + keep, at_));
			if (fabsf(a0 - from) < 6 * s && low) a0 = from;
			if (fabsf(a1 - from - full) < 6 * s && !low) a1 = from + full;
			c[side] = max(0.f, low ? (a0 - from) / full : 1 - (a1 - from) / full);
			ElPlaceOne(el, k, hor ? a0 : x, hor ? y : a0, hor ? ch : a1 - a0);
		} else if (mode >= 0) {
			bool R = mode & 1, B = (mode & 2) != 0;
			float a = cw / ch, ax = R ? x : x + cw, ay = B ? y : y + ch;
			float nh = max(R ? mx - ax : ax - mx, 0.f) / a;
			nh = max(nh, B ? my - ay : ay - my);
			// A borda que está sendo puxada encosta nas outras.
			std::vector<SnapLine> X, Y;
			if (!(w & MK_CONTROL)) SnapLines(el, k, X, Y);
			float best = 9 * s, to = nh, gx = -1, gy = -1;
			for (auto &q : X) if (!q.mid) { float v = (R ? q.at - ax : ax - q.at) / a; if (v > 0 && fabsf(v - nh) * a < best) { best = fabsf(v - nh) * a; to = v; gx = q.at; gy = -1; } }
			for (auto &q : Y) if (!q.mid) { float v = B ? q.at - ay : ay - q.at; if (v > 0 && fabsf(v - nh) < best) { best = fabsf(v - nh); to = v; gy = q.at; gx = -1; } }
			nh = to;
			guideX[k] = gx;
			guideY[k] = gy;
			nh = min(nh, min(B ? CH_[k] - ay : ay, (R ? CW_[k] - ax : ax) / a));
			nh = max(nh, CH_[k] * (el ? .02f : .08f));
			ElPlace(el, k, R ? ax : ax - nh * a, B ? ay : ay - nh, nh);
			if (page == PG_CAM) Redraw();
		}
		return 0;
	}
	case WM_MOUSELEAVE:
		PreSet(-1);
		if (mode < 0) { camHover = false; if (page != PG_CAM) camSel = -1; }
		return 0;
	case WM_LBUTTONDOWN:
		SetFocus(wnd);
		press = can ? el : paused && !cfg.two && pauseOver.empty() ? 99 : FrSplit(k) && !SplitPart(my / CH_[k]) ? 0 : -1;
		pressX = mx; pressY = my;
		if (!can || lock) { if (pvZ[k] > 1.001f && press != 0) panGo(); return 0; }
		mode = at;
		dx = mx - x;
		dy = my - y;
		SetCapture(h);
		return 0;
	case WM_LBUTTONUP:
		guideX[k] = guideY[k] = -1;
		if (mode == 4) DockDrop(el, k);
		DockHide(k);
		if (mode >= 0) { mode = -1; ReleaseCapture(); SaveCfg(); Redraw(); }
		// Clicou no texto sem arrastar: escreve ali mesmo.
		if ((page == PG_CONF || page == PG_LIVE || page == PG_SOUND || page == PG_CLIPS || page == PG_LOOK || page == PG_DECK || page == PG_GUEST) && !framing && !fxOn && fabsf(mx - pressX) + fabsf(my - pressY) < 6 * s) { press = -1; Go(PG_STUDIO); return 0; } // com as opções abertas, um clique na live volta para ela
		if (press > 0 && fabsf(mx - pressX) + fabsf(my - pressY) < 6 * s && TypeCan(press)) TypeStart(press, k);
		else if (!press && k == 1 && fabsf(mx - pressX) + fabsf(my - pressY) < 6 * s) MenuStand();
		press = -1;
		return 0;
	case WM_CAPTURECHANGED: mode = -1; DockHide(k); guideX[k] = guideY[k] = -1; return 0;
	case WM_RBUTTONUP:
		if (mode >= 0) return 0;
		if (can && el >= 10) MenuItem(el, k);
		else if (can && el) MenuText(el, k);
		else if (can || (cfg.scene == 1 && (!paused || cfg.two)) || (FrSplit(k) && !SplitPart(my / CH_[k]))) MenuCam(k);
		else MenuScreen(k);
		return 0;
	case WM_MOUSEWHEEL:
		if (k == 1 && cfg.screenOn && cfg.scene != 1 && !FrSplit(k) && !FrFixed(k) && ![&] {
			// Em cima de uma peça, a rodinha é dela.
			POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
			ScreenToClient(h, &p);
			float ex, ey, ew, eh;
			for (int e : cfg.z) if (!ElStuck(e) && ElSeen(e) && ElRect(e, k, ex, ey, ew, eh) && RectF(ex, ey, ew, eh).Contains(p.x * s, p.y * s)) return true;
			return false;
		}()) {
			frPart = 1;
			FrameZoom(k, GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1.06f : 1 / 1.06f);
			float ax = 3, ay = 3;
			ScreenSpare(k, ax, ay);
			cfg.frX[k] = min(ax, max(-ax, cfg.frX[k]));
			cfg.frY[k] = min(ay, max(-ay, cfg.frY[k]));
			ApplyScene();
			SaveCfg();
			return 0;
		}
		if (camSel == k && selEl != E_SHOT && ElSeen(selEl) && !ElFixed(selEl, k) && ElRect(selEl, k, x, y, cw, ch)) {
			float nh = ch * (GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1.06f : 1 / 1.06f);
			ElPlace(selEl, k, x + cw / 2 - cw * nh / ch / 2, y + ch / 2 - nh / 2, nh);
			Redraw();
		}
		return 0;
	}
	return DefWindowProcW(h, m, w, l);
}

static void EditBrush()
{
	if (editBrush) DeleteObject(editBrush);
	DWORD e = EditColor();
	editBrush = CreateSolidBrush(RGB(e >> 16 & 255, e >> 8 & 255, e & 255));
	for (HWND h : edits) if (h) InvalidateRect(h, nullptr, TRUE);
	Redraw();
}
// Liga o fundo embaçado do Windows: aparece o papel de parede e qualquer janela que estiver atrás.
static void Blur(HWND h, bool on)
{
	struct { int state, flags; DWORD color; int anim; } a{on ? 4 : 0, 0, 0x01000000, 0};
	struct { int attr; void *data; SIZE_T n; } d{19, &a, sizeof a};
	auto set = (BOOL(WINAPI *)(HWND, void *))GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetWindowCompositionAttribute");
	if (set) set(h, &d);
}
// Mede a cor do fundo nas frestas entre os painéis e escurece só o necessário para o texto branco aparecer.
// Ler a tela faz o Windows esperar o próximo quadro (chegava a travar 100 ms): por isso é lido em outra linha de execução, e só três faixas.
enum { WM_SENSE = WM_APP + 13 };
struct GlassAsk { int x, y, w, h, g; bool operator==(const GlassAsk &o) const { return !memcmp(this, &o, sizeof o); } };
static void GlassRead(GlassAsk a, DWORD *out)
{
	HDC sc = GetDC(nullptr);
	for (int s = 0; s < 3; s++) {
		Dib d;
		const bool row = s == 2;
		d.size(row ? a.w : 1, row ? 1 : a.h);
		BitBlt(d.dc, 0, 0, d.w, d.h, sc, a.x + (s == 1 ? a.w - 1 - a.g : row ? 0 : a.g), a.y + (row ? a.h - 1 - a.g : 0), SRCCOPY);
		GdiFlush();
		for (int i = 0; i < 8; i++) out[s * 8 + i] = d.bits ? ((DWORD *)d.bits)[(row ? a.w : a.h) * (2 * i + 1) / 16] : 0;
		DeleteDC(d.dc);
		DeleteObject(d.b);
	}
	ReleaseDC(nullptr, sc);
}
static void GlassUse(const DWORD *px, bool jump);
static void GlassSense(bool jump = false)
{
	if (!Glass() || !ready || Away()) return;
	RECT c;
	GetClientRect(wnd, &c);
	POINT o{};
	ClientToScreen(wnd, &o);
	GlassAsk a{o.x, o.y, c.right, c.bottom, max(1, Px(Gap() / 2))};
	if (a.w < 4 || a.h < 4) return;
	if (jump) { DWORD px[24]; GlassRead(a, px); GlassUse(px, true); return; }
	static GlassAsk was;
	static ULONGLONG at;
	static std::atomic<bool> busy;
	if (busy || (a == was && GetTickCount64() - at < 3000)) return;
	was = a;
	at = GetTickCount64();
	busy = true;
	std::thread([a] {
		DWORD *px = new DWORD[24];
		GlassRead(a, px);
		busy = false;
		if (!PostMessageW(wnd, WM_SENSE, 0, (LPARAM)px)) delete[] px;
	}).detach();
}
static void GlassUse(const DWORD *px, bool jump)
{
	float keep = cfg.hideApp ? 1 : max(.2f, 1 - glassDark), sum[3] = {}, lum[24];
	for (int i = 0; i < 24; i++) {
		DWORD p = px[i];
		float ch[3];
		for (int q = 0; q < 3; q++) { ch[q] = min(255.f, (p >> (16 - 8 * q) & 255) / keep); sum[q] += ch[q] / 24; }
		lum[i] = ch[0] * .3f + ch[1] * .59f + ch[2] * .11f;
	}
	std::sort(lum, lum + 24);
	bool clear = cfg.mode == 6;
	float L = max(1.f, (lum[21] + lum[16]) / 2), want = min(.62f, max(clear ? .02f : .2f, 1 - (clear ? 104.f : 72.f) / L));
	float now = jump || fabsf(want - glassDark) > .4f ? want : glassDark + (want - glassDark) * .5f;
	DWORD e = 0xFF;
	for (int q = 0; q < 3; q++) {
		float v = sum[q] * (1 - now);
		v = clear ? v + (255 - v) * .14f : v * .85f;
		e = e << 8 | (DWORD)min(255.f, v + (255 - v) * (clear ? .16f : .1f));
	}
	auto far_ = [&](int s) { return abs((int)(e >> s & 255) - (int)(glassEdit >> s & 255)) > 6; };
	bool ed = far_(0) || far_(8) || far_(16);
	if (fabsf(now - glassDark) < .015f && !ed) return;
	glassDark = now;
	if (ed) { glassEdit = e; EditBrush(); }
	Redraw();
}
// Cada tema entra com a cor dele. Escuro, Claro e os de vidro ficam com a cor escolhida, menos a que era só de um tema.
static void ThemeSet(int i)
{
	const bool mine = cfg.blend >= MY_B; // o destaque era só do tema da pessoa
	cfg.sysMode = false;
	cfg.blend = -1;
	const bool own = cfg.accent >= 4 && cfg.accent != 6 && cfg.accent != 8;
	SetMode(i, DEF[i] >= 0 ? DEF[i] : mine || (own && cfg.mode >= 2 && (i < 2 || cfg.accent > 8)) ? 0 : -1);
}
static void BlendSet(int i)
{
	if (i >= BLEND_N && !MyAt(i)) return;
	const Blend q = Bl(i);
	cfg.blend = i;
	if (q.accent & ACC_RGB) cfg.accRgb = q.accent & 0xFFFFFF;
	SetMode(q.mode, q.accent & ACC_RGB ? 8 : q.accent);
}
// O tema da pessoa mudou de cor. Sem trocar de lado, só as cores são refeitas: dá para arrastar no quadro de cor.
static void MyShow(bool fade)
{
	const Blend q = Bl(cfg.blend);
	if (fade || cfg.mode != q.mode || cfg.accent != 8) { BlendSet(cfg.blend); return; }
	cfg.accRgb = q.accent & 0xFFFFFF;
	lookSeq++;
	EditBrush();
	for (HWND h : {card[0], oneTip}) if (h) InvalidateRect(h, nullptr, FALSE);
	if (oneOn) BarDraw();
	Redraw();
}
static void SetMode(int m, int accent)
{
	StartFade(true);
	lookSeq++;
	if (MyAt(cfg.blend)) { const Blend q = Bl(cfg.blend); m = q.mode; accent = 8; cfg.accRgb = q.accent & 0xFFFFFF; } // o lado e o destaque são os do tema: um estúdio pode ter guardado os antigos
	cfg.mode = m;
	for (HWND q : {preview[0], oneBar, deckW}) CurSync(q);
	if (accent >= 0) cfg.accent = accent;
	if (!Backdrop(wnd, Glass(), 34 * K)) Blur(wnd, Glass());
	for (HWND h : {card[0], oneTip}) if (h) { Blur(h, Glass()); InvalidateRect(h, nullptr, FALSE); }
	if (oneOn) BarDraw();
	EditBrush();
	BOOL dark = DarkMode();
	if (HMODULE ux = GetModuleHandleW(L"uxtheme.dll")) {
		auto mode = (int(WINAPI *)(int))GetProcAddress(ux, MAKEINTRESOURCEA(135));
		auto flush = (void(WINAPI *)())GetProcAddress(ux, MAKEINTRESOURCEA(136));
		if (mode && flush) { mode(dark ? 2 : 3); flush(); }
	}
	DwmSetWindowAttribute(wnd, 20, &dark, sizeof dark);
	if (paused) ApplyPause(cfg.mode > 7 && DarkMode() ? M().panel & 0xFFFFFF : DarkMode() ? 0x0E0F12 : M().raised & 0xFFFFFF, DarkMode() ? 0xFFFFFF : M().text & 0xFFFFFF);
	Redraw();
}

// ---------- janela ----------
static Hit *At(int px, int py)
{
	for (int i = (int)hits.size() - 1; i >= 0; i--)
		if (hits[i].r.Contains(px / K, py / K)) return &hits[i];
	return nullptr;
}
// A margem de um campo também é o campo: clicar nela põe o risquinho ali, em vez de sair do texto.
static int EditUnder(int px, int py)
{
	const PointF p(px / K, py / K);
	for (int i = 0; i < E_COUNT; i++) if (((editSeen[i] && IsWindowVisible(edits[i])) || editDrawn[i]) && editBox[i].Contains(p)) {
		const Hit *t = At(px, py);
		return !t || (editDrawn[i] && Bare(t->id) == L"campo" + std::to_wstring(i)) || t->r.Width * t->r.Height > editBox[i].Width * editBox[i].Height ? i : -1;
	}
	return -1;
}
static Hit *ById(const std::wstring &id)
{
	for (auto &h : hits) if (h.id == id) return &h;
	return nullptr;
}
static void DragTo(int px, int py)
{
	Hit *h = ById(dragId);
	if (h && h->grab) { auto fn = h->grab; fn(px / K, py / K); if (nvDragI || nvDrag >= 0 || nvBarTo >= 0) SetCursor(Hand(true)); Redraw(); return; }
	if (!h || !h->drag) return;
	auto fn = h->drag;
	fn(min(1.f, max(0.f, h->up ? (h->r.GetBottom() - 10 - py / K) / (h->r.Height - 20) : (px / K - h->r.X - 10) / (h->r.Width - 20))));
	Redraw();
}
static void FocusStep(int d)
{
	if (hits.empty()) return;
	int n = (int)hits.size(), i = -1;
	for (int k = 0; k < n; k++) if (hits[k].id == focusId) i = k;
	i = i < 0 ? (d > 0 ? 0 : n - 1) : (i + d + n) % n;
	for (int k = 0; k < n && hits[i].grab; k++) i = (i + d + n) % n; // divisórias são só do mouse
	focusId = hits[i].id;
	showFocus = true;
	SetFocus(wnd);
	Redraw();
}
static LRESULT CALLBACK EditProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	WNDPROC old = (WNDPROC)GetWindowLongPtrW(h, GWLP_USERDATA);
	if (m == WM_KEYDOWN && w == VK_TAB) {
		// Tab passa pelos campos visíveis e depois volta para os botões.
		int d = GetKeyState(VK_SHIFT) < 0 ? -1 : 1, i = 0;
		while (i < E_COUNT && edits[i] != h) i++;
		for (i += d; i >= 0 && i < E_COUNT; i += d)
			if (IsWindowVisible(edits[i])) { SetFocus(edits[i]); return 0; }
		focusId.clear();
		FocusStep(d);
		return 0;
	}
	if (m == WM_CHAR && (w == VK_TAB || w == VK_RETURN)) {
		if (w == VK_RETURN) {
			if (h == edits[E_CHAN]) { cfg.chanOff = cfg.channel.empty(); ChatGo(); SaveCfg(); }
			if (h == edits[E_SAY]) { ChatSay(); return 0; } // o cursor fica para a próxima
			if (h == edits[E_ADD]) { AddText(); return 0; }
			if (h == edits[E_NAME]) { NameDone(); return 0; }
			if (h == edits[E_GUEST]) { GuestAdd(); return 0; }
			if (h == edits[E_BOTA]) { SetFocus(edits[E_BOTB]); return 0; }
			if (h == edits[E_BOTB]) { BotDone(); return 0; }
			if (h == edits[E_TITLE]) TitleSend();
			if (h == edits[E_GAME]) { GameFind(); return 0; }
			SetFocus(wnd);
		}
		return 0;
	}
	LRESULT res;
	if (EditCare(h, old, m, w, l, res)) return res;
	res = CallWindowProcW(old, h, m, w, l);
	EditAfter(h, m, w);
	return res;
}
static void MakeEditFont()
{
	const HFONT old = editFont;
	for (float &z : editZ) z = 1;
	editFont = CreateFontW(-Px(15 * min(1.14f, TxtZ())), 0, 0, 0, cfg.bold ? FW_SEMIBOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, FACES[FaceAt()].reg);
	for (int i = 0, e = FontH(editFont), mid = FontMid(editFont); i < E_COUNT; i++) {
		SendMessageW(edits[i], WM_SETFONT, (WPARAM)editFont, TRUE);
		SendMessageW(edits[i], EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(Px(2), Px(2)));
		editH[i] = e;
		editM[i] = mid;
	}
	if (old) DeleteObject(old);
	for (auto &f : zFont) DeleteObject(f.second);
	zFont.clear();
}
// O app cabe em qualquer tela: quando a janela é menor que o desenho, tudo encolhe junto, sem cortar nada.
static void FitScale(HWND h, bool mini)
{
	RECT r;
	float f = 1;
	if (Novo()) { // o visual novo se rearruma em vez de encolher; só respeita o tamanho que a pessoa escolheu
		f = cfg.ui / 100.f;
		if (!mini && GetClientRect(h, &r) && r.right > 0 && r.bottom > 0) f = min(f, max(.6f, min(r.right / (360 * dpiK), r.bottom / (560 * dpiK))));
	} else if (!mini && GetClientRect(h, &r) && r.right > 0 && r.bottom > 0) f = min(cfg.ui / 100.f, max(FIT_MIN, min(r.right / (1080 * dpiK), r.bottom / (818 * dpiK))));
	const float k = dpiK * floorf(f * 100 + .01f) / 100;
	if (fabsf(k - K) < .001f) return;
	K = k;
	if (!editFont) return;
	LockMake();
	HintMake();
	MakeEditFont();
}
// Tamanho da interface inteira: menor cabe mais coisa, maior é mais fácil de ler. Nunca passa do que a janela aguenta.
static void UiFit() { FitScale(wnd, IsIconic(wnd) != 0); MakeEditFont(); Redraw(); }
static void UiSet(int v)
{
	if (NvShut()) return;
	v = min(140, max(60, v));
	if (v == cfg.ui) return;
	cfg.ui = v;
	StartFade(true);
	UiFit();
	SaveCfg();
	Say(Tr(L"Tamanho da interface") + L": " + std::to_wstring(v) + L"%");
}
static std::wstring EditText(HWND h)
{
	std::wstring s(GetWindowTextLengthW(h) + 1, 0);
	s.resize(GetWindowTextW(h, s.data(), (int)s.size()));
	return s;
}
static void OnEngine(int idx, int ev, int code)
{
	if (idx == O_MARK) {
		if (ev == EV_START) { SetOutState(idx, ST_ON); markSince = GetTickCount64(); }
		if (ev == EV_STOP) {
			OutputEnded(idx);
			markSince = 0;
			if (code) Say(std::wstring(L"Clipes") + L" parou por um erro (" + std::to_wstring(code) + L"). Veja o log.txt.", true);
			else Say(L"Clipe salvo na pasta dos clipes.");
		}
		Redraw();
		return;
	}
	if (idx >= O_RECV) {
		// A versão em pé acompanha a principal em silêncio; só fala se der erro.
		if (ev == EV_START) SetOutState(idx, ST_ON);
		if (ev == EV_STOP) {
			OutputEnded(idx);
			if (!code && idx == O_RECV && cfg.cut && !recFileV.empty()) EditFile(recFileV);
			if (code) Say((idx == O_RECV ? std::wstring(L"Gravação") : std::wstring(L"Clipes")) + L" parou por um erro (" + std::to_wstring(code) + L"). Veja o log.txt.", true);
		}
		Redraw();
		return;
	}
	std::wstring who = idx < P_COUNT ? PLAT[idx] : idx == O_REC ? L"Gravação" : L"Clipes";
	if (ev == EV_START) {
		SetOutState(idx, ST_ON);
		if (idx < P_COUNT) platBad[idx] = 0;
		if (idx < P_COUNT) { if (!liveSince) liveSince = GetTickCount64(); Say(liveTest ? L"Teste no ar: a Twitch recebe, mas ninguém vê." : L"Você está ao vivo: " + who + L".");
			// Nestas ainda falta um clique, no site delas, para o público ver.
			std::wstring wait;
			int n = 0;
			for (int i : {P_INSTA, P_FACE, P_X, P_LINKED}) if (!liveTest && OutState(i) == ST_ON) { wait += (n++ ? L", " : L"") + std::wstring(PLAT[i]); }
			if (n == 1 && OutState(P_INSTA) == ST_ON) Say(L"O Instagram está recebendo. Agora clique em Transmitir ao vivo no site dele.");
			else if (n) Say(Tr(L"Falta começar a live no site") + L": " + wait + L"."); }
		if (idx < P_COUNT && cfg.recLive && !liveTest && !OutState(O_REC)) { const std::wstring e = StartRec(); recMine = e.empty(); if (!recMine) Say(e, true); }
		if (idx == O_REC) { recSince = GetTickCount64(); const bool half = cfg.both && recFileV.empty(); Say(half ? L"Só a versão horizontal está sendo gravada." : L"Gravando.", half); }
	} else if (ev == EV_RECONNECT) {
		SetOutState(idx, ST_RECONNECTING);
		Say(who + L": a conexão caiu. Tentando voltar…", true);
	} else if (ev == EV_BACK) {
		SetOutState(idx, ST_ON);
		Say(who + L": a conexão voltou.");
	} else if (ev == EV_SAVED) {
		Say(L"Clipe salvo na pasta dos clipes.");
	} else if (ev == EV_STOP) {
		OutputEnded(idx);
		if (!AnyLive()) liveSince = 0;
		if (idx < P_COUNT && code) PlatFail(idx, code);
		// A gravação que começou com a live termina com ela.
		if (idx < P_COUNT && !AnyLive() && recMine && OutState(O_REC)) StopRec();
		if (idx == O_REC) { recSince = 0; recMine = false; if (!code && cfg.cut) EditFile(recFile); }
		if (idx == O_CLIP && !code && clipAgain) { Redraw(); return; }
		if (idx == O_CLIP && code) { cfg.clips = false; Hotkeys(); }
		// Códigos de parada do OBS (obs-defs.h).
		// Ao vivo a pasta não abre sozinha: ela apareceria na live.
		bool folder = idx == O_REC && !code && cfg.recOpen && !AnyLive();
		if (folder) ShowFile(recFile);
		if (code == 0) Say(idx == O_REC ? std::wstring(folder ? L"Gravação salva. A pasta já abriu." : L"Gravação salva. A pastinha mostra o arquivo.") : idx == O_CLIP ? std::wstring(L"Clipes desligados.") : who + L": live encerrada.");
		else if (code == -3) Say(who + L" recusou a chave. Confira em Transmitir.", true);
		else if (code == -2) Say(who + L": não conectou. Confira a internet e o endereço.", true);
		else if (code == -5) Say(who + L": a conexão caiu e não voltou.", true);
		else if (code == -7) Say(who + L": falta espaço no disco.", true);
		else Say(who + L" parou por um erro (" + std::to_wstring(code) + L"). Veja o log.txt.", true);
	}
	Redraw();
}

// Diz ao motor onde estão as prévias, quando o app aparece na tela que vai para a live.
static void CoverTick()
{
	static std::wstring last = L"?";
	static RECT mon{};
	std::vector<CoverBox> v;
	if (cfg.preSoft && cfg.screenOn && cfg.winId.empty()) {
		static ULONGLONG when;
		if (last != cfg.monId || GetTickCount64() - when > 3000) {
			last = cfg.monId;
			when = GetTickCount64();
			mon = {};
			for (DWORD i = 0;; i++) {
				DISPLAY_DEVICEW a{sizeof a}, b{sizeof b};
				if (!EnumDisplayDevicesW(nullptr, i, &a, 0)) break;
				if (!(a.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP)) continue;
				EnumDisplayDevicesW(a.DeviceName, 0, &b, EDD_GET_DEVICE_INTERFACE_NAME);
				if (cfg.monId.empty() ? !(a.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) : cfg.monId != b.DeviceID) continue;
				DEVMODEW d{};
				d.dmSize = sizeof d;
				if (EnumDisplaySettingsW(a.DeviceName, ENUM_CURRENT_SETTINGS, &d)) mon = {d.dmPosition.x, d.dmPosition.y, d.dmPosition.x + (LONG)d.dmPelsWidth, d.dmPosition.y + (LONG)d.dmPelsHeight};
			}
		}
		auto put = [&](HWND w, int rad) { RECT r; if (w && IsWindowVisible(w) && GetWindowRect(w, &r) && r.right > r.left) v.push_back({r, rad}); };
		if (!cfg.hideApp && !IsIconic(wnd)) for (HWND w : preview) put(w, Px(PreRad()));
		if (cfg.showOne) put(cardView[0], Px(10));
	}
	CoverSet(v, mon);
}
// Desenha a tela na memória e mostra. Sem dc, só deixa pronta (warm 1), para a troca de tamanho não piscar.
static void Render(HWND h, HDC dc, RECT rc, RECT area)
{
	static bool clear;
	if (!canvas || clear != Glass() || (int)canvas->GetWidth() != rc.right || (int)canvas->GetHeight() != rc.bottom) {
		if (canvas && clear == Glass()) fade = 0;
		clear = Glass();
		delete canvas;
		now_.size(rc.right, rc.bottom);
		canvas = new Bitmap(rc.right, rc.bottom, rc.right * 4, clear ? PixelFormat32bppPARGB : PixelFormat32bppRGB, (BYTE *)now_.bits);
		area = rc;
		if (warm == 2) warm = 0; // o tamanho saiu diferente: desenha de novo
	}
	const bool ready_ = warm == 2 && canvas && area.right - area.left >= rc.right;
	if (warm == 2 && !ready_) warm = 0;
	CW = rc.right / K;
	CH = rc.bottom / K;
	GdiFlush();
	Graphics g(canvas);
	g.SetClip(Rect(area.left, area.top, area.right - area.left, area.bottom - area.top));
	g.ScaleTransform(K, K);
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	g.SetTextRenderingHint(TextRenderingHintAntiAlias);
	bool full = area.right - area.left >= rc.right && area.bottom - area.top >= rc.bottom;
	if (full) {
		MotionSync();
		moving = false;
		said.clear();
#ifdef FYW_MEDIR
		animTurn++;
#endif
	}
	G = &g;
	dirty = full ? RectF(0, 0, 1e6f, 1e6f) : RectF(area.left / K, area.top / K, (area.right - area.left) / K, (area.bottom - area.top) / K);
	if (full) steam.clear();
	tiles = Glass();
	onMain = true;
	tileClip = area;
	if (!ready_) Paint();
	tiles = onMain = false;
	dirty = RectF(0, 0, 1e6f, 1e6f);
	G = nullptr;
	g.Flush(FlushIntentionSync);
#ifdef FYW_MEDIR
	if ((Glass() || _wgetenv(L"FYW_BRUTO")) && full) if (FILE *q = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\vidro.raw").c_str(), L"wb")) {
		int z[2] = {now_.w, now_.h};
		GdiFlush();
		fwrite(z, 4, 2, q); fwrite(now_.bits, 4, (size_t)now_.w * now_.h, q); fclose(q);
	}
#endif
	if (!dc) return;
	HDC src = now_.dc;
	if (fade && !motion) fade = 0;
	if (fade) {
		if (fade == 1) { fade = 2; fadeAt = GetTickCount64(); }
		float t = 1 - (GetTickCount64() - fadeAt + 16) / 190.f;
		if (t > 0) {
			blend.size(rc.right, rc.bottom);
			BitBlt(blend.dc, 0, 0, rc.right, rc.bottom, now_.dc, 0, 0, SRCCOPY);
			AlphaBlend(blend.dc, 0, 0, rc.right, rc.bottom, before.dc, 0, 0, rc.right, rc.bottom, {AC_SRC_OVER, 0, (BYTE)(255 * t * t), 0});
			src = blend.dc;
			moving = true;
		} else {
			fade = 0;
			if (!full) moving = true; // limpa o resto da tela no próximo quadro
		}
	}
	if (moving) SetTimer(h, 3, 10, nullptr);
	GdiFlush();
	if (!Glass() || !BackdropPaint(src == now_.dc ? now_.bits : blend.bits, rc.right, rc.bottom, area)) BitBlt(dc, area.left, area.top, area.right - area.left, area.bottom - area.top, src, area.left, area.top, SRCCOPY);
	{ static bool fell; if (Glass() && !BackdropOn() && !fell) { fell = true; Blur(wnd, true); } } // sem o vidro, vale o desfoque comum
	if (ready_) { Kids(); warm = 0; }
}
// ---------- Simone, a assistente de voz ----------
static double voiceArmed = -1e9; // chamou só pelo nome: por uns segundos o próximo pedido vale sem repetir
static std::vector<std::wstring> VoiceScenes() { std::vector<std::wstring> v; for (auto &m : cfg.mine) v.push_back(m.name); return v; }
static std::vector<std::wstring> SimScenes()
{
	std::vector<std::wstring> v;
	for (int i = 0; i < 4 + (int)cfg.mine.size(); i++) { std::wstring s = SceneName(i); for (auto &c : s) if (c < 32) c = L' '; v.push_back(s); }
	return v;
}
static std::wstring voiceArg; // o que veio junto do pedido: o jogo, o título, o número, a resposta
static std::function<void()> voiceAsk; // só acontece se a pessoa disser "sim"
static double voiceAskAt = -1e9;
// Ao vivo ou gravando, a resposta fica só na tela, para a voz dela não entrar no vídeo.
static void VoiceTalk(const std::wstring &t) { if (cfg.voiceTalk && !AnyLive() && !OutState(O_REC) && !OutState(O_MARK)) VoiceSay(Tr(t)); }
static void VoiceSure(const std::wstring &q, std::function<void()> fn)
{
	voiceAsk = fn;
	voiceAskAt = Now();
	Say(q);
	SimSend(L"pergunta");
}
static std::wstring Cap(std::wstring s) { if (!s.empty()) s[0] = (wchar_t)(uintptr_t)CharUpperW((LPWSTR)(uintptr_t)s[0]); return s; }
static void VoiceTitle(const std::wstring &t)
{
	cfg.title = Cap(t).substr(0, 140);
	const bool own = !cfg.titleP[P_TWITCH].empty();
	if (own) cfg.titleP[P_TWITCH] = cfg.title;
	TitSync();
	ApplyScene();
	SaveCfg();
	Say(L"Título da live: " + cfg.title);
	if (!cfg.plat[P_TWITCH]) return;
	TwJob j;
	j.kind = TW_SEND;
	j.title = cfg.title;
	voiceWait = Now();
	TwDo(j);
}
static void VoiceGame(const std::wstring &g)
{
	if (!cfg.plat[P_TWITCH]) { cfg.game = g; TitSync(); SaveCfg(); Say(L"Jogo da live: " + g); return; }
	Say(L"Procurando o jogo na Twitch…");
	TwJob j;
	j.kind = TW_FIND;
	j.only = !cfg.gameP[P_TWITCH].empty();
	j.game = g;
	voiceWait = Now();
	TwDo(j);
}
static void VoiceMedia(BYTE k) { keybd_event(k, 0, KEYEVENTF_EXTENDEDKEY, 0); keybd_event(k, 0, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0); }
static void VoiceDo(int w)
{
		const std::wstring arg = voiceArg;
		voiceArg.clear();
		switch ((int)w) {
		case VOICE_TITLE: VoiceTitle(arg); return;
		case VOICE_GAME: VoiceGame(arg); return;
		case VOICE_CHAT: case VOICE_NOPE: Say(arg.empty() ? L"Isso eu não sei fazer." : arg); return;
		case VOICE_VOL: { const int v = min(100, max(0, _wtoi(arg.c_str()))); SndSet(-2, v / 100.f); SaveCfg(); Say(L"Som do PC em " + std::to_wstring(v) + L"%."); return; }
		// Entrar e sair da live, só depois de um "sim".
		case VOICE_GOLIVE: if (AnyLive()) Say(L"Você já está ao vivo."); else VoiceSure(L"Quer entrar ao vivo agora? Diga sim ou não.", [] { if (!AnyLive()) ToggleLive(); }); return;
		case VOICE_ENDLIVE: if (!AnyLive()) Say(L"Você não está ao vivo."); else VoiceSure(L"Quer mesmo encerrar a live? Diga sim ou não.", [] { if (AnyLive()) { EndLive(); Say(DelayEnding() ? L"Encerrando quando o atraso terminar de sair. Para encerrar já, clique em encerrar de novo." : L"Encerrando a live…"); } }); return;
		case VOICE_YES: if (voiceAsk && Now() - voiceAskAt < 15000) { auto f = voiceAsk; voiceAsk = nullptr; f(); } return;
		case VOICE_NO: voiceAsk = nullptr; Say(L"Tudo bem, deixei como estava."); return;
		case VOICE_REC: if (!OutState(O_REC)) ToggleRec(); return;
		case VOICE_RECOFF: if (OutState(O_REC)) ToggleRec(); return;
		case VOICE_CAM: PickScene(1); return;
		case VOICE_SCREEN: PickScene(2); return;
		case VOICE_BOTH: PickScene(0); return;
		case VOICE_CAMON: if (!CamShown()) CamToggle(); return;
		case VOICE_CAMOFF: if (CamShown()) CamToggle(); return;
		case VOICE_BLUR: BackSet(1); Redraw(); return;
		case VOICE_CUT: BackSet(2); Redraw(); return;
		case VOICE_BACKN: BackSet(0); Redraw(); return;
		case VOICE_MARK: case VOICE_MARKEND: MarkSet(w == VOICE_MARK, true); return;
		case VOICE_MUTE: case VOICE_UNMUTE: if (cfg.micOn != (w == VOICE_UNMUTE)) SndMute(-1); return;
		}
		if (w == VOICE_SCENE && !arg.empty()) { const int i = _wtoi(arg.c_str()); if (i < 4 + (int)cfg.mine.size()) { PickScene(i); Say(L"Cena: " + SceneName(i)); } return; }
		if (w >= VOICE_SCENE) { if (w - VOICE_SCENE < (int)cfg.mine.size()) PickScene(4 + w - VOICE_SCENE); return; }
		switch (w) {
		case VOICE_WAKE: Say(L"Oi! Pode falar."); return;
		case VOICE_PLAY: case VOICE_NEXT: case VOICE_PREV:
			if (!testing) VoiceMedia(w == VOICE_PLAY ? VK_MEDIA_PLAY_PAUSE : w == VOICE_NEXT ? VK_MEDIA_NEXT_TRACK : VK_MEDIA_PREV_TRACK);
			Say(L"Pronto.");
			return;
		case VOICE_TIME: { SYSTEMTIME t; GetLocalTime(&t); Say((t.wHour == 1 && !lang ? L"É " : L"São ") + std::to_wstring(t.wHour) + (t.wMinute ? (t.wMinute < 10 ? L":0" : L":") + std::to_wstring(t.wMinute) : lang ? L":00" : t.wHour == 1 ? L" hora" : L" horas") + L"."); return; }
		case VOICE_LIVE: {
			const ULONGLONG m = liveSince ? (GetTickCount64() - liveSince) / 60000 : 0;
			Say(AnyLive() ? L"Você está ao vivo há " + std::to_wstring(m) + (m == 1 && !lang ? L" minuto." : L" minutos.") : OutState(O_REC) ? L"Você não está ao vivo, mas está gravando." : L"Você não está ao vivo.");
			return;
		}
		case VOICE_PCDOWN: case VOICE_PCUP: {
			const float v = min(1.f, max(0.f, cfg.volDesk + (w == VOICE_PCUP ? .15f : -.15f)));
			SndSet(-2, v);
			SaveCfg();
			Say(L"Som do PC em " + std::to_wstring((int)lroundf(v * 100)) + L"%.");
			return;
		}
		case VOICE_PCMUTE: case VOICE_PCON: if (cfg.deskOn != (w == VOICE_PCON)) SndMute(-2); return;
		case VOICE_FULL: case VOICE_UNFULL: AppFull(w == VOICE_FULL); return;
		case VOICE_FOLD: case VOICE_UNFOLD: if (((cfg.fold & 7) == 7) != (w == VOICE_FOLD)) FoldAll(); return;
		case VOICE_UNDO: UndoGo(true); return;
		case VOICE_HELP: Say(L"Eu clipo, gravo, troco de cena, pauso a live, cuido do som, da webcam e da música, e digo as horas."); return;
		}
		if (w == VOICE_CLIP) Clip();
		else if (w == VOICE_PAUSE && !arg.empty()) { voiceOver = true; pauseOver = Cap(arg).substr(0, 90); SetPause(true); } // a frase vale só para esta pausa
		else if (paused != (w == VOICE_PAUSE)) SetPause(w == VOICE_PAUSE);
}
// name: a pessoa disse "Simone". Sem o nome, só valem os comandos de sempre.
static void VoiceHeard(int w, bool name)
{
	if (w == VOICE_STATE) { if (page == PG_CONF && confTab == 13) Redraw(); return; }
	if (w == VOICE_HUH) {
		voiceHuh = Now();
		if (name || Now() - voiceArmed < 8000) Say(L"Não entendi. Fale de novo.");
		if (page == PG_CONF && confTab == 13) Redraw();
		return;
	}
	voiceGot = Now();
	const bool armed = Now() - voiceArmed < 8000;
	if (w >= VOICE_WAKE && !name && !armed) return;
	if (w == VOICE_WAKE && !name) return;
	voiceArmed = w == VOICE_WAKE ? Now() : -1e9;
	toast.clear();
	VoiceDo(w);
	// Em voz alta, uma palavra solta soa seca: ela diz o que fez.
	const wchar_t *did = w == VOICE_CAMON ? L"Pronto, sua webcam está aparecendo." : w == VOICE_CAMOFF ? L"Pronto, escondi a sua webcam." : w == VOICE_BLUR ? L"Pronto, desfoquei o seu fundo." : w == VOICE_CUT ? L"Pronto, tirei o seu fundo." : w == VOICE_BACKN ? L"Pronto, o seu fundo voltou ao normal." : w == VOICE_MUTE ? L"Seu microfone está mudo." : w == VOICE_UNMUTE ? L"Seu microfone está ligado." : w == VOICE_UNDO ? L"Pronto, desfiz a última mudança." : w == VOICE_PLAY || w == VOICE_NEXT || w == VOICE_PREV ? L"" : L"Prontinho, já fiz.";
	const bool dry = toast.empty() || toast == L"Pronto." || toast == Tr(L"Pronto.");
	if (toast.empty()) Say(L"Pronto.");
	if (name || armed) VoiceTalk(dry ? std::wstring(did) : toast);
}
// Uma linha da Simone com IA. kind 1: a que está baixando.
static void SimLine(int kind, const std::wstring &l)
{
	std::vector<std::wstring> v(1);
	for (wchar_t c : l) if (c == L'\t') v.emplace_back(); else v.back() += c;
	auto at = [&](size_t i) { return i < v.size() ? v[i] : std::wstring(); };
	if (kind) {
		if (v[0] == L"baixa") simCheck = false, simGet = min(1000, max(0, _wtoi(at(1).c_str())));
		else if (v[0] == L"confere") simCheck = true;
		else if (v[0] == L"baixou") {
			simGet = -1;
			cfg.voiceAi = false; // SimSwitch liga
			Say(L"A IA da Simone está pronta.");
			SimSwitch();
		} else if (v[0] == L"erro") {
			simGet = -1;
			const std::wstring e = at(1);
			Say(e == L"disco" ? L"Falta espaço no disco. A IA da Simone precisa de 6 GB livres." : e == L"internet" ? L"A internet caiu. Toque em baixar para continuar de onde parou." : L"O arquivo veio com problema e foi apagado. Tente baixar de novo.", true);
		} else if (v[0] == L"fim" && simGet >= 0) { simGet = -1; Say(L"O download parou. Toque em baixar para continuar de onde parou.", true); }
		Redraw();
		return;
	}
	if (!SimUp()) return;
	static int falls;
	if (v[0] == L"escutei") { voiceSaid = at(1).substr(0, 160); voiceSaidAt = Now(); }
	else if (v[0] == L"pronta") { falls = 0; voiceSt = 1; simAprende = false; Say(L"Simone pronta. Pode chamar."); }
	else if (v[0] == L"chama") { voiceSt = 1; simAprende = false; Say(L"Simone pronta. Pode chamar."); } // já conhece o nome novo
	else if (v[0] == L"ouve") { if (voiceSt != 4) voiceSt = _wtoi(at(1).c_str()); }
	else if (v[0] == L"ouvi") Say(Tr(L"Ouvi:") + L" " + at(1)); // o que ela entendeu, para a pessoa conferir
	else if (v[0] == L"pensa") voiceSt = 5;
	else if (v[0] == L"faz") {
		voiceSt = 1;
		const int id = _wtoi(at(1).c_str());
		voiceArg = at(3);
		VoiceHeard(id, at(2) == L"1");
		voiceArg.clear();
	} else if (v[0] == L"erro") {
		if (at(1) == L"bloqueado") Say(L"O Windows bloqueou o microfone. Libere em Privacidade > Microfone.", true);
		else if (at(1) == L"mic") Say(L"A Simone não achou o microfone. Ela tenta de novo sozinha.", true);
	} else if (v[0] == L"fim") {
		// Caiu: tenta abrir de novo; se não der, ficam as frases prontas do Windows.
		SimStop();
		if (cfg.voice && ++falls < 3) VoiceOn();
		else if (cfg.voice) { if (!VoiceStart(wnd, VoiceScenes()).empty()) cfg.voice = false; Say(L"A IA da Simone não abriu. Por enquanto valem as frases prontas.", true); }
	}
	if (page == PG_CONF && confTab == 13) Redraw();
}
static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	if (m == WM_LBUTTONDOWN || m == WM_LBUTTONUP || m == WM_KEYDOWN || m == WM_COMMAND || m == WM_HOTKEY) nvTouch = Now();
	switch (m) {
	case WM_ERASEBKGND: return 1;
	// A barra do Windows some e o app desenha a dele. Arrastar, encaixar e redimensionar continuam do Windows.
	case WM_NCCALCSIZE: {
		if (!w) break;
		if (appFull) return 0;
		RECT &c = ((NCCALCSIZE_PARAMS *)l)->rgrc[0];
		LONG top = c.top;
		DefWindowProcW(h, m, w, l);
		c.top = top;
		if (IsZoomed(h)) c.top += GetSystemMetricsForDpi(SM_CYFRAME, GetDpiForWindow(h)) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, GetDpiForWindow(h));
		return 0;
	}
	case WM_NCHITTEST: {
		LRESULT q = DefWindowProcW(h, m, w, l);
		if (q != HTCLIENT) return q;
		POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		ScreenToClient(h, &p);
		if (p.y >= Px(TOP)) return q;
		if (appFull && p.x < (LONG)Px(CW - 138)) return HTCLIENT;
		RECT c;
		GetClientRect(h, &c);
		int i = (c.right - p.x) / Px(46);
		if (!IsZoomed(h) && p.y < Px(5)) return p.x < Px(12) ? HTTOPLEFT : p.x > c.right - Px(12) ? HTTOPRIGHT : HTTOP;
		if (At(p.x, p.y)) return HTCLIENT;
		return i == 0 ? HTCLOSE : i == 1 ? HTMAXBUTTON : i == 2 ? HTMINBUTTON : HTCAPTION;
	}
	case WM_NCACTIVATE: return DefWindowProcW(h, m, w, -1);
	case WM_NCMOUSEMOVE: {
		int q = w == HTCLOSE || w == HTMAXBUTTON || w == HTMINBUTTON ? (int)w : 0;
		if (q != capHot) { capHot = q; Redraw(); }
		if (!hoverId.empty()) { hoverId.clear(); Redraw(); }
		TRACKMOUSEEVENT te{sizeof te, TME_LEAVE | TME_NONCLIENT, h, 0};
		TrackMouseEvent(&te);
		break;
	}
	case WM_NCMOUSELEAVE: if (capHot) { capHot = 0; Redraw(); } break;
	case WM_NCLBUTTONDOWN: case WM_NCLBUTTONDBLCLK:
		if (Now() - fullAt < 400) return 0;
		if (w == HTCLOSE || w == HTMAXBUTTON || w == HTMINBUTTON) return 0;
		break;
	case WM_NCLBUTTONUP:
		if (Now() - fullAt < 400) return 0;
		if (w == HTCLOSE) PostMessageW(h, WM_CLOSE, 0, 0);
		else if (w == HTMINBUTTON) ShowWindow(h, SW_MINIMIZE);
		else if (w == HTMAXBUTTON && appFull) AppFull(false);
		else if (w == HTMAXBUTTON) ShowWindow(h, IsZoomed(h) ? SW_RESTORE : SW_MAXIMIZE);
		else break;
		capHot = 0;
		return 0;
	case WM_BALL: BallPaint(); return 0;
	case WM_APP + 9: Redraw(); return 0;
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC dc = BeginPaint(h, &ps);
		if (G) { EndPaint(h, &ps); PostMessageW(h, WM_APP + 9, 0, 0); return 0; } // já está desenhando: refaz depois
#ifdef FYW_MEDIR
		LARGE_INTEGER q0, q1, qf;
		QueryPerformanceCounter(&q0);
#endif
		RECT rc;
		GetClientRect(h, &rc);
#ifdef FYW_MEDIR
		if (_wgetenv(L"FYW_BRUTO")) ps.rcPaint = rc; // no teste, a janela pode passar do fim dos monitores
#endif
		if (ready && rc.right > 0 && rc.bottom > 0) Render(h, dc, rc, ps.rcPaint);
#ifdef FYW_MEDIR
		QueryPerformanceCounter(&q1);
		QueryPerformanceFrequency(&qf);
		if (FILE *f = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\quadros.txt").c_str(), L"a")) {
			static std::map<std::wstring, bool> told; // o que se clica e não acende ao passar o mouse
			for (auto &z : hits) if ((z.fn || z.row) && std::find(hovSeen.begin(), hovSeen.end(), Bare(z.id)) == hovSeen.end() && !told[z.id]) {
				told[z.id] = true;
				if (FILE *t = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\semluz.txt").c_str(), L"a")) { fprintf(t, "%d %ls %d,%d %dx%d\n", page, z.id.c_str(), (int)z.r.X, (int)z.r.Y, (int)z.r.Width, (int)z.r.Height); fclose(t); }
			}
			hovSeen.clear();
			fprintf(f, "%llu %.1f %d %d %ld,%ld,%ldx%ld\n", GetTickCount64(), (q1.QuadPart - q0.QuadPart) * 1000.0 / qf.QuadPart, (int)(ps.rcPaint.right - ps.rcPaint.left >= rc.right), page, ps.rcPaint.left, ps.rcPaint.top, ps.rcPaint.right - ps.rcPaint.left, ps.rcPaint.bottom - ps.rcPaint.top);
			fclose(f);
		}
#endif
		EndPaint(h, &ps);
		return 0;
	}
	case WM_MOVE:
		if (!IsIconic(h) && IsWindowVisible(h)) homeMon = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
		break;
	case WM_SIZE:
		FitScale(h, w == SIZE_MINIMIZED);
		if (w != SIZE_MINIMIZED && IsWindowVisible(h)) homeMon = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
		if (h == wnd) Unshade();
		if (ready) OneShow(w == SIZE_MINIMIZED && cfg.one);
		if (w == SIZE_MAXIMIZED || w == SIZE_RESTORED) WinKeep();
		Redraw();
		return 0;
	case WM_EXITSIZEMOVE: WinKeep(); return 0;
	case WM_GETMINMAXINFO: {
		if (appFull) {
			// Voltando da barra de tarefas, continua do tamanho do monitor.
			const RECT f = FullRect();
			((MINMAXINFO *)l)->ptMaxPosition = {0, 0};
			((MINMAXINFO *)l)->ptMaxSize = ((MINMAXINFO *)l)->ptMaxTrackSize = {f.right - f.left, f.bottom - f.top};
		}
		RECT r{0, 0, (int)((Novo() ? 360 : 1080 * FIT_MIN) * dpiK), (int)((Novo() ? 560 : 818 * FIT_MIN) * dpiK)};
		AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, (UINT)(dpiK * 96));
		((MINMAXINFO *)l)->ptMinTrackSize = {r.right - r.left, r.bottom - r.top};
		return 0;
	}
	case WM_DPICHANGED: {
		dpiK = HIWORD(w) / 96.f;
		K = 0; // refaz tudo no tamanho novo
		FitScale(h, IsIconic(h));
		RECT *r = (RECT *)l;
		SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
		return 0;
	}
	case WM_TIMER:
		if (w == 3) { KillTimer(h, 3); Redraw(); return 0; }
		if (w == 7) { SetTimer(h, 7, 6 * 3600 * 1000, nullptr); VerAsk(false); return 0; } // ao abrir e a cada 6 horas
		if (w == 9) { SteamTick(); return 0; }
		if (w == 6) { // a onda do nome: só este pedacinho é redesenhado
			if (!BrandMoves()) KillTimer(h, 6);
			const RECT q{Px(brandR.X), Px(brandR.Y), Px(brandR.GetRight()), Px(brandR.GetBottom())};
			InvalidateRect(h, &q, FALSE);
			return 0;
		}
		if (w == 1) {
			SetPropW(h, L"FywOcupado", (HANDLE)(INT_PTR)(Busy() ? 2 : 1)); // o instalador lê isto e não mexe no app no meio de uma live
			BoxBeat();
			DelayBeat();
			GuestWatch();
			if (!twLive.empty() && !OutState(P_TWITCH)) { // a live acabou: agora vale a chave nova
				twLive.clear();
				if (TwOther(cfg.key[P_TWITCH], cfg.twPass)) { TwitchOff(); SaveCfg(); }
			}
			if (!testing) LiveReady(cfg.plat[P_TWITCH] || liveTest, cfg.plat[P_YOUTUBE]); // o teste usa a Twitch mesmo desligada
			if (cfg.voice) {
				static bool first = true;
				static std::vector<std::wstring> known;
				std::vector<std::wstring> now = VoiceScenes();
				if (now != known) { known = now; if (!first && !SimUp()) VoiceNames(wnd, now); first = false; }
				static std::vector<std::wstring> sim;
				static std::wstring simMic;
				if (SimUp()) {
					const auto s = SimScenes();
					if ((simMic != cfg.micId || voiceLang != LANGS[lang].code) && !sim.empty()) { voiceLang = LANGS[lang].code; sim = s; SimStart(wnd, s, cfg.micId); }
					else if (s != sim) { if (!sim.empty()) { std::wstring c = L"cenas"; for (auto &q : s) c += L"\t" + q; SimSend(c); } sim = s; }
					simMic = cfg.micId;
				} else sim.clear();
			}
			CamPoll();
			CoverTick();
			CursorTick();
			CkTick();
			MicWatch();
			NoteDraw();
			ReadTick();
			ZoneTick();
			if (Novo()) NvTick();
			{ static int n; if (++n % 3 == 0) LiveIcon(); }
			FolTick();
			ChatSimTick();
			MusicTick();
			{
				static int was = -1;
				int now = 0;
				for (auto &t : cfg.items) if (t.type == IT_NOW && t.on) now = now * 2 + 1 + MusicSeen(t.data);
				if (now != was) { was = now; Redraw(); }
			}
			if (Away()) return 0;
			if (static int few; cfg.ultra && ++few % 4) return 0; // no ultra leve, a tela mexe menos
			BrandTick();
			if (liveSince && !cfg.calm && motion && logoAt.Width > 0) {
				RECT q{Px(logoAt.X) - 2, Px(logoAt.Y) - 2, Px(logoAt.GetRight()) + 2, Px(logoAt.GetBottom()) + 2};
				InvalidateRect(h, &q, FALSE);
			}
			for (auto &r : meterRects) {
				RECT q{Px(r.X) - 1, Px(r.Y) - 1, Px(r.GetRight()) + 1, Px(r.GetBottom()) + 1};
				InvalidateRect(h, &q, FALSE);
			}
		} else {
			EngineTick();
			BotTick();
			if (AppsTick() && !Away()) Redraw();
			PlayTick();
			EditPause(Busy());
			static int edWas = -1;
			if (int p = EditPercent(); p != edWas) { edWas = p; if (Shown(PG_CONF, 12) && !Away()) Redraw(); }
			DashTick();
			{ static ULONGLONG sys; if (cfg.sysMode && GetTickCount64() - sys > 2000) { sys = GetTickCount64(); SysSync(); } }
			UndoWatch();
			LateTick();
			ClipsWatch();
			UltraTick();
			CareWatch();
#ifdef FYW_MEDIR
			LARGE_INTEGER g0, g1, gf; QueryPerformanceCounter(&g0);
#endif
			GlassSense();
#ifdef FYW_MEDIR
			QueryPerformanceCounter(&g1); QueryPerformanceFrequency(&gf);
			if (Glass()) if (FILE *f = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\sente.txt").c_str(), L"a")) { fprintf(f, "%.1f\n", (g1.QuadPart - g0.QuadPart) * 1000.0 / gf.QuadPart); fclose(f); }
#endif
			if (trayOn && trayText != (AnyLive() ? L"Belero Stream: ao vivo" : OutState(O_REC) ? L"Belero Stream: gravando" : L"Belero Stream")) Tray(NIM_MODIFY);
			LiveClock(Clock(liveSince ? liveSince : recSince));
			if (IsIconic(h)) OnePlace();
			else if (static int half; liveSince || recSince || pauseSince || markSince) { if (!cfg.ultra || ++half % 2 == 0) Redraw(); }
			else if (static int u; useOn && !Away()) { if (++u % 2 == 0) Redraw(); }
			else if (static int n; useRect.Width > 0 && !Away() && ++n % 3 == 0) { // só o pedaço do consumo é desenhado de novo
				RECT q{Px(useRect.X) - 1, Px(useRect.Y) - 1, Px(useRect.GetRight()) + 1, Px(useRect.GetBottom()) + 1};
				InvalidateRect(h, &q, FALSE);
			}
		}
		return 0;
	case WM_MOUSEMOVE: {
		PreSet(-1); // o mouse está fora da prévia
		int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
		if (!dragId.empty()) { DragTo(x, y); return 0; }
		if (grabDown) { GrabMove(PointF(x / K, y / K)); return 0; }
		if (barDown >= 0) {
			if (!barDrag && fabsf(x / K - slotDown.X) + fabsf(y / K - slotDown.Y) > 8) { barDrag = true; SetCursor(Hand(true)); Redraw(); }
			if (barDrag) BarOver(x / K);
			return 0;
		}
		if (dotDown > -9) {
			if (!dotDrag && fabsf(x / K - slotDown.X) + fabsf(y / K - slotDown.Y) > 8) { dotDrag = true; SetCursor(Hand(true)); }
			if (dotDrag) { DotOver(x / K, y / K); Redraw(); }
			return 0;
		}
		Hit *t = At(x, y);
		std::wstring id = t ? t->id : L"";
		if (Bare(id) == L"corgraf" && dashMx != x / K) { dashMx = x / K; Redraw(); }
		if (id != hoverId) { hoverId = id; Redraw(); }
		int op = -1;
		if (page == PG_STUDIO) { op = SlotAt(x / K, y / K); if (op < 0) op = slotR[P_SCN].Contains(x / K, y / K) ? (int)P_SCN : prevR.Contains(x / K, y / K) ? (int)P_PREV : -1; }
		if (op < 0 && navR.Contains(x / K, y / K)) op = P_NAV;
		if (op != overPan) { overPan = op; Redraw(); }
		TRACKMOUSEEVENT te{sizeof te, TME_LEAVE, h, 0};
		if (!testing) TrackMouseEvent(&te);
		return 0;
	}
	case WM_MOUSEWHEEL: {
		if (useOn) return 0;
		POINT q{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		ScreenToClient(h, &q);
		int dir = GET_WHEEL_DELTA_WPARAM(w) > 0 ? -1 : 1;
		if (framing) { FrameZoom(FrK(), dir < 0 ? 1.05f : 1 / 1.05f); return 0; }
		if (Novo() && NvWheel(q, dir)) return 0;
		if (fxOn) { fxOff = max(0, min(fxMax, fxOff + dir)); Redraw(); return 0; }
		// Ctrl com a rodinha: em cima de um bloco, muda o tamanho dele.
		if (GET_KEYSTATE_WPARAM(w) & MK_CONTROL && page == PG_STUDIO) {
			int p = SlotAt(q.x / K, q.y / K);
			if (p < 0 && slotR[P_SCN].Contains(q.x / K, q.y / K)) p = P_SCN;
			if (p >= 0) { PanZSet(p, PanZ(p) - dir * 5); Say(Tr(L"Tamanho do bloco") + L": " + std::to_wstring(PanZ(p)) + L"%"); }
			return 0;
		}
		if (page == PG_STUDIO)
			if (int p = SlotAt(q.x / K, q.y / K); p >= HOST0 && hostMax[p] > 0) { hostOff[p] = min(hostMax[p], max(0.f, hostOff[p] + dir * 64)); Redraw(); return 0; }
		if (page == PG_STUDIO && sideMax && sideArea.Contains(q.x / K, q.y / K)) { sideOff = max(0, min(sideMax, sideOff + dir * 48)); Redraw(); return 0; }
		if (sndMax && (page == PG_STUDIO || page == PG_SOUND || page == PG_DASH) && sndArea.Contains(q.x / K, q.y / K)) { sndOff = max(0, min(sndMax, sndOff + dir)); Redraw(); return 0; }
		if (page == PG_LIVE && liveMax && liveArea.Contains(q.x / K, q.y / K)) { liveOff = max(0, min(liveMax, liveOff + dir * 64)); Redraw(); return 0; }
		if (page == PG_CONF && confMax && confArea.Contains(q.x / K, q.y / K)) { confOff = max(0, min(confMax, confOff + dir * 64)); Redraw(); return 0; }
		if (page == PG_GUEST && gMax && gArea.Contains(q.x / K, q.y / K)) { gOff = max(0, min(gMax, gOff + dir)); Redraw(); return 0; }
		if (page == PG_DASH && dashMax && !dashFull) { dashOff = max(0, min(dashMax, dashOff + dir * 64)); Redraw(); return 0; }
	}
		if (picker && page == PG_STUDIO) {
			pickOff = max(0, min(pickMax, pickOff + (GET_WHEEL_DELTA_WPARAM(w) > 0 ? -2 : 2)));
			Redraw();
		} else if (platMax && page == PG_STUDIO && [&] { POINT q{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ScreenToClient(h, &q); return platArea.Contains(q.x / K, q.y / K) != 0; }()) {
			platOff = max(0, min(platMax, platOff + (GET_WHEEL_DELTA_WPARAM(w) > 0 ? -44 : 44)));
			Redraw();
		} else if (srcMax && page == PG_STUDIO) {
			srcOff = max(0, min(srcMax, srcOff + (GET_WHEEL_DELTA_WPARAM(w) > 0 ? -44 : 44)));
			Redraw();
		}
		return 0;
	case WM_MOUSELEAVE: hoverId.clear(); overPan = -1; Redraw(); return 0;
	case WM_SETCURSOR:
		if ((HWND)w == h && (LOWORD(l) == HTCAPTION || LOWORD(l) == HTCLOSE || LOWORD(l) == HTMAXBUTTON || LOWORD(l) == HTMINBUTTON)) { SetCursor(Cur(IDC_ARROW)); return TRUE; }
		if ((HWND)w == h && LOWORD(l) == HTCLIENT) {
			POINT at;
			if (dragId.empty() && GetCursorPos(&at) && ScreenToClient(h, &at) && EditUnder(at.x, at.y) >= 0) { SetCursor(Cur(IDC_IBEAM)); return TRUE; }
			Hit *t = ById(dragId.empty() ? hoverId : dragId);
			const std::wstring bare = t ? Bare(t->id) : L"";
			const bool move = bare.compare(0, 4, L"pega") == 0 || bare == L"barpega" || bare == L"nvbarra" || bare == L"nvmovel" || bare == L"nvmove" || bare == L"nitm" || bare.compare(0, 8, L"nvguarda") == 0;
#ifdef FYW_MEDIR
			if (testing) at = handTest;
#endif
			if (t && t->grab && move) SetCursor(Hand(!dragId.empty()));
			else if (t && dragId.empty() && GripOn(bare, PointF(at.x / K, at.y / K))) SetCursor(Hand(handHeld));
			else if (bare.compare(0, 4, L"solo") == 0 || bare.compare(0, 4, L"rola") == 0) SetCursor(Cur(IDC_ARROW));
			else if (bare.compare(0, 4, L"puxa") == 0) {
				const int d = _wtoi(bare.c_str() + bare.find(L'_') + 1);
				SetCursor(Cur(d == 3 || d == 12 ? IDC_SIZENWSE : d == 6 || d == 9 ? IDC_SIZENESW : d == 1 || d == 4 ? IDC_SIZEWE : IDC_SIZENS));
			}
			else if (bare == L"cantop") SetCursor(Cur(IDC_SIZENESW));
			else SetCursor(Cur(!t ? IDC_ARROW : !t->grab || bare.compare(0, 3, L"nvi") == 0 ? IDC_HAND : bare.compare(0, 3, L"cor") == 0 ? IDC_CROSS : t->row ? IDC_SIZENS : IDC_SIZEWE));
			return TRUE;
		}
		break;
	case WM_LBUTTONDOWN: {
		if (Now() - fullAt < 400) return 0; // a tela acabou de mudar embaixo do mouse: o segundo clique de um clique duplo não vale
		if (const int i = EditUnder(GET_X_LPARAM(l), GET_Y_LPARAM(l)); i >= 0) {
			POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
			RECT c;
			if (!IsWindowVisible(edits[i])) ShowWindow(edits[i], SW_SHOWNA);
			MapWindowPoints(h, edits[i], &p, 1);
			GetClientRect(edits[i], &c);
			const LPARAM to = MAKELPARAM(max<LONG>(0, min(p.x, c.right - 1)), max<LONG>(0, min(p.y, c.bottom - 1)));
			SendMessageW(edits[i], WM_LBUTTONDOWN, w, to);
			if (GetKeyState(VK_LBUTTON) >= 0) SendMessageW(edits[i], WM_LBUTTONUP, 0, to); // já soltou
			return 0;
		}
		UndoWatch(); // guarda como estava antes deste clique
		SetFocus(h);
		showFocus = false;
		Hit *t = At(GET_X_LPARAM(l), GET_Y_LPARAM(l));
		if (!t) {
			const PointF p(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K);
			if (Novo()) { NvClick(p); return 0; }
			if (page != PG_STUDIO && page != PG_DASH && !fxOn && !framing && !useOn && tour < 0 && p.Y > TOP && !pageR.Contains(p) && !navR.Contains(p) && !deckBarR.Contains(p) && !useRect.Contains(p) && !chatR.Contains(p)) Go(PG_STUDIO);
			return 0;
		}
		if (!t->grab) { pressId = Bare(t->id); pressAt = Now(); pressPt = PointF(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K); Redraw(); }
		focusId = t->id;
		// Clicar num bloco que está meio tapado traz ele para a frente.
		if (freeOn && !useOn) if (const int p = FreeAt(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K); p >= 0 && !cfg.freeLock && FreeUnder(p)) { FreeTop(p); Redraw(); }
		slotDown = RectF(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K, 0, 0);
		if (t->grab) { grabNew = true; dragId = t->id; SetCapture(h); if (t->id.compare(0, 4, L"pega") == 0) SetCursor(Hand(true)); if (Bare(t->id).compare(0, 3, L"cor") == 0 || Bare(t->id).compare(0, 4, L"rola") == 0) DragTo(GET_X_LPARAM(l), GET_Y_LPARAM(l)); return 0; }
		if (!useOn && page == PG_STUDIO && BarPiece(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K) >= 0) { barDown = BarPiece(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K); barDrag = false; SetCapture(h); return 0; }
		if (!useOn && GrabPress(Bare(t->id), PointF(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K))) { SetCapture(h); return 0; }
		if (DotOf(Bare(t->id)) > -9) { dotDown = DotOf(Bare(t->id)); dotDrag = false; SetCapture(h); return 0; }
		if (t->drag) { dragId = t->id; SetCapture(h); DragTo(GET_X_LPARAM(l), GET_Y_LPARAM(l)); return 0; }
		auto fn = t->fn;
		fn();
		return 0;
	}
	case WM_RBUTTONUP: {
		if (useOn) return 0;
		Hit *t = At(GET_X_LPARAM(l), GET_Y_LPARAM(l));
		std::wstring id = t ? t->id : L"";
		const bool inside = !id.empty() && id[0] == L'@';
		id = Bare(id);
		navId = id;
		if (Novo() && NvRight(PointF(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K), id)) return 0;
		navAsk = navR.Contains(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K) != 0;
		dyeHere = navAsk ? L"barra" : page == PG_DASH && !fxOn ? DashAt(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K) : L"fundo";
		if (id == L"cantop" || id == L"divisa91") {
			MenuB b;
			b.head(L"Tamanho da prévia");
			b.add(b.m, L"Voltar ao automático", [] { cfg.sideW[CH > CW ? 3 : min(2, max(0, cfg.view))] = 0; SaveCfg(); Redraw(); });
			b.show();
		}
		else if (page == PG_DASH && !fxOn && id.size() == 8 && !id.compare(0, 7, L"divisa6")) {
			MenuB b;
			b.head(L"Tamanho do bloco");
			b.add(b.m, L"Voltar ao padrão", DashReset);
			b.show();
		}
		else if (id.size() > 3 && !id.compare(0, 3, L"gru") && iswdigit(id[3])) {
			const int g = _wtoi(id.c_str() + 3);
			int e = -1;
			bool on = false;
			for (auto &q : cfg.grp) if (q.second == g) { e = q.first; on |= ElOn(e); }
			if (LockedMenu([&](MenuB &b) { if (e >= 0) b.add(b.m, on ? L"Esconder o grupo" : L"Mostrar o grupo", [g, on] { GrpShow(g, !on); }); })) return 0;
			MenuB b;
			const int in = b.sub(L"O que fica dentro");
			for (size_t i = cfg.z.size(); i--;) if (const int o = cfg.z[i]; Listed(o)) {
				const bool has = GrpOf(o) == g;
				b.add(in, ElName(o).substr(0, 40), [o, g, has] { if (has) GrpLeave(o); else GrpInto(o, g); ApplyScene(); SaveCfg(); Say(has ? L"Fora da pasta." : L"Dentro da pasta. Agora elas andam juntas."); Redraw(); }, has);
			}
			b.add(b.m, L"Mudar o nome", [g] { cfg.grpName.resize(max(cfg.grpName.size(), (size_t)g + 1)); NameStart(NAME_FOLD + g, FolderText(g)); });
			if (e >= 0) {
				b.line();
				b.add(b.m, L"Trazer para a frente", [e] { ElLayer(e, true); SaveCfg(); });
				b.add(b.m, L"Mandar para trás", [e] { ElLayer(e, false); SaveCfg(); });
				b.add(b.m, on ? L"Esconder o grupo" : L"Mostrar o grupo", [g, on] { GrpShow(g, !on); });
			}
			b.line();
			b.add(b.m, L"Desagrupar", [g] { GrpUndo(g); SaveCfg(); Say(L"Grupo desfeito."); });
			b.show();
		}
		else if (id.size() > 4 && !id.compare(0, 4, L"cpas")) {
			const int f = _wtoi(id.c_str() + 4);
			if (f < 1 || f > (int)cfg.scFold.size()) return 0;
			if (LockedMenu([](MenuB &) {})) return 0;
			MenuB b;
			const int in = b.sub(L"O que fica dentro");
			for (int i : SceneSeq()) { const bool has = SceneFold(i) == f; b.add(in, SceneName(i), [i, f, has] { SceneDrop(i, -f, has ? 2 : 3, false); }, has); }
			b.add(b.m, L"Mudar o nome", [f] { NameStart(NAME_SCF + f, SceneFoldName(f)); });
			b.add(b.m, L"Desagrupar", [f] { if (naming == NAME_SCF + f) naming = -1; else if (naming > NAME_SCF + f && naming < NAME_FOLD) naming--; cfg.scFold.erase(cfg.scFold.begin() + f - 1); SaveCfg(); Say(L"Grupo desfeito."); Redraw(); });
			b.show();
		}
		else if (page == PG_STUDIO && BarPiece(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K) >= 0) {
			const int i = BarPiece(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K);
			MenuB b;
			b.add(b.m, L"Antes", [i] { BarMove(i, -1); });
			b.add(b.m, L"Depois", [i] { BarMove(i, 1); });
			b.line();
			b.add(b.m, L"Voltar ao padrão", [] { cfg.barAt = 1; cfg.barOrd = L"10234"; SaveCfg(); });
			b.show();
		}
		else if (id == L"fCam" || id == L"fCama") MenuCam(cfg.view == 1);
		else if (id == L"fTit" || id == L"fTita") MenuText(1, cfg.view == 1);
		else if (id == L"fCont" || id == L"fConta") MenuText(2, cfg.view == 1);
		else if (id == L"fChat" || id == L"fChata") MenuText(3, cfg.view == 1);
		else if (id == L"fTela" || id == L"fTelaa") MenuScreen(cfg.view == 2 ? -1 : cfg.view);
		else if (id.size() > 2 && id[0] == L'i' && id[1] == L't' && iswdigit(id[2])) MenuItem(_wtoi(id.c_str() + 2), cfg.view == 1);
		else if (std::any_of(sndSpots.begin(), sndSpots.end(), [&](auto &q) { return q.first.Contains(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K); })) {
			for (auto &q : sndSpots) if (q.first.Contains(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K)) { SndOpen(q.second); break; }
		}
		else if (id == L"micm" || id == L"micv") MenuSound(true);
		else if (id == L"pcm" || id == L"pcv") MenuSound(false);
		else if (id.size() > 3 && id[0] == L's' && id[1] == L'a' && iswdigit(id[2])) MenuAppSnd(-_wtoi(id.c_str() + 2));
		else if (id.size() > 3 && id[0] == L's' && id[1] == L'n' && iswdigit(id[2])) MenuSnd(_wtoi(id.c_str() + 2));
		else if (id == L"recl" || id == L"grav" || id == L"pasta") MenuRec();
		else if (id.size() >= 5 && id.compare(0, 4, L"plat") == 0 && iswdigit(id[4])) MenuPlat(id[4] - L'0');
		else if (id.size() >= 5 && id.compare(0, 4, L"cena") == 0 && iswdigit(id[4])) MenuScene(_wtoi(id.c_str() + 4));
		else if (!id.compare(0, 4, L"menu") || id == L"live" || id == L"pausa" || id == L"claro" || id == L"estabre" || !id.compare(0, 5, L"campo")) MenuHere(id);
		else if (inside && MenuHere(id)) {}
		else if (freeOn && FreeAt(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K) >= PAN_N) {
			MenuB b;
			b.add(b.m, L"Adicionar painel", MenuAddPan);
			FreeItems(b, FreeAt(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K));
			b.show();
		}
		else if (page == PG_STUDIO && !fxOn && (slotOn || tallOn || freeOn || SlotAt(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K) >= HOST0) && id.compare(0, 6, L"divisa") && SlotAt(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K) >= 0) MenuPanel(SlotAt(GET_X_LPARAM(l) / K, GET_Y_LPARAM(l) / K));
		else if (MenuHere(id)) {}
		else MenuApp(id.compare(0, 6, L"divisa") == 0 && id.size() == 7 ? id[6] - L'0' : -1);
		return 0;
	}
	case WM_LBUTTONUP:
		if (grabDown) {
			if (grabOn) { GrabDrop(); ReleaseCapture(); return 0; }
			GrabStop();
			ReleaseCapture();
			Hit *t = At(GET_X_LPARAM(l), GET_Y_LPARAM(l));
			if (t && t->id == focusId && t->fn) { auto fn = t->fn; fn(); }
			return 0;
		}
		if (moveP == P_NAV) { NavPut(navDrop, dropS, dropZ); SlotDrop(); Redraw(); }
		else if (moveP >= 0) {
			int a = moveP, b = dropS, z = dropZ;
			SlotDrop();
			// O Deck solto fora da janela volta a flutuar ali.
			POINT o{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
			RECT in;
			GetClientRect(h, &in);
			if (a == DeckHost() && !PtInRect(&in, o)) { ClientToScreen(h, &o); DeckOut(o); } else SlotMove(a, b, z);
			Redraw();
		}
		if (barDown >= 0) {
			const bool d = barDrag;
			barDown = -1; barDrag = false;
			ReleaseCapture();
			if (d) { SaveCfg(); Redraw(); return 0; }
			Hit *t = At(GET_X_LPARAM(l), GET_Y_LPARAM(l));
			if (t && t->id == focusId && t->fn) { auto fn = t->fn; fn(); }
			return 0;
		}
		if (dotDown > -9) {
			const bool d = dotDrag;
			dotDown = -9; dotDrag = false;
			ReleaseCapture();
			if (d) { SaveCfg(); Redraw(); return 0; }
			Hit *t = At(GET_X_LPARAM(l), GET_Y_LPARAM(l));
			if (t && t->id == focusId && t->fn) { auto fn = t->fn; fn(); }
			return 0;
		}
		if (!dragId.empty()) { if (Novo()) NvDrop(dragId); dragId.clear(); FreeDrop(); ReleaseCapture(); SaveCfg(); }
		return 0;
	case WM_CAPTURECHANGED: if (Novo()) NvStop(); if (grabDown) { GrabStop(); Redraw(); } dragId.clear(); FreeDrop(); dotDown = -9; dotDrag = false; barDown = -1; barDrag = false; if (moveP >= 0) { SlotDrop(); Redraw(); } return 0;
	case WM_CLIPBOARDUPDATE: OnClipboard(); return 0;
	case WM_APP + 78: ShowWindow(edits[E_CHAN], SW_SHOWNA); SetFocus(edits[E_CHAN]); SendMessageW(edits[E_CHAN], EM_SETSEL, 0, -1); return 0;
#ifdef FYW_MEDIR
	case WM_APP + 96: if (w == 1) CkOpen(); else if (w == 2) CkEnter(); else if (w == 3) ToggleLive(); else if (w == 4) ToggleRec(); else if (w == 5) SoftFlip(); else NvPop(POP_LIVE, nvRailR); return 0; // só nos testes
	case WM_APP + 95: SecGo((int)w); nvList = false; return 0; // só nos testes: abre uma página dos ajustes
#endif
	case WM_APP + 77: SetFocus(wnd); return 0; // o campo rolou para fora do painel
	case WM_XBUTTONUP: if (framing) FrameEnd();
		else if (fxOn || (!ClosePick() && page != PG_STUDIO)) Back(); return TRUE;
	case WM_KEYDOWN: {
		if (Novo() && NvKey(w)) return 0;
		if (w == VK_ESCAPE && grabDown) { GrabStop(); ReleaseCapture(); Redraw(); return 0; }
		if (w == VK_ESCAPE && tour >= 0) { TourEnd(); return 0; }
		if (tour >= 0 && (w == VK_RIGHT || w == VK_LEFT)) { if (w == VK_RIGHT) TourGo(tour + 1); else if (tour > 1) TourGo(tour - 1); return 0; }
		if (w == VK_ESCAPE && ckOn) { ckOn = false; CheckStop(); StartFade(); Redraw(); return 0; }
		if (w == VK_ESCAPE && useOn) { useOn = false; StartFade(); Redraw(); return 0; }
		if (w == VK_ESCAPE && byeOn) { ByeEnd(false); return 0; }
		if (w == VK_ESCAPE && dashFull) { dashFull = false; StartFade(); Redraw(); return 0; }
		if (w == VK_ESCAPE) { if (framing) FrameEnd();
		else if (fxOn) Back(); else if (!ClosePick()) { if (page != PG_STUDIO) Back(); else if (appFull) AppFull(false); } return 0; }
		if (w == VK_TAB) {
			bool back = GetKeyState(VK_SHIFT) < 0;
			// No fim dos botões, passa para o primeiro campo de texto da tela.
			if (!back && !hits.empty() && focusId == hits.back().id)
				for (HWND e : edits) if (IsWindowVisible(e)) { SetFocus(e); return 0; }
			FocusStep(back ? -1 : 1);
			return 0;
		}
		Hit *t = ById(focusId);
		if (!t) return 0;
		if (t->drag && (w == VK_LEFT || w == VK_RIGHT || w == VK_UP || w == VK_DOWN)) {
			auto fn = t->drag;
			fn(min(1.f, max(0.f, t->val + (w == VK_LEFT || w == VK_DOWN ? -.05f : .05f))));
			Redraw();
		} else if (t->fn && (w == VK_RETURN || w == VK_SPACE)) {
			auto fn = t->fn;
			fn();
		}
		return 0;
	}
	case WM_HOTKEY:
		if (w >= 200 && w < 200 + KEY_MAX && w - 200 < cfg.keys.size()) KeyRun(cfg.keys[w - 200]);
		if (w >= 100 && w < 100 + DECK_MAX) DeckRun((int)w - 100);
		return 0;
	case WM_VOICE: if (!SimUp()) VoiceHeard((int)w, l != 0); return 0;
	case WM_SIMONE: { std::wstring *p = (std::wstring *)l; const std::wstring s = *p; delete p; SimLine((int)w, s); return 0; }
	case WM_ARTE: ArtTick(); return 0;
	case WM_TWITCH: if (w == 3) OnVer((NewVer *)l); else if (w == 4) OnVerGot(l != 0); else if (w == 2) OnGoogle((GoResult *)l); else if (w == 1) OnTwJob((TwJob *)l); else OnTwitch(); return 0;
	case WM_CHAT: {
		BotRun(); // antes de mostrar: o que não pode nem chega a aparecer na live
		std::wstring t;
		auto ms = ChatGet();
		for (size_t i = ms.size() > 6 ? ms.size() - 6 : 0; i < ms.size(); i++) t += (t.empty() ? L"" : L"\n") + (GuestChat(ms[i].who) ? L"★ " + ms[i].who + L" (" + Tr(L"Convidado") + L")" : ms[i].who) + L": " + ms[i].text;
		ChatOverlay(t);
		Redraw();
		return 0;
	}
	case WM_SENSE: if (Glass()) GlassUse((DWORD *)l, false); delete[] (DWORD *)l; return 0;
	case WM_GUEST: GuestEvent(w != 0); return 0;
	case WM_EDIT: EditEnd((EditResult *)l); return 0;
	case WM_ENGINE: if (const int i = (int)(w & 0xFFFF); !OutLate(i / 16, (int)(w >> 16))) OnEngine(i / 16, i % 16, (int)l); return 0;
	case WM_CTLCOLOREDIT: {
		const int i = EditIx((HWND)l);
		DWORD t = editBr[i] ? editFg[i] : M().text, e = editBr[i] ? editBg[i] : EditColor();
		SetTextColor((HDC)w, RGB(t >> 16 & 255, t >> 8 & 255, t & 255));
		SetBkColor((HDC)w, RGB(e >> 16 & 255, e >> 8 & 255, e & 255));
		return (LRESULT)(editBr[i] ? editBr[i] : editBrush);
	}
	case WM_COMMAND:
		if (!ready || !l) return 0;
		if (HIWORD(w) == EN_CHANGE) {
			int i = LOWORD(w) - 100;
			std::wstring s = EditText((HWND)l);
			if (i < P_COUNT) {
				if (i == P_TWITCH && s != cfg.key[i]) {
					// Chave de outra conta: o título e o bot não podem continuar indo para a de antes. No meio da live, a de antes ainda é a do canal no ar.
					if (OutState(i)) { if (twLive.empty()) twLive = cfg.key[i]; }
					else if (TwOther(s, cfg.twPass)) { TwitchOff(); Say(L"Você saiu da Twitch."); }
					if (cfg.twPass.empty()) cfg.twUser.clear(); // sem autorização, o nome não diz de quem é a chave nova
				}
				cfg.key[i] = s;
				platBad[i] = 0;
			}
			else if (i < E_CHAN) cfg.server[P_KICK + i - E_SRV_KICK] = s;
			else if (i == E_CHAN) cfg.channel = s;
			else if (i == E_BIT) cfg.cBit = (int)min(60000L, wcstol(s.c_str(), nullptr, 10));
			else if (i == E_ADD || i == E_NAME || i == E_GUEST || i == E_BOTA || i == E_BOTB || i == E_SAY) return 0;
			else if (i == E_FIND) confOff = 0;
			else if (i == E_GAME) GameSlot(titOf) = s;
			else if (i >= E_PIXID && i <= E_YTKEY) { while (!s.empty() && iswspace(s.back())) s.pop_back(); cfg.link[i - E_PIXID] = s; }
			else if (i == E_TITLE) { TitSlot(titOf) = s; if (!titOf) ApplyScene(); }
			else {
				cfg.pauseText = s;
				ApplyPause(cfg.mode > 7 && DarkMode() ? M().panel & 0xFFFFFF : DarkMode() ? 0x0E0F12 : M().raised & 0xFFFFFF, DarkMode() ? 0xFFFFFF : M().text & 0xFFFFFF);
			}
			Redraw();
		}
		if (HIWORD(w) == EN_KILLFOCUS && LOWORD(w) - 100 == E_CHAN && GetFocus()) { // desistiu de trocar de canal; em outra janela (sem foco aqui), ainda está escrevendo
			chatChan = false;
			if (!chatOn.empty() && cfg.channel != chatOn) SetWindowTextW(edits[E_CHAN], chatOn.c_str());
		}
		if (HIWORD(w) == EN_KILLFOCUS) { SaveCfg(); if (LOWORD(w) - 100 >= E_PIXID && LOWORD(w) - 100 <= E_YTKEY) NumKeys(cfg.link, wnd); }
		if (HIWORD(w) == EN_KILLFOCUS || HIWORD(w) == EN_SETFOCUS) Redraw();
		return 0;
	case WM_TRAY:
		if (LOWORD(l) == WM_LBUTTONUP) OpenApp();
		else if (LOWORD(l) == WM_RBUTTONUP) MenuTray();
		return 0;
	case WM_CLOSE:
		// 0: botão X. 76: "Sair". 77: sair já confirmado.
		if (!w && cfg.tray && trayOn) { ToTray(); return 0; }
		if (AnyLive() && w != 77) {
			if (Away()) OpenApp();
			Confirm(L"Você está ao vivo. Sair encerra a live.", L"Encerrar e sair", [] { PostMessageW(wnd, WM_CLOSE, 77, 0); });
			return 0;
		}
		if ((OutState(O_REC) || OutState(O_MARK)) && w != 77) {
			Confirm(L"Você está gravando. Sair para a gravação.", L"Parar e sair", [] { PostMessageW(wnd, WM_CLOSE, 77, 0); });
			return 0;
		}
		ShowWindow(h, SW_HIDE); // some na hora; soltar a câmera pode levar uns segundos
		SaveCfg();
		StudioKeep();
		ready = false;
		DisplayDestroy();
		DestroyWindow(h);
		return 0;
	case WM_ENDSESSION: if (w) SaveCfg(); return 0;
	case WM_DESTROY: Tray(NIM_DELETE); PostQuitMessage(0); return 0;
	}
	// O Explorer reiniciou: o ícone precisa voltar, senão o app guardado fica sem porta de entrada.
	static UINT again = RegisterWindowMessageW(L"TaskbarCreated");
	if (m == again && ready) Tray(NIM_ADD);
	return DefWindowProcW(h, m, w, l);
}

// O app se chamava Fyw Studio. A pasta antiga só troca de nome, de uma vez: nada é copiado nem apagado.
// Se algum arquivo estiver em uso, esta sessão continua na pasta antiga e a próxima tenta de novo.
static std::wstring NewHome(const std::wstring &base, const wchar_t *proof)
{
	const std::wstring a = base + L"\\Fyw Studio", b = base + L"\\Belero Stream";
	auto there = [](const std::wstring &p) { const DWORD t = GetFileAttributesW(p.c_str()); return t != INVALID_FILE_ATTRIBUTES && t & FILE_ATTRIBUTE_DIRECTORY; };
	movedDirs.push_back({a, b});
	if (!there(a)) return b;
	if (there(b) && !RemoveDirectoryW(b.c_str())) { // só sai se estiver vazia
		if (!proof || GetFileAttributesW((b + proof).c_str()) != INVALID_FILE_ATTRIBUTES) return b;
		movedDirs.pop_back();
		return a;
	}
	if (proof) CopyFileW((a + proof).c_str(), (a + L"\\config-antes-do-nome.ini").c_str(), TRUE);
	for (int i = 0; i < 20; i++) {
		if (MoveFileExW(a.c_str(), b.c_str(), 0)) return b;
		Sleep(100);
	}
	movedDirs.pop_back();
	return a;
}
// As páginas prontas das imagens guardam o caminho do arquivo dentro delas.
static void PagesFix()
{
	WIN32_FIND_DATAW f;
	const std::wstring d = dataDir + L"\\imagens\\";
	const HANDLE h = FindFirstFileW((d + L"*.html").c_str(), &f);
	if (h == INVALID_HANDLE_VALUE) return;
	do {
		std::string s;
		if (FILE *i = _wfopen((d + f.cFileName).c_str(), L"rb")) { char b[4096]; for (size_t n; (n = fread(b, 1, sizeof b, i)) > 0;) s.append(b, n); fclose(i); }
		std::wstring t = W(s);
		PathFix(t);
		const std::string o = U8(t);
		if (o == s || s.empty() || t.empty()) continue;
		if (FILE *i = _wfopen((d + f.cFileName).c_str(), L"wb")) { fwrite(o.data(), 1, o.size(), i); fclose(i); }
	} while (FindNextFileW(h, &f));
	FindClose(h);
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show)
{
	if (int code; EditMain(code)) return code;
	// FYW_DADOS: pasta separada para testes, sem mexer na configuração de verdade.
	wchar_t env[MAX_PATH] = {};
	bool test = GetEnvironmentVariableW(L"FYW_DADOS", env, MAX_PATH) > 0;
	testing = test;
	if (!test) {
		// Sem janela, o outro está abrindo ou ainda soltando a câmera depois de fechar: espera um pouco em vez de sumir sem dizer nada.
		for (int i = 0;; i++) {
			const HANDLE m = CreateMutexW(nullptr, FALSE, L"FywStudioAberto");
			if (GetLastError() != ERROR_ALREADY_EXISTS) break;
			HWND o = FindWindowW(L"FywStudio", nullptr);
			if (o) {
				DWORD pid = 0;
				GetWindowThreadProcessId(o, &pid);
				AllowSetForegroundWindow(pid);
				PostMessageW(o, WM_TRAY, 0, WM_LBUTTONUP);
			}
			if (o || i >= 100) return 0;
			if (m) CloseHandle(m);
			Sleep(200);
		}
	}
#ifdef _WIN32
	auto folder = [](REFKNOWNFOLDERID id) { return KnownDir(id); };
#else
	auto folder = [](REFKNOWNFOLDERID id) {
		PWSTR p = nullptr;
		SHGetKnownFolderPath(id, 0, nullptr, &p);
		std::wstring s = p ? p : L"";
		CoTaskMemFree(p);
		return s;
	};
#endif
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	std::wstring baseD = test ? L"" : folder(FOLDERID_RoamingAppData), baseV = test ? L"" : folder(FOLDERID_Videos);
#ifdef FYW_MEDIR
	{ wchar_t t[MAX_PATH]; if (GetEnvironmentVariableW(L"FYW_MUDA", t, MAX_PATH)) { baseD = std::wstring(t) + L"\\dados"; baseV = std::wstring(t) + L"\\videos"; } } // teste da troca de nome
#endif
#ifdef _WIN32
	if (InPackage() && !baseD.empty()) {
		const std::wstring o = KnownDir(FOLDERID_RoamingAppData, true) + L"\\Belero Stream", n = baseD + L"\\Belero Stream";
		StoreCopy(o, n);
		movedDirs.push_back({o, n});
	}
#endif
	dataDir = baseD.empty() ? std::wstring(env) : NewHome(baseD, L"\\config.ini");
	videoDir = baseV.empty() ? dataDir + L"\\Videos" : NewHome(baseV, nullptr);
	if (!baseD.empty()) {
		PagesFix();
		// A cópia dos ajustes de antes da troca de nome tem as chaves daquele dia: some sozinha depois de uma semana.
		const std::wstring c = dataDir + L"\\config-antes-do-nome.ini";
		WIN32_FILE_ATTRIBUTE_DATA f;
		FILETIME n;
		GetSystemTimeAsFileTime(&n);
		auto t = [](const FILETIME &q) { return (ULONGLONG)q.dwHighDateTime << 32 | q.dwLowDateTime; };
		if (GetFileAttributesExW(c.c_str(), GetFileExInfoStandard, &f) && t(n) > t(f.ftCreationTime) + 7ull * 864000000000ull) DeleteFileW(c.c_str());
	}
	SHCreateDirectoryExW(nullptr, dataDir.c_str(), nullptr);
#ifndef _WIN32
	chmod(PxCaminho(dataDir.c_str()).c_str(), 0700); // chaves, conversas e o registro: só para quem é dono da pasta
#endif
	simDir = baseD.empty() ? dataDir + L"\\simone" : folder(FOLDERID_LocalAppData) + L"\\Belero Stream\\simone"; // grande demais para a pasta que o Windows leva de um PC para outro
#ifdef _WIN32
	if (InPackage() && !baseD.empty() && !SimReady()) { // a IA que a versão do instalador já baixou serve: são 3,6 GB
		const std::wstring mine = simDir;
		simDir = KnownDir(FOLDERID_LocalAppData, true) + L"\\Belero Stream\\simone";
		if (!SimReady(true)) simDir = mine;
	}
#endif

	// O motor vem do OBS instalado. Os plugins dele só acham os DLLs se a pasta for adicionada assim.
#ifdef _WIN32
	std::wstring bin = W(MotorDir() + "/bin/64bit");
	for (auto &c : bin) if (c == L'/') c = L'\\';
	if (GetFileAttributesW((bin + L"\\obs.dll").c_str()) == INVALID_FILE_ATTRIBUTES) {
		MessageBoxW(nullptr, Tr(L"O Belero Stream precisa do OBS Studio instalado. Instale pelo site oficial, obsproject.com.").c_str(), L"Belero Stream", MB_ICONERROR);
		return 1;
	}
	SetDllDirectoryW(bin.c_str());
	AddDllDirectory(bin.c_str());
	SetCurrentDirectoryW(bin.c_str());
	// Dentro do pacote da loja a pasta acima pode não valer. Com o motor já aberto, ele é achado pelo nome.
	LoadLibraryExW((bin + L"\\obs.dll").c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
#endif

	GdiplusStartupInput gi;
	ULONG_PTR tok;
	GdiplusStartup(&tok, &gi, nullptr);
	cfgPlain = PausePlain;
	LoadCfg();
	SceneTidy();
	SimQuem();
	LangLoad(cfg.lang);
	PauseSay(PauseReady());
#ifndef _WIN32
	PxTr = [](const std::wstring &s) { return Tr(s); }; // os textos da camada saem no idioma escolhido
#endif
	cfg.lang = LANGS[lang].code;
	// As fontes vão dentro do próprio programa.
	fonts = new PrivateFontCollection;
	for (int id : {10, 11, 12, 14, 15, 16, 17, 18, 19}) {
		HRSRC q = FindResourceW(inst, MAKEINTRESOURCEW(id), RT_RCDATA);
		if (!q) continue;
		void *b = LockResource(LoadResource(inst, q));
		DWORD n = SizeofResource(inst, q), c;
		fonts->AddMemoryFont(b, n);
		AddFontMemResourceEx(b, n, nullptr, &c);
	}
	arteFontes = fonts;
	arteIcone = ArtIcon;

	// Identidade própria na barra de tarefas: sem ela, o Windows mostra o ícone guardado do atalho, e não o da janela.
	// No pacote da loja, quem dá a identidade é o próprio pacote.
	if (!InPackage()) SetCurrentProcessExplicitAppUserModelID(testing ? L"Fyw.BeleroStream.Teste" : L"Fyw.BeleroStream");
	WNDCLASSEXW wc{sizeof wc};
	wc.lpfnWndProc = Proc;
	wc.hInstance = inst;
	wc.lpszClassName = L"FywStudio";
	wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
	wc.hIconSm = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, 0);
	RegisterClassExW(&wc);
	WNDCLASSEXW pc{sizeof pc};
	pc.lpfnWndProc = PreviewProc;
	pc.hInstance = inst;
	pc.lpszClassName = L"FywPrevia";
	pc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	RegisterClassExW(&pc);
	pc.lpfnWndProc = MenuProc;
	pc.lpszClassName = L"FywMenu";
	RegisterClassExW(&pc);
	pc.lpfnWndProc = OneProc;
	pc.lpszClassName = L"FywFlutua";
	RegisterClassExW(&pc);
	pc.lpfnWndProc = DeckProc;
	pc.lpszClassName = L"FywDeck";
	RegisterClassExW(&pc);

	wnd = CreateWindowExW(0, L"FywStudio", L"Belero Stream", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800, nullptr, nullptr, inst, nullptr);
	dpiK = K = GetDpiForWindow(wnd) / 96.f;
#ifdef FYW_MEDIR
	if (const wchar_t *z = _wgetenv(L"FYW_ESCALA")) dpiK = K = (float)wcstod(z, nullptr); // fotografa em alta mesmo num monitor comum
#endif
	for (HWND &pv : preview) pv = CreateWindowExW(0, L"FywPrevia", L"", WS_CHILD, 0, 0, 640, 360, wnd, nullptr, inst, nullptr);
	const std::wstring val[E_COUNT - E_CHAN] = {cfg.channel, cfg.pauseText, cfg.title, std::to_wstring(cfg.cBit), L"", L"", cfg.game, cfg.link[0], cfg.link[1], cfg.link[2], cfg.link[3], L"", L"", L"", L""};
	for (int i = 0; i < E_COUNT; i++) {
		edits[i] = CreateWindowExW(0, L"EDIT", (i < P_COUNT ? cfg.key[i] : i < E_CHAN ? cfg.server[P_KICK + i - E_SRV_KICK] : val[i - E_CHAN]).c_str(), WS_CHILD | ES_AUTOHSCROLL | (i < P_COUNT || i == E_PIXKEY || i == E_YTKEY ? ES_PASSWORD : i == E_BIT ? ES_NUMBER : 0), 0, 0, 10, 10, wnd, (HMENU)(INT_PTR)(100 + i), inst, nullptr);
		SetWindowLongPtrW(edits[i], GWLP_USERDATA, SetWindowLongPtrW(edits[i], GWLP_WNDPROC, (LONG_PTR)EditProc));
	}
	MakeEditFont();

	BotLoad();
	if (!EngineStart(wnd)) {
		MessageBoxW(nullptr, Tr(L"Não deu para ligar o motor de vídeo. O arquivo log.txt mostra o motivo.").c_str(), L"Belero Stream", MB_ICONERROR);
		return 1;
	}
	MONITORINFO mi{sizeof mi};
	GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTOPRIMARY), &mi);
	int sw = mi.rcWork.right - mi.rcWork.left, sh = mi.rcWork.bottom - mi.rcWork.top, ww = min(Px(1440), sw), wh = min(Px(900), sh);
	SetWindowPos(wnd, nullptr, mi.rcWork.left + (sw - ww) / 2, mi.rcWork.top + (sh - wh) / 2, ww, wh, SWP_NOZORDER);
	Veil(wnd);
	if (testing) SetWindowLongPtrW(wnd, GWL_EXSTYLE, GetWindowLongPtrW(wnd, GWL_EXSTYLE) | WS_EX_TOOLWINDOW); // cópia de teste fora da barra de tarefas
	for (int k = 0; k < 5; k++) DisplayCreate(k < 2 ? k : k + 2, preview[k]);
	if (cfg.two) { cfg.two = false; TwoSet(true); } else AirKeep();
	auto over = [&](const wchar_t *t) { return CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, L"FywFlutua", t, WS_POPUP | WS_CLIPCHILDREN, 0, 0, 10, 10, nullptr, nullptr, inst, nullptr); };
	oneBar = over(L"Belero barrinha");
	noteF = over(L"Belero aviso por cima");
	SetWindowLongPtrW(noteF, GWL_EXSTYLE, GetWindowLongPtrW(noteF, GWL_EXSTYLE) | WS_EX_LAYERED | WS_EX_TRANSPARENT);
	SetWindowLongPtrW(oneBar, GWL_EXSTYLE, GetWindowLongPtrW(oneBar, GWL_EXSTYLE) | WS_EX_LAYERED);
	oneTip = over(L"Belero dica");
	card[0] = over(L"Belero miniatura");
	card[1] = over(L"Belero webcam");
	SetWindowLongPtrW(card[1], GWL_EXSTYLE, GetWindowLongPtrW(card[1], GWL_EXSTYLE) | WS_EX_LAYERED);
	oneChatW = over(L"Belero chat");
	SetWindowLongPtrW(oneChatW, GWL_EXSTYLE, GetWindowLongPtrW(oneChatW, GWL_EXSTYLE) | WS_EX_LAYERED);
	liftW = over(L"Belero painel");
	// Dona: a janela do app, para a dica ficar sempre logo acima dela e nunca por cima dos outros programas.
	noteW = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TRANSPARENT, L"FywFlutua", L"Belero aviso", WS_POPUP, 0, 0, 10, 10, wnd, nullptr, inst, nullptr);
	tipW = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TRANSPARENT, L"FywFlutua", L"Belero dica", WS_POPUP, 0, 0, 10, 10, wnd, nullptr, inst, nullptr);
	SetWindowLongPtrW(liftW, GWL_EXSTYLE, GetWindowLongPtrW(liftW, GWL_EXSTYLE) | WS_EX_LAYERED | WS_EX_TRANSPARENT);
	KbMake(inst);
	deckW = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_LAYERED, L"FywDeck", L"Belero deck", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, inst, nullptr);
	Veil(deckW);
	LockMake();
	cardView[0] = CreateWindowExW(0, L"FywFlutua", L"", WS_CHILD, 0, 0, 160, 90, card[0], nullptr, inst, nullptr);
	DisplayCreate(2, cardView[0]);
	ready = true;
	VerBoot();
	if (IsIconic(wnd)) OneShow(cfg.one); // minimizado enquanto ainda abria
	fade = 0;
	SetMode(cfg.mode, -1);
	ApplyPause(0x0E0F12, 0xFFFFFF);
	PadsInit();
	HintMake();
#ifdef _WIN32
	if (cfg.hideApp) SetWindowDisplayAffinity(wnd, 0x11);
#else
	if (!SetWindowDisplayAffinity(wnd, 0x11)) cfg.hideApp = false, cfg.showOne = true; // a tela diz a verdade: aqui o app aparece
	else if (!cfg.hideApp) SetWindowDisplayAffinity(wnd, 0);
#endif
	if (cfg.clips && !ClipsOn().empty()) lateClips = 12;
	if (cfg.voice && !VoiceOn().empty()) lateVoice = 12;
	AddClipboardFormatListener(wnd);
	Hotkeys();
	DeckHotkeys(true);
	DeckPlace();
	if (!cfg.channel.empty()) ChatGo(); else ChatAuto();
	NumKeys(cfg.link, wnd);
	Tray(NIM_ADD);
	SetTimer(wnd, 1, 66, nullptr);
	SetTimer(wnd, 2, 500, nullptr);
	BoxStart();
	// A chave foi trocada pela de outra conta no meio da live, e o app fechou antes de esquecer a de antes.
	if (TwOther(cfg.key[P_TWITCH], cfg.twPass)) { TwitchOff(); SaveCfg(); Say(L"Você saiu da Twitch."); }
	if (!cfg.twPass.empty()) { TwJob j; j.pass = cfg.twPass; TwAsk(wnd, j); TwFaceAsk(); }
	enterAt = Now() + 200;
	if (!cfg.toured && page == PG_STUDIO && !fxOn) TourGo(0);
	if (WinTest()) ShowWindow(wnd, SW_SHOWNOACTIVATE);
	else {
		const bool big = WinOpen();
		ShowWindow(wnd, big && (show == SW_SHOWNORMAL || show == SW_SHOWDEFAULT || show == SW_SHOW) ? SW_SHOWMAXIMIZED : show);
	}
	winKept = true;

	MSG msg;
	while (GetMessageW(&msg, nullptr, 0, 0)) {
		if ((msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN) && DeckKeyDown((int)msg.wParam)) continue;
		if (msg.message == WM_KEYDOWN && msg.wParam == VK_F11 && !(msg.lParam & 1 << 30) && GetKeyState(VK_CONTROL) >= 0 && GetKeyState(VK_SHIFT) >= 0) { AppFull(!appFull); continue; }
		if (msg.message == WM_KEYDOWN && GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) {
			// Como no navegador: Ctrl e mais, Ctrl e menos, Ctrl e zero.
			const WPARAM v = msg.wParam;
			if (v == VK_OEM_PLUS || v == VK_ADD) { UiSet(cfg.ui + 10); continue; }
			if (v == VK_OEM_MINUS || v == VK_SUBTRACT) { UiSet(cfg.ui - 10); continue; }
			if (v == '0' || v == VK_NUMPAD0) { UiSet(100); continue; }
		}
		if (msg.message == WM_KEYDOWN && (msg.wParam == 'Z' || msg.wParam == 'Y') && (GetKeyState(VK_CONTROL) < 0 || (testing && msg.lParam == 77)) && GetKeyState(VK_MENU) >= 0) {
			HWND f = GetFocus();
			bool writing = typing();
			for (HWND e : edits) writing = writing || (e == f && SendMessageW(e, EM_CANUNDO, 0, 0));
			if (!writing) { UndoGo(msg.wParam == 'Z' && GetKeyState(VK_SHIFT) >= 0); continue; }
		}
		TranslateMessage(&msg);
		HandSync(msg);
#ifdef FYW_MEDIR
		if (testing && msg.message >= WM_MOUSEFIRST && msg.message <= WM_MBUTTONUP && msg.hwnd == wnd) handTest = {GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam)};
#endif
		DispatchMessageW(&msg);
		HandShow(msg);
#ifdef FYW_MEDIR
		if (testing && msg.message >= WM_MOUSEFIRST && msg.message <= WM_MBUTTONUP && IsWindow(msg.hwnd)) { // o Windows não pede o cursor em mouse de mentira
			if (msg.message == WM_MOUSEMOVE && !GetCapture()) SendMessageW(msg.hwnd, WM_SETCURSOR, (WPARAM)msg.hwnd, HTCLIENT);
			static int was = -1;
			const HCURSOR c = GetCursor();
			const int now = handOpen && c == handOpen ? 1 : handOpen && c == handShut ? 2 : 0;
			if (now != was) {
				was = now;
				if (FILE *f = _wfopen((std::wstring(_wgetenv(L"FYW_DADOS")) + L"\\maos.txt").c_str(), L"a")) { fprintf(f, "%s %ls %ld,%ld\n", now == 1 ? "aberta" : now ? "fechada" : "outro", msg.hwnd == wnd ? Bare(dragId.empty() ? hoverId : dragId).c_str() : L"outra janela", (long)GET_X_LPARAM(msg.lParam), (long)GET_Y_LPARAM(msg.lParam)); fclose(f); }
			}
		}
#endif
	}
	BarReserve(true); // devolve a faixa da tela
	VoiceStop();
	SimStop();
	TwStop();
	ChatStop();
#ifndef _WIN32
	void BoxStop();
	BoxStop();
#endif
	EngineStop();
	// Tudo salvo. Sair direto: um leitor de imagem do Windows às vezes prende o fechamento.
	TerminateProcess(GetCurrentProcess(), 0);
	return 0;
}
