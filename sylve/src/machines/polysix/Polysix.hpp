// The Polysix as a whole: six voices, the key assigner and what the voices
// share (MG, PWM oscillator, bend and MG wheels, the gain that follows the
// resonance, the effects, the attenuator, the volume). Free of <rack.hpp>.
// Sources: see Voice.hpp, Effects.hpp and Assigner.hpp.
#pragma once
#include "Assigner.hpp"
#include "Effects.hpp"
#include "Voice.hpp"

namespace p6 {

// MG (modulation generator), a triangle (IC21, LM13600, C19 0.33 uF on the
// KLM-367 board). [SM p.20 (3)] gives three points of the FREQUENCY knob:
// 50 Hz at 10 (VR5), "a cycle of 10 to 40 sec" at 0, and "about 10 Hz" at 4.
// An exponential law cannot go through the three; 0.05 + 49.95 * x^1.75 does
// (20 s, 10.1 Hz, 50 Hz).
static constexpr float kMgMinHz = 0.05f, kMgMaxHz = 50.f, kMgCurve = 1.75f;
// DELAY at 10: the modulation "appears 8 to 12 seconds after a key is
// depressed" [SM p.20 (3) 3)]; [OM] says about 8. Linear in the knob, then a
// fade-in of a fifth of the delay (est.). It starts over when a key is struck
// with none sounding ([OM]: "single-triggered").
static constexpr float kMgDelayMax = 10.f, kMgFadeShare = 0.2f, kMgFadeMin = 0.05f;
// How far the MG goes at LEVEL 10 on each destination. The MG leaves the
// KLM-367 board at 1 V peak to peak [SM p.20 (3) 2)]; what the three summing
// stages make of it was not worked out from the drawings (est.): six
// semitones either side on the VCO, three octaves on the VCF, 6 dB on the VCA.
static constexpr float kMgVcoOctaves = 0.5f, kMgVcfOctaves = 3.f, kMgVcaOctaves = 1.f;
// BEND: "sensitivity adjustment (max +/-1300 cents)" [SM p.1]. TUNE: +/-50
// cents [SM p.1].
static constexpr float kBendOctaves = 1300.f / 1200.f, kTuneOctaves = 50.f / 1200.f;
// VCF fcM IN takes -5 to +5 V [SM p.1]. Its scale is not printed: one octave
// per volt (est.), which is also what Rack expects.
static constexpr float kFcmOctavesPerVolt = 1.f;
// The six voices are added and go through IC20a (LM13600) on the effect
// board, whose gain rises with the RESONANCE voltage [SM p.8: IC17b, Q22, "MAX
// 300 uA"]: it gives back the level that the feedback of the filters takes
// away. The currents at both ends are not all printed; three times the gain
// at 10 (est.), where a four-pole filter about to oscillate has lost 14 dB.
static constexpr float kResonanceMakeUp = 2.f;
// ATTENUATOR: -10 to +10 dB in eleven steps [SM p.1], on the output stage
// (IC20b, "P.VOL"), after the effects.
static constexpr float kAttenuatorStepDb = 2.f;
// OUTPUT switch, HIGH / LOW / OFF. The ratio between HIGH and LOW is not
// printed (est.: 15 dB).
static constexpr float kLevelSwitch[3] = {0.f, 0.177828f, 1.f};
// Volts for one sawtooth with the VCA wide open, VOLUME at 10 and the
// attenuator at 0 dB (est., set so that a chord of the built-in sounds is
// about 5 V peak with VOLUME at 7). On the instrument one voice is 2 to 3 V
// peak to peak at the output [SM p.23 (4), p.25]. It was 3.2 when the filter
// rounded a sawtooth down to 0.83 of its height; the SSM2044 lets it through
// whole, 0.97, and 3.2 * 0.83 / 0.97 keeps the sawtooth where it was.
static constexpr float kVolts = 2.75f;
// The patch points of Rack. Audio taken from inside a voice, or sent into one:
// volts for one sawtooth, which is 1 in the voice. Control voltages: 10 V for
// the whole of an envelope or of a gain, 5 V for the peak of the MG.
static constexpr float kTapVolts = 5.f, kEnvVolts = 10.f, kMgVolts = 5.f;
// The MG RATE cable: so many octaves each way at most.
static constexpr float kMgRateOctaves = 5.f;
// The four times of the envelope are worked out again at most once in so many
// samples while a cable moves them.
static constexpr int kEnvCvDivider = 16;

enum Knob {
	K_PW,
	K_PWM_SPEED,
	K_CUTOFF,
	K_RESONANCE,
	K_EG_INT,
	K_KBD_TRACK,
	K_MG_FREQ,
	K_MG_DELAY,
	K_MG_LEVEL,
	K_ATTACK,
	K_DECAY,
	K_SUSTAIN,
	K_RELEASE,
	K_FX_SPEED,
	K_COUNT
};

enum Waveform { WAVE_SAW, WAVE_PW, WAVE_PWM };
enum MgMod { MOD_VCO, MOD_VCF, MOD_VCA };

/** A sound: what the programmer stores ([SM p.1], the items marked *). Knobs
are 0..1; EG INTENSITY is 0.5 at its centre. */
struct Patch {
	float k[K_COUNT] = {0.f, 0.3f, 0.6f, 0.15f, 0.6f, 0.5f, 0.45f, 0.f, 0.f, 0.05f, 0.55f, 0.7f, 0.45f, 0.3f};
	uint8_t octave = 1;      // 0 = 16', 1 = 8', 2 = 4'
	uint8_t waveform = WAVE_SAW;
	uint8_t sub = 0;         // 0 = off, 1 = one octave down, 2 = two
	uint8_t vcaMode = 0;     // 0 = EG, 1 = gate
	uint8_t attenuator = 5;  // 0..10: -10..+10 dB
	uint8_t mgMod = MOD_VCO;
	uint8_t fxMode = Effects::OFF;
};

/** The controls that belong to the performance, not to the sound. */
struct Controls {
	float volume = 0.7f;
	int outputLevel = 2;     // 0 = off, 1 = low, 2 = high
	float tune = 0.f;        // -1..1
	float bendIntensity = 0.2f;
	float bend = 0.f;        // the wheel, -1..1
	float mgWheel = 0.f;     // the wheel, 0..1
	float arpSpeed = 0.5f;
};

/** The rear panel, and what Rack adds. */
struct CvIn {
	float fcm = 0.f;         // VCF fcM IN
	bool trigPatched = false;
	float trig = 0.f;        // ARPEGGIO TRIG IN
	float pedal = 0.f;       // CHORD MEMORY footswitch
	float reset = 0.f;       // added: arpeggiator reset
	int channels = 0;        // added: GATE and V/OCT, one key per channel
	float gate[kCvKeys] = {};
	float pitch[kCvKeys] = {};

