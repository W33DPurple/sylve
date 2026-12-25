#pragma once
// (2026-12-25, lot 2412 moteurs 4) GEN SOUND of RACINE and SPORE: TRAVELER and CS-30 now
// and then in the styles they suit. As GenBasses.hpp: dice of their own, under a law of
// its own (kDrawLaw8 in RACINE, kDrawLaw9 in SPORE), so that a seed of before gives the sound of before.
#include "GenBasses.hpp"

namespace genvintage {

enum Engine : int { V_TRAVELER, V_CS30, V_COUNT };

struct StyleRow {
	const char* style;
	float chance, traveler;  // one of the two at all; then TRAVELER rather than CS-30
};
constexpr StyleRow kRows[] = {
	{"TEKNO", 0.14f, 0.4f},    {"TRIBE", 0.18f, 0.6f},    {"HARDTEK", 0.12f, 0.4f}, {"HARDTECH", 0.1f, 0.4f}, {"INDUS", 0.18f, 0.3f},
	{"DARKPSY", 0.18f, 0.4f},  {"DKPSY BS", 0.1f, 0.4f},  {"HITECH", 0.15f, 0.3f},  {"FOREST", 0.2f, 0.6f},   {"GOA", 0.18f, 0.5f},
	{"FULL-ON", 0.12f, 0.4f},  {"TECHNO", 0.16f, 0.5f},   {"MINIMAL", 0.16f, 0.6f}, {"HOUSE", 0.14f, 0.6f},   {"ELECTRO", 0.2f, 0.5f},
	{"SYNTH", 0.2f, 0.5f},     {"EBM", 0.18f, 0.3f},      {"DUB", 0.12f, 0.7f},     {"REGGAE", 0.12f, 0.8f},  {"FUNK", 0.16f, 0.6f},
	{"DUBSTEP", 0.14f, 0.2f},  {"DNB", 0.12f, 0.4f},      {"BREAKS", 0.14f, 0.5f},  {"TRANCE", 0.1f, 0.4f},   {"AMBIENT", 0.2f, 0.6f},
	{"PSYCHILL", 0.22f, 0.6f}, {"DOWNTMPO", 0.2f, 0.7f},  {"AMB CRY", 0.2f, 0.5f},  {"RIFF", 0.18f, 0.5f},    {"FREE", 0.2f, 0.5f},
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
			genbasses::Die d(seed ^ h ^ 0x56494E54u);
			if (d.next() >= r.chance)
				return -1;
			return d.next() < r.traveler ? V_TRAVELER : V_CS30;
		}
	return -1;
}

/// The tones and natives of a drawn sound: the intervals whole, the band never shut.
/// `tone(1 | 2, value)`, `put(k, value)` in the native's own units.
template <class Tone, class Put>
inline void settings(int engine, bool lead, uint32_t seed, Tone&& tone, Put&& put) {
	genbasses::Die d(seed ^ 0x56494E55u);
	const float a = d.next(), b = d.next(), c = d.next(), e = d.next(), f = d.next(), g = d.next();
	if (engine == V_TRAVELER) {
		static constexpr float kAway[6] = {0.f, 0.f, 0.f, 12.f, 7.f, -12.f};
		static constexpr float kWave[5] = {0.25f, 0.5f, 0.75f, 1.f, 0.62f};
		tone(1, kWave[d.pick(5)]);
		tone(2, b < 0.4f ? 0.f : 0.4f + 0.5f * a);
		put(0, lead ? 0.2f + 0.5f * c : 0.35f * c);  // a bass keeps its bottom
		put(1, kAway[d.pick(lead ? 5 : 4)]);
		put(2, lead && e < 0.25f ? 0.3f + 0.5f * f : 0.f);
		put(3, e > 0.8f ? 0.15f + 0.3f * f : 0.f);
		put(4, g < 0.7f ? 0.f : (lead ? 0.5f : 0.2f) * f);
		put(5, 0.05f + 0.4f * a);
		return;
	}
	// one filter keeps the note (LP), the other speaks beside it
	static constexpr float kSpeak[4] = {1.f, 1.f, 0.f, 2.f};
	tone(1, a);
	tone(2, 0.45f + 0.5f * b);
	const bool series = lead && f < 0.25f;
	put(0, series ? 2.f : (f < 0.6f ? 1.f : 0.f));
	put(1, 0.f);
	put(2, series ? 1.f : kSpeak[d.pick(4)]);
	put(3, series ? -0.5f - c : 0.5f + 2.3f * c);
	put(4, e < 0.55f ? -0.3f - 0.6f * g : 0.2f + 0.6f * g);
	put(5, lead && d.next() < 0.2f ? 0.3f + 0.5f * d.next() : 0.f);
}

}  // namespace genvintage
