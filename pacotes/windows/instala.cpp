// Instalador do Belero Stream para Windows. Um arquivo só: o programa e, colado no fim dele, o app comprimido.
//   instala.exe                      abre a janela
//   instala.exe /S [/D=pasta]        instala sem perguntar
//   instala.exe /atualiza            o app abre assim: espera ele fechar, atualiza e abre de novo
//   desinstalar.exe [/remover [/S]]  tira o app. Os ajustes e as gravações ficam; a IA da Simone só sai se a pessoa disser sim (com /S, fica)
//   instala.exe /empacota <pasta> <saída.exe>   monta o instalador (só para quem faz o app)
//   instala.exe /en                  em inglês, seja qual for a língua do Windows
// Com /teste não cria atalho nem mexe na lista de programas do Windows ou na IA da Simone.
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <compressapi.h>
#include <dwmapi.h>
#include <algorithm>
#include <emmintrin.h>
#include <objidl.h>
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include "../../src/versao.h"
#pragma comment(lib, "cabinet")
#pragma comment(lib, "bcrypt")
#pragma comment(lib, "dwmapi")
#pragma comment(lib, "gdiplus")
#pragma comment(lib, "shell32")
#pragma comment(lib, "windowscodecs")
#pragma comment(lib, "ole32")
#pragma comment(lib, "user32")
#pragma comment(lib, "gdi32")
#pragma comment(lib, "advapi32")
namespace fs = std::filesystem;
using std::wstring;
using std::string;
typedef unsigned long long u64;
static const char SELO[17] = "BELEROSTREAMPAC1";
static const wchar_t *CHAVE = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\BeleroStream";
struct Fim { u64 pos, tam; unsigned blocos, arqs; u64 total; BYTE hash[32]; char selo[16]; };
static bool en, teste, mudo, quer = true; // quer: o atalho na área de trabalho
static const wchar_t *T(const wchar_t *p, const wchar_t *i) { return en ? i : p; }

static string U8(const wstring &w)
{
	string s(WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr), 0);
	WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], (int)s.size(), nullptr, nullptr);
	return s;
}
static wstring W(const string &s)
{
	wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), 0);
	MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size());
	return w;
}
static wstring Me() { wchar_t p[2048]; GetModuleFileNameW(nullptr, p, 2048); return p; }

struct Soma { // SHA-256
	BCRYPT_ALG_HANDLE a = nullptr; BCRYPT_HASH_HANDLE h = nullptr;
	Soma() { BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, nullptr, 0); BCryptCreateHash(a, &h, nullptr, 0, nullptr, 0, 0); }
	void Mais(const void *p, size_t n) { BCryptHashData(h, (PUCHAR)p, (ULONG)n, 0); }
	void Fecha(BYTE *o) { BCryptFinishHash(h, o, 32, 0); }
	~Soma() { BCryptDestroyHash(h); BCryptCloseAlgorithmProvider(a, 0); }
};

// ---------- montar ----------
// O conteúdo é uma fila só: [tamanho do nome][nome][tamanho][bytes]..., cortada em blocos de 32 MB comprimidos um a um.
static const size_t BLOCO = 32u << 20;
static int Empacota(const fs::path &dir, const fs::path &out)
{
	fs::copy_file(Me(), out, fs::copy_options::overwrite_existing);
	FILE *o = _wfopen(out.c_str(), L"ab");
	if (!o) return 2;
	_fseeki64(o, 0, SEEK_END);
	Fim f{};
	f.pos = _ftelli64(o);
	memcpy(f.selo, SELO, 16);
	std::vector<fs::path> v;
	for (auto &e : fs::recursive_directory_iterator(dir)) if (e.is_regular_file()) v.push_back(e.path());
	// Arquivos parecidos ficam juntos: comprime melhor.
	std::sort(v.begin(), v.end(), [](const fs::path &a, const fs::path &b) { return a.extension() != b.extension() ? a.extension() < b.extension() : a < b; });
	std::vector<std::vector<char>> in(1);
	auto put = [&](const void *p, size_t n) {
		for (const char *c = (const char *)p; n;) {
			if (in.back().size() == BLOCO) in.emplace_back();
			auto &b = in.back();
			const size_t q = std::min(n, BLOCO - b.size());
			b.insert(b.end(), c, c + q);
			c += q; n -= q;
		}
	};
	for (auto &p : v) {
		const string n = U8(fs::relative(p, dir).wstring());
		const unsigned nn = (unsigned)n.size();
		const u64 sz = fs::file_size(p);
		put(&nn, 4); put(n.data(), nn); put(&sz, 8);
		FILE *i = _wfopen(p.c_str(), L"rb");
		if (!i) return 3;
		std::vector<char> b(1 << 20);
		u64 got = 0;
		for (size_t r; (r = fread(b.data(), 1, b.size(), i)) > 0; got += r) put(b.data(), r);
		fclose(i);
		if (got != sz) return 4;
		f.arqs++;
	}
	std::vector<std::vector<char>> z(in.size());
	std::atomic<size_t> next{0};
	std::atomic<bool> bad{false};
	std::vector<std::thread> ts;
	for (int t = 0; t < 6; t++) ts.emplace_back([&] {
		for (size_t i; (i = next++) < in.size();) {
			COMPRESSOR_HANDLE c;
			if (!CreateCompressor(COMPRESS_ALGORITHM_LZMS | COMPRESS_RAW, nullptr, &c)) { bad = true; return; }
			DWORD bs = (DWORD)BLOCO;
			SetCompressorInformation(c, COMPRESS_INFORMATION_CLASS_BLOCK_SIZE, &bs, sizeof bs);
			SIZE_T n = 0;
			z[i].resize(in[i].size() + (1 << 20));
			if (!Compress(c, in[i].data(), in[i].size(), z[i].data(), z[i].size(), &n)) bad = true;
			z[i].resize(n);
			CloseCompressor(c);
		}
	});
	for (auto &t : ts) t.join();
	if (bad) return 5;
	Soma h;
	for (size_t i = 0; i < z.size(); i++) {
		const unsigned k[2] = {(unsigned)in[i].size(), (unsigned)z[i].size()};
		fwrite(k, 4, 2, o); fwrite(z[i].data(), 1, z[i].size(), o);
		h.Mais(k, 8); h.Mais(z[i].data(), z[i].size());
		f.tam += 8 + z[i].size(); f.total += in[i].size(); f.blocos++;
	}
	h.Fecha(f.hash);
	const bool ok = fwrite(&f, sizeof f, 1, o) == 1;
	return fclose(o) || !ok ? 6 : 0;
}