	// --- The patch bay, added after those. As they are here, nothing is
	// patched and the engine plays what it played before they existed. ---
	// Octaves per volt on the cutoff of each voice, added to `fcm`: the fcM IN
	// cable when it is polyphonic. Each kept within -5 to +5 V as `fcm` is.
	float fcmVoice[kVoices] = {};
	// Audio in front of the filter of each voice, kTapVolts = one sawtooth. A
	// mono cable is copied to the six by the module.
	float audio[kVoices] = {};
	// A second gain on each VCA, 10 V = 1 (what it is with no cable).
	bool vcaOn = false;
	float vca[kVoices] = {};
	// A voltage that stands in for the envelope of each voice, 10 V = its
	// top: towards the filter (EG INTENSITY), and towards the VCA when VCA
	// MODE is on EG.
	bool envOn = false;
	float envIn[kVoices] = {};
	// Added to a knob, 0.1 per volt (10 V is its whole travel), the sum kept
	// within the travel.
	float res = 0.f, egInt = 0.f, pw = 0.f, fx = 0.f;
	float attack = 0.f, decay = 0.f, sustain = 0.f, release = 0.f;
	// V/oct on the rate of the MG, +/-5 octaves; a rising edge (1 V) on
	// `mgReset` puts its triangle back at zero, going up.
	float mgRate = 0.f, mgReset = 0.f;
	// Audio into the effect board, with the sound of the voices, on the scale
	// of the output: kVolts = one sawtooth with the VCA wide open.
	float fxIn = 0.f;
	// A cable is on the VCO tap: the six oscillators run on when silent.
	bool runVoices = false;
};

/** A knob moved by a control voltage: 10 V is its whole travel. */
inline float withCv(float knob, float volts) {
	return clampf(knob + 0.1f * sane(volts), 0.f, 1.f);
}

/** Volts to a logic level, with the hysteresis of a Schmitt trigger. */
inline bool schmitt(bool was, float volts) {
	volts = sane(volts);
	return was ? volts > 0.1f : volts >= 1.f;
}

struct Engine {
	float sampleRate = 48000.f;
	Voice voices[kVoices];
	Common common;
	Assigner assigner;
	Effects effects;

