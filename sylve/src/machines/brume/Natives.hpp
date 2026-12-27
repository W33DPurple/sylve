#pragma once
// BRUME: the native controls of each engine a layer can hold, in the order of
// the engine's own table where it has one (Mangrove, PS-3100, Arbhar, Plonk,
// Three Sisters: index = the engine's param id), and in the order of its
// Controls / Params structure where it has none (Easel, Solina, SMR). The tape
// loop is BRUME's own.
//
// Ranges come from the engines' tables. The defaults are BRUME's starting point
// for a drone (each one says where it departs from the engine's own default).
// A control a layer's Device page does not show is one BRUME sets itself: the
// pitch of a note, a button it presses, the polyphony.
#include "../../core/Quantum.hpp"
#include "Params.hpp"
#include "arbhar/Panel.hpp"
#include "../racine/mangrove/Panel.hpp"
#include "../racine/plonk/Panel.hpp"
#include "sisters/Panel.hpp"
#include "../ps3100/Panel.hpp"
#include "Nature.hpp"  // (SONS4) NATURE
#include "Additive.hpp"  // (SONS4) ADDITIVE
#include "DroneVox.hpp"  // (reana3) VOX
#include "Indus.hpp"  // (v2 FRICHE) the industrial engines
#include "Tanpura.hpp"  // (lot 0312) TANPURA
#include "ChaosDrone.hpp"  // (lot 0312) CHAOS
#include "Xpander.hpp"  // (lot 0312 rares) XPANDER
#include "Binaural.hpp"  // (lot 0312) BINAURAL
#include "SynthiDrone.hpp"  // (LOT0312) the Synthi AKS
#include "Baschet.hpp"  // (lot 2412) BASCHET
#include "Scanned.hpp"  // (lot 2412) SCANNED
#include "Ans.hpp"  // (lot 2412) ANS
#include "DroneCmd.hpp"  // (lot 2412) DRONECMD
#include "ResonaPad.hpp"  // (lot 2412 moteurs 2) RESONA
#include "Fourses.hpp"  // (lot 2512, circuits)
#include "Weird.hpp"