// ---------- instalar ----------
static bool Acha(FILE *i, Fim &f)
{
	return i && !_fseeki64(i, -(long long)sizeof f, SEEK_END) && fread(&f, sizeof f, 1, i) == 1 && !memcmp(f.selo, SELO, 16);
}
static wstring Local(const wchar_t *r) // caminho dentro de %LOCALAPPDATA%; vazio se o Windows não disser onde é
{
	PWSTR p = nullptr;
	SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p);
	wstring s = p ? p + wstring(r) : L"";
	CoTaskMemFree(p);
	return s;
}
static wstring Pasta()
{
	wchar_t b[2048]; DWORD n = sizeof b;
	if (!teste && !RegGetValueW(HKEY_CURRENT_USER, CHAVE, L"InstallLocation", RRF_RT_REG_SZ, nullptr, b, &n) && *b) return b;
	return L"";
}
static bool Aberto() { return !teste && FindWindowW(L"FywStudio", nullptr); }
static const wchar_t *Feche() { return T(L"O Belero Stream está aberto. Feche o app e tente de novo.", L"Belero Stream is open. Close it and try again."); }
struct Trava { // a mesma que o app usa para não abrir duas vezes: com ela na mão, ele não abre no meio da troca
	HANDLE h = nullptr; bool dele = false;
	Trava()
	{
		for (int i = 0; i < 60 && !teste; i++) { // ao fechar, o app some da tela uns segundos antes de terminar: aí espera por ele, até 15 s
			h = CreateMutexW(nullptr, FALSE, L"FywStudioAberto");
			const DWORD q = GetLastError();
			dele = q == ERROR_ALREADY_EXISTS || q == ERROR_ACCESS_DENIED;
			if (!dele || Aberto()) return;
			if (h) CloseHandle(h);
			h = nullptr;
			Sleep(250);
		}
	}
	~Trava() { if (h) CloseHandle(h); }
};
// Só nomes simples, dentro da pasta: nada de "..", unidade ou caminho absoluto.
static bool Seguro(const wstring &n)
{
	if (n.empty() || n[0] == L'\\' || n[0] == L'/' || n.find(L':') != wstring::npos) return false;
	for (auto &p : fs::path(n)) if (p == L"..") return false;
	return true;
}
// Para o Windows, "Qt6Core.dll" e "qt6core.dll" são o mesmo arquivo: um nome que só mudou de maiúscula não é sobra da versão antiga.
struct Ordem { bool operator()(const wstring &a, const wstring &b) const { return _wcsicmp(a.c_str(), b.c_str()) < 0; } };
typedef std::set<wstring, Ordem> Nomes;
static Nomes Lista(const fs::path &d)
{
	Nomes s;
	if (FILE *i = _wfopen((d / L"instalado.txt").c_str(), L"rb")) {
		string t; char b[4096];
		for (size_t n; (n = fread(b, 1, sizeof b, i)) > 0;) t.append(b, n);
		fclose(i);
		for (size_t a = 0, e; (e = t.find('\n', a)) != string::npos; a = e + 1) { wstring n = W(t.substr(a, e - a)); if (!n.empty() && n.back() == L'\r') n.pop_back(); if (Seguro(n)) s.insert(n); }
	}
	return s;
}
static bool Anota(const fs::path &d, const Nomes &v) // grava a lista que Lista() lê
{
	string t;
	for (auto &n : v) t += U8(n) + "\n";
	FILE *l = _wfopen((d / L"instalado.txt").c_str(), L"wb");
	const bool ok = l && fwrite(t.data(), 1, t.size(), l) == t.size();
	return !(l && fclose(l)) && ok;
}
static void TiraVazia(const fs::path &p) // confere antes: RemoveDirectoryW tira um atalho de pasta (junção) mesmo com arquivos do outro lado
{
	std::error_code e;
	if (fs::is_empty(p, e) && !e) RemoveDirectoryW(p.c_str());
}
static std::atomic<int> andou{0}; // de 0 a 1000
static bool Existe(const fs::path &p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static wstring Tira(const fs::path &d, const Nomes &v, bool conta = false) // apaga só o que o instalador pôs, e as pastas que ficarem vazias. Com "conta", insiste e devolve o primeiro que não saiu
{
	std::error_code e;
	std::set<fs::path> dirs;
	wstring preso;
	int i = 0;
	for (auto &n : v) {
		fs::remove(d / n, e);
		for (int t = 0; conta && preso.empty() && Existe(d / n); t++) { if (t == 8) { preso = n; break; } Sleep(150); fs::remove(d / n, e); } // o antivírus às vezes segura um arquivo por um instante
		if (conta) andou = std::max((int)andou, (int)(950ll * ++i / v.size()));
		for (fs::path p = fs::path(n).parent_path(); !p.empty(); p = p.parent_path()) dirs.insert(p);
	}
	for (auto p = dirs.rbegin(); p != dirs.rend(); ++p) TiraVazia(d / *p);
	return preso;
}
// Muda um arquivo de lugar. O antivírus às vezes segura um arquivo por um instante: tenta de novo.
// Se a pessoa levou uma pasta do app para outro disco, o Windows copia e depois apaga. Quando não consegue apagar, ele diz que deu certo e o original fica.
static bool Leva(const fs::path &a, const fs::path &b, DWORD como = 0)
{
	std::error_code e;
	fs::create_directories(b.parent_path(), e);
	for (int i = 0; i < 6; i++) {
		if (MoveFileExW(a.c_str(), b.c_str(), MOVEFILE_COPY_ALLOWED | como)) {
			for (; i < 6 && Existe(a) && !DeleteFileW(a.c_str()); i++) Sleep(150);
			return true;
		}
		const DWORD q = GetLastError();
		if (q != ERROR_SHARING_VIOLATION && q != ERROR_ACCESS_DENIED) return false;
		Sleep(150);
	}
	return false;
}
static const wchar_t *NOVA = L".belero-nova", *VELHA = L".belero-velha"; // pastas de passagem da instalação, dentro da pasta do app
static void Apaga(const fs::path &p) // o remove_all para no primeiro arquivo preso; aqui ele não segura os outros
{
	std::error_code e;
	if (fs::symlink_status(p, e).type() == fs::file_type::directory) for (fs::directory_iterator i(p, e), z; !e && i != z; i.increment(e)) Apaga(i->path());
	fs::remove(p, e);
}
static void Varre(const fs::path &d, const wchar_t *que, Nomes *tinha = nullptr) // tira de "d" o que começa com este nome; "tinha" recebe as listas que estavam lá dentro
{
	std::error_code e;
	std::vector<fs::path> v;
	for (fs::directory_iterator i(d, e), z; !e && i != z; i.increment(e)) if (i->path().filename().wstring().rfind(que, 0) == 0) v.push_back(i->path());
	for (auto &p : v) {
		if (tinha) tinha->merge(Lista(p));
		for (int t = 0; t < 6 && Existe(p); t++) { if (t) Sleep(150); Apaga(p); }
	}
}
static void Atalho(REFKNOWNFOLDERID id, const fs::path &exe, bool cria)
{
	PWSTR p = nullptr;
	if (FAILED(SHGetKnownFolderPath(id, 0, nullptr, &p))) return;
	const wstring l = wstring(p) + L"\\Belero Stream.lnk";
	CoTaskMemFree(p);
	IShellLinkW *s = nullptr; IPersistFile *f = nullptr;
	if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&s)))) return;
	if (SUCCEEDED(s->QueryInterface(IID_PPV_ARGS(&f)))) {
		if (cria) {
			s->SetPath(exe.c_str()); s->SetWorkingDirectory(exe.parent_path().c_str()); s->SetIconLocation(exe.c_str(), 0); s->SetDescription(L"Belero Stream");
			f->Save(l.c_str(), TRUE);
		} else { // só tira o atalho se ele for deste app
			wchar_t t[2048] = L"";
			if (SUCCEEDED(f->Load(l.c_str(), STGM_READ)) && SUCCEEDED(s->GetPath(t, 2048, nullptr, 0)) && !_wcsicmp(t, exe.c_str())) DeleteFileW(l.c_str());
		}
		f->Release();
	}
	s->Release();
}
static void Registra(const fs::path &d, u64 bytes)
{
	HKEY k;
	if (RegCreateKeyExW(HKEY_CURRENT_USER, CHAVE, 0, nullptr, 0, KEY_WRITE, nullptr, &k, nullptr)) return;
	auto s = [&](const wchar_t *n, const wstring &v) { RegSetValueExW(k, n, 0, REG_SZ, (const BYTE *)v.c_str(), (DWORD)(v.size() + 1) * 2); };
	auto n = [&](const wchar_t *c, DWORD v) { RegSetValueExW(k, c, 0, REG_DWORD, (const BYTE *)&v, 4); };
	const wstring q = L"\"" + (d / L"desinstalar.exe").wstring() + L"\"";
	s(L"DisplayName", L"Belero Stream"); s(L"DisplayVersion", W(VERSAO)); s(L"Publisher", L"Fyw");
	s(L"DisplayIcon", (d / L"BeleroStream.exe").wstring()); s(L"InstallLocation", d.wstring());
	s(L"UninstallString", q + L" /remover"); s(L"QuietUninstallString", q + L" /remover /S");
	n(L"EstimatedSize", (DWORD)(bytes >> 10)); n(L"NoModify", 1); n(L"NoRepair", 1);
	RegCloseKey(k);
}
static bool TemAtalho()
{
	PWSTR p = nullptr;
	const bool s = SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &p)) && Existe(wstring(p) + L"\\Belero Stream.lnk");
	CoTaskMemFree(p);
	return s;
}
// Pasta em que dá para instalar sem tocar no que é da pessoa. Se tem a .belero-nova, ela já era do app e a instalação parou no meio.
static bool Livre(const fs::path &d)
{
	std::error_code e;
	return !Existe(d) || fs::is_empty(d, e) || Lista(d).count(L"BeleroStream.exe") || Existe(d / NOVA);
}
// Pasta com outras coisas da pessoa: o app fica numa só dele. Solto na raiz de um disco, nunca.
static wstring Propria(wstring d)
{
	while (!d.empty() && d.back() == L'\\') d.pop_back();
	if (d.empty() || (d.back() != L':' && Livre(d))) return d;
	const wstring b = d + L"\\Belero Stream";
	d = b;
	for (int n = 2; !Livre(d); n++) d = b + L" " + std::to_wstring(n);
	return d;
}
static const wchar_t *Preso() { return T(L"Feche o Belero Stream e tente de novo. Arquivo em uso: ", L"Close Belero Stream and try again. File in use: "); }
// Devolve o texto do erro; vazio quando deu certo.
static wstring Instala(const fs::path &d)
{
	const wchar_t *RUIM = T(L"Este arquivo veio incompleto. Baixe o instalador de novo.", L"This file is incomplete. Download the installer again.");
	FILE *i = _wfopen(Me().c_str(), L"rb");
	struct Shut { FILE *f; ~Shut() { if (f) fclose(f); } } shut{i};
	Fim f;
	if (!Acha(i, f)) return RUIM;
	{ // confere tudo antes de tocar no que já está instalado
		Soma h; BYTE r[32]; std::vector<char> b(1 << 20);
		_fseeki64(i, f.pos, SEEK_SET);
		for (u64 left = f.tam; left;) {
			const size_t n = fread(b.data(), 1, (size_t)std::min<u64>(left, b.size()), i);
			if (!n) return RUIM;
			h.Mais(b.data(), n); left -= n;
		}
		h.Fecha(r);
		if (memcmp(r, f.hash, 32)) return RUIM;
	}
	std::error_code e;
	fs::create_directories(d, e);
	// A sobra de uma instalação interrompida sai antes de medir o espaço. A lista que estiver nela diz o que mais tirar no fim.
	const auto tinha = Lista(d); auto old = tinha;
	Varre(d, NOVA, &old); Varre(d, VELHA, &old);
	if (old != tinha) Anota(d, old); // se esta também não terminar, a próxima ainda sabe o que é do app
	const auto sp = fs::space(d, e);
	if (e) return T(L"Não consegui criar a pasta do app.", L"Couldn’t create the app folder.");
	if (sp.available < f.total + (200ull << 20)) return T(L"Falta espaço no disco. O Belero Stream precisa de 800 MB livres.", L"Not enough disk space. Belero Stream needs 800 MB free.");
	// Tudo é gravado e conferido numa pasta ao lado. O app que já funciona só é tocado no fim, numa troca de nomes que volta atrás se falhar.
	const int ate = tinha.empty() ? 660 : 500; // na barra, gravar vai até aqui e a troca faz o resto: ela leva um terço do tempo numa pasta nova e metade por cima de outra versão
	const fs::path nova = d / NOVA;
	struct Sai { const fs::path &d; ~Sai() { Varre(d, NOVA); } } sai{d};
	Nomes now;
	_fseeki64(i, f.pos, SEEK_SET);
	string head; // pedaço do cabeçalho do próximo arquivo
	u64 left = 0, done = 0; FILE *o = nullptr; bool bad = false;
	auto feed = [&](const char *p, size_t n) {
		done += n;
		while (n && !bad) {
			if (left) {
				const size_t q = (size_t)std::min<u64>(left, n);
				if (fwrite(p, 1, q, o) != q) bad = true;
				p += q; n -= q; left -= q;
				if (!left) { if (fclose(o)) bad = true; o = nullptr; }
				continue;
			}
			head += *p++; n--;
			if (head.size() < 4) continue;
			unsigned nn; memcpy(&nn, head.data(), 4);
			if (nn > 1000) { bad = true; return; }
			if (head.size() < 12 + (size_t)nn) continue;
			const wstring name = W(head.substr(4, nn));
			memcpy(&left, head.data() + 4 + nn, 8);
			head.clear();
			if (!Seguro(name)) { bad = true; return; }
			const fs::path to = nova / name;
			fs::create_directories(to.parent_path(), e);
			o = _wfopen(to.c_str(), L"wb");
			if (!o) { bad = true; return; }
			now.insert(name);
			if (!left) { fclose(o); o = nullptr; }
		}
	};
	DECOMPRESSOR_HANDLE c;
	if (!CreateDecompressor(COMPRESS_ALGORITHM_LZMS | COMPRESS_RAW, nullptr, &c)) return RUIM;
	DWORD bs = (DWORD)BLOCO;
	SetDecompressorInformation(c, COMPRESS_INFORMATION_CLASS_BLOCK_SIZE, &bs, sizeof bs);
	std::vector<char> z, b;
	for (unsigned k = 0; k < f.blocos && !bad; k++) {
		unsigned s[2]; SIZE_T n = 0;
		if (fread(s, 4, 2, i) != 2 || s[0] > BLOCO || s[1] > BLOCO + (1 << 20)) { bad = true; break; }
		z.resize(s[1]); b.resize(s[0]);
		if (fread(z.data(), 1, s[1], i) != s[1] || !Decompress(c, z.data(), s[1], b.data(), s[0], &n) || n != s[0]) { bad = true; break; }
		for (size_t a = 0; a < n && !bad; a += 1 << 20) { feed(b.data() + a, std::min<size_t>(1 << 20, n - a)); andou = (int)(done * ate / f.total); }
	}
	CloseDecompressor(c);
	if (o) fclose(o);
	const wchar_t *GRAVA = T(L"Não consegui gravar os arquivos do app. Tente de novo.", L"Couldn’t write the app files. Try again.");
	if (bad || now.size() != f.arqs) return GRAVA;
	{ // o desinstalador é este mesmo programa, sem o app colado
		FILE *u = _wfopen((nova / L"desinstalar.exe").c_str(), L"wb");
		std::vector<char> m((size_t)f.pos);
		_fseeki64(i, 0, SEEK_SET);
		const bool ok = u && fread(m.data(), 1, m.size(), i) == m.size() && fwrite(m.data(), 1, m.size(), u) == m.size();
		if ((u && fclose(u)) || !ok) return GRAVA;
	}
	now.insert(L"desinstalar.exe"); now.insert(L"instalado.txt");
	if (!Anota(nova, now)) return GRAVA;
	const Trava trava;
	if (Aberto() || trava.dele) return Feche(); // a pessoa abriu o app enquanto os arquivos eram gravados; nada foi trocado ainda
	fs::path velha = d / VELHA;
	for (int q = 2; Existe(velha); q++) velha = d / (VELHA + std::to_wstring(q)); // a de antes ainda está em uso
	std::vector<wstring> foi; wstring preso;
	for (auto &n : now) {
		if (Existe(d / n) && (!Leva(d / n, velha / n) || Existe(d / n))) { preso = n; break; }
		foi.push_back(n);
		if (!Leva(nova / n, d / n)) { preso = n; break; }
		andou = ate + (int)(foi.size() * (990 - ate) / now.size());
	}
	if (!preso.empty()) {
		bool volta = true;
		Nomes mais; // o que não existia antes sai, junto com as pastas criadas para ele
		for (auto &n : foi) {
			// Mudar de lugar dá certo até com um .exe aberto; apagar, não. Se o novo não sair, o antigo tenta entrar por cima dele.
			if (Existe(d / n)) Leva(d / n, nova / n, MOVEFILE_REPLACE_EXISTING);
			if (Existe(velha / n)) volta &= Leva(velha / n, d / n, MOVEFILE_REPLACE_EXISTING); else mais.insert(n);
		}
		Tira(d, mais);
		if (volta) Varre(d, VELHA);
		return Preso() + preso;
	}
	Varre(d, VELHA);
	Nomes gone; // o que a versão anterior tinha e esta não tem mais
	for (auto &n : old) if (!now.count(n)) gone.insert(n);
	Tira(d, gone);
	if (!teste) {
		Atalho(FOLDERID_Desktop, d / L"BeleroStream.exe", quer);
		Atalho(FOLDERID_Programs, d / L"BeleroStream.exe", true);
		Registra(d, f.total);
		SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
	}
	andou = 1000;
	return L"";
}

