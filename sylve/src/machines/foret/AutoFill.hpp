#pragma once
// FORET (lot2012 foret2): AUTO FILL. Every 2, 4, 8 or 16 bars of the scene, its last beat
// (BEAT) or its whole last bar (BAR) plays a fill drawn on the fly by GEN's seed and the
// bar, in the vocabulary of GEN's style (Gen.hpp: the ends of its phrases, its rolls):
// played, never written; the pattern stays as it is. The four-on-the-floor kick of a style
// whose kick does not syncopate (PSY, TECHNO, the hard ones...) is never touched.
// The plan of a bar is plain data the engine reads (Engine::FillPlan); nothing allocated.
#include "Engine.hpp"
#include "Gen.hpp"

namespace foret {

/// PAS 1/4, Shift + encoder 7: OFF, every 2/4/8/16 bars on the last beat, on the last bar.
constexpr int kAutoFills = 9;
constexpr const char* kAutoFillSteps = "OFF|2:BEAT|4:BEAT|8:BEAT|16:BEAT|2:BAR|4:BAR|8:BAR|16:BAR";
constexpr const char* kAutoFillNames[kAutoFills] = {"OFF", "2:BEAT", "4:BEAT", "8:BEAT", "16:BEAT", "2:BAR", "4:BAR", "8:BAR", "16:BAR"};
constexpr int kAutoFillEvery[kAutoFills] = {0, 2, 4, 8, 16, 2, 4, 8, 16};
constexpr bool autoFillLong(int v) { return v >= 5 && v < kAutoFills; }

/// The fill of bar `bar` (the scene's bars) into `plan`: `roles` the tracks' (GenRole),
/// `style` GEN's, `seed` GEN's. `longFill`: the whole bar, else its last beat.
/// (lot2012 mesure2) `meter`: the rack's (core::meter::Id): the fill over a bar of its
/// steps, its last beat (the triplets of a beat of 6), its second half; 4/4 as before.
inline void autoFillPlan(Engine::FillPlan& plan, const int* roles, int style, uint32_t seed, int64_t bar, bool longFill, int meter = 0) {
	plan = Engine::FillPlan();
	const int n = barmap::steps(meter);  // 16 in 4/4
	const int lb = barmap::lastBeat(meter);  // 12
	const int half = n / 2;  // 8
	plan.len = n;
	style = style >= 0 && style < kGenStyles ? style : static_cast<int>(GS_PSY);
	const int b = static_cast<int>(bar & 0xFFFF);
	const float dk = genDice(seed, 95, b, 11), dd = genDice(seed, 95, b, 12);
	// The kind: 0 the snare builds, 1 the toms run, 2 a break, 3 a roll. CLASSIC: the
	// timpani's crescendo (a run); AMBIENT and DOWNTEMPO never break.
	int kind = static_cast<int>(dk * 4.f) & 3;
	if (style == GS_CLASSIC)
		kind = 1;
	if (kind == 2 && (style == GS_AMBIENT || style == GS_DOWNTEMPO))
		kind = 0;
	const bool kickFree = gen::kickSyncopates(style);
	const gen::StyleRolls& sr = gen::styleRolls(style);
	const int rollR = sr.chance > 0.f ? sr.r[static_cast<int>(dd * 4.f) & 3] : 2;
	const int rollShape = gen::styleRollShape(style, dd);
	int tone = -1, perc = -1, snare = -1;
	for (int t = 0; t < kTracks; t++) {
		if (roles[t] == GR_SNARE && snare < 0)
			snare = t;
		if (roles[t] == GR_TONE && tone < 0)
			tone = t;
		if (roles[t] == GR_PERC && perc < 0)
			perc = t;
	}
	if (tone < 0)
		tone = perc;
	auto put = [&](int t, int at, int vel, int ratch = 1, int shape = 0) {
		if (t < 0 || at < 0 || at >= n)
			return;
		plan.vel[t][at] = static_cast<uint8_t>(gen::clampV(vel));
		plan.ratch[t][at] = static_cast<uint8_t>(ratch < 1 ? 1 : ratch);
		plan.shape[t][at] = static_cast<uint8_t>(shape);
		plan.mute[t] = plan.mute[t] & ~(1u << at);
	};
	auto rest = [&](int t, int a0, int a1) {
		if (t < 0)
			return;
		if (roles[t] == GR_KICK && !kickFree)
			return;  // the pulse stays
		for (int at = a0; at <= a1 && at < n; at++)
			if (!plan.vel[t][at])
				plan.mute[t] = plan.mute[t] | (1u << at);
	};
	switch (kind) {
		case 0:  // the snare builds: eighths, then sixteenths, louder and louder
			if (longFill)
				for (int at = 0; at < half; at += 2)
					put(snare, at + 1, 50 + 4 * at);  // ghosts off the beat in the first half
			for (int at = longFill ? half : lb; at < n; at++)
				put(snare, at, 68 + (52 * (at - (longFill ? half : lb))) / (n - 1 - (longFill ? half : lb)), at == n - 1 ? 2 : 1);
			rest(perc == tone ? -1 : perc, lb, n - 1);
			break;
		case 1: {  // the toms run (the timpani's crescendo), the hats rest under it
			const int a0 = longFill ? half : lb;
			for (int at = a0; at < n; at++)
				put(tone, at, 70 + (50 * (at - a0)) / (n - 1 - a0));
			put(snare, n - 1, 100);
			for (int t = 0; t < kTracks; t++)
				if (roles[t] == GR_HAT || roles[t] == GR_OPEN)
					rest(t, a0, n - 1);
			break;
		}
		case 2:  // a break: all rests but the pulse, the snare struck on the beat
			for (int t = 0; t < kTracks; t++)
				if (t != snare && roles[t] != GR_KICK)
					rest(t, longFill ? half : lb, n - 1);
				else if (roles[t] == GR_KICK && kickFree) {
					rest(t, lb + 1, n - 1);
					put(t, lb, 110);
				}
			put(snare, lb, 115);
			if (longFill) {
				put(snare, half, 96);
				put(snare, half + 2, 84);
			}
			put(snare, n - 2, 90);
			break;
		default:  // a roll of the snare in the style's shape
			if (longFill)  // the off-beat of the inner beats (4/4: 6, 10; a beat of 6: its "and")
				for (int b = 1; b + 1 < core::meter::def(barmap::clampM(meter)).beats; b++) {
					const int at = core::meter::def(barmap::clampM(meter)).beatAt[b];
					put(snare, at + (barmap::ternaryAt(meter, at) ? 4 : 2), 70);
				}
			put(snare, n - 4, 90, rollR, rollShape);
			put(snare, n - 3, 96, rollR, rollShape);
			put(snare, n - 2, 104, rollR, rollShape);
			put(snare, n - 1, 116, rollR > 2 ? rollR : 2, rollShape);
			break;
	}
	plan.bar = bar;
}

}  // namespace foret
