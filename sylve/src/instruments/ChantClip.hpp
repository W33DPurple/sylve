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
		d.add(60 + key.pitch(n.degree, n.chroma));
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
	c.keep("steps pasted");
	if (c.pending.on && c.pending.slot == s)
		c.pending.on = false;  // a transform waiting there: the paste wins
	Phrase& ph = c.slot[s];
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
		n.start = static_cast<uint8_t>(i);
		int l = 1;
		while (i + l < len && in.step[i + l].kind == core::ClipStep::TIE)
			l++;
		n.len = static_cast<uint8_t>(l);
		int deg = 0, chroma = 0;
		key.fromPitch(d.highest() - 60, deg, chroma);
		n.degree = static_cast<int8_t>(deg);
		n.chroma = static_cast<int8_t>(chroma);
		n.vel = static_cast<uint8_t>(d.vel < 1 ? 1 : (d.vel > 127 ? 127 : d.vel));
		n.prob = static_cast<uint8_t>(d.prob > 100 ? 100 : d.prob);
		n.cond = static_cast<uint8_t>(clipCondIn(d.cond));
		n.ratch = static_cast<uint8_t>(d.ratch < 1 ? 1 : (d.ratch > kMaxRatchet ? kMaxRatchet : d.ratch));
		// The slide of the last step of the note (a tie keeps the one it ends on).
		n.slide = in.step[i + l - 1].slide || d.slide ? 1 : 0;
		n.micro = static_cast<int8_t>(std::lround(static_cast<float>(d.micro) * static_cast<float>(st) / 24.f));
		ph.n[ph.count++] = n;
	}
	ph.fit();  // the micro-timing kept within half a step, one voice
	c.heldStep = -1;
	c.spanEnd = -1;
	c.dupSource = -1;
	c.recTaps.armed = 0;
	c.page = 0;
	c.cursor = 0;
	return true;
}

}  // namespace chant
