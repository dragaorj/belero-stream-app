// ---------- cenas prontas ----------
// Cada uma já nasce com a tela, a webcam, o fundo e a moldura no lugar, na versão deitada e na em pé. Depois é uma cena como as outras.
struct Pronta {
	const wchar_t *name;
	int style, shape; // o tema do fundo e das molduras; o formato da webcam
	bool full;        // o jogo ocupa a imagem inteira, sem fundo
	float v[2][3][4]; // deitada e em pé: webcam, tela e chat, em partes da imagem (esquerda, topo, largura, altura); largura 0 é o que não tem
};
static const float P9 = .2912f; // a altura de uma tela 16:9 que ocupa quase toda a largura da versão em pé
static const Pronta PRONTAS[] = {
	{L"Câmera em pé e tela", 8, SHAPE_SOFT, false, {{{.03f, .05f, .285f, .9f}, {.35f, .06f, .62f, .88f}, {}}, {{.05f, .03f, .9f, .61f}, {.05f, .682f, .9f, P9}, {}}}},
	{L"Câmera em pé na direita", 10, SHAPE_SOFT, false, {{{.685f, .05f, .285f, .9f}, {.03f, .06f, .62f, .88f}, {}}, {{.05f, .36f, .9f, .61f}, {.05f, .027f, .9f, P9}, {}}}},
	{L"Lado a lado", 8, SHAPE_SOFT, false, {{{.03f, .275f, .45f, .45f}, {.52f, .275f, .45f, .45f}, {}}, {{.05f, .185f, .9f, .285f}, {.05f, .524f, .9f, P9}, {}}}},
	{L"Câmera em destaque", 9, SHAPE_SOFT, false, {{{.03f, .12f, .56f, .76f}, {.625f, .3275f, .345f, .345f}, {}}, {{.04f, .03f, .92f, .625f}, {.04f, .682f, .92f, P9}, {}}}},
	{L"Aula", 10, SHAPE_ROUND, false, {{{.8f, .56f, .18f, .32f}, {.02f, .12f, .76f, .76f}, {}}, {{.2f, .52f, .6f, .3375f}, {.04f, .14f, .92f, P9}, {}}}},
	{L"Reagindo", 9, SHAPE_SOFT, false, {{{.72f, .16f, .26f, .33f}, {.02f, .16f, .68f, .68f}, {.72f, .52f, .26f, .32f}}, {{.04f, .35f, .92f, .36f}, {.04f, .03f, .92f, P9}, {.04f, .74f, .92f, .23f}}}},
	{L"Jogo com webcam", 8, SHAPE_SOFT, true, {{{.02f, .715f, .26f, .26f}, {0, 0, 1, 1}, {}}, {{.2f, .06f, .6f, .19f}, {0, 0, 1, 1}, {}}}},
	{L"Jogo com chat", 8, SHAPE_SOFT, true, {{{.76f, .025f, .22f, .22f}, {0, 0, 1, 1}, {.02f, .45f, .24f, .5f}}, {{.2f, .06f, .6f, .19f}, {0, 0, 1, 1}, {.04f, .62f, .6f, .3f}}}},
	{L"Conversa", 10, SHAPE_SOFT, false, {{{.03f, .1f, .64f, .8f}, {}, {.7f, .1f, .27f, .8f}}, {{.04f, .05f, .92f, .52f}, {}, {.04f, .61f, .92f, .34f}}}}};
