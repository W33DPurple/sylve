#pragma once
// SPORE's steps in and out of the plugin's clipboard (core/StepClip.hpp,
// 2026-11-04: Duplicate + Clip). The steps are those STEP edits (the pattern
// edited; DUO with Out edited: B's own line). A step is a degree of Core's
// mood: copied, it becomes the pitch it plays now (the root in octave 1:
// degree 0 = MIDI 24 + root); pasted, a pitch becomes the nearest degree of
// the mood (a note outside it: the nearest one of it). The locks and the ENV
// of a step stay SPORE's: a pasted step has none. Pure C++17.
#include "PushSpore.hpp"
#include "../../core/PatternClip.hpp"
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
	out.scale = c.scale;
	out.root = root;
	if (!out.edit)
		s.recTaps.armed = 0;  // Duplicate let go is no TIE of step record
	for (int i = 0; i < len; i++) {
		const spore::Step& st = p.step[i];
		core::ClipStep& d = out.step[i];
		d = core::ClipStep();
		d.kind = st.kind == spore::ST_NOTE ? core::ClipStep::NOTE : st.kind == spore::ST_TIE ? core::ClipStep::TIE : core::ClipStep::REST;
		if (d.kind == core::ClipStep::NOTE)
			d.add(24 + root + theory::degreeToSemitone(*c.scale, st.degree) + 12 * st.octave + st.semi);  // the note itself, the half tone GEN or a keyboard put too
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
	s.keep(in.edit ? "notes" : "%d steps pasted", len);
	if (s.selected == spore::kLineSlot)
		s.selected = s.lastUser;
	spore::Pattern& p = s.editing();
	int root = theory::floorMod(c.root, 12);
	const theory::Scale& sc = *c.scale;
	const spore::Pattern was = p;
	const bool sameKey = in.scale == c.scale && in.root == root;  // (relecture) copied from a RACINE or a SPORE in this key
	for (int i = 0; i < (in.edit ? len : spore::kSteps); i++)
		p.step[i] = spore::Step();
	for (int i = 0; i < len; i++) {
		const core::ClipStep& d = in.step[i];
		spore::Step& st = p.step[i];
		if (const int b = in.base(d, spore::kSteps); b >= 0)
			st = was.step[b];
		if (!in.sets(d, core::ClipStep::T_NOTE)) {
		}
		else if (d.kind == core::ClipStep::NOTE && d.count > 0) {
			st.semi = 0;
			st.kind = spore::ST_NOTE;
			int deg = theory::pitchToDegree(sc, root, d.lowest() - 24);
			int n = sc.size > 0 ? sc.size : 7;
			int oct = theory::floorDiv(deg, n);
			oct = spore::clampi(oct, -2, 2);
			// (relecture) its half tone out of the scale comes back; the grid keeps it on a step that had one
			const int off = d.lowest() - 24 - root - theory::degreeToSemitone(sc, deg);
			if (off >= -1 && off <= 2 && (in.edit ? in.base(d, spore::kSteps) >= 0 && was.step[in.base(d, spore::kSteps)].semi != 0 : sameKey))
				st.semi = static_cast<int8_t>(off);
			st.degree = static_cast<int8_t>(deg - oct * n);
			st.octave = static_cast<int8_t>(oct);
		}
		else
			st.kind = d.kind == core::ClipStep::TIE ? spore::ST_TIE : spore::ST_REST;
		if (in.sets(d, core::ClipStep::T_VEL))
			st.vel = static_cast<uint8_t>(spore::clampi(d.vel, 1, 127));
		if (in.sets(d, core::ClipStep::T_GATE))
			st.gate = static_cast<uint8_t>(d.gate == 0 ? 0 : spore::clampi(d.gate, 5, 100));
		if (in.sets(d, core::ClipStep::T_ACCENT))
			st.accent = d.accent ? 1 : 0;
		if (in.sets(d, core::ClipStep::T_SLIDE))
			st.slide = d.slide ? 1 : 0;
		if (in.sets(d, core::ClipStep::T_PROB))
			st.prob = static_cast<uint8_t>(spore::clampi(d.prob, 0, 100));
		if (in.sets(d, core::ClipStep::T_COND))
			st.cond = d.cond == core::CC_LAST ? static_cast<uint8_t>(spore::C_LAST) : d.cond < core::CC_LAST ? d.cond : static_cast<uint8_t>(spore::C_ALWAYS);
		if (in.sets(d, core::ClipStep::T_MICRO))
			st.micro = static_cast<int8_t>(spore::clampi(d.micro, -12, 12));
		if (in.sets(d, core::ClipStep::T_RATCH))
			st.ratchet = static_cast<uint8_t>(spore::clampi(d.ratch, 1, 4));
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

// --- the whole pattern with the mouse (core/PatternClip.hpp) ----------------------------------------
/// A's line and B's (DUO), every step whole. What follows the pattern (its chain) stays the scene's.
struct PatternWhole {
	spore::Pattern a, b;
};
inline int patternDo(Surface& s, const core::PatternAsk& q, char* said, size_t size) {
	using spore::Pattern;
	const int i = q.scene < 0 ? s.selected : spore::clampi(q.scene, 0, spore::kUserPatterns - 1);
	const bool edited = i == s.selected;
	const char* tag = i < spore::kUserPatterns ? session::sceneTag(i) : "the line";
	auto& board = core::patternBoard<PatternWhole>();
	Pattern &a = s.bank[i], &b = s.bankB[i];
	switch (q.op) {
		case core::PT_COPY:
			if (!board.put(a.length, [&](PatternWhole& w) { w.a = a, w.b = b; })) {
				std::snprintf(said, size, "COPY: busy, again");
				return core::PD_NO;
			}
			std::snprintf(said, size, "PATTERN %s copied: %d steps", tag, a.length);
			return edited ? core::PD_EDITED : core::PD_YES;
		case core::PT_PASTE: {
			if (board.steps() <= 0) {
				std::snprintf(said, size, "PASTE: nothing copied yet");
				return core::PD_NO;
			}
			s.keep("pattern pasted");
			auto into = [](Pattern& to, const Pattern& from) {
				const int8_t next = to.chainNext;
				const uint8_t times = to.chainTimes;
				const bool any = to.chainAny;
				to = from;
				to.chainNext = next;
				to.chainTimes = times;
				to.chainAny = any;
			};
			const bool done = board.take([&](const PatternWhole& w) {
				into(a, w.a);
				if (w.a.dual)
					into(b, w.b);
			});
			if (!done) {
				std::snprintf(said, size, "PASTE: busy, again");
				return core::PD_NO;
			}
			std::snprintf(said, size, "PATTERN pasted into %s: %d steps", tag, a.length);
			break;
		}
		case core::PT_DOUBLE:
			if (2 * a.length > spore::kSteps) {
				std::snprintf(said, size, "DOUBLE: %d steps is the most", spore::kSteps);
				return core::PD_NO;
			}
			s.keep("pattern doubled");
			a.makeDouble();
			if (a.dual)
				b.makeDouble();
			std::snprintf(said, size, "PATTERN %s doubled: %d steps", tag, a.length);
			return core::PD_YES;  // the cursor, the page stay
		case core::PT_CLEAR:
			s.keep("pattern cleared");
			for (spore::Step& st : a.step)
				st = spore::Step();
			if (a.dual)
				for (spore::Step& st : b.step)
					st = spore::Step();
			std::snprintf(said, size, "PATTERN %s cleared", tag);
			break;
		default: return core::PD_NO;
	}
	if (s.genTarget == i || s.genTarget == i + Surface::kLaneB)
		s.genTarget = -1;  // a GEN setting turned no longer re-shapes it
	if (edited) {
		s.heldStep = s.dupSource = -1;
		s.recTaps.armed = 0;
		s.cursor = 0;
		s.page = 0;
	}
	return edited ? core::PD_EDITED : core::PD_YES;
}

}  // namespace pushspore
