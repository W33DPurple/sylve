// One voice of the Juno-106: the DCO (sawtooth, pulse, sub-oscillator), the
// 80017A voice chip (IR3109 four-pole low-pass filter and BA662 VCA) and the
// envelope generator. Free of <rack.hpp> so it can be rendered and tested with
// the host compiler.
//
// Sources, quoted in the comments below by their short name. The documents
// themselves are in ref/docs.
//   [SN] Roland, "Juno-106 Service Notes, first edition", 31 July 1984
//       (ref/docs/Juno-106_Service_Notes.pdf; the page numbers are the printed
//       ones: specifications p.1, module board p.8-9, adjustments p.18-19,
//       module board schematic p.13, jack board schematic p.15).
//   [FW] the disassembly of the two ROMs of the instrument by ErroneousBosh,
//       https://github.com/ErroneousBosh/j106roms (ref/docs/j106roms). ic29.txt
//       is the uPD7811 of the module board, which computes the six envelopes,
//       the LFO, the portamento and every control voltage; the addresses
//       quoted are those of that ROM.
//   [KR106] the Ultramaster KR-106 emulation (GPL-3), whose sources document
//       measurements made on real instruments,
//       https://github.com/kayrockscreenprinting/ultramaster_kr106
//       (ref/docs/kr106).
//   [Analysis] Andy Harman, "Juno 60" measurements of a real instrument,
//       https://github.com/pendragon-andyh/Juno60
//   [JunoX] the open source emulation built on those measurements,
//       https://github.com/pendragon-andyh/junox
// Whatever still comes from the Juno-60 says so; whatever comes from no
// document is marked "(est.)".
//
// Voltages follow the Rack conventions: audio is +/-5 V nominal, pitch is
// 1 V/oct with 0 V = C4.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

#include "../../core/Halfband.hpp"

