#pragma once
// RACINE (lot 0312, petits): MORSING, the jaw harp of South India (the
// morsing of the Carnatic ensembles, the guimbarde, the khomus), played as a
// bass. Pure C++17, nothing allocated, nothing locked.
//
// What makes its sound (Fletcher & Rossing, The Physics of Musical
// Instruments, 2nd ed. 1998, and the jaw harp's literature it cites; the
// Wikipedia pages "Jew's harp" and "Morsing"):
//   * a steel lamella in a frame, plucked: it swings at one fixed pitch (the
//     note; a morsing is tuned to the tonic) and opens and closes the slot of
//     the frame, so that the air through it comes in pulses: a source rich in
//     harmonics, brighter the wider the lamella swings (est.: modelled as the
//     band-limited pulse train sin(x) exp(k (cos x - 1)), its harmonics
//     I_n(k), up to about sqrt(2k): k falls with the swing as it dies away);
//   * the player's mouth is the resonator: its cavity has two formants (F1
//     250 .. 900 Hz, F2 800 .. 2500 Hz, as the vowels' [Peterson & Barney 1952])
//     and the tongue moves them over the harmonics of the lamella: one
//     harmonic after the other sings (the "twang", the "boing", the wah);
//   * the morsing's player moves the tongue in rhythm (the konnakol's
//     syllables), and breathes through it (a hiss under the tone).
// Here:
//   TONE 1 MOUTH   where the formants stand (F1 and F2 together: "oo" at 0,
//                  "aa" at the middle, "ee" at the top)
//   TONE 2 TWANG   how far the tongue sweeps after each pluck, from above the
//                  mouth's place down to it (the "boing"), in SWEEP ms
//   NATIVE  Sweep (20 .. 400 ms), Wah (the tongue's to and fro, 0 .. 8 Hz,
//           0 = still), Q (how narrow the mouth's resonances are), Reed (how
//           bright the lamella is when plucked), Breath (the hiss), Decay (the
//           lamella's own ring, 0.3 .. 4 s).
// The contours of the body come after it, as for the other sources; the
// lamella is plucked again at each new note (a slide keeps it swinging).
// Figures marked (est.) are judgement.
#include <cmath>
#include <cstdint>

