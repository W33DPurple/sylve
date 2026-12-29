#pragma once
// ECORCE's chain: the engines of the STUDIOFX replica, in a fixed order, with
// what a mastering desk adds around them. Pure C++17, no Rack header, nothing
// allocated. The engines (../studiofx/, shared with CLAIRIERE) are copies of the replica's, unchanged.
//
//   input     gain, balance, width (mid / side), bass in mono below a
//             frequency (the side high-passed, 12 dB / octave);
//   1 CUT     Altec 9067B: the low cut and the high cut (18 dB / octave);
//   2 EQ      API 550B: four bands, stepped, proportional Q, shelves;
//   3 GLUE    LA-2A: peak reduction, make-up, emphasis, a parallel mix;
//   4 LIMIT   drive, then the Neve 2254 limiter (its compressor section off:
//             the glue is the LA-2A's), its level and recovery;
//   output    gain, then the safety ceiling (a soft ceiling that never goes
//             past its level: sfx::softCeiling of Common.hpp);
//   meter     loudness and true peak of what goes out (Loudness.hpp), the
//             gain reduction of the glue and of the limiter;
//   A/B       A = the input as it came, as late as the chain (its latency),
//             at the loudness of the output (short term), so that louder
//             does not pass for better; B = the master;
//   monitor   mono, the basses alone (a 150 Hz low-pass): listening aids, on
//             what goes out (ECORCE is the end of the master).
//
// With every gain at 0 dB, the width at 100 %, the bass mono off, the mix at
// 100 % and the safety off, the master is exactly the four engines in series
// (tests: sample for sample). ENERGY (0 = neutral) adds glue, air (steps of
// the 550B's high band), drive and width, each by its own amount.
//
// (2026-11-05, the sound batch)
//   GLUE      SC HP: the LA-2A's side chain high-passed (60 to 150 Hz, 12 dB /
//             octave), so that the kick no longer pumps the glue. The side
//             chain is the one the LA-2A takes from its own tap, worked out
//             here as it does it, filtered, and given to it as an external
//             side chain: the shared engine (studiofx/Leveler.hpp, a copy of
//             the replica's) is not touched. Off (the default): as before,
//             sample for sample.
//   output    with Safety on, the ceiling is now a look-ahead limiter on the
//             true peak, with the 4x clipper in front of it (Ceiling.hpp):
//             what goes out stays under the ceiling between the samples too,
//             without the aliasing of the 1x soft ceiling. CEIL TYPE "soft
//             1x" gives the old ceiling back, sample for sample. The new
//             stage adds 1.5 ms + 59 samples (131 samples at 48 kHz) to the
//             latency, counted by latencySamples() (A/B). Turning Safety in
//             or out, or changing the type, crossfades over 15 ms.
// (2026-11-17, crash test) CUT in with its LoCut off: a DC blocker (20 Hz,
// 12 dB / octave) before the 9067B. CLUB and PSY LOUD cut at 70 Hz to remove
// the DC of the rack (up to 100 mV) and took the kick's weight with it (sub
// -8.4 -> -15.1 dB): they now leave LoCut off and the blocker does it.
// (lot 9)
//   EQ        for the whole sound, or its middle or its sides alone (P_EQ_MS):
//             the other half comes out as it went in, as late. STEREO: as before,
//             sample for sample;
//   MATCH     after the dynamic EQ, the tone brought towards a reference
//             (Tone.hpp). 0 %: a wire;
//   reference (Reference.hpp) heard in the place of the master, after it and its
//             meters, before the listening aids: MONO and LOWS judge it too.
#include "../../core/Doze.hpp"  // (r4 perf)
#include <cstring>
#include "Ceiling.hpp"
#include "Finish.hpp"  // (lot 10) the ceilings with a character
#include "Loudness.hpp"
#include "Params.hpp"
#include "Peq.hpp"   // (lot 10) the precise bands
#include "Tone.hpp"  // (lot 9) MATCH
#include "../insert/sons4/Multiband.hpp"  // (2026-11-18, SONS4) MULTI

#include <cmath>

