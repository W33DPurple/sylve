#pragma once
// (souris) The whole pattern of ATELIER with the mouse: copied, pasted, doubled, cleared (core/PatternClip.hpp).
// The notes, their settings, their locks and the length; never the sound of the scene.
#include "PushAtelier.hpp"
#include "../../core/PatternClip.hpp"

namespace pushatelier {

inline int patternDo(Surface& s, const core::PatternAsk& q, char* said, size_t size) {
	const int i = q.scene < 0 ? s.seq.cur : q.scene;
	if (i >= atelier::kSeqPatterns)
		return core::PD_NO;
	const bool live = i == s.seq.cur;
	atelier::Pattern& p = s.seq.pat[i];
	auto& board = core::patternBoard<atelier::Pattern>();
	const char* tag = session::sceneTag(i);
	if (!live && !s.slotUsed(i) && q.op != core::PT_PASTE) {
		std::snprintf(said, size, "SCENE %s: empty", tag);
		return core::PD_NO;
	}
	// Its entry of Undo; no place for it: nothing is written.
	auto keep = [&]() {
		if (s.seqKeepOf(i, true))
			return true;
		std::snprintf(said, size, "ATELIER: busy, again");
		return false;
	};
	auto silence = [&]() {  // the notes that sound are the steps' of before
		if (!live)
			return;
		s.seq.allOff([&](int k) { s.seqNoteOff(k); });
		s.applyLocks(nullptr);
		s.heldStep = s.dupStep = -1;
	};
	switch (q.op) {
		case core::PT_COPY: {
			const bool done = board.put(p.len, [&](atelier::Pattern& w) { w = p; });
			std::snprintf(said, size, done ? "PATTERN %s copied" : "PATTERN %s: busy, again", tag);
			return !done ? core::PD_NO : live ? core::PD_EDITED : core::PD_YES;
		}
		case core::PT_PASTE:
			if (board.steps() <= 0) {
				std::snprintf(said, size, "PASTE: nothing copied yet");
				return core::PD_NO;
			}
			if (!keep())
				return core::PD_NO;
			silence();
			if (!board.take([&](const atelier::Pattern& w) { p = w; })) {
				std::snprintf(said, size, "PASTE: busy, again");
				return core::PD_NO;
			}
			std::snprintf(said, size, "PATTERN %s pasted", tag);
			break;
		case core::PT_DOUBLE:
			if (2 * p.len > atelier::kSeqSteps) {
				std::snprintf(said, size, "DOUBLE: %d steps is the most", atelier::kSeqSteps);
				return core::PD_NO;
			}
			if (!keep())
				return core::PD_NO;
			for (int k = 0; k < p.len; k++)
				p.s[p.len + k] = p.s[k];
			p.len *= 2;
			std::snprintf(said, size, "PATTERN %s: %d steps", tag, p.len);
			break;
		case core::PT_CLEAR: {
			if (!keep())
				return core::PD_NO;
			silence();
			const int len = p.len;
			p = atelier::Pattern();
			p.len = len;
			std::snprintf(said, size, "PATTERN %s cleared", tag);
			break;
		}
		default: return core::PD_NO;
	}
	return live ? core::PD_EDITED : core::PD_YES;
}

}  // namespace pushatelier
