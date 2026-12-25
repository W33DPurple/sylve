#pragma once
// (2026-12-25, moteurs 5) BUZZER: the hardware envelope of the YM2149 / AY-3-8910 run at the
// speed of a note. The envelope generator counts 32 levels, 1.5 dB apart, in a ramp that
// repeats: a saw or a triangle that is logarithmic and made of steps; the tone square and
// the noise do not add to it, they OPEN and SHUT it (an AND).
//   SHAPE   the ramp: \\\\ (8), /\/\ (14), //// (12)
//   SQUARE  the tone generator over it, in semitones
//   GATE    how far the square shuts the envelope (the chip: all the way)
//   BEAT    the two generators apart: their periods are whole numbers, never the same note
//   SYNC    the "sync buzzer" of the Atari ST: a timer restarts a faster envelope at each period
//   PWM     the "SID voice": a timer turns the volume on and off, its width moves
//   NOISE   the 17-bit noise shuts it too
// Sources: ref/moteurs/buzzer/SOURCES.md. (est.): the gate that opens halfway, the noise clock
// (7.8 kHz), the travel of BEAT (40 cents) and of SYNC (1 to 8).
#include "Common.hpp"

namespace puces {

struct Buzzer {
	enum { SHAPE, SQUARE, GATE, BEAT, SYNC, PWM, NOISE };
	static constexpr const char* kShapes = "DOWN|TRI|UP";
	static constexpr const char* kSquares = "-12|0|+7|+12|+19|+24";
	struct Levels {
		float v[32];
		Levels() {
			v[0] = 0.f;
			for (int i = 1; i < 32; i++)
				v[i] = std::pow(10.f, -1.5f * static_cast<float>(31 - i) / 20.f);
		}
		static const Levels& get() {
			static const Levels l;
			return l;
		}
	};
	const float* lev = Levels::get().v;
	Edge e;
	Dc dc;
	float ep = 0.f, sp = 0.f, tp = 0.f, np = 0.f;      // envelope, square, timer, noise clock
	float ei = 0.f, si = 0.f, ti = 0.f, ni = 0.f;      // cycles a sample
	float lo = 0.f, hi = 0.5f;  // the square is open between, where the ramp is loud: its start, its middle or its end
	float gate = 1.f, hiss = 0.f, cur = 0.f;
	uint32_t lfsr = 1;
	int shape = 0, step = 0;
	bool sync = false, fresh = true;

	void reset() {
		e.reset();
		dc.reset();
		ep = sp = tp = np = 0.f;
		lfsr = 0x1ACE5u;
		step = 0;
		cur = value();
		e.prev = cur;
		dc.x1 = cur;
		fresh = true;
	}
	/// The mean of the wave as it is set: the ramp by the part of it the square leaves open.
	float mean() const {
		const bool same = si == ei;  // the square stays where it is on the ramp
		float all = 0.f, open = 0.f;
		for (int i = 0; i < 64; i++) {
			const float at = (static_cast<float>(i) + 0.5f) / 64.f;
			const float y = lev[shape == 1 ? (i < 32 ? i : 63 - i) : (shape == 0 ? 31 - i / 2 : i / 2)];
			all += y;
			open += same ? (at >= lo && at < hi ? y : 0.f) : y * (hi - lo);
		}
		return (gate * open + (1.f - gate) * all) / 64.f * (1.f - 0.5f * hiss);
	}
	float value() const {
		const int n = shape == 1 ? (step < 32 ? step : 63 - step) : (shape == 0 ? 31 - step : step);
		float y = lev[n & 31];
		if (sp < lo || sp >= hi)
			y *= 1.f - gate;
		if (!(lfsr & 1u))
			y *= 1.f - hiss;
		return y;
	}
	void slow(const In& a) {
		static constexpr float kSemi[6] = {-12.f, 0.f, 7.f, 12.f, 19.f, 24.f};
		shape = pos(a.q[SHAPE], 2);
		const float beat = a.q[BEAT], sy = clamp01(a.q[SYNC] + (a.q[SYNC] > 0.001f || a.tone > 0.f ? a.tone : 0.f));
		sync = sy > 0.002f;
		ti = clamp(a.inc, 0.f, 0.45f);
		ei = ti * (sync ? 1.f + 7.f * sy * sy : 1.f);
		si = clamp(a.inc * exp2((kSemi[pos(a.q[SQUARE], 5)] + 0.4f * beat * beat) / 12.f), 0.f, 0.45f);
		ni = 7812.f / a.sr;
		gate = clamp01(a.q[GATE]);
		const float width = 0.5f - 0.46f * clamp01(a.q[PWM] + 0.5f * a.tone);
		lo = shape == 0 ? 0.f : (shape == 1 ? 0.5f - 0.5f * width : 1.f - width);
		hi = shape == 2 ? 1.f : lo + width;
		hiss = clamp01(a.q[NOISE]);
		dc.setSampleRate(a.sr);
		// (mot5 son) A note from nothing starts from the middle of its wave: from its top it began with -1 V for 40 ms.
		if (fresh && dc.y1 == 0.f)
			dc.x1 = mean();
		fresh = false;
	}
	void jump(float left) {
		const float y = value();
		if (y != cur) {
			e.step(y - cur, left);
			cur = y;
		}
	}
	float next(float) {
		const float steps = shape == 1 ? 64.f : 32.f;
		const int top = shape == 1 ? 63 : 31;
		if (step > top)
			step = top;
		float left = 1.f;
		for (int guard = 0; guard < 64; guard++) {
			const float tE = (static_cast<float>(step + 1) - ep * steps) / (ei * steps + 1e-9f);
			const float turn = sp < lo ? lo : (sp < hi ? hi : 1.f), tS = (turn - sp) / (si + 1e-9f);
			const float tT = sync ? until(tp, ti) : 1e9f, tN = hiss > 0.f ? until(np, ni) : 1e9f;
			const float soon = sooner(sooner(tE, tS), sooner(tT, tN));
			const float d = soon > 0.f ? soon : 0.f;
			if (d >= left)
				break;
			left -= d;
			ep += ei * d, sp += si * d, tp += ti * d, np += ni * d;
			if (soon == tT) {  // the timer: the envelope from its top
				tp = 0.f;
				ep = 0.f;
				step = 0;
			}
			else if (soon == tE) {
				if (++step > top) {
					step = 0;
					ep = 0.f;
				}
			}
			else if (soon == tS) {
				sp = turn < 1.f ? turn : 0.f;
			}
			else {
				np = 0.f;
				lfsr = (lfsr >> 1) | (((lfsr ^ (lfsr >> 3)) & 1u) << 16);
			}
			jump(left);
		}
		ep += ei * left, sp += si * left, tp += ti * left, np += ni * left;
		return 1.5f * dc.process(e.out(cur));
	}
};

}  // namespace puces