namespace ecorce {

/// The listening aids (the pads), not saved.
struct Monitor {
	bool before = false;  // A: the input, at equal loudness
	bool mono = false;
	bool bass = false;
	bool delta = false;  // (v6, E5) what the chain takes away: the input aligned, at equal loudness, minus the master
	bool ref = false;    // (lot 9) the reference in the place of the master
	float refL = 0.f, refR = 0.f;  // its sample now, at the loudness of the master (volts)
	int listen = -1;      // (lot 10) a precise band alone, its number
};

/// The knob of the LA-2A GAIN for a gain in dB (the inverse of its law).
inline float glueKnobOfDb(float db) {
	if (std::fabs(db) < 1e-6f)
		return la2a::kUnityGainKnob;  // the replica's own unity
	float g = dbToGain(db);
	return std::log(1.f + 80.f * g / la2a::kMaxGain) / std::log(81.f);
}
constexpr float kMonoBassHz[6] = {0.f, 60.f, 90.f, 120.f, 150.f, 200.f};
constexpr float kBassSoloHz = 150.f;
constexpr float kScHpHz[5] = {0.f, 60.f, 90.f, 120.f, 150.f};

/// What the engines get from a set of controls and an ENERGY (0..1).
struct EngineParams {
	cf9067::Params cut;
	api550::Params eq;
	la2a::Params glue;
	n2254::Params lim;
	float inGain = 1.f, drive = 1.f, outGain = 1.f, width = 1.f, balance = 0.f, mix = 1.f, ceiling = 10.f;
	bool safe = false;
	int monoBass = 0;
	// (2026-11-05)
	int scHp = 0;          // a step of kScHpHz, 0 = off
	bool truePeak = true;  // the ceiling: the true-peak limiter (or the old soft one)
	int ceilRelease = kCeilReleaseAuto;
	float clip = 0.f;      // dB of drive into the clipper, 0 = out
	float clipGain = 1.f;  // (corr3) the same, a gain
	// (2026-11-18, SONS4) MULTI: in, and its settings as the insert MULTIBAND takes them.
	bool mbIn = false;
	float mb[sons4::kMbcKnobs] = {};
	// (lot2012 console2) GLUE MODE VCA (the bus compressor), the widths of the
	// lows and highs, the dynamic EQ, the drive circuit.
	bool vca = false;
	float busThr = -12.f, busRatio = 4.f, busAtk = 0.003f, busRel = -1.f;  // busRel < 0: auto
	float widLo = 1.f, widHi = 1.f;
	int widLoX = 1, widHiX = 1;
	int deqFreq = 2;
	float deqThr = -24.f, deqDepth = 0.f;
	int drvType = 0;
	// (lot 9)
	int eqMs = 0;                     // EqPart
	bool matchOn = false;
	float match[kMatchBands] = {};    // dB, the amount in
	// (lot 10)
	PeqBand peq[kPeqBands];
	bool peqOn = false;               // one of them at least
	int finish = -1;                  // FinishStyle, -1 = one of the two ceilings of before
	float link = 1.f;
};
static_assert(P_PQ1 + kPqFields * kPeqBands == P_COUNT && PQT_COUNT == 5, "the precise bands and their controls");
static_assert(P_RM_B9 - P_RM_B1 + 1 == kMatchBands, "a param a band of MATCH");
constexpr float kBusRatio[3] = {2.f, 4.f, 10.f};
constexpr float kBusAtk[6] = {0.0001f, 0.0003f, 0.001f, 0.003f, 0.01f, 0.03f};
constexpr float kBusRel[5] = {0.1f, 0.3f, 0.6f, 1.2f, -1.f};
constexpr float kWidLoXHz[4] = {120.f, 200.f, 300.f, 500.f};
constexpr float kWidHiXHz[5] = {2500.f, 4000.f, 6000.f, 8000.f, 10000.f};
constexpr float kDeqHz[5] = {2000.f, 3000.f, 4000.f, 5000.f, 6500.f};
enum DriveCircuit { DC_CLEAN, DC_TUBE, DC_TAPE, DC_CLIP, DC_IRON, DC_AIR };  // (lot 2512, machines) IRON, AIR: BandDrive
inline int clampStep(int v, int hi) { return v < 0 ? 0 : (v > hi ? hi : v); }

constexpr double kDeqQ = 1.4;  // of the dynamic EQ

/// (lot2012 console2) The VCA bus compressor (an SSL G-Bus's law): feed-forward,
/// the two sides linked, a soft knee of 4 dB, its gain reduction smoothed in dB
/// by the attack and the release; AUTO releases fast after a transient (0.1 s)
/// and slow under a reduction that lasts (1.2 s). Volts in (10 V = 0 dBFS).
struct BusComp {
	float gr = 0.f, slow = 0.f;  // dB of reduction now, and its slow mean (AUTO)
	void reset() { gr = slow = 0.f; }
	/// The gain reduction (dB, >= 0) for the detector's level `det` (volts).
	float step(float det, float thrDb, float ratio, float atk, float rel, float sr) {
		const float lvl = 20.f * std::log10(det / 10.f + 1e-9f), over = lvl - thrDb, knee = 4.f, slope = 1.f - 1.f / ratio;
		float want = 0.f;
		if (over >= 0.5f * knee)
			want = slope * over;
		else if (over > -0.5f * knee)
			want = slope * (over + 0.5f * knee) * (over + 0.5f * knee) / (2.f * knee);
		const float cs = 1.f - std::exp(-1.f / (1.5f * sr));
		slow += cs * (gr - slow);
		if (want > gr)
			gr += (1.f - std::exp(-1.f / (atk * sr))) * (want - gr);
		else {
			const float r = rel > 0.f ? rel : (gr > slow + 1.f ? 0.1f : 1.2f);
			gr += (1.f - std::exp(-1.f / (r * sr))) * (want - gr);
		}
		return gr;
	}
};

/// (lot2012 console2) The drive circuits into the 2254, on the 10 V scale, each
/// with a gain of 1 for the small signals (clean: the wire, as before).
inline float driveCircuit(int type, float x) {
	const float u = 0.1f * x;
	float y = u;
	switch (type) {
		case DC_TUBE: {  // asymmetric: the even harmonics of a triode
			constexpr float kB = 0.15f, kG = 1.4f;
			const float t0 = std::tanh(kB), d0 = 1.f - t0 * t0;
			y = (std::tanh(kG * u + kB) - t0) / (kG * d0);
			break;
		}
		case DC_TAPE: y = std::tanh(1.2f * u) / 1.2f; break;  // round, symmetric (its top softened before)
		case DC_CLIP: {  // flat to 0.7 (-3 dBFS), then a hard knee to 0.9
			const float a = std::fabs(u);
			if (a > 0.7f)
				y = (u < 0.f ? -1.f : 1.f) * (0.7f + 0.2f * std::tanh((a - 0.7f) / 0.2f));
			break;
		}
		default: break;
	}
	return 10.f * y;
}
/// (lot 2512, machines) Two circuits that take one end of the spectrum alone, so the other
/// stays clean at any PUSH. IRON: an output transformer (its core saturates with the flux,
/// the integral of the voltage: the lows alone, odd harmonics that make a sub heard on small
/// speakers). AIR: an exciter (the top over 3.5 kHz bent, only what it adds kept, over 5 kHz).
/// Both a wire for the small signals.
struct BandDrive {
	float lo = 0.f, hi = 0.f, w1 = 0.f, w2 = 0.f, kLo = 0.02f, kHi = 0.4f, kTop = 0.5f;
	void setSampleRate(float sr) {
		auto k = [sr](float hz) { return 1.f - std::exp(-6.2831853f * hz / sr); };
		kLo = k(130.f);
		kHi = k(3500.f);
		kTop = k(5000.f);
	}
	void reset() { lo = hi = w1 = w2 = 0.f; }
	float process(int type, float x) {
		const float u = 0.1f * x;
		if (type == DC_IRON) {
			lo += kLo * (u - lo);
			return 10.f * (u - lo + std::tanh(2.2f * lo) / 2.2f);
		}
		hi += kHi * (u - hi);
		constexpr float kB = 0.35f, kG = 5.f;
		const float t0 = std::tanh(kB), h = u - hi;
		float e = std::tanh(kG * h + kB) - t0 - kG * (1.f - t0 * t0) * h;  // what the curve adds alone
		e = e > 0.4f ? 0.4f : (e < -0.4f ? -0.4f : e);
		w1 += kTop * (e - w1);
		e -= w1;
		w2 += kTop * (e - w2);
		return 10.f * (u + 0.6f * (e - w2));
	}
};
constexpr float kMbLoXHz[5] = {80.f, 120.f, 180.f, 250.f, 350.f};
constexpr float kMbHiXHz[4] = {1500.f, 2500.f, 4000.f, 6000.f};
inline void engineParams(const Settings& s, float energy, EngineParams& p) {
	float e = energy < 0.f ? 0.f : (energy > 1.f ? 1.f : energy);
	p.cut.in = s.on(P_CUT_IN);
	p.cut.select = cf9067::SELECT_BOTH;
	p.cut.lo = s.step(P_CUT_LO);
	p.cut.hi = s.step(P_CUT_HI);
	p.eq.in = s.on(P_EQ_IN);
	for (int b = 0; b < api550::kBands; b++) {
		p.eq.freq[b] = s.step(P_EQ_F1 + 2 * b);
		p.eq.gain[b] = s.step(P_EQ_G1 + 2 * b);
	}
	// ENERGY: air, up to three steps more on the high band (+6 dB from flat).
	int air = static_cast<int>(std::lround(3.f * e * s.v[P_NRG_AIR]));
	p.eq.gain[3] = std::min(p.eq.gain[3] + air, api550::kGainSteps - 1);
	p.eq.lowShelf = s.on(P_EQ_LOSHELF);
	p.eq.highShelf = s.on(P_EQ_HISHELF);
	p.glue.power = s.on(P_GLUE_IN);
	p.glue.gain = glueKnobOfDb(s.v[P_GLUE_GAIN]);
	float peak = s.v[P_GLUE_PEAK] + 0.3f * e * s.v[P_NRG_GLUE];
	p.glue.peakReduction = peak > 1.f ? 1.f : peak;
	p.glue.limit = s.step(P_GLUE_MODE) == 1;  // (lot2012 console2) 2 = VCA (was on(): 0 / 1 alone)
	p.vca = s.step(P_GLUE_MODE) == 2;
	p.busThr = s.v[P_BUS_THR] - 6.f * e * s.v[P_NRG_GLUE];  // ENERGY's glue: the threshold down to 3 dB (at >Glue 50 %)
	p.busRatio = kBusRatio[clampStep(s.step(P_BUS_RATIO), 2)];
	p.busAtk = kBusAtk[clampStep(s.step(P_BUS_ATK), 5)];
	p.busRel = kBusRel[clampStep(s.step(P_BUS_REL), 4)];
	p.widLo = s.v[P_WID_LO];
	p.widHi = s.v[P_WID_HI];
	p.widLoX = clampStep(s.step(P_WID_LOX), 3);
	p.widHiX = clampStep(s.step(P_WID_HIX), 4);
	p.deqFreq = clampStep(s.step(P_DEQ_FREQ), 4);
	p.deqThr = s.v[P_DEQ_THR];
	p.deqDepth = s.v[P_DEQ_DEPTH];
	p.drvType = clampStep(s.step(P_DRV_TYPE), DC_AIR);
	p.glue.emphasis = s.v[P_GLUE_EMPH];
	p.lim.in = s.on(P_LIM_IN);
	p.lim.compress = false;
	p.lim.limit = true;
	p.lim.limitLevel = s.step(P_LIM_LEVEL);
	p.lim.limitRecovery = s.step(P_LIM_REC);
	p.inGain = dbToGain(s.v[P_INPUT]);
	p.drive = dbToGain(s.v[P_DRIVE] + 4.f * e * s.v[P_NRG_DRIVE]);
	p.outGain = dbToGain(s.v[P_OUT]);
	p.width = s.v[P_WIDTH] + 0.3f * e * s.v[P_NRG_WIDTH];
	p.balance = s.v[P_BALANCE];
	p.mix = s.v[P_GLUE_MIX];
	p.safe = s.on(P_SAFE);
	p.ceiling = kFullScaleVolts * dbToGain(s.v[P_CEIL]);
	p.monoBass = s.step(P_MONOBASS);
	p.scHp = s.step(P_GLUE_SCHP);
	const int type = clampStep(s.step(P_CEIL_TYPE), CT_SAFE);
	p.truePeak = type != CT_SOFT;
	p.finish = type >= CT_CLEAN ? type - CT_CLEAN : -1;  // (lot 10)
	p.link = s.v[P_CEIL_LINK];
	p.ceilRelease = s.step(P_CEIL_REL);
	p.clip = s.v[P_CLIP];
	p.clipGain = dbToGain(p.clip);  // (corr3) once, not at every sample
	// (2026-11-18, SONS4) MULTI, into the insert's units (0..1).
	p.mbIn = s.on(P_MB_IN);
	p.mb[sons4::MC_DEPTH] = s.v[P_MB_DEPTH];
	p.mb[sons4::MC_TIME] = s.v[P_MB_TIME];
	p.mb[sons4::MC_STYLE] = 0.5f * (s.v[P_MB_STYLE] + 1.f);
	int lx = s.step(P_MB_LOX), hx = s.step(P_MB_HIX);
	p.mb[sons4::MC_LOX] = std::log10(kMbLoXHz[lx < 0 ? 0 : (lx > 4 ? 4 : lx)] / 60.f);
	p.mb[sons4::MC_HIX] = std::log(kMbHiXHz[hx < 0 ? 0 : (hx > 3 ? 3 : hx)] / 1000.f) / std::log(8.f);
	p.mb[sons4::MC_LOW] = 0.5f + s.v[P_MB_LOW] / 24.f;
	p.mb[sons4::MC_MID] = 0.5f;
	p.mb[sons4::MC_HIGH] = 0.5f + s.v[P_MB_HIGH] / 24.f;
	// (lot 9)
	p.eqMs = clampStep(s.step(P_EQ_MS), EQ_SIDE);
	p.matchOn = false;
	for (int i = 0; i < kMatchBands; i++) {
		p.match[i] = s.v[P_RM_AMT] * s.v[P_RM_B1 + i];
		p.matchOn = p.matchOn || p.match[i] != 0.f;
	}
	// (lot 10) The precise bands: with the EQ (its rocker takes both out).
	p.peqOn = false;
	for (int k = 0; k < kPeqBands; k++) {
		PeqBand& b = p.peq[k];
		b.type = p.eq.in ? clampStep(s.step(peqParam(k, PQ_TYPE)), PQT_COUNT - 1) : PQT_OFF;
		if (b.type == PQT_OFF)
			continue;
		p.peqOn = true;
		b.hz = hzOfKnob(s.v[peqParam(k, PQ_FREQ)]);
		b.gain = s.v[peqParam(k, PQ_GAIN)];
		b.q = qOfKnob(s.v[peqParam(k, PQ_Q)]);
		b.part = clampStep(s.step(peqParam(k, PQ_PART)), EQ_SIDE);
		b.dyn = s.v[peqParam(k, PQ_DYN)];
		b.thr = s.v[peqParam(k, PQ_THR)];
	}
}

struct Chain {
	cf9067::Engine cut;
	api550::Engine eq;
	la2a::Engine glue;
	n2254::Engine lim;
	float sampleRate = 48000.f;
	Glide gIn, gDrive, gOut, gWidth, gBalance, gMix, gCeil;
	Biquad sideHp, bassLp[2];
	Biquad dcHp[2];  // (2026-11-17) the DC blocker
	static constexpr float kDcHz = 20.f;
	int monoBassAt = -1;
	// (2026-11-05) The glue's side chain high-pass; the true-peak stage.
	Biquad scHp;
	int scHpAt = -1;
	Clipper4x clipper;
	TruePeakLimiter ceiling;
	Glide gTp, gClipOn, gClipDrive;
	Finish finish;  // (lot 10) the ceilings with a character
	Glide gFin;
	int finWarm = -1, finStyle = 0;  // samples before it is heard (its delay full); -1 = at rest
	bool tpRunning = false;
	// (v10 console) CUT's DC blocker and GLUE in / out crossfaded over 15 ms
	// (they switched at once: CUT out +16 dB, 160 mV; GLUE out +16 dB, 168 mV;
	// LoCut changed +18 dB; a factory master to BYPASS +15 dB).
	Glide gDcW, gGlueW;
	// (2026-11-18, SONS4) MULTI, crossfaded in and out over 15 ms.
	sons4::Multiband multi;
	Glide gMb;
	bool mbRunning = false;
	// (lot2012 console2) The widths of the lows and highs (the side split), the
	// dynamic EQ, the VCA bus compressor (crossfaded with the LA-2A over 15 ms),
	// the drive circuit (crossfaded from the wire over 15 ms).
	// Linkwitz-Riley 4 crossovers (two Butterworths each): the three bands sum to an
	// all-pass, so a band's width is its own; the band path faded in and out (15 ms).
	Biquad widLoLp[2], widLoHp[2], widHiLp[2], widHiHp[2];
	int widLoAt = -1, widHiAt = -1;
	Glide gWidLo, gWidHi, gWidOn, gMonoBass;
	bool widRunning = false;
	Biquad deqDet, deqPk[2];
	int deqAt = -1, deqCount = 0;
	float deqEnv = 0.f, deqCut = 0.f, deqShown = 0.f;
	bool deqRunning = false;
	BusComp bus;
	Biquad busHp;
	int busHpAt = -1;
	Glide gVca, gDrvW;
	bool vcaRunning = false;
	BandDrive bandDrive[2];  // (lot 2512, machines) IRON, AIR
	int drvShape = DC_CLEAN;
	Biquad tapeLp[2];
	// A: the input, as late as the chain.
	static constexpr int kDryMax = 4096;  // (lot 10) 1024: 5 ms more at 192 kHz
	float dry[2][kDryMax] = {};
	int dryPos = 0, latency = 0;
	float dryEarly = 0.f, dryTaps[32] = {};  // (lot 10) see dryAt()
	Loudness inMeter, outMeter;
	TruePeak truePeak;
	float abGainDb = 0.f, cAbGain = 0.f;  // A's gain, glided over half a second
	Glide gAb;                            // 0 = B, 1 = A (15 ms)
	Glide gDelta, gMono, gBass;           // (corr3) the other listening aids: 15 ms too, stepped only while they are heard
	// (lot 9)
	Glide gRef;                           // the reference, as the listening aids
	Glide gListen;                        // (lot 10) a precise band alone
	Biquad listenAt[2][2];
	PeqBand listenOf;
	int listenDraw = 0;
	Glide gEqMs;                          // the EQ on a half of the sound (15 ms, by STEREO from one half to the other)
	int eqMsNow = EQ_STEREO;
	MatchEq matchEq;
	Peq peq;                              // (lot 10) the precise bands, and the 550B's part under them
	bool peqRunning = false;
	float eqWet = 0.f;
	float tapIn[2] = {}, tapOut[2] = {};  // what came in and the master, whatever one listens to (the panel, MATCH)
	// Readouts.
	float glueGr = 0.f, limGr = 0.f, ceilGr = 0.f;
	float peakIn = 0.f, peakOut[2] = {0.f, 0.f}, fall = 0.9999f;
	EngineParams p;

