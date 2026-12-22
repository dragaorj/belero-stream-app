// rede.cpp, com a libcurl do sistema aberta na hora. Certificado sempre conferido.
#pragma once
#include "windows.h"
typedef void *HINTERNET;
typedef WORD INTERNET_PORT;
#define INTERNET_DEFAULT_HTTPS_PORT 443
#define WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY 4
#define WINHTTP_FLAG_SECURE 0x00800000
#define WINHTTP_QUERY_STATUS_CODE 19
#define WINHTTP_QUERY_FLAG_NUMBER 0x20000000
#define WINHTTP_NO_PROXY_NAME nullptr
#define WINHTTP_NO_PROXY_BYPASS nullptr
#define WINHTTP_NO_REFERER nullptr
#define WINHTTP_DEFAULT_ACCEPT_TYPES nullptr
#define WINHTTP_NO_ADDITIONAL_HEADERS nullptr
#define WINHTTP_NO_REQUEST_DATA nullptr
#define WINHTTP_HEADER_NAME_BY_INDEX nullptr
#define WINHTTP_NO_HEADER_INDEX nullptr
HINTERNET WinHttpOpen(LPCWSTR agent, DWORD access, LPCWSTR proxy, LPCWSTR bypass, DWORD fl);
BOOL WinHttpSetTimeouts(HINTERNET h, int resolve, int connect, int send, int receive);
HINTERNET WinHttpConnect(HINTERNET s, LPCWSTR host, INTERNET_PORT port, DWORD);
HINTERNET WinHttpOpenRequest(HINTERNET c, LPCWSTR verb, LPCWSTR path, LPCWSTR version, LPCWSTR referer, LPCWSTR *accept, DWORD fl);
BOOL WinHttpSendRequest(HINTERNET r, LPCWSTR heads, DWORD headLen, void *body, DWORD bodyLen, DWORD total, DWORD_PTR);
BOOL WinHttpReceiveResponse(HINTERNET r, void *);
BOOL WinHttpQueryHeaders(HINTERNET r, DWORD what, LPCWSTR name, void *out, DWORD *n, DWORD *index);
BOOL WinHttpReadData(HINTERNET r, void *b, DWORD n, DWORD *got);
BOOL WinHttpCloseHandle(HINTERNET h);
