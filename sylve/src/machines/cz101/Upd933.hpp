// The sound chip of the CZ-101: one NEC uPD933, eight oscillators that read a
// cosine table through a bent phase ("phase distortion"), each with three
// envelope generators (DCA volume, DCW depth of the bend, DCO pitch).
// Header-only, free of <rack.hpp>.
//
// Sources, cited in the comments:
//   [MAME]    ref/mame/upd933.cpp and upd933.h, the uPD933 device of MAME by
//             Devin Acker (BSD-3-Clause). The arithmetic below (widths of the
//             counters, the phase transfer of each waveform, the windows, the
//             envelope law, the pitch and volume tables, the order of the
//             voices) follows that device; the code is written anew, with
//             typed calls in place of the three-byte bus protocol.
//   [Service] ref/CZ101_CZ1000_service_notes.pdf (schematic of the CZ-101) and
//             ref/CZ1_service_manual.pdf (pages 39-46: the same chip, the DAC,
//             the expander and the sample and hold, explained).
//   [Patent]  ref/patent_US4658691.txt: half a cosine of 2048 steps in ROM, a
//             comparator and a divider that bend a 12-bit phase.
//   [Kasploosh] ref/kasploosh_cz_*.txt: the eight waves and the windows seen
//             on an oscilloscope, bit by bit.
//   (est.) marks what no document gives.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace cz101 {

constexpr double kPi = 3.14159265358979323846;

