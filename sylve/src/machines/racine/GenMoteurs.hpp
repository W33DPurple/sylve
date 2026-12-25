#pragma once
// (2026-12-24, lot 2412 moteurs) GEN SOUND of RACINE and SPORE: the engines of
// the lot (BENJOLIN, SYRINX, TX81Z, SID, OSCAR), now and then in the styles they
// suit. As ONDE's draw (onde::bass::styleDraw): dice of their own, under a law
// of its own (kDrawLaw4), so that a seed of before gives the sound of before to
// the bit. Styles by name; one the machine does not have never comes.
#include <cstdint>
#include <cstring>

namespace genmoteurs {

enum Engine : int { M_BENJOLIN, M_SYRINX, M_TX81Z, M_SID, M_OSCAR, M_COUNT };

struct Die {
	uint32_t s;
	explicit Die(uint32_t seed) : s(seed ? seed : 1u) { next(); }
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(s >> 8) * (1.f / 16777216.f);
	}
};

struct StyleRow {
	const char* style;
	float chance;
	int e[4];  // -1 = none; the first two twice as often
};
constexpr StyleRow kRows[] = {
	// the leads (SPORE)
	{"DARKPSY", 0.35f, {M_BENJOLIN, M_SYRINX, M_SID, M_TX81Z}}, {"HITECH", 0.35f, {M_SID, M_BENJOLIN, M_SYRINX, M_TX81Z}},
	{"GOA", 0.3f, {M_SYRINX, M_OSCAR, M_SID, M_TX81Z}}, {"TEKNO", 0.3f, {M_SID, M_SYRINX, M_TX81Z, M_OSCAR}},
	{"HARDCORE", 0.25f, {M_SID, M_OSCAR, M_TX81Z, -1}}, {"INDUS", 0.4f, {M_BENJOLIN, M_SID, M_SYRINX, -1}},
	{"ACIDSCR", 0.2f, {M_SYRINX, M_OSCAR, M_SID, -1}}, {"AMB CRY", 0.3f, {M_SYRINX, M_BENJOLIN, M_OSCAR, -1}},
	{"FULL-ON", 0.25f, {M_SYRINX, M_OSCAR, M_SID, M_TX81Z}}, {"FOREST", 0.4f, {M_BENJOLIN, M_SYRINX, M_SID, -1}},
	{"TRIBE", 0.35f, {M_SYRINX, M_SID, M_BENJOLIN, M_TX81Z}}, {"HARDTEK", 0.3f, {M_SID, M_OSCAR, M_SYRINX, M_TX81Z}},
	{"HARDTECH", 0.25f, {M_OSCAR, M_SID, M_TX81Z, -1}}, {"PSYCHILL", 0.3f, {M_SYRINX, M_BENJOLIN, M_OSCAR, M_TX81Z}},
	{"DOWNTMPO", 0.3f, {M_OSCAR, M_SYRINX, M_TX81Z, -1}}, {"RIFF", 0.35f, {M_BENJOLIN, M_SYRINX, M_SID, M_OSCAR}},
	// the basses (RACINE, and SPORE's bass styles)
	{"ROLLING", 0.2f, {M_OSCAR, M_SYRINX, M_TX81Z, -1}}, {"PSYFULL", 0.2f, {M_OSCAR, M_SYRINX, M_TX81Z, -1}},
	{"DKPSY BS", 0.25f, {M_SYRINX, M_OSCAR, M_SID, -1}}, {"OFFBEAT", 0.2f, {M_TX81Z, M_OSCAR, -1, -1}},
	{"TECHNO", 0.25f, {M_TX81Z, M_OSCAR, M_SYRINX, -1}}, {"HOUSE", 0.35f, {M_TX81Z, M_TX81Z, M_OSCAR, -1}},
	{"GARAGE", 0.35f, {M_TX81Z, M_TX81Z, M_OSCAR, -1}}, {"UKFUNKY", 0.3f, {M_TX81Z, M_TX81Z, M_SID, -1}},
	{"ELECTRO", 0.3f, {M_SID, M_OSCAR, M_TX81Z, -1}}, {"SYNTH", 0.3f, {M_OSCAR, M_OSCAR, M_TX81Z, M_SID}},
	{"EBM", 0.3f, {M_OSCAR, M_TX81Z, M_SID, -1}}, {"TRIBACID", 0.25f, {M_SYRINX, M_SYRINX, M_SID, M_OSCAR}},
	{"ACID", 0.1f, {M_SYRINX, M_SYRINX, M_OSCAR, -1}}, {"DUBSTEP", 0.25f, {M_SYRINX, M_TX81Z, M_OSCAR, -1}},
	{"DNB", 0.2f, {M_TX81Z, M_SYRINX, M_OSCAR, -1}}, {"BREAKS", 0.25f, {M_TX81Z, M_SID, M_OSCAR, -1}},
	{"TRANCE", 0.25f, {M_OSCAR, M_TX81Z, M_SYRINX, -1}}, {"MINIMAL", 0.2f, {M_SID, M_OSCAR, M_TX81Z, -1}},
	{"BOUNCE", 0.25f, {M_TX81Z, M_TX81Z, M_OSCAR, -1}}, {"FREE", 0.3f, {M_SYRINX, M_TX81Z, M_SID, M_OSCAR}},
};

