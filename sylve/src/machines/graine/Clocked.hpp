#pragma once
// GRAINE, VOICE CMI and LM-1: a voice of its own converter, before the mix.
// The Fairlight CMI IIx: one card a voice, 8 bits straight, its own filter; the
// Linn LM-1 / LinnDrum: 8 bits companded (core/MuLaw.hpp). In both the memory
// is read at a clock that IS the pitch: no interpolation, each sample is held
// until the next one. Pure C++17, no Rack header (tests/moteurs/clocked.cpp;
// ref/moteurs/fairlight_cmi/SOURCES.md, ref/moteurs/linndrum/SOURCES.md).
// (hiphop) VOICE SP1200: 12 bits, a memory filled at 26.04 kHz and read by a
// clock that never moves: the pitch skips the stored samples or says them
// again (drop-sample), nothing between them; then a filter an output
// (ref/moteurs/sp1200/SOURCES.md).
//
// Documented: 8 bits, a filter a voice (CMI); 24 to 32 kHz (CMI II), 28 kHz
// (LM-1); the pitch by the clock; companding (LM-1). (est.): the shape of the
// filter (4 poles, no resonance), how far it follows the key.
#include <cmath>
#include <cstdint>

#include "../../core/MuLaw.hpp"

namespace clocked {

/// C.RATE 0..1 -> Hz: 8 to 32 kHz (0.9 = 27.9 kHz).
inline float rateOf(float v) { return 8000.f * std::pow(4.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }
/// C.IN 0..1 -> gain into the 8 bits: -24 to +24 dB (middle: the file's peak = full scale).
inline float inOf(float v) { return std::pow(10.f, (v - 0.5f) * 2.4f); }
/// C.FILT 0..1 -> Hz: 200 Hz to 20 kHz (over 0.995: open).
inline float filterOf(float v) { return 200.f * std::pow(100.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }
constexpr float kSpClock = 26040.f;  // SP1200
/// SP1200, C.RATE: how many samples of the sound a second are stored: 26.04 kHz at most (less = the
/// record sampled too fast, then tuned down).
inline float spStored(float v) { return std::fmin(kSpClock, rateOf(v)); }
/// SP1200, C.TRACK: right = the fixed filter (outputs 3-6), left = it closes with the sound (1-2), `env` 1 -> 0.
inline float spClose(float v, float env) { return std::exp2(-5.46f * (1.f - (v < 0.f ? 0.f : (v > 1.f ? 1.f : v))) * (1.f - env)); }
inline float linear12(float x) { return std::floor((x < -1.f ? -1.f : (x > 1.f ? 1.f : x)) * 2047.f + 0.5f) * (1.f / 2047.f); }
inline float linear(float x) { return std::floor((x < -1.f ? -1.f : (x > 1.f ? 1.f : x)) * 127.f + 0.5f) * (1.f / 127.f); }

struct Voice {
	bool companded = false;
	bool sp = false;            // (hiphop) SP1200
	double spInc = 0.5, spPh = 0.0;
	bool spTick = false;
	float spAt = 1.f;
	float in = 1.f, out = 1.f;  // around the converter
	double grid = 1.0;          // frames of the file a stored sample takes
	// two heads (a loop's seam reads a second one)
	int64_t at[2] = {INT64_MIN, INT64_MIN};
	float held[2] = {};
	// the sound already made (kept pitch, grains): held at the clock
	double ph = 0.0, inc = 0.5;
	float now = 0.f, pre[2] = {}, preC = 1.f;
	// the filter
	bool open = true;
	float g = 0.f, a[2] = {}, b[2] = {}, s[4] = {};
	float fcAt = -1.f;

	void reset() {
		at[0] = at[1] = INT64_MIN;
		ph = spPh = 0.0;
		now = pre[0] = pre[1] = 0.f;
		s[0] = s[1] = s[2] = s[3] = 0.f;
		fcAt = -1.f;
	}
	/// `peak` = the file's, in the units of what is read (int16).
	void set(bool law, float drive, float peak, float clock, double fileRate, float sr) {
		companded = law;
		const float p = peak > 32.f ? peak : 32.f;
		in = drive / p;
		out = p / (drive > 1.f ? std::sqrt(drive) : drive);
		grid = fileRate / clock;
		spInc = kSpClock / sr;
		inc = clock / sr;
		preC = 1.f - std::exp(-6.2831853f * std::fmin(0.45f * clock, 0.45f * sr) / sr);
	}
	void filter(float hz, bool isOpen, float sr) {
		if (isOpen != open) {
			open = isOpen;
			s[0] = s[1] = s[2] = s[3] = 0.f;
		}
		hz = std::fmin(hz, 0.45f * sr);
		if (open || std::fabs(hz - fcAt) < 0.001f * hz)
			return;
		fcAt = hz;
		g = std::tan(3.14159265f * hz / sr);
		static const float k[2] = {1.84775907f, 0.76536686f};  // Butterworth, four poles
		for (int i = 0; i < 2; i++) {
			a[i] = 1.f / (1.f + g * (g + k[i]));
			b[i] = g * a[i];
		}
	}
	float convert(float x) const { return (sp ? linear12(x * in) : companded ? mulaw::code(x * in) : linear(x * in)) * out; }
	/// (hiphop) SP1200: at each tick of the fixed clock the stored sample under the
	/// head, held until the next tick (the step where it falls between two samples).
	template <class Read>
	float dropSample(const Read& read, double pos, int head) {
		if (head == 0) {
			spPh += spInc;
			spTick = spPh >= 1.0;
			if (spTick) {
				spPh -= std::floor(spPh);
				spAt = static_cast<float>(std::fmin(1.0, spPh / spInc));
			}
		}
		const bool begins = at[head] == INT64_MIN;
		if (!spTick && !begins)
			return held[head];
		const int64_t k = static_cast<int64_t>(std::floor(pos / grid + 1e-6));
		const float was = held[head];
		if (k != at[head]) {
			at[head] = k;
			held[head] = convert(read(static_cast<double>(k) * grid, grid));
		}
		return begins ? held[head] : was + (held[head] - was) * spAt;
	}
	/// The stretch of the file [pos, pos + step) as the clocked memory gives it:
	/// each stored sample held, their mean over the stretch. `read(frame, grid)` = mono.
	template <class Read>
	float sample(const Read& read, double pos, double step, int head) {
		const double lo = step < 0.0 ? pos + step : pos, hi = step < 0.0 ? pos : pos + step;
		const int64_t first = static_cast<int64_t>(std::floor(lo / grid));
		int64_t last = static_cast<int64_t>(std::floor(hi / grid));
		if (last > first + 15)
			last = first + 15;
		auto value = [&](int64_t k) {
			if (k != at[head]) {
				at[head] = k;
				held[head] = convert(read(static_cast<double>(k) * grid, grid));
			}
			return held[head];
		};
		if (first == last || hi - lo < 1e-9)
			return value(last);
		double sum = 0.0, w = 0.0;
		const int64_t n = last - first;
		for (int64_t j = 0; j <= n; j++) {  // in the order the head meets them: the last stays held
			const int64_t k = step < 0.0 ? last - j : first + j;
			const double from = std::fmax(lo, k * grid), to = std::fmin(hi, (k + 1) * grid);
			if (to <= from)
				continue;
			sum += value(k) * (to - from);
			w += to - from;
		}
		return w > 0.0 ? static_cast<float>(sum / w) : value(last);
	}
	/// A sound already made, held at the clock.
	float post(float x) {
		pre[0] += preC * (x - pre[0]);
		pre[1] += preC * (pre[0] - pre[1]);
		ph += inc;
		if (ph < 1.0)
			return now;
		ph -= std::floor(ph);
		const float was = now, t = static_cast<float>(std::fmin(1.0, ph / inc));
		now = convert(pre[1]);
		return was + (now - was) * t;
	}
	float filtered(float x) {
		if (open)
			return x;
		for (int i = 0; i < 2; i++) {
			const float v3 = x - s[2 * i + 1];
			const float v1 = a[i] * s[2 * i] + b[i] * v3;
			const float v2 = s[2 * i + 1] + g * v1;
			s[2 * i] = 2.f * v1 - s[2 * i];
			s[2 * i + 1] = 2.f * v2 - s[2 * i + 1];
			x = v2;
		}
		return x;
	}
};

}  // namespace clocked