	Chain() { setSampleRate(48000.f); }

	void setSampleRate(float sr) {
		sampleRate = sr;
		cut.setSampleRate(sr);
		eq.setSampleRate(sr);
		glue.setSampleRate(sr);
		lim.setSampleRate(sr);
		for (Glide* g : {&gIn, &gDrive, &gOut, &gWidth, &gBalance, &gMix, &gCeil, &gClipOn, &gClipDrive})
			g->set(0.02f, sr);
		gTp.set(0.015f, sr);
		gFin.set(0.015f, sr);
		gFin.started = true;
		gFin.now = 0.f;
		finish.setSampleRate(sr);
		finWarm = -1;
		gDcW.set(0.015f, sr);  // (v10)
		gGlueW.set(0.015f, sr);
		gMb.set(0.015f, sr);  // (SONS4)
		// (lot2012 console2)
		bandDrive[0].setSampleRate(sr);  // (lot 2512, machines)
		bandDrive[1].setSampleRate(sr);
		gWidLo.set(0.02f, sr);
		gWidHi.set(0.02f, sr);
		gWidOn.set(0.015f, sr);
		gMonoBass.set(0.015f, sr);
		gMonoBass.started = false;
		gVca.set(0.015f, sr);
		gDrvW.set(0.015f, sr);
		widLoAt = widHiAt = deqAt = busHpAt = -1;
		widRunning = deqRunning = vcaRunning = false;
		for (Biquad& b : tapeLp) {
			b.butterworth(16000.0, sr, false);
			b.reset();
		}
		multi.setSampleRate(sr);
		mbRunning = false;
		scHpAt = -1;
		ceiling.setSampleRate(sr);
		clipper.reset();
		tpRunning = false;
		gAb.set(0.015f, sr);
		gEqMs.set(0.015f, sr);  // (lot 9)
		matchEq.reset();
		peq.setSampleRate(sr, eq.twice);  // (lot 10)
		peqRunning = false;
		for (Glide* g : {&gDelta, &gMono, &gBass, &gRef, &gListen}) {
			g->set(0.015f, sr);
			g->started = true;  // from 0, the first time too
		}
		cAbGain = 1.f - std::exp(-1.f / (0.5f * sr));
		inMeter.setSampleRate(sr);
		outMeter.setSampleRate(sr);
		truePeak.setSampleRate(sr);
		for (Biquad& b : bassLp) {
			b.butterworth(kBassSoloHz, sr, false);
			b.reset();
		}
		monoBassAt = -1;
		for (Biquad& b : dcHp) {
			b.butterworth(kDcHz, sr, true);
			b.reset();
		}
		// 20 dB of fall a second for the peaks of the pads.
		fall = std::pow(10.f, -20.f / (20.f * sr));
		updateLatency(true);
	}
	/// (2026-11-05) The samples the true-peak stage adds (the clipper's delay
	/// and the look-ahead), when Safety is on with the true-peak ceiling.
	int ceilingLatency() const { return Clipper4x::kLatency + ceiling.latency(); }
	/// The 9067B and the 550B delay the same, in or out; the 2254 only when it
	/// is in (out, its rocker is a wire).
	void updateLatency(bool limiterIn, bool truePeakIn = false, bool finishIn = false) {
		latency = static_cast<int>(std::lround(cut.latency() + static_cast<float>(eq.latency()) + (limiterIn ? lim.latency() : 0.f)));
		if (truePeakIn)
			latency += finishIn ? finish.latency() : ceilingLatency();
		if (latency >= kDryMax)
			latency = kDryMax - 1;
	}
	/// The samples between the input and the output.
	int latencySamples() const { return latency; }