namespace juno {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;
static constexpr int kVoices = 6;

// ---------------------------------------------------------------------------
// What the CPU of the module board does
// ---------------------------------------------------------------------------

// The CPU goes round one loop for ever [FW $02EC-$07B5]: each turn it steps
// the LFO and the six envelopes once and sends every control voltage through
// the one D/A converter to a sample-and-hold. [SN p.8, "D/A & S/H timing
// chart"] gives 4.2 ms for a turn; [KR106 KR106ADSR.h] measured 4.2335 ms on
// a real instrument from the LFO rates, which is the figure used.
static constexpr float kTick = 0.0042335f;

// Envelope attack: what is added to the 14-bit level at each turn
// [FW $0B60 envAtkTbl, used at $0570]. $4000 fills it in one turn; $0015
// takes 780 turns, 3.3 s ([SN p.1]: 1.5 ms to 3 s).
static const uint16_t kEnvAttack[128] = {
	0x4000, 0x2000, 0x1000, 0x0aaa, 0x0800, 0x0666, 0x0555, 0x0492,
	0x0400, 0x038e, 0x0333, 0x02e9, 0x02ab, 0x0276, 0x0249, 0x0222,
	0x0200, 0x01e2, 0x01c7, 0x01af, 0x0199, 0x0186, 0x0174, 0x0164,
	0x0155, 0x0148, 0x013b, 0x012f, 0x0124, 0x011a, 0x0111, 0x0108,
	0x0100, 0x00f8, 0x00f1, 0x00ea, 0x00e4, 0x00dd, 0x00d8, 0x00d2,
	0x00cd, 0x00c8, 0x00c3, 0x00bf, 0x00ba, 0x00b6, 0x00b2, 0x00ae,
	0x00ab, 0x00a7, 0x00a4, 0x00a1, 0x009e, 0x009b, 0x0098, 0x0095,
	0x0092, 0x0090, 0x008d, 0x008b, 0x0089, 0x0086, 0x0084, 0x0082,
	0x007f, 0x007d, 0x007a, 0x0077, 0x0074, 0x0072, 0x006f, 0x006c,
	0x0069, 0x0067, 0x0064, 0x0061, 0x005e, 0x005c, 0x0059, 0x0056,
	0x0053, 0x0050, 0x004e, 0x004b, 0x0048, 0x0045, 0x0042, 0x0040,
	0x003f, 0x003d, 0x003c, 0x003a, 0x0039, 0x0037, 0x0036, 0x0034,
	0x0033, 0x0031, 0x0030, 0x002e, 0x002d, 0x002b, 0x002a, 0x0028,
	0x0027, 0x0025, 0x0024, 0x0022, 0x0021, 0x0021, 0x0020, 0x0020,
	0x001f, 0x001f, 0x001e, 0x001e, 0x001d, 0x001d, 0x001c, 0x001c,
	0x001b, 0x001b, 0x001a, 0x0019, 0x0018, 0x0017, 0x0016, 0x0015,
};

/** Envelope decay and release: the 0.16 fraction of the level that is left
after one turn [FW $0D60 envDecRelTbl]. The table is seven straight runs:
$1000, then 4 steps of $2000, 1 of $1000, 10 of $0800, 28 of $0080, 22 of
$000C, 58 of $0004 and 4 of $0001, ending on $FFF4. */
inline uint16_t envDecayCoef(int index) {
	static const int count[7] = {4, 1, 10, 28, 22, 58, 4};
	static const int step[7] = {0x2000, 0x1000, 0x0800, 0x0080, 0x000c, 0x0004, 0x0001};
	index = std::max(0, std::min(127, index));
	int v = 0x1000;
	for (int s = 0; s < 7 && index > 0; s++) {
		int n = std::min(index, count[s]);
		v += n * step[s];
		index -= n;
	}
	return (uint16_t) v;
}

/** LFO rate: what is added to the 13-bit triangle at each turn
[FW $0C60 lfoSpeedTbl]. */
inline uint16_t lfoSpeedCoef(int index) {
	static const uint16_t slow[8] = {5, 15, 25, 40, 55, 70, 80, 90};
	static const uint16_t fast[32] = {
		0x04be, 0x04f2, 0x0526, 0x055a, 0x058e, 0x05c2, 0x05f6, 0x062c,
		0x0672, 0x06b8, 0x0708, 0x0758, 0x07a8, 0x07f8, 0x085c, 0x08c0,
		0x0924, 0x0988, 0x09ec, 0x0a50, 0x0ab4, 0x0b18, 0x0b7c, 0x0be0,
		0x0c58, 0x0cd0, 0x0d48, 0x0dde, 0x0e74, 0x0f0a, 0x0fa0, 0x1000,
	};
	index = std::max(0, std::min(127, index));
	if (index < 8)
		return slow[index];
	if (index < 64)
		return (uint16_t) (100 + 10 * (index - 8));
	if (index < 96)
		return (uint16_t) (0x029a + 16 * (index - 64));
	return fast[index - 96];
}

/** DCO LFO slider to vibrato depth, 0..255 [FW $0A80 lfoDepthTbl]: nothing
for the first three steps, then a slope of 1, of 2 from 65 and of 4 from 96. */
inline int lfoDepthCoef(int index) {
	index = std::max(0, std::min(127, index));
	if (index < 3)
		return 0;
	if (index < 65)
		return index - 2;
	if (index < 96)
		return 0x40 + 2 * (index - 65);
	if (index < 125)
		return 0x80 + 4 * (index - 96);
	return index == 125 ? 0xf8 : 0xff;
}

// LFO delay: the silence lasts until an accumulator stepped by kEnvAttack
// [delay] reaches $4000, then the depth is the high byte of a 16-bit ramp
// stepped by this table, indexed by delay / 16 [FW $0B30 LfoDelayRampTbl,
// $0200, $0370-$039F].
static const uint16_t kLfoRamp[8] = {0xffff, 0x0419, 0x020c, 0x015e, 0x0100, 0x0100, 0x0100, 0x0100};

// Portamento: 256ths of a semitone per turn, indexed by the knob on seven
// bits; 0 is no portamento [FW $0A00 portCoeffTbl, used at $03E6-$0406].
static const uint8_t kPortamento[128] = {
	0x00, 0xff, 0xf7, 0xef, 0xe7, 0xdf, 0xd7, 0xcf, 0xc7, 0xbf, 0xb7, 0xaf, 0xa7, 0x9f, 0x97, 0x8f,
	0x87, 0x7f, 0x77, 0x6f, 0x67, 0x5f, 0x57, 0x4f, 0x47, 0x3f, 0x3d, 0x3b, 0x39, 0x37, 0x35, 0x33,
	0x31, 0x2f, 0x2d, 0x2b, 0x29, 0x27, 0x25, 0x23, 0x21, 0x1f, 0x1d, 0x1b, 0x19, 0x17, 0x15, 0x13,
	0x12, 0x11, 0x10, 0x10, 0x10, 0x10, 0x0f, 0x0f, 0x0f, 0x0f, 0x0e, 0x0e, 0x0e, 0x0e, 0x0d, 0x0d,
	0x0d, 0x0d, 0x0d, 0x0c, 0x0c, 0x0c, 0x0c, 0x0c, 0x0b, 0x0b, 0x0b, 0x0b, 0x0b, 0x0a, 0x0a, 0x0a,
	0x0a, 0x0a, 0x09, 0x09, 0x09, 0x09, 0x09, 0x08, 0x08, 0x08, 0x08, 0x08, 0x07, 0x07, 0x07, 0x07,
	0x07, 0x06, 0x06, 0x06, 0x06, 0x06, 0x05, 0x05, 0x05, 0x05, 0x05, 0x04, 0x04, 0x04, 0x04, 0x04,
	0x03, 0x03, 0x03, 0x03, 0x03, 0x02, 0x02, 0x02, 0x02, 0x02, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
};

// ---------------------------------------------------------------------------
// The control voltages
// ---------------------------------------------------------------------------

// Every control value is a 14-bit number, 0..$3FFF. The envelope tops at
// $3FFF and a slider at 10 is $3F80 [FW $01D7 store16Bit].
static constexpr float kDacMax = 16383.f, kSliderMax = 16256.f;

// VCF. The CPU adds the FREQ slider, the envelope, the LFO, the bender and the
// keyboard into one number [FW $04D5-$063C]. KYBD at 10 moves it by
// 12 * 256 * 0.375 * 254 / 256 = 1143 per octave of keyboard [FW $05E1-$0602];
// the "VCF WIDTH" adjustment makes the filter follow exactly, 248 Hz on C4
// and 992 Hz on C6 [SN p.19, 7 and 8], so 1143 is one octave. The "VCF
// FREQUENCY" adjustment sets 248 Hz for the test sound of bank 3, whose FREQ
// byte is 49, i.e. 49 * 128 = 6272 [FW ic1.txt $0FA0]. Hence the cutoff at 0:
// 248 * 2^(-6272 / 1143) = 5.53 Hz ([SN p.1]: 5 Hz to 50 kHz).
static constexpr float kDacPerOctave = 1143.f;
static constexpr float kCutoffBase = 5.529f, kCutoffMax = 50000.f;
// FREQ slider: 16256 / 1143 = 14.22 octaves. Envelope at 10: 254 * $3FFF / 256
// = 16255, the same 14.22 octaves ([SN p.1]: 14). LFO at 10: 253 * $1FFF / 256
// / 2 = 4047, +/-3.54 octaves [FW $0352-$0367] ([SN p.1]: 3.5). Bender at 10:
// 255 * 255 / 16 = 4064, +/-3.56 octaves [FW $0674-$0687] ([SN p.1]: 3.5).
static constexpr float kVcfLfoDac = 4047.f, kVcfBendDac = 4064.f;
// Resonance pulls the cutoff up by half an octave [JunoX voice.js; Juno-60].
// The Juno-106 is adjusted at full resonance, so that is where the figures
// above hold and the shift counts downwards from there.
static constexpr float kResonanceShift = 0.5f;
// Each control voltage reaches its chip through a resistor and a capacitor
// that round the steps of the CPU [SN p.13]. VCF: R113 10k, C61 0.1 uF, loaded
// by R110 8.2k + R111 560: (10k // 8.76k) * 0.1 uF = 0.47 ms. VCA: R106 10k,
// C58 0.1 uF, loaded by R105 22k into the emitter of Tr20: (10k // 22k) *
// 0.1 uF = 0.69 ms. In GATE mode the CPU just writes $3FFF or 0 there
// [FW $05B2], so that lag is the whole gate envelope.
static constexpr float kVcfLag = 0.000467f, kVcaLag = 0.000688f;
// The VCA current comes from Tr20, a transistor with its base on ground: no
// current until the voltage has passed its junction. [KR106 KR106VCA.h]
// measured the gain against the envelope on a Juno-106: a straight line
// that starts 2 % above zero.
static constexpr float kVcaOffset = 0.02f;
// Feedback at full Resonance. The four-pole loop oscillates at 4; the slider
// goes a little past it (est.) so that the filter sings from about 9.
static constexpr float kMaxFeedback = 4.6f;
// Mixer. Sawtooth and pulse leave the wave generator at the same 12 V peak to
// peak [SN p.9]. The sub-oscillator and the noise a hair below and above, and
// the way the mixer gives way beyond 1.3 saws, are those of [JunoX junox.js;
// Juno-60].
static constexpr float kSubLevel = 0.975f, kNoiseLevel = 1.05f, kMixKnee = 1.3f, kMixSlope = 0.3f;
// Pulse width: 50 % with PWM at 0 and 95 % at 10, the factory tolerance being
// 93 to 97 % [SN p.9 "duty ratio is 50% at +6V PWM CV and 95% at +0.6V",
// p.19 adjustment 10].
static constexpr float kPwmRange = 0.45f;
// The DCO cannot leave its divider table: 103 semitones from C1, range switch
// apart [FW $0428-$0430, $04A5-$04B1].
static constexpr float kPitchMin = -3.f, kPitchMax = 5.5f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

/** A slider as the seven bits the CPU works with. */
inline int sliderByte(float x) {
	return (int) std::lround(clampf(x, 0.f, 1.f) * 127.f);
}

/** 1 - exp(-dt / tau). */
inline float lagCoef(float tau, float dt) {
	return tau > 1e-6f ? 1.f - std::exp(-dt / tau) : 1.f;
}

/** One-pole filter (trapezoidal). */
struct OnePole {
	float g = 0.f, z = 0.f;
	void set(float hz, float sampleRate) {
		float t = std::tan(kPi * clampf(hz / sampleRate, 1e-6f, 0.49f));
		g = t / (1.f + t);
	}
	void reset() {
		z = 0.f;
	}
	float lowpass(float x) {
		float v = (x - z) * g;
		float lp = z + v;
		z = lp + v;
		return lp;
	}
	float highpass(float x) {
		return x - lowpass(x);
	}
};

// ---------------------------------------------------------------------------
// DCO
// ---------------------------------------------------------------------------

/** The DCO: a counter clocked by the CPU resets an integrator, which makes the
sawtooth; a comparator on the sawtooth makes the pulse, whose threshold is the
PWM voltage; a flip-flop clocked by the reset makes the sub-oscillator, a
square one octave below [SN p.9, "Wave generator"]. The three steps are
band-limited with a two-sample polynomial (polyBLEP), as in [JunoX dco.js]. */
struct Dco {
	float phase = 0.f;
	float sub = 1.f;
	float threshold = 0.5f;  // where in the cycle the pulse goes up

