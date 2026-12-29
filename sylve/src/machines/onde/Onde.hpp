#pragma once
// (lot 1412) ONDE — a modern wavetable polysynth and its modulation matrix, as
// a library any machine may hold (CANOPEE hosts it first: canopee/OndeHost.hpp;
// ROSEE, POLLEN, SOURCE and the others may build one the same way). Pure
// C++17, no Rack header, nothing allocated after construction, no lock.
//
// Not a copy of any product: no name, no look, no preset of one; the method
// is the textbook's (wavetables band-limited in octaves, unison, phase warps,
// the TPT filters of V. Zavalishin, "The Art of VA Filter Design", 2018, the
// "Pink noise" filter of P. Kellet, 1999). The tables are drawn by formula in
// OndeTables.hpp; the player's own (WAV, 'clm ' of Serum, exports of Vital)
// are read by NEURO's reader (neurotable::Table) and handed in by the machine.
//
//   3 OSC     a table each (16 of the house, USER 1-8 the player's), its
//             position (frames crossfaded), a WARP (BEND SQUEEZE SYNC MIRROR
//             QUANT FM RM PM; FM/RM/PM from the oscillator before it) and a
//             SPECTRAL warp (FORMANT STRETCH SHEPARD DISPERSE SPEC LP SPEC HP
//             VOCODE), unison 1-16 (DETUNE, BLEND, SPREAD, PHASE), octave,
//             semitone, fine, pan; SUB (sine / square, -1 / -2 oct) and NOISE
//             (white, pink, filtered on the note)
//   2 FILTERS LADDER (24 dB) LP12 HP12 BP12 COMB+ COMB- FORMANT DIODE, drive,
//             keytrack, ENV 2; SERIAL, PARALLEL or SPLIT (osc 1 + sub / the rest)
//   MOD       3 envelopes (ENV 1 = the amp, ENV 2 = the filters), 4 LFO (seven
//             shapes and DRAWN: a curve of chance from LFO Seed; free, retrig,
//             one-shot, to the tempo; fade-in), RANDOM (stepped or smooth), a
//             random value per note, velocity, pressure, the note, the strip,
//             4 MACROS; and 16 LINKS: source, destination, amount (bipolar,
//             of the destination's travel), curve. A destination can be any
//             continuous setting of the sound, an LFO's rate or another link's
//             amount.
//   CPU       nothing at rest (no voice: no work); the unison voices of all the
//             notes share a budget (QUALITY: 64 / 128 / 256): a note that
//             would pass it gets fewer voices per oscillator (never fewer than
//             one), the notes already sounding keep theirs.
//
// (lot1512 atelier) ONDE completed for ATELIER, the machine of sound design.
// Everything new is an option, OFF at its default: a sound of before plays to
// the bit (tools/lot1512_atelier_hash.cpp, the plugin's flags). The params of
// before keep their numbers; the new ones come after P_LAW (P_VOICES ..
// P_GLIDEMODE). The counts of before (kLfos, kEnvs, W_COUNT, kTables ...) stay
// what GEN and MUTATE of before read (a seed of before gives its sound); the
// new ones (kLfosAll, kEnvsAll, W_ALL, kTablesAll ...) are the ranges.
//   VOICES    1-16 (8 as before); MONO (a new attack at each note) beside
//             POLY and LEGATO
//   OSC       unison spread modes (SPREAD RANDOM CENTRE OCTAVE FIFTH CHORD),
//             start phase, a second table to morph to (Tbl B, Morph), the
//             warp PWM (the table minus itself half a cycle later: a pulse
//             from any wave), the spectral warp INHARM (sidebands off the
//             harmonics), sixteen house tables more (bass, pad, lead, voice,
//             metal, noise: Tables 24-39, after USER 1-8), two tables GEN 1-2
//             made by the machine (OndeGenTable.hpp: additive, formants, FM
//             frozen, or a sound)
//   NOISE     textures beside WHITE PINK FILTER: VINYL RAIN WIND BREATH
//             (loops drawn once, OndeTables.hpp) and DIGI (sample and hold)
//   FILTERS   NOTCH, MORPH (LP > BP > HP on F Morph) and RACINE's fifteen
//             circuits (303 ... BELGRAD) when the machine hands them
//             (Engine::models: ModelBank, else they play as LADDER)
//   MOD       ENV 4, VLFO 5-8, SND M5-8; each LFO a DELAY and a SMOOTH; two
//             drawn curves (CURVE A / B, 16 points: the pads draw them) as LFO
//             shapes and as the shape of ENV 3 / ENV 4 (multi-point); each
//             link an AUX source that scales it (source x source)
//   FX        the sound's own effects: OndeFx.hpp (six places, any insert of
//             the house), held by the machine beside the engine
#include "../../core/Quantum.hpp"
#include "OndeTables.hpp"
#include "../../core/Device.hpp"
#include "../../core/GrownSwitch.hpp"
#include "../../core/Drive.hpp"  // (lot2012 onde) the drive's types
#include "../../core/ModIn.hpp"  // (analyse liens) the sources of the common piece: their numbers, their names

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

namespace onde {

#ifndef ONDE_X_NOINLINE
#define ONDE_X_NOINLINE
#endif

// (lot1512 atelier) 16 voices; P_VOICES says how many play (8: as before)
constexpr int kVoices = 16;
constexpr int kVoicesOld = 8;
constexpr int kUni = 16;
constexpr int kOsc = 3;
constexpr int kLinks = 16;
constexpr int kLfos = 4;     // the LFO of before (GEN and MUTATE of before read these)
constexpr int kEnvs = 3;
constexpr int kMacros = 4;
constexpr int kLfosAll = 8;  // (lot1512 atelier) VLFO 5-8
constexpr int kEnvsAll = 4;  // (lot1512 atelier) ENV 4
constexpr int kMacrosAll = 8;  // (lot1512 atelier) SND M5-8
constexpr int kCurvePts = 16;  // (lot1512 atelier) the points of CURVE A / B
constexpr int kBlock = 16;  // the modulations are computed every 16 samples

// --- small maths ------------------------------------------------------------------------
inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
/// floor() without a call to the library (|x| < 2^31).
inline float ffloor(float x) {
	float i = static_cast<float>(static_cast<int>(x));
	return i > x ? i - 1.f : i;
}
inline float exp2f_(float x) {
	x = clampf(x, -30.f, 30.f);
	float fl = ffloor(x), f = x - fl;
	float p = 1.f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * 0.0013334f))));
	uint32_t bits = static_cast<uint32_t>(static_cast<int>(fl) + 127) << 23;
	float two;
	std::memcpy(&two, &bits, 4);
	return p * two;
}
/// log2(x) for x > 0, within 1e-4 (a polynomial on the mantissa).
inline float log2f_(float x) {
	if (!(x > 1e-30f))
		return -100.f;
	uint32_t bits;
	std::memcpy(&bits, &x, 4);
	int ex = static_cast<int>((bits >> 23) & 0xFF) - 127;
	bits = (bits & 0x007FFFFFu) | 0x3F800000u;  // the mantissa, 1 <= m < 2
	float m;
	std::memcpy(&m, &bits, 4);
	float t = (m - 1.f) / (m + 1.f), t2 = t * t;
	return static_cast<float>(ex) + 2.8853901f * t * (1.f + t2 * (0.33333333f + t2 * (0.2f + t2 * 0.14285714f)));
}
/// x^e for x in 0..1 (the curves of the envelopes and the links).
inline float powf_(float x, float e) {
	if (x <= 0.f)
		return 0.f;
	if (x >= 1.f)
		return 1.f;
	return exp2f_(e * log2f_(x));
}
inline float fastTanh(float x) {
	if (x > 4.5f)
		return 1.f;
	if (x < -4.5f)
		return -1.f;
	float x2 = x * x;
	return clampf(x * (27.f + x2) / (27.f + 9.f * x2), -1.f, 1.f);
}
/// (1.6) The soft drive, fastTanh, with nothing folded back: at twice the rate, each sample the mean of the
/// curve since the one before (its antiderivative, ADAA). One sample at a time, a saw at C4 under Drive 100 %
/// held sounds that are none of its harmonics at -38 dB, -18 dB at C8.
struct SoftDrive {
	halfband::Up2<> up;
	halfband::Down2<> down;
	float x1 = 0.f, f1 = 0.f;
	bool idle = true;
	/// ln x, 1 <= x <= 4, within 1e-7: four times as fast as the library's.
	static float ln(float x) {
		const float add = x > 2.8284271f ? 1.3862944f : x > 1.4142136f ? 0.69314718f : 0.f;
		x *= x > 2.8284271f ? 0.25f : x > 1.4142136f ? 0.5f : 1.f;
		const float t = (x - 1.f) / (x + 1.f), t2 = t * t;
		return add + 2.f * t * (1.f + t2 * (1.f / 3.f + t2 * (1.f / 5.f + t2 * (1.f / 7.f))));
	}
	static float area(float x) {
		const float a = std::fabs(x), b = a < 3.f ? a : 3.f, q = b * b * (1.f / 3.f);
		return q * (1.f / 6.f) + (4.f / 3.f) * ln(1.f + q) + (a - b);  // flat from 3 on
	}
	float curve(float x) {
		const float d = x - x1, fx = area(x);
		const float y = std::fabs(d) < 0.02f ? fastTanh(0.5f * (x + x1)) : (fx - f1) / d;
		x1 = x;
		f1 = fx;
		return y;
	}
	void reset() {
		up.reset();
		down.reset();
		x1 = f1 = 0.f;
	}
	float run(float x, float g) {
		if (idle) {
			reset();
			idle = false;
		}
		float a, b;
		up.process(x, a, b);
		const float ya = curve(g * a), yb = curve(g * b);
		const float y = down.process(ya, yb) * 0.5f / fastTanh(0.5f * g);
		if (!std::isfinite(y)) {
			reset();
			return 0.f;
		}
		return y;
	}
};
/// sin(2 pi ph), ph any, within 0.1 %.
inline float sin01(float ph) {
	ph -= ffloor(ph);
	float x = ph < 0.5f ? 2.f * ph : 2.f * ph - 2.f;
	float y = 4.f * x * (1.f - std::fabs(x));
	return 0.225f * (y * std::fabs(y) - y) + y;
}
inline float fastTan(float x) {
	float x2 = x * x;
	return x * (945.f - 105.f * x2 + x2 * x2) / (945.f - 420.f * x2 + 15.f * x2 * x2);
}
inline float prewarp(float hz, float sr) { return fastTan(3.14159265f * clampf(hz, 8.f, 0.45f * sr) / sr); }
inline float wrap01(float p) { return p - ffloor(p); }

struct Rng {
	uint32_t s = 0x2545F491u;
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uni() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	float bi() { return 2.f * uni() - 1.f; }
	float in(float a, float b) { return a + (b - a) * uni(); }
	int pick(int n) { return n <= 1 ? 0 : static_cast<int>(next() % static_cast<uint32_t>(n)); }
	void seed(uint32_t x) {
		s = x * 2654435761u + 0x9E3779B9u;
		if (!s)
			s = 1;
	}
};

/// (lot 1412, the owner's wavefolder) A sine folder, the "west coast" gesture:
/// y = sin(pi/2 (g x + b)) - sin(pi/2 b), g = 1 + 7 amount (the folds), b the
/// symmetry (half a fold: the even harmonics). First-order antiderivative
/// anti-aliasing (ADAA: the mean of the curve between two samples, its
/// antiderivative -cos), and what goes in is band-limited by the caller for
/// the spread the fold makes (Engine::block reads a darker octave of the table:
/// foldSpread). Amount 0: the signal as it is (the fold blended in over the
/// first quarter). Bounded: |y| <= 1 + |x| at any setting.
// (29/12) The TYPE of a fold (P_FTYPE): SINE, the one above, then the other curves of core/Drive.hpp
// (core::drive::FoldType), each through its antiderivative.
enum FoldKind : int { FK_SINE, FK_TRIANGLE, FK_HALF, FK_WRAP, FK_STAGES, FK_COUNT };
static_assert(FK_COUNT == core::drive::FO_COUNT, "a fold of ONDE for each of core/Drive.hpp");
constexpr const char* kFoldSteps = "SINE|TRIANGLE|HALF|WRAP|STAGES";
struct Fold {
	float x1[2] = {}, f1[2] = {};
	float gWas[2] = {}, bWas[2] = {};
	bool primed = false;
	// (29/12) What plays: its type, + kAfter when the fold of the mix stands after the filters (-1: what is
	// asked, at once). A change of either fades the fold out, then in (3 ms each way).
	static constexpr int kAfter = 8;
	int plays = -1;
	float fade = 1.f;
	core::drive::Adaa ad[2];
	float dcX[2] = {}, dcY[2] = {};  // the DC of the four other curves (HALF's) out
	void rest() {
		x1[0] = x1[1] = f1[0] = f1[1] = 0.f;
		primed = false;
		ad[0].reset();
		ad[1].reset();
		dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0.f;
	}
	void reset() {
		rest();
		plays = -1;
		fade = 1.f;
	}
	/// How far the harmonics of a type go, beside SINE's (spread()).
	static float reach(int type) {
		static constexpr float k[FK_COUNT] = {1.f, 1.5f, 1.5f, 2.f, 1.5f};
		return k[type % kAfter % FK_COUNT];
	}
	/// Its gain for `amount` and the blend (1 from a quarter on).
	static float gainOf(float amount) { return 1.f + 7.f * amount; }
	static float blendOf(float amount) { return amount >= 0.25f ? 1.f : 4.f * amount; }
	/// How much higher the spectrum reaches after the fold (the octave read is
	/// darker by as much): a sine of level 1 folded g times reaches harmonic ~pi/2 g + 1.
	static float spread(float g, float w, float wide = 1.f) { return 1.f + w * 2.f * g * wide; }
	static float curve(float x, float g, float b, float sb) { return sin01(0.25f * (g * x + b)) - sb; }
	static float anti(float x, float g, float b, float sb) { return -sin01(0.25f * (g * x + b) + 0.25f) * (0.636619772f / g) - sb * x; }
	/// One channel `c`: `g` and `w` from gainOf / blendOf, `b` the symmetry (-1..1, in half folds).
	float run(int c, float x, float g, float w, float b) {
		const float sb = sin01(0.25f * b);
		if (g != gWas[c] || b != bWas[c]) {  // (29/12) its gain moved (a link, ENV): the last sample through the curve of now, or each block clicks
			gWas[c] = g;
			bWas[c] = b;
			f1[c] = anti(x1[c], g, b, sb);
		}
		const float fx = anti(x, g, b, sb);
		float y;
		const float d = x - x1[c];
		if (!primed || std::fabs(d) < 1e-3f)
			y = curve(0.5f * (x + x1[c]), g, b, sb);
		else
			y = (fx - f1[c]) / d;
		x1[c] = x;
		f1[c] = fx;
		return x + w * (y - x);
	}
	void stereo(float& l, float& r, float g, float w, float b) {
		l = run(0, l, g, w, b);
		r = run(1, r, g, w, b);
		primed = true;
	}
	/// (29/12) The same with the curve `f` and its antiderivative `F` (in the curve's own units: 1 = its first top).
	template <class A, class C>
	float bent(int c, float x, float g, float w, float b, A F, C f) {
		const double u = static_cast<double>(g) * x + b;
		if (!primed)
			ad[c].x1 = u;
		const float y = ad[c].run(u, F, f, primed) - static_cast<float>(f(b));
		const float o = y - dcX[c] + 0.9993f * dcY[c];  // 5 Hz
		dcX[c] = y;
		dcY[c] = o;
		return x + w * (o - x);
	}
	/// The fold `want` (its type, + kAfter), at the place `here` (0 before the filters, kAfter after them;
	/// 0 is called first, once a sample).
	void at(int here, float& l, float& r, float g, float w, float b, int want) {
		namespace cd = core::drive;
		if (here == 0 && (plays != want || fade < 1.f)) {
			constexpr float kStep = 1.f / 144.f;
			if (plays < 0)
				plays = want;
			else if (plays != want) {
				fade -= kStep;
				if (fade <= 0.f) {
					rest();
					fade = 0.f;
					plays = want;
				}
			}
			else
				fade = fade + kStep < 1.f ? fade + kStep : 1.f;
		}
		if ((plays >= kAfter) != (here != 0))
			return;
		const float wf = w * fade;
		const int type = plays % kAfter;
		if (type == FK_SINE) {
			stereo(l, r, g, wf, b);
			return;
		}
		float* side[2] = {&l, &r};
		for (int c = 0; c < 2; c++) {
			float& x = *side[c];
			switch (type) {
				case FK_HALF: x = bent(c, x, g, wf, b, cd::foldHalfF, cd::foldHalfC); break;
				case FK_WRAP: x = bent(c, x, g, wf, b, cd::foldWrapF, cd::foldWrapC); break;
				case FK_STAGES: x = bent(c, x, g, wf, b, cd::foldStageF, cd::foldStageC); break;
				default: x = bent(c, x, g, wf, b, cd::foldF, cd::foldC); break;
			}
		}
		primed = true;
	}
};

// --- the params ---------------------------------------------------------------------------
struct ParamDef {
	const char* name;  // <= 8 characters
	float lo, hi, def;
	bool stepped;
	uint8_t kind;       // core::DeviceKind
	const char* steps;  // DEV_SWITCH: the names of the positions
};

enum OscP { OP_LEVEL, OP_TABLE, OP_POS, OP_WARP, OP_WARPAMT, OP_SPECT, OP_SPECTAMT, OP_UNISON, OP_DETUNE, OP_BLEND, OP_SPREAD, OP_PHASE, OP_OCT, OP_SEMI, OP_FINE, OP_PAN, OP_COUNT };
enum FiltP { FP_TYPE, FP_CUTOFF, FP_RESO, FP_DRIVE, FP_KEYTRK, FP_ENVAMT, FP_COUNT };
enum LinkP { LK_SRC, LK_DST, LK_AMT, LK_CURVE, LK_COUNT };
enum LfoP { LF_SHAPE, LF_RATE, LF_MODE, LF_FADE, LF_COUNT };
enum Param : int {
	P_OSC = 0,
	P_SUBLVL = kOsc * OP_COUNT, P_SUBWAVE, P_SUBOCT, P_NOISE, P_NOISETYPE, P_NOISECOLOR, P_GLIDE, P_TUNE,
	P_F1, P_F2 = P_F1 + FP_COUNT, P_ROUTE = P_F2 + FP_COUNT, P_LEVEL, P_FMIX, P_FSPREAD,
	P_ENV,                         // 3 x A D S R
	P_CRV1 = P_ENV + 4 * kEnvs, P_CRV2, P_CRV3, P_VELAMP,
	P_LFO,                         // 4 x SHAPE RATE MODE FADE
	P_M1 = P_LFO + LF_COUNT * kLfos, P_M2, P_M3, P_M4, P_QUALITY, P_DRIFT, P_WIDTH, P_LEGATO,
	P_LINK, P_RNDRATE, P_RNDSMOOTH, P_LFOSEED,
	P_OFOLD,                       // (lot 1412, the owner) 3 x FOLD SYMM: the wavefolder of each oscillator
	P_FOLD = P_OFOLD + 2 * kOsc, P_FOLDSYM,  // the wavefolder after the mix, before the filters
	P_LINKS,                       // 16 x SRC DST AMT CURVE
	// (corr2 onde, O3 / O4) The law of the links, on no page: 1 = NOTE on the
	// routes' scale (volts / 5: +1 five octaves up) and a negative Curve the
	// routes' LOG (1 - (1 - x)^e: at -50 % the routes' LOG); 0 = the law of
	// 14/12 (NOTE +1 four octaves up, a negative Curve a root x^e), kept by a
	// sound of then that has a NOTE link or a negative Curve (heard the same).
	P_LAW = P_LINKS + LK_COUNT * kLinks,
	// (lot1512 atelier) the new options, OFF at their defaults (a sound of before
	// reads them so: its sound to the bit)
	P_VOICES,                      // 1..16, 8
	P_UNIMODE,                     // 3: the unison's spread of each oscillator
	P_PHOFF = P_UNIMODE + kOsc,    // 3: its start phase
	P_TABLEB = P_PHOFF + kOsc,     // 3: the table it morphs to
	P_TMORPH = P_TABLEB + kOsc,    // 3: how far (0: table A alone)
	P_LFOX = P_TMORPH + kOsc,      // VLFO 5-8: 4 x SHAPE RATE MODE FADE
	P_LFODLY = P_LFOX + LF_COUNT * (kLfosAll - kLfos),  // 8: each LFO's delay
	P_LFOSMTH = P_LFODLY + kLfosAll,                    // 8: its smoothing
	P_ENV4 = P_LFOSMTH + kLfosAll,  // ENV 4: A D S R
	P_CRV4 = P_ENV4 + 4,
	P_ENVMODE,                     // 2: ENV 3 / ENV 4 as ADSR or a drawn curve
	P_M5 = P_ENVMODE + 2, P_M6, P_M7, P_M8,
	P_LINKAUX,                     // 16: the source that scales each link
	P_CURVEA = P_LINKAUX + kLinks, // 16 points (-1..1)
	P_CURVEB = P_CURVEA + kCurvePts,
	P_FMORPH = P_CURVEB + kCurvePts,  // 2: MORPH's place of each filter (LP > BP > HP)
	P_GENT = P_FMORPH + 2,         // 2 tables GEN 1-2 x KIND SEED A B (OndeGenTable.hpp)
	P_VELCURVE = P_GENT + 8,       // LIN SOFT HARD: the velocity's curve
	P_VSPREAD,                     // the voices spread in the stereo, one left one right
	P_E4VEL,                       // ENV 4 scaled by the velocity
	P_FXMIX,                       // the effects of the machine (ATELIER's six): dry .. wet
	P_GLIDEMODE,                   // ALWAYS / LEGATO: the glide only from a key held
	// (lot2012 onde) ANALOG's classic shapes on Pos 0 / 25 / 50 / 75 / 100 %, pure (Bank
	// kAnalogPure): 1 a sound made today, 0 a sound of before (its ANALOG frames of then,
	// the readers set it where the file has no such key); on no page
	P_SHAPES,
	// (lot2012 onde) 2: each filter's drive, its TYPE and its place (core/Drive.hpp:
	// type x 2 + 1 after the filter): 0 SOFT>F, ONDE's curve before the filter (the
	// drive of before, to the bit); encoders 1, 2 of the FILT DRIVE page (lot2012 drive)
	P_DRIVEX,
	// (29/12) the folds: 4 types (FoldKind: each oscillator's, the mix's), the place of the mix's (before,
	// after the filters), what ENV 1 and the velocity add to it
	P_FTYPE = P_DRIVEX + 2,
	P_FPLACE = P_FTYPE + 4, P_FENV, P_FVEL,
	P_COUNT = P_FVEL + 1
};
constexpr int P_GENT_END = P_VELCURVE;  // the end of GEN 1-2's eight
/// (lot1512 atelier) The params of before: 0..P_LAW (a sound of 14/12 and 15/12 has no other).
constexpr int kParamsOld = P_LAW + 1;
static_assert(P_COUNT <= 320, "ONDE in CANOPEE: canopee::kMaxParams");
constexpr int oscP(int k, int p) { return k * OP_COUNT + p; }
constexpr int filtP(int f, int p) { return (f ? P_F2 : P_F1) + p; }
constexpr int envP(int e, int k) { return e < kEnvs ? P_ENV + 4 * e + k : P_ENV4 + k; }
constexpr int lfoP(int i, int k) { return i < kLfos ? P_LFO + LF_COUNT * i + k : P_LFOX + LF_COUNT * (i - kLfos) + k; }
constexpr int crvP(int e) { return e < kEnvs ? P_CRV1 + e : P_CRV4; }
constexpr int macroP(int m) { return m < kMacros ? P_M1 + m : P_M5 + (m - kMacros); }
/// A link's source param (the 16 links: SRC of each).
constexpr bool isLinkSrc(int p) { return p >= P_LINKS && p < P_LAW && (p - P_LINKS) % LK_COUNT == LK_SRC; }
constexpr int linkP(int i, int k) { return P_LINKS + LK_COUNT * i + k; }
/// The fold of oscillator `k` (j 0: its amount, 1: its symmetry).
constexpr int foldP(int k, int j) { return P_OFOLD + 2 * k + j; }
/// The MATRIX page's four controls: the link LINK chose (Engine::pageParam).
/// (lot1512 atelier) After every param (there are more than 200 now): V_SRC 400;
/// V_AUX the link's AUX (P_LINKAUX), outside V_SRC .. V_END (the four of before).
enum Virtual { V_SRC = 400, V_DST, V_AMT, V_CURVE, V_END, V_AUX = V_END };
static_assert(P_COUNT < V_SRC, "the virtual controls after the params");
/// The pitch as a destination (no param): its offset sits after the params.
constexpr int kPitch = P_COUNT;

// (lot1512 atelier) The lists grow at their ends: X_COUNT stays the count of
// before (GEN of before draws among those), X_ALL the range.
enum Warp { W_NONE, W_BEND, W_SQUEEZE, W_SYNC, W_MIRROR, W_QUANT, W_FM, W_RM, W_PM, W_COUNT, W_PWM = W_COUNT, W_ALL };
constexpr const char* kWarpSteps = "NONE|BEND|SQUEEZE|SYNC|MIRROR|QUANT|FM<|RM<|PM<|PWM";
enum Spect { S_NONE, S_FORMANT, S_STRETCH, S_SHEPARD, S_DISPERSE, S_SPECLP, S_SPECHP, S_VOCODE, S_COUNT, S_INHARM = S_COUNT, S_ALL };
constexpr const char* kSpectSteps = "NONE|FORMANT|STRETCH|SHEPARD|DISPERS|SPEC LP|SPEC HP|VOCODE|INHARM";
enum Filt {
	F_OFF, F_LADDER, F_LP12, F_HP12, F_BP12, F_COMBP, F_COMBN, F_FORMANT, F_DIODE, F_COUNT,
	F_NOTCH = F_COUNT, F_MORPH,
	F_MODEL,                     // RACINE's circuits from here, in the order of racine::FilterType
	kFiltAllOld = F_MODEL + 15,  // the list of before corrfiltres (a lock, a link keep its span)
	F_LP24 = F_MODEL + 17,       // after SYNTHI, a clean pair of state-variable cells
	F_ALL
};
constexpr bool modelFilter(int type) { return type >= F_MODEL && type < F_LP24; }
constexpr const char* kFiltSteps =
	"OFF|LADDER|LP12|HP12|BP12|COMB+|COMB-|FORMANT|DIODE|NOTCH|MORPH|303|MINIMOOG|MS-20|POLIVOKS|SEM|WASP|JUPITER|PROPHET|POLYSIX|ODYSSEY|LPG|PS FORMT|HP 24|BANDPASS|BELGRAD|SCREAM|SYNTHI|LP 24";
