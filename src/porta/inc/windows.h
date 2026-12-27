// Fora do Windows, este arquivo entra no lugar do windows.h de verdade e declara só o que o Belero Stream usa.
// Quem faz cada função: o comentário de cada bloco. Funções nossas, que não existem no Windows: ../porta.h.
#pragma once
#ifdef _WIN32
#error "src/porta/inc não pode entrar no include do Windows"
#endif
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cwchar>
#include <cwctype>
#include <cmath>
#include <climits>

// ---------- tipos ----------
#define WINAPI
#define CALLBACK
#define APIENTRY
#define FAR
#ifdef __APPLE__
// O Mac também tem um BOOL, de 1 byte. O dele entra primeiro, e dali em diante o nome vale o do Windows.
#include <objc/objc-runtime.h>
typedef int PxBOOL;
#define BOOL PxBOOL
#else
typedef int BOOL;
#endif
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int DWORD; // no Windows long tem 32 bits; aqui tem 64
typedef int LONG, INT;
typedef unsigned int UINT, ULONG;
typedef short SHORT;
typedef unsigned short USHORT;
typedef long long LONGLONG;
typedef unsigned long long ULONGLONG, ULONG64, DWORD64;
typedef intptr_t INT_PTR, LONG_PTR;
typedef uintptr_t UINT_PTR, ULONG_PTR, DWORD_PTR;
typedef size_t SIZE_T;
typedef wchar_t WCHAR; // 4 bytes
typedef wchar_t *PWSTR, *LPWSTR;
typedef const wchar_t *LPCWSTR, *PCWSTR;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef void *LPVOID;
typedef const void *LPCVOID;
typedef DWORD *LPDWORD, COLORREF;
typedef LONG HRESULT;
typedef UINT_PTR WPARAM;
typedef LONG_PTR LPARAM, LRESULT;
typedef void *HANDLE, *HGLOBAL, *HLOCAL, *HGDIOBJ, *HRSRC;
#define PX_ALCA(n) struct n##__; typedef struct n##__ *n
PX_ALCA(HWND); PX_ALCA(HDC); PX_ALCA(HBITMAP); PX_ALCA(HBRUSH); PX_ALCA(HFONT); PX_ALCA(HRGN);
PX_ALCA(HICON); PX_ALCA(HMENU); PX_ALCA(HMONITOR); PX_ALCA(HINSTANCE); PX_ALCA(HKL); PX_ALCA(HKEY);
#undef PX_ALCA
typedef HICON HCURSOR;
typedef HINSTANCE HMODULE;
struct GUID { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; };
typedef GUID CLSID, IID;
inline bool operator==(const GUID &a, const GUID &b) { return !memcmp(&a, &b, sizeof a); }
struct POINT { LONG x, y; };
struct SIZE { LONG cx, cy; };
struct RECT { LONG left, top, right, bottom; };
union LARGE_INTEGER { LONGLONG QuadPart; };
struct FILETIME { DWORD dwLowDateTime, dwHighDateTime; };
struct SYSTEMTIME { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; };
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define INFINITE 0xFFFFFFFFu
#define S_OK ((HRESULT)0)
#define E_FAIL ((HRESULT)0x80004005)
#define SUCCEEDED(h) ((HRESULT)(h) >= 0)
#define FAILED(h) ((HRESULT)(h) < 0)
#define LOWORD(l) ((WORD)((DWORD_PTR)(l) & 0xFFFF))
#define HIWORD(l) ((WORD)((DWORD_PTR)(l) >> 16 & 0xFFFF))
#define LOBYTE(w) ((BYTE)((DWORD_PTR)(w) & 0xFF))
#define HIBYTE(w) ((BYTE)((DWORD_PTR)(w) >> 8 & 0xFF))
#define MAKEWORD(a, b) ((WORD)((BYTE)(a) | (WORD)(BYTE)(b) << 8))
#define MAKELONG(a, b) ((LONG)((WORD)(a) | (DWORD)(WORD)(b) << 16))
#define MAKELPARAM(l, h) ((LPARAM)(DWORD)MAKELONG(l, h))
#define MAKEINTRESOURCEW(i) ((LPWSTR)(ULONG_PTR)(WORD)(i))
#define MAKEINTRESOURCEA(i) ((LPSTR)(ULONG_PTR)(WORD)(i))