namespace brume {

// Easel: the complex oscillator and its modulation oscillator (BRUME takes the
// complex oscillator's own output, before the lo pass gates).
enum EaselN { E_PITCH, E_TIMBRE, E_SHAPE, E_OSC_SHAPE, E_MOD_RATIO, E_MOD_DEPTH, E_MOD_TYPE, E_MOD_WAVE, E_COUNT };
// Solina: solina::Controls.
enum SolinaN { SO_CONTRA, SO_CELLO, SO_VIOLA, SO_VIOLIN, SO_TRUMPET, SO_HORN, SO_BASS_VOL, SO_CRESC, SO_SUSTAIN, SO_VOLUME, SO_ENSEMBLE, SO_TUNING, SO_COUNT };
// SMR: smr::Controls and the two menu settings of its engine.
enum SmrN { R_Q, R_MORPH, R_NUDGE135, R_NUDGE246, R_FILTER, R_MODE, R_SLEW, R_INPUT, R_COUNT };
// The tape loop (BRUME's own).
enum TapeN { TP_LENGTH, TP_DEGRADE, TP_SATURATE, TP_WOW, TP_HISS, TP_DROPOUT, TP_HEAD, TP_COUNT };
// (ultime) The Taurus: taurus::Params, in its order (the foot buttons, the
// foot sliders, the VARIABLES box, the PROGRAMMED PRESET controls).
enum TaurusN {
	TA_PRESET, TA_OCTAVE, TA_GLIDE_ON, TA_DECAY_ON, TA_LOUDNESS, TA_FILTER, TA_TUNE, TA_BEAT, TA_GLIDE, TA_RANGE, TA_MIX, TA_OSCB,
	TA_ATTACK, TA_SUSTAIN, TA_DECAY, TA_CUTOFF, TA_EMPHASIS, TA_CONTOUR, TA_CATTACK, TA_CDECAY, TA_COUNT
};
// (ultime) The FM pad: two operators of the DX7 (algorithm 1: 2 into 1), the
// bytes of its patch BRUME writes.
enum FmN { FM_RATIO, FM_FINE, FM_INDEX, FM_FEEDBACK, FM_SWELL, FM_BRIGHT, FM_DETUNE, FM_CARRIER, FM_COUNT };
// (ultime) The wavetable: the PPG's sixteen tables (wave22::WaveStore), read
// band-limited by BRUME.
enum WaveN { WV_TABLE, WV_WAVE, WV_SPAN, WV_DRIFT, WV_DETUNE, WV_OSC2, WV_SUB, WV_GRIT, WV_COUNT };
// (ultime) The Mimeophon (ROSEE's, mimeo::Frame): its knobs and switches,
// then BRUME's HOLD (while a note sounds, or never).
enum MimeoN { MI_ZONE, MI_RATE, MI_REPEATS, MI_MIX, MI_COLOR, MI_HALO, MI_FLIP, MI_HOLD, MI_COUNT };

namespace natives {

inline const NativeTable& mangroveTable() {
	static const NativeDef d[mangrove::PARAMS_LEN] = {
		{"Pitch", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR, nullptr, true},
		{"Fine", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR, nullptr, true},
		{"Formant", 0.f, 1.f, 0.42f, core::DEV_DIAL, nullptr, true},     // 0.5 on the module
		{"Barrel", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Air", 0.f, 1.f, 0.62f, core::DEV_DIAL, nullptr, true},         // 0.5: a rounder wave
		{"AirCV", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, true},
		{"Constant", 0.f, 1.f, 0.f, core::DEV_SWITCH, "wave|formant", true},
		{"PhaseRst", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"G Attack", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
		{"G Decay", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"G Sustn", 0.f, 1.f, 1.f, core::DEV_DIAL, nullptr, true},
		{"AC Out", 0.f, 1.f, 1.f, core::DEV_SWITCH, "off|on", true},     // off on the module: the drone has no DC
	};
	static const NativeTable t = {d, mangrove::PARAMS_LEN, "the pitch of each note (V/8)"};
	return t;
}

inline const NativeTable& easelTable() {
	static const NativeDef d[E_COUNT] = {
		{"Pitch", -2.f, 2.f, 0.f, core::DEV_BIPOLAR, nullptr, true},
		{"Timbre", 0.f, 1.f, 0.25f, core::DEV_DIAL, nullptr, true},
		{"Shape", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Wave", 0.f, 2.f, 2.f, core::DEV_SWITCH, "spike|square|tri", true},
		{"ModRatio", 0.25f, 4.f, 1.5f, core::DEV_DIAL, nullptr, true},
		{"ModIndex", 0.f, 1.f, 0.12f, core::DEV_DIAL, nullptr, true},
		{"ModType", 0.f, 2.f, 2.f, core::DEV_SWITCH, "bal ext|AM|FM", true},
		{"ModWave", 0.f, 2.f, 2.f, core::DEV_SWITCH, "saw|square|tri", true},
	};
	static const NativeTable t = {d, E_COUNT, "the keyboard pitch of each note; the gates, envelope, pulser and sequencer are not in the layer"};
	return t;
}

inline const NativeTable& solinaTable() {
	static const NativeDef d[SO_COUNT] = {
		{"ContraB", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"Cello", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"Viola", 0.f, 1.f, 1.f, core::DEV_SWITCH, "off|on", true},
		{"Violin", 0.f, 1.f, 1.f, core::DEV_SWITCH, "off|on", true},
		{"Trumpet", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"Horn", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"BassVol", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"Cresc", 0.f, 1.f, 0.7f, core::DEV_DIAL, nullptr, true},
		{"Sustain", 0.f, 1.f, 0.9f, core::DEV_DIAL, nullptr, true},
		{"Volume", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"Ensembl", 0.f, 1.f, 1.f, core::DEV_SWITCH, "off|on", true},
		{"Tuning", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, true},
	};
	static const NativeTable t = {d, SO_COUNT, "the keys"};
	return t;
}

inline const NativeTable& ps3100Table() {
	static NativeDef d[ps3100::PARAMS_LEN];
	static qt::Built built{false};
	static const char* const names[ps3100::PARAMS_LEN] = {
		"Cutoff", "Peak", "Expand", "KbdFBal", "Attack", "Decay", "Sustain", "Release",
		"ResoInt", "Reso 1", "Reso 2", "Reso 3", "ResoMG2", "ResoExt", "AM Int", "AM On",
		"Wave", "PWM Int", "Scale", "Coarse", "Fine", "MG2 Freq", "Ensembl", "Hold",
		"FM On", "FM Pol", "FM MG1", "FM GEG", "FcM On", "FcM MG1", "FcM GEG", "MG1 Freq",
		"MG1 Wave", "MVCA Src", "S/H Clk", "S/H Sync", "KbdTrig", "GEG Dly", "GEG Atk", "GEG Rel",
		"GEG Auto", "GEG Pol", "VCA1 On", "VCA2 On", "VP1 A", "VP1 B", "VP2 A", "VP2 B",
		"VP2 In", "KbdVBal", "Fin Vol", "PhonVol", "Dir Vol", "Wheel", "Momentry", "PhaseRst",
		"T C", "T C#", "T D", "T D#", "T E", "T F", "T F#", "T G",
		"T G#", "T A", "T A#", "T B", "Drift",
	};
	if (!built) {
		for (int i = 0; i < ps3100::PARAMS_LEN; i++) {
			const ps3100::ParamInfo& p = ps3100::kPanel[i];
			bool sw = p.kind == ps3100::SWITCH;
			d[i] = {names[i], p.min, p.max, p.init, (uint8_t) (sw ? core::DEV_SWITCH : (p.min < 0.f ? core::DEV_BIPOLAR : core::DEV_DIAL)), nullptr, true};
		}
		d[ps3100::RELEASE_PARAM].steps = "release|half|damped";
		d[ps3100::WAVE_PARAM].steps = "tri|saw|rec 1:1|rec 1:2|pulse|PWM";
		d[ps3100::SCALE_PARAM].steps = "16'|8'|4'|2'";
		d[ps3100::MG1_WAVE_PARAM].steps = "tri|saw I|saw II|rec|pink|white";
		d[ps3100::KBD_TRIG_PARAM].steps = "off|1|2|3|4|5";
		// A drone: slow keys that ring on, the resonators swept, the ensemble.
		d[ps3100::CUTOFF_PARAM].def = 0.72f;
		d[ps3100::ATTACK_PARAM].def = 0.62f;
		d[ps3100::DECAY_PARAM].def = 0.72f;
		d[ps3100::RELEASE_PARAM].def = 0.f;  // RELEASE: a key fades at the speed of DECAY
		d[ps3100::RESO_INT_PARAM].def = 0.45f;
		d[ps3100::RESO_MG2_PARAM].def = 1.f;
		d[ps3100::MG2_FREQ_PARAM].def = 0.12f;
		d[ps3100::ENSEMBLE_PARAM].def = 1.f;
		d[ps3100::FINAL_VOL_PARAM].def = 0.45f;
		built = true;
	}
	static const NativeTable t = {d, ps3100::PARAMS_LEN, "the keys; in partials, the TEMPERAMENT knobs of the notes held"};
	return t;
}

inline const NativeTable& smrTable() {
	static const NativeDef d[R_COUNT] = {
		{"Res Q", 0.f, 1.f, 0.78f, core::DEV_DIAL, nullptr, true},
		{"Morph", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Nudge135", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Nudge246", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Filter", 0.f, 1.f, 0.f, core::DEV_SWITCH, "maxQ|BpRe", true},
		{"Passes", 0.f, 1.f, 0.f, core::DEV_SWITCH, "two|one", true},
		{"CV Slew", 0.f, 1.f, 1.f, core::DEV_SWITCH, "off|on", true},
		{"InLevel", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, R_COUNT, "the six frequencies (its TUNE input) and the six levels (sliders)"};
	return t;
}

// (lot2012 brume2) GRAIN SYNC, the native past the Arbhar's panel: OFF (0, as a
// patch of before: its row is 0 there) or a strike grain on each step of Core's grid.
enum GrainSync { GS_OFF, GS_4, GS_8, GS_16, GS_8T, kGrainSyncs };
inline const NativeTable& grainsTable() {
	static NativeDef d[arbhar::P_COUNT + 1];
	static qt::Built built{false};
	static const char* const names[arbhar::P_COUNT] = {
		"Scan", "Spray", "Intensty", "Length", "Pitch", "PitchDev", "Window", "Directn",
		"Layer", "Dry/Wet", "OutLevel", "InLevel", "Dub", "Sense", "Hold", "Mod",
		"Capture", "Strike", "Shift", "ModTargt", "Follow", "FolSpeed", "FolLoop", "LoopHold",
		"ScanCvFl", "InputMod", "Phase", "AnalogEm", "Onset", "CapCvMod", "CapBtnMd", "Accum",
		"RecLayer", "RndTime", "RndAmp", "QuantTab", "WT Tune", "StrkDly", "StrkTrig", "TrackHld",
	};
	if (!built) {
		for (int i = 0; i < arbhar::P_COUNT; i++) {
			const arbhar::ParamInfo& p = arbhar::kParams[i];
			d[i] = {names[i], p.min, p.max, p.def, (uint8_t) (p.steps ? core::DEV_NUMBER : (p.min < 0.f ? core::DEV_BIPOLAR : core::DEV_DIAL)), nullptr, true};
		}
		auto sw = [&](int id, const char* steps) {
			d[id].kind = core::DEV_SWITCH;
			d[id].steps = steps;
		};
		sw(arbhar::P_MOD_TARGET, "pan|hold|reverb|delay");
		sw(arbhar::P_FOLLOW, "off|on");
		sw(arbhar::P_FOLLOW_SPEED, "uni|bi|inv");
		sw(arbhar::P_FOLLOW_LOOP, "off|on");
		sw(arbhar::P_LOOP_HOLD, "off|on");
		sw(arbhar::P_SCAN_CV_FOLLOW, "speed|offset|both");
		sw(arbhar::P_ANALOG_EMU, "off|on");
		sw(arbhar::P_ONSET_MODE, "alpha|beta|gamma|delta|epsilon|zeta");
		sw(arbhar::P_RANDOM_TIMING, "off|on");
		sw(arbhar::P_RANDOM_AMP, "off|on");
		sw(arbhar::P_QUANT_TABLE, "chroma|octaves");
		sw(arbhar::P_TRACK_HOLD, "off|on");
		sw(arbhar::P_STRIKE_TRIG, "off|on");
		sw(arbhar::P_ACCUMULATIVE, "off|on");
		// BRUME presses Capture itself (the living capture), keeps the grains on
		// layer alpha, wet only, stereo in, phase corrected.
		for (int id : {arbhar::P_LAYER, arbhar::P_DRY_WET, arbhar::P_DUB, arbhar::P_CAPTURE, arbhar::P_STRIKE, arbhar::P_SHIFT,
		               arbhar::P_INPUT_MODE, arbhar::P_PHASE, arbhar::P_CAPTURE_CV_MODE, arbhar::P_CAPTURE_BTN_MODE,
		               arbhar::P_REC_LAYER, arbhar::P_STRIKE_DELAY})
			d[id].shown = false;
		d[arbhar::P_SCAN].def = 0.3f;
		d[arbhar::P_SPRAY].def = 0.35f;
		d[arbhar::P_INTENSITY].def = 0.72f;
		d[arbhar::P_LENGTH].def = 0.66f;
		d[arbhar::P_DIRECTION].def = 0.15f;
		d[arbhar::P_DRY_WET].def = 1.f;
		d[arbhar::P_IN_LEVEL].def = 0.45f;
		d[arbhar::P_MOD_TARGET].def = 0.f;  // panning: the Mod offset spreads the cloud (0 = coin toss)
		d[arbhar::P_INPUT_MODE].def = 1.f;
		d[arbhar::P_PHASE].def = 1.f;
		d[arbhar::P_COUNT] = {"GrnSync", 0.f, static_cast<float>(kGrainSyncs - 1), 0.f, core::DEV_SWITCH, "off|1/4|1/8|1/16|1/8T", true};
		built = true;
	}
	static const NativeTable t = {d, arbhar::P_COUNT + 1,
	                              "Capture (BRUME captures by itself, the living capture), Strike, Shift, the layer (alpha), Dry/Wet "
	                              "(wet), Dub (the layer's FEED), the input mode (stereo), the phase, the capture modes"};
	return t;
}

inline const NativeTable& plonkTable() {
	static NativeDef d[plonk::P_COUNT];
	static qt::Built built{false};
	static const char* const names[plonk::P_COUNT] = {
		"Pitch", "Decay", "X", "Y", "X Att", "Mod Att", "DecayAtt", "Y Att",
		"Mallet:N", "M Stiff", "N Attack", "N Decay", "N Densty", "N EnvTyp", "N LP Cut", "N LP Env",
		"N LP Q", "N HP Cut", "N HP Env", "N HP Q", "R Type", "R Decay", "R Positn", "R Tone",
		"R Inharm", "R LowCut", "PEnv Amt", "PEnv Dec", "Polyphny", "Octave", "Quantize", "OutGain",
		"Saturate", "Bitcrush", "VelMode", "X Dest", "X Depth", "Y Dest", "Y Depth", "Mod Dest",
		"ModDepth", "Pst A", "Pst B", "Morph To", "GateDly",
	};
	if (!built) {
		for (int i = 0; i < plonk::P_COUNT; i++) {
			const plonk::ParamInfo& p = plonk::kParams[i];
			d[i] = {names[i], p.min, p.max, p.def, (uint8_t) (p.steps ? core::DEV_NUMBER : (p.min < 0.f ? core::DEV_BIPOLAR : core::DEV_DIAL)), nullptr, true};
		}
		d[plonk::P_N_ENV_TYPE].kind = core::DEV_SWITCH;
		d[plonk::P_N_ENV_TYPE].steps = "AR|AHR";
		d[plonk::P_R_TYPE].kind = core::DEV_SWITCH;
		d[plonk::P_R_TYPE].steps = "string|beam|marimba|drumhead|membrane|plate";
		// The bow: noise only, held by the gate (AHR), a slow attack, a long
		// object; one voice per note.
		d[plonk::P_MIX].def = 127.f;
		d[plonk::P_N_ENV_TYPE].def = 1.f;
		d[plonk::P_N_ATTACK].def = 80.f;
		d[plonk::P_N_DECAY].def = 90.f;
		d[plonk::P_N_LP_CUT].def = 92.f;
		d[plonk::P_N_HP_CUT].def = 12.f;
		d[plonk::P_R_DECAY].def = 112.f;
		d[plonk::P_R_POSITION].def = 40.f;
		d[plonk::P_R_TONE].def = 58.f;
		d[plonk::P_POLYPHONY].def = 1.f;
		for (int id : {plonk::P_OCTAVE, plonk::P_QUANTIZE, plonk::P_POLYPHONY, plonk::P_VEL_MODE, plonk::P_PST_A, plonk::P_PST_B,
		               plonk::P_MORPH_TO, plonk::P_GATE_DELAY})
			d[id].shown = false;
		built = true;
	}
	static const NativeTable t = {d, plonk::P_COUNT,
	                              "the octave and the quantizer (the pitch of each note), the polyphony (one engine per note), "
	                              "VEL, Preset Step, Morph, the gate delay"};
	return t;
}

inline const NativeTable& sistersTable() {
	// (ultime) + "Input", BRUME's own, after the engine's five: what goes into
	// its ALL IN: the coloured noise (0, as before: a patch of before has 0
	// there) or the layer's SOURCE (the mix of the other layers, another
	// layer, Absorb), FEED its level: the Three Sisters as a filter.
	static const NativeDef d[sisters::PARAMS_LEN + 1] = {
		{"Freq", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR, nullptr, true},
		{"Span", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},       // 0.5 on the module
		{"Quality", 0.f, 1.f, 0.72f, core::DEV_DIAL, nullptr, true},   // 0.5: here it sings
		{"FM amt", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, true},
		{"Mode", 0.f, 1.f, 1.f, core::DEV_SWITCH, "crossovr|formant", true},
		{"Input", 0.f, 1.f, 0.f, core::DEV_SWITCH, "noise|source", true},
	};
	static const NativeTable t = {d, sisters::PARAMS_LEN + 1, "the V/8 of each note"};
	return t;
}

inline const NativeTable& tapeTable() {
	static const NativeDef d[TP_COUNT] = {
		{"Length", 1.f, 24.f, 11.f, core::DEV_NUMBER, nullptr, true},
		{"Degrade", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Saturate", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Wow", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Hiss", 0.f, 1.f, 0.15f, core::DEV_DIAL, nullptr, true},
		{"Dropout", 0.f, 1.f, 0.1f, core::DEV_DIAL, nullptr, true},
		{"Head", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, TP_COUNT, ""};
	return t;
}

// (ultime) The Taurus held as a drone pedal: the preset TAURUS, the glide on,
// a slow loudness attack, the filter half open.
inline const NativeTable& taurusTable() {
	static const NativeDef d[TA_COUNT] = {
		{"Preset", 0.f, 3.f, 1.f, core::DEV_SWITCH, "variable|taurus|tuba|bass", true},
		{"Octave", 0.f, 1.f, 0.f, core::DEV_SWITCH, "16'|8'", true},
		{"GlideOn", 0.f, 1.f, 1.f, core::DEV_SWITCH, "off|on", true},
		{"DecayOn", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"Loudness", 0.f, 1.f, 1.f, core::DEV_DIAL, nullptr, true},
		{"FootFilt", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Tune", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR, nullptr, true},
		{"Beat", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR, nullptr, true},
		{"Glide", 0.f, 1.f, 0.55f, core::DEV_DIAL, nullptr, true},
		{"Range", 0.f, 2.f, 0.f, core::DEV_SWITCH, "LO|MED|HI", true},
		{"B-Mix-A", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Osc B", 0.f, 1.f, 0.1053f, core::DEV_BIPOLAR, nullptr, true},  // (2026-12-26) unison (taurus::oscBRatio; 0.5: 6.1 semitones up), on VARIABLE
		{"Attack", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Sustain", 0.f, 1.f, 1.f, core::DEV_DIAL, nullptr, true},
		{"Decay", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Cutoff", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"Emphasis", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
		{"Contour", 0.f, 1.f, 0.25f, core::DEV_DIAL, nullptr, true},
		{"CntAtk", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"CntDecay", 0.f, 1.f, 0.8f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, TA_COUNT, "its pedalboard (the lowest note of the column, V/OCT and GATE), the output level"};
	return t;
}

// (ultime) The FM pad: a modulator that swells in slowly over a held carrier.
inline const NativeTable& fmTable() {
	static const NativeDef d[FM_COUNT] = {
		{"Ratio", 0.f, 7.f, 2.f, core::DEV_SWITCH, "0.5|1|2|3|4|5|6|7", true},
		{"Fine", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Index", 0.f, 1.f, 0.55f, core::DEV_DIAL, nullptr, true},
		{"Feedback", 0.f, 7.f, 2.f, core::DEV_NUMBER, nullptr, true},
		{"Swell", 0.f, 1.f, 0.55f, core::DEV_DIAL, nullptr, true},
		{"Bright", 0.f, 1.f, 0.7f, core::DEV_DIAL, nullptr, true},
		{"Detune", 0.f, 1.f, 0.6f, core::DEV_BIPOLAR, nullptr, true},
		{"Carrier", 0.f, 2.f, 0.f, core::DEV_SWITCH, "1|2|3", true},
	};
	static const NativeTable t = {d, FM_COUNT, "the key and the gate of each note, the four operators BRUME switches off"};
	return t;
}

// (ultime) The wavetable: a table of the PPG, a place in it, slowly drifting.
inline const NativeTable& waveTable() {
	static const NativeDef d[WV_COUNT] = {
		{"Table", 0.f, 15.f, 1.f, core::DEV_SWITCH,
		 "ResoSwp|Sin>Saw|Drawbar|Vowels|Choir|Bell|Glass|PulseW|Sync|Hollow|PhStrng|Altrnatr|SubBass|Grit|Ladder|Wild", true},
		{"Wave", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Span", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
		{"Drift", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Detune", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Osc 2", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Sub", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Grit", 0.f, 1.f, 0.f, core::DEV_SWITCH, "smooth|grit", true},
	};
	static const NativeTable t = {d, WV_COUNT, "the pitch of each note"};
	return t;
}

// (ultime) The Mimeophon as a source: it takes the layer's SOURCE (the mix of
// the other layers, another layer, Absorb) all the time; a note held = HOLD,
// its memory loops (a capture held); its level the notes'.
inline const NativeTable& mimeoTable() {
	static const NativeDef d[MI_COUNT] = {
		{"Zone", 0.f, 7.f, 3.f, core::DEV_NUMBER, nullptr, true},
		{"Rate", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Repeats", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"Mix", 0.f, 1.f, 1.f, core::DEV_DIAL, nullptr, true},
		{"Color", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"Halo", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Flip", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"Hold", 0.f, 1.f, 0.f, core::DEV_SWITCH, "notes|off", true},
	};
	static const NativeTable t = {d, MI_COUNT, "its input (the layer's source), HOLD (a note held)"};
	return t;
}

}  // namespace natives

// (SONS4) NATURE: the scene, how much of it, near or far, the wind's gusts,
// the colour, the width, the crossfade when the scene changes.
inline const NativeTable& natureTable() {
	static const NativeDef d[nature::NA_COUNT] = {
		{"Scene", 0.f, nature::SC_COUNT - 1.f, 0.f, core::DEV_SWITCH, nature::kSceneSteps, true, nature::SC_SWAMP},
		{"Density", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Size", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Gust", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Tone", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Wide", 0.f, 1.f, 0.7f, core::DEV_DIAL, nullptr, true},
		{"Cross", 0.f, 8.f, 3.f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, nature::NA_COUNT, "the notes held: the scene's level, the birds' pitches, the wind's whistle"};
	return t;
}

// (SONS4) ADDITIVE: the spectral envelope of its partials.
inline const NativeTable& additiveTable() {
	static const NativeDef d[additive::AD_COUNT] = {
		{"Partials", 1.f, 48.f, 24.f, core::DEV_NUMBER, nullptr, true},
		{"Slope", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Even", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR, nullptr, true},
		{"Stretch", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Formant", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Width", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Morph", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Shimmer", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Drift", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		// (lot 2412) the scan, the travel and the FM of the Verbos Harmonic Oscillator (Additive.hpp)
		{"Scan", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Center", 1.f, 8.f, 3.f, core::DEV_DIAL, nullptr, true},
		{"Span", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Travel", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"FM", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, additive::AD_COUNT, "the pitch of each note"};
	return t;
}

// (reana3) VOX: the source, the tract, the whistle, the breath (DroneVox.hpp).
inline const NativeTable& voxTable() {
	static const NativeDef d[vox::VX_COUNT] = {
		{"Mode", 0.f, 2.f, 0.f, core::DEV_SWITCH, "DIDGE|THROAT|PIPES", true},
		{"Vowel", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Move", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Overtone", 4.f, 16.f, 8.f, core::DEV_NUMBER, nullptr, true},
		{"Whistle", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Buzz", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Breath", 0.f, 1.f, 0.25f, core::DEV_DIAL, nullptr, true},
		{"Pulse", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Rate", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, vox::VX_COUNT, "the pitch of each drone (the lip, the throat, the reed)"};
	return t;
}

// (v2 FRICHE) The industrial engines (Indus.hpp) and STORM (NATURE's own engine,
// a dark storm by default).
inline const NativeTable& subharmTable() {
	static const NativeDef d[indus::SH_COUNT] = {
		{"Sub 1", 1.f, 16.f, 2.f, core::DEV_NUMBER, nullptr, true},
		{"Sub 2", 1.f, 16.f, 3.f, core::DEV_NUMBER, nullptr, true},
		{"Rhythm1", 0.f, 16.f, 3.f, core::DEV_NUMBER, nullptr, true},
		{"Rhythm2", 0.f, 16.f, 4.f, core::DEV_NUMBER, nullptr, true},
		{"Cutoff", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Reso", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Wave", 0.f, 1.f, 0.f, core::DEV_SWITCH, "saw|square", true},
		{"Decay", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Subs", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, indus::SH_COUNT, "the pitch of each note (the subs divide it)"};
	return t;
}
inline const NativeTable& feedbackTable() {
	static const NativeDef d[indus::FB_COUNT] = {
		{"Gain", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"Harmonc", 1.f, 8.f, 3.f, core::DEV_NUMBER, nullptr, true},
		{"Grit", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Wander", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Tone", 0.f, 1.f, 0.55f, core::DEV_DIAL, nullptr, true},
		{"Squeal", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Noise", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, indus::FB_COUNT, "the length of each loop (the note)"};
	return t;
}
inline const NativeTable& metalTable() {
	static const NativeDef d[indus::MT_COUNT] = {
		{"Material", 0.f, 3.f, 0.f, core::DEV_SWITCH, indus::kMetalSteps, true},
		{"Strike", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Rate", 0.f, 6.f, 4.f, core::DEV_SWITCH, indus::kDivSteps, true},
		{"Scrape", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Decay", 0.f, 1.f, 0.55f, core::DEV_DIAL, nullptr, true},
		{"Bright", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Spread", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Clang", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, indus::MT_COUNT, "the pitch of each sheet, the strikes (the tempo)"};
	return t;
}
inline const NativeTable& shepardTable() {
	static const NativeDef d[indus::SP_COUNT] = {
		{"Bars", 0.f, 4.f, 2.f, core::DEV_SWITCH, "1|2|4|8|16", true},
		{"Dir", 0.f, 1.f, 0.f, core::DEV_SWITCH, indus::kShepardDirSteps, true},
		{"Width", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Bright", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Detune", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, indus::SP_COUNT, "the pitch the octaves stand on, the glide (the tempo)"};
	return t;
}
inline const NativeTable& rumbleTable() {
	static const NativeDef d[indus::RU_COUNT] = {
		{"Rate", 0.f, 6.f, 4.f, core::DEV_SWITCH, indus::kDivSteps, true},
		{"Decay", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Punch", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Drive", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Rumble", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Offbeat", 0.f, 1.f, 0.f, core::DEV_SWITCH, "on|off-beat", true},
		{"Tail", 0.f, 1.f, 0.15f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, indus::RU_COUNT, "the pitch of the tail, its steps (the tempo)"};
	return t;
}
inline const NativeTable& humTable() {
	static const NativeDef d[indus::HU_COUNT] = {
		{"Source", 0.f, 2.f, 1.f, core::DEV_SWITCH, indus::kHumSourceSteps, true},
		{"Buzz", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Crackle", 0.f, 1.f, 0.25f, core::DEV_DIAL, nullptr, true},
		{"Flicker", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Tone", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Hiss", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
		{"Beat", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, indus::HU_COUNT, "the hum's pitch when Source = note (else the mains)"};
	return t;
}
inline const NativeTable& lyraTable() {
	// (LOT0312) The first eight as before (numbers and defaults); the machine's
	// switches and knobs past them, 0 = what the engine of before did (see
	// indus::Lyra).
	static const NativeDef d[indus::LY_COUNT] = {
		{"FM", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Sharp", 0.f, 1.f, 0.25f, core::DEV_DIAL, nullptr, true},
		{"Time", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Feedbck", 0.f, 1.f, 0.55f, core::DEV_DIAL, nullptr, true},
		{"Drive", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Mod", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Rate", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Detune", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Src 12", 0.f, 2.f, 0.f, core::DEV_SWITCH, indus::kLySourceSteps, true},
		{"Src 34", 0.f, 2.f, 0.f, core::DEV_SWITCH, indus::kLySourceSteps, true},
		{"Src 56", 0.f, 2.f, 0.f, core::DEV_SWITCH, indus::kLySourceSteps, true},
		{"Src 78", 0.f, 2.f, 0.f, core::DEV_SWITCH, indus::kLySourceSteps, true},
		{"Struct", 0.f, 1.f, 0.f, core::DEV_SWITCH, "2 LOOPS|1 LOOP", true},
		{"TotalFB", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"Vibrato", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"Freq B", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"LFO", 0.f, 1.f, 0.f, core::DEV_SWITCH, "OR|AND", true},
		{"Link", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"Dly Mod", 0.f, 1.f, 0.f, core::DEV_SWITCH, "LFO|SELF", true},
		{"ModWave", 0.f, 1.f, 0.f, core::DEV_SWITCH, "TRI|SQUARE", true},
		{"Wet", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, true},
		{"Hold", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Tail", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Time 2", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, true},
		{"Pitch A", -12.f, 12.f, 0.f, core::DEV_NUMBER, nullptr, true},
		{"Pitch B", -12.f, 12.f, 0.f, core::DEV_NUMBER, nullptr, true},
	};
	static const NativeTable t = {d, indus::LY_COUNT, "the tune of each voice: the note of its row"};
	return t;
}
inline const NativeTable& spectralTable() {
	static const NativeDef d[indus::SX_COUNT] = {
		{"Blur", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Partials", 4.f, 16.f, 12.f, core::DEV_NUMBER, nullptr, true},
		{"Freeze", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"Tilt", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Shift", -1.f, 2.f, 0.f, core::DEV_NUMBER, nullptr, true},
		{"Sharp", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Input", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, indus::SX_COUNT, "its input (the layer's SOURCE), the harmonics of the lowest note"};
	return t;
}
inline const NativeTable& stormTable() {
	static const NativeDef d[nature::NA_COUNT] = {
		{"Scene", 0.f, nature::SC_COUNT - 1.f, static_cast<float>(nature::SC_STORM), core::DEV_SWITCH, nature::kSceneSteps, true, nature::SC_SWAMP},
		{"Density", 0.f, 1.f, 0.65f, core::DEV_DIAL, nullptr, true},
		{"Size", 0.f, 1.f, 0.75f, core::DEV_DIAL, nullptr, true},
		{"Gust", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"Tone", 0.f, 1.f, 0.25f, core::DEV_DIAL, nullptr, true},
		{"Wide", 0.f, 1.f, 0.8f, core::DEV_DIAL, nullptr, true},
		{"Cross", 0.f, 8.f, 3.f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, nature::NA_COUNT, "the notes held: the storm's level, the wind's whistle"};
	return t;
}
/// (lot 0312) TANPURA: the eight encoders of the first page.
inline const NativeTable& tanpuraTable() {
	static const NativeDef d[tanpura::TP_COUNT] = {
		{"Rate", 0.f, 3.f, 2.f, core::DEV_SWITCH, tanpura::kRateSteps, true},
		{"Jawari", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"String 1", 0.f, 2.f, 0.f, core::DEV_SWITCH, tanpura::kString1Steps, true},
		{"Damp", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Symp", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Bright", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Spread", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"Drift", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, tanpura::TP_COUNT, "SA: the lowest note held (Core's tonic on the root row); the plucks: the tempo"};
	return t;
}
/// (lot 0312) CHAOS: the attractors of core/Chaos.hpp.
inline const NativeTable& chaosTable() {
	static const NativeDef d[chaosdrone::CD_COUNT] = {
		{"Attract", 0.f, 2.f, 0.f, core::DEV_SWITCH, core::chaos::kTypeSteps, true},
		{"Chaos", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Lock", 0.f, 1.f, 0.8f, core::DEV_DIAL, nullptr, true},
		{"Smooth", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Drift", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Sub", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Drive", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Detune", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, chaosdrone::CD_COUNT, "the notes held: each its attractor, on the note by Lock"};
	return t;
}

/// (lot 0312 rares) XPANDER: the voice, its filter and envelope, its LFOs, the matrix.
/// (lot 0412 rares2) M1-M3 reach every source and destination of the full
/// matrix; past them the codes of slots 4-20, the LFOs, envelopes, ramps and
/// lag (not on the pages: SOURCE's MATRIX page turns them).
inline const NativeTable& xpanderTable() {
	static NativeDef d[xpander::XP_COUNT] = {
		{"Mode", 0.f, 14.f, 3.f, core::DEV_SWITCH, racine::kXpanderModeSteps, true},
		{"Wave 1", 0.f, 6.f, 0.f, core::DEV_SWITCH, "SAW|PULSE|TRI|SAW+PLS|SAW+TRI|TRI+PLS|ALL", true},
		{"Wave 2", 0.f, 7.f, 1.f, core::DEV_SWITCH, racine::kXpanderWaveSteps, true},
		{"Detune", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"PW", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Sync", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true},
		{"FM", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},
		{"Cutoff", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Reso", 0.f, 1.f, 0.25f, core::DEV_DIAL, nullptr, true},
		{"Env Amt", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Env Atk", 0.f, 1.f, 0.55f, core::DEV_DIAL, nullptr, true},
		{"Env Dec", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"LFO 1", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"LFO 2", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
		{"M1 Src", 0.f, xpander::SR_COUNT - 1.f, 0.f, core::DEV_SWITCH, xpander::kSrcSteps, true},
		{"M1 Dst", 0.f, xpander::DS_COUNT - 1.f, 0.f, core::DEV_SWITCH, xpander::kDstSteps, true},
		{"M1 Amt", -1.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
		{"M2 Src", 0.f, xpander::SR_COUNT - 1.f, 1.f, core::DEV_SWITCH, xpander::kSrcSteps, true},
		{"M2 Dst", 0.f, xpander::DS_COUNT - 1.f, 1.f, core::DEV_SWITCH, xpander::kDstSteps, true},
		{"M2 Amt", -1.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"M3 Src", 0.f, xpander::SR_COUNT - 1.f, 3.f, core::DEV_SWITCH, xpander::kSrcSteps, true},
		{"M3 Dst", 0.f, xpander::DS_COUNT - 1.f, 0.f, core::DEV_SWITCH, xpander::kDstSteps, true},
		{"M3 Amt", -1.f, 1.f, 0.25f, core::DEV_DIAL, nullptr, true},
	};
	static qt::Built built{false};
	if (!built) {  // (lot 0412) the codes (buildTables() calls this first, off the audio thread)
		static const char* kNames[racine::xpm::kCodes] = {"", "", "", "M4", "M5", "M6", "M7", "M8", "M9", "M10", "M11", "M12", "M13",
		                                                  "M14", "M15", "M16", "M17", "M18", "M19", "M20", "LFO1 cd", "LFO2 cd", "LFO3 cd",
		                                                  "LFO4 cd", "LFO5 cd", "ENV1 A", "ENV2 A", "ENV3 A", "ENV4 A", "ENV5 A", "ENV1 B",
		                                                  "ENV2 B", "ENV3 B", "ENV4 B", "ENV5 B", "RAMP 1", "RAMP 2", "RAMP 3", "RAMP 4", "LAG"};
		float c[racine::xpm::kCodes];
		xpander::codeDefaults(c);
		for (int k = 3; k < racine::xpm::kCodes; k++)
			d[xpander::nativeOfCode(k)] = {kNames[k], 0.f, 16777215.f, c[k], core::DEV_NUMBER, nullptr, false};
		built = true;
	}
	static const NativeTable t = {d, xpander::XP_COUNT, "the notes of the column, six at a time; the matrix's codes (its page)"};
	return t;
}
/// (lot 0312) BINAURAL (Binaural.hpp): theta by default (6 Hz between the ears),
/// a light isochronic pulse on the sixteenths, each sine in its ear.
inline const NativeTable& binauralTable() {
	static const NativeDef d[binaural::BN_COUNT] = {
		{"Beat", 0.5f, 12.f, 6.f, core::DEV_DIAL, nullptr, true},
		{"Pulse", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Rate", 0.f, 4.f, 3.f, core::DEV_SWITCH, binaural::kRateSteps, true},
		{"Soft", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Width", 0.f, 1.f, 1.f, core::DEV_DIAL, nullptr, true},
		{"Harm", 0.f, 1.f, 0.15f, core::DEV_DIAL, nullptr, true},
		{"Noise", 0.f, 1.f, 0.1f, core::DEV_DIAL, nullptr, true},
		{"Drift", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
		{"Fold", 0.f, 1.f, 1.f, core::DEV_SWITCH, binaural::kFoldSteps, true},
	};
	static const NativeTable t = {d, binaural::BN_COUNT, "the carriers (each note held, folded into 100-800 Hz)"};
	return t;
}

/// (LOT0312) The Synthi AKS (SynthiDrone.hpp): its patch, the levels of what
/// modulates, oscillator 3, the filter, the trapezoid, the springs, the
/// joystick, four pins more, oscillator 2 against the note.
inline const NativeTable& synthiTable() {
	using namespace synthidrone;
	static const NativeDef d[SY_ALL] = {
		{"Patch", 0.f, PT_COUNT - 1.f, 0.f, core::DEV_SWITCH, kPatchSteps, true},
		{"X-Mod", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Rate", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Cutoff", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Respnse", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Trapez", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Spring", 0.f, 1.f, 0.f, core::DEV_DIAL, nullptr, true},  // off: the springs cost 1.9 % of a core
		{"Stick X", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, true},
		{"Stick Y", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, true},
		{"Pin 1", 0.f, kPinCount - 1.f, 0.f, core::DEV_SWITCH, pinSteps(), true},
		{"Pin 2", 0.f, kPinCount - 1.f, 0.f, core::DEV_SWITCH, pinSteps(), true},
		{"Pin 3", 0.f, kPinCount - 1.f, 0.f, core::DEV_SWITCH, pinSteps(), true},
		{"Pin 4", 0.f, kPinCount - 1.f, 0.f, core::DEV_SWITCH, pinSteps(), true},
		{"Osc 3", 0.f, 2.f, 0.f, core::DEV_SWITCH, kOsc3Steps, true},
		{"Interval", -12.f, 24.f, 7.f, core::DEV_NUMBER, nullptr, true},
		{"Detune", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
		{"Shape", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, true},
		{"Colour", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		// (LOT0412 grille) The patchboard by hand (the Push's MATRIX page; hidden:
		// switches, so that a morph takes them whole at its middle).
		{"MtxPatch", 0.f, static_cast<float>(PT_COUNT), 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx1A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx1I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx2A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx2I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx3A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx3I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx4A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx4I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx5A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx5I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx6A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx6I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx7A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx7I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx8A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx8I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx9A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx9I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx10A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx10I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx11A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx11I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx12A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx12I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx13A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx13I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx14A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx14I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx15A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx15I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx16A", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
		{"Mtx16I", 0.f, kMatrixWordMax, 0.f, core::DEV_SWITCH, nullptr, false},
	};
	static const NativeTable t = {d, SY_ALL, "the notes: oscillators 1 and 2 on the first two rows; the pins by hand (Device > SOURCE > MATRIX)"};
	return t;
}

/// (lot 2412) BASCHET (Baschet.hpp): the Cristal Baschet: glass rods rubbed, the pressure swells.
inline const NativeTable& baschetTable() {
	static const NativeDef d[baschet::BA_COUNT] = {
		{"Force", 0.f, 1.f, 0.45f, core::DEV_DIAL, nullptr, true},
		{"Speed", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Grip", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Ring", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Whisker", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Wh Tune", 2.f, 9.f, 6.f, core::DEV_DIAL, nullptr, true},
		{"Panel", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Hand", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, baschet::BA_COUNT, "each note held is a glass rod under a wet finger"};
	return t;
}

/// (lot 2412) SCANNED (Scanned.hpp): scanned synthesis: a slow ring of masses read at the pitch.
inline const NativeTable& scannedTable() {
	static const NativeDef d[scanned::SC_COUNT] = {
		{"Hammer", 0.f, 3.f, 1.f, core::DEV_SWITCH, scanned::kHammerSteps, true},
		{"Strength", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Damping", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Tension", 0.f, 1.f, 0.4f, core::DEV_DIAL, nullptr, true},
		{"Centre", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Strike", 0.f, 6.f, 0.f, core::DEV_SWITCH, scanned::kStrikeSteps, true},
		{"Stir", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, scanned::SC_COUNT, "each note held reads its own ring of masses"};
	return t;
}

/// (lot 2512, circuits) FOURSES (Fourses.hpp): four slopes in one tube.
inline const NativeTable& foursesTable() {
	static const NativeDef d[fourses::FO_COUNT] = {
		{"Rates", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Bounce", 0.f, 1.f, 0.7f, core::DEV_DIAL, nullptr, true},
		{"Lock", 0.f, fourses::kLocks - 1.f, 1.f, core::DEV_SWITCH, fourses::kLockSteps, true},
		{"Pulse", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
		{"Drift", 0.f, 1.f, 0.1f, core::DEV_DIAL, nullptr, true},
		{"Wide", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, fourses::FO_COUNT, "four balls in a tube; LOCK puts them back every n turns of the note"};
	return t;
}
/// (lot 2512, circuits) WEIRD (Weird.hpp): the toy of two voices and a filter.
inline const NativeTable& weirdTable() {
	static const NativeDef d[weird::WE_COUNT] = {
		{"Wacky", -24.f, 24.f, -5.f, core::DEV_NUMBER, nullptr, true},
		{"Meet", 0.f, 3.f, 3.f, core::DEV_SWITCH, weird::kMeetSteps, true},
		{"Zany", 0.f, weird::kZanys - 1.f, 4.f, core::DEV_SWITCH, weird::kZanySteps, true},
		{"Jump", 0.f, 24.f, 7.f, core::DEV_NUMBER, nullptr, true},
		{"Unusual", 0.f, 1.f, 0.2f, core::DEV_DIAL, nullptr, true},
		{"Odd", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Drift", 0.f, 1.f, 0.1f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, weird::WE_COUNT, "WACKY holds the note back, ZANY shakes it JUMP semitones"};
	return t;
}

/// (lot 2412 moteurs 2) RESONA (ResonaPad.hpp): Rings' resonators, struck, blown, or driven by the SOURCE.
inline const NativeTable& resonaTable() {
	static const NativeDef d[resona::RE_COUNT] = {
		{"Model", 0.f, moteurs::rings::kModels - 1.f, 0.f, core::DEV_SWITCH, moteurs::rings::kModelSteps, true},
		{"Struct", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Damping", 0.f, 1.f, 0.75f, core::DEV_DIAL, nullptr, true},
		{"Breath", 0.f, 1.f, 0.35f, core::DEV_DIAL, nullptr, true},
		{"Strike", 0.f, 6.f, 3.f, core::DEV_SWITCH, resona::kStrikeSteps, true},
		{"Wide", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, resona::RE_COUNT, "each note held is a resonator; the layer's SOURCE rings it"};
	return t;
}

/// (lot 2412) ANS (Ans.hpp): the ANS: a drawn plate of 72 tones an octave, read along.
inline const NativeTable& ansTable() {
	static const NativeDef d[ans::AN_COUNT] = {
		{"Image", 0.f, ans::kImages - 1.f, 7.f, core::DEV_NUMBER, nullptr, true},
		{"Strokes", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Slope", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Length", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"Height", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Chord", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
		{"Speed", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, ans::AN_COUNT, "each note held hangs the plate at its height"};
	return t;
}

/// (lot 2412) DRONECMD (DroneCmd.hpp): two oscillators, a band-pass that sings, two LFOs locked together.
inline const NativeTable& dronecmdTable() {
	static const NativeDef d[dronecmd::DC_COUNT] = {
		{"Waves", 0.f, 3.f, 0.f, core::DEV_SWITCH, dronecmd::kWaveSteps, true},
		{"Osc 2", -12.f, 12.f, 0.f, core::DEV_NUMBER, nullptr, true},
		{"Beat", 0.f, 1.f, 0.25f, core::DEV_DIAL, nullptr, true},
		{"Mix", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Rate", 0.f, 7.f, 4.f, core::DEV_SWITCH, dronecmd::kRateSteps, true},
		{"Shape", 0.f, 1.f, 0.15f, core::DEV_DIAL, nullptr, true},
		{"Depth", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, true},
		{"Pulse", 0.f, 3.f, 2.f, core::DEV_SWITCH, dronecmd::kPulseSteps, true},
		{"P.Depth", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, true},
		{"Reso", 0.f, 1.f, 0.6f, core::DEV_DIAL, nullptr, true},
	};
	static const NativeTable t = {d, dronecmd::DC_COUNT, "each note held has its two oscillators and its filter"};
	return t;
}

inline const NativeTable& nativeTable(int kind) {
	switch (kind) {
		case K_MANGROVE: return natives::mangroveTable();
		case K_EASEL: return natives::easelTable();
		case K_SOLINA: return natives::solinaTable();
		case K_PS3100: return natives::ps3100Table();
		case K_SMR: return natives::smrTable();
		case K_GRAINS: return natives::grainsTable();
		case K_PLONK: return natives::plonkTable();
		case K_SISTERS: return natives::sistersTable();
		case K_TAURUS: return natives::taurusTable();  // (ultime)
		case K_FM: return natives::fmTable();
		case K_WAVE: return natives::waveTable();
		case K_MIMEO: return natives::mimeoTable();
		case K_NATURE: return natureTable();  // (SONS4)
		case K_ADDITIVE: return additiveTable();
		case K_VOX: return voxTable();  // (reana3)
		case K_SUBHARM: return subharmTable();  // (v2 FRICHE)
		case K_FEEDBACK: return feedbackTable();
		case K_METAL: return metalTable();
		case K_SHEPARD: return shepardTable();
		case K_RUMBLE: return rumbleTable();
		case K_HUM: return humTable();
		case K_LYRA: return lyraTable();
		case K_SPECTRAL: return spectralTable();
		case K_STORM: return stormTable();
		case K_TANPURA: return tanpuraTable();  // (lot 0312)
		case K_CHAOS: return chaosTable();      // (lot 0312)
		case K_XPANDER: return xpanderTable();  // (lot 0312 rares)
		case K_BINAURAL: return binauralTable();  // (lot 0312)
		case K_SYNTHI: return synthiTable();  // (LOT0312)
		case K_BASCHET: return baschetTable();  // (lot 2412)
		case K_SCANNED: return scannedTable();  // (lot 2412)
		case K_ANS: return ansTable();  // (lot 2412)
		case K_DRONECMD: return dronecmdTable();  // (lot 2412)
		case K_RESONA: return resonaTable();  // (lot 2412 moteurs 2)
		case K_FOURSES: return foursesTable();  // (lot 2512, circuits)
		case K_WEIRD: return weirdTable();
		default: return natives::tapeTable();
	}
}

/// The defaults of an engine's native controls.
inline void nativeDefaults(int kind, float* v) {
	const NativeTable& t = nativeTable(kind);
	for (int i = 0; i < kNativeMax; i++)
		v[i] = i < t.count ? t.defs[i].def : 0.f;
}

/// Every table, built once (the module's constructor calls it: nothing is built
/// on the audio thread).
inline void buildTables() {
	paramTable();
	extraTable();
	for (int k = 0; k < K_COUNT; k++)
		nativeTable(k);
}

static_assert(ps3100::PARAMS_LEN <= kNativeMax, "PS-3100 panel fits");
static_assert(arbhar::P_COUNT + 1 < kSoundLevelSlot, "Arbhar panel and GRAIN SYNC fit");
static_assert(plonk::P_COUNT <= kNativeMax, "Plonk panel fits");
static_assert(synthidrone::SY_ALL <= kNativeMax, "the Synthi with its patchboard by hand fits");  // (LOT0412 grille)
// (lot 0812B) the last slot is the level of a starting point (kSoundLevelSlot)
static_assert(ps3100::PARAMS_LEN <= kSoundLevelSlot && arbhar::P_COUNT <= kSoundLevelSlot && plonk::P_COUNT <= kSoundLevelSlot && synthidrone::SY_ALL <= kSoundLevelSlot, "the level of a starting point has its slot");

}  // namespace brume
