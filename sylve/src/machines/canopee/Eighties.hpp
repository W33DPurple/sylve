#pragma once
// (2026-12-25, lot 2412 moteurs 4) CANOPEE's EIGHTIES: five polyphonic instruments that the
// house did not play, in one engine, chosen by MODEL:
//   LINEAR    a tone of the Roland D-50: a struck attack, a synthesized body, the ring between them   eighty/Linear.hpp
//   HOUSE     the organ and the piano of the Korg M1                       eighty/House.hpp
//   HYBRID    the Yamaha SY77 / SY99: a sampled sound that modulates an FM  eighty/Hybrid.hpp
//   MEMORY    the Memorymoog: three oscillators into a ladder that distorts, the third modulates  eighty/Memory.hpp
//   WAVE SEQ  the wave sequences of the Korg Wavestation, on the clock      eighty/WaveSeq.hpp
// (2026-12-25, moteurs 5) then, after them in every list that is saved:
//   TRIDENT   the brass of the Korg Trident: one filter for the whole chord  eighty/Trident.hpp
//   OMNI      the Suzuki Omnichord: the chord and its strum plate            eighty/Omni.hpp
// (2026-12-26, lot 2612) and
//   GRUNGE    the DSI Evolver: digital waves, and a tuned feedback into the filter  eighty/Grunge.hpp
//   PARTIALS  the DK Synergy: each partial falls to its place on its own     eighty/Partials.hpp
// Each has its own seven settings on the first Device page, which follows MODEL (EightiesHost:
// pages()); then what they share: FILTER (four poles, a voice; MEMORY its own ladder),
// AMP, MOD, laid out as RARITIES'. The settings of the others keep their place while one plays.
// Sources: ref/moteurs/{d50,m1,sy99,memorymoog,wavestation}/SOURCES.md. The shared part, the
// ranges and the sounds below: est., ours. Eight notes, whatever the instrument had.
// Pure C++17, no Rack header, nothing allocated after construction, no preset copied.
#include "../juno106/Chorus.hpp"
#include "OwnPoly.hpp"
#include "eighty/Grunge.hpp"
#include "eighty/House.hpp"
#include "eighty/Hybrid.hpp"
#include "eighty/Linear.hpp"
#include "eighty/Memory.hpp"
#include "eighty/Omni.hpp"
#include "eighty/Partials.hpp"
#include "eighty/Trident.hpp"
#include "eighty/WaveSeq.hpp"

