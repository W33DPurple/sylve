#pragma once
// (souris) The name of a chord from its notes, for the panels: "Am7", "Fmaj9", "C/E".
// nameChord() is a pure function of the MIDI notes: the lowest is the bass; octaves and doubled notes count
// once. A chord known on its bass wins (C E G A = C6, A C E G = Am7); else the first of the list below on
// another note, written "chord/bass"; else false: the notes alone say it. (ChordFollow.hpp's chordName() is
// another thing: the short name of a chord whose root is known.) Checked by app/tests/chord_check.cpp.
#include <cstdint>
#include <cstdio>

namespace core {

/// "Bb" or "A#".
inline const char* pitchName(int pc, bool flats) {
	static const char* const kSharp[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
	static const char* const kFlat[12] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
	return (flats ? kFlat : kSharp)[((pc % 12) + 12) % 12];
}

/// Is a scale (its semitones above `root`) written with flats: the spelling that uses the fewest letters
/// twice (D minor: A Bb, not A A#). As many: sharps.
inline bool scaleFlats(const int* semis, int size, int root) {
	int twice[2] = {0, 0};
	for (int f = 0; f < 2; f++) {
		int letter[7] = {};
		for (int i = 0; i < size; i++)
			if (letter[pitchName(root + semis[i], f == 1)[0] - 'A']++ > 0)
				twice[f]++;
	}
	return twice[1] < twice[0];
}

struct ChordShape {
	uint16_t mask;  // bit n = the note n semitones above the root
	const char* name;
};
constexpr uint16_t chordMask(int a, int b, int c = 0, int d = 0, int e = 0) {
	return static_cast<uint16_t>(1u | 1u << a | 1u << b | 1u << c | 1u << d | 1u << e);
}
/// The order counts when the bass is not the root: what is heard first comes first (a seventh before a
/// sixth, a sus4 before a sus2). The fifth may be missing from the sevenths and the ninths.
constexpr ChordShape kChordShapes[] = {
	{chordMask(4, 7), ""},
	{chordMask(3, 7), "m"},
	{chordMask(4, 7, 10), "7"},
	{chordMask(3, 7, 10), "m7"},
	{chordMask(4, 7, 11), "maj7"},
	{chordMask(3, 7, 11), "m(maj7)"},
	{chordMask(3, 6), "dim"},
	{chordMask(4, 8), "aug"},
	{chordMask(3, 6, 10), "m7b5"},
	{chordMask(3, 6, 9), "dim7"},
	{chordMask(4, 7, 10, 2), "9"},
	{chordMask(3, 7, 10, 2), "m9"},
	{chordMask(4, 7, 11, 2), "maj9"},
	{chordMask(4, 7, 2), "add9"},
	{chordMask(3, 7, 2), "m(add9)"},
	{chordMask(4, 10), "7"},
	{chordMask(3, 10), "m7"},
	{chordMask(4, 11), "maj7"},
	{chordMask(4, 10, 2), "9"},
	{chordMask(3, 10, 2), "m9"},
	{chordMask(4, 11, 2), "maj9"},
	{chordMask(5, 7, 10), "7sus4"},
	{chordMask(5, 7), "sus4"},
	{chordMask(2, 7), "sus2"},
	{chordMask(4, 7, 9), "6"},
	{chordMask(3, 7, 9), "m6"},
	{chordMask(7, 7), "5"},
};

/// `n` notes (MIDI; under 0 = none) into `out`. False: fewer than two pitches, or no chord of the list
/// (`out` is then empty).
inline bool nameChord(const int* notes, int n, bool flats, char* out, size_t size) {
	if (size > 0)
		out[0] = 0;
	int low = -1;
	uint32_t set = 0;
	for (int i = 0; i < n; i++) {
		if (notes[i] < 0)
			continue;
		set |= 1u << (notes[i] % 12);
		if (low < 0 || notes[i] < low)
			low = notes[i];
	}
	if (low < 0 || !(set & (set - 1)))
		return false;
	const int bass = low % 12;
	auto from = [&](int root) { return static_cast<uint16_t>((set >> root | set << (12 - root)) & 0xFFF); };
	const uint16_t own = from(bass);
	for (const ChordShape& s : kChordShapes)
		if (s.mask == own) {
			std::snprintf(out, size, "%s%s", pitchName(bass, flats), s.name);
			return true;
		}
	for (const ChordShape& s : kChordShapes)
		for (int up = 1; up < 12; up++) {
			const int root = (bass + up) % 12;
			if (((set >> root) & 1u) && from(root) == s.mask) {
				std::snprintf(out, size, "%s%s/%s", pitchName(root, flats), s.name, pitchName(bass, flats));
				return true;
			}
		}
	return false;
}

/// The names of the notes from the lowest up, each pitch once: "A C E G". Returns how many.
inline int nameNotes(const int* notes, int n, bool flats, char* out, size_t size) {
	int at = 0, count = 0, last = -1;
	uint32_t seen = 0;
	if (size > 0)
		out[0] = 0;
	for (;;) {
		int next = -1;
		for (int i = 0; i < n; i++)
			if (notes[i] > last && (next < 0 || notes[i] < next))
				next = notes[i];
		if (next < 0)
			return count;
		last = next;
		if ((seen >> (next % 12)) & 1u)
			continue;
		seen |= 1u << (next % 12);
		count++;
		if (at < static_cast<int>(size))
			at += std::snprintf(out + at, size - at, at ? " %s" : "%s", pitchName(next, flats));
	}
}

}  // namespace core
