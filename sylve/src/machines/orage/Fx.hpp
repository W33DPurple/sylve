#pragma once
// ORAGE — the small DSP of its own: filters, delay lines, noise, oscillators,
// the pitch shifter of SHIMMER, the safety limiter,
// and the clock law of the grid. Pure C++17. Every buffer is sized by
// setSampleRate(), never while a sample is processed.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace orage {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 2.f * kPi;

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float sane(float x) { return std::isfinite(x) ? clampf(x, -40.f, 40.f) : 0.f; }
/// 0..1 -> f0 .. f1, exponentially.
inline float expMap(float x, float f0, float f1) { return f0 * std::pow(f1 / f0, clampf(x, 0.f, 1.f)); }
inline float smoothstep(float x) {
	x = clampf(x, 0.f, 1.f);
	return x * x * (3.f - 2.f * x);
}
/// Soft saturation that stays within +/- `limit` volts.
inline float soft(float x, float limit) { return limit * std::tanh(x / limit); }

// --- the grid ----------------------------------------------------------------------
constexpr int kPPQN = 24;
constexpr int kWholeTicks = 4 * kPPQN;  // (lot2012 mesure) a whole note: divisions, gate patterns (the bar line is core::meter)
constexpr int kStep = kPPQN / 4;  // a sixteenth
/// The law of the house's rolls (Push Wasp, Virus B): the sixteenths of every
/// instrument, the off-beat ones late by the swing (up to half a step); a
/// thirty-second is each sixteenth and the middle of the way to the next one;
/// the other rates (quarters, eighths, triplets, bars) are counted from the bar
/// and never move.
inline bool gridDue(int64_t tick, float swing, int rate) {
	if (rate != kStep && rate != kStep / 2)
		return tick % rate == 0;
	int64_t sixteenth = tick / kStep;
	int phase = static_cast<int>(tick % kStep);
	bool off = sixteenth % 2 == 1;
	int late = static_cast<int>(swing * (kStep / 2));
	int start = off ? late : 0;
	if (phase == start)
		return true;
	if (rate != kStep / 2)
		return false;
	int next = kStep + (off ? 0 : late);
	return phase == (start + next) / 2;
}

// --- filters -----------------------------------------------------------------------
/// The topology-preserving state-variable filter (Zavalishin), 12 dB/oct.
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float g = 0.1f, k = 1.4142f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
	float lp = 0.f, bp = 0.f, hp = 0.f;
	void reset() { ic1 = ic2 = lp = bp = hp = 0.f; }
	float setHz = -1.f, setQ = 0.f, setSr = 0.f;  // what g .. a3 were last made for
	void set(float hz, float q, float sr) {
		if (hz == setHz && q == setQ && sr == setSr)
			return;
		setHz = hz;
		setQ = q;
		setSr = sr;
		hz = clampf(hz, 5.f, 0.45f * sr);
		g = std::tan(kPi * hz / sr);
		k = 1.f / std::max(q, 0.05f);
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	void process(float x) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		lp = v2;
		bp = v1;
		hp = x - k * v1 - v2;
		if (!std::isfinite(ic1 + ic2))
			reset();
	}
};

struct OnePole {
	float z = 0.f, a = 1.f;
	float setHz = -1.f, setSr = 0.f;  // what `a` was last made for
	void set(float hz, float sr) {
		if (hz == setHz && sr == setSr)
			return;
		setHz = hz;
		setSr = sr;
		a = 1.f - std::exp(-kTwoPi * clampf(hz, 1.f, 0.49f * sr) / sr);
	}
	float lp(float x) { return z += a * (x - z); }
	float hp(float x) { return x - lp(x); }
	void reset() { z = 0.f; }
};

/// (lot 0812B basse) LOW KEEP: under ~120 Hz the dry passes, over it the
/// effect's mix. out = mixed + LP(dry) - LP(mixed): with nothing mixed in
/// (mixed == dry) the output is the dry to the bit; with the wet alone it is
/// the dry's low band plus the wet without its own (as a DJ mixer's FX keep
/// the kick and the bass). 12 dB/oct, Butterworth.
struct LowKeep {
	float hz = 120.f;
	Svf dry[2], mix[2];
	float srFor = -1.f;
	void reset() {
		for (int c = 0; c < 2; c++) {
			dry[c].reset();
			mix[c].reset();
		}
	}
	/// `l`, `r`: the effect's mix, the dry's low band put back in. `share`: 0..1, the effect
	/// coming in and going out (lot 9: its two filters did not agree yet when it stopped at
	/// once, a click of 0.4 V on every let-go of WAH, VOWEL, RADIO).
	void apply(float dryL, float dryR, float& l, float& r, float sr, float share) {
		if (sr != srFor) {
			srFor = sr;
			for (int c = 0; c < 2; c++) {
				dry[c].set(hz, 0.7071f, sr);
				mix[c].set(hz, 0.7071f, sr);
			}
		}
		dry[0].process(dryL);
		mix[0].process(l);
		dry[1].process(dryR);
		mix[1].process(r);
		l += (dry[0].lp - mix[0].lp) * share;
		r += (dry[1].lp - mix[1].lp) * share;
	}
};

