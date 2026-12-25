// A DX7 voice: its 145 parameters, the INIT VOICE, and the two forms it takes
// in a System Exclusive message [SysEx; Manual, "MIDI data format"]. Free of
// <rack.hpp>.
#pragma once
#include "Tables.hpp"

#include <cstring>

namespace fm7 {

/** One operator, in the order of the single voice format. */
struct OpPatch {
	uint8_t rate[4] = {99, 99, 99, 99};
	uint8_t level[4] = {99, 99, 99, 0};
	uint8_t breakPoint = 0;   // 0-99, A-1 to C8; 39 is C3
	uint8_t leftDepth = 0, rightDepth = 0;
	uint8_t leftCurve = 0, rightCurve = 0;  // 0 -LIN, 1 -EXP, 2 +EXP, 3 +LIN
	uint8_t rateScaling = 0;                // 0-7
	uint8_t ampModSens = 0;                 // 0-3
	uint8_t velocitySens = 0;               // 0-7
	uint8_t outputLevel = 0;                // 0-99
	uint8_t fixed = 0;                      // 0 ratio, 1 fixed
	uint8_t coarse = 1;                     // 0-31
	uint8_t fine = 0;                       // 0-99
	uint8_t detune = 7;                     // 0-14, 7 is no detune
	uint8_t on = 1;                         // not part of a stored voice
};

/** A voice. `op[0]` is operator 1 (the SysEx formats start with operator 6).
The defaults are the INIT VOICE of the machine: what its VOICE INIT function
loads [ROM PATCH_INIT_VOICE_BUFFER]. */
struct Patch {
	OpPatch op[kOps];
	uint8_t pitchRate[4] = {99, 99, 99, 99};
	uint8_t pitchLevel[4] = {50, 50, 50, 50};
	uint8_t algorithm = 0;  // 0-31
	uint8_t feedback = 0;   // 0-7
	uint8_t oscSync = 1;
	uint8_t lfoSpeed = 35, lfoDelay = 0, lfoPitchDepth = 0, lfoAmpDepth = 0;
	uint8_t lfoSync = 1;
	uint8_t lfoWave = 0;       // 0 triangle, saw down, saw up, square, sine, 5 S/HOLD
	uint8_t pitchModSens = 3;  // 0-7
	uint8_t transpose = 24;    // 0-48, 24 is C3
	char name[11] = "INIT VOICE";

