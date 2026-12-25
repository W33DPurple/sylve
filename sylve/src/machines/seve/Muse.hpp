#pragma once
// (lot 2512, circuits) The Muse of Triadex (Edward Fredkin, Marvin Minsky, 1971):
// a machine that composes by itself, a register of 31 bits fed by the exclusive nor
// of four taps, four more taps that make the note. For SEVE (a source) and LIANE (a
// mode). Pure C++17, nothing allocated.
//
// Documented (ref/moteurs/muse/SOURCES.md; patent US 3,610,801, the technical page of
// J. Donald Tillman), written again from the description:
//   the 40 places of a slider, from the top: OFF, ON, C1/2, C1 C2 C4 C8 (a counter by
//   two), C3 C6 (a counter that moves every third pulse), B1 .. B31 (the register);
//   INTERVAL A B C = 1, 2, 4: a note of the major scale, eight for seven, the octave
//   repeated; D = an octave up;
//   THEME W X Y Z: the bit that enters the register is 1 when an even number of them
//   are 1 (all OFF: it fills with ones); START puts everything to nought;
//   REST: the lowest note is a silence.
// C1/2 is the clock itself: high for the first half of a pulse (`half`). LIANE, that
// plays one note a pulse, has no use for it.
// (est.): the order of the bits at START, the pulse the counters are read on.
#include <cstdint>

namespace muse {

constexpr int kTaps = 40;
constexpr const char* kTapNames[kTaps] = {"OFF", "ON",  "C1/2", "C1",  "C2",  "C4",  "C8",  "C3",  "C6",  "B1",  "B2",  "B3",  "B4",  "B5",
                                          "B6",  "B7",  "B8",   "B9",  "B10", "B11", "B12", "B13", "B14", "B15", "B16", "B17", "B18", "B19",
                                          "B20", "B21", "B22",  "B23", "B24", "B25", "B26", "B27", "B28", "B29", "B30", "B31"};
enum Slider { A, B, C, D, W, X, Y, Z, kSliders };
constexpr int kMajor[8] = {0, 2, 4, 5, 7, 9, 11, 12};

struct Muse {
	uint32_t reg = 0;     // B1 = bit 0
	uint32_t pulse = 0;   // since START
	bool half = true;     // C1/2
	void start() { reg = pulse = 0; }
	bool tap(int i) const {
		if (i <= 1)
			return i == 1;
		if (i == 2)
			return half;
		if (i <= 6)
			return (pulse >> (i - 3)) & 1u;
		if (i <= 8)
			return ((pulse / 3u) >> (i - 7)) & 1u;
		return i < kTaps && ((reg >> (i - 9)) & 1u);
	}
	/// One pulse.
	void step(const uint8_t* s) {
		const int odd = tap(s[W]) ^ tap(s[X]) ^ tap(s[Y]) ^ tap(s[Z]);
		reg = (reg << 1 | (odd ? 0u : 1u)) & 0x7FFFFFFFu;
		pulse++;
	}
	/// 0..15: the two octaves of the scale.
	int note(const uint8_t* s) const { return (tap(s[A]) ? 1 : 0) + (tap(s[B]) ? 2 : 0) + (tap(s[C]) ? 4 : 0) + (tap(s[D]) ? 8 : 0); }
	static int semis(int note) { return kMajor[note & 7] + (note & 8 ? 12 : 0); }
	/// A degree of a scale of seven, for a scale that is not major.
	static int degree(int note) { return (note & 7) + (note & 8 ? 7 : 0); }
};

/// Settings that make a tune: the note taken from the head of the register and the
/// counters, the theme from two or three places of it. `u()` gives 0..1.
template <class U>
inline void draw(uint8_t* s, U&& u) {
	auto in = [&](int lo, int hi) { return static_cast<uint8_t>(lo + static_cast<int>(u() * static_cast<float>(hi - lo + 1) * 0.9999f)); };
	const int at = in(9, 14);
	for (int i = A; i <= C; i++)  // neighbours in the register: the tune walks
		s[i] = static_cast<uint8_t>(u() < 0.75f ? at + i * (u() < 0.5f ? 1 : 2) : in(3, 8));
	s[D] = u() < 0.5f ? in(4, 8) : (u() < 0.5f ? 0 : in(15, 30));
	s[W] = in(9, 24);
	s[X] = in(12, 39);
	s[Y] = u() < 0.5f ? in(3, 8) : 0;
	s[Z] = u() < 0.25f ? in(9, 39) : 0;
	if (s[W] == s[X])
		s[X] = static_cast<uint8_t>(s[X] > 9 ? s[X] - 1 : 10);
}

}  // namespace muse
