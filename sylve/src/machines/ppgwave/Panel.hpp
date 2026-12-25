// Wave 2.2: the list of the Rack parameters, and how a set of their values
// becomes a sound. Free of <rack.hpp>: the module, the renders, the tests and
// the tool that writes the factory presets all read the parameters from here,
// so an id means the same thing everywhere.
//
// The values are those the displays of the machine show: 0 to 63 for the 21
// knobs of the analog panel (ANALOG display), the digits of the DIGITAL and
// TUNING displays [OM p.28-32].
//
// The order is that of the pages of eight a controller will show:
//   1 waves and filter          2 the two ADSR            3 LFO, AD 3, sub mode
//   4 DIGITAL display, keyboard and LFO   5 TUNING display, bender, keys
//   6 touch, velocity, outputs  7 SEMIT of the eight voices
//   8 tuning, display
// Ids are in saved patches and in the presets: add at the end, never move.
#pragma once
#include "Wave22.hpp"

namespace wave22 {

enum Kind { CONTINUOUS, WHOLE, SWITCH };

// X(id, name, minimum, maximum, default, kind, in a program)
#define WAVE22_PARAMS(X) \
	/* --- 1: MODIFIERS, MODIFIERS CONTROL (front panel), wavetable --- */ \
	X(WAVES_OSC, "Waves Osc", 0.f, 63.f, 63.f, WHOLE, 1) \
	X(WAVES_SUB, "Waves Sub", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(ENV1_WAVES, "Env 1 > Waves", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(CUTOFF, "VCF Cutoff", 0.f, 63.f, 63.f, WHOLE, 1) \
	X(EMPHASIS, "VCF Emphasis", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(ENV1_VCF, "Env 1 > VCF", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(ENV2_LOUD, "Env 2 > Loudness", 0.f, 63.f, 63.f, WHOLE, 1) \
	X(WAVETABLE, "Wavetable", 0.f, 16.f, 0.f, SWITCH, 1) \
	/* --- 2: ADSR-ENVELOPE 1, ADSR-ENVELOPE 2 --- */ \
	X(A1, "Attack 1", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(D1, "Decay 1", 0.f, 63.f, 30.f, WHOLE, 1) \
	X(S1, "Sustain 1", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(R1, "Release 1", 0.f, 63.f, 20.f, WHOLE, 1) \
	X(A2, "Attack 2", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(D2, "Decay 2", 0.f, 63.f, 30.f, WHOLE, 1) \
	X(S2, "Sustain 2", 0.f, 63.f, 63.f, WHOLE, 1) \
	X(R2, "Release 2", 0.f, 63.f, 12.f, WHOLE, 1) \
	/* --- 3: LOW FREQ. OSCILLATOR, AD-ENVELOPE 3, the wheel, SW --- */ \
	X(LFO_DELAY, "LFO Delay", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(LFO_SHAPE, "LFO Waveshape", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(LFO_RATE, "LFO Rate", 0.f, 63.f, 40.f, WHOLE, 1) \
	X(ATTACK3, "Attack 3", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(DECAY3, "Decay 3", 0.f, 63.f, 20.f, WHOLE, 1) \
	X(ENV3_ATT, "Env 3 Att", 0.f, 63.f, 32.f, WHOLE, 1) \
	X(MOD_WHEEL, "Mod Wheel", 0.f, 63.f, 0.f, WHOLE, 1) \
	X(SW, "SW Sub Waves", 0.f, 3.f, 3.f, SWITCH, 1) \
	/* --- 4: DIGITAL display --- */ \
	X(UW, "UW Upper Waves", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(KW, "KW Keyb > Waves", 0.f, 7.f, 0.f, SWITCH, 1) \
	X(KF, "KF Keyb > Filter", 0.f, 7.f, 0.f, SWITCH, 1) \
	X(KL, "KL Keyb > Loudness", 0.f, 7.f, 4.f, SWITCH, 1) \
	X(MW, "MW Mod > Waves", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(MF, "MF Mod > Filter", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(ML, "ML Mod > Loudness", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(DETU, "DETU Detune", 0.f, 7.f, 0.f, SWITCH, 1) \
	/* --- 5: TUNING display, bender, keys --- */ \
	X(MO, "MO Mod > Osc", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(MS, "MS Mod > Sub", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(EO, "EO Env 3 > Osc", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(ES, "ES Env 3 > Sub", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(BD, "BD Bender Dest", 0.f, 7.f, 1.f, SWITCH, 1) \
	X(BI, "BI Bender Interval", 0.f, 3.f, 0.f, SWITCH, 1) \
	X(KEYB, "KEYB Keyboard Mode", 0.f, 3.f, 0.f, SWITCH, 1) \
	X(PHASE_RESET, "Phase Reset", 0.f, 1.f, 0.f, SWITCH, 1) \
	/* --- 6: touch, velocity, outputs --- */ \
	X(TW, "TW Touch > Waves", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(TF, "TF Touch > Filter", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(TL, "TL Touch > Loudness", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(TM, "TM Touch > Mod", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(VF, "VF Velocity > Filter", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(VL, "VL Velocity > Loudness", 0.f, 1.f, 0.f, SWITCH, 1) \
	X(BASIS, "Basis", 0.f, 63.f, 0.f, CONTINUOUS, 0) \
	X(MASTER, "Master Volume", 0.f, 63.f, 44.f, CONTINUOUS, 0) \
	/* --- 7: SEMIT, one per voice --- */ \
	X(SEMIT1, "Semit 1", 0.f, 60.f, 0.f, WHOLE, 1) \
	X(SEMIT2, "Semit 2", 0.f, 60.f, 0.f, WHOLE, 1) \
	X(SEMIT3, "Semit 3", 0.f, 60.f, 0.f, WHOLE, 1) \
	X(SEMIT4, "Semit 4", 0.f, 60.f, 0.f, WHOLE, 1) \
	X(SEMIT5, "Semit 5", 0.f, 60.f, 0.f, WHOLE, 1) \
	X(SEMIT6, "Semit 6", 0.f, 60.f, 0.f, WHOLE, 1) \
	X(SEMIT7, "Semit 7", 0.f, 60.f, 0.f, WHOLE, 1) \
	X(SEMIT8, "Semit 8", 0.f, 60.f, 0.f, WHOLE, 1) \
	/* --- 8: tuning, display --- */ \
	X(TTUNE, "TTUNE Total Tuning", 400.f, 499.f, 440.f, WHOLE, 0) \
	X(INTENSITY, "Display Intensity", 0.f, 63.f, 44.f, CONTINUOUS, 0)

enum ParamId {
#define X(id, name, lo, hi, def, kind, stored) P_##id,
	WAVE22_PARAMS(X)
#undef X
	P_COUNT
};

struct ParamInfo {
	const char* key;   // the name of the id, as in the enum
	const char* name;  // what Rack and a controller show
	float min, max, def;
	int kind;
	bool stored;       // part of a program of the machine [OM p.13]
};

static const ParamInfo kParams[P_COUNT] = {
#define X(id, name, lo, hi, def, kind, stored) {#id, name, lo, hi, def, kind, stored != 0},
	WAVE22_PARAMS(X)
#undef X
};

// The keys of the digital panel: the ten digits and the two arrows, then the
// two rows of DISPLAY-SELECT [OM p.11]. They are parameters of the module
// too, after the others.
enum Button {
	B_0, B_1, B_2, B_3, B_4, B_5, B_6, B_7, B_8, B_9, B_LEFT, B_RIGHT,
	B_PROGRAM, B_DIGITAL, B_TUNING, B_ANALOG, B_SEQUENCE,
	B_GROUP, B_DATAT, B_KEYB, B_PANEL, B_RUN,
	B_COUNT
};
static const char* const kButtonNames[B_COUNT] = {
	"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "Cursor left", "Cursor right",
	"PROGRAM", "DIGITAL", "TUNING", "ANALOG", "SEQUENCE", "GROUP", "DATAT.", "KEYB.", "PANEL", "RUN/STOP",
};
static constexpr int PARAM_BUTTON = P_COUNT;
static constexpr int PARAMS_TOTAL = P_COUNT + B_COUNT;

inline int whole(float v) {
	return (int) std::lround(v);
}

/** The panel as the module opens: every parameter at its default. */
inline void defaultParams(float* v) {
	for (int i = 0; i < P_COUNT; i++)
		v[i] = kParams[i].def;
}

/** The sound a set of parameter values makes. `v` has P_COUNT values. */
inline void patchFromParams(const float* v, Patch& p) {
	auto get = [&](int id) { return clampi(whole(v[id]), (int) kParams[id].min, (int) kParams[id].max); };
	p.wavesOsc = get(P_WAVES_OSC);
	p.wavesSub = get(P_WAVES_SUB);
	p.env1Waves = get(P_ENV1_WAVES);
	p.cutoff = get(P_CUTOFF);
	p.emphasis = get(P_EMPHASIS);
	p.env1Vcf = get(P_ENV1_VCF);
	p.env2Loud = get(P_ENV2_LOUD);
	p.wavetable = get(P_WAVETABLE);
	p.a1 = get(P_A1);
	p.d1 = get(P_D1);
	p.s1 = get(P_S1);
	p.r1 = get(P_R1);
	p.a2 = get(P_A2);
	p.d2 = get(P_D2);
	p.s2 = get(P_S2);
	p.r2 = get(P_R2);
	p.lfoDelay = get(P_LFO_DELAY);
	p.lfoShape = get(P_LFO_SHAPE);
	p.lfoRate = get(P_LFO_RATE);
	p.attack3 = get(P_ATTACK3);
	p.decay3 = get(P_DECAY3);
	p.env3Att = get(P_ENV3_ATT);
	p.modWheel = get(P_MOD_WHEEL);
	p.sw = get(P_SW);
	p.uw = get(P_UW);
	p.kw = get(P_KW);
	p.kf = get(P_KF);
	p.kl = get(P_KL);
	p.mw = get(P_MW);
	p.mf = get(P_MF);
	p.ml = get(P_ML);
	p.detu = get(P_DETU);
	p.mo = get(P_MO);
	p.ms = get(P_MS);
	p.eo = get(P_EO);
	p.es = get(P_ES);
	p.bd = get(P_BD);
	p.bi = get(P_BI);
	p.keyb = get(P_KEYB);
	p.phaseReset = get(P_PHASE_RESET) != 0;
	p.tw = get(P_TW);
	p.tf = get(P_TF);
	p.tl = get(P_TL);
	p.tm = get(P_TM);
	p.vf = get(P_VF);
	p.vl = get(P_VL);
	// BASIS and MASTER VOLUME are plain potentiometers, not read by the
	// program: "nicht programmgebunden" [OM p.13].
	p.basis = clampf(v[P_BASIS], 0.f, 63.f) / 63.f;
	p.master = clampf(v[P_MASTER], 0.f, 63.f);
	for (int i = 0; i < kVoices; i++)
		p.semit[i] = get(P_SEMIT1 + i);
	p.ttune = get(P_TTUNE);
}

// ---------------------------------------------------------------------------
// The program memory
// ---------------------------------------------------------------------------

/** The hundred programs of the machine, 00 to 99 [OM p.9, p.16]. Here they
are empty when the module opens (the factory programs are ROM content) and are
saved with the Rack patch. A program holds the parameters marked "in a
program" in the list above, one byte each (the value less its minimum). */
struct Memory {
	static constexpr int kPrograms = 100;
	uint8_t data[kPrograms][P_COUNT];
	bool used[kPrograms];

	Memory() {
		clear();
	}
	void clear() {
		for (int n = 0; n < kPrograms; n++) {
			used[n] = false;
			for (int i = 0; i < P_COUNT; i++)
				data[n][i] = (uint8_t) (kParams[i].def - kParams[i].min);
		}
	}
	void store(int n, const float* v) {
		n = clampi(n, 0, kPrograms - 1);
		used[n] = true;
		for (int i = 0; i < P_COUNT; i++)
			data[n][i] = (uint8_t) clampi(whole(v[i] - kParams[i].min), 0, (int) (kParams[i].max - kParams[i].min));
	}
	/** Writes the stored parameters of program `n` into `v`; the others are
	left as they are. */
	void recall(int n, float* v) const {
		n = clampi(n, 0, kPrograms - 1);
		for (int i = 0; i < P_COUNT; i++)
			if (kParams[i].stored)
				v[i] = kParams[i].min + std::min((float) data[n][i], kParams[i].max - kParams[i].min);
	}
};

}  // namespace wave22
