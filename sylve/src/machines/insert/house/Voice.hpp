#pragma once
// (2026-11-17, lot SONS2 voix) VOCODER: the insert that makes a machine talk.
// Free of <rack.hpp> (tests/test_voix.cpp).
//
// A channel vocoder [Dudley 1939; the EMS 2000 and the Roland VP-330 are the
// same plan]: the MODULATOR (a voice, drums, a break) is split into BANDS
// band passes spaced by equal ratios from 100 Hz to 8 kHz; each band's level
// is followed (REACT: how fast); the CARRIER (the machine's own sound, CANOPEE
// from the voice bus, a chord of the house, noise) goes through the same bank,
// each band set to the level the modulator has there. Here each band of the
// carrier is first brought to a level of its own (its follower divides it,
// "spectral flattening"), so that what comes out has the modulator's spectrum
// whatever the carrier's (a dark pad still says its S): the output is about
// as loud as the modulator. FORMANT moves the bands of the carrier against
// those of the modulator (+/- an octave: a giant, a child). SIBIL adds what
// the bands do not carry well: the modulator's own highs over 5 kHz, and noise
// shaped by them (the S, T, F, CH of a voice). WIDTH: narrow bands ring
// (robot), wide ones blur (a choir).
//
// TALKBOX (MODE): a talk box puts the carrier through a mouth. Here the mouth
// is three resonances whose frequencies are read from the modulator: F1 (200
// Hz .. 1 kHz) and F2 (900 Hz .. 3 kHz) are where its energy is in those two
// regions (the bands of the bank, weighted by their level), F3 follows F2; the
// carrier goes through them at the modulator's level. Fewer artefacts than
// the bank, a vowel more than a spectrum: the guitar of "Do I do".
//
// The bank's band passes are two state-variable filters in a row (24 dB an
// octave of skirt: neighbouring bands leak little), their coefficients worked
// out when a setting moves, never per sample.
#include "Common.hpp"
#include "Filters.hpp"  // kVowels (the formant table of the house)

