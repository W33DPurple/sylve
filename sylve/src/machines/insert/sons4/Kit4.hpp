#pragma once
// (2026-11-18, lot SONS4, agent effets) What the effects of the lot share:
// the biquads and the Linkwitz-Riley crossover (THE SAME INTERFACE as the
// multiband drive of SONS3, machines/insert/sons3/MultiDrive.hpp:
// Biquad::set(kind, hz, q, sr) / reset() / process(x), Lr4::set(kind, hz, sr);
// to be made one at the merge, with the console's clairiere/Strip.hpp), a
// three-band splitter that adds up flat, the ceiling every effect of the lot
// ends with, the lazy maker of the insert (as sons3::Lazy, core::InsertLazy)
// and the scale helpers that read Core's key.
// Free of <rack.hpp>; nothing allocates in process().
#include "../../../theory/Theory.hpp"
#include "../../../core/FastMathD.hpp"  // (lot 0812E) powF, expF: the library's floats, faster

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace sons4 {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 2.f * kPi;

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
/// 0..1 -> lo .. hi, exponentially.
inline float expMap(float v, float lo, float hi) { return lo * fastd::powF(hi / lo, clamp01(v)); }
/// A setting around its centre: -1..+1.
inline float bip(float v) { return 2.f * clamp01(v) - 1.f; }
inline float dbToGain(float db) { return fastd::powF(10.f, db / 20.f); }
inline float gainToDb(float g) { return 20.f * fastd::log10F(g > 1e-9f ? g : 1e-9f); }
/// A switch's position, as the state keeps it.
inline int pos(float v, int n) {
	int i = static_cast<int>(std::lround(v));
	return i < 0 ? 0 : (i >= n ? n - 1 : i);
}
/// One-pole coefficient for a time constant of `seconds`.
inline float lag(float seconds, float sr) { return 1.f - fastd::expF(-1.f / (std::max(seconds, 1e-5f) * sr)); }

/// What every effect of the lot gives stays under 12 V: untouched under 8 V
/// (the same knee as sons3Knee).
inline float knee12(float y) {
	float a = std::fabs(y);
	if (a <= 8.f)
		return y;
	float k = 8.f + 4.f * std::tanh((a - 8.f) * 0.25f);
	return y < 0.f ? -k : k;
}
/// A soft ceiling for what feeds back (volts).
inline float softLimit(float x, float ceiling) { return ceiling * std::tanh(x / ceiling); }

/// The most a delay's feedback may be for repeats `seconds` apart to fall
/// 80 dB within 30 s (and never over `top`): a short echo keeps its long
/// trail, a bar-long one dies away in the same half-minute.
inline float feedbackCap(float seconds, float top) {
	float c = std::pow(10.f, -4.f * std::max(seconds, 1e-3f) / 30.f);
	return c < top ? c : top;
}

/// Cheap white noise, -1..1.
struct Noise {
	uint32_t s = 0x2545F491u;
	explicit Noise(uint32_t seed = 0x2545F491u) : s(seed ? seed : 1u) {}
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(static_cast<int32_t>(s)) * (1.f / 2147483648.f);
	}
	float uniform() { return 0.5f * next() + 0.5f; }
};

