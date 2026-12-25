// Rainmaker: the engine. The Intellijel / Cylonix Rainmaker, a 16-tap stereo
// rhythm delay and a 64-tap stereo comb resonator. The firmware is closed:
// this is a clone of behaviour written from the user manual v1.09
// (ref/rainmaker_manual_v1.09.pdf, cited [Manual p.N] with the page numbers
// printed on its pages) and from the maker's product page (ref/
// intellijel_rainmaker_product.txt, [Product]). What the manual does not give
// is marked (est.).
//
// Rhythm delay [Manual p.4-5, Figure 1]: a stereo delay line read by 16 taps.
// Each tap: granular pitch shifter (-16..+15 semitones and a detune), a
// 2nd-order multimode filter (none / LP / BP / HP), a level and a pan, then
// the sum. Tap k sits at BEAT * k / GRID, moved by the GROOVE and piled by
// STACK [Manual p.8, p.10]. One tap per channel (or the sum, or a tap at the
// comb size) is fed back through its own pitch shifter and a first-order
// tone filter [Manual p.9-10, p.16]. Reverse and freeze move the point the
// taps read from [Manual p.11, p.13, p.26].
//
// Comb [Manual p.4-5, Figure 2]: a stereo delay line of SIZE read by 64 taps
// whose times follow one of 16 patterns; #TAPS of them are summed, weighted by
// the SLOPE; tap 64 is fed back through a fixed lowpass and a nonlinearity
// (Guitar, Sitar, Clarinet, Raw) [Manual p.18-21].
//
// Routing, input modes, the trigger functions, MOD A and B, randomize and the
// 128 preset slots follow [Manual p.22-29].
#pragma once
#include "Dsp.hpp"
#include "Panel.hpp"
#include "Patterns.hpp"

#include <algorithm>
#include <cstring>

namespace rainmaker {

constexpr int kSlots = 128;

/** A preset slot of the module's memory: the parameters and a name of up to
10 characters [Manual p.28]. */
struct Slot {
	bool used = false;
	char name[16] = {};
	float v[P_COUNT] = {};
};

/** What the module gives the engine for one sample. */
struct Controls {
	float* params = nullptr;  // the engine writes back what a trigger, the
	                          // tap tempo or a preset load changes
	float inL = 0.f, inR = 0.f;
	bool inRPatched = false;
	float cvFb = 0.f, cvPitch = 0.f, cvTone = 0.f, cvSize = 0.f, cvCfb = 0.f;
	float cvModA = 0.f, cvModB = 0.f;
	bool modBPatched = false;
	float voct = 0.f;
	float trig = 0.f;
	float dlyClk = 0.f, combClk = 0.f;
	bool trigButton = false, clearButton = false, tempoButton = false;
};

struct Outputs {
	float outL = 0.f, outR = 0.f, clk = 0.f;
	bool paramsChanged = false;  // params were written: copy them back
	int message = 0;             // 1 loaded, 3 randomized, 6 cleared
	bool trigEvent = false;
};

/** The eight meters of METERS+GAIN [Manual p.27-28]. */
enum Meter { M_IN, M_OUT, M_DLY_IN, M_DLY_FBK, M_DLY_OUT, M_CMB_IN, M_CMB_FBK, M_CMB_OUT, M_COUNT };

/** The order in which comb taps leave the sum as #TAPS falls from 64:
measured on Figure 9 [Manual p.19], it is the bit-reversed order of the tap
index (tap 1 first, then 33, 17, 49, 9 ...; tap 64 always stays). Tap i
(0-based) is in the sum of N taps when bitrev6(i) >= 64 - N. */
inline int bitrev6(int i) {
	int r = 0;
	for (int b = 0; b < 6; b++)
		if (i & (1 << b))
			r |= 1 << (5 - b);
	return r;
}

inline bool combTapIncluded(int i, int n) {
	return bitrev6(i) >= 64 - n;
}

/** The weight of comb tap i (0-based) for each SLOPE: Flat, Rising, Falling,
Rise/Fall [Manual p.18] (est.: straight lines; Rise/Fall peaks in the middle). */
inline float combSlope(int slope, int i) {
	float x = (i + 1) / 64.f;
	switch (slope) {
		case 1: return x;
		case 2: return 1.f - x + 1.f / 64.f;
		case 3: return 1.f - std::fabs(2.f * (i + 0.5f) / 64.f - 1.f);
		default: return 1.f;
	}
}

struct Engine {
	float sr = 48000.f, st = 1.f / 48000.f;
	DelayLine dl[2], cl[2];
	Shifter tapSh[kTaps], fbSh[2];
	Svf filt[kTaps][2];
	Tone tone[2];
	Lfo tlfo, slfo;
	Agc dlyAgc[2], cmbAgc[2], outAgc[2];
	ClockIn dclk, cclk, trigIn;
	Rng rng;

	// --- the state of the control block, every kBlock samples ---
	static constexpr int kBlock = 16;
	int blockCount = 0;
	float eff[P_COUNT];        // the parameters with MOD A / B applied
	float beatSamples = 24000.f;
	float tapTarget[kTaps] = {}, tapD[kTaps] = {};
	float tapGainTarget[kTaps][2] = {}, tapGain[kTaps][2] = {};
	int tapType[kTaps] = {};
	float tapRatio[kTaps] = {};
	bool tapActive[kTaps] = {};
	float grooveJitter[kTaps] = {};
	float intervalSamples = 6000.f;
	int fbSrc[2] = {3, 3};
	float slipSamples = 0.f;
	float fbRatio[2] = {1.f, 1.f};
	float fbGainTarget = 0.f, fbGain = 0.f;
	float grainSamples = 4000.f;
	int grainQty = 1;
	int tmodWave = 0, smodWave = 0;
	float tmodSamples = 0.f, smodSamples = 0.f, tmodHz = 0.5f, smodHz = 0.5f;
	bool pingPong = false;
	bool freezeOn = false, reverseOn = false;
	bool dlyFx = true, dlyMute = false, cmbFx = false, cmbMute = false;
	float dlyWet = 1.f, dlyGain = 1.f, cmbGain = 1.f;
	int routing = 0, inputMode = 0;
	float mixTarget = 0.5f, mix = 0.5f;
	float combTarget = 0.f, combS = 0.f;
	float combHeld = 0.f;
	float combTapFrac[64] = {};
	float combTapGain[64] = {};
	int combIdx[64] = {};
	int combCount = 0;
	int combMode = 0;
	float cfbTarget = 0.f, cfb = 0.f;
	float combLpA = 0.5f, combComp = 0.f;
	float combLp[2] = {}, sitarEnv[2] = {};
	float dcX[2] = {}, dcY[2] = {};
	float dcR = 0.9995f;
	bool primed = false;
	int presetNum = 1;
	bool trigHigh = false;

