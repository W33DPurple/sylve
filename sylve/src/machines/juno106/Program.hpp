// The panel logic of the Juno-106: the buttons, the patch memory and the two
// digits. Free of <rack.hpp>.
//
// As on the instrument, the sliders do not move when a patch is called: the
// sound comes from the memory, and a slider takes its parameter over as soon
// as it is touched. MANUAL makes the sound follow every slider and switch
// again. The settings that are buttons (RANGE, the two waveforms, CHORUS) have
// no position of their own: they stay as the last patch left them.
//
// The memory has the 128 places of the instrument (groups A and B, banks 1-8,
// numbers 1-8). The sixteen sounds below fill group A, banks 1 and 2, and
// are repeated in the other places; WRITE replaces any of them.
#pragma once
#include "Juno.hpp"

namespace juno {

enum Button {
	B_RANGE16,
	B_RANGE8,
	B_RANGE4,
	B_PULSE,
	B_SAW,
	B_CHORUS_OFF,
	B_CHORUS_I,
	B_CHORUS_II,
	B_TRANSPOSE,
	B_POLY1,
	B_POLY2,
	B_MIDI_CH,
	B_GROUP,
	B_BANK,                    // 8 buttons
	B_NUMBER = B_BANK + 8,     // 8 buttons
	B_MANUAL = B_NUMBER + 8,
	B_WRITE,
	B_SAVE,
	B_VERIFY,
	B_LOAD,
	B_COUNT
};

enum Led {
	L_RANGE16,
	L_RANGE8,
	L_RANGE4,
	L_PULSE,
	L_SAW,
	L_CHORUS_I,
	L_CHORUS_II,
	L_TRANSPOSE,
	L_POLY1,
	L_POLY2,
	L_GROUP_A,
	L_GROUP_B,
	L_SAVE,
	L_VERIFY,
	L_LOAD,
	L_COUNT
};

static constexpr int kPatches = 128;
static constexpr int kFactoryPatches = 16;
static constexpr int kPatchBytes = S_COUNT + 2;

// Sliders in the order of the Slider enum, 0..127 as the instrument stores
// them, then RANGE (0 = 16'), pulse, saw, PWM switch (1 = MAN), HPF, VCF ENV
// polarity (1 = inverted), VCA switch (1 = GATE), CHORUS (1 = I, 2 = II,
// 3 = I+II). Written for this module; they are not the factory sounds of
// Roland. The sliders are on the scales of the instrument (the tables of its
// ROM): the sounds were carried over from the scales used before so that each
// keeps its cutoff, its envelope times and its LFO rate.
static const uint8_t kFactory[kFactoryPatches][S_COUNT + 8] = {
	{66, 61, 0, 0, 0, 0, 60, 0, 41, 0, 50, 80, 2, 37, 80, 14, 1, 0, 1, 0, 1, 0, 0, 1},
	{11, 0, 0, 90, 0, 0, 86, 0, 14, 0, 64, 80, 22, 41, 110, 38, 1, 1, 1, 0, 2, 0, 0, 1},
	{7, 0, 0, 100, 50, 0, 67, 25, 34, 0, 50, 84, 55, 62, 95, 56, 1, 1, 0, 0, 1, 0, 0, 2},
	{19, 0, 0, 0, 110, 0, 49, 40, 42, 0, 20, 90, 0, 24, 30, 6, 0, 0, 1, 0, 0, 0, 0, 0},
	{74, 0, 0, 0, 127, 0, 82, 0, 0, 0, 40, 84, 0, 14, 127, 1, 1, 1, 0, 1, 1, 0, 1, 3},
	{19, 0, 0, 40, 0, 0, 51, 50, 59, 0, 80, 86, 0, 16, 0, 16, 1, 1, 1, 1, 1, 0, 0, 1},
	{19, 0, 0, 95, 30, 0, 63, 10, 34, 0, 90, 86, 0, 42, 25, 27, 1, 1, 0, 1, 1, 0, 0, 2},
	{4, 0, 0, 0, 0, 0, 44, 100, 68, 17, 60, 70, 47, 74, 30, 48, 1, 0, 1, 0, 1, 0, 0, 2},
	{19, 0, 0, 110, 0, 0, 70, 60, 38, 0, 100, 86, 0, 27, 0, 11, 1, 1, 0, 1, 2, 0, 0, 0},
	{69, 83, 14, 60, 0, 12, 75, 55, 8, 0, 60, 84, 16, 37, 110, 37, 1, 1, 0, 0, 2, 0, 0, 2},
	{74, 81, 17, 0, 60, 0, 77, 30, 30, 0, 80, 84, 0, 37, 90, 11, 1, 0, 1, 0, 1, 0, 0, 1},
	{11, 0, 0, 80, 0, 0, 93, 0, 8, 0, 50, 78, 12, 41, 115, 37, 2, 1, 1, 0, 3, 0, 0, 1},
	{19, 0, 0, 0, 127, 0, 44, 0, 25, 0, 30, 92, 0, 37, 90, 3, 0, 1, 0, 1, 0, 0, 0, 0},
	{4, 0, 0, 0, 0, 127, 67, 90, 17, 51, 0, 80, 35, 48, 100, 48, 1, 0, 0, 0, 1, 0, 0, 0},
	{80, 77, 0, 0, 0, 0, 72, 127, 0, 3, 127, 70, 1, 48, 60, 27, 1, 0, 0, 0, 1, 0, 0, 1},
	{6, 0, 0, 60, 40, 0, 103, 40, 42, 0, 50, 80, 3, 48, 60, 41, 1, 1, 1, 0, 1, 1, 0, 2},
};

inline Patch factoryPatch(int i) {
	const uint8_t* f = kFactory[((i % kFactoryPatches) + kFactoryPatches) % kFactoryPatches];
	Patch p;
	for (int k = 0; k < S_COUNT; k++)
		p.s[k] = f[k] / 127.f;
	p.range = f[S_COUNT];
	p.pulse = f[S_COUNT + 1];
	p.saw = f[S_COUNT + 2];
	p.pwmManual = f[S_COUNT + 3];
	p.hpf = f[S_COUNT + 4];
	p.envInverted = f[S_COUNT + 5];
	p.vcaGate = f[S_COUNT + 6];
	p.chorus = f[S_COUNT + 7];
	return p;
}

/** A patch as the eighteen bytes kept in the patch file of Rack: sixteen
sliders on seven bits, as the instrument stores them, and two bytes of
switches. */
inline void encodePatch(const Patch& p, uint8_t* out) {
	for (int k = 0; k < S_COUNT; k++)
		out[k] = (uint8_t) std::lround(clampf(p.s[k], 0.f, 1.f) * 127.f);
	out[S_COUNT] = (uint8_t) ((p.range & 3) | (p.pulse ? 4 : 0) | (p.saw ? 8 : 0) | ((p.chorus & 3) << 4));
	out[S_COUNT + 1] = (uint8_t) ((p.pwmManual ? 1 : 0) | (p.envInverted ? 2 : 0) | (p.vcaGate ? 4 : 0) | ((p.hpf & 3) << 3));
}

inline Patch decodePatch(const uint8_t* in) {
	Patch p;
	for (int k = 0; k < S_COUNT; k++)
		p.s[k] = std::min<int>(in[k], 127) / 127.f;
	uint8_t a = in[S_COUNT], b = in[S_COUNT + 1];
	p.range = std::min(a & 3, 2);
	p.pulse = (a >> 2) & 1;
	p.saw = (a >> 3) & 1;
	p.chorus = (a >> 4) & 3;
	p.pwmManual = b & 1;
	p.envInverted = (b >> 1) & 1;
	p.vcaGate = (b >> 2) & 1;
	p.hpf = (b >> 3) & 3;
	return p;
}

// ---------------------------------------------------------------------------
// Sounds made before the sliders were put on the scales of the instrument
// ---------------------------------------------------------------------------

/** Where a slider has to be now to do what it did at `x` on the scales this
module had first (Juno-60 figures between the two ends of the Juno-106
specifications). Used once, on patch files written before the change. */
inline float fromFirstScales(int slider, float x) {
	x = clampf(x, 0.f, 1.f);
	auto curve = [](const float* t, float v) {
		v *= 4.f;
		int i = std::min((int) v, 3);
		return t[i] * std::pow(t[i + 1] / t[i], v - i);
	};
	// The step of a table whose figure is the nearest to `want`, on a ratio.
	auto nearest = [](float want, float (*figure)(int)) {
		int best = 0;
		float error = 1e9f;
		for (int i = 0; i < 128; i++) {
			float e = std::fabs(std::log(figure(i) / want));
			if (e < error) {
				error = e;
				best = i;
			}
		}
		return best / 127.f;
	};
	auto attackTime = [](int i) { return std::ceil(16384.f / kEnvAttack[i]) * kTick; };
	auto decayTau = [](int i) { return -kTick / std::log(envDecayCoef(i) / 65536.f); };
	static const float attack[5] = {0.0015f, 0.03f, 0.24f, 0.65f, 3.f};
	static const float decay[5] = {0.0015f, 0.096f, 0.984f, 4.449f, 12.f};
	static const float delay[5] = {0.f, 0.0639f, 0.85f, 1.2f, 3.f};
	switch (slider) {
		case S_LFO_RATE:
			// 0.1 Hz to 30 Hz, a constant ratio per millimetre.
			return nearest(0.1f * std::pow(300.f, x), [](int i) { return Engine::lfoFrequency(lfoSpeedCoef(i)); });
		case S_LFO_DELAY: {
			float v = x * 4.f;
			int i = std::min((int) v, 3);
			float seconds = delay[i] + (delay[i + 1] - delay[i]) * (v - i);
			return seconds <= 0.f ? 0.f : nearest(seconds, attackTime);
		}
		case S_DCO_LFO: {
			// 300 cents at 10; now 398 cents for 255 in the depth table.
			if (x <= 0.f)
				return 0.f;
			float want = 3.f * x * 255.f / 3.98f;
			for (int i = 0; i < 128; i++)
				if (lfoDepthCoef(i) >= want - 0.5f)
					return i / 127.f;
			return 1.f;
		}
		case S_VCF_FREQ:
			// 16.67 octaves from 7.8 Hz with the resonance counted upwards;
			// now 14.22 octaves from 5.53 Hz with it counted downwards.
			return clampf((16.667f * x + 0.9965f) / 14.222f, 0.f, 1.f);
		case S_VCF_ENV:
			return x * 12.f / 14.222f;
		case S_VCF_LFO:
			return x * 3.f / 3.54f;
		case S_ATTACK:
			return nearest(std::max(curve(attack, x), kTick), attackTime);
		case S_DECAY:
		case S_RELEASE:
			return nearest(curve(decay, x) / 3.5f, decayTau);
		default:
			return x;
	}
}

inline Patch fromFirstScales(Patch p) {
	for (int k = 0; k < S_COUNT; k++)
		p.s[k] = fromFirstScales(k, p.s[k]);
	return p;
}

/** The same for three knobs of the bender section: the lever on the DCO
(700 cents at 10, now 1197), on the VCF (4 octaves, now 3.56) and the
portamento (a time constant of 1.5 s times the square of the knob, now a speed
from the table of the ROM: the same time for an octave to be covered). */
inline float bendDcoFromFirstScales(float x) {
	return clampf(x, 0.f, 1.f) * 7.f / 11.97f;
}
inline float bendVcfFromFirstScales(float x) {
	return clampf(clampf(x, 0.f, 1.f) * 4.f * kDacPerOctave / kVcfBendDac, 0.f, 1.f);
}
inline float portamentoFromFirstScales(float x) {
	x = clampf(x, 0.f, 1.f);
	float seconds = 3.f * 1.5f * x * x;  // three time constants
	if (seconds < 0.02f)
		return 0.f;
	int best = 1;
	float error = 1e9f;
	for (int i = 1; i < 128; i++) {
		float octave = 12.f * 256.f / kPortamento[i] * kTick;
		float e = std::fabs(std::log(octave / seconds));
		if (e < error) {
			error = e;
			best = i;
		}
	}
	return best / 127.f;
}

/** Where the sliders, the slide switches and the buttons are right now. */
struct PanelIn {
	float s[S_COUNT] = {};
	int hpf = 1;
	bool pwmManual = false, envInverted = false, vcaGate = false;
	bool button[B_COUNT] = {};
	bool protect = false;     // MEMORY PROTECT switch of the rear panel
	bool shift = false;       // PATCH SHIFT pedal
};

struct Program {
	enum Armed { NONE, WRITE, MIDI_CH, TRANSPOSE };

