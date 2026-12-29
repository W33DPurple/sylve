#pragma once
// (2026-11-23, lot v1 drives) THE TYPES OF DRIVE: one piece for every DRIVE of
// the machines (FORET per track, RACINE per sound, the CLIP insert, and the
// machines to come: SPORE, FRICHE). The owner (22/11): "I cannot make the
// tribe / tekno / hard sounds: the drives only have the Virus's soft curve".
//
//   SOFT     the curve of before (each machine keeps its own code for it: an
//            old patch is the same to the sample); here tanh, for the insert
//   HARD     a hard clip (a ceiling, no knee): the 909 kick of hard techno
//   RECTIFY  a hard clip blended into its full-wave rectification (the Virus's
//            RECTIFIER: the octave up, the sound "independent of the level")
//   DIGITAL  a harder clip, up to +36 dB, then its word cut short (9 bits
//            down to 3.5): the edge of the converter, its grain
//   SHAPER   the Virus's SHAPER: a sine curve, several cycles at the top
//            (virus/Filter.hpp SAT_SHAPER)
//   FUZZ     tanh with a bias (one side gives way before the other: even
//            harmonics), +12 .. +48 dB: the asymmetric fuzz
//   FOLD     a triangle folder (the West Coast fold: the peaks fold back)
//   TUBE     a pushed tube stage: soft on one side, harder and lower on the
//            other (the grid current), +6 .. +30 dB
//   STACK    two stages in a row with a tone between them (a soft overdrive
//            into a hard clip, a high-pass and a low-pass between: the
//            pedals of the tekno sound systems)
//
// How it is made, for every type but SOFT:
//   - twice the rate around the curves (the shared half-band, core/Halfband.hpp,
//     99 dB down from 0.54 of the rate), and the curves with a corner (HARD,
//     RECTIFY, DIGITAL, FOLD) or a steep slope (SHAPER, FUZZ, STACK's second
//     stage) through their antiderivative (ADAA, first order, in double):
//     what they make above the band is far lower than a curve run as it is;
//   - a DC blocker at the end (5 Hz: RECTIFY, FUZZ and TUBE make some);
//   - the level compensated: a full-scale sine (1.0) comes out with the RMS it
//     had (0.707), whatever the type and the amount (a table computed once
//     from the curves, read by amount), its peak never over 1.5 (RECTIFY and
//     FUZZ, whose DC a short hit keeps, sit a few dB under on a held note). Switching type at the same DRIVE does
//     not jump in level; turning DRIVE up thickens, it does not get louder.
// Input and output: 1.0 = the full scale of the machine that calls it (the
// caller scales). Settings (Set) are computed when the type or the amount
// move, not at every sample; Stage holds the state of one channel. Nothing is
// allocated; the table is a function-local static (filled at its first use, a
// few thousand curve evaluations). Free of <rack.hpp> (tests/test_drive.cpp).
#include "Halfband.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace core {
namespace drive {

enum Type : uint8_t { DT_SOFT, DT_HARD, DT_RECT, DT_DIGITAL, DT_SHAPER, DT_FUZZ, DT_FOLD, DT_TUBE, DT_STACK, kTypes };
/// The display (8 characters at most) and the switch's steps ('|' between).
constexpr const char* kTypeNames[kTypes] = {"SOFT", "HARD", "RECTIFY", "DIGITAL", "SHAPER", "FUZZ", "FOLD", "TUBE", "STACK"};
constexpr const char* kTypeSteps = "SOFT|HARD|RECTIFY|DIGITAL|SHAPER|FUZZ|FOLD|TUBE|STACK";
/// Saved by key, never by number.
constexpr const char* kTypeKeys[kTypes] = {"SOFT", "HARD", "RECT", "DIGITAL", "SHAPER", "FUZZ", "FOLD", "TUBE", "STACK"};
constexpr const char* kTypeLong[kTypes] = {
    "SOFT (the curve of before)", "HARD (hard clip)",        "RECTIFY (octave up)", "DIGITAL (clip + bits)", "SHAPER (Virus sine)",
    "FUZZ (asymmetric)",          "FOLD (triangle folder)", "TUBE (pushed valve)",  "STACK (two stages + tone)"};

inline int typeByKey(const char* key) {
	if (!key)
		return DT_SOFT;
	for (int t = 0; t < kTypes; t++)
		if (!std::strcmp(kTypeKeys[t], key) || !std::strcmp(kTypeNames[t], key))
			return t;
	return DT_SOFT;
}
inline int clampType(int t) { return t < 0 ? 0 : (t >= kTypes ? kTypes - 1 : t); }

constexpr float kPi = 3.14159265358979f;
constexpr float kFuzzBias = 0.3f;
constexpr float kTubeNeg = 1.6f;  // the harder side of TUBE: tanh(1.6 u) / 1.6

inline float dbGain(float db) { return std::pow(10.f, db / 20.f); }
inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

/// tanh by its Pade approximant (as virusb's SOFT), flat beyond 4.97.
inline float fastTanh(float v) {
	if (v > 4.97f)
		return 1.f;
	if (v < -4.97f)
		return -1.f;
	float v2 = v * v;
	return v * (135135.f + v2 * (17325.f + v2 * (378.f + v2))) / (135135.f + v2 * (62370.f + v2 * (3150.f + v2 * 28.f)));
}

// --- the curves and their antiderivatives (unit ceiling) --------------------------------
inline double clipF(double u) { return std::fabs(u) <= 1.0 ? 0.5 * u * u : std::fabs(u) - 0.5; }
inline double clipC(double u) { return u > 1.0 ? 1.0 : (u < -1.0 ? -1.0 : u); }
inline double rectC(double u) { return std::fabs(u) < 1.0 ? std::fabs(u) : 1.0; }
inline double rectF(double u) { return u < 0.0 ? -clipF(u) : clipF(u); }
inline double shaperC(double u) { return std::sin(0.5 * 3.14159265358979 * u); }
inline double shaperF(double u) { return -(2.0 / 3.14159265358979) * std::cos(0.5 * 3.14159265358979 * u); }
inline double logCosh(double u) {
	double a = std::fabs(u);
	// beyond 18 the log term is under 1e-15 of what it is added to
	return a > 18.0 ? a - 0.69314718055994531 : a + std::log1p(std::exp(-2.0 * a)) - 0.69314718055994531;
}
/// FUZZ: tanh with a bias `b` (in the units after the gain): one side gives way
/// first. `tb` is tanh(b) (computed once by Set).
inline double fuzzC(double u, double b, double tb) { return std::tanh(u + b) - tb; }
inline double fuzzF(double u, double b, double tb) { return logCosh(u + b) - tb * u; }
/// The bias grows with the gain (a fixed one would vanish under +40 dB): the
/// threshold stays about an eighth of full scale off centre at the top.
inline double fuzzBias(float g) { return kFuzzBias * std::pow(static_cast<double>(g), 0.75); }
/// The triangle of period 4 that is u for |u| <= 1.
inline double foldC(double u) {
	double m = std::fmod(u + 1.0, 4.0);
	if (m < 0.0)
		m += 4.0;
	return m < 2.0 ? m - 1.0 : 3.0 - m;
}
/// Its antiderivative: periodic (a period integrates to 0), continuous.
inline double foldF(double u) {
	double m = std::fmod(u + 1.0, 4.0);
	if (m < 0.0)
		m += 4.0;
	double g = m < 2.0 ? 0.5 * m * m - m : 3.0 * (m - 2.0) - 0.5 * (m * m - 4.0);
	return g + 0.5;  // G(1) = -0.5: F(0) = 0
}
inline float tubeC(float u) { return u >= 0.f ? fastTanh(u) : fastTanh(kTubeNeg * u) * (1.f / kTubeNeg); }

/// One curve through its antiderivative: the mean of the curve between the
/// last input and this one (ADAA 1). Its state: the last input and the
/// antiderivative there (each evaluated once a sample). `fresh` false: the
/// curve changed (another type, another blend): F at the last input again.
struct Adaa {
	double x1 = 0.0, f1 = 0.0;
	template <class F, class C>
	float run(double x, F fF, C fC, bool fresh) {
		if (!fresh)
			f1 = fF(x1);
		double d = x - x1, fx = fF(x), y;
		if (std::fabs(d) < 1e-6)
			y = fC(0.5 * (x + x1));
		else
			y = (fx - f1) / d;
		x1 = x;
		f1 = fx;
		return static_cast<float>(y);
	}
	void reset() { x1 = f1 = 0.0; }
};

// --- the laws of the amount (0..1) ------------------------------------------------------
/// The gain before the curve (and STACK's second stage).
inline float gainOf(int t, float a) {
	a = clamp01(a);
	switch (t) {
		case DT_HARD: return dbGain(30.f * a);
		case DT_RECT: return dbGain(18.f * a);
		case DT_DIGITAL: return dbGain(36.f * a);
		case DT_SHAPER: return dbGain(16.f * a);        // 1 .. 6.3: a quarter of a cycle .. a cycle and a half
		case DT_FUZZ: return dbGain(12.f + 36.f * a);
		case DT_FOLD: return 1.f + 5.f * a;              // the peaks fold back up to three times
		case DT_TUBE: return dbGain(6.f + 24.f * a);
		case DT_STACK: return dbGain(3.f + 15.f * a);   // each stage: +6 .. +36 dB in all
		default: return dbGain(24.f * a);               // SOFT (the insert's)
	}
}
/// RECTIFY: how much of the full-wave is blended in (a quarter at the bottom, all from 50 %).
inline float rectMix(float a) { return clamp01(0.25f + 1.5f * clamp01(a)); }
/// DIGITAL: the levels of the word after the clip, 9 bits down to 3.5.
inline float digitalLevels(float a) { return std::exp2(8.f - 5.5f * clamp01(a)); }

/// The static curve of type `t` at amount `a` for one input (no filter, no
/// quantisation): what the compensation is computed on.
inline float staticCurve(int t, float a, float x) {
	float g = gainOf(t, a);
	double u = static_cast<double>(g) * x;
	switch (t) {
		case DT_HARD:
		case DT_DIGITAL: return static_cast<float>(clipC(u));
		case DT_RECT: {
			float m = rectMix(a);
			return static_cast<float>((1.0 - m) * clipC(u) + m * rectC(u));
		}
		case DT_SHAPER: return static_cast<float>(shaperC(u));
		case DT_FUZZ: return static_cast<float>(fuzzC(u, fuzzBias(g), std::tanh(fuzzBias(g))));
		case DT_FOLD: return static_cast<float>(foldC(u));
		case DT_TUBE: return tubeC(static_cast<float>(u));
		case DT_STACK: return static_cast<float>(clipC(g * fastTanh(static_cast<float>(u))));
		default: return fastTanh(static_cast<float>(u));
	}
}

constexpr int kCompSteps = 32;  // the table: 33 amounts per type
constexpr double kPeakRoom = 1.5;  // the most a full-scale hit may come out at
/// The make-up gain of type `t` at amount `a`: a full-scale sine out at the
/// RMS it came in with. Its DC counts a little (5 %): the blocker takes it out of a
/// held note, not out of a short hit (a rectified kick keeps it).
struct CompTable {
	float c[kTypes][kCompSteps + 1];
	CompTable() {
		constexpr int n = 96;
		for (int t = 0; t < kTypes; t++)
			for (int i = 0; i <= kCompSteps; i++) {
				float a = static_cast<float>(i) / kCompSteps;
				double sum = 0.0, sum2 = 0.0, peak = 0.0;
				for (int k = 0; k < n; k++) {
					float y = staticCurve(t, a, std::sin(2.f * kPi * (k + 0.5f) / n));
					sum += y;
					sum2 += static_cast<double>(y) * y;
					peak = std::fmax(peak, std::fabs(y));
				}
				double mean = sum / n;
				double rms = std::sqrt(std::fmax(sum2 / n - 0.95 * mean * mean, 1e-12));
				float g = static_cast<float>(0.70710678 / rms);
				// ... but a hit never comes out more than 3.5 dB over full scale
				// (a rectified or biased curve keeps its DC on a short hit: its
				// peak, not its RMS, is what the next stage meets)
				if (peak > 1e-6)
					g = std::fmin(g, static_cast<float>(kPeakRoom / peak));
				// STACK: its tone takes off some of the top (measured: about 1.5 dB at the default)
				if (t == DT_STACK)
					g *= 1.19f;
				c[t][i] = g < 0.05f ? 0.05f : (g > 4.f ? 4.f : g);
			}
	}
};
inline const CompTable& compTable() {
	static const CompTable table;
	return table;
}
inline float compOf(int t, float a) {
	const CompTable& tb = compTable();
	float x = clamp01(a) * kCompSteps;
	int i = static_cast<int>(x);
	if (i >= kCompSteps)
		return tb.c[clampType(t)][kCompSteps];
	float f = x - static_cast<float>(i);
	const float* c = tb.c[clampType(t)];
	return c[i] + (c[i + 1] - c[i]) * f;
}

/// What a Stage does: set when the type, the amount, the tone or the rate move.
struct Set {
	int type = DT_SOFT;
	float amount = -1.f, tone = 0.5f, sr = 0.f;
	float g = 1.f, comp = 1.f, mix = 0.f, levels = 4096.f;
	double bias = 0.0, tanhBias = 0.0;  // FUZZ's
	uint32_t version = 0;               // moves with every change (the Stages' ADAA follow)
	float lpCoef = 1.f, hpCoef = 0.f;  // STACK's tone between the stages (one-poles at twice the rate)
	float dcCoef = 0.f;                // the DC blocker at the rate
	/// True when something moved (the Stage need not be told: it reads this).
	bool set(int newType, float newAmount, float rate, float newTone = 0.5f) {
		newType = clampType(newType);
		newAmount = clamp01(newAmount);
		newTone = clamp01(newTone);
		if (newType == type && newAmount == amount && newTone == tone && rate == sr)
			return false;
		type = newType;
		amount = newAmount;
		tone = newTone;
		const float srWas = sr;
		sr = rate > 1000.f ? rate : 48000.f;
		g = gainOf(type, amount);
		comp = compOf(type, amount);
		mix = rectMix(amount);
		levels = digitalLevels(amount);
		bias = fuzzBias(g);
		tanhBias = std::tanh(bias);
		version++;
		float hi = 2.f * sr;
		// STACK: a low-pass 1.2 .. 7 kHz on TONE, lower as the gain rises (a
		// stack darkens as it is pushed); a high-pass at 140 Hz (it stays tight).
		if (type == DT_STACK) {  // (relecture) STACK alone reads it
			float lpHz = 1200.f * std::pow(7000.f / 1200.f, tone) * (1.f - 0.35f * amount);
			lpCoef = 1.f - std::exp(-2.f * kPi * lpHz / hi);
		}
		if (sr != srWas) {  // (relecture) of the rate alone: an amount that moves does not remake them
			hpCoef = 1.f - std::exp(-2.f * kPi * 140.f / hi);
			dcCoef = 1.f - std::exp(-2.f * kPi * 5.f / sr);
		}
		return true;
	}
};

/// One channel.
struct Stage {
	halfband::Up2<> up;
	halfband::Down2<> down;
	Adaa a1, a2;                 // the curve, STACK's second stage
	uint32_t seen = 0xFFFFFFFFu; // the Set's version the ADAA's antiderivatives are of
	float lp = 0.f, hp = 0.f;    // STACK's tone
	float dcX = 0.f, dcY = 0.f;  // the blocker

