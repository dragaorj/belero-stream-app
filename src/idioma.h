// Idiomas: o código é escrito em português e a troca acontece na hora de desenhar.
// Cada arquivo em idiomas/ tem uma frase por linha, com o mesmo número da frase em pt-BR.txt.
#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <windows.h>

struct Lang { const wchar_t *code, *name, *font, *bold; };
static const Lang LANGS[] = {
	{L"pt-BR", L"Português (Brasil)"}, {L"en-US", L"English"}, {L"es-ES", L"Español"}, {L"pt-PT", L"Português (Portugal)"}, {L"fr-FR", L"Français"},
	{L"de-DE", L"Deutsch"}, {L"it-IT", L"Italiano"}, {L"nl-NL", L"Nederlands"}, {L"sv-SE", L"Svenska"}, {L"pl-PL", L"Polski"},
	{L"cs-CZ", L"Čeština"}, {L"hu-HU", L"Magyar"}, {L"ro-RO", L"Română"}, {L"tr-TR", L"Türkçe"}, {L"id-ID", L"Bahasa Indonesia"},
	{L"vi-VN", L"Tiếng Việt"}, {L"el-GR", L"Ελληνικά"}, {L"ru-RU", L"Русский"}, {L"uk-UA", L"Українська"},
	{L"ja-JP", L"日本語", L"Yu Gothic UI", L"Yu Gothic UI Semibold"}, {L"ko-KR", L"한국어", L"Malgun Gothic", nullptr},
	{L"zh-CN", L"简体中文", L"Microsoft YaHei UI", nullptr}, {L"zh-TW", L"繁體中文", L"Microsoft JhengHei UI", nullptr},
	{L"hi-IN", L"हिन्दी", L"Nirmala UI", L"Nirmala UI Semibold"}, {L"ar-SA", L"العربية", L"Segoe UI", L"Segoe UI Semibold"}};
static const int LANG_N = sizeof LANGS / sizeof *LANGS;
static int lang; // posição em LANGS; 0 é o português do próprio código

static std::unordered_map<std::wstring, std::wstring> trDict, trSeen;
struct TrMold { std::vector<std::wstring> cut; std::wstring to; };
static std::vector<TrMold> trMold; // frases com {}: "Ao vivo há {}"

