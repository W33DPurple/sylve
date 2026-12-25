#pragma once
// (2026-11-23, lot v2 moteurs) VECTOR — CANOPEE's 26th engine, of the house:
// vector synthesis as the Prophet VS (1986) and the Wavestation made it. Four
// sources A B C D sit on the four ends of a cross (A left, B up, C right, D
// down); the point on the cross says how much of each is heard (bilinear on
// the diamond: at an end one source alone, in the middle the four at a
// quarter). Pure C++17, no Rack header (tests/test_v2_moteurs_can.cpp).
//
// THE SOUND. Each source is a single-cycle wave of a bank of sixteen (SINE ..
// CLAV, built once, band-limited by octave), its own transposition (SEMI A-D)
// and a spread of fine tuning over the four (DETUNE). The point is X Y, plus
//   the MOTION    a figure the point draws by itself: CIRCLE, EIGHT, SWING
//                 (left - right), SWEEP (A to C once at each note: the VS's
//                 vector envelope), LOOP (A B C D around the cross), RANDOM
//                 (it wanders); MOT RATE its speed, MOT DEPTH its size, SYNC
//                 FREE (one figure for all the notes) or KEY (each note its
//                 own, from its start)
//   the PRESSURE  each pad pressed pushes its own note up the cross (toward
//                 B; PRESS Y how far, negative = down toward D)
//   the STRIP     Shift + strip moves the point left - right (toward A / C),
//                 and it stays where the finger leaves it, as CANOPEE's strip
// Then a four-pole low-pass (the VS's CEM 3379: CUTOFF RESO, its envelope ENV
// AMT F ATTACK .. F RELEASE), the loudness envelope ATTACK .. RELEASE, the
// notes spread across the stereo (SPREAD). Eight voices.
//
// GEN (Host::drawOwn): a sound of the style's role drawn from scratch: the
// four waves picked for the role (airy for a pad, bright for a lead, struck
// for a pluck), the motion that suits it, the filter and the envelopes.
#include "OwnPoly.hpp"

