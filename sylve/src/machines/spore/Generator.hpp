#pragma once
// SPORE: GEN, the bass line generator (2026-10-26). Pure C++17, no Rack
// header.
//
// Shift + New writes a whole new line into the pattern edited, from eight
// settings (PAS 2/2 GEN): STYLE, DENSITY, ACCENTS, SLIDES, RANGE, SWING, KICK
// (and MUTATE, the amount New changes, the machine's Mutate control). The line
// is in the degrees of Core's mood (degree 0 = the root), so it is always in
// the scale and follows the root; its length is the pattern's.
//
// The same seed and the same settings give the same line: turning a setting
// re-shapes the line drawn with that seed (every die is a hash of the seed and
// the step, so more DENSITY adds notes and keeps the others).
//
// THE KICK: the sixteenths where the drum machine's kick hits (FORET publishes
// them, core::KickPattern; without it a four-to-the-floor kick, steps 1, 5,
// 9, 13). AVOID = no note on them (the classic psytrance bass: the kick has
// the beat to itself); WITH = notes on them (the first kick of each bar
// always, the others mostly); AUTO = the style decides: ROLLING, ACID and
// OFFBEAT avoid it, DUB, TECHNO and TRAP play with it, FUNK and REESE are
// free (they place their notes by their own rhythm).
#include "Sequencer.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace spore {

// (2026-11-16) Eight more, after the eight of before (their numbers and names
// stay: a patch saved before reads the same): FREE (no genre: a rhythm of the
// seed's own, the pitches weighed as a bass plays them; the style of a new
// SPORE) and seven drawn from the typical lines that left the pads of Track.
#include "GenStyles5.hpp"  // (reana3) the macros of the fifth page (its rows come after GenStyles4.hpp)
#include "GenStyles6.hpp"  // (v2-spore) the macros of the lead styles
#include "GenStyles7.hpp"  // (lot 0812D mental) the macros of MENTAL and ACIDCORE
#include "GenStyles8.hpp"  // (lot 2012 sbasses) the macros of the melodic leads
enum GenStyle : int {
	GS_ROLLING, GS_ACID, GS_OFFBEAT, GS_DUB, GS_FUNK, GS_TECHNO, GS_REESE, GS_TRAP,
	GS_FREE, GS_GALLOP, GS_RUMBLE, GS_ELECTRO, GS_WALKING, GS_DISCO, GS_DNB, GS_GARAGE,
	// (2026-11-16, second lot) eight more: three pages of eight pads
	GS_PSYFULL, GS_DARKPSY, GS_MINIMAL, GS_DUBSTEP, GS_REGGAE, GS_SYNTH, GS_HOUSE, GS_BREAKS,
	// (2026-11-18, SONS4 textures) a fourth page: AMAPIANO and its neighbours (GenStyles4.hpp)
	GS_AMAPIANO, GS_AFROHOUSE, GS_GQOM, GS_BOUNCE, GS_UKFUNKY, GS_BAILE, GS_JERSEY, GS_KWAITO,
	// (reana3) a fifth page: PSYCHILL, DOWNTEMPO, the hard ones (GenStyles5.hpp)
	SPORE_GENSTYLES5_ENUM
	// (v2-spore) the lead styles of SPORE (GenStyles6.hpp), first on its pads
	SPORE_GENSTYLES6_ENUM
	// (lot 0812D mental) MENTAL and ACIDCORE, at the end (GenStyles7.hpp)
	SPORE_GENSTYLES7_ENUM
	// (lot 2012 sbasses) the melodic leads, at the end (GenStyles8.hpp)
	SPORE_GENSTYLES8_ENUM
	GS_COUNT
};
#include "GenStyles4.hpp"
#include "GenStyles5.hpp"  // (reana3) its rows, this time
#include "GenStyles6.hpp"  // (v2-spore) its rows
#include "GenStyles7.hpp"  // (lot 0812D mental) its rows
#include "GenStyles8.hpp"  // (lot 2012 sbasses) its rows
#include "GenWide.hpp"  // (lot2012 styles3) SYNTH TECHNO AMBIENT widened
/// (reana3) The styles written as rows of data: the fourth page and the fifth.
constexpr bool isStyle4(int s) { return s >= GS_AMAPIANO && s < GS_COUNT; }
inline const genfig4::Style4& style4(int s) {
	return s >= GS_L_TRANCE ? genfig8::kStyles[s - GS_L_TRANCE] : s >= GS_L_MENTAL ? genfig7::kStyles[s - GS_L_MENTAL] : s >= GS_L_DARKPSY ? genfig6::kStyles[s - GS_L_DARKPSY] : s >= GS_HARDSTYLE ? genfig5::kStyles[s - GS_HARDSTYLE] : genfig4::kStyles[s - GS_AMAPIANO];
}
/// (v2-spore) A lead style of SPORE.
constexpr bool isLeadStyle(int s) { return s >= GS_L_DARKPSY && s < GS_COUNT; }
constexpr int kGenStylePages = (GS_COUNT + 7) / 8;  // (lot 0812D mental) a last page of two (GS_COUNT / 8 before: 7)
/// (lot 0812D mental) MENTAL / ACIDCORE: GEN plays the 303, a hard drive before its filter.
/// (lot 2012 sbasses) A melodic lead (GenStyles8.hpp): its notes sing (2c), its cry left low.
constexpr bool isMeloLead(int s) { return s >= GS_L_TRANCE && s < GS_COUNT; }
constexpr bool isMental(int s) { return s == GS_L_MENTAL || s == GS_L_ACIDCORE; }
constexpr int kGenStylesOld = 8;  // the eight of before (Shift + New + a pad of the bottom row)
constexpr const char* kGenStyleNames[GS_COUNT] = {"ROLLING", "ACID", "OFFBEAT", "DUB", "FUNK", "TECHNO", "REESE", "TRAP",
	"FREE", "GALLOP", "RUMBLE", "ELECTRO", "WALKING", "DISCO", "DNB", "GARAGE",
	"PSYFULL", "DKPSY BS", "MINIMAL", "DUBSTEP", "REGGAE", "SYNTH", "HOUSE", "BREAKS",
	genfig4::kNames[0], genfig4::kNames[1], genfig4::kNames[2], genfig4::kNames[3],
	genfig4::kNames[4], genfig4::kNames[5], genfig4::kNames[6], genfig4::kNames[7],  // (SONS4)
	genfig5::kNames[0], genfig5::kNames[1], genfig5::kNames[2], genfig5::kNames[3],
	genfig5::kNames[4], genfig5::kNames[5], genfig5::kNames[6], genfig5::kNames[7],  // (reana3)
	genfig6::kNames[0], genfig6::kNames[1], genfig6::kNames[2], genfig6::kNames[3], genfig6::kNames[4], genfig6::kNames[5],
	genfig6::kNames[6], genfig6::kNames[7], genfig6::kNames[8], genfig6::kNames[9], genfig6::kNames[10], genfig6::kNames[11],
	genfig6::kNames[12], genfig6::kNames[13], genfig6::kNames[14], genfig6::kNames[15],  // (v2-spore)
	genfig7::kNames[0], genfig7::kNames[1],  // (lot 0812D mental)
	genfig8::kNames[0], genfig8::kNames[1], genfig8::kNames[2], genfig8::kNames[3], genfig8::kNames[4], genfig8::kNames[5]};  // (lot 2012 sbasses)
static_assert(core::families::covers(core::families::kStyleVocab, kGenStyleNames), "a style without a genre (core/Families.hpp kStyleWords)");
/// The styles in the order of the pads of Track (FREE first; Shift = the eight after).
constexpr int kGenStylePads[GS_COUNT] = {
	// (v2-spore) SPORE's lead styles first: the eight of the design, then the eight more
	GS_L_DARKPSY, GS_L_HITECH, GS_L_GOA, GS_L_TEKNO, GS_L_HARDCORE, GS_L_INDUS, GS_L_ACIDSCREAM, GS_L_AMBCRY,
	GS_L_FULLON, GS_L_FOREST, GS_L_TRIBE, GS_L_HARDTEK, GS_L_HARDTECHNO, GS_L_PSYCHILL, GS_L_DOWNTEMPO, GS_L_RIFF,
	GS_FREE, GS_ROLLING, GS_ACID, GS_OFFBEAT, GS_DUB, GS_FUNK, GS_TECHNO, GS_REESE,
	GS_TRAP, GS_GALLOP, GS_RUMBLE, GS_ELECTRO, GS_WALKING, GS_DISCO, GS_DNB, GS_GARAGE,
	GS_PSYFULL, GS_DARKPSY, GS_MINIMAL, GS_DUBSTEP, GS_REGGAE, GS_SYNTH, GS_HOUSE, GS_BREAKS,
	GS_AMAPIANO, GS_AFROHOUSE, GS_GQOM, GS_BOUNCE, GS_UKFUNKY, GS_BAILE, GS_JERSEY, GS_KWAITO,  // (SONS4)
	GS_PSYCHILL, GS_DOWNTEMPO, GS_HARDSTYLE, GS_DRILL, GS_PHONK, GS_HITECH, GS_GOA, GS_EBM,
	GS_L_MENTAL, GS_L_ACIDCORE,  // (reana3) the owner's two first
	GS_L_TRANCE, GS_L_HOUSE, GS_L_FUNK, GS_L_JAZZ, GS_L_CLASSIC, GS_L_ESWING};  // (lot 2012 sbasses) after them, on the last page
