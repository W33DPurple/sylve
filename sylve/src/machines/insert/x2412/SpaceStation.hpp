#pragma once
// (lot 2412, moteurs) SPACE ST: a reverb and multi-tap echo in ONE short delay
// line, after the Ursa Major Space Station SST-282 (Christopher Moore, 1978).
// Played by Core's buses (core/SharedFx.hpp) and as an insert (X2412.hpp).
// Free of <rack.hpp>; process() allocates nothing.
//
// What is published (ref/moteurs/spacestation/SOURCES.md):
//   * one delay line of about 255 ms, mono; a bandwidth of 7 kHz;
//   * 24 reading points: 1 for the echo (1 to 255 ms) fed back in echo mode, 15
//     that move at random and are summed into the feedback in reverb mode, 8
//     that are heard (the "audition" taps), odd ones left, even ones right;
//   * 16 patterns of those eight: echo, slaps, clusters (fatty, cloud), space
//     repeats, rooms, combs;
//   * separate decays for the lows and the highs;
//   * N still taps are stable under a gain of 1/N; because they move, the loop
//     takes about three times that before it sings.
// (est.): the times of the eight taps of each pattern, the speeds of the motion,
// the corner of the two decays. The original's taps jump by steps with no
// smoothing (a noise of its own); here they slide between samples.
//
// Held whatever DECAY: what goes back passes holdLoop (a straight line to 3.5 V,
// 7 V at most) and a 20 Hz high-pass, so the loop fills up and stays there.
#include "ErbeVerb.hpp"

namespace ins24 {

constexpr int kStationPatterns = 16;
constexpr const char* kStationNames[kStationPatterns] = {"ECHO", "SLAP 1", "SLAP 2", "FATTY", "CLOUD", "REPEAT 1", "REPEAT 2", "REPEAT 3",
                                                         "ROOM 1", "ROOM 2", "ROOM 3", "ROOM 4", "COMB 1", "COMB 2", "COMB 3", "COMB 4"};
/// The eight heard taps of each pattern, ms (est.).
constexpr float kStationTaps[kStationPatterns][8] = {
	{250.f, 250.f, 250.f, 250.f, 250.f, 250.f, 250.f, 250.f},  // ECHO
	{62.f, 71.f, 66.f, 75.f, 124.f, 133.f, 128.f, 139.f},      // SLAP 1
	{110.f, 118.f, 113.f, 124.f, 221.f, 230.f, 226.f, 237.f},  // SLAP 2
	{7.f, 11.f, 14.f, 19.f, 23.f, 27.f, 32.f, 37.f},           // FATTY
	{29.f, 43.f, 58.f, 77.f, 91.f, 109.f, 127.f, 149.f},       // CLOUD
	{60.f, 60.f, 120.f, 120.f, 180.f, 180.f, 240.f, 240.f},    // REPEAT 1: together
	{31.f, 62.f, 93.f, 124.f, 155.f, 186.f, 217.f, 248.f},     // REPEAT 2: side to side
	{20.f, 34.f, 57.f, 83.f, 114.f, 152.f, 196.f, 247.f},      // REPEAT 3: opening
	{3.f, 5.f, 11.f, 13.f, 19.f, 23.f, 31.f, 37.f},            // ROOM 1
	{9.f, 13.f, 22.f, 29.f, 41.f, 47.f, 61.f, 71.f},           // ROOM 2
	{17.f, 23.f, 41.f, 53.f, 73.f, 89.f, 107.f, 127.f},        // ROOM 3
	{37.f, 47.f, 79.f, 97.f, 131.f, 157.f, 191.f, 227.f},      // ROOM 4
	{2.f, 2.5f, 4.f, 5.f, 6.f, 7.5f, 8.f, 10.f},               // COMB 1
	{4.f, 4.5f, 8.f, 9.f, 12.f, 13.5f, 16.f, 18.f},            // COMB 2
	{7.f, 7.7f, 14.f, 15.4f, 21.f, 23.1f, 28.f, 30.8f},        // COMB 3
	{11.f, 12.4f, 22.f, 24.8f, 33.f, 37.2f, 44.f, 49.6f},      // COMB 4
};

struct StationSet {
	int pattern = 10;       // ROOM 3
	float decay = 0.6f, echo = 0.7f, low = 0.6f, high = 0.5f, motion = 0.4f, mode = 0.f;  // mode: 0 the loop is the fifteen moving taps, 1 the echo's
};

struct Station {
	static constexpr int kFb = 15, kOut = 8;
	static constexpr float kLine = 0.255f;
	std::vector<float> line;
	int cap = 0, w = 0, count = 0, pat = -1;
	float sr = 48000.f, at[kFb] = {}, go[kFb] = {}, aim[kFb] = {}, tap[kOut] = {}, echoAt = -1.f;
	float loS = 0.f, hiS = 0.f, hp = 0.f, in1 = 0.f, in2 = 0.f, o1[2] = {}, o2[2] = {}, bandC = 0.f, loC = 0.f, hiC = 0.f, hpC = 0.f, gain = 0.f, gainTo = 0.f, mode = 0.f, dip = 1.f;
	uint32_t rng = 0x55282001u;

