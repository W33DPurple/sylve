#pragma once
// (lot 2512, effets) DUOSHIFT: two pitches, each in its own echo; after the dual
// and micro shifts of the Eventide H3000 (and H910). Near the middle: the wide
// doubler, a few cents up to the left, down to the right. Further, FEEDBACK goes
// round the pitch: one side climbs as the other falls; CROSS sends each into the
// other. PITCH is one voice, ECHOPHN one spiral, ADT a tape with no shift.
//
// Eventide's texts (ref/moteurs/h3000/SOURCES.md): left and right pitch, delay,
// feedback; micro pitch 0 to 50 cents, A up, B down; on the H910 and H949 the
// pitch is in the feedback loop, "arpeggiated repeats". (est.): the windows, the
// splice (by likeness), TILT, the ceiling.
#include "WearLoop.hpp"

namespace ins26 {

constexpr int kDuoTimes = 11;
constexpr const char* kLabelsDuoTime[kDuoTimes] = {"10 ms", "20 ms", "40 ms", "1/32", "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/4D", "1/2"};
constexpr float kDuoBeats[kDuoTimes] = {0.f, 0.f, 0.f, 0.125f, 0.25f, 1.f / 3.f, 0.5f, 0.75f, 1.f, 1.5f, 2.f};

struct DuoShiftFx {
	static constexpr float kMemory = 5.3f;
	struct Voice {
		float ph = 0.f, win = 1500.f, off[2] = {}, time = -1.f, timeB = 0.f, fade = 1.f, rate = 1.f, lp = 0.f, hp = 0.f, still = 1.f;
	} v[2];
	Ring ring;  // the left voice's line, the right one's
	float sr = 48000.f, lagC = 0.f, fb = 0.f, cross = 0.f, level = 0.f, damp = 1.f;
	int count = 0;

	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		ring.prepare(kMemory, sr);
		lagC = 1.f / (0.02f * sr);
		reset();
	}
	void reset() {
		ring.clear();
		v[0] = v[1] = Voice();
		fb = cross = level = 0.f;
		count = 0;
	}
	/// The middle half: 0 to 50 cents; past it, whole semitones to an octave.
	static float semis(float x) {
		const float b = 2.f * clamp01(x) - 1.f, a = std::fabs(b);
		const float s = a <= 0.5f ? a : std::round(1.f + 22.f * (a - 0.5f));
		return b < 0.f ? -s : s;
	}
	/// How far a head at `at` moves so that it reads what the one at `with` reads.
	float match(int c, float at, float with, float win) const {
		constexpr int kPoints = 48;
		auto mono = [&](int64_t p) { return ring.d[2u * (static_cast<uint32_t>(p) & ring.mask) + static_cast<size_t>(c)]; };
		const int gap = std::max(1, static_cast<int>(0.02f * sr) / kPoints);
		float want[kPoints], loud = 0.f;
		for (int i = 0; i < kPoints; i++) {
			want[i] = mono(ring.w - 3 - static_cast<int64_t>(with) - i * gap);
			loud += want[i] * want[i];
		}
		if (loud < 1e-4f)
			return 0.f;
		auto score = [&](int o) {
			float x = 0.f, e = 1e-3f;
			for (int i = 0; i < kPoints; i++) {
				const float y = mono(ring.w - 3 - static_cast<int64_t>(at) - o - i * gap);
				x += y * want[i];
				e += y * y;
			}
			return x * std::fabs(x) / e;
		};
		const int reach = static_cast<int>(std::min(0.012f * sr, 0.4f * win)), from = std::max(-reach, -static_cast<int>(at));
		const int by = std::max(2, static_cast<int>(sr / 10000.f));
		int best = 0;
		float top = score(0);
		for (int o = from; o <= reach; o += by)
			if (const float s = score(o); s > top)
				top = s, best = o;
		const int mid = best;
		for (int o = std::max(from, mid - by + 1); o < mid + by; o++)
			if (const float s = score(o); s > top)
				top = s, best = o;
		return static_cast<float>(best);
	}
	/// q: PITCH L, PITCH R, TIME, TILT, FEEDBK, CROSS, TONE, LEVEL.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx& c) {
		if ((count++ & 15) == 0) {
			const int t = sons4::pos(q[2], kDuoTimes);
			const float sec = t < 3 ? 0.01f * static_cast<float>(1 << t) : kDuoBeats[t] * 60.f / std::max(c.bpm, 20.f);
			// TILT: the right one later than the left, to half as long again.
			for (int i = 0; i < 2; i++) {
				Voice& x = v[i];
				x.rate = std::exp2(semis(q[i]) / 12.f);
				float want = sec * (i ? 1.f + 0.5f * clamp01(q[3]) : 1.f);
				while (want > kMemory - 0.2f)
					want *= 0.5f;
				want *= sr;
				if (x.time < 0.f)
					x.time = x.timeB = want;
				if (x.fade >= 1.f && std::fabs(want - x.time) > 1.f) {
					x.timeB = x.time;
					x.time = want;
					x.fade = 0.f;
				}
			}
			damp = 1.f - std::exp(-6.2831853f * std::min(900.f * std::exp2(4.4f * clamp01(q[6])), 0.45f * sr) / sr);
		}
		const float f = clamp01(q[4]);
		fb += (0.97f * f - fb) * lagC;
		cross += (clamp01(q[5]) - cross) * lagC;
		level += (1.1f * clamp01(q[7]) - level) * lagC;
		float y[2];
		for (int i = 0; i < 2; i++) {
			Voice& x = v[i];
			x.fade = std::min(1.f, x.fade + 1.f / (0.03f * sr));
			const bool low = x.ph < 0.5f;
			x.ph += (1.f - x.rate) / x.win;
			int in = 0;
			if (x.ph >= 1.f || x.ph < 0.f) {
				const float over = x.ph < 0.f ? x.ph : x.ph - 1.f, to = (std::fabs(x.rate - 1.f) < 0.04f ? 0.022f : 0.05f) * sr;
				x.ph = over * x.win / to;
				x.ph -= std::floor(x.ph);
				x.win = to;
				in = 1;
			}
			else if ((x.ph < 0.5f) != low)
				in = 2;
			const float a = x.ph, b = a >= 0.5f ? a - 0.5f : a + 0.5f;
			if (in == 1)
				x.off[0] = match(i, x.time + a * x.win, x.time + b * x.win + x.off[1], x.win);
			else if (in == 2)
				x.off[1] = match(i, x.time + b * x.win, x.time + a * x.win + x.off[0], x.win);
			const float s = std::sin(sons4::kPi * a), wa = s * s;
			auto heads = [&](float t) {
				const double w = static_cast<double>(ring.w) - 3.0;
				return wa * ring.cubic(w - std::max(0.0, static_cast<double>(t + a * x.win + x.off[0])), i) +
				       (1.f - wa) * ring.cubic(w - std::max(0.0, static_cast<double>(t + b * x.win + x.off[1])), i);
			};
			// At 0 no window turns: one head alone, or the two would comb.
			x.still += ((x.rate == 1.f ? 1.f : 0.f) - x.still) * (1.f / (0.01f * sr));
			auto echo = [&](float t) {
				const float one = x.still > 0.001f ? ring.cubic(static_cast<double>(ring.w) - 3.0 - static_cast<double>(t), i) : 0.f;
				return x.still > 0.999f ? one : one * x.still + (1.f - x.still) * heads(t);
			};
			y[i] = echo(x.time);
			if (x.fade < 1.f)
				y[i] = x.fade * y[i] + (1.f - x.fade) * echo(x.timeB);
			x.lp += damp * (y[i] - x.lp);
			x.hp += (6.2831853f * 40.f / sr) * (x.lp - x.hp);
		}
		const float a = v[0].lp - v[0].hp, b = v[1].lp - v[1].hp;
		const float ca = (1.f - cross) * a + cross * b, cb = (1.f - cross) * b + cross * a;
		ring.put(l + 5.f * ins24::holdLoop(0.2f * fb * ca), r + 5.f * ins24::holdLoop(0.2f * fb * cb));
		l += level * v[0].lp;
		r += level * v[1].lp;
	}
};

}  // namespace ins26
