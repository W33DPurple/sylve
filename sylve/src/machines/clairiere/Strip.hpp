#pragma once
// CLAIRIÈRE — the channel strip of Push Core's console (the fader wall on
// the Volume button): what each of Core's eight channels goes through before
// its fader, built from the engines of the STUDIOFX replica (copied without
// change under ../studiofx/, `make machines-check`), and an isolator on ORAGE's
// filters.
// Pure C++17, no Rack (tests/test_clairiere.cpp).
//
//   DRIVE   the amplifier of the Program EQ 1A (its network at OUT: flat), the
//           channel pushed up to +9 dB into it and brought back down by as
//           much: the peaks round off on its ceiling, the level stays.
//   EQ      three bands, as on a DJ mixer: LO / MID / HI. Left of the middle
//           the band is taken away by the isolator (two Linkwitz-Riley
//           crossovers of 24 dB an octave, 250 Hz and 2.5 kHz), down to
//           nothing at the far left (KILL); a kill pad takes the band away
//           whatever the encoder says. The three bands add up to the input
//           through two all-passes, as on a DJ mixer: a kill is a real kill.
//           Right of the middle the band is pushed by the API 550B, in its
//           own steps: +2, +4, +6, +9, +12 dB (LO a shelf at 100 Hz, MID a
//           bell at 1 kHz, HI a shelf at 10 kHz).
//   FILTER  the Cut Filter 9067B as a DJ filter on one encoder: left of the
//           middle its low-pass (10 kHz down to 250 Hz), right its high-pass
//           (70 Hz up to 7.5 kHz), ten steps each way (it is a stepped unit:
//           each step crossfades in 5 ms), OFF in the middle.
//   COMP    the Leveler 2A on one knob: PEAK REDUCTION, with a make-up gain
//           that follows it.
//   DUCK    the channel dips under the kick FORÊT publishes on the
//           side-chain bus (core/Sidechain.hpp), no cable.
//
// Every stage at its neutral setting is skipped: not run at all, the sample
// goes through untouched (a console at rest sounds as before, sample for
// sample, and costs nothing). A stage that leaves or reaches its neutral
// crossfades with the dry signal over kFadeSeconds. The 550B, the 9067B and
// the 1A run oversampled: a channel with one of them in is late by their
// latency (63, 38 and 38.5 samples), the other channels are not.
//
// (2026-11-05, sound batch, core/Dyn.hpp)
//   - the latencies are compensated (Strips): while one of those three
//     stages is in on any channel, every stage of every channel that is not
//     in is replaced by a plain delay of its latency, and the dry side of a
//     stage fading is delayed as its wet: all eight channels stay aligned
//     (no comb between two channels that carry the same sound, nor during a
//     fade). The console as a whole is then late by their sum (about 140
//     samples, 3 ms at 48 kHz); it comes in and goes out with a 10 ms fade.
//     A console at rest is not delayed at all, as before.
//   - COMP has its detail: RATIO's first position, "2A", is the Leveler as
//     before (the default); the others are core::dyn::Glue (threshold,
//     ratio, attack, release or AUTO, knee, side-chain high-pass, make-up,
//     mix). In GLUE, the COMP encoder is the macro: it sets the threshold
//     and the make-up.
//   - DUCK is core::dyn::Duck: its source (FORET's kick or another channel's
//     audio), attack, hold, release and curve; the defaults are the old ones
//     (1 ms, 20 ms, linear).
//   - GATE (new, off by default) is core::dyn::Gate, after the filter.
//   - COLOR (Core's master page, off by default): every channel through a
//     light console saturation (core::dyn::Sat, ADAA), the same on all.
#include "../../core/Dyn.hpp"
#include "../orage/Fx.hpp"
#include "../studiofx/CutFilter.hpp"
#include "../studiofx/Equalizer550.hpp"
#include "../studiofx/Leveler.hpp"
#include "../studiofx/ProgramEQ.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace clairiere {

// (2026-11-20, volume2) Sixteen channels (were eight): 9-16 for the machines
// heard without a cable beyond the eighth.
constexpr int kChannels = 16;
enum Band { LO, MID, HI, kBands };

constexpr float kFadeSeconds = 0.01f;
constexpr float kLowCrossHz = 250.f;
constexpr float kHighCrossHz = 2500.f;
constexpr float kDriveDb = 9.f;        // the most DRIVE pushes into the 1A
constexpr float kCompMakeupDb = 13.f;  // the make-up of COMP at its top (tests: levels)

