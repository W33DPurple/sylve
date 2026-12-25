// The way the CZ-101 is edited: a key of the PARAMETER or EFFECT section
// chooses what the two lines of the display show, CURSOR moves between the
// values of that display, VALUE changes the one under the cursor, ENV STEP
// walks through the eight steps of an envelope and SUSTAIN and END place its
// two points [Manual, pp. 7-11 and 28-39]. Free of <rack.hpp>.
//
// The parameters themselves belong to the host (they are the parameters of
// the Rack module): this only chooses which one the VALUE keys move, writes
// the display and says which indicators are lit.
#pragma once
#include "Params.hpp"

namespace cz101 {

/** What the panel needs from its host. */
struct PanelHost {
	virtual ~PanelHost() {}
	virtual float get(int param) = 0;
	virtual void set(int param, float value) = 0;
	/** A place of the memory into the parameters, and back: 0-15 are the
	internal tones, 16-31 those of the cartridge. */
	virtual void recall(int place) = 0;
	virtual void store(int place) = 0;
	/** COMPARE/RECALL: exchanges the tone being edited and the other one. */
	virtual void compare() = 0;
	virtual bool altered() = 0;
};

/** The indicators of the panel, as bits of Panel::leds. */
enum Led {
	LED_VIBRATO_ON,
	LED_PORTAMENTO_ON,
	LED_SOLO,
	LED_TONE_MIX,
	LED_PRESET,
	LED_INTERNAL,
	LED_CARTRIDGE,
	LED_COMPARE,
	LED_TONE,          // 8
	LED_SELECT = LED_TONE + 8,
	LED_LINE,          // 12, as the keys B_LINE
	LED_LINE_SELECT = LED_LINE + 12,  // 4: 1, 2, 1+2', 1+1'
	LED_RING = LED_LINE_SELECT + 4,
	LED_NOISE,
	LED_COUNT
};

struct Panel {
	enum Page {
		PAGE_TONE,       // the memory and the number of the tone
		PAGE_VIBRATO,
		PAGE_OCTAVE,
		PAGE_WAVE,
		PAGE_ENV,
		PAGE_FOLLOW,
		PAGE_DETUNE,
		PAGE_BEND_RANGE,
		PAGE_PORTAMENTO,
		PAGE_TRANSPOSE
	};
	enum Memory {
		MEMORY_PRESET,
		MEMORY_INTERNAL,
		MEMORY_CARTRIDGE
	};

	int page = PAGE_TONE;
	int line = 0, kind = ENV_DCW;  // for PAGE_WAVE, PAGE_ENV, PAGE_FOLLOW
	int step = 0;                  // for PAGE_ENV
	int cursor = 0;
	int memory = MEMORY_INTERNAL;
	int number = 0;                // 0-15
	bool select = false;           // the tone selectors are 9 to 16
	int writeTo = -1;              // WRITE is held and a memory is chosen
	bool held[B_COUNT] = {};
	int repeat = 0;
	int message = 0;               // updates left to show a message
	char note[2][17] = {};
	char lcd[2][17] = {"*INTERNAL* NO.01", "                "};
	int cursorLine = -1, cursorColumn = 0;  // where the cursor is drawn, line -1 if nowhere
	uint64_t leds = 0;

	static constexpr int kUpdatesPerSecond = 100;

	int fields() const {
		switch (page) {
			case PAGE_VIBRATO:
			case PAGE_DETUNE: return 4;
			case PAGE_WAVE:
			case PAGE_ENV: return 2;
			case PAGE_TONE: return 0;
			default: return 1;
		}
	}

	/** The parameter under the cursor, -1 if none. */
	int currentParam() const {
		static const int vibrato[4] = {PARAM_VIBRATO_WAVE, PARAM_VIBRATO_DELAY, PARAM_VIBRATO_RATE, PARAM_VIBRATO_DEPTH};
		static const int detune[4] = {PARAM_DETUNE_SIGN, PARAM_DETUNE_OCTAVE, PARAM_DETUNE_NOTE, PARAM_DETUNE_FINE};
		int c = clampi(cursor, 0, std::max(fields() - 1, 0));
		switch (page) {
			case PAGE_VIBRATO: return vibrato[c];
			case PAGE_OCTAVE: return PARAM_OCTAVE;
			case PAGE_WAVE: return waveParam(line, c);
			case PAGE_ENV: return c ? levelParam(line, kind, step) : rateParam(line, kind, step);
			case PAGE_FOLLOW: return followParam(line, kind);
			case PAGE_DETUNE: return detune[c];
			case PAGE_BEND_RANGE: return PARAM_BEND_RANGE;
			case PAGE_PORTAMENTO: return PARAM_PORTAMENTO_TIME;
			case PAGE_TRANSPOSE: return PARAM_TRANSPOSE;
			default: return -1;
		}
	}

