#pragma once
// SPORE (lot2012 styles3): the styles of GEN that wrote too few lines, widened
// (LOT2012 ANALYSE2212B musique.md 3). Figures of the genre, not dice: each is a bar
// of sixteen ('x' a note, 'o' half of the time, '-' rarely, '.' never or so), the
// seed picks one of eight, the answer of a phrase another; and how the notes move
// over them, the seed's too. The styles not named here draw what they drew.
// Included inside namespace spore by Generator.hpp.

namespace genwide {

inline float weight(char c) { return c == 'x' ? 0.97f : c == 'o' ? 0.5f : c == '-' ? 0.12f : 0.f; }

/// SYNTH (synthwave): the eighths; their pickup; the gallop; the sixteenths of the
/// sequencer; the sixteenths of the last beats; the 3-3-2 pushed; the half gallop; the
/// eighths that open into sixteenths.
constexpr const char* kSynth[8] = {"x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.x.xo", "x.xxx.xxx.xxx.xx", "xxxxxxxxxxxxxxxx",
                                   "x.x.x.xxx.x.xoxx", "x..x..x.x..x..xo", "x.xxx.x.x.xxx.x.", "x.x.x.x.x.x.xxxx"};
/// Its notes, an eighth each: 0 the root, 1 the root's octave, 2 the third, 3 the fifth,
/// 4 a note of the style's dice (the pickup).
constexpr int kSynthNotes = 9;
constexpr int8_t kSynthLine[kSynthNotes][8] = {
	{0, 0, 0, 0, 0, 0, 0, 4},  // the root, the pickup
	{0, 1, 0, 1, 0, 1, 0, 1},  // the octaves
	{0, 0, 0, 1, 0, 0, 0, 1},  // the octave on the "and" of 2 and 4
	{0, 0, 0, 0, 0, 0, 3, 3},  // the fifth on the last beat
	{0, 0, 0, 0, 2, 2, 3, 3},  // climbing the chord
	{0, 0, 1, 0, 3, 0, 1, 0},  // root, octave, fifth, octave
	{0, 3, 1, 3, 0, 3, 1, 3},  // the arpeggio of the sequencer
	{0, 0, 0, 2, 0, 0, 3, 2},  // the third and the fifth, answering
	{0, 0, 3, 3, 1, 1, 3, 2},  // up to the octave and back
};

/// TECHNO: one or two notes that turn: 0 the root, 1 its octave, 2 the line's colour.
/// Over the two beats of its figure, and what the second half of the bar takes.
constexpr int kTechnoLines = 8;
constexpr int8_t kTechno[kTechnoLines][8] = {
	{0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 0, 0, 0, 1, 0}, {0, 0, 0, 2, 0, 0, 2, 0}, {0, 0, 0, 0, 0, 0, 2, 2},
	{0, 0, 2, 0, 0, 0, 0, 1}, {0, 0, 0, 1, 0, 0, 2, 0}, {0, 2, 0, 0, 0, 2, 0, 0}, {0, 0, 0, 0, 2, 2, 2, 2}};
/// AMBIENT (the lead): one to three long notes: alone; on 3; pushed; three; the late one.
constexpr const char* kAmbient[8] = {"x..............-", "x.......x.......", "x.........x.....", "x.....x.........",
                                     "x...........x...", "x.....x...x.....", "....x.......x...", "x.......x.....x."};

}  // namespace genwide
