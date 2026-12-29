#pragma once
// ECORCE's last stage (2026-11-05, the sound batch): what Safety does when it
// is on. Pure C++17, no Rack header, nothing allocated.
//
//   CLIP      a soft clipper four times oversampled (the two half-band stages
//             of the STUDIOFX Common.hpp, as the true-peak meter): the drive
//             (CLIP, 0 to +6 dB) into a curve linear up to 70 % of the
//             ceiling, then a tanh that never passes it. At 0 dB the clipper
//             is out: the signal only goes through a delay as long as its
//             round trip (38 samples; the round trip is 38.5), so that
//             turning it in or out is a crossfade of 20 ms between two nearly
//             identical signals.
//   LIMIT     a look-ahead limiter on the true peak: the peak four times
//             oversampled (and the sample peak), the gain each sample needs to
//             stay under the ceiling, the least of it over the look-ahead
//             (1.5 ms), a release (10, 30, 100, 300 ms, or auto: a fast
//             release after a short peak, a slow one after a long reduction),
//             then a moving average over the look-ahead: the gain is down
//             before the peak arrives, with no corner. The audio waits for
//             it: 1.5 ms + 21 samples (the detector's own delay, 19 samples,
//             and a margin of two each side of the peak).
//
// Whatever the program, what goes out stays under the ceiling, the peaks
// between the samples included (tests: within 0.1 dB, as the meter of
// Loudness.hpp reads it).
#include "../studiofx/Common.hpp"

#include <cmath>
#include <cstdint>

namespace ecorce {

/// A gain that glides and lands exactly on its target (its time: set()).
struct Glide {
	float now = 0.f, c = 0.001f;
	bool started = false;
	void set(float seconds, float sr) { c = 1.f - std::exp(-1.f / (seconds * sr)); }
	float step(float target) {
		if (!started) {
			now = target;
			started = true;
		}
		now += c * (target - now);
		if (std::fabs(target - now) < 1e-6f * (1.f + std::fabs(target)))
			now = target;
		return now;
	}
};

/// The curve of the clipper: linear to 70 % of `ceil` (or `knee`), then a tanh up to it.
inline float clipCurve(float x, float ceil, float knee = 0.7f) {
	float a = std::fabs(x), k = knee * ceil;
	if (a <= k)
		return x;
	float w = (1.f - knee) * ceil;
	float y = k + w * std::tanh((a - k) / w);
	return x < 0.f ? -y : y;
}

struct Clipper4x {
	static constexpr int kLatency = 38;  // samples (the round trip is 37.75: measured, tests/moteurs/ecorce_mesures.cpp, change)
	bool whole = false;                  // (lot 10) one of its four times faster samples more: 38 all right (Finish.hpp)
	float last[2] = {};
	static constexpr int kDryMask = 63;
	sfx::Halfband2x<8> first[2];
	sfx::Halfband2x<4> second[2];
	float dry[2][kDryMask + 1] = {};
	int pos = 0;
	bool running = false;  // the oversampled path is worked out

