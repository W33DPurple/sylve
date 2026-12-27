// The Data Bender engine: a stereo "circuit bent digital audio buffer"
// [Manual p.2]. A long memory records the input all the time; at each tick of
// the clock that TIME sets, the last period becomes the buffer that plays
// during the next period, cut into REPEATS sub-sections, bent (speed,
// direction), broken (sub-sections, silence), windowed, corrupted, widened
// and mixed with the live input. Free of <rack.hpp>: the module, the tests,
// the renders and the preset tool all use it.
//
// Sources (ref/SOURCES.md): [Manual] ref/Data_Bender_v146-2.pdf (the page
// numbers printed on the pages, firmware v1.4.5; the later v1.4.7 only changes
// an input filter of Rev5 boards), [Quick] ref/DB_getting_started.pdf.
//
// The firmware is closed. This is a clone of the behaviour the manual
// describes, written from it; (est.) marks what it does not settle.
//
// Documented and followed:
//   - A memory of over a minute, written in the background outside the
//     current buffer, so that changing TIME brings back older audio [p.2, 5].
//   - TIME: internal clock from 16 s (bottom) to 80 Hz (top), smooth; external
//     clock: /16 /8 /4 /2 x1 x2 x3 x4 x8 [p.5]; the clock keeps its last rate
//     when the external clock stops for four beats [p.12].
//   - REPEATS: the buffer cut into sub-sections, each played in turn of the
//     period, "faster" as the knob goes up; none fully down [p.6].
//   - MIX: dry fully CCW, wet fully CW [p.6]; fully dry and FREEZE engaged
//     gives fully wet [p.12].
//   - MACRO BEND: on/off by button or gate; every clock division a chance of a
//     change of speed and direction; knob zones No Bending, Reverse, Octaves,
//     2 Octaves, Tape Stop, Slew, Everything, each added to the ones before
//     [p.7-8]. MACRO BREAK: chance to add repeats, move to or jump to another
//     sub-section, repeats above the knob up to audio rate, up to 90 % silence;
//     zones No Breaking, 2 Sub-sections, Jumping, More Subsections, Audio Rate,
//     Silence, Everything [p.8].
//   - MICRO BEND: speed -3 to +3 octaves, 1 V/oct on the CV, the button or gate
//     reverses [p.9]. MICRO BREAK: Traverse (the knob picks the sub-section)
//     or Silence (0 to 90 % of each repeat silent), toggled by button or gate
//     [p.10].
//   - CORRUPT (Corrupt.hpp), FREEZE (no recording, latching on the next clock
//     cycle or momentary) [p.11-12, 15].
//   - The Shift functions [p.13-16]: glitch windowing (default 2 %), stereo
//     enhancement, CV attenuators of Bend (Macro only), Break and Corrupt,
//     Unique / Shared stereo dice, restore defaults, Corrupt jack as reset,
//     freeze behaviour, latching / momentary gates, Corrupt offerings. The LED
//     dimmer is left to Rack.
//   - Left input normalled to both channels; 10 Vpp, AC coupled [p.17].
//   - Gate and clock thresholds 0.4 V [p.7-12].
// Estimated: the probabilities and the choices of the dice, the laws of the
// knobs, the CV scaling (10 V = the whole travel), the window shape, where a
// repeat starts when it plays backwards, the tape stop ramp, the slew times,
// the stereo enhancement law, the effects of Corrupt (see Corrupt.hpp).
#pragma once
#include "Corrupt.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace databender {

