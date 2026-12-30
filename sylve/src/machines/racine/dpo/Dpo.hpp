// Make Noise DPO (Dual Prismatic Oscillator), 28 HP: two analog triangle-core
// VCOs, an FM bus between them, a Mod bus from VCO A, and VCO B's timbre
// section (Shape, Angle, Fold, Strike) to the FINAL output.
// Free of <rack.hpp>: the module, the tests, the renders and the preset tool
// all run this engine.
//
// Sources (ref/SOURCES.md): [Manual] the DPO manual by Make Noise (page
// numbers of the PDF), [Esqueda] the DAFx-17 paper on the Buchla 259 folder,
// [VTL5C3] the vactrol datasheet, [Parker] the DAFx-13 paper on the Buchla
// low pass gate. Make Noise does not publish the DPO schematic; no circuit
// analysis or measurement of the module was found. Everything below that is
// not quoted from the manual is a reconstruction of the documented behaviour
// and is marked (est.).
//
// Documented [Manual p.5-14]:
//   VCO A: Triangle 10 Vpp, Sawtooth 9 Vpp, Sine 10 Vpp; Coarse "9.5 octave
//     range 12hz-6khz"; Fine "1.75 octave range"; Expo attenuator and input
//     ("normalled to FM Bus. Bi-polar, 10V range"); Linear FM attenuator and
//     input ("AC coupled, normalled to FM Bus, 10V range"); 1V/Octave input;
//     core behaviour by a button and LEDs: standard, Lock (to VCO B), Sync
//     (hard sync to VCO B), LFO.
//   VCO B: Sine 10 Vpp, Square "9Vpp Asymmetrical" ("not AC coupled ... very
//     steep slopes and hard edges"), FINAL "Max 10Vpp"; same tuning, Expo and
//     Linear FM; External Lock input (weak, phase-reversed lock to a hard
//     edged signal).
//   FM bus: "hardwired for Sine wave in both directions"; the Index raises A
//     sine into B's Linear and Expo attenuators and B sine into A's; the jack
//     attenuators set each depth; near full Index, attenuators "beyond about
//     80 %" drive the bus lines into overdrive. Index CV: attenuverter, "+/-
//     4V" input.
//   Mod bus: source "hardwired for VCO A Sine wave", or EXT. SOURCE (+/-8 V)
//     when patched; Index sets its depth into the Shape (0-5 V input), Angle
//     (bipolar, "Range 8V") and Fold (0-8 V) CV inputs, which it is normalled
//     to; each attenuator sets the final depth.
//   Follow: VCO A follows VCO B's 1V/Octave input; less than full clockwise it
//     "lags further and further behind", at full counter clockwise it is
//     independent; CV input 0-5 V, the knob attenuates it when patched.
//   Shape: Sine (CCW), Spike (12:00), Glitched Triangle (CW), with "phase
//     reversal and amplitude modulation around 12:00"; slow and smooth.
//   Angle: "injects a signal into the Fold circuit at a node that results in
//     pushing or tilting the circuit to one side"; with a sine, asymmetrical
//     folding and "linear amplitude loss in some folds"; with Spike, a
//     "Phase Shifting and deep Pulse Width Modulation" effect.
//   Fold: VCA over the first 30 %, folding beyond (see Folder.hpp).
//   Strike: "Briefly opens the Fold circuit to 100%, 8 to 10V Gate or clock."
//   Beat frequency LED: "visual indication of phase difference between VCO A
//     and B"; it flashes more slowly as they near unison, octaves, fifths.
#pragma once
#include "Common.hpp"
#include "Folder.hpp"
#include "Vactrol.hpp"

#include <algorithm>
#include <cmath>