// ---------- remover ----------
static const wchar_t *PedeFechar() { return T(L"Feche o Belero Stream antes de remover.", L"Close Belero Stream before removing it."); }
static wstring PastaIA() { return Local(L"\\Belero Stream\\simone"); } // a IA que a Simone baixou fica fora da pasta do app
static bool TemIA() { std::error_code e; const fs::path p = PastaIA(); return !teste && Existe(p) && !fs::is_empty(p, e); }
static wstring NaoSaiu(const wstring &p) { return T(L"Não consegui apagar a IA da Simone. Ela ficou nesta pasta:\n", L"Couldn’t delete Simone’s AI. It’s still in this folder:\n") + p; }
static void SaiDepois() { MoveFileExW(Me().c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT); } // a cópia que faz a remoção não consegue apagar a si mesma
// Tira o app. Devolve 0, ou 2 e 3 com o motivo em "diz". Com 0, "diz" só vem se a IA da Simone não saiu.
static int Some(const fs::path &d, bool ia, wstring &diz)
{
	std::error_code e;
	Sleep(900); // o desinstalar.exe da pasta do app acabou de abrir esta cópia: espera ele sair
	const Trava trava; // vale até o fim: ninguém abre o app no meio da remoção
	if (trava.dele && Aberto()) { diz = PedeFechar(); return 3; } // se o app ainda está fechando, a Trava espera: até terminar, ele segura os arquivos
	auto v = Lista(d);
	Varre(d, NOVA, &v); Varre(d, VELHA, &v); // uma troca interrompida deixa nelas a lista da outra versão
	if (v.empty()) { // sem a lista não dá para saber o que é do app
		diz = T(L"Não consegui remover o Belero Stream. Instale de novo e depois remova.", L"Couldn’t remove Belero Stream. Install it again and then remove it.");
		return 2;
	}
	// O desinstalador sai depois do app, e a lista por último: sem os dois não dá para tentar de novo.
	Nomes fica{L"desinstalar.exe", L"instalado.txt"};
	for (auto &n : fica) v.erase(n);
	wstring preso = Tira(d, v, true);
	if (preso.empty()) preso = Tira(d, {L"desinstalar.exe"}, true);
	if (!preso.empty()) { // o app continua na lista de programas do Windows, e aqui fica anotado o que falta tirar
		for (auto &n : v) if (Existe(d / n)) fica.insert(n);
		Anota(d, fica);
		diz = Preso() + preso;
		return 2;
	}
	Tira(d, {L"instalado.txt"});
	TiraVazia(d);
	if (!teste) {
		Atalho(FOLDERID_Desktop, d / L"BeleroStream.exe", false);
		Atalho(FOLDERID_Programs, d / L"BeleroStream.exe", false);
		const fs::path r = Pasta(); // uma cópia velha não tira da lista do Windows a instalação que vale
		if (!Existe(r / L"desinstalar.exe") || fs::equivalent(r, d, e)) RegDeleteTreeW(HKEY_CURRENT_USER, CHAVE);
	}
	if (ia) {
		const fs::path sim = PastaIA();
		Varre(sim, L""); TiraVazia(sim); TiraVazia(sim.parent_path()); // primeiro o que está dentro: vale também para quem levou a pasta para outro disco
		if (Existe(sim)) diz = NaoSaiu(sim);
	}
	andou = 1000;
	return 0;
}
static int Remove(const fs::path &d) // abre uma cópia na pasta temporária, que pergunta e remove: assim o desinstalador também pode ser apagado
{
	if (mudo && Aberto()) return 3;
	wchar_t t[MAX_PATH];
	GetTempPathW(MAX_PATH, t);
	{ // as cópias que sobraram de outras vezes: só arquivos com o nosso nome e um número
		static const wstring nome = L"belero-remover-";
		WIN32_FIND_DATAW f; const HANDLE h = FindFirstFileW((t + nome + L"*.exe").c_str(), &f);
		if (h != INVALID_HANDLE_VALUE) {
			do {
				const wstring n = f.cFileName;
				if (!(f.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) && n.size() > nome.size() + 4 && n.find_first_not_of(L"0123456789", nome.size()) == n.size() - 4) DeleteFileW((t + n).c_str());
			} while (FindNextFileW(h, &f));
			FindClose(h);
		}
	}
	const wstring c = wstring(t) + L"belero-remover-" + std::to_wstring(GetCurrentProcessId()) + L".exe";
	wstring cmd = L"\"" + c + L"\" /remover /filho" + (mudo ? L" /S" : L"") + (teste ? L" /teste" : L"") + (en ? L" /en" : L"") + L" /D=" + d.wstring();
	STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi;
	if (!CopyFileW(Me().c_str(), c.c_str(), FALSE) || !CreateProcessW(c.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, t, &si, &pi)) {
		if (!mudo) MessageBoxW(nullptr, T(L"Não consegui abrir o desinstalador. Tente de novo.", L"Couldn’t open the uninstaller. Try again."), L"Belero Stream", MB_ICONINFORMATION);
		return 2;
	}
	AllowSetForegroundWindow(pi.dwProcessId); // a janela dela pode vir para a frente
	CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
	return 0;
}

