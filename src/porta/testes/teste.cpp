// Prova do sistema.cpp e do rede.cpp, sem janela e sem internet: tudo em 127.0.0.1 e numa pasta temporária. Quem roda é o roda.sh.
#include "../sistema.cpp"
#include "../rede.cpp"
#include <fstream>
#include <sstream>
static int ruins, feitos;
#define OK(x) (feitos++, (x) ? (void)0 : (ruins++, (void)printf("FALHOU linha %d: %s\n", __LINE__, #x)))
static const char REC[] = "recurso";
const void *PxRecurso(int id, size_t &n) { n = id == 124 ? 7 : 0; return id == 124 ? REC : nullptr; }
static std::wstring T; // pasta temporária
static std::string Corpo(const std::wstring &f) { std::string b; Le(PxCaminho(f.c_str()), b); return b; }
static void Por(const std::wstring &f, const std::string &b) { FILE *o = _wfopen(f.c_str(), L"wb"); fwrite(b.data(), 1, b.size(), o); fclose(o); }

// ---------- as mesmas perguntas feitas ao Windows ----------
static std::string Esc(const std::wstring &w)
{
	std::string o;
	for (char c : PxU8(w.c_str(), (int)w.size())) if (c == '\\') o += "\\\\"; else if (c == '\t') o += "\\t"; else if (c == '\n') o += "\\n"; else if (c == '\r') o += "\\r"; else if (!c) o += "\\0"; else o += c;
	return o;
}
static int U16(const std::wstring &w) { int n = 0; for (wchar_t c : w) n += c > 0xFFFF ? 2 : 1; return n; }
static void Ouro(const char *file)
{
	std::ifstream in(file);
	const std::wstring F = T + L"\\ouro.ini";
	for (std::string l; std::getline(in, l);) {
		std::vector<std::wstring> a(1);
		std::vector<bool> nul(1);
		for (size_t i = 0; i < l.size(); i++) {
			if (l[i] == '\t') { a.emplace_back(); nul.push_back(false); continue; }
			std::string one;
			if (l[i] == '\\') { const char c = l[++i]; if (c == 'N') { nul.back() = true; continue; } one = c == 'n' ? '\n' : c == 'r' ? '\r' : c == 't' ? '\t' : c; }
			else { one = l[i]; while (i + 1 < l.size() && (l[i + 1] & 0xC0) == 0x80) one += l[++i]; }
			a.back() += PxW(one.c_str());
		}
		auto p = [&](int i) { return nul[i] ? nullptr : a[i].c_str(); };
		const wchar_t k = a[0][0];
		if (k == 'R') { // no Windows o arquivo é UTF-16; aqui também entra assim
			std::string b = "\xFF\xFE";
			for (wchar_t c : a[1]) { unsigned v = c; if (v > 0xFFFF) { v -= 0x10000; const unsigned h = 0xD800 + (v >> 10); b += (char)h; b += (char)(h >> 8); v = 0xDC00 + (v & 0x3FF); } b += (char)v; b += (char)(v >> 8); }
			Por(F, b);
			puts("ok");
		} else if (k == 'I') printf("%d\n", (int)GetPrivateProfileIntW(p(1), p(2), _wtoi(p(3)), F.c_str()));
		else if (k == 'S') {
			wchar_t b[300];
			std::fill(b, b + 300, L'#');
			const DWORD n = _wtoi(p(4)), r = GetPrivateProfileStringW(p(1), p(2), p(3), b, n, F.c_str());
			printf("%d %s\n", U16(std::wstring(b, r)), n ? Esc(std::wstring(b, r + (nul[1] || nul[2] ? 2 : 1))).c_str() : "");
		} else if (k == 'W') printf("%d\n", WritePrivateProfileStringW(p(1), p(2), p(3), F.c_str()));
		else if (k == 'D') { std::string t = Corpo(F); std::string o; for (char c : t) o += c == '\n' ? std::string("\\n") : std::string(1, c == '\t' ? '\1' : c); for (size_t q; (q = o.find('\1')) != o.npos;) o.replace(q, 1, "\\t"); puts(o.c_str()); }
		else if (k == 'M' || k == 'N') {
			std::wstring o;
			if (k == 'N') { wchar_t b[99]; o.assign(b, NormalizeString(NormalizationD, p(1), (int)a[1].size(), b, 99)); }
			else { std::string b; for (size_t i = 0; i < a[1].size(); i += 2) b += (char)wcstol(a[1].substr(i, 2).c_str(), nullptr, 16); wchar_t w[50]; o.assign(w, MultiByteToWideChar(CP_UTF8, 0, b.data(), (int)b.size(), w, 50)); }
			for (size_t i = 0; i < o.size(); i++) printf("%s%x", i ? " " : "", (unsigned)o[i]);
			puts("");
		} else if (k == 'C') printf("%d\n", lstrcmpiW(p(1), p(2)));
	}
}