	void reset() {
		for (int c = 0; c < 2; c++) {
			first[c].reset();
			second[c].reset();
			for (float& v : dry[c])
				v = 0.f;
			last[c] = 0.f;
		}
		pos = 0;
		running = false;
	}
	/// One stereo sample: `wet` 0 = the delay only, 1 = clipped; `drive` the
	/// gain into the curve, `ceil` its ceiling (volts).
	void process(float wet, float drive, float ceil, float& l, float& r, float knee = 0.7f) {
		pos = (pos + 1) & kDryMask;
		dry[0][pos] = l;
		dry[1][pos] = r;
		int at = (pos - kLatency) & kDryMask;
		float d0 = dry[0][at], d1 = dry[1][at];
		if (wet <= 0.f) {
			running = false;
			l = d0;
			r = d1;
			return;
		}
		if (!running) {  // the filters start from silence (the crossfade hides it)
			for (int c = 0; c < 2; c++) {
				first[c].reset();
				second[c].reset();
			}
			running = true;
		}
		float io[2] = {l, r};
		for (int c = 0; c < 2; c++) {
			float a, b, a0, a1, b0, b1;
			first[c].up(io[c] * drive, a, b);
			second[c].up(a, a0, a1);
			second[c].up(b, b0, b1);
			if (whole) {
				const float next = b1;
				b1 = b0, b0 = a1, a1 = a0, a0 = last[c];
				last[c] = next;
			}
			float da = second[c].down(clipCurve(a0, ceil, knee), clipCurve(a1, ceil, knee));
			float db = second[c].down(clipCurve(b0, ceil, knee), clipCurve(b1, ceil, knee));
			io[c] = first[c].down(da, db);
		}
		l = d0 + wet * (io[0] - d0);
		r = d1 + wet * (io[1] - d1);
	}
};

/// The highest point of the sound between its samples: four times oversampled (32 taps a phase), a parabola through
/// the highest three. (lot 23) From Finish.hpp, for the true-peak ceiling too: its two half-band stages missed the top
/// of the hats, and 0.1 to 0.3 dB went over what CEILING says (an export at -1.0 dBTP read -0.7).
struct PeakFour {
	static constexpr int kSide = 16;
	float taps[3][2 * kSide];
	float four[2][2] = {};  // the last two of the four times oversampled, a side (for the parabola)
	PeakFour() {
		auto bessel = [](double x) {
			double s = 1.0, t = 1.0;
			for (int k = 1; k < 40; k++) {
				t *= (x / (2.0 * k)) * (x / (2.0 * k));
				s += t;
			}
			return s;
		};
		for (int p = 0; p < 3; p++) {
			double sum = 0.0, h[2 * kSide];
			for (int k = 0; k < 2 * kSide; k++) {
				const double x = k - kSide + 1 - 0.25 * (p + 1), w = x / kSide;
				h[k] = std::sin(3.14159265358979323846 * x) / (3.14159265358979323846 * x) * bessel(5.0 * std::sqrt(std::fmax(0.0, 1.0 - w * w)));
				sum += h[k];
			}
			for (int k = 0; k < 2 * kSide; k++)
				taps[p][k] = static_cast<float>(h[k] / sum);
		}
	}
	void reset() { four[0][0] = four[0][1] = four[1][0] = four[1][1] = 0.f; }
	/// Around the sample kSide back in the ring `a` (its last sample at `at`), side `c`; `ceil` a volt level: nobody asks under half of it.
	float around(const float* a, int c, int at, int mask, float ceil) {
		const float x0 = a[(at - kSide) & mask], x1 = a[(at - kSide + 1) & mask];
		if (std::fmax(std::fabs(x0), std::fabs(x1)) < 0.5f * ceil) {
			four[c][0] = four[c][1] = x1;
			return 0.f;
		}
		float v[6] = {four[c][0], four[c][1], 0.f, 0.f, 0.f, x1}, most = 0.f;
		for (int p = 0; p < 3; p++) {
			float y = 0.f;
			for (int k = 0; k < 2 * kSide; k++)
				y += taps[p][k] * a[(at - 2 * kSide + 1 + k) & mask];
			v[2 + p] = y;
		}
		for (int i = 1; i < 5; i++) {
			const float l = v[i - 1], m = v[i], r = v[i + 1], s = std::fabs(m);
			most = std::fmax(most, s);
			if (s > 0.8f * ceil && s >= std::fabs(l) && s >= std::fabs(r)) {
				const float bend = l - 2.f * m + r;
				if (std::fabs(bend) > 1e-9f)
					most = std::fmax(most, std::fabs(m - 0.125f * (l - r) * (l - r) / bend));
			}
		}
		four[c][0] = v[4], four[c][1] = x1;
		return std::fmax(most, std::fabs(x1));
	}
};

/// The release of the limiter, a step of the control (P_CEIL_REL).
constexpr float kCeilReleaseSeconds[4] = {0.01f, 0.03f, 0.1f, 0.3f};
constexpr int kCeilReleaseAuto = 4;

struct TruePeakLimiter {
	static constexpr int kRing = 1024;  // samples, a power of two
	static constexpr int kMask = kRing - 1;
	static constexpr int kDetect = 19;  // samples the detector may take (PeakFour: 16)
	static constexpr float kLookSeconds = 0.0015f;
	PeakFour top;
	float audio[2][kRing] = {};
	// The least gain over the window: a queue of (sample, gain), increasing.
	int64_t qAt[kRing] = {};
	float qGain[kRing] = {};
	int qHead = 0, qTail = 0;
	float held[kRing] = {};  // after the release, for the moving average
	double sum = 0.0;
	int64_t n = 0;
	int look = 72, window = 80, delay = 93;
	float fast = 1.f, slow = 1.f;
	float cFast[4] = {}, cAutoFast = 0.f, cSlowDown = 0.f, cSlowUp = 0.f;
	float gain = 1.f, reductionDb = 0.f;

