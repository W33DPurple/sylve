// The way the DX7 is edited: one parameter at a time, chosen with the 32
// buttons, shown on the two lines of the display and changed with the DATA
// ENTRY slider or the NO and YES buttons [Manual, "Edit mode" and "Function
// mode"]. Free of <rack.hpp>.
//
// The parameters themselves belong to the host (they are the parameters of
// the Rack module): this only chooses which one the slider moves, and writes
// the display.
#pragma once
#include "Params.hpp"

namespace fm7 {

/** What the panel needs from its host. */
struct PanelHost {
	virtual ~PanelHost() {}
	virtual float get(int param) = 0;
	virtual void set(int param, float value) = 0;
	/** Voice `n` of the internal memory into the parameters, and back. */
	virtual void loadVoice(int n) = 0;
	virtual void storeVoice(int n) = 0;
	virtual void initVoice() = 0;
	virtual const char* voiceName() = 0;
};

struct Panel {
	enum Mode {
		PLAY,
		EDIT,
		FUNCTION
	};
	enum Special {
		NONE,
		PROTECT,        // MEMORY PROTECT INTERNAL is shown
		INIT_ASK,       // VOICE INIT ?
		INIT_SURE,      // ARE YOU SURE ?
	};

	// The machine wakes up in PLAY mode, where the 32 buttons recall the
	// voices of the memory over the one being edited. Here it starts in EDIT
	// mode, so that a click on a button never replaces a voice by surprise:
	// MEMORY SELECT INTERNAL goes to PLAY mode.
	int mode = EDIT;
	int op = 0;          // selected operator, 0 is operator 1
	int button = 26;     // the edit parameter: OPERATOR OUTPUT LEVEL
	int function = 0;    // the function parameter: MASTER TUNE
	int egIndex = 0, pitchIndex = 0, side = 0, oscSync = 0;
	int voice = 0;       // the number on the LED display, 0-31
	int special = NONE;
	bool protect = true;
	bool held[B_COUNT] = {};
	float slider = -1.f;
	int message = 0;     // updates left to show a message
	char note[2][17] = {};
	char lcd[2][17] = {"ALG 1 111111 OP1", "OUTPUT LEVEL =99"};

	/** The parameter that DATA ENTRY acts on, -1 if none. */
	int currentParam() const {
		if (mode == EDIT) {
			switch (button) {
				case 6: return PARAM_ALGORITHM;
				case 7: return PARAM_FEEDBACK;
				case 8: return PARAM_LFO_WAVE;
				case 9: return PARAM_LFO_SPEED;
				case 10: return PARAM_LFO_DELAY;
				case 11: return PARAM_LFO_PITCH_DEPTH;
				case 12: return PARAM_LFO_AMP_DEPTH;
				case 13: return PARAM_LFO_SYNC;
				case 14: return PARAM_PITCH_MOD_SENS;
				case 15: return opParam(op, OP_AMP_MOD_SENS);
				case 16: return oscSync ? (int) PARAM_OSC_SYNC : opParam(op, OP_MODE);
				case 17: return opParam(op, OP_COARSE);
				case 18: return opParam(op, OP_FINE);
				case 19: return opParam(op, OP_DETUNE);
				case 20: return opParam(op, OP_RATE + egIndex);
				case 21: return opParam(op, OP_LEVEL + egIndex);
				case 22: return opParam(op, OP_BREAK_POINT);
				case 23: return opParam(op, side ? OP_RIGHT_CURVE : OP_LEFT_CURVE);
				case 24: return opParam(op, side ? OP_RIGHT_DEPTH : OP_LEFT_DEPTH);
				case 25: return opParam(op, OP_RATE_SCALING);
				case 26: return opParam(op, OP_OUTPUT_LEVEL);
				case 27: return opParam(op, OP_VELOCITY_SENS);
				case 28: return PARAM_PITCH_RATE + pitchIndex;
				case 29: return PARAM_PITCH_LEVEL + pitchIndex;
				case 30: return PARAM_TRANSPOSE;
				default: return -1;
			}
		}
		if (mode == FUNCTION) {
			if (function == 0)
				return PARAM_MASTER_TUNE;
			if (function == 2)
				return PARAM_BEND_RANGE;
			// (lot 0812D repliques) POLY / MONO, PORTAMENTO MODE, GLISSANDO, PORTA TIME
			if (function == 1)
				return PARAM_POLY_MONO;
			if (function >= 4 && function <= 6)
				return function == 4 ? (int) PARAM_PORTA_MODE : function == 5 ? (int) PARAM_GLISSANDO : (int) PARAM_PORTA_TIME;
			if (function >= 16) {
				static const int base[4] = {PARAM_SOURCE_RANGE, PARAM_SOURCE_PITCH, PARAM_SOURCE_AMP, PARAM_SOURCE_BIAS};
				return base[(function - 16) % 4] + (function - 16) / 4;
			}
		}
		return -1;
	}

