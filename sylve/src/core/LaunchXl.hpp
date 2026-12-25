#pragma once
// (lot 0612) The Novation Launch Control XL (mk2, USB 1235:0061) played by
// Push Core with no MIDI-Map: a column of the XL = a channel of the bank of
// Core's channels the wall shows (1-8 or 9-16). Pure C++17, no Rack header
// (tests/test_launch_xl.cpp); the ports, the menu and the params are Core's
// (core/PushCore.cpp).
//
//   faders            CC 77-84   level of the channel
//   knobs, top row    CC 13-20   PLAY: the machine of the channel (core/XlPlay.hpp)
//   knobs, middle     CC 29-36     (lot 0612, lcxl2: its colour, energy, space)
//   knobs, bottom     CC 49-56   MIX (Device): send A, send B, pan, as before
//   Device            note 105             PLAY <> MIX (lit in MIX)
//   Track Focus       notes 41-44, 57-60   MUTE (Core's gesture: MUTE QUANT)
//   Track Control     notes 73-76, 89-92   SOLO
//   Left / Right      CC 106 / 107         Core's channels 1-8 / 9-16
//   Record Arm held   note 108             + a mute / solo button = now
// (lot 0612, xlultime) What the knobs, Device, side Mute / Solo and the
// arrows do in each template (a mode): core/XlModes.hpp; the table above is
// the mode JEU of factory template 1 (the XL out of its box).
// The numbers are those of the factory templates (template 1 = MIDI channel 9);
// every channel is heard, so a user template with the same numbers plays too.
//
// The knobs and faders take the value over ("pickup"): a control that is not
// where the param is moves nothing until it reaches or crosses the param's
// value, then follows. Anything else that moves the param (the Push, a scene,
// Undo) lets it go again: no jump, ever.
//
// The LEDs go by the XL's own System Exclusive (Programmer's Reference,
// "Set LEDs": F0 00 20 29 02 11 78 <template> <index> <value>... F7): it
// lights any template, whatever its notes and channel.
#include "Wall.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace lcxl {

constexpr int kCols = 8;
/// Factory template 1 (MIDI channel 9): the template the LEDs go to until the
/// XL says another one.
constexpr int kDefaultTemplate = 8;

/// The port's name, as Rack lists it: "Launch Control XL" or "Launch Control
/// XL 2" (a second unit). Windows also lists "MIDIIN2 (Launch Control XL)" /
/// "MIDIOUT2 (...)", the second port of the device: not that one.
inline bool isPortName(const char* name) {
	if (!name || !std::strstr(name, "Launch Control XL"))
		return false;
	return !std::strstr(name, "MIDIIN") && !std::strstr(name, "MIDIOUT");
}

enum class Kind : uint8_t {
	None,
	Fader,     // col, value 0-127
	SendA,     // col, value
	SendB,     // col, value
	Pan,       // col, value
	Mute,      // col, down: a Track Focus button
	Solo,      // col, down: a Track Control button
	Device,    // down: the side buttons
	SideMute,
	SideSolo,
	RecArm,
	Up,        // down: the arrows (CC 104-107)
	Down,
	Left,
	Right,
	Template,  // value: the template the XL changed to (its sysex)
	Surface,   // (lot 0712, xl3) value: the XL 3's surface mode (core/XlDevice.hpp)
};

struct Action {
	Kind kind = Kind::None;
	int col = -1;
	int value = 0;
	bool down = false;
	int channel = -1;  // the MIDI channel it came on (0-15), -1 for a sysex
	int rel = 0;       // (lot 0712, xl3) an endless encoder: its steps (+ clockwise), 0 = absolute
};

/// The column of a number in a row of 8 that is `first` .. `first + 7`.
inline int inRow(int n, int first) { return n >= first && n < first + kCols ? n - first : -1; }
/// The column of a button row cut in two halves of 4 (41-44 and 57-60).
inline int inHalves(int n, int left, int right) {
	if (n >= left && n < left + 4)
		return n - left;
	if (n >= right && n < right + 4)
		return 4 + n - right;
	return -1;
}

