// Arrastar nas listas de cenas e de peças: segura em qualquer ponto da linha e leva.
// Entre duas linhas, ela muda de lugar. Em cima de outra, as duas ficam agrupadas. Nada muda antes de soltar.
struct GrabRow { RectF r; int kind, key, in; std::wstring id; bool side, open; }; // kind: 0 peça, 1 cena; key negativo é a pasta; side: a lista anda para o lado
static std::vector<GrabRow> grabRows;
static GrabRow grabNow{};
static bool grabDown, grabOn;
static PointF grabFrom, grabPt;
static int grabTo = -1, grabHow; // linha de destino; 1 antes, 2 depois, 3 dentro ou junto
static bool grabOut;             // depois da última linha: fora de qualquer pasta
static RectF grabView;           // a parte da lista de peças que aparece: perto da beirada ela rola sozinha
static int SceneFold(int i);
static void PieceDrop(int key, int to, int how, bool out);
static void SceneDrop(int key, int to, int how, bool out);
static RectF GrabWin(RectF r) { return zoneOn ? RectF(zoneX + r.X * zoneS, zoneY + r.Y * zoneS, r.Width * zoneS, r.Height * zoneS) : r; }
static std::vector<RectF> gripAreas; // onde ficam os seis pontinhos: ali o mouse vira a mãozinha
static void GripPut(RectF r) { if (!Locked()) gripAreas.push_back(GrabWin(r)); }
static bool GripOn(const std::wstring &id, PointF p)
{
	bool row = false;
	for (auto &g : grabRows) row = row || (g.id == id && g.r.Contains(p));
	if (row) for (auto &q : gripAreas) if (q.Contains(p)) return true;
	return false;
}
static bool GrabIs(int kind, int key) { return grabOn && grabNow.kind == kind && grabNow.key == key; }
static void GrabPut(int kind, int key, int in, RectF r, const std::wstring &id, bool side = false, bool open = false) { if (Locked()) return; grabRows.push_back({GrabWin(r), kind, key, in, id, side, open}); }
static void GrabStop()
{
	grabDown = grabOn = false;
	grabTo = -1;
	grabHow = 0;
}
static bool GrabPress(const std::wstring &id, PointF p)
{
	for (auto &g : grabRows) if (g.id == id && g.r.Contains(p)) {
		grabNow = g;
		grabDown = true;
		grabOn = false;
		grabFrom = grabPt = p;
		grabTo = -1;
		grabHow = 0;
		return true;
	}
	return false;
}
static void GrabAim()
{
	grabTo = -1;
	grabHow = 0;
	grabOut = false;
	const PointF p = grabPt;
	int at = -1, last = -1;
	float best = 70;
	for (int i = 0; i < (int)grabRows.size(); i++) {
		const GrabRow &g = grabRows[i];
		if (g.kind != grabNow.kind) continue;
		last = i;
		const float dx = max(0.f, max(g.r.X - p.X, p.X - g.r.GetRight())), dy = max(0.f, max(g.r.Y - p.Y, p.Y - g.r.GetBottom()));
		if (dx + dy < best) { best = dx + dy; at = i; }
	}
	if (at < 0) return;
	const GrabRow &g = grabRows[at];
	const float f = g.side ? (p.X - g.r.X) / g.r.Width : (p.Y - g.r.Y) / g.r.Height;
	const bool fold = grabNow.key < 0;
	if (at == last && (g.side ? p.X > g.r.GetRight() + 4 : p.Y > g.r.GetBottom() + 4)) { grabTo = at; grabHow = 2; grabOut = true; }
	else if (g.key == grabNow.key || (fold && g.in == -grabNow.key)) return;
	else if (g.key < 0) { grabTo = at; grabHow = f < .25f ? 1 : fold ? (f < .5f ? 1 : 2) : f > .78f && !g.open ? 2 : 3; }
	else { grabTo = at; grabHow = fold || (g.in && g.in == grabNow.in) ? (f < .5f ? 1 : 2) : f < .28f ? 1 : f > .72f ? 2 : 3; }
	if (g.key == grabNow.key && !grabNow.in) { grabTo = -1; grabHow = 0; } // solta em cima dela mesma: nada muda
}
static void GrabMove(PointF p)
{
	if (!grabOn && fabsf(p.X - grabFrom.X) + fabsf(p.Y - grabFrom.Y) > 6) { grabOn = true; SetCursor(Hand(true)); }
	grabPt = p;
	if (!grabOn) return;
	GrabAim();
	Redraw();
}
static void GrabDrop()
{
	const bool on = grabOn && grabTo >= 0 && grabTo < (int)grabRows.size() && grabHow;
	const int kind = grabNow.kind, key = grabNow.key, how = grabHow, to = on ? grabRows[grabTo].key : 0;
	const bool out = grabOut;
	GrabStop();
	if (on) (kind ? SceneDrop : PieceDrop)(key, to, how, out);
	Redraw();
}
// A conta de onde a linha cai. of diz a pasta de cada uma (0 nenhuma). g: a pasta em que ela fica, ou -1 para não mudar; junto: vira uma pasta nova com a de destino.
static bool GrabPlan(std::vector<int> &seq, const std::function<int(int)> &of, int key, int to, int how, bool out, int &g, bool &with)
{
	g = -1;
	with = false;
	auto edge = [&](int f, bool end) { int e = -1; for (int i : seq) if (of(i) == f) { e = i; if (!end) break; } return e; };
	std::vector<int> block;
	for (int i : seq) if (key >= 0 ? i == key : of(i) == -key) block.push_back(i);
	if (block.empty()) return false;
	int anchor = to;
	bool after = how != 1;
	if (to < 0) {
		anchor = edge(-to, how == 2);
		after = how == 2;
		if (key >= 0) g = how == 3 ? -to : 0;
	} else if (key >= 0) {
		const int in = of(to);
		if (how == 3 && !in) with = true;
		else g = out ? 0 : in;
		if (out && in) anchor = edge(in, true);
	} else if (of(to)) anchor = edge(of(to), after); // uma pasta não entra na outra
	if (std::find(block.begin(), block.end(), anchor) != block.end()) {
		if (block.size() > 1 || g < 0) return false;
		return true; // só mudou de pasta
	}
	std::vector<int> v;
	bool put = false;
	auto all = [&] { v.insert(v.end(), block.begin(), block.end()); put = true; };
	if (anchor < 0) all(); // a pasta está vazia: fica no topo
	for (int i : seq) {
		if (std::find(block.begin(), block.end(), i) != block.end()) continue;
		if (i == anchor && !after) all();
		v.push_back(i);
		if (i == anchor && after) all();
	}
	if (!put) return false;
	seq = v;
	return true;
}
// A linha que está na mão fica apagada no lugar de onde saiu.
static void GrabDim(int kind, int key, RectF r, float rad) { if (GrabIs(kind, key)) Fill(r, rad, (M().panel & 0xFFFFFF) | 0xB0000000); }
static std::wstring SceneFoldName(int f);
static void GrabDraw()
{
	if (grabNow.kind == 1 && (grabNow.key < 0 ? -grabNow.key > (int)cfg.scFold.size() : grabNow.key >= SceneAll())) { GrabStop(); return; }
	if (!grabOn) return;
	if (grabNow.kind == 0 && srcMax && grabPt.X > grabView.X - 40 && grabPt.X < grabView.GetRight() + 40) {
		const int d = grabPt.Y < grabView.Y + 22 ? -5 : grabPt.Y > grabView.GetBottom() - 22 ? 5 : 0;
		const int was = srcOff;
		srcOff = max(0, min(srcMax, srcOff + d));
		if (srcOff != was) moving = true;
	}
	GrabAim();
	const float rad = 13;
	if (grabTo >= 0 && grabHow) {
		const GrabRow &g = grabRows[grabTo];
		if (grabHow == 3) {
			Fill(g.r, rad, (A().bg & 0xFFFFFF) | 0x3A000000);
			Stroke(RectF(g.r.X + 1, g.r.Y + 1, g.r.Width - 2, g.r.Height - 2), rad - 1, A().bg, 2);
		} else {
			// O traço mostra o vão em que ela entra.
			const float in = g.in && grabOut ? -14.f : 0.f;
			RectF l = g.side ? RectF(grabHow == 1 ? g.r.X - 5.5f : g.r.GetRight() + 2.5f, g.r.Y + 4, 3, g.r.Height - 8) : RectF(g.r.X + 6 + in, grabHow == 1 ? g.r.Y - 4.5f : g.r.GetBottom() + 1.5f, g.r.Width - 12 - in, 3);
			Fill(l, 1.5f, A().bg);
			if (!g.side) Fill(RectF(l.X - 4, l.Y - 2.5f, 8, 8), 4, A().bg);
		}
	}
	const bool scene = grabNow.kind == 1;
	const std::wstring t = grabNow.key < 0 ? scene ? SceneFoldName(-grabNow.key) : FolderText(-grabNow.key) : scene ? SceneName(grabNow.key) : ElName(grabNow.key);
	const wchar_t *icon = grabNow.key < 0 ? L"\uE8B7" : scene ? (grabNow.key == 0 ? L"\uE7F4" : grabNow.key < 4 ? ic[grabNow.key] : L"\uE734") : grabNow.key >= 10 && ItemOf(grabNow.key) ? KINDS[ItemOf(grabNow.key)->type].icon : grabNow.key == 0 ? L"\uE714" : grabNow.key == 1 ? L"\uE8D2" : grabNow.key == 2 ? L"\uE916" : L"\uE8BD";
	const std::wstring how = grabHow != 3 ? L"" : grabRows[grabTo].key < 0 || grabRows[grabTo].in ? L"Guardar na pasta" : L"Agrupar";
	const float w = min(300.f, max(150.f, TextW(t, 14, SEMI) + 64)), hw = how.empty() ? 0 : TextW(how, 12, SEMI) + 20;
	const RectF q(min(grabPt.X + 10, CW - w - 6), min(grabPt.Y + 8, CH - 72), w, 40);
	for (int i = 3; i; i--) Fill(RectF(q.X - i, q.Y - i + 3, q.Width + 2 * i, q.Height + 2 * i), 13.f + i, 0x16000000);
	Fill(q, 13, M().raised | 0xFF000000);
	Stroke(q, 13, A().bg, 1.5f);
	Icon(icon, RectF(q.X + 12, q.Y, 22, 40), 15, M().text);
	Txt(t, RectF(q.X + 42, q.Y, w - 50, 40), 14, SEMI, M().text);
	if (hw > 0) {
		const RectF b(q.X + 10, q.GetBottom() - 5, hw, 24);
		Fill(b, 12, A().bg);
		Txt(how, b, 12, SEMI, A().fg, 1);
	}
}
