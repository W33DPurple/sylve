#pragma once
// (2026-11-05, son) ANALOG: what makes the machines breathe, shared by all of
// them. Pure C++17, no Rack header.
//
// - One switch, Push Core's menu "Analog character" (saved with Core, on by
//   default): the drift and the tolerances of the oscillators, the variation
//   of each hit of FORET, the anti-aliasing of the saturations (2x), the
//   better oversampling of RACINE's and FORET's filters, the band-limited
//   playback of FORET's samples and BRUME's loop when they go up. Off: every
//   machine sounds as it did before this batch, to the sample (the tests that
//   compare with a recorded sound turn it off).
// - Drift: the slow wander of one oscillator (an Ornstein-Uhlenbeck process,
//   white numbers through a one-pole of a few seconds, as TAURUS does), a
//   fixed tolerance of its own (the trimmer nobody set exactly) and a tiny
//   offset drawn at each note. Octaves, to add to the pitch.
// - The saturations (FORET's drive, tape and master clip, RACINE's drive, the
//   Virus's SOFT curve) at twice the rate around the curve, through the
//   shared half-band (core/Halfband.hpp), with a slight asymmetry (even
//   harmonics, as a transistor stage) whose DC is taken out of what the
//   curve adds: Clip2x here, virusb::Saturation's SOFT (its `analog`).
#include <atomic>
#include <cmath>
#include <cstdint>

#include "Halfband.hpp"

namespace core {

/// The switch of Push Core's menu. Read on the audio threads (relaxed).
inline std::atomic<bool>& analogSwitch() {
	static std::atomic<bool> on{true};
	return on;
}
inline bool analogOn() { return analogSwitch().load(std::memory_order_relaxed); }
/// The switch set for a scope, then put back (tests, offline renders).
struct AnalogScope {
	bool was;
	explicit AnalogScope(bool on) : was(analogOn()) { analogSwitch().store(on, std::memory_order_relaxed); }
	~AnalogScope() { analogSwitch().store(was, std::memory_order_relaxed); }
};

/// A small generator of its own (xorshift), so that nothing shares a state
/// across threads. uniform(): -1..1.
struct AnalogRng {
	uint32_t s = 0x9E3779B9u;
	void seed(uint32_t v) {
		// splitmix32 so that neighbouring seeds give unrelated streams
		v += 0x9E3779B9u;
		v = (v ^ (v >> 16)) * 0x85EBCA6Bu;
		v = (v ^ (v >> 13)) * 0xC2B2AE35u;
		v ^= v >> 16;
		s = v ? v : 1u;
	}
	float uniform() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(s >> 8) * (2.f / 16777216.f) - 1.f;
	}
};

/// A new seed for each instance (the spread of the components between two
/// copies of the same machine). Deterministic for a given order of creation.
inline uint32_t analogSeed(uint32_t salt) {
	static std::atomic<uint32_t> count{0};
	return salt * 0x2C1B3C6Du + 0x297A2D39u * (count.fetch_add(1, std::memory_order_relaxed) + 1u);
}

/// The figures of an oscillator (est., kept small: an instrument in good
/// order, tuned an hour ago).
constexpr float kDriftCents = 1.2f;      // rms of the slow wander (the ARP 2600 of the code: 1.2)
constexpr float kDriftTau = 3.f;         // seconds: how slowly it wanders
constexpr float kToleranceCents = 1.f;   // the fixed error of each oscillator, +/-
constexpr float kNoteCents = 0.3f;       // drawn at each note, +/-
/// The asymmetry of the saturations (the bias of tanh(u + b)): a hint of
/// second harmonic, about -30 dB under the fundamental at the knee.
constexpr float kAsym = 0.06f;

struct Drift {
	AnalogRng rng;
	float wander = 0.f, coef = 0.f, gain = 0.f;
	float tolerance = 0.f, note = 0.f;
	float rmsOct = kDriftCents / 1200.f, tau = kDriftTau, noteOct = kNoteCents / 1200.f;

