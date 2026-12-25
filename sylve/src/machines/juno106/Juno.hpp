// The Juno-106 as a whole: six voices and what they share (LFO, bender,
// portamento, key assigner, high-pass filter, VCA level, chorus, volume).
// Free of <rack.hpp>. Sources: see Voice.hpp and Chorus.hpp.
#pragma once
#include "Chorus.hpp"
#include "Voice.hpp"

namespace juno {

// LFO [FW $074E-$07A0]: a 13-bit number goes up and down between 0 and $1FFF
// by lfoSpeedCoef() per turn of the loop, stopping dead on each end, and a
// sign bit turns over each time it comes back to 0: a triangle. One period is
// four sweeps of ceil(8192 / coef) turns: 0.036 Hz at 0 (6556 turns), 29.5 Hz
// at 10 (8 turns) ([SN p.1]: 0.1 to 30 Hz). [KR106 KR106LFO.h] checked the
// formula against a real instrument within 1 %.
static constexpr int kLfoTop = 0x1fff;
// LFO on the DCO: (depth * triangle / 256) / 8, in 256ths of a semitone,
// i.e. 254 * 8191 / 256 / 8 = 1015 at most, +/-3.96 semitones [FW $032D-$034F]
// ([SN p.1]: +/-400 cents). The LFO lever of the bender section adds to the
// same depth, on the same scale, without waiting for the delay
// [FW $0333, $0726-$070A].
// Bender on the DCO: sensitivity * lever * 1.754 / 4096 semitones, 11.97 at
// most [FW $0689-$06AD] ([SN p.1]: +/-1200 cents).
static constexpr float kBendOctaves = 11.97f / 12.f;
// Rear TUNE knob: up to 127 / 256 of a semitone each way [FW $03AD-$03B8,
// $070C-$0721] ([SN p.1]: +/-50 cents).
static constexpr float kTuneOctaves = 127.f / 256.f / 12.f;
// High-pass filter [SN p.15]: IC3 (4052) sends the sound through C11 4700 pF
// or C10 0.015 uF into the 47k of the summing amplifier IC4a (R28, R26), or
// straight into it (R27), or straight (R25) plus a bass channel (R24 220k).
//   3: 1 / (2 pi 47k 4700 pF) = 720 Hz      2: 1 / (2 pi 47k 0.015 uF) = 226 Hz
//   1: flat
//   0: the bass channel is IC4b. Its input, C9 0.047 uF across R22 47k into C8
//      0.01 uF, is (1 + s R22 C9) / (1 + s R22 (C9 + C8)): 1 at the bottom,
//      0.825 above 59.4 Hz. Its gain is 1 + R18 / R19 = 11, falling to 1 above
//      1 / (2 pi R18 C6) = 72.3 Hz (R18 100k, C6 0.022 uF, R19 10k). Added
//      through 47k / 220k = 0.214: +10.5 dB at the bottom, +1.4 dB at the top.
static constexpr float kHpfHz[4] = {72.3f, 0.f, 225.8f, 720.5f};
static constexpr float kBassInputHz = 59.4f, kBassInputHigh = 47.f / 57.f;
static constexpr float kBassGain = 10.f, kBassMix = 47.f / 220.f;
// Volts for one sawtooth with the VCA wide open and VOLUME at 10 (est.). With
// the defaults (VCA LEVEL 5, VOLUME 7) a single voice peaks a little under 1 V
// and the chords of the built-in sounds around 5 V. The chorus adds its
// delayed copy to the dry sound, so a sound with chorus is up to twice as
// high; the scale was 7.5 V when the chorus kept the level constant.
static constexpr float kVolts = 5.f;
// OUTPUT LEVEL switch of the rear panel, L / M / H: -30, -15 and 0 dBm
// [SN p.1, "Audio output"].
static constexpr float kLevelSwitch[3] = {0.031623f, 0.177828f, 1.f};
// The patch points of Rack. Audio taken from inside a voice, or sent into one:
// volts for one sawtooth, which is 1 in the voice. The built-in sounds mix
// about two of them (sawtooth, pulse and sub-oscillator, up to 2.4), so that a
// voice peaks around 5 V, between 2.4 and 6.1 V for the sixteen of them.
// Control voltages: 10 V for the whole of an envelope or of a gain, 5 V for
// the peak of the LFO.
static constexpr float kTapVolts = 2.5f, kEnvVolts = 10.f, kLfoVolts = 5.f;
// The CHORUS RATE cable: so many octaves each way at most.
static constexpr float kChorusRateOctaves = 5.f;

enum Slider {
	S_LFO_RATE,
	S_LFO_DELAY,
	S_DCO_LFO,
	S_DCO_PWM,
	S_SUB,
	S_NOISE,
	S_VCF_FREQ,
	S_VCF_RES,
	S_VCF_ENV,
	S_VCF_LFO,
	S_VCF_KYBD,
	S_VCA_LEVEL,
	S_ATTACK,
	S_DECAY,
	S_SUSTAIN,
	S_RELEASE,
	S_COUNT
};

/** A sound: what the patch memory of the instrument stores. Sliders are 0..1. */
struct Patch {
	float s[S_COUNT] = {0.5f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.6f, 0.f, 0.3f, 0.f, 0.5f, 0.5f, 0.f, 0.4f, 0.7f, 0.2f};
	uint8_t range = 1;       // 0 = 16', 1 = 8', 2 = 4'
	uint8_t pulse = 0, saw = 1;
	uint8_t pwmManual = 0;   // PWM switch: 0 = LFO, 1 = MAN
	uint8_t hpf = 1;         // 0..3
	uint8_t envInverted = 0; // VCF ENV polarity switch
	uint8_t vcaGate = 0;     // VCA switch: 0 = ENV, 1 = GATE
	uint8_t chorus = 0;      // bit 0 = I, bit 1 = II
};

/** The controls of the left-hand block and of the rear panel: they belong to
the performance, not to the patch. */
struct Controls {
	float volume = 0.7f;
	float portamento = 0.f;
	bool portamentoOn = false;
	float bend = 0.f;        // the lever, -1..1
	float bendDco = 0.3f, bendVcf = 0.f, bendLfo = 0.3f;
	float lfoTrig = 0.f;     // the lever pushed away: 1
	float tune = 0.f;        // -1..1
	bool hold = false;       // PEDAL HOLD
	int poly = 1;            // POLY 1 or POLY 2
	int level = 2;           // OUTPUT LEVEL switch
};

/** What Rack adds: one voice per channel of a polyphonic cable, and two
control voltages on the cutoff and on the LFO rate, then six more that each add
to a slider: 10 V for its whole travel, the sum kept within the travel. */
struct CvIn {
	bool on = false;         // GATE is patched: the cable plays the voices
	int channels = 0;
	float pitch[kVoices] = {};
	float gate[kVoices] = {};
	float vcf = 0.f;         // V/oct on the cutoff
	float lfoRate = 0.f;     // V/oct on the LFO rate
	// Added to a slider, 0.1 per volt. RES and PWM are analog on the
	// instrument and are followed at audio rate; ENV, ATTACK and RELEASE are
	// computed by the CPU and are read once per turn of its loop.
	float res = 0.f, env = 0.f, pwm = 0.f;
	float attack = 0.f, release = 0.f;
	// A gate on the chorus: patched, it decides whether chorus I is on (the
	// II of the button stays); the memory of the sound is not touched.
	bool chorusOn = false;
	float chorus = 0.f;

