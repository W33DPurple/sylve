#pragma once
// (lot 2412, moteurs) FRIENDS: six slopes that share one time, one ratio and one
// shape, a source for SEVE; after Just Friends of Mannequins. Sources.hpp plugs
// it (T_FRIENDS). Pure, nothing allocated; a tick of any length, or each sample.
//
// The maker's technical map (ref/moteurs/just_friends/SOURCES.md):
//   TIME    the speed of the first slope (IDENTITY)
//   INTONE  the middle: all at that speed; to the right 2N..6N go 2..6 times as
//           fast, to the left 1/2..1/6
//   RAMP    where the top is, the length unmoved
//   CURVE   the middle straight; right: exponential, then a sine; left:
//           logarithmic, then a rectangle
//   TRANSIENT  a stroke up and down, deaf to a trigger until it is over;
//   SUSTAIN    up while the gate is held; CYCLE: for ever
//   a trigger at one input goes on to those before it, down to IDENTITY
//   VOLLEY  (its map: RUN patched, TRANSIENT) a trigger = a burst of strokes, six at
//           0 V, 1 to 36 by the voltage (lot 2512)
//   MIX     the largest of each slope over its number
// (est.): what lies between the shapes, the fine travel round INTONE's middle.
#include <cmath>
#include <cstdint>

namespace seve {

enum FriendMode { FM_TRANSIENT, FM_SUSTAIN, FM_CYCLE, FM_VOLLEY, FM_COUNT };
constexpr const char* kFriendModes[FM_COUNT] = {"TRANSIENT", "SUSTAIN", "CYCLE", "VOLLEY"};
struct FriendSet {
	float seconds = 1.f;                         // IDENTITY's length
	float intone = 0.5f, ramp = 0.5f, curve = 0.5f;  // 0..1, 0.5 the middle
	int mode = FM_CYCLE;
	int volley = 6;  // VOLLEY: the strokes a trigger gives
};

struct JustFriends {
	static constexpr int kN = 6;
	float out[kN] = {}, mix = 0.f;  // 0..1
	/// The speed of slope `n` (0..5) against IDENTITY's.
	static float ratio(int n, float intone) {
		float x = 2.f * intone - 1.f;
		x = x < -1.f ? -1.f : (x > 1.f ? 1.f : x);
		const float fine = x * (0.35f + 0.65f * x * x);  // finer round the middle; the ends exact
		return std::exp2(fine * std::log2(static_cast<float>(n + 1)));
	}
	/// CURVE on 0..1: every shape goes through 0 and 1.
	static float bend(float x, float curve) {
		const float c = 2.f * curve - 1.f;
		if (c >= 0.f) {
			const float e = x * x * x, s = 0.5f - 0.5f * std::cos(3.14159265f * x);
			return c < 0.5f ? x + 2.f * c * (e - x) : e + (2.f * c - 1.f) * (s - e);
		}
		const float a = -c, y = 1.f - x, g = 1.f - y * y * y;
		if (a < 0.5f)
			return x + 2.f * a * (g - x);
		const float w = 2.f * a - 1.f;  // towards the rectangle: full as soon as it has begun
		const float r = x <= 0.f ? 0.f : 1.f;
		const float fast = 1.f - std::pow(y, 3.f + 40.f * w);
		return w >= 0.999f ? r : fast;
	}
	void reset() {
		for (int i = 0; i < kN; i++) {
			ph[i] = out[i] = 0.f;
			going[i] = high[i] = false;
			left[i] = 0;
		}
		mix = 0.f;
	}
	/// `gates`: a bit an input (bit 0 IDENTITY .. bit 5 6N); `wired`: the inputs that have their own
	/// cable (the others listen to the one after them).
	/// `need`: the slopes somebody reads (the others keep their last value).
	void tick(const FriendSet& s, float dt, uint8_t gates, uint8_t wired = 0x20, uint8_t need = 0x3F) {
		if (s.intone != kept) {
			kept = s.intone;
			for (int i = 0; i < kN; i++)
				ratios[i] = ratio(i, kept);
		}
		bool g = false;
		const float ramp = s.ramp < 0.001f ? 0.001f : (s.ramp > 0.999f ? 0.999f : s.ramp);
		mix = 0.f;
		for (int i = kN - 1; i >= 0; i--) {
			if (wired & (1u << i))
				g = (gates >> i) & 1u;
			const bool edge = g && !high[i];
			high[i] = g;
			if (!((need >> i) & 1u))
				continue;
			const double d = static_cast<double>(dt) * ratios[i] / (s.seconds > 1e-4f ? s.seconds : 1e-4f);  // (double: hours on the clock with no drift)
			switch (s.mode) {
				case FM_TRANSIENT:
					if (edge && !going[i]) {
						going[i] = true;
						ph[i] = 0.f;
					}
					if (going[i] && (ph[i] += d) >= 1.f) {
						ph[i] = 0.f;
						going[i] = false;
					}
					break;
				case FM_VOLLEY:  // (est.) a trigger in the middle of a burst: all of it again, from the stroke that plays
					if (edge) {
						if (!going[i])
							ph[i] = 0.0;
						going[i] = true;
						left[i] = s.volley;
					}
					if (going[i] && (ph[i] += d) >= 1.0) {
						ph[i] -= std::floor(ph[i]);
						if (--left[i] <= 0) {
							ph[i] = 0.0;
							going[i] = false;
						}
					}
					break;
				case FM_SUSTAIN:
					// Up while held, down after: the place on the slope is kept from one to the other.
					if (g) {
						if (ph[i] > ramp)
							ph[i] = ramp * (1.f - ph[i]) / (1.f - ramp);
						ph[i] = ph[i] + d < ramp ? ph[i] + d : ramp;
						going[i] = true;
					}
					else if (going[i]) {
						if (ph[i] < ramp)
							ph[i] = 1.f - ph[i] * (1.f - ramp) / ramp;
						if ((ph[i] += d) >= 1.f) {
							ph[i] = 0.f;
							going[i] = false;
						}
					}
					break;
				default:
					going[i] = true;
					ph[i] = edge ? 0.f : ph[i] + d;
					ph[i] -= std::floor(ph[i]);
					break;
			}
			const float x = static_cast<float>(ph[i] <= ramp ? ph[i] / ramp : (1.0 - ph[i]) / (1.f - ramp));
			// The rectangle is up as it rises, down as it falls.
			const float c = s.curve;
			out[i] = c < 0.001f ? (going[i] && ph[i] <= ramp ? 1.f : 0.f) : bend(x < 0.f ? 0.f : (x > 1.f ? 1.f : x), c);
			const float m = out[i] / static_cast<float>(i + 1);
			mix = m > mix ? m : mix;
		}
	}
	/// CYCLE put where the clock is: `turns` of IDENTITY since the start.
	void place(double turns, float intone) {
		for (int i = 0; i < kN; i++) {
			const double p = turns * ratio(i, intone);
			ph[i] = p - std::floor(p);
			going[i] = true;
		}
	}
	double at(int n) const { return ph[n]; }

private:
	float kept = -1.f, ratios[kN] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
	double ph[kN] = {};
	bool going[kN] = {}, high[kN] = {};
	int left[kN] = {};
};

}  // namespace seve
