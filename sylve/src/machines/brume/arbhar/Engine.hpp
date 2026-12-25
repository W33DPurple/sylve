// The engine of the Arbhar (Instruō), firmware 2.0: six layers of 10 s, the
// capture with its dub, undo and erase, the audio analysis, two granular
// engines (continuous and strike), the wavetable mode, Scan and Follow
// modes, and the Mod CV effects (panning, hold, reverb, delay).
//
// THIS IS A CLONE OF BEHAVIOUR WRITTEN FROM THE MANUALS, NOT THE ARBHAR'S
// CODE: its firmware is closed. What the manuals fix is followed and cited
// ("[Manual p.N]": ref/Arbhar-Manual-Firmware-2.0-web.pdf; "[Manual 1.6
// p.N]": ref/arbhar-Manual-Firmware-1.6.pdf, the firmware 1.6 manual);
// the knob laws are in Laws.hpp, the window in Window.hpp, the effects in
// Fx.hpp, the analysis in Onset.hpp. What is written here without a source
// is marked (est.):
//
//   From the manuals
//     - six layers of 10 s, plus 3 s recorded past the end so that long
//       grains near the end do not drop out; omega chains the six under the
//       Scan knob [p.16];
//     - Capture records from the start of the layer until it is full or
//       Capture is pressed again; it keeps going if the layer knob moves
//       [p.12]; momentary, latching and retrigger modes of the Capture input,
//       latching or momentary button [p.13, p.58-59]; Accumulative Capture
//       pauses the record head instead of resetting it, and resets it when it
//       is paused past the 10 s mark [p.14]; Dub [p.28]; one Undo, then
//       Erase, with Shift + Strike [p.35]; a record destination lock [p.36];
//     - the continuous engine clocks a new grain every length / N, N set by
//       Intensity, even and synchronous to the left of the centre,
//       asynchronous to the right, off at both ends; 44 grains [p.18-19];
//     - the strike engine: one grain per press or trigger, 15 % louder, the
//       same parameters, 44 grains [p.20];
//     - each grain takes its layer, position, length, pitch, deviation,
//       window and direction when it starts and keeps them [p.16, p.20-24];
//     - grains go to Output 1 or Output 2 by coin toss; a stereo layer swaps
//       its sides by coin toss; Output 2 is normalled to Output 1, phase
//       inverted by default [p.11, p.38];
//     - Follow Mode: Scan sets the speed of a play head (1/20 to 20x), grains
//       spray behind it, the spray grows from nothing after a restart, a loop
//       of Hold length by default, Capture and Strike restart it [p.39-41,
//       p.61-62];
//     - Wavetable Mode at the anticlockwise end of Length: a single cycle of
//       the layer at Scan (and Spray), C at the centre of Pitch (130.813 Hz by
//       default), Intensity sets how often the cycle is taken again (fastest
//       at the centre [Manual 1.6 p.29]) and off at the ends, where Strike
//       plays short notes 15 % louder; Grain Direction sets how fast one
//       cycle glides into the next [p.42];
//     - the analysis and its six onset modes [p.26-29]; Hold 5 ms to 10 s;
//       the Pulse output, 5 V, 10 ms triggers or gates [p.23];
//     - the Mod CV: panning, hold, reverb (+5 V freezes, negative removes the
//       dry and shimmers), delay (80 ms to 1 s at 67 %, 25 ms to 1 ms at 99 %)
//       [p.31-32, p.43-46];
//     - the Phase switch: Output 2 inverted (default) or not; patched in mono
//       with the switch on, the dry signal cancels [Manual 1.6 p.30].
//   Choices made here (est.)
//     - the record head writes `new + dub x old`; a recording stopped early
//       leaves the rest of the layer as it was (the Lexer method keeps "the
//       tail of the previous material" [ref/MUS_thesis_Lexer_2012_excerpt.pdf p.1, thesis p.114]);
//     - a reverse grain plays the same stretch of the layer as a forward one,
//       backwards; grains wrap round the 13 s of the layer;
//     - grains are read with a cubic interpolation; the layers hold samples
//       at the engine rate;
//     - levelling: a grain is scaled by 1 / sqrt(N x mean(w^2)) so that the
//       cloud keeps its loudness, and the sum passes a soft saturation driven
//       up to +3.5 dB harder at full density ("additional saturation at
//       higher Intensity Knob settings" [p.19]);
//     - random timing: each interval between 0.25 and 1.75 of the mean;
//       random amplitude: 0.25 to 1;
//     - an onset-triggered recording lasts the Hold time ("minimum record
//       time" [p.28]);
//     - controls are read every 16 samples.
//
// Nothing here allocates memory after setSampleRate().
#pragma once

#include <vector>

#include "Common.hpp"
#include "Fx.hpp"
#include "Laws.hpp"
#include "Onset.hpp"
#include "Window.hpp"