/// Does GEN draw one of the lot for `style` (its name) at `seed`? Its Engine, -1 =
/// no. `has` (a mask of Engine): those of the machine.
inline int styleDraw(const char* style, uint32_t seed, uint32_t has) {
	if (!style)
		return -1;
	for (const StyleRow& r : kRows)
		if (!std::strcmp(style, r.style)) {
			uint32_t h = 2166136261u;  // the style in the dice too (FNV-1a of its name)
			for (const char* c = style; *c; c++)
				h = (h ^ static_cast<uint8_t>(*c)) * 16777619u;
			Die d(seed ^ h ^ 0x4D4F5445u);
			if (d.next() >= r.chance)
				return -1;
			int in[6], n = 0;
			for (int k = 0; k < 4; k++)
				for (int twice = k < 2 ? 2 : 1; twice > 0; twice--)
					if (r.e[k] >= 0 && (has >> r.e[k]) & 1u)
						in[n++] = r.e[k];
			return n ? in[static_cast<int>(d.next() * static_cast<float>(n) * 0.99999f)] : -1;
		}
	return -1;
}

/// The settings GEN leaves to the player when it draws by its common law (their
/// `draw` false in Natives.hpp), chosen here among what a sound of `lead` or bass
/// takes. `put(k, value)` sets native `k` in its own units.
template <class Put>
inline void natives(int engine, bool lead, uint32_t seed, Put&& put) {
	Die d(seed ^ 0x4E4D4F54u);
	const float a = d.next(), b = d.next(), c = d.next();
	switch (engine) {
		case M_SYRINX: {  // the wiring; a bass keeps its bottom (B, C, D let the VCOs through)
			put(0, lead ? static_cast<float>(static_cast<int>(a * 3.999f)) : 1.f + static_cast<float>(static_cast<int>(a * 2.999f)));
			put(5, b < 0.5f ? 0.2f + 0.6f * c : (b < 0.7f ? -0.15f - 0.3f * c : 0.f));
			break;
		}
		case M_SID: {
			static constexpr int kLead[8] = {-12, -12, 7, 12, 5, -5, 19, -24}, kBass[8] = {-12, -12, -12, 0, 7, 12, -12, 0};
			put(2, static_cast<float>((lead ? kLead : kBass)[static_cast<int>(a * 7.999f)]));
			put(3, lead && b < 0.3f ? 1.f : 0.f);
			put(4, lead && c < 0.3f ? 1.f + static_cast<float>(static_cast<int>(c / 0.3f * 5.999f)) : 0.f);
			break;
		}
		case M_OSCAR: {
			static constexpr int kDuo[8] = {0, 0, 0, 7, 12, 3, 5, -12};
			put(0, lead && b < 0.3f ? 1.f : 0.f);
			put(3, static_cast<float>(lead || a > 0.7f ? kDuo[static_cast<int>(a * 7.999f)] : 0));
			break;
		}
		case M_TX81Z: {
			static constexpr int kAlgo[8] = {4, 4, 0, 1, 2, 3, 4, 5};
			static constexpr int kRatio[8] = {1, 1, 2, 1, 3, 0, 4, 2};
			put(0, static_cast<float>(kAlgo[static_cast<int>(a * 7.999f)]));
			put(4, static_cast<float>(kRatio[static_cast<int>(b * 7.999f)]));
			break;
		}
		default: break;
	}
}

}  // namespace genmoteurs
