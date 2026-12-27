#pragma once
// (lot 9) What the graph of ECORCE's panel shows: the spectrum of what comes in and
// of the master, the last seconds of reduction beside the level, the stereo.
//
//   ScopeFeed   the audio thread's side: what goes in and the master into a ring,
//               a point of history every 50 ms. Nothing at all unless a panel
//               watches (`watch`).
//   Spectrum    the UI thread's side: the two sides of the sound in one FFT
//               (left = the real part, right = the imaginary one), its power in
//               kSpecBands bands a sixth of an octave wide, 20 Hz to 20 kHz (a
//               pink noise is flat), and how the two sides go together, over
//               everything and under 150 Hz. Reference.hpp draws the
//               reference's with the same code.
// Pure C++17, no Rack header; Spectrum::init() allocates.
#include "../insert/sons3/Fft.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ecorce {

constexpr int kSpecBands = 120;
constexpr float kSpecLoHz = 20.f, kSpecHiHz = 20000.f;
constexpr float kStereoLowHz = 150.f;
inline float specHz(int k) { return kSpecLoHz * std::pow(kSpecHiHz / kSpecLoHz, static_cast<float>(k) / (kSpecBands - 1)); }

struct ScopeFeed {
	static constexpr int kRing = 16384;  // frames, a power of two
	static constexpr int kHist = 160;    // points: 8 s
	static constexpr float kHistSeconds = 0.05f;
	struct Point {
		float glue = 0.f, limit = 0.f, peak = 0.f;  // dB, dB, volts: the most of the 50 ms
	};
	std::atomic<bool> watch{false};
	std::vector<float> in, out;  // interleaved
	std::atomic<uint32_t> w{0};
	Point hist[kHist];
	std::atomic<uint32_t> histW{0}, histFrom{0};  // the points since a panel watches
	ScopeFeed() : in(2 * kRing, 0.f), out(2 * kRing, 0.f) {}

	// --- the audio thread
	Point now;
	int fill = 0;
	bool watched = false;
	void push(const float* i, const float* o, float glue, float limit, float sampleRate) {
		const bool on = watch.load(std::memory_order_relaxed);
		if (on != watched) {
			watched = on;
			fill = 0;
			now = Point();
			histFrom.store(histW.load(std::memory_order_relaxed), std::memory_order_release);
		}
		if (!on)
			return;
		const uint32_t at = w.load(std::memory_order_relaxed), k = 2 * (at & (kRing - 1));
		in[k] = i[0], in[k + 1] = i[1];
		out[k] = o[0], out[k + 1] = o[1];
		w.store(at + 1, std::memory_order_release);
		now.glue = std::max(now.glue, glue);
		now.limit = std::max(now.limit, limit);
		now.peak = std::max(now.peak, std::max(std::fabs(o[0]), std::fabs(o[1])));
		if (++fill >= static_cast<int>(kHistSeconds * sampleRate)) {
			fill = 0;
			const uint32_t h = histW.load(std::memory_order_relaxed);
			hist[h % kHist] = now;
			histW.store(h + 1, std::memory_order_release);
			now = Point();
		}
	}
	// --- the UI thread
	/// How many points there are to draw, the oldest first at `first` + i (modulo kHist).
	int points(uint32_t& first) const {
		const uint32_t h = histW.load(std::memory_order_acquire), n = std::min<uint32_t>(h - histFrom.load(std::memory_order_acquire), kHist - 1);
		first = h - n;
		return static_cast<int>(n);
	}
};

