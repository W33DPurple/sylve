#pragma once
// (2026-11-17, lot SONS3, agent effets) SPECTRAL: the sound taken apart in
// frequencies (a short-time Fourier transform of 2048 points, a new frame
// every 512 samples, a phase vocoder) and put together again:
//   FREEZE   HOLD keeps the spectrum of the moment (its last 40 ms, or what
//            BLUR has smeared) and plays it on and on, each partial at its
//            own frequency, the phases of each partial kept together (a held
//            tone, not a loop); it comes in and goes over FADE (10 ms .. 4 s). LAYER lets
//            the sound that goes on come into the frozen one, slowly;
//   BLUR     each frequency's level smeared over time (up to several
//            seconds): the attacks melt into a pad;
//   SHIFT    the spectrum moved: in PITCH (+/-12 semitones, the harmonics
//            kept in their ratios) or in HZ (+/-1 kHz, inharmonic, metallic);
//   THIN     only the strongest frequencies kept (a spectral gate): glassy;
//   TILT     darker / brighter (+/-3 dB an octave around 1 kHz).
// With nothing engaged (FREEZE OFF, BLUR, SHIFT, THIN and TILT at zero) the
// sound passes as it came, on time; engaged, the spectral sound replaces it
// over 30 ms and comes 43 ms late (the frame's length at 48 kHz): a smear,
// not a beat. FREEZE is a switch: the MOD, an LFO, an envelope or a step lock
// hold it as the encoder does (a pad of the steps = a freeze on that step).
// Free of <rack.hpp>; nothing allocates in process() (all its buffers are
// its own arrays: made with it).
#include "Fft.hpp"
#include "MultiDrive.hpp"  // sons3Knee

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace sons3 {

enum SpecKnob { SK_FREEZE, SK_BLUR, SK_SHIFT, SK_THIN, SK_FADE, SK_TILT, SK_MODE, SK_LAYER, kSpecKnobs };
constexpr const char* kLabelsHold[2] = {"OFF", "HOLD"};
constexpr const char* kLabelsShiftMode[2] = {"PITCH", "HZ"};

struct Spectral {
	static constexpr int kN = 2048, kHop = 512, kBins = kN / 2 + 1;
	static constexpr float kTau = 6.2831853f;
	Fft fft;
	float win[kN];
	float inBuf[2][kN];
	float outAcc[2][kN];
	int pos = 0, hop = 0;
	Cpx z[kN];
	Cpx y[2][kBins];
	float lastPh[2][kBins], accPh[2][kBins], frzPh[2][kBins], shPh[2][kBins];
	float magSm[2][kBins], magAvg[2][kBins], magF[2][kBins], omF[2][kBins];  // (powers, smoothed: the energy kept)
	float magO[kBins], omO[kBins];
	float sr = 48000.f;
	float fz = 0.f;         // the freeze's share, 0..1 (moves each frame)
	float wet = 0.f;        // the spectral sound against the dry one (each sample)
	float wetStep = 1.f / 1440.f;
	bool held = false, engaged = false;
	uint32_t rng = 0x3C6EF372u;
	float q[kSpecKnobs] = {};  // the settings of the frame (read at the hop)

	Spectral() {
		fft.init(kN);
		for (int i = 0; i < kN; i++)
			win[i] = std::sqrt(0.5f - 0.5f * std::cos(kTau * static_cast<float>(i) / kN));
		reset();
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		wetStep = 1.f / (0.03f * sr);
		reset();
	}
	void reset() {
		std::memset(inBuf, 0, sizeof(inBuf));
		std::memset(outAcc, 0, sizeof(outAcc));
		std::memset(lastPh, 0, sizeof(lastPh));
		std::memset(accPh, 0, sizeof(accPh));
		std::memset(frzPh, 0, sizeof(frzPh));
		std::memset(shPh, 0, sizeof(shPh));
		std::memset(magSm, 0, sizeof(magSm));
		std::memset(magAvg, 0, sizeof(magAvg));
		std::memset(magF, 0, sizeof(magF));
		std::memset(omF, 0, sizeof(omF));
		pos = hop = 0;
		fz = 0.f;
		wet = 0.f;
		held = engaged = false;
	}
	static float wrap(float p) {
		p = std::fmod(p + 3.14159265f, kTau);
		if (p < 0.f)
			p += kTau;
		return p - 3.14159265f;
	}
	float jitter() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(static_cast<int32_t>(rng)) * (1.f / 2147483648.f);
	}
	static bool isEngaged(const float* k) {
		return k[SK_FREEZE] > 0.5f || k[SK_BLUR] > 0.005f || std::fabs(k[SK_SHIFT] - 0.5f) > 0.005f || k[SK_THIN] > 0.005f ||
		       std::fabs(k[SK_TILT] - 0.5f) > 0.005f;
	}

	void process(float& l, float& r, const float* k) {
		inBuf[0][pos] = l;
		inBuf[1][pos] = r;
		float sl = outAcc[0][pos], sr2 = outAcc[1][pos];
		outAcc[0][pos] = outAcc[1][pos] = 0.f;
		pos = pos + 1 >= kN ? 0 : pos + 1;
		if (++hop >= kHop) {
			hop = 0;
			for (int i = 0; i < kSpecKnobs; i++)
				q[i] = k[i];
			frame();
		}
		bool want = isEngaged(k) || fz > 0.f;
		wet = want ? std::min(1.f, wet + wetStep) : std::max(0.f, wet - wetStep);
		if (wet > 0.f) {
			l = sons3Knee(l + wet * (sl - l));
			r = sons3Knee(r + wet * (sr2 - r));
		}
	}

  private:
	void frame() {
		// The frame: the last kN samples (pos is the oldest), windowed, the two
		// sides in one transform (L real, R imaginary).
		for (int i = 0; i < kN; i++) {
			int j = pos + i >= kN ? pos + i - kN : pos + i;
			z[i].re = inBuf[0][j] * win[i];
			z[i].im = inBuf[1][j] * win[i];
		}
		fft.forward(z);
		for (int b = 0; b < kBins; b++) {
			const Cpx& a = z[b];
			const Cpx& c = z[(kN - b) & (kN - 1)];
			y[0][b].re = 0.5f * (a.re + c.re);
			y[0][b].im = 0.5f * (a.im - c.im);
			y[1][b].re = 0.5f * (a.im + c.im);
			y[1][b].im = -0.5f * (a.re - c.re);
		}
		bool wantHold = q[SK_FREEZE] > 0.5f;
		float blur = std::min(std::max(q[SK_BLUR], 0.f), 1.f);
		float bCoef = blur <= 0.f ? 0.f : 1.f - std::pow(10.f, -3.f * (1.f - std::pow(blur, 0.35f)) - 0.4f);  // up to ~0.996 a frame
		bCoef = std::min(bCoef, 0.997f);
		float beta = std::min(1.f, blur * 4.f);  // the smeared sound against the sound
		float fadeSec = 0.01f * std::pow(400.f, std::min(std::max(q[SK_FADE], 0.f), 1.f));
		float fstep = static_cast<float>(kHop) / (fadeSec * sr);
		float shift = 2.f * q[SK_SHIFT] - 1.f;
		bool pitchMode = q[SK_MODE] < 0.5f;
		bool shifting = std::fabs(shift) > 0.005f;
		float thin = std::min(std::max(q[SK_THIN], 0.f), 1.f);
		float tilt = 2.f * q[SK_TILT] - 1.f;
		float layer = std::min(std::max(q[SK_LAYER], 0.f), 1.f) * 0.08f;
		// (FIX2, re-analysis: FREEZE saved on, or set before playing, froze silence)
		// The freeze is taken on the first frame that has a sound in it.
		bool loud = false;
		if (wantHold && !held) {
			float e = 0.f;
			for (int i = 0; i < kN; i++)
				e += inBuf[0][i] * inBuf[0][i] + inBuf[1][i] * inBuf[1][i];
			loud = e > 2e-6f * kN;  // over -80 dBFS
		}
		bool capture = wantHold && !held && loud;
		held = wantHold && (held || loud);
		fz = held ? std::min(1.f, fz + fstep) : std::max(0.f, fz - fstep);
		const float expect = kTau * kHop / kN;
		for (int c = 0; c < 2; c++) {
			float maxMag = 0.f;
			for (int b = 0; b < kBins; b++) {
				Cpx X = y[c][b];
				float mag = std::sqrt(X.re * X.re + X.im * X.im);
				float ph = std::atan2(X.im, X.re);
				float om = expect * b + wrap(ph - lastPh[c][b] - expect * b);
				lastPh[c][b] = ph;
				float pw = mag * mag;
				magSm[c][b] = magSm[c][b] * bCoef + pw * (1.f - bCoef);
				magAvg[c][b] = magAvg[c][b] * 0.7f + pw * 0.3f;
				if (capture) {
					magF[c][b] = std::sqrt(blur > 0.3f ? magSm[c][b] : magAvg[c][b]);
					omF[c][b] = om;
					frzPh[c][b] = ph;
				}
				else if (held && layer > 0.f)
					magF[c][b] += layer * (mag - magF[c][b]);  // a convex mix: it cannot grow past the sound
				// The live part: the sound, or its smear on its own frequencies.
				Cpx L = X;
				if (beta > 0.f) {
					accPh[c][b] = wrap(accPh[c][b] + om);
					float m = std::sqrt(magSm[c][b]);
					L.re = X.re + beta * (m * std::cos(accPh[c][b]) - X.re);
					L.im = X.im + beta * (m * std::sin(accPh[c][b]) - X.im);
				}
				else
					accPh[c][b] = ph;
				float omLive = om;
				if (fz > 0.f) {
					frzPh[c][b] = wrap(frzPh[c][b] + omF[c][b]);
					float m = magF[c][b];
					L.re += fz * (m * std::cos(frzPh[c][b]) - L.re);
					L.im += fz * (m * std::sin(frzPh[c][b]) - L.im);
					omLive += fz * (omF[c][b] - omLive);
				}
				y[c][b] = L;
				magO[b] = std::sqrt(L.re * L.re + L.im * L.im);
				omO[b] = omLive;
				maxMag = std::max(maxMag, magO[b]);
			}
			// The freeze just taken: the bins around each peak turn at the
			// peak's frequency (their phases locked to it: the partial stays whole).
			if (capture) {
				for (int b = 0; b < kBins; b++) {
					int p = b;
					for (int step = 0; step < 8; step++) {
						int best = p;
						for (int d = -2; d <= 2; d++) {
							int k2 = p + d;
							if (k2 >= 0 && k2 < kBins && magF[c][k2] > magF[c][best])
								best = k2;
						}
						if (best == p)
							break;
						p = best;
					}
					omO[b] = omF[c][p];
				}
				for (int b = 0; b < kBins; b++)
					omF[c][b] = omO[b];
			}
			// THIN: only the strongest kept, the energy given back (+12 dB at most).
			if (thin > 0.005f && maxMag > 0.f) {
				float thr = maxMag * std::pow(10.f, -(1.f - thin) * 3.f);
				double eIn = 0.0, eOut = 0.0;
				for (int b = 0; b < kBins; b++) {
					float m = magO[b];
					float u = m / thr;
					float g = u >= 1.f ? 1.f : u * u * u;
					eIn += static_cast<double>(m) * m;
					magO[b] = m * g;
					eOut += static_cast<double>(magO[b]) * magO[b];
					y[c][b].re *= g;
					y[c][b].im *= g;
				}
				float back = eOut > 0.0 ? static_cast<float>(std::sqrt(eIn / eOut)) : 1.f;
				back = std::min(back, 4.f);
				for (int b = 0; b < kBins; b++) {
					magO[b] *= back;
					y[c][b].re *= back;
					y[c][b].im *= back;
				}
			}
			// SHIFT: each bin takes its level from where the shift brings it.
			if (shifting) {
				float ratio = std::exp2(shift);  // +/-12 semitones
				float dBins = shift * 1000.f / (sr / kN);
				for (int b = 0; b < kBins; b++) {
					float src = pitchMode ? b / ratio : b - dBins;
					float m = 0.f, o = 0.f;
					if (src >= 0.f && src < kBins - 1) {
						int i0 = static_cast<int>(src);
						float f = src - i0;
						m = magO[i0] + f * (magO[i0 + 1] - magO[i0]);
						o = omO[i0] + f * (omO[i0 + 1] - omO[i0]);
						o = pitchMode ? o * ratio : o + dBins * expect;
					}
					shPh[c][b] = wrap(shPh[c][b] + o);
					y[c][b].re = m * std::cos(shPh[c][b]);
					y[c][b].im = m * std::sin(shPh[c][b]);
				}
			}
			// TILT: +/-3 dB an octave around 1 kHz (+/-12 dB at most).
			if (std::fabs(tilt) > 0.005f) {
				float b1k = 1000.f * kN / sr;
				for (int b = 1; b < kBins; b++) {
					float g = std::pow(static_cast<float>(b) / b1k, 0.5f * tilt);
					g = std::min(std::max(g, 0.25f), 4.f);
					y[c][b].re *= g;
					y[c][b].im *= g;
				}
			}
			y[c][0].im = 0.f;
			y[c][kBins - 1].im = 0.f;
		}
		// Together again: L + i R, its other half the mirror, back in time.
		for (int b = 0; b < kBins; b++) {
			z[b].re = y[0][b].re - y[1][b].im;
			z[b].im = y[0][b].im + y[1][b].re;
		}
		for (int b = kBins; b < kN; b++) {
			const Cpx& a = y[0][kN - b];
			const Cpx& c = y[1][kN - b];
			z[b].re = a.re + c.im;   // conj(a) + i conj(c)
			z[b].im = -a.im + c.re;
		}
		fft.inverse(z);
		const float sc = 0.5f / kN;  // the inverse's n, the windows' overlap (2)
		for (int i = 0; i < kN; i++) {
			int j = pos + i >= kN ? pos + i - kN : pos + i;
			outAcc[0][j] += z[i].re * win[i] * sc;
			outAcc[1][j] += z[i].im * win[i] * sc;
		}
	}
};

}  // namespace sons3
