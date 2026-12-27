// ---------- cenas prontas ----------
// Cada uma já nasce com a webcam, a tela e o chat no lugar, na versão deitada e na em pé, sem nenhum overlay. Depois é uma cena como as outras.
struct Pronta {
	const wchar_t *name;
	int shape; // o formato da webcam
	bool full; // o jogo ocupa a imagem inteira
	float v[2][3][4]; // deitada e em pé: webcam, tela e chat, em partes da imagem (esquerda, topo, largura, altura); largura 0 é o que não tem
};
// O respiro é o mesmo em toda volta: 24 pontos. MX e MY são ele na largura e na altura da deitada; na em pé, trocam.
static const float MX = .0125f, MY = .0222f, VW = .9556f, VT = .3024f, VC = .6601f; // VW e VT: uma tela 16:9 na em pé; VC: o que sobra para a webcam
static const Pronta PRONTAS[] = {
	{L"Câmera em pé e tela", SHAPE_SOFT, false, {{{MX, MY, .29f, .9556f}, {.315f, .16375f, .6725f, .6725f}, {}}, {{MY, MX, VW, VC}, {MY, .6851f, VW, VT}, {}}}},
	{L"Câmera em pé na direita", SHAPE_SOFT, false, {{{.6975f, MY, .29f, .9556f}, {MX, .16375f, .6725f, .6725f}, {}}, {{MY, .3274f, VW, VC}, {MY, MX, VW, VT}, {}}}},
	{L"Lado a lado", SHAPE_SOFT, false, {{{MX, .2594f, .48125f, .48125f}, {.50625f, .2594f, .48125f, .48125f}, {}}, {{MY, MX, VW, VC}, {MY, .6851f, VW, VT}, {}}}},
	{L"Câmera em destaque", SHAPE_SOFT, false, {{{MX, .1f, .6f, .8f}, {.625f, .31875f, .3625f, .3625f}, {}}, {{MY, MX, VW, VC}, {MY, .6851f, VW, VT}, {}}}},
	{L"Aula", SHAPE_ROUND, false, {{{.805f, .5656f, .1825f, .3244f}, {MX, .11f, .78f, .78f}, {}}, {{.15f, .48f, .7f, .39375f}, {MY, .15f, VW, VT}, {}}}},
	{L"Reagindo", SHAPE_SOFT, false, {{{.725f, .15f, .2625f, .34f}, {MX, .15f, .7f, .7f}, {.725f, .5122f, .2625f, .3378f}}, {{MY, .3274f, VW, .36f}, {MY, MX, VW, VT}, {MY, .6999f, VW, .2876f}}}},
	{L"Jogo com webcam", SHAPE_SOFT, true, {{{MX, .7178f, .26f, .26f}, {0, 0, 1, 1}, {}}, {{.2f, .06f, .6f, .19f}, {0, 0, 1, 1}, {}}}},
	{L"Jogo com chat", SHAPE_SOFT, true, {{{.7675f, MY, .22f, .22f}, {0, 0, 1, 1}, {MX, .45f, .24f, .5278f}}, {{.2f, .06f, .6f, .19f}, {0, 0, 1, 1}, {.04f, .62f, .6f, .3f}}}},
	{L"Conversa", SHAPE_SOFT, false, {{{MX, MY, .68f, .9556f}, {}, {.705f, MY, .2825f, .9556f}}, {{MY, MX, VW, .6f}, {}, {MY, .625f, VW, .3625f}}}}};
static const int PRONTA_N = sizeof PRONTAS / sizeof *PRONTAS;
static void SceneReady(int n)
{
	if (n < 0 || n >= PRONTA_N || NvShut()) return;
	if (cfg.mine.size() >= 6) { Say(L"Dá para ter até seis cenas suas. Remova uma para criar outra.", true); return; }
	const Pronta &p = PRONTAS[n];
	const bool scr = p.v[0][1][2] > 0, chat = p.v[0][2][2] > 0;
	if (page != PG_STUDIO || fxOn) Go(PG_STUDIO);
	PausePlain();
	PadsInit();
	SceneKeep();
	if (paused && !cfg.two) SetPause(false);
	for (auto &t : cfg.items) if (!ItSound(t.type)) { t.on = false; t.out = true; } // o que é das outras cenas não vem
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
// O desenho de uma cena pronta: a tela, a webcam e o chat no lugar em que vão ficar.
static void ReadyDraw(RectF r, int n)
{
	const GraphicsState st = G->Save();
	GraphicsPath o;
	RoundPath(o, r, 12);
	G->SetClip(&o, CombineModeIntersect);
	const bool now = n < 0;
	const Pronta &p = PRONTAS[max(0, n)];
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
		Fill(big, 0, 0xFF050607);
		auto at = [&](const float *q) { return RectF(r.X + q[0] * r.Width, r.Y + q[1] * r.Height, q[2] * r.Width, q[3] * r.Height); };
		const float *c = p.v[0][0], *s = p.v[0][1], *h = p.v[0][2];
		if (s[2] > 0) {
			RectF q = at(s);
			if (!p.full) { const float th = q.Width * 9 / 16; q.Y += (q.Height - th) / 2; q.Height = th; }
			screen(q, p.full ? 0.f : 3.f);
		}
		const RectF q = at(c);
		person(q, p.shape == SHAPE_ROUND ? q.Height / 2 : 4.f);
		if (h[2] > 0) {
			const RectF t = at(h);
			Fill(t, 4, p.full ? 0xB0101418 : 0xFF1B2127);
			const float line = 9;
			const int rows = max(1, (int)((t.Height - 6) / line));
			static const float LONG[] = {.7f, .5f, .8f, .6f, .75f, .45f};
			for (int i = 0; i < rows; i++) { Fill(RectF(t.X + 5, t.Y + 6 + i * line, 4, 4), 2, 0xFF8A96A2); Fill(RectF(t.X + 12, t.Y + 6 + i * line, (t.Width - 18) * LONG[i % 6], 4), 2, 0xFFC8D0D8); }
		}
	}
	G->Restore(st);
}
