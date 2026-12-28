#pragma once
// CANOPÉE's steps in and out of the plugin's clipboard (core/StepClip.hpp,
// 2026-11-04: Duplicate + Clip). The steps are the line Clip edits: the
// sequence (S1), or, Lines on and S2 edited (Right in Clip), S2's own line;
// so the line of a bass machine goes where the player is. Notes are MIDI
// already; a step keeps up to six (a chord stays a chord). A tie with notes
// of its own (a chord over a long note) is copied as those notes. The locks
// stay CANOPÉE's: a pasted step has none; the step division (Rate) is the
// sequence's and stays. Pure C++17.
#include "PushCanopee.hpp"
#include "../../core/StepClip.hpp"

namespace pushcanopee {

/// From C2 to C6, six notes a step, 32 steps.
inline core::StepTarget clipTarget() {
	core::StepTarget t;
	t.lo = 36;
	t.hi = 84;
	t.voices = canopee::Seq::kNotes;
	t.maxSteps = canopee::Seq::kSteps;
	t.pickLow = false;
	return t;
}

/// CANOPÉE's conditions (Arp.hpp kCondNames) and the clipboard's.
/// (lot 0812I session2) FILL, !FILL, PRE, !PRE too (as ChantClip.hpp): a fill copied stays a fill.
inline int clipCondOut(int cond) {
	switch (cond) {
		case 10: return core::CC_FIRST;
		case 11: return core::CC_NOTFIRST;
		case canopee::kCondFill: return core::CC_FILL;
		case canopee::kCondNotFill: return core::CC_NOTFILL;
		case canopee::kCondPre: return core::CC_PRE;
		case canopee::kCondNotPre: return core::CC_NOTPRE;
		case canopee::kCondLast: return core::CC_LAST;
		default: return cond >= 0 && cond < 10 ? cond : core::CC_ALWAYS;
	}
}
inline int clipCondIn(int cond) {
	switch (cond) {
		case core::CC_FIRST: return 10;
		case core::CC_NOTFIRST: return 11;
		case core::CC_FILL: return canopee::kCondFill;
		case core::CC_NOTFILL: return canopee::kCondNotFill;
		case core::CC_PRE: return canopee::kCondPre;
		case core::CC_NOTPRE: return canopee::kCondNotPre;
		case core::CC_LAST: return canopee::kCondLast;
		default: return cond >= 0 && cond < 10 ? cond : 0;
	}
}

inline bool clipCopy(Surface& s, core::StepClip& out) {
	const canopee::Seq& q = s.line();
	int len = q.length < 1 ? 1 : (q.length > canopee::Seq::kSteps ? canopee::Seq::kSteps : q.length);
	out.length = len;
	int r = s.c.seq.rate;
	std::snprintf(out.division, sizeof(out.division), "%s", canopee::kRateNames[r < 0 ? 0 : (r >= canopee::kRates ? canopee::kRates - 1 : r)]);
	if (!out.edit)
		s.recTaps.armed = 0;  // Duplicate let go is no TIE of step record
	for (int i = 0; i < len; i++) {
		const canopee::Seq::Step& st = q.step[i];
		core::ClipStep& d = out.step[i];
		d = core::ClipStep();
		if (st.count > 0) {
			d.kind = core::ClipStep::NOTE;
			for (int k = 0; k < st.count && k < canopee::Seq::kNotes; k++)
				d.add(st.note[k]);
		}
		else
			d.kind = st.tie ? core::ClipStep::TIE : core::ClipStep::REST;
		d.vel = st.vel;
		d.gate = st.gate;
		d.accent = st.accent;
		d.slide = st.slide;
		d.prob = st.prob;
		d.cond = static_cast<uint8_t>(clipCondOut(st.cond));
		d.micro = st.micro;
		d.ratch = st.ratch;
	}
	return true;
}

/// Into the line edited, one entry of the Undo.
inline bool clipPaste(Surface& s, const core::StepClip& in) {
	if (in.empty())
		return false;
	int len = in.length < 1 ? 1 : (in.length > canopee::Seq::kSteps ? canopee::Seq::kSteps : in.length);
	s.c.keep(in.edit ? "notes" : "steps pasted");
	canopee::Seq& q = s.line();
	bool wrote = false;  // a note where there was none
	if (in.edit) {  // (souris) the grid of the application: what was not touched stays as it is
		const canopee::Seq was = q;
		for (int i = 0; i < len; i++) {
			const core::ClipStep& d = in.step[i];
			const int b = in.base(d, canopee::Seq::kSteps);
			q.step[i] = b >= 0 ? was.step[b] : canopee::Seq::Step();
		}
	}
	else
		for (int i = 0; i < canopee::Seq::kSteps; i++)
			q.step[i] = canopee::Seq::Step();
	for (int i = 0; i < len; i++) {
		const core::ClipStep& d = in.step[i];
		canopee::Seq::Step& st = q.step[i];
		if (in.sets(d, core::ClipStep::T_NOTE)) {
			wrote |= d.kind == core::ClipStep::NOTE && d.count > 0 && st.count == 0;
			for (int8_t& n : st.note)
				n = -1;
			st.count = 0;
			if (d.kind == core::ClipStep::NOTE)
				for (int k = 0; k < d.count; k++)
					st.note[st.count++] = static_cast<int8_t>(d.note[k]);
			st.tie = d.kind == core::ClipStep::TIE ? 1 : 0;
		}
		if (in.sets(d, core::ClipStep::T_VEL))
			st.vel = static_cast<uint8_t>(d.vel < 1 ? 1 : (d.vel > 127 ? 127 : d.vel));
		if (in.sets(d, core::ClipStep::T_GATE))
			st.gate = static_cast<uint8_t>(d.gate == 0 ? 0 : (d.gate < 5 ? 5 : (d.gate > 100 ? 100 : d.gate)));
		if (in.sets(d, core::ClipStep::T_ACCENT))
			st.accent = d.accent ? 1 : 0;
		if (in.sets(d, core::ClipStep::T_SLIDE))
			st.slide = d.slide ? 1 : 0;
		if (in.sets(d, core::ClipStep::T_PROB))
			st.prob = static_cast<uint8_t>(d.prob > 100 ? 100 : d.prob);
		if (in.sets(d, core::ClipStep::T_COND))
			st.cond = static_cast<uint8_t>(clipCondIn(d.cond));
		int m = d.micro;
		if (in.sets(d, core::ClipStep::T_MICRO))
			st.micro = static_cast<int8_t>(m < -canopee::Seq::kMicroMax ? -canopee::Seq::kMicroMax : (m > canopee::Seq::kMicroMax ? canopee::Seq::kMicroMax : m));
		if (in.sets(d, core::ClipStep::T_RATCH))
			st.ratch = static_cast<uint8_t>(d.ratch < 1 ? 1 : (d.ratch > canopee::Seq::kRatchMax ? canopee::Seq::kRatchMax : d.ratch));
	}
	q.length = len;
	if (q.cursor >= len)
		q.cursor = 0;
	if (wrote)
		s.seqOnByHand();  // as a step written with the Push: it is heard with Play
	if (in.edit)
		return true;
	s.heldStep = -1;
	s.dupSource = -1;
	s.recTaps.armed = 0;
	return true;
}

}  // namespace pushcanopee