// (2026-11-05) The lists of the detail.
constexpr int kRatios = 8;  // COMP+ RATIO: 0 = the 2A (as before)
constexpr float kRatioList[kRatios] = {0.f, 1.5f, 2.f, 3.f, 4.f, 6.f, 10.f, 20.f};
constexpr int kScHps = 8;   // the side-chain high-pass, Hz (0 = off)
constexpr float kScHpList[kScHps] = {0.f, 40.f, 60.f, 90.f, 120.f, 150.f, 200.f, 300.f};
constexpr float kAutoRelease = 1600.f;  // RELEASE at its top = AUTO
// FORET's kick, then channels 1-8, then (2026-11-12) HIT: the hits of the bus
// (core::SidechainHit), the dip with DUCK+'s own release (shorter than the
// kick's envelope if it likes).
// (2026-11-20, volume2) HIT keeps its number (9, saved in the patches); the
// channels 9-16 come after it: 10..17.
constexpr int kDuckHit = 9;
constexpr int kDuckSources = 2 + kChannels;
/// The channel (0..15) a DUCK+ SOURCE listens to, -1 = the kick or HIT.
inline int duckSourceChannel(int src) {
	if (src >= 1 && src <= 8)
		return src - 1;
	if (src >= 10 && src < kDuckSources)
		return src - 2;
	return -1;
}
// (2026-11-12) DUCK+ BAND: the whole channel, or under 250 Hz only (the
// isolator's low crossover): the bass dips, the rest of the sound stays.
enum DuckBand : uint8_t { DBAND_FULL, DBAND_LOW, kDuckBands };
constexpr const char* kDuckBandNames[kDuckBands] = {"FULL", "LOW"};
// (2026-11-12) DUCK+ SHAPE: USER (the four settings as turned), or a shape
// that writes ATTACK, HOLD, RELEASE and CURVE (turning one of them again = USER).
enum DuckShape : uint8_t { DSHAPE_USER, DSHAPE_SOFT, DSHAPE_HOUSE, DSHAPE_PSY, kDuckShapes };
constexpr const char* kDuckShapeNames[kDuckShapes] = {"USER", "SOFT", "HOUSE", "PSY"};
struct DuckShapeSet {
	float attack, hold, release, curve;
};
constexpr DuckShapeSet kDuckShapeList[kDuckShapes] = {{1.f, 0.f, 20.f, 0.f},     // (USER: unused)
                                                      {8.f, 0.f, 260.f, 0.f},    // SOFT: a slow breath
                                                      {2.f, 20.f, 170.f, 0.4f},  // HOUSE: the classic pump
                                                      {0.3f, 0.f, 70.f, 0.7f}};  // PSY: tight, out of the way of the next kick

/// One channel's settings. Every value at 0 (and no kill) is neutral.
struct Settings {
	float eq[kBands] = {0.f, 0.f, 0.f};  // -1 gone .. 0 flat .. +1 = +12 dB
	bool kill[kBands] = {false, false, false};
	float filter = 0.f;                  // -1 LP 250 Hz .. 0 OFF .. +1 HP 7.5 kHz
	float comp = 0.f;                    // 0..1
	float duck = 0.f;                    // 0..1
	float drive = 0.f;                   // 0..1
	// (2026-11-05) the detail: COMP+ (RATIO 0 = the 2A, as before)...
	float cRatio = 0.f, cThresh = -18.f, cAttack = 10.f, cRelease = 150.f, cKnee = 6.f, cScHp = 0.f,
	      cMakeup = 0.f, cMix = 1.f;
	// ... DUCK+ (the old law: 1 ms down, 20 ms back, linear) ...
	float dSource = 0.f, dAttack = 1.f, dHold = 0.f, dRelease = 20.f, dCurve = 0.f;
	// ... GATE (THRESH at -80 = off).
	float gThresh = core::dyn::kGateOffDb, gAttack = 0.5f, gHold = 30.f, gRelease = 120.f, gRange = -80.f;
	// (2026-11-12) DUCK+ BAND and SHAPE (FULL, USER: as before).
	float dBand = 0.f, dShape = 0.f;
	// (2026-11-19, REANALYSE4 console) WIDTH (LVL/PAN 3/3): -1 mono .. 0 as it
	// comes .. +1 the sides twice as loud. Core applies it after the strip
	// (clairiere::widen), so it is not a stage of the strip (neutral() ignores it).
	float width = 0.f;
	bool duckLow() const { return dBand >= 0.5f; }