namespace eighty {

using ownpoly::clampf;

enum Model { M_LINEAR, M_HOUSE, M_HYBRID, M_MEMORY, M_WAVESEQ, M_TRIDENT, M_OMNI, M_GRUNGE, M_PARTIALS, M_COUNT };
constexpr int kModelsBefore = M_TRIDENT;  // the list the locks of before were written over; their settings keep their places
enum Param {
	P_MODEL,
	P_OWN,  // the seven settings of each model, model by model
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

/// Four poles in a loop, 24 dB.
struct Poles {
	float s[4] = {};
	void reset() { s[0] = s[1] = s[2] = s[3] = 0.f; }
	float step(float x, float g, float k) {
		const float a = 1.f / (1.f + g), G = g * a;
		const float S = a * (s[3] + G * (s[2] + G * (s[1] + G * s[0])));
		float u = (x * (1.f + 0.35f * k) - k * S) / (1.f + k * G * G * G * G);
		u = 2.5f * sat(u * 0.4f);
		for (int i = 0; i < 4; i++) {
			const float v = (u - s[i]) * G, y = v + s[i];
			s[i] = y + v;
			u = y;
		}
		return u;
	}
};

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr const char* kModelSteps = "LINEAR|HOUSE|HYBRID|MEMORY|WAVE SEQ|TRIDENT|OMNI|GRUNGE|PARTIALS";
#define E80_PCT(name, def) {name, 0.f, 1.f, def, false, core::DEV_PERCENT, nullptr}
#define E80_DIAL(name, def) {name, 0.f, 1.f, def, false, core::DEV_DIAL, nullptr}
#define E80_STEP(name, top, def, names) {name, 0.f, top, def, true, core::DEV_SWITCH, names}
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		E80_STEP("Model", M_COUNT - 1.f, 0.f, kModelSteps),
		// LINEAR
		E80_STEP("Attack", 8.f, 1.f, kAttackSteps), E80_PCT("Blend", 0.45f), E80_DIAL("Wave", 0.6f), E80_PCT("Width", 0.2f),
		E80_PCT("Ring", 0.f), E80_STEP("Interval", 7.f, 4.f, "-12|0|+7|+12|+19|+24|+28|+31"), E80_PCT("Air", 0.35f),
		// HOUSE
		E80_PCT("Org>Pno", 0.f), E80_PCT("Click", 0.6f), E80_PCT("Low", 0.5f), E80_PCT("Fifth", 0.15f),
		E80_PCT("Hard", 0.5f), E80_PCT("Detune", 0.3f), E80_PCT("Lo-Fi", 0.1f),
		// HYBRID
		E80_STEP("Sample", 5.f, 0.f, kLoopSteps), E80_PCT("Depth", 0.35f), E80_STEP("Ratio", 9.f, 1.f, Hybrid::kRatios), E80_PCT("Index", 0.5f),
		E80_PCT("Feedbk", 0.2f), E80_STEP("Wave", 5.f, 0.f, Hybrid::kWaves), E80_PCT("Env>FM", 0.6f),
		// MEMORY
		E80_STEP("Wave", 3.f, 0.f, "SAW|PULSE|SAW+PUL|TRI"), E80_PCT("Detune", 0.4f), E80_STEP("Osc 3", 6.f, 2.f, "LOW|-24|-12|0|+7|+12|+19"),
		E80_PCT("Drive", 0.4f), E80_PCT("V>Pitch", 0.f), E80_PCT("V>Width", 0.f), E80_PCT("V>Filt", 0.f),
		// WAVE SEQ
		{"Seq", 0.f, 63.f, 5.f, true, core::DEV_NUMBER, nullptr}, E80_STEP("Rate", 7.f, 2.f, WaveSeq::kRates), {"Steps", 1.f, 16.f, 8.f, true, core::DEV_NUMBER, nullptr},
		E80_PCT("X-Fade", 0.25f), E80_PCT("Jumps", 0.3f), E80_PCT("Gaps", 0.3f), E80_PCT("Hits", 0.2f),
		// FILTER
		E80_DIAL("Cutoff", 0.85f), E80_PCT("Reso", 0.05f), E80_PCT("Env Amt", 0.f), E80_DIAL("F Attack", 0.f),
		E80_DIAL("F Decay", 0.55f), E80_DIAL("F Sus", 0.3f), E80_PCT("Key Trk", 0.3f), E80_PCT("Press", 0.4f),
		// AMP
		E80_DIAL("Attack", 0.05f), E80_DIAL("Decay", 0.6f), E80_DIAL("Sustain", 0.85f), E80_DIAL("Release", 0.45f),
		E80_PCT("Vel", 0.5f), E80_PCT("Spread", 0.4f), {"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr}, E80_PCT("Level", 0.7f),
		// MOD
		E80_DIAL("LFO Rate", 0.6f), E80_PCT("Vibrato", 0.f), E80_DIAL("Vib Dly", 0.4f), E80_PCT("Motion", 0.f),
		E80_STEP("Chorus", 3.f, 0.f, "OFF|1|2|3"),
		// TRIDENT
		E80_PCT("16'", 0.55f), E80_PCT("8'", 0.9f), E80_STEP("Trigger", 1.f, 1.f, "SINGLE|MULTI"), E80_PCT("Growl", 0.35f),
		E80_PCT("Detune", 0.4f), E80_PCT("Flange", 0.f), E80_DIAL("Fl Rate", 0.3f),
		// OMNI
		E80_STEP("Chord", 3.f, 0.f, Omni::kChords), E80_PCT("Organ", 0.45f), E80_PCT("Harp", 0.85f), E80_DIAL("Finger", 0.45f),
		E80_STEP("Sweep", 3.f, 0.f, Omni::kSweeps), E80_DIAL("Sustain", 0.55f), E80_PCT("Glass", 0.35f),
		// (lot 2612) GRUNGE
		E80_DIAL("Wave", 0.35f), E80_PCT("Digital", 0.4f), E80_PCT("FM", 0.15f), E80_PCT("Ring", 0.f),
		E80_PCT("Feedbk", 0.45f), E80_STEP("Fb Tune", 7.f, 3.f, Grunge::kTunes), E80_PCT("Fold", 0.15f),
		// PARTIALS
		E80_DIAL("Spectrum", 0.3f), E80_PCT("Scatter", 0.4f), E80_DIAL("Fall", 0.4f), E80_PCT("Stagger", 0.4f),
		E80_PCT("Phase", 0.2f), E80_PCT("Wander", 0.15f), E80_PCT("Triangle", 0.f),
	};
#undef E80_PCT
#undef E80_DIAL
#undef E80_STEP
	static constexpr int kPages = M_COUNT + 3;  // EightiesHost shows four: the model's, then these three
	static constexpr const char* kPageNames[kPages] = {"LINEAR", "HOUSE", "HYBRID", "MEMORY", "WAVE SEQ", "TRIDENT", "OMNI", "GRUNGE", "PARTIALS", "FILTER", "AMP", "MOD"};
#define E80_PAGE(m) {P_MODEL, own(m, 0), own(m, 1), own(m, 2), own(m, 3), own(m, 4), own(m, 5), own(m, 6)}
	static constexpr int kPageParams[kPages][8] = {
		E80_PAGE(0), E80_PAGE(1), E80_PAGE(2), E80_PAGE(3), E80_PAGE(4), E80_PAGE(5), E80_PAGE(6), E80_PAGE(7), E80_PAGE(8),
		{P_CUTOFF, P_RESO, P_ENVAMT, P_FATTACK, P_FDECAY, P_FSUS, P_KEYTRK, P_PRESS},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_VEL, P_SPREAD, P_TUNE, P_LEVEL},
		{P_LFORATE, P_VIBRATO, P_VIBDLY, P_MOTION, P_CHORUS, -1, -1, -1},
	};
#undef E80_PAGE
	static constexpr int kFirst[8] = {P_MODEL, P_CUTOFF, P_RESO, P_ENVAMT, P_ATTACK, P_RELEASE, P_MOTION, P_CHORUS};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "MODEL the instrument, its page is next  MOTION moves it";
	static constexpr const char* kPressWhat = "each key: filter, vibrato (PRESS)";
	static constexpr bool kPerVoice = true;
	static constexpr int kFactoryCount = 26;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Breath Glass", {{P_MODEL, M_LINEAR}, {own(0, 0), 1.f}, {own(0, 1), 0.5f}, {own(0, 6), 0.6f}, {own(0, 4), 0.25f}, {P_ATTACK, 0.2f}, {P_SUSTAIN, 0.9f}, {P_RELEASE, 0.7f}, {P_CHORUS, 1.f}, {P_CUTOFF, 0.75f}, {P_SPREAD, 0.7f}, {P_MOTION, 0.4f}, {P_LFORATE, 0.3f}}},
		{"Ring Dance", {{P_MODEL, M_LINEAR}, {own(0, 0), 7.f}, {own(0, 1), 0.4f}, {own(0, 4), 0.75f}, {own(0, 5), 5.f}, {own(0, 6), 0.5f}, {P_ATTACK, 0.f}, {P_DECAY, 0.68f}, {P_SUSTAIN, 0.35f}, {P_RELEASE, 0.6f}, {P_CHORUS, 1.f}}},
		{"Steel Bow", {{P_MODEL, M_LINEAR}, {own(0, 0), 4.f}, {own(0, 1), 0.55f}, {own(0, 2), 1.f}, {own(0, 6), 0.2f}, {P_ATTACK, 0.35f}, {P_SUSTAIN, 0.95f}, {P_RELEASE, 0.6f}, {P_CUTOFF, 0.68f}, {P_VIBRATO, 0.2f}, {P_CHORUS, 2.f}}},
		{"House Organ", {{P_MODEL, M_HOUSE}, {own(1, 1), 0.8f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.15f}, {P_SPREAD, 0.1f}}},
		{"House Keys", {{P_MODEL, M_HOUSE}, {own(1, 0), 1.f}, {own(1, 1), 0.7f}, {own(1, 2), 0.2f}, {own(1, 3), 0.f}, {own(1, 4), 0.75f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.35f}, {P_LEVEL, 0.8f}}},
		{"Garage Bass", {{P_MODEL, M_HOUSE}, {own(1, 1), 1.f}, {own(1, 2), 1.f}, {own(1, 5), 0.f}, {P_CUTOFF, 0.62f}, {P_ENVAMT, 0.2f}, {P_FSUS, 0.f}, {P_FDECAY, 0.4f}, {P_ATTACK, 0.f}, {P_DECAY, 0.55f}, {P_SUSTAIN, 0.5f}, {P_RELEASE, 0.15f}, {P_SPREAD, 0.f}}},
		{"Gravel Choir", {{P_MODEL, M_HYBRID}, {own(2, 0), 3.f}, {own(2, 1), 0.55f}, {own(2, 3), 0.35f}, {P_ATTACK, 0.5f}, {P_SUSTAIN, 0.95f}, {P_RELEASE, 0.7f}, {P_FATTACK, 0.5f}, {P_FSUS, 0.7f}, {P_CHORUS, 2.f}, {P_SPREAD, 0.7f}, {P_MOTION, 0.5f}, {P_LFORATE, 0.2f}}},
		{"Metal Growl", {{P_MODEL, M_HYBRID}, {own(2, 0), 1.f}, {own(2, 1), 0.7f}, {own(2, 2), 0.f}, {own(2, 3), 0.75f}, {own(2, 4), 0.5f}, {own(2, 5), 5.f}, {P_CUTOFF, 0.6f}, {P_ENVAMT, 0.4f}, {P_FDECAY, 0.45f}, {P_FSUS, 0.15f}, {P_ATTACK, 0.f}, {P_SPREAD, 0.f}}},
		{"Rain Keys", {{P_MODEL, M_HYBRID}, {own(2, 0), 4.f}, {own(2, 1), 0.5f}, {own(2, 2), 6.f}, {own(2, 3), 0.45f}, {P_FSUS, 0.f}, {P_FDECAY, 0.5f}, {P_ATTACK, 0.f}, {P_DECAY, 0.68f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.6f}, {P_CHORUS, 1.f}}},
		{"Fat Memory", {{P_MODEL, M_MEMORY}, {own(3, 3), 0.7f}, {P_CUTOFF, 0.5f}, {P_RESO, 0.25f}, {P_ENVAMT, 0.5f}, {P_FATTACK, 0.2f}, {P_FDECAY, 0.6f}, {P_FSUS, 0.4f}, {P_ATTACK, 0.15f}, {P_SUSTAIN, 0.9f}}},
		{"Voice Swarm", {{P_MODEL, M_MEMORY}, {own(3, 2), 0.f}, {own(3, 5), 0.7f}, {own(3, 6), 0.35f}, {own(3, 0), 1.f}, {P_CUTOFF, 0.55f}, {P_RESO, 0.35f}, {P_ATTACK, 0.5f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.75f}, {P_SPREAD, 0.8f}}},
		{"Audio Rate", {{P_MODEL, M_MEMORY}, {own(3, 2), 4.f}, {own(3, 4), 0.6f}, {own(3, 6), 0.6f}, {P_CUTOFF, 0.55f}, {P_RESO, 0.3f}, {P_ENVAMT, 0.35f}, {P_FDECAY, 0.45f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.6f}, {P_SPREAD, 0.2f}}},
		{"Station Beat", {{P_MODEL, M_WAVESEQ}, {own(4, 5), 0.6f}, {own(4, 6), 0.6f}, {own(4, 3), 0.05f}, {P_CUTOFF, 0.8f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.5f}, {P_CHORUS, 1.f}}},
		{"Slow Morph", {{P_MODEL, M_WAVESEQ}, {own(4, 0), 21.f}, {own(4, 1), 6.f}, {own(4, 3), 1.f}, {own(4, 4), 0.f}, {own(4, 5), 0.f}, {own(4, 6), 0.f}, {P_ATTACK, 0.55f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.75f}, {P_CUTOFF, 0.7f}, {P_CHORUS, 2.f}, {P_SPREAD, 0.7f}}},
		{"Step Acid", {{P_MODEL, M_WAVESEQ}, {own(4, 0), 12.f}, {own(4, 2), 6.f}, {own(4, 4), 0.5f}, {own(4, 5), 0.4f}, {P_CUTOFF, 0.5f}, {P_RESO, 0.65f}, {P_ENVAMT, 0.4f}, {P_FDECAY, 0.65f}, {P_FSUS, 0.2f}, {P_SPREAD, 0.1f}}},
		// (moteurs 5)
		{"Trident Brass", {{P_MODEL, M_TRIDENT}, {P_CUTOFF, 0.42f}, {P_RESO, 0.15f}, {P_ENVAMT, 0.6f}, {P_FATTACK, 0.38f}, {P_FDECAY, 0.55f}, {P_FSUS, 0.5f}, {P_ATTACK, 0.15f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.35f}, {P_SPREAD, 0.4f}}},
		{"One Swell", {{P_MODEL, M_TRIDENT}, {own(5, 0), 0.8f}, {own(5, 2), 0.f}, {own(5, 3), 0.5f}, {own(5, 5), 0.6f}, {own(5, 6), 0.15f}, {P_CUTOFF, 0.35f}, {P_RESO, 0.3f}, {P_ENVAMT, 0.6f}, {P_FATTACK, 0.7f}, {P_FDECAY, 0.75f}, {P_FSUS, 0.5f}, {P_ATTACK, 0.4f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.65f}, {P_SPREAD, 0.6f}}},
		{"Omni Harp", {{P_MODEL, M_OMNI}, {P_ATTACK, 0.f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.6f}, {P_CUTOFF, 0.95f}, {P_SPREAD, 0.5f}}},
		{"Chord Button", {{P_MODEL, M_OMNI}, {own(6, 0), 1.f}, {own(6, 1), 0.7f}, {own(6, 3), 0.35f}, {own(6, 5), 0.5f}, {P_ATTACK, 0.02f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.5f}, {P_CUTOFF, 0.9f}, {P_CHORUS, 1.f}}},
		{"Endless Strum", {{P_MODEL, M_OMNI}, {own(6, 1), 0.2f}, {own(6, 2), 1.f}, {own(6, 3), 0.75f}, {own(6, 4), 3.f}, {own(6, 5), 0.75f}, {own(6, 6), 0.6f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.75f}, {P_CUTOFF, 0.9f}, {P_CHORUS, 2.f}, {P_SPREAD, 0.7f}}},
		// (lot 2612)
		{"Tuned Bass", {{P_MODEL, M_GRUNGE}, {own(7, 0), 0.18f}, {own(7, 1), 0.35f}, {own(7, 2), 0.f}, {own(7, 4), 0.5f}, {own(7, 5), 1.f}, {own(7, 6), 0.f}, {P_CUTOFF, 0.45f}, {P_RESO, 0.3f}, {P_ENVAMT, 0.45f}, {P_FDECAY, 0.45f}, {P_FSUS, 0.1f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.7f}, {P_RELEASE, 0.2f}, {P_SPREAD, 0.f}}},
		{"Loop Howl", {{P_MODEL, M_GRUNGE}, {own(7, 0), 0.6f}, {own(7, 1), 0.3f}, {own(7, 4), 0.8f}, {own(7, 5), 5.f}, {own(7, 6), 0.35f}, {P_CUTOFF, 0.62f}, {P_RESO, 0.2f}, {P_ENVAMT, 0.3f}, {P_FATTACK, 0.45f}, {P_FSUS, 0.6f}, {P_ATTACK, 0.1f}, {P_SUSTAIN, 0.9f}, {P_MOTION, 0.4f}, {P_PRESS, 0.7f}}},
		{"Broken Wire", {{P_MODEL, M_GRUNGE}, {own(7, 0), 0.85f}, {own(7, 1), 0.75f}, {own(7, 2), 0.5f}, {own(7, 3), 0.55f}, {own(7, 4), 0.6f}, {own(7, 5), 0.f}, {own(7, 6), 0.8f}, {P_CUTOFF, 0.7f}, {P_ENVAMT, 0.2f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.8f}, {P_MOTION, 0.5f}, {P_LFORATE, 0.3f}}},
		{"Falling In", {{P_MODEL, M_PARTIALS}, {own(8, 0), 0.5f}, {own(8, 1), 0.75f}, {own(8, 2), 0.75f}, {own(8, 3), 0.7f}, {own(8, 4), 0.f}, {own(8, 5), 0.3f}, {P_ATTACK, 0.25f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.7f}, {P_CUTOFF, 0.9f}, {P_SPREAD, 0.6f}, {P_CHORUS, 1.f}}},
		{"Scatter Bell", {{P_MODEL, M_PARTIALS}, {own(8, 0), 1.f}, {own(8, 1), 0.4f}, {own(8, 2), 0.2f}, {own(8, 3), 0.55f}, {own(8, 4), 0.3f}, {own(8, 5), 0.05f}, {P_ATTACK, 0.f}, {P_DECAY, 0.72f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.65f}, {P_CUTOFF, 1.f}, {P_SPREAD, 0.5f}}},
		{"Loose Organ", {{P_MODEL, M_PARTIALS}, {own(8, 0), 0.f}, {own(8, 1), 0.2f}, {own(8, 2), 0.1f}, {own(8, 3), 0.15f}, {own(8, 4), 0.35f}, {own(8, 5), 0.55f}, {own(8, 6), 0.4f}, {P_ATTACK, 0.02f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.2f}, {P_CUTOFF, 0.88f}, {P_FSUS, 1.f}, {P_CHORUS, 1.f}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f, bpm = 120.f;
	struct Voice {
		int key = -1;
		float vel = 1.f, press = 0.f, pan = 0.f, gl = 0.7f, gr = 0.7f, delay = 0.f, g = 0.3f, gTo = 0.3f, k = 0.f, kTo = 0.f;
		float q[kOwn] = {};
		bool fresh = true;
		ownpoly::Adsr env, fenv;
		Poles filter;
		Linear li;
		House ho;
		Hybrid hy;
		Memory me;
		WaveSeq ws;
		Trident tr;
		Omni om;
		Grunge gu;
		Partials pa;
	} voice[kVoices];
	TridentBox brass;      // (moteurs 5) TRIDENT's one filter, its one envelope
	bool brassClean = true;  // (corr3) nothing went through it since its last reset
	ownpoly::Adsr brassEnv;
	int newest = 0;
	float tail = 0.f, brassPress = 0.f;
	bool drawNew = false, drawNew2 = false;  // the laws of the draw: GEN gives TRIDENT and OMNI too, then GRUNGE and PARTIALS
	ownpoly::Alloc<kVoices> alloc;
	ownpoly::Rng rng;
	juno::Chorus chorus;
	ownpoly::VoiceMod vm;
	/// VEL / ENV voice by voice: the filter, the level, what an instrument reads a voice (not the switches).
	static bool voiceParam(int p) { return p == P_CUTOFF || p == P_LEVEL || (modelOf(p) >= 0 && !kParams[p].stepped && !(p >= own(M_TRIDENT, Trident::GROWL) && p <= own(M_TRIDENT, Trident::FL_RATE) && p != own(M_TRIDENT, Trident::SPREAD))); }
	static bool noteParam(int p) { return p >= ownpoly::VP_PITCH || p == P_TUNE || p == P_RESO || p == P_VIBRATO; }
	bool vmOn = false;
	int slowCount = 0, turn = 0, model = 0;
	float fade = 1.f, fadeC = 0.01f;
	float bendSemi = 0.f, stripCut = 0.f, lfo = 0.f;
	float aC = 0.f, dC = 0.f, rC = 0.f, sus = 0.f, faC = 0.f, fdC = 0.f, fsus = 0.f, outGain = 1.f;

	Engine() {
		Rom::get();
		HouseWaves::get();
		GrungeWaves::get();
		vecsyn::bank();
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
		setSampleRate(48000.f);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		slowCount = 0;
		chorus.setSampleRate(sr);
		chorus.rests = true;  // (lot 26) no hiss under a silence
		brass.setSampleRate(sr);
		fadeC = 1.f / (0.004f * sr);
	}
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	static float lfoHz(float x) { return 0.1f * std::pow(120.f, clamp01(x)); }
	static float cutoffHz(float x) { return 30.f * std::pow(2.f, 9.4f * clamp01(x)); }
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	void start(Voice& vo) {
		switch (model) {
			case M_LINEAR: vo.li.reset(); break;
			case M_HOUSE: vo.ho.reset(); break;
			case M_HYBRID: vo.hy.reset(); break;
			case M_MEMORY: vo.me.reset(), vo.me.free(rng.uni(), rng.uni(), rng.uni()); break;
			case M_WAVESEQ: vo.ws.reset(); break;
			case M_TRIDENT: vo.tr.reset(), vo.tr.free(rng.uni(), rng.uni(), rng.uni()); break;
			case M_OMNI: vo.om.reset(); break;
			case M_GRUNGE: vo.gu.reset(), vo.gu.free(rng.uni(), rng.uni(), rng.uni()); break;
			default: vo.pa.reset(); break;
		}
		vo.filter.reset();
		vo.fresh = true;
	}
	/// Struck again before it is silent: what an attack starts, the phases and the filter going on.
	void strike(Voice& vo) {
		switch (model) {
			case M_LINEAR: vo.li.struck = false; break;
			case M_HOUSE: vo.ho.strike(); break;
			case M_WAVESEQ: vo.ws.strike(); break;
			case M_OMNI: vo.om.strike(); break;
			case M_PARTIALS: vo.pa.time = 0.f; break;
			default: break;
		}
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
		float semi = static_cast<float>(vo.key - 60) + bendSemi + v[P_TUNE] + vib * ownpoly::sin01(lfo);
		if (vm.noteMask)
			semi += vm.semis(i, P_TUNE);
		In a;
		a.sr = sr;
		a.hz = 261.6256f * ownpoly::fastExp2(semi / 12.f);
		a.inc = clampf(a.hz / sr, 1e-5f, 0.45f);
		a.bpm = bpm;
		a.env = vo.fenv.v;
		a.vel = vo.vel;
		a.key = vo.key;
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
			case M_LINEAR: vo.li.slow(a); break;
			case M_HOUSE: vo.ho.slow(a); break;
			case M_HYBRID: vo.hy.slow(a); break;
			case M_MEMORY: vo.me.slow(a); break;
			case M_WAVESEQ: vo.ws.slow(a); break;
			case M_TRIDENT: vo.tr.slow(a); break;
			case M_OMNI: vo.om.slow(a); break;
			case M_GRUNGE: break;  // after the filter's corner, which its loop is tuned against
			default: vo.pa.slow(a); break;
		}
		float cut = v[P_CUTOFF] + stripCut;
		if (vmOn)
			cut += vm.offset(i, P_CUTOFF);
		if (model == M_HOUSE || model == M_LINEAR)  // (lot 26) the hand on the filter, by Vel; none at velocity 100
			cut += 0.3f * clamp01(v[P_VEL]) * (vo.vel - 0.787f);
		const float oct = 9.4f * clamp01(cut) + 6.f * v[P_ENVAMT] * vo.fenv.v * (0.5f + 0.5f * vo.vel) + v[P_KEYTRK] * static_cast<float>(vo.key - 60) / 12.f + 2.f * pr;
		vo.gTo = racine::basse::warp(clampf(30.f * exp2(oct), 16.f, 21000.f), sr);
		vo.kTo = 3.9f * clamp01(v[P_RESO] + (vm.noteMask ? vm.offset(i, P_RESO) : 0.f));
		if (vo.fresh)
			vo.g = vo.gTo, vo.k = vo.kTo;
		if (model == M_GRUNGE)
			vo.gu.slow(a, vo.gTo, vo.kTo);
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
			vo.press = 0.f;
			vo.fenv.reset();
		}
		else
			strike(vo);
		vo.key = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.delay = 0.f;
		turn = (turn + 1) & 3;
		static constexpr float kPan[4] = {-0.7f, 0.7f, -0.25f, 0.25f};
		vo.pan = kPan[turn];
		vo.env.on();
		vo.fenv.on();
		if (model == M_TRIDENT && (gated() <= 1 || iv(own(M_TRIDENT, Trident::TRIG)) == 1)) {
			if (brassEnv.stage == ownpoly::Adsr::OFF)
				brassEnv.reset();
			brassEnv.on();
		}
		newest = i;
		slowVoice(i);
	}
	void noteOff(int key) {
		const uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i))
				voice[i].env.off(), voice[i].fenv.off();
		if (gated() == 0)
			brassEnv.off();
	}
	void allOff() {
		brassEnv.off();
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
	/// The level of each instrument, brought together (tests/moteurs/eighties.cpp).
	static float trim(int m) {
		static constexpr float k[M_COUNT] = {0.95f, 0.85f, 0.9f, 0.75f, 0.8f, 1.25f, 0.8f, 0.68f, 0.51f};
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
		const float hz = lfoHz(v[P_LFORATE]);
		lfo += hz * dt;
		lfo -= std::floor(lfo);
		outGain = 4.f * trim(model) * clamp01(v[P_LEVEL]);
		chorus.setMode(iv(P_CHORUS));
		vm.tick(dt);
		vmOn = vm.count > 0;
		if (vmOn)
			vm.amps();
		for (int i = 0; i < kVoices; i++)
			if (voice[i].env.stage != ownpoly::Adsr::OFF && voice[i].key >= 0)
				slowVoice(i);
		if (model == M_TRIDENT)
			slowBrass(dt);
	}
	/// TRIDENT's one filter: the last note's key, the strongest press, the one envelope.
	void slowBrass(float dt) {
		float pr = 0.f;
		for (const Voice& vo : voice)
			if (vo.env.stage != ownpoly::Adsr::OFF)
				pr = pr > vo.press ? pr : vo.press;
		pr *= clamp01(v[P_PRESS]);
		const Voice& n = voice[newest];
		float q[kOwn];
		for (int k = 0; k < kOwn; k++)
			q[k] = clampf(v[own(M_TRIDENT, k)], kParams[own(M_TRIDENT, k)].lo, kParams[own(M_TRIDENT, k)].hi);
		float cut = v[P_CUTOFF] + stripCut + (vmOn ? vm.offset(newest, P_CUTOFF) : 0.f);
		cut = 9.4f * clamp01(cut) + 6.f * v[P_ENVAMT] * brassEnv.v * (0.5f + 0.5f * n.vel) + v[P_KEYTRK] * static_cast<float>(n.key - 60) / 12.f + 2.f * pr;
		brass.set(q, clampf(30.f * exp2(cut), 16.f, 21000.f), clamp01(v[P_RESO] + (vm.noteMask ? vm.offset(newest, P_RESO) : 0.f)), dt);
	}
	float sound(Voice& vo) {
		switch (model) {
			case M_LINEAR: return vo.filter.step(vo.li.next(), vo.g, vo.k);
			case M_HOUSE: return vo.filter.step(vo.ho.next(), vo.g, vo.k);
			case M_HYBRID: return vo.filter.step(vo.hy.next(), vo.g, vo.k);
			case M_MEMORY: {
				const float x = vo.me.next();
				return vo.me.ladder(x, vo.me.vc > 0.001f ? clampf(vo.g * exp2(vo.me.bend), 1e-4f, 6.f) : vo.g, vo.k);
			}
			case M_WAVESEQ: return vo.filter.step(vo.ws.next(), vo.g, vo.k);
			case M_TRIDENT: return vo.tr.next();  // the filter is after the sum
			case M_OMNI: return vo.filter.step(vo.om.next(), vo.g, vo.k);
			case M_GRUNGE: {
				const float y = vo.filter.step(vo.gu.next(), vo.g, vo.k);
				vo.gu.feed(y);
				return y;
			}
			default: return vo.filter.step(vo.pa.next(), vo.g, vo.k);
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
				brass.reset();
				brassEnv.reset();
				if (want == M_TRIDENT && gated() > 0)
					brassEnv.on();  // (corr3) the chord held opens TRIDENT's filter too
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
			const float a = vo.env.next(aC, dC, sus, rC);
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
			const float x = sound(vo);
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
		if (model == M_TRIDENT) {
			brassEnv.next(faC, fdC, fsus, rC);
			tail = sl != 0.f || sR != 0.f ? 0.4f * sr : tail - 1.f;  // the flanger rings, then nothing
			if (tail > 0.f) {
				brassClean = false;
				brass.glide();
				sl = brass.process(0, sl);
				sR = brass.process(1, sR);
				if (tail < 0.2f * sr)
					sl *= tail / (0.2f * sr), sR *= tail / (0.2f * sr);
			}
			else if (!brassClean) {
				brass.reset();
				brassClean = true;
			}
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
		rng.s = seed * 2654435761u + 0x38305345u;
		if (!rng.s)
			rng.s = 1;
		using namespace ownpoly;
		// the instruments a role can take, some twice
		static constexpr int8_t kFor[R_COUNT][6] = {
			{M_LINEAR, M_LINEAR, M_MEMORY, M_MEMORY, M_WAVESEQ, M_HYBRID},      // pad
			{M_MEMORY, M_MEMORY, M_LINEAR, M_LINEAR, M_MEMORY, M_HYBRID},       // strings
			{M_MEMORY, M_MEMORY, M_HYBRID, M_LINEAR, M_WAVESEQ, M_HYBRID},      // lead
			{M_MEMORY, M_HYBRID, M_HOUSE, M_HOUSE, M_MEMORY, M_HYBRID},         // bass
			{M_HOUSE, M_HOUSE, M_HOUSE, M_LINEAR, M_HYBRID, M_HOUSE},           // keys
			{M_LINEAR, M_HOUSE, M_HYBRID, M_WAVESEQ, M_LINEAR, M_MEMORY},       // pluck
			{M_LINEAR, M_LINEAR, M_HYBRID, M_HYBRID, M_LINEAR, M_HYBRID},       // bell
			{M_MEMORY, M_MEMORY, M_LINEAR, M_MEMORY, M_HYBRID, M_MEMORY},       // brass
			{M_WAVESEQ, M_WAVESEQ, M_HYBRID, M_HYBRID, M_LINEAR, M_WAVESEQ},    // texture
			{M_WAVESEQ, M_HYBRID, M_MEMORY, M_LINEAR, M_WAVESEQ, M_HYBRID},     // fx
		};
		// (moteurs 5) the same, TRIDENT and OMNI among them
		static constexpr int8_t kNew[R_COUNT][8] = {
			{M_LINEAR, M_LINEAR, M_MEMORY, M_MEMORY, M_WAVESEQ, M_HYBRID, M_TRIDENT, M_OMNI},     // pad
			{M_MEMORY, M_MEMORY, M_LINEAR, M_LINEAR, M_MEMORY, M_HYBRID, M_TRIDENT, M_TRIDENT},   // strings
			{M_MEMORY, M_MEMORY, M_HYBRID, M_LINEAR, M_WAVESEQ, M_HYBRID, M_TRIDENT, M_LINEAR},   // lead
			{M_MEMORY, M_HYBRID, M_HOUSE, M_HOUSE, M_MEMORY, M_HYBRID, M_TRIDENT, M_HOUSE},       // bass
			{M_HOUSE, M_HOUSE, M_HOUSE, M_LINEAR, M_HYBRID, M_OMNI, M_OMNI, M_HOUSE},             // keys
			{M_LINEAR, M_HOUSE, M_HYBRID, M_WAVESEQ, M_LINEAR, M_OMNI, M_OMNI, M_MEMORY},         // pluck
			{M_LINEAR, M_LINEAR, M_HYBRID, M_HYBRID, M_OMNI, M_OMNI, M_LINEAR, M_HYBRID},         // bell
			{M_TRIDENT, M_TRIDENT, M_TRIDENT, M_MEMORY, M_MEMORY, M_LINEAR, M_HYBRID, M_MEMORY},  // brass
			{M_WAVESEQ, M_WAVESEQ, M_HYBRID, M_HYBRID, M_LINEAR, M_OMNI, M_WAVESEQ, M_HYBRID},    // texture
			{M_WAVESEQ, M_HYBRID, M_MEMORY, M_LINEAR, M_WAVESEQ, M_OMNI, M_HYBRID, M_TRIDENT},    // fx
		};
		// (lot 2612) the same, GRUNGE and PARTIALS among them
		static constexpr int8_t kNew2[R_COUNT][10] = {
			{M_LINEAR, M_LINEAR, M_MEMORY, M_MEMORY, M_WAVESEQ, M_HYBRID, M_TRIDENT, M_OMNI, M_PARTIALS, M_PARTIALS},         // pad
			{M_MEMORY, M_MEMORY, M_LINEAR, M_LINEAR, M_MEMORY, M_HYBRID, M_TRIDENT, M_TRIDENT, M_PARTIALS, M_LINEAR},         // strings
			{M_MEMORY, M_MEMORY, M_HYBRID, M_LINEAR, M_WAVESEQ, M_HYBRID, M_TRIDENT, M_LINEAR, M_GRUNGE, M_GRUNGE},           // lead
			{M_MEMORY, M_HYBRID, M_HOUSE, M_HOUSE, M_MEMORY, M_HYBRID, M_TRIDENT, M_HOUSE, M_GRUNGE, M_GRUNGE},               // bass
			{M_HOUSE, M_HOUSE, M_HOUSE, M_LINEAR, M_HYBRID, M_OMNI, M_OMNI, M_HOUSE, M_PARTIALS, M_PARTIALS},                 // keys
			{M_LINEAR, M_HOUSE, M_HYBRID, M_WAVESEQ, M_LINEAR, M_OMNI, M_OMNI, M_MEMORY, M_PARTIALS, M_GRUNGE},               // pluck
			{M_LINEAR, M_LINEAR, M_HYBRID, M_HYBRID, M_OMNI, M_OMNI, M_LINEAR, M_HYBRID, M_PARTIALS, M_PARTIALS},             // bell
			{M_TRIDENT, M_TRIDENT, M_TRIDENT, M_MEMORY, M_MEMORY, M_LINEAR, M_HYBRID, M_MEMORY, M_PARTIALS, M_GRUNGE},        // brass
			{M_WAVESEQ, M_WAVESEQ, M_HYBRID, M_HYBRID, M_LINEAR, M_OMNI, M_WAVESEQ, M_HYBRID, M_PARTIALS, M_GRUNGE},          // texture
			{M_WAVESEQ, M_HYBRID, M_MEMORY, M_LINEAR, M_WAVESEQ, M_OMNI, M_HYBRID, M_TRIDENT, M_GRUNGE, M_PARTIALS},          // fx
		};
		role = role < 0 || role >= R_COUNT ? 0 : role;
		const float die = rng.uni();
		const int m = drawNew2 ? kNew2[role][static_cast<int>(die * 9.999f)] : drawNew ? kNew[role][static_cast<int>(die * 7.999f)] : kFor[role][static_cast<int>(die * 5.999f)];
		const bool held = role == R_PAD || role == R_STRINGS || role == R_TEXTURE, struck = role == R_KEYS || role == R_PLUCK || role == R_BELL, bass = role == R_BASS;
		v[P_MODEL] = static_cast<float>(m);
		auto o = [&](int k) -> float& { return v[own(m, k)]; };
		auto pick = [&](const auto& list) { return static_cast<float>(list[static_cast<int>(rng.uni() * static_cast<float>(sizeof(list) / sizeof(list[0])) * 0.9999f)]); };
		float lowest = 0.6f, highest = 0.9f;  // the cutoff's range
		switch (m) {
			case M_LINEAR: {
				static constexpr int8_t kHeld[5] = {1, 4, 6, 1, 5}, kStruck[6] = {2, 3, 5, 7, 7, 8}, kGap[6] = {1, 3, 4, 5, 4, 7};
				o(Linear::ATTACK) = held ? pick(kHeld) : pick(kStruck);
				o(Linear::BLEND) = held ? rng.in(0.4f, 0.65f) : rng.in(0.42f, 0.65f);
				o(Linear::WAVE) = rng.uni();
				o(Linear::WIDTH) = rng.in(0.f, 0.6f);
				o(Linear::RING) = role == R_BELL || role == R_FX ? rng.in(0.4f, 0.8f) : (rng.uni() < 0.4f ? rng.in(0.15f, 0.5f) : 0.f);
				o(Linear::INTERVAL) = pick(kGap);
				o(Linear::AIR) = held ? rng.in(0.2f, 0.7f) : rng.in(0.f, 0.4f);
				break;
			}
			case M_HOUSE:
				o(House::BLEND) = bass || rng.uni() < 0.5f ? 0.f : (rng.uni() < 0.7f ? 1.f : rng.in(0.3f, 0.7f));
				o(House::CLICK) = rng.in(0.4f, 1.f);
				o(House::LOW) = bass ? rng.in(0.7f, 1.f) : rng.in(0.f, 0.6f);
				o(House::FIFTH) = rng.uni() < 0.3f ? rng.in(0.1f, 0.4f) : 0.f;
				o(House::HARD) = rng.in(0.3f, 0.9f);
				o(House::DETUNE) = bass ? 0.f : rng.in(0.1f, 0.6f);
				o(House::LOFI) = rng.uni() < 0.4f ? rng.in(0.1f, 0.6f) : 0.f;
				break;
			case M_HYBRID: {
				static constexpr int8_t kShape[4] = {1, 3, 4, 5}, kLow[4] = {0, 1, 1, 2}, kHigh[7] = {1, 2, 3, 4, 6, 7, 9};
				o(Hybrid::SOURCE) = std::floor(rng.uni() * 5.999f);
				o(Hybrid::DEPTH) = struck || bass ? rng.in(0.15f, 0.45f) : rng.in(0.25f, 0.6f);  // over it the note drowns
				o(Hybrid::RATIO) = bass ? pick(kLow) : pick(kHigh);
				o(Hybrid::INDEX) = rng.in(0.2f, 0.65f);
				o(Hybrid::FEED) = rng.in(0.f, 0.5f);
				o(Hybrid::WAVE) = rng.uni() < 0.4f ? 0.f : pick(kShape);  // TWICE is an octave up: left to the hand
				o(Hybrid::ENV) = rng.in(0.3f, 1.f);
				break;
			}
			case M_MEMORY: {
				static constexpr int8_t kThird[8] = {0, 0, 1, 2, 2, 3, 5, 4};
				o(Memory::WAVE) = rng.uni() < 0.85f ? std::floor(rng.uni() * 2.999f) : 3.f;
				o(Memory::DETUNE) = bass ? rng.in(0.1f, 0.35f) : rng.in(0.2f, 0.7f);
				o(Memory::OSC3) = pick(kThird);
				o(Memory::DRIVE) = rng.in(0.2f, 0.9f);
				const bool slow3 = o(Memory::OSC3) == 0.f;
				o(Memory::V_FREQ) = slow3 ? rng.in(0.f, 0.3f) : (role == R_FX || rng.uni() < 0.25f ? rng.in(0.2f, 0.6f) : 0.f);
				o(Memory::V_WIDTH) = rng.uni() < 0.6f ? rng.in(0.2f, 0.9f) : 0.f;
				o(Memory::V_FILT) = slow3 ? rng.in(0.1f, 0.5f) : (rng.uni() < 0.3f ? rng.in(0.15f, 0.6f) : 0.f);
				lowest = 0.42f, highest = 0.68f;
				break;
			}
			case M_TRIDENT:
				o(Trident::LOW16) = bass ? rng.in(0.7f, 1.f) : rng.in(0.f, 0.8f);
				o(Trident::HIGH8) = rng.in(0.6f, 1.f);
				o(Trident::TRIG) = held && rng.uni() < 0.6f ? 0.f : 1.f;
				o(Trident::GROWL) = rng.in(0.f, 0.8f);
				o(Trident::SPREAD) = bass ? rng.in(0.f, 0.3f) : rng.in(0.2f, 0.6f);
				o(Trident::FLANGE) = held || rng.uni() < 0.3f ? rng.in(0.2f, 0.8f) : 0.f;
				o(Trident::FL_RATE) = rng.in(0.f, 0.5f);
				lowest = 0.3f, highest = 0.5f;
				break;
			case M_OMNI: {  // HELD: the chord is what is played, in the mood
				static constexpr int8_t kHand[6] = {0, 0, 0, 1, 2, 3};
				const bool calm = role == R_PAD || role == R_TEXTURE || role == R_FX;
				o(Omni::CHORD) = 0.f;
				o(Omni::ORGAN) = calm || role == R_KEYS ? rng.in(0.3f, 0.7f) : rng.in(0.f, 0.3f);
				o(Omni::HARP) = rng.in(0.7f, 1.f);
				o(Omni::FINGER) = calm ? rng.in(0.4f, 1.f) : rng.in(0.f, 0.5f);
				o(Omni::SWEEP) = calm ? 3.f : pick(kHand);
				o(Omni::SUST) = rng.in(0.3f, 0.85f);
				o(Omni::GLASS) = rng.uni();
				lowest = 0.75f, highest = 1.f;
				break;
			}
			case M_GRUNGE: {
				static constexpr int8_t kLoop[8] = {1, 1, 3, 3, 4, 5, 6, 0}, kDeep[4] = {0, 1, 1, 3};
				const bool wild = role == R_FX || role == R_TEXTURE;
				o(Grunge::WAVE) = rng.uni();
				o(Grunge::DIGITAL) = rng.in(0.15f, 0.8f);
				o(Grunge::FM) = wild ? rng.in(0.2f, 0.7f) : rng.uni() < 0.5f ? 0.f : rng.in(0.05f, 0.35f);
				o(Grunge::RING) = wild || rng.uni() < 0.3f ? rng.in(0.2f, 0.8f) : 0.f;
				o(Grunge::FEEDBACK) = wild ? rng.in(0.45f, 0.9f) : rng.in(0.25f, 0.7f);
				o(Grunge::TUNE) = bass ? pick(kDeep) : pick(kLoop);
				o(Grunge::FOLD) = rng.uni() < 0.4f ? rng.in(0.2f, wild ? 0.9f : 0.5f) : 0.f;
				lowest = 0.45f, highest = 0.72f;
				break;
			}
			case M_PARTIALS: {
				const bool calm = held || role == R_FX;
				o(Partials::SPECTRUM) = role == R_BELL ? rng.in(0.7f, 1.f) : role == R_BRASS ? rng.in(0.42f, 0.55f) : rng.uni();
				o(Partials::SCATTER) = calm ? rng.in(0.3f, 0.9f) : rng.in(0.1f, 0.45f);
				o(Partials::FALL) = calm ? rng.in(0.4f, 0.85f) : rng.in(0.05f, 0.35f);  // struck, it lands before the ear asks for the note
				o(Partials::STAGGER) = rng.in(0.1f, 0.9f);
				o(Partials::PHASE) = rng.uni() < 0.5f ? rng.in(0.1f, 0.5f) : 0.f;
				o(Partials::WANDER) = held ? rng.in(0.1f, 0.5f) : rng.in(0.f, 0.25f);
				o(Partials::TRIANGLE) = rng.uni() < 0.4f ? rng.uni() : 0.f;
				lowest = 0.72f, highest = 1.f;
				break;
			}
			default: {
				static constexpr int8_t kFast[6] = {1, 2, 2, 3, 4, 4}, kSlow[4] = {4, 5, 6, 7}, kLength[6] = {4, 6, 8, 8, 12, 16};
				const bool calm = role == R_PAD || role == R_STRINGS;
				o(WaveSeq::SEQ) = std::floor(rng.uni() * 63.999f);
				o(WaveSeq::RATE) = calm ? pick(kSlow) : pick(kFast);
				o(WaveSeq::STEPS) = pick(kLength);
				o(WaveSeq::XFADE) = calm ? rng.in(0.6f, 1.f) : rng.in(0.f, 0.4f);
				o(WaveSeq::JUMPS) = rng.uni() < 0.3f ? 0.f : rng.in(0.1f, 0.5f);
				o(WaveSeq::GAPS) = calm ? 0.f : rng.in(0.1f, 0.7f);
				o(WaveSeq::HITS) = calm ? 0.f : rng.in(0.f, 0.6f);
				break;
			}
		}
		const bool rows = m == M_WAVESEQ || m == M_OMNI;  // a row, a strum need a note that lasts
		v[P_SPREAD] = bass ? 0.f : rng.in(0.3f, 0.7f);
		v[P_CUTOFF] = bass ? rng.in(0.4f, 0.6f) : rng.in(lowest, highest);
		v[P_RESO] = rng.in(0.f, 0.35f);
		v[P_ENVAMT] = m == M_TRIDENT ? rng.in(0.4f, 0.75f) : m == M_MEMORY || m == M_GRUNGE ? rng.in(0.2f, 0.6f) : rng.in(0.f, 0.4f);
		v[P_FATTACK] = held ? rng.in(0.3f, 0.7f) : 0.f;
		v[P_FDECAY] = rng.in(0.35f, 0.6f);
		v[P_FSUS] = held ? rng.in(0.4f, 0.9f) : rng.in(0.f, 0.5f);
		v[P_ATTACK] = held && !rows ? rng.in(0.3f, 0.65f) : (role == R_BRASS ? rng.in(0.15f, 0.3f) : rng.in(0.f, 0.08f));
		v[P_DECAY] = struck ? rng.in(0.62f, 0.76f) : rng.in(0.5f, 0.75f);
		v[P_SUSTAIN] = m == M_HOUSE || rows ? 1.f : (struck ? (role == R_KEYS ? rng.in(0.1f, 0.4f) : 0.f) : rng.in(0.7f, 1.f));
		v[P_RELEASE] = held ? rng.in(0.55f, 0.8f) : (bass || m == M_HOUSE ? rng.in(0.1f, 0.3f) : rng.in(0.3f, 0.55f));
		v[P_VIBRATO] = struck || bass || rng.uni() < 0.5f ? 0.f : rng.in(0.f, 0.3f);
		v[P_VIBDLY] = rng.in(0.2f, 0.6f);
		v[P_MOTION] = held ? rng.in(0.2f, 0.7f) : (rng.uni() < 0.3f ? rng.in(0.1f, 0.4f) : 0.f);
		v[P_LFORATE] = held ? rng.in(0.1f, 0.4f) : rng.in(0.55f, 0.75f);
		v[P_CHORUS] = held ? static_cast<float>(1 + static_cast<int>(rng.uni() * 1.999f)) : (rng.uni() < 0.3f && !bass ? 1.f : 0.f);
	}
	void mutate(uint32_t seed, float amount) {
		bool skip[P_COUNT] = {};
		// the level; what puts the note beside itself: the fast third oscillator on the pitch
		skip[P_LEVEL] = skip[own(M_MEMORY, Memory::V_FREQ)] = true;
		canopee::mutateOwn(*this, seed, amount, skip);
	}
};

}  // namespace eighty

namespace canopee {
/// The engine's Device pages: the one of the instrument that MODEL names, then FILTER, AMP,
/// MOD (as RareHost). The modulation knows them all (allPages). The clock's tempo for WAVE SEQ.
struct EightiesHost : OwnHost<eighty::Engine> {
	static constexpr int kLive = 4, kShared = eighty::Engine::kPages - eighty::M_COUNT;
	core::DevicePage live[eighty::M_COUNT][kLive];
	core::DeviceMap maps[eighty::M_COUNT];
	int sinceTick = 0;
	explicit EightiesHost(int id) : OwnHost<eighty::Engine>(id) {
		for (int m = 0; m < eighty::M_COUNT; m++) {
			live[m][0] = pageData[m];
			for (int k = 0; k < kShared; k++)
				live[m][1 + k] = pageData[eighty::M_COUNT + k];
			maps[m].pages = live[m];
			maps[m].count = kLive;
		}
	}
	int modelNow() const { return e.iv(eighty::P_MODEL); }
	int modelsBefore() const override { return eighty::kModelsBefore; }
	void genLaw(int law) override { e.drawNew = law >= 12, e.drawNew2 = law >= 13; }
	int modelParam() const override { return eighty::P_MODEL; }
	int paramModel(int p) const override { return eighty::modelOf(p); }
	int presetModel(int i) const override { return factoryStep(i, eighty::P_MODEL); }
	const core::DeviceMap& pages() const override { return maps[modelNow()]; }
	int pageMaps() const override { return eighty::M_COUNT; }  // (lot 7)
	const core::DeviceMap& pageMap(int i) const override { return maps[i < 0 || i >= eighty::M_COUNT ? 0 : i]; }
	const core::DeviceMap& allPages() const override { return map; }
	int livePage(int pg) const override { return pg <= eighty::M_COUNT ? 1 : pg - eighty::M_COUNT + 1; }
	void tick(int64_t, const Context&) override {  // Core's ticks (24 a beat), as ONDE counts them
		if (sinceTick > 8 && sampleRate > 0.f) {
			const float bpm = 60.f * sampleRate / (static_cast<float>(sinceTick) * static_cast<float>(core::kPPQN));
			if (bpm > 20.f && bpm < 400.f)
				e.bpm += 0.2f * (bpm - e.bpm);
		}
		sinceTick = 0;
	}
	void transportReset() override { sinceTick = 0; }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		sinceTick = sinceTick < 1000000 ? sinceTick + 1 : sinceTick;
		if (!c.running && freeBpm > 0.f)
			e.bpm = freeBpm;
		OwnHost<eighty::Engine>::process(c, p, l, r);
	}
};
inline std::unique_ptr<Host> makeEightiesHost(int id) { return std::make_unique<EightiesHost>(id); }
}  // namespace canopee
