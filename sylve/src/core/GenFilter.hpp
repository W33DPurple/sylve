#pragma once
// (corrfiltres, 24/12, M1) THE FILTER A GEN DRAWS, for every machine that has a
// list of filter models: "GEN again and again, the colour of the filter never
// moved". One short list by taste (the genre of the style, core/Genre.hpp),
// named by the steps of core::OwnFilter (OwnFilter.hpp includes this file); a
// machine with its own numbers (RACINE, SPORE, FORET) translates them.
// The dice are of their own (a hash of the GEN's seed): every draw of before
// stays as it was. MS-20 and WASP (the dearest: 7 to 27 % of a core a voice)
// are drawn only where `heavy` says so (a machine of one or two voices). The
// models that take the low end away are drawn only where `thin` says so: a GEN
// is never silent. Pure C++17, nothing allocated.
#include "Genre.hpp"

#include <cmath>
#include <cstdint>

namespace core {

/// The steps of core::OwnFilter by name (0 = the machine's own filter). Saved
/// by number: a new one goes at the end.
enum OwnFilterStep : int {
	OF_OWN, OF_LADDER, OF_303, OF_MS20, OF_POLIVOKS, OF_SEM, OF_WASP, OF_JUPITER, OF_PROPHET, OF_POLYSIX, OF_ODYSSEY,
	OF_LPG, OF_FORMANT, OF_HP24, OF_BANDPASS, OF_BELGRAD, OF_CLEAN12, OF_CLEAN24, OF_HP12, OF_BP12,
	OF_BEFORE,
	OF_NOTCH = OF_BEFORE, OF_COMBP, OF_COMBM, OF_VOWEL, OF_MORPH, OF_SCREAM, OF_SYNTHI,  // (corrfiltres)
	OF_COUNT
};

namespace genfilter {

struct Dice {
	uint32_t s;
	explicit Dice(uint32_t seed) {
		s = seed ^ 0x46494C54u;
		s = (s ^ (s >> 15)) * 0x2C1B3C6Du;
		s = (s ^ (s >> 12)) * 0x297A2D39u;
		s ^= s >> 15;
		if (!s)
			s = 0x9E3779B9u;
	}
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(s >> 8) / 16777216.f;
	}
	float range(float lo, float hi) { return lo + (hi - lo) * next(); }
	int below(int n) {
		const int k = static_cast<int>(next() * static_cast<float>(n));
		return k < 0 ? 0 : (k >= n ? n - 1 : k);
	}
	bool chance(float p) { return next() < p; }
};

enum Taste { T_ACID, T_HARD, T_DUB, T_PSY, T_DARK, T_TECHNO, T_SOFT, T_COUNT };
/// The taste of a GEN style, by its name (the names of every machine).
inline int tasteOf(const char* style) {
	const char* s = style ? style : "";
	auto has = [s](const char* w) {
		for (const char* p = s; *p; p++) {
			int k = 0;
			while (w[k] && p[k] == w[k])
				k++;
			if (!w[k])
				return true;
		}
		return false;
	};
	if (has("ACID") || has("MENTAL") || has("303"))
		return T_ACID;
	const uint32_t g = genreOfStyle(s);
	if (g & genreBit(G_MENTAL))
		return T_HARD;
	if (g & (genreBit(G_DUB) | genreBit(G_PSYCHILL) | genreBit(G_AMBIENT) | genreBit(G_DOWNTEMPO)))
		return T_DUB;
	if (g & genreBit(G_DARK))
		return T_DARK;
	if (g & (genreBit(G_PSY) | genreBit(G_GOA) | genreBit(G_FOREST)))
		return T_PSY;
	if (g & genreBit(G_TECHNO))
		return T_TECHNO;
	return T_SOFT;
}

/// A model that takes the low end (a band, a high-pass, a vowel).
constexpr bool thinModel(int m) { return m == OF_FORMANT || m == OF_HP24 || m == OF_BANDPASS || m == OF_HP12 || m == OF_BP12 || m == OF_VOWEL; }
constexpr bool combModel(int m) { return m == OF_COMBP || m == OF_COMBM; }
constexpr bool highModel(int m) { return m == OF_HP24 || m == OF_HP12; }
constexpr bool heavyModel(int m) { return m == OF_MS20 || m == OF_WASP; }
/// The highest RESO a GEN gives a model: under its own whistle.
inline float resoTop(int m) {
	switch (m) {
		case OF_LADDER: case OF_POLYSIX: return 0.5f;
		case OF_POLIVOKS: return 0.45f;
		case OF_MORPH: return 0.25f;     // RESO walks low, band, high: the low end stays
		case OF_SCREAM: return 0.3f;
		case OF_SYNTHI: return 0.6f;
		case OF_BELGRAD: return 0.55f;
		case OF_303: return 0.8f;
		default: return 0.65f;
	}
}

/// The models of 24/12 whose top RESO sings on its own (SYNTHI) or rings and
/// screams: a draw never goes there.
constexpr bool wildModel(int m) { return combModel(m) || m == OF_SCREAM || m == OF_SYNTHI; }
/// The RESO `after` that a GEN or a MUTATE wrote on model `m`, from `before`: never past
/// resoTop() on a wild one, unless the hand had it higher already (then never higher).
inline float drawnReso(int m, float before, float after) {
	if (!wildModel(m))
		return after;
	const float top = resoTop(m) > before ? resoTop(m) : before;
	return after > top ? top : after;
}

/// The list of a taste, its first ones the likeliest (written twice).
struct List {
	uint8_t m[12];
	int n;
	float resoLo, resoHi;
};
inline const List& listOf(int taste) {
	static const List t[T_COUNT] = {
	    {{OF_303, OF_303, OF_303, OF_POLIVOKS, OF_POLIVOKS, OF_LADDER, OF_BELGRAD, OF_SCREAM, OF_SCREAM, OF_SYNTHI, OF_MS20, OF_WASP}, 12, 0.4f, 0.75f},     // ACID
	    {{OF_POLIVOKS, OF_POLIVOKS, OF_303, OF_ODYSSEY, OF_BELGRAD, OF_LADDER, OF_SCREAM, OF_SCREAM, OF_COMBP, OF_MS20, OF_WASP, OF_HP24}, 12, 0.25f, 0.55f},              // HARD
	    {{OF_LPG, OF_LPG, OF_POLYSIX, OF_POLYSIX, OF_LADDER, OF_JUPITER, OF_CLEAN24, OF_BP12, OF_MORPH, OF_NOTCH}, 10, 0.1f, 0.4f},                            // DUB
	    {{OF_303, OF_303, OF_LADDER, OF_LADDER, OF_BANDPASS, OF_ODYSSEY, OF_BELGRAD, OF_FORMANT, OF_SYNTHI, OF_VOWEL, OF_MS20}, 11, 0.25f, 0.6f},  // PSY
	    {{OF_303, OF_POLIVOKS, OF_POLIVOKS, OF_BELGRAD, OF_BELGRAD, OF_LADDER, OF_VOWEL, OF_BANDPASS, OF_SYNTHI, OF_SCREAM, OF_COMBM, OF_WASP}, 12, 0.25f, 0.6f},         // DARK
	    {{OF_LADDER, OF_LADDER, OF_SEM, OF_POLIVOKS, OF_PROPHET, OF_ODYSSEY, OF_BANDPASS, OF_HP24, OF_NOTCH, OF_SYNTHI, OF_MS20}, 11, 0.15f, 0.5f},              // TECHNO
	    {{OF_LADDER, OF_JUPITER, OF_JUPITER, OF_PROPHET, OF_POLYSIX, OF_SEM, OF_LPG, OF_ODYSSEY, OF_CLEAN24}, 9, 0.1f, 0.4f},              // SOFT
	};
	return t[taste < 0 || taste >= T_COUNT ? T_SOFT : taste];
}

struct Pick {
	int model;
	float reso;
};
/// One model of the list of `taste` and a RESO for it. `thin`: the ones that take
/// the low end too; `heavy`: MS-20 and WASP too.
inline Pick pick(int taste, Dice& d, bool thin, bool heavy) {
	const List& l = listOf(taste);
	int fit[12], n = 0;
	for (int i = 0; i < l.n; i++)
		if ((thin || !thinModel(l.m[i])) && (heavy || !heavyModel(l.m[i])))
			fit[n++] = l.m[i];
	Pick p;
	p.model = n ? fit[d.below(n)] : static_cast<int>(OF_LADDER);
	const float r = d.range(l.resoLo, l.resoHi), top = resoTop(p.model);
	p.reso = r > top ? top : r;
	return p;
}
/// MUTATE's: true when the model changes this time (a filter that plays: 1 in 3
/// at the full amount; the machine's own: 1 in 8).
inline bool mutates(Dice& d, bool on, float amount) {
	amount = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
	return d.chance((on ? 0.35f : 0.12f) * amount);
}

}  // namespace genfilter
}  // namespace core