namespace housefx {

constexpr int kVocMaxBands = 32;
constexpr int kVocBandChoices = 5;
constexpr int kVocBandCounts[kVocBandChoices] = {8, 12, 16, 24, 32};
constexpr const char* kLabelsVocBands[kVocBandChoices] = {"8", "12", "16", "24", "32"};
/// MOD: where the modulator comes from. SELF = the machine's own sound; the
/// rest are cells of the voice bus (core::VoiceCell; VOX IN = ORAGE's jack).
// (corr2 console, A18, G15) SPORE, LIANE, EPINE, GRAINE, FRICHE, POLLEN, SOURCE at the
// end (a patch of before keeps its number; their cells: core/VoiceBus.hpp).
enum VocMod { VM_SELF, VM_VOX, VM_FORET, VM_RACINE, VM_CANOPEE, VM_CHANT, VM_ROSEE, VM_BRUME, VM_RECOLTE,
              VM_SPORE, VM_LIANE, VM_EPINE, VM_GRAINE, VM_FRICHE, VM_POLLEN, VM_SOURCE, kVocMods };
constexpr const char* kLabelsVocMod[kVocMods] = {"SELF",  "VOX IN", "FORET", "RACINE", "CANOPEE", "CHANT",  "ROSEE",  "BRUME",
                                                 "RECOLTE", "SPORE", "LIANE", "EPINE",  "GRAINE",  "FRICHE", "POLLEN", "SOURCE"};
/// CARRIER: SELF = the machine's own sound; CANOPEE from the voice bus; CHORD
/// = four saws of the house on the chord of the rack (HarmonyBus, else Core's
/// key); NOISE = a whisper.
enum VocCarrier { VC_SELF, VC_CANOPEE, VC_CHORD, VC_NOISE, kVocCarriers };
constexpr const char* kLabelsVocCarrier[kVocCarriers] = {"SELF", "CANOPEE", "CHORD", "NOISE"};
enum VocMode { VMODE_VOCODER, VMODE_TALKBOX, kVocModes };
constexpr const char* kLabelsVocMode[kVocModes] = {"VOCODER", "TALKBOX"};
/// The settings, in the order of the insert (core::kInsertSpecs, "VOCODER").
enum VocParam { VQ_MOD, VQ_CARRIER, VQ_BANDS, VQ_FORMANT, VQ_SIBIL, VQ_REACT, VQ_MODE, VQ_WIDTH, kVocParams };

/// A band pass of unit peak: a state-variable filter whose coefficients are
/// kept (set() when the band moves).
struct VocBp {
	float ic1 = 0.f, ic2 = 0.f, a1 = 1.f, a2 = 0.f, a3 = 0.f, k = 1.f;
	void set(float hz, float q, float sr) {
		float g = std::tan(kPi * clampf(hz, 10.f, 0.45f * sr) / sr);
		k = 1.f / std::max(q, 0.3f);
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	float process(float x) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		return k * v1;
	}
	void reset() { ic1 = ic2 = 0.f; }
};

/// A band-limited saw (polyBLEP), for the CHORD carrier.
struct VocSaw {
	float phase = 0.f, inc = 0.f;
	float next() {
		phase += inc;
		if (phase >= 1.f)
			phase -= 1.f;
		float y = 2.f * phase - 1.f;
		float t = phase, dt = inc;
		if (dt > 0.f) {
			if (t < dt) {
				t /= dt;
				y -= t + t - t * t - 1.f;
			}
			else if (t > 1.f - dt) {
				t = (t - 1.f) / dt;
				y -= t * t + t + t + 1.f;
			}
		}
		return y;
	}
};

struct Vocoder {
	static constexpr int kChordVoices = 4;
	float sr = 48000.f;
	// The bank: the modulator's bands (two in a row), the carrier's (two in a
	// row, a side each), their followers.
	VocBp ana[kVocMaxBands][2];
	VocBp syn[2][kVocMaxBands][2];
	float envMod[kVocMaxBands] = {}, envCar[2][kVocMaxBands] = {};
	float hz[kVocMaxBands] = {};
	int bands = 16;
	float atBands = -1.f, atShift = -99.f, atWidth = -1.f, atReact = -1.f;
	float up = 0.f, down = 0.f, carUp = 0.f, carDown = 0.f;
	// The sibilants.
	VocBp hpMod;    // (a band pass high up, wide: 5 .. 12 kHz)
	VocBp hpNoise;
	float envHi = 0.f, envAll = 0.f;
	Noise noise;
	// The talk box.
	VocBp mouth[2][3];
	float fNow[3] = {500.f, 1500.f, 2500.f}, gNow[3] = {};
	float envMouthCar[2] = {};
	int mouthCount = 0;
	// The CHORD carrier: four saws, a pair detuned a side.
	VocSaw saw[2][kChordVoices];
	float pitchHz[kChordVoices] = {110.f, 138.6f, 164.8f, 220.f};
	float pitchNow[kChordVoices] = {110.f, 138.6f, 164.8f, 220.f};
	float glide = 0.f;
	float carrierPeak = 0.f;  // for the tests

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		glide = lagCoef(0.03f, sr);
		hpMod.set(7000.f, 0.7f, sr);
		hpNoise.set(7000.f, 0.7f, sr);
		atBands = -1.f;  // the bank again
		reset();
	}
	void reset() {
		for (int b = 0; b < kVocMaxBands; b++) {
			ana[b][0].reset();
			ana[b][1].reset();
			for (int c = 0; c < 2; c++) {
				syn[c][b][0].reset();
				syn[c][b][1].reset();
				envCar[c][b] = 0.f;
			}
			envMod[b] = 0.f;
		}
		hpMod.reset();
		hpNoise.reset();
		envHi = envAll = 0.f;
		for (auto& side : mouth)
			for (VocBp& m : side)
				m.reset();
		envMouthCar[0] = envMouthCar[1] = 0.f;
		for (float& g : gNow)
			g = 0.f;
		mouthCount = 0;
	}
	/// The chord the CHORD carrier plays (Hz, four voices), glided to.
	void setChord(const float* hzs) {
		for (int i = 0; i < kChordVoices; i++)
			pitchHz[i] = clampf(hzs[i], 30.f, 2000.f);
	}

