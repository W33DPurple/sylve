#pragma once
// (2026-11-23, lot v2 moteurs) ECORCE's studio circuits as inserts (they were
// only on the master): the engines of machines/studiofx, unchanged.
//   API 550B  the four-band EQ: each band a gain switch (-12 .. +12 dB, the
//             engraved steps) and a frequency switch (its seven), the bandwidth
//             narrowing as the gain grows (Proportional Q)
//   LA-2A     the optical leveller: PEAK RED, GAIN, COMP / LIMIT, EMPHASIS
//   2254      the Neve 2254: compressor (THRESH, RATIO, RECOVER, MAKEUP) and
//             limiter (LIMIT, on / off)
// Their defaults are heard at once (a little push on the EQ, a few dB of
// levelling). Rack volts in and out (5 V peak = +4 dBu, the studio's level).
#include "Common.hpp"
#include "../../studiofx/Equalizer550.hpp"
#include "../../studiofx/Leveler.hpp"
#include "../../studiofx/Limiter2254.hpp"

namespace insv2 {

constexpr const char* kLabelsApiGain[11] = {"-12", "-9", "-6", "-4", "-2", "0", "+2", "+4", "+6", "+9", "+12"};
constexpr const char* kLabelsApiF0[7] = {"30", "40", "50", "100", "200", "300", "400"};
constexpr const char* kLabelsApiF1[7] = {"75", "150", "180", "240", "500", "700", "1K"};
constexpr const char* kLabelsApiF2[7] = {"800", "1.5K", "3K", "5K", "8K", "10K", "12.5K"};
constexpr const char* kLabelsApiF3[7] = {"2.5K", "5K", "7K", "10K", "12.5K", "15K", "20K"};

struct Api550 {
	api550::Engine e;
	void setSampleRate(float s) {
		e.setSampleRate(s > 1000.f ? s : 48000.f);
		reset();
	}
	void reset() { e.reset(); }
	int latency() const { return e.latency(); }
	/// q: LOW, LO FREQ, LO-MID, LM FREQ, HI-MID, HM FREQ, HIGH, HI FREQ.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		api550::Params p;
		for (int b = 0; b < api550::kBands; b++) {
			p.gain[b] = pos(q[2 * b], api550::kGainSteps);
			p.freq[b] = pos(q[2 * b + 1], api550::kFreqSteps);
		}
		api550::Inputs in;
		in.audio[0] = l;
		in.audio[1] = mono ? l : r;
		in.second = !mono;
		api550::Outputs o;
		e.process(p, in, o);
		l = o.audio[0];
		r = mono ? o.audio[0] : o.audio[1];
	}
};

constexpr const char* kLabelsLa2aMode[] = {"COMP", "LIMIT"};
struct La2a {
	la2a::Engine e;
	void setSampleRate(float s) {
		e.setSampleRate(s > 1000.f ? s : 48000.f);
		reset();
	}
	void reset() { e.reset(); }
	int latency() const { return 0; }
	/// q: PEAK RED, GAIN, MODE, EMPHASIS.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		la2a::Params p;
		p.peakReduction = clampf(q[0], 0.f, 1.f);
		// (v10 console) Over half way the GAIN goes on at 40 % of its pace (0.7 at the top):
		// at its top the leveller rode the 10 V rail (+11.3 dB, +5.2 dBTP). Its
		// lower half, the default (0.2) included, as before.
		float g = clampf(q[1], 0.f, 1.f);
		p.gain = g <= 0.5f ? g : 0.5f + 0.4f * (g - 0.5f);
		p.limit = pos(q[2], 2) == 1;
		p.emphasis = clampf(q[3], 0.f, 1.f);
		la2a::Inputs in;
		in.audio[0] = l;
		in.audio[1] = mono ? l : r;
		in.second = !mono;
		la2a::Outputs o;
		e.process(p, in, o);
		l = o.audio[0];
		r = mono ? o.audio[0] : o.audio[1];
	}
};

constexpr const char* kLabelsNThresh[16] = {"-20", "-18", "-16", "-14", "-12", "-10", "-8", "-6", "-4", "-2", "0", "+2", "+4", "+6", "+8", "+10"};
constexpr const char* kLabelsNRatio[5] = {"1.5:1", "2:1", "3:1", "4:1", "6:1"};
constexpr const char* kLabelsNRecover[4] = {"400MS", "800MS", "1.5S", "AUTO"};
constexpr const char* kLabelsNMakeup[11] = {"0", "+2", "+4", "+6", "+8", "+10", "+12", "+14", "+16", "+18", "+20"};
constexpr const char* kLabelsNLimit[17] = {"+4", "+4.5", "+5", "+5.5", "+6", "+6.5", "+7", "+7.5", "+8", "+8.5", "+9", "+9.5", "+10", "+10.5", "+11", "+11.5", "+12"};
constexpr const char* kLabelsOffOn[2] = {"OFF", "ON"};
struct N2254 {
	n2254::Engine e;
	void setSampleRate(float s) {
		e.setSampleRate(s > 1000.f ? s : 48000.f);
		reset();
	}
	void reset() { e.reset(); }
	int latency() const { return static_cast<int>(std::lround(e.latency())); }
	/// q: THRESH, RATIO, RECOVER, MAKEUP, LIMIT, LIMITER.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		n2254::Params p;
		p.threshold = pos(q[0], n2254::kThresholdSteps);
		p.ratio = pos(q[1], n2254::kRatios);
		p.compressRecovery = pos(q[2], n2254::kRecoveries);
		p.makeup = pos(q[3], n2254::kMakeupSteps);
		p.limitLevel = pos(q[4], n2254::kLimitSteps);
		p.limitRecovery = 1;
		p.limit = pos(q[5], 2) == 1;
		p.compress = true;
		p.in = true;
		n2254::Inputs in;
		in.audio[0] = l;
		in.audio[1] = mono ? l : r;
		in.second = !mono;
		n2254::Outputs o;
		e.process(p, in, o);
		l = o.audio[0];
		r = mono ? o.audio[0] : o.audio[1];
	}
};

}  // namespace insv2