	static void noteName(int semitonesFromC, int octave, char* out) {
		static const char* const names[12] = {"C ", "C#", "D ", "D#", "E ", "F ", "F#", "G ", "G#", "A ", "A#", "B "};
		std::snprintf(out, 8, "%s%d", names[((semitonesFromC % 12) + 12) % 12], octave);
	}

	/** `name` on the left, `value` on the right, 16 characters. */
	static void line(char* out, const char* name, const char* value) {
		int room = 16 - (int) std::strlen(value);
		std::snprintf(out, 17, "%-*.*s%s", room, room, name, value);
	}

	void show(const char* first, const char* second) {
		std::snprintf(note[0], 17, "%-16.16s", first);
		std::snprintf(note[1], 17, "%-16.16s", second);
		message = 150;  // a second and a half
	}

	/** The second line of the display for the current parameter. */
	void describe(PanelHost& host, char* out) {
		static const char* const curves[4] = {"-LIN", "-EXP", "+EXP", "+LIN"};
		static const char* const waves[6] = {"TRIANGL", "SAW DWN", "SAW UP", "SQUARE", "SINE", "S/HOLD"};
		static const char* const sources[4] = {"WHEEL", "FOOT", "BREATH", "AFTER"};
		static const char* const inactive[16] = {"", "POLY MODE", "", "P BEND STEP  = 0", "PORTAMENTO  OFF", "GLISSANDO   OFF",
			"PORTA TIME  = 0", "MIDI: USE CABLES", "EDIT RECALL  N/A", "", "", "", "", "BATTERY  NONE", "CARTRIDGE   NONE",
			"CARTRIDGE   NONE"};
		char value[24], name[24];
		int id = currentParam();
		int v = id >= 0 ? (int) std::lround(host.get(id)) : 0;
		auto number = [&](const char* label) {
			std::snprintf(value, sizeof(value), "=%2d", v);
			line(out, label, value);
		};
		auto onOff = [&](const char* label) { line(out, label, v ? "=ON " : "=OFF"); };
		if (mode == FUNCTION) {
			if (function == 0) {
				std::snprintf(value, sizeof(value), "=%+4d", v - 128);
				line(out, "MASTER TUNE", value);
			}
			else if (function == 2)
				number("P BEND RANGE");
			else if (function == 1)  // (lot 0812D repliques)
				line(out, v ? "MONO MODE" : "POLY MODE", "");
			else if (function == 4) {
				bool mono = host.get(PARAM_POLY_MONO) >= 0.5f;
				line(out, mono ? (v ? "FULL TIME PORTA" : "FINGERED PORTA") : (v ? "SUS-KEY P FOLLOW" : "SUS-KEY P RETAIN"), "");
			}
			else if (function == 5)
				onOff("GLISSANDO");
			else if (function == 6)
				number("PORTA TIME");
			else if (function == 9)
				line(out, special == INIT_SURE ? "ARE YOU SURE ?" : "VOICE INIT ?", "");
			else if (function >= 16) {
				static const char* const what[4] = {"RANGE", "PITCH", "AMP", "EG B."};
				std::snprintf(name, sizeof(name), "%s %s", sources[(function - 16) / 4], what[(function - 16) % 4]);
				if ((function - 16) % 4 == 0)
					number(name);
				else
					onOff(name);
			}
			else
				line(out, inactive[function], "");
			return;
		}
		switch (button) {
			case 6: line(out, "ALGORITHM SELECT", ""); break;
			case 7: number("FEEDBACK"); break;
			case 8:
				std::snprintf(value, sizeof(value), "=%s", waves[clampi(v, 0, 5)]);
				line(out, "LFO WAVE", value);
				break;
			case 9: number("LFO SPEED"); break;
			case 10: number("LFO DELAY"); break;
			case 11: number("LFO PM DEPTH"); break;
			case 12: number("LFO AM DEPTH"); break;
			case 13: onOff("LFO KEY SYNC"); break;
			case 14: number("P MOD SENS."); break;
			case 15: number("A MOD SENS."); break;
			case 16:
				if (oscSync)
					onOff("OSC.KEY SYNC");
				else
					line(out, "OSC.MODE", v ? "=FIXED" : "=RATIO");
				break;
			case 17:
			case 18: {
				// The frequency that coarse and fine give together.
				int coarse = (int) std::lround(host.get(opParam(op, OP_COARSE)));
				int fine = (int) std::lround(host.get(opParam(op, OP_FINE)));
				if (host.get(opParam(op, OP_MODE)) >= 0.5f)
					std::snprintf(value, sizeof(value), "=%6.4gHz", std::pow(10.0, (coarse & 3) + fine / 100.0));
				else
					std::snprintf(value, sizeof(value), "=%5.2f", (coarse == 0 ? 0.5 : coarse) * (1.0 + fine / 100.0));
				line(out, button == 17 ? "F COARSE" : "F FINE", value);
				break;
			}
			case 19:
				std::snprintf(value, sizeof(value), "=%+d", v - 7);
				line(out, "OSC DETUNE", value);
				break;
			case 20:
				std::snprintf(name, sizeof(name), "EG  RATE %d", egIndex + 1);
				number(name);
				break;
			case 21:
				std::snprintf(name, sizeof(name), "EG LEVEL %d", egIndex + 1);
				number(name);
				break;
			case 22:
				value[0] = '=';
				noteName(v + 9, (v + 9) / 12 - 1, value + 1);
				line(out, "BREAK POINT", value);
				break;
			case 23:
				std::snprintf(value, sizeof(value), "=%s", curves[v & 3]);
				line(out, side ? "R KEY SCALE" : "L KEY SCALE", value);
				break;
			case 24: number(side ? "R SCALE DEPTH" : "L SCALE DEPTH"); break;
			case 25: number("RATE SCALING"); break;
			case 26: number("OUTPUT LEVEL"); break;
			case 27: number("KEY VELOCITY"); break;
			case 28:
				std::snprintf(name, sizeof(name), "P EG RATE %d", pitchIndex + 1);
				number(name);
				break;
			case 29:
				std::snprintf(name, sizeof(name), "P EG LEVEL %d", pitchIndex + 1);
				number(name);
				break;
			case 30:
				value[0] = '=';
				noteName(v, 1 + v / 12, value + 1);
				line(out, "MIDDLE C", value);
				break;
			default:
				std::snprintf(name, sizeof(name), "NAME %s", host.voiceName());
				line(out, name, "");
				break;
		}
	}

