#pragma once
// CANOPÉE — what its acoustic keyboards and strings share (2026-11-18, lot
// SONS4, cordes): PIANO (Piano.hpp), PLUCK (Pluck.hpp) and MALLET (Mallet.hpp).
// Pure C++17, no Rack header; every buffer is made in a constructor (the UI
// thread), nothing after.
//
// The string (a digital waveguide, Karplus-Strong extended [JOS, "Physical
// Audio Signal Processing", Extended Karplus-Strong]): one delay line closed
// on itself through
//   - a one-pole lowpass, the losses that grow with frequency (a string's
//     high partials die first), set from two decay times: T60 at the
//     fundamental and T60 at a high frequency (TONE), solved exactly;
//   - up to four first-order allpasses of the same coefficient, the
//     dispersion of a stiff string: the high partials travel faster, so they
//     come out sharp (the stretched partials of a piano) [Van Duyne & Smith,
//     "A simplified approach to modeling dispersion caused by stiffness"];
//   - an allpass comb, optional: a point of the string that reflects part of
//     the wave (a bolt, a rubber: the prepared piano), inharmonic partials,
//     no energy added;
//   - a first-order allpass for the fraction of a sample (Thiran), solved at
//     the fundamental itself, so the note is in tune whatever the other
//     filters delay it by.
// The loop's phase delay at the fundamental is the sum of each stage's,
// computed in closed form; the integer delay is what is left. A gain below 1
// at every frequency: the loop cannot run away (the lowpass is 1 at DC at
// most, the allpasses are 1 everywhere, the gain is capped under 1).
//
// The sympathetic bank: open strings that ring along (comb filters with
// their loss in the loop), the piano's pedal down, the sitar's taraf strings
// on the scale of Core. A body: a few resonances (peaking biquads).
#include "VoiceMod.hpp"  // (parnote)
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace canopee {
namespace cordes {

constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = 6.2831853f;
/// Added to what feeds a recursive filter that keeps running in silence: the
/// state settles on it instead of sinking into denormals (slow on x86).
constexpr float kAntiDenormal = 1e-18f;

inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float noteHz(float note) { return 440.f * std::exp2((note - 69.f) / 12.f); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
/// A one-pole coefficient for a cutoff (Hz) at a rate.
inline float onePoleCoef(float hz, float sr) { return std::exp(-kTwoPi * hz / sr); }
/// tanh, rational, flat beyond +-3.
inline float softSat(float v) {
	v = v < -3.f ? -3.f : (v > 3.f ? 3.f : v);
	return v * (27.f + v * v) / (27.f + 9.f * v * v);
}
/// The output stage of the three: linear to 5 V, the crests rounded toward 8 V.
inline float outputStage(float x) {
	float a = std::fabs(x);
	if (a <= 5.f)
		return x;
	float y = 5.f + 3.f * softSat((a - 5.f) / 3.f);
	return x < 0.f ? -y : y;
}
/// A table read with a linear interpolation, `t` in 0..n-1.
inline float tableAt(const float* tab, int n, float t) {
	if (t <= 0.f)
		return tab[0];
	if (t >= static_cast<float>(n - 1))
		return tab[n - 1];
	int i = static_cast<int>(t);
	float f = t - static_cast<float>(i);
	return tab[i] + (tab[i + 1] - tab[i]) * f;
}

/// White noise, -1..1, no state but the seed.
struct Rng {
	uint32_t s = 0x2545F491u;
	float next() {
		s = s * 1664525u + 1013904223u;
		return static_cast<float>(static_cast<int32_t>(s)) * (1.f / 2147483648.f);
	}
};

// --- phase delays, in samples, at w = 2 pi f / sr ------------------------------------
/// y = (1 - c) x + c y1.
inline float onePoleDelay(float c, float w) { return std::atan2(c * std::sin(w), 1.f - c * std::cos(w)) / w; }
inline float onePoleGain(float c, float w) { return (1.f - c) / std::sqrt(1.f - 2.f * c * std::cos(w) + c * c); }
/// (a + z^-1) / (1 + a z^-1).
inline float allpassDelay(float a, float w) { return 1.f - 2.f * std::atan2(a * std::sin(w), 1.f + a * std::cos(w)) / w; }
/// The coefficient of that allpass whose phase delay at w is D.
inline float allpassFor(float d, float w) {
	float t = std::tan((1.f - d) * w * 0.5f), s = std::sin(w), c = std::cos(w);
	float a = t / (s - c * t);
	return clampf(a, -0.95f, 0.95f);
}
/// (r + z^-D) / (1 + r z^-D).
inline float combAllpassDelay(float r, int d, float w) {
	float dw = static_cast<float>(d) * w;
	return static_cast<float>(d) - 2.f * std::atan2(r * std::sin(dw), 1.f + r * std::cos(dw)) / w;
}
/// The one-pole coefficient whose gain at w is `g` (0 < g < 1): the lowpass
/// that loses exactly that much a period there.
inline float onePoleForGain(float g, float w) {
	if (g >= 0.99999f)
		return 0.f;
	float g2 = g * g, cw = std::cos(w);
	float b = 1.f - g2 * cw, a = 1.f - g2;
	float disc = b * b - a * a;
	if (disc < 0.f)
		disc = 0.f;
	float c = (b - std::sqrt(disc)) / a;
	return clampf(c, 0.f, 0.98f);
}

/// A delay line, its length a power of two, written then read back.
struct Line {
	std::vector<float> buf;
	int mask = 0, w = 0;
	void make(int size) {
		int n = 1;
		while (n < size)
			n <<= 1;
		buf.assign(static_cast<size_t>(n), 0.f);
		mask = n - 1;
		w = 0;
	}
	int size() const { return mask + 1; }
	void clear() {
		std::fill(buf.begin(), buf.end(), 0.f);
		w = 0;
	}
	void write(float v) {
		buf[static_cast<size_t>(w)] = v;
		w = (w + 1) & mask;
	}
	/// The sample written `d` writes ago (1 = the last one).
	float tap(int d) const { return buf[static_cast<size_t>((w - d) & mask)]; }
	/// The same with a fraction, linear (for the taps that move, not the loop).
	float tapf(float d) const {
		int i = static_cast<int>(d);
		float f = d - static_cast<float>(i);
		return tap(i) + (tap(i + 1) - tap(i)) * f;
	}
};

/// The stages of a string, its coefficients, its tuning.
struct StringTune {
	int n = 2;               // the integer delay
	float frac = 0.f;        // the Thiran's coefficient
	float lp = 0.f;          // the lowpass's coefficient
	float g = 0.99f;         // the loop gain (under 1)
	float disp = 0.f;        // the dispersion allpasses' coefficient
	int dispCount = 0;       // 0..4
	float prepR = 0.f;       // the allpass comb (prepared): its coefficient
	int prepD = 0;           //   and its delay, 0 = none
};

/// Tunes a string: the fundamental `f0` (Hz), T60 there and at `fh`, the
/// dispersion, the preparation; `maxN` the room of its line.
inline StringTune tuneString(float f0, float sr, float t60, float t60h, float fh, float disp, int dispCount, float prepR, float prepPos, int maxN,
                             int prepMax) {
	StringTune s;
	if (f0 < 10.f)
		f0 = 10.f;
	float w0 = kTwoPi * f0 / sr;
	if (w0 > 2.6f)
		w0 = 2.6f;
	float period = sr / f0;
	fh = clampf(fh, 1.5f * f0, 0.45f * sr);
	float wh = kTwoPi * fh / sr;
	// The losses: per period at fh, then the gain at f0 from its own T60.
	float gh = std::pow(10.f, -3.f / (t60h * f0));
	float g0 = std::pow(10.f, -3.f / (t60 * f0));
	if (gh > g0)
		gh = g0;
	// The lowpass loses gh / g0 more at fh than at f0 (its gain at f0 is close to 1).
	s.lp = onePoleForGain(gh / g0, wh);
	float lpg = onePoleGain(s.lp, w0);
	s.g = g0 / (lpg > 1e-3f ? lpg : 1e-3f);
	if (s.g > 0.99995f)
		s.g = 0.99995f;
	float budget = period - onePoleDelay(s.lp, w0) - 1.0f;  // room for the integer delay and the Thiran
	// The dispersion: fewer stages when the note is too short for them.
	s.disp = disp;
	s.dispCount = dispCount;
	while (s.dispCount > 0 && budget - static_cast<float>(s.dispCount) * allpassDelay(s.disp, w0) < 3.f)
		s.dispCount--;
	budget -= static_cast<float>(s.dispCount) * (s.dispCount > 0 ? allpassDelay(s.disp, w0) : 0.f);
	// The preparation: an allpass comb a share of what is left.
	s.prepR = 0.f;
	s.prepD = 0;
	if (prepR > 0.001f) {
		int d = static_cast<int>(clampf(prepPos, 0.05f, 0.5f) * budget);
		if (d >= 2 && d < prepMax) {
			float pd = combAllpassDelay(prepR, d, w0);
			if (budget - pd > 3.f) {
				s.prepR = prepR;
				s.prepD = d;
				budget -= pd;
			}
		}
	}
	// What is left: the integer delay and a Thiran fraction in 0.5 .. 1.5.
	float total = budget + 1.0f;  // the Thiran's share given back
	int n = static_cast<int>(std::floor(total - 0.5f));
	if (n < 1)
		n = 1;
	if (n > maxN - 2)
		n = maxN - 2;
	float d = total - static_cast<float>(n);
	s.n = n;
	s.frac = allpassFor(clampf(d, 0.1f, 1.9f), w0);
	return s;
}

/// A string ringing: the line and the states of its stages.
struct StringLoop {
	Line line, prep;
	StringTune t;
	float apX = 0.f, apY = 0.f;  // the Thiran
	float dX[4] = {}, dY[4] = {};
	float lpY = 0.f;
	float gain = 0.99f;          // the gain now (it glides to t.g, or to the damper's)
	float jaw = 0.f, jawEnv = 0.f, jawFall = 0.9995f;  // the sitar's bridge (0 = none)
	void make(int size, int prepSize) {
		line.make(size);
		prep.make(prepSize > 4 ? prepSize : 4);
	}
	void clear() {
		line.clear();
		prep.clear();
		apX = apY = lpY = jawEnv = 0.f;
		for (int k = 0; k < 4; k++)
			dX[k] = dY[k] = 0.f;
	}
	/// One sample: `in` goes into the loop; what comes round is returned.
	float step(float in, float g) {
		float x = line.tap(t.n);
		// Thiran (the fraction).
		float y = t.frac * x + apX - t.frac * apY;
		apX = x;
		apY = y;
		x = y;
		for (int k = 0; k < t.dispCount; k++) {
			y = t.disp * x + dX[k] - t.disp * dY[k];
			dX[k] = x;
			dY[k] = y;
			x = y;
		}
		if (t.prepD > 0) {
			// (r + z^-D) / (1 + r z^-D), direct form: v = x - r v[-D]; y = r v + v[-D].
			float vd = prep.tap(t.prepD);
			float v = x - t.prepR * vd;
			prep.write(v);
			x = t.prepR * v + vd;
		}
		lpY = (1.f - t.lp) * x + t.lp * lpY;
		x = lpY * g;
		if (jaw > 0.f) {
			// The jawari: the string grazes a curved bridge on one side. Under a
			// threshold that follows its own swing (so the buzz lasts the whole
			// note) the excursion is pressed back, never pushed out: the loop
			// only loses energy, and what it loses goes up into the partials.
			float a = std::fabs(x);
			jawEnv = a > jawEnv ? a : jawEnv * jawFall;
			float th = jawEnv * (1.f - 0.85f * jaw);
			if (x < -th)
				x = -th + (x + th) * (1.f - 0.8f * jaw);
		}
		line.write(x + in);
		return x;
	}
};

/// A peaking biquad (RBJ), for the bodies.
struct Peak {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float x1 = 0.f, x2 = 0.f, y1 = 0.f, y2 = 0.f;
	void set(float hz, float q, float db, float sr) {
		hz = clampf(hz, 20.f, 0.45f * sr);
		float A = std::pow(10.f, db / 40.f), w = kTwoPi * hz / sr, al = std::sin(w) / (2.f * q), c = std::cos(w);
		float a0 = 1.f + al / A;
		b0 = (1.f + al * A) / a0;
		b1 = -2.f * c / a0;
		b2 = (1.f - al * A) / a0;
		a1 = -2.f * c / a0;
		a2 = (1.f - al / A) / a0;
	}
	void clear() { x1 = x2 = y1 = y2 = 0.f; }
	float step(float x) {
		x += kAntiDenormal;
		float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
		x2 = x1;
		x1 = x;
		y2 = y1;
		y1 = y;
		return y;
	}
};

/// A resonant lowpass (RBJ), a pickup's coil and its cable.
struct Lowpass2 {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float x1 = 0.f, x2 = 0.f, y1 = 0.f, y2 = 0.f;
	void set(float hz, float q, float sr) {
		hz = clampf(hz, 20.f, 0.45f * sr);
		float w = kTwoPi * hz / sr, al = std::sin(w) / (2.f * q), c = std::cos(w);
		float a0 = 1.f + al;
		b0 = (1.f - c) * 0.5f / a0;
		b1 = (1.f - c) / a0;
		b2 = b0;
		a1 = -2.f * c / a0;
		a2 = (1.f - al) / a0;
	}
	void clear() { x1 = x2 = y1 = y2 = 0.f; }
	float step(float x) {
		x += kAntiDenormal;
		float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
		x2 = x1;
		x1 = x;
		y2 = y1;
		y1 = y;
		return y;
	}
};

/// A body: up to four resonances in a row.
struct Body {
	static constexpr int kPeaks = 4;
	Peak p[kPeaks];
	int count = 0;
	void clear() {
		for (Peak& k : p)
			k.clear();
	}
	float step(float x) {
		for (int i = 0; i < count; i++)
			x = p[i].step(x);
		return x;
	}
};

/// Open strings ringing along: comb filters, each with its loss (a one-pole
/// in the loop) and a gain under 1; fed with a share of the instrument's
/// sound, they answer on their own harmonics (the pitches they are tuned to).
/// Silent input and silent strings: skipped (no denormal tail).
struct SympBank {
	static constexpr int kMax = 12;
	Line line[kMax];
	int n[kMax] = {};
	float frac[kMax] = {};
	float lp[kMax] = {};
	float g[kMax] = {};
	float pitch[kMax] = {};  // what each is tuned to now (-1 = none)
	int count = 0;
	float level = 0.f;       // the share heard
	float env = 0.f;
	int quiet = 0;
	float sr = 48000.f;
	void make(float maxRate) {
		int size = static_cast<int>(maxRate / 30.f) + 8;
		for (Line& l : line)
			l.make(size);
		for (float& p : pitch)
			p = -1.f;
		quiet = 1 << 20;
	}
	void clear() {
		for (int i = 0; i < kMax; i++)
			line[i].clear();
		env = 0.f;
		quiet = 100000;
	}
	/// String `i` tuned to MIDI pitch `note` (fractional), ringing T60 seconds.
	void tune(int i, float note, float t60) {
		if (i < 0 || i >= kMax)
			return;
		if (std::fabs(pitch[i] - note) < 0.001f)
			return;
		pitch[i] = note;
		float f = noteHz(note), per = sr / f;
		int maxN = line[i].size() - 2;
		while (per > static_cast<float>(maxN))
			per *= 0.5f;
		n[i] = static_cast<int>(per);
		frac[i] = per - static_cast<float>(n[i]);
		float w = kTwoPi * f / sr;
		float gh = std::pow(10.f, -3.f / (0.35f * t60 * f));
		float g0 = std::pow(10.f, -3.f / (t60 * f));
		lp[i] = onePoleForGain(gh / g0, kTwoPi * 3000.f / sr);
		float lg = onePoleGain(lp[i], w);
		g[i] = g0 / (lg > 1e-3f ? lg : 1e-3f);
		if (g[i] > 0.9995f)
			g[i] = 0.9995f;
	}
	float lpY[kMax] = {};
	/// One sample: `in` the instrument's sound, the answer of the open strings.
	float step(float in) {
		if (count <= 0)
			return 0.f;
		float a = std::fabs(in);
		if (a < 1e-7f && quiet > 4 * 48000)
			return 0.f;
		float out = 0.f;
		for (int i = 0; i < count; i++) {
			float x = line[i].tapf(static_cast<float>(n[i]) + frac[i]);
			lpY[i] = (1.f - lp[i]) * x + lp[i] * lpY[i];
			float y = lpY[i] * g[i];
			line[i].write(y + in);
			out += y;
		}
		float o = std::fabs(out) + a;
		env = o > env ? o : env * 0.9995f;
		quiet = env < 1e-6f ? quiet + 1 : 0;
		if (quiet == 4 * 48000 + 1) {
			for (int i = 0; i < count; i++) {
				line[i].clear();
				lpY[i] = 0.f;
			}
		}
		return out;
	}
};

/// A short stereo diffusion (three allpasses a side): the bloom of a
/// soundboard, the width of a cabinet. No feedback but the allpasses'.
struct Diffuser {
	Line l[6];
	int len[6] = {};
	float g = 0.55f;
	void make(float maxRate) {
		for (Line& x : l)
			x.make(static_cast<int>(maxRate * 0.03f) + 4);
	}
	void setRate(float sr, float scale) {
		static const float kMs[6] = {4.7f, 7.9f, 12.3f, 5.3f, 8.6f, 13.9f};
		for (int i = 0; i < 6; i++) {
			int n = static_cast<int>(kMs[i] * scale * 0.001f * sr);
			len[i] = n < 2 ? 2 : (n > l[i].size() - 2 ? l[i].size() - 2 : n);
		}
	}
	void clear() {
		for (Line& x : l)
			x.clear();
	}
	void step(float in, float& outL, float& outR) {
		in += kAntiDenormal;
		float a = in, b = in;
		for (int i = 0; i < 3; i++) {
			float d = l[i].tap(len[i]);
			float v = a + g * d;
			l[i].write(v);
			a = d - g * v;
		}
		for (int i = 3; i < 6; i++) {
			float d = l[i].tap(len[i]);
			float v = b + g * d;
			l[i].write(v);
			b = d - g * v;
		}
		outL = a;
		outR = b;
	}
};

/// A follower of a level, for a voice that has rung off.
struct Quiet {
	float env = 0.f;
	int below = 0;
	void reset() {
		env = 1.f;
		below = 0;
	}
	/// True when the voice has been under `floor` for `hold` samples.
	bool step(float v, float floor, int hold) {
		float a = std::fabs(v);
		env = a > env ? a : env * 0.999f;
		below = env < floor ? below + 1 : 0;
		return below > hold;
	}
};

}  // namespace cordes
}  // namespace canopee