	void reset() {
		up.reset();
		down.reset();
		a1.reset();
		a2.reset();
		seen = 0xFFFFFFFFu;
		lp = hp = 0.f;
		dcX = dcY = 0.f;
	}
	/// The samples the stage delays by (the half-band up and down, the ADAA's
	/// half sample at twice the rate): for a dry side that waits.
	static constexpr int kLatency = 2;

	float curve(float x, const Set& s, bool fresh) {
		double u = static_cast<double>(s.g) * x;
		switch (s.type) {
			case DT_HARD:
			case DT_DIGITAL: return a1.run(u, clipF, clipC, fresh);
			case DT_RECT: {
				// (1 - m) clip + m rect: the antiderivatives blended alike
				double m = s.mix;
				return a1.run(u, [m](double v) { return (1.0 - m) * clipF(v) + m * rectF(v); },
				              [m](double v) { return (1.0 - m) * clipC(v) + m * rectC(v); }, fresh);
			}
			case DT_SHAPER: return a1.run(u, shaperF, shaperC, fresh);
			case DT_FUZZ: {
				double b = s.bias, tb = s.tanhBias;
				return a1.run(u, [b, tb](double v) { return fuzzF(v, b, tb); }, [b, tb](double v) { return fuzzC(v, b, tb); }, fresh);
			}
			case DT_FOLD: return a1.run(u, foldF, foldC, fresh);
			case DT_TUBE: return tubeC(static_cast<float>(u));
			case DT_STACK: {
				float a = fastTanh(static_cast<float>(u));
				hp += s.hpCoef * (a - hp);
				lp += s.lpCoef * ((a - hp) - lp);
				return a2.run(static_cast<double>(s.g) * 1.25 * lp, clipF, clipC, fresh);
			}
			default: return a1.run(u, logCosh, [](double v) { return std::tanh(v); }, fresh);
		}
	}

