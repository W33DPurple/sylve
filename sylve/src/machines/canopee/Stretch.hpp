#pragma once
// (lot 0312, nappes) STRETCH — POLLEN's second mode (pollen::Engine, MODE =
// STRETCH): what POLLEN eats (the machine of the rack, VOX IN, a WAV of the
// menu, a seed) stretched eight to fifty times into a pad, the method of Paul
// Nasca's "Paul's Extreme Sound Stretch" (2006, the algorithm he published
// with it): a long window of the sound, its spectrum, its phases thrown at
// random, back in time, the windows laid every quarter of their length while
// the reading head crawls (FACTOR times slower than the sound); what is heard
// is the sound's colour held, never its attacks. SMEAR between a phase
// vocoder's phases (0: each frequency measured between two windows and its
// phase carried on, the partials whole: a clean, glassy stretch) and
// Paulstretch's random ones (1: the cloud), each frequency's level smeared
// over the windows as it goes up. WINDOW 2048 .. 16384 points (43 .. 341 ms at
// 48 kHz): short = the sound's grain, long = a smooth cloud. The FFT is the
// house's (insert/sons3/Fft.hpp, its stages: a window's work is spread over
// sixty-odd samples, one step a sample, never one sample a millisecond).
//
// One stream for all the keys (one transform a window, not one a key): each
// key reads it through its own pitch shifter (two heads in a delay line,
// crossfaded; a key at C4 reads it as it is). The stream has no attacks to
// smear, the shifter's crossfades pass unheard (est.). buildef/STRETCH.md.
// Everything is allocated with it (the UI thread); nothing in step().
#include "../insert/sons3/Fft.hpp"
#include "OwnPoly.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace pollen {

struct Stretch {
	static constexpr int kSizes = 4;
	static constexpr int kMinLog = 11;  // 2048
	static constexpr int kMaxN = 1 << (kMinLog + kSizes - 1);  // 16384
	static constexpr int kRing = 32768;  // the stream (> kMaxN + a hop + the shifters' reach)
	static constexpr int kChunk = 1024;  // the samples or bins of one step
	static constexpr int kShift = 4096;  // the pitch shifters' span (85 ms at 48 kHz)
	static constexpr int kShiftMin = 64;

	sons3::Fft fft[kSizes];
	std::vector<float> win;  // sqrt(Hann) of kMaxN points: size N reads it every kMaxN / N
	std::vector<sons3::Cpx> z;
	std::vector<float> magS;  // the levels smeared, L then R (kMaxN / 2 + 1 each)
	std::vector<float> lastPh, accPh;  // the phase vocoder's (turns): the last window's, the one laid
	std::vector<float> ring;  // the stream, L R interleaved
	uint32_t rnd = 0x6D2B79F5u;

	// The work of the window being made: one step a sample.
	enum Job { J_IDLE, J_READ, J_FWD, J_SPEC, J_INV, J_ADD };
	int job = J_IDLE, jobAt = 0;
	int size = 2;           // the window of the work (0..3), taken at its start
	int n = 8192, hop = 2048;
	uint32_t wp = 0;        // the stream's sample now (only its low bits address the ring)
	uint32_t nextStart = 0; // where the next window's work starts
	uint32_t base = 0;      // where the window being made is laid
	double start = 0.0, perSample = 1.0;  // the window's first frame in its source, the frames a sample
	double prevStart = 0.0;  // the last window's
	float delta = 0.f;       // how far the head went since (samples of the stream), the frequencies' measure
	bool hasPrev = false;
	float smear = 0.8f, smooth = 0.f, spreadW = 0.5f, gain = 1.f;
	bool silentFrame = false;
	bool primed = false;
	bool first = true;  // no window before this one: its phases as they are

