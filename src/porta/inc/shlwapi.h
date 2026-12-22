#pragma once
#include "windows.h"
inline LPCWSTR PathFindFileNameW(LPCWSTR f) { LPCWSTR o = f; for (; *f; f++) if ((*f == L'\\' || *f == L'/') && f[1]) o = f + 1; return o; }
