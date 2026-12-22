// O som separado por programa (no Windows, apps.cpp). Fora dele ainda não há: AppsOn devolve false, e o som do PC sai inteiro pela fonte de sempre.
// A escolha fica desligada, para a tela não prometer um volume por programa. O ícone de um programa (PxIcone) existe no Linux.
#include "porta.h"
#include "../engine.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <util/base.h>
void AppsStart(obs_source *) { blog(LOG_INFO, "Som separado: ainda nao existe nesta plataforma; o som do PC sai inteiro"); }
void AppsStop() {}
void AppsApply() { cfg.sepSnd = false; }
bool AppsTick() { return false; }
bool AppsOn() { return false; }
bool AppHere(const std::wstring &) { return false; }
float AppLevel(const std::wstring &) { return -100; }
float AppsLevel() { return -100; }
bool MusicApp(const std::wstring &exe)
{
	static const std::set<std::wstring> all = {L"spotify", L"deezer", L"deezer-desktop", L"tidal", L"tidal-hifi", L"music", L"itunes", L"amazon music", L"youtube music", L"youtube-music", L"qobuz", L"soundcloud",
		L"cider", L"rhythmbox", L"clementine", L"strawberry", L"audacious", L"lollypop", L"elisa", L"amarok", L"gnome-music", L"io.bassi.amberol", L"amberol", L"cantata", L"deadbeef", L"quodlibet"};
	std::wstring n = exe.substr(exe.find_last_of(L"/\\") + 1);
	for (auto &c : n) c = towlower(c);
	if (n.size() > 4 && !n.compare(n.size() - 4, 4, L".exe")) n.resize(n.size() - 4);
	return all.count(n) != 0;
}

// ---------- o ícone de um programa ----------
namespace fs = std::filesystem;
static std::vector<std::string> Shares()
{
	std::vector<std::string> v;
	const char *home = getenv("HOME"), *mine = getenv("XDG_DATA_HOME"), *dirs = getenv("XDG_DATA_DIRS");
	if (mine && *mine == '/') v.push_back(mine);
	else if (home && *home) v.push_back(std::string(home) + "/.local/share");
	std::string d = dirs && *dirs ? dirs : "/usr/local/share:/usr/share";
	d += ":/var/lib/flatpak/exports/share:/var/lib/snapd/desktop";
	if (home && *home) d += std::string(":") + home + "/.local/share/flatpak/exports/share";
	for (size_t a = 0, e; a < d.size(); a = e + 1) {
		if ((e = d.find(':', a)) == std::string::npos) e = d.size();
		const std::string s = d.substr(a, e - a);
		if (!s.empty() && s[0] == '/' && std::find(v.begin(), v.end(), s) == v.end()) v.push_back(s);
	}
	return v;
}
static std::string Base(const std::string &s) { return s.substr(s.rfind('/') + 1); }
namespace { struct Desk { std::string icon, exec, tries; }; }
static Desk ReadDesk(const fs::path &f)
{
	Desk o;
	std::ifstream in(f);
	std::string l;
	bool on = false;
	while (std::getline(in, l)) {
		if (!l.empty() && l.back() == '\r') l.pop_back();
		if (!l.empty() && l[0] == '[') { if (on) break; on = l == "[Desktop Entry]"; continue; }
		if (!on) continue;
		if (!l.compare(0, 5, "Icon=")) o.icon = l.substr(5);
		else if (!l.compare(0, 8, "TryExec=")) o.tries = Base(l.substr(8));
		else if (!l.compare(0, 5, "Exec=")) {
			// "env A=1 /usr/bin/obs %U": pula o env e as variáveis.
			std::string r = l.substr(5);
			while (!r.empty()) {
				const bool q = r[0] == '"';
				const size_t e = q ? r.find('"', 1) : r.find(' ');
				const std::string w = r.substr(q, e == std::string::npos ? e : e - q);
				r = e == std::string::npos ? "" : r.substr(e + 1);
				while (!r.empty() && r[0] == ' ') r.erase(0, 1);
				if (w.empty() || Base(w) == "env" || w.find('=') != std::string::npos) continue;
				o.exec = Base(w);
				break;
			}
		}
	}
	return o;
}
// O arquivo do ícone com esse nome: o menor que ainda chega no tamanho pedido; senão, o maior que houver.
static std::string IconFile(const std::string &name, int side)
{
	std::error_code ec;
	if (name.empty()) return "";
	if (name[0] == '/') return fs::is_regular_file(name, ec) ? name : "";
	if (name.find('/') != std::string::npos) return "";
	std::string best;
	int got = 0;
	auto offer = [&](const std::string &f, int size) {
		if (got && (got >= side ? size < side || size >= got : size <= got)) return;
		if (fs::is_regular_file(f, ec)) { best = f; got = size; }
	};
	for (auto &s : Shares()) for (const char *t : {"hicolor", "Adwaita", "breeze", "Papirus", "Yaru"}) {
		const fs::path dir = fs::path(s) / "icons" / t;
		for (fs::directory_iterator i(dir, ec), e; !ec && i != e; i.increment(ec)) {
			const std::string z = i->path().filename().string();
			const int size = z == "scalable" ? side : atoi(z.c_str());
			if (size > 0 && z.find("@") == std::string::npos) offer((i->path() / "apps" / (name + (z == "scalable" ? ".svg" : ".png"))).string(), size);
		}
		ec.clear();
	}
	if (best.empty()) for (auto &s : Shares()) for (const char *x : {".png", ".svg"}) if (best.empty()) offer(s + "/pixmaps/" + name + x, 48);
	return best;
}
bool PxIcone(const std::wstring &prog, int side, std::vector<uint32_t> &px, int &w, int &h)
{
#ifdef __linux__
	const std::string f = PxCaminho(prog.c_str());
	std::string name = Base(f), icon;
	if (name.empty()) return false;
	std::error_code ec;
	if (name.size() > 8 && !name.compare(name.size() - 8, 8, ".desktop") && fs::is_regular_file(f, ec)) icon = ReadDesk(f).icon;
	else for (auto &s : Shares()) {
		for (const char *sub : {"/applications", "/applications/kde"}) for (fs::directory_iterator i(s + sub, ec), e; icon.empty() && !ec && i != e; i.increment(ec)) {
			if (i->path().extension() != ".desktop") continue;
			const Desk d = ReadDesk(i->path());
			if (d.exec == name || d.tries == name || i->path().stem().string() == name) icon = d.icon;
		}
		ec.clear();
		if (!icon.empty()) break;
	}
	if (icon.empty()) icon = name; // muitos programas dão ao ícone o próprio nome
	int turn = 1;
	const std::string file = IconFile(icon, side);
	if (file.empty()) return false;
	const std::wstring at = PxCaminhoW(file);
	return file.size() > 4 && !file.compare(file.size() - 4, 4, ".svg") ? PxSvg(at, side, px, w, h) : PxImagem(at.c_str(), px, w, h, turn);
#else
	return false; // Mac: falta ler o .icns de dentro do .app
#endif
}