	Stretch() : win(static_cast<size_t>(kMaxN)), z(static_cast<size_t>(kMaxN)), magS(static_cast<size_t>(kMaxN + 2), 0.f), lastPh(static_cast<size_t>(kMaxN + 2), 0.f), accPh(static_cast<size_t>(kMaxN + 2), 0.f), ring(static_cast<size_t>(2 * kRing), 0.f) {
		for (int s = 0; s < kSizes; s++)
			fft[s].init(1 << (kMinLog + s));
		for (int i = 0; i < kMaxN; i++)
			win[static_cast<size_t>(i)] = static_cast<float>(std::sin(3.14159265358979 * i / kMaxN));
	}
	static int sizeN(int s) { return 1 << (kMinLog + (s < 0 ? 0 : (s >= kSizes ? kSizes - 1 : s))); }
	/// From silence: the stream emptied, the first window starts now.
	void reset() {
		std::fill(ring.begin(), ring.end(), 0.f);
		std::fill(magS.begin(), magS.end(), 0.f);
		hasPrev = false;
		job = J_IDLE;
		jobAt = 0;
		nextStart = wp;
		primed = true;
	}
	float rand01() {
		rnd ^= rnd << 13;
		rnd ^= rnd >> 17;
		rnd ^= rnd << 5;
		return static_cast<float>(rnd >> 8) * (1.f / 16777216.f);
	}
	/// The stream at `delay` samples behind now (> 0, fractional), L R.
	void read(float delay, float& l, float& r) const {
		float d = delay < 1.f ? 1.f : delay;
		int di = static_cast<int>(d);
		float f = d - static_cast<float>(di);
		uint32_t a = (wp - static_cast<uint32_t>(di)) & (kRing - 1);
		uint32_t b = (a - 1u) & (kRing - 1);
		l = ring[2 * a] + f * (ring[2 * b] - ring[2 * a]);
		r = ring[2 * a + 1] + f * (ring[2 * b + 1] - ring[2 * a + 1]);
	}
	/// True when a new window's work must start now (the caller then calls
	/// begin() with where it reads); then one step() a sample.
	bool due() const { return job == J_IDLE && static_cast<int32_t>(wp - nextStart) >= 0; }
	/// A window from frame `from` of its source, `frames` a sample (`silent`: nothing to read).
	void begin(int windowSize, double from, double framesPerSample, bool silent, float smear01, float spread01) {
		int s = windowSize < 0 ? 0 : (windowSize >= kSizes ? kSizes - 1 : windowSize);
		if (s != size) {  // another window: what was laid ahead is cleared (each sample is laid four times)
			for (int i = 0; i < kMaxN + kShift; i++) {
				uint32_t a = (wp + static_cast<uint32_t>(i)) & (kRing - 1);
				ring[2 * a] = ring[2 * a + 1] = 0.f;
			}
			std::fill(magS.begin(), magS.end(), 0.f);
			hasPrev = false;
			nextStart = wp;
		}
		size = s;
		n = sizeN(s);
		hop = n / 4;
		base = nextStart + static_cast<uint32_t>(hop);  // laid a hop later: done well before it plays
		nextStart += static_cast<uint32_t>(hop);
		start = from;
		perSample = framesPerSample;
		silentFrame = silent;
		// The head's way since the last window, in samples of the stream: what a
		// phase turned by between the two tells each frequency (the phase vocoder).
		delta = hasPrev && perSample > 0.0 ? static_cast<float>((from - prevStart) / perSample) : 0.f;
		if (!(std::fabs(delta) < 0.5f * static_cast<float>(n)))
			delta = 0.f;  // a jump (the strip, the memory looped): the bins' centres this once
		prevStart = from;
		smear = smear01 < 0.f ? 0.f : (smear01 > 1.f ? 1.f : smear01);
		smooth = 0.8f * smear * smear;
		spreadW = spread01 < 0.f ? 0.f : (spread01 > 1.f ? 1.f : spread01);
		// The windows sum as the waves (2 under four sqrt(Hann)) with the vocoder's
		// phases; with random ones as the powers (sqrt(1.5)), less what a partial's
		// bins thrown apart lose under the window (measured: 0.85, not 1.22).
		gain = 1.f / (static_cast<float>(n) * (2.f + (0.85f - 2.f) * smear));
		first = !hasPrev;
		hasPrev = !silent;
		job = J_READ;
		jobAt = 0;
	}
	/// One step of the window's work. `src(pos, l, r)`: the source at frame `pos`.
	template <class Src>
	void step(Src&& src) {
		switch (job) {
			case J_READ: {
				const int stride = kMaxN / n;
				const int a = jobAt * kChunk, b = a + kChunk < n ? a + kChunk : n;
				for (int i = a; i < b; i++) {
					float l = 0.f, r = 0.f;
					if (!silentFrame)
						src(start + static_cast<double>(i) * perSample, l, r);
					float w = win[static_cast<size_t>(i * stride)];
					z[static_cast<size_t>(i)].re = l * w;
					z[static_cast<size_t>(i)].im = r * w;
				}
				if (b >= n) {
					job = J_FWD;
					jobAt = 0;
				}
				else
					jobAt++;
				break;
			}
			case J_FWD:
				fft[size].stage(z.data(), jobAt, false);
				if (++jobAt >= fft[size].stages()) {
					job = J_SPEC;
					jobAt = 0;
				}
				break;
			case J_SPEC: {
				const int half = n / 2;
				const int a = jobAt * kChunk, b = a + kChunk < half + 1 ? a + kChunk : half + 1;
				for (int k = a; k < b; k++)
					bin(k);
				if (b >= half + 1) {
					job = J_INV;
					jobAt = 0;
				}
				else
					jobAt++;
				break;
			}
			case J_INV:
				fft[size].stage(z.data(), jobAt, true);
				if (++jobAt >= fft[size].stages()) {
					job = J_ADD;
					jobAt = 0;
				}
				break;
			case J_ADD: {
				if (jobAt == 0)  // the last hop of the window: no window laid there yet
					for (int i = n - hop; i < n; i++) {
						uint32_t q = (base + static_cast<uint32_t>(i)) & (kRing - 1);
						ring[2 * q] = ring[2 * q + 1] = 0.f;
					}
				const int stride = kMaxN / n;
				const int a = jobAt * kChunk, b = a + kChunk < n ? a + kChunk : n;
				for (int i = a; i < b; i++) {
					float w = win[static_cast<size_t>(i * stride)] * gain;
					uint32_t q = (base + static_cast<uint32_t>(i)) & (kRing - 1);
					ring[2 * q] += z[static_cast<size_t>(i)].re * w;
					ring[2 * q + 1] += z[static_cast<size_t>(i)].im * w;
				}
				if (b >= n) {
					job = J_IDLE;
					jobAt = 0;
				}
				else
					jobAt++;
				break;
			}
			default: break;
		}
	}
	/// After each sample: the stream moves on.
	void advance() { wp++; }

