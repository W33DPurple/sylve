#pragma once
// (lot1512 liste, 23) A time-stretch off the audio thread (WSOLA): the length of a
// 16-bit stereo buffer changed, its pitch kept. Hann frames of 40 ms laid every 20 ms;
// each taken within +-10 ms of where the time is, where it best continues the frame
// before (the correlation of their mono sum). It allocates: the UI thread only.
// tests/test_lot1512_liste_key.cpp.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace core {

/// `in`: `n` interleaved stereo frames at `rate`; the output lasts `factor` times as
/// long (0.25..4; 1 = a copy).
inline std::vector<int16_t> stretchWsola(const int16_t* in, int n, float rate, float factor) {
	std::vector<int16_t> out;
	if (!in || n <= 0)
		return out;
	factor = std::max(0.25f, std::min(4.f, factor));
	const int total = std::max(1, static_cast<int>(std::lround(n * static_cast<double>(factor))));
	if (std::fabs(factor - 1.f) < 1e-4f || n < 64) {
		out.assign(in, in + static_cast<size_t>(n) * 2);
		return out;
	}
	const int frame = std::max(16, (static_cast<int>(0.04f * rate) / 2) * 2);
	const int hop = frame / 2;
	const int tol = frame / 4;
	const double ha = hop / static_cast<double>(factor);
	std::vector<float> acc(static_cast<size_t>(total + frame) * 2, 0.f), wsum(static_cast<size_t>(total + frame), 0.f);
	std::vector<float> win(static_cast<size_t>(frame));
	for (int i = 0; i < frame; i++)
		win[static_cast<size_t>(i)] = 0.5f - 0.5f * std::cos(6.2831853f * (i + 0.5f) / frame);
	auto mono = [&](int i) { return i < 0 || i >= n ? 0.f : (static_cast<float>(in[2 * i]) + static_cast<float>(in[2 * i + 1])); };
	int prev = 0;  // where the frame before was taken
	for (int k = 0;; k++) {
		const int at = k * hop;
		if (at >= total)
			break;
		const int nominal = static_cast<int>(std::lround(k * ha));
		int best = nominal;
		if (k > 0) {
			const int natural = prev + hop;  // what would continue the frame before
			double bv = -1e300;
			for (int d = -tol; d <= tol; d++) {
				const int c = nominal + d;
				if (c < 0 || c >= n)
					continue;
				double s = 0.0;
				for (int i = 0; i < hop; i += 2)
					s += static_cast<double>(mono(natural + i)) * mono(c + i);
				if (s > bv) {
					bv = s;
					best = c;
				}
			}
		}
		best = std::max(0, std::min(n - 1, best));
		for (int i = 0; i < frame && at + i < total + frame; i++) {
			const int src = best + i;
			if (src >= n)
				break;
			const float w = win[static_cast<size_t>(i)];
			acc[static_cast<size_t>(at + i) * 2] += w * in[2 * src];
			acc[static_cast<size_t>(at + i) * 2 + 1] += w * in[2 * src + 1];
			wsum[static_cast<size_t>(at + i)] += w;
		}
		prev = best;
	}
	out.resize(static_cast<size_t>(total) * 2);
	for (int i = 0; i < total; i++) {
		const float w = wsum[static_cast<size_t>(i)] > 1e-3f ? wsum[static_cast<size_t>(i)] : 1.f;
		for (int ch = 0; ch < 2; ch++) {
			const float v = acc[static_cast<size_t>(i) * 2 + ch] / w;
			out[static_cast<size_t>(i) * 2 + ch] = static_cast<int16_t>(std::lround(std::max(-32768.f, std::min(32767.f, v))));
		}
	}
	return out;
}

}  // namespace core
