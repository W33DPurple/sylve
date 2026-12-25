#pragma once
// RACINE: the typical lines of each style, for the Patterns view (and the
// pattern of each factory patch). Pure C++17, no Rack header.
//
// A line is written as text, one token a sixteenth: a degree of the mood from
// the root (0 = the root, 4 = the fifth in a mood of seven notes, -3 = a
// fourth under the root...), followed by `^` (an octave up) or `v` (down), `!`
// (accent), `~` (slide into the next note); `.` is a rest, `_` a tie (the note
// before goes on). The lines are in the degrees of the mood, so they follow
// Core's mood and root, and the keyboard transposes them by degrees.
#include "Sequencer.hpp"

#include <cstdlib>

namespace racine {

struct Line {
	const char* name;   // eight characters, for the display
	const char* style;  // what it is
	uint8_t hue;        // push::PushColor index of its pads
	const char* steps;
};

// Pad colours of the styles (push::PushColor): a warm family.
constexpr uint8_t kHueRoll = 9, kHueAcid = 13, kHueGroove = 96, kHueDeep = 5, kHueBreak = 57;

constexpr Line kLines[] = {
	// rolling, psytrance and techno
	{"OffKick", "psytrance: off the kick", kHueRoll, ". 0 0 0 . 0 0 0 . 0 0 0 . 0 0 0"},
	{"Roll16", "rolling sixteenths", kHueRoll, "0 0 0! 0  0 0 0! 0  0 0 0! 0  0 0 0! 0"},
	{"Gallop", "goa gallop", kHueRoll, "0 . 0 0 0 . 0 0 0 . 0 0 0 . 0! 0"},
	{"Rumble", "techno rumble, off-beat 16ths", kHueRoll, ". 0 . 0 . 0 . 0! . 0 . 0 . 0 . 0!"},
	// acid
	{"Acid 1", "303 acid line", kHueAcid, "0 0^! . 0 2~ 4 0 . 6!~ 4 0 0^ . 2 0! 4~"},
	{"Acid 2", "303 acid squelch", kHueAcid, "0! 0 6^~ 0 . 0 2! 0~ 4 0 0^! . 5 3~ 0 0"},
	{"Acid 3", "slow acid", kHueAcid, "0 _ 0^!~ 0 . 2 . 0 4!~ 2 . 0 0^ _ 6~ 0"},
	{"Electro", "electro", kHueAcid, "0 . . 0 . . 0 . 0 . 2! . . 0 . 4"},
	// grooves
	{"Walking", "walking bass", kHueGroove,
	 "0 _ _ . 2 _ _ . 4 _ _ . 5 _ _ . 7 _ _ . 5 _ _ . 4 _ _ . 1 _ _ ."},
	{"Disco8va", "disco octaves", kHueGroove, "0 . 0^ . 0 . 0^ . 3 . 3^ . 4 . 4^ ."},
	{"OffBeat", "house off-beat", kHueGroove, ". . 0 . . . 0 . . . 0 . . . 0! ."},
	{"Funk", "funk sixteenths", kHueGroove, "0! . 0^ 0 . 2 . 0 . 4 . 0^! . 5 4 2"},
	{"Motown", "motown", kHueGroove, "0 . . 0 2 . 4 . 5 . . 5 4 . 2 ."},
	{"SynthPop", "synth-pop eighths", kHueGroove, "0 . 0 . 0 . 0 . -2 . -2 . -3 . -3 ."},
	{"Octaves", "techno octave jumps", kHueGroove, "0 0^ . 0 . 0^ . 0 0 . 0^ . 0 . 0^ ."},
	{"Minimal", "minimal techno", kHueGroove, "0 . . . . 0 . . . . 0 . . . . ."},
	// deep, dub, sub
	{"HeldSub", "held sub", kHueDeep,
	 "0 _ _ _ _ _ _ _ _ _ _ _ _ _ _ . -3 _ _ _ _ _ _ _ _ _ _ _ _ _ _ ."},
	{"Dub", "dub", kHueDeep, "0 _ _ . . . 0 . 2 _ _ . 4 _ 2 ."},
	{"OneDrop", "reggae one drop", kHueDeep, ". . . . . . . . 0 _ . 0 2 . 4 ."},
	{"Trap808", "trap 808 with slides", kHueDeep,
	 "0 _ _ _ _ _ . . . . 0 _ _ -2~ _ _ 0 _ _ _ . . 0 . . . 3~ _ _ 0 _ ."},
	{"Dembow", "reggaeton / dembow", kHueBreak, "0 _ _ 0 . . 0 . 0 _ _ 0 . . 2 ."},
	// breaks
	{"DnB", "drum and bass two-step", kHueBreak, "0 _ _ _ . . . . . . 0 _ 2 . . ."},
	{"Garage", "UK garage two-step", kHueBreak, "0 . . . . . 0 . . 0 . . . . 2 ."},
	{"Dubstep", "dubstep half-time", kHueBreak, "0 _ _ _ _ _ _ _ . . 0 _ 2 _ _ _"},
};
constexpr int kLineCount = sizeof(kLines) / sizeof(kLines[0]);
static_assert(kLineCount == 24, "twenty-four lines on the Patterns view");

/// A line into a pattern.
inline void parseLine(const char* text, Pattern& p) {
	p.clear();
	int n = 0;
	const char* c = text;
	while (*c && n < kSteps) {
		while (*c == ' ')
			c++;
		if (!*c)
			break;
		Step s;
		if (*c == '.') {
			s.kind = ST_REST;
			c++;
		}
		else if (*c == '_') {
			s.kind = ST_TIE;
			c++;
		}
		else {
			char* end = nullptr;
			long d = std::strtol(c, &end, 10);
			if (end == c) {  // not a token of the format: skip it
				c++;
				continue;
			}
			c = end;
			s.kind = ST_NOTE;
			s.degree = static_cast<int8_t>(d);
		}
		while (*c && *c != ' ') {
			if (*c == '^')
				s.octave++;
			else if (*c == 'v')
				s.octave--;
			else if (*c == '!')
				s.accent = 1;
			else if (*c == '~')
				s.slide = 1;
			c++;
		}
		p.step[n++] = s;
	}
	p.length = static_cast<uint8_t>(n > 0 ? n : 16);
}

inline const Pattern& linePattern(int i) {
	struct Table {
		Pattern p[kLineCount];
		Table() {
			for (int k = 0; k < kLineCount; k++)
				parseLine(kLines[k].steps, p[k]);
		}
	};
	static const Table table;
	return table.p[clampi(i, 0, kLineCount - 1)];
}

}  // namespace racine
