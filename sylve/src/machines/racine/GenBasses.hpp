#pragma once
// (2026-12-24, lot 2412 moteurs, second list) GEN SOUND of RACINE and SPORE: the
// basses of the list (DEVIL, MONOMACH, MOTHER32, SUB 37, MBRUTE, and TAURUS as a
// Minitaur), now and then in the styles they suit. As ONDE's draw: dice of their
// own, under a law of its own (kDrawLaw5), so that a seed of before gives the
// sound of before. Styles by name; one the machine does not have never comes.
#include <cstdint>
#include <cstring>

namespace genbasses {

enum Engine : int { B_DEVIL, B_MONO, B_MOTHER, B_SUB37, B_BRUTE, B_MINITAUR, B_COUNT };

struct Die {
	uint32_t s;
	explicit Die(uint32_t seed) : s(seed ? seed : 1u) { next(); }
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(s >> 8) * (1.f / 16777216.f);
	}
	int pick(int n) {
		const int k = static_cast<int>(next() * static_cast<float>(n));
		return k < n ? k : n - 1;
	}
};

struct StyleRow {
	const char* style;
	float chance;
	int e[4];  // -1 = none; the first two twice as often
};
constexpr StyleRow kRows[] = {
	{"MENTAL", 0.4f, {B_DEVIL, B_DEVIL, B_DEVIL, B_DEVIL}},
	{"ACIDCORE", 0.45f, {B_DEVIL, B_DEVIL, B_DEVIL, B_DEVIL}},
	{"ACID", 0.3f, {B_DEVIL, B_DEVIL, B_BRUTE, -1}},
	{"ACIDSCR", 0.35f, {B_DEVIL, B_DEVIL, B_BRUTE, -1}},
	{"TRIBACID", 0.4f, {B_DEVIL, B_DEVIL, B_BRUTE, -1}},
	{"TEKNO", 0.35f, {B_BRUTE, B_DEVIL, B_MONO, B_SUB37}},
	{"TRIBE", 0.35f, {B_DEVIL, B_MONO, B_BRUTE, B_MOTHER}},
	{"HARDTEK", 0.35f, {B_BRUTE, B_DEVIL, B_MONO, B_SUB37}},
	{"HARDCORE", 0.3f, {B_BRUTE, B_DEVIL, B_MONO, -1}},
	{"HARDTECH", 0.3f, {B_BRUTE, B_SUB37, B_MONO, -1}},
	{"INDUS", 0.35f, {B_MONO, B_BRUTE, B_SUB37, -1}},
	{"DARKPSY", 0.3f, {B_MONO, B_DEVIL, B_BRUTE, B_SUB37}},
	{"DKPSY BS", 0.25f, {B_SUB37, B_MONO, B_BRUTE, -1}},
	{"HITECH", 0.3f, {B_MONO, B_DEVIL, B_BRUTE, B_SUB37}},
	{"FOREST", 0.3f, {B_MONO, B_MOTHER, B_BRUTE, -1}},
	{"GOA", 0.3f, {B_DEVIL, B_SUB37, B_MONO, B_MOTHER}},
	{"FULL-ON", 0.25f, {B_SUB37, B_DEVIL, B_MONO, -1}},
	{"PSYFULL", 0.25f, {B_SUB37, B_MOTHER, B_MINITAUR, B_MONO}},
	{"ROLLING", 0.25f, {B_SUB37, B_MOTHER, B_MINITAUR, -1}},
	{"OFFBEAT", 0.25f, {B_MINITAUR, B_SUB37, B_MOTHER, -1}},
	{"TECHNO", 0.35f, {B_MOTHER, B_SUB37, B_MINITAUR, B_MONO}},
	{"MINIMAL", 0.3f, {B_MOTHER, B_MINITAUR, B_MONO, -1}},
	{"HOUSE", 0.25f, {B_SUB37, B_MINITAUR, B_MOTHER, -1}},
	{"GARAGE", 0.25f, {B_SUB37, B_MINITAUR, -1, -1}},
	{"ELECTRO", 0.35f, {B_MONO, B_SUB37, B_BRUTE, B_MOTHER}},
	{"SYNTH", 0.3f, {B_SUB37, B_MINITAUR, B_MOTHER, B_MONO}},
	{"EBM", 0.35f, {B_SUB37, B_BRUTE, B_MINITAUR, B_MONO}},
	{"DUB", 0.25f, {B_MINITAUR, B_MINITAUR, B_MOTHER, -1}},
	{"REGGAE", 0.2f, {B_MINITAUR, B_MINITAUR, B_SUB37, -1}},
	{"FUNK", 0.25f, {B_SUB37, B_SUB37, B_MINITAUR, -1}},
	{"DUBSTEP", 0.3f, {B_SUB37, B_MONO, B_BRUTE, B_MINITAUR}},
	{"DNB", 0.25f, {B_SUB37, B_MONO, B_MINITAUR, -1}},
	{"BREAKS", 0.25f, {B_BRUTE, B_SUB37, B_DEVIL, -1}},
	{"TRANCE", 0.25f, {B_SUB37, B_DEVIL, B_MINITAUR, -1}},
	{"AMBIENT", 0.25f, {B_MOTHER, B_MONO, B_MINITAUR, -1}},
	{"PSYCHILL", 0.3f, {B_MOTHER, B_SUB37, B_MONO, B_MINITAUR}},
	{"DOWNTMPO", 0.3f, {B_SUB37, B_MOTHER, B_MINITAUR, B_MONO}},
	{"AMB CRY", 0.25f, {B_MONO, B_MOTHER, B_BRUTE, -1}},
	{"RIFF", 0.3f, {B_SUB37, B_MONO, B_BRUTE, B_DEVIL}},
	{"FREE", 0.35f, {B_MONO, B_MOTHER, B_SUB37, B_BRUTE}},
};

