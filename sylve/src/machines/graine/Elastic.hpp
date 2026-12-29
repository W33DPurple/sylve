#pragma once
// GRAINE, VOICE ELASTIC: the pitch, the time and the formants of the file, each
// on its own, as the elastic audio of the Roland V-Synth (2003). Pure C++17, no
// Rack header (tests/moteurs/elastic.cpp; ref/moteurs/vsynth/SOURCES.md).
//
// Documented: time, pitch and formant moved apart from one another in real time,
// the time held or run backwards; a way of coding for a solo line (its periods)
// and others for ensembles.
// Here (est.): pitch-synchronous grains (TD-PSOLA; E. Moulines and F.
// Charpentier, 1990), written from the principle. A grain a period of the note
// played; it takes two periods of the file (E.SIZE: one to eight) round a mark
// that follows the head by whole periods. How often they come = the pitch, how
// fast each is read = the formants, where the mark goes = the time. A place
// without a pitch: grains of 5 ms, their place and their clock shaken.
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "PitchMap.hpp"

namespace elastic {

constexpr int kGrains = 20;
constexpr double kOver = 14.0;       // grains that overlap at most: a longer one is cut to it
constexpr double kBreath = 0.005;    // s: the "period" of what has none (est.)

/// E.SIZE 0..1 -> periods of the file in a grain, 1 .. 8 (2 at a third).
inline double periodsOf(float v) { return std::pow(8.0, static_cast<double>(std::max(0.f, std::min(1.f, v)))); }
/// E.TIME -1..1 -> times the file's speed: 0 = held, +-0.5 = its own, +-1 = four times.
inline double timeOf(float v) {
	const double a = std::fabs(v);
	return a < 0.02 ? 0.0 : (v < 0.f ? -4.0 : 4.0) * a * a;
}

struct Reader {
	struct Grain {
		double pos = 0.0, step = 1.0;
		float age = 0.f, len = 0.f, gain = 1.f;  // len 0 = free
	};
	Grain g[kGrains];
	double clock = 0.0, mark = -1.0;
	uint32_t rng = 0x2F6E2B1u;
	void reset(uint32_t seed) {
		for (Grain& x : g)
			x.len = 0.f;
		clock = 0.0;
		mark = -1.0;
		rng = seed | 1u;
	}
	float unit() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(rng >> 8) / 16777216.f;
	}
	bool sounding() const {
		for (const Grain& x : g)
			if (x.len > 0.f)
				return true;
		return false;
	}
	/// The period at `at` (frames), 0 = none there.
	static double periodAt(const pitchmap::Map& m, double at, int frames) {
		const int n = static_cast<int>(m.p.size());
		if (m.period <= 0.0 || n < 1 || frames < 1)
			return 0.0;
		const int i = std::max(0, std::min(n - 1, static_cast<int>(at / frames * n)));
		for (int k : {i, i - 1, i + 1})
			if (k >= 0 && k < n && m.p[static_cast<size_t>(k)].period > 0.0)
				return m.p[static_cast<size_t>(k)].period;
		return 0.0;
	}
	/// One sample (int16 units). `head` = the place asked (frames), inside [from, to);
	/// `rate` = the pitch (frames a sample), `form` = the formants (frames a sample);
	/// `flat` 0..1: every place at the file's note. `more` false: no new grain.
	template <class Buf>
	void sample(const Buf& b, const pitchmap::Map& map, double from, double to, double head, double rate, double form, double periods, float flat, bool more,
	            float& l, float& r) {
		l = r = 0.f;
		clock -= 1.0;
		if (more && clock <= 0.0)
			start(b, map, head, std::max(1e-4, rate), std::max(1e-4, form), periods, flat);
		for (Grain& x : g) {
			if (x.len <= 0.f)
				continue;
			const float t = x.age / x.len, h = 4.f * t * (1.f - t);  // a parabola squared: Hann's shape within 2 %
			const float w = h * h * x.gain;
			if (x.pos >= from && x.pos < to) {
				float a, c;
				readAt(b, x.pos, x.step, a, c, 0);
				l += a * w;
				r += c * w;
			}
			x.pos += x.step;
			if ((x.age += 1.f) >= x.len)
				x.len = 0.f;
		}
	}

private:
	/// (lot 20) GRAINE's file is read for the speed of its reader; EPINE's as it was.
	template <class B>
	static auto readAt(const B& b, double pos, double step, float& l, float& r, int) -> decltype(b.read(pos, step, l, r), void()) { b.read(pos, step, l, r); }
	template <class B>
	static void readAt(const B& b, double pos, double, float& l, float& r, long) { b.read(pos, l, r); }

	template <class Buf>
	void start(const Buf& b, const pitchmap::Map& map, double head, double rate, double form, double periods, float flat) {
		const double own = periodAt(map, head, b.frames);
		const bool voiced = own > 0.0;
		const double per = voiced ? own : kBreath * b.rate;
		const bool first = mark < 0.0;
		if (first)
			mark = head;
		else if (voiced) {  // by whole periods: the grains fall in step
			const double was = mark, k = std::round((head - mark) / per);
			mark += k * per;
			if (k != 0.0 && per > 24.0)
				mark = settle(b, was, mark, per);
		}
		else
			mark = head + (unit() - 0.5) * per;
		double every = voiced ? (per + (map.period - per) * flat) / rate : per * (0.75 + 0.5 * unit()) / form;
		every = std::max(4.0, every);
		double len = std::max(16.0, periods * per / form);
		len = std::min(len, kOver * every);
		clock += every;
		if (clock <= 0.0)
			clock = every;
		Grain* x = nullptr;
		for (Grain& y : g)
			if (y.len <= 0.f) {
				x = &y;
				break;
			}
		if (!x)
			return;
		x->len = static_cast<float>(len);
		x->step = form;
		// The first starts at its middle: the attack is the file's.
		x->age = first ? static_cast<float>(std::floor(0.5 * len)) : 0.f;
		x->pos = mark + (x->age - 0.5 * len) * form;
		// The windows add to 8/15 x len / every when in step; the power goes as every / len (est.: between the two).
		const double over = len / every;
		x->gain = static_cast<float>(1.875 / (over > 1.0 ? std::pow(over, periods > 2.5 && !voiced ? 0.5 : 0.75) : 1.0));
	}
	/// The mark moved a little to where the wave is most like it was at the last one.
	template <class Buf>
	static double settle(const Buf& b, double was, double now, double per) {
		double best = now, least = 1e300;
		for (int c = -4; c <= 4; c++) {
			const double at = now + c * per / 48.0;
			double e = 0.0;
			for (int i = -10; i < 10; i++) {
				const double d = i * per / 20.0, q = b.mono(was + d) - b.mono(at + d);
				e += q * q;
			}
			e *= 1.0 + 0.01 * std::abs(c);
			if (e < least) {
				least = e;
				best = at;
			}
		}
		return best;
	}
};

}  // namespace elastic
