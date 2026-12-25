#pragma once
// (2026-11-23, lot v2 moteurs) POLY SEM — CANOPEE's 28th engine, of the house:
// the Oberheim Four Voice and Eight Voice (1975-77), which were that many
// SEMs in a box with a keyboard. Each voice here is the house's SEM replica
// (machines/sem/Sem.hpp, untouched): its two VCOs (sem::Vco, the band-limited
// sawtooth core and the pulse cut from it), its mixer's laws (sem::mixGain,
// the coupling capacitors), its 12 dB state-variable filter with the
// LP-NOTCH-HP pot and the BP click (the same equations as sem::Svf; the tanh of
// its two CA3080s a fast rational one, so that eight of them stay cheap), its
// two envelopes on the SEM's curves (sem::envAttackTau ...) and its VCA. What
// the box adds: the keyboard (eight voices, the oldest let go first), a
// RELEASE of each envelope (the SEM's decay is its release; the box's
// programmer had one), the voices panned across (SPREAD, the pan pots of the
// Four Voice), the VCOs of each voice a little out of tune (DRIFT), UNISON
// (every voice on the last note, detuned), GLIDE. Pressure opens the filter of
// each note on its own. Pure C++17, no Rack header.
#include "OwnPoly.hpp"
#include "../sem/Sem.hpp"