	Patch() {
		op[0].outputLevel = 99;
	}
};

static constexpr int kVoiceBytes = 155;    // one voice, one parameter per byte
static constexpr int kPackedBytes = 128;   // one voice of a 32-voice bank
static constexpr int kBankVoices = 32;
static constexpr int kBankBytes = kBankVoices * kPackedBytes;

/** Largest value of each of the 21 bytes of an operator and of the 19 voice
parameters that follow, in the single voice format [SysEx D]. */
static const uint8_t kOpMax[21] = {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 3, 3, 7, 3, 7, 99, 1, 31, 99, 14};
static const uint8_t kVoiceMax[19] = {99, 99, 99, 99, 99, 99, 99, 99, 31, 7, 1, 99, 99, 99, 99, 1, 5, 7, 48};

inline uint8_t limited(int value, int max) {
	return (uint8_t) clampi(value, 0, max);
}

/** The 155 bytes of the single voice format: 21 per operator from 6 down to
1, then the 19 voice parameters and the name. */
inline void toVoiceBytes(const Patch& p, uint8_t* d) {
	for (int i = 0; i < kOps; i++) {
		const OpPatch& o = p.op[kOps - 1 - i];
		uint8_t* b = d + 21 * i;
		std::memcpy(b, o.rate, 4);
		std::memcpy(b + 4, o.level, 4);
		b[8] = o.breakPoint;
		b[9] = o.leftDepth;
		b[10] = o.rightDepth;
		b[11] = o.leftCurve;
		b[12] = o.rightCurve;
		b[13] = o.rateScaling;
		b[14] = o.ampModSens;
		b[15] = o.velocitySens;
		b[16] = o.outputLevel;
		b[17] = o.fixed;
		b[18] = o.coarse;
		b[19] = o.fine;
		b[20] = o.detune;
	}
	uint8_t* g = d + 126;
	std::memcpy(g, p.pitchRate, 4);
	std::memcpy(g + 4, p.pitchLevel, 4);
	g[8] = p.algorithm;
	g[9] = p.feedback;
	g[10] = p.oscSync;
	g[11] = p.lfoSpeed;
	g[12] = p.lfoDelay;
	g[13] = p.lfoPitchDepth;
	g[14] = p.lfoAmpDepth;
	g[15] = p.lfoSync;
	g[16] = p.lfoWave;
	g[17] = p.pitchModSens;
	g[18] = p.transpose;
	for (int i = 0; i < 10; i++)
		d[145 + i] = (uint8_t) (p.name[i] ? p.name[i] & 0x7F : ' ');
}

/** The reverse. Values out of range (a damaged file) are brought back into
range, as the machine does when it loads a voice. */
inline void fromVoiceBytes(const uint8_t* d, Patch& p) {
	for (int i = 0; i < kOps; i++) {
		OpPatch& o = p.op[kOps - 1 - i];
		uint8_t b[21];
		for (int k = 0; k < 21; k++)
			b[k] = limited(d[21 * i + k], kOpMax[k]);
		std::memcpy(o.rate, b, 4);
		std::memcpy(o.level, b + 4, 4);
		o.breakPoint = b[8];
		o.leftDepth = b[9];
		o.rightDepth = b[10];
		o.leftCurve = b[11];
		o.rightCurve = b[12];
		o.rateScaling = b[13];
		o.ampModSens = b[14];
		o.velocitySens = b[15];
		o.outputLevel = b[16];
		o.fixed = b[17];
		o.coarse = b[18];
		o.fine = b[19];
		o.detune = b[20];
		o.on = 1;
	}
	uint8_t g[19];
	for (int k = 0; k < 19; k++)
		g[k] = limited(d[126 + k], kVoiceMax[k]);
	std::memcpy(p.pitchRate, g, 4);
	std::memcpy(p.pitchLevel, g + 4, 4);
	p.algorithm = g[8];
	p.feedback = g[9];
	p.oscSync = g[10];
	p.lfoSpeed = g[11];
	p.lfoDelay = g[12];
	p.lfoPitchDepth = g[13];
	p.lfoAmpDepth = g[14];
	p.lfoSync = g[15];
	p.lfoWave = g[16];
	p.pitchModSens = g[17];
	p.transpose = g[18];
	for (int i = 0; i < 10; i++) {
		uint8_t c = d[145 + i] & 0x7F;
		p.name[i] = (char) (c < 32 ? ' ' : c);
	}
	p.name[10] = 0;
}

/** The 128 bytes of a voice in a bank: 17 per operator, some parameters
sharing a byte [SysEx F]. */
inline void packVoice(const uint8_t* v, uint8_t* d) {
	for (int i = 0; i < kOps; i++) {
		const uint8_t* s = v + 21 * i;
		uint8_t* b = d + 17 * i;
		std::memcpy(b, s, 11);
		b[11] = (uint8_t) ((s[11] & 3) | ((s[12] & 3) << 2));     // left curve, right curve
		b[12] = (uint8_t) ((s[13] & 7) | ((s[20] & 15) << 3));    // rate scaling, detune
		b[13] = (uint8_t) ((s[14] & 3) | ((s[15] & 7) << 2));     // amp mod sens, velocity sens
		b[14] = s[16];
		b[15] = (uint8_t) ((s[17] & 1) | ((s[18] & 31) << 1));    // mode, coarse
		b[16] = s[19];
	}
	const uint8_t* g = v + 126;
	uint8_t* b = d + 102;
	std::memcpy(b, g, 9);                                         // pitch EG, algorithm
	b[9] = (uint8_t) ((g[9] & 7) | ((g[10] & 1) << 3));           // feedback, oscillator sync
	std::memcpy(b + 10, g + 11, 4);                               // LFO speed, delay, PMD, AMD
	b[14] = (uint8_t) ((g[15] & 1) | ((g[16] & 7) << 1) | ((g[17] & 7) << 4));  // sync, wave, PMS
	b[15] = g[18];
	std::memcpy(d + 118, v + 145, 10);
}

inline void unpackVoice(const uint8_t* d, uint8_t* v) {
	for (int i = 0; i < kOps; i++) {
		const uint8_t* b = d + 17 * i;
		uint8_t* s = v + 21 * i;
		std::memcpy(s, b, 11);
		s[11] = b[11] & 3;
		s[12] = (b[11] >> 2) & 3;
		s[13] = b[12] & 7;
		s[20] = (b[12] >> 3) & 15;
		s[14] = b[13] & 3;
		s[15] = (b[13] >> 2) & 7;
		s[16] = b[14];
		s[17] = b[15] & 1;
		s[18] = (b[15] >> 1) & 31;
		s[19] = b[16];
	}
	const uint8_t* b = d + 102;
	uint8_t* g = v + 126;
	std::memcpy(g, b, 9);
	g[9] = b[9] & 7;
	g[10] = (b[9] >> 3) & 1;
	std::memcpy(g + 11, b + 10, 4);
	g[15] = b[14] & 1;
	g[16] = (b[14] >> 1) & 7;
	g[17] = (b[14] >> 4) & 7;
	g[18] = b[15];
	std::memcpy(v + 145, d + 118, 10);
}

inline void toPacked(const Patch& p, uint8_t* d) {
	uint8_t v[kVoiceBytes];
	toVoiceBytes(p, v);
	packVoice(v, d);
}
inline void fromPacked(const uint8_t* d, Patch& p) {
	uint8_t v[kVoiceBytes];
	unpackVoice(d, v);
	fromVoiceBytes(v, p);
}

/** Checksum of a bulk message: the two's complement of the sum of the data
bytes, on seven bits [SysEx A]. */
inline uint8_t checksum(const uint8_t* d, int n) {
	int sum = 0;
	for (int i = 0; i < n; i++)
		sum += d[i];
	return (uint8_t) ((-sum) & 0x7F);
}

/** The 32 voices of the internal memory, in the packed format. */
struct Bank {
	uint8_t data[kBankBytes];