// ---------- sistema.cpp: erros, arquivos, texto, tempo, memória, processos ----------
#define ERROR_SUCCESS 0
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_PATH_NOT_FOUND 3
#define ERROR_ACCESS_DENIED 5
#define ERROR_DISK_FULL 112
#define ERROR_ALREADY_EXISTS 183
#define INVALID_HANDLE_VALUE ((HANDLE)(LONG_PTR)-1)
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define FILE_ATTRIBUTE_READONLY 0x1
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80
#define MOVEFILE_REPLACE_EXISTING 1
#define DUPLICATE_SAME_ACCESS 2
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000
#define CP_UTF8 65001
#define GMEM_MOVEABLE 2
#define GET_MODULE_HANDLE_EX_FLAG_PIN 1
#define GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT 2
#define GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS 4
#define LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR 0x100
#define LOAD_LIBRARY_SEARCH_DEFAULT_DIRS 0x1000
#define RT_RCDATA MAKEINTRESOURCEW(10)
#define HKEY_CURRENT_USER ((HKEY)(ULONG_PTR)0x80000001)
#define RRF_RT_REG_DWORD 0x10
enum GET_FILEEX_INFO_LEVELS { GetFileExInfoStandard };
enum NORM_FORM { NormalizationC = 1, NormalizationD = 2 };
struct WIN32_FILE_ATTRIBUTE_DATA { DWORD dwFileAttributes; FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime; DWORD nFileSizeHigh, nFileSizeLow; };
struct WIN32_FIND_DATAW { DWORD dwFileAttributes; FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime; DWORD nFileSizeHigh, nFileSizeLow; wchar_t cFileName[MAX_PATH]; };
struct MEMORYSTATUSEX { DWORD dwLength, dwMemoryLoad; ULONGLONG ullTotalPhys, ullAvailPhys, ullTotalPageFile, ullAvailPageFile, ullTotalVirtual, ullAvailVirtual, ullAvailExtendedVirtual; };
typedef DWORD (*LPTHREAD_START_ROUTINE)(void *);
typedef void (*FARPROC)();
DWORD GetLastError();
void SetLastError(DWORD e);
// Todo caminho chega com \ ou /; por dentro vira UTF-8 com /.
DWORD GetFileAttributesW(LPCWSTR f);
BOOL GetFileAttributesExW(LPCWSTR f, GET_FILEEX_INFO_LEVELS, void *out); // sem data de criação, usa a de modificação
BOOL DeleteFileW(LPCWSTR f);
BOOL CopyFileW(LPCWSTR from, LPCWSTR to, BOOL failIfThere);
BOOL MoveFileExW(LPCWSTR from, LPCWSTR to, DWORD flags); // sem MOVEFILE_REPLACE_EXISTING, falha se o destino existe
BOOL CreateDirectoryW(LPCWSTR d, void *);
BOOL RemoveDirectoryW(LPCWSTR d);
BOOL SetCurrentDirectoryW(LPCWSTR d);
HANDLE FindFirstFileW(LPCWSTR pattern, WIN32_FIND_DATAW *f); // só * e ? no último pedaço
BOOL FindNextFileW(HANDLE h, WIN32_FIND_DATAW *f);
BOOL FindClose(HANDLE h);
DWORD GetEnvironmentVariableW(LPCWSTR k, LPWSTR b, DWORD n);
// Lê UTF-8, UTF-16LE e UTF-32LE (os dois últimos pela marca do começo: FF FE e FF FE 00 00); grava sempre em UTF-8.
UINT GetPrivateProfileIntW(LPCWSTR sec, LPCWSTR key, INT def, LPCWSTR f);
DWORD GetPrivateProfileStringW(LPCWSTR sec, LPCWSTR key, LPCWSTR def, LPWSTR b, DWORD n, LPCWSTR f); // sec ou key nulo: lista os nomes, separados por zero
BOOL WritePrivateProfileStringW(LPCWSTR sec, LPCWSTR key, LPCWSTR v, LPCWSTR f); // v nulo apaga
int MultiByteToWideChar(UINT cp, DWORD fl, LPCSTR s, int n, LPWSTR out, int cap);
int WideCharToMultiByte(UINT cp, DWORD fl, LPCWSTR s, int n, LPSTR out, int cap, LPCSTR, BOOL *);
int NormalizeString(NORM_FORM f, LPCWSTR s, int n, LPWSTR out, int cap);
int lstrcmpiW(LPCWSTR a, LPCWSTR b);
LPWSTR CharUpperW(LPWSTR s);
DWORD CharUpperBuffW(LPWSTR s, DWORD n);
int GetUserDefaultLocaleName(LPWSTR b, int n); // "pt-BR"
ULONGLONG GetTickCount64(); // relógio que não volta atrás e que anda com o PC dormindo
DWORD GetTickCount();
BOOL QueryPerformanceCounter(LARGE_INTEGER *v);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *v);
void GetLocalTime(SYSTEMTIME *t);
void GetSystemTimeAsFileTime(FILETIME *t);
void Sleep(DWORD ms);
BOOL GlobalMemoryStatusEx(MEMORYSTATUSEX *m);
HGLOBAL GlobalAlloc(UINT fl, SIZE_T n);
void *GlobalLock(HGLOBAL h);
BOOL GlobalUnlock(HGLOBAL h);
SIZE_T GlobalSize(HGLOBAL h);
HGLOBAL GlobalFree(HGLOBAL h);
HLOCAL LocalFree(HLOCAL h);
HANDLE GetCurrentProcess();
HANDLE GetCurrentThread();
DWORD GetCurrentProcessId();
DWORD GetCurrentThreadId();
HANDLE OpenProcess(DWORD access, BOOL, DWORD pid);
BOOL TerminateProcess(HANDLE p, UINT code); // só o próprio processo: _exit
BOOL QueryFullProcessImageNameW(HANDLE p, DWORD, LPWSTR b, DWORD *n);
HANDLE CreateThread(void *, SIZE_T, LPTHREAD_START_ROUTINE f, void *arg, DWORD, DWORD *id);
HANDLE CreateMutexW(void *, BOOL, LPCWSTR name); // com nome: arquivo travado; se outro já tem, GetLastError dá ERROR_ALREADY_EXISTS
BOOL DuplicateHandle(HANDLE, HANDLE h, HANDLE, HANDLE *out, DWORD, BOOL, DWORD); // GetCurrentThread vira a tarefa de verdade
BOOL CloseHandle(HANDLE h);
HMODULE GetModuleHandleW(LPCWSTR n); // nulo: o próprio app. Nome de DLL do Windows: nullptr
BOOL GetModuleHandleExA(DWORD fl, LPCSTR n, HMODULE *m);
BOOL GetModuleHandleExW(DWORD fl, LPCWSTR n, HMODULE *m);
DWORD GetModuleFileNameA(HMODULE m, LPSTR b, DWORD n);
DWORD GetModuleFileNameW(HMODULE m, LPWSTR b, DWORD n); // sai com \, como o código comum espera
FARPROC GetProcAddress(HMODULE m, LPCSTR n); // m nulo: nullptr
HRSRC FindResourceW(HMODULE, LPCWSTR id, LPCWSTR type); // PxRecurso, em porta.h
HGLOBAL LoadResource(HMODULE, HRSRC r);
void *LockResource(HGLOBAL r);
DWORD SizeofResource(HMODULE, HRSRC r);
LONG RegGetValueW(HKEY, LPCWSTR key, LPCWSTR v, DWORD fl, DWORD *type, void *out, DWORD *n); // só AppsUseLightTheme: o claro ou escuro do sistema
inline void CoTaskMemFree(void *p) { free(p); }