// ---------- janela ----------
// Preta, sem a barra do Windows. No alto fica o letreiro de neon do site: um tubo acende por vez conforme a instalação anda (ao remover, apaga).
using namespace Gdiplus;
enum { PRONTO, INDO, FEITO, ERRO };
enum { NADA, VAI, OUTRO, MARCA, MUDA, MINI, FECHA, PECAS }; // o que dá para apertar, na ordem do Tab
static const float LARG = 800, ALT = 560, PAREDE = 300, SUB = 334, PE = 498; // medidas em 100% de escala: a janela, a altura da parede de tijolo e onde começam a explicação e o rodapé
static const int TUBOS = 13; // o B em lança e as 12 letras
static const Color BRANCO(255, 244, 245, 244), SUAVE(255, 197, 203, 198), FRACO(255, 138, 145, 139), VERDE(255, 192, 255, 44), LIMAO(255, 226, 255, 160), ESCURO(255, 11, 15, 0);
struct Peca { int id; RectF r; };
struct Frases { wstring a, b, sub, vai, outro; }; // o título em duas linhas, a explicação e os botões
static HWND wnd; static int fase = PRONTO, quente, preso, foco, cod; static float k = 1, visto, toque[PECAS], luz[TUBOS], fimSub;
static bool tira, temIA, levaIA, atual, fixa, calmo, teclado, acabou, quadrada; // calmo: a pessoa desligou as animações do Windows
static HANDLE abrindo; static int espera; // o app que está abrindo, e há quanto tempo
static wstring erro, dir; static std::vector<Peca> pecas; static Frases frases; static RectF caminho;

static const void *Recurso(int id, DWORD &z) { HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA); z = SizeofResource(nullptr, r); return LockResource(LoadResource(nullptr, r)); }
static double Agora() { LARGE_INTEGER t, f; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f); return t.QuadPart * 1000. / f.QuadPart; }
static Color Mistura(Color a, Color b, float v) { auto m = [v](BYTE x, BYTE y) { return (BYTE)(x + (y - x) * v + .5f); }; return Color(m(a.GetA(), b.GetA()), m(a.GetR(), b.GetR()), m(a.GetG(), b.GetG()), m(a.GetB(), b.GetB())); }

// Letras: a Google Sans vai dentro do instalador
static FontFamily *letra[2]; // normal e forte
struct Letra : Font { Letra(float px, bool forte) : Font(letra[forte], px, letra[forte]->IsStyleAvailable(FontStyleRegular) ? FontStyleRegular : FontStyleBold, UnitPixel) {} };
struct Jeito : StringFormat {
	Jeito(bool linha, StringAlignment lado = StringAlignmentCenter) : StringFormat(StringFormat::GenericTypographic())
	{
		SetFormatFlags(linha ? StringFormatFlagsNoWrap : 0); SetAlignment(lado); SetLineAlignment(linha ? StringAlignmentCenter : StringAlignmentNear); SetTrimming(linha ? StringTrimmingEllipsisPath : StringTrimmingWord);
	}
};
static void AbreLetras()
{
	auto *f = new PrivateFontCollection;
	for (int id : {10, 11}) { DWORD z; const void *p = Recurso(id, z); f->AddMemoryFont(p, z); }
	auto *a = new FontFamily[4]; int n = 0;
	f->GetFamilies(4, a, &n);
	for (int i = 0; i < n; i++) { wchar_t m[LF_FACESIZE]; a[i].GetFamilyName(m); letra[!!wcsstr(m, L"Semi")] = &a[i]; }
	for (int i : {0, 1}) if (!letra[i]) letra[i] = &a[0];
}
static RectF Mede(const wstring &t, float px, bool forte, float larg = 0) // sem largura: numa linha só
{
	static Graphics *g = new Graphics(new Bitmap(1, 1));
	g->SetTextRenderingHint(TextRenderingHintAntiAlias);
	const Letra f(px, forte); const Jeito j(!larg); RectF r;
	g->MeasureString(t.c_str(), -1, &f, RectF(0, 0, larg ? larg : 5000, 5000), &j, &r);
	return r;
}
static void Texto(Graphics &g, const wstring &t, float px, bool forte, RectF r, Color c, StringAlignment lado = StringAlignmentCenter, bool linha = true)
{
	const Letra f(px, forte); const Jeito j(linha, lado); const SolidBrush b(c);
	g.DrawString(t.c_str(), -1, &f, r, &j, &b);
}

static Frases Textos()
{
	const wstring fica = T(L"Os seus ajustes e as suas gravações continuam guardados.", L"Your settings and recordings will be kept.");
	if (fase == ERRO) return {T(L"Não deu certo", L"That didn’t work"), T(L"desta vez", L"this time"), erro, T(L"Tentar de novo", L"Try again"), T(L"Fechar", L"Close")};
	if (tira) switch (fase) {
		case INDO: return {T(L"Removendo", L"Removing"), L"", T(L"Só um instante.", L"Just a moment.")};
		case FEITO: return {T(L"O Belero Stream", L"Belero Stream"), T(L"foi removido", L"was removed"), !erro.empty() ? erro : en ? L"Your settings and recordings were kept." : fica, T(L"Fechar", L"Close")};
		default: return {T(L"Remover o Belero Stream", L"Remove Belero Stream"), T(L"deste PC?", L"from this PC?"), fica, T(L"Remover", L"Remove"), T(L"Cancelar", L"Cancel")};
	}
	if (fase == INDO) return {atual ? T(L"Atualizando", L"Updating") : T(L"Instalando", L"Installing"), L"", T(L"Costuma levar menos de um minuto.", L"This usually takes less than a minute.")};
	if (fase == FEITO) return {T(L"Tudo pronto", L"All set"), T(L"para a sua live", L"for your stream"), T(L"O Belero Stream já está no seu PC.", L"Belero Stream is on your PC."), abrindo ? T(L"Abrindo…", L"Opening…") : T(L"Abrir o Belero Stream", L"Open Belero Stream")};
	return {T(L"Sua próxima live", L"Your next stream"), T(L"começa aqui", L"starts here"), atual ? fica : T(L"Instale grátis, abra e entre ao vivo.", L"Install it for free, open it and go live."), atual ? T(L"Atualizar", L"Update") : T(L"Instalar", L"Install")};
}
static const wchar_t *NaMarca() { return tira ? T(L"Apagar também a IA da Simone, que ocupa até 3,6 GB", L"Delete Simone’s AI too. It uses up to 3.6 GB") : T(L"Atalho na área de trabalho", L"Desktop shortcut"); }
static void Monta() // escolhe as frases da fase e põe cada peça no lugar
{
	frases = Textos(); pecas.clear();
	fimSub = SUB + Mede(frases.sub, 16, false, 560).Height;
	if (!frases.vai.empty()) { // os botões têm sempre o mesmo tamanho
		const bool dois = !frases.outro.empty();
		const float w = max(dois ? 208.f : 248.f, max(Mede(frases.vai, 18, true).Width, Mede(frases.outro, 18, true).Width) + 80), y = fimSub + 26;
		pecas.push_back({VAI, RectF(dois ? LARG / 2 - 6 - w : (LARG - w) / 2, y, w, 56)});
		if (dois) pecas.push_back({OUTRO, RectF(LARG / 2 + 6, y, w, 56)});
	}
	if (fase == PRONTO && (!tira || temIA)) { const float w = Mede(NaMarca(), 14, false).Width + 48; pecas.push_back({MARCA, RectF(tira || fixa ? (LARG - w) / 2 : 22, PE, w, 36)}); }
	if (!tira && !fixa && (fase == PRONTO || fase == ERRO)) {
		const float b = Mede(T(L"Mudar", L"Change"), 14, true).Width + 32, w = min(Mede(dir, 14, false).Width + 2, 330.f), x = fase == ERRO ? (LARG + w - b + 40) / 2 : LARG - 30 - b;
		pecas.push_back({MUDA, RectF(x, PE + 1, b, 34)}); caminho = RectF(x - 12 - w, PE, w, 36);
	}
	pecas.push_back({MINI, RectF(LARG - 91, 14, 36, 36)});
	if (fase != INDO) pecas.push_back({FECHA, RectF(LARG - 53, 14, 36, 36)}); // no meio da instalação, espera terminar
}

