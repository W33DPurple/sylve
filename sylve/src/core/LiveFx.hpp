#pragma once
// (lot1512 effets) LIVE FX: the transitions of ONE channel of Core, launched in a
// gesture, quantized on Core's grid, back to nothing by themselves. Pure C++17,
// no Rack header, nothing allocated (tests/test_lot1512_effets_livefx.cpp).
//
//   THROW 1/4, 1/2, 1 BAR  the channel thrown into bus B (the echo) for that
//                          long: it opens on the next 1/16 (at once if one passed
//                          less than 30 ms ago), closes on the grid; its echoes
//                          ring on (the send falls in 30 ms, as VOICE FX's THROW)
//   BREAK 1, 2, 4          the channel muted for 1, 2 or 4 beats from the next
//                          beat, then back by itself: the musical mute (a machine
//                          that honors notesOff lets its note end, no new note;
//                          Core arms notesOff in the tick before, as for a mute
//                          on the bar)
//   RISE                   a high-pass that climbs from 40 Hz to 3 kHz over N bars
//                          (its resonance growing), from the next bar; on the bar
//                          after the last one it is gone in 15 ms (the drop)
//   RISER                  white noise through a band that climbs from 400 Hz to
//                          9 kHz, louder and louder (x^2) over N bars, added to the
//                          channel after its fader (it follows the fader, the pan,
//                          the sends); gone in 20 ms on the bar after
// RISE / RISER: each press before it starts doubles N (1, 2, 4, 8 bars, a fifth
// press takes it back); a press while it plays takes it back (gone in 15 ms).
// THROW / BREAK: the same again while it waits or plays = taken back. The clock
// stopped: THROW and BREAK at once (their length at the tempo), RISE / RISER
// 0.4 s after the last press (the presses count N).
//
// Core holds one Fx; nothing runs while no channel has one (any() false).
// Gestures (core/README_charte.md, « Lot 1512 effets »): a machine's upper
// button held + a scene button (the eight from the bottom: THROW 1/4, 1/2, 1 BAR,
// BREAK 1, 2, 4, RISE, RISER), on its page or any page but Session and the console (there: the held machine's
// scenes, core/Live.hpp); Volume,
// Repeat + Shift held + a pad (column = channel, row from the bottom = the same
// eight).
#include <cmath>
#include <cstdint>

namespace livefx {

enum Pick { P_THROW4, P_THROW2, P_THROW1, P_BREAK1, P_BREAK2, P_BREAK4, P_RISE, P_RISER, kPicks };
constexpr const char* kPickNames[kPicks] = {"THROW 1/4", "THROW 1/2", "THROW 1BAR", "BREAK 1", "BREAK 2", "BREAK 4", "RISE", "RISER"};
/// The beats a THROW / BREAK lasts (a bar = 4 beats).
constexpr double kPickBeats[kPicks] = {1.0, 2.0, 4.0, 1.0, 2.0, 4.0, 0.0, 0.0};
constexpr int kMaxCh = 16;
constexpr double kBar = 4.0;
constexpr double kGraceSeconds = 0.030;  // a line passed less than this ago: at once
constexpr double kStoppedWait = 0.4;     // clock stopped: RISE / RISER this long after the last press

/// Where a gesture starts on the grid: the next line of `grid` beats, or the one
/// just passed (less than 30 ms ago: at once); the clock stopped: now.
inline double startOn(double beats, double grid, bool running, float bpm, bool grace = true) {
	if (!running)
		return beats;
	double b = bpm > 1.f ? bpm : 120.0;
	double ph = std::fmod(beats, grid);
	if (ph < 0.0)
		ph += grid;
	if (grace && ph * 60.0 / b < kGraceSeconds)
		return beats - ph;
	return beats - ph + grid;
}

/// What one gesture did, for the display.
enum Said { S_NONE, S_ARMED, S_TAKEN_BACK, S_LONGER };

struct Chan {
	// THROW
	double thrFrom = -1.0, thrTo = -1.0;
	int thrPick = -1;
	float send = 0.f;
	// BREAK
	double brkFrom = -1.0, brkTo = -1.0;
	int brkPick = -1;
	// RISE, RISER
	double riseFrom = -1.0, riseTo = -1.0, riserFrom = -1.0, riserTo = -1.0;
	int riseBars = 0, riserBars = 0;
	float riseW = 0.f, riserW = 0.f;  // in (1) / out (0), gliding
	float riseX = 0.f, riserX = 0.f;  // how far they went (held while they fade out: taken back half way, no jump)
	// the sound
	float ic1[2] = {0.f, 0.f}, ic2[2] = {0.f, 0.f};  // RISE's high-pass
	float nc1[2] = {0.f, 0.f}, nc2[2] = {0.f, 0.f};  // RISER's band
	uint32_t noise[2] = {0x9E3779B9u, 0x85EBCA6Bu};
	float riseG = 0.f, riserG = 0.f;
	int tick = 0;

