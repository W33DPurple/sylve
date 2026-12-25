#pragma once
// BRUME (lot 0312, petits): BINAURAL, sine pairs a few hertz apart between the
// left and the right ear, and an isochronic pulse on the tempo. Pure C++17,
// nothing allocated, nothing locked, no Rack header.
//
// What it is (H. W. Dove 1839 found the binaural beat; G. Oster, "Auditory
// beats in the brain", Scientific American 229, 1973; the Monroe Institute's
// Hemi-Sync and the "brainwave" recordings after them):
//   * two pure tones, one in each ear, a few hertz apart: no beat reaches the
//     air (each ear hears one steady sine), the brain hears one tone that
//     beats at the difference; Oster: clearest with carriers of about 400 Hz,
//     heard up to about 1000 - 1500 Hz, not above (the phase is no longer
//     followed), and with headphones only (in the room the two sines mix into
//     an ordinary, acoustic beat);
//   * the beat is chosen in the bands named after the EEG: delta 0.5 - 4 Hz,
//     theta 4 - 8, alpha 8 - 12 (what the recordings claim it does to the
//     listener is not established; here it is a texture);
//   * an isochronic tone (the recordings' other trick): the tone switched on
//     and off with soft edges, so that the beat is in the level, heard on
//     speakers too; here on the tempo, a division of the beat.
// Here, each note held of the column is a carrier (eight at most):
//   NATIVE  Beat (0.5 .. 12 Hz, between the ears), Pulse (how deep the
//           isochronic gate cuts), Rate (its division of the beat), Soft (its
//           edges), Width (1 = each sine in its own ear, 0 = both in the
//           middle: the acoustic beat), Harm (a second pair an octave up,
//           beating at twice the beat), Noise (a pink bed, as the recordings
//           put under the tones), Drift (the beat wanders slowly), Fold (the
//           carrier folded by octaves into 100 .. 800 Hz, where the beat is
//           heard; NOTE = the note as it is).
//   TIMBRE  the beat, two octaves around Beat; POSITION  the pulse's depth.
// Figures marked (est.) are judgement.
#include <cmath>
#include <cstdint>

