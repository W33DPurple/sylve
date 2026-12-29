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
#include "../../core/PatternClip.hpp"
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

// --- the whole pattern with the mouse (core/PatternClip.hpp) ----------------------------------------
/// The three lines (S1's sequence, its MELODY, S2's own), what there is of them, the key they are in.
struct PatternWhole {
	canopee::Seq::Step seq[canopee::Seq::kSteps], mel[canopee::Seq::kSteps], lo[canopee::Seq::kSteps];
	int length = 16, melLength = 16, loLength = 16, rate = 3;
	uint8_t kind = canopee::LN_ONE, up = canopee::UP_CHORDS;
	int keyRoot = -1, keyMood = -1;
};
inline void lineCopy(const canopee::Seq::Step* from, canopee::Seq::Step* to) {
	for (int k = 0; k < canopee::Seq::kSteps; k++)
		to[k] = from[k];
}
inline void lineEmpty(canopee::Seq::Step* st) {
	for (int k = 0; k < canopee::Seq::kSteps; k++)
		st[k] = canopee::Seq::Step();
}
/// Its steps written twice. False: too long, nothing done.
inline bool lineTwice(canopee::Seq::Step* st, int& length) {
	const int n = length < 1 ? 1 : length;
	if (2 * n > canopee::Seq::kSteps)
		return false;
	for (int k = 0; k < n; k++)
		st[n + k] = st[k];
	length = 2 * n;
	return true;
}
inline int patternDo(Surface& s, const core::PatternAsk& q, char* said, size_t size) {
	using canopee::Canopee;
	Canopee& c = s.c;
	const bool live = q.scene < 0 || q.scene == c.scene;
	if (q.scene >= Canopee::kScenes)
		return core::PD_NO;
	char what[24];
	const int shown = live ? c.scene : q.scene;
	if (shown >= 0)
		std::snprintf(what, sizeof(what), "PATTERN %s", session::sceneTag(shown));
	else
		std::snprintf(what, sizeof(what), "PATTERN");
	Canopee::Scene* sc = live ? nullptr : &c.scenes[q.scene];
	auto& board = core::patternBoard<PatternWhole>();
	if (sc && !sc->used && q.op != core::PT_PASTE) {
		std::snprintf(said, size, "SCENE %s: empty", session::sceneTag(q.scene));
		return core::PD_NO;
	}
	canopee::Seq::Step* st[3] = {sc ? sc->steps : c.seq.step, sc ? sc->melSteps : c.seqMel.step, sc ? sc->loSteps : c.seqLo.step};
	int* len[3] = {sc ? &sc->seqLength : &c.seq.length, sc ? &sc->melLength : &c.seqMel.length, sc ? &sc->loLength : &c.seqLo.length};
	switch (q.op) {
		case core::PT_COPY: {
			const canopee::LineSettings& ln = sc ? sc->lines : c.lines;
			const bool done = board.put(*len[0], [&](PatternWhole& w) {
				lineCopy(st[0], w.seq);
				lineCopy(st[1], w.mel);
				lineCopy(st[2], w.lo);
				w.length = *len[0];
				w.melLength = *len[1];
				w.loLength = *len[2];
				w.rate = sc ? sc->seqRate : c.seq.rate;
				w.kind = ln.kind;
				w.up = ln.up;
				w.keyRoot = sc ? sc->keyRoot : c.keyRoot;
				w.keyMood = sc ? sc->keyMood : c.keyMood;
			});
			std::snprintf(said, size, done ? "%s copied" : "%s: busy, again", what);
			return !done ? core::PD_NO : live ? core::PD_EDITED : core::PD_YES;
		}
		case core::PT_PASTE: {
			if (board.steps() <= 0) {
				std::snprintf(said, size, "PASTE: nothing copied yet");
				return core::PD_NO;
			}
			c.keep("pattern pasted");
			if (sc && !sc->used)
				c.fillScene(*sc);  // an empty scene: the sound that plays, with these notes
			bool any = false;
			const bool done = board.take([&](const PatternWhole& w) {
				lineCopy(w.seq, st[0]);
				lineCopy(w.mel, st[1]);
				lineCopy(w.lo, st[2]);
				*len[0] = w.length;
				*len[1] = w.melLength;
				*len[2] = w.loLength;
				for (const canopee::Seq::Step& x : w.seq)
					any = any || x.count > 0;
				(sc ? sc->seqRate : c.seq.rate) = w.rate;
				canopee::LineSettings& ln = sc ? sc->lines : c.lines;
				ln.kind = w.kind;
				if ((w.up == canopee::UP_BOTH) != (ln.up == canopee::UP_BOTH))
					ln.up = w.up;  // the MELODY line there, or not
				(sc ? sc->keyRoot : c.keyRoot) = w.keyRoot;
				(sc ? sc->keyMood : c.keyMood) = w.keyMood;
			});
			if (!done) {
				std::snprintf(said, size, "PASTE: busy, again");
				return core::PD_NO;
			}
			if (sc)
				sc->seqPlaying = sc->seqPlaying || any;
			else {
				c.keyDrift = 0;
				c.retuneToNow();
				c.fixLines();
				if (any)
					s.seqOnByHand();  // as a step written with the Push: it is heard with Play
			}
			std::snprintf(said, size, "%s pasted", what);
			break;
		}
		case core::PT_DOUBLE: {
			if (2 * *len[0] > canopee::Seq::kSteps) {
				std::snprintf(said, size, "DOUBLE: %d steps is the most", canopee::Seq::kSteps);
				return core::PD_NO;
			}
			c.keep("pattern doubled");
			for (int k = 0; k < 3; k++)
				lineTwice(st[k], *len[k]);
			std::snprintf(said, size, "%s: %d steps", what, *len[0]);
			break;
		}
		case core::PT_CLEAR:
			c.keep("pattern cleared");
			for (int k = 0; k < 3; k++)
				lineEmpty(st[k]);
			std::snprintf(said, size, "%s cleared", what);
			break;
		default: return core::PD_NO;
	}
	if (sc) {
		c.hand[q.scene] = *sc;  // a gesture of the hand, as a copy of a scene
		return core::PD_YES;
	}
	if (q.op != core::PT_DOUBLE)
		c.seq.cursor = c.seqMel.cursor = c.seqLo.cursor = 0;
	s.heldStep = -1;
	s.dupSource = -1;
	s.recTaps.armed = 0;
	return core::PD_EDITED;
}

}  // namespace pushcanopee
