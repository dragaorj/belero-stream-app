// Instalador do Belero Stream para Windows. Um arquivo só: o programa e, colado no fim dele, o app comprimido.
//   instala.exe                      abre a janela
//   instala.exe /S [/D=pasta]        instala sem perguntar
//   desinstalar.exe [/remover [/S]]  tira o app. Os ajustes e as gravações ficam; a IA da Simone só sai se a pessoa disser sim (com /S, fica)
//   instala.exe /empacota <pasta> <saída.exe>   monta o instalador (só para quem faz o app)
// Com /teste não cria atalho nem mexe na lista de programas do Windows ou na IA da Simone.
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <compressapi.h>
#include <dwmapi.h>
#include <algorithm>
#include <objidl.h>
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>
#include <shellapi.h>
#include <shlobj.h>
#include <algorithm>
#include <atomic>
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
static bool en, teste, mudo;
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
	return Local(L"\\Programs\\Belero Stream");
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
static void Tira(const fs::path &d, const Nomes &v) // apaga só o que o instalador pôs, e as pastas que ficarem vazias
{
	std::error_code e;
	std::set<fs::path> dirs;
	for (auto &n : v) {
		fs::remove(d / n, e);
		for (fs::path p = fs::path(n).parent_path(); !p.empty(); p = p.parent_path()) dirs.insert(p);
	}
	for (auto i = dirs.rbegin(); i != dirs.rend(); ++i) TiraVazia(d / *i);
}
static bool Existe(const fs::path &p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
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
static std::atomic<int> andou{0}; // de 0 a 1000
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
		for (size_t a = 0; a < n && !bad; a += 1 << 20) { feed(b.data() + a, std::min<size_t>(1 << 20, n - a)); andou = (int)(done * 990 / f.total); }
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
		return wstring(T(L"Feche o Belero Stream e tente de novo. Arquivo em uso: ", L"Close Belero Stream and try again. File in use: ")) + preso;
	}
	Varre(d, VELHA);
	Nomes gone; // o que a versão anterior tinha e esta não tem mais
	for (auto &n : old) if (!now.count(n)) gone.insert(n);
	Tira(d, gone);
	if (!teste) {
		Atalho(FOLDERID_Desktop, d / L"BeleroStream.exe", true);
		Atalho(FOLDERID_Programs, d / L"BeleroStream.exe", true);
		Registra(d, f.total);
		SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
	}
	andou = 1000;
	return L"";
}
static int Remove(fs::path d, bool filho, bool ia)
{
	std::error_code e;
	const fs::path sim = Local(L"\\Belero Stream\\simone"); // a IA que a Simone baixou fica fora da pasta do app
	auto pedeFechar = [] { if (!mudo) MessageBoxW(nullptr, T(L"Feche o Belero Stream antes de remover.", L"Close Belero Stream before removing it."), L"Belero Stream", MB_ICONINFORMATION); return 3; };
	if (!filho) { // roda de uma cópia na pasta temporária, para poder apagar a si mesmo
		if (Aberto()) return pedeFechar();
		if (!mudo && MessageBoxW(nullptr, T(L"Remover o Belero Stream deste PC?\n\nOs seus ajustes e as suas gravações continuam guardados.", L"Remove Belero Stream from this PC?\n\nYour settings and recordings will be kept."), L"Belero Stream", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return 1;
		// Pergunta em vez de apagar direto: a versão da loja usa a mesma pasta. Sem ninguém para responder, ela fica.
		ia = !mudo && !teste && Existe(sim) && !fs::is_empty(sim, e) && MessageBoxW(nullptr, T(L"Apagar também a IA da Simone?\n\nEla ocupa até 3,6 GB. Dá para baixar de novo quando quiser.", L"Delete Simone’s AI too?\n\nIt uses up to 3.6 GB. You can download it again whenever you like."), L"Belero Stream", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES;
		wchar_t t[MAX_PATH];
		GetTempPathW(MAX_PATH, t);
		const wstring c = wstring(t) + L"belero-remover-" + std::to_wstring(GetCurrentProcessId()) + L".exe";
		if (!CopyFileW(Me().c_str(), c.c_str(), FALSE)) return 2;
		wstring cmd = L"\"" + c + L"\" /remover /filho" + (mudo ? L" /S" : L"") + (teste ? L" /teste" : L"") + (ia ? L" /ia" : L"") + L" /D=" + d.wstring();
		STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi;
		if (!CreateProcessW(c.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, t, &si, &pi)) return 2;
		CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
		return 0;
	}
	Sleep(900);
	if (Trava().dele && Aberto()) return pedeFechar(); // se o app ainda está fechando, a Trava espera: até terminar, ele segura os arquivos
	auto v = Lista(d);
	Varre(d, NOVA, &v); Varre(d, VELHA, &v); // uma troca interrompida deixa nelas a lista da outra versão
	if (v.empty()) { // sem a lista não dá para saber o que é do app
		if (!mudo) MessageBoxW(nullptr, T(L"Não consegui remover o Belero Stream. Instale de novo e depois remova.", L"Couldn’t remove Belero Stream. Install it again and then remove it."), L"Belero Stream", MB_ICONINFORMATION);
		return 2;
	}
	if (!teste) {
		Atalho(FOLDERID_Desktop, d / L"BeleroStream.exe", false);
		Atalho(FOLDERID_Programs, d / L"BeleroStream.exe", false);
		const fs::path r = Pasta(); // uma cópia velha não tira da lista do Windows a instalação que vale
		if (!Existe(r / L"desinstalar.exe") || fs::equivalent(r, d, e)) RegDeleteTreeW(HKEY_CURRENT_USER, CHAVE);
	}
	Tira(d, v);
	TiraVazia(d);
	wstring fim = T(L"O Belero Stream foi removido.", L"Belero Stream was removed.");
	if (ia) {
		Varre(sim, L""); TiraVazia(sim); TiraVazia(sim.parent_path()); // primeiro o que está dentro: vale também para quem levou a pasta para outro disco
		if (Existe(sim)) fim += T(L"\n\nNão consegui apagar a IA da Simone. Ela ficou nesta pasta:\n", L"\n\nCouldn’t delete Simone’s AI. It’s still in this folder:\n") + sim.wstring();
	}
	if (!mudo) MessageBoxW(nullptr, fim.c_str(), L"Belero Stream", MB_ICONINFORMATION);
	MoveFileExW(Me().c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
	return 0;
}

// ---------- janela ----------
using namespace Gdiplus;
enum { PRONTO, INDO, FEITO, ERRO };
static HWND wnd; static int fase = PRONTO; static float k = 1, visto; static bool sobre; static wstring erro, dir;
static PrivateFontCollection *fontes; static Image *logo;
static const wchar_t *Rotulo() { return fase == FEITO ? T(L"Abrir", L"Open") : fase == ERRO ? T(L"Tentar de novo", L"Try again") : T(L"Instalar", L"Install"); }
static RectF Botao() { return RectF(150, 300, 180, 52); }
static void Pilula(GraphicsPath &p, RectF r) { const float d = r.Height; p.AddArc(r.X, r.Y, d, d, 90, 180); p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 180); p.CloseFigure(); }
static void Texto(Graphics &g, const wstring &t, float px, bool forte, RectF r, Color c)
{
	FontFamily a[4]; int n = 0; fontes->GetFamilies(4, a, &n);
	int q = 0; for (int i = 0; i < n; i++) { wchar_t m[LF_FACESIZE]; a[i].GetFamilyName(m); if (!!wcsstr(m, L"Semi") == forte) q = i; }
	Font f(&a[q], px, a[q].IsStyleAvailable(FontStyleRegular) ? FontStyleRegular : FontStyleBold, UnitPixel);
	StringFormat s(StringFormat::GenericTypographic()); s.SetFormatFlags(0); s.SetAlignment(StringAlignmentCenter); s.SetLineAlignment(StringAlignmentCenter);
	SolidBrush b(c); g.DrawString(t.c_str(), -1, &f, r, &s, &b);
}
static void Pinta(Graphics &g)
{
	g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
	g.Clear(Color(255, 11, 13, 12)); g.ScaleTransform(k, k);
	if (logo) { const float h = 96, w = h * logo->GetWidth() / logo->GetHeight(); g.DrawImage(logo, RectF(240 - w / 2, 50, w, h)); }
	const Color branco(255, 244, 245, 244), cinza(255, 165, 171, 166), verde(255, 192, 255, 44);
	Texto(g, fase == FEITO ? T(L"Tudo pronto", L"All set") : fase == ERRO ? T(L"Não deu certo", L"That didn’t work") : fase == INDO ? T(L"Instalando", L"Installing") : L"Belero Stream", 30, true, RectF(20, 168, 440, 42), branco);
	Texto(g, fase == ERRO ? erro : fase == FEITO ? T(L"O Belero Stream já está no seu PC.", L"Belero Stream is on your PC.") : fase == INDO ? T(L"Leva menos de um minuto.", L"This takes less than a minute.") : wstring(T(L"Faça live de graça, sem sair do jogo.\nVersão ", L"Stream for free without leaving the game.\nVersion ")) + W(VERSAO), 16, false, RectF(40, 214, 400, 62), cinza);
	if (fase == INDO) {
		GraphicsPath p, q; const float w = 320;
		Pilula(p, RectF(80, 322, w, 8)); SolidBrush a(Color(255, 38, 43, 40)), b(verde); g.FillPath(&a, &p);
		Pilula(q, RectF(80, 322, max(8.f, w * visto), 8)); g.FillPath(&b, &q);
	} else {
		GraphicsPath p; Pilula(p, Botao()); SolidBrush b(sobre ? Color(255, 212, 255, 110) : verde); g.FillPath(&b, &p);
		Texto(g, Rotulo(), 18, true, Botao(), Color(255, 11, 15, 0));
		if (fase == PRONTO) Texto(g, T(L"Programa livre, com licença GPL 3. O motor é o do OBS Studio.", L"Free software, GPL 3 license. Runs on the OBS Studio engine."), 13, false, RectF(30, 372, 420, 30), cinza);
	}
}
static void Comeca()
{
	if (Aberto()) { fase = ERRO; erro = Feche(); InvalidateRect(wnd, nullptr, FALSE); return; }
	fase = INDO; visto = 0; andou = 0; SetTimer(wnd, 1, 16, nullptr);
	std::thread([] { CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); auto *e = new wstring(Instala(dir)); PostMessageW(wnd, WM_APP, 0, (LPARAM)e); CoUninitialize(); }).detach();
}
static void Aperta()
{
	if (fase == INDO) return;
	if (fase == FEITO) { ShellExecuteW(nullptr, L"open", (dir + L"\\BeleroStream.exe").c_str(), nullptr, dir.c_str(), SW_SHOWNORMAL); DestroyWindow(wnd); return; }
	Comeca(); InvalidateRect(wnd, nullptr, FALSE);
}
static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	switch (m) {
	case WM_ERASEBKGND: return 1;
	case WM_PRINTCLIENT: case WM_PAINT: {
		PAINTSTRUCT p; HDC dc = m == WM_PAINT ? BeginPaint(h, &p) : (HDC)w; RECT r; GetClientRect(h, &r);
		Bitmap b(r.right, r.bottom, PixelFormat32bppPARGB); { Graphics g(&b); Pinta(g); }
		Graphics s(dc); s.DrawImage(&b, 0, 0, r.right, r.bottom);
		if (m == WM_PAINT) EndPaint(h, &p);
		return 0;
	}
	case WM_TIMER: { const float a = andou / 1000.f; visto += (a - visto) * .18f; InvalidateRect(h, nullptr, FALSE); return 0; }
	case WM_APP: { KillTimer(h, 1); auto *e = (wstring *)l; erro = *e; delete e; fase = erro.empty() ? FEITO : ERRO; InvalidateRect(h, nullptr, FALSE); return 0; }
	case WM_MOUSEMOVE: { const bool s = Botao().Contains((short)LOWORD(l) / k, (short)HIWORD(l) / k); if (s != sobre) { sobre = s; InvalidateRect(h, nullptr, FALSE); } return 0; }
	case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursorW(nullptr, sobre && fase != INDO ? IDC_HAND : IDC_ARROW)); return TRUE; } break;
	case WM_LBUTTONUP: if (Botao().Contains((short)LOWORD(l) / k, (short)HIWORD(l) / k)) Aperta(); return 0;
	case WM_KEYDOWN: if (w == VK_RETURN || w == VK_SPACE) Aperta(); else if (w == VK_ESCAPE && fase != INDO) DestroyWindow(h); return 0;
	case WM_CLOSE: if (fase != INDO) DestroyWindow(h); return 0; // no meio da instalação, espera terminar
	case WM_DESTROY: PostQuitMessage(0); return 0;
	}
	return DefWindowProcW(h, m, w, l);
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int)
{
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	en = PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_PORTUGUESE;
	int n; wchar_t **a = CommandLineToArgvW(GetCommandLineW(), &n);
	bool tira = !_wcsicmp(fs::path(Me()).filename().c_str(), L"desinstalar.exe"), filho = false, ia = false; // com dois cliques nele, sem /remover, também é para tirar
	for (int i = 1; i < n; i++) {
		const wstring s = a[i];
		if (s == L"/empacota" && i + 2 < n) return Empacota(a[i + 1], a[i + 2]);
		if (s == L"/S") mudo = true; else if (s == L"/teste") teste = true; else if (s == L"/remover") tira = true; else if (s == L"/filho") filho = true; else if (s == L"/ia") ia = true; else if (s == L"/en") en = true;
	}
	if (const wchar_t *d = wcsstr(GetCommandLineW(), L"/D=")) { // sempre o último; aspas sobrando não contam
		dir = d + 3;
		while (!dir.empty() && wcschr(L"\" \\", dir.back())) dir.pop_back();
		if (!dir.empty() && dir[0] == L'"') dir.erase(0, 1);
	}
	if (tira) return Remove(dir.empty() ? fs::path(Me()).parent_path() : fs::path(dir), filho, ia);
	std::error_code e;
	if (dir.empty()) dir = Pasta();
	// Pasta com outras coisas da pessoa: o app fica numa só dele. Se tem a .belero-nova, a pasta já era do app e a instalação parou no meio.
	else if (fs::exists(dir, e) && !fs::is_empty(dir, e) && !Lista(dir).count(L"BeleroStream.exe") && !Existe(fs::path(dir) / NOVA)) dir += L"\\Belero Stream";
	if (mudo) {
		if (Aberto()) return 3;
		const string e = U8(Instala(dir)); // no modo sem janela, o motivo vai para a saída de erro
		DWORD q; if (!e.empty()) WriteFile(GetStdHandle(STD_ERROR_HANDLE), e.data(), (DWORD)e.size(), &q, nullptr);
		return e.empty() ? 0 : 1;
	}
	GdiplusStartupInput gi; ULONG_PTR tok; GdiplusStartup(&tok, &gi, nullptr);
	fontes = new PrivateFontCollection;
	auto res = [&](int id, DWORD &sz) { HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA); sz = SizeofResource(nullptr, r); return LockResource(LoadResource(nullptr, r)); };
	for (int id : {10, 11}) { DWORD z; void *p = res(id, z); fontes->AddMemoryFont(p, z); }
	{ DWORD z; void *p = res(12, z); HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, z); memcpy(GlobalLock(g), p, z); GlobalUnlock(g); IStream *s; CreateStreamOnHGlobal(g, TRUE, &s); logo = Image::FromStream(s); }
	WNDCLASSEXW c{sizeof c}; c.lpfnWndProc = Proc; c.hInstance = inst; c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursorW(nullptr, IDC_ARROW); c.lpszClassName = L"BeleroInstala";
	RegisterClassExW(&c);
	POINT pt; GetCursorPos(&pt); MONITORINFO mi{sizeof mi}; const HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST); GetMonitorInfoW(mon, &mi);
	const DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
	wnd = CreateWindowExW(0, L"BeleroInstala", T(L"Instalar o Belero Stream", L"Install Belero Stream"), st, mi.rcWork.left, mi.rcWork.top, 100, 100, nullptr, nullptr, inst, nullptr);
	k = GetDpiForWindow(wnd) / 96.f;
	RECT r{0, 0, (LONG)(480 * k), (LONG)(420 * k)}; AdjustWindowRectExForDpi(&r, st, FALSE, 0, GetDpiForWindow(wnd));
	const int w = r.right - r.left, hh = r.bottom - r.top;
	SetWindowPos(wnd, nullptr, (mi.rcWork.left + mi.rcWork.right - w) / 2, (mi.rcWork.top + mi.rcWork.bottom - hh) / 2, w, hh, SWP_NOZORDER);
	BOOL dk = TRUE; DwmSetWindowAttribute(wnd, 20, &dk, sizeof dk); COLORREF cc = RGB(11, 13, 12); DwmSetWindowAttribute(wnd, 35, &cc, sizeof cc);
	ShowWindow(wnd, teste ? SW_SHOWNOACTIVATE : SW_SHOW);
	for (MSG m; GetMessageW(&m, nullptr, 0, 0) > 0;) { TranslateMessage(&m); DispatchMessageW(&m); }
	return fase == ERRO;
}