/// Does GEN draw one of them for `style` (its name) at `seed`? Its Engine, -1 = no.
inline int styleDraw(const char* style, uint32_t seed) {
	if (!style)
		return -1;
	for (const StyleRow& r : kRows)
		if (!std::strcmp(style, r.style)) {
			uint32_t h = 2166136261u;  // the style in the dice too (FNV-1a of its name)
			for (const char* c = style; *c; c++)
				h = (h ^ static_cast<uint8_t>(*c)) * 16777619u;
			Die d(seed ^ h ^ 0x42415353u);
			if (d.next() >= r.chance)
				return -1;
			int in[6], n = 0;
			for (int k = 0; k < 4; k++)
				for (int twice = k < 2 ? 2 : 1; twice > 0; twice--)
					if (r.e[k] >= 0)
						in[n++] = r.e[k];
			return in[d.pick(n)];
		}
	return -1;
}

/// The settings GEN leaves to the player when it draws by its common law (`draw`
/// false in Natives.hpp), chosen here among what a sound of `lead` or bass takes.
/// `put(k, value)` sets native `k` in its own units.
template <class Put>
inline void natives(int engine, bool lead, uint32_t seed, Put&& put) {
	Die d(seed ^ 0x4E424153u);
	const float a = d.next(), b = d.next(), c = d.next();
	switch (engine) {
		case B_DEVIL:
			put(0, lead ? 0.35f + 0.55f * a : 0.25f + 0.4f * a);
			put(3, b < 0.7f ? 0.f : (b < 0.85f ? 1.f : 2.f));
			put(4, lead && c < 0.35f ? 1.f : 0.f);
			break;
		case B_MONO: {  // the model; VO-6 mostly up high
			static constexpr int kBass[10] = {0, 0, 1, 3, 4, 5, 7, 7, 8, 9}, kLead[12] = {0, 1, 2, 3, 3, 4, 5, 6, 8, 9, 10, 10};
			put(0, static_cast<float>(lead ? kLead[d.pick(12)] : kBass[d.pick(10)]));
			put(4, a < 0.75f ? 0.f : 0.15f + 0.4f * b);  // Bits
			break;
		}
		case B_MOTHER:
			put(0, lead && a < 0.2f ? 1.f : 0.f);
			put(3, b < 0.75f ? 0.f : 0.06f * c);  // a vibrato under 10 cents
			put(5, c < 0.6f ? 0.f : 0.5f * b);
			break;
		case B_SUB37: {
			static constexpr int kSlope[6] = {3, 3, 3, 1, 1, 2};
			static constexpr float kDetune[8] = {0.07f, 0.07f, 0.1f, 0.05f, 0.f, 7.f, -5.f, 0.12f};
			put(1, static_cast<float>(kSlope[static_cast<int>(a * 5.999f)]));
			put(2, kDetune[static_cast<int>(b * (lead ? 7.999f : 4.999f))]);
			put(5, c < 0.6f ? 0.f : 0.6f * a);
			break;
		}
		case B_BRUTE:
			put(0, lead ? static_cast<float>(static_cast<int>(a * a * 3.999f)) : 0.f);
			put(1, b < 0.5f ? 0.1f * c : 0.2f + 0.45f * c);  // under the last quarter, where it goes wild
			break;
		case B_MINITAUR: {
			static constexpr int kWave[6] = {1, 2, 2, 3, 4, 5};
			put(5, static_cast<float>(kWave[static_cast<int>(a * 5.999f)]));
			put(0, b < 0.6f ? 0.5f : (b < 0.8f ? 0.f : 1.f));  // unison, or an octave either way
			break;
		}
		default: break;
	}
}

}  // namespace genbasses