	float s[K_COUNT] = {};            // knobs, slewed
	float sawLevel = 1.f, pulseLevel = 0.f, sub1Level = 0.f, sub2Level = 0.f;
	float bend = 0.f, wheel = 0.f;
	float smooth = 1.f;
	float envKey[4] = {-1.f, -1.f, -1.f, -1.f};
	bool first = true;

	float mg = 0.f, mgDirection = 1.f;  // triangle, -1..1
	float mgTime = 1e6f;              // seconds since the delay started
	bool mgArmed = true;              // no voice was gated at the last sample
	float mgDepth = 0.f;              // 0..1: level, delay and wheel
	float mgHz = 0.f;                 // for the tests
	float pwm = 0.f, pwmDirection = 1.f;
	float pwmHz = 0.f;

	bool trigHigh = false, resetHigh = false, pedalHigh = false;
	bool cvDown[kCvKeys] = {};
	uint32_t noiseState = 0x1234ABCDu;
	float phones = 0.f;               // the output before the OUTPUT switch
	bool mgResetHigh = false;         // the MG RESET cable, after its Schmitt trigger
	int envCount = 0;                 // see kEnvCvDivider
	// Tap: read by the module, never by the sound.
	float tapDry = 0.f;               // volts: the six voices as they enter the effects, at the level of PHONES

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		float dt = 1.f / sampleRate;
		common.sampleRate = sampleRate;
		common.gateAttack = lagCoef(kGateAttack, dt);
		common.gateRelease = lagCoef(kGateRelease, dt);
		smooth = lagCoef(0.005f, dt);
		effects.setSampleRate(sampleRate);
		envKey[0] = -1.f;
		reset();
	}

	/** Silence, the keys let go; the switches of the key assigner stay. */
	void reset() {
		for (int v = 0; v < kVoices; v++)
			voices[v].reset(v);
		assigner.releaseAll();
		for (int v = 0; v < kVoices; v++) {
			assigner.gate[v] = assigner.trigger[v] = false;
			assigner.owner[v] = -1;
		}
		effects.reset();
		mg = 0.f;
		mgDirection = 1.f;
		mgTime = 1e6f;
		mgArmed = true;
		mgDepth = 0.f;
		pwm = 0.f;
		pwmDirection = 1.f;
		for (bool& d : cvDown)
			d = false;
		trigHigh = resetHigh = pedalHigh = false;
		first = true;
		phones = 0.f;
		mgResetHigh = false;
		envCount = 0;
		tapDry = 0.f;
	}

	// --- Taps -----------------------------------------------------------------

