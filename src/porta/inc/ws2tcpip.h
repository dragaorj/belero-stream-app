// rede.cpp
#pragma once
#include "winsock2.h"
struct ADDRINFOW { int ai_flags, ai_family, ai_socktype, ai_protocol; size_t ai_addrlen; wchar_t *ai_canonname; sockaddr *ai_addr; ADDRINFOW *ai_next; };
int GetAddrInfoW(LPCWSTR host, LPCWSTR port, const ADDRINFOW *hint, ADDRINFOW **out);
void FreeAddrInfoW(ADDRINFOW *a);
