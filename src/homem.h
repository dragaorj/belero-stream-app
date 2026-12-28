// O nome e o jeito de falar da assistente. Os textos do app foram escritos para "Simone", no feminino. Quando a pessoa escolhe outro nome
// ou um homem, estes pedaços mudam no texto já traduzido. "^" no começo: só vale no início da frase.
#pragma once
struct Vira { const wchar_t *code; const wchar_t *was, *now; };
static const Vira VIRA[] = {
	{L"pt", L"A Simone", L"O Simone"}, {L"pt", L"a Simone", L"o Simone"}, {L"pt", L"Simone pronta", L"Simone pronto"}, {L"pt", L"Simone está pronta", L"Simone está pronto"}, {L"pt", L"Ela tenta", L"Ele tenta"}, {L"pt", L"Ela volta", L"Ele volta"}, {L"pt", L"sozinha", L"sozinho"}, {L"pt", L"^Pronta.", L"Pronto."},
	{L"ar", L"جاهزة. يمكنك مناداتها", L"جاهز. يمكنك مناداته"}, {L"ar", L"لم تفتح Simone", L"لم يفتح Simone"}, {L"ar", L"لم تجد Simone", L"لم يجد Simone"}, {L"ar", L"ستحاول", L"سيحاول"}, {L"ar", L"تلقاء نفسها", L"تلقاء نفسه"}, {L"ar", L"نادِها", L"نادِه"}, {L"ar", L"قصّي", L"قصّ"}, {L"ar", L"جاهزة. تفضّل", L"جاهز. تفضّل"},
	{L"cs", L"připravená. Stačí ji", L"připravený. Stačí ho"}, {L"cs", L"^Simone se neotevřela", L"Simone se neotevřel"}, {L"cs", L"Simone nenašla", L"Simone nenašel"}, {L"cs", L"to sama", L"to sám"}, {L"cs", L"ji zavolej", L"ho zavolej"},
	{L"de", L"ruf sie", L"ruf ihn"}, {L"de", L"Ruf sie", L"Ruf ihn"}, {L"de", L"Sie versucht", L"Er versucht"},
	{L"el", L"Η Simone", L"Ο Simone"}, {L"el", L"της Simone", L"του Simone"}, {L"el", L"έτοιμη. Μπορείς να τη ", L"έτοιμος. Μπορείς να τον "}, {L"el", L"μόνη της", L"μόνος του"}, {L"el", L"φώναξέ την", L"φώναξέ τον"}, {L"el", L"τη Simone", L"τον Simone"}, {L"el", L"^Έτοιμη.", L"Έτοιμος."},
	{L"en", L"call her", L"call him"}, {L"en", L"She'll", L"He'll"}, {L"en", L"on her own", L"on his own"},
	{L"es", L"^Simone está lista. Ya puedes llamarla", L"Simone está listo. Ya puedes llamarlo"}, {L"es", L"intentarlo sola", L"intentarlo solo"}, {L"es", L"llámala", L"llámalo"}, {L"es", L"^Lista.", L"Listo."},
	{L"fr", L"^Simone est prête", L"Simone est prêt"}, {L"fr", L"^Simone ne s’est pas ouverte", L"Simone ne s’est pas ouvert"}, {L"fr", L"Elle réessaiera toute seule", L"Il réessaiera tout seul"}, {L"fr", L"assistante vocale", L"assistant vocal"}, {L"fr", L"appelle-la", L"appelle-le"}, {L"fr", L"^Prête.", L"Prêt."},
	{L"hi", L"खुल रही है", L"खुल रहा है"}, {L"hi", L"Simone नहीं खुली", L"Simone नहीं खुला"}, {L"hi", L"कोशिश करेगी", L"कोशिश करेगा"},
	{L"it", L"^Simone è pronta. Puoi chiamarla", L"Simone è pronto. Puoi chiamarlo"}, {L"it", L"^Simone non si è aperta", L"Simone non si è aperto"}, {L"it", L"da sola", L"da solo"}, {L"it", L"chiamala", L"chiamalo"}, {L"it", L"chiedile", L"chiedigli"}, {L"it", L"^Pronta.", L"Pronto."},
	{L"nl", L"Roep haar", L"Roep hem"}, {L"nl", L"Ze probeert", L"Hij probeert"},
	{L"pl", L"Simone gotowa. Możesz ją", L"Simone gotowy. Możesz go"}, {L"pl", L"^Simone się nie otworzyła", L"Simone się nie otworzył"}, {L"pl", L"Simone nie znalazła", L"Simone nie znalazł"}, {L"pl", L"Sama spróbuje", L"Sam spróbuje"},
	{L"ro", L"s-o chemi", L"să-l chemi"}, {L"ro", L"singură", L"singur"}, {L"ro", L"heam-o", L"heamă-l"},
	{L"ru", L"Simone готова", L"Simone готов"}, {L"ru", L"^Simone не открылась", L"Simone не открылся"}, {L"ru", L"Simone не нашла", L"Simone не нашёл"}, {L"ru", L"Она сама", L"Он сам"}, {L"ru", L"^Готова.", L"Готов."},
	{L"sv", L"Hon försöker", L"Han försöker"}, {L"sv", L"ropa på henne", L"ropa på honom"},
	{L"uk", L"Simone готова", L"Simone готовий"}, {L"uk", L"^Simone не відкрилася", L"Simone не відкрився"}, {L"uk", L"Simone не знайшла", L"Simone не знайшов"}, {L"uk", L"Вона сама", L"Він сам"}, {L"uk", L"^Готова.", L"Готовий."},
	{L"vi", L"Cô ấy", L"Anh ấy"}, {L"zh", L"她", L"他"},
	// "Você fala como quiser e ela entende"
	{L"pt", L"e ela entende", L"e ele entende"}, {L"pt", L"e ela percebe", L"e ele percebe"}, {L"pt", L"enquanto está ligada", L"enquanto está ligado"}, {L"ar", L"وهي تفهم. تستخدم", L"وهو يفهم. يستخدم"}, {L"ar", L"ما دامت تعمل", L"ما دام يعمل"}, {L"cs", L"a ona rozumí. Dokud je zapnutá", L"a on rozumí. Dokud je zapnutý"}, {L"de", L"und sie versteht", L"und er versteht"}, {L"de", L"solange sie an ist", L"solange er an ist"}, {L"el", L"εκείνη καταλαβαίνει. Όσο είναι ανοιχτή", L"εκείνος καταλαβαίνει. Όσο είναι ανοιχτός"}, {L"en", L"and she understands", L"and he understands"}, {L"es", L"y ella te entiende", L"y él te entiende"}, {L"es", L"mientras está encendida", L"mientras está encendido"}, {L"fr", L"et elle comprend", L"et il comprend"}, {L"fr", L"tant qu’elle est activée", L"tant qu’il est activé"}, {L"hi", L"समझ लेती है", L"समझ लेता है"}, {L"hi", L"इस्तेमाल करती है", L"इस्तेमाल करता है"}, {L"it", L"e lei capisce", L"e lui capisce"}, {L"it", L"finché è accesa", L"finché è acceso"}, {L"nl", L"en ze begrijpt", L"en hij begrijpt"}, {L"nl", L"zolang ze aanstaat", L"zolang hij aanstaat"}, {L"pl", L"a ona rozumie. Gdy jest włączona", L"a on rozumie. Gdy jest włączony"}, {L"ro", L"și ea înțelege", L"și el înțelege"}, {L"ro", L"cât timp e pornită", L"cât timp e pornit"}, {L"ru", L"и она поймёт. Пока включена", L"и он поймёт. Пока включён"}, {L"sv", L"och hon förstår", L"och han förstår"}, {L"sv", L"så länge hon är på", L"så länge han är på"}, {L"uk", L"і вона зрозуміє. Поки ввімкнена", L"і він зрозуміє. Поки ввімкнений"}, {L"vi", L"cô ấy", L"anh ấy"}};
static std::wstring trNome = L"Simone"; // como a pessoa chama a assistente
static bool trHomem = false;
static void TrTodos(std::wstring &s, const std::wstring &was, const std::wstring &now) { for (size_t p = 0; (p = s.find(was, p)) != std::wstring::npos; p += now.size()) s.replace(p, was.size(), now); }
static std::wstring TrVira(std::wstring s, const wchar_t *code)
{
	if (trHomem) for (auto &v : VIRA) {
		if (wcsncmp(v.code, code, 2)) continue;
		if (v.was[0] != L'^') TrTodos(s, v.was, v.now);
		else if (const size_t n = wcslen(v.was + 1); !s.compare(0, n, v.was + 1)) s.replace(0, n, v.now);
	}
	// "Simones KI": nome que já acaba em S não ganha outro.
	if (wcschr(L"sSxXzZß", trNome.back())) { if (!wcsncmp(code, L"de", 2)) TrTodos(s, L"Simones ", L"Simone’ "); if (!wcsncmp(code, L"sv", 2)) TrTodos(s, L"Simones ", L"Simone "); }
	TrTodos(s, L"Simone", trNome);
	return s;
}
