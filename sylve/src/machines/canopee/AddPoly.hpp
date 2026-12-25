#pragma once
// (2026-11-23, lot v2 moteurs) ADDITIVE — CANOPEE's 27th engine, of the house:
// additive synthesis played in chords, as the Kawai K5 (1987) played it. Until
// now the house had it only as a drone (BRUME's ADDITIVE). The partials are
// BRUME's own code, included as it is (brume/Additive.hpp, brume::additive::
// Layer: up to 48 sine partials a note, its spectrum by SLOPE EVEN STRETCH
// FORMANT WIDTH MORPH SHIMMER DRIFT, the same budget of partials past four
// notes); what is added here is what a polysynth needs around it. Pure C++17,
// no Rack header (tests/test_v2_moteurs_can.cpp).
//
//   the notes      eight voices, the oldest let go first, each with its own
//                  loudness envelope (ATTACK .. RELEASE) and its velocity
//   SPEC ENV       the spectrum opens at each new chord and settles back: a
//                  spectral envelope (SPEC ATT, SPEC DEC) on the brightness of
//                  all the notes (the K5's DHG, shared), SPEC ENV how far
//   SWEEP          the formant moves by itself (SWEEP RT): the vowel of the pad
//   PRESSURE       the hardest pad brightens all the notes (PRESS)
// GEN (Host::drawOwn): a spectrum drawn for the style's role.
#include "OwnPoly.hpp"
#include "../brume/Additive.hpp"