	struct Out {
		float saw, pulse, sub;
	};

	void reset() {
		phase = 0.f;
		sub = 1.f;
		threshold = 0.5f;
	}

	/** What a step of -2 at phase 0 leaves to be taken away around it. */
	static float blep(float t, float dt) {
		if (t < dt) {
			t /= dt;
			return t + t - t * t - 1.f;
		}
		if (t > 1.f - dt) {
			t = (t - 1.f) / dt;
			return t * t + t + t + 1.f;
		}
		return 0.f;
	}

	/** `dt` is the frequency over the sample rate, `width` the PWM amount from
	0 (square) to 1. */
	void process(float dt, float width, Out& out) {
		dt = clampf(dt, 1e-6f, 0.45f);
		phase += dt;
		if (phase >= 1.f) {
			phase -= 1.f;
			sub = -sub;
			// The width only moves at the reset [JunoX], so that a fast
			// modulation cannot make the comparator chatter.
			threshold = 0.5f - kPwmRange * clampf(width, 0.f, 1.f);
		}
		float edge = blep(phase, dt);
		out.saw = 2.f * phase - 1.f - edge;

		// Pulse: low from the reset to the threshold, high after it. Its mean
		// is taken away, as the coupling capacitor of the mixer does.
		float up = phase - threshold;
		if (up < 0.f)
			up += 1.f;
		float duty = 1.f - threshold;
		out.pulse = (phase >= threshold ? 1.f : -1.f) - edge + blep(up, dt) - (2.f * duty - 1.f);

		// Sub: a square that turns over at each reset.
		out.sub = sub * (1.f - std::fabs(edge));
	}
};

// ---------------------------------------------------------------------------
// VCF
// ---------------------------------------------------------------------------

/** The IR3109: four identical OTA integrators in a row, 24 dB per octave, the
output fed back inverted to the input for the resonance. Each stage is a
trapezoidal one-pole; the loop is solved without a one-sample delay (a linear
guess and two Newton steps), so the resonance stays on the cutoff frequency up
to the top of the range and the filter tracks the keyboard when it oscillates.

What is fed back goes through a soft clipper (est.: the OTA inputs), which is
what bounds the self-oscillation. The Juno keeps its bass when the resonance
goes up: the input is raised with the feedback (est.). */
struct Ir3109 {
	float z1 = 0.f, z2 = 0.f, z3 = 0.f, z4 = 0.f;

