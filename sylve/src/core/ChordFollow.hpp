#pragma once
// (2026-11-05) wave 3, #11: A BASS LINE THAT FOLLOWS THE CHORDS. Pure C++17,
// no Rack header (tests/test_chord_follow.cpp).
//
// CANOPEE (and a Push Chords) publish the chord that sounds on the harmony
// bus (core/HarmonyLink.hpp: its notes as a mask of pitch classes, its root).
// RACINE reads it (Device > PAS 4/4, encoders 5 and 6: CHORDS and FROM) and,
// at each note its steps decide, moves the note:
//   OFF     as ever (the default: an old patch plays as it did);
//   ROOT    the line keeps its shape and moves in the mood so that its root
//           lands on the chord's root, the nearest way (A minor, chord F: the
//           line goes two degrees down, not five up); a chord whose root is
//           not in the mood moves it by semitones;
//   TONES   ROOT, then each note onto the nearest note of the chord (the
//           lower one when two are as near): the line plays the chord's tones.
//   (PEDAL and STYLE: see the enum.)
// No chord heard (nobody publishes, or a silence with no chord kept): the line
// as it is. FROM: AUTO (CANOPEE when there is one, else a Push Chords, else
// the first one publishing), CANOPEE, CHORDS.
#include "../theory/Theory.hpp"

#include <cstdint>
#include <cstdio>