	TruePeakLimiter() { setSampleRate(48000.f); }

	void setSampleRate(float sr) {
		look = static_cast<int>(std::lround(kLookSeconds * sr));
		look = look < 4 ? 4 : (look > 480 ? 480 : look);
		window = look + 8;
		delay = look + kDetect + 2;
		for (int i = 0; i < 4; i++)
			cFast[i] = 1.f - std::exp(-1.f / (kCeilReleaseSeconds[i] * sr));
		cAutoFast = 1.f - std::exp(-1.f / (0.04f * sr));
		cSlowDown = 1.f - std::exp(-1.f / (0.25f * sr));
		cSlowUp = 1.f - std::exp(-1.f / (0.8f * sr));
		reset();
	}
	void reset() {
		top.reset();
		for (int c = 0; c < 2; c++)
			for (float& v : audio[c])
				v = 0.f;
		for (float& v : held)
			v = 1.f;
		sum = static_cast<double>(look);
		qHead = qTail = 0;
		n = 0;
		fast = slow = gain = 1.f;
		reductionDb = 0.f;
	}
	/// The samples between what comes in and what goes out.
	int latency() const { return delay; }

	/// One stereo sample under `ceil` (volts); `release` a step of
	/// kCeilReleaseSeconds or kCeilReleaseAuto.
	void process(float ceil, int release, float& l, float& r) {
		n++;
		int at = static_cast<int>(n & kMask);
		audio[0][at] = l;
		audio[1][at] = r;
		// The peak between the samples and the samples themselves, PeakFour::kSide back.
		const float peak = std::fmax(top.around(audio[0], 0, at, kMask, ceil), top.around(audio[1], 1, at, kMask, ceil));
		const float hold = 0.991f * ceil;  // 0.08 dB under: the gain that moves between two samples took that back (measured on a loud kick)
		float need = peak > hold ? hold / peak : 1.f;
		// The least over the window.
		while (qTail != qHead && qGain[(qTail - 1) & kMask] >= need)
			qTail = (qTail - 1) & kMask;
		qAt[qTail] = n;
		qGain[qTail] = need;
		qTail = (qTail + 1) & kMask;
		while (qAt[qHead] <= n - window)
			qHead = (qHead + 1) & kMask;
		float least = qGain[qHead];
		// The release (down at once: the average below is the attack).
		float g;
		if (release >= kCeilReleaseAuto) {
			fast = least < fast ? least : fast + cAutoFast * (least - fast);
			slow += (least < slow ? cSlowDown : cSlowUp) * (least - slow);
			g = std::fmin(fast, slow);
		}
		else {
			int k = release < 0 ? 0 : release;
			fast = least < fast ? least : fast + cFast[k] * (least - fast);
			g = fast;
		}
		// The moving average over the look-ahead.
		sum += static_cast<double>(g) - static_cast<double>(held[(at - look) & kMask]);
		held[at] = g;
		gain = static_cast<float>(sum / look);
		if (gain > 1.f)
			gain = 1.f;
		int out = (at - delay) & kMask;
		l = audio[0][out] * gain;
		r = audio[1][out] * gain;
		if ((n & 7) == 0)
			reductionDb = gain < 0.99999f ? -20.f * std::log10(std::fmax(gain, 1e-4f)) : 0.f;
	}
};

}  // namespace ecorce
