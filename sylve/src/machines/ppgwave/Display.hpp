// Wave 2.2: the digital control panel. The display of two lines of forty
// characters, the ten digits, the two cursor keys and the two rows of
// DISPLAY-SELECT, as [OM p.9-15] describes them. Free of <rack.hpp>.
//
// The machine is edited through it: a DISPLAY-SELECT key calls a display, the
// cursor is moved to a number and the digits replace it. The MAIN, TUNING and
// ANALOG displays are written as the manual prints them [OM p.9, p.22, p.31];
// the manual does not print the DIGITAL display, only says that it shows the
// program, the group and "16 Dreierkombinationen von je zwei Buchstaben und
// einer Ziffer" [OM p.14]: they are laid out here in the order of its table
// (est.). The last fifteen characters of the MAIN display, where the machine
// writes its name and the version of its software, say what this is.
//
// Every number of these displays is a parameter of the module (dsp/Panel.hpp),
// so the keys and the knobs of the strip edit the same thing.
//
// What the keys do not do here: KEYB-SPLIT, CASS and the SEQUENCE display are
// shown and take no entry (no split, no cassette, no sequencer); GROUP does
// nothing (one group); of the data transfer modes only 0 and 9 exist (1 to 7
// copy between the two groups).
#pragma once
#include "Panel.hpp"

#include <cstdio>

namespace wave22 {

struct DisplayHost {
	virtual float get(int param) = 0;
	virtual void set(int param, float value) = 0;
	/** PROG nn: the program comes to the panel. */
	virtual void recall(int program) = 0;
	/** DTF 9, then PROG nn: the panel goes to the program [OM p.16]. */
	virtual void store(int program) = 0;
	virtual ~DisplayHost() {}
};

struct Display {
	enum Page { MAIN, DIGITAL, TUNING, ANALOG, SEQUENCE };
	enum Special { F_PROG = -1, F_DTF = -2 };
	static constexpr int kColumns = 40;

	struct Field {
		int row, col, digits;
		int param;  // a parameter, or F_PROG, F_DTF
		int min, max;
	};

	int page = MAIN;
	int cursor = 0;
	int program = 0;
	int dtf = 0;
	bool secondPanel = false;
	int entered = 0;
	int typed = 0;
	bool was[B_COUNT] = {};
	char lcd[2][kColumns + 1] = {};
	int cursorRow = 0, cursorCol = 6;

	static const std::vector<Field>& fields(int page) {
		static const std::vector<Field> main = {
			{0, 5, 2, F_PROG, 0, 99}, {0, 18, 2, P_WAVETABLE, 0, kTables - 1}, {0, 25, 1, F_DTF, 0, 9},
			{1, 5, 1, P_KEYB, 0, 3}, {1, 13, 3, P_TTUNE, 400, 499},
		};
		static const std::vector<Field> digital = {
			{0, 8, 1, P_UW, 0, 1}, {0, 12, 1, P_SW, 0, 3}, {0, 16, 1, P_KW, 0, 7}, {0, 20, 1, P_KF, 0, 7},
			{0, 24, 1, P_KL, 0, 7}, {0, 28, 1, P_MW, 0, 1}, {0, 32, 1, P_MF, 0, 1}, {0, 36, 1, P_ML, 0, 1},
			{1, 8, 1, P_BD, 0, 7}, {1, 12, 1, P_BI, 0, 3}, {1, 16, 1, P_TW, 0, 1}, {1, 20, 1, P_TF, 0, 1},
			{1, 24, 1, P_TL, 0, 1}, {1, 28, 1, P_TM, 0, 1}, {1, 32, 1, P_VF, 0, 1}, {1, 36, 1, P_VL, 0, 1},
		};
		static const std::vector<Field> tuning = {
			{0, 13, 1, P_DETU, 0, 7}, {0, 18, 1, P_MO, 0, 1}, {0, 23, 1, P_MS, 0, 1}, {0, 28, 1, P_EO, 0, 1},
			{0, 33, 1, P_ES, 0, 1}, {0, 38, 1, P_BI, 0, 3},
			{1, 15, 2, P_SEMIT1, 0, 60}, {1, 18, 2, P_SEMIT2, 0, 60}, {1, 21, 2, P_SEMIT3, 0, 60}, {1, 24, 2, P_SEMIT4, 0, 60},
			{1, 27, 2, P_SEMIT5, 0, 60}, {1, 30, 2, P_SEMIT6, 0, 60}, {1, 33, 2, P_SEMIT7, 0, 60}, {1, 36, 2, P_SEMIT8, 0, 60},
		};
		static const std::vector<Field> analog = {
			{0, 6, 2, P_LFO_DELAY, 0, 63}, {0, 9, 2, P_LFO_SHAPE, 0, 63}, {0, 12, 2, P_LFO_RATE, 0, 63},
			{0, 16, 2, P_A1, 0, 63}, {0, 19, 2, P_D1, 0, 63}, {0, 22, 2, P_S1, 0, 63}, {0, 25, 2, P_R1, 0, 63},
			{0, 29, 2, P_CUTOFF, 0, 63}, {0, 32, 2, P_EMPHASIS, 0, 63}, {0, 35, 2, P_WAVES_OSC, 0, 63}, {0, 38, 2, P_WAVES_SUB, 0, 63},
			{1, 6, 2, P_ATTACK3, 0, 63}, {1, 9, 2, P_DECAY3, 0, 63}, {1, 12, 2, P_ENV3_ATT, 0, 63},
			{1, 16, 2, P_A2, 0, 63}, {1, 19, 2, P_D2, 0, 63}, {1, 22, 2, P_S2, 0, 63}, {1, 25, 2, P_R2, 0, 63},
			{1, 32, 2, P_ENV1_VCF, 0, 63}, {1, 35, 2, P_ENV2_LOUD, 0, 63}, {1, 38, 2, P_ENV1_WAVES, 0, 63},
		};
		static const std::vector<Field> none;
		switch (page) {
			case MAIN: return main;
			case DIGITAL: return digital;
			case TUNING: return tuning;
			case ANALOG: return analog;
			default: return none;
		}
	}