	/// One stereo sample: `l`, `r` in, the master out (what is heard: the
	/// monitor and A/B included). `energy` is ENERGY with the rack's offset.
	// (2026-11-19, r4 perf) The chain asleep after 1 s of silence in and out
	// (core/Doze.hpp; a probe every 0.1 s): ECORCE cost 6 to 11 % of a core
	// mastering the silence of a stopped rack.
	// (lot 0812E dormir) A hiss under -110 dBFS in kept it awake for ever: the
	// chain's gain lifted it over the floor out (-114 dBFS). Now: the input
	// under kInFloor (-110 dBFS), the output (its tails, that hiss made louder)
	// under the Doze's floor, -90 dBFS, for its second: asleep, silence out.
	// Whatever comes in over -110 dBFS wakes it on that sample, as before.
	static constexpr float kInFloor = 3.1623e-5f;   // 10 V * 10^(-110/20)
	static constexpr float kOutFloor = 3.1623e-4f;  // -90 dBFS
	core::Doze doze = [] {
		core::Doze d;
		d.floor = kOutFloor;
		return d;
	}();
	void process(const Settings& s, float energy, const Monitor& m, float& l, float& r) {
		float dt = 1.f / std::fmax(sampleRate, 1000.f);
		bool heardIn = !(std::fabs(l) <= kInFloor && std::fabs(r) <= kInFloor) || m.ref || gRef.now > 0.f;
		if (!doze.run(heardIn, dt)) {
			l = r = 0.f;
			tapIn[0] = tapIn[1] = tapOut[0] = tapOut[1] = 0.f;
			peakIn *= fall;
			return;
		}
		const bool probe = doze.asleep;
		processAwake(s, energy, m, l, r);
		doze.heard(std::fmax(std::fabs(l), std::fabs(r)), dt);
		if (!probe && doze.asleep) {  // (corr3) just asleep: the meters down with the sound (INTEGRATED and the highest peak stay)
			peakOut[0] = peakOut[1] = 0.f;
			ceilGr = glueGr = limGr = 0.f;
			truePeak.held = truePeak.heldFor = 0.f;
			inMeter.rest();
			outMeter.rest();
		}
		if (probe && doze.asleep)  // (lot 0812E dormir) a probe under the floor: computed, not heard
			l = r = 0.f;
	}
	// (r4 perf) The engines' settings worked out again only when a setting or
	// the energy moved (four pow, a log, a log10 and some twenty lround of the
	// library at every sample before): the same numbers, to the bit.
	EngineParams pCache;
	Settings sCache;
	float eCache = 0.f;
	bool pCached = false;
	int pWait = 0;  // (v10) samples before the next one
	/// (v6, E2) The level's glides (INPUT, PUSH, OUTPUT) over `seconds` for a
	/// while (a GEN: the level goes over in a fade instead of a jump), then
	/// back to their 20 ms.
	int slowLeft = 0;
	void glideLevels(float seconds) {
		for (Glide* g : {&gIn, &gDrive, &gOut})
			g->set(seconds, sampleRate);
		slowLeft = static_cast<int>(4.f * seconds * sampleRate);
	}
	/// (lot 9) Another master comes: what the 2254 holds back goes down with what is pushed
	/// into it. Its AUTO recovery takes ten seconds: after PSY LOUD, every other master came in 3 to 6 dB
	/// too low, and climbed. For `seconds`, the time INPUT and PUSH take to come over.
	int carryLeft = 0, carryLevel = 0;
	float carryWas = 0.f;
	void carryLimit(float seconds) {
		carryLeft = static_cast<int>(seconds * sampleRate);
		carryLevel = p.lim.limitLevel;
		carryWas = gIn.now * gDrive.now;
	}
	void carryStep(float pushed) {
		carryLeft--;
		float drop = 0.f;
		if (pushed > 1e-6f && pushed < carryWas)
			drop = 20.f * std::log10(carryWas / pushed);
		if (p.lim.limitLevel != carryLevel) {
			drop += std::max(0.f, n2254::limitDbu(p.lim.limitLevel) - n2254::limitDbu(carryLevel));
			carryLevel = p.lim.limitLevel;
		}
		carryWas = pushed;
		if (drop > 0.f)
			for (n2254::Store& k : lim.limit) {
				k.v = std::max(0.f, k.v - drop);
				k.big = std::max(0.f, k.big - drop);
			}
	}
	/// (corr3) The hand on INPUT, PUSH or OUTPUT meanwhile: that one answers at once.
	void handLevel(int id) {
		Glide* g = id == P_INPUT ? &gIn : id == P_DRIVE ? &gDrive : id == P_OUT ? &gOut : nullptr;
		if (g && slowLeft > 0)
			g->set(0.05f, sampleRate);
	}
	void processAwake(const Settings& s, float energy, const Monitor& m, float& l, float& r) {
		if (slowLeft > 0 && --slowLeft == 0)
			for (Glide* g : {&gIn, &gDrive, &gOut})
				g->set(0.02f, sampleRate);
		// (v10 console) A change is taken at once, then at most one every 8
		// samples: a MOD that moves a setting worked them all out (powers and
		// logarithms) at every sample; what they drive glides over 20 ms.
		if (pWait > 0)
			pWait--;
		else if (!pCached || energy != eCache || std::memcmp(s.v, sCache.v, sizeof(s.v)) != 0) {
			pWait = 7;
			engineParams(s, energy, pCache);
			sCache = s;
			eCache = energy;
			pCached = true;
		}
		p = pCache;
		const bool finWanted = p.safe && p.finish >= 0;  // (lot 10)
		// the true-peak ceiling: its own type; and until a new one has taken over, or while one leaves
		bool tpWanted = p.safe && p.truePeak && (!finWanted || (tpRunning && gFin.now < 1.f));
		updateLatency(p.lim.in, p.safe && p.truePeak, finWanted);
		float inL = sfx::sanitize(l), inR = sfx::sanitize(r);
		inMeter.process(inL, inR);
		peakIn = std::fmax(peakIn * fall, std::fmax(std::fabs(inL), std::fabs(inR)));
		dryPos = (dryPos + 1) & (kDryMax - 1);
		dry[0][dryPos] = tapIn[0] = inL;
		dry[1][dryPos] = tapIn[1] = inR;

		// Input: gain, balance, width, bass in mono.
		float g = gIn.step(p.inGain);
		float x0 = inL * g, x1 = inR * g;
		float bal = gBalance.step(p.balance);
		if (bal != 0.f) {
			x0 *= bal > 0.f ? 1.f - bal : 1.f;
			x1 *= bal < 0.f ? 1.f + bal : 1.f;
		}
		float w = gWidth.step(p.width);
		// (lot 23) Out over 15 ms, then the new one in: MonoBass turned clicked (0.13 V over 6 kHz on a held chord).
		const float mbas = gMonoBass.step(p.monoBass > 0 && p.monoBass == monoBassAt ? 1.f : 0.f);
		if (p.monoBass != monoBassAt && (mbas < 0.002f || monoBassAt <= 0)) {
			monoBassAt = p.monoBass;
			if (monoBassAt > 0)
				sideHp.butterworth(kMonoBassHz[monoBassAt < 6 ? monoBassAt : 5], sampleRate, true);
			sideHp.reset();
		}
		// (lot2012 console2) The lows and the highs of the side, each with its own
		// width on top of WIDTH (100 % = as WIDTH: every patch of before, to the bit).
		const float wlo = gWidLo.step(p.widLo), whi = gWidHi.step(p.widHi);
		// (lot 23) Another crossover: the bands out over 15 ms, moved, and in again (WidHiX turned clicked, 0.15 V).
		const bool widMoved = widRunning && (p.widLoX != widLoAt || p.widHiX != widHiAt);
		const float won = gWidOn.step(!widMoved && (p.widLo != 1.f || p.widHi != 1.f || wlo != 1.f || whi != 1.f) ? 1.f : 0.f);
		const bool bands = won > 0.f;
		if (bands && !widRunning) {
			for (Biquad* b : {&widLoLp[0], &widLoLp[1], &widLoHp[0], &widLoHp[1], &widHiLp[0], &widHiLp[1], &widHiHp[0], &widHiHp[1]})
				b->reset();
			widRunning = true;
		}
		else if (!bands)
			widRunning = false;
		const bool widTurn = won < 0.002f || widLoAt < 0 || widHiAt < 0;
		if (bands && widTurn && p.widLoX != widLoAt) {
			widLoAt = p.widLoX;
			for (int k = 0; k < 2; k++) {
				widLoLp[k].butterworth(kWidLoXHz[widLoAt], sampleRate, false);
				widLoHp[k].butterworth(kWidLoXHz[widLoAt], sampleRate, true);
			}
		}
		if (bands && widTurn && p.widHiX != widHiAt) {
			widHiAt = p.widHiX;
			for (int k = 0; k < 2; k++) {
				widHiLp[k].butterworth(kWidHiXHz[widHiAt], sampleRate, false);
				widHiHp[k].butterworth(kWidHiXHz[widHiAt], sampleRate, true);
			}
		}
		if (w != 1.f || monoBassAt > 0 || bands) {
			float mid = 0.5f * (x0 + x1), side = 0.5f * (x0 - x1);
			if (bands) {
				const double lo = widLoLp[1].process(widLoLp[0].process(side));
				const double rest = widLoHp[1].process(widLoHp[0].process(side));
				const double hi = widHiHp[1].process(widHiHp[0].process(rest));
				const double mids = widHiLp[1].process(widHiLp[0].process(rest));
				const float split = static_cast<float>(wlo * lo + mids + whi * hi);
				side += won * (split - side);
			}
			side *= w;
			if (monoBassAt > 0)
				side += mbas * (static_cast<float>(sideHp.process(side)) - side);
			x0 = mid + side;
			x1 = mid - side;
		}

		// (2026-11-17) The DC blocker, where the LoCut is off; (v10) faded in and out.
		float dcw = gDcW.step(p.cut.in && p.cut.lo == 0 ? 1.f : 0.f);
		if (dcw > 0.f) {
			float h0 = static_cast<float>(dcHp[0].process(x0)), h1 = static_cast<float>(dcHp[1].process(x1));
			if (dcw >= 1.f) {
				x0 = h0;
				x1 = h1;
			}
			else {
				x0 += dcw * (h0 - x0);
				x1 += dcw * (h1 - x1);
			}
		}
		else {
			dcHp[0].reset();
			dcHp[1].reset();
		}

		// 1 CUT, 2 EQ, 3 GLUE.
		cf9067::Inputs ci;
		ci.audio[0] = x0;
		ci.audio[1] = x1;
		ci.second = true;
		cf9067::Outputs co;
		cut.process(p.cut, ci, co);
		api550::Inputs ei;
		ei.audio[0] = co.audio[0];
		ei.audio[1] = co.audio[1];
		ei.second = true;
		api550::Outputs eo;
		if (p.peqOn || peqRunning)
			eqPrecise(ei, eo);  // (lot 10) the 550B and the precise bands
		else {
			eq.process(p.eq, ei, eo);
			eqHalf(ei, eo);  // (lot 9) STEREO: nothing touched
		}
		dynamicEq(eo.audio[0], eo.audio[1]);  // (lot2012 console2) DynDepth 0: nothing touched
		matchEq.process(p.matchOn, p.match, sampleRate, eo.audio[0], eo.audio[1]);  // (lot 9) 0 %: nothing touched
		la2a::Inputs gi;
		gi.audio[0] = eo.audio[0];
		gi.audio[1] = eo.audio[1];
		gi.second = true;
		glueSideChain(gi);
		la2a::Outputs go;
		// (v10) GLUE in / out: the LA-2A runs while it fades, its part glides
		float gw = gGlueW.step(p.glue.power ? 1.f : 0.f);
		la2a::Params gp = p.glue;
		if (gw > 0.f)
			gp.power = true;
		// (lot2012 console2) GLUE MODE VCA: the bus compressor in the LA-2A's place,
		// crossfaded over 15 ms (each runs while it is heard).
		const float vw = gVca.step(p.vca ? 1.f : 0.f);
		if (vw < 1.f)
			glue.process(gp, gi, go);
		else
			go.reductionDb = 0.f;
		float vcaGr = 0.f;
		if (vw > 0.f) {
			if (!vcaRunning) {
				bus.reset();
				busHp.reset();
				vcaRunning = true;
			}
			if (p.scHp != busHpAt) {
				busHpAt = p.scHp;
				if (busHpAt > 0)
					busHp.butterworth(kScHpHz[busHpAt < 5 ? busHpAt : 4], sampleRate, true);
				busHp.reset();
			}
			const float a0 = eo.audio[0], a1 = eo.audio[1];
			const float det = busHpAt > 0 ? std::fabs(static_cast<float>(busHp.process(0.5f * (a0 + a1)))) : std::fmax(std::fabs(a0), std::fabs(a1));
			vcaGr = bus.step(det, p.busThr, p.busRatio, p.busAtk, p.busRel, sampleRate);
			const float g = dbToGain(s.v[P_GLUE_GAIN] - vcaGr);
			if (vw >= 1.f) {
				go.audio[0] = a0 * g;
				go.audio[1] = a1 * g;
			}
			else {
				go.audio[0] += vw * (a0 * g - go.audio[0]);
				go.audio[1] += vw * (a1 * g - go.audio[1]);
			}
		}
		else
			vcaRunning = false;
		glueGr = (go.reductionDb * (1.f - vw) + vcaGr * vw) * gw;
		float mix = gMix.step(p.mix) * gw;
		float y0 = go.audio[0], y1 = go.audio[1];
		if (mix != 1.f) {
			y0 = eo.audio[0] + mix * (y0 - eo.audio[0]);
			y1 = eo.audio[1] + mix * (y1 - eo.audio[1]);
		}

		// (2026-11-18, SONS4) MULTI, between the glue and the limiter.
		float mbw = gMb.step(p.mbIn ? 1.f : 0.f);
		if (mbw > 0.f) {
			if (!mbRunning) {
				multi.reset();
				mbRunning = true;
			}
			float m0 = y0, m1 = y1;
			multi.process(m0, m1, p.mb, false);
			y0 += mbw * (m0 - y0);
			y1 += mbw * (m1 - y1);
		}
		else
			mbRunning = false;

		// 4 LIMIT: the drive into the 2254.
		float d = gDrive.step(p.drive);
		if (carryLeft > 0)  // (lot 9)
			carryStep(gIn.now * d);
		n2254::Inputs li;
		li.audio[0] = y0 * d;
		li.audio[1] = y1 * d;
		// (lot2012 console2) The circuit PUSH drives (clean: the wire, as before).
		// A change of circuit: back to the wire and over to the new one, 15 ms each way.
		const int drvWant = p.drvType;
		const float dw = gDrvW.step(drvWant != DC_CLEAN && drvWant == drvShape ? 1.f : 0.f);
		if (dw <= 0.f && drvShape != drvWant) {
			drvShape = drvWant;
			tapeLp[0].reset();
			tapeLp[1].reset();
			bandDrive[0].reset();
			bandDrive[1].reset();
		}
		if (dw > 0.f && drvShape != DC_CLEAN)
			for (int c = 0; c < 2; c++) {
				float x = li.audio[c];
				if (drvShape == DC_TAPE)
					x = static_cast<float>(tapeLp[c].process(x));
				li.audio[c] += dw * ((drvShape >= DC_IRON ? bandDrive[c].process(drvShape, x) : driveCircuit(drvShape, x)) - li.audio[c]);
			}
		li.second = true;
		n2254::Outputs lo;
		lim.process(p.lim, li, lo);
		limGr = lo.reductionDb;

		// Output and the safety ceiling.
		float o = gOut.step(p.outGain);
		float z0 = lo.audio[0] * o, z1 = lo.audio[1] * o;
		float ceil = gCeil.step(p.ceiling);
		float most = std::fmax(std::fabs(z0), std::fabs(z1));
		// (2026-11-05) The true-peak stage, crossfaded with the old way.
		float tpw = gTp.step(tpWanted ? 1.f : 0.f);
		float t0 = z0, t1 = z1;
		if (tpw > 0.f) {
			if (!tpRunning) {
				ceiling.reset();
				clipper.reset();
				tpRunning = true;
			}
			float on = gClipOn.step(p.clip > 0.f ? 1.f : 0.f);
			float drive = gClipDrive.step(p.clipGain);
			clipper.process(on, drive, ceil, t0, t1);
			ceiling.process(ceil, p.ceilRelease, t0, t1);
		}
		else
			tpRunning = false;
		// (lot 10) The ceilings with a character, from the same sound: heard once their delay is full; the one that goes stays
		// till the other is there (the sound is never without a ceiling).
		float f0 = z0, f1 = z1;
		const float fin = finWanted || gFin.now > 0.f || finWarm >= 0 ? finishStage(finWanted, tpw, ceil, f0, f1) : 0.f;
		if (p.safe && (!p.truePeak || (finWanted && tpw <= 0.f && gFin.now < 1.f))) {  // (lot 10) also while a new one fills its delay
			z0 = sfx::softCeiling(z0, ceil);
			z1 = sfx::softCeiling(z1, ceil);
		}
		float after = std::fmax(std::fabs(z0), std::fabs(z1));
		// (corr3) the logarithm only where the soft ceiling played (else 0, or the true-peak stage's below)
		float gr = tpw <= 0.f && p.safe && !p.truePeak && most > 1e-4f && after > 1e-6f ? 20.f * std::log10(most / after) : 0.f;
		if (tpw > 0.f) {
			gr = tpw * ceiling.reductionDb;
			if (tpw >= 1.f) {
				z0 = t0;
				z1 = t1;
			}
			else {
				z0 += tpw * (t0 - z0);
				z1 += tpw * (t1 - z1);
			}
		}
		if (fin > 0.f) {  // (lot 10)
			z0 = fin >= 1.f ? f0 : z0 + fin * (f0 - z0);
			z1 = fin >= 1.f ? f1 : z1 + fin * (f1 - z1);
			gr += fin * (finish.reductionDb - gr);
		}
		ceilGr = std::fmax(ceilGr * fall, gr);

		// The meter: what goes out.
		outMeter.process(z0, z1);
		truePeak.process(z0, z1);
		peakOut[0] = std::fmax(peakOut[0] * fall, std::fabs(z0));
		peakOut[1] = std::fmax(peakOut[1] * fall, std::fabs(z1));
		tapOut[0] = z0;
		tapOut[1] = z1;

		// A/B: A = the input, as late as the chain, at the output's loudness.
		float matchDb = 0.f;
		if (s.on(P_MATCH)) {
			float a = inMeter.shortTerm(), b = outMeter.shortTerm();
			if (a > -60.f && b > -60.f)
				matchDb = std::fmax(-24.f, std::fmin(24.f, b - a));
			else
				matchDb = abGainDb;  // silence: the gain stays where it was
		}
		abGainDb += cAbGain * (matchDb - abGainDb);
		float ab = gAb.step(m.before ? 1.f : 0.f);
		if (ab > 0.f) {
			float ga = dbToGain(abGainDb);
			z0 += ab * (dryAt(0) * ga - z0);
			z1 += ab * (dryAt(1) * ga - z1);
		}
		const float dl = m.delta || gDelta.now > 0.f ? gDelta.step(m.delta ? 1.f : 0.f) : 0.f;  // (corr3) faded, as A / B
		if (dl > 0.f) {
			// (v6, E5) DELTA: what the chain takes away (the input as late as the
			// chain, at the master's loudness, minus the master).
			float ga = dbToGain(abGainDb);
			const float d0 = dryAt(0) * ga - z0, d1 = dryAt(1) * ga - z1;
			z0 = dl >= 1.f ? d0 : z0 + dl * (d0 - z0);
			z1 = dl >= 1.f ? d1 : z1 + dl * (d1 - z1);
		}
		if ((ab > 0.f || dl > 0.f) && p.safe) {
			// (v6, E6) A and DELTA come after the ceiling, with up to +24 dB of
			// match: they keep under it too (A could pass 0 dBTP in the PA).
			float ceil = p.ceiling;
			z0 = sfx::softCeiling(z0, ceil);
			z1 = sfx::softCeiling(z1, ceil);
		}

		if (m.ref || gRef.now > 0.f) {  // (lot 9) the reference, faded; under the ceiling too
			const float w1 = gRef.step(m.ref ? 1.f : 0.f), r0 = p.safe ? sfx::softCeiling(m.refL, p.ceiling) : m.refL, r1 = p.safe ? sfx::softCeiling(m.refR, p.ceiling) : m.refR;
			z0 = w1 >= 1.f ? r0 : z0 + w1 * (r0 - z0);
			z1 = w1 >= 1.f ? r1 : z1 + w1 * (r1 - z1);
		}

		if (m.listen >= 0 || gListen.now > 0.f)  // (lot 10)
			listenStep(m.listen, z0, z1);
		// The listening aids.
		if (m.mono || gMono.now > 0.f) {
			const float w1 = gMono.step(m.mono ? 1.f : 0.f), mid = 0.5f * (z0 + z1);
			z0 = w1 >= 1.f ? mid : z0 + w1 * (mid - z0);
			z1 = w1 >= 1.f ? mid : z1 + w1 * (mid - z1);
		}
		if (m.bass || gBass.now > 0.f) {
			const float wb = gBass.step(m.bass ? 1.f : 0.f);
			const float b0 = static_cast<float>(bassLp[0].process(z0)), b1 = static_cast<float>(bassLp[1].process(z1));
			z0 = wb >= 1.f ? b0 : z0 + wb * (b0 - z0);
			z1 = wb >= 1.f ? b1 : z1 + wb * (b1 - z1);
		}
		else {
			bassLp[0].reset();
			bassLp[1].reset();
		}
		// (v10) SAFETY off: still never past 10 V (16 V in use, 100 V with every
		// gain at its top went out to the cables and the recorder). Untouched
		// under 9 V: the master sounds as before wherever it was sane.
		if (!p.safe) {
			z0 = outGuard(z0);
			z1 = outGuard(z1);
		}
		l = z0;
		r = z1;
	}
	/// (lot 10) A precise band alone: the master through a band-pass as wide as the band (under it, over it, for a
	/// shelf), twice, on the part the band works on. It follows the band while it is dragged.
	void listenStep(int k, float& l, float& r) {
		const bool on = k >= 0 && k < kPeqBands && p.peq[k].type != PQT_OFF;
		const float w = gListen.step(on ? 1.f : 0.f);
		if (on && --listenDraw <= 0) {
			listenDraw = 32;
			const PeqBand& b = p.peq[k];
			if (w < 0.1f || b.type != listenOf.type || b.hz != listenOf.hz || b.q != listenOf.q) {
				Biquad f;
				if (b.type == PQT_LOW || b.type == PQT_HIGH)
					f.butterworth(b.hz, sampleRate, b.type == PQT_HIGH);
				else
					rbjBandpass(f, b.hz, std::max(0.5, 0.7 * static_cast<double>(b.q)), sampleRate);
				for (auto& side : listenAt)
					for (Biquad& s : side)
						s.b0 = f.b0, s.b1 = f.b1, s.b2 = f.b2, s.a1 = f.a1, s.a2 = f.a2;
			}
			listenOf = b;
		}
		float x[2] = {l, r};
		if (listenOf.part != EQ_STEREO)
			x[0] = x[1] = 0.5f * (listenOf.part == EQ_MID ? l + r : l - r);
		for (int c = 0; c < 2; c++)
			x[c] = static_cast<float>(listenAt[c][1].process(listenAt[c][0].process(x[c])));
		l += w * (x[0] - l);
		r += w * (x[1] - r);
		if (!on && w <= 0.f)
			for (auto& side : listenAt)
				for (Biquad& s : side)
					s.reset();
	}
	/// The input as late as the chain. (lot 10) With a new stage on, to the fraction of a sample: the resamplings do not fall on whole
	/// ones (the 9067B's, the 550B's 62.5 against the 63 counted), and half a sample left 10 kHz whole in DELTA.
	float dryAt(int c) {
		const int at = dryPos - latency;
		if (!peqRunning && finWarm < 0)
			return dry[c][at & (kDryMax - 1)];
		const float whole = cut.latency() + static_cast<float>(eq.latency()) + (p.lim.in ? lim.latency() : 0.f);
		const float early = static_cast<float>(std::lround(whole)) - whole + (peqRunning && eq.twice ? 0.5f * eq.mix : 0.f);
		if (early != dryEarly || dryTaps[15] == 0.f) {
			dryEarly = early;
			for (int k = 0; k < 32; k++) {
				const float x = static_cast<float>(k - 15) - early, w = x / 16.5f;
				dryTaps[k] = (std::fabs(x) < 1e-5f ? 1.f : std::sin(3.14159265f * x) / (3.14159265f * x)) * (0.5f + 0.5f * std::cos(3.14159265f * w));
			}
		}
		float y = 0.f;
		for (int k = 0; k < 32; k++)
			y += dryTaps[k] * dry[c][(at + k - 15) & (kDryMax - 1)];
		return y;
	}
	/// (lot 10) One sample of Finish; returns how much of it is heard.
	float finishStage(bool want, float others, float ceil, float& l, float& r) {
		if (finWarm < 0) {
			finish.reset();
			finWarm = finish.latency();
		}
		if (p.finish >= 0)
			finStyle = p.finish;
		finish.process(finStyle, ceil, p.ceilRelease, p.link, p.clip, p.clipGain, l, r);
		if (finWarm > 0)
			finWarm--;
		// leaving for the true-peak ceiling: not before it is there
		const bool stay = want || (p.safe && p.truePeak && others < 1.f);
		const float w = gFin.step(stay && finWarm == 0 ? 1.f : 0.f);
		if (!stay && w <= 0.f)
			finWarm = -1;
		return w;
	}
	/// (v10) The last guard with SAFETY off: x under 9 V, then a tanh knee that
	/// never passes 10 V (NaN gives 0).
	static float outGuard(float x) {
		if (!(x == x))
			return 0.f;
		float a = x < 0.f ? -x : x;
		if (a <= 9.f)
			return x;
		float y = 9.f + std::tanh(a - 9.f);
		return x < 0.f ? -y : y;
	}