static std::unordered_map<int, std::wstring> TrFile(int i)
{
	std::unordered_map<int, std::wstring> v;
	HRSRC q = FindResourceW(nullptr, MAKEINTRESOURCEW(100 + i), RT_RCDATA);
	if (!q) return v;
	const char *b = (const char *)LockResource(LoadResource(nullptr, q));
	int n = (int)SizeofResource(nullptr, q);
	std::wstring s(MultiByteToWideChar(CP_UTF8, 0, b, n, nullptr, 0), 0);
	MultiByteToWideChar(CP_UTF8, 0, b, n, s.data(), (int)s.size());
	for (size_t a = 0, e; a < s.size(); a = e + 1) {
		if ((e = s.find(L'\n', a)) == std::wstring::npos) e = s.size();
		std::wstring l = s.substr(a, e - a);
		if (!l.empty() && l.back() == L'\r') l.pop_back();
		size_t p = l.find(L'|');
		if (p == std::wstring::npos) continue;
		std::wstring t = l.substr(p + 1);
		for (size_t k; (k = t.find(L"\\n")) != std::wstring::npos;) t.replace(k, 2, L"\n");
		v[_wtoi(l.c_str() + (l[0] == 0xFEFF))] = t;
	}
	return v;
}
static void LangLoad(const std::wstring &code)
{
	// Igual; senão, o mesmo idioma de outro país; senão, inglês.
	lang = code.empty() ? 0 : 1;
	for (int i = LANG_N - 1; i >= 0; i--) if (code.compare(0, 3, LANGS[i].code, 3) == 0) lang = i;
	for (int i = 0; i < LANG_N; i++) if (code == LANGS[i].code) lang = i;
	trDict.clear();
	trSeen.clear();
	trMold.clear();
	if (!lang) return;
	auto from = TrFile(0), to = TrFile(lang);
	for (int i = 1; i <= (int)from.size(); i++) {
		if (!from.count(i) || !to.count(i) || to[i].empty()) continue;
		const std::wstring &f = from[i];
		if (f.find(L"{}") == std::wstring::npos) { trDict[f] = to[i]; continue; }
		TrMold m;
		m.to = to[i];
		size_t a = 0, p;
		while ((p = f.find(L"{}", a)) != std::wstring::npos) { m.cut.push_back(f.substr(a, p - a)); a = p + 2; }
		m.cut.push_back(f.substr(a));
		trMold.push_back(m);
	}
}
static std::wstring TrNew(const std::wstring &s, int deep)
{
	auto d = trDict.find(s);
	if (d != trDict.end()) return d->second;
	if (deep > 3) return s;
	for (auto &m : trMold) {
		const std::wstring &head = m.cut.front(), &tail = m.cut.back();
		if (s.size() <= head.size() + tail.size() || s.compare(0, head.size(), head) || s.compare(s.size() - tail.size(), tail.size(), tail)) continue;
		std::vector<std::wstring> got;
		size_t at = head.size(), end = s.size() - tail.size();
		bool ok = true;
		for (size_t i = 1; ok && i + 1 < m.cut.size(); i++) {
			size_t p = s.find(m.cut[i], at);
			if (p == std::wstring::npos || p + m.cut[i].size() > end) { ok = false; break; }
			got.push_back(s.substr(at, p - at));
			at = p + m.cut[i].size();
		}
		if (!ok) continue;
		got.push_back(s.substr(at, end - at));
		std::wstring o;
		size_t next = 0;
		for (size_t i = 0; i < m.to.size(); i++) {
			size_t e = m.to[i] == L'{' ? m.to.find(L'}', i) : std::wstring::npos;
			if (e == std::wstring::npos || e - i > 2) { o += m.to[i]; continue; }
			size_t k = e == i + 1 ? next++ : (size_t)(m.to[i + 1] - L'1');
			// Em árabe, a marca U+200E impede que "720p 60 fps" saia embaralhado.
			const wchar_t *mark = LANGS[lang].code[0] == L'a' ? L"\u200E" : L"";
			if (k < got.size()) o += mark + TrNew(got[k], deep + 1) + mark;
			i = e;
		}
		return o;
	}
	return s;
}
#ifndef _WIN32
// As poucas frases nossas que citam o Windows passam a citar o sistema daqui. O que a pessoa escreveu não muda.
#ifdef __APPLE__
static const wchar_t *const SISTEMA = L"macOS";
#else
static const wchar_t *const SISTEMA = L"Linux";
#endif
static bool TrCita(const std::wstring &s)
{
	if (s.find(L"Windows") == std::wstring::npos) return false;
	static const std::unordered_map<std::wstring, int> ours = [] { std::unordered_map<std::wstring, int> o; for (auto &k : TrFile(0)) if (k.second.find(L"Windows") != std::wstring::npos) o[k.second] = 1; return o; }();
	return ours.count(s) != 0;
}
static std::wstring TrTroca(std::wstring s) { for (size_t p; (p = s.find(L"Windows")) != std::wstring::npos;) s.replace(p, 7, SISTEMA); return s; }
#else
static bool TrCita(const std::wstring &) { return false; }
static std::wstring TrTroca(std::wstring s) { return s; }
#endif
// Só as nossas frases que falam da assistente; um título ou uma cena com "Simone" no nome ficam como estão.
static bool TrDela(const std::wstring &s)
{
	if (s == L"Pronta. Pode falar." || !s.compare(0, 38, L"Você fala como quiser e ela entende. U")) return true;
	if (s.find(L"Simone") == std::wstring::npos) return false;
	static const std::unordered_map<std::wstring, int> ours = [] { std::unordered_map<std::wstring, int> o; for (auto &k : TrFile(0)) if (k.second.find(L"Simone") != std::wstring::npos) o[k.second] = 1; return o; }();
	return ours.count(s) != 0;
}
static std::wstring Tr(const std::wstring &s)
{
	if ((trHomem || trNome != L"Simone") && TrDela(s)) return TrVira(lang ? TrNew(s, 0) : s, LANGS[lang].code);
	if (!lang && TrCita(s)) return TrTroca(s);
	if (!lang || s.empty()) return s;
	// Relógios e números não têm o que traduzir.
	bool word = false;
	for (wchar_t c : s) if (iswalpha(c)) { word = true; break; }
	if (!word) return s;
	auto i = trSeen.find(s);
	if (i != trSeen.end()) return i->second;
	if (trSeen.size() > 3000) trSeen.clear();
	return trSeen[s] = TrCita(s) ? TrTroca(TrNew(s, 0)) : TrNew(s, 0);
}
