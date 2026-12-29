#pragma once
// (2026-12-25, lot 2412 moteurs 5) CANOPEE's DIGITAL: the sound chips of the home computers and
// the programs that made sound without one, eight in one engine, chosen by MODEL:
//   FM DAC    the YM2612 of the Mega Drive and its 9-bit converter             FmDac.hpp
//   TRACKER   the Paula of the Amiga under a tracker: held 8-bit samples        Tracker.hpp
//   RASP      the POKEY of the Atari: shift registers for a wave                Rasp.hpp
//   BUZZER    the hardware envelope of the YM2149 as an oscillator              Buzzer.hpp
//   WAVE RAM  32 values rewritten while they play: Game Boy, HuC6280, SCC       WaveRam.hpp
//   1 BIT     the beeper of the ZX Spectrum                                     OneBit.hpp
//   GENDY     Xenakis's stochastic synthesis                                    Gendy.hpp
//   CHAIN     the wave-bending functions of Kurzweil's VAST                     Chain.hpp
// The voices are in machines/moteurs/puces/ (RACINE and SPORE have some as bodies). Laid out as
// EIGHTIES: the first Device page follows MODEL (seven settings each), then FILTER, AMP, MOD.
// ENV>TONE (the filter's envelope) and MOTION (the LFO) move the setting that makes each one:
// the index, the place in the sample, the phase of the high-pass, the sync, the rewritten
// values, the width, the walls, the drive.
// Sources: ref/moteurs/{fmdac,tracker,rasp,buzzer,waveram,onebit,gendy,chain}/SOURCES.md. The
// shared part, the ranges and the sounds below: est., ours. Eight notes, whatever the chip had.
// Pure C++17, no Rack header, nothing allocated after construction, no preset copied.
#include "../juno106/Chorus.hpp"
#include "../moteurs/puces/Buzzer.hpp"
#include "../moteurs/puces/Chain.hpp"
#include "../moteurs/puces/Corps.hpp"
#include "../moteurs/puces/FmDac.hpp"
#include "../moteurs/puces/Gendy.hpp"
#include "../moteurs/puces/OneBit.hpp"
#include "../moteurs/puces/Rasp.hpp"
#include "../moteurs/puces/Tracker.hpp"
#include "../moteurs/puces/WaveRam.hpp"
#include "OwnPoly.hpp"

