#pragma once
// ORAGE — three more transition sounds (SONS4, 2026-11-18), on the riser pads
// that already exist (no new pad, no new Rack param: a switch that gains a
// position, or a control that was empty):
//   SHEPARD   PITCH UP's RANGE at SHEPARD: the Shepard-Risset glissando, eight
//             octaves of tones under a bell on the log of the frequency, that
//             climb for ever (1 + BARS octaves over the riser) and land on the
//             downbeat; tuned on Core's root.
//             DOWNLIFT's KIND at SHEPARD: the same, falling, fading out.
//   WHOOSH    DOWNLIFT's KIND at WHOOSH: something passes, left to right, over
//             the riser's bars: band-passed air that swells, a Doppler on its
//             band (higher coming, lower going), the pan that crosses.
//   SIREN     REVCYM's KIND at SIREN UP / SIREN DN / TRILL: the dub siren, a
//             square under an LFO on Core's clock (BARS = its period, 1 BAR ..
//             16 BARS read as 1/16 .. 1 bar), TONE = its pitch. Played held:
//             it does not land, the pad lets it go (the DUB pad behind it).
//   REESE     (lot 9, orage2) DOWNLIFT's KIND at REESE: three saws a few cents apart on
//             Core's root, that beat, dive an octave and close over the riser's bars.
//             REVCYM's sirens: Sir Bend, the dose (the press, the strip, the mouse, a
//             curve) raises the pitch, two octaves at the most.
// The voices live in the RiserVoice of their pad (Chain.hpp); this file has the
// state and the sample of each, pure C++17, nothing allocated.
#include "Fx.hpp"

