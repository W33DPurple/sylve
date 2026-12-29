#pragma once
// CHANT: how GEN writes a melody (2026-12-25, chant2). Pure C++17, fixed arrays, nothing allocated, deterministic: the
// same key, chords, style, seed, settings and phrase kept give the same phrase.
//   - THE HOOK: a rhythm of the recipe (whole figures, kCells and kRecipes, not a die a step) and a shape of notes drawn
//     together; it comes back with its notes, its accents and its slides, moved as a block onto the chord of the moment;
//   - THE FORM is told in statements of that hook: A it, a the same start and another end, S moved, F its head twice,
//     B a contrast made FROM it (cut, late, upside down, stretched, lifted), T the turn of a riff, C the close of a song;
//   - DRAFTS: kDrafts phrases are written and measured (TuneStats) against what the style is after (Taste: a song and
//     a psy roll are not judged alike), one of the best is drawn; one that fails (failsOf: no hook, a line that wanders,
//     a hole, an end in the air) is never kept while another can be written (kDraftsMost).
// + STYLE 3/5 GEN (GenSet, as ATELIER's): seven settings chosen before GEN; 4/5 KEEP: what stays through it.
// Without a chord heard the phrase stays on the mode (tonicPlan): the counter-melody and the derived bass sit on the
// tonic then, a progression only the melody follows left them behind.
// The writer of before (writeMelody, ChantWrite.hpp) is the reference of the bench (tests/moteurs/chant2.cpp).
// Sources (the forms, the rhythms, what a tune does after a leap): ref/chant/SOURCES.md. (est.) = by hand.
#include "ChantWrite.hpp"

#include <cstdio>