	static void centre(char* out, const char* text) {
		int length = (int) std::strlen(text);
		int left = std::max((16 - length) / 2, 0);
		std::snprintf(out, 17, "%*s%-*.*s", left, "", 16 - left, 16 - left, text);
	}

	void show(const char* first, const char* second) {
		centre(note[0], first);
		centre(note[1], second);
		message = 3 * kUpdatesPerSecond / 2;
	}

	static int value(PanelHost& host, int id) {
		return (int) std::lround(host.get(id));
	}

	/** Writes the display of the current page, as the manual shows it
	[Manual, figures of pp. 28-39], and places the cursor. */
	void draw(PanelHost& host) {
		static const char* const keys[12] = {"G", "G#", "A", "A#", "B", "C", "C#", "D", "D#", "E", "F", "F#"};
		char text[40];
		cursorLine = -1;
		switch (page) {
			case PAGE_VIBRATO: {
				static const int columns[4] = {5, 15, 6, 15}, lines[4] = {0, 0, 1, 1};
				std::snprintf(lcd[0], 17, "WAVE=%d  DELAY=%02d", value(host, PARAM_VIBRATO_WAVE), value(host, PARAM_VIBRATO_DELAY));
				std::snprintf(lcd[1], 17, "RATE=%02d DEPTH=%02d", value(host, PARAM_VIBRATO_RATE), value(host, PARAM_VIBRATO_DEPTH));
				cursorLine = lines[cursor & 3];
				cursorColumn = columns[cursor & 3];
				break;
			}
			case PAGE_OCTAVE: {
				int v = value(host, PARAM_OCTAVE);
				centre(lcd[0], "OCTAVE");
				if (v)
					std::snprintf(text, sizeof(text), "RANGE=%+d", v);
				else
					std::snprintf(text, sizeof(text), "RANGE=0");
				centre(lcd[1], text);
				cursorLine = 1;
				cursorColumn = v ? 11 : 10;
				break;
			}
			case PAGE_WAVE:
				centre(lcd[0], "WAVE FORM");
				std::snprintf(lcd[1], 17, "FIRST=%d SECOND=%d", value(host, waveParam(line, 0)), value(host, waveParam(line, 1)));
				cursorLine = 1;
				cursorColumn = cursor ? 15 : 6;
				break;
			case PAGE_ENV: {
				static const char* const names[3] = {"PITCH", "WAVE ", "AMP  "};
				const char* point = "   ";
				if (value(host, endParam(line, kind)) == step + 1)
					point = "END";
				else if (value(host, sustainParam(line, kind)) == step + 1)
					point = "SUS";
				// The end point has level 0 [Manual, p. 32].
				int level = value(host, endParam(line, kind)) == step + 1 ? 0 : value(host, levelParam(line, kind, step));
				std::snprintf(lcd[0], 17, "%s STEP%d  %s", names[kind], step + 1, point);
				std::snprintf(lcd[1], 17, "RATE=%02d LEVEL=%02d", value(host, rateParam(line, kind, step)), level);
				cursorLine = 1;
				cursorColumn = cursor ? 15 : 6;
				break;
			}
			case PAGE_FOLLOW:
				centre(lcd[0], "KEY FOLLOW");
				std::snprintf(lcd[1], 17, " %s  RANGE=%d  ", kind == ENV_DCA ? "AMP " : "WAVE", value(host, followParam(line, kind)));
				cursorLine = 1;
				cursorColumn = 13;
				break;
			case PAGE_DETUNE: {
				static const int columns[4] = {8, 15, 6, 15}, lines[4] = {0, 0, 1, 1};
				std::snprintf(lcd[0], 17, "DETUNE (%c) OCT=%d", value(host, PARAM_DETUNE_SIGN) ? '-' : '+',
					value(host, PARAM_DETUNE_OCTAVE));
				std::snprintf(lcd[1], 17, "NOTE=%02d  FINE=%02d", value(host, PARAM_DETUNE_NOTE), value(host, PARAM_DETUNE_FINE));
				cursorLine = lines[cursor & 3];
				cursorColumn = columns[cursor & 3];
				break;
			}
			case PAGE_BEND_RANGE:
				centre(lcd[0], "BEND RANGE");
				std::snprintf(text, sizeof(text), "RANGE=%02d", value(host, PARAM_BEND_RANGE));
				centre(lcd[1], text);
				cursorLine = 1;
				cursorColumn = 11;
				break;
			case PAGE_PORTAMENTO:
				centre(lcd[0], "PORTAMENTO");
				std::snprintf(text, sizeof(text), "TIME=%02d", value(host, PARAM_PORTAMENTO_TIME));
				centre(lcd[1], text);
				cursorLine = 1;
				cursorColumn = 10;
				break;
			case PAGE_TRANSPOSE:
				centre(lcd[0], "KEY TRANSPOSE");
				std::snprintf(text, sizeof(text), "KEY=%s", keys[clampi(value(host, PARAM_TRANSPOSE) + 5, 0, 11)]);
				centre(lcd[1], text);
				cursorLine = 1;
				cursorColumn = (16 - (int) std::strlen(text)) / 2 + (int) std::strlen(text) - 1;
				break;
			default:
				// The machine names its preset tones here; the tones of the
				// internal memory and of a cartridge have no name.
				std::snprintf(lcd[0], 17, "%sNO.%02d", memory == MEMORY_CARTRIDGE ? "*CARTRIDGE*" : "*INTERNAL* ", number + 1);
				centre(lcd[1], host.altered() ? "(EDITED)" : "");
				break;
		}
	}