/// What each style is, for the menus.
constexpr const char* kGenStyleWhat[GS_COUNT] = {
	"psytrance: rolling sixteenths, the three after the kick",
	"303: slides, accents, octave jumps",
	"house / techno: the bass on the off-beat",
	"dub: rare long notes, space",
	"funk: syncopations, ghost notes, octaves",
	"techno: pulsed, repetitive",
	"reese: long held notes, slow moves",
	"trap: long 808 notes with glides, 32nds and triplets",
	"free: no genre, a rhythm of its own that sits",
	"goa gallop: the root galloping",
	"techno rumble: the off-beat sixteenths",
	"electro: syncopated, 3-3-2",
	"walking bass: quarter notes that walk",
	"disco: eighths, the octave on the off-beat",
	"drum and bass: two-step, long notes",
	"UK garage: two-step, short and syncopated",
	"full-on psytrance: rolling, the octave and the fifth at the turn",
	"dark psy: rolling, low steps, bursts of thirty-seconds",
	"minimal: a few notes, a lot of air",
	"dubstep: half-time, long notes, triplet bursts",
	"reggae: nothing on the one, the line bubbles after it",
	"synthwave: straight eighths on the chord's root",
	"house: syncopated, the octave on the off-beats",
	"breaks: syncopated around the snare, some held",
	genfig4::kWhat[0], genfig4::kWhat[1], genfig4::kWhat[2], genfig4::kWhat[3],
	genfig4::kWhat[4], genfig4::kWhat[5], genfig4::kWhat[6], genfig4::kWhat[7],  // (SONS4)
	genfig5::kWhat[0], genfig5::kWhat[1], genfig5::kWhat[2], genfig5::kWhat[3],
	genfig5::kWhat[4], genfig5::kWhat[5], genfig5::kWhat[6], genfig5::kWhat[7],  // (reana3)
	genfig6::kWhat[0], genfig6::kWhat[1], genfig6::kWhat[2], genfig6::kWhat[3], genfig6::kWhat[4], genfig6::kWhat[5],
	genfig6::kWhat[6], genfig6::kWhat[7], genfig6::kWhat[8], genfig6::kWhat[9], genfig6::kWhat[10], genfig6::kWhat[11],
	genfig6::kWhat[12], genfig6::kWhat[13], genfig6::kWhat[14], genfig6::kWhat[15],  // (v2-spore)
	genfig7::kWhat[0], genfig7::kWhat[1],  // (lot 0812D mental)
	genfig8::kWhat[0], genfig8::kWhat[1], genfig8::kWhat[2], genfig8::kWhat[3], genfig8::kWhat[4], genfig8::kWhat[5],  // (lot 2012 sbasses)
};
enum GenKick : int { GK_AUTO, GK_AVOID, GK_WITH, GK_COUNT, GK_FREE = GK_COUNT };
constexpr const char* kGenKickNames[GK_COUNT] = {"AUTO", "AVOID", "WITH"};
/// What AUTO is on each style.
constexpr int kGenAutoKick[GS_COUNT] = {GK_AVOID, GK_AVOID, GK_AVOID, GK_WITH, GK_FREE, GK_WITH, GK_FREE, GK_WITH,
	GK_FREE, GK_FREE, GK_AVOID, GK_FREE, GK_WITH, GK_WITH, GK_FREE, GK_FREE,
	GK_AVOID, GK_AVOID, GK_FREE, GK_WITH, GK_FREE, GK_WITH, GK_FREE, GK_FREE,
	// (SONS4) the fourth page: FREE / AVOID / WITH from its table
	GK_AVOID, GK_FREE, GK_WITH, GK_AVOID, GK_FREE, GK_WITH, GK_FREE, GK_AVOID,
	// (reana3) the fifth page, from its table
	GK_AVOID, GK_FREE, GK_WITH, GK_AVOID, GK_AVOID, GK_FREE, GK_WITH, GK_FREE,
	// (v2-spore) the lead styles (GenStyles6.hpp)
	GK_AVOID, GK_AVOID, GK_FREE, GK_FREE, GK_AVOID, GK_WITH, GK_FREE, GK_FREE,
	GK_AVOID, GK_AVOID, GK_WITH, GK_FREE, GK_AVOID, GK_FREE, GK_WITH, GK_FREE,
	GK_AVOID, GK_AVOID,  // (lot 0812D mental) the 303 between the kicks
	GK_FREE, GK_FREE, GK_FREE, GK_FREE, GK_FREE, GK_FREE};  // (lot 2012 sbasses) the melodic leads: their own rhythm
/// (2026-11-16) The figures of the styles added, a weight a sixteenth (their
/// first is the reference MUTATE moves to, Mutate.hpp).
namespace genfig {
constexpr float kGallop[3][4] = {{0.95f, 0.03f, 0.9f, 0.9f}, {0.05f, 0.03f, 0.95f, 0.95f}, {0.95f, 0.9f, 0.03f, 0.9f}};
constexpr float kRumble[3][4] = {{0.03f, 0.9f, 0.1f, 0.9f}, {0.03f, 0.9f, 0.5f, 0.9f}, {0.03f, 0.6f, 0.03f, 0.95f}};
constexpr float kElectro[2][16] = {
	{1.f, 0.05f, 0.05f, 0.8f, 0.05f, 0.05f, 0.8f, 0.05f, 0.7f, 0.05f, 0.6f, 0.05f, 0.05f, 0.6f, 0.05f, 0.5f},
	{1.f, 0.05f, 0.6f, 0.05f, 0.05f, 0.7f, 0.05f, 0.05f, 0.9f, 0.05f, 0.05f, 0.7f, 0.05f, 0.6f, 0.3f, 0.05f}};
constexpr float kWalking[4] = {1.f, 0.02f, 0.2f, 0.02f};
constexpr float kDisco[2][4] = {{0.95f, 0.06f, 0.95f, 0.06f}, {0.95f, 0.06f, 0.95f, 0.35f}};
constexpr float kDnb[2][16] = {
	{1.f, 0.04f, 0.04f, 0.04f, 0.04f, 0.04f, 0.1f, 0.04f, 0.04f, 0.04f, 0.85f, 0.04f, 0.5f, 0.04f, 0.15f, 0.04f},
	{1.f, 0.04f, 0.04f, 0.3f, 0.04f, 0.04f, 0.04f, 0.6f, 0.04f, 0.04f, 0.8f, 0.04f, 0.04f, 0.4f, 0.04f, 0.04f}};
constexpr float kGarage[2][16] = {
	{1.f, 0.05f, 0.05f, 0.3f, 0.05f, 0.05f, 0.75f, 0.05f, 0.05f, 0.7f, 0.05f, 0.05f, 0.2f, 0.05f, 0.6f, 0.05f},
	{0.9f, 0.05f, 0.05f, 0.6f, 0.05f, 0.05f, 0.3f, 0.05f, 0.05f, 0.8f, 0.05f, 0.6f, 0.05f, 0.05f, 0.7f, 0.2f}};
// (second lot)
constexpr float kMinimal[2][16] = {
	{0.9f, 0.03f, 0.03f, 0.1f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.1f, 0.6f, 0.03f, 0.03f, 0.3f, 0.03f, 0.1f},
	{0.2f, 0.03f, 0.03f, 0.7f, 0.03f, 0.03f, 0.1f, 0.6f, 0.03f, 0.03f, 0.2f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f}};
constexpr float kDubstep[2][16] = {
	{1.f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.3f, 0.03f, 0.03f, 0.03f, 0.6f, 0.03f, 0.4f, 0.03f, 0.2f, 0.03f},
	{1.f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.4f, 0.7f, 0.03f, 0.03f, 0.03f, 0.3f, 0.03f, 0.5f, 0.03f}};
constexpr float kReggae[2][16] = {
	{0.05f, 0.03f, 0.4f, 0.1f, 0.1f, 0.03f, 0.6f, 0.3f, 0.9f, 0.03f, 0.5f, 0.6f, 0.3f, 0.03f, 0.7f, 0.2f},
	{0.05f, 0.03f, 0.1f, 0.5f, 0.8f, 0.03f, 0.5f, 0.1f, 0.9f, 0.03f, 0.3f, 0.5f, 0.6f, 0.03f, 0.4f, 0.1f}};
constexpr float kSynth[2][4] = {{0.97f, 0.04f, 0.97f, 0.04f}, {0.97f, 0.04f, 0.97f, 0.3f}};
constexpr float kHouse[2][16] = {
	{0.6f, 0.05f, 0.5f, 0.7f, 0.05f, 0.1f, 0.8f, 0.3f, 0.3f, 0.05f, 0.7f, 0.6f, 0.05f, 0.2f, 0.8f, 0.4f},
	{0.8f, 0.05f, 0.1f, 0.6f, 0.05f, 0.5f, 0.7f, 0.05f, 0.1f, 0.6f, 0.8f, 0.05f, 0.4f, 0.05f, 0.7f, 0.5f}};
constexpr float kBreaks[2][16] = {
	{1.f, 0.05f, 0.1f, 0.5f, 0.05f, 0.1f, 0.6f, 0.1f, 0.1f, 0.6f, 0.9f, 0.05f, 0.2f, 0.1f, 0.5f, 0.3f},
	{1.f, 0.05f, 0.5f, 0.05f, 0.05f, 0.4f, 0.1f, 0.6f, 0.05f, 0.1f, 0.8f, 0.3f, 0.05f, 0.5f, 0.1f, 0.4f}};
/// FREE: the weight of sixteenth `q` of the seed's own figure (`r` 0..1, a die
/// of the seed and of q): the bar line nearly always, the beats and the
/// off-beat eighths more often than the weak sixteenths, each by its die.
constexpr float freeWeight(int q, float r) {
	return q == 0 ? 0.92f : (q % 4 == 0 ? 0.25f : q % 2 == 0 ? 0.2f : 0.08f) + 0.75f * r * r;
}
}  // namespace genfig
/// (2026-11-13, ultime) GEN's TARGET (PAS 2/6 GEN, encoder 7, the page of
/// every machine): NOTES (a line, as before), SOUND (a factory sound of the
/// style, then a light MUTATE of the sound; the line stays), ALL (both).
enum GenTarget : int { GT_NOTES, GT_SOUND, GT_ALL, GT_COUNT };
constexpr const char* kGenTargetNames[GT_COUNT] = {"NOTES", "SOUND", "ALL"};
constexpr int kGenRangeMax = 14;  // degrees: two octaves in a mood of seven notes
/// A four-to-the-floor kick on sixteen steps: the kick without FORET.
constexpr uint64_t kKickFourBits = 0x1111u;

