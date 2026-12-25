#pragma once
// ORAGE — the XY pad (2026-11-05, wave 3; rapport_orage "Idée plus tard": a
// Kaoss mode on the 64 pads). Plain data and arithmetic, no Rack header: the
// surface (PushOrage.hpp) plays it, tests/test_orage_xy.cpp checks it.
//
// Double (tapped, in Note) turns the 64 pads into the XY pad of the effect
// selected (the last pad played): the column = one control of it (X, left to
// right), the row = another (Y, bottom to top), the finger's pressure = its
// dose, as on a pad of Note. Each effect has its two controls (the factory's
// below: a filter's cutoff x resonance, a repeat's division x gate, a space's
// time x level, a destroy's drive x mix...), the player chooses others in
// Device > MOD 1/3 (encoders 6-7, "XY X", "XY Y") or on the panel's editor.
// What the finger plays goes over the controls (as a MOD jack: the knobs do
// not move); let go = the controls as they were. A finger held + a tap on
// Shift (or Shift held when it lets go, or HOLD on) = KEPT: the effect latched
// with its dose, and the two controls where the finger left them (one entry of
// Undo).
#include "Params.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace orage {

/// An axis of the XY pad: control 0..3 of the effect, RATE (the four repeat
/// pads: the division under the finger), or none.
constexpr int XA_NONE = -1;
constexpr int XA_RATE = kFxParams;  // 4
constexpr int kXyCells = 8;          // a column / a row of pads

/// The factory's axes, {X, Y}, an effect each (the order of Params.hpp).
constexpr int8_t kXyDefault[kEffects][2] = {
	// FILTERS: LP, HP, SCREAM (cutoff x resonance), COMB (note x feedback), PHASER
	// (speed x mix), VOWEL (from x to: a vowel pad), SMILE (freq x Q), WAH (rate x range)
	{0, 1}, {0, 1}, {0, 1}, {0, 1}, {0, 3}, {0, 1}, {0, 1}, {0, 1},
	// REPEATS: RPT 1/4..1/32 (the division x the gate), STUTTER (from x to),
	// REVERSE (length x mix), HALFSPD (speed x length), GATER (rate x duty)
	{XA_RATE, 0}, {XA_RATE, 0}, {XA_RATE, 0}, {XA_RATE, 0}, {0, 1}, {0, 3}, {0, 1}, {0, 1},
	// SPACE: REVERB (time x level), DELAY (time x feedback), DUB (time x intensity),
	// FREEZE (tone x level), SHIMMER (time x feedback), SPRING (tone x level),
	// WASH, ROOM (time x level)
	{0, 3}, {0, 1}, {0, 1}, {1, 3}, {0, 2}, {0, 3}, {0, 3}, {0, 3},
	// DESTROY: CRUSH, DOWNSMP, DRIVE, FUZZ (drive x mix), GLITCH (bend x break),
	// WOW (wow x flutter), TAPESTOP (time x curve), RADIO (band x crush)
	{0, 3}, {0, 3}, {0, 3}, {0, 3}, {1, 2}, {0, 1}, {0, 1}, {0, 2},
	// RISERS: NOISE UP, PITCH UP (tone / range x level), SWEEP (top x reso),
	// IMPACT (size x tone), SUBDROP (pitch x level), DOWNLIFT (tone x level),
	// ROLL (tone x pitch), REVCYM (tone x level)
	{1, 2}, {1, 2}, {1, 2}, {0, 1}, {1, 2}, {1, 2}, {1, 3}, {1, 2},
	// CUTS: KILL LO / HI (frequency x kill), KILL MID (kill only), SILENCE (fade x
	// depth), CLOSE (floor x reso), MONO (frequency x depth), PUMP (rate x
	// depth), GAP (position x depth)
	{0, 3}, {3, XA_NONE}, {0, 3}, {1, 3}, {0, 1}, {0, 3}, {0, 3}, {0, 3},
};