	void reset() {
		z1 = z2 = z3 = z4 = 0.f;
	}

	/** tanh for |x| < 3, flat beyond. */
	static float sat(float x) {
		x = clampf(x, -3.f, 3.f);
		float x2 = x * x;
		return x * (27.f + x2) / (27.f + 9.f * x2);
	}
	static float satSlope(float x) {
		if (std::fabs(x) >= 3.f)
			return 0.f;
		float x2 = x * x;
		float d = 27.f + 9.f * x2;
		return ((27.f + 3.f * x2) * d - x * (27.f + x2) * 18.f * x) / (d * d);
	}

	/** `g` is tan(pi * fc / sampleRate), `k` the feedback (4 = oscillation). */
	float process(float in, float g, float k) {
		const float drive = 0.5f;  // level at which the feedback starts to clip (est.)
		float b = 1.f / (1.f + g);
		float a = g * b;
		float a2 = a * a;
		float a4 = a2 * a2;
		// What the four states alone put on the output.
		float s = b * (a2 * a * z1 + a2 * z2 + a * z3 + z4);
		in *= 1.f + 0.6f * k;

		// y = a4 * (in - k * sat(y)) + s
		float y = (a4 * in + s) / (1.f + k * a4);
		for (int i = 0; i < 2; i++) {
			float f = y - a4 * (in - k * sat(y * drive) / drive) - s;
			y -= f / (1.f + a4 * k * satSlope(y * drive));
		}
		float u = in - k * sat(y * drive) / drive;

		float v = (u - z1) * a;
		float y1 = v + z1;
		z1 = y1 + v;
		v = (y1 - z2) * a;
		float y2 = v + z2;
		z2 = y2 + v;
		v = (y2 - z3) * a;
		float y3 = v + z3;
		z3 = y3 + v;
		v = (y3 - z4) * a;
		float y4 = v + z4;
		z4 = y4 + v;
		return y4;
	}
};

// ---------------------------------------------------------------------------
// Envelope
// ---------------------------------------------------------------------------

/** The single ADSR of the voice, as the CPU computes it [FW $0503-$0590]: a
14-bit number stepped once per turn of the loop. The attack is a straight line
(a constant is added until $3FFF is passed), the decay and the release are a
multiplication of what is left by a fraction, so they are exponential and end
exactly, the product being cut to an integer. */
struct Envelope {
	enum Stage { IDLE, ATTACK, DECAY, RELEASE };
	static constexpr uint16_t kTop = 0x3fff;
	Stage stage = IDLE;
	uint16_t level = 0;