/// (lot 0812B, C3) What CHORDS = STYLE comes to on each style (core/ChordFollow.hpp):
/// PEDAL for the lines that hold their root (psy, acid, techno, the hard ones,
/// the psy leads: the root under the chords, only a note that grinds moves);
/// TONES for the styles that move their own root along the phrase (kProg) and
/// the slow leads (PSYCHILL, DOWNTEMPO, AMB CRY: the chord's notes); ROOT for
/// the rest (chill, the world pages): the line goes where the chord goes.
inline int genChordMode(int style) {
	switch (clampi(style, 0, GS_COUNT - 1)) {
		case GS_ROLLING: case GS_ACID: case GS_TECHNO: case GS_GALLOP: case GS_RUMBLE: case GS_PSYFULL: case GS_DARKPSY:
		case GS_MINIMAL: case GS_ELECTRO: case GS_HARDSTYLE: case GS_HITECH: case GS_GOA: case GS_EBM:
		case GS_L_DARKPSY: case GS_L_HITECH: case GS_L_GOA: case GS_L_TEKNO: case GS_L_HARDCORE: case GS_L_INDUS:
		case GS_L_ACIDSCREAM: case GS_L_FULLON: case GS_L_FOREST: case GS_L_TRIBE: case GS_L_HARDTEK: case GS_L_HARDTECHNO:
		case GS_L_RIFF:
		case GS_L_MENTAL: case GS_L_ACIDCORE:  // (lot 0812D mental)
			return core::CF_PEDAL;
		case GS_DUB: case GS_REESE: case GS_FUNK: case GS_TRAP: case GS_OFFBEAT: case GS_FREE: case GS_WALKING: case GS_DISCO:
		case GS_DNB: case GS_GARAGE: case GS_DUBSTEP: case GS_REGGAE: case GS_SYNTH: case GS_HOUSE: case GS_BREAKS:
		case GS_L_PSYCHILL: case GS_L_DOWNTEMPO: case GS_L_AMBCRY:
		SPORE_GENSTYLES8_CASES  // (lot 2012 sbasses) the melodic leads: the chord's notes
			return core::CF_TONES;
		default: break;
	}
	return isStyle4(style) && !isLeadStyle(style) && style4(style).prog ? core::CF_TONES : core::CF_ROOT;
}
/// The eight settings of GEN (the seventh: KICK; the eighth encoder is the
/// machine's Mutate). Plain bytes: copied into the Undo, the scenes, the bank.
struct GenSettings {
	uint8_t style = GS_ROLLING;
	uint8_t density = 50;  // 0..100 %
	uint8_t accents = 35;  // 0..100 %
	uint8_t slides = 25;   // 0..100 %
	uint8_t range = 4;     // 0..14 degrees above the root (7 = an octave in seven notes)
	uint8_t swing = 0;     // 0..100 %: the off-beat sixteenths up to a third of a step late
	uint8_t kick = GK_AUTO;
	uint8_t target = GT_NOTES;  // (2026-11-13) GenTarget, in the byte that was spare

	bool operator==(const GenSettings& o) const {
		return style == o.style && density == o.density && accents == o.accents && slides == o.slides && range == o.range && swing == o.swing && kick == o.kick
		       && target == o.target;
	}
	bool operator!=(const GenSettings& o) const { return !(*this == o); }
	void clampAll() {
		style = static_cast<uint8_t>(clampi(style, 0, GS_COUNT - 1));
		density = static_cast<uint8_t>(clampi(density, 0, 100));
		accents = static_cast<uint8_t>(clampi(accents, 0, 100));
		slides = static_cast<uint8_t>(clampi(slides, 0, 100));
		range = static_cast<uint8_t>(clampi(range, 0, kGenRangeMax));
		swing = static_cast<uint8_t>(clampi(swing, 0, 100));
		kick = static_cast<uint8_t>(clampi(kick, 0, GK_COUNT - 1));
		target = static_cast<uint8_t>(clampi(target, 0, GT_COUNT - 1));
	}
	/// "style=ACID density=50 ..." (the patch, the bank): by name, so that a
	/// later version can add settings.
	void write(char* out, size_t size) const {
		int n = std::snprintf(out, size, "style=%s density=%d accents=%d slides=%d range=%d swing=%d kick=%s", kGenStyleNames[clampi(style, 0, GS_COUNT - 1)],
		                      density, accents, slides, range, swing, kGenKickNames[clampi(kick, 0, GK_COUNT - 1)]);
		// (2026-11-13) TARGET, only when not NOTES (absent = NOTES, as before).
		if (target != GT_NOTES && n > 0 && static_cast<size_t>(n) < size)
			std::snprintf(out + n, size - static_cast<size_t>(n), " target=%s", kGenTargetNames[clampi(target, 0, GT_COUNT - 1)]);
	}
	/// Reads write(); a field missing keeps its default (an empty text = the defaults).
	void read(const char* text) {
		*this = GenSettings();
		if (!text)
			return;
		const char* at = text;
		while (*at) {
			while (*at == ' ')
				at++;
			const char* eq = std::strchr(at, '=');
			if (!eq)
				break;
			char key[16] = {}, val[16] = {};
			size_t kn = static_cast<size_t>(eq - at);
			std::snprintf(key, sizeof(key), "%.*s", static_cast<int>(kn < 15 ? kn : 15), at);
			const char* v = eq + 1;
			size_t vn = 0;
			// (v10) Up to the next key, not to the first space: "AMB CRY", "GOA BS" and
			// the other names in two words were cut, and the field after them lost.
			const char* next = std::strchr(v, '=');
			vn = next ? static_cast<size_t>(next - v) : std::strlen(v);
			if (next)
				while (vn > 0 && v[vn] != ' ')
					vn--;
			while (vn > 0 && v[vn - 1] == ' ')
				vn--;
			std::snprintf(val, sizeof(val), "%.*s", static_cast<int>(vn < 15 ? vn : 15), v);
			at = v + vn;
			auto named = [&](const char* const* names, int n) {
				for (int i = 0; i < n; i++)
					if (!std::strcmp(names[i], val))
						return i;
				return -1;
			};
			int number = std::atoi(val);
			if (!std::strcmp(key, "style")) {
				int s = named(kGenStyleNames, GS_COUNT);
				if (s < 0)  // (v10) the names of before in the patches already saved
					s = !std::strcmp(val, "HITECH") ? GS_L_HITECH : !std::strcmp(val, "HARDTECH") ? GS_L_HARDTECHNO : !std::strcmp(val, "AMB CRY") ? GS_L_AMBCRY : -1;
				if (s >= 0)
					style = static_cast<uint8_t>(s);
			}
			else if (!std::strcmp(key, "kick")) {
				int k = named(kGenKickNames, GK_COUNT);
				if (k >= 0)
					kick = static_cast<uint8_t>(k);
			}
			else if (!std::strcmp(key, "target")) {
				int t = named(kGenTargetNames, GT_COUNT);
				if (t >= 0)
					target = static_cast<uint8_t>(t);
			}
			else if (!std::strcmp(key, "density"))
				density = static_cast<uint8_t>(clampi(number, 0, 100));
			else if (!std::strcmp(key, "accents"))
				accents = static_cast<uint8_t>(clampi(number, 0, 100));
			else if (!std::strcmp(key, "slides"))
				slides = static_cast<uint8_t>(clampi(number, 0, 100));
			else if (!std::strcmp(key, "range"))
				range = static_cast<uint8_t>(clampi(number, 0, kGenRangeMax));
			else if (!std::strcmp(key, "swing"))
				swing = static_cast<uint8_t>(clampi(number, 0, 100));
		}
		clampAll();
	}
};

/// The kick on step `i`: FORET's pattern (`bits`, `length`), or four to the floor.
inline bool genKickAt(uint64_t bits, int length, int i) {
	if (length < 1)
		return false;
	int s = i % length;
	return ((bits >> s) & 1u) != 0;
}
/// What KICK comes to on a style: GK_AVOID, GK_WITH or GK_FREE.
inline int genKickMode(const GenSettings& g) {
	int k = clampi(g.kick, 0, GK_COUNT - 1);
	return k == GK_AUTO ? kGenAutoKick[clampi(g.style, 0, GS_COUNT - 1)] : k;
}
/// (lot2012 mesure3) The styles that roll in triplet eighths in 6/8 and 12/8
/// (core::metergen::rollTriplets after the projection): psy, acid, techno, rolling.
inline bool genRollsTriplets(int style) {
	switch (style) {
		case GS_ROLLING: case GS_ACID: case GS_TECHNO: case GS_GALLOP: case GS_RUMBLE: case GS_PSYFULL: case GS_DARKPSY:
		case GS_HITECH: case GS_GOA:
			return true;
		default: return false;
	}
}