  private:
	/// Bin `k` and its mirror: L and R apart (one transform held both), each
	/// level smeared, each phase carried on (the vocoder) and thrown at random
	/// by SMEAR of a whole turn, together again.
	void bin(int k) {
		const int half = n / 2;
		sons3::Cpx& A = z[static_cast<size_t>(k)];
		sons3::Cpx& C = z[static_cast<size_t>((n - k) & (n - 1))];
		float y0r = 0.5f * (A.re + C.re), y0i = 0.5f * (A.im - C.im);
		float y1r = 0.5f * (A.im + C.im), y1i = -0.5f * (A.re - C.re);
		float tL = smear * (rand01() - 0.5f);
		float tR = tL + spreadW * (smear * (rand01() - 0.5f) - tL);
		turn(y0r, y0i, k, static_cast<size_t>(k), tL);
		turn(y1r, y1i, k, static_cast<size_t>(half + 1 + k), tR);
		if (k == 0 || k == half) {
			A.re = y0r;
			A.im = y1r;
			return;
		}
		A.re = y0r - y1i;
		A.im = y0i + y1r;
		C.re = y0r + y1i;
		C.im = -y0i + y1r;
	}
	static float wrapTurn(float x) { return x - std::floor(x + 0.5f); }
	/// (re, im) of bin `k` (its state at `at`) to its smeared level and its phase:
	/// the vocoder's carried a hop on, plus `t` of a turn.
	void turn(float& re, float& im, int k, size_t at, float t) {
		float m = std::sqrt(re * re + im * im);
		float& sm = magS[at];
		sm = smooth > 0.f ? sm * smooth + m * (1.f - smooth) : m;
		float ph;
		if (smear < 0.999f) {
			const float centre = static_cast<float>(k) / static_cast<float>(n);  // turns a sample
			const float now = std::atan2(im, re) * 0.15915494f;
			if (first)
				accPh[at] = now;
			else {
				float w = centre;
				if (delta != 0.f)
					w += wrapTurn(now - lastPh[at] - centre * delta) / delta;
				accPh[at] = wrapTurn(accPh[at] + w * static_cast<float>(hop));
			}
			lastPh[at] = now;
			ph = accPh[at];
		}
		else
			ph = 0.f;  // all random: the vocoder rests
		ph += t;
		re = sm * ownpoly::sin01(ph + 0.25f);
		im = sm * ownpoly::sin01(ph);
		if (k == 0 || k == n / 2)
			im = 0.f;
		if (!std::isfinite(re + im))
			re = im = sm = 0.f;
	}
};

}  // namespace pollen
