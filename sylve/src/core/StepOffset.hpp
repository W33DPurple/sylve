#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {
// Per-value format marker. Old normalized values and choices stay in [0,1].
// [2,4] stores 3 + signed travel, so mixed patterns need no version flag
// and a paste or an undo cannot detach the marker from its value.
inline bool hasOffset(float v) { return v >= 2.f && v <= 4.f; }
inline float stepUnit(float v) { return v < 0.f ? 0.f : v > 1.f ? 1.f : v; }
inline float stepStore(float base, float played, bool fixed = false) {
	return fixed ? stepUnit(played) : 3.f + (stepUnit(played) - stepUnit(base));
}
inline float stepPlay(float base, float stored) {
	return hasOffset(stored) ? stepUnit(base + (stored - 3.f)) : stored;
}
// Keep every historical byte. 256..766 encode -255..255 travel ticks.
inline uint16_t packStep(float v) {
	return hasOffset(v) ? uint16_t(511 + std::lround((v - 3.f) * 255.f)) : uint16_t(std::lround(stepUnit(v) * 255.f));
}
inline float unpackStep(uint16_t q) {
	return q > 255 ? 3.f + (int(q) - 511) / 255.f : q / 255.f;
}
// Native ranges include bipolar controls and pitches down to -48.
// Reserve [-65,-63] outside those ranges for the same normalized travel.
inline bool nativeOffset(float v) { return v >= -65.f && v <= -63.f; }
inline float nativeStore(float base, float v, float lo, float hi, bool fixed = false) {
	if (fixed || !(hi > lo)) return v;
	return stepStore((base - lo) / (hi - lo), (v - lo) / (hi - lo)) - 67.f;
}
inline float nativePlay(float base, float v, float lo, float hi) {
	if (!nativeOffset(v) || !(hi > lo)) return v;
	return lo + (hi - lo) * stepPlay((base - lo) / (hi - lo), v + 67.f);
}
inline float nativeMark(float v) { return nativeOffset(v) ? v + 67.f : 0.f; }
inline void offsetText(char* out, size_t size, float stored) {
	if (!hasOffset(stored) || !size)
		return;
	const size_t n = std::strlen(out);
	if (n < size)
		std::snprintf(out + n, size - n, " %+d%%", int(std::lround((stored - 3.f) * 100.f)));
}
// Push 1 has eight characters. Keep the sign and the complete percentage.
inline void offsetColumn(char* out, size_t size, float stored) {
	if (!hasOffset(stored) || size < 2) return;
	char suffix[8];
	std::snprintf(suffix, sizeof(suffix), "%+d%%", int(std::lround((stored - 3.f) * 100.f)));
	const size_t width = size > 9 ? 8 : size - 1;
	const size_t tail = std::strlen(suffix);
	if (tail >= width) return;
	size_t n = std::strlen(out);
	if (n + tail > width && out[0] == '*') std::memmove(out, out + 1, n--);
	if (n + tail > width) n = width - tail;
	if (n + tail < width) out[n++] = ' ';
	std::memcpy(out + n, suffix, tail + 1);
}
} // namespace core