namespace dpo {

static constexpr int kOversample = 4;

// ---------------------------------------------------------------------------
// Tuning
// ---------------------------------------------------------------------------
/** C4 in Rack: 0 V. The coarse knobs are in octaves from it, so that at their
default (0) the module is in tune with the rest of the rack. */
static constexpr float kC4 = 261.6256f;
/** Coarse: 12 Hz to 6 kHz [Manual p.6, p.7]. The same line also says "9.5
octave range", but 12 Hz to 6 kHz is 9.0 octaves; the two frequencies are
followed. In octaves from C4: log2(12 / 261.63) and log2(6000 / 261.63). */
static constexpr float kCoarseMin = -4.44646f;
static constexpr float kCoarseMax = 4.51932f;
/** Fine: "1.75 octave range" [Manual p.6]: 0.875 octave each way. */
static constexpr float kFineOct = 0.875f;
/** LFO mode of VCO A: its range seven octaves lower (est.: the manual gives no
range; with this, Coarse at 9:00 as in its ANIMATED LEAD and WOBBLE BASS
patches gives about 0.4 Hz, full clockwise 47 Hz). */
static constexpr float kLfoShift = 7.f;
/** Expo inputs: 1 V per octave with the attenuator full (est.). */
static constexpr float kExpoOctPerVolt = 1.f;
/** Linear FM: the frequency swings by its own value for 5 V with the
attenuator full (est., as in this repository's 259). Not through zero: a
triangle core stalls rather than running backwards (est.). */
static constexpr float kLinVolts = 5.f;
/** Corner of the AC coupling of the Linear FM inputs (est.). */
static constexpr float kFmCoupling = 1.f;
/** The FM bus lines, after their attenuator, run linear up to 80 % of the
full sine and round off beyond: with Index full, attenuators "beyond about
80%" overdrive [Manual p.10] (est. of the curve). */
static constexpr float kBusKnee = 0.8f;
/** Lock: the "extremely-weak synchronization" of VCO A to VCO B [Manual
p.10]: at each cycle of B, A is set back to the start of its cycle only if it
is within this part of a cycle of it (est.). The same for X-LOCK of B, at the
half cycle ("phase reversed", p.11). */
static constexpr float kLockWindow = 0.04f;
static constexpr float kXLockWindow = 0.06f;

// ---------------------------------------------------------------------------
// Levels [Manual p.6, 7, 14]
// ---------------------------------------------------------------------------
static constexpr float kSineAmp = 5.f;       // 10 Vpp
static constexpr float kTriAmp = 5.f;        // 10 Vpp
static constexpr float kSawAmp = 4.5f;       // 9 Vpp
/** Square of B: 9 Vpp, asymmetrical, not AC coupled. The split is not given:
+6 / -3 V (est.). */
static constexpr float kSquareHigh = 6.f;
static constexpr float kSquareLow = -3.f;
/** VCO A's saw "derived from the Triangle core ... has a stronger fundamental
then is usually heard in a sawtooth shape" [Manual p.14]: modelled as a
triangle whose rise takes 85 % of the cycle (est.): its fundamental is
1.1 times that of a plain saw of the same peak, and its top falls faster. */
static constexpr float kSawRise = 0.85f;

// ---------------------------------------------------------------------------
// Timbre (est. throughout; see the header)
// ---------------------------------------------------------------------------
/** The Shape circuit is read as a vactrol crossfade between the core's sine
and its triangle inverted (est.). With the triangle scaled by pi^2 / 8 its
fundamental equals the sine's: at 12:00 the two fundamentals cancel and what
is left is the harmonics of the triangle's corners, a thin wave with a sharp
spike at each peak (the "Spike", "rich in higher ordered harmonics ...
something like the effect of high pass filtering"); passing 12:00 the
fundamental reverses ("phase reversal and amplitude modulation around the
12:00 range"); at full clockwise some sine is left on the inverted triangle
(the "Glitched Triangle"). */
static constexpr float kTriMatch = 1.2337006f;  // pi^2 / 8
static constexpr float kShapeSineEnd = 0.35f;   // sine left at full CW (est.)
/** Level of the shaped wave against Shape: each wave is brought to the same
peak, then lowered around 12:00 by this much (the documented amplitude dip;
depth est.). */
static constexpr float kShapeDip = 0.45f;
static constexpr float kShapeDipWidth = 0.12f;
/** Fold: the peak voltage of the shaped wave at the folder's cells against
Fold (0..1). Over the first 30 % a VCA from 0 to the first threshold
(0.6 V) [Manual p.13]; beyond, linearly up to 6.5 V at full, past the last
threshold (5.46 V) as on the 259 (est.). CV and Strike may push it to 1.2. */
static constexpr float kFoldVca = 0.3f;
static constexpr float kFoldMaxDrive = 6.5f;
static constexpr float kFoldMax = 1.2f;
/** Angle: an offset added to the shaped wave on its way into the folder
(est.: the "node" of the manual is taken as the folder's input, after the
Fold gain cell, so that a closed Fold passes nothing): at the ends of the knob
half the wave's peak, so one side of the wave reaches the thresholds sooner
(asymmetrical folding, "thresholds ... prematurely exceeded"). */
static constexpr float kAngleShift = 0.5f;
/** The folder's output to the FINAL jack: 1.5 V per volt of the summer, so
the unfolded sine at the first threshold (summer 3 V) leaves at 4.5 V peak,
and the largest folds (summer 3.33 V) at 5 V: "Max 10Vpp" (est. of the
gain). */
static constexpr float kFinalGain = 1.5f;
/** AC coupling of FINAL (est.: 5 Hz): the Angle offset and the Glitched
Triangle's asymmetry leave a DC that the output stage blocks. */
static constexpr float kFinalCoupling = 5.f;
/** STRIKE: the gate reaches the LED driver through a capacitor (est., as in
this repository's Optomix): a short push whatever the gate's length, so a
held gate does not hold the fold open. Time constant 5 ms; the cell is
driven fully lit while the push is above 4 V (est.). */
static constexpr float kStrikeTau = 5e-3f;
static constexpr float kStrikeFull = 4.f;
/** FOLLOW: the lag of VCO A behind VCO B's 1V/Octave input. Its law is not
published; here 1 ms at full clockwise to 10 s at the bottom, exponentially
(four decades over the travel), and the follow path fades out over the last
3 % of the travel so that full counter clockwise is independent (est.). */
static constexpr float kFollowTauMin = 1e-3f;
static constexpr float kFollowDecades = 4.f;
static constexpr float kFollowFade = 0.03f;

/** Linear up to the knee, then rounding off towards 1 (the bus lines). */
inline float busClip(float x) {
	float a = std::fabs(x);
	if (a <= kBusKnee)
		return x;
	float y = kBusKnee + (1.f - kBusKnee) * std::tanh((a - kBusKnee) / (1.f - kBusKnee));
	return x < 0.f ? -y : y;
}

/** Triangle of the core, aligned with sin(2 pi p): 0 at p = 0, +1 at 1/4. */
inline float coreTriangle(float p) {
	if (p < 0.25f)
		return 4.f * p;
	if (p < 0.75f)
		return 2.f - 4.f * p;
	return 4.f * p - 4.f;
}

/** Peak voltage at the folder's cells for Fold `f` (0..kFoldMax). */
inline float foldDrive(float f) {
	f = clampf(f, 0.f, kFoldMax);
	if (f <= kFoldVca)
		return kFoldThreshold * f / kFoldVca;
	return kFoldThreshold + (kFoldMaxDrive - kFoldThreshold) * (f - kFoldVca) / (1.f - kFoldVca);
}

/** The crossfade weights of Shape `s` (0..1): sine weight and inverted
triangle weight, the latter scaled so that both fundamentals cancel at 0.5. */
inline void shapeWeights(float s, float& ws, float& wt) {
	s = clampf(s, 0.f, 1.f);
	ws = 1.f - (1.f - kShapeSineEnd) * s;
	// at s = 0.5: wt * kTriMatch * (8 / pi^2) = ws  ->  wt = ws(0.5)
	float half = 1.f - (1.f - kShapeSineEnd) * 0.5f;
	wt = 2.f * half * s;
}

/** The normalising gain of each Shape setting: the inverse of the crossfaded
wave's peak, times the level dip around 12:00. Computed once. */
struct ShapeTable {
	static constexpr int kSize = 256;
	float gain[kSize + 2];