	bool riseOn() const { return riseFrom >= 0.0 || riseW > 0.f; }
	bool riserOn() const { return riserFrom >= 0.0 || riserW > 0.f; }
	bool idle() const { return thrFrom < 0.0 && send <= 0.f && brkFrom < 0.0 && !riseOn() && !riserOn(); }
};

struct Fx {
	Chan ch[kMaxCh];
	uint32_t active = 0;  // a bit a channel with something armed or ringing
	float rateWas = 0.f, fast = 0.f, slow = 0.f, riseIn = 0.f, riseOut = 0.f, riserOut = 0.f;  // process()'s glides at `rateWas`

	bool any() const { return active != 0; }
	static bool valid(int c) { return c >= 0 && c < kMaxCh; }

	/// A gesture: pick `p` on channel `c` at Core's position `beats` (the clock
	/// `running` or not), `bpm` its tempo. `bars` gets the RISE / RISER length.
	Said ask(int c, int p, double beats, bool running, float bpm, int* bars = nullptr) {
		if (!valid(c) || p < 0 || p >= kPicks)
			return S_NONE;
		Chan& h = ch[c];
		const double perSec = (bpm > 1.f ? bpm : 120.0) / 60.0;
		Said said = S_ARMED;
		if (p <= P_THROW1) {
			if (h.thrPick == p && h.thrFrom >= 0.0) {  // again: taken back
				h.thrFrom = h.thrTo = -1.0;
				h.thrPick = -1;
				said = S_TAKEN_BACK;
			}
			else {
				h.thrFrom = startOn(beats, 0.25, running, bpm);
				h.thrTo = h.thrFrom + kPickBeats[p];
				h.thrPick = p;
			}
		}
		else if (p <= P_BREAK4) {
			if (h.brkPick == p && h.brkFrom >= 0.0) {
				h.brkFrom = h.brkTo = -1.0;
				h.brkPick = -1;
				said = S_TAKEN_BACK;
			}
			else {
				h.brkFrom = startOn(beats, 1.0, running, bpm);
				h.brkTo = h.brkFrom + kPickBeats[p];
				h.brkPick = p;
			}
		}
		else {
			const bool rise = p == P_RISE;
			double& from = rise ? h.riseFrom : h.riserFrom;
			double& to = rise ? h.riseTo : h.riserTo;
			int& n = rise ? h.riseBars : h.riserBars;
			if (from >= 0.0 && beats >= from) {  // it plays: taken back
				from = to = -1.0;
				n = 0;
				said = S_TAKEN_BACK;
			}
			else if (from >= 0.0) {  // it waits: twice as long, a fifth press takes it back
				if (n >= 8) {
					from = to = -1.0;
					n = 0;
					said = S_TAKEN_BACK;
				}
				else {
					n *= 2;
					if (!running)
						from = beats + kStoppedWait * perSec;
					to = from + n * kBar;
					said = S_LONGER;
				}
			}
			else {
				n = 1;
				from = running ? startOn(beats, kBar, true, bpm, false) : beats + kStoppedWait * perSec;
				to = from + kBar;
			}
			if (bars)
				*bars = n;
		}
		active |= 1u << c;
		return said;
	}
	/// Everything of channel `c` gone at once (a dry cut, a reset).
	void clear(int c) {
		if (!valid(c))
			return;
		ch[c] = Chan{};
		active &= ~(1u << c);
	}
	void clearAll() {
		for (int c = 0; c < kMaxCh; c++)
			ch[c] = Chan{};
		active = 0;
	}

