#pragma once
// (lot 0812C genre) The names the rule of core/Genre.hpp cannot read, by hand
// (a table, not a sound one by one): ECORCE's masters and ORAGE's presets
// (what they are used in, not what they say), and the styles of GEN that are
// no genre's word (LIANE's POLY, LABY, EUCLID; LUCIOLE's SPORE, COSMOS).
// Pure C++17.
#include "Genre.hpp"

#include <cstring>

namespace core {

namespace genre_detail {
struct Named {
	const char* name;  // exact
	uint32_t mask;
};
constexpr Named kNamed[] = {
	// ECORCE's factory masters
	{"CLUB", T | M | P | C},
	{"STREAM", kGenreAll},
	{"CHILL", PC | A | DT | DB},
	{"PSY LOUD", P | F | D | GO | M},
	{"DUB", DB | DT},
	{"VINYL", DT | PC | DB},
	{"LIVESAFE", kGenreAll},
	{"BYPASS", kGenreAll},
	// ORAGE's presets
	{"DUB ECHO", DB | DT | PC},
	{"LO-FI", DT},
	{"TELEPHON", DT | T},
	{"PUMPING", T | PC | C},
	{"BIG HALL", A | PC},
	{"SHIMMER", A | PC},
	{"SPRINGS", DB | DT},
	{"TAPE", DT | DB | PC},
	{"GATE 16", T | P},
	{"HALFTIME", DT | C},
	{"NIGHT", F | D},
	{"PHASE 90", PC | DB | P},
	{"ROBOT", T | M},
	{"WIDE OFF", P | T},
	{"DESERT", PC | DT | DB},
	{"SCREAMER", M | T},
	{"BUILD303", P | M | GO},
	{"TRANCEGT", P | GO},
	{"PRE DROP", P | T | M},
	{"DUB END", DB | PC | P},
	{"RPT SHUF", T | M | P},
	// styles of GEN of no genre's word
	{"POLY", T | PC},
	{"LABY", P | D},
	{"EUCLID", T | DT},
	{"SPORE", P | F},
	{"COSMOS", A | PC},
};
}  // namespace genre_detail

/// A name of the table above, else the rule (genreOfStyle: a style always has one).
inline uint32_t genreOfNamed(const char* name) {
	if (!name)
		return 0;
	for (const genre_detail::Named& n : genre_detail::kNamed)
		if (!std::strcmp(n.name, name))
			return n.mask;
	return genreOfStyle(name);
}

}  // namespace core