/// A DC blocker, about 10 Hz.
struct DcBlock {
	float x1 = 0.f, y1 = 0.f, r = 0.9987f;
	void set(float sr) { r = 1.f - kTwoPi * 10.f / sr; }
	float process(float x) {
		float y = x - x1 + r * y1;
		x1 = x;
		y1 = y;
		return y;
	}
	void reset() { x1 = y1 = 0.f; }
};

/// An exponential glide towards a target, `seconds` to 63 %.
struct Glide {
	float v = 0.f, a = 1.f;
	void set(float seconds, float sr) { a = seconds <= 0.f ? 1.f : 1.f - std::exp(-1.f / (seconds * sr)); }
	float step(float target) { return v += a * (target - v); }
};

// --- noise and oscillators ------------------------------------------------------------
struct Noise {
	uint32_t s = 0x1234567u;
	explicit Noise(uint32_t seed = 0x1234567u) : s(seed ? seed : 1) {}
	float white() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return (s >> 8) * (2.f / 16777216.f) - 1.f;
	}
	float uni() { return 0.5f * (white() + 1.f); }
};

inline float polyBlep(float t, float dt) {
	if (t < dt) {
		t /= dt;
		return t + t - t * t - 1.f;
	}
	if (t > 1.f - dt) {
		t = (t - 1.f) / dt;
		return t * t + t + t + 1.f;
	}
	return 0.f;
}
/// A band-limited sawtooth (PolyBLEP), -1..1, no DC.
struct Saw {
	float phase = 0.f;
	float step(float hz, float sr) {
		float dt = clampf(hz / sr, 0.f, 0.45f);
		phase += dt;
		if (phase >= 1.f)
			phase -= 1.f;
		return 2.f * phase - 1.f - polyBlep(phase, dt);
	}
};

// --- delay lines ------------------------------------------------------------------------
struct Line {
	std::vector<float> buf;
	int mask = 0, w = 0;
	void alloc(int samples) {
		int n = 1;
		while (n < samples + 4)
			n <<= 1;
		buf.assign(static_cast<size_t>(n), 0.f);
		mask = n - 1;
		w = 0;
	}
	void clear() {
		std::fill(buf.begin(), buf.end(), 0.f);
	}
	void push(float x) {
		buf[static_cast<size_t>(w)] = x;
		w = (w + 1) & mask;
	}
	/// `d` samples ago (1 = the last one pushed), linear interpolation.
	float tap(float d) const {
		d = clampf(d, 1.f, static_cast<float>(mask - 2));
		int i = static_cast<int>(d);
		float f = d - i;
		float a = buf[static_cast<size_t>((w - i) & mask)];
		float b = buf[static_cast<size_t>((w - i - 1) & mask)];
		return a + (b - a) * f;
	}
	float at(int64_t absolute) const { return buf[static_cast<size_t>(absolute & mask)]; }
	/// (2026-11-05, son) `d` samples ago, 4-point Hermite: the highs stay while
	/// the time glides (the linear tap dulls them between two samples).
	float tapHermite(float d) const {
		d = clampf(d, 2.f, static_cast<float>(mask - 3));
		int i = static_cast<int>(d);
		float t = d - i;
		float y0 = buf[static_cast<size_t>((w - i + 1) & mask)];
		float y1 = buf[static_cast<size_t>((w - i) & mask)];
		float y2 = buf[static_cast<size_t>((w - i - 1) & mask)];
		float y3 = buf[static_cast<size_t>((w - i - 2) & mask)];
		float c1 = 0.5f * (y2 - y0);
		float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
		float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
		return ((c3 * t + c2) * t + c1) * t + y1;
	}
};

/// DELAY restarts on a pad press. Invalidate the history in constant time,
/// including a tap that straddles the first sample of the new throw.
struct EchoLine {
	Line line;
	int available = 0;
	void alloc(int samples) {
		line.alloc(samples);
		clear();
	}
	void clear() {
		available = 0;
		// When only the newest of four taps is valid, the other three
		// are the samples immediately before the start of this throw.
		if (!line.buf.empty())
			for (int k = 1; k <= 3; k++)
				line.buf[static_cast<size_t>((line.w - k) & line.mask)] = 0.f;
	}
	void push(float x) {
		line.push(x);
		if (available < line.mask)
			available++;
	}
	float tapHermite(float d) const {
		d = clampf(d, 2.f, static_cast<float>(line.mask - 3));
		return static_cast<int>(d) - 1 <= available ? line.tapHermite(d) : 0.f;
	}
};

