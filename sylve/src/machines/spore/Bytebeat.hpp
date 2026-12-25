#pragma once
// SPORE (lot 0312, petits): BYTEBEAT, a source of one-line formulas. Pure
// C++17, nothing allocated, nothing locked.
//
// Bytebeat (viznut, "Algorithmic symphonies from one line of code -- how and
// why?", countercomplex.blogspot.com, 2011-10; the pouet.net thread of
// 2011-09): a counter t, eight bits of an integer expression of t written to
// an 8-bit DAC at 8 kHz. In the formulas the products of t ("t*5") are the
// pitches, the shifts of t ("t>>10") the rhythm: at 8 kHz t>>13 turns about
// once a beat at 117 bpm.
//
// Here the two jobs of t are given two counters:
//   p  the note: 256 counts a period of the note divided by the formula's
//      divisor D (a power of two), so that every product "p*k" is a harmonic
//      of a sub-octave of the note: in tune whatever the formula plays;
//   r  the rhythm: 4096 counts a beat of Core's clock (times RATE), read from
//      the clock while it runs, so that the shifts of r fall on the beat
//      (r>>10 a sixteenth, r>>12 a beat, r>>14 a bar); stopped, it runs on at
//      the last tempo.
// The byte goes to the body's filter as -1..1 (4 V of peak, as SAW), through
// the BITS (the DAC's depth), SMOOTH (a one-pole, the 8 kHz DAC's softness;
// 0 = the steps as they are) and a 10 Hz high-pass (the formulas hold DC).
//
// TONE 1 FORMULA: one of the sixteen of kFormulas (viznut's and the thread's,
// their t split into p and r; est. for the divisors). TONE 2 SHIFT: 0..7 taken
// off the shifts the formula marks (sh(): that part of the rhythm 2 to 128
// times quicker, down to a 64th of a beat: another pattern, then a grain).
// NATIVE: OP the operator that joins the two halves of the formula (OWN its
// own, AND, OR, XOR, ADD), FLIP the byte turned upside down (255 - b), RATE the
// rhythm clock against the beat (1/4 .. 4), BITS 1..8, SMOOTH.
// MUTATE (Natives.hpp natMutated): OP and FLIP move a step, as a switch is
// thrown, where the plain switches of the other families stay.
#include <cmath>
#include <cstdint>