/// A biquad of the RBJ cookbook (transposed direct form II): sons3::Biquad's
/// interface, plus the band pass, the bell and the shelves (setGain()).
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f, z1 = 0.f, z2 = 0.f;
	enum Kind { LP, HP, AP, BP, PEAK, LSHELF, HSHELF };
	void set(int kind, float hz, float q, float sr) { setGain(kind, hz, q, 0.f, sr); }
	void setGain(int kind, float hz, float q, float db, float sr) {
		float w = 2.f * kPi * std::min(std::max(hz, 5.f), 0.45f * sr) / sr;
		float c = std::cos(w), s = std::sin(w), al = s / (2.f * std::max(q, 0.05f));
		float A = std::pow(10.f, db / 40.f);
		float a0 = 1.f + al;
		switch (kind) {
			case LP: b0 = (1.f - c) * 0.5f; b1 = 1.f - c; b2 = b0; a1 = -2.f * c; a2 = 1.f - al; break;
			case HP: b0 = (1.f + c) * 0.5f; b1 = -(1.f + c); b2 = b0; a1 = -2.f * c; a2 = 1.f - al; break;
			case BP: b0 = al; b1 = 0.f; b2 = -al; a1 = -2.f * c; a2 = 1.f - al; break;
			case PEAK:
				b0 = 1.f + al * A;
				b1 = -2.f * c;
				b2 = 1.f - al * A;
				a0 = 1.f + al / A;
				a1 = -2.f * c;
				a2 = 1.f - al / A;
				break;
			case LSHELF: {
				float sq = 2.f * std::sqrt(A) * al;
				b0 = A * ((A + 1.f) - (A - 1.f) * c + sq);
				b1 = 2.f * A * ((A - 1.f) - (A + 1.f) * c);
				b2 = A * ((A + 1.f) - (A - 1.f) * c - sq);
				a0 = (A + 1.f) + (A - 1.f) * c + sq;
				a1 = -2.f * ((A - 1.f) + (A + 1.f) * c);
				a2 = (A + 1.f) + (A - 1.f) * c - sq;
				break;
			}
			case HSHELF: {
				float sq = 2.f * std::sqrt(A) * al;
				b0 = A * ((A + 1.f) + (A - 1.f) * c + sq);
				b1 = -2.f * A * ((A - 1.f) + (A + 1.f) * c);
				b2 = A * ((A + 1.f) + (A - 1.f) * c - sq);
				a0 = (A + 1.f) - (A - 1.f) * c + sq;
				a1 = 2.f * ((A - 1.f) - (A + 1.f) * c);
				a2 = (A + 1.f) - (A - 1.f) * c - sq;
				break;
			}
			default: b0 = 1.f - al; b1 = -2.f * c; b2 = 1.f + al; a1 = -2.f * c; a2 = 1.f - al; break;
		}
		b0 /= a0;
		b1 /= a0;
		b2 /= a0;
		a1 /= a0;
		a2 /= a0;
	}
	void reset() { z1 = z2 = 0.f; }
	float process(float x) {
		float y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
};
/// Linkwitz-Riley, 24 dB an octave: two Butterworths in a row (sons3::Lr4).
struct Lr4 {
	Biquad a, b;
	void set(int kind, float hz, float sr) {
		a.set(kind, hz, 0.70710678f, sr);
		b.set(kind, hz, 0.70710678f, sr);
	}
	void reset() {
		a.reset();
		b.reset();
	}
	float process(float x) { return b.process(a.process(x)); }
};

/// Three bands of one side that add up to an all-pass (flat): LO under `lo`,
/// MID, HI over `hi`; the low band through the high crossover's all-pass, as
/// the multiband drive of SONS3 does it.
struct Split3 {
	Lr4 lpLo, hpLo, lpHi, hpHi;
	Biquad apLo;
	float loFor = -1.f, hiFor = -1.f;
	void reset() {
		lpLo.reset();
		hpLo.reset();
		lpHi.reset();
		hpHi.reset();
		apLo.reset();
	}
	void set(float lo, float hi, float sr) {
		hi = std::max(hi, 2.f * lo);
		if (lo != loFor) {
			loFor = lo;
			lpLo.set(Biquad::LP, lo, sr);
			hpLo.set(Biquad::HP, lo, sr);
		}
		if (hi != hiFor) {
			hiFor = hi;
			lpHi.set(Biquad::LP, hi, sr);
			hpHi.set(Biquad::HP, hi, sr);
			apLo.set(Biquad::AP, hi, 0.70710678f, sr);
		}
	}
	void process(float x, float& l, float& m, float& h) {
		l = apLo.process(lpLo.process(x));
		float rest = hpLo.process(x);
		m = lpHi.process(rest);
		h = hpHi.process(rest);
	}
};
/// Two bands that add up to an all-pass: under and over `hz`.
struct Split2 {
	Lr4 lp, hp;
	float at = -1.f;
	void reset() {
		lp.reset();
		hp.reset();
	}
	void set(float hz, float sr) {
		if (hz == at)
			return;
		at = hz;
		lp.set(Biquad::LP, hz, sr);
		hp.set(Biquad::HP, hz, sr);
	}
	void process(float x, float& lo, float& hi) {
		lo = lp.process(x);
		hi = hp.process(x);
	}
};

