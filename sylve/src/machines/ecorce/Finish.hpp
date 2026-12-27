#pragma once
// (lot 10) ECORCE's ceilings with a character: CLEAN, PUNCH, LOUD, SAFE (CEIL TYPE, after the two of before, which are
// not touched). One limiter, in decibels, whose numbers change:
//
//   what it hears  the peaks four times oversampled (32 taps a phase) with a parabola through the highest three: the
//                  top between two of the four values too (the limiter of before let 0.1 to 0.2 dB over on a dense mix);
//   the link       each side asks for its own reduction; LINK brings the smaller to the larger (100 %: one gain, the
//                  image does not move; 0 %: each its own, louder, and a hit on one side leaves the other alone);
//   stage 1        the most asked for over the 5 ms to come, and held a little (longer than half a wave of 50 Hz in
//                  CLEAN and SAFE: the gain stands still between two crests, the lows are not bent);
//   stage 2        the release: fast down to a slow level, which follows only what lasts. A lone peak is gone at once, a
//                  loud passage is held without breathing. A CeilRel other than auto: that time alone;
//   the average    three in a row over the 5 ms: the gain is there before the peak, with no corner;
//   the clipper    PUNCH and LOUD: a crest that passes what lasts (its own slow follower) by more than a margin is
//                  clipped, four times oversampled, rather than turned down: the start of a kick does not duck the
//                  mix. A sound that lasts is limited, not clipped: a held bass stays a bass.
//
// 5 ms + 19 samples + the 38 of the clipper. Pure C++17, no Rack header, nothing allocated.
#include "Ceiling.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ecorce {

enum FinishStyle { FS_CLEAN, FS_PUNCH, FS_LOUD, FS_SAFE, kFinishStyles };
struct FinishNumbers {
	float hold;      // s: what is asked for stays after its peak
	float fast;      // s: down to the slow level
	float rise, fall;  // s: of the slow level
	float keep;      // of what lasts, what the slow level takes
	float over;      // dB over what lasts where the clipper starts; < 0 = no clipper
	float under;     // dB under the ceiling
	bool linked;     // whatever LINK says
};
// Chosen on the figures of tests/moteurs/ecorce_mesures.cpp (plafond), at equal reduction.
constexpr FinishNumbers kFinish[kFinishStyles] = {
	{0.010f, 0.050f, 0.15f, 0.5f, 0.6f, -1.f, 0.f, false},  // CLEAN: nothing bent (0 % on 50 Hz), 0.5 dB quieter than the true-peak one
	{0.001f, 0.040f, 0.06f, 0.3f, 0.6f, 1.0f, 0.f, false},  // PUNCH: the start of the kick stays
	{0.000f, 0.015f, 0.15f, 0.2f, 0.5f, 0.3f, 0.f, false},  // LOUD: half the loudness lost, 3 % on a held 50 Hz
	{0.012f, 0.200f, 0.10f, 1.5f, 1.0f, -1.f, 0.3f, true},  // SAFE: the mix turned down as one, slowly: the least pumping, the quietest
};

struct Finish {
	static constexpr int kSide = 16, kRing = 4096, kMask = kRing - 1;
	static constexpr float kLook = 0.005f, kDb = 8.6858896f;
	struct Lane {
		int64_t qAt[kRing] = {};
		float qDb[kRing] = {};
		int head = 0, tail = 0;
		float slow = 0.f, now = 0.f;
		float box[3][kRing] = {};
		double sum[3] = {};
		void reset() { *this = Lane(); }
	};
	Lane lane[2];
	Clipper4x clip;
	Glide clipOn, clipDrive;
	float audio[2][kRing] = {};
	float four[2][2] = {};     // the last two of the four times oversampled, a side (for the parabola)
	float taps[3][2 * kSide];
	float sampleRate = 48000.f;
	int64_t n = 0;
	int box[3] = {80, 80, 80}, all = 238, delay = 253;
	float lasts = 0.f, held = 0.f, cHeld = 0.f, cUp = 0.f, cDown = 0.f;  // the clipper's own idea of what lasts, dB
	float reductionDb = 0.f;