static void Texto()
{
	const std::wstring w = L"Ação, coração e ñ 🎮 日本";
	const std::string u = PxU8(w.c_str());
	OK(u == "Ação, coração e ñ 🎮 日本" && PxW(u.c_str()) == w);
	const wchar_t two[] = {0xD83C, 0xDFAE, 0};
	OK(PxU8(two) == "🎮");
	const wchar_t half[] = {0xD83C, L'a', 0};
	OK(PxU8(half) == "\xEF\xBF\xBD" "a");
	wchar_t b[4];
	OK(MultiByteToWideChar(CP_UTF8, 0, "abc", -1, nullptr, 0) == 4 && MultiByteToWideChar(CP_UTF8, 0, "abcd", -1, b, 4) == 0 && GetLastError() == 122);
	char c[8];
	OK(WideCharToMultiByte(CP_UTF8, 0, L"é", 1, c, 8, nullptr, nullptr) == 2 && WideCharToMultiByte(CP_UTF8, 0, L"", 0, c, 8, nullptr, nullptr) == 0);
	std::wstring s = L"ação é";
	CharUpperW(s.data());
	OK(s == L"AÇÃO É" && (wchar_t)(uintptr_t)CharUpperW((LPWSTR)(uintptr_t)L'ç') == L'Ç');
	CLSID id;
	OK(CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &id) == S_OK && id.Data1 == 0x557CF406 && id.Data3 == 0x11D3 && id.Data4[7] == 0x2E && FAILED(CLSIDFromString(L"nada", &id)));
	setenv("LC_ALL", "pt_BR.UTF-8", 1); unsetenv("LANGUAGE");
	wchar_t l[85] = L"";
	OK(GetUserDefaultLocaleName(l, 85) == 6 && !wcscmp(l, L"pt-BR"));
	setenv("LC_ALL", "C.UTF-8", 1);
	OK(!GetUserDefaultLocaleName(l, 85));
	wchar_t n[40];
	swprintf_s(n, L"%.2f %ls", 1.5, L"ç");
	OK(!wcscmp(n, L"1.50 ç"));
}
static void Arquivos()
{
	const std::wstring d = T + L"\\Meus Vídeos 🎮\\um\\dois", f = d + L"\\ação.txt";
	OK(SHCreateDirectoryExW(nullptr, d.c_str(), nullptr) == 0 && SHCreateDirectoryExW(nullptr, d.c_str(), nullptr) == 183 && SHCreateDirectoryExW(nullptr, L"solta", nullptr) == 161);
	OK(GetFileAttributesW(d.c_str()) == FILE_ATTRIBUTE_DIRECTORY && GetFileAttributesW((L"\\\\?\\" + d).c_str()) == FILE_ATTRIBUTE_DIRECTORY);
	OK(GetFileAttributesW(f.c_str()) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND);
	FILE *o = _wfopen(f.c_str(), L"a, ccs=UTF-8");
	OK(o && fcntl(fileno(o), F_GETFD) & FD_CLOEXEC);
	fwprintf(o, L"olá %ls\n", L"🎮");
	fclose(o);
	OK(Corpo(f) == "olá 🎮\n" && !_wfopen(d.c_str(), L"rb") && !_wfopen((d + L"\\nada").c_str(), L"rb"));
	WIN32_FILE_ATTRIBUTE_DATA a;
	FILETIME n;
	GetSystemTimeAsFileTime(&n);
	auto q = [](FILETIME t) { return (long long)((ULONGLONG)t.dwHighDateTime << 32 | t.dwLowDateTime); };
	OK(GetFileAttributesExW(f.c_str(), GetFileExInfoStandard, &a) && a.nFileSizeLow == 10 && llabs(q(n) - q(a.ftLastWriteTime)) < 50000000 && llabs(q(n) - q(a.ftCreationTime)) < 50000000);
	const std::wstring g = d + L"\\copia.txt";
	OK(CopyFileW(f.c_str(), g.c_str(), TRUE) && Corpo(g) == Corpo(f) && !CopyFileW(f.c_str(), g.c_str(), TRUE) && GetLastError() == 80);
	Por(f, "novo");
	OK(CopyFileW(f.c_str(), g.c_str(), FALSE) && Corpo(g) == "novo" && !CopyFileW((d + L"\\x").c_str(), g.c_str(), FALSE) && Corpo(g) == "novo");
	Por(f, "velho");
	OK(!MoveFileExW(f.c_str(), g.c_str(), 0) && GetLastError() == ERROR_ALREADY_EXISTS && Corpo(g) == "novo" && Corpo(f) == "velho");
	OK(MoveFileExW(f.c_str(), g.c_str(), MOVEFILE_REPLACE_EXISTING) && Corpo(g) == "velho" && GetFileAttributesW(f.c_str()) == INVALID_FILE_ATTRIBUTES);
	OK(MoveFileExW(d.c_str(), (T + L"\\movida").c_str(), 0) && GetFileAttributesW((T + L"\\movida\\copia.txt").c_str()) != INVALID_FILE_ATTRIBUTES);
	const std::wstring m = T + L"\\movida";
	Por(m + L"\\B.html", ""); Por(m + L"\\a.HTML", ""); Por(m + L"\\c.htm", "");
	Por(m + L"\\..\\fora.txt", "fica");
	{ const std::string bad = PxCaminho(m.c_str()) + "/x\\..\\..\\fora.html"; close(open(bad.c_str(), O_CREAT | O_WRONLY, 0600)); }
	{ const std::string raw = PxCaminho(m.c_str()) + "/\xE7.lat"; close(open(raw.c_str(), O_CREAT | O_WRONLY, 0600)); } // nome que não é UTF-8
	WIN32_FIND_DATAW w;
	std::wstring all;
	HANDLE h = FindFirstFileW((m + L"\\*.html").c_str(), &w);
	OK(h != INVALID_HANDLE_VALUE);
	do all += w.cFileName + std::wstring(L"|"); while (FindNextFileW(h, &w));
	OK(GetLastError() == 18 && FindClose(h) && all == L"a.HTML|B.html|");
	OK(FindFirstFileW((m + L"\\*.zip").c_str(), &w) == INVALID_HANDLE_VALUE && GetLastError() == 2 && FindFirstFileW((m + L"\\nao\\*").c_str(), &w) == INVALID_HANDLE_VALUE && GetLastError() == 3);
	h = FindFirstFileW((m + L"\\*.lat").c_str(), &w);
	OK(h != INVALID_HANDLE_VALUE && DeleteFileW((m + L"\\" + w.cFileName).c_str()));
	FindClose(h);
	OK(!RemoveDirectoryW(m.c_str()) && GetLastError() == 145 && !DeleteFileW(m.c_str()) && GetLastError() == ERROR_ACCESS_DENIED);
	OK(CreateDirectoryW((T + L"\\nova").c_str(), nullptr) && !CreateDirectoryW((T + L"\\nova").c_str(), nullptr) && GetLastError() == 183 && RemoveDirectoryW((T + L"\\nova").c_str()));
	OK(!CreateDirectoryW((T + L"\\nao\\nova").c_str(), nullptr) && GetLastError() == ERROR_PATH_NOT_FOUND);
	setenv("PX_T", "/a/ç", 1); setenv("PX_V", "", 1);
	wchar_t b[10];
	OK(GetEnvironmentVariableW(L"PX_T", nullptr, 0) == 5 && GetEnvironmentVariableW(L"PX_T", b, 10) == 4 && !wcscmp(b, L"/a/ç") && !GetEnvironmentVariableW(L"PX_NAO", b, 10) && !_wgetenv(L"PX_V"));
	const wchar_t *e = _wgetenv(L"PX_T");
	OK(e == _wgetenv(L"PX_T") && !wcscmp(e, L"/a/ç"));
	OK(PxMostra(L"\\\\?\\\\a\\b") == L"/a/b" && PxCaminho(L"\\\\?\\UNC\\s\\p") == "//s/p");
}
static void Inis()
{
	const std::wstring f = T + L"\\um.ini";
	std::wstring t = L"\xFEFF[app]\r\nx=7\r\nn=é🎮\r\n"; // como o StudioRead grava: wchar_t cru
	Por(f, std::string((char *)t.data(), t.size() * 4));
	wchar_t b[50];
	OK(GetPrivateProfileIntW(L"app", L"x", 0, f.c_str()) == 7 && GetPrivateProfileStringW(L"app", L"n", L"", b, 50, f.c_str()) == 2 && !wcscmp(b, L"é🎮"));
	OK(WritePrivateProfileStringW(L"app", L"y", L"ação", f.c_str()) && Corpo(f) == "[app]\nx=7\nn=é🎮\ny=ação\n");
	struct stat a, c;
	stat(PxCaminho(f.c_str()).c_str(), &a);
	OK((a.st_mode & 0777) == 0600 && WritePrivateProfileStringW(L"app", L"y", L"ação", f.c_str()) && !stat(PxCaminho(f.c_str()).c_str(), &c) && a.st_ino == c.st_ino && a.st_mtim.tv_nsec == c.st_mtim.tv_nsec);
	Por(f, "\xEF\xBB\xBF[app]\nx=8\n");
	OK(GetPrivateProfileIntW(L"app", L"x", 0, f.c_str()) == 8);
	{ std::ofstream o(PxCaminho(f.c_str())); o << "[app]\nx=99\n"; } // mudado por fora
	OK(GetPrivateProfileIntW(L"app", L"x", 0, f.c_str()) == 99);
	OK(GetPrivateProfileIntW(L"app", L"x", 5, (T + L"\\nao.ini").c_str()) == 5 && !WritePrivateProfileStringW(L"a", L"b", L"c", (T + L"\\nao\\nao.ini").c_str()));
	const std::wstring real = T + L"\\real.ini", at = T + L"\\atalho.ini";
	Por(real, "[a]\nb=1\n");
	OK(!symlink(PxCaminho(real.c_str()).c_str(), PxCaminho(at.c_str()).c_str()) && WritePrivateProfileStringW(L"a", L"b", L"2", at.c_str()) && Corpo(real) == "[a]\nb=2\n" && !lstat(PxCaminho(at.c_str()).c_str(), &a) && S_ISLNK(a.st_mode));
	const ULONGLONG t0 = GetTickCount64();
	for (int i = 0; i < 600; i++) WritePrivateProfileStringW(L"app", (L"k" + std::to_wstring(i)).c_str(), std::to_wstring(i).c_str(), f.c_str());
	const ULONGLONG t1 = GetTickCount64();
	int good = 0;
	for (int i = 0; i < 600; i++) good += GetPrivateProfileIntW(L"app", (L"k" + std::to_wstring(i)).c_str(), -1, f.c_str()) == (UINT)i;
	OK(good == 600);
	printf("ini: 600 gravacoes em %d ms, 600 leituras em %d ms\n", (int)(t1 - t0), (int)(GetTickCount64() - t1));
	std::vector<std::thread> v;
	for (int k = 0; k < 4; k++) v.emplace_back([&, k] { for (int i = 0; i < 50; i++) WritePrivateProfileStringW((L"t" + std::to_wstring(k)).c_str(), std::to_wstring(i).c_str(), L"1", f.c_str()); });
	for (auto &q : v) q.join();
	for (int k = 0; k < 4; k++) for (int i = 0; i < 50; i++) good += GetPrivateProfileIntW((L"t" + std::to_wstring(k)).c_str(), std::to_wstring(i).c_str(), 0, f.c_str());
	OK(good == 800);
	Sleep(700); // a linha que garante no disco já rodou
	{ std::lock_guard<std::mutex> g(iniMx); OK(iniSuja.empty() && !iniVigia); }
}
static std::atomic<int> valor{0};
static std::atomic<bool> fim{false};
extern "C" __attribute__((noinline)) void PresaAqui() { while (!fim) valor++; }
extern "C" __attribute__((noinline)) void DormeAqui() { while (!fim) { timespec t{0, 200000000}; nanosleep(&t, nullptr); } valor = valor + 0; }
static void Tarefas(const char *me)
{
	DWORD id = 0;
	HANDLE h = CreateThread(nullptr, 0, [](void *p) -> DWORD { *(std::atomic<int> *)p = (int)GetCurrentThreadId(); return 3; }, &valor, 0, &id);
	for (int i = 0; i < 100 && !valor; i++) Sleep(5);
	OK(h && id && valor == (int)id && id != GetCurrentThreadId() && CloseHandle(h) && !CloseHandle(nullptr));
	for (void (*fn)() : {PresaAqui, DormeAqui}) {
		fim = false;
		static std::atomic<HANDLE> alvo;
		alvo = nullptr;
		std::thread t([fn] { HANDLE q; DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &q, 0, FALSE, DUPLICATE_SAME_ACCESS); alvo = q; fn(); });
		while (!alvo) Sleep(1);
		Sleep(30);
		int saw = 0, most = 0;
		for (int k = 0; k < 20; k++) {
			DWORD64 a[40];
			const int n = PxPilha(alvo, a, 40);
			most = std::max(most, n);
			for (int i = 0; i < n; i++) {
				HMODULE m;
				char f[MAX_PATH] = "";
				Dl_info d{};
				if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)a[i], &m)) GetModuleFileNameA(m, f, MAX_PATH);
				if (dladdr((void *)a[i], &d) && d.dli_sname && (!strcmp(d.dli_sname, "PresaAqui") || !strcmp(d.dli_sname, "DormeAqui")) && *f) { saw++; break; }
			}
		}
		OK(saw == 20 && most > 2);
		fim = true;
		t.join();
		DWORD64 a[4];
		OK(PxPilha(alvo, a, 4) == 0); // já acabou
		CloseHandle(alvo);
	}
	const ULONGLONG t0 = GetTickCount64();
	LARGE_INTEGER f, a, b;
	QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
	Sleep(60);
	QueryPerformanceCounter(&b);
	const double ms = (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart;
	OK(ms >= 59 && ms < 200 && GetTickCount64() - t0 >= 59);
	SYSTEMTIME l;
	GetLocalTime(&l);
	OK(l.wYear > 2024 && l.wMonth >= 1 && l.wMonth <= 12 && l.wMilliseconds < 1000);

	setenv("XDG_RUNTIME_DIR", PxCaminho(T.c_str()).c_str(), 1);
	HANDLE m = CreateMutexW(nullptr, FALSE, L"TesteAberto");
	OK(m && GetLastError() == 0);
	auto other = [&] { return WEXITSTATUS(system(("'" + std::string(me) + "' trava").c_str())); };
	OK(other() == 1);
	CloseHandle(m);
	OK(other() == 0);

	HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, GetCurrentProcessId());
	wchar_t w[1024], s[1024], tiny[5];
	DWORD n = 1024;
	OK(p && QueryFullProcessImageNameW(p, 0, w, &n) && GetModuleFileNameW(nullptr, s, 1024) == n && !wcscmp(w, s) && wcschr(w, L'\\') && !wcschr(w, L'/'));
	OK(GetModuleFileNameW(nullptr, tiny, 5) == 5 && !tiny[4] && GetLastError() == 122);
	CloseHandle(p);
	const pid_t kid = fork();
	if (!kid) { for (;;) pause(); }
	p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, kid);
	OK(p && !TerminateProcess(p, 0) && GetLastError() == ERROR_ACCESS_DENIED && !kill(kid, 0));
	CloseHandle(p);
	kill(kid, SIGKILL); waitpid(kid, nullptr, 0);
	OK(!OpenProcess(0, FALSE, kid) && !OpenProcess(0, FALSE, 0));
	OK(WEXITSTATUS(system(("'" + std::string(me) + "' morre").c_str())) == 7);
	HMODULE x;
	OK(!GetModuleHandleW(L"user32.dll") && !GetProcAddress(nullptr, "x") && !GetModuleHandleExW(1, L"VideoCaptureFilter.ax", &x) && !x && GetModuleHandleW(nullptr) && GetProcAddress(GetModuleHandleW(nullptr), "PresaAqui") == (FARPROC)PresaAqui);
	HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(124), RT_RCDATA);
	OK(r && SizeofResource(nullptr, r) == 7 && !memcmp(LockResource(LoadResource(nullptr, r)), "recurso", 7) && !FindResourceW(nullptr, MAKEINTRESOURCEW(200), RT_RCDATA));
	MEMORYSTATUSEX q{sizeof q};
	OK(GlobalMemoryStatusEx(&q) && q.ullTotalPhys > 1u << 28 && q.ullAvailPhys <= q.ullTotalPhys && q.dwMemoryLoad <= 100);
	HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, 100);
	OK(g && GlobalSize(g) == 100 && GlobalLock(g) == g && !GlobalUnlock(g) && !GlobalFree(g));
}
static std::string Hex(const char *h) { std::string o; for (; *h; h += 2) { char b[3] = {h[0], h[1], 0}; o += (char)strtol(b, nullptr, 16); } return o; }
static void Segredos()
{
	// Os exemplos da própria RFC 8439: 2.4.2, 2.5.2 e 2.8.2.
	const std::string sun = "Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, sunscreen would be it.";
	std::string k = Hex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f"), n = Hex("000000000000004a00000000"), m = sun;
	Cifra((BYTE *)k.data(), (BYTE *)n.data(), (BYTE *)m.data(), m.size());
	OK(m.substr(0, 16) == Hex("6e2e359a2568f98041ba0728dd0d6981") && m.substr(m.size() - 10) == Hex("b40b8eedf2785e42874d"));
	BYTE t[16];
	k = Hex("85d6be7857556d337f4452fe42d506a80103808afb0db2fd4abff6af4149f51b");
	Poly((BYTE *)k.data(), "Cryptographic Forum Research Group", t);
	OK(!memcmp(t, Hex("a8061dc1305136c6c22b8baf0c0127a9").data(), 16));

	const std::string dir = PxCaminho(T.c_str()) + "/cofre";
	setenv("FYW_DADOS", dir.c_str(), 1);
	std::string s = "chave de mentira ç";
	DATA_BLOB in{(DWORD)s.size(), (BYTE *)s.data()}, a{}, b{}, o{};
	OK(!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, 0, &o) && access(dir.c_str(), F_OK)); // abrir não cria chave
	OK(CryptProtectData(&in, L"", nullptr, nullptr, nullptr, 0, &a) && CryptProtectData(&in, L"", nullptr, nullptr, nullptr, 0, &b) && a.cbData == b.cbData && memcmp(a.pbData, b.pbData, a.cbData));
	OK(!memmem(a.pbData, a.cbData, "mentira", 7));
	OK(CryptUnprotectData(&a, nullptr, nullptr, nullptr, nullptr, 0, &o) && std::string((char *)o.pbData, o.cbData) == s && !LocalFree(o.pbData));
	{ std::ofstream f(dir + "/blob", std::ios::binary); f.write((char *)a.pbData, a.cbData); }
	a.pbData[20] ^= 1;
	OK(!CryptUnprotectData(&a, nullptr, nullptr, nullptr, nullptr, 0, &o) && !o.pbData);
	struct stat q, p;
	OK(!stat((dir + "/belero-stream/chave").c_str(), &q) && (q.st_mode & 0777) == 0600 && !stat((dir + "/belero-stream").c_str(), &p) && (p.st_mode & 0777) == 0700 && q.st_size == 32);
	DATA_BLOB none{0, nullptr}, e{};
	OK(CryptProtectData(&none, L"", nullptr, nullptr, nullptr, 0, &e) && CryptUnprotectData(&e, nullptr, nullptr, nullptr, nullptr, 0, &o) && !o.cbData);
	Por(PxCaminhoW(dir + "/belero-stream/chave"), "curta");
	OK(!CryptProtectData(&in, L"", nullptr, nullptr, nullptr, 0, &e) && Corpo(PxCaminhoW(dir + "/belero-stream/chave")) == "curta");
	setenv("FYW_DADOS", (dir + "2").c_str(), 1);
	OK(!CryptUnprotectData(&b, nullptr, nullptr, nullptr, nullptr, 0, &o)); // outra pessoa, outra chave
	std::atomic<int> good{0};
	std::vector<std::thread> v;
	for (int i = 0; i < 8; i++) v.emplace_back([&] { DATA_BLOB x{}, y{}; if (CryptProtectData(&in, L"", nullptr, nullptr, nullptr, 0, &x) && CryptUnprotectData(&x, nullptr, nullptr, nullptr, nullptr, 0, &y) && y.cbData == s.size()) good++; });
	for (auto &x : v) x.join();
	OK(good == 8);
}
static std::wstring Pasta(const GUID &g) { PWSTR p = nullptr; SHGetKnownFolderPath(g, 0, nullptr, &p); std::wstring s = p ? p : L""; CoTaskMemFree(p); return s; }
static void Fora()
{
	const std::string t = PxCaminho(T.c_str()), lar = t + "/lar", bin = t + "/bin", nota = t + "/nota.txt";
	mkdir(lar.c_str(), 0755); mkdir((lar + "/.config").c_str(), 0755); mkdir(bin.c_str(), 0755);
	setenv("HOME", lar.c_str(), 1);
	for (const char *k : {"XDG_CONFIG_HOME", "XDG_DATA_HOME", "DBUS_SESSION_BUS_ADDRESS"}) unsetenv(k);
	OK(Pasta(FOLDERID_RoamingAppData) == PxCaminhoW(lar + "/.config") && Pasta(FOLDERID_LocalAppData) == PxCaminhoW(lar + "/.local/share") && Pasta(FOLDERID_Videos) == PxCaminhoW(lar + "/Videos"));
	{ std::ofstream o(lar + "/.config/user-dirs.dirs"); o << "# oi\nXDG_MUSIC_DIR=\"$HOME/Musicas\"\nXDG_VIDEOS_DIR=\"$HOME/Vídeos\"\n"; }
	OK(Pasta(FOLDERID_Videos) == PxCaminhoW(lar + "/Vídeos"));
	setenv("XDG_CONFIG_HOME", "/tmp/outra/", 1);
	OK(Pasta(FOLDERID_RoamingAppData) == L"\\tmp\\outra" && Pasta(CLSID{}) == L"");
	unsetenv("XDG_CONFIG_HOME");

	// Um xdg-open de mentira, que só anota o que recebeu. Nada abre de verdade.
	auto script = [](const std::string &f, const std::string &b) { { std::ofstream o(f); o << "#!/bin/sh\n" << b << "\n"; } chmod(f.c_str(), 0755); };
	script(bin + "/xdg-open", "printf '%s|%s|%s\\n' \"$#\" \"$1\" \"$(ls /proc/self/fd | wc -l)\" >> '" + nota + "'");
	const std::string was = "/usr/bin:/bin"; // no WSL o PATH leva aos programas do Windows, e um deles abriria de verdade
	setenv("PATH", (bin + ":" + was).c_str(), 1);
	auto got = [&](size_t lines) { std::string b; for (int i = 0; i < 200; i++) { b.clear(); Le(nota, b); if ((size_t)std::count(b.begin(), b.end(), '\n') >= lines) break; Sleep(10); } unlink(nota.c_str()); return b; };
	const int leak = open("/dev/null", O_RDONLY); // sem CLOEXEC de propósito
	auto run = [](LPCWSTR f, LPCWSTR a = nullptr) { return (INT_PTR)ShellExecuteW(nullptr, L"open", f, a, nullptr, SW_SHOWNORMAL); };
	OK(run(L"https://exemplo.invalid/a?b=1&c=$(id);'x'") > 32);
	const std::string one = got(1);
	OK(one == "1|https://exemplo.invalid/a?b=1&c=$(id);'x'|4\n"); // 0, 1, 2 e o do próprio ls
	close(leak);
	Por(T + L"\\log ç.txt", "x");
	OK(run((T + L"\\log ç.txt").c_str()) > 32 && got(1).find("1|" + t + "/log ç.txt|") == 0);
	OK(run(T.c_str()) > 32 && got(1).find("1|" + t + "|") == 0);
	OK(run((T + L"\\nao existe").c_str()) == 2 && run(L"magnify.exe") == 2 && run(L"-x") <= 32 && run(L"") <= 32);
	script(t + "/meu programa", "printf '%s|%s|%s|%s\\n' \"$#\" \"$1\" \"$2\" \"$PWD\" >> '" + nota + "'");
	OK(run((T + L"\\meu programa").c_str(), L"\"a b\" c") > 32 && got(1) == "2|a b|c|" + t + "\n");
	PIDLIST_ABSOLUTE id = ILCreateFromPathW((T + L"\\log ç.txt").c_str());
	OK(id && SUCCEEDED(SHOpenFolderAndSelectItems(id, 0, nullptr, 0)) && got(1).find("1|" + t + "|") == 0 && !ILCreateFromPathW((T + L"\\nao").c_str())); // sem gerenciador no barramento, abre a pasta
	ILFree(id);
	Sleep(100);
	OK(waitpid(-1, nullptr, WNOHANG) == -1 && errno == ECHILD); // nenhum processo morto ficou para trás
	setenv("PATH", (t + "/nada").c_str(), 1);
	OK(run(L"https://exemplo.invalid/") == 31);
	setenv("PATH", was.c_str(), 1);
}
static int Tema() { DWORD v = 9, n = sizeof v; return RegGetValueW(HKEY_CURRENT_USER, L"", L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &n) ? -1 : (int)v; }
static void Temas()
{
	const std::wstring c = PxCaminhoW(Ajustes());
	OK(Escuro() == -1);
	Por(c + L"\\kdeglobals", "[General]\nColorScheme=BreezeDark\n");
	OK(Escuro() == 1 && Tema() == 0);
	Por(c + L"\\kdeglobals", "[General]\nColorScheme=BreezeLight\n");
	OK(Escuro() == 0 && Tema() == 0); // a resposta guardada vale por 3 segundos
	DeleteFileW((c + L"\\kdeglobals").c_str());
	CreateDirectoryW((c + L"\\gtk-3.0").c_str(), nullptr);
	Por(c + L"\\gtk-3.0\\settings.ini", "[Settings]\ngtk-theme-name=Adwaita-dark\n");
	OK(Escuro() == 1);
	DeleteFileW((c + L"\\gtk-3.0\\settings.ini").c_str());
}

