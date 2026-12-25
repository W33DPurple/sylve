#pragma once
// (2026-11-05, son) The shared half-band of the machines: twice the rate up
// and back down around a stage that bends (a filter that saturates, a
// resonance), in place of straight lines between the samples.
//
// A polyphase IIR half-band (two chains of first-order all-passes, the
// structure of Laurent de Soras' HIIR), so it costs a few multiplications a
// sample and delays by a couple of samples only (a voice of a polysynth can
// afford one). Its coefficients come from the elliptic design of HIIR
// (compute_coefs_spec_order_tbw), computed once offline:
//   - Hb8: 8 coefficients, transition 0.04 of the high rate: flat to 0.46 of
//     the low rate (22 kHz at 48 kHz), 99 dB down from 0.54 of it;
//   - Hb4: 4 coefficients, transition 0.1: for the second octave of a 4x
//     (the band left to it is wide), 70 dB down.
// Self-contained (no other header of the plugin): the engines of the
// replicas (src/machines/<name>/) can use it as they are.
#include <cmath>

namespace halfband {

struct Hb8 {
	static constexpr int N = 8;
	static constexpr float c[N] = {0.040633461f, 0.15050513f, 0.30075706f, 0.46077450f,
	                               0.60952431f, 0.73850384f, 0.84922381f, 0.94974278f};
};
struct Hb4 {
	static constexpr int N = 4;
	static constexpr float c[N] = {0.079866426f, 0.28382934f, 0.54532365f, 0.83441189f};
};

/// One chain of all-passes (c + z^-1) / (1 + c z^-1) at the low rate: the
/// coefficients of index `first`, first + 2, ...
template <class D, int first>
struct Chain {
	static constexpr int K = D::N / 2;
	float x1[K] = {}, y1[K] = {};
	void reset() {
		for (int k = 0; k < K; k++)
			x1[k] = y1[k] = 0.f;
	}
	float run(float x) {
		for (int k = 0; k < K; k++) {
			float y = D::c[first + 2 * k] * (x - y1[k]) + x1[k];
			x1[k] = x;
			y1[k] = y;
			x = y;
		}
		return x;
	}
};

/// One sample in, two out at twice the rate (the earlier first).
template <class D = Hb8>
struct Up2 {
	Chain<D, 0> a;
	Chain<D, 1> b;
	void reset() {
		a.reset();
		b.reset();
	}
	void process(float x, float& first, float& second) {
		first = a.run(x);
		second = b.run(x);
	}
};

/// Two samples in at twice the rate (the earlier first), one out.
template <class D = Hb8>
struct Down2 {
	Chain<D, 0> a;
	Chain<D, 1> b;
	void reset() {
		a.reset();
		b.reset();
	}
	float process(float first, float second) { return 0.5f * (a.run(second) + b.run(first)); }
};

/// 1x, 2x or 4x up and down around a stage: up() fills `factor` samples,
/// down() takes them back. The first octave is the steep one (Hb8), the
/// second has room (Hb4).
/// (corr2 console, A17, U19) 4x: the second octave runs ONE half-band over the
/// 2x samples in the order of time (a, then b); before, one filter took every
/// first and another every second sample of the 2x stream (the order of time
/// lost: images of the 2x rate left in, LESLIE TOP -53.8 dB).
struct Oversampler {
	int factor = 2;
	Up2<Hb8> up1;
	Up2<Hb4> up2a;
	Down2<Hb4> down2a;
	Down2<Hb8> down1;

	void setFactor(int f) {
		factor = f >= 4 ? 4 : (f >= 2 ? 2 : 1);
		reset();
	}
	void reset() {
		up1.reset();
		up2a.reset();
		down1.reset();
		down2a.reset();
	}
	void up(float x, float* out) {
		if (factor == 1) {
			out[0] = x;
			return;
		}
		float a, b;
		up1.process(x, a, b);
		if (factor == 2) {
			out[0] = a;
			out[1] = b;
			return;
		}
		up2a.process(a, out[0], out[1]);
		up2a.process(b, out[2], out[3]);
	}
	float down(const float* in) {
		if (factor == 1)
			return in[0];
		if (factor == 2)
			return down1.process(in[0], in[1]);
		float a = down2a.process(in[0], in[1]);
		float b = down2a.process(in[2], in[3]);
		return down1.process(a, b);
	}
};

}  // namespace halfband