	/** INITIALIZE held and a key of the PARAMETER section: that parameter goes
	back to its initialized data [Manual, pp. 35-36]. */
	void initialize(int b, PanelHost& host) {
		auto reset = [&](int id) { host.set(id, paramSpec(id).def); };
		if (b == B_VIBRATO) {
			for (int id = PARAM_VIBRATO_WAVE; id <= PARAM_VIBRATO_DEPTH; id++)
				reset(id);
		}
		else if (b == B_OCTAVE) {
			reset(PARAM_OCTAVE);
		}
		else if (b == B_DETUNE) {
			for (int id = PARAM_DETUNE_SIGN; id <= PARAM_DETUNE_FINE; id++)
				reset(id);
		}
		else if (b >= B_LINE && b < B_LINE + 12) {
			int l = (b - B_LINE) / 6, which = (b - B_LINE) % 6;
			static const int kinds[6] = {ENV_DCO, ENV_DCO, ENV_DCW, ENV_DCW, ENV_DCA, ENV_DCA};
			int k = kinds[which];
			if (which == 0) {
				reset(waveParam(l, 0));
				reset(waveParam(l, 1));
			}
			else if (which == 2 || which == 4) {
				reset(followParam(l, k));
			}
			else {
				reset(sustainParam(l, k));
				reset(endParam(l, k));
				for (int i = 0; i < kSteps; i++) {
					reset(rateParam(l, k, i));
					reset(levelParam(l, k, i));
				}
			}
		}
	}

	void change(int direction, PanelHost& host) {
		int id = currentParam();
		if (id < 0)
			return;
		ParamSpec spec = paramSpec(id);
		host.set(id, clampf(std::round(host.get(id)) + direction, spec.min, spec.max));
	}