namespace digital {

using ownpoly::clampf;
using namespace puces;

enum Model { M_FMDAC, M_TRACKER, M_RASP, M_BUZZER, M_WAVERAM, M_ONEBIT, M_GENDY, M_CHAIN, M_COUNT };
enum Param {
	P_MODEL,
	P_OWN,  // the seven settings of each model, model by model
	P_CUTOFF = P_OWN + M_COUNT * kOwn, P_RESO, P_ENVAMT, P_FATTACK, P_FDECAY, P_FSUS, P_KEYTRK, P_PRESS,
	P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_VEL, P_SPREAD, P_TUNE, P_LEVEL,
	P_LFORATE, P_VIBRATO, P_VIBDLY, P_MOTION, P_ENVTONE, P_CHORUS,
	P_COUNT
};
constexpr int own(int model, int k) { return P_OWN + model * kOwn + k; }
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
	static constexpr const char* kModelSteps = "FM DAC|TRACKER|RASP|BUZZER|WAVE RAM|1 BIT|GENDY|CHAIN";
#define DIG_PCT(name, def) {name, 0.f, 1.f, def, false, core::DEV_PERCENT, nullptr}
#define DIG_DIAL(name, def) {name, 0.f, 1.f, def, false, core::DEV_DIAL, nullptr}
#define DIG_STEP(name, top, def, names) {name, 0.f, top, def, true, core::DEV_SWITCH, names}
#define DIG_NUM(name, top, def) {name, 0.f, top, def, true, core::DEV_NUMBER, nullptr}
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		DIG_STEP("Model", M_COUNT - 1.f, 0.f, kModelSteps),
		// FM DAC
		DIG_STEP("Algo", 7.f, 3.f, FmDac::kAlgos), DIG_PCT("Index", 0.6f), DIG_PCT("Feedbk", 0.45f), DIG_STEP("Ratio", 11.f, 3.f, FmDac::kRatios),
		DIG_DIAL("Mod Dec", 0.72f), DIG_STEP("SSG", 3.f, 0.f, FmDac::kLoops), DIG_PCT("DAC", 0.6f),
		// TRACKER
		DIG_STEP("Sample", Tracker::S_COUNT - 1.f, 1.f, Tracker::kSamples), DIG_STEP("Rate", 3.f, 1.f, Tracker::kRates), DIG_PCT("Start", 0.f), DIG_STEP("Loop", 6.f, 1.f, Tracker::kLoops),
		DIG_STEP("Arp", 6.f, 0.f, Tracker::kArps), DIG_STEP("Retrig", 6.f, 0.f, Tracker::kRetrigs), DIG_STEP("Out", 3.f, 1.f, Tracker::kFilters),
		// RASP
		DIG_STEP("Shape", 6.f, 1.f, Rasp::kShapes), DIG_STEP("Cycle", 2.f, 0.f, Rasp::kCycles), DIG_STEP("HiPass", 5.f, 1.f, Rasp::kHigh), DIG_PCT("Beat", 0.3f),
		DIG_PCT("Chan 2", 0.35f), DIG_STEP("Interval", 5.f, 1.f, Rasp::kIntervals), DIG_PCT("Crush", 0.4f),
		// BUZZER
		DIG_STEP("Shape", 2.f, 0.f, Buzzer::kShapes), DIG_STEP("Square", 5.f, 1.f, Buzzer::kSquares), DIG_PCT("Gate", 0.8f), DIG_PCT("Beat", 0.35f),
		DIG_PCT("Sync", 0.f), DIG_PCT("PWM", 0.1f), DIG_PCT("Noise", 0.f),
		// WAVE RAM
		DIG_NUM("Wave A", WaveRam::kWaves - 1.f, 7.f), DIG_NUM("Wave B", WaveRam::kWaves - 1.f, 11.f), DIG_PCT("Morph", 0.3f), DIG_DIAL("Write", 0.5f),
		DIG_PCT("FM", 0.f), DIG_STEP("Ratio", 7.f, 3.f, WaveRam::kRatios), DIG_STEP("Bits", 4.f, 2.f, WaveRam::kBits),
		// 1 BIT
		DIG_STEP("Mode", 2.f, 0.f, OneBit::kModes), DIG_STEP("Chord", 6.f, 1.f, OneBit::kChords), DIG_PCT("Width", 0.4f), DIG_PCT("Sweep", 0.3f),
		DIG_PCT("Phaser", 0.25f), DIG_PCT("Detune", 0.3f), DIG_PCT("Speaker", 0.15f),
		// GENDY
		DIG_PCT("Points", 0.6f), DIG_PCT("Amp", 0.55f), DIG_PCT("Time", 0.3f), DIG_STEP("Law", 4.f, 1.f, Gendy::kLaws),
		DIG_PCT("Lock", 1.f), DIG_DIAL("Speed", 0.45f), DIG_PCT("Smooth", 0.5f),
		// CHAIN
		DIG_STEP("Algo", 7.f, 0.f, Chain::kAlgos), DIG_STEP("Source", 5.f, 2.f, Chain::kSources), DIG_PCT("Drive", 0.45f), DIG_PCT("Blend", 0.4f),
		DIG_PCT("Damp", 0.25f), DIG_STEP("Ratio", 7.f, 2.f, Chain::kRatios), DIG_PCT("Offset", 0.1f),
		// FILTER
		DIG_DIAL("Cutoff", 0.95f), DIG_PCT("Reso", 0.f), DIG_PCT("Env Amt", 0.f), DIG_DIAL("F Attack", 0.f),
		DIG_DIAL("F Decay", 0.5f), DIG_DIAL("F Sus", 0.2f), DIG_PCT("Key Trk", 0.3f), DIG_PCT("Press", 0.4f),
		// AMP
		DIG_DIAL("Attack", 0.03f), DIG_DIAL("Decay", 0.6f), DIG_DIAL("Sustain", 0.8f), DIG_DIAL("Release", 0.4f),
		DIG_PCT("Vel", 0.5f), DIG_PCT("Spread", 0.4f), {"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr}, DIG_PCT("Level", 0.7f),
		// MOD
		DIG_DIAL("LFO Rate", 0.5f), DIG_PCT("Vibrato", 0.f), DIG_DIAL("Vib Dly", 0.4f), DIG_PCT("Motion", 0.15f),
		{"Env>Tone", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr}, DIG_STEP("Chorus", 3.f, 0.f, "OFF|1|2|3"),
	};
#undef DIG_PCT
#undef DIG_DIAL
#undef DIG_STEP
#undef DIG_NUM
	static constexpr int kPages = M_COUNT + 3;  // DigitalHost shows four: the model's, then these three
	static constexpr const char* kPageNames[kPages] = {"FM DAC", "TRACKER", "RASP", "BUZZER", "WAVE RAM", "1 BIT", "GENDY", "CHAIN", "FILTER", "AMP", "MOD"};
#define DIG_PAGE(m) {P_MODEL, own(m, 0), own(m, 1), own(m, 2), own(m, 3), own(m, 4), own(m, 5), own(m, 6)}
	static constexpr int kPageParams[kPages][8] = {
		DIG_PAGE(0), DIG_PAGE(1), DIG_PAGE(2), DIG_PAGE(3), DIG_PAGE(4), DIG_PAGE(5), DIG_PAGE(6), DIG_PAGE(7),
		{P_CUTOFF, P_RESO, P_ENVAMT, P_FATTACK, P_FDECAY, P_FSUS, P_KEYTRK, P_PRESS},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_VEL, P_SPREAD, P_TUNE, P_LEVEL},
		{P_LFORATE, P_VIBRATO, P_VIBDLY, P_MOTION, P_ENVTONE, P_CHORUS, -1, -1},
	};