	// --- reverse and freeze: an offset added to every read of the delay ---
	float headOffset = 0.f, headOld = 0.f, headFade = 1.f;
	float headRamp = 0.f;   // u of reverse, e of freeze
	bool headFrozen = false, headReverse = false;

	// --- feedback, sums, noise bursts ---
	float lastSum[2] = {};
	int burst = 0, burstLength = 1, burstType = 0;

	// --- tempo ---
	double sinceTap = 1e12;
	double tapIntervals[2] = {};
	int tapPresses = 0;
	double clkPhase = 0.0;
	int dlyClkEdges = 0;

	// --- memory ---
	Slot slots[kSlots];
	int currentSlot = -1;

	// --- displays ---
	float meters[M_COUNT][2] = {};
	float tmodValue = 0.f, smodValue = 0.f;
	float beatMsShown = 500.f, combMsShown = 3.82f;
	bool dlyClockActive = false, combClockActive = false;

	Engine() {
		defaultParams(eff);
		setSampleRate(48000.f);
	}

	void setSampleRate(float rate) {
		sr = rate;
		st = 1.f / rate;
		// 20 s of taps, the longest grain (671 ms), the modulation and the
		// reverse offset of a long feedback tap: 24 s in all (est.).
		for (int c = 0; c < 2; c++) {
			dl[c].resize((int) (24.f * sr) + 8);
			cl[c].resize((int) (20.2f * sr) + 8);
			dlyAgc[c].set(sr, 8.f);
			cmbAgc[c].set(sr, 8.f);
			outAgc[c].set(sr, 9.f);
		}
		blockCount = 0;
		for (int k = 0; k < kTaps; k++)
			tapD[k] = tapTarget[k] = (k + 1) * 0.125f * sr;
		combS = combTarget = sr / kFreqC4;
	}

	void clear() {
		for (int c = 0; c < 2; c++) {
			dl[c].clear();
			cl[c].clear();
			combLp[c] = 0.f;
			dcX[c] = dcY[c] = 0.f;
			lastSum[c] = 0.f;
			tone[c].z = 0.f;
			for (int k = 0; k < kTaps; k++)
				filt[k][c].clear();
		}
	}

	void reset() {
		clear();
		dclk.reset();
		cclk.reset();
		trigIn.reset();
		for (float& j : grooveJitter)
			j = 0.f;
		headOffset = headOld = headRamp = 0.f;
		headFade = 1.f;
		headFrozen = headReverse = false;
		tapPresses = 0;
		sinceTap = 1e12;
	}

	// -----------------------------------------------------------------------
	// Memory [Manual p.28-29]
	// -----------------------------------------------------------------------
	void saveSlot(int slot, const float* v, const char* name) {
		if (slot < 0 || slot >= kSlots)
			return;
		Slot& s = slots[slot];
		std::memcpy(s.v, v, sizeof s.v);
		std::snprintf(s.name, sizeof s.name, "%.10s", name);
		s.used = true;
		currentSlot = slot;
	}

	/** Loads a slot into `v`: everything but the attenuators. */
	bool loadSlot(int slot, float* v) {
		if (slot < 0 || slot >= kSlots || !slots[slot].used)
			return false;
		for (int id = 0; id < P_COUNT; id++)
			if (!isAttenuator(id))
				v[id] = slots[slot].v[id];
		currentSlot = slot;
		return true;
	}

	// -----------------------------------------------------------------------
	// Randomize [Manual p.7, p.9]
	// -----------------------------------------------------------------------
	void randomTaps(float* v, int field) {
		for (int t = 0; t < kTaps; t++) {
			float& x = v[tapParam(t, field)];
			switch (field) {
				case TF_MUTE: x = (float) (rng.next() & 1u); break;
				case TF_LEVEL: x = (float) rng.below(16); break;
				case TF_PAN: x = (float) (rng.below(15) - 7); break;
				// "randomized": spread evenly in octaves, 40 Hz .. 4 kHz (est.)
				case TF_CUT: x = std::round(40.f * std::pow(100.f, rng.uni())); break;
				case TF_Q: x = (float) rng.below(16); break;
				case TF_TYPE: x = (float) rng.below(4); break;
				case TF_PITCH: x = (float) (rng.below(32) - 16); break;
				case TF_DETUNE: x = (float) (rng.below(64) - 32); break;
			}
		}
	}

	void randomRange(float* v, int id) {
		const ParamInfo& in = paramTable()[id];
		float x = in.min + (in.max - in.min) * rng.uni();
		v[id] = in.steps ? std::round(x) : x;
	}

	void randomDelay(float* v) {
		// "All of the rhythm delay global parameters are randomized, except
		// for RAND. DESTINATION, TIME, and WET/DRY amount" [Manual p.9]. The
		// gain, the switches and the clock divider are left alone too (est.:
		// they are not in the edit pages of the delay).
		static const int ids[] = {P_GRID, P_STACK, P_GROOVE, P_GROOVE_AMT, P_FB_TAP_L, P_FB_TAP_R, P_SLIP, P_FB_PITCH_L,
			P_FB_PITCH_R, P_FB_DET_L, P_FB_DET_R, P_PINGPONG, P_TMOD_WAVE, P_TMOD_LEVEL, P_TMOD_RATE, P_GRAIN_QTY, P_GRAIN_SIZE};
		for (int id : ids)
			randomRange(v, id);
	}

