#pragma once
// The dynamics of the house (2026-11-05, sound batch): one GLUE (a bus
// compressor), one DUCK (the dip under a kick, or under any key), one GATE (a
// noise gate with a threshold), and the soft saturation the console and the
// master bus colour with. Written once here, used by the console's strips
// (machines/clairiere/Strip.hpp), Core's master bus, the insert's COMP
// (core/Insert.hpp), FORET's tracks and RACINE.
// Pure C++17, no Rack, nothing allocated (tests/test_son_core.cpp, tests/test_final_socle_son.cpp).
//
// Levels: the detector reads volts against the nominal level of a machine,
// 5 V = 0 dB (Core's channels and the machines' outputs), so a threshold of
// -12 dB is 1.26 V of peak.
//
//   GLUE   feed-forward, stereo-linked peak detector (optionally through a
//          side-chain high-pass, so that a kick does not pump it), a soft
//          knee, attack and release on the gain (or AUTO: a release that
//          lengthens with the program, as the SSL's), make-up, dry / wet MIX.
//   DUCK   a key 0..1 (FORET's kick envelope on core::SidechainBus, or the
//          level of an audio key: duckKey()) goes through ATTACK, HOLD and
//          RELEASE; the gain is 1 - DEPTH * curve(key). CURVE 0 = linear,
//          1 = the dip held longer and released faster at the end. (lot22)
//          DEPTH is the knob: its law and the edge of the dip, DuckLaw.hpp.
//   GATE   opens over THRESHOLD (and closes 4 dB below it: no chatter),
//          ATTACK to open, HOLD, RELEASE down to RANGE (-80 dB = shut).
//          THRESHOLD at its bottom (-80 dB) = off: the sample goes through.
//   Sat    a cubic soft clip (x - x^3/3, flat past 1: a cheap tanh) with an
//          offset (even harmonics), first-order antiderivative anti-aliasing
//          (ADAA): no oversampling, half a sample of delay.
//
// Each piece has a settings struct (a plain struct: Undo copies it, a patch
// saves it as numbers with pack / unpack) and a macro: the one-knob controls
// of the machines write those settings, so the knob keeps its sound and the
// detail can still be changed by hand.
#include "DuckLaw.hpp"
#include <cmath>
#include <cstdint>

