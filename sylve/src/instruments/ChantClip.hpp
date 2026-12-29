#pragma once
// CHANT's steps in and out of the plugin's clipboard (core/StepClip.hpp,
// 2026-11-04: Duplicate + Clip). The steps are the phrase of the scene that
// plays (what Clip edits). A note of CHANT starts on a step and lasts `len`
// steps: copied, it is a NOTE and len - 1 TIEs; pasted, a NOTE and the TIEs
// after it are one note that long. A pitch is a degree of the key and an
// alteration: copied, the pitch it plays now (degree 0 = MIDI 60 + root);
// pasted, back to a degree and an alteration, so a note outside the mood
// stays itself. The phrase takes the step division of the source when CHANT
// has it (1/32 1/16 1/8T 1/8 1/4), else keeps its own. The ornaments and the
// locks stay CHANT's: a pasted note has none; no gate per note (its length).
// Pure C++17.
#include "ChantCore.hpp"
#include "../core/PatternClip.hpp"
#include "../core/StepClip.hpp"

namespace chant {

/// A melody: from G3 to G6, one note (a chord gives its highest), 64 steps.
inline core::StepTarget clipTarget() {
	core::StepTarget t;
	t.lo = 55;
	t.hi = 91;
	t.voices = 1;
	t.maxSteps = kMaxSteps;
	t.pickLow = false;
	return t;
}

inline int clipCondOut(int cond) {
	switch (cond) {  // (lot 0812F) FILL, PRE too
		case C_FIRST: return core::CC_FIRST;
		case C_NOTFIRST: return core::CC_NOTFIRST;
		case C_FILL: return core::CC_FILL;
		case C_NOTFILL: return core::CC_NOTFILL;
		case C_PRE: return core::CC_PRE;
		case C_NOTPRE: return core::CC_NOTPRE;
		case C_LAST: return core::CC_LAST;
		default: return cond >= 0 && cond < 10 ? cond : core::CC_ALWAYS;
	}
}
inline int clipCondIn(int cond) {
	switch (cond) {
		case core::CC_FIRST: return C_FIRST;
		case core::CC_NOTFIRST: return C_NOTFIRST;
		case core::CC_FILL: return C_FILL;
		case core::CC_NOTFILL: return C_NOTFILL;
		case core::CC_PRE: return C_PRE;
		case core::CC_NOTPRE: return C_NOTPRE;
		case core::CC_LAST: return C_LAST;
		default: return cond >= 0 && cond < 10 ? cond : C_ALWAYS;
	}
}

inline bool clipCopy(Core& c, const Key& key, core::StepClip& out) {
	const Phrase& ph = c.slot[c.cur < 0 || c.cur >= kSlots ? 0 : c.cur];
	int len = ph.length < 1 ? 1 : (ph.length > kMaxSteps ? kMaxSteps : ph.length);
	out.length = len;
	std::snprintf(out.division, sizeof(out.division), "%s", kDivNames[ph.div < kDivisions ? ph.div : kDefaultDiv]);
	if (!out.edit)
		c.recTaps.armed = 0;  // Duplicate let go is no TIE of step record
	for (int i = 0; i < len; i++)
		out.step[i] = core::ClipStep();
	int st = ph.stepTicks();
	for (int i = 0; i < ph.count; i++) {
		const Note& n = ph.n[i];
		if (n.start >= len)
			continue;
		core::ClipStep& d = out.step[n.start];
		d.kind = core::ClipStep::NOTE;
		d.count = 0;
		d.add(60 + key.pitch(n.degree + c.lockedInt(n, P_TRANSPOSE), n.chroma));  // (corr3) Transp in, as it is heard
		d.vel = n.vel;
		d.prob = n.prob;
		d.cond = static_cast<uint8_t>(clipCondOut(n.cond));
		d.ratch = n.ratch;
		d.slide = n.slide;
		d.micro = static_cast<int8_t>(st > 0 ? std::lround(static_cast<float>(n.micro) * 24.f / static_cast<float>(st)) : 0);
		for (int k = 1; k < n.len && n.start + k < len; k++)
			if (out.step[n.start + k].kind == core::ClipStep::REST)
				out.step[n.start + k].kind = core::ClipStep::TIE;
	}
	return true;
}

/// Into the phrase of the scene that plays, one entry of the Undo.
inline bool clipPaste(Core& c, const Key& key, const core::StepClip& in) {
	if (in.empty())
		return false;
	int s = c.cur < 0 || c.cur >= kSlots ? 0 : c.cur;
	int len = in.length < 1 ? 1 : (in.length > kMaxSteps ? kMaxSteps : in.length);
	c.keep(in.edit ? "notes" : "steps pasted");
	if (c.pending.on && c.pending.slot == s)
		c.pending.on = false;  // a transform waiting there: the paste wins
	Phrase& ph = c.slot[s];
	const Phrase was = ph;
	if (in.edit) {
		ph.count = 0;
		for (int i = 0; i < was.count && ph.count < kMaxNotes; i++)
			if (was.n[i].start >= len || in.back(was.n[i].start, was.length))  // past the end: kept, as LAST does
				ph.n[ph.count++] = was.n[i];
	}
	else
		ph.clear();
	ph.length = static_cast<uint8_t>(len);
	for (int d = 0; d < kDivisions; d++)
		if (std::strcmp(in.division, kDivNames[d]) == 0)
			ph.div = static_cast<uint8_t>(d);
	int st = ph.stepTicks();
	for (int i = 0; i < len && ph.count < kMaxNotes; i++) {
		const core::ClipStep& d = in.step[i];
		if (d.kind != core::ClipStep::NOTE || d.count == 0)
			continue;
		Note n;
		if (const int b = in.base(d, kMaxSteps); b >= 0)  // (souris) its ornaments and its locks stay
			for (int k = 0; k < was.count; k++)
				if (was.n[k].start == b)
					n = was.n[k];
		n.start = static_cast<uint8_t>(i);
		int l = 1;
		while (i + l < len && in.step[i + l].kind == core::ClipStep::TIE)
			l++;
		n.len = static_cast<uint8_t>(l);
		if (in.sets(d, core::ClipStep::T_NOTE)) {
			int deg = 0, chroma = 0;
			key.fromPitch(d.highest() - 60, deg, chroma);
			n.degree = static_cast<int8_t>(deg - c.lockedInt(n, P_TRANSPOSE));  // (corr3) read back with Transp
			n.chroma = static_cast<int8_t>(chroma);
		}
		if (in.sets(d, core::ClipStep::T_VEL))
			n.vel = static_cast<uint8_t>(d.vel < 1 ? 1 : (d.vel > 127 ? 127 : d.vel));
		if (in.sets(d, core::ClipStep::T_PROB))
			n.prob = static_cast<uint8_t>(d.prob > 100 ? 100 : d.prob);
		if (in.sets(d, core::ClipStep::T_COND))
			n.cond = static_cast<uint8_t>(clipCondIn(d.cond));
		if (in.sets(d, core::ClipStep::T_RATCH))
			n.ratch = static_cast<uint8_t>(d.ratch < 1 ? 1 : (d.ratch > kMaxRatchet ? kMaxRatchet : d.ratch));
		// The slide of the last step of the note (a tie keeps the one it ends on).
		if (in.sets(d, core::ClipStep::T_SLIDE))
			n.slide = in.step[i + l - 1].slide || d.slide ? 1 : 0;
		if (in.sets(d, core::ClipStep::T_MICRO))
			n.micro = static_cast<int8_t>(std::lround(static_cast<float>(d.micro) * static_cast<float>(st) / 24.f));
		ph.n[ph.count++] = n;
	}
	ph.fit();  // the micro-timing kept within half a step, one voice
	c.offsetFrom(was.offset, was.loopTicks());  // (corr3) pasted over a take: on the bar again
	if (in.edit)
		return true;
	c.heldStep = -1;
	c.spanEnd = -1;
	c.dupSource = -1;
	c.recTaps.armed = 0;
	c.page = 0;
	c.cursor = 0;
	return true;
}

// --- the whole phrase with the mouse (core/PatternClip.hpp): its notes, its length, its division ----
inline int patternDo(Core& c, const core::PatternAsk& q, char* said, size_t size) {
	const int cur = c.cur < 0 || c.cur >= kSlots ? 0 : c.cur;
	const int s = q.scene < 0 ? cur : q.scene;
	if (s >= kSlots)
		return core::PD_NO;
	const bool live = s == cur;
	Phrase& ph = c.slot[s];
	auto& board = core::patternBoard<Phrase>();
	char what[24];
	std::snprintf(what, sizeof(what), "PATTERN %s", session::sceneTag(s));
	if (!ph.has() && (q.op == core::PT_COPY || q.op == core::PT_DOUBLE)) {
		std::snprintf(said, size, "%s: no notes", what);
		return core::PD_NO;
	}
	if (q.op == core::PT_COPY) {
		const bool done = board.put(ph.length, [&](Phrase& w) { w = ph; });
		std::snprintf(said, size, done ? "%s copied" : "%s: busy, again", what);
		return !done ? core::PD_NO : live ? core::PD_EDITED : core::PD_YES;
	}
	const Phrase was = ph;
	switch (q.op) {
		case core::PT_PASTE: {
			if (board.steps() <= 0) {
				std::snprintf(said, size, "PASTE: nothing copied yet");
				return core::PD_NO;
			}
			c.keep("pattern pasted");
			if (!board.take([&](const Phrase& w) { ph = w; })) {
				std::snprintf(said, size, "PASTE: busy, again");
				return core::PD_NO;
			}
			std::snprintf(said, size, "%s pasted", what);
			break;
		}
		case core::PT_DOUBLE: {
			if (2 * ph.length > kMaxSteps || 2 * ph.count > kMaxNotes) {
				std::snprintf(said, size, "DOUBLE: the phrase is too long");
				return core::PD_NO;
			}
			c.keep("pattern doubled");
			const int n = ph.count;
			for (int i = 0; i < n; i++) {
				ph.n[n + i] = ph.n[i];
				ph.n[n + i].start = static_cast<uint8_t>(ph.n[i].start + ph.length);
			}
			ph.count = static_cast<uint8_t>(2 * n);
			ph.length = static_cast<uint8_t>(2 * ph.length);
			ph.fit();
			std::snprintf(said, size, "%s: %d steps", what, ph.length);
			break;
		}
		case core::PT_CLEAR:
			c.keep("pattern cleared");
			ph.clear();
			std::snprintf(said, size, "%s cleared", what);
			break;
		default: return core::PD_NO;
	}
	if (c.pending.on && c.pending.slot == s)
		c.pending.on = false;  // a transform waiting there: this wins
	if (!live) {
		if (c.sceneHas[s])
			c.storeHand(s);  // a gesture of the hand, as a copy of a scene
		return core::PD_YES;
	}
	if (q.op != core::PT_DOUBLE) {
		c.offsetFrom(was.offset, was.loopTicks());
		c.page = 0;
		c.cursor = 0;
	}
	c.heldStep = -1;
	c.spanEnd = -1;
	c.dupSource = -1;
	c.recTaps.armed = 0;
	return core::PD_EDITED;
}

}  // namespace chant