	/// `seed`: analogSeed() of the instance plus the oscillator; the amounts in cents.
	void setup(uint32_t seed, float sampleRate, float rmsCents = kDriftCents, float toleranceCents = kToleranceCents,
	           float noteCents = kNoteCents, float seconds = kDriftTau) {
		rng.seed(seed);
		rmsOct = rmsCents / 1200.f;
		noteOct = noteCents / 1200.f;
		tau = seconds;
		tolerance = rng.uniform() * toleranceCents / 1200.f;
		wander = rng.uniform() * rmsOct;  // already somewhere: the machine is warm
		note = 0.f;
		setSampleRate(sampleRate);
	}
	void setSampleRate(float sampleRate) {
		float dt = 1.f / (sampleRate > 1000.f ? sampleRate : 48000.f);
		// White numbers in +/-1 (variance 1/3) through a one-pole of time
		// constant tau keep dt / (2 tau) of their variance (as TAURUS).
		coef = 1.f - std::exp(-dt / tau);
		gain = rmsOct / std::sqrt(dt / (6.f * tau));
	}
	/// A note starts: its own tiny offset.
	void onNote() { note = rng.uniform() * noteOct; }
	/// One sample: octaves to add to the pitch.
	float step() {
		wander += coef * (rng.uniform() * gain - wander);
		return tolerance + wander + note;
	}
	/// Where it is, without moving (for a voice that only reads it once a block).
	float now() const { return tolerance + wander + note; }
};

/// The oscillators of one machine (or of one voice): N drifts of their own,
/// one instance seed. step() fills `out` with octaves, zeros with the switch
/// off (the engine then plays as before, to the sample).
template <int N>
struct DriftBank {
	Drift d[N];
	explicit DriftBank(uint32_t salt, float rmsCents = kDriftCents, float toleranceCents = kToleranceCents) {
		uint32_t seed = analogSeed(salt);
		for (int i = 0; i < N; i++)
			d[i].setup(seed + 0x61C88647u * static_cast<uint32_t>(i + 1), 48000.f, rmsCents, toleranceCents);
	}
	void setSampleRate(float sr) {
		for (Drift& x : d)
			x.setSampleRate(sr);
	}
	void onNote() {
		for (Drift& x : d)
			x.onNote();
	}
	/// True when the switch is on (out holds the drifts), false (out zeroed).
	bool step(float* out) {
		bool on = analogOn();
		for (int i = 0; i < N; i++)
			out[i] = on ? d[i].step() : 0.f;
		return on;
	}
};

/// A soft clip (tanh) at twice the rate: the shared half-band up, the curve,
/// back down (what the curve makes above the band no longer folds back),
/// then held under its ceiling (the half-band rings a little over a step).
/// Measured on a 5 kHz sine driven twice past the knee: what folds back
/// falls from -28 dB to -65 dB under the harmonics (a first-order ADAA at
/// the plain rate only reaches -33 dB and takes 5 dB off 15 kHz).
struct Clip2x {
	halfband::Up2<> up;
	halfband::Down2<> down;
	void reset() {
		up.reset();
		down.reset();
	}
	/// tanh by its Pade approximant (FORET's lib::fastTanh), flat beyond 4.97.
	static float tanhFast(float x) {
		if (x > 4.97f)
			return 1.f;
		if (x < -4.97f)
			return -1.f;
		float x2 = x * x;
		return x * (135135.f + x2 * (17325.f + x2 * (378.f + x2))) / (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f)));
	}
	/// tanh(x), in and out at the plain rate, never beyond +/-1.
	float process(float x) {
		if (!std::isfinite(x)) {
			reset();
			return 0.f;
		}
		float a, b;
		up.process(x, a, b);
		float y = down.process(tanhFast(a), tanhFast(b));
		return y > 1.f ? 1.f : (y < -1.f ? -1.f : y);
	}
};

}  // namespace core