namespace core {
namespace dyn {

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float dbToGain(float db) { return std::pow(10.f, db / 20.f); }
inline float gainToDb(float g) { return 20.f * std::log10(g > 1e-9f ? g : 1e-9f); }
/// A one-pole smoothing coefficient for `ms` milliseconds (0 = at once).
inline float coef(float ms, float sr) { return ms <= 0.f ? 1.f : 1.f - std::exp(-1.f / (ms * 0.001f * sr)); }
constexpr float kNominalVolts = 5.f;  // 0 dB of the detectors

/// A second-order high-pass (the side-chain filter), on the detector only.
struct HighPass {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float z1[2] = {}, z2[2] = {};
	float hz = -1.f;
	void set(float f, float sr) {
		if (f == hz)
			return;
		hz = f;
		if (!(f > 0.f)) {
			b0 = 1.f;
			b1 = b2 = a1 = a2 = 0.f;
			return;
		}
		float w = 2.f * 3.14159265f * clampf(f, 10.f, 0.45f * sr) / sr;
		float cw = std::cos(w), alpha = std::sin(w) / (2.f * 0.7071f);
		float a0 = 1.f + alpha;
		b0 = (1.f + cw) * 0.5f / a0;
		b1 = -(1.f + cw) / a0;
		b2 = b0;
		a1 = -2.f * cw / a0;
		a2 = (1.f - alpha) / a0;
	}
	float process(int c, float x) {
		if (b1 == 0.f && a1 == 0.f)
			return x;
		float y = b0 * x + z1[c];
		z1[c] = b1 * x - a1 * y + z2[c];
		z2[c] = b2 * x - a2 * y;
		return y;
	}
	void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0.f; }
};

// --- GLUE --------------------------------------------------------------------------------
struct GlueSet {
	float thresholdDb = -12.f;  // -40 .. 0
	float ratio = 4.f;          // 1 .. 20
	float attackMs = 10.f;      // 0.1 .. 100
	float releaseMs = 150.f;    // 20 .. 1500
	float autoRelease = 0.f;    // 1 = AUTO (program dependent)
	float kneeDb = 6.f;         // 0 (hard) .. 18
	float scHpHz = 0.f;         // 0 = off, else 20 .. 300
	float makeupDb = 0.f;       // 0 .. 24
	float mix = 1.f;            // 0 dry .. 1 wet
};

/// Gain reduction in dB (<= 0) of the static curve at `levelDb`.
inline float glueCurve(const GlueSet& s, float levelDb) {
	float over = levelDb - s.thresholdDb;
	float slope = 1.f / (s.ratio < 1.f ? 1.f : s.ratio) - 1.f;  // <= 0
	float k = s.kneeDb < 0.f ? 0.f : s.kneeDb;
	if (k > 0.f && 2.f * over > -k && 2.f * over < k) {
		float t = over + 0.5f * k;
		return slope * t * t / (2.f * k);
	}
	return over <= 0.f ? 0.f : slope * over;
}

struct Glue {
	float sr = 48000.f;
	HighPass hp;
	float grDb = 0.f;       // the gain reduction now, dB (<= 0)
	float slowDb = 0.f;     // AUTO: how long it has been squeezing
	float reductionDb = 0.f;  // for a display (positive)
	float cAtt = 0.f, cRel = 0.f, cSlow = 0.f, attFor = -1.f, relFor = -1.f;
	float makeupFor = 1e9f, makeup = 1.f;
	float grFor = 0.f, grGain = 1.f;  // (lot 0812E voix) dbToGain(grDb), kept while grDb stands (0 dB under the threshold)

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		attFor = relFor = -1.f;
		hp.hz = -1.f;
		cSlow = coef(400.f, sr);
		reset();
	}
	void reset() {
		grDb = slowDb = reductionDb = 0.f;
		hp.reset();
	}
	/// The gain (make-up included) for a key: `kl`, `kr` the detector's input
	/// (the signal itself, or a side-chain).
	float gain(const GlueSet& s, float kl, float kr) {
		hp.set(s.scHpHz, sr);
		float a = std::fabs(hp.process(0, kl)), b = std::fabs(hp.process(1, kr));
		float peak = (a > b ? a : b) / kNominalVolts;
		float target = glueCurve(s, gainToDb(peak));
		if (s.attackMs != attFor) {
			attFor = s.attackMs;
			cAtt = coef(clampf(s.attackMs, 0.05f, 500.f), sr);
		}
		if (s.releaseMs != relFor) {
			relFor = s.releaseMs;
			cRel = coef(clampf(s.releaseMs, 5.f, 5000.f), sr);
		}
		float cr = cRel;
		if (s.autoRelease > 0.5f) {
			// AUTO: short after a transient, long under a sustained squeeze.
			slowDb += cSlow * (grDb - slowDb);
			float held = clampf(-slowDb / 6.f, 0.f, 1.f);
			cr = coef(60.f + 1140.f * held, sr);
		}
		grDb += (target < grDb ? cAtt : cr) * (target - grDb);
		if (grDb > 0.f)
			grDb = 0.f;
		reductionDb = -grDb;
		if (s.makeupDb != makeupFor) {
			makeupFor = s.makeupDb;
			makeup = dbToGain(clampf(s.makeupDb, -24.f, 36.f));
		}
		if (grDb != grFor) {  // (lot 0812E voix)
			grFor = grDb;
			grGain = dbToGain(grDb);
		}
		return grGain * makeup;
	}
	/// One stereo sample, the signal its own key.
	void process(const GlueSet& s, float& l, float& r) { processKeyed(s, l, r, l, r); }
	void processKeyed(const GlueSet& s, float& l, float& r, float kl, float kr) {
		float g = gain(s, kl, kr);
		float m = clampf(s.mix, 0.f, 1.f);
		float k = 1.f + m * (g - 1.f);
		l *= k;
		r *= k;
	}
};

/// The one-knob GLUE of FORET (Fx.hpp, before 2026-11-05): `a` 0..1 sets the
/// threshold 0 .. -20 dB, the ratio 1 / (1 - 0.75 a) (1 .. 4) and a make-up up to +5.4 dB; hard
/// knee, 5 ms / 150 ms, no side-chain filter.
inline GlueSet glueMacroForet(float a) {
	a = clampf(a, 0.f, 1.f);
	GlueSet s;
	s.thresholdDb = -20.f * a;
	s.ratio = 1.f / (1.f - 0.75f * a);  // the old law: 1:1 .. 4:1
	s.makeupDb = 5.4f * a;
	s.attackMs = 5.f;
	s.releaseMs = 150.f;
	s.kneeDb = 0.f;
	s.scHpHz = 0.f;
	s.mix = 1.f;
	return s;
}

