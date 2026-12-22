// O que a Simone diz, do jeito que se fala: números por extenso, siglas soletradas e palavras em inglês com o som daqui.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
namespace fala {
using S = std::wstring;
static bool Dig(wchar_t c) { return c >= L'0' && c <= L'9'; }
static bool Let(wchar_t c) { return iswalpha(c) || (c >= 0xC0 && c != 0xD7 && c != 0xF7 && c < 0x250); }
static S Low(S s) { for (auto &c : s) c = (wchar_t)towlower(c); return s; }
static S Num(long long n, bool fem = false)
{
	static const wchar_t *U[] = {L"zero", L"um", L"dois", L"três", L"quatro", L"cinco", L"seis", L"sete", L"oito", L"nove", L"dez", L"onze", L"doze", L"treze", L"quatorze", L"quinze", L"dezesseis", L"dezessete", L"dezoito", L"dezenove"};
	static const wchar_t *D[] = {L"", L"", L"vinte", L"trinta", L"quarenta", L"cinquenta", L"sessenta", L"setenta", L"oitenta", L"noventa"};
	static const wchar_t *C[] = {L"", L"cento", L"duzentos", L"trezentos", L"quatrocentos", L"quinhentos", L"seiscentos", L"setecentos", L"oitocentos", L"novecentos"};
	if (n < 0) return L"menos " + Num(-n, fem);
	if (n < 20) return fem && n == 1 ? L"uma" : fem && n == 2 ? L"duas" : U[n];
	if (n < 100) return D[n / 10] + (n % 10 ? L" e " + Num(n % 10, fem) : S());
	if (n == 100) return L"cem";
	if (n < 1000) { S c = C[n / 100]; if (fem && n >= 200) c[c.size() - 2] = L'a'; return c + (n % 100 ? L" e " + Num(n % 100, fem) : S()); }
	const long long k = n < 1000000 ? 1000 : 1000000, a = n / k, r = n % k;
	const S h = k == 1000 ? (a == 1 ? L"mil" : Num(a, fem) + L" mil") : Num(a) + (a == 1 ? L" milhão" : L" milhões");
	return h + (r ? (r < 100 || r % 100 == 0 ? L" e " : L" ") + Num(r, fem) : S());
}
static const wchar_t *WORDS[][2] = {
	{L"pc", L"pecê"}, {L"cpu", L"cê pê u"}, {L"gpu", L"gê pê u"}, {L"fps", L"éfe pê ésse"}, {L"obs", L"ó bê ésse"}, {L"ia", L"i á"}, {L"rtx", L"érre tê xis"}, {L"gb", L"giga"}, {L"mb", L"mega"},
	{L"live", L"láive"}, {L"lives", L"láives"}, {L"chat", L"tchét"}, {L"stream", L"istrím"}, {L"streamer", L"istrímer"}, {L"twitch", L"tuítch"}, {L"youtube", L"iutúbe"}, {L"kick", L"quíque"},
	{L"tiktok", L"tíque tóque"}, {L"discord", L"díscord"}, {L"spotify", L"ispótifai"}, {L"instagram", L"instagrã"}, {L"facebook", L"feicebúque"}, {L"webcam", L"uébcam"}, {L"game", L"guêime"},
	{L"games", L"guêimes"}, {L"gameplay", L"guêimeplei"}, {L"play", L"plêi"}, {L"online", L"onláine"}, {L"offline", L"ofláine"}, {L"link", L"línque"}, {L"links", L"línques"}, {L"mouse", L"máuze"},
	{L"bug", L"bâgui"}, {L"ok", L"oquêi"}, {L"belero", L"Beléro"}, {L"fortnite", L"fórtnáite"}, {L"minecraft", L"máinecráfte"}, {L"roblox", L"róblóx"}, {L"podcast", L"pódcást"}, {L"windows", L"uíndous"}, {L"emotes", L"emôutes"}};
static bool Fem(const S &w)
{
	static const wchar_t *F[] = {L"hora", L"horas", L"pessoa", L"pessoas", L"cena", L"cenas", L"mensagem", L"mensagens", L"música", L"músicas", L"live", L"lives", L"vez", L"vezes", L"semana", L"semanas"};
	for (auto f : F) if (w == f) return true;
	return false;
}
static S Dizer(const S &t)
{
	S o;
	const size_t n = t.size();
	auto next = [&](size_t i) { while (i < n && t[i] == L' ') i++; S w; while (i < n && Let(t[i])) w += t[i++]; return Low(w); };
	auto pad = [&] { if (!o.empty() && o.back() != L' ') o += L' '; };
	for (size_t i = 0; i < n;) {
		const wchar_t c = t[i];
		const bool brl = (c == L'R' || c == L'r') && i + 1 < n && t[i + 1] == L'$';
		size_t k = i;
		if (brl) { k = i + 2; while (k < n && t[k] == L' ') k++; }
		if (k < n && Dig(t[k])) { // "F10" vira "F dez"
			auto grab = [&](size_t &p) { S d; while (p < n && (Dig(t[p]) || (t[p] == L'.' && p + 3 < n && Dig(t[p + 1]) && Dig(t[p + 2]) && Dig(t[p + 3]) && (p + 4 >= n || !Dig(t[p + 4]))))) { if (Dig(t[p])) d += t[p]; p++; } return d; };
			const S a = grab(k);
			S b;
			const bool hour = !brl && k + 2 < n && (t[k] == L':' || t[k] == L'h') && Dig(t[k + 1]) && Dig(t[k + 2]) && a.size() < 3;
			if (hour || (k + 1 < n && (t[k] == L',' || t[k] == L'.') && Dig(t[k + 1]))) { k++; b = grab(k); }
			if (a.size() > 9 || b.size() > 9) { o += t.substr(i, k - i); i = k; continue; }
			const long long x = _wtoi64(a.c_str()), y = b.empty() ? 0 : _wtoi64(b.c_str());
			pad();
			S big;
			if (brl) { const S m = next(k); for (auto q : {L"mil", L"milhão", L"milhões", L"bilhão", L"bilhões"}) if (m == q) big = m; }
			auto dec = [&] { if (b.empty()) return; o += L" vírgula"; if (b[0] == L'0' || b.size() > 2) for (wchar_t d : b) o += L" " + Num(d - L'0'); else o += L" " + Num(y); };
			if (!big.empty()) { // "R$ 2 milhões"
				o += Num(x);
				dec();
				while (t[k] == L' ') k++;
				k += big.size();
				o += L" " + big + (big == L"mil" ? L" reais" : L" de reais");
			} else if (brl) {
				const long long z = b.size() == 1 ? y * 10 : y;
				if (x || !z) o += Num(x) + (x == 1 ? L" real" : L" reais");
				if (z) o += (x ? L" e " : L"") + Num(z) + (z == 1 ? L" centavo" : L" centavos");
			} else if (hour) {
				if (y && y < 10) o += Num(x, true) + (x == 1 ? L" hora e " : L" horas e ") + Num(y) + (y == 1 ? L" minuto" : L" minutos"); // 20:05 não é 25
				else o += Num(x, true) + (y ? L" e " + Num(y) : x == 1 ? L" hora" : L" horas");
				if (t.compare(k, 1, L"h") == 0) k++;
			} else {
				o += Num(x, b.empty() && Fem(next(k)));
				dec();
			}
			if (k < n && t[k] == L'%') { o += L" por cento"; k++; }
			else if (k < n && Let(t[k])) o += L' '; // 60fps
			i = k;
			continue;
		}
		if (Let(c)) {
			S w;
			while (i < n && Let(t[i])) w += t[i++];
			const S l = Low(w);
			for (auto &q : WORDS) if (l == q[0]) { w = q[1]; break; }
			o += w;
			continue;
		}
		i++;
		if (c == L'%') { pad(); o += L"por cento"; }
		else if (c == L'&' || c == L'+') { pad(); o += c == L'&' ? L"e " : L"mais "; }
		else if (c == L'*' || c == L'"' || c == L'(' || c == L')' || c == L'#' || c == L'_' || c == L'`' || c == 0x201C || c == 0x201D || c >= 0xD800) { if (c != L'#') pad(); }
		else if (c == L';' || c == L':' || c == 0x2014 || c == 0x2013) o += L',';
		else o += c;
	}
	return o;
}
// Frases separadas, para a primeira já tocar enquanto a próxima é feita. As curtinhas ("Pronto.") saem coladas na seguinte: sozinhas soam mal.
static std::vector<S> Partes(const S &t)
{
	std::vector<S> v;
	S q;
	size_t from = 0; // onde a última frase curta terminou
	for (size_t i = 0; i < t.size(); i++) {
		q += t[i];
		const bool end = (t[i] == L'.' || t[i] == L'!' || t[i] == L'?') && (i + 1 >= t.size() || t[i + 1] == L' ');
		if (!end) continue;
		if (i + 1 >= t.size()) break;
		if (q.size() - from < 14 && t[i] != L'?') { q.back() = L','; from = q.size(); size_t k = i + 2; if (k + 1 < t.size() && iswupper(t[k]) && iswlower(t[k + 1])) { q += L' '; q += (wchar_t)towlower(t[k]); i = k; } continue; }
		if (q.size() < 45) continue;
		v.push_back(q);
		q.clear();
		from = 0;
		while (i + 1 < t.size() && t[i + 1] == L' ') i++;
	}
	while (!q.empty() && q.back() == L' ') q.pop_back();
	if (!q.empty()) { if (Let(q.back()) || Dig(q.back())) q += L'.'; if (v.empty() || q.size() > 8) v.push_back(q); else v.back() += L" " + q; }
	return v;
}
// O modelo põe um silêncio comprido em volta de cada frase: corta as pontas e deixa as pausas de dentro no tamanho de quem conversa.
static void Pausas(std::vector<float> &a, int rate, bool last)
{
	std::vector<float> o;
	const size_t lead = rate / 40, inner = (size_t)(rate * .34f), tail = (size_t)(rate * (last ? .10f : .26f)), hold = rate / 50;
	o.reserve(a.size());
	size_t i = 0, end = a.size();
	auto quiet = [&](size_t k) { return a[k] < .008f && a[k] > -.008f; };
	while (i < end && quiet(i)) i++;
	while (end > i && quiet(end - 1)) end--;
	if (i >= end) return;
	i = i > lead ? i - lead : 0;
	const size_t fim = std::min(a.size(), end + hold);
	for (size_t run = 0; i < fim; i++) {
		run = quiet(i) ? run + 1 : 0;
		if (run <= inner) o.push_back(a[i]);
	}
	for (size_t k = 0, f = std::min<size_t>(hold, o.size()); k < f; k++) o[o.size() - 1 - k] *= (float)k / f;
	o.insert(o.end(), tail, 0.f);
	a.swap(o);
}
// A voz foi treinada com um símbolo só para "tch", "dj", "ai", "ei", "au" e "ói". O programa que transforma o texto em sons manda dois,
// e ela tropeça em "noite", "dia" e "mudei". Aqui a tabela de sons passa a mandar um símbolo livre (um algarismo), e a lista de símbolos diz qual som ele é.
static std::string Le(const S &f) { std::string s; if (FILE *q = _wfopen(f.c_str(), L"rb")) { char b[8192]; size_t n; while ((n = fread(b, 1, sizeof b, q)) > 0) s.append(b, n); fclose(q); } return s; }
static bool Poe(const S &f, const std::string &s)
{
	const S t = f + L".novo";
	FILE *q = _wfopen(t.c_str(), L"wb");
	if (!q) return false;
	const bool ok = fwrite(s.data(), 1, s.size(), q) == s.size();
	if (fclose(q) || !ok) { DeleteFileW(t.c_str()); return false; }
	return MoveFileExW(t.c_str(), f.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}
static const struct { const char *was; char now; int token; } SONS[] = {{"tS", '1', 133}, {"dZ", '2', 82}, {"aI", '4', 25}, {"eI", '5', 24}, {"aU", '6', 39}, {"OI", '7', 41}};
static bool Tabela(std::string &b) // phontab: tabelas de 36 bytes de cabeçalho e 16 por som
{
	struct T { S n; int inc; size_t at; int c; };
	std::vector<T> t;
	size_t p = 4;
	if (b.size() < 4) return false;
	for (int i = 0; i < (uint8_t)b[0]; i++) {
		if (p + 36 > b.size()) return false;
		const int c = (uint8_t)b[p], inc = (uint8_t)b[p + 1];
		const char *n = &b[p + 4];
		t.push_back({S(n, n + strnlen(n, 32)), inc, p + 36, c});
		p += 36 + (size_t)c * 16;
		if (p > b.size()) return false;
	}
	int k = -1, found = 0;
	for (size_t i = 0; i < t.size(); i++) if (t[i].n == L"pt") k = (int)i;
	bool done[6] = {};
	for (int guard = 0; k >= 0 && guard < 9; guard++) {
		for (int i = 0; i < t[k].c; i++) {
			char *m = &b[t[k].at + (size_t)i * 16];
			for (int s = 0; s < 6; s++) {
				const char want[4] = {SONS[s].was[0], SONS[s].was[1], 0, 0}, have[4] = {SONS[s].now, 0, 0, 0};
				if (done[s]) continue;
				if (!memcmp(m, want, 4)) memcpy(m, have, 4);
				else if (memcmp(m, have, 4)) continue;
				done[s] = true;
				found++;
			}
		}
		k = t[k].inc - 1;
	}
	return found == 6;
}
static bool Sons(const S &pasta) // devolve se dá para usar tokens-pt.txt
{
	const S f = pasta + L"espeak-ng-data\\phontab";
	const std::string was = Le(f);
	std::string b = was, k = Le(pasta + L"tokens.txt");
	if (k.empty() || !Tabela(b)) return false;
	if (k.back() != '\n') k += '\n';
	for (auto &s : SONS) k += s.now + (" " + std::to_string(s.token) + "\n");
	if (Le(pasta + L"tokens-pt.txt") != k && !Poe(pasta + L"tokens-pt.txt", k)) return false;
	return b == was || Poe(f, b);
}
}