/// (2026-11-05, son) The dry of an effect whose wet comes late (an oversampled
/// pedal, a delay line at rest), delayed by as much, so that a partial mix
/// does not comb. `on` = the effect runs: the delayed dry comes in over 3 ms,
/// and goes back to the plain dry over 3 ms after; `live` = the stage must
/// still run for that. At its start the line is filled with the sample now (no
/// old sound comes back).
struct DryAlign {
	std::vector<float> buf;
	int mask = 0, w = 0;
	float mix = 0.f, rate = 0.007f;
	bool live = false;
	void alloc(int samples, float sr) {
		int n = 1;
		while (n < samples + 2)
			n <<= 1;
		buf.assign(static_cast<size_t>(n), 0.f);
		mask = n - 1;
		w = 0;
		rate = 1.f / (0.003f * sr);
		mix = 0.f;
		live = false;
	}
	float process(float x, int delay, bool on) {
		if (!live) {
			if (!on)
				return x;
			std::fill(buf.begin(), buf.end(), x);
			live = true;
			mix = 0.f;
		}
		buf[static_cast<size_t>(w)] = x;
		float xd = buf[static_cast<size_t>((w - delay) & mask)];
		w = (w + 1) & mask;
		mix = on ? std::min(1.f, mix + rate) : std::max(0.f, mix - rate);
		if (!on && mix <= 0.f)
			live = false;
		return x + (xd - x) * mix;
	}
};

/// SHIMMER's pitch shifter: two taps of a delay line sweeping in opposite
/// phase, each faded in and out (a raised cosine), so that one is always away
/// from its jump.
struct Shifter {
	Line line;
	float phase = 0.f;
	float window = 2400.f;  // samples
	void alloc(float sr) {
		window = 0.05f * sr;
		line.alloc(static_cast<int>(window) + 8);
	}
	void reset() {
		line.clear();
		phase = 0.f;
	}
	float process(float x, float ratio) {
		line.push(x);
		phase += (1.f - ratio) / window;
		phase -= std::floor(phase);
		float p2 = phase + 0.5f;
		p2 -= std::floor(p2);
		float a = line.tap(1.f + phase * window), b = line.tap(1.f + p2 * window);
		float wa = 0.5f - 0.5f * std::cos(kTwoPi * phase), wb = 0.5f - 0.5f * std::cos(kTwoPi * p2);
		return a * wa + b * wb;
	}
};

// --- the isolator of the cuts ---------------------------------------------------------
// KILL LO / MID / HI use the isolator of Core's console (clairiere::Isolator,
// machines/clairiere/Strip.hpp, built on Svf above): its three bands add up to
// an all-pass, so a kill is a real kill. ORAGE's own (the input minus a band)
// left the deep bass of KILL LO at about -9 dB.

// --- the safety limiter -------------------------------------------------------------------
/// At the very end of ORAGE. No look-ahead (so no latency): the gain falls at
/// once to what keeps the louder side at the ceiling, and comes back over
/// 120 ms. Below the ceiling the gain is exactly 1: the signal is untouched.
struct Limiter {
	float gain = 1.f, release = 0.9999f;
	float reduction = 0.f;  // 1 - gain, kept apart so that it can reach 0 exactly
	void set(float sr) { release = std::exp(-1.f / (0.12f * sr)); }
	void reset() {
		gain = 1.f;
		reduction = 0.f;
	}
	void process(float& l, float& r, float ceiling) {
		if (!std::isfinite(l) || !std::isfinite(r)) {
			l = r = 0.f;
			return;
		}
		float peak = std::max(std::fabs(l), std::fabs(r));
		float need = peak > ceiling ? ceiling / peak : 1.f;
		reduction *= release;  // back towards 1
		if (reduction < 1e-5f)
			reduction = 0.f;
		gain = 1.f - reduction;
		if (need < gain) {
			gain = need;
			reduction = 1.f - need;
		}
		if (gain < 1.f) {
			l *= gain;
			r *= gain;
			// Rounding must not take it over.
			l = clampf(l, -ceiling, ceiling);
			r = clampf(r, -ceiling, ceiling);
		}
	}
};

/// The envelope of a pad: rises at the speed its velocity asked for, falls
/// over a short release, fast first (lot 23: let go on the 1, most effects stay whole until
/// a quarter is left: straight over 30 ms, the first 22 ms of the kick were still in the effect).
struct Env {
	float value = 0.f;
	float up = 1.f, down = 1.f;  // per sample
	bool gate = false;
	void setTimes(float attackSeconds, float releaseSeconds, float sr) {
		up = 1.f / std::max(1.f, attackSeconds * sr);
		down = 1.f / std::max(1.f, releaseSeconds * sr);
	}
	float step() {
		if (gate)
			value = std::min(1.f, value + up);
		else
			value = std::max(0.f, value - down * (0.25f + 3.f * value));
		return value;
	}
};

}  // namespace orage
