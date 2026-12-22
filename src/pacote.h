// A versão da Microsoft Store roda dentro de um pacote. Lá, o que o app grava em AppData vai para uma pasta só dele,
// que os outros programas não enxergam pelo caminho comum. Aqui o app descobre isso e passa a usar o caminho de verdade.
#pragma once
#include <string>
#include <windows.h>
#ifdef _WIN32
#include <appmodel.h>
#include <filesystem>
#include <shlobj.h>

inline bool InPackage()
{
	static const bool q = [] { UINT32 n = 0; return GetCurrentPackageFullName(&n, nullptr) != APPMODEL_ERROR_NO_PACKAGE; }();
	return q;
}
// real: a pasta comum do Windows, onde está a versão do instalador. Sem ele: a pasta do pacote, se houver pacote.
inline std::wstring KnownDir(REFKNOWNFOLDERID id, bool real = false)
{
	PWSTR p = nullptr;
	SHGetKnownFolderPath(id, InPackage() ? real ? 0x00010000 /*KF_FLAG_NO_PACKAGE_REDIRECTION*/ : 0x00040000 /*KF_FLAG_RETURN_FILTER_REDIRECTION_TARGET*/ : 0, nullptr, &p);
	std::wstring s = p ? p : L"";
	CoTaskMemFree(p);
	return s;
}
// Quem já usava a versão do instalador começa com os mesmos ajustes. A pasta antiga fica como está.
// A cópia só ganha o nome certo quando termina: se o PC desligar no meio, na próxima vez ela recomeça.
inline bool StoreCopy(const std::wstring &from, const std::wstring &to)
{
	namespace fs = std::filesystem;
	std::error_code e;
	if (from.empty() || !_wcsicmp(from.c_str(), to.c_str()) || fs::exists(to + L"\\config.ini", e) || !fs::exists(from + L"\\config.ini", e)) return false;
	const std::wstring part = to + L".parte";
	fs::remove_all(part, e);
	fs::create_directories(part, e);
	if (e) return false;
	fs::copy(from, part, fs::copy_options::recursive | fs::copy_options::skip_symlinks, e);
	if (e) { std::error_code f; fs::remove_all(part, f); return false; }
	fs::remove(to, e); // só sai se estiver vazia
	fs::rename(part, to, e);
	return !e;
}
#else
inline bool InPackage() { return false; }
#endif
