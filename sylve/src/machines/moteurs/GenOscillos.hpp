#pragma once
// (2026-12-24, lot 2412 moteurs 2) GEN SOUND of RACINE and SPORE: the digital and
// complex oscillators of src/machines/moteurs, now and then in the styles they
// suit. As racine/GenMoteurs.hpp: dice of their own, under a law of its own
// (kDrawLaw6), so that a seed of before gives the sound of before to the bit.
#include <cstdint>
#include <cstring>
#include "../racine/GenMoteurs.hpp"

namespace genoscillos {

enum Engine : int { O_MACRO, O_MACROB, O_LOQUEL, O_MANIS, O_CURSUS, O_HERTZ, O_PISTON, O_SHIFTER, O_CLUSTER, O_COUNT };

struct StyleRow {
	const char* style;
	float chance;
	int e[5];  // -1 = none; the first two twice as often
};
constexpr StyleRow kRows[] = {
	// the leads (SPORE)
	{"DARKPSY", 0.45f, {O_HERTZ, O_SHIFTER, O_MACROB, O_LOQUEL, O_CURSUS}}, {"HITECH", 0.45f, {O_SHIFTER, O_MACROB, O_HERTZ, O_MACRO, O_PISTON}},
	{"GOA", 0.35f, {O_PISTON, O_HERTZ, O_MACROB, O_MACRO, O_LOQUEL}}, {"TEKNO", 0.35f, {O_MANIS, O_MACROB, O_LOQUEL, O_SHIFTER, O_MACRO}},
	{"HARDCORE", 0.35f, {O_MANIS, O_MACROB, O_SHIFTER, O_LOQUEL, -1}}, {"INDUS", 0.45f, {O_MANIS, O_SHIFTER, O_CURSUS, O_HERTZ, O_MACROB}},
	{"ACIDSCR", 0.15f, {O_MACROB, O_LOQUEL, O_MANIS, -1, -1}}, {"AMB CRY", 0.4f, {O_MACROB, O_PISTON, O_CURSUS, O_MACRO, O_HERTZ}},
	{"FULL-ON", 0.3f, {O_PISTON, O_MACROB, O_HERTZ, O_MACRO, -1}}, {"FOREST", 0.45f, {O_HERTZ, O_MACROB, O_CURSUS, O_SHIFTER, O_LOQUEL}},
	{"TRIBE", 0.35f, {O_MACROB, O_LOQUEL, O_MANIS, O_MACRO, O_HERTZ}}, {"HARDTEK", 0.35f, {O_MACRO, O_MANIS, O_MACROB, O_SHIFTER, O_LOQUEL}},
	{"HARDTECH", 0.3f, {O_MANIS, O_LOQUEL, O_MACROB, O_PISTON, -1}}, {"PSYCHILL", 0.4f, {O_PISTON, O_CURSUS, O_MACROB, O_MACRO, O_HERTZ}},
	{"DOWNTMPO", 0.35f, {O_CURSUS, O_PISTON, O_MACROB, O_MACRO, O_LOQUEL}}, {"RIFF", 0.45f, {O_SHIFTER, O_HERTZ, O_PISTON, O_MACROB, O_LOQUEL}},
	// the basses (RACINE, and SPORE's bass styles): those that keep their bottom
	{"ROLLING", 0.2f, {O_LOQUEL, O_CURSUS, O_MACRO, -1, -1}}, {"PSYFULL", 0.2f, {O_LOQUEL, O_CURSUS, O_MANIS, -1, -1}},
	{"DKPSY BS", 0.3f, {O_LOQUEL, O_MANIS, O_CURSUS, O_MACRO, -1}}, {"OFFBEAT", 0.2f, {O_LOQUEL, O_CURSUS, O_MACRO, -1, -1}},
	{"TECHNO", 0.3f, {O_LOQUEL, O_MANIS, O_MACRO, O_CURSUS, -1}}, {"HOUSE", 0.2f, {O_CURSUS, O_LOQUEL, O_MACRO, -1, -1}},
	{"GARAGE", 0.25f, {O_LOQUEL, O_CURSUS, O_MANIS, -1, -1}}, {"UKFUNKY", 0.25f, {O_CURSUS, O_LOQUEL, O_MACRO, -1, -1}},
	{"ELECTRO", 0.3f, {O_LOQUEL, O_CURSUS, O_MACRO, O_MANIS, -1}}, {"SYNTH", 0.15f, {O_MACRO, O_CURSUS, -1, -1, -1}},
	{"EBM", 0.3f, {O_MANIS, O_LOQUEL, O_MACRO, -1, -1}}, {"TRIBACID", 0.2f, {O_LOQUEL, O_MANIS, O_MACRO, -1, -1}},
	{"DUBSTEP", 0.4f, {O_MANIS, O_MANIS, O_LOQUEL, O_CURSUS, -1}}, {"DNB", 0.35f, {O_MANIS, O_LOQUEL, O_CURSUS, O_MACRO, -1}},
	{"BREAKS", 0.25f, {O_MANIS, O_LOQUEL, O_MACRO, -1, -1}}, {"TRANCE", 0.2f, {O_LOQUEL, O_MACRO, -1, -1, -1}},
	{"MINIMAL", 0.25f, {O_CURSUS, O_LOQUEL, O_MACRO, -1, -1}}, {"BOUNCE", 0.25f, {O_LOQUEL, O_MACRO, O_MANIS, -1, -1}},
	{"FREE", 0.4f, {O_CURSUS, O_LOQUEL, O_MANIS, O_MACRO, -1}},
};

/// Does GEN draw one of them for `style` (its name) at `seed`? Its Engine, -1 =
/// no. `has` (a mask of Engine): those of the machine.
inline int styleDraw(const char* style, uint32_t seed, uint32_t has) {
	if (!style)
		return -1;
	for (const StyleRow& r : kRows)
		if (!std::strcmp(style, r.style)) {
			uint32_t h = 2166136261u;  // the style in the dice too (FNV-1a of its name)
			for (const char* c = style; *c; c++)
				h = (h ^ static_cast<uint8_t>(*c)) * 16777619u;
			genmoteurs::Die d(seed ^ h ^ 0x4F534349u);
			if (d.next() >= r.chance)
				return -1;
			int in[8], n = 0;
			for (int k = 0; k < 5; k++)
				for (int twice = k < 2 ? 2 : 1; twice > 0; twice--)
					if (r.e[k] >= 0 && (has >> r.e[k]) & 1u)
						in[n++] = r.e[k];
			return n ? in[static_cast<int>(d.next() * static_cast<float>(n) * 0.99999f)] : -1;
		}
	return -1;
}

/// (lot 2412 moteurs 3) Law 7: where laws 4 to 6 drew nothing, CLUSTER in the styles
/// that hold a chord or a drone. O_CLUSTER or -1.
inline int clusterDraw(const char* style, uint32_t seed) {
	static constexpr const char* const kIn[] = {"AMB CRY", "PSYCHILL", "DOWNTMPO", "FOREST", "GOA", "FULL-ON", "RIFF", "INDUS", "HOUSE", "GARAGE", "SYNTH", "TRANCE", "MINIMAL", "FREE"};
	for (int i = 0; style && i < static_cast<int>(sizeof(kIn) / sizeof(kIn[0])); i++)
		if (!std::strcmp(style, kIn[i])) {
			genmoteurs::Die d(seed ^ 0x434C5553u ^ static_cast<uint32_t>(i) * 2654435761u);
			return d.next() < 0.14f ? static_cast<int>(O_CLUSTER) : -1;
		}
	return -1;
}
/// (lot 2412 moteurs 3) Law 7: after natives(), the models and the combinations added since,
/// about as often as one of those of before; CLUSTER's settings. The sounds stay on the
/// note: octaves, fifths, harmonics, never a minor or a major chord under the melody.
template <class Put>
inline void natives7(int engine, bool lead, uint32_t seed, Put&& put) {
	genmoteurs::Die d(seed ^ 0x4C415737u);
	const float a = d.next(), b = d.next(), c = d.next(), e = d.next();
	switch (engine) {
		case O_MACRO:
			if (a < 0.2f) {
				const bool arp = lead && b < 0.4f;
				put(0, arp ? 9.f : 8.f);
				if (arp)
					put(1, 0.f);  // the chord of octaves
			}
			break;
		case O_MACROB:  // Z PEAK Z HIGH CHAOS FM BELL MORSE
			if (a < 0.27f)
				put(0, 14.f + static_cast<float>(static_cast<int>(b * 4.999f)));
			break;
		case O_SHIFTER:
			if (a < 0.27f)
				put(0, 8.f + static_cast<float>(static_cast<int>(b * 2.999f)));
			if (c < 0.3f)
				put(5, 1.f + static_cast<float>(static_cast<int>(e * 3.999f)));  // UNISON OCTAVE SUB OCT FIFTH
			break;
		case O_CLUSTER: {
			static constexpr int kScale[] = {0, 0, 0, 1, 1, 8, 9};
			put(0, static_cast<float>(kScale[static_cast<int>(a * 6.999f)]));
			put(4, static_cast<float>(static_cast<int>(b * 8.999f)));
			put(5, 0.1f + 0.25f * c);
			put(2, e < 0.3f ? 0.5f * e / 0.3f : 0.f);
			break;
		}
		default: break;
	}
}

/// The model and the other switches of a drawn sound, among those a `lead` or a
/// bass takes; `put(k, value)` sets native `k` in its own units.
template <class Put>
inline void natives(int engine, bool lead, uint32_t seed, Put&& put) {
	genmoteurs::Die d(seed ^ 0x4F534E54u);
	const float a = d.next(), b = d.next(), c = d.next();
	auto of = [](const auto& list, float x) { return static_cast<float>(list[static_cast<int>(x * static_cast<float>(sizeof(list) / sizeof(list[0])) * 0.99999f)]); };
	switch (engine) {
		case O_MACRO: {  // WSHAPE HARMO CHORD SWARM NOISE PARTICL TERRAIN CHIP
			static constexpr int kLead[] = {0, 0, 1, 2, 2, 3, 3, 4, 5, 6, 6, 7, 7}, kBass[] = {0, 0, 0, 1, 6, 6, 7};
			put(0, lead ? of(kLead, a) : of(kBass, a));
			put(2, lead && b < 0.4f ? c : 0.f);
			break;
		}
		case O_MACROB: {
			put(0, static_cast<float>(static_cast<int>(a * 13.999f)));
			put(1, b < 0.3f ? 1.f + static_cast<float>(static_cast<int>(c * 4.999f)) : 0.f);  // the bits: a sound in three
			put(2, b > 0.7f ? 2.f + static_cast<float>(static_cast<int>(c * 3.999f)) : 0.f);  // the rate: another
			break;
		}
		case O_LOQUEL: {
			static constexpr int kLead[] = {0, 12, 12, 7, 19, 24, 5, -12}, kBass[] = {0, 0, 12, 12, 24, 19};
			put(0, static_cast<float>(static_cast<int>(a * 2.999f)));
			put(1, lead ? of(kLead, b) : of(kBass, b));
			put(4, static_cast<float>(c < 0.5f ? 0 : (c < 0.75f ? 1 : 2)));
			break;
		}
		case O_MANIS: put(0, static_cast<float>(static_cast<int>(a * 2.999f))); break;
		case O_CURSUS: put(0, static_cast<float>(static_cast<int>(a * 2.999f))); break;
		case O_HERTZ: {
			static constexpr int kPitch[] = {0, 12, 12, 7, 19, 24, -12, 5};
			put(0, static_cast<float>(static_cast<int>(a * 3.999f)));
			put(1, of(kPitch, b));
			put(2, static_cast<float>(static_cast<int>(c * 2.999f)));
			put(3, static_cast<float>(static_cast<int>(d.next() * 2.999f)));
			break;
		}
		case O_PISTON: {
			static constexpr int kPitch[] = {0, 0, 12, 12, 7, -12};
			put(1, a < 0.5f ? 0.f : 0.3f + 0.6f * b);
			put(2, of(kPitch, c));
			break;
		}
		case O_SHIFTER: {
			static constexpr int kRatio[] = {2, 5, 5, 8, 9, 9, 10, 11};
			put(0, static_cast<float>(static_cast<int>(a * 7.999f)));
			put(1, static_cast<float>(static_cast<int>(b * 7.999f)));
			put(2, of(kRatio, c));
			break;
		}
		default: break;
	}
}

}  // namespace genoscillos
