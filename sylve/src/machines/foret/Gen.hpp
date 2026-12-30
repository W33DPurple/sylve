#pragma once
// FORÊT — the pattern generator (GEN: Shift + New) and MUTATE (New), 26/10/2026.
// Pure C++17, nothing allocated, no state: the same seed and the same settings
// give the same pattern (a turn of a GEN encoder re-shapes with the same seed).
//
// GEN writes a whole new pattern on the tracks that are not kept (KEEP, a bit
// a track). Each track plays a ROLE that comes from its voice (the kit's
// voices: a bass drum, a snare or a clap, a closed hat or a shaker, an open
// hat or a cymbal, a percussion, a tuned voice) and the kick is the side
// chain's track (SC Trk: track 1 in every kit), whatever its voice. A style
// is a grid of chances for each role over a bar of sixteenths:
//   PSY       forest psytrance: the kick on every beat and nothing else, the
//             open hat on the off-beats, rolling sixteenths of closed hat,
//             the clap rare, percussion in the gaps
//   PSYCHILL  half time, spacious: the kick on 1 (and late in the bar), the
//             snare on 3, swung eighths of hat, sparse percussion
//   TECHNO    four on the floor, the clap on 2 and 4, off-beat hats, rolling
//             percussion
//   HOUSE     four on the floor, the clap on 2 and 4, open hats on the
//             off-beats, shuffled sixteenths, syncopated congas
//   DnB       two-step: the kick on 1 and the "and" of 3, the snare on 2 and
//             4, ghost notes of snare, quick hats
//   BREAK     a break (amen-like): kicks on 1 and around 3, the snare on 2
//             and 4 with ghosts around it, eighths of hat
//   DUB       one drop: the kick and the rim together on 3, skanks of hat on
//             the off-beats, much air (COMPLEX brings steppers)
//   ORIENT    Middle-Eastern: the darbuka's DOUM (the kick's role) and TEK
//             (the snare's), KA ornaments on the hats, the riqq's jingles on
//             the percussion. A length of 14 or 28 = 7/8 (3+2+2), 18 or 36
//             = 9/8 (karsilama 2+2+2+3); any other: maqsum, baladi or saidi
//             in 4/4 with their accents.
// DENSITY scales the chances, SWING pushes the off-beat sixteenths late,
// GHOSTS adds soft hits (velocity 40), FILLS writes hits with the condition
// FILL at the end of the track (FILL held or ENERGY at its top plays them),
// COMPLEX adds syncopations (and ratchets towards the top).
//
// MUTATE (New): a variation of the tracks not kept, as strong as MUTATE says:
// hits move to a neighbour or go, soft hits come, the velocities move; the
// kick's beats stay.
#include "Pattern.hpp"
#include "../../core/Liberty.hpp"  // (lot 1212 styles) LIBERTE
#include "../MeterGrid.hpp"  // (lot2012 mesure2) a bar of the rack's meter

#include <cstdint>
#include <numeric>