	void randomComb(float* v) {
		// "except for COMB SIZE and CLK SRC" [Manual p.9]
		static const int ids[] = {P_CPATT, P_CSLOPE, P_CTAPS, P_CFB_MODE, P_SMOD_WAVE, P_SMOD_LEVEL, P_SMOD_RATE};
		for (int id : ids)
			randomRange(v, id);
	}

	void randomize(float* v, int dest) {
		if (dest == RD_RANDOM)
			dest = rng.below(15);
		switch (dest) {
			case RD_GROOVE:
				// "perturbed from their current values ... not saved in
				// presets": up to a third of the nominal interval (est.)
				for (float& j : grooveJitter)
					j = clampf(j + 0.33f * rng.bi(), -0.5f, 0.5f);
				break;
			case RD_MUTES: randomTaps(v, TF_MUTE); break;
			case RD_LEVELS: randomTaps(v, TF_LEVEL); break;
			case RD_PANS: randomTaps(v, TF_PAN); break;
			case RD_CUTS: randomTaps(v, TF_CUT); break;
			case RD_QS: randomTaps(v, TF_Q); break;
			case RD_TYPES: randomTaps(v, TF_TYPE); break;
			case RD_PITCHES: randomTaps(v, TF_PITCH); break;
			case RD_DETUNES: randomTaps(v, TF_DETUNE); break;
			case RD_ALL_TAPS:
				for (int f = 0; f < TF_COUNT; f++)
					randomTaps(v, f);
				break;
			case RD_ALL_DELAY: randomDelay(v); break;
			case RD_TAPS_DELAY:
				for (int f = 0; f < TF_COUNT; f++)
					randomTaps(v, f);
				randomDelay(v);
				break;
			case RD_ALL_COMB: randomComb(v); break;
			case RD_DELAY_COMB:
				randomDelay(v);
				randomComb(v);
				break;
			default:
				for (int f = 0; f < TF_COUNT; f++)
					randomTaps(v, f);
				randomDelay(v);
				randomComb(v);
				break;
		}
	}

	// -----------------------------------------------------------------------
	// MOD A and B [Manual p.22-24]
	// -----------------------------------------------------------------------
	struct ModOffsets {
		float cutOct = 0.f, pan = 0.f, q = 0.f;
		float spread = -1.f;       // < 0: none
		float allPitch = -100.f;   // < -50: none
		float delayTimeMs = -1.f;  // < 0: none
	};

	/** The voltage of a MOD control: the knob (-5..+5 V around 12 o'clock,
	est.) plus the attenuated CV. An offset destination moves by +/-1 per
	5 V; a destination that "directly overrides the current setting" spans
	its whole range over -5..+5 V (est.). */
	void applyMod(int dest, float volts, ModOffsets& mo) {
		float o = clampf(volts / 5.f, -2.f, 2.f);
		float f = clampf((volts + 5.f) / 10.f, 0.f, 1.f);
		auto over = [&](int id) {
			const ParamInfo& in = paramTable()[id];
			float x = in.min + (in.max - in.min) * f;
			eff[id] = in.steps ? std::round(x) : x;
		};
		switch (dest) {
			case MD_TAP_CUT: mo.cutOct += 4.f * o; break;  // +/-4 octaves (est.)
			case MD_TAP3_CUT: eff[tapParam(2, TF_CUT)] = std::round(20.f * std::pow(4095.f / 20.f, f)); break;
			case MD_TAP4_CUT: eff[tapParam(3, TF_CUT)] = std::round(20.f * std::pow(4095.f / 20.f, f)); break;
			case MD_TAP_BALANCE: mo.pan += 7.f * o; break;
			case MD_TAP_Q: mo.q += 15.f * o; break;
			case MD_GRAIN_SIZE: over(P_GRAIN_SIZE); break;
			case MD_FB_DET_L: over(P_FB_DET_L); break;
			case MD_FB_DET_R: over(P_FB_DET_R); break;
			case MD_FB_DET_LR: over(P_FB_DET_L); over(P_FB_DET_R); break;
			case MD_FB_PITCH_L: over(P_FB_PITCH_L); break;
			case MD_FB_PITCH_R: over(P_FB_PITCH_R); break;
			case MD_FB_PITCH_LR: over(P_FB_PITCH_L); over(P_FB_PITCH_R); break;
			case MD_FB_TAP_L: over(P_FB_TAP_L); break;
			case MD_FB_TAP_R: over(P_FB_TAP_R); break;
			case MD_FB_TAP_LR: over(P_FB_TAP_L); over(P_FB_TAP_R); break;
			case MD_DMOD_WAVE: over(P_TMOD_WAVE); break;
			case MD_DMOD_LEVEL: over(P_TMOD_LEVEL); break;
			case MD_DMOD_RATE: over(P_TMOD_RATE); break;
			case MD_GROOVE_TYPE: over(P_GROOVE); break;
			case MD_GROOVE_AMT: over(P_GROOVE_AMT); break;
			case MD_DLY_WET: over(P_DLY_WET); break;
			case MD_COMB_DENSITY: over(P_CTAPS); break;
			case MD_COMB_PATTERN: over(P_CPATT); break;
			case MD_CMOD_WAVE: over(P_SMOD_WAVE); break;
			case MD_CMOD_LEVEL: over(P_SMOD_LEVEL); break;
			case MD_CMOD_RATE: over(P_SMOD_RATE); break;
			case MD_STEREO_SPREAD: mo.spread = 7.f * f; break;
			case MD_PRESET: presetNum = 1 + (int) std::round(127.f * f); break;
			case MD_ALL_TAP_PITCH: mo.allPitch = std::round(-16.f + 31.f * f); break;
			case MD_GRID: over(P_GRID); break;
			case MD_DLY_DIV: over(P_DIV); break;
			case MD_DELAY_TIME: {
				// "Mod B Only Destination for Rhythm Delay Time (with range set
				// by CLK DIV - repeats every 4 levels of CLK DIV)" [Manual p.33].
				// The law is not given (est.): 0 .. 250 ms x 1, 2, 4 or 8.
				int div = clampi(whole(eff[P_DIV]), 0, 15) % 4;
				mo.delayTimeMs = std::max(kBeatMinMs, f * 250.f * (float) (1 << div));
			} break;
			default: break;
		}
	}