namespace arbhar {

constexpr int kLayers = 6;
constexpr int kOmega = 6;  // the seventh position of the Layer knob
constexpr float kLayerSeconds = 10.f;  // [Manual p.16]
constexpr float kGuardSeconds = 3.f;   // [Manual p.16]
constexpr float kStrikeBoost = 1.15f;  // "15% louder" [Manual p.20]
constexpr float kPulseVolts = 5.f;     // [Manual p.23]
constexpr float kTriggerSeconds = 0.010f;  // [Manual p.23]
constexpr float kGateLow = 0.8f, kGateHigh = 1.6f;  // thresholds of the gate inputs (est.)
constexpr float kWavetableHz = 130.813f;  // C below middle C [Manual p.42]
constexpr int kStreamLeds = 24;  // LEDs drawn along the Granular Stream (est.)

enum ModTarget { MOD_PANNING = 0, MOD_HOLD = 1, MOD_REVERB = 2, MOD_DELAY = 3 };
enum OnsetMode { ONSET_ALPHA = 0, ONSET_BETA, ONSET_GAMMA, ONSET_DELTA, ONSET_EPSILON, ONSET_ZETA };
enum CaptureCvMode { CAPCV_MOMENTARY = 0, CAPCV_LATCHING = 1, CAPCV_RETRIGGER = 2 };
enum CaptureButtonMode { CAPBTN_LATCHING = 0, CAPBTN_MOMENTARY = 1 };
enum FollowScanCv { FSCV_SPEED = 0, FSCV_OFFSET = 1, FSCV_BOTH = 2 };

/** Everything the panel, the strip and the jacks give the engine for one
sample. Knobs are positions 0..1 (CV not added: the engine adds it). */
struct Frame {
	// The panel
	float scan = 0.5f, spray = 0.f, intensity = 0.5f, length = 0.5f;
	float pitch = 0.5f, pitchDev = 0.5f, window = 0.5f, direction = 0.f;
	int layer = 0;  // 0..5 = alpha..zeta, 6 = omega
	float dryWet = 0.5f, outLevel = 0.8f, inLevel = 0.3f, dub = 0.f;
	float sense = 0.5f, hold = 0.5f;
	bool capture = false, strike = false, shift = false;  // buttons, held
	// The strip (what the hardware sets with Shift combinations or preset.txt)
	float modOffset = 0.f;  // volts added to the Mod CV (Rack)
	int modTarget = MOD_REVERB;
	bool follow = false;
	int followSpeed = SPEED_BI;
	bool followLoop = true, loopHold = true;
	int followScanCv = FSCV_OFFSET;
	bool stereoInput = false, phaseCorrected = false, analogEmulation = true;
	int onsetMode = ONSET_ALPHA;
	int capCvMode = CAPCV_MOMENTARY, capButtonMode = CAPBTN_LATCHING;
	bool accumulative = false;
	int recLayer = 0;  // 0 = coupled to the Layer knob, 1..6 = locked
	bool randomTiming = true, randomAmp = false;
	int quantTable = QUANT_CHROMATIC;
	float wtSemis = 0.f;        // the wavetable centre, semitones from C (130.813 Hz)
	float strikeDelayMs = 10.f;  // the Strike CV delay [Manual p.60, p.64]
	bool strikeToTrig = false;
	bool trackHold = false;
	// The jacks
	float in = 0.f, onset = 0.f;
	bool inPatched = false, onsetPatched = false;
	float captureCv = 0.f, strikeCv = 0.f, voct = 0.f;
	float intensityCv = 0.f, lengthCv = 0.f, scanCv = 0.f;
	float sprayCv = 0.f, layerCv = 0.f, directionCv = 0.f, windowCv = 0.f;
	float pitchDevCv = 0.f, dubCv = 0.f, modCv = 0.f, dryWetCv = 0.f;
	bool out1Patched = true, out2Patched = true;
};

struct Output {
	float out1 = 0.f, out2 = 0.f, pulse = 0.f;
};

class Engine {
public:
	struct Layer {
		std::vector<float> lr;  // interleaved L R, `frames` frames
		bool content = false;
		bool stereo = false;
		uint32_t version = 0;  // changes whenever the audio changes
	};

	struct Grain {
		bool active = false;
		bool strike = false;
		bool reverse = false;
		bool stereo = false, swap = false;
		int layer = 0;
		int row = 32;
		double pos = 0.0, rate = 1.0;
		float len = 1.f, age = 0.f;
		float gain = 1.f;
		float g1 = 1.f, g2 = 0.f;  // mono layers: the gains to the two outputs
		float blend = 0.f;          // stereo layers: 0 = as recorded, 1 = mono
		float level = 0.f;          // the last window value (the display)
		float where = 0.f;          // 0..1 of the displayed range (the display)
	};

	struct Note {  // a struck note of the wavetable mode
		bool active = false;
		double phase = 0.0, inc = 1.0;
		float age = 0.f, len = 1.f;
		int row = 32;
	};

	// ------------------------------------------------------------------ state
	Layer layers[kLayers];
	std::vector<float> undoBuf;
	int undoLayer = -1;
	bool undoAvailable = false;
	float fs = 0.f;
	int frames = 0;      // the 13 s of a layer
	int scanFrames = 0;  // the 10 s that Scan covers

	WindowTable win;
	Reverb reverb;
	Delay delay;
	OnsetDetector onsetDet;
	Rng rng;

	Grain cont[kMaxContinuousGrains];
	Grain strk[kMaxStrikeGrains];
	double nextSpawn = 0.0;

	// Recording
	bool recording = false;
	int recIdx = 0;
	int recHead = 0;
	bool recByCv = false;
	double recOnsetLeft = 0.0;  // samples left of an onset-triggered take
	bool recByOnset = false;

	// Follow Mode
	bool lastFollow = false;
	bool playing = true;
	double phRel = 0.0, travelled = 0.0;
	double followStart = 0.0;
	double playhead = 0.0;  // in frames of the scanned range

	// Wavetable
	static constexpr int kMaxTable = 8192;
	std::vector<float> tableA, tableB;
	int tableLen = 367;
	float xfade = 1.f, xfadeRate = 1.f;
	double wtPhase = 0.0;
	double wtUpdateIn = 0.0;
	float wtDevSemis = 0.f;
	bool wtHasTable = false;
	Note notes[8];

	// Buttons and gates
	bool lastCapture = false, lastStrike = false, lastShift = false;
	bool capCvHigh = false, strikeCvHigh = false;
	bool shiftArmed = false;
	double strikeDelayLeft = -1.0;
	bool wantToggleAccumulative = false;  // read and cleared by the module

	// Analysis and pulse output
	bool onsetArmed = true;
	double unarmLeft = 0.0;
	double pulseLeft = 0.0, gateLeft = 0.0;

	// Track and Hold [Manual p.33]
	bool lastTrackHold = false;
	float heldWindow = 0.5f, heldPitchSemis = 0.f, heldPitchDev = 0.5f, heldIntensity = 0.5f;
	bool pitchLatched = false;
	float latchKnob = 0.5f, latchSemis = 0.f;

	// Filters of the inputs and the controls
	float dcIn[2] = {}, dcInY[2] = {};
	float dcOnset = 0.f, dcOnsetY = 0.f;
	float dcA = 0.999f;
	Slew dryS, wetS, outS;
	int block = 0;

	// Resolved controls (every 16 samples)
	struct Resolved {
		IntensityLaw law;
		float scan = 0.5f, spray = 0.f, lenSec = 0.75f, wtMix = 0.f;
		float pitchSemis = 0.f, dev = 0.5f, window = 0.5f, dirProb = 0.f;
		int layerSel = 0;
		float dry = 0.707f, wet = 0.707f, out = 1.f, inGain = 1.f, senseGain = 1.f;
		float dub = 0.f, holdSec = 2.5f, mod = 0.f;
		float speed = 0.f, offset = 0.f;
		float cloudGain = 1.f, drive = 1.f;
	} rv;

