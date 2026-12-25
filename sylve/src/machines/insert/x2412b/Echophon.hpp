#pragma once
// (lot 2412, moteurs) ECHOPHN: an echo and a pitch that turn round each other,
// after the Echophon of Make Noise and soundhack, itself after the Tempophon of
// Springer (heads on a wheel read the tape at another speed). GRAINDLY
// (sons4/GrainDelay.hpp) sows grains tuned to Core's scale; what is here and not
// there: the feedback with two ways round, the FREEZE whose pitch is still
// played, sixteen ratios to the beat. Pure, nothing allocated in process().
//
// The manual (ref/moteurs/echophon/SOURCES.md): FEEDBK to the left goes round
// the pitch too (each turn is moved again: a spiral), to the right round the
// echo only; FREEZE; the ratios. (est.): HEADS (the length of what a head
// reads), the ceiling of the loop, its high-pass.
#include "Parts.hpp"

namespace ins25 {

constexpr int kEchoTimes = 16;
constexpr const char* kLabelsEchoTime[kEchoTimes] = {"1/16", "3/32", "1/8", "3/16", "1/4", "3/8", "1/2", "3/4", "1", "3/2", "2", "3", "4", "6", "8", "12"};
constexpr float kEchoBeats[kEchoTimes] = {0.0625f, 0.09375f, 0.125f, 0.1875f, 0.25f, 0.375f, 0.5f, 0.75f, 1.f, 1.5f, 2.f, 3.f, 4.f, 6.f, 8.f, 12.f};
constexpr const char* kLabelsEchoFreeze[] = {"LIVE", "FROZEN"};

struct EchophonFx {
	static constexpr float kMemory = 6.f, kLevel = 0.85f;
	Ring ring;
	float sr = 48000.f, ph = 0.f, win = 2000.f, late = -1.f, lateB = 0.f, fade = 1.f, hp[2] = {}, lp[2] = {}, last[2] = {}, live = 1.f, fb = 0.f, spin = 0.f, rate = 1.f, lagC = 0.f, damp = 1.f;
	double loopAt = 0.0;
	int64_t heldAt = 0;
	bool held = false;
	int count = 0;
	float want = 0.f;

	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		ring.prepare(kMemory + 0.6f, sr);
		lagC = 1.f / (0.02f * sr);
		reset();
	}
	void reset() {
		ring.clear();
		ph = fb = spin = offA = offB = 0.f;
		late = -1.f;
		fade = live = rate = 1.f;
		loopAt = 0.0;
		held = false;
		count = 0;
		for (int c = 0; c < 2; c++)
			hp[c] = lp[c] = last[c] = 0.f;
	}
	/// The echo's time, frames, halved until the memory holds it.
	float timeOf(const float* q, float bpm) const {
		float t = kEchoBeats[sons4::pos(q[0], kEchoTimes)] * 60.f / std::max(bpm, 20.f);
		while (t > kMemory - 0.05f)
			t *= 0.5f;
		return std::max(t, 0.007f) * sr;
	}
	static float semis(float v) {  // +/- 24, a rest around none
		const float x = 2.f * clamp01(v) - 1.f, a = std::max(0.f, std::fabs(x) - 0.02f) / 0.98f;
		return x < 0.f ? -24.f * a : 24.f * a;
	}
	/// q: TIME, PITCH, FEEDBK, HEADS, TONE, FREEZE.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx& c) {
		const bool frozen = q[5] > 0.5f;
		if ((count++ & 15) == 0) {
			const float s = semis(q[1]);
			rate = std::exp2(s / 12.f);
			want = timeOf(q, c.bpm);
			const float hz = 700.f * std::exp2(4.7f * clamp01(q[4]));
			damp = 1.f - std::exp(-6.2831853f * std::min(hz, 0.45f * sr) / sr);
			if (late < 0.f)
				late = lateB = want;
		}
		if (frozen != held) {
			held = frozen;
			if (held) {
				heldAt = ring.w;
				loopAt = 0.0;
			}
			else {  // from where the held echo stood to the live one
				lateB = std::max(3.f, late - static_cast<float>(loopAt) + static_cast<float>(ring.w - heldAt));
				fade = 0.f;
			}
		}
		// Another time: from one place to the other in 30 ms, never a sweep.
		if (fade >= 1.f && std::fabs(want - late) > 1.f && !held) {
			lateB = late;
			late = want;
			fade = 0.f;
		}
		fade = std::min(1.f, fade + 1.f / (0.03f * sr));
		live += ((frozen ? 0.f : 1.f) - live) * lagC * 4.f;
		const float turn = 2.f * clamp01(q[2]) - 1.f, amount = std::max(0.f, std::fabs(turn) - 0.03f) / 0.97f;
		fb += (1.02f * amount - fb) * lagC;
		spin += ((turn < 0.f ? 1.f : 0.f) - spin) * lagC;
		// Two heads, half a window apart, each under a sin^2; the wheel stands still at PITCH 0.
		const bool low = ph < 0.5f;
		ph += (1.f - rate) / win;
		int enters = 0;  // the head that comes in now: 1 the first, 2 the second
		if (ph >= 1.f || ph < 0.f) {
			const float to = std::min((0.02f + 0.18f * clamp01(q[3])) * sr, 1.6f * late), over = ph < 0.f ? ph : ph - 1.f;
			ph = over * (win / to);  // what it went past, in frames: another window moves no head
			ph -= std::floor(ph);
			win = to;
			enters = 1;
		}
		else if ((ph < 0.5f) != low)
			enters = 2;
		const float a0 = ph, b0 = ph >= 0.5f ? ph - 0.5f : ph + 0.5f;
		// It comes in where the music looks like what the other one reads: two heads
		// out of phase would pull the pitch (12 cents at -24).
		if (enters == 1)
			offA = match((a0 - 0.5f) * win, (b0 - 0.5f) * win + offB);
		else if (enters == 2)
			offB = match((b0 - 0.5f) * win, (a0 - 0.5f) * win + offA);
		const float still = rate == 1.f ? 1.f : 0.f;
		rest += (still - rest) * (1.f / (0.01f * sr));
		const float sn = std::sin(sons4::kPi * a0), wa = sn * sn, wb = 1.f - wa;
		// Frozen, the head goes round the last echo.
		if (held) {
			loopAt += 1.0;
			if (loopAt >= static_cast<double>(late))
				loopAt -= static_cast<double>(late);
		}
		float y[2];
		const float dry[2] = {l, r};
		const double base = static_cast<double>(held ? heldAt : ring.w) - 3.0;
		for (int k = 0; k < 2; k++) {
			auto tap = [&](float t, float at) {
				if (!held)
					return ring.cubic(base - std::max(0.0, static_cast<double>(t + at)), k);
				// The seam of the loop: its last 10 ms turn into what comes before its start.
				const double len = static_cast<double>(t);
				double p = loopAt - static_cast<double>(at);
				p -= std::floor(p / len) * len;
				const float edge = std::min(0.01f * sr, 0.25f * t), u = 1.f - (t - static_cast<float>(p)) / edge;
				const float v = ring.cubic(base - len + p, k);
				return u <= 0.f ? v : v + u * (ring.cubic(base - 2.0 * len + p, k) - v);
			};
			auto echo = [&](float at) {
				const float v = tap(late, at);
				return fade >= 1.f ? v : v * fade + (1.f - fade) * tap(lateB, at);
			};
			const float plain = echo(0.f);
			float turned = plain;
			if (rest < 0.999f)
				turned = rest * plain + (1.f - rest) * (wa * echo((a0 - 0.5f) * win + offA) + wb * echo((b0 - 0.5f) * win + offB));
			y[k] = turned;
			back[k] = plain + spin * (turned - plain);
		}
		// What goes round: the echo, or the echo already moved; held, its lows out.
		for (int k = 0; k < 2; k++) {
			lp[k] += damp * (back[k] - lp[k]);
			hp[k] += (6.2831853f * 30.f / sr) * (lp[k] - hp[k]);
			last[k] = 5.f * ins24::holdLoop(0.2f * fb * (lp[k] - hp[k]));
		}
		if (live > 0.01f)
			ring.put(live * (dry[0] + last[0]), live * (dry[1] + last[1]));
		l = kLevel * y[0];
		r = kLevel * y[1];
	}

