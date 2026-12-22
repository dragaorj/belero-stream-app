// sistema.cpp: guarda com uma chave própria do usuário, num arquivo 0600. Nada disto vai para registro nenhum.
#pragma once
#include "windows.h"
struct DATA_BLOB { DWORD cbData; BYTE *pbData; };
BOOL CryptProtectData(DATA_BLOB *in, LPCWSTR, DATA_BLOB *, void *, void *, DWORD, DATA_BLOB *out); // out com LocalFree
BOOL CryptUnprotectData(DATA_BLOB *in, LPWSTR *, DATA_BLOB *, void *, void *, DWORD, DATA_BLOB *out);
