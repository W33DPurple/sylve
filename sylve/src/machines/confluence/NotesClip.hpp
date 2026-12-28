#pragma once
// CONFLUENCE, the notes of a loop as the steps of a machine (core/StepClip.hpp). Pure C++17.
#include "Notes.hpp"
#include "../../core/StepClip.hpp"

namespace confluence {
namespace notes {

inline core::StepClip emptyClip(int steps) {
	core::StepClip c;
	c.length = std::max(0, std::min(steps, int(core::StepClip::kMaxSteps)));
	std::snprintf(c.source, sizeof(c.source), "CONFLUENCE"), std::snprintf(c.division, sizeof(c.division), "1/16");
	return c;
}
inline uint8_t forceOf(const Note& n) { return uint8_t(std::max(1L, std::min(127L, std::lround(n.force * 127.f)))); }

/// The notes from `from` on, sixteenth by sixteenth: those that start together are a chord, a long one is
/// tied to the steps it covers. `up`: semitones the deck plays higher. How many notes went in.
inline int clipOf(const std::vector<Note>& notes, double from, const Grid& g, int steps, int up, core::StepClip& out) {
	using S = core::ClipStep;
	out = emptyClip(steps);
	const double step = g.beat() / 4;
	int n = 0, last = -1;
	std::vector<double> until(size_t(out.length), 0.0);
	for (const Note& k : notes) {
		const int at = int(std::lround((k.at - from) / step));
		if (step <= 0.0 || at < 0 || at >= out.length) continue;
		S& s = out.step[at];
		if (s.kind != S::NOTE) s = S(), s.kind = S::NOTE, s.vel = 1;
		const int was = s.count;
		s.add(std::max(0, std::min(127, k.key + up)));
		n += s.count - was;
		s.vel = std::max(s.vel, forceOf(k)), until[size_t(at)] = std::max(until[size_t(at)], k.at + k.len);
	}
	for (int i = 0; i < out.length; i++) {
		S& s = out.step[i];
		if (s.kind == S::NOTE) {
			last = i;
			const double len = (until[size_t(i)] - from) / step - i;
			s.gate = len < 1.0 ? uint8_t(std::max(20.0, 100.0 * len)) : 0;
		}
		else if (last >= 0 && (until[size_t(last)] - from) / step > i + 0.4) s = S(), s.kind = S::TIE;
	}
	return n;
}
/// The rhythm: kick, snare, closed hat, open hat, a little early or late as they are in the piece.
inline int beatOf(const std::vector<Note>& notes, double from, const Grid& g, int steps, core::StepClip (&out)[4]) {
	static constexpr int key[4] = {36, 38, 42, 46};
	const double step = g.beat() / 4;
	int n = 0;
	for (int q = 0; q < 4; q++) {
		out[q] = emptyClip(steps);
		for (const Note& k : notes) {
			const int at = int(std::lround((k.at - from) / step));
			if (k.key != key[q] || step <= 0.0 || at < 0 || at >= out[q].length) continue;
			core::ClipStep& s = out[q].step[at];
			const bool twice = s.kind == core::ClipStep::NOTE;
			n += !twice;
			s.kind = core::ClipStep::NOTE, s.count = 0, s.add(60), s.vel = twice ? std::max(s.vel, forceOf(k)) : forceOf(k);
			const int off = int(std::lround(((k.at - from) / step - at) * 24.0));
			s.micro = int8_t(std::abs(off) >= 2 ? std::max(-11, std::min(11, off)) : 0);  // less than that: the measure itself
		}
	}
	return n;
}

}  // namespace notes
}  // namespace confluence
