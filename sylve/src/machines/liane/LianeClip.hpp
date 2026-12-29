#pragma once
// (corrjeu) The steps of the liane chosen in and out of the plugin's clipboard
// (core/StepClip.hpp, Duplicate + Clip): its LEN steps (8 at most) and their notes, in the
// scale of the rack, OCT and TRANSPOSE counted. DIV, SHIFT, GATE and VEL stay the liane's;
// a paste puts it in MODE SCALE and empties the locks of its steps. Pure C++17.
#include "PushLiane.hpp"
#include "../../core/PatternClip.hpp"
#include "../../core/StepClip.hpp"

namespace pushliane {

/// What the liane adds to a degree's semitones, from C4.
inline int clipBase(const Surface& s) { return 60 + s.root + 12 * s.set.lane(s.sel, LP_OCT) + s.set.step(P_TRANSPOSE); }

inline core::StepTarget clipTarget(const Surface& s) {
	core::StepTarget t;
	t.lo = std::max(0, clipBase(s) - 12);
	t.hi = std::min(127, clipBase(s) + 24);
	t.maxSteps = kSteps;
	t.pickLow = false;
	return t;
}
inline bool clipCopy(const Surface& s, core::StepClip& out, char* why, size_t whySize) {
	const int l = s.sel, len = clampi(s.set.lane(l, LP_LEN), 1, kSteps), bits = s.set.lane(l, LP_BITS);
	if (s.set.lane(l, LP_MODE) != MD_SCALE || !(bits & ((1 << len) - 1))) {
		if (whySize)
			std::snprintf(why, whySize, s.set.lane(l, LP_MODE) != MD_SCALE ? "liane %d is not in SCALE" : "liane %d has no step", l + 1);
		return false;
	}
	out.length = len;
	std::snprintf(out.division, sizeof(out.division), "/%d", s.set.lane(l, LP_DIV));
	for (int i = 0; i < len; i++) {
		core::ClipStep& d = out.step[i];
		d = core::ClipStep();
		if (!((bits >> i) & 1))
			continue;
		d.kind = core::ClipStep::NOTE;
		d.add(clampi(clipBase(s) + degreeSemis(s.scale->semis, s.scale->size, s.set.step(stepParam(l, i))), 0, 127));
		d.vel = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(127.f * s.locks.get(l, i, LK_VEL, s.set.v[laneParam(l, LP_VEL)]))), 1, 127));
	}
	return true;
}
inline bool clipPaste(Surface& s, const core::StepClip& in) {
	if (in.empty())
		return false;
	const int l = s.sel;
	s.keep("liane %d steps pasted", l + 1);
	const int len = clampi(in.length, 1, kSteps);
	int bits = 0;
	for (int i = 0; i < kSteps; i++) {
		for (int k = 0; k < LK_COUNT; k++)
			s.locks.clear(l, i, k);
		s.locks.setGlide(l, i, false);
		if (i >= len || in.step[i].kind != core::ClipStep::NOTE || !in.step[i].count)
			continue;
		bits |= 1 << i;
		const int n = theory::pitchToDegree(*s.scale, 0, in.step[i].highest() - clipBase(s));
		s.setValue(stepParam(l, i), static_cast<float>(clampi(n, kStepMin, kStepMax)));
	}
	s.setValue(laneParam(l, LP_MODE), static_cast<float>(MD_SCALE));
	s.setValue(laneParam(l, LP_LEN), static_cast<float>(len));
	s.setValue(laneParam(l, LP_BITS), static_cast<float>(bits));
	return true;
}

