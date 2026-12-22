// Arquivos, texto, tempo, tarefas, INI, pastas conhecidas e segredos, com o que o Linux e o Mac têm.
// Todo caminho chega com \ ou / e sai com \, como o código comum espera. Texto do sistema é sempre UTF-8.
#ifndef _WIN32
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <clocale>
#include <condition_variable>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <dirent.h>
#include <dlfcn.h>
#include <execinfo.h>
#include <fcntl.h>
#include <langinfo.h>
#include <pthread.h>
#include <pwd.h>
#include <sched.h>
#include <semaphore.h>
#include <signal.h>
#include <spawn.h>
#include <sys/file.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <sys/ucontext.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <libproc.h>
#include <mach-o/dyld.h>
#include <mach/mach.h>
#include <sys/sysctl.h>
#else
#include <sys/syscall.h>
#endif
#include "porta.h"
#include <shlobj.h>
#include <wincrypt.h>
#include "acentos.inl"
#ifndef RENAME_NOREPLACE
#define RENAME_NOREPLACE 1
#endif
extern char **environ;

// ---------- erros ----------
static thread_local DWORD erro;
DWORD GetLastError() { return erro; }
void SetLastError(DWORD e) { erro = e; }
static DWORD DoErrno(int e)
{
	switch (e) {
	case 0: return 0;
	case ENOENT: return ERROR_FILE_NOT_FOUND;
	case ENOTDIR: return ERROR_PATH_NOT_FOUND;
	case EACCES: case EPERM: case EISDIR: case EROFS: return ERROR_ACCESS_DENIED;
	case EEXIST: return ERROR_ALREADY_EXISTS;
	case ENOSPC: case EDQUOT: return ERROR_DISK_FULL;
	case ENOTEMPTY: return 145;
	case EMFILE: case ENFILE: return 4;
	case ENOMEM: return 8;
	case EXDEV: return 17;
	case ENAMETOOLONG: return 206;
	case EBUSY: case ETXTBSY: return 32;
	case ESRCH: case EINVAL: return 87;
	}
	return 31;
}
static BOOL Falha(DWORD e) { erro = e; return FALSE; }
static BOOL FalhaErrno() { return Falha(DoErrno(errno)); }

// ---------- texto ----------
// Um caractere de UTF-8. Byte errado vira U+FFFD, contando igual ao Windows. cru: guarda o byte em U+DC80..DCFF, para nome de arquivo que não é UTF-8.
static wchar_t Le8(const unsigned char *s, size_t n, size_t &i, bool cru, bool *ruim = nullptr)
{
	const unsigned c = s[i++];
	if (c < 0x80) return (wchar_t)c;
	const int more = c >= 0xC2 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : 0;
	const unsigned lo = c == 0xE0 ? 0xA0 : c == 0xF0 ? 0x90 : 0x80, hi = c == 0xED ? 0x9F : c == 0xF4 ? 0x8F : 0xBF;
	unsigned v = c & (0x3F >> more);
	size_t k = i;
	int got = 0;
	for (; got < more && k < n && (s[k] & 0xC0) == 0x80 && (got || (s[k] >= lo && s[k] <= hi)); k++, got++) v = v << 6 | (s[k] & 0x3F);
	if (more && got == more) { i = k; return (wchar_t)v; }
	if (ruim) *ruim = true;
	if (cru) return (wchar_t)(0xDC00 + c);
	i = !got && more && k < n && (s[k] & 0xC0) == 0x80 ? k + 1 : k;
	return 0xFFFD;
}
static void Poe8(std::string &o, unsigned c)
{
	if (c < 0x80) o += (char)c;
	else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); }
	else if (c < 0x10000) { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
	else { o += (char)(0xF0 | c >> 18); o += (char)(0x80 | (c >> 12 & 63)); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
}
// O código comum às vezes escreve emoji em duas partes, como no Windows: aqui elas se juntam.
static std::string Para8(LPCWSTR s, size_t n, bool cru, bool *ruim = nullptr)
{
	std::string o;
	o.reserve(n + n / 8);
	for (size_t i = 0; i < n; i++) {
		unsigned c = (unsigned)s[i];
		if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && (unsigned)s[i + 1] >= 0xDC00 && (unsigned)s[i + 1] < 0xE000) c = 0x10000 + ((c - 0xD800) << 10) + ((unsigned)s[++i] - 0xDC00);
		else if (cru && c >= 0xDC80 && c < 0xDD00) { o += (char)(c - 0xDC00); continue; }
		if ((c >= 0xD800 && c < 0xE000) || c > 0x10FFFF) { c = 0xFFFD; if (ruim) *ruim = true; }
		Poe8(o, c);
	}
	return o;
}
static std::wstring De8(const char *s, size_t n, bool cru, bool *ruim = nullptr)
{
	std::wstring o;
	o.reserve(n);
	for (size_t i = 0; i < n;) o += Le8((const unsigned char *)s, n, i, cru, ruim);
	return o;
}
std::string PxU8(LPCWSTR s, int n) { return s ? Para8(s, n < 0 ? wcslen(s) : n, false) : ""; }
std::wstring PxW(const char *s, int n) { return s ? De8(s, n < 0 ? strlen(s) : n, false) : L""; }
std::string PxCaminho(LPCWSTR f)
{
	if (!f) return "";
	std::string pre;
	if (!wcsncmp(f, L"\\\\?\\", 4)) { f += 4; if (!_wcsnicmp(f, L"UNC\\", 4)) { f += 4; pre = "//"; } }
	std::string o = pre + Para8(f, wcslen(f), true);
	for (char &c : o) if (c == '\\') c = '/';
	return o;
}
std::wstring PxCaminhoW(const std::string &f)
{
	std::wstring o = De8(f.data(), f.size(), true);
	for (wchar_t &c : o) if (c == L'/') c = L'\\';
	return o;
}
std::wstring PxMostra(std::wstring f)
{
	if (!f.compare(0, 4, L"\\\\?\\")) f.erase(0, 4);
	for (wchar_t &c : f) if (c == L'\\') c = L'/';
	return f;
}
// O jeito do Windows de devolver texto: sem lugar, diz o tamanho; com lugar de menos, falha.
template <class C> static int Devolve(const std::basic_string<C> &o, C *out, int cap)
{
	if (cap <= 0) return (int)o.size();
	if (!out || o.size() > (size_t)cap) { erro = 122; return 0; }
	memcpy(out, o.data(), o.size() * sizeof(C));
	return (int)o.size();
}
int MultiByteToWideChar(UINT cp, DWORD fl, LPCSTR s, int n, LPWSTR out, int cap)
{
	if (cp != CP_UTF8 || !s || !n || cap < 0) return Falha(87);
	bool ruim = false;
	const std::wstring o = De8(s, n < 0 ? strlen(s) + 1 : n, false, &ruim);
	return ruim && fl & 8 ? Falha(1113) : Devolve(o, out, cap);
}
int WideCharToMultiByte(UINT cp, DWORD fl, LPCWSTR s, int n, LPSTR out, int cap, LPCSTR, BOOL *)
{
	if (cp != CP_UTF8 || !s || !n || cap < 0) return Falha(87);
	bool ruim = false;
	const std::string o = Para8(s, n < 0 ? wcslen(s) + 1 : n, false, &ruim);
	return ruim && fl & 0x80 ? Falha(1113) : Devolve(o, out, cap);
}
static void Separa(unsigned c, std::wstring &o)
{
	if (c >= 0xAC00 && c <= 0xD7A3) { // coreano: as partes saem de uma conta
		c -= 0xAC00;
		o += (wchar_t)(0x1100 + c / 588); o += (wchar_t)(0x1161 + c % 588 / 28);
		if (c % 28) o += (wchar_t)(0x11A7 + c % 28);
		return;
	}
	const auto *e = std::end(PARTES), *p = std::lower_bound(PARTES, e, c, [](const unsigned short (&a)[3], unsigned v) { return a[0] < v; });
	if (c > 0xFFFF || p == e || (*p)[0] != c) { o += (wchar_t)c; return; }
	Separa((*p)[1], o);
	if ((*p)[2]) o += (wchar_t)(*p)[2];
}
static int Classe(unsigned c)
{
	const auto *e = std::end(ORDEM), *p = std::lower_bound(ORDEM, e, c, [](const unsigned short (&a)[3], unsigned v) { return a[1] < v; });
	return p != e && (*p)[0] <= c ? (*p)[2] : 0;
}
static std::wstring Partes(LPCWSTR s, size_t n)
{
	std::wstring o;
	for (size_t i = 0; i < n; i++) Separa((unsigned)s[i], o);
	for (size_t i = 1; i < o.size(); i++) {
		const int k = Classe(o[i]);
		if (k) for (size_t j = i; j && Classe(o[j - 1]) > k; j--) std::swap(o[j], o[j - 1]);
	}
	return o;
}
int NormalizeString(NORM_FORM f, LPCWSTR s, int n, LPWSTR out, int cap)
{
	if (f != NormalizationD || !s) return Falha(87); // juntar de volta (C) ninguém usa: falha em vez de fingir
	return Devolve(Partes(s, n < 0 ? wcslen(s) + 1 : n), out, cap);
}
// Ordem de lista para gente ler: primeiro a letra sem acento, depois o acento. Maiúscula não conta.
int lstrcmpiW(LPCWSTR a, LPCWSTR b)
{
	if (!a || !b) return (a ? 1 : 0) - (b ? 1 : 0);
	std::vector<std::pair<int, unsigned>> v[2];
	std::wstring sinal[2];
	for (int k = 0; k < 2; k++) {
		const LPCWSTR s = k ? b : a;
		for (wchar_t c : Partes(s, wcslen(s))) {
			if (Classe(c)) { if (!sinal[k].empty()) sinal[k].back() = c; continue; }
			c = towlower(c);
			v[k].push_back({iswdigit(c) ? 1 : iswalpha(c) ? 2 : 0, c});
			sinal[k] += L'\1';
		}
	}
	if (v[0] != v[1]) return v[0] < v[1] ? -1 : 1;
	const int r = sinal[0].compare(sinal[1]);
	return (r > 0) - (r < 0);
}
LPWSTR CharUpperW(LPWSTR s)
{
	if ((ULONG_PTR)s < 0x10000) return (LPWSTR)(ULONG_PTR)towupper((wint_t)(ULONG_PTR)s); // uma letra só, no lugar do endereço
	for (LPWSTR p = s; *p; p++) *p = towupper(*p);
	return s;
}
DWORD CharUpperBuffW(LPWSTR s, DWORD n) { for (DWORD i = 0; i < n; i++) s[i] = towupper(s[i]); return n; }
#ifdef __APPLE__
// Só o que usamos do CoreFoundation, sem o cabeçalho, que briga com os nomes do Windows.
extern "C" {
extern const void *const kCFPreferencesCurrentApplication;
const void *CFStringCreateWithCString(const void *, const char *, unsigned);
unsigned char CFStringGetCString(const void *, char *, long, unsigned);
const void *CFPreferencesCopyAppValue(const void *, const void *);
const void *CFLocaleCopyPreferredLanguages(void);
const void *CFArrayGetValueAtIndex(const void *, long);
long CFArrayGetCount(const void *);
void CFRelease(const void *);
}
#endif
// Sem idioma escolhido no sistema devolve 0, e o app fica no português dele.
int GetUserDefaultLocaleName(LPWSTR b, int n)
{
	std::string l;
#ifdef __APPLE__
	if (const void *a = CFLocaleCopyPreferredLanguages()) { char t[64]; if (CFArrayGetCount(a) && CFStringGetCString(CFArrayGetValueAtIndex(a, 0), t, sizeof t, 0x08000100)) l = t; CFRelease(a); }
#endif
	for (const char *k : {"LC_ALL", "LC_MESSAGES", "LANG"}) if (const char *e = getenv(k); l.empty() && e && *e) l = e;
	l = l.substr(0, l.find_first_of(".@"));
	if (l.empty() || l == "C" || l == "POSIX") return Falha(87);
	if (const char *e = getenv("LANGUAGE"); e && *e && *e != ':') { l = e; l = l.substr(0, l.find_first_of(":.@")); }
	for (char &c : l) if (c == '_') c = '-';
	const std::wstring w = PxW(l.c_str()) + L'\0';
	return Devolve(w, b, n);
}

