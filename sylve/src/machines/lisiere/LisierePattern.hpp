#pragma once
// (souris) The whole pattern of LISIERE (its four tracks), or one track of it, with the mouse: copied,
// pasted, doubled, cleared (core/PatternClip.hpp). The notes, their settings, their locks, the length and
// the speed of the track; never the sounds. An empty scene takes the sounds that play with them.
#include "PushLisiere.hpp"
#include "../../core/PatternClip.hpp"

namespace pushlisiere {

struct TrackWhole {
	atelier::Pattern p;
	uint8_t rate = 1;
};
struct PatternWhole {
	TrackWhole t[kTracks];
};
inline int patternDo(Surface& s, const core::PatternAsk& q, char* said, size_t size) {
	lisiere::Lisiere& m = *s.m;
	const int i = q.scene < 0 ? m.cur : q.scene;
	if (i >= kScenes)
		return core::PD_NO;
	const bool live = i == m.cur, one = q.track >= 0;
	const int track = one ? std::min(q.track, kTracks - 1) : 0;
	auto& board = core::patternBoard<PatternWhole>();
	auto& boardOne = core::patternBoard<TrackWhole>();
	char what[32];
	if (one)
		std::snprintf(what, sizeof(what), "TRACK %d of %s", track + 1, session::sceneTag(i));
	else
		std::snprintf(what, sizeof(what), "PATTERN %s", session::sceneTag(i));
	if (!live && !m.sceneUsed(i) && q.op != core::PT_PASTE) {
		std::snprintf(said, size, "SCENE %s: empty", session::sceneTag(i));
		return core::PD_NO;
	}
	auto mine = [&](int t) { return !one || t == track; };
	auto read = [&](int t, TrackWhole& w) {
		w.p = m.seq[t].pat[i];
		w.rate = m.scenes[i].rate[t];
	};
	auto write = [&](int t, const TrackWhole& w) {
		s.writeNotes(t, i, w.p);
		m.scenes[i].rate[t] = w.rate;
	};
	switch (q.op) {
		case core::PT_COPY: {
			int longest = 1;
			for (int t = 0; t < kTracks; t++)
				longest = std::max(longest, m.seq[t].pat[i].len);
			const bool done = one ? boardOne.put(m.seq[track].pat[i].len, [&](TrackWhole& w) { read(track, w); })
			                      : board.put(longest, [&](PatternWhole& w) {
				for (int t = 0; t < kTracks; t++)
					read(t, w.t[t]);
			});
			std::snprintf(said, size, done ? "%s copied" : "%s: busy, again", what);
			return !done ? core::PD_NO : live && (!one || track == s.track) ? core::PD_EDITED : core::PD_YES;
		}
		case core::PT_PASTE: {
			if ((one ? boardOne.steps() : board.steps()) <= 0) {
				std::snprintf(said, size, "PASTE: nothing copied yet");
				return core::PD_NO;
			}
			m.remember(i, one ? "track pasted" : "pattern pasted");
			if (!live && !m.sceneUsed(i)) {
				m.copyScene(m.cur, i);  // its sounds, its mix
				if (one)
					for (int t = 0; t < kTracks; t++)
						for (atelier::SeqStep& x : m.seq[t].pat[i].s)
							x.clear();
			}
			const bool done = one ? boardOne.take([&](const TrackWhole& w) { write(track, w); })
			                      : board.take([&](const PatternWhole& w) {
				for (int t = 0; t < kTracks; t++)
					write(t, w.t[t]);
			});
			if (!done) {
				std::snprintf(said, size, "PASTE: busy, again");
				return core::PD_NO;
			}
			if (live)
				m.rates();
			std::snprintf(said, size, "%s pasted", what);
			break;
		}
		case core::PT_DOUBLE: {
			bool any = false;
			for (int t = 0; t < kTracks; t++)
				any = any || (mine(t) && 2 * m.seq[t].pat[i].len <= atelier::kSeqSteps);
			if (!any) {
				std::snprintf(said, size, "DOUBLE: %d steps is the most", atelier::kSeqSteps);
				return core::PD_NO;
			}
			m.remember(i, one ? "track doubled" : "pattern doubled");
			lisiere::Lisiere::Edition e(m.edition);
			for (int t = 0; t < kTracks; t++) {
				atelier::Pattern& p = m.seq[t].pat[i];
				if (!mine(t) || 2 * p.len > atelier::kSeqSteps)
					continue;
				for (int k = 0; k < p.len; k++)
					p.s[p.len + k] = p.s[k];
				p.len *= 2;
			}
			s.runParam = -1;
			std::snprintf(said, size, "%s doubled", what);
			return live ? core::PD_EDITED : core::PD_YES;
		}
		case core::PT_CLEAR:
			m.remember(i, one ? "track cleared" : "pattern cleared");
			for (int t = 0; t < kTracks; t++)
				if (mine(t)) {
					atelier::Pattern p;
					p.len = m.seq[t].pat[i].len;
					s.writeNotes(t, i, p);
				}
			std::snprintf(said, size, "%s cleared", what);
			break;
		default: return core::PD_NO;
	}
	s.runParam = -1;  // a run of turns under way: what follows is another entry
	if (!live)
		return core::PD_YES;
	s.heldStep = s.dupStep = -1;
	return core::PD_EDITED;
}

}  // namespace pushlisiere
