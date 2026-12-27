#pragma once
// (lot 0812C, genrack) THE RACK'S GEN, WHAT PUSH CORE KEEPS OF IT
// (ANALYSE_0712 SYNTHESE C1-C2). Pure C++17, nothing allocated, no Rack
// header (tests/test_lot0812c_genrack_*.cpp).
//
//   Session, Shift + New held + a pad of rows 1-5     the STYLE OF THE RACK:
//       one of 35 genres (the same pad for the same genre whatever the
//       machines), the lit pad again = OFF (each machine its own style).
//       Each machine translates it into its own style by name (localStyle):
//       FOREST is FOREST on FORET, RACINE, CANOPEE..., TRIBE is TRIBACID on
//       RACINE, HRDTECHN is HARD on FRICHE. A machine with nothing close
//       keeps its own. (lot 0812I session2) Its tempo (genreTempo) comes
//       with it when nobody set one by hand (else Tap Tempo, New still
//       held, takes it); Shift + Tap Tempo = half the tempo, again = twice.
//   Shift + New held + a pad of row 8                 one of the 8 last GEN
//       of the rack again (its seed, its style, its scene).
//   Select + a pad of a column                         KEEP that machine:
//       the rack's GEN / MUTATE / ANCHOR leave it as it plays (saved).
//   Undo, right after a GEN / MUTATE / ANCHOR of the rack: each machine it
//       touched takes back its own last step (the rack's Undo).
//   (lot 0812F, scenes) Shift + New held + a pad of row 7: the TARGET of the
//       rack (pads 1-3: NOTES, SOUND, ALL = each machine its own, as
//       before); + encoders 1-4: the four digits of a seed given back by
//       hand, for the next GEN of the rack (once).
//
// The seed of a GEN of the rack is shown (#4F2A), saved with the patch
// (a session is no longer the copy of the day before) and kept in the
// history; each machine draws from it and its own module id (its place in
// the columns no longer changes its dice).
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace core {
namespace rackgen {

// --- the genres of the rack --------------------------------------------------------
/// In the order of the pads: row 1 the psy and the chill, row 2 the club,
/// the free party and the acid (ANALYSE_0712 a_gen_theorie § 1.2).
enum Genre {
	G_FOREST, G_FULLON, G_GOA, G_DARKPSY, G_HITECH, G_PSYCHILL, G_DOWNTEMPO, G_AMBIENT,
	G_DUB, G_TECHNO, G_HARDTECHNO, G_TEKNO, G_TRIBE, G_HARDTEK, G_HARDCORE, G_ACID,
	// (lot 0812D mental) row 3: the owner's acid of the free party (ANALYSE_0712 G1)
	G_MENTAL, G_ACIDCORE,
	// (lot 1212 styles) row 3, pad 3: the progressive psy (130-138, few layers; ANALYSE_1212 genres manque 6)
	G_PROG,
	// (corr genres, G24 / T35) 16 genres more, at the end (a patch's "g=" keeps
	// its genre), in the order of their pads: row 3 pads 4-8, row 4, row 5 pads 1-3
	G_DUBTECH, G_HOUSE, G_MINIMAL, G_TRANCE, G_TRIPHOP,
	G_FUNK, G_DISCO, G_DNB, G_BREAKS, G_HIPHOP, G_AFRO, G_IDM, G_WORLD,
	G_JAZZ, G_SWING, G_CLASSIC,
	G_COUNT
};
constexpr int kGenres = G_COUNT;
constexpr int kOwn = -1;  // no style of the rack: each machine its own

inline const char* genreName(int g) {
	static const char* const n[kGenres] = {"FOREST", "FULL-ON", "GOA",     "DARKPSY", "HI-TECH", "PSYCHILL", "DOWNTMPO", "AMBIENT",
	                                       "DUB",    "TECHNO",  "HRDTECHN", "TEKNO",  "TRIBE",   "HARDTEK",  "HARDCORE", "ACID",
	                                       "MENTAL", "ACIDCORE",  // (lot 0812D mental)
	                                       "PROG",                // (lot 1212 styles)
	                                       "DUBTECH", "HOUSE", "MINIMAL", "TRANCE", "TRIPHOP",  // (corr genres)
	                                       "FUNK", "DISCO", "DNB", "BREAKS", "HIPHOP", "AFRO", "IDM", "WORLD",
	                                       "JAZZ", "SWING", "CLASSIC"};
	return g >= 0 && g < kGenres ? n[g] : "OWN";
}
/// The pad of a genre while Shift + New is held on Session: row 1 (bottom,
/// row 0 of the events) = genres 1-8, row 2 = 9-16. -1 = none there.
/// (lot 0812D mental) Row 3: MENTAL, ACIDCORE on its first two pads; (lot 1212
/// styles) PROG on its third. (corr genres) Row 3 pads 4-8 DUBTECH ... TRIPHOP,
/// row 4 FUNK ... WORLD, row 5 JAZZ, SWING, CLASSIC (rows 7-8: target, history).
constexpr int kGenreRows = 5;
inline int genreAt(int row, int col) {
	if (col < 0 || col >= 8 || row < 0 || row >= kGenreRows)
		return -1;
	const int g = row * 8 + col;
	return g < kGenres ? g : -1;
}

/// A name as it is compared: capitals and digits only ("FULL-ON" = "FULLON",
/// "HI-TECH" = "HITECH", "PSY ROLL" = "PSYROLL").
inline void normName(const char* in, char* out, size_t size) {
	size_t k = 0;
	for (; in && *in && k + 1 < size; in++) {
		char c = *in;
		if (c >= 'a' && c <= 'z')
			c = static_cast<char>(c - 'a' + 'A');
		if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
			out[k++] = c;
	}
	if (size)
		out[k] = 0;
}

/// The names a machine's style may have for genre `g`, nearest first
/// ("" ends the list). The first that one of the machine's styles has wins.
/// (lot 1212 styles) Each list ends on a neighbour every machine with styles
/// has (FULL-ON / PSY, TEKNO / TRIBE, PSYCHILL / CHILL...): a genre always
/// finds a style, the nearest by this order, never the first come
/// (tests/test_lot1212_styles_unify.cpp prints the table).
inline const char* const* genreAliases(int g) {
	static const char* const forest[] = {"FOREST", "FORET", "DARKPSY", "DARK", "PSY", ""};  // (lot 1212 styles) FORET: LUCIOLE's
	static const char* const fullon[] = {"FULLON", "PSYFULL", "PSY", "PSYROLL", "PSYLEAD", "TRANCE", ""};
	static const char* const goa[] = {"GOA", "PSY", "FULLON", ""};
	static const char* const darkpsy[] = {"DARKPSY", "DARK", "DKPSYBS", "FOREST", "PSY", ""};
	static const char* const hitech[] = {"HITECH", "DARKPSY", "DARK", "FULLON", "PSY", ""};
	static const char* const psychill[] = {"PSYCHILL", "CHILL", "PSYCHBS", ""};
	static const char* const downtempo[] = {"DOWNTMPO", "DOWNTEMPO", "DOWNTEMP", "DOWNTBS", "CHILL", ""};
	static const char* const ambient[] = {"AMBIENT", "AMBTIDE", "COSMOS", "CHILL", ""};
	static const char* const dub[] = {"DUB", "DUBDRIFT", "DEEP", "REGGAE", "PSYCHILL", "CHILL", ""};
	static const char* const techno[] = {"TECHNO", "TEKPUMP", "MINIMAL", "TEKNO", "TRIBE", ""};
	static const char* const hardtechno[] = {"HRDTECHN", "HARDTECH", "HARDTECHNO", "HARD", "INDUS", "TEKNO", "TECHNO", "TRIBE", ""};
	static const char* const tekno[] = {"TEKNO", "TEKPUMP", "TRIBE", "TECHNO", ""};
	static const char* const tribe[] = {"TRIBE", "TRIBACID", "TEKNO", "TECHNO", ""};
	static const char* const hardtek[] = {"HARDTEK", "TEKNO", "TRIBE", "TECHNO", ""};
	static const char* const hardcore[] = {"HARDCORE", "HCSTROBE", "HARDTEK", "TEKNO", "TRIBE", "TECHNO", ""};
	static const char* const acid[] = {"ACID", "MENTAL", "ACIDCORE", "ACIDWOB", "TRIBACID", "TEKNO", "TRIBE", ""};
	// (lot 0812D mental) the machines' MENTAL / ACIDCORE first, else their nearest acid or tekno
	static const char* const mental[] = {"MENTAL", "ACIDCORE", "ACID", "TRIBACID", "ACIDSCR", "TEKNO", "HARDTEK", "TRIBE", ""};
	static const char* const acidcore[] = {"ACIDCORE", "MENTAL", "ACID", "TRIBACID", "ACIDSCR", "HARDCORE", "HARDTEK", "TEKNO", "TRIBE", ""};
	// (lot 1212 styles) the progressive psy: its own, else the psy that rolls slow (FORET's PSY,
	// RACINE's ROLLING, SENTIER's PSY 138), else the full-on
	static const char* const prog[] = {"PROG", "PROGRESSIVE", "PROGPSY", "PSY", "ROLLING", "PSYROLL", "PSYLEAD", "FULLON", ""};
	// (corr genres, G24) the 16 of the jazzy, the groovy, the club and the
	// classical (ANALYSE_FINALE genres § 5.2): the name, its neighbours, then a
	// style every machine has. IDM never FREE (T38: FREE has no genre).
	static const char* const dubtech[] = {"DUBTECH", "DUBTECHNO", "DUB", "DEEP", "DUBDRIFT", "TECHNO", "MINIMAL", "TEKNO", "TRIBE", ""};
	static const char* const house[] = {"HOUSE", "DEEPHOUSE", "DEEP", "GARAGE", "AFROHOUS", "DISCO", "TECHNO", "TEKNO", "TRIBE", ""};
	static const char* const minimal[] = {"MINIMAL", "MICRO", "TECHNO", "TEKPUMP", "TEKNO", "TRIBE", ""};
	static const char* const trance[] = {"TRANCE", "PROG", "PSYLEAD", "FULLON", "PSY", "GOA", ""};
	static const char* const triphop[] = {"TRIPHOP", "DOWNTMPO", "LOFI", "BOOMBAP", "DOWNTBS", "CHILL", ""};
	static const char* const funk[] = {"FUNK", "UKFUNKY", "DISCO", "BOOMBAP", "DOWNTMPO", "CHILL", ""};
	static const char* const disco[] = {"DISCO", "FUNK", "HOUSE", "DOWNTMPO", "TECHNO", "TEKNO", "TRIBE", ""};
	static const char* const dnb[] = {"DNB", "JUNGLE", "BREAKS", "REESE", "DOWNTMPO", "TEKNO", "TRIBE", "TECHNO", ""};
	static const char* const breaks[] = {"BREAKS", "BREAK", "ELECTRO", "DNB", "BOOMBAP", "DOWNTMPO", "TEKNO", "TRIBE", "TECHNO", ""};
	static const char* const hiphop[] = {"HIPHOP", "BOOMBAP", "LOFI", "TRAP", "DOWNTMPO", "CHILL", ""};
	static const char* const afro[] = {"AFRO", "AFROHOUS", "AMAPIANO", "GQOM", "LATIN", "HOUSE", "TRIBE", "TEKNO", "TECHNO", ""};
	static const char* const idm[] = {"IDM", "GLITCH", "EUCLID", "LABY", "BREAKS", "DOWNTMPO", "CHILL", ""};
	static const char* const world[] = {"WORLD", "ORIENT", "LATIN", "AFRO", "BAZAAR", "PSYCHILL", "CHILL", ""};
	static const char* const jazz[] = {"JAZZ", "WALKING", "LOFI", "BOOMBAP", "DEEP", "DOWNTMPO", "CHILL", ""};
	static const char* const swing[] = {"SWING", "JAZZ", "WALKING", "FUNK", "HOUSE", "DOWNTMPO", "CHILL", ""};
	static const char* const classic[] = {"CLASSIC", "CINEMA", "SONG", "CHOIR", "BELLS", "AMBIENT", "AMBTIDE", "COSMOS", "CHILL", ""};
	static const char* const none[] = {""};
	static const char* const* const t[kGenres] = {forest, fullon, goa,   darkpsy, hitech,  psychill, downtempo, ambient,
	                                              dub,    techno, hardtechno, tekno, tribe, hardtek,  hardcore,  acid,
	                                              mental, acidcore, prog,
	                                              dubtech, house, minimal, trance, triphop,  // (corr genres)
	                                              funk, disco, dnb, breaks, hiphop, afro, idm, world,
	                                              jazz, swing, classic};
	return g >= 0 && g < kGenres ? t[g] : none;
}

/// The machine's own style for genre `g`: `nameOf(i)` names its style i
/// (0 .. count-1, the numbers of its GEN page). -1 = nothing close (it keeps
/// its own), or `g` is not a genre.
template <typename NameOf>
int localStyle(int g, int count, NameOf nameOf) {
	if (g < 0 || g >= kGenres || count <= 0)
		return -1;
	char want[24], have[24];
	for (const char* const* a = genreAliases(g); (*a)[0]; a++) {
		normName(*a, want, sizeof(want));
		for (int i = 0; i < count; i++) {
			normName(nameOf(i), have, sizeof(have));
			if (!std::strcmp(want, have))
				return i;
		}
	}
	return -1;
}

/// (corr2 genres, N10 / E15, U33, U34, U29) The names one machine tries first
/// for genre `g`, before the common list (nullptr = the common list only).
/// `machine` is the module's Instrument::buttonMapName() ("Epine", "Friche",
/// "Canopee"...). Each list ends on a style the machine has today: a style a
/// lot adds later (EPINE / GRAINE FUNK, DNB, JAZZ; BRUME HOUSE; CANOPEE DNB,
/// BREAKS) wins as soon as it exists, the named fallback before that.
inline const char* const* machineAliases(const char* machine, int g) {
	if (!machine || !machine[0] || g < 0 || g >= kGenres)
		return nullptr;
	auto is = [machine](const char* m) { return !std::strcmp(machine, m); };
	// FRICHE: the soft club genres on its calm drones (TEKNO before: the hardest under the softest)
	static const char* const fricheSoft[] = {"DUB", "AMBIENT", ""};
	// EPINE, GRAINE (percussion): their styles of the genre (lot rythme), else a grid of that tempo
	static const char* const pFunk[] = {"FUNK", "TRIBE", ""};
	static const char* const pDisco[] = {"DISCO", "FUNK", "HOUSE", "TECHNO", ""};
	static const char* const pDnb[] = {"DNB", "TEKNO", "TRIBE", ""};
	static const char* const pBreaks[] = {"BREAKS", "DNB", "TECHNO", ""};
	static const char* const pHiphop[] = {"HIPHOP", "BOOMBAP", "DUB", ""};
	static const char* const pTriphop[] = {"TRIPHOP", "BOOMBAP", "DUB", ""};
	static const char* const pIdm[] = {"IDM", "GLITCH", "BREAKS", "INDUS", ""};
	static const char* const pJazz[] = {"JAZZ", "AMBIENT", ""};
	static const char* const pSwing[] = {"SWING", "JAZZ", "TECHNO", ""};
	// ROSEE (struck textures): off-beat strikes for the groove, the bells for the jazz
	static const char* const rFunk[] = {"FUNK", "MINIMAL", ""};
	static const char* const rDisco[] = {"DISCO", "TECHNO", ""};
	static const char* const rDub[] = {"DUB", ""};
	static const char* const rBreaks[] = {"BREAKS", "GLITCH", ""};
	static const char* const rBells[] = {"BELLS", ""};
	// BRUME (pads): its HOUSE (lot melodie) or the deep pad for the club, the dub for the slow beats
	static const char* const bHouse[] = {"HOUSE", "DEEP", ""};
	static const char* const bDnb[] = {"SHIMMER", "DEEP", ""};
	static const char* const bDub[] = {"DUB", "DEEP", ""};
	static const char* const bIdm[] = {"SHIMMER", "DAWN", ""};
	static const char* const bDeep[] = {"DEEP", ""};
	// CANOPEE: the m7 of the dub techno (U34, CANOPEE alone); IDM its nearest, not DOWNTMPO (U29)
	static const char* const cDubtech[] = {"DUBTECH", "DUBTECHNO", "TECHNO", ""};
	static const char* const cIdm[] = {"IDM", "AMBIENT", ""};
	// ECORCE: prefer the dedicated master, then its earlier fallback.
	static const char* const eDub[] = {"DUB", "DOWNTMPO", ""};
	static const char* const eIdm[] = {"IDM", "TECHNO", ""};
	static const char* const eSwing[] = {"SWING", "HOUSE", ""};
	static const char* const eFunk[] = {"FUNK", "HOUSE", ""};
	static const char* const eHiphop[] = {"HIPHOP", "FUNK", "DUB", ""};
	// SEVE (the modulation): the quarter pump for the four on the floor, the glitch for the breaks,
	// the swung pump for the electro swing, the slow breath for the jazz
	static const char* const sGlitch[] = {"GLITCH", ""};
	static const char* const sSwing[] = {"SWING", "TEK PUMP", ""};
	static const char* const sBreath[] = {"BREATH", ""};
	// (lot2012 console2) SEVE's own HOUSE (the soft quarter pump) and CLASSIC (the slow crescendo)
	static const char* const sHouse[] = {"HOUSE", "TEK PUMP", ""};
	static const char* const sClassic[] = {"CLASSIC", "AMB TIDE", ""};
	// SENTIER (the form): (lot2012 core2) its own SWING and FUNK forms now (the club form, HOUSE, before)
	static const char* const fSwing[] = {"SWING", "HOUSE", ""};
	static const char* const fFunk[] = {"FUNK", "HOUSE", ""};
	// CHANT: the afro house on the house sub-genres (TRIBE's acid riff before)
	static const char* const mDeep[] = {"DEEP", ""};
	if (is("Friche"))
		return g == G_HOUSE || g == G_MINIMAL || g == G_DUBTECH ? fricheSoft : nullptr;
	if (is("Epine") || is("Graine")) {
		switch (g) {
			case G_FUNK: return pFunk;
			case G_DISCO: return pDisco;
			case G_DNB: return pDnb;
			case G_BREAKS: return pBreaks;
			case G_HIPHOP: return pHiphop;
			case G_TRIPHOP: return pTriphop;
			case G_IDM: return pIdm;
			case G_JAZZ: return pJazz;
			case G_SWING: return pSwing;
			default: return nullptr;
		}
	}
	if (is("Rosee")) {
		switch (g) {
			case G_FUNK: return rFunk;
			case G_DISCO: return rDisco;
			case G_DNB: case G_HIPHOP: case G_TRIPHOP: return rDub;
			case G_BREAKS: return rBreaks;
			case G_JAZZ: case G_SWING: return rBells;
			default: return nullptr;
		}
	}
	if (is("Brume")) {
		switch (g) {
			case G_FUNK: case G_DISCO: return bHouse;
			case G_DNB: return bDnb;
			case G_BREAKS: case G_HIPHOP: case G_TRIPHOP: return bDub;
			case G_IDM: return bIdm;
			case G_JAZZ: case G_SWING: return bDeep;
			default: return nullptr;
		}
	}
	if (is("Canopee"))
		return g == G_DUBTECH ? cDubtech : (g == G_IDM ? cIdm : nullptr);
	if (is("Ecorce")) {
		switch (g) {
			case G_FUNK: return eFunk;
			case G_HIPHOP: return eHiphop;
			case G_TRIPHOP: return eDub;
			case G_IDM: return eIdm;
			case G_SWING: return eSwing;
			default: return nullptr;
		}
	}
	if (is("SEVE")) {
		switch (g) {
			case G_HOUSE: case G_DISCO: case G_FUNK: case G_AFRO: return sHouse;  // (lot2012 console2) TEK PUMP's before
			case G_CLASSIC: return sClassic;
			case G_IDM: case G_BREAKS: case G_DNB: return sGlitch;
			case G_SWING: return sSwing;
			case G_JAZZ: return sBreath;
			default: return nullptr;
		}
	}
	// (corr 2212) SPORE (the leads): its lead styles, not RACINE's bass lines of the same names
	// (fourteen genres gave the lead a bass line). DUB, DNB...: no lead of theirs yet, the nearest.
	static const char* const lHouse[] = {"HOUSELD", "RIFF", ""};
	static const char* const lFunk[] = {"FUNKLD", "HOUSELD", ""};
	static const char* const lTechno[] = {"TEKNO", "HRDTECHN", ""};
	static const char* const lAcid[] = {"ACIDSCR", "MENTAL", ""};
	static const char* const lProg[] = {"TRANCE", "FULLON", ""};
	static const char* const lSlow[] = {"DOWNTMPO", "PSYCHILL", ""};
	static const char* const lDeep[] = {"PSYCHILL", "DOWNTMPO", ""};
	static const char* const lRiff[] = {"RIFF", ""};
	if (is("Spore") || is("SPORE")) {
		switch (g) {
			case G_HOUSE: case G_MINIMAL: case G_AFRO: return lHouse;
			case G_FUNK: case G_DISCO: case G_BREAKS: return lFunk;
			case G_TECHNO: return lTechno;
			case G_ACID: return lAcid;
			case G_PROG: return lProg;
			case G_DUB: case G_HIPHOP: return lSlow;
			case G_DUBTECH: return lDeep;
			case G_DNB: case G_IDM: return lRiff;
			default: return nullptr;
		}
	}
	if (is("SENTIER"))
		return g == G_FUNK ? fFunk : (g == G_SWING ? fSwing : nullptr);
	if (is("CHANT"))
		return g == G_AFRO ? mDeep : nullptr;
	// ATELIER: DNB now matches directly through the common list.
	static const char* const aDark[] = {"DARK", "TECHNO", ""};
	static const char* const aIdm[] = {"AMBIENT", "CHILL", ""};
	static const char* const aLofi[] = {"LO-FI", "CHILL", ""};
	if (is("Atelier") || is("Lisiere")) {
		switch (g) {
			case G_HARDTECHNO: case G_HARDTEK: case G_HARDCORE: return aDark;
			case G_IDM: return aIdm;
			case G_DOWNTEMPO: return aLofi;
			default: return nullptr;
		}
	}
	return nullptr;
}
/// (corr2 genres, N10) localStyle for one machine: its own list first
/// (machineAliases), then the common one. A machine without a list: localStyle.
template <typename NameOf>
int localStyleOf(const char* machine, int g, int count, NameOf nameOf) {
	if (const char* const* a = machineAliases(machine, g)) {
		char want[24], have[24];
		for (; (*a)[0]; a++) {
			normName(*a, want, sizeof(want));
			for (int i = 0; i < count; i++) {
				normName(nameOf(i), have, sizeof(have));
				if (!std::strcmp(want, have))
					return i;
			}
		}
	}
	return localStyle(g, count, nameOf);
}

// --- (lot 0812I session2) the tempo of a genre, the half tempo ----------------------
/// The typical tempo of genre `g` (SENTIER's style of that name: kStyleTempo;
/// ACID, which SENTIER has not, 138), 0 = none.
inline int genreTempo(int g) {
	static const int t[kGenres] = {155, 146, 148, 150, 185, 105, 95,  80,  //
	                               120, 130, 150, 175, 175, 180, 190, 138,  //
	                               170, 180, 134,   // (24/12, the owner: 190 and 200 were too fast) MENTAL ACIDCORE; (lot 1212 styles) PROG 134
	                               118, 122, 126, 138, 90,             // (corr genres) DUBTECH HOUSE MINIMAL TRANCE TRIPHOP
	                               104, 118, 174, 130, 88, 120, 120, 100,  // FUNK DISCO DNB BREAKS HIPHOP AFRO IDM WORLD
	                               140, 124, 80};                      // JAZZ SWING CLASSIC
	return g >= 0 && g < kGenres ? t[g] : 0;
}
/// (corr genres, G27 / T37) The swing a genre brings with its tempo, when the
/// swing was not turned by hand (Core: genreSwingFree), and in eighths or
/// not (JAZZ, SWING: the eighths of the jazz); 0 elsewhere (straight).
inline float genreSwing(int g, bool* eighths = nullptr) {
	float s = 0.f;
	bool e = false;
	switch (g) {
		case G_HOUSE: s = 0.15f; break;
		case G_TRIPHOP: s = 0.1f; break;
		case G_FUNK: s = 0.2f; break;
		case G_HIPHOP: s = 0.45f; break;
		// (corr2 genres, N2 / E13) the "and" near the triplet: JAZZ 0.658 of the beat
		// (1.9:1, the ride's 2:1 at 140), SWING 0.633 (1.7:1); 0.65 / 0.55 before
		// (0.608 / 0.592: 1.55:1 where the display said 65 %)
		case G_JAZZ: s = 0.95f; e = true; break;
		case G_SWING: s = 0.8f; e = true; break;
		default: break;
	}
	if (eighths)
		*eighths = e;
	return s;
}
/// (corr genres, T37) The scales Core proposes for a genre (never set: said
/// on the display), "" = none.
inline const char* genreScaleHint(int g) {
	switch (g) {
		case G_JAZZ: return "Old / Bright";
		case G_SWING: return "Bright / Warm";
		case G_FUNK: return "Warm / Old";
		case G_CLASSIC: return "Tense / Bright";
		case G_WORLD: return "Persian / Hirajosh";
		default: return "";
	}
}
/// (corr genres, T37) May a genre set the swing? Still the default (0) and in
/// sixteenths, or the swing a genre set last (`lastSet` < 0: none) unchanged.
inline bool genreSwingFree(float now, bool eighthsNow, float lastSet, bool lastEighths) {
	auto same = [](float a, float b) { return a > b - 0.001f && a < b + 0.001f; };
	if (same(now, 0.f) && !eighthsNow)
		return true;
	return lastSet >= 0.f && same(now, lastSet) && eighthsNow == lastEighths;
}
/// (corr genres, G34 / T43) The genre of a SENTIER style's name (its songs are
/// named for their style), kOwn = none: the same name, or DARK -> DARKPSY, PSY
/// (SENTIER's progressive at 138) -> PROG, CHILL -> PSYCHILL.
inline int genreOfName(const char* name) {
	if (!name || !name[0])
		return kOwn;
	char want[24], have[24];
	normName(name, want, sizeof(want));
	for (int g = 0; g < kGenres; g++) {
		normName(genreName(g), have, sizeof(have));
		if (!std::strcmp(want, have))
			return g;
	}
	if (!std::strcmp(want, "DARK"))
		return G_DARKPSY;
	if (!std::strcmp(want, "PSY"))
		return G_PROG;
	if (!std::strcmp(want, "CHILL"))
		return G_PSYCHILL;
	return kOwn;
}
constexpr float kTempoDefault = 120.f;  // Push Core's BPM at its start
/// A pad of genre may set the tempo when nobody chose one by hand: the
/// tempo is still the default, or the one a pad of genre set last (`lastSet`,
/// 0 = none; `rampTo` > 0: a glide under way towards it).
inline bool genreTempoFree(float now, float lastSet, float rampTo = 0.f) {
	auto same = [](float a, float b) { return a > b - 0.01f && a < b + 0.01f; };
	if (same(now, kTempoDefault))
		return true;
	return lastSet > 0.f && (same(now, lastSet) || same(rampTo, lastSet));
}
/// Shift + Tap Tempo: half the tempo (the psy's groove at a walk, the bridge
/// to the psychill), again = twice; within Push Core's 20..300.
inline float halfTempoTo(float bpm, bool halved) {
	const float to = halved ? bpm * 2.f : bpm * 0.5f;
	return to < 20.f ? 20.f : (to > 300.f ? 300.f : to);
}

// --- (lot 0812F, scenes) the target of the rack -------------------------------------
/// What a GEN of the rack writes (Session, Shift + New held + a pad of row
/// 7, pads 1-3): NOTES = the notes only on every machine that can keep its
/// sound; SOUND = the sounds only where the notes can stay; ALL = each
/// machine as its own GEN does it (its own TARGET: as before, the default).
/// A machine that cannot do NOTES or SOUND alone is left as it plays then.
enum Target { T_NOTES, T_SOUND, T_ALL, T_COUNT };
/// (souris) Asked by the help of the application alone (Instrument::exampleDo): the notes AND a
/// sound, whatever the machine's own TARGET says. Push and Core never send it.
constexpr int T_BOTH = T_COUNT;
inline const char* targetName(int t) {
	static const char* const n[T_COUNT] = {"NOTES", "SOUND", "ALL"};
	return t >= 0 && t < T_COUNT ? n[t] : "ALL";
}

// --- the seeds -----------------------------------------------------------------------
/// The next seed of the rack (Core's LCG, never 0).
inline uint32_t nextSeed(uint32_t s) {
	s = s * 1664525u + 1013904223u;
	return s ? s : 1u;
}
/// The seed a machine draws from: the GEN's seed and its own module id.
inline uint32_t machineSeed(uint32_t seed, int64_t id) {
	uint64_t x = (static_cast<uint64_t>(seed) << 32) ^ static_cast<uint64_t>(id) ^ 0x9E3779B97F4A7C15ull;
	x ^= x >> 33;
	x *= 0xFF51AFD7ED558CCDull;
	x ^= x >> 33;
	x *= 0xC4CEB9FE1A85EC53ull;
	x ^= x >> 33;
	uint32_t r = static_cast<uint32_t>(x);
	return r ? r : 1u;
}
/// What the display shows of a seed: "#4F2A".
inline void seedTag(uint32_t seed, char* out, size_t size) { std::snprintf(out, size, "#%04X", static_cast<unsigned>((seed ^ (seed >> 16)) & 0xFFFFu)); }
/// (lot 0812F, scenes) The four digits the display shows (seedTag), 1..FFFF.
inline uint32_t tagOf(uint32_t seed) {
	uint32_t t = (seed ^ (seed >> 16)) & 0xFFFFu;
	return t ? t : 1u;
}
/// (lot 0812F, scenes) The seed a GEN of the rack draws now from Core's LCG:
/// its four digits only, so that the seed shown (#4F2A) is the seed itself
/// and can be given back by hand (seedTag(tagOf(s)) == seedTag(s)).
inline uint32_t gestureSeed(uint32_t state) { return tagOf(state); }
/// (lot 0812F, scenes) Shift + New held + encoder 1-4: digit `digit` (0 =
/// the left one) of a seed to give back, moved by `delta` (wraps 0-F); never 0.
inline uint32_t dialSeed(uint32_t seed, int digit, int delta) {
	seed = tagOf(seed);
	if (digit < 0 || digit > 3)
		return seed;
	const int shift = 4 * (3 - digit);
	int d = static_cast<int>((seed >> shift) & 0xFu) + delta % 16;
	d = ((d % 16) + 16) % 16;
	seed = (seed & ~(0xFu << shift)) | (static_cast<uint32_t>(d) << shift);
	return seed ? seed : 1u;
}

// --- KEEP, a machine at a time ---------------------------------------------------------
/// The machines the rack's GEN leaves alone, by module id (saved).
struct KeepSet {
	static constexpr int kMax = 32;
	int64_t id[kMax] = {};
	int n = 0;
	bool has(int64_t m) const {
		for (int i = 0; i < n; i++)
			if (id[i] == m)
				return true;
		return false;
	}
	/// True = kept now.
	bool toggle(int64_t m) {
		for (int i = 0; i < n; i++)
			if (id[i] == m) {
				id[i] = id[--n];
				return false;
			}
		if (n >= kMax)
			return false;
		id[n++] = m;
		return true;
	}
	void clear() { n = 0; }
};

// --- the history of the GEN of the rack ------------------------------------------------
struct Entry {
	uint32_t seed = 0;
	int8_t genre = kOwn;
	int8_t scene = -1;
	int8_t target = T_ALL;  // (lot 0812F, scenes) the target of the rack then
};
/// The 8 last GEN of the rack, the newest first (pad 1 of row 8).
struct History {
	static constexpr int kMax = 8;
	Entry e[kMax];
	int n = 0;
	void push(const Entry& x) {
		for (int i = (n < kMax ? n : kMax - 1); i > 0; i--)
			e[i] = e[i - 1];
		e[0] = x;
		if (n < kMax)
			n++;
	}
	const Entry* at(int k) const { return k >= 0 && k < n ? &e[k] : nullptr; }
	void clear() { n = 0; }
};

// --- the second time of a GEN: the machines that follow --------------------------------
/// A GEN of the rack in two times: those that give (FORET's kick, CANOPEE's
/// chords, and every machine that reads nobody) first; those that read them
/// (RACINE, SPORE, CHANT: Instrument::rackGenPhase() 1) once the first have
/// landed: on the bar after the next one while the clock runs (the first
/// land on the next bar, then FORET publishes its kick), at once otherwise
/// (after kStoppedSeconds: FORET publishes its kick every 64 samples).
struct Follow {
	static constexpr int kMax = 32;
	static constexpr double kStoppedSeconds = 0.05;
	struct Ask {
		uint32_t ref = 0;  // core::Registry::Ref
		int what = 0;
		uint32_t seed = 0;
		int genre = kOwn;
		int pattern = -1;
		int target = T_ALL;  // (lot 0812F, scenes)
	};
	Ask ask[kMax];
	int n = 0;
	bool waiting = false;
	bool byTick = false;
	int64_t tick = 0;  // fire when the transport reaches it (byTick)
	double at = 0.0;   // fire when Core's clock reaches it (otherwise)
	void clear() {
		n = 0;
		waiting = false;
	}
	bool add(const Ask& a) {
		if (n >= kMax)
			return false;
		ask[n++] = a;
		return true;
	}
	/// Armed after the first time: `running` the clock, `tick` now, `ticksPerBar`.
	void arm(bool running, int64_t nowTick, int ticksPerBar, double now) {
		waiting = n > 0;
		byTick = running;
		if (running) {
			int64_t bar = ticksPerBar > 0 ? (nowTick / ticksPerBar + 1) * ticksPerBar : nowTick;
			tick = bar + (ticksPerBar > 0 ? ticksPerBar / 16 : 0);  // a sixteenth after the bar the first land on
		}
		at = now + kStoppedSeconds;
	}
	/// Time to ask them? (the clock stopped meanwhile: by Core's clock).
	bool due(bool running, int64_t nowTick, double now) const {
		if (!waiting)
			return false;
		if (byTick && running)
			return nowTick >= tick;
		return now >= at;
	}
};

// --- the rack's Undo -------------------------------------------------------------------
/// The machines the last GEN / MUTATE / ANCHOR of the rack touched: Undo on
/// Session (right after it) sends each its own Undo. Disarmed by an edit of
/// the scenes and by the Undo itself.
struct Touched {
	static constexpr int kMax = 64;
	uint32_t ref[kMax] = {};
	int n = 0;
	bool armed = false;
	int what = 0;
	void begin(int w) {
		n = 0;
		armed = false;
		what = w;
	}
	void add(uint32_t r) {
		if (r && n < kMax)
			ref[n++] = r;
		armed = n > 0;
	}
	void disarm() { armed = false; }
};

// --- the words -------------------------------------------------------------------------
/// What Session says after a GEN / MUTATE / ANCHOR of the rack. `what` 1 GEN,
/// 2 MUTATE, 3 ANCHOR (core::RackGenAsk); `asked` the machines asked (the
/// followers included), `kept` those KEPT, `live` those that could not write
/// into a scene that does not play (they write only what they play),
/// `without` those with no GEN.
inline void sayText(int what, const char* scene, uint32_t seed, int genre, int asked, int kept, int live, int without, char* out,
                    size_t size) {
	if (!size)
		return;
	if (asked <= 0) {
		std::snprintf(out, size, kept > 0 ? "%s: every machine KEPT (Select + pad)" : "%s: no machine with GEN / MUTATE plays here",
		              scene);
		return;
	}
	char tag[8];
	seedTag(seed, tag, sizeof(tag));
	const char* m = asked == 1 ? "machine" : "machines";
	if (what == 1)
		std::snprintf(out, size, "GEN %s %s %s: %d %s", scene, tag, genre >= 0 ? genreName(genre) : "OWN", asked, m);
	else if (what == 3)
		std::snprintf(out, size, "%s: %d %s back to the anchor", scene, asked, m);
	else
		std::snprintf(out, size, "MUTATE %s: %d %s  Del+New=back", scene, asked, m);
	auto add = [&](int k, const char* fmt) {
		size_t len = std::strlen(out);
		if (k > 0 && len + 1 < size)
			std::snprintf(out + len, size - len, fmt, k);
	};
	add(kept, "  (%d kept)");
	add(live, "  (%d play only)");
	add(without, "  (%d without)");
}
/// (lot 0812F, scenes) The same with the target of the rack: "GEN A3 #4F2A
/// FOREST NOTES: 4 machines  (1 not NOTES)"; `off` = the machines that
/// cannot write that target alone (left as they play). ALL: as sayText.
inline void sayTextTarget(int what, const char* scene, uint32_t seed, int genre, int target, int asked, int kept, int live, int without,
                          int off, char* out, size_t size) {
	if (!size)
		return;
	if (what != 1 || target < 0 || target >= T_ALL) {
		sayText(what, scene, seed, genre, asked, kept, live, without, out, size);
		return;
	}
	if (asked <= 0 && off > 0 && kept == 0) {
		std::snprintf(out, size, "%s: no machine can GEN %s alone", scene, targetName(target));
		return;
	}
	if (asked <= 0) {
		sayText(what, scene, seed, genre, asked, kept, live, without, out, size);
		return;
	}
	char tag[8];
	seedTag(seed, tag, sizeof(tag));
	std::snprintf(out, size, "GEN %s %s %s %s: %d %s", scene, tag, genre >= 0 ? genreName(genre) : "OWN", targetName(target), asked,
	              asked == 1 ? "machine" : "machines");
	auto add = [&](int k, const char* fmt) {
		size_t len = std::strlen(out);
		if (k > 0 && len + 1 < size)
			std::snprintf(out + len, size - len, fmt, k);
	};
	add(kept, "  (%d kept)");
	add(live, "  (%d play only)");
	add(without, "  (%d without)");
	if (off > 0) {
		size_t len = std::strlen(out);
		if (len + 1 < size)
			std::snprintf(out + len, size - len, "  (%d not %s)", off, targetName(target));
	}
}

// --- the patch -------------------------------------------------------------------------
/// What Core saves ("rackGen"): "g=4 s=2545F491 k=12,99 h=4F2A11C0:0:3;..."
/// (genre, the seed of the rack, the KEEPs by module id, the history).
struct Saved {
	int genre = kOwn;
	uint32_t seed = 0x2545F491u;
	KeepSet keep;
	History hist;
	int target = T_ALL;  // (lot 0812F, scenes) " t=": absent = ALL (as before)
};
inline void toText(const Saved& s, char* out, size_t size) {
	if (!size)
		return;
	size_t k = 0;
	auto put = [&](const char* fmt, auto... a) {
		if (k + 1 >= size)
			return;
		int w = std::snprintf(out + k, size - k, fmt, a...);
		if (w > 0)
			k = k + static_cast<size_t>(w) < size ? k + static_cast<size_t>(w) : size - 1;
	};
	out[0] = 0;
	put("g=%d s=%08X k=", s.genre, static_cast<unsigned>(s.seed));
	for (int i = 0; i < s.keep.n; i++)
		put(i ? ",%lld" : "%lld", static_cast<long long>(s.keep.id[i]));
	put(" h=");
	for (int i = 0; i < s.hist.n; i++)
		put(i ? ";%08X:%d:%d:%d" : "%08X:%d:%d:%d", static_cast<unsigned>(s.hist.e[i].seed), s.hist.e[i].genre, s.hist.e[i].scene,
		    s.hist.e[i].target);  // (lot 0812F, scenes) its target last
	put(" t=%d", s.target);  // (lot 0812F, scenes)
}
/// Reads toText's words; nullptr (a patch of before) = the defaults.
inline void fromText(const char* text, Saved& s, int scenes) {
	s = Saved();
	if (!text)
		return;
	const char* p = std::strstr(text, "g=");
	if (p) {
		int g = std::atoi(p + 2);
		s.genre = g >= 0 && g < kGenres ? g : kOwn;
	}
	if ((p = std::strstr(text, "s=")) != nullptr) {
		uint32_t v = static_cast<uint32_t>(std::strtoul(p + 2, nullptr, 16));
		s.seed = v ? v : 1u;
	}
	if ((p = std::strstr(text, "k=")) != nullptr) {
		p += 2;
		while (*p && *p != ' ') {
			char* end = nullptr;
			long long v = std::strtoll(p, &end, 10);
			if (end == p)
				break;
			if (!s.keep.has(v))
				s.keep.toggle(v);
			p = *end == ',' ? end + 1 : end;
		}
	}
	if ((p = std::strstr(text, "h=")) != nullptr) {
		p += 2;
		Entry got[History::kMax];
		int n = 0;
		while (*p && *p != ' ' && n < History::kMax) {
			char* end = nullptr;
			Entry x;
			x.seed = static_cast<uint32_t>(std::strtoul(p, &end, 16));
			if (end == p || *end != ':')
				break;
			p = end + 1;
			long g = std::strtol(p, &end, 10);
			if (*end != ':')
				break;
			p = end + 1;
			long sc = std::strtol(p, &end, 10);
			x.genre = static_cast<int8_t>(g >= 0 && g < kGenres ? g : kOwn);
			x.scene = static_cast<int8_t>(sc >= 0 && sc < scenes ? sc : -1);
			if (*end == ':') {  // (lot 0812F, scenes) its target (absent in a patch of before: ALL)
				p = end + 1;
				long t = std::strtol(p, &end, 10);
				x.target = static_cast<int8_t>(t >= 0 && t < T_COUNT ? t : static_cast<long>(T_ALL));
			}
			if (x.seed)
				got[n++] = x;
			p = *end == ';' ? end + 1 : end;
		}
		for (int i = n - 1; i >= 0; i--)
			s.hist.push(got[i]);  // the newest first again
	}
	if ((p = std::strstr(text, " t=")) != nullptr) {  // (lot 0812F, scenes)
		int t = std::atoi(p + 3);
		s.target = t >= 0 && t < T_COUNT ? t : static_cast<int>(T_ALL);
	}
}

}  // namespace rackgen
}  // namespace core