/// Made on the UI thread when first wanted, handed to the audio thread, kept
/// until the insert goes (sons3::Lazy, core::InsertLazy).
template <class T>
struct Lazy {
	T* audio = nullptr;
	std::atomic<T*> ready{nullptr};
	std::atomic<bool> wanted{false};
	Lazy() = default;
	Lazy(const Lazy&) = delete;
	Lazy& operator=(const Lazy&) = delete;
	~Lazy() { delete ready.load(std::memory_order_acquire); }
	void service(bool want, float rate) {
		if (ready.load(std::memory_order_acquire) || (!want && !wanted.load(std::memory_order_relaxed)))
			return;
		T* t = new T;
		t->setSampleRate(rate);
		ready.store(t, std::memory_order_release);
	}
	bool take() {
		if (!audio)
			audio = ready.load(std::memory_order_acquire);
		if (!audio)
			wanted.store(true, std::memory_order_relaxed);
		return audio != nullptr;
	}
};

/// FREEZE and HOLD left on through a Stop, or saved on: the memory is empty, and held it stays empty.
/// They are believed once `need` samples of sound went in since it was emptied (the gaps of a rhythm count),
/// one of them loud: the faint end of what was stopped is not what to keep. Two seconds more of a soft sound do.
struct Fed {
	int n = 0, quiet = 1 << 30, since = 0;  // since: samples since the loudest one, `top`
	float top = 0.f;
	bool full = false;
	void reset() { *this = Fed(); }
	bool ok(float l, float r, int need, float sr) {
		if (full)
			return true;
		const float a = std::fabs(l) + std::fabs(r);
		since = a >= top ? 0 : std::min(since + 1, 1 << 30);
		top = std::max(top, a);
		quiet = a > 0.02f ? 0 : std::min(quiet + 1, 1 << 30);  // -60 dBFS
		n += static_cast<float>(quiet) < 0.25f * sr ? 1 : 0;
		return full = n > 0 && n >= need && (top > 0.4f || static_cast<float>(n - need) >= 2.f * sr);
	}
};

/// What the synced effects read of Push Core, each sample.
struct Ctx {
	double beats = 0.0;  // where the music is (housefx::TempoClock)
	float bpm = 120.f;
	int root = 0;        // Core's KEY (0 = C)
	int mood = 0;        // its MOOD (theory::mood)
	bool running = true; // (lot 6, effets) the transport; told to the inserts of x2612 only
};

/// The note of Core's scale nearest to `semis` (fractional semitones from
/// C4), as a fractional semitone.
inline float nearestInScale(float semis, int root, int mood) {
	const theory::Scale& s = theory::mood(mood);
	int base = static_cast<int>(std::floor(semis));
	float best = semis, dist = 1e9f;
	for (int d = -2; d <= 3; d++) {
		int p = base + d;
		if (!theory::inScale(s, root, p))
			continue;
		float e = std::fabs(static_cast<float>(p) - semis);
		if (e < dist) {
			dist = e;
			best = static_cast<float>(p);
		}
	}
	return best;
}
/// Semitones from the scale note nearest `semis` to the one `steps` degrees
/// above (below when negative): a harmony that stays in Core's key.
inline int scaleInterval(float semis, int steps, int root, int mood) {
	const theory::Scale& s = theory::mood(mood);
	int p = static_cast<int>(std::lround(nearestInScale(semis, root, mood)));
	int deg = theory::pitchToDegree(s, root, p);
	return theory::degreePitch(s, root, deg + steps) - p;
}

/// Hz <-> semitones from C4 (261.63 Hz).
inline float hzToSemis(float hz) { return 12.f * std::log2(std::max(hz, 1.f) / 261.6256f); }

}  // namespace sons4
