#pragma once
// (2026-12-24, lot 2412 moteurs) CANOPEE's TX81Z: the four operators and the
// eight waves of the Yamaha TX81Z (core/Fm4op.hpp: the sources), eight notes at a
// time as the instrument. Where the DX7 of the house has sines and six
// operators, this one has fewer operators and rougher waves: dry keys, short
// bells, the basses of the raves. Pure C++17, no Rack header, no preset copied.
//
//   FM     ALGO, INDEX (all the modulators together), FEEDBK (operator 1 into
//          itself), ENV>IDX, RATIO 1-3 (operator 4 is on the note), DETUNE
//   WAVES  the wave of each operator, the level of operators 1 to 3, SPREAD
//   MOD    the modulators' envelope, the velocity and the pressure on the index,
//          the vibrato
//   AMP    the carriers' envelope, TUNE, LEVEL
// The instrument has an envelope for each operator: here one for the modulators, one
// for the carriers (this simplification, every range and the sounds below: est.).
#include "../../core/Fm4op.hpp"
#include "OwnPoly.hpp"

namespace tx81z {

using ownpoly::clamp01;
using ownpoly::clampf;

enum Param {
	P_ALGO, P_INDEX, P_FEEDBACK, P_ENVIDX, P_RATIO1, P_RATIO2, P_RATIO3, P_DETUNE,
	P_WAVE1, P_WAVE2, P_WAVE3, P_WAVE4, P_LEVEL1, P_LEVEL2, P_LEVEL3, P_SPREAD,
	P_MATTACK, P_MDECAY, P_MSUSTAIN, P_VELIDX, P_PRESS, P_LFORATE, P_VIBRATO,
	P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_TUNE, P_LEVEL,
	P_COUNT
};
constexpr int kVoices = 8;

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr const char* kRatioSteps = "0.5|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15";
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Algo", 0.f, 7.f, 4.f, true, core::DEV_SWITCH, core::fm4::kAlgoSteps},
		{"Index", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Feedbk", 0.f, 1.f, 0.2f, false, core::DEV_PERCENT, nullptr},
		{"Env>Idx", 0.f, 1.f, 0.6f, false, core::DEV_PERCENT, nullptr},
		{"Ratio 1", 0.f, 15.f, 1.f, true, core::DEV_SWITCH, kRatioSteps},
		{"Ratio 2", 0.f, 15.f, 1.f, true, core::DEV_SWITCH, kRatioSteps},
		{"Ratio 3", 0.f, 15.f, 2.f, true, core::DEV_SWITCH, kRatioSteps},
		{"Detune", 0.f, 1.f, 0.2f, false, core::DEV_DIAL, nullptr},
		{"Wave 1", 0.f, 7.f, 0.f, true, core::DEV_SWITCH, core::fm4::kWaveSteps},
		{"Wave 2", 0.f, 7.f, 0.f, true, core::DEV_SWITCH, core::fm4::kWaveSteps},
		{"Wave 3", 0.f, 7.f, 0.f, true, core::DEV_SWITCH, core::fm4::kWaveSteps},
		{"Wave 4", 0.f, 7.f, 0.f, true, core::DEV_SWITCH, core::fm4::kWaveSteps},
		{"Level 1", 0.f, 1.f, 0.8f, false, core::DEV_PERCENT, nullptr},
		{"Level 2", 0.f, 1.f, 0.8f, false, core::DEV_PERCENT, nullptr},
		{"Level 3", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
		{"Spread", 0.f, 1.f, 0.4f, false, core::DEV_PERCENT, nullptr},
		{"M Attack", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"M Decay", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"M Sus", 0.f, 1.f, 0.25f, false, core::DEV_DIAL, nullptr},
		{"Vel>Idx", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Press", 0.f, 1.f, 0.4f, false, core::DEV_PERCENT, nullptr},
		{"LFO Rate", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Vibrato", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Attack", 0.f, 1.f, 0.05f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int kPages = 4;
	static constexpr const char* kPageNames[kPages] = {"FM", "WAVES", "MOD", "AMP"};
	static constexpr int kPageParams[kPages][8] = {
		{P_ALGO, P_INDEX, P_FEEDBACK, P_ENVIDX, P_RATIO1, P_RATIO2, P_RATIO3, P_DETUNE},
		{P_WAVE1, P_WAVE2, P_WAVE3, P_WAVE4, P_LEVEL1, P_LEVEL2, P_LEVEL3, P_SPREAD},
		{P_MATTACK, P_MDECAY, P_MSUSTAIN, P_VELIDX, P_PRESS, P_LFORATE, P_VIBRATO, -1},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_TUNE, P_LEVEL, -1, -1},
	};
	static constexpr int kFirst[8] = {P_ALGO, P_INDEX, P_FEEDBACK, P_ENVIDX, P_RATIO1, P_RATIO3, P_WAVE1, P_WAVE4};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "ALGO the wiring  INDEX the bite  WAVE 1 / 4 its grain";
	static constexpr const char* kPressWhat = "each key: its index (PRESS)";
	static constexpr bool kPerVoice = true;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {  // ours: no sound of the instrument is copied
		{"Rave Bass", {{P_ALGO, 2.f}, {P_INDEX, 0.62f}, {P_FEEDBACK, 0.5f}, {P_ENVIDX, 0.75f}, {P_WAVE1, 2.f}, {P_RATIO3, 1.f}, {P_MDECAY, 0.35f}, {P_MSUSTAIN, 0.2f}, {P_ATTACK, 0.f}, {P_DECAY, 0.5f}, {P_SUSTAIN, 0.6f}, {P_RELEASE, 0.25f}, {P_SPREAD, 0.1f}}},
		{"Dry Keys", {{P_ALGO, 4.f}, {P_INDEX, 0.42f}, {P_RATIO1, 1.f}, {P_RATIO3, 14.f}, {P_LEVEL3, 0.45f}, {P_MDECAY, 0.4f}, {P_MSUSTAIN, 0.1f}, {P_ATTACK, 0.f}, {P_DECAY, 0.65f}, {P_SUSTAIN, 0.15f}, {P_RELEASE, 0.35f}}},
		{"Short Bell", {{P_ALGO, 4.f}, {P_INDEX, 0.5f}, {P_RATIO1, 4.f}, {P_RATIO3, 7.f}, {P_FEEDBACK, 0.f}, {P_WAVE3, 4.f}, {P_MDECAY, 0.55f}, {P_MSUSTAIN, 0.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.62f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.55f}}},
		{"Half Organ", {{P_ALGO, 7.f}, {P_WAVE1, 2.f}, {P_WAVE2, 4.f}, {P_WAVE4, 1.f}, {P_RATIO1, 0.f}, {P_RATIO2, 2.f}, {P_RATIO3, 3.f}, {P_ENVIDX, 0.f}, {P_ATTACK, 0.02f}, {P_SUSTAIN, 1.f}, {P_RELEASE, 0.2f}, {P_VIBRATO, 0.15f}}},
		{"Brass Four", {{P_ALGO, 1.f}, {P_INDEX, 0.42f}, {P_FEEDBACK, 0.45f}, {P_RATIO3, 1.f}, {P_ENVIDX, 0.8f}, {P_MATTACK, 0.35f}, {P_MSUSTAIN, 0.6f}, {P_ATTACK, 0.25f}, {P_SUSTAIN, 0.9f}, {P_RELEASE, 0.35f}}},
		{"House Stab", {{P_ALGO, 3.f}, {P_INDEX, 0.55f}, {P_WAVE4, 1.f}, {P_WAVE2, 6.f}, {P_MDECAY, 0.35f}, {P_MSUSTAIN, 0.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.45f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.35f}}},
		{"Glass Pad", {{P_ALGO, 5.f}, {P_INDEX, 0.3f}, {P_RATIO1, 3.f}, {P_RATIO2, 2.f}, {P_RATIO3, 5.f}, {P_LEVEL3, 0.3f}, {P_DETUNE, 0.5f}, {P_MATTACK, 0.6f}, {P_MSUSTAIN, 0.7f}, {P_ATTACK, 0.6f}, {P_SUSTAIN, 0.9f}, {P_RELEASE, 0.7f}, {P_SPREAD, 0.8f}, {P_VIBRATO, 0.1f}}},
		{"Dark Zap", {{P_ALGO, 0.f}, {P_INDEX, 0.7f}, {P_FEEDBACK, 0.7f}, {P_WAVE1, 6.f}, {P_WAVE3, 5.f}, {P_RATIO1, 5.f}, {P_RATIO3, 3.f}, {P_ENVIDX, 1.f}, {P_MDECAY, 0.3f}, {P_MSUSTAIN, 0.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.4f}, {P_SUSTAIN, 0.2f}, {P_RELEASE, 0.25f}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	struct Voice {
		int key = -1;
		float vel = 1.f, inc = 0.005f, press = 0.f, pan = 0.f;
		ownpoly::Adsr env, menv;
		core::fm4::Voice op;
		float dcX = 0.f, dcY = 0.f, gl = 0.7f, gr = 0.7f, idx = 0.f;
		bool fresh = true;
	} voice[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	ownpoly::Rng rng;
	ownpoly::VoiceMod vm;  // VEL / ENV of CANOPEE's MOD voice by voice, on INDEX and LEVEL
	static bool voiceParam(int p) { return p == P_INDEX || p == P_LEVEL; }
	// (parnote)
	static bool noteParam(int p) { return p >= ownpoly::VP_PITCH || p == P_TUNE || p == P_FEEDBACK || p == P_ENVIDX || (p >= P_LEVEL1 && p < P_LEVEL1 + 3); }
	bool vmOn = false;
	int slowCount = 0, turn = 0;
	float bendSemi = 0.f, stripIdx = 0.f, lfo = 0.f;
	float aC = 0.f, dC = 0.f, rC = 0.f, sus = 0.f, maC = 0.f, mdC = 0.f, msus = 0.f, dcC = 0.f, outGain = 1.f;
	float ratio[4] = {1.f, 1.f, 1.f, 1.f}, level[4] = {1.f, 1.f, 1.f, 1.f};
	int w[4] = {}, algo = 4;

	Engine() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		slowCount = 0;
	}
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	static float lfoHz(float x) { return 0.2f * std::pow(60.f, clamp01(x)); }
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	float incOf(int key, int i) const {
		const float vib = 0.5f * clamp01(v[P_VIBRATO]) * ownpoly::sin01(lfo);
		float semi = static_cast<float>(key - 60) + bendSemi + v[P_TUNE] + vib;
		if (vm.noteMask)  // (parnote)
			semi += vm.semis(i, P_TUNE);
		return 261.6256f * ownpoly::fastExp2(semi / 12.f) / sr;
	}
	void noteOn(int key, int velocity) {
		const int i = alloc.take(key, [this](int x) { return voice[x].env.stage == ownpoly::Adsr::OFF; });
		Voice& vo = voice[i];
		vm.start(i, velocity, vo.env.stage != ownpoly::Adsr::OFF);
		if (vo.env.stage == ownpoly::Adsr::OFF) {  // at rest: the operators from the top, as the chip at a key
			vo.op.start();
			vo.press = vo.dcX = vo.dcY = 0.f;
			vo.fresh = true;
		}
		vo.key = key;
		vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		turn = (turn + 1) & 3;
		static constexpr float kPan[4] = {-0.7f, 0.7f, -0.25f, 0.25f};
		vo.pan = kPan[turn];
		vo.inc = incOf(key, i);
		vo.env.on();
		vo.menv.on();
	}
	void noteOff(int key) {
		const uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i))
				voice[i].env.off();
	}
	void allOff() {
		for (int i = 0; i < kVoices; i++)
			if (alloc.held[i]) {
				alloc.held[i] = false;
				voice[i].env.off();
			}
	}
	int gated() const { return alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	/// Shift + strip: the index, and it stays.
	void strip(bool, float x) {
		if (x >= 0.f)
			stripIdx = 0.8f * (clamp01(x) - 0.5f);
	}
	void slow() {
		aC = ownpoly::coef(seconds(v[P_ATTACK]) * 0.6f, sr);
		dC = ownpoly::coef(seconds(v[P_DECAY]), sr);
		rC = ownpoly::coef(seconds(v[P_RELEASE]) * 0.5f, sr);
		sus = clamp01(v[P_SUSTAIN]);
		maC = ownpoly::coef(seconds(v[P_MATTACK]) * 0.6f, sr);
		mdC = ownpoly::coef(seconds(v[P_MDECAY]), sr);
		msus = clamp01(v[P_MSUSTAIN]);
		dcC = 1.f - 6.2831853f * 8.f / sr;
		outGain = 2.05f * clamp01(v[P_LEVEL]);
		algo = iv(P_ALGO);
		const float det = 0.006f * v[P_DETUNE] * v[P_DETUNE];  // to 10 cents
		ratio[0] = core::fm4::ratioOf(iv(P_RATIO1)) * (1.f - 0.5f * det);
		ratio[1] = core::fm4::ratioOf(iv(P_RATIO2)) * (1.f + det);
		ratio[2] = core::fm4::ratioOf(iv(P_RATIO3)) * (1.f - det);
		ratio[3] = 1.f;
		for (int i = 0; i < 4; i++) {
			w[i] = iv(P_WAVE1 + i);
			level[i] = i < 3 ? clamp01(v[P_LEVEL1 + i]) : 1.f;
		}
		lfo += lfoHz(v[P_LFORATE]) * 16.f / sr;
		lfo -= std::floor(lfo);
		const float spread = clamp01(v[P_SPREAD]);
		vm.tick(16.f / sr);
		vmOn = vm.count > 0;
		if (vmOn)
			vm.amps();
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.env.stage != ownpoly::Adsr::OFF && vo.key >= 0) {
				vo.inc = incOf(vo.key, i);
				if (vmOn) {  // (parnote)
					const float pan = vm.pan(i, spread * vo.pan);
					vo.gl = std::sqrt(0.5f * (1.f - pan));
					vo.gr = std::sqrt(0.5f * (1.f + pan));
				}
				else {  // the lines of before, to the bit
					vo.gl = std::sqrt(0.5f * (1.f - spread * vo.pan));
					vo.gr = std::sqrt(0.5f * (1.f + spread * vo.pan));
				}
			}
		}
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		if (--slowCount <= 0) {
			slowCount = 16;
			slow();
		}
		float sl = 0.f, sR = 0.f;
		const float envIdx = clamp01(v[P_ENVIDX]), velIdx = clamp01(v[P_VELIDX]), base = clamp01(v[P_INDEX] + stripIdx), fb = clamp01(v[P_FEEDBACK]);
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (vo.env.stage == ownpoly::Adsr::OFF)
				continue;
			const float a = vo.env.next(aC, dC, sus, rC), m = vo.menv.next(maC, mdC, msus, rC);
			if (vo.env.stage == ownpoly::Adsr::OFF) {
				alloc.held[i] = false;
				vo.menv.reset();
				continue;
			}
			const float pt = vo.key >= 0 && vo.key < 128 ? p.note[vo.key] : 0.f;
			vo.press += 0.002f * (pt - vo.press);
			float ix = vmOn && vm.on(P_INDEX) ? clamp01(base + vm.offset(i, P_INDEX)) : base;
			if (vm.noteMask) {  // (parnote)
				const float eI = clamp01(envIdx + vm.offset(i, P_ENVIDX));
				ix = ix * (1.f - eI + eI * m) * (1.f - velIdx + velIdx * vo.vel) + 0.5f * clamp01(v[P_PRESS]) * vo.press;
			}
			else
				ix = ix * (1.f - envIdx + envIdx * m) * (1.f - velIdx + velIdx * vo.vel) + 0.5f * clamp01(v[P_PRESS]) * vo.press;
			ix = ix > 1.2f ? 1.2f : ix;
			ix = vo.fresh ? ix : vo.idx + 0.02f * (ix - vo.idx);
			vo.fresh = false;
			vo.idx = ix;
			float inc[4], lv[4], top = 1.f;
			for (int k = 0; k < 4; k++) {
				inc[k] = clampf(vo.inc * ratio[k], 0.f, 0.45f);
				if (!core::fm4::Voice::carrier(algo, k) && ratio[k] > top)
					top = ratio[k];
			}
			// up high the index falls: its sidebands stay under the rate (est.)
			const float d = ix * ix * clampf(0.09f / (vo.inc * top + 1e-6f), 0.05f, 1.f);
			float fbV = fb;
			for (int k = 0; k < 4; k++)
				lv[k] = core::fm4::Voice::carrier(algo, k) ? level[k] : level[k] * level[k] * d * 1.6f;
			if (vm.noteMask) {  // (parnote) its operators, its feedback
				for (int k = 0; k < 3; k++) {
					const float own = clamp01(level[k] + vm.offset(i, P_LEVEL1 + k));
					lv[k] = core::fm4::Voice::carrier(algo, k) ? own : own * own * d * 1.6f;
				}
				fbV = clamp01(fb + vm.offset(i, P_FEEDBACK));
			}
			const float x = vo.op.process(algo, inc, lv, w, fbV);
			vo.dcY = x - vo.dcX + dcC * vo.dcY;
			vo.dcX = x;
			float g = a * (0.45f + 0.55f * vo.vel);
			if (vmOn && vm.on(P_LEVEL)) {
				const float lz = clamp01(v[P_LEVEL]);
				g *= lz > 1e-4f ? clamp01(lz + vm.offset(i, P_LEVEL)) / lz : 0.f;
			}
			if (vm.ampOn && vmOn)
				g *= vm.amp(i);  // (parnote)
			sl += vo.dcY * g * vo.gl;
			sR += vo.dcY * g * vo.gr;
		}
		l = sl * outGain;
		r = sR * outGain;
		l = std::isfinite(l) ? 10.f * ownpoly::fastTanh(l * 0.1f) : 0.f;
		r = std::isfinite(r) ? 10.f * ownpoly::fastTanh(r * 0.1f) : 0.f;
	}
	bool valueText(int id, char* out, size_t size) const {
		switch (id) {
			case P_TUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			case P_LFORATE: std::snprintf(out, size, "%.1fHz", static_cast<double>(lfoHz(v[id]))); return true;
			case P_ATTACK: case P_DECAY: case P_RELEASE: case P_MATTACK: case P_MDECAY: {
				const float s = seconds(v[id]);
				std::snprintf(out, size, s < 1.f ? "%.0fms" : "%.1fs", static_cast<double>(s < 1.f ? s * 1000.f : s));
				return true;
			}
			default: return false;
		}
	}

	// --- GEN and MUTATE ------------------------------------------------------------------
	void gen(uint32_t seed, int role) {
		rng.s = seed * 2654435761u + 0x81A2B3Cu;
		if (!rng.s)
			rng.s = 1;
		auto pick = [this](const int* a, int n) { return static_cast<float>(a[static_cast<int>(rng.uni() * static_cast<float>(n) * 0.9999f)]); };
		static constexpr int kAlgos[8] = {4, 4, 0, 1, 2, 3, 5, 6}, kLow[8] = {1, 1, 1, 0, 2, 2, 3, 1}, kBell[8] = {3, 4, 5, 7, 7, 9, 11, 14};
		v[P_ALGO] = pick(kAlgos, 8);
		v[P_RATIO1] = pick(kLow, 8);
		v[P_RATIO2] = rng.uni() < 0.75f ? 1.f : 2.f;
		v[P_RATIO3] = pick(kLow, 8);
		for (int k = 0; k < 4; k++)
			v[P_WAVE1 + k] = rng.uni() < 0.45f ? 0.f : static_cast<float>(static_cast<int>(rng.uni() * 7.999f));
		v[P_INDEX] = rng.in(0.35f, 0.65f);
		v[P_FEEDBACK] = rng.in(0.f, 0.5f);
		v[P_LEVEL1] = rng.in(0.6f, 0.9f);
		v[P_LEVEL2] = rng.in(0.6f, 0.9f);
		v[P_LEVEL3] = rng.in(0.4f, 0.8f);
		v[P_DETUNE] = rng.in(0.1f, 0.5f);
		v[P_SPREAD] = rng.in(0.2f, 0.7f);
		v[P_VELIDX] = rng.in(0.3f, 0.7f);
		v[P_PRESS] = rng.in(0.3f, 0.6f);
		v[P_LFORATE] = rng.in(0.4f, 0.65f);
		switch (role) {
			case ownpoly::R_BASS:
				v[P_ENVIDX] = rng.in(0.5f, 0.9f);
				v[P_MDECAY] = rng.in(0.25f, 0.45f);
				v[P_MSUSTAIN] = rng.in(0.f, 0.4f);
				v[P_ATTACK] = 0.f;
				v[P_DECAY] = rng.in(0.4f, 0.6f);
				v[P_SUSTAIN] = rng.in(0.4f, 0.8f);
				v[P_RELEASE] = rng.in(0.15f, 0.3f);
				v[P_SPREAD] = 0.f;
				break;
			case ownpoly::R_BELL:
				v[P_RATIO1] = pick(kBell, 8);
				v[P_RATIO3] = pick(kBell, 8);
				v[P_INDEX] = rng.in(0.3f, 0.55f);
				v[P_FEEDBACK] = rng.in(0.f, 0.15f);
				[[fallthrough]];
			case ownpoly::R_KEYS:
			case ownpoly::R_PLUCK:
				v[P_ENVIDX] = rng.in(0.5f, 0.95f);
				v[P_MDECAY] = rng.in(0.3f, 0.55f);
				v[P_MSUSTAIN] = rng.in(0.f, 0.2f);
				v[P_ATTACK] = 0.f;
				v[P_DECAY] = rng.in(0.5f, 0.7f);
				v[P_SUSTAIN] = role == ownpoly::R_KEYS ? rng.in(0.1f, 0.4f) : 0.f;
				v[P_RELEASE] = rng.in(0.35f, 0.55f);
				break;
			case ownpoly::R_LEAD:
			case ownpoly::R_BRASS:
				v[P_ENVIDX] = rng.in(0.3f, 0.7f);
				v[P_MATTACK] = role == ownpoly::R_BRASS ? rng.in(0.2f, 0.4f) : 0.f;
				v[P_MSUSTAIN] = rng.in(0.4f, 0.8f);
				v[P_ATTACK] = role == ownpoly::R_BRASS ? rng.in(0.15f, 0.3f) : rng.in(0.f, 0.1f);
				v[P_SUSTAIN] = rng.in(0.7f, 1.f);
				v[P_RELEASE] = rng.in(0.3f, 0.45f);
				v[P_VIBRATO] = rng.in(0.f, 0.3f);
				break;
			case ownpoly::R_FX:
			case ownpoly::R_TEXTURE:
				v[P_RATIO1] = pick(kBell, 8);
				v[P_FEEDBACK] = rng.in(0.4f, 0.9f);
				v[P_MATTACK] = rng.in(0.3f, 0.7f);
				v[P_MDECAY] = rng.in(0.5f, 0.8f);
				v[P_MSUSTAIN] = rng.in(0.2f, 0.7f);
				v[P_ATTACK] = rng.in(0.2f, 0.6f);
				v[P_SUSTAIN] = rng.in(0.6f, 1.f);
				v[P_RELEASE] = rng.in(0.5f, 0.75f);
				break;
			default:  // pad, strings
				v[P_INDEX] = rng.in(0.25f, 0.45f);
				v[P_FEEDBACK] = rng.in(0.f, 0.3f);
				v[P_ENVIDX] = rng.in(0.3f, 0.7f);
				v[P_MATTACK] = rng.in(0.4f, 0.75f);
				v[P_MDECAY] = rng.in(0.6f, 0.8f);
				v[P_MSUSTAIN] = rng.in(0.5f, 0.9f);
				v[P_DETUNE] = rng.in(0.4f, 0.8f);
				v[P_SPREAD] = rng.in(0.5f, 0.9f);
				v[P_ATTACK] = rng.in(0.4f, 0.7f);
				v[P_SUSTAIN] = rng.in(0.8f, 1.f);
				v[P_RELEASE] = rng.in(0.55f, 0.8f);
				v[P_VIBRATO] = rng.in(0.f, 0.2f);
				break;
		}
	}
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace tx81z

namespace canopee {
inline std::unique_ptr<Host> makeTx81zHost(int id) { return std::make_unique<OwnHost<tx81z::Engine>>(id); }
}  // namespace canopee
