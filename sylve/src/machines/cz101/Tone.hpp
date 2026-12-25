// A tone of the CZ-101 as its panel shows it, the numbers the machine makes
// of it, and Casio's system exclusive format. Header-only, free of <rack.hpp>.
//
// Sources:
//   [Manual]    ref/CZ101_owners_manual.pdf: the parameters, their ranges, the
//               initialized data (p. 36), the rate and level of the envelopes
//               (p. 32).
//   [SysEx]     ref/youngmonkey_casio_cz_sysex.txt: Casio's MIDI data format
//               for the CZ-101/1000/5000 written out (the 25 sections of a
//               tone, the vibrato and key follow values).
//   [Kasploosh] ref/kasploosh_CZ_MIDI_Specification_Envelope_Data.pdf: the six
//               tables of Casio's CZ-1 MIDI specification that turn the 0-99
//               of the display into the seven bits the chip receives, with
//               their formulas, checked by their author against the machine.
//               ref/kasploosh_cz_1-which_bits.txt: the sixteen bits of the
//               waveform.
//   [MAME]      ref/mame/upd933.cpp: what the chip does with these numbers.
#pragma once
#include "Upd933.hpp"

#include <vector>

namespace cz101 {

constexpr int kSteps = 8;

enum LineSelect {
	LINE_1,
	LINE_2,
	LINE_1_2,   // 1 + 2'
	LINE_1_1    // 1 + 1'
};

enum EnvKind {
	ENV_DCO,
	ENV_DCW,
	ENV_DCA
};

/** One envelope: eight steps of a rate and a level, a sustain point and an
end point [Manual, p. 14]. */
struct EnvData {
	uint8_t rate[kSteps] = {50, 50, 50, 50, 50, 50, 50, 50};
	uint8_t level[kSteps] = {};
	uint8_t sustain = 1;  // step that holds while the key is down, 0 if none
	uint8_t end = 8;      // last step, 1 to 8
};

struct LineData {
	uint8_t first = 1;   // wave form 1 to 8
	uint8_t second = 0;  // 0: none, or 1 to 8
	uint8_t dcwFollow = 0, dcaFollow = 0;  // key follow, 0 to 9
	EnvData env[3];      // ENV_DCO, ENV_DCW, ENV_DCA
};

/** The initialized data of the manual [Manual, p. 36]: a sawtooth that opens
and sounds for as long as the key is down. */
struct Tone {
	uint8_t lineSelect = LINE_1;
	int8_t octave = 0;       // -1, 0, +1
	uint8_t detuneDown = 0;  // 0: (+), 1: (-)
	uint8_t detuneOctave = 0, detuneNote = 0, detuneFine = 0;  // 0-3, 0-11, 0-60
	uint8_t ring = 0, noise = 0;
	uint8_t vibratoWave = 1;  // 1 triangle, 2 saw up, 3 saw down, 4 square
	uint8_t vibratoDelay = 0, vibratoRate = 0, vibratoDepth = 0;
	LineData line[2];