	// -----------------------------------------------------------------------
	// The control block
	// -----------------------------------------------------------------------
	void update(const Controls& c) {
		const float* p = c.params;
		std::memcpy(eff, p, sizeof eff);
		presetNum = whole(p[P_PRESET_NUM]);

		ModOffsets mo;
		float va = 10.f * (p[P_MODA] - 0.5f) + c.cvModA * p[P_MODA_ATT];
		// "The MOD A input is normalled to MOD B" [Manual p.17]
		float vb = 10.f * (p[P_MODB] - 0.5f) + (c.modBPatched ? c.cvModB : c.cvModA) * p[P_MODB_ATT];
		applyMod(clampi(whole(p[P_MODA_DEST]), 0, MD_COUNT - 2), va, mo);
		applyMod(clampi(whole(p[P_MODB_DEST]), 0, MD_COUNT - 1), vb, mo);

		// --- beat ---
		float beat;
		dlyClockActive = dclk.active(sr);
		if (dlyClockActive)
			beat = (float) dclk.period * kDiv[clampi(whole(eff[P_DIV]), 0, 15)];
		else if (mo.delayTimeMs > 0.f)
			beat = mo.delayTimeMs * 0.001f * sr;
		else
			beat = beatMs(eff[P_TIME]) * 0.001f * sr;
		beat = clampf(beat, kBeatMinMs * 0.001f * sr, 20.f * sr);
		beatSamples = beat;
		beatMsShown = 1000.f * beat * st;

		// --- tap times [Manual p.8, p.10-11] ---
		int grid = kGrid[clampi(whole(eff[P_GRID]), 0, 7)];
		intervalSamples = beat / grid;
		int groove = clampi(whole(eff[P_GROOVE]), 0, 15);
		float amt = clampf(eff[P_GROOVE_AMT], 0.f, 100.f) / 100.f;
		int stack = kStack[clampi(whole(eff[P_STACK]), 0, 4)];
		float pos[kTaps];
		for (int k = 0; k < kTaps; k++) {
			float straight = (float) (k + 1);
			pos[k] = straight + amt * (kGroove[groove][k] - straight) + grooveJitter[k];
		}
		const float minD = std::max(1.f, 0.0001f * sr), maxD = 20.f * sr;
		for (int k = 0; k < kTaps; k++) {
			// "a collection of taps that are all given the same delay time,
			// which will be the delay time of the last tap in the stack"
			int last = (k / stack) * stack + stack - 1;
			tapTarget[k] = clampf(std::max(pos[last], 0.02f) * intervalSamples, minD, maxD);
		}

		// --- global pitch, grains ---
		float pitchV = p[P_PITCH] + 0.1f * c.cvPitch * p[P_PITCH_ATT];
		float globalSemis = globalPitchSemis(pitchV);
		grainSamples = kGrainMs[clampi(whole(eff[P_GRAIN_SIZE]), 0, 7)] * 0.001f * sr;
		grainQty = clampi(whole(eff[P_GRAIN_QTY]), 0, 3);

		// --- the taps [Manual p.12] ---
		inputMode = clampi(whole(eff[P_INPUT_MODE]), 0, 2);
		bool stereo = inputMode == 0;
		for (int k = 0; k < kTaps; k++) {
			bool muted = whole(eff[tapParam(k, TF_MUTE)]) != 0;
			float g = muted ? 0.f : levelGain(eff[tapParam(k, TF_LEVEL)]);
			float pan = eff[tapParam(k, TF_PAN)] + mo.pan;
			if (mo.spread >= 0.f)
				pan = (k % 2 == 0 ? -1.f : 1.f) * mo.spread;
			float gl, gr;
			panGains(std::round(clampf(pan, -7.f, 7.f)), stereo, gl, gr);
			tapGainTarget[k][0] = g * gl;
			tapGainTarget[k][1] = g * gr;
			tapActive[k] = g > 0.f || tapGain[k][0] > 1e-5f || tapGain[k][1] > 1e-5f;
			tapType[k] = clampi(whole(eff[tapParam(k, TF_TYPE)]), 0, 3);
			if (tapType[k] != FT_NONE) {
				float cut = std::max(10.f, eff[tapParam(k, TF_CUT)]) * std::pow(2.f, mo.cutOct);
				float damp = tapDamping(eff[tapParam(k, TF_Q)] + mo.q);
				filt[k][0].set(cut, damp, sr);
				filt[k][1].set(cut, damp, sr);
			}
			float semis = (mo.allPitch > -50.f ? mo.allPitch : eff[tapParam(k, TF_PITCH)]) + eff[tapParam(k, TF_DETUNE)] / 32.f + globalSemis;
			tapRatio[k] = std::pow(2.f, semis / 12.f);
		}

		// --- feedback [Manual p.9-10, p.16] ---
		fbSrc[0] = clampi(whole(eff[P_FB_TAP_L]), 0, 17);
		fbSrc[1] = clampi(whole(eff[P_FB_TAP_R]), 0, 17);
		// "The extreme settings (-16 and +15) provide an offset of 1/2 the
		// nominal delay interval"
		slipSamples = clampf(eff[P_SLIP], -16.f, 16.f) / 32.f * intervalSamples;
		for (int ch = 0; ch < 2; ch++) {
			float semis = eff[ch ? P_FB_PITCH_R : P_FB_PITCH_L] + eff[ch ? P_FB_DET_R : P_FB_DET_L] / 32.f;
			fbRatio[ch] = std::pow(2.f, semis / 12.f);
		}
		fbGainTarget = delayFeedbackGain(p[P_DLY_FB] + 0.1f * c.cvFb * p[P_FB_ATT]);
		float toneV = p[P_TONE] + 0.1f * c.cvTone * p[P_TONE_ATT];
		tone[0].set(toneCorner(toneV), sr);
		tone[1].set(toneCorner(toneV), sr);
		pingPong = whole(eff[P_PINGPONG]) != 0;

		// --- modulation ---
		tmodWave = clampi(whole(eff[P_TMOD_WAVE]), 0, 7);
		tmodSamples = modLevelMs(eff[P_TMOD_LEVEL], whole(eff[P_TMOD_FINE]) != 0) * 0.001f * sr;
		tmodHz = modRateHz(eff[P_TMOD_RATE]);
		smodWave = clampi(whole(eff[P_SMOD_WAVE]), 0, 7);
		smodSamples = modLevelMs(eff[P_SMOD_LEVEL], whole(eff[P_SMOD_FINE]) != 0) * 0.001f * sr;
		smodHz = modRateHz(eff[P_SMOD_RATE]);

		// --- switches, gated functions [Manual p.25-26] ---
		int tm = clampi(whole(p[P_TRIG_MODE]), 0, 15);
		freezeOn = whole(p[P_FREEZE]) != 0 || (tm == TM_GATED_FREEZE && trigHigh);
		reverseOn = whole(p[P_REVERSE]) != 0 || (tm == TM_GATED_REVERSE && trigHigh);
		dlyFx = whole(p[P_DLY_FX]) != 0;
		dlyMute = whole(p[P_DLY_MUTE]) != 0;
		cmbFx = whole(p[P_CMB_FX]) != 0;
		cmbMute = whole(p[P_CMB_MUTE]) != 0;
		dlyWet = clampf(eff[P_DLY_WET], 0.f, 100.f) / 100.f;
		dlyGain = sectionGain(eff[P_DLY_GAIN]);
		cmbGain = sectionGain(eff[P_CMB_GAIN]);
		routing = clampi(whole(eff[P_ROUTING]), 0, 3);
		mixTarget = clampf(p[P_MIX], 0.f, 1.f);
		if (!primed) {
			mix = mixTarget;
			fbGain = fbGainTarget;
			for (int k = 0; k < kTaps; k++) {
				tapD[k] = tapTarget[k];
				tapGain[k][0] = tapGainTarget[k][0];
				tapGain[k][1] = tapGainTarget[k][1];
			}
		}

		// --- comb [Manual p.18-21] ---
		int src = clampi(whole(eff[P_CCLK_SRC]), 0, 3);
		int cdiv = kDiv[clampi(whole(eff[P_CDIV]), 0, 15)];
		float size = combHeld > 0.f ? combHeld : 0.1f * sr;
		combClockActive = cclk.active(sr);
		switch (src) {
			case 0:  // COMB CLK: the period of the right-hand CLK x CLK DIV
				if (combClockActive)
					size = (float) cclk.period * cdiv;
				break;
			case 1: {  // COMB SIZE: knob + SIZE CV + 1V/OCT, x CLK DIV
				float volts = combSizeVolts(p[P_CSIZE]) + c.cvSize * p[P_SIZE_ATT] + c.voct;
				size = cdiv * sr / (kFreqC4 * std::pow(2.f, clampf(volts, -12.f, 12.f)));
			} break;
			case 2: size = combEncMs(eff[P_CSIZE_ENC]) * 0.001f * sr; break;
			default: size = beat; break;  // DLY CLK/T
		}
		size = clampf(size, std::max(2.f, 0.0001f * sr), 20.f * sr);
		combHeld = size;
		combTarget = size;
		combMsShown = 1000.f * size * st;
		int pattern = clampi(whole(eff[P_CPATT]), 0, 15);
		int ntaps = clampi(whole(eff[P_CTAPS]), 1, 64);
		int slope = clampi(whole(eff[P_CSLOPE]), 0, 3);
		combCount = 0;
		float sumSq = 0.f;
		for (int i = 0; i < 64; i++) {
			if (!combTapIncluded(i, ntaps))
				continue;
			combIdx[combCount] = i;
			combTapFrac[combCount] = kCombPattern[pattern][i];
			float g = combSlope(slope, i);
			combTapGain[combCount] = g;
			sumSq += g * g;
			combCount++;
		}
		// The sum is scaled by 1/sqrt(sum of the squared weights) (est.: the
		// manual leaves the level to CMB GAIN; this keeps broadband sounds at
		// the same level for any #TAPS).
		float norm = sumSq > 0.f ? 1.f / std::sqrt(sumSq) : 0.f;
		for (int j = 0; j < combCount; j++)
			combTapGain[j] *= norm;
		combMode = clampi(whole(eff[P_CFB_MODE]), 0, 3);
		cfbTarget = combFeedbackGain(p[P_CFB] + 0.1f * c.cvCfb * p[P_CFB_ATT]);
		if (!primed) {
			combS = combTarget;
			cfb = cfbTarget;
			primed = true;
		}
		// The fixed lowpass of the feedback: "simple exponential averaging"
		// [Manual p.20], its corner at 8 kHz (est.). Its phase delay at the
		// comb's fundamental is taken off the loop, so that the comb stays in
		// tune.
		combLpA = 1.f - std::exp(-2.f * kPi * 8000.f * st);
		// A DC blocker at 2 Hz in the loop of every mode (est.: without it a
		// feedback above 1 latches on a constant voltage; the manual does
		// not say how the firmware avoids that). Its phase lead, which falls
		// off fast above 2 Hz, is not compensated: the harmonics, which make
		// the pitch heard, hardly see it.
		dcR = std::exp(-2.f * kPi * 2.f * st);
		if (combMode != 3) {
			float w = 2.f * kPi / size;
			float b = 1.f - combLpA;
			combComp = std::atan2(b * std::sin(w), 1.f - b * std::cos(w)) / w;
		}
		else
			combComp = 0.f;
	}

