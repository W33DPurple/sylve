#pragma once
// (souris) The steps of RECOLTE (its eight tracks), or those of one track, with the mouse: copied, pasted,
// cleared (core/PatternClip.hpp). Their slices, their locks, VARY; never the takes. How many there are follows
// the length of the loop (GRID): there is nothing to double.
#include "PushRecolte.hpp"
#include "../../core/PatternClip.hpp"

namespace pushrecolte {

struct TrackWhole {
	LaneStep s[kLaneSteps];
	float vary = 0.f;
};
struct PatternWhole {
	TrackWhole t[kTracks];
};
inline int patternDo(Surface& s, const core::PatternAsk& q, char* said, size_t size) {
	recolte::Engine& e = s.engine;
	const bool live = q.scene < 0 || q.scene == s.current;
	if (q.scene >= kScenes)
		return core::PD_NO;
	const bool one = q.track >= 0;
	const int track = clampi(q.track, 0, kTracks - 1), shown = live ? s.current : q.scene;
	char what[32], tag[8] = "";
	if (shown >= 0)
		std::snprintf(tag, sizeof(tag), " %s", session::sceneTag(shown));
	if (one)
		std::snprintf(what, sizeof(what), "TRACK %d%s", track + 1, tag);
	else
		std::snprintf(what, sizeof(what), "PATTERN%s", tag);
	Scene* sc = live ? nullptr : &s.scene[q.scene];
	if (sc && !sc->used && q.op != core::PT_PASTE) {
		std::snprintf(said, size, "SCENE %s: empty", session::sceneTag(q.scene));
		return core::PD_NO;
	}
	auto mine = [&](int t) { return !one || t == track; };
	auto read = [&](int t, TrackWhole& w) {
		const bool holds = !sc || ((sc->laneMask >> t) & 1u);  // a scene of before holds none
		for (int k = 0; k < kLaneSteps; k++)
			w.s[k] = !holds ? LaneStep{} : sc ? sc->lane[t][k] : e.lane[t][k];
		w.vary = sc ? 0.f : e.laneVary[t];
	};
	auto write = [&](int t, const TrackWhole& w) {
		for (int k = 0; k < kLaneSteps; k++)
			(sc ? sc->lane[t][k] : e.lane[t][k]) = w.s[k];
		if (sc)
			sc->laneMask = static_cast<uint8_t>(sc->laneMask | (1u << t));
		else {
			e.laneVary[t] = w.vary;  // before laneChanged()
			e.laneChanged(t);
		}
	};
	auto& board = core::patternBoard<PatternWhole>();
	auto& boardOne = core::patternBoard<TrackWhole>();
	switch (q.op) {
		case core::PT_COPY: {
			int longest = 1;
			for (int t = 0; t < kTracks; t++)
				longest = std::max(longest, e.laneN(t));
			const bool done = one ? boardOne.put(e.laneN(track), [&](TrackWhole& w) { read(track, w); })
			                      : board.put(longest, [&](PatternWhole& w) {
				for (int t = 0; t < kTracks; t++)
					read(t, w.t[t]);
			});
			std::snprintf(said, size, done ? "%s copied" : "%s: busy, again", what);
			return done ? core::PD_YES : core::PD_NO;
		}
		case core::PT_PASTE: {
			if ((one ? boardOne.steps() : board.steps()) <= 0) {
				std::snprintf(said, size, "PASTE: nothing copied yet");
				return core::PD_NO;
			}
			if (sc && !sc->used) {  // an empty scene: what plays, with these steps (its entry of Undo is this one)
				const int was = s.current;
				s.storeScene(q.scene);
				s.current = was;
			}
			else
				s.keep("%s pasted", what);
			const bool done = one ? boardOne.take([&](const TrackWhole& w) { write(track, w); })
			                      : board.take([&](const PatternWhole& w) {
				for (int t = 0; t < kTracks; t++)
					write(t, w.t[t]);
			});
			std::snprintf(said, size, done ? "%s pasted" : "%s: busy, again", what);
			return done ? core::PD_YES : core::PD_NO;
		}
		case core::PT_DOUBLE:
			std::snprintf(said, size, "The steps follow the loop: BARS makes it longer");
			return core::PD_NO;
		case core::PT_CLEAR: {
			s.keep("%s cleared", what);
			const TrackWhole none{};
			for (int t = 0; t < kTracks; t++)
				if (mine(t))
					write(t, none);
			std::snprintf(said, size, "%s cleared", what);
			return core::PD_YES;
		}
		default: return core::PD_NO;
	}
}

}  // namespace pushrecolte
