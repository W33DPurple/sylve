#pragma once
// VEL>VOL (lot 24): what the force of a note does to its level, one law for every machine that has
// the setting (RACINE, SPORE). Pure C++17, no Rack header.
//
// The force used to feed only the accent: a ghost note played as loud as a hard one (0.1 to 1.5 dB
// between velocity 13 and an accent on RACINE, 1.4 to 2.7 dB on SPORE). The setting is a percentage:
//   0 %     nothing moves (every sound of before, to the bit)
//   35 %    a fresh bass: a ghost step (velocity 40) 5.6 dB under a plain one, an accent 2.2 dB over
//   45 %    a fresh lead: 7.2 dB under, 2.8 dB over
//   100 %   15.9 dB under, 6.2 dB over
// A plain step of the sequencer (velocity 100: force 0.7) keeps the level it had, whatever the setting.
//
// How to use it: a Follower a voice, asked once a sample with the setting, the force of the note
// (0..1) and whether a note starts; it gives the gain (process) and, for the sources whose force is
// not heard in their timbre, how far one of their controls opens (tone).
#include <algorithm>
#include <cmath>

namespace core {
namespace velvol {

constexpr float kFreshBass = 0.35f, kFreshLead = 0.45f;
/// The force that keeps its level: a plain step (Sequencer: 0.7 x its velocity, an accent 1).
constexpr float kPlain = 0.7f;
constexpr float kSoftest = 0.05f;  // under it no softer: a note asked is a note heard

/// The gain of a note of force `force` (0..1) at VEL>VOL `amount` (0..1).
inline float gain(float amount, float force) {
	if (!(amount > 0.f))
		return 1.f;
	return std::pow(std::min(1.f, std::max(kSoftest, force)) / kPlain, 2.f * std::min(1.f, amount));
}
/// How far a control of the source goes with the force: +-0.2 of its travel from a fresh bass's
/// amount up, less under it; 0 for a plain step.
inline float toneShift(float amount, float force) {
	if (!(amount > 0.f))
		return 0.f;
	const float f = std::min(1.f, std::max(0.f, force));
	const float way = f >= kPlain ? (f - kPlain) / (1.f - kPlain) : (f - kPlain) / kPlain;
	return 0.2f * std::min(1.f, amount / kFreshBass) * way;
}

struct Follower {
	float now = 1.f, to = 1.f;            // the gain
	float tone = 0.f, toneTo = 0.f;       // the shift of a control
	float force = kPlain, forceAt = -1.f, amountAt = -1.f;
	/// One sample. `trigger`: a note starts here, of force `f` (kept to the end of its tail);
	/// `fresh`: the voice starts from silence (the gain at once, else over 1 ms, 5 ms when `slide`).
	float process(float amount, float f, bool trigger, bool fresh, bool slide, float dt) {
		if (trigger || fresh)
			force = f;
		if (!(amount > 0.f) && now == 1.f && tone == 0.f) {
			amountAt = -1.f;
			return 1.f;
		}
		if (amount != amountAt || force != forceAt) {
			amountAt = amount;
			forceAt = force;
			to = gain(amount, force);
			toneTo = toneShift(amount, force);
			slow = slide && trigger;
		}
		if (fresh) {
			now = to;
			tone = toneTo;
		}
		else if (now != to || tone != toneTo) {
			const float c = std::min(1.f, dt * (slow ? 200.f : 1000.f));
			now += (to - now) * c;
			tone += (toneTo - tone) * c;
			if (std::fabs(to - now) < 1e-5f)
				now = to;
			if (std::fabs(toneTo - tone) < 1e-5f)
				tone = toneTo;
		}
		return now;
	}
	bool slow = false;
};

}  // namespace velvol
}  // namespace core
