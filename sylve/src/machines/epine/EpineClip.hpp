#pragma once
// (corrjeu) The steps of EPINE's row of the pad chosen in and out of the plugin's clipboard
// (core/StepClip.hpp, Duplicate + Clip). A row is a RHYTHM: copied, each hit is a C4 whatever
// pad of the row plays, with its velocity, PROB, condition, MICRO and RATCH; pasted, each note
// is a hit of the pad chosen (pitch and length left out). The length of the sequence is the
// machine's, for its eight rows: a paste repeats in it, or is cut. The other rows stay. Pure C++17.
#include "PushEpine.hpp"
#include "../../core/StepClip.hpp"

namespace pushepine {

inline core::StepTarget clipTarget() {
	core::StepTarget t;
	t.lo = 0;
	t.hi = 127;
	t.maxSteps = kStepsMax;
	return t;
}
inline bool clipCopy(const Surface& s, core::StepClip& out, char* why, size_t whySize) {
	const int r = rowOf(s.sel), len = s.seq.steps();
	int hits = 0;
	std::snprintf(out.division, sizeof(out.division), "1/16");
	for (int i = 0; i < len; i++) {
		core::ClipStep& d = out.step[i];
		d = core::ClipStep();
		if (!s.seq.cell[r][i])
			continue;
		hits++;
		d.kind = core::ClipStep::NOTE;
		d.add(60);
		d.vel = static_cast<uint8_t>(clampi(s.seq.vel[r][i], 1, 127));
		d.prob = static_cast<uint8_t>(100 - clampi(s.seq.drop[r][i], 0, 100));
		d.cond = core::trigToClip(s.seq.cond[r][i]);
		d.micro = static_cast<int8_t>(s.seq.micro[r][i] / 10);
		d.ratch = static_cast<uint8_t>(clampi(s.seq.ratch[r][i] + 1, 1, 4));
	}
	out.length = hits ? len : 0;
	if (!hits && whySize)
		std::snprintf(why, whySize, "row %d has no step", r + 1);
	return hits > 0;
}
inline bool clipPaste(Surface& s, const core::StepClip& in) {
	if (in.empty())
		return false;
	const int r = rowOf(s.sel), len = s.seq.steps();
	s.keep("row %d steps pasted", r + 1);
	for (int i = 0; i < kStepsMax; i++)
		s.clearStep(r, i);
	for (int i = 0; i < len; i++) {
		const core::ClipStep& d = in.step[i % in.length];
		if (d.kind != core::ClipStep::NOTE)
			continue;
		s.seq.cell[r][i] = static_cast<int8_t>(colOf(s.sel) + 1);
		s.seq.vel[r][i] = static_cast<uint8_t>(clampi(d.vel, 1, 127));
		s.seq.drop[r][i] = static_cast<uint8_t>(100 - (d.prob > 100 ? 100 : d.prob));
		s.seq.cond[r][i] = static_cast<uint8_t>(core::clipToTrig(d.cond));
		s.seq.micro[r][i] = static_cast<int8_t>(clampi(d.micro * 10, -kMicroMax, kMicroMax));
		s.seq.ratch[r][i] = static_cast<uint8_t>(clampi(d.ratch, 1, 4) - 1);
	}
	s.dirty = true;
	return true;
}

}  // namespace pushepine