	/// (lot 9) The EQ on the middle or on the sides alone: the other half is taken
	/// from what went in, as late as the EQ (its own delay line).
	void eqHalf(const api550::Inputs& in, api550::Outputs& eo) {
		const float w = eqHalfOn();
		if (w <= 0.f)
			return;
		float d[2] = {in.audio[0], in.audio[1]};
		if (eq.latency() > 0)
			for (int c = 0; c < 2; c++)
				d[c] = eq.held[c][(eq.heldPos - eq.latency()) & 63];
		// what the EQ changed in the half it must leave alone, taken back
		const float ch0 = eo.audio[0] - d[0], ch1 = eo.audio[1] - d[1];
		const float back = 0.5f * w * (eqMsNow == EQ_MID ? ch0 - ch1 : ch0 + ch1);
		eo.audio[0] -= back;
		eo.audio[1] -= eqMsNow == EQ_MID ? -back : back;
	}
	float eqHalfOn() {
		const float w = gEqMs.step(p.eqMs != EQ_STEREO && p.eqMs == eqMsNow ? 1.f : 0.f);
		if (w <= 0.f)
			eqMsNow = p.eqMs;
		return w;
	}
	/// (lot 10) The 550B with the precise bands after it, inside its own resampling (up, its four sections, ours, down:
	/// what its process() does, with the public parts of the engine): no more delay, and the bands are drawn at twice
	/// the rate. With no band left, and once the 550B's own way out is where it would be, process() takes over again.
	void eqPrecise(const api550::Inputs& in, api550::Outputs& eo) {
		if (!peqRunning) {
			peqRunning = true;
			eqWet = eq.mix < 0.f ? 0.f : eq.mix;
			peq.reset();
		}
		bool flat = true;
		for (int i = 0; i < api550::kBands; i++) {
			eq.update(i, p.eq);
			flat = flat && eq.bands[i].flat;
		}
		auto glide = [this](float& v, float to) {
			v += eq.cMix * (to - v);
			if (std::fabs(to - v) < 1e-5f)
				v = to;
		};
		const float own = p.eq.in && !flat ? 1.f : 0.f, x[2] = {sfx::sanitize(in.audio[0]), sfx::sanitize(in.audio[1])}, half = eqHalfOn();
		glide(eqWet, own);
		peq.control(p.peq, x[0], x[1]);
		auto both = [&](double* v) {
			const double was[2] = {v[0], v[1]};
			eq.sections(v, 2);
			for (int c = 0; c < 2; c++)
				v[c] = was[c] + static_cast<double>(eqWet) * (v[c] - was[c]);
			if (half > 0.f) {  // EQ M/S: the 550B's part in the other half taken back
				const double c0 = v[0] - was[0], c1 = v[1] - was[1], back = 0.5 * static_cast<double>(half) * (eqMsNow == EQ_MID ? c0 - c1 : c0 + c1);
				v[0] -= back;
				v[1] -= eqMsNow == EQ_MID ? -back : back;
			}
			peq.run(v[0], v[1]);
		};
		float wet[2], late[2] = {x[0], x[1]};
		if (eq.twice) {
			float a[2], b[2];
			for (int c = 0; c < 2; c++)
				eq.resampler[c].up(x[c], a[c], b[c]);
			double u[2] = {a[0], a[1]}, v[2] = {b[0], b[1]};
			both(u);
			both(v);
			eq.heldPos = (eq.heldPos + 1) & 63;
			for (int c = 0; c < 2; c++) {
				wet[c] = eq.resampler[c].down(static_cast<float>(u[c]), static_cast<float>(v[c]));
				eq.held[c][eq.heldPos] = x[c];
				late[c] = eq.held[c][(eq.heldPos - api550::Engine::kDelay) & 63];
			}
		}
		else {
			double v[2] = {x[0], x[1]};
			both(v);
			for (int c = 0; c < 2; c++)
				wet[c] = static_cast<float>(v[c]);
		}
		const bool heard = p.peqOn || peq.heard();
		glide(eq.mix, heard ? 1.f : own);
		for (int c = 0; c < 2; c++)
			eo.audio[c] = late[c] + eq.mix * (sfx::clampf(wet[c], -eq.clip, eq.clip) - late[c]);
		if (!heard && eqWet == own && eq.mix == own)
			peqRunning = false;
	}