private:
	float rest = 1.f, back[2] = {}, offA = 0.f, offB = 0.f;
	/// How far a head at `at` moves (frames, 12 ms and a quarter window at most) to be
	/// in phase with the one at `with`: the best normalised correlation over 21 ms.
	float match(float at, float with) const {
		auto mono = [&](int64_t p) {
			const size_t i = 2u * (static_cast<uint32_t>(p) & ring.mask);
			return ring.d[i] + ring.d[i + 1];
		};
		const int len = std::max(1, static_cast<int>(late)), loop = static_cast<int>(loopAt);
		auto put = [&](float a, int i) {  // the place in the ring, `i` frames before what the head reads
			int64_t p;
			if (held) {
				int q = (loop - static_cast<int>(a) - i) % len;
				p = heldAt - 3 - len + (q < 0 ? q + len : q);
			}
			else
				p = ring.w - 3 - std::max(0, static_cast<int>(late + a)) - i;
			return p;
		};
		constexpr int kPoints = 64;
		float want[kPoints];
		const int gap = std::max(1, static_cast<int>(0.021f * sr) / kPoints);
		float level = 0.f;
		for (int i = 0; i < kPoints; i++) {
			want[i] = mono(put(with, i * gap));
			level += want[i] * want[i];
		}
		if (level < 1e-4f)
			return 0.f;
		const int reach = static_cast<int>(std::min(0.012f * sr, 0.25f * win));
		auto score = [&](int o) {
			float c = 0.f, e = 1e-3f;
			for (int i = 0; i < kPoints; i++) {
				const float x = mono(put(at + static_cast<float>(o), i * gap));
				c += x * want[i];
				e += x * x;
			}
			return c * std::fabs(c) / e;
		};
		int best = 0;
		float top = score(0);
		const int from = held ? -reach : std::max(-reach, -static_cast<int>(late + at));
		const int by = std::max(2, static_cast<int>(sr / 12000.f));
		for (int o = from; o <= reach; o += by)
			if (const float s = score(o); s > top) {
				top = s;
				best = o;
			}
		const int mid = best;
		for (int o = std::max(from, mid - by + 1); o < mid + by; o++)
			if (const float s = score(o); s > top) {
				top = s;
				best = o;
			}
		return static_cast<float>(best);
	}
};

}  // namespace ins25