	/** What the sliders become, recomputed by the engine when one moves. */
	struct Rates {
		uint16_t attack = 0x4000, decay = 0x1000, release = 0x1000, sustain = 0x3f80;
		void set(float a, float d, float s, float r) {
			attack = kEnvAttack[sliderByte(a)];
			decay = envDecayCoef(sliderByte(d));
			release = envDecayCoef(sliderByte(r));
			// The sustain keeps the resolution of the slider of Rack; at 10
			// it is the $3F80 of the instrument [FW $01C4].
			sustain = (uint16_t) std::lround(clampf(s, 0.f, 1.f) * kSliderMax);
		}
	};

	/** The 16 x 16 multiplication of the CPU, made of three 8 x 8 ones: the
	product of the two low bytes is never computed [FW $083D calcDecay], which
	makes the slow decays about 6 % shorter than the table says. */
	static uint16_t scale(uint16_t value, uint16_t coef) {
		unsigned vh = value >> 8, vl = value & 0xff, ch = coef >> 8, cl = coef & 0xff;
		return (uint16_t) (vh * ch + ((vh * cl) >> 8) + ((vl * ch) >> 8));
	}

	void reset() {
		stage = IDLE;
		level = 0;
	}

	void gate(bool on) {
		if (on)
			stage = ATTACK;
		else if (stage != IDLE)
			stage = RELEASE;
	}

