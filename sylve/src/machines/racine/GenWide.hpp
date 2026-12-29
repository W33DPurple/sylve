#pragma once
// RACINE (lot2012 styles3): the styles of GEN that wrote too few lines, widened
// (LOT2012 ANALYSE2212B musique.md 3). Figures of the genre, not dice: each is a bar
// of sixteen ('x' a note, 'o' half of the time, '-' rarely, '.' never or so), the
// seed picks one of eight, the answer of a phrase another; and how the notes move
// over them, the seed's too. The styles not named here draw what they drew.
// Included inside namespace racine by Generator.hpp.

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

/// REESE: long notes, where the second (and third) starts; alone, on 3, on the "and" of
/// 3, on 4, pushed before the next bar...
constexpr const char* kReese[8] = {"x.......x.......", "x..............-", "x.........x.....", "x...........x...",
                                   "x.....x.........", "x.......x...x...", "x.............x.", "x.....x...x.....", };
/// HARDSTYL: the reverse bass, always between the kicks: the off-beat; rolled; doubled on
/// one beat or another; the three sixteenths at the end.
constexpr const char* kHardstyle[8] = {"..x...x...x...x.", "..xx..xx..xx..xx", "..x...x...x...xx", "..x...xx..x...xx",
                                       "..x...x...xx..xx", "..x...x...x..xxx", "..xx..x...xx..x.", ".xx..xx..xx..xx."};
/// Its four beats' notes: 0 the root, 1 and 2 the line's two other notes.
constexpr int8_t kHardLine[6][4] = {{0, 0, 0, 0}, {0, 0, 0, 1}, {0, 0, 1, 1}, {0, 1, 0, 2}, {0, 0, 1, 2}, {0, 1, 2, 1}};

/// CLASSIC. The pedal and the broken chord: eighths; the run at the end; the dactyl
/// (long, short, short); sixteenths; eighths that rest on the half bar; three and rest.
constexpr const char* kClassicEven[6] = {"x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.xxxx", "x.xxx.xxx.xxx.xx", "xxxxxxxxxxxxxxxx",
                                         "x.x.x.x.x.x.x...", "x.x.x...x.x.x..."};
/// The continuo's four more (after GenStyles9.hpp's six).
constexpr const char* kClassicWalk[4] = {"x...x.x.x.x.x...", "x.....x.x...x...", "x...x...x.......", "x.x.x...x.x.x..."};
/// The broken chord's order (0 the root, 1 the third, 2 the fifth, 3 the octave).
constexpr int8_t kBroken[6][4] = {{0, 2, 1, 2}, {0, 1, 2, 1}, {0, 2, 3, 2}, {0, 1, 2, 3}, {0, 2, 1, 3}, {0, 3, 2, 1}};
/// The chord of the second half of the bar and of its last beat (degrees): I, IV, V.
constexpr int8_t kCadence[5][2] = {{0, 0}, {0, 4}, {4, 4}, {3, 4}, {4, 0}};

/// LATIN: six more after the tumbao, the bossa, the cumbia and the son's 3-3-2
/// (GenStyles9.hpp): the clave 3-2 played; the tumbao and the sixteenth that pushes it;
/// the guaracha; the montuno's eighths; the cha-cha; the timba's off-beats.
constexpr const char* kLatin[6] = {"x..x..x.....x...", "......x....ox..x", "x...x.x.....x.x.", "..x.x.x...x.x.x.",
                                   "x.....x...x.x.x.", "...x..x...x.x..o"};
/// Its notes off the one and the four: 0 the fifth most of the time (the tumbao), 1 the
/// third then the fifth, 2 the fifth then the octave, 3 the montuno (root, third, fifth,
/// octave in turn), 4 the fourth and the fifth.
constexpr int kLatinModes = 5;

/// (lot 24) MORE FIGURES, after the eight of a style, for the draws of a new machine (its drawLaw): the
/// styles that came back on the same rhythm (SYNTH 15 of them in 40 draws, REESE, LATIN and DARKPSY 18,
/// BOUNCE 19, GOA 22, KWAITO 23). REESE's are where its long notes start.
constexpr int kMore = 4;
constexpr const char* kMoreSynth[kMore] = {"x.xxx.x.x.x.x.xx", "x..xx.x.x..xx.x.", "x.xx.xx.x.xx.xx.", "xx.xxx.xxx.xx.xx"};
constexpr const char* kMoreReese[kMore] = {"x..x............", "x.......x.....x.", "x...........x.x.", "x.....x.......x."};
constexpr const char* kMoreDarkpsy[kMore] = {".x.x.xxx.x.x.xxx", ".xxx.x.x.xxx.xx.", "..xx.xxx..xx.x.x", ".xx..xxx.xx..xxx"};
constexpr const char* kMoreBounce[kMore] = {"..x...x..xx...x.", "..xx..x...xx..x.", "..x..xx...x..xx.", "..x...x...x.x.x."};
constexpr const char* kMoreGoa[kMore] = {"x.xxx.xxx.xxxxx.", "xxx.xx.xxx.xx.xx", "x.xx.xxxx.xx.xxx", ".xx.xxx..xx.xxxx"};
constexpr const char* kMoreLatin[kMore] = {"x..x..x...x.x...", "x.....x.x...x.x.", "...x..x....x..x.", "x..x...x..x.x..."};
constexpr const char* kMoreKwaito[kMore] = {"....x..x....x.x.", "..x..x....x..x..", "x.....x...x..x..", "..x.......x..xx."};

}  // namespace genwide
