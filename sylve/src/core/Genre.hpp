#pragma once
// (lot 0812C genre, 2026-12-08) THE GENRES of the factory sounds: a sound is
// found by genre, not by scrolling a list. One set of genres for every
// ultimate machine; a sound has one or several (bits of a mask). Nothing is
// saved: a genre is read from what a sound already says (its name, the page
// it is on, the GEN style it sets), by a rule and a table, never by hand one
// by one. Pure C++17, nothing allocated (tests/test_lot0812c_genre_tags.cpp).
//
//   genreOfWord(text)     the rule: the words of the owner's genres and of
//                         the styles of every machine's GEN (FULL-ON,
//                         HI-TECH, DOWNTMPO, TEKNO...), in any case, inside
//                         a name ("PsyRoll", "TechRmbl", "Under canopy").
//   genreOfStyle(name)    a GEN style always has a genre: the rule, else CLUB.
//   genreStyleFor(...)    the style of a machine's GEN for a genre chosen in
//                         Browse (the one now when it is of that genre).
//
// The genres, in the order Browse's encoder 8 walks them (ALL first):
//   PSY       psytrance (full-on, rolling, trance, prog) and all below it
//   FOREST    forest psy, the night, the tribal kits
//   DARK      darkpsy, hi-tech
//   GOA       goa
//   PSYCHILL  psychill, chill
//   AMBIENT   ambient, drones, mist
//   DUB       dub, reggae, dub techno
//   DOWNTMPO  downtempo, lo-fi, trip-hop, glitch
//   TECHNO    techno, minimal, rumble, hard techno, industrial
//   MENTAL    acid, tekno, hardtek, tribe, hardcore (the free party)
//   CLUB      the genres he does not play and no family below holds
//   (corr genres, G26 / T36) CLUB cut in five, after it (CLUB keeps its number):
//   JAZZFUNK  jazz, funk, swing, disco, soul; brass, Rhodes, clavinet, vibes
//   HOUSE     house, deep, garage, afro house, amapiano
//   BREAKS    DnB, jungle, breaks, hip-hop, trap
//   CLASSIC   orchestra, strings, choirs, harp, piano, cinema
//   WORLD     oriental, latin, afro, handpan, the instruments of elsewhere
#include <cstddef>
#include <cstdint>

