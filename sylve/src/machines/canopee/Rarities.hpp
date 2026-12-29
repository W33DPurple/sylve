#pragma once
// (2026-12-25, lot 2412 moteurs 3) CANOPEE's RARITIES: six instruments that nothing else
// in the house plays, in one engine (the last place of the native locks, E_COUNT <= 38),
// chosen by MODEL (each an entry of the Engine list: Instruments.inl) as the winds and the plucked strings are:
//   FORMANT   the formant synthesis of the Yamaha FS1R      rare/Formant.hpp
//   CROSS PW  the crossed pulse widths of the Elka Synthex  rare/CrossPw.hpp
//   NOVA      the Hammond Novachord                         rare/Novachord.hpp
//   ONDIO     the Ondioline (and the Clavioline)            rare/Ondioline.hpp
//   VAL TONE  the Casio VL-1                                rare/VlTone.hpp
//   ADD 8BIT  the additive side of the Casio SK-1           rare/SkAdd.hpp
// (2026-12-25, moteurs 5) then, after them in every list that is saved:
//   VOX HUM   the Moog Polymoog and its Vox Humana          rare/VoxHum.hpp
//   ENSEMBLE  the string machines that are not the Solina   rare/Ensemble.hpp
//   STYLO     the Stylophone                                rare/Stylus.hpp
//   OPTI      the Optigan, its discs drawn here             rare/Optical.hpp
// Each has its own seven settings on the first Device page, which follows MODEL (RareHost:
// pages()); then what they share: FILTER (four poles, a voice; open it is hardly there),
// AMP, MOD. Eight notes, whatever the instrument had. The settings of the others keep
// their place while one plays: MODEL back, its sound is back.
// Sources: ref/moteurs/{fs1r,synthex,novachord,ondioline,vl1,sk1}/SOURCES.md. The shared
// part (one filter envelope, one LFO, the ranges) and the sounds below: est., ours.
// Pure C++17, no Rack header, nothing allocated after construction, no preset copied.
#include "../juno106/Chorus.hpp"
#include "OwnPoly.hpp"
#include "rare/CrossPw.hpp"
#include "rare/Ensemble.hpp"
#include "rare/Formant.hpp"
#include "rare/Novachord.hpp"
#include "rare/Ondioline.hpp"
#include "rare/Optical.hpp"
#include "rare/SkAdd.hpp"
#include "rare/Stylus.hpp"
#include "rare/VlTone.hpp"
#include "rare/VoxHum.hpp"

