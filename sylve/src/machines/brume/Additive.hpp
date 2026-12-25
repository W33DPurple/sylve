#pragma once
// BRUME — ADDITIVE (2026-11-18, lot SONS4, textures): the fifteenth engine, a
// sum of up to 48 sine partials per note under a spectral envelope that moves.
// Pure C++17, nothing allocated, no Rack header. (ROSEE's 11th source can take
// the same Partials bank later: the bank below has no BRUME type in it.)
//
// The spectrum of a note: partial k (1..PARTIALS) at k x the note, its
// frequency stretched by STRETCH (k^(1 + 0.25 STRETCH): a string's stiffness
// at a little, a bell's inharmonic partials at the top), its level
//   SLOPE    k^-(0.3 .. 3): bright .. dark (TIMBRE moves it)
//   EVEN     the even partials against the odd (0: odd alone, a clarinet;
//            0.5 both, a saw; 1: even alone, an octave hollow)
//   FORMANT  a resonance over the partials at 200 Hz .. 5 kHz, WIDTH its width
//            (POSITION moves it): a vowel, a body
//   MORPH    toward a second spectrum: every third partial, the others gone
//            (an organ's drawbars): MORPH between the two
//   SHIMMER  each partial's level wanders on its own (DRIFT the speed): the
//            spectrum lives, as the "partials" of the additive synths
// (lot 2412, moteurs) The mixer of the Verbos Harmonic Oscillator (WIDTH and
// CENTER sweep its eight harmonics "like a bandpass filter", its postcard;
// ref/moteurs/verbos/SOURCES.md), five settings more, silent at nought: a patch
// without them keeps its every bit.
//   SCAN     how much the band shows (0: the spectrum above, alone)
//   CENTER   the harmonic it stands on, 1 .. 8;  SPAN how many round it
//   TRAVEL   the band goes to and fro between 1 and 8 by itself (est.: the module
//            waits for an outside voltage), 40 s down to 1 s a way
//   FM       a sine an octave over the note bends the whole oscillator, so partial
//            k k times as much (linear FM; est.: the module takes an outside signal)
// Its tilt is SLOPE; its eight sliders are not here (a setting each).
// Each note's partials are summed level-normalised (the same RMS whatever the
// spectrum), the even / odd partials panned a little apart by the spread.
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace brume {
namespace additive {

constexpr int kPartials = 48;
constexpr int kVoices = 8;
constexpr int kBudget = 4 * kPartials;  // (fix2) partials per layer before the notes share them
constexpr int kMinPartials = 16;
constexpr float kTwoPi = 6.2831853f;
enum AdditiveN { AD_PARTIALS, AD_SLOPE, AD_EVEN, AD_STRETCH, AD_FORMANT, AD_WIDTH, AD_MORPH, AD_SHIMMER, AD_DRIFT,
                 AD_SCAN, AD_CENTER, AD_SPAN, AD_TRAVEL, AD_FM, AD_COUNT };

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
/// sin(2 pi ph), ph in 0..1, within 0.1 %.
inline float fastSin01(float ph) {
	float x = ph < 0.5f ? 2.f * ph : 2.f * ph - 2.f;
	float y = 4.f * x * (1.f - std::fabs(x));
	return 0.225f * (y * std::fabs(y) - y) + y;
}

struct Voice {
	float ph[kPartials] = {};
	float inc[kPartials] = {};
	float amp[kPartials] = {}, ampTo[kPartials] = {};
	float wander[kPartials] = {}, wanderTo[kPartials] = {};
	int count = 0;
	bool active = false;
	float mod = 0.f, modInc = 0.f, bend = 0.f, bendTo = 0.f;  // (lot 2412, moteurs) FM
};

struct Layer {
	Voice v[kVoices];
	uint32_t rng = 0x5EED1234u;
	int block = 0;
	float sr = 48000.f, travel = 0.f;  // (lot 2412, moteurs) TRAVEL's place, 0..1 there and back
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		for (Voice& x : v)
			x = Voice();
		block = 0;
		travel = 0.f;
	}
	float uni() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (rng >> 8) * (1.f / 16777216.f);
	}
	/// The spectrum of voice `x` at `hz` (every 32 samples).
	/// (2026-11-18, fix2) `cap`: the most partials a note may have (the layer's budget).
	void spectrum(Voice& x, float hz, const float* n, float timbre, float position, int cap = kPartials) {
		int count = static_cast<int>(std::lround(n[AD_PARTIALS]));
		count = count < 1 ? 1 : (count > kPartials ? kPartials : count);
		if (count > cap)
			count = cap;
		float slope = 0.3f + 2.7f * clamp01(n[AD_SLOPE] - (timbre - 0.5f) * 0.8f);
		float even = clamp01(n[AD_EVEN]);
		float stretch = 0.25f * clamp01(n[AD_STRETCH]);
		float fHz = 200.f * std::exp2(4.64f * clamp01(n[AD_FORMANT] + (position - 0.5f) * 0.6f));
		float width = 0.15f + 2.5f * clamp01(n[AD_WIDTH]);  // octaves
		float morph = clamp01(n[AD_MORPH]);
		float shim = clamp01(n[AD_SHIMMER]);
		float drift = 0.02f + 0.6f * clamp01(n[AD_DRIFT]);
		// (lot 2412, moteurs) The band of harmonics, and the bend.
		const float scan = clamp01(n[AD_SCAN]);
		float centre = std::fmin(std::fmax(n[AD_CENTER], 1.f), 8.f);
		if (n[AD_TRAVEL] > 0.f) {
			centre += 7.f * (travel < 0.5f ? 2.f * travel : 2.f - 2.f * travel);
			centre = centre > 8.f ? 16.f - centre : centre;
		}
		const float span = 1.f / (0.35f + 3.65f * clamp01(n[AD_SPAN]));
		x.bendTo = 0.35f * clamp01(n[AD_FM]) * clamp01(n[AD_FM]);
		x.modInc = std::fmin(2.f * hz / sr, 0.45f);
		float sum = 0.f;
		int used = 0;
		for (int k = 0; k < kPartials; k++) {
			float kk = static_cast<float>(k + 1);
			float f = hz * std::pow(kk, 1.f + stretch);
			if (k >= count || f > 0.45f * sr) {
				x.ampTo[k] = 0.f;
				x.inc[k] = f > 0.45f * sr ? 0.f : f / sr;  // (fix2) one leaving the budget glides out at its pitch
				continue;
			}
			used = k + 1;
			x.inc[k] = f / sr;
			float a = std::pow(kk, -slope);
			if (k > 0)
				a *= (k & 1) ? 2.f * even : 2.f * (1.f - even);  // k odd index = even partial
			// The formant: a bell on the log of the frequency.
			float d = std::log2(f / fHz) / width;
			a *= 0.35f + 2.f * std::exp(-d * d);
			// MORPH: toward every third partial (1, 4, 7...: drawbars of an organ).
			if (k % 3 != 0)
				a *= 1.f - morph;
			if (scan > 0.f) {  // (lot 2412, moteurs) a bell on the harmonics' numbers
				const float e = (kk - centre) * span;
				a *= 1.f - scan + scan * std::exp(-e * e);
			}
			// SHIMMER: each partial wanders.
			if (uni() < drift * 32.f / sr * 8.f)
				x.wanderTo[k] = uni();
			x.wander[k] += (x.wanderTo[k] - x.wander[k]) * 0.05f;
			a *= 1.f - shim * x.wander[k];
			x.ampTo[k] = a;
			sum += a * a;
		}
		// (fix2) The partials still gliding out are played to their end (no cut).
		int live = used;
		for (int k = used; k < kPartials; k++)
			if (x.amp[k] > 1e-5f)
				live = k + 1;
		x.count = live;
		float norm = sum > 1e-12f ? 1.f / std::sqrt(sum) : 0.f;
		for (int k = 0; k < used; k++)
			x.ampTo[k] *= norm;
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		bool rebuild = --block <= 0;
		if (rebuild)
			block = 32;
		l = r = 0.f;
		if (rebuild && in.native[AD_TRAVEL] > 0.f) {  // (lot 2412, moteurs)
			travel += 32.f / (sr * 80.f * std::exp2(-5.32f * clamp01(in.native[AD_TRAVEL])));
			if (travel >= 1.f)
				travel -= 1.f;
		}
		const float glideA = 1.f / 32.f;
		// (2026-11-18, fix2) A budget of kBudget partials per layer: past four
		// notes each note has fewer (the highest go first, the level kept by the
		// normalisation): 8 layers x 8 notes x 48 partials took 94 % of a core.
		int notes = 0;
		for (int i = 0; i < kVoices; i++)
			notes += in.v[i].amp > 0.f ? 1 : 0;
		int cap = notes > 4 ? std::max(kMinPartials, kBudget / notes) : kPartials;
		for (int i = 0; i < kVoices; i++) {
			const auto& vi = in.v[i];
			Voice& x = v[i];
			if (vi.amp <= 0.f) {
				if (x.active)
					x = Voice();
				continue;
			}
			if (!x.active) {
				x.active = true;
				spectrum(x, vi.hz, in.native, in.timbre, in.position, cap);
				for (int k = 0; k < kPartials; k++) {
					x.amp[k] = x.ampTo[k];
					x.ph[k] = uni();  // the partials' phases scattered: no click of a sum of sines in phase
				}
			}
			else if (rebuild)
				spectrum(x, vi.hz * std::exp2(in.pitchCents / 1200.f), in.native, in.timbre, in.position, cap);
			float sl = 0.f, sr2 = 0.f;
			// (lot 2412, moteurs) FM: a wave of its own, only while it bends.
			if (x.bend > 0.f || x.bendTo > 0.f) {
				x.bend += (x.bendTo - x.bend) * (1.f / 256.f);
				if (x.bendTo <= 0.f && x.bend < 1e-5f)
					x.bend = 0.f;
				x.mod += x.modInc;
				if (x.mod >= 1.f)
					x.mod -= 1.f;
				const float dev = x.bend * fastSin01(x.mod);
				for (int k = 0; k < x.count; k++) {
					x.amp[k] += (x.ampTo[k] - x.amp[k]) * glideA;
					x.ph[k] += x.inc[k];
					if (x.ph[k] >= 1.f)
						x.ph[k] -= 1.f;
					float p = x.ph[k] + dev * static_cast<float>(k < 8 ? k + 1 : 8);
					p -= std::floor(p);
					const float s = x.amp[k] * fastSin01(p);
					(k & 1 ? sr2 : sl) += s;
				}
			}
			else
			for (int k = 0; k < x.count; k++) {
				x.amp[k] += (x.ampTo[k] - x.amp[k]) * glideA;
				x.ph[k] += x.inc[k];
				if (x.ph[k] >= 1.f)
					x.ph[k] -= 1.f;
				float s = x.amp[k] * fastSin01(x.ph[k]);
				if (k & 1)
					sr2 += s;
				else
					sl += s;
			}
			float spread = 0.25f + 0.5f * in.spread;  // even partials one side, odd the other, a little
			float a = vi.amp * 0.5f;
			float mono = sl + sr2;
			l += a * (mono + spread * (sl - sr2));
			r += a * (mono - spread * (sl - sr2));
		}
	}
};

}  // namespace additive
}  // namespace brume