	/// (2026-11-05) The glue's side chain high-passed: the LA-2A's own side
	/// chain (its tap, as Leveler.hpp works it out: the divider with the cell
	/// as the light left it, bent by each side's voltage), through the
	/// high-pass, given to it as an external side chain at the level of the
	/// dark tap (which it multiplies back). SC HP off: nothing is touched.
	void glueSideChain(la2a::Inputs& gi) {
		if (p.scHp != scHpAt) {
			scHpAt = p.scHp;
			if (scHpAt > 0)
				scHp.butterworth(kScHpHz[scHpAt < 5 ? scHpAt : 4], sampleRate, true);
			scHp.reset();
		}
		if (scHpAt <= 0 || !p.glue.power)
			return;
		bool limit = p.glue.limit;
		float y = glue.cell.conductance(), audio, tap;
		la2a::divider(y, limit, audio, tap);
		float sc = 0.f;
		for (int c = 0; c < 2; c++) {
			float x = sfx::sanitize(gi.audio[c]), a, t;
			la2a::divider(y * (1.f + la2a::bend(audio * x)), limit, a, t);
			sc += 0.5f * t * x;
		}
		gi.sidechain = static_cast<float>(scHp.process(sc)) / glue.darkTap[limit ? 1 : 0];
		gi.external = true;
	}