namespace rare {

using ownpoly::clampf;

enum Model { M_FORMANT, M_CROSS, M_NOVA, M_ONDIO, M_VAL, M_ADD, M_VOX, M_ENS, M_STYLO, M_OPTI, M_COUNT };
constexpr int kModelsBefore = M_VOX;  // the list the locks of before were written over; their settings keep their places
enum Param {
	P_MODEL,
	P_OWN,  // the seven settings of each model, model by model
	P_FM_ = P_OWN, P_XP_ = P_OWN + kOwn, P_NV_ = P_OWN + 2 * kOwn, P_ON_ = P_OWN + 3 * kOwn, P_VL_ = P_OWN + 4 * kOwn, P_SK_ = P_OWN + 5 * kOwn,
	P_CUTOFF = P_OWN + kModelsBefore * kOwn, P_RESO, P_ENVAMT, P_FATTACK, P_FDECAY, P_FSUS, P_KEYTRK, P_PRESS,
	P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_VEL, P_SPREAD, P_TUNE, P_LEVEL,
	P_LFORATE, P_VIBRATO, P_VIBDLY, P_MOTION, P_CHORUS,
	P_NEW,  // the settings of the models added after, model by model
	P_COUNT = P_NEW + (M_COUNT - kModelsBefore) * kOwn
};
constexpr int own(int model, int k) { return (model < kModelsBefore ? P_OWN + model * kOwn : P_NEW + (model - kModelsBefore) * kOwn) + k; }
/// The model setting `p` belongs to, -1 = what they share.
constexpr int modelOf(int p) { return p >= P_NEW ? kModelsBefore + (p - P_NEW) / kOwn : (p >= P_OWN && p < P_CUTOFF ? (p - P_OWN) / kOwn : -1); }
constexpr int kVoices = 8;

/// Four poles in a loop, the poles mixed for the modes of the CEM3320 as the Synthex wires it.
struct Poles {
	float s[4] = {};
	void reset() { s[0] = s[1] = s[2] = s[3] = 0.f; }
	float step(float x, float g, float k, int mode) {
		const float a = 1.f / (1.f + g), G = g * a;
		const float S = a * (s[3] + G * (s[2] + G * (s[1] + G * s[0])));
		float u = (x * (1.f + 0.35f * k) - k * S) / (1.f + k * G * G * G * G);
		u = 2.5f * core::mot::sat(u * 0.4f);
		float y[5] = {u};
		for (int i = 0; i < 4; i++) {
			const float v = (y[i] - s[i]) * G;
			y[i + 1] = v + s[i];
			s[i] = y[i + 1] + v;
		}
		switch (mode) {
			case 1: return 4.f * (y[2] - 2.f * y[3] + y[4]);  // band, 12 dB a side
			case 2: return 2.f * (y[1] - y[2]);               // band, 6 dB a side
			case 3: return y[0] - 2.f * y[1] + y[2];          // high, 12 dB
			default: return y[4];
		}
	}
};

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr const char* kModelSteps = "FORMANT|CROSS PW|NOVA|ONDIO|VAL TONE|ADD 8BIT|VOX HUM|ENSEMBLE|STYLO|OPTI";
#define RARE_PCT(name, def) {name, 0.f, 1.f, def, false, core::DEV_PERCENT, nullptr}
#define RARE_DIAL(name, def) {name, 0.f, 1.f, def, false, core::DEV_DIAL, nullptr}
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Model", 0.f, M_COUNT - 1.f, 0.f, true, core::DEV_SWITCH, kModelSteps},
		// FORMANT
		RARE_PCT("Vowel", 0.05f), RARE_DIAL("Size", 0.5f), RARE_PCT("Width", 0.3f), RARE_PCT("Skirt", 0.2f),
		RARE_PCT("Breath", 0.15f), RARE_PCT("FM", 0.f), RARE_PCT("Sweep", 0.f),
		// CROSS PW
		{"Wave", 0.f, 3.f, 1.f, true, core::DEV_SWITCH, "SAW|PULSE|SAW+PUL|TRI"}, RARE_PCT("Osc Mix", 0.5f),
		{"Interval", 0.f, 7.f, 3.f, true, core::DEV_SWITCH, "-24|-12|-5|0|+7|+12|+19|+24"},
		RARE_PCT("Width", 0.1f), RARE_PCT("X-PWM", 0.5f), RARE_PCT("Ring", 0.f),
		{"Filter", 0.f, 3.f, 0.f, true, core::DEV_SWITCH, "LP 24|BP 12|BP 6|HP 12"},
		// NOVA
		RARE_PCT("Deep", 0.6f), RARE_PCT("Res 400", 0.6f), RARE_PCT("Res 800", 0.4f), RARE_PCT("Res 2k", 0.4f),
		RARE_PCT("Brill", 0.3f), RARE_PCT("Full", 0.4f), RARE_PCT("Mellow", 0.2f),
		// ONDIO
		RARE_PCT("Pulse", 0.15f), RARE_PCT("Blunt", 0.2f), RARE_PCT("Thin", 0.1f), RARE_DIAL("Coil", 0.45f),
		RARE_PCT("Damp", 0.3f), RARE_PCT("Sub Oct", 0.f), RARE_PCT("Grit", 0.2f),
		// VAL TONE
		{"Wave", 0.f, 6.f, 1.f, true, core::DEV_SWITCH, "PIANO|FANTASY|VIOLIN|FLUTE|GUITAR 1|GUITAR 2|HORN"},
		{"Octave", 0.f, 2.f, 1.f, true, core::DEV_SWITCH, "LOW|MID|HIGH"},
		RARE_PCT("Soft", 0.3f), RARE_PCT("Steps", 0.45f), RARE_PCT("Siren", 0.f), RARE_DIAL("Speed", 0.55f), RARE_PCT("Tremolo", 0.f),
		// ADD 8BIT
		RARE_PCT("16'", 0.4f), RARE_PCT("8'", 0.9f), RARE_PCT("5 1/3'", 0.f), RARE_PCT("4'", 0.6f),
		RARE_PCT("2 2/3'", 0.4f), RARE_PCT("Highs", 0.3f), RARE_PCT("Lo-Fi", 0.3f),
		// FILTER
		RARE_DIAL("Cutoff", 0.85f), RARE_PCT("Reso", 0.05f), RARE_PCT("Env Amt", 0.f), RARE_DIAL("F Attack", 0.f),
		RARE_DIAL("F Decay", 0.55f), RARE_DIAL("F Sus", 0.3f), RARE_PCT("Key Trk", 0.3f), RARE_PCT("Press", 0.4f),
		// AMP
		RARE_DIAL("Attack", 0.12f), RARE_DIAL("Decay", 0.6f), RARE_DIAL("Sustain", 0.8f), RARE_DIAL("Release", 0.45f),
		RARE_PCT("Vel", 0.5f), RARE_PCT("Spread", 0.4f), {"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr}, RARE_PCT("Level", 0.7f),
		// MOD
		RARE_DIAL("LFO Rate", 0.6f), RARE_PCT("Vibrato", 0.12f), RARE_DIAL("Vib Dly", 0.4f), RARE_PCT("Motion", 0.f),
		{"Chorus", 0.f, 3.f, 0.f, true, core::DEV_SWITCH, "OFF|1|2|3"},
		// VOX HUM
		RARE_PCT("Layers", 0.5f), RARE_PCT("Width", 0.6f), RARE_PCT("Waver", 0.55f), RARE_PCT("Low", 0.5f),
		RARE_PCT("Mid", 0.75f), RARE_PCT("High", 0.5f), RARE_DIAL("Shift", 0.5f),
		// ENSEMBLE
		{"Type", 0.f, 2.f, 0.f, true, core::DEV_SWITCH, "OMNI|LOGAN|RS"}, RARE_PCT("Cello", 0.5f), RARE_PCT("Viola", 0.8f),
		RARE_PCT("Violin", 0.6f), RARE_PCT("Tone", 0.55f), RARE_PCT("Depth", 0.6f), RARE_DIAL("Speed", 0.5f),
		// STYLO
		RARE_PCT("Buzz", 0.45f), RARE_DIAL("Tone", 0.6f), RARE_DIAL("Slide", 0.f), RARE_PCT("Scratch", 0.35f),
		RARE_PCT("Wobble", 0.4f), RARE_PCT("Wah", 0.f), RARE_PCT("Sub Oct", 0.f),
		// OPTI
		{"Disc", 0.f, 4.f, 0.f, true, core::DEV_SWITCH, Optical::kDiscs}, RARE_DIAL("Turn", 0.4f), RARE_PCT("Wow", 0.35f), RARE_PCT("Dust", 0.4f),
		RARE_PCT("Leak", 0.3f), RARE_PCT("Wear", 0.4f), RARE_PCT("Splice", 0.3f),
	};
#undef RARE_PCT
#undef RARE_DIAL
	static constexpr int kPages = M_COUNT + 3;  // RareHost shows four: the model's, then these three
	static constexpr const char* kPageNames[kPages] = {"FORMANT", "CROSS PW", "NOVA", "ONDIO", "VAL TONE", "ADD 8BIT", "VOX HUM", "ENSEMBLE", "STYLO", "OPTI", "FILTER", "AMP", "MOD"};
#define RARE_PAGE(m) {P_MODEL, own(m, 0), own(m, 1), own(m, 2), own(m, 3), own(m, 4), own(m, 5), own(m, 6)}
	static constexpr int kPageParams[kPages][8] = {
		RARE_PAGE(0), RARE_PAGE(1), RARE_PAGE(2), RARE_PAGE(3), RARE_PAGE(4), RARE_PAGE(5), RARE_PAGE(6), RARE_PAGE(7), RARE_PAGE(8), RARE_PAGE(9),
		{P_CUTOFF, P_RESO, P_ENVAMT, P_FATTACK, P_FDECAY, P_FSUS, P_KEYTRK, P_PRESS},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_VEL, P_SPREAD, P_TUNE, P_LEVEL},
		{P_LFORATE, P_VIBRATO, P_VIBDLY, P_MOTION, P_CHORUS, -1, -1, -1},
	};