namespace polysem {

using ownpoly::clamp01;
using ownpoly::clampf;

enum Param {
	P_V1MIX, P_V2MIX, P_V2SEMI, P_V2DETUNE, P_PW, P_PWM, P_VIBRATO, P_SYNC,
	P_CUTOFF, P_RESO, P_ENVAMT, P_MODE, P_BP, P_KEYTRACK, P_DRIFT,
	P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_FATTACK, P_FDECAY, P_FSUSTAIN, P_FRELEASE,
	P_LFORATE, P_SPREAD, P_UNISON, P_GLIDE, P_TUNE, P_LEVEL,
	P_COUNT
};

constexpr int kVoices = 8;

/// The SEM's envelope with a release: the attack toward the target stopped at
/// the peak (10.95 V), the decay toward the sustain, the release to nothing.
struct SemEnv {
	float v = 0.f;
	bool attacking = false, gate = false;
	void reset() {
		v = 0.f;
		attacking = gate = false;
	}
	float next(float attackGain, float decayGain, float sustain, float releaseGain) {
		if (attacking) {
			v += (sem::kEnvAttackTarget - v) * attackGain;
			if (v >= sem::kEnvPeak) {
				v = sem::kEnvPeak;
				attacking = false;
			}
		}
		else if (gate)
			v += (sustain - v) * decayGain;
		else
			v -= v * releaseGain;
		return v;
	}
};

struct Voice {
	sem::Vco vco1, vco2;
	sem::Coupling c1, c2, vca;
	float s1 = 0.f, s2 = 0.f, hp = 0.f, bp = 0.f, lp = 0.f, diode = 0.f;
	SemEnv env1, env2;
	int key = -1;
	float vel = 1.f, press = 0.f, pitch = 0.f, pitchTo = 0.f, drift[2] = {}, pan = 0.f, uni = 0.f;
	float hz1 = 261.f, hz2 = 261.f;
	float vOct = 0.f, vMod = 0.f, vLevel = 1.f;
	float vDamp = 1.f, vWidth = 0.5f, vMode = 0.f;  // (parnote)  // (corr2 onde, O15) its VCF and level under VEL / ENV routes
	bool on() const { return env1.gate || env1.v > 0.62f || env1.attacking; }
	void reset() {
		vco1.reset();
		vco2.reset();
		c1 = c2 = vca = sem::Coupling();
		s1 = s2 = hp = bp = lp = diode = 0.f;
		env1.reset();
		env2.reset();
	}
	/// sem::Svf::step, the tanh a rational one (ownpoly::fastTanh).
	static float bend(float x) {
		float a = std::fabs(x);
		return a < 1e-3f ? 1.f : ownpoly::fastTanh(a) / a;
	}
	float limiter(float vIn) {
		float i = diode;
		for (int n = 0; n < 2; n++) {
			float u = i / (2.f * sem::kDiodeIs);
			float f = i * sem::kLimiterOhms + sem::kDiodeVt * std::asinh(u) - vIn;
			float df = sem::kLimiterOhms + sem::kDiodeVt / (2.f * sem::kDiodeIs * std::sqrt(1.f + u * u));
			i = std::max(0.f, i - f / df);
		}
		diode = std::isfinite(i) ? clampf(i, 0.f, vIn / sem::kLimiterOhms) : 0.f;
		return diode;
	}
	void filter(float g, float damping, float in) {
		float d = damping;
		float swing = std::fabs(bp);
		if (swing > 0.02f / sem::kLimiterTap)
			d += sem::kSummerOhms * limiter(sem::kLimiterTap * swing) / swing;
		else
			diode = 0.f;
		float g1 = g * bend(hp * sem::kOtaDrive);
		float g2 = g * bend(bp * sem::kOtaDrive);
		hp = (in - s2 - (d + g2) * s1) / (1.f + d * g1 + g1 * g2);
		bp = g1 * hp + s1;
		lp = g2 * bp + s2;
		s1 = bp + g1 * hp;
		s2 = lp + g2 * bp;
		if (!std::isfinite(s1 + s2 + hp + bp + lp))
			s1 = s2 = hp = bp = lp = diode = 0.f;
	}
};

struct Engine {
	static constexpr int kCount = P_COUNT;
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"V1 Mix", -1.f, 1.f, -1.f, false, core::DEV_BIPOLAR, nullptr},  // -1 the sawtooth .. +1 the pulse, 0 off (the SEM's pots)
		{"V2 Mix", -1.f, 1.f, -0.8f, false, core::DEV_BIPOLAR, nullptr},
		{"V2 Semi", -12.f, 24.f, 0.f, true, core::DEV_NUMBER, nullptr},
		{"V2 Detun", -1.f, 1.f, 0.14f, false, core::DEV_BIPOLAR, nullptr},
		{"PW", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"PWM", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Vibrato", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Sync", 0.f, 1.f, 0.f, true, core::DEV_SWITCH, "OFF|ON"},
		{"Cutoff", 0.f, 1.f, 0.62f, false, core::DEV_DIAL, nullptr},
		{"Reso", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"Env Amt", 0.f, 1.f, 0.4f, false, core::DEV_PERCENT, nullptr},  // 0..1 (the SEM's pot is bipolar; CANOPEE's common Env Amt reads 0 as none)
		{"Mode", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},  // LP .. NOTCH .. HP
		{"BP", 0.f, 1.f, 0.f, true, core::DEV_SWITCH, "OFF|ON"},
		{"Key Trk", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Drift", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
		{"Attack", 0.f, 1.f, 0.12f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.85f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.55f, false, core::DEV_DIAL, nullptr},
		{"F Atk", 0.f, 1.f, 0.15f, false, core::DEV_DIAL, nullptr},
		{"F Decay", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"F Sustn", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"F Releas", 0.f, 1.f, 0.55f, false, core::DEV_DIAL, nullptr},
		{"LFO Rate", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"Spread", 0.f, 1.f, 0.6f, false, core::DEV_PERCENT, nullptr},
		{"Unison", 0.f, 1.f, 0.f, true, core::DEV_SWITCH, "OFF|ON"},
		{"Glide", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int kPages = 4;
	static constexpr const char* kPageNames[kPages] = {"VCO", "VCF", "ENVELOPES", "VOICES"};
	static constexpr int kPageParams[kPages][8] = {
		{P_V1MIX, P_V2MIX, P_V2SEMI, P_V2DETUNE, P_PW, P_PWM, P_VIBRATO, P_SYNC},
		{P_CUTOFF, P_RESO, P_ENVAMT, P_MODE, P_BP, P_KEYTRACK, P_LFORATE, -1},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_FATTACK, P_FDECAY, P_FSUSTAIN, P_FRELEASE},
		{P_SPREAD, P_DRIFT, P_UNISON, P_GLIDE, P_TUNE, P_LEVEL, -1, -1},
	};
	static constexpr int kFirst[8] = {P_V2DETUNE, P_PW, P_CUTOFF, P_RESO, P_ENVAMT, P_MODE, P_ATTACK, P_RELEASE};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "MODE LP..NOTCH..HP  SPREAD = the pan pots  pressure = each filter";
	static constexpr const char* kPressWhat = "the filter of each note";
	static constexpr bool kPerVoice = true;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"OB Brass", {{P_V1MIX, -1.f}, {P_V2MIX, -1.f}, {P_V2DETUNE, 0.18f}, {P_CUTOFF, 0.5f}, {P_RESO, 0.35f}, {P_ENVAMT, 0.55f}, {P_FATTACK, 0.3f}, {P_FDECAY, 0.62f}, {P_FSUSTAIN, 0.5f}, {P_ATTACK, 0.2f}, {P_RELEASE, 0.45f}}},
		{"Four Voice Pad", {{P_V1MIX, -1.f}, {P_V2MIX, 0.8f}, {P_PWM, 0.35f}, {P_V2DETUNE, 0.22f}, {P_CUTOFF, 0.58f}, {P_RESO, 0.3f}, {P_ENVAMT, 0.2f}, {P_ATTACK, 0.45f}, {P_RELEASE, 0.7f}, {P_FATTACK, 0.5f}, {P_SPREAD, 0.9f}, {P_DRIFT, 0.5f}}},
		{"Notch Strings", {{P_V1MIX, -1.f}, {P_V2MIX, -0.9f}, {P_V2DETUNE, 0.3f}, {P_MODE, 0.25f}, {P_CUTOFF, 0.8f}, {P_RESO, 0.45f}, {P_LEVEL, 1.f}, {P_ENVAMT, 0.15f}, {P_ATTACK, 0.5f}, {P_RELEASE, 0.68f}, {P_VIBRATO, 0.12f}}},
		{"Wide Sweep", {{P_V1MIX, 1.f}, {P_V2MIX, -0.8f}, {P_V2SEMI, 12}, {P_CUTOFF, 0.42f}, {P_RESO, 0.7f}, {P_ENVAMT, 0.7f}, {P_FATTACK, 0.6f}, {P_FDECAY, 0.7f}, {P_FSUSTAIN, 0.3f}, {P_ATTACK, 0.35f}, {P_RELEASE, 0.7f}, {P_SPREAD, 1.f}}},
		{"SEM Pluck", {{P_V1MIX, 1.f}, {P_V2MIX, -0.7f}, {P_PW, 0.3f}, {P_CUTOFF, 0.4f}, {P_RESO, 0.55f}, {P_ENVAMT, 0.65f}, {P_FATTACK, 0.f}, {P_FDECAY, 0.45f}, {P_FSUSTAIN, 0.f}, {P_ATTACK, 0.f}, {P_DECAY, 0.5f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.45f}}},
		{"BP Voices", {{P_BP, 1}, {P_V1MIX, -1.f}, {P_V2MIX, -1.f}, {P_V2SEMI, 7}, {P_CUTOFF, 0.7f}, {P_RESO, 0.6f}, {P_ENVAMT, 0.25f}, {P_ATTACK, 0.4f}, {P_RELEASE, 0.6f}}},
		{"Unison Lead", {{P_UNISON, 1}, {P_V1MIX, -1.f}, {P_V2MIX, 1.f}, {P_V2DETUNE, 0.25f}, {P_CUTOFF, 0.55f}, {P_RESO, 0.4f}, {P_ENVAMT, 0.5f}, {P_GLIDE, 0.25f}, {P_ATTACK, 0.05f}, {P_RELEASE, 0.35f}, {P_DRIFT, 0.6f}}},
		{"Sync Brass", {{P_SYNC, 1}, {P_V1MIX, -0.5f}, {P_V2MIX, -1.f}, {P_V2SEMI, 9}, {P_CUTOFF, 0.55f}, {P_RESO, 0.3f}, {P_ENVAMT, 0.5f}, {P_FATTACK, 0.25f}, {P_ATTACK, 0.15f}, {P_RELEASE, 0.45f}}},
	};

	float v[P_COUNT] = {};
	// (corr2 onde, O15, U43) VEL / ENV routes voice by voice on Cutoff, Env Amt, Level.
	ownpoly::VoiceMod vm;
	static bool voiceParam(int p) { return p == P_CUTOFF || p == P_ENVAMT || p == P_LEVEL; }
	static bool noteParam(int p) { return p >= ownpoly::VP_PITCH || p == P_TUNE || p == P_RESO || p == P_PW || p == P_MODE; }  // (parnote)
	bool vmOn = false;  // a route of the pass: the voices read their own values
	float sr = 48000.f, dt = 1.f / 48000.f;
	Voice voice[kVoices];
	ownpoly::Alloc<kVoices> alloc;
	ownpoly::Rng rng;
	int slowCount = 0;
	float bendSemi = 0.f, lfoTri = 0.f, lfoDir = 1.f, lfo = 0.f;
	// UNISON: the keys held, the last one plays.
	int held[16] = {}, heldCount = 0;
	// The slow values.
	float a1 = 0.f, d1 = 0.f, s1 = 0.f, r1 = 0.f, a2 = 0.f, d2 = 0.f, s2 = 0.f, r2 = 0.f;
	float damping = 1.f, vcfOct = 0.f, vcfMod = 0.f, mix1 = 0.f, mix2 = 0.f, mixPole = 0.f, vcaPole = 0.f;
	float width = 0.5f, glideC = 1.f, centreHz = 134.f, centreOct = 4.6f, outGain = 1.f;

	Engine() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
		for (int i = 0; i < kVoices; i++) {
			voice[i].drift[0] = rng.bi();
			voice[i].drift[1] = rng.bi();
			voice[i].pan = ((i & 1) ? 1.f : -1.f) * (0.3f + 0.7f * static_cast<float>(i >> 1) / 3.f);
			voice[i].uni = (static_cast<float>(i) - 3.5f) / 3.5f;
		}
		setSampleRate(48000.f);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dt = 1.f / sr;
		centreHz = sem::vcoKnobHz(0.5f);
		centreOct = sem::vcfKnobOctaves(0.5f);
	}
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }
	bool unison() const { return iv(P_UNISON) == 1; }

	void start(int i, int key, float vel, bool legato) {
		Voice& vo = voice[i];
		bool fresh = !vo.on() && vo.env1.v < 0.62f;
		if (fresh) {
			vo.reset();
			vo.pitch = static_cast<float>(key - 60);
		}
		vo.key = key;
		vo.vel = vel;
		vo.pitchTo = static_cast<float>(key - 60);
		if (clamp01(v[P_GLIDE]) < 0.01f)
			vo.pitch = vo.pitchTo;
		if (!legato || !vo.env1.gate)
			vo.env1.attacking = vo.env2.attacking = true;
		vo.env1.gate = vo.env2.gate = true;
		retune(vo);
		if (vm.noteMask)
			voiceMods(i);  // (parnote) its own values from its first sample
	}
	/// The VCOs of a voice at its pitch (the box's shared settings of slow()).
	float semi2 = 0.f, driftNow = 0.f, vibNow = 0.f;
	float centre = 0.f;  // (corr melodie, M18) half of VCO 2's detune, under both VCOs
	void retune(Voice& vo) {
		float base = vo.pitch + bendSemi + v[P_TUNE] + vibNow + (unison() ? 0.15f * (0.3f + driftNow) * vo.uni : 0.f) - centre;
		if (vm.noteMask)  // (parnote)
			base += vm.semis(static_cast<int>(&vo - voice), P_TUNE);
		vo.hz1 = 261.6256f * ownpoly::fastExp2((base + 0.12f * driftNow * vo.drift[0]) / 12.f);
		vo.hz2 = 261.6256f * ownpoly::fastExp2((base + semi2 + 0.12f * driftNow * vo.drift[1]) / 12.f);
	}
	void noteOn(int key, int velocity) {
		float vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		if (unison()) {
			bool legato = heldCount > 0;
			if (heldCount < 16)
				held[heldCount++] = key;
			for (int i = 0; i < kVoices; i++) {
				alloc.key[i] = key;
				alloc.held[i] = true;
				vm.start(i, velocity, voice[i].on());
				start(i, key, vel, legato);
			}
			return;
		}
		int i = alloc.take(key, [this](int k) { return !voice[k].on(); });
		vm.start(i, velocity, voice[i].on());
		start(i, key, vel, false);
	}
	void noteOff(int key) {
		if (unison()) {
			int n = 0;
			for (int i = 0; i < heldCount; i++)
				if (held[i] != key)
					held[n++] = held[i];
			heldCount = n;
			if (heldCount > 0) {  // back to the key held before
				int k = held[heldCount - 1];
				for (int i = 0; i < kVoices; i++) {
					alloc.key[i] = k;
					voice[i].key = k;
					voice[i].pitchTo = static_cast<float>(k - 60);
					vm.nv.rekey(i, k);  // (parnote)
				}
				return;
			}
			for (int i = 0; i < kVoices; i++) {
				alloc.held[i] = false;
				voice[i].env1.gate = voice[i].env2.gate = false;
				voice[i].env1.attacking = voice[i].env2.attacking = false;
			}
			return;
		}
		uint32_t m = alloc.release(key);
		for (int i = 0; i < kVoices; i++)
			if (m & (1u << i)) {
				voice[i].env1.gate = voice[i].env2.gate = false;
				voice[i].env1.attacking = voice[i].env2.attacking = false;
			}
	}
	void allOff() {
		heldCount = 0;
		for (int i = 0; i < kVoices; i++) {
			alloc.held[i] = false;
			voice[i].env1.gate = voice[i].env2.gate = false;
			voice[i].env1.attacking = voice[i].env2.attacking = false;
		}
	}
	int gated() const { return unison() ? (heldCount > 0 ? 1 : 0) : alloc.gated(); }
	void bend(float semis) { bendSemi = semis; }
	void strip(bool, float) {}

	void slow() {
		const float bt = 16.f * dt;
		a1 = sem::lagGain(dt, sem::envAttackTau(v[P_ATTACK]));
		d1 = sem::lagGain(dt, sem::envDecayTau(v[P_DECAY]));
		s1 = sem::envSustainVolts(v[P_SUSTAIN]);
		r1 = sem::lagGain(dt, sem::envDecayTau(v[P_RELEASE]));
		a2 = sem::lagGain(dt, sem::envAttackTau(v[P_FATTACK]));
		d2 = sem::lagGain(dt, sem::envDecayTau(v[P_FDECAY]));
		s2 = sem::envSustainVolts(v[P_FSUSTAIN]);
		r2 = sem::lagGain(dt, sem::envDecayTau(v[P_FRELEASE]));
		damping = sem::resonanceDamping(v[P_RESO]) + sem::kResidualDamping;
		vcfOct = sem::vcfKnobOctaves(v[P_CUTOFF]);
		float em = clamp01(v[P_ENVAMT]);
		vcfMod = (em < 0.f ? -1.f : 1.f) * sem::vcfModOctPerVolt(std::fabs(em));
		mix1 = sem::mixGain(std::fabs(v[P_V1MIX]));
		mix2 = sem::mixGain(std::fabs(v[P_V2MIX]));
		mixPole = sem::poleGain(sem::kMixCouplingHz, dt);
		vcaPole = sem::poleGain(sem::kVcaCouplingHz, dt);
		width = sem::pulseWidth(v[P_PW]);
		float g = clamp01(v[P_GLIDE]);
		glideC = g < 0.01f ? 1.f : 1.f - std::exp(-bt / (0.005f + 1.5f * g * g));
		semi2 = static_cast<float>(iv(P_V2SEMI)) + 0.5f * clampf(v[P_V2DETUNE], -1.f, 1.f);
		// (corr melodie, M18) VCO 2 in unison or octaves, detuned: the pair is
		// centred on the note (VCO 1 half the detune under it, VCO 2 half over),
		// the same beat, in tune with an engine that does not detune (+5.8 cents before).
		centre = iv(P_V2SEMI) % 12 == 0 ? 0.25f * clampf(v[P_V2DETUNE], -1.f, 1.f) : 0.f;
		driftNow = clamp01(v[P_DRIFT]);
		vibNow = 0.6f * clamp01(v[P_VIBRATO]) * lfo;  // semitones
		vmOn = vm.count > 0;
		if (vmOn) {
			vm.tick(bt);
			vm.amps();
		}
		for (Voice& vo : voice) {
			vo.pitch += (vo.pitchTo - vo.pitch) * glideC;
			retune(vo);
		}
		// Each SEM gives about +-5 V; eight of them summed: the triad near the house's -22 dB (tests).
		outGain = (unison() ? 0.13f : 0.36f) * clamp01(v[P_LEVEL]);  // UNISON: eight voices on one key, -9 dB
		// (corr2 onde, O15) VEL / ENV routes: each voice its Cutoff, Env Amt and Level.
		if (vmOn)
			for (int i = 0; i < kVoices; i++)
				voiceMods(i);
	}
	void voiceMods(int i) {
		const float lv = clamp01(v[P_LEVEL]);
		Voice& vo = voice[i];
		vo.vOct = vm.on(P_CUTOFF) ? sem::vcfKnobOctaves(clamp01(v[P_CUTOFF] + vm.offset(i, P_CUTOFF))) : vcfOct;
		vo.vMod = vm.on(P_ENVAMT) ? sem::vcfModOctPerVolt(clamp01(v[P_ENVAMT] + vm.offset(i, P_ENVAMT))) : vcfMod;
		vo.vLevel = vm.on(P_LEVEL) && lv > 1e-4f ? clamp01(lv + vm.offset(i, P_LEVEL)) / lv : 1.f;
		// (parnote) its Reso, its width, its MODE
		vo.vDamp = vm.on(P_RESO) ? sem::resonanceDamping(clamp01(v[P_RESO] + vm.offset(i, P_RESO))) + sem::kResidualDamping : damping;
		vo.vWidth = vm.on(P_PW) ? sem::pulseWidth(clamp01(v[P_PW] + vm.offset(i, P_PW))) : width;
		vo.vMode = clamp01(v[P_MODE] + vm.offset(i, P_MODE));
	}
	/// The voices, one sample (VM: under VEL / ENV routes, corr2 onde O15).
	template <bool VM>
	void voices(const canopee::Pressure& p, float& sl, float& sr2) {
		const float pwm = 0.4f * clamp01(v[P_PWM]) * lfo;
		const bool sync = iv(P_SYNC) == 1, bpOn = iv(P_BP) == 1;
		const float mode = clamp01(v[P_MODE]), track = clamp01(v[P_KEYTRACK]), spread = clamp01(v[P_SPREAD]);
		const bool saw1 = v[P_V1MIX] < 0.f, saw2 = v[P_V2MIX] < 0.f;
		const float vmax = std::min(sem::kVcfMaxHz, 0.45f * sr);
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			float e1 = vo.env1.next(a1, d1, s1, r1);
			float e2 = vo.env2.next(a2, d2, s2, r2);
			if (!vo.env1.gate && !vo.env1.attacking && e1 < sem::kVcaDrop * 0.5f)
				continue;  // at rest (under the VCA's 0.6 V nothing passes)
			float pt = vo.key >= 0 && vo.key < 128 ? p.note[vo.key] : 0.f;
			vo.press += 0.002f * (pt - vo.press);
			const float wd = VM ? vo.vWidth : width;
			vo.vco1.step(vo.hz1, dt, wd - pwm, false, 0.f);
			vo.vco2.step(vo.hz2, dt, wd + pwm, sync && vo.vco1.wrapped, vo.vco1.wrapX);
			float o1 = saw1 ? sem::kSawLow + sem::kSawSpan * vo.vco1.saw : sem::kPulseHigh * vo.vco1.pulse;
			float o2 = saw2 ? sem::kSawLow + sem::kSawSpan * vo.vco2.saw : sem::kPulseHigh * vo.vco2.pulse;
			float a = vo.c1.process(o1, mixPole) * mix1;
			float b = vo.c2.process(o2, mixPole) * mix2;
			float sum = -(a + b);
			float oct;
			if constexpr (VM)  // (corr2 onde, O15) the voice's own Cutoff and Env Amt
				oct = vo.vOct + vo.vMod * e2 + track * vo.pitch / 12.f + 2.f * vo.press + 0.6f * (vo.vel - 0.7f);
			else
				oct = vcfOct + vcfMod * e2 + track * vo.pitch / 12.f + 2.f * vo.press + 0.6f * (vo.vel - 0.7f);
			float hz = clampf(centreHz * ownpoly::fastExp2(oct - centreOct), 0.5f, vmax);
			vo.filter(ownpoly::fastTan(3.14159265f * hz * dt), VM ? vo.vDamp : damping, sum);
			float notch = vo.lp + (vo.hp - vo.lp) * (VM ? vo.vMode : mode);
			float gain = sem::kVcaGainPerVolt * std::max(0.f, e1 - sem::kVcaDrop) * (0.6f + 0.4f * vo.vel);
			float y = vo.vca.process(bpOn ? 2.f * vo.bp : notch, vcaPole) * gain * sem::kAudioScale;
			if constexpr (VM)
				y *= vm.ampOn ? vo.vLevel * vm.amp(i) : vo.vLevel;
			float pan = VM ? vm.pan(i, spread * vo.pan) : spread * vo.pan;
			sl += y * (1.f - pan);
			sr2 += y * (1.f + pan);
		}
	}
	void process(const canopee::Pressure& p, float& l, float& r) {
		// The LFO: the SEM's triangle rounded by its CA3080 (one for the box).
		float step = 4.f * sem::lfoHz(v[P_LFORATE]) * dt;
		lfoTri += lfoDir * step;
		if (lfoTri > 1.f) {
			lfoTri = 2.f - lfoTri;
			lfoDir = -1.f;
		}
		else if (lfoTri < -1.f) {
			lfoTri = -2.f - lfoTri;
			lfoDir = 1.f;
		}
		lfo = lfoTri * (1.5f - 0.5f * lfoTri * lfoTri);  // a rounded triangle, +-1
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
		switch (id) {
			case P_V1MIX:
			case P_V2MIX: {
				float x = v[id];
				if (std::fabs(x) < 0.02f)
					std::snprintf(out, size, "off");
				else
					std::snprintf(out, size, "%s %d", x < 0.f ? "SAW" : "PLS", static_cast<int>(std::lround(std::fabs(x) * 10.f)));
				return true;
			}
			case P_V2DETUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 50.f))); return true;
			case P_TUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			case P_MODE: {
				float x = v[id];
				std::snprintf(out, size, "%s", x < 0.2f ? "LP" : (x < 0.4f ? "LP>N" : (x < 0.6f ? "NOTCH" : (x < 0.8f ? "N>HP" : "HP"))));
				return true;
			}
			case P_CUTOFF: {
				float hz = sem::vcfKnobHz(v[id]);
				std::snprintf(out, size, hz < 1000.f ? "%.0fHz" : "%.1fk", static_cast<double>(hz < 1000.f ? hz : hz / 1000.f));
				return true;
			}
			default: return false;
		}
	}

	// --- GEN and MUTATE ------------------------------------------------------------------
	void gen(uint32_t seed, int role) {
		rng.s = seed * 2654435761u + 0x51ED270Bu;
		if (!rng.s)
			rng.s = 1;
		v[P_V1MIX] = rng.uni() < 0.7f ? -rng.in(0.7f, 1.f) : rng.in(0.6f, 1.f);
		v[P_V2MIX] = rng.uni() < 0.6f ? -rng.in(0.5f, 1.f) : rng.in(0.5f, 1.f);
		static const int kSemi[] = {0, 0, 0, 12, -12, 7, 5};
		v[P_V2SEMI] = static_cast<float>(kSemi[rng.next() % 7u]);
		v[P_V2DETUNE] = rng.in(0.05f, 0.35f) * (rng.uni() < 0.5f ? -1.f : 1.f);
		v[P_PW] = rng.in(0.25f, 0.6f);
		v[P_PWM] = rng.uni() < 0.4f ? rng.in(0.1f, 0.5f) : 0.f;
		v[P_RESO] = rng.in(0.2f, 0.65f);
		v[P_MODE] = rng.uni() < 0.2f ? rng.in(0.3f, 0.7f) : 0.f;
		v[P_DRIFT] = rng.in(0.15f, 0.6f);
		v[P_SPREAD] = rng.in(0.5f, 1.f);
		v[P_LFORATE] = rng.in(0.35f, 0.6f);
		switch (role) {
			case ownpoly::R_BRASS:
				v[P_V1MIX] = -1.f;
				v[P_V2MIX] = -rng.in(0.8f, 1.f);
				v[P_CUTOFF] = rng.in(0.42f, 0.56f);
				v[P_ENVAMT] = rng.in(0.45f, 0.7f);
				v[P_FATTACK] = rng.in(0.2f, 0.4f);
				v[P_FDECAY] = rng.in(0.55f, 0.7f);
				v[P_FSUSTAIN] = rng.in(0.35f, 0.6f);
				v[P_ATTACK] = rng.in(0.1f, 0.3f);
				v[P_SUSTAIN] = rng.in(0.75f, 1.f);
				v[P_RELEASE] = rng.in(0.35f, 0.55f);
				break;
			case ownpoly::R_PLUCK:
			case ownpoly::R_KEYS:
			case ownpoly::R_BELL:
			case ownpoly::R_BASS:
				v[P_CUTOFF] = rng.in(0.35f, 0.5f);
				v[P_ENVAMT] = rng.in(0.5f, 0.8f);
				v[P_FATTACK] = 0.f;
				v[P_FDECAY] = rng.in(0.4f, 0.55f);
				v[P_FSUSTAIN] = rng.in(0.f, 0.2f);
				v[P_ATTACK] = 0.f;
				v[P_DECAY] = rng.in(0.45f, 0.6f);
				v[P_SUSTAIN] = rng.in(0.f, 0.4f);
				v[P_RELEASE] = rng.in(0.35f, 0.55f);
				break;
			case ownpoly::R_LEAD:
				v[P_UNISON] = rng.uni() < 0.5f ? 1.f : 0.f;
				v[P_GLIDE] = rng.in(0.f, 0.3f);
				v[P_CUTOFF] = rng.in(0.5f, 0.65f);
				v[P_ENVAMT] = rng.in(0.3f, 0.6f);
				v[P_ATTACK] = rng.in(0.f, 0.12f);
				v[P_RELEASE] = rng.in(0.3f, 0.5f);
				break;
			default:  // pad, strings, texture, fx
				v[P_CUTOFF] = rng.in(0.5f, 0.68f);
				v[P_ENVAMT] = rng.in(0.05f, 0.35f);
				v[P_FATTACK] = rng.in(0.35f, 0.6f);
				v[P_ATTACK] = rng.in(0.35f, 0.55f);
				v[P_SUSTAIN] = rng.in(0.8f, 1.f);
				v[P_RELEASE] = rng.in(0.55f, 0.75f);
				v[P_VIBRATO] = rng.uni() < 0.3f ? rng.in(0.05f, 0.15f) : 0.f;
				break;
		}
	}
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace polysem

namespace canopee {
inline std::unique_ptr<Host> makePolySemHost(int id) { return std::make_unique<OwnHost<polysem::Engine>>(id); }
}  // namespace canopee