	bool neutral() const {
		for (int b = 0; b < kBands; b++)
			if (eq[b] != 0.f || kill[b])
				return false;
		return filter == 0.f && comp == 0.f && duck == 0.f && drive == 0.f && !gateSet().on();
	}
	bool glue() const { return cRatio >= 0.5f; }
	core::dyn::GlueSet glueSet() const {
		core::dyn::GlueSet g;
		int i = static_cast<int>(std::lround(cRatio));
		g.ratio = kRatioList[i < 1 ? 1 : (i >= kRatios ? kRatios - 1 : i)];
		g.thresholdDb = cThresh;
		g.attackMs = cAttack;
		g.autoRelease = cRelease >= kAutoRelease - 0.5f ? 1.f : 0.f;
		g.releaseMs = cRelease;
		g.kneeDb = cKnee;
		int h = static_cast<int>(std::lround(cScHp));
		g.scHpHz = kScHpList[h < 0 ? 0 : (h >= kScHps ? kScHps - 1 : h)];
		g.makeupDb = cMakeup;
		g.mix = cMix;
		return g;
	}
	/// (2026-11-17, crash test) DUCK's knob as decibels: 0.25 -2.7 dB (as
	/// before), 0.5 -8, 0.75 -15, 1 -24 dB at the kick. It was the depth as it
	/// is (0.75 -12 dB, 1 a hole of -80 dB): all of its travel was in its last
	/// quarter, and a machine ducking as well (RACINE, "+M") made a hole.
	static float duckDepthOf(float knob) {
		if (!(knob > 0.f))
			return 0.f;
		float k = knob > 1.f ? 1.f : knob;
		return 1.f - std::pow(10.f, -1.2f * std::pow(k, 1.58f));
	}
	core::dyn::DuckSet duckSet() const {
		core::dyn::DuckSet d;
		d.depth = duckDepthOf(duck);
		d.attackMs = dAttack;
		d.holdMs = dHold;
		d.releaseMs = dRelease;
		d.curve = dCurve;
		d.source = dSource;
		return d;
	}
	core::dyn::GateSet gateSet() const {
		core::dyn::GateSet g;
		g.thresholdDb = gThresh;
		g.attackMs = gAttack;
		g.holdMs = gHold;
		g.releaseMs = gRelease;
		g.rangeDb = gRange;
		return g;
	}
};

/// The GLUE macro (the COMP encoder in GLUE): the threshold from -2 dB down
/// to -32 dB, a make-up of about half of what it takes.
inline void glueMacro(Settings& s) {
	float a = s.comp < 0.f ? 0.f : (s.comp > 1.f ? 1.f : s.comp);
	s.cThresh = -2.f - 30.f * a;
	float r = s.glueSet().ratio;
	s.cMakeup = 0.5f * (-s.cThresh) * (1.f - 1.f / r) * a;
}

/// (2026-11-05) Core's master bus (the page MASTER): a glue of the SSL kind,
/// a soft saturation of the sum, the console's colour. GLUE at 0 = off, SAT
/// at 0 = off, COLOR 0 = off: the master as before.
constexpr int kBusRatios = 4;
constexpr float kBusRatioList[kBusRatios] = {1.5f, 2.f, 4.f, 10.f};
constexpr int kBusAttacks = 6;
constexpr float kBusAttackList[kBusAttacks] = {0.1f, 0.3f, 1.f, 3.f, 10.f, 30.f};
constexpr int kBusReleases = 5;  // the last = AUTO
constexpr float kBusReleaseList[kBusReleases] = {100.f, 300.f, 600.f, 1200.f, kAutoRelease};
constexpr int kBusScHps = 4;
constexpr float kBusScHpList[kBusScHps] = {0.f, 60.f, 90.f, 150.f};
enum Color : uint8_t { COLOR_OFF, COLOR_SSL, COLOR_NEVE, COLOR_TUBE, kColors };
constexpr const char* kColorNames[kColors] = {"OFF", "SSL", "NEVE", "TUBE"};
/// Each colour: the drive into the saturation (volts to tanh), its offset.
constexpr float kColorDrive[kColors] = {0.f, 0.05f, 0.075f, 0.11f};
constexpr float kColorBias[kColors] = {0.f, 0.01f, 0.05f, 0.12f};

struct MasterSet {
	float glue = 0.f;      // dry / wet of the glue, 0 = off
	float thresh = -10.f;  // dB
	float ratio = 1.f;     // index kBusRatioList (2:1)
	float attack = 4.f;    // index kBusAttackList (10 ms)
	float release = 4.f;   // index kBusReleaseList (AUTO)
	float scHp = 2.f;      // index kBusScHpList (90 Hz)
	float sat = 0.f;       // 0 = off .. 1
	float color = 0.f;     // Color
	int colorIndex() const {
		int c = static_cast<int>(std::lround(color));
		return c < 0 ? 0 : (c >= kColors ? kColors - 1 : c);
	}
	core::dyn::GlueSet glueSet() const {
		auto at = [](float v, int n) {
			int i = static_cast<int>(std::lround(v));
			return i < 0 ? 0 : (i >= n ? n - 1 : i);
		};
		core::dyn::GlueSet g;
		g.thresholdDb = thresh;
		g.ratio = kBusRatioList[at(ratio, kBusRatios)];
		g.attackMs = kBusAttackList[at(attack, kBusAttacks)];
		float rel = kBusReleaseList[at(release, kBusReleases)];
		g.autoRelease = rel >= kAutoRelease ? 1.f : 0.f;
		g.releaseMs = rel >= kAutoRelease ? 300.f : rel;
		g.kneeDb = 6.f;
		g.scHpHz = kBusScHpList[at(scHp, kBusScHps)];
		// Make-up: half of what the curve takes 6 dB over the threshold.
		g.makeupDb = 0.5f * -core::dyn::glueCurve(g, thresh + 6.f);
		g.mix = glue < 0.f ? 0.f : (glue > 1.f ? 1.f : glue);
		return g;
	}
};