#undef RARE_PAGE
	static constexpr int kFirst[8] = {P_MODEL, P_CUTOFF, P_RESO, P_ENVAMT, P_ATTACK, P_RELEASE, P_MOTION, P_CHORUS};  // the same with every MODEL (the panel keeps the names)
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "MODEL the instrument, its page is next  MOTION moves it";
	static constexpr const char* kPressWhat = "each key: filter, vibrato (PRESS)";
	static constexpr bool kPerVoice = true;
	static constexpr int kFactoryCount = 24;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Talking Pad", {{P_MODEL, M_FORMANT}, {own(0, 0), 0.3f}, {own(0, 2), 0.35f}, {own(0, 4), 0.3f}, {P_MOTION, 0.6f}, {P_LFORATE, 0.1f}, {P_ATTACK, 0.6f}, {P_SUSTAIN, 0.9f}, {P_RELEASE, 0.7f}, {P_CHORUS, 1.f}, {P_SPREAD, 0.7f}}},
		{"Yah Keys", {{P_MODEL, M_FORMANT}, {own(0, 0), 0.1f}, {own(0, 2), 0.45f}, {own(0, 5), 0.35f}, {own(0, 6), 0.5f}, {P_ATTACK, 0.f}, {P_DECAY, 0.62f}, {P_SUSTAIN, 0.2f}, {P_FDECAY, 0.45f}, {P_FSUS, 0.35f}, {P_VIBRATO, 0.f}}},
		{"Formant Glass", {{P_MODEL, M_FORMANT}, {own(0, 0), 0.5f}, {own(0, 1), 0.8f}, {own(0, 2), 0.f}, {own(0, 3), 0.f}, {own(0, 4), 0.f}, {own(0, 5), 0.25f}, {P_ATTACK, 0.f}, {P_DECAY, 0.65f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.6f}, {P_CHORUS, 1.f}}},
		{"Laser Strings", {{P_MODEL, M_CROSS}, {own(1, 0), 1.f}, {own(1, 4), 0.75f}, {P_LEVEL, 0.55f}, {P_CUTOFF, 0.75f}, {P_ATTACK, 0.45f}, {P_SUSTAIN, 0.95f}, {P_RELEASE, 0.65f}, {P_CHORUS, 3.f}, {P_SPREAD, 0.7f}, {P_VIBRATO, 0.08f}}},
		{"Ring Stab", {{P_MODEL, M_CROSS}, {own(1, 0), 2.f}, {own(1, 2), 4.f}, {own(1, 5), 0.5f}, {P_LEVEL, 1.f}, {P_CUTOFF, 0.55f}, {P_RESO, 0.35f}, {P_ENVAMT, 0.6f}, {P_ATTACK, 0.f}, {P_DECAY, 0.6f}, {P_SUSTAIN, 0.2f}, {P_FDECAY, 0.4f}, {P_FSUS, 0.f}, {P_VIBRATO, 0.f}}},
		{"Deep Width", {{P_MODEL, M_CROSS}, {own(1, 0), 1.f}, {own(1, 2), 1.f}, {own(1, 4), 0.6f}, {P_CUTOFF, 0.45f}, {P_RESO, 0.3f}, {P_ENVAMT, 0.4f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.7f}, {P_RELEASE, 0.25f}, {P_FDECAY, 0.4f}, {P_FSUS, 0.1f}, {P_SPREAD, 0.f}, {P_VIBRATO, 0.f}}},
		{"Nova Singing", {{P_MODEL, M_NOVA}, {P_ATTACK, 0.6f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.7f}, {P_VIBRATO, 0.3f}, {P_VIBDLY, 0.f}, {P_SPREAD, 0.5f}}},
		{"Nova Struck", {{P_MODEL, M_NOVA}, {own(2, 0), 0.8f}, {own(2, 1), 0.7f}, {own(2, 5), 0.2f}, {own(2, 6), 0.4f}, {P_ATTACK, 0.05f}, {P_DECAY, 0.7f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.6f}, {P_VIBRATO, 0.15f}, {P_VIBDLY, 0.f}}},
		{"Jenny Oboe", {{P_MODEL, M_ONDIO}, {own(3, 0), 0.05f}, {own(3, 3), 0.5f}, {own(3, 4), 0.1f}, {P_VIBRATO, 0.3f}, {P_ATTACK, 0.25f}, {P_SPREAD, 0.f}}},
		{"Space Clav", {{P_MODEL, M_ONDIO}, {own(3, 0), 0.9f}, {own(3, 2), 0.55f}, {own(3, 3), 0.75f}, {own(3, 4), 0.7f}, {own(3, 5), 0.3f}, {own(3, 6), 0.7f}, {P_LEVEL, 0.95f}, {P_VIBRATO, 0.45f}, {P_VIBDLY, 0.f}, {P_SPREAD, 0.f}}},
		{"Val Fantasy", {{P_MODEL, M_VAL}, {own(4, 0), 1.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.65f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.5f}}},
		{"Pocket Siren", {{P_MODEL, M_VAL}, {own(4, 0), 2.f}, {own(4, 4), 0.7f}, {own(4, 5), 0.5f}, {P_SUSTAIN, 1.f}, {P_VIBRATO, 0.f}}},
		{"Cheap Organ", {{P_MODEL, M_ADD}, {own(5, 0), 0.6f}, {own(5, 4), 0.6f}, {P_ATTACK, 0.05f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.2f}, {P_VIBRATO, 0.2f}}},
		{"Bit Chimes", {{P_MODEL, M_ADD}, {own(5, 0), 0.f}, {own(5, 1), 0.7f}, {own(5, 3), 0.f}, {own(5, 4), 0.7f}, {own(5, 5), 0.8f}, {own(5, 6), 0.6f}, {P_ATTACK, 0.f}, {P_DECAY, 0.62f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.6f}, {P_CHORUS, 1.f}}},
		// (moteurs 5)
		{"Vox Humana", {{P_MODEL, M_VOX}, {P_ATTACK, 0.45f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.6f}, {P_CUTOFF, 0.9f}, {P_VIBRATO, 0.f}, {P_SPREAD, 0.5f}}},
		{"Poly Clav", {{P_MODEL, M_VOX}, {own(6, 0), 1.f}, {own(6, 1), 0.9f}, {own(6, 2), 0.15f}, {own(6, 3), 0.2f}, {own(6, 4), 0.5f}, {own(6, 5), 0.9f}, {own(6, 6), 0.7f}, {P_ATTACK, 0.f}, {P_DECAY, 0.62f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.35f}, {P_VIBRATO, 0.f}}},
		{"Omni Strings", {{P_MODEL, M_ENS}, {P_ATTACK, 0.45f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.62f}, {P_CUTOFF, 1.f}, {P_VIBRATO, 0.f}, {P_VEL, 0.f}}},
		{"Logan Melody", {{P_MODEL, M_ENS}, {own(7, 0), 1.f}, {own(7, 1), 0.2f}, {own(7, 2), 0.9f}, {own(7, 3), 0.5f}, {own(7, 5), 0.8f}, {P_ATTACK, 0.35f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.55f}, {P_CUTOFF, 1.f}, {P_VIBRATO, 0.f}, {P_VEL, 0.f}}},
		{"RS Sheen", {{P_MODEL, M_ENS}, {own(7, 0), 2.f}, {own(7, 1), 0.35f}, {own(7, 3), 0.9f}, {own(7, 4), 0.75f}, {own(7, 5), 0.7f}, {P_ATTACK, 0.5f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.7f}, {P_CUTOFF, 1.f}, {P_VIBRATO, 0.f}, {P_VEL, 0.f}}},
		{"Stylus Lead", {{P_MODEL, M_STYLO}, {own(8, 2), 0.35f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.05f}, {P_CUTOFF, 1.f}, {P_VIBRATO, 0.f}, {P_VEL, 0.f}, {P_SPREAD, 0.f}}},
		{"Photo Wah", {{P_MODEL, M_STYLO}, {own(8, 0), 0.8f}, {own(8, 1), 0.8f}, {own(8, 2), 0.2f}, {own(8, 5), 0.85f}, {own(8, 6), 0.6f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.2f}, {P_CUTOFF, 0.95f}, {P_VIBRATO, 0.f}, {P_SPREAD, 0.f}}},
		{"Disc Organ", {{P_MODEL, M_OPTI}, {P_ATTACK, 0.02f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.15f}, {P_CUTOFF, 1.f}, {P_VIBRATO, 0.f}, {P_VEL, 0.f}, {P_SPREAD, 0.1f}}},
		{"Worn Choir", {{P_MODEL, M_OPTI}, {own(9, 0), 4.f}, {own(9, 1), 0.6f}, {own(9, 2), 0.55f}, {own(9, 3), 0.6f}, {own(9, 4), 0.5f}, {own(9, 5), 0.6f}, {P_ATTACK, 0.35f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.5f}, {P_CUTOFF, 1.f}, {P_VIBRATO, 0.f}, {P_VEL, 0.2f}, {P_CHORUS, 1.f}}},
		{"Ghost Strum", {{P_MODEL, M_OPTI}, {own(9, 0), 3.f}, {own(9, 1), 0.2f}, {own(9, 3), 0.5f}, {own(9, 5), 0.5f}, {own(9, 6), 0.6f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.3f}, {P_CUTOFF, 1.f}, {P_VIBRATO, 0.f}, {P_VEL, 0.2f}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	struct Voice {
		int key = -1;
		float vel = 1.f, press = 0.f, pan = 0.f, gl = 0.7f, gr = 0.7f, delay = 0.f, step = 0.f, g = 0.3f, gTo = 0.3f, k = 0.f, kTo = 0.f;
		float q[kOwn] = {};
		bool fresh = true;
		ownpoly::Adsr env, fenv;
		Poles filter;
		Formant fo;
		CrossPw xp;
		NovaVoice nv;
		Ondioline on;
		VlTone vt;
		SkAdd sk;
		VoxHum vh;
		StringTone st;
		Stylus sy;
		Optical op;
		int from = 60;
	} voice[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	ownpoly::Rng rng;
	NovaReeds reeds;
	NovaBox box[2];
	VoxBox vox[2];
	StringBox strings;
	float clock = 0.f, tail = 0.f;
	float discHz = -1.f, discAt = 0.f;  // (corr3) OPTI: the speed of its disc, where Turn left it
	int lastKey = 60;
	bool drawNew = false;  // (moteurs 5) the law of the draw: GEN gives the models added after ADD 8BIT too
	juno::Chorus chorus;
	ownpoly::VoiceMod vm;
	/// What NOVA, VOX HUM and ENSEMBLE have after the sum of their notes.
	static constexpr bool boxed(int p) {
		return (p >= P_NV_ && p < P_NV_ + NovaVoice::MELLOW) || (p >= own(M_VOX, VoxHum::LOW) && p <= own(M_VOX, VoxHum::SHIFT)) ||
		       (p >= own(M_ENS, StringTone::TONE) && p <= own(M_ENS, StringTone::SPEED));
	}
	/// VEL / ENV voice by voice: the filter, the level, what an instrument reads a voice (not
	/// the switches, nor what NOVA has after the sum of its notes).
	static bool voiceParam(int p) {
		return p == P_CUTOFF || p == P_LEVEL || (modelOf(p) >= 0 && !kParams[p].stepped && !boxed(p));
	}
	static bool noteParam(int p) { return p >= ownpoly::VP_PITCH || p == P_TUNE || p == P_RESO || p == P_VIBRATO; }
	bool vmOn = false;
	int slowCount = 0, turn = 0, model = 0, fmode = 0;
	float fade = 1.f, fadeC = 0.01f, boxLevel[6] = {}, boxTo[6] = {};
	float bendSemi = 0.f, stripCut = 0.f, lfo = 0.f;
	float aC = 0.f, dC = 0.f, rC = 0.f, sus = 0.f, faC = 0.f, fdC = 0.f, fsus = 0.f, outGain = 1.f, stepC = 0.05f;

	Engine() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
		setSampleRate(48000.f);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		slowCount = 0;
		chorus.setSampleRate(sr);
		chorus.rests = true;  // (lot 26) no hiss under a silence
		box[0].setSampleRate(sr), box[1].setSampleRate(sr);
		strings.setSampleRate(sr);
		fadeC = 1.f / (0.004f * sr);
		stepC = 1.f - std::exp(-1.f / (0.0006f * sr));
	}
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	static float lfoHz(float x) { return 0.1f * std::pow(120.f, clamp01(x)); }
	static float cutoffHz(float x) { return 30.f * std::pow(2.f, 9.4f * clamp01(x)); }
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	void start(Voice& vo) {
		switch (model) {
			case M_FORMANT: vo.fo.reset(); break;
			case M_CROSS: vo.xp.reset(); break;
			case M_NOVA: vo.nv.reset(); break;
			case M_ONDIO: vo.on.reset(); break;
			case M_VAL: vo.vt.reset(); break;
			case M_ADD: vo.sk.reset(); break;
			case M_VOX: vo.vh.reset(); break;
			case M_ENS: vo.st.reset(); break;
			case M_STYLO: vo.sy.reset(); break;
			default: vo.op.reset(); break;
		}
		vo.filter.reset();
		vo.fresh = true;
	}
	void slowVoice(int i) {
		Voice& vo = voice[i];
		const float dt = 16.f / sr;
		vo.delay = vo.delay + dt < 100.f ? vo.delay + dt : 100.f;
		const float wait = 2.f * v[P_VIBDLY] * v[P_VIBDLY];
		const float in = wait < 0.01f ? 1.f : clamp01((vo.delay - wait) / (0.5f * wait) + 0.02f);
		float vib = clamp01(v[P_VIBRATO] + (vm.noteMask ? vm.offset(i, P_VIBRATO) : 0.f));
		const float pr = clamp01(v[P_PRESS]) * vo.press;
		vib = 0.8f * vib * vib * in + 0.35f * pr;
		float semi = static_cast<float>(vo.key - 60) + bendSemi + v[P_TUNE] + vib * (model == M_NOVA ? reeds.of(vo.key) : ownpoly::sin01(lfo));
		if (vm.noteMask)
			semi += vm.semis(i, P_TUNE);
		In a;
		a.sr = sr;
		a.inc = clampf(261.6256f * ownpoly::fastExp2(semi / 12.f) / sr, 1e-5f, 0.45f);
		a.env = vo.fenv.v;
		a.vel = vo.vel;
		a.t = clock;
		a.disc = discAt;
		a.discHz = discHz;
		a.key = vo.key;
		a.from = vo.from;
		a.lfo = v[P_MOTION] * ownpoly::sin01(lfo + 0.11f * static_cast<float>(i));
		a.q = vo.q;
		for (int k = 0; k < kOwn; k++) {
			const int p = own(model, k);
			const bool st = kParams[p].stepped;
			float to = clampf(v[p], kParams[p].lo, kParams[p].hi);
			if (vmOn && !st)
				to = clamp01(to + vm.offset(i, p));
			vo.q[k] = vo.fresh || st ? to : vo.q[k] + 0.15f * (to - vo.q[k]);
		}
		switch (model) {
			case M_FORMANT: vo.fo.slow(a); break;
			case M_CROSS: vo.xp.slow(a); break;
			case M_NOVA: vo.nv.slow(a); break;
			case M_ONDIO: vo.on.slow(a); break;
			case M_VAL: vo.vt.slow(a); break;
			case M_ADD: vo.sk.slow(a); break;
			case M_VOX: vo.vh.slow(a); break;
			case M_ENS: vo.st.slow(a); break;
			case M_STYLO: vo.sy.slow(a); break;
			default: vo.op.slow(a); break;
		}
		float cut = v[P_CUTOFF] + stripCut;
		if (vmOn)
			cut += vm.offset(i, P_CUTOFF);
		if (model == M_VAL || model == M_ONDIO || model == M_NOVA || model == M_FORMANT || model == M_ADD)
			cut += 0.3f * clamp01(v[P_VEL]) * (vo.vel - 0.787f);  // (lot 26) the hand on the filter, by Vel; none at velocity 100
		const float oct = 9.4f * clamp01(cut) + 6.f * v[P_ENVAMT] * vo.fenv.v * (0.5f + 0.5f * vo.vel) + v[P_KEYTRK] * static_cast<float>(vo.key - 60) / 12.f + 2.f * pr;
		vo.gTo = core::mot::warp(clampf(30.f * core::mot::exp2(oct), 16.f, 21000.f), sr);
		vo.kTo = 3.9f * clamp01(v[P_RESO] + (vm.noteMask ? vm.offset(i, P_RESO) : 0.f));
		if (vo.fresh)
			vo.g = vo.gTo, vo.k = vo.kTo;
		vo.fresh = false;
		const float pan = vmOn ? vm.pan(i, clamp01(v[P_SPREAD]) * vo.pan) : clamp01(v[P_SPREAD]) * vo.pan;
		vo.gl = std::sqrt(0.5f * (1.f - pan));
		vo.gr = std::sqrt(0.5f * (1.f + pan));
	}
	void noteOn(int key, int velocity) {
		const int i = alloc.take(key, [this](int x) { return voice[x].env.stage == ownpoly::Adsr::OFF; });
		Voice& vo = voice[i];
		const bool rest = vo.env.stage == ownpoly::Adsr::OFF;
		vm.start(i, velocity, !rest);
		if (rest) {
			start(vo);
			vo.press = vo.step = 0.f;
			vo.fenv.reset();
		}
		vo.key = key;
		vo.from = lastKey;
		lastKey = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.delay = 0.f;
		turn = (turn + 1) & 3;
		static constexpr float kPan[4] = {-0.7f, 0.7f, -0.25f, 0.25f};
		vo.pan = kPan[turn];
		vo.env.on();
		vo.fenv.on();
		slowVoice(i);
	}
	void noteOff(int key) {
		const uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i))
				voice[i].env.off(), voice[i].fenv.off();
	}
	void allOff() {
		for (int i = 0; i < kVoices; i++)
			if (alloc.held[i]) {
				alloc.held[i] = false;
				voice[i].env.off(), voice[i].fenv.off();
			}
	}
	int gated() const { return alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	/// Shift + strip: the cutoff, and it stays.
	void strip(bool, float x) {
		if (x >= 0.f)
			stripCut = 0.6f * (clamp01(x) - 0.5f);
	}
	/// The level of each instrument, brought together (tests/moteurs/rarities.cpp).
	static float trim(int m) {
		static constexpr float k[M_COUNT] = {0.58f, 0.75f, 0.85f, 0.87f, 0.8f, 1.15f, 1.02f, 0.92f, 0.8f, 0.8f};
		return k[m];
	}
	void slow() {
		const float dt = 16.f / sr;
		aC = ownpoly::coef(seconds(v[P_ATTACK]) * 0.6f, sr);
		dC = ownpoly::coef(seconds(v[P_DECAY]), sr);
		rC = ownpoly::coef(seconds(v[P_RELEASE]) * 0.5f, sr);
		sus = clamp01(v[P_SUSTAIN]);
		faC = ownpoly::coef(seconds(v[P_FATTACK]) * 0.6f, sr);
		fdC = ownpoly::coef(seconds(v[P_FDECAY]), sr);
		fsus = clamp01(v[P_FSUS]);
		fmode = model == M_CROSS ? iv(own(M_CROSS, CrossPw::FMODE)) : 0;
		const float hz = lfoHz(v[P_LFORATE]);
		lfo += hz * dt;
		lfo -= std::floor(lfo);
		clock += dt;
		if (clock >= 64.f)
			clock -= 64.f;
		if (model == M_OPTI) {
			const float now = Optical::turnHz(clamp01(v[own(M_OPTI, Optical::TURN)]));
			if (discHz >= 0.f && now != discHz) {
				discAt += (discHz - now) * clock;
				discAt -= std::floor(discAt);
			}
			discHz = now;
		}
		reeds.tick(dt, hz);
		outGain = 4.f * trim(model) * clamp01(v[P_LEVEL]);
		chorus.setMode(iv(P_CHORUS));
		for (int k = 0; k < 6; k++) {
			const float x = clamp01(v[P_NV_ + k]);
			boxTo[k] = x * x;
		}
		if (model == M_VOX || model == M_ENS) {
			float q[kOwn];
			for (int k = 0; k < kOwn; k++)
				q[k] = clampf(v[own(model, k)], kParams[own(model, k)].lo, kParams[own(model, k)].hi);
			const float move = v[P_MOTION] * ownpoly::sin01(lfo);
			if (model == M_VOX)
				vox[0].set(q, move, sr), vox[1].set(q, move, sr);
			else
				strings.set(q, move, dt);
		}
		vm.tick(dt);
		vmOn = vm.count > 0;
		if (vmOn)
			vm.amps();
		for (int i = 0; i < kVoices; i++)
			if (voice[i].env.stage != ownpoly::Adsr::OFF && voice[i].key >= 0)
				slowVoice(i);
	}
	float sound(Voice& vo) {
		switch (model) {
			case M_FORMANT: return vo.fo.next();
			case M_CROSS: return vo.xp.next();
			case M_NOVA: return vo.nv.next();
			case M_ONDIO: return vo.on.next();
			case M_VAL: return vo.vt.next();
			case M_ADD: return vo.sk.next();
			case M_VOX: return vo.vh.next();
			case M_ENS: return vo.st.next();
			case M_STYLO: return vo.sy.next();
			default: return vo.op.next();
		}
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		// Another instrument: down in 4 ms, the voices given to it, up.
		const int want = iv(P_MODEL);
		if (want != model) {
			bool any = false;
			for (const Voice& vo : voice)
				any = any || vo.env.stage != ownpoly::Adsr::OFF;
			fade -= fadeC;
			if (!any || fade <= 0.f) {
				fade = any ? 0.f : 1.f;
				model = want;
				for (Voice& vo : voice)
					start(vo);
				box[0].reset(), box[1].reset();
				vox[0].reset(), vox[1].reset();
				strings.reset();
				slowCount = 0;
			}
		}
		else if (fade < 1.f)
			fade = fade + fadeC < 1.f ? fade + fadeC : 1.f;
		if (--slowCount <= 0) {
			slowCount = 16;
			slow();
		}
		float sl = 0.f, sR = 0.f;
		const float velAmt = clamp01(v[P_VEL]);
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.env.stage == ownpoly::Adsr::OFF)
				continue;
			float a = vo.env.next(aC, dC, sus, rC);
			vo.fenv.next(faC, fdC, fsus, rC);
			if (vo.env.stage == ownpoly::Adsr::OFF) {
				alloc.held[i] = false;
				vo.fenv.reset();
				continue;
			}
			const float pt = vo.key >= 0 && vo.key < 128 ? p.note[vo.key] : 0.f;
			vo.press += 0.002f * (pt - vo.press);
			vo.g += 0.06f * (vo.gTo - vo.g);
			vo.k += 0.06f * (vo.kTo - vo.k);
			if (model == M_VAL) {
				vo.step += stepC * (vo.vt.shape(a) - vo.step);
				a = vo.step;
			}
			const float x = vo.filter.step(sound(vo), vo.g, vo.k, fmode);
			float g = a * (1.f - velAmt + velAmt * vo.vel);
			if (vmOn && vm.on(P_LEVEL)) {
				const float lz = clamp01(v[P_LEVEL]);
				g *= lz > 1e-4f ? clamp01(lz + vm.offset(i, P_LEVEL)) / lz : 0.f;
			}
			if (vm.ampOn && vmOn)
				g *= vm.amp(i);
			sl += x * g * vo.gl;
			sR += x * g * vo.gr;
		}
		if (model == M_NOVA) {
			for (int k = 0; k < 6; k++)
				boxLevel[k] += 0.002f * (boxTo[k] - boxLevel[k]);
			sl = box[0].process(sl, boxLevel);
			sR = box[1].process(sR, boxLevel);
		}
		else if (model == M_VOX) {
			sl = vox[0].process(sl);
			sR = vox[1].process(sR);
		}
		else if (model == M_ENS) {
			tail = sl != 0.f || sR != 0.f ? 0.1f * sr : tail - 1.f;  // the lines emptied, nothing left to do
			if (tail > 0.f)
				strings.process(0.7071f * (sl + sR), sl, sR);
		}
		if (chorus.mode != 0 || chorus.running) {  // its delayed copies, added to each side
			const float mid = 0.7071f * (sl + sR);
			float cl = 0.f, cr = 0.f;
			chorus.process(mid, cl, cr);
			sl = 0.85f * sl + 0.6f * (cl - mid) + 0.15f * (1.f - chorus.wet) * sl;
			sR = 0.85f * sR + 0.6f * (cr - mid) + 0.15f * (1.f - chorus.wet) * sR;
		}
		l = sl * outGain * fade;
		r = sR * outGain * fade;
		l = std::isfinite(l) ? 10.f * ownpoly::fastTanh(l * 0.1f) : 0.f;
		r = std::isfinite(r) ? 10.f * ownpoly::fastTanh(r * 0.1f) : 0.f;
	}
	bool valueText(int id, char* out, size_t size) const {
		switch (id) {
			case P_TUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			case P_LFORATE: std::snprintf(out, size, "%.1fHz", static_cast<double>(lfoHz(v[id]))); return true;
			case P_CUTOFF: {
				const float hz = cutoffHz(v[id]);
				std::snprintf(out, size, hz < 1000.f ? "%.0fHz" : "%.1fk", static_cast<double>(hz < 1000.f ? hz : hz * 0.001f));
				return true;
			}
			case P_ATTACK: case P_DECAY: case P_RELEASE: case P_FATTACK: case P_FDECAY: {
				const float s = seconds(v[id]);
				std::snprintf(out, size, s < 1.f ? "%.0fms" : "%.1fs", static_cast<double>(s < 1.f ? s * 1000.f : s));
				return true;
			}
			default: return false;
		}
	}

	// --- GEN and MUTATE ------------------------------------------------------------------
	void gen(uint32_t seed, int role) {
		rng.s = seed * 2654435761u + 0x4A7E5EEDu;
		if (!rng.s)
			rng.s = 1;
		using namespace ownpoly;
		// the instruments a role can take, some twice
		static constexpr int8_t kFor[R_COUNT][6] = {
			{M_FORMANT, M_FORMANT, M_CROSS, M_CROSS, M_NOVA, M_NOVA},   // pad
			{M_CROSS, M_CROSS, M_NOVA, M_NOVA, M_FORMANT, M_CROSS},     // strings
			{M_ONDIO, M_ONDIO, M_CROSS, M_FORMANT, M_VAL, M_ONDIO},     // lead
			{M_CROSS, M_CROSS, M_CROSS, M_ONDIO, M_FORMANT, M_ONDIO},   // bass
			{M_NOVA, M_VAL, M_ADD, M_ADD, M_FORMANT, M_CROSS},          // keys
			{M_VAL, M_VAL, M_CROSS, M_FORMANT, M_NOVA, M_ADD},          // pluck
			{M_ADD, M_ADD, M_FORMANT, M_VAL, M_FORMANT, M_ADD},         // bell
			{M_CROSS, M_ONDIO, M_CROSS, M_ONDIO, M_FORMANT, M_CROSS},   // brass
			{M_FORMANT, M_FORMANT, M_CROSS, M_ONDIO, M_ADD, M_NOVA},    // texture
			{M_VAL, M_CROSS, M_FORMANT, M_ONDIO, M_ADD, M_CROSS},       // fx
		};
		// (moteurs 5) the same, the four added after among them
		static constexpr int8_t kNew[R_COUNT][8] = {
			{M_VOX, M_VOX, M_ENS, M_ENS, M_OPTI, M_FORMANT, M_CROSS, M_NOVA},   // pad
			{M_ENS, M_ENS, M_ENS, M_VOX, M_OPTI, M_CROSS, M_NOVA, M_CROSS},     // strings
			{M_STYLO, M_STYLO, M_VOX, M_ONDIO, M_ONDIO, M_CROSS, M_VAL, M_FORMANT},  // lead
			{M_STYLO, M_CROSS, M_CROSS, M_ONDIO, M_FORMANT, M_STYLO, M_CROSS, M_ONDIO},  // bass
			{M_OPTI, M_OPTI, M_VOX, M_NOVA, M_ADD, M_VAL, M_ADD, M_CROSS},      // keys
			{M_VOX, M_STYLO, M_OPTI, M_VAL, M_VAL, M_CROSS, M_FORMANT, M_ADD},  // pluck
			{M_ADD, M_ADD, M_FORMANT, M_VAL, M_VOX, M_ADD, M_FORMANT, M_ADD},   // bell
			{M_VOX, M_CROSS, M_CROSS, M_ONDIO, M_FORMANT, M_STYLO, M_CROSS, M_ONDIO},  // brass
			{M_OPTI, M_OPTI, M_ENS, M_VOX, M_FORMANT, M_CROSS, M_ADD, M_NOVA},  // texture
			{M_OPTI, M_STYLO, M_STYLO, M_VAL, M_CROSS, M_FORMANT, M_ONDIO, M_ADD},  // fx
		};
		role = role < 0 || role >= R_COUNT ? 0 : role;
		const float die = rng.uni();
		const int m = drawNew ? kNew[role][static_cast<int>(die * 7.999f)] : kFor[role][static_cast<int>(die * 5.999f)];
		const bool held = role == R_PAD || role == R_STRINGS || role == R_TEXTURE, struck = role == R_KEYS || role == R_PLUCK || role == R_BELL;
		v[P_MODEL] = static_cast<float>(m);
		auto o = [&](int k) -> float& { return v[own(m, k)]; };
		switch (m) {
			case M_FORMANT:
				o(Formant::VOWEL) = rng.uni();
				o(Formant::SIZE) = role == R_BELL ? rng.in(0.6f, 0.9f) : (role == R_BASS ? rng.in(0.3f, 0.5f) : rng.in(0.38f, 0.65f));
				o(Formant::WIDTH) = role == R_BELL ? rng.in(0.f, 0.2f) : rng.in(0.2f, 0.6f);
				o(Formant::SKIRT) = rng.in(0.f, 0.6f);
				o(Formant::BREATH) = held ? rng.in(0.1f, 0.45f) : rng.in(0.f, 0.2f);
				o(Formant::FM) = rng.uni() < 0.5f ? 0.f : rng.in(0.15f, 0.5f);
				o(Formant::SWEEP) = held ? rng.in(0.f, 0.3f) : rng.in(0.2f, 0.7f);
				break;
			case M_CROSS: {
				static constexpr int8_t kGap[8] = {3, 3, 3, 1, 5, 5, 3, 1};
				o(CrossPw::WAVE) = rng.uni() < 0.7f ? 1.f : 2.f;
				o(CrossPw::MIX) = rng.in(0.3f, 0.6f);
				o(CrossPw::INTERVAL) = kGap[static_cast<int>(rng.uni() * 7.999f)];
				o(CrossPw::WIDTH) = rng.in(0.f, 0.4f);
				o(CrossPw::XPWM) = rng.in(0.3f, 0.9f);
				o(CrossPw::RING) = role == R_FX || rng.uni() < 0.2f ? rng.in(0.2f, 0.5f) : 0.f;
				o(CrossPw::FMODE) = role == R_FX || (role == R_TEXTURE && rng.uni() < 0.5f) ? 2.f : 0.f;
				break;
			}
			case M_NOVA:
				for (int k = 0; k < 6; k++)
					o(k) = rng.in(0.2f, 0.8f);
				o(NovaVoice::MELLOW) = rng.in(0.f, 0.6f);
				break;
			case M_ONDIO:
				o(Ondioline::PULSE) = rng.uni();
				o(Ondioline::BLUNT) = rng.in(0.f, 0.5f);
				o(Ondioline::THIN) = role == R_BASS ? 0.f : rng.in(0.f, 0.45f);
				o(Ondioline::COIL) = role == R_BASS ? rng.in(0.f, 0.4f) : rng.in(0.2f, 0.8f);
				o(Ondioline::DAMP) = rng.in(0.15f, 0.7f);
				o(Ondioline::SUB) = role == R_BASS ? rng.in(0.2f, 0.4f) : 0.f;
				o(Ondioline::GRIT) = rng.in(0.f, 0.7f);
				break;
			case M_VAL:
				o(VlTone::WAVE) = std::floor(rng.uni() * 6.999f);
				o(VlTone::SOFT) = rng.in(0.f, 0.5f);
				o(VlTone::STEPS) = rng.in(0.3f, 0.7f);
				o(VlTone::SIREN) = role == R_FX ? rng.in(0.4f, 0.9f) : 0.f;  // on purpose off the note, for the effects only
				o(VlTone::SPEED) = rng.in(0.3f, 0.8f);
				o(VlTone::TREM) = rng.uni() < 0.2f ? rng.in(0.2f, 0.7f) : 0.f;
				break;
			case M_VOX:
				o(VoxHum::LAYERS) = rng.in(0.2f, 1.f);
				o(VoxHum::WIDTH) = rng.in(0.2f, 1.f);
				o(VoxHum::WAVER) = held ? rng.in(0.4f, 0.75f) : rng.in(0.1f, 0.5f);
				for (int k = VoxHum::LOW; k <= VoxHum::HIGH; k++)
					o(k) = rng.in(0.15f, 0.95f);
				o(VoxHum::SHIFT) = rng.in(0.2f, 0.8f);
				break;
			case M_ENS:
				o(StringTone::TYPE) = std::floor(rng.uni() * 2.999f);
				o(StringTone::CELLO) = rng.in(0.f, 0.8f);
				o(StringTone::VIOLA) = rng.in(0.5f, 1.f);
				o(StringTone::VIOLIN) = rng.in(0.2f, 0.9f);
				o(StringTone::TONE) = rng.in(0.3f, 0.8f);
				o(StringTone::DEPTH) = rng.in(0.4f, 0.75f);
				o(StringTone::SPEED) = rng.in(0.25f, 0.6f);
				break;
			case M_STYLO:
				o(Stylus::BUZZ) = rng.in(0.1f, 1.f);
				o(Stylus::TONE) = role == R_BASS ? rng.in(0.25f, 0.6f) : rng.in(0.4f, 0.9f);
				o(Stylus::SLIDE) = struck || rng.uni() < 0.4f ? 0.f : rng.in(0.1f, role == R_FX ? 0.9f : 0.35f);
				o(Stylus::SCRATCH) = rng.in(0.1f, 0.7f);
				o(Stylus::WOBBLE) = role == R_BASS || struck ? 0.f : rng.in(0.2f, 0.5f);
				o(Stylus::WAH) = rng.uni() < 0.4f ? rng.in(0.4f, 1.f) : 0.f;
				o(Stylus::SUB) = role == R_BASS ? rng.in(0.4f, 0.9f) : (rng.uni() < 0.3f ? rng.in(0.3f, 0.8f) : 0.f);
				break;
			case M_OPTI:
				o(Optical::DISC) = role == R_STRINGS ? 2.f : (role == R_PAD ? (rng.uni() < 0.5f ? 4.f : 2.f) : std::floor(rng.uni() * 4.999f));
				o(Optical::TURN) = rng.in(0.f, 1.f);
				o(Optical::WOW) = rng.in(0.15f, 0.55f);
				o(Optical::DUST) = rng.in(0.15f, 0.7f);
				o(Optical::LEAK) = rng.in(0.1f, 0.5f);
				o(Optical::WEAR) = rng.in(0.2f, 0.8f);
				o(Optical::SPLICE) = rng.in(0.f, 0.6f);
				break;
			default:
				o(SkAdd::D16) = role == R_BELL ? 0.f : rng.in(0.f, 0.5f);
				o(SkAdd::D8) = rng.in(0.7f, 1.f);
				o(SkAdd::D5) = rng.uni() < 0.25f ? rng.in(0.1f, 0.35f) : 0.f;
				o(SkAdd::D4) = rng.in(0.f, 0.8f);
				o(SkAdd::D2) = rng.in(0.f, 0.7f);
				o(SkAdd::HIGHS) = role == R_BELL ? rng.in(0.4f, 0.9f) : rng.in(0.f, 0.5f);
				o(SkAdd::LOFI) = rng.in(0.15f, 0.6f);
				break;
		}
		v[P_SPREAD] = role == R_BASS ? 0.f : rng.in(0.3f, 0.7f);
		v[P_CUTOFF] = role == R_BASS ? rng.in(0.4f, 0.6f) : rng.in(0.6f, 0.9f);
		v[P_RESO] = rng.in(0.f, 0.3f);
		v[P_ENVAMT] = rng.in(0.f, 0.4f);
		v[P_FATTACK] = held ? rng.in(0.3f, 0.7f) : 0.f;
		v[P_FDECAY] = rng.in(0.35f, 0.6f);
		v[P_FSUS] = held ? rng.in(0.4f, 0.9f) : rng.in(0.f, 0.5f);
		v[P_ATTACK] = held ? rng.in(0.4f, 0.7f) : (role == R_BRASS ? rng.in(0.15f, 0.3f) : rng.in(0.f, 0.08f));
		v[P_DECAY] = struck ? rng.in(0.5f, 0.7f) : rng.in(0.5f, 0.75f);
		v[P_SUSTAIN] = struck ? (role == R_KEYS ? rng.in(0.1f, 0.4f) : 0.f) : rng.in(0.7f, 1.f);
		v[P_RELEASE] = held ? rng.in(0.55f, 0.8f) : (role == R_BASS ? rng.in(0.15f, 0.3f) : rng.in(0.3f, 0.55f));
		v[P_VIBRATO] = struck || role == R_BASS ? 0.f : rng.in(0.f, held ? 0.1f : 0.35f);  // a slow LFO on the pitch is a detuning
		v[P_VIBDLY] = rng.in(0.2f, 0.6f);
		v[P_MOTION] = held ? rng.in(0.2f, 0.7f) : (rng.uni() < 0.3f ? rng.in(0.1f, 0.4f) : 0.f);
		v[P_LFORATE] = held ? rng.in(0.1f, 0.4f) : rng.in(0.55f, 0.75f);
		if (m == M_ENS || m == M_OPTI) {  // the filters are their own; a disc has no attack to lose
			v[P_CUTOFF] = m == M_ENS ? rng.in(0.85f, 1.f) : 1.f;
			v[P_ENVAMT] = 0.f;
		}
		v[P_CHORUS] = m == M_ENS ? 0.f : held ? static_cast<float>(1 + static_cast<int>(rng.uni() * 1.999f)) : (rng.uni() < 0.3f && role != R_BASS ? 1.f : 0.f);
	}
	void mutate(uint32_t seed, float amount) {
		bool skip[P_COUNT] = {};
		skip[P_LEVEL] = skip[own(M_VAL, VlTone::SIREN)] = true;
		skip[own(M_STYLO, Stylus::SLIDE)] = v[own(M_STYLO, Stylus::SLIDE)] <= 0.f;  // none stays none: a note that starts on its pitch
		canopee::mutateOwn(*this, seed, amount, skip);
	}
};

}  // namespace rare