static const int PRONTA_N = sizeof PRONTAS / sizeof *PRONTAS;
// O fundo e as molduras de uma cena servem para as outras do mesmo tema.
static int ReadyArt(int k, int style)
{
	const std::wstring data = ArteTexto(ArtMake(k, style));
	for (auto &t : cfg.items) if (t.type == IT_ART && t.data == data) return t.id;
	itemAway = true;
	const int e = ItemAdd(IT_ART, Tr(k == AK_FUNDO ? L"Fundo" : ARTKS[k]), data);
	itemAway = false;
	return e;
}
static void SceneReady(int n)
{
	if (n < 0 || n >= PRONTA_N || NvShut()) return;
	if (cfg.mine.size() >= 6) { Say(L"Dá para ter até seis cenas suas. Remova uma para criar outra.", true); return; }
	const Pronta &p = PRONTAS[n];
	const bool scr = p.v[0][1][2] > 0, chat = p.v[0][2][2] > 0;
	std::vector<int> art;
	if (!p.full) art.push_back(ReadyArt(AK_FUNDO, p.style));
	if (!p.full && scr) art.push_back(ReadyArt(AK_MOLTELA, p.style));
	art.push_back(ReadyArt(AK_MOLDURA, p.style));
	if (*std::min_element(art.begin(), art.end()) < 10) { Say(L"Não deu para adicionar. Veja o log.txt.", true); return; }
	if (page != PG_STUDIO || fxOn) Go(PG_STUDIO);
	PausePlain();
	PadsInit();
	SceneKeep();
	if (paused && !cfg.two) SetPause(false);
	for (auto &t : cfg.items) if (!ItSound(t.type)) { t.on = std::find(art.begin(), art.end(), t.id) != art.end(); t.out = !t.on; }
	cfg.scene = 0;
	cfg.camOn = true;
	cfg.screenOn = scr;
	cfg.showTitle = cfg.showClock = false;
	cfg.showChat = chat;
	cfg.fillScreen = false;
	cfg.baseOff = SOLTA | 2 | 4 | (chat ? 0 : 8) | (scr ? 0 : 16);
	cfg.shape = p.shape;
	cfg.grp.clear();
	cfg.grpName.clear();
	const float raw = CamAspect();
	for (int k = 0; k < 2; k++) {
		const float W = (float)CW_[k], H = (float)CH_[k], *c = p.v[k][0], *s = p.v[k][1], *h = p.v[k][2];
		const float want = c[2] * W / (c[3] * H);
		for (float &q : cfg.camCut[k]) q = 0;
		if (p.shape != SHAPE_ROUND) { // só o meio da webcam entra
			if (want < raw) cfg.camCut[k][0] = cfg.camCut[k][2] = (1 - want / raw) / 2;
			else cfg.camCut[k][1] = cfg.camCut[k][3] = (1 - raw / want) / 2;
		}
		cfg.camX[k] = c[0] + c[2] / 2; cfg.camY[k] = c[1] + c[3] / 2; cfg.camS[k] = c[3];
		cfg.frZ[k] = 100; cfg.frX[k] = cfg.frY[k] = 0;
		if (scr && !p.full) {
			float x, y, w, t;
			ShotFull(k, x, y, w, t);
			cfg.frZ[k] = min(100, max(10, (int)floorf(100 * min(s[2] * W / w, s[3] * H / t))));
			cfg.frX[k] = s[0] + s[2] / 2 - .5f; cfg.frY[k] = s[1] + s[3] / 2 - .5f;
		}
		if (chat) {
			cfg.elX[2][k] = h[0]; cfg.elY[2][k] = h[1]; cfg.elS[2][k] = h[3];
			float x, y, w, t;
			if (ElRect(3, k, x, y, w, t) && w > h[2] * W) cfg.elS[2][k] = h[3] * h[2] * W / w;
		}
	}
	if (art.size() > 2 && art[1] >= 10) ElLayer(art[1], false); // a moldura da tela fica atrás da webcam
	if (!p.full && art[0] >= 10) ElLayer(art[0], false);
	MyScene m = SceneNow();
	m.name = Tr(p.name);
	for (int i = 2;; i++) {
		bool had = false;
		for (auto &q : cfg.mine) had |= q.name == m.name;
		if (!had || i > 9) break;
		m.name = Tr(p.name) + L" " + std::to_wstring(i);
	}
	cfg.mine.push_back(m);
	cfg.cur = (int)cfg.mine.size() - 1;
	PauseSync();
	ApplyScene();
	SaveCfg();
	Say(L"Cena pronta. Mude o que quiser nela.");
	Redraw();
}
// O desenho de uma cena pronta: o fundo, a tela, a webcam e o chat no lugar em que vão ficar.
static void ReadyDraw(RectF r, int n)
{
	const GraphicsState st = G->Save();
	GraphicsPath o;
	RoundPath(o, r, 12);
	G->SetClip(&o, CombineModeIntersect);
	const bool now = n < 0;
	const Pronta &p = PRONTAS[max(0, n)];
	const DWORD a = 0xFF000000 | ARTE[p.style].a, b = 0xFF000000 | ARTE[p.style].b;
	RectF big = r;
	big.Inflate(1, 1);
	auto screen = [&](RectF q, float rad) {
		LinearGradientBrush s(RectF(q.X - 1, q.Y - 1, q.Width + 2, q.Height + 2), Color(0xFF3A4653), Color(0xFF222B35), LinearGradientModeForwardDiagonal);
		GraphicsPath g;
		RoundPath(g, q, rad);
		G->FillPath(&s, &g);
		Icon(L"\uE7F4", q, min(20.f, q.Height * .42f), 0xFFB9C6D3);
	};
	auto person = [&](RectF q, float rad) {
		GraphicsPath g;
		RoundPath(g, q, rad);
		LinearGradientBrush s(RectF(q.X - 1, q.Y - 1, q.Width + 2, q.Height + 2), Color(0xFFE9EEF2), Color(0xFFB4BFCA), LinearGradientModeVertical);
		G->FillPath(&s, &g);
		const GraphicsState in = G->Save();
		G->SetClip(&g, CombineModeIntersect);
		const float d = min(q.Width, q.Height) * .36f, cx = q.X + q.Width / 2, cy = q.Y + q.Height * .42f;
		SolidBrush k(Color(0xFF39434D));
		G->FillEllipse(&k, cx - d / 2, cy - d / 2, d, d);
		G->FillEllipse(&k, cx - d * 1.05f, cy + d * .62f, d * 2.1f, d * 2.6f);
		G->Restore(in);
	};
	if (now) { Fill(big, 0, M().raised | 0xFF000000); Icon(L"\uE710", r, 22, M().text); }
	else {
		LinearGradientBrush bg(big, Color(Mix(0xFF070A12, b, p.full ? .15f : .34f)), Color(Mix(0xFF070A12, a, p.full ? .1f : .16f)), LinearGradientModeForwardDiagonal);
		G->FillRectangle(&bg, big);
		auto at = [&](const float *q) { return RectF(r.X + q[0] * r.Width, r.Y + q[1] * r.Height, q[2] * r.Width, q[3] * r.Height); };
		const float *c = p.v[0][0], *s = p.v[0][1], *h = p.v[0][2];
		if (s[2] > 0) {
			RectF q = at(s);
			if (!p.full) { const float th = q.Width * 9 / 16; q.Y += (q.Height - th) / 2; q.Height = th; }
			screen(q, p.full ? 0.f : 3.f);
			if (!p.full) Stroke(q, 3, a, 1.5f);
		}
		const RectF q = at(c);
		const float rad = p.shape == SHAPE_ROUND ? q.Height / 2 : 4;
		person(q, rad);
		Stroke(q, rad, a, 1.5f);
		if (h[2] > 0) {
			const RectF t = at(h);
			Fill(t, 4, 0xB0101418);
			const float line = 9;
			const int rows = max(1, (int)((t.Height - 6) / line));
			static const float LONG[] = {.7f, .5f, .8f, .6f, .75f, .45f};
			for (int i = 0; i < rows; i++) { Fill(RectF(t.X + 5, t.Y + 6 + i * line, 4, 4), 2, a); Fill(RectF(t.X + 12, t.Y + 6 + i * line, (t.Width - 18) * LONG[i % 6], 4), 2, 0xFFC8D0D8); }
		}
	}
	G->Restore(st);
}