	bool idle() const {
		return stage == IDLE;
	}

	/** The level, 0..1. */
	float value() const {
		return level * (1.f / kDacMax);
	}

	/** One turn of the loop. */
	void tick(const Rates& r) {
		switch (stage) {
			case ATTACK: {
				unsigned sum = (unsigned) level + r.attack;
				if (sum >= 0x4000) {
					level = kTop;
					stage = DECAY;
				}
				else {
					level = (uint16_t) sum;
				}
			} break;
			case DECAY:
				// Towards the sustain, never below it; a sustain that goes
				// up is followed at once [FW $051E-$0534].
				level = level > r.sustain ? (uint16_t) (r.sustain + scale(level - r.sustain, r.decay)) : r.sustain;
				break;
			case RELEASE:
				level = scale(level, r.release);
				if (level == 0)
					stage = IDLE;
				break;
			default:
				break;
		}
	}
};

// ---------------------------------------------------------------------------
// Voice
// ---------------------------------------------------------------------------

/** What the six voices share: the engine fills the first block once per turn
of the CPU loop and the second once per sample. */
struct Common {
	// --- per turn ---
	float pitchOffset = 0.f;   // octaves: tune, bender, LFO
	float range = 0.f;         // octaves: 16', 8', 4'
	float glide = 0.f;         // octaves per sample; 0 = no portamento
	float width = 0.f;         // PWM amount
	float vcfBase = 0.f;       // FREQ slider, LFO and bender, in D/A units
	float envAmount = 0.f;     // 0..254, signed by the polarity switch
	float keyFollow = 0.f;     // 0..254
	bool vcaGate = false;
	Envelope::Rates rates;
	// --- per sample ---
	float sampleRate = 48000.f;
	float vcfLag = 1.f, vcaLag = 1.f;
	float sawLevel = 0.f, pulseLevel = 0.f, subLevel = 0.f, noiseLevel = 0.f;
	float noise = 0.f;         // the one noise source of the instrument
	float cutoffCv = 0.f;      // octaves added after the D/A: the cable of Rack, the resonance
	float feedback = 0.f;
	// A cable is on the DCO tap: the oscillators run on when their voice is
	// silent, as those of the instrument do.
	bool runAll = false;
	// (2026-11-05, PushRack "Analog character") Set by the host, off here
	// (the replica, to the sample): the filters at twice the rate (the shared
	// half-band of core/Halfband.hpp around them: the clipping of their
	// feedback folds back less on strong resonances).
	bool filter2x = false;
};

struct Voice {
	Dco dco;
	Ir3109 vcf;
	halfband::Up2<> vcfUp;       // Common::filter2x
	halfband::Down2<> vcfDown;
	Envelope env;
	float vcfDac = 0.f, vcaDac = 0.f;   // what the CPU wrote at the last turn: octaves, 0..1
	// (lot 0812E voix) exp2() of the pitch and of the cutoff, tan() of the cutoff, kept
	float hzOctAt = std::numeric_limits<float>::quiet_NaN(), hzRatio = 1.f;
	float fcOctAt = std::numeric_limits<float>::quiet_NaN(), fcRatio = 1.f;
	float gFcAt = std::numeric_limits<float>::quiet_NaN(), gSrAt = 0.f, gNow = 0.f;
	int gFor = 0;
	float vcfCv = 0.f, vcaCv = 0.f;     // the same after the resistor and the capacitor
	float pitch = 0.f;         // volts, after the portamento
	float vmPitch = 0.f, vmGain = 1.f;  // (parnote) octaves and loudness the sources per note give this voice
	float target = 0.f;        // volts, the key
	bool gate = false;

