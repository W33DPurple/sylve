#pragma once
// (lot 1212 styles) LIBERTE: how far a GEN leaves its style. One dose for
// every machine, at the same place (Shift + New held + encoder 8, the dose
// of GEN as Mutate is the dose of MUTATE; Instrument keeps it, key
// "pushLiberty", absent = 0). At 0 nothing here draws a single number: the
// GEN is the style's to the bit (the patches of before). Higher: notes out of
// the motif (moved along the scale), broken rhythms (a hit dropped, one
// added, one moved), octave jumps, sound settings pulled further from where
// the style put them. The dice are their own (the seed of the GEN and a salt):
// what the style drew stays what it drew, LIBERTE only moves it afterwards.
//
// FREE (a style at the end of each list that has one): the least styled,
// tables without a genre's frame, and at least kFreeFloor of LIBERTE.
//
// Pure C++17, nothing allocated, no Rack header (tests/test_lot1212_styles_liberty.cpp).
#include <cstdint>

namespace core {

constexpr float kFreeFloor = 0.5f;  // FREE: LIBERTE at least that much
/// The dose a GEN uses: the player's, at least kFreeFloor on FREE.
inline float libertyDose(float liberty, bool freeStyle) {
	float a = liberty < 0.f ? 0.f : (liberty > 1.f ? 1.f : liberty);
	return freeStyle && a < kFreeFloor ? kFreeFloor : a;
}

struct Liberty {
	float amt = 0.f;
	uint32_t s = 1u;
	Liberty(float amount, uint32_t seed) {
		amt = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
		s = (seed ^ 0x6C1B3A5Du) * 2654435761u + 0x2545F491u;
		if (!s)
			s = 1u;
	}
	bool on() const { return amt > 0.f; }
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float unit() { return static_cast<float>(next() >> 8) / 16777216.f; }
	int below(int n) { return n > 0 ? static_cast<int>(next() % static_cast<uint32_t>(n)) : 0; }
	/// True with chance amt * k (nothing drawn at 0).
	bool roll(float k) { return on() && unit() < amt * k; }

	// --- notes -----------------------------------------------------------------------
	/// A note out of the motif: chance 0.45 * amt, moved along the scale by
	/// 1 step (2-3 more as amt grows), up or down. `mask` = the pitch classes
	/// of the scale (bit 0 = C), 0 = chromatic. The note stays within lo..hi.
	int note(int midi, uint16_t mask, int lo = 0, int hi = 127) {
		if (!roll(0.45f))
			return midi;
		const int span = 1 + below(1 + static_cast<int>(amt * 2.f + 0.5f));
		const int dir = (next() & 1u) ? 1 : -1;
		int n = midi;
		for (int k = 0; k < span; k++) {
			int m = n;
			for (int t = 0; t < 12; t++) {
				m += dir;
				if (!mask || ((mask >> (((m % 12) + 12) % 12)) & 1u))
					break;
			}
			n = m;
		}
		while (n < lo)
			n += 12;
		while (n > hi)
			n -= 12;
		return n < lo ? midi : n;
	}
	/// A degree out of the motif (a scale degree, any octave): as note().
	int degree(int deg) {
		if (!roll(0.45f))
			return deg;
		const int span = 1 + below(1 + static_cast<int>(amt * 2.f + 0.5f));
		return (next() & 1u) ? deg + span : deg - span;
	}
	/// An octave jump: chance 0.25 * amt, +12 or -12 within lo..hi.
	int octave(int midi, int lo = 0, int hi = 127) {
		if (!roll(0.25f))
			return midi;
		int n = (next() & 1u) ? midi + 12 : midi - 12;
		if (n < lo || n > hi)
			n = midi + (n < lo ? 12 : -12);
		return n < lo || n > hi ? midi : n;
	}
	/// The same in octaves (-1, 0, +1 added to `oct`, clamped to lo..hi).
	int octaves(int oct, int lo, int hi) {
		if (!roll(0.25f))
			return oct;
		int o = (next() & 1u) ? oct + 1 : oct - 1;
		return o < lo ? lo : (o > hi ? hi : o);
	}

	// --- rhythm ----------------------------------------------------------------------
	/// A broken rhythm over `n` gates (true = a hit): each step has chance
	/// 0.22 * amt of being touched: a hit dropped, an empty step struck, or a
	/// hit moved to the step next to it. `onMove(from, to)` is told of each
	/// change: (i, -1) a hit gone, (-1, i) a new hit (copy a neighbour's
	/// note), (i, j) a hit moved. The downbeat (step 0) never goes.
	template <typename OnMove>
	void rhythm(bool* gate, int n, OnMove onMove) {
		if (!on() || n <= 1)
			return;
		for (int i = 0; i < n; i++) {
			if (!roll(0.22f))
				continue;
			const uint32_t k = next() % 3u;
			if (gate[i] && k == 0 && i != 0) {
				gate[i] = false;
				onMove(i, -1);
			}
			else if (!gate[i] && k != 2) {
				gate[i] = true;
				onMove(-1, i);
			}
			else if (gate[i] && i != 0) {
				const int j = (next() & 1u) ? (i + 1) % n : (i + n - 1) % n;
				if (j != 0 && !gate[j]) {
					gate[i] = false;
					gate[j] = true;
					onMove(i, j);
				}
			}
		}
	}