	/// The bank for these settings (a setting moved).
	void configure(const float* q) {
		int nb = kVocBandCounts[pos(q[VQ_BANDS], kVocBandChoices)];
		float shift = std::exp2(bipolar(q[VQ_FORMANT]));  // +/- an octave
		float width = clampf(q[VQ_WIDTH], 0.f, 1.f);
		float react = clampf(q[VQ_REACT], 0.f, 1.f);
		if (react != atReact) {
			atReact = react;
			// REACT 0: 30 ms up, 250 ms down (smooth); 1: 1 ms up, 12 ms down (sharp).
			up = lagCoef(0.03f * std::pow(1.f / 30.f, react), sr);
			down = lagCoef(0.25f * std::pow(0.012f / 0.25f, react), sr);
			carUp = lagCoef(0.004f, sr);
			carDown = lagCoef(0.04f, sr);
		}
		if (static_cast<float>(nb) == atBands && shift == atShift && width == atWidth)
			return;
		bool fresh = static_cast<float>(nb) != atBands;
		atBands = static_cast<float>(nb);
		atShift = shift;
		atWidth = width;
		bands = nb;
		const float lo = 100.f, hi = 8000.f;
		float ratio = std::pow(hi / lo, 1.f / static_cast<float>(nb - 1));
		// A band's width about its spacing at WIDTH 50 %; 0 = a third of it, 100 % = twice.
		float bwOct = std::log2(ratio) * (0.35f + 1.65f * width);
		float bq = 1.f / (std::exp2(0.5f * bwOct) - std::exp2(-0.5f * bwOct));
		// Two in a row narrow the band: the Q of each taken down so the pair is as wide.
		float qEach = bq * 0.64f;
		for (int b = 0; b < nb; b++) {
			hz[b] = lo * std::pow(ratio, static_cast<float>(b));
			ana[b][0].set(hz[b], qEach, sr);
			ana[b][1].set(hz[b], qEach, sr);
			float h = std::min(hz[b] * shift, 0.45f * sr);
			for (int c = 0; c < 2; c++) {
				syn[c][b][0].set(h, qEach, sr);
				syn[c][b][1].set(h, qEach, sr);
			}
			if (fresh) {
				envMod[b] = envCar[0][b] = envCar[1][b] = 0.f;
			}
		}
	}

	/// The CHORD carrier, a sample (l, r).
	void chord(float& l, float& r) {
		float a = 0.f, b = 0.f;
		for (int i = 0; i < kChordVoices; i++) {
			pitchNow[i] += glide * (pitchHz[i] - pitchNow[i]);
			saw[0][i].inc = pitchNow[i] * 0.9971f / sr;
			saw[1][i].inc = pitchNow[i] * 1.0029f / sr;
			a += saw[0][i].next();
			b += saw[1][i].next();
		}
		l = 1.6f * a;
		r = 1.6f * b;
	}