namespace core {

// (lot 0812B, C3) Two more, after the three of before (the numbers saved stay):
//   PEDAL   the line as written, its root held under the chords (the pedal of
//           the dark psy: i under bII); only a note that grinds a half step
//           against the chord, and is not its root, goes onto the chord;
//   STYLE   PEDAL, ROOT or TONES as GEN's style wants it (the machine says
//           which: genChordMode); a new RACINE / SPORE starts there.
enum ChordFollowMode { CF_OFF, CF_ROOT, CF_TONES, CF_PEDAL, CF_STYLE, CF_COUNT };
constexpr const char* kChordFollowNames[CF_COUNT] = {"OFF", "ROOT", "TONES", "PEDAL", "STYLE"};
enum ChordSource { CS_AUTO, CS_CANOPEE, CS_CHORDS, CS_COUNT };
constexpr const char* kChordSourceNames[CS_COUNT] = {"AUTO", "CANOPEE", "CHORDS"};

/// The chord the follower hears now.
struct ChordNow {
	bool on = false;    // a chord is heard
	uint16_t mask = 0;  // bit n: pitch class n
	int root = 0;       // 0..11
	int nextRoot = -1;  // (corr2 rythme, R8) the next chord's root (HarmonyFrame::nextRootPc), -1 = unknown
};

/// (corr2 rythme, R8, contract 4) The next chord's root a harmony frame carries
/// (HarmonyFrame::nextRootPc, the melodie lot's field), -1 when the frame has none.
template <class F>
auto harmonyNextRoot(const F& f, int) -> decltype(static_cast<int>(f.nextRootPc)) {
	return static_cast<int>(f.nextRootPc);
}
template <class F>
int harmonyNextRoot(const F&, long) {
	return -1;
}


/// The degree of `s` (from `coreRoot`) that is pitch class `chordRoot`, -1 = none.
inline int chordDegreeOf(const theory::Scale& s, int coreRoot, int chordRoot) {
	int rel = theory::floorMod(chordRoot - coreRoot, 12);
	for (int d = 0; d < s.size; d++)
		if (s.semis[d] == rel)
			return d;
	return -1;
}

/// The nearest pitch to `semis` whose class is in `mask` (the lower one on a
/// tie); `semis` itself when the mask is empty.
inline int chordSnap(int semis, uint16_t mask) {
	if (!(mask & 0xFFF))
		return semis;
	for (int d = 0; d <= 6; d++) {
		if ((mask >> theory::floorMod(semis - d, 12)) & 1u)
			return semis - d;
		if ((mask >> theory::floorMod(semis + d, 12)) & 1u)
			return semis + d;
	}
	return semis;
}

/// A step's note in semitones (0 = C4, RACINE's stepVolts * 12), following the
/// chord as `mode` says.
inline int chordFollowSemis(const theory::Scale& s, int root, int degree, int octave, int transpose, int mode, const ChordNow& ch) {
	int r = theory::floorMod(root, 12);
	int base = r + theory::degreeToSemitone(s, degree + transpose) + 12 * octave - 36;
	if (mode <= CF_OFF || mode >= CF_COUNT || !ch.on || !(ch.mask & 0xFFF))
		return base;
	if (mode == CF_PEDAL) {  // (lot 0812B) the root held; a note that grinds onto the chord
		int pc = theory::floorMod(base, 12);
		if (pc == r || ((ch.mask >> pc) & 1u))
			return base;
		bool grinds = ((ch.mask >> theory::floorMod(pc + 1, 12)) & 1u) || ((ch.mask >> theory::floorMod(pc - 1, 12)) & 1u);
		return grinds ? chordSnap(base, ch.mask) : base;
	}
	int semis;
	int d = chordDegreeOf(s, r, ch.root);
	if (d >= 0) {
		// The nearest way: up when the chord's root is at most a tritone up.
		int shift = s.semis[d] <= 6 ? d : d - s.size;
		semis = r + theory::degreeToSemitone(s, degree + transpose + shift) + 12 * octave - 36;
	}
	else {
		int off = theory::floorMod(ch.root - r, 12);
		if (off > 6)
			off -= 12;
		semis = base + off;
	}
	if (mode == CF_TONES)
		semis = chordSnap(semis, ch.mask);
	return semis;
}

/// (corr2 rythme, R8) A walking line's note by its place: 1 a note, 2 the fourth beat
/// (the approach); what the sequencer plays and what a
/// chord heard just after the note tunes again (RACINE / SPORE: Event::late).
inline int chordFollowWalk(int place, const theory::Scale& s, int root, int degree, int octave, int transpose, int mode, const ChordNow& ch);

/// (corr2 rythme, R8, E22) The approach note of a walking bass (the fourth beat)
/// in chord follow: its degree read against the NEXT chord (ROOT: moved onto its
/// root, no snap: the step, the half step or the fifth of the approach stay what
/// GEN wrote), when the harmony knows it; else as the other notes.
inline int chordFollowApproach(const theory::Scale& s, int root, int degree, int octave, int transpose, int mode, const ChordNow& ch) {
	if (mode <= CF_OFF || mode >= CF_COUNT || !ch.on || ch.nextRoot < 0 || ch.nextRoot > 11)
		return chordFollowSemis(s, root, degree, octave, transpose, mode, ch);
	ChordNow nx = ch;
	nx.root = ch.nextRoot;
	nx.mask = static_cast<uint16_t>(1u << ch.nextRoot);
	return chordFollowSemis(s, root, degree, octave, transpose, CF_ROOT, nx);
}

inline int chordFollowWalk(int place, const theory::Scale& s, int root, int degree, int octave, int transpose, int mode, const ChordNow& ch) {
	return place == 2 ? chordFollowApproach(s, root, degree, octave, transpose, mode, ch) : chordFollowSemis(s, root, degree, octave, transpose, mode, ch);
}

/// The chord's name as the display writes it: "Am", "F", "Bdim", "Dsus", "Em7",
/// "Cmaj7"; "--" when none.
inline void chordName(const ChordNow& ch, char* out, size_t size) {
	if (!ch.on || !(ch.mask & 0xFFF)) {
		std::snprintf(out, size, "--");
		return;
	}
	auto has = [&](int i) { return ((ch.mask >> theory::floorMod(ch.root + i, 12)) & 1u) != 0; };
	const char* q = "";
	if (has(3) && has(6) && !has(7))
		q = "dim";
	else if (has(4) && has(8) && !has(7))
		q = "aug";
	else if (has(3))
		q = "m";
	else if (!has(4) && (has(5) || has(2)))
		q = "sus";
	const char* sev = has(10) ? "7" : has(11) ? "maj7" : "";
	std::snprintf(out, size, "%s%s%s", theory::noteName(theory::floorMod(ch.root, 12)), q, sev);
}

}  // namespace core