constexpr float kVolts = 5.f;              // 10 Vpp = +/-1 inside [Manual p.17]
constexpr float kGateHigh = 0.4f;          // "Threshold: 0.4V" [Manual p.7-12]
constexpr float kGateLow = 0.2f;           // (est.) the hysteresis
constexpr double kRingSeconds = 64.0;      // "over a minute of stereo audio" [Manual p.2]
constexpr double kTimeLongest = 16.0;      // s, Time fully down [Manual p.5]
constexpr double kTimeShortest = 1.0 / 80.0;  // 80 Hz, Time fully up [Manual p.5]
constexpr int kRepeatsMax = 32;            // (est.) the most the REPEATS knob gives
constexpr int kRepeatsBreakMax = 512;      // (est.) the most BREAK gives ("audio rate")
constexpr float kDefaultWindow = 0.02f;    // "default windowing (2%)" [Manual p.15]
constexpr float kCvTravel = 10.f;          // (est.) V for the whole travel of a knob
constexpr double kDefaultClockSeconds = 0.5;  // (est.) the external period before any clock
constexpr float kMaxSilence = 0.9f;        // "up to 90% silence" [Manual p.8, p.10]
constexpr float kInputHighPass = 2.f;      // Hz (est.): "AC-Coupled" [Manual p.17]
constexpr int kClockRatios = 9;
// [Manual p.5]: the divisions and multiplications of the external clock
static const float kClockRatio[kClockRatios] = {1.f / 16, 1.f / 8, 1.f / 4, 1.f / 2, 1.f, 2.f, 3.f, 4.f, 8.f};
static const char* const kClockRatioNames[kClockRatios] = {"/16", "/8", "/4", "/2", "x1", "x2", "x3", "x4", "x8"};

/** TIME in internal clock mode: the period, exponential between the two
documented ends (est.: the manual says only "a smooth changing value"). */
inline double timeSeconds(float t) {
	return kTimeLongest * std::pow(kTimeShortest / kTimeLongest, (double) clamp01(t));
}

/** TIME in external clock mode: nine equal zones [Manual p.5]. */
inline int clockRatioIndex(float t) {
	int i = int(clamp01(t) * kClockRatios);
	return i > kClockRatios - 1 ? kClockRatios - 1 : i;
}

/** REPEATS: 1 fully down [Manual p.6] to 32 (est.), exponential (est.). */
inline int repeatsCount(float k) {
	int n = int(std::floor(std::pow(2.0, 5.0 * clamp01(k)) + 0.5));
	return std::max(1, std::min(kRepeatsMax, n));
}

/** Micro BEND: octaves from the knob, -3 to +3 [Manual p.9], linear (est.). */
inline float microOctaves(float knob) {
	return 3.f * (2.f * clamp01(knob) - 1.f);
}

/** One sample of the panel: knobs and what the jacks carry. The states the
buttons set (mode, bend on, ...) are in Engine::States. */
struct Frame {
	// Knobs 0..1. The defaults are the initial positions of [Quick p.2].
	float time = 0.5f, repeats = 0.f, mix = 0.7f, bend = 0.f, brk = 0.f, corrupt = 0.f;
	// Shift knobs, here on the strip: stereo enhancement, CV attenuators
	float width = 0.f, bendAtt = 1.f, breakAtt = 1.f, corruptAtt = 1.f;
	// Jacks, in volts
	float timeCv = 0.f, repeatsCv = 0.f, mixCv = 0.f, bendCv = 0.f, breakCv = 0.f, corruptCv = 0.f;
	float clock = 0.f, bendGate = 0.f, breakGate = 0.f, corruptGate = 0.f, freezeGate = 0.f;
	float inL = 0.f, inR = 0.f;
	bool inRConnected = false;
	// The seven buttons of the panel, held or not
	bool shiftBtn = false, clockBtn = false, modeBtn = false, bendBtn = false, breakBtn = false, corruptBtn = false,
		freezeBtn = false;
};

/** A Schmitt trigger at the thresholds of the gate inputs. */
struct GateIn {
	bool high = false;
	/** true on a rising edge */
	bool process(float v) {
		if (high) {
			if (v <= kGateLow)
				high = false;
			return false;
		}
		if (v >= kGateHigh) {
			high = true;
			return true;
		}
		return false;
	}
};

struct Button {
	bool held = false;
	bool pressed = false, released = false;
	void process(bool now) {
		pressed = now && !held;
		released = !now && held;
		held = now;
	}
};