// ---------- sistema.cpp: o que o C do Windows tem a mais ----------
typedef long long __time64_t;
inline __time64_t _time64(__time64_t *t) { const __time64_t v = (__time64_t)time(nullptr); if (t) *t = v; return v; }
inline int _localtime64_s(tm *o, const __time64_t *t) { const time_t v = (time_t)*t; return localtime_r(&v, o) ? 0 : 1; }
inline __time64_t _mkgmtime64(tm *t) { return timegm(t); }
FILE *_wfopen(LPCWSTR f, LPCWSTR mode); // aceita "a, ccs=UTF-8"
const wchar_t *_wgetenv(LPCWSTR k); // guarda uma cópia por nome; nullptr se não existe
inline int _wtoi(const wchar_t *s) { return s ? (int)wcstol(s, nullptr, 10) : 0; }
inline double _wtof(const wchar_t *s) { return s ? wcstod(s, nullptr) : 0; }
inline long long _wtoi64(const wchar_t *s) { return s ? wcstoll(s, nullptr, 10) : 0; }
inline int _wcsicmp(const wchar_t *a, const wchar_t *b) { return wcscasecmp(a, b); }
inline int _wcsnicmp(const wchar_t *a, const wchar_t *b, size_t n) { return wcsncasecmp(a, b, n); }
template <size_t N, class... A> int swprintf_s(wchar_t (&b)[N], const wchar_t *f, A... a) { return swprintf(b, N, f, a...); }
template <class... A> int swprintf_s(wchar_t *b, size_t n, const wchar_t *f, A... a) { return swprintf(b, n, f, a...); }
template <class... A> int swscanf_s(const wchar_t *s, const wchar_t *f, A... a) { return swscanf(s, f, a...); } // sem %s nem %c
template <class... A> int sscanf_s(const char *s, const char *f, A... a) { return sscanf(s, f, a...); }
#define _TRUNCATE ((size_t)-1)
inline int wcsncpy_s(wchar_t *b, size_t cap, const wchar_t *s, size_t n) { size_t i = 0; for (; i + 1 < cap && i < n && s[i]; i++) b[i] = s[i]; if (cap) b[i] = 0; return 0; }
template <size_t N> int wcsncpy_s(wchar_t (&b)[N], const wchar_t *s, size_t n) { return wcsncpy_s(b, N, s, n); }
template <size_t N> int wcscpy_s(wchar_t (&b)[N], const wchar_t *s) { return wcsncpy_s(b, N, s, _TRUNCATE); }

#include "winuser.h"
