// janela.cpp
#pragma once
#include "windows.h"
#define CC_RGBINIT 1
#define CC_FULLOPEN 2
struct CHOOSECOLORW { DWORD lStructSize; HWND hwndOwner, hInstance; COLORREF rgbResult, *lpCustColors; DWORD Flags; LPARAM lCustData; void *lpfnHook; LPCWSTR lpTemplateName; };
BOOL ChooseColorW(CHOOSECOLORW *c);