	// Display (read by the module, written here)
	float stream[kStreamLeds] = {};
	float inputLed = 0.f;
	bool lastGrainFwd = false, lastGrainRev = false;
	float dirFwd = 0.f, dirRev = 0.f;          // white: continuous grains
	float dirFwdStrike = 0.f, dirRevStrike = 0.f;  // amber: strike grains
	int displayLayer = 0;
	float displayScan = 0.f, displayLen = 0.f, displayRec = -1.f, displayPlay = -1.f;

	Engine() {
		rng.seed(1);
		tableA.assign(kMaxTable + 4, 0.f);
		tableB.assign(kMaxTable + 4, 0.f);
	}

	// ------------------------------------------------------------ the layers

	void setSampleRate(float sr) {
		if (sr <= 0.f || sr == fs)
			return;
		float old = fs;
		int oldFrames = frames;
		fs = sr;
		frames = (int) std::lround((kLayerSeconds + kGuardSeconds) * fs);
		scanFrames = (int) std::lround(kLayerSeconds * fs);
		for (int i = 0; i < kLayers; i++) {
			Layer& L = layers[i];
			if (L.content && oldFrames > 0) {
				// The layer keeps its audio: resampled (linear) to the new rate.
				std::vector<float> n((size_t) frames * 2, 0.f);
				double step = (double) old / fs;
				for (int k = 0; k < frames; k++) {
					double p = k * step;
					int i0 = (int) p;
					if (i0 + 1 >= oldFrames)
						break;
					float f = (float) (p - i0);
					for (int c = 0; c < 2; c++)
						n[2 * k + c] = L.lr[2 * i0 + c] + f * (L.lr[2 * (i0 + 1) + c] - L.lr[2 * i0 + c]);
				}
				L.lr.swap(n);
				L.version++;
			}
			else
				L.lr.assign((size_t) frames * 2, 0.f);
		}
		undoBuf.assign((size_t) frames * 2, 0.f);
		undoAvailable = false;
		reverb.setSampleRate(fs);
		delay.setSampleRate(fs);
		onsetDet.setSampleRate(fs);
		dcA = 1.f - 2.f * kPi * 5.f / fs;  // the AC coupling of the inputs, 5 Hz (est.)
		recording = false;
		for (auto& g : cont)
			g.active = false;
		for (auto& g : strk)
			g.active = false;
	}

	/** Erases a layer [Manual p.35]. */
	void erase(int i) {
		if (i < 0 || i >= kLayers)
			return;
		Layer& L = layers[i];
		std::fill(L.lr.begin(), L.lr.end(), 0.f);
		L.content = false;
		L.stereo = false;
		L.version++;
		if (recording && recIdx == i)
			recording = false;
		if (undoLayer == i)
			undoAvailable = false;
	}

	/** Undo: back to the layer as it was before the last recording over
	existing audio [Manual p.35]. */
	bool undo() {
		if (!undoAvailable || undoLayer < 0)
			return false;
		Layer& L = layers[undoLayer];
		L.lr.swap(undoBuf);
		L.content = true;
		L.version++;
		undoAvailable = false;
		if (recording && recIdx == undoLayer)
			recording = false;
		return true;
	}

	/** Replaces a layer with audio already at the engine rate (`lr` has
	`frames` frames or fewer; it is swapped in, the old content comes back in
	`lr`). Call from the audio thread. */
	void swapLayer(int i, std::vector<float>& lr, bool stereo) {
		if (i < 0 || i >= kLayers)
			return;
		lr.resize((size_t) frames * 2, 0.f);
		Layer& L = layers[i];
		L.lr.swap(lr);
		L.content = true;
		L.stereo = stereo;
		L.version++;
		if (recording && recIdx == i)
			recording = false;
		if (undoLayer == i)
			undoAvailable = false;
	}

	/** The layer the record head writes to: the lock if one is set
	[Manual p.36], else the selected one; on omega, the layer under Scan
	[Manual p.16]. */
	int recordTarget() const {
		if (rv.layerSel == kOmega)
			return clampi((int) (rv.scan * kLayers), 0, kLayers - 1);
		return rv.layerSel;
	}

	// --------------------------------------------------------- the recording

	void startRecording(const Frame& f, bool fromStart) {
		int idx = f.recLayer >= 1 ? f.recLayer - 1 : recordTarget();
		bool resume = f.accumulative && !fromStart && idx == recIdx && recHead > 0 && recHead < scanFrames;
		Layer& L = layers[idx];
		if (L.content) {
			// One undo [Manual p.35]: the layer as it was.
			std::copy(L.lr.begin(), L.lr.end(), undoBuf.begin());
			undoLayer = idx;
			undoAvailable = true;
		}
		else if (undoLayer == idx)
			undoAvailable = false;
		recIdx = idx;
		if (!resume)
			recHead = 0;
		recording = true;
		recByCv = false;
		recByOnset = false;
		if (f.stereoInput)
			L.stereo = true;
		else if (!L.content)
			L.stereo = false;
		L.content = true;
		// "start recording and simultaneously trigger the playback from the
		// start of the layer" in Follow Mode [Manual p.40]
		if (f.follow)
			restartPlayback();
	}

	void stopRecording() {
		if (!recording)
			return;
		recording = false;
		recByOnset = false;
		layers[recIdx].version++;
	}

	void restartPlayback() {
		phRel = 0.0;
		travelled = 0.0;
		playing = true;
	}

	// ----------------------------------------------------------- the grains

	/** The position of the scanned range (frames) at which a new grain or
	wavetable cycle starts: Scan plus Spray, or the Follow play head minus
	Spray. */
	double grainStart(double range, float sprayU, float dirSign) {
		if (lastFollow) {
			// Spray reaches back from the play head, never past where the play
			// head started [Manual p.40].
			double back = sprayOffset(rv.spray, sprayU) * range;
			back = std::min(back, travelled);
			double p = playhead - dirSign * back;
			p = std::fmod(p, range);
			if (p < 0)
				p += range;
			return p;
		}
		double p = (rv.scan + sprayOffset(rv.spray, sprayU)) * range;
		// Spray past the end of the layer wraps round [Manual p.23].
		p = std::fmod(p, range);
		if (p < 0)
			p += range;
		return p;
	}

