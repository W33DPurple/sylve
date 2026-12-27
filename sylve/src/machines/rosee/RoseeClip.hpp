#pragma once
// ROSÉE's steps in and out of the plugin's clipboard (core/StepClip.hpp,
// 2026-11-04: Duplicate + Clip). The steps are the stages of the voice
// selected (its Steps brain). A stage is a degree of the mood that lasts
// `dur` units (a unit = a step of the voice's Grid): copied, a stage of dur 3 is
// a NOTE and two TIEs, an off stage that many RESTs, a tie stage TIEs, a stage
// that does not strike (SLIDE) a NOTE the step before slides into. Pasted, a
// NOTE and the TIEs after it are one stage that long (16 units at most), a
// run of rests one off stage: 32 stages at most, the rest is left out; the
// voice's Steps length (SLEN) becomes the number of stages. The pitch is the
// voice's (OCTAVE, TUNE, STRANS counted both ways), the nearest degree of the
// mood. A voice that plays another brain becomes Steps on a paste (as any
// edit of its stages); copying it says it has no stages. Timbre offsets and
// locks stay ROSÉE's. Pure C++17.
#include "PushRosee.hpp"
#include "../../core/StepClip.hpp"

namespace pushrosee {

/// C2..C6 (a chord gives its highest), 32 stages of up to 16 units: 128 steps
/// can come in, what does not fit in 32 stages is left out.
inline core::StepTarget clipTarget() {
	core::StepTarget t;
	t.lo = 48;
	t.hi = 84;
	t.voices = 1;
	t.maxSteps = core::StepClip::kMaxSteps;
	t.pickLow = false;
	return t;
}

/// What the voice adds to a degree (OCTAVE, TUNE, STRANS) as the steps play it.
inline void clipVoice(const Surface& s, int v, int& octave, int& degrees) {
	const float* k = s.vk(v);
	octave = clampi(static_cast<int>(std::lround(k[V_OCTAVE])), -4, 4);
	degrees = clampi(static_cast<int>(std::lround(k[V_TUNE])), -7, 7) + static_cast<int>(std::lround(k[V_STRANS]));
}

inline bool clipCopy(Surface& s, core::StepClip& out, char* why, size_t whySize) {
	int v = s.selected;
	if (!out.edit)
		s.recTaps.armed = 0;  // Duplicate let go is no TIE of step record
	if (s.brainOf(v) != B_STEPS) {
		if (whySize)
			std::snprintf(why, whySize, "voice %d plays %s", v + 1, kBrainNames[s.brainOf(v)]);
		return false;
	}
	const theory::Scale& sc = s.ctx.scale ? *s.ctx.scale : theory::mood(0);
	int octave = 0, add = 0;
	clipVoice(s, v, octave, add);
	const Sequence& q = s.seqSel();
	int stages = s.stepLen();
	int n = 0;
	std::snprintf(out.division, sizeof(out.division), "1/16");
	for (int i = 0; i < stages && n < core::StepClip::kMaxSteps; i++) {
		const Stage& x = q.st[i];
		int dur = clampi(x.dur, 1, 16);
		for (int u = 0; u < dur && n < core::StepClip::kMaxSteps; u++) {
			core::ClipStep& d = out.step[n];
			d = core::ClipStep();
			if (!x.on)
				d.kind = core::ClipStep::REST;
			else if (u > 0 || x.tie)
				d.kind = core::ClipStep::TIE;
			else {
				d.kind = core::ClipStep::NOTE;
				d.add(60 + theory::degreePitch(sc, s.ctx.root, x.degree + add, octave));
				d.vel = static_cast<uint8_t>(clampi(x.vel, 1, 127));
				d.prob = x.prob;
				d.ratch = static_cast<uint8_t>(clampi(x.ratchet, 1, 4));
				if (!x.strike && n > 0)
					out.step[n - 1].slide = 1;
			}
			n++;
		}
	}
	out.length = n;
	return n > 0;
}

inline bool clipPaste(Surface& s, const core::StepClip& in) {
	if (in.empty())
		return false;
	int v = s.selected;
	s.keepF(in.edit ? "notes" : "%d steps pasted", in.length);
	s.toSteps();
	const theory::Scale& sc = s.ctx.scale ? *s.ctx.scale : theory::mood(0);
	int octave = 0, add = 0;
	clipVoice(s, v, octave, add);
	Sequence& q = s.seqSel();
	// (souris) The grid of the application: the stage each unit belongs to, and the stages as they are.
	const Sequence was = q;
	int8_t stageOf[core::StepClip::kMaxSteps];
	bool first[core::StepClip::kMaxSteps];
	for (int n = 0; n < core::StepClip::kMaxSteps; n++)
		stageOf[n] = -1, first[n] = false;
	if (in.edit)
		for (int i = 0, n = 0, len = s.stepLen(); i < len; i++)
			for (int u = 0; u < clampi(was.st[i].dur, 1, 16) && n < core::StepClip::kMaxSteps; u++, n++)
				stageOf[n] = static_cast<int8_t>(i), first[n] = u == 0;
	// A unit that goes on in the same stage: in an edit, one that starts a stage of its own stays apart.
	auto goes = [&](int n, uint8_t kind) {
		const core::ClipStep& d = in.step[n];
		return d.kind == kind && !(in.edit && first[n] && !d.touch && d.from == n);
	};
	for (int i = 0; i < kStagesMax; i++)
		q.st[i] = Stage();
	int stages = 0;
	bool slideIn = false;
	for (int i = 0; i < in.length && stages < kStagesMax;) {
		const core::ClipStep& d = in.step[i];
		Stage x;
		int dur = 1;
		if (const int b = in.base(d, core::StepClip::kMaxSteps); b >= 0 && stageOf[b] >= 0)
			x = was.st[stageOf[b]], x.on = true, x.tie = false;  // its locks, its condition, its timbre
		if (d.kind == core::ClipStep::NOTE && d.count > 0) {
			while (i + dur < in.length && dur < 16 && goes(i + dur, core::ClipStep::TIE))
				dur++;
			if (in.sets(d, core::ClipStep::T_NOTE))
				x.degree = static_cast<int8_t>(clampi(theory::pitchToDegree(sc, s.ctx.root, d.highest() - 60 - 12 * octave) - add, -24, 36));
			if (in.sets(d, core::ClipStep::T_VEL))
				x.vel = static_cast<uint8_t>(clampi(d.vel, 1, 127));
			if (in.sets(d, core::ClipStep::T_PROB))
				x.prob = static_cast<uint8_t>(d.prob > 100 ? 100 : d.prob);
			if (in.sets(d, core::ClipStep::T_RATCH))
				x.ratchet = static_cast<uint8_t>(clampi(d.ratch, 1, 4));
			// An edit sends the whole grid back: a stage nobody touched keeps its SLIDE.
			const int b = in.base(d, core::StepClip::kMaxSteps);
			if (!(b == i && stageOf[b] >= 0 && (i == 0 || !(in.step[i - 1].touch & core::ClipStep::T_SLIDE))))
				x.strike = !slideIn;
			slideIn = in.step[i + dur - 1].slide != 0;
		}
		else if (d.kind == core::ClipStep::TIE) {
			// A tie with no note before it in the clip (it starts on one): a held stage.
			while (i + dur < in.length && dur < 16 && goes(i + dur, core::ClipStep::TIE))
				dur++;
			x.tie = true;
			slideIn = false;
		}
		else {
			while (i + dur < in.length && dur < 16 && goes(i + dur, core::ClipStep::REST))
				dur++;
			x.on = false;
			slideIn = false;
		}
		x.dur = static_cast<uint8_t>(dur);
		q.st[stages++] = x;
		i += dur;
	}
	s.set(vp(v, V_SLEN), static_cast<float>(stages < 1 ? 1 : stages));
	if (in.edit)
		return true;
	s.stepHeld = -1;
	s.cursor = 0;
	s.recTaps.armed = 0;
	return true;
}

}  // namespace pushrosee