/// A plain delay of a few samples (the compensation of a stage's latency).
struct Delay {
	static constexpr int kSize = 256;
	float b[2][kSize] = {};
	int w = 0, n = 0;
	void set(int samples) { n = samples < 0 ? 0 : (samples >= kSize ? kSize - 1 : samples); }
	void process(float& l, float& r) {
		b[0][w] = l;
		b[1][w] = r;
		int rd = (w - n) & (kSize - 1);
		l = b[0][rd];
		r = b[1][rd];
		w = (w + 1) & (kSize - 1);
	}
	void reset() {
		for (auto& c : b)
			for (float& x : c)
				x = 0.f;
	}
};

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

// --- the laws of the encoders ---------------------------------------------------
/// What the isolator leaves of a band, 0..1: left of the middle the square of
/// the travel left (-12 dB at half way, nothing at the end).
inline float cutGain(float v, bool kill) {
	if (kill)
		return 0.f;
	if (v >= 0.f)
		return 1.f;
	float g = 1.f + clampf(v, -1.f, 0.f);
	return g * g;
}
/// The step of the 550B's boost switch (api550::kGainDb), kFlatStep = 0 dB.
inline int boostStep(float v) {
	if (!(v > 0.f))
		return api550::kFlatStep;
	int n = static_cast<int>(std::ceil(clampf(v, 0.f, 1.f) * 5.f - 1e-4f));
	return api550::kFlatStep + std::min(std::max(n, 1), 5);
}
/// The 9067B's switches for the bipolar FILTER: the HI CUT position (0..9,
/// kHiOff = out) and the LO CUT one (1..10, kLoOff = out).
inline int filterHi(float v) {
	if (!(v < 0.f))
		return cf9067::kHiOff;
	int n = static_cast<int>(std::ceil(clampf(-v, 0.f, 1.f) * 10.f - 1e-4f));
	return cf9067::kSteps - std::min(std::max(n, 1), cf9067::kSteps);
}
inline int filterLo(float v) {
	if (!(v > 0.f))
		return cf9067::kLoOff;
	int n = static_cast<int>(std::ceil(clampf(v, 0.f, 1.f) * 10.f - 1e-4f));
	return std::min(std::max(n, 1), cf9067::kSteps);
}
/// The GAIN knob of the 2A for a gain ratio (its law: 100 * audio taper).
inline float levelerKnob(float ratio) {
	return std::log(1.f + 0.8f * ratio) / std::log(81.f);
}

/// The make-up of COMP, in dB: about three quarters of what the 2A takes from
/// a signal at the nominal level (5 V peak) at that setting (16.5 dB at the
/// top), so that turning COMP up evens the channel out without emptying it.
inline float compMakeupDb(float a) {
	a = clampf(a, 0.f, 1.f);
	return kCompMakeupDb * std::pow(a, 1.7f);
}

/// The three bands of the EQ. LOW = the Linkwitz-Riley low-pass at `lo`; the
/// rest split at `hi` into MID and HIGH; LOW also goes through the low-pass
/// and the high-pass of the second crossover, summed: their all-pass. So
/// LOW + MID + HIGH is the input through the two all-passes (LR4: LP + HP of
/// a crossover is an all-pass), and a band at 0 is gone. ORAGE's KILL LO /
/// MID / HI use this isolator too.
struct Isolator {
	static constexpr int kSvfs = 12;
	// lo LP x2, lo HP x2, hi LP x2, hi HP x2 (on the rest), hi LP x2, hi HP x2 (on LOW)
	orage::Svf f[2][kSvfs];
	void set(float loHz, float hiHz, float sr) {
		for (int c = 0; c < 2; c++)
			for (int i = 0; i < kSvfs; i++)
				f[c][i].set(i < 4 ? loHz : hiHz, 0.7071f, sr);
	}
	void reset() {
		for (auto& ch : f)
			for (orage::Svf& v : ch)
				v.reset();
	}
	/// `g`: what is left of LOW, MID, HIGH (1 = all of it, 0 = gone).
	float process(int c, float x, const float* g) {
		orage::Svf* v = f[c];
		auto lp = [](orage::Svf& a, orage::Svf& b, float in) {
			a.process(in);
			b.process(a.lp);
			return b.lp;
		};
		auto hp = [](orage::Svf& a, orage::Svf& b, float in) {
			a.process(in);
			b.process(a.hp);
			return b.hp;
		};
		float low = lp(v[0], v[1], x);
		float rest = hp(v[2], v[3], x);
		float mid = lp(v[4], v[5], rest);
		float high = hp(v[6], v[7], rest);
		float lowAp = lp(v[8], v[9], low) + hp(v[10], v[11], low);
		return g[0] * lowAp + g[1] * mid + g[2] * high;
	}
};

/// A stage that comes in and goes out without a click: 0 = dry, 1 = the stage.
struct Fade {
	float g = 0.f, step = 1.f / 480.f;
	void set(float sampleRate) { step = 1.f / std::max(1.f, kFadeSeconds * sampleRate); }
	/// One sample towards on / off; true while the stage must run.
	bool advance(bool on) {
		g = on ? std::min(1.f, g + step) : std::max(0.f, g - step);
		return g > 0.f;
	}
	static float mix(float dry, float wet, float g) { return g >= 1.f ? wet : dry + g * (wet - dry); }
};

