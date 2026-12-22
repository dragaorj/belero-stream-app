// sistema.cpp
#pragma once
#include "objbase.h"
#include "shellapi.h"
typedef GUID KNOWNFOLDERID;
typedef const GUID &REFKNOWNFOLDERID;
inline const GUID FOLDERID_RoamingAppData{0x3EB685DB, 0x65F9, 0x4CF6, {0xA0, 0x3A, 0xE3, 0xEF, 0x65, 0x72, 0x9F, 0x3D}}; // XDG_CONFIG_HOME; ~/Library/Application Support
inline const GUID FOLDERID_LocalAppData{0xF1B32785, 0x6FBA, 0x4FCF, {0x9D, 0x55, 0x7B, 0x8E, 0x7F, 0x15, 0x70, 0x91}}; // XDG_DATA_HOME; ~/Library/Application Support
inline const GUID FOLDERID_Videos{0x18989B1D, 0x99B5, 0x455B, {0x84, 0x1C, 0xAB, 0x7C, 0x74, 0xE4, 0xDD, 0xFC}}; // XDG_VIDEOS_DIR; ~/Movies
HRESULT SHGetKnownFolderPath(REFKNOWNFOLDERID id, DWORD, HANDLE, PWSTR *out); // com CoTaskMemFree; sai com \ no lugar de /
int SHCreateDirectoryExW(HWND, LPCWSTR d, void *); // cria as pastas do caminho todo; 0 é certo
inline HRESULT SetCurrentProcessExplicitAppUserModelID(LPCWSTR) { return S_OK; }
// Mostrar um arquivo na pasta dele.
typedef wchar_t *PIDLIST_ABSOLUTE;
PIDLIST_ABSOLUTE ILCreateFromPathW(LPCWSTR f);
void ILFree(PIDLIST_ABSOLUTE p);
HRESULT SHOpenFolderAndSelectItems(const wchar_t *p, UINT, const void *, DWORD);
