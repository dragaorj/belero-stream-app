// sistema.cpp
#pragma once
#include "windows.h"
#define COINIT_APARTMENTTHREADED 2
inline HRESULT CoInitializeEx(void *, DWORD) { return S_OK; } // não há COM fora do Windows
inline void CoUninitialize() {}
HRESULT CLSIDFromString(LPCWSTR s, CLSID *out);