	ShapeTable() {
		for (int i = 0; i < kSize + 2; i++) {
			float s = std::min(1.f, (float) i / kSize);
			float ws, wt;
			shapeWeights(s, ws, wt);
			float pk = 0.f;
			for (int j = 0; j < 4096; j++) {
				float p = (j + 0.5f) / 4096.f;
				float x = ws * std::sin(2.f * kPi * p) - wt * kTriMatch * coreTriangle(p);
				pk = std::max(pk, std::fabs(x));
			}
			float d = (s - 0.5f) / kShapeDipWidth;
			float level = 1.f - kShapeDip * std::exp(-d * d);
			gain[i] = level / std::max(pk, 1e-4f);
		}
	}
	static const ShapeTable& get() {
		static const ShapeTable t;
		return t;
	}
	float lookup(float s) const {
		float f = clampf(s, 0.f, 1.f) * kSize;
		int i = std::min((int) f, kSize - 1);
		f -= i;
		return gain[i] + f * (gain[i + 1] - gain[i]);
	}
};

// ---------------------------------------------------------------------------
// The engine, one polyphony channel
// ---------------------------------------------------------------------------

enum Mode { MODE_STANDARD, MODE_LOCK, MODE_SYNC, MODE_LFO };

/** The panel, in the engine's units. */
struct Params {
	// VCO A
	float aCoarse = 0.f;     // octaves from C4
	float aFine = 0.f;       // octaves
	int aMode = MODE_STANDARD;
	float aExpo = 0.f;       // 0..1
	float aLin = 0.f;        // 0..1
	// VCO B
	float bCoarse = 0.f;
	float bFine = 0.f;
	float bExpo = 0.f;
	float bLin = 0.f;
	// Interaction
	float follow = 0.f;      // 0..1
	float fmIndex = 0.f;     // 0..1
	float fmIndexCv = 0.f;   // -1..1
	// Timbre and Mod bus
	float shape = 0.f;       // 0..1
	float shapeCv = 0.f;     // 0..1
	float angle = 0.f;       // -1..1
	float angleCv = 0.f;     // 0..1
	float fold = 0.f;        // 0..1
	float foldCv = 0.f;      // 0..1
	float modIndex = 0.f;    // 0..1
	float modIndexCv = 0.f;  // -1..1
	// The strip
	bool phaseReset = false;
	float speed = 1.f;       // vactrol speed, x0.25..x2
};

/** One polyphony channel of every jack. A normalled jack says if it is
patched. */
struct Inputs {
	float aExpo = 0.f, aVoct = 0.f, aLin = 0.f;
	bool aExpoPatched = false, aLinPatched = false;
	float bExpo = 0.f, bVoct = 0.f, bLin = 0.f;
	bool bExpoPatched = false, bLinPatched = false;
	float xlock = 0.f;
	bool xlockPatched = false;
	float follow = 0.f;
	bool followPatched = false;
	float fmIndexCv = 0.f;
	float shapeCv = 0.f, angleCv = 0.f, foldCv = 0.f;
	bool shapePatched = false, anglePatched = false, foldPatched = false;
	float extSrc = 0.f;
	bool extSrcPatched = false;
	float modIndexCv = 0.f;
	float strike = 0.f;
};

struct Outputs {
	float aTri = 0.f, aSaw = 0.f, aSine = 0.f;
	float bSine = 0.f, bSquare = 0.f, final = 0.f;
	// Lights, 0..1
	float fmLight = 0.f, modLight = 0.f, beatLight = 0.f;
};

struct Engine {
	float sampleRate = 48000.f;
	float osRate = 48000.f * kOversample;
	double dt = 1.0 / 48000.0;

