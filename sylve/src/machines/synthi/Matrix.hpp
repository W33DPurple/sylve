// The patchboard of the Synthi AKS: 16 rows of outputs, 16 columns of
// inputs, a pin with a resistor where a row meets a column. Free of
// <rack.hpp>. See Common.hpp for the sources.
//
// [Handbook p.14-18]: rows (sources) 1-16 and columns (destinations) A-P, as
// in the enums below; "the devices in the SYNTHI are not connected
// internally"; "patches will be described by a letter A - P and a number
// 1 - 16" (H7 = noise into the filter); "Other devices can be mixed by the
// simple expedient of putting several pins in one column" [p.42].
// [Hinton]: "The standard patchpins contain 2k7 5 % resistors and the red
// precision pins contain 2 % resistors"; "The circuitry driving the matrix is
// not low impedance, often it is directly off the level pot wiper (!) which
// means that as you add pins or change output levels any existing settings
// are altered and interact"; "the TC resistor forms part of a potential
// divider with a 12k input resistor plus a 2.7k pin resistor". Green pins
// "are attenuating" (the VCS3 patch sheet, quoted by the search, not saved).
//
// Model: each column is a summing node at virtual earth; a pin of resistance
// R passes (2k7 / R) of the voltage of its row: a white or red pin passes it
// whole, a green one (68k, est.) 1/25 of it (-28 dB). A row behind a level pot
// sees its pins as a load: its voltage falls by 1 / (1 + Rs G), G the sum of
// the conductances of its pins, Rs the pot's source resistance at its
// setting, Rpot a (1 - a) with Rpot = 1k (est.: the pot is not documented; a
// 10k would halve a row at the middle of its pot with one pin). With
// tolerance on, each white hole is off by up to 5 %, each red one by 2 %
// (fixed for the hole, from a hash; est.); off by default (the pins of a
// calibrated machine).
#pragma once
#include "Common.hpp"

namespace synthi {

enum Row {
	R_CH1,        // 1  output channel 1 (after its LEVEL)
	R_CH2,        // 2  output channel 2
	R_OSC1,       // 3  oscillator 1: sine + ramp
	R_OSC2,       // 4  oscillator 2: square + triangle
	R_OSC3_SQ,    // 5  oscillator 3: square
	R_OSC3_TRI,   // 6  oscillator 3: triangle
	R_NOISE,      // 7
	R_IN1,        // 8  input amplifier 1 (the keyboard's pitch on the AKS)
	R_IN2,        // 9  input amplifier 2 (the keyboard's dynamic)
	R_FILTER,     // 10
	R_TRAPEZOID,  // 11
	R_ENV,        // 12 envelope signal
	R_RING,       // 13
	R_REVERB,     // 14
	R_STICK_X,    // 15 joystick, horizontal
	R_STICK_Y,    // 16 joystick, vertical (the sequencer when its RANGE is at 0)
	ROWS
};

enum Col {
	C_CH1,       // A  output channel 1, signal
	C_METER,     // B  the meter
	C_CH2,       // C  output channel 2, signal
	C_ENV,       // D  envelope shaper, signal
	C_RING_A,    // E  ring modulator, input 1
	C_RING_B,    // F  ring modulator, input 2
	C_REVERB,    // G  reverberation, signal
	C_FILTER,    // H  filter, signal
	C_OSC1,      // I  oscillator 1 frequency
	C_OSC2,      // J  oscillator 2 frequency
	C_OSC3,      // K  oscillator 3 frequency
	C_DECAY,     // L  decay time
	C_REV_MIX,   // M  reverberation mix
	C_FILT_FREQ, // N  filter frequency
	C_CH1_LEVEL, // O  output channel 1 level
	C_CH2_LEVEL, // P  output channel 2 level
	COLS
};

enum Pin : uint8_t { PIN_NONE, PIN_WHITE, PIN_RED, PIN_GREEN, PIN_KINDS };

static constexpr float kPinOhms = 2700.f;   // [Hinton]
static constexpr float kGreenOhms = 68000.f;  // (est.)
static constexpr float kPotOhms = 1000.f;   // (est.)

constexpr const char* kRowNames[ROWS] = {"Ch 1", "Ch 2", "Osc 1", "Osc 2", "Osc 3 Sq", "Osc 3 Tri", "Noise", "Input 1",
	"Input 2", "Filter", "Trapezoid", "Env Sig", "Ring Mod", "Reverb", "Stick X", "Stick Y"};
constexpr const char* kColNames[COLS] = {"Ch 1", "Meter", "Ch 2", "Env", "Ring 1", "Ring 2", "Reverb", "Filter", "Osc 1 F",
	"Osc 2 F", "Osc 3 F", "Decay", "Rev Mix", "Filt F", "Ch 1 Lvl", "Ch 2 Lvl"};

/** The tolerance of hole (r, c): -1..1, the same for ever (a hash). */
inline float holeError(int r, int c) {
	uint32_t h = (uint32_t) (r * 16 + c + 1) * 2654435761u;
	h ^= h >> 15;
	h *= 2246822519u;
	h ^= h >> 13;
	return (float) (h & 0xFFFF) / 32767.5f - 1.f;
}

inline float pinOhms(int pin, int r, int c, bool tolerance) {
	switch (pin) {
		case PIN_WHITE: return kPinOhms * (tolerance ? 1.f + 0.05f * holeError(r, c) : 1.f);
		case PIN_RED: return kPinOhms * (tolerance ? 1.f + 0.02f * holeError(r, c) : 1.f);
		case PIN_GREEN: return kGreenOhms;
		default: return 0.f;
	}
}

struct Matrix {
	uint8_t pin[ROWS][COLS] = {};
	// What the pins make of it, recomputed when a pin moves.
	struct Active {
		uint8_t row, col;
		float gain;  // 2k7 / R
	};
	Active active[ROWS * COLS];
	int count = 0;
	float conductance[ROWS] = {};  // siemens, the load of each row
	bool dirty = true;
	bool tolerance = false;