	void press(int b, PanelHost& host) {
		message = 0;
		if (b >= B_TONE && b < B_TONE + 8) {
			int n = b - B_TONE + (select ? 8 : 0);
			if (held[B_WRITE]) {
				// WRITE held, a memory, then a tone selector [Manual, p. 22].
				if (writeTo < 0) {
					show("WRITE", "SELECT MEMORY!");
					return;
				}
				host.store((writeTo == MEMORY_CARTRIDGE ? 16 : 0) + n);
				memory = writeTo;
				number = n;
				page = PAGE_TONE;
				char text[17];
				std::snprintf(text, sizeof(text), "%s NO.%02d", memory == MEMORY_CARTRIDGE ? "CARTRIDGE" : "INTERNAL", n + 1);
				show("WRITTEN IN", text);
				return;
			}
			if (memory == MEMORY_PRESET)
				memory = MEMORY_INTERNAL;
			number = n;
			host.recall((memory == MEMORY_CARTRIDGE ? 16 : 0) + n);
			page = PAGE_TONE;
			return;
		}
		if (b >= B_LINE && b < B_LINE + 12) {
			if (held[B_INITIALIZE])
				initialize(b, host);
			int which = (b - B_LINE) % 6;
			line = (b - B_LINE) / 6;
			if (which == 0) {
				page = PAGE_WAVE;
			}
			else if (which == 2 || which == 4) {
				page = PAGE_FOLLOW;
				kind = which == 2 ? ENV_DCW : ENV_DCA;
			}
			else {
				int k = which == 1 ? ENV_DCO : (which == 3 ? ENV_DCW : ENV_DCA);
				// Back on the same envelope, the step stays; a new one starts
				// at step 1.
				if (page != PAGE_ENV || kind != k)
					step = 0;
				page = PAGE_ENV;
				kind = k;
			}
			cursor = 0;
			return;
		}
		switch (b) {
			case B_BEND_RANGE: page = PAGE_BEND_RANGE; cursor = 0; break;
			case B_PORTAMENTO_TIME: page = PAGE_PORTAMENTO; cursor = 0; break;
			case B_TRANSPOSE: page = PAGE_TRANSPOSE; cursor = 0; break;
			case B_VIBRATO_ON:
				// Does nothing when the depth of the vibrato is 0 [Manual, p. 7].
				if (value(host, PARAM_VIBRATO_DEPTH) > 0)
					host.set(PARAM_VIBRATO_ON, host.get(PARAM_VIBRATO_ON) >= 0.5f ? 0.f : 1.f);
				break;
			case B_PORTAMENTO_ON: host.set(PARAM_PORTAMENTO_ON, host.get(PARAM_PORTAMENTO_ON) >= 0.5f ? 0.f : 1.f); break;
			case B_SOLO: host.set(PARAM_SOLO, host.get(PARAM_SOLO) >= 0.5f ? 0.f : 1.f); break;
			case B_TONE_MIX: show("TONE MIX", "NOT AVAILABLE"); break;
			case B_MIDI: show("MIDI", "NOT AVAILABLE"); break;
			case B_PRESET: show("*PRESET*", "NO PRESET TONES"); break;
			case B_INTERNAL:
			case B_CARTRIDGE: {
				int m = b == B_INTERNAL ? MEMORY_INTERNAL : MEMORY_CARTRIDGE;
				if (held[B_WRITE]) {
					writeTo = m;
					show("WRITE", "SELECT TONE NO.");
				}
				else {
					memory = m;
					page = PAGE_TONE;
				}
				break;
			}
			case B_COMPARE: host.compare(); break;
			case B_SELECT: select = !select; break;
			case B_WRITE: writeTo = -1; break;
			case B_VALUE_DOWN: change(-1, host); break;
			case B_VALUE_UP: change(+1, host); break;
			case B_CURSOR_LEFT: cursor = std::max(cursor - 1, 0); break;
			case B_CURSOR_RIGHT: cursor = std::min(cursor + 1, std::max(fields() - 1, 0)); break;
			case B_STEP_UP:
			case B_STEP_DOWN:
				if (page == PAGE_ENV) {
					// The steps stop at the end point and go round [Manual, p. 31].
					int end = clampi(value(host, endParam(line, kind)), 1, kSteps);
					if (b == B_STEP_UP)
						step = step + 1 >= end ? 0 : step + 1;
					else
						step = step == 0 ? end - 1 : std::min(step, end) - 1;
				}
				break;
			case B_SUSTAIN:
				if (page == PAGE_ENV) {
					// A second press takes the point away.
					int id = sustainParam(line, kind);
					host.set(id, value(host, id) == step + 1 ? 0.f : (float) (step + 1));
				}
				break;
			case B_END:
				if (page == PAGE_ENV) {
					// Taken away, the end point goes back to step 8.
					int id = endParam(line, kind);
					host.set(id, value(host, id) == step + 1 ? (float) kSteps : (float) (step + 1));
				}
				break;
			case B_VIBRATO:
				if (held[B_INITIALIZE])
					initialize(b, host);
				page = PAGE_VIBRATO;
				cursor = 0;
				break;
			case B_OCTAVE:
				if (held[B_INITIALIZE])
					initialize(b, host);
				page = PAGE_OCTAVE;
				cursor = 0;
				break;
			case B_DETUNE:
				if (held[B_INITIALIZE])
					initialize(b, host);
				page = PAGE_DETUNE;
				cursor = 1;  // on OCT [Manual, p. 34]
				break;
			case B_LINE_SELECT:
				// 1, 2, 1+2', 1+1' and round again [Manual, p. 35].
				host.set(PARAM_LINE_SELECT, (float) ((value(host, PARAM_LINE_SELECT) + 1) % 4));
				break;
			case B_RING:
			case B_NOISE:
				// Only with two lines, and never both [Manual, p. 35].
				if (value(host, PARAM_LINE_SELECT) >= LINE_1_2) {
					int id = b == B_RING ? PARAM_RING : PARAM_NOISE, other = b == B_RING ? PARAM_NOISE : PARAM_RING;
					bool on = host.get(id) < 0.5f;
					host.set(id, on ? 1.f : 0.f);
					if (on)
						host.set(other, 0.f);
				}
				break;
			case B_TUNE_DOWN:
			case B_TUNE_UP: {
				int tune = clampi(value(host, PARAM_MASTER_TUNE) + (b == B_TUNE_UP ? 1 : -1), -64, 63);
				// Both keys together: back to the pitch of the machine.
				if (held[B_TUNE_DOWN] && held[B_TUNE_UP])
					tune = 5;
				host.set(PARAM_MASTER_TUNE, (float) tune);
				char text[17];
				std::snprintf(text, sizeof(text), "A4=%.1fHz", 440.0 * std::pow(2.0, tune / 64.0 / 12.0));
				show("MASTER TUNE", text);
				break;
			}
			default: break;
		}
	}