	Patch cur;                // what is heard
	Patch store[kPatches];
	bool manual = true;
	int group = 0, bank = 0, number = 0;
	int poly = 1;
	int transpose = 0;        // semitones
	int midiChannel = -1;     // -1: all channels
	Armed armed = NONE;

	bool leds[L_COUNT] = {};
	char digits[2] = {'-', '-'};
	bool dots = false;

	PanelIn last;
	bool first = true;
	float blink = 0.f;

	Program() {
		factory();
	}

	void factory() {
		for (int i = 0; i < kPatches; i++)
			store[i] = factoryPatch(i);
	}

	int index() const {
		return group * 64 + bank * 8 + number;
	}

	/** Every slider and slide switch of the panel into the sound. */
	void takePanel(const PanelIn& in) {
		for (int i = 0; i < S_COUNT; i++)
			cur.s[i] = in.s[i];
		cur.hpf = (uint8_t) std::max(0, std::min(3, in.hpf));
		cur.pwmManual = in.pwmManual;
		cur.envInverted = in.envInverted;
		cur.vcaGate = in.vcaGate;
	}

	void load(int i) {
		i = std::max(0, std::min(kPatches - 1, i));
		group = i / 64;
		bank = (i / 8) % 8;
		number = i % 8;
		cur = store[i];
		manual = false;
	}

