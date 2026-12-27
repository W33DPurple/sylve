#pragma once
// RACINE and SPORE (2026-12-27, 1.3): when GEN draws the 303, the one of the circuit (TB-303,
// tb303/Board.hpp) takes ACID's place two times in three, on the model its style asks for. Dice of
// their own, under a law of its own (kDrawLaw10 in RACINE, kDrawLaw11 in SPORE), so that a seed of
// before gives the sound of before.
#include "GenBasses.hpp"

namespace genboard {

enum Model : int { G_REAL, G_LONG, G_DEEP, G_WILD };  // the steps of the native Model (racine/Natives.hpp)

struct Door {
	const char* style;
	int8_t model[4];  // one of the four, at random
};

/// The styles that ask for another model than most; any other: kElse.
constexpr Door kDoors[] = {
	{"AMBIENT", {G_LONG, G_LONG, G_LONG, G_DEEP}},
	{"PSYCHILL", {G_LONG, G_LONG, G_REAL, G_DEEP}},
	{"PSYCH BS", {G_LONG, G_LONG, G_REAL, G_DEEP}},
	{"DOWNTMPO", {G_LONG, G_LONG, G_REAL, G_DEEP}},
	{"DOWNT BS", {G_LONG, G_LONG, G_REAL, G_DEEP}},
	{"DUB", {G_LONG, G_DEEP, G_DEEP, G_REAL}},
	{"TECHNO", {G_REAL, G_DEEP, G_DEEP, G_WILD}},
	{"MINIMAL", {G_REAL, G_REAL, G_DEEP, G_DEEP}},
	{"HOUSE", {G_REAL, G_REAL, G_REAL, G_DEEP}},
	{"MENTAL", {G_WILD, G_WILD, G_REAL, G_DEEP}},
	{"ACIDCORE", {G_WILD, G_WILD, G_WILD, G_REAL}},
	{"ACIDSCR", {G_WILD, G_WILD, G_REAL, G_REAL}},
	{"HARDCORE", {G_WILD, G_WILD, G_WILD, G_REAL}},
	{"HARDTEK", {G_WILD, G_WILD, G_REAL, G_REAL}},
	{"TEKNO", {G_WILD, G_WILD, G_REAL, G_DEEP}},
	{"TRIBE", {G_WILD, G_WILD, G_REAL, G_DEEP}},
};
constexpr int8_t kElse[4] = {G_REAL, G_REAL, G_DEEP, G_WILD};

/// The model that plays in place of ACID for `style` at `seed`; -1 = ACID stays.
inline int modelDraw(const char* style, uint32_t seed) {
	genbasses::Die d(seed ^ 0x424F4152u);
	if (d.next() >= 2.f / 3.f)
		return -1;
	const int8_t* m = kElse;
	for (const Door& door : kDoors)
		if (style && !std::strcmp(style, door.style))
			m = door.model;
	return m[d.pick(4)];
}

}  // namespace genboard