	void call(int newPage, int newCursor = 0) {
		page = newPage;
		cursor = newCursor;
		entered = typed = 0;
	}

	void digit(int d, DisplayHost& host) {
		const std::vector<Field>& list = fields(page);
		if (list.empty())
			return;
		const Field& f = list[cursor];
		typed = typed * 10 + d;
		if (++entered < f.digits)
			return;
		int value = typed;
		entered = typed = 0;
		// A number the field cannot hold is not taken (est.).
		if (value < f.min || value > f.max)
			return;
		if (f.param == F_PROG) {
			program = value;
			if (dtf == 9) {
				// "Im DTF erscheint danach wieder eine 0, der Sound ist unter
				// Programmnummer cd abgespeichert" [OM p.16].
				host.store(value);
				dtf = 0;
			}
			else {
				host.recall(value);
			}
		}
		else if (f.param == F_DTF) {
			dtf = value;
		}
		else {
			host.set(f.param, (float) value);
			// "Nach Eingabe der achten Stimme springt der Cursor wieder unter
			// Position PROG" [OM p.23]: the SEMIT numbers are entered one
			// after the other.
			if (f.param >= P_SEMIT1 && f.param <= P_SEMIT8)
				cursor = f.param == P_SEMIT8 ? 0 : cursor + 1;
		}
	}

	void press(int b, DisplayHost& host) {
		int count = (int) fields(page).size();
		switch (b) {
			case B_LEFT:
			case B_RIGHT:
				if (count > 0)
					cursor = (cursor + (b == B_RIGHT ? 1 : count - 1)) % count;
				entered = typed = 0;
				break;
			case B_PROGRAM: call(MAIN); break;
			case B_DIGITAL: call(DIGITAL); break;
			case B_TUNING: call(TUNING); break;
			case B_ANALOG: call(ANALOG); break;
			case B_SEQUENCE:
			case B_RUN: call(SEQUENCE); break;
			// DATAT.: the MAIN display "mit dem Cursor unter DTF"; KEYB.: "Der
			// Cursor wird unter KEYB bewegt" [OM p.14].
			case B_DATAT: call(MAIN, 2); break;
			case B_KEYB: call(MAIN, 3); break;
			case B_PANEL: secondPanel = !secondPanel; break;
			case B_GROUP: break;
			default:
				if (b >= B_0 && b <= B_9)
					digit(b - B_0, host);
				break;
		}
	}