	/// (lot2012 console2) The dynamic EQ: a band-pass (Q 1.4) hears the mid at
	/// DynFreq; over DynThr its peak (2 ms up, 80 ms down) dips a bell of the same
	/// Q, half of the excess (2:1), DynDepth at most; the bell's gain glides over
	/// 10 ms and is drawn again every 16 samples. DynDepth 0 and nothing dipped:
	/// the band is out, nothing touched.
	void dynamicEq(float& l, float& r) {
		const bool want = p.deqDepth > 0.01f;
		if (!want && deqCut < 1e-4f) {
			deqRunning = false;
			deqShown = 0.f;
			return;
		}
		const double q = kDeqQ;
		if (!deqRunning) {
			deqDet.reset();
			deqPk[0].reset();
			deqPk[1].reset();
			deqEnv = deqCut = 0.f;
			deqAt = -1;
			deqCount = 0;
			deqRunning = true;
		}
		if (p.deqFreq != deqAt) {
			deqAt = p.deqFreq;
			rbjBandpass(deqDet, kDeqHz[deqAt], q, sampleRate);
			deqCount = 0;
		}
		const float b = std::fabs(static_cast<float>(deqDet.process(0.5f * (l + r))));
		const float up = 1.f - std::exp(-1.f / (0.002f * sampleRate)), down = 1.f - std::exp(-1.f / (0.08f * sampleRate));
		deqEnv += (b > deqEnv ? up : down) * (b - deqEnv);
		const float over = 20.f * std::log10(deqEnv / 10.f + 1e-9f) - p.deqThr;
		const float target = want && over > 0.f ? std::fmin(p.deqDepth, 0.5f * over) : 0.f;
		deqCut += (1.f - std::exp(-1.f / (0.01f * sampleRate))) * (target - deqCut);
		if (deqCount-- <= 0) {
			deqCount = 15;
			rbjPeak(deqPk[0], kDeqHz[deqAt], q, -deqCut, sampleRate);
			// the other side: the coefficients, not the memory
			deqPk[1].b0 = deqPk[0].b0, deqPk[1].b1 = deqPk[0].b1, deqPk[1].b2 = deqPk[0].b2, deqPk[1].a1 = deqPk[0].a1, deqPk[1].a2 = deqPk[0].a2;
		}
		l = static_cast<float>(deqPk[0].process(l));
		r = static_cast<float>(deqPk[1].process(r));
		deqShown = deqCut;
	}

	/// The meter starts again (the integrated loudness and the most of the peaks).
	void resetMeter() {
		outMeter.resetIntegrated();
		truePeak.reset();
	}
	/// The gain A gets now, in dB (0 = not matched).
	float matchGainDb() const { return abGainDb; }
};

}  // namespace ecorce