	// The patch points of Rack. What comes in is written by the engine at each
	// sample; left as it is here, each one is "nothing patched".
	float cutoffIn = 0.f;      // octaves added to the cutoff of this voice
	float audioIn = 0.f;       // added to the mixer, 1 = one sawtooth
	float level = 1.f;         // a second gain on the VCA
	float envIn = -1.f;        // 0..1: stands in for the envelope; below 0, the envelope
	// What goes out: read by the module, never by the sound.
	float envDac = 0.f;        // the envelope at the last turn, 0..1
	float envCv = 0.f;         // the same through the resistor and the capacitor of the VCA
	float tapOsc = 0.f;        // the mixer, before the filter: 1 = one sawtooth
	float tapOut = 0.f;        // after the VCA

	// Kept by the allocator
	int note = -1;
	bool keyDown = false;
	uint64_t onTime = 0, offTime = 0;

	void reset() {
		dco.reset();
		vcf.reset();
		vcfUp.reset();
		vcfDown.reset();
		env.reset();
		vcfDac = vcaDac = vcfCv = vcaCv = 0.f;
		pitch = target = 0.f;
		gate = false;
		envDac = envCv = tapOsc = tapOut = 0.f;
		note = -1;
		keyDown = false;
		onTime = offTime = 0;
	}

	void setGate(bool on) {
		if (on != gate) {
			gate = on;
			env.gate(on);
		}
	}

	/** Restart the envelope of a key that is struck again. */
	void retrigger() {
		gate = true;
		env.gate(true);
	}

	/** Gain of the VCA for the voltage on its control pin. */
	static float vcaGain(float cv) {
		return cv > kVcaOffset ? (cv - kVcaOffset) * (1.f / (1.f - kVcaOffset)) : 0.f;
	}

