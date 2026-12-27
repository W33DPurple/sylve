#pragma once
// RACINE (lot v2 moteurs, 2026-11-23): three source families after BASS GTR.
// Pure C++17, nothing allocated after the constructor, nothing locked.
//
//   VIRUS     the oscillator section of the Virus B replica (virus/Osc.hpp,
//             unchanged): oscillator 1 and 2 with their SHAPE (wave .. saw ..
//             pulse), oscillator 2 a few cents up (or SEMI 2 away), synced to 1
//             or frequency-modulated by it, and the PUNCH of the Virus's
//             amplifier (twice the level at the very start of a note, 12 ms):
//             the psytrance bass of reference (full-on, goa, prog, dark).
//             TONE 1 Shape (0 the wave, 0.5 the sawtooth, 1 the pulse),
//             TONE 2 Osc 2 (its level). FAM INIT: the SEM's state-variable
//             filter, the nearest of RACINE's to the Virus's own.
//   WASP      the two CMOS oscillators of the Wasp replica (wasp/Voice.hpp:
//             its Generator, the sawtooth of an LM3900 charging a capacitor,
//             clipped at the top on the low notes, and the 5 V logic pulse
//             (FAM INIT: the pulse, its WIDTH at 0.3);
//             its note dividers, out of tune by up to 4.4 cents as the real
//             one is; its 18-stage noise register). They were only a filter
//             in RACINE until now. TONE 1 Pitch 2 (oscillator 2's PITCH knob:
//             the period from twice oscillator 1's to two semitones above it,
//             in a straight line as the 555 does), TONE 2 Osc 2 (its level).
//             FAM INIT: the Wasp's own CMOS filter (WASP).
//   KICKBASS  a kick drum tuned to the note and played as a bass (hard techno,
//             hardcore, hardstyle, rumble): FORET's HARDTAIL (its punch, a
//             sine falling from PUNCH times the note in SWEEP ms, the drive
//             coming in on the tail only), the tail held on the note while the
//             gate is up, and the RUMBLE: the tail fed to four combs (a small
//             room), distorted, low-passed (Rmb Cut) and ducked by each new
//             hit, so that it rolls between the notes. TONE 1 Punch, TONE 2
//             Rumble (its level).
// Figures marked (est.) are judgement.
#include "../../core/FastMath.hpp"  // KeptExp2
#include "../virus/Osc.hpp"
#include "../wasp/Voice.hpp"

#include <cmath>
#include <cstdint>
#include <vector>