namespace core {

enum Genre : int {
	G_PSY, G_FOREST, G_DARK, G_GOA, G_PSYCHILL, G_AMBIENT, G_DUB, G_DOWNTEMPO, G_TECHNO, G_MENTAL, G_CLUB,
	G_JAZZFUNK, G_HOUSECLUB, G_BREAKBEAT, G_CLASSICAL, G_WORLDMUSIC,  // (corr genres) CLUB's five families, at the end
	G_COUNT
};
constexpr const char* kGenreNames[G_COUNT] = {"PSY",    "FOREST", "DARK",     "GOA",    "PSYCHILL", "AMBIENT", "DUB",    "DOWNTMPO",
                                              "TECHNO", "MENTAL", "CLUB",     "JAZZFUNK", "HOUSE",  "BREAKS",  "CLASSIC", "WORLD"};
constexpr uint32_t genreBit(int g) { return g >= 0 && g < G_COUNT ? 1u << g : 0u; }
constexpr uint32_t kGenreAll = (1u << G_COUNT) - 1u;
/// (corr genres, G26) CLUB and the five families cut from it: the genres he does not play.
constexpr uint32_t kGenreClubs = genreBit(G_CLUB) | genreBit(G_JAZZFUNK) | genreBit(G_HOUSECLUB) | genreBit(G_BREAKBEAT) | genreBit(G_CLASSICAL) | genreBit(G_WORLDMUSIC);
/// The lowest genre of `mask`, -1 = none.
inline int genreFirst(uint32_t mask) {
	for (int g = 0; g < G_COUNT; g++)
		if (mask & genreBit(g))
			return g;
	return -1;
}
inline const char* genreName(int g) { return g >= 0 && g < G_COUNT ? kGenreNames[g] : "ALL"; }
/// (lot1512 son, 7) The mode each genre is usually played in, one of the eight moods (theory::mood:
/// 0 Bright major, 1 Warm mixolydian, 2 Dreamy lydian, 4 Sad minor, 5 Dark phrygian, 6 Tense harmonic
/// minor, 7 Old dorian): Core's Scales page proposes it (encoder 6), the player takes it or not.
constexpr int8_t kGenreMood[G_COUNT] = {
	5, 5, 5, 6,  // PSY, FOREST, DARK: phrygian; GOA: harmonic minor
	7, 2, 4, 7,  // PSYCHILL dorian, AMBIENT lydian, DUB minor, DOWNTMPO dorian
	4, 5, 4,     // TECHNO minor, MENTAL phrygian, CLUB minor
	7, 7, 4, 0, 6,  // JAZZFUNK dorian, HOUSECLUB dorian, BREAKBEAT minor, CLASSICAL major, WORLDMUSIC harmonic minor
};
static_assert(sizeof(kGenreMood) / sizeof(kGenreMood[0]) == G_COUNT, "a mode a genre");
inline int genreMood(int g) { return g >= 0 && g < G_COUNT ? kGenreMood[g] : -1; }
/// (lot 0812F finitions) The genre of a name (as kGenreNames), -1 = none / ALL.
inline int genreOfName(const char* name) {
	if (!name)
		return -1;
	for (int g = 0; g < G_COUNT; g++) {
		const char* a = name;
		const char* b = kGenreNames[g];
		while (*a && *a == *b)
			a++, b++;
		if (!*a && !*b)
			return g;
	}
	return -1;
}

namespace genre_detail {
constexpr uint32_t P = genreBit(G_PSY), F = genreBit(G_FOREST), D = genreBit(G_DARK), GO = genreBit(G_GOA), PC = genreBit(G_PSYCHILL),
                   A = genreBit(G_AMBIENT), DB = genreBit(G_DUB), DT = genreBit(G_DOWNTEMPO), T = genreBit(G_TECHNO), M = genreBit(G_MENTAL),
                   C = genreBit(G_CLUB),
                   // (corr genres) CLUB's families
                   JF = genreBit(G_JAZZFUNK), H = genreBit(G_HOUSECLUB), BR = genreBit(G_BREAKBEAT), CL = genreBit(G_CLASSICAL),
                   W = genreBit(G_WORLDMUSIC);
struct Rule {
	const char* word;    // upper case, found anywhere in the text
	uint32_t mask;
	const char* unless[3];  // the rule does not hold when one of these is there
};
// The words, upper case. Several rules can hold: their genres add up.
constexpr Rule kRules[] = {
	// psy
	{"PSY", P, {"PSYCHIL", "PSY CHIL", "PSYCHL"}},
	{"FULL-", P, {}},
	{"FULLON", P, {}},
	{"FULL ON", P, {}},
	{"TRANCE", P, {}},
	{"ROLL", P, {"ROLLING"}},
	{"ROLLING", P, {" "}},  // RACINE's style ROLLING; "rolling" in a sentence says nothing
	{"ZAP", P, {}},
	{"PROG", P, {}},
	{"GALLOP", GO | P, {}},
	{"GOA", GO | P, {}},
	{"FOREST", F | P, {}},
	{"FORET", F | P, {}},
	{"SOUSBOIS", F | P, {}},
	{"MYCEL", F | P, {}},
	{"MOSS", F, {}},
	{"CANOP", F, {}},
	{"TROPIC", F, {}},
	{"SWAMP", F | D, {}},
	{"NIGHT", F | D, {}},
	{"TRIBAL", F | P, {}},
	{"DARK", D | P, {}},
	{"HI-TECH", D | P, {}},
	{"HITECH", D | P, {}},
	{"HI TECH", D | P, {}},
	{"OMBRE", D | T, {}},
	// chill
	{"CHILL", PC, {}},
	{"PSYCHL", PC, {}},
	{"AMB", A | PC, {"BAMB", "CHAMB", "AMBA"}},
	{"DRONE", A, {}},
	{"NEBUL", A | PC, {}},
	{"CATHED", A, {}},
	{"MIST", A | PC, {}},
	{"DRIFT", A | PC, {}},
	{"LAGON", PC | A, {}},
	{"AUBE", PC | F, {}},
	{"DAWN", PC | F, {}},
	{"BELL", A | PC, {}},
	{"CRICKET", F, {}},
	{"ORIENT", PC | DT | W, {}},
	{"WORLD", PC | DT | W, {}},
	{"BAZAAR", PC | DT | W, {}},
	{"HANDPAN", PC | DT | W, {}},
	{"RITUEL", PC | F, {}},
	{"DUB", DB, {"DUBSTEP"}},
	{"DUBTECH", T, {}},
	{"SKANK", DB, {}},
	{"ONEDROP", DB, {}},
	{"ONE DROP", DB, {}},
	{"REGGAE", DB, {"REGGAETON", "REGGAETN"}},
	{"DOWN", DT, {}},
	{"DWNT", DT, {}},
	{"LOFI", DT, {}},
	{"LO-FI", DT, {}},
	{"TRIP-H", DT, {}},
	{"TRIPH", DT, {}},
	{"GLITCH", DT | T, {}},
	// techno
	{"TECHNO", T, {}},
	{"TECH", T, {"HI-TECH", "HITECH", "HI TECH"}},
	{"HRDTECHN", T, {}},
	{"MINIMAL", T, {}},
	{"MIN ", T, {}},
	{"RUMBLE", T, {}},
	{"RMBL", T, {}},
	{"INDUS", T, {}},
	{"EBM", T, {}},
	{"ELECTRO", T | C, {}},
	{"STAB", T, {}},
	{"OFFBEAT", T | C, {}},
	{"METAL", T, {}},
	// mental
	{"ACID", M, {}},
	{"303", M, {}},
	{"SQK", M, {}},
	{"TEKNO", M, {}},
	{"TEKK", M, {}},
	{"FREETEK", M, {}},
	{"HARDTEK", M, {}},
	{"HARDCORE", M, {}},
	{"GABBER", M, {}},
	{"TRIBE", M, {}},
	{"TRIBACID", M, {}},
	{"MENTAL", M, {}},
	{"HOOVER", M, {}},
	{"SIREN", M, {}},
	{"KICKBASS", M | T, {}},
	// instruments that say where they are played (CANOPEE's library)
	{"DUDUK", PC | DT | W, {}},
	{"BANSURI", PC | DT | W, {}},
	{"SITAR", PC | DT | W, {}},
	{"OUD", PC | DT | W, {"LOUD"}},
	{"KOTO", PC | DT | W, {}},
	{"SHAKUHACHI", PC | A, {}},
	{"SHRUTI", PC | A, {}},
	{"HARMONIUM", PC | DT | W, {}},
	{"KALIMBA", PC | DT | W, {}},
	{"MARIMBA", PC | DT | W, {}},
	{"XYLOPHONE", DT, {}},
	{"VIBRAPHONE", DT | JF, {}},
	{"FLUTE", PC | DT, {}},
	{"SAX", DT | JF, {}},
	{"CLARINET", DT, {}},
	{"OBOE", DT, {}},
	{"PIANO", DT | CL, {"AMAPIANO"}},
	{"BALLAD", DT, {}},
	{"BANJO", C, {}},
	{"HONKY", C, {}},
	{"HIGHLAND", C, {}},
	{"HURDY", C, {}},
	{"ACCORDION", C, {}},
	{"ROCK", C, {}},
	// the clubs
	{"HOUSE", H, {}},
	{"TRAP", BR, {}},
	{"808", BR, {}},
	{"DRILL", BR, {}},
	{"DNB", BR, {}},
	{"JUNGLE", BR, {}},
	{"BREAK", BR | DT, {"BREAKDWN"}},  // (lot 1212 styles) the breaks of the downtempo too (ANALYSE_1212 manque 6)
	{"GARAGE", H, {}},
	{"DISCO", JF, {}},
	{"FUNK", JF, {"UKFUNKY"}},
	{"DUBSTEP", C, {}},
	{"WOBBLE", C, {}},
	{"REESE", C | D, {}},  // (lot 1212 styles) the Reese bass of the dark psy and hi-tech too
	{"NEURO", C | D, {}},  // (lot 1212 styles) the neuro bass of the dark psy too
	{"POP", C, {}},
	{"HIPHOP", BR | DT, {}},
	{"BOOMBAP", BR | DT, {}},
	{"DEMBOW", C, {}},
	{"REGGAET", C, {}},
	{"AFRO", H | W, {}},
	{"AMAPIANO", H | W, {}},
	{"GQOM", C, {}},
	{"JERSEY", C, {}},
	{"DONK", C, {}},
	{"BOUNCE", C, {}},
	{"HARDSTYL", C, {}},
	{"BAILE", C, {}},
	{"PHONK", C, {}},
	{"KWAITO", C, {}},
	{"MOTOWN", JF, {}},
	{"SOUL", JF, {}},
	{"LATIN", W, {}},
	{"JAZZ", JF, {}},
	{"GOSPEL", JF, {}},
	{"WALKING", JF, {}},
	{"BATUCADA", W, {}},
	{"TURNTBL", C, {}},
	{"GROWL", C, {}},
	{"UKFUNKY", C, {}},
	{"SALSA", W, {}},
	// (corr genres, G26) the timbres of CLUB's families (CANOPEE's library)
	{"SWING", JF, {}},
	{"STRING", CL, {}},
	{"CELLO", CL, {}},
	{"VIOLIN", CL, {}},
	{"ORCH", CL, {"TORCH"}},
	{"HARP", CL, {"SHARP"}},
	{"CHOIR", CL, {}},
	{"CINEMA", CL, {}},
	{"CLASSIC", CL, {}},
	{"BRASS", JF, {}},
	{"HORN", JF, {"THORN"}},
	{"CLAV", JF, {}},
	{"RHODES", JF, {}},
	{"WURLI", JF, {}},
	{"VIBRA", JF, {}},
};
inline char up(char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c; }
/// `word` (upper case) inside `text`, any case.
inline bool has(const char* text, const char* word) {
	if (!text || !word || !*word)
		return false;
	for (const char* t = text; *t; t++) {
		const char* a = t;
		const char* b = word;
		while (*a && *b && up(*a) == *b)
			a++, b++;
		if (!*b)
			return true;
	}
	return false;
}
}  // namespace genre_detail

/// The genres a text speaks of (a name, a page, a style), 0 = none.
inline uint32_t genreOfWord(const char* text) {
	using namespace genre_detail;
	if (!text || !*text)
		return 0;
	uint32_t m = 0;
	for (const Rule& r : kRules) {
		if (!has(text, r.word))
			continue;
		bool no = false;
		for (const char* u : r.unless)
			no = no || (u && has(text, u));
		if (!no)
			m |= r.mask;
	}
	// ECORCE's "HARD" alone: the hard techno of the free party.
	if (!m && has(text, "HARD"))
		m = T | M;
	return m;
}
/// A GEN style's genres: the rule, else CLUB (a style always has one).
inline uint32_t genreOfStyle(const char* style) {
	using genre_detail::has;
	if (style && (has(style, "FREE") || has(style, "INIT")) && !has(style, "FREETEK"))
		return 0;  // RACINE's FREE: no genre
	const uint32_t m = genreOfWord(style);
	return m ? m : (style && *style ? genreBit(G_CLUB) : 0u);
}
/// (lot 0812I session2) A style's name is a genre's name: capitals and
/// digits only compared ("Mental" = "MENTAL", "DOWNTMPO"), nullptr = no.
inline bool genreNamed(const char* style, int g) {
	if (!style || g < 0 || g >= G_COUNT)
		return false;
	const char* b = kGenreNames[g];
	for (const char* a = style;; a++) {
		while (*a && !((*a >= 'A' && *a <= 'Z') || (*a >= 'a' && *a <= 'z') || (*a >= '0' && *a <= '9')))
			a++;
		const char c = (*a >= 'a' && *a <= 'z') ? static_cast<char>(*a - 'a' + 'A') : *a;
		if (!c || !*b)
			return !c && !*b;
		if (c != *b++)
			return false;
	}
}
/// (lot 1212 styles) Between styles of genre `g` with as few genres each (REESE
/// and DARKPSY are both DARK and one more), the nearest first: its rank in
/// this list (capitals and digits compared), 99 = not in it.
inline int genrePreferRank(int g, const char* name) {
	static const char* const kPrefer[G_COUNT][6] = {
	    {"PSY", "ROLLING", "FULLON", "PSYFULL", "PSYROLL", nullptr},  // PSY
	    {"FOREST", "FORET", nullptr},                                  // FOREST
	    {"DARKPSY", "DARK", "DKPSYBS", "HITECH", nullptr},             // DARK
	    {"GOA", "GOABS", nullptr},                                     // GOA
	    {"PSYCHILL", "CHILL", "PSYCHBS", nullptr},                     // PSYCHILL
	    {"AMBIENT", "AMBTIDE", nullptr},                               // AMBIENT
	    {"DUB", "DUBDRIFT", "DEEP", "REGGAE", nullptr},                // DUB
	    {"DOWNTMPO", "LOFI", "BREAKS", "DOWNTBS", nullptr},            // DOWNTMPO
	    {"TECHNO", "MINIMAL", "TEKPUMP", "RUMBLE", nullptr},           // TECHNO
	    {"MENTAL", "ACID", "ACIDCORE", nullptr},                       // MENTAL
	    {nullptr},                                                     // CLUB
	    {"JAZZ", "FUNK", "SWING", "DISCO", "WALKING", nullptr},        // (corr genres) JAZZFUNK
	    {"HOUSE", "DEEP", "GARAGE", "AFROHOUS", "AMAPIANO", nullptr},  // HOUSE
	    {"BREAKS", "DNB", "BOOMBAP", "HIPHOP", "TRAP", nullptr},       // BREAKS
	    {"CLASSIC", "CINEMA", "CHOIR", "SONG", nullptr},               // CLASSIC
	    {"WORLD", "ORIENT", "LATIN", "AFRO", nullptr},                 // WORLD
	};
	if (g < 0 || g >= G_COUNT || !name)
		return 99;
	char have[24];
	size_t k = 0;
	for (const char* c = name; *c && k + 1 < sizeof(have); c++) {
		char u = genre_detail::up(*c);
		if ((u >= 'A' && u <= 'Z') || (u >= '0' && u <= '9'))
			have[k++] = u;
	}
	have[k] = 0;
	for (int r = 0; r < 6 && kPrefer[g][r]; r++) {
		const char* a = kPrefer[g][r];
		const char* b = have;
		while (*a && *a == *b)
			a++, b++;
		if (!*a && !*b)
			return r;
	}
	return 99;
}
/// The style of a GEN for genre `g` among `count`, `maskOf(i)` the genres of
/// style i: `now` when it is of that genre; else (lot 0812I session2) the
/// style named as the genre (MENTAL for MENTAL: the styles added at the end
/// of the lists no longer lose to TEKNO or TRIBE), `nameOf(i)` its name;
/// else the one of that genre with the fewest genres (the most its own:
/// FOREST before DARKPSY for FOREST), the first of equals; -1 = none.
template <class MaskOf, class NameOf>
int genreStyleForMaskNamed(int g, int count, int now, MaskOf maskOf, NameOf nameOf) {
	const uint32_t b = genreBit(g);
	if (!b || count <= 0)
		return -1;
	if (now >= 0 && now < count && (maskOf(now) & b))
		return now;
	int best = -1, fewest = 99;
	for (int i = 0; i < count; i++) {
		const uint32_t m = maskOf(i);
		if (!(m & b))
			continue;
		if (genreNamed(nameOf(i), g))
			return i;
		int n = 0;
		for (uint32_t k = m; k; k &= k - 1u)
			n++;
		// (lot 1212 styles) equals: the one the genre prefers (genrePreferRank), no longer the first come
		if (n < fewest || (n == fewest && genrePreferRank(g, nameOf(i)) < genrePreferRank(g, nameOf(best))))
			best = i, fewest = n;
	}
	return best;
}
/// The same without names (the fewest genres only).
template <class MaskOf>
int genreStyleForMask(int g, int count, int now, MaskOf maskOf) {
	return genreStyleForMaskNamed(g, count, now, maskOf, [](int) -> const char* { return nullptr; });
}
/// The same among style names (their genres: genreOfStyle).
inline int genreStyleFor(int g, const char* const* names, int count, int now) {
	if (!names)
		return -1;
	return genreStyleForMaskNamed(g, count, now, [names](int i) { return genreOfStyle(names[i]); }, [names](int i) { return names[i]; });
}
/// The genre of style `now` of `names[count]` (its first), -1 = none.
inline int genreOfStyleNow(const char* const* names, int count, int now) {
	return names && now >= 0 && now < count ? genreFirst(genreOfStyle(names[now])) : -1;
}

}  // namespace core
