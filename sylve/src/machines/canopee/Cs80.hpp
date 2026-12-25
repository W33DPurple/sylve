#pragma once
// (2026-11-23, lot v2 moteurs) CS-80 — CANOPEE's 29th engine: the Yamaha
// CS-80 (1977), the brass of Blade Runner.
// (lot 0312) Its voices are now those of the CS-80 replica
// (Desktop\machines vcv\CS80\src\dsp\Engine.hpp, copied unchanged into
// cs80hw/): eight notes, each two complete channels (I and II) of VCO with its
// square, sawtooth, sine and noise, a resonant 12 dB high-pass then a resonant
// 12 dB low-pass, the IL-AL-A-D-R filter envelope and the ADSR of the VCA; the
// sub oscillator; the touch (velocity as the key timing pulse, the pressure of
// each pad on its own note); the ring modulator with its envelope; the
// tremolo / chorus; portamento / glissando; the assigner that goes round the
// eight voices and lets a ninth key wait. This file is the front: the params
// of before keep their numbers, names, ranges and places (old patches load,
// the sound gets closer to the machine), the new ones come after them.
//
//   LAYER I / II   WAVE (square .. sawtooth: the two switches as one dial), PW,
//                  PWM, FEET (16' 8' 4', then 5 1/3' 2 2/3' 2'), HPF, LPF, the
//                  LPF's RESO, LEVEL; II detuned from I (DETUNE)
//   FILTER EG      IL AL F ATTACK F DECAY F RELEASE, shared by I and II
//                  (II's AL offset on II ENV), BRILL, NOISE; RESO the
//                  RESONANCE lever on both filters of both channels
//   AMP EG         ATTACK DECAY SUSTAIN RELEASE (II's offsets on II ENV),
//                  SPREAD (I left, II right), TUNE, LEVEL; MIX I .. II
//   TOUCH          VEL BRILL, VEL LVL (INITIAL BRILLIANCE / LEVEL), AT BRILL
//                  (AFTER BRILLIANCE), AT VIB (the sub oscillator on the VCO
//                  by the pressure), VIB RATE, VIB DPTH (the sub oscillator's
//                  SPEED and VCO), RIBBON (Shift + strip), AT LVL
//   LAYERS+        the HPF's resonances, the sine levels, II's PWM, the PWM
//                  speed, PITCHBEND (velocity bends the note up from below)
//   II ENV         II's envelope offsets, PORTAMENTO / GLISSANDO
//   RING+TREM      the ring modulator (MODULATION, SPEED, ATTACK, DECAY,
//                  DEPTH) and the tremolo / chorus
//   SUB OSC        its FUNCTION, VCF, VCA; the pressure on its SPEED and VCF
// Pure C++17, no Rack header.
#include "OwnPoly.hpp"
#include "cs80hw/Engine.hpp"