namespace chant {

// --- + STYLE GEN and KEEP: chosen before GEN, heard at the next one ----------------------------------
enum GenKnob { GK_HOOK, GK_REPEAT, GK_MOTION, GK_RANGE, GK_SPACE, GK_TENSION, GK_GROOVE, kGenKnobs };
enum GenKeep { GKP_HOOK, GKP_FORM, GKP_ENDING, kGenKeeps };
constexpr const char* kGenKnobNames[kGenKnobs] = {"Hook", "Repeat", "Motion", "Range", "Space", "Tension", "Groove"};
constexpr const char* kGenKeepNames[kGenKeeps] = {"HOOK", "FORM", "ENDING"};

struct GenSet {
	int8_t k[kGenKnobs] = {};  // -100..100, 0 = the style as it is
	uint8_t keep = 0;          // a bit a part (GenKeep)
	bool keeps(int part) const { return ((keep >> part) & 1) != 0; }
	float x(int i) const { return static_cast<float>(k[i]) * 0.01f; }
	bool operator==(const GenSet& o) const { return std::memcmp(k, o.k, sizeof(k)) == 0 && keep == o.keep; }
	void set(int i, int v) {
		if (i >= 0 && i < kGenKnobs)
			k[i] = static_cast<int8_t>(v < -100 ? -100 : (v > 100 ? 100 : v));
	}
	/// An encoder: 5 % a detent (`fine` 1 %), a stop on normal when it is crossed (as ATELIER's).
	void turn(int i, int delta, bool fine) {
		if (i < 0 || i >= kGenKnobs)
			return;
		const int was = k[i];
		int v = was + delta * (fine ? 1 : 5);
		if ((was < 0 && v > 0) || (was > 0 && v < 0))
			v = 0;
		set(i, v);
	}
	void setKeep(int part, bool on) {
		if (part >= 0 && part < kGenKeeps)
			keep = static_cast<uint8_t>(on ? keep | (1u << part) : keep & ~(1u << part));
	}
	/// "0,0,0,0,0,0,0,0": the seven, then KEEP's bits.
	void write(char* out, size_t n) const { std::snprintf(out, n, "%d,%d,%d,%d,%d,%d,%d,%d", k[0], k[1], k[2], k[3], k[4], k[5], k[6], keep); }
	/// Absent or broken: all normal, nothing kept.
	void read(const char* t) {
		*this = GenSet();
		int v[kGenKnobs + 1];
		if (!t || std::sscanf(t, "%d,%d,%d,%d,%d,%d,%d,%d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]) != kGenKnobs + 1)
			return;
		for (int i = 0; i < kGenKnobs; i++)
			set(i, v[i]);
		keep = static_cast<uint8_t>(v[kGenKnobs] & ((1 << kGenKeeps) - 1));
	}
};
/// Eight characters at most: "normal", "short 40", "leaps100".
inline void genKnobText(int i, int x, char* out, size_t n) {
	static const char* const kLow[kGenKnobs] = {"short", "new", "steps", "small", "full", "calm", "strt"};
	static const char* const kHigh[kGenKnobs] = {"long", "same", "leaps", "wide", "airy", "tense", "sync"};
	if (i < 0 || i >= kGenKnobs || x == 0)
		std::snprintf(out, n, "normal");
	else
		std::snprintf(out, n, "%s%s%d", x < 0 ? kLow[i] : kHigh[i], x > -100 && x < 100 ? " " : "", x < 0 ? -x : x);
}

namespace tune {

constexpr int kDrafts = 24, kDraftsMost = 56;

// --- the rhythms ----------------------------------------------------------------------------
// A figure is written a beat = four characters (AFRO's twelve-eight: three), x = a note. On another grid each beat is
// read in its own steps (unitOn). 3-3-2 (the tresillo, E(3,8)), its 3-3-3-3-2-2 and the twelve-eight bell are
// documented; the others are plain figures of the genre (est.), of no tune in particular.
enum Fam : uint8_t { FM_SONG, FM_SLOW, FM_DOWN, FM_ROLL, FM_ACID, FM_TECHNO, FM_TEK, FM_STAB, FM_FOREST, FM_HOUSE, FM_HIP, FM_FUNK, FM_JAZZ, FM_CLASSIC,
	                 FM_SWING, FM_DNB, FM_LATIN, FM_AFRO, FM_ORIENT, FM_ARP, FM_FREE, Fams };
constexpr int kFamCells = 9;
// clang-format off
constexpr const char* kCells[Fams][kFamCells] = {
	/* SONG */ {"x..x..x.x.......", "x.x.x.x.x.......", "x...x.x.x.......", "x.x.x..x..x.....", "..x.x.x.x.......", "x.....x.x...x...", "x..x..x...x.x...", "x.xx..x.x.......", "..x...x.x.x....."},
	/* SLOW */ {"x...........x...", "x.......x.......", "x.....x.x.......", "x...x.......x...", "x.........x.x...", "....x...x.......", "x...x.x.........", "x.....x.....x...", "x...x...x......."},
	/* DOWN */ {"x.....x.x.......", "x..x......x.....", "x...x..x........", "..x...x.x.......", "x.x....x..x.....", "x.....x...x.....", "x..x..x.........", "x.......x.x.x...", nullptr},
	/* ROLL */ {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr},  // kRoll's figures
	/* ACID */ {"xx.x..xxx.x..xx.", "x..xx.x.x..x.xx.", "x.x..xx.x.xx..x.", "x.xxx..xx.x.xx.x", "x..x..xxx..x..x.", "xx..xx.x.x.xx.x.", "x.xx.xx.", "x.x.xx.x", "xxx.x.xxx.xxx.x."},
	/* TECHNO */ {"x..x..x.", "..x..x..", "x..x....", "x.....x.", "..x...x.", "x..x..x..x..x...", "...x..x...x..x..", "x.x..x..", "x..x..x...x..x.."},
	/* TEK */ {"..x...x.", "..xx..xx", "x.xx..x.", ".xx..xx.", "..x...xx", "x..xx..x", "x.x.xx..x.x..xx.", "x..x..x.", ".xx.x.x..xx.x.xx"},
	/* STAB */ {"x..x..x.", "x...x.xx", "x.x.x..x", "x..xx.x.", "x.x..x.x........", "x.x.x...x.x.x.x.", "x..x..x..x..x.x.", "xx..x.x.", nullptr},
	/* FOREST */ {"x.xx....x..x....", "xx.x..x.", "..xxx...x.x.....", "x..xxx..", ".xx..x..", "xxx...x.", "x.xx......xx.x..", "xx..x....x.x....", "x..x..xx..x....."},
	/* HOUSE */ {"x..x....", "x..x..x.........", "..x..x..x.......", "x..x...x..x.....", "...x..x..x..x...", "x.....x...x..x..", "x..x..x..x..x...", "..x..x....x..x..", nullptr},
	/* HIP */ {"x..x.x..x.......", "..x.x..x..x.....", "x.x..x....x.x...", "x...x..x.x......", "x..x..x...xx....", "x.xx...x..x.....", "x.....xx.x......", "x..x....x.x.x...", nullptr},
	/* FUNK */ {"x..x..x..x..x...", "x.xx..x...x.xx..", "x..x.x...xx.x...", "x...x.xx..x..x..", "xx.x..x....x.x..", "x.x..x.x..x.....", "x..x..x...x.x...", "x.xx.xx.x.x..x..", nullptr},
	/* JAZZ */ {"x.x.x.x.x.x.x...", "..x.x.x.x.x.x.x.", "x...x.x.x.x.x...", "x.x.x.x.x.....x.", "..x.x.x.x...x.x.", "x...x...x.......", "x.......x...x...", "x...x.x...x.x...", "..x...x.x.x....."},
	/* CLASSIC */ {"x...x.x.x...x...", "x.....x.x...x...", "x...x...x.......", "x.x.x.x.x...x...", "x...x...x.x.x.x.", "x.....x.x.......", "x.x.x.x.x.x.x.x.", "x.......x.x.x...", nullptr},
	/* SWING */ {"x.x...x.", "x...x.x.x...x...", "..x.x.x...x.....", "x.x.x.....x.x...", "..x...x.x.......", "x.x...x.x.x.....", "x...x.x...x.x...", nullptr, nullptr},
	/* DNB */ {"x..x..x.....x...", "x.....x..x......", "..x..x....x..x..", "x..x......x.x...", "x..x..x...x.....", "x.x..x..x..x....", "x..x.x......x.x.", nullptr, nullptr},
	/* LATIN */ {"x.xx.xx..xx.xx.x", "x.x..xx.xx.x.xx.", "..xx.xx.xx.x.x.x", "x.xx.x.xx.x.xx.x", "x...x.x.x.......", "x.....x.x...x...", "x..x..x...x.x...", nullptr, nullptr},
	/* AFRO */ {"x.x.xx.x.x.x", "xx.x.xxx.x.x", "x.xxx.x.xx..", "xxx.x.x.x.x.", "x..x.xx.x.x.", "x.xx.x.xx.x.", "x.x..xx.x...", nullptr, nullptr},
	/* ORIENT */ {"x..xx.x.x.......", "x.x.xxx.x.......", "x...x.xxx.......", "x.xxx.x.x...x...", "x.xxx.x.x.xxx...", "x.....x.x.x.....", "x.....xxx.......", "x..x..xxx.x.....", nullptr},
	/* ARP */ {"x.x.x.x.", "xxxxxxxx", "x.xxx.xx", "xxx.xxx.", "x..x..x..x..x.x.", "x.xxx.x.x.xxx.x.", nullptr, nullptr, nullptr},
	/* FREE */ {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr},  // any other's
};

// --- what a style is after -------------------------------------------------------------------
struct Taste {
	uint8_t fam;
	bool song;         // a song (a peak, a breath, a close) or a riff (it turns)
	float repeat;      // the hook comes back untouched
	float motion;      // leaps welcome
	float space;       // the share of silence
	float tension;     // notes on the beat out of the chord
	float groove;      // the share of notes off the beat
	float contrast;    // how far B goes from A
	uint8_t sing, pedal, run, riff, arp;  // how the notes are drawn (weights)
	float relaunch;    // a song's end picks the first note up again
	const char* forms;
	const char* const* cells = nullptr;  // the recipe's own rhythms (five at most), before the family's
};
constexpr Taste kTaste[kStyles] = {
	/* SONG     */ {FM_SONG,    true,  0.65f, 0.40f, 0.25f, 0.10f, 0.45f, 0.45f, 8, 0, 1, 0, 1, 0.35f, "ABAC ASFC AaBC ASBC"},
	/* PSY LEAD */ {FM_ROLL,    false, 0.85f, 0.50f, 0.10f, 0.35f, 0.72f, 0.30f, 0, 6, 2, 0, 1, 0.f,   "AAAT AaAT AAST"},
	/* TECHNO   */ {FM_TECHNO,  false, 0.92f, 0.30f, 0.45f, 0.30f, 0.65f, 0.20f, 0, 1, 0, 7, 0, 0.f,   "AAAT AaAa AAAa"},
	/* ARPEGGIO */ {FM_ARP,     false, 0.80f, 1.00f, 0.10f, 0.00f, 0.72f, 0.30f, 0, 0, 0, 0, 1, 0.f,   "AAAT ABAT AaAT"},
	/* AMBIENT  */ {FM_SLOW,    true,  0.60f, 0.40f, 0.20f, 0.20f, 0.15f, 0.40f, 8, 0, 0, 0, 1, 0.15f, "ABAC ASBC AaBC"},
	/* DEEP     */ {FM_HOUSE,   true,  0.80f, 0.40f, 0.45f, 0.20f, 0.65f, 0.35f, 4, 0, 0, 5, 1, 0.40f, "AaBC AaAC AAaC ABAC"},
	/* LO-FI    */ {FM_HIP,     true,  0.65f, 0.40f, 0.30f, 0.20f, 0.60f, 0.40f, 8, 0, 0, 1, 1, 0.35f, "ABAC AaBC AaAC"},
	/* DOWNTMPO */ {FM_DOWN,    true,  0.65f, 0.40f, 0.30f, 0.20f, 0.50f, 0.45f, 8, 0, 0, 0, 1, 0.30f, "ABAC ASBC AaBC"},
	/* GOA      */ {FM_ROLL,    false, 0.75f, 0.60f, 0.10f, 0.35f, 0.72f, 0.40f, 0, 4, 5, 0, 2, 0.f,   "AAST ABAT AaST"},
	/* ACID     */ {FM_ACID,    false, 0.88f, 0.55f, 0.35f, 0.35f, 0.65f, 0.25f, 0, 1, 0, 8, 0, 0.f,   "AAAT AaAT AAAa"},
	/* TEKNO    */ {FM_TEK,     false, 0.92f, 0.20f, 0.45f, 0.30f, 0.80f, 0.20f, 0, 2, 0, 6, 0, 0.f,   "AAAT AAAa AaAa"},
	/* HRDTECHN */ {FM_TEK,     false, 0.88f, 0.40f, 0.50f, 0.40f, 0.65f, 0.30f, 0, 1, 0, 7, 0, 0.f,   "AAAT ABAT AaAT"},
	/* FULL-ON  */ {FM_ROLL,    false, 0.85f, 0.45f, 0.15f, 0.25f, 0.72f, 0.30f, 0, 7, 1, 0, 2, 0.f,   "AAAT AAST AaAT"},
	/* DARKPSY  */ {FM_ROLL,    false, 0.92f, 0.25f, 0.20f, 0.60f, 0.75f, 0.20f, 0, 8, 0, 3, 0, 0.f,   "AAAT AaAa AAAa"},
	/* HI-TECH  */ {FM_ROLL,    false, 0.80f, 0.50f, 0.15f, 0.40f, 0.85f, 0.35f, 0, 6, 3, 0, 2, 0.f,   "AAAT ABAT AaAT"},
	/* PSYCHILL */ {FM_SLOW,    true,  0.65f, 0.45f, 0.15f, 0.25f, 0.20f, 0.45f, 8, 0, 0, 0, 1, 0.30f, "ABAC ASBC AaBC"},
	/* TRIBE    */ {FM_ACID,    false, 0.88f, 0.50f, 0.35f, 0.30f, 0.65f, 0.25f, 0, 1, 0, 8, 0, 0.f,   "AAAT AaAT ABAT"},
	/* HARDTEK  */ {FM_TEK,     false, 0.92f, 0.30f, 0.50f, 0.30f, 0.75f, 0.25f, 0, 1, 0, 7, 0, 0.f,   "AAAT AaAa ABAT"},
	/* HARDCORE */ {FM_STAB,    false, 0.88f, 0.45f, 0.55f, 0.35f, 0.55f, 0.30f, 0, 0, 0, 1, 0, 0.f,   "AAAT ABAT AaAa"},
	/* FOREST   */ {FM_FOREST,  false, 0.70f, 0.45f, 0.45f, 0.50f, 0.70f, 0.40f, 3, 2, 1, 5, 0, 0.f,   "ABAT AaBT ABAb"},
	/* MENTAL   */ {FM_ACID,    false, 0.70f, 0.55f, 0.35f, 0.35f, 0.65f, 0.35f, 2, 1, 1, 6, 0, 0.f,   "ABAb ABAT AaBT"},
	/* ACIDCORE */ {FM_ACID,    false, 0.90f, 0.55f, 0.25f, 0.35f, 0.70f, 0.25f, 0, 2, 0, 8, 0, 0.f,   "AAAT AaAT AAAa"},
	/* FREE     */ {FM_FREE,    true,  0.35f, 0.70f, 0.25f, 0.40f, 0.60f, 0.80f, 3, 1, 1, 2, 1, 0.30f, "ABSC ABFC ASBC ABAC"},
	/* FUNK     */ {FM_FUNK,    false, 0.80f, 0.40f, 0.45f, 0.20f, 0.65f, 0.30f, 2, 0, 0, 6, 0, 0.f,   "AAAT AaAT ABAb"},
	/* JAZZ     */ {FM_JAZZ,    true,  0.45f, 0.50f, 0.25f, 0.20f, 0.45f, 0.50f, 6, 0, 3, 0, 2, 0.35f, "ASBC ABAC AaBC ASFC"},
	/* CLASSIC  */ {FM_CLASSIC, true,  0.60f, 0.40f, 0.12f, 0.10f, 0.25f, 0.45f, 8, 0, 1, 0, 1, 0.25f, "ABAC ASFC AaBC"},
	/* SWING    */ {FM_SWING,   false, 0.75f, 0.40f, 0.40f, 0.15f, 0.45f, 0.30f, 5, 0, 0, 4, 1, 0.f,   "AAAT AaAT ABAb"},
	/* DNB      */ {FM_DNB,     true,  0.70f, 0.50f, 0.35f, 0.20f, 0.60f, 0.40f, 7, 0, 0, 2, 1, 0.35f, "ABAC AaAC ASBC"},
	/* LATIN    */ {FM_LATIN,   false, 0.85f, 0.70f, 0.40f, 0.05f, 0.65f, 0.25f, 0, 0, 0, 1, 7, 0.f,   "AAAT AaAT ABAb"},
	/* AFRO     */ {FM_AFRO,    false, 0.80f, 0.45f, 0.40f, 0.15f, 0.60f, 0.25f, 2, 0, 1, 5, 1, 0.f,   "AAAT AaAT ABAb"},
	/* ORIENT   */ {FM_ORIENT,  true,  0.65f, 0.25f, 0.20f, 0.20f, 0.45f, 0.40f, 9, 0, 1, 0, 0, 0.30f, "ABAC ASBC AaBC"},
};

// --- the recipes ---------------------------------------------------------------------------------
// The sub-genres of ChantWrite.hpp (subVoice), and for the styles that had none, theirs: each its rhythms (est.),
// its range, its way of drawing notes. The seed draws one; GEN's line names it ("GEN MENTAL SPIN").
struct Recipe {
	uint8_t st;
	const char* name;  // <= 8 characters
	const char* cells[5];
};
constexpr Recipe kRecipes[] = {
	{0, "VERSE", {"x.x.x.x.x.x.....", "..x.x.x.x.x.....", "x.x.xx.xx.......", "x.xx.x.x..x.....", nullptr}},
	{0, "CHORUS", {"x.....x.....x...", "x...x.....x.x...", "x.......x.x.....", "x.....x.x.......", nullptr}},
	{0, "FOLK", {"x..xx...x..xx...", "x..xx.x.x.......", "x...x..xx...x...", "x..xx...x.......", nullptr}},
	{3, "UPDOWN", {"xxxxxxxx", "x.xxx.xx", "xxx.xxx.", nullptr, nullptr}},
	{3, "BROKEN", {"x.x.x.x.", "x.xx.x.x", "x.xxx.x.x.xxx.x.", nullptr, nullptr}},
	{3, "THREES", {"x..x..x..x..x.x.", "x.xx.xx.xx.xx.x.", "x..x..x.", nullptr, nullptr}},
	{4, "DRIFT", {"x...........x...", "x...............x.......x.......", "x.......x.......", nullptr, nullptr}},
	{4, "BELLS", {"x.....x.....x...", "x...x.......x...", "..x...x.x.......", "x.x...x.........", nullptr}},
	{4, "CHORALE", {"x.......x...x...", "x...x...x.......", "x.......x.......", nullptr, nullptr}},
	{11, "STOMP", {"x..x..x.", "x...x..x", "..x...x.", "x..xx...", nullptr}},
	{11, "RAVE", {"x..x..x..x..x.x.", "x.x..x.x..x.x...", "x..x.x..x..x....", nullptr, nullptr}},
	{11, "SIREN", {"x.......x...x...", "x.....x.", "x...x...x...x.x.", nullptr, nullptr}},
	{15, "FLOAT", {"x.....x.x.......", "x.......x.......", "x...x.......x...", "x.........x.x...", nullptr}},
	{15, "DESERT", {"x...x.x.x.......", "x.....x.x.x.....", "x.x.x...x.......", "..x.x.x.x.......", nullptr}},
	{15, "DUB", {"..x...x.........", "..x.....x.x.....", "x.....x.........", "..x.x.......x...", nullptr}},
	{16, "ROUND", {"x.xx.xx.x.xx.x.x", "x.x.xx.xx.x.xx.x", "xx.xx.x.xx.xx.x.", nullptr, nullptr}},
	{16, "CLIMB", {"xxxx..x.xxxx..x.", "x.xxxx..x.xxxx.x", "xxx.xxx.xxx.x.x.", nullptr, nullptr}},
	{16, "DRUMMY", {"..x..xx...x..xx.", "..xx..x...xx.xx.", ".xx..xx..xx.x.x.", nullptr, nullptr}},
	{17, "BOUNCE", {"..x...x.", "..x...xx", "..xx..x.", nullptr, nullptr}},
	{17, "SIREN", {"x...x...x...x...", "x.....x.x.....x.", "x..x....x..x....", nullptr, nullptr}},
	{17, "CHOP", {"x.xx.x..x.xx.x.x", "xx..xx.xxx..x.x.", "x.x.xx..x.x.xxxx", nullptr, nullptr}},
	{18, "STAB", {"x..x..x.", "x...x.x.", "x..x....x.x.....", nullptr, nullptr}},
	{18, "ANTHEM", {"x...x...x..x..x.", "x..x..x...x.x...", "x...x.x.x...x...", nullptr, nullptr}},
	{18, "RATTLE", {"xxxx..x.xxxx....", "x.xxx...x.xxx.x.", "xx..xx..xxxx....", nullptr, nullptr}},
	{19, "TWITCH", {"xx.x......x.xx..", "x.xx....xx......", "..xx.x....xx....", ".xx....x.xx.....", nullptr}},
	{19, "CREEP", {"x..x..x...x.....", "x.....xx..x.....", "x..xx.....x..x..", nullptr, nullptr}},
	{19, "CALL", {"x.xxx...........", "xxx.x.....x.x...", "x..xx.x.........", "..xxx.x...x.....", nullptr}},
	{20, "WALK", {"x.xxx.x.x.xxx.x.", "xxx.xx.xxx.xx.x.", "x.xx.xxxx.xx.x..", nullptr, nullptr}},
	{20, "ASK", {"x.xx.x..xx.x....", "x..xx.xx..x.x...", "xx.x..x.x.......", nullptr, nullptr}},
	{20, "SPIN", {"x..x..x..x..x.x.", "xx.xx.xx.xx.xx.x", "x.xx.xx.xx.xx.x.", nullptr, nullptr}},
	{21, "HAMMER", {"xxxxxxxx", "xxx.xxxx", "x.xxxxxx", nullptr, nullptr}},
	{21, "SLIDER", {"x.xxx.xxx.xxx.xx", "xx.xxx.xx.xxx.xx", "xxx.xx.xxxx.xx.x", nullptr, nullptr}},
	{21, "OCTAVE", {"x.x.xxx.x.x.xxxx", "x.xxx.x.x.xxx.x.", "xx.xx.xxxx.xx.x.", nullptr, nullptr}},
};
// clang-format on
/// (lot 25) The styles that gave back the same rhythm once in three GENs (of 40: 11 in ARPEGGIO, 12 in TEKNO and
/// ACIDCORE, 13 in TECHNO, 15 to 17 in ACID, HRDTECHN, HARDTEK, TRIBE) have more figures, and their psy rolls more orders and runs (law 1; (est.), of no tune).
struct MoreCells {
	uint8_t st;
	const char* cells[4];
};
constexpr int kMoreFigures = 4;
constexpr MoreCells kMoreCells[] = {
	{2, {"x..x.x..", "..x.x..x", "x....x..x..x....", "..x..x....x..x.."}},
	{3, {"xx.xx.x.", "x.x.xx.x", "x..xx.x.x..xx.x.", "xx.x.xx.x.xx.x.x"}},
	{9, {"x.xx.x.xx.x.x.xx", "xx..x.xxx.xx.x..", ".xx.xx.x.xx.x.xx", "x.xxx.x..xx.x.x."}},
	{10, {".x..x.x.", "..x..xx.", "x..x.xx.", ".xx.x..x..x..xx."}},
	{11, {"x.x...x.", "..x.x..x", "x...x.x...x.x...", ".x..x...x..x.x.."}},
	{16, {"x.xx..xx", ".xx.x.x.", "x..xx.x.xx..x.x.", "xx.x..x.x.xx.x.x"}},
	{17, {"x..x...x", "..x..x.x", ".x.x..x.x..x..x.", "x.x..x....x.x.x."}},
	{21, {"xx.xxx.x", "xxxx.xx.", "x.xxx.xxxx.x.xxx", "xxx.xx.xxx.xxxx."}},
};
inline const char* const* moreCells(int st) {
	for (const MoreCells& m : kMoreCells)
		if (m.st == st)
			return m.cells;
	return nullptr;
}
constexpr RollSet kRunMore = {4, 5, {0xF, 0xB, 0x7, 0xD, 0xE}, {4.f, 1.2f, 1.f, 1.f, 1.f}};  // RUN, the long goa runs: 20 GENs of 40 were all sixteenths
constexpr int kRecipesOwn = static_cast<int>(sizeof(kRecipes) / sizeof(kRecipes[0]));
inline const Recipe* ownRecipe(int st, int r) {
	for (int i = 0; i < kRecipesOwn; i++)
		if (kRecipes[i].st == st && r-- == 0)
			return &kRecipes[i];
	return nullptr;
}
inline int recipeCount(int st) {
	if (subCount(st) > 1)
		return subCount(st);
	int n = 0;
	while (ownRecipe(st, n))
		n++;
	return n > 0 ? n : 1;
}

/// Style `st`'s voice (the grid, the range, the articulation) and taste, as recipe `r` has them.
inline void recipe(int st, int r, Voice& v, Taste& t) {
	v = voice(st);
	t = kTaste[st < 0 ? 0 : (st >= kStyles ? kStyles - 1 : st)];
	auto draw = [&](int sing, int pedal, int run, int riff, int arp) {
		t.sing = static_cast<uint8_t>(sing);
		t.pedal = static_cast<uint8_t>(pedal);
		t.run = static_cast<uint8_t>(run);
		t.riff = static_cast<uint8_t>(riff);
		t.arp = static_cast<uint8_t>(arp);
	};
	const Recipe* own = ownRecipe(st, r);
	if (own)
		t.cells = own->cells;
	else
		subVoice(v, st, r);
	if (st == 29 && v.div != 2)
		t.fam = FM_FUNK;  // HIGHLIFE, AFROBEAT: sixteenths
	if (v.loop == 0) {    // CLARINET, BOLERO: a line of their own
		t.song = true;
		draw(8, 0, 0, 1, 1);
		t.forms = "ABAC ASBC";
		t.relaunch = 0.3f;
	}
	else if (v.loop == 1) {  // BLUES, DISCO, PIANO, MINIMAL, DABKE: a riff that comes back
		t.song = false;
		t.repeat = 0.88f;
		t.forms = "AAAT AaAT AAST";
	}
	switch (st * 8 + r) {
		// the sub-genres that draw their notes another way than their style
		case 24 * 8 + 1: t.fam = FM_SONG; t.motion = 0.5f; t.groove = 0.1f; break;                    // BALLAD
		case 24 * 8 + 4: draw(4, 0, 0, 5, 0); t.fam = FM_SWING; break;                                // BLUES
		case 5 * 8 + 1: t.fam = FM_TEK; draw(0, 0, 0, 8, 0); t.motion = 0.8f; break;                  // DISCO
		case 5 * 8 + 2: draw(1, 0, 0, 2, 6); break;                                                   // PIANO
		case 25 * 8 + 0: draw(3, 0, 6, 0, 1); t.groove = 0.5f; break;                                 // BAROQUE
		case 25 * 8 + 2: t.fam = FM_ARP; draw(0, 0, 0, 0, 8); t.groove = 0.5f; break;                 // MINIMAL
		case 27 * 8 + 1: case 27 * 8 + 2: t.song = false; draw(0, 0, 0, 8, 0); t.forms = "AAAT AaAT ABAT"; break;  // JUNGLE, NEURO
		case 28 * 8 + 2: t.fam = FM_CLASSIC; t.groove = 0.3f; break;                                  // BOLERO
		// the styles that had none
		case 0 * 8 + 0: v.ambitus = 7; v.fill = 0.36f; t.motion = 0.2f; t.groove = 0.5f; t.space = 0.3f; break;
		case 0 * 8 + 1: v.ambitus = 11; v.centre = 5; v.fill = 0.2f; t.motion = 0.6f; t.groove = 0.35f; t.space = 0.12f; break;
		case 0 * 8 + 2: v.fill = 0.32f; v.legato = 0.85f; t.motion = 0.3f; t.groove = 0.4f; t.sing = 6; t.arp = 2; break;
		case 3 * 8 + 0: break;
		case 3 * 8 + 1: v.ambitus = 13; v.fill = 0.6f; t.groove = 0.55f; break;
		case 3 * 8 + 2: v.fill = 0.5f; t.groove = 0.65f; break;
		case 4 * 8 + 0: v.fill = 0.10f; v.slide = 0.45f; t.groove = 0.1f; break;
		case 4 * 8 + 1: v.fill = 0.18f; v.ambitus = 11; v.centre = 7; v.legato = 0.7f; t.motion = 0.8f; t.arp = 5; t.space = 0.35f; t.groove = 0.3f; break;
		case 4 * 8 + 2: v.appog = 0.4f; v.ambitus = 6; t.motion = 0.15f; t.arp = 0; t.groove = 0.05f; break;
		case 11 * 8 + 0: v.pitches = 3; v.fill = 0.4f; t.motion = 0.25f; break;
		case 11 * 8 + 1: v.pitches = 4; v.fill = 0.4f; v.ambitus = 9; t.motion = 0.7f; draw(1, 0, 0, 5, 3); break;
		case 11 * 8 + 2: v.pitches = 2; v.fill = 0.26f; v.legato = 0.9f; v.slide = 0.7f; t.space = 0.15f; t.groove = 0.3f; break;
		case 15 * 8 + 0: v.legato = 1.f; break;
		case 15 * 8 + 1: v.fill = 0.25f; v.ambitus = 7; v.orn = 0.35f; t.motion = 0.2f; t.tension = 0.35f; t.groove = 0.35f; break;
		case 15 * 8 + 2: v.legato = 0.45f; v.orn = 0.f; v.slide = 0.f; t.space = 0.55f; t.groove = 0.7f; draw(4, 0, 0, 4, 2); break;
		case 16 * 8 + 0: break;
		case 16 * 8 + 1: draw(1, 0, 6, 2, 0); v.fill = 0.65f; v.pitches = 6; break;
		case 16 * 8 + 2: v.fill = 0.5f; v.pitches = 3; v.legato = 0.35f; t.motion = 0.3f; t.groove = 0.85f; t.space = 0.5f; break;
		case 17 * 8 + 0: v.fill = 0.35f; t.groove = 0.95f; t.space = 0.6f; break;
		case 17 * 8 + 1: v.fill = 0.25f; v.pitches = 2; v.legato = 0.9f; v.slide = 0.7f; t.space = 0.15f; t.groove = 0.25f; break;
		case 17 * 8 + 2: v.fill = 0.65f; v.pitches = 4; break;
		case 18 * 8 + 0: v.fill = 0.4f; break;
		case 18 * 8 + 1: v.fill = 0.36f; v.legato = 0.6f; v.ambitus = 9; v.pitches = 5; t.motion = 0.5f; t.space = 0.4f; t.groove = 0.4f; draw(8, 0, 0, 1, 1); t.forms = "ABAT AaAT ASAT"; break;
		case 18 * 8 + 2: v.fill = 0.55f; v.pitches = 3; t.motion = 0.2f; break;
		case 19 * 8 + 0: v.fill = 0.38f; draw(1, 2, 0, 6, 0); t.space = 0.6f; break;
		case 19 * 8 + 1: v.fill = 0.3f; v.ambitus = 5; v.centre = 0; v.legato = 0.75f; v.slide = 0.35f; t.motion = 0.1f; t.tension = 0.7f; draw(6, 0, 0, 3, 0); break;
		case 19 * 8 + 2: v.fill = 0.3f; v.ambitus = 9; t.motion = 0.6f; t.space = 0.55f; draw(8, 0, 1, 1, 0); t.forms = "ABAb ABAT"; break;
		case 20 * 8 + 0: draw(2, 0, 6, 2, 0); v.pitches = 7; break;
		case 20 * 8 + 1: draw(5, 0, 0, 4, 0); v.fill = 0.5f; t.space = 0.45f; t.forms = "ABAb"; break;
		case 20 * 8 + 2: draw(0, 3, 0, 6, 1); t.repeat = 0.88f; t.forms = "AAAT ABAT"; break;
		case 21 * 8 + 0: t.motion = 0.35f; break;
		case 21 * 8 + 1: v.slide = 0.7f; v.legato = 0.75f; v.fill = 0.75f; break;
		case 21 * 8 + 2: v.octJump = 0.35f; v.fill = 0.7f; t.motion = 0.8f; break;
		default: break;
	}
	meterVoice(v, st);
}

// --- the statements -----------------------------------------------------------------------------
enum NoteFlag : uint8_t { NF_APPOG = 1, NF_FREE = 2 };  // a step above its resolution; kept out of the chord on purpose
struct HNote {
	int16_t at = 0;    // steps from the start of its section
	int16_t deg = 0;
	int16_t src = -1;  // its place in the hook: the same accent, slide, octave each time it comes back
	uint8_t fl = 0;
};
struct Idea {
	static constexpr int kMax = 34;
	HNote n[kMax];
	int c = 0;
	void add(int at, int deg, int src, uint8_t fl = 0) {
		if (c < kMax) {
			n[c].at = static_cast<int16_t>(at);
			n[c].deg = static_cast<int16_t>(deg);
			n[c].src = static_cast<int16_t>(src);
			n[c].fl = fl;
			c++;
		}
	}
	int top() const {
		int m = -1000;
		for (int i = 0; i < c; i++)
			m = n[i].deg > m ? n[i].deg : m;
		return m;
	}
	void cut(int at) {
		while (c > 0 && n[c - 1].at >= at)
			c--;
	}
};
enum Model : uint8_t { MD_SING, MD_PEDAL, MD_RUN, MD_RIFF, MD_ARP };
inline float unit(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

/// Everything a draft reads, worked out once a GEN.
struct Ctx {
	Voice v;
	Taste T;
	GenSet set;
	int st = 0, law = 0;          // the style; (lot 25) how it is drawn: 0 as before, 1 with what lot 25 added
	const Key* k = nullptr;
	const ChordPlan* plan = nullptr;
	const Phrase* was = nullptr;  // KEEP HOOK, ENDING: the phrase they are read from
	char form[4] = {};            // KEEP FORM: its letters (0 = drawn)
	int div = 1, stT = 6, S = 4, B = 4, off = 2, len = 64, sec = 16, bar = 16, lo = 0, hi = 7;
	bool tern = false;
	float dens = 0.5f, var = 0.4f, target = 1.f;
	uint8_t wt[kMaxSteps + 1] = {};  // the weight of a step in the meter
	int unit[34] = {}, nu = 1;       // the beats of a section (its steps), and its end
	bool even = true;                // beats of one length
	int8_t pcs[80] = {};
	int pc(int d) const { return pcs[d < -32 ? 0 : (d > 47 ? 79 : d + 32)]; }
	bool in(uint16_t m, int d) const { return (m >> pc(d)) & 1u; }
	uint16_t chord(int s) const { return plan->at(s / S); }
	int rootPc(int s) const { return plan->beats ? plan->rootAt(s / S) : k->pc(k->root); }
	bool strong(int s) const { return wt[s < 0 ? 0 : (s > kMaxSteps ? kMaxSteps : s)] >= 2; }
	/// The note of the chord at step `s` nearest to `d` (the way `lean` goes first), `d` when none is near.
	int snap(int s, int d, int lean = -1) const {
		const uint16_t m = chord(s);
		for (int r = 0; r <= 3; r++) {
			if (in(m, d + r * lean))
				return d + r * lean;
			if (in(m, d - r * lean))
				return d - r * lean;
		}
		return d;
	}
	/// The root of the chord at `s`, low in the range.
	int root(int s) const {
		const int p = rootPc(s);
		for (int d = lo - 1; d <= lo + 6; d++)
			if (pc(d) == p)
				return d;
		return snap(s, lo + 1);
	}
};
inline void makeCtx(Ctx& c, const Key& k, const ChordPlan& plan, int st, int rec, float variation, float density, const GenSet& set, int div, int lenSteps) {
	recipe(st, rec, c.v, c.T);
	c.set = set;
	c.k = &k;
	c.plan = &plan;
	c.var = unit(variation);
	c.dens = unit(density);
	c.target = c.v.fill * static_cast<float>(write::stepsPerBeat(c.v.div));
	Voice& v = c.v;
	Taste& T = c.T;
	const bool sixteenths = writesSixteenths(v, st, div, lenSteps, c.dens);
	if (sixteenths)
		v.div = 1;
	// The settings of GEN (0 = as the recipe has it)
	T.repeat = unit(T.repeat + 0.45f * set.x(GK_REPEAT));
	T.motion = unit(T.motion + 0.5f * set.x(GK_MOTION));
	T.space = unit(T.space + 0.35f * set.x(GK_SPACE));
	T.tension = unit(T.tension + 0.55f * set.x(GK_TENSION));
	T.groove = unit(T.groove + 0.4f * set.x(GK_GROOVE));
	c.target *= std::exp(-0.8f * set.x(GK_SPACE));
	v.rest = unit(v.rest + 0.6f * set.x(GK_SPACE));
	if (set.k[GK_RANGE]) {
		const int a = static_cast<int>(std::lround(static_cast<float>(v.ambitus) * std::exp(0.65f * set.x(GK_RANGE))));
		v.ambitus = static_cast<uint8_t>(a < 3 ? 3 : (a > 16 ? 16 : a));
	}
	if (set.x(GK_REPEAT) > 0.3f)
		T.forms = T.song ? "AaAC AAaC" : "AAAT AAAa";
	else if (set.x(GK_REPEAT) < -0.3f)
		T.forms = T.song ? "ABSC ABFC ASBC" : "ABST ASBT ABFT";
	if (set.x(GK_HOOK) > 0.3f)  // the hook as long as two sections: AB, then AB again
		T.forms = T.song ? "ABAC" : "ABAb ABAT";
	c.div = div >= 0 && div < kDivisions && !sixteenths ? div : v.div;
	c.S = write::stepsPerBeat(c.div);
	c.stT = kDivTicks[c.div];
	const int bt = core::meter::beatTicks();
	c.B = bt % c.stT == 0 && bt / c.stT >= 1 ? bt / c.stT : c.S;
	c.tern = meterCompound() && c.B % 3 == 0;
	c.off = c.tern ? c.B / 3 : (c.B / 2 > 0 ? c.B / 2 : 1);
	c.len = lenSteps > 0 ? write::shapeSteps(lenSteps) : write::phraseSteps(v);
	c.sec = c.len / 4;
	c.bar = core::meter::ticksPerBar() / c.stT > 0 ? core::meter::ticksPerBar() / c.stT : 1;
	c.lo = v.centre - v.ambitus / 2;
	c.hi = c.lo + v.ambitus;
	for (int s = 0; s <= kMaxSteps; s++)
		c.wt[s] = static_cast<uint8_t>(meterWeight(s * c.stT));
	for (int d = -32; d < 48; d++)
		c.pcs[d + 32] = static_cast<int8_t>(k.pc(k.pitch(d)));
	// The beats of a section; a beat of eight steps (1/32) counts as two, one of the slow grids is a step.
	c.nu = 0;
	c.even = true;
	for (int s = 0; s < c.sec && c.nu < 32; s++) {
		const int since = c.nu ? s - c.unit[c.nu - 1] : 0;
		if (s == 0 || c.wt[s] >= 2 || (c.B == 8 && since == 4))
			c.unit[c.nu++] = s;
	}
	c.unit[c.nu] = c.sec;
	for (int u = 1; u < c.nu; u++)
		c.even = c.even && c.unit[u + 1] - c.unit[u] == c.unit[1] - c.unit[0];
}
/// The four sixteenths `bits` of a beat on a beat of `bl` steps: step `i`.
inline bool unitOn(unsigned bits, int bl, int i) {
	switch (bl) {
		case 1: return bits & 1u;
		case 2: return i == 0 ? bits & 1u : (bits >> 1) != 0;
		case 3: return i == 0 ? bits & 1u : i == 1 ? ((bits >> 1) & 3u) != 0 : (bits >> 3) & 1u;
		case 4: return (bits >> i) & 1u;
		case 6: return i == 0 ? bits & 1u : i == 2 ? (bits >> 1) & 1u : i == 4 ? (bits >> 2) & 1u : i == 5 ? (bits >> 3) & 1u : false;
		default:
			for (int b = 0; b < 4; b++)
				if (((bits >> b) & 1u) && b * bl / 4 == i)
					return true;
			return false;
	}
}
struct Cell {
	uint8_t bits[8] = {};
	int units = 0, notes = 0, off = 0;
};
inline Cell readCell(const char* s, bool three) {
	Cell c;
	const int w = three ? 3 : 4;
	for (int i = 0; s && s[i] && i < 8 * w; i++) {
		if (i % w == 0)
			c.units++;
		if (s[i] == 'x') {
			c.bits[i / w] = static_cast<uint8_t>(c.bits[i / w] | (1u << (three && i % w == 2 ? 3 : i % w)));
			c.notes++;
			c.off += i % w != 0;
		}
	}
	return c;
}

/// The hook: its length, its notes (degrees), how they were drawn.
struct Hook {
	int H = 16;
	Idea i;
	Model model = MD_SING;
	int pedal = 0;
};

inline void hookRhythm(const Ctx& c, Rng& r, bool* on, int& H) {
	int hu = c.nu;
	const bool halves = c.even && c.nu % 2 == 0 && c.nu >= 4;
	const float hx = c.set.x(GK_HOOK);
	if (c.T.fam == FM_ROLL)
		hu = halves && c.nu >= 8 ? c.nu / 2 : c.nu;
	else if (c.T.song)
		hu = c.nu >= 8 && halves && r.chance(0.6f) ? c.nu / 2 : c.nu;
	else if (halves)
		hu = r.chance(0.45f) ? c.nu / 2 : c.nu;
	if (hx < 0.f && halves) {  // short: half a section, a quarter
		if (hx <= -0.6f && c.nu % 4 == 0 && c.nu >= 4)
			hu = c.nu / 4;
		else if (hx <= -0.2f)
			hu = c.nu / 2;
	}
	else if (hx > 0.2f || (hx == 0.f && c.set.x(GK_REPEAT) < -0.3f))
		hu = c.nu;
	H = c.unit[hu];
	for (int s = 0; s < kMaxSteps; s++)
		on[s] = false;
	auto like = [&](float notes, float offs, float per) {  // how well a figure fits the notes and the groove asked
		const float x = std::log(per / (c.target > 0.2f ? c.target : 0.2f)), g = notes > 0.f ? offs / notes - c.T.groove : 0.f;
		return std::exp(-1.5f * x * x - 5.f * g * g);
	};
	if (c.T.fam == FM_ROLL) {
		const RollSet& R = c.law && c.v.rollKind == RK_RUN ? kRunMore : kRoll[c.v.rollKind < RollKinds ? c.v.rollKind : 0];
		float w[5];
		for (int f = 0; f < 5; f++) {
			const int nn = popcount4(R.fig[f]);
			w[f] = f < R.count ? R.w[f] * (c.set.k[GK_GROOVE] || c.set.k[GK_SPACE] ? like(static_cast<float>(nn), static_cast<float>(nn - (R.fig[f] & 1)), static_cast<float>(nn) * 4.f / R.group) : 1.f) : 0.f;
		}
		const uint8_t f1 = R.fig[roulette(w, r)], f2 = R.fig[roulette(w, r)];
		if (R.group == 3) {
			// Threes over the fours, the last ones closed to the bar (3-3-3-3-2-2)
			for (int p = 0; p < H; p += 3)
				for (int q = 0; q < 3 && p + q < H; q++)
					on[p + q] = H - p < 3 ? q == 0 : (f1 >> q) & 1;
		}
		else {
			static constexpr uint8_t kOrder[8] = {0x0, 0x8, 0xA, 0x4, 0x2, 0xC, 0x6, 0xE};  // 1111 1112 1212 1121, (lot 25) 1211 1122 1221 1222
			const int order = kOrder[r.below(c.law ? 8 : 4)];
			const float restP = unit(c.v.beatRest * 2.f + 0.8f * c.set.x(GK_SPACE));
			const int restAt = restP > 0.f && r.chance(restP) ? 1 + r.below(3) : -1;
			for (int u = 0; u < hu; u++)
				for (int s = c.unit[u]; s < c.unit[u + 1]; s++)
					on[s] = u % 4 != restAt && unitOn((order >> (u % 4)) & 1 ? f2 : f1, c.unit[u + 1] - c.unit[u], s - c.unit[u]);
		}
	}
	else {
		int fam = c.T.fam;
		if (fam == FM_FREE) {
			fam = r.below(FM_FREE);
			fam = fam == FM_ROLL ? static_cast<int>(FM_ACID) : fam == FM_AFRO ? static_cast<int>(FM_FUNK) : fam;
		}
		const char* const* cells = c.T.cells ? c.T.cells : kCells[fam];
		const char* const* more = c.law ? moreCells(c.st) : nullptr;
		const int own = c.T.cells ? 5 : kFamCells, nc = own + (more ? kMoreFigures : 0);
		const bool three = fam == FM_AFRO && !c.T.cells;
		auto cellAt = [&](int q) { return q < own ? cells[q] : more[q - own]; };
		float w[kFamCells + kMoreFigures] = {};
		for (int q = 0; q < nc; q++) {
			const Cell cell = readCell(cellAt(q), three);
			if (cell.notes)
				w[q] = like(static_cast<float>(cell.notes), static_cast<float>(cell.off), static_cast<float>(cell.notes) / static_cast<float>(cell.units)) *
				       (cell.units == hu ? 1.f : cell.units < hu ? 0.5f : 0.3f) + 1e-4f;
		}
		const Cell cell = readCell(cellAt(roulette(w, r)), three);
		for (int u = 0; u < hu && cell.units; u++)
			for (int s = c.unit[u]; s < c.unit[u + 1]; s++)
				on[s] = unitOn(cell.bits[u % cell.units], c.unit[u + 1] - c.unit[u], s - c.unit[u]);
	}
	// Groove: a beat's note a step early, or gone; or the notes between the eighths back on them
	const float gx = c.set.x(GK_GROOVE);
	if (gx > 0.f) {
		for (int s = 1; s < H; s++)
			if (on[s] && c.strong(s) && r.chance(0.65f * gx)) {
				on[s] = false;
				on[s - 1] = true;
			}
	}
	else if (gx < 0.f && c.B >= 2)
		for (int s = 1; s < H; s++)
			if (on[s] && !c.strong(s) && r.chance(-(s % c.off || gx > -0.55f ? 0.85f : 0.6f) * gx)) {
				int q = s;
				while (q > 0 && !c.strong(q) && (q == s || q % c.off))
					q--;
				on[s] = false;
				on[q] = true;
			}
	int n = 0;
	for (int s = 0; s < H; s++)
		n += on[s];
	if (!n)
		on[0] = true;
	if (n < 2 && H >= 2 * c.B)
		on[on[H / 2] ? 0 : H / 2] = true;
}

/// The shapes of a sung figure (degrees from its first note): an arch, a leap filled by step, a fall, a note said
/// again then left, a turn, thirds that walk, two voices in one, a small climb said again.
inline void gesture(int kind, int n, int amp, int dir, Rng& r, int* g) {
	for (int i = 0; i < n; i++)
		g[i] = 0;
	switch (kind) {
		case 0: {  // arch
			const int p = n > 2 ? 1 + (n - 1) / 2 : 1;
			const int end = r.below(3) - 1;
			for (int i = 0; i < n; i++)
				g[i] = i <= p ? (amp * i + p / 2) / p : amp + ((end - amp) * (i - p)) / (n - 1 - p > 0 ? n - 1 - p : 1);
			break;
		}
		case 1: {  // the leap, then the steps back
			const int at = n > 3 && r.chance(0.4f) ? 2 : 1;
			for (int i = 0; i < n; i++)
				g[i] = i < at ? 0 : amp - (i - at);
			if (n > 4 && r.chance(0.5f))  // its top said twice
				for (int i = at + 1; i < n; i++)
					g[i]++;
			break;
		}
		case 2: {  // the fall, a note held back on its way
			const int hold = 1 + r.below(n > 2 ? n - 1 : 1);
			for (int i = 0; i < n; i++)
				g[i] = -(i >= hold ? i - 1 : i);
			break;
		}
		case 3: {  // said again, then left
			const int m = n > 4 ? 3 : (n > 2 ? 2 : 1);
			const int by = 1 + r.below(2);
			for (int i = m; i < n; i++)
				g[i] = dir * by - dir * (i - m);
			break;
		}
		case 4: {  // a turn
			static constexpr int kTurn[3][4] = {{0, 1, 0, -1}, {0, 1, 2, 1}, {0, -1, 1, 0}};
			const int t = r.below(3);
			for (int i = 0; i < n; i++)
				g[i] = dir * kTurn[t][i % 4] + (i >= 4 ? dir : 0);
			break;
		}
		case 5:  // thirds that walk
			for (int i = 0; i < n; i++)
				g[i] = dir * (i / 2 + (i % 2 ? 2 : 0));
			break;
		case 6:  // two voices in one: the low one stays, the high one walks down
			for (int i = 0; i < n; i++)
				g[i] = i % 2 ? amp - i / 2 : 0;
			break;
		default:  // three notes that climb, said again a step away
			for (int i = 0; i < n; i++)
				g[i] = dir * (i % 3 + i / 3);
			break;
	}
	// Long figures stay within reach: past the amplitude they turn back
	const int most = amp + 3;
	for (int i = 0; i < n; i++) {
		while (g[i] > most)
			g[i] = 2 * most - g[i];
		while (g[i] < -most)
			g[i] = -2 * most - g[i];
	}
}

inline void hookNotes(const Ctx& c, Rng& r, const bool* on, Hook& h) {
	int at[kMaxSteps], g[kMaxSteps] = {}, n = 0;
	for (int s = 0; s < h.H && n < Idea::kMax - 2; s++)
		if (on[s])
			at[n++] = s;
	auto gap = [&](int i) { return (i + 1 < n ? at[i + 1] : h.H) - at[i]; };
	const float wm[5] = {static_cast<float>(c.T.sing), static_cast<float>(c.T.pedal), static_cast<float>(c.T.run), static_cast<float>(c.T.riff), static_cast<float>(c.T.arp)};
	h.model = static_cast<Model>(roulette(wm, r));
	h.pedal = c.root(0);
	h.i.c = 0;
	const int dir = r.chance(0.5f) ? 1 : -1;
	const float mo = c.T.motion, wideX = c.set.x(GK_RANGE), moX = c.set.x(GK_MOTION);
	uint8_t fl[kMaxSteps] = {};
	if (h.model == MD_SING) {
		const int wide = 2 + static_cast<int>(std::lround(mo * 3.f));
		int amp = 2 + r.below(wide) + static_cast<int>(std::lround(3.f * wideX));
		amp = amp < 1 ? 1 : amp;
		float w[8] = {1.2f, 1.6f, 1.f, 1.4f, 1.1f, 0.8f, 0.7f, 0.9f};
		for (int q : {1, 5, 6})
			w[q] *= std::exp(2.2f * moX);
		for (int q : {2, 3, 4, 7})
			w[q] *= std::exp(-1.2f * moX);
		gesture(roulette(w, r), n, amp, dir, r, g);
		int mn = 0, mx = 0;
		for (int i = 0; i < n; i++) {
			mn = g[i] < mn ? g[i] : mn;
			mx = g[i] > mx ? g[i] : mx;
		}
		// Its first note a chord tone such that the figure sits in the middle of the range, room over it for B
		const int mid = c.v.centre - 1 + r.below(3) - (mn + mx) / 2;
		const int first = c.snap(at[0], mid);
		for (int i = 0; i < n; i++) {
			int d = first + g[i];
			const bool held = gap(i) >= c.S, str = c.strong(at[i]);
			if ((str || held || i == n - 1) && !c.in(c.chord(at[i]), d)) {
				if (i < n - 1 && r.chance(held ? c.T.tension * 0.35f : c.T.tension))
					fl[i] = NF_FREE;
				else {
					int e = c.snap(at[i], d, i > 0 && g[i] < g[i - 1] ? -1 : 1);
					if (i > 0 && e == h.i.n[i - 1].deg && g[i] != g[i - 1]) {  // a move stays a move
						const int up = g[i] > g[i - 1] ? 1 : -1, other = c.snap(at[i], e + up, up);
						e = std::abs(other - d) <= 2 ? other : e;
					}
					d = e;
				}
			}
			// An appoggiatura: a step over the note it gives way to, on the beat
			if (i > 0 && fl[i - 1] == NF_APPOG)
				d = h.i.n[i - 1].deg - 1;
			else if (str && i > 0 && i + 1 < n && gap(i) <= c.S && !c.strong(at[i + 1]) && !fl[i] && c.in(c.chord(at[i]), d) && !c.in(c.chord(at[i]), d + 1) && r.chance(c.v.appog)) {
				d++;
				fl[i] = NF_APPOG;
			}
			h.i.add(at[i], d, i, fl[i]);
		}
		// A leap is followed by a step the other way
		for (int i = 2; i < n; i++) {
			const int a = h.i.n[i - 1].deg - h.i.n[i - 2].deg, b = h.i.n[i].deg - h.i.n[i - 1].deg;
			if (std::abs(a) >= 3 && ((b > 0) == (a > 0) || std::abs(b) > 3) && b != 0 && !h.i.n[i].fl && !h.i.n[i - 1].fl) {
				const int want = h.i.n[i - 1].deg + (a > 0 ? -1 : 1);
				h.i.n[i].deg = static_cast<int16_t>(c.strong(at[i]) || gap(i) >= c.S ? c.snap(at[i], want, a > 0 ? -1 : 1) : want);
			}
		}
		return;
	}
	if (h.model == MD_ARP) {
		// The chord's notes on a ladder, walked in one order; a cycle of three over the fours sometimes
		int ladder[16], L = 0;
		for (int d = c.lo - 1; d <= c.hi + 1 && L < 16; d++)
			if (c.in(c.chord(0), d))
				ladder[L++] = d;
		static constexpr int kWalk[7][6] = {{0, 1, 2, 3, 2, 1}, {0, 2, 1, 3, 2, 4}, {3, 2, 1, 0, 1, 2}, {0, 3, 1, 3, 2, 3}, {0, 1, 2, 0, 1, 2}, {2, 1, 0, 2, 1, 0}, {0, 1, 3, 2, 1, 3}};
		static constexpr int kCycle[7] = {6, 6, 6, 6, 3, 3, 4};
		const int walk = r.below(7), base = L > 4 ? r.below(L - 3) : 0;
		const int cyc = kCycle[walk] == 6 && r.chance(0.6f) ? 4 : kCycle[walk];
		for (int i = 0; i < n; i++) {
			const int q = L ? base + kWalk[walk][i % cyc] : 0;
			h.i.add(at[i], L ? ladder[q < L ? q : (2 * L - 2 - q > 0 ? 2 * L - 2 - q : 0)] : c.lo, i, 0);
		}
		return;
	}
	if (h.model == MD_RUN) {
		static constexpr int kRun[6][4] = {{0, 1, 2, 1}, {0, 2, 1, 0}, {2, 1, 0, 1}, {0, 2, 4, 2}, {0, 1, 2, 4}, {4, 2, 1, 0}};
		float w[6] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
		for (int q = 0; q < 6; q++)
			w[q] *= std::exp((q == 0 || q == 2 ? -1.5f : q >= 3 ? 1.5f : 0.f) * moX);
		const int fig = roulette(w, r), size = r.chance(0.4f) ? 3 : 4, by = dir * (1 + r.below(2));
		int base = c.snap(0, dir > 0 ? c.lo + 1 : c.hi - 3);
		const int home = base;
		for (int i = 0; i < n; i++) {
			if (i && i % size == 0) {
				base += by;
				if (base + 4 > c.hi + 2 || base < c.lo - 1)
					base = home;
			}
			h.i.add(at[i], base + kRun[fig][i % size], i, 0);
		}
		// The held notes and the last in the chord: the run lands
		for (int i = 0; i < n; i++)
			if ((gap(i) >= c.S || i == n - 1 || at[i] == 0) && !c.in(c.chord(at[i]), h.i.n[i].deg))
				h.i.n[i].deg = static_cast<int16_t>(c.snap(at[i], h.i.n[i].deg));
		return;
	}
	const int root = h.pedal;
	if (h.model == MD_PEDAL) {
		// The root under a small tune: which steps carry it (one a beat, or in threes), the others the pedal
		const int kindG = r.below(5);
		const int group = kindG < 2 ? 4 : kindG < 4 ? 3 : 2;
		const int where = r.below(group);
		int m = 0, pos[kMaxSteps];
		for (int i = 0; i < n; i++) {
			const bool mover = group == 3 ? (h.H - at[i] >= 5 ? at[i] % 3 == 0 : (h.H - at[i]) % 2 == 0) : at[i] % group == where;
			if (mover)
				pos[m++] = i;
		}
		if (m < 2) {
			m = 0;
			for (int i = n > 1 ? 1 : 0; i < n; i += 2)
				pos[m++] = i;
		}
		int amp = 1 + r.below(2 + static_cast<int>(mo * 3.f)) + static_cast<int>(std::lround(3.f * wideX));
		amp = amp < 1 ? 1 : amp;
		const int tune = m > 6 ? (m + 1) / 2 : m;  // a tune of eight tops says its four twice
		gesture(1 + r.below(7), tune, amp, dir, r, g);
		static constexpr int kOver[5] = {2, 4, 7, 6, 3};
		float w[5] = {1.f, 1.f, 1.f, 0.8f, 0.8f};
		for (int q = 0; q < 5; q++)
			w[q] *= std::exp((kOver[q] >= 6 ? 1.6f : -0.8f) * (moX + wideX));
		int over = root + kOver[roulette(w, r)];
		int mxg = 0, mng = 0;
		for (int i = 0; i < tune; i++) {
			mxg = g[i] > mxg ? g[i] : mxg;
			mng = g[i] < mng ? g[i] : mng;
		}
		while (over + mxg > c.hi + 3)
			over--;
		while (over + mng < root + 1)
			over++;
		for (int i = 0; i < n; i++)
			h.i.add(at[i], root, i, NF_FREE);
		for (int q = 0; q < m; q++) {
			int d = over + g[q % tune];
			if (q >= tune && q == m - 1)
				d += dir;  // said twice, its last note answers
			if (!c.in(c.chord(at[pos[q]]), d) && !r.chance(c.T.tension + 0.3f))
				d = c.snap(at[pos[q]], d);
			h.i.n[pos[q]].deg = static_cast<int16_t>(d == root ? root + (c.T.tension > 0.45f ? 1 : 2) : d);
		}
		return;
	}
	// MD_RIFF: a handful of pitches round the root (the 303's), the root most of all
	static constexpr int kPool[9] = {2, 4, 7, -1, 1, 3, -3, 6, 5};
	const float all[9] = {1.6f, 1.3f, 0.5f + 1.6f * mo, 1.3f, 0.2f + 2.4f * c.T.tension, 0.7f, 0.8f, 0.7f * mo + 0.2f, 0.4f};
	float w[9];
	for (int q = 0; q < 9; q++)
		w[q] = root + kPool[q] > c.hi + 3 || root + kPool[q] < c.lo - 3 ? 0.f : all[q] * std::exp((std::abs(kPool[q]) > 2 ? 1.8f : -0.8f) * moX);
	int pool[7], np = 0;
	const int want = c.v.pitches > 0 ? (c.v.pitches < 3 ? 2 : c.v.pitches > 6 ? 6 : c.v.pitches) : 5;
	pool[np++] = root;
	while (np < want) {
		const int q = roulette(w, r);
		if (w[q] <= 0.f)
			break;
		pool[np++] = root + kPool[q];
		w[q] = 0.f;
	}
	const float rootW = 0.30f + 0.15f * r.uniform();
	const int half = h.H / 2;
	const bool twice = n >= 5 && r.chance(0.5f);
	for (int i = 0; i < n; i++) {
		int d;
		if (at[i] == 0)
			d = r.chance(0.75f) ? root : pool[r.below(np)];
		else if (r.chance(0.22f))
			d = h.i.c ? h.i.n[h.i.c - 1].deg : root;
		else
			d = r.chance(rootW) ? root : pool[np > 1 ? 1 + r.below(np - 1) : 0];
		if (twice && at[i] >= half && i < n - 1)
			for (int q = 0; q < h.i.c; q++)
				if (h.i.n[q].at == at[i] - half)
					d = h.i.n[q].deg;  // its second half says the first again, but its last note
		h.i.add(at[i], d, i, NF_FREE);
	}
}
/// KEEP HOOK: the hook is the first section of the phrase as it is (played, corrected by hand: those notes).
inline void hookKept(const Ctx& c, Hook& h) {
	h.H = c.sec;
	h.i.c = 0;
	h.pedal = c.root(0);
	h.model = c.T.song ? MD_SING : MD_RIFF;
	for (int i = 0; i < c.was->count; i++) {
		const Note& q = c.was->n[i];
		if (q.start < c.sec)
			h.i.add(q.start, q.degree, h.i.c, h.model == MD_RIFF || !c.in(c.chord(q.start), q.degree) ? NF_FREE : 0);
	}
}

/// Density on the hook: under 50 % the notes off the beat go (0 %: the beats alone), over it the empty steps fill.
inline void hookDensity(const Ctx& c, uint32_t seed, Hook& h) {
	if (c.dens == 0.5f)
		return;
	Idea o;
	const float drop = c.dens < 0.5f ? 1.f - 2.f * c.dens : 0.f, add = c.dens > 0.5f ? 2.f * c.dens - 1.f : 0.f;
	int q = 0, prev = h.i.c ? h.i.n[0].deg : h.pedal;
	for (int s = 0; s < h.H; s++) {
		const float x = hash01(seed ^ 0xDE45u, static_cast<uint32_t>(s));
		if (q < h.i.c && h.i.n[q].at == s) {
			if (c.strong(s) || x >= drop)
				o.add(s, h.i.n[q].deg, h.i.n[q].src, h.i.n[q].fl);
			else {  // it falls back on its beat when nothing is there
				int b = s;
				while (b > 0 && !c.strong(b))
					b--;
				if (!o.c || o.n[o.c - 1].at < b)
					o.add(b, h.i.n[q].deg, h.i.n[q].src, h.i.n[q].fl);
			}
			prev = h.i.n[q].deg;
			q++;
		}
		else if (x < add) {
			const int next = q < h.i.c ? h.i.n[q].deg : (h.i.c ? h.i.n[0].deg : prev);
			int d = h.model == MD_PEDAL || h.model == MD_RIFF ? h.pedal : prev + (next > prev ? 1 : next < prev ? -1 : (s & 1 ? 1 : -1));
			if (h.model == MD_ARP || (c.strong(s) && h.model != MD_PEDAL && h.model != MD_RIFF))
				d = c.snap(s, d);
			o.add(s, d, 40 + s % 24, h.model == MD_PEDAL || h.model == MD_RIFF ? NF_FREE : 0);
			prev = d;
		}
	}
	if (!o.c && h.i.c)
		o.add(h.i.n[0].at, h.i.n[0].deg, 0, h.i.n[0].fl);
	h.i = o;
}

/// A section said with the hook: its statements, the later ones untouched (`repeat`) or moved, or another end.
inline void sectionA(const Ctx& c, Rng& r, const Hook& h, float repeat, Idea& A) {
	A.c = 0;
	const int reps = h.H > 0 ? c.sec / h.H : 1;
	for (int q = 0; q < (reps > 0 ? reps : 1); q++) {
		const float x = r.uniform();
		const int by = (r.chance(0.6f) ? -1 : 1) * (1 + r.below(2));
		const bool same = q == 0 || x < repeat;
		for (int i = 0; i < h.i.c; i++) {
			int d = h.i.n[i].deg;
			if (!same && c.T.song)
				d += by;
			else if (!same && i >= h.i.c - 1 - h.i.c / 4 && d != h.pedal)
				d += by;
			A.add(q * h.H + h.i.n[i].at, d, h.i.n[i].src, h.i.n[i].fl);
		}
	}
}
/// Idea `I`'s first half, twice, the second `by` degrees away.
inline void headTwice(const Ctx& c, const Idea& I, int from, int by, Idea& o) {
	const int half = c.even && c.nu % 2 == 0 ? c.sec / 2 : c.sec;
	o.c = 0;
	for (int q = 0; q * half < c.sec; q++)
		for (int i = 0; i < I.c && I.n[i].at < half; i++)
			o.add(q * half + I.n[i].at, I.n[i].deg + from + q * by, I.n[i].src, I.n[i].fl);
	if (!o.c)
		o = I;
}
/// B, made from the hook: its head twice, late, upside down, stretched, or its end turned round; lifted over A.
inline void sectionB(const Ctx& c, Rng& r, const Hook& h, const Idea& A, Idea& B) {
	B.c = 0;
	const float x = c.T.contrast;
	const float w[5] = {1.f, 0.4f + x, 1.f - 0.5f * x, 0.2f + 1.2f * x, 1.4f - x};
	const int op = roulette(w, r);
	const int up = r.chance(0.7f) ? 1 : -1, by = 1 + r.below(2);
	const int d0 = A.c ? A.n[0].deg : 0;
	auto ped = [&](int d) { return (h.model == MD_PEDAL || h.model == MD_RIFF) && d == h.pedal; };
	switch (op) {
		case 0: headTwice(c, A, 0, up * by, B); break;
		case 1: {  // late: half a beat, or a beat
			const int lateBy = r.chance(0.5f) && c.B >= 2 && c.dens > 0.2f ? c.off : c.B;
			for (int i = 0; i < A.c && A.n[i].at + lateBy < c.sec; i++)
				B.add(A.n[i].at + lateBy, A.n[i].deg, A.n[i].src, A.n[i].fl);
			break;
		}
		case 2: {  // upside down (a pedal stays where it is, the tune over it turns)
			int mx = -1000, mn = 1000;
			for (int i = 0; i < A.c; i++)
				if (!ped(A.n[i].deg)) {
					mx = A.n[i].deg > mx ? A.n[i].deg : mx;
					mn = A.n[i].deg < mn ? A.n[i].deg : mn;
				}
			const bool low = h.model == MD_PEDAL || h.model == MD_RIFF;
			for (int i = 0; i < A.c; i++)
				B.add(A.n[i].at, ped(A.n[i].deg) ? h.pedal : low ? mx + mn - A.n[i].deg : 2 * d0 - A.n[i].deg, A.n[i].src, A.n[i].fl);
			break;
		}
		case 3:  // twice as long
			for (int i = 0; i < A.c && A.n[i].at * 2 < c.sec; i++)
				B.add(A.n[i].at * 2, A.n[i].deg, A.n[i].src, A.n[i].fl);
			break;
		default:  // the same, its end turned round
			for (int i = 0; i < A.c; i++)
				B.add(A.n[i].at, A.n[i].deg + (i > A.c / 2 && !ped(A.n[i].deg) ? -up * by : 0), A.n[i].src, A.n[i].fl);
			break;
	}
	if (B.c < 2)
		B = A;
	if (h.model == MD_PEDAL || h.model == MD_RIFF) {
		for (int i = 0; i < B.c; i++) {
			while (B.n[i].deg > c.hi + 4)
				B.n[i].deg = static_cast<int16_t>(B.n[i].deg - 7);
			while (B.n[i].deg < c.lo - 3)
				B.n[i].deg = static_cast<int16_t>(B.n[i].deg + 7);
		}
		return;
	}
	// A song's B goes over A: the top of the phrase is there
	int lift = c.T.song ? A.top() + 1 + r.below(2) - B.top() : r.below(3);
	while (lift > 0 && B.top() + lift > c.hi + 1)
		lift--;
	for (int i = 0; i < B.c; i++)
		B.n[i].deg = static_cast<int16_t>(B.n[i].deg + lift);
}
/// The same start, another end: the last third goes elsewhere.
inline void otherEnd(const Ctx& c, Rng& r, const Hook& h, Idea& I) {
	const int from = c.sec - (c.sec / 3 > c.B ? c.sec / 3 : c.B);
	const int by = (r.chance(0.55f) ? 1 : -1) * (1 + r.below(2));
	int k = 0;
	for (int i = 1; i < I.c; i++)
		if (I.n[i].at >= from || i == I.c - 1) {
			if ((h.model == MD_PEDAL || h.model == MD_RIFF) && I.n[i].deg == h.pedal && (k || i + 1 < I.c))
				continue;
			I.n[i].deg = static_cast<int16_t>(I.n[i].deg + by + (by > 0 ? k / 2 : -(k / 2)));
			I.n[i].src = -1;
			k++;
		}
}

/// A phrase being put together.
struct Line {
	HNote n[kMaxNotes];
	int c = 0;
	char letter[4] = {};
	void add(int at, int deg, int src, uint8_t fl) {
		if (c < kMaxNotes) {
			n[c].at = static_cast<int16_t>(at);
			n[c].deg = static_cast<int16_t>(deg);
			n[c].src = static_cast<int16_t>(src);
			n[c].fl = fl;
			c++;
		}
	}
};
/// Idea `I` said in section `j`, moved as a block onto its chords. `want`: moved by that much if it can be (a sequence).
inline void say(const Ctx& c, const Hook& h, const Idea& I, int j, int want, Line& L) {
	const int s0 = j * c.sec;
	auto gap = [&](int i) { return (i + 1 < I.c ? I.n[i + 1].at : c.sec) - I.n[i].at; };
	if (h.model == MD_PEDAL || h.model == MD_RIFF) {
		// A riff follows the root, beat by beat, and keeps its shape
		const int r0 = c.root(0);
		for (int i = 0; i < I.c; i++) {
			int mv = c.root(s0 + I.n[i].at) - r0;
			mv = ((mv % 7) + 7) % 7;
			mv = mv > 3 ? mv - 7 : mv;
			const bool ped = I.n[i].deg == h.pedal;
			L.add(s0 + I.n[i].at, I.n[i].deg + mv + (ped ? 0 : want), I.n[i].src, I.n[i].fl);
		}
		return;
	}
	auto held = [&](int i, int s) { return !I.n[i].fl && (c.strong(s) || gap(i) >= c.S || h.model == MD_ARP); };
	int best = 0;
	float bestCost = 1e9f;
	const int prev = L.c ? L.n[L.c - 1].deg : (I.c ? I.n[0].deg : 0);
	for (int sh = -8; sh <= 8; sh++) {
		int bad = 0, over = 0;
		for (int i = 0; i < I.c; i++) {
			const int s = s0 + I.n[i].at, d = I.n[i].deg + sh;
			bad += held(i, s) && !c.in(c.chord(s), d);
			over += d > c.hi + 1 ? d - c.hi - 1 : d < c.lo - 1 ? c.lo - 1 - d : 0;
		}
		const int jump = I.c ? std::abs(I.n[0].deg + sh - prev) : 0;
		const float cost = 1.0f * static_cast<float>(bad) + 0.5f * static_cast<float>(over) + 0.45f * static_cast<float>(std::abs(sh - want))
		                   + (jump > 5 ? 0.3f * static_cast<float>(jump - 5) : 0.f);
		if (cost < bestCost) {
			bestCost = cost;
			best = sh;
		}
	}
	for (int i = 0; i < I.c; i++) {
		const int s = s0 + I.n[i].at;
		int d = I.n[i].deg + best;
		if (held(i, s) && !c.in(c.chord(s), d))
			d = c.snap(s, d, i > 0 && I.n[i].deg < I.n[i - 1].deg ? -1 : 1);
		L.add(s, d, I.n[i].src, I.n[i].fl);
	}
}
/// KEEP: the notes of the phrase as it was from step `a` to step `b`, in the place of those written there.
inline void putBack(const Phrase& was, int a, int b, Phrase& out) {
	Phrase o = out;
	o.count = 0;
	for (int i = 0; i < out.count; i++)
		if (out.n[i].start < a || out.n[i].start >= b)
			o.n[o.count++] = out.n[i];
	for (int i = 0; i < was.count && o.count < kMaxNotes; i++)
		if (was.n[i].start >= a && was.n[i].start < b)
			o.n[o.count++] = was.n[i];
	o.fit();
	out = o;
}

/// The turn of a riff, in its last beats: a walk to the first note of the loop, a note struck again before it, its own
/// end moved a step or two, or a beat left silent.
inline void turnEnd(const Ctx& c, Rng& r, const Hook& h, int s0, Line& L) {
	const int from = s0 + c.sec - (c.nu >= 8 && r.chance(0.5f) ? c.sec / 4 : (c.nu > 1 ? c.sec - c.unit[c.nu - 1] : c.sec / 2));
	int a = L.c;
	while (a > 0 && L.n[a - 1].at >= from)
		a--;
	int m = L.c - a;
	if (m < 2 && c.sec >= 4) {  // too few notes there: two, half a beat apart
		L.c = a;
		const int gapS = c.off > 0 ? c.off : 1;
		for (int q = 2; q >= 1; q--)
			if (s0 + c.sec - q * gapS > (a > 0 ? L.n[a - 1].at : s0))
				L.add(s0 + c.sec - q * gapS, h.pedal, -1, NF_FREE);
		m = L.c - a;
	}
	const int first = L.c ? L.n[0].deg : h.pedal, dir = first + 3 > c.hi + 2 ? -1 : (r.chance(0.6f) ? 1 : -1);
	const float w[4] = {4.f, 2.f, 3.f, c.dens > 0.5f ? 0.f : 1.5f * c.T.space + 0.3f};
	const int kind = roulette(w, r), by = dir * (1 + r.below(2)), said = first + dir * (2 + r.below(3));
	if (kind == 3 && m > 1 && c.nu > 2) {
		const int quiet = s0 + c.unit[c.nu - 1];
		while (L.c > 1 && L.n[L.c - 1].at > quiet)
			L.c--;
		return;
	}
	const int walk = kind == 0 && m > 4 ? 4 : m;
	for (int q = 0; q < walk; q++) {
		HNote& n = L.n[L.c - walk + q];
		if (kind == 0)
			n.deg = static_cast<int16_t>(first + dir * (walk - q));
		else if (q == walk - 1)
			n.deg = static_cast<int16_t>(first + dir);
		else if (kind == 1)
			n.deg = static_cast<int16_t>(said);
		else if (n.deg != h.pedal)
			n.deg = static_cast<int16_t>(n.deg + by);
		n.src = -1;
		n.fl = NF_FREE;
	}
}
/// The close of a song: the hook's start, a step into the tonic (the chord's root when the chord has no tonic),
/// held; sometimes one or two notes that lead back to the first.
inline void closeEnd(const Ctx& c, Rng& r, int s0, Line& L) {
	const int nu = c.nu;
	int cu = nu >= 8 ? (r.chance(0.5f) ? nu / 2 : 3 * nu / 4) : nu >= 3 ? nu / 2 : nu - 1;
	int at = s0 + c.unit[cu];
	if (nu == 1)
		at = c.tern ? s0 : s0 + c.sec / 2;
	else if (core::meter::id() == core::meter::M34 && c.sec % c.bar == 0)
		at = s0 + c.sec - c.bar;  // a waltz closes on the 1 of its last bar
	int a = L.c;
	while (a > 0 && L.n[a - 1].at >= at)
		a--;
	L.c = a;
	const uint16_t m = c.chord(at);
	const int tonic = c.k->pc(c.k->root), want = (m >> tonic) & 1u ? tonic : c.rootPc(at);
	const int prev = a > 0 ? L.n[a - 1].deg : c.v.centre;
	const bool open = r.chance(0.25f);  // a loop may stay open: the nearest other note of the chord
	int goal = prev, best = 1000;
	for (int d = c.lo - 2; d <= c.hi + 1; d++) {
		const int far = std::abs(d - prev) + (d > c.v.centre + 2 ? 2 : 0);
		if ((open ? c.pc(d) != want && c.in(m, d) : c.pc(d) == want) && far < best) {
			best = far;
			goal = d;
		}
	}
	if (a > 0 && L.n[a - 1].at >= s0 && L.n[a - 1].at > s0 + c.sec / 8 && std::abs(prev - goal) != 1 && prev != goal && r.chance(0.75f)) {  // the step into it
		L.n[a - 1].deg = static_cast<int16_t>(goal + (prev > goal ? 1 : -1));
		L.n[a - 1].fl = NF_FREE;
		L.n[a - 1].src = -1;
	}
	L.add(at, goal, -1, 0);
	const int left = s0 + c.sec - at;
	if (L.c && left >= 2 * c.B && c.off > 0 && r.chance(c.T.relaunch)) {
		const int first = L.n[0].deg, q = left >= 3 * c.B && r.chance(0.6f) ? 2 : 1, dir = goal <= first ? -1 : 1;
		for (int i = q; i >= 1; i--)
			L.add(s0 + c.sec - i * c.off, first + dir * i, -1, NF_FREE);
	}
}

/// A note of a draft, lengths worked out: what the measures read.
struct TNote {
	int16_t at = 0, len = 1, deg = 0;
	int8_t chroma = 0;
};

/// Draft `ds` of what Ctx asks: the line of its statements. `lens` = the length of each note.
inline void compose(const Ctx& c, uint32_t ds, Line& L, int16_t* lens, Hook& h) {
	L.c = 0;
	Rng form(hash(ds, 0xF0u)), rhy(hash(ds, 0x51u)), pit(hash(ds, 0x52u)), rA(hash(ds, 0x53u)), rB(hash(ds, 0x54u)), rEnd(hash(ds, 0x55u));
	const bool kept = c.was && c.set.keeps(GKP_HOOK);
	if (kept)
		hookKept(c, h);
	if (!kept || h.i.c < 1) {
		bool on[kMaxSteps];
		hookRhythm(c, rhy, on, h.H);
		hookNotes(c, pit, on, h);
		if (c.v.octJump > 0.f && h.model != MD_SING)  // an octave of its own, at each return
			for (int i = 1; i + 1 < h.i.c; i++)
				if (!c.strong(h.i.n[i].at) && pit.chance(c.v.octJump)) {
					h.i.n[i].deg = static_cast<int16_t>(h.i.n[i].deg + (h.i.n[i].deg + 7 > c.hi + 4 ? -7 : 7));
					h.i.n[i].fl = NF_FREE;
				}
		hookDensity(c, hash(ds, 0x56u), h);
	}
	Idea A, B, I;
	sectionA(c, rA, h, c.T.repeat, A);
	sectionB(c, rB, h, A, B);
	// The form
	if (c.form[0])
		for (int j = 0; j < 4; j++)
			L.letter[j] = c.form[j];
	else {
		int nf = 0;
		const char* starts[8];
		for (const char* p = c.T.forms; *p && nf < 8; p++)
			if (p == c.T.forms || p[-1] == ' ')
				starts[nf++] = p;
		const char* f = starts[form.below(nf)];
		for (int j = 0; j < 4; j++)
			L.letter[j] = f[j];
	}
	const int move = (form.chance(0.6f) ? 1 : -1) * (1 + form.below(2)), lift = form.chance(0.7f) ? 1 : 2;
	for (int j = 0; j < 4; j++) {
		const int s0 = j * c.sec;
		switch (L.letter[j]) {
			case 'a':
				I = A;
				otherEnd(c, rEnd, h, I);
				say(c, h, I, j, 0, L);
				break;
			case 'S': say(c, h, A, j, move, L); break;
			case 'F':
				headTwice(c, A, 0, lift, I);
				say(c, h, I, j, 0, L);
				break;
			case 'B': say(c, h, B, j, 0, L); break;
			case 'b':
				I = B;
				otherEnd(c, rEnd, h, I);
				say(c, h, I, j, 0, L);
				break;
			case 'T':
				say(c, h, A, j, 0, L);
				turnEnd(c, rEnd, h, s0, L);
				break;
			case 'C':
				say(c, h, A, j, 0, L);
				closeEnd(c, rEnd, s0, L);
				break;
			default: say(c, h, A, j, 0, L); break;
		}
	}
	if (c.was && c.set.keeps(GKP_ENDING)) {  // the end as it was
		while (L.c > 0 && L.n[L.c - 1].at >= 3 * c.sec)
			L.c--;
		for (int i = 0; i < c.was->count; i++)
			if (c.was->n[i].start >= 3 * c.sec)
				L.add(c.was->n[i].start, c.was->n[i].degree, -1, NF_FREE);
	}
	const bool freeEnd = !(c.was && c.set.keeps(GKP_ENDING));
	const bool song = c.T.song;
	// The question: the second section ends open, on a note of the chord that is not the tonic
	if (song && L.letter[1] != 'A') {
		int i = L.c - 1;
		while (i > 0 && L.n[i].at >= 2 * c.sec)
			i--;
		if (i > 0 && L.n[i].at >= c.sec) {
			const int s = L.n[i].at, d = L.n[i].deg, tonic = c.k->pc(c.k->root);
			if (!c.in(c.chord(s), d) || c.pc(d) == tonic)
				for (int q = 1; q <= 3; q++) {
					const int x = c.in(c.chord(s), d - q) && c.pc(d - q) != tonic ? d - q : d + q;
					if (c.in(c.chord(s), x) && c.pc(x) != tonic) {
						L.n[i].deg = static_cast<int16_t>(x);
						break;
					}
				}
		}
	}
	// One top (a song): said twice, one of the places that are not the hook's goes over it
	if (song && c.set.k[GK_REPEAT] < 60) {
		int top = -1000, n = 0, last = -1;
		for (int i = 0; i < L.c; i++) {
			const char x = L.letter[L.n[i].at / c.sec < 4 ? L.n[i].at / c.sec : 3];
			if (L.n[i].deg > top) {
				top = L.n[i].deg;
				n = 0;
				last = -1;
			}
			if (L.n[i].deg == top) {
				n++;
				if (x != 'A' && x != 'C' && (last < 0 || L.n[i].at < 3 * c.sec))
					last = i;
			}
		}
		if (n > 1 && last >= 0 && top + 1 <= c.hi + 3) {
			const int s = L.n[last].at;
			int d = top + 1;
			if (c.strong(s))
				for (int q = 1; q <= 3; q++)
					if (c.in(c.chord(s), top + q)) {
						d = top + q;
						break;
					}
			if (d <= c.hi + 3)
				L.n[last].deg = static_cast<int16_t>(d);
		}
	}
	// The end leads somewhere: a note of the chord, or a step from the first note of the loop
	if (freeEnd && L.c > 1) {
		HNote& e = L.n[L.c - 1];
		if (!c.in(c.chord(e.at), e.deg) && std::abs(e.deg - L.n[0].deg) > 2) {
			const int d = c.snap(e.at, e.deg);
			e.deg = static_cast<int16_t>(c.in(c.chord(e.at), d) ? d : L.n[0].deg + 1);
		}
	}
	// The lengths: held by the legato, a silence after what is held long, a breath where a section of a song ends
	const int breath = c.sec / 8 > 0 ? c.sec / 8 : 1;
	const float leg = c.v.legato * (1.f - 0.45f * (c.set.x(GK_SPACE) > 0.f ? c.set.x(GK_SPACE) : 0.6f * c.set.x(GK_SPACE)));
	for (int i = 0; i < L.c; i++) {
		const int s = L.n[i].at, next = i + 1 < L.c ? L.n[i + 1].at : c.len, gap = next - s, sj = s / c.sec;
		int l = static_cast<int>(std::lround(static_cast<float>(gap) * (leg > 1.f ? 1.f : leg)));
		if (!song && gap > c.S && l > c.S && leg < 0.9f)
			l = c.S;  // a riff's silences stay silences
		if (song && (next / c.sec != sj || i + 1 == L.c) && gap > breath && l > gap - breath && (sj == 1 || sj == 3 || hash01(hash(ds, 0x57u), static_cast<uint32_t>(sj)) < c.v.rest))
			l = gap - breath;
		const int most = 4 * c.bar < 64 ? (4 * c.bar > 0 ? 4 * c.bar : 1) : 64;
		lens[i] = static_cast<int16_t>(l < 1 ? 1 : (l > most ? most : l));
	}
}

/// The line with its accents, slides, ornaments and time: what is said again is said the same way.
inline void dress(const Ctx& c, uint32_t ds, const Line& L, const int16_t* lens, Phrase& out) {
	const Voice& v = c.v;
	out = Phrase();
	out.div = static_cast<uint8_t>(c.div);
	out.length = static_cast<uint8_t>(c.len);
	const int half = out.stepTicks() / 2;
	const bool kept = c.was && c.set.keeps(GKP_HOOK);
	const uint32_t sv = hash(ds, 0x61u), sa = hash(ds, 0x62u), ss = hash(ds, 0x63u), so = hash(ds, 0x64u), sc = hash(ds, 0x65u);
	out.count = static_cast<uint8_t>(L.c);
	for (int i = 0; i < L.c; i++) {
		const HNote& a = L.n[i];
		Note& nn = out.n[i];
		const int s = a.at, next = i + 1 < L.c ? L.n[i + 1].at : c.len;
		const int nd = i + 1 < L.c ? L.n[i + 1].deg : a.deg;
		const uint32_t who = a.src >= 0 ? static_cast<uint32_t>(a.src) : 100u + static_cast<uint32_t>(s);
		const bool strong = c.strong(s), appog = a.fl == NF_APPOG;
		nn.start = static_cast<uint8_t>(s);
		nn.len = static_cast<uint8_t>(lens[i]);
		nn.degree = static_cast<int8_t>(a.deg < -14 ? a.deg + 7 : a.deg > 21 ? a.deg - 7 : a.deg);
		if (kept && a.src >= 0 && a.src < c.was->count) {  // KEEP HOOK: said as it was played
			const Note& w = c.was->n[a.src];
			nn.vel = w.vel;
			nn.prob = w.prob;
			nn.micro = w.micro;
			nn.slide = w.slide && lens[i] >= next - s ? 1 : 0;
			nn.orn = w.orn;
			nn.ratch = w.ratch;
			nn.cond = w.cond;
			nn.glide = w.glide;
			nn.locks = w.locks;
			nn.chroma = w.degree == nn.degree ? w.chroma : static_cast<int8_t>(0);
			nn.len = static_cast<uint8_t>(w.len < next - s ? w.len : next - s);
			continue;
		}
		Rng rc(hash(sc, who));
		const bool inside = i > 0 && i + 1 < L.c && a.src != 0 && L.n[i + 1].src != 0;  // not where a statement starts or ends: it would not come back
		const bool chromatic = v.chroma > 0.f && inside && chromaNote(nn, *c.k, v, nd, next - s, c.S, strong, c.strong(next), appog, rc);
		float vel = strong ? v.velStrong : v.velWeak;
		if (chromatic && !appog)
			vel -= 6.f;
		if (s % c.bar == 0)
			vel += 6.f;
		if (v.roll > 0.f && !strong && meterInBeat(s * c.stT) / c.stT % 2 == 1)
			vel -= 10.f;  // the ghosts of the roll
		if (appog)
			vel += 8.f;
		else if (i > 0 && L.n[i - 1].fl == NF_APPOG)
			vel -= 10.f;
		if (!c.T.song && hash01(sa, who) < 0.2f)
			vel += 12.f;  // the riff's own accents
		vel += c.T.song ? 8.f * write::shape(CT_ARCH, static_cast<float>(s) / static_cast<float>(c.len)) - 4.f : 0.f;
		vel += (hash01(sv, who) - 0.5f) * 10.f;
		nn.vel = static_cast<uint8_t>(vel < 30.f ? 30 : (vel > 127.f ? 127 : static_cast<int>(vel)));
		int micro = 0;
		if (!c.tern && c.S % 2 == 0 && s % 2 == 1)
			micro = static_cast<int>(std::lround(v.swing * static_cast<float>(half)));
		micro += static_cast<int>(std::lround(v.lazy));
		nn.micro = static_cast<int8_t>(micro > half ? half : micro);
		const int by = std::abs(nd - a.deg);
		// (lot 25) LATIN, AFRO: a slide now and then (none before)
		const float slide = c.law && (c.st == 28 || c.st == 29) && v.slide < 0.07f ? 0.07f : v.slide;
		if (i + 1 < L.c && by > 0 && (by <= 2 || !c.T.song) && next - s <= c.S && hash01(ss, who) < slide) {
			nn.slide = 1;  // tied: held to the next
			nn.len = static_cast<uint8_t>(next - s);
		}
		if (c.law && c.st == 30) {
			// (lot 25) ORIENT: a grace from below or a mordent on three held notes in ten; and the second lowered on
			// its way down to the tonic, off the beat, when the scale of Core has none (it sounded plain minor)
			if (i + 1 < L.c && nn.len * 2 >= c.S && next - s >= 2 && !nn.slide && hash01(so, who) < 0.3f)
				nn.orn = static_cast<uint8_t>(hash01(so, who + 977u) < 0.5f ? OrnMordent : OrnGrace);
			const int from = a.deg - nd;  // the note before the tonic, off the beat: a step over it, or two, or one under
			if (i > 0 && i + 1 < L.c && !strong && !nn.chroma && nn.degree == a.deg && theory::floorMod(nd, 7) == 0 && (from == 1 || from == 2 || from == -1) &&
			    next - s <= c.S && c.k->pitch(nd + 1) - c.k->pitch(nd) == 2 && hash01(sc, who + 977u) < (from == 1 ? 0.7f : 0.4f)) {
				nn.degree = static_cast<int8_t>(nd + 1);
				nn.chroma = -1;
			}
		}
		else if (i + 1 < L.c && nn.len >= 2 * c.S && v.ornKind != OrnNone && hash01(so, who) < v.orn)
			nn.orn = v.ornKind;
	}
	// (lot 25) TECHNO, TEKNO, DARKPSY, HARDTEK held in six or seven half tones: every other phrase has its third or its
	// last section an octave up
	if (c.law && !kept && (c.st == 2 || c.st == 10 || c.st == 13 || c.st == 17) && hash01(so, 0x0C7u) < 0.5f) {
		const int j = hash01(so, 0x0C8u) < 0.5f ? 2 : 3;
		int lo = 127, hi = -128;
		for (int i = 0; i < out.count; i++)
			if (out.n[i].start / c.sec == j) {
				lo = out.n[i].degree < lo ? out.n[i].degree : lo;
				hi = out.n[i].degree > hi ? out.n[i].degree : hi;
			}
		const int by = hi + 7 <= 14 ? 7 : (lo - 7 >= -7 ? -7 : 0);
		for (int i = 0; i < out.count; i++)
			if (out.n[i].start / c.sec == j)
				out.n[i].degree = static_cast<int8_t>(out.n[i].degree + by);
	}
}

// --- the measures ---------------------------------------------------------------------------
enum Fail : uint8_t { FL_HOOK = 1, FL_WANDER = 2, FL_HOLE = 4, FL_END = 8, kFails = 4 };
constexpr const char* kFailNames[kFails] = {"no hook", "wanders", "hole", "end hangs"};
struct TuneStats {
	int notes = 0, hookNotes = 0;
	int hookBack = 0, hookRhythm = 0, hookPlaces = 0;  // the opening figure said again: its notes, its rhythm alone, the places it had
	float fresh = 0.f;                                 // the share of the beats that say something new
	int tops = 0;
	float topAt = 0.f;
	int leaps = 0, leapsBack = 0, moves = 0, wide = 0;
	int span = 0, pitches = 0, sameRun = 0, dirRun = 0, loopStep = 0;
	float strongChord = 1.f;  // the notes of the beats and the held ones that are of the chord
	float groove = 0.f, silence = 0.f;
	int hole = 0;             // the longest silence, ticks (the loop's own seam too)
	bool endHangs = false;
};
/// `n` notes of a phrase of `len` steps of `stT` ticks.
inline void measureNotes(const TNote* n, int cnt, int len, int stT, const Key& k, const ChordPlan& plan, TuneStats& o) {
	o = TuneStats();
	o.notes = cnt;
	if (cnt < 1)
		return;
	const int bt = core::meter::beatTicks(), bar = core::meter::ticksPerBar();
	const bool even = bar % bt == 0;  // 7/8: beats of two lengths, its bar is the measure
	const int B = !even && bar % stT == 0 && bar / stT * 2 <= len ? bar / stT : bt % stT == 0 && bt / stT >= 1 ? bt / stT : 1;
	const int S = 24 / stT > 0 ? 24 / stT : 1;
	auto strong = [&](int s) { return meterWeight(s * stT) >= 2; };
	auto inChord = [&](int i) { return ((plan.at(n[i].at / S) >> k.pc(k.pitch(n[i].deg, n[i].chroma))) & 1u) != 0; };
	// The opening figure: two beats at least, three notes at least, half the phrase at most
	const int least = even ? 2 * B : B;
	int fig = least, hn = 0;
	for (;; fig += B) {
		hn = 0;
		while (hn < cnt && n[hn].at < fig)
			hn++;
		if ((hn >= 3 && fig >= least) || (fig + B) * 2 > len)
			break;
	}
	o.hookNotes = hn;
	for (int p = fig, i = 0; p + fig <= len;) {
		while (i < cnt && n[i].at < p)
			i++;
		int m = 0;
		bool rhythm = true, same = true;
		while (i + m < cnt && n[i + m].at < p + fig) {
			rhythm = rhythm && m < hn && n[i + m].at - p == n[m].at;
			same = same && rhythm && (m == 0 || n[i + m].deg - n[i + m - 1].deg == n[m].deg - n[m - 1].deg);
			m++;
		}
		rhythm = rhythm && m == hn && hn > 0;
		o.hookRhythm += rhythm;
		o.hookBack += rhythm && same;
		p += rhythm ? fig : B;
	}
	o.hookPlaces = len / fig - 1;
	// What each beat says
	uint32_t seen[kMaxSteps];
	int beats = 0, news = 0, ns = 0;
	for (int s = 0, i = 0; s < len; s += B) {
		uint32_t sig = 0x1234567u;
		int m = 0, d0 = 0;
		while (i < cnt && n[i].at < s + B) {
			if (m == 0)
				d0 = n[i].deg;
			sig = hash(sig, static_cast<uint32_t>((n[i].at - s) * 64 + (n[i].deg - d0 + 32)));
			m++;
			i++;
		}
		if (!m)
			continue;
		beats++;
		bool old = false;
		for (int q = 0; q < ns; q++)
			old = old || seen[q] == sig;
		if (!old) {
			seen[ns++] = sig;
			news++;
		}
	}
	o.fresh = beats ? static_cast<float>(news) / static_cast<float>(beats) : 0.f;
	int top = -1000, low = 1000, held = 0, heldIn = 0, off = 0, sound = 0, same = 1, dirRun = 0, dir = 0;
	uint64_t pitches = 0;
	for (int i = 0; i < cnt; i++) {
		const int d = n[i].deg;
		if (d > top) {
			top = d;
			o.tops = 0;
			o.topAt = static_cast<float>(n[i].at) / static_cast<float>(len);
		}
		o.tops += d == top;
		low = d < low ? d : low;
		pitches |= 1ull << ((d + 32) & 63);
		if (strong(n[i].at) || n[i].len >= S) {
			held++;
			heldIn += inChord(i);
		}
		off += !strong(n[i].at);
		sound += n[i].len;
		const int next = i + 1 < cnt ? n[i + 1].at : len + n[0].at, quiet = (next - n[i].at - n[i].len) * stT;
		o.hole = quiet > o.hole ? quiet : o.hole;
		if (i) {
			const int iv = d - n[i - 1].deg, a = std::abs(iv);
			o.moves += a > 0;
			o.wide = a > o.wide ? a : o.wide;
			if (a >= 3) {
				o.leaps++;
				if (i + 1 < cnt) {
					const int nx = n[i + 1].deg - d;
					o.leapsBack += nx == 0 || ((nx > 0) != (iv > 0));
				}
				else
					o.leapsBack++;
			}
			same = a == 0 ? same + 1 : 1;
			o.sameRun = same > o.sameRun ? same : o.sameRun;
			const int nd = iv > 0 ? 1 : iv < 0 ? -1 : 0;
			dirRun = nd && nd == dir ? dirRun + 1 : (nd ? 1 : 0);
			dir = nd;
			o.dirRun = dirRun > o.dirRun ? dirRun : o.dirRun;
		}
	}
	o.span = top - low;
	for (int b = 0; b < 64; b++)
		o.pitches += static_cast<int>((pitches >> b) & 1u);
	o.strongChord = held ? static_cast<float>(heldIn) / static_cast<float>(held) : 1.f;
	o.groove = static_cast<float>(off) / static_cast<float>(cnt);
	o.silence = 1.f - static_cast<float>(sound) / static_cast<float>(len);
	o.loopStep = std::abs(n[cnt - 1].deg - n[0].deg);
	o.endHangs = !inChord(cnt - 1) && o.loopStep > 2;
}
inline TuneStats measureTune(const Phrase& ph, const Key& k, const ChordPlan& plan) {
	TNote t[kMaxNotes];
	for (int i = 0; i < ph.count; i++) {
		t[i].at = ph.n[i].start;
		t[i].len = ph.n[i].len;
		t[i].deg = ph.n[i].degree;
		t[i].chroma = ph.n[i].chroma;
	}
	TuneStats o;
	measureNotes(t, ph.count, ph.length, ph.stepTicks(), k, plan, o);
	return o;
}
/// What no GEN may give: no hook, a line that wanders, a hole, an end in the air (Fail bits). `sparse`: a slow style.
inline int failsOf(const TuneStats& s, const Taste& T, bool sparse) {
	int f = 0;
	const int most = s.hookPlaces > 0 ? s.hookPlaces : 0, need = T.song || T.repeat < 0.5f ? 1 : 2;
	if (s.hookBack < (need < most ? need : most))
		f |= FL_HOOK;
	const bool lost = s.leaps - s.leapsBack > 2 + s.notes / 8 || s.dirRun > 7;
	if (s.hookPlaces >= 2 && (s.fresh > (T.song ? 0.8f : 0.7f) || (T.song && (s.strongChord < 0.5f || lost))))
		f |= FL_WANDER;
	if (s.hole > core::meter::ticksPerBar() * (sparse ? 2 : 1))
		f |= FL_HOLE;
	if (s.endHangs)
		f |= FL_END;
	return f;
}
inline float mix(float a, float b, float x) { return a + (b - a) * unit(x); }
/// How near a draft is to what the style (and the settings) ask.
inline float worth(const TuneStats& s, const Ctx& c, int fails) {
	const Taste& T = c.T;
	float w = 0.f;
	for (int b = 0; b < kFails; b++)
		w -= (fails >> b) & 1 ? 6.f : 0.f;
	const float n = static_cast<float>(s.notes > 0 ? s.notes : 1);
	auto near = [](float x, float goal, float slack) { const float d = std::abs(x - goal) - slack; return d > 0.f ? d : 0.f; };
	w -= 3.f * near(s.fresh, T.song ? mix(0.85f, 0.25f, T.repeat) : mix(0.75f, 0.10f, T.repeat), 0.08f);
	w -= 2.5f * near(s.groove, T.groove, 0.10f);
	w -= 2.0f * near(s.silence, T.space, 0.12f);
	w -= 2.5f * near(s.strongChord, 1.f - 0.6f * T.tension, 0.12f);
	const float leapy = static_cast<float>(s.leaps) / (s.moves > 0 ? static_cast<float>(s.moves) : 1.f);
	w -= 2.5f * near(leapy, mix(0.f, T.song ? 0.45f : 0.8f, T.motion), 0.10f);
	if (c.dens == 0.5f)
		w -= 0.8f * near(std::log(n * static_cast<float>(c.S) / (static_cast<float>(c.len) * (c.target > 0.1f ? c.target : 0.1f))), 0.f, 0.3f);
	w -= (c.set.k[GK_RANGE] ? 0.45f : 0.12f) * near(static_cast<float>(s.span), static_cast<float>(c.v.ambitus), c.set.k[GK_RANGE] ? 1.f : 2.f);
	if (T.song) {
		w += s.tops == 1 ? 0.8f : 0.f;
		w += s.topAt >= 0.3f && s.topAt < 0.9f ? 0.6f : 0.f;
		w += 0.5f * static_cast<float>(s.hookBack > 2 ? 2 : s.hookBack);
		w += s.leaps ? 0.8f * static_cast<float>(s.leapsBack) / static_cast<float>(s.leaps) : 0.6f;
		w -= s.sameRun > 3 ? 0.4f * static_cast<float>(s.sameRun - 3) : 0.f;
		w -= s.pitches < 4 ? 0.7f : 0.f;
		w -= s.wide > 7 ? 0.4f * static_cast<float>(s.wide - 7) : 0.f;
		w -= s.dirRun > 5 ? 0.3f * static_cast<float>(s.dirRun - 5) : 0.f;
	}
	else {
		w += 0.4f * static_cast<float>(s.hookBack > 3 ? 3 : s.hookBack);
		w -= s.pitches < 3 ? 0.8f : 0.f;  // one note is not a riff
		if (c.v.pitches > 0)
			w -= s.pitches > c.v.pitches + 3 ? 0.25f * static_cast<float>(s.pitches - c.v.pitches - 3) : 0.f;
		w -= s.sameRun > 5 ? 0.3f * static_cast<float>(s.sameRun - 5) : 0.f;
		w -= s.wide > 9 ? 0.3f * static_cast<float>(s.wide - 9) : 0.f;
	}
	return w;
}
/// KEEP RHYTHM, NOTES: the notes of `time` with the pitches of `pitch`, quarter by quarter, spread over it (the first
/// on the first, the last on the last): a figure said again by both stays said again, the end stays the end.
inline Phrase merged(const Phrase& time, const Phrase& pitch) {
	Phrase m = time;
	if (!pitch.count)
		return m;
	auto from = [](const Phrase& p, int j) {  // the first note of quarter j
		int i = 0;
		while (i < p.count && p.n[i].start * 4 < j * p.length)
			i++;
		return i;
	};
	for (int j = 0; j < 4; j++) {
		const int a = from(m, j), b = from(m, j + 1), n = b - a;
		int c = from(pitch, j), d = from(pitch, j + 1);
		if (c == d) {  // nothing there: the note before goes on
			c = c > 0 ? c - 1 : 0;
			d = c + 1;
		}
		const int np = d - c;
		for (int i = 0; i < n; i++) {
			const Note& q = pitch.n[c + (n == np || n < 2 ? (i < np ? i : np - 1) : (i * (np - 1) + (n - 1) / 2) / (n - 1))];
			m.n[a + i].degree = q.degree;
			m.n[a + i].chroma = q.chroma;
		}
	}
	return m;
}
}  // namespace tune

// --- GEN ---------------------------------------------------------------------------------------

/// The recipe the seed draws for style `st`, its name (<= 8 characters, "" for a style of one).
inline int recipeOf(int st, uint32_t seed) {
	if (subCount(st) > 1)
		return subOf(st, seed);
	const int n = tune::recipeCount(st);
	return n > 1 ? static_cast<int>(hash(seed, 0x5B6E7u + static_cast<uint32_t>(st)) % static_cast<uint32_t>(n)) : 0;
}
inline const char* recipeName(int st, int r) {
	if (subCount(st) > 1)
		return subName(st, r);
	const tune::Recipe* p = tune::ownRecipe(st, r);
	return p ? p->name : "";
}
/// Whether style `st` writes a song (a peak, a close) or a riff.
inline bool singsNow(int st, uint32_t seed) {
	Voice v;
	tune::Taste t;
	tune::recipe(st, recipeOf(st, seed), v, t);
	return t.song;
}

/// The chords GEN writes on: heard (CANOPEE's, the memory or the one that sounds), else the mode: the tonic's chord,
/// all along, as the counter-melody and the derived bass have it.
inline void tunePlan(const Key& k, const Harmony& h, const HarmonyMemory* mem, int64_t beat0, int st, uint32_t seed, ChordPlan& out, int div = -1,
                     int lenSteps = 0) {
	planFor(k, h, mem, beat0, st, seed, out, div, lenSteps);
	if (out.from != PLAN_IMPLIED)
		return;
	const uint16_t m = write::chordOf(k, 0, voiceFor(st, seed).sevenths);
	for (int j = 0; j < out.beats && j < kPlanBeats; j++) {
		out.mask[j] = m;
		out.root[j] = static_cast<int8_t>(k.pc(k.root));
	}
}

/// What GEN is asked.
struct TuneAsk {
	int st = 0;
	uint32_t seed = 1;
	float variation = 0.4f, density = 0.5f;
	const HarmonyMemory* mem = nullptr;
	int64_t beat0 = 0;
	int div = -1, lenSteps = 0;   // -1, 0: the style's
	GenSet set;
	const Phrase* was = nullptr;  // the phrase KEEP reads
	char form[4] = {};            // KEEP FORM: the letters (0 = drawn)
	int law = 1;                  // (lot 25) 0: a seed of before, the same phrase
	uint32_t avoid[4] = {};       // (lot 25) the rhythms of the last GENs (rhythmId), 0 = none: left for another when there is one
};
/// (lot 25) The rhythm of a phrase's first section, the hook's: a number (0: nothing there).
template <class N>
inline uint32_t rhythmId(int n, int sec, N&& at) {
	uint32_t h = 0;
	for (int i = 0; i < n; i++)
		if (at(i) < sec)
			h = hash(h ? h : 0x2D1u, static_cast<uint32_t>(at(i)) + 1u);
	return h;
}
inline uint32_t rhythmId(const Phrase& p) {
	return rhythmId(p.count, p.length / 4 > 0 ? p.length / 4 : 1, [&](int i) { return static_cast<int>(p.n[i].start); });
}
/// GEN, a draft at a time, so that the audio thread spreads it over its blocks: begin(), step() until it says no more,
/// end(). Stopped before, end() takes the best of those written. The same ask, all its drafts: the same phrase.
struct TuneJob {
	/// `a.was` and the chords are copied: nothing of the caller is read after, but the scale (static).
	void begin(const Key& key, const Harmony& h, const TuneAsk& a) {
		using namespace tune;
		k = key;
		div = a.div;
		len = a.lenSteps;
		reads = a.was && a.was->count > 0 && (a.set.keeps(GKP_HOOK) || a.set.keeps(GKP_ENDING));
		if (reads) {  // what stays keeps its grid
			was = *a.was;
			div = was.div;
			len = was.length;
		}
		c = Ctx();
		c.st = a.st;
		c.law = a.law;
		for (int q = 0; q < 4; q++)
			avoid[q] = a.avoid[q];
		const int rec = recipeOf(a.st, a.seed);
		Taste t0;
		recipe(a.st, rec, c.v, t0);
		plan = ChordPlan();
		tunePlan(k, h, a.mem, a.beat0, a.st, a.seed, plan, writesSixteenths(c.v, a.st, div, len, a.density) ? 1 : div, len);
		makeCtx(c, k, plan, a.st, rec, a.variation, a.density, a.set, div, len);
		c.T.repeat = unit(c.T.repeat - 0.5f * (c.var - 0.4f));
		c.was = reads ? &was : nullptr;
		if (a.set.keeps(GKP_FORM) && a.form[0])
			for (int j = 0; j < 4; j++)
				c.form[j] = a.form[j];
		base = hash(a.seed, 0x7E11u + static_cast<uint32_t>(a.st));
		sparse = c.T.fam == FM_SLOW || c.div >= 3;
		drafts = nb = 0;
		clean = false;
	}
	/// One draft written and judged. False: enough.
	bool step() {
		using namespace tune;
		if (drafts >= (clean ? kDrafts : kDraftsMost))
			return false;
		Line L;
		Hook hk;
		int16_t lens[kMaxNotes];
		TNote t[kMaxNotes];
		compose(c, hash(base, static_cast<uint32_t>(drafts)), L, lens, hk);
		int m = 0;
		const int end = len > 0 && len < c.len ? len : c.len;
		for (int q = 0; q < L.c; q++)
			if (L.n[q].at < end) {
				t[m].at = L.n[q].at;
				t[m].len = lens[q];
				t[m++].deg = L.n[q].deg;
			}
		TuneStats s;
		measureNotes(t, m, end, c.stT, k, plan, s);
		const int f = m ? failsOf(s, c.T, sparse) : 15;
		clean = clean || f == 0;
		float w = worth(s, c, f);
		if (avoid[0] | avoid[1] | avoid[2] | avoid[3]) {  // (lot 25) the rhythm of one of the last four GENs: under the others
			const uint32_t id = rhythmId(m, c.sec, [&](int i) { return static_cast<int>(t[i].at); });
			for (uint32_t x : avoid)
				if (x && x == id) {
					w -= 4.f;
					break;
				}
		}
		int at = nb < kBest ? nb++ : (w > bw[kBest - 1] ? kBest - 1 : -1);
		if (at >= 0) {
			while (at > 0 && bw[at - 1] < w) {
				bw[at] = bw[at - 1];
				best[at] = best[at - 1];
				at--;
			}
			bw[at] = w;
			best[at] = drafts;
		}
		drafts++;
		return drafts < (clean ? kDrafts : kDraftsMost);
	}
	/// One of the best, dressed. True: a phrase written. `form`: the letters it has.
	bool end(Phrase& out, char* form = nullptr) {
		using namespace tune;
		if (!nb)
			step();
		float w[kBest] = {};
		for (int q = 0; q < nb; q++)
			w[q] = bw[0] - bw[q] < 1.5f ? std::exp(-1.2f * (bw[0] - bw[q])) : 0.f;
		Rng pick(hash(base, 0x9111u));
		const uint32_t ds = hash(base, static_cast<uint32_t>(best[roulette(w, pick)]));
		Line L;
		Hook hk;
		int16_t lens[kMaxNotes];
		compose(c, ds, L, lens, hk);
		dress(c, ds, L, lens, out);
		if (form)
			for (int j = 0; j < 4; j++)
				form[j] = L.letter[j];
		if (len > 0 && len < c.len) {  // a Length that is not four sections: cut
			int m = 0;
			for (int i = 0; i < out.count; i++)
				if (out.n[i].start < len)
					out.n[m++] = out.n[i];
			out.count = static_cast<uint8_t>(m);
			out.length = static_cast<uint8_t>(len);
		}
		if (reads && c.set.keeps(GKP_HOOK))
			putBack(was, 0, c.sec, out);
		if (reads && c.set.keeps(GKP_ENDING))
			putBack(was, 3 * c.sec, kMaxSteps, out);
		out.fit();
		if (!reads)
			resolveChroma(out, k);
		return out.count > 0;
	}
	int drafts = 0;

private:
	static constexpr int kBest = 4;
	tune::Ctx c;
	Key k;
	ChordPlan plan;
	Phrase was;
	uint32_t base = 0;
	int div = -1, len = 0, nb = 0;
	bool reads = false, sparse = false, clean = false;
	int best[kBest] = {};
	float bw[kBest] = {};
	uint32_t avoid[4] = {};
};
/// GEN at once: true = a phrase written. `form`: the letters it has.
inline bool genTune(Phrase& out, const Key& k, const Harmony& h, const TuneAsk& a, char* form = nullptr) {
	TuneJob j;
	j.begin(k, h, a);
	while (j.step()) {
	}
	return j.end(out, form);
}

/// The openings of the last GENs: a seed that says one of them again is passed over (Core, a seed not asked).
struct TuneMemory {
	static constexpr int kKept = 6;
	struct Opening {
		uint32_t on = 0;
		int8_t iv[12] = {};
		int8_t n = 0;
	};
	Opening o[kKept];
	int at = 0, count = 0;
	uint32_t rhythm[4] = {};  // (lot 25) the rhythms of the last four (TuneAsk::avoid)
	int rhythmAt = 0;
	static Opening of(const Phrase& ph) {
		Opening r;
		const int sec = ph.length / 4 > 0 ? ph.length / 4 : 1;
		for (int i = 0; i < ph.count && ph.n[i].start < sec; i++) {
			if (ph.n[i].start < 32)
				r.on |= 1u << ph.n[i].start;
			if (i && r.n < 12)
				r.iv[r.n++] = static_cast<int8_t>(ph.n[i].degree - ph.n[i - 1].degree);
		}
		return r;
	}
	static float alike(const Opening& a, const Opening& b) {
		int both = 0, any = 0;
		for (int s = 0; s < 32; s++) {
			both += ((a.on & b.on) >> s) & 1u;
			any += ((a.on | b.on) >> s) & 1u;
		}
		const int m = a.n > b.n ? a.n : b.n;
		int same = 0;
		for (int i = 0; i < a.n && i < b.n; i++)
			same += a.iv[i] == b.iv[i];
		return 0.5f * (any ? static_cast<float>(both) / static_cast<float>(any) : 1.f) + 0.5f * (m ? static_cast<float>(same) / static_cast<float>(m) : 1.f);
	}
	bool near(const Phrase& ph, float most = 0.8f) const {
		const Opening x = of(ph);
		for (int i = 0; i < count; i++)
			if (alike(o[i], x) > most)
				return true;
		return false;
	}
	void keep(const Phrase& ph) {
		rhythm[rhythmAt] = rhythmId(ph);
		rhythmAt = (rhythmAt + 1) % 4;
		o[at] = of(ph);
		at = (at + 1) % kKept;
		count = count < kKept ? count + 1 : kKept;
	}
};

}  // namespace chant