namespace canopee {
/// The engine's Device pages: the one of the instrument that MODEL names, then FILTER, AMP,
/// MOD (as the JP-8000's pages follow its waves). The modulation knows them all (allPages).
struct RareHost : OwnHost<rare::Engine> {
	static constexpr int kLive = 4, kShared = rare::Engine::kPages - rare::M_COUNT;
	core::DevicePage live[rare::M_COUNT][kLive];
	core::DeviceMap maps[rare::M_COUNT];
	explicit RareHost(int id) : OwnHost<rare::Engine>(id) {
		for (int m = 0; m < rare::M_COUNT; m++) {
			live[m][0] = pageData[m];
			for (int k = 0; k < kShared; k++)
				live[m][1 + k] = pageData[rare::M_COUNT + k];
			maps[m].pages = live[m];
			maps[m].count = kLive;
		}
	}
	int modelNow() const { return e.iv(rare::P_MODEL); }
	int modelsBefore() const override { return rare::kModelsBefore; }
	void genLaw(int law) override { e.drawNew = law >= 12; }
	int modelParam() const override { return rare::P_MODEL; }
	int paramModel(int p) const override { return rare::modelOf(p); }
	int presetModel(int i) const override { return factoryStep(i, rare::P_MODEL); }
	const core::DeviceMap& pages() const override { return maps[modelNow()]; }
	int pageMaps() const override { return rare::M_COUNT; }  // (lot 7)
	const core::DeviceMap& pageMap(int i) const override { return maps[i < 0 || i >= rare::M_COUNT ? 0 : i]; }
	const core::DeviceMap& allPages() const override { return map; }
	int livePage(int pg) const override { return pg <= rare::M_COUNT ? 1 : pg - rare::M_COUNT + 1; }
};
inline std::unique_ptr<Host> makeRareHost(int id) { return std::make_unique<RareHost>(id); }
}  // namespace canopee
