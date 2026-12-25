#pragma once
// (corrjeu, M10) A pattern of ATELIER / LISIERE (Seq.hpp) in and out of the plugin's
// clipboard of steps (core/StepClip.hpp, Duplicate + Clip). It was LISIERE's alone.
#include "Seq.hpp"
#include "../../core/StepClip.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace atelier {

/// The clipboard's conditions, by their names here.
inline int seqClipCond(int c) { return core::clipToTrig(c); }
inline core::StepTarget seqClipTarget() {
	core::StepTarget t;
	t.lo = 24;
	t.hi = 96;
	t.voices = kStepNotes;
	t.maxSteps = kSeqSteps;
	t.pickLow = false;
	return t;
}
inline void seqClipOut(const Pattern& p, int rate, core::StepClip& out) {
	out.length = p.len;
	std::snprintf(out.division, sizeof(out.division), "%s", kRateNames[rate < 0 || rate >= kRates ? 1 : rate]);
	for (int i = 0; i < out.length; i++) {
		const SeqStep& s = p.s[i];
		core::ClipStep& d = out.step[i];
		d = core::ClipStep();
		d.kind = s.tie ? core::ClipStep::TIE : s.on() ? core::ClipStep::NOTE : core::ClipStep::REST;
		for (int8_t n : s.note)
			if (s.on() && n >= 0)
				d.add(n);
		d.vel = s.vel;
		d.gate = static_cast<uint8_t>(std::min(100, 25 * s.gate));
		d.slide = s.slide;
		d.prob = s.prob;
		for (int c = 1; c < core::CC_COUNT; c++)
			if (seqClipCond(c) == s.cond)
				d.cond = static_cast<uint8_t>(c);
	}
}
inline void seqClipIn(const core::StepClip& in, Pattern& p) {
	p = Pattern();
	p.len = std::max(1, std::min(in.length, kSeqSteps));
	for (int i = 0; i < p.len; i++) {
		const core::ClipStep& d = in.step[i];
		SeqStep& s = p.s[i];
		s.tie = d.kind == core::ClipStep::TIE ? 1 : 0;
		for (int k = 0; d.kind == core::ClipStep::NOTE && k < d.count && k < kStepNotes; k++)
			s.note[k] = static_cast<int8_t>(d.note[k]);
		s.vel = static_cast<uint8_t>(std::max(1, std::min<int>(127, d.vel)));
		s.gate = static_cast<uint8_t>(d.gate == 0 ? 2 : std::max(1, std::min(4, (d.gate + 12) / 25)));
		s.slide = d.slide ? 1 : 0;
		s.prob = static_cast<uint8_t>(std::min<int>(100, d.prob));
		s.cond = static_cast<uint8_t>(seqClipCond(d.cond));
	}
}

}  // namespace atelier
