#pragma once
// RACINE's steps in and out of the plugin's clipboard (core/StepClip.hpp,
// 2026-11-04: Duplicate + Clip). The steps are those STEP edits (the pattern
// edited; DUO with Out edited: B's own line). A step is a degree of Core's
// mood: copied, it becomes the pitch it plays now (the root in octave 1:
// degree 0 = MIDI 24 + root); pasted, a pitch becomes the nearest degree of
// the mood (a note outside it: the nearest one of it). The locks and the ENV
// of a step stay RACINE's: a pasted step has none. Pure C++17.
#include "PushRacine.hpp"
#include "../../core/StepClip.hpp"

namespace pushracine {

/// The bass: from C1 to G3, one note (a chord gives its lowest), 64 steps.
inline core::StepTarget clipTarget() {
	core::StepTarget t;
	t.lo = 24;
	t.hi = 55;
	t.voices = 1;
	t.maxSteps = racine::kSteps;
	t.pickLow = true;
	return t;
}

inline bool clipCopy(Surface& s, const machine::Context& c, core::StepClip& out) {
	const racine::Pattern& p = s.editing();
	int len = racine::clampi(p.length, 1, racine::kSteps);
	int root = theory::floorMod(c.root, 12);
	out.length = len;
	std::snprintf(out.division, sizeof(out.division), "1/16");
	out.scale = c.scale;
	out.root = root;
	if (!out.edit)
		s.recTaps.armed = 0;  // Duplicate let go is no TIE of step record
	for (int i = 0; i < len; i++) {
		const racine::Step& st = p.step[i];
		core::ClipStep& d = out.step[i];
		d = core::ClipStep();
		d.kind = st.kind == racine::ST_NOTE ? core::ClipStep::NOTE : st.kind == racine::ST_TIE ? core::ClipStep::TIE : core::ClipStep::REST;
		if (d.kind == core::ClipStep::NOTE)
			d.add(24 + root + theory::degreeToSemitone(*c.scale, st.degree) + 12 * st.octave + st.semi);  // the note itself, the half tone GEN or a keyboard put too
		d.vel = st.vel;
		d.gate = st.gate;
		d.accent = st.accent;
		d.slide = st.slide;
		d.prob = st.prob;
		d.cond = st.cond == racine::C_LAST ? static_cast<uint8_t>(core::CC_LAST) : st.cond < core::CC_LAST ? st.cond : static_cast<uint8_t>(core::CC_ALWAYS);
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
	int len = racine::clampi(in.length, 1, racine::kSteps);
	s.keep(in.edit ? "notes" : "%d steps pasted", len);
	if (s.selected == racine::kLineSlot)
		s.selected = s.lastUser;
	racine::Pattern& p = s.editing();
	int root = theory::floorMod(c.root, 12);
	const theory::Scale& sc = *c.scale;
	const racine::Pattern was = p;
	const bool sameKey = in.scale == c.scale && in.root == root;  // (relecture) copied from a RACINE or a SPORE in this key
	for (int i = 0; i < (in.edit ? len : racine::kSteps); i++)
		p.step[i] = racine::Step();
	for (int i = 0; i < len; i++) {
		const core::ClipStep& d = in.step[i];
		racine::Step& st = p.step[i];
		if (const int b = in.base(d, racine::kSteps); b >= 0)
			st = was.step[b];
		if (!in.sets(d, core::ClipStep::T_NOTE)) {
		}
		else if (d.kind == core::ClipStep::NOTE && d.count > 0) {
			st.semi = 0;
			st.kind = racine::ST_NOTE;
			int deg = theory::pitchToDegree(sc, root, d.lowest() - 24);
			int n = sc.size > 0 ? sc.size : 7;
			int oct = theory::floorDiv(deg, n);
			oct = racine::clampi(oct, -2, 2);
			// (relecture) its half tone out of the scale comes back; the grid keeps it on a step that had one
			const int off = d.lowest() - 24 - root - theory::degreeToSemitone(sc, deg);
			if (off >= -1 && off <= 2 && (in.edit ? in.base(d, racine::kSteps) >= 0 && was.step[in.base(d, racine::kSteps)].semi != 0 : sameKey))
				st.semi = static_cast<int8_t>(off);
			st.degree = static_cast<int8_t>(deg - oct * n);
			st.octave = static_cast<int8_t>(oct);
		}
		else
			st.kind = d.kind == core::ClipStep::TIE ? racine::ST_TIE : racine::ST_REST;
		if (in.sets(d, core::ClipStep::T_VEL))
			st.vel = static_cast<uint8_t>(racine::clampi(d.vel, 1, 127));
		if (in.sets(d, core::ClipStep::T_GATE))
			st.gate = static_cast<uint8_t>(d.gate == 0 ? 0 : racine::clampi(d.gate, 5, 100));
		if (in.sets(d, core::ClipStep::T_ACCENT))
			st.accent = d.accent ? 1 : 0;
		if (in.sets(d, core::ClipStep::T_SLIDE))
			st.slide = d.slide ? 1 : 0;
		if (in.sets(d, core::ClipStep::T_PROB))
			st.prob = static_cast<uint8_t>(racine::clampi(d.prob, 0, 100));
		if (in.sets(d, core::ClipStep::T_COND))
			st.cond = d.cond == core::CC_LAST ? static_cast<uint8_t>(racine::C_LAST) : d.cond < core::CC_LAST ? d.cond : static_cast<uint8_t>(racine::C_ALWAYS);
		if (in.sets(d, core::ClipStep::T_MICRO))
			st.micro = static_cast<int8_t>(racine::clampi(d.micro, -12, 12));
		if (in.sets(d, core::ClipStep::T_RATCH))
			st.ratchet = static_cast<uint8_t>(racine::clampi(d.ratch, 1, 4));
	}
	p.length = static_cast<uint8_t>(len);
	if (s.genTarget == s.editKey())
		s.genTarget = -1;  // the line pasted: a GEN setting turned no longer re-shapes it
	if (in.edit)
		return true;
	s.heldStep = -1;
	s.dupSource = -1;
	s.recTaps.armed = 0;  // Duplicate let go is no TIE of step record
	s.cursor = 0;
	s.page = 0;
	return true;
}

}  // namespace pushracine