	void clear() {
		for (auto& r : pin)
			for (auto& p : r)
				p = PIN_NONE;
		dirty = true;
	}
	void set(int r, int c, int kind) {
		if (r < 0 || r >= ROWS || c < 0 || c >= COLS)
			return;
		uint8_t k = (uint8_t) (kind >= 0 && kind < PIN_KINDS ? kind : PIN_NONE);
		if (pin[r][c] != k) {
			pin[r][c] = k;
			dirty = true;
		}
	}
	void setTolerance(bool on) {
		if (on != tolerance) {
			tolerance = on;
			dirty = true;
		}
	}
	void rebuild() {
		count = 0;
		for (int r = 0; r < ROWS; r++) {
			conductance[r] = 0.f;
			for (int c = 0; c < COLS; c++) {
				if (pin[r][c] == PIN_NONE)
					continue;
				float ohms = pinOhms(pin[r][c], r, c, tolerance);
				conductance[r] += 1.f / ohms;
				active[count++] = {(uint8_t) r, (uint8_t) c, kPinOhms / ohms};
			}
		}
		dirty = false;
	}
	/** The columns for the rows' open voltages; `sourceOhms` is each row's
	source resistance (0: an amplifier). */
	void route(const float* rows, const float* sourceOhms, float* cols) {
		if (dirty)
			rebuild();
		float loaded[ROWS];
		for (int r = 0; r < ROWS; r++)
			loaded[r] = rows[r] / (1.f + sourceOhms[r] * conductance[r]);
		for (int c = 0; c < COLS; c++)
			cols[c] = 0.f;
		for (int i = 0; i < count; i++)
			cols[active[i].col] += active[i].gain * loaded[active[i].row];
	}
};

/** The source resistance of a row behind a level pot at `level` (0..10). */
inline float potOhms(float level) {
	float a = clampf(level, 0.f, 10.f) / 10.f;
	return kPotOhms * a * (1.f - a);
}

}  // namespace synthi