inline int clampi(int x, int lo, int hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** The crystal is 8.96 MHz [Service, CZ-101 schematic: "f=8.96 MHz"]; the chip
receives half of it, 4.48 MHz [Service, CZ-1 p. 42, pin 8], and makes one
sample every 112 clocks [MAME]: 40 kHz, the rate of its sample and hold signal
[Service, CZ-1 p. 42, pin 13: "40 KHz sampling signal"; CZ-101 schematic:
"S/H=40KHz"]. */
constexpr double kChipClock = 8.96e6 / 2.0;
constexpr int kClocksPerSample = 112;
constexpr double kChipRate = kChipClock / kClocksPerSample;

/** The standard pitch of the machine: A4 = 442 Hz [CZ-1 Manual, "A4 = 442Hz";
MAME, "A4 is note 62, 442 Hz"]. */
constexpr double kChipA4 = 442.0;

struct Upd933 {
	static constexpr int kVoices = 8;
	// Fixed point of the device [MAME].
	static constexpr unsigned kNoteShift = 9;        // the pitch is in 1/512 semitone
	static constexpr unsigned kPitchShift = 20;      // fraction of a table step
	static constexpr unsigned kPitchFineShift = 12;
	static constexpr unsigned kVolumeShift = 12;
	static constexpr unsigned kDcaShift = 16, kDcwShift = 16, kDcoShift = 11;

	/** The waveform numbers of the chip [MAME; Kasploosh, "Your basic
	waveforms"]: the panel knows 0, 1, 2, 4, 5 and, under a window, 6. */
	enum Wave {
		W_SAW,
		W_SQUARE,
		W_PULSE,
		W_NULL,
		W_DOUBLE_SINE,
		W_SAW_PULSE,
		W_RESONANCE,
		W_DOUBLE_PULSE
	};
	/** The windows [MAME; Kasploosh, "Window function explained"]: the panel
	knows 1, 2 and 3, which with wave 6 make RESONANCE I, II and III. */
	enum Window {
		WIN_NONE,
		WIN_SAW,
		WIN_TRIANGLE,
		WIN_TRAPEZOID,
		WIN_PULSE,
		WIN_DOUBLE_SAW
	};

	/** One envelope generator: a counter that walks to a target by a fixed
	amount per sample, and asks for the next step when it gets there [MAME]. */
	struct Env {
		uint8_t direction = 0;  // 0 up, 1 down
		uint8_t sustain = 1;    // stays on the target without asking for more
		uint8_t irq = 0;        // the target is reached: the processor is called
		uint32_t rate = 0, target = 0, current = 0;

		void update() {
			if (current != target) {
				if (!direction) {
					// Asked to rise while above the target: it lands on it at once.
					if (current > target || target - current <= rate)
						current = target;
					else
						current += rate;
				}
				else {
					if (current < target || current - target <= rate)
						current = target;
					else
						current -= rate;
				}
			}
			if (!sustain && current == target) {
				irq = 1;
				sustain = 1;  // asks once only
			}
		}
	};

	struct Voice {
		uint8_t wave[2] = {0, 0};
		uint8_t window = 0, ringMod = 0, pitchMod = 0, muteOther = 0;
		uint16_t pitch = 0;        // semitones, 7.9 fixed point
		uint32_t position = 0;     // bit 31: which of the two waves; 30-20: table step
		uint32_t pitchStep = 0;
		uint16_t dcwLimit = 0;
		int16_t pmLevel = 0;
	};

	uint16_t cosine[0x800];
	uint32_t pitchTable[0x80];
	uint16_t pitchFine[0x200];
	uint16_t volume[0x200];

	Voice voice[kVoices];
	Env dca[kVoices], dcw[kVoices], dco[kVoices];
	uint32_t sampleCount = 0;
	int16_t lastSample = 0;
	uint32_t noise = 0x1D872B41u;

	Upd933() {
		// One cycle of (1 - cos) / 2 on 12 bits, 2048 steps [MAME]. The patent
		// stores the half cycle and reads it back and forth [Patent].
		for (int i = 0; i < 0x800; i++)
			cosine[i] = (uint16_t) (0xfff * (1.0 - std::cos(2.0 * kPi * i / 0x7ff)) / 2.0);
		// Table steps per sample of each semitone: note 62 is A4, 442 Hz [MAME].
		for (int i = 0; i < 0x80; i++) {
			double freq = kChipA4 * std::pow(2.0, (i - 62) / 12.0);
			pitchTable[i] = (uint32_t) ((double) (1u << kPitchShift) * (freq * 0x800 / kChipRate));
		}
		// What 1/512 semitone adds, as a fraction on 12 bits [MAME].
		for (int i = 0; i < 0x200; i++)
			pitchFine[i] = (uint16_t) ((double) (1u << kPitchFineShift) * (std::pow(2.0, (double) i / (12.0 * 0x200)) - 1.0));
		// Volume: exponential, 13 bits over 511 steps, 0.153 dB a step; it also
		// brings the 12-bit wave to 13 bits [MAME].
		volume[0] = 0;
		for (int i = 1; i < 0x200; i++)
			volume[i] = (uint16_t) std::pow((double) (2u << kVolumeShift), (double) i / 0x1ff);
		reset();
	}

	void reset() {
		for (int i = 0; i < kVoices; i++) {
			voice[i] = Voice();
			dca[i] = dcw[i] = dco[i] = Env();
		}
		sampleCount = 0;
		lastSample = 0;
	}

	// --- What the processor writes ---------------------------------------------

	/** A rate of seven bits: a mantissa of 8 to 15 and an exponent of 0 to 15.
	Eight more doubles the speed [MAME, env_rate]. */
	static uint32_t envRate(int data) {
		return (uint32_t) (8 | (data & 7)) << ((data & 0x7f) >> 3);
	}

	/** Registers 00-07: one step of the volume envelope [MAME]. `level` is on
	seven bits and becomes four steps of the volume table each. */
	void setDca(int v, bool down, int rate, bool sustain, int level) {
		Env& e = dca[v];
		e.direction = down;
		e.rate = envRate(rate);
		e.sustain = sustain;
		e.target = (uint32_t) (level & 0x7f) << (kDcaShift + 2);
		e.irq = 0;
	}

	/** Registers 20-27: one step of the wave envelope, same bits [MAME]. The
	level reaches 127 * 8 = 1016 of the 1024 steps of a half cycle. */
	void setDcw(int v, bool down, int rate, bool sustain, int level) {
		Env& e = dcw[v];
		e.direction = down;
		e.rate = envRate(rate);
		e.sustain = sustain;
		e.target = (uint32_t) (level & 0x7f) << (kDcwShift + 3);
		e.irq = 0;
	}

	/** Registers 10-17: one step of the pitch envelope [MAME]. Six bits of
	level, in units of 1/16 semitone (6.25 cents), or of 2 semitones when bit 6
	is set. */
	void setDco(int v, bool down, int rate, bool sustain, int level) {
		Env& e = dco[v];
		e.direction = down;
		e.rate = envRate(rate);
		e.sustain = sustain;
		e.target = (uint32_t) (level & 0x3f) << (kDcoShift + 5);
		if (level & 0x40)
			e.target <<= 5;
		e.irq = 0;
	}

	/** Registers 60-67: the pitch, semitones in 7.9 fixed point [MAME]. */
	void setPitch(int v, int pitch) {
		pitch = clampi(pitch, 0, 0xffff);
		if (voice[v].pitch != pitch) {
			voice[v].pitch = (uint16_t) pitch;
			updatePitchStep(v);
		}
	}

	/** Registers 68-6f, the waveform half: the two waves played on alternate
	cycles and the window [MAME; Kasploosh]. */
	void setWaveform(int v, int first, int second, int window) {
		voice[v].wave[0] = (uint8_t) (first & 7);
		voice[v].wave[1] = (uint8_t) (second & 7);
		voice[v].window = (uint8_t) (window & 7);
	}

	/** Registers 68-6f, the modulation half. On the bus these bits travel with
	the waveform of the voice two places further and only even voices have
	them [MAME]; here they are set on the voice they act on. `pitchMod`: 2 the
	other voice of the pair, 3 noise. */
	void setModulation(int v, bool ring, int pitchMod, bool muteOther) {
		voice[v].ringMod = ring;
		voice[v].pitchMod = (uint8_t) (pitchMod & 3);
		voice[v].muteOther = muteOther;
	}

	/** Registers 98-9f: the phase counter. The CZ-101 writes zero here when a
	note starts, which restarts the oscillator [MAME, "cz101 sets these to zero
	when starting a note to reset the oscillator"]. */
	void setPhase(int v, int value) {
		voice[v].position = (uint32_t) (value & 0xffff) << (kPitchShift - 4);
	}

	// --- One sample --------------------------------------------------------------

	/** The voices are computed in this order, so that each odd voice ("line
	1") comes just before the even one it modulates ("line 2") [MAME]. */
	static int order(int i) {
		static const int map[kVoices] = {5, 0, 7, 2, 1, 4, 3, 6};
		return map[i];
	}

	/** The sum of the eight voices: one sample of the chip at 40 kHz. A voice
	at full volume spans about +/-3884, the eight of them 16 bits. */
	int32_t clock() {
		int32_t sum = 0;
		for (int i = 0; i < kVoices; i++)
			sum += update(order(i));
		sampleCount++;
		return clampi(sum, -32768, 32767);
	}

	/** Where the bent phase points in the cosine table, for a counter position
	of 0 to 0x7ff and a depth `dcw` of 0 to 1016 [MAME]. The slopes come from a
	division, as in the patent [Patent, divider DIV]. */
	static int transfer(int wave, int pos, int dcw) {
		const int pivot = 0x400 - dcw;
		switch (wave & 7) {
			case W_SAW:  // rises on [0, pivot), falls on [pivot, 0x800)
				if (pos < pivot)
					return pos * 0x400 / pivot;
				return 0x400 + (pos - pivot) * 0x400 / (0x800 - pivot);
			case W_SQUARE: {  // rises on [0, pivot), holds, then the same inverted
				int half = pos & 0x3ff;
				int phase = half < pivot ? half * 0x400 / pivot : 0x3ff;
				return phase | (pos & 0x400);
			}
			case W_PULSE:  // rises and falls on [0, 2 pivot), then stays low
				if (pos < pivot * 2)
					return pos * 0x800 / (pivot * 2);
				return 0x7ff;
			case W_NULL:  // silent (not on the panel)
				return 0;
			case W_DOUBLE_SINE:  // one cycle on [0, pivot), another on the rest
				if (pos < pivot)
					return pos * 0x800 / pivot;
				return (pos - pivot) * 0x800 / (0x800 - pivot);
			case W_SAW_PULSE:  // rises on the first half, falls on [0x400, 0x400 + pivot)
				if (pos < 0x400)
					return pos;
				if (pos < pivot + 0x400)
					return 0x400 + (pos & 0x3ff) * 0x400 / pivot;
				return 0x7ff;
			case W_RESONANCE:
				// The frequency is multiplied by 1 + dcw / 64 (1 to 16.9) and the
				// cosine restarts with each cycle of the note.
				return (pos + ((pos * dcw) >> 6)) & 0x7ff;
			default: {  // double pulse (not on the panel)
				int half = pos & 0x3ff;
				return half < pivot ? half * 0x400 / pivot : 0x7ff;
			}
		}
	}

	/** How much the window takes away, 0 to 0x7ff of 0x800 [MAME]. */
	static int windowAt(int window, int pos) {
		switch (window & 7) {
			case WIN_NONE: return 0;
			case WIN_SAW: return pos;  // full at the start, nothing at the end
			case WIN_TRIANGLE: {
				int w = (pos & 0x3ff) * 2;
				return pos < 0x400 ? w ^ 0x7fe : w;
			}
			case WIN_TRAPEZOID: return pos >= 0x400 ? (pos & 0x3ff) * 2 : 0;
			case WIN_PULSE: return pos < 0x400 ? pos * 2 : 0x7ff;
			default: return (0x3ff ^ (pos & 0x3ff)) * 2;  // double saw
		}
	}

	int16_t update(int v) {
		Voice& vc = voice[v];
		const int pos = (int) ((vc.position >> kPitchShift) & 0x7ff);
		const int which = (int) (vc.position >> (kPitchShift + 11)) & 1;
		const int dcwNow = std::min((int) (dcw[v].current >> kDcwShift), (int) vc.dcwLimit);

		int sample = cosine[transfer(vc.wave[which], pos, dcwNow)];
		int window = windowAt(vc.window, pos);
		if (window)
			sample = sample * (0x800 - window) / 0x800;

		// Volume, then the wave is centred on zero.
		const int vol = volume[dca[v].current >> kDcaShift];
		sample = (sample * vol) >> kVolumeShift;
		sample -= vol / 2;

		// Ring modulation: by the voice computed just before, its volume
		// included. "Mute" takes that voice away from the sum.
		if (vc.ringMod)
			sample = sample * lastSample / 0x1000;
		if (vc.muteOther)
			sample -= lastSample;

		const uint32_t oldDco = dco[v].current;
		const int16_t oldPm = vc.pmLevel;
		dca[v].update();
		dcw[v].update();
		dco[v].update();

		// The pitch modulation takes a new value every 8 samples [MAME].
		if (!(sampleCount & 7)) {
			switch (vc.pitchMod & 3) {
				case 2: vc.pmLevel = lastSample; break;
				case 3:
					// Noise: the base pitch, or 32 semitones above it [MAME]. The
					// generator of the chip is not documented; this one is a
					// 32-bit xorshift (est.).
					noise ^= noise << 13;
					noise ^= noise >> 17;
					noise ^= noise << 5;
					vc.pmLevel = (int16_t) ((noise >> 9) & (32u << kNoteShift));
					break;
				default: vc.pmLevel = 0; break;
			}
		}
		if (((oldDco ^ dco[v].current) >> kDcoShift) || oldPm != vc.pmLevel)
			updatePitchStep(v);

		vc.position += vc.pitchStep;
		lastSample = (int16_t) sample;
		return (int16_t) sample;
	}

	void updatePitchStep(int v) {
		Voice& vc = voice[v];
		const int32_t pitch = (int32_t) (vc.pitch + (dco[v].current >> kDcoShift)) + vc.pmLevel;
		uint32_t step = 0;
		// Past the last semitone the oscillator stops [MAME].
		if (pitch > 0 && pitch < (1 << 16)) {
			const int note = pitch >> kNoteShift;
			const int fine = pitch & ((1 << kNoteShift) - 1);
			step = pitchTable[note];
			if (fine)
				step += (step >> kPitchFineShift) * pitchFine[fine];
		}
		vc.pitchStep = step;
		// The depth of the bend is held back as the pitch rises, so that the
		// steepest part of the phase always lasts four samples: a narrow pulse
		// stays audible and the highest notes come out as sines [MAME].
		vc.dcwLimit = (uint16_t) (0x400 - std::min<uint32_t>(0x400u, step >> (kPitchShift - 2)));
	}

	/** Frequency of a voice in Hz, from its step. */
	double frequency(int v) const {
		return (double) voice[v].pitchStep / (double) (1u << kPitchShift) / 0x800 * kChipRate;
	}
};

/** The 12-bit converter and the expander that follows it [Service, CZ-1
pp. 43-45; CZ-101 schematic: twelve outputs DO4-DO15 to a resistor ladder, and
three more, DO1-DO3, to a 4051 that taps a 24K-12K-6K-3K-3K divider]: the chip
gives twelve bits and one of five gains, 1, 1/2, 1/4, 1/8 or 1/16, so that
small signals keep their resolution. Seen from the 16-bit sum, the step is 1
below 2048, then 2, 4, 8 and 16.

How the chip chooses the gain and rounds the twelve bits is not documented:
here, the smallest gain that holds the sample, and the low bits dropped
(est.). The errors of the real resistors are not reproduced. */
inline int expanderOutput(int sum) {
	sum = clampi(sum, -32768, 32767);
	for (int shift = 0; shift < 4; shift++) {
		int mantissa = sum >> shift;
		if (mantissa >= -2048 && mantissa <= 2047)
			return mantissa * (1 << shift);
	}
	return (sum >> 4) * 16;
}

}  // namespace cz101
