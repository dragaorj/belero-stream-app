// O tema que a pessoa cria. Ela escolhe uma cor e o app completa o resto; o lado claro e o escuro andam juntos.
// As contas são feitas em OKLab, onde a mesma distância parece a mesma diferença para o olho.
struct Lab { float l, a, b; };
static float Chroma(const Lab &q) { return sqrtf(q.a * q.a + q.b * q.b); }
static Lab LabOf(unsigned c)
{
	auto f = [&](int s) { const float x = (c >> s & 255) / 255.f; return x <= .04045f ? x / 12.92f : powf((x + .055f) / 1.055f, 2.4f); };
	const float r = f(16), g = f(8), b = f(0);
	const float l = cbrtf(.4122214708f * r + .5363325363f * g + .0514459929f * b), m = cbrtf(.2119034982f * r + .6806995451f * g + .1073969566f * b), s = cbrtf(.0883024619f * r + .2817188376f * g + .6299787005f * b);
	return {.2104542553f * l + .7936177850f * m - .0040720468f * s, 1.9779984951f * l - 2.4285922050f * m + .4505937099f * s, .0259040371f * l + .7827717662f * m - .8086757660f * s};
}
// A cor que a tela não consegue mostrar perde força até caber, sem mudar de tom nem de claridade.
static unsigned RgbOf(const Lab &q)
{
	float v[3];
	auto at = [&](float k) {
		const float a = q.a * k, b = q.b * k, x = q.l + .3963377774f * a + .2158037573f * b, y = q.l - .1055613458f * a - .0638541728f * b, z = q.l - .0894841775f * a - 1.2914855480f * b;
		const float l = x * x * x, m = y * y * y, s = z * z * z;
		v[0] = 4.0767416621f * l - 3.3077115913f * m + .2309699292f * s;
		v[1] = -1.2684380046f * l + 2.6097574011f * m - .3413193965f * s;
		v[2] = -.0041960863f * l - .7034186147f * m + 1.7076147010f * s;
		return min(v[0], min(v[1], v[2])) > -.0008f && max(v[0], max(v[1], v[2])) < 1.0008f;
	};
	if (!at(1)) {
		float lo = 0, hi = 1;
		for (int i = 0; i < 12; i++) { const float k = (lo + hi) / 2; (at(k) ? lo : hi) = k; }
		at(lo);
	}
	unsigned c = 0;
	for (float x : v) { x = min(1.f, max(0.f, x)); c = c << 8 | (unsigned)lroundf(255 * (x <= .0031308f ? x * 12.92f : 1.055f * powf(x, 1 / 2.4f) - .055f)); }
	return c;
}
// A mesma cor com outra claridade, no máximo com essa força e com o tom girado tantos graus.
static unsigned Tone(unsigned c, float l, float most, float spin = 0)
{
	const Lab q = LabOf(c);
	const float f = Chroma(q), k = f > .0001f ? min(f, most) / f : 0, t = spin * 3.14159265f / 180;
	return RgbOf({l, (q.a * cosf(t) - q.b * sinf(t)) * k, (q.a * sinf(t) + q.b * cosf(t)) * k});
}
static bool Night(unsigned c) { return Contrast(0xFF000000 | c, 0xFFFFFFFF) >= Contrast(0xFF000000 | c, 0xFF111216); } // em cima desta cor, a letra é branca
// Como uma cor de um lado fica no outro. dark: vai para o lado escuro.
static unsigned FlipBg(unsigned c, bool dark) { const float l = LabOf(c).l; return dark ? Tone(c, min(.3f, max(.1f, .1f + (1 - l) * .7f)), .07f) : Tone(c, min(.97f, max(.8f, 1 - (l - .1f) / .7f)), .045f); }
static unsigned FlipBlock(unsigned c, bool dark) { const float l = LabOf(c).l; return dark ? Tone(c, min(.36f, .21f + (1 - l) * .6f), .06f) : Tone(c, min(1.f, max(.85f, 1 - (l - .21f) / .6f)), .03f); }
static unsigned FlipLight(unsigned c, bool dark) { const float l = LabOf(c).l; return Tone(c, dark ? min(.56f, max(.3f, l - .25f)) : min(.93f, max(.72f, l + .25f)), .2f); }
static unsigned FlipDye(unsigned c) { const Lab q = LabOf(c); return Chroma(q) > .09f && q.l > .35f && q.l < .8f ? c : FlipBlock(c, !Night(c)); } // bloco de cor viva fica igual nos dois
// A cor de destaque como ela aparece. A que sumiria no bloco clareia ou escurece só o que falta; branco e preto trocam um pelo outro.
static unsigned AccSee(unsigned c, unsigned block)
{
	static unsigned was[3] = {1, 0, 0}; // é pedida em todo desenho, quase sempre a mesma
	if (was[0] == c && was[1] == block) return was[2];
	const Lab q = LabOf(c);
	const bool dark = Night(block), grey = Chroma(q) < .03f;
	const int hi = max(block >> 16 & 255, max(block >> 8 & 255, block & 255)), lo = min(block >> 16 & 255, min(block >> 8 & 255, block & 255));
	const float need = hi - lo > 40 ? 2.5f : dark || grey ? 1.9f : 1.1f; // um pouco acima do limite do SkinMake, que trocaria a cor por branco ou preto
	auto see = [&](unsigned v) { return Contrast(0xFF000000 | v, 0xFF000000 | block) >= need; };
	unsigned o = c;
	if (!see(c)) {
		o = grey ? Tone(c, min(.97f, max(.16f, 1.12f - q.l)), .4f) : dark ? 0xFFFFFF : 0x111216;
		if (!grey) for (float l = q.l; l > .1f && l < .98f; l += dark ? .02f : -.02f) if (const unsigned v = Tone(c, l, .4f); see(v)) { o = v; break; }
	}
	was[0] = c; was[1] = block; was[2] = o;
	return o;
}
// De uma cor só saem o fundo, os blocos, o destaque e as três luzes.
static void MyFill(MySide &s, unsigned c, bool dark)
{
	auto fx = s.fx; // a transparência que a pessoa pôs continua; a segunda cor era do tema antigo
	for (auto &q : fx) q.second &= 0xFE000000;
	s = {};
	s.fx = fx;
	s.bg = dark ? Tone(c, .155f, .05f) : Tone(c, .935f, .04f);
	s.block = dark ? Tone(c, .215f, .045f) : 0xFFFFFF;
	s.acc = c;
	// As outras duas luzes andam para o lado do azul: para o outro lado, no escuro, laranja e amarelo viram barro.
	const Lab q = LabOf(c);
	const float hue = atan2f(q.b, q.a) * 180 / 3.14159265f, way = hue > 75 || hue < -105 ? 1.f : -1.f;
	for (int i = 0; i < 3; i++) s.g[i] = dark ? Tone(c, i ? .42f : .46f, .16f, way * 42 * i) : Tone(c, i ? .83f : .8f, .13f, way * 42 * i);
}
// As luzes de um fundo que ainda é liso: do tom do fundo ou, se ele não tem cor, do destaque.
static void MyGlow(MySide &s, bool dark)
{
	const Lab q = LabOf(s.bg);
	const float f = Chroma(q);
	MySide n;
	MyFill(n, f > .02f ? RgbOf({.7f, q.a / f * .14f, q.b / f * .14f}) : s.acc, dark);
	for (int i = 0; i < 3; i++) if (!(s.own & MY_LIGHT << i)) s.g[i] = n.g[i];
}
static const std::vector<std::wstring> &MyKeys() // os blocos que podem ter cor própria
{
	static const std::vector<std::wstring> v = [] {
		std::vector<std::wstring> o{L"barra", L"pag", L"nav"};
		for (int i = 0; i < PAN_N; i++) o.push_back(PKey(i));
		for (int i = 0; i < 7; i++) o.push_back(L"d" + std::to_wstring(i));
		return o;
	}();
	return v;
}
// Um tema novo, igual ao que está na tela: é nele que a pessoa mexe. Falso quando já são muitos.
static bool MyMake()
{
	if (cfg.looks.size() >= MY_MAX) { Say(L"Dá para ter até 12 temas seus. Apague um para criar outro.", true); return false; }
	const bool dark = AppDark();
	bool now = dark; // o lado que fica na tela
	MyLook t;
	if (const MyLook *q = MyAt(cfg.blend)) t = *q;
	else {
		const unsigned plain[] = {MODES[cfg.mode].base & 0xFFFFFF, Over(MODES[cfg.mode].base, MODES[cfg.mode].panel) & 0xFFFFFF};
		if (cfg.blend >= 0) {
			for (int k = 0; k < 2; k++) {
				const int i = BlendDark(cfg.blend) == (k == 1) ? cfg.blend : Twin(cfg.blend);
				const Blend &q = BLENDS[i];
				MySide &s = t.s[k];
				const int a = cfg.accent != BLENDS[cfg.blend].accent ? cfg.accent : q.accent; // o destaque que a pessoa trocou vai junto
				MyFill(s, AccentOf(a).bg & 0xFFFFFF, k == 1);
				s.bg = q.c[0];
				s.block = q.c[7];
				s.acc = a == 6 ? k ? 0xF4F4F5 : 0x0E0F1A : AccentOf(a).bg & 0xFFFFFF;
				if (q.g[0]) for (int n = 0; n < 3; n++) s.g[n] = q.g[n];
				for (auto &d : MyKeys()) if (const unsigned c = BlendColor(i, d); c != s.block) s.dye[d] = c;
				t.grad = q.g[0] != 0;
			}
		} else {
			MySide &s = t.s[dark], &o = t.s[!dark];
			MyFill(s, AccentOf(cfg.accent).bg & 0xFFFFFF, dark); // a de verdade, sem os tons de cinza da acessibilidade
			s.bg = plain[0];
			s.block = plain[1];
			s.acc = AccentOf(cfg.accent).bg & 0xFFFFFF;
			MyFill(o, s.acc, !dark);
			o.bg = cfg.mode < 2 ? MODES[!cfg.mode].base & 0xFFFFFF : FlipBg(s.bg, !dark);
			o.block = cfg.mode < 2 ? MODES[!cfg.mode].panel & 0xFFFFFF : FlipBlock(s.block, !dark);
			o.acc = s.acc;
		}
		// O que a pessoa já tinha pintado vai junto.
		for (auto &q : Dyes()) if (q.first != L"fundo") {
			const unsigned c = q.second < 0 ? plain[1] : (unsigned)q.second;
			t.s[dark].dye[q.first] = c | MY_HAND;
			t.s[!dark].dye[q.first] = FlipDye(c);
		}
		if (const auto f = Dyes().find(L"fundo"); f != Dyes().end()) {
			const unsigned c = f->second < 0 ? plain[0] : (unsigned)f->second;
			t.grad = false;
			now = Night(c);
			if (now != dark) t.s[now] = t.s[dark]; // o fundo já tinha sido pintado com a claridade do outro lado
			else t.s[!now].bg = FlipBg(c, !now);
			t.s[now].bg = c;
		}
		if (!t.grad) for (int k = 0; k < 2; k++) MyGlow(t.s[k], k == 1);
	}
	const std::wstring base = Tr(L"Meu tema");
	for (int n = 1;; n++) {
		t.name = n > 1 ? base + L" " + std::to_wstring(n) : base;
		if (std::none_of(cfg.looks.begin(), cfg.looks.end(), [&](auto &q) { return q.name == t.name; })) break;
	}
	t.id = MyId(cfg.looks);
	cfg.looks.insert(cfg.looks.begin(), t);
	if (now != dark) cfg.sysMode = false;
	BlendSet(MY_B + 2 * t.id + now);
	return true;
}
static void MyShow(bool fade);
// Uma parte do tema em uso ganha esta cor; -1 tira a cor própria de um bloco. O outro lado acompanha, menos no que a pessoa já escolheu lá.
static void MySet(const std::wstring &k, int c)
{
	MyLook *t = MyAt(cfg.blend);
	if (!t || (c < 0 && (k == L"tudo" || k == L"fundo" || k == L"blocos" || k == L"cor" || k[0] == L'l'))) return; // só um bloco pode ficar sem cor própria
	bool d = cfg.blend & 1;
	if (k.back() == L':') { // a segunda cor de um bloco
		const std::wstring b = k.substr(0, k.size() - 1);
		if (c >= 0) for (int i = 0; i < 2; i++) t->s[i].fx[b] = (MyFx(t->s[i], b) & 0xFE000000) | MY_TWO | (i == d ? (unsigned)c : FlipDye(c));
		MyShow(false);
		return;
	}
	if (k == L"tudo") {
		const Lab q = LabOf(c);
		if (Chroma(q) < .04f && (q.l < .3f || q.l > .9f)) d = q.l < .3f; // preto ou branco: o tema inteiro vai para esse lado
		for (int i = 0; i < 2; i++) MyFill(t->s[i], c, i == 1);
	} else if (k == L"fundo") {
		d = Night(c); // clareou ou escureceu de vez: é o outro lado do tema que a pessoa está pintando
		t->s[d].bg = c;
		t->s[d].own |= MY_BG;
		if (!(t->s[!d].own & MY_BG)) t->s[!d].bg = FlipBg(c, !d);
	} else if (!k.compare(0, 3, L"luz")) {
		const int i = (k[3] - L'0') % 3;
		if (const float l = LabOf(c).l; d ? l > .54f : l < .66f) c = Tone(c, d ? .54f : .66f, .4f); // luz clara no escuro, ou escura no claro, não deixaria ler
		t->s[d].g[i] = c;
		t->s[d].own |= MY_LIGHT << i;
		if (!(t->s[!d].own & MY_LIGHT << i)) t->s[!d].g[i] = FlipLight(c, !d);
	} else if (k == L"blocos") {
		for (int i = 0; i < 2; i++) for (auto q = t->s[i].dye.begin(); q != t->s[i].dye.end();) {
			auto o = t->s[!i].dye.find(q->first);
			q = q->second & MY_HAND || (o != t->s[!i].dye.end() && o->second & MY_HAND) ? std::next(q) : t->s[i].dye.erase(q);
		}
		t->s[d].block = c;
		t->s[d].own |= MY_BLOCK;
		if (!(t->s[!d].own & MY_BLOCK)) t->s[!d].block = FlipBlock(c, !d);
	} else if (k == L"cor") {
		t->s[d].acc = c;
		t->s[d].own |= MY_ACC;
		if (!(t->s[!d].own & MY_ACC)) t->s[!d].acc = c;
	} else {
		auto &a = t->s[d].dye, &b = t->s[!d].dye;
		const auto o = b.find(k);
		const bool his = o != b.end() && o->second & MY_HAND;
		if (c < 0) { a.erase(k); if (!his) b.erase(k); }
		else { a[k] = c | MY_HAND; if (!his) b[k] = FlipDye(c); }
	}
	if (!t->grad) for (int i = 0; i < 2; i++) MyGlow(t->s[i], i == 1);
	if (d != ((cfg.blend & 1) != 0)) cfg.sysMode = false; // trocou de lado pela cor: não é mais o Windows que escolhe
	cfg.blend = MY_B + 2 * t->id + d;
	MyShow(false);
}
// A cor que uma parte tem agora, com qualquer tema.
static unsigned PartColor(const std::wstring &k)
{
	if (const MyLook *t = MyAt(cfg.blend)) return MyColor(t->s[cfg.blend & 1], k);
	if (k == L"cor" || k == L"tudo") return AccentOf(cfg.accent).bg & 0xFFFFFF;
	if (k[0] == L'l') return cfg.blend >= 0 ? BLENDS[cfg.blend].g[(k[3] - L'0') % 3] : 0;
	if (k == L"blocos" && cfg.blend >= 0) return BLENDS[cfg.blend].c[7];
	const int c = k == L"blocos" ? -1 : DyeOf(k);
	const Mode &m = MODES[cfg.mode];
	return c >= 0 ? c : (k == L"fundo" ? m.base : Over(m.base, m.panel)) & 0xFFFFFF;
}
static bool GradOn() // o fundo de agora tem as três luzes?
{
	if (const MyLook *t = MyAt(cfg.blend)) return t->grad;
	return cfg.blend >= 0 && BLENDS[cfg.blend].g[0] && Dyes().find(L"fundo") == Dyes().end();
}
// Mexeu num tema pronto? Nasce um tema da pessoa, igual a ele, e a mudança entra nesse.
static bool MyOwn()
{
	if (MyAt(cfg.blend)) return true;
	if (!MyMake()) return false;
	Say(L"Este tema agora é seu.");
	return true;
}
static void PartSet(int c)
{
	if (naming == NAME_HEX) naming = -1;
	if ((unsigned)c == PartColor(dyeKey)) { // a mesma cor de novo não refaz o tema por cima do que a pessoa já ajustou
		const MyLook *t = MyAt(cfg.blend);
		if (dyeKey != L"tudo" || (t && (t->s[0].own | t->s[1].own || !t->s[0].dye.empty() || !t->s[1].dye.empty()))) return;
	}
	if (MyOwn()) MySet(dyeKey, c);
}
// O quadro da cor de destaque, na primeira aba: num tema da pessoa ele mexe nessa parte do tema.
static void AccBox()
{
	hueOf = MyAt(cfg.blend) ? &dyePick : &cfg.accRgb;
	if (hueOf != &dyePick) return;
	dyeKey = L"cor";
	if (dragId.empty()) dyePick = PartColor(dyeKey);
}
static unsigned arDye;
static void ArtDyed();
static void HueDone() // o quadro de cor andou
{
	if (hueOf == &arDye) { ArtDyed(); return; }
	// Cada passo do arraste parte de como o tema estava no começo: passar pelo claro a caminho do escuro não estraga o lado claro.
	static MyLook seed;
	static int side;
	static bool sys;
	const bool first = grabNew;
	grabNew = false;
	if (hueOf != &dyePick || (!MyAt(cfg.blend) && dyePick == PartColor(dyeKey)) || !MyOwn()) return; // a mesma cor de um tema pronto não cria nada
	MyLook *t = MyAt(cfg.blend);
	if (first || seed.id != t->id) { seed = *t; side = cfg.blend; sys = cfg.sysMode; }
	else { *t = seed; cfg.blend = side; cfg.sysMode = sys; }
	const bool same = dyePick == PartColor(dyeKey);
	PartSet((int)dyePick);
	if (same) MyShow(false); // voltou ao ponto de partida: a tela também
}
// Fundo liso ou com as três luzes.
static void MyGrad(bool on)
{
	if (!MyOwn()) return;
	MyAt(cfg.blend)->grad = on;
	if (!on && dyeKey[0] == L'l') dyeKey = L"fundo";
	MyShow(true);
	DyePick(dyeKey);
	SaveCfg();
}
// Os efeitos de um bloco. "Tema inteiro" vale para todos os blocos.
static std::wstring FxKey() { std::wstring k = dyeKey; if (k.back() == L':') k.pop_back(); return k == L"tudo" ? L"blocos" : k; }
static bool FxCan() { const std::wstring k = FxKey(); return k != L"fundo" && k != L"cor" && k[0] != L'l'; }
static unsigned FxNow()
{
	const MyLook *t = MyAt(cfg.blend);
	if (!t) return 0;
	const MySide &s = t->s[cfg.blend & 1];
	const std::wstring k = FxKey();
	if (s.fx.count(k) || s.fx.count(L"blocos")) return MyFx(s, k);
	return t->grad && MyColor(s, k) == s.block && Airy(Bl(cfg.blend)) ? 40u << 25 : 0; // no degradê, os blocos já deixam passar um pouco da luz
}
static void FxClear(int pc) // quanto do fundo passa através do bloco, de 0 a 100
{
	if (!MyOwn()) return;
	MyLook *t = MyAt(cfg.blend);
	const std::wstring k = FxKey();
	for (MySide &s : t->s) {
		s.fx[k] = (MyFx(s, k) & 0x1FFFFFF) | (unsigned)pc << 25;
		if (k == L"blocos") for (auto &q : s.fx) q.second = (q.second & 0x1FFFFFF) | (unsigned)pc << 25;
	}
	MyShow(false);
}
static void FxTwo(bool on) // o bloco com uma cor ou com duas
{
	if (!MyOwn()) return;
	MyLook *t = MyAt(cfg.blend);
	const std::wstring k = FxKey();
	for (int i = 0; i < 2; i++) {
		MySide &s = t->s[i];
		const unsigned c = MyColor(s, k == L"blocos" ? L"pag" : k), keep = MyFx(s, k) & 0xFE000000;
		const Lab q = LabOf(c);
		const unsigned to = Chroma(q) > .05f ? Tone(c, q.l, .2f, 60) : Tone(s.acc, i ? min(.46f, q.l + .2f) : max(.8f, q.l - .14f), .13f);
		s.fx[k] = keep | (on ? MY_TWO | to : 0);
	}
	DyePick(on ? k + L":" : k);
	MyShow(true);
	SaveCfg();
}
// Um tema sorteado: as cores combinam entre si, mas cada bloco pode sair de um jeito.
static void MyLuck()
{
	if (!MyOwn()) return;
	static std::mt19937 r{std::random_device{}()};
	auto any = [&](float a, float b) { return a + (b - a) * (r() % 1000) / 999.f; };
	static float last = -1;
	float h;
	do h = any(0, 360); while (last >= 0 && fabsf(h - last) < 50);
	last = h;
	auto dot = [&](float l, float f, float at) { const float t = at * 3.14159265f / 180; return RgbOf({l, cosf(t) * f, sinf(t) * f}); };
	MyLook *t = MyAt(cfg.blend);
	const float step = r() % 2 ? any(35, 70) : any(110, 150);
	const unsigned c = dot(any(.68f, .84f), .2f, h);
	for (int i = 0; i < 2; i++) { t->s[i].fx.clear(); MyFill(t->s[i], c, i == 1); for (int n = 1; n < 3; n++) t->s[i].g[n] = dot(i ? .42f : .83f, i ? .15f : .11f, h + step * n); }
	t->grad = r() % 4 != 0;
	const unsigned clear = t->grad ? 25 + r() % 45 : 0;
	std::vector<std::wstring> k;
	for (int p = 0; p < 5; p++) if ((hostOn ? slotWas : slotR)[p].Width > 1) k.push_back(PKey(p));
	k.push_back(L"barra");
	std::shuffle(k.begin(), k.end(), r);
	for (int i = 0; i < 2; i++) if (clear) t->s[i].fx[L"blocos"] = clear << 25;
	for (size_t n = 0; n < min<size_t>(k.size(), 2); n++) {
		const float at = h + step * (n + 1), hue = fmodf(at + 720, 360), l = hue > 55 && hue < 140 ? any(.8f, .88f) : any(.5f, .66f); // amarelo escuro vira cor de lama
		const unsigned a = dot(l, .19f, at), b = dot(l, .19f, at + 50);
		const bool two = n == 0 || r() % 2;
		for (MySide &s : t->s) { s.dye[k[n]] = a | MY_HAND; s.fx[k[n]] = (two ? MY_TWO | b : 0u) | (n ? clear / 2 << 25 : 0u); }
	}
	DyePick(L"tudo");
	MyShow(true);
	SaveCfg();
	Say(L"Não gostou? Sorteie de novo ou aperte Desfazer.");
}
static void MyUse(int id)
{
	if (!MyAt(MY_B + 2 * id)) return;
	naming = -1;
	cfg.sysMode = false;
	BlendSet(MY_B + 2 * id + AppDark());
	DyePick(dyeKey);
	SaveCfg();
}
// O botão de criar: copia o que está na tela e abre a página já no tema novo.
static void MyNew(bool go) // go: abre a página; no painel da home a pessoa já está nela
{
	if (!MyMake()) return;
	naming = -1;
	Say(L"Tema criado. Agora escolha as cores.");
	DyePick(L"tudo");
	lookTab = 3;
	SaveCfg();
	if (go && page != PG_LOOK) Go(PG_LOOK);
	Redraw();
}
static void MyCopy(int id)
{
	if (cfg.looks.size() < MY_MAX) MyUse(id);
	MyNew(false); // com a lista cheia, só avisa
}
static void MyDrop(int id)
{
	const auto i = std::find_if(cfg.looks.begin(), cfg.looks.end(), [&](auto &q) { return q.id == id; });
	if (i == cfg.looks.end()) return;
	const bool on = MyAt(cfg.blend) == &*i, dark = AppDark();
	naming = -1;
	StartFade();
	cfg.looks.erase(i);
	if (on) { cfg.accent = 0; ThemeSet(dark ? 0 : 1); DyePick(dyeKey[0] == L'l' ? L"fundo" : dyeKey); }
	SaveCfg();
	Say(L"Tema apagado.");
}
static void MyAsk(int id) { Confirm(L"Apagar este tema?", L"Apagar", [id] { MyDrop(id); }); }
static int myNamed; // o tema que está ganhando nome
static void MyName(int id) { if (const MyLook *q = MyAt(MY_B + 2 * id)) { myNamed = id; NameStart(NAME_LOOK, q->name); } }
static void MyNamed(int i, std::wstring t) // terminou de escrever o nome do tema ou o código da cor
{
	naming = -1;
	SetFocus(wnd);
	if (i == NAME_LOOK) {
		for (wchar_t &c : t) if (c == L'|' || c < 32) c = L' ';
		while (!t.empty() && iswspace(t[0])) t.erase(0, 1);
		if (t.size() > 24) t.resize(t[23] >= 0xD800 && t[23] < 0xDC00 ? 23 : 24); // sem partir um emoji no meio
		if (MyLook *q = MyAt(MY_B + 2 * myNamed); q && !t.empty()) { q->name = t; SaveCfg(); Say(L"Pronto, trocado."); }
		Redraw();
		return;
	}
	std::wstring h;
	for (wchar_t c : t) if (c != L'#' && !iswspace(c)) h += c;
	if (h.size() == 3) h = {h[0], h[0], h[1], h[1], h[2], h[2]};
	if (h.size() != 6 || h.find_first_not_of(L"0123456789abcdefABCDEF") != h.npos) { Say(L"Escreva a cor assim: #C0FF2C", true); return; }
	StartFade();
	PartSet((int)wcstoul(h.c_str(), nullptr, 16));
	DyePick(dyeKey);
	SaveCfg();
	Redraw();
}
static const wchar_t *LUZ[] = {L"Cor do fundo", L"Luz de cima", L"Luz do lado", L"Luz de baixo"};
static const wchar_t *MyTip(const std::wstring &id)
{
	if (!id.compare(0, 5, L"mtluz")) return LUZ[_wtoi(id.c_str() + 5) & 3];
	return id == L"mtnome" ? L"Mudar o nome" : id == L"mtcopia" ? L"Duplicar" : id == L"mtapaga" ? L"Apagar" : id == L"mtcodigo" ? L"Código da cor" : id == L"mtclaro" ? L"Quanto do fundo aparece através do bloco" : id == L"mtsorte" ? L"Monta um tema com cores que combinam" : nullptr;
}
// O cartão pequeno de um tema: o fundo dele, um bloco com letra e a cor de destaque.
static void LookCard(const std::wstring &id, const Blend &q, RectF r, const std::wstring &name, bool on, bool raw)
{
	const bool low = r.Height < 70, tag = r.Height < 50; // baixinho: só cabe um traço; mais ainda, só o nome e a bolinha do destaque
	const float in = r.Height - 42;
	{
		Dye d(q.c[7], q.accent, Airy(q));
		if (q.g[0]) GroundCard(q, r);
		else Fill(r, 16, 0xFF000000 | q.c[0]);
		if (tag) Fill(RectF(r.X + 11, r.Y + r.Height / 2 - 6, 12, 12), 6, A().bg);
		else {
		Fill(RectF(r.X + 10, r.Y + 8, r.Width - 20, in), 10, M().panel);
		Fill(RectF(r.X + 20, r.Y + (low ? 8 + in / 2 - 4 : 17), min(r.Width * .36f, r.Width - 84), low ? 7.f : 9.f), 5, M().text);
		if (!low) Fill(RectF(r.X + 20, r.Y + 31, r.Width * .24f, 7), 4, M().soft);
		Fill(RectF(r.GetRight() - 56, r.Y + 8 + in / 2 - (low ? 5 : 9), 36, low ? 10.f : 18.f), 10, A().bg);
		}
	}
	const RectF nr = tag ? RectF(r.X + 29, r.Y, r.Width - 37, r.Height) : RectF(r.X + (r.Width < 110 ? 9 : 12), r.GetBottom() - 31, r.Width - (r.Width < 110 ? 14 : 20), 28);
	rawText = raw;
	Txt(name, nr, FitSize(raw ? name : Tr(name), nr, 13, SEMI, false), SEMI, Night(q.c[0]) ? 0xFFFFFFFF : 0xFF111216);
	rawText = false;
	if (on) { RectF o = r; o.Inflate(4, 4); Stroke(o, 20, A().bg, 3); }
	Ring(id, r, 16);
}
static void HexField(RectF r, unsigned now) // o código da cor, que dá para escrever
{
	if (naming == NAME_HEX) { EditAt(E_NAME, r); return; }
	wchar_t hex[16];
	swprintf_s(hex, L"#%06X", now);
	Fill(r, 12, M().block);
	Hover(L"mtcodigo", r, 12);
	Fill(RectF(r.X + 10, r.Y + 10, 22, 22), 11, 0xFF000000 | now);
	Stroke(RectF(r.X + 10, r.Y + 10, 22, 22), 11, M().border, 1);
	Txt(hex, RectF(r.X + 42, r.Y, r.Width - 48, 42), 14, SEMI, M().text);
	Ring(L"mtcodigo", r, 12);
	Add(L"mtcodigo", r, [t = std::wstring(hex)] { NameStart(NAME_HEX, t); });
}
// O que aparece dentro de cada bloco da miniatura: um desenho simples do bloco de verdade, com as cores dele.
static void NvMini(std::vector<std::pair<std::wstring, RectF>> &out, RectF &prev, RectF &rail);
static void MiniIn(const std::wstring &k, RectF r, float z)
{
	if (r.Width < 26 || r.Height < 14) return;
	Region was;
	G->GetClip(&was);
	G->SetClip(r, CombineModeIntersect);
	const DWORD soft = Fade(M().soft, .55f), faint = Fade(M().soft, .3f);
	const float u = max(3.f, 9 * z), pad = max(5.f, 20 * z), x = r.X + pad, w = r.Width - 2 * pad, e = r.GetBottom();
	auto line = [&](float lx, float ly, float lw, DWORD c, float h = 0) { h = h ? h : u; if (lw > 1) Fill(RectF(lx, ly, lw, h), h / 2, c); };
	if (k == L"barra" && r.Height > r.Width) { // a barra do lado, do visual novo
		const float d = r.Width * .62f, st = r.Width * .82f, bx = r.X + (r.Width - d) / 2;
		for (int i = 0; i < 8 && r.Y + r.Width * .2f + i * st + d < e - 4 * st; i++) Fill(RectF(bx, r.Y + r.Width * .2f + i * st, d, d), d / 2, i ? M().raised : SelBg());
		for (int i = 0; i < 4; i++) Fill(RectF(bx, e - r.Width * .2f - d - i * st, d, d), d / 2, i == 3 ? Mix(M().raised, CafeTone(), .5f) : M().raised);
	} else if (k == L"barra") {
		const float d = r.Height * .56f, y = r.Y + (r.Height - d) / 2;
		const int n = (int)min(7.f, r.Width * .3f / (d * 1.2f));
		for (int i = 0; i < n; i++) Fill(RectF(x + i * d * 1.2f, y, d, d), d / 2, i == 1 ? SelBg() : M().raised);
		const float go = r.Width * .125f, right = r.GetRight() - r.Height * .2f;
		const RectF b(right - go, r.Y + r.Height * .18f, go, r.Height * .64f);
		Fill(b, 99, A().bg);
		line(b.X + go * .22f, b.Y + b.Height / 2 - u * .45f, go * .56f, A().fg, u * .9f);
		for (int i = 0; i < 3; i++) { const RectF q(b.X - (i + 1) * (r.Width * .083f), y, r.Width * .075f, d); Fill(q, 99, M().raised); line(q.X + q.Width * .25f, q.Y + d / 2 - u * .4f, q.Width * .5f, soft, u * .8f); }
	} else {
		const float th = max(12.f, 34 * z);
		float y = r.Y + max(3.f, 12 * z);
		if (r.Width > 54) Txt(DyeName(k), RectF(r.X + pad * .8f, y, r.Width - pad, th), min(18.f, max(11.f, 22 * z)), SEMI, M().text);
		y += th + 10 * z;
		if (k == L"p0" && Novo() && r.Width > r.Height) { // as cenas em cartões, um do lado do outro
			const float ch = min(e - y - 34 * z, 96 * z), cw = ch * 16 / 9;
			for (int i = 0; i < 5 && x + (i + 1) * cw + i * 12 * z < r.GetRight() - pad * .5f && ch > 8; i++) {
				const RectF q(x + i * (cw + 12 * z), y, cw, ch);
				Fill(q, 12 * z, M().block);
				if (!i) Stroke(q, 12 * z, SelBg(), max(1.5f, 3 * z));
				line(q.X + 4 * z, q.GetBottom() + 9 * z, cw * .6f, i ? soft : M().text, u * .8f);
			}
		} else if (k == L"p1" && Novo()) { // o som deitado
			for (int i = 0; i < 4 && y + 34 * z < e; i++, y += 58 * z) {
				Fill(RectF(x, y, 36 * z, 36 * z), 18 * z, M().raised);
				line(x + 50 * z, y + 5 * z, w * .3f, M().text, u * .8f);
				line(x + 50 * z, y + 24 * z, w - 50 * z, faint, u * .7f);
				line(x + 50 * z, y + 24 * z, (w - 50 * z) * (.9f - .14f * (i % 3)), M().text, u * .7f);
			}
		} else if (k == L"p0") {
			const float h = 60 * z, st = 66 * z;
			for (int i = 0; i < 4 && y + h < e; i++, y += st) {
				if (!i) Fill(RectF(r.X + pad * .6f, y, r.Width - pad * 1.2f, h), 16 * z, SelBg());
				Fill(RectF(x, y + 11 * z, 56 * z, 38 * z), 8 * z, i ? M().raised : Fade(SelFg(), .3f));
				line(x + 68 * z, y + 15 * z, min(w * .42f, w - 74 * z), i ? M().text : SelFg());
				line(x + 68 * z, y + 34 * z, min(w * .3f, w - 74 * z), i ? soft : Fade(SelFg(), .6f), u * .8f);
			}
			y += 34 * z; for (int i = 0; i < 3 && y + 20 * z < e; i++, y += 44 * z) { line(x, y, w * .45f, soft); Fill(RectF(r.GetRight() - pad - 18 * z, y - 4 * z, 17 * z, 17 * z), 9 * z, faint); }
		} else if (k == L"p1") {
			const int n = max(1, (int)(w / (100 * z)));
			const float st = w / n;
			for (int i = 0; i < n; i++) {
				const RectF q(x + i * st, y, st - 8 * z, e - y - pad * .7f);
				if (q.Height < 12) break;
				Fill(q, 14 * z, M().block);
				const float top = q.Y + 18 * z, hh = q.Height - 36 * z, lx = q.X + q.Width * .36f, at = hh * (.18f + .16f * (i % 3));
				line(q.X + q.Width * .62f, top, 8 * z, faint, hh);
				line(q.X + q.Width * .62f, top + hh * .45f, 8 * z, M().ok, hh * .55f);
				line(lx, top, 6 * z, M().raised, hh);
				line(lx, top + at, 6 * z, A().bg, hh - at);
				Fill(RectF(lx - 7 * z, top + at - 10 * z, 20 * z, 20 * z), 10 * z, DarkMode() ? 0xFFFFFFFF : A().bg);
			}
		} else if (k == L"p2") {
			for (int i = 0; i < 2 && y + 40 * z < e; i++, y += 50 * z) { Fill(RectF(x, y, w - 50 * z, 42 * z), 12 * z, M().block); line(x + 14 * z, y + 17 * z, w * .4f, faint); Fill(RectF(r.GetRight() - pad - 42 * z, y, 42 * z, 42 * z), 21 * z, M().raised); }
		} else if (k == L"p3") {
			static const DWORD dot[] = {0xFF9146FF, 0xFFFF3B30, 0xFF53FC18};
			for (int i = 0; i < 3 && y + 30 * z < e; i++, y += 50 * z) {
				Fill(RectF(x, y + 3 * z, 24 * z, 24 * z), 7 * z, dot[i]);
				line(x + 36 * z, y + 11 * z, w * .24f, M().text);
				const RectF t(r.GetRight() - pad - 44 * z, y + 2 * z, 44 * z, 26 * z);
				Fill(t, 13 * z, i < 2 ? A().bg : M().raised);
				Fill(RectF(i < 2 ? t.GetRight() - 23 * z : t.X + 3 * z, t.Y + 3 * z, 20 * z, 20 * z), 10 * z, i < 2 ? A().fg : 0xFFFFFFFF);
			}
		} else {
			static const DWORD who[] = {0xFF4DA8FF, 0xFFFF7AB8, 0xFF4BD27A, 0xFFFFB13D};
			const bool chat = k == L"p4";
			const float foot = e - pad * .7f - 44 * z;
			for (int i = 0; y + 16 * z < (chat ? foot - 8 * z : e); i++, y += 34 * z) {
				const float a = w * (.16f + .05f * (i % 3));
				line(x, y, a, chat ? who[i % 4] : M().text);
				line(x + a + 8 * z, y, min(w - a - 8 * z, w * (.3f + .13f * (i * 7 % 4))), soft);
			}
			if (chat && foot > r.Y + 40 * z) { Fill(RectF(x, foot, w - 52 * z, 44 * z), 12 * z, M().block); line(x + 14 * z, foot + 18 * z, w * .34f, faint); Fill(RectF(r.GetRight() - pad - 44 * z, foot, 44 * z, 44 * z), 22 * z, M().raised); }
		}
	}
	G->SetClip(&was);
}
// A prévia da live na miniatura: uma cena colorida com a webcam no canto.
static void MiniLive(RectF r, float z)
{
	if (r.Width < 8 || Skip(r)) return;
	const float rad = 14 * z;
	GraphicsPath p;
	RoundPath(p, r, rad);
	LinearGradientBrush b(PointF(r.X, r.Y - 1), PointF(r.X, r.GetBottom() + 1), Color(0xFF2B2350), Color(0xFFE08A5E));
	Color c[] = {Color(0xFF1C1A3C), Color(0xFF5B3F86), Color(0xFFD9738A), Color(0xFFF0A766)};
	REAL at[] = {0, .45f, .8f, 1};
	b.SetInterpolationColors(c, at, 4);
	G->FillPath(&b, &p);
	Region was;
	G->GetClip(&was);
	G->SetClip(&p, CombineModeIntersect);
	const float s = r.Height * .2f;
	Fill(RectF(r.X + r.Width * .62f, r.Y + r.Height * .34f, s, s), s / 2, 0xFFFFE3B0);
	auto hill = [&](float a, float t, float e, DWORD k) { PointF q[] = {{r.X + r.Width * a, r.GetBottom() + 1}, {r.X + r.Width * (a + e) / 2, r.Y + r.Height * t}, {r.X + r.Width * e, r.GetBottom() + 1}}; SolidBrush f((Color(k))); G->FillPolygon(&f, q, 3); };
	hill(.3f, .46f, .98f, 0xFF4A2F63); hill(-.15f, .38f, .56f, 0xFF33224F); hill(.52f, .66f, 1.2f, 0xFF231939);
	G->SetClip(&was);
	const RectF cam(r.X + r.Width * .04f, r.GetBottom() - r.Height * .32f - r.Width * .03f, r.Height * .32f * 16 / 9, r.Height * .32f);
	Fill(cam, 10 * z, 0xFF15161A);
	Icon(L"\uE77B", cam, cam.Height * .5f, 0xFFE8E8EC);
	Stroke(cam, 10 * z, 0x66FFFFFF, 1);
}
// Os temas da pessoa em cima; embaixo, uma miniatura do app para clicar e as cores da parte escolhida. Devolve onde terminou.
static float LookMine(float x, float y, float w, float end)
{
	const MyLook *my = MyAt(cfg.blend);
	const bool nv = Novo();
	const float sW = nv ? 1440.f : slotW, sH = nv ? 900.f : slotH; // o tamanho do app que a miniatura desenha
	if (dyeKey[0] == L'l' && dragId.empty() && !GradOn()) DyePick(L"fundo"); // fundo liso não tem luz para escolher
	const bool room = cfg.looks.size() < MY_MAX, side = w >= 560;
	const int n = (int)cfg.looks.size() + room, per = hostOn ? 2 : w < 700 && n < 9 ? 4 : 6;
	static int rows = 1;
	if (dragId.empty()) rows = (n + per - 1) / per; // no meio de um arraste, nada sai do lugar
	const float cw = (w - 12 * (per - 1)) / per, ch = hostOn ? 76.f : rows > 2 ? 36.f : rows > 1 ? 58.f : 80.f;
	for (int i = 0; i < min(n, rows * per); i++) {
		RectF r(x + (i % per) * (cw + 12), y + (i / per) * (ch + 12), cw, ch);
		if (room && !i) {
			const std::wstring id = L"mtnovo";
			Shrink z(id, r);
			Hover(id, r, 16);
			Dashed(r, 16, M().faint);
			const float tw = min(cw - 40, TextW(L"Criar tema", 14, SEMI)), tx = r.X + (cw - tw - 24) / 2;
			Icon(L"\uE710", RectF(tx, r.Y, 16, ch), 14, M().text);
			Txt(L"Criar tema", RectF(tx + 24, r.Y, tw + 4, ch), 14, SEMI, M().text);
			Ring(id, r, 16);
			Add(id, r, [go = !hostOn] { MyNew(go); });
			continue;
		}
		const MyLook &t = cfg.looks[i - room];
		const int b = MY_B + 2 * t.id + AppDark();
		const std::wstring id = L"mttema" + std::to_wstring(i - room);
		LookCard(id, Bl(b), r, t.name, cfg.blend == b, true);
		Add(id, r, [q = t.id] { MyUse(q); });
	}
	y += rows * (ch + 12) + 4;
	// O nome do tema em uso e o que dá para fazer com ele.
	if (my && naming == NAME_LOOK) {
		const float fw = min(w - 106, 340.f);
		EditAt(E_NAME, RectF(x, y, fw, 42));
		Button(L"mtok", RectF(x + fw + 8, y, 98, 42), L"Salvar", 1, NameDone);
	} else {
		const std::wstring name = my ? my->name : cfg.blend >= 0 ? BlendName(cfg.blend) : Tr(MODES[cfg.mode].name);
		const float bw = my ? 88.f : !cfg.dye.empty() ? min(w * .5f, TextW(L"Tirar as cores dos blocos", 15, SEMI) + 40) : 0.f;
		rawText = true;
		const float tw = min(w - bw - (my ? 48 : 12), TextW(name, 18, SEMI) + 4);
		Txt(name, RectF(x, y, tw, 42), 18, SEMI, M().text);
		rawText = false;
		if (my) {
			RoundIcon(L"mtnome", RectF(x + tw + 8, y + 4, 34, 34), L"\uE70F", [q = my->id] { MyName(q); });
			RoundIcon(L"mtcopia", RectF(x + w - 82, y + 2, 38, 38), L"\uE8C8", [go = !hostOn] { MyNew(go); });
			RoundIcon(L"mtapaga", RectF(x + w - 38, y + 2, 38, 38), L"\uE74D", [q = my->id] { MyAsk(q); });
		} else if (bw > 0) Button(L"bllimpa", RectF(x + w - bw, y, bw, 42), L"Tirar as cores dos blocos", 0, [] { StartFade(); cfg.dye.clear(); DyePick(dyeKey); SaveCfg(); Redraw(); });
	}
	y += 54;
	// As partes. Com espaço, a miniatura fica grande, as partes numa lista do lado e as cores embaixo dela.
	static const wchar_t *PART[] = {L"tudo", L"fundo", L"blocos", L"cor", L"barra", L"pag", L"nav"};
	const bool stage = !hostOn && w >= 760 && end - y >= 470;
	const float under = stage ? 226.f : side ? 62.f : 0.f; // o que fica guardado embaixo da miniatura
	RectF part[7];
	float lw = stage ? w : side ? min(760.f, roundf(w * .5f)) : w, mw = lw, mh = 0, chips = 0;
	if (stage) {
		mh = min(end - y - under, (w - 16 - 190) * sH / sW);
		mw = mh * sW / sH;
		const float px = x + mw + 16, pw = min(300.f, w - mw - 16), st = min(50.f, (mh + 6) / 8); // a oitava linha é o botão de sortear
		for (int i = 0; i < 7; i++) part[i] = RectF(px, y + i * st, pw, st - 6);
	} else {
		float cz[7];
		for (int i = 0; i < 7; i++) cz[i] = TextW(DyeName(PART[i]), 13, SEMI) + 40;
		for (int again = 0; again < 2; again++) {
			float used[7] = {};
			int last = 0;
			for (int i = 0; i < 7; i++) {
				int l = 0;
				while (used[l] > 0 && used[l] + cz[i] > lw) l++; // cada um entra na primeira linha em que cabe
				part[i] = RectF(x + used[l], l * 42.f, min(cz[i], lw), 36);
				used[l] += min(cz[i], lw) + 6;
				last = max(last, l);
			}
			chips = last * 42.f + 36;
			mw = lw;
			mh = mw * sH / sW;
			const float most = side ? max(130.f, end - y - chips - 12 - under) : 260.f;
			if (mh > most) { mw = most * sW / sH; mh = most; }
			if (side) lw = max(mw, min(lw, 340.f)); // a miniatura parou de crescer: o resto da largura vai para as cores
		}
		for (RectF &r : part) r.Y += y + mh + 12;
	}
	const float z = mw / sW;
	const bool picking = dyeKey[0] == L'l';
	const std::wstring key = dyeKey.back() == L':' ? dyeKey.substr(0, dyeKey.size() - 1) : dyeKey; // a parte, também quando a segunda cor dela está aberta
	auto pick = [&](const std::wstring &k, RectF r, float rad) {
		const std::wstring id = L"blo" + k;
		{
			Dye d(k);
			if (k != L"fundo") Body(r, rad);
			else if (const Blend q = Bl(max(0, cfg.blend)); cfg.blend >= 0 && q.g[0] && !cfg.solid && !cfg.contrast && Dyes().find(k) == Dyes().end()) GroundCard(q, r);
			else Fill(r, rad, M().base | 0xFF000000);
			if (k != L"fundo") MiniIn(k, r, z);
		}
		Hover(id, r, rad);
		if (key == k || (picking && k == L"fundo")) Stroke(r, rad, A().bg, 2.5f);
		Ring(id, r, rad);
		Add(id, r, [k] { DyePick(k); Redraw(); });
	};
	auto at = [&](RectF r) { return RectF(x + r.X * z, y + r.Y * z, r.Width * z, r.Height * z); };
	pick(L"fundo", RectF(x, y, mw, mh), 16);
	Stroke(RectF(x, y, mw, mh), 16, M().border, 1);
	std::vector<std::pair<std::wstring, RectF>> nvs;
	RectF nvp, nvr;
	if (nv) NvMini(nvs, nvp, nvr);
	if (const RectF pv = nv ? nvp : prevR; pv.Width > 1) MiniLive(at(pv), z);
	if (!nv && cafeR.Width > 1) { const RectF c = at(cafeR); Fill(c, 22 * z, Mix(PartColor(L"p4") | 0xFF000000, CafeTone(), .3f)); Fill(RectF(c.X + c.Width * .3f, c.Y + c.Height / 2 - 4 * z, c.Width * .4f, 9 * z), 5 * z, Mix(CafeTone(), 0xFFFFFFFF, .4f)); }
	{ // o nome do app e os botões de cima, que ficam direto no fundo
		Dye d(L"fundo");
		Fill(at(RectF(24, 22, 26, 22)), 6 * z, A().bg);
		Fill(at(RectF(68, 26, 144, 13)), 7 * z, M().text);
		if (nv) {
			Fill(at(RectF(560, 14, 320, 40)), 20 * z, M().panel); // as três telas, com a primeira escolhida
			Fill(at(RectF(563, 17, 104, 34)), 17 * z, SelBg());
			for (int i = 0; i < 2; i++) Fill(at(RectF(700 + i * 100, 30, 56, 9)), 5 * z, M().soft);
			for (int i = 0; i < 3; i++) Fill(at(RectF(1004 + i * 48, 14, 40, 40)), 20 * z, M().raised);
			Fill(at(RectF(nvp.X, nvp.GetBottom() + 14, 280, 40)), 20 * z, M().panel); // a linha da prévia
			Fill(at(RectF(nvp.X + 3, nvp.GetBottom() + 17, 100, 34)), 17 * z, SelBg());
			for (int i = 0; i < 2; i++) Fill(at(RectF(nvp.GetRight() - 88 + i * 48, nvp.GetBottom() + 14, 40, 40)), 20 * z, M().raised);
		} else for (int i = 0; i < 3; i++) Fill(at(RectF(slotW - 560 + i * 150, 14, 136, 38)), 19 * z, M().raised);
	}
	const RectF *slot = hostOn ? slotWas : slotR;
	for (auto &q : nvs) pick(q.first, at(q.second), 22 * z);
	if (!nv) for (int p = 0; p < PAN_N; p++) if (slot[p].Width > 1) pick(PKey(p), at(slot[p]), 8);
	const float e = Gap();
	const RectF bar = at(nv ? nvr : navHome.Width > 1 ? navHome : RectF(e, slotH - e - 76, slotW - 2 * e, 76)), pill = nv ? at(RectF(1150, 12, 168, 44)) : RectF(bar.GetRight() - bar.Width * .125f - bar.Height * .2f, bar.Y + bar.Height * .18f, bar.Width * .125f, bar.Height * .64f);
	pick(L"barra", bar, nv ? 32 * z : 8);
	if (nv) { Fill(pill, 99, A().bg); Fill(RectF(pill.X + pill.Width * .26f, pill.Y + pill.Height / 2 - 4.5f * z, pill.Width * .48f, 9 * z), 5 * z, A().fg); }
	if (dyeKey == L"cor") { RectF o = pill; o.Inflate(3, 3); Stroke(o, 99, M().text, 2); }
	Add(L"blocor", pill, [] { DyePick(L"cor"); Redraw(); }); // o botão colorido da miniatura é a cor de destaque
	const float below = y + mh + 12;
	for (int i = 0; i < 7; i++) {
		const std::wstring k = PART[i], id = L"mtp" + k;
		const RectF r = part[i];
		const bool on = key == k || (picking && k == L"fundo");
		const float rad = min(18.f, r.Height / 2);
		Fill(r, rad, stage && on ? SelBg() : M().raised);
		Hover(id, r, rad);
		const float d = stage ? min(22.f, r.Height - 14) : 14, lead = stage ? 12.f : 9.f;
		const RectF dot(r.X + lead, r.Y + (r.Height - d) / 2, d, d);
		Fill(dot, d / 2, 0xFF000000 | PartColor(k));
		Stroke(dot, d / 2, M().faint, 1);
		Txt(DyeName(k), RectF(dot.GetRight() + (stage ? 11 : 6), r.Y, r.GetRight() - dot.GetRight() - (stage ? 17 : 12), r.Height), stage ? 14.f : 13.f, SEMI, stage && on ? SelFg() : M().text);
		if (on && !stage) Stroke(r, 18, A().bg, 2.5f);
		Ring(id, r, rad);
		Add(id, r, [k] { DyePick(k); Redraw(); });
	}
	const bool all = dyeKey == L"tudo", base = dyeKey == L"fundo" || picking, can = FxCan();
	const wchar_t *hint = !my ? L"Mude uma cor e este tema vira seu." : all ? L"Escolha uma cor e o tema inteiro combina com ela." : L"O claro e o escuro combinam sozinhos: mude um, e o outro acompanha.";
	// Fundo: liso ou com as três luzes. Bloco: uma cor ou duas. Do lado, as bolinhas de cada cor. Devolve a altura.
	auto kinds = [&](float px, float py, float pw, bool drop) {
		if (dyeKey == L"cor") return 0.f;
		const bool fund = all || base, two = fund ? GradOn() : (FxNow() & MY_TWO) != 0;
		const int n = !two || all ? 0 : fund ? 4 : 2;
		const float ds = pw < 330 && !drop ? 34.f : 40.f, dots = n * ds, sw = drop || !n ? min(260.f, pw) : min(230.f, pw - dots - 8);
		if (fund) Seg(L"mtgrad", RectF(px, py, sw, 38), {L"Cor lisa", L"Degradê"}, two, [](int i) { MyGrad(i != 0); });
		else Seg(L"mtduas", RectF(px, py, sw, 38), {L"Uma cor", L"Duas cores"}, two, [](int i) { FxTwo(i != 0); });
		const float top = drop && n ? py + 46 : py, dx = drop ? px : px + sw + 12;
		for (int i = 0; i < n; i++) {
			const std::wstring k = !fund ? key + (i ? L":" : L"") : i ? L"luz" + std::to_wstring(i - 1) : L"fundo", id = (fund ? L"mtluz" : L"mtbol") + std::to_wstring(i);
			const RectF r(dx + 4 + i * ds, top + 23 - ds / 2, ds - 8, ds - 8);
			const float rad = r.Width / 2;
			Fill(r, rad, 0xFF000000 | PartColor(k));
			Stroke(r, rad, M().border, 1);
			if (dyeKey == k) { RectF o = r; o.Inflate(3.5f, 3.5f); Stroke(o, rad + 3.5f, M().text, 2.2f); }
			Ring(id, r, rad);
			Add(id, r, [k] { DyePick(k); Redraw(); });
		}
		if (const float tx = dx + dots + 8; n && px + pw - tx > 80) Txt(fund ? LUZ[picking ? 1 + (dyeKey[3] - L'0') % 3 : 0] : dyeKey.back() == L':' ? L"Segunda cor" : L"Primeira cor", RectF(tx, top, px + pw - tx, 38), 13, REG, M().soft);
		return top - py + 38;
	};
	auto clear = [&](RectF r) { // quanto do fundo passa através do bloco
		const float v = min(100u, FxNow() >> 25) / 100.f;
		Txt(L"Transparência", RectF(r.X, r.Y, r.Width - 50, 20), 13, SEMI, M().text);
		Txt(std::to_wstring((int)roundf(v * 100)) + L"%", RectF(r.GetRight() - 50, r.Y, 50, 20), 13, REG, M().soft, 2);
		Slider(L"mtclaro", RectF(r.X, r.Y + 20, r.Width, 24), v, [](float q) { FxClear((int)roundf(q * 20) * 5); });
	};
	auto luck = [&](RectF r) { Button(L"mtsorte", r, L"Sortear tema", 0, [] { MyLuck(); }, L"\uE8B1"); };
	if (stage) {
		const float top = y + mh + 16, cy = top + 32, room3 = end - cy;
		const float tw = min(w * .4f, TextW(DyeName(dyeKey), 18, SEMI) + 4);
		Txt(DyeName(dyeKey), RectF(x, top - 3, tw, 26), 18, SEMI, M().text);
		Txt(hint, RectF(x + tw + 14, top - 2, w - tw - 14, 26), 13, REG, M().soft);
		const unsigned now = PartColor(dyeKey);
		if (dragId.empty()) dyePick = now;
		const float qw = w * .27f, x2 = x + qw + 66, st = min(40.f, w * .33f / 8), d = min(34.f, st - 6), x3 = x2 + st * 8 + 20, w3 = x + w - x3;
		hueOf = &dyePick;
		HueBox(x, cy, qw, room3);
		for (int i = 0; i < 16; i++) {
			const RectF r(x2 + (i % 8) * st, cy + (i / 8) * (d + 9), d, d);
			const std::wstring id = L"amostra" + std::to_wstring(i);
			Fill(r, 99, 0xFF000000 | SWATCH[i].c);
			Stroke(r, d / 2, M().border, 1);
			if (now == SWATCH[i].c) { RectF o = r; o.Inflate(3.5f, 3.5f); Stroke(o, d / 2 + 3.5f, M().text, 2.2f); }
			Ring(id, r, d / 2);
			Add(id, r, [i] { StartFade(); PartSet((int)SWATCH[i].c); DyePick(dyeKey); SaveCfg(); Redraw(); });
		}
		const float hy = cy + 2 * (d + 9) + 6, hw = st * 8 - (st - d);
		const bool his = my ? my->s[cfg.blend & 1].dye.count(dyeKey) != 0 : Dyes().find(dyeKey) != Dyes().end();
		HexField(RectF(x2, hy, his ? hw / 2 - 4 : hw, 42), now);
		if (his) Button(L"bltema", RectF(x2 + hw / 2 + 4, hy, hw / 2 - 4, 42), L"Cor do tema", 0, [] { StartFade(); DyeSet(dyeKey, -1); DyePick(dyeKey); SaveCfg(); Redraw(); });
		float py = cy;
		if (const float h = kinds(x3, py, w3, (base && GradOn() && w3 < 400) || (can && !all && w3 < 300))) py += h + 14;
		if (can) { clear(RectF(x3, py, w3, 44)); py += 56; }
		luck(RectF(part[0].X, y + mh - 44, part[0].Width, 44));
		return end;
	}
	// As cores da parte escolhida.
	const float px = side ? x + lw + 28 : x, pw = side ? w - lw - 28 : w;
	float py = side ? y : below + chips + 16;
	Txt(DyeName(dyeKey), RectF(px, py - 3, pw, 26), 18, SEMI, M().text);
	const float hh = min(38.f, TextH(hint, pw, 13, REG) + 2);
	Txt(hint, RectF(px, py + 26, pw, hh), 13, REG, M().soft, 0, true);
	py += 26 + hh + 12;
	if (const float h = kinds(px, py, pw, base && GradOn() && pw < 400 && (!side || end - py > 330))) py += h + 12; // estreito: as bolinhas descem, com o nome da luz do lado
	if (side) {
		const float fy = below + chips + 14, half = can ? (lw - 16) * .5f : lw;
		if (can) clear(RectF(x, fy, half, 44));
		luck(RectF(can ? x + half + 16 : x, fy + 2, half, 42));
	} else {
		const float half = can ? (w - 16) * .5f : w;
		if (can) clear(RectF(x, py, half, 44));
		luck(RectF(can ? x + half + 16 : x, py + 2, half, 42));
		py += 58;
	}
	const unsigned now = PartColor(dyeKey);
	if (dragId.empty()) dyePick = now; // desfazer, sol e lua ou outro tema: o quadro acompanha
	const int cols = pw >= 16 * 36 ? 16 : 8;
	const float st = min(44.f, pw / cols), d = min(34.f, st - 8);
	for (int i = 0; i < 16; i++) {
		RectF r(px + (i % cols) * st, py + (i / cols) * (d + 10), d, d);
		const std::wstring id = L"amostra" + std::to_wstring(i);
		Fill(r, 99, 0xFF000000 | SWATCH[i].c);
		Stroke(r, d / 2, M().border, 1);
		if (now == SWATCH[i].c) { RectF o = r; o.Inflate(3.5f, 3.5f); Stroke(o, d / 2 + 3.5f, M().text, 2.2f); }
		Ring(id, r, d / 2);
		Add(id, r, [i] { StartFade(); PartSet((int)SWATCH[i].c); DyePick(dyeKey); SaveCfg(); Redraw(); });
	}
	py += 16 / cols * (d + 10) + 6;
	const bool wide = pw >= 400;
	const float qw = wide ? min(440.f, pw - 46 - 16 - 132) : min(300.f, pw - 46), ph = side ? min(qw > 340 ? 260.f : 190.f, max(84.f, end - py - (wide ? 4 : 110))) : 140.f;
	hueOf = &dyePick;
	HueBox(px, py, qw, ph);
	const float hx = wide ? px + qw + 62 : px, hw = wide ? min(200.f, px + pw - hx) : min(pw, 342.f);
	float hy = wide ? py : py + ph + 14;
	HexField(RectF(hx, hy, hw, 42), now);
	hy += 50;
	if (my ? my->s[cfg.blend & 1].dye.count(dyeKey) != 0 : Dyes().find(dyeKey) != Dyes().end()) { Button(L"bltema", RectF(hx, hy, hw, 42), L"Cor do tema", 0, [] { StartFade(); DyeSet(dyeKey, -1); DyePick(dyeKey); SaveCfg(); Redraw(); }); hy += 50; }
	return max(below + chips, max(py + ph, hy));
}