enum Route { RT_SERIAL, RT_PARALLEL, RT_SPLIT, RT_COUNT };
constexpr const char* kRouteSteps = "SERIAL|PARALLEL|SPLIT";
enum Shape { SH_SINE, SH_TRI, SH_SAW, SH_RAMP, SH_SQUARE, SH_SH, SH_SMOOTH, SH_DRAWN, SH_COUNT, SH_CURVEA = SH_COUNT, SH_CURVEB, SH_ALL };
constexpr const char* kShapeSteps = "SINE|TRI|SAW|RAMP|SQUARE|S&H|SMOOTH|DRAWN|CURVE A|CURVE B";
/// (lot1512 atelier) The unison's spread of an oscillator.
enum UniMode { UM_SPREAD, UM_RANDOM, UM_CENTRE, UM_OCTAVE, UM_FIFTH, UM_CHORD, UM_COUNT };
constexpr const char* kUniModeSteps = "SPREAD|RANDOM|CENTRE|OCTAVE|FIFTH|CHORD";
/// (lot1512 atelier) ENV 3 / ENV 4: an ADSR, or a drawn curve run over its Decay.
enum EnvMode { EM_ADSR, EM_CURVEA, EM_CURVEB, EM_COUNT };
constexpr const char* kEnvModeSteps = "ADSR|CURVE A|CURVE B";
constexpr const char* kNoiseSteps = "WHITE|PINK|FILTER|VINYL|RAIN|WIND|BREATH|DIGI";
constexpr int kNoiseOld = 3, kNoiseAll = 8;
enum LfoMode { LM_FREE, LM_RETRIG, LM_ONESHOT, LM_FREEBPM, LM_TRIGBPM, LM_1SHBPM, LM_COUNT };
constexpr const char* kModeSteps = "FREE|RETRIG|ONESHOT|FREE BPM|TRIG BPM|1SH BPM";
constexpr int kDivs = 14;
constexpr float kDivBeats[kDivs] = {32.f, 16.f, 8.f, 4.f, 2.f, 1.5f, 1.f, 2.f / 3.f, 0.75f, 0.5f, 1.f / 3.f, 0.25f, 1.f / 6.f, 0.125f};
constexpr const char* kDivNames[kDivs] = {"8 bars", "4 bars", "2 bars", "1 bar", "1/2", "1/4.", "1/4", "1/4T", "1/8.", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
enum Quality { Q_ECO, Q_NORMAL, Q_HIGH, Q_COUNT };
// (corr2 onde, O10) QUALITY's value says its cost (8 notes x 3 osc x 16 unison, % of a core)
#define ONDE_COST_ECO "12%"
#define ONDE_COST_NORMAL "18%"
#define ONDE_COST_HIGH "26%"
constexpr int kBudget[Q_COUNT] = {64, 128, 256};

// (lot 1412, analyse finale « liens ») THE SOURCES OF THE LINKS: those of the
// common piece of every machine (core/ModIn.hpp: kModSourceNamesEvery, the same
// numbers + 1, the same names, the same gesture), then ONDE's own at the end
// (NOTE, STRIP, its four LFO and three envelopes per voice, RANDOM, its sound
// macros): the common piece can take them later at the end of its list. ONDE
// adds to the common piece more links (16, besides the machine's 8 routes), a
// curve each, and PER VOICE what is a voice's: VEL (the voice's own velocity, at
// once: the common VEL is the last note's, 7 ms late), ENV (an envelope per
// voice with the common piece's attack and decay, MOD:ENV), RND NOTE (drawn at
// each voice's note), PRESS (each key's). The rest (the machine's LFO, RACK LFO,
// KICK, LFO 2, LFO 3, RND STEP, the rack's macros, the other machines, SEVE) is
// the machine's, handed by the host each block (Engine::common).
constexpr int kCommonSources = core::kModSourcesWhole;  // (parnote) not the sources per note: ONDE has its own
enum Source : int {
	SRC_OFF = 0,
	SRC_MLFO = 1 + core::MSRC_LFO,  // the machine's LFO (CANOPEE: the routes' LFO, MOD 1)
	SRC_PRESS = 1 + core::MSRC_PRESS,  // per voice
	SRC_RACKLFO = 1 + core::MSRC_RACK_LFO,
	SRC_KICK = 1 + core::MSRC_KICK,
	SRC_MLFO2 = 1 + core::MSRC_LFO2,
	SRC_MLFO3 = 1 + core::MSRC_LFO3,
	SRC_ENV = 1 + core::MSRC_ENV,  // per voice
	SRC_VEL = 1 + core::MSRC_VEL,  // per voice
	SRC_RNDNOTE = 1 + core::MSRC_RNDNOTE,  // per voice
	SRC_RNDSTEP = 1 + core::MSRC_RNDSTEP,
	SRC_MACRO1 = 1 + core::MSRC_MACRO1,  // the rack's macros
	// (fusion) NOTE and STRIP are the common piece's now (corr flux F17): one
	// line each in the list, ONDE computes them per voice (NOTE: the voice's key).
	SRC_NOTE = 1 + core::MSRC_NOTE,  // per voice
	SRC_STRIP = 1 + core::MSRC_STRIP,
	SRC_OWN = 1 + kCommonSources,  // ONDE's own, after the common piece's
	SRC_LFO1 = SRC_OWN, SRC_LFO2, SRC_LFO3, SRC_LFO4, SRC_ENV1, SRC_ENV2, SRC_ENV3,
	SRC_RANDOM, SRC_M1, SRC_M2, SRC_M3, SRC_M4,
	SRC_COUNT_OLD,  // (lot1512 atelier) the sources of before end here (MUTATE of before stays under)
	SRC_LFO5 = SRC_COUNT_OLD, SRC_LFO6, SRC_LFO7, SRC_LFO8, SRC_ENV4, SRC_M5, SRC_M6, SRC_M7, SRC_M8,
	SRC_COUNT
};
static_assert(SRC_COUNT - SRC_OWN <= 24, "ONDE's own sources: a bit each in Engine::used");
constexpr const char* kOwnSourceNames[SRC_COUNT - SRC_OWN] = {"VLFO 1", "VLFO 2", "VLFO 3", "VLFO 4", "ENV 1", "ENV 2", "ENV 3",
                                                             "RANDOM", "SND M1", "SND M2", "SND M3", "SND M4",
                                                             "VLFO 5", "VLFO 6", "VLFO 7", "VLFO 8", "ENV 4", "SND M5", "SND M6", "SND M7", "SND M8"};
/// (lot1512 atelier) VLFO `l` (0..7) and ENV `e` (0..3), SND M `m` (0..7) as sources.
constexpr int lfoSource(int l) { return l < kLfos ? SRC_LFO1 + l : SRC_LFO5 + (l - kLfos); }
constexpr int envSource(int e) { return e < kEnvs ? SRC_ENV1 + e : SRC_ENV4; }
constexpr int macroSource(int m) { return m < kMacros ? SRC_M1 + m : SRC_M5 + (m - kMacros); }
// (corr2 onde, O1) ONDE's own sources by key in the patch (Canopee's sounds,
// OndeHost::writeKeys): the place of a source in the list moves when the
// common piece grows (its sources come first), its key never does. The common
// piece's by its own keys (core::kModSourceKeysEvery, the routes' keys).
constexpr const char* kOwnSourceKeys[SRC_COUNT - SRC_OWN] = {"ONDE.VLFO1", "ONDE.VLFO2", "ONDE.VLFO3", "ONDE.VLFO4", "ONDE.ENV1",
                                                            "ONDE.ENV2", "ONDE.ENV3", "ONDE.RANDOM", "ONDE.SNDM1", "ONDE.SNDM2",
                                                            "ONDE.SNDM3", "ONDE.SNDM4",
                                                            "ONDE.VLFO5", "ONDE.VLFO6", "ONDE.VLFO7", "ONDE.VLFO8", "ONDE.ENV4",
                                                            "ONDE.SNDM5", "ONDE.SNDM6", "ONDE.SNDM7", "ONDE.SNDM8"};
/// (corr2 onde, O1) The common piece as ONDE was installed with (14/12, 28701744):
/// a sound saved then numbers its sources 1..68 the common piece's, 69..80 ONDE's own.
constexpr int kCommonSources1412 = 68;
static_assert(kCommonSources >= kCommonSources1412, "ONDE: the common piece only grows");
/// (corr2 onde, O9, U45) On ONDE the common LFO 2 / LFO 3 / ENV say they are the
/// common piece's ("LFO C2", "LFO C3", "ENV C"): ONDE has its VLFO 1-4 and ENV 1-3.
inline const char* commonNameOnOnde(int m) {
	switch (m) {
		case core::MSRC_LFO2: return "LFO C2";
		case core::MSRC_LFO3: return "LFO C3";
		case core::MSRC_ENV: return "ENV C";
		default: return core::kModSourceNamesEvery[m];
	}
}
/// The name of source `s` (the common piece's own name for its sources, but O9's three).
inline const char* sourceName(int s) {
	if (s <= SRC_OFF || s >= SRC_COUNT)
		return "--";
	return s < SRC_OWN ? commonNameOnOnde(s - 1) : kOwnSourceNames[s - SRC_OWN];
}
/// (corr2 onde, O1) The key of source `s` ("" = OFF).
inline const char* sourceKey(int s) {
	if (s <= SRC_OFF || s >= SRC_COUNT)
		return "";
	return s < SRC_OWN ? core::kModSourceKeysEvery[s - 1] : kOwnSourceKeys[s - SRC_OWN];
}
/// The source of `key` today, -1 = no such key (a source this build has not).
inline int sourceOfKey(const char* key) {
	if (!key || !key[0])
		return SRC_OFF;
	for (int i = 0; i < SRC_COUNT - SRC_OWN; i++)
		if (!std::strcmp(key, kOwnSourceKeys[i]))
			return SRC_OWN + i;
	int m = core::modSourceOfKey(key);
	return m >= 0 ? 1 + m : -1;
}
/// A source as a sound of 14/12 numbered it (saved before the keys), today's number.
inline int sourceOf1412(int n) {
	if (n <= SRC_OFF)
		return SRC_OFF;
	if (n <= kCommonSources1412)
		return n;  // the common piece only grows at its end: its first 68 keep their places
	int own = n - (1 + kCommonSources1412);
	return own < SRC_COUNT - SRC_OWN ? SRC_OWN + own : SRC_OFF;
}
// (corr2 onde, O2) THE ORDER OF THE MATRIX's Source encoder, in families: ONDE's
// own first (what a wavetable is modulated with), next to the default VEL;
// Shift + the encoder = the first of the next family.
//   OFF | VEL | ENV 1-3 | VLFO 1-4 | RANDOM, SND M1-4 | PRESS, ENV C, RND NOTE, NOTE,
//   STRIP (per voice) | LFO, LFO C2, LFO C3, RACK LFO, KICK, RND STEP | MACRO 1-8 |
//   the other machines | SEVE | LUCIOLE | what the common piece adds later
struct SourceOrder {
	int at[SRC_COUNT];      // the source at place i
	int rank[SRC_COUNT];    // the place of source s
	int family[SRC_COUNT];  // the family of the source at place i
};
inline const SourceOrder& sourceOrder() {
	static SourceOrder o;
	static qt::Built built{false};
	if (built)
		return o;
	int n = 0, fam = 0;
	bool used[SRC_COUNT] = {};
	auto put = [&](int s) {
		if (s < 0 || s >= SRC_COUNT || used[s])
			return;
		used[s] = true;
		o.family[n] = fam;
		o.at[n++] = s;
	};
	put(SRC_OFF);
	fam++;
	put(SRC_VEL);
	fam++;
	for (int s = SRC_ENV1; s <= SRC_ENV3; s++)
		put(s);
	fam++;
	for (int s = SRC_LFO1; s <= SRC_LFO4; s++)
		put(s);
	fam++;
	put(SRC_RANDOM);
	for (int s = SRC_M1; s <= SRC_M4; s++)
		put(s);
	// (lot1512 atelier) in the family of M1-4 (Shift jumps as before) the new ones after (the detents of before kept): M5-8, ENV 4, VLFO 5-8
	for (int s = SRC_M5; s <= SRC_M8; s++)
		put(s);
	put(SRC_ENV4);
	for (int s = SRC_LFO5; s <= SRC_LFO8; s++)
		put(s);
	fam++;
	put(SRC_PRESS);
	put(SRC_ENV);
	put(SRC_RNDNOTE);
	put(SRC_NOTE);
	put(SRC_STRIP);
	fam++;
	put(SRC_MLFO);
	put(SRC_MLFO2);
	put(SRC_MLFO3);
	put(SRC_RACKLFO);
	put(SRC_KICK);
	put(SRC_RNDSTEP);
	fam++;
	for (int k = 0; k < core::kRackMacroValues; k++)
		put(SRC_MACRO1 + k);
	fam++;
	for (int k = 0; k < core::kRackMachines; k++)  // (familles) the ENV of the 17 machines, then their LFO: two families
		put(1 + core::otherSource(k));
	fam++;
	for (int k = 0; k < core::kRackMachines; k++)
		put(1 + core::otherSource(k) + 1);
	fam++;
	for (int k = 0; k < core::kSeveSources; k++)
		put(1 + core::seveSource(k));
	fam++;
	for (int k = 0; k < core::kLucioleValues; k++)
		put(1 + core::MSRC_LUC1 + k);
	fam++;
	for (int s = 1; s < SRC_COUNT; s++)  // what the common piece adds after
		put(s);
	for (int i = 0; i < SRC_COUNT; i++)
		o.rank[o.at[i]] = i;
	built = true;
	return o;
}
/// (corr2 onde, O2) Source `s` turned `delta` detents on the MATRIX (one a
/// detent, in sourceOrder); `family`: the first of the next / previous family.
inline int sourceStep(int s, int delta, bool family) {
	const SourceOrder& o = sourceOrder();
	if (s < 0 || s >= SRC_COUNT)
		s = SRC_OFF;
	int i = o.rank[s];
	int dir = delta > 0 ? 1 : -1;
	if (!family) {
		i += dir;
		return o.at[i < 0 ? 0 : (i >= SRC_COUNT ? SRC_COUNT - 1 : i)];
	}
	int f = o.family[i];
	if (dir > 0) {
		while (i < SRC_COUNT - 1 && o.family[i] == f)
			i++;
		return o.family[i] == f ? s : o.at[i];  // (familles) the last family: it stays
	}
	// back: the first of the family before ((familles) at once, as every long list)
	int b = i;
	while (b > 0 && o.family[b] == f)
		b--;
	if (o.family[b] != f) {
		i = b;
		int g = o.family[i];
		while (i > 0 && o.family[i - 1] == g)
			i--;
		return o.at[i];
	}
	return s;
}
inline const char* sourceSteps() {
	static std::string t;
	static qt::Built built{false};
	if (!built) {
		for (int i = 0; i < SRC_COUNT; i++) {
			if (i)
				t += '|';
			t += sourceName(i);
		}
		built = true;
	}
	return t.c_str();
}
/// A source computed per voice (the others: the machine's, Engine::common).
constexpr bool sourcePerVoice(int s) { return s == SRC_PRESS || s == SRC_ENV || s == SRC_VEL || s == SRC_RNDNOTE || s == SRC_NOTE || s == SRC_STRIP || s >= SRC_OWN; }
/// (inserts6) A source that swings by itself, a cycle or a drift: any LFO, RANDOM.
inline bool sourceSwings(int s) {
	return (s >= SRC_LFO1 && s <= SRC_LFO4) || (s >= SRC_LFO5 && s <= SRC_LFO8) || s == SRC_RANDOM || (s > SRC_OFF && s < SRC_OWN && std::strstr(sourceName(s), "LFO") != nullptr);
}
/// Sources that swing both ways (-1..1); the others 0..1.
inline bool sourceBipolar(int s) {
	if ((s >= SRC_LFO1 && s <= SRC_LFO4) || (s >= SRC_LFO5 && s <= SRC_LFO8) || s == SRC_NOTE || s == SRC_RANDOM || s == SRC_RNDNOTE || s == SRC_RNDSTEP || s == SRC_MLFO ||
	    s == SRC_MLFO2 || s == SRC_MLFO3 || s == SRC_RACKLFO)
		return true;
	return s > SRC_OFF && s < SRC_OWN && std::strstr(sourceName(s), "LFO") != nullptr;  // another machine's LFO 2
}
/// Bit of source `s` in Engine::used: ONDE's own and the per-voice ones each
/// their own, the machine's together.
constexpr uint32_t sourceBit(int s) {
	return s >= SRC_OWN ? (1u << (8 + s - SRC_OWN)) : s == SRC_NOTE ? (1u << 6) : s == SRC_STRIP ? (1u << 7) : (s == SRC_PRESS ? 1u : s == SRC_ENV ? 2u : s == SRC_VEL ? 4u : s == SRC_RNDNOTE ? 8u : 16u);
}

/// The destinations, in the order the encoder turns them: the param each moves
/// (kPitch: the pitch; -1: none) and its short name.
struct Dest {
	int param;
	const char* name;
};
constexpr int kDestCountOld = 2 + 10 * kOsc + 3 + 8 + 3 + kLfos + kLinks + 2 * kOsc + 2;
// (lot1512 atelier) after them: L5-8 Rate, O1-3 Morph, F1 / F2 Morph
constexpr int kDestCount = kDestCountOld + (kLfosAll - kLfos) + kOsc + 2;
inline const Dest* dests() {
	static Dest d[kDestCount];
	static qt::Built built{false};
	if (built)
		return d;
	static const char* const kOscNames[kOsc][10] = {
		{"O1 Lvl", "O1 Pos", "O1 Warp", "O1 Spec", "O1 Det", "O1 Blnd", "O1 Sprd", "O1 Semi", "O1 Fine", "O1 Pan"},
		{"O2 Lvl", "O2 Pos", "O2 Warp", "O2 Spec", "O2 Det", "O2 Blnd", "O2 Sprd", "O2 Semi", "O2 Fine", "O2 Pan"},
		{"O3 Lvl", "O3 Pos", "O3 Warp", "O3 Spec", "O3 Det", "O3 Blnd", "O3 Sprd", "O3 Semi", "O3 Fine", "O3 Pan"}};
	static const int kOscParams[10] = {OP_LEVEL, OP_POS, OP_WARPAMT, OP_SPECTAMT, OP_DETUNE, OP_BLEND, OP_SPREAD, OP_SEMI, OP_FINE, OP_PAN};
	static const char* const kLinkNames[kLinks] = {"Amt 1", "Amt 2", "Amt 3", "Amt 4", "Amt 5", "Amt 6", "Amt 7", "Amt 8",
	                                               "Amt 9", "Amt 10", "Amt 11", "Amt 12", "Amt 13", "Amt 14", "Amt 15", "Amt 16"};
	static const char* const kLfoNames[kLfos] = {"L1 Rate", "L2 Rate", "L3 Rate", "L4 Rate"};
	int n = 0;
	d[n++] = {-1, "--"};
	d[n++] = {kPitch, "PITCH"};
	for (int k = 0; k < kOsc; k++)
		for (int j = 0; j < 10; j++)
			d[n++] = {oscP(k, kOscParams[j]), kOscNames[k][j]};
	d[n++] = {P_SUBLVL, "Sub Lvl"};
	d[n++] = {P_NOISE, "Noise"};
	d[n++] = {P_NOISECOLOR, "N Color"};
	const char* const kF[8] = {"F1 Cut", "F1 Res", "F1 Drv", "F1 Env", "F2 Cut", "F2 Res", "F2 Drv", "F2 Env"};
	const int kFp[4] = {FP_CUTOFF, FP_RESO, FP_DRIVE, FP_ENVAMT};
	for (int f = 0; f < 2; f++)
		for (int j = 0; j < 4; j++)
			d[n++] = {filtP(f, kFp[j]), kF[f * 4 + j]};
	d[n++] = {P_FMIX, "F Mix"};
	d[n++] = {P_FSPREAD, "F Sprd"};
	d[n++] = {P_LEVEL, "Level"};
	for (int i = 0; i < kLfos; i++)
		d[n++] = {lfoP(i, LF_RATE), kLfoNames[i]};
	for (int i = 0; i < kLinks; i++)
		d[n++] = {linkP(i, LK_AMT), kLinkNames[i]};
	// (the wavefolder) at the end: the destinations of before keep their numbers.
	static const char* const kFoldNames[2 * kOsc + 2] = {"O1 Fold", "O1 Symm", "O2 Fold", "O2 Symm", "O3 Fold", "O3 Symm", "Fold", "Fold Sym"};
	for (int j = 0; j < 2 * kOsc; j++)
		d[n++] = {P_OFOLD + j, kFoldNames[j]};
	d[n++] = {P_FOLD, kFoldNames[2 * kOsc]};
	d[n++] = {P_FOLDSYM, kFoldNames[2 * kOsc + 1]};
	// (lot1512 atelier) at the end: the destinations of before keep their numbers.
	static const char* const kLfoNamesX[kLfosAll - kLfos] = {"L5 Rate", "L6 Rate", "L7 Rate", "L8 Rate"};
	for (int i = kLfos; i < kLfosAll; i++)
		d[n++] = {lfoP(i, LF_RATE), kLfoNamesX[i - kLfos]};
	static const char* const kMorphNames[kOsc] = {"O1 Morph", "O2 Morph", "O3 Morph"};
	for (int k = 0; k < kOsc; k++)
		d[n++] = {P_TMORPH + k, kMorphNames[k]};
	d[n++] = {P_FMORPH, "F1 Morph"};
	d[n++] = {P_FMORPH + 1, "F2 Morph"};
	built = true;
	return d;
}
/// The destination index of param `p` (kPitch for the pitch), 0 = none.
inline int destOf(int p) {
	const Dest* d = dests();
	for (int i = 1; i < kDestCount; i++)
		if (d[i].param == p)
			return i;
	return 0;
}
// --- (inserts6) the links as a sound holds them (P_COUNT values) -----------------------------
inline bool linkEmpty(const float* v, int i) {
	return v[linkP(i, LK_SRC)] == 0.f && v[linkP(i, LK_DST)] == 0.f && v[linkP(i, LK_AMT)] == 0.f && v[linkP(i, LK_CURVE)] == 0.f && v[P_LINKAUX + i] == 0.f;
}
/// Link `i` deleted (source OFF, destination --, amount 0, curve and AUX at their
/// defaults), and with it the links that moved its amount: alone they would do
/// nothing, then move whatever link takes the place. The number of links gone.
inline int deleteLink(float* v, int i) {
	if (i < 0 || i >= kLinks || linkEmpty(v, i))
		return 0;
	for (int k = 0; k < LK_COUNT; k++)
		v[linkP(i, k)] = 0.f;
	v[P_LINKAUX + i] = 0.f;
	int n = 1;
	const int on = destOf(linkP(i, LK_AMT));
	for (int j = 0; j < kLinks; j++)
		if (static_cast<int>(std::lround(v[linkP(j, LK_DST)])) == on)
			n += deleteLink(v, j);
	return n;
}
inline void deletedText(int i, int n, char* out, size_t size) {
	if (n > 1)
		std::snprintf(out, size, "L%d deleted, +%d on its amount", i + 1, n - 1);
	else
		std::snprintf(out, size, "L%d deleted", i + 1);
}
/// (atgen) Every link onto param `p` deleted, and with them those that moved their amounts;
/// how many went. The value of `p` stays.
inline int deleteLinksTo(float* v, int p) {
	const int on = destOf(p);
	int n = 0;
	for (int i = 0; on > 0 && i < kLinks; i++)
		if (static_cast<int>(std::lround(v[linkP(i, LK_DST)])) == on)
			n += deleteLink(v, i);
	return n;
}
/// (atgen) Delete held + the encoder of a setting: the links onto it go, it does not move
/// itself, however long the turn. One a surface; release() when Delete is let go.
struct UnlinkTurn {
	int done = -1;  // the setting already cleared by this Delete: its next detents say nothing
	void release() { done = -1; }
	/// After `n` links went from param `p`: true = `out` is to be said.
	bool text(int p, const char* name, int n, char* out, size_t size) {
		if (n <= 0 && done == p)
			return false;
		done = p;
		if (n > 0)
			std::snprintf(out, size, "%.12s: %d link%s deleted", name, n, n > 1 ? "s" : "");
		else
			std::snprintf(out, size, "%.12s: no link", name);
		return true;
	}
};
/// MUTATE and the links from an LFO (or RANDOM) to PITCH: GEN draws a vibrato of 0.05 to
/// 0.15 semitone (PITCH is 24 wide), MUTATE's step on an amount is a hundred times that and
/// put the sound out of tune. After it (`was`: before, `v`: after) such a link, with the
/// links that move its amount, stays within kVibratoMax; one that went further already (by
/// the hand, the pressure's of GEN) is left as it was. Its sources stay. The envelopes on
/// PITCH (the zaps) are free.
constexpr float kVibratoMax = 0.25f / 24.f;
inline void holdVibrato(const float* was, float* v) {
	auto at = [](const float* x, int p) { return static_cast<int>(std::lround(x[p])); };
	const int pitch = destOf(kPitch);
	for (int i = 0; i < kLinks; i++) {
		if (at(was, linkP(i, LK_DST)) != pitch || at(was, linkP(i, LK_SRC)) == SRC_OFF)
			continue;
		if (!sourceSwings(at(was, linkP(i, LK_SRC)))) {  // a zap stays one: no LFO at its amount
			if (sourceSwings(at(v, linkP(i, LK_SRC))))
				v[linkP(i, LK_SRC)] = was[linkP(i, LK_SRC)];
			continue;
		}
		uint32_t in = 1u << i;  // the link, those on its amount, those on theirs
		for (bool more = true; more;) {
			more = false;
			for (int j = 0; j < kLinks; j++) {
				if (((in >> j) & 1u) || at(was, linkP(j, LK_SRC)) == SRC_OFF)
					continue;
				for (int k = 0; k < kLinks; k++)
					if (((in >> k) & 1u) && at(was, linkP(j, LK_DST)) == destOf(linkP(k, LK_AMT))) {
						in |= 1u << j;
						more = true;
						break;
					}
			}
		}
		float before = 0.f, after = 0.f;
		for (int j = 0; j < kLinks; j++)
			if ((in >> j) & 1u) {
				v[linkP(j, LK_SRC)] = was[linkP(j, LK_SRC)];
				before += std::fabs(was[linkP(j, LK_AMT)]);
				after += std::fabs(v[linkP(j, LK_AMT)]);
			}
		for (int j = 0; j < kLinks; j++)
			if ((in >> j) & 1u) {
				float& a = v[linkP(j, LK_AMT)];
				a = before > kVibratoMax ? was[linkP(j, LK_AMT)] : (after > kVibratoMax ? a * kVibratoMax / after : a);
			}
	}
}
inline const char* destSteps() {
	static std::string s;
	static qt::Built built{false};
	if (!built) {
		for (int i = 0; i < kDestCount; i++) {
			if (i)
				s += '|';
			s += dests()[i].name;
		}
		built = true;
	}
	return s.c_str();
}

// --- (lot2012 onde) the drive's types -----------------------------------------------------------
// Each filter's Drive with a TYPE (core/Drive.hpp: SOFT HARD RECTIFY DIGITAL SHAPER
// FUZZ FOLD TUBE STACK) and a place (before / after the filter), one switch as
// RACINE's AMPLI encoder 8: SOFT>F, F>SOFT, HARD>F, F>HARD ... SOFT is ONDE's own
// curve (driveIt); the others core::drive::Stage (2x, ADAA, the level kept).
constexpr int kDrivePlaces = 2 * core::drive::kTypes;
constexpr const char* kDriveShort[core::drive::kTypes] = {"SOFT", "HARD", "RECT", "DIGI", "SHAPE", "FUZZ", "FOLD", "TUBE", "STACK"};
inline const char* driveSteps() {
	static std::string s;
	static qt::Built built{false};
	if (!built) {
		for (int i = 0; i < kDrivePlaces; i++) {
			if (i)
				s += '|';
			s += i & 1 ? std::string("F>") + kDriveShort[i / 2] : std::string(kDriveShort[i / 2]) + ">F";
		}
		built = true;
	}
	return s.c_str();
}

/// The table of params (built once: on the thread that builds the first engine).
inline const ParamDef* params() {
	static ParamDef t[P_COUNT];
	static qt::Built built{false};
	if (built)
		return t;
	using namespace core;
	destSteps();
	// (lot1512 atelier) after USER 1-8: sixteen house tables more, then GEN 1-2 (the machine's)
	static constexpr const char* tableSteps = "ANALOG|PWM|VOWELS|CHOIR|GROWL|METAL|FM|FM 3:1|STRINGS|BELLS|SYNC|FOLD|DIGITAL|ORGAN|COMB|GRIT|USER 1|USER 2|USER 3|USER 4|USER 5|USER 6|USER 7|USER 8|"
	                         "SUB|REESE|HOOVER|ACID|WARMPAD|GLASS|AIR|SAW+OCT|VOX AH|VOX OO|FM BELL|BARS|GONG|NOISE|DIGI NZ|PLUCK|GEN 1|GEN 2|DRAWN";  // (lot2012 atelier3) DRAWN
	static_assert(core::families::covers(core::families::kTableVocab, tableSteps), "a table without a family (core/Families.hpp kTableWords)");
	static_assert(core::families::covers(core::families::kFilterVocab, kFiltSteps), "a filter without a family (core/Families.hpp kFilterWords)");
	for (int k = 0; k < kOsc; k++) {
		ParamDef* o = t + oscP(k, 0);
		o[OP_LEVEL] = {"Level", 0.f, 1.f, k == 0 ? 0.8f : 0.f, false, DEV_PERCENT, nullptr};
		o[OP_TABLE] = {"Table", 0.f, static_cast<float>(kTableChoices - 1), static_cast<float>(k == 2 ? 2 : 0), true, DEV_SWITCH, tableSteps};
		o[OP_POS] = {"Pos", 0.f, 1.f, k == 0 ? 0.5f : 0.f, false, DEV_PERCENT, nullptr};
		o[OP_WARP] = {"Warp", 0.f, static_cast<float>(W_ALL - 1), 0.f, true, DEV_SWITCH, kWarpSteps};
		o[OP_WARPAMT] = {"WarpAmt", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
		o[OP_SPECT] = {"Spectr", 0.f, static_cast<float>(S_ALL - 1), 0.f, true, DEV_SWITCH, kSpectSteps};
		o[OP_SPECTAMT] = {"SpecAmt", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
		o[OP_UNISON] = {"Unison", 1.f, static_cast<float>(kUni), 1.f, true, DEV_NUMBER, nullptr};
		o[OP_DETUNE] = {"Detune", 0.f, 1.f, 0.25f, false, DEV_PERCENT, nullptr};
		o[OP_BLEND] = {"Blend", 0.f, 1.f, 0.7f, false, DEV_PERCENT, nullptr};
		o[OP_SPREAD] = {"Spread", 0.f, 1.f, 0.7f, false, DEV_PERCENT, nullptr};
		o[OP_PHASE] = {"Phase", 0.f, 1.f, 1.f, false, DEV_PERCENT, nullptr};
		o[OP_OCT] = {"Octave", -3.f, 3.f, 0.f, true, DEV_NUMBER, nullptr};
		o[OP_SEMI] = {"Semi", -12.f, 12.f, 0.f, true, DEV_NUMBER, nullptr};
		o[OP_FINE] = {"Fine", -1.f, 1.f, 0.f, false, DEV_BIPOLAR, nullptr};
		o[OP_PAN] = {"Pan", -1.f, 1.f, 0.f, false, DEV_BIPOLAR, nullptr};
	}
	t[P_SUBLVL] = {"Sub", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_SUBWAVE] = {"SubWave", 0.f, 1.f, 0.f, true, DEV_SWITCH, "SINE|SQUARE"};
	t[P_SUBOCT] = {"Sub Oct", 0.f, 1.f, 0.f, true, DEV_SWITCH, "-1 OCT|-2 OCT"};
	t[P_NOISE] = {"Noise", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_NOISETYPE] = {"N Type", 0.f, static_cast<float>(kNoiseAll - 1), 0.f, true, DEV_SWITCH, kNoiseSteps};
	t[P_NOISECOLOR] = {"Color", 0.f, 1.f, 0.6f, false, DEV_PERCENT, nullptr};
	t[P_GLIDE] = {"Glide", 0.f, 1.f, 0.f, false, DEV_DIAL, nullptr};
	t[P_TUNE] = {"Tune", -1.f, 1.f, 0.f, false, DEV_BIPOLAR, nullptr};
	for (int f = 0; f < 2; f++) {
		ParamDef* p = t + filtP(f, 0);
		p[FP_TYPE] = {"Filter", 0.f, static_cast<float>(F_ALL - 1), static_cast<float>(f == 0 ? F_LADDER : F_OFF), true, DEV_SWITCH, kFiltSteps};
		p[FP_CUTOFF] = {"Cutoff", 0.f, 1.f, f == 0 ? 0.78f : 0.6f, false, DEV_DIAL, nullptr};
		p[FP_RESO] = {"Reso", 0.f, 1.f, 0.15f, false, DEV_PERCENT, nullptr};
		p[FP_DRIVE] = {"Drive", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
		p[FP_KEYTRK] = {"Key Trk", 0.f, 1.f, 0.5f, false, DEV_PERCENT, nullptr};
		p[FP_ENVAMT] = {"Env Amt", -1.f, 1.f, f == 0 ? 0.2f : 0.f, false, DEV_BIPOLAR, nullptr};
	}
	t[P_ROUTE] = {"Route", 0.f, static_cast<float>(RT_COUNT - 1), 0.f, true, DEV_SWITCH, kRouteSteps};
	t[P_LEVEL] = {"Level", 0.f, 1.f, 0.7f, false, DEV_PERCENT, nullptr};
	t[P_FMIX] = {"F Mix", 0.f, 1.f, 0.5f, false, DEV_PERCENT, nullptr};
	t[P_FSPREAD] = {"FSpread", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	// (corr2 onde, O8) the words of every machine (core/Words.hpp): ENV 1 the amp's,
	// ENV 2 the filter's (Env Amt), ENV 3 alone on its page
	static const char* const kEnvNames[kEnvs][4] = {{"Attack", "Decay", "Sustain", "Release"},
	                                                {"F Atk", "F Decay", "F Sustn", "F Rel"},
	                                                {"Attack", "Decay", "Sustain", "Release"}};
	static const float kEnvDef[kEnvs][4] = {{0.05f, 0.5f, 0.8f, 0.35f}, {0.0f, 0.4f, 0.3f, 0.35f}, {0.45f, 0.5f, 0.5f, 0.5f}};
	for (int e = 0; e < kEnvs; e++)
		for (int k = 0; k < 4; k++)
			t[envP(e, k)] = {kEnvNames[e][k], 0.f, 1.f, kEnvDef[e][k], false, k == 2 ? DEV_PERCENT : DEV_DIAL, nullptr};
	t[P_CRV1] = {"Curve 1", -1.f, 1.f, 0.5f, false, DEV_BIPOLAR, nullptr};
	t[P_CRV2] = {"Curve 2", -1.f, 1.f, 0.5f, false, DEV_BIPOLAR, nullptr};
	t[P_CRV3] = {"Curve 3", -1.f, 1.f, 0.f, false, DEV_BIPOLAR, nullptr};
	t[P_VELAMP] = {"Vel>Amp", 0.f, 1.f, 0.5f, false, DEV_PERCENT, nullptr};
	// (corr2 onde, O8) not a bare "Rate 1": "L1 Rate" (LFO 1's; 7 letters, a space before the
	// next column), two LFOs a page
	static const char* const kLfoN[kLfos][LF_COUNT] = {{"Shape 1", "L1 Rate", "Mode 1", "Fade 1"},
	                                                  {"Shape 2", "L2 Rate", "Mode 2", "Fade 2"},
	                                                  {"Shape 3", "L3 Rate", "Mode 3", "Fade 3"},
	                                                  {"Shape 4", "L4 Rate", "Mode 4", "Fade 4"}};
	for (int i = 0; i < kLfos; i++) {
		t[lfoP(i, LF_SHAPE)] = {kLfoN[i][0], 0.f, static_cast<float>(SH_ALL - 1), 0.f, true, DEV_SWITCH, kShapeSteps};
		t[lfoP(i, LF_RATE)] = {kLfoN[i][1], 0.f, 1.f, 0.4f, false, DEV_DIAL, nullptr};
		t[lfoP(i, LF_MODE)] = {kLfoN[i][2], 0.f, static_cast<float>(LM_COUNT - 1), static_cast<float>(i == 0 ? LM_FREE : LM_RETRIG), true, DEV_SWITCH, kModeSteps};
		t[lfoP(i, LF_FADE)] = {kLfoN[i][3], 0.f, 1.f, 0.f, false, DEV_DIAL, nullptr};
	}
	t[P_M1] = {"Snd M1", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_M2] = {"Snd M2", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_M3] = {"Snd M3", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_M4] = {"Snd M4", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_QUALITY] = {"Quality", 0.f, static_cast<float>(Q_COUNT - 1), static_cast<float>(Q_NORMAL), true, DEV_SWITCH, "ECO|NORMAL|HIGH"};
	t[P_DRIFT] = {"Drift", 0.f, 1.f, 0.1f, false, DEV_PERCENT, nullptr};
	t[P_WIDTH] = {"Width", 0.f, 1.f, 0.5f, false, DEV_PERCENT, nullptr};
	t[P_LEGATO] = {"Legato", 0.f, 2.f, 0.f, true, DEV_SWITCH, "POLY|LEGATO|MONO"};  // (lot1512 atelier) MONO: an attack at each note
	t[P_LINK] = {"Link", 0.f, static_cast<float>(kLinks - 1), 0.f, true, DEV_NUMBER, nullptr};
	t[P_RNDRATE] = {"RndRate", 0.f, 1.f, 0.4f, false, DEV_DIAL, nullptr};
	t[P_RNDSMOOTH] = {"RndSmth", 0.f, 1.f, 0.5f, false, DEV_PERCENT, nullptr};
	t[P_LFOSEED] = {"LFOSeed", 0.f, 255.f, 0.f, true, DEV_NUMBER, nullptr};
	static const char* const kFoldN[kOsc][2] = {{"Fold 1", "Symm 1"}, {"Fold 2", "Symm 2"}, {"Fold 3", "Symm 3"}};
	for (int k = 0; k < kOsc; k++) {
		t[foldP(k, 0)] = {kFoldN[k][0], 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
		t[foldP(k, 1)] = {kFoldN[k][1], -1.f, 1.f, 0.f, false, DEV_BIPOLAR, nullptr};
	}
	t[P_FOLD] = {"MixFold", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_FOLDSYM] = {"MixSymm", -1.f, 1.f, 0.f, false, DEV_BIPOLAR, nullptr};
	for (int i = 0; i < kLinks; i++) {
		t[linkP(i, LK_SRC)] = {"Source", 0.f, static_cast<float>(SRC_COUNT - 1), 0.f, true, DEV_SWITCH, sourceSteps()};
		t[linkP(i, LK_DST)] = {"Dest", 0.f, static_cast<float>(kDestCount - 1), 0.f, true, DEV_SWITCH, destSteps()};
		t[linkP(i, LK_AMT)] = {"Amount", -1.f, 1.f, 0.f, false, DEV_BIPOLAR, nullptr};
		t[linkP(i, LK_CURVE)] = {"Curve", -1.f, 1.f, 0.f, false, DEV_BIPOLAR, nullptr};
	}
	// The default links: velocity and pressure open filter 1 (the brief's "vel > filter").
	t[linkP(0, LK_SRC)].def = SRC_VEL;
	t[linkP(0, LK_DST)].def = static_cast<float>(destOf(filtP(0, FP_CUTOFF)));
	t[linkP(0, LK_AMT)].def = 0.25f;
	t[linkP(1, LK_SRC)].def = SRC_PRESS;
	t[linkP(1, LK_DST)].def = static_cast<float>(destOf(filtP(0, FP_CUTOFF)));
	t[linkP(1, LK_AMT)].def = 0.2f;
	t[P_LAW] = {"Law", 0.f, 1.f, 1.f, true, DEV_NUMBER, nullptr};  // (corr2 onde) on no page
	// (lot1512 atelier) the new options, OFF at their defaults
	t[P_VOICES] = {"Voices", 1.f, static_cast<float>(kVoices), static_cast<float>(kVoicesOld), true, DEV_NUMBER, nullptr};
	static const char* const kUniN[kOsc] = {"Sprd 1", "Sprd 2", "Sprd 3"};
	static const char* const kPhN[kOsc] = {"Start 1", "Start 2", "Start 3"};
	static const char* const kTbN[kOsc] = {"Tbl B 1", "Tbl B 2", "Tbl B 3"};
	static const char* const kMoN[kOsc] = {"Morph 1", "Morph 2", "Morph 3"};
	for (int k = 0; k < kOsc; k++) {
		t[P_UNIMODE + k] = {kUniN[k], 0.f, static_cast<float>(UM_COUNT - 1), 0.f, true, DEV_SWITCH, kUniModeSteps};
		t[P_PHOFF + k] = {kPhN[k], 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
		t[P_TABLEB + k] = {kTbN[k], 0.f, static_cast<float>(kTableChoices - 1), 0.f, true, DEV_SWITCH, tableSteps};
		t[P_TMORPH + k] = {kMoN[k], 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	}
	static const char* const kLfoNX[kLfosAll - kLfos][LF_COUNT] = {{"Shape 5", "L5 Rate", "Mode 5", "Fade 5"},
	                                                               {"Shape 6", "L6 Rate", "Mode 6", "Fade 6"},
	                                                               {"Shape 7", "L7 Rate", "Mode 7", "Fade 7"},
	                                                               {"Shape 8", "L8 Rate", "Mode 8", "Fade 8"}};
	for (int i = kLfos; i < kLfosAll; i++) {
		t[lfoP(i, LF_SHAPE)] = {kLfoNX[i - kLfos][0], 0.f, static_cast<float>(SH_ALL - 1), 0.f, true, DEV_SWITCH, kShapeSteps};
		t[lfoP(i, LF_RATE)] = {kLfoNX[i - kLfos][1], 0.f, 1.f, 0.4f, false, DEV_DIAL, nullptr};
		t[lfoP(i, LF_MODE)] = {kLfoNX[i - kLfos][2], 0.f, static_cast<float>(LM_COUNT - 1), static_cast<float>(LM_RETRIG), true, DEV_SWITCH, kModeSteps};
		t[lfoP(i, LF_FADE)] = {kLfoNX[i - kLfos][3], 0.f, 1.f, 0.f, false, DEV_DIAL, nullptr};
	}
	static const char* const kDlyN[kLfosAll] = {"Delay 1", "Delay 2", "Delay 3", "Delay 4", "Delay 5", "Delay 6", "Delay 7", "Delay 8"};
	static const char* const kSmN[kLfosAll] = {"Smth 1", "Smth 2", "Smth 3", "Smth 4", "Smth 5", "Smth 6", "Smth 7", "Smth 8"};
	for (int i = 0; i < kLfosAll; i++) {
		t[P_LFODLY + i] = {kDlyN[i], 0.f, 1.f, 0.f, false, DEV_DIAL, nullptr};
		t[P_LFOSMTH + i] = {kSmN[i], 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	}
	{
		static const char* const kE4N[4] = {"Attack", "Decay", "Sustain", "Release"};
		static const float kE4D[4] = {0.3f, 0.5f, 0.5f, 0.5f};
		for (int k = 0; k < 4; k++)
			t[P_ENV4 + k] = {kE4N[k], 0.f, 1.f, kE4D[k], false, k == 2 ? DEV_PERCENT : DEV_DIAL, nullptr};
	}
	t[P_CRV4] = {"Curve 4", -1.f, 1.f, 0.f, false, DEV_BIPOLAR, nullptr};
	t[P_ENVMODE] = {"E3 Mode", 0.f, static_cast<float>(EM_COUNT - 1), 0.f, true, DEV_SWITCH, kEnvModeSteps};
	t[P_ENVMODE + 1] = {"E4 Mode", 0.f, static_cast<float>(EM_COUNT - 1), 0.f, true, DEV_SWITCH, kEnvModeSteps};
	t[P_M5] = {"Snd M5", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_M6] = {"Snd M6", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_M7] = {"Snd M7", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_M8] = {"Snd M8", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	for (int i = 0; i < kLinks; i++)
		t[P_LINKAUX + i] = {"Aux", 0.f, static_cast<float>(SRC_COUNT - 1), 0.f, true, DEV_SWITCH, sourceSteps()};
	{
		static char names[2][kCurvePts][9];
		for (int c = 0; c < 2; c++)
			for (int i = 0; i < kCurvePts; i++) {
				std::snprintf(names[c][i], sizeof(names[c][i]), "%c%d", c ? 'B' : 'A', i + 1);
				// the default curve: a ramp down (an envelope of 16 points; an LFO: a saw)
				t[(c ? P_CURVEB : P_CURVEA) + i] = {names[c][i], -1.f, 1.f, 1.f - 2.f * static_cast<float>(i) / (kCurvePts - 1), false, DEV_BIPOLAR, nullptr};
			}
	}
	t[P_FMORPH] = {"F1 Mrph", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_FMORPH + 1] = {"F2 Mrph", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	static const char* const kGtN[2][4] = {{"G1 Kind", "G1 Seed", "G1 A", "G1 B"}, {"G2 Kind", "G2 Seed", "G2 A", "G2 B"}};
	for (int g = 0; g < 2; g++) {
		t[P_GENT + 4 * g + 0] = {kGtN[g][0], 0.f, 5.f, 0.f, true, DEV_SWITCH, "ADDITIV|FORMANT|FM|HARMONIC|SOUND|SAMPLE"};
		t[P_GENT + 4 * g + 1] = {kGtN[g][1], 0.f, 9999.f, 0.f, true, DEV_NUMBER, nullptr};
		t[P_GENT + 4 * g + 2] = {kGtN[g][2], 0.f, 1.f, 0.5f, false, DEV_PERCENT, nullptr};
		t[P_GENT + 4 * g + 3] = {kGtN[g][3], 0.f, 1.f, 0.5f, false, DEV_PERCENT, nullptr};
	}
	t[P_VELCURVE] = {"VelCurv", 0.f, 2.f, 0.f, true, DEV_SWITCH, "LIN|SOFT|HARD"};
	t[P_VSPREAD] = {"V Sprd", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_E4VEL] = {"E4 Vel", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	t[P_FXMIX] = {"FX Mix", 0.f, 1.f, 1.f, false, DEV_PERCENT, nullptr};
	t[P_GLIDEMODE] = {"GlideMd", 0.f, 1.f, 0.f, true, DEV_SWITCH, "ALWAYS|LEGATO"};
	t[P_SHAPES] = {"Shapes", 0.f, 1.f, 1.f, true, DEV_NUMBER, nullptr};  // (lot2012 onde) on no page
	t[P_DRIVEX] = {"DrvTyp1", 0.f, static_cast<float>(kDrivePlaces - 1), 0.f, true, DEV_SWITCH, driveSteps()};  // (lot2012 onde)
	t[P_DRIVEX + 1] = {"DrvTyp2", 0.f, static_cast<float>(kDrivePlaces - 1), 0.f, true, DEV_SWITCH, driveSteps()};
	// (29/12) the folds: what they were at 0
	t[P_FTYPE] = {"FldTyp1", 0.f, 4.f, 0.f, true, DEV_SWITCH, kFoldSteps};
	t[P_FTYPE + 1] = {"FldTyp2", 0.f, 4.f, 0.f, true, DEV_SWITCH, kFoldSteps};
	t[P_FTYPE + 2] = {"FldTyp3", 0.f, 4.f, 0.f, true, DEV_SWITCH, kFoldSteps};
	t[P_FTYPE + 3] = {"MixType", 0.f, 4.f, 0.f, true, DEV_SWITCH, kFoldSteps};
	static_assert(FK_COUNT == 5, "0..4");
	t[P_FPLACE] = {"FoldPos", 0.f, 1.f, 0.f, true, DEV_SWITCH, "PRE|POST"};
	t[P_FENV] = {"FoldEnv", -1.f, 1.f, 0.f, false, DEV_BIPOLAR, nullptr};
	t[P_FVEL] = {"FoldVel", 0.f, 1.f, 0.f, false, DEV_PERCENT, nullptr};
	built = true;
	return t;
}
/// (lot1512 atelier) The top of a stepped param as it was before this lot (a
/// switch of before moved by MUTATE of before stays among the positions of
/// before: a seed of before gives its sound); -1 = unchanged.
inline float topOld(int p) {
	if (p < P_SUBLVL) {
		switch (p % OP_COUNT) {
			case OP_TABLE: return static_cast<float>(kTables + kUserSlots - 1);
			case OP_WARP: return static_cast<float>(W_COUNT - 1);
			case OP_SPECT: return static_cast<float>(S_COUNT - 1);
			default: return -1.f;
		}
	}
	if (p == filtP(0, FP_TYPE) || p == filtP(1, FP_TYPE))
		return static_cast<float>(F_COUNT - 1);
	if (p >= P_LFO && p < P_M1 && (p - P_LFO) % LF_COUNT == LF_SHAPE)
		return static_cast<float>(SH_COUNT - 1);
	if (isLinkSrc(p))
		return static_cast<float>(SRC_COUNT_OLD - 1);
	return -1.f;
}
/// (corrfiltres) The travel of param `p` a link, a MOD, a lock is scaled over: the filters'
/// list grew at its end, its travel stays.
constexpr bool isFiltType(int p) { return p == filtP(0, FP_TYPE) || p == filtP(1, FP_TYPE); }
inline float spanOf(int p) {
	const ParamDef& d = params()[p];
	return isFiltType(p) ? static_cast<float>(kFiltAllOld - 1) : d.hi - d.lo;
}
/// A step's lock (0..1) of param `p` as its value, and back.
inline float lockReal(int p, float v) {
	const ParamDef& d = params()[p];
	if (isFiltType(p))
		return static_cast<float>(core::grownIndex(v, kFiltAllOld, F_ALL));
	const float x = d.lo + v * (d.hi - d.lo);
	return d.stepped ? std::round(x) : x;
}
inline float lockNorm(int p, float x) {
	const ParamDef& d = params()[p];
	if (isFiltType(p))
		return core::grownNorm(static_cast<int>(std::lround(clampf(x, d.lo, d.hi))), kFiltAllOld);
	return d.hi > d.lo ? (x - d.lo) / (d.hi - d.lo) : 0.f;
}
/// The params the link selector, the sounds and GEN leave as they are.
inline bool keptParam(int p) { return p == P_TUNE || p == P_LINK || p == P_QUALITY; }
/// A param that is a setting of the sound (saved, morphed): all but the selector.
inline bool soundParam(int p) { return p >= 0 && p < P_COUNT && p != P_LINK; }

// --- (lot2012 onde) ANALOG's classic shapes ---------------------------------------------------
// Table 0 goes sine > triangle > saw > square > pulse 12 % along Pos: each shape
// pure at 0 / 25 / 50 / 75 / 100 % (P_SHAPES, Bank kAnalogPure). The screen names
// them; a turn of Pos stops on each one it crosses (shapeDetent).
constexpr int kShapes = 5;
constexpr const char* kShapeNames[kShapes] = {"SINE", "TRI", "SAW", "SQUARE", "PULSE"};
constexpr const char* kShapeBetween[kShapes - 1] = {"SIN>TRI", "TRI>SAW", "SAW>SQR", "SQR>PLS"};
inline void shapeText(float x, char* out, size_t n) {
	x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
	const int q = static_cast<int>(std::lround(x * 4.f));
	if (std::fabs(x - 0.25f * static_cast<float>(q)) < 0.005f)
		std::snprintf(out, n, "%s", kShapeNames[q]);
	else
		std::snprintf(out, n, "%s", kShapeBetween[std::min(3, static_cast<int>(x * 4.f))]);
}
/// A turn of Pos on ANALOG from `from` to `to`: the first pure shape on the way stops it.
inline float shapeDetent(float from, float to) {
	const float e = 1e-5f;
	if (to > from) {
		for (int q = 0; q < kShapes; q++) {
			const float s = 0.25f * static_cast<float>(q);
			if (s > from + e && s <= to + e)
				return s;
		}
	}
	else if (to < from) {
		for (int q = kShapes - 1; q >= 0; q--) {
			const float s = 0.25f * static_cast<float>(q);
			if (s < from - e && s >= to - e)
				return s;
		}
	}
	return to;
}
/// A hand on param `p` of sound `v` (to the value `to`): an ANALOG Pos stops on the
/// shapes, and a Pos or a Table of an oscillator on ANALOG makes the sound read the
/// pure shapes (P_SHAPES 1). Returns the value to set. Every host calls it on a turn.
inline float shapesTurn(float* v, int p, float from, float to) {
	if (p < 0 || p >= P_SUBLVL)
		return to;
	const int k = p % OP_COUNT;
	if (k != OP_POS && k != OP_TABLE)
		return to;
	const int table = static_cast<int>(std::lround(k == OP_TABLE ? to : v[p - OP_POS + OP_TABLE]));
	if (table != 0)
		return to;
	v[P_SHAPES] = 1.f;
	return k == OP_POS ? shapeDetent(from, to) : to;
}

/// (29/12) A hand on `p`, a type, a place or a symmetry of a fold that is at 0: the fold to raise so that
/// the gesture is heard (kFoldWoken), or -1.
constexpr float kFoldWoken = 0.35f;
inline int foldToWake(const float* v, int p) {
	int at = -1;
	if (p >= P_FTYPE && p < P_FTYPE + 3)
		at = foldP(p - P_FTYPE, 0);
	else if (p >= P_OFOLD && p < P_FOLD && (p - P_OFOLD) % 2 == 1)
		at = p - 1;
	else if ((p == P_FTYPE + 3 || p == P_FPLACE || p == P_FOLDSYM) && v[P_FENV] == 0.f && v[P_FVEL] == 0.f)
		at = P_FOLD;
	return at >= 0 && v[at] < 0.001f ? at : -1;
}
/// The filter whose drive `p` is (0, 1), -1 when `p` is no Drive (ATELIER's panel:
/// the drive type at a right click on Drive).
inline int driveFilterOf(int p) { return p == filtP(0, FP_DRIVE) ? 0 : (p == filtP(1, FP_DRIVE) ? 1 : -1); }

// --- the pages ------------------------------------------------------------------------------
// (lot1512 atelier) Thirteen pages after the sixteen of before, for the params of
// the lot: ATELIER's (kPagesAll). The hosts keep the sixteen (kPages: CANOPEE
// has 38 tabs at most); there the new params are kept with the sound, on no page.
constexpr int kPages = 16;
constexpr int kPagesAll = 30;
/// (lot2012 drive) FILT DRIVE: each filter's drive type on an encoder of its own
/// (DrvTyp1, DrvTyp2), the last page; the hosts show it after their sixteen, its
/// name puts it in CANOPEE's FILTRE tab (enginePageTab: "FILT").
constexpr int kPageDrive = 29;
constexpr const char* kPageNames[kPagesAll] = {"OSC 1", "OSC 1 UNI", "OSC 2", "OSC 2 UNI", "OSC 3", "OSC 3 UNI", "FOLD", "SUB NOISE", "FILTER 1",
                                            "FILTER 2", "ENV 1 2", "ENV 3", "VLFO 1 2", "VLFO 3 4", "MOD", "MATRIX",
                                            "OSC MORE", "MORPH", "VLFO 5 6", "VLFO 7 8", "VLFO DELAY", "VLFO SMTH", "ENV 4", "MOD 2",
                                            "CURVE A1", "CURVE A2", "CURVE B1", "CURVE B2", "GEN TABLES", "FILT DRIVE"};
#define ONDE_OSC_PAGES(k)                                                                                                     \
	{oscP(k, OP_LEVEL), oscP(k, OP_TABLE), oscP(k, OP_POS), oscP(k, OP_WARP), oscP(k, OP_WARPAMT), oscP(k, OP_SPECT),         \
	 oscP(k, OP_SPECTAMT), oscP(k, OP_UNISON)},                                                                               \
	{oscP(k, OP_DETUNE), oscP(k, OP_BLEND), oscP(k, OP_SPREAD), oscP(k, OP_PHASE), oscP(k, OP_OCT), oscP(k, OP_SEMI),         \
	 oscP(k, OP_FINE), oscP(k, OP_PAN)}
constexpr int kPageParams[kPagesAll][8] = {
	ONDE_OSC_PAGES(0), ONDE_OSC_PAGES(1), ONDE_OSC_PAGES(2),
	{foldP(0, 0), foldP(0, 1), foldP(1, 0), foldP(1, 1), foldP(2, 0), foldP(2, 1), P_FOLD, P_FOLDSYM},
	{P_SUBLVL, P_SUBWAVE, P_SUBOCT, P_NOISE, P_NOISETYPE, P_NOISECOLOR, P_GLIDE, P_TUNE},
	{filtP(0, FP_TYPE), filtP(0, FP_CUTOFF), filtP(0, FP_RESO), filtP(0, FP_DRIVE), filtP(0, FP_KEYTRK), filtP(0, FP_ENVAMT), P_ROUTE, P_LEVEL},
	{filtP(1, FP_TYPE), filtP(1, FP_CUTOFF), filtP(1, FP_RESO), filtP(1, FP_DRIVE), filtP(1, FP_KEYTRK), filtP(1, FP_ENVAMT), P_FMIX, P_FSPREAD},
	{envP(0, 0), envP(0, 1), envP(0, 2), envP(0, 3), envP(1, 0), envP(1, 1), envP(1, 2), envP(1, 3)},
	{envP(2, 0), envP(2, 1), envP(2, 2), envP(2, 3), P_CRV1, P_CRV2, P_CRV3, P_VELAMP},
	{lfoP(0, 0), lfoP(0, 1), lfoP(0, 2), lfoP(0, 3), lfoP(1, 0), lfoP(1, 1), lfoP(1, 2), lfoP(1, 3)},
	{lfoP(2, 0), lfoP(2, 1), lfoP(2, 2), lfoP(2, 3), lfoP(3, 0), lfoP(3, 1), lfoP(3, 2), lfoP(3, 3)},
	{P_M1, P_M2, P_M3, P_M4, P_QUALITY, P_DRIFT, P_WIDTH, P_LEGATO},
	{V_SRC, P_LINK, V_DST, V_AMT, V_CURVE, P_RNDRATE, P_RNDSMOOTH, P_LFOSEED},  // the names of the sources (8 signs) in the wide columns
	// (lot1512 atelier)
	{P_UNIMODE, P_UNIMODE + 1, P_UNIMODE + 2, P_PHOFF, P_PHOFF + 1, P_PHOFF + 2, P_VOICES, P_VELCURVE},
	{P_TABLEB, P_TMORPH, P_TABLEB + 1, P_TMORPH + 1, P_TABLEB + 2, P_TMORPH + 2, P_FMORPH, P_FMORPH + 1},
	{lfoP(4, 0), lfoP(4, 1), lfoP(4, 2), lfoP(4, 3), lfoP(5, 0), lfoP(5, 1), lfoP(5, 2), lfoP(5, 3)},
	{lfoP(6, 0), lfoP(6, 1), lfoP(6, 2), lfoP(6, 3), lfoP(7, 0), lfoP(7, 1), lfoP(7, 2), lfoP(7, 3)},
	{P_LFODLY, P_LFODLY + 1, P_LFODLY + 2, P_LFODLY + 3, P_LFODLY + 4, P_LFODLY + 5, P_LFODLY + 6, P_LFODLY + 7},
	{P_LFOSMTH, P_LFOSMTH + 1, P_LFOSMTH + 2, P_LFOSMTH + 3, P_LFOSMTH + 4, P_LFOSMTH + 5, P_LFOSMTH + 6, P_LFOSMTH + 7},
	{envP(3, 0), envP(3, 1), envP(3, 2), envP(3, 3), P_CRV4, P_E4VEL, P_ENVMODE, P_ENVMODE + 1},
	{P_M5, P_M6, P_M7, P_M8, V_AUX, P_VSPREAD, P_GLIDEMODE, P_FXMIX},
	{P_CURVEA, P_CURVEA + 1, P_CURVEA + 2, P_CURVEA + 3, P_CURVEA + 4, P_CURVEA + 5, P_CURVEA + 6, P_CURVEA + 7},
	{P_CURVEA + 8, P_CURVEA + 9, P_CURVEA + 10, P_CURVEA + 11, P_CURVEA + 12, P_CURVEA + 13, P_CURVEA + 14, P_CURVEA + 15},
	{P_CURVEB, P_CURVEB + 1, P_CURVEB + 2, P_CURVEB + 3, P_CURVEB + 4, P_CURVEB + 5, P_CURVEB + 6, P_CURVEB + 7},
	{P_CURVEB + 8, P_CURVEB + 9, P_CURVEB + 10, P_CURVEB + 11, P_CURVEB + 12, P_CURVEB + 13, P_CURVEB + 14, P_CURVEB + 15},
	{P_GENT, P_GENT + 1, P_GENT + 2, P_GENT + 3, P_GENT + 4, P_GENT + 5, P_GENT + 6, P_GENT + 7},
	{P_DRIVEX, P_DRIVEX + 1, P_FTYPE, P_FTYPE + 1, P_FTYPE + 2, P_FTYPE + 3, P_FPLACE, P_FENV},  // (lot2012 drive) FILT DRIVE; (29/12) the types of the folds
};
#undef ONDE_OSC_PAGES
/// (lot 7) The four envelopes, a page each, for the machines that are ONDE alone (ATELIER, LISIERE): AMP opens on
/// ENV 1 (the loudness), then ENV 2 (the filters), ENV 3 and ENV 4 (MATRIX). The settings of "ENV 1 2", "ENV 3" and
/// "ENV 4" above, all of them, with the level and what ENV 2 does to the filters.
constexpr int kEnvPageParams[kEnvsAll][8] = {
	{envP(0, 0), envP(0, 1), envP(0, 2), envP(0, 3), P_CRV1, P_VELAMP, P_LEVEL, -1},
	{envP(1, 0), envP(1, 1), envP(1, 2), envP(1, 3), P_CRV2, filtP(0, FP_ENVAMT), filtP(1, FP_ENVAMT), -1},
	{envP(2, 0), envP(2, 1), envP(2, 2), envP(2, 3), P_CRV3, P_ENVMODE, -1, -1},
	{envP(3, 0), envP(3, 1), envP(3, 2), envP(3, 3), P_CRV4, P_E4VEL, P_ENVMODE + 1, -1},
};
constexpr const char* kEnvPageNames[kEnvsAll] = {"AMP ENV", "FILTER ENV", "MOD ENV 3", "MOD ENV 4"};
/// The first page: the eight that shape it most.
constexpr int kFirst[8] = {oscP(0, OP_TABLE), oscP(0, OP_POS), oscP(0, OP_WARPAMT), oscP(0, OP_UNISON), oscP(0, OP_DETUNE),
                           filtP(0, FP_CUTOFF), filtP(0, FP_RESO), P_M1};
constexpr const char* kFirstNames[8] = {"Table", "Pos", "WarpAmt", "Unison", "Detune", "Cutoff", "Reso", "Snd M1"};

// --- roles and styles of GEN -------------------------------------------------------------
/// The roles (CANOPEE's categories, ownpoly::Role: the same order).
enum Role { R_PAD, R_STRINGS, R_LEAD, R_BASS, R_KEYS, R_PLUCK, R_BELL, R_BRASS, R_TEXTURE, R_FX, R_COUNT };
/// The styles ONDE knows; a machine brings its own to one of them.
enum Style { ST_PSY, ST_CHILL, ST_TECHNO, ST_FREE, ST_DARK, ST_AMBIENT, ST_COUNT };

// --- the factory sounds ------------------------------------------------------------------
struct Setting {
	int p = -1;
	float v = 0.f;
};
constexpr int kMaxSettings = 40;
struct Factory {
	const char* name;
	Setting s[kMaxSettings];
};

// --- the engine ------------------------------------------------------------------------------
/// (lot1512 atelier) RACINE's circuits (the first F_LP24 - F_MODEL of racine::FilterType) as filters of ONDE (F_MODEL ..):
/// held by the machine (OndeModels.hpp, about 0.6 MB for 16 voices), handed to
/// the engine (Engine::models); without them those types play as LADDER.
/// `slot`: filter f, channel c (2 f + c); `hz` the cutoff, `reso` 0..1, `x` volts.
struct FilterModels {
	virtual ~FilterModels() = default;
	virtual float run(int voice, int slot, int type, float x, float hz, float reso) = 0;
	virtual void reset(int voice) = 0;
	/// (lot2012 lisiere2) The two channels of a filter (`slot` the left one's): the same as two run().
	virtual void run2(int voice, int slot, int type, float xl, float xr, float hzL, float hzR, float reso, float& yl, float& yr) {
		yl = run(voice, slot, type, xl, hzL, reso);
		yr = run(voice, slot + 1, type, xr, hzR, reso);
	}
};

struct Engine {
	float v[P_COUNT] = {};
	float sr = 48000.f;
	float bpm = 120.f;
	float bendSemi = 0.f;
	float handBend = 0.f;  // (corrjeu) semitones, on the notes that sound too (ATELIER's and LISIERE's Shift + strip)
	float strip = 0.f;  // (corr2 onde, O4) no longer read: STRIP is the common piece's (ext[MSRC_STRIP])
	/// The player's tables (USER 1..8), set by the machine (nullptr = none).
	const neurotable::Table* user[kUserSlots] = {};
	const Bank* bank = nullptr;
	// (lot1512 atelier) What the machine may hand: its tables GEN 1-2 (house
	// layout, kFrames frames; nullptr = none: ANALOG) and RACINE's circuits.
	const float* genTable[kGenTables] = {};
	const float* drawnTable = nullptr;  // (lot2012 atelier3) DRAWN, ATELIER's (house layout; nullptr: ANALOG)
	FilterModels* models = nullptr;
	const Textures* tex = nullptr;

	// The offsets the last voice heard had (the display's "~"), in travel.
	float shown[P_COUNT + 1] = {};
	bool shownAny = false;

	struct Env {
		uint8_t stage = 0;  // 0 off, 1 attack, 2 decay (and sustain), 3 release
		float t = 0.f;      // progress in the stage
		float out = 0.f, from = 0.f;
		uint8_t seg = 0;     // (lot1512 atelier, part D) a timed curve: the point it goes to
		bool timed = false;  // that curve's times, taken when the note started
		void on() {
			stage = 1;
			from = out;
			t = 0.f;
		}
		void off() {
			if (stage && stage != 3) {
				stage = 3;
				from = out;
				t = 0.f;
			}
		}
		/// `dt` seconds have passed; times in seconds, `e` the curve's exponent.
		/// (lot1512 atelier) Y: the extended code's copy (its own inlining: the
		/// code of before compiled as it was, its sound to the bit).
		template <bool Y = false>
		float step(float dt, float a, float d, float s, float r, float e) {
			switch (stage) {
				case 1:
					t += dt / a;
					if (t >= 1.f) {
						stage = 2;
						t = 0.f;
						out = 1.f;
					}
					else
						out = from + (1.f - from) * (1.f - powf_(1.f - t, e));
					break;
				case 2:
					if (t < 1.f) {
						t += dt / d;
						float x = t >= 1.f ? 0.f : powf_(1.f - t, e);
						out = s + (1.f - s) * x;
					}
					else
						out = s;
					break;
				case 3:
					t += dt / r;
					if (t >= 1.f) {
						stage = 0;
						out = 0.f;
					}
					else
						out = from * powf_(1.f - t, e);
					break;
				default: out = 0.f; break;
			}
			return out;
		}
	};
	struct Lfo {
		float ph = 0.f, out = 0.f, age = 0.f;
		float held = 0.f, a = 0.f, b = 0.f;  // S&H, SMOOTH: the values of this cycle
		bool done = false;
		float sm = 0.f;        // (lot1512 atelier) SMOOTH: the value smoothed
		bool smOn = false;
	};
	struct FiltCh {
		float s[4] = {};
		float s1 = 0.f, s2 = 0.f;
		float f1[3] = {}, f2[3] = {};
		float comb[4096] = {};
		int at = 0;
		float damp = 0.f;
		void reset() {
			for (float& x : s)
				x = 0.f;
			s1 = s2 = damp = 0.f;
			for (int i = 0; i < 3; i++)
				f1[i] = f2[i] = 0.f;
			std::memset(comb, 0, sizeof(comb));
			at = 0;
		}
	};
	struct Osc {
		int n = 1, grant = 1;
		float ph[kUni] = {}, ph2[kUni] = {};
		float inc[kUni] = {}, gl[kUni] = {}, gr[kUni] = {};
		float drift[kUni] = {};
		Look look, lookB;
		float last = 0.f;    // the mono sample before (FM, RM, PM of another)
		float ap[6][2] = {}; // DISPERSE: the all-pass states
		float lvl = 0.f, lvlTo = 0.f;
		float warpAmt = 0.f, spectAmt = 0.f, k = 1.f, inc2 = 1.f, qs = 1.f, depth = 0.f, gainB = 1.f, syncR = 1.f;
		Fold fold;
		float fg = 1.f, fw = 0.f, fb = 0.f;  // its fold this block: gain, blend, symmetry
		int ft = 0;                          // (29/12) and its type
		int warp = 0, spect = 0;
		bool on = false;
		// (lot1512 atelier) the second table (Morph), PWM's distance, RANDOM's offsets
		Look lookM;
		float morph = 0.f, pw = 0.5f;
		float rr[kUni] = {};
		/// The table read at `x`: table A, or A morphed to B.
		float rd(float x) const {
			float y = look.read(x);
			return morph > 0.f ? y + (lookM.read(x) - y) * morph : y;
		}
	};
	struct Voice {
		int key = -1;
		float vel = 1.f, hz = 261.6f, hzNow = 261.6f, press = 0.f, rndNote = 0.f;
		float menv = 0.f;  // the common piece's ENV, this voice's (0 off, 1 attack, 2 decay)
		int mstage = 0;
		bool held = false;
		bool sliding = false;  // (lot2012 atelier4) a sequencer's SLIDE goes on (Engine::slideTo)
		uint32_t age = 0;
		Env env[kEnvsAll];
		Lfo lfo[kLfosAll];
		float rnd = 0.f, rndTo = 0.f, rndPh = 0.f;
		Osc osc[kOsc];
		float subPh = 0.f;
		float pk0 = 0.f, pk1 = 0.f, pk2 = 0.f, nlp = 0.f, ns1 = 0.f, ns2 = 0.f;  // the noise
		FiltCh filt[2][2];
		float g[2] = {0.1f, 0.1f}, gTo[2] = {0.1f, 0.1f}, gR[2] = {0.1f, 0.1f}, gRTo[2] = {0.1f, 0.1f};
		float off[P_COUNT + 1] = {};
		int touched[kLinks * 2] = {};
		int touchedN = 0;
		float amp = 0.f, ampTo = 0.f;
		// What the samples of the block read (computed in block()).
		float eA = 0.01f, eD = 0.1f, eS = 1.f, eR = 0.1f;
		Fold fold;  // after the mix
		// (lot2012 onde) each filter's drive of a type (P_DRIVEX): its switch this block,
		// its settings, its two channels; idle while Drive is at 0
		int dx[2] = {0, 0};
		bool dIdle[2] = {true, true};
		core::drive::Set dset[2];
		core::drive::Stage dst[2][2];
		SoftDrive soft[2][2];  // (1.6) SOFT, each filter's, each channel's
		float fg = 1.f, fw = 0.f, fb = 0.f;
		int ft = 0;  // (29/12) the type of the mix's fold, its place (Fold::plays)
		float subLvl = 0.f, noiseLvl = 0.f, noiseCol = 0.5f, res[2] = {}, drv[2] = {}, vow[2] = {}, fmix = 0.5f, level = 0.7f;
		int txPos = 0;                    // (lot1512 atelier) the texture's place
		float dgPh = 0.f, dgHold = 0.f;   // DIGI: its sample and hold
		// (1.6) What it said last, and the step a note that takes it while it sounds would make: the new
		// note starts from there and joins its own wave in a few ms (joinIn()).
		float lastL = 0.f, lastR = 0.f, wasL = 0.f, wasR = 0.f, joinL = 0.f, joinR = 0.f, joinVL = 0.f, joinVR = 0.f;
		int joinLeft = 0;  // samples; -1: the next one begins it
		bool active() const { return env[0].stage != 0; }
	} voice[kVoices];
	/// (1.6) A voice taken by a note while it sounds (MONO, the same key again, a ninth note, a force on a
	/// tied note) jumped to the start of its new wave: a step of up to 3 V, a click at each one. What is
	/// between the two (from where the old wave was going) goes to nothing over some 6 ms, without a
	/// corner: (1 + t / T) e^(-t / T), T 1.5 ms.
	void joinIn(Voice& vo, float& l, float& r) const {
		const float k = 1.f / (0.0015f * sr), e = 1.f - k + 0.5f * k * k;  // e^-k
		if (vo.joinLeft < 0) {
			vo.joinLeft = static_cast<int>(0.015f * sr);
			vo.joinL = vo.lastL + clampf(vo.lastL - vo.wasL, -0.25f, 0.25f) - l;
			vo.joinR = vo.lastR + clampf(vo.lastR - vo.wasR, -0.25f, 0.25f) - r;
			vo.joinVL = vo.joinVR = 0.f;
		}
		else {
			vo.joinLeft--;
			const float ql = vo.joinVL + k * vo.joinL, qr = vo.joinVR + k * vo.joinR;
			vo.joinL = (vo.joinL + ql) * e;
			vo.joinR = (vo.joinR + qr) * e;
			vo.joinVL = (vo.joinVL - k * ql) * e;
			vo.joinVR = (vo.joinVR - k * qr) * e;
		}
		l += vo.joinL;
		r += vo.joinR;
	}
	/// (corrlis, CPU) Bit i: voice i may sound (set where a note starts, taken off at
	/// the sample that finds it silent): the sample loop no longer looks into every
	/// voice, a big structure each, to find those at rest.
	uint32_t onMask = (1u << kVoices) - 1u;
	uint32_t clock = 0;
	int blockCount = 0;
	Rng rng;
	Rng rng2{0x7F4A7C15u};  // (lot1512 atelier) the dice of the new options (rng keeps the draws of before)
	float freePh[kLfosAll] = {};
	float dcL = 0.f, dcR = 0.f, dcXL = 0.f, dcXR = 0.f;
	// Legato: the keys held, the last on top.
	int stack[16] = {};
	int stackN = 0;
	// Read once a block from the params.
	int quality = Q_NORMAL;

	Engine() {
		bank = &Bank::get();
		tex = &Textures::get();
		params();
		dests();
		for (int i = 0; i < P_COUNT; i++)
			v[i] = params()[i].def;
	}
	void setSampleRate(float rate) { sr = rate > 1000.f ? rate : 48000.f; }
	int iv(int p) const {
		const ParamDef& d = params()[p];
		float x = clampf(v[p], d.lo, d.hi);
		return static_cast<int>(x >= 0.f ? x + 0.5f : x - 0.5f);
	}
	/// The value voice `vo` plays for param `p` (its links added), in range.
	float eff(const Voice& vo, int p) const {
		const ParamDef& d = params()[p];
		return clampf(v[p] + vo.off[p] * spanOf(p), d.lo, d.hi);
	}
	/// What the MATRIX page's control `id` turns: a param of the link LINK chose.
	int pageParam(int id) const {
		if (id >= V_SRC && id < V_END)
			return linkP(iv(P_LINK), id - V_SRC);
		if (id == V_AUX)  // (lot1512 atelier)
			return P_LINKAUX + iv(P_LINK);
		return id;
	}
	static float seconds(float x) {  // 1 ms .. 10 s, a cube: the middle of the knob is 1.25 s
		x = clamp01(x);
		return 0.001f + 10.f * x * x * x;
	}  // 1 ms .. 10 s
	static float cutoffHz(float x) { return 20.f * exp2f_(9.9657843f * clamp01(x)); }   // 20 Hz .. 20 kHz
	static float lfoHz(float x) { return 0.02f * exp2f_(9.9657843f * clamp01(x)); }     // 0.02 .. 20 Hz
	static float rndHz(float x) { return 0.1f * exp2f_(8.9657843f * clamp01(x)); }       // 0.1 .. 50 Hz
	static float curveExp(float c) { return exp2f_(2.f * clampf(c, -1.f, 1.f)); }
	static int divOf(float x) { return static_cast<int>(std::lround(clamp01(x) * (kDivs - 1))); }
	static float glideSec(float x) { return x < 0.005f ? 0.f : 0.005f * std::pow(400.f, clamp01(x)); }  // 5 ms .. 2 s
	static float detuneCents(float x) { return 70.f * powf_(clamp01(x), 1.5f); }

	// --- notes ------------------------------------------------------------------------------------
	bool resting(int i) const { return !voice[i].active(); }
	/// (lot1512 atelier) The voices that may play (P_VOICES: 8 as before).
	int voicesOn() const {
		int n = iv(P_VOICES);
		return n < 1 ? 1 : (n > kVoices ? kVoices : n);
	}
	int unisonUsed(int except) const {
		int u = 0;
		for (int i = 0; i < kVoices; i++)
			if (i != except && voice[i].active())
				for (const Osc& o : voice[i].osc)
					u += o.on ? o.grant : 0;
		return u;
	}
	bool oscWanted(int k) const {
		if (v[oscP(k, OP_LEVEL)] > 0.001f)
			return true;
		for (int i = 0; i < kLinks; i++)
			if (iv(linkP(i, LK_SRC)) != SRC_OFF && dests()[iv(linkP(i, LK_DST))].param == oscP(k, OP_LEVEL))
				return true;
		return false;
	}
	void start(int i, int key, int velocity, bool retrigger) {
		Voice& vo = voice[i];
		bool was = vo.active();
		vo.key = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		if (const int vc = iv(P_VELCURVE))  // (lot1512 atelier) SOFT: the soft notes louder; HARD: softer
			vo.vel = vc == 1 ? std::sqrt(vo.vel) : vo.vel * vo.vel;
		const bool glideHeld = iv(P_GLIDEMODE) == 0 || otherHeld(i);  // (lot1512 atelier) LEGATO: from a key held only
		vo.held = true;
		vo.age = ++clock;
		float hz = hzOf(key);
		float glide = glideSec(v[P_GLIDE]);
		if (!was || glide <= 0.f || !glideHeld)
			vo.hzNow = hz;
		vo.hz = hz;
		vo.sliding = false;  // (lot2012 atelier4)
		vo.joinLeft = was ? -1 : 0;  // (1.6)
		if (!retrigger && was)
			return;
		vo.rndNote = rng.bi();
		voiceOs[i] = static_cast<uint8_t>(oversample);  // (part E) taken at the note: a change never clicks
		vo.mstage = 1;  // ENV starts again from where it is (no click)
		vo.press = 0.f;
		// The unison granted: what the budget leaves (the notes sounding keep theirs).
		int want[kOsc], sum = 0;
		for (int k = 0; k < kOsc; k++) {
			want[k] = oscWanted(k) ? iv(oscP(k, OP_UNISON)) : 0;
			sum += want[k];
		}
		int room = kBudget[iv(P_QUALITY)] - unisonUsed(i);
		room = room < kOsc ? kOsc : room;
		for (int k = 0; k < kOsc; k++) {
			Osc& o = vo.osc[k];
			o.on = want[k] > 0;
			int g = want[k];
			if (sum > room && g > 1)
				g = g * room / sum;
			o.grant = g < 1 ? 1 : (g > kUni ? kUni : g);
			o.n = o.grant;
			float ph = v[oscP(k, OP_PHASE)];
			const float phOff = clamp01(v[P_PHOFF + k]);  // (lot1512 atelier) its start phase
			for (int u = 0; u < kUni; u++) {
				o.ph[u] = ph * rng.uni();
				if (phOff > 0.f)
					o.ph[u] = wrap01(o.ph[u] + phOff);
				o.ph2[u] = o.ph[u];
				if (!was)
					o.drift[u] = 0.f;
			}
			if (iv(P_UNIMODE + k) == UM_RANDOM)  // (lot1512 atelier) the detune of each voice drawn at the note
				for (int u = 0; u < kUni; u++)
					o.rr[u] = rng2.bi();
			if (!was) {
				o.last = !o.on && iv(oscP((k + 1) % kOsc, OP_WARP)) == W_RM ? 1.f : 0.f;
				o.fold.reset();
				std::memset(o.ap, 0, sizeof(o.ap));
				o.lvl = 0.f;
			}
		}
		if (!was) {
			vo.subPh = 0.f;
			vo.fold.reset();
			for (auto& f : vo.filt)
				for (FiltCh& c : f)
					c.reset();
			vo.amp = 0.f;
			std::memset(vo.off, 0, sizeof(vo.off));
			if (models)  // (lot1512 atelier)
				models->reset(i);
		}
		for (int e = 0; e < kEnvsAll; e++)
			vo.env[e].on();
		onMask |= 1u << static_cast<int>(&vo - voice);
		for (int l = 0; l < kLfos; l++) {
			Lfo& f = vo.lfo[l];
			int mode = iv(lfoP(l, LF_MODE));
			bool free = mode == LM_FREE || mode == LM_FREEBPM;
			f.ph = free ? freePh[l] : 0.f;
			f.age = 0.f;
			f.done = false;
			f.a = rng.bi();
			f.b = rng.bi();
			f.held = f.a;
		}
		vo.rnd = vo.rndTo = rng.bi();
		vo.rndPh = 0.f;
		// (lot1512 atelier) VLFO 5-8 (their own dice), the smoothing, the texture's place
		for (int l = kLfos; l < kLfosAll; l++) {
			Lfo& f = vo.lfo[l];
			int mode = iv(lfoP(l, LF_MODE));
			bool free = mode == LM_FREE || mode == LM_FREEBPM;
			f.ph = free ? freePh[l] : 0.f;
			f.age = 0.f;
			f.done = false;
			f.a = rng2.bi();
			f.b = rng2.bi();
			f.held = f.a;
		}
		for (Lfo& f : vo.lfo)
			f.smOn = false;
		vo.txPos = static_cast<int>(rng2.next() & (Textures::kLen - 1));
		blockCount = 0;  // the new note's modulations at its first sample
	}
	/// (lot1512 atelier) A key held on another voice (GLIDE LEGATO).
	bool otherHeld(int i) const {
		if (stackN > 1)
			return true;
		for (int k = 0; k < kVoices; k++)
			if (k != i && voice[k].held && voice[k].active())
				return true;
		return false;
	}
	void noteOn(int key, int velocity) {
		if (key < 0 || key > 127)
			return;
		if (iv(P_LEGATO)) {
			const bool mono = iv(P_LEGATO) == 2;  // (lot1512 atelier) MONO: an attack at each note
			bool any = stackN > 0;
			pushKey(key);
			int i = 0;
			for (int k = 1; k < voicesOn(); k++)
				if (voice[k].active() && voice[k].age > voice[i].age)
					i = k;
			if (any && voice[i].active()) {
				start(i, key, velocity, mono);
				return;
			}
			for (int k = 0; k < kVoices; k++)
				if (k != i && voice[k].active())
					voice[k].env[0].off();
			start(i, key, velocity, true);
			return;
		}
		int at = -1;
		const int nv = voicesOn();  // (lot1512 atelier) 8 as before
		for (int i = 0; i < nv && at < 0; i++)
			if (voice[i].key == key && voice[i].active())
				at = i;
		for (int i = 0; i < nv && at < 0; i++)
			if (resting(i))
				at = i;
		if (at < 0) {
			uint32_t best = 0;
			for (int pass = 0; pass < 2 && at < 0; pass++)
				for (int i = 0; i < nv; i++)
					if ((pass == 1 || !voice[i].held) && (at < 0 || clock - voice[i].age > best)) {
						best = clock - voice[i].age;
						at = i;
					}
		}
		start(at, key, velocity, true);
	}
	/// (lot2012 atelier4) A sequencer's SLIDE: the voice holding `from` goes to `to`
	/// with no new attack, by the glide (kSlideSec when Glide is at 0). False: no
	/// voice holds `from` (the caller attacks `to`).
	static constexpr float kSlideSec = 0.08f;
	bool slideTo(int from, int to) {
		if (to < 0 || to > 127)
			return false;
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (!vo.active() || !vo.held || vo.key != from)
				continue;
			if (iv(P_LEGATO)) {
				popKey(from);
				pushKey(to);
			}
			vo.key = to;
			vo.hz = hzOf(to);
			vo.sliding = true;
			return true;
		}
		return false;
	}
	void pushKey(int key) {
		popKey(key);
		if (stackN < 16)
			stack[stackN++] = key;
	}
	void popKey(int key) {
		int w = 0;
		for (int i = 0; i < stackN; i++)
			if (stack[i] != key)
				stack[w++] = stack[i];
		stackN = w;
	}
	void noteOff(int key) {
		if (iv(P_LEGATO)) {
			bool top = stackN > 0 && stack[stackN - 1] == key;
			popKey(key);
			for (int i = 0; i < kVoices; i++) {
				Voice& vo = voice[i];
				if (!vo.active() || vo.key != key)
					continue;
				if (top && stackN > 0) {  // back to the key still held, no new attack
					vo.key = stack[stackN - 1];
					vo.hz = hzOf(vo.key);
					if (iv(P_LEGATO) == 2)  // (lot1512 atelier) MONO: that key attacked again
						start(i, vo.key, static_cast<int>(vo.vel * 127.f + 0.5f), true);
				}
				else {
					vo.held = false;
					for (Env& e : vo.env)
						e.off();
				}
			}
			return;
		}
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.key == key && vo.held) {
				vo.held = false;
				for (Env& e : vo.env)
					e.off();
			}
		}
	}
	void allOff() {
		stackN = 0;
		for (Voice& vo : voice)
			if (vo.held) {
				vo.held = false;
				for (Env& e : vo.env)
					e.off();
			}
	}
	/// Every voice silent at once (a reset).
	void kill() {
		allOff();
		for (Voice& vo : voice)
			for (Env& e : vo.env) {
				e.stage = 0;
				e.out = 0.f;
			}
	}
	/// (corrlis) BOUNCE: the cycles of the sound's own modulations that run across the notes (a
	/// VLFO FREE BPM: its division; FREE, RANDOM, a rate moved by a link: in Hz, not looped).
	template <class Mods>
	void bounceMods(Mods& m) const {
		uint32_t reads = 0;
		bool moved[kLfosAll] = {};
		for (int i = 0; i < kLinks; i++) {
			const int s = iv(linkP(i, LK_SRC)), d = iv(linkP(i, LK_DST));
			if (s == SRC_OFF || d <= 0 || d >= kDestCount || v[linkP(i, LK_AMT)] == 0.f)
				continue;
			reads |= sourceBit(s);
			if (iv(P_LINKAUX + i) != SRC_OFF)
				reads |= sourceBit(iv(P_LINKAUX + i));
			for (int l = 0; l < kLfosAll; l++)
				moved[l] = moved[l] || dests()[d].param == lfoP(l, LF_RATE);
		}
		for (int l = 0; l < kLfosAll; l++) {
			if (!(reads & sourceBit(lfoSource(l))))
				continue;
			const int mode = iv(lfoP(l, LF_MODE));
			if (mode == LM_FREE || (mode == LM_FREEBPM && moved[l]))
				m.hz();
			else if (mode == LM_FREEBPM)
				m.ticks(static_cast<int>(std::lround(24.f * kDivBeats[divOf(v[lfoP(l, LF_RATE)])])));
		}
		if (reads & sourceBit(SRC_RANDOM))
			m.hz();
	}
	int gated() const {
		int c = 0;
		for (const Voice& vo : voice)
			c += vo.held && vo.active();
		return c;
	}
	int sounding() const {
		int c = 0;
		for (const Voice& vo : voice)
			c += vo.active();
		return c;
	}
	float hzOf(int key) const { return 261.6256f * exp2f_((static_cast<float>(key - 60) + bendSemi + v[P_TUNE]) / 12.f); }
	void bend(float semis) { bendSemi = semis; }

	// --- the table an oscillator reads ---------------------------------------------------------
	/// `harm0`: the harmonics of its first octave (the house's: kBankHarm0).
	const float* tableBase(int t, int& frames, int& harm0, const Layout*& lay) const {
		if (t >= kTableMoreAt) {  // (lot1512 atelier) the sixteen more, GEN 1-2
			frames = kFrames;
			harm0 = kBankHarm0;
			lay = &houseLayout();
			if (t >= kTableDrawnAt)  // (lot2012 atelier3)
				return drawnTable ? drawnTable : bank->table(0);
			if (t >= kTableGenAt) {
				const float* g = genTable[(t - kTableGenAt) % kGenTables];
				return g ? g : bank->table(0);
			}
			return bank->table(bankTableOf(t));
		}
		if (t >= kTables) {
			const neurotable::Table* u = user[(t - kTables) % kUserSlots];
			if (u && u->frames > 0) {
				frames = u->frames;
				harm0 = kHarm0;
				lay = &neuroLayout();
				return u->base();
			}
			t = 0;  // an empty USER slot plays ANALOG
		}
		frames = kFrames;
		harm0 = kBankHarm0;
		lay = &houseLayout();
		return bank->table(t < 0 ? 0 : t);
	}
	/// The harmonics of the first octave of table `t` (kBankHarm0 the house's).
	int harm0Of(int t) const {
		if (t >= kTableMoreAt)
			return kBankHarm0;  // (lot1512 atelier)
		if (t >= kTables) {
			const neurotable::Table* u = user[(t - kTables) % kUserSlots];
			if (u && u->frames > 0)
				return kHarm0;
		}
		return kBankHarm0;
	}
	/// True while a voice reads table `t` (the machine keeps the shelf's table alive).
	bool reads(const neurotable::Table* t) const {
		if (!t)
			return false;
		for (const Voice& vo : voice)
			if (vo.active())
				for (int k = 0; k < kOsc; k++) {
					int tb = iv(oscP(k, OP_TABLE));
					if (tb >= kTables && tb < kTableMoreAt && user[(tb - kTables) % kUserSlots] == t)
						return true;
				}
		return false;
	}

	// --- the sources ---------------------------------------------------------------------------
	// (lot1512 atelier) X: the new options are on (Engine::extended). X = false is
	// the code of before, as it was (under -funsafe-math-optimizations a line
	// more in a function can round another way: the sound of before is kept
	// to the bit by keeping its code).
	template <bool X>
	float lfoValue(Voice& vo, int l, float dt) {
		Lfo& f = vo.lfo[l];
		Rng& rr = (!X || l < kLfos) ? rng : rng2;  // (lot1512 atelier) VLFO 5-8: their own dice
		int shape = iv(lfoP(l, LF_SHAPE)), mode = iv(lfoP(l, LF_MODE));
		bool sync = mode >= LM_FREEBPM;
		float hz = sync ? (bpm / 60.f) / kDivBeats[divOf(eff(vo, lfoP(l, LF_RATE)))] : lfoHz(eff(vo, lfoP(l, LF_RATE)));
		if (sync) {  // a rate modulated to the tempo: by the octave around the division
			float o = vo.off[lfoP(l, LF_RATE)];
			if (o != 0.f)
				hz *= exp2f_(4.f * o);
		}
		bool oneShot = mode == LM_ONESHOT || mode == LM_1SHBPM;
		if (!f.done) {
			f.ph += hz * dt;
			if (f.ph >= 1.f) {
				if (oneShot) {
					f.ph = 1.f;
					f.done = true;
				}
				else {
					f.ph -= ffloor(f.ph);
					f.a = f.b;
					f.b = rr.bi();
					f.held = f.a;
				}
			}
		}
		float p = f.ph >= 1.f ? 0.9999f : f.ph, y;
		switch (shape) {
			case SH_TRI: y = p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p; break;
			case SH_SAW: y = 2.f * p - 1.f; break;
			case SH_RAMP: y = 1.f - 2.f * p; break;
			case SH_SQUARE: y = p < 0.5f ? 1.f : -1.f; break;
			case SH_SH: y = f.held; break;
			case SH_SMOOTH: {
				float s = p * p * (3.f - 2.f * p);
				y = f.a + (f.b - f.a) * s;
				break;
			}
			case SH_DRAWN: y = drawn(l, p); break;
			case SH_CURVEA: y = X ? curveAt(P_CURVEA, p, true) : sin01(p); break;  // (lot1512 atelier) drawn on the pads
			case SH_CURVEB: y = X ? curveAt(P_CURVEB, p, true) : sin01(p); break;
			default: y = sin01(p); break;
		}
		f.age += dt;
		float fade = seconds(v[lfoP(l, LF_FADE)]) * (v[lfoP(l, LF_FADE)] > 0.001f ? 1.f : 0.f);
		if constexpr (!X) {
			if (fade > 0.f && f.age < fade)
				y *= f.age / fade;
			f.out = y;
			return y;
		}
		// (lot1512 atelier) DELAY: nothing before it, the fade after it
		const float dly = v[P_LFODLY + l] > 0.001f ? seconds(v[P_LFODLY + l]) : 0.f;
		if (dly > 0.f) {
			const float age = f.age - dly;
			if (age <= 0.f)
				y = 0.f;
			else if (fade > 0.f && age < fade)
				y *= age / fade;
		}
		else if (fade > 0.f && f.age < fade)
			y *= f.age / fade;
		// (lot1512 atelier) SMOOTH: the edges of a square, an S&H, softened
		const float sm = v[P_LFOSMTH + l];
		if (sm > 0.001f) {
			if (!f.smOn) {
				f.sm = y;
				f.smOn = true;
			}
			const float tau = 0.001f + 0.5f * sm * sm;
			f.sm += (1.f - std::exp(-dt / tau)) * (y - f.sm);
			y = f.sm;
		}
		f.out = y;
		return y;
	}
	/// (lot1512 atelier) CURVE A / B (`base` its first point) at `p` 0..1: 16
	/// points joined by straight lines; `loop`: the last joined to the first (an
	/// LFO), else the last held (an envelope).
	float curveAt(int base, float p, bool loop) const {
		const float x = clamp01(p) * static_cast<float>(loop ? kCurvePts : kCurvePts - 1);
		const int top = loop ? kCurvePts - 1 : kCurvePts - 2;
		int i = static_cast<int>(x);
		i = i < 0 ? 0 : (i > top ? top : i);
		const float fr = clamp01(x - static_cast<float>(i));
		const int j = loop ? (i + 1) % kCurvePts : i + 1;
		const float a = clampf(v[base + i], -1.f, 1.f), b = clampf(v[base + j], -1.f, 1.f);
		return a + (b - a) * fr;
	}
	/// (lot1512 atelier) ENV 3 / ENV 4 on a drawn curve: the 16 points over its
	/// Decay (0..1: the curve's -1..1), the last point held while the key is,
	/// then its Release as the ADSR's.
	void curveEnv(Env& en, int base, float dt, float dur, float rel, float e) {
		switch (en.stage) {
			case 1:
			case 2:
				if (en.stage == 1) {  // (part D) the times of the curve, or the Decay of before
					en.timed = curveTimed[base == P_CURVEB ? 1 : 0];
					en.seg = 0;
				}
				if (en.timed) {
					en.stage = 2;
					timedStep(en, base, dt);
					break;
				}
				en.stage = 2;
				en.t += dt / (dur > 1e-3f ? dur : 1e-3f);
				if (en.t > 1.f)
					en.t = 1.f;
				en.out = 0.5f + 0.5f * curveAt(base, en.t, false);
				break;
			case 3:
				en.t += dt / rel;
				if (en.t >= 1.f) {
					en.stage = 0;
					en.out = 0.f;
				}
				else
					en.out = en.from * powf_(1.f - en.t, e);
				break;
			default: en.out = 0.f; break;
		}
	}
	/// (lot1512 atelier, part D) Each point of a curve its own time: from where
	/// the envelope was (the note's start) to point 1 in its time, to point 2 in
	/// the next... the last point held while the key is. Off (the default): the
	/// sixteen points evenly over the Decay, as before.
	bool curveTimed[2] = {false, false};
	float curveSec[2][kCurvePts] = {};  // seconds from the point before to this one
	void timedStep(Env& en, int base, float dt) {
		const float* sec = curveSec[base == P_CURVEB ? 1 : 0];
		float left = dt;
		while (en.seg < kCurvePts) {
			const float d = sec[en.seg] > 1e-4f ? sec[en.seg] : 1e-4f;
			if (en.t + left < d) {
				en.t += left;
				break;
			}
			left -= d - en.t;
			en.t = 0.f;
			en.from = 0.5f + 0.5f * clampf(v[base + en.seg], -1.f, 1.f);
			en.seg++;
		}
		if (en.seg >= kCurvePts) {
			en.out = 0.5f + 0.5f * clampf(v[base + kCurvePts - 1], -1.f, 1.f);
			return;
		}
		const float d = sec[en.seg] > 1e-4f ? sec[en.seg] : 1e-4f;
		const float to = 0.5f + 0.5f * clampf(v[base + en.seg], -1.f, 1.f);
		en.out = en.from + (to - en.from) * clamp01(en.t / d);
	}
	/// DRAWN: eight points of chance (LFO Seed and the LFO's number), a smooth curve through them.
	float drawn(int l, float p) const {
		uint32_t seed = static_cast<uint32_t>(iv(P_LFOSEED)) * 2654435761u + static_cast<uint32_t>(l) * 40503u + 7u;
		auto at = [seed](int i) {
			uint32_t s = seed ^ (static_cast<uint32_t>(i & 7) * 2246822519u);
			s ^= s >> 15;
			s *= 2654435761u;
			s ^= s >> 13;
			return static_cast<float>(s >> 8) / 8388608.f - 1.f;
		};
		float x = p * 8.f;
		int i = static_cast<int>(x);
		float f = x - static_cast<float>(i);
		float s = 0.5f - 0.5f * sin01(0.25f + 0.5f * f);  // (1 - cos(pi f)) / 2
		return at(i) + (at(i + 1) - at(i)) * s;
	}
	float source(const Voice& vo, int s) const { return sourceT<true>(vo, s); }
	/// (lot1512 atelier) X false: the sources of before only (their code as it was).
	template <bool X>
	float sourceT(const Voice& vo, int s) const {
		switch (s) {
			case SRC_VEL: return vo.vel;
			case SRC_PRESS: return vo.press;
			// (corr2 onde, O3) the routes' scale (volts / 5: +1 five octaves up); law 0: 14/12's
			case SRC_NOTE: return clampf(static_cast<float>(vo.key - 60) / (iv(P_LAW) ? 60.f : 48.f), -1.f, 1.f);
			// (corr2 onde, O4) the common piece's STRIP: the strip of every gesture, as a route reads it
			case SRC_STRIP: return ext[core::MSRC_STRIP];
			case SRC_LFO1: case SRC_LFO2: case SRC_LFO3: case SRC_LFO4: return vo.lfo[s - SRC_LFO1].out;
			case SRC_ENV1: case SRC_ENV2: case SRC_ENV3: return vo.env[s - SRC_ENV1].out;
			case SRC_RANDOM: return vo.rnd;
			case SRC_RNDNOTE: return vo.rndNote;
			case SRC_M1: case SRC_M2: case SRC_M3: case SRC_M4: return clamp01(v[P_M1 + s - SRC_M1]);
			case SRC_ENV: return vo.menv;
			// (lot1512 atelier)
			case SRC_LFO5: case SRC_LFO6: case SRC_LFO7: case SRC_LFO8:
				if constexpr (X)
					return vo.lfo[kLfos + s - SRC_LFO5].out;
				break;
			case SRC_ENV4:
				if constexpr (X)
					return vo.env[3].out * (1.f - clamp01(v[P_E4VEL]) * (1.f - vo.vel));
				break;
			case SRC_M5: case SRC_M6: case SRC_M7: case SRC_M8:
				if constexpr (X)
					return clamp01(v[P_M5 + s - SRC_M5]);
				break;
			default: return s > SRC_OFF && s < SRC_OWN ? ext[s - 1] : 0.f;  // the machine's
		}
		return 0.f;  // Extended LFOs and macros are inactive in the legacy path.
	}
	/// (corr2 onde, O4) `law` 1: a negative Curve the routes' LOG (1 - (1 - x)^e,
	/// at -50 % 1 - (1 - x)^2 exactly), a positive one the routes' EXP (x^e, at
	/// +50 % x^2 exactly); law 0 (a sound of 14/12): a negative Curve a root x^e.
	static float shapeCurve(float x, float c, int law = 1) {
		if (c > -0.01f && c < 0.01f)
			return x;
		float a = std::fabs(x), y;
		if (c < 0.f && law)
			y = 1.f - powf_(clamp01(1.f - a), curveExp(-c));
		else
			y = powf_(a, curveExp(c));
		return x < 0.f ? -y : y;
	}
	/// The links of voice `vo`, its offsets written (the amounts first: a link may move another's).
	template <bool X>
	void matrix(Voice& vo) {
		for (int i = 0; i < vo.touchedN; i++)
			vo.off[vo.touched[i]] = 0.f;
		vo.touchedN = 0;
		const Dest* d = dests();
		const int law = iv(P_LAW);
		for (int pass = 0; pass < 2; pass++)
			for (int i = 0; i < kLinks; i++) {
				int s = iv(linkP(i, LK_SRC)), di = iv(linkP(i, LK_DST));
				if (s == SRC_OFF || di <= 0 || di >= kDestCount)
					continue;
				int p = d[di].param;
				bool toAmt = p >= P_LINKS && p < P_COUNT;
				if ((pass == 0) != toAmt)
					continue;
				float amt = clampf(v[linkP(i, LK_AMT)] + vo.off[linkP(i, LK_AMT)] * 2.f, -1.f, 1.f);
				if (amt == 0.f)
					continue;
				float x = shapeCurve(sourceT<X>(vo, s), v[linkP(i, LK_CURVE)], law);
				if constexpr (X) {
					const int ax = iv(P_LINKAUX + i);  // (lot1512 atelier) AUX: the link scaled by a second source
					if (ax != SRC_OFF)
						x *= sourceT<X>(vo, ax);
				}
				if (vo.off[p] == 0.f && vo.touchedN < kLinks * 2)
					vo.touched[vo.touchedN++] = p;
				// An amount moves another link's amount by half its travel (-1..1 is 2 wide).
				vo.off[p] += amt * x * (toAmt ? 0.5f : 1.f);
			}
	}

	// --- the block: sources, links, what each oscillator and filter reads ----------------
	/// 1 while the last octave of a read stays under 0.45 of the rate (`over`
	/// <= 1), down to 0 a third further: what would fold back is not played.
	static float fadeOver(float over) { return over <= 1.f ? 1.f : (over >= 1.33f ? 0.f : 1.f - 3.f * (over - 1.f)); }
	/// (lot1512 atelier) The cents of unison voice `u` (of `t` -1..1 in SPREAD's
	/// line) for the spread `um`: RANDOM (drawn at the note), CENTRE (gathered in
	/// the middle), or stacked: OCTAVE (0 +12 -12), FIFTH (0 +7 +12), CHORD (0 +4
	/// +7 +12), each stack detuned by half of DETUNE.
	static float uniCents(int um, const Osc& o, int u, float t, float det) {
		switch (um) {
			case UM_RANDOM: return o.rr[u] * det;
			case UM_CENTRE: return t * std::fabs(t) * det;
			case UM_OCTAVE: {
				static const float kSt[3] = {0.f, 1200.f, -1200.f};
				return kSt[u % 3] + 0.5f * t * det;
			}
			case UM_FIFTH: {
				static const float kSt[3] = {0.f, 700.f, 1200.f};
				return kSt[u % 3] + 0.5f * t * det;
			}
			case UM_CHORD: {
				static const float kSt[4] = {0.f, 400.f, 700.f, 1200.f};
				return kSt[u % 4] + 0.5f * t * det;
			}
			default: return t * det;
		}
	}
	float warpSpeed(int w, float a) const {
		switch (w) {
			case W_BEND: return 1.f + 0.9f * a;
			case W_SQUEEZE: return 1.f + 0.9f * a;
			case W_SYNC: return 1.f + 7.f * a;
			case W_MIRROR: return 1.f + 0.6f * clamp01(4.f * a);
			case W_QUANT: return 1.f;  // its own: quantSpeed() (the note limits its edges)
			case W_FM: case W_PM: return 1.f;  // block(): from the modulator
			default: return 1.f;
		}
	}
	template <bool X>
	ONDE_X_NOINLINE void block(Voice& vo, float dt) {
		// The sources of the block.
		float press = vo.key >= 0 ? pressNow[vo.key] : 0.f;
		vo.press += (1.f - std::exp(-dt / 0.02f)) * (press - vo.press);
		if (used & sourceBit(SRC_ENV)) {  // the common piece's ENV, per voice (its attack and decay: MOD:ENV)
			if (vo.mstage == 1) {
				vo.menv += dt / (envA > 1e-4f ? envA : 1e-4f);
				if (vo.menv >= 1.f) {
					vo.menv = 1.f;
					vo.mstage = 2;
				}
			}
			else if (vo.mstage == 2) {
				vo.menv *= std::exp(-dt * 6.9f / (envD > 1e-3f ? envD : 1e-3f));  // -60 dB over the decay
				if (vo.menv < 1e-4f) {
					vo.menv = 0.f;
					vo.mstage = 0;
				}
			}
		}
		for (int l = 0; l < kLfos; l++)
			if (used & sourceBit(SRC_LFO1 + l))
				lfoValue<X>(vo, l, dt);
		if constexpr (X)
			for (int l = kLfos; l < kLfosAll; l++)  // (lot1512 atelier)
				if (used & sourceBit(lfoSource(l)))
					lfoValue<X>(vo, l, dt);
		if (used & sourceBit(SRC_RANDOM)) {
			float hz = rndHz(v[P_RNDRATE]);
			vo.rndPh += hz * dt;
			if (vo.rndPh >= 1.f) {
				vo.rndPh -= ffloor(vo.rndPh);
				vo.rndTo = rng.bi();
				if (v[P_RNDSMOOTH] < 0.02f)
					vo.rnd = vo.rndTo;
			}
			float sm = clamp01(v[P_RNDSMOOTH]);
			if (sm >= 0.02f)
				vo.rnd += (1.f - std::exp(-dt * hz * 6.f / (0.2f + 5.f * sm))) * (vo.rndTo - vo.rnd);
		}
		const float e2 = curveExp(v[P_CRV2]), e3 = curveExp(v[P_CRV3]);
		vo.env[1].step<X>(dt, seconds(eff(vo, envP(1, 0))), seconds(eff(vo, envP(1, 1))), clamp01(eff(vo, envP(1, 2))), seconds(eff(vo, envP(1, 3))), e2);
		if (used & sourceBit(SRC_ENV3)) {
			if (X && iv(P_ENVMODE) != EM_ADSR)  // (lot1512 atelier) a drawn curve
				curveEnv(vo.env[2], iv(P_ENVMODE) == EM_CURVEA ? P_CURVEA : P_CURVEB, dt, seconds(eff(vo, envP(2, 1))), seconds(eff(vo, envP(2, 3))), e3);
			else
				vo.env[2].step<X>(dt, seconds(eff(vo, envP(2, 0))), seconds(eff(vo, envP(2, 1))), clamp01(eff(vo, envP(2, 2))), seconds(eff(vo, envP(2, 3))), e3);
		}
		else
			vo.env[2].out = 0.f;
		if (X && (used & sourceBit(SRC_ENV4))) {  // (lot1512 atelier)
			const float e4 = curveExp(v[P_CRV4]);
			if (iv(P_ENVMODE + 1) != EM_ADSR)
				curveEnv(vo.env[3], iv(P_ENVMODE + 1) == EM_CURVEA ? P_CURVEA : P_CURVEB, dt, seconds(eff(vo, envP(3, 1))), seconds(eff(vo, envP(3, 3))), e4);
			else
				vo.env[3].step<X>(dt, seconds(eff(vo, envP(3, 0))), seconds(eff(vo, envP(3, 1))), clamp01(eff(vo, envP(3, 2))), seconds(eff(vo, envP(3, 3))), e4);
		}
		else
			vo.env[3].out = 0.f;
		if (used || vo.touchedN)
			matrix<X>(vo);
		// Glide.
		float gs = glideSec(v[P_GLIDE]);
		if (gs <= 0.f && vo.sliding)
			gs = kSlideSec;  // (lot2012 atelier4) a SLIDE with Glide at 0
		if (gs > 0.f)
			vo.hzNow *= std::pow(vo.hz / vo.hzNow, 1.f - std::exp(-dt / (0.3f * gs)));
		else
			vo.hzNow = vo.hz;
		const float pitchOff = vo.off[kPitch] * 24.f + handBend;
		const float drift = clamp01(v[P_DRIFT]);
		float oscHz[kOsc], oscLvl[kOsc];
		for (int k = 0; k < kOsc; k++) {
			float semis = 12.f * static_cast<float>(iv(oscP(k, OP_OCT))) + eff(vo, oscP(k, OP_SEMI)) + eff(vo, oscP(k, OP_FINE)) + pitchOff;
			oscHz[k] = vo.hzNow * exp2f_(semis / 12.f);
			oscLvl[k] = vo.osc[k].on ? clamp01(eff(vo, oscP(k, OP_LEVEL))) : 0.f;
		}
		// The fold after the mix: its spread darkens what every oscillator reads;
		// no more folds than the highest oscillator's last octave leaves room for.
		{
			float a = clamp01(eff(vo, P_FOLD));
			vo.ft = 0;
			if (X) {  // (29/12) its type, its place, what ENV 1 and the velocity add
				vo.ft = iv(P_FTYPE + 3) + (iv(P_FPLACE) ? Fold::kAfter : 0);
				a = clamp01(a + eff(vo, P_FENV) * vo.env[0].out + eff(vo, P_FVEL) * vo.vel);
			}
			const float wide = Fold::reach(vo.ft);
			vo.fw = Fold::blendOf(a);
			vo.fg = Fold::gainOf(a);
			vo.fb = clampf(eff(vo, P_FOLDSYM), -1.f, 1.f);
			if (vo.fw > 0.f) {
				// The room each oscillator's last octave leaves, less what its own fold asks.
				float room = 1e9f;
				for (int k = 0; k < kOsc; k++)
					if (oscLvl[k] > 0.f) {
						float fa = clamp01(eff(vo, foldP(k, 0)));
						float own = Fold::blendOf(fa) > 0.f ? Fold::spread(Fold::gainOf(fa), Fold::blendOf(fa), Fold::reach(X ? iv(P_FTYPE + k) : 0)) : 1.f;
						float rk = 0.45f * sr / (oscHz[k] * static_cast<float>(harm0Of(iv(oscP(k, OP_TABLE))) >> (kLevels - 1)));
						room = std::min(room, std::max(std::sqrt(rk), rk / own));  // half of it (in octaves) at least for the mix
					}
				room = std::max(1.f, room);
				if (Fold::spread(vo.fg, vo.fw, wide) > room)
					vo.fg = std::max(1.f, (room - 1.f) / (2.f * vo.fw * wide));
				if (Fold::spread(vo.fg, vo.fw, wide) > room)
					vo.fw = std::max(0.f, (room - 1.f) / (2.f * wide));
			}
		}
		const float postSpread = vo.fw > 0.f ? Fold::spread(vo.fg, vo.fw, Fold::reach(vo.ft)) : 1.f;
		for (int k = 0; k < kOsc; k++) {
			Osc& o = vo.osc[k];
			if (!o.on)
				continue;
			o.lvlTo = oscLvl[k];
			int want = iv(oscP(k, OP_UNISON));
			o.n = want < o.grant ? want : o.grant;
			float hz = oscHz[k];
			o.warp = iv(oscP(k, OP_WARP));
			o.warpAmt = clamp01(eff(vo, oscP(k, OP_WARPAMT)));
			o.spect = iv(oscP(k, OP_SPECT));
			o.spectAmt = clamp01(eff(vo, oscP(k, OP_SPECTAMT)));
			float det = detuneCents(eff(vo, oscP(k, OP_DETUNE)));
			float blend = clamp01(eff(vo, oscP(k, OP_BLEND)));
			float spread = clamp01(eff(vo, oscP(k, OP_SPREAD)));
			float pan = clampf(eff(vo, oscP(k, OP_PAN)), -1.f, 1.f);
			const int n = o.n;
			const int um = X ? iv(P_UNIMODE + k) : UM_SPREAD;  // (lot1512 atelier) the unison's spread
			float w[kUni], sum2 = 0.f;
			for (int u = 0; u < n; u++) {
				float t = n == 1 ? 0.f : 2.f * static_cast<float>(u) / static_cast<float>(n - 1) - 1.f;
				bool centre = n == 1 || std::fabs(t) <= 1.f / static_cast<float>(n - 1) + 1e-4f;
				w[u] = centre ? 1.f : blend;
				sum2 += w[u] * w[u];
				o.drift[u] += 0.02f * rng.bi() - 0.002f * o.drift[u];
				o.drift[u] = clampf(o.drift[u], -1.f, 1.f);
				float cents = t * det + drift * 12.f * o.drift[u];
				if (X && um != UM_SPREAD && n > 1)
					cents = uniCents(um, o, u, t, det) + drift * 12.f * o.drift[u];
				o.inc[u] = hz * exp2f_(cents / 1200.f) / sr;
				float pu = (u & 1 ? -1.f : 1.f) * std::fabs(t) * spread + pan;
				pu = clampf(pu, -1.f, 1.f);
				float ang = 0.125f * (pu + 1.f);  // a quarter turn: equal power
				o.gl[u] = sin01(ang + 0.25f);
				o.gr[u] = sin01(ang);
			}
			float norm = 1.f / std::sqrt(sum2 > 1e-6f ? sum2 : 1.f);
			for (int u = 0; u < n; u++) {
				o.gl[u] *= w[u] * norm * 1.41421356f;
				o.gr[u] *= w[u] * norm * 1.41421356f;
			}
			int frames, harm0;
			const Layout* lay;
			const float* base = tableBase(iv(oscP(k, OP_TABLE)), frames, harm0, lay);
			const float pos0 = clamp01(eff(vo, oscP(k, OP_POS)));
			float pos = pos0;
			if (iv(oscP(k, OP_TABLE)) == 0 && iv(P_SHAPES)) {  // (lot2012 onde) ANALOG's shapes pure on their frames
				base = bank->table(kAnalogPure);
				pos = pureShapePos(pos0);
			}
			float speed = o.warp == W_NONE ? 1.f : warpSpeed(o.warp, o.warpAmt);
			if (X && o.warp == W_PWM)  // (lot1512 atelier) the table less itself `pw` later: a pulse of any wave (50 % .. 3 %)
				o.pw = 0.5f - 0.47f * o.warpAmt;
			if (o.warp == W_SYNC) {  // the ratio of the sync no higher than the note allows
				o.syncR = std::min(1.f + 7.f * o.warpAmt, std::max(1.f, 0.45f * sr / (hz * static_cast<float>(harm0Of(iv(oscP(k, OP_TABLE))) >> (kLevels - 1)))));
				speed = o.syncR;
			}
			if (o.warp == W_QUANT) {
				// The edges of the steps no steeper than the note allows (a steep edge
				// on a high note is a spectrum no octave holds), the octave read for it.
				o.qs = std::min(1.f + 15.f * o.warpAmt, std::max(1.f, 0.06f * sr / hz));
				speed = 1.f + (1.5f * o.qs * 0.5f / fastTanh(0.5f * o.qs) - 1.f) * clamp01(4.f * o.warpAmt);
			}
			// FM and PM from the oscillator before: the octave read for the
			// sidebands (Carson: harmonic K reaches K f (1 + 4 d A) + R f in FM,
			// K f (1 + pi d A R) + R f in PM, R the ratio of the modulator, A its
			// level), and the depth no larger than the note allows (past the last
			// octave the sidebands fold back: -18 dB at C8 before, measured).
			if (o.warp == W_FM || o.warp == W_PM) {
				const int km = (k + kOsc - 1) % kOsc;
				const float R = oscHz[km] / hz, A = oscLvl[km];
				const float sMax = std::max(1.f, 0.45f * sr / (hz * static_cast<float>(harm0Of(iv(oscP(k, OP_TABLE))) >> (kLevels - 1))));
				// Carson's rule holds 98 % of the power: half as much again kept free.
				const float per = 1.5f * (o.warp == W_FM ? 4.f * A : 3.14159265f * A * R);  // the speed a unit of depth adds
				float d = o.warpAmt;
				if (per > 1e-6f && 1.f + 1.5f * R + per * d > sMax)
					d = std::max(0.f, (sMax - 1.f - 1.5f * R) / per);
				o.depth = d;
				speed = d > 0.f ? 1.f + 1.5f * R + per * d : 1.f;
			}
			// Its fold: the octave read darker by the spread it makes (and the
			// mix's), the folds no more than the note leaves room for.
			{
				float fa = clamp01(eff(vo, foldP(k, 0)));
				o.ft = X ? iv(P_FTYPE + k) : 0;  // (29/12)
				const float wide = Fold::reach(o.ft);
				o.fw = Fold::blendOf(fa);
				o.fg = Fold::gainOf(fa);
				o.fb = clampf(eff(vo, foldP(k, 1)), -1.f, 1.f);
				if (o.fw > 0.f) {
					const float room = 0.45f * sr / (hz * static_cast<float>(harm0Of(iv(oscP(k, OP_TABLE))) >> (kLevels - 1))) / (speed * postSpread);
					if (Fold::spread(o.fg, o.fw, wide) > room)
						o.fg = std::max(1.f, (room - 1.f) / (2.f * o.fw * wide));
					if (Fold::spread(o.fg, o.fw, wide) > room)
						o.fw = std::max(0.f, (room - 1.f) / (2.f * wide));
				}
				speed *= (o.fw > 0.f ? Fold::spread(o.fg, o.fw, wide) : 1.f) * postSpread;
			}
			const float a = o.spectAmt;
			if (o.spect == S_STRETCH)
				o.inc2 = 1.f + 0.5f * a;
			// (lot1512 atelier) a stack of octaves / fifths / a chord reads an octave darker
			if (X && um >= UM_OCTAVE && o.n > 1)
				speed *= 2.f;
			if (X && o.spect == S_INHARM) {  // its sidebands reach (1 + ratio) times higher
				o.inc2 = 1.f + 2.618f * a;
				speed *= 1.f + o.inc2;
			}
			float lv = levelFor(hz, speed * (o.spect == S_STRETCH ? o.inc2 : 1.f), sr, harm0);
			// Above the last octave (a high note sped up): the level fades, nothing folds back.
			o.lvlTo *= fadeOver(hz * speed * static_cast<float>(harm0 >> (kLevels - 1)) / (0.45f * sr));
			switch (o.spect) {
				case S_SPECLP: lv = clampf(lv + 6.f * a, 0.f, static_cast<float>(kLevels - 1)); break;
				case S_FORMANT: o.k = exp2f_(2.5f * a); break;
				case S_VOCODE: o.k = clampf(exp2f_(2.f * a) * 220.f / hz, 0.35f, 6.f); break;
				default: break;
			}
			o.look.set(base, frames, pos, lv, *lay);
			// (lot1512 atelier) Morph: table B at the same place, its own octave
			o.morph = X ? clamp01(eff(vo, P_TMORPH + k)) : 0.f;
			if (X && o.morph > 0.f) {
				int fB, hB;
				const Layout* lB;
				const float* bB = tableBase(iv(P_TABLEB + k), fB, hB, lB);
				float posB = pos0;
				if (iv(P_TABLEB + k) == 0 && iv(P_SHAPES)) {  // (lot2012 onde)
					bB = bank->table(kAnalogPure);
					posB = pureShapePos(pos0);
				}
				o.lookM.set(bB, fB, posB, levelFor(hz, speed, sr, hB), *lB);
			}
			o.gainB = 1.f;
			const float topB = hz * speed * static_cast<float>(harm0 >> (kLevels - 1)) / (0.45f * sr);
			switch (o.spect) {
				case S_SHEPARD:
					o.lookB.set(base, frames, pos, levelFor(hz, 2.f * speed, sr, harm0), *lay);
					o.gainB = fadeOver(2.f * topB);
					break;
				case S_FORMANT: case S_VOCODE:
					o.lookB.set(base, frames, pos, levelFor(hz, o.k * speed, sr, harm0), *lay);
					o.gainB = fadeOver(o.k * topB);
					break;
				case S_SPECHP: o.lookB.set(base, frames, pos, std::max(lv, 6.f - 6.f * a), *lay); break;
				case S_STRETCH: o.lookB.set(base, frames, pos, std::max(lv, 5.f), *lay); break;
				default: break;
			}
		}
		// The filters: their cutoffs this block (the coefficient glides over it).
		for (int f = 0; f < 2; f++) {
			int type = iv(filtP(f, FP_TYPE));
			if (type == F_OFF)
				continue;
			float c = eff(vo, filtP(f, FP_CUTOFF));
			float oct = 10.f * c + clamp01(eff(vo, filtP(f, FP_KEYTRK))) * static_cast<float>(vo.key - 60) / 12.f +  // 100 %: an octave an octave
			            6.f * clampf(eff(vo, filtP(f, FP_ENVAMT)), -1.f, 1.f) * vo.env[1].out;
			float hz = 20.f * exp2f_(oct * 0.99657843f);  // 10 octaves = 20 Hz .. 20 kHz
			float sp = f == 1 ? 1.5f * clamp01(eff(vo, P_FSPREAD)) : 0.f;
			if (X && modelFilter(type)) {  // (lot1512 atelier) RACINE's circuits take the cutoff in Hz
				vo.gTo[f] = clampf(hz, 20.f, std::min(20000.f, 0.45f * sr));
				vo.gRTo[f] = clampf(hz * exp2f_(sp), 20.f, std::min(20000.f, 0.45f * sr));
			}
			else if (type == F_COMBP || type == F_COMBN) {
				vo.gTo[f] = clampf(hz, 12.f, sr * 0.25f);
				vo.gRTo[f] = clampf(hz * exp2f_(sp * 0.5f), 12.f, sr * 0.25f);
			}
			else {
				vo.gTo[f] = prewarp(hz, sr);
				vo.gRTo[f] = prewarp(hz * exp2f_(sp), sr);
			}
		}
		// The values the samples read.
		vo.eA = seconds(eff(vo, envP(0, 0)));
		vo.eD = seconds(eff(vo, envP(0, 1)));
		vo.eS = clamp01(eff(vo, envP(0, 2)));
		vo.eR = seconds(eff(vo, envP(0, 3)));
		vo.subLvl = clamp01(eff(vo, P_SUBLVL));
		vo.noiseLvl = clamp01(eff(vo, P_NOISE));
		vo.noiseCol = clamp01(eff(vo, P_NOISECOLOR));
		for (int f = 0; f < 2; f++) {
			vo.res[f] = clamp01(eff(vo, filtP(f, FP_RESO)));
			vo.drv[f] = clamp01(eff(vo, filtP(f, FP_DRIVE)));
			if (X) {  // (lot2012 onde) the drive's type and place
				const int vi = static_cast<int>(&vo - voice);
				vo.dx[f] = iv(P_DRIVEX + f);
				if (vo.dx[f] >= 2)
					vo.dset[f].set(vo.dx[f] / 2, vo.drv[f], sr * static_cast<float>(voiceOs[vi] > 1 ? voiceOs[vi] : 1));
			}
			vo.vow[f] = clamp01(eff(vo, filtP(f, FP_CUTOFF)));
			if (X && iv(filtP(f, FP_TYPE)) == F_MORPH)  // (lot1512 atelier) MORPH reads its place there
				vo.vow[f] = clamp01(eff(vo, P_FMORPH + f));
		}
		vo.fmix = clamp01(eff(vo, P_FMIX));
		vo.level = clamp01(eff(vo, P_LEVEL));
		// What the display shows: the offsets of the newest voice.
		if (vo.age == newest) {
			for (int p = 0; p <= P_COUNT; p++)
				shown[p] = vo.off[p];
			shownAny = true;
		}
	}
	uint32_t newest = 0;
	uint32_t used = 0;  // bit s: a link reads source s (the others are not computed)
	float pressNow[128] = {};
	/// (analyse liens) The machine's sources of the common piece (core::ModIn:
	/// index = the common source's number), handed by the host each block, and
	/// the attack and decay of its ENV (seconds) that each voice's ENV follows.
	float ext[kCommonSources] = {};
	float envA = 0.005f, envD = 0.3f;
	/// (corr2 onde, O5) Called at the start of each block of the engine (only while
	/// a voice sounds): the host hands the machine's sources there (common()), one
	/// counter for both (before: two, up to 31 samples apart). nullptr = none.
	void (*blockHook)(void*) = nullptr;
	void* blockCtx = nullptr;
	void common(const float* values, float attack, float decay) {
		for (int i = 0; i < kCommonSources; i++)
			ext[i] = std::isfinite(values[i]) ? values[i] : 0.f;
		envA = attack;
		envD = decay;
	}

	// --- one oscillator, one sample --------------------------------------------------------
	/// The wave at phase `p` with the warp and the spectral warp of `o` (`p2` the
	/// second phase of STRETCH), `mod` the oscillator before it.
	template <bool X>
	static float rd(const Osc& o, float x) { return X ? o.rd(x) : o.look.read(x); }
	template <bool X>
	float wave(const Osc& o, float p, float p2, float mod) const {
		const float a = o.warpAmt;
		float x = p, rm = 1.f;
		switch (o.warp) {
			case W_BEND: x = wrap01(p - a * 0.9f * 0.159154943f * sin01(p)); break;
			case W_SQUEEZE: x = wrap01(p + a * 0.9f * 0.159154943f * sin01(p)); break;  // the edges hurried, the middle slowed
			case W_SYNC: {
				if (a > 0.f) {
					float y0 = rd<X>(o, p);
					float h = sin01(0.5f * p);
					float y1 = rd<X>(o, wrap01(p * o.syncR)) * h * h * 1.6f;
					float m = a * 6.f > 1.f ? 1.f : a * 6.f;
					return y0 + (y1 - y0) * m;
				}
				break;
			}
			case W_MIRROR: {
				// The first half read there and back, the turns smooth (a raised cosine).
				float m = 0.25f - 0.25f * sin01(p + 0.25f);
				float y0 = rd<X>(o, p), y1 = rd<X>(o, m);
				return y0 + (y1 - y0) * a;
			}
			case W_PWM:  // (lot1512 atelier)
				if (X)
					return 0.5f * (o.rd(p) - o.rd(wrap01(p + o.pw)));
				break;
			case W_QUANT: {
				// The phase in N steps, each step's edge a smooth curve (no corner).
				float N = 2.f + 62.f * (1.f - a) * (1.f - a);
				float q = p * N, i = ffloor(q), f = q - i;
				const float s = o.qs;
				f += (0.5f + 0.5f * fastTanh(s * (f - 0.5f)) / fastTanh(0.5f * s) - f) * clamp01(4.f * a);  // 0 %: none
				x = wrap01((i + f) / N);
				break;
			}
			case W_PM: x = wrap01(p + 0.5f * o.depth * mod); break;
			case W_RM: rm = 1.f + a * (mod - 1.f); break;
			default: break;
		}
		float y;
		const float s = o.spectAmt;
		switch (o.spect) {
			case S_FORMANT:
			case S_VOCODE: {
				float y0 = rd<X>(o, x);
				float h = sin01(0.5f * x);
				float y1 = o.lookB.read(wrap01(x * o.k)) * h * h * 1.6f;
				float m = (o.spect == S_VOCODE ? clamp01(s * 4.f) : clamp01(s * 5.f)) * o.gainB;
				y = y0 + (y1 - y0) * m;
				break;
			}
			case S_SHEPARD: {
				float y0 = rd<X>(o, x), y1 = o.lookB.read(wrap01(2.f * x));
				y = y0 + (y1 - y0) * s * o.gainB;
				break;
			}
			case S_SPECHP: y = rd<X>(o, x) - clamp01(8.f * s) * o.lookB.read(x); break;
			case S_STRETCH: {
				float low = o.lookB.read(x);
				y = low + (rd<X>(o, p2) - o.lookB.read(p2));
				break;
			}
			case S_INHARM: {  // (lot1512 atelier) the wave times a cosine at `inc2` the note: sidebands off the harmonics
				const float y0 = rd<X>(o, x);
				y = X ? y0 + (y0 * sin01(p2 + 0.25f) - y0) * clamp01(4.f * s) : y0;
				break;
			}
			default: y = rd<X>(o, x); break;
		}
		return y * rm;
	}

	// --- the filters ---------------------------------------------------------------------------
	static float driveIt(float x, float d) {
		if (d < 0.01f)
			return x;
		float g = 1.f + 9.f * d;
		return fastTanh(x * g) * 0.5f / fastTanh(0.5f * g);
	}
	/// (1.6) driveIt's curve on channel `ch` of filter `f`, nothing folded back; it comes in over the first
	/// percents of Drive (a drive an LFO opens does not jump by the two samples it takes).
	static float soften(Voice& vo, int f, int ch, float x) {
		const float d = vo.drv[f];
		SoftDrive& sd = vo.soft[f][ch];
		if (d < 0.01f) {
			sd.idle = true;
			return x;
		}
		const float y = sd.run(x, 1.f + 9.f * d);
		if (d >= 0.06f)
			return y;
		const float dry = driveIt(x, d);
		return dry + (y - dry) * (d - 0.01f) * 20.f;
	}
	/// (lot2012 onde) Filter `f`'s drive before its filter, channel `ch` (the X code):
	/// SOFT>F is the drive of before, its curve.
	static float drvIn(Voice& vo, int f, int ch, float x) {
		const int dx = vo.dx[f];
		if (dx == 0)
			return soften(vo, f, ch, x);
		return dx & 1 ? x : drvType(vo, f, ch, x);
	}
	/// ... and after it (F>...).
	static float drvOut(Voice& vo, int f, int ch, float y) { return vo.dx[f] & 1 ? drvType(vo, f, ch, y) : y; }
	static float drvType(Voice& vo, int f, int ch, float x) {
		if (vo.dx[f] < 2)
			return soften(vo, f, ch, x);  // F>SOFT: ONDE's curve after the filter
		if (vo.drv[f] < 0.01f) {
			vo.dIdle[f] = true;
			return x;
		}
		if (vo.dIdle[f]) {  // from rest: no stale samples in its half-bands
			vo.dIdle[f] = false;
			vo.dst[f][0].reset();
			vo.dst[f][1].reset();
		}
		return 0.66f * vo.dst[f][ch].process(2.f * x, vo.dset[f]);  // ONDE's 0.5 (driveIt's fixed point) as the stage's full scale; out as loud as SOFT at 70 % (measured)
	}
	template <bool X>
	float filter(FiltCh& c, int type, float x, float g, float reso, float vowel) const {
		switch (type) {
			case F_LADDER:
			case F_DIODE: {
				const bool diode = type == F_DIODE;
				const float G = g / (1.f + g), b = 1.f / (1.f + g);
				const float k = 4.1f * reso;
				float S = (G * G * G * c.s[0] + G * G * c.s[1] + G * c.s[2] + c.s[3]) * b;
				float u = (x * 0.5f - k * S) / (1.f + k * G * G * G * G);
				u = diode ? fastTanh(1.6f * u + 0.18f) - 0.178f : fastTanh(u);
				float in = u;
				for (int i = 0; i < 4; i++) {
					float vv = (in - c.s[i]) * G;
					float y = vv + c.s[i];
					c.s[i] = y + vv;
					if (diode)
						c.s[i] = c.s[i] / (1.f + 0.08f * std::fabs(c.s[i]));
					in = y;
				}
				if (!std::isfinite(c.s[0] + c.s[3]))
					c.reset();
				return in * 2.f * (1.f + 0.6f * k * 0.25f);
			}
			case F_LP24: {
				// CLEAN 24 as in racine/ExtraFilters.hpp. Butterworth at zero resonance.
				auto low = [g](float in, float* s, float k) {
					const float hp = (in - (k + g) * s[0] - s[1]) / (1.f + g * (k + g));
					const float bp = g * hp + s[0], lp = g * bp + s[1];
					s[0] = g * hp + bp;
					s[1] = g * bp + lp;
					return lp;
				};
				const float first = low(x, c.s, 1.847759f);
				return low(first, c.s + 2, 0.765367f - 0.745f * reso);
			}
			case F_LP12:
			case F_HP12:
			case F_BP12:
			case F_NOTCH:
			case F_MORPH: {
				const float kk = 2.f - 1.95f * reso;
				float hp = (x - (kk + g) * c.s1 - c.s2) / (1.f + g * (kk + g));
				float bp = g * hp + c.s1;
				float lp = g * bp + c.s2;
				c.s1 = g * hp + bp;
				c.s2 = g * bp + lp;
				if (!std::isfinite(c.s1 + c.s2)) {
					c.s1 = c.s2 = 0.f;
					return 0.f;
				}
				if (X && type == F_NOTCH)  // (lot1512 atelier) the band taken away
					return lp + hp;
				if (X && type == F_MORPH) {  // (lot1512 atelier) LP > BP > HP on `vowel` (F Morph)
					const float m = clamp01(vowel), b = bp * kk;
					return m < 0.5f ? lp + (b - lp) * (2.f * m) : b + (hp - b) * (2.f * m - 1.f);
				}
				return type == F_LP12 ? lp : (type == F_HP12 ? hp : bp * kk);
			}
			case F_COMBP:
			case F_COMBN: {
				// `g` is the comb's pitch in Hz here.
				float dly = clampf(sr / g, 2.f, 4000.f);
				float rp = static_cast<float>(c.at) - dly;
				int i0 = static_cast<int>(ffloor(rp));
				float fr = rp - static_cast<float>(i0);
				float a = c.comb[i0 & 4095], b2 = c.comb[(i0 + 1) & 4095];
				float d = a + (b2 - a) * fr;
				c.damp += 0.6f * (d - c.damp);
				float fb = (type == F_COMBP ? 1.f : -1.f) * 0.96f * reso;
				float w = x + fb * c.damp;
				w = clampf(w, -8.f, 8.f);
				c.comb[c.at & 4095] = w;
				c.at = (c.at + 1) & 4095;
				return (x + d) * 0.5f * (1.f - 0.4f * reso);
			}
			case F_FORMANT: {
				// A E I O U along the cutoff, three bands; `g` unused (the bands' own).
				static const float kF[5][3] = {{800, 1150, 2900}, {400, 1600, 2700}, {300, 2300, 3000}, {450, 800, 2830}, {325, 700, 2530}};
				static const float kG[3] = {1.f, 0.6f, 0.3f};
				float seg = clamp01(vowel) * 4.f;
				int i = seg >= 4.f ? 3 : static_cast<int>(seg);
				float fr = seg - static_cast<float>(i), out = 0.f;
				const float kk = 0.25f - 0.2f * reso;
				for (int band = 0; band < 3; band++) {
					float hz = kF[i][band] + (kF[i + 1][band] - kF[i][band]) * fr;
					float gg = prewarp(X ? hz / osDiv : hz, sr);  // (part E) at the rate oversampled
					float hp = (x - (kk + gg) * c.f1[band] - c.f2[band]) / (1.f + gg * (kk + gg));
					float bp = gg * hp + c.f1[band];
					float lp = gg * bp + c.f2[band];
					c.f1[band] = gg * hp + bp;
					c.f2[band] = gg * bp + lp;
					out += bp * kk * kG[band] * 1.5f;
				}
				if (!std::isfinite(out)) {
					c.reset();
					return 0.f;
				}
				return out;
			}
			default: return x;
		}
	}

	// --- (lot1512 atelier, part E) the filters oversampled ------------------------------------------
	// An option of ATELIER (off: the code of before): 2x or 4x around the two
	// filters and their drive, halfband FIRs of 15 taps (7 of them non-zero), 4
	// samples of latency a stage. Taken at each note (voiceOs): no click when it
	// changes. RACINE's circuits and the combs run at that rate with their
	// frequency divided; ONDE's own filters with their coefficient halved
	// (tan(w / 2) from tan(w)).
	static constexpr float kHbRaw[4] = {0.30939f, -0.08593f, 0.03238f, -0.00930f};
	static float hb(int k) { return kHbRaw[k] * 0.25f / (kHbRaw[0] + kHbRaw[1] + kHbRaw[2] + kHbRaw[3]); }
	struct HbUp {
		float x[8] = {};
		void push(float in, float& o0, float& o1) {
			for (int k = 7; k > 0; k--)
				x[k] = x[k - 1];
			x[0] = in;
			o0 = x[4];
			o1 = 2.f * (hb(0) * (x[4] + x[3]) + hb(1) * (x[5] + x[2]) + hb(2) * (x[6] + x[1]) + hb(3) * (x[7] + x[0]));
		}
	};
	struct HbDn {
		float e[5] = {}, o[9] = {};
		float push(float z0, float z1) {
			for (int k = 4; k > 0; k--)
				e[k] = e[k - 1];
			for (int k = 8; k > 0; k--)
				o[k] = o[k - 1];
			e[0] = z0;
			o[0] = z1;
			return 0.5f * e[4] + hb(0) * (o[4] + o[5]) + hb(1) * (o[3] + o[6]) + hb(2) * (o[2] + o[7]) + hb(3) * (o[1] + o[8]);
		}
	};
	int oversample = 1;  // 1, 2, 4: the option (ATELIER sets it)
	float osDiv = 1.f;   // the rate oversampled, for the FORMANT's bands
	uint8_t voiceOs[kVoices] = {};
	HbUp osUp[kVoices][2][4];
	HbDn osDn[kVoices][2][2];
	void osSection(Voice& vo, int vi, int route, int t1, int t2, float aL, float aR, float bL, float bR, float& oL, float& oR) {
		const int stages = voiceOs[vi] >= 4 ? 2 : 1, n = 1 << stages;
		auto og = [&](int t, float g) {
			if (modelFilter(t) || t == F_COMBP || t == F_COMBN)
				return g / static_cast<float>(n);
			if (t == F_FORMANT)
				return g;
			for (int k = 0; k < stages; k++)
				g = g / (1.f + std::sqrt(1.f + g * g));
			return g;
		};
		const float g1 = og(t1, vo.g[0]), g1r = og(t1, vo.gR[0]), g2 = og(t2, vo.g[1]), g2r = og(t2, vo.gR[1]);
		float in[4][4];
		const float src[4] = {aL, aR, bL, bR};
		for (int c = 0; c < 4; c++) {
			float u0, u1;
			osUp[vi][0][c].push(src[c], u0, u1);
			if (stages == 1) {
				in[c][0] = u0;
				in[c][1] = u1;
			}
			else {
				osUp[vi][1][c].push(u0, in[c][0], in[c][1]);
				osUp[vi][1][c].push(u1, in[c][2], in[c][3]);
			}
		}
		auto one = [&](int f, int t, float x, float g, FiltCh& c, int slot) {
			if (t == F_OFF)
				return x;
			const int ch = slot & 1;
			const float d = drvIn(vo, f, ch, x);  // (lot2012 onde) its type, its place
			if (modelFilter(t))
				return drvOut(vo, f, ch, model(vi, slot, t, d, g, vo.res[f], c));
			return drvOut(vo, f, ch, filter<true>(c, t, d, g, vo.res[f], vo.vow[f]));
		};
		float wa = 1.f, wb = 0.f;
		if (route != RT_SERIAL) {
			const float mix = vo.fmix;
			wa = 1.41421356f * (1.f - mix);
			wb = 1.41421356f * mix;
			if (route == RT_SPLIT) {
				wa = mix < 0.5f ? 1.f : 2.f * (1.f - mix);
				wb = mix > 0.5f ? 1.f : 2.f * mix;
			}
		}
		osDiv = static_cast<float>(n);
		float zl[4], zr[4];
		for (int k = 0; k < n; k++) {
			const float yl = one(0, t1, in[0][k], g1, vo.filt[0][0], 0), yr = one(0, t1, in[1][k], g1r, vo.filt[0][1], 1);
			if (route == RT_SERIAL) {
				zl[k] = one(1, t2, yl, g2, vo.filt[1][0], 2);
				zr[k] = one(1, t2, yr, g2r, vo.filt[1][1], 3);
				continue;
			}
			const float xl = route == RT_PARALLEL ? in[0][k] : in[2][k], xr = route == RT_PARALLEL ? in[1][k] : in[3][k];
			zl[k] = wa * yl + wb * one(1, t2, xl, g2, vo.filt[1][0], 2);
			zr[k] = wa * yr + wb * one(1, t2, xr, g2r, vo.filt[1][1], 3);
		}
		osDiv = 1.f;
		if (stages == 1) {
			oL = osDn[vi][0][0].push(zl[0], zl[1]);
			oR = osDn[vi][0][1].push(zr[0], zr[1]);
			return;
		}
		const float l0 = osDn[vi][1][0].push(zl[0], zl[1]), l1 = osDn[vi][1][0].push(zl[2], zl[3]);
		const float r0 = osDn[vi][1][1].push(zr[0], zr[1]), r1 = osDn[vi][1][1].push(zr[2], zr[3]);
		oL = osDn[vi][0][0].push(l0, l1);
		oR = osDn[vi][0][1].push(r0, r1);
	}

	/// (lot1512 atelier) RACINE's circuit `type` (F_MODEL ..) on slot `slot` of
	/// voice `vi`, `hz` its cutoff; with no circuits handed: the LADDER.
	float model(int vi, int slot, int type, float x, float hz, float reso, FiltCh& c) const {
		if (models)
			return 0.2f * models->run(vi, slot, type - F_MODEL, 5.f * x, hz, reso);  // ONDE's +-1 as Rack's +-5 V
		return filter<true>(c, F_LADDER, x, prewarp(hz, sr), reso, 0.f);
	}

	/// (corrlis) Both channels of filter `f` of a voice, with its drive. A voice whose two channels are the same
	/// to the bit (one oscillator voice in the middle, SUB, noise) computes one and copies it.
	template <bool X>
	void filterLR(Voice& vo, int f, int type, float xl, float xr, float& yl, float& yr) const {
		FiltCh &a = vo.filt[f][0], &b = vo.filt[f][1];
		constexpr size_t kHead = offsetof(FiltCh, comb);  // what every type but the combs keeps
		const bool twin = !std::memcmp(&xl, &xr, sizeof(xl)) && vo.g[f] == vo.gR[f] && type != F_COMBP && type != F_COMBN && !(X && vo.dx[f] >= 2)
		                  && !std::memcmp(&a, &b, kHead);
		if (X) {
			yl = drvOut(vo, f, 0, filter<X>(a, type, drvIn(vo, f, 0, xl), vo.g[f], vo.res[f], vo.vow[f]));
			if (!twin)
				yr = drvOut(vo, f, 1, filter<X>(b, type, drvIn(vo, f, 1, xr), vo.gR[f], vo.res[f], vo.vow[f]));
		}
		else {
			yl = filter<X>(a, type, soften(vo, f, 0, xl), vo.g[f], vo.res[f], vo.vow[f]);
			if (!twin)
				yr = filter<X>(b, type, soften(vo, f, 1, xr), vo.gR[f], vo.res[f], vo.vow[f]);
		}
		if (twin) {
			std::memcpy(static_cast<void*>(&b), &a, kHead);
			if (vo.drv[f] >= 0.01f)
				vo.soft[f][1] = vo.soft[f][0];
			yr = yl;
		}
	}
	/// (lot2012 lisiere2) model() on both channels of filter `f`.
	void model2(int vi, int f, int type, float xl, float xr, Voice& vo, float& yl, float& yr) const {
		if (models) {
			models->run2(vi, 2 * f, type - F_MODEL, 5.f * xl, 5.f * xr, vo.g[f], vo.gR[f], vo.res[f], yl, yr);
			yl *= 0.2f;
			yr *= 0.2f;
			return;
		}
		yl = model(vi, 2 * f, type, xl, vo.g[f], vo.res[f], vo.filt[f][0]);
		yr = model(vi, 2 * f + 1, type, xr, vo.gR[f], vo.res[f], vo.filt[f][1]);
	}

	// --- one sample -------------------------------------------------------------------------------
	/// `press`: the pressure of each MIDI note (0..1), nullptr = none.
	/// (lot1512 atelier) True while one of the new options is on: the engine runs
	/// its extended code (X); else the code of before (the sound of before to the bit).
	bool extended() const {
		const ParamDef* d = params();
		for (int p = kParamsOld; p < P_COUNT; p++)
			if (p != P_VOICES && p != P_SHAPES && (p < P_PHOFF || p >= P_PHOFF + kOsc) && v[p] != d[p].def)  // (lot2012 onde) SHAPES: the tables' choice, either code
				return true;
		for (int k = 0; k < kOsc; k++)
			if (iv(oscP(k, OP_WARP)) >= W_COUNT || iv(oscP(k, OP_SPECT)) >= S_COUNT)
				return true;
		if (iv(filtP(0, FP_TYPE)) >= F_COUNT || iv(filtP(1, FP_TYPE)) >= F_COUNT || iv(P_NOISETYPE) >= kNoiseOld)
			return true;
		for (int l = 0; l < kLfos; l++)
			if (iv(lfoP(l, LF_SHAPE)) >= SH_COUNT)
				return true;
		for (int i = 0; i < kLinks; i++)
			if (iv(linkP(i, LK_SRC)) >= SRC_COUNT_OLD)
				return true;
		for (int i = kVoicesOld; i < kVoices; i++)  // still ringing from the extended code
			if (voice[i].active())
				return true;
		if (oversample > 1 || curveTimed[0] || curveTimed[1])  // (lot1512 atelier, parts D, E) ATELIER's options
			return true;
		for (int i = 0; i < kVoicesOld; i++)
			if (voiceOs[i] > 1 && voice[i].active())
				return true;
		return false;
	}
	bool extOn = false;
	void process(const float* press, float& l, float& r) {
		if (blockCount <= 1)  // a block starts at this sample: the options read again
			extOn = extended();
		if (extOn)
			processT<true>(press, l, r);
		else
			processT<false>(press, l, r);
	}
	/// (lot1512 atelier) The voices the sample loop walks: 8 for the code of before
	/// (its loops of 8, its rounding), 16 for the extended code.
	template <bool X>
	auto voices() -> Voice (&)[X ? kVoices : kVoicesOld] {
		return *reinterpret_cast<Voice(*)[X ? kVoices : kVoicesOld]>(voice);
	}
	template <bool X>
	ONDE_X_NOINLINE void processT(const float* press, float& l, float& r) {
		l = r = 0.f;
		uint32_t alive = onMask & ((1u << (X ? kVoices : kVoicesOld)) - 1u);
		for (uint32_t w = alive; w; w &= w - 1u)
			if (const int i = __builtin_ctz(w); !voice[i].active())
				alive &= ~(1u << i), onMask &= ~(1u << i);
		if (!alive) {  // nothing at rest
			dcL = dcR = dcXL = dcXR = 0.f;
			shownAny = false;
			return;
		}
		const float dtS = 1.f / sr;
		if (--blockCount <= 0) {
			blockCount = kBlock;
			if (blockHook)  // (corr2 onde, O5) the machine's sources handed now: the block reads them at once
				blockHook(blockCtx);
			const float dt = kBlock * dtS;
			for (int i = 0; i < 128; i++)
				pressNow[i] = press ? press[i] : 0.f;
			for (int li = 0; li < (X ? kLfosAll : kLfos); li++) {
				int mode = iv(lfoP(li, LF_MODE));
				float hz = mode == LM_FREEBPM ? (bpm / 60.f) / kDivBeats[divOf(v[lfoP(li, LF_RATE)])] : lfoHz(v[lfoP(li, LF_RATE)]);
				freePh[li] = wrap01(freePh[li] + hz * dt);
			}
			used = 0;
			for (int i = 0; i < kLinks; i++) {
				int sx = iv(linkP(i, LK_SRC));
				if (sx != SRC_OFF && iv(linkP(i, LK_DST)) > 0) {
					used |= sourceBit(sx);
					if constexpr (X) {
						const int ax = iv(P_LINKAUX + i);  // (lot1512 atelier)
						if (ax != SRC_OFF)
							used |= sourceBit(ax);
					}
				}
			}
			newest = 0;
			for (const Voice& vo : voices<X>())
				if (vo.active() && vo.age > newest)
					newest = vo.age;
			for (Voice& vo : voices<X>())
				if (vo.active())
					block<X>(vo, dt);
			quality = iv(P_QUALITY);
		}
		const float e1 = curveExp(v[P_CRV1]);
		const int route = iv(P_ROUTE);
		const int t1 = iv(filtP(0, FP_TYPE)), t2 = iv(filtP(1, FP_TYPE));
		const float glide = 1.f / static_cast<float>(kBlock);
		const int subOct = iv(P_SUBOCT), subWave = iv(P_SUBWAVE), noiseType = iv(P_NOISETYPE);
		const float velAmp = clamp01(v[P_VELAMP]);
		uint32_t left = alive;  // (the loop of before over them: its shape decides the last bit of the sums)
		for (Voice& vo : voices<X>()) {
			const bool here = left & 1u;
			left >>= 1;
			if (!here)
				continue;
			float a = vo.env[0].step<X>(dtS, vo.eA, vo.eD, vo.eS, vo.eR, e1);
			if (!vo.active()) {
				vo.held = false;
				continue;
			}
			float aL = 0.f, aR = 0.f, bL = 0.f, bR = 0.f;  // into filter 1, into filter 2 (SPLIT)
			for (int k = 0; k < kOsc; k++) {
				Osc& o = vo.osc[k];
				if (o.on)
					o.lvl += (o.lvlTo - o.lvl) * glide;
				if (!o.on || (o.lvl < 1e-5f && o.lvlTo < 1e-5f)) {
					// (1.6) Silent, it no longer bends the next one (FM, RM, PM of the one before): its last
					// sample stayed there, a detune or a gain for the rest of the note; RM of nothing was silence.
					const int w = vo.osc[(k + 1) % kOsc].warp;
					if (w == W_FM || w == W_PM || w == W_RM)
						o.last += ((w == W_RM ? 1.f : 0.f) - o.last) * glide;
					continue;
				}
				const float mod = vo.osc[(k + kOsc - 1) % kOsc].last;
				const float fm = o.warp == W_FM ? 1.f + 4.f * o.depth * mod : 1.f;
				float sl = 0.f, sr2 = 0.f;
				for (int u = 0; u < o.n; u++) {
					float p = o.ph[u] + o.inc[u] * fm;
					p -= ffloor(p);
					o.ph[u] = p;
					float p2 = 0.f;
					if (o.spect == S_STRETCH || (X && o.spect == S_INHARM)) {
						p2 = o.ph2[u] + o.inc[u] * fm * o.inc2;
						p2 -= ffloor(p2);
						o.ph2[u] = p2;
					}
					float y = wave<X>(o, p, p2, mod);
					sl += y * o.gl[u];
					sr2 += y * o.gr[u];
				}
				o.last = 0.5f * (sl + sr2);
				if (o.spect == S_DISPERSE && o.spectAmt > 0.001f) {
					float c = 0.95f * o.spectAmt;
					for (int st = 0; st < 6; st++) {
						float yl = -c * sl + o.ap[st][0];
						o.ap[st][0] = sl + c * yl;
						sl = yl;
						float yr = -c * sr2 + o.ap[st][1];
						o.ap[st][1] = sr2 + c * yr;
						sr2 = yr;
					}
				}
				if (o.fw > 0.f)
					o.fold.at(0, sl, sr2, o.fg, o.fw, o.fb, o.ft);
				sl *= o.lvl;
				sr2 *= o.lvl;
				if (route == RT_SPLIT && k > 0) {
					bL += sl;
					bR += sr2;
				}
				else {
					aL += sl;
					aR += sr2;
				}
			}
			// SUB and NOISE.
			float sub = vo.subLvl;
			if (sub > 0.001f) {
				vo.subPh = wrap01(vo.subPh + vo.hzNow / (subOct ? 4.f : 2.f) / sr);
				float s = sin01(vo.subPh);
				if (subWave)
					s = fastTanh(3.f * s);
				aL += 0.8f * sub * s;
				aR += 0.8f * sub * s;
			}
			float nz = vo.noiseLvl;
			if (nz > 0.001f) {
				float w = rng.bi(), n;
				float col = vo.noiseCol;
				if (X && noiseType >= kNoiseOld) {  // (lot1512 atelier) the textures, DIGI
					if (noiseType == kNoiseAll - 1) {
						vo.dgPh += vo.hzNow * exp2f_(5.f * col - 1.f) / sr;
						if (vo.dgPh >= 1.f) {
							vo.dgPh -= ffloor(vo.dgPh);
							vo.dgHold = rng2.bi();
						}
						n = vo.dgHold * 0.8f;
					}
					else {
						constexpr int kLoop = Textures::kLen - 2048;
						const float* t = tex->at(noiseType - kNoiseOld);
						vo.txPos = vo.txPos + 1 >= kLoop ? 0 : vo.txPos + 1;
						vo.nlp += (0.05f + 0.95f * col * col) * (t[vo.txPos] - vo.nlp);
						n = vo.nlp * 1.4f;
					}
				}
				else if (noiseType == 2) {
					float gg = prewarp(vo.hzNow * exp2f_(6.f * col - 3.f), sr);
					float hp = (w - (0.3f + gg) * vo.ns1 - vo.ns2) / (1.f + gg * (0.3f + gg));
					float bp = gg * hp + vo.ns1;
					float lp = gg * bp + vo.ns2;
					vo.ns1 = gg * hp + bp;
					vo.ns2 = gg * bp + lp;
					n = bp * 1.6f;
				}
				else {
					if (noiseType == 1) {
						vo.pk0 = 0.99765f * vo.pk0 + w * 0.0990460f;
						vo.pk1 = 0.96300f * vo.pk1 + w * 0.2965164f;
						vo.pk2 = 0.57000f * vo.pk2 + w * 1.0526913f;
						w = (vo.pk0 + vo.pk1 + vo.pk2 + w * 0.1848f) * 0.25f;
					}
					vo.nlp += (0.05f + 0.95f * col * col) * (w - vo.nlp);
					n = vo.nlp;
				}
				n *= 0.6f * nz;
				if (route == RT_SPLIT) {
					bL += n;
					bR += n;
				}
				else {
					aL += n;
					aR += n;
				}
			}
			// The fold after the mix (filter 1's way; SPLIT: filter 2's way unfolded).
			if (vo.fw > 0.f) {
				aL *= 0.7f;
				aR *= 0.7f;
				vo.fold.at(0, aL, aR, vo.fg, vo.fw, vo.fb, vo.ft);
				aL *= 1.f / 0.7f;
				aR *= 1.f / 0.7f;
			}
			// The filters.
			for (int f = 0; f < 2; f++) {
				vo.g[f] += (vo.gTo[f] - vo.g[f]) * glide;
				vo.gR[f] += (vo.gRTo[f] - vo.gR[f]) * glide;
			}
			float oL, oR;
			[[maybe_unused]] const int vi = static_cast<int>(&vo - voice);
			if (X && voiceOs[vi] > 1)  // (lot1512 atelier, part E) the filters and their drive oversampled
				osSection(vo, vi, route, t1, t2, aL, aR, bL, bR, oL, oR);
			else {
				auto f1 = [&](float xl, float xr, float& yl, float& yr) {
					if (t1 == F_OFF) {
						yl = xl;
						yr = xr;
						return;
					}
					if (X && modelFilter(t1)) {  // (lot1512 atelier); (lot2012 onde) the drive's type and place
						model2(vi, 0, t1, drvIn(vo, 0, 0, xl), drvIn(vo, 0, 1, xr), vo, yl, yr);
						yl = drvOut(vo, 0, 0, yl);
						yr = drvOut(vo, 0, 1, yr);
						return;
					}
					filterLR<X>(vo, 0, t1, xl, xr, yl, yr);  // (corrlis)
				};
				auto f2 = [&](float xl, float xr, float& yl, float& yr) {
					if (t2 == F_OFF) {
						yl = xl;
						yr = xr;
						return;
					}
					if (X && modelFilter(t2)) {  // (lot1512 atelier); (lot2012 onde) the drive's type and place
						model2(vi, 1, t2, drvIn(vo, 1, 0, xl), drvIn(vo, 1, 1, xr), vo, yl, yr);
						yl = drvOut(vo, 1, 0, yl);
						yr = drvOut(vo, 1, 1, yr);
						return;
					}
					filterLR<X>(vo, 1, t2, xl, xr, yl, yr);
				};
				if (route == RT_SERIAL) {
					float yl, yr;
					f1(aL, aR, yl, yr);
					f2(yl, yr, oL, oR);
				}
				else {
					float mix = vo.fmix;
					float yl, yr, zl, zr;
					f1(aL, aR, yl, yr);
					if (route == RT_PARALLEL)
						f2(aL, aR, zl, zr);
					else
						f2(bL, bR, zl, zr);
					float wa = 1.41421356f * (1.f - mix), wb = 1.41421356f * mix;
					if (route == RT_SPLIT) {
						wa = mix < 0.5f ? 1.f : 2.f * (1.f - mix);
						wb = mix > 0.5f ? 1.f : 2.f * mix;
					}
					oL = wa * yl + wb * zl;
					oR = wa * yr + wb * zr;
				}
			}
			if constexpr (X)
				if (vo.fw > 0.f && vo.fold.plays >= Fold::kAfter) {  // (29/12) the fold after the filters (both ways of SPLIT)
					oL *= 0.7f;
					oR *= 0.7f;
					vo.fold.at(Fold::kAfter, oL, oR, vo.fg, vo.fw, vo.fb, vo.ft);
					oL *= 1.f / 0.7f;
					oR *= 1.f / 0.7f;
				}
			float gain = a * (1.f - velAmp * (1.f - vo.vel)) * vo.level;
			if constexpr (X) {
				const float vs = clamp01(v[P_VSPREAD]);  // (lot1512 atelier) the voices across the stereo
				if (vs > 0.f) {
					const float pan = vs * ((vi & 1) ? 1.f : -1.f) * (0.4f + 0.2f * static_cast<float>((vi >> 1) & 3));
					oL *= pan > 0.f ? 1.f - pan : 1.f;
					oR *= pan < 0.f ? 1.f + pan : 1.f;
				}
			}
			oL *= gain;
			oR *= gain;
			if (vo.joinLeft)  // (1.6) a note that took it while it sounded
				joinIn(vo, oL, oR);
			vo.wasL = vo.lastL;
			vo.wasR = vo.lastR;
			vo.lastL = oL;
			vo.lastR = oR;
			l += oL;
			r += oR;
		}
		// Width (mid / side), the DC, the output: about 2 V a note.
		float wdt = 2.f * clamp01(v[P_WIDTH]);
		float m = 0.5f * (l + r), s = 0.5f * (l - r) * wdt;
		l = m + s;
		r = m - s;
		const float dcA = 1.f - 6.2831853f * 8.f / sr;
		float yl = l - dcXL + dcA * dcL, yr = r - dcXR + dcA * dcR;
		dcXL = l;
		dcXR = r;
		dcL = yl;
		dcR = yr;
		l = std::isfinite(yl) ? limit(yl * 3.3f) : 0.f;
		r = std::isfinite(yr) ? limit(yr * 3.3f) : 0.f;
		if (!std::isfinite(dcL + dcR))
			dcL = dcR = dcXL = dcXR = 0.f;
	}

	/// Straight up to 7 V, then a soft knee to 10 V: a curve all along made
	/// harmonics of its own that folded back (-45 dB at C7, measured).
	static float limit(float x) {
		float a = std::fabs(x);
		if (a <= 7.f)
			return x;
		float y = 7.f + 3.f * fastTanh((a - 7.f) * (1.f / 3.f));
		return x < 0.f ? -y : y;
	}

	// --- the words of the display ---------------------------------------------------------------
	static void pct(char* out, size_t n, float x) { std::snprintf(out, n, "%d%%", static_cast<int>(std::lround(x * 100.f))); }
	static void spct(char* out, size_t n, float x) { std::snprintf(out, n, "%+d%%", static_cast<int>(std::lround(x * 100.f))); }
	static void time(char* out, size_t n, float s) {
		if (s < 1.f)
			std::snprintf(out, n, "%.0fms", static_cast<double>(s * 1000.f));
		else
			std::snprintf(out, n, "%.1fs", static_cast<double>(s));
	}
	static void hzText(char* out, size_t n, float hz) {
		if (hz < 1.f)
			std::snprintf(out, n, "%.2fHz", static_cast<double>(hz));
		else if (hz < 1000.f)
			std::snprintf(out, n, hz < 10.f ? "%.1fHz" : "%.0fHz", static_cast<double>(hz));
		else
			std::snprintf(out, n, "%.1fkHz", static_cast<double>(hz / 1000.f));
	}
	static void curveText(char* out, size_t n, float c) {
		int k = static_cast<int>(std::lround(c * 100.f));
		if (k == 0)
			std::snprintf(out, n, "LIN");
		else
			std::snprintf(out, n, k > 0 ? "EXP %d" : "LOG %d", k > 0 ? k : -k);
	}
	/// (corr2 onde, O4) A link's Curve in the routes' words: LIN, EXP and LOG at
	/// +-50 % (the routes' EXP and LOG exactly), "EXP 30" / "LOG 80" between; a
	/// sound of 14/12 (law 0) says "ROOT 50" for its negative curve (a root x^e).
	static void linkCurveText(char* out, size_t n, float c, int law) {
		int k = static_cast<int>(std::lround(c * 100.f));
		if (k == 0)
			std::snprintf(out, n, "LIN");
		else if (k == 50 || (k == -50 && law))
			std::snprintf(out, n, k > 0 ? "EXP" : "LOG");
		else
			std::snprintf(out, n, k > 0 ? "EXP %d" : (law ? "LOG %d" : "ROOT %d"), k > 0 ? k : -k);
	}
	/// Position `i` of a "A|B|C" list into `out`.
	static void stepTo(const char* steps, int i, char* out, size_t n) {
		int at = 0;
		const char* s = steps ? steps : "";
		while (at < i && *s) {
			if (*s == '|')
				at++;
			s++;
		}
		size_t k = 0;
		while (s[k] && s[k] != '|' && k + 1 < n) {
			out[k] = s[k];
			k++;
		}
		if (n)
			out[k] = 0;
	}
	/// What param `id` reads (a MATRIX control: the link chosen), with its unit;
	/// "~" before it while a link moves it (the value heard). False: never (all have words).
	bool valueText(int id, char* out, size_t size) const {
		int p = pageParam(id);
		if (p < 0 || p >= P_COUNT)
			return false;
		const ParamDef& d = params()[p];
		float x = v[p];
		bool moved = false;
		if (!d.stepped && shownAny && std::fabs(shown[p]) > 1e-4f) {
			x = clampf(x + shown[p] * (d.hi - d.lo), d.lo, d.hi);
			moved = true;
		}
		char b[24];
		textOf(p, x, b, sizeof(b));
		std::snprintf(out, size, moved ? "~%s" : "%s", b);
		return true;
	}
	void textOf(int p, float x, char* out, size_t n) const {
		const ParamDef& d = params()[p];
		int i = static_cast<int>(std::lround(clampf(x, d.lo, d.hi)));
		if (p < P_SUBLVL) {
			int k = p % OP_COUNT;
			switch (k) {
				case OP_TABLE: stepTo(d.steps, i, out, n); return;
				case OP_WARP: stepTo(kWarpSteps, i, out, n); return;
				case OP_SPECT: stepTo(kSpectSteps, i, out, n); return;
				case OP_POS:  // (lot2012 onde) ANALOG: the shape's name, "SIN>TRI" between two
					if (iv(p - OP_POS + OP_TABLE) == 0) {
						shapeText(x, out, n);
						return;
					}
					pct(out, n, x);
					return;
				case OP_UNISON: std::snprintf(out, n, "%d v", i); return;
				case OP_DETUNE: std::snprintf(out, n, "%.0fct", static_cast<double>(detuneCents(x))); return;  // (corr2 onde) "ct" as CANOPEE's Fine
				case OP_OCT: std::snprintf(out, n, "%+d oct", i); return;
				case OP_SEMI: std::snprintf(out, n, "%+d st", i); return;
				case OP_FINE: std::snprintf(out, n, "%+dct", static_cast<int>(std::lround(x * 100.f))); return;
				case OP_PAN: {
					int q = static_cast<int>(std::lround(x * 100.f));
					if (q == 0)
						std::snprintf(out, n, "C");
					else
						std::snprintf(out, n, "%c%d", q < 0 ? 'L' : 'R', q < 0 ? -q : q);
					return;
				}
				default: pct(out, n, x); return;
			}
		}
		if (p >= P_LINKS && p < P_LAW) {
			int k = (p - P_LINKS) % LK_COUNT;
			switch (k) {
				case LK_SRC: std::snprintf(out, n, "%s", sourceName(i)); return;
				case LK_DST: std::snprintf(out, n, "%s", dests()[i].name); return;
				case LK_AMT: spct(out, n, x); return;
				default: linkCurveText(out, n, x, iv(P_LAW)); return;
			}
		}
		if (p >= P_LFO && p < P_M1) {
			int li = (p - P_LFO) / LF_COUNT, k = (p - P_LFO) % LF_COUNT;
			switch (k) {
				case LF_SHAPE: stepTo(kShapeSteps, i, out, n); return;
				case LF_MODE: stepTo(kModeSteps, i, out, n); return;
				case LF_RATE:
					if (iv(lfoP(li, LF_MODE)) >= LM_FREEBPM)
						std::snprintf(out, n, "%s", kDivNames[divOf(x)]);
					else
						hzText(out, n, lfoHz(x));
					return;
				default:
					if (x < 0.001f)
						std::snprintf(out, n, "OFF");
					else
						time(out, n, seconds(x));
					return;
			}
		}
		if (p >= P_ENV && p < P_CRV1) {
			int k = (p - P_ENV) % 4;
			if (k == 2)
				pct(out, n, x);
			else
				time(out, n, seconds(x));
			return;
		}
		if ((p >= P_F1 && p < P_ROUTE)) {
			int k = (p - P_F1) % FP_COUNT;
			switch (k) {
				case FP_TYPE: stepTo(kFiltSteps, i, out, n); return;
				case FP_CUTOFF: hzText(out, n, cutoffHz(x)); return;
				case FP_ENVAMT: std::snprintf(out, n, "%+.1foct", static_cast<double>(6.f * x)); return;
				default: pct(out, n, x); return;
			}
		}
		if (p > P_LAW && newText(p, x, i, out, n))  // (lot1512 atelier)
			return;
		switch (p) {
			case P_SUBWAVE: case P_SUBOCT: case P_NOISETYPE: case P_ROUTE: case P_LEGATO:
				stepTo(d.steps, i, out, n);
				return;
			case P_QUALITY: {
				// (corr2 onde, O10, P13) what it costs: % of one core, 8 notes x 3 osc x 16 unison,
				// Rack's flags (tools/finale2_cpu_onde.cpp, réanalyse 14/12 and corr2, a calm PC)
				static const char* const kCost[Q_COUNT] = {"ECO " ONDE_COST_ECO, "NORM " ONDE_COST_NORMAL, "HIGH " ONDE_COST_HIGH};
				std::snprintf(out, n, "%s", kCost[i < 0 ? 0 : (i >= Q_COUNT ? Q_COUNT - 1 : i)]);
				return;
			}
			case P_GLIDE:
				if (glideSec(x) <= 0.f)
					std::snprintf(out, n, "OFF");
				else
					time(out, n, glideSec(x));
				return;
			case P_TUNE: std::snprintf(out, n, "%+dct", static_cast<int>(std::lround(x * 100.f))); return;
			case P_CRV1: case P_CRV2: case P_CRV3: curveText(out, n, x); return;
			case P_WIDTH: pct(out, n, 2.f * x); return;
			case P_LINK: {
				bool on = iv(linkP(i, LK_SRC)) != SRC_OFF && iv(linkP(i, LK_DST)) > 0;
				std::snprintf(out, n, "L%d %s", i + 1, on ? "ON" : "--");
				return;
			}
			case P_RNDRATE: hzText(out, n, rndHz(x)); return;
			case P_LFOSEED: std::snprintf(out, n, "#%d", i); return;
			default: pct(out, n, x); return;
		}
	}
	/// (lot1512 atelier) The words of the params after P_LAW (false: a plain %).
	bool newText(int p, float x, int i, char* out, size_t n) const {
		const ParamDef& d = params()[p];
		if (p == P_VOICES) {
			std::snprintf(out, n, "%d v", i);
			return true;
		}
		if (p == P_DRIVEX || p == P_DRIVEX + 1 || (p >= P_FTYPE && p <= P_FPLACE)) {  // (lot2012 onde), (29/12) the folds
			stepTo(d.steps, i, out, n);
			return true;
		}
		if (p == P_FENV) {
			spct(out, n, x);
			return true;
		}
		if ((p >= P_UNIMODE && p < P_PHOFF) || (p >= P_TABLEB && p < P_TMORPH) || p == P_ENVMODE || p == P_ENVMODE + 1 ||
		    p == P_VELCURVE || p == P_GLIDEMODE || (p >= P_GENT && p < P_GENT_END && (p - P_GENT) % 4 == 0)) {
			stepTo(d.steps, i, out, n);
			return true;
		}
		if (p >= P_LFOX && p < P_LFODLY) {
			const int li = kLfos + (p - P_LFOX) / LF_COUNT, k = (p - P_LFOX) % LF_COUNT;
			switch (k) {
				case LF_SHAPE: stepTo(kShapeSteps, i, out, n); return true;
				case LF_MODE: stepTo(kModeSteps, i, out, n); return true;
				case LF_RATE:
					if (iv(lfoP(li, LF_MODE)) >= LM_FREEBPM)
						std::snprintf(out, n, "%s", kDivNames[divOf(x)]);
					else
						hzText(out, n, lfoHz(x));
					return true;
				default: break;
			}
		}
		if ((p >= P_LFOX && p < P_LFODLY) || (p >= P_LFODLY && p < P_LFOSMTH)) {  // a FADE, a DELAY
			if (x < 0.001f)
				std::snprintf(out, n, "OFF");
			else
				time(out, n, seconds(x));
			return true;
		}
		if (p >= P_ENV4 && p < P_CRV4) {
			if (p - P_ENV4 == 2)
				pct(out, n, x);
			else
				time(out, n, seconds(x));
			return true;
		}
		if (p == P_CRV4) {
			curveText(out, n, x);
			return true;
		}
		if (p >= P_LINKAUX && p < P_CURVEA) {
			std::snprintf(out, n, "%s", i == SRC_OFF ? "OFF" : sourceName(i));
			return true;
		}
		if (p >= P_CURVEA && p < P_FMORPH) {
			spct(out, n, x);
			return true;
		}
		if (p == P_FMORPH || p == P_FMORPH + 1) {
			const int q = static_cast<int>(std::lround(x * 100.f));
			if (q == 0 || q == 50 || q == 100)
				std::snprintf(out, n, "%s", q == 0 ? "LP" : (q == 50 ? "BP" : "HP"));
			else
				std::snprintf(out, n, q < 50 ? "LP>BP %d" : "BP>HP %d", q < 50 ? 2 * q : 2 * q - 100);
			return true;
		}
		if (p >= P_GENT && p < P_GENT_END && (p - P_GENT) % 4 == 1) {
			std::snprintf(out, n, "#%d", i);
			return true;
		}
		return false;
	}
	/// "L3 LFO 1>O1 Pos +12%": a link in a line (34 signs at most).
	void linkText(int i, char* out, size_t n) const {
		std::snprintf(out, n, "L%d %s>%s %+d%%", i + 1, sourceName(iv(linkP(i, LK_SRC))), dests()[iv(linkP(i, LK_DST))].name,
		              static_cast<int>(std::lround(v[linkP(i, LK_AMT)] * 100.f)));
	}
	/// The link from `src` to the destination of param `p` (made in the first free
	/// place, -1 = none free or `p` no destination); `amount` added to its amount.
	int linkTurn(int src, int p, float amount) {
		int di = destOf(p);
		if (di <= 0 || src <= SRC_OFF || src >= SRC_COUNT)
			return -1;
		int at = -1;
		for (int i = 0; i < kLinks && at < 0; i++)
			if (iv(linkP(i, LK_SRC)) == src && iv(linkP(i, LK_DST)) == di)
				at = i;
		for (int i = 0; i < kLinks && at < 0; i++)
			if (iv(linkP(i, LK_SRC)) == SRC_OFF || iv(linkP(i, LK_DST)) == 0)
				at = i;
		if (at < 0)
			return -1;
		if (iv(linkP(at, LK_SRC)) != src || iv(linkP(at, LK_DST)) != di) {
			v[linkP(at, LK_SRC)] = static_cast<float>(src);
			v[linkP(at, LK_DST)] = static_cast<float>(di);
			v[linkP(at, LK_AMT)] = 0.f;
			v[linkP(at, LK_CURVE)] = 0.f;
		}
		v[linkP(at, LK_AMT)] = clampf(v[linkP(at, LK_AMT)] + amount, -1.f, 1.f);
		if (std::fabs(v[linkP(at, LK_AMT)]) < 0.005f)
			clearLink(at);
		v[P_LINK] = static_cast<float>(at);
		return at;
	}
	void clearLink(int i) {
		v[linkP(i, LK_SRC)] = 0.f;
		v[linkP(i, LK_DST)] = 0.f;
		v[linkP(i, LK_AMT)] = 0.f;
		v[linkP(i, LK_CURVE)] = 0.f;
	}
	int linksUsed() const {
		int c = 0;
		for (int i = 0; i < kLinks; i++)
			c += iv(linkP(i, LK_SRC)) != SRC_OFF && iv(linkP(i, LK_DST)) > 0;
		return c;
	}

	// --- sounds ----------------------------------------------------------------------------------
	void defaults() {
		for (int p = 0; p < P_COUNT; p++)
			if (!keptParam(p))
				v[p] = params()[p].def;
	}
	void load(const Factory& f) {
		defaults();
		for (const Setting& s : f.s)
			if (s.p >= 0 && s.p < P_COUNT && !keptParam(s.p))
				set(s.p, s.v);
		v[P_SHAPES] = 0.f;  // (lot2012 onde) the factory's sounds as before (their ANALOG frames of then)
	}
	void set(int p, float x) {
		if (p < 0 || p >= P_COUNT)
			return;
		const ParamDef& d = params()[p];
		x = clampf(x, d.lo, d.hi);
		v[p] = d.stepped ? std::round(x) : x;
	}
	void gen(uint32_t seed, int role, int style);
	float soundLevel(int role) const;
	void mutate(uint32_t seed, float amount);
};

// --- the factory sounds --------------------------------------------------------------------
constexpr int kFactoryCount = 8;
inline const Factory* factory() {
	static Factory f[kFactoryCount];
	static qt::Built built{false};
	if (built)
		return f;
	auto D = [](int p) { return static_cast<float>(destOf(p)); };
	f[0] = {"Super Saw", {{P_LEVEL, 0.74f}, {oscP(0, OP_UNISON), 9}, {oscP(0, OP_DETUNE), 0.45f}, {oscP(0, OP_BLEND), 0.8f}, {oscP(0, OP_SPREAD), 1.f},
	                      {oscP(0, OP_POS), 0.5f}, {filtP(0, FP_CUTOFF), 0.82f}, {envP(0, 0), 0.1f}, {envP(0, 3), 0.45f}, {P_WIDTH, 0.6f}}};
	f[1] = {"Glass Pad", {{P_LEVEL, 0.42f}, {oscP(0, OP_TABLE), 9}, {oscP(0, OP_POS), 0.3f}, {oscP(0, OP_UNISON), 6}, {oscP(0, OP_DETUNE), 0.25f},
	                      {oscP(1, OP_LEVEL), 0.5f}, {oscP(1, OP_TABLE), 13}, {oscP(1, OP_POS), 0.4f}, {oscP(1, OP_OCT), 1},
	                      {envP(0, 0), 0.5f}, {envP(0, 3), 0.6f}, {filtP(0, FP_TYPE), F_LP12}, {filtP(0, FP_CUTOFF), 0.7f},
	                      {linkP(2, LK_SRC), SRC_LFO1}, {linkP(2, LK_DST), D(oscP(0, OP_POS))}, {linkP(2, LK_AMT), 0.3f},
	                      {lfoP(0, LF_RATE), 0.2f}, {P_WIDTH, 0.7f}}};
	f[2] = {"Acid Lead", {{P_LEVEL, 0.86f}, {oscP(0, OP_POS), 0.5f}, {oscP(0, OP_WARP), W_SYNC}, {oscP(0, OP_WARPAMT), 0.2f}, {filtP(0, FP_TYPE), F_DIODE},
	                      {filtP(0, FP_CUTOFF), 0.4f}, {filtP(0, FP_RESO), 0.7f}, {filtP(0, FP_ENVAMT), 0.55f}, {envP(1, 1), 0.3f},
	                      {envP(1, 2), 0.f}, {envP(0, 0), 0.f}, {P_GLIDE, 0.25f}, {P_LEGATO, 1}, {linkP(2, LK_SRC), SRC_LFO1},
	                      {linkP(2, LK_DST), D(oscP(0, OP_WARPAMT))}, {linkP(2, LK_AMT), 0.25f}, {lfoP(0, LF_MODE), LM_FREEBPM}, {lfoP(0, LF_RATE), 0.77f}}};
	f[3] = {"Vowel Pluck", {{P_LEVEL, 0.95f}, {oscP(0, OP_TABLE), 2}, {oscP(0, OP_POS), 0.2f}, {oscP(0, OP_SPECT), S_FORMANT}, {oscP(0, OP_SPECTAMT), 0.2f},
	                        {envP(0, 0), 0.f}, {envP(0, 1), 0.38f}, {envP(0, 2), 0.f}, {envP(0, 3), 0.35f}, {filtP(0, FP_ENVAMT), 0.4f},
	                        {envP(1, 1), 0.32f}, {envP(1, 2), 0.f}, {linkP(2, LK_SRC), SRC_ENV2}, {linkP(2, LK_DST), D(oscP(0, OP_POS))},
	                        {linkP(2, LK_AMT), 0.5f}}};
	f[4] = {"Dark Stab", {{P_LEVEL, 0.92f}, {oscP(0, OP_UNISON), 5}, {oscP(0, OP_DETUNE), 0.3f}, {oscP(0, OP_POS), 0.55f}, {oscP(1, OP_LEVEL), 0.6f},
	                      {oscP(1, OP_TABLE), 6}, {oscP(1, OP_POS), 0.4f}, {oscP(1, OP_OCT), -1}, {filtP(0, FP_CUTOFF), 0.45f},
	                      {filtP(0, FP_RESO), 0.35f}, {filtP(0, FP_DRIVE), 0.4f}, {filtP(0, FP_ENVAMT), 0.45f}, {envP(0, 0), 0.f},
	                      {envP(0, 1), 0.33f}, {envP(0, 2), 0.f}, {envP(0, 3), 0.25f}, {envP(1, 1), 0.28f}, {envP(1, 2), 0.f}}};
	f[5] = {"Vocal Drift", {{P_LEVEL, 0.95f}, {oscP(0, OP_TABLE), 3}, {oscP(0, OP_UNISON), 4}, {oscP(0, OP_DETUNE), 0.2f}, {oscP(1, OP_LEVEL), 0.5f},
	                        {oscP(1, OP_TABLE), 2}, {oscP(1, OP_SPECT), S_VOCODE}, {oscP(1, OP_SPECTAMT), 0.4f}, {envP(0, 0), 0.5f},
	                        {envP(0, 3), 0.6f}, {linkP(2, LK_SRC), SRC_LFO2}, {linkP(2, LK_DST), D(oscP(1, OP_POS))}, {linkP(2, LK_AMT), 0.6f},
	                        {lfoP(1, LF_SHAPE), SH_DRAWN}, {lfoP(1, LF_RATE), 0.15f}, {lfoP(1, LF_MODE), LM_FREE}, {P_LFOSEED, 17},
	                        {linkP(3, LK_SRC), SRC_RANDOM}, {linkP(3, LK_DST), D(oscP(0, OP_POS))}, {linkP(3, LK_AMT), 0.2f}, {P_RNDRATE, 0.2f}}};
	f[6] = {"Bell Field", {{P_LEVEL, 0.27f}, {oscP(0, OP_TABLE), 7}, {oscP(0, OP_POS), 0.35f}, {oscP(0, OP_SPECT), S_STRETCH}, {oscP(0, OP_SPECTAMT), 0.3f},
	                       {envP(0, 0), 0.f}, {envP(0, 1), 0.55f}, {envP(0, 2), 0.f}, {envP(0, 3), 0.55f}, {filtP(0, FP_TYPE), F_OFF},
	                       {linkP(2, LK_SRC), SRC_ENV1}, {linkP(2, LK_DST), D(oscP(0, OP_POS))}, {linkP(2, LK_AMT), 0.35f}, {P_WIDTH, 0.7f}}};
	f[7] = {"Growl Bass", {{P_LEVEL, 0.76f}, {oscP(0, OP_TABLE), 4}, {oscP(0, OP_POS), 0.3f}, {oscP(0, OP_OCT), -1}, {oscP(0, OP_PHASE), 0.f}, {P_SUBLVL, 0.5f},
	                       {filtP(0, FP_CUTOFF), 0.6f}, {filtP(0, FP_DRIVE), 0.3f}, {envP(0, 0), 0.f}, {envP(0, 3), 0.2f}, {P_LEGATO, 1},
	                       {linkP(2, LK_SRC), SRC_LFO1}, {linkP(2, LK_DST), D(oscP(0, OP_POS))}, {linkP(2, LK_AMT), 0.4f},
	                       {lfoP(0, LF_MODE), LM_TRIGBPM}, {lfoP(0, LF_RATE), 0.7f}, {lfoP(0, LF_SHAPE), SH_TRI}, {P_WIDTH, 0.3f}}};
	built = true;
	return f;
}

// --- GEN and MUTATE ------------------------------------------------------------------------
inline void Engine::gen(uint32_t seed, int role, int style) {
	Rng r;
	r.seed(seed ^ (static_cast<uint32_t>(style) << 24) ^ 0xA11CEu);
	defaults();
	v[P_SHAPES] = 0.f;  // (lot2012 onde) GEN's sounds as before at the same seed (ANALOG's frames of then)
	for (int i = 0; i < kLinks; i++)
		clearLink(i);
	const bool dark = style == ST_DARK || style == ST_TECHNO;
	const bool chill = style == ST_CHILL || style == ST_AMBIENT;
	int nl = 0;
	auto link = [&](int src, int p, float amt, float curve = 0.f) {
		if (nl >= kLinks || destOf(p) <= 0)
			return;
		v[linkP(nl, LK_SRC)] = static_cast<float>(src);
		v[linkP(nl, LK_DST)] = static_cast<float>(destOf(p));
		v[linkP(nl, LK_AMT)] = clampf(amt, -1.f, 1.f);
		v[linkP(nl, LK_CURVE)] = curve;
		nl++;
	};
	auto table = [&](std::initializer_list<int> l) {
		int k = r.pick(static_cast<int>(l.size()));
		return static_cast<float>(*(l.begin() + k));
	};
	auto env = [&](int e, float a0, float a1, float d0, float d1, float s0, float s1, float r0, float r1) {
		v[envP(e, 0)] = r.in(a0, a1);
		v[envP(e, 1)] = r.in(d0, d1);
		v[envP(e, 2)] = r.in(s0, s1);
		v[envP(e, 3)] = r.in(r0, r1);
	};
	// Always: velocity on filter 1 (the brief's "vel > filter"), a little.
	link(SRC_VEL, filtP(0, FP_CUTOFF), r.in(0.1f, 0.3f));
	link(SRC_PRESS, filtP(0, FP_CUTOFF), r.in(0.1f, 0.25f));
	v[P_LFOSEED] = static_cast<float>(r.pick(256));
	v[P_DRIFT] = r.in(0.f, 0.3f);
	int oscs = 1;
	switch (role) {
		case R_PAD:
		case R_STRINGS: {
			oscs = 2 + (r.uni() < 0.5f);
			v[oscP(0, OP_TABLE)] = role == R_STRINGS ? table({8, 0, 1, 13}) : table({0, 3, 9, 13, 2, 8, 14});
			v[oscP(0, OP_UNISON)] = static_cast<float>(chill ? 6 + r.pick(11) : 4 + r.pick(6));
			v[oscP(0, OP_DETUNE)] = r.in(0.15f, 0.45f);
			v[oscP(0, OP_SPREAD)] = r.in(0.7f, 1.f);
			v[oscP(1, OP_TABLE)] = table({2, 3, 5, 9, 13, 7, 15});
			v[oscP(1, OP_UNISON)] = static_cast<float>(2 + r.pick(5));
			v[oscP(1, OP_OCT)] = static_cast<float>(r.uni() < 0.4f ? 1 : 0);
			env(0, 0.35f, 0.6f, 0.45f, 0.6f, 0.7f, 1.f, 0.45f, 0.65f);
			env(2, 0.45f, 0.7f, 0.5f, 0.7f, 0.3f, 0.8f, 0.5f, 0.7f);
			v[filtP(0, FP_TYPE)] = static_cast<float>(r.uni() < 0.5f ? F_LP12 : F_LADDER);
			v[filtP(0, FP_CUTOFF)] = r.in(0.55f, 0.8f);
			v[filtP(0, FP_ENVAMT)] = r.in(0.f, 0.2f);
			v[lfoP(0, LF_RATE)] = r.in(0.05f, 0.35f);
			v[lfoP(1, LF_SHAPE)] = static_cast<float>(r.uni() < 0.5f ? SH_DRAWN : SH_SMOOTH);
			v[lfoP(1, LF_RATE)] = r.in(0.05f, 0.3f);
			v[lfoP(1, LF_MODE)] = LM_FREE;
			link(SRC_LFO1, oscP(0, OP_POS), r.in(0.15f, 0.4f));
			link(SRC_LFO2, oscP(1, OP_POS), r.in(0.2f, 0.5f));
			link(SRC_ENV3, oscP(0, OP_SPECTAMT), r.in(0.2f, 0.5f));
			if (r.uni() < 0.6f) {
				v[oscP(0, OP_SPECT)] = table({S_FORMANT, S_SHEPARD, S_DISPERSE, S_SPECLP, S_VOCODE});
				v[oscP(0, OP_SPECTAMT)] = r.in(0.f, 0.3f);
			}
			v[P_WIDTH] = r.in(0.55f, 0.75f);
			if (chill)
				link(SRC_RANDOM, oscP(1, OP_PAN), r.in(0.1f, 0.3f));
			v[P_RNDRATE] = r.in(0.1f, 0.35f);
			v[P_RNDSMOOTH] = r.in(0.6f, 1.f);
			break;
		}
		case R_LEAD:
		case R_BRASS: {
			oscs = 1 + (r.uni() < 0.6f);
			v[oscP(0, OP_TABLE)] = table({0, 0, 1, 4, 10, 6, 11});
			v[oscP(0, OP_POS)] = r.in(0.3f, 0.75f);
			v[oscP(0, OP_UNISON)] = static_cast<float>(role == R_BRASS ? 3 + r.pick(5) : 1 + r.pick(4));
			v[oscP(0, OP_DETUNE)] = r.in(0.08f, 0.3f);
			v[oscP(0, OP_WARP)] = table({W_NONE, W_SYNC, W_BEND, W_FM, W_SQUEEZE});
			v[oscP(0, OP_WARPAMT)] = r.in(0.f, 0.4f);
			v[oscP(1, OP_TABLE)] = table({0, 1, 6, 10});
			v[oscP(1, OP_SEMI)] = static_cast<float>(r.uni() < 0.3f ? 7 : 0);
			v[oscP(1, OP_FINE)] = r.in(-0.12f, 0.12f);
			env(0, 0.f, role == R_BRASS ? 0.3f : 0.12f, 0.35f, 0.55f, 0.6f, 1.f, 0.25f, 0.4f);
			env(1, 0.f, 0.15f, 0.3f, 0.5f, 0.f, 0.4f, 0.25f, 0.4f);
			v[filtP(0, FP_TYPE)] = static_cast<float>(style == ST_PSY ? (r.uni() < 0.5f ? F_DIODE : F_LADDER) : F_LADDER);
			v[filtP(0, FP_CUTOFF)] = r.in(0.35f, 0.6f);
			v[filtP(0, FP_RESO)] = r.in(0.3f, style == ST_PSY ? 0.8f : 0.55f);
			v[filtP(0, FP_ENVAMT)] = r.in(0.3f, 0.6f);
			v[lfoP(0, LF_MODE)] = static_cast<float>(r.uni() < 0.6f ? LM_FREEBPM : LM_FREE);
			v[lfoP(0, LF_RATE)] = r.in(0.55f, 0.85f);
			link(SRC_LFO1, filtP(0, FP_CUTOFF), r.in(0.05f, 0.25f));
			if (v[oscP(0, OP_WARP)] > 0.5f)
				link(SRC_ENV2, oscP(0, OP_WARPAMT), r.in(0.2f, 0.5f));
			v[P_GLIDE] = style == ST_PSY ? r.in(0.1f, 0.35f) : r.in(0.f, 0.2f);
			v[P_LEGATO] = static_cast<float>(role == R_LEAD && r.uni() < 0.6f);
			// A vibrato that fades in, deeper under the pressure (a link on a link's amount).
			v[lfoP(1, LF_RATE)] = r.in(0.55f, 0.65f);
			v[lfoP(1, LF_FADE)] = r.in(0.4f, 0.6f);
			int vib = nl;
			link(SRC_LFO2, kPitch, r.in(0.002f, 0.006f));
			link(SRC_PRESS, linkP(vib, LK_AMT), r.in(0.01f, 0.03f));
			break;
		}
		case R_BASS: {
			oscs = 1;
			v[oscP(0, OP_TABLE)] = table({0, 4, 11, 6, 12});
			v[oscP(0, OP_POS)] = r.in(0.2f, 0.6f);
			v[oscP(0, OP_OCT)] = -1.f;
			v[oscP(0, OP_PHASE)] = 0.f;
			v[oscP(0, OP_UNISON)] = 1.f;
			v[P_SUBLVL] = r.in(0.3f, 0.7f);
			env(0, 0.f, 0.05f, 0.3f, 0.5f, 0.5f, 0.9f, 0.15f, 0.3f);
			env(1, 0.f, 0.05f, 0.25f, 0.42f, 0.f, 0.3f, 0.15f, 0.3f);
			v[filtP(0, FP_TYPE)] = static_cast<float>(r.uni() < 0.5f ? F_LADDER : F_DIODE);
			v[filtP(0, FP_CUTOFF)] = r.in(0.45f, 0.62f);
			v[filtP(0, FP_RESO)] = r.in(0.1f, 0.5f);
			v[filtP(0, FP_ENVAMT)] = r.in(0.2f, 0.5f);
			v[filtP(0, FP_DRIVE)] = r.in(0.f, 0.4f);
			v[lfoP(0, LF_MODE)] = LM_TRIGBPM;
			v[lfoP(0, LF_RATE)] = r.in(0.6f, 0.8f);
			if (r.uni() < 0.5f)
				link(SRC_LFO1, oscP(0, OP_POS), r.in(0.15f, 0.4f));
			v[P_WIDTH] = r.in(0.2f, 0.4f);
			v[P_LEGATO] = static_cast<float>(r.uni() < 0.5f);
			v[P_GLIDE] = r.in(0.f, 0.15f);
			break;
		}
		case R_KEYS:
		case R_PLUCK:
		case R_BELL: {
			oscs = 1 + (r.uni() < 0.5f);
			v[oscP(0, OP_TABLE)] = role == R_BELL ? table({9, 7, 5, 6}) : table({0, 2, 6, 8, 13, 14});
			v[oscP(0, OP_POS)] = r.in(0.1f, 0.6f);
			v[oscP(0, OP_UNISON)] = static_cast<float>(1 + r.pick(3));
			v[oscP(0, OP_DETUNE)] = r.in(0.05f, 0.2f);
			v[oscP(1, OP_TABLE)] = table({9, 7, 13, 1});
			v[oscP(1, OP_OCT)] = static_cast<float>(r.uni() < 0.5f ? 1 : 0);
			env(0, 0.f, 0.03f, role == R_BELL ? 0.45f : 0.3f, role == R_BELL ? 0.6f : 0.45f, 0.f, role == R_KEYS ? 0.4f : 0.05f, 0.3f, role == R_BELL ? 0.55f : 0.42f);
			env(1, 0.f, 0.02f, 0.25f, 0.4f, 0.f, 0.15f, 0.25f, 0.4f);
			v[filtP(0, FP_TYPE)] = static_cast<float>(role == R_BELL ? F_OFF : (r.uni() < 0.5f ? F_LP12 : F_LADDER));
			v[filtP(0, FP_CUTOFF)] = r.in(0.4f, 0.65f);
			v[filtP(0, FP_ENVAMT)] = r.in(0.3f, 0.6f);
			link(SRC_ENV2, oscP(0, OP_POS), r.in(0.2f, 0.6f));
			if (role == R_BELL) {
				v[oscP(0, OP_SPECT)] = table({S_STRETCH, S_SHEPARD, S_NONE});
				v[oscP(0, OP_SPECTAMT)] = r.in(0.1f, 0.4f);
			}
			else if (r.uni() < 0.4f) {
				v[oscP(0, OP_SPECT)] = S_FORMANT;
				link(SRC_ENV2, oscP(0, OP_SPECTAMT), r.in(0.2f, 0.5f));
			}
			break;
		}
		case R_TEXTURE:
		case R_FX:
		default: {
			oscs = 2 + (r.uni() < 0.5f);
			v[oscP(0, OP_TABLE)] = static_cast<float>(r.pick(kTables));
			v[oscP(1, OP_TABLE)] = static_cast<float>(r.pick(kTables));
			v[oscP(2, OP_TABLE)] = static_cast<float>(r.pick(kTables));
			v[oscP(0, OP_UNISON)] = static_cast<float>(1 + r.pick(8));
			v[oscP(0, OP_WARP)] = static_cast<float>(r.pick(W_COUNT));
			v[oscP(0, OP_WARPAMT)] = r.in(0.1f, 0.6f);
			v[oscP(1, OP_SPECT)] = static_cast<float>(r.pick(S_COUNT));
			v[oscP(1, OP_SPECTAMT)] = r.in(0.1f, 0.6f);
			v[oscP(1, OP_SEMI)] = static_cast<float>(r.pick(25) - 12);
			env(0, 0.15f, 0.55f, 0.4f, 0.65f, 0.5f, 1.f, 0.4f, 0.65f);
			{
				static const int kF1[] = {F_LADDER, F_LP12, F_BP12, F_COMBP, F_COMBN, F_FORMANT, F_DIODE};  // filter 1: no high-pass (the body kept)
				v[filtP(0, FP_TYPE)] = static_cast<float>(kF1[r.pick(7)]);
			}
			v[filtP(0, FP_CUTOFF)] = r.in(0.4f, 0.8f);
			v[filtP(0, FP_RESO)] = r.in(0.1f, 0.6f);
			v[filtP(1, FP_TYPE)] = static_cast<float>(r.pick(F_COUNT));
			v[filtP(1, FP_CUTOFF)] = r.in(0.4f, 0.8f);
			v[P_ROUTE] = static_cast<float>(r.pick(RT_COUNT));
			for (int l = 0; l < kLfos; l++) {
				v[lfoP(l, LF_SHAPE)] = static_cast<float>(r.pick(SH_COUNT));
				v[lfoP(l, LF_RATE)] = r.in(0.05f, 0.6f);
				v[lfoP(l, LF_MODE)] = static_cast<float>(r.pick(LM_COUNT));
			}
			link(SRC_LFO1, oscP(0, OP_POS), r.in(-0.5f, 0.5f));
			link(SRC_LFO2, oscP(1, OP_SPECTAMT), r.in(-0.4f, 0.4f));
			link(SRC_LFO3, oscP(0, OP_WARPAMT), r.in(-0.4f, 0.4f));
			link(SRC_RANDOM, filtP(0, FP_CUTOFF), r.in(-0.2f, 0.2f));
			link(SRC_LFO4, lfoP(0, LF_RATE), r.in(-0.3f, 0.3f));
			v[P_RNDRATE] = r.uni();
			v[P_RNDSMOOTH] = r.uni();
			v[P_WIDTH] = r.in(0.5f, 0.8f);
			break;
		}
	}
	// The oscillators the role uses, the rest silent.
	for (int k = 0; k < kOsc; k++)
		v[oscP(k, OP_LEVEL)] = k < oscs ? (k == 0 ? r.in(0.7f, 0.9f) : r.in(0.35f, 0.7f)) : 0.f;
	// The style's colour.
	if (dark) {
		v[filtP(0, FP_CUTOFF)] = clampf(v[filtP(0, FP_CUTOFF)] - r.in(0.05f, 0.15f), 0.25f, 1.f);
		v[filtP(0, FP_DRIVE)] = clampf(v[filtP(0, FP_DRIVE)] + r.in(0.1f, 0.4f), 0.f, 1.f);
		if (style == ST_TECHNO && (role == R_KEYS || role == R_PLUCK || role == R_BRASS)) {  // dark stabs
			v[oscP(0, OP_UNISON)] = static_cast<float>(3 + r.pick(5));
			env(0, 0.f, 0.02f, 0.25f, 0.38f, 0.f, 0.1f, 0.2f, 0.32f);
		}
	}
	if (style == ST_PSY && (role == R_PLUCK || role == R_KEYS)) {  // psy plucks: short, resonant
		v[filtP(0, FP_TYPE)] = F_LADDER;
		v[filtP(0, FP_RESO)] = r.in(0.35f, 0.65f);
		env(0, 0.f, 0.02f, 0.25f, 0.38f, 0.f, 0.05f, 0.2f, 0.32f);
	}
	if (chill) {
		v[envP(0, 3)] = clampf(v[envP(0, 3)] + 0.06f, 0.f, 0.75f);
		v[oscP(0, OP_SPREAD)] = clampf(v[oscP(0, OP_SPREAD)] + 0.2f, 0.f, 1.f);
	}
	// FREE: any table, any warp on top of the role's sound.
	if (style == ST_FREE) {
		for (int k = 0; k < kOsc; k++)
			if (r.uni() < 0.5f) {
				v[oscP(k, OP_TABLE)] = static_cast<float>(r.pick(kTables));
				v[oscP(k, OP_WARP)] = static_cast<float>(r.pick(W_COUNT));
				v[oscP(k, OP_WARPAMT)] = r.in(0.f, 0.6f);
			}
		link(SRC_RNDNOTE, oscP(0, OP_POS), r.in(-0.3f, 0.3f));
		link(SRC_LFO3, filtP(0, FP_RESO), r.in(-0.2f, 0.2f));
	}
	// (the owner's wavefolder) The west coast gesture: oscillator 1 folded, its
	// folds moved by an envelope or the velocity; now and then the mix folded
	// too. In the styles where it sounds: dark psy, techno, FREE (psytrance: its
	// basses and leads now and then).
	const bool foldy = style == ST_DARK || style == ST_TECHNO || style == ST_FREE || (style == ST_PSY && (role == R_BASS || role == R_LEAD));
	if (foldy && r.uni() < (style == ST_PSY ? 0.35f : 0.6f)) {
		v[foldP(0, 0)] = r.in(0.08f, 0.4f);
		v[foldP(0, 1)] = r.in(-0.4f, 0.4f);
		link(r.uni() < 0.5f ? SRC_ENV2 : SRC_VEL, foldP(0, 0), r.in(0.15f, 0.4f));
		if (r.uni() < 0.3f)
			link(SRC_LFO1, foldP(0, 1), r.in(-0.3f, 0.3f));
		if (r.uni() < 0.35f) {
			v[P_FOLD] = r.in(0.05f, 0.3f);
			v[P_FOLDSYM] = r.in(-0.3f, 0.3f);
		}
		Rng q = r;  // (29/12) another curve one time in two (its own dice: the draws of before stay)
		if (q.uni() < 0.5f)
			v[P_FTYPE] = static_cast<float>(q.pick(FK_COUNT));
		if (v[P_FOLD] > 0.f && q.uni() < 0.5f)
			v[P_FTYPE + 3] = static_cast<float>(q.pick(FK_COUNT));
	}
	v[P_LEVEL] = soundLevel(role);
	v[P_LINK] = 0.f;
}

/// The level of the sound for `role` (its note: C2 a bass, C4 a lead, E3 the
/// rest), estimated without playing it (GEN runs where the Push's events are
/// taken: no time to render): the power of each oscillator's frame (the
/// table's own RMS; the unison is of equal power), the sub, the noise, then
/// what filter 1 takes of a spectrum in 1/h at its cutoff for that note (its
/// key tracking, half its envelope). The machine's LevelMatch finishes the
/// work as the sound plays.
inline float Engine::soundLevel(int role) const {
	const int key = role == R_BASS ? 36 : (role == R_LEAD || role == R_BRASS ? 60 : 52);
	const float f0 = 261.6256f * exp2f_(static_cast<float>(key - 60) / 12.f + static_cast<float>(iv(oscP(0, OP_OCT))));
	float pw = 0.f;
	for (int k = 0; k < kOsc; k++) {
		float lv = v[oscP(k, OP_LEVEL)];
		if (lv <= 0.001f)
			continue;
		int t = iv(oscP(k, OP_TABLE));
		float r = 0.5f;
		if (t < kTables || bankTableOf(t) >= 0) {  // (lot1512 atelier) the sixteen more too
			int f = static_cast<int>(clamp01(v[oscP(k, OP_POS)]) * (kFrames - 1) + 0.5f);
			r = bank->rms[bankTableOf(t)][f];
		}
		const float fw = Fold::blendOf(clamp01(v[foldP(k, 0)]));
		r += (0.62f - r) * fw;  // a folded wave: near a sine's power whatever it was
		pw += lv * lv * r * r;
	}
	pw += 0.32f * v[P_SUBLVL] * v[P_SUBLVL];
	pw += 0.03f * v[P_NOISE] * v[P_NOISE];
	// A folded sound has a flatter spectrum (more of it passes a low-pass).
	const float folds = std::max(Fold::blendOf(clamp01(v[foldP(0, 0)])) * clamp01(v[foldP(0, 0)]) * 2.f, Fold::blendOf(clamp01(v[P_FOLD])));
	const float tilt = 0.8f * clamp01(folds);
	auto lossOf = [&](int fi) {
		const int type = iv(filtP(fi, FP_TYPE));
		if (type == F_OFF)
			return 1.f;
		float oct = 10.f * v[filtP(fi, FP_CUTOFF)] + v[filtP(fi, FP_KEYTRK)] * static_cast<float>(key - 60) / 12.f +
		            6.f * v[filtP(fi, FP_ENVAMT)] * (0.5f + 0.5f * v[envP(1, 2)]);  // as block(): 6 octaves at 100 %
		float ratio = 20.f * exp2f_(oct) / f0;  // the cutoff in harmonics of the note
		float all = 0.f, kept = 0.f;
		for (int h = 1; h <= 48; h++) {
			float e = (tilt > 0.f ? std::pow(static_cast<float>(h), tilt) : 1.f) / static_cast<float>(h * h), x = static_cast<float>(h) / (ratio > 0.05f ? ratio : 0.05f);
			float g;
			switch (type) {
				case F_LADDER: case F_DIODE: case F_LP24: g = 1.f / (1.f + x * x * x * x * x * x * x * x); break;
				case F_LP12: g = 1.f / (1.f + x * x * x * x); break;
				case F_HP12: g = x * x * x * x / (1.f + x * x * x * x); break;
				case F_BP12: g = 0.3f / (1.f + (x - 1.f / x) * (x - 1.f / x) * 4.f); break;
				case F_COMBP: case F_COMBN: g = 0.5f * (1.f + 2.f * v[filtP(fi, FP_RESO)]); break;  // its peaks ring
				default: g = 0.6f; break;  // the formants: about as much
			}
			all += e;
			kept += e * g;
		}
		return std::sqrt(kept / all) * (1.f + 0.6f * v[filtP(fi, FP_DRIVE)]);
	};
	const float l1 = lossOf(0), l2 = lossOf(1), m = v[P_FMIX];
	float loss;
	switch (iv(P_ROUTE)) {
		case RT_PARALLEL: loss = std::sqrt(2.f * (1.f - m) * (1.f - m) * l1 * l1 + 2.f * m * m * l2 * l2); break;
		case RT_SPLIT: loss = 0.5f * (l1 + l2); break;
		default: loss = l1 * l2; break;
	}
	float est = std::sqrt(pw) * loss;
	return clampf(0.28f / (est > 0.02f ? est : 0.02f), 0.1f, 1.f);
}

inline void Engine::mutate(uint32_t seed, float amount) {
	Rng r;
	r.seed(seed ^ 0x5EEDu);
	amount = clamp01(amount);
	float was[P_COUNT];  // (inserts6) for holdVibrato
	std::memcpy(was, v, sizeof(was));
	const ParamDef* d = params();
	for (int p = 0; p < kParamsOld; p++) {  // (lot1512 atelier) the params of before, the dice of before
		if (keptParam(p) || p == P_LEVEL || p == P_LAW)  // (corr2 onde) the law is the sound's, not MUTATE's
			continue;
		if (d[p].stepped) {
			// A switch now and then (a table, a warp, a filter's type, a link's source).
			bool kind = p % OP_COUNT == OP_TABLE || p % OP_COUNT == OP_WARP || p % OP_COUNT == OP_SPECT;
			if (p >= P_SUBLVL)
				kind = p == filtP(0, FP_TYPE) || p == filtP(1, FP_TYPE) || (p >= P_LFO && p < P_M1 && (p - P_LFO) % LF_COUNT == LF_SHAPE);
			if (p >= P_LINKS)
				kind = (p - P_LINKS) % LK_COUNT == LK_SRC && iv(p) != SRC_OFF;
			if (kind && r.uni() < 0.12f * amount) {
				float x = v[p] + (r.uni() < 0.5f ? -1.f : 1.f);
				if (p >= P_LINKS)
					x = x < 1.f ? 1.f : x;  // a link stays on
				if (p == filtP(0, FP_TYPE))
					x = x < 1.f ? 1.f : x;  // filter 1 stays on
				const float top = topOld(p);  // (lot1512 atelier) a switch of before stays among those of before
				if (top >= 0.f && v[p] <= top && x > top)
					x = top;
				if (p % OP_COUNT == OP_TABLE && p < P_SUBLVL && v[p] < kTableDrawnAt && x >= kTableDrawnAt)
					x = static_cast<float>(kTableDrawnAt - 1);  // (lot2012 atelier3) GEN 2 stays GEN 2, as before DRAWN
				set(p, x);
			}
			continue;
		}
		// Off oscillators stay off; a link's amount moves only if the link is on.
		if (p < P_SUBLVL && p % OP_COUNT == OP_LEVEL && v[p] < 0.001f)
			continue;
		if ((p == P_FOLD || (p >= P_OFOLD && p < P_FOLD && (p - P_OFOLD) % 2 == 0)) && v[p] < 0.001f)
			continue;  // a fold off stays off (MUTATE moves a sound, it does not make another)
		if (p >= P_LINKS && (p - P_LINKS) % LK_COUNT == LK_AMT && iv(p - LK_AMT + LK_SRC) == SRC_OFF)
			continue;
		set(p, v[p] + r.bi() * amount * 0.25f * (d[p].hi - d[p].lo));
	}
	holdVibrato(was, v);  // (inserts6) the vibrato stays one
	// One link more now and then.
	if (r.uni() < 0.5f * amount && linksUsed() < kLinks) {
		static const int kSrc[] = {SRC_LFO1, SRC_LFO2, SRC_ENV3, SRC_RANDOM, SRC_RNDNOTE, SRC_LFO3};
		static const int kDst[] = {oscP(0, OP_POS), oscP(0, OP_WARPAMT), filtP(0, FP_CUTOFF), oscP(1, OP_POS), oscP(0, OP_SPECTAMT)};
		linkTurn(kSrc[r.pick(6)], kDst[r.pick(5)], r.in(-0.3f, 0.3f));
	}
	// (lot1512 atelier) The new options, with their own dice, only where they
	// are used (away from their defaults): a sound of before mutates as before.
	Rng r2;
	r2.seed(seed ^ 0xA7E1Eu);
	for (int p = kParamsOld; p < P_COUNT; p++) {
		if (d[p].stepped || std::fabs(v[p] - d[p].def) < 1e-6f || (p >= P_GENT && p < P_GENT_END) || p == P_FXMIX)
			continue;
		set(p, v[p] + r2.bi() * amount * 0.25f * (d[p].hi - d[p].lo));
	}
	v[P_LINK] = 0.f;
}

}  // namespace onde