namespace spore {
namespace bytebeat {

constexpr int kFormulas = 16;
constexpr int kOps = 5;  // OWN AND OR XOR ADD
enum Op { OP_OWN, OP_AND, OP_OR, OP_XOR, OP_ADD };
constexpr const char* kOpSteps = "OWN|AND|OR|XOR|ADD";
constexpr const char* kFlipSteps = "OFF|ON";
constexpr const char* kRateSteps = "1/4|1/2|1|2|4";
/// Their names, eight characters (the display of TONE 1).
constexpr const char* kFormulaNames[kFormulas] = {"FIRST", "42 MELO", "STEPS", "CRYSTAL", "SHIFTY", "SIERPIN", "ARPEGE", "CHIRP",
                                                  "BASSLINE", "TRIBAL", "XOR RAIN", "ROBOT", "OCTAVES", "GLITCH", "DRONE", "ACID"};
/// The divisor D of each (est.: the multipliers its products reach, brought
/// near the note): a power of two, so the note stays the root.
constexpr int kDivShift[kFormulas] = {4, 4, 2, 3, 3, 0, 2, 3, 2, 3, 0, 3, 1, 3, 1, 2};
/// The operator each joins its halves with (OP = OWN).
constexpr int kOwnOp[kFormulas] = {OP_AND, OP_AND, OP_OR, OP_AND, OP_OR, OP_AND, OP_OR, OP_XOR,
                                   OP_OR, OP_AND, OP_XOR, OP_OR, OP_ADD, OP_XOR, OP_ADD, OP_OR};

inline uint32_t join(int op, uint32_t a, uint32_t b) {
	switch (op) {
		case OP_AND: return a & b;
		case OP_OR: return a | b;
		case OP_XOR: return a ^ b;
		default: return a + b;
	}
}

/// A shift the formula marks with SHIFT: `k` less `s`, down to 4 (a 64th of a
/// beat): SHIFT quickens the rhythm of that part, 0 = the formula as written.
inline uint32_t sh(uint32_t k, uint32_t s) { return k > s + 4u ? k - s : 4u; }
/// The two halves of formula `f` at note counter `p`, rhythm counter `r`,
/// SHIFT `s` (0..7); joined by `op`.
inline uint32_t formula(int f, uint32_t p, uint32_t r, uint32_t s, int op) {
	uint32_t a = 0, b = 0;
	switch (f) {
		case 0:  // viznut's first: t*(((t>>12)|(t>>8))&(63&(t>>4)))
			a = p * ((r >> sh(12, s)) | (r >> 8));
			b = p * (63u & (r >> 4));
			break;
		case 1:  // the "42 melody": t*(42&t>>10)
			a = p * (42u & (r >> sh(10, s)));
			b = p * 3u;  // (est.) a second product under it: OWN AND, the melody's grain
			break;
		case 2:  // (t*5&t>>7)|(t*3&t>>10)
			a = (p * 5u) & (r >> sh(7, s));
			b = (p * 3u) & (r >> 10);
			break;
		case 3:  // t*((t>>9|t>>13)&25&t>>6)
			a = p * ((r >> 9) | (r >> sh(13, s)));
			b = p * (25u & (r >> 6));
			break;
		case 4:  // (t*(t>>5|t>>8))>>(t>>16): the product, its shift on the bars
			a = (p * (((r >> 9) & 7u) + 1u)) >> ((r >> sh(14, s)) & 3u);
			b = p * 2u;
			break;
		case 5:  // the Sierpinski harmony: t&t>>8
			a = p;
			b = (p >> 1) | (r >> sh(8, s));
			break;
		case 6:  // an arpeggio: t*(0xCA98>>(t>>9&14)&15)
			a = p * ((0xCA98u >> ((r >> sh(9, s)) & 14u)) & 15u);
			b = r >> 8;
			break;
		case 7:  // a chirp of products: t*(t>>11&t>>8&123&t>>3) (the thread)
			a = p * ((r >> sh(11, s)) & (r >> 8) & 123u & (r >> 3));
			b = p * 3u;
			break;
		case 8:  // a bass line: t*((t>>12|t>>9)&7) (the bass of the thread, octaves)
			a = p * (((r >> sh(12, s)) | (r >> 9)) & 7u);
			b = p >> 1;
			break;
		case 9:  // tribal: (t*(t>>10&5))&(t>>4) with the hits of the sixteenths
			a = p * ((r >> sh(10, s)) & 5u);
			b = 0xFFu ^ ((r >> 4) & 0xF0u);
			break;
		case 10:  // xor rain: (t^t>>8)*(t>>12&3)
			a = p * (((r >> sh(12, s)) & 3u) + 1u);
			b = r >> 6;
			break;
		case 11:  // robot: t*(t>>8*(t>>15|t>>8)&(20|(t>>19)*5>>t|t>>3))
			a = p * (((r >> sh(11, s)) & 3u) * 3u + 2u);
			b = (p * 2u) & (r >> 3);
			break;
		case 12:  // octaves: t*2+t*(t>>13&1)
			a = p * 2u;
			b = p * ((r >> sh(12, s)) & 1u) * 4u;
			break;
		case 13:  // glitch: (t>>7|t|t>>6)*10+4*(t&t>>13|t>>6)
			a = p * 10u;
			b = 4u * ((p & (r >> sh(13, s))) | (r >> 6));
			break;
		case 14:  // a drone: t+(t>>8)*(t>>16)... held on the note, its fifth crossing
			a = p * 2u;
			b = p * 3u * (((r >> sh(13, s)) & 1u) + 1u);
			break;
		default:  // acid: t*(t>>9&t>>12&7)|t*2 (a riff of products, the 303's leaps)
			a = p * (((r >> 9) & (r >> sh(12, s)) & 7u) + 1u);
			b = p * 2u;
			break;
	}
	return join(op == OP_OWN ? kOwnOp[f & (kFormulas - 1)] : op, a, b);
}

/// TONE 1 (0..1) as a formula.
inline int formulaOf(float tone1) {
	int f = static_cast<int>(tone1 * kFormulas);
	return f < 0 ? 0 : (f >= kFormulas ? kFormulas - 1 : f);
}
/// TONE 2 (0..1) as SHIFT 0..7.
inline uint32_t shiftOf(float tone2) {
	int s = static_cast<int>(tone2 * 7.f + 0.5f);
	return static_cast<uint32_t>(s < 0 ? 0 : (s > 7 ? 7 : s));
}

struct Source {
	float sr = 48000.f, dt = 1.f / 48000.f;
	double ph = 0.0;       // the note's counter, in counts of p (256 a period of note / D)
	double rr = 0.0;       // the rhythm's counter when the clock is stopped
	float lp = 0.f, hpX = 0.f, hpY = 0.f, hpK = 0.9987f;
	float smoothAt = -1.f, lpA = 1.f;  // SMOOTH as last computed, its coefficient
	Source() { setSampleRate(48000.f); }
	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
		hpK = 1.f - 2.f * 3.14159265f * 10.f / rate;
		smoothAt = -1.f;
	}
	void reset() {
		ph = 0.0;
		rr = 0.0;
		lp = hpX = hpY = 0.f;
	}
	/// A new note: the note's counter from 0 (PHASE RESET), the rhythm stays on the clock.
	void start(bool fixed) {
		if (fixed)
			ph = 0.0;
	}
	/// `hz` the note, `tone1` FORMULA, `tone2` SHIFT; natives `op` 0..4, `flip`,
	/// `rateStep` 0..4 (1/4 .. 4), `bits` 1..8, `smooth` 0..1; `bpm`, `beat` Core's clock (beat < 0: stopped).
	float process(float hz, float tone1, float tone2, int op, int flip, int rateStep, int bits, float smooth, float bpm, double beat) {
		const int f = formulaOf(tone1);
		const uint32_t s = shiftOf(tone2);
		// The note's counter: 256 a period of note / D.
		const double inc = 256.0 * static_cast<double>(hz) * dt / static_cast<double>(1 << kDivShift[f]);
		ph += inc > 128.0 ? 128.0 : inc;
		if (ph >= 16777216.0)
			ph -= 16777216.0;
		// The rhythm: 4096 a beat, on Core's clock while it runs.
		static const double kRate[5] = {0.25, 0.5, 1.0, 2.0, 4.0};
		const double rate = kRate[rateStep < 0 ? 0 : (rateStep > 4 ? 4 : rateStep)];
		double rc;
		if (beat >= 0.0) {
			rc = beat * 4096.0 * rate;
			rr = rc;
		} else {
			rc = rr;
			rr += 4096.0 * rate * static_cast<double>(bpm > 20.f ? bpm : 120.f) / 60.0 * static_cast<double>(dt);
		}
		rc = std::fmod(rc, 4294967296.0);
		if (rc < 0.0)
			rc += 4294967296.0;
		uint32_t v = formula(f, static_cast<uint32_t>(ph), static_cast<uint32_t>(rc), s, op) & 0xFFu;
		if (flip)
			v = 0xFFu - v;
		int b = bits < 1 ? 1 : (bits > 8 ? 8 : bits);
		v &= (0xFFu << (8 - b)) & 0xFFu;
		float y = (static_cast<float>(v) - 127.5f) * (1.f / 127.5f);
		// SMOOTH: a one-pole from 20 kHz (0) down to 1.2 kHz (1).
		if (smooth != smoothAt) {
			smoothAt = smooth;
			float fc = 20000.f * std::exp2(-4.06f * (smooth < 0.f ? 0.f : (smooth > 1.f ? 1.f : smooth)));
			lpA = 1.f - std::exp(-2.f * 3.14159265f * std::fmin(fc, 0.45f * sr) * dt);
		}
		lp += lpA * (y - lp);
		// The formulas hold DC (a product at 0 is a constant byte): a 10 Hz high-pass.
		float o = lp - hpX + hpK * hpY;
		hpX = lp;
		hpY = o;
		return 4.f * o;
	}
};

}  // namespace bytebeat
}  // namespace spore