namespace addpoly {

using ownpoly::clamp01;
using ownpoly::clampf;
namespace ad = brume::additive;

// The first nine are BRUME's natives in its own order (AD_PARTIALS .. AD_DRIFT):
// copied for brume::additive::Layer, whose own later ones (the scan, the FM) rest here.
enum Param {
	P_PARTIALS, P_SLOPE, P_EVEN, P_STRETCH, P_FORMANT, P_WIDTH, P_MORPH, P_SHIMMER, P_DRIFT,
	P_SPECENV, P_SPECATT, P_SPECDEC, P_SWEEP, P_SWEEPRT, P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE,
	P_SPREAD, P_PRESS, P_TUNE, P_LEVEL,
	P_COUNT
};
static_assert(static_cast<int>(P_PARTIALS) == static_cast<int>(ad::AD_PARTIALS) && static_cast<int>(P_DRIFT) == static_cast<int>(ad::AD_DRIFT) && ad::AD_SCAN == P_DRIFT + 1, "ADDITIVE: BRUME's natives in its order");

constexpr int kVoices = ad::kVoices;

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"Partials", 4.f, static_cast<float>(ad::kPartials), 24.f, true, core::DEV_NUMBER, nullptr},
		{"Slope", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"Even", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Stretch", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Formant", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Width", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Morph", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Shimmer", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
		{"Drift", 0.f, 1.f, 0.3f, false, core::DEV_DIAL, nullptr},
		{"Spec Env", 0.f, 1.f, 0.35f, false, core::DEV_PERCENT, nullptr},
		{"Spec Att", 0.f, 1.f, 0.35f, false, core::DEV_DIAL, nullptr},
		{"Spec Dec", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Sweep", 0.f, 1.f, 0.25f, false, core::DEV_PERCENT, nullptr},
		{"Sweep Rt", 0.f, 1.f, 0.3f, false, core::DEV_DIAL, nullptr},
		{"Attack", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.8f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.65f, false, core::DEV_DIAL, nullptr},
		{"Spread", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Press", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int kPages = 3;
	static constexpr const char* kPageNames[kPages] = {"SPECTRUM", "MOTION", "AMP"};
	static constexpr int kPageParams[kPages][8] = {
		{P_PARTIALS, P_SLOPE, P_EVEN, P_STRETCH, P_FORMANT, P_WIDTH, P_MORPH, P_SHIMMER},
		{P_DRIFT, P_SPECENV, P_SPECATT, P_SPECDEC, P_SWEEP, P_SWEEPRT, P_PRESS, -1},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_SPREAD, P_TUNE, P_LEVEL, -1},
	};
	static constexpr int kFirst[8] = {P_SLOPE, P_EVEN, P_FORMANT, P_MORPH, P_SHIMMER, P_SPECENV, P_SWEEP, P_RELEASE};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "SLOPE bright..dark  EVEN odd..even  SPEC ENV opens each chord";
	static constexpr const char* kPressWhat = "the brightness of all notes (PRESS)";
	static constexpr bool kPerVoice = false;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Spectral Pad", {{P_SLOPE, 0.45f}, {P_SHIMMER, 0.35f}, {P_SPECENV, 0.35f}, {P_SWEEP, 0.3f}}},
		{"K5 Strings", {{P_SLOPE, 0.3f}, {P_EVEN, 0.5f}, {P_FORMANT, 0.55f}, {P_WIDTH, 0.7f}, {P_SHIMMER, 0.45f}, {P_DRIFT, 0.5f}, {P_ATTACK, 0.5f}, {P_SPREAD, 0.8f}}},
		{"Hollow Organ", {{P_MORPH, 1.f}, {P_SLOPE, 0.25f}, {P_SHIMMER, 0.05f}, {P_SPECENV, 0.f}, {P_SWEEP, 0.f}, {P_ATTACK, 0.05f}, {P_RELEASE, 0.3f}}},
		{"Glass Bell", {{P_PARTIALS, 16.f}, {P_STRETCH, 0.8f}, {P_SLOPE, 0.35f}, {P_SHIMMER, 0.4f}, {P_SPECENV, 0.6f}, {P_SPECATT, 0.f}, {P_SPECDEC, 0.45f}, {P_ATTACK, 0.f}, {P_DECAY, 0.6f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.6f}}},
		{"Vowel Choir", {{P_PARTIALS, 40.f}, {P_FORMANT, 0.35f}, {P_WIDTH, 0.15f}, {P_SLOPE, 0.2f}, {P_SWEEP, 0.5f}, {P_SWEEPRT, 0.2f}, {P_ATTACK, 0.55f}}},
		{"Odd Clarinet", {{P_EVEN, 0.f}, {P_SLOPE, 0.5f}, {P_SHIMMER, 0.1f}, {P_SPECENV, 0.25f}, {P_ATTACK, 0.25f}, {P_RELEASE, 0.4f}}},
		{"Bright Brass", {{P_SLOPE, 0.25f}, {P_FORMANT, 0.6f}, {P_SPECENV, 0.8f}, {P_SPECATT, 0.45f}, {P_SPECDEC, 0.55f}, {P_ATTACK, 0.2f}, {P_SUSTAIN, 0.85f}, {P_RELEASE, 0.4f}}},
		{"Shimmer Drift", {{P_PARTIALS, 48.f}, {P_SHIMMER, 0.8f}, {P_DRIFT, 0.7f}, {P_STRETCH, 0.15f}, {P_SWEEP, 0.4f}, {P_SWEEPRT, 0.15f}, {P_ATTACK, 0.7f}, {P_RELEASE, 0.85f}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	ad::Layer layer;
	float natives[ad::AD_COUNT] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 3.f, 0.3f, 0.f, 0.f};  // SCAN, TRAVEL, FM at 0: the sound of before
	struct Note {
		int key = -1;
		float vel = 1.f, hz = 261.6f;
		bool restart = false;
		ownpoly::Adsr env;
	} note[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	// (corr2 onde, O15, U43) VEL / ENV routes voice by voice on Level (the spectrum is the layer's).
	ownpoly::VoiceMod vm;
	static bool voiceParam(int p) { return p == P_LEVEL; }
	static bool noteParam(int p) { return p == ownpoly::VP_PITCH || p == ownpoly::VP_GAIN || p == P_TUNE; }  // (parnote)
	bool vmOn = false;
	float vLevel[kVoices] = {};
	ownpoly::Rng rng;
	struct In {
		float sampleRate = 48000.f;
		struct V {
			float amp = 0.f, hz = 261.6f;
		} v[kVoices];
		const float* native = nullptr;
		float timbre = 0.5f, position = 0.5f, pitchCents = 0.f, spread = 0.5f;
	} in;
	int slowCount = 0;
	float bendSemi = 0.f, press = 0.f;
	float spec = 0.f;  // the spectral envelope, 0..1
	int specStage = 0; // 0 rest, 1 opening, 2 settling
	float sweepPh = 0.f;
	float aC = 0.f, dC = 0.f, sus = 0.f, rC = 0.f, saC = 0.f, sdC = 0.f, outGain = 1.f;

	Engine() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
		layer.reset();
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		layer.setSampleRate(sr);
	}
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	float hzOf(int key, int i) const {
		float semi = static_cast<float>(key - 60) + bendSemi + v[P_TUNE];
		if (vm.noteMask)  // (parnote)
			semi += vm.semis(i, P_TUNE);
		return 261.6256f * ownpoly::fastExp2(semi / 12.f);
	}

	void noteOn(int key, int velocity) {
		int i = alloc.take(key, [this](int k) { return note[k].env.stage == ownpoly::Adsr::OFF; });
		Note& n = note[i];
		vm.start(i, velocity, n.env.stage != ownpoly::Adsr::OFF);
		n.restart = n.env.stage != ownpoly::Adsr::OFF && n.key != key;  // a stolen voice starts its partials again
		n.key = key;
		n.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		n.hz = hzOf(key, i);
		n.env.on();
		specStage = 1;  // the spectrum opens again
	}
	void noteOff(int key) {
		uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i))
				note[i].env.off();
	}
	void allOff() {
		for (int i = 0; i < kVoices; i++)
			if (alloc.held[i]) {
				alloc.held[i] = false;
				note[i].env.off();
			}
	}
	int gated() const { return alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	void strip(bool, float) {}

	void slow() {
		const float dt = 16.f / sr;
		aC = ownpoly::coef(seconds(v[P_ATTACK]) * 0.6f, sr);
		dC = ownpoly::coef(seconds(v[P_DECAY]), sr);
		sus = clamp01(v[P_SUSTAIN]);
		rC = ownpoly::coef(seconds(v[P_RELEASE]), sr);
		float sa = 1.f - std::exp(-dt / (0.6f * seconds(v[P_SPECATT]) + 1e-4f));
		float sd = 1.f - std::exp(-dt / (seconds(v[P_SPECDEC]) + 1e-4f));
		if (specStage == 1) {
			spec += sa * (1.2f - spec);
			if (spec >= 1.f) {
				spec = 1.f;
				specStage = 2;
			}
		}
		else
			spec -= sd * spec;
		float rate = 0.03f * std::pow(200.f, clamp01(v[P_SWEEPRT]));
		sweepPh += rate * dt;
		if (sweepPh >= 1.f)
			sweepPh -= 1.f;
		in.timbre = clamp01(0.5f + 0.6f * clamp01(v[P_SPECENV]) * spec + 0.5f * clamp01(v[P_PRESS]) * press);
		in.position = clamp01(0.5f + 0.5f * clamp01(v[P_SWEEP]) * ownpoly::sin01(sweepPh));
		in.spread = clamp01(v[P_SPREAD]);
		vmOn = vm.count > 0;  // (corr2 onde, O15)
		if (vmOn) {
			vm.tick(dt);
			vm.amps();
		}
		for (int i = 0; i < kVoices; i++)
			if (note[i].env.stage != ownpoly::Adsr::OFF && note[i].key >= 0)
				note[i].hz = hzOf(note[i].key, i);
		outGain = 1.9f * clamp01(v[P_LEVEL]);
		if (vmOn) {
			const float lv = clamp01(v[P_LEVEL]);
			for (int i = 0; i < kVoices; i++)
				vLevel[i] = lv > 1e-4f ? clamp01(lv + vm.offset(i, P_LEVEL)) / lv : 1.f;
		}
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		press += 0.002f * (p.most - press);
		if (--slowCount <= 0) {
			slowCount = 16;
			slow();
		}
		in.sampleRate = sr;
		std::copy(v, v + ad::AD_SCAN, natives);
		in.native = natives;
		in.pitchCents = 0.f;
		for (int i = 0; i < kVoices; i++) {
			Note& n = note[i];
			float a = n.env.next(aC, dC, sus, rC);
			if (n.env.stage == ownpoly::Adsr::OFF)
				alloc.held[i] = false;
			if (n.restart) {
				n.restart = false;
				a = 0.f;  // one sample at rest: BRUME's voice starts again at the new note
			}
			in.v[i].amp = a > 1e-5f ? a * (0.55f + 0.45f * n.vel) : 0.f;
			if (vmOn)
				in.v[i].amp *= vm.ampOn ? vLevel[i] * vm.amp(i) : vLevel[i];
			in.v[i].hz = n.hz;
		}
		layer.process(in, l, r);
		l *= outGain;
		r *= outGain;
		l = std::isfinite(l) ? 10.f * ownpoly::fastTanh(l * 0.1f) : 0.f;
		r = std::isfinite(r) ? 10.f * ownpoly::fastTanh(r * 0.1f) : 0.f;
	}
	bool valueText(int id, char* out, size_t size) const {
		if (id == P_TUNE) {
			std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f)));
			return true;
		}
		if (id == P_FORMANT) {
			std::snprintf(out, size, "%dHz", static_cast<int>(200.f * std::exp2(4.64f * clamp01(v[id]))));
			return true;
		}
		return false;
	}

	// --- GEN and MUTATE ------------------------------------------------------------------
	void gen(uint32_t seed, int role) {
		rng.s = seed * 2654435761u + 0x2545F491u;
		if (!rng.s)
			rng.s = 1;
		v[P_PARTIALS] = static_cast<float>(16 + 8 * static_cast<int>(rng.next() % 4u));
		v[P_EVEN] = rng.in(0.f, 1.f);
		v[P_FORMANT] = rng.in(0.2f, 0.8f);
		v[P_WIDTH] = rng.in(0.1f, 0.8f);
		v[P_SHIMMER] = rng.in(0.f, 0.6f);
		v[P_DRIFT] = rng.in(0.1f, 0.7f);
		v[P_SPREAD] = rng.in(0.3f, 0.9f);
		v[P_SWEEP] = rng.in(0.f, 0.5f);
		v[P_SWEEPRT] = rng.in(0.05f, 0.45f);
		v[P_MORPH] = rng.uni() < 0.25f ? rng.in(0.5f, 1.f) : 0.f;
		switch (role) {
			case ownpoly::R_BELL:
			case ownpoly::R_PLUCK:
			case ownpoly::R_KEYS:
				v[P_STRETCH] = role == ownpoly::R_BELL ? rng.in(0.4f, 1.f) : rng.in(0.f, 0.3f);
				v[P_SLOPE] = rng.in(0.25f, 0.55f);
				v[P_SPECENV] = rng.in(0.3f, 0.8f);
				v[P_SPECATT] = rng.in(0.f, 0.1f);
				v[P_SPECDEC] = rng.in(0.3f, 0.55f);
				v[P_ATTACK] = rng.in(0.f, 0.06f);
				v[P_DECAY] = rng.in(0.45f, 0.7f);
				v[P_SUSTAIN] = rng.in(0.f, 0.35f);
				v[P_RELEASE] = rng.in(0.4f, 0.65f);
				break;
			case ownpoly::R_LEAD:
			case ownpoly::R_BRASS:
			case ownpoly::R_BASS:
				v[P_STRETCH] = 0.f;
				v[P_SLOPE] = rng.in(0.15f, 0.4f);
				v[P_SPECENV] = rng.in(0.4f, 0.9f);
				v[P_SPECATT] = role == ownpoly::R_BRASS ? rng.in(0.35f, 0.55f) : rng.in(0.f, 0.3f);
				v[P_SPECDEC] = rng.in(0.4f, 0.7f);
				v[P_ATTACK] = rng.in(0.05f, 0.3f);
				v[P_SUSTAIN] = rng.in(0.7f, 1.f);
				v[P_RELEASE] = rng.in(0.3f, 0.5f);
				break;
			default:  // pad, strings, texture
				v[P_STRETCH] = rng.uni() < 0.3f ? rng.in(0.f, 0.3f) : 0.f;
				v[P_SLOPE] = rng.in(0.3f, 0.65f);
				v[P_SPECENV] = rng.in(0.f, 0.5f);
				v[P_SPECATT] = rng.in(0.3f, 0.7f);
				v[P_SPECDEC] = rng.in(0.5f, 0.85f);
				v[P_ATTACK] = rng.in(0.4f, 0.75f);
				v[P_SUSTAIN] = rng.in(0.7f, 1.f);
				v[P_RELEASE] = rng.in(0.55f, 0.85f);
				break;
		}
	}
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace addpoly

namespace canopee {
inline std::unique_ptr<Host> makeAddPolyHost(int id) { return std::make_unique<OwnHost<addpoly::Engine>>(id); }
}  // namespace canopee