#undef DIG_PAGE
	static constexpr int kFirst[8] = {P_MODEL, P_CUTOFF, P_RESO, P_ENVTONE, P_ATTACK, P_RELEASE, P_MOTION, P_CHORUS};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "MODEL the chip, its page is next  MOTION moves it";
	static constexpr const char* kPressWhat = "each key: filter, vibrato (PRESS)";
	static constexpr bool kPerVoice = true;
	static constexpr int kFactoryCount = 24;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Mega Bass", {{P_MODEL, M_FMDAC}, {own(0, 0), 2.f}, {own(0, 1), 0.6f}, {own(0, 2), 0.6f}, {own(0, 3), 0.f}, {own(0, 4), 0.55f}, {own(0, 6), 0.7f}, {P_ATTACK, 0.f}, {P_DECAY, 0.55f}, {P_SUSTAIN, 0.4f}, {P_RELEASE, 0.15f}, {P_SPREAD, 0.f}, {P_MOTION, 0.f}}},
		{"Blast Lead", {{P_MODEL, M_FMDAC}, {own(0, 0), 4.f}, {own(0, 1), 0.55f}, {own(0, 3), 1.f}, {own(0, 4), 1.f}, {own(0, 6), 0.75f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.9f}, {P_RELEASE, 0.3f}, {P_VIBRATO, 0.3f}, {P_LFORATE, 0.82f}}},
		{"Loop Bell", {{P_MODEL, M_FMDAC}, {own(0, 0), 5.f}, {own(0, 1), 0.5f}, {own(0, 3), 6.f}, {own(0, 4), 0.6f}, {own(0, 5), 1.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.75f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.65f}, {P_CHORUS, 1.f}}},
		{"Mod Strings", {{P_MODEL, M_TRACKER}, {own(1, 0), 1.f}, {own(1, 6), 2.f}, {P_ATTACK, 0.35f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.6f}, {P_SPREAD, 0.7f}, {P_CHORUS, 1.f}}},
		{"Rave Stab", {{P_MODEL, M_TRACKER}, {own(1, 0), 8.f}, {own(1, 1), 1.f}, {own(1, 3), 0.f}, {own(1, 6), 0.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.6f}, {P_SUSTAIN, 0.3f}, {P_RELEASE, 0.3f}, {P_MOTION, 0.f}}},
		{"Demo Arp", {{P_MODEL, M_TRACKER}, {own(1, 0), 10.f}, {own(1, 1), 2.f}, {own(1, 3), 6.f}, {own(1, 4), 3.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.6f}, {P_SUSTAIN, 0.4f}, {P_RELEASE, 0.4f}, {P_SPREAD, 0.6f}}},
		{"Poly Rasp", {{P_MODEL, M_RASP}, {own(2, 0), 1.f}, {own(2, 1), 0.f}, {own(2, 2), 0.f}, {own(2, 4), 0.5f}, {own(2, 5), 0.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.5f}, {P_SUSTAIN, 0.6f}, {P_RELEASE, 0.15f}, {P_SPREAD, 0.f}}},
		{"Latch Lead", {{P_MODEL, M_RASP}, {own(2, 0), 0.f}, {own(2, 2), 1.f}, {own(2, 3), 0.45f}, {own(2, 4), 0.f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.9f}, {P_MOTION, 0.5f}, {P_LFORATE, 0.4f}}},
		{"Gravel Pit", {{P_MODEL, M_RASP}, {own(2, 0), 3.f}, {own(2, 2), 3.f}, {own(2, 4), 0.6f}, {own(2, 5), 0.f}, {own(2, 6), 0.7f}, {P_CUTOFF, 0.75f}, {P_ENVAMT, 0.25f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.7f}, {P_RELEASE, 0.5f}}},
		{"Envelope Bass", {{P_MODEL, M_BUZZER}, {own(3, 0), 0.f}, {own(3, 1), 1.f}, {own(3, 2), 1.f}, {own(3, 3), 0.3f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.8f}, {P_RELEASE, 0.12f}, {P_SPREAD, 0.f}, {P_MOTION, 0.f}}},
		{"Sync Buzz", {{P_MODEL, M_BUZZER}, {own(3, 0), 1.f}, {own(3, 2), 0.3f}, {own(3, 4), 0.35f}, {P_ENVTONE, 0.5f}, {P_FDECAY, 0.55f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.8f}, {P_RELEASE, 0.25f}, {P_MOTION, 0.2f}}},
		{"Timer Pad", {{P_MODEL, M_BUZZER}, {own(3, 0), 1.f}, {own(3, 1), 3.f}, {own(3, 2), 0.7f}, {own(3, 3), 0.6f}, {own(3, 5), 0.4f}, {P_MOTION, 0.7f}, {P_LFORATE, 0.25f}, {P_ATTACK, 0.45f}, {P_RELEASE, 0.65f}, {P_CHORUS, 2.f}, {P_SPREAD, 0.7f}, {P_CUTOFF, 0.75f}}},
		{"Hand Held", {{P_MODEL, M_WAVERAM}, {own(4, 0), 6.f}, {own(4, 1), 4.f}, {own(4, 2), 0.f}, {own(4, 3), 0.f}, {P_ENVTONE, 0.8f}, {P_FDECAY, 0.45f}, {P_FSUS, 0.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.6f}, {P_SUSTAIN, 0.4f}, {P_MOTION, 0.f}}},
		{"Rewriter", {{P_MODEL, M_WAVERAM}, {own(4, 0), 19.f}, {own(4, 1), 34.f}, {own(4, 3), 0.62f}, {P_ATTACK, 0.4f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.7f}, {P_CUTOFF, 0.8f}, {P_CHORUS, 1.f}, {P_SPREAD, 0.7f}}},
		{"Engine Bell", {{P_MODEL, M_WAVERAM}, {own(4, 0), 0.f}, {own(4, 1), 2.f}, {own(4, 4), 0.75f}, {own(4, 5), 5.f}, {own(4, 6), 3.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.72f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.6f}}},
		{"Beeper", {{P_MODEL, M_ONEBIT}, {own(5, 0), 0.f}, {own(5, 1), 0.f}, {own(5, 2), 0.35f}, {own(5, 3), 0.6f}, {own(5, 6), 0.4f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.9f}, {P_RELEASE, 0.15f}}},
		{"Wire Choir", {{P_MODEL, M_ONEBIT}, {own(5, 0), 2.f}, {own(5, 1), 2.f}, {own(5, 2), 0.7f}, {own(5, 4), 0.35f}, {own(5, 5), 0.6f}, {P_ATTACK, 0.4f}, {P_RELEASE, 0.65f}, {P_CHORUS, 2.f}, {P_CUTOFF, 0.8f}, {P_MOTION, 0.4f}, {P_LFORATE, 0.25f}}},
		{"Xor Growl", {{P_MODEL, M_ONEBIT}, {own(5, 0), 1.f}, {own(5, 1), 1.f}, {own(5, 2), 0.9f}, {own(5, 4), 0.55f}, {own(5, 5), 0.5f}, {P_ATTACK, 0.f}, {P_CUTOFF, 0.65f}, {P_ENVAMT, 0.35f}, {P_SUSTAIN, 0.8f}, {P_RELEASE, 0.2f}, {P_SPREAD, 0.f}}},
		{"Random Walk", {{P_MODEL, M_GENDY}, {own(6, 1), 0.7f}, {own(6, 2), 0.5f}, {own(6, 5), 0.5f}, {P_ATTACK, 0.3f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.65f}, {P_CHORUS, 1.f}, {P_CUTOFF, 0.8f}}},
		{"La Legende", {{P_MODEL, M_GENDY}, {own(6, 0), 0.5f}, {own(6, 1), 0.9f}, {own(6, 2), 0.6f}, {own(6, 4), 0.f}, {own(6, 5), 0.7f}, {P_ATTACK, 0.35f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.75f}, {P_SPREAD, 0.9f}}},
		{"Stair Lead", {{P_MODEL, M_GENDY}, {own(6, 0), 0.2f}, {own(6, 1), 0.6f}, {own(6, 2), 0.7f}, {own(6, 5), 0.35f}, {own(6, 6), 0.f}, {P_ATTACK, 0.f}, {P_SUSTAIN, 0.85f}, {P_RELEASE, 0.3f}}},
		{"Shaped Vowel", {{P_MODEL, M_CHAIN}, {own(7, 0), 7.f}, {own(7, 2), 0.5f}, {own(7, 3), 0.55f}, {P_MOTION, 0.4f}, {P_LFORATE, 0.3f}, {P_ENVTONE, 0.3f}, {P_ATTACK, 0.1f}, {P_SUSTAIN, 0.9f}}},
		{"Wrapped Saw", {{P_MODEL, M_CHAIN}, {own(7, 0), 4.f}, {own(7, 2), 0.3f}, {own(7, 3), 0.8f}, {own(7, 5), 1.f}, {P_ENVTONE, 0.5f}, {P_FDECAY, 0.5f}, {P_ATTACK, 0.f}, {P_DECAY, 0.6f}, {P_SUSTAIN, 0.5f}, {P_RELEASE, 0.2f}, {P_SPREAD, 0.1f}}},
		{"Algorithm Pad", {{P_MODEL, M_CHAIN}, {own(7, 0), 5.f}, {own(7, 1), 4.f}, {own(7, 2), 0.35f}, {own(7, 3), 0.7f}, {own(7, 5), 3.f}, {P_ATTACK, 0.5f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.75f}, {P_CHORUS, 2.f}, {P_SPREAD, 0.7f}, {P_MOTION, 0.45f}, {P_LFORATE, 0.2f}, {P_CUTOFF, 0.75f}}},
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
		FmDac fm;
		Tracker tr;
		Rasp ra;
		Buzzer bu;
		WaveRam wr;
		OneBit ob;
		Gendy ge;
		Chain ch;
		/// `f` on the instrument that plays.
		template <class F>
		auto with(int m, F&& f) {
			switch (m) {
				case M_FMDAC: return f(fm);
				case M_TRACKER: return f(tr);
				case M_RASP: return f(ra);
				case M_BUZZER: return f(bu);
				case M_WAVERAM: return f(wr);
				case M_ONEBIT: return f(ob);
				case M_GENDY: return f(ge);
				default: return f(ch);
			}
		}
	} voice[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	ownpoly::Rng rng;
	juno::Chorus chorus;
	ownpoly::VoiceMod vm;
	/// VEL / ENV voice by voice: the filter, the level, what an instrument reads a voice (not the switches).
	static bool voiceParam(int p) { return p == P_CUTOFF || p == P_LEVEL || (p >= P_OWN && p < P_CUTOFF && !kParams[p].stepped); }
	static bool noteParam(int p) { return p >= ownpoly::VP_PITCH || p == P_TUNE || p == P_RESO || p == P_VIBRATO; }
	bool vmOn = false;
	int slowCount = 0, turn = 0, model = 0;
	float fade = 1.f, fadeC = 0.01f;
	float bendSemi = 0.f, stripCut = 0.f, lfo = 0.f;
	float aC = 0.f, dC = 0.f, rC = 0.f, sus = 0.f, faC = 0.f, fdC = 0.f, fsus = 0.f, outGain = 1.f;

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
		fadeC = 1.f / (0.004f * sr);
	}
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	static float lfoHz(float x) { return 0.1f * std::pow(120.f, clamp01(x)); }
	static float cutoffHz(float x) { return 30.f * std::pow(2.f, 9.4f * clamp01(x)); }
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	void start(Voice& vo) {
		vo.with(model, [](auto& x) { x.reset(); });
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
		float semi = static_cast<float>(vo.key - 60) + bendSemi + v[P_TUNE] + vib * ownpoly::sin01(lfo);
		if (vm.noteMask)
			semi += vm.semis(i, P_TUNE);
		In a;
		a.sr = sr;
		a.hz = 261.6256f * ownpoly::fastExp2(semi / 12.f);
		a.inc = clampf(a.hz / sr, 1e-5f, 0.45f);
		a.bpm = bpm;
		a.tone = clampf(v[P_ENVTONE] * vo.fenv.v + v[P_MOTION] * ownpoly::sin01(lfo + 0.11f * static_cast<float>(i)), -1.f, 1.f);
		a.q = vo.q;
		for (int k = 0; k < kOwn; k++) {
			const int p = own(model, k);
			const bool st = kParams[p].stepped;
			float to = clampf(v[p], kParams[p].lo, kParams[p].hi);
			if (vmOn && !st)
				to = clamp01(to + vm.offset(i, p));
			vo.q[k] = vo.fresh || st ? to : vo.q[k] + 0.15f * (to - vo.q[k]);
		}
		vo.with(model, [&a](auto& x) { x.slow(a); });
		float cut = v[P_CUTOFF] + stripCut;
		if (vmOn)
			cut += vm.offset(i, P_CUTOFF);
		if (model == M_RASP || model == M_BUZZER || model == M_WAVERAM)
			cut += 0.3f * clamp01(v[P_VEL]) * (vo.vel - 0.787f);  // (lot 26) the hand on the filter, by Vel; none at velocity 100
		const float oct = 9.4f * clamp01(cut) + 6.f * v[P_ENVAMT] * vo.fenv.v * (0.5f + 0.5f * vo.vel) + v[P_KEYTRK] * static_cast<float>(vo.key - 60) / 12.f + 2.f * pr;
		vo.gTo = racine::basse::warp(clampf(30.f * racine::basse::exp2(oct), 16.f, 21000.f), sr);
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
			vo.press = 0.f;
			vo.fenv.reset();
		}
		else
			vo.with(model, [](auto& x) { puces::touch(x); });  // struck again before it is silent
		vo.key = key;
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
	/// The level of each instrument, brought together (tests/moteurs/digital.cpp).
	static float trim(int m) {
		static constexpr float k[M_COUNT] = {0.72f, 1.f, 1.f, 1.2f, 0.8f, 0.8f, 1.f, 0.76f};  // measured (tests/moteurs/digital.cpp): the engines beside it stand at -14 to -20 dB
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
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		// Another chip: down in 4 ms, the voices given to it, up.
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
			const float x = vo.filter.step(vo.with(model, [a](auto& y) { return y.next(a); }), vo.g, vo.k);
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
		rng.s = seed * 2654435761u + 0x44494749u;
		if (!rng.s)
			rng.s = 1;
		using namespace ownpoly;
		// the chips a role can take, some twice
		static constexpr int8_t kFor[R_COUNT][8] = {
			{M_TRACKER, M_WAVERAM, M_GENDY, M_CHAIN, M_BUZZER, M_ONEBIT, M_TRACKER, M_FMDAC},       // pad
			{M_TRACKER, M_TRACKER, M_GENDY, M_WAVERAM, M_CHAIN, M_ONEBIT, M_TRACKER, M_BUZZER},     // strings
			{M_FMDAC, M_RASP, M_BUZZER, M_CHAIN, M_ONEBIT, M_WAVERAM, M_GENDY, M_FMDAC},            // lead
			{M_FMDAC, M_BUZZER, M_RASP, M_CHAIN, M_FMDAC, M_BUZZER, M_TRACKER, M_ONEBIT},           // bass
			{M_FMDAC, M_TRACKER, M_WAVERAM, M_FMDAC, M_CHAIN, M_ONEBIT, M_TRACKER, M_BUZZER},       // keys
			{M_ONEBIT, M_FMDAC, M_WAVERAM, M_TRACKER, M_RASP, M_CHAIN, M_BUZZER, M_FMDAC},          // pluck
			{M_FMDAC, M_WAVERAM, M_FMDAC, M_TRACKER, M_CHAIN, M_WAVERAM, M_FMDAC, M_ONEBIT},        // bell
			{M_FMDAC, M_TRACKER, M_CHAIN, M_FMDAC, M_BUZZER, M_TRACKER, M_GENDY, M_CHAIN},          // brass
			{M_GENDY, M_WAVERAM, M_RASP, M_GENDY, M_CHAIN, M_TRACKER, M_ONEBIT, M_BUZZER},          // texture
			{M_RASP, M_GENDY, M_ONEBIT, M_TRACKER, M_FMDAC, M_BUZZER, M_CHAIN, M_WAVERAM},          // fx
		};
		role = role < 0 || role >= R_COUNT ? 0 : role;
		const int m = kFor[role][static_cast<int>(rng.uni() * 7.999f)];
		const bool held = role == R_PAD || role == R_STRINGS || role == R_TEXTURE, struck = role == R_KEYS || role == R_PLUCK || role == R_BELL, bass = role == R_BASS;
		const bool wild = role == R_FX || role == R_TEXTURE;  // the only ones that may lose the note
		v[P_MODEL] = static_cast<float>(m);
		auto o = [&](int k) -> float& { return v[own(m, k)]; };
		auto pick = [&](const auto& list) { return static_cast<float>(list[static_cast<int>(rng.uni() * static_cast<float>(sizeof(list) / sizeof(list[0])) * 0.9999f)]); };
		auto chance = [&](float x) { return rng.uni() < x; };
		float lowest = 0.7f, highest = 1.f, tone = struck || bass ? rng.in(0.1f, 0.5f) : (chance(0.5f) ? rng.in(-0.3f, 0.4f) : 0.f);
		switch (m) {
			case M_FMDAC: {
				static constexpr int8_t kLow[4] = {0, 1, 2, 9}, kBell[6] = {6, 7, 8, 10, 11, 5}, kAny[9] = {0, 1, 2, 3, 4, 5, 8, 9, 1};
				o(FmDac::ALGO) = std::floor(rng.uni() * (bass ? 4.999f : 7.999f));
				o(FmDac::INDEX) = rng.in(0.35f, 0.75f);
				o(FmDac::FEED) = rng.in(0.f, 0.75f);
				o(FmDac::RATIO) = bass ? pick(kLow) : (role == R_BELL ? pick(kBell) : pick(kAny));
				o(FmDac::DECAY) = held ? 1.f : (struck || bass ? rng.in(0.4f, 0.75f) : rng.in(0.6f, 1.f));
				o(FmDac::SSG) = chance(held || wild ? 0.5f : 0.15f) ? 1.f + std::floor(rng.uni() * 2.999f) : 0.f;
				if (o(FmDac::SSG) > 0.f)
					o(FmDac::DECAY) = wild ? rng.in(0.2f, 0.9f) : rng.in(0.5f, 0.85f);  // faster it is a second pitch
				o(FmDac::DAC) = chance(0.25f) ? rng.in(0.75f, 0.95f) : rng.in(0.4f, 0.7f);
				tone *= 0.5f;
				break;
			}
			case M_TRACKER: {
				static constexpr int8_t kHeld[6] = {1, 2, 1, 9, 4, 2}, kStruck[6] = {4, 5, 0, 10, 2, 5}, kLow[4] = {3, 3, 0, 10}, kLead[5] = {0, 10, 9, 4, 1}, kFx[6] = {11, 6, 8, 7, 2, 5};
				static constexpr int8_t kLong[4] = {1, 1, 2, 3}, kShort[6] = {1, 2, 3, 4, 5, 6}, kArp[3] = {1, 2, 1};
				o(Tracker::SAMPLE) = role == R_FX ? pick(kFx) : (held ? pick(kHeld) : (struck ? pick(kStruck) : (bass ? pick(kLow) : pick(kLead))));
				o(Tracker::RATE) = std::floor(rng.uni() * 3.499f);
				o(Tracker::START) = chance(0.6f) ? 0.f : rng.in(0.05f, 0.9f);
				o(Tracker::LOOP) = held ? pick(kLong) : pick(kShort);
				if (o(Tracker::SAMPLE) == Tracker::S_BELL || o(Tracker::SAMPLE) == Tracker::S_STAB || o(Tracker::SAMPLE) == Tracker::S_HIT) {  // they die: not from their end
					o(Tracker::START) = std::fmin(o(Tracker::START), 0.15f);
					o(Tracker::LOOP) = o(Tracker::SAMPLE) == Tracker::S_BELL ? o(Tracker::LOOP) : 0.f;
				}
				o(Tracker::ARP) = !held && !bass && chance(0.3f) ? pick(kArp) : 0.f;
				o(Tracker::RETRIG) = role == R_FX && chance(0.6f) ? 1.f + std::floor(rng.uni() * 5.999f) : 0.f;
				o(Tracker::FILTER) = std::floor(rng.uni() * 3.999f);
				break;
			}
			case M_RASP: {
				static constexpr int8_t kPitched[6] = {1, 1, 0, 6, 1, 6}, kWild[5] = {3, 2, 4, 5, 3}, kSame[4] = {1, 4, 3, 1}, kTurn[4] = {1, 1, 2, 5};
				o(Rasp::SHAPE) = wild ? pick(kWild) : pick(kPitched);
				o(Rasp::CYCLE) = std::floor(rng.uni() * 2.999f);
				o(Rasp::HIPASS) = chance(0.7f) ? pick(kTurn) : 0.f;
				if (o(Rasp::SHAPE) == 0.f && !wild)
					o(Rasp::HIPASS) = 1.f;
				o(Rasp::BEAT) = rng.in(0.f, 0.5f);
				o(Rasp::CHAN2) = chance(0.6f) ? rng.in(0.2f, 0.8f) : 0.f;
				o(Rasp::INTERVAL) = bass ? 1.f : pick(kSame);
				o(Rasp::CRUSH) = rng.uni();
				break;
			}
			case M_BUZZER: {
				static constexpr int8_t kOver[6] = {1, 1, 3, 4, 2, 5};
				o(Buzzer::SHAPE) = std::floor(rng.uni() * 2.999f);
				o(Buzzer::SQUARE) = pick(kOver);
				o(Buzzer::GATE) = rng.in(0.3f, 1.f);
				o(Buzzer::BEAT) = bass ? rng.in(0.1f, 0.35f) : rng.in(0.1f, 0.45f);  // under 10 cents
				o(Buzzer::SYNC) = chance(0.45f) ? rng.in(0.1f, 0.8f) : 0.f;
				o(Buzzer::PWM) = chance(0.5f) ? rng.in(0.1f, 0.7f) : 0.f;
				o(Buzzer::NOISE) = chance(wild ? 0.6f : 0.1f) ? rng.in(0.1f, 0.6f) : 0.f;
				if (o(Buzzer::SYNC) == 0.f)
					tone = std::fmin(tone, 0.f);  // it would start the sync
				break;
			}
			case M_WAVERAM: {
				static constexpr int8_t kPlain[5] = {2, 3, 4, 5, 6}, kDepth[6] = {0, 1, 2, 2, 3, 4};
				o(WaveRam::WAVE_A) = std::floor(rng.uni() * 63.999f);
				o(WaveRam::WAVE_B) = std::floor(rng.uni() * 63.999f);
				o(WaveRam::MORPH) = rng.uni();
				o(WaveRam::WRITE) = held ? rng.in(0.2f, 0.7f) : (chance(0.4f) ? rng.in(0.3f, 0.9f) : 0.f);
				o(WaveRam::FM) = chance(role == R_BELL || wild ? 0.7f : 0.3f) ? rng.in(0.3f, 0.8f) : 0.f;
				o(WaveRam::RATIO) = pick(kPlain);
				o(WaveRam::BITS) = pick(kDepth);
				break;
			}
			case M_ONEBIT: {
				static constexpr int8_t kOpen[5] = {0, 1, 0, 2, 1};
				o(OneBit::MODE) = std::floor(rng.uni() * 2.999f);
				o(OneBit::CHORD) = bass ? 0.f : pick(kOpen);
				if (o(OneBit::MODE) == 1.f && !wild)
					o(OneBit::CHORD) = chance(0.5f) ? 1.f : 0.f;  // a fifth XORed is another note
				o(OneBit::WIDTH) = rng.in(0.15f, 0.9f);
				o(OneBit::SWEEP) = chance(0.6f) ? rng.in(0.2f, 0.9f) : 0.f;
				o(OneBit::PHASER) = chance(0.5f) ? rng.in(0.15f, 0.6f) : 0.f;
				o(OneBit::DETUNE) = rng.in(0.f, 0.5f);
				o(OneBit::SPEAKER) = bass ? 0.f : (chance(0.5f) ? rng.in(0.1f, 0.8f) : 0.f);
				break;
			}
			case M_GENDY:
				o(Gendy::POINTS) = rng.uni();
				o(Gendy::AMP) = rng.in(0.3f, 0.9f);
				o(Gendy::TIME) = rng.in(0.f, 0.7f);
				o(Gendy::LAW) = std::floor(rng.uni() * 4.999f);
				o(Gendy::LOCK) = role == R_FX || (role == R_TEXTURE && chance(0.4f)) ? rng.in(0.f, 0.9f) : 1.f;
				o(Gendy::SPEED) = held ? rng.in(0.1f, 0.6f) : rng.in(0.2f, wild ? 1.f : 0.6f);
				o(Gendy::SMOOTH) = rng.uni();
				tone *= 0.5f;
				break;
			default: {
				static constexpr int8_t kMul[6] = {1, 2, 2, 3, 4, 5};
				o(Chain::ALGO) = std::floor(rng.uni() * 7.999f);
				o(Chain::SOURCE) = std::floor(rng.uni() * 5.999f);
				o(Chain::DRIVE) = o(Chain::ALGO) == Chain::WRAP && !wild ? rng.in(0.05f, 0.45f) : rng.in(0.15f, wild ? 0.95f : 0.7f);
				o(Chain::BLEND) = rng.uni();
				o(Chain::DAMP) = rng.in(0.f, 0.7f);
				o(Chain::RATIO) = pick(kMul);
				o(Chain::OFFSET) = chance(0.5f) ? rng.in(0.1f, 0.6f) : 0.f;
				if (o(Chain::ALGO) == Chain::WRAP)
					tone *= 0.25f;  // a wrap that moves slides the pitch
				break;
			}
		}
		v[P_ENVTONE] = tone;
		v[P_SPREAD] = bass ? 0.f : rng.in(0.3f, 0.7f);
		v[P_CUTOFF] = bass ? rng.in(0.55f, 0.85f) : rng.in(held ? 0.6f : lowest, highest);
		v[P_RESO] = chance(0.4f) ? rng.in(0.05f, 0.35f) : 0.f;
		v[P_ENVAMT] = chance(0.5f) ? rng.in(0.1f, 0.4f) : 0.f;
		v[P_FATTACK] = held ? rng.in(0.3f, 0.7f) : 0.f;
		v[P_FDECAY] = rng.in(0.35f, 0.6f);
		v[P_FSUS] = held ? rng.in(0.4f, 0.9f) : rng.in(0.f, 0.4f);
		v[P_ATTACK] = held ? rng.in(0.3f, 0.6f) : (role == R_BRASS ? rng.in(0.1f, 0.3f) : 0.f);
		v[P_DECAY] = struck ? rng.in(0.55f, 0.74f) : rng.in(0.5f, 0.75f);
		v[P_SUSTAIN] = struck ? (role == R_KEYS ? rng.in(0.1f, 0.4f) : 0.f) : rng.in(0.7f, 1.f);
		v[P_RELEASE] = held ? rng.in(0.55f, 0.8f) : (bass ? rng.in(0.08f, 0.25f) : rng.in(0.25f, 0.55f));
		v[P_VIBRATO] = struck || bass || rng.uni() < 0.5f ? 0.f : rng.in(0.f, 0.35f);
		v[P_VIBDLY] = rng.in(0.2f, 0.6f);
		v[P_MOTION] = held ? rng.in(0.2f, 0.7f) : (chance(0.4f) ? rng.in(0.1f, 0.4f) : 0.f);
		if (iv(P_MODEL) == M_CHAIN && iv(own(M_CHAIN, Chain::ALGO)) == Chain::WRAP)
			v[P_MOTION] *= 0.25f;
		v[P_LFORATE] = held ? rng.in(0.1f, 0.4f) : rng.in(0.4f, 0.78f);
		v[P_CHORUS] = held && chance(0.7f) ? 1.f + std::floor(rng.uni() * 1.999f) : 0.f;
	}
	void mutate(uint32_t seed, float amount) {
		bool skip[P_COUNT] = {};
		// the level, and what would take the note away: a chord for a wave, noise for a shape,
		// the lock of the walk, the arpeggio
		for (int p : {static_cast<int>(P_LEVEL), own(M_TRACKER, Tracker::SAMPLE), own(M_TRACKER, Tracker::ARP), own(M_TRACKER, Tracker::RETRIG), own(M_RASP, Rasp::SHAPE), own(M_RASP, Rasp::INTERVAL), own(M_BUZZER, Buzzer::NOISE), own(M_ONEBIT, OneBit::CHORD), own(M_GENDY, Gendy::LOCK), own(M_FMDAC, FmDac::SSG)})
			skip[p] = true;
		canopee::mutateOwn(*this, seed, amount, skip);
	}
};

}  // namespace digital