	void press(int b, PanelHost& host) {
		message = 0;
		if (b < 32 && held[B_STORE]) {
			// STORE held and a number: the voice goes into the memory.
			if (protect) {
				show("MEMORY PROTECTED", "");
			}
			else {
				host.storeVoice(b);
				voice = b;
				char text[17];
				std::snprintf(text, sizeof(text), "STORED IN INT %2d", b + 1);
				show(text, host.voiceName());
			}
			return;
		}
		if (special == INIT_ASK || special == INIT_SURE) {
			if (b == B_YES) {
				if (special == INIT_ASK) {
					special = INIT_SURE;
				}
				else {
					// After VOICE INIT the machine is in EDIT mode [ROM, button 10 of
					// the function mode].
					host.initVoice();
					special = NONE;
					mode = EDIT;
				}
				return;
			}
			special = NONE;
			if (b == B_NO)
				return;
		}
		if (b != B_YES && b != B_NO)
			special = NONE;
		switch (b) {
			case B_STORE: return;
			case B_EDIT: mode = EDIT; return;
			case B_FUNCTION: mode = FUNCTION; return;
			case B_MEMORY_INTERNAL: mode = PLAY; return;
			case B_MEMORY_CARTRIDGE: show("NOT READY !", "INSERT CARTRIDGE"); return;
			case B_PROTECT_INTERNAL: special = PROTECT; return;
			case B_PROTECT_CARTRIDGE: show("MEMORY PROTECT", "CARTRIDGE    ON"); return;
			case B_OPERATOR_SELECT:
				if (mode == EDIT)
					op = (op + 1) % kOps;
				return;
			case B_NO:
			case B_YES: {
				if (special == PROTECT) {
					protect = b == B_YES;
					return;
				}
				int id = currentParam();
				if (id >= 0) {
					ParamSpec spec = paramSpec(id);
					host.set(id, clampf(std::round(host.get(id)) + (b == B_YES ? 1.f : -1.f), spec.min, spec.max));
				}
				return;
			}
			default: break;
		}
		// A numbered button.
		if (mode == PLAY) {
			voice = b;
			host.loadVoice(b);
		}
		else if (mode == EDIT) {
			if (b < kOps) {
				// Operator on/off: button 1 is operator 1.
				int id = opParam(b, OP_ON);
				host.set(id, host.get(id) >= 0.5f ? 0.f : 1.f);
				return;
			}
			if (b == button) {
				// A second press goes on to the next of several parameters
				// that share a button.
				if (b == 16)
					oscSync ^= 1;
				else if (b == 20 || b == 21)
					egIndex = (egIndex + 1) % 4;
				else if (b == 23 || b == 24)
					side ^= 1;
				else if (b == 28 || b == 29)
					pitchIndex = (pitchIndex + 1) % 4;
			}
			button = b;
		}
		else {
			function = b;
			if (b == 9)
				special = INIT_ASK;
		}
	}