	/// The clock stopped, or put elsewhere: nothing waits nor plays any more; what sounds fades as when it is taken back.
	void release() {
		for (Chan& h : ch) {
			h.thrFrom = h.thrTo = h.brkFrom = h.brkTo = -1.0;
			h.riseFrom = h.riseTo = h.riserFrom = h.riserTo = -1.0;
			h.thrPick = h.brkPick = -1;
			h.riseBars = h.riserBars = 0;
		}
	}

	/// BREAK: channel `c` muted at `beats`.
	bool muted(int c, double beats) const {
		const Chan& h = ch[c];
		return h.brkFrom >= 0.0 && beats >= h.brkFrom && beats < h.brkTo;
	}
	/// BREAK: the tick before it starts (Core arms notesOff there, as for a mute
	/// on the bar: the note on the beat never starts).
	bool soon(int c, double beats) const {
		const Chan& h = ch[c];
		return h.brkFrom >= 0.0 && beats < h.brkFrom && beats >= h.brkFrom - 1.0 / 24.0;
	}
	/// (lot6) BREAK: the beats left before channel `c` comes back (Core opens it just before: its first note plays).
	double breakLeft(int c, double beats) const { return ch[c].brkTo - beats; }
	/// What the gestures say on line 1 of Session / the machine: armed or playing.
	bool waits(int c, double beats) const {
		const Chan& h = ch[c];
		return (h.thrFrom >= 0.0 && beats < h.thrFrom) || (h.brkFrom >= 0.0 && beats < h.brkFrom) ||
		       (h.riseFrom >= 0.0 && beats < h.riseFrom) || (h.riserFrom >= 0.0 && beats < h.riserFrom);
	}

