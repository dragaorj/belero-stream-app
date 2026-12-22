#pragma once
#include "windows.h"
#define NIM_ADD 0
#define NIM_MODIFY 1
#define NIM_DELETE 2
#define NIF_MESSAGE 1
#define NIF_ICON 2
#define NIF_TIP 4
#define NIF_INFO 0x10
#define NIIF_USER 4
#define NIIF_NOSOUND 0x10
#define ABM_NEW 0
#define ABM_REMOVE 1
#define ABM_QUERYPOS 2
#define ABM_SETPOS 3
#define ABN_POSCHANGED 1
#define ABE_TOP 1
#define ABE_BOTTOM 3
struct NOTIFYICONDATAW { DWORD cbSize; HWND hWnd; UINT uID, uFlags, uCallbackMessage; HICON hIcon; WCHAR szTip[128]; DWORD dwState, dwStateMask; WCHAR szInfo[256]; union { UINT uTimeout, uVersion; }; WCHAR szInfoTitle[64]; DWORD dwInfoFlags; GUID guidItem; HICON hBalloonIcon; };
struct APPBARDATA { DWORD cbSize; HWND hWnd; UINT uCallbackMessage, uEdge; RECT rc; LPARAM lParam; };
// janela.cpp
BOOL Shell_NotifyIconW(DWORD what, NOTIFYICONDATAW *d); // FALSE se o sistema não tem lugar para o ícone
UINT_PTR SHAppBarMessage(DWORD what, APPBARDATA *d); // 0 se a plataforma não reserva faixa da tela
// sistema.cpp: site, arquivo, pasta ou programa (xdg-open; open no Mac). Mais que 32 é certo. Nunca passa pelo shell.
HINSTANCE ShellExecuteW(HWND, LPCWSTR verb, LPCWSTR f, LPCWSTR args, LPCWSTR dir, int show);