/// One MIDI message from the XL into an action (Kind::None: not one of its).
inline Action decode(const uint8_t* b, int size) {
	Action a;
	if (!b || size <= 0)
		return a;
	// The XL changed template: F0 00 20 29 02 11 77 <template> F7.
	if (b[0] == 0xF0) {
		static const uint8_t kHead[7] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0x11, 0x77};
		if (size >= 9 && std::memcmp(b, kHead, 7) == 0 && b[7] < 16) {
			a.kind = Kind::Template;
			a.value = b[7];
		}
		return a;
	}
	if (size < 3)
		return a;
	const int status = b[0] & 0xF0, num = b[1] & 0x7F, val = b[2] & 0x7F;
	a.channel = b[0] & 0x0F;
	if (status == 0xB0) {
		int c;
		a.value = val;
		if ((c = inRow(num, 77)) >= 0) { a.kind = Kind::Fader; a.col = c; }
		else if ((c = inRow(num, 13)) >= 0) { a.kind = Kind::SendA; a.col = c; }
		else if ((c = inRow(num, 29)) >= 0) { a.kind = Kind::SendB; a.col = c; }
		else if ((c = inRow(num, 49)) >= 0) { a.kind = Kind::Pan; a.col = c; }
		else if (num >= 104 && num <= 107) {
			static const Kind k[4] = {Kind::Up, Kind::Down, Kind::Left, Kind::Right};
			a.kind = k[num - 104];
			a.down = val > 0;
		}
		return a;
	}
	if (status != 0x90 && status != 0x80)
		return a;
	a.down = status == 0x90 && val > 0;
	a.value = val;
	int c;
	if ((c = inHalves(num, 41, 57)) >= 0) { a.kind = Kind::Mute; a.col = c; }
	else if ((c = inHalves(num, 73, 89)) >= 0) { a.kind = Kind::Solo; a.col = c; }
	else if (num >= 105 && num <= 108) {
		static const Kind k[4] = {Kind::Device, Kind::SideMute, Kind::SideSolo, Kind::RecArm};
		a.kind = k[num - 105];
	}
	return a;
}

/// The template of a channel: the factory templates are on channels 9-16
/// (template 8-15), the user ones on 1-8 (0-7): the channel number itself.
inline int templateOfChannel(int channel) { return channel >= 0 && channel < 16 ? channel : kDefaultTemplate; }

// --- pickup ---------------------------------------------------------------------
/// What the XL knows of one param (16 channels x level, send A, send B, pan).
struct Catch {
	bool caught = false;
	float written = -1.f;  // the value it last wrote (0..1), -1 = none
	float at = -1.f;       // (trous) where the control was when it wrote it
};
constexpr float kCatchNear = 0.025f;  // about 3 steps of 127
constexpr float kMovedElsewhere = 0.002f;

/// A control at `hw` (0..1), at `prevHw` before (-1: not known), on a param at
/// `param` (0..1): whether the control writes it now. The control takes it
/// when it is near or crosses it; it lets go when the param was moved by
/// something else since its last write, or when the control itself moved
/// without this param (the other bank, another mode, the XL's own Custom Mode,
/// the cable out: `prevHw` not where it wrote, or not known): the fader left at
/// 0.2 on a channel and found at 0.9 threw its level to 0.9 at the first touch.
inline bool pickup(Catch& c, float param, float hw, float prevHw) {
	if (c.caught && (c.written < 0.f || std::fabs(param - c.written) > kMovedElsewhere))
		c.caught = false;
	if (c.caught && (prevHw < 0.f || std::fabs(prevHw - c.at) > kMovedElsewhere))
		c.caught = false;
	if (!c.caught) {
		bool near = std::fabs(hw - param) <= kCatchNear;
		bool crossed = prevHw >= 0.f && (prevHw - param) * (hw - param) <= 0.f;
		if (!near && !crossed)
			return false;
		c.caught = true;
	}
	c.written = hw;
	c.at = hw;
	return true;
}

/// (lot 0712, xl3) An endless encoder turned `steps` from a param at `param`:
/// where it goes (127 steps a turn, as the mk2's pot). It starts from the
/// param, so the pickup takes it at once: no jump, nothing to look for.
constexpr float kRelStep = 1.f / 127.f;
inline float relTarget(float param, int steps) {
	const float v = param + static_cast<float>(steps) * kRelStep;
	return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}

/// (lcxl2) A knob on a machine's control: the machine publishes where its
/// control is (`now`), the last ask it took (`done`) and what the control held
/// right after it took it (`took`); Core's last ask is `asked`. While an ask
/// of Core is on its way the control is where Core put it (c.written); once
/// taken, what the machine held then is Core's value (a switch rounds it, a
/// law maps it): adopted once, so that the pickup does not take its own write
/// for a move of something else, and still sees a scene that came after.
inline float machineValue(Catch& c, float now, float took, uint32_t asked, uint32_t done, uint32_t& adopted) {
	if (done != asked)
		return c.written >= 0.f ? c.written : now;
	if (adopted != done) {
		adopted = done;
		if (c.caught && c.written >= 0.f && took >= 0.f)
			c.written = took;
	}
	return now;
}

/// (lcxl2) The column a machine heard on no channel (ORAGE, on Core's master)
/// takes: the last one of the bank with nothing heard, -1 = none free.
inline int spareColumn(const bool* has) {
	for (int c = kCols - 1; c >= 0; c--)
		if (!has[c])
			return c;
	return -1;
}