/// A new line of `length` steps into `out` (its locks and settings plain;
/// DUO and the chain of `out` stay), by settings `g` and `seed`, around the
/// kick `kickBits` / `kickLength` (pass kKickFourBits, 16 without FORET).
/// `partner` (DUO, B's line): A's line, answered: fewer notes where it has one.
///
/// THE SECOND DRAW (2026-11-02), what makes a line sound like a bass player's
/// and not like dice:
///   * a PHRASE: the first bar (two for DUB, REESE, TRAP) is the idea, the
///     bars after it play it again (the same dice), and the last bar of the
///     phrase (two or four bars, by the seed) answers it in its second half:
///     the turnaround;
///   * a FIGURE per style chosen by the seed (ROLLING: the three after the
///     kick, the gallop, or the hole in the middle; ACID: dense, syncopated or
///     squelchy; ...), so that two seeds of a style differ in rhythm, not only
///     in notes;
///   * the PITCHES weighed as a bass plays them: the root first, then the
///     fifth, the octave, the third, rarely the others; DUB, REESE, FUNK, TRAP
///     and OFFBEAT may move the root along the phrase (i i VI VII, i i iv v...)
///     when RANGE leaves room; the note before a root on the bar line comes
///     to it from the fifth or a step above (the approach);
///   * the OCTAVE jumps where the style puts them (ACID anywhere, FUNK and
///     OFFBEAT on the off-beats);
///   * SLIDES into a note of another pitch rather than the same one, ACCENTS
///     on the style's strong places and never on a kick unless KICK is WITH
///     (an accent on the kick piles two transients).
/// Every die is still a hash of the seed and the place (DENSITY more keeps
/// the notes it had).
/// (lot 0812B, C3) The degree of `sc` for degree `d` of the seven notes the
/// generator thinks in (its weights: the fifth 4, the third 2): the nearest
/// note of the scale (theory::frameOf). A scale of seven: `d` itself.
inline int genFrameDegree(const theory::Scale& sc, int d) {
	if (sc.size == 7)
		return d;
	return theory::pitchToDegree(sc, 0, theory::degreeToSemitone(theory::frameOf(sc), d));
}
/// `scale` (lot 0812B, C3): Core's, when it has not seven notes the line is
/// written in seven and each note put on the nearest note of the scale (the
/// fifth stays the fifth in a pentatonic); nullptr or seven notes: as before.
inline void generate(Pattern& out, const GenSettings& gIn, uint32_t seed, int length, uint64_t kickBits, int kickLength,
                     const Pattern* partner = nullptr, const theory::Scale* scale = nullptr, bool more = false) {  // (lot 24) `more`: GenWide.hpp's figures after the eight
	GenSettings g = gIn;
	g.clampAll();
	const int L = clampi(length, 1, kSteps);
	const int style = g.style;
	const float D = g.density / 100.f, A = g.accents / 100.f, S = g.slides / 100.f;
	const int R = g.range;
	const int kickMode = genKickMode(g);
	// A die per place and per use, 0..1: the same seed, place and use give the
	// same number, whatever the settings (turning DENSITY keeps the others).
	// (lot 0812C) SPORE's basses have dice of their own: the same seed and the
	// same style no longer write RACINE's line (the leads' dice as before).
	const uint32_t sporeSalt = isLeadStyle(style) ? 0u : 0x5B0E5EEDu;
	auto u = [&](int i, int use) {
		uint32_t h = hash32((seed * 2654435761u ^ sporeSalt) ^ hash32(static_cast<uint32_t>(i) * 977u + static_cast<uint32_t>(use) * 7919u + static_cast<uint32_t>(style) * 104729u + 13u));
		return static_cast<float>(h % 10000u) / 10000.f;
	};
	auto kick = [&](int i) { return genKickAt(kickBits, kickLength, i); };
	// The phrase: the cell (the idea), how many cells to a phrase, and the
	// place whose dice a step uses (the same place in each cell; the second
	// half of the last cell of a phrase its own).
	const bool longCell = (style == GS_DUB || style == GS_REESE || style == GS_TRAP || style == GS_DUBSTEP) && L >= 32;
	const int cell = longCell ? 32 : 16;
	const int phraseCells = longCell ? 2 : (u(-1, 40) < 0.5f ? 2 : 4);
	auto place = [&](int i) {
		if (L <= cell)
			return i;
		int c = i / cell, q = i % cell;
		bool answer = c % phraseCells == phraseCells - 1 && q >= cell / 2;
		return answer ? i : q;
	};
	const int variant = static_cast<int>(u(-2, 41) * 3.f) % 3;  // the style's figure
	const int meloFig = static_cast<int>(u(-2, 47) * 6.f) % 6;  // (lot 2012 sbasses) a melodic lead's figure
	// The root of each bar: some styles move it along the phrase, when RANGE
	// leaves room for the chord's root.
	static const int kProg[6][4] = {{0, 0, 0, 0}, {0, 0, 5, 6}, {0, 0, 3, 4}, {0, 3, 0, 4}, {0, 5, 3, 4}, {0, 0, 0, 4}};
	int prog = 0;
	if (L > 16 && (style == GS_DUB || style == GS_REESE || style == GS_FUNK || style == GS_TRAP || style == GS_OFFBEAT || style == GS_FREE
	               || style == GS_WALKING || style == GS_DISCO || style == GS_DNB || style == GS_GARAGE || style == GS_DUBSTEP
	               || style == GS_REGGAE || style == GS_SYNTH || style == GS_HOUSE || style == GS_BREAKS
	               || (isStyle4(style) && style4(style).prog))) {
		int want = 1 + static_cast<int>(u(-3, 42) * 5.f) % 5;
		bool fits = true;
		for (int k = 0; k < 4; k++)
			fits = fits && kProg[want][k] <= R;
		if (fits && u(-4, 43) < 0.7f)
			prog = want;
	}
	auto barRoot = [&](int i) { return kProg[prog][(i / 16) % 4]; };
	// The weight of a tone `d` degrees above the bar's root: the fifth, the
	// octave, the third first (a mood of seven notes: 4, 7, 2).
	auto toneWeight = [](int d) {
		static const float kTone[8] = {0.3f, 0.45f, 1.1f, 0.5f, 1.6f, 0.6f, 0.5f, 1.3f};
		return d >= 8 ? 0.35f : kTone[d];
	};
	// A degree of the mood above the bar's root: that root (`rootBias` of the
	// time), else a tone weighed as a bass plays it; never past RANGE.
	auto degreeAt = [&](int i, int use, float rootBias) {
		int r0 = barRoot(i);
		if (R <= 0 || u(place(i), use) < rootBias)
			return r0;
		float total = 0.f;
		for (int d = 1; r0 + d <= R; d++)
			total += toneWeight(d);
		if (total <= 0.f)
			return r0;
		float pick = u(place(i), use + 1) * total;
		for (int d = 1; r0 + d <= R; d++) {
			pick -= toneWeight(d);
			if (pick <= 0.f)
				return r0 + d;
		}
		return r0;
	};
	// How likely a note starts on a place of weight `w`, by DENSITY.
	auto chance = [&](float w) { return w <= 0.f ? 0.f : clampf(w + (D - 0.5f) * 1.2f, 0.f, 1.f); };
	// The sixteenths since the last kick (0 = on it, 16 = none in the bar before).
	auto sinceKick = [&](int i) {
		for (int d = 0; d < 16; d++)
			if (i - d >= 0 && kick(i - d))
				return d;
		return 16;
	};
	// DUO, B's line: an answer, it leaves A's notes to A.
	auto partnerAt = [&](int i) { return partner && partner->step[i % clampi(partner->length, 1, kSteps)].kind == ST_NOTE; };
	Pattern p;
	p.clear();
	p.metaFrom(out);
	p.length = static_cast<uint8_t>(L);

	// 1. Where the notes start: the style's figure, its weight on each place.
	// (lot2012 styles2) figW(i, v): the weight of the style's own figure `v`
	// (0, 1, 2) on step i; figAt below derives the eight the seed draws from.
	auto figW = [&](int i, int v) -> float {
		const int q = i % 16, b = i % 4;
		float w = 0.f;
		switch (style) {
			case GS_ROLLING: {
				// The sixteenths after each kick: all three, the gallop (a hole
				// after the kick), or a hole in the middle.
				static const float kRoll[3][4] = {{0.f, 0.9f, 0.9f, 0.9f}, {0.f, 0.25f, 0.9f, 0.9f}, {0.f, 0.9f, 0.3f, 0.9f}};
				int d = sinceKick(i);
				w = d == 0 ? 0.f : d < 4 ? kRoll[v][d] : 0.9f;
				break;
			}
			case GS_ACID: {
				static const float kAcid[3][16] = {
					{0.9f, 0.5f, 0.7f, 0.6f, 0.8f, 0.5f, 0.7f, 0.6f, 0.9f, 0.5f, 0.7f, 0.6f, 0.8f, 0.6f, 0.7f, 0.7f},
					{0.9f, 0.3f, 0.6f, 0.8f, 0.3f, 0.7f, 0.5f, 0.7f, 0.9f, 0.3f, 0.6f, 0.8f, 0.4f, 0.7f, 0.8f, 0.5f},
					{0.9f, 0.2f, 0.5f, 0.4f, 0.7f, 0.2f, 0.6f, 0.3f, 0.9f, 0.2f, 0.5f, 0.4f, 0.6f, 0.5f, 0.7f, 0.4f}};
				w = kAcid[v][q];
				break;
			}
			case GS_OFFBEAT: {
				static const float kOff[3][4] = {{0.05f, 0.15f, 1.f, 0.3f}, {0.05f, 0.1f, 1.f, 0.55f}, {0.05f, 0.2f, 0.9f, 0.8f}};
				w = kOff[v][b];
				break;
			}
			case GS_DUB: {
				static const float kDub[2][16] = {
					{1.f, 0.06f, 0.06f, 0.06f, 0.06f, 0.06f, 0.35f, 0.06f, 0.06f, 0.06f, 0.5f, 0.06f, 0.06f, 0.06f, 0.06f, 0.06f},
					{1.f, 0.05f, 0.05f, 0.4f, 0.05f, 0.05f, 0.05f, 0.05f, 0.3f, 0.05f, 0.5f, 0.05f, 0.05f, 0.05f, 0.3f, 0.05f}};
				w = kDub[v % 2][q];
				break;
			}
			case GS_FUNK: {
				static const float kFunk[2][16] = {
					{1.f, 0.2f, 0.5f, 0.7f, 0.2f, 0.6f, 0.3f, 0.6f, 0.8f, 0.2f, 0.6f, 0.5f, 0.2f, 0.7f, 0.4f, 0.6f},
					{1.f, 0.3f, 0.7f, 0.2f, 0.6f, 0.2f, 0.7f, 0.4f, 0.3f, 0.7f, 0.2f, 0.6f, 0.8f, 0.2f, 0.6f, 0.5f}};
				w = kFunk[v % 2][q];
				break;
			}
			case GS_TECHNO: break;  // its own eight figures (below)
			case GS_REESE: w = q == 0 ? 1.f : q == 8 ? 0.5f : 0.04f; break;
			// (2026-11-16) the styles added
			case GS_FREE: w = genfig::freeWeight(q, u(-10 - q, 50)); break;
			case GS_GALLOP: w = genfig::kGallop[v][b]; break;
			case GS_RUMBLE: w = genfig::kRumble[v][b]; break;
			case GS_ELECTRO: w = genfig::kElectro[v % 2][q]; break;
			case GS_WALKING:
				w = genfig::kWalking[b];
				// (corr2 rythme, R8, E22) a line of one bar (the rack's GEN) walks in four quarters
				if (L <= 16 && b != 0)
					w = 0.f;
				break;
			case GS_DISCO: w = genfig::kDisco[v % 2][b]; break;
			case GS_DNB: w = genfig::kDnb[v % 2][q]; break;
			case GS_GARAGE: w = genfig::kGarage[v % 2][q]; break;
			// (second lot)
			case GS_PSYFULL:
			case GS_DARKPSY: {
				int d = sinceKick(i);
				w = d == 0 ? 0.f : v == 2 && style == GS_DARKPSY && d == 2 ? 0.45f : 0.95f;
				break;
			}
			case GS_MINIMAL: w = genfig::kMinimal[v % 2][q]; break;
			case GS_DUBSTEP: w = genfig::kDubstep[v % 2][q]; break;
			case GS_REGGAE: w = genfig::kReggae[v % 2][q]; break;
			case GS_SYNTH: w = genfig::kSynth[v % 2][b]; break;
			case GS_HOUSE: w = genfig::kHouse[v % 2][q]; break;
			case GS_BREAKS: w = genfig::kBreaks[v % 2][q]; break;
			case GS_AMAPIANO: case GS_AFROHOUSE: case GS_GQOM: case GS_BOUNCE:  // (SONS4)
			case GS_UKFUNKY: case GS_BAILE: case GS_JERSEY: case GS_KWAITO:
			SPORE_GENSTYLES5_CASES  // (reana3)
			SPORE_GENSTYLES6_CASES  // (v2-spore)
			SPORE_GENSTYLES7_CASES  // (lot 0812D mental)
				w = style4(style).fig[v % 2][q];
				break;
			SPORE_GENSTYLES8_CASES {  // (lot 2012 sbasses) six figures a melodic lead; the answer of a phrase another
				const int c = i / cell, qc = i % cell;
				const bool answer = L > cell && c % phraseCells == phraseCells - 1 && qc >= cell / 2;
				w = genfig8::kFigs[style - GS_L_TRANCE][(meloFig + (answer ? 3 : 0)) % 6][q];
				break;
			}
			default: {  // GS_TRAP
				static const float kTrap[2][16] = {
					{1.f, 0.05f, 0.1f, 0.4f, 0.05f, 0.1f, 0.5f, 0.1f, 0.1f, 0.05f, 0.6f, 0.3f, 0.1f, 0.05f, 0.4f, 0.1f},
					{1.f, 0.05f, 0.05f, 0.5f, 0.05f, 0.05f, 0.1f, 0.4f, 0.05f, 0.05f, 0.7f, 0.05f, 0.3f, 0.05f, 0.1f, 0.3f}};
				w = kTrap[v % 2][q];
				break;
			}
		}
		return w;
	};
	// (lot2012 styles2) EIGHT FIGURES a bass style, as RACINE (2913af44): the
	// style's two (or three), the first half of one and the second of the other
	// each way, the first pushed (the sixteenth before beats 2-4 takes the beat's
	// note), the second thinned (its weak sixteenths rare), the third figure
	// where the style has one (else the second filled a little), the first with
	// the second's last beat. The answer of a phrase plays another of the eight.
	// FREE, WALKING and the melodic leads keep their own.
	const bool threeFigs = style == GS_ROLLING || style == GS_ACID || style == GS_OFFBEAT || style == GS_GALLOP || style == GS_RUMBLE || style == GS_DARKPSY;
	const bool ownFigs = style == GS_FREE || style == GS_WALKING || isMeloLead(style);
	const char* const* extra = !more || ownFigs ? nullptr : style == GS_L_HARDCORE ? genwide::kMoreHardcore : style == GS_L_AMBCRY ? genwide::kMoreAmbient
	                         : style == GS_L_DARKPSY ? genwide::kMoreDarkpsy : style == GS_BOUNCE ? genwide::kMoreBounce
	                         : style == GS_HARDSTYLE ? genwide::kMoreHardstyle : style == GS_SYNTH ? genwide::kMoreSynth : nullptr;  // (lot 24)
	const int figs = extra ? 8 + genwide::kMore : 8;
	const int fig = ownFigs ? 0 : static_cast<int>(u(-2, 48) * static_cast<float>(figs)) % figs;
	auto figAt = [&](int i, int f) -> float {
		const int q = i % 16, bar = i - q;
		if (extra && f >= 8)  // (lot 24)
			return std::max(style == GS_L_AMBCRY ? 0.02f : 0.f, genwide::weight(extra[f - 8][q]));
		if (style == GS_SYNTH)  // (lot2012 styles3) GenWide.hpp: eight figures of its own
			return genwide::weight(genwide::kSynth[f][q]);
		if (style == GS_L_AMBCRY)
			return std::max(0.02f, genwide::weight(genwide::kAmbient[f][q]));
		auto F = [&](int v, int k) { return figW(bar + (k & 15), v); };
		switch (ownFigs ? 0 : f) {
			case 0: return figW(i, variant);
			case 1: return F(1, q);
			case 2: return F(q < 8 ? 0 : 1, q);
			case 3: return F(q < 8 ? 1 : 0, q);
			case 4:
				if (q % 4 == 3)
					return std::max(F(0, q), 0.75f * F(0, q + 1));
				return q % 4 == 0 && q != 0 ? 0.55f * F(0, q) : F(0, q);
			case 5: return F(1, q) * (q % 2 ? 0.45f : q % 4 == 2 ? 0.8f : 1.f);
			case 6: {
				if (threeFigs)
					return F(2, q);
				const float w = F(1, q);
				return w > 0.f ? std::min(1.f, w + (q % 2 ? 0.12f : 0.06f)) : 0.f;
			}
			default: return F(q >= 12 ? 1 : 0, q);
		}
	};
	const bool walkStyle = style == GS_WALKING;  // (lot2012 styles3) the walk below (2d), its own rhythm
	bool start[kSteps] = {};
	for (int i = 0; i < L && !walkStyle; i++) {
		const int q = i % 16;
		if (style == GS_TECHNO) {
			// One beat's figure, the same on every beat (repetitive); the last
			// beat of every second bar its own. (lot2012 styles2) Eight figures
			// as RACINE's (three before), the seed picks one; some take two
			// beats (the second beat of the pair its own).
			static const float kBeat[8][8] = {
				{0.9f, 0.3f, 0.75f, 0.4f, 0.9f, 0.3f, 0.75f, 0.4f}, {0.9f, 0.6f, 0.3f, 0.6f, 0.9f, 0.6f, 0.3f, 0.6f},
				{0.5f, 0.2f, 0.95f, 0.5f, 0.5f, 0.2f, 0.95f, 0.5f}, {0.95f, 0.1f, 0.95f, 0.1f, 0.3f, 0.6f, 0.95f, 0.1f},
				{0.1f, 0.85f, 0.85f, 0.2f, 0.1f, 0.85f, 0.85f, 0.2f}, {0.9f, 0.1f, 0.5f, 0.9f, 0.1f, 0.5f, 0.9f, 0.3f},
				{0.95f, 0.5f, 0.1f, 0.1f, 0.6f, 0.1f, 0.95f, 0.6f}, {0.2f, 0.1f, 0.95f, 0.95f, 0.2f, 0.1f, 0.95f, 0.4f}};
			const int tf = static_cast<int>(u(-6, 45) * 8.f) % 8;
			const int b8 = i % 8;
			bool turn = q >= 12 && (i / 16) % 2 == 1;
			float tw = kBeat[tf][b8] * (partnerAt(i) ? 0.35f : 1.f);
			start[i] = u(turn ? i : b8, turn ? 31 : 30) < chance(tw);
			continue;
		}
		const int c = i / cell, qc = i % cell;
		const bool answer = !ownFigs && L > cell && c % phraseCells == phraseCells - 1 && qc >= cell / 2;
		float w = figAt(i, answer ? (fig + 3) % figs : fig);
		if (partnerAt(i))
			w *= 0.35f;
		start[i] = u(place(i), 0) < chance(w);
	}
	// The kick: WITH = notes on it (the first kick of each bar always), AVOID = none there.
	// (corr2 rythme, R8, E22) WALKING walks on the four: KICK WITH adds no note there.
	if (kickMode == GK_WITH && style != GS_WALKING) {
		static const float kOnKick[GS_COUNT] = {0.9f, 0.9f, 0.9f, 0.55f, 0.9f, 0.95f, 0.6f, 0.8f, 0.8f, 0.9f, 0.9f, 0.8f, 0.95f, 0.95f, 0.7f, 0.7f,
		                                        0.9f, 0.9f, 0.7f, 0.9f, 0.5f, 0.95f, 0.8f, 0.8f,
		                                        0.3f, 0.7f, 0.6f, 0.2f, 0.7f, 0.8f, 0.6f, 0.4f,  // (SONS4, = genfig4 onKick)
		                                        0.1f, 0.5f, 0.8f, 0.1f, 0.1f, 0.5f, 0.6f, 0.9f,  // (reana3, = genfig5 onKick)
		                                        0.1f, 0.1f, 0.6f, 0.8f, 0.1f, 0.7f, 0.8f, 0.5f,  // (v2-spore, = genfig6 onKick)
		                                        0.1f, 0.1f, 0.8f, 0.8f, 0.1f, 0.5f, 0.6f, 0.6f,
		                                        0.6f, 0.8f,  // (lot 0812D mental, = genfig7 onKick)
		                                        0.6f, 0.6f, 0.6f, 0.5f, 0.5f, 0.55f};  // (lot 2012 sbasses, = genfig8 onKick)
		for (int i = 0; i < L; i++) {
			if (!kick(i))
				continue;
			bool firstOfBar = true;
			for (int j = (i / 16) * 16; j < i; j++)
				if (kick(j))
					firstOfBar = false;
			if (firstOfBar || u(place(i), 5) < chance(kOnKick[style]))
				start[i] = true;
		}
	}
	if (kickMode == GK_AVOID)
		for (int i = 0; i < L; i++)
			if (kick(i))
				start[i] = false;
	// Never an empty line: one note on the first place allowed.
	bool any = false;
	for (int i = 0; i < L; i++)
		any = any || start[i];
	for (int i = 0; i < L && !any; i++)
		if (!(kickMode == GK_AVOID && kick(i)))
			start[i] = any = true;

	// 2. The notes: pitch, octave, velocity, ratchet; then how long.
	int held = 0;  // DUB, REESE, TRAP: steps the note before still holds
	int walk = 0;  // WALKING: where the walk is
	const bool freeLong = style == GS_FREE && u(-5, 44) < 0.4f;  // FREE: some lines hold their notes
	float accentW[kSteps] = {}, slideW[kSteps] = {};
	for (int i = 0; i < L && !walkStyle; i++) {
		Step& s = p.step[i];
		int b = i % 4, q = i % 16;
		int pl = place(i);
		if (!start[i]) {
			if (held > 0) {
				s.kind = ST_TIE;
				held--;
			}
			continue;
		}
		held = 0;
		s.kind = ST_NOTE;
		float aw = 1.f, sw = 1.f;
		switch (style) {
			case GS_ROLLING:
				// The root, rolling; the last beat of a bar may move.
				s.degree = static_cast<int8_t>(q >= 12 ? degreeAt(i, 10, 0.55f) : degreeAt(i, 10, 0.92f));
				// The psytrance accent: the second sixteenth after the kick.
				aw = sinceKick(i) == 2 ? 0.9f : b == 1 ? 0.6f : 0.3f;
				sw = 0.2f;
				break;
			case GS_ACID:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.4f));
				if (R > 0 && u(pl, 12) < 0.25f * clampf(R / 4.f, 0.f, 1.f))
					s.octave = 1;
				aw = b == 0 ? 0.9f : 0.6f;
				break;
			case GS_OFFBEAT:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.7f));
				// The disco octave: the off-beat up an octave now and then.
				if (R > 0 && u(pl, 12) < (b == 2 ? 0.3f : 0.1f) * clampf(R / 4.f, 0.f, 1.f))
					s.octave = 1;
				aw = b == 2 ? 1.f : 0.3f;
				sw = 0.3f;
				break;
			case GS_DUB:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.6f));
				held = 2 + static_cast<int>(std::lround((1.f - D) * 4.f + u(pl, 13) * 2.f));
				aw = 0.3f;
				sw = 0.2f;
				break;
			case GS_FUNK:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.45f));
				// The octave pops on the off-beat eighths.
				if (R > 0 && u(pl, 12) < (b == 2 ? 0.45f : 0.15f) * clampf(R / 4.f, 0.f, 1.f))
					s.octave = 1;
				// Ghost notes on the weak sixteenths.
				if (b % 2 == 1 && u(pl, 14) < 0.5f)
					s.vel = 40;
				aw = b == 0 ? 1.f : 0.5f;
				sw = 0.4f;
				break;
			case GS_TECHNO: {
				// The beat's figure, on the bar's root; the turn its own.
				bool turn = q >= 12 && (i / 16) % 2 == 1;
				// (lot2012 styles3) the seed's line of one or two notes (seven in ten on one before)
				static const int kColour[6] = {4, 2, 3, 1, 4, 2};
				const int what = genwide::kTechno[static_cast<int>(u(-51, 90) * genwide::kTechnoLines) % genwide::kTechnoLines][i % 8];
				const int colour = barRoot(i) + kColour[static_cast<int>(u(-52, 91) * 6.f) % 6];
				s.degree = static_cast<int8_t>(turn ? degreeAt(i, 10, 0.5f) : what == 2 && colour <= R ? colour : barRoot(i));
				if (!turn && what == 1 && R > 0)
					s.octave = 1;
				aw = b == 0 ? 0.6f : 0.3f;
				sw = 0.1f;
				break;
			}
			case GS_REESE:
				// Long notes moving slowly: held up to the next one.
				s.degree = static_cast<int8_t>(degreeAt(i, 10, q == 0 ? 0.75f : 0.4f));
				held = kSteps;
				aw = 0.2f;
				sw = 0.6f;
				break;
			// (2026-11-16) the styles added
			case GS_FREE:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, q == 0 ? 0.8f : 0.5f));
				if (R > 0 && u(pl, 12) < 0.15f * clampf(R / 4.f, 0.f, 1.f))
					s.octave = 1;
				if (freeLong && u(pl, 13) < 0.55f)
					held = 1 + static_cast<int>(u(pl, 15) * 3.f);
				else if (b % 2 == 1 && u(pl, 14) < 0.25f)
					s.vel = 40;  // a ghost note on a weak sixteenth (the soft velocity of the steps)
				aw = b == 0 ? 0.8f : 0.5f;
				sw = 0.5f;
				break;
			case GS_GALLOP:
				s.degree = static_cast<int8_t>(q >= 12 ? degreeAt(i, 10, 0.6f) : degreeAt(i, 10, 0.93f));
				aw = b == 2 ? 0.8f : b == 3 ? 0.5f : 0.3f;
				sw = 0.15f;
				break;
			case GS_RUMBLE:
				s.degree = static_cast<int8_t>(q >= 12 ? degreeAt(i, 10, 0.7f) : degreeAt(i, 10, 0.96f));
				aw = b == 3 ? 0.8f : 0.3f;
				sw = 0.1f;
				break;
			case GS_ELECTRO:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.6f));
				if (R > 0 && u(pl, 12) < 0.15f * clampf(R / 4.f, 0.f, 1.f))
					s.octave = 1;
				aw = b != 0 ? 0.9f : 0.5f;
				sw = 0.3f;
				break;
			case GS_WALKING: {
				// The bar's root on the bar line, then a step or two up or down.
				static const int kMove[6] = {1, 2, -1, 1, -2, 2};
				if (q == 0)
					walk = barRoot(i);
				else
					walk += kMove[static_cast<int>(u(pl, 10) * 6.f) % 6];
				if (walk > R)
					walk = R > 0 ? R - 1 : 0;
				if (walk < 0)
					walk = R > 0 ? 1 : 0;
				// (corr rythme, C16, E15 / T20) The fourth beat leads into the next
				// bar's root (a walking bass joins the chords: its approach note,
				// chromatic or by the fifth): half the time a degree next to it
				// (half of those a half step off the root itself: Step::semi), 30 %
				// its fifth (or the fourth under it), else the walk. Before, the
				// walk went on at random: 49 % of the bars ended a step or a fifth
				// from where the next began.
				// (corr2 rythme, R8, X6) the last bar too: a line of one bar (the rack's
				// GEN writes 16 steps) leads into its own start, the bar it loops to.
				if (q == 12) {
					const int next = barRoot(i + 4 < L ? i + 4 : 0);
					const float r = u(pl, 11);
					// (corr2 rythme, R8) the loop's own end: the half step to its start 60 % of the time
					const bool own = i + 4 >= L;
					const float half = own ? 0.6f : 0.3f, step = own ? 0.8f : 0.6f, fifth = own ? 0.95f : 0.9f;  // before: 0.3 0.6 0.9
					if (r < half) {
						walk = next;
						s.semi = static_cast<int8_t>(u(pl, 14) < 0.5f ? -1 : 1);
					}
					else if (r < step)
						walk = next + (next >= R || (next > 0 && u(pl, 14) < 0.5f) ? -1 : 1);
					else if (r < fifth)
						walk = next + 4 <= R ? next + 4 : (next - 3 >= 0 ? next - 3 : next + 1);
					if (walk > R)
						walk = R;
					if (walk < 0)
						walk = 0;
				}
				s.degree = static_cast<int8_t>(walk);
				held = b == 0 ? 2 : 0;
				aw = 0.3f;
				sw = 0.25f;
				break;
			}
			case GS_DISCO:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.88f));
				if (b >= 2)
					s.octave = 1;  // the octave on the off-beat
				aw = b == 2 ? 0.9f : 0.3f;
				sw = 0.15f;
				break;
			case GS_DNB:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, q == 0 ? 0.8f : 0.5f));
				held = 1 + static_cast<int>(std::lround((1.f - D) * 2.f + u(pl, 13) * 2.f));
				aw = 0.4f;
				sw = 0.6f;
				break;
			case GS_GARAGE:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.55f));
				if (R > 0 && u(pl, 12) < 0.2f * clampf(R / 4.f, 0.f, 1.f))
					s.octave = 1;
				aw = b != 0 ? 0.8f : 0.5f;
				sw = 0.35f;
				break;
			// (second lot)
			case GS_PSYFULL:
				// The root rolling; the last beat of the bar turns on the fifth and the octave.
				s.degree = static_cast<int8_t>(q >= 12 ? degreeAt(i, 10, 0.35f) : degreeAt(i, 10, 0.9f));
				if (R > 0 && q >= 8 && u(pl, 12) < 0.22f)
					s.octave = 1;
				aw = sinceKick(i) == 2 ? 0.9f : 0.4f;
				sw = 0.15f;
				break;
			case GS_DARKPSY:
				// Low steps around the root (the second, the third), bursts of thirty-seconds.
				s.degree = static_cast<int8_t>(u(pl, 10) < 0.7f ? barRoot(i) : barRoot(i) + 1 + static_cast<int>(u(pl, 11) * 2.f));
				if (u(pl, 16) < 0.08f + 0.12f * D)
					s.ratchet = 2;
				aw = b == 3 ? 0.8f : 0.4f;
				sw = 0.1f;
				break;
			case GS_MINIMAL:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.85f));
				if (R > 0 && u(pl, 12) < 0.12f)
					s.octave = 1;
				aw = 0.5f;
				sw = 0.3f;
				break;
			case GS_DUBSTEP:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, q == 0 ? 0.85f : 0.5f));
				if (u(pl, 15) < 0.6f)
					held = 2 + static_cast<int>(u(pl, 13) * 5.f);
				else if (u(pl, 16) < 0.5f)
					s.ratchet = 3;  // a triplet burst
				aw = 0.5f;
				sw = 0.7f;
				break;
			case GS_REGGAE:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.45f));
				held = u(pl, 13) < 0.35f ? 1 : 0;
				aw = b == 0 ? 0.7f : 0.3f;
				sw = 0.25f;
				break;
			case GS_SYNTH: {
				// (lot2012 styles3) the line of the seed over the eighths (the root alone before)
				const int line = static_cast<int>(u(-50, 90) * genwide::kSynthNotes) % genwide::kSynthNotes;
				// its last beat from another line half of the time (the turn)
				const int turn = q >= 12 && u(-53, 92) < 0.5f ? static_cast<int>(u(-54, 93) * genwide::kSynthNotes) % genwide::kSynthNotes : line;
				const int what = genwide::kSynthLine[turn][q / 2], r0 = barRoot(i);
				const int d = what == 2 ? r0 + 2 : what == 3 ? r0 + 4 : what == 4 ? degreeAt(i, 10, 0.4f) : r0;
				s.degree = static_cast<int8_t>(d <= R ? d : r0);
				s.octave = what == 1 && R > 0 ? 1 : 0;
				aw = b == 0 ? 0.7f : 0.3f;
				sw = 0.1f;
				break;
			}
			case GS_HOUSE:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.5f));
				if (R > 0 && u(pl, 12) < (b >= 2 ? 0.3f : 0.1f) * clampf(R / 4.f, 0.f, 1.f))
					s.octave = 1;
				aw = b != 0 ? 0.8f : 0.4f;
				sw = 0.3f;
				break;
			case GS_BREAKS:
				s.degree = static_cast<int8_t>(degreeAt(i, 10, q == 0 ? 0.8f : 0.5f));
				if (u(pl, 13) < 0.3f)
					held = 1 + static_cast<int>(u(pl, 15) * 2.f);
				if (R > 0 && u(pl, 12) < 0.12f)
					s.octave = 1;
				aw = b != 0 ? 0.7f : 0.5f;
				sw = 0.4f;
				break;
			case GS_AMAPIANO: case GS_AFROHOUSE: case GS_GQOM: case GS_BOUNCE:  // (SONS4) the fourth page, from its table
			case GS_UKFUNKY: case GS_BAILE: case GS_JERSEY: case GS_KWAITO:
			SPORE_GENSTYLES5_CASES  // (reana3) the fifth page too
			SPORE_GENSTYLES7_CASES  // (lot 0812D mental)
			SPORE_GENSTYLES8_CASES  // (lot 2012 sbasses) the melodic leads: their notes again in 2c
			SPORE_GENSTYLES6_CASES {  // (v2-spore) and the lead styles
				const genfig4::Style4& st = style4(style);
				s.degree = static_cast<int8_t>(degreeAt(i, 10, q == 0 ? std::max(st.rootBias, 0.8f) : st.rootBias));
				if (R > 0 && (!st.octOffbeat || b == 2) && u(pl, 12) < st.octave * clampf(R / 4.f, 0.f, 1.f))
					s.octave = 1;
				if (st.heldMax > 0 && u(pl, 13) < st.holdChance)
					held = 1 + static_cast<int>(u(pl, 15) * static_cast<float>(st.heldMax));
				else if (b % 2 == 1 && u(pl, 14) < st.ghost)
					s.vel = 40;
				else if (u(pl, 16) < st.ratchet * (0.5f + D))
					s.ratchet = 2;
				aw = b == 0 ? st.awOn : st.awOff;
				sw = st.sw;
				break;
			}
			default:  // GS_TRAP
				s.degree = static_cast<int8_t>(degreeAt(i, 10, 0.6f));
				if (R > 0 && u(pl, 12) < 0.2f * clampf(R / 4.f, 0.f, 1.f))
					s.octave = 1;
				if (u(pl, 15) < 0.7f)
					held = kSteps;  // the 808 holds to the next note
				else if (u(pl, 16) < 0.25f + 0.3f * D)
					s.ratchet = static_cast<uint8_t>(u(pl, 17) < 0.5f ? 2 : 3);  // 32nds, triplets
				break;
		}
		s.degree = static_cast<int8_t>(clampi(s.degree, 0, R));
		// An accent on the kick piles two transients: only when the line plays WITH it.
		if (kick(i) && kickMode != GK_WITH)
			aw *= 0.3f;
		accentW[i] = aw;
		slideW[i] = sw;
	}
	// 2c. (lot 2012 sbasses, ANALYSE_FINALE3 FICHE_synthes § 2) THE MELODIC LEADS
	// sing: each bar starts on a note of the bar's chord (root, third, fifth,
	// octave), then the line moves by steps and thirds (a leap now and then), its
	// way turning at the ends of RANGE and by the seed, and lands on a chord's
	// note on the beats (chordPull); on a seed, broken chords instead (arp:
	// TRANCE, CLASSIC); the octave on the off-beat eighths (HOUSE, FUNK), ghost
	// notes (FUNK), the half step into the next note (JAZZ, FUNK), the swung
	// "and" (JAZZ). The last note of a phrase (of the line) resolves to the
	// root, the third or the fifth and holds (CLASSIC: the root, the cadence).
	// The dice by place: the bars of a phrase sing the same idea, its answer another.
	if (isMeloLead(style)) {
		const genfig8::Melo& m = genfig8::kMelo[style - GS_L_TRANCE];
		const bool arp = u(-40, 80) < m.arp;
		int mel = -1, dir = 1, lastBar = -1;
		auto chordNote = [&](int d, int r0) {
			const int rel = ((d - r0) % 7 + 7) % 7;
			return rel == 0 || rel == 2 || rel == 4;
		};
		auto fold = [&](int d) {
			if (d > R) {
				d = std::max(0, 2 * R - d);
				dir = -1;
			}
			if (d < 0) {
				d = std::min(R, -d);
				dir = 1;
			}
			return d;
		};
		int lastNote = -1;
		for (int i = 0; i < L; i++)
			if (p.step[i].kind == ST_NOTE)
				lastNote = i;
		for (int i = 0; i < L; i++) {
			Step& s = p.step[i];
			if (s.kind != ST_NOTE)
				continue;
			const int pl = place(i), b = i % 4, r0 = barRoot(i), bar = i / 16;
			s.octave = 0;
			s.ratchet = 1;
			s.vel = 100;
			int d;
			if (bar != lastBar && (pl != i || L <= cell || i < cell)) {
				// a bar's start: a note of its chord
				static const int kStart[4] = {0, 2, 4, 7};
				d = r0 + kStart[static_cast<int>(u(pl, 30) * 4.f) % 4];
				while (d > R && d > r0)
					d -= 2;
				dir = u(pl, 31) < 0.5f ? 1 : -1;
			}
			else if (arp) {
				// broken chords: the next note of the chord that way
				d = mel + dir;
				while (!chordNote(d, r0) && d >= 0 && d <= R)
					d += dir;
				if (d > R || d < 0) {
					dir = -dir;
					d = mel + dir;
					while (!chordNote(d, r0) && d >= 0 && d <= R)
						d += dir;
				}
			}
			else {
				if (u(pl, 32) < 0.3f)
					dir = -dir;
				const float r = u(pl, 33);
				d = mel + dir * (r < m.stepP ? 1 : r < m.stepP + m.thirdP ? 2 : (u(pl, 34) < 0.5f ? 3 : 4));
				if (b == 0 && !chordNote(d, r0) && u(pl, 35) < m.chordPull)
					d += chordNote(d + dir, r0) ? dir : -dir;
			}
			d = fold(d);
			lastBar = bar;
			// the end of a phrase: resolved and held
			const bool phraseEnd = i == lastNote || (L > cell && (i / cell) % phraseCells == phraseCells - 1 && [&] {
				for (int j = i + 1; j < L && j / cell == i / cell; j++)
					if (p.step[j].kind == ST_NOTE)
						return false;
				return true;
			}());
			if (phraseEnd) {
				int best = r0, bestDist = 99;
				for (int t = r0; t <= R; t++)
					if (chordNote(t, r0) && std::abs(t - d) < bestDist && (style != GS_L_CLASSIC || (t - r0) % 7 == 0))
						best = t, bestDist = std::abs(t - d);
				d = best;
				for (int j = i + 1; j < L && j <= i + m.endHold && p.step[j].kind == ST_REST; j++)
					p.step[j].kind = ST_TIE;
			}
			s.degree = static_cast<int8_t>(clampi(d, 0, R));
			mel = s.degree;
			if (R > 0 && b == 2 && u(pl, 36) < m.octave)
				s.octave = 1;
			if (b % 2 == 1 && u(pl, 37) < m.ghost) {
				s.vel = 40;
				s.gate = 30;
			}
			if (m.swing > 0 && b == 2)
				s.micro = static_cast<int8_t>(m.swing);
		}
		// the half step into the next note (a weak place, the next a step or two away)
		if (m.chroma > 0.f)
			for (int i = 0; i < L; i++) {
				Step& s = p.step[i];
				if (s.kind != ST_NOTE || i % 4 == 0 || u(place(i), 38) >= m.chroma)
					continue;
				int j = i + 1;
				while (j < L && j <= i + 4 && p.step[j].kind != ST_NOTE)
					j++;
				if (j >= L || p.step[j].kind != ST_NOTE || p.step[j].octave != s.octave || std::abs(p.step[j].degree - s.degree) > 2 || p.step[j].degree == s.degree)
					continue;
				s.semi = static_cast<int8_t>(p.step[j].degree > s.degree ? -1 : 1);
				s.degree = p.step[j].degree;
			}
	}
	// 2b. (lot 0812C) SPORE's own basses (they were RACINE's figures, copied):
	// the long hollow rolling line. The psy rolls: the three sixteenths between
	// two kicks held as one long note now and then, else the last one up an
	// octave (hollow); the others: a note held over the rests after it (legato).
	if (!isLeadStyle(style) && !walkStyle) {
		const bool roll = style == GS_ROLLING || style == GS_GALLOP || style == GS_RUMBLE || style == GS_PSYFULL || style == GS_DARKPSY
		                  || style == GS_HITECH || style == GS_GOA;
		for (int i = 0; i < L; i++) {
			if (p.step[i].kind != ST_NOTE)
				continue;
			const int pl = place(i);
			if (roll) {
				if (i + 2 < L && p.step[i + 1].kind == ST_NOTE && p.step[i + 2].kind == ST_NOTE && !kick(i + 1) && !kick(i + 2)) {
					if (u(pl, 60) < 0.45f) {
						for (int k = 1; k <= 2; k++) {
							p.step[i + k] = Step();
							p.step[i + k].kind = ST_TIE;
						}
					}
					else if (R > 0 && u(pl, 61) < 0.3f)
						p.step[i + 2].octave = 1;
					i += 2;
				}
				continue;
			}
			for (int j = i + 1; j < L && j <= i + 2 && p.step[j].kind == ST_REST && !(kickMode == GK_AVOID && kick(j)); j++) {
				if (u(pl, 62 + (j - i)) >= 0.55f)
					break;
				p.step[j].kind = ST_TIE;
			}
		}
	}
	// 2d. (lot2012 styles3) THE JAZZ WALK of WALKING: RACINE's (its Generator.hpp 2b says
	// how it walks: the chord's notes, the approaches, the triplet skips, the dead notes,
	// the 2-feel), on SPORE's dice. Before: one rhythm, 18 % of the lines different.
	if (walkStyle) {
		const bool eswing = false;
		const int8_t swingMicro = 6;  // twenty-fourths of a step: the "and" late
		const int twoFeelBars = !eswing && L >= 32 && u(-30, 70) < 0.35f ? (L >= 64 ? 2 : 1) : 0;
		auto wd = [&](int i, int use) { return u(i + 1000, use); };  // each beat its own dice (a walk does not repeat)
		auto fold = [&](int d) {
			if (d > R)
				d = std::max(0, 2 * R - d);
			if (d < 0)
				d = std::min(R, -d);
			return d;
		};
		auto put = [&](int i, int deg, int oct, int semi, int vel, int gate, int micro, float aw, float sw) {
			if (i >= L)
				return;
			Step& s = p.step[i];
			s = Step();
			s.kind = ST_NOTE;
			s.degree = static_cast<int8_t>(clampi(deg, 0, R));
			s.octave = static_cast<int8_t>(oct);
			s.semi = static_cast<int8_t>(semi);
			s.vel = static_cast<uint8_t>(vel);
			s.gate = static_cast<uint8_t>(gate);
			s.micro = static_cast<int8_t>(micro);
			accentW[i] = aw;
			slideW[i] = sw;
		};
		const int beats = (L + 3) / 4;
		int beatDeg[kSteps / 4] = {};
		int8_t beatSemi[kSteps / 4] = {};
		int prev = barRoot(0);
		for (int k = 0; k < beats; k++) {
			const int t = 4 * k, kb = (t % 16) / 4, r0 = barRoot(t);
			int d;
			if (kb == 0)
				d = r0 + (t > 0 && wd(t, 71) < 0.12f && r0 + 2 <= R ? 2 : 0);
			else if (kb == 3) {
				const int next = barRoot(t + 4 < L ? t + 4 : 0);
				const bool own = t + 4 >= L;  // the loop's end leads into its own start
				const float r = wd(t, 72), half = own ? 0.6f : 0.4f, step = own ? 0.8f : 0.7f, fifth = own ? 0.95f : 0.9f;
				if (r < half) {
					d = next;
					beatSemi[k] = static_cast<int8_t>(wd(t, 73) < 0.5f ? -1 : 1);
				}
				else if (r < step)
					d = next + (next >= R || (next > 0 && wd(t, 73) < 0.5f) ? -1 : 1);
				else if (r < fifth)
					d = next + 4 <= R ? next + 4 : (next - 3 >= 0 ? next - 3 : next + 1);
				else
					d = prev + (wd(t, 73) < 0.5f ? 1 : -1);
			}
			else {
				const float r = wd(t, 74);
				if (r < 0.45f)
					d = prev + (wd(t, 75) < 0.5f ? 1 : -1);
				else if (r < 0.7f)
					d = prev + (wd(t, 75) < 0.5f ? 2 : -2);
				else {
					static const int kTone[4] = {0, 2, 4, 7};
					d = r0 + kTone[static_cast<int>(wd(t, 76) * 4.f) % 4];
				}
				if (d == prev)
					d = prev + (prev < R ? 1 : -1);  // a walk moves
			}
			beatDeg[k] = fold(d);
			prev = beatDeg[k];
		}
		// Beat two leads into beat three now and then (a half step, else a step).
		for (int k = 0; k + 1 < beats; k++) {
			if ((4 * k) % 16 != 4 || wd(4 * k, 77) >= 0.3f)
				continue;
			const int target = beatDeg[k + 1];
			const bool below = beatDeg[k > 0 ? k - 1 : 0] <= target;
			if (wd(4 * k, 78) < 0.6f) {
				beatDeg[k] = target;
				beatSemi[k] = static_cast<int8_t>(below ? -1 : 1);
			}
			else
				beatDeg[k] = fold(target + (below ? -1 : 1));
		}
		// The rhythm.
		for (int k = 0; k < beats; k++) {
			const int t = 4 * k, kb = (t % 16) / 4;
			const bool two = t / 16 < twoFeelBars;
			const int nd = beatDeg[(k + 1) % beats];
			if (two && (kb == 1 || (kb == 3 && wd(t, 79) >= 0.4f)))
				continue;
			int at = t;
			int8_t micro = 0;
			if (kickMode == GK_AVOID && kick(t)) {
				at = t + 2;  // off the kick: on the swung "and"
				micro = swingMicro;
			}
			put(at, beatDeg[k], 0, beatSemi[k], 100, 0, micro, kb == 1 || kb == 3 ? 0.35f : 0.25f, beatSemi[k] ? 0.4f : 0.2f);
			int tieTo = two ? t + 7 : t + 2;
			if (eswing) {
				// the swung "and", the octave up now and then (the bounce), short
				if (wd(t, 84) < 0.3f + 0.5f * D)
					put(t + 2, beatDeg[k], R > 0 && wd(t, 85) < 0.6f ? 1 : 0, 0, 85, 0, swingMicro, 0.3f, 0.1f);
				for (int j = t + 1; j < t + 4; j++)
					if (j < L && kick(j) && p.step[j].kind != ST_NOTE)
						put(j, beatDeg[k], 0, 0, 95, 0, 0, 0.4f, 0.1f);
				tieTo = t + 1;
			}
			else if (!two && at == t) {
				const float r = wd(t, 80), skip = 0.08f + 0.22f * D, ghost = 0.1f + 0.2f * D;
				if (r < skip) {
					// the triplet skip: the last third of the beat (step 3, 8/24 early)
					if (wd(t, 81) < 0.5f)
						put(t + 3, nd, 0, wd(t, 82) < 0.5f ? -1 : 1, 80, 0, -8, 0.1f, 0.5f);  // a half step into the next beat
					else
						put(t + 3, beatDeg[k], R > 0 ? 1 : 0, 0, 75, 0, -8, 0.1f, 0.2f);  // the octave
					if (D > 0.6f && wd(t, 83) < 0.35f) {
						put(t + 1, beatDeg[k], 0, 0, 70, 0, 8, 0.f, 0.1f);  // the whole triplet
						tieTo = t;
					}
				}
				else if (r < skip + ghost) {
					put(t + 2, beatDeg[k], 0, 0, 28, 25, swingMicro, 0.f, 0.f);  // the dead note
					tieTo = t + 1;
				}
			}
			for (int j = at + 1; j <= tieTo && j < L && p.step[j].kind == ST_REST; j++)
				p.step[j].kind = ST_TIE;
		}
	}
	// AVOID: a long note does not hold over a kick either.
	if (kickMode == GK_AVOID)
		for (int i = 0; i < L; i++)
			if (kick(i) && p.step[i].kind == ST_TIE)
				p.step[i].kind = ST_REST;
	// 3. The approach: the note just before a root on the bar line comes to it
	// from the fifth or from a step above (ROLLING and TECHNO keep their root).
	if (R > 0 && L > 1 && style != GS_ROLLING && style != GS_TECHNO && style != GS_GALLOP && style != GS_RUMBLE && style != GS_WALKING
	    && style != GS_DISCO && style != GS_PSYFULL && style != GS_DARKPSY && style != GS_SYNTH
	    && !(isStyle4(style) && !style4(style).approach))
		for (int i = 0; i < L; i++) {
			int j = (i + 1) % L;
			Step& s = p.step[i];
			if (s.kind != ST_NOTE || j % 16 != 0 || p.step[j].kind != ST_NOTE || p.step[j].octave != 0 || i == j)
				continue;
			if (u(place(i), 20) >= 0.55f)
				continue;
			int target = p.step[j].degree;
			int from = u(place(i), 21) < 0.6f && target + 4 <= R ? target + 4 : target + 1;
			if (from <= R) {
				s.degree = static_cast<int8_t>(from);
				s.octave = 0;
			}
		}
	// 4. Accents and slides, once the pitches are known: a slide into a note of
	// another pitch is the 303's sound (into the same one rarely); a slide
	// needs a note after it.
	for (int i = 0; i < L; i++) {
		Step& s = p.step[i];
		if (s.kind != ST_NOTE)
			continue;
		int pl = place(i);
		s.accent = u(pl, 3) < A * accentW[i] ? 1 : 0;
		const Step& n = p.step[(i + 1) % L];
		bool moves = n.kind == ST_NOTE && (n.degree != s.degree || n.octave != s.octave);
		float k = moves ? 1.3f : n.kind == ST_TIE ? 0.8f : 0.5f;
		s.slide = n.kind != ST_REST && u(pl, 4) < S * slideW[i] * k ? 1 : 0;
	}
	// SWING: the off-beat sixteenths late, up to a third of a step.
	int late = static_cast<int>(std::lround(g.swing / 100.f * 8.f));
	if (late > 0)
		for (int i = 1; i < L; i += 2)
			if (p.step[i].kind == ST_NOTE && p.step[i].micro == 0)  // (lot 2012 sbasses) a micro written keeps it
				p.step[i].micro = static_cast<int8_t>(late);
	if (scale && scale->size != 7)
		for (int i = 0; i < L; i++)
			if (p.step[i].kind == ST_NOTE)
				p.step[i].degree = static_cast<int8_t>(genFrameDegree(*scale, p.step[i].degree));
	out = p;
}

}  // namespace spore