	bool silent() const {
		return !gate && vcaCv <= kVcaOffset && vcaDac <= kVcaOffset;
	}

	/** One turn of the CPU loop: the envelope, then the two voltages of the
	voice chip [FW $0503-$064E]. */
	void tick(const Common& c) {
		env.tick(c.rates);
		envDac = env.value();
		control(c);
	}

	/** The two voltages, from the envelope or from what stands in for it. The
	envelope of a cable is no number of the CPU: the engine calls this at
	each sample while one is patched. */
	void control(const Common& c) {
		float e = envIn >= 0.f ? envIn * kDacMax : (float) env.level;
		vcaDac = c.vcaGate ? (gate ? 1.f : 0.f) : e * (1.f / kDacMax);

		// Keyboard: the note in 256ths of a semitone, times 0.375, from
		// middle C ($1680), times the slider over 256.
		float key = clampf((60.f + 12.f * pitch) * 256.f, 0.f, 65535.f) * 0.375f - 5760.f;
		float dac = c.vcfBase + c.envAmount * e * (1.f / 256.f) + c.keyFollow * key * (1.f / 256.f);
		vcfDac = clampf(dac, 0.f, kDacMax) * (1.f / kDacPerOctave);
	}

	float process(const Common& c) {
		vcfCv += (vcfDac - vcfCv) * c.vcfLag;
		vcaCv += (vcaDac - vcaCv) * c.vcaLag;
		envCv += (envDac - envCv) * c.vcaLag;
		// The portamento moves by so much per turn, whatever the distance
		// [FW $03F5-$0406].
		if (c.glide > 0.f)
			pitch += clampf(target - pitch, -c.glide, c.glide);
		else
			pitch = target;
		if (silent() && !c.runAll) {
			// Nothing to hear: leave the oscillator and the filter where they are.
			tapOsc = tapOut = 0.f;
			return 0.f;
		}

		// (lot 0812E voix) exp2() and tan() kept while what they read stands
		// (the same calls on the same floats).
		const float hzOct = clampf(pitch + vmPitch + c.pitchOffset, kPitchMin, kPitchMax) + c.range;
		if (hzOct != hzOctAt) {
			hzOctAt = hzOct;
			hzRatio = std::exp2(hzOct);
		}
		float hz = kFreqC4 * hzRatio;
		Dco::Out o;
		dco.process(hz / c.sampleRate, c.width, o);
		float mix = o.saw * c.sawLevel + o.pulse * c.pulseLevel + o.sub * c.subLevel + c.noise * c.noiseLevel;
		tapOsc = mix;
		mix += audioIn;

		const float fcOct = clampf(vcfCv + c.cutoffCv + cutoffIn, -2.f, 15.f);
		if (fcOct != fcOctAt) {
			fcOctAt = fcOct;
			fcRatio = std::exp2(fcOct);
		}
		float fc = kCutoffBase * fcRatio;
		fc = std::min(fc, std::min(kCutoffMax, 0.45f * c.sampleRate));
		const bool newG = fc != gFcAt || c.sampleRate != gSrAt;
		if (newG) {
			gFcAt = fc;
			gSrAt = c.sampleRate;
		}
		float out;
		if (c.filter2x) {
			float a, b;
			vcfUp.process(mix, a, b);
			if (newG || gFor != 2) {
				gFor = 2;
				gNow = std::tan(0.5f * kPi * fc / c.sampleRate);
			}
			float g = gNow;
			float ya = vcf.process(a, g, c.feedback);
			out = vcfDown.process(ya, vcf.process(b, g, c.feedback));
		}
		else {
			if (newG || gFor != 1) {
				gFor = 1;
				gNow = std::tan(kPi * fc / c.sampleRate);
			}
			out = vcf.process(mix, gNow, c.feedback);
		}

		tapOut = out * vcaGain(vcaCv) * level * vmGain;
		return tapOut;
	}
};

}  // namespace juno
