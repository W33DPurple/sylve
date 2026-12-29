#pragma once
// GRAINE 3 (lot 1212): TONES and TEXTURE, the time of Live's warp that keeps
// the pitch. Pure C++17, nothing allocated (tests/test_lot1212_graine3_time.cpp).
//
// Two windows (Hann) overlap by half, so their sum is one: no tremolo. Each
// reads the file at the pitch asked (`pitch`, frames of the file a sample)
// from where the time pointer stood when it began; the pointer itself moves at
// the speed of the time (the tempo, or the file's own rate). So the length
// follows the time and the pitch follows `pitch`, each on its own.
//
//   TONES    windows of 46 ms, each new one slid (12 ms at most) to where the
//            wave matches the one it fades into (WSOLA: the best correlation,
//            a coarse search then a fine one): the periods line up, nothing
//            beats, a voice is heard whole, no grain in it
//            (lot 20) at each front of the file (Bank.hpp) they start again on
//            it, whole at once, and none runs into the next one before its time:
//            a hit is where the tempo says, once (it came up to 24 ms late, twice)
//   TEXTURE  windows of 120 ms that wander (up to a quarter of a window, at
//            random): pads, noises, a wash without a pulse
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace tones {

enum Kind { TONES = 0, TEXTURE = 1 };

/// What a shifter reads: anything with `float mono(double)` and
/// `void read(double, float&, float&)` over a region it wraps (Engine::Src).
struct Shifter {
	struct Win {
		double pos = 0.0;  // where in the file
		int age = 0;       // samples since it began
		bool on = false;
	};
	Win w[2];
	int len = 2048, hop = 1024;  // the window and the hop (samples out)
	int clock = 0;               // samples to the next window
	int kind = TONES;
	uint32_t rng = 0x1234567u;
	bool started = false;
	// (lot 20) the fronts of the file, in the places `at` speaks of, in order
	const int* front = nullptr;
	int nFront = 0, next = 0;    // `next`: the first one the time has not reached
	double last = 0.0;           // the time pointer, one sample ago
	Win old[2];                  // the windows of before a front, for the 3 ms they fade
	int oldLeft = 0;
	void fronts(const int* f, int n) {
		if (f == front && n == nFront)
			return;
		front = f;
		nFront = f ? n : 0;
		next = -1;
	}

	void reset() {
		w[0] = w[1] = Win();
		clock = 0;
		started = false;
		oldLeft = 0;
		next = -1;
	}
	void setup(int k, float sr) {
		kind = k;
		len = static_cast<int>((k == TEXTURE ? 0.120f : 0.046f) * sr) & ~1;
		len = len < 64 ? 64 : len;
		hop = len / 2;
	}
	float unit() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(rng >> 8) / 16777216.f;
	}
	/// The correlation of the wave at `a` and at `b` over `n` samples read at
	/// `pitch`, a sample in `stride`.
	template <class Src>
	static float corr(const Src& src, double a, double b, double pitch, int n, int stride) {
		double xy = 0.0, xx = 1e-9, yy = 1e-9;
		for (int i = 0; i < n; i += stride) {
			const double x = src.mono(a + i * pitch), y = src.mono(b + i * pitch);
			xy += x * y;
			xx += x * x;
			yy += y * y;
		}
		return static_cast<float>(xy / std::sqrt(xx * yy));
	}
	/// corr() against a wave read once: `ref`, and `yy` its energy (the same sums).
	template <class Src>
	static float corrRef(const Src& src, double a, double pitch, int n, int stride, const double* ref, double yy) {
		double xy = 0.0, xx = 1e-9;
		for (int i = 0; i < n; i += stride) {
			const double x = src.mono(a + i * pitch);
			xy += x * *ref++;
			xx += x * x;
		}
		return static_cast<float>(xy / std::sqrt(xx * yy));
	}
	/// One sample: the time pointer at `at` (frames of the file), read at
	/// `pitch` (signed: backwards when negative). `reach` = the frames of the
	/// file in 12 ms (the search of TONES).
	template <class Src>
	void sample(const Src& src, double at, double pitch, int reachFrames, float& l, float& r) {
		if (nFront > 0) {  // (lot 20)
			bool hit = false;
			if (next < 0 || !started || at < last || at > last + 64.0) {  // a jump: on a front, or just after it?
				next = 0;
				while (next < nFront && front[next] <= at)
					next++;
				hit = started && next > 0 && at - front[next - 1] < 0.25 * reachFrames;
			}
			else
				while (next < nFront && front[next] <= at) {
					next++;
					hit = true;
				}
			if (hit) {
				old[0] = w[0];
				old[1] = w[1];
				oldLeft = fadeLen();
				w[0] = w[1] = Win();
				started = false;
			}
		}
		last = at;
		if (!started || --clock <= 0) {
			clock = hop;
			// The window ending (off, or the older) gives its place to the new one.
			int i = !w[0].on ? 0 : (!w[1].on ? 1 : (w[0].age >= w[1].age ? 0 : 1));
			const int other = 1 - i;
			double p = at;
			if (started && w[other].on) {
				const double follow = w[other].pos;  // where the one that goes on reads now
				if (kind == TEXTURE)
					p = at + (unit() - 0.5f) * 0.5 * hop * std::fabs(pitch);
				else
					p = slide(src, at, follow, pitch, reachFrames);
			}
			if (nFront > 0 && next < nFront && pitch > 0.0) {  // (lot 20) not into the next front
				const double latest = front[next] - 0.0625 * reachFrames - len * pitch;
				if (p > latest)
					p = std::max(next > 0 ? static_cast<double>(front[next - 1]) : 0.0, latest);
			}
			w[i].pos = p;
			w[i].age = 0;
			w[i].on = true;
			if (!started) {  // the first: a twin at its middle beside it, so the sum is whole at once
				w[other].pos = p;
				w[other].age = hop;
				w[other].on = true;
			}
			started = true;
		}
		l = r = 0.f;
		for (Win& x : w) {
			if (!x.on)
				continue;
			const float t = static_cast<float>(x.age) / static_cast<float>(len);
			const float g = 0.5f - 0.5f * std::cos(6.2831853f * t);
			float a, b;
			src.read(x.pos, a, b);
			l += a * g;
			r += b * g;
			x.pos += pitch;
			if (++x.age >= len)
				x.on = false;
		}
		if (oldLeft > 0) {  // (lot 20)
			const float t = static_cast<float>(oldLeft--) / static_cast<float>(fadeLen());
			for (Win& x : old) {
				if (!x.on)
					continue;
				const float g = (0.5f - 0.5f * std::cos(6.2831853f * static_cast<float>(x.age) / static_cast<float>(len))) * t * t * (3.f - 2.f * t);
				float a, b;
				src.read(x.pos, a, b);
				l += a * g;
				r += b * g;
				x.pos += pitch;
				if (++x.age >= len)
					x.on = false;
			}
		}
	}
	int fadeLen() const { return len / 16; }  // 3 ms
	template <class Src>
	double slide(const Src& src, double at, double follow, double pitch, int range) {
		const int n = hop;
		double best = at;
		float bc = -2.f;
		double ref[2400];  // the window that goes on, read once instead of once a place (a long one: as before)
		const bool once = n <= 4800;
		auto refRead = [&](int stride) {
			double yy = 1e-9;
			int k = 0;
			for (int i = 0; once && i < n; i += stride) {
				ref[k] = src.mono(follow + i * pitch);
				yy += ref[k] * ref[k];
				k++;
			}
			return yy;
		};
		// (lot 20) A place far from the time asked must match clearly better: over a silence (all the
		// places alike) the window slid 12 ms early each time and the next hit was heard 12 ms late.
		auto far = [range](double d) { return 0.12f * static_cast<float>(std::fabs(d)) / static_cast<float>(range < 1 ? 1 : range); };
		double yy = refRead(4);
		if (yy < 1e-3 * n)  // nothing to match
			return at;
		for (int d = -range; d <= range; d += 4) {
			const float c = (once ? corrRef(src, at + d, pitch, n, 4, ref, yy) : corr(src, at + d, follow, pitch, n, 4)) - far(d);
			if (c > bc) {
				bc = c;
				best = at + d;
			}
		}
		const double coarse = best;
		yy = refRead(2);
		for (int d = -3; d <= 3; d++) {
			if (d == 0)
				continue;
			const float c = (once ? corrRef(src, coarse + d, pitch, n, 2, ref, yy) : corr(src, coarse + d, follow, pitch, n, 2)) - far(coarse + d - at);
			if (c > bc) {
				bc = c;
				best = coarse + d;
			}
		}
		return best;
	}
};

}  // namespace tones
