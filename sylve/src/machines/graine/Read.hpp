#pragma once
// GRAINE (lot 20): the file read between its frames, whatever the speed of the head. Pure C++17.
//
// Four points (the Hermite of before) let the images of the highs through when a file is played
// lower, or when it is at 44.1 kHz and the engine at 48, and took some of its highs away; read
// faster inside a grain, a stretch or a formant, everything over the new Nyquist folded back.
// Here: 24 points of a Kaiser-windowed sinc (beta 6.2, about 65 dB), 257 phases with a line
// between two, one table for a head at the file's speed or slower and eight for faster ones, a
// quarter of an octave apart (their cut follows the speed, down to a quarter). A head exactly on
// a frame at the file's speed reads the frame itself: the file, to the bit.
//
// tests/moteurs/graine_son.cpp measures it.
#include <cmath>
#include <cstdint>

namespace graine {

struct SincTable {
	static constexpr int kTaps = 24, kPhases = 256, kSpeeds = 9;
	alignas(32) float t[kSpeeds][kPhases + 1][kTaps];
	double upTo[kSpeeds];  // the fastest head of each table
	SincTable() {
		const double beta = 6.2, pi = 3.14159265358979323846;
		auto i0 = [](double x) {
			double sum = 1.0, term = 1.0;
			for (int k = 1; k < 40; k++) {
				term *= (x / (2.0 * k)) * (x / (2.0 * k));
				sum += term;
			}
			return sum;
		};
		const double norm = i0(beta), half = kTaps * 0.5;
		for (int s = 0; s < kSpeeds; s++) {
			upTo[s] = std::pow(2.0, 0.25 * s) + 1e-6;
			const double cut = 0.47 / std::pow(2.0, 0.25 * s);  // of the file's rate
			for (int p = 0; p <= kPhases; p++) {
				double sum = 0.0, w[kTaps];
				for (int k = 0; k < kTaps; k++) {
					const double x = (k - (kTaps / 2 - 1)) - static_cast<double>(p) / kPhases;
					const double a = 2.0 * cut * x, u = x / half;
					const double sinc = std::fabs(a) < 1e-12 ? 1.0 : std::sin(pi * a) / (pi * a);
					w[k] = std::fabs(u) >= 1.0 ? 0.0 : sinc * i0(beta * std::sqrt(1.0 - u * u)) / norm;
					sum += w[k];
				}
				for (int k = 0; k < kTaps; k++)
					t[s][p][k] = static_cast<float>(w[k] / sum);
			}
		}
	}
	int speedOf(double step) const {
		step = std::fabs(step);
		int s = 0;
		while (s < kSpeeds - 1 && step > upTo[s])
			s++;
		return s;
	}
};
/// Made once (Engine() asks it first, never the audio thread).
inline const SincTable& sincTable() {
	static const SincTable t;
	return t;
}
/// Frame `pos` of `frames` stereo frames, for a head that moves `step` frames a sample (int16 units).
/// From 0 to 1 with no corner nor bend at either end (every short fade of GRAINE).
inline float ease(float x) { return x * x * x * (x * (6.f * x - 15.f) + 10.f); }
inline void sincRead(const int16_t* data, int frames, double pos, double step, float& l, float& r) {
	if (!(pos >= 0.0) || pos >= frames) {
		l = r = 0.f;
		return;
	}
	constexpr int N = SincTable::kTaps;
	const SincTable& st = sincTable();
	const int i = static_cast<int>(pos), s = st.speedOf(step);
	const double fr = pos - i;
	if (s == 0 && fr < 1e-5) {
		l = data[static_cast<size_t>(i) * 2];
		r = data[static_cast<size_t>(i) * 2 + 1];
		return;
	}
	const float u = static_cast<float>(fr * SincTable::kPhases);
	const int p = static_cast<int>(u);
	const float f = u - p;
	const float* a = st.t[s][p];
	const float* c = st.t[s][p < SincTable::kPhases ? p + 1 : p];
	const int from = i - (N / 2 - 1);
	int16_t edge[2 * N];
	const int16_t* d = data + static_cast<std::ptrdiff_t>(from) * 2;
	if (from < 0 || from + N > frames) {  // before the file and after it: its first and its last frame, held (a step would ring)
		for (int k = 0; k < N; k++) {
			const int j = from + k < 0 ? 0 : from + k < frames ? from + k : frames - 1;
			edge[2 * k] = data[static_cast<size_t>(j) * 2];
			edge[2 * k + 1] = data[static_cast<size_t>(j) * 2 + 1];
		}
		d = edge;
	}
	float sl = 0.f, sr = 0.f;
	for (int k = 0; k < N; k++) {
		const float w = a[k] + f * (c[k] - a[k]);
		sl += w * static_cast<float>(d[2 * k]);
		sr += w * static_cast<float>(d[2 * k + 1]);
	}
	l = sl;
	r = sr;
}

}  // namespace graine