	float process(float x, const Set& s) {
		float a, b;
		up.process(x, a, b);
		bool fresh = s.version == seen;
		seen = s.version;
		float ya = curve(a, s, fresh);  // in this order: the ADAA and STACK's tone remember the last one
		float yb = curve(b, s, true);
		float y = down.process(ya, yb);
		if (s.type == DT_DIGITAL)
			y = std::round(y * s.levels) / s.levels;
		// DC out
		float o = y - dcX + (1.f - s.dcCoef) * dcY;
		dcX = y;
		dcY = o;
		o *= s.comp;
		if (!std::isfinite(o)) {  // never a NaN into the state, never one out
			reset();
			return 0.f;
		}
		return o;
	}
};

// --- (corr rythme, C13, G12) THE FOLD STAGE OF THE BODIES ------------------------------------
/// A west-coast wavefolder for RACINE's and SPORE's bodies (before or after
/// their filter): the triangle folder of DT_FOLD (foldC, its antiderivative
/// foldF, ADAA 1) at eight times the rate. FOLD (0..1) sets the gain into the
/// folder, 1 .. 1 + kFoldGain (four folds and more on a full sine at 1);
/// SYMMETRY (-1..1) an offset into it that grows with FOLD (the even
/// harmonics), its DC taken out after. The amount may move every sample (an
/// envelope, the velocity, an LFO): the gain is applied before the curve, so
/// the ADAA's memory stays in the curve's own units. Input and output in the
/// bodies' units (volts, +-5 V = the curve's +-1). Not run at all while FOLD
/// is 0 and nothing modulates it (Body::foldOn): the sound of before to the bit.
constexpr float kFoldGain = 7.f;
/// (29/12) The TYPE of the fold: TRIANGLE (the one of before), then four curves, each through its antiderivative too.
///   SINE    the wave bent into a sine again and again: the round fold of the first synthesizers, few high harmonics
///   HALF    what goes over the top is folded, what goes under is cut short: even harmonics, hollow and vocal
///   WRAP    over the top it comes back at the bottom: the hardest, a buzz that climbs like a sync
///   STAGES  four small folders one after the other, each at its height: a step of the FOLD brings a new peak
enum FoldType : int { FO_TRIANGLE, FO_SINE, FO_HALF, FO_WRAP, FO_STAGES, FO_COUNT };
constexpr const char* kFoldTypeSteps = "TRIANGLE|SINE|HALF|WRAP|STAGES";
constexpr const char* kFoldTypeNames[FO_COUNT] = {"TRIANGLE", "SINE", "HALF", "WRAP", "STAGES"};
inline int foldTypeOf(float v) {
	const int t = std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0;
	return t < 0 ? 0 : t >= FO_COUNT ? FO_COUNT - 1 : t;
}
constexpr double kHalfPi = 1.5707963267948966;
inline double foldSinC(double u) { return std::sin(kHalfPi * u); }
inline double foldSinF(double u) { return (1.0 - std::cos(kHalfPi * u)) / kHalfPi; }
/// HALF: the triangle folder above 0, a soft floor of half the height under it.
inline double foldHalfC(double u) { return u >= 0.0 ? foldC(u) : 0.5 * std::tanh(2.0 * u); }
inline double foldHalfF(double u) {
	if (u >= 0.0)
		return foldF(u);
	const double a = std::fabs(2.0 * u);  // log(cosh a), which never overflows
	return 0.25 * (a + std::log1p(std::exp(-2.0 * a)) - 0.6931471805599453);
}
/// WRAP: u brought back into -1..1 (a period of 2), its fall in the tenth of a period (no infinite edge).
inline double foldWrapC(double u) {
	double m = std::fmod(u + 1.0, 2.0);
	if (m < 0.0)
		m += 2.0;
	m -= 1.0;  // -1..1
	return m > 0.9 ? 9.0 * (1.0 - m) : m < -0.9 ? -9.0 * (1.0 + m) : m;
}
inline double foldWrapF(double u) {
	double m = std::fmod(u + 1.0, 2.0);
	if (m < 0.0)
		m += 2.0;
	m = std::fabs(m - 1.0);  // even, and a period integrates to 0
	return m > 0.9 ? 0.405 + 9.0 * ((m - 0.5 * m * m) - (0.9 - 0.405)) : 0.5 * m * m;
}
/// STAGES: u less what goes over 1, 3, 5 and 7, each a folder of its own height (flat after the last).
inline double foldStageC(double u) {
	constexpr double at[5] = {1.0, 3.0, 5.0, 7.0, 7.0 + 7.0 / 3.0}, by[5] = {1.8, -1.6, 1.5, -1.3, 0.6};
	const double a = std::fabs(u);
	double y = a;
	for (int k = 0; k < 5; k++)
		if (a > at[k])
			y -= by[k] * (a - at[k]);
	return u < 0.0 ? -y : y;
}
inline double foldStageF(double u) {
	constexpr double at[5] = {1.0, 3.0, 5.0, 7.0, 7.0 + 7.0 / 3.0}, by[5] = {1.8, -1.6, 1.5, -1.3, 0.6};
	const double a = std::fabs(u);
	double y = 0.5 * a * a;
	for (int k = 0; k < 5; k++)
		if (a > at[k])
			y -= 0.5 * by[k] * (a - at[k]) * (a - at[k]);
	return y;
}
// Eight times the rate: at four, FOLD 1 on a saw of 1 kHz (to 21.5 kHz, 4 V)
// left -55 dB of folding (tests/test_corr_rythme_fold.cpp). Hb8 for the first
// octave, Hb4 for the two others (their bands are wide), each run on the
// samples in time order (not halfband::Oversampler at 4: its second octave
// puts each sample of the first through a filter of its own, the order of
// time lost for a curve between up() and down()).
struct Fold {
	halfband::Up2<halfband::Hb8> up1;
	halfband::Up2<halfband::Hb4> up2, up3;
	halfband::Down2<halfband::Hb4> down3, down2;
	halfband::Down2<halfband::Hb8> down1;
	Adaa a;
	float dcX = 0.f, dcY = 0.f, dcCoef = 0.f, sr = 0.f;
	int type = FO_TRIANGLE;  // (29/12) FoldType; the caller sets it, its change fades by itself
	int playing = FO_TRIANGLE;
	float typeGain = 1.f;    // the fade of a change of type
	void reset() {
		playing = type;
		typeGain = 1.f;
		up1.reset();
		up2.reset();
		up3.reset();
		down3.reset();
		down2.reset();
		down1.reset();
		a.reset();
		dcX = dcY = 0.f;
	}
	/// The antiderivative of curve `t` at `u`.
	static double curveF(int t, double u) {
		switch (t) {
			case FO_SINE: return foldSinF(u);
			case FO_HALF: return foldHalfF(u);
			case FO_WRAP: return foldWrapF(u);
			case FO_STAGES: return foldStageF(u);
			default: return foldF(u);
		}
	}
	float process(float x, float amount, float symmetry, float rate) {
		if (rate != sr) {
			sr = rate > 1000.f ? rate : 48000.f;
			dcCoef = 1.f - std::exp(-2.f * kPi * 5.f / sr);
		}
		amount = clamp01(amount);
		const double g = 1.0 + kFoldGain * amount;
		const double bias = 0.5 * (symmetry < -1.f ? -1.f : (symmetry > 1.f ? 1.f : symmetry)) * amount;
		float h[2], q[4], e[8];
		up1.process(0.2f * x, h[0], h[1]);
		for (int i = 0; i < 2; i++)
			up2.process(h[i], q[2 * i], q[2 * i + 1]);
		for (int i = 0; i < 4; i++)
			up3.process(q[i], e[2 * i], e[2 * i + 1]);
		switch (playing) {
			case FO_SINE:
				for (float& v : e)
					v = a.run(g * v + bias, foldSinF, foldSinC, true);
				break;
			case FO_HALF:
				for (float& v : e)
					v = a.run(g * v + bias, foldHalfF, foldHalfC, true);
				break;
			case FO_WRAP:
				for (float& v : e)
					v = a.run(g * v + bias, foldWrapF, foldWrapC, true);
				break;
			case FO_STAGES:
				for (float& v : e)
					v = a.run(g * v + bias, foldStageF, foldStageC, true);
				break;
			default:
				for (float& v : e)
					v = a.run(g * v + bias, foldF, foldC, true);
				break;
		}
		for (int i = 0; i < 4; i++)
			q[i] = down3.process(e[2 * i], e[2 * i + 1]);
		for (int i = 0; i < 2; i++)
			h[i] = down2.process(q[2 * i], q[2 * i + 1]);
		float y = down1.process(h[0], h[1]);
		float o = y - dcX + (1.f - dcCoef) * dcY;  // the offset's DC out
		dcX = y;
		dcY = o;
		if (!std::isfinite(o)) {
			reset();
			return 0.f;
		}
		if (type != playing || typeGain < 1.f) {  // out over 3 ms, the new curve, back in over 3 ms
			const float step = 1.f / (0.003f * sr);
			if (type != playing) {
				typeGain -= step;
				if (typeGain <= 0.f) {
					typeGain = 0.f;
					playing = type;
					a.f1 = curveF(playing, a.x1);  // the new curve's antiderivative at the last input: with the old one's, a spike of 40 V
				}
			}
			else
				typeGain = std::min(1.f, typeGain + step);
			o *= typeGain * typeGain * (3.f - 2.f * typeGain);
		}
		return 5.f * o;
	}
};

}  // namespace drive
}  // namespace core