	double scannedRange() const {
		return rv.layerSel == kOmega ? (double) scanFrames * kLayers : (double) scanFrames;
	}

	void layerAndLocal(double p, int& layer, double& local) const {
		if (rv.layerSel == kOmega) {
			layer = clampi((int) (p / scanFrames), 0, kLayers - 1);
			local = p - (double) layer * scanFrames;
		}
		else {
			layer = rv.layerSel;
			local = p;
		}
	}

	/** The pitch deviation of one grain, in semitones [Manual p.24-25]. */
	float drawDeviation(const Frame& f, float x) {
		if (x < 0.5f - 0.01f)
			return randomDeviationSpan(x) * rng.bi();
		int stage = deviationStage(x);
		if (stage == 0)
			return 0.f;
		int down, up;
		deviationInterval(f.quantTable, stage, down, up);
		float u = rng.uni();
		// The lower interval, none, or the upper one: a third each (est.).
		return u < 1.f / 3.f ? (float) down : (u < 2.f / 3.f ? 0.f : (float) up);
	}

	/** Where a grain goes [Manual p.11, p.43-44]: the coin toss, changed by the
	Mod CV in the panning configuration. */
	void place(Grain& g, const Frame& f) {
		bool coin = rng.coin(0.5f);
		float pan = coin ? -1.f : 1.f;  // -1 = Output 1
		g.swap = !coin;
		g.blend = 0.f;
		if (f.modTarget == MOD_PANNING) {
			float c = clampf(rv.mod, -5.f, 5.f);
			if (c > 0.f) {
				// "the stereo spread is reduced gradually, until ... a full mono mix"
				float k = c / 5.f;
				pan *= 1.f - k;
				g.blend = k;
			}
			else if (c > -2.5f) {
				// "an increasingly random deviation from the left and right
				// extremes ... until a fully random equal power distribution"
				float d = -c / 2.5f;
				pan *= 1.f - d * rng.uni() * 2.f;
				g.blend = d * rng.uni();
			}
			else {
				// "the coin-toss distribution is switched off and a gradually
				// reduced random deviation leads eventually in a fixed stereo
				// distribution"
				float e = (-c - 2.5f) / 2.5f;
				pan = rng.bi() * (1.f - e);
				g.swap = false;
				g.blend = (1.f - e) * rng.uni();
			}
		}
		// Equal power (est.)
		float a = (pan + 1.f) * 0.25f * kPi;
		g.g1 = std::cos(a);
		g.g2 = std::sin(a);
	}

	void spawn(Grain& g, const Frame& f, bool strike) {
		double range = scannedRange();
		bool reverse = rng.uni() < rv.dirProb;
		float dirSign = 1.f;
		if (lastFollow && rv.speed < 0.f)
			dirSign = -1.f;
		double p = grainStart(range, rng.uni(), dirSign);
		int layer;
		double local;
		layerAndLocal(p, layer, local);
		float semis = rv.pitchSemis + drawDeviation(f, rv.dev);
		double rate = std::pow(2.0, semis / 12.0);
		float len = std::max(2.f, rv.lenSec * fs);
		g.active = true;
		g.strike = strike;
		g.reverse = reverse;
		g.layer = layer;
		g.stereo = layers[layer].stereo;
		g.row = WindowTable::rowOf(rv.window);
		g.len = len;
		g.age = 0.f;
		g.rate = reverse ? -rate : rate;
		// A reverse grain plays the same stretch backwards (est.).
		g.pos = reverse ? local + (len - 1.f) * rate : local;
		g.where = (float) (p / range);
		float amp = 1.f;
		if (!strike && rv.law.random && f.randomAmp)
			amp = 0.25f + 0.75f * rng.uni();
		g.gain = amp * (strike ? kStrikeBoost * (rv.law.active ? rv.cloudGain : 1.f) : rv.cloudGain);
		place(g, f);
		if (strike) {
			(reverse ? dirRevStrike : dirFwdStrike) = 1.f;
		}
		else {
			(reverse ? dirRev : dirFwd) = 1.f;
		}
		// A trigger at the Pulse output with every grain, in the alpha and
		// gamma onset modes [Manual p.29]
		int om = effectiveOnsetMode(f);
		if (om == ONSET_ALPHA || om == ONSET_GAMMA)
			pulseLeft = std::max(pulseLeft, (double) kTriggerSeconds * fs);
	}

	/** In Stereo Input Mode the onset no longer starts a recording: alpha and
	beta act as gamma and delta [Manual p.29]. */
	int effectiveOnsetMode(const Frame& f) const {
		if (f.stereoInput && f.onsetMode == ONSET_ALPHA)
			return ONSET_GAMMA;
		if (f.stereoInput && f.onsetMode == ONSET_BETA)
			return ONSET_DELTA;
		return f.onsetMode;
	}

	inline void readLayer(const Layer& L, double pos, float& l, float& r) const {
		// Wraps round the 13 s of the layer (est.)
		int n = frames;
		double fl = std::floor(pos);
		float t = (float) (pos - fl);
		const float* d = L.lr.data();
		int i1 = (int) fl;
		if (i1 >= 1 && i1 + 2 < n) {
			const float* p = d + 2 * (i1 - 1);
			l = hermite(p[0], p[2], p[4], p[6], t);
			r = hermite(p[1], p[3], p[5], p[7], t);
			return;
		}
		i1 %= n;
		if (i1 < 0)
			i1 += n;
		int i0 = i1 == 0 ? n - 1 : i1 - 1;
		int i2 = i1 + 1 >= n ? 0 : i1 + 1;
		int i3 = i2 + 1 >= n ? 0 : i2 + 1;
		l = hermite(d[2 * i0], d[2 * i1], d[2 * i2], d[2 * i3], t);
		r = hermite(d[2 * i0 + 1], d[2 * i1 + 1], d[2 * i2 + 1], d[2 * i3 + 1], t);
	}

