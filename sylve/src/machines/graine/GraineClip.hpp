#pragma once
// (corrjeu) The steps of GRAINE's slot chosen in and out of the plugin's clipboard
// (core/StepClip.hpp, Duplicate + Clip). C4 = the file at its own pitch: a step's exact pitch
// (kLockSemi) is its note, LEN its ties. The cues, the sample locks and the other locks stay
// GRAINE's. Pasted, the slot's steps and LENGTH are replaced, its sound and MUTE stay. Pure C++17.
#include "PushGraine.hpp"
#include "../../core/PatternClip.hpp"
#include "../../core/StepClip.hpp"

namespace pushgraine {

inline core::StepTarget clipTarget() {
	core::StepTarget t;
	t.lo = 36;
	t.hi = 84;
	t.maxSteps = kStepsMax;
	t.pickLow = false;
	return t;
}
inline bool clipCopy(const Surface& s, core::StepClip& out, char* why, size_t whySize) {
	const Track& tr = s.seq.track[s.sel];
	const int len = clampi(tr.length, 1, kStepsMax);
	int hits = 0;
	std::snprintf(out.division, sizeof(out.division), "1/16");
	for (int i = 0; i < len; i++)
		out.step[i] = core::ClipStep();
	for (int i = 0; i < len; i++) {
		const Step& x = tr.step[i];
		if (!x.on())
			continue;
		hits++;
		core::ClipStep& d = out.step[i];
		d.kind = core::ClipStep::NOTE;
		int semi = 0;
		for (int k = 0; k < kStepLocks; k++)
			if (x.lockK[k] == kLockSemi)
				semi = static_cast<int>(std::lround(lockValue(kLockSemi, x.lockV[k])));
		if (x.cue >= 0 && s.kit.slot[x.smp >= 0 && x.smp < kSlots ? x.smp : s.sel].step(K_MODE) == M_NOTES)  // NOTES: its degree of the key
			semi += static_cast<int>(theory::degreeToSemitone(*s.scale, x.cue - kNoteCue0));
		d.add(clampi(60 + semi, 0, 127));
		d.vel = static_cast<uint8_t>(clampi(x.vel, 1, 127));
		d.prob = x.prob;
		d.cond = core::trigToClip(x.cond);
		d.micro = static_cast<int8_t>(x.micro / 10);
		d.ratch = static_cast<uint8_t>(clampi(x.retrig, 1, 4));
		for (int k = 1; k < x.len && i + k < len && !tr.step[i + k].on(); k++)
			out.step[i + k].kind = core::ClipStep::TIE;
		if (x.slide && i > 0)
			out.step[i - 1].slide = 1;
	}
	out.length = hits || out.edit ? len : 0;
	if (!out.length && whySize)
		std::snprintf(why, whySize, "slot %d has no step", s.sel + 1);
	return out.length > 0;
}
inline bool clipPaste(Surface& s, const core::StepClip& in) {
	if (in.empty())
		return false;
	s.keep(in.edit ? "T%d notes" : "T%d steps pasted", s.sel + 1);
	Track& tr = s.seq.track[s.sel];
	const Track was = tr;
	const int many = in.edit ? clampi(in.length, 1, kStepsMax) : kStepsMax;
	for (int i = 0; i < many; i++)
		if (!in.back(i, was.length))
			tr.step[i] = Step();
	tr.length = static_cast<uint8_t>(clampi(in.length, 1, kStepsMax));
	for (int i = 0; i < tr.length; i++) {
		const core::ClipStep& d = in.step[i];
		if (d.kind != core::ClipStep::NOTE || !d.count)
			continue;
		Step& x = tr.step[i];
		if (const int b = in.base(d, kStepsMax); b >= 0)
			x = was.step[b];
		if (in.sets(d, core::ClipStep::T_VEL) || !x.on())
			x.vel = static_cast<uint8_t>(clampi(d.vel, 1, 127));
		if (in.sets(d, core::ClipStep::T_PROB))
			x.prob = static_cast<uint8_t>(d.prob > 100 ? 100 : d.prob);
		if (in.sets(d, core::ClipStep::T_COND))
			x.cond = static_cast<uint8_t>(core::clipToTrig(d.cond));
		if (in.sets(d, core::ClipStep::T_MICRO))
			x.micro = static_cast<int8_t>(clampi(d.micro * 10, -kMicroMax, kMicroMax));
		if (in.sets(d, core::ClipStep::T_RATCH))
			x.retrig = static_cast<uint8_t>(clampi(d.ratch, 1, 4));
		x.slide = i > 0 && in.step[i - 1].slide ? 1 : 0;
		int n = 1;
		while (i + n < tr.length && in.step[i + n].kind == core::ClipStep::TIE)
			n++;
		if (n > 1)
			x.len = static_cast<uint8_t>(n);
		else if (x.len > 1)
			x.len = 0;
		const int semi = d.highest() - 60;
		if (in.edit && !in.sets(d, core::ClipStep::T_NOTE)) {
		}
		else if (semi || in.edit) {
			if (s.kit.slot[x.smp >= 0 && x.smp < kSlots ? x.smp : s.sel].step(K_MODE) == M_NOTES)
				x.cue = -1;  // the whole pitch is in the lock
			x.lockSlot(kLockSemi, lockQuant(kLockSemi, static_cast<float>(semi)));
		}
	}
	s.dirty = true;
	return true;
}

// --- the whole pattern (the eight tracks), or one track of it, with the mouse (core/PatternClip.hpp) -----
struct TrackWhole {
	graine::Track t;
};
inline int patternDo(Surface& s, const core::PatternAsk& q, char* said, size_t size) {
	const bool live = q.scene < 0 || q.scene == s.sceneNow;
	if (q.scene >= kScenes)
		return core::PD_NO;
	const bool one = q.track >= 0;
	const int track = clampi(q.track, 0, kSlots - 1), shown = live ? s.sceneNow : q.scene;
	char what[32], tag[8] = "";
	if (shown >= 0)
		std::snprintf(tag, sizeof(tag), " %s", session::sceneTag(shown));
	if (one)
		std::snprintf(what, sizeof(what), "TRACK %d%s", track + 1, tag);
	else
		std::snprintf(what, sizeof(what), "PATTERN%s", tag);
	graine::Scene* sc = live ? nullptr : &s.scene[q.scene];
	if (sc && !sc->used && q.op != core::PT_PASTE) {
		std::snprintf(said, size, "SCENE %s: empty", session::sceneTag(q.scene));
		return core::PD_NO;
	}
	graine::Seq& seq = sc ? sc->seq : s.seq;
	auto mine = [&](int t) { return !one || t == track; };
	auto put = [&](graine::Track& to, const graine::Track& from) {
		const bool mute = to.mute;  // the track's own
		to = from;
		to.mute = mute;
	};
	auto& board = core::patternBoard<graine::Seq>();
	auto& boardOne = core::patternBoard<TrackWhole>();
	switch (q.op) {
		case core::PT_COPY: {
			int longest = 1;
			for (const graine::Track& t : seq.track)
				longest = t.length > longest ? t.length : longest;
			const bool done = one ? boardOne.put(seq.track[track].length, [&](TrackWhole& w) { w.t = seq.track[track]; })
			                      : board.put(longest, [&](graine::Seq& w) { w = seq; });
			std::snprintf(said, size, done ? "%s copied" : "%s: busy, again", what);
			return !done ? core::PD_NO : live && (!one || track == s.sel) ? core::PD_EDITED : core::PD_YES;
		}
		case core::PT_PASTE: {
			if ((one ? boardOne.steps() : board.steps()) <= 0) {
				std::snprintf(said, size, "PASTE: nothing copied yet");
				return core::PD_NO;
			}
			s.keepText(one ? "track pasted" : "pattern pasted");
			if (sc && !sc->used) {  // an empty scene: the sounds that play, with these notes
				sc->used = true;
				s.keepInto(*sc);
				if (!sc->name[0])
					std::snprintf(sc->name, sizeof(sc->name), "GRAIN%s", session::sceneTag(q.scene));
				if (one)
					for (graine::Track& t : sc->seq.track)
						for (graine::Step& x : t.step)
							x = graine::Step();
			}
			const bool done = one ? boardOne.take([&](const TrackWhole& w) { put(seq.track[track], w.t); })
			                      : board.take([&](const graine::Seq& w) {
				for (int t = 0; t < kSlots; t++)
					put(seq.track[t], w.track[t]);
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
			for (int t = 0; t < kSlots; t++)
				any = any || (mine(t) && 2 * seq.track[t].length <= kStepsMax);
			if (!any) {
				std::snprintf(said, size, "DOUBLE: %d steps is the most", kStepsMax);
				return core::PD_NO;
			}
			s.keepText(one ? "track doubled" : "pattern doubled");
			for (int t = 0; t < kSlots; t++) {
				graine::Track& tr = seq.track[t];
				const int n = tr.length;
				if (!mine(t) || 2 * n > kStepsMax)
					continue;
				for (int i = 0; i < n; i++)
					tr.step[n + i] = tr.step[i];
				tr.length = static_cast<uint8_t>(2 * n);
			}
			std::snprintf(said, size, "%s doubled", what);
			break;
		}
		case core::PT_CLEAR:
			s.keepText(one ? "track cleared" : "pattern cleared");
			for (int t = 0; t < kSlots; t++)
				if (mine(t))
					for (graine::Step& x : seq.track[t].step)
						x = graine::Step();
			std::snprintf(said, size, "%s cleared", what);
			break;
		default: return core::PD_NO;
	}
	s.dirty = true;
	return live ? core::PD_EDITED : core::PD_YES;
}

}  // namespace pushgraine