	/** The pitch the VCO of a voice is playing, 1 V/oct, 0 V = C4: the note the
	key assigner gave it (arpeggiator, chord memory, unison and its detune),
	with the octave switch, the tuning, the bend wheel and the vibrato. */
	float tapPitch(int v) const {
		return clampf(voices[v].pitch + voices[v].tuning + common.pitchOffset, -6.f, 6.5f);
	}
	/** The envelope of a voice, 0..10 V. */
	float tapEnv(int v) const {
		return voices[v].env.level * kEnvVolts;
	}
	/** The highest of the six envelopes, 0..10 V. */
	float tapEnvMax() const {
		float m = 0.f;
		for (const Voice& v : voices)
			m = std::max(m, v.env.level);
		return m * kEnvVolts;
	}

	// --- Keys of the keyboard: 0 is the lowest C -----------------------------

	static float keyVolts(int key) {
		return (float) (key + kLowestNote - 60) * (1.f / 12.f);
	}
	void keyDown(int key) {
		if (key >= 0 && key < kKeys)
			assigner.keyDown(key, keyVolts(key));
	}
	void keyUp(int key) {
		if (key >= 0 && key < kKeys)
			assigner.keyUp(key);
	}
	/** The same with MIDI note numbers (60 = C4), for the tests. */
	void noteOn(int note) {
		keyDown(note - kLowestNote);
	}
	void noteOff(int note) {
		keyUp(note - kLowestNote);
	}

	static float mgRate(float knob) {
		return kMgMinHz + (kMgMaxHz - kMgMinHz) * std::pow(clampf(knob, 0.f, 1.f), kMgCurve);
	}
	static float pwmRate(float knob) {
		return kPwmSpeedMin + (kPwmSpeedMax - kPwmSpeedMin) * std::pow(clampf(knob, 0.f, 1.f), kMgCurve);
	}

	static void triangle(float& value, float& direction, float step) {
		value += direction * step;
		if (value > 1.f) {
			value = 2.f - value;
			direction = -1.f;
		}
		else if (value < -1.f) {
			value = -2.f - value;
			direction = 1.f;
		}
	}

	float whiteNoise() {
		noiseState ^= noiseState << 13;
		noiseState ^= noiseState >> 17;
		noiseState ^= noiseState << 5;
		return (float) (int32_t) noiseState * (1.f / 2147483648.f);
	}