// ---------- rede ----------
static int Req(int port, LPCWSTR verb, LPCWSTR path, const std::string *body, std::wstring head, std::string &out, DWORD fl = 0, LPCWSTR host = L"127.0.0.1", int wait = 2000)
{
	out.clear();
	HINTERNET s = WinHttpOpen(L"BeleroStream", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
	WinHttpSetTimeouts(s, 1000, 1000, 1000, wait);
	HINTERNET c = WinHttpConnect(s, host, (INTERNET_PORT)port, 0), r = WinHttpOpenRequest(c, verb, path, nullptr, nullptr, nullptr, fl);
	const DWORD n = body ? (DWORD)body->size() : 0;
	DWORD code = 0, sz = sizeof code, got = 0;
	if (WinHttpSendRequest(r, head.c_str(), (DWORD)-1, body ? (void *)body->data() : nullptr, n, n, 0) && WinHttpReceiveResponse(r, nullptr)) {
		WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &sz, nullptr);
		char b[4096];
		while (WinHttpReadData(r, b, sizeof b, &got) && got) out.append(b, got);
	} else erro = GetLastError();
	const DWORD e = GetLastError();
	for (HINTERNET h : {s, c, r}) WinHttpCloseHandle(h); // na ordem errada de propósito
	SetLastError(e);
	return (int)code;
}
static void Http(int port, int tls)
{
	std::string o, b = "a=1&b=ç", big(300000, 'x');
	OK(Req(port, L"GET", L"/eco?q=a b%20ç", nullptr, L"Authorization: Bearer mentira\r\nClient-Id: abc\r\n", o) == 200);
	OK(o.find("GET /eco?q=a%20b%20%C3%A7\n") == 0 && o.find("authorization: Bearer mentira\n") != o.npos && o.find("client-id: abc\n") != o.npos && o.find("user-agent: BeleroStream\n") != o.npos && o.find("expect:") == o.npos);
	OK(Req(port, L"POST", L"/eco", &b, L"Content-Type: application/x-www-form-urlencoded\r\n", o) == 200 && o.find("POST /eco\n") == 0 && o.find("content-type: application/x-www-form-urlencoded\n") != o.npos && o.find("\n\na=1&b=ç") != o.npos);
	b = "{\"title\":\"olá 🎮\"}";
	OK(Req(port, L"PATCH", L"/eco", &b, L"Content-Type: application/json\r\n", o) == 200 && o.find("PATCH /eco\n") == 0 && o.find("content-type: application/json\n") != o.npos && o.find("\n\n" + b) != o.npos);
	OK(Req(port, L"DELETE", L"/eco", nullptr, L"", o) == 200 && o.find("DELETE /eco\n") == 0);
	OK(Req(port, L"POST", L"/eco", nullptr, L"", o) == 200 && o.find("content-length: 0\n") != o.npos);
	OK(Req(port, L"POST", L"/eco", &big, L"", o) == 200 && o.size() > big.size());
	OK(Req(port, L"GET", L"/404", nullptr, L"", o) == 404 && o == "nao tem");
	OK(Req(port, L"GET", L"/204", nullptr, L"", o) == 204 && o.empty());
	OK(Req(port, L"GET", L"/vai", nullptr, L"", o) == 200 && o.find("GET /eco\n") == 0);
	OK(Req(port, L"GET", L"/arquivo", nullptr, L"", o) == 0 && o.empty()); // endereço que manda para file://
	OK(Req(port, L"GET", L"/grande", nullptr, L"", o) == 200 && o.size() == 1000000);
	OK(Req(port, L"GET", L"/infinito", nullptr, L"", o) == 0 && GetLastError() == ERROR_DISK_FULL);
	const ULONGLONG t0 = GetTickCount64();
	OK(Req(port, L"GET", L"/lento", nullptr, L"", o) == 0 && GetLastError() == 12002 && GetTickCount64() - t0 < 5000);
	OK(Req(1, L"GET", L"/", nullptr, L"", o) == 0 && GetLastError() == 12029);
	OK(Req(port, L"GET", L"/", nullptr, L"", o, 0, L"nao.existe.invalid") == 0 && GetLastError() == 12007);
	OK(Req(tls, L"GET", L"/eco", nullptr, L"", o, WINHTTP_FLAG_SECURE) == 0 && GetLastError() == 12175); // certificado que ninguém assina
	static std::atomic<bool> nao{false};
	const std::string pt = std::to_string(tls), pa = std::to_string(port);
	OK(!PxTls("127.0.0.1", pt.c_str(), nao)); // o chat também não aceita
	OK(!PxTls("127.0.0.1", pa.c_str(), nao)); // nem um servidor sem criptografia
	// O mesmo certificado, agora aceito só aqui: a conversa segura inteira funciona, e o nome continua sendo conferido.
	static int (*real)(void *);
	static std::string ca;
	ca = std::string(getenv("PX_PASTA")) + "/../c.pem";
	real = C().perform;
	C().perform = [](void *e) { C().set(e, 10065, ca.c_str()); return real(e); };
	b = "{}";
	OK(Req(tls, L"PATCH", L"/eco", &b, L"", o, WINHTTP_FLAG_SECURE) == 200 && o.find("PATCH /eco\n") == 0);
	OK(Req(tls, L"GET", L"/eco", nullptr, L"", o, WINHTTP_FLAG_SECURE, L"localhost") == 0 && GetLastError() == 12175);
	OK(!PxTls("localhost", pt.c_str(), nao));
	for (int k : {1, 70000}) { // o caminho do chat: lê tudo, em pedaços de qualquer tamanho, e avisa quando ainda não há nada
		void *w = PxTls("127.0.0.1", pt.c_str(), nao);
		OK(w);
		if (!w) break;
		std::vector<char> q(k);
		int early = 0; // as primeiras podem voltar antes: o servidor ainda manda avisos dele depois de conectar
		for (; early < 5; early++) {
			const ULONGLONG t = GetTickCount64();
			if (PxTlsGet(w, q.data(), k, 200) != -1) early = 9;
			else if (GetTickCount64() - t >= 150) break;
		}
		OK(early < 5);
		const std::string ask = k > 1 ? "GET /grande HTTP/1.1\r\nHost: a\r\nConnection: close\r\n\r\n" : "GET /eco HTTP/1.1\r\nHost: a\r\nConnection: close\r\n\r\n";
		OK(PxTlsPut(w, ask.data(), (int)ask.size()));
		std::string a;
		int n, none = 0;
		while ((n = PxTlsGet(w, q.data(), k, 200)) != 0 && none < 20) if (n > 0) a.append(q.data(), n); else none++;
		OK(n == 0 && a.find("HTTP/1.1 200") == 0 && (k > 1 ? a.size() > 1000000 && a.substr(a.size() - 1000000) == std::string(1000000, 'g') : a.find("GET /eco\n") != a.npos));
		PxTlsEnd(w);
	}
	{ // pedir para parar no meio da conexão com alguém que nunca responde
		SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
		sockaddr_in at{};
		at.sin_family = AF_INET; at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		socklen_t z = sizeof at;
		OK(!bind(s, (sockaddr *)&at, sizeof at) && !listen(s, 1) && !getsockname(s, (sockaddr *)&at, &z));
		std::thread t([] { Sleep(300); nao = true; });
		const ULONGLONG q = GetTickCount64();
		OK(!PxTls("127.0.0.1", std::to_string(ntohs(at.sin_port)).c_str(), nao) && GetTickCount64() - q < 3000);
		t.join();
		closesocket(s);
	}
	C().perform = real;
	HINTERNET s = WinHttpOpen(L"x", 4, nullptr, nullptr, 0);
	OK(s && !WinHttpConnect(s, L"a.com/b", 80, 0) && !WinHttpOpenRequest(s, L"GET", L"/", nullptr, nullptr, nullptr, 0) && WinHttpCloseHandle(s) && !WinHttpCloseHandle(nullptr));
	std::atomic<int> good{0};
	std::vector<std::thread> v;
	for (int i = 0; i < 8; i++) v.emplace_back([&] { std::string q; if (Req(port, L"GET", L"/eco", nullptr, L"", q) == 200) good++; });
	for (auto &x : v) x.join();
	OK(good == 8);
}
// O mesmo caminho do chat.cpp: conversa em texto puro, com espera curta em cada leitura.
static void Irc(int port)
{
	WSADATA d;
	OK(!WSAStartup(MAKEWORD(2, 2), &d));
	auto go = [&] { addrinfo h{}, *r = nullptr; h.ai_socktype = SOCK_STREAM; SOCKET s = INVALID_SOCKET; if (!getaddrinfo("127.0.0.1", std::to_string(port).c_str(), &h, &r)) { s = socket(r->ai_family, r->ai_socktype, 0); if (connect(s, r->ai_addr, r->ai_addrlen)) { closesocket(s); s = -1; } freeaddrinfo(r); } return s; };
	SOCKET s = go();
	OK(s != INVALID_SOCKET);
	DWORD ms = 200;
	OK(!PxSockOpt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&ms, sizeof ms));
	char b[4096];
	const ULONGLONG t0 = GetTickCount64();
	OK(recv(s, b, sizeof b, 0) < 0 && WSAGetLastError() == WSAETIMEDOUT && GetTickCount64() - t0 >= 150 && GetTickCount64() - t0 < 1000);
	const std::string hi = "NICK justinfan1\r\nJOIN #canal\r\n";
	send(s, hi.c_str(), (int)hi.size(), 0);
	std::string buf;
	for (int i = 0; i < 20 && buf.find('\n') == buf.npos; i++) { const int n = recv(s, b, sizeof b, 0); if (n > 0) buf.append(b, n); }
	OK(buf == ":x!x@x PRIVMSG #canal :olá 🎮\r\n");
	int n = 0;
	for (int i = 0; i < 20 && (n = recv(s, b, sizeof b, 0)) != 0; i++) if (WSAGetLastError() != WSAETIMEDOUT) break;
	OK(n == 0);
	for (int i = 0; i < 3; i++) { send(s, "x", 1, 0); Sleep(20); } // do outro lado já fecharam: não pode derrubar o app
	closesocket(s);

	s = go();
	ms = 0;
	PxSockOpt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&ms, sizeof ms);
	std::atomic<bool> out{false};
	std::thread t([&] { char q; recv(s, &q, 1, 0); out = true; });
	Sleep(100);
	OK(!out);
	closesocket(s); // acorda quem está lendo
	for (int i = 0; i < 100 && !out; i++) Sleep(10);
	OK(out);
	t.join();

	auto tryto = [](LPCWSTR host, LPCWSTR p) { // NetTry, do chat.cpp
		ADDRINFOW h{}, *r = nullptr;
		h.ai_family = AF_INET; h.ai_socktype = SOCK_STREAM;
		if (GetAddrInfoW(host, p, &h, &r) || !r) return -1;
		SOCKET s = socket(r->ai_family, r->ai_socktype, r->ai_protocol);
		u_long nb = 1;
		ioctlsocket(s, FIONBIO, &nb);
		connect(s, r->ai_addr, (int)r->ai_addrlen);
		fd_set w, e;
		FD_ZERO(&w); FD_SET(s, &w); FD_ZERO(&e); FD_SET(s, &e);
		timeval t{1, 0};
		const int ok = PxSelect(nullptr, &w, &e, &t) > 0 && FD_ISSET(s, &w), bad = !!FD_ISSET(s, &e);
		closesocket(s);
		FreeAddrInfoW(r);
		return ok * 2 + bad;
	};
	OK(tryto(L"127.0.0.1", std::to_wstring(port).c_str()) == 2);
	OK(tryto(L"127.0.0.1", L"1") == 1); // recusada: no Windows aparece só em e
	OK(tryto(L"nao.existe.invalid", L"1") == -1);
	MIB_IF_TABLE2 *m = nullptr;
	OK(!GetIfTable2(&m) && m && m->NumEntries >= 1);
	ULONG64 in = 0;
	for (ULONG i = 0; i < m->NumEntries; i++) if (m->Table[i].InterfaceAndOperStatusFlags.HardwareInterface && m->Table[i].OperStatus == IfOperStatusUp) in += m->Table[i].InOctets;
	OK(in > 0);
	FreeMibTable(m);
}
int wWinMain(HINSTANCE, HINSTANCE, PWSTR cmd, int show)
{
	const std::wstring c = cmd;
	if (c == L"trava") { CreateMutexW(nullptr, FALSE, L"TesteAberto"); return GetLastError() == ERROR_ALREADY_EXISTS; }
	if (c == L"morre") { std::thread([] { Sleep(20); TerminateProcess(GetCurrentProcess(), 7); }).detach(); Sleep(INFINITE); }
	if (c == L"barramento") {
		DWORD v = 9, n = sizeof v;
		RegGetValueW(HKEY_CURRENT_USER, L"", L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &n);
		const HRESULT r = SHOpenFolderAndSelectItems(L"\\tmp\\a, ç.txt", 0, nullptr, 0);
		printf("claro=%d escuro=%d mostrar=%d\n", (int)v, Escuro(), (int)r);
		return 0;
	}
	T = _wgetenv(L"PX_PASTA");
	for (auto &q : T) if (q == L'/') q = L'\\';
	std::wstringstream in(c);
	std::wstring what, a, b, i;
	in >> what >> a >> b >> i;
	if (what == L"ouro") { Ouro(PxU8(a.c_str()).c_str()); return 0; }
	OK(show == SW_SHOWNORMAL);
	wchar_t me[1024];
	GetModuleFileNameW(nullptr, me, 1024);
	Texto(); Arquivos(); Inis(); Tarefas(PxCaminho(me).c_str()); Segredos();
	Http(_wtoi(a.c_str()), _wtoi(b.c_str())); Irc(_wtoi(i.c_str()));
	Fora(); Temas();
	printf("%d conferidos, %d falharam\n", feitos, ruins);
	return ruins != 0;
}