namespace racine {

namespace rf {
inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
/// A one-pole high-pass (the DC of a unipolar oscillator, of a distortion).
struct HighPass {
	float x1 = 0.f, y1 = 0.f, k = 0.999f;
	void setup(float hz, float sr) { k = 1.f - 2.f * 3.14159265f * hz / sr; }
	void reset() { x1 = y1 = 0.f; }
	float process(float x) {
		float y = x - x1 + k * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};
/// A one-pole low-pass.
struct LowPass {
	float y = 0.f, a = 1.f;
	void setup(float hz, float sr) { a = 1.f - std::exp(-2.f * 3.14159265f * std::fmin(hz, 0.45f * sr) / sr); }
	void reset() { y = 0.f; }
	float process(float x) { return y += a * (x - y); }
};
/// sin(2 pi x) for x in [0, 1), a parabola refined (error under 0.1 %).
inline float sin01(float x) {
	float t = x < 0.5f ? x : x - 0.5f;  // 0..0.5: one half
	float p = 16.f * t * (0.5f - t);    // 0..1
	float y = p * (0.775f + 0.225f * p);
	return x < 0.5f ? y : -y;
}
}  // namespace rf

// --- VIRUS -------------------------------------------------------------------------------
/// The names of the Virus's wave selector as the replica offers them (Osc.hpp:
/// the sine and the triangle are the Virus's, the six others its own).
constexpr const char* kVirusWaveSteps = "SINE|TRI|ORGAN|HOLLOW|FORMANT|FIFTH|GLASS|SOFT";
struct VirusSource {
	virusb::Osc osc[2];
	virusb::OscShape shape[2];
	float dt = 1.f / 48000.f;
	float punch = 0.f, punchK = 0.998f;
	float shapeAt = -1.f;
	int waveAt = -1;
	VirusSource() {
		(void)virusb::waveTables();  // built here, never on the audio thread
		setSampleRate(48000.f);
		reset();
	}
	void setSampleRate(float sr) {
		dt = 1.f / sr;
		punchK = std::exp(-1.f / (virusb::kPunchTau * sr));
	}
	void reset() {
		osc[0].reset(0.f, true);
		osc[1].reset(0.37f, true);  // the two do not start as one
		punch = 0.f;
	}
	/// A new note: the PUNCH again; `fixed`: the phases from the top (the
	/// Virus's PHASE INIT: oscillator 1 at the top of its wave).
	void start(bool fixed) {
		if (fixed) {
			osc[0].reset(0.25f, false);
			osc[1].reset(0.25f, false);
		}
		punch = 1.f;
	}
	/// `hz` the note, `tone` SHAPE 0..1 (0.5 the sawtooth), `mix` the level of
	/// oscillator 2; `semi2` its semitones, `detune` 0..1 (up to 30 cents, the
	/// square of the knob), `sync`, `fm` 0..1 (FM AMOUNT, from oscillator 1's
	/// positive triangle), `punchAmt` 0..1, `wave` the wave of the left of SHAPE.
	core::fast::KeptExp2 inter2;  // (relecture) oscillator 2's interval
	float process(float hz, float tone, float mix, float semi2, float detune, bool sync, float fm, float punchAmt, int wave) {
		float sh = 127.f * rf::clamp01(tone);
		if (sh != shapeAt || wave != waveAt) {
			shapeAt = sh;
			waveAt = wave;
			shape[0].set(sh, 0.f, wave);
			shape[1].set(sh, 0.f, wave);
		}
		float dt1 = std::fmin(hz * dt, 0.45f);
		float o1 = osc[0].process(dt1, shape[0]);
		float y = o1;
		if (mix > 0.001f) {
			float cents = 30.f * detune * detune;
			float dt2 = dt1 * inter2(semi2 / 12.f + cents / 1200.f);
			if (fm > 0.001f)
				dt2 *= 1.f + virusb::fmDepth(127.f * fm) * 0.5f * (virusb::triAt(osc[0].phase) + 1.f);
			dt2 = std::fmin(dt2, 0.45f);
			float o2 = sync && osc[0].wrapped ? osc[1].processSync(dt2, shape[1], osc[0].wrapAlpha, virusb::kSyncPhase) : osc[1].process(dt2, shape[1]);
			y = (o1 + mix * o2) / (1.f + 0.6f * mix);
		}
		y *= 1.f + virusb::kPunchGain * punchAmt * punch;
		punch *= punchK;
		return 4.f * y;
	}
};

// --- WASP --------------------------------------------------------------------------------
struct WaspSource {
	wasp::Generator gen[2];
	wasp::NoiseRegister noise;
	rf::HighPass dc;
	float sr = 48000.f, dt = 1.f / 48000.f;
	float meanCoef = 0.001f;
	bool primed = false;
	WaspSource() {
		setSampleRate(48000.f);
		reset();
	}
	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
		dc.setup(8.f, rate);
		meanCoef = 1.f - std::exp(-1.f / (wasp::kPulseCouple * rate));  // C24 and R60, as the replica
	}
	void reset() {
		for (wasp::Generator& g : gen) {
			g.phase = 0.;
			g.saw = wasp::kNortonVolts;
			g.pulse = 0.f;
		}
		gen[1].phase = 0.37;
		noise.reset();
		dc.reset();
		primed = false;
	}
	void start(bool fixed) {
		if (fixed) {
			gen[0].phase = 0.;
			gen[1].phase = 0.;
		}
	}
	/// The replica's shape() for oscillator `g` at `hz`: the loop runs between
	/// 523 and 2093 Hz and its counter divides it down to the note; the key
	/// voltage, through the footage's resistor, charges the capacitor (est.:
	/// the counter's stages past 32' double the resistor, as the octaves).
	void shape(wasp::Generator& g, float hz, float pulseShift) {
		hz = std::fmax(hz, 4.f);
		int stages = 0;
		float loop = hz;
		while (loop < 0.5f * static_cast<float>(wasp::kMiddleHz) && stages < 12) {
			loop *= 2.f;
			stages++;
		}
		float volts = wasp::keyVolts(loop);
		float ohm = stages < wasp::kFootages ? wasp::kFootageOhm[stages]
		                                     : wasp::kFootageOhm[wasp::kFootages - 1] * static_cast<float>(1 << (stages - wasp::kFootages + 1));
		float amps = wasp::kMirrorGain * std::fmax(volts - wasp::kNortonVolts, 0.f) / ohm;
		g.step = std::fmin(hz * dt, 0.45f);
		g.rise = amps / (wasp::kSawCap * hz);
		g.held = std::fmin(wasp::kResetSeconds * hz, 0.5f);
		if (!primed)
			g.mean = g.cycleMean();
		g.mean += meanCoef * (g.cycleMean() - g.mean);
		float level = g.mean + pulseShift;
		g.pulseEnd = g.held + (level - wasp::kNortonVolts) / std::fmax(g.rise, 1e-3f);
		if (level >= g.top())
			g.pulseEnd = 2.f;
	}
	/// `hz` the note (the dividers' error already in it), `pitch2` oscillator
	/// 2's PITCH 0..1, `mix` its level; `wave1` SAW / PULSE, `wave2` SAW /
	/// SQUARE / OFF, `width` 0 (50 %) .. 1 (the narrowest), `foot2` -1 / 0 / +1
	/// octave, `noiseAmt` the noise register's level.
	/// (fm_wt) `fm`: the cycles alone go faster or slower by it (the shape, set by
	/// the note through the dividers' octaves, would jump from one to the next).
	float process(float hz, float pitch2, float mix, int wave1, int wave2, float width, int foot2, float noiseAmt, float fm = 1.f) {
		// PITCH: the period of oscillator 2 from twice oscillator 1's to two
		// semitones above it, in a straight line (Voice.hpp: the 555's discharge resistor).
		float period = 2.f + (0.8908987f - 2.f) * rf::clamp01(pitch2);
		float hz2 = hz / period * std::exp2(static_cast<float>(foot2));
		shape(gen[0], hz, 0.92f * rf::clamp01(width));
		shape(gen[1], hz2, 0.f);
		gen[1].pulseEnd = 0.5f;  // its "square" is its divider's output: half the cycle
		primed = true;
		if (fm != 1.f) {
			gen[0].step = std::fmin(gen[0].step * fm, 0.45f);
			gen[1].step = std::fmin(gen[1].step * fm, 0.45f);
		}
		gen[0].process();
		float v1 = wave1 == 1 ? gen[0].pulse : gen[0].saw;
		float g1 = wave1 == 1 ? 1.f / 300e3f : 1.f / 150e3f;
		float v2 = 0.f, g2 = 0.f;
		if (wave2 != 2 && mix > 0.001f) {
			gen[1].process();
			v2 = wave2 == 1 ? gen[1].pulse : gen[1].saw;
			g2 = (wave2 == 1 ? 1.f / 300e3f : 1.f / 150e3f) * mix;
		}
		float vn = 0.f, gn = 0.f;
		if (noiseAmt > 0.001f) {
			noise.process(dt);
			vn = noise.out() ? wasp::kLogicHigh : 0.f;
			gn = noiseAmt / 330e3f;
		}
		// The mixing node, then C10 (here a high-pass) into the filter.
		float node = (v1 * g1 + v2 * g2 + vn * gn) / (1.f / 150e3f);
		return 1.6f * dc.process(node);
	}
};

// --- KICKBASS ----------------------------------------------------------------------------
struct KickBassSource {
	static constexpr int kCombs = 4;
	static constexpr int kCombLen = 8192;  // 85 ms at 96 kHz: the room's longest at its largest
	float sr = 48000.f, dt = 1.f / 48000.f;
	double ph = 0.;
	float t = 10.f;          // seconds since the strike
	float sweep = 0.f;       // the punch's fall, 1 .. 0
	float click = 0.f, clickK = 0.99f;
	float vel = 1.f;
	uint32_t seed = 0x6B1Cu;
	rf::LowPass tailLp, clickLp;
	// The rumble.
	std::vector<float> comb;  // kCombs lines of kCombLen, made by the constructor (as BASS GTR's string)
	float combDamp[kCombs] = {};
	int at = 0;
	rf::LowPass rmb1, rmb2;
	rf::HighPass rmbHp;
	float roomAt = -1.f, cutAt = -1.f, sweepAt = -1.f, sweepK = 0.99f;
	int len[kCombs] = {1, 1, 1, 1};
	float fb[kCombs] = {};
	float duck = 1.f, duckK = 0.999f;
	float dAt = -1.f, dNorm = 1.f;  // the tail's drive and 1 / tanh of it, as last computed
	KickBassSource() : comb(static_cast<size_t>(kCombs) * kCombLen, 0.f) {
		setSampleRate(48000.f);
		reset();
	}
	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
		tailLp.setup(6000.f, rate);
		clickLp.setup(5000.f, rate);
		clickK = std::exp(-1.f / (0.0015f * rate));
		duckK = std::exp(-1.f / (0.05f * rate));
		rmbHp.setup(25.f, rate);
		roomAt = cutAt = sweepAt = -1.f;
	}
	void reset() {
		ph = 0.;
		t = 10.f;
		sweep = click = 0.f;
		tailLp.reset();
		clickLp.reset();
		for (float& v : comb)
			v = 0.f;
		for (float& d : combDamp)
			d = 0.f;
		at = 0;
		rmb1.reset();
		rmb2.reset();
		rmbHp.reset();
		duck = 1.f;
	}
	float noise() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(seed >> 8) * (2.f / 16777216.f) - 1.f;
	}
	/// A new note: the punch, the click, the rumble ducked.
	void strike(float accent, bool fixed) {
		t = 0.f;
		sweep = 1.f;
		vel = 0.6f + 0.4f * rf::clamp01(accent);
		click = vel;
		duck = 0.f;
		if (fixed)
			ph = 0.;
	}
	/// `hz` the note; `punch` TONE 1 (the punch starts 2 .. 12 times higher),
	/// `rumble` TONE 2; `drive` the tail's, `sweepMs` the punch's time, `clickAmt`,
	/// `room` 0..1, `rmbCut` Hz, `fall` semitones the tail falls in 150 ms.
	float process(float hz, float punch, float rumble, float drive, float sweepMs, float clickAmt, float room, float rmbCut, float fall) {
		if (sweepMs != sweepAt) {
			sweepAt = sweepMs;
			sweepK = std::exp(-1.f / (std::fmax(sweepMs, 1.f) * 0.001f * sr));
		}
		float p = 2.f * std::exp2(2.585f * rf::clamp01(punch));  // 2 .. 12
		float f = hz * (1.f + (p - 1.f) * sweep);
		if (fall > 0.f)
			f *= std::exp2(-fall / 12.f * std::fmin(1.f, t / 0.15f));
		sweep *= sweepK;
		ph += static_cast<double>(std::fmin(f * dt, 0.45f));
		if (ph >= 1.)
			ph -= std::floor(ph);
		float s = rf::sin01(static_cast<float>(ph));
		// The drive comes in on the tail, 20 .. 60 ms after the strike (HARDTAIL).
		float w = rf::clamp01((t - 0.02f) / 0.04f);
		w = w * w * (3.f - 2.f * w);
		float d = 1.f + 14.f * rf::clamp01(drive) * (0.7f + 0.3f * vel);
		if (d != dAt) {
			dAt = d;
			dNorm = 1.f / std::tanh(d);
		}
		float tail = std::tanh(d * s) * dNorm;
		float y = tailLp.process(s * (1.f - w) + 0.85f * tail * w);
		if (click > 1e-4f) {
			y += 0.8f * clickAmt * clickLp.process(noise()) * click;
			click *= clickK;
		}
		t += dt;
		// The rumble: four combs (a small room), the loop damped, distorted,
		// low-passed, ducked by the hit and coming back over 50 ms.
		if (rumble > 0.001f) {
			if (room != roomAt) {
				roomAt = room;
				static const float ms[kCombs] = {29.7f, 37.1f, 41.1f, 43.7f};
				float scale = 0.6f + 0.9f * rf::clamp01(room);
				float rt = 0.4f + 1.6f * rf::clamp01(room);  // RT60, seconds (est.)
				for (int i = 0; i < kCombs; i++) {
					len[i] = std::min(kCombLen - 1, std::max(1, static_cast<int>(ms[i] * scale * 0.001f * sr)));
					fb[i] = std::pow(10.f, -3.f * static_cast<float>(len[i]) / (rt * sr));
				}
			}
			if (rmbCut != cutAt) {
				cutAt = rmbCut;
				rmb1.setup(rmbCut, sr);
				rmb2.setup(rmbCut, sr);
			}
			float in = y * 0.25f, sum = 0.f;
			for (int i = 0; i < kCombs; i++) {
				int r = at - len[i];
				if (r < 0)
					r += kCombLen;
				float* line = comb.data() + static_cast<size_t>(i) * kCombLen;
				float o = line[r];
				combDamp[i] += 0.35f * (o - combDamp[i]);  // the walls take the top (est.: about 2.5 kHz)
				line[at] = in + fb[i] * combDamp[i];
				sum += o;
			}
			at = at + 1 >= kCombLen ? 0 : at + 1;
			float r = std::tanh(2.5f * sum);
			r = rmbHp.process(rmb2.process(rmb1.process(r)));
			duck = 1.f - (1.f - duck) * duckK;
			y += 1.4f * rumble * duck * r;
		}
		return 4.f * y;
	}
};

}  // namespace racine