// O letreiro foi desenhado antes, com 0, 1, 2... 13 tubos acesos. Somando as diferenças pela luz de cada tubo, qualquer um pode piscar sozinho.
static std::vector<BYTE> parede[TUBOS + 1]; static int largP, altP;
static void Carrega(int w, int h)
{
	if (largP == w && altP == h) return;
	largP = w; altP = h;
	std::vector<std::thread> v; // todos ao mesmo tempo: um depois do outro, a janela demoraria a abrir
	for (int i = 0; i <= TUBOS; i++) v.emplace_back([=] {
		CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		{
			using namespace Microsoft::WRL; ComPtr<IWICImagingFactory> f; ComPtr<IWICStream> s; ComPtr<IWICBitmapDecoder> d; ComPtr<IWICBitmapFrameDecode> q; ComPtr<IWICBitmapScaler> e; ComPtr<IWICFormatConverter> c;
			DWORD z; const void *p = Recurso(100 + i, z);
			parede[i].assign((size_t)w * h * 4, 0);
			if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) && SUCCEEDED(f->CreateStream(&s)) && SUCCEEDED(s->InitializeFromMemory((BYTE *)p, z))
				&& SUCCEEDED(f->CreateDecoderFromStream(s.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &q))
				&& SUCCEEDED(f->CreateBitmapScaler(&e)) && SUCCEEDED(e->Initialize(q.Get(), w, h, WICBitmapInterpolationModeHighQualityCubic))
				&& SUCCEEDED(f->CreateFormatConverter(&c)) && SUCCEEDED(c->Initialize(e.Get(), GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)))
				c->CopyPixels(nullptr, w * 4, (UINT)parede[i].size(), parede[i].data());
		}
		CoUninitialize();
	});
	for (auto &t : v) t.join();
}
static void Letreiro(BYTE *px)
{
	int peso[TUBOS + 1], antes = 64;
	for (int i = 0; i <= TUBOS; i++) { const int v = i < TUBOS ? (int)lroundf(64 * luz[i]) : 0; peso[i] = antes - v; antes = v; }
	const int n = largP * 4, m = n + 7 & ~7;
	std::vector<short> soma(m); std::vector<BYTE> sai(m);
	const __m128i zero = _mm_setzero_si128(), meio = _mm_set1_epi16(32), cheio = _mm_set1_epi32(0xFF000000);
	for (int y = 0; y < altP; y++) {
		std::fill(soma.begin(), soma.end(), (short)0);
		for (int i = 0; i <= TUBOS; i++) if (peso[i]) {
			const BYTE *s = &parede[i][(size_t)y * n]; const __m128i p = _mm_set1_epi16((short)peso[i]);
			for (int x = 0; x < n; x += 8) { // a linha tem 4 bytes por ponto: com largura ímpar, os últimos 4 são lidos sozinhos
				const __m128i v = x + 8 <= n ? _mm_loadl_epi64((const __m128i *)(s + x)) : _mm_cvtsi32_si128(*(const int *)(s + x)), a = _mm_loadu_si128((const __m128i *)&soma[x]);
				_mm_storeu_si128((__m128i *)&soma[x], _mm_add_epi16(a, _mm_mullo_epi16(_mm_unpacklo_epi8(v, zero), p)));
			}
		}
		for (int x = 0; x < m; x += 8) { const __m128i a = _mm_srai_epi16(_mm_add_epi16(_mm_loadu_si128((const __m128i *)&soma[x]), meio), 6); _mm_storel_epi64((__m128i *)&sai[x], _mm_or_si128(_mm_packus_epi16(a, a), cheio)); }
		memcpy(px + (size_t)y * n, sai.data(), n);
	}
}

// Desenho
static RectF Certo(RectF r) { auto p = [](float v) { return roundf(v * k) / k; }; const float x = p(r.X), y = p(r.Y); return RectF(x, y, p(r.GetRight()) - x, p(r.GetBottom()) - y); } // encosta nos pontos da tela: a borda sai nítida
struct Forma : GraphicsPath { // retângulo de cantos redondos
	Forma(RectF r, float raio = 999)
	{
		const float d = min(raio * 2, min(r.Width, r.Height)), x = r.GetRight() - d, y = r.GetBottom() - d;
		AddArc(r.X, r.Y, d, d, 180, 90); AddArc(x, r.Y, d, d, 270, 90); AddArc(x, y, d, d, 0, 90); AddArc(r.X, y, d, d, 90, 90); CloseFigure();
	}
};
static void Anel(Graphics &g, int id, RectF r, float raio = 999) { if (teclado && foco == id) { r.Inflate(4, 4); const Forma f(Certo(r), raio + 4); const Pen p(BRANCO, 2); g.DrawPath(&p, &f); } } // onde o teclado está
static void Bola(Graphics &g, const GraphicsPath *onde, PointF c, float rx, float ry, Color cor, float borda) // um disco de cor; "borda" é quanto dele já é transparência
{
	if (rx < 1 || ry < 1) return;
	GraphicsPath p; p.AddEllipse(c.X - rx, c.Y - ry, rx * 2, ry * 2);
	PathGradientBrush b(&p); Color fora(0, cor.GetR(), cor.GetG(), cor.GetB()); int n = 1;
	b.SetCenterPoint(c); b.SetCenterColor(cor); b.SetSurroundColors(&fora, &n); b.SetFocusScales(1 - borda, 1 - borda); b.SetWrapMode(WrapModeClamp);
	g.FillPath(&b, onde ? onde : &p);
}
static void Botao(Graphics &g, const Peca &p, const wstring &t, bool verde, float px = 18)
{
	const float h = toque[p.id], s = preso == p.id && quente == p.id ? .97f : 1 + .025f * h, sobe = 1 - powf(1 - h, 1.6f); const PointF c(p.r.X + p.r.Width / 2, p.r.Y + p.r.Height / 2); const bool grande = p.r.Height > 40;
	const GraphicsState antes = g.Save();
	g.TranslateTransform(c.X, c.Y - (grande ? 3 : 1) * h); g.ScaleTransform(s, s); g.TranslateTransform(-c.X, -c.Y);
	if (grande && h > 0) Bola(g, nullptr, PointF(c.X, c.Y + 16), p.r.Width * .6f, 52, Color((BYTE)(72 * h), 192, 255, 44), 1);
	const Forma f(Certo(p.r));
	if (verde) { const SolidBrush b(VERDE); g.FillPath(&b, &f); }
	else { // vidro escuro, com a luz na borda de cima
		RectF d = Certo(p.r); d.Inflate(-.5f, -.5f); const Forma fio(d);
		const LinearGradientBrush b(RectF(p.r.X, p.r.Y - 1, p.r.Width, p.r.Height + 2), Color(255, 44, 48, 45), Color(255, 24, 27, 25), LinearGradientModeVertical), l(RectF(p.r.X, p.r.Y - 1, p.r.Width, p.r.Height + 2), Color(110, 255, 255, 255), Color(34, 255, 255, 255), LinearGradientModeVertical); const Pen q(&l, 1);
		g.FillPath(&b, &f); g.DrawPath(&q, &fio);
	}
	const float raio = p.r.Width * .6f * (.2f + .8f * sobe), desce = p.r.Width * 1.3f * (1 - sobe);
	if (h > 0) Bola(g, &f, PointF(c.X, c.Y + desce), raio, raio, verde ? LIMAO : VERDE, 2 / raio); // a cor sobe de dentro do botão, como no site
	if (verde || h <= 0) Texto(g, t, px, true, p.r, verde ? ESCURO : BRANCO);
	else { // no vidro, a letra fica preta só onde o verde já chegou
		GraphicsPath onde; onde.AddEllipse(c.X - raio, c.Y + desce - raio, raio * 2, raio * 2);
		g.SetClip(&onde, CombineModeExclude); Texto(g, t, px, true, p.r, BRANCO);
		g.SetClip(&onde, CombineModeReplace); Texto(g, t, px, true, p.r, ESCURO); g.ResetClip();
	}
	Anel(g, p.id, p.r);
	g.Restore(antes);
}
static void Marca(Graphics &g, const Peca &p, bool sim)
{
	const float h = toque[p.id]; const RectF c = Certo(RectF(p.r.X + 8, p.r.Y + 8, 20, 20));
	if (sim) {
		const Forma f(c, 6); const SolidBrush b(Mistura(VERDE, LIMAO, h)); g.FillPath(&b, &f);
		Pen q(ESCURO, 2.4f); q.SetStartCap(LineCapRound); q.SetEndCap(LineCapRound); q.SetLineJoin(LineJoinRound);
		const PointF v[] = {{c.X + 5.2f, c.Y + 10.4f}, {c.X + 8.7f, c.Y + 13.9f}, {c.X + 14.8f, c.Y + 6.6f}}; g.DrawLines(&q, v, 3);
	} else { RectF d = c; d.Inflate(-.75f, -.75f); const Forma f(d, 5.4f); const Pen q(Mistura(FRACO, BRANCO, h), 1.5f); g.DrawPath(&q, &f); }
	Texto(g, NaMarca(), 14, false, RectF(p.r.X + 38, p.r.Y, p.r.Width, p.r.Height), Mistura(SUAVE, BRANCO, h), StringAlignmentNear);
	Anel(g, p.id, p.r, 10);
}
static void Pinta(BYTE *px, int w, int h) // 4 bytes por ponto, de cima para baixo
{
	std::fill((DWORD *)px, (DWORD *)px + (size_t)w * h, 0xFF000000);
	Carrega(w, min(h, (int)lroundf(PAREDE * k))); Letreiro(px);
	Bitmap b(w, h, w * 4, PixelFormat32bppPARGB, px); Graphics g(&b);
	g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform(k, k);
	Texto(g, wstring(T(L"Versão ", L"Version ")) + W(VERSAO), 13, false, RectF(30, 14, 200, 36), FRACO, StringAlignmentNear);
	Texto(g, frases.a, 38, true, RectF(20, 230, LARG - 40, 46), BRANCO);
	const RectF l2(20, 274, LARG - 40, 46);
	if (fase == INDO) { // cada algarismo na sua casa, para o número não dançar
		const wstring n = std::to_wstring((int)(visto * 100 + .5f)) + L"%"; const float casa = Mede(L"4", 38, true).Width, pc = Mede(L"%", 38, true).Width; float x = (LARG - casa * (n.size() - 1) - pc) / 2;
		if (n.size() > 3) Texto(g, n, 38, true, l2, VERDE);
		else for (wchar_t c : n) { const float q = c == L'%' ? pc : casa; Texto(g, wstring(1, c), 38, true, RectF(x - 20, l2.Y, q + 40, l2.Height), VERDE); x += q; }
		const RectF t = Certo(RectF((LARG - 360) / 2, fimSub + 50, 360, 6)); RectF v = t; v.Width = max(t.Height, t.Width * visto);
		const Forma f(t), e(v); const SolidBrush a(Color(255, 38, 42, 39)), c(VERDE); g.FillPath(&a, &f); g.FillPath(&c, &e);
		if (!tira) Texto(g, T(L"Programa livre, com licença GPL 3. O motor é o do OBS Studio.", L"Free software, GPL 3 license. Runs on the OBS Studio engine."), 13, false, RectF(20, PE, LARG - 40, 36), FRACO);
	} else Texto(g, frases.b, 38, true, l2, VERDE);
	Texto(g, frases.sub, 16, false, RectF((LARG - 560) / 2, SUB, 560, fimSub - SUB + 4), SUAVE, StringAlignmentCenter, false);
	const Color apagado(255, 60, 64, 61);
	for (auto &p : pecas) switch (p.id) {
	case VAI: Botao(g, p, frases.vai, true); break;
	case OUTRO: Botao(g, p, frases.outro, false); break;
	case MARCA: Marca(g, p, tira ? levaIA : quer); break;
	case MUDA: Texto(g, dir, 14, false, caminho, SUAVE, StringAlignmentFar); Botao(g, p, T(L"Mudar", L"Change"), false, 14); break;
	case MINI: case FECHA: { const Forma f(Certo(p.r)); const SolidBrush s(Color((BYTE)(34 * toque[p.id]), 255, 255, 255)); g.FillPath(&s, &f); Anel(g, p.id, p.r); }
	}
	Pen q(Mistura(FRACO, BRANCO, toque[MINI]), 1.4f); q.SetStartCap(LineCapRound); q.SetEndCap(LineCapRound); // minimizar e fechar
	const float y = 32, x = LARG - 73, z = LARG - 35; g.DrawLine(&q, x - 5, y, x + 5, y);
	q.SetColor(fase == INDO ? apagado : Mistura(FRACO, BRANCO, toque[FECHA])); g.DrawLine(&q, z - 4.6f, y - 4.6f, z + 4.6f, y + 4.6f); g.DrawLine(&q, z - 4.6f, y + 4.6f, z + 4.6f, y - 4.6f);
	if (quadrada) { const Pen p(Color(255, 38, 42, 39), 1 / k); g.DrawRectangle(&p, .5f / k, .5f / k, (w - 1) / k, (h - 1) / k); }
}

