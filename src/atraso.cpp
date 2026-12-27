// O atraso da live, que muda com ela no ar.
// O motor do OBS só aceita o atraso na hora de conectar. Aqui a fila é nossa: ela fica entre a imagem pronta e o envio, e a conexão nunca para.
// Aumentar: a última imagem fica parada, em silêncio, até completar. Diminuir: um pedaço da fila é pulado. Os dois só acontecem numa imagem inteira, para nada chegar quebrado.
#include <obs.h>
#include <util/bmem.h>
#include <util/platform.h>
#include <deque>
#include <vector>
#include <memory>
#include <mutex>
#include <atomic>
#include <cstring>
#include <algorithm>
#include "atraso.h"

typedef void (*Send)(void *, encoder_packet *);
struct Line {
	obs_output_t *out = nullptr;
	void *data = nullptr;
	Send send = nullptr;
	std::atomic<int> want{0}, left{-1}; // o atraso pedido e quanto falta, em segundos; -1: nada mudando
	std::atomic<int> held{0}; // o atraso que já está na fila, para saber quanto falta ao encerrar
	std::atomic<bool> ending{false}, ended{false}, again{false}; // again: a conexão caiu e vai recomeçar
	uint64_t endAsk = 0;
	// Daqui para baixo só a linha de execução que entrega os pacotes mexe.
	std::deque<encoder_packet> q;
	encoder_packet key{};               // a última imagem inteira que saiu, para ficar parada
	int cur = 0;                        // o atraso em vigor, em segundos
	int64_t now = -1, ticks = 0, usec = 0; // o agora da live; o atraso em quadros e em microssegundos
	int64_t lastV = INT64_MIN, lastP = INT64_MIN, lastA[MAX_OUTPUT_AUDIO_ENCODERS], lastFill = INT64_MIN, endAt = -1;
	bool still = false;                 // a imagem está parada
	Line() { std::fill(std::begin(lastA), std::end(lastA), INT64_MIN); }
	~Line() { Clear(); }
	void Clear() { for (auto &p : q) obs_encoder_packet_release(&p); q.clear(); if (key.data) obs_encoder_packet_release(&key); key = {}; }