	/// One sample. (l, r): the machine's sound, replaced by the vocoder's.
	/// `mod`: the modulator (volts); (cl, cr): the carrier when it is not the
	/// machine's own nor one of the house (ignored then).
	void process(float& l, float& r, float mod, float cl, float cr, const float* q, bool mono) {
		configure(q);
		int carrier = pos(q[VQ_CARRIER], kVocCarriers);
		if (carrier == VC_SELF) {
			cl = l;
			cr = mono ? l : r;
		}
		else if (carrier == VC_CHORD)
			chord(cl, cr);
		else if (carrier == VC_NOISE) {
			cl = 5.f * noise.next();
			cr = mono ? cl : 5.f * noise.next();
		}
		carrierPeak = std::max(carrierPeak, std::fabs(cl));
		if (!std::isfinite(mod))
			mod = 0.f;
		int sides = mono ? 1 : 2;
		float sib = clampf(q[VQ_SIBIL], 0.f, 1.f);
		// The sibilants: the modulator's highs, and how much of it they are.
		float hiMod = hpMod.process(mod);
		float aHi = std::fabs(hiMod), aAll = std::fabs(mod);
		envHi += (aHi > envHi ? 0.05f : 0.002f) * (aHi - envHi);
		envAll += (aAll > envAll ? 0.05f : 0.002f) * (aAll - envAll);
		float out[2] = {0.f, 0.f};
		if (pos(q[VQ_MODE], kVocModes) == VMODE_TALKBOX)
			talk(mod, cl, cr, q, sides, out);
		else
			for (int b = 0; b < bands; b++) {
				float m = ana[b][1].process(ana[b][0].process(mod));
				float am = std::fabs(m);
				envMod[b] += (am > envMod[b] ? up : down) * (am - envMod[b]);
				for (int c = 0; c < sides; c++) {
					float x = syn[c][b][1].process(syn[c][b][0].process(c ? cr : cl));
					float ax = std::fabs(x);
					float& e = envCar[c][b];
					e += (ax > e ? carUp : carDown) * (ax - e);
					// Flattened (its own level divided out, a floor under it), then
					// at the modulator's level.
					out[c] += x * envMod[b] / (e + 0.02f);
				}
			}
		// The S: the modulator's highs as they are, and noise at their level when
		// they are most of what it has (unvoiced).
		float unvoiced = envAll > 1e-4f ? clampf(envHi / envAll * 2.5f, 0.f, 1.f) : 0.f;
		float hiss = hpNoise.process(noise.next());
		for (int c = 0; c < sides; c++)
			out[c] += sib * (0.5f * hiMod + 2.f * hiss * envHi * unvoiced);
		// Bands sum to about the modulator's level over the speech band; a
		// ceiling as the house's effects have it.
		float gain = pos(q[VQ_MODE], kVocModes) == VMODE_TALKBOX ? 1.9f : 1.2f;
		l = softLimit(gain * out[0], 10.f);
		r = mono ? l : softLimit(gain * out[1], 10.f);
	}

	/// The talk box: F1, F2 (and F3) read from the bands of the modulator.
	void talk(float mod, float cl, float cr, const float* q, int sides, float* out) {
		float e1 = 0.f, w1 = 0.f, e2 = 0.f, w2 = 0.f, total = 0.f;
		for (int b = 0; b < bands; b++) {
			float m = ana[b][1].process(ana[b][0].process(mod));
			float am = std::fabs(m);
			envMod[b] += (am > envMod[b] ? up : down) * (am - envMod[b]);
			float e = envMod[b] * envMod[b];
			total += envMod[b];
			float lg = std::log2(hz[b]);
			if (hz[b] >= 200.f && hz[b] <= 1000.f) {
				e1 += e;
				w1 += e * lg;
			}
			if (hz[b] >= 900.f && hz[b] <= 3000.f) {
				e2 += e;
				w2 += e * lg;
			}
		}
		if (--mouthCount <= 0) {
			mouthCount = 16;
			float shift = std::exp2(bipolar(q[VQ_FORMANT]));
			float sharp = 4.f + 10.f * (1.f - clampf(q[VQ_WIDTH], 0.f, 1.f));
			float f1 = e1 > 1e-9f ? std::exp2(w1 / e1) : 500.f;
			float f2 = e2 > 1e-9f ? std::exp2(w2 / e2) : 1500.f;
			float target[3] = {f1 * shift, f2 * shift, std::max(f2 * 1.45f, 2400.f) * shift};
			float lvl[3] = {std::sqrt(e1), std::sqrt(e2), 0.35f * std::sqrt(e2)};
			float k = 16.f / sr * 32.f;  // about 2 ms of glide over 16 samples
			for (int n = 0; n < 3; n++) {
				fNow[n] += clampf(k, 0.f, 1.f) * (target[n] - fNow[n]);
				gNow[n] = lvl[n];
				for (int c = 0; c < 2; c++)
					mouth[c][n].set(fNow[n], sharp, sr);
			}
		}
		for (int c = 0; c < sides; c++) {
			float x = c ? cr : cl;
			float ax = std::fabs(x);
			envMouthCar[c] += (ax > envMouthCar[c] ? carUp : carDown) * (ax - envMouthCar[c]);
			float y = 0.f;
			for (int n = 0; n < 3; n++)
				y += gNow[n] * mouth[c][n].process(x);
			out[c] += 2.2f * y / (envMouthCar[c] + 0.05f);
		}
		(void) total;
	}
};

}  // namespace housefx