namespace cs80 {

using ownpoly::clamp01;
using ownpoly::clampf;

enum Param {
	P_IWAVE, P_IPW, P_IPWM, P_IFEET, P_IHPF, P_ILPF, P_IRESO, P_ILEVEL,
	P_IIWAVE, P_IIPW, P_DETUNE, P_IIFEET, P_IIHPF, P_IILPF, P_IIRESO, P_IILEVEL,
	P_IL, P_AL, P_FATTACK, P_FDECAY, P_FRELEASE, P_BRILL, P_NOISE,
	P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_SPREAD, P_TUNE, P_LEVEL,
	P_VELBRILL, P_VELLEVEL, P_ATBRILL, P_ATVIB, P_VIBRATE, P_VIBDEPTH, P_RIBBON,
	// (lot 0312) after the params of before, so that their numbers stay
	P_IRESH, P_IIRESH, P_ISINE, P_IISINE, P_IIPWM, P_PWMSPD, P_MIX, P_RESO,
	P_IIATK, P_IIDEC, P_IIREL, P_IIAL, P_PORTA, P_GLISS, P_ATLEVEL, P_PBEND,
	P_RING, P_RINGSPD, P_RINGATK, P_RINGDEC, P_RINGDEP, P_TREM, P_TREMSPD, P_TREMDEP,
	P_SUBFUNC, P_SUBVCF, P_SUBVCA, P_ATSPEED, P_ATVCF,
	P_COUNT
};

constexpr int kVoices = hw::kVoices;

struct Engine {
	static constexpr int kCount = P_COUNT;
	// (lot 0312) The six footages of the CS-80 [Manual p.37]; the three of before
	// keep their values (0 16', 1 8', 2 4').
	static constexpr const char* kFeet = "16'|8'|4'|5 1/3|2 2/3|2'";
	static constexpr float kFeetSemis[6] = {-12.f, 0.f, 12.f, 7.f, 19.f, 24.f};
	static constexpr ownpoly::ParamDef kParams[P_COUNT] = {
		{"I Wave", 0.f, 1.f, 1.f, false, core::DEV_DIAL, nullptr},  // 0 the square .. 1 the sawtooth
		{"I PW", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"I PWM", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"I Feet", 0.f, 5.f, 1.f, true, core::DEV_SWITCH, kFeet},
		{"I HPF", 0.f, 1.f, 0.05f, false, core::DEV_DIAL, nullptr},
		{"I LPF", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"I Reso", 0.f, 1.f, 0.15f, false, core::DEV_DIAL, nullptr},
		{"I Level", 0.f, 1.f, 0.8f, false, core::DEV_PERCENT, nullptr},
		{"II Wave", 0.f, 1.f, 1.f, false, core::DEV_DIAL, nullptr},
		{"II PW", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Detune", -1.f, 1.f, 0.3f, false, core::DEV_BIPOLAR, nullptr},  // II from I, +-25 cents
		{"II Feet", 0.f, 5.f, 1.f, true, core::DEV_SWITCH, kFeet},
		{"II HPF", 0.f, 1.f, 0.05f, false, core::DEV_DIAL, nullptr},
		{"II LPF", 0.f, 1.f, 0.42f, false, core::DEV_DIAL, nullptr},
		{"II Reso", 0.f, 1.f, 0.15f, false, core::DEV_DIAL, nullptr},
		{"II Level", 0.f, 1.f, 0.8f, false, core::DEV_PERCENT, nullptr},
		{"IL", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"AL", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},  // 0..1: CANOPEE's common Env Amt
		{"F Atk", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"F Decay", 0.f, 1.f, 0.65f, false, core::DEV_DIAL, nullptr},
		{"F Releas", 0.f, 1.f, 0.55f, false, core::DEV_DIAL, nullptr},
		{"Brill", 0.f, 1.f, 0.5f, false, core::DEV_BIPOLAR, nullptr},
		{"Noise", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Attack", 0.f, 1.f, 0.25f, false, core::DEV_DIAL, nullptr},
		{"Decay", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Sustain", 0.f, 1.f, 0.85f, false, core::DEV_DIAL, nullptr},
		{"Release", 0.f, 1.f, 0.6f, false, core::DEV_DIAL, nullptr},
		{"Spread", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Tune", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Level", 0.f, 1.f, 0.7f, false, core::DEV_PERCENT, nullptr},
		{"VelBrill", 0.f, 1.f, 0.3f, false, core::DEV_PERCENT, nullptr},
		{"Vel Lvl", 0.f, 1.f, 0.4f, false, core::DEV_PERCENT, nullptr},
		{"AT Brill", 0.f, 1.f, 0.6f, false, core::DEV_PERCENT, nullptr},
		{"AT Vib", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Vib Rate", 0.f, 1.f, 0.45f, false, core::DEV_DIAL, nullptr},
		{"Vib Dpth", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Ribbon", 1.f, 12.f, 5.f, true, core::DEV_NUMBER, nullptr},
		// (lot 0312) the rest of the CS-80's panel
		{"I ResH", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"II ResH", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"I Sine", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"II Sine", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"II PWM", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"PWM Spd", 0.f, 1.f, 0.575f, false, core::DEV_DIAL, nullptr},  // 2.1 Hz: the vibrato's rate of before
		{"Mix", 0.f, 1.f, 0.5f, false, core::DEV_BIPOLAR, nullptr},     // I .. II; the centre both at full
		{"Reso", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},        // the RESONANCE lever
		{"II Atk+", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"II Dec+", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"II Rel+", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"II AL+", -1.f, 1.f, 0.f, false, core::DEV_BIPOLAR, nullptr},
		{"Porta", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"P/G", 0.f, 1.f, 0.f, true, core::DEV_SWITCH, "PORTA|GLISS"},
		{"AT Lvl", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"PBend", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Ring", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"RingSpd", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"RingAtk", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"RingDec", 0.f, 1.f, 0.f, false, core::DEV_DIAL, nullptr},
		{"RingDep", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Tremolo", 0.f, 2.f, 0.f, true, core::DEV_SWITCH, "OFF|TREM|CHORUS"},
		{"TremSpd", 0.f, 1.f, 0.5f, false, core::DEV_DIAL, nullptr},
		{"TremDep", 0.f, 1.f, 0.5f, false, core::DEV_PERCENT, nullptr},
		{"Sub Func", 0.f, 4.f, 0.f, true, core::DEV_SWITCH, "SINE|SAW|INVSAW|SQUARE|NOISE"},
		{"Sub VCF", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"Sub VCA", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"AT Speed", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
		{"AT VCF", 0.f, 1.f, 0.f, false, core::DEV_PERCENT, nullptr},
	};
	static constexpr int kPages = 9;
	static constexpr const char* kPageNames[kPages] = {"LAYER I", "LAYER II", "FILTER EG", "AMP EG",   "TOUCH",
	                                                   "LAYERS+", "II ENV",   "RING+TREM", "SUB OSC"};
	// The five pages of before, their places kept; their empty eighth encoders
	// now hold RESO, MIX and AT LVL.
	static constexpr int kPageParams[kPages][8] = {
		{P_IWAVE, P_IPW, P_IPWM, P_IFEET, P_IHPF, P_ILPF, P_IRESO, P_ILEVEL},
		{P_IIWAVE, P_IIPW, P_DETUNE, P_IIFEET, P_IIHPF, P_IILPF, P_IIRESO, P_IILEVEL},
		{P_IL, P_AL, P_FATTACK, P_FDECAY, P_FRELEASE, P_BRILL, P_NOISE, P_RESO},
		{P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE, P_SPREAD, P_TUNE, P_LEVEL, P_MIX},
		{P_VELBRILL, P_VELLEVEL, P_ATBRILL, P_ATVIB, P_VIBRATE, P_VIBDEPTH, P_RIBBON, P_ATLEVEL},
		{P_IRESH, P_IIRESH, P_ISINE, P_IISINE, P_IIPWM, P_PWMSPD, P_PBEND, -1},
		{P_IIATK, P_IIDEC, P_IIREL, P_IIAL, P_PORTA, P_GLISS, -1, -1},
		{P_RING, P_RINGSPD, P_RINGATK, P_RINGDEC, P_RINGDEP, P_TREM, P_TREMSPD, P_TREMDEP},
		{P_SUBFUNC, P_SUBVCF, P_SUBVCA, P_ATSPEED, P_ATVCF, -1, -1, -1},
	};
	static constexpr int kFirst[8] = {P_DETUNE, P_ILPF, P_IILPF, P_BRILL, P_AL, P_FATTACK, P_ATBRILL, P_ATVIB};
	static constexpr int kKeep[2] = {P_TUNE, -1};
	static constexpr const char* kHint = "two layers a voice  pressure = bright+vibrato  SHIFT+strip = ribbon";
	static constexpr const char* kPressWhat = "each note: brighter (AT BRILL), vibrato (AT VIB)";
	static constexpr bool kPerVoice = true;
	static constexpr int kFactoryCount = 8;
	static constexpr ownpoly::Factory kFactory[kFactoryCount] = {
		{"Blade Brass", {{P_IWAVE, 1.f}, {P_IIWAVE, 1.f}, {P_DETUNE, 0.32f}, {P_ILPF, 0.42f}, {P_IILPF, 0.4f}, {P_IRESO, 0.18f}, {P_IL, 0.f}, {P_AL, 0.75f}, {P_FATTACK, 0.55f}, {P_FDECAY, 0.7f}, {P_ATTACK, 0.3f}, {P_RELEASE, 0.62f}, {P_ATBRILL, 0.65f}, {P_ATVIB, 0.55f}, {P_IIATK, 0.12f}, {P_PBEND, 0.15f}, {P_LEVEL, 0.55f}}},
		{"Vangelis Pad", {{P_IWAVE, 1.f}, {P_IIWAVE, 0.f}, {P_IIPW, 0.35f}, {P_IIFEET, 0}, {P_DETUNE, 0.4f}, {P_ILPF, 0.5f}, {P_IILPF, 0.45f}, {P_AL, 0.45f}, {P_FATTACK, 0.7f}, {P_FDECAY, 0.8f}, {P_ATTACK, 0.55f}, {P_RELEASE, 0.75f}, {P_VIBDEPTH, 0.08f}, {P_SPREAD, 0.8f}, {P_IIPWM, 0.3f}, {P_PWMSPD, 0.35f}, {P_TREM, 2.f}, {P_TREMSPD, 0.3f}, {P_TREMDEP, 0.6f}}},
		{"Sweep Strings", {{P_IWAVE, 1.f}, {P_IIWAVE, 1.f}, {P_IIFEET, 2}, {P_DETUNE, -0.25f}, {P_IHPF, 0.25f}, {P_IIHPF, 0.3f}, {P_ILPF, 0.55f}, {P_IILPF, 0.5f}, {P_IL, -0.3f}, {P_AL, 0.5f}, {P_FATTACK, 0.65f}, {P_ATTACK, 0.5f}, {P_RELEASE, 0.7f}, {P_IIRESO, 0.3f}, {P_IIRESH, 0.25f}, {P_IIATK, 0.15f}, {P_IIREL, 0.1f}}},
		{"Brass Stab", {{P_IWAVE, 1.f}, {P_IIWAVE, 1.f}, {P_DETUNE, 0.2f}, {P_ILPF, 0.35f}, {P_IILPF, 0.35f}, {P_AL, 0.9f}, {P_FATTACK, 0.2f}, {P_FDECAY, 0.5f}, {P_ATTACK, 0.08f}, {P_DECAY, 0.5f}, {P_SUSTAIN, 0.5f}, {P_RELEASE, 0.4f}, {P_VELBRILL, 0.6f}}},
		{"Square Choir", {{P_IWAVE, 0.f}, {P_IPWM, 0.4f}, {P_IIWAVE, 0.f}, {P_IIPW, 0.3f}, {P_DETUNE, 0.45f}, {P_ILPF, 0.5f}, {P_IILPF, 0.48f}, {P_AL, 0.3f}, {P_FATTACK, 0.6f}, {P_ATTACK, 0.5f}, {P_RELEASE, 0.7f}, {P_NOISE, 0.08f}, {P_IIPWM, 0.25f}, {P_LEVEL, 0.36f}}},
		{"CS Bell", {{P_IWAVE, 0.f}, {P_IPW, 0.15f}, {P_IIWAVE, 1.f}, {P_IIFEET, 2}, {P_DETUNE, 0.1f}, {P_IHPF, 0.35f}, {P_ILPF, 0.6f}, {P_IILPF, 0.65f}, {P_IIRESO, 0.55f}, {P_AL, 0.6f}, {P_FATTACK, 0.f}, {P_FDECAY, 0.5f}, {P_ATTACK, 0.f}, {P_DECAY, 0.62f}, {P_SUSTAIN, 0.f}, {P_RELEASE, 0.6f}, {P_RING, 0.35f}, {P_RINGSPD, 0.72f}}},
		{"Low Horn", {{P_IWAVE, 1.f}, {P_IFEET, 0}, {P_IIWAVE, 0.5f}, {P_DETUNE, 0.15f}, {P_ILPF, 0.32f}, {P_IILPF, 0.38f}, {P_IRESO, 0.3f}, {P_AL, 0.6f}, {P_FATTACK, 0.5f}, {P_ATTACK, 0.35f}, {P_RELEASE, 0.55f}, {P_ATBRILL, 0.8f}}},
		{"Breath Lead", {{P_IWAVE, 1.f}, {P_IIWAVE, 0.f}, {P_IIFEET, 2}, {P_DETUNE, 0.05f}, {P_ILPF, 0.48f}, {P_IILPF, 0.4f}, {P_NOISE, 0.15f}, {P_AL, 0.55f}, {P_FATTACK, 0.35f}, {P_ATTACK, 0.15f}, {P_RELEASE, 0.45f}, {P_ATVIB, 0.8f}, {P_IILEVEL, 0.5f}, {P_PORTA, 0.25f}}},
	};

	float v[P_COUNT] = {};
	float sr = 48000.f;
	hw::Synth synth;
	hw::Settings set;
	ownpoly::Rng rng;
	int slowCount = 0;
	float bendSemi = 0.f, ribbon = 0.f, ribbonFrom = -1.f;
	bool ribbonTouched = false;
	float outGain = 1.f, spread = 0.f;
	int key[kVoices];  // the note each voice of the replica holds, for the pressure
	// (lot1512 son, 10) VEL / ENV routes voice by voice on the LPF and LEVEL of both channels
	ownpoly::VoiceMod vm;
	static bool voiceParam(int p) { return p == P_ILPF || p == P_IILPF || p == P_ILEVEL || p == P_IILEVEL; }
	static bool noteParam(int p) { return p == ownpoly::VP_PITCH || p == ownpoly::VP_GAIN || p == P_TUNE || p == P_IRESO || p == P_IIRESO; }  // (parnote)
	void voiceOffsets() {
		synth.vOffOn = vm.count > 0;
		if (!synth.vOffOn)
			return;
		static constexpr int kP[4] = {P_ILPF, P_IILPF, P_ILEVEL, P_IILEVEL};
		vm.amps();
		for (int i = 0; i < kVoices; i++) {
			for (int k = 0; k < 4; k++)
				synth.vOff[i][k] = vm.offset(i, kP[k]);
			synth.vSemi[i] = vm.noteMask ? vm.semis(i, P_TUNE) : 0.f;  // (parnote)
			synth.vGain[i] = vm.ampTo[i];
			synth.vReso[i][0] = vm.offset(i, P_IRESO);
			synth.vReso[i][1] = vm.offset(i, P_IIRESO);
		}
	}

	Engine() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = kParams[i].def;
		for (int& k : key)
			k = -1;
		set.spread = 1.f;
		set.mixBoth = true;
		derive();
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		synth.setSampleRate(sr);
	}
	/// The times of before (2 ms .. 8 s, equal ratios).
	static float seconds(float x) { return 0.002f * std::pow(4000.f, clamp01(x)); }
	int iv(int p) const { return static_cast<int>(std::lround(clampf(v[p], kParams[p].lo, kParams[p].hi))); }

	void noteOn(int k, int velocity) {
		derive();
		float vel = clampf(static_cast<float>(velocity) / 127.f, 0.f, 1.f);
		int at = synth.noteOn(k, static_cast<float>(k - 60), vel, set);
		if (at >= 0) {
			key[at] = k;
			vm.start(at, velocity);  // (lot1512 son, 10)
			voiceOffsets();
		}
	}
	void noteOff(int k) { synth.noteOff(k, set); }
	void allOff() { synth.allOff(set); }
	int gated() const { return synth.gated(); }
	void bend(float semis) { bendSemi = semis; }
	/// The ribbon: from where the finger lands, back home when it lets go.
	void strip(bool touched, float x) {
		if (!touched) {
			ribbonTouched = false;
			ribbonFrom = -1.f;
			ribbon = 0.f;
			return;
		}
		if (x < 0.f) {  // the touch itself: the next position is the start
			ribbonTouched = true;
			ribbonFrom = -1.f;
			return;
		}
		if (ribbonFrom < 0.f)
			ribbonFrom = x;
		ribbon = 2.f * (x - ribbonFrom) * static_cast<float>(iv(P_RIBBON));
	}

	/// The params as the replica's settings. The laws of before are kept where a
	/// param existed (its old patches sound where they sounded, or closer to the
	/// machine), the replica's own laws for the rest (cs80hw/Panel.hpp).
	void derive() {
		auto c = [this](int p) { return clampf(v[p], kParams[p].lo, kParams[p].hi); };
		for (int ch = 0; ch < 2; ch++) {
			hw::Channel& h = set.ch[ch];
			const bool two = ch == 1;
			const float wave = clamp01(c(two ? P_IIWAVE : P_IWAVE));
			h.saw = wave;
			h.square = 1.f - wave;
			// PW: the square of before went both ways from 50 %; the CS-80's is
			// 50 .. 90 %, the same sound for the same width either way.
			h.pw = clamp01(std::fabs(0.9f * (c(two ? P_IIPW : P_IPW) - 0.5f)) / 0.4f);
			h.pwm = c(two ? P_IIPWM : P_IPWM);
			h.pwmHz = hw::pwmHz(c(P_PWMSPD));
			h.feetSemis = kFeetSemis[iv(two ? P_IIFEET : P_IFEET)];
			h.noise = c(P_NOISE);
			h.hpf = c(two ? P_IIHPF : P_IHPF);
			h.lpf = c(two ? P_IILPF : P_ILPF);
			h.resL = c(two ? P_IIRESO : P_IRESO);
			h.resH = c(two ? P_IIRESH : P_IRESH);
			h.sine = c(two ? P_IISINE : P_ISINE);
			h.vcfLevel = 1.f;
			h.level = c(two ? P_IILEVEL : P_ILEVEL);
			h.il = c(P_IL);
			h.al = clamp01(c(P_AL) + (two ? c(P_IIAL) : 0.f));
			h.fA = seconds(c(P_FATTACK));
			h.fD = 4.6f * seconds(c(P_FDECAY));
			h.fR = 4.6f * seconds(c(P_FRELEASE));
			auto off = [&](int p, int o) { return clamp01(c(p) + (two ? c(o) : 0.f)); };
			// The amp envelope of before: its attack a one-pole of 0.6 x the time
			// toward 1.2 (1.07 x the time to the top), its stages one-poles of the
			// time (4.6 x it to -40 dB).
			h.a = 1.07f * seconds(off(P_ATTACK, P_IIATK));
			h.d = 4.6f * seconds(off(P_DECAY, P_IIDEC));
			h.s = c(P_SUSTAIN);
			h.r = 4.6f * seconds(off(P_RELEASE, P_IIREL));
			h.initBrill = c(P_VELBRILL);
			// VEL LVL: the replica's INITIAL LEVEL only adds (up to twice the level
			// for the hardest strike); half of it here, so that a sound of before
			// keeps its loudness within about 2 dB.
			h.initLevel = 0.5f * c(P_VELLEVEL);
			h.afterBrill = c(P_ATBRILL);
			h.afterLevel = c(P_ATLEVEL);
		}
		set.mix = c(P_MIX);
		set.mixBoth = true;
		set.detuneSemis = 0.25f * c(P_DETUNE);
		set.tuneSemis = c(P_TUNE) + bendSemi;
		// (corr melodie, M18) II detuned in unison or octaves with I: both
		// channels half the detune under, the pair centred on the note (+2..+5
		// cents before, against an engine that does not detune).
		if (static_cast<int>(kFeetSemis[iv(P_IIFEET)] - kFeetSemis[iv(P_IFEET)]) % 12 == 0)
			set.tuneSemis -= 0.5f * set.detuneSemis;
		set.brilliance = c(P_BRILL);
		set.resonance = c(P_RESO);
		// The vibrato of before: +-0.5 semitone at the top of VIB DPTH, the same
		// for AT VIB pressed to the bottom; the replica's lever is squared and
		// gives +-12 semitones at its top.
		set.subVco = std::sqrt(c(P_VIBDEPTH) * 0.5f / hw::kSubVcoSemis);
		set.touchVco = std::sqrt(c(P_ATVIB) * 0.5f / hw::kSubVcoSemis);
		set.subHz = 0.5f * std::pow(24.f, c(P_VIBRATE));  // 0.5 .. 12 Hz, as before
		set.subFunction = iv(P_SUBFUNC);
		set.subVcf = c(P_SUBVCF);
		set.subVca = c(P_SUBVCA);
		set.touchSpeed = c(P_ATSPEED);
		set.touchVcf = c(P_ATVCF);
		set.touchPitchbend = c(P_PBEND);
		set.ringMod = c(P_RING);
		set.ringHz = hw::ringHz(c(P_RINGSPD));
		set.ringAttack = 0.001f * std::pow(1000.f, c(P_RINGATK));
		set.ringDecay = 0.01f * std::pow(1000.f, c(P_RINGDEC));
		set.ringDepth = c(P_RINGDEP);
		set.tremolo = iv(P_TREM);
		set.tremSpeed = c(P_TREMSPD);
		set.tremDepth = c(P_TREMDEP);
		set.glide = c(P_PORTA) <= 0.f ? 0.f : 0.02f * std::pow(500.f, c(P_PORTA));
		set.glissando = iv(P_GLISS) == 1;
		set.ribbonSemis = ribbon;
		set.volume = 1.f;
		// 1.3 (1.15 before): the cutoffs now follow the keys whole (half before),
		// a chord under C4 is darker and was 1 to 1.5 dB lower.
		outGain = 1.3f * c(P_LEVEL);
		spread = 0.6f * c(P_SPREAD);
	}

	void process(const canopee::Pressure& p, float& l, float& r) {
		if (--slowCount <= 0) {
			slowCount = 16;
			derive();
			vm.tick(16.f / sr);  // (lot1512 son, 10) each voice's ENV, its offsets (none: nothing)
			voiceOffsets();
			for (int i = 0; i < kVoices; i++) {
				const hw::Voice& vo = synth.voice[i];
				int k = vo.gate ? key[i] : -1;
				synth.pressureVoice(i, k >= 0 && k < 128 ? p.note[k] : 0.f);
			}
		}
		// SPREAD: channel I to the left, II to the right, as before; the tremolo
		// makes its own stereo from the mix and takes the place of it.
		set.split = set.tremolo == hw::TREM_OFF ? spread : 0.f;
		synth.process(set, l, r);
		l *= outGain;
		r *= outGain;
		l = std::isfinite(l) ? 10.f * ownpoly::fastTanh(l * 0.1f) : 0.f;
		r = std::isfinite(r) ? 10.f * ownpoly::fastTanh(r * 0.1f) : 0.f;
	}
	bool valueText(int id, char* out, size_t size) const {
		switch (id) {
			case P_DETUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 25.f))); return true;
			case P_TUNE: std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(v[id] * 100.f))); return true;
			case P_RIBBON: std::snprintf(out, size, "+-%dst", iv(id)); return true;
			case P_IWAVE:
			case P_IIWAVE: {
				float x = v[id];
				std::snprintf(out, size, "%s", x < 0.1f ? "SQUARE" : (x > 0.9f ? "SAW" : "SQ+SAW"));
				return true;
			}
			case P_ILPF:
			case P_IILPF:
			case P_IHPF:
			case P_IIHPF: {
				float hz = 20.f * std::exp2(10.f * clamp01(v[id]));
				std::snprintf(out, size, hz < 1000.f ? "%.0fHz" : "%.1fk", static_cast<double>(hz < 1000.f ? hz : hz / 1000.f));
				return true;
			}
			case P_RINGSPD:
			case P_PWMSPD: {
				float hz = id == P_RINGSPD ? hw::ringHz(clamp01(v[id])) : hw::pwmHz(clamp01(v[id]));
				std::snprintf(out, size, hz < 10.f ? "%.1fHz" : "%.0fHz", static_cast<double>(hz));
				return true;
			}
			case P_PORTA: {
				if (v[id] <= 0.f) {
					std::snprintf(out, size, "OFF");
					return true;
				}
				float s = 0.02f * std::pow(500.f, clamp01(v[id])) * 12.f / 61.f;  // an octave
				std::snprintf(out, size, s < 1.f ? "%.0fms/8" : "%.1fs/8", static_cast<double>(s < 1.f ? s * 1000.f : s));
				return true;
			}
			case P_MIX: {
				float m = clamp01(v[id]);
				std::snprintf(out, size, m < 0.02f ? "I" : (m > 0.98f ? "II" : (std::fabs(m - 0.5f) < 0.02f ? "I+II" : "%s%d")),
				              m < 0.5f ? "I " : "II ", static_cast<int>(std::lround(std::fabs(m - 0.5f) * 200.f)));
				return true;
			}
			default: return false;
		}
	}

	// --- GEN and MUTATE ------------------------------------------------------------------
	void gen(uint32_t seed, int role) {
		rng.s = seed * 2654435761u + 0x0C580000u;
		if (!rng.s)
			rng.s = 1;
		v[P_IWAVE] = rng.uni() < 0.7f ? 1.f : rng.in(0.f, 0.6f);
		v[P_IIWAVE] = rng.uni() < 0.5f ? 1.f : rng.in(0.f, 0.6f);
		v[P_IPW] = rng.in(0.2f, 0.6f);
		v[P_IIPW] = rng.in(0.2f, 0.6f);
		v[P_IPWM] = rng.uni() < 0.3f ? rng.in(0.1f, 0.4f) : 0.f;
		v[P_DETUNE] = rng.in(0.1f, 0.45f) * (rng.uni() < 0.5f ? -1.f : 1.f);
		v[P_IIFEET] = static_cast<float>(rng.uni() < 0.7f ? 1 : (rng.uni() < 0.5f ? 0 : 2));
		v[P_IHPF] = rng.in(0.f, 0.2f);
		v[P_IIHPF] = rng.in(0.f, 0.25f);
		v[P_IRESO] = rng.in(0.f, 0.35f);
		v[P_IIRESO] = rng.in(0.f, 0.35f);
		v[P_SPREAD] = rng.in(0.3f, 0.8f);
		v[P_ATBRILL] = rng.in(0.4f, 0.8f);
		v[P_ATVIB] = rng.in(0.3f, 0.7f);
		v[P_VIBRATE] = rng.in(0.35f, 0.55f);
		// (lot 0312) the CS-80's own colours, drawn now and then
		v[P_IIRESH] = rng.uni() < 0.25f ? rng.in(0.1f, 0.4f) : 0.f;
		v[P_IIATK] = rng.uni() < 0.4f ? rng.in(-0.1f, 0.2f) : 0.f;
		switch (role) {
			case ownpoly::R_BRASS:  // the Blade Runner swell
				v[P_IWAVE] = v[P_IIWAVE] = 1.f;
				v[P_ILPF] = rng.in(0.36f, 0.46f);
				v[P_IILPF] = rng.in(0.36f, 0.46f);
				v[P_IL] = rng.in(-0.1f, 0.1f);
				v[P_AL] = rng.in(0.6f, 0.9f);
				v[P_FATTACK] = rng.in(0.45f, 0.65f);
				v[P_FDECAY] = rng.in(0.6f, 0.8f);
				v[P_ATTACK] = rng.in(0.2f, 0.4f);
				v[P_RELEASE] = rng.in(0.5f, 0.68f);
				v[P_PBEND] = rng.uni() < 0.4f ? rng.in(0.05f, 0.2f) : 0.f;
				break;
			case ownpoly::R_PLUCK:
			case ownpoly::R_KEYS:
			case ownpoly::R_BELL:
			case ownpoly::R_BASS:
				v[P_ILPF] = rng.in(0.4f, 0.6f);
				v[P_IILPF] = rng.in(0.4f, 0.65f);
				v[P_AL] = rng.in(0.5f, 0.9f);
				v[P_FATTACK] = 0.f;
				v[P_FDECAY] = rng.in(0.4f, 0.6f);
				v[P_ATTACK] = 0.f;
				v[P_DECAY] = rng.in(0.5f, 0.65f);
				v[P_SUSTAIN] = rng.in(0.f, 0.3f);
				v[P_RELEASE] = rng.in(0.45f, 0.62f);
				v[P_VELBRILL] = rng.in(0.4f, 0.8f);
				if (role == ownpoly::R_BELL && rng.uni() < 0.5f) {
					v[P_RING] = rng.in(0.2f, 0.5f);
					v[P_RINGSPD] = rng.in(0.6f, 0.8f);
				}
				break;
			case ownpoly::R_LEAD:
				v[P_ILPF] = rng.in(0.45f, 0.6f);
				v[P_IILPF] = rng.in(0.4f, 0.55f);
				v[P_AL] = rng.in(0.4f, 0.7f);
				v[P_FATTACK] = rng.in(0.2f, 0.45f);
				v[P_ATTACK] = rng.in(0.05f, 0.25f);
				v[P_RELEASE] = rng.in(0.35f, 0.55f);
				v[P_NOISE] = rng.uni() < 0.4f ? rng.in(0.05f, 0.2f) : 0.f;
				v[P_ATVIB] = rng.in(0.6f, 0.9f);
				v[P_PORTA] = rng.uni() < 0.5f ? rng.in(0.15f, 0.35f) : 0.f;
				break;
			default:  // pad, strings, texture, fx
				v[P_ILPF] = rng.in(0.45f, 0.6f);
				v[P_IILPF] = rng.in(0.42f, 0.58f);
				v[P_IL] = rng.in(-0.3f, 0.1f);
				v[P_AL] = rng.in(0.2f, 0.6f);
				v[P_FATTACK] = rng.in(0.55f, 0.8f);
				v[P_FDECAY] = rng.in(0.65f, 0.85f);
				v[P_ATTACK] = rng.in(0.45f, 0.65f);
				v[P_RELEASE] = rng.in(0.6f, 0.8f);
				v[P_VIBDEPTH] = rng.uni() < 0.4f ? rng.in(0.03f, 0.12f) : 0.f;
				if (rng.uni() < 0.5f) {
					v[P_TREM] = 2.f;
					v[P_TREMDEP] = rng.in(0.3f, 0.7f);
				}
				break;
		}
	}
	void mutate(uint32_t seed, float amount) { canopee::mutateOwn(*this, seed, amount); }
};

}  // namespace cs80

namespace canopee {
inline std::unique_ptr<Host> makeCs80Host(int id) { return std::make_unique<OwnHost<cs80::Engine>>(id); }
}  // namespace canopee