	/** One grain, one sample: adds to the two outputs. */
	inline void runGrain(Grain& g, float& o1, float& o2) {
		float w = win.at(g.row, g.age / g.len);
		g.level = w;
		float l, r;
		readLayer(layers[g.layer], g.pos, l, r);
		float a = w * g.gain;
		if (g.stereo) {
			float x1 = g.swap ? r : l, x2 = g.swap ? l : r;
			float m = 0.5f * (x1 + x2);
			o1 += a * (x1 + g.blend * (m - x1));
			o2 += a * (x2 + g.blend * (m - x2));
		}
		else {
			o1 += a * g.g1 * l;
			o2 += a * g.g2 * l;
		}
		g.pos += g.rate;
		g.age += 1.f;
		if (g.age >= g.len)
			g.active = false;
	}

	// ------------------------------------------------------- wavetable mode

	/** Takes a new single cycle from the layer [Manual p.42]: `tableLen`
	samples at the grain start, the last quarter crossfaded with what came
	before the start so that the loop has no step (est.), its mean removed. */
	void takeCycle(const Frame& f) {
		double range = scannedRange();
		double p = grainStart(range, rng.uni(), 1.f);
		int layer;
		double local;
		layerAndLocal(p, layer, local);
		const Layer& L = layers[layer];
		int n = tableLen;
		int q = std::max(1, n / 4);
		int s = (int) local;
		// Swap: the table that was playing becomes the old one.
		tableA.swap(tableB);
		double mean = 0.0;
		for (int i = 0; i < n; i++) {
			float l, r;
			readLayer(L, (double) s + i, l, r);
			float v = 0.5f * (l + r);
			if (i >= n - q) {
				float l2, r2;
				readLayer(L, (double) s + i - n, l2, r2);
				float fr = (float) (i - (n - q) + 1) / q;
				v = (1.f - fr) * v + fr * 0.5f * (l2 + r2);
			}
			tableB[i] = v;
			mean += v;
		}
		mean /= n;
		for (int i = 0; i < n; i++)
			tableB[i] -= (float) mean;
		for (int i = n; i < n + 4; i++)
			tableB[i] = tableB[i - n];
		if (!wtHasTable) {
			std::copy(tableB.begin(), tableB.begin() + n + 4, tableA.begin());
			wtHasTable = true;
		}
		// A new cycle glides in; Grain Direction sets how fast: 5 ms to 1 s
		// (est.) [Manual p.42]
		float glide = 0.005f * std::pow(200.f, clampf(f.direction + f.directionCv / 10.f, 0.f, 1.f));
		xfade = 0.f;
		xfadeRate = 1.f / std::max(1.f, glide * fs);
		wtDevSemis = drawDeviation(f, rv.dev);
	}

	inline float readTable(const std::vector<float>& t, double ph) const {
		int i = (int) ph;
		float fr = (float) (ph - i);
		int n = tableLen;
		int i0 = i == 0 ? n - 1 : i - 1;
		return hermite(t[i0], t[i], t[i + 1], t[i + 2], fr);
	}

	inline float wavetableSample(double ph) {
		float b = readTable(tableB, ph);
		if (xfade >= 1.f)
			return b;
		float a = readTable(tableA, ph);
		return a + xfade * (b - a);
	}

	// ------------------------------------------------------------- controls

	void resolve(const Frame& f) {
		Resolved& r = rv;
		// Track and Hold [Manual p.33]: window, pitch, deviation and intensity
		// only change when it is let go; the pitch knob then moves in
		// semitones.
		float knobSemis = pitchKnobSemis(f.pitch);
		if (f.trackHold && !lastTrackHold) {
			heldWindow = r.window;
			heldPitchSemis = pitchLatched ? latchSemis : knobSemis;
			heldPitchDev = f.pitchDev;
			heldIntensity = f.intensity;
		}
		if (!f.trackHold && lastTrackHold) {
			pitchLatched = true;
			latchKnob = f.pitch;
			latchSemis = std::round(knobSemis);
		}
		lastTrackHold = f.trackHold;
		if (pitchLatched && std::fabs(f.pitch - latchKnob) > 0.004f)
			pitchLatched = false;
		float useSemis = f.trackHold ? heldPitchSemis : (pitchLatched ? latchSemis : knobSemis);
		float useWindow = f.trackHold ? heldWindow : clampf(f.window + f.windowCv / 10.f, 0.f, 1.f);
		float useDev = f.trackHold ? heldPitchDev : f.pitchDev;
		float useInt = f.trackHold ? heldIntensity : f.intensity;

		r.law = intensityLaw(useInt + f.intensityCv / 10.f);
		float lenX = f.length + f.lengthCv / 10.f;
		r.lenSec = lengthSeconds(lenX);
		r.wtMix = wavetableMix(lenX);
		r.pitchSemis = useSemis + 12.f * f.voct;
		r.dev = clampf(useDev + f.pitchDevCv / 10.f, 0.f, 1.f);
		r.window = useWindow;
		r.dirProb = clampf(f.direction + f.directionCv / 10.f, 0.f, 1.f);
		r.spray = clampf(f.spray + f.sprayCv / 10.f, 0.f, 1.f);

		// Layer: the knob, and the CV in steps of a layer, two turns of the six
		// for 5 V [Manual p.30]. On omega the CV does nothing (est.).
		int sel = clampi(f.layer, 0, kOmega);
		if (sel != kOmega) {
			int steps = (int) std::lround(f.layerCv * 12.f / 5.f);
			sel = ((sel + steps) % kLayers + kLayers) % kLayers;
		}
		r.layerSel = sel;

		r.mod = clampf(f.modCv + f.modOffset, -5.f, 5.f);
		float holdX = f.hold + (f.modTarget == MOD_HOLD ? r.mod / 10.f : 0.f);
		r.holdSec = holdSeconds(holdX);

		// Scan [Manual p.22]: the CV, +/-5 V, covers the layer from the centre.
		if (f.follow) {
			float speedX = f.scan;
			if (f.followScanCv != FSCV_OFFSET)
				speedX += f.scanCv / 10.f;
			int mode = f.followSpeed;
			// Without the loop there is no bidirectional speed [Manual p.62].
			if (!f.followLoop && mode == SPEED_BI)
				mode = SPEED_UNI;
			r.speed = followSpeed(speedX, mode);
			r.offset = f.followScanCv != FSCV_SPEED ? f.scanCv / 10.f : 0.f;
			r.scan = clampf(r.offset < 0.f ? r.offset + 1.f : r.offset, 0.f, 1.f);
		}
		else {
			r.scan = clampf(f.scan + f.scanCv / 10.f, 0.f, 1.f);
			r.speed = 0.f;
			r.offset = 0.f;
		}

		dryWetGains(f.dryWet + f.dryWetCv / 10.f, r.dry, r.wet);
		r.out = outputGain(f.outLevel);
		r.inGain = inputGain(f.inLevel);
		// In Stereo Input Mode, Sense is the level of the right input, matched
		// with the Input knob at 12:00 [Manual p.26]: the same law (est.).
		r.senseGain = inputGain(f.sense);
		r.dub = dubGain(f.dub + f.dubCv / 10.f);

		int row = WindowTable::rowOf(r.window);
		float n = r.law.active ? r.law.grains : 1.f;
		r.cloudGain = 1.f / std::sqrt(std::max(1.f, n * win.meanSquare[row]));
		r.drive = 1.f + 0.5f * (r.law.active ? r.law.grains / kMaxContinuousGrains : 0.f);
	}