/// The strip of one channel.
struct Strip {
	Isolator iso;
	float isoGain[kBands] = {1.f, 1.f, 1.f};  // what is left of each band, smoothed
	float cIso = 0.01f;
	Fade isoFade;

	api550::Engine eq;
	api550::Params eqParams;
	Fade eqFade;
	cf9067::Engine filter;
	Fade filterFade;
	la2a::Engine comp;
	Fade compFade;
	eqp1a::Engine drive;
	Fade driveFade;
	float duckGain = 1.f, cDuckDown = 1.f, cDuckUp = 1.f;
	// The gains worked out when their knob moves, not at every sample.
	float driveFor = -1.f, driveUp = 1.f, compFor = -1.f, compKnob = la2a::kUnityGainKnob;
	float reductionDb = 0.f;  // of COMP, for the display
	// (2026-11-05) the dynamics of the house, the alignment, the colour.
	core::dyn::Glue glue;
	core::dyn::Duck ducker;
	core::dyn::Gate gate;
	Fade gateFade;
	bool align = false;     // set by Strips: the latencies compensated
	int color = COLOR_OFF;  // set by Strips
	Delay dDrive, dEq, dFilter;
	core::dyn::Sat sat[2];
	Fade colorFade;
	int colorNow = COLOR_OFF;
	// (2026-11-12) DUCK+ BAND LOW: a Linkwitz-Riley crossover at the isolator's
	// 250 Hz (two low-passes, two high-passes a side: LOW + HIGH = an
	// all-pass, as the isolator); the dip is on LOW only.
	orage::Svf duckLp[2][4];
	bool duckLpOn = false;

	Strip() {
		eqParams.lowShelf = true;
		eqParams.highShelf = true;
		eqParams.freq[0] = 3;  // 100 Hz
		eqParams.freq[1] = 6;  // 1 kHz
		eqParams.freq[3] = 3;  // 10 kHz
	}

	void setSampleRate(float sr) {
		iso.set(kLowCrossHz, kHighCrossHz, sr);
		iso.reset();
		cIso = 1.f - std::exp(-1.f / (0.003f * sr));
		cDuckDown = 1.f - std::exp(-1.f / (0.001f * sr));
		cDuckUp = 1.f - std::exp(-1.f / (0.02f * sr));
		eq.setSampleRate(sr);
		filter.setSampleRate(sr);
		comp.setSampleRate(sr);
		drive.setSampleRate(sr);
		for (Fade* f : {&isoFade, &eqFade, &filterFade, &compFade, &driveFade, &gateFade, &colorFade}) {
			f->set(sr);
			f->g = 0.f;
		}
		for (float& a : isoGain)
			a = 1.f;
		duckGain = 1.f;
		glue.setSampleRate(sr);
		ducker.setSampleRate(sr);
		gate.setSampleRate(sr);
		dDrive.set(static_cast<int>(std::lround(drive.latency())));
		dEq.set(eq.latency());
		dFilter.set(static_cast<int>(std::lround(filter.latency())));
		for (Delay* d : {&dDrive, &dEq, &dFilter})
			d->reset();
		for (auto& x : sat)
			x.reset();
		for (auto& side : duckLp)
			for (orage::Svf& f : side) {
				f.set(kLowCrossHz, 0.7071f, sr);
				f.reset();
			}
		duckLpOn = false;
	}
	/// (2026-11-05) The latency of the three oversampled stages together, in
	/// samples (what the console is late by while it is aligned).
	int alignedLatency() const { return dDrive.n + dEq.n + dFilter.n; }
	/// One of the oversampled stages is in (or fading).
	bool latent(const Settings& s) const {
		return s.drive > 0.f || s.filter != 0.f || boosting(s) || driveFade.g > 0.f || eqFade.g > 0.f
		       || filterFade.g > 0.f;
	}
	static bool boosting(const Settings& s) {
		for (int b = 0; b < kBands; b++)
			if (!s.kill[b] && boostStep(s.eq[b]) != api550::kFlatStep)
				return true;
		return false;
	}

	/// Nothing runs: the next sample goes through untouched.
	bool idle(const Settings& s) const {
		return s.neutral() && isoFade.g == 0.f && eqFade.g == 0.f && filterFade.g == 0.f && compFade.g == 0.f
		       && driveFade.g == 0.f && duckGain == 1.f && gateFade.g == 0.f && !align && color == COLOR_OFF
		       && colorFade.g == 0.f;
	}

