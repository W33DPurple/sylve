#pragma once
// (lot 10) From float to 24 (or 16) bits: the sum of two draws of one step (TPDF, two steps from end to end) is added
// before the rounding, so that what the rounding throws away is a steady hiss and no more distortion of the quiet sounds
// (S. P. Lipshitz, R. A. Wannamaker, J. Vanderkooy, "Quantization and Dither: A Theoretical Survey", JAES 40, 1992).
// Digital silence stays digital silence. One Dither a file, or a channel; pure C++17.
#include <cmath>
#include <cstdint>

namespace core {

struct Dither {
	uint32_t s = 0x9E3779B9u;
	/// 0 .. 1, every step of 2^-32 (xorshift32, G. Marsaglia, 2003).
	double draw() {
		s ^= s << 13, s ^= s >> 17, s ^= s << 5;
		return static_cast<double>(s) / 4294967296.0;
	}
	/// `v` (full scale = 1) on `full` steps: 8388607 for 24 bits, 32767 for 16.
	int32_t to(float v, double full = 8388607.0) {
		if (v == 0.f || !std::isfinite(v))
			return 0;
		const double x = static_cast<double>(v) * full + draw() - draw();
		return static_cast<int32_t>(std::lrint(x > full ? full : x < -full ? -full : x));
	}
};

}  // namespace core
