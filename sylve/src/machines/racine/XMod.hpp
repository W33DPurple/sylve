#pragma once
// (lot2012 basses) X-MOD: a modulation between the body's oscillator and a
// second oscillator of RACINE's (and SPORE's), locked to the note. Pure C++17,
// nothing allocated, used by Bodies.hpp of both machines.
//
// The body (its family, whatever engine it borrows) is oscillator 1, the
// master: what it plays is the carrier. Oscillator 2 runs at RATIO x the note:
//   AM     the body's level moved by a sine at RATIO (the carrier stays, two
//          side bands at f +- RATIO x note); level kept (RMS)
//   RING   the body multiplied by that sine (balanced: at 100 % the carrier
//          is gone, the side bands only); RMS kept
//   SYNC   oscillator 2 is a sawtooth at RATIO x the note (1 .. 8, the sweep
//          a sync bass is played with), its ramp started again at every period
//          of the note (hard sync): the harmonics of the note, their peak
//          moved by RATIO. AMOUNT crossfades the body into it (its level
//          follows the body's). Band-limited by polyBLEP on both of its edges
//          (the ramp's own fall and the reset), as BASIC's oscillators, made
//          at four times the rate and brought down by the house's half-bands
//          (Hb4 then Hb8): at twice only, a 55 Hz note at x8 folded at -69 dB.
// AM and RING take RATIO on nine harmonic places (1/4 .. 7: in the scale);
// SYNC takes it continuous. No FM here: the page FM has a sine at a ratio of
// the note already (core/AudioFm.hpp).
// OFF (and AMOUNT 0 after its fade): the body as before, to the bit, nothing run.
// A mode changed while it plays fades out over 4 ms, switches, fades in.
#include "../../core/Halfband.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>