	/// One stereo sample. `kick`: the side-chain bus, 0..1.
	void process(const Settings& s, float kick, float& l, float& r) {
		// DRIVE: the 1A's amplifier.
		bool driveOn = s.drive > 0.f;
		if (driveOn && driveFade.g == 0.f)
			drive.reset();
		if (driveFade.advance(driveOn)) {
			if (s.drive != driveFor) {
				driveFor = s.drive;
				driveUp = std::pow(10.f, clampf(s.drive, 0.f, 1.f) * kDriveDb / 20.f);
			}
			float up = driveUp;
			eqp1a::Params p;
			p.in = false;
			eqp1a::Inputs in;
			in.audio[0] = l * up;
			in.audio[1] = r * up;
			in.second = true;
			eqp1a::Outputs out;
			drive.process(p, in, out);
			float dl = l, dr = r;
			if (align)
				dDrive.process(dl, dr);  // the dry side as late as the wet
			l = Fade::mix(dl, out.audio[0] / up, driveFade.g);
			r = Fade::mix(dr, out.audio[1] / up, driveFade.g);
		}
		else if (align)
			dDrive.process(l, r);

		// EQ, the cuts: the isolator.
		bool cutting = false;
		float want[kBands];
		for (int b = 0; b < kBands; b++) {
			want[b] = cutGain(s.eq[b], s.kill[b]);
			cutting = cutting || want[b] < 1.f;
		}
		if (cutting && isoFade.g == 0.f) {
			iso.reset();
			for (float& a : isoGain)
				a = 1.f;
		}
		if (isoFade.advance(cutting)) {
			for (int b = 0; b < kBands; b++) {
				isoGain[b] += cIso * (want[b] - isoGain[b]);
				if (std::fabs(want[b] - isoGain[b]) < 1e-5f)
					isoGain[b] = want[b];
			}
			float il = iso.process(0, l, isoGain), ir = iso.process(1, r, isoGain);
			l = Fade::mix(l, il, isoFade.g);
			r = Fade::mix(r, ir, isoFade.g);
		}

		// EQ, the boosts: the 550B (band 2 stays flat).
		eqParams.gain[0] = s.kill[LO] ? api550::kFlatStep : boostStep(s.eq[LO]);
		eqParams.gain[1] = s.kill[MID] ? api550::kFlatStep : boostStep(s.eq[MID]);
		eqParams.gain[3] = s.kill[HI] ? api550::kFlatStep : boostStep(s.eq[HI]);
		bool boosting = eqParams.gain[0] != api550::kFlatStep || eqParams.gain[1] != api550::kFlatStep
		                || eqParams.gain[3] != api550::kFlatStep;
		if (boosting && eqFade.g == 0.f)
			eq.reset();
		if (eqFade.advance(boosting)) {
			api550::Inputs in;
			in.audio[0] = l;
			in.audio[1] = r;
			in.second = true;
			api550::Outputs out;
			eq.process(eqParams, in, out);
			float dl = l, dr = r;
			if (align)
				dEq.process(dl, dr);
			l = Fade::mix(dl, out.audio[0], eqFade.g);
			r = Fade::mix(dr, out.audio[1], eqFade.g);
		}
		else if (align)
			dEq.process(l, r);

		// FILTER: the 9067B, one side at a time.
		bool filtering = s.filter != 0.f;
		if (filtering && filterFade.g == 0.f)
			filter.reset();
		if (filterFade.advance(filtering)) {
			cf9067::Params p;
			p.in = filtering;
			p.select = cf9067::SELECT_BOTH;
			p.lo = filterLo(s.filter);
			p.hi = filterHi(s.filter);
			cf9067::Inputs in;
			in.audio[0] = l;
			in.audio[1] = r;
			in.second = true;
			cf9067::Outputs out;
			filter.process(p, in, out);
			float dl = l, dr = r;
			if (align)
				dFilter.process(dl, dr);
			l = Fade::mix(dl, out.audio[0], filterFade.g);
			r = Fade::mix(dr, out.audio[1], filterFade.g);
		}
		else if (align)
			dFilter.process(l, r);

		// (2026-11-05) GATE: the house's, after the filter.
		core::dyn::GateSet gs = s.gateSet();
		bool gating = gs.on();
		if (gating && gateFade.g == 0.f)
			gate.reset();
		if (gateFade.advance(gating)) {
			float gl = l, gr = r;
			gate.process(gs, gl, gr);
			l = Fade::mix(l, gl, gateFade.g);
			r = Fade::mix(r, gr, gateFade.g);
		}

		// COMP: the 2A, or (2026-11-05) the house's glue.
		bool compressing = s.comp > 0.f;
		if (compressing && compFade.g == 0.f) {
			comp.reset();
			glue.reset();
		}
		if (s.glue() && compFade.advance(compressing)) {
			float gl = l, gr = r;
			core::dyn::GlueSet gs2 = s.glueSet();
			glue.process(gs2, gl, gr);
			reductionDb = glue.reductionDb;
			l = Fade::mix(l, gl, compFade.g);
			r = Fade::mix(r, gr, compFade.g);
		}
		else if (!s.glue() && compFade.advance(compressing)) {
			float a = clampf(s.comp, 0.f, 1.f);
			if (a != compFor) {
				compFor = a;
				compKnob = levelerKnob(std::pow(10.f, compMakeupDb(a) / 20.f));
			}
			la2a::Params p;
			p.peakReduction = a;
			p.gain = compKnob;
			la2a::Inputs in;
			in.audio[0] = l;
			in.audio[1] = r;
			in.second = true;
			la2a::Outputs out;
			comp.process(p, in, out);
			reductionDb = out.reductionDb;
			l = Fade::mix(l, out.audio[0], compFade.g);
			r = Fade::mix(r, out.audio[1], compFade.g);
		}
		else
			reductionDb = 0.f;

		// DUCK: under the kick of the bus (or the key Strips hands: another
		// channel), core::dyn::Duck (2026-11-05; its defaults are the old law).
		if (s.duck > 0.f || duckGain != 1.f) {
			core::dyn::DuckSet ds = s.duckSet();
			duckGain = ducker.process(ds, kick);
			if (s.duck <= 0.f && ducker.env < 1e-4f) {  // (closer, the float would never land)
				duckGain = 1.f;
				ducker.reset();
			}
			if (s.duckLow()) {
				// (2026-11-12) BAND LOW: only what is under 250 Hz dips.
				if (!duckLpOn) {
					for (auto& side : duckLp)
						for (orage::Svf& f : side)
							f.reset();
					duckLpOn = true;
				}
				float io[2] = {l, r};
				for (int c = 0; c < 2; c++) {
					orage::Svf* f = duckLp[c];
					f[0].process(io[c]);
					f[1].process(f[0].lp);
					f[2].process(io[c]);
					f[3].process(f[2].hp);
					io[c] = duckGain * f[1].lp + f[3].hp;
				}
				l = io[0];
				r = io[1];
			}
			else {
				duckLpOn = false;
				l *= duckGain;
				r *= duckGain;
			}
		}

		// (2026-11-05) COLOR: the console's light saturation, every channel alike.
		if (color != colorNow && colorFade.g == 0.f) {
			colorNow = color;
			for (auto& x : sat)
				x.reset();
		}
		if (colorFade.advance(colorNow != COLOR_OFF && color == colorNow)) {
			float d = kColorDrive[colorNow], b = kColorBias[colorNow];
			float cl = sat[0].process(l, d, b), cr = sat[1].process(r, d, b);
			l = Fade::mix(l, cl, colorFade.g);
			r = Fade::mix(r, cr, colorFade.g);
		}
		// (2026-11-19, FIX5) The strip's ceiling, as the inserts' (sons4::knee12):
		// untouched under 8 V, a soft knee towards 12 V above (EQ +12 dB on the
		// three bands gave 17.5 V on a channel).
		l = knee(l);
		r = knee(r);
	}
	/// (FIX5) Identity under 8 V; 8 + 4 tanh((|x| - 8) / 4) above: never past 12 V.
	static float knee(float y) {
		float a = std::fabs(y);
		if (a <= 8.f)
			return y;
		float k = 8.f + 4.f * std::tanh((a - 8.f) * 0.25f);
		return y < 0.f ? -k : k;
	}
};

