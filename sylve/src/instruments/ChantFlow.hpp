#pragma once
// (2026-12-25, chant2) CHANT's FLOW: a melody that makes itself as it plays, without end, as a modular patch does (a
// looping shift register into a quantizer, a rhythm of its own). + STYLE 5/5 FLOW: Flow, Lock, Steps, Fill, Spread,
// Bias, Chord, Jump. Pure C++17, nothing allocated; ChantCore.hpp plays it instead of the phrase, never written.
//
// The loop holds no notes but draws (FlowCell): a rank for the rhythm, two voltages for the pitch, a die. Each step makes
// its note of them when it plays, through the settings as they are then. So a knob, a MOD, a route or a scene is heard at
// the next step, the loop frozen or not; and a frozen loop with still settings is the same loop, note for note.
//
//   Lock    at each step, the chance that its draw is made again: (1 - Lock)^3.5. 0 = every step new, 50 % = about one
//           change in a loop of 16, 100 % = none. The rhythm is redrawn less than the pitch: it is what one recognizes.
//   Fill    the steps in their order: under 50 % the figures of the style lose their weakest notes, at 50 % they are as
//           GEN's cells say them (ChantTune.hpp hookRhythm), over it the gaps fill, the strongest first.
//   PHRASE  the draws are the steps of the phrase written, and what they drifted from it.
#include "ChantTune.hpp"