namespace racine {
namespace xmod {

enum Mode { XM_OFF, XM_AM, XM_RING, XM_SYNC, XM_COUNT };
constexpr const char* kModeNames[XM_COUNT] = {"OFF", "AM", "RING", "SYNC"};
constexpr int kRatios = 9;
constexpr float kRatioOf[kRatios] = {0.25f, 0.5f, 1.f, 1.5f, 2.f, 3.f, 4.f, 5.f, 7.f};
constexpr const char* kRatioNames[kRatios] = {"x1/4", "x1/2", "x1", "x3/2", "x2", "x3", "x4", "x5", "x7"};

inline int clampMode(float v) {
	const int m = static_cast<int>(std::lround(v));
	return m < 0 ? 0 : m >= XM_COUNT ? XM_COUNT - 1 : m;
}
/// AM / RING: the place of RATIO (0..1) among the nine.
inline int ratioIndex(float r) {
	const int i = static_cast<int>(std::lround((r < 0.f ? 0.f : r > 1.f ? 1.f : r) * (kRatios - 1)));
	return i < 0 ? 0 : i >= kRatios ? kRatios - 1 : i;
}
/// SYNC: oscillator 2 over the note, 1 .. 8 (three octaves).
inline float syncRatio(float r) { return std::exp2(3.f * (r < 0.f ? 0.f : r > 1.f ? 1.f : r)); }
/// The ratio mode `mode` plays at RATIO `r`.
inline float ratioOf(int mode, float r) { return mode == XM_SYNC ? syncRatio(r) : kRatioOf[ratioIndex(r)]; }
/// "x3/2" (AM, RING), "x2.37" (SYNC).
inline void ratioText(int mode, float r, char* out, size_t size) {
	if (mode == XM_SYNC)
		std::snprintf(out, size, "x%.2f", static_cast<double>(syncRatio(r)));
	else
		std::snprintf(out, size, "%s", kRatioNames[ratioIndex(r)]);
}

struct XMod {
	int mode = XM_OFF;    // the mode that plays (the one asked, after the fade)
	float aNow = 0.f;     // AMOUNT as it plays
	double pm = 0.0;      // the note's phase (the master)
	double pc = 0.0;      // oscillator 2's
	float held = 0.f;     // SYNC: the sample before, its polyBLEP still to come
	float ms = 16.f / 3.f;  // SYNC: the body's mean square (a sawtooth of 4 V to start)
	bool ran = false;
	halfband::Down2<halfband::Hb4> down4;  // SYNC: from four times the rate to twice
	halfband::Down2<halfband::Hb8> down;   // then from twice to the rate
	bool idle() const { return !ran; }
	void reset() { *this = XMod(); }
	/// Started again at a new note when the sound resets its phase.
	void restart() {
		pm = 0.0;
		pc = 0.0;
	}
	/// Polyblep residuals of a step `h` met `u` samples before this one (0 <= u < 1):
	/// what the sample before and this one get.
	static void blep(float h, float u, float& before, float& now) {
		before += h * 0.5f * u * u;
		now -= h * 0.5f * (1.f - u) * (1.f - u);
	}
	/// SYNC at four times the rate: one sample of oscillator 2 (`incM`, `incS` the
	/// increments of the note and of oscillator 2 at that rate), a sample late (its
	/// polyBLEP spreads over the sample before and this one).
	float syncStep(double incM, double incS) {
		float before = 0.f, now = 0.f;
		pm += incM;
		if (pm >= 1.0) {
			pm -= 1.0;
			const float u = incM > 0.0 ? static_cast<float>(pm / incM) : 0.f;  // samples since the reset
			double atReset = pc + incS * (1.0 - static_cast<double>(u));
			if (atReset >= 1.0) {  // its own fall came first
				atReset -= 1.0;
				const float uw = static_cast<float>(atReset / incS) + u;
				blep(-2.f, uw < 0.999999f ? uw : 0.999999f, before, now);
			}
			blep(-2.f * static_cast<float>(atReset), u, before, now);
			pc = static_cast<double>(u) * incS;
		}
		else {
			pc += incS;
			if (pc >= 1.0) {
				pc -= 1.0;
				blep(-2.f, static_cast<float>(pc / incS), before, now);
			}
		}
		const float out = held + before;
		held = 2.f * static_cast<float>(pc) - 1.f + now;
		return out;
	}
	/// The body's sample `y` through X-MOD: `want` the mode asked, `amount` 0..1,
	/// `ratio` 0..1, `hz` the note, `dt` 1 / the rate.
	float process(float y, float hz, int want, float amount, float ratio, float dt) {
		if (want == XM_OFF && mode == XM_OFF && aNow == 0.f) {
			if (ran)
				reset();
			return y;
		}
		ran = true;
		amount = amount < 0.f ? 0.f : amount > 1.f ? 1.f : amount;
		if (want != mode && aNow <= 1e-4f) {  // faded out: the new mode, from its start
			mode = want;
			aNow = 0.f;
			held = 0.f;
			down4.reset();
			down.reset();
			pc = pm * static_cast<double>(ratioOf(mode, ratio));
			pc -= std::floor(pc);
		}
		const float target = want == mode ? amount : 0.f;
		const float k = dt / 0.004f;
		aNow += (target - aNow) * (k < 1.f ? k : 1.f);
		if (std::fabs(target - aNow) < 1e-5f)
			aNow = target;
		if (mode == XM_OFF)
			return y;
		hz = hz < 0.f ? 0.f : hz > 15000.f ? 15000.f : hz;
		const float a = aNow;
		const double incM = static_cast<double>(hz * dt);
		const float r = ratioOf(mode, ratio);
		if (mode != XM_SYNC) {
			pm += incM;
			pm -= std::floor(pm);
			pc += incM * static_cast<double>(r);
			pc -= std::floor(pc);
			const float m = std::sin(6.2831853f * static_cast<float>(pc));
			if (mode == XM_AM) {
				// y (1 - a/2 + a/2 m), its RMS brought back: (1 - a/2)^2 + a^2 / 8
				const float c = 1.f - 0.5f * a;
				return y * (c + 0.5f * a * m) / std::sqrt(c * c + 0.125f * a * a);
			}
			// RING: (1 - a) y + a sqrt(2) m y; RMS kept at both ends
			return y * ((1.f - a) + 1.4142136f * a * m);
		}
		// SYNC: oscillator 2 a sawtooth at r x the note, started again at each period,
		// made at four times the rate (polyBLEP on its edges) and brought down by the
		// house's half-bands (core/Halfband.hpp): the aliasing under -70 dB at the bass's notes.
		double incS = incM * static_cast<double>(r);
		if (incS > 0.9)
			incS = 0.9;
		const double qM = 0.25 * incM, qS = 0.25 * incS;
		const float s1 = syncStep(qM, qS), s2 = syncStep(qM, qS);
		const float d1 = down4.process(s1, s2);
		const float s3 = syncStep(qM, qS), s4 = syncStep(qM, qS);
		const float out = down.process(d1, down4.process(s3, s4));
		ms += (y * y - ms) * (dt / 0.05f);
		const float g = std::sqrt(ms > 0.f ? ms : 0.f) * 1.7320508f;  // a sawtooth's RMS is 1 / sqrt(3)
		return (1.f - a) * y + a * g * out;
	}
};

/// GEN: X-MOD drawn now and then, with restraint, in the psy / techno (dose class 2,
/// racine::genfmx) and mental (3) styles only: never in the chill and club ones (dub,
/// hip-hop, house...: their fundamental stays full). Amounts low enough that the
/// note's fundamental loses at most 3 dB. `h` a hash of its own (the dice of before
/// stay); `mode`, `amt`, `ratio` at their defaults (the caller reset them).
inline bool genDraw(int doseClass, bool family, uint32_t h, float& mode, float& amt, float& ratio) {
	if (!family || doseClass < 2)
		return false;
	auto next = [&h]() {
		h ^= h << 13;
		h ^= h >> 17;
		h ^= h << 5;
		return static_cast<float>(h >> 8) / 16777216.f;
	};
	if (!h)
		h = 0x584D4F44u;
	if (next() >= (doseClass >= 3 ? 0.14f : 0.08f))
		return false;
	const float w = next(), a = next(), r = next();
	if (w < 0.4f) {  // AM: x1/2, x1 or x2
		static const int kPick[3] = {1, 2, 4};
		mode = XM_AM;
		amt = 0.2f + 0.3f * a;
		ratio = static_cast<float>(kPick[static_cast<int>(r * 2.999f)]) / (kRatios - 1);
	}
	else if (w < 0.65f) {  // RING, light: x1, x2 or x3
		static const int kPick[3] = {2, 4, 5};
		mode = XM_RING;
		amt = 0.1f + 0.15f * a;
		ratio = static_cast<float>(kPick[static_cast<int>(r * 2.999f)]) / (kRatios - 1);
	}
	else {  // SYNC, under the body: x1.5 .. x4.3
		mode = XM_SYNC;
		amt = 0.15f + 0.1f * a;
		ratio = 0.2f + 0.5f * r;
	}
	return true;
}
/// GEN's ceiling of AMOUNT in mode `mode` (MUTATE stays under it).
inline float genMax(int mode) { return mode == XM_AM ? 0.5f : mode == XM_RING ? 0.25f : 0.25f; }
/// MUTATE: AMOUNT nudged at most `amount` x 5 % where X-MOD is on, kept under GEN's
/// ceiling; never switched on or off.
inline void mutate(uint32_t h, float amount, float mode, float& amt) {
	const int m = clampMode(mode);
	if (m == XM_OFF)
		return;
	h = h ? h : 0x584D4F44u;
	h ^= h << 13;
	h ^= h >> 17;
	h ^= h << 5;
	const float r = 2.f * static_cast<float>(h >> 8) / 16777216.f - 1.f;
	const float x = amt + r * 0.05f * (amount < 0.f ? 0.f : amount > 1.f ? 1.f : amount);
	const float hi = amt > genMax(m) ? amt : genMax(m);  // a hand's higher amount is not pulled down
	amt = x < 0.02f ? 0.02f : x > hi ? hi : x;
}

}  // namespace xmod
}  // namespace racine