// --- the whole pattern (the four lianes), or one liane of it, with the mouse (core/PatternClip.hpp): its
// steps, their locks, its length, its division, its mode; not what it plays (target, octave, level) ------
struct LaneWhole {
	float v[LP_COUNT] = {};
	uint32_t mask[kSteps] = {};
	float val[kSteps][LK_COUNT] = {};
	uint8_t glide = 0;
};
struct PatternWhole {
	LaneWhole l[kLanes];
};
inline bool patternParam(int k) { return k == LP_DIV || k == LP_LEN || k == LP_MODE || k == LP_BITS || (k >= LP_S1 && k <= LP_S8); }
inline int patternDo(Surface& s, const core::PatternAsk& q, char* said, size_t size) {
	const bool live = q.scene < 0 || q.scene == s.sceneNow;
	if (q.scene >= kScenes)
		return core::PD_NO;
	const bool one = q.track >= 0;
	const int lane = clampi(q.track, 0, kLanes - 1), shown = live ? s.sceneNow : q.scene;
	char what[32], tag[8] = "";
	if (shown >= 0)
		std::snprintf(tag, sizeof(tag), " %s", session::sceneTag(shown));
	if (one)
		std::snprintf(what, sizeof(what), "LIANE %d%s", lane + 1, tag);
	else
		std::snprintf(what, sizeof(what), "PATTERN%s", tag);
	liane::Scene* sc = live ? nullptr : &s.scene[q.scene];
	if (sc && !sc->used && q.op != core::PT_PASTE) {
		std::snprintf(said, size, "SCENE %s: empty", session::sceneTag(q.scene));
		return core::PD_NO;
	}
	liane::StepLocks& locks = sc ? sc->locks : s.locks;
	auto mine = [&](int l) { return !one || l == lane; };
	auto get = [&](int id) { return sc ? sc->v[id] : s.set.v[id]; };
	auto set = [&](int id, float v) {
		if (sc)
			sc->v[id] = v;
		else
			s.setValue(id, v);
	};
	auto length = [&](int l) { return clampi(static_cast<int>(std::lround(get(laneParam(l, LP_LEN)))), 1, kSteps); };
	auto read = [&](int l, LaneWhole& w) {
		for (int k = 0; k < LP_COUNT; k++)
			w.v[k] = get(laneParam(l, k));
		for (int i = 0; i < kSteps; i++) {
			w.mask[i] = locks.mask[l][i];
			for (int k = 0; k < LK_COUNT; k++)
				w.val[i][k] = locks.val[l][i][k];
		}
		w.glide = locks.glide[l];
	};
	auto write = [&](int l, const LaneWhole& w) {
		for (int k = 0; k < LP_COUNT; k++)
			if (patternParam(k) && k != LP_LEN && k != LP_BITS)
				set(laneParam(l, k), w.v[k]);
		set(laneParam(l, LP_LEN), w.v[LP_LEN]);  // after the mode: MUSE writes steps of its own
		set(laneParam(l, LP_BITS), w.v[LP_BITS]);
		for (int k = LP_S1; k <= LP_S8; k++)
			set(laneParam(l, k), w.v[k]);
		for (int i = 0; i < kSteps; i++) {
			locks.mask[l][i] = w.mask[i];
			for (int k = 0; k < LK_COUNT; k++)
				locks.val[l][i][k] = w.val[i][k];
		}
		locks.glide[l] = w.glide;
	};
	auto& board = core::patternBoard<PatternWhole>();
	auto& boardOne = core::patternBoard<LaneWhole>();
	switch (q.op) {
		case core::PT_COPY: {
			int longest = 1;
			for (int l = 0; l < kLanes; l++)
				longest = length(l) > longest ? length(l) : longest;
			const bool done = one ? boardOne.put(length(lane), [&](LaneWhole& w) { read(lane, w); })
			                      : board.put(longest, [&](PatternWhole& w) {
				for (int l = 0; l < kLanes; l++)
					read(l, w.l[l]);
			});
			std::snprintf(said, size, done ? "%s copied" : "%s: busy, again", what);
			return !done ? core::PD_NO : live && (!one || lane == s.sel) ? core::PD_EDITED : core::PD_YES;
		}
		case core::PT_PASTE: {
			if ((one ? boardOne.steps() : board.steps()) <= 0) {
				std::snprintf(said, size, "PASTE: nothing copied yet");
				return core::PD_NO;
			}
			s.keepText(one ? "liane pasted" : "pattern pasted");
			if (sc && !sc->used) {  // an empty scene: the sound that plays, with these steps
				sc->used = true;
				for (int k = 0; k < P_COUNT; k++)
					sc->v[k] = s.set.v[k];
				sc->locks = s.locks;
				sc->loan = s.rateLoan;
				s.sceneIns[q.scene] = s.ins.s;
				if (!sc->name[0])
					std::snprintf(sc->name, sizeof(sc->name), "LIANE%s", session::sceneTag(q.scene));
			}
			const bool done = one ? boardOne.take([&](const LaneWhole& w) { write(lane, w); })
			                      : board.take([&](const PatternWhole& w) {
				for (int l = 0; l < kLanes; l++)
					write(l, w.l[l]);
			});
			if (!done) {
				std::snprintf(said, size, "PASTE: busy, again");
				return core::PD_NO;
			}
			std::snprintf(said, size, "%s pasted", what);
			break;
		}
		case core::PT_DOUBLE: {
			bool any = false;
			for (int l = 0; l < kLanes; l++)
				any = any || (mine(l) && 2 * length(l) <= kSteps);
			if (!any) {
				std::snprintf(said, size, "DOUBLE: %d steps is the most", kSteps);
				return core::PD_NO;
			}
			s.keepText(one ? "liane doubled" : "pattern doubled");
			for (int l = 0; l < kLanes; l++) {
				const int n = length(l);
				if (!mine(l) || 2 * n > kSteps)
					continue;
				int bits = static_cast<int>(std::lround(get(laneParam(l, LP_BITS)))) & ((1 << n) - 1);
				for (int i = 0; i < n; i++) {
					set(stepParam(l, n + i), get(stepParam(l, i)));
					locks.mask[l][n + i] = locks.mask[l][i];
					for (int k = 0; k < LK_COUNT; k++)
						locks.val[l][n + i][k] = locks.val[l][i][k];
					locks.setGlide(l, n + i, locks.glides(l, i));
				}
				set(laneParam(l, LP_BITS), static_cast<float>(bits | bits << n));
				set(laneParam(l, LP_LEN), static_cast<float>(2 * n));
			}
			std::snprintf(said, size, "%s doubled", what);
			break;
		}
		case core::PT_CLEAR:
			s.keepText(one ? "liane cleared" : "pattern cleared");
			for (int l = 0; l < kLanes; l++) {
				if (!mine(l))
					continue;
				set(laneParam(l, LP_BITS), 0.f);
				for (int i = 0; i < kSteps; i++) {
					for (int k = 0; k < LK_COUNT; k++)
						locks.clear(l, i, k);
					locks.setGlide(l, i, false);
				}
			}
			std::snprintf(said, size, "%s cleared", what);
			break;
		default: return core::PD_NO;
	}
	s.dirty = true;
	return live ? core::PD_EDITED : core::PD_YES;
}

}  // namespace pushliane