struct Spectrum {
	static constexpr int kFft = 8192;
	sons3::Fft fft;
	std::vector<sons3::Cpx> buf;
	std::vector<float> window;
	double power[kSpecBands] = {};  // smoothed (1 = a sine at full scale)
	double both = 0.0, cross = 0.0, bothLow = 0.0, crossLow = 0.0;
	void init() {
		if (fft.n == kFft)
			return;
		fft.init(kFft);
		buf.assign(kFft, sons3::Cpx());
		window.resize(kFft);
		for (int i = 0; i < kFft; i++)
			window[static_cast<size_t>(i)] = 0.5f - 0.5f * std::cos(6.2831853f * static_cast<float>(i) / kFft);
	}
	void clear() {
		std::fill(power, power + kSpecBands, 0.0);
		both = cross = bothLow = crossLow = 0.0;
	}
	/// One look: `get(i, l, r)` gives frame i of kFft, 1 = full scale. `up` and `down`: how much of
	/// the new one is taken where it is louder, and where it is not.
	template <class Get>
	void look(Get get, double sampleRate, double up, double down) {
		init();
		for (int i = 0; i < kFft; i++) {
			float l = 0.f, r = 0.f;
			get(i, l, r);
			const float k = window[static_cast<size_t>(i)];
			buf[static_cast<size_t>(i)].re = std::isfinite(l) ? l * k : 0.f;
			buf[static_cast<size_t>(i)].im = std::isfinite(r) ? r * k : 0.f;
		}
		fft.forward(buf.data());
		const double bin = sampleRate / kFft, full = 16.0 / (double(kFft) * kFft);
		double sLL = 0.0, sLR = 0.0, lowLL = 0.0, lowLR = 0.0;
		auto pair = [&](int k, double& p, double& x) {  // |L|^2 + |R|^2 and Re(L conj R) of bin k
			const sons3::Cpx &a = buf[static_cast<size_t>(k)], &b = buf[static_cast<size_t>(kFft - k)];
			const double lr = 0.5 * (a.re + b.re), li = 0.5 * (a.im - b.im), rr = 0.5 * (a.im + b.im), ri = 0.5 * (b.re - a.re);
			p = lr * lr + li * li + rr * rr + ri * ri;
			x = lr * rr + li * ri;
		};
		const int lowTop = std::max(2, static_cast<int>(kStereoLowHz / bin));
		for (int k = 2; k < kFft / 2; k++) {
			double p, x;
			pair(k, p, x);
			sLL += p, sLR += x;
			if (k <= lowTop)
				lowLL += p, lowLR += x;
			buf[static_cast<size_t>(k)].re = static_cast<float>(p);  // read again below (its mirror is not needed any more)
		}
		const double t = std::min(1.0, 0.5 * (up + down));
		both += t * (sLL * full - both), cross += t * (sLR * full - cross);
		bothLow += t * (lowLL * full - bothLow), crossLow += t * (lowLR * full - crossLow);
		static const double kHalf = std::pow(2.0, 1.0 / 12.0);
		for (int b = 0; b < kSpecBands; b++) {
			const double f = specHz(b), lo = f / kHalf / bin, hi = std::min(f * kHalf / bin, kFft / 2 - 1.0);
			double p = 0.0;
			if (hi > lo) {  // the bins it covers, those at the edges in part
				const int k0 = std::max(2, static_cast<int>(std::floor(lo + 0.5))), k1 = std::min(kFft / 2 - 1, static_cast<int>(std::floor(hi + 0.5)));
				for (int k = k0; k <= k1; k++)
					p += buf[static_cast<size_t>(k)].re * std::max(0.0, std::min(hi, k + 0.5) - std::max(lo, k - 0.5));
			}
			p *= 0.5 * full;  // the mean of the two sides
			power[b] += (p > power[b] ? up : down) * (p - power[b]);
		}
	}
	float db(int b) const { return static_cast<float>(10.0 * std::log10(power[b] + 1e-12)); }
	/// -1 the two sides against each other, 0 nothing in common, +1 the same. `heard`: enough to say.
	static float correlation(double both, double cross, double floor, bool& heard) {
		heard = both > floor;
		return heard ? static_cast<float>(std::max(-1.0, std::min(1.0, 2.0 * cross / both))) : 1.f;
	}
	float stereo(bool& heard) const { return correlation(both, cross, 1e-7, heard); }
	/// Under 150 Hz: said only where the lows count (within 25 dB of the whole).
	float stereoLow(bool& heard) const { return correlation(bothLow, crossLow, std::max(1e-7, 0.003 * both), heard); }
};

}  // namespace ecorce
