// ---------- perfil ----------
// O nome e a foto de quem usa. Ficam só neste PC: a foto é um quadrado pequeno na pasta do app.
static int meVer = 1;
static std::wstring MePic() { return dataDir + L"\\perfil.png"; }
static std::wstring TwPic() { return dataDir + L"\\foto_twitch.img"; }
// A foto do canal, guardada para aparecer logo ao abrir. Vazia: saiu da conta.
static void TwFaceGot(const std::string &pic)
{
	if (pic.empty()) DeleteFileW(TwPic().c_str());
	else if (FILE *f = _wfopen(TwPic().c_str(), L"wb")) { fwrite(pic.data(), 1, pic.size(), f); fclose(f); }
	meVer++;
	Redraw();
}
static std::wstring MeName() { return cfg.me.empty() ? cfg.twUser : cfg.me; }
static Bitmap *MeFace()
{
	static std::unique_ptr<Bitmap> pic;
	static int seen;
	if (seen == meVer) return pic.get();
	seen = meVer;
	pic.reset();
	const auto is = [](const std::wstring &p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; };
	const std::wstring from = is(MePic()) ? MePic() : cfg.twFace && !cfg.twUser.empty() && is(TwPic()) ? TwPic() : L"";
	if (from.empty()) return nullptr;
	Bitmap f(from.c_str()); // copiada para a memória, para o arquivo ficar livre
	if (f.GetLastStatus() != Ok || !f.GetWidth() || !f.GetHeight()) return nullptr;
	pic = std::make_unique<Bitmap>(256, 256, PixelFormat32bppPARGB);
	Graphics g(pic.get());
	g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
	g.DrawImage(&f, Rect(0, 0, 256, 256), 0, 0, f.GetWidth(), f.GetHeight(), UnitPixel);
	return pic.get();
}
static void Avatar(RectF r)
{
	if (Bitmap *b = MeFace()) {
		TextureBrush t(b, WrapModeClamp);
		t.TranslateTransform(r.X, r.Y);
		t.ScaleTransform(r.Width / 256, r.Height / 256);
		G->FillEllipse(&t, r);
		return;
	}
	Fill(r, r.Width / 2, SelBg());
	const std::wstring n = MeName();
	if (n.empty()) { Icon(L"\uE77B", r, r.Width * .42f, SelFg()); return; }
	const bool was = rawText;
	rawText = true;
	std::wstring c = n.substr(0, n[0] >= 0xD800 && n[0] < 0xDC00 ? 2 : 1);
	CharUpperW(c.data());
	Txt(c, r, r.Width * .42f, SEMI, SelFg(), 1);
	rawText = was;
}
static void MePick()
{
	const std::wstring f = PickFile(false, L"Fotos", L"*.jpg;*.jpeg;*.png;*.bmp;*.gif");
	if (f.empty()) return;
	Bitmap p(f.c_str());
	if (p.GetLastStatus() == Ok) {
		// Foto de celular vem deitada, com um aviso de como virar.
		alignas(8) BYTE raw[64];
		const UINT n = p.GetPropertyItemSize(PropertyTagOrientation);
		if (n && n <= sizeof raw && p.GetPropertyItem(PropertyTagOrientation, n, (PropertyItem *)raw) == Ok) {
			static const RotateFlipType T[] = {RotateNoneFlipNone, RotateNoneFlipNone, RotateNoneFlipX, Rotate180FlipNone, Rotate180FlipX, Rotate90FlipX, Rotate90FlipNone, Rotate270FlipX, Rotate270FlipNone};
			const int o = *(short *)((PropertyItem *)raw)->value;
			if (o > 1 && o < 9) p.RotateFlip(T[o]);
		}
		const int w = p.GetWidth(), h = p.GetHeight(), s = min(w, h);
		Bitmap out(256, 256, PixelFormat32bppARGB);
		if (s > 0) {
			Graphics g(&out);
			g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
			g.SetPixelOffsetMode(PixelOffsetModeHalf);
			ImageAttributes edge;
			edge.SetWrapMode(WrapModeTileFlipXY);
			g.DrawImage(&p, Rect(0, 0, 256, 256), (w - s) / 2, (h - s) / 3, s, s, UnitPixel, &edge); // o rosto costuma ficar mais para cima
			static const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
			if (out.Save(MePic().c_str(), &png) == Ok) { meVer++; Say(L"Foto trocada."); Redraw(); return; }
		}
	}
	Say(L"Não deu para abrir essa foto.", true);
}
// 0 o tema que a pessoa já usava, 1 Névoa, 2 Simples. Voltar devolve o tema de antes.
static int LookNow() { return cfg.blend < NEVOA || cfg.blend >= 20 ? 0 : 1 + (cfg.blend - NEVOA) / 2; }
static void NewLook(int i)
{
	if (i == LookNow()) return;
	if (i) {
		if (!LookNow()) cfg.lookWas = (cfg.blend + 1) << 16 | cfg.accent << 8 | cfg.mode;
		BlendSet(NEVOA + (i - 1) * 2 + (DarkMode() ? 1 : 0));
	} else {
		const int w = max(0, cfg.lookWas);
		const int b = (w >> 16) - 1;
		if (MyAt(b)) { BlendSet(b); SaveCfg(); return; }
		cfg.blend = b < BLEND_N && (b < NEVOA || b >= 20) ? b : -1;
		SetMode(min(MODE_N - 1, w & 255), cfg.lookWas < 0 ? 0 : min(ACC_N - 1, w >> 8 & 255));
	}
	SaveCfg();
}
static void ProfilePage(float x, float y, float w)
{
	const float h = (w - 8) / 2;
	const RectF p(x + 4, y, 96, 96);
	Avatar(p);
	Hover(L"mefoto", p, 48);
	Ring(L"mefoto", p, 48);
	Add(L"mefoto", p, MePick);
	const float tx = x + 120, tw = w - 120;
	if (naming == 6000) {
		EditAt(E_NAME, RectF(tx, y + 26, tw - 106, 44));
		Button(L"menok", RectF(tx + tw - 98, y + 26, 98, 44), L"Salvar", 1, NameDone);
	} else {
		const std::wstring n = MeName();
		const bool was = rawText;
		rawText = !n.empty();
		Txt(n.empty() ? L"Seu nome" : n, RectF(tx, y + 18, tw, 34), 26, SEMI, n.empty() ? M().soft : M().text);
		rawText = was;
		Txt(L"Sua foto e seu nome ficam só neste PC.", RectF(tx, y + 54, tw, 36), 13, REG, M().soft, 0, true);
	}
	y += 116;
	const bool has = MeFace() != nullptr;
	std::vector<Line> v{To(L"mepega", L"Escolher foto", MePick)};
	if (has) v.push_back(To(L"metira", L"Remover foto", [] {
		if (!DeleteFileW(MePic().c_str())) { cfg.twFace = false; SaveCfg(); } // era a da Twitch
		meVer++;
		Redraw();
	}));
	v.push_back(To(L"menome", L"Mudar nome", [] { NameStart(6000, MeName()); }));
	Group(x, y, w, L"", v);
	TwitchButton(L"metw", RectF(x, y, w, 46));
	y += 68;
	Group(x, y, w, L"", {
		Pick(w, L"menova", L"Interface", {L"Original", L"Névoa", L"Simples"}, LookNow(), NewLook),
		Sw(w, L"meola", L"Saudação na home", L"Seu nome e os números das lives, em cima dos painéis.", cfg.hello, [] { cfg.hello = !cfg.hello; SaveCfg(); Redraw(); })});
	pageEnd = y - 22;
}
// Em cima dos painéis da home: a saudação e, à direita, só os números que existem.
static void HomeHead(RectF r)
{
	if (!logsRead) LogsRead();
	struct N { std::wstring v; const wchar_t *t; };
	std::vector<N> v;
	if (dashFol >= 0) v.push_back({Num(dashFol), L"Seguidores"});
	if (liveSince) {
		if (DashView() >= 0) v.push_back({Num(DashView()), L"Pessoas agora"});
		v.push_back({Num(ChatTotals().msgs), L"Mensagens"});
	} else if (!logs.empty()) {
		const Per p = PerOf(logs[0], 0, 1e9f);
		if (p.avg >= 0) { v.push_back({Num(p.avg), L"Média de pessoas"}); v.push_back({Num(p.top), L"Pico de pessoas"}); }
	}
	float x = r.GetRight() - 8;
	const float left = r.X + min(420.f, r.Width * .45f);
	for (int i = (int)v.size(); i--;) {
		const float w = max(TextW(v[i].v, 32, SEMI), TextW(v[i].t, 12.5f, REG)) + 6;
		if (x - w < left) break;
		Txt(v[i].t, RectF(x - w, r.Y + 6, w, 18), 12.5f, REG, M().soft);
		Txt(v[i].v, RectF(x - w, r.Y + 22, w, 42), 32, SEMI, M().text);
		x -= w + 34;
	}
	if (x < r.GetRight() - 20) Add(L"olanum", RectF(x + 34, r.Y, r.GetRight() - x - 34, r.Height), [] { Go(PG_DASH); });
	const float w = x - r.X - 8;
	const std::wstring n = MeName();
	const bool was = rawText;
	rawText = true;
	const std::wstring hi = Tr(Hello()) + (n.empty() ? L"" : L", " + n);
	const float hw = TextW(hi, 34, SEMI);
	Txt(hi, RectF(r.X + 8, r.Y - 2, w, 44), hw > w ? max(20.f, 34 * w / hw) : 34.f, SEMI, M().text);
	rawText = was;
	Fill(RectF(r.X + 10, r.Y + 50, 8, 8), 4, liveSince ? M().live : M().faint);
	const std::wstring st = liveSince ? std::wstring(liveTest ? L"Testando há " : L"Ao vivo há ") + Clock(liveSince) : L"Fora do ar";
	const float sw = TextW(st, 14, REG) + 6;
	Txt(st, RectF(r.X + 26, r.Y + 43, sw, 22), 14, REG, M().soft);
	if (!cfg.title.empty()) { rawText = true; Txt(cfg.title, RectF(r.X + 26 + sw + 12, r.Y + 43, max(10.f, w - sw - 46), 22), 14, REG, M().soft); rawText = was; }
}