/// The eight strips of Core.
struct Strips {
	Strip ch[kChannels];
	float sampleRate = 0.f;
	// (2026-11-05) The compensation of the latencies: on while one of the
	// oversampled stages is in somewhere; each channel crosses from its own
	// sound to the aligned one (and back) in 10 ms.
	Fade alignFade[kChannels];
	bool aligned = false;
	core::dyn::KeyFollower key[kChannels];
	float keys[kChannels] = {};  // each channel's level at the last sample (DUCK+ SOURCE)

	void setSampleRate(float sr) {
		if (sr == sampleRate)
			return;
		sampleRate = sr;
		for (Strip& s : ch)
			s.setSampleRate(sr);
		for (Fade& f : alignFade) {
			f.set(sr);
			f.g = 0.f;
		}
		for (auto& k : key)
			k.setSampleRate(sr);
		aligned = false;
	}
	bool keysWanted = false;  // a DUCK+ listens to a channel
	bool keysForBus = false;  // (2026-11-12) the SC BUS page's KEY is a channel (Core sets it)
	float hit = 0.f;          // (2026-11-12) the bus's hit this sample (an impulse: source HIT)
	/// At the start of each sample, before the channels: is the console to be
	/// aligned, its colour, does a DUCK+ listen to a channel.
	void begin(const Settings* st, int color) {
		bool want = false, keysNow = false;
		for (int c = 0; c < kChannels; c++) {
			want = want || ch[c].latent(st[c]);
			keysNow = keysNow || (st[c].duck > 0.f && duckSourceChannel(static_cast<int>(std::lround(st[c].dSource))) >= 0);
			ch[c].color = color;
		}
		aligned = want;
		keysWanted = keysNow || keysForBus;
	}
	/// Channel `c` has nothing to do (its sound goes through untouched).
	bool idle(int c, const Settings& s) const {
		return !aligned && alignFade[c].g == 0.f && ch[c].idle(s);
	}
	/// The key DUCK+ asks for: FORET's kick, or a channel's level, or
	/// (2026-11-12) the bus's hits.
	float keyFor(const Settings& s, float kick) const {
		int src = static_cast<int>(std::lround(s.dSource));
		if (src == kDuckHit)
			return hit;
		int c = duckSourceChannel(src);
		return c >= 0 ? keys[c] : kick;
	}
	/// Channel `c`'s level, before its strip (the keys of DUCK+), every sample.
	/// (2026-11-12) Every sample of every channel, the silent ones included
	/// (0, 0: no source, a direct out, muted): a key that stopped being fed
	/// stayed where it was, and whoever listened to it stayed down.
	void feedKey(int c, float l, float r) {
		if (keysWanted)
			keys[c] = key[c].process(l, r);
		else {
			keys[c] = 0.f;  // nobody listens: no old level waiting for the next one who does
			key[c].v = 0.f;
		}
	}
	/// Channel `c`, one stereo sample.
	void process(int c, const Settings& s, float kick, float& l, float& r) {
		Strip& st = ch[c];
		Fade& af = alignFade[c];
		af.advance(aligned);
		st.align = af.g > 0.f;
		float k = keyFor(s, kick);
		if (af.g >= 1.f || af.g <= 0.f) {
			if (!(af.g <= 0.f && st.idle(s)))
				st.process(s, k, l, r);
			return;
		}
		// Crossing to / from the aligned console: the channel's own sound
		// (unaligned) against the aligned one. A stage in fades on its own.
		float rl = l, rr = r;
		st.process(s, k, l, r);
		l = Fade::mix(rl, l, af.g);
		r = Fade::mix(rr, r, af.g);
	}
};

