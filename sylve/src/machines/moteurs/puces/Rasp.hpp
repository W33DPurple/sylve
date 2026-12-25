#pragma once
// (2026-12-25, moteurs 5) RASP: the POKEY of the Atari computers. A channel is a divider that
// ticks; what it does at a tick is decided by shift registers: 4 bits long (a pattern of 15),
// 5 bits (31), 17 bits (noise), alone or one letting the other through. The register runs with
// the clock, so the same distortion changes its pattern with what is left of the divider: 15
// ticks a cycle, 5 when it is a multiple of 3, 3 when of 5.
//   SHAPE   PURE, POLY 4, POLY 5, 4+5, 17+5, NOISE; PERIOD the 1/16 pulse of the SN76489
//   CYCLE   which of the patterns: 15, 5 or 3 ticks (POLY 5: the register read by 1, 3 or 5)
//   HIPASS  the high-pass: a latch takes the output at each tick of a third channel, and the two
//           are XORed; next to the note it is a pulse whose width turns
//   BEAT    that channel's distance from the note
//   CHAN 2  a second channel, INTERVAL away
//   CRUSH   the 15 volume steps, and channels that do not add: the output bends
// Here the divider is always in tune (the chip's: whole numbers of 1.79 MHz).
// Sources: ref/moteurs/rasp/SOURCES.md. (est.): the bend, the ticks a cycle of the two noises.
#include "Common.hpp"

namespace puces {

struct Rasp {
	enum { SHAPE, CYCLE, HIPASS, BEAT, CHAN2, INTERVAL, CRUSH };
	enum { PURE, POLY4, POLY5, POLY45, POLY175, NOISE, PERIOD };
	static constexpr const char* kShapes = "PURE|POLY 4|POLY 5|4+5|17+5|NOISE|PERIOD";
	static constexpr const char* kCycles = "15|5|3";
	static constexpr const char* kHigh = "OFF|1:1|1:2|3:4|3:2|2:1";
	static constexpr const char* kIntervals = "-12|UNI|+5|+7|+12|+19";
	struct Polys {
		uint8_t p4[15], p5[31];
		int by3 = 0, by5 = 0;  // read by 3 or 5 the register is several short patterns: the one kept (some never move)
		Polys() {
			// taps 3,4 and 3,5: maximal registers
			unsigned a = 1, b = 1;
			for (uint8_t& v : p4) {
				v = a & 1u;
				a = (a >> 1) | (((a ^ (a >> 1)) & 1u) << 3);
			}
			for (uint8_t& v : p5) {
				v = b & 1u;
				b = (b >> 1) | (((b ^ (b >> 2)) & 1u) << 4);
			}
			auto moves = [&](int from, int by) {
				int n = 0;
				for (int i = from; i < 15; i += by)
					n += p4[i] != p4[(i + by) % 15];
				return n;
			};
			for (int i = 0; i < 5; i++) {
				if (i < 3 && moves(i, 3) > moves(by3, 3))
					by3 = i;
				if (moves(i, 5) > moves(by5, 5))
					by5 = i;
			}
		}
		static const Polys& get() {
			static const Polys p;
			return p;
		}
	};
	const Polys* poly = &Polys::get();
	struct Chan {
		float t = 0.f, inc = 0.f;
		int a = 1, b = 0;
		bool out = false;
	} c[2];
	uint32_t lfsr = 0x1FFFFu;
	Edge e;
	Dc dc;
	float ht = 0.5f, hi = 0.f, off = 0.f, cur = 0.f, lvl2 = 0.f, bend = 0.f, vol = 1.f;
	int shape = 0, s4 = 1, s5 = 1, cycle = 0;
	bool latch = false, high = false;

