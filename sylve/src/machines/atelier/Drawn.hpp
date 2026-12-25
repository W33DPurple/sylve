#pragma once
// (lot2012 atelier3) DRAWN — the table the player draws on the pads (DRAW, its
// third mode: TABLE). Up to four frames (A-D), each one cycle given either as
// WAVE (16 or 32 points, a smooth curve through them: periodic Catmull-Rom) or
// as HARM (the first 32 harmonics, their levels, the phases at zero: sines).
// Along Pos the frames follow one another (crossfaded in time: A at 0, the last
// at 100 %). The table is made by the house's maker (GenTables::fromCycle, then
// GenTables::frame: the harmonics band-limited by octaves, no DC, each frame's
// peak at 1) into its own slot of the Table switch, DRAWN (kTableDrawnAt, the
// last: the numbers of before stay). Pure C++17, no Rack header. build()
// allocates and computes (a few ms): the worker's, never the audio thread's.
// Three buffers turn: the audio thread reads live() at the top of a block, a
// build fills a buffer it does not read and swaps (no lock, no free).
#include "../onde/OndeGenTable.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
#include <vector>

namespace atelier {

constexpr int kDrawFrames = 4;
constexpr int kDrawPts = 32;   // WAVE: 16 or 32 points
constexpr int kDrawHarm = 32;  // HARM: harmonics 1-32
enum DrawKind : uint8_t { DK_WAVE, DK_HARM };
constexpr int kDrawCycle = onde::kGenSoundPeriod;  // a cycle as the maker reads it (512 samples)

/// What the player drew: kept in the sound (Undo, history, patch). Plain data.
struct Drawn {
	float w[kDrawFrames][kDrawPts];   // WAVE: the points, -1..1 (the first `pts`)
	float h[kDrawFrames][kDrawHarm];  // HARM: the level of harmonic n + 1, 0..1
	uint8_t kind[kDrawFrames];
	uint8_t frames = 2;  // 1..4 along Pos
	uint8_t pts = 16;    // 16 or 32
	uint8_t spare[2] = {0, 0};  // no padding: key() and isDefault() read every byte
	Drawn() {
		for (int f = 0; f < kDrawFrames; f++) {
			kind[f] = DK_WAVE;
			for (int i = 0; i < kDrawPts; i++) {
				w[f][i] = i < pts ? static_cast<float>(std::sin(6.283185307179586 * i / pts)) : 0.f;
				h[f][i] = i == 0 ? 1.f : 0.f;
			}
		}
	}
	int framesUsed() const { return frames < 1 ? 1 : (frames > kDrawFrames ? kDrawFrames : frames); }
	int points() const { return pts > 16 ? kDrawPts : 16; }
	/// A key of what it holds (the worker builds again when it moves).
	uint32_t key() const {
		uint32_t k = 2166136261u;
		const uint8_t* b = reinterpret_cast<const uint8_t*>(this);
		for (size_t i = 0; i < sizeof(Drawn); i++)
			k = (k ^ b[i]) * 16777619u;
		return k;
	}
	bool isDefault() const {
		const Drawn d;
		return !std::memcmp(this, &d, sizeof(Drawn));
	}