namespace foret {

// (SONS4, 2026-11-18) A second page of eight, after them (the numbers are
// saved by key, "style"): Shift + New held, the pads of row 3 (the first
// page on row 1, the mutations on row 2):
//   TRAP      half time at 140: the snare on 3, the 808 under the kick, hats
//             in eighths with rolls (ratchets of 2, 3, 4, 6 whose velocity climbs)
//   AFRO      afro house / amapiano: four on the floor, a log drum (LOW) on the
//             3-3-2, shakers in sixteenths, congas around the beat
//   GARAGE    UK garage, 2-step: the kick on 1 and the "and" of 3, the snare on
//             2 and 4, shuffled hats (a swing of 35 % at least)
//   DUBSTEP   half time at 140: the kick on 1, the snare on 3, much air
//   REGGAETON the dembow: the kick on every beat, the snare on 3-3-2
//   BOOMBAP   hip-hop at 90: the kick on 1 and around 3, the snare on 2 and
//             4 with ghost notes, swung hats (45 % at least)
//   LATIN     the son clave 3-2 on the percussion, the cascara on the hats,
//             the cowbell on the beats, the tumbao's anticipated bass
//   FUNK      for the acoustic kit: the kick on 1, the "and" of 1 and 3, the
//             snare on 2 and 4 with ghosts, sixteenths of hat (20 % swing)
// (v2 styles rythme, 2026-11-23) A third page and a fourth (Shift + New held +
// Right, then a pad of row 1: core/StylePages.hpp), the owner's styles of the
// free parties, hard and psy, and the chill ones:
//   TEKNO     tribe / tekno at 175: the kick on every beat, the open hat on
//             the off-beats, tribal toms rolling, a snare that comes in rolls
//   HARDTEK   hardtek at 180: the kick on every beat (a stomp before the bar),
//             the clap on 2 and 4, eighths of hat, industrial percussion
//   HARDTECH  hard techno at 150: the kick and its rumble (the low drum on
//             the off sixteenths), the clap on 2 and 4, a ride on the off-beat
//   HARDCORE  hardcore / gabber at 190: the kick on every beat and nothing
//             near it, the open hat on the off-beats, a snare on 4, sparse
//   GOA       goa at 145: the kick on every beat, sixteenths of hat, the clap
//             on 2 and 4, toms and rolls of 3 and 4 in the step
//   FULLON    full-on at 145: the kick on every beat, the open hat off, the
//             clap on 2 and 4, rolling percussion
//   DARKPSY   dark psy at 150: the kick on every beat, dense percussion and
//             ticks everywhere, rolls of 3, 4, 6
//   HITECH    hi-tech at 190: the kick on every beat, glitches: rolls of 4, 6
//             and 8 in the step (finer than 1/32: 1/64, 1/96, 1/128)
//   AMBIENT   a pulse that hardly is: a few soft hits, much air
//   DOWNTMPO  downtempo / trip-hop at 90: the kick on 1 and around 3, the
//             snare on 2 and 4, swung hats
// Their kick never syncopates (it is the pulse); MUTATE keeps to their grid.
// (v4 balayage, 2026-11-23) Three more on the fourth page, after DOWNTMPO:
//   TRIBE     the free parties of Spiral Tribe at 175: the kick on every beat,
//             the open hat off the beat, the toms (PERC) leading and rolling,
//             a snare that comes late in the bar, acid in the TONE
//   FOREST    forest psy at 155: the kick on every beat, dense small clicks on
//             the percussion and the hats (rolls of 3 and 4), a rare snare
//   INDUS     industrial techno at 138: a kick that may break the four (a
//             double on the fourth beat), clanks on the off sixteenths, the
//             clap on 2 and 4, metal hats
// (lot 0812D mental, 2026-12-08) Two more after INDUS, the owner's acid of the
// free party (ANALYSE_0712 SYNTHESE G1; Six ou Sept), on the fourth page:
//   MENTAL    acid mental at 190: the kick on every beat, saturated, its long
//             tail in Core's key IS the bass (the MENTAL kit: HARDTAIL), nothing
//             low between; tight closed hats on the sixteenths, the open hat
//             off the beat, the clap rare, rolls of the snare and the toms
//   ACIDCORE  acidcore at 200: the same, harder: a stomp before the bar now
//             and then, rolls everywhere, the crash on the phrase
enum GenStyle : uint8_t { GS_PSY, GS_PSYCHILL, GS_TECHNO, GS_HOUSE, GS_DNB, GS_BREAK, GS_DUB, GS_ORIENT,
	GS_TRAP, GS_AFRO, GS_GARAGE, GS_DUBSTEP, GS_REGGAETON, GS_BOOMBAP, GS_LATIN, GS_FUNK,
	GS_TEKNO, GS_HARDTEK, GS_HARDTECH, GS_HARDCORE, GS_GOA, GS_FULLON, GS_DARKPSY, GS_HITECH,  // (v2 styles rythme)
	GS_AMBIENT, GS_DOWNTEMPO, GS_TRIBE, GS_FOREST, GS_INDUS,  // (v4 balayage) + 3
	GS_MENTAL, GS_ACIDCORE,  // (lot 0812D mental) + 2
	GS_FREE,  // (lot 1212 styles) no genre's frame: every role by chance, no four on the floor, LIBERTE 50 % at least
	GS_MINIMAL, GS_DISCO, GS_JAZZ, GS_SWING, GS_DUBTECH, GS_TRANCE,  // (corr rythme, C15) the rack's genres, at the end: a style saved keeps its number
	GS_CLASSIC,  // (corr2 rythme, R10, U22) the rack's CLASSIC: the orchestra (timpani), no kick
	GS_ELECTRO, GS_HARDSTYL, GS_DRILL,
	GS_AMAPIANO, GS_GQOM, GS_BAILE, GS_JERSEY, GS_UKFUNKY, GS_KWAITO, GS_BOUNCE, GS_AFROHOUS, GS_PHONK, GS_EBM, GS_REGGAE,
	kGenStyles };
constexpr const char* kGenStyleSteps =
	"PSY|PSYCHILL|TECHNO|HOUSE|DNB|BREAKS|DUB|ORIENT|TRAP|AFRO|GARAGE|DUBSTEP|REGGAETN|BOOMBAP|LATIN|FUNK"
	"|TEKNO|HARDTEK|HARDTECH|HARDCORE|GOA|FULL-ON|DARKPSY|HI-TECH|AMBIENT|DOWNTMPO|TRIBE|FOREST|INDUS"
	"|MENTAL|ACIDCORE|FREE"  // (lot 0812D mental), (lot 1212 styles)
	"|MINIMAL|DISCO|JAZZ|SWING|DUBTECH|TRANCE"  // (corr rythme, C15)
	"|CLASSIC|ELECTRO|HARDSTYL|DRILL"
	"|AMAPIANO|GQOM|BAILE|JERSEY|UKFUNKY|KWAITO|BOUNCE|AFROHOUS|PHONK|EBM|REGGAE";  // (corr2 rythme, R10)
// (v6) The names shown, written as RACINE and LIANE write the same genres
// (FULL-ON, HI-TECH, DNB, BREAKS); saved by kGenStyleKeys, never by these.
constexpr const char* kGenStyleNames[kGenStyles] = {"PSY", "PSYCHILL", "TECHNO", "HOUSE", "DNB", "BREAKS", "DUB", "ORIENT",
                                                    "TRAP", "AFRO", "GARAGE", "DUBSTEP", "REGGAETN", "BOOMBAP", "LATIN", "FUNK",
                                                    "TEKNO", "HARDTEK", "HARDTECH", "HARDCORE", "GOA", "FULL-ON", "DARKPSY", "HI-TECH",
                                                    "AMBIENT", "DOWNTMPO", "TRIBE", "FOREST", "INDUS",
                                                    "MENTAL", "ACIDCORE", "FREE",  // (lot 0812D mental), (lot 1212 styles)
                                                    "MINIMAL", "DISCO", "JAZZ", "SWING", "DUBTECH", "TRANCE",  // (corr rythme, C15)
                                                    "CLASSIC", "ELECTRO", "HARDSTYL", "DRILL",
	"AMAPIANO", "GQOM", "BAILE", "JERSEY", "UKFUNKY", "KWAITO", "BOUNCE", "AFROHOUS", "PHONK", "EBM", "REGGAE"};  // (corr2 rythme, R10)
constexpr const char* kGenStyleKeys[kGenStyles] = {"psy", "psychill", "techno", "house", "dnb", "break", "dub", "orient",
                                                   "trap", "afro", "garage", "dubstep", "reggaeton", "boombap", "latin", "funk",
                                                   "tekno", "hardtek", "hardtech", "hardcore", "goa", "fullon", "darkpsy", "hitech",
                                                   "ambient", "downtempo", "tribe", "forest", "indus",
                                                   "mental", "acidcore", "free",  // (lot 0812D mental), (lot 1212 styles)
                                                   "minimal", "disco", "jazz", "swing", "dubtech", "trance",  // (corr rythme, C15)
                                                   "classic", "electro", "hardstyl", "drill",
	"amapiano", "gqom", "baile", "jersey", "ukfunky", "kwaito", "bounce", "afrohous", "phonk", "ebm", "reggae"};  // (corr2 rythme, R10)
/// (SONS4) The styles a page: the pads of Shift + New (row 1 the first page, row 3 the second).
constexpr int kGenStylePage = 8;
/// (v6) The order of the styles on the pads of Shift + New (the numbers saved
/// never move): page 1 the eight of before as they were (the hands know them),
/// then a genre a page: psy and chill; tekno, hard and the bass; the world.
/// (v9 gen browse, 2026-11-23) Pages 2 to 4 follow Browse's families (FOREST
/// PSY, PSY CHILL, ACOUSTIC, TECHNO, HOUSE, BREAKS/DNB, HIPHOP/LOFI, HARD/PSY),
/// each style where its kit is (GenSound.hpp kStyleBrowseKit), in the order
/// of the kits on the family's page; page 1 stays the eight of before.
constexpr int kGenStyleOrder[kGenStyles] = {
	GS_PSY, GS_PSYCHILL, GS_TECHNO, GS_HOUSE, GS_DNB, GS_BREAK, GS_DUB, GS_ORIENT,
	GS_GOA, GS_FOREST, GS_AMBIENT, GS_DOWNTEMPO, GS_FUNK, GS_LATIN, GS_HARDTECH, GS_HARDTEK,  // FOREST PSY, PSY CHILL, ACOUSTIC, TECHNO
	GS_TEKNO, GS_AFRO, GS_GARAGE, GS_DUBSTEP, GS_BOOMBAP, GS_TRAP, GS_REGGAETON, GS_TRIBE,     // TECHNO, HOUSE, BREAKS/DNB, HIPHOP/LOFI, HARD/PSY
	GS_HARDCORE, GS_FULLON, GS_DARKPSY, GS_HITECH, GS_INDUS,                                  // HARD/PSY
	GS_MENTAL, GS_ACIDCORE,  // (lot 0812D mental) after them, last of the fourth page (their kits on HOUSE's page: HARD/PSY's is full)
	GS_FREE,  // (lot 1212 styles) the fourth page's last pad ((corr rythme) kept there: the same gesture at the same place)
	GS_MINIMAL, GS_DUBTECH, GS_TRANCE, GS_DISCO, GS_JAZZ, GS_SWING,  // (corr rythme, C15) a fifth page: techno's, then the swung ones
	GS_CLASSIC, GS_ELECTRO, GS_HARDSTYL, GS_DRILL,
	GS_AMAPIANO, GS_GQOM, GS_BAILE, GS_JERSEY, GS_UKFUNKY, GS_KWAITO, GS_BOUNCE, GS_AFROHOUS, GS_PHONK, GS_EBM, GS_REGGAE};  // (corr2 rythme, R10) after them
/// (v6) The style at place `i` of kGenStyleOrder, -1 = none.
inline int genStyleAtPlace(int i) { return i >= 0 && i < kGenStyles ? kGenStyleOrder[i] : -1; }
/// (v9 gen browse) The place of style `st` in kGenStyleOrder (0 when it is none):
/// the Style encoder of PAS 2/4 walks the places, the value stays the number.
inline int genStylePlace(int st) {
	for (int i = 0; i < kGenStyles; i++)
		if (kGenStyleOrder[i] == st)
			return i;
	return 0;
}

/// What a track plays in a generated pattern.
enum GenRole : uint8_t { GR_KICK, GR_LOW, GR_SNARE, GR_HAT, GR_OPEN, GR_PERC, GR_TONE, kGenRoles };
constexpr const char* kGenRoleNames[kGenRoles] = {"KICK", "LOW", "SNARE", "HAT", "OPEN", "PERC", "TONE"};

/// The role of an instrument (lib::Instrument, or an ACOUSTIC one). A bass
/// drum is LOW here; the side chain's track is the KICK (genRoles()).
inline int genRole(int instrument) {
	using namespace lib;
	if (isVariant(instrument) || isBia(instrument) || isPerc(instrument)) {  // the voices of Variants.hpp (2026-11-03), (ultime) the Basimilus, (SONS4) the PERCUSSION block: what they say they are
		switch (isPerc(instrument) ? perc::kSound[percKind(instrument)] : isBia(instrument) ? biaDef(instrument).sound : variantDef(instrument).sound) {
			case variant::V_KICK:
			case variant::V_BASS: return GR_LOW;
			case variant::V_SNARE:
			case variant::V_CLAP: return GR_SNARE;
			case variant::V_CH:
			case variant::V_SHAKER: return GR_HAT;
			case variant::V_OH:
			case variant::V_CYMBAL: return GR_OPEN;
			case variant::V_TONAL: return GR_TONE;
			default: return GR_PERC;
		}
	}
	if (isAcoustic(instrument)) {
		switch (instrument - kAcousticFirst) {
			case acoustic::DRB_DOUM:
			case acoustic::UDU: return GR_LOW;
			case acoustic::DRB_TEK:
			case acoustic::CAJON: return GR_SNARE;
			case acoustic::DRB_KA:
			case acoustic::RIQQ:
			case acoustic::SHAKER: return GR_HAT;
			case acoustic::HANG:
			case acoustic::BOWL:
			case acoustic::KALIMBA: return GR_TONE;
			default: return GR_PERC;
		}
	}
	switch (instrument) {
		case I808_BD: case I909_BD: case I78_BD: case I606_BD: return GR_LOW;
		case I808_SD: case I909_SD: case I78_SD: case I606_SD: case I808_CP: case I909_CP: return GR_SNARE;
		case I808_CH: case I606_CH: case I78_HH: case I808_MA: case I78_MA: case I78_TB: case I78_GU: return GR_HAT;
		case I808_OH: case I606_OH: case I808_CY: case I606_CY: case I78_CY: case I78_MB: return GR_OPEN;
		case ISYN_DRUM: return GR_TONE;
		default: return GR_PERC;
	}
}

/// The settings of the page GEN (PAS 3/3), the machine's: not in the scenes
/// nor the bank (tools, as the jacks), in the patch and the Undo.
/// (lot 2512) The widest choice of sounds (GenSettings::pool): what a new seed draws from.
constexpr int kGenPool = 7;  // (28/12) 7: the TR-707; (lot 25) 6: a kick has its low end (genKickHollow), an empty pattern takes several bars
struct GenSettings {
	uint8_t style = GS_PSY;
	float density = 0.5f, swing = 0.f, ghosts = 0.3f, fills = 0.3f, complex = 0.3f;
	float mutate = 0.3f;   // how much New changes
	uint8_t keep = 0;      // a bit a track: GEN and MUTATE leave it
	uint32_t seed = 1;     // GEN's dice (a new one at each Shift + New)
	uint32_t mutateSeed = 1;
	uint8_t target = 0;    // (ultime) GenTarget (GenSound.hpp): 0 NOTES (a patch of before), 1 SOUND, 2 ALL
	/// (v9 gen browse) The factory kit Browse loaded and set the style from
	/// (-1 = none, a patch of before): while it is the kit loaded and the style
	/// is still its own, GEN SOUND draws in that kit's family (genSoundPick).
	int8_t kit = -1;
	/// (lot 2512) The sounds GEN SOUND draws from: 0 those a seed of before chose among (a patch with no
	/// "pool"), 1 with the percussion of the world, 2 with the five late drum boxes too, 3 with the six of lot 2512c, 4 with the eight of lot 2512d, 5 with the six of lot 2612, 6 the same and no kick without a low end, 7 with the TR-707. A new seed takes
	/// them all (GEN pressed).
	uint8_t pool = 0;
	/// (lot 2012 sforet) Never saved: GEN draws one of the style's grids
	/// (kGridAlt) and writes phrases of 2 or 4 bars. false: the single grid of
	/// before (a factory kit whose pattern GEN wrote keeps its notes).
	bool wide = true;
	/// (lot2012 foret2) Never saved: the grid (kGridAlt, 0 = kGrid) the pattern MUTATE and
	/// the breaks vary was drawn on; -1 = the one this seed draws (gridVarOf).
	int8_t grid = -1;
	/// (lot2012 mesure2) Never saved: the rack's meter (core::meter::Id) GEN writes a bar
	/// of, set by the surface from Core; 0 = 4/4, the grids of before as they are.
	uint8_t meter = 0;
	struct Lane {
		float density = 0.5f, liberty = 0.f;
		uint8_t target = 0;  // follow, notes, sound, both
	};
	Lane lane[kTracks];
	float densityOf(int t) const {
		return std::max(0.f, std::min(1.f, density + (lane[t].density - 0.5f)));
	}
	bool kept(int t) const { return (keep >> t) & 1u; }
};

/// A die of 0..1 from the seed and where: the same every time.
inline float genDice(uint32_t seed, int t, int i, int salt) {
	uint32_t h = seed * 0x9E3779B1u ^ (static_cast<uint32_t>(t + 1) * 0x85EBCA6Bu) ^ (static_cast<uint32_t>(i + 1) * 0xC2B2AE35u) ^
	             (static_cast<uint32_t>(salt + 7) * 0x27D4EB2Fu);
	h ^= h >> 16;
	h *= 0x7FEB352Du;
	h ^= h >> 15;
	h *= 0x846CA68Bu;
	h ^= h >> 16;
	return static_cast<float>(h >> 8) / 16777216.f;
}

/// (lot2012 foret2) The grid of the style GEN draws with `g` (kGridAlt: 1..3, 0 = kGrid):
/// the seed's, the same for every track; `g.grid` when it says which (MUTATE, the breaks).
inline int gridVarOf(const GenSettings& g) {
	if (g.grid >= 0)
		return g.grid & 3;
	return g.wide ? static_cast<int>(genDice(g.seed, 98, 0, 3) * 4.f) & 3 : 0;
}

namespace gen {

/// The grids, a sixteenth a character: 'X' always (an accent), 'x' always,
/// '1'..'9' a chance of 10..90 %, '.' never. Rows: KICK LOW SNARE HAT OPEN
/// PERC TONE.
constexpr const char* kGrid[kGenStyles][kGenRoles] = {
	// PSY
	{"X...X...X...X...", ".3.3.3.3.3.3.3.3", "....3.......7...", "7575757575757575", "..x...x...x...x.", "..5..4.5..5..4.6", "........4......."},
	// PSYCHILL
	{"x.........5.....", "......4.....3...", "........x.......", "6.5.6.5.6.5.6.5.", "......5.......4.", "...4..5....4..3.", "4.......3......."},
	// TECHNO
	{"X...x...X...x...", "..4...4...4...4.", "....x.......x...", "5.x.5.x.5.x.5.x.", "..6...6...6...6.", "...5..5....5..5.", ".......4.......3"},
	// HOUSE
	{"X...x...X...x...", "...4.......4....", "....x.......x...", "7575757575757575", "..x...x...x...x.", "..5.5..5..5.5..4", "......4.......4."},
	// DnB
	{"X.........x.....", ".......4......4.", "....X.......X...", "x.6.x.6.x.6.x.6.", "..4.......4.....", "...4..4...4..4..", "........4......."},
	// BREAK
	{"X.5.......x5....", "......4......4..", "....X..4.5..X..5", "x.x.x.x.x.x.x.x.", "..........4.....", "...4...4...4...4", "........4......."},
	// DUB
	{"........X.......", "X......5........", "........x......5", "..x...x...x...x.", "......4.......4.", "...4.....4....4.", "..4.......4....."},
	// ORIENT (4/4: the maqsum; baladi and saidi replace KICK / SNARE below)
	{"X.......x.......", "X.......x.......", "..x...x.....x...", "4.4.4.4.4.4.4.4.", "........3.......", "x.6.x.6.x.6.x.6.", "X.......4......."},
	// (SONS4) TRAP
	{"X.....4x..x...3.", "X......4..x.....", "........X......3", "x5x5x5x5x5x5x5x5", "..........4.....", "...4.......4....", "......4........."},
	// AFRO
	{"X...x...X...x...", "...5..x....5.x..", "....7.......x...", "x6x6x6x6x6x6x6x6", "..x...x...x...x.", "..6.5..6.x..6.5.", "...4.......4...."},
	// GARAGE
	{"X......5...x..3.", "...5.....x....4.", "....x.......x...", "x.x5x.x5x.x5x.x5", "..x.......x.....", "...5..5....5..4.", ".......4.......4"},
	// DUBSTEP
	{"X............5..", "......x...5...x.", "........X.......", "x.5.x.5.x.5.x.5.", "......4.......4.", "...4.....4....3.", "4..............."},
	// REGGAETON
	{"X...X...X...X...", "x.......x.......", "...x..x....x..x.", "x.x.x.x.x.x.x.x.", "......4.......4.", "..5...x.x.....x.", "........4......."},
	// BOOMBAP
	{"X..5......x..5..", "......4.....4...", "....X..2....X.3.", "x.x.x.x.x.x.x.x.", "..............4.", ".......4.......4", "x...........4..."},
	// LATIN
	{"X.......x.......", "...x...5...x...5", "....x.......x...", "x.xx.x.xx.x.x.xx", "x...x...x...x...", "x..x..x...x.x...", "......4.......4."},
	// FUNK
	{"X.x.......x.5...", ".......4......4.", "....X..3.3..X..3", "x6x6x6x6x6x6x6x6", ".......4......x.", "...4.......4....", "4.......4......."},
	// (v2 styles rythme) TEKNO
	{"X...X...X...X...", ".......3......4.", "....5.......6..4", "6565656565656565", "..x...x...x...x.", "..5.4..5..5.4.66", "......4.......4."},
	// HARDTEK
	{"X...X...X...X.3.", ".......4.......5", "....x.......x...", "x.x.x.x.x.x.x.x.", "..x...x...x...x.", "...5..5....5..55", "..4.......4....."},
	// HARDTECH
	{"X...X...X...X...", "..4...4...4...4.", "....x.......x...", "5x5x5x5x5x5x5x5x", "..x...x...x...x.", "...5...5.5.5...5", ".......4.......4"},
	// HARDCORE
	{"X...X...X...X...", "..............3.", "....5.......x...", "4.4.4.4.4.4.4.4.", "..x...x...x...x.", "...4.......4....", "......4.......4."},
	// GOA
	{"X...X...X...X...", ".3.3.3.3.3.3.3.3", "....x.......x...", "x6x6x6x6x6x6x6x6", "..x...x...x...x.", "...5..5...5..5.5", "...4.......4...."},
	// FULLON (lot 0812: its own, it was HOUSE's grid but for the kick, d = 0.15; was
	// ".......3.......3", "....x.......x...", "7575757575757575", "..x...x...x...x.", "..5..5.5..5..5.6", "......4.......4."):
	// the closed hat on every off-sixteenth (the full-on "tss"), a pickup of the
	// clap and of a low tom before the bar, the percussion rolling to the bar
	{"X...X...X...X...", ".......4.......6", "....x.......x..4", "4x6x4x6x4x6x4x6x", "..x...x...x...x.", "..5.6..6..5.6.x6", "......4.......5."},
	// DARKPSY
	{"X...X...X...X...", ".3.3.3.3.3.3.3.3", "....3.......5..4", "8787878787878787", "..x...x...x...x.", "5.65.6655.65.656", "...4..4....4..4."},
	// HITECH
	{"X...X...X...X...", ".3.3.3.3.3.3.3.3", "......4.......5.", "x7x7x7x7x7x7x7x7", "..x...x...x...x.", "4.6.4656.6.46.66", ".4...4...4...4.."},
	// AMBIENT
	{"x...............", ".........3......", "............3...", "3...3...3...3...", "........3.......", "..3.....3....3..", "4.......4......."},
	// DOWNTMPO
	{"X......x.....4..", "..4.......x.....", "....X.......X...", "x.x.x.x.x.x.x.x.", "..............4.", "...3.....3....3.", "x...........4..."},
	// (v4 balayage) TRIBE
	{"X...X...X...X...", ".......4.......4", "..........4...6.", "5.5.5.5.5.5.5.5.", "..x...x...x...x.", "..6.5.x..6.5.x.6", "...4..4....4..4."},
	// FOREST
	{"X...X...X...X...", ".3.3.3.3.3.3.3.3", "............3...", "6565656565656565", "..x...x...x...x.", "4646564646465646", "..3....3..3....3"},
	// INDUS
	{"X...X...X...X.4.", "..5.....3.5.....", "....x.......x...", "x.5.x.5.x.5.x.5.", "......4.......4.", "...6..5....6.5.5", "...3.......3...."},
	// (lot 0812D mental) MENTAL: the kick (its tail the bass) and nothing low near
	// it, tight hats on every sixteenth, the open hat off, the clap rare, toms
	// rolling late in the bar, a tone (the zap, the acid stab) now and then
	{"X...X...X...X...", "................", "....3.......4..3", "x6x6x6x6x6x6x6x6", "..x...x...x...x.", "...4..4....5.46.", "......3.......4."},
	// ACIDCORE: the same, harder: a stomp before the bar, the snare on 4 and its
	// pickups, the hats straight, the percussion busier
	{"X...X...X...X.3.", "................", "....4.......x..5", "x7x7x7x7x7x7x7x7", "..x...x...x...x.", "..5.4..5..5.4.66", "......4.......5."},
	// (lot 1212 styles) FREE: no backbone, no four on the floor: every step a chance
	// (the kick too, its first beat the likeliest), the seed and LIBERTE make the rest
	{"7..3..5...4..3..", "..3...4..3...3..", "...4..3...5...3.", "4545454545454545", "..3...4.3....4..", "3.4.43.4.34..4.3", "..3....4..3..3.."},
	// (corr rythme, C15) the rack's genres (ANALYSE_FINALE genres.md 3.1-3.4, 5.4).
	// MINIMAL: skeletal: the four, a click off the beat, small variations
	{"X...x...X...x...", "........4.......", "....5.......x...", "..4...4...4...4.", "..3.......3.....", ".3...4..3...4..3", "......3........."},
	// DISCO: the four, the open hat off every beat, the clap on 2 and 4, the hats on the eighths
	{"X...x...X...x...", "................", "....x.......x...", "7.7.7.7.7.7.7.7.", "..x...x...x...x.", "..4...4...4...4.", "......4.......4."},
	// JAZZ: the ride ding ding-a ding (its "a" on a triplet eighth: kStyleSwing8),
	// the hat foot on 2 and 4, the snare's comping and the brushes' answers on the
	// "a" of the beats (swung onto the triplet), the kick feathered
	{"4.......4.......", "................", "......3...3...4.", "x...x.x.x...x.x.", "....x.......x...", "..3.......3.....", "................"},
	// SWING (electro swing): the four, the hats on the swung eighths, the open hat after each beat
	{"X...x...X...x...", "................", "....x.......x...", "x.x.x.x.x.x.x.x.", "..6...6...6...6.", "...4...4...4...4", "................"},
	// DUBTECH: the four, muffled (genPrepare), a rare hat off the beat, the chord's echo in the TONE
	{"X...x...X...x...", "................", "....3.......3...", "................", "..4...3...4...3.", "......3.......3.", "...3.......3...."},
	// TRANCE: the four, the clap on 2 and 4 and its roll into the bar, the open hat off the beat, the sixteenths
	{"X...X...X...X...", "................", "....x.......x..3", "x5x5x5x5x5x5x5x5", "..x...x...x...x.", "...3.......3..4.", "..........3....."},
	// (corr2 rythme, R10, U22) CLASSIC: no kick (no track takes the KICK's role:
	// genRolesNow); the timpani (TONE) on the bar and its answers, the concert bass
	// drum (LOW) on the bar, the triangle, the snare's roll into the bar, a crash or
	// a gong now and then, the taiko's (PERC) sparse strokes
	{"................", "X.......3.......", "............3.45", "....4.......3...", "3...............", "....3.....3.....", "X.......x...x.4."},
	// ELECTRO: broken 808, backbeat, cowbell answer
	{"X..x..x...x.....", ".......5......x.", "....X.......X...", "x.x5x.x.x.x5x.x.", "......x.......5.", "..x..5...x.x....", "x......x......4."},
	// HARDSTYL: four long tails, reverse bass, short clap
	{"X...X...X...X...", "..x...x...x...x.", "....x.......X...", "x..5x..5x..5x..5", "..x...x...x...x.", ".......4.....4.x", "x.......4......."},
	// DRILL: displaced kick, snare on three, groups of three sixteenths
	{"X......x...x..5.", "...5......x....x", "........X....4..", "x..x..x.x..x..x.", ".....4.......x..", "....4....5.....x", "x......5...x...."},
	// AMAPIANO
	{"X...X...X...X...", "...x..x....x.xx.", "....X.......X...", "xxx.xxx.xxx.xxx.", "......x.......x.", "..x....x..x..x..", ".....x.....x...."},
	// GQOM
	{"...x..x....x....", "x.......x....x..", "......x.......x.", "..x..x..x.x..x..", ".......x.......x", "x..xx....x..x.x.", ".x......x......."},
	// BAILE
	{"X..x..x.X..x..x.", "..x......x...x..", "....X.....x.X...", "x.x...x.xx..x.x.", ".......x.......x", "x..x..x...x..x..", ".....x..x.....x."},
	// JERSEY
	{"X...X...X...Xx.x", "..x...x...x.....", "....X.......X...", "x.x...x.x.x.....", "......x.......x.", "...x...x...x....", "..x......x......"},
	// UKFUNKY
	{"X...X.x....x....", "..x......x....x.", "....X.....x.X...", "x.x..xx.x.x.x.x.", "...x.......x....", "x..x..x..x....x.", ".......x.....x.."},
	// KWAITO
	{"X...X...X...X...", "..x.......x...x.", "....X.......X...", "x.x...x.x.x.x.x.", "......x.........", "...x.....x....x.", "..x........x...."},
	// BOUNCE
	{"X...X...X...X...", "..x...x...x...x.", "....X.......X...", "x...x...x...x...", "..x...x...x...x.", ".......x.......x", "..x...x...x...x."},
	// AFROHOUS
	{"X...X...X...X...", "...x...x..x...x.", "....X.......X...", "xxx.xxx.xxx.xxx.", "..x...x...x...x.", "x..x..x...x..x..", ".....x...x....x."},
	// PHONK
	{"X..x..x....x..x.", "x..x..x....x..x.", "........X.......", "x.xxx.x.x.xxx.x.", ".....x.......x..", "x..x.x.xx.x..x.x", "x..x.x.xx.x..x.x"},
	// EBM
	{"X...X...X...X...", "x.x.x.x.x.x.x.x.", "....X.......X...", "x.x.x.x.x.x.x.x.", "..........x...x.", "...x...x...x...x", "..x...x...x...x."},
	// REGGAE
	{"........X.......", "...x..x....x..x.", "........X.......", "x.x.x.x.x.x.x.x.", "......x.......x.", "..x...x...x...x.", "..x...x...x...x."},
};
/// (corr rythme, C15, E14 / G25) The swing of EIGHTHS a style keeps at least
/// (the GEN's SWING above it wins): a hit on the third sixteenth of a beat
/// (i % 4 == 2) goes late by 16 x s 24ths of a step up to s = 0.75 (the 12 of
/// kMicroMax), beyond it moves to the fourth sixteenth, early by 24 - 16 s
/// (s = 1: the triplet eighth, 0.67 of the beat). kStyleSwing's shuffle of
/// sixteenths could not reach it (0.625 at most): JAZZ played straight.
constexpr float kStyleSwing8[kGenStyles] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
                                            0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
                                            0.f, 0.f, 1.f, 0.85f, 0.f, 0.f,  // MINIMAL DISCO JAZZ SWING DUBTECH TRANCE
                                            0.f, 0.f, 0.f, 0.f,
	0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.10f, 0.00f, 0.00f, 0.00f, 0.00f, 0.18f};  // CLASSIC, ELECTRO, HARDSTYL, DRILL
static_assert(sizeof(kStyleSwing8) / sizeof(kStyleSwing8[0]) == kGenStyles, "a swing of eighths a style");
/// SWING runs from the style floor to full shuffle.
constexpr float kStyleSwing[kGenStyles] = {0.f, 0.12f, 0.f, 0.28f, 0.f, 0.14f, 0.f, 0.f, 0.f, 0.15f, 0.35f, 0.f, 0.f, 0.45f, 0.f, 0.2f,
                                           0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.1f, 0.3f,  // (v2 styles rythme)
                                           0.f, 0.f, 0.f,  // (v4 balayage) TRIBE FOREST INDUS
                                           0.f, 0.f,  // (lot 0812D mental) MENTAL ACIDCORE: straight
                                           0.f,  // (lot 1212 styles) FREE: the GEN's SWING
                                           0.1f, 0.16f, 0.f, 0.f, 0.14f, 0.f,
                                           0.f, 0.18f, 0.f, 0.22f,
	0.38f, 0.08f, 0.14f, 0.00f, 0.34f, 0.42f, 0.04f, 0.26f, 0.12f, 0.00f, 0.24f};  // CLASSIC, ELECTRO, HARDSTYL, DRILL
/// ORIENT in 4/4: maqsum (above), baladi, saidi - the DOUM (KICK, LOW) and the TEK (SNARE).
constexpr const char* kOrientDoum[3] = {"X.......x.......", "X.x.....x.......", "X.....x.x......."};
constexpr const char* kOrientTek[3] = {"..x...x.....x...", "......x.....x...", "..x.........x..."};
/// ORIENT in 7/8 (3+2+2, fourteen sixteenths) and 9/8 (karsilama, eighteen).
constexpr const char* kAksak7[kGenRoles] = {"X.....x...x...", "X.....x.......", "......x...x...", "4.4.4.4.4.4.4.", "..........3...", "x.5.5.x.5.x.5.", "X.........4..."};
constexpr const char* kAksak9[kGenRoles] = {"X.......x.........", "X.......x.........", "....x.......x...x.", "4.4.4.4.4.4.4.4.4.", "............3.....", "x...6...6...6.6.6.", "X.......4........."};

/// (lot 2012 sforet) "Style and genre too precise": a style had one grid, two
/// GEN of a style sounded alike. Each style now has three more grids, true
/// variants of its genre (kGrid is the first); the seed draws one for the whole
/// pattern. A row left nullptr is kGrid's. 'o' = always, soft (a ghost note, a
/// feathered kick). swing8 > 0: that grid swings its eighths (kStyleSwing8) at
/// least that much (AFRO's 12/8 bell). The styles whose LOW row is empty keep
/// it empty (genKickPunch). CLASSIC never has a kick.
struct GridVar {
	const char* r[kGenRoles];
	float swing8;
};
#define N_ nullptr
constexpr GridVar kGridAlt[kGenStyles][3] = {
	// PSY: the rolling bass, the hats tighter or looser, the clap moved
	{{{N_, "..3...3...3...3.", N_, "x.6.x.6.x.6.x.6.", N_, "...5..5....5.5.6", "......4.......5."}, 0.f},
	 {{N_, N_, "....x.......4..3", "6x6x6x6x6x6x6x6x", N_, "5..5..5..5..5.4.", "..4.......4....."}, 0.f},
	 {{N_, N_, "............x...", "7.7x7.7x7.7x7.7x", "..x...x...x..3x.", "..4.6..4..4.6.56", N_}, 0.f}},
	// PSYCHILL
	{{{"x......4..x.....", N_, N_, "x.4.5.4.x.4.5.4.", N_, "..4...4...4..4..", "......4.......3."}, 0.f},
	 {{"x...........4...", "....4.......4...", "........x..3....", N_, "..4...4...4...4.", ".3..4..3..4..3..", N_}, 0.f},
	 {{"x.......x.......", N_, "....3...x.......", "6..56..56..56..5", N_, N_, "....4.......4..."}, 0.f}},
	// TECHNO
	{{{N_, ".......4.......4", "....3.......x...", "x5x5x5x5x5x5x5x5", "..x...x...x...x.", "..5..5..5..5..5.", N_}, 0.f},
	 {{N_, N_, "....x.......x..3", "..x...x...x...x.", N_, "...4...5...4..55", "...3.......3...."}, 0.f},
	 {{N_, "...5...5...5...5", "....x...3...x...", "x.6.x.6.x.6.x.6.", "..x.......x.....", "5..5..5...5..5..", N_}, 0.f}},
	// HOUSE: garage shuffle, Chicago, deep
	{{{N_, "..4.......4.....", "....x.......x.3.", "x.x5x.x5x.x5x.x5", N_, "..x...x.5.x...x.", N_}, 0.f},
	 {{N_, N_, "....x..3....x...", "x.x.x.x.x.x.x.x.", N_, "...x..x....x..x.", "4.......4.4....."}, 0.f},
	 {{N_, N_, "....x......3x...", "..5...5...5...5.", N_, "x..x..x...x..x..", "......5.......5."}, 0.f}},
	// DnB: amen, roller, two-step
	{{{"X.x.......xx....", N_, "....X..4.4..X..4", "x.x.x.x.x.x.x.x.", N_, N_, N_}, 0.f},
	 {{"X.....4...x.....", N_, "....X.......X..3", "x5x5x5x5x5x5x5x5", N_, "..4...4...4...4.", N_}, 0.f},
	 {{"X.........4.x...", N_, "....X.....3.X...", "x.6.x.6xx.6.x.6x", "......4.......4.", N_, N_}, 0.f}},
	// BREAK: funky drummer, apache, think
	{{{"X.x.......x..x..", N_, "....X..4.x.4X..4", N_, N_, N_, N_}, 0.f},
	 {{"X.....x.x.......", N_, "....X.......X.4.", "x5x.x5x.x5x.x5x.", N_, "..4.......4...4.", N_}, 0.f},
	 {{"X.........xx....", N_, "....X..x.x..X...", "x.x.x.xxx.x.x.x.", "..............x.", N_, N_}, 0.f}},
	// DUB: steppers, rockers, one drop with the rim
	{{{"X...X...X...X...", N_, "........x.......", N_, N_, N_, N_}, 0.f},
	 {{"X.......X.......", N_, "....x.......x...", "x.x5x.x5x.x5x.x5", N_, "...4.....4....4.", N_}, 0.f},
	 {{N_, N_, "......3.x.......", "x.x.x.x.x.x.x.x.", "............4...", N_, "4.......4......."}, 0.f}},
	// ORIENT (its DOUM and TEK by kOrientDoum / kOrientTek; these: the riqq, the percussion)
	{{{N_, N_, N_, "x.4.x.4.x.4.x.4.", N_, "x.6.6.x.x.6.6.x.", N_}, 0.f},
	 {{N_, N_, N_, N_, N_, "x..6x.6.x..6x.6.", "X.....4.4......."}, 0.f},
	 {{N_, N_, N_, "4.4.4.4.4.4.4.44", "............3...", "x.5.x.x.5.x.5.x.", N_}, 0.f}},
	// TRAP
	{{{"X......x.x....4.", "X......x.x......", "........X.....4.", "x.x.x.x.x.x.x.x.", N_, N_, N_}, 0.f},
	 {{"X..x......x.....", "X..x......x.....", "........X...4...", "x5x5x5xxx5x5x5xx", N_, N_, N_}, 0.f},
	 {{"X.......x.4..x..", "X.......x....x..", N_, "x.x5x.x5x.x5x.x5", N_, "....4.......4...", N_}, 0.f}},
	// AFRO: afrobeat (the bell in clave), the 12/8 bell (swung onto the triplets), afro house
	{{{"X.....x...x..x..", N_, "....x.....3.x.4.", "x.xxx.xxx.xxx.xx", "..x.......x.....", "x..x..x...x.x...", N_}, 0.f},
	 {{N_, N_, "......x.......x.", "x.x.x.x.x.x.x.x.", "....x.......x...", "x.x..xx..x..x.x.", N_}, 1.f},
	 {{N_, "......x.....x...", "....x.......x...", "..x...x...x...x.", N_, "x..x...x..x...x.", "..4..4....4....."}, 0.f}},
	// GARAGE: 2-step, speed garage, broken
	{{{"X......x..x.....", N_, "....x.......x..3", N_, N_, "..5...5...5..4..", N_}, 0.f},
	 {{"X...x...X...x...", "...x.......x....", N_, N_, "..x...x...x...x.", "...5..5.5..5..5.", N_}, 0.f},
	 {{"X.....x....x..4.", N_, "....x..3....x...", "x5x.x5x.x5x.x5x.", N_, N_, "...4.......4...."}, 0.f}},
	// DUBSTEP
	{{{"X..........x....", "...x..........x.", N_, "x...x...x...x...", N_, "......4..4....3.", N_}, 0.f},
	 {{"X.....x...x.....", "..x....5.....x..", "........X.....3.", "x.x.x.x.x5x.x5x5", N_, N_, N_}, 0.f},
	 {{"X.......4.....4.", ".....x.....x...5", N_, "x5x5x.5.x5x5x.5.", "............4...", N_, "........4......."}, 0.f}},
	// REGGAETON
	{{{N_, N_, "...x..x....x.x..", "x.xxx.xxx.xxx.xx", N_, "..x...x...x...x.", N_}, 0.f},
	 {{N_, N_, N_, "x5x5x5x5x5x5x5x5", N_, "x..x..x.x..x..x.", "......4.......4."}, 0.f},
	 {{N_, N_, "...x..x...xx..x.", N_, "..4.......4.....", "...4..x....4..x.", N_}, 0.f}},
	// BOOMBAP
	{{{"X......x..x.....", N_, "....X.......X...", "x.x.x.xxx.x.x.x.", N_, "......4.......4.", N_}, 0.f},
	 {{"X.x.......x.....", N_, "....X..3....X..3", "x.x5x.x5x.x5x.x5", N_, N_, "x.......x......."}, 0.f},
	 {{"X.........xx..4.", N_, "....X.......X.4.", "x...x...x...x...", "......4.......4.", N_, N_}, 0.f}},
	// LATIN: rumba clave and cascara, bossa nova, samba
	{{{"X..x....X..x....", N_, N_, "x.x.xx.xx.x.x.xx", N_, "x..x...x..x.x...", N_}, 0.f},
	 {{"X..x....X..x....", N_, "x..x..x...x..x..", "x.x.x.x.x.x.x.x.", "................", "..4...4...4...4.", "..........4....."}, 0.f},
	 {{"X...x..xX...x..x", "....x.......x...", "..x..x.x..x..x.x", "x5xxx5xxx5xxx5xx", N_, "x..x..x...x..x..", N_}, 0.f}},
	// FUNK: funky drummer, the Meters, linear (the ghosts 'o')
	{{{"X.x.......x..x..", N_, "....X.oo.o.oX..o", "x.x.x.x.x.x.x.x.", "......x.........", N_, N_}, 0.f},
	 {{"X..x..x.....x...", N_, "....X.o..o..X.o.", "x.xxx.xxx.xxx.xx", N_, "...4.......4....", N_}, 0.f},
	 {{"X.....x.x.x.....", N_, "...oX..o.o.oX.o.", "x.x.x.x.x.x.x.x.", "..x.............", "......4.......4.", N_}, 0.f}},
	// TEKNO
	{{{N_, "...4...4...4...4", "....x.......x...", "x.x.x.x.x.x.x.x.", N_, "..5..5..5..5..55", N_}, 0.f},
	 {{N_, N_, "........5.....66", "6x6x6x6x6x6x6x6x", N_, "5.5.5.5.5.5.5.5.", "...4..4....4..4."}, 0.f},
	 {{N_, ".......5......55", "....6..4....6.44", N_, "..x...x...x.x.x.", "...5.5...5..5.5.", N_}, 0.f}},
	// HARDTEK
	{{{"X...X...X...X...", N_, "....x.......x.3.", "x5x5x5x5x5x5x5x5", N_, "..5..5..5...5.55", N_}, 0.f},
	 {{"X...X...X...X.x.", "..4...4...4...4.", "............x...", N_, N_, "...5...5..5..555", N_}, 0.f},
	 {{"X...X...X.4.X...", N_, "....x..3....x...", "x.x.x.x.xxx.x.x.", N_, N_, "....4.......4..."}, 0.f}},
	// HARDTECH
	{{{N_, ".4.4.4.4.4.4.4.4", "............x...", "x.x.x.x.x.x.x.x.", N_, N_, N_}, 0.f},
	 {{N_, N_, "....x.......x..x", "..x...x...x...x.", N_, "x..5..5.5..5..5.", N_}, 0.f},
	 {{N_, N_, "....3.......x.3.", "x5x5x5x5x5x5x5x5", N_, "...5.5.5...5.5.5", "..4.......4....."}, 0.f}},
	// HARDCORE
	{{{N_, N_, "....x.......x...", "x.x.x.x.x.x.x.x.", N_, "...5...5...5..55", N_}, 0.f},
	 {{N_, "..3...3...3...3.", "........x.......", "4x4x4x4x4x4x4x4x", N_, N_, N_}, 0.f},
	 {{N_, N_, "....x..3....x.33", "................", N_, "..5...5...5...5.", "4.......4......."}, 0.f}},
	// GOA
	{{{N_, "..3...3...3...3.", "............x...", "x.x.x.x.x.x.x.x.", N_, "..5..5..5..5..5.", N_}, 0.f},
	 {{N_, N_, "....x.......x..4", "6x6x6x6x6x6x6x6x", N_, "5..5..5.5..5..5.", "......4.......4."}, 0.f},
	 {{N_, N_, "....3.......x...", "x5x.x5x.x5x.x5x.", "..x...x...x..4x.", "...5.5.5...5.5.5", N_}, 0.f}},
	// FULLON
	{{{N_, "...4.......4....", "............x...", "x6x6x6x6x6x6x6x6", N_, "..5..5.5..5..55.", N_}, 0.f},
	 {{N_, N_, "....x.......x.44", "4.x.4.x.4.x.4.x.", N_, "5.5..5.55.5..5.x", "..4.......4...5."}, 0.f},
	 {{N_, ".3.3.3.3.3.3.3.3", "....5.......x...", "x5x5x5x5x5x5x5x5", N_, "..6.5..6..6.5.x6", N_}, 0.f}},
	// DARKPSY
	{{{N_, N_, "............4..4", "x7x7x7x7x7x7x7x7", N_, "6.5.6.5.6.5.6.56", "..4...4...4...4."}, 0.f},
	 {{N_, "..3...3...3...3.", "....4.......4...", "7877787778777877", N_, "56.56.5656.56.56", N_}, 0.f},
	 {{N_, N_, "......4.......44", N_, "..x...x...x..5x.", "5.65.65.65.65.65", N_}, 0.f}},
	// HITECH
	{{{N_, N_, "............5...", "x8x8x8x8x8x8x8x8", N_, "6.6.6.6.6.6.6.66", N_}, 0.f},
	 {{N_, N_, "......4...4...5.", N_, N_, "4646464646464646", "..4...4...4...4."}, 0.f},
	 {{N_, "..3...3...3...3.", N_, "7x7x7x7x7x7x7x7x", N_, "x.6.4656x.6.46.6", N_}, 0.f}},
	// AMBIENT
	{{{"x.......x.......", N_, N_, "................", N_, "...3.......3....", "4...........3..."}, 0.f},
	 {{"x.....3.........", N_, "........3.......", "3.3.3.3.3.3.3.3.", "............3...", N_, N_}, 0.f},
	 {{"x...............", "........3.......", N_, N_, N_, "..3..3....3..3..", "4.......3......."}, 0.f}},
	// DOWNTMPO: trip-hop, broken, half time
	{{{"X.......x.x.....", N_, N_, "x.x.x.xxx.x.x.x.", N_, "......3.......3.", N_}, 0.f},
	 {{"X..x......x.....", N_, "....X..3....X...", "x.x5x.x5x.x5x.x5", N_, N_, "x.......4......."}, 0.f},
	 {{"X.........x.....", "..........4.....", "........X.......", N_, "......4.......4.", "...3..3....3..3.", N_}, 0.f}},
	// TRIBE
	{{{N_, "...4...4...4...4", N_, "x.5.x.5.x.5.x.5.", N_, "x..x..x..x..x.x.", N_}, 0.f},
	 {{N_, N_, "....4.......5.6.", N_, N_, "..x.5.6..x.5.6.x", "..4..4....4..4.."}, 0.f},
	 {{N_, N_, "..............66", "x5.5x5.5x5.5x5.5", N_, "6.6x6.6x6.6x6.6x", N_}, 0.f}},
	// FOREST
	{{{N_, N_, N_, "x.6.x.6.x.6.x.6.", N_, "5.4.6.4.5.4.6.4.", "...3...3...3...3"}, 0.f},
	 {{N_, "..3...3...3...3.", "........3.......", N_, N_, "46.46.46.46.4646", N_}, 0.f},
	 {{N_, N_, N_, "6x6x6x6x6x6x6x6x", N_, "x.4.5.4.x.4.5.46", "..3.....3.3....."}, 0.f}},
	// INDUS
	{{{"X...X...X.4.X...", N_, "....x..3....x...", N_, N_, "5..6..5..6..5.66", N_}, 0.f},
	 {{"X.....x.X...X...", "........5.......", "....x.......x.x.", "x5x5x5x5x5x5x5x5", N_, N_, N_}, 0.f},
	 {{"X...X...X...X...", N_, "....x...4...x..4", N_, "..4...4...4...4.", "...6.6.6...6.6.6", N_}, 0.f}},
	// MENTAL (its LOW stays empty)
	{{{N_, N_, "............4.44", "x7x7x7x7x7x7x7x7", N_, "..4..4..4..5.46.", N_}, 0.f},
	 {{N_, N_, "....4.......4...", "6x6x6x6x6x6x6x6x", N_, "...5...5..4.5.55", "..3.......3...4."}, 0.f},
	 {{N_, N_, "......3.......55", N_, "..x...x...x..4x.", "4..4..4..4..4.56", N_}, 0.f}},
	// ACIDCORE (its LOW stays empty)
	{{{"X...X...X...X...", N_, "....x.......x..5", N_, N_, "...5..5..5..5.66", N_}, 0.f},
	 {{"X...X...X...X.x.", N_, "....4.......4.55", "x.x.x.x.x.x.x.x.", N_, N_, N_}, 0.f},
	 {{"X...X...X.3.X.3.", N_, "............x.55", N_, N_, "5.5.5.5.5.5.5.66", N_}, 0.f}},
	// FREE: other chances, no backbone
	{{{"6...4..3..5...3.", N_, "..4...3..4...3..", "3434343434343434", N_, "4..3.4..3..4.3..", N_}, 0.f},
	 {{"7.3...4.3..5....", "....3..4...3..3.", N_, "5.4.5.4.5.4.5.4.", N_, N_, "...3..3...4...3."}, 0.f},
	 {{"5..4...5..3...4.", N_, "....5..3......4.", N_, "......3.......4.", "3.3.4.3.3.4.3..3", N_}, 0.f}},
	// MINIMAL
	{{{N_, N_, "............4...", "..x...x...x...x.", N_, "...4..4....4.4..", "..........3....."}, 0.f},
	 {{N_, "...4.......4....", "....x...........", "x.3.x.3.x.3.x.3.", N_, "4..4..4..4..4...", N_}, 0.f},
	 {{N_, N_, "....4.......4..3", N_, "......3.......3.", ".4.3...4.3....4.", "...3.......3...."}, 0.f}},
	// DISCO (its LOW stays empty): the tambourine's eighths, the "tss-ts" and the toms, Philly
	{{{N_, N_, N_, "x5x5x5x5x5x5x5x5", N_, "x.x.x.x.x.x.x.x.", N_}, 0.f},
	 {{N_, N_, "....x.......x..4", "xx.xxx.xxx.xxx.x", N_, "....x.......x...", "..........4.4..."}, 0.f},
	 {{N_, N_, "....x.......x.3.", "x.x.x.x.x.x.x.x.", N_, "..x...x...x...x.", "............4.5."}, 0.f}},
	// JAZZ (its LOW stays empty): the kick feathered, the ride's other figures, the snare's comping, the brushes
	{{{"o...o...o...o...", N_, "..3.....3..o..3.", "x.x.x.x.x...x.x.", N_, N_, N_}, 0.f},
	 {{"4..3....4...3...", N_, "....o.3...o...4.", "x...x.x.x.x.x.x.", N_, "......3.......3.", N_}, 0.f},
	 {{"o.......o.......", N_, "o.3.o.3.o.3.o.3.", "x...x...x...x...", N_, N_, N_}, 0.f}},
	// SWING (its LOW stays empty): the charleston, the "and-a" of the snare, the off-beat open hat
	{{{"X.....x.X.....x.", N_, "....x.....x.x...", "x...x.x.x...x.x.", "....x.......x...", N_, N_}, 0.f},
	 {{N_, N_, "....x.x.....x.x.", "x...x.x.x...x.x.", "....x.......x...", "..x...x...x...x.", N_}, 0.f},
	 {{N_, N_, N_, N_, "..x...x...x...x.", "....x..3....x..3", N_}, 0.f}},
	// DUBTECH (its LOW stays empty)
	{{{N_, N_, N_, "..3...3...3...3.", "..x.......x.....", N_, "......3.......3."}, 0.f},
	 {{N_, N_, "....x...........", N_, "..4...4...4...4.", "...3..3....3..3.", "...3..3........."}, 0.f},
	 {{N_, N_, "............3...", "x.3.x.3.x.3.x.3.", "......3.......3.", N_, "..3.......3....."}, 0.f}},
	// TRANCE (its LOW stays empty)
	{{{N_, N_, "....x.......x.33", "x.x.x.x.x.x.x.x.", N_, "..3...3...3...3.", N_}, 0.f},
	 {{N_, N_, "....x.......x...", "5x5x5x5x5x5x5x5x", N_, N_, "........3......."}, 0.f},
	 {{N_, N_, "....x..3....x..x", N_, "..x...x...x..3x.", "...3..3....3..3.", N_}, 0.f}},
	// CLASSIC (no kick): the march, the timpani's crescendo, the strong first beat
	{{{N_, "X......4......3.", "x....3..x..xx.x.", "................", "........3.......", N_, "X...x...X...x..."}, 0.f},
	 {{N_, "X...............", "................", N_, "................", "..........3.....", "X.....3.x.....45"}, 0.f},
	 {{N_, "X.......X.......", "..............34", "....3...3.......", "............3...", N_, "X...x...x...X..."}, 0.f}},
	// ELECTRO
	{{{"X.....x...xx....", N_, "....X..o....X...", "x.x.x5x.x.x.x5x.", N_, "...x...x..x...x.", N_}, 0.f},
	 {{"X..x....x..x..x.", "......x........5", N_, "xx..x.xx..x.x.x.", ".....x.......x..", N_, "..x.......x....."}, 0.f},
	 {{"X....x.x..x....x", N_, "....X....o..X..o", "x..xx..xx..xx..x", N_, ".x....x....x....", N_}, 0.f}},
	// HARDSTYL
	{{{N_, ".5x...x...x..5x.", "....X.......X..4", "x.5.x.5.x.5.x.5.", N_, "...5...x...5...x", N_}, 0.f},
	 {{"X...X...X...X.xx", "..x...x...x.....", "....x.......x.xx", "x..xx..xx..xx...", "..x...x...x.....", N_, "....x.......x..."}, 0.f},
	 {{N_, ".......x.......x", "....x..4....X...", "x5x5x5x5x5x5x5x5", "..x.......x.....", "......x.......xx", N_}, 0.f}},
	// DRILL
	{{{"X.....x..x.....x", "...x.......5.x..", "........X......o", "x..x..x..x..x.xx", N_, ".....x.....5....", N_}, 0.f},
	 {{"X..x.......x.x..", "......x.......x.", "....4...X.......", "x.xx..x.x.xx..x.", ".......x.......x", N_, "..x.......x....."}, 0.f},
	 {{"X....x....x....x", ".......x.....x..", "........X..o..x.", "x..x.x..x..x.x..", N_, "..x...4.....x...", N_}, 0.f}},
	// AMAPIANO
	{{{"X...X...X.......", "..x..x.x...x..x.", "....X......xX...", N_, N_, "...x..x...x...x.", "x......x.....x.."}, 0.f},
	 {{"X...X...X...X...", "...x..x...x...xx", "....X.......X...", N_, N_, ".x...x.....x....", "..x......x....x."}, 0.f},
	 {{"X...X.....x.X...", "...x.x.x.x....x.", "....X..x....X...", N_, N_, "..x...x......x.x", ".....x....x....."}, 0.f}},
	// GQOM
	{{{"..x...x..x....x.", "x......x....x...", "...x.......x....", N_, N_, "x....x....x..x..", "....x....x......"}, 0.f},
	 {{"...x...x..x..x..", ".x......x......x", "......x.....X...", N_, N_, "..x...x..x.x....", "x..........x...."}, 0.f},
	 {{"...x..x....x..x.", "x....x...x......", "....X...X.....x.", N_, N_, ".x..x..x..x..x..", "..x.......x....."}, 0.f}},
	// BAILE
	{{{"X..x..x....x..x.", "..x.....x....x..", "....X.......X...", N_, N_, "x.x..x..x..x..x.", "......x..x......"}, 0.f},
	 {{"X..x..x.X.....x.", ".....x...x.....x", "....X....x..X...", N_, N_, "x..x..x..x...x..", "..x....x...x...."}, 0.f},
	 {{"X..x..x...xx..x.", "..x....x.x...x..", "....X......xX...", N_, N_, "x..x..x.x.x..x..", ".....x.....x..x."}, 0.f}},
	// JERSEY
	{{{"X...X..x....Xx.x", "..x...x....x....", "....X...X...X...", N_, N_, ".x....x..x......", "...x......x....."}, 0.f},
	 {{"X...X.x.X...Xx.x", "..x......x.x....", "....X.......X...", N_, N_, "...x...x..x.....", ".x...x.........."}, 0.f},
	 {{"X..x....X.x.Xx.x", ".....xx....x....", "....X......xX...", N_, N_, "..x..x.x...x....", "......x...x....."}, 0.f}},
	// UKFUNKY
	{{{"X...X..x..x.....", "..x...x......x.x", "....X....x..X...", N_, N_, "..x..x..x..x.x..", "...x..........x."}, 0.f},
	 {{"X..x.x..X..x....", "......x...x..x..", "....X.......X...", N_, N_, "x..x..x...x.....", "..x......x.....x"}, 0.f},
	 {{"X...X.x..x....x.", "..x.......xx....", "....X..x....X...", N_, N_, ".x...x.x..x..x..", "......x....x...."}, 0.f}},
	// KWAITO
	{{{"X...X...X...X...", "..x...x...x.....", "....X.......X...", N_, N_, ".x.....x.....x..", "......x.......x."}, 0.f},
	 {{"X...X...X.......", "..x...x.......x.", "....X..x....X...", N_, N_, "...x......x.....", ".....x...x......"}, 0.f},
	 {{"X...X...X...X...", "..x....x..x...x.", "....X......xX...", N_, N_, "......x..x.....x", "..x.......x..x.."}, 0.f}},
	// BOUNCE
	{{{"X...X...X...X...", "..x...xx..x...x.", "....X.......X...", N_, N_, "...x.......x...x", "..x...x...x....."}, 0.f},
	 {{"X...X...X...X...", "..x...x...x...xx", "....X......xX...", N_, N_, ".x.....x.....x..", "..x...x...x...x."}, 0.f},
	 {{"X...X...X.x.X...", "..x...x...x...x.", "....X..x....X...", N_, N_, ".....x.x.......x", "..x...x.......xx"}, 0.f}},
	// AFROHOUS
	{{{"X...X...X...X...", "...x..x....x..x.", "....X.....x.X...", N_, N_, "x.x..x..x..x.x..", ".......x.......x"}, 0.f},
	 {{"X...X...X...X...", "..x....x..x..x..", "....X.......X...", N_, N_, "x..x..x..x..x.x.", "...x......x....."}, 0.f},
	 {{"X...X...X...X...", "...x..x...x....x", "....X..x....X...", N_, N_, "x..x..x.x..x.x..", ".....x.....x..x."}, 0.f}},
	// PHONK
	{{{"X..x....X.x..x..", "x..x....x.x..x..", "........X.......", N_, N_, "x..x..x.x..xx.x.", "x..x..x.x..xx.x."}, 0.f},
	 {{"X....x.x...x..x.", "x....x.x...x..x.", "........X.....x.", N_, N_, "x..x.xxx.xx..x..", "x..x.xxx.xx..x.."}, 0.f},
	 {{"X..x..x..x...x..", "x..x..x..x...x..", "....X...X.......", N_, N_, "x..x.x..x.x....x", "x..x.x..x.x....x"}, 0.f}},
	// EBM
	{{{"X...X...X...X...", "x.x.x.x.x.x.x..x", "....X.......X...", N_, N_, "...x...x..xx...x", "..x...x...x....x"}, 0.f},
	 {{"X...X...X.x.X...", "x.x.x.xxx.x.x.x.", "....X...X...X...", N_, N_, ".x.....x...x...x", "..x...x...x...x."}, 0.f},
	 {{"X...X...X...X...", "x.x.x.x.xx..x.x.", "....X......xX...", N_, N_, "...x.x.x...x...x", "..x...x.....x.x."}, 0.f}},
	// REGGAE
	{{{"X...X...X...X...", "...x..x...x.....", "........X.......", N_, N_, "..x...x...x...x.", "..x...x...x...x."}, 0.f},
	 {{"X.......X.......", "...x..x....x..x.", "........X.......", N_, N_, "..x...x...x...x.", "..x...x...x...x."}, 0.f},
	 {{"........X..x....", "..x..x....x...x.", "........X.......", N_, N_, "..x...x...x...xx", "..x...x...x...x."}, 0.f}},
};
#undef N_
constexpr bool gridAltOk() {
	for (int s = 0; s < kGenStyles; s++)
		for (int v = 0; v < 3; v++)
			for (int r = 0; r < kGenRoles; r++) {
				const char* c = kGridAlt[s][v].r[r];
				if (!c)
					continue;
				int n = 0;
				while (c[n])
					n++;
				if (n != 16)
					return false;
			}
	return true;
}
static_assert(gridAltOk(), "a grid of sixteen sixteenths");
static_assert(kGridAlt[GS_CLASSIC][2].r[GR_LOW] != nullptr, "three grids for every style");
/// The grid of role `role` in variant `v` (0 = kGrid) of `style`.
inline const char* gridOf(int style, int v, int role) {
	if (v > 0 && v <= 3 && kGridAlt[style][v - 1].r[role])
		return kGridAlt[style][v - 1].r[role];
	return kGrid[style][role];
}

/// May COMPLEX put a kick off the grid in this style (never in PSY: its kick is the pulse;
/// (v2 styles rythme) nor in the hard and psy styles of the third page).
constexpr bool kickSyncopates(int style) { return style != GS_JERSEY && style != GS_REGGAE && style != GS_AFROHOUS && style != GS_HARDSTYL && style != GS_PSY && style != GS_ORIENT && !(style >= GS_TEKNO && style <= GS_HITECH) && style != GS_TRIBE && style != GS_FOREST && style != GS_MENTAL && style != GS_ACIDCORE && style != GS_MINIMAL && style != GS_DISCO && style != GS_DUBTECH && style != GS_TRANCE && style != GS_CLASSIC; }  // (v4 balayage) TRIBE, FOREST: the pulse too; (lot 0812D) MENTAL, ACIDCORE; (corr rythme, C15) the four of MINIMAL, DISCO, DUBTECH, TRANCE

/// (v2 styles rythme) The rolls a style writes on its hats and percussion
/// (as TRAP's hats): the chance of a roll on a hit (more with COMPLEX), and
/// the ratchets drawn (hits in the step; 4 = 1/64, 6 = 1/96, 8 = 1/128).
struct StyleRolls {
	float chance, complexAdd;
	uint8_t r[4];
	bool hats, perc;
};
inline const StyleRolls& styleRolls(int style) {
	static const StyleRolls none = {0.f, 0.f, {1, 1, 1, 1}, false, false};
	static const StyleRolls breaks = {0.018f, 0.12f, {2, 2, 2, 3}, true, false};
	static const StyleRolls skins = {0.015f, 0.08f, {2, 2, 3, 2}, false, true};
	static const StyleRolls trap = {0.12f, 0.3f, {2, 3, 4, 6}, true, false};
	static const StyleRolls tekno = {0.05f, 0.15f, {2, 2, 3, 4}, false, true};  // the toms roll
	static const StyleRolls goa = {0.06f, 0.2f, {2, 3, 4, 4}, true, true};
	static const StyleRolls dark = {0.08f, 0.25f, {3, 4, 4, 6}, true, true};
	static const StyleRolls hitech = {0.14f, 0.3f, {4, 6, 6, 8}, true, true};
	static const StyleRolls mental = {0.07f, 0.2f, {2, 3, 4, 4}, true, true};    // (lot 0812D mental)
	static const StyleRolls acidcore = {0.1f, 0.25f, {2, 4, 4, 6}, true, true};
	switch (style) {
		case GS_AMAPIANO: case GS_BAILE: case GS_AFROHOUS: case GS_KWAITO: case GS_REGGAE: return skins;
		case GS_GQOM: case GS_EBM: return tekno;
		case GS_PHONK: return trap;
		case GS_JERSEY: case GS_UKFUNKY: case GS_BOUNCE:
		case GS_ELECTRO: case GS_BREAK: case GS_DNB: case GS_GARAGE: case GS_DUBSTEP: return breaks;
		case GS_ORIENT: case GS_AFRO: case GS_LATIN: case GS_FUNK: case GS_INDUS: return skins;
		case GS_DRILL: case GS_TRAP: return trap;
		case GS_HARDSTYL: return tekno;
		case GS_TEKNO:
		case GS_HARDTEK: return tekno;
		case GS_GOA:
		case GS_FULLON: return goa;
		case GS_DARKPSY: return dark;
		case GS_HITECH: return hitech;
		case GS_TRIBE: return tekno;  // (v4 balayage) the toms roll
		case GS_FOREST: return goa;   // the clicks roll in 3 and 4
		case GS_MENTAL: return mental;  // (lot 0812D mental) the hats and the toms roll
		case GS_ACIDCORE: return acidcore;
		case GS_TRANCE: return goa;  // (corr rythme, C15) the rolls before the bar
		default: return none;
	}
}

inline int clampV(int v) { return v < 1 ? 1 : (v > 127 ? 127 : v); }

/// (lot 0812D, verrous, G6) The shape a style gives its rolls (core::RollShape),
/// drawn by `d` (0..1): TRAP's hats swell; the psy ones build, speed up or
/// fade; tekno's toms bounce; HI-TECH's glitches speed up. FLAT elsewhere.
inline int styleRollShape(int style, float d) {
	switch (style) {
		case GS_PHONK: case GS_TRAP: return core::RS_SWELL;
		case GS_JERSEY: case GS_UKFUNKY: case GS_BAILE:
		case GS_GOA:
		case GS_FULLON:
		case GS_FOREST: return d < 0.4f ? core::RS_BUILD : d < 0.7f ? core::RS_ACCEL : core::RS_FADE;
		case GS_GQOM: case GS_DARKPSY: return d < 0.5f ? core::RS_BALL : core::RS_BUILD;
		case GS_TEKNO:
		case GS_HARDTEK:
		case GS_TRIBE:
		case GS_MENTAL:  // (lot 0812D fusion) the mental ones roll as the hard ones
		case GS_ACIDCORE: return d < 0.5f ? core::RS_BALL : core::RS_FADE;
		case GS_HITECH: return d < 0.6f ? core::RS_ACCEL : core::RS_BUILD;
		default: return core::RS_FLAT;
	}
}
/// (lot2012 foret2) The styles whose snare GEN flams: the drummers' (jazz, swing, funk,
/// latin, afro, breaks, boom bap).
constexpr bool genFlams(int style) {
	return style == GS_JAZZ || style == GS_SWING || style == GS_FUNK || style == GS_LATIN || style == GS_AFRO || style == GS_BREAK || style == GS_BOOMBAP;
}
/// (lot 0812D, verrous, G6) The styles whose FILL beat rolls the kick too
/// (the hard and mental ones: TEKNO, HARDTEK, HARDTECH, HARDCORE, INDUS).
constexpr bool kickRolls(int style) { return style == GS_HARDSTYL || (style >= GS_TEKNO && style <= GS_HARDCORE) || style == GS_INDUS || style == GS_MENTAL || style == GS_ACIDCORE; }  // (lot 0812D fusion) + MENTAL, ACIDCORE

/// (lot2012 mesure2) The psy styles whose low drum rolls between the kicks: in a
/// beat of 6 it takes the two triplet eighths after the kick (kick - bass - bass).
constexpr bool psyRoll(int style) {
	return style == GS_PSY || style == GS_GOA || style == GS_FULLON || style == GS_DARKPSY || style == GS_FOREST || style == GS_HITECH;
}
/// (lot2012 mesure2) The grid `row16` (a 4/4 bar of sixteen) of role `role` in `style`
/// over a bar of meter `m`, into `buf` (25 chars at least): each step reads the column
/// of its role (barmap::col44: the waltz from a backbeat in 3/4, two dotted beats in
/// 6/8, the shuffle in 12/8, the kick on every beat where it was four on the floor,
/// the hats on the triplet eighths). By hand, where that reading is no music: the
/// bell of 12/8 (x.x.xx.x.x.x, 6/8 its first half) on AFRO's and LATIN's percussion,
/// the psy styles' low drum on the triplets after the kick.
inline const char* meterRow(char* buf, const char* row16, int style, int role, int m) {
	const int n = barmap::steps(m);
	for (int at = 0; at < n; at++) {
		const int c = barmap::col44(m, at);
		buf[at] = c < 0 ? '.' : row16[c];
	}
	buf[n] = 0;
	const bool compound = m == core::meter::M68 || m == core::meter::M128;
	if (compound && role == GR_PERC && (style == GS_AFRO || style == GS_LATIN)) {
		static const char kBell[] = "x...x...x.x...x...x...x.";
		for (int at = 0; at < n; at++)
			buf[at] = kBell[at % 24];
	}
	if (role == GR_LOW && psyRoll(style))
		for (int at = 0; at < n; at++) {
			int o = 0;
			if (barmap::ternaryAt(m, at, &o) && (o == 2 || o == 4))
				buf[at] = '4';
		}
	return buf;
}

}  // namespace gen