namespace orage {

constexpr int kShepardTones = 8;
/// PITCH UP's RANGE: the position of SHEPARD (after 1 OCT, 2 OCT, 3 OCT).
constexpr int kPitchUpShepard = 3;
/// DOWNLIFT's KIND (its fourth control) and REVCYM's KIND.
enum DownliftKind { DLK_NOISE, DLK_SHEPARD, DLK_WHOOSH, DLK_REESE, kDownliftKinds };
enum RevcymKind { RCK_CYMBAL, RCK_SIREN_UP, RCK_SIREN_DN, RCK_TRILL, kRevcymKinds };
/// The LFO period of the siren, in ticks, by REVCYM's BARS position.
constexpr int kSirenTicks[5] = {6, 12, 24, 48, 96};

/// What the three need beyond the RiserVoice's own state.
struct RiserExtra {
	float ph[2][kShepardTones] = {};  // the Shepard's tones, left and right (detuned)
	float inc[2][kShepardTones] = {}, w[kShepardTones] = {};  // their steps and bells, every 16 samples
	int shepLeft = 0;
	Svf bp[2], air[2];                // WHOOSH: the band and the low air
	OnePole tone[2];                  // SIREN: the square softened
	float sq = 0.f;                   // SIREN: its phase
	Glide hz;                         // SIREN: 2 ms on the jumps of TRILL
	bool hzInit = false;
};

/// sin(2 pi ph) for ph in 0..1, within 0.1 % (a parabola refined): sixteen of
/// them a sample, std::sin would cost more than the rest of ORAGE's risers.
inline float fastSin01(float ph) {
	float x = ph < 0.5f ? 2.f * ph : 2.f * ph - 2.f;  // -1..1, sin(pi x)
	float y = 4.f * x * (1.f - std::fabs(x));
	return 0.225f * (y * std::fabs(y) - y) + y;
}

/// One sample of a Shepard-Risset glissando: `p` the progress 0..1, `octaves`
/// climbed over it (negative = falling), `root` 0..11, `detune` in semitones
/// (the right channel's tones). About 1 V RMS at amp 1.
inline void shepardSample(RiserExtra& x, float p, float octaves, int root, float detune, float sr, float& yl, float& yr) {
	if (x.shepLeft <= 0) {
		// The steps and the bells move slowly: every 16 samples (0.3 ms).
		x.shepLeft = 16;
		const float f0 = 32.70f * std::exp2(static_cast<float>(root) / 12.f);  // C1 .. B1
		float shift = octaves * p / kShepardTones;
		shift -= std::floor(shift);
		float det = std::exp2(detune / 12.f);
		for (int i = 0; i < kShepardTones; i++) {
			float u = static_cast<float>(i) / kShepardTones + shift;
			u -= std::floor(u);
			float hz = f0 * std::exp2(u * kShepardTones);
			// The bell: zero at both ends of the eight octaves, so that a tone that
			// wraps from the top to the bottom (or back) does it unheard.
			float w = 0.5f - 0.5f * std::cos(kTwoPi * u);
			x.w[i] = w * w;
			x.inc[0][i] = std::min(hz, 0.45f * sr) / sr;
			x.inc[1][i] = std::min(hz * det, 0.45f * sr) / sr;
		}
	}
	x.shepLeft--;
	float l = 0.f, r = 0.f;
	for (int i = 0; i < kShepardTones; i++) {
		x.ph[0][i] += x.inc[0][i];
		if (x.ph[0][i] >= 1.f)
			x.ph[0][i] -= 1.f;
		x.ph[1][i] += x.inc[1][i];
		if (x.ph[1][i] >= 1.f)
			x.ph[1][i] -= 1.f;
		// A sine with a little of its third harmonic: rounder than a saw, less thin than a sine.
		float sl = fastSin01(x.ph[0][i]), sr2 = fastSin01(x.ph[1][i]);
		l += x.w[i] * (sl + 0.22f * sl * sl * sl);
		r += x.w[i] * (sr2 + 0.22f * sr2 * sr2 * sr2);
	}
	// sum of w (w = bell squared) over the eight tones = 3: about 1.5 V peak per channel
	yl = 0.62f * l;
	yr = 0.62f * r;
}

/// One sample of a WHOOSH at progress `p`: `tone` 0..1 the band, white noise
/// `n1`, `n2`. The level follows the passage (silent at both ends).
inline void whooshSample(RiserExtra& x, float p, float tone, float n1, float n2, float sr, float& yl, float& yr) {
	// The passage: closest at 60 % of the riser.
	float s = (p - 0.6f) / 0.22f;
	float rad = s / std::sqrt(1.f + s * s);  // the radial speed, -1 (coming) .. 1 (going)
	float doppler = 1.f / (1.f + 0.32f * rad);
	float env = p < 0.6f ? smoothstep(p / 0.6f) : std::pow(1.f - smoothstep((p - 0.6f) / 0.4f), 1.3f);
	env *= env;
	float fc = expMap(tone, 700.f, 4200.f) * doppler * (0.55f + 0.45f * env);
	float pan = 0.5f + 0.5f * std::tanh(2.4f * s);  // 0 = left .. 1 = right
	float gl = std::cos(0.5f * kPi * pan), gr = std::sin(0.5f * kPi * pan);
	float q = 0.9f + 1.4f * env;
	for (int ch = 0; ch < 2; ch++) {
		float n = ch ? n2 : n1;
		// The two ears hear nearly the same air (a thing passes, not two).
		float in = 0.8f * n + 0.2f * (ch ? n1 : n2);
		x.bp[ch].set(fc, q, sr);
		x.bp[ch].process(in);
		x.air[ch].set(0.33f * fc, 0.6f, sr);
		x.air[ch].process(in);
		float y = (1.6f * x.bp[ch].bp + 0.7f * x.air[ch].lp) * env * (ch ? gr : gl) * 1.41f;
		(ch ? yr : yl) = y;
	}
}

/// One sample of the dub siren: `lfo` its phase 0..1 on the clock, `kind` the
/// REVCYM kind (1..3), `tone` 0..1 the pitch. About 1 V RMS at amp 1.
inline float sirenSample(RiserExtra& x, float lfo, int kind, float tone, float sr, float bend = 0.f) {
	float base = expMap(tone, 220.f, 1500.f);
	if (bend > 0.f)  // (lot 9) in octaves
		base = std::min(base * std::exp2(bend), 5000.f);
	float oct = 0.f;
	switch (kind) {
		case RCK_SIREN_UP: oct = lfo; break;               // a saw up over an octave, the classic wail
		case RCK_SIREN_DN: oct = 1.f - lfo; break;         // falling
		default: oct = lfo < 0.5f ? 0.f : 7.f / 12.f; break;  // TRILL: the root and its fifth
	}
	float target = base * std::exp2(oct);
	if (!x.hzInit) {
		x.hz.set(0.002f, sr);
		x.hz.v = target;
		x.tone[0].set(3500.f, sr);
		x.tone[1].set(3500.f, sr);
		x.hzInit = true;
	}
	float hz = x.hz.step(target);
	float dt = clampf(hz / sr, 0.f, 0.45f);
	x.sq += dt;
	if (x.sq >= 1.f)
		x.sq -= 1.f;
	// A band-limited square: +1 for the first half, the two edges smoothed.
	float t2 = x.sq + 0.5f;
	if (t2 >= 1.f)
		t2 -= 1.f;
	float y = (x.sq < 0.5f ? 1.f : -1.f) + polyBlep(x.sq, dt) - polyBlep(t2, dt);
	return x.tone[1].lp(x.tone[0].lp(y));
}

}  // namespace orage
