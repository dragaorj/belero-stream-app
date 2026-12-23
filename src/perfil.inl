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
static std::wstring MeName() { return !cfg.me.empty() ? cfg.me : cfg.goName.empty() ? cfg.twUser : cfg.goName; }
static std::wstring GoPic() { return dataDir + L"\\foto_google.img"; }
static void GoogleLogin()
{
	if (GoBusy()) { GoStop(); Say(L"Entrada cancelada."); Redraw(); return; }
	if (!cfg.goName.empty()) { cfg.goName.clear(); DeleteFileW(GoPic().c_str()); meVer++; SaveCfg(); Say(L"Você saiu do Google."); Redraw(); return; }
	GoStart(wnd, "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Belero Stream</title><body style='margin:0;min-height:100vh;display:grid;place-items:center;background:#0b0d0c;color:#fff;font:500 22px/1.5 system-ui,sans-serif;text-align:center'><div style='padding:24px'><div style='width:64px;height:64px;margin:0 auto 20px;border-radius:50%;background:#C0FF2C;color:#0b0d0c;display:grid;place-items:center;font-size:32px'>&#10003;</div>" + U8(Tr(L"Pronto! Pode fechar esta aba e voltar para o Belero Stream.")) + "</div>");
	Say(L"Continue no navegador que abriu.");
	Redraw();
}
static void OnGoogle(GoResult *p)
{
	const std::unique_ptr<GoResult> r(p);
	if (r->state != GO_OK) {
		if (r->state == GO_NO) Say(L"Entrada cancelada."); else Say(r->state == GO_LATE ? L"A entrada demorou demais. Tente de novo." : L"O Google não respondeu. Tente de novo.", true);
	} else {
		cfg.goName = r->name.empty() ? L"Google" : r->name.substr(0, 40);
		if (r->pic.empty()) DeleteFileW(GoPic().c_str());
		else if (FILE *f = _wfopen(GoPic().c_str(), L"wb")) { fwrite(r->pic.data(), 1, r->pic.size(), f); fclose(f); }
		meVer++;
		SaveCfg();
		Say(L"Você entrou com o Google.");
	}
	if (IsWindowVisible(wnd)) SetForegroundWindow(wnd);
	Redraw();
}
// O botão segue o desenho que o Google pede: o G colorido, sem mudar as cores, num fundo claro ou escuro.
static void GoogleButton(const std::wstring &id, RectF r)
{
	if (GoBusy() || !cfg.goName.empty()) { Button(id, r, GoBusy() ? L"Aprove no navegador" : L"Sair do Google", 0, GoogleLogin); return; }
	const bool dark = DarkMode();
	const std::wstring t = Tr(L"Entrar com o Google");
	Shrink z(id, r);
	Fill(r, r.Height / 2, dark ? 0xFF131314 : 0xFFFFFFFF);
	Stroke(r, r.Height / 2, dark ? 0xFF8E918F : 0xFF747775, 1);
	Hover(id, r, r.Height / 2);
	const float tw = min(TextW(t, 15, SEMI) + 4, r.Width - 60), x = r.X + (r.Width - tw - 32) / 2, s = 20 / 48.f;
	static const struct { DWORD c; const wchar_t *d; } G4[] = {
		{0xFFEA4335, L"M24 9.5c3.54 0 6.71 1.22 9.21 3.6l6.85-6.85C35.9 2.38 30.47 0 24 0 14.62 0 6.51 5.38 2.56 13.22l7.98 6.19C12.43 13.72 17.74 9.5 24 9.5z"},
		{0xFF4285F4, L"M46.98 24.55c0-1.57-.15-3.09-.38-4.55H24v9.02h12.94c-.58 2.96-2.26 5.48-4.78 7.18l7.73 6c4.51-4.18 7.09-10.36 7.09-17.65z"},
		{0xFFFBBC05, L"M10.53 28.59c-.48-1.45-.76-2.99-.76-4.59 0-1.6.27-3.14.76-4.59l-7.98-6.19C.92 16.46 0 20.12 0 24c0 3.88.92 7.54 2.56 10.78l7.97-6.19z"},
		{0xFF34A853, L"M24 48c6.48 0 11.93-2.13 15.89-5.81l-7.73-6c-2.15 1.45-4.92 2.3-8.16 2.3-6.26 0-11.57-4.22-13.47-9.91l-7.98 6.19C6.51 42.62 14.62 48 24 48z"}};
	for (auto &g : G4) {
		GraphicsPath p(FillModeWinding);
		SvgPath(p, g.d);
		Matrix m(s, 0, 0, s, x, r.Y + (r.Height - 20) / 2);
		p.Transform(&m);
		SolidBrush b((Color(g.c)));
		G->FillPath(&b, &p);
	}
	Txt(t, RectF(x + 32, r.Y, tw + 4, r.Height), 15, SEMI, dark ? 0xFFE3E3E3 : 0xFF1F1F1F);
	Ring(id, r, r.Height / 2);
	Add(id, r, GoogleLogin);
}
static Bitmap *MeFace()
{
	static std::unique_ptr<Bitmap> pic;
	static int seen;
	if (seen == meVer) return pic.get();
	seen = meVer;
	pic.reset();
	const auto is = [](const std::wstring &p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; };
	const std::wstring from = is(MePic()) ? MePic() : !cfg.goName.empty() && is(GoPic()) ? GoPic() : cfg.twFace && !cfg.twUser.empty() && is(TwPic()) ? TwPic() : L"";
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
		if (!DeleteFileW(MePic().c_str()) && !DeleteFileW(GoPic().c_str())) { cfg.twFace = false; SaveCfg(); } // era a da Twitch
		meVer++;
		Redraw();
	}));
	v.push_back(To(L"menome", L"Mudar nome", [] { NameStart(6000, MeName()); }));
	Group(x, y, w, L"", v);
	if (GoReady()) {
		// Lado a lado quando cabe; estreito, um embaixo do outro.
		const bool two = w >= 440;
		const float bw = two ? (w - 12) / 2 : w;
		GoogleButton(L"mego", RectF(x, y, bw, 46));
		if (two) TwitchButton(L"metw", RectF(x + bw + 12, y, bw, 46)); else { y += 56; TwitchButton(L"metw", RectF(x, y, w, 46)); }
	} else TwitchButton(L"metw", RectF(x, y, w, 46));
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