// Movimento
static struct { bool aceso; double t; } tubo[TUBOS]; static int pisca = -1, ritmo; static double piscaT, t0; // t0: quando a fase começou
static void Liga(int i, bool a, double t) { if (tubo[i].aceso != a) { tubo[i].aceso = a; tubo[i].t = t; } }
static float Luz(int i, double t) // ao acender, a mesma piscada do site; ao apagar, some em 180 ms
{
	const double d = t - tubo[i].t;
	if (calmo) return tubo[i].aceso;
	if (!tubo[i].aceso) return d < 0 ? 1.f : (float)max(0., 1 - d / 180);
	const float v = d < 0 ? 0 : d < 50 ? .9f : d < 110 ? .12f : d < 180 ? 1.f : d < 230 ? .45f : 1.f; const double q = t - piscaT;
	return i == pisca ? v * (q < 70 ? .3f : q < 140 ? 1.f : q < 200 ? .5f : 1.f) : v;
}
static void Ritmo(int ms) { if (ms == ritmo) return; ritmo = ms; if (ms) SetTimer(wnd, 1, ms, nullptr); else KillTimer(wnd, 1); }
static void Pisca(int i) { if (!calmo && tubo[i].aceso) { pisca = i; piscaT = Agora(); Ritmo(15); } }
static bool sozinho; static int esperou; // aberto pelo próprio app: espera ele fechar, atualiza e abre de novo
static void Abre();
static ITaskbarList3 *barra; // o andamento também aparece no ícone da barra de tarefas
static void Muda(int f)
{
	const double t = t0 = Agora();
	fase = f; quente = preso = 0; foco = tira && f == PRONTO ? OUTRO : VAI;
	for (int i = 0; i < TUBOS; i++) switch (f) {
	case PRONTO: Liga(i, true, tira ? 0 : t + 250 + (i ? 300 + i * 85 : 0)); break; // abre acendendo, como no site
	case INDO: if (!tira) Liga(i, false, t); break;
	case ERRO: Liga(i, tira || !i, t + (tira ? i * 85 : 0)); // só o B fica aceso; se não deu para remover, volta tudo
	}
	if (barra) barra->SetProgressState(wnd, f == INDO ? TBPF_NORMAL : f == ERRO ? TBPF_ERROR : TBPF_NOPROGRESS);
	if (wnd && f > INDO && GetForegroundWindow() != wnd) { FLASHWINFO q{sizeof q, wnd, FLASHW_TRAY | FLASHW_TIMERNOFG}; FlashWindowEx(&q); }
	Monta(); Ritmo(15);
}
static void Passo() // um quadro
{
	static double antes; const double t = Agora(); const float q = calmo ? 1 : 1 - expf(-(float)min(50., t - antes) / 80); antes = t;
	bool anda = fase == INDO, parado = true;
	for (int i = 1; i < PECAS; i++) { const float a = quente == i; if (fabsf(a - toque[i]) < .005f) toque[i] = a; else { toque[i] += (a - toque[i]) * q; anda = true; } }
	if (fase == INDO) {
		const float a = andou / 1000.f; const int n = (int)(visto * 100);
		visto = a >= 1 && visto > .995f ? 1 : visto + (a - visto) * q;
		if (barra && (int)(visto * 100) != n) barra->SetProgressValue(wnd, (int)(visto * 100), 100);
		if (calmo || t - t0 > 350) for (int i = 0; i < TUBOS; i++) if (visto * 12.5f >= i) Liga(tira ? TUBOS - 1 - i : i, !tira, t);
	}
	if (pisca >= 0 && t - piscaT > 200) pisca = -1;
	for (int i = 0; i < TUBOS; i++) { luz[i] = Luz(i, t); if (!calmo && t - tubo[i].t < 240) parado = false; }
	if (acabou && (cod ? t - t0 > 700 : visto >= 1 && parado && tubo[0].aceso != tira)) { acabou = false; Muda(cod ? ERRO : FEITO); if (sozinho && !cod) { sozinho = false; Abre(); } return Passo(); }
	InvalidateRect(wnd, nullptr, FALSE);
	Ritmo(anda || !parado || pisca >= 0 ? 15 : calmo ? 0 : 5200); // parado, só acorda para uma piscada de vez em quando
}
static void Comeca()
{
	if (!barra) CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&barra));
	if (Aberto()) { erro = tira ? PedeFechar() : Feche(); cod = 3; Muda(ERRO); return Pisca(0); }
	andou = 0; visto = 0; acabou = false; erro.clear(); Muda(INDO);
	std::thread([] {
		CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		auto *e = new wstring; int c;
		if (tira) c = Some(dir, levaIA, *e); else { *e = Instala(dir); c = !e->empty(); }
		CoUninitialize(); PostMessageW(wnd, WM_APP, c, (LPARAM)e);
	}).detach();
}
static void Escolhe()
{
	IFileOpenDialog *d = nullptr; IShellItem *i = nullptr; PWSTR p = nullptr;
	if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return;
	d->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST); d->SetTitle(T(L"Onde instalar o Belero Stream", L"Where to install Belero Stream"));
	if (SUCCEEDED(d->Show(wnd)) && SUCCEEDED(d->GetResult(&i)) && SUCCEEDED(i->GetDisplayName(SIGDN_FILESYSPATH, &p))) { dir = Propria(p); atual = Lista(dir).count(L"BeleroStream.exe"); Monta(); }
	CoTaskMemFree(p); if (i) i->Release(); d->Release();
}
// O app leva uns segundos para aparecer. Se esta janela saísse antes, outro programa tomaria a frente e ele abriria atrás.
static void Abre()
{
	const wstring exe = dir + L"\\BeleroStream.exe"; SHELLEXECUTEINFOW s{sizeof s};
	s.fMask = SEE_MASK_NOCLOSEPROCESS; s.hwnd = wnd; s.lpFile = exe.c_str(); s.lpDirectory = dir.c_str(); s.nShow = SW_SHOWNORMAL;
	if (!ShellExecuteExW(&s) || !s.hProcess) { DestroyWindow(wnd); return; }
	abrindo = s.hProcess; espera = 0;
	AllowSetForegroundWindow(GetProcessId(abrindo));
	SetTimer(wnd, 2, 100, nullptr); Monta(); Ritmo(15);
}
static void Abriu()
{
	const HWND a = FindWindowW(L"FywStudio", nullptr); DWORD tapada = 0;
	if (a) DwmGetWindowAttribute(a, DWMWA_CLOAKED, &tapada, sizeof tapada);
	const bool sim = a && IsWindowVisible(a) && !tapada;
	if (!sim && ++espera < 300 && WaitForSingleObject(abrindo, 0) == WAIT_TIMEOUT) return;
	KillTimer(wnd, 2);
	if (sim) SetForegroundWindow(a);
	DestroyWindow(wnd);
}
static void Aperta(int id)
{
	if (abrindo && id == VAI) return;
	if (std::none_of(pecas.begin(), pecas.end(), [id](const Peca &p) { return p.id == id; })) return;
	switch (id) {
	case VAI:
		if (fase != FEITO) return Comeca();
		if (!tira) return Abre();
		DestroyWindow(wnd); return;
	case OUTRO: case FECHA: PostMessageW(wnd, WM_CLOSE, 0, 0); return;
	case MARCA: { bool &m = tira ? levaIA : quer; m = !m; break; }
	case MUDA: Escolhe(); break;
	case MINI: ShowWindow(wnd, SW_MINIMIZE);
	}
	Ritmo(15);
}
static int Sob(LPARAM l) { const float x = ((short)LOWORD(l) + .5f) / k, y = ((short)HIWORD(l) + .5f) / k; for (auto &p : pecas) if (p.r.Contains(x, y)) return p.id; return NADA; } // o que está debaixo do mouse
static SIZE Tamanho(UINT dpi, HMONITOR m) // em tela pequena a janela encolhe inteira, para nada ficar de fora
{
	MONITORINFO i{sizeof i}; GetMonitorInfoW(m, &i);
	const float s = min(dpi / 96.f, min((i.rcWork.right - i.rcWork.left - 24) / LARG, (i.rcWork.bottom - i.rcWork.top - 24) / ALT));
	return {lroundf(LARG * s), lroundf(ALT * s)};
}
static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	switch (m) {
	// sem a barra e a moldura do Windows: a janela inteira é do desenho, e a sombra e as animações continuam as do Windows
	case WM_NCCALCSIZE: return 0;
	case WM_NCACTIVATE: return DefWindowProcW(h, m, w, -1);
	case 0xAE: case 0xAF: return 0; // WM_NCUAHDRAWCAPTION e WM_NCUAHDRAWFRAME: o tema tentaria desenhar a barra por cima
	case WM_NCHITTEST: { POINT p{(short)LOWORD(l), (short)HIWORD(l)}; ScreenToClient(h, &p); return Sob(MAKELPARAM(p.x, p.y)) ? HTCLIENT : HTCAPTION; } // arrasta por qualquer lugar vazio
	case WM_ERASEBKGND: return 1;
	case WM_PRINTCLIENT: case WM_PAINT: {
		PAINTSTRUCT p; HDC dc = m == WM_PAINT ? BeginPaint(h, &p) : (HDC)w; RECT r; GetClientRect(h, &r);
		if (r.right > 0 && r.bottom > 0) {
			static HDC mem = CreateCompatibleDC(nullptr); static HBITMAP bmp; static void *px; static SIZE t;
			if (t.cx != r.right || t.cy != r.bottom) {
				t = {r.right, r.bottom}; BITMAPINFO i{}; i.bmiHeader = {sizeof i.bmiHeader, r.right, -r.bottom, 1, 32, BI_RGB};
				HBITMAP n = CreateDIBSection(nullptr, &i, DIB_RGB_COLORS, &px, nullptr, 0); SelectObject(mem, n); if (bmp) DeleteObject(bmp); bmp = n;
			}
			if (bmp) { GdiFlush(); Pinta((BYTE *)px, r.right, r.bottom); BitBlt(dc, 0, 0, r.right, r.bottom, mem, 0, 0, SRCCOPY); }
		}
		if (m == WM_PAINT) EndPaint(h, &p);
		return 0;
	}
	case WM_SIZE: if (w != SIZE_MINIMIZED && LOWORD(l)) { k = LOWORD(l) / LARG; InvalidateRect(h, nullptr, FALSE); } return 0;
	case WM_GETDPISCALEDSIZE: *(SIZE *)l = Tamanho((UINT)w, MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST)); return TRUE;
	case WM_DPICHANGED: { const RECT &r = *(RECT *)l; SetWindowPos(h, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
	case WM_EXITSIZEMOVE: { // foi para um monitor menor com a mesma escala: encolhe no lugar
		const SIZE t = Tamanho(GetDpiForWindow(h), MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST)); RECT r; GetWindowRect(h, &r);
		if (t.cx != r.right - r.left) SetWindowPos(h, nullptr, r.left + (r.right - r.left - t.cx) / 2, r.top, t.cx, t.cy, SWP_NOZORDER | SWP_NOACTIVATE);
		return 0;
	}
	case WM_SETTINGCHANGE: {
		BOOL a = TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &a, 0); calmo = !a;
#ifdef FOTOS
		if (wcsstr(GetCommandLineW(), L" /calmo")) calmo = true;
#endif
		Ritmo(15); return 0;
	}