	Finish() {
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
				h[k] = std::sin(3.14159265358979323846 * x) / (3.14159265358979323846 * x) * bessel(5.0 * std::sqrt(std::max(0.0, 1.0 - w * w)));
				sum += h[k];
			}
			for (int k = 0; k < 2 * kSide; k++)
				taps[p][k] = static_cast<float>(h[k] / sum);
		}
		clip.whole = true;
		setSampleRate(48000.f);
	}
	void setSampleRate(float sr) {
		sampleRate = sr;
		const int look = std::min(std::max(static_cast<int>(kLook * sr), 9), kRing / 2);
		box[0] = box[1] = box[2] = look / 3;
		all = 3 * box[0] - 2;
		delay = all + kSide + 3;
		cHeld = std::exp(-1.f / (0.015f * sr));
		cUp = 1.f - std::exp(-1.f / (0.05f * sr));
		cDown = 1.f - std::exp(-1.f / (0.2f * sr));
		clipOn.set(0.02f, sr);
		clipDrive.set(0.02f, sr);
		reset();
	}
	void reset() {
		for (Lane& x : lane)
			x.reset();
		for (int c = 0; c < 2; c++) {
			std::fill(audio[c], audio[c] + kRing, 0.f);
			four[c][0] = four[c][1] = 0.f;
		}
		clip.reset();
		clipOn.started = clipDrive.started = false;
		n = 0;
		lasts = held = reductionDb = 0.f;
	}
	int latency() const { return Clipper4x::kLatency + delay; }

	/// The highest point of side `c` around the sample kSide back, `ceil` a volt level under which nobody asks.
	float peak(int c, int at, float ceil) {
		const float* a = audio[c];
		const float x0 = a[(at - kSide) & kMask], x1 = a[(at - kSide + 1) & kMask];
		if (std::fmax(std::fabs(x0), std::fabs(x1)) < 0.5f * ceil) {
			four[c][0] = four[c][1] = x1;
			return 0.f;
		}
		float v[6] = {four[c][0], four[c][1], 0.f, 0.f, 0.f, x1}, most = 0.f;
		for (int p = 0; p < 3; p++) {
			float y = 0.f;
			for (int k = 0; k < 2 * kSide; k++)
				y += taps[p][k] * a[(at - 2 * kSide + 1 + k) & kMask];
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

	/// One stereo sample under `ceil` (volts). `release`: a step of kCeilReleaseSeconds, or kCeilReleaseAuto. `link` 0..1.
	/// `clipDb`, `clipGain`: CLIP, as the true-peak ceiling takes it (0 dB: the style alone decides).
	void process(int style, float ceil, int release, float link, float clipDb, float clipGain, float& l, float& r) {
		const FinishNumbers& s = kFinish[style];
		n++;
		// the clipper, on what passes what lasts
		const bool clips = s.over >= 0.f || clipDb > 0.f;
		const float on = clipOn.step(clips ? 1.f : 0.f), drive = clipDrive.step(clipGain);
		float top = ceil;
		{
			const float a = std::fmax(std::fabs(l), std::fabs(r)) * drive, over = a > ceil ? kDb * std::log(a / ceil) : 0.f;
			held = std::fmax(over, held * cHeld);
			lasts += (held > lasts ? cUp : cDown) * (held - lasts);
			if (clipDb <= 0.f && s.over >= 0.f)
				top = ceil * std::exp((lasts + s.over) / kDb);
		}
		clip.process(on, drive, top, l, r, clipDb > 0.f ? 0.7f : 0.85f);
		const int at = static_cast<int>(n & kMask);
		audio[0][at] = l;
		audio[1][at] = r;
		// what each side asks for, dB
		const float to = ceil * std::exp(-s.under / kDb);
		float ask[2];
		for (int c = 0; c < 2; c++) {
			const float p = peak(c, at, to);
			ask[c] = p > to ? kDb * std::log(p / to) + 0.05f : 0.f;
		}
		const float k = s.linked ? 1.f : link, both = std::fmax(ask[0], ask[1]);
		const int window = all + 4 + static_cast<int>(s.hold * sampleRate);
		const bool autoRel = release >= kCeilReleaseAuto;
		const float fast = coef(autoRel ? s.fast : kCeilReleaseSeconds[release < 0 ? 0 : release]);
		const float rise = coef(s.rise), fall = coef(s.fall);
		float g[2];
		for (int c = 0; c < 2; c++) {
			Lane& q = lane[c];
			const float a = ask[c] + k * (both - ask[c]);
			while (q.tail != q.head && q.qDb[(q.tail - 1) & kMask] <= a)
				q.tail = (q.tail - 1) & kMask;
			q.qAt[q.tail] = n;
			q.qDb[q.tail] = a;
			q.tail = (q.tail + 1) & kMask;
			while (q.qAt[q.head] <= n - window)
				q.head = (q.head + 1) & kMask;
			const float most = q.qDb[q.head], keep = autoRel ? s.keep * most : 0.f;
			q.slow += (keep > q.slow ? rise : fall) * (keep - q.slow);
			q.now = std::fmax(most, q.now + fast * (std::fmin(q.slow, q.now) - q.now));
			if (q.now < 1e-5f)
				q.now = 0.f;
			float v = q.now;
			for (int b = 0; b < 3; b++) {
				q.sum[b] += static_cast<double>(v) - static_cast<double>(q.box[b][(at - box[b]) & kMask]);
				q.box[b][at] = v;
				v = static_cast<float>(q.sum[b] / box[b]);
			}
			g[c] = v;
		}
		const int out = (at - delay) & kMask;
		l = audio[0][out] * (g[0] > 1e-5f ? std::exp(-g[0] / kDb) : 1.f);
		r = audio[1][out] * (g[1] > 1e-5f ? std::exp(-g[1] / kDb) : 1.f);
		reductionDb = std::fmax(g[0], g[1]);
	}

private:
	float coef(float seconds) const { return seconds <= 0.f ? 1.f : std::fmin(1.f, 1.f / (seconds * sampleRate)); }
};

}  // namespace ecorce
