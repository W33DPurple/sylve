// The names of the chords (src/core/ChordName.hpp).
//   g++ -std=c++17 -O1 app/tests/chord_check.cpp -o chord_check && ./chord_check
#include "../../src/core/ChordName.hpp"
#include <cstring>

struct Case {
	int notes[7];  // MIDI, -1 = no more
	bool flats;
	const char* name;  // "" = none: the notes alone
	const char* pitches;
};
static const Case kCases[] = {
	{{60, 64, 67, -1}, false, "C", "C E G"},
	{{57, 60, 64, -1}, false, "Am", "A C E"},
	{{59, 62, 65, -1}, false, "Bdim", "B D F"},
	{{60, 64, 68, -1}, false, "Caug", "C E G#"},
	{{60, 62, 67, -1}, false, "Csus2", "C D G"},
	{{60, 65, 67, -1}, false, "Csus4", "C F G"},
	{{60, 64, 67, 69, -1}, false, "C6", "C E G A"},
	{{60, 63, 67, 69, -1}, true, "Cm6", "C Eb G A"},
	{{55, 59, 62, 65, -1}, false, "G7", "G B D F"},
	{{60, 64, 67, 71, -1}, false, "Cmaj7", "C E G B"},
	{{57, 60, 64, 67, -1}, false, "Am7", "A C E G"},
	{{59, 62, 65, 69, -1}, false, "Bm7b5", "B D F A"},
	{{59, 62, 65, 68, -1}, false, "Bdim7", "B D F G#"},
	{{55, 59, 62, 65, 69, -1}, false, "G9", "G B D F A"},
	{{60, 64, 67, 71, 74, -1}, false, "Cmaj9", "C E G B D"},
	{{57, 60, 64, 67, 71, -1}, false, "Am9", "A C E G B"},
	{{60, 64, 67, 74, -1}, false, "Cadd9", "C E G D"},
	{{36, 43, -1}, false, "C5", "C G"},
	{{36, 43, 48, -1}, false, "C5", "C G"},
	{{64, 67, 72, -1}, false, "C/E", "E G C"},
	{{67, 72, 76, -1}, false, "C/G", "G C E"},
	{{55, 57, 60, 64, -1}, false, "Am7/G", "G A C E"},
	{{64, 67, 69, 72, -1}, false, "Am7/E", "E G A C"},
	{{58, 62, 65, -1}, true, "Bb", "Bb D F"},
	{{58, 62, 65, -1}, false, "A#", "A# D F"},
	{{48, 60, 64, 67, 72, -1}, false, "C", "C E G"},
	{{60, 64, 70, -1}, true, "C7", "C E Bb"},
	{{60, -1}, false, "", "C"},
	{{60, 72, -1}, false, "", "C"},
	{{60, 61, 62, -1}, false, "", "C C# D"},
	{{60, 64, -1}, false, "", "C E"},
	{{-1}, false, "", ""},
};
struct Spelled {
	int root;
	int semis[7];
	bool flats;
};
static const Spelled kScales[] = {
	{0, {0, 2, 4, 5, 7, 9, 11}, false},   // C major
	{5, {0, 2, 4, 5, 7, 9, 11}, true},    // F major
	{7, {0, 2, 4, 5, 7, 9, 11}, false},   // G major
	{10, {0, 2, 4, 5, 7, 9, 11}, true},   // Bb major
	{9, {0, 2, 3, 5, 7, 8, 10}, false},   // A minor
	{2, {0, 2, 3, 5, 7, 8, 10}, true},    // D minor
	{0, {0, 2, 3, 5, 7, 8, 10}, true},    // C minor
	{4, {0, 2, 3, 5, 7, 8, 10}, false},   // E minor
	{6, {0, 2, 3, 5, 7, 8, 10}, false},   // F# minor
	{5, {0, 2, 3, 5, 7, 8, 10}, true},    // F minor
};

int main() {
	int fails = 0, checks = 0;
	for (const Case& c : kCases) {
		int n = 0;
		while (n < 7 && c.notes[n] >= 0)
			n++;
		char name[24], pitches[32];
		core::nameChord(c.notes, n, c.flats, name, sizeof(name));
		core::nameNotes(c.notes, n, c.flats, pitches, sizeof(pitches));
		checks += 2;
		if (std::strcmp(name, c.name) || std::strcmp(pitches, c.pitches)) {
			fails++;
			std::printf("FAIL \"%s\" (%s), wanted \"%s\" (%s)\n", name, pitches, c.name, c.pitches);
		}
	}
	for (const Spelled& s : kScales) {
		checks++;
		if (core::scaleFlats(s.semis, 7, s.root) != s.flats) {
			fails++;
			std::printf("FAIL flats of %s\n", core::pitchName(s.root, s.flats));
		}
	}
	std::printf("%d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