	static int64_t Us(int64_t t, const encoder_packet &p) { return t * 1000000 / p.timebase_den; } // o motor já conta o tempo em pedaços de 1/timebase_den
	void Restart()
	{
		Clear();
		cur = 0; ticks = usec = 0; now = -1; still = false; lastFill = INT64_MIN; lastV = lastP = INT64_MIN;
		std::fill(std::begin(lastA), std::end(lastA), INT64_MIN);
	}
	// Quantos quadros dá este atraso, sem nunca voltar no tempo em relação ao que já saiu.
	void Shift(int64_t us, const encoder_packet &k)
	{
		const int64_t f = std::max(1, (int)k.timebase_num); // um quadro
		ticks = (us * k.timebase_den / 1000000 + f / 2) / f * f;
		if (lastV != INT64_MIN) { const int64_t least = std::max(lastV + 1 - k.dts, lastP + 1 - k.pts); if (ticks < least) ticks = (least + f - 1) / f * f; }
		usec = Us(ticks, k);
	}
	void Put(encoder_packet p, int64_t add)
	{
		p.pts += add; p.dts += add;
		const int64_t us = Us(add, p);
		p.dts_usec += us; p.sys_dts_usec += us;
		if (p.type == OBS_ENCODER_AUDIO) {
			int64_t &l = lastA[p.track_idx % MAX_OUTPUT_AUDIO_ENCODERS];
			if (l != INT64_MIN && p.dts < l + 512) return; // um pedaço de som tem 1024 amostras: menos da metade disso seria som por cima de som
			l = p.dts;
		} else {
			if (p.dts <= lastV) return;
			lastV = p.dts; lastP = std::max(lastP, p.pts);
		}
		send(data, &p);
	}
	void Out(encoder_packet &p)
	{
		if (p.type == OBS_ENCODER_VIDEO) {
			if (p.keyframe) { if (key.data) obs_encoder_packet_release(&key); obs_encoder_packet_ref(&key, &p); }
			Put(p, ticks);
		} else Put(p, (usec * p.timebase_den + 500000LL) / 1000000LL);
	}
	// No lugar do que acabou de chegar: a mesma imagem de novo, ou um pedacinho de silêncio.
	void Fill(const encoder_packet &p, const encoder_packet &pic)
	{
		if (p.type == OBS_ENCODER_AUDIO) {
			static const uint8_t HUSH[] = {0x21, 0x10, 0x04, 0x60, 0x8C, 0x1C}; // um quadro de AAC estéreo sem som
			encoder_packet s = p, o;
			long *mem = (long *)bmalloc(sizeof(long) + sizeof HUSH);
			*mem = 1;
			memcpy(mem + 1, HUSH, sizeof HUSH);
			s.data = (uint8_t *)(mem + 1);
			s.size = sizeof HUSH;
			o = s;
			Put(s, 0);
			obs_encoder_packet_release(&o);
			return;
		}
		if (!pic.data) return;
		// Uma imagem inteira pesa: o intervalo entre elas segura o envio abaixo de 4 Mbps.
		if (lastFill != INT64_MIN && p.dts_usec - lastFill < std::max<int64_t>(500000, (int64_t)pic.size * 2)) return;
		lastFill = p.dts_usec;
		encoder_packet s = pic;
		s.pts = p.dts + (pic.pts - pic.dts); s.dts = p.dts;
		s.dts_usec = p.dts_usec; s.sys_dts_usec = p.sys_dts_usec;
		Put(s, 0);
	}
	void Take(encoder_packet *p)
	{
		if (again.exchange(false) || (now >= 0 && p->dts_usec + 1000000 < now)) Restart(); // reconectou: a conta recomeça do zero
		now = std::max(now, p->dts_usec);
		const int to = want;
		if (ending && endAt < 0) endAt = now;
		if (!to && !cur && !still && q.empty() && endAt < 0) { Out(*p); return; }
		if (endAt < 0) { encoder_packet r; obs_encoder_packet_ref(&r, p); q.push_back(r); }
		const int64_t goal = to * 1000000LL;
		// Diminuir: assim que uma imagem inteira cabe no atraso novo, o que vem antes dela é pulado.
		if (to < cur && !still && endAt < 0) {
			for (size_t i = q.size(); i-- > 0;) {
				const encoder_packet &k = q[i];
				if (k.dts_usec + goal > now) continue;
				if (k.dts_usec + goal < now - 100000) break; // já passou: espera a próxima
				if (k.type != OBS_ENCODER_VIDEO || !k.keyframe) continue;
				for (size_t n = 0; n < i; n++) { obs_encoder_packet_release(&q.front()); q.pop_front(); }
				Shift(goal, q.front());
				cur = to;
				break;
			}
		}
		bool fill = false;
		while (!q.empty()) {
			encoder_packet &h = q.front();
			const bool whole = h.type == OBS_ENCODER_VIDEO && h.keyframe;
			if (still) {
				if (h.dts_usec + goal > now) { fill = true; break; }
				const int64_t is = now - h.dts_usec;
				Shift(std::max(goal, is), h);
				still = false; cur = is > goal + 100000 ? std::max(to + 1, (int)(is / 1000000)) : to; // pediram menos no meio do caminho: depois diminui
			}
			if (h.dts_usec + usec > now) break;
			if (to > cur && whole && endAt < 0) { still = true; lastFill = INT64_MIN; continue; }
			Out(h);
			obs_encoder_packet_release(&h);
			q.pop_front();
		}
		if (fill) Fill(*p, q.front());
		else if (endAt >= 0 && q.empty()) { ended = true; Fill(*p, key); }
		int l = -1;
		if (endAt >= 0) l = -1;
		else if (still && !q.empty()) l = (int)((q.front().dts_usec + goal - now + 999999) / 1000000);
		else if (to != cur) l = to > cur ? to - cur : 0;
		left = l;
		held = std::max(cur, still ? to : 0);
	}
};
static std::mutex mx;
static std::vector<std::shared_ptr<Line>> lines;
static std::shared_ptr<Line> Find(const void *data) { std::lock_guard<std::mutex> g(mx); for (auto &l : lines) if (l->data == data) return l; return nullptr; }
static std::shared_ptr<Line> Of(const obs_output_t *o) { std::lock_guard<std::mutex> g(mx); for (auto &l : lines) if (l->out == o) return l; return nullptr; }
static void Gate(void *data, encoder_packet *p)
{
	auto l = Find(data);
	if (!l) return;
	if (p) l->Take(p); else l->send(data, p);
}
// Cada saída guarda a própria lista de funções. A nossa entra no lugar da que recebe os pacotes, só nesta saída; se algo não bater, nada é trocado.
bool DelayHook(obs_output_t *o, int secs)
{
	const char *id = obs_output_get_id(o);
	void *data = obs_obj_get_data(o);
	if (!id || !data) return false;
	for (size_t at = 0; at < 1024; at += sizeof(void *)) {
		auto *info = (obs_output_info *)((char *)o + at);
		if (info->id != id) continue;
		if (info->flags != obs_output_get_flags(o) || !info->create || !info->encoded_packet || info->raw_video || info->raw_audio) return false;
		auto l = std::make_shared<Line>();
		l->out = o; l->data = data; l->send = info->encoded_packet; l->want = secs;
		{ std::lock_guard<std::mutex> g(mx); lines.push_back(l); }
		info->encoded_packet = Gate;
		return true;
	}
	return false;
}
void DelayFree(const obs_output_t *o) { std::lock_guard<std::mutex> g(mx); lines.erase(std::remove_if(lines.begin(), lines.end(), [o](auto &l) { return l->out == o; }), lines.end()); }
void DelayAgain(const obs_output_t *o) { if (auto l = Of(o)) l->again = true; }
bool DelayHas(const obs_output_t *o) { return Of(o) != nullptr; }
void DelayTo(int secs) { std::lock_guard<std::mutex> g(mx); for (auto &l : lines) l->want = secs; }
int DelayLeft() { std::lock_guard<std::mutex> g(mx); int n = -1; for (auto &l : lines) n = std::max(n, l->left.load()); return n; }
// Encerrar com atraso: o que ainda está na fila termina de sair. Pedir de novo encerra na hora.
bool DelayEnd(const obs_output_t *o)
{
	auto l = Of(o);
	if (!l || (!l->want && !l->held)) return false;
	const uint64_t t = os_gettime_ns();
	if (l->ending) { if (t - l->endAsk < 1500000000ULL) return true; l->ended = true; return false; }
	l->endAsk = t;
	l->ending = true;
	return true;
}
bool DelayStill(const obs_output_t *o) { auto l = Of(o); return l && l->ending && !l->ended; }
bool DelayDone(const obs_output_t *o)
{
	auto l = Of(o);
	return l && l->ending && (l->ended || l->again || os_gettime_ns() - l->endAsk > (uint64_t)(std::max<int>(l->want, l->held) + 10) * 1000000000ULL);
}