/// Track `t` (role `role`) written anew: `length` sixteenths, the style's grid
/// with the settings, the seed's dice. Everything the track held goes (its
/// steps, its Euclid); its ENERGY mode stays (a track of before is one of now).
inline void genTrack(Track& tr, int t, int role, const GenSettings& g, int length) {
	using namespace gen;
	length = length < 1 ? 16 : (length > kSteps ? kSteps : length);
	tr.clearForGen();
	const float density = g.densityOf(t);
	tr.length = static_cast<uint8_t>(length);
	int style = g.style < kGenStyles ? static_cast<int>(g.style) : static_cast<int>(GS_PSY);
	role = role < 0 || role >= kGenRoles ? static_cast<int>(GR_PERC) : role;
	// (lot 2012 sforet) The style's grid drawn by the seed (the same for every
	// track of the pattern); 0 = kGrid, the one of before.
	const int var = g.wide ? static_cast<int>(genDice(g.seed, 98, 0, 3) * 4.f) & 3 : 0;  // (gridVarOf, g.grid left out: GEN draws)
	// The grid: ORIENT's own in 7/8 and 9/8, its family in 4/4 by the seed.
	const char* grid = gridOf(style, var, role);
	int cycle = 16;
	// (lot 2012 sforet) A phrase of 2 or 4 bars when the track holds whole bars:
	// the second bar of two answers (the percussion and the tone take another
	// grid of the style), the last bar of the phrase ends it (kPhraseEnd below).
	const int bars = length % 16 == 0 ? length / 16 : 0;
	int phrase = !g.wide || bars < 2 ? 0 : bars % 4 == 0 ? 4 : 2;
	const char* answer = phrase && (role == GR_PERC || role == GR_TONE) ? gridOf(style, (var + 1) & 3, role) : grid;
	if (style == GS_ORIENT) {
		if (length % 14 == 0) {
			grid = kAksak7[role];
			cycle = 14;
		}
		else if (length % 18 == 0) {
			grid = kAksak9[role];
			cycle = 18;
		}
		else {
			int fam = static_cast<int>(genDice(g.seed, 99, 0, 1) * 3.f) % 3;
			if (role == GR_KICK || role == GR_LOW)
				grid = kOrientDoum[fam];
			else if (role == GR_SNARE)
				grid = kOrientTek[fam];
		}
	}
	if (cycle != 16) {  // 7/8, 9/8: one bar, no phrase
		phrase = 0;
		answer = grid;
	}
	// (lot2012 mesure2) THE RACK'S METER (g.meter, not 4/4): the grids read over a bar of
	// its steps (meterRow), its beats, its off-beats; a phrase of its bars. 4/4: as before.
	const int mid = core::meter::clampId(g.meter);
	const bool mm = cycle == 16 && mid != core::meter::M44;
	char gbuf[32], abuf[32];
	if (mm) {
		cycle = barmap::steps(mid);
		const int mbars = length % cycle == 0 ? length / cycle : 0;
		phrase = !g.wide || mbars < 2 ? 0 : mbars % 4 == 0 ? 4 : 2;
		const char* a16 = phrase && (role == GR_PERC || role == GR_TONE) ? gridOf(style, (var + 1) & 3, role) : grid;
		answer = meterRow(abuf, a16, style, role, mid);
		grid = meterRow(gbuf, grid, style, role, mid);
	}
	const int phraseBars = mm ? (length % cycle == 0 ? length / cycle : 0) : bars;
	const bool simple8 = !mm || mid == core::meter::M34 || mid == core::meter::M54;  // a bar of simple beats only: the swing of eighths (the jazz waltz)
	const bool space = style == GS_AMBIENT || style == GS_CLASSIC || style == GS_DUBTECH;
	const bool broken = style == GS_ELECTRO || style == GS_DNB || style == GS_BREAK || style == GS_GARAGE;
	const float extra = !g.wide ? 1.f : space && style != GS_CLASSIC ? 0.32f :
	    style == GS_CLASSIC || style == GS_DUB || style == GS_JAZZ || style == GS_SWING || style == GS_MINIMAL ? 0.6f : 1.f;
	float scale = 0.25f + 1.5f * density;
	bool kick = role == GR_KICK;
	const float floor = kStyleSwing[style];
	int swingMicro = static_cast<int>((floor + (1.f - floor) * g.swing) * 8.f + 0.5f);
	for (int i = 0; i < length; i++) {
		int at = i % cycle, bar = i / cycle;
		char ch = (phrase && bar % 2 == 1 ? answer : grid)[at];
		Step& s = tr.steps[i];
		float d = genDice(g.seed, t, i, bar);            // the step's die (a bar has its own)
		float dv = genDice(g.seed, t, i, 50 + bar);      // its velocity
		int toff = 0;
		const bool tern = mm && barmap::ternaryAt(mid, at, &toff);  // a triplet place of a beat of 6
		bool beat = mm ? barmap::isBeat(mid, at) : at % 4 == 0;
		const bool offb = mm ? barmap::offAt(mid, at) : at % 2 == 1;
		bool on = false;
		int vel = 0;
		if (ch == 'X' || ch == 'x') {
			// The backbone; a very low DENSITY thins the hats and percussion too.
			on = !(density < 0.2f && (role == GR_HAT || role == GR_PERC || role == GR_OPEN) && ch == 'x' && d < 0.5f);
			vel = ch == 'X' ? 124 : 100;
		}
		else if (ch == 'o') {  // (lot 2012 sforet) a ghost note, a feathered kick
			on = !(density < 0.2f && d < 0.5f);
			vel = 50;
		}
		else if (ch >= '1' && ch <= '9') {
			float p = static_cast<float>(ch - '0') / 10.f * scale;
			on = d < p;
			vel = beat ? 92 : 76;
		}
		// COMPLEX: syncopations on the off-beat sixteenths (the kick only where the style lets it).
		if (!on && offb) {
			float c = role == GR_HAT || role == GR_PERC ? 0.35f : role == GR_SNARE ? 0.12f : kick || role == GR_LOW ? (kickSyncopates(style) ? 0.2f : 0.f) : 0.15f;
			if (genDice(g.seed, t, i, 100 + bar) < g.complex * c * extra) {
				on = true;
				vel = 72;
			}
		}
		// GHOSTS: soft hits in the gaps (snare, hats, percussion).
		if (!on && (role == GR_SNARE || role == GR_HAT || role == GR_PERC) && !(tern && (toff & 1)) && genDice(g.seed, t, i, 200 + bar) < g.ghosts * extra * (role == GR_SNARE ? 0.4f : 0.25f)) {
			on = true;
			vel = 40;
		}
		if (!on)
			continue;
		if (g.wide && role == GR_HAT && vel > 55)
			vel += beat ? 6 : offb ? -9 : -3;
		if (g.wide && broken && role == GR_SNARE && !beat && vel < 85 && vel > 55)
			vel = 52;
		s.on = 1;
		// A little life in the velocities (an accent stays one).
		s.vel = static_cast<uint8_t>(vel >= 120 ? 127 : vel <= 40 ? vel : clampV(vel + static_cast<int>((dv - 0.5f) * 14.f)));
		// SWING: the off-beat sixteenths late (the kick and the low drum stay on the grid).
		// (lot2012 mesure2) a beat of 6 swings by itself: its triplets stay on the grid.
		if (offb && !tern && !kick && role != GR_LOW)
			s.micro = static_cast<int8_t>(swingMicro);
		// COMPLEX at its top: a ratchet now and then on the hats and percussion.
		if (g.complex > 0.6f && (role == GR_HAT || role == GR_PERC) && genDice(g.seed, t, i, 300 + bar) < (g.complex - 0.6f) * 0.5f)
			s.ratchet = 2;
		// (SONS4) TRAP: the hats roll (2, 3, 4 or 6 in the step), more with COMPLEX,
		// the roll's velocity climbing from soft. (v2 styles rythme) The same
		// for the psy and tekno styles (styleRolls: their hats, their percussion).
		const StyleRolls& rl = styleRolls(style);
		if (((rl.hats && role == GR_HAT) || (rl.perc && role == GR_PERC)) && genDice(g.seed, t, i, 310 + bar) < rl.chance + rl.complexAdd * g.complex) {
			s.ratchet = rl.r[static_cast<int>(genDice(g.seed, t, i, 311 + bar) * 3.99f)];
			s.vel = static_cast<uint8_t>(clampV(s.vel - 20));
			s.roll = static_cast<uint8_t>(styleRollShape(style, genDice(g.seed, t, i, 312 + bar)));  // (lot 0812D) its own die
		}
	}
	// (lot 2012 sforet) The end of each phrase (its last bar, its last beat),
	// one of four drawn by the seed for the whole pattern, so the tracks agree:
	// 0 a pickup (the snare on the "e" and the "a", a percussion on the "and");
	// 1 a break (the hats, the percussion and the low drum stop, the snare
	// struck on the beat; the kick too where it may syncopate); 2 a hit moved
	// (the snare's last hit a sixteenth late, the kick's last off-beat one a
	// sixteenth early where it may syncopate); 3 a run of the toms (TONE,
	// PERC: four rising sixteenths, CLASSIC's timpani crescendo). The pulse
	// of a four-on-the-floor kick is never touched.
	// Emphasize one of this bar's optional grid notes, never a random rest.
	// A second bar answers in the opposite half, the fourth keeps its ending.
	if (g.wide && density > 0.f && !(style == GS_DOWNTEMPO && role == GR_LOW)) {
		for (int start = 0; start + cycle <= length; start += cycle) {
			const int bar = start / cycle;
			const char* row = phrase && bar % 2 ? answer : grid;
			int at = -1;
			float best = 0.f;
			for (int i = 0; i < cycle; i++) {
				if (row[i] < '1' || row[i] > '9' || (phrase && (bar + 1) % phrase == 0 && i >= cycle - 4))
					continue;
				const float score = genDice(g.seed, t, i, 720 + bar / 2) * (row[i] - '0')
				    * ((i < cycle / 2) == (bar % 2 == 0) ? 1.f : 0.6f);
				if (score > best) {
					best = score;
					at = i;
				}
			}
			if (at < 0 || genDice(g.seed, t, bar, 721) >= density * extra * (role <= GR_SNARE ? 1.15f : 0.55f))
				continue;
			Step& note = tr.steps[start + at];
			note.on = 1;
			note.vel = static_cast<uint8_t>(role <= GR_SNARE ? 96 : 84);
			if (!kick && role != GR_LOW && (mm ? barmap::offAt(mid, at) && !barmap::ternaryAt(mid, at, nullptr) : at % 2))
				note.micro = static_cast<int8_t>(swingMicro);
		}
	}
	if (phrase)
		for (int b = phrase - 1; b < phraseBars; b += phrase) {
			const int o = b * cycle + (mm ? barmap::lastBeat(mid) : 12);  // the last beat of the phrase
			// (lot2012 mesure2) its sixteenths: o + 0..3 in 4/4, the triplets of a beat of 6
			auto sub = [&](int k) { return mm ? barmap::beatSub(mid, o, k) : o + k; };
			const int beatEnd = mm ? b * cycle + cycle : o + 4;  // the bar line after it
			const int end = static_cast<int>(genDice(g.seed, 97, b / phrase, 4) * 4.f) & 3;
			const bool kickFree = kickSyncopates(style);
			auto put = [&](int i, int v) {
				if (tr.steps[i].on)
					return;
				tr.steps[i] = Step();
				tr.steps[i].on = 1;
				tr.steps[i].vel = static_cast<uint8_t>(v);
			};
			if (space && (end == 0 || end == 2)) {
				// Single echo or reply. Keep the cut and crescendo as contrasting endings.
				if (role == GR_TONE && end != 1)
					put(sub(end), 74 + end * 6);
			}
			else if (broken && role == GR_SNARE) {
				put(sub(1), 46);
				put(sub(3), 78);
				Step& pick = tr.steps[sub(3)];
				if (end == 0 || (phrase == 4 && end == 2)) {
					pick.ratchet = 2;
					pick.roll = core::RS_BUILD;
				}
			}
			else if (end == 0) {
				if (role == GR_SNARE) {
					put(sub(1), 64);
					put(sub(3), 84);
				}
				else if (role == GR_PERC)
					put(sub(2), 80);
			}
			else if (end == 1) {
				const bool stop = role == GR_HAT || role == GR_OPEN || role == GR_PERC || role == GR_LOW || (kick && kickFree);
				for (int k = (kick ? 1 : 0); stop && o + k < beatEnd; k++)
					tr.steps[o + k] = Step();
				if (role == GR_SNARE) {
					put(o, 110);
					tr.steps[o].vel = static_cast<uint8_t>(std::max<int>(tr.steps[o].vel, 110));
				}
			}
			else if (end == 2) {
				if (role == GR_SNARE || (kick && kickFree)) {
					for (int i = beatEnd - 1; i >= o - 4; i--) {
						if (!tr.steps[i].on || (kick && (mm ? barmap::isBeat(mid, i % cycle) : i % 4 == 0)))
							continue;
						const int to = role == GR_SNARE ? i + 1 : i - 1;
						if (to < b * cycle + cycle && !tr.steps[to].on) {
							tr.steps[to] = tr.steps[i];
							tr.steps[to].micro = 0;
							tr.steps[i] = Step();
						}
						break;
					}
				}
				else if (role == GR_TONE)
					put(sub(2), 84);
			}
			else if (role == GR_TONE || role == GR_PERC) {
				for (int k = 0; k < 4; k++) {
					tr.steps[sub(k)] = Step();
					tr.steps[sub(k)].on = 1;
					tr.steps[sub(k)].vel = static_cast<uint8_t>(70 + 12 * k);
				}
			}
		}
	// (lot2012 foret2) FLAM: a drummer's styles flam the snare's strong hits now and then
	// (more with COMPLEX); a ghost, a roll, a step held by the phrase's end stays as it is.
	if (role == GR_SNARE && genFlams(style))
		for (int i = 0; i < length; i++) {
			Step& s = tr.steps[i];
			if (s.on && s.vel >= 90 && s.ratchet <= 1 && s.roll == core::RS_FLAT && genDice(g.seed, t, i, 931) < 0.12f + 0.25f * g.complex)
				s.roll = core::RS_FLAM;
		}
	// FILLS: the last beat of the track played when FILL is on (rising), the
	// last step a ratchet towards the top. The backbone of the kick stays.
	if (g.fills > 0.f && role != GR_OPEN && length >= 4) {
		for (int k = 0; k < 4 && k < length; k++) {
			int i = length - 4 + k;
			Step& s = tr.steps[i];
			if (s.on || genDice(g.seed, t, i, 400) >= g.fills * (space ? 0.32f : kick ? 0.5f : 0.9f))
				continue;
			s.on = 1;
			s.vel = static_cast<uint8_t>(70 + 16 * k);
			s.cond = COND_FILL;
			if (k == 3 && g.fills > 0.5f && !kick) {
				s.ratchet = g.fills > 0.8f ? 4 : 3;
				s.roll = core::RS_BUILD;  // (lot 0812D, verrous, G6) the roll before the drop: faster and louder
			}
			// (lot 0812D, verrous, G6) The hard and mental styles roll the kick
			// into the bar (FILL only: the beats of the kick stay as written).
			if (k == 3 && g.fills > 0.5f && kick && kickRolls(style)) {
				s.ratchet = g.fills > 0.8f ? 4 : 3;
				s.roll = genDice(g.seed, t, i, 401) < 0.5f ? core::RS_BUILD : core::RS_ACCEL;
			}
		}
	}
	// Short pitched replies from the FM log and the 808 bell.
	if ((style == GS_AMAPIANO && role == GR_LOW) || (style == GS_PHONK && role == GR_TONE)) {
		constexpr float logTune[] = {.29f, .34f, .29f, .39f};
		constexpr float bellTune[] = {.46f, .54f, .59f, .49f};
		for (int i = 0; i < length; ++i) {
			auto& s = tr.steps[i];
			if (!s.on) continue;
			const int degree = (i / 3 + i / cycle) % 4;
			s.setLock(TP_TUNE, style == GS_AMAPIANO ? logTune[degree] : bellTune[degree]);
		}
	}
	// Jersey: ticks 0, 32, 64 of a 96-tick beat. Leave compound meters to meterRow.
	if (style == GS_JERSEY && kick && !mm)
		for (int i = 12; i + 3 < length; i += 16) {
			tr.steps[i + 1].micro = 8;
			tr.steps[i + 3].micro = -8;
		}
	// (corr rythme, C15) The swing of eighths (kStyleSwing8): JAZZ, SWING. After
	// the FILLS: their hits swing too.
	// (lot 2012 sforet) A grid of kGridAlt may swing them though its style does not (AFRO's 12/8).
	// Keep the sparse phrases near their former energy without filling the rests.
	if (g.wide && (style == GS_AMBIENT || style == GS_CLASSIC)) {
		const int gain = style == GS_AMBIENT ? 116 : 108;
		for (int i = 0; i < length; i++) {
			auto& s = tr.steps[i];
			if (s.on && s.vel > 55 && s.cond != COND_FILL)
				s.vel = static_cast<uint8_t>(clampV((s.vel * gain + 50) / 100));
		}
	}
	const float st8 = var > 0 ? std::max(kStyleSwing8[style], kGridAlt[style][var - 1].swing8) : kStyleSwing8[style];
	const float s8 = st8 + (1.f - st8) * g.swing;
	if (st8 > 0.f && s8 > 0.f && (cycle == 16 || (mm && simple8)))
		for (int i = 0; i < length; i++) {
			Step& s = tr.steps[i];
			if (!s.on || (mm ? (i % cycle) % 4 : i % 4) != 2 || kick)
				continue;
			if (s8 <= 0.75f || i + 1 >= length || tr.steps[i + 1].on)
				s.micro = static_cast<int8_t>(std::min(kMicroMax, static_cast<int>(16.f * std::min(s8, 0.75f) + 0.5f)));
			else {
				Step moved = s;
				moved.micro = static_cast<int8_t>(-std::min(kMicroMax, static_cast<int>(24.f - 16.f * s8 + 0.5f)));
				tr.steps[i + 1] = moved;
				s = Step();
			}
		}
}