namespace brume {
namespace binaural {

enum BinauralN { BN_BEAT, BN_PULSE, BN_RATE, BN_SOFT, BN_WIDTH, BN_HARM, BN_NOISE, BN_DRIFT, BN_FOLD, BN_COUNT };
constexpr const char* kRateSteps = "1/2|1/4|1/8|1/16|1/32";
constexpr const char* kFoldSteps = "NOTE|FOLD";
/// The isochronic gate's period in beats, by Rate.
constexpr float kRateBeats[5] = {2.f, 1.f, 0.5f, 0.25f, 0.125f};

constexpr float kTwoPi = 6.2831853f;

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

struct Binaural {
	static constexpr int kV = 8;
	double phL[kV] = {}, phR[kV] = {};
	float pinkL[3] = {}, pinkR[3] = {};
	uint32_t seed = 0xB1AA0A1u;
	float drift = 0.f, driftTo = 0.f;
	int driftCount = 0;
	float gate = 1.f;  // the isochronic gate, slewed (no click)
	float sr = 48000.f;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		for (int i = 0; i < kV; i++)
			phL[i] = phR[i] = 0.0;
		for (int i = 0; i < 3; i++)
			pinkL[i] = pinkR[i] = 0.f;
		drift = driftTo = 0.f;
		driftCount = 0;
		gate = 1.f;
	}
	float uni() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(seed >> 8) * (1.f / 16777216.f);
	}
	/// A pink-ish noise (three one-poles, Kellet's economy): about -3 dB an octave.
	float pink(float* p) {
		float w = 2.f * uni() - 1.f;
		p[0] = 0.99765f * p[0] + w * 0.0990460f;
		p[1] = 0.96300f * p[1] + w * 0.2965164f;
		p[2] = 0.57000f * p[2] + w * 1.0526913f;
		return 0.25f * (p[0] + p[1] + p[2] + w * 0.1848f);
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* n = in.native;
		l = r = 0.f;
		// The beat between the ears: Beat, TIMBRE two octaves around it, Drift.
		if (--driftCount <= 0) {
			driftCount = static_cast<int>(sr * 0.5f);  // a new aim every half second
			driftTo = 2.f * uni() - 1.f;
		}
		drift += (driftTo - drift) * (2.f / (sr * 0.5f));
		float beat = n[BN_BEAT] * std::exp2(2.f * (in.timbre - 0.5f)) * (1.f + 0.25f * clamp01(n[BN_DRIFT]) * drift);
		beat = beat < 0.25f ? 0.25f : (beat > 16.f ? 16.f : beat);
		// The isochronic gate on the tempo: on for half its period, edges by Soft.
		int rate = static_cast<int>(std::lround(n[BN_RATE]));
		rate = rate < 0 ? 0 : (rate > 4 ? 4 : rate);
		float p = in.beat / kRateBeats[rate];
		p -= std::floor(p);
		float edge = 0.02f + 0.23f * clamp01(n[BN_SOFT]);
		float g = p < 0.5f ? std::fmin(1.f, std::fmin(p, 0.5f - p) / edge) : 0.f;
		g = g * g * (3.f - 2.f * g);  // smoothstep
		gate += (g - gate) * 0.02f;   // a 1 ms slew more (est.): no click at the sharpest
		float depth = clamp01(n[BN_PULSE] + (in.position - 0.5f));
		// The level kept as the gate cuts (its mean square over a period: on half,
		// 1 - depth the other half) and as Width brings the ears together (two
		// sines of other pitches add in power): the column as loud at any setting.
		float amp = (1.f - depth + depth * gate) / std::sqrt(0.5f + 0.5f * (1.f - depth) * (1.f - depth));
		float width = clamp01(n[BN_WIDTH]);
		float wa = 0.5f + 0.5f * width, wb = 0.5f - 0.5f * width, wk = 1.f / std::sqrt(wa * wa + wb * wb);
		float harm = clamp01(n[BN_HARM]);
		bool fold = std::lround(n[BN_FOLD]) >= 1;
		float cents = std::exp2(in.pitchCents / 1200.f);
		float level = 0.f;
		for (int i = 0; i < kV; i++) {
			const auto& vi = in.v[i];
			if (vi.amp <= 0.f) {
				phL[i] = phR[i] = 0.0;
				continue;
			}
			float hz = vi.hz * cents;
			if (fold) {
				while (hz < 100.f)
					hz *= 2.f;
				while (hz > 800.f)
					hz *= 0.5f;
			}
			// Each ear its own sine: the note half a beat under, half a beat over.
			phL[i] += static_cast<double>((hz - 0.5f * beat) / sr);
			phR[i] += static_cast<double>((hz + 0.5f * beat) / sr);
			phL[i] -= std::floor(phL[i]);
			phR[i] -= std::floor(phR[i]);
			float xl = kTwoPi * static_cast<float>(phL[i]), xr = kTwoPi * static_cast<float>(phR[i]);
			float sl = std::sin(xl) + 0.45f * harm * std::sin(2.f * xl);
			float sr2 = std::sin(xr) + 0.45f * harm * std::sin(2.f * xr);
			// Width: each in its ear (1), or both in the middle (0).
			l += vi.amp * wk * (wa * sl + wb * sr2);
			r += vi.amp * wk * (wa * sr2 + wb * sl);
			level = std::fmax(level, vi.amp);
		}
		// The bed: pink noise under the tones, as loud as the notes held.
		float nz = 0.6f * clamp01(n[BN_NOISE]) * level;
		l = 0.62f * amp * l + nz * pink(pinkL);
		r = 0.62f * amp * r + nz * pink(pinkR);
	}
};

}  // namespace binaural
}  // namespace brume
