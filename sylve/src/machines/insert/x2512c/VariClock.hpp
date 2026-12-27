#pragma once
// (lot 2512c, effets) VARICLK: a digital delay whose clock is an instrument; after the
// Lexicon Prime Time (1978) and PCM 42 (1981). The other delays here change a time: tape
// slides, the grains jump. Here the memory has a fixed number of cells and one clock
// writes AND reads them: turn it, and what is inside changes note on its way out; stop
// the writing (HOLD), and the loop is played at seven speeds, in tune.
//
// Sources (ref/moteurs/primetime/SOURCES.md): Model 93: a voltage-controlled clock
// swept by hand or by an LFO, infinite repeat; PCM 42: LFO sine and square, an
// envelope follower, a clock locked to a metronome. (est.): the ranges, the band that
// narrows with the clock. CLOCK's seven places are pure ratios (the house's).
#include "Common.hpp"

namespace ins28 {
constexpr int kClocks = 7;
constexpr const char* kLabelsClock[kClocks] = {"/2", "x2/3", "x3/4", "x1", "x4/3", "x3/2", "x2"};
constexpr const char* kLabelsSweep[] = {"SINE", "SQUARE", "ENV"};

struct VariClockFx {
	std::vector<float> d;    // two sides
	std::vector<double> at;  // the clock's count when each frame was written
	uint32_t mask = 0;
	int64_t w = 0;
	double now = 0.0, cells = 0.0, loopAt = 0.0, ghost = 0.0;
	int64_t head[3] = {};
	float sr = 48000.f, rate = 1.f, fade = 0.f, ph = 0.f, wave = 0.f, env = 0.f, rec = 1.f;
	bool held = false, start = true;
	int div = -1;
	float phOf = -1.f, phBy = 0.f, klOf = -1.f, kl = 1.f;  // the last RATE and clock worked out
	Knobs<8> k;
	OnePole lp[2][2], hp[2];
	void setSampleRate(float r) {
		sr = r > 1000.f ? r : 48000.f;
		uint32_t n = 1024;
		while (static_cast<float>(n) < 10.4f * sr)
			n <<= 1;
		if (at.size() != n) {
			d.assign(2u * n, 0.f);
			at.assign(n, 0.0);
			mask = n - 1u;
			for (size_t i = 0; i < at.size(); i++)
				at[i] = static_cast<double>(i);
			w = static_cast<int64_t>(n);
		}
		phOf = klOf = -1.f;
		reset();
	}
	sons4::Fed fed;
	void reset() {
		fed.reset();
		// An empty memory, its clock already regular: the cells written since (from the first on).
		const int64_t all = static_cast<int64_t>(mask) + 1, used = std::max<int64_t>(0, std::min(w - all, all));
		std::fill(d.begin(), d.begin() + static_cast<std::ptrdiff_t>(2 * used), 0.f);
		for (int64_t i = 0; i < used; i++)
			at[static_cast<size_t>(i)] = static_cast<double>(i);
		w = all;
		now = static_cast<double>(w);
		cells = 0.0;
		fade = ph = wave = env = 0.f;
		rec = 0.f;  // the first writing comes in in 5 ms: put in while it plays, no crack in the echo
		rate = 1.f;
		held = false;
		start = true;
		div = -1;
		for (auto& a : lp)
			a[0].z = a[1].z = 0.f;
		hp[0].z = hp[1].z = 0.f;
		k.reset();
	}
	static float ratio(int i) {
		constexpr float v[kClocks] = {0.5f, 2.f / 3.f, 0.75f, 1.f, 4.f / 3.f, 1.5f, 2.f};
		return v[i];
	}
	size_t slot(int64_t i) const { return static_cast<size_t>(static_cast<uint32_t>(i) & mask); }
	/// What the memory holds at the clock's count `t`; head `h` remembers where that was.
	void read(double t, int h, float& l, float& r) {
		const int64_t lo = w - static_cast<int64_t>(mask) + 2, hi = w - 3;
		int64_t i = head[h];
		if (i < lo || i > hi || std::fabs(at[slot(i)] - t) > 64.0) {  // far: halves
			int64_t a = lo, b = hi;
			while (b - a > 1) {
				const int64_t m = (a + b) / 2;
				(at[slot(m)] <= t ? a : b) = m;
			}
			i = a;
		}
		while (i < hi && at[slot(i + 1)] <= t)
			i++;
		while (i > lo && at[slot(i)] > t)
			i--;
		head[h] = i;
		const double x = at[slot(i)], step = at[slot(i + 1)] - x;
		const float f = clampf(static_cast<float>((t - x) / (step > 1e-9 ? step : 1e-9)), 0.f, 1.f);
		for (int c = 0; c < 2; c++) {
			auto z = [&](int64_t j) { return d[2u * slot(j) + static_cast<size_t>(c)]; };
			const float x0 = z(i - 1), x1 = z(i), x2 = z(i + 1), x3 = z(i + 2);
			const float c1 = 0.5f * (x2 - x0), c2 = x0 - 2.5f * x1 + 2.f * x2 - 0.5f * x3, c3 = 0.5f * (x3 - x0) + 1.5f * (x1 - x2);
			(c ? r : l) = ((c3 * f + c2) * f + c1) * f + x1;
		}
	}
	/// q: TIME, REPEATS, CLOCK, SWEEP, RATE, SHAPE, HOLD, LEVEL.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		const int clock = pos(q[2], kClocks), shape = pos(q[5], 3), want = pos(q[0], kDivs);
		// The writing goes out in 5 ms before it stops, and comes back in 5: no crack is kept.
		const bool asked = fed.ok(l, r, start ? 1 << 30 : static_cast<int>(cells), sr) && q[6] > 0.5f;
		rec = clampf(rec + (asked ? -200.f : 200.f) / sr, 0.f, 1.f);
		const bool hold = asked && rec <= 0.f;
		const float in = 0.2f * std::max(std::fabs(l), std::fabs(r));
		env += (in > env ? 0.01f : 12.f / sr) * (in - env);
		if (k[4] != phOf) {
			phOf = k[4];
			phBy = expMap(k[4], 0.05f, 14.f) / sr;
		}
		ph += phBy;
		ph -= std::floor(ph);
		const float aim = shape == 0 ? std::sin(6.2831853f * ph) : shape == 1 ? (ph < 0.5f ? 1.f : -1.f) : std::min(1.f, 1.6f * env);
		wave += (aim - wave) * std::min(1.f, 350.f / sr);
		const float go = k[3] == 0.f ? ratio(clock) : ratio(clock) * std::exp2(k[3] * wave);
		rate += (go - rate) * (start ? 1.f : std::min(1.f, 200.f / sr));
		// TIME: another count of cells, the two places crossfaded. The tempo moving moves it too.
		double n = divSeconds(want, c.bpm) * sr;
		while (n > 2.7 * sr)
			n *= 0.5;
		const double place = held ? now - cells + loopAt : now - cells;
		bool jump = false;
		if (start || (!held && (want != div || std::fabs(n - cells) > 0.02 * cells)) || (held && !hold)) {
			ghost = place;
			head[1] = head[0];
			jump = !start;
			if (!held || !hold)
				cells = n;
			div = want;
		}
		held = hold;
		if (!hold)
			loopAt = 0.0;
		if (jump)
			fade = 1.f;
		double t = now - cells + loopAt;
		float a = 0.f, b = 0.f;
		read(t, 0, a, b);
		if (held) {
			// The loop's seam: 8 ms into what came before its beginning.
			const double left = cells - loopAt, span = std::min(0.25 * cells, 0.008 * sr);
			if (left < span) {
				float a2 = 0.f, b2 = 0.f;
				read(t - cells, 2, a2, b2);
				const float x = static_cast<float>(left / span);
				a = x * a + (1.f - x) * a2;
				b = x * b + (1.f - x) * b2;
			}
			loopAt += rate;
			if (loopAt >= cells)
				loopAt -= cells;
		}
		if (fade > 0.f) {
			float a2 = 0.f, b2 = 0.f;
			read(std::min(ghost, now - 4.0), 1, a2, b2);
			ghost += rate;
			a += fade * (a2 - a);
			b += fade * (b2 - b);
			fade -= 80.f / sr;
			if (fade < 0.f)
				fade = 0.f;
		}
		if (!held) {
			const float fb = std::min(1.02f * k[1], sons4::feedbackCap(static_cast<float>(cells) / (sr * rate), 0.97f));
			const float kh = 40.f / sr;
			if (rate != klOf) {
				klOf = rate;
				kl = poleOf(15000.f * std::min(rate, 1.2f), sr);
			}
			float* io[2] = {&l, &r};
			const size_t j = slot(w);
			for (int s = 0; s < 2; s++) {
				float y = *io[s] + fb * sons4::softLimit(s ? b : a, 9.f);
				y = lp[s][1].lp(lp[s][0].lp(y, kl), kl);
				y = hp[s].hp(y, kh);
				d[2u * j + static_cast<size_t>(s)] = std::fabs(y) < 1e-9f ? 0.f : rec * y;
			}
			at[j] = now;
			w++;
			now += rate;
		}
		start = false;
		const float g = 1.3f * k[7];
		l += g * a;
		r += g * b;
		if (mono)
			r = l = 0.5f * (l + r);
	}
};
}  // namespace ins28