/// (2026-11-12) What the sends of a channel's elements (a FORET track, a BRUME
/// layer, a ROSEE voice: core::Instrument::shareSends) take of the channel's
/// strip, with Core's MASTER+ EL SENDS on STRIP (a new Core; a patch of before
/// stays on FADER: the fader alone, as before): the cuts of the EQ (left of
/// the middle, the kills), the DJ FILTER (as two 12 dB filters at the
/// 9067B's step), and the DUCK's gain of this sample. The boosts, the COMP,
/// the DRIVE and the colour are left out (a send is not a second strip: the
/// reverb gets the channel's balance, not its processing). Untouched while
/// none of those is in: the send as it comes.
struct SendShaper {
	Isolator iso;
	float isoGain[kBands] = {1.f, 1.f, 1.f};
	float cIso = 0.01f, sr = 48000.f;
	orage::Svf f[2][2];
	float filterFor = 0.f;
	bool isoOn = false, filterOn = false;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		iso.set(kLowCrossHz, kHighCrossHz, sr);
		iso.reset();
		cIso = 1.f - std::exp(-1.f / (0.003f * sr));
		for (float& a : isoGain)
			a = 1.f;
		filterFor = 0.f;
		isoOn = filterOn = false;
	}
	/// The filter's corner for a FILTER value (the 9067B's step), Hz.
	static float filterHz(float v) {
		return v < 0.f ? cf9067::kHiHz[filterHi(v)] : cf9067::kLoHz[filterLo(v) - 1];
	}
	void process(const Settings& s, float duckGain, float& l, float& r) {
		bool cutting = false;
		float want[kBands];
		for (int b = 0; b < kBands; b++) {
			want[b] = cutGain(s.eq[b], s.kill[b]);
			cutting = cutting || want[b] < 1.f;
		}
		if (cutting || isoOn) {
			if (!isoOn) {
				iso.reset();
				for (float& a : isoGain)
					a = 1.f;
				isoOn = true;
			}
			bool flat = true;
			for (int b = 0; b < kBands; b++) {
				isoGain[b] += cIso * (want[b] - isoGain[b]);
				if (std::fabs(want[b] - isoGain[b]) < 1e-5f)
					isoGain[b] = want[b];
				flat = flat && isoGain[b] >= 1.f;
			}
			l = iso.process(0, l, isoGain);
			r = iso.process(1, r, isoGain);
			if (flat && !cutting)
				isoOn = false;  // back to flat: the send untouched again
		}
		if (s.filter != 0.f) {
			if (!filterOn || s.filter != filterFor) {
				if (!filterOn || (s.filter < 0.f) != (filterFor < 0.f))
					for (auto& side : f)
						for (orage::Svf& x : side)
							x.reset();
				float hz = filterHz(s.filter);
				for (auto& side : f)
					for (orage::Svf& x : side)
						x.set(hz, 0.7071f, sr);
				filterFor = s.filter;
				filterOn = true;
			}
			float io[2] = {l, r};
			for (int c = 0; c < 2; c++) {
				f[c][0].process(io[c]);
				float a = s.filter < 0.f ? f[c][0].lp : f[c][0].hp;
				f[c][1].process(a);
				io[c] = s.filter < 0.f ? f[c][1].lp : f[c][1].hp;
			}
			l = io[0];
			r = io[1];
		}
		else
			filterOn = false;
		l *= duckGain;
		r *= duckGain;
	}
};

}  // namespace clairiere