	// --- The patch points added after those. As they are here, nothing is
	// patched and the engine plays what it played before they existed. ---
	// V/oct on the cutoff of each voice, added to `vcf`: the VCF FREQ cable
	// when it is polyphonic.
	float vcfVoice[kVoices] = {};
	// Audio into the mixer of each voice, before its filter, 2.5 V = one
	// sawtooth (kTapVolts). A mono cable is copied to the six by the module: it then
	// reaches the filters as the noise source of the instrument does.
	float audio[kVoices] = {};
	// A second gain on each VCA, 10 V = 1 (what it is with no cable).
	bool vcaOn = false;
	float vca[kVoices] = {};
	// A voltage that stands in for the envelope of each voice, 10 V = its top,
	// towards the VCA and the filter alike, followed at audio rate.
	bool envOn = false;
	float envIn[kVoices] = {};
	// Added to the D and S sliders, 0.1 per volt, read once per turn.
	float decay = 0.f, sustain = 0.f;
	// A rising edge (1 V) puts the LFO back at the start of its triangle.
	float lfoReset = 0.f;
	// V/oct on the rate of the chorus LFO, +/-5 octaves.
	float chorusRate = 0.f;
	// Audio into the chorus, with the sound of the voices, on the scale of the
	// outputs: 5 V (kVolts) = one sawtooth with the VCA wide open.
	float chorusIn = 0.f;
	// A cable is on the DCO tap: the six oscillators run on when silent.
	bool runVoices = false;
};

/** A slider moved by a control voltage: 10 V is its whole travel. */
inline float withCv(float slider, float volts) {
	return clampf(slider + 0.1f * sane(volts), 0.f, 1.f);
}

struct Hpf {
	OnePole lp, bassIn;
	int position = -1;
	void set(int p, float sampleRate) {
		p = std::max(0, std::min(3, p));
		if (p != position) {
			position = p;
			if (p != 1)
				lp.set(kHpfHz[p], sampleRate);
			bassIn.set(kBassInputHz, sampleRate);
		}
	}
	void reset() {
		lp.reset();
		bassIn.reset();
	}
	float process(float x) {
		if (position == 1)
			return x;
		if (position == 0) {
			float u = kBassInputHigh * x + (1.f - kBassInputHigh) * bassIn.lowpass(x);
			return x + kBassMix * (u + kBassGain * lp.lowpass(u));
		}
		return x - lp.lowpass(x);
	}
};

struct Engine {
	float sampleRate = 48000.f;
	Voice voices[kVoices];
	Common common;
	Chorus chorus;
	Hpf hpf;