struct Engine {
	/** What the buttons set and the module stores [Manual p.16]. */
	struct States {
		bool micro = false;      // MODE: Macro (blue) or Micro (green)
		bool clockExt = false;   // CLOCK: internal (blue) or external (white)
		bool frozen = false;     // FREEZE
		bool bendOn = false, breakOn = false;   // Macro Bend and Break enabled
		bool reverse = false, silence = false;  // Micro Bend reverse, Micro Break silence
		int corruptType = DECIMATE;
		float window = kDefaultWindow;  // Shift+Time
		bool shared = false;            // Shift+Bend: Unique (blue) / Shared (green)
		bool gatesMomentary = false;    // Shift+Clock
		bool freezeMomentary = false;   // Shift+Freeze
		bool corruptReset = false;      // Shift+Corrupt
		bool offeringsOriginal = false; // Shift+Mode: only the first three Corrupt effects
	};

	/** The playback of one side. */
	struct Head {
		// The dice of Macro mode, thrown at each tick
		float ratio = 1.f;     // speed ratio
		bool reverse = false;
		bool tapeStop = false;
		float slewCoef = 0.f;  // 0: jumps to the new speed
		int nBreak = 0;        // repeats set by BREAK (0: the knob's)
		int sub = 0;           // sub-section played
		float silence = 0.f;   // fraction of each repeat that is silent
		// Playback
		float speed = 1.f;     // the speed after slew
		double pos = 0.0;      // in samples, inside the sub-section
		long long lastRep = -1;
		int lastSub = 0;
	};

	float fs = 48000.f;
	std::vector<float> ringL, ringR;
	long long ringSize = 0;
	long long wAbs = 0;    // samples written so far
	long long capEnd = 0;  // the end of the captured buffer (absolute)
	States st;
	Head head[2];
	Corrupt corrupt;
	Rng rng;

	// Clock
	double period = 0.5 * 48000.0;  // samples, the current period of a tick
	double tPos = 0.0;              // samples since the last tick
	double phase = 0.0;             // internal clock
	double clockPeriod = kDefaultClockSeconds * 48000.0;  // measured external period
	long long sinceEdge = 1LL << 40;
	bool clockSeen = false;
	int divCount = 0;
	int subTicks = 0;
	double extPhase = 0.0;
	int ratioIndex = 4;
	bool freezePending = false;
	long long tickCount = 0;

	// Inputs
	GateIn clockIn, bendIn, breakIn, corruptIn, freezeIn;
	Button shiftB, clockB, modeB, bendB, breakB, corruptB, freezeB;
	bool freezeShiftUsed = false;
	float dcL = 0.f, dcR = 0.f;

