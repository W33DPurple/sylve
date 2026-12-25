#pragma once
// RACINE and SPORE (2026-12-24, lot 2412 moteurs): SYRINX, the Synton Syrinx
// (Holland, 1983). Two VCOs, a ring modulator, a noise, and what makes it: a
// 24 dB low-pass and TWO resonant band-passes (the "peaks", 12 dB each), wired
// four ways. A whole voice: its filters are its own.
// Pure C++17, nothing allocated.
//
// Source [E] (ref/moteurs/syrinx/SOURCES.md): Electronics & Music Maker, June
// 1983, the review (muzines.co.uk). What it gives and is kept here:
//   - VCO waves triangle, sawtooth, square, pulse; hard sync with the sawtooth or
//     the pulse; VCO 2 up to a minor seventh away;
//   - the ring modulator fed by both VCOs; white noise; five levels;
//   - low-pass 24 dB/oct; two peak filters 12 dB/oct; a resonance for each kind;
//   - ADSR 1 on the low-pass and on both peaks, the keyboard on both (0 to 200 %);
//   - the switch: A all through the peaks then the low-pass; B all through both,
//     side by side; C the VCOs through the low-pass only, ring and noise through
//     peaks then low-pass; D the VCOs through the low-pass, ring and noise
//     through the peaks alone.
// (est.): every range in hertz and in Q, the levels of the paths, that the two
// peaks stand side by side. No schematic was found.
#include "../../core/MoteurParts.hpp"
#include "RareBodies.hpp"

namespace racine {

struct SyrinxSource {
	rare::BlepOsc v1, v2;
	rare::Noise noise;
	float sr = 48000.f;
	float aux = 0.f;  // ring or noise, on its own way to the filters
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		v1.reset();
		v2.reset();
		aux = 0.f;
		noise.s = 0x1234567u;
	}
	void start(bool fixed) {
		if (fixed) {
			v1.t = 0.f;
			v2.t = 0.f;
			noise.s = 0x1234567u;
		}
	}
	/// The VCOs in volts; `aux` = the ring (`rn` > 0) or the noise (`rn` < 0).
	/// `wave` TRI SAW SQUARE PULSE, SYN SAW, SYN PLS; `detune` 0..1 = 0 to 10 semitones, fine at first.
	float process(float hz, float vco2, int wave, float detune, float rn) {
		const bool sync = wave >= 4;
		const int w = wave == 4 ? 1 : wave == 5 ? 3 : wave;
		const float wS = w == 1 ? 1.f : 0.f, wT = w == 0 ? 1.2f : 0.f, wP = w == 2 ? 0.8f : w == 3 ? 0.9f : 0.f;
		const float width = w == 3 ? 0.18f : 0.5f;
		// free: a few cents, then intervals to the minor seventh; synced: up to two octaves over the master (est.)
		const float semis = sync ? 24.f * detune : 10.f * detune * detune * detune;
		const float a = v1.process(hz / sr, wS, wT, wP, width);
		const float b = v2.process(hz * core::mot::exp2(semis / 12.f) / sr, wS, wT, wP, width, sync && v1.wrapped, v1.wrapX);
		if (rn > 0.f)
			aux = 6.f * rn * a * b;
		else
			aux = rn < 0.f ? -3.5f * rn * noise.next() : 0.f;
		return 3.6f * (a + vco2 * b);
	}
};

struct SyrinxFilter {
	core::mot::Lp4 lp;
	core::mot::Svf p1, p2;
	float sr = 48000.f;
	// the wiring as gains, moved in 4 ms: VCOs > peaks, aux > peaks, VCOs > low-pass, aux > low-pass, peaks > low-pass, peaks > out
	float w[6] = {1.f, 1.f, 0.f, 0.f, 1.f, 0.f};
	float glide = 0.005f;
	bool primed = false;
	void setSampleRate(float rate) {
		sr = rate;
		glide = 1.f - std::exp(-1.f / (0.004f * rate));
	}
	void reset() {
		lp.reset();
		p1.reset();
		p2.reset();
		primed = false;
	}
	/// `peakHz` the middle of the two peaks, `gap` 0..1 = 0 to 3 octaves between them.
	float process(float vco, float aux, float lpHz, float reso, float peakHz, float gap, float peakQ, int wire) {
		static constexpr float kWire[4][6] = {
		    {1.f, 1.f, 0.f, 0.f, 1.8f, 0.f},     // A series, lifted (est.): the peaks take most of the sound
		    {1.f, 1.f, 0.8f, 0.8f, 0.f, 0.7f},   // B parallel
		    {0.f, 1.f, 1.f, 0.f, 1.f, 0.f},      // C the ring and the noise through the peaks, all through the low-pass
		    {0.f, 1.f, 1.f, 0.f, 0.f, 1.f},      // D two ways that never meet
		};
		const float* to = kWire[wire < 0 ? 0 : (wire > 3 ? 3 : wire)];
		for (int i = 0; i < 6; i++)
			w[i] = primed ? w[i] + glide * (to[i] - w[i]) : to[i];
		primed = true;
		const float q = 1.f + 17.f * peakQ * peakQ;  // (est.) Q 1 to 18
		const float k = 1.f / q, half = core::mot::exp2(1.5f * gap);
		const float in = w[0] * vco + w[1] * aux;
		p1.step(in, core::mot::warp(peakHz / half, sr), k);
		p2.step(in, core::mot::warp(peakHz * half, sr), k);
		p1.bound(14.f);
		p2.bound(14.f);
		// each peak at its own height (k x band = 1 at its top), lifted as it narrows
		const float pk = (p1.bp + p2.bp) * k * (1.f + 0.75f * std::sqrt(q));
		const float x = w[2] * vco + w[3] * aux + w[4] * pk;
		reso = core::mot::clamp(reso, 0.f, 1.f);
		const float y = lp.step(x, core::mot::warp(lpHz, sr), 4.1f * reso, 11.f) * (1.f + 0.9f * reso);
		const float o = y + w[5] * pk;
		if (!std::isfinite(o)) {
			reset();
			return 0.f;
		}
		return o;
	}
};

}  // namespace racine