	// Oscillators: phase 0..1, the sine of the last step (for the buses)
	float phA = 0.f, phB = 0.f;
	float sineA = 0.f, sineB = 0.f;
	// Follow lag (volts of B's 1V/Oct, as seen by A)
	float followV = 0.f;
	bool followStarted = false;
	// AC coupling of the Linear FM jacks
	double linZA = 0.0, linZB = 0.0, linCoef = 0.0;
	// Vactrols
	// Both FM directions have the same initial state, index and speed.
	VactrolCell vacFmAB, vacMod, vacShape, vacStrike;
	float followAt = -1.f, followCoef = 0.f;
	bool vacStarted = false;
	// Strike: coupling capacitor, gate edge
	float strikeLp = 0.f, strikeCoef = 0.f;
	Trigger strikeTrig, xlockTrig;
	// Hand-moved controls are smoothed (they step at the GUI rate)
	float sFold = 0.f, sAngle = 0.f, smoothCoef = 1.f;
	bool smoothStarted = false;
	// Timbre
	Folder folder;
	float finalDc = 0.f, dcCoef = 0.f;
	// Beat LED
	float beat = 0.f, beatCoef = 0.f;
	Decimator<kOversample> decTri, decSaw, decSineA, decSineB, decSquare, decFinal;
	/** Which outputs are listened to (bits in the order of Outputs: A tri,
	saw, sine, B sine, square, FINAL); the others skip their decimator. The
	module sets it from its cables; everything else leaves all six. */
	unsigned used = 0x3F;