	// -----------------------------------------------------------------------
	// The trigger [Manual p.16, p.25-26]
	// -----------------------------------------------------------------------
	void toggle(float* p, int id, Outputs& o) {
		p[id] = whole(p[id]) ? 0.f : 1.f;
		o.paramsChanged = true;
	}

	void triggerEvent(const Controls& c, Outputs& o) {
		float* p = c.params;
		o.trigEvent = true;
		switch (clampi(whole(p[P_TRIG_MODE]), 0, 15)) {
			case TM_PING:
			case TM_PULSE:
				burstType = whole(p[P_TRIG_MODE]);
				// a 5 ms noise burst, or a 2 ms raised-cosine pulse (est.)
				burstLength = std::max(1, (int) ((burstType == TM_PING ? 0.005f : 0.002f) * sr));
				burst = burstLength;
				break;
			case TM_TOGGLE_PINGPONG: toggle(p, P_PINGPONG, o); break;
			case TM_PRESET_LOAD:
				if (loadSlot(presetNum - 1, p)) {
					o.paramsChanged = true;
					o.message = 1;
				}
				break;
			case TM_CLEAR:
				clear();
				o.message = 6;
				break;
			case TM_FREEZE: toggle(p, P_FREEZE, o); break;
			case TM_REVERSE: toggle(p, P_REVERSE, o); break;
			case TM_RANDOMIZE:
				randomize(p, clampi(whole(p[P_RAND_DEST]), 0, 15));
				o.paramsChanged = true;
				o.message = 3;
				break;
			case TM_DLY_MUTE: toggle(p, P_DLY_MUTE, o); break;
			case TM_CMB_MUTE: toggle(p, P_CMB_MUTE, o); break;
			case TM_ALL_MUTE: {
				float v = whole(p[P_DLY_MUTE]) ? 0.f : 1.f;
				p[P_DLY_MUTE] = p[P_CMB_MUTE] = v;
				o.paramsChanged = true;
			} break;
			case TM_DLY_BYPASS: toggle(p, P_DLY_FX, o); break;
			case TM_CMB_BYPASS: toggle(p, P_CMB_FX, o); break;
			case TM_ALL_BYPASS: {
				float v = whole(p[P_DLY_FX]) ? 0.f : 1.f;
				p[P_DLY_FX] = p[P_CMB_FX] = v;
				o.paramsChanged = true;
			} break;
			default: break;
		}
	}

