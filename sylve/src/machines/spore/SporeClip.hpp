#pragma once
// SPORE's steps in and out of the plugin's clipboard (core/StepClip.hpp,
// 2026-11-04: Duplicate + Clip). The steps are those STEP edits (the pattern
// edited; DUO with Out edited: B's own line). A step is a degree of Core's
// mood: copied, it becomes the pitch it plays now (the root in octave 1:
// degree 0 = MIDI 24 + root); pasted, a pitch becomes the nearest degree of
// the mood (a note outside it: the nearest one of it). The locks and the ENV
// of a step stay SPORE's: a pasted step has none. Pure C++17.
#include "PushSpore.hpp"
#include "../../core/StepClip.hpp"

namespace pushspore {

/// The bass: from C1 to G3, one note (a chord gives its lowest), 64 steps.
inline core::StepTarget clipTarget() {
	core::StepTarget t;
	t.lo = 24;
	t.hi = 55;
	t.voices = 1;
	t.maxSteps = spore::kSteps;
	t.pickLow = true;
	return t;
}

inline bool clipCopy(Surface& s, const machine::Context& c, core::StepClip& out) {
	const spore::Pattern& p = s.editing();
	int len = spore::clampi(p.length, 1, spore::kSteps);
	int root = theory::floorMod(c.root, 12);
	out.length = len;
	std::snprintf(out.division, sizeof(out.division), "1/16");
	s.recTaps.armed = 0;  // Duplicate let go is no TIE of step record
	for (int i = 0; i < len; i++) {
		const spore::Step& st = p.step[i];
		core::ClipStep& d = out.step[i];
		d = core::ClipStep();
		d.kind = st.kind == spore::ST_NOTE ? core::ClipStep::NOTE : st.kind == spore::ST_TIE ? core::ClipStep::TIE : core::ClipStep::REST;
		if (d.kind == core::ClipStep::NOTE)
			d.add(24 + root + theory::degreeToSemitone(*c.scale, st.degree) + 12 * st.octave);
		d.vel = st.vel;
		d.gate = st.gate;
		d.accent = st.accent;
		d.slide = st.slide;
		d.prob = st.prob;
		d.cond = st.cond == spore::C_LAST ? static_cast<uint8_t>(core::CC_LAST) : st.cond < core::CC_LAST ? st.cond : static_cast<uint8_t>(core::CC_ALWAYS);
		d.micro = st.micro;
		d.ratch = st.ratchet;
	}
	return true;
}

/// Into the pattern edited (a line launched from PATTERNS: into the pattern it
/// came from, as a patch's line goes), one entry of the Undo. DUO and the
/// chain stay the pattern's.
inline bool clipPaste(Surface& s, const machine::Context& c, const core::StepClip& in) {
	if (in.empty())
		return false;
	int len = spore::clampi(in.length, 1, spore::kSteps);
	s.keep("%d steps pasted", len);
	if (s.selected == spore::kLineSlot)
		s.selected = s.lastUser;
	spore::Pattern& p = s.editing();
	int root = theory::floorMod(c.root, 12);
	const theory::Scale& sc = *c.scale;
	for (int i = 0; i < spore::kSteps; i++)
		p.step[i] = spore::Step();
	for (int i = 0; i < len; i++) {
		const core::ClipStep& d = in.step[i];
		spore::Step& st = p.step[i];
		if (d.kind == core::ClipStep::NOTE && d.count > 0) {
			st.kind = spore::ST_NOTE;
			int deg = theory::pitchToDegree(sc, root, d.lowest() - 24);
			int n = sc.size > 0 ? sc.size : 7;
			int oct = theory::floorDiv(deg, n);
			oct = spore::clampi(oct, -2, 2);
			st.degree = static_cast<int8_t>(deg - oct * n);
			st.octave = static_cast<int8_t>(oct);
		}
		else
			st.kind = d.kind == core::ClipStep::TIE ? spore::ST_TIE : spore::ST_REST;
		st.vel = static_cast<uint8_t>(spore::clampi(d.vel, 1, 127));
		st.gate = static_cast<uint8_t>(d.gate == 0 ? 0 : spore::clampi(d.gate, 5, 100));
		st.accent = d.accent ? 1 : 0;
		st.slide = d.slide ? 1 : 0;
		st.prob = static_cast<uint8_t>(spore::clampi(d.prob, 0, 100));
		st.cond = d.cond == core::CC_LAST ? static_cast<uint8_t>(spore::C_LAST) : d.cond < core::CC_LAST ? d.cond : static_cast<uint8_t>(spore::C_ALWAYS);
		st.micro = static_cast<int8_t>(spore::clampi(d.micro, -12, 12));
		st.ratchet = static_cast<uint8_t>(spore::clampi(d.ratch, 1, 4));
	}
	p.length = static_cast<uint8_t>(len);
	if (s.genTarget == s.editKey())
		s.genTarget = -1;  // the line pasted: a GEN setting turned no longer re-shapes it
	s.heldStep = -1;
	s.dupSource = -1;
	s.recTaps.armed = 0;  // Duplicate let go is no TIE of step record
	s.cursor = 0;
	s.page = 0;
	return true;
}

}  // namespace pushspore