	/** `down`: the keys held now. Acts on those that have just gone down,
	then writes the two lines. */
	void update(const bool* down, DisplayHost& host) {
		for (int b = 0; b < B_COUNT; b++) {
			if (down[b] && !was[b])
				press(b, host);
			was[b] = down[b];
		}
		write(host);
	}

	void write(DisplayHost& host) {
		auto v = [&](int param) { return whole(host.get(param)); };
		char line[2][96];
		switch (page) {
			case MAIN:
				std::snprintf(line[0], sizeof(line[0]), "PROG:%2d WAVETABLE:%2d DTF:%d KEYB-SPLIT: 0", program, v(P_WAVETABLE), dtf);
				std::snprintf(line[1], sizeof(line[1]), "KEYB:%d TTUNE:%3d CASS:0  WAVE 2.2 RACK", v(P_KEYB), v(P_TTUNE));
				break;
			case DIGITAL:
				std::snprintf(line[0], sizeof(line[0]), "P:%02d  UW%d SW%d KW%d KF%d KL%d MW%d MF%d ML%d", program, v(P_UW), v(P_SW), v(P_KW),
					v(P_KF), v(P_KL), v(P_MW), v(P_MF), v(P_ML));
				std::snprintf(line[1], sizeof(line[1]), "GR:A  BD%d BI%d TW%d TF%d TL%d TM%d VF%d VL%d", v(P_BD), v(P_BI), v(P_TW), v(P_TF),
					v(P_TL), v(P_TM), v(P_VF), v(P_VL));
				break;
			case TUNING:
				std::snprintf(line[0], sizeof(line[0]), "PROG:%2d DETU:%d MO:%d MS:%d EO:%d ES:%d BI:%d", program, v(P_DETU), v(P_MO), v(P_MS),
					v(P_EO), v(P_ES), v(P_BI));
				std::snprintf(line[1], sizeof(line[1]), "GROUP:A SEMIT: %2d %2d %2d %2d %2d %2d %2d %2d", v(P_SEMIT1), v(P_SEMIT2), v(P_SEMIT3),
					v(P_SEMIT4), v(P_SEMIT5), v(P_SEMIT6), v(P_SEMIT7), v(P_SEMIT8));
				break;
			case ANALOG:
				std::snprintf(line[0], sizeof(line[0]), "P:%02d  %02d %02d %02d  %02d %02d %02d %02d  %02d %02d %02d %02d", program, v(P_LFO_DELAY),
					v(P_LFO_SHAPE), v(P_LFO_RATE), v(P_A1), v(P_D1), v(P_S1), v(P_R1), v(P_CUTOFF), v(P_EMPHASIS), v(P_WAVES_OSC),
					v(P_WAVES_SUB));
				std::snprintf(line[1], sizeof(line[1]), "GR:A  %02d %02d %02d  %02d %02d %02d %02d  ** %02d %02d %02d", v(P_ATTACK3), v(P_DECAY3),
					v(P_ENV3_ATT), v(P_A2), v(P_D2), v(P_S2), v(P_R2), v(P_ENV1_VCF), v(P_ENV2_LOUD), v(P_ENV1_WAVES));
				break;
			default:
				std::snprintf(line[0], sizeof(line[0]), "PROG:%2d SEQM:99 LOOPS: 0 RECM:0 TIMCOR:0", program);
				std::snprintf(line[1], sizeof(line[1]), "RUN:0 CH 1:0 2:0 3:0 4:0 5:0 6:0 7:0 8:0");
				break;
		}
		for (int r = 0; r < 2; r++) {
			size_t n = std::strlen(line[r]);
			for (int c = 0; c < kColumns; c++)
				lcd[r][c] = (size_t) c < n ? line[r][c] : ' ';
			lcd[r][kColumns] = 0;
		}
		const std::vector<Field>& list = fields(page);
		if (list.empty()) {
			cursorRow = -1;
			return;
		}
		cursor = clampi(cursor, 0, (int) list.size() - 1);
		const Field& f = list[cursor];
		// The digits typed so far, the rest of the number still to come.
		if (entered > 0) {
			char digits[8];
			std::snprintf(digits, sizeof(digits), "%0*d", entered, typed);
			for (int i = 0; i < f.digits; i++)
				lcd[f.row][f.col + i] = i < entered ? digits[i] : '_';
		}
		cursorRow = f.row;
		cursorCol = f.col + std::min(entered, f.digits - 1);
	}
};

}  // namespace wave22