	/** TEMPO: "the average interval between the last 3 button presses. If
	more than 10 seconds elapse between button presses the previous taps are
	ignored" [Manual p.22]. */
	void tapTempo(const Controls& c, Outputs& o) {
		if (sinceTap > 10.0 * sr)
			tapPresses = 0;
		else {
			tapIntervals[1] = tapIntervals[0];
			tapIntervals[0] = sinceTap;
		}
		tapPresses++;
		sinceTap = 0.0;
		if (tapPresses >= 3 && !dlyClockActive) {
			double avg = 0.5 * (tapIntervals[0] + tapIntervals[1]);
			c.params[P_TIME] = beatParam((float) (1000.0 * avg / sr));
			o.paramsChanged = true;
			clkPhase = 0.0;
		}
	}

	// -----------------------------------------------------------------------
	// The audio
	// -----------------------------------------------------------------------

	/** Reads delay channel `ch` at `d` samples behind the reading head. */
	float readDelay(int ch, float d) const {
		if (headFade < 1.f)
			return headFade * dl[ch].read(d + headOffset) + (1.f - headFade) * dl[ch].read(d + headOld);
		return dl[ch].read(d + headOffset);
	}

	void jumpHead(float to) {
		headOld = headOffset;
		headOffset = to;
		headFade = 0.f;
	}

	/** The length of the reverse and freeze loop: "a time equal to the
	feedback tap time" [Manual p.11, p.26]: the left feedback tap (ALL: tap
	16, est.). */
	float loopSamples() const {
		int s = fbSrc[0];
		float t;
		if (s < 16)
			t = tapD[s] + slipSamples;
		else if (s == 16)
			t = tapD[15];
		else
			t = combS;
		return clampf(t, 0.002f * sr, 20.f * sr);
	}

	void stepHead() {
		const float fade = 1.f / (0.005f * sr);  // 5 ms crossfades (est.)
		if (headFade < 1.f)
			headFade = std::min(1.f, headFade + fade);
		float T = loopSamples();
		if (freezeOn) {
			if (!headFrozen) {
				// "the read pointer for the rhythm delay will step back in
				// time by an amount equal to the current Feedback Tap delay
				// time. Playback will then read forward ..." [Manual p.26]
				headFrozen = true;
				headReverse = false;
				headRamp = 0.f;
				jumpHead(T);
			}
			else {
				headRamp += 1.f;
				if (headRamp >= T) {
					headRamp = 0.f;
					jumpHead(T);
				}
				else
					headOffset = T - headRamp;
				if (headFade < 1.f)
					headOld = std::max(0.f, headOld - 1.f);
			}
			return;
		}
		if (headFrozen) {
			headFrozen = false;
			jumpHead(0.f);
		}
		if (reverseOn) {
			if (!headReverse) {
				headReverse = true;
				headRamp = 0.f;
			}
			else {
				headRamp += 1.f;
				if (headRamp >= T) {
					// "At the end of this time the playback jumps to the
					// current time and starts playing backwards again"
					headRamp = 0.f;
					jumpHead(0.f);
					return;
				}
			}
			headOffset = 2.f * headRamp;
			if (headFade < 1.f)
				headOld += 2.f;
			return;
		}
		if (headReverse) {
			headReverse = false;
			jumpHead(0.f);
		}
		else if (headFade < 1.f) {
			// the old head keeps its way while it fades
		}
		headOffset = 0.f;
	}

