#pragma once
// (corrjeu) The steps of FORET's track selected in and out of the plugin's clipboard
// (core/StepClip.hpp, Duplicate + Clip). A track of FORET is a RHYTHM: copied, each hit is
// a C4 with its velocity, PROB, condition, micro-timing and roll; pasted, each note is a hit
// (its pitch and its length are left out), the Euclid of the track off. The locks, the
// sound and the other tracks stay. Pure C++17.
#include "PushForet.hpp"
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

}  // namespace pushforet