/// The four repeat pads share the RATE axis: the column (or row) picks the division.
constexpr bool xyRateFx(int e) { return e >= E_RPT4 && e <= E_RPT32; }
/// Axis `a` is possible on effect `e`.
inline bool xyAxisValid(int e, int a) {
	if (e < 0 || e >= kEffects)
		return false;
	if (a == XA_NONE)
		return true;
	if (a == XA_RATE)
		return xyRateFx(e);
	return a >= 0 && a < kFxParams && kFx[e].p[a].name != nullptr;
}
/// The next possible axis of effect `e` after `a` (step +1 / -1, no wrap):
/// none, the controls it has, RATE on the repeats.
inline int xyAxisStep(int e, int a, int step) {
	int n = a;
	for (int i = 0; i < kFxParams + 2; i++) {
		n += step > 0 ? 1 : -1;
		if (n < XA_NONE || n > XA_RATE)
			return a;
		if (xyAxisValid(e, n))
			return n;
	}
	return a;
}
/// The travel of a column / a row of pads: 0 at the left (bottom), 1 at the right (top).
constexpr float xyTravel(int cell) { return cell <= 0 ? 0.f : cell >= kXyCells - 1 ? 1.f : static_cast<float>(cell) / (kXyCells - 1); }
/// The value of param `id` at `travel` (a switch: its nearest position).
inline float xyValue(int id, float travel) {
	ParamRange r = paramRange(id);
	float v = r.min + (r.max - r.min) * (travel < 0.f ? 0.f : travel > 1.f ? 1.f : travel);
	if (paramSwitch(id))
		v = static_cast<float>(static_cast<int>(v + 0.5f));
	return v;
}
/// The pad (column or row) where value `v` of param `id` sits.
inline int xyCellOf(int id, float v) {
	ParamRange r = paramRange(id);
	float t = r.max > r.min ? (v - r.min) / (r.max - r.min) : 0.f;
	int c = static_cast<int>(t * (kXyCells - 1) + 0.5f);
	return c < 0 ? 0 : c > kXyCells - 1 ? kXyCells - 1 : c;
}
/// RATE: the repeat pad of a column (two columns a division: 1/4, 1/8, 1/16, 1/32).
constexpr int xyRateEffect(int cell) { return E_RPT4 + (cell < 0 ? 0 : cell > kXyCells - 1 ? 3 : cell / 2); }
/// The effect the pad (col, row) plays for `base` with axes `ax`, `ay`.
inline int xyPlayed(int base, int ax, int ay, int col, int row) {
	if (ax == XA_RATE && xyRateFx(base))
		return xyRateEffect(col);
	if (ay == XA_RATE && xyRateFx(base))
		return xyRateEffect(row);
	return base;
}
/// The param axis `a` moves on effect `e` (-1: none, or RATE).
inline int xyParam(int e, int a) { return a >= 0 && a < kFxParams && e >= 0 && e < kEffects && kFx[e].p[a].name ? fxParam(e, a) : -1; }
/// The name of an axis, without the effect's tag: "Up to", "Reso", "Rate", "--".
inline const char* xyAxisName(int e, int a) {
	if (a == XA_RATE)
		return "Rate";
	int id = xyParam(e, a);
	if (id < 0)
		return "--";
	const char* n = kFx[e].p[a].name;
	for (const char* c = n; *c; c++)
		if (*c == ' ' && c[1])
			return c + 1;
	return n;
}

/// The axes of the 48 effects, in the patch: two characters an effect, '0'-'3'
/// a control, 'R' RATE, '-' none ("01011..."). Nothing written when they are
/// the factory's.
inline bool xyFactory(const int8_t axis[kEffects][2]) {
	for (int e = 0; e < kEffects; e++)
		if (axis[e][0] != kXyDefault[e][0] || axis[e][1] != kXyDefault[e][1])
			return false;
	return true;
}
inline void xyAxesText(const int8_t axis[kEffects][2], char* out, size_t size) {
	if (size < 2 * kEffects + 1) {
		if (size)
			out[0] = 0;
		return;
	}
	for (int e = 0; e < kEffects; e++)
		for (int k = 0; k < 2; k++) {
			int a = axis[e][k];
			out[2 * e + k] = a == XA_NONE ? '-' : a == XA_RATE ? 'R' : static_cast<char>('0' + a);
		}
	out[2 * kEffects] = 0;
}
/// Read back; a text of another length, or an axis an effect cannot have, =
/// the factory's for that effect. False: no text (the factory's everywhere).
inline bool xyAxesParse(const char* t, int8_t axis[kEffects][2]) {
	std::memcpy(axis, kXyDefault, sizeof(kXyDefault));
	if (!t || std::strlen(t) != 2 * kEffects)
		return false;
	for (int e = 0; e < kEffects; e++) {
		int a[2];
		for (int k = 0; k < 2; k++) {
			char c = t[2 * e + k];
			a[k] = c == '-' ? XA_NONE : c == 'R' ? XA_RATE : (c >= '0' && c <= '3' ? c - '0' : -2);
		}
		if (xyAxisValid(e, a[0]) && xyAxisValid(e, a[1])) {
			axis[e][0] = static_cast<int8_t>(a[0]);
			axis[e][1] = static_cast<int8_t>(a[1]);
		}
	}
	return true;
}

/// The hand on the XY pad: the pads held (the last one is the finger), the
/// effect it plays, the two controls and where they glide.
struct XyHand {
	int8_t stack[kXyCells * kXyCells];
	int count = 0;
	int base = -1;  // the effect selected at the touch (its axes)
	int fx = -1;    // the effect playing (RATE: the division under the finger), -1 = no finger
	int col = 0, row = 0;
	int param[2] = {-1, -1};
	float target[2] = {0.f, 0.f}, now[2] = {0.f, 0.f};
	bool kept = false;
	// After the finger: the controls glide back to theirs (a space slowly, so
	// that its tail does not jump), a switch waits for the effect to be out.
	int tailFx = -1;
	int tailParam[2] = {-1, -1};

	bool has(int pad) const {
		for (int i = 0; i < count; i++)
			if (stack[i] == pad)
				return true;
		return false;
	}
	void push(int pad) {
		if (has(pad) || count >= kXyCells * kXyCells)
			return;
		stack[count++] = static_cast<int8_t>(pad);
	}
	/// True: it was held here.
	bool remove(int pad) {
		for (int i = 0; i < count; i++)
			if (stack[i] == pad) {
				for (int j = i; j + 1 < count; j++)
					stack[j] = stack[j + 1];
				count--;
				return true;
			}
		return false;
	}
	int top() const { return count > 0 ? stack[count - 1] : -1; }
	void clear() {
		count = 0;
		fx = base = -1;
		param[0] = param[1] = -1;
		kept = false;
	}
};

}  // namespace orage