// --- DUCK --------------------------------------------------------------------------------
enum DuckSource : uint8_t { DUCK_KICK, DUCK_SCIN, DUCK_SOURCES };
struct DuckSet {
	float depth = 0.f;       // 0 .. 1, the knob (DuckLaw.hpp: 1 = -24 dB)
	float attackMs = 1.f;    // 0 .. 50
	float holdMs = 0.f;      // 0 .. 500
	float releaseMs = 150.f; // 10 .. 2000
	float curve = 0.f;       // 0 linear .. 1 held
	float source = 0.f;      // what keys it (the machine's list; 0 = FORET's kick)
};

struct Duck {
	float sr = 48000.f;
	float env = 0.f, held = 0.f, aim = 0.f;
	float cAtt = 1.f, cRel = 0.f, attFor = -1.f, relFor = -1.f;
	float gainNow = 1.f;
	float lastKey = 0.f;  // (2026-11-12) the key at the sample before (HOLD: only a rising key is a peak)
	DuckGain law;         // (lot22)

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		attFor = relFor = -1.f;
		reset();
	}
	void reset() {
		env = held = aim = lastKey = 0.f;
		gainNow = 1.f;
		law.reset();
	}
	/// True when it does nothing (no depth, the dip over).
	bool idle(const DuckSet& s) const { return s.depth <= 0.f && gainNow >= 1.f; }
	/// The gain for a key 0..1, one sample.
	float process(const DuckSet& s, float key) {
		key = clampf(key, 0.f, 1.f);
		if (s.attackMs != attFor) {
			attFor = s.attackMs;
			cAtt = coef(clampf(s.attackMs, 0.f, 500.f), sr);
		}
		if (s.releaseMs != relFor) {
			relFor = s.releaseMs;
			cRel = coef(clampf(s.releaseMs, 1.f, 5000.f), sr);
		}
		// A rising key sets the peak to reach; ATTACK goes up to it, then the
		// envelope HOLDs and RELEASEs (it does not follow the key's own decay).
		// (2026-11-12) With a HOLD, only a key that rises sets a peak: a key that
		// falls slowly (the bus) left an old value of itself as the peak, the
		// release met it again, attacked back up and held once more (a hold
		// doubled, then a fall in steps of one hold each). HOLD 0: as before,
		// sample for sample.
		bool rising = key > lastKey;
		lastKey = key;
		if (key > aim && (rising || s.holdMs <= 0.f))
			aim = key;
		if (aim > env + 1e-6f) {
			env += cAtt * (aim - env);
			if (env >= aim - 1e-4f || cAtt >= 1.f)
				aim = 0.f;  // reached: from now on, hold then release
			held = clampf(s.holdMs, 0.f, 2000.f) * 0.001f * sr;
		}
		else if (key >= env) {
			env = key;
			aim = 0.f;
			held = clampf(s.holdMs, 0.f, 2000.f) * 0.001f * sr;
		}
		else if (held > 0.f)
			held -= 1.f;
		else
			env += cRel * (key - env);
		if (env < 1e-6f)
			env = 0.f;
		float c = clampf(s.curve, 0.f, 1.f);
		// Curve: the envelope bent towards 1 (the dip stays down longer).
		float e = c > 0.f && env > 0.f ? 1.f - std::pow(1.f - env, 1.f + 3.f * c) : env;  // (r4 perf) env 0: 0, without the call
		gainNow = law.of(clampf(s.depth, 0.f, 1.f), e, sr);
		return gainNow;
	}
};

/// An audio key for DUCK (another channel, SC IN): its peak, 0..1 (5 V = 1),
/// rising at once, (lot22) held for half a turn of 40 Hz, then falling in 10 ms:
/// without the hold a kick at 50 Hz shook what it ducked a hundred times a second.
struct KeyFollower {
	float v = 0.f, c = 0.002f;
	int hold = 600, left = 0;
	void setSampleRate(float sr) {
		sr = sr > 1000.f ? sr : 48000.f;
		c = coef(10.f, sr);
		hold = static_cast<int>(0.0125f * sr);
	}
	float process(float l, float r) {
		float a = std::fabs(l) > std::fabs(r) ? std::fabs(l) : std::fabs(r);
		a /= kNominalVolts;
		if (a >= v) {
			v = a;
			left = hold;
		}
		else if (left > 0)
			left--;
		else
			v += c * (a - v);
		return v > 1.f ? 1.f : v;
	}
};