	/// Channel `c`'s sample after its fader (in place): RISE's filter, RISER's noise
	/// (times `g`, the fader's gain with its pan: the noise follows them); `tl`, `tr`
	/// what it throws into bus B. `rate` the sample rate.
	void process(int c, float& l, float& r, float& tl, float& tr, double beats, float gl, float gr, float rate) {
		tl = tr = 0.f;
		Chan& h = ch[c];
		if (rate != rateWas) {  // (an exp each: once a sample rate, not a sample)
			rateWas = rate;
			fast = 1.f - std::exp(-1.f / (0.003f * rate));
			slow = 1.f - std::exp(-1.f / (0.030f * rate));
			riseIn = 1.f - std::exp(-1.f / (0.010f * rate));  // in 10 ms, out ~15 ms
			riseOut = 1.f - std::exp(-1.f / (0.004f * rate));
			riserOut = 1.f - std::exp(-1.f / (0.005f * rate));  // ~20 ms to nothing
		}
		// BREAK: done (Core reads muted())
		if (h.brkFrom >= 0.0 && beats >= h.brkTo) {
			h.brkFrom = h.brkTo = -1.0;
			h.brkPick = -1;
		}
		// THROW
		bool thr = h.thrFrom >= 0.0 && beats >= h.thrFrom && beats < h.thrTo;
		if (h.thrFrom >= 0.0 && beats >= h.thrTo) {
			h.thrFrom = h.thrTo = -1.0;
			h.thrPick = -1;
		}
		h.send += ((thr ? 1.f : 0.f) - h.send) * (thr ? fast : slow);
		if (!thr && h.send < 1e-4f)
			h.send = 0.f;
		tl = l * h.send;
		tr = r * h.send;
		// RISE: a 2-pole high-pass, 40 Hz -> 3 kHz, its resonance growing
		{
			bool on = h.riseFrom >= 0.0 && beats >= h.riseFrom && beats < h.riseTo;
			if (h.riseFrom >= 0.0 && beats >= h.riseTo) {
				h.riseFrom = h.riseTo = -1.0;
				h.riseBars = 0;
			}
			h.riseW += ((on ? 1.f : 0.f) - h.riseW) * (on ? riseIn : riseOut);
			if (!on && h.riseW < 1e-4f && h.riseW != 0.f) {
				h.riseW = 0.f;
				h.ic1[0] = h.ic1[1] = h.ic2[0] = h.ic2[1] = 0.f;
			}
			if (h.riseW > 0.f) {
				float x = on ? static_cast<float>((beats - h.riseFrom) / (h.riseTo - h.riseFrom)) : h.riseX;
				x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
				h.riseX = x;
				if ((h.tick & 7) == 0 || h.riseG == 0.f) {
					float hz = 40.f * std::pow(75.f, std::pow(x, 1.4f));
					hz = std::fmin(hz, 0.45f * rate);
					h.riseG = std::tan(3.14159265f * hz / rate);
				}
				const float g = h.riseG, k = 1.3f - 0.75f * x;
				const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
				float* io[2] = {&l, &r};
				for (int s = 0; s < 2; s++) {
					float v0 = *io[s];
					float v3 = v0 - h.ic2[s];
					float v1 = a1 * h.ic1[s] + a2 * v3;
					float v2 = h.ic2[s] + a2 * h.ic1[s] + a3 * v3;
					h.ic1[s] = 2.f * v1 - h.ic1[s];
					h.ic2[s] = 2.f * v2 - h.ic2[s];
					float hp = v0 - k * v1 - v2;
					if (!std::isfinite(hp)) {
						h.ic1[s] = h.ic2[s] = 0.f;
						hp = 0.f;
					}
					*io[s] = v0 + h.riseW * (hp - v0);
				}
			}
		}
		// RISER: noise in a climbing band, x^2
		{
			bool on = h.riserFrom >= 0.0 && beats >= h.riserFrom && beats < h.riserTo;
			if (h.riserFrom >= 0.0 && beats >= h.riserTo) {
				h.riserFrom = h.riserTo = -1.0;
				h.riserBars = 0;
			}
			float x = on ? static_cast<float>((beats - h.riserFrom) / (h.riserTo - h.riserFrom)) : h.riserX;
			x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
			h.riserX = x;
			if (on)
				h.riserW = 1.f;
			else
				h.riserW += (0.f - h.riserW) * riserOut;
			if (!on && h.riserW < 1e-4f && h.riserW != 0.f) {
				h.riserW = 0.f;
				h.nc1[0] = h.nc1[1] = h.nc2[0] = h.nc2[1] = 0.f;
			}
			if (h.riserW > 0.f) {
				if ((h.tick & 7) == 0 || h.riserG == 0.f) {
					float hz = 400.f * std::pow(22.5f, std::pow(x, 1.3f));
					hz = std::fmin(hz, 0.45f * rate);
					h.riserG = std::tan(3.14159265f * hz / rate);
				}
				const float g = h.riserG, k = 0.9f - 0.5f * x;
				const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
				const float amp = kRiserVolts * x * x * h.riserW;
				const float gs[2] = {gl, gr};
				float* io[2] = {&l, &r};
				for (int s = 0; s < 2; s++) {
					uint32_t& n = h.noise[s];
					n ^= n << 13;
					n ^= n >> 17;
					n ^= n << 5;
					float w = static_cast<float>(static_cast<int32_t>(n)) * (1.f / 2147483648.f);
					float v3 = w - h.nc2[s];
					float v1 = a1 * h.nc1[s] + a2 * v3;
					float v2 = h.nc2[s] + a2 * h.nc1[s] + a3 * v3;
					h.nc1[s] = 2.f * v1 - h.nc1[s];
					h.nc2[s] = 2.f * v2 - h.nc2[s];
					*io[s] += gs[s] * amp * k * v1;
				}
			}
		}
		h.tick++;
		if (h.idle())
			active &= ~(1u << c);
	}
	/// The noise's level at the top (k v1 of white noise in the band is about 0.3 of
	/// its own: some 1.2 V RMS at the end, near a machine's own, measured in
	/// tests/test_lot1512_effets_livefx.cpp).
	static constexpr float kRiserVolts = 8.f;
};

}  // namespace livefx