/// The roles of the eight tracks: the side chain's track is the KICK, the
/// others as their voices (`voices`: the VOICE param of each track).
inline void genRoles(const int* voices, int kickTrack, int* roles) {
	for (int t = 0; t < kTracks; t++)
		roles[t] = t == kickTrack ? GR_KICK : genRole(voiceInstrument(voices[t]));
}

inline void resolveHats(Pattern& p, const int* roles, uint8_t keep, uint8_t hats, bool strict = false) {
	if (!hats)
		return;
	// One articulation at a time. A kept track wins, then the open hat.
	for (int h = 0; h < kTracks; h++) {
		if (roles[h] != GR_HAT || !(hats & (1u << h)))
			continue;
		for (int o = 0; o < kTracks; o++) {
			if (roles[o] != GR_OPEN || !(hats & (1u << o)) || ((keep & (1u << h)) && (keep & (1u << o))))
				continue;
			auto& closed = p.track[h];
			auto& open = p.track[o];
			// A kept lane may have a shorter loop. Check the full common period.
			if (!closed.length || !open.length) continue;
			const int period = strict ? std::lcm(int(closed.length), int(open.length))
			                          : std::min<int>(closed.length, open.length);
			for (int i = 0; i < period; i++) {
				Step& a = closed.steps[i % closed.length];
				Step& b = open.steps[i % open.length];
				if (!a.on || !b.on || (!strict && a.cond != b.cond))
					continue;
				if ((keep & (1u << h)) || (!(keep & (1u << o)) && a.vel > b.vel + 24))
					b = Step();
				else
					a = Step();
			}
		}
	}
}