	float s[S_COUNT] = {};            // sliders, slewed
	float sawLevel = 0.f, pulseLevel = 0.f;
	float bend = 0.f;
	float smooth = 1.f;
	float envKey[4] = {-1.f, -1.f, -1.f, -1.f};
	bool first = true;

	// The loop of the CPU
	float turn = 1.f;                 // fraction of a turn elapsed
	float turnStep = 0.f;             // turns per sample
	int lfoValue = 0;                 // 0..$1FFF
	int lfoFlag = 0;                  // bit 0: going down, bit 1: negative half
	int lfoCoef = 1;
	int delayStage = 2;               // 0 silence, 1 fade-in, 2 full depth
	int holdoff = 0, ramp = 0;
	bool armed = true;                // no key was down at the last turn
	int lfoDepth = 255;               // 0..255, what the delay lets through
	int trigRamp = 0;                 // the LFO lever comes in over a few turns
	float lfoTriangle = 0.f;          // -1..1, before the delay
	float lfoOut = 0.f;               // after the delay, for the tests
	float lfoHz = 0.f;                // for the tests

	uint32_t noiseState = 0x1234ABCDu;
	uint64_t clock = 1;
	bool cvMode = false;
	bool held = false;
	float pwmSweep = 1.f;             // what the PWM switch and the LFO make of the slider
	bool chorusGate = false;          // the CHORUS cable, after its Schmitt trigger
	int chorusMode = 0;               // what the chorus plays: the buttons, or the cable
	bool lfoResetHigh = false;        // the LFO RESET cable, after its Schmitt trigger

	// Taps: read by the module, never by the sound.
	float lfoCv = 0.f;                // the triangle before the delay, -1..1, through the lag of a control voltage
	float tapDry = 0.f;               // volts: the sum of the voices as it enters the chorus, at the level of the outputs

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		float dt = 1.f / sampleRate;
		common.sampleRate = sampleRate;
		common.vcfLag = lagCoef(kVcfLag, dt);
		common.vcaLag = lagCoef(kVcaLag, dt);
		turnStep = dt / kTick;
		smooth = lagCoef(0.005f, dt);
		chorus.setSampleRate(sampleRate);
		hpf.position = -1;
		envKey[0] = -1.f;
		reset();
	}

