#pragma once
// ROSÉE (ULTIME, 2026-11-13): the SOURCE of a voice. Pure C++17, no Rack header.
//
// A voice is one chain (Sculptor.hpp): a source, the low pass gate opened by
// the function, the body, the air. Until now the source was always the
// complex oscillator of the 259. Now each voice chooses (Params.hpp
// OscSource), the gate, the body, the air and the brain kept:
//
//   259      b259::Engine, as before (the default: the sound of before, to the
//            sample: Sculptor.hpp keeps its own code for it)
//   FM 2OP   racine::FmSource: two operators of the DX7 replica (fm7::Engine,
//            algorithm 1). Ratio = the modulator's coarse ratio, Mod Indx (+
//            Timbre) = its level, Order = how long its strike lasts, Symmetry
//            = its sustain (1 = none: a bell, 0 = held: an organ)
//   FORMANT  racine::RollingSource: the formant oscillator of the Mangrove
//            replica. Timbre = the formant, Symmetry = the barrel
//   808      racine::Sub808Source: the TR-808 bass drum circuit (r1000::Bd808)
//            tuned to the note: a tonal 808, a conga, a tom. Order = its ring
//            (0.05 .. 1.6 s), Mod Indx = the click, Timbre = the 909's diode
//            saturation
//   SINE     racine::SineSource: a pure sine. Timbre = its 2nd harmonic, Mod
//            Indx = an octave up
//   PPG      racine::WaveSource: the wave memory of the PPG Wave 2.2. Timbre =
//            the place in the table, Ratio = which table
//   (r1) SUPERSAW racine::SuperSawSource (jp8000): Timbre = the detune, Mod
//            Indx = the saw an octave under
//   (r1) CZ  racine::CzSource (cz101::Upd933): Timbre = the DCW (the bend),
//            Ratio = the wave (saw, square, pulse, double sine, saw-pulse, resonances)
//   (r1) SYNC racine::SyncSource (prophet5::Vco): Timbre = the synced
//            oscillator up to two octaves, Mod Indx = the master under it
//   (r1) NOISE white noise through a band pass on the note: Timbre = how
//            narrow (wind .. a whistle), Mod Indx = the plain noise beside it
//   (v1-rosee) DPO racine::DpoSource (the Make Noise DPO replica): B into A's
//            FM, A's folder out, struck at each note (its vactrol). Timbre =
//            the FOLD, Mod Indx = the FM index B>A, Ratio = B against A (1/4,
//            1/2, 1, 3/2, 2, 3, 4, 5), Symmetry = A's SHAPE (1: the middle of
//            the knob, 0: its end), Order = the ANGLE
//   (v1-rosee) BIA racine::BasimilusSource (the Basimilus Iteritas Alter):
//            Timbre = HARM, Symmetry = MORPH (1: sines, 0: squares), Mod Indx
//            = the FOLD, Ratio = the MODE (SKIN, LIQUID, METAL), Order = its
//            own DECAY
//   (v1-rosee) RING  RingSource (MoreSources.hpp)
//   (lot 0312) CHAOS ChaosSource (MoreSources.hpp, core/Chaos.hpp)
//   (v1-rosee) EXT   the sound from elsewhere the surface hands the voice at
//            each sample (Voice::extIn): no level match (what comes in is what
//            the player sent), Symmetry = INPUT (its gain, 1 = as it comes)
//   (LOT0312) LYRA  one voice of the Lyra-8, its pair crossed in FM by another
//            (LyraSource.hpp: one engine for the eight voices, run by the surface)
//   Their level: matched to the 259's at each strike (Sculptor.hpp, son.md S1).
//
// Nothing written here but the mapping of the voice's OSC controls (the same
// encoders turn every source) and the level of each (near the 259's).
// Nothing allocated: every source of every voice is built with the voice.
#include "../../core/FastMath.hpp"  // (r4 perf)
#include "Params.hpp"
#include "../racine/Bodies.hpp"
#include "MoreSources.hpp"  // (réanalyse 3) ADDITIVE, REED
#include "../onde/OndeSingle.hpp"  // (lot 1412) ONDE

#include <cmath>