namespace canopee {
/// The engine's Device pages: the one of the instrument that MODEL names, then FILTER, AMP,
/// MOD (as RareHost). The modulation knows them all (allPages). The clock's tempo for TRACKER's ticks.
struct DigitalHost : OwnHost<digital::Engine> {
	static constexpr int kLive = 4, kShared = digital::Engine::kPages - digital::M_COUNT;
	core::DevicePage live[digital::M_COUNT][kLive];
	core::DeviceMap maps[digital::M_COUNT];
	int sinceTick = 0;
	explicit DigitalHost(int id) : OwnHost<digital::Engine>(id) {
		for (int m = 0; m < digital::M_COUNT; m++) {
			live[m][0] = pageData[m];
			for (int k = 0; k < kShared; k++)
				live[m][1 + k] = pageData[digital::M_COUNT + k];
			maps[m].pages = live[m];
			maps[m].count = kLive;
		}
	}
	int modelNow() const { return e.iv(digital::P_MODEL); }
	int modelParam() const override { return digital::P_MODEL; }  // (Instruments.inl) each model under its own name
	int paramModel(int p) const override { return p >= digital::P_OWN && p < digital::P_CUTOFF ? (p - digital::P_OWN) / digital::kOwn : -1; }
	int presetModel(int i) const override { return factoryStep(i, digital::P_MODEL); }
	const core::DeviceMap& pages() const override { return maps[modelNow()]; }
	int pageMaps() const override { return digital::M_COUNT; }  // (lot 7)
	const core::DeviceMap& pageMap(int i) const override { return maps[i < 0 || i >= digital::M_COUNT ? 0 : i]; }
	const core::DeviceMap& allPages() const override { return map; }
	int livePage(int pg) const override { return pg <= digital::M_COUNT ? 1 : pg - digital::M_COUNT + 1; }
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
		OwnHost<digital::Engine>::process(c, p, l, r);
	}
};
inline std::unique_ptr<Host> makeDigitalHost(int id) { return std::make_unique<DigitalHost>(id); }
}  // namespace canopee
