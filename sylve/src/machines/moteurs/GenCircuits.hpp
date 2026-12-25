#pragma once
// (lot 2512, circuits) GEN SOUND of SPORE: BLIPPOO, PUNK, SPELL and MOUTH now and
// then in the styles they suit. As GenOscillos.hpp: dice of their own, under a law
// of its own (kDrawLaw8), so that a seed of before gives the sound of before.
#include <cstdint>
#include <cstring>
#include "../racine/GenMoteurs.hpp"

namespace gencircuits {

enum Engine : int { C_BLIPPOO, C_PUNK, C_SPELL, C_MOUTH, C_COUNT };

struct StyleRow {
	const char* style;
	float chance;
	int e[4];  // -1 = none; the first twice as often
};
constexpr StyleRow kRows[] = {
	{"DARKPSY", 0.22f, {C_BLIPPOO, C_SPELL, C_MOUTH, -1}}, {"HITECH", 0.25f, {C_BLIPPOO, C_SPELL, C_PUNK, C_MOUTH}},
	{"GOA", 0.12f, {C_PUNK, C_SPELL, -1, -1}},             {"TEKNO", 0.2f, {C_PUNK, C_SPELL, C_MOUTH, -1}},
	{"HARDCORE", 0.15f, {C_PUNK, C_MOUTH, -1, -1}},        {"INDUS", 0.25f, {C_BLIPPOO, C_PUNK, C_MOUTH, C_SPELL}},
	{"ACIDSCR", 0.08f, {C_PUNK, -1, -1, -1}},              {"AMB CRY", 0.15f, {C_BLIPPOO, C_SPELL, -1, -1}},
	{"FULL-ON", 0.12f, {C_SPELL, C_PUNK, -1, -1}},         {"FOREST", 0.25f, {C_BLIPPOO, C_BLIPPOO, C_SPELL, -1}},
	{"TRIBE", 0.18f, {C_PUNK, C_MOUTH, C_BLIPPOO, -1}},    {"HARDTEK", 0.2f, {C_PUNK, C_SPELL, C_MOUTH, -1}},
	{"HARDTECH", 0.12f, {C_PUNK, C_MOUTH, -1, -1}},        {"PSYCHILL", 0.15f, {C_BLIPPOO, C_SPELL, -1, -1}},
	{"DOWNTMPO", 0.12f, {C_SPELL, C_BLIPPOO, -1, -1}},     {"RIFF", 0.15f, {C_PUNK, C_BLIPPOO, C_SPELL, -1}},
	{"ELECTRO", 0.2f, {C_SPELL, C_MOUTH, C_PUNK, -1}},     {"FREE", 0.25f, {C_BLIPPOO, C_PUNK, C_SPELL, C_MOUTH}},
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
			genmoteurs::Die d(seed ^ h ^ 0x43495243u);
			if (d.next() >= r.chance)
				return -1;
			int in[5], n = 0;
			for (int k = 0; k < 4; k++)
				for (int twice = k == 0 ? 2 : 1; twice > 0; twice--)
					if (r.e[k] >= 0)
						in[n++] = r.e[k];
			return in[static_cast<int>(d.next() * static_cast<float>(n) * 0.99999f)];
		}
	return -1;
}

/// The tones and the natives of a drawn sound, in the zone that plays: the peaks on
/// low harmonics, the octaves of PUNK, the words sung and little bent.
/// `tone(1 | 2, value)`, `put(k, value)` in the native's own units.
template <class Tone, class Put>
inline void settings(int engine, uint32_t seed, Tone&& tone, Put&& put) {
	genmoteurs::Die d(seed ^ 0x43495244u);
	const float a = d.next(), b = d.next(), c = d.next(), e = d.next();
	auto of = [](const auto& list, float x) { return static_cast<float>(list[static_cast<int>(x * static_cast<float>(sizeof(list) / sizeof(list[0])) * 0.99999f)]); };
	switch (engine) {
		case C_BLIPPOO: {
			static constexpr int kPeak[] = {1, 1, 2, 2, 3, 4}, kGap[] = {1, 1, 2, 2, 3, 4, 5};
			tone(1, 0.2f + 0.55f * a);
			tone(2, 0.15f + 0.6f * b);
			put(0, of(kPeak, c));
			put(1, of(kGap, e));
			put(5, d.next() < 0.6f ? 0.f : 0.3f + 0.6f * d.next());
			break;
		}
		case C_PUNK: {
			static constexpr float kAway[] = {0.08f, 0.15f, 7.f, 12.f, -12.f, 5.f};
			tone(1, 0.5f + 0.35f * a);
			tone(2, b < 0.4f ? 0.f : 0.4f + 0.6f * c);
			put(1, d.next() < 0.85f ? 1.f : 0.f);  // OCTAVES; ALL walks the undertones
			put(2, of(kAway, e));
			break;
		}
		default: {
			const bool spell = engine == C_SPELL;
			tone(1, 0.32f + 0.36f * a);
			tone(2, spell ? (b < 0.6f ? 0.f : 0.15f + 0.35f * c) : 0.3f + 0.4f * b);
			put(0, static_cast<float>(static_cast<int>(e * 15.999f)));
			const float r = d.next();
			put(1, r < 0.6f ? 0.f : (r < 0.75f ? 2.f : (r < 0.9f ? 3.f : 4.f)));  // SING, PHRASE, RANDOM, LOOP
			if (!spell)
				put(4, d.next() < 0.6f ? 0.f : 0.4f * d.next());
			put(spell ? 4 : 5, d.next() < 0.8f ? 0.f : 0.5f * d.next());  // Breath
			break;
		}
	}
}

}  // namespace gencircuits