// --- GATE --------------------------------------------------------------------------------
constexpr float kGateOffDb = -80.f;
struct GateSet {
	float thresholdDb = kGateOffDb;  // -80 = off .. 0
	float attackMs = 0.5f;           // 0.05 .. 50
	float holdMs = 30.f;             // 0 .. 500
	float releaseMs = 120.f;         // 5 .. 2000
	float rangeDb = -80.f;           // -80 (shut) .. 0
	bool on() const { return thresholdDb > kGateOffDb + 0.01f; }
};

struct Gate {
	float sr = 48000.f;
	float g = 1.f, held = 0.f, det = 0.f, cDet = 0.f, cOff = 0.f;
	bool open = true;
	// The settings' coefficients, worked out when they move.
	float thrFor = 1e9f, onLin = 0.f, offLin = 0.f, rangeFor = 1e9f, floorLin = 0.f;
	float attFor = -1.f, relFor = -1.f, cAtt = 1.f, cRel = 0.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		cDet = coef(5.f, sr);
		cOff = coef(5.f, sr);
		attFor = relFor = -1.f;
		reset();
	}
	void reset() {
		g = 1.f;
		held = 0.f;
		det = 0.f;
		open = true;
	}
	bool idle(const GateSet& s) const { return !s.on() && g >= 1.f; }
	/// The gain for the key (`kl`, `kr`: usually the signal), one sample.
	float gain(const GateSet& s, float kl, float kr) {
		float a = std::fabs(kl) > std::fabs(kr) ? std::fabs(kl) : std::fabs(kr);
		det = a > det ? a : det + cDet * (a - det);
		if (!s.on()) {
			g += cOff * (1.f - g);
			if (g > 0.9999f)
				g = 1.f;
			return g;
		}
		if (s.thresholdDb != thrFor) {
			thrFor = s.thresholdDb;
			onLin = kNominalVolts * dbToGain(s.thresholdDb);
			offLin = kNominalVolts * dbToGain(s.thresholdDb - 4.f);
		}
		if (s.rangeDb != rangeFor) {
			rangeFor = s.rangeDb;
			floorLin = s.rangeDb <= -79.9f ? 0.f : dbToGain(clampf(s.rangeDb, -80.f, 0.f));
		}
		if (s.attackMs != attFor) {
			attFor = s.attackMs;
			cAtt = coef(clampf(s.attackMs, 0.02f, 200.f), sr);
		}
		if (s.releaseMs != relFor) {
			relFor = s.releaseMs;
			cRel = coef(clampf(s.releaseMs, 1.f, 5000.f), sr);
		}
		if (det >= onLin) {
			open = true;
			held = clampf(s.holdMs, 0.f, 2000.f) * 0.001f * sr;
		}
		else if (det < offLin) {
			if (held > 0.f)
				held -= 1.f;
			else
				open = false;
		}
		float target = open ? 1.f : floorLin;
		g += (open ? cAtt : cRel) * (target - g);
		return g;
	}
	void process(const GateSet& s, float& l, float& r) {
		float k = gain(s, l, r);
		l *= k;
		r *= k;
	}
};

// --- the soft saturation (ADAA) -------------------------------------------------------------
/// The clip: x - x^3/3 inside [-1, 1], +-2/3 outside; and its antiderivative.
inline double clipCubic(double x) {
	if (x >= 1.0)
		return 2.0 / 3.0;
	if (x <= -1.0)
		return -2.0 / 3.0;
	return x - x * x * x / 3.0;
}
inline double clipCubicF(double x) {
	double a = std::fabs(x);
	if (a >= 1.0)
		return 2.0 / 3.0 * a - 0.25;
	double x2 = x * x;
	return 0.5 * x2 - x2 * x2 / 12.0;
}
/// clip(x + b) - clip(b) with first-order ADAA. `drive` scales the input and
/// the output back (0.05 is all but clean on a 5 V signal, 0.3 is warm).
struct Sat {
	double x1 = 0.0, f1 = 0.0;
	void reset() { x1 = f1 = 0.0; }
	float process(float in, float drive, float bias) {
		double d = drive > 1e-4f ? drive : 1e-4;
		double b = bias;
		double x = static_cast<double>(in) * d + b;
		double Fx = clipCubicF(x);
		double dx = x - x1;
		double y = std::fabs(dx) < 1e-6 ? clipCubic(0.5 * (x + x1)) : (Fx - f1) / dx;
		x1 = x;
		f1 = Fx;
		return static_cast<float>((y - clipCubic(b)) / d);
	}
};

}  // namespace dyn
}  // namespace core