	float process(const Patch& p, const Controls& c, const CvIn& in) {
		float dt = 1.f / sampleRate;

		// The panel is read by the programmer and comes back through a D/A
		// converter and sample-and-holds: a short lag stands for them, and
		// keeps a program change from clicking.
		float sawTarget = p.waveform == WAVE_SAW ? 1.f : 0.f;
		float pulseTarget = p.waveform == WAVE_SAW ? 0.f : kPulseLevel;
		float sub1Target = p.sub == 1 ? kSubLevel : 0.f, sub2Target = p.sub == 2 ? kSubLevel : 0.f;
		if (first) {
			for (int i = 0; i < K_COUNT; i++)
				s[i] = clampf(p.k[i], 0.f, 1.f);
			sawLevel = sawTarget;
			pulseLevel = pulseTarget;
			sub1Level = sub1Target;
			sub2Level = sub2Target;
			bend = wheel = 0.f;
			first = false;
		}
		for (int i = 0; i < K_COUNT; i++)
			s[i] += (clampf(p.k[i], 0.f, 1.f) - s[i]) * smooth;
		sawLevel += (sawTarget - sawLevel) * smooth;
		pulseLevel += (pulseTarget - pulseLevel) * smooth;
		sub1Level += (sub1Target - sub1Level) * smooth;
		sub2Level += (sub2Target - sub2Level) * smooth;
		bend += (clampf(sane(c.bend), -1.f, 1.f) - bend) * smooth;
		wheel += (clampf(sane(c.mgWheel), 0.f, 1.f) - wheel) * smooth;

		// Without their cables the four knobs of the envelope are read as they
		// are, at each sample; a cable that moves is read every few samples.
		bool envCv = in.attack != 0.f || in.decay != 0.f || in.sustain != 0.f || in.release != 0.f;
		if (!envCv || --envCount <= 0) {
			float a = p.k[K_ATTACK], d = p.k[K_DECAY], su = p.k[K_SUSTAIN], r = p.k[K_RELEASE];
			if (envCv) {
				envCount = kEnvCvDivider;
				a = withCv(a, in.attack);
				d = withCv(d, in.decay);
				su = withCv(su, in.sustain);
				r = withCv(r, in.release);
			}
			if (a != envKey[0] || d != envKey[1] || su != envKey[2] || r != envKey[3]) {
				envKey[0] = a;
				envKey[1] = d;
				envKey[2] = su;
				envKey[3] = r;
				common.rates.set(envKey[0], envKey[1], envKey[2], envKey[3], sampleRate);
			}
		}

		// --- Keys from the cables, the pedal, the arpeggiator ---------------
		int channels = std::max(0, std::min(kCvKeys, in.channels));
		for (int i = 0; i < kCvKeys; i++) {
			bool on = i < channels && schmitt(cvDown[i], in.gate[i]);
			if (on) {
				float volts = clampf(sane(in.pitch[i]), -5.f, 6.f);
				if (!cvDown[i])
					assigner.keyDown(kKeys + i, volts);
				else
					assigner.setPitch(kKeys + i, volts);
			}
			else if (cvDown[i]) {
				assigner.keyUp(kKeys + i);
			}
			cvDown[i] = on;
		}
		bool pedal = schmitt(pedalHigh, in.pedal);
		if (pedal && !pedalHigh)
			assigner.chordButton();
		pedalHigh = pedal;
		trigHigh = in.trigPatched && schmitt(trigHigh, in.trig);
		resetHigh = schmitt(resetHigh, in.reset);
		assigner.process(dt, arpRate(c.arpSpeed), in.trigPatched, trigHigh, resetHigh);

		// --- MG and its delay -------------------------------------------------
		int gated = 0;
		for (int v = 0; v < kVoices; v++) {
			Voice& voice = voices[v];
			if (assigner.trigger[v]) {
				assigner.trigger[v] = false;
				voice.retrigger();
			}
			voice.setGate(assigner.gate[v]);
			voice.pitch = assigner.pitch[v];
			voice.tuning = kUnitCents[v] * (1.f / 1200.f) + assigner.spread[v];
			gated += voice.gate;
			// The patch points of the voice: 0, 0, 1 and "the envelope" with
			// nothing patched.
			voice.cutoffIn = clampf(sane(in.fcmVoice[v]), -5.f, 5.f) * kFcmOctavesPerVolt;
			voice.audioIn = sane(in.audio[v]) * (1.f / kTapVolts);
			voice.level = in.vcaOn ? clampf(sane(in.vca[v]) * (1.f / kEnvVolts), 0.f, 1.f) : 1.f;
			voice.envIn = in.envOn ? clampf(sane(in.envIn[v]) * (1.f / kEnvVolts), 0.f, 1.f) : -1.f;
		}
		common.runAll = in.runVoices;
		bool mgEdge = schmitt(mgResetHigh, in.mgReset);
		if (mgEdge && !mgResetHigh) {
			mg = 0.f;
			mgDirection = 1.f;
		}
		mgResetHigh = mgEdge;
		// The knobs that have a cable: the knob itself without it.
		float resonance = in.res != 0.f ? withCv(s[K_RESONANCE], in.res) : s[K_RESONANCE];
		float egInt = in.egInt != 0.f ? withCv(s[K_EG_INT], in.egInt) : s[K_EG_INT];
		float pw = in.pw != 0.f ? withCv(s[K_PW], in.pw) : s[K_PW];
		float fxKnob = in.fx != 0.f ? withCv(s[K_FX_SPEED], in.fx) : s[K_FX_SPEED];
		if (gated == 0) {
			mgArmed = true;
		}
		else if (mgArmed) {
			mgArmed = false;
			mgTime = 0.f;
		}
		mgTime = std::min(mgTime + dt, 1e6f);
		float delay = kMgDelayMax * s[K_MG_DELAY];
		float fade = kMgFadeMin + kMgFadeShare * delay;
		float delayed = s[K_MG_DELAY] < 0.005f ? 1.f : clampf((mgTime - delay) / fade, 0.f, 1.f);
		// The wheel adds its own share, without waiting for the delay [OM].
		mgDepth = clampf(s[K_MG_LEVEL] * delayed + wheel, 0.f, 1.f);
		mgHz = mgRate(s[K_MG_FREQ]);
		if (in.mgRate != 0.f)
			mgHz *= std::exp2(clampf(sane(in.mgRate), -kMgRateOctaves, kMgRateOctaves));
		triangle(mg, mgDirection, 4.f * mgHz * dt);
		pwmHz = pwmRate(s[K_PWM_SPEED]);
		triangle(pwm, pwmDirection, 4.f * pwmHz * dt);
		float modulation = mg * mgDepth;

		// --- What the voices share ----------------------------------------------
		common.pitchOffset = (float) std::min<int>(p.octave, 2) - 1.f
			+ clampf(c.tune, -1.f, 1.f) * kTuneOctaves
			+ bend * clampf(c.bendIntensity, 0.f, 1.f) * kBendOctaves
			+ (p.mgMod == MOD_VCO ? modulation * kMgVcoOctaves : 0.f);
		float sweep = p.waveform == WAVE_PWM ? kPwmFloor + (1.f - kPwmFloor) * 0.5f * (1.f + pwm) : 1.f;
		common.width = pw * sweep;
		common.sawLevel = sawLevel;
		common.pulseLevel = pulseLevel;
		common.sub1Level = sub1Level;
		common.sub2Level = sub2Level;
		common.cutoff = (2.f * s[K_CUTOFF] - 1.f) * kCutoffHalfRange
			+ (p.mgMod == MOD_VCF ? modulation * kMgVcfOctaves : 0.f)
			+ clampf(sane(in.fcm), -5.f, 5.f) * kFcmOctavesPerVolt;
		common.envAmount = (2.f * egInt - 1.f) * kEgIntOctaves;
		common.keyTrack = s[K_KBD_TRACK] * kKbdTrackMax;
		common.feedback = filterFeedback(resonance);
		common.vcaGate = p.vcaMode != 0;
		// A trace of noise always reaches the filters: it is what lets them
		// start oscillating on their own.
		common.noise = 1e-4f * whiteNoise();

		float sum = 0.f;
		for (Voice& voice : voices)
			sum += voice.process(common);

		// --- The effect board -------------------------------------------------------
		sum *= 1.f + kResonanceMakeUp * resonance;
		// The stages give way softly, far above one chord (est.).
		sum = 8.f * std::tanh(0.125f * sum);
		float dry = sum;
		sum += sane(in.fxIn) * (1.f / kVolts);
		float out = effects.process(sum, p.fxMode, fxKnob);

		float db = kAttenuatorStepDb * ((float) std::min<int>(p.attenuator, 10) - 5.f);
		float gain = std::pow(10.f, db * 0.05f);
		if (p.mgMod == MOD_VCA)
			gain *= std::exp2(modulation * kMgVcaOctaves);
		float volume = clampf(c.volume, 0.f, 1.f);
		out *= gain * volume * volume * kVolts;
		tapDry = clampf(dry * (gain * volume * volume * kVolts), -12.f, 12.f);
		if (!std::isfinite(out)) {
			// Cannot happen with sane inputs; if it does, start again clean.
			reset();
			out = 0.f;
		}
		phones = clampf(out, -12.f, 12.f);
		return phones * kLevelSwitch[std::max(0, std::min(2, c.outputLevel))];
	}
};

}  // namespace p6