namespace vecsyn {

using ownpoly::clamp01;
using ownpoly::clampf;

enum Param {
	P_WAVE_A, P_WAVE_B, P_WAVE_C, P_WAVE_D, P_SEMI_A, P_SEMI_B, P_SEMI_C, P_SEMI_D,
	P_X, P_Y, P_MOTION, P_MOT_RATE, P_MOT_DEPTH, P_SYNC, P_PRESS_Y, P_DETUNE,
	P_CUTOFF, P_RESO, P_ENVAMT, P_FATTACK, P_FDECAY, P_FSUSTAIN, P_FRELEASE,
	P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_SPREAD, P_TUNE, P_LEVEL,
	P_COUNT
};

constexpr int kWaves = 16;
constexpr const char* kWaveSteps = "SINE|TRI|SAW|SQUARE|PULSE|ORGAN|HOLLOW|VOX AH|VOX EE|VOX OO|BELL|GLASS|DIGI|BRASS|STRINGS|CLAV";
enum Wave { W_SINE, W_TRI, W_SAW, W_SQUARE, W_PULSE, W_ORGAN, W_HOLLOW, W_AH, W_EE, W_OO, W_BELL, W_GLASS, W_DIGI, W_BRASS, W_STRINGS, W_CLAV };
enum Motion { MO_OFF, MO_CIRCLE, MO_EIGHT, MO_SWING, MO_SWEEP, MO_LOOP, MO_RANDOM, MO_COUNT };
constexpr const char* kMotionSteps = "OFF|CIRCLE|EIGHT|SWING|SWEEP|LOOP|RANDOM";

// --- the bank -------------------------------------------------------------------------------
constexpr int kTable = 1024;
constexpr int kMips = 10;  // mip m holds the harmonics up to 512 >> m

/// The level of harmonic k (1..512) of wave w (signed).
inline float harmonic(int w, int k) {
	const float kf = static_cast<float>(k);
	auto bump = [](float k0, float c, float width) {
		float d = std::log2(k0 / c) / width;
		return std::exp(-d * d);
	};
	// The formants of a voice, read at a 220 Hz note.
	auto vowel = [&](float f1, float f2, float f3) {
		float f = 220.f * kf;
		return (1.f / kf) * (0.15f + 1.6f * bump(f, f1, 0.35f) + 1.f * bump(f, f2, 0.3f) + 0.5f * bump(f, f3, 0.25f));
	};
	switch (w) {
		case W_SINE: return k == 1 ? 1.f : 0.f;
		case W_TRI: return (k & 1) ? (((k - 1) / 2) & 1 ? -1.f : 1.f) / (kf * kf) : 0.f;
		case W_SAW: return 1.f / kf;
		case W_SQUARE: return (k & 1) ? 1.f / kf : 0.f;
		case W_PULSE: return std::sin(3.14159265f * kf * 0.25f) / kf;
		case W_ORGAN: {
			switch (k) {
				case 1: return 1.f;
				case 2: return 0.8f;
				case 3: return 0.6f;
				case 4: return 0.5f;
				case 6: return 0.35f;
				case 8: return 0.3f;
				case 10: return 0.12f;
				case 12: return 0.1f;
				default: return 0.f;
			}
		}
		case W_HOLLOW: return (k & 1) ? std::pow(kf, -1.5f) : 0.08f / (kf * kf);
		case W_AH: return vowel(800.f, 1150.f, 2900.f);
		case W_EE: return vowel(300.f, 2300.f, 3000.f);
		case W_OO: return vowel(350.f, 600.f, 2400.f);
		case W_BELL: {
			static const int kK[6] = {1, 4, 7, 11, 17, 23};
			static const float kA[6] = {1.f, 0.6f, 0.5f, 0.4f, 0.3f, 0.2f};
			for (int i = 0; i < 6; i++)
				if (kK[i] == k)
					return kA[i];
			return 0.f;
		}
		case W_GLASS: {
			static const int kK[7] = {1, 3, 5, 8, 13, 21, 34};
			static const float kA[7] = {1.f, 0.7f, 0.5f, 0.4f, 0.3f, 0.2f, 0.12f};
			for (int i = 0; i < 7; i++)
				if (kK[i] == k)
					return kA[i];
			return 0.f;
		}
		case W_DIGI: {
			if (k > 64)
				return 0.f;
			uint32_t h = static_cast<uint32_t>(k) * 2654435761u;
			h ^= h >> 15;
			float a = static_cast<float>(h & 1023u) / 1023.f;
			return ((h >> 10) & 1 ? -1.f : 1.f) * a / std::sqrt(kf);
		}
		case W_BRASS: return (1.f / kf) * (1.f + 1.8f * bump(kf, 5.f, 1.f));
		case W_STRINGS: return std::pow(kf, -1.15f) * (k % 7 == 0 ? 0.4f : 1.f);
		case W_CLAV: return std::sin(3.14159265f * kf * 0.1f) / kf * (1.f + 0.5f * bump(kf, 9.f, 0.8f));
		default: return 0.f;
	}
}

struct Bank {
	float t[kWaves][kMips][kTable + 1];
};
/// Built once, at the first engine (the UI thread that builds CANOPEE).
inline const Bank& bank() {
	static Bank b;
	static const bool built = [] {
		static float sine[kTable];
		for (int i = 0; i < kTable; i++)
			sine[i] = static_cast<float>(std::sin(6.283185307179586 * i / kTable));
		for (int w = 0; w < kWaves; w++) {
			float scale = 1.f;
			for (int m = 0; m < kMips; m++) {
				float* t = b.t[w][m];
				for (int i = 0; i < kTable; i++)
					t[i] = 0.f;
				const int top = 512 >> m;
				for (int k = 1; k <= top; k++) {
					float a = harmonic(w, k);
					if (a == 0.f)
						continue;
					for (int i = 0; i < kTable; i++)
						t[i] += a * sine[(k * i) & (kTable - 1)];
				}
				if (m == 0) {  // each wave at the same loudness: RMS 0.5 (the sine's peak 0.71)
					double s = 0.0;
					for (int i = 0; i < kTable; i++)
						s += static_cast<double>(t[i]) * t[i];
					float rms = static_cast<float>(std::sqrt(s / kTable));
					scale = rms > 1e-6f ? 0.5f / rms : 1.f;
				}
				for (int i = 0; i < kTable; i++)
					t[i] *= scale;
				t[kTable] = t[0];
			}
		}
		return true;
	}();
	(void) built;
	return b;
}

/// The mip that holds no harmonic over 0.45 of the rate for `inc` (cycles per sample).
inline int mipOf(float inc) {
	float top = 0.45f / (inc > 1e-7f ? inc : 1e-7f);  // the highest harmonic allowed
	int m = 0;
	while (m < kMips - 1 && static_cast<float>(512 >> m) > top)
		m++;
	return m;
}

constexpr int kVoices = 8;

struct Voice {
	float ph[4] = {}, inc[4] = {};
	int mip[4] = {};
	float w[4] = {0.25f, 0.25f, 0.25f, 0.25f};
	float vel = 1.f, press = 0.f, pan = 0.f;
	float motPh = 0.f, motAge = 0.f;
	float rx = 0.f, ry = 0.f, rtx = 0.f, rty = 0.f;  // RANDOM: where it is, where it goes
	float g = 0.1f;
	float vCut = 0.f, vEnv = 0.f, vLevel = 1.f;
	float vk1 = 1.8f, vk2 = 1.6f;  // (parnote) the damping of its two cells  // (corr2 onde, O15) under VEL / ENV routes
	ownpoly::Adsr amp, fil;
	ownpoly::Svf f1, f2;
	int key = -1;
};

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Wave A", 0.f, kWaves - 1.f, static_cast<float>(W_SAW), true, core::DEV_SWITCH, kWaveSteps},
		{"Wave B", 0.f, kWaves - 1.f, static_cast<float>(W_AH), true, core::DEV_SWITCH, kWaveSteps},
		{"Wave C", 0.f, kWaves - 1.f, static_cast<float>(W_GLASS), true, core::DEV_SWITCH, kWaveSteps},
		{"Wave D", 0.f, kWaves - 1.f, static_cast<float>(W_HOLLOW), true, core::DEV_SWITCH, kWaveSteps},
		{"Semi A", -24.f, 24.f, 0.f, true, core::DEV_NUMBER, nullptr},
		{"Semi B", -24.f, 24.f, 0.f, true, core::DEV_NUMBER, nullptr},
		{"Semi C", -24.f, 24.f, 12.f, true, core::DEV_NUMBER, nullptr},
		{"Semi D", -24.f, 24.f, -12.f, true, core::DEV_NUMBER, nullptr},
		{"X", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Y", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Motion", 0.f, MO_COUNT - 1.f, static_cast<float>(MO_CIRCLE), true, core::DEV_SWITCH, kMotionSteps},
		{"MotRate", 0.f, 1.f, 0.3f, false, core::DEV_DIAL, nullptr},
		{"Mot Dpth", 0.f, 1.f, 0.6f, false, core::DEV_PERCENT, nullptr},
		{"Sync", 0.f, 1.f, 0.f, true, core::DEV_SWITCH, "FREE|KEY"},
		{"Press Y", -1.f, 1.f, 0.6f, false, core::DEV_BIPOLAR, nullptr},
		{"Detune", 0.f, 1.f, 0.25f, false, core::DEV_PERCENT, nullptr},
		{"Cutoff", 0.f, 1.f, 0.62f, false, core::DEV_DIAL, nullptr},
		{"Reso", 0.f, 1.f, 0.2f, false, core::DEV_DIAL, nullptr},
		{"Env Amt", 0.f, 1.f, 0.25f, false, core::DEV_PERCENT, nullptr},  // 0..1: CANOPEE's common Env Amt reads 0 as none
		{"F Atk", 0.f, 1.f, 0.4f, false, core::DEV_DIAL, nullptr},
		{"F Decay", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"F Sustn", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"F Releas", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Attack", 0.f, 1.f, 0.35f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.8f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Spread", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int kPages = 4;
	static constexpr const char* kPageNames[kPages] = {"SOURCES", "VECTOR", "FILTER", "AMP"};
	static constexpr int kPageParams[kPages][8] = {
		{P_WAVE_A, P_WAVE_B, P_WAVE_C, P_WAVE_D, P_SEMI_A, P_SEMI_B, P_SEMI_C, P_SEMI_D},
		{P_X, P_Y, P_MOTION, P_MOT_RATE, P_MOT_DEPTH, P_SYNC, P_PRESS_Y, P_DETUNE},
		{P_CUTOFF, P_RESO, P_ENVAMT, P_FATTACK, P_FDECAY, P_FSUSTAIN, P_FRELEASE, -1},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_SPREAD, P_TUNE, P_LEVEL, -1},
	};
	static constexpr int kFirst[8] = {P_X, P_Y, P_MOTION, P_MOT_RATE, P_MOT_DEPTH, P_CUTOFF, P_RESO, P_RELEASE};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "X Y = the point  MOTION draws  pressure = up  SHIFT+strip = left-right";
	static constexpr const char* kPressWhat = "each note up the cross (PRESS Y)";
	static constexpr bool kPerVoice = true;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Vector Pad", {{P_WAVE_A, W_SAW}, {P_WAVE_B, W_AH}, {P_WAVE_C, W_GLASS}, {P_WAVE_D, W_STRINGS}, {P_MOTION, MO_CIRCLE}, {P_MOT_RATE, 0.25f}, {P_MOT_DEPTH, 0.7f}, {P_ATTACK, 0.5f}, {P_RELEASE, 0.7f}}},
		{"Glass Choir", {{P_WAVE_A, W_EE}, {P_WAVE_B, W_GLASS}, {P_WAVE_C, W_OO}, {P_WAVE_D, W_BELL}, {P_SEMI_B, 12}, {P_SEMI_D, 19}, {P_MOTION, MO_EIGHT}, {P_MOT_RATE, 0.18f}, {P_CUTOFF, 0.7f}, {P_ATTACK, 0.55f}, {P_RELEASE, 0.75f}}},
		{"VS Sweep", {{P_WAVE_A, W_DIGI}, {P_WAVE_B, W_BRASS}, {P_WAVE_C, W_SAW}, {P_WAVE_D, W_SINE}, {P_MOTION, MO_SWEEP}, {P_MOT_RATE, 0.2f}, {P_MOT_DEPTH, 1.f}, {P_SYNC, 1}, {P_CUTOFF, 0.55f}, {P_ENVAMT, 0.4f}, {P_ATTACK, 0.3f}}},
		{"Station Loop", {{P_WAVE_A, W_ORGAN}, {P_WAVE_B, W_CLAV}, {P_WAVE_C, W_AH}, {P_WAVE_D, W_DIGI}, {P_MOTION, MO_LOOP}, {P_MOT_RATE, 0.45f}, {P_MOT_DEPTH, 1.f}, {P_CUTOFF, 0.66f}, {P_ATTACK, 0.2f}, {P_RELEASE, 0.55f}}},
		{"Drift Strings", {{P_WAVE_A, W_STRINGS}, {P_WAVE_B, W_SAW}, {P_WAVE_C, W_HOLLOW}, {P_WAVE_D, W_STRINGS}, {P_SEMI_D, 12}, {P_MOTION, MO_RANDOM}, {P_MOT_RATE, 0.3f}, {P_DETUNE, 0.5f}, {P_CUTOFF, 0.58f}, {P_ATTACK, 0.5f}, {P_RELEASE, 0.65f}}},
		{"Digital Bell", {{P_WAVE_A, W_BELL}, {P_WAVE_B, W_GLASS}, {P_WAVE_C, W_DIGI}, {P_WAVE_D, W_SINE}, {P_SEMI_C, 24}, {P_MOTION, MO_SWEEP}, {P_SYNC, 1}, {P_MOT_RATE, 0.5f}, {P_CUTOFF, 0.8f}, {P_ATTACK, 0.f}, {P_DECAY, 0.55f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.55f}}},
		{"Vox Morph", {{P_WAVE_A, W_AH}, {P_WAVE_B, W_EE}, {P_WAVE_C, W_OO}, {P_WAVE_D, W_AH}, {P_SEMI_C, 0}, {P_SEMI_D, 0}, {P_MOTION, MO_SWING}, {P_MOT_RATE, 0.35f}, {P_MOT_DEPTH, 0.9f}, {P_CUTOFF, 0.72f}, {P_ATTACK, 0.4f}}},
		{"Dark Motion", {{P_WAVE_A, W_SQUARE}, {P_WAVE_B, W_HOLLOW}, {P_WAVE_C, W_TRI}, {P_WAVE_D, W_SAW}, {P_SEMI_B, -12}, {P_MOTION, MO_CIRCLE}, {P_MOT_RATE, 0.12f}, {P_CUTOFF, 0.45f}, {P_RESO, 0.45f}, {P_ENVAMT, 0.1f}, {P_ATTACK, 0.6f}, {P_RELEASE, 0.8f}}},
	};

	float v[P_COUNT] = {};
	// (corr2 onde, O15, U43) VEL / ENV routes voice by voice on Cutoff, Env Amt, Level.
	ownpoly::VoiceMod vm;
	static bool voiceParam(int p) { return p == P_CUTOFF || p == P_ENVAMT || p == P_LEVEL; }
	// (parnote) and from the sources per note, voice by voice too:
	static bool noteParam(int p) { return p >= ownpoly::VP_PITCH || p == P_TUNE || p == P_RESO || p == P_X || p == P_Y; }
	bool vmOn = false;
	float sr = 48000.f;
	Voice voice[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	ownpoly::Rng rng;
	int slowCount = 0;
	float motPh = 0.f;          // FREE: one figure for all
	float stripX = 0.f;         // Shift + strip: left - right, stays
	float bendSemi = 0.f;
	// The slow values (every 16 samples).
	float aC = 0.f, dC = 0.f, sus = 0.f, rC = 0.f, faC = 0.f, fdC = 0.f, fsus = 0.f, frC = 0.f;
	float k1 = 1.85f, k2 = 1.f, outGain = 1.f;
	float pointX = 0.f, pointY = 0.f;  // where the free figure puts the point (the display)

	Engine() {
		bank();
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
	}
	void setSampleRate(float rate) { sr = rate > 1000.f ? rate : 48000.f; }
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }

	void noteOn(int key, int velocity) {
		int i = alloc.take(key, [this](int k) { return voice[k].amp.stage == ownpoly::Adsr::OFF; });
		Voice& vo = voice[i];
		bool fresh = vo.amp.stage == ownpoly::Adsr::OFF;
		vm.start(i, velocity, !fresh);
		vo.key = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		if (fresh) {
			for (int s = 0; s < 4; s++)
				vo.ph[s] = rng.uni();
			vo.f1.reset();
			vo.f2.reset();
			vo.press = 0.f;
			vo.rx = vo.rtx = rng.bi() * 0.5f;
			vo.ry = vo.rty = rng.bi() * 0.5f;
		}
		vo.motPh = 0.f;
		vo.motAge = 0.f;
		vo.pan = ((i & 1) ? 1.f : -1.f) * (0.35f + 0.65f * static_cast<float>(i >> 1) / 3.f);
		tune(vo);
		if (vm.noteMask)
			voiceMods(i);  // (parnote) its own values from its first sample
		vo.amp.on();
		vo.fil.on();
	}
	void noteOff(int key) {
		uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i)) {
				voice[i].amp.off();
				voice[i].fil.off();
			}
	}
	void allOff() {
		for (int i = 0; i < kVoices; i++)
			if (alloc.held[i]) {
				alloc.held[i] = false;
				voice[i].amp.off();
				voice[i].fil.off();
			}
	}
	int gated() const { return alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	void strip(bool touched, float x) {
		if (touched && x >= 0.f)
			stripX = clampf(2.f * x - 1.f, -1.f, 1.f);
	}
	void tune(Voice& vo) {
		static const float kSpread[4] = {-1.f, 0.33f, -0.33f, 1.f};
		float base = static_cast<float>(vo.key - 60) + bendSemi + v[P_TUNE];
		if (vm.noteMask)  // (parnote)
			base += vm.semis(static_cast<int>(&vo - voice), P_TUNE);
		for (int s = 0; s < 4; s++) {
			float semi = base + static_cast<float>(iv(P_SEMI_A + s)) + 0.25f * clamp01(v[P_DETUNE]) * kSpread[s];
			float hz = 261.6256f * ownpoly::fastExp2(semi / 12.f);
			vo.inc[s] = clampf(hz / sr, 0.f, 0.45f);
			vo.mip[s] = mipOf(vo.inc[s]);
		}
	}
	/// The figure of MOTION at phase `ph` (0..1), `age` seconds since the note.
	void figure(int mo, float ph, float age, float rate, Voice* vo, float& x, float& y) const {
		x = y = 0.f;
		switch (mo) {
			case MO_CIRCLE:
				x = ownpoly::sin01(ph + 0.25f);
				y = ownpoly::sin01(ph);
				break;
			case MO_EIGHT:
				x = ownpoly::sin01(ph);
				y = ownpoly::sin01(2.f * ph);
				break;
			case MO_SWING: x = ownpoly::sin01(ph); break;
			case MO_SWEEP: {  // A to C once, in 1 / rate seconds, then held
				float t = clamp01(age * rate);
				x = -1.f + 2.f * t;
				y = 0.6f * ownpoly::sin01(0.5f * t);  // over the top on the way
				break;
			}
			case MO_LOOP: {  // A > B > C > D > A
				float q = (ph - std::floor(ph)) * 4.f;
				int seg = static_cast<int>(q) & 3;
				float t = q - std::floor(q);
				static const float kX[5] = {-1.f, 0.f, 1.f, 0.f, -1.f}, kY[5] = {0.f, 1.f, 0.f, -1.f, 0.f};
				x = kX[seg] + (kX[seg + 1] - kX[seg]) * t;
				y = kY[seg] + (kY[seg + 1] - kY[seg]) * t;
				break;
			}
			case MO_RANDOM:
				if (vo) {
					x = vo->rx;
					y = vo->ry;
				}
				break;
			default: break;
		}
	}
	void slow() {
		const float dt = 16.f / sr;
		aC = ownpoly::coef(seconds(v[P_ATTACK]) * 0.6f, sr);
		dC = ownpoly::coef(seconds(v[P_DECAY]), sr);
		sus = clamp01(v[P_SUSTAIN]);
		rC = ownpoly::coef(seconds(v[P_RELEASE]), sr);
		faC = ownpoly::coef(seconds(v[P_FATTACK]) * 0.6f, sr);
		fdC = ownpoly::coef(seconds(v[P_FDECAY]), sr);
		fsus = clamp01(v[P_FSUSTAIN]);
		frC = ownpoly::coef(seconds(v[P_FRELEASE]), sr);
		float reso = clamp01(v[P_RESO]);
		k1 = 1.8f - 0.6f * reso;
		k2 = 1.6f - 1.52f * reso;
		const int mo = iv(P_MOTION);
		const bool key = iv(P_SYNC) == 1 || mo == MO_SWEEP;
		const float rate = 0.02f * std::pow(250.f, clamp01(v[P_MOT_RATE]));
		const float depth = clamp01(v[P_MOT_DEPTH]);
		motPh += rate * dt;
		if (motPh >= 1.f)
			motPh -= 1.f;
		float fx, fy;
		figure(mo == MO_RANDOM ? MO_OFF : mo, motPh, 0.f, rate, nullptr, fx, fy);
		pointX = v[P_X] + stripX + depth * fx;
		pointY = v[P_Y] + depth * fy;
		vmOn = vm.count > 0;  // (corr2 onde, O15)
		if (vmOn) {
			vm.tick(dt);
			vm.amps();
		}
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.amp.stage == ownpoly::Adsr::OFF)
				continue;
			vo.motPh += rate * dt;
			if (vo.motPh >= 1.f)
				vo.motPh -= 1.f;
			vo.motAge += dt;
			if (mo == MO_RANDOM) {  // a new place now and then, glided to
				if (rng.uni() < rate * dt * 2.f) {
					vo.rtx = rng.bi();
					vo.rty = rng.bi();
				}
				float a = 1.f - std::exp(-dt * rate * 3.f);
				vo.rx += (vo.rtx - vo.rx) * a;
				vo.ry += (vo.rty - vo.ry) * a;
			}
			float x, y;
			if (key || mo == MO_RANDOM)
				figure(mo, vo.motPh, vo.motAge, rate, &vo, x, y);
			else {
				x = fx;
				y = fy;
			}
			float px = v[P_X] + stripX + depth * x;
			float py = v[P_Y] + depth * y + v[P_PRESS_Y] * vo.press;
			if (vm.noteMask) {  // (parnote)
				px += vm.offset(i, P_X);
				py += vm.offset(i, P_Y);
			}
			// The diamond to a square: A (-1, 0) u=0 v=0, B (0, 1) u=1 v=0, C (1, 0) u=v=1, D (0, -1) u=0 v=1.
			float u = clamp01(0.5f * (1.f + px + py)), w = clamp01(0.5f * (1.f + px - py));
			vo.w[0] = (1.f - u) * (1.f - w);
			vo.w[1] = u * (1.f - w);
			vo.w[2] = u * w;
			vo.w[3] = (1.f - u) * w;
			tune(vo);
		}
		// Each wave's RMS is 0.5: the triad near the house's -22 dB (tests).
		outGain = 2.4f * clamp01(v[P_LEVEL]);
		// (corr2 onde, O15) VEL / ENV routes: each voice its Cutoff, Env Amt and Level.
		if (vmOn)
			for (int i = 0; i < kVoices; i++)
				voiceMods(i);
	}
	void voiceMods(int i) {
		Voice& vo = voice[i];
		const float lv = clamp01(v[P_LEVEL]);
		vo.vCut = clamp01(v[P_CUTOFF] + vm.offset(i, P_CUTOFF));
		vo.vEnv = clamp01(v[P_ENVAMT] + vm.offset(i, P_ENVAMT));
		vo.vLevel = lv > 1e-4f ? clamp01(lv + vm.offset(i, P_LEVEL)) / lv : 1.f;
		const float reso = vm.on(P_RESO) ? clamp01(v[P_RESO] + vm.offset(i, P_RESO)) : clamp01(v[P_RESO]);  // (parnote)
		vo.vk1 = 1.8f - 0.6f * reso;
		vo.vk2 = 1.6f - 1.52f * reso;
	}
	/// The voices, one sample (VM: under VEL / ENV routes, corr2 onde O15).
	template <bool VM>
	void voices(const canopee::Pressure& p, float& sl, float& sr2) {
		const Bank& b = bank();
		const float cut = clamp01(v[P_CUTOFF]), env = clamp01(v[P_ENVAMT]), spread = clamp01(v[P_SPREAD]);
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.amp.stage == ownpoly::Adsr::OFF)
				continue;
			float pt = vo.key >= 0 && vo.key < 128 ? p.note[vo.key] : 0.f;
			vo.press += 0.002f * (pt - vo.press);
			float a = vo.amp.next(aC, dC, sus, rC);
			if (vo.amp.stage == ownpoly::Adsr::OFF) {
				alloc.held[i] = false;
				continue;
			}
			float fe = vo.fil.next(faC, fdC, fsus, frC);
			float x = 0.f;
			for (int s = 0; s < 4; s++) {
				vo.ph[s] += vo.inc[s];
				if (vo.ph[s] >= 1.f)
					vo.ph[s] -= 1.f;
				const float* t = b.t[iv(P_WAVE_A + s)][vo.mip[s]];
				float q = vo.ph[s] * kTable;
				int n = static_cast<int>(q);
				float fr = q - static_cast<float>(n);
				x += vo.w[s] * (t[n] + (t[n + 1] - t[n]) * fr);
			}
			if ((slowCount & 3) == 0) {
				float oct;
				if constexpr (VM)  // (corr2 onde, O15) the voice's own Cutoff and Env Amt
					oct = 10.f * vo.vCut + 6.f * vo.vEnv * fe + 1.f * (vo.vel - 0.6f) + 0.5f * static_cast<float>(vo.key - 60) / 12.f;
				else
					oct = 10.f * cut + 6.f * env * fe + 1.f * (vo.vel - 0.6f) + 0.5f * static_cast<float>(vo.key - 60) / 12.f;
				vo.g = ownpoly::prewarp(16.f * ownpoly::fastExp2(oct), sr);
			}
			vo.f1.step(ownpoly::fastTanh(0.8f * x) * 1.25f, vo.g, VM ? vo.vk1 : k1);
			vo.f2.step(vo.f1.lp, vo.g, VM ? vo.vk2 : k2);
			float y = vo.f2.lp * a * (0.55f + 0.45f * vo.vel);
			if constexpr (VM)
				y *= vm.ampOn ? vo.vLevel * vm.amp(i) : vo.vLevel;
			float pan = VM ? vm.pan(i, spread * vo.pan) : spread * vo.pan;
			sl += y * (1.f - pan);
			sr2 += y * (1.f + pan);
		}
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		if (--slowCount <= 0) {
			slowCount = 16;
			slow();
		}
		float sl = 0.f, sr2 = 0.f;
		if (vmOn)  // (corr2 onde, O15) VEL / ENV routes: each voice its own values
			voices<true>(p, sl, sr2);
		else  // the voices of before, to the bit
			voices<false>(p, sl, sr2);
		l = outGain * sl;
		r = outGain * sr2;
		l = std::isfinite(l) ? 10.f * ownpoly::fastTanh(l * 0.1f) : 0.f;
		r = std::isfinite(r) ? 10.f * ownpoly::fastTanh(r * 0.1f) : 0.f;
	}
	bool valueText(int id, char* out, size_t size) const {
		if (id == P_X || id == P_Y) {
			std::snprintf(out, size, "%+.2f", static_cast<double>(v[id]));
			return true;
		}
		if (id == P_MOT_RATE) {
			float hz = 0.02f * std::pow(250.f, clamp01(v[id]));
			std::snprintf(out, size, hz < 1.f ? "%.2fHz" : "%.1fHz", static_cast<double>(hz));
			return true;
		}
		if (id == P_TUNE) {
			std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f)));
			return true;
		}
		return false;
	}

	// --- GEN and MUTATE ------------------------------------------------------------------
	void gen(uint32_t seed, int role) {
		rng.s = seed * 2654435761u + 0x7F4A7C15u;
		if (!rng.s)
			rng.s = 1;
		auto pick = [&](const int* w, int n) { return static_cast<float>(w[rng.next() % static_cast<uint32_t>(n)]); };
		static const int kAir[] = {W_SAW, W_AH, W_EE, W_OO, W_GLASS, W_STRINGS, W_HOLLOW, W_SINE, W_TRI};
		static const int kBright[] = {W_SAW, W_SQUARE, W_PULSE, W_DIGI, W_BRASS, W_CLAV};
		static const int kStruck[] = {W_BELL, W_GLASS, W_CLAV, W_DIGI, W_SINE, W_ORGAN};
		static const int kAll[] = {W_SINE, W_TRI, W_SAW, W_SQUARE, W_PULSE, W_ORGAN, W_HOLLOW, W_AH, W_EE, W_OO, W_BELL, W_GLASS, W_DIGI, W_BRASS, W_STRINGS, W_CLAV};
		const int* set = kAll;
		int n = 16;
		switch (role) {
			case ownpoly::R_PAD:
			case ownpoly::R_STRINGS: set = kAir; n = 9; break;
			case ownpoly::R_LEAD:
			case ownpoly::R_BRASS:
			case ownpoly::R_BASS: set = kBright; n = 6; break;
			case ownpoly::R_PLUCK:
			case ownpoly::R_BELL:
			case ownpoly::R_KEYS: set = kStruck; n = 6; break;
			default: break;
		}
		for (int s = 0; s < 4; s++)
			v[P_WAVE_A + s] = pick(set, n);
		static const int kSemis[] = {0, 0, 0, 12, -12, 7, 19, 24, 5};
		for (int s = 1; s < 4; s++)
			v[P_SEMI_A + s] = static_cast<float>(kSemis[rng.next() % 9u]);
		v[P_SEMI_A] = 0.f;
		v[P_DETUNE] = rng.in(0.05f, 0.5f);
		v[P_X] = rng.in(-0.4f, 0.4f);
		v[P_Y] = rng.in(-0.4f, 0.4f);
		v[P_SPREAD] = rng.in(0.3f, 0.8f);
		v[P_RESO] = rng.in(0.f, 0.45f);
		bool held = role == ownpoly::R_PAD || role == ownpoly::R_STRINGS || role == ownpoly::R_TEXTURE;
		bool struck = role == ownpoly::R_PLUCK || role == ownpoly::R_BELL || role == ownpoly::R_KEYS;
		if (held) {
			static const int kMo[] = {MO_CIRCLE, MO_EIGHT, MO_RANDOM, MO_LOOP, MO_SWING};
			v[P_MOTION] = static_cast<float>(kMo[rng.next() % 5u]);
			v[P_MOT_RATE] = rng.in(0.08f, 0.4f);
			v[P_MOT_DEPTH] = rng.in(0.5f, 1.f);
			v[P_SYNC] = 0.f;
			v[P_ATTACK] = rng.in(0.4f, 0.7f);
			v[P_SUSTAIN] = rng.in(0.7f, 1.f);
			v[P_RELEASE] = rng.in(0.55f, 0.85f);
			v[P_CUTOFF] = rng.in(0.5f, 0.75f);
			v[P_ENVAMT] = rng.in(0.f, 0.3f);
			v[P_FATTACK] = rng.in(0.4f, 0.8f);
		}
		else if (struck) {
			v[P_MOTION] = static_cast<float>(rng.uni() < 0.6f ? MO_SWEEP : MO_CIRCLE);
			v[P_SYNC] = 1.f;
			v[P_MOT_RATE] = rng.in(0.3f, 0.6f);
			v[P_MOT_DEPTH] = rng.in(0.6f, 1.f);
			v[P_ATTACK] = rng.in(0.f, 0.08f);
			v[P_DECAY] = rng.in(0.4f, 0.65f);
			v[P_SUSTAIN] = rng.in(0.f, 0.3f);
			v[P_RELEASE] = rng.in(0.35f, 0.6f);
			v[P_CUTOFF] = rng.in(0.5f, 0.8f);
			v[P_ENVAMT] = rng.in(0.2f, 0.5f);
			v[P_FATTACK] = rng.in(0.f, 0.1f);
			v[P_FDECAY] = rng.in(0.35f, 0.6f);
			v[P_FSUSTAIN] = rng.in(0.f, 0.3f);
		}
		else {  // lead, brass, bass, fx
			static const int kMo[] = {MO_SWEEP, MO_SWING, MO_CIRCLE};
			v[P_MOTION] = static_cast<float>(kMo[rng.next() % 3u]);
			v[P_SYNC] = 1.f;
			v[P_MOT_RATE] = rng.in(0.25f, 0.55f);
			v[P_MOT_DEPTH] = rng.in(0.3f, 0.9f);
			v[P_ATTACK] = rng.in(0.05f, role == ownpoly::R_BRASS ? 0.4f : 0.2f);
			v[P_SUSTAIN] = rng.in(0.6f, 1.f);
			v[P_RELEASE] = rng.in(0.3f, 0.55f);
			v[P_CUTOFF] = rng.in(0.45f, 0.7f);
			v[P_ENVAMT] = rng.in(0.25f, 0.6f);
			v[P_FATTACK] = role == ownpoly::R_BRASS ? rng.in(0.35f, 0.55f) : rng.in(0.f, 0.3f);
			v[P_FDECAY] = rng.in(0.4f, 0.7f);
		}
	}
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace vecsyn

namespace canopee {
inline std::unique_ptr<Host> makeVectorHost(int id) { return std::make_unique<OwnHost<vecsyn::Engine>>(id); }
}  // namespace canopee