// FREE at knob zero used the old 50% distribution. Keep its saved seeds reproducible.
inline void legacyLibertyKit(Pattern& p, const int* roles, const GenSettings& g, int length, float amt, uint8_t hats = 0xff) {
	// Independent streams keep another lane unchanged when a track is kept.
	for (int t = 0; t < kTracks; t++) {
		if (g.kept(t))
			continue;
		const int n = std::min<int>(p.track[t].length, std::max(1, length));
		core::Liberty dice(std::max(amt, g.lane[t].liberty), g.seed ^ (0xF0E5u + t));
		if (!dice.on())
			continue;
		Step* st = p.track[t].steps;
		const bool spare = roles[t] == GR_KICK && g.style != GS_FREE;
		if (!spare) {
			bool on[kSteps] = {};
			for (int i = 0; i < n; i++)
				on[i] = st[i].on != 0;
			dice.rhythm(on, n, [&](int from, int to) {
				if (to < 0)
					st[from].on = 0;
				else if (from < 0) {
					st[to] = Step();
					st[to].on = 1;
					st[to].vel = 80;
				} else {
					const Step s0 = st[from];
					st[to] = s0;
					st[from] = Step();
				}
			});
		}
		for (int i = 0; i < n; i++) {
			if (!st[i].on)
				continue;
			if (!spare && st[i].ratchet == 1 && dice.roll(0.06f))
				st[i].ratchet = 2;
			st[i].vel = static_cast<uint8_t>(dice.pull(static_cast<float>(st[i].vel), 30.f, 127.f));
			if (st[i].vel < 1)
				st[i].vel = 1;
		}
	}
	resolveHats(p, roles, g.keep, g.wide ? hats : 0);
}