	void prepare(float top) {
		const int need = static_cast<int>(0.262f * top) + 16;
		if (need > cap) {
			cap = need;
			line.assign(static_cast<size_t>(cap), 0.f);
		}
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		prepare(sr);
		bandC = 1.f - std::exp(-6.2831853f * std::min(16000.f, 0.4f * sr) / sr);  // four one-poles in all, in and out (est.)
		loC = 1.f - std::exp(-6.2831853f * 400.f / sr);
		hiC = 1.f - std::exp(-6.2831853f * 2500.f / sr);
		hpC = 1.f - std::exp(-6.2831853f * 20.f / sr);
		reset();
	}
	void reset() {
		std::fill(line.begin(), line.end(), 0.f);
		w = count = 0;
		pat = -1;
		echoAt = -1.f;
		loS = hiS = hp = in1 = in2 = gain = 0.f;
		o1[0] = o1[1] = o2[0] = o2[1] = 0.f;
		dip = 1.f;
		for (int i = 0; i < kFb; i++) {
			at[i] = (0.028f + 0.0145f * static_cast<float>(i) + 0.006f * bi()) * sr;  // spread from 22 to 240 ms
			aim[i] = at[i];
			go[i] = 0.f;
		}
	}
	float bi() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(static_cast<int32_t>(rng)) * (1.f / 2147483648.f);
	}
	/// Seconds the tail takes to fall 60 dB (0: never).
	static float tailSeconds(const StationSet& p) {
		if (p.decay > 0.8f || (p.decay > 0.4f && p.low > 0.85f))  // (measured) the lows hold it up
			return 0.f;
		return p.mode > 0.5f ? 14.f : 2.f + 12.f * p.decay;
	}
	float read(float d) const {
		const int i = static_cast<int>(d);
		const float f = d - static_cast<float>(i);
		int a = w - i;
		if (a < 0)
			a += cap;
		const int b = a == 0 ? cap - 1 : a - 1;
		return line[static_cast<size_t>(a)] + f * (line[static_cast<size_t>(b)] - line[static_cast<size_t>(a)]);
	}
	/// What is heard of the line (no dry).
	void process(const StationSet& p, float l, float r, float& ol, float& orr) {
		if ((count++ & 31) == 0)
			control(p);
		mode += ((p.mode > 0.5f ? 1.f : 0.f) - mode) * (1.f / (0.02f * sr));
		// A change of pattern: the heard taps shut for 8 ms, never a jump.
		if (pat < 0)
			setPattern(p.pattern);
		if (pat != p.pattern) {
			dip -= 1.f / (0.008f * sr);
			if (dip <= 0.f) {
				dip = 0.f;
				setPattern(p.pattern);
			}
		}
		else if (dip < 1.f)
			dip = std::min(1.f, dip + 1.f / (0.008f * sr));
		const float eWant = (0.001f + 0.254f * clamp01(p.echo)) * sr;
		if (echoAt < 0.f)
			echoAt = eWant;
		echoAt += std::min(std::max((eWant - echoAt) / (0.1f * sr), -0.5f), 0.5f);
		// The loop: the fifteen that move, or the echo.
		float fb = 0.f;
		for (int i = 0; i < kFb; i++) {
			at[i] += go[i];
			fb += (i & 1) ? -read(at[i]) : read(at[i]);
		}
		// Still, 1/15 is always safe; the taps here sing from about 2 / 15 on (measured,
		// tests/moteurs/reverbes.cpp): 1.95 / 15 at the top, held by holdLoop.
		const float gTo = gainTo;
		gain += (gTo - gain) * (1.f / (0.02f * sr));
		fb = (1.f - mode) * fb * (1.95f / kFb) + mode * 1.02f * read(std::max(echoAt, 1.f));
		// The two decays: the lows and the highs lose more at each turn.
		loS += loC * (fb - loS);
		hiS += hiC * (fb - hiS);
		const float lo = 0.45f + 0.55f * clamp01(p.low), hi = 0.1f + 0.9f * clamp01(p.high);
		fb = gain * (lo * loS + (hiS - loS) + hi * (fb - hiS));
		hp += hpC * (fb - hp);
		fb = holdLoop(fb - hp);
		in1 += bandC * (0.1f * (l + r) + fb - in1);
		in2 += bandC * (in1 - in2);
		if (++w >= cap)
			w = 0;
		line[static_cast<size_t>(w)] = in2;
		float y[2] = {0.f, 0.f};
		if (pat == 0) {  // ECHO: the echo's own time, both sides
			y[0] = 1.6f * read(std::max(echoAt, 1.f));
			y[1] = 1.6f * read(std::min(std::max(echoAt + 0.0007f * sr, 1.f), static_cast<float>(cap - 3)));
		}
		else
			for (int i = 0; i < kOut; i++)
				y[i & 1] += kPair[i >> 1] * ((i & 2) ? -read(tap[i]) : read(tap[i]));
		for (int c = 0; c < 2; c++) {
			o1[c] += bandC * (y[c] - o1[c]);
			o2[c] += bandC * (o1[c] - o2[c]);
		}
		ol = 5.f * dip * o2[0];
		orr = 5.f * dip * o2[1];
	}

private:
	static constexpr float kPair[4] = {1.f, 0.85f, 0.72f, 0.6f};  // the four levels of the pairs (est.)
	void setPattern(int p) {
		pat = p < 0 ? 0 : (p >= kStationPatterns ? kStationPatterns - 1 : p);
		for (int i = 0; i < kOut; i++)
			tap[i] = std::max(1.f, 0.001f * kStationTaps[pat][i] * sr);
	}
	/// Every 32 samples: the fifteen taps walk to new places, each at its own pace.
	void control(const StationSet& p) {
		gainTo = std::pow(clamp01(p.decay), 0.6f);
		const float m = clamp01(p.motion);
		const float rate = 0.3f * std::exp2(4.f * m);  // new places a second
		const float reach = (0.0004f + 0.0045f * m) * sr;
		for (int i = 0; i < kFb; i++) {
			const float home = (0.028f + 0.0145f * static_cast<float>(i)) * sr;
			if (bi() > 1.f - 2.f * 32.f * rate / sr)
				aim[i] = home + reach * bi();
			const float step = (aim[i] - at[i]) * std::min(1.f, 32.f * 3.f * rate / sr) / 32.f;
			go[i] = std::min(std::max(step, -0.03f), 0.03f);  // half a semitone at most
		}
	}
};

}  // namespace ins24