	/** Called for every key struck. True if the key was used to set the
	transposition and must not sound. Middle C (60) means no transposition. */
	bool keyStruck(int note) {
		if (armed != TRANSPOSE)
			return false;
		transpose = std::max(-24, std::min(24, note - 60));
		armed = NONE;
		return true;
	}

	void press(int b, const PanelIn& in) {
		if (b >= B_BANK && b < B_BANK + 8) {
			int n = b - B_BANK;
			if (armed == MIDI_CH) {
				midiChannel = n;
				armed = NONE;
			}
			else {
				// The bank is only a first digit: the sound changes with the number.
				bank = n;
			}
			return;
		}
		if (b >= B_NUMBER && b < B_NUMBER + 8) {
			int n = b - B_NUMBER;
			if (armed == MIDI_CH) {
				midiChannel = 8 + n;
				armed = NONE;
			}
			else if (armed == WRITE) {
				number = n;
				uint8_t bytes[kPatchBytes];
				encodePatch(cur, bytes);
				store[index()] = decodePatch(bytes);
				manual = false;
				armed = NONE;
			}
			else {
				number = n;
				load(index());
			}
			return;
		}
		switch (b) {
			case B_RANGE16:
			case B_RANGE8:
			case B_RANGE4:
				cur.range = (uint8_t) (b - B_RANGE16);
				break;
			case B_PULSE:
				cur.pulse = !cur.pulse;
				break;
			case B_SAW:
				cur.saw = !cur.saw;
				break;
			case B_CHORUS_OFF:
				cur.chorus = 0;
				break;
			// I and II exclude each other, as on the Juno-106; pressing the
			// one that is lit a second time adds the other (the I+II of the
			// Juno-60, which needs two fingers there).
			case B_CHORUS_I:
				cur.chorus = cur.chorus == 1 ? 3 : 1;
				break;
			case B_CHORUS_II:
				cur.chorus = cur.chorus == 2 ? 3 : 2;
				break;
			case B_TRANSPOSE:
				if (armed == TRANSPOSE)
					armed = NONE;
				else if (transpose != 0)
					transpose = 0;
				else
					armed = TRANSPOSE;
				break;
			case B_POLY1:
				poly = 1;
				break;
			case B_POLY2:
				poly = 2;
				break;
			case B_MIDI_CH:
				armed = armed == MIDI_CH ? NONE : MIDI_CH;
				break;
			case B_GROUP:
				group = 1 - group;
				break;
			case B_MANUAL:
				takePanel(in);
				manual = true;
				armed = NONE;
				break;
			case B_WRITE:
				if (armed == WRITE)
					armed = NONE;
				else if (!in.protect)
					armed = WRITE;
				break;
			default:
				// SAVE, VERIFY, LOAD: the tape interface is not reproduced.
				break;
		}
	}