inline bool hasLiberty(const GenSettings& g, float knob) {
	for (int t = 0; t < kTracks; ++t)
		if (!g.kept(t) && std::max(knob, g.lane[t].liberty) > 0.f)
			return true;
	return false;
}

// Raw knob here: FREE's historic floor must not hide the zero setting.
inline void libertyKit(Pattern& p, const int* roles, const GenSettings& g, int length, float knob, uint8_t hats = 0xff) {
	if (!hasLiberty(g, knob)) {
		legacyLibertyKit(p, roles, g, length, core::libertyDose(0.f, g.style == GS_FREE), hats);
		return;
	}
	int bar = barmap::steps(g.meter);
	if (g.style == GS_ORIENT && !g.meter && (length % 14 == 0 || length % 18 == 0))
		bar = length % 14 == 0 ? 14 : 18;
	const bool free = g.style == GS_FREE;
	const int style = g.style < kGenStyles ? int(g.style) : int(GS_PSY);
	int kick = -1;
	for (int t = 0; t < kTracks; ++t)
		if (roles[t] == GR_KICK) kick = t;
	auto hit = [&](int t, int i) {
		return t >= 0 && p.track[t].steps[i % std::max<int>(1, p.track[t].length)].on;
	};
	// Work out destinations before the bass answers. Never move onto a low hit.
	for (int pass = 0; pass < 2; ++pass) for (int t = 0; t < kTracks; ++t) {
		const int r = roles[t];
		const float dose = std::max(knob, g.lane[t].liberty);
		const float amount = free ? .5f + .5f * dose : dose;
		if (g.kept(t) || amount <= 0.f || (r == GR_KICK) != (pass == 0)) continue;
		auto& tr = p.track[t];
		Step* st = tr.steps;
		const int n = std::min<int>(tr.length, length);
		auto roll = [&](int i, int salt) { return genDice(g.seed, t, i, 1300 + salt); };
		auto add = [&](int i, int v) {
			st[i] = Step();
			st[i].on = 1;
			st[i].vel = v;
		};
		if (r == GR_KICK && bar == barmap::steps(g.meter)) {
			for (int a = 0; a < n; a += bar) {
				if (roll(a, 0) >= 2.f * dose - 1.f) continue;
				int from = -1, to = -1, sources = 0, places = 0;
				for (int i = a + !free; i < std::min(n, a + bar); ++i) {
					if (st[i].on) {
						if (roll(i, 1) * ++sources < 1.f) from = i;
						continue;
					}
					const int col = g.meter ? barmap::col44(g.meter, i-a) : i-a;
					bool allowed = false;
					for (int v = 0; col >= 0 && v < 4; ++v)
						if (v != gridVarOf(g) && gen::gridOf(style, v, r)[col] != '.') allowed = true;
					for (int l = 0; l < kTracks; ++l)
						if (roles[l] == GR_LOW && hit(l, i)) allowed = false;
					if (allowed && roll(i, 2) * ++places < 1.f) to = i;
				}
				if (from >= 0 && to >= 0) {
					st[to] = st[from];
					st[from] = Step();
				}
			}
		}
		int partner = -1;
		if (r == GR_PERC || r == GR_TONE) {
			for (int d = 1; d < kTracks; ++d) {
				int u = (t + d) % kTracks;
				if (roles[u] == GR_PERC || roles[u] == GR_TONE) { partner = u; break; }
			}
			if (!free && n >= bar && n % bar == 0 && roll(0, 3) < amount * .42f)
				tr.length = std::max(3, bar - (roll(0, 4) < .5f ? 1 : 3));
		}
		for (int i = 0; i < tr.length && i < n; ++i) {
			Step& s = st[i];
			const float d = roll(i, 5);
			if (r == GR_LOW) {
				if (hit(kick, i)) {
					if (s.on && d < amount * .7f && i+1 < n && !hit(kick, i+1) && !st[i+1].on) {
						st[i+1] = s;
						s = Step();
					}
				} else if (!s.on && i && hit(kick, i-1) && d < amount * .76f)
					add(i, 89);
			} else if (r == GR_SNARE) {
				if (s.on && s.vel >= 85) continue;
				if (!s.on && i+1 < n && st[i+1].on && st[i+1].vel >= 85 && d < amount * .78f)
					add(i, 57);
				else if (!s.on && d < amount * .1f) add(i, 38);
				if (s.on && roll(i, 6) < amount * .45f) s.ratchet = d < .1f ? 3 : 2;
			} else if (r == GR_HAT || r == GR_OPEN) {
				if (s.on && d < amount * .26f) s = Step();
				else if (s.on && roll(i, 6) < amount * .32f) s.ratchet = 2;
				else if (!s.on && d < amount * (r == GR_HAT ? .26f : .12f)) add(i, 66);
			} else if (r == GR_PERC || r == GR_TONE) {
				if (!s.on && i && hit(partner, i-1) && !hit(partner, i) && d < amount * .55f)
					add(i, 76);
				if (s.on && roll(i, 6) < amount * .72f) s.micro = d < .5f ? -6 : 6;
			}
			if (s.on) s.vel = gen::clampV(s.vel + int((roll(i, 7) - .5f) * amount * (r == GR_KICK ? 24 : 48)));
		}
		// Copy the same beat on all lanes, including its rests.
		if (free && n >= 3 * bar)
			for (int i = 0; i < 4; ++i) st[2*bar+i] = st[i];
	}
	resolveHats(p, roles, g.keep, hats, true);
}