	void reset() {
		e.reset();
		dc.reset();
		c[0] = Chan();
		c[1] = Chan();
		c[1].t = 0.37f;
		ht = 0.5f;
		off = 0.f;
		lfsr = 0x1FFFFu;
		latch = false;
		cur = mix();
		e.prev = cur;
		dc.x1 = cur;
	}
	void slow(const In& a) {
		static constexpr float kRatio[6] = {1.f, 1.f, 0.5f, 0.75f, 1.5f, 2.f};
		static constexpr float kSemi[6] = {-12.f, 0.07f, 5.f, 7.f, 12.f, 19.f};
		shape = pos(a.q[SHAPE], 6);
		cycle = pos(a.q[CYCLE], 2);
		const int hp = pos(a.q[HIPASS], 5);
		high = hp > 0;
		s4 = cycle == 0 ? 1 : (cycle == 1 ? 3 : 5);
		s5 = s4;
		if (cycle > 0)
			for (Chan& k : c)
				k.a = k.a / s4 * s4 + (cycle == 1 ? poly->by3 : poly->by5);
		float ticks;
		switch (shape) {
			case PURE: ticks = high ? 1.f : 2.f; break;
			case POLY4: ticks = cycle == 0 ? 15.f : (cycle == 1 ? 5.f : 3.f); break;
			case POLY5: ticks = 31.f; break;
			case PERIOD: ticks = 16.f; break;
			default: ticks = cycle == 0 ? 31.f : (cycle == 1 ? 15.f : 7.f); break;
		}
		const float hz = a.inc * ticks;
		c[0].inc = clamp(hz, 0.f, 12.f);
		const float two = shape == PURE ? a.inc * 2.f : hz;
		c[1].inc = clamp(two * exp2(kSemi[pos(a.q[INTERVAL], 5)] / 12.f), 0.f, 12.f);
		// the third channel: beside the note by BEAT; what moves the tone pushes its phase
		const float beat = a.q[BEAT], push = 0.45f * a.tone;
		// six turns of the width a second at most; PURE: 1.2 % of the note, or the pitch goes with it
		hi = clamp(hz * kRatio[hp] + beat * beat * sooner(6.f / a.sr, 0.0115f * hz) + (push - off) / 16.f, 0.f, 24.f);
		off = push;
		lvl2 = clamp01(a.q[CHAN2]);
		bend = clamp01(a.q[CRUSH]);
		dc.setSampleRate(a.sr);
	}
	void tick(Chan& k) {
		if (shape == PERIOD) {
			k.b = (k.b + 1) & 15;
			k.out = k.b < (1 << cycle);
			return;
		}
		k.a += s4;
		k.a -= k.a >= 15 ? 15 : 0;
		k.b += s5;
		k.b -= k.b >= 31 ? 31 : 0;
		switch (shape) {
			case PURE: k.out = !k.out; return;
			case POLY4: k.out = poly->p4[k.a]; return;
			case NOISE: break;
			default:
				if (!poly->p5[k.b])
					return;
				if (shape == POLY5) {
					k.out = !k.out;
					return;
				}
				if (shape == POLY45) {
					k.out = poly->p4[k.a];
					return;
				}
				break;
		}
		lfsr = (lfsr >> 1) | (((lfsr ^ (lfsr >> 5)) & 1u) << 16);
		k.out = lfsr & 1u;
	}
	float mix() const {
		const bool a = high ? c[0].out != latch : c[0].out;
		const float s = (a ? 1.f : 0.f) + (c[1].out ? lvl2 : 0.f);
		// two volumes that do not add: the more there is, the less a step weighs
		return s * (1.f + bend) / (1.f + bend * s * s);
	}
	void jump(float left) {
		const float y = mix();
		if (y != cur) {
			e.step(y - cur, left);
			cur = y;
		}
	}
	float next(float a) {
		float left = 1.f;
		const bool two = lvl2 > 0.001f;
		for (int guard = 0; guard < 48; guard++) {
			const float t0 = until(c[0].t, c[0].inc), t1 = two ? until(c[1].t, c[1].inc) : 1e9f, th = high ? until(ht, hi) : 1e9f;
			const float d0 = sooner(sooner(t0, t1), th), d = d0 > 0.f ? d0 : 0.f;
			if (d >= left)
				break;
			left -= d;
			c[0].t += c[0].inc * d, c[1].t += two ? c[1].inc * d : 0.f, ht += high ? hi * d : 0.f;
			if (d0 == t0) {
				c[0].t = 0.f;
				tick(c[0]);
			}
			else if (d0 == t1) {
				c[1].t = 0.f;
				tick(c[1]);
			}
			else {
				ht = 0.f;
				latch = c[0].out;
			}
			jump(left);
		}
		c[0].t += c[0].inc * left, c[1].t += two ? c[1].inc * left : 0.f, ht += high ? hi * left : 0.f;
		if (!high)
			latch = false;
		vol += 0.02f * (stepped(a, 15.f) - vol);
		return 1.5f * (1.f - bend + bend * vol) * dc.process(e.out(cur)) / (1.f + 0.4f * lvl2);
	}
};

}  // namespace puces