namespace rosee {

/// (Sculptor.hpp's clampf comes after this header.)
inline float srcClamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

/// The controls of a source, taken at the strike from the voice's.
struct SourceSet {
	int kind = OS_259;
	float semis = 0.f, vel = 0.8f;
	float ratio = 0.6f, index = 0.15f, timbre = 0.25f, symmetry = 1.f, order = 0.5f;
};

/// Every source but the 259, for one voice; the one of the newest strike plays.
/// (r1) NOISE: white noise through a two-pole band pass on the note.
struct TunedNoise {
	uint32_t seed = 0x1234567u;
	float lo = 0.f, bp = 0.f, tame = 0.f, sr = 48000.f;
	// (r2, son.md S8) The crests of the noise (9.9 V on voice 6, 7.2 V in every
	// climate, against 2.4-6.2 V for the 259): its own mean square (50 ms) and a
	// soft knee at 2.5 times its RMS, so that the level accord of the strike
	// (Sculptor) raises a noise whose crest factor is a tone's, not a hiss's.
	float ms = 0.f, msCoef = 0.f, msSr = 0.f;
	void reset() { lo = bp = tame = ms = 0.f; }
	float process(float hz, float narrow, float plain) {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		float n = static_cast<float>(seed) * (2.f / 4294967295.f) - 1.f;
		float f = 2.f * std::sin(3.14159265f * srcClamp(hz, 20.f, sr * 0.2f) / sr);
		float q = 1.f / (0.6f + 30.f * srcClamp(narrow, 0.f, 1.f));  // damping: wide .. narrow
		float hi = n - lo - q * bp;
		bp += f * hi;
		lo += f * bp;
		if (!std::isfinite(bp) || !std::isfinite(lo))
			reset();
		float w = srcClamp(narrow, 0.f, 1.f);
		float y = bp * (0.5f + 4.f * w);
		float out = y + srcClamp(plain, 0.f, 1.f) * 0.5f * n;
		// Tamed above the note's harmonics (a breath, not a hiss): one pole at 8 x the note.
		float a = 1.f - std::exp(-6.2831853f * srcClamp(8.f * hz, 200.f, sr * 0.4f) / sr);
		tame += (out - tame) * a;
		float y4 = 4.f * tame;
		if (msSr != sr) {
			msSr = sr;
			msCoef = 1.f - std::exp(-1.f / (0.05f * sr));
		}
		ms += (y4 * y4 - ms) * msCoef;
		float k = 2.5f * std::sqrt(ms) + 1e-4f;
		return k * std::tanh(y4 / k);
	}
};

struct SourceBank {
	float penvOct = 0.f;  // (lot1512 sounddesign) the pitch envelope of MOD:PITCH, octaves (0 at rest: as before)
	racine::FmSource fm;
	racine::RollingSource formant;
	racine::Sub808Source drum;
	racine::SineSource sine;
	racine::WaveSource wave;
	racine::SuperSawSource saw;  // (r1)
	racine::CzSource cz;
	racine::SyncSource sync;
	TunedNoise noise;
	AdditiveSource additive;  // (réanalyse 3)
	ReedSource reed;
	racine::DpoSource dpo;     // (v1-rosee)
	racine::BasimilusSource bia;
	bia::Controls biaC;
	RingSource ring;
	ChaosSource chaos;         // (lot 0312)
	ResonaSource resona;       // (lot 2412 moteurs 2)
	onde::Single ondeOsc;      // (lot 1412) ONDE: a table, its position, its fold
	float ext = 0.f;           // EXT: the sound from elsewhere this sample (volts), set by the voice
	float lyra = 0.f;          // (LOT0312) LYRA: this voice's oscillator of the Lyra-8 this sample (LyraBank, -1..1)
	float syncTame = 0.f;
	SourceSet set;
	float sampleRate = 48000.f;
	bool gate = false;
	int gateLow = 0;  // samples the gate stays low after a strike (a new attack)
	bool phaseReset = false;

