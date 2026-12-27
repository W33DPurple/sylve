#pragma once
// Music theory the user does not have: moods and scales, degrees, chord
// builders, voice leading and quantization. Pure C++17, no Rack dependency,
// covered by tests/test_theory.cpp.
//
// Conventions: pitches are integer semitones with 0 = C4 (0 V in Rack's
// 1 V/oct). "Scale degree" is 0-based (0 = I). Degrees beyond the scale
// size wrap to the next octave, so degree 7 of a 7-note scale is the root
// one octave up.

#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>

namespace theory {

constexpr int kMaxScaleSize = 12;
constexpr int kMaxChordSize = 6;

/// The scales, eight a page (the Scales page of the Push). Page 0 is the eight
/// moods of before: a patch holds the INDEX of its scale, so nothing is ever
/// inserted or moved; a new scale goes at the end.
constexpr int kScalesPerPage = 8;
constexpr int kScalePages = 6;
constexpr int kFirstMoods = kScalesPerPage;
constexpr int kMoodCount = kScalePages * kScalesPerPage;

struct Scale {
	const char* name;   // the name shown to the user (<= 8 chars)
	const char* mode;   // the theory name (<= 17 chars: a block of the Push's display)
	int size;
	int semis[kMaxScaleSize];  // ascending, semis[0] = 0
	uint8_t padColor;          // push::PushColor index on the Scales page
	/// Chords are every other step of the scale (stacked thirds): the scales of
	/// seven notes, and the five notes of Floating, as they always were. Else
	/// their notes are chosen by interval (chordSteps()).
	bool stacked;
	uint8_t page = 0;   // the page of the Scales page it is on (filled below)
	uint8_t frame = 0;  // frameOf(): an index of the list (filled below)
};

namespace detail {
constexpr Scale kList[kMoodCount] = {
	// MOODS: the order of the eight never changes.
	{"Bright",   "major",             7, {0, 2, 4, 5, 7, 9, 11}, 13, true},  // Yellow
	{"Warm",     "mixolydian",        7, {0, 2, 4, 5, 7, 9, 10}, 9, true},   // Amber
	{"Dreamy",   "lydian",            7, {0, 2, 4, 6, 7, 9, 11}, 37, true},  // Sky
	{"Floating", "major pentatonic",  5, {0, 2, 4, 7, 9}, 33, true},         // Cyan
	{"Sad",      "natural minor",     7, {0, 2, 3, 5, 7, 8, 10}, 45, true},  // Blue
	{"Dark",     "phrygian",          7, {0, 1, 3, 5, 7, 8, 10}, 49, true},  // Orchid
	{"Tense",    "harmonic minor",    7, {0, 2, 3, 5, 7, 8, 11}, 5, true},   // Red
	{"Old",      "dorian",            7, {0, 2, 3, 5, 7, 9, 10}, 21, true},  // Green
	// MODES: locrian, the melodic minor and its modes.
	{"Locrian",  "locrian",           7, {0, 1, 3, 5, 6, 8, 10}, 49, true},
	{"Mel Min",  "melodic minor",     7, {0, 2, 3, 5, 7, 9, 11}, 45, true},
	{"Dor b2",   "dorian b2",         7, {0, 1, 3, 5, 7, 9, 10}, 21, true},
	{"Lyd Aug",  "lydian augmented",  7, {0, 2, 4, 6, 8, 9, 11}, 33, true},
	{"Lyd Dom",  "lydian dominant",   7, {0, 2, 4, 6, 7, 9, 10}, 37, true},
	{"Mixo b6",  "mixolydian b6",     7, {0, 2, 4, 5, 7, 8, 10}, 9, true},
	{"Loc n2",   "locrian nat. 2",    7, {0, 2, 3, 5, 6, 8, 10}, 5, true},
	{"SupLocr",  "super locrian",     7, {0, 1, 3, 4, 6, 8, 10}, 13, true},
	// HARMONIC: the seven notes with an augmented second, the Neapolitans.
	{"Harm Maj", "harmonic major",    7, {0, 2, 4, 5, 7, 8, 11}, 13, true},
	{"Dbl Harm", "double harmonic",   7, {0, 1, 4, 5, 7, 8, 11}, 9, true},
	{"Phry Dom", "phrygian dominant", 7, {0, 1, 4, 5, 7, 8, 10}, 5, true},
	{"Ukr Dor",  "ukrainian dorian",  7, {0, 2, 3, 6, 7, 9, 10}, 21, true},
	{"Hung Min", "hungarian minor",   7, {0, 2, 3, 6, 7, 8, 11}, 45, true},
	{"Hung Maj", "hungarian major",   7, {0, 3, 4, 6, 7, 9, 10}, 33, true},
	{"Neap Min", "neapolitan minor",  7, {0, 1, 3, 5, 7, 8, 11}, 49, true},
	{"Neap Maj", "neapolitan major",  7, {0, 1, 3, 5, 7, 9, 11}, 37, true},
	// BLUES: the pentatonics, the blues, the bebops.
	{"Min Pent", "minor pentatonic",  5, {0, 3, 5, 7, 10}, 45, false},
	{"Egyptian", "susp. pentatonic",  5, {0, 2, 5, 7, 10}, 13, false},
	{"Man Gong", "man gong pent.",    5, {0, 3, 5, 8, 10}, 49, false},
	{"Min Blue", "minor blues",       6, {0, 3, 5, 6, 7, 10}, 37, false},
	{"Maj Blue", "major blues",       6, {0, 2, 3, 4, 7, 9}, 33, false},
	{"Bop Dom",  "bebop dominant",    8, {0, 2, 4, 5, 7, 9, 10, 11}, 9, false},
	{"Bop Maj",  "bebop major",       8, {0, 2, 4, 5, 7, 8, 9, 11}, 21, false},
	{"Bop Min",  "bebop melodic min", 8, {0, 2, 3, 5, 7, 8, 9, 11}, 5, false},
	// WORLD
	{"Hirajosh", "hirajoshi",         5, {0, 2, 3, 7, 8}, 45, false},
	{"In-Sen",   "in-sen",            5, {0, 1, 5, 7, 10}, 49, false},
	{"Iwato",    "iwato",             5, {0, 1, 5, 6, 10}, 5, false},
	{"Kumoi",    "kumoi",             5, {0, 2, 3, 7, 9}, 33, false},
	{"Yo",       "yo / ritsu",        5, {0, 2, 5, 7, 9}, 21, false},
	{"Pelog",    "pelog (6 notes)",   6, {0, 1, 3, 4, 7, 8}, 13, false},
	{"Persian",  "persian",           7, {0, 1, 4, 5, 6, 8, 11}, 9, true},
	{"Spanish",  "spanish (8 notes)", 8, {0, 1, 3, 4, 5, 6, 8, 10}, 37, false},
	// MODERN: the symmetric scales, then Scriabin's and Verdi's.
	{"Chromat",  "chromatic",         12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, 13, false},
	{"Whole",    "whole tone",        6, {0, 2, 4, 6, 8, 10}, 37, false},
	{"Dim H-W",  "half-whole dim.",   8, {0, 1, 3, 4, 6, 7, 9, 10}, 5, false},
	{"Dim W-H",  "whole-half dim.",   8, {0, 2, 3, 5, 6, 8, 9, 11}, 49, false},
	{"Augment",  "augmented",         6, {0, 3, 4, 7, 8, 11}, 33, false},
	{"Tritone",  "tritone scale",     6, {0, 1, 4, 6, 7, 10}, 9, false},
	{"Prometh",  "prometheus",        6, {0, 2, 4, 6, 9, 10}, 21, false},
	{"Enigma",   "enigmatic",         7, {0, 1, 4, 6, 8, 10, 11}, 45, true},
};
struct Library {
	Scale scale[kMoodCount];
};
/// The list with, for each scale, its page and the seven notes to think in
/// when it has not seven: the mood of seven notes that holds the most of its
/// notes (the first one when several do: Bright for Floating, as before).
constexpr Library makeLibrary() {
	Library lib{};
	for (int i = 0; i < kMoodCount; i++) {
		Scale s = kList[i];
		s.page = static_cast<uint8_t>(i / kScalesPerPage);
		s.frame = static_cast<uint8_t>(i);
		int most = -1;
		for (int m = 0; s.size != 7 && m < kFirstMoods; m++) {
			if (kList[m].size != 7)
				continue;
			int n = 0;
			for (int a = 0; a < s.size; a++)
				for (int b = 0; b < 7; b++)
					n += s.semis[a] == kList[m].semis[b] ? 1 : 0;
			if (n > most) {
				most = n;
				s.frame = static_cast<uint8_t>(m);
			}
		}
		lib.scale[i] = s;
	}
	return lib;
}
inline constexpr Library kLibrary = makeLibrary();
}  // namespace detail

/// The scale of an index: the 8 moods first, then the pages of the library. An
/// index out of the list (a patch edited by hand) is the nearest end of it.
inline const Scale& mood(int index) {
	index = std::clamp(index, 0, kMoodCount - 1);
	return detail::kLibrary.scale[index];
}
/// The name of a page of scales (<= 8 chars).
inline const char* scalePageName(int page) {
	static const char* const kNames[kScalePages] = {"MOODS", "MODES", "HARMONIC", "BLUES", "WORLD", "MODERN"};
	return kNames[std::clamp(page, 0, kScalePages - 1)];
}

inline const char* noteName(int pitchClass) {
	static const char* kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
	return kNames[((pitchClass % 12) + 12) % 12];
}

/// True for the black keys of a piano octave.
inline bool isBlackKey(int pitchClass) {
	int pc = ((pitchClass % 12) + 12) % 12;
	return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

inline int floorDiv(int a, int b) {
	int q = a / b;
	if ((a % b != 0) && ((a < 0) != (b < 0)))
		q--;
	return q;
}
inline int floorMod(int a, int b) {
	return a - floorDiv(a, b) * b;
}

/// Semitone of `degree` of the scale, relative to the root (degree 0 = 0).
/// Negative degrees and degrees >= size wrap by octaves.
inline int degreeToSemitone(const Scale& s, int degree) {
	int oct = floorDiv(degree, s.size);
	int d = floorMod(degree, s.size);
	return oct * 12 + s.semis[d];
}

/// Absolute pitch (semitones from C4) of a scale degree with a root.
inline int degreePitch(const Scale& s, int root, int degree, int octave = 0) {
	return root + degreeToSemitone(s, degree) + 12 * octave;
}

/// Is this pitch in the scale?
inline bool inScale(const Scale& s, int root, int pitch) {
	int pc = floorMod(pitch - root, 12);
	for (int i = 0; i < s.size; i++)
		if (s.semis[i] == pc)
			return true;
	return false;
}

/// Nearest scale pitch to `pitch` (ties resolve downward).
inline int quantize(const Scale& s, int root, int pitch) {
	if (inScale(s, root, pitch))
		return pitch;
	for (int d = 1; d <= 6; d++) {
		if (inScale(s, root, pitch - d))
			return pitch - d;
		if (inScale(s, root, pitch + d))
			return pitch + d;
	}
	return pitch;
}

/// Scale degree (may be negative or >= size) of a pitch that is in the scale;
/// for out-of-scale pitches the degree of the quantized pitch.
inline int pitchToDegree(const Scale& s, int root, int pitch) {
	int q = quantize(s, root, pitch);
	int rel = q - root;
	int oct = floorDiv(rel, 12);
	int pc = floorMod(rel, 12);
	for (int i = 0; i < s.size; i++)
		if (s.semis[i] == pc)
			return oct * s.size + i;
	return oct * s.size;
}

/// Quantize a 1 V/oct voltage to the mood. Returns volts.
inline float quantizeVolts(const Scale& s, int root, float volts) {
	int semi = static_cast<int>(std::lround(volts * 12.f));
	return quantize(s, root, semi) / 12.f;
}

/// Does the scale have a note `semis` above its root?
inline bool hasSemis(const Scale& s, int semis) {
	for (int i = 0; i < s.size; i++)
		if (s.semis[i] == semis)
			return true;
	return false;
}
/// The semitones of the scale's third above its root: 4 or 3, 0 when it has
/// none. With both, seven notes say it themselves (their third note), the
/// others have the major one (the 3 of a major blues is the blue note).
inline int thirdOf(const Scale& s) {
	if (s.size == 7 && (s.semis[2] == 3 || s.semis[2] == 4))
		return s.semis[2];
	return hasSemis(s, 4) ? 4 : hasSemis(s, 3) ? 3 : 0;
}
/// Degree `degree` (any octave) is the perfect fifth of the root.
inline bool isFifth(const Scale& s, int degree) { return s.semis[floorMod(degree, s.size)] == 7; }
/// ... is the third or the perfect fifth: the keys the keyboards show dim.
inline bool isThirdOrFifth(const Scale& s, int degree) {
	int semis = s.semis[floorMod(degree, s.size)];
	return semis == 7 || (semis != 0 && semis == thirdOf(s));
}

/// Seven notes to think in for a scale that has not seven (CHANT's degrees,
/// the progressions written I .. VII): the scale itself when it has seven.
inline const Scale& frameOf(const Scale& s) { return s.size == 7 ? s : mood(s.frame); }
/// The degree of the scale nearest to degree `d` (0 = I .. 6 = VII, more =
/// the octaves above) of a progression written for seven notes. The same one
/// for the scales whose chords are stacked (the moods of before).
inline int progressionDegree(const Scale& s, int d) {
	return s.stacked ? d : pitchToDegree(s, 0, degreeToSemitone(frameOf(s), d));
}
/// "IV", "VIII", "II+" (the octave above): degree `degree` (0 or more).
inline void degreeName(const Scale& s, int degree, char* out, size_t size) {
	static const char* const kRoman[kMaxScaleSize] = {"I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII"};
	std::snprintf(out, size, "%s%s", kRoman[floorMod(degree, s.size)], degree >= s.size ? "+" : "");
}
/// The notes of the scale from its root, "A B C D E F G": whole names, as many
/// as `width` characters hold, from note `from` on. Returns the next note to
/// write (s.size at the end): a long scale takes two lines.
inline int notesText(const Scale& s, int root, int from, int width, char* out, size_t size) {
	size_t at = 0;
	if (size)
		out[0] = 0;
	int i = from;
	for (; i < s.size; i++) {
		const char* n = noteName(root + s.semis[i]);
		size_t need = std::strlen(n) + (at ? 1 : 0);
		if (at + need > static_cast<size_t>(width) || at + need + 1 > size)
			break;
		at += static_cast<size_t>(std::snprintf(out + at, size - at, "%s%s", at ? " " : "", n));
	}
	return i;
}

// ---------------------------------------------------------------------------
// Chords
// ---------------------------------------------------------------------------

enum class ChordFlavor : uint8_t {
	Basic,   // triad, close position
	Wide,    // triad spread over two octaves
	Low,     // triad an octave down
	High,    // triad an octave up
	Seventh, // 1 3 5 7
	Ninth,   // 1 3 5 7 9
	Sus,     // 1 4 5 (sus4)
	Sparse,  // 1 5 (two notes)
	Count,   // the eight of the pads (rows of Push Chords, 3 bits): their notes in the scale
	// (corr melodie, M3) the colours of jazz, after the eight (a patch of before never holds
	// them). Out of the scale where the colour wants it: the 6th and 9th major, the
	// dominant's major third and minor 7th whatever the degree's own are.
	Sixth = Count,  // 1 3 5 6 (the major 6th over the degree's triad: 6, or m6 on a minor degree)
	MinorSixth,     // 1 b3 5 6 (m6 on any degree)
	SixNine,        // 1 3 5 6 9 (6/9)
	Thirteenth,     // 1 3 7 9 13 (the 7th of the degree; no 5th)
	Dom7,           // 1 3 5 b7 (the dominant: V7 in the natural minor, V/V, V/ii)
	Alt,            // 1 3 b7 b9 #9 #5 (7alt)
	CountAll,
};
/// (corr melodie, M3) Is flavour `f` one of the colours whose notes may leave the scale?
constexpr bool flavorChromatic(int f) { return f >= static_cast<int>(ChordFlavor::Count) && f != static_cast<int>(ChordFlavor::Thirteenth); }

inline const char* flavorName(ChordFlavor f) {
	switch (f) {
		case ChordFlavor::Basic: return "Basic";
		case ChordFlavor::Wide: return "Wide";
		case ChordFlavor::Low: return "Low";
		case ChordFlavor::High: return "High";
		case ChordFlavor::Seventh: return "7th";
		case ChordFlavor::Ninth: return "9th";
		case ChordFlavor::Sus: return "Sus";
		case ChordFlavor::Sparse: return "Sparse";
		case ChordFlavor::Sixth: return "6";
		case ChordFlavor::MinorSixth: return "m6";
		case ChordFlavor::SixNine: return "6/9";
		case ChordFlavor::Thirteenth: return "13";
		case ChordFlavor::Dom7: return "7";
		case ChordFlavor::Alt: return "7alt";
		default: return "";
	}
}

struct Chord {
	int size = 0;
	int pitches[kMaxChordSize];  // absolute semitones, ascending
	int root = 0;                // absolute root pitch

	void add(int p) {
		if (size < kMaxChordSize)
			pitches[size++] = p;
	}
	void sort() {
		size = std::clamp(size, 0, kMaxChordSize);
		sortPitches(pitches, size);
	}
	/// Insertion sort on a tiny fixed array (keeps the compiler's bounds
	/// analysis happy, unlike std::sort with a runtime size).
	static void sortPitches(int* p, int n) {
		for (int i = 1; i < n && i < kMaxChordSize; i++) {
			int v = p[i];
			int j = i - 1;
			while (j >= 0 && p[j] > v) {
				p[j + 1] = p[j];
				j--;
			}
			p[j + 1] = v;
		}
	}
};

/// The steps from a degree to the notes of its chord: [n] is what plays the
/// part of the n-th step of seven notes (2 the third, 3 the fourth of a sus,
/// 4 the fifth, 6 the seventh, 1 the ninth an octave up, 5 the thirteenth).
/// Stacked scales: n itself. The others have no "every other step" that
/// sounds like a chord, so each part takes the scale note whose interval suits
/// it best, always a note of the scale and, as far as the scale has enough
/// notes, always another one. It is a chord, not always a triad: a scale
/// without a third gives a fourth or a second, without a fifth a sixth, a
/// tritone or a seventh.
struct ChordSteps {
	int step[7] = {0, 1, 2, 3, 4, 5, 6};
};
inline ChordSteps chordSteps(const Scale& s, int degree) {
	ChordSteps out;
	if (s.stacked)
		return out;
	int d = floorMod(degree, s.size);
	int from = s.semis[d];
	bool used[kMaxScaleSize] = {true};
	// The unused step with the first interval of `want` above `low` semitones, 0 none.
	auto take = [&](const int (&want)[11], int low) {
		for (int w : want)
			for (int k = 1; w > low && k < s.size; k++)
				if (!used[k] && degreeToSemitone(s, d + k) - from == w) {
					used[k] = true;
					return k;
				}
		return 0;
	};
	static const int kThird[11] = {4, 3, 5, 2, 6, 1, 7, 8, 9, 10, 11};
	static const int kFifthMajor[11] = {7, 8, 6, 9, 10, 11, 5, 4, 3, 2, 1};
	static const int kFifthMinor[11] = {7, 6, 8, 9, 10, 11, 5, 4, 3, 2, 1};
	static const int kFifthOpen[11] = {7, 9, 10, 8, 11, 6, 5, 4, 3, 2, 1};
	static const int kSeventh[11] = {10, 11, 9, 8, 7, 6, 5, 4, 3, 2, 1};
	static const int kNinth[11] = {2, 1, 3, 5, 6, 9, 8, 4, 10, 7, 11};
	static const int kFourth[11] = {5, 2, 6, 3, 4, 1, 9, 8, 10, 11, 7};
	static const int kSixth[11] = {9, 8, 10, 6, 5, 3, 2, 4, 1, 11, 7};
	int third = take(kThird, 0);
	int above = degreeToSemitone(s, d + third) - from;
	int fifth = take(above == 4 ? kFifthMajor : above == 3 ? kFifthMinor : kFifthOpen, above);
	int aboveFifth = degreeToSemitone(s, d + fifth) - from;
	// A sus has no third nor seventh: its fourth is chosen against the fifth alone.
	bool before[kMaxScaleSize];
	for (int k = 0; k < kMaxScaleSize; k++)
		before[k] = used[k];
	int fourth = take(kFourth, 0);
	for (int k = 0; k < kMaxScaleSize; k++)
		used[k] = before[k];
	int seventh = take(kSeventh, aboveFifth);
	if (!seventh) {  // none over the fifth: an unused note of the octave above
		seventh = take(kNinth, 0);
		seventh = seventh ? seventh + s.size : s.size;
	}
	int ninth = take(kNinth, 0);
	int sixth = take(kSixth, 0);
	out.step[1] = ninth ? ninth : third;
	out.step[2] = third;
	out.step[3] = fourth ? fourth : third;
	out.step[4] = fifth;
	out.step[5] = sixth ? sixth : fifth;
	out.step[6] = seventh;
	return out;
}
/// Step `n` of a chord (0 the root, 2, 4, 6, 8 ... as in seven notes).
inline int chordStep(const Scale& s, const ChordSteps& c, int n) {
	if (s.stacked)
		return n;
	return c.step[floorMod(n, 7)] + s.size * floorDiv(n, 7);
}
inline int chordStep(const Scale& s, int degree, int n) {
	return s.stacked ? n : chordStep(s, chordSteps(s, degree), n);
}

/// Harmonic family of a degree (for pad colours): 0 = tonic family (I, IV,
/// V), 1 = minor family (ii, iii, vi), 2 = diminished (vii). Not seven notes:
/// the root, its fourth and its fifth; diminished = a tritone above and no fifth.
inline int degreeFamily(const Scale& s, int degree) {
	int d = floorMod(degree, s.size);
	if (s.size == 7) {
		if (d == 0 || d == 3 || d == 4)
			return 0;
		return d == 6 ? 2 : 1;
	}
	int semis = s.semis[d];
	if (semis == 0 || semis == 5 || semis == 7)
		return 0;
	return !inScale(s, 0, semis + 7) && inScale(s, 0, semis + 6) ? 2 : 1;
}

/// Build a chord on scale degree `degree` (stacked thirds = every other
/// scale step; chordSteps() for the scales that are not stacked), with a flavor. `octave` shifts the whole chord.
/// The four rows of chords of a mood: CANOPEE's pads, the chords written with the mouse.
inline constexpr ChordFlavor kChordRows[4] = {ChordFlavor::Basic, ChordFlavor::Wide, ChordFlavor::Seventh, ChordFlavor::Ninth};
inline Chord buildChord(const Scale& s, int root, int degree, ChordFlavor flavor, int octave = 0) {
	Chord c;
	int base = 12 * octave;
	const ChordSteps steps = chordSteps(s, degree);
	auto tone = [&](int step) { return degreePitch(s, root, degree + chordStep(s, steps, step)) + base; };
	c.root = tone(0);
	switch (flavor) {
		case ChordFlavor::Basic:
			c.add(tone(0)); c.add(tone(2)); c.add(tone(4));
			break;
		case ChordFlavor::Wide:
			c.add(tone(0) - 12); c.add(tone(4) - 12); c.add(tone(2)); c.add(tone(0) + 12);
			break;
		case ChordFlavor::Low:
			c.add(tone(0) - 12); c.add(tone(2) - 12); c.add(tone(4) - 12);
			break;
		case ChordFlavor::High:
			c.add(tone(0) + 12); c.add(tone(2) + 12); c.add(tone(4) + 12);
			break;
		case ChordFlavor::Seventh:
			c.add(tone(0)); c.add(tone(2)); c.add(tone(4)); c.add(tone(6));
			break;
		case ChordFlavor::Ninth:
			c.add(tone(0)); c.add(tone(2)); c.add(tone(4)); c.add(tone(6)); c.add(tone(8));
			break;
		case ChordFlavor::Sus:
			c.add(tone(0)); c.add(tone(3)); c.add(tone(4));
			break;
		case ChordFlavor::Sparse:
			c.add(tone(0)); c.add(tone(4));
			break;
		// (corr melodie, M3)
		case ChordFlavor::Sixth:
			c.add(tone(0)); c.add(tone(2)); c.add(tone(4)); c.add(tone(0) + 9);
			break;
		case ChordFlavor::MinorSixth:
			c.add(tone(0)); c.add(tone(0) + 3); c.add(tone(0) + 7); c.add(tone(0) + 9);
			break;
		case ChordFlavor::SixNine:
			c.add(tone(0)); c.add(tone(2)); c.add(tone(4)); c.add(tone(0) + 9); c.add(tone(0) + 14);
			break;
		case ChordFlavor::Thirteenth:
			c.add(tone(0)); c.add(tone(2)); c.add(tone(6)); c.add(tone(8)); c.add(tone(12));
			break;
		case ChordFlavor::Dom7:
			c.add(tone(0)); c.add(tone(0) + 4); c.add(tone(0) + 7); c.add(tone(0) + 10);
			break;
		case ChordFlavor::Alt:
			c.add(tone(0)); c.add(tone(0) + 4); c.add(tone(0) + 10); c.add(tone(0) + 13); c.add(tone(0) + 15); c.add(tone(0) + 20);
			break;
		default:
			c.add(tone(0));
			break;
	}
	c.sort();
	return c;
}

/// (corr melodie, M2) Is the 9th of degree `degree` a half step above its root
/// (the b9: the v of the natural minor, the iii of the major)? The generators
/// that want a soft colour play the 7th there instead.
inline bool ninthRubs(const Scale& s, int degree) {
	const ChordSteps steps = chordSteps(s, degree);
	return floorMod(degreeToSemitone(s, degree + chordStep(s, steps, 8)) - degreeToSemitone(s, degree), 12) == 1;
}

/// (lot1512 son, 6) A chord as voice leading placed it (the root in the bass), voiced as a jazz
/// pianist: `kind` 0 ROOTLESS (the root left to the bass, its 5th too when a 9th is there; a 7th
/// chord takes its 9th, not a b9 that rubs: 3 5 7 9 / 3 7 9 13, close above the chord's second
/// voice), 1 DROP 2 (the four highest close under the top note, the second from the top an octave
/// down, a fifth class under). `add13` / `add11`: the 13th, the 11th added (if not there). CANOPEE's
/// GEN (canopee::jazzVoice draws them by style) and Push Chords (its voicing switch) use it.
inline Chord jazzVoicing(const Chord& c, int kind, bool rubs, bool add13, bool add11) {
	if (c.size < 3)
		return c;
	const int root = floorMod(c.root, 12);
	int cls[kMaxChordSize + 2];
	int n = 0;
	auto has = [&](int pc) {
		for (int i = 0; i < n; i++)
			if (cls[i] == pc)
				return true;
		return false;
	};
	for (int i = 0; i < c.size; i++) {
		const int pc = floorMod(c.pitches[i], 12);
		if (!has(pc))
			cls[n++] = pc;
	}
	auto rel = [&](int semis) { return floorMod(root + semis, 12); };
	const bool dom7 = has(rel(10)), maj7 = has(rel(11));
	const bool seventh = dom7 || maj7;
	// The colours: the 9th (not the b9), then the 13th on a dominant, the 11th on a minor 7th.
	if (seventh && !rubs && !has(rel(2)) && n < kMaxChordSize)
		cls[n++] = rel(2);
	if (add13 && !has(rel(9)) && n < kMaxChordSize)
		cls[n++] = rel(9);
	if (add11 && !has(rel(5)) && n < kMaxChordSize)
		cls[n++] = rel(5);
	Chord out;
	out.root = c.root;
	if (kind == 0) {
		// Without the root; without the 5th when four notes remain anyway.
		int keep[kMaxChordSize];
		int k = 0;
		for (int i = 0; i < n; i++) {
			if (cls[i] == root)
				continue;
			if (cls[i] == rel(7) && n - 1 >= 5)
				continue;
			keep[k++] = cls[i];
		}
		if (k < 3)
			return c;
		const int from = c.pitches[1 < c.size ? 1 : 0] - 2;
		for (int i = 0; i < k; i++)
			out.add(from + floorMod(keep[i] - from, 12));
		out.sort();
		return out;
	}
	// DROP 2: the classes stacked close under the top note of the chord as led.
	const int top = c.pitches[c.size - 1];
	int stack[kMaxChordSize + 2];
	int m = 0;
	stack[m++] = top;
	for (int i = 0; i < n && m < 4; i++) {
		// the next class downward from the last one placed
		int best = -1000;
		for (int j = 0; j < n; j++) {
			bool used = false;
			for (int u = 0; u < m; u++)
				used = used || floorMod(stack[u], 12) == cls[j];
			if (used)
				continue;
			const int p = stack[m - 1] - 1 - floorMod(stack[m - 1] - 1 - cls[j], 12);
			if (p > best)
				best = p;
		}
		if (best <= -1000)
			break;
		stack[m++] = best;
	}
	if (m >= 4)
		stack[1] -= 12;  // the second from the top, an octave down
	for (int i = 0; i < m; i++)
		out.add(stack[i]);
	if (n > m && out.size < kMaxChordSize) {  // a fifth class (the root first) under the stack
		int low = 1000;
		for (int i = 0; i < out.size; i++)
			low = out.pitches[i] < low ? out.pitches[i] : low;
		for (int j = 0; j < n; j++) {
			bool used = false;
			for (int i = 0; i < out.size; i++)
				used = used || floorMod(out.pitches[i], 12) == cls[j];
			if (!used) {
				out.add(low - 1 - floorMod(low - 1 - cls[j], 12));
				break;
			}
		}
	}
	out.sort();
	return out;
}

/// Add `count` extra scale-step extensions (7th, 9th, 11th, 13th) on top.
/// (corr melodie, M1) The tensions start after what the flavor already holds:
/// a pitch class already in the chord is passed over (a 7th flavor + 1 = the
/// 9th, never the 7th twice); the 11th over a major third (the note that rubs)
/// gives way to the 13th; a 9th a half step above the root (b9) is passed over;
/// a full chord (kMaxChordSize) lets its fifth go to take the next tension, so
/// Tension 4 is not Tension 3 again. A plain triad + 1 or 2 = 7, 9 as before.
/// (corr2 melodie, M17) `fill` (a new Push Chords, "tensionFill"): a step of Tension that finds
/// nothing more to add (the 11th against a major third, the b9, a 7th row, six notes) still
/// changes the chord: the fifth out (an open voicing), else the root an octave up, else the
/// second voice an octave up. 102 dead steps in 252 before; false: as before.
inline void addTension(const Scale& s, int root, int degree, Chord& c, int count, int octave = 0, bool fill = false) {
	const ChordSteps steps = chordSteps(s, degree);
	auto pitchOf = [&](int n) { return degreePitch(s, root, degree + chordStep(s, steps, n)) + 12 * octave; };
	const int rootPc = floorMod(pitchOf(0), 12);
	const int thirdUp = floorMod(pitchOf(2) - pitchOf(0), 12);
	auto has = [&](int pc) {
		for (int i = 0; i < c.size; i++)
			if (floorMod(c.pitches[i], 12) == pc)
				return true;
		return false;
	};
	for (int n = 6; n <= 12 && count > 0; n += 2) {
		if (n == 10 && thirdUp == 4)
			continue;  // the 11th against a major third: the 13th instead
		const int p = pitchOf(n);
		const int pc = floorMod(p, 12);
		if (has(pc))
			continue;
		if (n == 8 && floorMod(pc - rootPc, 12) == 1)
			continue;  // b9
		if (c.size >= kMaxChordSize) {
			const int fifthPc = floorMod(pitchOf(4), 12);
			int at = -1;
			for (int i = 0; i < c.size; i++)
				if (floorMod(c.pitches[i], 12) == fifthPc && floorMod(c.pitches[i], 12) != rootPc)
					at = i;
			if (at < 0)
				break;
			for (int i = at; i + 1 < c.size; i++)
				c.pitches[i] = c.pitches[i + 1];
			c.size--;
		}
		c.add(p);
		count--;
	}
	// (corr2 melodie, M17) the steps left: each one changes a note
	for (; fill && count > 0; count--) {
		c.sort();
		const int fifthPc = floorMod(pitchOf(4), 12);
		int at = -1;
		for (int i = 1; i < c.size; i++)
			if (floorMod(c.pitches[i], 12) == fifthPc && fifthPc != rootPc)
				at = i;
		if (at >= 0 && c.size >= 4) {  // the fifth out: an open voicing
			for (int i = at; i + 1 < c.size; i++)
				c.pitches[i] = c.pitches[i + 1];
			c.size--;
		}
		else if (c.size < kMaxChordSize)  // the root an octave over the top
			c.add(pitchOf(0) + 12 * (1 + (c.pitches[c.size - 1] - pitchOf(0)) / 12));
		else if (c.size >= 2)  // the second voice an octave up
			c.pitches[1] += 12;
	}
	c.sort();
}

/// Spread the chord: move every other voice (from the top) up an octave by
/// `amount` (0 = closed, 1 = one octave, ...).
inline void spread(Chord& c, int amount) {
	for (int i = 0; i < c.size; i++)
		if (i % 2 == 1)
			c.pitches[i] += 12 * amount;
	c.sort();
}

/// The register a chain of voice-led chords lives in. Left to itself the
/// chain leaves the place it started from: the lowest voice goes to the
/// nearest root each time, a walk with nothing to bring it back (a progression
/// whose roots fall by seconds takes it an octave down at each pass, one that
/// climbs by fourths an octave up), and the other voices do not follow. So the
/// chain is given walls: no voice is moved beyond them.
struct Register {
	int low;       // no voice below
	int bassHigh;  // the lowest voice, which carries the root, not above
	int high;      // no voice above
	/// A pitch of class `cls` for a voice at `from`: the nearest one, as
	/// without walls, unless that would take the voice beyond a wall (or, for
	/// a voice that is already beyond, further out): then the same note an
	/// octave the other way. Inside the walls every class has a pitch (they
	/// are more than an octave apart), so the move is less than an octave.
	int keep(int from, int nearest, int top) const {
		int floor = from < low ? from : low, ceiling = from > top ? from : top;
		if (nearest < floor)
			return nearest + 12;
		if (nearest > ceiling)
			return nearest - 12;
		return nearest;
	}
};

/// The register of the chords built on `tonic` (the pitch of degree I in the
/// octave the instrument plays in). Chords in root position are built from
/// the tonic to 26 semitones above it (the 9th chord on the octave of I): that
/// is the high wall. The low wall is a sixth below the tonic and the lowest
/// voice may go a ninth above it: room for the bass lines of the usual
/// progressions as they always were led (I VI IV V goes a fifth down, II V I
/// a ninth up), so that only a chain that was leaving meets a wall.
constexpr int kRegisterLow = 9, kRegisterBassHigh = 14, kRegisterHigh = 26;
inline Register registerOf(int tonic) {
	return {tonic - kRegisterLow, tonic + kRegisterBassHigh, tonic + kRegisterHigh};
}

/// Voice leading: move each previous voice to the nearest tone of the new
/// chord (any octave), then make sure the chord's root and every chord tone
/// class is present by re-assigning the voices that moved the most.
/// `prev` may be empty (first chord): the chord is returned unchanged.
///
/// With a register (`reg`), the chain stays in it for ever:
///  - a voice takes the nearest tone that is not beyond a wall. A voice at a
///    wall whose nearest tone is outside takes the next one inwards: a third
///    or so for an upper voice, less than an octave for the lowest one, which
///    has only the root to go to. One voice, never the chord: the others are
///    where they were;
///  - a voice that is outside (the first chord of a chain is taken as it is
///    built; an anchor of before) is never moved further out, and at each
///    chord the one that is furthest out comes in: by the tone it was going
///    to anyway, or by an octave when it was going to stay. One voice, an
///    octave at most; the chain is never thrown back as a whole;
///  - a voice the new chord adds enters next to those that sound: above the
///    lowest of them and no more than an octave above the highest, where the
///    plain chord has it when that is there already. A voice the new chord
///    drops is the highest: the others are led as they would have been.
/// Without a register (nullptr) nothing changes: the chain may wander (the
/// chord modes of the machines call it so, and voiceLeadCost()).
inline Chord voiceLead(const Chord& prev, const Chord& next, const Register* reg) {
	if (prev.size <= 0 || next.size <= 0 || next.size > kMaxChordSize || prev.size > kMaxChordSize)
		return next;
	Chord out;
	out.root = next.root;
	out.size = next.size;
	// Candidate tone classes of the new chord.
	int classes[kMaxChordSize];
	for (int i = 0; i < next.size; i++)
		classes[i] = floorMod(next.pitches[i], 12);

	// Start from the previous voices (reuse as many as the new chord has).
	int voices[kMaxChordSize];
	int nVoices = next.size;
	int kept = prev.size < nVoices ? prev.size : nVoices;
	for (int i = 0; i < nVoices; i++) {
		voices[i] = i < prev.size ? prev.pitches[i] : next.pitches[i];
		if (reg && i >= prev.size) {
			// A voice that comes in: next to the voices that sound, and inside the walls.
			int& p = voices[i];
			while (p <= prev.pitches[0])
				p += 12;
			while (p > prev.pitches[kept - 1] + 12)
				p -= 12;
			while (p > reg->high && p - 12 > prev.pitches[0])
				p -= 12;
		}
	}

	// Move each voice to the nearest pitch in any chord class.
	auto nearest = [&](int from, int cls, bool bass) {
		int base = from - floorMod(from, 12) + cls;
		int cands[3] = {base - 12, base, base + 12};
		int best = cands[0];
		for (int c : cands)
			if (std::abs(c - from) < std::abs(best - from) ||
			    (std::abs(c - from) == std::abs(best - from) && c < best))
				best = c;
		return reg ? reg->keep(from, best, bass ? reg->bassHigh : reg->high) : best;
	};
	Chord::sortPitches(voices, nVoices);
	int from[kMaxChordSize];
	for (int v = 0; v < nVoices; v++)
		from[v] = voices[v];
	int assignedClass[kMaxChordSize];
	// The lowest voice carries the root so the harmony reads clearly.
	int rootClass = floorMod(next.root, 12);
	int rootIndex = 0;
	for (int i = 0; i < next.size; i++)
		if (classes[i] == rootClass)
			rootIndex = i;
	voices[0] = nearest(voices[0], rootClass, true);
	assignedClass[0] = rootIndex;
	// The other voices go to their nearest chord tone.
	for (int v = 1; v < nVoices; v++) {
		int bestP = 0, bestD = 1 << 20, bestC = 0;
		for (int i = 0; i < next.size; i++) {
			int p = nearest(voices[v], classes[i], false);
			int d = std::abs(p - voices[v]);
			if (d < bestD) {
				bestD = d;
				bestP = p;
				bestC = i;
			}
		}
		voices[v] = bestP;
		assignedClass[v] = bestC;
	}
	// Ensure every chord class is covered: for each missing class, take a
	// non-bass voice whose class is duplicated and move it to the nearest
	// missing tone. (With a register a note the chord has twice, the 7th that
	// tension adds to a chord that has it, an octave of the five-note mood,
	// counts as one class: no voice leaves its tone to double it.)
	auto sameClass = [&](int a, int b) { return a == b || (reg && classes[a] == classes[b]); };
	for (int i = 0; i < next.size; i++) {
		bool covered = false;
		for (int v = 0; v < nVoices; v++)
			if (sameClass(assignedClass[v], i))
				covered = true;
		if (covered)
			continue;
		int victim = -1;
		for (int v = 1; v < nVoices && victim < 0; v++) {
			int count = 0;
			for (int w = 0; w < nVoices; w++)
				if (sameClass(assignedClass[w], assignedClass[v]))
					count++;
			if (count > 1)
				victim = v;
		}
		if (victim < 0)
			break;
		voices[victim] = nearest(voices[victim], classes[i], false);
		assignedClass[victim] = i;
	}
	// The voice that is furthest outside the walls comes in.
	if (reg) {
		int out = -1, far = 0;
		for (int v = 0; v < nVoices; v++) {
			int d = from[v] < reg->low ? reg->low - from[v] : (from[v] > reg->high ? from[v] - reg->high : 0);
			if (d > far) {
				far = d;
				out = v;
			}
		}
		if (out >= 0 && voices[out] == from[out])
			voices[out] += from[out] < reg->low ? 12 : -12;
	}
	Chord::sortPitches(voices, nVoices);
	for (int v = 0; v < nVoices; v++)
		out.pitches[v] = voices[v];
	return out;
}
inline Chord voiceLead(const Chord& prev, const Chord& next) {
	return voiceLead(prev, next, nullptr);
}

/// What voiceLead() costs from `prev` to `next`: the semitones the voices
/// travel in all, each voice of `prev` (from the lowest) against the voice
/// that takes its place. A voice that appears or goes costs nothing. Both
/// chords ascending, as buildChord() makes them.
inline int voiceLeadCost(const Chord& prev, const Chord& next) {
	if (prev.size <= 0 || next.size <= 0 || prev.size > kMaxChordSize || next.size > kMaxChordSize)
		return 0;
	Chord led = voiceLead(prev, next);
	int n = prev.size < led.size ? prev.size : led.size;
	int cost = 0;
	for (int i = 0; i < n; i++)
		cost += std::abs(led.pitches[i] - prev.pitches[i]);
	return cost;
}

}  // namespace theory