	/** The rhythm delay, one sample of both channels. */
	void delaySection(const float in[2], float out[2]) {
		stepHead();
		float tl, tr;
		tlfo.process(tmodWave, tmodHz, st, tl, tr);
		tmodValue = tl;
		float mod[2] = {tmodSamples * (1.f + tl), tmodSamples * (1.f + tr)};
		glidesFor();  // (lot 0812E)
		const float a = glide20;  // 20 ms glide of the tap times (est.)
		const float ga = glide5;
		for (int k = 0; k < kTaps; k++) {
			tapD[k] += a * (tapTarget[k] - tapD[k]);
			tapGain[k][0] += ga * (tapGainTarget[k][0] - tapGain[k][0]);
			tapGain[k][1] += ga * (tapGainTarget[k][1] - tapGain[k][1]);
		}
		fbGain += ga * (fbGainTarget - fbGain);

		// The feedback, read before the line is written
		float fb[2];
		for (int ch = 0; ch < 2; ch++) {
			int s = fbSrc[ch];
			float v;
			if (s == 16)
				v = lastSum[ch];  // "post-filter, post-tap-mix ... no pitch shifting"
			else {
				float d = (s < 16 ? tapD[s] : combS) + slipSamples + mod[ch];
				fbSh[ch].step(fbRatio[ch], grainSamples, grainQty, rng);
				v = fbSh[ch].read([&](float x) { return readDelay(ch, x); }, std::max(1.f, d));
			}
			v = tone[ch].process(v) * fbGain;
			fb[ch] = dlyAgc[ch].process(v);
		}
		meters[M_DLY_FBK][0] = std::max(meters[M_DLY_FBK][0], std::fabs(fb[0]));
		meters[M_DLY_FBK][1] = std::max(meters[M_DLY_FBK][1], std::fabs(fb[1]));
		if (pingPong)
			std::swap(fb[0], fb[1]);

		// The taps
		float sum[2] = {0.f, 0.f};
		for (int k = 0; k < kTaps; k++) {
			if (!tapActive[k])
				continue;
			tapSh[k].step(tapRatio[k], grainSamples, grainQty, rng);
			for (int ch = 0; ch < 2; ch++) {
				float v = tapSh[k].read([&](float x) { return readDelay(ch, x); }, tapD[k] + mod[ch]);
				v = filt[k][ch].process(v, tapType[k]);
				sum[ch] += v * tapGain[k][ch];
			}
		}
		lastSum[0] = sum[0];
		lastSum[1] = sum[1];

		// Write: the input (muted or not) and the feedback; nothing while frozen
		float w[2];
		for (int ch = 0; ch < 2; ch++) {
			w[ch] = (dlyMute ? 0.f : in[ch]) + fb[ch];
			meters[M_DLY_IN][ch] = std::max(meters[M_DLY_IN][ch], std::fabs(w[ch]));
			if (!headFrozen)
				dl[ch].write(w[ch]);
		}
		for (int ch = 0; ch < 2; ch++) {
			float wet = sum[ch] * dlyGain;
			meters[M_DLY_OUT][ch] = std::max(meters[M_DLY_OUT][ch], std::fabs(wet));
			float y = in[ch] * (1.f - dlyWet) + wet * dlyWet;
			// FX ON off: "the rhythm delay section input signal is passed
			// directly to the rhythm delay output" [Manual p.16]
			out[ch] = dlyFx ? y : in[ch];
		}
	}

	/** The comb, one sample of both channels. */
	void combSection(const float in[2], float out[2]) {
		float sl, sr2;
		slfo.process(smodWave, smodHz, st, sl, sr2);
		smodValue = sl;
		float mod[2] = {smodSamples * (1.f + sl), smodSamples * (1.f + sr2)};
		glidesFor();  // (lot 0812E)
		const float sa = glide2;  // 2 ms glide of the size (est.)
		combS += sa * (combTarget - combS);
		const float ga = glide5;
		cfb += ga * (cfbTarget - cfb);
		for (int ch = 0; ch < 2; ch++) {
			float x = cmbMute ? 0.f : in[ch];
			float S = combS + mod[ch];
			if (combMode == 1) {
				// Sitar: "the comb size is modulated slightly by a rectified
				// version of the comb input signal" [Manual p.20]: by 0.5 %
				// per volt of its smoothed level (est.)
				sitarEnv[ch] += 0.12f * (std::fabs(x + cl[ch].at(1)) - sitarEnv[ch]);
				S *= 1.f + 0.005f * sitarEnv[ch];
			}
			S = std::max(2.f, S);
			float t64 = cl[ch].read(std::max(1.5f, S - combComp));
			float f;
			switch (combMode) {
				case 3:  // Raw: tap 64 straight back; the line itself clips at 10 V
					f = t64;
					break;
				case 2: {  // Clarinet: an odd, symmetric soft clip (est.: a cubic,
					// slope 1 at 0, flat at +/-8 V reached from 12 V)
					combLp[ch] += combLpA * (t64 - combLp[ch]);
					float u = clampf(combLp[ch] / 12.f, -1.f, 1.f);
					f = 8.f * (1.5f * u - 0.5f * u * u * u);
				} break;
				default:  // Guitar, Sitar
					combLp[ch] += combLpA * (t64 - combLp[ch]);
					f = combLp[ch];
					break;
			}
			float hp = f - dcX[ch] + dcR * dcY[ch];
			dcX[ch] = f;
			dcY[ch] = hp;
			f = cmbAgc[ch].process(hp * cfb);
			meters[M_CMB_FBK][ch] = std::max(meters[M_CMB_FBK][ch], std::fabs(f));
			float sum = 0.f;
			for (int j = 0; j < combCount; j++) {
				float d = combIdx[j] == 63 ? S : S * combTapFrac[j];
				sum += combTapGain[j] * cl[ch].read(std::max(1.f, d));
			}
			float wv = x + f;
			if (combMode == 3)
				wv = clampf(wv, -10.f, 10.f);
			meters[M_CMB_IN][ch] = std::max(meters[M_CMB_IN][ch], std::fabs(wv));
			cl[ch].write(wv);
			float y = sum * cmbGain;
			meters[M_CMB_OUT][ch] = std::max(meters[M_CMB_OUT][ch], std::fabs(y));
			// FX ON off: "the comb section input signal is passed to the comb
			// output" [Manual p.21]
			out[ch] = cmbFx ? y : in[ch];
		}
	}