	/** To be called kUpdatesPerSecond times a second. `down` are the B_COUNT
	keys. */
	void update(const bool* down, PanelHost& host) {
		for (int b = 0; b < B_COUNT; b++) {
			bool pressed = down[b] && !held[b];
			held[b] = down[b];
			if (pressed) {
				press(b, host);
				repeat = 0;
			}
		}
		// A VALUE key kept down goes on by itself [Manual, p. 9].
		if (held[B_VALUE_DOWN] != held[B_VALUE_UP]) {
			repeat++;
			if (repeat > kUpdatesPerSecond / 2 && repeat % 5 == 0)
				change(held[B_VALUE_UP] ? +1 : -1, host);
		}
		if (!held[B_WRITE])
			writeTo = -1;

		// The step shown stays within the envelope.
		if (page == PAGE_ENV)
			step = clampi(step, 0, clampi(value(host, endParam(line, kind)), 1, kSteps) - 1);
		cursor = clampi(cursor, 0, std::max(fields() - 1, 0));

		int lineSelect = clampi(value(host, PARAM_LINE_SELECT), 0, 3);
		bool two = lineSelect >= LINE_1_2;
		uint64_t l = 0;
		auto light = [&](int led, bool on) {
			if (on)
				l |= (uint64_t) 1 << led;
		};
		light(LED_VIBRATO_ON, host.get(PARAM_VIBRATO_ON) >= 0.5f && value(host, PARAM_VIBRATO_DEPTH) > 0);
		light(LED_PORTAMENTO_ON, host.get(PARAM_PORTAMENTO_ON) >= 0.5f);
		light(LED_SOLO, host.get(PARAM_SOLO) >= 0.5f);
		light(LED_INTERNAL, held[B_WRITE] ? writeTo == MEMORY_INTERNAL : memory == MEMORY_INTERNAL);
		light(LED_CARTRIDGE, held[B_WRITE] ? writeTo == MEMORY_CARTRIDGE : memory == MEMORY_CARTRIDGE);
		light(LED_COMPARE, host.altered());
		// All the indicators of the PROGRAMMER section go out while WRITE is
		// held [Manual, p. 22].
		if (!held[B_WRITE] && (number >= 8) == select)
			light(LED_TONE + number % 8, true);
		light(LED_SELECT, select);
		if (page == PAGE_WAVE)
			light(LED_LINE + 6 * line, true);
		else if (page == PAGE_ENV)
			light(LED_LINE + 6 * line + 1 + 2 * kind, true);
		else if (page == PAGE_FOLLOW)
			light(LED_LINE + 6 * line + (kind == ENV_DCA ? 4 : 2), true);
		light(LED_LINE_SELECT + lineSelect, true);
		light(LED_RING, two && host.get(PARAM_RING) >= 0.5f);
		light(LED_NOISE, two && host.get(PARAM_NOISE) >= 0.5f);
		leds = l;

		if (message > 0) {
			message--;
			std::memcpy(lcd, note, sizeof(lcd));
			cursorLine = -1;
			return;
		}
		if (held[B_WRITE]) {
			centre(lcd[0], "WRITE");
			centre(lcd[1], writeTo < 0 ? "SELECT MEMORY!" : "SELECT TONE NO.");
			cursorLine = -1;
			return;
		}
		draw(host);
	}
};

}  // namespace cz101