/// GEN on a pattern: the tracks not kept written anew, `length` sixteenths each.
inline void generate(Pattern& p, const int* roles, const GenSettings& g, int length) {
	for (int t = 0; t < kTracks; t++)
		if (!g.kept(t))
			genTrack(p.track[t], t, roles[t], g, length);
}

/// (v10) What GEN writes over its grid (the GEN gestures of the machine only:
/// a factory kit's pattern, written by generate(), stays what it was):
/// - FOREST, DARKPSY, HI-TECH, TRIBE: one percussion or tone in a cycle of its
///   own (an odd length against the sixteen of the others), and, half of the
///   time, another tone or percussion at its own speed. Never the kick, the low
///   drum, the snare nor the hats. A grid of whole bars only.
/// - HARDCORE, HARDTECH (lot 0812D: MENTAL, ACIDCORE): the snare rolls into the next phrase, the last beat
///   of every fourth turn (4:4), with FILLS up.
inline void genCycles(Pattern& p, const int* roles, const GenSettings& g, int length) {
	const int barLen = barmap::steps(g.meter);  // (lot2012 mesure2) whole bars of the rack's meter
	if (length < barLen || length % barLen != 0)
		return;
	if (g.style == GS_FOREST || g.style == GS_DARKPSY || g.style == GS_HITECH || g.style == GS_TRIBE) {
		static constexpr uint8_t kCycle[4][4] = {{11, 13, 7, 15}, {7, 11, 13, 9}, {5, 7, 11, 13}, {11, 13, 15, 9}};  // FOREST DARKPSY HI-TECH TRIBE
		static constexpr uint8_t kSpeed[4] = {2, 4, 4, 2};  // 3/4, 3/2, 3/2, 3/4 (kSpeedNum / kSpeedDen)
		const int at = g.style == GS_FOREST ? 0 : g.style == GS_DARKPSY ? 1 : g.style == GS_HITECH ? 2 : 3;
		int free[kTracks], n = 0;
		for (int t = 0; t < kTracks; t++)
			if (!g.kept(t) && (roles[t] == GR_PERC || roles[t] == GR_TONE))
				free[n++] = t;
		if (n == 0)
			return;
		const int k = static_cast<int>(genDice(g.seed, 0, 0, 900) * n) % n;
		const int cycle = kCycle[at][static_cast<int>(genDice(g.seed, 0, 1, 900) * 4.f) & 3];
		genTrack(p.track[free[k]], free[k], roles[free[k]], g, cycle);
		if (n > 1 && genDice(g.seed, 0, 2, 900) < 0.5f)
			p.track[free[(k + 1) % n]].speed = kSpeed[at];
	}
	else if ((g.style == GS_HARDCORE || g.style == GS_HARDTECH || g.style == GS_MENTAL || g.style == GS_ACIDCORE) && g.fills > 0.f) {  // (lot 0812D) the rolls of the mental too
		for (int t = 0; t < kTracks; t++) {
			if (g.kept(t) || roles[t] != GR_SNARE)
				continue;
			static constexpr uint8_t kRatchet[4] = {1, 2, 2, 4};
			Track& tr = p.track[t];
			for (int i = 0; i < 4; i++) {
				Step& s = tr.steps[length - 4 + i];
				if (s.on)
					continue;  // the backbone stays on every turn, the FILL hits too
				s = Step();
				s.on = 1;
				s.vel = static_cast<uint8_t>(64 + 16 * i);
				s.ratchet = kRatchet[i];
				s.cond = static_cast<uint8_t>(ratioCond(4, 4));
			}
			return;  // one snare
		}
	}
}

