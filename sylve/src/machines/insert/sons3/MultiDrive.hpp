#pragma once
// (2026-11-17, lot SONS3, agent effets) MB DRIVE: a distortion in three bands.
// The sound is split at LO X (60-600 Hz) and HI X (1-8 kHz) by
// Linkwitz-Riley crossovers (24 dB an octave; the low band through the high
// crossover's all-pass, so that the three add up flat again); each band has
// its own TYPE (CLEAN, WARM: tape, TUBE: asymmetric, CRUNCH: diode, FUZZ: hard
// and asymmetric, FOLD: a sine folder, CRUSH: fewer bits) and its own DRIVE
// (0..36 dB, for CRUSH 16 bits down to 2); the shaping runs at twice the rate
// (the house's half-band, core/Halfband.hpp), in every band even CLEAN (the
// three keep the same delay). The low band is mono (the two sides summed)
// before anything: the bass stays in the middle and, CLEAN, untouched.
// GAIN COMPENSATION: each band's level after the shaper follows its level
// before it (power over a quarter second, -24..+12 dB), so DRIVE changes the
// colour, not the loudness; it holds while a band is silent (a tail is not
// lifted). What the three give stays under 12 V (rounded above 8 V).
// (corr console, A4) A band that shapes (not CLEAN) with its DRIVE over half: all
// three bands at four times the rate (they keep one delay), house/Os4.hpp; at
// half and under, the 2x of before to the bit.
// Free of <rack.hpp>; nothing allocates in process().
#include "../../../core/Halfband.hpp"
#include "../house/Os4.hpp"  // (corr console, A4)

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sons3 {

enum DriveType : uint8_t { DT_CLEAN, DT_WARM, DT_TUBE, DT_CRUNCH, DT_FUZZ, DT_FOLD, DT_CRUSH, kDriveTypes };
constexpr const char* kLabelsDriveType[kDriveTypes] = {"CLEAN", "WARM", "TUBE", "CRUNCH", "FUZZ", "FOLD", "CRUSH"};
enum MbKnob { MB_LOX, MB_HIX, MB_LOTYPE, MB_MIDTYPE, MB_HITYPE, MB_LODRV, MB_MIDDRV, MB_HIDRV, kMbKnobs };
inline float mbLoHz(float v) { return 60.f * std::pow(10.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }
inline float mbHiHz(float v) { return 1000.f * std::pow(8.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }

/// What the three effects of the lot give stays under 12 V: untouched under 8 V.
inline float sons3Knee(float y) {
	float a = std::fabs(y);
	if (a <= 8.f)
		return y;
	float k = 8.f + 4.f * std::tanh((a - 8.f) * 0.25f);
	return y < 0.f ? -k : k;
}

/// A biquad of the RBJ cookbook (transposed direct form II).
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f, z1 = 0.f, z2 = 0.f;
	enum Kind { LP, HP, AP };
	void set(int kind, float hz, float q, float sr) {
		float w = 2.f * 3.14159265f * std::min(std::max(hz, 5.f), 0.45f * sr) / sr;
		float c = std::cos(w), s = std::sin(w), al = s / (2.f * q);
		float a0 = 1.f + al;
		switch (kind) {
			case LP: b0 = (1.f - c) * 0.5f; b1 = 1.f - c; b2 = b0; break;
			case HP: b0 = (1.f + c) * 0.5f; b1 = -(1.f + c); b2 = b0; break;
			default: b0 = 1.f - al; b1 = -2.f * c; b2 = 1.f + al; break;
		}
		a1 = -2.f * c;
		a2 = 1.f - al;
		b0 /= a0;
		b1 /= a0;
		b2 /= a0;
		a1 /= a0;
		a2 /= a0;
	}
	void reset() { z1 = z2 = 0.f; }
	float process(float x) {
		float y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
};
/// Linkwitz-Riley, 24 dB an octave: two Butterworths in a row.
struct Lr4 {
	Biquad a, b;
	void set(int kind, float hz, float sr) {
		a.set(kind, hz, 0.70710678f, sr);
		b.set(kind, hz, 0.70710678f, sr);
	}
	void reset() {
		a.reset();
		b.reset();
	}
	float process(float x) { return b.process(a.process(x)); }
};

/// One band of one side: up twice, the shaper, down; the gain compensation.
struct MbBand {
	halfband::Up2<> up;
	halfband::Down2<> down;
	housefx::Os4 os4;  // (corr console, A4)
	float dc = 0.f, pin = 0.f, pout = 0.f, gain = 1.f;
	void reset() {
		up.reset();
		down.reset();
		os4.reset();
		dc = pin = pout = 0.f;
		gain = 1.f;
	}
	static float shape(int type, float x, float drive) {
		switch (type) {
			case DT_WARM: return std::tanh(x);
			case DT_TUBE: return x >= 0.f ? std::tanh(x) : std::tanh(0.6f * x) / 0.6f * 0.85f;
			case DT_CRUNCH: {
				float a = std::fabs(x);
				float y = a < 1.f ? a - a * a * a / 3.f : 2.f / 3.f;
				return 1.5f * (x < 0.f ? -y : y);
			}
			case DT_FUZZ: {
				float y = x + 0.25f;
				y = y > 0.8f ? 0.8f : (y < -0.55f ? -0.55f : y);
				return 1.6f * (y - 0.25f * (1.f - std::fabs(y)));
			}
			case DT_FOLD: return std::sin(x);
			case DT_CRUSH: {
				float bits = 16.f - 14.f * drive;
				float q = std::exp2(bits - 1.f);
				return std::round(std::tanh(x) * q) / q;
			}
			default: return x;
		}
	}
	/// `x` in volts; `g` the drive's gain; `aPow` the compensation's lag.
	float process(float x, int type, float drive, float g, float aPow, float aDc, const housefx::Os4Switch& sw) {
		float u = x * 0.2f;  // +/-5 V -> +/-1
		float gin = type == DT_CRUSH ? 1.f + 3.f * drive : (type == DT_CLEAN ? 1.f : g);
		float y2 = 0.f, y4 = 0.f;
		if (sw.run2()) {
			float s0, s1;
			up.process(u * gin, s0, s1);
			s0 = shape(type, s0, drive);
			s1 = shape(type, s1, drive);
			y2 = down.process(s0, s1);
		}
		if (sw.run4()) {  // (corr console, A4)
			float st[4];
			os4.up(u * gin, st);
			for (float& v : st)
				v = shape(type, v, drive);
			y4 = os4.down(st);
		}
		float y = sw.mix(y2, y4);
		// The asymmetric ones leave a DC: out (a pole at 10 Hz).
		dc += aDc * (y - dc);
		y -= dc;
		pin += aPow * (u * u - pin);
		pout += aPow * (y * y - pout);
		if (pin > 1e-7f) {
			float want = std::sqrt((pin + 1e-9f) / (pout + 1e-9f));
			want = want < 0.063f ? 0.063f : (want > 4.f ? 4.f : want);
			gain += aPow * 4.f * (want - gain);
		}
		return y * gain * 5.f;
	}
};

struct MultiDrive {
	float sr = 48000.f;
	Lr4 lpLo[2], hpLo[2], lpHi[2], hpHi[2];
	Biquad apLo;  // the low band (mono) through the high crossover's all-pass
	// (corr2 console, A7) the insert's dry side through the same crossover, each
	// side (the low band's all-pass per side): in phase with the bands.
	Biquad apDry[2];
	float apL = 0.f, apR = 0.f;
	MbBand low, mid[2], high[2];
	float loFor = -1.f, hiFor = -1.f, aPow = 0.f, aDc = 0.f;
	float kFor[kMbKnobs] = {-1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f};  // the settings the values below are for
	float lo = 200.f, hi = 2800.f, gl = 1.f, gm = 1.f, gh = 1.f;
	housefx::Os4Switch os4;  // (corr console, A4)

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		aPow = 1.f - std::exp(-1.f / (0.25f * sr));
		aDc = 1.f - std::exp(-6.2831853f * 10.f / sr);
		os4.setSampleRate(sr);
		loFor = hiFor = -1.f;
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			lpLo[c].reset();
			hpLo[c].reset();
			lpHi[c].reset();
			hpHi[c].reset();
			mid[c].reset();
			high[c].reset();
		}
		apLo.reset();
		apDry[0].reset();
		apDry[1].reset();
		low.reset();
		os4.reset();
	}
	static int typeOf(float v) {
		int i = static_cast<int>(std::lround(v));
		return i < 0 ? 0 : (i >= kDriveTypes ? kDriveTypes - 1 : i);
	}
	static float driveGain(float d) { return std::pow(10.f, 36.f * (d < 0.f ? 0.f : (d > 1.f ? 1.f : d)) / 20.f); }

	void process(float& l, float& r, const float* q, bool mono) {
		bool moved = false;
		for (int k = 0; k < kMbKnobs; k++)
			if (q[k] != kFor[k]) {
				kFor[k] = q[k];
				moved = true;
			}
		if (moved) {  // (the exponentials once a change, not each sample)
			lo = mbLoHz(q[MB_LOX]);
			hi = std::max(mbHiHz(q[MB_HIX]), 2.f * lo);
			gl = driveGain(q[MB_LODRV]);
			gm = driveGain(q[MB_MIDDRV]);
			gh = driveGain(q[MB_HIDRV]);
		}
		if (lo != loFor) {
			loFor = lo;
			for (int c = 0; c < 2; c++) {
				lpLo[c].set(Biquad::LP, lo, sr);
				hpLo[c].set(Biquad::HP, lo, sr);
			}
		}
		if (hi != hiFor) {
			hiFor = hi;
			for (int c = 0; c < 2; c++) {
				lpHi[c].set(Biquad::LP, hi, sr);
				hpHi[c].set(Biquad::HP, hi, sr);
			}
			apLo.set(Biquad::AP, hi, 0.70710678f, sr);
			apDry[0].set(Biquad::AP, hi, 0.70710678f, sr);
			apDry[1].set(Biquad::AP, hi, 0.70710678f, sr);
		}
		const int tl = typeOf(q[MB_LOTYPE]), tm = typeOf(q[MB_MIDTYPE]), th = typeOf(q[MB_HITYPE]);
		const float dl = q[MB_LODRV], dm = q[MB_MIDDRV], dh = q[MB_HIDRV];
		// (corr console, A4) the highest drive of a band that shapes
		float top = std::max(tl == DT_CLEAN ? 0.f : dl, std::max(tm == DT_CLEAN ? 0.f : dm, th == DT_CLEAN ? 0.f : dh));
		bool to4 = false;
		if (os4.update(top, to4))
			for (MbBand* b : {&low, &mid[0], &mid[1], &high[0], &high[1]}) {
				if (to4)
					b->os4.reset();
				else {
					b->up.reset();
					b->down.reset();
				}
			}
		float in[2] = {l, r}, bl[2], bm[2], bh[2];
		const int sides = mono ? 1 : 2;
		for (int c = 0; c < sides; c++) {
			bl[c] = lpLo[c].process(in[c]);
			float rest = hpLo[c].process(in[c]);
			bm[c] = lpHi[c].process(rest);
			bh[c] = hpHi[c].process(rest);
		}
		if (mono) {
			bl[1] = bl[0];
			bm[1] = bm[0];
			bh[1] = bh[0];
		}
		apL = apDry[0].process(bl[0]) + bm[0] + bh[0];  // (corr2 console, A7)
		apR = mono ? apL : apDry[1].process(bl[1]) + bm[1] + bh[1];
		// The bass in the middle, then its own shaper (CLEAN: as it is).
		float b = apLo.process(0.5f * (bl[0] + bl[1]));
		float yb = low.process(b, tl, dl, gl, aPow, aDc, os4);
		float out[2];
		for (int c = 0; c < sides; c++)
			out[c] = yb + mid[c].process(bm[c], tm, dm, gm, aPow, aDc, os4) + high[c].process(bh[c], th, dh, gh, aPow, aDc, os4);
		if (mono)
			out[1] = out[0];
		l = sons3Knee(out[0]);
		r = sons3Knee(out[1]);
	}
};

}  // namespace sons3