// ---------- arquivos ----------
static ULONGLONG Tempo(const timespec &t) { return ((ULONGLONG)t.tv_sec + 11644473600ull) * 10000000ull + t.tv_nsec / 100; }
static FILETIME Ft(ULONGLONG v) { return {(DWORD)v, (DWORD)(v >> 32)}; }
template <class T> static bool Ficha(const std::string &f, T *o)
{
	struct stat s;
	if (stat(f.c_str(), &s) && lstat(f.c_str(), &s)) return false; // atalho quebrado ainda é um arquivo
	o->dwFileAttributes = S_ISDIR(s.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : access(f.c_str(), W_OK) && errno != ENOENT ? FILE_ATTRIBUTE_READONLY : FILE_ATTRIBUTE_NORMAL;
#ifdef __APPLE__
	const timespec born = s.st_birthtimespec, use = s.st_atimespec, mod = s.st_mtimespec;
#else
	const timespec use = s.st_atim, mod = s.st_mtim;
	timespec born = mod;
	struct statx x;
	if (!statx(AT_FDCWD, f.c_str(), 0, STATX_BTIME, &x) && x.stx_mask & STATX_BTIME) born = {(time_t)x.stx_btime.tv_sec, (long)x.stx_btime.tv_nsec};
#endif
	o->ftCreationTime = Ft(Tempo(born)); o->ftLastAccessTime = Ft(Tempo(use)); o->ftLastWriteTime = Ft(Tempo(mod));
	const ULONGLONG z = S_ISDIR(s.st_mode) ? 0 : (ULONGLONG)s.st_size;
	o->nFileSizeHigh = (DWORD)(z >> 32); o->nFileSizeLow = (DWORD)z;
	return true;
}
static void IniEsquece(const std::string &f);
DWORD GetFileAttributesW(LPCWSTR f)
{
	WIN32_FILE_ATTRIBUTE_DATA d;
	if (!f || !*f) { erro = ERROR_PATH_NOT_FOUND; return INVALID_FILE_ATTRIBUTES; }
	if (Ficha(PxCaminho(f), &d)) return d.dwFileAttributes;
	FalhaErrno();
	return INVALID_FILE_ATTRIBUTES;
}
BOOL GetFileAttributesExW(LPCWSTR f, GET_FILEEX_INFO_LEVELS, void *out) { return Ficha(PxCaminho(f), (WIN32_FILE_ATTRIBUTE_DATA *)out) ? TRUE : FalhaErrno(); }
BOOL DeleteFileW(LPCWSTR f)
{
	const std::string p = PxCaminho(f);
	struct stat s;
	if (!lstat(p.c_str(), &s) && S_ISDIR(s.st_mode)) return Falha(ERROR_ACCESS_DENIED);
	if (unlink(p.c_str())) return FalhaErrno();
	IniEsquece(p);
	return TRUE;
}
// Muda o nome sem nunca cobrir o que já está lá, de uma vez só quando o disco sabe fazer isso.
static int MudaSemCobrir(const char *a, const char *b)
{
#ifdef __APPLE__
	if (!renamex_np(a, b, RENAME_EXCL)) return 0;
#else
	if (!syscall(SYS_renameat2, AT_FDCWD, a, AT_FDCWD, b, RENAME_NOREPLACE)) return 0;
#endif
	if (errno != EINVAL && errno != ENOSYS && errno != ENOTSUP) return -1;
	struct stat s;
	if (!lstat(b, &s)) { errno = EEXIST; return -1; }
	if (!lstat(a, &s) && S_ISREG(s.st_mode)) {
		if (!link(a, b)) return unlink(a);
		if (errno == EEXIST) return -1;
	}
	return rename(a, b);
}
static bool Escreve(int fd, const void *b, size_t n)
{
	for (const char *p = (const char *)b; n;) {
		const ssize_t k = write(fd, p, n);
		if (k < 0 && errno == EINTR) continue;
		if (k <= 0) { if (!k) errno = EIO; return false; }
		p += k; n -= k;
	}
	return true;
}
// Fecha e troca o provisório pelo definitivo. Se algo falhar, o provisório some e o que havia antes fica como estava.
static bool Fecha(int fd, bool ok, const std::string &tmp, const std::string &to, bool cover)
{
	int e = ok ? 0 : errno;
	if (close(fd) && !e) e = errno;
	if (!e && (cover ? rename(tmp.c_str(), to.c_str()) : MudaSemCobrir(tmp.c_str(), to.c_str()))) e = errno;
	if (e) unlink(tmp.c_str());
	errno = e;
	return !e;
}
// A data do arquivo novo é a de agora: há disco que não guarda a de criação, e o código comum olha para ela.
BOOL CopyFileW(LPCWSTR from, LPCWSTR to, BOOL failIfThere)
{
	const std::string a = PxCaminho(from), b = PxCaminho(to);
	struct stat s, t;
	const int in = open(a.c_str(), O_RDONLY | O_CLOEXEC);
	if (in < 0) return FalhaErrno();
	bool there = !stat(b.c_str(), &t);
	if (fstat(in, &s) || S_ISDIR(s.st_mode) || (there && S_ISDIR(t.st_mode))) { close(in); return Falha(ERROR_ACCESS_DENIED); }
	if (there && (failIfThere || (s.st_dev == t.st_dev && s.st_ino == t.st_ino))) { close(in); return Falha(failIfThere ? 80 : 32); }
	std::string tmp = b + ".XXXXXX";
	const int o = mkstemp(tmp.data());
	if (o < 0) { FalhaErrno(); close(in); return FALSE; }
	fcntl(o, F_SETFD, FD_CLOEXEC);
	fchmod(o, s.st_mode & 0777);
	std::vector<char> q(1 << 18);
	bool ok = true;
	while (ok) {
		const ssize_t n = read(in, q.data(), q.size());
		if (!n) break;
		if (n < 0) { ok = errno == EINTR; continue; }
		ok = Escreve(o, q.data(), n);
	}
	ok = Fecha(o, ok, tmp, b, !failIfThere);
	const DWORD e = DoErrno(errno);
	close(in);
	IniEsquece(b);
	return ok ? TRUE : Falha(e);
}
BOOL MoveFileExW(LPCWSTR from, LPCWSTR to, DWORD flags)
{
	const std::string a = PxCaminho(from), b = PxCaminho(to);
	struct stat s;
	const bool cover = flags & MOVEFILE_REPLACE_EXISTING;
	if (cover && !stat(b.c_str(), &s) && S_ISDIR(s.st_mode)) return Falha(ERROR_ACCESS_DENIED);
	if (cover ? rename(a.c_str(), b.c_str()) : MudaSemCobrir(a.c_str(), b.c_str())) return FalhaErrno();
	IniEsquece(a); IniEsquece(b);
	return TRUE;
}
BOOL CreateDirectoryW(LPCWSTR d, void *)
{
	if (!mkdir(PxCaminho(d).c_str(), 0777)) return TRUE;
	return Falha(errno == ENOENT ? ERROR_PATH_NOT_FOUND : DoErrno(errno));
}
BOOL RemoveDirectoryW(LPCWSTR d) { return rmdir(PxCaminho(d).c_str()) ? FalhaErrno() : TRUE; }
BOOL SetCurrentDirectoryW(LPCWSTR d) { return chdir(PxCaminho(d).c_str()) ? FalhaErrno() : TRUE; }
static int CriaPastas(const std::string &d, mode_t m = 0777)
{
	struct stat s;
	if (!stat(d.c_str(), &s)) return S_ISDIR(s.st_mode) ? EEXIST : ENOTDIR;
	for (size_t i = 1; i <= d.size(); i++)
		if (i == d.size() || d[i] == '/') if (mkdir(d.substr(0, i).c_str(), m) && errno != EEXIST) { const int e = errno; if (stat(d.substr(0, i).c_str(), &s)) return e; }
	return !stat(d.c_str(), &s) && S_ISDIR(s.st_mode) ? 0 : ENOTDIR;
}
int SHCreateDirectoryExW(HWND, LPCWSTR d, void *)
{
	const std::string p = PxCaminho(d);
	return p.empty() || p[0] != '/' ? 161 : (int)DoErrno(CriaPastas(p)); // só caminho completo, como no Windows
}

// O que o app abre e guarda. CloseHandle solta qualquer um deles.
namespace {
struct Alca { unsigned marca = 0x4C584250; virtual ~Alca() { marca = 0; } };
struct Tarefa : Alca { pthread_t t{}; pid_t id = 0; };
struct Processo : Alca { pid_t id = 0; };
struct Trava : Alca { int fd = -1; ~Trava() { if (fd >= 0) close(fd); } };
struct Busca : Alca { std::vector<WIN32_FIND_DATAW> v; size_t at = 0; };
}
#define ESTE_PROCESSO ((HANDLE)(LONG_PTR)-1)
#define ESTA_TAREFA ((HANDLE)(LONG_PTR)-2)
template <class T> static T *De(HANDLE h)
{
	if (!h || h == ESTE_PROCESSO || h == ESTA_TAREFA) return nullptr;
	Alca *a = (Alca *)h;
	return a->marca == 0x4C584250 ? dynamic_cast<T *>(a) : nullptr;
}
static HANDLE Da(Alca *a) { return a; }
BOOL CloseHandle(HANDLE h)
{
	if (h == ESTE_PROCESSO || h == ESTA_TAREFA) return TRUE;
	Alca *a = De<Alca>(h);
	delete a;
	return a ? TRUE : Falha(6);
}
static bool Casa(const wchar_t *p, const wchar_t *s)
{
	const wchar_t *star = nullptr, *back = nullptr;
	while (*s) {
		if (*p == L'*') { star = ++p; back = s; }
		else if (*p == L'?' || (*p && towlower(*p) == towlower(*s))) p++, s++;
		else if (star) p = star, s = ++back;
		else return false;
	}
	while (*p == L'*') p++;
	return !*p;
}
HANDLE FindFirstFileW(LPCWSTR pattern, WIN32_FIND_DATAW *f)
{
	const std::string p = PxCaminho(pattern);
	const size_t b = p.rfind('/');
	const std::string dir = b == std::string::npos ? "." : p.substr(0, b + 1);
	std::wstring pat = PxCaminhoW(b == std::string::npos ? p : p.substr(b + 1));
	if (pat == L"*.*") pat = L"*";
	DIR *d = opendir(dir.c_str());
	if (!d) { erro = ERROR_PATH_NOT_FOUND; return INVALID_HANDLE_VALUE; }
	auto h = std::make_unique<Busca>();
	while (const dirent *e = readdir(d)) {
		const std::wstring n = De8(e->d_name, strlen(e->d_name), true);
		WIN32_FIND_DATAW o{};
		// Nome com \ dentro viraria outro caminho ao ser aberto: fica de fora.
		if (n.size() >= MAX_PATH || n.find(L'\\') != std::wstring::npos || !Casa(pat.c_str(), n.c_str()) || !Ficha(dir + "/" + e->d_name, &o)) continue;
		wcscpy_s(o.cFileName, n.c_str());
		h->v.push_back(o);
	}
	closedir(d);
	if (h->v.empty()) { erro = ERROR_FILE_NOT_FOUND; return INVALID_HANDLE_VALUE; }
	std::sort(h->v.begin(), h->v.end(), [](const WIN32_FIND_DATAW &a, const WIN32_FIND_DATAW &b) { const int c = _wcsicmp(a.cFileName, b.cFileName); return c ? c < 0 : wcscmp(a.cFileName, b.cFileName) < 0; }); // o disco do Windows já entrega em ordem
	*f = h->v[h->at++];
	return Da(h.release());
}
BOOL FindNextFileW(HANDLE h, WIN32_FIND_DATAW *f)
{
	Busca *b = De<Busca>(h);
	if (!b) return Falha(6);
	if (b->at >= b->v.size()) return Falha(18);
	*f = b->v[b->at++];
	return TRUE;
}
BOOL FindClose(HANDLE h) { return De<Busca>(h) ? CloseHandle(h) : Falha(6); }
// Sempre fechado para os programas que o app abre. O "ccs=UTF-8" é o natural daqui; lendo, a marca do começo é pulada.
FILE *_wfopen(LPCWSTR f, LPCWSTR mode)
{
	const std::string p = PxCaminho(f), m = PxU8(mode), t = m.substr(0, m.find(','));
	const bool plus = t.find('+') != std::string::npos;
	const char k = t.empty() ? 0 : t[0];
	if (k != 'r' && k != 'w' && k != 'a') { errno = EINVAL; Falha(87); return nullptr; }
	if (k != 'r') IniEsquece(p);
	const int fd = open(p.c_str(), (plus ? O_RDWR : k == 'r' ? O_RDONLY : O_WRONLY) | (k == 'w' ? O_CREAT | O_TRUNC : k == 'a' ? O_CREAT | O_APPEND : 0) | O_CLOEXEC, 0666);
	struct stat s;
	if (fd < 0) { const int e = errno; FalhaErrno(); errno = e; return nullptr; }
	if (!fstat(fd, &s) && S_ISDIR(s.st_mode)) { close(fd); errno = EACCES; Falha(ERROR_ACCESS_DENIED); return nullptr; }
	if (k == 'r' && m.find("ccs=") != std::string::npos) { char b[3]; if (pread(fd, b, 3, 0) == 3 && !memcmp(b, "\xEF\xBB\xBF", 3)) lseek(fd, 3, SEEK_SET); }
	FILE *o = fdopen(fd, plus ? k == 'r' ? "r+" : k == 'w' ? "w+" : "a+" : k == 'r' ? "r" : k == 'w' ? "w" : "a");
	if (!o) close(fd);
	return o;
}
DWORD GetEnvironmentVariableW(LPCWSTR k, LPWSTR b, DWORD n)
{
	const char *e = getenv(PxU8(k).c_str());
	if (!e || !*e) return Falha(203);
	const std::wstring w = De8(e, strlen(e), true);
	if (!b || w.size() >= n) return (DWORD)w.size() + 1;
	wcscpy(b, w.c_str());
	erro = 0;
	return (DWORD)w.size();
}
const wchar_t *_wgetenv(LPCWSTR k)
{
	static std::mutex mx;
	static std::map<std::wstring, std::list<std::wstring>> all;
	const char *e = getenv(PxU8(k).c_str());
	if (!e || !*e) return nullptr;
	const std::wstring w = De8(e, strlen(e), true);
	std::lock_guard<std::mutex> g(mx);
	auto &l = all[k];
	if (l.empty() || l.back() != w) l.push_back(w); // a cópia antiga fica: alguém pode estar com o endereço dela
	return l.back().c_str();
}

// ---------- INI ----------
// O arquivo fica lido na memória e só é lido de novo se mudou no disco. Gravar o mesmo valor não toca no disco.
namespace {
struct Linha { std::wstring raw, nome; size_t val = 0; char tipo = 0; }; // tipo: [ seção, = chave, ; comentário, 0 vazia ou solta
struct Ini { std::vector<Linha> v; struct stat s{}; bool ha = false; };
}
static std::mutex iniMx;
static std::map<std::string, Ini> inis;
static std::string iniSuja; // gravado e ainda não garantido no disco
static bool iniVigia;
static std::wstring Apara(const std::wstring &s)
{
	size_t a = 0, b = s.size();
	while (a < b && (s[a] == L' ' || s[a] == L'\t')) a++;
	while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t')) b--;
	return s.substr(a, b - a);
}
static Linha LinhaDe(std::wstring r)
{
	Linha l;
	const std::wstring t = Apara(r);
	if (t[0] == L'[') { l.tipo = '['; l.nome = Apara(t.substr(1, t.find(L']') == std::wstring::npos ? t.npos : t.find(L']') - 1)); }
	else if (t[0] == L';') l.tipo = ';';
	else if (const size_t q = r.find(L'='); q != std::wstring::npos) { l.tipo = '='; l.nome = Apara(r.substr(0, q)); l.val = q + 1; }
	l.raw = std::move(r);
	return l;
}
static bool Le(const std::string &f, std::string &b)
{
	const int fd = open(f.c_str(), O_RDONLY | O_CLOEXEC);
	if (fd < 0) return false;
	char q[65536];
	ssize_t n;
	while ((n = read(fd, q, sizeof q)) > 0 || (n < 0 && errno == EINTR)) if (n > 0) b.append(q, n);
	const int e = errno;
	close(fd);
	errno = e;
	return !n;
}
static void IniEsquece(const std::string &f) { std::lock_guard<std::mutex> g(iniMx); inis.erase(f); }
static Ini *IniAbre(const std::string &f) // com iniMx
{
	struct stat s;
	if (stat(f.c_str(), &s)) { inis.erase(f); return nullptr; }
	Ini &i = inis[f];
#ifdef __APPLE__
#define st_mtim st_mtimespec
#define st_ctim st_ctimespec
#endif
	auto same = [](const timespec &a, const timespec &b) { return a.tv_sec == b.tv_sec && a.tv_nsec == b.tv_nsec; };
	if (i.ha && i.s.st_ino == s.st_ino && i.s.st_dev == s.st_dev && i.s.st_size == s.st_size && same(i.s.st_mtim, s.st_mtim) && same(i.s.st_ctim, s.st_ctim)) return &i;
	std::string b;
	if (!Le(f, b)) { FalhaErrno(); inis.erase(f); return nullptr; }
	const auto *u = (const unsigned char *)b.data();
	std::wstring t;
	if (!b.compare(0, 4, std::string("\xFF\xFE\0\0", 4))) { t.resize(b.size() / 4 - 1); memcpy(t.data(), u + 4, t.size() * 4); }
	else if (!b.compare(0, 2, "\xFF\xFE")) {
		for (size_t k = 2; k + 1 < b.size(); k += 2) t += (wchar_t)(u[k] | u[k + 1] << 8);
		t = PxW(PxU8(t.c_str(), (int)t.size()).c_str()); // junta os emojis de duas partes
	} else t = De8(b.data(), b.size(), false);
	if (!t.empty() && t[0] == 0xFEFF) t.erase(0, 1);
	i.v.clear();
	for (size_t a = 0, e; a < t.size(); a = e + 1) {
		if ((e = t.find(L'\n', a)) == std::wstring::npos) e = t.size();
		std::wstring l = t.substr(a, e - a);
		while (!l.empty() && l.back() == L'\r') l.pop_back();
		i.v.push_back(LinhaDe(l));
	}
	i.s = s;
	i.ha = true;
	return &i;
}
static size_t IniSecao(const Ini &i, const std::wstring &sec) { for (size_t k = 0; k < i.v.size(); k++) if (i.v[k].tipo == '[' && !_wcsicmp(i.v[k].nome.c_str(), sec.c_str())) return k; return i.v.size(); }
static bool IniValor(LPCWSTR sec, LPCWSTR key, const std::string &f, std::wstring &o)
{
	std::lock_guard<std::mutex> g(iniMx);
	const Ini *i = IniAbre(f);
	if (!i) return false;
	const std::wstring k = Apara(key);
	for (size_t n = IniSecao(*i, Apara(sec)) + 1; n < i->v.size() && i->v[n].tipo != '['; n++) {
		const Linha &l = i->v[n];
		if (l.tipo != '=' || _wcsicmp(l.nome.c_str(), k.c_str())) continue;
		o = Apara(l.raw.substr(l.val));
		if (o.size() > 1 && (o[0] == L'"' || o[0] == L'\'') && o.back() == o[0]) o = o.substr(1, o.size() - 2);
		return true;
	}
	return false;
}
UINT GetPrivateProfileIntW(LPCWSTR sec, LPCWSTR key, INT def, LPCWSTR f)
{
	std::wstring v;
	if (!sec || !key || !IniValor(sec, key, PxCaminho(f), v) || v.empty()) return (UINT)def;
	const wchar_t *p = v.c_str();
	const bool neg = *p == L'-';
	if (*p == L'-' || *p == L'+') p++;
	unsigned r = 0;
	if (*p == L'0' && (p[1] == L'x' || p[1] == L'X')) for (p += 2; iswxdigit(*p) && *p < 128; p++) r = r * 16 + (*p <= L'9' ? *p - L'0' : (*p | 32) - L'a' + 10);
	else for (; *p >= L'0' && *p <= L'9'; p++) r = r * 10 + (*p - L'0');
	return neg ? 0u - r : r;
}
DWORD GetPrivateProfileStringW(LPCWSTR sec, LPCWSTR key, LPCWSTR def, LPWSTR b, DWORD n, LPCWSTR f)
{
	if (!b || !n) return 0;
	std::wstring o = def ? def : L"";
	while (!o.empty() && o.back() == L' ') o.pop_back();
	const std::string p = PxCaminho(f);
	if (sec && key) IniValor(sec, key, p, o);
	else {
		std::lock_guard<std::mutex> g(iniMx);
		const Ini *i = IniAbre(p);
		size_t k = !i ? 0 : sec ? IniSecao(*i, Apara(sec)) : 0;
		if (i && (!sec || k < i->v.size())) {
			std::wstring l;
			for (k += sec ? 1 : 0; k < i->v.size() && !(sec && i->v[k].tipo == '['); k++) if (i->v[k].tipo == (sec ? '=' : '[')) l += i->v[k].nome + L'\0';
			if (l.size() + 1 > n) { l.resize(n > 1 ? n - 2 : 0); wmemcpy(b, l.data(), l.size()); b[l.size()] = 0; if (n > 1) b[n - 1] = 0; return (DWORD)l.size(); }
			wmemcpy(b, l.data(), l.size());
			b[l.size()] = 0;
			return (DWORD)l.size();
		}
	}
	const size_t z = std::min(o.size(), (size_t)n - 1);
	wmemcpy(b, o.data(), z);
	b[z] = 0;
	return (DWORD)z;
}
// Garante no disco meio segundo depois da última gravação: salvar os ajustes são centenas de gravações seguidas.
static void IniGarante()
{
	std::string f;
	{ std::lock_guard<std::mutex> g(iniMx); f.swap(iniSuja); }
	if (f.empty()) return;
	const int fd = open(f.c_str(), O_RDONLY | O_CLOEXEC);
	if (fd >= 0) { fsync(fd); close(fd); }
}
static bool IniGrava(const std::string &f, Ini &i) // com iniMx
{
	std::string o;
	for (auto &l : i.v) { o += PxU8(l.raw.c_str(), (int)l.raw.size()); o += '\n'; }
	char real[PATH_MAX];
	const std::string to = realpath(f.c_str(), real) ? real : f; // atalho para outro lugar continua sendo atalho
	std::string tmp = to + ".XXXXXX";
	const int fd = mkstemp(tmp.data()); // nasce 0600: a configuração é só da pessoa
	if (fd < 0) return FalhaErrno();
	fcntl(fd, F_SETFD, FD_CLOEXEC);
	if (!Fecha(fd, Escreve(fd, o.data(), o.size()), tmp, to, true)) return FalhaErrno();
	i.ha = !stat(f.c_str(), &i.s);
	if (!iniSuja.empty() && iniSuja != to) { const int q = open(iniSuja.c_str(), O_RDONLY | O_CLOEXEC); if (q >= 0) { fsync(q); close(q); } }
	iniSuja = to;
	if (!iniVigia) { iniVigia = true; std::thread([] { Sleep(500); { std::lock_guard<std::mutex> g(iniMx); iniVigia = false; } IniGarante(); }).detach(); }
	return true;
}
BOOL WritePrivateProfileStringW(LPCWSTR sec, LPCWSTR key, LPCWSTR v, LPCWSTR f)
{
	const std::string p = PxCaminho(f);
	std::lock_guard<std::mutex> g(iniMx);
	if (!sec) { inis.erase(p); return key || v ? Falha(87) : TRUE; } // tudo nulo: esquecer o que está na memória
	Ini *i = IniAbre(p);
	if (!i) {
		struct stat s;
		if (!stat(p.c_str(), &s)) return FALSE; // existe e não abriu: não se escreve por cima
		if (!key || !v) return TRUE;
		i = &inis[p];
	}
	const std::wstring S = Apara(sec), K = key ? Apara(key) : L"";
	std::vector<Linha> old = i->v;
	auto save = [&] {
		if (IniGrava(p, *i)) return TRUE;
		const DWORD e = erro;
		inis.erase(p);
		return Falha(e);
	};
	size_t at = IniSecao(*i, S), end = at + 1, last = at;
	if (at == i->v.size()) {
		if (!key || !v) return TRUE;
		i->v.push_back(LinhaDe(L"[" + S + L"]"));
		i->v.push_back(LinhaDe(K + L"=" + v));
		return save();
	}
	for (; end < i->v.size() && i->v[end].tipo != '['; end++) if (!Apara(i->v[end].raw).empty() && (i->v[end].tipo != ';' || !key)) last = end;
	if (!key) { i->v.erase(i->v.begin() + at, i->v.begin() + last + 1); return save(); }
	for (size_t n = at + 1; n < end; n++) {
		Linha &l = i->v[n];
		if (l.tipo != '=' || _wcsicmp(l.nome.c_str(), K.c_str())) continue;
		if (!v) { i->v.erase(i->v.begin() + n); return save(); }
		if (!l.raw.compare(l.val, l.raw.npos, v)) return TRUE;
		l.raw.replace(l.val, l.raw.npos, v);
		return save();
	}
	if (!v) return TRUE;
	i->v.insert(i->v.begin() + (end == i->v.size() ? end : last + 1), LinhaDe(K + L"=" + v));
	return save();
}

// ---------- tempo ----------
static ULONGLONG Relogio() // em décimos de microssegundo
{
	timespec t;
#ifdef __APPLE__
	clock_gettime(CLOCK_MONOTONIC, &t); // no Mac este já anda com o computador dormindo
#else
	if (clock_gettime(CLOCK_BOOTTIME, &t)) clock_gettime(CLOCK_MONOTONIC, &t);
#endif
	return (ULONGLONG)t.tv_sec * 10000000 + t.tv_nsec / 100;
}
ULONGLONG GetTickCount64() { return Relogio() / 10000; }
DWORD GetTickCount() { return (DWORD)GetTickCount64(); }
BOOL QueryPerformanceCounter(LARGE_INTEGER *v) { v->QuadPart = (LONGLONG)Relogio(); return TRUE; }
BOOL QueryPerformanceFrequency(LARGE_INTEGER *v) { v->QuadPart = 10000000; return TRUE; }
void GetLocalTime(SYSTEMTIME *t)
{
	timespec n;
	clock_gettime(CLOCK_REALTIME, &n);
	tm l{};
	localtime_r(&n.tv_sec, &l);
	*t = {(WORD)(l.tm_year + 1900), (WORD)(l.tm_mon + 1), (WORD)l.tm_wday, (WORD)l.tm_mday, (WORD)l.tm_hour, (WORD)l.tm_min, (WORD)l.tm_sec, (WORD)(n.tv_nsec / 1000000)};
}
void GetSystemTimeAsFileTime(FILETIME *t) { timespec n; clock_gettime(CLOCK_REALTIME, &n); *t = Ft(Tempo(n)); }
void Sleep(DWORD ms)
{
	if (!ms) { sched_yield(); return; }
	if (ms == INFINITE) for (;;) pause();
	timespec t{(time_t)(ms / 1000), (long)(ms % 1000) * 1000000};
	while (nanosleep(&t, &t) && errno == EINTR) {}
}

// ---------- memória ----------
BOOL GlobalMemoryStatusEx(MEMORYSTATUSEX *m)
{
	ULONGLONG all = 0, freeb = 0, swAll = 0, swFree = 0;
#ifdef __APPLE__
	size_t n = sizeof all;
	if (sysctlbyname("hw.memsize", &all, &n, nullptr, 0)) return FalhaErrno();
	vm_statistics64_data_t v;
	mach_msg_type_number_t c = HOST_VM_INFO64_COUNT;
	const mach_port_t me = mach_host_self();
	const bool ok = !host_statistics64(me, HOST_VM_INFO64, (host_info64_t)&v, &c);
	mach_port_deallocate(mach_task_self(), me);
	if (!ok) return Falha(31);
	freeb = ((ULONGLONG)v.free_count + v.inactive_count) * vm_page_size;
	xsw_usage sw;
	n = sizeof sw;
	if (!sysctlbyname("vm.swapusage", &sw, &n, nullptr, 0)) { swAll = sw.xsu_total; swFree = sw.xsu_avail; }
#else
	std::string b;
	if (!Le("/proc/meminfo", b)) return FalhaErrno();
	auto kb = [&](const char *k) { const size_t p = b.find(k); return p == std::string::npos ? 0ull : strtoull(b.c_str() + p + strlen(k), nullptr, 10) * 1024; };
	all = kb("MemTotal:"); freeb = kb("MemAvailable:"); swAll = kb("SwapTotal:"); swFree = kb("SwapFree:");
	if (!all) return Falha(31);
#endif
	m->dwMemoryLoad = (DWORD)((all - freeb) * 100 / all);
	m->ullTotalPhys = all; m->ullAvailPhys = freeb;
	m->ullTotalPageFile = all + swAll; m->ullAvailPageFile = freeb + swFree;
	m->ullTotalVirtual = m->ullAvailVirtual = 0x7FFFFFFE0000ull; m->ullAvailExtendedVirtual = 0;
	return TRUE;
}
// O tamanho fica logo antes dos dados; o endereço entregue já é o dos dados.
namespace { struct alignas(16) Bloco { SIZE_T n; unsigned marca; }; }
static Bloco *BlocoDe(HGLOBAL h) { Bloco *b = h ? (Bloco *)h - 1 : nullptr; return b && b->marca == 0x424C4F43 ? b : nullptr; }
HGLOBAL GlobalAlloc(UINT fl, SIZE_T n)
{
	if (n > SIZE_MAX - sizeof(Bloco)) { erro = 8; return nullptr; }
	Bloco *b = (Bloco *)(fl & 0x40 ? calloc(1, n + sizeof(Bloco)) : malloc(n + sizeof(Bloco)));
	if (!b) { erro = 8; return nullptr; }
	b->n = n; b->marca = 0x424C4F43;
	return b + 1;
}
void *GlobalLock(HGLOBAL h) { if (BlocoDe(h)) return h; erro = 6; return nullptr; }
BOOL GlobalUnlock(HGLOBAL h) { return BlocoDe(h) ? Falha(0) : Falha(6); } // 0 com erro 0: solto
SIZE_T GlobalSize(HGLOBAL h) { const Bloco *b = BlocoDe(h); if (!b) erro = 6; return b ? b->n : 0; }
HGLOBAL GlobalFree(HGLOBAL h) { Bloco *b = BlocoDe(h); if (!b) { if (h) erro = 6; return h; } b->marca = 0; free(b); return nullptr; }
HLOCAL LocalFree(HLOCAL h) { return GlobalFree(h); }

// ---------- processos e tarefas ----------
HANDLE GetCurrentProcess() { return ESTE_PROCESSO; }
HANDLE GetCurrentThread() { return ESTA_TAREFA; }
DWORD GetCurrentProcessId() { return (DWORD)getpid(); }
DWORD GetCurrentThreadId()
{
#ifdef __APPLE__
	uint64_t t = 0;
	pthread_threadid_np(nullptr, &t);
	return (DWORD)t;
#else
	static thread_local const DWORD t = (DWORD)syscall(SYS_gettid);
	return t;
#endif
}
HANDLE OpenProcess(DWORD, BOOL, DWORD pid)
{
	if (!pid || (int)pid < 0 || (kill((pid_t)pid, 0) && errno != EPERM)) { erro = 87; return nullptr; }
	auto *p = new Processo;
	p->id = (pid_t)pid;
	return Da(p);
}
BOOL TerminateProcess(HANDLE p, UINT code)
{
	const Processo *o = De<Processo>(p);
	if (p != ESTE_PROCESSO && !(o && o->id == getpid())) return Falha(ERROR_ACCESS_DENIED);
	IniGarante();
	_exit((int)code);
}
// "" se não deu.
static std::string Programa(pid_t id)
{
	char b[4096];
#ifdef __APPLE__
	const int n = proc_pidpath(id, b, sizeof b);
#else
	const ssize_t n = readlink(("/proc/" + std::to_string(id) + "/exe").c_str(), b, sizeof b);
#endif
	std::string s(b, n > 0 ? n : 0);
	if (const std::string d = " (deleted)"; s.size() > d.size() && !s.compare(s.size() - d.size(), d.size(), d)) s.resize(s.size() - d.size()); // trocado por uma versão nova enquanto roda
	return s;
}
BOOL QueryFullProcessImageNameW(HANDLE p, DWORD, LPWSTR b, DWORD *n)
{
	const Processo *o = De<Processo>(p);
	if (!o && p != ESTE_PROCESSO) return Falha(6);
	const std::string s = Programa(o ? o->id : getpid());
	if (s.empty()) return FalhaErrno();
	const std::wstring w = PxCaminhoW(s);
	if (w.size() >= *n) return Falha(122);
	wcscpy(b, w.c_str());
	*n = (DWORD)w.size();
	return TRUE;
}
namespace { struct Partida { LPTHREAD_START_ROUTINE f; void *arg; Tarefa *h; DWORD *id; std::mutex mx; std::condition_variable cv; bool ok = false; }; }
static void *Comeca(void *v)
{
	Partida *p = (Partida *)v;
	const LPTHREAD_START_ROUTINE f = p->f;
	void *arg = p->arg;
	{
		std::lock_guard<std::mutex> g(p->mx); // o aviso sai com a trava na mão: depois dela, p pode não existir mais
		p->h->t = pthread_self();
		p->h->id = (pid_t)GetCurrentThreadId();
		if (p->id) *p->id = GetCurrentThreadId();
		p->ok = true;
		p->cv.notify_one();
	}
	return (void *)(ULONG_PTR)f(arg);
}
HANDLE CreateThread(void *, SIZE_T stack, LPTHREAD_START_ROUTINE f, void *arg, DWORD, DWORD *id)
{
	auto h = std::make_unique<Tarefa>();
	Partida p{f, arg, h.get(), id};
	pthread_attr_t a;
	pthread_attr_init(&a);
	pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
	if (stack) pthread_attr_setstacksize(&a, std::max<size_t>((stack + 65535) & ~(size_t)65535, 1 << 18));
	pthread_t t;
	const int e = pthread_create(&t, &a, Comeca, &p);
	pthread_attr_destroy(&a);
	if (e) { erro = DoErrno(e); return nullptr; }
	std::unique_lock<std::mutex> g(p.mx);
	p.cv.wait(g, [&] { return p.ok; });
	return Da(h.release());
}
BOOL DuplicateHandle(HANDLE, HANDLE h, HANDLE, HANDLE *out, DWORD, BOOL, DWORD)
{
	*out = nullptr;
	if (h == ESTA_TAREFA) {
		auto *t = new Tarefa;
		t->t = pthread_self();
		t->id = (pid_t)GetCurrentThreadId();
		*out = Da(t);
	} else if (const Tarefa *t = De<Tarefa>(h)) *out = Da(new Tarefa(*t));
	else if (const Processo *p = De<Processo>(h)) *out = Da(new Processo(*p));
	else if (h == ESTE_PROCESSO) { auto *p = new Processo; p->id = getpid(); *out = Da(p); }
	return *out ? TRUE : Falha(6);
}
// A trava é de um arquivo do sistema, que se solta sozinho se o app cair.
HANDLE CreateMutexW(void *, BOOL, LPCWSTR name)
{
	auto h = std::make_unique<Trava>();
	erro = 0;
	if (!name) return Da(h.release());
	std::string n = PxU8(name), d;
	for (char &c : n) if (!isalnum((unsigned char)c) && c != '-' && c != '_') c = '_';
	for (const char *k : {"XDG_RUNTIME_DIR", "TMPDIR"}) if (const char *e = getenv(k); d.empty() && e && *e == '/' && !access(e, W_OK)) d = e;
	if (d.empty()) d = "/tmp";
	h->fd = open((d + "/" + n + "-" + std::to_string(getuid()) + ".trava").c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
	if (h->fd < 0) { FalhaErrno(); return nullptr; }
	if (flock(h->fd, LOCK_EX | LOCK_NB)) {
		if (errno != EWOULDBLOCK) { FalhaErrno(); return nullptr; }
		erro = ERROR_ALREADY_EXISTS;
	}
	return Da(h.release());
}

// Um sinal pede à tarefa que anote onde está. SIGURG: quem não o espera ignora, então um atrasado não derruba nada.
static std::atomic<int> pilEst{0}; // 0 livre, 1 pedida, 2 anotando, 3 pronta
static void *pilA[128];
static int pilN;
static void *pilPc;
static sem_t *pilSem;
static void PilhaAqui(int, siginfo_t *, void *ctx)
{
	const int e = errno;
	int want = 1;
	if (pilEst.compare_exchange_strong(want, 2)) {
		const ucontext_t *u = (const ucontext_t *)ctx;
#if defined(__APPLE__) && defined(__aarch64__)
		pilPc = (void *)arm_thread_state64_get_pc(u->uc_mcontext->__ss);
#elif defined(__APPLE__)
		pilPc = (void *)u->uc_mcontext->__ss.__rip;
#elif defined(__x86_64__)
		pilPc = (void *)u->uc_mcontext.gregs[REG_RIP];
#elif defined(__aarch64__)
		pilPc = (void *)u->uc_mcontext.pc;
#else
		pilPc = nullptr;
#endif
		pilN = backtrace(pilA, 128);
		pilEst = 3;
		sem_post(pilSem);
	}
	errno = e;
}
int PxPilha(HANDLE thread, DWORD64 *out, int most)
{
	static std::mutex mx;
	const Tarefa *t = De<Tarefa>(thread);
	if (!t || most <= 0) return 0;
	std::lock_guard<std::mutex> g(mx);
	if (!pilSem) {
		void *b[4];
		backtrace(b, 4); // a primeira vez carrega uma biblioteca, e isso não pode acontecer dentro do sinal
#ifdef __APPLE__
		const std::string n = "/belero" + std::to_string(getpid());
		sem_t *s = sem_open(n.c_str(), O_CREAT | O_EXCL, 0600, 0);
		if (s == SEM_FAILED) return 0;
		sem_unlink(n.c_str());
#else
		static sem_t one;
		sem_t *s = &one;
		sem_init(s, 0, 0);
#endif
		struct sigaction a{};
		a.sa_sigaction = PilhaAqui;
		a.sa_flags = SA_SIGINFO | SA_RESTART;
		sigemptyset(&a.sa_mask);
		pilSem = s;
		if (sigaction(SIGURG, &a, nullptr)) { pilSem = nullptr; return 0; }
	}
	int st = pilEst;
	if (st == 1 || st == 2) return 0; // a última nem terminou
	while (!sem_trywait(pilSem)) {}
	pilEst = 1;
#ifdef __APPLE__
	const bool sent = !pthread_kill(t->t, SIGURG);
#else
	const bool sent = !syscall(SYS_tgkill, getpid(), t->id, SIGURG);
#endif
	for (int i = 0; sent && i < 100 && pilEst != 3; i++) Sleep(5);
	int want = 1;
	if (pilEst.compare_exchange_strong(want, 0) || pilEst != 3) return 0;
	// Os primeiros são os do próprio sinal: a conta começa onde a tarefa foi interrompida.
	int a = 0, n = 0;
	for (int i = 0; i < pilN; i++) if (pilA[i] == pilPc) { a = i; break; }
	if (!a && pilPc) { out[n++] = (DWORD64)pilPc; a = std::min(2, pilN); }
	for (; a < pilN && n < most; a++) out[n++] = (DWORD64)pilA[a];
	pilEst = 0;
	return n;
}

// ---------- o próprio programa ----------
static HMODULE Eu() { static const HMODULE m = [] { Dl_info i{}; dladdr((void *)&Eu, &i); return (HMODULE)i.dli_fbase; }(); return m; }
HMODULE GetModuleHandleW(LPCWSTR n) { if (!n) return Eu(); erro = 126; return nullptr; }
BOOL GetModuleHandleExA(DWORD fl, LPCSTR n, HMODULE *m)
{
	Dl_info i{};
	*m = nullptr;
	if (!n) *m = Eu();
	else if (fl & GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS && dladdr(n, &i)) *m = (HMODULE)i.dli_fbase;
	return *m ? TRUE : Falha(126);
}
BOOL GetModuleHandleExW(DWORD fl, LPCWSTR n, HMODULE *m) { return GetModuleHandleExA(fl & GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, n && !(fl & GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS) ? "" : (LPCSTR)n, m); }
static std::string ArquivoDe(HMODULE m)
{
	if (!m || m == Eu()) return Programa(getpid());
	Dl_info i{};
	return dladdr((void *)m, &i) && i.dli_fname ? i.dli_fname : "";
}
template <class C> static DWORD NomeDe(const std::basic_string<C> &s, C *b, DWORD n)
{
	if (s.empty() || !n) return Falha(126);
	const size_t z = std::min(s.size(), (size_t)n - 1);
	std::copy_n(s.data(), z, b);
	b[z] = 0;
	erro = z < s.size() ? 122 : 0;
	return z < s.size() ? n : (DWORD)z;
}
DWORD GetModuleFileNameA(HMODULE m, LPSTR b, DWORD n) { std::string s = ArquivoDe(m); for (char &c : s) if (c == '/') c = '\\'; return NomeDe(s, b, n); }
DWORD GetModuleFileNameW(HMODULE m, LPWSTR b, DWORD n) { return NomeDe(PxCaminhoW(ArquivoDe(m)), b, n); }
FARPROC GetProcAddress(HMODULE m, LPCSTR n)
{
	if (!m || (ULONG_PTR)n < 0x10000) { erro = 127; return nullptr; } // por número só existe no Windows
	void *d = dlopen(m == Eu() ? nullptr : ArquivoDe(m).c_str(), RTLD_LAZY | RTLD_NOLOAD);
	void *f = d ? dlsym(d, n) : nullptr;
	if (d) dlclose(d); // continua carregada: só devolve a conta que o dlopen somou
	if (!f) erro = 127;
	return (FARPROC)f;
}
HRSRC FindResourceW(HMODULE, LPCWSTR id, LPCWSTR type)
{
	size_t n = 0;
	if ((ULONG_PTR)id < 0x10000 && type == RT_RCDATA && PxRecurso((int)(ULONG_PTR)id, n)) return (HRSRC)id;
	erro = 1814;
	return nullptr;
}
HGLOBAL LoadResource(HMODULE, HRSRC r) { return (HGLOBAL)r; }
void *LockResource(HGLOBAL r) { size_t n = 0; return r ? (void *)PxRecurso((int)(ULONG_PTR)r, n) : nullptr; }
DWORD SizeofResource(HMODULE, HRSRC r) { size_t n = 0; return r && PxRecurso((int)(ULONG_PTR)r, n) ? (DWORD)n : 0; }

// ---------- abrir coisas fora do app ----------
// Começa um programa sem passar pelo shell e sem emprestar a ele nada que o app tem aberto. 0 ou o errno.
static int Roda(const std::vector<std::string> &v, const std::string &dir = "")
{
	std::vector<char *> a;
	for (auto &s : v) a.push_back((char *)s.c_str());
	a.push_back(nullptr);
	posix_spawn_file_actions_t f;
	posix_spawnattr_t t;
	posix_spawn_file_actions_init(&f);
	posix_spawnattr_init(&t);
	posix_spawn_file_actions_addopen(&f, 0, "/dev/null", O_RDONLY, 0);
	for (int i : {1, 2}) posix_spawn_file_actions_addopen(&f, i, "/dev/null", O_WRONLY, 0);
	if (!dir.empty()) posix_spawn_file_actions_addchdir_np(&f, dir.c_str());
	sigset_t none, def;
	sigemptyset(&none);
	sigemptyset(&def);
	for (int s : {SIGPIPE, SIGURG}) sigaddset(&def, s);
	posix_spawnattr_setsigmask(&t, &none);
	posix_spawnattr_setsigdefault(&t, &def);
	short fl = POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF | POSIX_SPAWN_SETSID;
#ifdef __APPLE__
	fl |= POSIX_SPAWN_CLOEXEC_DEFAULT;
#elif defined(__GLIBC__) && __GLIBC_PREREQ(2, 34)
	posix_spawn_file_actions_addclosefrom_np(&f, 3);
#endif
	posix_spawnattr_setflags(&t, fl);
	pid_t pid;
	const int e = posix_spawnp(&pid, a[0], &f, &t, a.data(), environ);
	posix_spawn_file_actions_destroy(&f);
	posix_spawnattr_destroy(&t);
	if (!e) std::thread([pid] { while (waitpid(pid, nullptr, 0) < 0 && errno == EINTR) {} }).detach();
	return e;
}
static int AbreFora(const std::string &what)
{
#ifdef __APPLE__
	return Roda({"open", what});
#else
	const int e = Roda({"xdg-open", what});
	return e == ENOENT ? Roda({"gio", "open", what}) : e;
#endif
}
static bool EhPrograma(const std::string &f)
{
	if (access(f.c_str(), X_OK)) return false;
	const int fd = open(f.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK);
	unsigned char b[4] = {};
	if (fd >= 0) { if (read(fd, b, 4) < 2) b[0] = 0; close(fd); }
	static const unsigned char K[][4] = {{0x7F, 'E', 'L', 'F'}, {0xCF, 0xFA, 0xED, 0xFE}, {0xCA, 0xFE, 0xBA, 0xBE}};
	for (auto &k : K) if (!memcmp(b, k, 4)) return true;
	return b[0] == '#' && b[1] == '!'; // num disco do Windows tudo parece programa: o começo do arquivo é que diz
}
HINSTANCE ShellExecuteW(HWND, LPCWSTR verb, LPCWSTR f, LPCWSTR args, LPCWSTR dir, int)
{
	auto say = [](int e) { erro = DoErrno(e); return (HINSTANCE)(ULONG_PTR)(!e ? 42 : e == ENOENT ? 31 : e == EACCES ? 5 : 2); };
	if (!f || !*f || (verb && _wcsicmp(verb, L"open"))) return say(EINVAL);
	const std::string s = PxU8(f), p = PxCaminho(f);
	size_t c = 0;
	while (c < s.size() && (isalnum((unsigned char)s[c]) || (c && strchr("+-.", s[c])))) c++;
	if (c > 1 && c < s.size() && s[c] == ':' && isalpha((unsigned char)s[0])) return say(AbreFora(s)); // endereço; uma letra só é disco do Windows
	std::vector<std::string> v{p};
	std::string cur;
	bool q = false, has = false;
	for (char k : PxU8(args) + " ") {
		if (k == '"') { q = !q; has = true; }
		else if (k == ' ' && !q) { if (has) v.push_back(cur); cur.clear(); has = false; }
		else { cur += k; has = true; }
	}
	char real[PATH_MAX];
	if (!realpath(p.c_str(), real)) {
		if (p.find('/') != std::string::npos || p[0] == '-') return say(ENOTDIR);
		const int e = Roda(v, PxCaminho(dir)); // só o nome: procura entre os programas instalados
		return say(e == ENOENT ? ENOTDIR : e);
	}
	v[0] = real;
	struct stat t;
	if (stat(real, &t)) return say(errno);
	if (S_ISREG(t.st_mode)) {
#ifndef __APPLE__
		if (v[0].size() > 8 && !v[0].compare(v[0].size() - 8, 8, ".desktop")) return say(Roda({"gio", "launch", v[0]}));
#endif
		if (EhPrograma(v[0])) return say(Roda(v, dir && *dir ? PxCaminho(dir) : v[0].substr(0, v[0].rfind('/'))));
	}
	return say(AbreFora(v[0]));
}

#ifndef __APPLE__
// Só o que usamos da libdbus, aberta na hora. Cada pedido abre e fecha a própria conexão, sempre fora da linha da interface.
namespace {
struct Dbus {
	void *(*bus)(int, void *); void (*leave)(void *, unsigned); void (*close)(void *); void (*unref)(void *);
	void *(*call)(const char *, const char *, const char *, const char *); unsigned (*args)(void *, int, ...); void *(*send)(void *, void *, int, void *); void (*drop)(void *);
	unsigned (*first)(void *, void *); int (*type)(void *); void (*enter)(void *, void *); void (*get)(void *, void *); void (*errInit)(void *); void (*errFree)(void *);
	bool ok = false;
	Dbus()
	{
		void *d = dlopen("libdbus-1.so.3", RTLD_LAZY | RTLD_LOCAL);
		if (!d) return;
		ok = true;
		auto g = [&](auto &p, const char *n) { p = (std::decay_t<decltype(p)>)dlsym(d, n); if (!p) ok = false; };
		g(bus, "dbus_bus_get_private"); g(leave, "dbus_connection_set_exit_on_disconnect"); g(close, "dbus_connection_close"); g(unref, "dbus_connection_unref");
		g(call, "dbus_message_new_method_call"); g(args, "dbus_message_append_args"); g(send, "dbus_connection_send_with_reply_and_block"); g(drop, "dbus_message_unref");
		g(first, "dbus_message_iter_init"); g(type, "dbus_message_iter_get_arg_type"); g(enter, "dbus_message_iter_recurse"); g(get, "dbus_message_iter_get_basic");
		g(errInit, "dbus_error_init"); g(errFree, "dbus_error_free");
	}
	// Chama e entrega a resposta a fn. Falso se não houve resposta boa.
	template <class A, class F> bool operator()(const char *to, const char *path, const char *face, const char *what, int ms, A put, F fn)
	{
		const char *a = getenv("DBUS_SESSION_BUS_ADDRESS"), *r = getenv("XDG_RUNTIME_DIR");
		if (!ok || (!(a && *a) && !(r && *r && !access((std::string(r) + "/bus").c_str(), F_OK)))) return false; // sem isto ela tentaria ligar um serviço novo
		alignas(16) char err[64] = {};
		errInit(err);
		void *c = bus(0, err);
		if (!c) { errFree(err); return false; }
		leave(c, 0); // o normal dela é fechar o app se o serviço cair
		void *m = call(to, path, face, what), *o = nullptr;
		if (m && put(m)) o = send(c, m, ms, err);
		if (o) { fn(o); drop(o); }
		if (m) drop(m);
		errFree(err);
		close(c);
		unref(c);
		return o;
	}
};
}
static Dbus &Barramento() { static Dbus d; return d; }
#endif

// ---------- pastas conhecidas ----------
static std::string Lar()
{
	if (const char *h = getenv("HOME"); h && *h == '/') return h;
	char b[4096];
	passwd p, *r = nullptr;
	return !getpwuid_r(getuid(), &p, b, sizeof b, &r) && r && r->pw_dir ? r->pw_dir : "";
}
static std::string Xdg(const char *k, const char *def)
{
	if (const char *e = getenv(k); e && *e == '/') return e;
	const std::string h = Lar();
	return h.empty() ? "" : h + def;
}
#ifdef __APPLE__
static std::string Ajustes() { const std::string h = Lar(); return h.empty() ? "" : h + "/Library/Application Support"; }
static std::string Dados() { return Ajustes(); }
#else
static std::string Ajustes() { return Xdg("XDG_CONFIG_HOME", "/.config"); }
static std::string Dados() { return Xdg("XDG_DATA_HOME", "/.local/share"); }
#endif
static std::string Videos()
{
	const std::string h = Lar();
#ifdef __APPLE__
	return h.empty() ? "" : h + "/Movies";
#else
	std::string b;
	if (Le(Ajustes() + "/user-dirs.dirs", b)) for (size_t a = 0, e; a < b.size(); a = e + 1) {
		if ((e = b.find('\n', a)) == std::string::npos) e = b.size();
		const std::string l = b.substr(a, e - a), k = "XDG_VIDEOS_DIR=\"";
		const size_t p = l.find_first_not_of(" \t"), q = l.rfind('"');
		if (p == std::string::npos || l.compare(p, k.size(), k) || q < p + k.size()) continue;
		std::string v = l.substr(p + k.size(), q - p - k.size());
		for (size_t s = 0; (s = v.find('\\', s)) != std::string::npos; s++) v.erase(s, 1);
		if (!v.compare(0, 5, "$HOME")) v = h + v.substr(5);
		while (v.size() > 1 && v.back() == '/') v.pop_back();
		if (!v.empty() && v[0] == '/' && v != h) return v; // igual à pasta da pessoa quer dizer "não tenho"
	}
	return h.empty() ? "" : h + "/Videos";
#endif
}
HRESULT SHGetKnownFolderPath(REFKNOWNFOLDERID id, DWORD, HANDLE, PWSTR *out)
{
	*out = nullptr;
	std::string d = id == FOLDERID_RoamingAppData ? Ajustes() : id == FOLDERID_LocalAppData ? Dados() : id == FOLDERID_Videos ? Videos() : "";
	while (d.size() > 1 && d.back() == '/') d.pop_back();
	if (d.empty()) return (HRESULT)0x80070002;
	*out = wcsdup(PxCaminhoW(d).c_str());
	return *out ? S_OK : (HRESULT)0x8007000E;
}
PIDLIST_ABSOLUTE ILCreateFromPathW(LPCWSTR f)
{
	char real[PATH_MAX];
	if (!f || !*f || !realpath(PxCaminho(f).c_str(), real)) { erro = ERROR_FILE_NOT_FOUND; return nullptr; }
	return wcsdup(PxCaminhoW(real).c_str());
}
void ILFree(PIDLIST_ABSOLUTE p) { free(p); }
HRESULT SHOpenFolderAndSelectItems(const wchar_t *p, UINT, const void *, DWORD)
{
	if (!p) return E_FAIL;
	const std::string f = PxCaminho(p);
#ifdef __APPLE__
	return Roda({"open", "-R", f}) ? E_FAIL : S_OK;
#else
	// O gerenciador de arquivos marca o arquivo. Se ele não souber, abre pelo menos a pasta.
	std::string u = "file://";
	for (unsigned char c : f) if (isalnum(c) || strchr("/-_.~", c)) u += (char)c; else { char h[4]; snprintf(h, 4, "%%%02X", c); u += h; }
	Dbus &d = Barramento();
	const char *one = u.c_str(), *none = "", **list = &one;
	if (d("org.freedesktop.FileManager1", "/org/freedesktop/FileManager1", "org.freedesktop.FileManager1", "ShowItems", 8000,
	      [&](void *m) { return d.args(m, 'a', 's', &list, 1, 's', &none, 0); }, [](void *) {})) return S_OK;
	const size_t b = f.rfind('/');
	return AbreFora(b ? f.substr(0, b) : "/") ? E_FAIL : S_OK;
#endif
}

// ---------- claro ou escuro do sistema ----------
// 1 escuro, 0 claro, -1 o sistema não diz.
static int Escuro()
{
#ifdef __APPLE__
	const void *k = CFStringCreateWithCString(nullptr, "AppleInterfaceStyle", 0x08000100);
	const void *v = k ? CFPreferencesCopyAppValue(k, kCFPreferencesCurrentApplication) : nullptr;
	char b[32] = "";
	if (v) { CFStringGetCString(v, b, sizeof b, 0x08000100); CFRelease(v); }
	if (k) CFRelease(k);
	return !strcmp(b, "Dark");
#else
	Dbus &d = Barramento();
	int r = -1;
	const char *a = "org.freedesktop.appearance", *k = "color-scheme";
	d("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", "org.freedesktop.portal.Settings", "Read", 3000,
	  [&](void *m) { return d.args(m, 's', &a, 's', &k, 0); }, [&](void *o) {
		alignas(16) char i[2][256];
		int n = 0;
		if (!d.first(o, i[0])) return;
		while (d.type(i[n]) == 'v') { d.enter(i[n], i[!n]); n = !n; } // vem dentro de duas caixas
		unsigned v = 0;
		if (d.type(i[n]) == 'u') { d.get(i[n], &v); if (v) r = v == 1; } // 0 é sem preferência
	});
	if (r >= 0) return r;
	const std::wstring c = PxCaminhoW(Ajustes());
	wchar_t b[200];
	GetPrivateProfileStringW(L"General", L"ColorScheme", L"", b, 200, (c + L"\\kdeglobals").c_str());
	if (*b) return CharUpperW(b), wcsstr(b, L"DARK") != nullptr;
	for (const wchar_t *g : {L"\\gtk-4.0\\settings.ini", L"\\gtk-3.0\\settings.ini"}) {
		if (GetPrivateProfileIntW(L"Settings", L"gtk-application-prefer-dark-theme", 0, (c + g).c_str())) return 1;
		GetPrivateProfileStringW(L"Settings", L"gtk-application-prefer-dark-theme", L"", b, 200, (c + g).c_str());
		if (!_wcsicmp(b, L"true")) return 1;
		GetPrivateProfileStringW(L"Settings", L"gtk-theme-name", L"", b, 200, (c + g).c_str());
		if (*b) return CharUpperW(b), wcsstr(b, L"DARK") != nullptr;
	}
	return -1;
#endif
}
LONG RegGetValueW(HKEY, LPCWSTR, LPCWSTR v, DWORD, DWORD *type, void *out, DWORD *n)
{
	if (!v || _wcsicmp(v, L"AppsUseLightTheme") || !out || !n || *n < sizeof(DWORD)) return ERROR_FILE_NOT_FOUND;
	// Perguntar pode demorar: outra linha de execução pergunta, e daqui sai a última resposta. Só a primeira vez espera um pouco.
	static std::mutex mx;
	static std::condition_variable cv;
	static int val = -2;
	static bool busy = false;
	static ULONGLONG at = 0;
	std::unique_lock<std::mutex> g(mx);
	if (!busy && (val == -2 || GetTickCount64() - at > 3000)) {
		busy = true;
		std::thread([] { const int e = Escuro(); { std::lock_guard<std::mutex> l(mx); val = e; at = GetTickCount64(); busy = false; } cv.notify_all(); }).detach();
	}
	if (val == -2) cv.wait_for(g, std::chrono::milliseconds(400), [] { return val != -2; });
	if (val < 0) return ERROR_FILE_NOT_FOUND;
	*(DWORD *)out = !val;
	*n = sizeof(DWORD);
	if (type) *type = 4;
	return ERROR_SUCCESS;
}
HRESULT CLSIDFromString(LPCWSTR s, CLSID *o)
{
	*o = {};
	unsigned a, b, c, d[8];
	int n = 0;
	if (!s || wcslen(s) != 38 || swscanf(s, L"{%8x-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x}%n", &a, &b, &c, d, d + 1, d + 2, d + 3, d + 4, d + 5, d + 6, d + 7, &n) != 11 || n != 38) return (HRESULT)0x800401F3;
	o->Data1 = a; o->Data2 = (WORD)b; o->Data3 = (WORD)c;
	for (int i = 0; i < 8; i++) o->Data4[i] = (BYTE)d[i];
	return S_OK;
}

// ---------- segredos ----------
// ChaCha20-Poly1305 (RFC 8439), com uma chave sorteada na primeira vez e guardada num arquivo que só a pessoa lê.
// Protege quem copia o config.ini, como no Windows. Não protege de outro programa rodando com o mesmo usuário.
static unsigned Le32(const BYTE *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }
static void Poe32(BYTE *p, unsigned v) { for (int i = 0; i < 4; i++) p[i] = (BYTE)(v >> i * 8); }
static void Chacha(const BYTE *key, const BYTE *nonce, unsigned ctr, BYTE *out)
{
	unsigned s[16] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574}, x[16];
	for (int i = 0; i < 8; i++) s[4 + i] = Le32(key + i * 4);
	s[12] = ctr;
	for (int i = 0; i < 3; i++) s[13 + i] = Le32(nonce + i * 4);
	memcpy(x, s, sizeof x);
	auto rol = [](unsigned v, int n) { return v << n | v >> (32 - n); };
	auto q = [&](int a, int b, int c, int d) {
		x[a] += x[b]; x[d] = rol(x[d] ^ x[a], 16); x[c] += x[d]; x[b] = rol(x[b] ^ x[c], 12);
		x[a] += x[b]; x[d] = rol(x[d] ^ x[a], 8); x[c] += x[d]; x[b] = rol(x[b] ^ x[c], 7);
	};
	for (int i = 0; i < 10; i++) {
		q(0, 4, 8, 12); q(1, 5, 9, 13); q(2, 6, 10, 14); q(3, 7, 11, 15);
		q(0, 5, 10, 15); q(1, 6, 11, 12); q(2, 7, 8, 13); q(3, 4, 9, 14);
	}
	for (int i = 0; i < 16; i++) Poe32(out + i * 4, x[i] + s[i]);
}
static void Poly(const BYTE *key, const std::string &m, BYTE *tag)
{
	const ULONG64 M = 0x3FFFFFF;
	const ULONG64 r[5] = {Le32(key) & 0x3FFFFFFu, Le32(key + 3) >> 2 & 0x3FFFF03u, Le32(key + 6) >> 4 & 0x3FFC0FFu, Le32(key + 9) >> 6 & 0x3F03FFFu, Le32(key + 12) >> 8 & 0x00FFFFFu};
	ULONG64 h[5] = {};
	for (size_t i = 0; i < m.size(); i += 16) {
		BYTE b[17] = {};
		const size_t n = std::min<size_t>(16, m.size() - i);
		memcpy(b, m.data() + i, n);
		b[n] = 1;
		h[0] += Le32(b) & M; h[1] += Le32(b + 3) >> 2 & M; h[2] += Le32(b + 6) >> 4 & M; h[3] += Le32(b + 9) >> 6; h[4] += Le32(b + 12) >> 8 | (unsigned)b[16] << 24;
		ULONG64 d[5];
		for (int a = 0; a < 5; a++) { d[a] = 0; for (int c = 0; c < 5; c++) d[a] += h[c] * (c <= a ? r[a - c] : 5 * r[5 + a - c]); }
		ULONG64 c = 0;
		for (int a = 0; a < 5; a++) { d[a] += c; c = d[a] >> 26; h[a] = d[a] & M; }
		h[0] += c * 5; h[1] += h[0] >> 26; h[0] &= M;
	}
	ULONG64 c = 0;
	for (int k = 0; k < 2; k++) { for (int a = 0; a < 5; a++) { h[a] += c; c = h[a] >> 26; h[a] &= M; } c *= 5; }
	h[0] += c;
	ULONG64 g[5];
	c = 5;
	for (int a = 0; a < 5; a++) { g[a] = h[a] + c; c = g[a] >> 26; g[a] &= M; }
	if (c) memcpy(h, g, sizeof h); // passou de 2^130 - 5
	const unsigned w[4] = {(unsigned)(h[0] | h[1] << 26), (unsigned)(h[1] >> 6 | h[2] << 20), (unsigned)(h[2] >> 12 | h[3] << 14), (unsigned)(h[3] >> 18 | h[4] << 8)};
	c = 0;
	for (int a = 0; a < 4; a++) { c += (ULONG64)w[a] + Le32(key + 16 + a * 4); Poe32(tag + a * 4, (unsigned)c); c >>= 32; }
}
static void Cifra(const BYTE *key, const BYTE *nonce, BYTE *b, size_t n)
{
	BYTE k[64];
	for (size_t i = 0; i < n; i++) { if (!(i % 64)) Chacha(key, nonce, (unsigned)(i / 64) + 1, k); b[i] ^= k[i % 64]; }
}
static void Selo(const BYTE *key, const BYTE *nonce, const BYTE *b, size_t n, BYTE *tag)
{
	BYTE k[64], z[16] = {};
	Chacha(key, nonce, 0, k);
	std::string m((const char *)b, n);
	m.append((16 - n % 16) % 16, '\0');
	Poe32(z + 8, (unsigned)n); Poe32(z + 12, (unsigned)((ULONG64)n >> 32));
	m.append((const char *)z, 16);
	Poly(k, m, tag);
}
static bool Chave(BYTE *key, bool make)
{
	static std::mutex mx;
	std::lock_guard<std::mutex> g(mx);
	const char *t = getenv("FYW_DADOS"); // nos testes, nada toca na chave de verdade
	const std::string base = t && *t ? t : Dados();
	if (base.empty()) return Falha(ERROR_PATH_NOT_FOUND);
	const std::string d = base + "/belero-stream", f = d + "/chave";
	for (int go = 0; go < 2; go++) {
		const int fd = open(f.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
		if (fd >= 0) {
			struct stat s;
			BYTE b[33];
			const bool mine = !fstat(fd, &s) && S_ISREG(s.st_mode) && s.st_uid == geteuid() && (!(s.st_mode & 077) || !fchmod(fd, 0600));
			const bool ok = mine && read(fd, b, 33) == 32;
			close(fd);
			if (ok) memcpy(key, b, 32);
			return ok ? true : Falha(13); // estragada: não se troca, porque o que já foi guardado depende dela
		}
		if (errno != ENOENT) return FalhaErrno();
		if (!make || go) return Falha(ERROR_FILE_NOT_FOUND);
		const int e = CriaPastas(d, 0700);
		if (e && e != EEXIST) return Falha(DoErrno(e));
		std::string tmp = f + ".XXXXXX";
		BYTE b[32];
		const int o = getentropy(b, 32) ? -1 : mkstemp(tmp.data());
		if (o < 0) return FalhaErrno();
		// Sem cobrir: se outra cópia do app criou a dela antes, vale a dela, lida na segunda volta.
		if (!Fecha(o, Escreve(o, b, 32) && !fsync(o), tmp, f, false) && errno != EEXIST) return FalhaErrno();
	}
	return false;
}
static BOOL Entrega(const BYTE *b, size_t n, DATA_BLOB *out)
{
	out->pbData = (BYTE *)GlobalAlloc(0, n + 1);
	if (!out->pbData) return FALSE;
	memcpy(out->pbData, b, n);
	out->cbData = (DWORD)n;
	return TRUE;
}
BOOL CryptProtectData(DATA_BLOB *in, LPCWSTR, DATA_BLOB *extra, void *, void *, DWORD, DATA_BLOB *out)
{
	*out = {};
	BYTE key[32];
	if (!in || extra) return Falha(87);
	std::vector<BYTE> b(4 + 12 + in->cbData + 16);
	memcpy(b.data(), "BS01", 4);
	if (!Chave(key, true)) return FALSE;
	if (getentropy(b.data() + 4, 12)) return FalhaErrno();
	if (in->cbData) memcpy(b.data() + 16, in->pbData, in->cbData);
	Cifra(key, b.data() + 4, b.data() + 16, in->cbData);
	Selo(key, b.data() + 4, b.data() + 16, in->cbData, b.data() + 16 + in->cbData);
	return Entrega(b.data(), b.size(), out);
}
BOOL CryptUnprotectData(DATA_BLOB *in, LPWSTR *say, DATA_BLOB *extra, void *, void *, DWORD, DATA_BLOB *out)
{
	*out = {};
	if (say) *say = nullptr;
	BYTE key[32], tag[16], bad = 0;
	if (!in || extra || in->cbData < 32 || memcmp(in->pbData, "BS01", 4)) return Falha(13); // guardado por um Windows não abre aqui
	if (!Chave(key, false)) return FALSE;
	std::vector<BYTE> b(in->pbData, in->pbData + in->cbData);
	const size_t n = b.size() - 32;
	Selo(key, b.data() + 4, b.data() + 16, n, tag);
	for (int i = 0; i < 16; i++) bad |= tag[i] ^ b[16 + n + i];
	if (bad) return Falha(13);
	Cifra(key, b.data() + 4, b.data() + 16, n);
	return Entrega(b.data() + 16, n, out);
}

// ---------- começo ----------
int main(int argc, char **argv)
{
	// Letras em UTF-8 mesmo num sistema sem idioma escolhido. Os números continuam com ponto: LC_NUMERIC não muda.
	const auto utf = [] { return !strcmp(nl_langinfo(CODESET), "UTF-8"); };
	if (!setlocale(LC_CTYPE, "") || !utf()) for (const char *l : {"C.UTF-8", "C.utf8", "en_US.UTF-8", "pt_BR.UTF-8", "UTF-8"}) if (setlocale(LC_CTYPE, l) && utf()) break;
	if (!utf()) fprintf(stderr, "Belero: este sistema nao tem nenhum idioma em UTF-8; textos com acento podem falhar\n");
	signal(SIGPIPE, SIG_IGN); // conexão que cai é erro de quem escreve, não o fim do app
	std::wstring cmd;
	for (int i = 1; i < argc; i++) cmd += (i > 1 ? L" " : L"") + PxW(argv[i]);
	const int r = wWinMain(GetModuleHandleW(nullptr), nullptr, cmd.data(), SW_SHOWNORMAL);
	IniGarante();
	fflush(nullptr);
	_exit(r); // como no Windows: as outras linhas de execução param junto, sem desmontar o que elas ainda usam
}
#endif
