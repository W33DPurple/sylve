#pragma once
// (lot 1212 jointures, ANALYSE_1212 synthèse § 10) VCA GROUPS of Push Core:
// a channel may belong to group A, B or C; the group's level (dB) moves all
// its channels at once (the drums down, the pads up), on top of their faders,
// through their 5 ms ramp (no click). Pure C++17, no Rack header
// (tests/test_lot1212_jointures_vca.cpp).
//
// Volume > Device > MIX 1/3: encoder 5 GROUP (of the channel chosen: -, A, B,
// C), encoders 6-8 VCA A, VCA B, VCA C (-inf .. +6 dB, 0.5 dB a step, Shift
// 0.1). Saved with Core ("vcaGroups"; absent: no group, all at 0 dB) and in
// the sets (the mix's).
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace vca {

constexpr int kGroups = 3;
constexpr int kChannels = 16;
constexpr float kMaxDb = 6.f, kOffDb = -60.f;  // at -60 dB or below: silence
constexpr const char* kGroupNames[kGroups + 1] = {"-", "A", "B", "C"};

struct Groups {
	uint8_t of[kChannels] = {};   // 0 = none, 1..3 = A..C
	float db[kGroups] = {0.f, 0.f, 0.f};
	float gain[kGroups] = {1.f, 1.f, 1.f};  // kept with db (the audio thread reads it)

	void setDb(int g, float d) {
		if (g < 0 || g >= kGroups)
			return;
		d = d > kMaxDb ? kMaxDb : (d < kOffDb ? kOffDb : d);
		db[g] = d;
		gain[g] = d <= kOffDb ? 0.f : std::pow(10.f, d / 20.f);
	}
	void turnDb(int g, int delta, bool fine) {
		if (g < 0 || g >= kGroups)
			return;
		float d = db[g] + delta * (fine ? 0.1f : 0.5f);
		if (db[g] <= kOffDb && delta > 0)
			d = -40.f;  // out of silence: a usable level at once
		setDb(g, d);
	}
	void turnGroup(int ch, int dir) {
		if (ch < 0 || ch >= kChannels)
			return;
		int g = of[ch] + (dir > 0 ? 1 : -1);
		of[ch] = static_cast<uint8_t>(g < 0 ? 0 : (g > kGroups ? kGroups : g));
	}
	/// The gain of channel `ch` (1 with no group).
	float gainOf(int ch) const {
		if (ch < 0 || ch >= kChannels || of[ch] == 0)
			return 1.f;
		return gain[of[ch] - 1];
	}
	bool isDefault() const {
		for (uint8_t g : of)
			if (g)
				return false;
		for (float d : db)
			if (d != 0.f)
				return false;
		return true;
	}
	/// "+0.0dB", "-inf".
	static void dbText(float d, char* out, size_t size) {
		if (d <= kOffDb)
			std::snprintf(out, size, "-inf");
		else
			std::snprintf(out, size, "%+.1fdB", static_cast<double>(d));
	}
};

}  // namespace vca