	Engine() {
		ShapeTable::get();
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		followAt = -1.f;
		sampleRate = clampf(sr, 8000.f, 768000.f);
		osRate = sampleRate * kOversample;
		dt = 1.0 / sampleRate;
		linCoef = 1.0 - std::exp(-2.0 * kPi * kFmCoupling / sampleRate);
		strikeCoef = 1.f - std::exp(-1.f / (kStrikeTau * sampleRate));
		smoothCoef = 1.f - std::exp(-1.f / (0.004f * sampleRate));
		// FINAL's coupling runs at the oversampled rate, before the decimator,
		// so that PHASE RESET restarts it exactly.
		dcCoef = 1.f - std::exp(-2.f * kPi * kFinalCoupling / osRate);
		beatCoef = 1.f - std::exp(-1.f / (0.015f * sampleRate));
	}

	void reset() {
		phA = phB = 0.f;
		sineA = sineB = 0.f;
		followV = 0.f;
		followStarted = false;
		linZA = linZB = 0.0;
		vacFmAB.reset();
		vacMod.reset();
		vacShape.reset();
		vacStrike.reset();
		vacStarted = false;
		strikeLp = 0.f;
		strikeTrig = Trigger();
		xlockTrig = Trigger();
		smoothStarted = false;
		folder.reset();
		finalDc = 0.f;
		beat = 0.f;
		decTri.reset();
		decSaw.reset();
		decSineA.reset();
		decSineB.reset();
		decSquare.reset();
		decFinal.reset();
	}

	/** PHASE RESET (strip): what makes two struck notes differ, restarted at
	the STRIKE edge: both oscillators, the Strike cell and its coupling, the
	folder's memory and the output coupling. The decimators keep their last
	12 host samples (the previous note's tail fades through them). */
	void noteReset(float bVoct) {
		phA = phB = 0.f;
		sineA = sineB = 0.f;
		vacStrike.reset();
		strikeLp = 0.f;
		folder.reset();
		finalDc = 0.f;
		followV = bVoct;
	}