	// --- one cycle ---------------------------------------------------------------------------
	/// Frame `f` as `n` samples (one cycle).
	void cycle(int f, float* out, int n) const {
		f = f < 0 ? 0 : (f >= kDrawFrames ? kDrawFrames - 1 : f);
		if (kind[f] == DK_HARM) {
			for (int i = 0; i < n; i++) {
				double s = 0.0;
				for (int k = 0; k < kDrawHarm; k++)
					if (h[f][k] > 0.f)
						s += h[f][k] * std::sin(6.283185307179586 * (k + 1) * i / n);
				out[i] = static_cast<float>(s);
			}
			return;
		}
		const int N = points();
		const float* p = w[f];
		for (int i = 0; i < n; i++) {
			const double u = static_cast<double>(i) * N / n;
			const int j = static_cast<int>(u);
			const double t = u - j;
			const double p0 = p[(j + N - 1) % N], p1 = p[j % N], p2 = p[(j + 1) % N], p3 = p[(j + 2) % N];
			out[i] = static_cast<float>(0.5 * (2.0 * p1 + (-p0 + p2) * t + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t * t + (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t * t * t));
		}
	}
	/// The levels of the first 32 harmonics of `c` (n samples, a power of two), the loudest at 1.
	static void harmonicsOf(const float* c, int n, float* lv) {
		std::vector<std::complex<double>> a(static_cast<size_t>(n));
		for (int i = 0; i < n; i++)
			a[static_cast<size_t>(i)] = std::isfinite(c[i]) ? c[i] : 0.f;
		onde::Bank::fft(a, false);
		double top = 1e-12;
		for (int k = 0; k < kDrawHarm && k + 1 < n / 2; k++)
			top = std::max(top, std::abs(a[static_cast<size_t>(k + 1)]));
		for (int k = 0; k < kDrawHarm; k++)
			lv[k] = k + 1 < n / 2 && top > 1e-9 ? static_cast<float>(std::abs(a[static_cast<size_t>(k + 1)]) / top) : 0.f;
	}
	/// `n` samples of a cycle as the points of frame `f` (its peak at 1).
	void pointsFrom(int f, const float* c, int n) {
		const int N = points();
		double top = 1e-9;
		for (int i = 0; i < n; i++)
			top = std::max(top, static_cast<double>(std::fabs(c[i])));
		for (int i = 0; i < kDrawPts; i++)
			w[f][i] = i < N ? static_cast<float>(c[static_cast<size_t>(i) * n / N] / top) : 0.f;
	}
	/// Frame `f` shown the other way (WAVE <> HARM): what plays stays (as near as 32 points or 32 harmonics hold it).
	void flip(int f) {
		float c[kDrawCycle];
		cycle(f, c, kDrawCycle);
		if (kind[f] == DK_WAVE) {
			harmonicsOf(c, kDrawCycle, h[f]);
			kind[f] = DK_HARM;
		}
		else {
			kind[f] = DK_WAVE;
			pointsFrom(f, c, kDrawCycle);
		}
	}
	/// 16 <> 32 points: every WAVE frame resampled through its curve.
	void setPoints(int n) {
		n = n > 16 ? kDrawPts : 16;
		if (n == points())
			return;
		float c[kDrawFrames][kDrawCycle];
		for (int f = 0; f < kDrawFrames; f++)
			cycle(f, c[f], kDrawCycle);
		pts = static_cast<uint8_t>(n);
		for (int f = 0; f < kDrawFrames; f++)
			if (kind[f] == DK_WAVE)
				for (int i = 0; i < kDrawPts; i++)
					w[f][i] = i < n ? c[f][static_cast<size_t>(i) * kDrawCycle / n] : 0.f;
	}
};
static_assert(sizeof(Drawn) == 2 * kDrawFrames * kDrawPts * sizeof(float) + kDrawFrames + 4, "Drawn: no padding");

/// The table DRAWN in the house's layout (kFrames frames), three buffers.
struct DrawnTable {
	std::vector<float> buf[3];
	std::atomic<const float*> pub{nullptr};
	int side = 0;
	DrawnTable() {
		for (auto& b : buf)
			b.assign(static_cast<size_t>(onde::kFrames) * onde::kHouseFrame, 0.f);
	}
	const float* live() const { return pub.load(std::memory_order_acquire); }
	void build(const Drawn& d) {
		const int s = (side + 1) % 3;
		float* out = buf[s].data();
		make(d, out, nullptr);
		side = s;
		pub.store(out, std::memory_order_release);
	}
	/// (lot2012 rosee5) The table of `d` into `out` (kFrames x kHouseFrame), the RMS of each
	/// frame into `rms` (kFrames; nullptr: not asked): what build() makes, for a host that
	/// holds its own buffers (ROSEE's voices). Not the audio thread.
	static void make(const Drawn& d, float* out, float* rms) {
		const int nf = d.framesUsed();
		std::vector<std::vector<float>> cyc(static_cast<size_t>(nf), std::vector<float>(kDrawCycle));
		for (int f = 0; f < nf; f++)
			d.cycle(f, cyc[static_cast<size_t>(f)].data(), kDrawCycle);
		std::vector<float> c(kDrawCycle);
		std::vector<std::complex<double>> spec, work;
		for (int k = 0; k < onde::kFrames; k++) {
			const double x = nf > 1 ? static_cast<double>(k) * (nf - 1) / (onde::kFrames - 1) : 0.0;
			const int a = static_cast<int>(x), b = a + 1 < nf ? a + 1 : a;
			const float t = static_cast<float>(x - a);
			for (int i = 0; i < kDrawCycle; i++)
				c[static_cast<size_t>(i)] = cyc[static_cast<size_t>(a)][static_cast<size_t>(i)] * (1.f - t) + cyc[static_cast<size_t>(b)][static_cast<size_t>(i)] * t;
			onde::GenTables::fromCycle(c.data(), spec, work);
			const float r = onde::GenTables::frame(out + static_cast<size_t>(k) * onde::kHouseFrame, spec, work);
			if (rms)
				rms[k] = r;
		}
	}
};

}  // namespace atelier
