#pragma once
// (corrjeu) The steps of FORET's track selected in and out of the plugin's clipboard
// (core/StepClip.hpp, Duplicate + Clip). A track of FORET is a RHYTHM: copied, each hit is
// a C4 with its velocity, PROB, condition, micro-timing and roll; pasted, each note is a hit
// (its pitch and its length are left out), the Euclid of the track off. The locks, the
// sound and the other tracks stay. Pure C++17.
#include "PushForet.hpp"
#include "../../core/PatternClip.hpp"
#include "../../core/StepClip.hpp"

namespace pushforet {

inline core::StepTarget clipTarget() {
	core::StepTarget t;
	t.lo = 0;
	t.hi = 127;
	t.maxSteps = foret::kSteps;
	return t;
}
inline bool clipCopy(const Surface& s, core::StepClip& out, char* why, size_t whySize) {
	const foret::Track& tr = s.trackData(s.track);
	if (!tr.count()) {
		if (whySize)
			std::snprintf(why, whySize, "track %d has no step", s.track + 1);
		return false;
	}
	out.length = tr.length;
	std::snprintf(out.division, sizeof(out.division), "1/16");
	for (int i = 0; i < out.length; i++) {
		const foret::Step& x = tr.steps[i];
		core::ClipStep& d = out.step[i];
		d = core::ClipStep();
		if (!x.on)
			continue;
		d.kind = core::ClipStep::NOTE;
		d.add(60);
		d.vel = x.vel;
		d.prob = x.prob;
		d.cond = core::trigToClip(x.cond);
		d.micro = x.micro;
		d.ratch = static_cast<uint8_t>(x.ratchet > 4 ? 4 : x.ratchet);
	}
	return true;
}
/// The steps of `in` in the place of those of track `t`. No Undo of its own.
inline void clipWrite(Surface& s, int t, const core::StepClip& in) {
	foret::Track& tr = s.trackData(t);
	for (foret::Step& x : tr.steps)
		x = foret::Step();
	tr.pulses = tr.rotate = 0;
	tr.length = static_cast<uint8_t>(foret::clampInt(in.length, 1, foret::kSteps));
	for (int i = 0; i < tr.length; i++) {
		const core::ClipStep& d = in.step[i];
		if (d.kind != core::ClipStep::NOTE)
			continue;
		foret::Step& x = tr.steps[i];
		x.on = 1;
		x.vel = static_cast<uint8_t>(foret::clampInt(d.vel, 1, 127));
		x.prob = static_cast<uint8_t>(d.prob > 100 ? 100 : d.prob);
		x.cond = static_cast<uint8_t>(core::clipToTrig(d.cond));
		x.micro = static_cast<int8_t>(foret::clampInt(d.micro, -foret::kMicroMax, foret::kMicroMax));
		x.ratchet = static_cast<uint8_t>(foret::clampInt(d.ratch, 1, 4));
	}
	s.trackChanged(t);
}
inline bool clipPaste(Surface& s, const core::StepClip& in) {
	if (in.empty())
		return false;
	s.keepTrack("steps pasted");
	clipWrite(s, s.track, in);
	return true;
}
/// The rhythm of a piece: its kick, snare, closed and open hats on the first track that plays each. No open
/// hat in the kit: they go with the closed ones. The other tracks stay as they are.
inline bool beatPaste(Surface& s, const core::StepClip (&in)[4], char* why, size_t whySize) {
	static constexpr int want[4] = {foret::GR_KICK, foret::GR_SNARE, foret::GR_HAT, foret::GR_OPEN};
	int roles[foret::kTracks], to[4] = {-1, -1, -1, -1};
	s.genRolesNow(roles);
	for (int k = 0; k < 4; k++)
		for (int t = 0; t < foret::kTracks && to[k] < 0; t++)
			if (roles[t] == want[k])
				to[k] = t;
	if (to[2] < 0 && to[3] >= 0)
		to[2] = to[3], to[3] = -1;
	if ((to[0] < 0 && to[1] < 0 && to[2] < 0) || in[0].empty()) {
		std::snprintf(why, whySize, "no drums in this kit");
		return false;
	}
	s.keep("rhythm of a piece");
	for (int k = 0; k < 3; k++) {
		if (to[k] < 0)
			continue;
		core::StepClip c = in[k];
		if (k == 2 && to[3] < 0)
			for (int i = 0; i < c.length; i++)
				if (c.step[i].kind != core::ClipStep::NOTE)
					c.step[i] = in[3].step[i];
		clipWrite(s, to[k], c);
	}
	if (to[3] >= 0)
		clipWrite(s, to[3], in[3]);
	return true;
}

// --- the whole pattern, or one track of it, with the mouse (core/PatternClip.hpp) -------------------
struct TrackWhole {
	foret::Track t;
};
/// Its steps and its Euclid gone; its length, its SPEED, its ENERGY mode stay.
inline void trackEmpty(foret::Track& tr) {
	for (foret::Step& x : tr.steps)
		x = foret::Step();
	tr.pulses = tr.rotate = tr.pulses2 = tr.rotate2 = 0;
	tr.accPulses = tr.accRotate = 0;
}
/// Its steps written twice. False: too long, nothing done.
inline bool trackTwice(foret::Track& tr) {
	const int n = tr.length;
	if (2 * n > foret::kSteps)
		return false;
	for (int i = 0; i < n; i++)
		tr.steps[n + i] = tr.steps[i];
	tr.length = static_cast<uint8_t>(2 * n);
	tr.pulses = 0;  // the doubled steps are written: the generator lets them be
	return true;
}
inline int patternDo(Surface& s, const core::PatternAsk& q, char* said, size_t size) {
	const int i = q.scene < 0 ? s.engine.current : foret::clampInt(q.scene, 0, foret::kPatterns - 1);
	const bool edited = i == s.engine.current, one = q.track >= 0;
	const int t = foret::clampInt(q.track, 0, foret::kTracks - 1);
	foret::Pattern& p = s.engine.patterns[i];
	auto& board = core::patternBoard<foret::Pattern>();
	auto& boardOne = core::patternBoard<TrackWhole>();
	char what[32];
	if (one)
		std::snprintf(what, sizeof(what), "%s of %s", s.names[t], session::sceneTag(i));
	else
		std::snprintf(what, sizeof(what), "PATTERN %s", session::sceneTag(i));
	int longest = 0;
	for (const foret::Track& x : p.track)
		longest = x.length > longest ? x.length : longest;
	switch (q.op) {
		case core::PT_COPY: {
			const bool done = one ? boardOne.put(p.track[t].length, [&](TrackWhole& w) { w.t = p.track[t]; })
			                      : board.put(longest, [&](foret::Pattern& w) { w = p; });
			std::snprintf(said, size, done ? "%s copied" : "%s: busy, again", what);
			return !done ? core::PD_NO : edited && (!one || t == s.track) ? core::PD_EDITED : core::PD_YES;
		}
		case core::PT_PASTE: {
			if ((one ? boardOne.steps() : board.steps()) <= 0) {
				std::snprintf(said, size, "PASTE: nothing copied yet");
				return core::PD_NO;
			}
			s.keep(one ? "track pasted" : "pattern pasted");
			const bool done = one ? boardOne.take([&](const TrackWhole& w) {
				foret::Track& to = p.track[t];
				const uint8_t kind = to.kind, emode = to.emode, legacy = to.legacy;  // the track's own
				to = w.t;
				to.kind = kind;
				to.emode = emode;
				to.legacy = legacy;
			})
			                      : board.take([&](const foret::Pattern& w) { p = w; });
			if (!done) {
				std::snprintf(said, size, "PASTE: busy, again");
				return core::PD_NO;
			}
			std::snprintf(said, size, "%s pasted", what);
			break;
		}
		case core::PT_DOUBLE: {
			bool any = false;
			for (int k = 0; k < foret::kTracks; k++)
				any = any || ((!one || k == t) && 2 * p.track[k].length <= foret::kSteps);
			if (!any) {
				std::snprintf(said, size, "DOUBLE: %d steps is the most", foret::kSteps);
				return core::PD_NO;
			}
			s.keep(one ? "track doubled" : "pattern doubled");
			for (int k = 0; k < foret::kTracks; k++)
				if (!one || k == t)
					trackTwice(p.track[k]);
			std::snprintf(said, size, "%s doubled", what);
			return core::PD_YES;
		}
		case core::PT_CLEAR:
			s.keep(one ? "track cleared" : "pattern cleared");
			for (int k = 0; k < foret::kTracks; k++)
				if (!one || k == t)
					trackEmpty(p.track[k]);
			std::snprintf(said, size, "%s cleared", what);
			break;
		default: return core::PD_NO;
	}
	if (edited)
		for (int k = 0; k < foret::kTracks; k++)
			s.trackChanged(k);
	if (s.genShaped == i)
		s.genShaped = -1;  // a GEN setting turned no longer re-shapes it
	return edited ? core::PD_EDITED : core::PD_YES;
}

}  // namespace pushforet