	// --------------------------------------------------------------- process

	void process(const Frame& f, Output& out) {
		if (fs <= 0.f)
			setSampleRate(48000.f);
		if (block <= 0) {
			resolve(f);
			block = 16;
		}
		block--;

		// ---- inputs: AC coupled, level, limiter [Manual p.10]
		auto dc = [this](float x, float& xm1, float& y) {
			y = x - xm1 + dcA * y;
			xm1 = x;
			return y;
		};
		// The condenser microphone has no counterpart in Rack: with nothing
		// patched, the input is silent.
		float rawL = f.inPatched ? f.in : (f.onsetPatched && !f.stereoInput ? f.onset : 0.f);
		float acL = dc(rawL, dcIn[0], dcInY[0]);
		float acR = 0.f;
		float inL = inputLimiter(rv.inGain * acL);
		float inR = inL;
		if (f.stereoInput) {
			float rawR = f.onsetPatched ? f.onset : 0.f;
			acR = dc(rawR, dcIn[1], dcInY[1]);
			float v = rv.senseGain * acR;
			// Analogue Emulation: the limiter on the Onset input too [p.58]
			inR = f.analogEmulation ? inputLimiter(v) : clampf(v, -10.f, 10.f);
		}
		float lvl = std::max(std::fabs(inL), std::fabs(inR)) / 5.f;
		inputLed = std::max(lvl, inputLed * 0.9995f);

		// ---- buttons and gates
		bool capPress = f.capture && !lastCapture;
		bool capRelease = !f.capture && lastCapture;
		bool strikePress = f.strike && !lastStrike;
		bool shiftPress = f.shift && !lastShift;
		lastCapture = f.capture;
		lastStrike = f.strike;
		lastShift = f.shift;
		// Shift is held on the hardware; here a press arms it until the next
		// Strike or Capture (a mouse cannot hold two buttons).
		if (shiftPress)
			shiftArmed = !shiftArmed;

		if (f.follow != lastFollow) {
			lastFollow = f.follow;
			restartPlayback();
		}

		if (capPress && shiftArmed) {
			// Capture + Shift: Accumulative Capture Mode on or off [Manual p.14]
			shiftArmed = false;
			wantToggleAccumulative = true;
		}
		else if (f.capButtonMode == CAPBTN_MOMENTARY) {
			if (capPress && !recording)
				startRecording(f, false);
			if (capRelease && recording && !recByCv)
				stopRecording();
		}
		else if (capPress) {
			if (recording)
				stopRecording();
			else
				startRecording(f, false);
		}

		bool capHigh = capCvHigh ? f.captureCv > kGateLow : f.captureCv >= kGateHigh;
		bool capRise = capHigh && !capCvHigh, capFall = !capHigh && capCvHigh;
		capCvHigh = capHigh;
		if (f.capCvMode == CAPCV_MOMENTARY) {
			if (capRise && !recording) {
				startRecording(f, false);
				recByCv = true;
			}
			if (capFall && recording && recByCv)
				stopRecording();
		}
		else if (f.capCvMode == CAPCV_LATCHING) {
			if (capRise) {
				if (recording)
					stopRecording();
				else
					startRecording(f, false);
			}
		}
		else if (capRise && recording) {
			// Retrigger: restarts the record head, "but will not interfere with
			// the recording state" [Manual p.13]
			recHead = 0;
			if (f.follow)
				restartPlayback();
		}

		bool strikeEvent = false;
		if (strikePress) {
			if (shiftArmed) {
				// Shift + Strike: Undo, else Erase [Manual p.35]
				shiftArmed = false;
				int cur = rv.layerSel == kOmega ? recordTarget() : rv.layerSel;
				if (!(undoAvailable && undoLayer == cur && undo()))
					erase(cur);
			}
			else {
				strikeEvent = true;
				if (f.onsetMode == ONSET_EPSILON || f.strikeToTrig)
					pulseLeft = std::max(pulseLeft, (double) kTriggerSeconds * fs);
			}
		}
		bool sHigh = strikeCvHigh ? f.strikeCv > kGateLow : f.strikeCv >= kGateHigh;
		if (sHigh && !strikeCvHigh) {
			// The Strike CV is read late by the configured delay [Manual p.60]
			double d = f.strikeDelayMs * 0.001 * fs;
			if (d < 1.0)
				strikeEvent = true;
			else
				strikeDelayLeft = d;
		}
		strikeCvHigh = sHigh;
		if (strikeDelayLeft >= 0.0) {
			strikeDelayLeft -= 1.0;
			if (strikeDelayLeft < 0.0)
				strikeEvent = true;
		}

		// ---- the analysis [Manual p.26-29]
		float ana = f.stereoInput ? 0.5f * (acL + acR) : (f.onsetPatched ? dc(f.onset, dcOnset, dcOnsetY) : acL);
		// In Rack the microphone normalled to the Onset input is missing: with
		// Onset unpatched, the analysis listens to the Input instead (as the
		// microphone would hear what is played into the module).
		bool attack = onsetDet.process(ana, onsetThresholdDb(f.sense));
		if (!onsetArmed) {
			unarmLeft -= 1.0;
			if (unarmLeft <= 0.0)
				onsetArmed = true;
		}
		int om = effectiveOnsetMode(f);
		if (attack && onsetArmed) {
			onsetArmed = false;
			unarmLeft = rv.holdSec * fs;
			switch (om) {
				case ONSET_ALPHA:
				case ONSET_BETA:
					if (!recording) {
						startRecording(f, true);
						recByOnset = true;
						recOnsetLeft = rv.holdSec * fs;
					}
					else if (f.follow)
						restartPlayback();
					if (om == ONSET_BETA)
						gateLeft = rv.holdSec * fs;
					break;
				case ONSET_GAMMA:
					pulseLeft = std::max(pulseLeft, (double) kTriggerSeconds * fs);
					if (f.follow)
						restartPlayback();
					break;
				case ONSET_DELTA:
					gateLeft = rv.holdSec * fs;
					if (f.follow)
						restartPlayback();
					break;
				default:
					break;
			}
		}

		// ---- the record head
		if (recording) {
			Layer& L = layers[recIdx];
			size_t k = (size_t) recHead * 2;
			float dg = rv.dub;
			L.lr[k] = inL + dg * L.lr[k];
			L.lr[k + 1] = inR + dg * L.lr[k + 1];
			recHead++;
			if (recByOnset) {
				recOnsetLeft -= 1.0;
				if (recOnsetLeft <= 0.0)
					stopRecording();
			}
			// The layer is full: 10 s and the 3 s past the end [Manual p.12, p.16]
			if (recHead >= frames) {
				stopRecording();
				recHead = 0;
			}
		}
		else if (f.accumulative && recHead >= scanFrames) {
			// Paused past the 10 s mark: back to the start [Manual p.14]
			recHead = 0;
		}

		// ---- Follow Mode play head [Manual p.39-41]
		double range = scannedRange();
		if (f.follow) {
			if (strikeEvent) {
				restartPlayback();
				strikeEvent = false;
			}
			followStart = rv.offset * range;
			double loopLen = f.followLoop ? (f.loopHold ? std::min(range, (double) rv.holdSec * fs) : range) : range;
			loopLen = std::max(loopLen, 16.0);
			if (playing) {
				phRel += rv.speed;
				travelled += std::fabs(rv.speed);
				bool eoc = false;
				if (phRel >= loopLen || phRel < 0.0) {
					if (f.followLoop) {
						phRel = std::fmod(phRel, loopLen);
						if (phRel < 0.0)
							phRel += loopLen;
						eoc = true;
					}
					else {
						phRel = clampf((float) phRel, 0.f, (float) loopLen);
						playing = false;
						eoc = true;
					}
				}
				if (eoc && f.onsetMode == ONSET_ZETA)
					pulseLeft = std::max(pulseLeft, (double) kTriggerSeconds * fs);
			}
			playhead = std::fmod(followStart + phRel, range);
			if (playhead < 0.0)
				playhead += range;
		}

		// ---- the continuous engine [Manual p.18]
		bool grainsOn = rv.wtMix < 1.f && (!f.follow || playing);
		if (rv.law.active && grainsOn) {
			nextSpawn -= 1.0;
			if (nextSpawn <= 0.0) {
				for (auto& g : cont) {
					if (!g.active) {
						spawn(g, f, false);
						break;
					}
				}
				double interval = rv.lenSec * fs / rv.law.grains;
				// Asynchronous to the right of the centre [Manual p.19, p.63]
				if (rv.law.random && f.randomTiming)
					interval *= 0.25 + 1.5 * rng.uni();
				nextSpawn += std::max(1.0, interval);
			}
		}
		else
			nextSpawn = 0.0;

		// ---- the strike engine [Manual p.20]
		if (strikeEvent) {
			if (rv.wtMix < 1.f) {
				Grain* slot = nullptr;
				for (auto& g : strk)
					if (!g.active) {
						slot = &g;
						break;
					}
				if (!slot) {
					// All 44 sound: the oldest gives way (est.)
					slot = &strk[0];
					for (auto& g : strk)
						if (g.age / g.len > slot->age / slot->len)
							slot = &g;
				}
				spawn(*slot, f, true);
				slot->gain *= 1.f - rv.wtMix;
			}
			if (rv.wtMix > 0.f && wtHasTable) {
				Note* n = &notes[0];
				for (auto& m : notes)
					if (!m.active) {
						n = &m;
						break;
					}
				n->active = true;
				n->phase = 0.0;
				n->inc = std::pow(2.0, (rv.pitchSemis + drawDeviation(f, rv.dev)) / 12.0);
				n->age = 0.f;
				// A "short note" [Manual p.42]: 0.5 s with the grain window as
				// its envelope (est.)
				n->len = 0.5f * fs;
				n->row = WindowTable::rowOf(rv.window);
			}
		}

		// ---- the grains
		float g1 = 0.f, g2 = 0.f;
		for (auto& g : cont)
			if (g.active)
				runGrain(g, g1, g2);
		for (auto& g : strk)
			if (g.active)
				runGrain(g, g1, g2);
		float wet1 = 6.f * std::tanh(rv.drive * g1 / 6.f);
		float wet2 = 6.f * std::tanh(rv.drive * g2 / 6.f);

		// ---- the wavetable [Manual p.42]
		if (rv.wtMix > 0.f) {
			float fc = kWavetableHz * std::pow(2.f, f.wtSemis / 12.f);
			int want = clampi((int) std::lround(fs / fc), 16, kMaxTable);
			if (want != tableLen) {
				tableLen = want;
				wtHasTable = false;
			}
			wtUpdateIn -= 1.0;
			if (!wtHasTable || (rv.law.active && wtUpdateIn <= 0.0)) {
				takeCycle(f);
				// Fastest at the centre of Intensity [Manual 1.6 p.29]: every
				// 5 ms there, every 0.5 s at the ends (est.)
				float side = std::fabs(clampf(f.intensity + f.intensityCv / 10.f, 0.f, 1.f) - 0.5f) / 0.5f;
				wtUpdateIn = 0.005 * std::pow(100.0, side) * fs;
			}
			if (xfade < 1.f)
				xfade = std::min(1.f, xfade + xfadeRate);
			float w = 0.f;
			double n = tableLen;
			if (rv.law.active) {
				double inc = std::pow(2.0, (rv.pitchSemis + wtDevSemis) / 12.0);
				wtPhase += inc;
				wtPhase = std::fmod(wtPhase, n);
				w += wavetableSample(wtPhase);
			}
			for (auto& m : notes) {
				if (!m.active)
					continue;
				float e = win.at(m.row, m.age / m.len);
				m.phase = std::fmod(m.phase + m.inc, n);
				w += kStrikeBoost * e * wavetableSample(m.phase);
				m.age += 1.f;
				if (m.age >= m.len)
					m.active = false;
			}
			// One voice to both outputs (est.)
			wet1 = (1.f - rv.wtMix) * wet1 + rv.wtMix * w;
			wet2 = (1.f - rv.wtMix) * wet2 + rv.wtMix * w;
		}
		else {
			for (auto& m : notes)
				m.active = false;
		}

		// ---- dry and wet [Manual p.11]
		float kc = onePoleCoeff(0.01f, fs);
		float dg = dryS.run(rv.dry, kc), wg = wetS.run(rv.wet, kc);
		// The dry signal is on both outputs (the 1.6 manual warns that it can
		// cancel when they are summed [Manual 1.6 p.30]); a mono input goes to
		// each at -3 dB, so that the normalled Output 1 alone carries it at
		// +3 dB and a stereo pair hears it in the centre (est.).
		float dry1 = f.stereoInput ? inL : 0.7071f * inL;
		float dry2 = f.stereoInput ? inR : 0.7071f * inL;
		float ch1 = dg * dry1 + wg * wet1;
		float ch2 = dg * dry2 + wg * wet2;

		// ---- the Mod CV effects [Manual p.31-32, p.45-46]
		float c = rv.mod;
		if (f.modTarget == MOD_REVERB) {
			float a = std::fabs(c);
			float t60 = 0.8f * std::pow(40.f, a / 5.f);  // 0.8 s to 32 s (est.)
			bool freeze = a >= 4.9f;                     // "freezes at +5V"
			float wl, wr;
			reverb.process(ch1, ch2, t60, freeze, c < 0.f ? a / 5.f : 0.f, wl, wr);
			if (c > 0.05f) {
				float amt = 0.8f * std::min(1.f, c / 1.5f);  // (est.)
				ch1 += amt * wl;
				ch2 += amt * wr;
			}
			else if (c < -0.05f) {
				// "Negative voltage omits the dry signal and only allows the
				// wet signal to pass"
				ch1 = 1.4f * wl;
				ch2 = 1.4f * wr;
			}
		}
		else if (f.modTarget == MOD_DELAY) {
			float a = std::fabs(c);
			float secs, fb, cut;
			if (c >= 0.f) {
				secs = 0.08f * std::pow(12.5f, a / 5.f);  // 80 ms to 1 s
				fb = 0.67f;
				cut = 7000.f;
			}
			else {
				secs = 0.025f * std::pow(1.f / 25.f, a / 5.f);  // 25 ms to 1 ms
				fb = 0.99f;
				cut = 9000.f;
			}
			float amt = std::min(1.f, a / 0.5f);  // (est.)
			float wl, wr;
			if (f.stereoInput) {
				delay.process(ch1, ch2, secs, fb, cut, wl, wr);
				// "a fixed mix of the stereo dry signal and the wet signal"
				ch1 += 0.7f * amt * wl;
				ch2 += 0.7f * amt * wr;
			}
			else {
				float m = 0.5f * (ch1 + ch2);
				delay.process(m, m, secs, fb, cut, wl, wr);
				if (f.out1Patched && f.out2Patched) {
					// Output 1 the dry signal, Output 2 the echoes only
					ch1 = ch1 + ch2;
					ch2 = amt * 2.f * wl;
				}
				else {
					ch1 = ch1 + ch2 + amt * 2.f * wl;
					ch2 = 0.f;
				}
			}
		}

		// ---- output level, Output 2 and its normalling [Manual p.11, p.38]
		float og = outS.run(rv.out, kc);
		ch1 *= og;
		ch2 *= og;
		float o2 = f.phaseCorrected ? ch2 : -ch2;
		// The normalled sum subtracts Output 2: with the inverted Output 2
		// this is ch1 + ch2; with the switch on, the dry signal cancels, as
		// the 1.6 manual warns [Manual 1.6 p.30] (the circuit itself is not
		// published: this is how it is read here).
		float o1 = f.out2Patched ? ch1 : ch1 - o2;
		out.out1 = 10.f * std::tanh(finite(o1) / 10.f);
		out.out2 = 10.f * std::tanh(finite(o2) / 10.f);

		// ---- Pulse output
		if (pulseLeft > 0.0)
			pulseLeft -= 1.0;
		if (gateLeft > 0.0)
			gateLeft -= 1.0;
		out.pulse = (pulseLeft > 0.0 || gateLeft > 0.0) ? kPulseVolts : 0.f;

		// ---- the display, every 64 samples
		if ((displayTick++ & 63) == 0)
			updateDisplay();
	}

