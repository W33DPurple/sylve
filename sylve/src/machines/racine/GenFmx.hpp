#pragma once
// (lot 0812F gensons, ANALYSE_0712 a_fabrication n° 9) GEN SOUND of RACINE and
// SPORE draws the settings of lot 0812D modfm too: FM RATIO (FM From FORET,
// the kick opening a harmonic FM), F.FM (only where it bites: the 303, LADDER,
// ACID) and P.ENV / P.TIME (the zap of the body). Dosed by the genre of the
// style (core/Genre.hpp, by its name): rare and light in the chill ones (PSYCHILL,
// AMBIENT, DUB, DOWNTEMPO), more in the psy and techno ones, most in MENTAL
// (acid, tekno, hardtek, hardcore). MUTATE nudges them a little, only those
// already on (it never switches one on or off).
// Pure, nothing allocated; the dice are the caller's, of their own (a draw of
// before keeps its other settings to the bit). The arrays are a sound's
// Son::fm[FS_COUNT] and Son::fmx[FX_COUNT] (RACINE's and SPORE's are laid out
// alike: static_assert at the callers).
#include "../../core/AudioFm.hpp"
#include "../../core/Genre.hpp"

#include <cmath>
#include <cstdint>

namespace racine {
namespace genfmx {

// The slots, as Son.hpp lays them out (checked by the callers).
constexpr int kFrom = 0, kAmt = 1, kTone = 2;
constexpr int kRatio = 0, kNorm = 1, kFfm = 2, kPenv = 3, kPtime = 4, kFast = 5;

/// The dose of a style: how often and how far.
struct Dose {
	float ratio;  // the chance of a RATIO FM (FM From FORET)
	float ffm;    // the chance of F.FM (where it bites)
	float penv;   // the chance of P.ENV
	float depth;  // 0..1, how far the amounts go
};
enum DoseClass { DC_CHILL, DC_CLUB, DC_PSY, DC_MENTAL, DC_COUNT };
constexpr Dose kDoses[DC_COUNT] = {
    {0.03f, 0.06f, 0.04f, 0.f},    // CHILL: now and then, light
    {0.10f, 0.20f, 0.12f, 0.3f},   // CLUB (and FREE)
    {0.25f, 0.35f, 0.25f, 0.6f},   // PSY, FOREST, DARK, GOA, TECHNO
    {0.35f, 0.60f, 0.45f, 1.f},    // MENTAL: acid, tekno, hardtek, hardcore
};
inline int doseClass(uint32_t genres) {
	using namespace core;
	if (genres & genreBit(G_MENTAL))
		return DC_MENTAL;
	if (genres & (genreBit(G_PSY) | genreBit(G_FOREST) | genreBit(G_DARK) | genreBit(G_GOA) | genreBit(G_TECHNO)))
		return DC_PSY;
	if (genres & (genreBit(G_PSYCHILL) | genreBit(G_AMBIENT) | genreBit(G_DUB) | genreBit(G_DOWNTEMPO)))
		return DC_CHILL;
	return DC_CLUB;
}
inline int doseClassOfStyle(const char* styleName) {
	// SPORE's "PSYCH BS" is its psychill bass (the rule reads PSY in it)
	if (styleName && styleName[0] == 'P' && styleName[1] == 'S' && styleName[2] == 'Y' && styleName[3] == 'C' && styleName[4] == 'H')
		return DC_CHILL;
	return doseClass(core::genreOfStyle(styleName));
}

/// The dice (xorshift, 0..1), seeded by the caller.
struct Dice {
	uint32_t s;
	explicit Dice(uint32_t seed) : s(seed ? seed : 0x6E4F4D58u) {}
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(s >> 8) / 16777216.f;
	}
	float range(float lo, float hi) { return lo + (hi - lo) * next(); }
};

/// The ratios a bass takes, the commonest first: 2, 1, 3, 1/2 (core::kFmRatioNames).
constexpr int kRatioPick[4] = {4, 2, 5, 1};
constexpr float kRatioWeight[4] = {0.45f, 0.3f, 0.15f, 0.1f};

/// Draws into `fm` / `fmx` (at their defaults: the caller reset them) for a
/// sound of dose class `dc`; `ffmBites` = the sound's F.FM is heard (the 303,
/// LADDER, ACID); `self` = the machine (core::FMF_RACINE / FMF_SPORE).
/// Returns a mask of what it drew (1 RATIO, 2 F.FM, 4 P.ENV).
inline int draw(int dc, bool ffmBites, int self, uint32_t seed, float* fm, float* fmx) {
	const Dose& d = kDoses[dc < 0 || dc >= DC_COUNT ? DC_CLUB : dc];
	Dice x(seed);
	int drew = 0;
	// Each its own die first: what one draws does not move the others' chances.
	const float dRatio = x.next(), dFfm = x.next(), dPenv = x.next();
	if (dRatio < d.ratio && self != core::FMF_FORET) {
		float w = x.next(), acc = 0.f;
		int pick = kRatioPick[0];
		for (int k = 0; k < 4; k++) {
			acc += kRatioWeight[k];
			if (w < acc) {
				pick = kRatioPick[k];
				break;
			}
		}
		fm[kFrom] = static_cast<float>(core::FMF_FORET);
		fmx[kRatio] = static_cast<float>(pick);
		// FM Amt: a deviation of 2 a^2, at most 25 % of the note in MENTAL, 8 % in the chill ones
		fm[kAmt] = x.range(0.10f, 0.20f + 0.15f * d.depth);
		fm[kTone] = x.range(0.25f, 0.55f);  // 450 Hz .. 1.6 kHz: the kick's body opens it, not its click
		drew |= 1;
	}
	if (dFfm < d.ffm && ffmBites) {
		fmx[kFfm] = x.range(0.10f, 0.20f + 0.35f * d.depth);  // 55 % at most (the +3 dB of crest was at 80 %)
		drew |= 2;
	}
	if (dPenv < d.penv) {
		// Mostly down into the note (the zap), a fall up now and then; 3 to 16 semitones
		// (22 sent SPORE's TECHNO to its 10 V guard).
		const float amt = x.range(0.08f, 0.14f + 0.30f * d.depth);
		fmx[kPenv] = x.next() < 0.85f ? amt : -amt;
		fmx[kPtime] = x.range(0.10f, 0.25f + 0.10f * d.depth);  // 9 .. 35 ms (-60 dB): a blip, not a laser
		drew |= 4;
	}
	return drew;
}

/// MUTATE: the settings already on moved at most `amount` x 5 % of their
/// travel (P.ENV keeps its sign, nothing goes off or on). `h` the caller's seed.
inline void mutate(uint32_t h, float amount, float* fm, float* fmx) {
	Dice x(h);
	const float a = 0.05f * (amount < 0.f ? 0.f : amount > 1.f ? 1.f : amount);
	auto clamp = [](float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; };
	const float r1 = 2.f * x.next() - 1.f, r2 = 2.f * x.next() - 1.f, r3 = 2.f * x.next() - 1.f, r4 = 2.f * x.next() - 1.f;
	if (fmx[kFfm] > 0.f)
		fmx[kFfm] = clamp(fmx[kFfm] + r1 * a, 0.01f, 1.f);
	if (fmx[kPenv] != 0.f) {
		const float s = fmx[kPenv] > 0.f ? 1.f : -1.f;
		fmx[kPenv] = s * clamp(std::fabs(fmx[kPenv]) + r2 * 2.f * a, 0.01f, 1.f);
		fmx[kPtime] = clamp(fmx[kPtime] + r3 * a, 0.f, 1.f);
	}
	if (fmx[kRatio] >= 0.5f && fm[kAmt] > 0.f)
		fm[kAmt] = clamp(fm[kAmt] + r4 * a, 0.01f, 1.f);
}

}  // namespace genfmx
}  // namespace racine