	Tone() {
		for (LineData& l : line) {
			// Pitch: rate 50, level 0 everywhere. Wave and amplitude: step 1 at
			// rate 99 and level 99, sustained; the others at rate 50, level 0.
			l.env[ENV_DCW].rate[0] = l.env[ENV_DCA].rate[0] = 99;
			l.env[ENV_DCW].level[0] = l.env[ENV_DCA].level[0] = 99;
		}
	}
};

// ---------------------------------------------------------------------------
// From the display to the machine [Kasploosh, tables 4.1 to 4.6]
// ---------------------------------------------------------------------------

/** Rate 0-99 to the seven bits of the chip. The wave envelope starts at 8:
its counter has twice the way to go, and 8 more is twice the speed, so a rate
takes the same time on the three envelopes. */
inline int rateToMachine(int kind, int rate) {
	rate = clampi(rate, 0, 99);
	if (kind == ENV_DCO)
		return rate * 127 / 99;
	if (kind == ENV_DCW)
		return rate * 119 / 99 + 8;
	return rate * 119 / 99;
}

inline int rateFromMachine(int kind, int m) {
	m &= 0x7f;
	if (kind == ENV_DCO)
		return m == 0 ? 0 : (m == 127 ? 99 : m * 99 / 127 + 1);
	if (kind == ENV_DCW)
		return m <= 8 ? 0 : (m == 127 ? 99 : (m - 8) * 99 / 119 + 1);
	return m == 0 ? 0 : (m >= 119 ? 99 : m * 99 / 119 + 1);
}

/** Level 0-99 to the seven bits of the chip. Pitch: up to 63 the value itself
(units of 1/16 semitone), above it four more, which sets bit 6 (units of two
semitones): 66 is an octave, and every 6 more another one [Manual, p. 32].
Amplitude: 28 more, 0.61 dB a step. Wave: stretched to 127. */
inline int levelToMachine(int kind, int level) {
	level = clampi(level, 0, 99);
	if (kind == ENV_DCO)
		return level > 63 ? level + 4 : level;
	if (kind == ENV_DCW)
		return level * 127 / 99;
	return level == 0 ? 0 : level + 28;
}

inline int levelFromMachine(int kind, int m) {
	m &= 0x7f;
	if (kind == ENV_DCO)
		return clampi(m > 63 ? m - 4 : m, 0, 99);
	if (kind == ENV_DCW)
		return m == 0 ? 0 : (m == 127 ? 99 : m * 99 / 127 + 1);
	return m == 0 ? 0 : clampi(m - 28, 0, 99);
}

/** The value behind a vibrato delay of 0-99 [SysEx, section 5: the table,
which this formula gives back]: the number itself up to 31, then sixteen
values to each doubling. */
inline int vibratoDelayValue(int n) {
	n = clampi(n, 0, 99);
	if (n < 32)
		return n;
	int e = n / 16 - 1;
	return ((16 + n % 16) << e) + (1 << e) - 1;
}

/** Vibrato depth [SysEx, section 7]: one more than the number up to 31, the
same doublings after, and 768 for 99. In 1/64 semitone this is half a semitone
at 31, one at 47, two at 63, four at 79, eight at 95 and an octave at 99. */
inline int vibratoDepthValue(int n) {
	n = clampi(n, 0, 99);
	if (n == 99)
		return 0x300;
	if (n < 32)
		return n + 1;
	int e = n / 16 - 1;
	return ((16 + n % 16) << e) + (2 << e) - 1;
}

/** Vibrato rate [SysEx, section 6]: 32 times the same law (without the
exception for 99): 0x20 to 0x53E0. */
inline int vibratoRateValue(int n) {
	n = clampi(n, 0, 99);
	if (n < 32)
		return 32 * (n + 1);
	int e = n / 16 - 1;
	return 32 * (((16 + n % 16) << e) + (2 << e) - 1);
}

/** The value behind a key follow of 0-9 [SysEx, sections 9 and 10]. */
inline int dcaFollowValue(int n) {
	static const uint8_t table[10] = {0x00, 0x08, 0x11, 0x1A, 0x24, 0x2F, 0x3A, 0x45, 0x52, 0x5F};
	return table[clampi(n, 0, 9)];
}
inline int dcwFollowValue(int n) {
	static const uint8_t table[10] = {0x00, 0x1F, 0x2C, 0x39, 0x46, 0x53, 0x60, 0x6E, 0x92, 0xFF};
	return table[clampi(n, 0, 9)];
}

/** The fine detune 0-60 in the 64ths of a semitone the machine stores: the
codes 16, 32 and 48 are skipped [SysEx, section 3]. */
inline int detuneFineValue(int fine) {
	fine = clampi(fine, 0, 60);
	return fine == 0 ? 0 : fine + (fine - 1) / 15;
}
inline int detuneFineFromValue(int value) {
	value &= 0x3f;
	return clampi(value - value / 16, 0, 60);
}

/** The waveform word of the chip for a line [SysEx, section 8; Kasploosh,
"Which bits?"; MAME, registers 68-6f]:
    fff sss e www r pp m ..
first wave, second wave, second enabled, window, ring, pitch modulation, mute.
The panel's waves 6, 7 and 8 are wave 6 under the windows 1, 2 and 3. There is
one window for both waves: when both are resonances, that of the first. */
struct WaveBits {
	int first = 0, second = 0, window = 0;
};

inline WaveBits waveBits(int first, int second) {
	static const int code[9] = {0, 0, 1, 2, 4, 5, 6, 6, 6};
	WaveBits b;
	first = clampi(first, 1, 8);
	second = clampi(second, 0, 8);
	b.first = code[first];
	b.second = second ? code[second] : b.first;
	if (first >= 6)
		b.window = first - 5;
	else if (second >= 6)
		b.window = second - 5;
	return b;
}

inline uint16_t waveWord(int first, int second, bool ring, bool noise) {
	WaveBits b = waveBits(first, second);
	int word = (b.first << 13) | (b.window << 6);
	if (second)
		word |= (b.second << 10) | (1 << 9);
	if (ring)
		word |= 4 << 3;
	if (noise)
		word |= 3 << 3;
	return (uint16_t) word;
}

/** A wave of the chip as a number of the panel. The two waves the panel does
not have (silence and the double pulse) become the saw and the pulse. */
inline int panelWave(int code, int window) {
	switch (code & 7) {
		case 1: return 2;
		case 2:
		case 7: return 3;
		case 4: return 4;
		case 5: return 5;
		case 6: return window >= 1 && window <= 3 ? 5 + window : 6;
		default: return 1;
	}
}

// ---------------------------------------------------------------------------
// System exclusive [SysEx]
// ---------------------------------------------------------------------------
//
// A tone is 128 bytes in 25 sections, each byte sent as two nibbles, the low
// one first: 256 bytes. It travels as
//   F0 44 00 00 7n 20 pp <256> F7   to the machine (264 bytes), or
//   F0 44 00 00 7n 30 <256> F7      from it (263 bytes),
// n the channel and pp the place it goes to. The CZ-101 has no bank message:
// a file of several tones is these messages one after the other.

constexpr int kToneBytes = 128;
constexpr int kSysexBytes = 264;

inline void envToBytes(const EnvData& e, int kind, uint8_t* out) {
	int end = clampi(e.end, 1, kSteps);
	out[0] = (uint8_t) (end - 1);
	int previous = 0;
	for (int i = 0; i < kSteps; i++) {
		// The end point has level 0 [Manual, p. 16].
		int level = i == end - 1 ? 0 : clampi(e.level[i], 0, 99);
		int rate = rateToMachine(kind, e.rate[i]);
		// Bit 7 of the rate: the level comes down on this step.
		if (level < previous)
			rate |= 0x80;
		int m = levelToMachine(kind, level);
		// Bit 7 of the level: the sustain point.
		if (e.sustain == i + 1)
			m |= 0x80;
		out[1 + 2 * i] = (uint8_t) rate;
		out[2 + 2 * i] = (uint8_t) m;
		previous = level;
	}
}

inline void envFromBytes(const uint8_t* in, int kind, EnvData& e) {
	e.end = (uint8_t) (clampi(in[0] & 7, 0, 7) + 1);
	e.sustain = 0;
	for (int i = 0; i < kSteps; i++) {
		e.rate[i] = (uint8_t) rateFromMachine(kind, in[1 + 2 * i]);
		e.level[i] = (uint8_t) levelFromMachine(kind, in[2 + 2 * i]);
		if ((in[2 + 2 * i] & 0x80) && !e.sustain)
			e.sustain = (uint8_t) (i + 1);
	}
}

/** The 128 bytes of a tone. */
inline void toneToBytes(const Tone& t, uint8_t* b) {
	static const uint8_t vibratoWave[5] = {0x08, 0x08, 0x04, 0x20, 0x02};
	// The line select of the format: 0: 1, 1: 2, 2: 1+1', 3: 1+2'.
	static const uint8_t lineCode[4] = {0, 1, 3, 2};
	int octave = t.octave > 0 ? 1 : (t.octave < 0 ? 2 : 0);
	b[0] = (uint8_t) ((octave << 2) | lineCode[t.lineSelect & 3]);
	b[1] = t.detuneDown ? 1 : 0;
	b[2] = (uint8_t) detuneFineValue(t.detuneFine);
	b[3] = (uint8_t) (clampi(t.detuneOctave, 0, 3) * 12 + clampi(t.detuneNote, 0, 11));
	b[4] = vibratoWave[clampi(t.vibratoWave, 1, 4)];
	const int three[3][2] = {{t.vibratoDelay, vibratoDelayValue(t.vibratoDelay)}, {t.vibratoRate, vibratoRateValue(t.vibratoRate)},
		{t.vibratoDepth, vibratoDepthValue(t.vibratoDepth)}};
	for (int i = 0; i < 3; i++) {
		b[5 + 3 * i] = (uint8_t) clampi(three[i][0], 0, 99);
		b[6 + 3 * i] = (uint8_t) (three[i][1] >> 8);
		b[7 + 3 * i] = (uint8_t) (three[i][1] & 0xff);
	}
	for (int l = 0; l < 2; l++) {
		const LineData& d = t.line[l];
		uint8_t* p = b + 14 + 57 * l;
		// The modulation travels with the first line only.
		uint16_t word = waveWord(d.first, d.second, l == 0 && t.ring, l == 0 && t.noise);
		p[0] = (uint8_t) (word >> 8);
		p[1] = (uint8_t) (word & 0xff);
		p[2] = (uint8_t) clampi(d.dcaFollow, 0, 9);
		p[3] = (uint8_t) dcaFollowValue(d.dcaFollow);
		p[4] = (uint8_t) clampi(d.dcwFollow, 0, 9);
		p[5] = (uint8_t) dcwFollowValue(d.dcwFollow);
		envToBytes(d.env[ENV_DCA], ENV_DCA, p + 6);
		envToBytes(d.env[ENV_DCW], ENV_DCW, p + 23);
		envToBytes(d.env[ENV_DCO], ENV_DCO, p + 40);
	}
}

inline void toneFromBytes(const uint8_t* b, Tone& t) {
	static const uint8_t lineOf[4] = {LINE_1, LINE_2, LINE_1_1, LINE_1_2};
	t = Tone();
	t.lineSelect = lineOf[b[0] & 3];
	int octave = (b[0] >> 2) & 3;
	t.octave = (int8_t) (octave == 1 ? 1 : (octave == 2 ? -1 : 0));
	t.detuneDown = b[1] & 1;
	t.detuneFine = (uint8_t) detuneFineFromValue(b[2]);
	t.detuneOctave = (uint8_t) clampi(b[3] / 12, 0, 3);
	t.detuneNote = (uint8_t) (b[3] % 12);
	t.vibratoWave = b[4] == 0x04 ? 2 : (b[4] == 0x20 ? 3 : (b[4] == 0x02 ? 4 : 1));
	t.vibratoDelay = (uint8_t) clampi(b[5], 0, 99);
	t.vibratoRate = (uint8_t) clampi(b[8], 0, 99);
	t.vibratoDepth = (uint8_t) clampi(b[11], 0, 99);
	for (int l = 0; l < 2; l++) {
		LineData& d = t.line[l];
		const uint8_t* p = b + 14 + 57 * l;
		int word = (p[0] << 8) | p[1];
		int window = (word >> 6) & 7;
		d.first = (uint8_t) panelWave(word >> 13, window);
		d.second = (word & (1 << 9)) ? (uint8_t) panelWave(word >> 10, window) : 0;
		if (d.second == d.first)
			d.second = 0;
		if (l == 0) {
			int mod = (word >> 3) & 7;
			t.ring = (mod & 4) ? 1 : 0;
			t.noise = (mod & 3) == 3 ? 1 : 0;
		}
		d.dcaFollow = (uint8_t) clampi(p[2], 0, 9);
		d.dcwFollow = (uint8_t) clampi(p[4], 0, 9);
		envFromBytes(p + 6, ENV_DCA, d.env[ENV_DCA]);
		envFromBytes(p + 23, ENV_DCW, d.env[ENV_DCW]);
		envFromBytes(p + 40, ENV_DCO, d.env[ENV_DCO]);
	}
}

/** One tone as the message that sends it to the machine: 264 bytes. */
inline void writeSysex(const Tone& t, int place, uint8_t* out) {
	uint8_t bytes[kToneBytes];
	toneToBytes(t, bytes);
	const uint8_t head[7] = {0xF0, 0x44, 0x00, 0x00, 0x70, 0x20, (uint8_t) (place & 0x7f)};
	std::memcpy(out, head, 7);
	for (int i = 0; i < kToneBytes; i++) {
		out[7 + 2 * i] = bytes[i] & 0x0f;
		out[8 + 2 * i] = bytes[i] >> 4;
	}
	out[kSysexBytes - 1] = 0xF7;
}

/** Reads every tone of a file: each Casio message that carries 256 nibbles,
in the form sent to the machine, in the form the machine sends, or with the
bytes of a longer tone after them (a CZ-1 tone, of which only the part it
shares with the CZ-101 is read) (est. for that last case: the CZ-1 format was
not checked). */
inline std::vector<Tone> readSysex(const uint8_t* data, size_t size) {
	std::vector<Tone> tones;
	size_t i = 0;
	while (i < size) {
		if (data[i] != 0xF0) {
			i++;
			continue;
		}
		size_t end = i + 1;
		while (end < size && data[end] != 0xF7 && data[end] != 0xF0)
			end++;
		// data[i] is F0; data[end] is F7 (or the file stops).
		if (end < size && data[end] == 0xF7 && end - i >= 6 + 2 * kToneBytes && data[i + 1] == 0x44 && data[i + 2] == 0x00
			&& data[i + 3] == 0x00 && (data[i + 4] & 0xF0) == 0x70) {
			size_t start = 0;
			if (data[i + 5] == 0x20 && end - i >= 7 + 2 * kToneBytes)
				start = i + 7;
			else if (data[i + 5] == 0x30)
				start = i + 6;
			if (start) {
				uint8_t bytes[kToneBytes];
				bool valid = true;
				for (int k = 0; k < kToneBytes && valid; k++) {
					uint8_t lo = data[start + 2 * k], hi = data[start + 2 * k + 1];
					valid = lo < 16 && hi < 16;
					bytes[k] = (uint8_t) (lo | (hi << 4));
				}
				if (valid) {
					Tone t;
					toneFromBytes(bytes, t);
					tones.push_back(t);
				}
			}
		}
		i = end;
	}
	return tones;
}

}  // namespace cz101
