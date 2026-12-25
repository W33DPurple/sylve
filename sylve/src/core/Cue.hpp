#pragma once
// (2026-11-05) wave 3: the CUE (headphones). Pure C++17, no Rack dependency
// (tests/test_rackmix.cpp).
//
// Two outputs on Push Core, CUE L / R (to a second pair of the audio
// interface, the headphones). Shift + Solo + a machine's upper button = that
// machine in the headphones (again = out), without touching the mix: taken
// from its channel before the fader, the mute and the solo (a muted machine
// is heard there: that is the point, it is prepared before it comes in),
// before the master bus and its inserts. Several can be cued at once.
// Volume > DRIVE, third page CUE: encoder 1 = CUE LEVEL (the fader law of the
// master), encoder 2 = CUE MIX (the cue alone ... the main mix alone), encoder
// 3 = METRO (the click of the metronome in the cue). Nothing cued and CUE MIX
// on CUE: the outputs are silent. A patch of before: nothing cued.
// The Solo button blinks while something is cued; with Shift + Solo held the
// upper row shows it (amber = cued, dim = can be cued).
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace core {

constexpr int kCueChannels = 8;

struct CueSet {
	float level = 0.8f;  // a fader position (gain = level^2, as the master)
	float blend = 0.f;   // 0 = the cue alone, 1 = the main mix alone
	float metro = 0.f;   // 1 = the metronome's click in the cue
	uint8_t on[kCueChannels] = {};

	bool any() const {
		for (uint8_t c : on)
			if (c)
				return true;
		return false;
	}
	bool cued(int ch) const { return ch >= 0 && ch < kCueChannels && on[ch]; }
	/// Channel `ch` in or out; its new state.
	bool toggle(int ch) {
		if (ch < 0 || ch >= kCueChannels)
			return false;
		on[ch] = on[ch] ? 0 : 1;
		return on[ch] != 0;
	}
	float gain() const { return level <= 0.f ? 0.f : level * level; }
};

/// The sum of the cued channels, one sample.
struct CueMix {
	float l = 0.f, r = 0.f;
	void clear() { l = r = 0.f; }
	void feed(const CueSet& s, int ch, float sl, float sr) {
		if (s.cued(ch)) {
			l += sl;
			r += sr;
		}
	}
	/// The CUE outputs: the cue (and the click) blended with the main mix, at CUE LEVEL.
	void out(const CueSet& s, float mainL, float mainR, float click, float& oL, float& oR) const {
		float b = s.blend < 0.f ? 0.f : (s.blend > 1.f ? 1.f : s.blend);
		float c = s.metro > 0.5f ? click : 0.f;
		float g = s.gain();
		oL = g * ((1.f - b) * (l + c) + b * mainL);
		oR = g * ((1.f - b) * (r + c) + b * mainR);
	}
};

/// "CUE" / "MAIN" / "60/40" (cue / main), 8 characters at most.
inline void cueBlendText(float blend, char* out, size_t size) {
	int m = static_cast<int>(std::lround((blend < 0.f ? 0.f : (blend > 1.f ? 1.f : blend)) * 100.f));
	if (m <= 0)
		std::snprintf(out, size, "CUE");
	else if (m >= 100)
		std::snprintf(out, size, "MAIN");
	else
		std::snprintf(out, size, "%d/%d", 100 - m, m);
}
/// "-3.2dB", "-inf".
inline void cueLevelText(float level, char* out, size_t size) {
	float g = level <= 0.f ? 0.f : level * level;
	if (g <= 0.0001f)
		std::snprintf(out, size, "-inf");
	else
		std::snprintf(out, size, "%+.1fdB", static_cast<double>(20.f * std::log10(g)));
}

}  // namespace core