	/** (lot 0812E inserts, CPU) The glides' coefficients (five exp a sample)
	worked out when the sample time changes: the same expressions. */
	float glideSt = -1.f, glide20 = 0.f, glide5 = 0.f, glide2 = 0.f;
	void glidesFor() {
		if (st == glideSt)
			return;
		glideSt = st;
		glide20 = 1.f - std::exp(-st / 0.02f);
		glide5 = 1.f - std::exp(-st / 0.005f);
		glide2 = 1.f - std::exp(-st / 0.002f);
	}

	void process(const Controls& c, Outputs& o) {
		float* p = c.params;
		o.paramsChanged = false;
		o.message = 0;
		o.trigEvent = false;

		// --- trigger, clear, tempo, clocks ---
		bool wasHigh = trigHigh;
		trigIn.process(c.trig, sr);
		trigHigh = trigIn.high || c.trigButton;
		if (trigHigh && !wasHigh)
			triggerEvent(c, o);
		if (c.clearButton) {
			clear();
		}
		sinceTap += 1.0;
		if (c.tempoButton)
			tapTempo(c, o);
		if (dclk.process(c.dlyClk, sr)) {
			// the CLK output follows the beat: restart it on the clock edge
			// that begins a beat
			int div = kDiv[clampi(whole(p[P_DIV]), 0, 15)];
			if (++dlyClkEdges >= div) {
				dlyClkEdges = 0;
				clkPhase = 0.0;
			}
		}
		cclk.process(c.combClk, sr);

		if (blockCount <= 0) {
			update(c);
			blockCount = kBlock;
		}
		blockCount--;
		glidesFor();  // (lot 0812E)
		mix += glide5 * (mixTarget - mix);

		// --- input [Manual p.17, p.24-25] ---
		float rawL = c.inL;
		float rawR = c.inRPatched ? c.inR : c.inL;  // IN L is normalled to IN R
		// The attenuators: 12 o'clock passes a Eurorack level unchanged,
		// fully clockwise doubles it (est.) [Manual p.27].
		float xl = adc(rawL * 2.f * p[P_IN_L_ATT]);
		float xr = adc(rawR * 2.f * p[P_IN_R_ATT]);
		float x[2];
		switch (inputMode) {
			case 1: x[0] = x[1] = 0.5f * (xl + xr); break;  // MONO L+R (halved, est.)
			case 2: x[0] = x[1] = xl; break;                 // MONO L
			default: x[0] = xl; x[1] = xr; break;
		}
		if (burst > 0) {
			// "a short burst of noise ("ping") will be added to the module's
			// input signal" / "a short smooth pulse" [Manual p.26], 8 V (est.)
			float t = 1.f - (float) burst / burstLength;
			float v = burstType == TM_PING ? 8.f * rng.bi() * (1.f - t) : 8.f * (0.5f - 0.5f * std::cos(2.f * kPi * t));
			x[0] += v;
			x[1] += v;
			burst--;
		}
		for (int ch = 0; ch < 2; ch++)
			meters[M_IN][ch] = std::max(meters[M_IN][ch], std::fabs(x[ch]));

		// --- routing [Manual p.24] ---
		float d[2], cm[2], e[2];
		switch (routing) {
			case 1:  // CMB > DLY
				combSection(x, cm);
				delaySection(cm, d);
				e[0] = d[0];
				e[1] = d[1];
				break;
			case 2:  // DLY + CMB
				delaySection(x, d);
				combSection(x, cm);
				e[0] = d[0] + cm[0];
				e[1] = d[1] + cm[1];
				break;
			case 3: {  // L: DLY  R: CMB
				float dl2[2] = {x[0], 0.f}, cm2[2] = {0.f, x[1]};
				delaySection(dl2, d);
				combSection(cm2, cm);
				e[0] = d[0];
				e[1] = cm[1];
			} break;
			default:  // DLY > CMB
				delaySection(x, d);
				combSection(d, cm);
				e[0] = cm[0];
				e[1] = cm[1];
				break;
		}

		// --- output: the AGC of the digital path, then the analog MIX of the
		// module's input and the effect [Manual p.22] ---
		for (int ch = 0; ch < 2; ch++) {
			e[ch] = outAgc[ch].process(e[ch]);
			meters[M_OUT][ch] = std::max(meters[M_OUT][ch], std::fabs(e[ch]));
		}
		o.outL = rawL * (1.f - mix) + e[0] * mix;
		o.outR = rawR * (1.f - mix) + e[1] * mix;

		// --- CLK output: "a 0 to +5V square wave ... The period of the CLK
		// output wave is equal to the rhythm delay's DELAY CLOCK Time" ---
		clkPhase += 1.0 / beatSamples;
		if (clkPhase >= 1.0)
			clkPhase -= std::floor(clkPhase);
		o.clk = clkPhase < 0.5 ? 5.f : 0.f;
	}

	/** The meters fall back at 20 dB per second (the display reads them). */
	void decayMeters(float seconds) {
		float k = std::pow(10.f, -seconds);
		for (auto& m : meters) {
			m[0] *= k;
			m[1] *= k;
		}
	}
};

}  // namespace rainmaker