	// --- the sound -------------------------------------------------------------------
	/// A setting pulled further: chance 0.6 * amt, moved by up to amt * 0.6 of
	/// the range lo..hi, away from the middle more often than towards it.
	float pull(float v, float lo, float hi) {
		if (!roll(0.6f))
			return v;
		const float mid = 0.5f * (lo + hi), range = hi - lo;
		float d = (unit() * 0.6f + 0.2f) * amt * 0.6f * range;
		const bool out = unit() < 0.7f;
		const bool up = out ? v >= mid : v < mid;
		v += up ? d : -d;
		return v < lo ? lo : (v > hi ? hi : v);
	}
	/// A choice among `count` pulled away: chance 0.3 * amt, another one.
	int pick(int now, int count) {
		if (count <= 1 || !roll(0.3f))
			return now;
		int to = below(count - 1);
		return to >= now ? to + 1 : to;
	}
};

/// The pitch classes of a scale given by its semitones from the root.
template <typename T>
inline uint16_t scaleMask(const T* semis, int size, int root) {
	uint16_t m = 0;
	for (int i = 0; i < size; i++)
		m = static_cast<uint16_t>(m | (1u << ((((static_cast<int>(semis[i]) + root) % 12) + 12) % 12)));
	return m;
}
/// The dose shown: "LIBERTE 35%".
inline int libertyPercent(float a) { return static_cast<int>(a * 100.f + 0.5f); }

/// (lot2012 retourA) THE RACK'S LIBERTE DIAL (Session, Shift + New held +
/// encoder 8). A gesture (the first click after kPause seconds, or after
/// touch(): a finger put on the encoder) starts from `hand`, the true dose of
/// the machine in hand, read then; the clicks of the gesture move that dose,
/// 1 % a click, and every machine gets it. It read a dose once and wrote it
/// at every later click: a machine set by hand meanwhile was overwritten.
struct RackLibertyDial {
	static constexpr double kPause = 0.6;
	float v = -1.f;   // the dose given, -1 none yet
	double at = -1.0;  // the time of the last click, -1 = the next one starts a gesture
	bool turning(double now) const { return at >= 0.0 && now - at < kPause && v >= 0.f; }
	void touch() { at = -1.0; }
	/// A click of `delta` at `now`; `hand` (< 0: none) read only at a gesture's start.
	float turn(int delta, double now, float hand) {
		if (!turning(now))
			v = hand;
		at = now;
		const float x = (v < 0.f ? 0.f : v) + 0.01f * static_cast<float>(delta);
		v = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		return v;
	}
};


/// (lot 1212 styles) LIBERTE on a line of steps (RACINE's, SPORE's: fields
/// kind 0 rest / 1 note / 2 tie, degree, octave, accent, slide, vel): the
/// rhythm broken (a new hit takes the note before it), degrees moved,
/// octaves jumped (octLo..octHi), accents and slides flipped, velocities
/// pulled. A tie left after a rest becomes a rest. 0: nothing drawn.
template <typename StepT>
void libertyLine(StepT* st, int n, float amt, uint32_t seed, int octLo, int octHi) {
	Liberty L(amt, seed ^ 0x5EC0u);
	if (!L.on() || n <= 0)
		return;
	if (n > 128)  // (lot 1212 fusion) 128 steps since LONGUEURS (64 before: same dice up to 64)
		n = 128;
	bool g[128] = {};
	for (int i = 0; i < n; i++)
		g[i] = st[i].kind == 1;
	L.rhythm(g, n, [&](int from, int to) {
		if (to < 0) {
			st[from].kind = 0;
		} else if (from < 0) {
			int k = to;
			while (k > 0 && st[k].kind != 1)
				k--;
			const StepT src = st[k];
			st[to] = src;
			st[to].kind = 1;
		} else {
			const StepT src = st[from];
			st[to] = src;
			st[from].kind = 0;
		}
	});
	for (int i = 1; i < n; i++)
		if (st[i].kind == 2 && st[i - 1].kind == 0)
			st[i].kind = 0;
	for (int i = 0; i < n; i++) {
		if (st[i].kind != 1)
			continue;
		int d = L.degree(st[i].degree);
		st[i].degree = static_cast<decltype(st[i].degree)>(d < -14 ? -14 : (d > 21 ? 21 : d));
		st[i].octave = static_cast<decltype(st[i].octave)>(L.octaves(st[i].octave, octLo, octHi));
		if (L.roll(0.2f))
			st[i].accent = st[i].accent ? 0 : 1;
		if (L.roll(0.15f))
			st[i].slide = st[i].slide ? 0 : 1;
		st[i].vel = static_cast<decltype(st[i].vel)>(L.pull(static_cast<float>(st[i].vel), 30.f, 127.f));
	}
}

}  // namespace core