	Bank() {
		clear();
	}
	/** 32 times the INIT VOICE: the machine starts blank. */
	void clear() {
		Patch init;
		for (int i = 0; i < kBankVoices; i++)
			toPacked(init, data + i * kPackedBytes);
	}
	void get(int i, Patch& p) const {
		fromPacked(data + clampi(i, 0, kBankVoices - 1) * kPackedBytes, p);
	}
	void set(int i, const Patch& p) {
		toPacked(p, data + clampi(i, 0, kBankVoices - 1) * kPackedBytes);
	}
	void name(int i, char* out) const {
		std::memcpy(out, data + clampi(i, 0, kBankVoices - 1) * kPackedBytes + 118, 10);
		for (int k = 0; k < 10; k++) {
			out[k] &= 0x7F;
			if (out[k] < 32)
				out[k] = ' ';
		}
		out[10] = 0;
	}
};

/** Writes the bulk message for 32 voices (4104 bytes) or for one voice (163
bytes) [SysEx A, B]. Returns its length. */
inline int writeBankSysex(const Bank& bank, uint8_t* out) {
	const uint8_t head[6] = {0xF0, 0x43, 0x00, 0x09, 0x20, 0x00};
	std::memcpy(out, head, 6);
	std::memcpy(out + 6, bank.data, kBankBytes);
	out[6 + kBankBytes] = checksum(bank.data, kBankBytes);
	out[7 + kBankBytes] = 0xF7;
	return kBankBytes + 8;
}
inline int writeVoiceSysex(const Patch& p, uint8_t* out) {
	const uint8_t head[6] = {0xF0, 0x43, 0x00, 0x00, 0x01, 0x1B};
	std::memcpy(out, head, 6);
	toVoiceBytes(p, out + 6);
	out[6 + kVoiceBytes] = checksum(out + 6, kVoiceBytes);
	out[7 + kVoiceBytes] = 0xF7;
	return kVoiceBytes + 8;
}

enum SysexKind {
	SYSEX_NONE,
	SYSEX_BANK,   // 32 voices: the bank is replaced
	SYSEX_VOICE,  // one voice: `voice` is filled
};

/** Reads a file given by the user: a 32-voice bulk message, a single voice
message, or the bare 4096 or 155 data bytes without the message around them.
The checksum is not required to be right: many files in circulation have a
wrong one, and the machine itself only reports it. */
inline SysexKind readSysex(const uint8_t* d, size_t n, Bank& bank, Patch& voice) {
	// The message may be preceded by other messages: look for its header.
	for (size_t i = 0; i + 8 <= n; i++) {
		if (d[i] != 0xF0 || d[i + 1] != 0x43 || (d[i + 2] & 0x70) != 0)
			continue;
		if (d[i + 3] == 0x09 && i + 6 + kBankBytes <= n) {
			std::memcpy(bank.data, d + i + 6, kBankBytes);
			for (int k = 0; k < kBankBytes; k++)
				bank.data[k] &= 0x7F;
			return SYSEX_BANK;
		}
		if (d[i + 3] == 0x00 && i + 6 + kVoiceBytes <= n) {
			fromVoiceBytes(d + i + 6, voice);
			return SYSEX_VOICE;
		}
	}
	if (n == (size_t) kBankBytes) {
		for (int k = 0; k < kBankBytes; k++)
			bank.data[k] = d[k] & 0x7F;
		return SYSEX_BANK;
	}
	if (n == (size_t) kVoiceBytes) {
		fromVoiceBytes(d, voice);
		return SYSEX_VOICE;
	}
	return SYSEX_NONE;
}

}  // namespace fm7
