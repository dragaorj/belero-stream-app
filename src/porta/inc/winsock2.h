// rede.cpp. As funções são as do próprio sistema; só muda o que o Windows faz diferente.
#pragma once
#include "windows.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <atomic>
#include <cerrno>
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define WSAETIMEDOUT 10060
struct WSADATA { WORD wVersion, wHighVersion; };
int WSAStartup(WORD ver, WSADATA *d); // também ignora o SIGPIPE
inline int WSACleanup() { return 0; }
#define SD_SEND 1 // SHUT_WR
int WSAGetLastError(); // EAGAIN (o tempo de SO_RCVTIMEO acabou) e ETIMEDOUT viram WSAETIMEDOUT
int closesocket(SOCKET s); // acorda quem está preso em recv, como no Windows: shutdown e close
int ioctlsocket(SOCKET s, long cmd, u_long *v);
int PxSockOpt(SOCKET s, int level, int opt, const char *v, int n); // SO_RCVTIMEO vem em milissegundos, num DWORD
int PxSelect(fd_set *r, fd_set *w, fd_set *e, timeval *t); // o Windows não usa o primeiro número do select
// O chat: conexão cifrada, com o certificado conferido. Get: >0 quantos bytes vieram, 0 acabou, -1 ainda nada depois de ms.
void *PxTls(const char *host, const char *port, const std::atomic<bool> &stop);
int PxTlsGet(void *tls, char *b, int n, int ms);
bool PxTlsPut(void *tls, const char *b, int n);
void PxTlsEnd(void *tls);
#define setsockopt(s, l, o, v, n) PxSockOpt(s, l, o, v, (int)(n))
#define select(n, r, w, e, t) PxSelect(r, w, e, t)