	// For the lamps
	int ratioFlash = 0;     // samples left of the gold flash of a new div/mult
	int subBlip = 0;        // samples left of the gold blip of a new sub-section
	bool effFrozen = false, effBend = false, effBreak = false, effReverse = false, effSilence = false;
	float microOct = 0.f;   // Micro Bend, in octaves
	float lastWindow = kDefaultWindow;

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		fs = sr;
		ringSize = (long long) (kRingSeconds * sr) + 8;
		ringL.assign((size_t) ringSize, 0.f);
		ringR.assign((size_t) ringSize, 0.f);
		corrupt.setSampleRate(sr);
		reset();
	}

	/** Clears the memory and the playback, keeps the states. */
	void reset() {
		// The ring is left as it is (24 MB): nothing is read of it before it is
		// written again (readRing: from 0 to wAbs - 1).
		wAbs = 0;
		capEnd = 0;
		tPos = 0.0;
		phase = 0.0;
		extPhase = 0.0;
		divCount = 0;
		subTicks = 0;
		sinceEdge = 1LL << 40;
		clockSeen = false;
		clockPeriod = kDefaultClockSeconds * fs;
		period = timeSeconds(0.5f) * fs;
		freezePending = false;
		head[0] = Head();
		head[1] = Head();
		corrupt.reset();
		rng.seed(0x5EEDu);
		corrupt.rng.seed(0xC0FFEEu);
		dcL = dcR = 0.f;
	}

	/** Just after reset(): `n` samples (volts, `at(i, l, r)`) are the captured
	buffer already, one external period long; the first pulse measures nothing. */
	template <typename F>
	void prime(long long n, double periodSamples, F at) {
		n = std::max(0LL, std::min(n, ringSize - 8));
		for (long long i = 0; i < n; i++) {
			float l = 0.f, r = 0.f;
			at(i, l, r);
			ringL[(size_t) i] = clampf(l / kVolts, -1.f, 1.f);
			ringR[(size_t) i] = clampf(r / kVolts, -1.f, 1.f);
		}
		wAbs = capEnd = n;
		clockPeriod = periodSamples;
	}

	/** Shift+Break: "restore all settings back to their defaults" [Manual p.15]. */
	void restoreDefaults() {
		st.window = kDefaultWindow;
		st.bendOn = st.breakOn = false;
		st.reverse = st.silence = false;
		st.frozen = false;
		freezePending = false;
		st.micro = false;
		st.shared = false;
		st.gatesMomentary = false;
		st.corruptReset = false;
		st.freezeMomentary = false;
	}

	int corruptOffer() const {
		return st.offeringsOriginal ? 3 : kCorruptTypes;
	}

	void advanceCorrupt() {
		st.corruptType = (st.corruptType + 1) % corruptOffer();
	}

	/** FREEZE asked from outside (a preset, a controller): latching, it takes
	effect on the next clock cycle; momentary, at once [Manual p.15]. */
	void requestFreeze(bool on) {
		if (st.freezeMomentary) {
			st.frozen = on;
			freezePending = false;
		}
		else
			freezePending = on != st.frozen;
	}

	/** Shift+Corrupt "Corrupt as buffer reset" [Manual p.15]: internal, a tick
	now; external, the next clock pulse starts the division again. */
	void resyncClock() {
		if (st.clockExt)
			divCount = 0;
		else {
			phase = 0.0;
			onTick();
		}
	}

	// ------------------------------------------------------------------ buttons
	void handleButtons(const Frame& f) {
		shiftB.process(f.shiftBtn);
		clockB.process(f.clockBtn);
		modeB.process(f.modeBtn);
		bendB.process(f.bendBtn);
		breakB.process(f.breakBtn);
		corruptB.process(f.corruptBtn);
		freezeB.process(f.freezeBtn);
		bool shift = shiftB.held;
		if (clockB.pressed) {
			if (shift)
				st.gatesMomentary = !st.gatesMomentary;
			else
				st.clockExt = !st.clockExt;
		}
		if (modeB.pressed) {
			if (shift) {
				st.offeringsOriginal = !st.offeringsOriginal;
				st.corruptType %= corruptOffer();
			}
			else
				st.micro = !st.micro;
		}
		if (bendB.pressed) {
			if (shift)
				st.shared = !st.shared;
			else if (st.micro)
				st.reverse = !st.reverse;
			else
				st.bendOn = !st.bendOn;
		}
		if (breakB.pressed) {
			if (shift)
				restoreDefaults();
			else if (st.micro)
				st.silence = !st.silence;
			else
				st.breakOn = !st.breakOn;
		}
		if (corruptB.pressed) {
			if (shift)
				st.corruptReset = !st.corruptReset;
			else
				advanceCorrupt();
		}
		if (freezeB.pressed) {
			freezeShiftUsed = shift;
			if (shift)
				st.freezeMomentary = !st.freezeMomentary;
		}
		// Latching: "releasing the button will toggle the state between frozen
		// and unfrozen, on the next clock cycle" [Manual p.15]
		if (freezeB.released && !freezeShiftUsed && !st.freezeMomentary)
			freezePending = !freezePending;
	}

	// -------------------------------------------------------------------- gates
	void handleGates(const Frame& f) {
		bool latch = !st.gatesMomentary;
		// "each trigger input will toggle the state of the gated controls" or
		// "hold the state of the button on if it is off, as long as it is held
		// high" [Manual p.16]
		if (bendIn.process(f.bendGate) && latch) {
			if (st.micro)
				st.reverse = !st.reverse;
			else
				st.bendOn = !st.bendOn;
		}
		if (breakIn.process(f.breakGate) && latch) {
			if (st.micro)
				st.silence = !st.silence;
			else
				st.breakOn = !st.breakOn;
		}
		if (freezeIn.process(f.freezeGate) && latch)
			freezePending = !freezePending;  // (est.) like the latching button
		if (corruptIn.process(f.corruptGate)) {
			if (st.corruptReset)
				resyncClock();
			else
				advanceCorrupt();  // [Manual p.11]
		}
		bool m = st.gatesMomentary;
		effBend = st.bendOn || (m && !st.micro && bendIn.high);
		effReverse = st.reverse || (m && st.micro && bendIn.high);
		effBreak = st.breakOn || (m && !st.micro && breakIn.high);
		effSilence = st.silence || (m && st.micro && breakIn.high);
		effFrozen = st.frozen || momentaryFreeze();
	}

	/** Freeze held by the button in momentary mode, or by a gate in momentary
	gate mode [Manual p.15-16]. */
	bool momentaryFreeze() const {
		return (st.freezeMomentary && freezeB.held && !shiftB.held) || (st.gatesMomentary && freezeIn.high);
	}

	// -------------------------------------------------------------------- clock
	/** Advances the clock one sample; true on a tick. */
	bool clockStep(const Frame& f, float timeK) {
		bool edge = clockIn.process(f.clock);
		if (sinceEdge < (1LL << 40))
			sinceEdge++;
		if (edge) {
			// the period between two pulses; a first pulse only starts the count
			if (clockSeen && sinceEdge > (long long) (0.002f * fs))
				clockPeriod = (double) sinceEdge;
			clockSeen = true;
			sinceEdge = 0;
		}
		if (!st.clockExt) {
			period = std::max(16.0, timeSeconds(timeK) * fs);
			phase += 1.0 / period;
			if (phase >= 1.0) {
				phase -= 1.0;
				if (phase >= 1.0)
					phase = 0.0;
				return true;
			}
			return false;
		}
		int idx = clockRatioIndex(timeK);
		if (idx != ratioIndex) {
			ratioIndex = idx;
			ratioFlash = int(0.15f * fs);  // the gold flash (est. 150 ms)
		}
		float ratio = kClockRatio[idx];
		period = std::min((kRingSeconds - 2.0) * fs, std::max(16.0, clockPeriod / ratio));
		// "If the module has not received an external clock for at least four
		// beats ... the clock will continue to run at the last rate" [Manual p.12]
		bool lost = (double) sinceEdge > 4.0 * clockPeriod;
		if (ratio < 1.f) {
			int d = int(std::lround(1.0 / ratio));
			if (edge) {
				bool t = divCount <= 0;
				if (t)
					divCount = d;
				divCount--;
				if (t) {
					extPhase = 0.0;
					return true;
				}
				return false;
			}
			if (lost) {
				extPhase += 1.0 / period;
				if (extPhase >= 1.0) {
					extPhase -= 1.0;
					return true;
				}
			}
			return false;
		}
		int m = int(ratio);
		if (edge) {
			extPhase = 0.0;
			subTicks = 0;
			return true;
		}
		extPhase += 1.0 / period;
		if (extPhase >= 1.0 && (subTicks < m - 1 || lost)) {
			extPhase -= 1.0;
			subTicks++;
			return true;
		}
		if (extPhase > 2.0)
			extPhase = 1.0;
		return false;
	}

	// --------------------------------------------------------------- the dice
	/** Macro BEND, thrown at each tick [Manual p.7-8]. */
	void rollBend(Head& h, float b, int knobN) {
		h.ratio = 1.f;
		h.reverse = false;
		h.tapeStop = false;
		h.slewCoef = 0.f;
		if (!effBend || b <= 0.f)
			return;
		// "At the lowest settings, it will only have a slight chance to reverse
		// ... At the maximum settings, it can play back the audio forward or
		// backward at various intervals" [Manual p.7]: 5 % to 90 % (est.)
		if (rng.uniform() >= 0.05f + 0.85f * b)
			return;
		// The zones, each added to the ones before [Manual p.8]; a zone starts
		// half way from the drawing before it (est.)
		bool octaves = b >= 1.5f / 6.f, twoOctaves = b >= 2.5f / 6.f, tapeStop = b >= 3.5f / 6.f, slew = b >= 4.5f / 6.f,
			 everything = b >= 5.5f / 6.f;
		float ratios[8];
		int n = 0;
		ratios[n++] = 1.f;
		if (octaves) {
			ratios[n++] = 0.5f;
			ratios[n++] = 2.f;
		}
		if (twoOctaves) {
			ratios[n++] = 0.25f;
			ratios[n++] = 4.f;
		}
		if (everything) {
			// "various intervals" (est.: the fifths)
			ratios[n++] = 1.5f;
			ratios[n++] = 0.75f;
		}
		h.ratio = ratios[rng.range(0, n - 1)];
		h.reverse = n == 1 ? true : rng.uniform() < 0.5f;
		if (tapeStop && rng.uniform() < 0.3f)
			h.tapeStop = true;
		if (slew && rng.uniform() < 0.6f) {
			// "begin to introduce a slew to the changes in playback speeds";
			// a glide over 10 to 50 % of a repeat (est.)
			double tau = (0.1 + 0.4 * rng.uniform()) * period / knobN;
			h.slewCoef = (float) (1.0 - std::exp(-1.0 / std::max(1.0, tau)));
		}
	}

	/** Macro BREAK, thrown at each tick [Manual p.8]. */
	void rollBreak(Head& h, float k, int knobN) {
		h.nBreak = 0;
		h.sub = 0;
		h.silence = 0.f;
		if (!effBreak || k <= 0.f)
			return;
		if (rng.uniform() >= 0.05f + 0.85f * k)
			return;
		enum { TWO, JUMP, MORE, AUDIO, SILENCE };
		int avail[5];
		int n = 0;
		avail[n++] = TWO;
		if (k >= 1.5f / 6.f)
			avail[n++] = JUMP;
		if (k >= 2.5f / 6.f)
			avail[n++] = MORE;
		if (k >= 3.5f / 6.f)
			avail[n++] = AUDIO;
		if (k >= 4.5f / 6.f)
			avail[n++] = SILENCE;
		int count = k >= 5.5f / 6.f ? rng.range(2, 3) : 1;
		int nCur = knobN;
		for (int c = 0; c < count; c++) {
			switch (avail[rng.range(0, n - 1)]) {
				case TWO:
					// "a slight chance to add additional repeats, or move to a
					// new sub-section"
					if (rng.uniform() < 0.5f)
						nCur = knobN * 2;
					else {
						nCur = std::max(nCur, 2);
						h.sub = rng.range(1, nCur - 1);
					}
					break;
				case JUMP:
					// "it can jump to any sub-section of the buffer"
					nCur = std::max(nCur, 2);
					h.sub = rng.range(0, nCur - 1);
					break;
				case MORE:
					// "set the repeats to anywhere above where the knob is set"
					nCur = knobN * rng.range(2, 8);
					break;
				case AUDIO: {
					// sub-sections of 0.7 to 12 ms (est.)
					double len = (0.0007 + 0.0113 * rng.uniform()) * fs;
					nCur = std::max(knobN, (int) std::lround(period / len));
					break;
				}
				default:
					h.silence = kMaxSilence * rng.uniform();
					break;
			}
		}
		nCur = std::min(nCur, kRepeatsBreakMax);
		h.nBreak = nCur != knobN ? nCur : 0;
		if (h.sub >= nCur)
			h.sub = nCur - 1;
	}

	void onTick() {
		tPos = 0.0;
		tickCount++;
		bool wasFrozen = st.frozen;
		if (freezePending) {
			st.frozen = !st.frozen;
			freezePending = false;
		}
		bool frozenNow = st.frozen || momentaryFreeze();
		// The buffer is captured unless frozen; the tick that engages a
		// latching freeze still captures, so that what freezes is the last
		// period (est.).
		bool justFroze = st.frozen && !wasFrozen;
		if (!frozenNow || justFroze)
			capEnd = wAbs;
		if (!st.micro) {
			if (st.shared) {
				rollBend(head[0], curBend, curKnobN);
				rollBreak(head[0], curBreak, curKnobN);
				copyDice(head[0], head[1]);
			}
			else {
				for (int c = 0; c < 2; c++) {
					rollBend(head[c], curBend, curKnobN);
					rollBreak(head[c], curBreak, curKnobN);
				}
			}
		}
	}

	static void copyDice(const Head& a, Head& b) {
		b.ratio = a.ratio;
		b.reverse = a.reverse;
		b.tapeStop = a.tapeStop;
		b.slewCoef = a.slewCoef;
		b.nBreak = a.nBreak;
		b.sub = a.sub;
		b.silence = a.silence;
	}

	// The knob values of this sample, for the dice
	float curBend = 0.f, curBreak = 0.f;
	int curKnobN = 1;

	/** The glitch window over one repeat [Manual p.13]: `w` 0 has hard edges,
	1 is "fully windowed, only reaching its full volume for a moment". Raised
	cosine edges of w/2 of the audible part each (est.); the silent part of
	Break comes after the audible part (est.). */
	static float windowGain(double u, float silence, float w) {
		double audible = 1.0 - silence;
		if (u >= audible)
			return 0.f;
		double v = u / audible;
		double edge = 0.5 * w;
		if (edge <= 1e-6)
			return 1.f;
		if (v < edge)
			return (float) (0.5 - 0.5 * std::cos(M_PI * v / edge));
		if (v > 1.0 - edge)
			return (float) (0.5 - 0.5 * std::cos(M_PI * (1.0 - v) / edge));
		return 1.f;
	}

	float readRing(const std::vector<float>& ring, double absPos) const {
		double fl = std::floor(absPos);
		long long i = (long long) fl;
		float t = (float) (absPos - fl);
		long long lo = wAbs - ringSize + 4, hi = wAbs - 1;
		auto at = [&](long long j) {
			if (j < lo)
				j = lo;
			if (j > hi)
				j = hi;
			if (j < 0)
				return 0.f;
			return ring[(size_t) (j % ringSize)];
		};
		return hermite(at(i - 1), at(i), at(i + 1), at(i + 2), t);
	}

	/** One sample of one side of the buffer. */
	float playSide(int c, int knobN, float breakK, float window) {
		Head& h = head[c];
		int n;
		int sub;
		float silence;
		if (st.micro) {
			n = knobN;
			// Traverse: "On the far left of the knob, the first subsection ...
			// on the far right, the last" [Manual p.10]
			sub = effSilence ? 0 : std::min(n - 1, (int) (clamp01(breakK) * n));
			silence = effSilence ? kMaxSilence * clamp01(breakK) : 0.f;
			if (sub != h.lastSub && c == 0)
				subBlip = int(0.06f * fs);  // "the Break LED will blip gold" (est. 60 ms)
			h.lastSub = sub;
		}
		else {
			n = h.nBreak > 0 ? h.nBreak : knobN;
			sub = std::min(h.sub, n - 1);
			silence = h.silence;
		}
		// The buffer in whole samples, as a digital buffer is
		double whole = std::floor(period + 0.5);
		double len = std::max(8.0, whole / n);
		long long rep = (long long) std::floor(tPos / len);
		double u = (tPos - (double) rep * len) / len;

		// Speed
		float target;
		if (st.micro)
			target = std::pow(2.f, microOct) * (effReverse ? -1.f : 1.f);
		else
			target = h.ratio * (h.reverse ? -1.f : 1.f);
		if (!st.micro && h.slewCoef > 0.f)
			h.speed += h.slewCoef * (target - h.speed);
		else
			h.speed = target;
		float speed = h.speed;
		if (!st.micro && h.tapeStop) {
			// the tape slows to a stop over the period (est.)
			speed *= (float) std::max(0.0, 1.0 - tPos / period);
		}

		if (rep != h.lastRep) {
			h.lastRep = rep;
			// A repeat starts at the start of its sub-section, or at its end
			// when it plays backwards (est.)
			h.pos = speed >= 0.f ? 0.0 : len - 1.0;
		}
		if (h.pos >= len || h.pos < 0.0)
			h.pos = std::fmod(std::fmod(h.pos, len) + len, len);
		double where = (double) capEnd - whole + sub * len + h.pos;
		const std::vector<float>& ring = c == 0 ? ringL : ringR;
		float y = readRing(ring, where);
		h.pos += speed;
		if (h.pos >= len)
			h.pos -= len;
		else if (h.pos < 0.0)
			h.pos += len;
		return y * windowGain(u, silence, window);
	}

	/** One sample. Volts in, volts out. */
	void process(const Frame& f, float& outL, float& outR) {
		handleButtons(f);
		handleGates(f);

		// Input: 10 Vpp, AC coupled [Manual p.17]; the right input is normalled
		// to the left one.
		float inL = f.inL / kVolts;
		float inR = (f.inRConnected ? f.inR : f.inL) / kVolts;
		float hpA = onePoleCoef(kInputHighPass, fs);
		dcL += hpA * (inL - dcL);
		dcR += hpA * (inR - dcR);
		inL = clampf(inL - dcL, -1.f, 1.f);
		inR = clampf(inR - dcR, -1.f, 1.f);

		// Knobs and CVs: "-5V to +5V from the knob position" [Manual p.5-11]
		float timeK = f.time + f.timeCv / kCvTravel;
		float repK = f.repeats + f.repeatsCv / kCvTravel;
		float mixK = clamp01(f.mix + f.mixCv / kCvTravel);
		float breakK = clamp01(f.brk + clamp01(f.breakAtt) * f.breakCv / kCvTravel);
		float corruptK = f.corrupt + clamp01(f.corruptAtt) * f.corruptCv / kCvTravel;
		float bendK;
		if (st.micro) {
			// "Does not attenuate in Micro Mode, since the CV Input tracks
			// 1V/oct" [Manual p.14]
			microOct = clampf(microOctaves(f.bend) + f.bendCv, -5.f, 5.f);
			bendK = clamp01(f.bend);
		}
		else
			bendK = clamp01(f.bend + clamp01(f.bendAtt) * f.bendCv / kCvTravel);
		curBend = bendK;
		curBreak = breakK;
		curKnobN = repeatsCount(repK);

		// Record, unless frozen
		if (!effFrozen) {
			size_t w = (size_t) (wAbs % ringSize);
			ringL[w] = inL;
			ringR[w] = inR;
			wAbs++;
		}
		if (clockStep(f, timeK))
			onTick();
		if (ratioFlash > 0)
			ratioFlash--;
		if (subBlip > 0)
			subBlip--;

		float window = clamp01(st.window);
		float wl = playSide(0, curKnobN, breakK, window);
		float wr = playSide(1, curKnobN, breakK, window);
		tPos += 1.0;

		corrupt.process(wl, wr, std::min(st.corruptType, corruptOffer() - 1), corruptK);

		// Shift+Mix, stereo enhancement: the sides of the buffer pushed out,
		// side x1 to x3 (est.)
		float wdt = clamp01(f.width);
		float m = 0.5f * (wl + wr), s = 0.5f * (wl - wr);
		s *= 1.f + 2.f * wdt;
		m *= 1.f - 0.25f * wdt;
		wl = m + s;
		wr = m - s;

		// MIX; fully dry with FREEZE engaged plays fully wet [Manual p.12].
		// An equal power crossfade (est.).
		if (effFrozen && mixK <= 0.005f)
			mixK = 1.f;
		float dg = std::cos(0.5f * float(M_PI) * mixK), wg = std::sin(0.5f * float(M_PI) * mixK);
		outL = clampf(dg * inL + wg * wl, -1.f, 1.f) * kVolts;
		outR = clampf(dg * inR + wg * wr, -1.f, 1.f) * kVolts;
	}

	/** Seconds of the current period, for the display. */
	double periodSeconds() const {
		return period / fs;
	}
	/** The clock lamp: on for the first part of each period (est.). */
	bool clockLampOn() const {
		return tPos < std::min(0.4 * period, 0.1 * fs);
	}
	bool clockLost() const {
		return st.clockExt && (!clockSeen || (double) sinceEdge > 4.0 * clockPeriod);
	}
};

}  // namespace databender