	void reset() {
		for (Voice& v : voices)
			v.reset();
		chorus.reset();
		hpf.reset();
		turn = 1.f;
		lfoValue = 0;
		lfoFlag = 0;
		delayStage = 2;
		holdoff = ramp = 0;
		armed = true;
		lfoDepth = 255;
		trigRamp = 0;
		lfoTriangle = lfoOut = 0.f;
		first = true;
		held = false;
		lfoResetHigh = false;
		lfoCv = tapDry = 0.f;
	}

	// --- Taps -----------------------------------------------------------------

	/** The pitch the DCO of a voice is playing, 1 V/oct, 0 V = C4: the key
	after the portamento, with the range, the tuning, the bender and the
	vibrato. */
	float tapPitch(int v) const {
		return clampf(voices[v].pitch + common.pitchOffset, kPitchMin, kPitchMax) + common.range;
	}
	/** The envelope of a voice, 0..10 V. */
	float tapEnv(int v) const {
		return voices[v].envCv * kEnvVolts;
	}
	/** The highest of the six envelopes, 0..10 V. */
	float tapEnvMax() const {
		float m = 0.f;
		for (const Voice& v : voices)
			m = std::max(m, v.envCv);
		return m * kEnvVolts;
	}

	// --- Key assigner -------------------------------------------------------

	/** POLY 1 gives a new key the voice that has been silent the longest, so
	that the releases ring on; POLY 2 gives it the first free voice, which cuts
	the release of the previous note short (meant for the portamento). With six
	keys down, the oldest one gives way. A key struck again keeps its voice. */
	int pick(int note, int poly) const {
		for (int v = 0; v < kVoices; v++)
			if (voices[v].note == note)
				return v;
		int best = -1;
		for (int v = 0; v < kVoices; v++) {
			if (voices[v].gate)
				continue;
			if (poly == 2)
				return v;
			if (best < 0 || voices[v].offTime < voices[best].offTime)
				best = v;
		}
		if (best >= 0)
			return best;
		best = 0;
		for (int v = 1; v < kVoices; v++)
			if (voices[v].onTime < voices[best].onTime)
				best = v;
		return best;
	}

	/** `note` is a MIDI note number; 60 is C4, 0 V. Returns the voice. */
	int noteOn(int note, int poly = 1) {
		if (cvMode)
			return -1;
		note = std::max(0, std::min(127, note));
		int i = pick(note, poly);
		Voice& v = voices[i];
		v.note = note;
		v.keyDown = true;
		v.target = (note - 60) / 12.f;
		v.onTime = clock++;
		v.retrigger();
		return i;
	}

	void noteOff(int note) {
		if (cvMode)
			return;
		for (Voice& v : voices) {
			if (v.note == note && v.keyDown) {
				v.keyDown = false;
				if (!held) {
					v.setGate(false);
					v.offTime = clock++;
				}
			}
		}
	}

	void allNotesOff() {
		for (Voice& v : voices) {
			v.keyDown = false;
			v.note = -1;
			if (v.gate) {
				v.setGate(false);
				v.offTime = clock++;
			}
		}
	}

	int gatedVoices() const {
		int n = 0;
		for (const Voice& v : voices)
			n += v.gate;
		return n;
	}

	// --- The loop of the CPU ------------------------------------------------

	/** Frequency of the LFO for a step per turn. */
	static float lfoFrequency(int coef) {
		int sweep = (kLfoTop + coef) / coef;  // ceil(8192 / coef)
		return 1.f / (4.f * sweep * kTick);
	}