namespace racine {
namespace morsing {

constexpr float kTwoPi = 6.28318530718f;

/// A state-variable band-pass (Simper's trapezoidal SVF), 1 at its peak.
struct Svf {
	float ic1 = 0.f, ic2 = 0.f, g = 0.f, k = 1.f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
	void set(float hz, float q, float sr) {
		float f = hz < 20.f ? 20.f : (hz > 0.45f * sr ? 0.45f * sr : hz);
		g = std::tan(3.14159265f * f / sr);
		k = 1.f / (q < 0.5f ? 0.5f : q);
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	void reset() { ic1 = ic2 = 0.f; }
	float band(float x) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		return k * v1;  // normalised: 1 at the peak
	}
};

struct Source {
	float sr = 48000.f, dt = 1.f / 48000.f;
	double ph = 0.0;
	float swing = 0.f;          // the lamella's amplitude, 1 at the pluck
	float sweep = 0.f;          // the tongue's sweep, 1 at the pluck, falling
	float wahPh = 0.f;
	float decayAt = -1.f, decayK = 0.9999f, sweepAt = -1.f, sweepK = 0.999f;
	uint32_t seed = 0x6D6F7273u;
	float breathLp = 0.f, hpX = 0.f, hpY = 0.f, hpK = 0.999f;
	int count = 0;
	Svf f1, f2;
	Source() { setSampleRate(48000.f); }
	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
		hpK = 1.f - kTwoPi * 20.f / rate;
		decayAt = sweepAt = -1.f;
		count = 0;
	}
	void reset() {
		ph = 0.0;
		swing = sweep = 0.f;
		wahPh = 0.f;
		breathLp = hpX = hpY = 0.f;
		f1.reset();
		f2.reset();
		count = 0;
	}
	float noise() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(seed >> 8) * (2.f / 16777216.f) - 1.f;
	}
	/// A pluck (a new note): the lamella swings out again, the tongue sweeps.
	void pluck(float accent, bool fixed) {
		swing = 0.6f + 0.4f * (accent < 0.f ? 0.f : (accent > 1.f ? 1.f : accent));
		sweep = 1.f;
		if (fixed)
			ph = 0.0;
	}
	/// `hz` the note; `mouth` TONE 1, `twang` TONE 2; natives `sweepMs`, `wahHz`,
	/// `q` 0..1, `reed` 0..1, `breath` 0..1, `decayS` seconds.
	float process(float hz, float mouth, float twang, float sweepMs, float wahHz, float q, float reed, float breath, float decayS) {
		if (decayS != decayAt) {
			decayAt = decayS;
			decayK = std::exp(-6.9f * dt / (decayS > 0.05f ? decayS : 0.05f));
		}
		if (sweepMs != sweepAt) {
			sweepAt = sweepMs;
			sweepK = std::exp(-dt / ((sweepMs > 5.f ? sweepMs : 5.f) * 0.001f));
		}
		// The lamella: a band-limited pulse train at the note, brighter the wider it swings.
		double inc = static_cast<double>(hz) * dt;
		ph += inc > 0.45 ? 0.45 : inc;
		if (ph >= 1.0)
			ph -= std::floor(ph);
		float x = kTwoPi * static_cast<float>(ph);
		// The harmonics it reaches (est.: 4 .. 64 at the pluck, fewer as it slows),
		// kept under the fold; the pulse train's harmonics fall as exp(-n^2 / 2k).
		float nh = 4.f + 60.f * reed * (0.4f + 0.6f * swing);
		float room = 0.4f * sr / (hz > 20.f ? hz : 20.f);
		nh = nh > room ? room : nh;
		float kk = 0.5f * nh * nh;
		// x k^1.5 / (0.62 nh): harmonic n about n / nh up to nh, whatever k (they would
		// thin out as k grows: the train's coefficients are about n k^-1.5).
		float src = std::sin(x) * std::exp(kk * (std::cos(x) - 1.f)) * kk * std::sqrt(kk) / (0.62f * nh);
		src *= swing;
		swing *= decayK;
		// The breath through it: a hiss shaped as the mouth shapes the tone.
		float nz = noise();
		breathLp += 0.3f * (nz - breathLp);
		float in = src + 1.5f * breath * breathLp * (0.3f + 0.7f * swing);
		// The mouth: F1 and F2 where TONE 1 puts them, swept from above after the
		// pluck (TWANG), the tongue to and fro (Wah). Coefficients every 8 samples.
		if (--count <= 0) {
			count = 8;
			wahPh += 8.f * wahHz * dt;
			if (wahPh >= 1.f)
				wahPh -= 1.f;
			float m = mouth + 1.2f * twang * sweep + (wahHz > 0.01f ? 0.18f * std::sin(kTwoPi * wahPh) : 0.f);
			m = m < 0.f ? 0.f : (m > 1.4f ? 1.4f : m);
			float hz1 = 250.f * std::exp2(1.85f * (m > 1.f ? 1.f : m));  // 250 .. 900 Hz
			float hz2 = 800.f * std::exp2(1.64f * m);                      // 800 .. 2500 Hz (and above in the sweep)
			float qq = 3.f + 17.f * (q < 0.f ? 0.f : (q > 1.f ? 1.f : q));
			f1.set(hz1, qq, sr);
			f2.set(hz2, qq * 1.3f, sr);
		}
		sweep *= sweepK;
		float y = f1.band(in) + 0.8f * f2.band(in) + 0.03f * in;  // the reed heard a little as it is
		// A 20 Hz high-pass (the pulse train's DC).
		float o = y - hpX + hpK * hpY;
		hpX = y;
		hpY = o;
		// The pulses ringing in the mouth's narrow peaks have a high crest (16 V of
		// peak for 2 V RMS at FAM INIT): rounded off from 2.5 V towards 5 V (est.:
		// the cheeks give; a rational tanh, cheap).
		float v = 3.6f * o * 0.2f;
		v = v > 3.f ? 3.f : (v < -3.f ? -3.f : v);
		return 5.f * v * (27.f + v * v) / (27.f + 9.f * v * v);
	}
};

}  // namespace morsing
}  // namespace racine