	/** `dt` is the time since the last call, for the blinking. */
	void update(const PanelIn& in, float dt) {
		if (first) {
			last = in;
			if (manual)
				takePanel(in);
			first = false;
		}
		// A control that moves takes its parameter over.
		for (int i = 0; i < S_COUNT; i++)
			if (manual || in.s[i] != last.s[i])
				cur.s[i] = in.s[i];
		if (manual || in.hpf != last.hpf)
			cur.hpf = (uint8_t) std::max(0, std::min(3, in.hpf));
		if (manual || in.pwmManual != last.pwmManual)
			cur.pwmManual = in.pwmManual;
		if (manual || in.envInverted != last.envInverted)
			cur.envInverted = in.envInverted;
		if (manual || in.vcaGate != last.vcaGate)
			cur.vcaGate = in.vcaGate;

		for (int b = 0; b < B_COUNT; b++)
			if (in.button[b] && !last.button[b])
				press(b, in);
		if (in.shift && !last.shift) {
			// The pedal steps through the eight numbers of the bank.
			if (!manual)
				number = (number + 1) % 8;
			load(index());
		}
		if (in.protect && armed == WRITE)
			armed = NONE;
		last = in;

		blink += dt;
		if (blink >= 0.5f)
			blink -= 0.5f * std::floor(blink / 0.5f);
		bool on = blink < 0.25f;

		leds[L_RANGE16] = cur.range == 0;
		leds[L_RANGE8] = cur.range == 1;
		leds[L_RANGE4] = cur.range >= 2;
		leds[L_PULSE] = cur.pulse;
		leds[L_SAW] = cur.saw;
		leds[L_CHORUS_I] = cur.chorus & 1;
		leds[L_CHORUS_II] = cur.chorus & 2;
		leds[L_TRANSPOSE] = armed == TRANSPOSE ? on : transpose != 0;
		leds[L_POLY1] = poly == 1;
		leds[L_POLY2] = poly == 2;
		leds[L_GROUP_A] = group == 0;
		leds[L_GROUP_B] = group == 1;
		leds[L_SAVE] = leds[L_VERIFY] = leds[L_LOAD] = false;

		if (armed == MIDI_CH) {
			if (midiChannel < 0) {
				digits[0] = 'A';
				digits[1] = 'L';
			}
			else {
				digits[0] = (midiChannel + 1) >= 10 ? '1' : ' ';
				digits[1] = (char) ('0' + (midiChannel + 1) % 10);
			}
			dots = on;
		}
		else if (armed == WRITE) {
			digits[0] = on ? (char) ('1' + bank) : ' ';
			digits[1] = on ? '-' : ' ';
			dots = true;
		}
		else {
			digits[0] = (char) ('1' + bank);
			digits[1] = manual ? '-' : (char) ('1' + number);
			dots = false;
		}
	}
};

}  // namespace juno