/// MUTATE (New) on track `t` (role `role`), as strong as `amount` (0..1),
/// with the dice of `seed`: a hit moves to an empty neighbour or goes, a soft
/// hit comes, the velocities move. The kick's beats stay; the Euclid of the
/// track becomes written steps (as an edit by hand does).
inline void mutateTrack(Track& tr, int t, int role, float amount, uint32_t seed, int meter = 0) {
	int n = tr.length < 1 ? 1 : tr.length;
	if (amount <= 0.f)
		return;
	tr.pulses = 0;
	bool kick = role == GR_KICK;
	for (int i = 0; i < n; i++) {
		Step& s = tr.steps[i];
		float d = genDice(seed, t, i, 500), dv = genDice(seed, t, i, 501);
		if (s.on) {
			if (kick && (meter ? barmap::isBeat(meter, i) : i % 4 == 0))
				continue;  // the pulse stays ((lot2012 mesure2) the beats of the rack's meter)
			if (d < amount * 0.12f) {
				// To an empty neighbour (or gone when there is none).
				int to = dv < 0.5f ? i - 1 : i + 1;
				if (to >= 0 && to < n && !tr.steps[to].on) {
					tr.steps[to] = s;
					s = Step();
					if (to > i)
						i++;  // the moved hit is not moved again
				}
				continue;
			}
			if (d < amount * 0.2f) {
				s.on = 0;
				continue;
			}
			if (s.vel < 127)
				s.vel = static_cast<uint8_t>(gen::clampV(s.vel + static_cast<int>((dv - 0.5f) * amount * 50.f)));
		}
		else if (!kick && d < amount * (role == GR_HAT || role == GR_PERC ? 0.15f : 0.07f)) {
			s = Step();
			s.on = 1;
			s.vel = static_cast<uint8_t>(40 + static_cast<int>(dv * 30.f));
		}
	}
}

/// (corr rythme, C5, E33) THE PUNCH ON THE KICK of the styles whose grid has
/// no LOW (MENTAL, ACIDCORE: "nothing low between", the kick's tail in Core's
/// key IS the bass). Their kits put a second kick on the LOW track, struck with
/// the kick (MENTAL: PUNCH, ACIDCORE: CRUSH, "x...x...x...x..."); GEN gave it the
/// LOW row, empty: it never played, and when the kick's track drew the tail
/// alone (HARDTAIL, its crest 0.6-1 V) the hit lost its punch (the kick 7.8-9 dB
/// under the mix below 120 Hz). Such a LOW track now takes the kick's hits, a
/// little softer. Tracks kept, other styles: as before.
inline bool genLowRowEmpty(int style) {
	if (style < 0 || style >= kGenStyles)
		return false;
	for (const char* c = gen::kGrid[style][GR_LOW]; *c; c++)
		if (*c != '.')
			return false;
	return true;
}
inline void genKickPunch(Pattern& p, const int* roles, const GenSettings& g, int length) {
	if (!genLowRowEmpty(g.style))
		return;
	int kick = -1;
	for (int t = 0; t < kTracks; t++)
		if (roles[t] == GR_KICK)
			kick = t;
	if (kick < 0)
		return;
	const int n = length < 1 ? 1 : (length > kSteps ? kSteps : length);
	for (int t = 0; t < kTracks; t++) {
		if (t == kick || roles[t] != GR_LOW || g.kept(t))
			continue;
		bool any = false;
		for (int i = 0; i < n; i++)
			any = any || p.track[t].steps[i].on;
		if (any)
			continue;
		for (int i = 0; i < n; i++) {
			const Step& k = p.track[kick].steps[i];
			if (!k.on)
				continue;
			Step& s = p.track[t].steps[i];
			s = Step();
			s.on = 1;
			s.vel = static_cast<uint8_t>(std::max(1, k.vel * 85 / 100));
			s.micro = k.micro;
		}
	}
}

}  // namespace foret
