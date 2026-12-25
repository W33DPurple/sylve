#pragma once
// (corrjeu) The steps of the liane chosen in and out of the plugin's clipboard
// (core/StepClip.hpp, Duplicate + Clip): its LEN steps (8 at most) and their notes, in the
// scale of the rack, OCT and TRANSPOSE counted. DIV, SHIFT, GATE and VEL stay the liane's;
// a paste puts it in MODE SCALE and empties the locks of its steps. Pure C++17.
#include "PushLiane.hpp"
#include "../../core/StepClip.hpp"

namespace pushliane {

/// What the liane adds to a degree's semitones, from C4.
inline int clipBase(const Surface& s) { return 60 + s.root + 12 * s.set.lane(s.sel, LP_OCT) + s.set.step(P_TRANSPOSE); }

inline core::StepTarget clipTarget(const Surface& s) {
	core::StepTarget t;
	t.lo = std::max(0, clipBase(s) - 12);
	t.hi = std::min(127, clipBase(s) + 24);
	t.maxSteps = kSteps;
	t.pickLow = false;
	return t;
}
inline bool clipCopy(const Surface& s, core::StepClip& out, char* why, size_t whySize) {
	const int l = s.sel, len = clampi(s.set.lane(l, LP_LEN), 1, kSteps), bits = s.set.lane(l, LP_BITS);
	if (s.set.lane(l, LP_MODE) != MD_SCALE || !(bits & ((1 << len) - 1))) {
		if (whySize)
			std::snprintf(why, whySize, s.set.lane(l, LP_MODE) != MD_SCALE ? "liane %d is not in SCALE" : "liane %d has no step", l + 1);
		return false;
	}
	out.length = len;
	std::snprintf(out.division, sizeof(out.division), "/%d", s.set.lane(l, LP_DIV));
	for (int i = 0; i < len; i++) {
		core::ClipStep& d = out.step[i];
		d = core::ClipStep();
		if (!((bits >> i) & 1))
			continue;
		d.kind = core::ClipStep::NOTE;
		d.add(clampi(clipBase(s) + degreeSemis(s.scale->semis, s.scale->size, s.set.step(stepParam(l, i))), 0, 127));
		d.vel = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(127.f * s.locks.get(l, i, LK_VEL, s.set.v[laneParam(l, LP_VEL)]))), 1, 127));
	}
	return true;
}
inline bool clipPaste(Surface& s, const core::StepClip& in) {
	if (in.empty())
		return false;
	const int l = s.sel;
	s.keep("liane %d steps pasted", l + 1);
	const int len = clampi(in.length, 1, kSteps);
	int bits = 0;
	for (int i = 0; i < kSteps; i++) {
		for (int k = 0; k < LK_COUNT; k++)
			s.locks.clear(l, i, k);
		s.locks.setGlide(l, i, false);
		if (i >= len || in.step[i].kind != core::ClipStep::NOTE || !in.step[i].count)
			continue;
		bits |= 1 << i;
		const int n = theory::pitchToDegree(*s.scale, 0, in.step[i].highest() - clipBase(s));
		s.setValue(stepParam(l, i), static_cast<float>(clampi(n, kStepMin, kStepMax)));
	}
	s.setValue(laneParam(l, LP_MODE), static_cast<float>(MD_SCALE));
	s.setValue(laneParam(l, LP_LEN), static_cast<float>(len));
	s.setValue(laneParam(l, LP_BITS), static_cast<float>(bits));
	return true;
}

}  // namespace pushliane