	/// The level of each, near the 259's at its defaults (measured, tests/test_ultime_rosee.cpp).
	static float gainOf(int kind) {
		// (r1) A first guess only: the level is matched to the 259's at each strike (Sculptor.hpp).
		static const float kGain[OS_COUNT] = {1.f, 0.95f, 2.5f, 2.3f, 1.15f, 1.1f, 0.6f, 1.f, 0.8f, 4.f, 4.f, 2.2f, 2.f, 1.f, 4.f, 1.f, 6.f, 4.f, 3.5f, 4.f};  // (lot 2412 moteurs 2) + RESONA  // (lot 1412) + ONDE (its +-1 near the others volts; the strike matches it)  // (lot 0312 croise) + LYRA  // (lot 0312) + CHAOS (-1.5 dB of RING)  // (v1-rosee) + DPO BIA RING EXT  // (r3) ADDITIVE, REED: near the others (REED 2.2: +4.3 dB at 3 on voice 5)  // FM -0.5, FORMANT -7.3, 808 -7.2, SINE -2.1, PPG -1.8 dB at 1
		return kind >= 0 && kind < OS_COUNT ? kGain[kind] : 1.f;
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		fm.setSampleRate(sr);
		formant.setSampleRate(sr);
		drum.setSampleRate(sr);
		sine.setSampleRate(sr);
		wave.setSampleRate(sr);
		saw.setSampleRate(sr);
		cz.setSampleRate(sr);
		sync.setSampleRate(sr);
		noise.sr = sr;
		additive.setSampleRate(sr);
		reed.setSampleRate(sr);
		dpo.setSampleRate(sr);  // (v1-rosee)
		bia.setSampleRate(sr);
		ring.setSampleRate(sr);
		chaos.setSampleRate(sr);  // (lot 0312)
		ondeOsc.setSampleRate(sr);  // (lot 1412)
		resona.setSampleRate(sr);  // (lot 2412 moteurs 2)
	}
	/// (v1-rosee) DPO's B against A, from Ratio: 1/4, 1/2, 1, 3/2, 2, 3, 4, 5 (octaves).
	static float dpoRatioOct(float ratio) {
		static const float kOct[8] = {-2.f, -1.f, 0.f, 0.5849625f, 1.f, 1.5849625f, 2.f, 2.3219281f};
		int i = static_cast<int>(srcClamp(ratio, 0.f, 1.f) * 8.f);
		return kOct[i < 0 ? 0 : (i > 7 ? 7 : i)];
	}
	/// (v1-rosee) BIA's mode from Ratio: SKIN, LIQUID, METAL.
	static int biaModeOf(float ratio) {
		int i = static_cast<int>(srcClamp(ratio, 0.f, 1.f) * 3.f);
		return i < 0 ? 0 : (i > 2 ? 2 : i);
	}
	/// A strike with source `s.kind` (never the 259).
	void start(const SourceSet& s) {
		bool changed = s.kind != set.kind;
		set = s;
		gateLow = 1;
		phaseReset = true;
		switch (s.kind) {
			case OS_FM: {
				float index = srcClamp(s.index + 0.5f * (s.timbre - 0.25f), 0.f, 1.f);
				fm.build(srcClamp(s.ratio, 0.f, 1.f), index, srcClamp(s.order, 0.f, 1.f), srcClamp(1.f - s.symmetry, 0.f, 1.f), true);
				break;
			}
			case OS_808:
				if (changed)
					drum.reset();
				drum.strike(srcClamp(s.vel, 0.05f, 1.f));
				break;
			case OS_SINE: sine.start(true); break;
			case OS_WAVE: wave.start(true); break;
			case OS_SUPERSAW:
				if (changed)
					saw.reset();
				saw.start(true);
				break;
			case OS_CZ: cz.start(true); break;
			case OS_SYNC: sync.start(true); break;
			case OS_NOISE:
				if (changed)
					noise.reset();
				break;
			case OS_FORMANT:
				if (changed)
					formant.reset();
				break;
			case OS_ADDITIVE: {  // (réanalyse 3)
				float hz = racine::kC4 * std::exp2(s.semis / 12.f);
				additive.start(hz, srcClamp(s.timbre, 0.f, 1.f), srcClamp(s.ratio, 0.f, 1.f), srcClamp(s.index, 0.f, 1.f),
				               srcClamp(s.symmetry, 0.f, 1.f));
				break;
			}
			case OS_REED: {
				float hz = racine::kC4 * std::exp2(s.semis / 12.f);
				reed.start(hz, srcClamp(s.ratio, 0.f, 1.f), srcClamp(s.timbre, 0.f, 1.f), srcClamp(s.index, 0.f, 1.f), srcClamp(s.symmetry, 0.f, 1.f),
				           srcClamp(s.vel, 0.f, 1.f));
				break;
			}
			case OS_DPO:  // (v1-rosee)
				if (changed)
					dpo.reset();
				dpo.p.bCoarse = dpoRatioOct(s.ratio);
				dpo.strike(srcClamp(s.vel, 0.f, 1.f));
				break;
			case OS_BIA:
				if (changed)
					bia.reset();
				biaC = bia.controls(s.semis / 12.f, s.timbre, 1.f - srcClamp(s.symmetry, 0.f, 1.f), s.order, s.vel, 0.f, srcClamp(s.index, 0.f, 1.f), biaModeOf(s.ratio));
				bia.strike(biaC);
				break;
			case OS_RING: {
				float hz = racine::kC4 * std::exp2(s.semis / 12.f);
				if (changed)
					ring.reset();
				ring.start(hz, s.ratio, s.timbre, s.index, s.order, s.symmetry);
				break;
			}
			case OS_CHAOS:  // (lot 0312)
				if (changed)
					chaos.reset();
				chaos.start(s.ratio, s.timbre, s.index, s.symmetry);
				break;
			case OS_ONDE:  // (lot 1412)
				if (changed)
					ondeOsc.reset();
				break;
			case OS_RESONA:  // (lot 2412 moteurs 2)
				if (changed)
					resona.reset();
				resona.start(s.vel);
				break;
			default: break;
		}
	}
	/// One sample of the source of the newest strike, in volts (about +-5 V).
	float process() {
		bool g = gateLow > 0 ? false : true;
		if (gateLow > 0)
			gateLow--;
		float pitch = penvOct == 0.f ? set.semis / 12.f : set.semis / 12.f + penvOct;  // (lot1512 sounddesign) + P ENV
		float hz = racine::kC4 * core::fast::exp2(pitch);  // (r4 perf) < 0.001 cent
		float y = 0.f;
		switch (set.kind) {
			case OS_FM: y = fm.process(pitch, g, set.vel); break;
			case OS_FORMANT:
				y = formant.process(pitch, true, srcClamp(set.timbre, 0.f, 1.f), srcClamp(set.symmetry, 0.f, 1.f), phaseReset);
				break;
			case OS_808: {
				float ring = 0.05f * std::exp2(srcClamp(set.order, 0.f, 1.f) * 5.f);
				y = drum.process(hz, ring, srcClamp(set.index, 0.f, 1.f), srcClamp(set.timbre, 0.f, 1.f));
				break;
			}
			case OS_SINE: y = sine.process(hz, srcClamp(set.timbre, 0.f, 1.f), srcClamp(set.index, 0.f, 1.f)); break;
			case OS_WAVE: y = wave.process(hz, srcClamp(set.timbre, 0.f, 1.f), srcClamp(set.ratio, 0.f, 1.f)); break;
			case OS_SUPERSAW: y = saw.process(hz, srcClamp(set.timbre, 0.f, 1.f), srcClamp(set.index, 0.f, 1.f)); break;  // (r1)
			case OS_CZ: y = cz.process(hz, srcClamp(set.timbre, 0.f, 1.f), srcClamp(set.ratio, 0.f, 1.f)); break;
			case OS_SYNC: {  // two octaves of sync at most, tamed above 8 x the note (its edges)
				float raw = sync.process(hz, 0.67f * srcClamp(set.timbre, 0.f, 1.f), srcClamp(set.index, 0.f, 1.f));
				float a = 1.f - std::exp(-6.2831853f * srcClamp(8.f * hz, 200.f, 0.4f * sampleRate) / sampleRate);
				syncTame += (raw - syncTame) * a;
				y = syncTame;
				break;
			}
			case OS_NOISE: y = noise.process(hz, srcClamp(set.timbre, 0.f, 1.f), srcClamp(set.index, 0.f, 1.f)); break;
			case OS_ADDITIVE: y = additive.process(); break;  // (réanalyse 3)
			case OS_REED: y = reed.process(); break;
			case OS_DPO:  // (v1-rosee)
				// FOLD is also how much of A goes into the folder: at 0 the DPO is
				// silent between strikes (the level match then gave up at x16). Timbre
				// 0..1 = FOLD 0.2..1.
				y = dpo.process(pitch, 0.2f + 0.8f * srcClamp(set.timbre, 0.f, 1.f), 0.5f * srcClamp(set.index, 0.f, 1.f), 1.f - 0.5f * srcClamp(set.symmetry, 0.f, 1.f), 0.f,
				                2.f * srcClamp(set.order, 0.f, 1.f) - 1.f);
				break;
			case OS_BIA: y = bia.process(biaC); break;
			case OS_RING: y = ring.process(); break;
			case OS_EXT: y = ext * srcClamp(set.symmetry, 0.f, 1.f); break;
			case OS_CHAOS: y = chaos.process(hz); break;  // (lot 0312)
			case OS_LYRA: y = lyra; break;  // (LOT0312)
			case OS_RESONA:  // (lot 2412 moteurs 2)
				y = resona.process(hz, set.ratio, srcClamp(set.timbre, 0.f, 1.f), srcClamp(set.index, 0.f, 1.f), srcClamp(set.symmetry, 0.f, 1.f), srcClamp(set.order, 0.f, 1.f));
				break;
			// (lot 1412) ONDE: Timbre the position, Ratio the table, Mod Indx the
			// fold, Symmetry its symmetry, Order the unison's detune (under 0.5: one voice).
			case OS_ONDE:
				y = ondeOsc.process(hz, srcClamp(set.timbre, 0.f, 1.f), srcClamp(set.ratio, 0.f, 1.f), srcClamp(set.index, 0.f, 1.f),
				                 srcClamp(set.symmetry, 0.f, 1.f), srcClamp(2.f * set.order - 1.f, 0.f, 1.f));
				break;
			default: break;
		}
		phaseReset = false;
		if (!std::isfinite(y))
			y = 0.f;
		return y * gainOf(set.kind);
	}
};

}  // namespace rosee