	/** One turn: the LFO and its delay, what the six voices share, the six
	envelopes and their control voltages. */
	void tick(const Patch& p, const Controls& c, const CvIn& in) {
		// --- Envelope times [FW $0503-$0534]: the sliders, and their cables ---
		float attack = withCv(p.s[S_ATTACK], in.attack), release = withCv(p.s[S_RELEASE], in.release);
		// Without their cables D and S are the sliders themselves, untouched.
		float decay = in.decay != 0.f ? withCv(p.s[S_DECAY], in.decay) : p.s[S_DECAY];
		float sustain = in.sustain != 0.f ? withCv(p.s[S_SUSTAIN], in.sustain) : p.s[S_SUSTAIN];
		if (attack != envKey[0] || decay != envKey[1] || sustain != envKey[2] || release != envKey[3]) {
			envKey[0] = attack;
			envKey[1] = decay;
			envKey[2] = sustain;
			envKey[3] = release;
			common.rates.set(envKey[0], envKey[1], envKey[2], envKey[3]);
		}

		// --- LFO delay [FW $030D-$039F] ---
		// It starts over when a key goes down with none held (HOLD counts as
		// held), and goes on running whatever the keys do afterwards.
		if (gatedVoices() == 0) {
			armed = true;
		}
		else if (armed) {
			armed = false;
			holdoff = ramp = 0;
			delayStage = 0;
		}
		int delay = sliderByte(p.s[S_LFO_DELAY]);
		if (delayStage == 0) {
			holdoff += kEnvAttack[delay];
			if (holdoff >= 0x4000)
				delayStage = 1;
		}
		if (delayStage == 0) {
			lfoDepth = 0;
		}
		else if (delayStage == 1) {
			ramp += kLfoRamp[delay >> 4];
			if (ramp > 0xffff) {
				delayStage = 2;
				lfoDepth = 255;
			}
			else {
				lfoDepth = ramp >> 8;
			}
		}
		else {
			lfoDepth = 255;
		}

		float sign = (lfoFlag & 2) ? -1.f : 1.f;
		lfoTriangle = sign * lfoValue * (1.f / kLfoTop);
		lfoOut = lfoTriangle * lfoDepth * (1.f / 255.f);

		// --- DCO: tune, bender, LFO [FW $032D-$034F, $03AD-$03D5] ---
		int amount = (lfoDepthCoef(sliderByte(s[S_DCO_LFO])) * lfoDepth) >> 8;
		float trig = clampf(c.lfoTrig, 0.f, 1.f);
		trigRamp = trig > 0.f ? std::min(255, trigRamp + 10) : 0;
		amount += (int) (std::min(255.f * clampf(c.bendLfo, 0.f, 1.f), (float) trigRamp) * trig);
		amount = std::min(255, amount);
		int lfoPitch = ((amount * lfoValue) >> 8) >> 3;  // 256ths of a semitone
		common.pitchOffset = clampf(c.tune, -1.f, 1.f) * kTuneOctaves
			+ bend * clampf(c.bendDco, 0.f, 1.f) * kBendOctaves
			+ sign * lfoPitch * (1.f / (256.f * 12.f));
		common.range = (float) std::min<int>(p.range, 2) - 1.f;

		// --- Portamento [FW $06E7-$06F2] ---
		int porta = c.portamentoOn ? kPortamento[sliderByte(c.portamento)] : 0;
		common.glide = porta * (1.f / (256.f * 12.f)) * turnStep;

		// --- PWM [FW $0761-$0788] ---
		// In LFO mode the width follows the LFO itself, not its delayed copy.
		float sweep = p.pwmManual ? 1.f : 0.5f - 0.5f * lfoTriangle;
		pwmSweep = sweep;
		common.width = withCv(s[S_DCO_PWM], in.pwm) * (254.f / 256.f) * sweep;

		// --- VCF [FW $04D5-$04F6] ---
		float lfoVcf = s[S_VCF_LFO] * 254.f * lfoDepth * (1.f / 256.f) * lfoValue * (1.f / 512.f);
		common.vcfBase = s[S_VCF_FREQ] * kSliderMax
			+ sign * lfoVcf
			+ bend * clampf(c.bendVcf, 0.f, 1.f) * kVcfBendDac;
		common.envAmount = withCv(s[S_VCF_ENV], in.env) * 254.f * (p.envInverted ? -1.f : 1.f);
		common.keyFollow = s[S_VCF_KYBD] * 254.f;
		common.vcaGate = p.vcaGate != 0;

		for (Voice& v : voices)
			v.tick(common);

		// --- LFO [FW $074E-$07A0] ---
		float rate = lfoSpeedCoef(sliderByte(p.s[S_LFO_RATE])) * std::exp2(sane(in.lfoRate));
		lfoCoef = (int) clampf(std::round(rate), 1.f, (float) kLfoTop);
		lfoHz = lfoFrequency(lfoCoef);
		if (!(lfoFlag & 1)) {
			lfoValue += lfoCoef;
			if (lfoValue > kLfoTop) {
				lfoValue = kLfoTop;
				lfoFlag = (lfoFlag + 1) & 3;
			}
		}
		else {
			lfoValue -= lfoCoef;
			if (lfoValue < 0) {
				lfoValue = 0;
				lfoFlag = (lfoFlag + 1) & 3;
			}
		}
	}