	int displayTick = 0;

	void updateDisplay() {
		for (int i = 0; i < kStreamLeds; i++)
			stream[i] *= 0.85f;
		auto add = [this](const Grain& g) {
			int i = clampi((int) (g.where * kStreamLeds), 0, kStreamLeds - 1);
			stream[i] = std::max(stream[i], g.level * std::min(1.f, g.gain * 2.f));
		};
		for (auto& g : cont)
			if (g.active)
				add(g);
		for (auto& g : strk)
			if (g.active)
				add(g);
		dirFwd *= 0.8f;
		dirRev *= 0.8f;
		dirFwdStrike *= 0.8f;
		dirRevStrike *= 0.8f;
		double range = scannedRange();
		displayLayer = rv.layerSel == kOmega ? clampi((int) (rv.scan * kLayers), 0, kLayers - 1) : rv.layerSel;
		displayScan = lastFollow ? (float) (playhead / range) : rv.scan;
		displayLen = (float) std::min(1.0, rv.lenSec * fs / range);
		displayRec = recording ? (float) recHead / scanFrames : -1.f;
		displayPlay = lastFollow ? (float) (playhead / range) : -1.f;
	}

	/** The state at power-up: no grains, nothing recording; the layers are
	kept (the hardware keeps them [Manual p.12]). */
	void reset() {
		for (auto& g : cont)
			g.active = false;
		for (auto& g : strk)
			g.active = false;
		for (auto& m : notes)
			m.active = false;
		recording = false;
		recHead = 0;
		nextSpawn = 0.0;
		onsetArmed = true;
		pulseLeft = gateLeft = 0.0;
		shiftArmed = false;
		pitchLatched = false;
		reverb.reset();
		delay.reset();
		onsetDet.reset();
		restartPlayback();
	}
};

}  // namespace arbhar