	/** To be called some hundred times a second. `down` are the B_COUNT
	buttons, `data` the DATA ENTRY slider (0..1). */
	void update(const bool* down, float data, PanelHost& host) {
		for (int b = 0; b < B_COUNT; b++) {
			bool pressed = down[b] && !held[b];
			held[b] = down[b];
			if (pressed)
				press(b, host);
		}
		if (slider < 0.f)
			slider = data;
		if (std::fabs(data - slider) > 1e-4f) {
			// The slider is absolute: it takes over the value when it moves.
			slider = data;
			int id = currentParam();
			if (special == PROTECT)
				protect = data >= 0.5f;
			else if (id >= 0) {
				ParamSpec spec = paramSpec(id);
				host.set(id, spec.min + std::round(clampf(data, 0.f, 1.f) * (spec.max - spec.min)));
			}
		}

		if (message > 0) {
			message--;
			std::memcpy(lcd, note, sizeof(lcd));
			return;
		}
		if (special == PROTECT) {
			std::snprintf(lcd[0], 17, "%-16s", "MEMORY PROTECT");
			line(lcd[1], "INTERNAL", protect ? "ON " : "OFF");
		}
		else if (mode == PLAY) {
			std::snprintf(lcd[0], 17, "INTERNAL VOICE%2d", voice + 1);
			std::snprintf(lcd[1], 17, "%-16.16s", host.voiceName());
		}
		else if (mode == EDIT) {
			char flags[7];
			for (int i = 0; i < kOps; i++)
				flags[i] = host.get(opParam(i, OP_ON)) >= 0.5f ? '1' : '0';
			flags[6] = 0;
			std::snprintf(lcd[0], 17, "ALG%2d %s OP%d", (int) std::lround(host.get(PARAM_ALGORITHM)) + 1, flags, op + 1);
			describe(host, lcd[1]);
		}
		else {
			std::snprintf(lcd[0], 17, "%-16s", "FUNCTION CONTROL");
			describe(host, lcd[1]);
		}
	}
};

}  // namespace fm7