namespace chant {

enum FlowMode { FLOW_OFF, FLOW_ON, FLOW_PHRASE };
constexpr int kFlowMin = 2, kFlowMax = 64;  // Steps
constexpr int kFlowAhead = 16;              // the steps known ahead (the lengths, ANSWER)
constexpr int kFlowDone = kMaxSteps;        // the steps played, for KEEP

struct FlowSet {
	int mode = FLOW_OFF;
	float lock = 0.5f;
	int steps = 16;
	float fill = 0.5f, spread = 0.5f, bias = 0.f, chord = 0.5f, jump = 0.25f;
};
struct FlowCell {
	uint8_t th = 0;               // it plays while Fill is over it (1..254); PHRASE: 1 = its rhythm turned over
	int8_t walk = 0, wild = 0;    // the pitch, by steps / anywhere (-127..127)
	uint8_t dice = 0;
	uint8_t from = 0;             // PHRASE: the step of the phrase, + 1
	int8_t drift = 0;             // PHRASE: degrees away from it
	bool operator==(const FlowCell& o) const { return th == o.th && walk == o.walk && wild == o.wild && dice == o.dice && from == o.from && drift == o.drift; }
};
struct FlowLoop {
	FlowCell c[kFlowMax];
	uint32_t seed = 0, mark = 0;  // mark: the phrase it was laid from (PHRASE)
	bool has = false;
};

/// A loop as the project keeps it: twelve hexadecimal digits a draw. Not for the audio thread.
inline void flowText(const FlowLoop& l, char* out) {
	for (int i = 0; i < kFlowMax; i++) {
		const FlowCell& c = l.c[i];
		std::snprintf(out + 12 * i, 13, "%02x%02x%02x%02x%02x%02x", c.th, static_cast<uint8_t>(c.walk), static_cast<uint8_t>(c.wild), c.dice, c.from,
		              static_cast<uint8_t>(c.drift));
	}
}
/// Back; a text that is not one: no loop (drawn again at the next step).
inline void flowRead(const char* t, FlowLoop& l) {
	l.has = false;
	if (!t || std::strlen(t) != 12u * kFlowMax)
		return;
	auto hex = [](char ch) { return ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : -1; };
	for (int i = 0; i < kFlowMax; i++) {
		uint8_t b[6];
		for (int k = 0; k < 6; k++) {
			const int hi = hex(t[12 * i + 2 * k]), lo = hex(t[12 * i + 2 * k + 1]);
			if (hi < 0 || lo < 0)
				return;
			b[k] = static_cast<uint8_t>(hi * 16 + lo);
		}
		FlowCell& c = l.c[i];
		c.th = b[0];
		c.walk = static_cast<int8_t>(b[1]);
		c.wild = static_cast<int8_t>(b[2]);
		c.dice = b[3];
		c.from = b[4] > kMaxSteps ? 0 : b[4];
		c.drift = static_cast<int8_t>(b[5]);
	}
	l.has = true;
}

inline int flowMod(int64_t a, int b) { return static_cast<int>(((a % b) + b) % b); }
inline int64_t flowDiv(int64_t a, int64_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

class Flow {
public:
	Phrase ph;          // what plays, on a ring of whole bars: the last steps, and the next kFlowAhead as they stand
	int64_t at = kNever;  // the step reached (from Core's start), kNever = none
	int step = 0;       // its place in the loop
	int sounding = 0;   // how many notes the loop has now
	float volts = 0.5f; // the draw of the last note, 0..1
	static constexpr int64_t kNever = INT64_MIN;

	void stop() {
		if (at != kNever)
			lastAt_ = at;
		at = kNever;
	}
	/// The loop drawn from its start, or laid from the phrase `src` (`phase`: the step its first step falls on).
	void lay(FlowLoop& L, const Phrase* src, int64_t phase, int64_t n, const FlowSet& s) {
		if (src) {
			const int64_t base = n - flowMod(n, s.steps);
			for (int j = 0; j < kFlowMax; j++) {
				const uint32_t h = hash(L.seed ^ 0xF17u, static_cast<uint32_t>(j));
				L.c[j] = FlowCell();
				draw(L.c[j], j ? L.c[j - 1] : FlowCell(), h);
				L.c[j].from = static_cast<uint8_t>(flowMod(base + j - phase, src->length) + 1);
			}
		}
		else
			for (int j = 0; j < kFlowMax; j++)
				L.c[j] = fresh(L, j, j ? L.c[j - 1] : FlowCell(), hash(L.seed ^ 0xF10u, static_cast<uint32_t>(j)));
		L.has = true;
	}
	/// MUTATE by hand: `part` of the draws again.
	void shake(FlowLoop& L, uint32_t sd, float part) {
		for (int j = 0; j < kFlowMax; j++)
			if (hash01(sd, static_cast<uint32_t>(j)) < part) {
				const uint8_t th = L.c[j].th;
				L.c[j] = fresh(L, j, j ? L.c[j - 1] : FlowCell(), hash(sd, 0x100u + static_cast<uint32_t>(j)));
				if (hash01(sd, 0x200u + static_cast<uint32_t>(j)) >= part)
					L.c[j].th = th;
			}
	}
	/// The style, the grid and the meter the rhythm is drawn in; before any other call.
	void prepare(const Key& k, int st, uint32_t seed, int div, const GenSet& set) {
		const uint64_t m = core::meter::current().pack();
		if (ready_ && st == st_ && seed == seed_ && div == div_ && m == meter_ && std::memcmp(set.k, set_.k, sizeof(set.k)) == 0) {
			c_.k = &k;
			if (k.scale != scale_ || k.root != root_) {  // (corr3) Core's key moved: the notes of the chords with it
				scale_ = k.scale;
				root_ = k.root;
				for (int d = -32; d < 48; d++)
					c_.pcs[d + 32] = static_cast<int8_t>(k.pc(k.pitch(d)));
			}
			return;
		}
		scale_ = k.scale;
		root_ = k.root;
		if (div != div_ || m != meter_)
			forget();
		ready_ = true;
		st_ = st;
		seed_ = seed;
		div_ = div;
		meter_ = m;
		set_ = set;
		const int barTicks = core::meter::ticksPerBar(), stT = kDivTicks[div];
		const int bar = barTicks % stT == 0 ? barTicks / stT : 0;
		c_ = tune::Ctx();
		tune::makeCtx(c_, k, plan_, st, recipeOf(st, seed), 0.5f, 0.5f, set, div, bar && 4 * bar <= kMaxSteps ? 4 * bar : 64);
		sec_ = c_.sec < 1 ? 1 : (c_.sec > 32 ? 32 : c_.sec);
		ring_ = 64;
		for (int r = kFlowMax; r <= kMaxSteps; r++)
			if (r * stT % barTicks == 0) {
				ring_ = r;
				break;
			}
		for (Bed& b : bed_)
			b.has = false;
	}
	/// Step `n` starts: its draw (again, or as it is), its note, and the ones that would follow.
	void next(FlowLoop& L, const Phrase* src, int64_t phase, int64_t n, const FlowSet& s, const Harmony& h) {
		if (at == kNever || n > at + ring_ - kFlowAhead || n < at)
			forget();
		stable_ = h.stable(*c_.k);
		if (src) {
			long sum = 0;
			for (int i = 0; i < src->count; i++)
				sum += src->n[i].degree;
			mean_ = src->count ? static_cast<float>(sum) / static_cast<float>(src->count) : 0.f;
		}
		at = n;
		step = advance(L, src, phase, n, s);
		sim_ = L;
		bool on[kFlowAhead + 1];
		for (int i = 0; i <= kFlowAhead; i++) {
			const int p = i ? advance(sim_, src, phase, n + i, s) : step;
			on[i] = note(sim_.c[p], src, n + i, s, win_[i]);
			if (!i && on[0])
				volts = 0.5f + 0.5f * voice(sim_.c[p], s);
		}
		for (int i = 0; i <= kFlowAhead; i++) {
			const int r = flowMod(n + i, ring_);
			on_[r] = on[i];
			if (!on[i])
				continue;
			int gap = 1;
			while (i + gap <= kFlowAhead && !on[i + gap])
				gap++;
			const bool known = i + gap <= kFlowAhead;
			Note& w = win_[i];
			if (!w.len)  // a note of FLOW's own: as long as the style holds
				w.len = static_cast<uint8_t>(gap < hold(w, s) ? gap : hold(w, s));
			else if (known && w.len > gap)
				w.len = static_cast<uint8_t>(gap);
			if (!known || w.len < gap)
				w.slide = 0;
			w.start = static_cast<uint8_t>(r);
			ring_n_[r] = w;
		}
		sounding = 0;
		for (int p = 0; p < s.steps; p++) {
			Note w;
			sounding += note(L.c[p], src, n - step + p, s, w);
		}
		const int d = flowMod(n, kFlowDone);
		doneAt_[d] = n;
		doneOn_[d] = on[0];
		if (on[0])
			done_[d] = win_[0];
		ph.div = static_cast<uint8_t>(div_);
		ph.length = static_cast<uint8_t>(ring_);
		ph.offset = 0;
		ph.count = 0;
		for (int r = 0; r < ring_; r++)
			if (on_[r])
				ph.n[ph.count++] = ring_n_[r];
	}
	/// What was played last, as a phrase of whole bars (two, or as many as the loop has): each step where it was in the
	/// bar. False: nothing was.
	bool kept(Phrase& out, int steps) const {
		if (last() == kNever)
			return false;
		const int barTicks = core::meter::ticksPerBar(), stT = kDivTicks[div_];
		const int bar = barTicks % stT == 0 ? barTicks / stT : ring_;
		int len = 2 * bar;
		while (len < steps && len + bar <= kMaxSteps)
			len += bar;
		len = len > kMaxSteps ? (bar <= kMaxSteps ? bar : kMaxSteps) : len;
		out = Phrase();
		out.div = static_cast<uint8_t>(div_);
		out.length = static_cast<uint8_t>(len);
		for (int i = 0; i < len; i++) {
			const int64_t n = last() - i;
			const int d = flowMod(n, kFlowDone);
			if (doneAt_[d] != n || !doneOn_[d])
				continue;
			Note w = done_[d];
			w.start = static_cast<uint8_t>(flowMod(n, len));
			out.put(w);
		}
		out.fit();
		return out.has();
	}
	int ring() const { return ring_; }

private:
	struct Bed {
		int64_t b = 0;
		uint32_t on = 0;
		int H = 1;
		bool has = false;
	};
	int64_t last() const { return at != kNever ? at : lastAt_; }
	void forget() {
		if (at != kNever)
			lastAt_ = at;
		for (bool& o : on_)
			o = false;
	}
	/// The figure of the style for section `b` of the clock.
	const Bed& bed(int64_t b, uint32_t seed) {
		Bed& d = bed_[flowMod(b, 8)];
		if (d.has && d.b == b)
			return d;
		bool on[kMaxSteps];
		int H = sec_;
		Rng r(hash(seed ^ 0xBEDu, static_cast<uint32_t>(b)));
		tune::hookRhythm(c_, r, on, H);
		d.b = b;
		d.H = H < 1 ? 1 : (H > 32 ? 32 : H);
		d.on = 0;
		for (int i = 0; i < d.H; i++)
			d.on |= on[i] ? 1u << i : 0u;
		d.has = true;
		return d;
	}
	int weight(int64_t n) const { return c_.wt[flowMod(n, ring_)]; }
	static void draw(FlowCell& x, const FlowCell& prev, uint32_t h) {
		const float at = static_cast<float>(prev.walk) / 127.f, r = hash01(h, 4u);
		const float by = r < 0.12f ? 0.f : (r < 0.72f ? 0.24f : 0.48f);
		float w = at + (hash01(h, 5u) < 0.5f - 0.4f * at ? by : -by);
		w = w > 1.f ? 2.f - w : (w < -1.f ? -2.f - w : w);
		x.walk = static_cast<int8_t>(std::lround(127.f * w));
		x.wild = static_cast<int8_t>(std::lround(254.f * hash01(h, 6u) - 127.f));
		x.dice = static_cast<uint8_t>(hash(h, 7u) >> 24);
	}
	FlowCell fresh(const FlowLoop& L, int64_t n, const FlowCell& prev, uint32_t h) {
		FlowCell x;
		draw(x, prev, h);
		const Bed& b = bed(flowDiv(n, sec_), L.seed);
		const float weak = 1.f - strength(n, h);
		x.th = static_cast<uint8_t>((b.on >> (flowMod(n, sec_) % b.H)) & 1u ? 2.f + 118.f * weak : 134.f + 118.f * weak);
		return x;
	}
	float strength(int64_t n, uint32_t h) const { return 0.65f * static_cast<float>(weight(n)) / 4.f + 0.35f * hash01(h, 3u); }
	/// Step `n` of the clock: the draw of its place in the loop, made again or not. Returns the place.
	int advance(FlowLoop& L, const Phrase* src, int64_t phase, int64_t n, const FlowSet& s) {
		const int p = flowMod(n, s.steps);
		const float q = s.lock >= 1.f ? 0.f : (s.lock <= 0.f ? 1.f : std::pow(1.f - s.lock, 3.5f));
		const uint32_t h = hash(L.seed ^ 0xF10u, static_cast<uint32_t>(n));
		if (hash01(h, 1u) >= q)
			return p;
		const FlowCell& prev = L.c[(p + s.steps - 1) % s.steps];
		FlowCell& x = L.c[p];
		const bool rhythm = hash01(h, 2u) < std::sqrt(q);
		if (!src) {
			FlowCell y = fresh(L, n, prev, h);
			if (!rhythm)
				y.th = x.th;
			x = y;
			return p;
		}
		const uint8_t from = static_cast<uint8_t>(flowMod(n - phase, src->length) + 1);
		const int was = x.from == from ? x.drift : 0, far = 1 + static_cast<int>(std::lround(4.f * (1.f - s.lock)));
		draw(x, prev, h);
		x.from = from;
		int d = 0;
		if (hash01(h, 8u) >= 0.2f * s.lock) {  // else back to the phrase
			const int by = 1 + static_cast<int>(hash01(h, 9u) * static_cast<float>(far));
			d = was + (hash01(h, 10u) < 0.5f ? -by : by);
			d = d > 7 ? 7 - (d - 7) : (d < -7 ? -7 - (d + 7) : d);
		}
		x.drift = static_cast<int8_t>(d);
		if (rhythm)
			x.th = hash01(h, 11u) < 0.35f * (1.f - s.lock) ? 1 : 0;
		return p;
	}
	static float mixed(float a, float b, float x) { return a + (b - a) * x; }
	static float voice(const FlowCell& x, const FlowSet& s) { return mixed(static_cast<float>(x.walk), static_cast<float>(x.wild), s.jump) / 127.f; }
	/// The note a draw makes now. False: it is silent. `len` 0: FLOW's to give.
	bool note(const FlowCell& x, const Phrase* src, int64_t n, const FlowSet& s, Note& o) const {
		const uint32_t dh = 0xD1CEu + x.dice;
		const bool strong = weight(n) >= 2;
		const Voice& v = c_.v;
		float d;
		bool own = false;  // the phrase's note as written
		int moved = 0;
		if (src) {
			const int f = x.from ? (x.from - 1) % src->length : 0;
			const int i = src->find(f);
			const float weak = 1.f - (0.65f * static_cast<float>(weight(n)) / 4.f + 0.35f * hash01(dh, 3u));
			if (!(s.fill > ((i >= 0) != (x.th == 1) ? 0.01f : 0.52f) + 0.46f * weak))
				return false;
			int base;
			if (i >= 0) {
				o = src->n[i];
				o.micro = o.micro < 0 ? 0 : o.micro;
				base = o.degree;
				own = x.drift == 0;
			}
			else {  // a step the phrase leaves empty: near the note before it
				int b = src->count - 1;
				for (int j = 0; j < src->count && src->n[j].start < f; j++)
					b = j;
				o = Note();
				o.vel = static_cast<uint8_t>(b >= 0 ? src->n[b].vel * 3 / 4 : 80);
				base = b >= 0 ? src->n[b].degree + (x.dice % 3) - 1 : 0;
			}
			moved = x.drift;
			const float wild = s.jump > 0.3f ? (s.jump - 0.3f) * 6.f * static_cast<float>(x.wild) / 127.f : 0.f;
			d = mean_ + (static_cast<float>(base) - mean_) * 2.f * s.spread + 9.f * s.bias + wild;
		}
		else {
			if (!(255.f * s.fill > static_cast<float>(x.th)))
				return false;
			o = Note();
			o.len = 0;
			const float c = static_cast<float>(v.centre) + 9.f * s.bias;
			d = c + 9.f * s.spread * voice(x, s);
			if (v.pedal > 0.f && !strong && hash01(dh, 5u) < 0.8f * v.pedal * (1.f - s.jump))
				d = 7.f * std::floor(c / 7.f + 0.25f);  // the root the style comes back to
			float vel = static_cast<float>(strong ? v.velStrong : v.velWeak) + 12.f * (hash01(dh, 6u) - 0.5f);
			if (!c_.T.song && hash01(dh, 7u) < 0.2f)
				vel += 12.f;
			o.vel = static_cast<uint8_t>(vel < 30.f ? 30 : (vel > 127.f ? 127 : static_cast<int>(vel)));
			o.slide = hash01(dh, 8u) < v.slide ? 1 : 0;
			const int half = c_.stT / 2;
			int late = static_cast<int>(std::lround(v.lazy));
			if (!c_.tern && c_.S % 2 == 0 && flowMod(n, 2) == 1)
				late += static_cast<int>(std::lround(v.swing * static_cast<float>(half)));
			o.micro = static_cast<int8_t>(late > half ? half : late);
		}
		int deg = static_cast<int>(std::floor(d + 0.5f)) + moved;
		if (s.jump > 0.3f && hash01(dh, 9u) < 0.55f * (s.jump - 0.3f) / 0.7f)
			deg += (x.dice & 1) != 0 ? 7 : -7;
		// Chord: the notes on the beats first
		const float c = own ? 2.f * s.chord - 1.f : s.chord;
		if (c > 0.f && hash01(dh, 10u) < (strong ? std::sqrt(c) : c * c) && !steady(deg)) {
			const int way = (x.dice & 2) != 0 ? 1 : -1;
			for (int r = 1; r <= 3; r++)
				if (steady(deg + r * way) || steady(deg - r * way)) {
					deg += steady(deg + r * way) ? r * way : -r * way;
					break;
				}
		}
		while (deg < -14)
			deg += 7;
		while (deg > 21)
			deg -= 7;
		if (!own || deg != o.degree)
			o.chroma = 0;
		o.degree = static_cast<int8_t>(deg);
		return true;
	}
	bool steady(int d) const { return (stable_ >> c_.pc(d)) & 1u; }
	int hold(const Note& w, const FlowSet&) const {
		if (w.slide)
			return kFlowAhead;
		if (c_.T.fam == tune::FM_SLOW)
			return kFlowAhead;
		return c_.T.song ? 2 * c_.S : (c_.S / 2 > 0 ? c_.S / 2 : 1);
	}

	tune::Ctx c_;
	ChordPlan plan_;
	Bed bed_[8];
	FlowLoop sim_;
	Note win_[kFlowAhead + 1], ring_n_[kMaxSteps], done_[kFlowDone];
	bool on_[kMaxSteps] = {}, doneOn_[kFlowDone] = {};
	int64_t doneAt_[kFlowDone] = {}, lastAt_ = kNever;
	GenSet set_;
	uint32_t seed_ = 0;
	uint64_t meter_ = 0;
	uint16_t stable_ = 0;
	float mean_ = 0.f;
	const theory::Scale* scale_ = nullptr;  // the key c_.pcs is written in
	int root_ = 0;
	int st_ = -1, div_ = 1, sec_ = 16, ring_ = 64;
	bool ready_ = false;
};

}  // namespace chant