	// --- Audio --------------------------------------------------------------

	float whiteNoise() {
		noiseState ^= noiseState << 13;
		noiseState ^= noiseState >> 17;
		noiseState ^= noiseState << 5;
		return (float) (int32_t) noiseState * (1.f / 2147483648.f);
	}

	void process(const Patch& p, const Controls& c, const CvIn& in, float& left, float& right) {
		// The panel is read by another CPU and sent to this one: a short lag
		// stands for the way, and keeps a patch change from clicking.
		float sawTarget = p.saw ? 1.f : 0.f, pulseTarget = p.pulse ? 1.f : 0.f;
		if (first) {
			for (int i = 0; i < S_COUNT; i++)
				s[i] = clampf(p.s[i], 0.f, 1.f);
			sawLevel = sawTarget;
			pulseLevel = pulseTarget;
			bend = 0.f;
			first = false;
		}
		for (int i = 0; i < S_COUNT; i++)
			s[i] += (clampf(p.s[i], 0.f, 1.f) - s[i]) * smooth;
		sawLevel += (sawTarget - sawLevel) * smooth;
		pulseLevel += (pulseTarget - pulseLevel) * smooth;
		bend += (clampf(sane(c.bend), -1.f, 1.f) - bend) * smooth;

		// --- Keys -----------------------------------------------------------
		if (in.on != cvMode) {
			allNotesOff();
			cvMode = in.on;
		}
		if (cvMode) {
			int channels = std::max(0, std::min(kVoices, in.channels));
			for (int i = 0; i < kVoices; i++) {
				Voice& v = voices[i];
				bool on = false;
				if (i < channels) {
					float g = sane(in.gate[i]);
					// Schmitt trigger, 0.1 V / 1 V
					on = v.keyDown ? g > 0.1f : g >= 1.f;
					v.target = sane(in.pitch[i]);
				}
				v.keyDown = on;
				if (on && !v.gate)
					v.onTime = clock++;
				if (on || !c.hold) {
					if (!on && v.gate)
						v.offTime = clock++;
					v.setGate(on);
				}
			}
		}
		else if (held && !c.hold) {
			// The pedal comes up: the keys that were let go under it fall silent.
			for (Voice& v : voices) {
				if (v.gate && !v.keyDown) {
					v.setGate(false);
					v.offTime = clock++;
				}
			}
		}
		held = c.hold;

		// --- The patch points of the voices ---------------------------------
		// With nothing patched these are 0, 0, 1 and "the envelope".
		common.runAll = in.runVoices;
		for (int i = 0; i < kVoices; i++) {
			Voice& v = voices[i];
			v.cutoffIn = sane(in.vcfVoice[i]);
			v.audioIn = sane(in.audio[i]) * (1.f / kTapVolts);
			v.level = in.vcaOn ? clampf(sane(in.vca[i]) * (1.f / kEnvVolts), 0.f, 1.f) : 1.f;
			v.envIn = in.envOn ? clampf(sane(in.envIn[i]) * (1.f / kEnvVolts), 0.f, 1.f) : -1.f;
		}
		// LFO RESET: Schmitt trigger, 0.1 V / 1 V. The triangle starts again
		// from zero, going up.
		{
			float g = sane(in.lfoReset);
			bool high = lfoResetHigh ? g > 0.1f : g >= 1.f;
			if (high && !lfoResetHigh) {
				lfoValue = 0;
				lfoFlag = 0;
				// For the tap; the next turn works it out again before using it.
				lfoTriangle = 0.f;
			}
			lfoResetHigh = high;
		}

		// --- The CPU, once every 4.2 ms -------------------------------------
		turn += turnStep;
		while (turn >= 1.f) {
			turn -= 1.f;
			tick(p, c, in);
		}
		// The envelope of a cable does not wait for the CPU.
		if (in.envOn) {
			for (Voice& v : voices)
				v.control(common);
		}
		lfoCv += (lfoTriangle - lfoCv) * common.vcfLag;

		// --- What the voices share, at audio rate ---------------------------
		float sub = s[S_SUB] * kSubLevel, noise = s[S_NOISE] * kNoiseLevel;
		float total = sawLevel + pulseLevel + sub + noise;
		float give = total > kMixKnee ? kMixKnee / (kMixKnee + (total - kMixKnee) * kMixSlope) : 1.f;
		common.sawLevel = sawLevel * give;
		common.pulseLevel = pulseLevel * give;
		common.subLevel = sub * give;
		// A trace of noise always reaches the filter: it is what lets it start
		// oscillating on its own.
		common.noiseLevel = noise * give + 1e-4f;
		common.noise = whiteNoise();
		// The pulse width and the resonance are analog voltages: their cables
		// are followed sample by sample.
		if (in.pwm != 0.f)
			common.width = withCv(s[S_DCO_PWM], in.pwm) * (254.f / 256.f) * pwmSweep;
		float res = withCv(s[S_VCF_RES], in.res);
		common.cutoffCv = sane(in.vcf) + (res - 1.f) * kResonanceShift;
		common.feedback = res * kMaxFeedback;

		float sum = 0.f;
		for (Voice& v : voices)
			sum += v.process(common);

		// --- After the voices -----------------------------------------------
		hpf.set(p.hpf, sampleRate);
		sum = hpf.process(sum);
		// VCA LEVEL: 20 dB from 0 to 10 [JunoX junox.js; Juno-60].
		sum *= 0.1f * std::exp2(s[S_VCA_LEVEL] * 3.321928f);
		// The summing stages give way softly (est.; [JunoX] clips here too).
		sum = 2.f * std::tanh(0.5f * sum);

		chorusMode = p.chorus & 3;
		if (in.chorusOn) {
			// Schmitt trigger, 0.1 V / 1 V
			float g = sane(in.chorus);
			chorusGate = chorusGate ? g > 0.1f : g >= 1.f;
			chorusMode = (chorusMode & 2) | (chorusGate ? 1 : 0);
		}
		else {
			chorusGate = false;
		}
		chorus.setMode(chorusMode);
		chorus.speed = in.chorusRate != 0.f ? std::exp2(clampf(sane(in.chorusRate), -kChorusRateOctaves, kChorusRateOctaves)) : 1.f;
		float dry = sum;
		sum += sane(in.chorusIn) * (1.f / kVolts);
		chorus.process(sum, left, right);

		float volume = clampf(c.volume, 0.f, 1.f);
		float gain = volume * volume * kVolts * kLevelSwitch[std::max(0, std::min(2, c.level))];
		tapDry = clampf(dry * gain, -12.f, 12.f);
		left = clampf(left * gain, -12.f, 12.f);
		right = clampf(right * gain, -12.f, 12.f);
		if (!std::isfinite(left) || !std::isfinite(right)) {
			// Cannot happen with sane inputs; if it does, start again clean.
			reset();
			left = right = 0.f;
		}
	}
};

}  // namespace juno