// --- banks ----------------------------------------------------------------------
/// Left (-1) / Right (+1): the bank of the wall (console_.bank) for Core's
/// channels 1-8 / 9-16. The XL only plays Core's own channels: from a bank of
/// a MindMeld it goes to Core's 1-8. 9-16 only exists with a ninth machine.
inline int bankStep(const wall::Banks& b, int bank, int dir) {
	int cur = b.isCore(b.clamp(bank)) ? b.clamp(bank) - b.console : -1;
	int last = b.core > 1 ? 1 : 0;
	int to = cur < 0 ? 0 : cur + (dir > 0 ? 1 : (dir < 0 ? -1 : 0));
	to = to < 0 ? 0 : (to > last ? last : to);
	return b.console + to;
}
/// The first channel the XL plays (0 or 8): Core's 1-8 when a MindMeld bank is shown.
inline int baseOf(const wall::Banks& b, int bank) { return b.coreFirst(b.clamp(bank)); }

// --- LEDs -----------------------------------------------------------------------
/// The velocity byte: 16 x green + red + 12 (copy and clear: shown at once).
enum Led : uint8_t {
	Off = 12,
	RedLow = 13,
	RedFull = 15,
	AmberLow = 29,
	AmberFull = 63,
	YellowFull = 62,
	GreenLow = 28,
	GreenFull = 60,
};
/// The LEDs' indices (Programmer's Reference, "Set LEDs").
constexpr int kLedKnobs = 0;    // 0-7 top row, 8-15 middle, 16-23 bottom
constexpr int kLedFocus = 24;   // the top row of buttons (Track Focus)
constexpr int kLedControl = 32; // the bottom row (Track Control)
constexpr int kLedSide = 40;    // Device, Mute, Solo, Record Arm
constexpr int kLedArrows = 44;  // Up, Down, Left, Right
constexpr int kLeds = 48;

struct Column {
	bool has = false;          // a machine is heard on the channel
	// (lcxl2) PLAY: the knobs reach a machine (its line of core/XlPlay.hpp),
	// each lit full while it holds its control (caught), low while it looks for it.
	bool play = false;
	bool held[3] = {false, false, false};
	bool mute = false, solo = false;
	bool mutePending = false;  // waits for MUTE QUANT's line
	bool soloPending = false;
};
struct Leds {
	uint8_t v[kLeds];
	bool operator==(const Leds& o) const { return std::memcmp(v, o.v, sizeof(v)) == 0; }
	bool operator!=(const Leds& o) const { return !(*this == o); }
};

/// MUTE row: green low = heard, red = muted, off = no machine (dim red if
/// muted all the same). SOLO row: amber low = can be soloed, green = soloed.
/// A change that waits for its line blinks (`blinkOn`). The knobs of a column
/// with a machine are lit low (sends green, pan amber); the arrows say where
/// there is another bank.
/// (lcxl2) `mix` false (PLAY, the default): the knobs of a column whose
/// machine has its three controls are amber (full = held), the others off;
/// the Device button is off. `mix` true: as before, Device lit yellow.
inline Leds compute(const Column* cols, bool canLeft, bool canRight, bool blinkOn, bool mix = true) {
	Leds l;
	std::memset(l.v, Off, sizeof(l.v));
	for (int c = 0; c < kCols; c++) {
		const Column& k = cols[c];
		if (mix) {
			l.v[kLedKnobs + c] = k.has ? GreenLow : Off;
			l.v[kLedKnobs + 8 + c] = k.has ? GreenLow : Off;
			l.v[kLedKnobs + 16 + c] = k.has ? AmberLow : Off;
		}
		else
			for (int r = 0; r < 3; r++)
				l.v[kLedKnobs + 8 * r + c] = k.play ? (k.held[r] ? AmberFull : AmberLow) : Off;
		uint8_t m = k.mute ? (k.has ? RedFull : RedLow) : (k.has ? GreenLow : Off);
		if (k.mutePending && !blinkOn)
			m = Off;
		l.v[kLedFocus + c] = m;
		uint8_t s = k.solo ? GreenFull : (k.has ? AmberLow : Off);
		if (k.soloPending && !blinkOn)
			s = Off;
		l.v[kLedControl + c] = s;
	}
	l.v[kLedSide] = mix ? YellowFull : Off;  // (lcxl2) Device: MIX
	l.v[kLedArrows + 2] = canLeft ? RedFull : Off;
	l.v[kLedArrows + 3] = canRight ? RedFull : Off;
	return l;
}

/// The longest message sysex() writes.
constexpr int kSysexMax = 7 + 1 + 2 * kLeds + 1;
/// All the LEDs in one "Set LEDs" message for `tpl` (0-15); returns its size.
inline int sysex(const Leds& l, int tpl, uint8_t* out) {
	static const uint8_t kHead[7] = {0xF0, 0x00, 0x20, 0x29, 0x02, 0x11, 0x78};
	int n = 0;
	for (uint8_t h : kHead)
		out[n++] = h;
	out[n++] = static_cast<uint8_t>(tpl & 0x0F);
	for (int i = 0; i < kLeds; i++) {
		out[n++] = static_cast<uint8_t>(i);
		out[n++] = static_cast<uint8_t>(l.v[i] & 0x7F);
	}
	out[n++] = 0xF7;
	return n;
}

}  // namespace lcxl