	void process(const Params& p, const Inputs& in, Outputs& out, bool foldA = false) {
		const float strikeV = sanitize(in.strike);
		const float bVoct = sanitize(in.bVoct);
		bool struck = strikeTrig.process(strikeV);
		if (struck && p.phaseReset)
			noteReset(bVoct);

		// --- Hand controls that act at audio rate: smoothed ---
		if (!smoothStarted) {
			sFold = p.fold;
			sAngle = p.angle;
			smoothStarted = true;
		}
		sFold += smoothCoef * (p.fold - sFold);
		sAngle += smoothCoef * (p.angle - sAngle);

		// --- Vactrols: FM index, Mod index ---
		const double speed = clampf(p.speed, 0.25f, 4.f);
		float fmIdx = clampf(p.fmIndex + clampf(p.fmIndexCv, -1.f, 1.f) * sanitize(in.fmIndexCv) / 4.f, 0.f, 1.f);
		float modIdx = clampf(p.modIndex + clampf(p.modIndexCv, -1.f, 1.f) * sanitize(in.modIndexCv) / 4.f, 0.f, 1.f);
		if (!vacStarted) {
			vacFmAB.settle(fmIdx);
			vacMod.settle(modIdx);
			vacShape.settle(p.shape);
			vacStarted = true;
		}
		vacFmAB.step(fmIdx, dt, speed);
		vacMod.step(modIdx, dt, speed);
		const float gFmAB = vacFmAB.gain(), gFmBA = gFmAB, gMod = vacMod.gain();

		// --- Mod bus (host-rate value for the slow Shape cell) ---
		const bool ext = in.extSrcPatched;
		const float extV = sanitize(in.extSrc);
		float busNow = (ext ? extV : kSineAmp * sineA) * gMod;
		float shapeT = p.shape + clampf(p.shapeCv, 0.f, 1.f) * (in.shapePatched ? sanitize(in.shapeCv) : busNow) / 5.f;
		vacShape.step(clampf(shapeT, 0.f, 1.f), dt, speed);
		const float shape = vacShape.gain();
		float ws, wt;
		shapeWeights(shape, ws, wt);
		const float shapeGain = ShapeTable::get().lookup(shape);

		// --- Strike: the gate's edge through a capacitor lights the cell ---
		strikeLp += strikeCoef * (strikeV - strikeLp);
		float kick = std::max(strikeV - strikeLp, 0.f);
		vacStrike.step(clampf(kick / kStrikeFull, 0.f, 1.f), dt, speed);
		const float gStrike = vacStrike.gain();

		// --- Pitch ---
		float followAmt = clampf(p.follow, 0.f, 1.f);
		if (in.followPatched)
			followAmt *= clampf(sanitize(in.follow) / 5.f, 0.f, 1.f);
		if (!followStarted) {
			followV = bVoct;
			followStarted = true;
		}
		if (followAmt != followAt) {
			followAt = followAmt;
			float tau = kFollowTauMin * std::pow(10.f, kFollowDecades * (1.f - followAmt));
			followCoef = 1.f - std::exp(-(float) dt / tau);
		}
		followV += (bVoct - followV) * followCoef;
		float followW = clampf(followAmt / kFollowFade, 0.f, 1.f);
		float octA = p.aCoarse + p.aFine + sanitize(in.aVoct) + followW * followV;
		if (p.aMode == MODE_LFO)
			octA -= kLfoShift;
		float octB = p.bCoarse + p.bFine + bVoct;
		// Expo jacks when patched (host rate; the bus lines are per step)
		float aExpoJack = in.aExpoPatched ? clampf(p.aExpo, 0.f, 1.f) * sanitize(in.aExpo) * kExpoOctPerVolt : 0.f;
		float bExpoJack = in.bExpoPatched ? clampf(p.bExpo, 0.f, 1.f) * sanitize(in.bExpo) * kExpoOctPerVolt : 0.f;
		const float baseA = kC4 * std::exp2(clampf(octA + aExpoJack, -16.f, 10.f));
		const float baseB = kC4 * std::exp2(clampf(octB + bExpoJack, -16.f, 10.f));
		// Linear jacks: AC coupled
		float linJackA = 0.f, linJackB = 0.f;
		if (in.aLinPatched) {
			double v = sanitize(in.aLin);
			linZA += linCoef * (v - linZA);
			linJackA = clampf(p.aLin, 0.f, 1.f) * (float) (v - linZA) / kLinVolts;
		}
		if (in.bLinPatched) {
			double v = sanitize(in.bLin);
			linZB += linCoef * (v - linZB);
			linJackB = clampf(p.bLin, 0.f, 1.f) * (float) (v - linZB) / kLinVolts;
		}

		// --- X-LOCK edge ---
		bool xlockEdge = in.xlockPatched && xlockTrig.process(sanitize(in.xlock), 1.f, 0.3f);

		const float invOs = 1.f / osRate;
		const float aExpoA = clampf(p.aExpo, 0.f, 1.f), aLinA = clampf(p.aLin, 0.f, 1.f);
		const float bExpoA = clampf(p.bExpo, 0.f, 1.f), bLinA = clampf(p.bLin, 0.f, 1.f);
		const float foldAtt = clampf(p.foldCv, 0.f, 1.f), angleAtt = clampf(p.angleCv, 0.f, 1.f);
		const float foldJack = in.foldPatched ? sanitize(in.foldCv) : 0.f;
		const float angleJack = in.anglePatched ? sanitize(in.angleCv) : 0.f;
		bool sqA = false;
		for (int k = 0; k < kOversample; k++) {
			// FM bus lines from the last step's sines
			float fA = baseA, fB = baseB;
			{
				// B's inputs hear A's sine; A's hear B's sine.
				float expoB = in.bExpoPatched ? 0.f : kSineAmp * busClip(bExpoA * gFmAB * sineA) * kExpoOctPerVolt;
				float linB = in.bLinPatched ? linJackB : busClip(bLinA * gFmAB * sineA) * kSineAmp / kLinVolts;
				float expoA = in.aExpoPatched ? 0.f : kSineAmp * busClip(aExpoA * gFmBA * sineB) * kExpoOctPerVolt;
				float linA = in.aLinPatched ? linJackA : busClip(aLinA * gFmBA * sineB) * kSineAmp / kLinVolts;
				if (expoB != 0.f)
					fB *= std::exp2(expoB);
				if (expoA != 0.f)
					fA *= std::exp2(expoA);
				fB *= std::max(1.f + linB, 0.f);
				fA *= std::max(1.f + linA, 0.f);
			}
			const float dtB = clampf(fB * invOs, 0.f, 0.45f);
			const float dtA = clampf(fA * invOs, 0.f, 0.45f);

			// VCO B
			phB += dtB;
			bool wrapB = false;
			float sinceWrap = 0.f;  // part of this step after B's wrap
			if (phB >= 1.f) {
				phB -= 1.f;
				wrapB = true;
				sinceWrap = dtB > 0.f ? phB / dtB : 0.f;
			}
			if (k == 0 && xlockEdge) {
				float d = phB - 0.5f;
				if (std::fabs(d) < kXLockWindow)
					phB = 0.5f;
			}
			// VCO A
			phA += dtA;
			if (phA >= 1.f)
				phA -= 1.f;
			if (wrapB) {
				if (p.aMode == MODE_SYNC)
					phA = sinceWrap * dtA;
				else if (p.aMode == MODE_LOCK && (phA < kLockWindow || phA > 1.f - kLockWindow))
					phA = sinceWrap * dtA;
			}

			// Waveforms (unit)
			float sA = std::sin(2.f * kPi * phA);
			float sB = std::sin(2.f * kPi * phB);
			float triA = coreTriangle(phA);
			float triB = coreTriangle(phB);
			float sawA = phA < kSawRise ? -1.f + 2.f * phA / kSawRise : 1.f - 2.f * (phA - kSawRise) / (1.f - kSawRise);
			float sq = phB < 0.5f ? 1.f : -1.f;
			sq += polyBlep(phB, dtB);
			float h2 = phB + 0.5f;
			if (h2 >= 1.f)
				h2 -= 1.f;
			sq -= polyBlep(h2, dtB);
			sineA = sA;
			sineB = sB;
			sqA = phA < 0.5f;

			// Mod bus at this step (Fold and Angle are fast)
			float bus = (ext ? extV : kSineAmp * sA) * gMod;
			float fold = sFold + foldAtt * (in.foldPatched ? foldJack : bus) / 8.f;
			fold = clampf(fold, 0.f, kFoldMax);
			if (fold < 1.f)
				fold += (1.f - fold) * gStrike;
			float angle = sAngle + angleAtt * (in.anglePatched ? angleJack : bus) / 4.f;
			angle = clampf(angle, -1.5f, 1.5f);

			// Shape, Angle, Fold
			// RACINE patches B into A and listens to the folded carrier A.
			float x = (ws * (foldA ? sA : sB) - wt * kTriMatch * (foldA ? triA : triB)) * shapeGain;
			float v = foldDrive(fold) * (x + kAngleShift * angle);
			float y = kFinalGain * folder.step(v);
			finalDc += dcCoef * (y - finalDc);
			y -= finalDc;

			if (used & 1)
				decTri.push(kTriAmp * triA);
			if (used & 2)
				decSaw.push(kSawAmp * sawA);
			if (used & 4)
				decSineA.push(kSineAmp * sA);
			if (used & 8)
				decSineB.push(kSineAmp * sB);
			if (used & 16)
				decSquare.push(0.5f * (kSquareHigh + kSquareLow) + 0.5f * (kSquareHigh - kSquareLow) * sq);
			if (used & 32)
				decFinal.push(y);
		}

		out.aTri = (used & 1) ? decTri.read() : 0.f;
		out.aSaw = (used & 2) ? decSaw.read() : 0.f;
		out.aSine = (used & 4) ? decSineA.read() : 0.f;
		out.bSine = (used & 8) ? decSineB.read() : 0.f;
		out.bSquare = (used & 16) ? decSquare.read() : 0.f;
		out.final = (used & 32) ? clampf(decFinal.read(), -11.f, 11.f) : 0.f;

		out.fmLight = gFmAB;
		out.modLight = gMod;
		// Beat LED: the two cores' squares compared, averaged over 15 ms (est.)
		bool sqB = phB < 0.5f;
		beat += beatCoef * ((sqA == sqB ? 1.f : 0.f) - beat);
		out.beatLight = beat;
	}
};

}  // namespace dpo
