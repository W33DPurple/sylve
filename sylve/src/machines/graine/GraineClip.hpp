#pragma once
// (corrjeu) The steps of GRAINE's slot chosen in and out of the plugin's clipboard
// (core/StepClip.hpp, Duplicate + Clip). C4 = the file at its own pitch: a step's exact pitch
// (kLockSemi) is its note, LEN its ties. The cues, the sample locks and the other locks stay
// GRAINE's. Pasted, the slot's steps and LENGTH are replaced, its sound and MUTE stay. Pure C++17.
#include "PushGraine.hpp"
#include "../../core/StepClip.hpp"

namespace pushgraine {

inline core::StepTarget clipTarget() {
	core::StepTarget t;
	t.lo = 36;
	t.hi = 84;
	t.maxSteps = kStepsMax;
	t.pickLow = false;
	return t;
}
inline bool clipCopy(const Surface& s, core::StepClip& out, char* why, size_t whySize) {
	const Track& tr = s.seq.track[s.sel];
	const int len = clampi(tr.length, 1, kStepsMax);
	int hits = 0;
	std::snprintf(out.division, sizeof(out.division), "1/16");
	for (int i = 0; i < len; i++)
		out.step[i] = core::ClipStep();
	for (int i = 0; i < len; i++) {
		const Step& x = tr.step[i];
		if (!x.on())
			continue;
		hits++;
		core::ClipStep& d = out.step[i];
		d.kind = core::ClipStep::NOTE;
		int semi = 0;
		for (int k = 0; k < kStepLocks; k++)
			if (x.lockK[k] == kLockSemi)
				semi = static_cast<int>(std::lround(lockValue(kLockSemi, x.lockV[k])));
		d.add(clampi(60 + semi, 0, 127));
		d.vel = static_cast<uint8_t>(clampi(x.vel, 1, 127));
		d.prob = x.prob;
		d.cond = core::trigToClip(x.cond);
		d.micro = static_cast<int8_t>(x.micro / 10);
		d.ratch = static_cast<uint8_t>(clampi(x.retrig, 1, 4));
		for (int k = 1; k < x.len && i + k < len && !tr.step[i + k].on(); k++)
			out.step[i + k].kind = core::ClipStep::TIE;
		if (x.slide && i > 0)
			out.step[i - 1].slide = 1;
	}
	out.length = hits ? len : 0;
	if (!hits && whySize)
		std::snprintf(why, whySize, "slot %d has no step", s.sel + 1);
	return hits > 0;
}
inline bool clipPaste(Surface& s, const core::StepClip& in) {
	if (in.empty())
		return false;
	s.keep("T%d steps pasted", s.sel + 1);
	Track& tr = s.seq.track[s.sel];
	for (Step& x : tr.step)
		x = Step();
	tr.length = static_cast<uint8_t>(clampi(in.length, 1, kStepsMax));
	for (int i = 0; i < tr.length; i++) {
		const core::ClipStep& d = in.step[i];
		if (d.kind != core::ClipStep::NOTE || !d.count)
			continue;
		Step& x = tr.step[i];
		x.vel = static_cast<uint8_t>(clampi(d.vel, 1, 127));
		x.prob = static_cast<uint8_t>(d.prob > 100 ? 100 : d.prob);
		x.cond = static_cast<uint8_t>(core::clipToTrig(d.cond));
		x.micro = static_cast<int8_t>(clampi(d.micro * 10, -kMicroMax, kMicroMax));
		x.retrig = static_cast<uint8_t>(clampi(d.ratch, 1, 4));
		x.slide = i > 0 && in.step[i - 1].slide ? 1 : 0;
		int n = 1;
		while (i + n < tr.length && in.step[i + n].kind == core::ClipStep::TIE)
			n++;
		if (n > 1)
			x.len = static_cast<uint8_t>(n);
		const int semi = d.highest() - 60;
		if (semi)
			x.lockSlot(kLockSemi, lockQuant(kLockSemi, static_cast<float>(semi)));
	}
	s.dirty = true;
	return true;
}

}  // namespace pushgraine