#ifdef FOTOS // faz de conta que a janela foi para um monitor com outra escala
	case WM_APP + 9: { SIZE t; SendMessageW(h, WM_GETDPISCALEDSIZE, w, (LPARAM)&t); RECT r; GetWindowRect(h, &r); r.right = r.left + t.cx; r.bottom = r.top + t.cy; return SendMessageW(h, WM_DPICHANGED, MAKEWPARAM(w, w), (LPARAM)&r); }
#endif
	case WM_TIMER: if (w == 2) { Abriu(); return 0; } if (w == 3) { if (fase != PRONTO) KillTimer(h, 3); else if (!Aberto() || ++esperou > 200) { KillTimer(h, 3); Comeca(); } return 0; } if (ritmo == 5200 && !IsIconic(h)) Pisca(rand() % TUBOS); Passo(); return 0;
	case WM_APP: { auto *e = (wstring *)l; cod = (int)w; erro = *e; delete e; acabou = true; return 0; }
	case WM_MOUSEMOVE: {
		const int p = Sob(l); TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h}; TrackMouseEvent(&t);
		if (p != quente && (!preso || p == preso || !p)) { quente = p; if (p == VAI) Pisca(0); Ritmo(15); } // no botão principal, o B do letreiro pisca
		return 0;
	}
	case WM_MOUSELEAVE: quente = 0; Ritmo(15); return 0;
	case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursorW(nullptr, quente ? IDC_HAND : IDC_ARROW)); return TRUE; } break;
	case WM_LBUTTONDOWN: preso = Sob(l); teclado = false; if (preso) SetCapture(h); Ritmo(15); return 0;
	case WM_LBUTTONUP: { const int p = preso; if (GetCapture() == h) ReleaseCapture(); preso = 0; Ritmo(15); if (p && p == Sob(l)) Aperta(p); return 0; }
	case WM_CAPTURECHANGED: preso = 0; return 0;
	case WM_KEYDOWN:
		if (w == VK_TAB) {
			int i = 0; const int n = (int)pecas.size(); while (i < n && pecas[i].id != foco) i++;
			if (teclado || i == n) i = i == n ? 0 : (i + (GetKeyState(VK_SHIFT) < 0 ? n - 1 : 1)) % n; // o primeiro Tab só mostra onde está
			foco = pecas[i].id; teclado = true; Ritmo(15);
		} else if ((w == VK_RETURN || w == VK_SPACE) && !(l & 1 << 30)) Aperta(foco); // segurar a tecla não repete
		else if (w == VK_ESCAPE) PostMessageW(h, WM_CLOSE, 0, 0);
		return 0;
	case WM_CLOSE: if (fase != INDO) DestroyWindow(h); return 0;
	case WM_DESTROY: PostQuitMessage(0); return 0;
	}
	return DefWindowProcW(h, m, w, l);
}
#ifdef FOTOS // só para conferir as telas: instala.exe /fotos <pasta> desenha cada uma num PNG, sem abrir janela. Compile com monta.bat <pasta> /DFOTOS
static int Fotos(const fs::path &sai)
{
	const CLSID png{0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
	struct Cena { const wchar_t *nome; bool tira; int fase; float visto; int quente, foco, erro; bool atual; float meio; }; // meio: a animação do mouse pela metade
	const Cena cenas[] = {
		{L"1-pronto", false, PRONTO}, {L"1-pronto-mouse", false, PRONTO, 0, VAI}, {L"1-pronto-tab", false, PRONTO, 0, MUDA, VAI}, {L"1-pronto-tab2", false, PRONTO, 0, MARCA, MARCA}, {L"1-atualizar", false, PRONTO, 0, 0, 0, 0, true}, {L"1-sobe40", false, PRONTO, 0, VAI, 0, 0, false, .4f}, {L"1-sobe70", false, PRONTO, 0, VAI, 0, 0, false, .7f}, {L"4-sobe50", false, ERRO, 0, OUTRO, 0, 1, false, .5f}, {L"4-sobe60", false, ERRO, 0, OUTRO, 0, 1, false, .6f}, {L"4-sobe80", false, ERRO, 0, OUTRO, 0, 1, false, .8f},
		{L"2-indo-0", false, INDO, 0}, {L"2-indo-42", false, INDO, .42f}, {L"2-indo-97", false, INDO, .97f}, {L"2-indo-100", false, INDO, 1}, {L"3-feito", false, FEITO, 1}, {L"3-feito-mouse", false, FEITO, 1, VAI},
		{L"4-erro", false, ERRO, 0, 0, 0, 1}, {L"4-erro-longo", false, ERRO, 0, OUTRO, 0, 2},
		{L"5-tirar", true, PRONTO}, {L"5-tirar-tab", true, PRONTO, 0, OUTRO, OUTRO}, {L"6-tirando", true, INDO, .6f}, {L"7-tirado", true, FEITO, 1}, {L"7-tirado-sem-ia", true, FEITO, 1, FECHA, 0, 3}, {L"8-tirar-erro", true, ERRO, 0, MINI, 0, 4}};
	fs::create_directories(sai);
	const bool comeco = en; FILE *f = _wfopen((sai / L"tempos.txt").c_str(), L"w");
	for (bool i : {false, true}) for (float s : {1.f, 1.25f, 1.5f, 2.f, .8f}) for (auto &c : cenas) {
		en = i; k = s; tira = temIA = levaIA = c.tira; if (c.tira) levaIA = c.quente != 0;
		fase = c.fase; visto = c.visto; quente = c.quente; foco = c.foco; teclado = c.foco != 0; atual = fixa = c.atual; quadrada = s == .8f;
		erro = c.erro == 1 ? Feche() : c.erro == 2 ? wstring(Preso()) + L"motor\\core\\obs-browser\\data\\locale\\obs-browser-page.exe" : c.erro == 3 ? NaoSaiu(L"C:\\Users\\ana\\AppData\\Local\\Belero Stream\\simone") : c.erro ? wstring(PedeFechar()) : L"";
		for (int q = 0; q < PECAS; q++) toque[q] = q == quente ? c.meio ? c.meio : 1 : 0;
		for (int q = 0; q < TUBOS; q++) luz[q] = fase == INDO ? (tira ? visto * 12.5f < TUBOS - 1 - q : visto > 0 && visto * 12.5f >= q) : fase == ERRO ? tira || !q : !(tira && fase == FEITO);
		Monta();
		const int w = lroundf(LARG * s), h = lroundf(ALT * s); std::vector<BYTE> px((size_t)w * h * 4);
		double t = Agora(); Carrega(w, lroundf(PAREDE * k)); const double carga = Agora() - t; t = Agora(); Pinta(px.data(), w, h); const double pinta = Agora() - t;
		int alfa = 255; for (size_t q = 3; q < px.size(); q += 4) alfa = min(alfa, (int)px[q]); // tudo opaco, senão o vidro do Windows aparece na borda
		Bitmap b(w, h, w * 4, PixelFormat32bppRGB, px.data());
		const wstring n = wstring(i ? L"en-" : L"pt-") + std::to_wstring((int)(s * 100)) + L"-" + c.nome + L".png";
		b.Save((sai / n).c_str(), &png);
		fwprintf(f, L"%s carga %.0f ms, desenho %.1f ms, alfa %d\n", n.c_str(), carga, pinta, alfa);
	}
	fclose(f); en = comeco; return 0;
}
#endif
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int)
{
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	en = PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_PORTUGUESE;
	int n; wchar_t **a = CommandLineToArgvW(GetCommandLineW(), &n);
	bool filho = false; tira = !_wcsicmp(fs::path(Me()).filename().c_str(), L"desinstalar.exe"); // com dois cliques nele, sem /remover, também é para tirar
	for (int i = 1; i < n; i++) {
		const wstring s = a[i];
		if (s == L"/empacota" && i + 2 < n) return Empacota(a[i + 1], a[i + 2]);
		if (s == L"/S") mudo = true; else if (s == L"/teste") teste = true; else if (s == L"/remover") tira = true; else if (s == L"/filho") filho = true; else if (s == L"/en") en = true; else if (s == L"/atualiza") sozinho = true;
	}
	if (const wchar_t *d = wcsstr(GetCommandLineW(), L"/D=")) { // sempre o último; aspas sobrando não contam
		dir = d + 3;
		while (!dir.empty() && wcschr(L"\" \\", dir.back())) dir.pop_back();
		if (!dir.empty() && dir[0] == L'"') dir.erase(0, 1);
	}
	if (tira) {
		if (dir.empty()) dir = fs::path(Me()).parent_path();
		if (!filho) return Remove(dir);
		if (mudo) { wstring e; const int r = Some(dir, false, e); SaiDepois(); return r; }
		temIA = TemIA();
	} else {
		if (!dir.empty()) dir = Propria(dir);
		else if ((dir = Pasta()).empty()) dir = Propria(Local(L"\\Programs\\Belero Stream"));
		if (mudo) {
			if (Aberto()) return 3;
			const string e = U8(Instala(dir)); // no modo sem janela, o motivo vai para a saída de erro
			DWORD q; if (!e.empty()) WriteFile(GetStdHandle(STD_ERROR_HANDLE), e.data(), (DWORD)e.size(), &q, nullptr);
			return e.empty() ? 0 : 1;
		}
		atual = fixa = Lista(dir).count(L"BeleroStream.exe"); // já tem o app aí: atualiza no lugar, e o atalho que a pessoa apagou não volta sozinho
		if (atual && !teste) quer = TemAtalho();
	}
	const wchar_t *titulo = tira ? T(L"Remover o Belero Stream", L"Remove Belero Stream") : T(L"Instalar o Belero Stream", L"Install Belero Stream");
	CreateMutexW(nullptr, FALSE, (wstring(tira ? L"BeleroTira" : L"BeleroInstala") + W(VERSAO)).c_str());
	if (GetLastError() == ERROR_ALREADY_EXISTS) { // a pessoa abriu duas vezes: em vez de outra janela, traz para a frente a que já está lá
		for (int i = 0; i < 60 && !(wnd = FindWindowW(L"BeleroInstala", titulo)); i++) Sleep(50);
		if (wnd && IsIconic(wnd)) ShowWindow(wnd, SW_RESTORE);
		if (wnd) SetForegroundWindow(wnd);
		if (tira) SaiDepois();
		return 0;
	}
	GdiplusStartupInput gi; ULONG_PTR tok; GdiplusStartup(&tok, &gi, nullptr);
	AbreLetras();
#ifdef FOTOS
	if (n > 2 && !wcscmp(a[1], L"/fotos")) return Fotos(a[2]);
#endif
	WNDCLASSEXW c{sizeof c}; c.lpfnWndProc = Proc; c.hInstance = inst; c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursorW(nullptr, IDC_ARROW); c.lpszClassName = L"BeleroInstala";
	RegisterClassExW(&c);
	POINT pt; GetCursorPos(&pt); MONITORINFO mi{sizeof mi}; const HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST); GetMonitorInfoW(mon, &mi);
	wnd = CreateWindowExW(0, L"BeleroInstala", titulo, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, mi.rcWork.left, mi.rcWork.top, 100, 100, nullptr, nullptr, inst, nullptr);
	BOOL liga = TRUE; DWORD canto = 2; COLORREF borda = RGB(38, 42, 39); const MARGINS sombra{1, 1, 1, 1};
	DwmSetWindowAttribute(wnd, 20, &liga, sizeof liga); DwmExtendFrameIntoClientArea(wnd, &sombra); // menu do sistema escuro, e a sombra em volta
	quadrada = FAILED(DwmSetWindowAttribute(wnd, 33, &canto, sizeof canto)); DwmSetWindowAttribute(wnd, 34, &borda, sizeof borda); // cantos redondos; no Windows 10 eles são retos, e o fio da borda é desenhado aqui
	const SIZE t = Tamanho(GetDpiForWindow(wnd), mon);
	SetWindowPos(wnd, nullptr, (mi.rcWork.left + mi.rcWork.right - t.cx) / 2, (mi.rcWork.top + mi.rcWork.bottom - t.cy) / 2, t.cx, t.cy, SWP_NOZORDER | SWP_FRAMECHANGED);
	srand(GetTickCount()); SendMessageW(wnd, WM_SETTINGCHANGE, 0, 0); Muda(PRONTO); Passo();
	if (tira) sozinho = false;
	if (sozinho) SetTimer(wnd, 3, 200, nullptr);
	ShowWindow(wnd, teste ? SW_SHOWNOACTIVATE : SW_SHOW); UpdateWindow(wnd);
	if (tira && !teste) SetForegroundWindow(wnd);
	for (MSG m; GetMessageW(&m, nullptr, 0, 0) > 0;) { TranslateMessage(&m); DispatchMessageW(&m); }
	if (!tira) return fase == ERRO;
	SaiDepois();
	return fase == FEITO ? 0 : fase == ERRO ? cod : 1;
}
