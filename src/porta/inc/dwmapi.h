// janela.cpp
#pragma once
#include "windows.h"
#define DWMWA_TRANSITIONS_FORCEDISABLED 3
HRESULT DwmSetWindowAttribute(HWND h, DWORD a, const void *v, DWORD n); // 33 (canto redondo) falha se a plataforma não faz: o app usa SetWindowRgn
HRESULT DwmGetWindowAttribute(HWND h, DWORD a, void *v, DWORD n);
