#pragma once
// (lot1512 ondebasse) GEN and LAYER ETAGES (RACINE, SPORE): law 3 of the machines' draws.
// In the styles whose bass is built in bands (DNB, REESE, DUBSTEP, the psy, the hard
// ones), GEN now and then plays the sound in ETAGES: SUB (A's), BASSE (A), MID (B over
// B's X-Over), the crossover drawn in the style's band. Dice of their own (a hash of the
// seed and the style), so that the rest of the draw is the same with or without it.
#include <cstdint>
#include <cstring>

namespace genstages {

struct StyleStages {
	const char* style;
	float chance;     // how often GEN draws ETAGES there
	float xoLo, xoHi;  // B's X-Over drawn in (0..1: 150 to 800 Hz, stageHz)
};
constexpr StyleStages kStyleStages[] = {
	{"REESE", 0.35f, 0.35f, 0.6f},   {"DNB", 0.35f, 0.35f, 0.6f},      {"DUBSTEP", 0.4f, 0.3f, 0.55f},
	{"BREAKS", 0.2f, 0.3f, 0.55f},   {"DARKPSY", 0.25f, 0.2f, 0.4f},   {"PSYFULL", 0.25f, 0.2f, 0.4f},
	{"HITECH", 0.2f, 0.2f, 0.4f},    {"FOREST", 0.2f, 0.2f, 0.4f},     {"HARDCORE", 0.2f, 0.3f, 0.5f},
	{"HARDTECH", 0.15f, 0.3f, 0.5f}, {"TEKNO", 0.15f, 0.3f, 0.5f},     {"EBM", 0.15f, 0.3f, 0.5f},
	{"TRAP", 0.2f, 0.4f, 0.65f},     {"DRILL", 0.2f, 0.4f, 0.65f},     {"PHONK", 0.2f, 0.4f, 0.65f},
	{"GARAGE", 0.15f, 0.35f, 0.6f},
};

/// Does GEN play a sound of `style` (its name) in ETAGES, and B's X-Over (0..1).
inline bool styleDraw(const char* style, uint32_t seed, float& xover) {
	if (!style)
		return false;
	for (const StyleStages& st : kStyleStages)
		if (!std::strcmp(style, st.style)) {
			uint32_t h = 2166136261u;  // the style in the dice too (FNV-1a of its name)
			for (const char* c = style; *c; c++)
				h = (h ^ static_cast<uint8_t>(*c)) * 16777619u;
			uint32_t x = seed ^ 0x57A6E5u ^ h;
			auto next = [&x] {
				if (x == 0)
					x = 1;
				x ^= x << 13;
				x ^= x >> 17;
				x ^= x << 5;
				return static_cast<float>(x >> 8) / 16777216.f;
			};
			next();
			if (next() >= st.chance)
				return false;
			xover = st.xoLo + (st.xoHi - st.xoLo) * next();
			return true;
		}
	return false;
}

}  // namespace genstages
