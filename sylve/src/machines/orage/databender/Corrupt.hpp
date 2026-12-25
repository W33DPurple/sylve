// CORRUPT: "an interchangeable end-of-chain effect within Data Bender, and
// includes 5 audio degrading style effects. The knob controls a variable range
// for each control, and the button cycles between the 5 effects. Corrupt is
// off when the knob is fully CCW and/or when <=0V is present at the CV input."
// [Manual p.11]. It works on the buffer (the wet path), before the Mix.
//
// The five effects, as the manual describes them, and what is estimated:
//   0 DECIMATE (blue): "variable amounts of bit crushing and down sampling ...
//     a collection of fixed variations in random order, from subtle white
//     noise hiss to heavily distorted blown out speakers" [Manual p.11]. Twelve
//     variations here, graded by severity and placed on the knob in a fixed
//     shuffled order (est.: their number, their settings and their order).
//   1 DROPOUT (green): "random audio dropouts. There are less, but longer
//     dropouts on the left side of the knob, and more, but shorter dropouts on
//     the right" [Manual p.11]. Rates and lengths (est.).
//   2 DESTROY (gold): "The first half of the knob softly saturates, and the
//     second half introduces absolute devastation" [Manual p.11]. Soft
//     saturation then hard clipping at up to +45 dB of gain (est.).
//   3 DJ FILTER (purple): "a moderately resonant DJ-style filter ... No
//     filtering occurs when Corrupt is at 12 o'clock, low pass filters below
//     12 o'clock, and high pass filters above" [Manual p.11]. A 12 dB/oct state
//     variable filter, Q 1.4 (est.), cutoff laws (est.).
//   4 VINYL SIM (orange): "dust, pops, and subtle coloring are introduced. When
//     the knob is fully CW, Data Bender turns into a 100 year old turntable"
//     [Manual p.11]. Crackle, pops, surface hiss, a narrowing band and a
//     narrowing stereo image (est. all). The noises follow the level of the
//     buffer with a slow release (est.), so that a silent buffer stays silent.
// The order and the LED colours are those of [Manual p.11]; "Shift+Mode"
// limits the offer to the original three [Manual p.16].
#pragma once
#include "Common.hpp"

namespace databender {

enum CorruptType { DECIMATE, DROPOUT, DESTROY, DJ_FILTER, VINYL, kCorruptTypes };

struct Corrupt {
	float fs = 48000.f;
	Rng rng;
	// Decimate: the held sample of the down sampler
	float holdL = 0.f, holdR = 0.f, holdCount = 0.f;
	// Dropout: the gate and its ramp
	int dropLeft = 0;     // samples left in the current dropout
	float dropGain = 1.f;
	// DJ filter and vinyl colouring
	Svf djL, djR, vinLpL, vinLpR, vinHpL, vinHpR;
	float lastFcLp = -1.f, lastFcHp = -1.f, lastDj = -1.f;
	// Vinyl: the envelope of the buffer, the pops in progress
	float env = 0.f;
	float popAmp = 0.f, popDecay = 0.f, popSign = 1.f;
	float hissLp = 0.f;
	float decEnv = 0.f;

	struct DecimateVariation {
		float bits, hold, hiss, drive;
	};

	void setSampleRate(float sr) {
		fs = sr;
		lastFcLp = lastFcHp = lastDj = -1.f;
	}

	void reset() {
		holdL = holdR = holdCount = 0.f;
		dropLeft = 0;
		dropGain = 1.f;
		djL.reset();
		djR.reset();
		vinLpL.reset();
		vinLpR.reset();
		vinHpL.reset();
		vinHpR.reset();
		env = decEnv = popAmp = hissLp = 0.f;
	}

	/** The twelve variations of DECIMATE, from the mildest (0) to the
	harshest (11) (est.), and the place of each on the knob. */
	static constexpr int kDecimateVariations = 12;
	static DecimateVariation decimateVariation(int i) {
		float s = float(i) / float(kDecimateVariations - 1);
		DecimateVariation v;
		v.bits = 16.f - 13.f * s;              // 16 bits down to 3
		v.hold = 1.f + 31.f * s * s;           // down sampling by 1 to 32
		v.hiss = 0.003f + 0.045f * s;          // white noise, relative to the signal
		v.drive = 1.f + 9.f * s * s * s;       // the blown out speaker
		return v;
	}
	static int decimateSlot(float amount) {
		// "in random order" [Manual p.11]: a fixed shuffle (est.)
		static const int order[kDecimateVariations] = {0, 6, 2, 9, 4, 11, 1, 7, 3, 10, 5, 8};
		int k = int(amount * kDecimateVariations);
		if (k > kDecimateVariations - 1)
			k = kDecimateVariations - 1;
		if (k < 0)
			k = 0;
		return order[k];
	}

	/** One stereo sample of the wet path, in place (+/-1 = +/-5 V).
	`amount` <= 0 is off [Manual p.11]. */
	void process(float& l, float& r, int type, float amount) {
		// The envelope of the buffer: the noises of DECIMATE and VINYL follow it.
		float level = std::fmax(std::fabs(l), std::fabs(r));
		float att = onePoleCoef(200.f, fs), rel = onePoleCoef(1.f, fs);
		env += (level > env ? att : rel) * (level - env);
		if (amount <= 0.f) {
			dropGain = 1.f;
			dropLeft = 0;
			return;
		}
		amount = clamp01(amount);
		switch (type) {
			case DECIMATE: decimate(l, r, amount); break;
			case DROPOUT: dropout(l, r, amount); break;
			case DESTROY: destroy(l, r, amount); break;
			case DJ_FILTER: djFilter(l, r, amount); break;
			default: vinyl(l, r, amount); break;
		}
	}

	void decimate(float& l, float& r, float amount) {
		DecimateVariation v = decimateVariation(decimateSlot(amount));
		// Down sampling: hold a sample for `hold` samples (at 48 kHz; scaled
		// with the rate so that the alias is the same at any rate).
		float holdN = v.hold * fs / 48000.f;
		holdCount += 1.f;
		if (holdCount >= holdN) {
			holdCount -= holdN;
			if (holdCount >= holdN)
				holdCount = 0.f;
			holdL = l;
			holdR = r;
		}
		float q = std::pow(2.f, v.bits - 1.f);
		float x[2] = {holdL, holdR};
		float e = env;
		for (int c = 0; c < 2; c++) {
			float y = std::round(x[c] * q) / q;
			y += v.hiss * e * rng.bipolar();
			if (v.drive > 1.01f) {
				// a cone at its limit: driven, clipped, a little lopsided
				// scaled so that a half scale signal keeps about its level (est.)
				y = std::tanh(v.drive * y + 0.08f * (v.drive - 1.f) * y * y) * 0.5f / std::tanh(0.5f * v.drive);
				y = clampf(y, -1.f, 1.f);
			}
			x[c] = y;
		}
		l = x[0];
		r = x[1];
	}

	void dropout(float& l, float& r, float amount) {
		// Left: 0.5 dropouts a second of 300 ms; right: 20 a second of 10 ms
		// (est.). The same dropouts on both sides (est.).
		float rate = 0.5f * std::pow(40.f, amount);
		float length = 0.3f * std::pow(0.01f / 0.3f, amount);
		if (dropLeft > 0)
			dropLeft--;
		else if (rng.uniform() < rate / fs)
			dropLeft = int(length * fs * (0.5f + rng.uniform()));
		float target = dropLeft > 0 ? 0.f : 1.f;
		// 1 ms ramps (est.): a dropout of a digital link is abrupt, not a click
		dropGain += (target - dropGain) * onePoleCoef(160.f, fs);
		l *= dropGain;
		r *= dropGain;
	}

	static float destroyOne(float x, float amount) {
		if (amount < 0.5f) {
			// soft saturation, gain 1 to 5 (est.); "this gets loud" [Manual p.11]
			float g = 1.f + 8.f * amount;
			return std::tanh(g * x);
		}
		// hard clipping, +14 to +45 dB (est.)
		float g = 5.f * std::pow(35.f, (amount - 0.5f) / 0.5f);
		return clampf(g * x, -1.f, 1.f);
	}

	void destroy(float& l, float& r, float amount) {
		l = destroyOne(l, amount);
		r = destroyOne(r, amount);
	}

	void djFilter(float& l, float& r, float amount) {
		// Dead band at noon (est. +/-2 % of the travel)
		if (amount > 0.48f && amount < 0.52f)
			return;
		bool low = amount <= 0.48f;
		if (amount != lastDj) {
			lastDj = amount;
			float fc;
			if (low)
				fc = 20000.f * std::pow(40.f / 20000.f, (0.48f - amount) / 0.48f);  // 20 kHz down to 40 Hz (est.)
			else
				fc = 20.f * std::pow(10000.f / 20.f, (amount - 0.52f) / 0.48f);     // 20 Hz up to 10 kHz (est.)
			djL.set(fc, 1.4f, fs);
			djR.set(fc, 1.4f, fs);
		}
		float lp, hp;
		djL.process(l, lp, hp);
		l = low ? lp : hp;
		djR.process(r, lp, hp);
		r = low ? lp : hp;
	}

	void vinyl(float& l, float& r, float amount) {
		float a = amount;
		// The band narrows: 18 kHz -> 3 kHz, 20 Hz -> 250 Hz (est.)
		float fcLp = 18000.f * std::pow(3000.f / 18000.f, a);
		float fcHp = 20.f * std::pow(250.f / 20.f, a);
		if (fcLp != lastFcLp) {
			lastFcLp = fcLp;
			vinLpL.set(fcLp, 0.8f, fs);
			vinLpR.set(fcLp, 0.8f, fs);
		}
		if (fcHp != lastFcHp) {
			lastFcHp = fcHp;
			vinHpL.set(fcHp, 0.7f, fs);
			vinHpR.set(fcHp, 0.7f, fs);
		}
		// The image narrows towards a mono record (est.)
		float mono = clamp01((a - 0.5f) * 2.f);
		float m = 0.5f * (l + r);
		l += mono * (m - l);
		r += mono * (m - r);
		// Noises, following the buffer (est.)
		float e = std::fmin(env * 4.f, 1.f);
		float n = 0.f;
		// dust: short clicks, 2 to 300 a second
		float dustRate = 2.f + 300.f * a * a;
		if (rng.uniform() < dustRate / fs)
			n += (0.02f + 0.2f * a) * rng.bipolar();
		// pops: rarer, larger, with a short decay
		float popRate = 0.2f + 3.f * a;
		if (popAmp < 0.01f && rng.uniform() < popRate / fs) {
			popAmp = (0.15f + 0.45f * a) * (0.5f + 0.5f * rng.uniform());
			popSign = rng.uniform() < 0.5f ? -1.f : 1.f;
			popDecay = std::exp(-1.f / (fs * (0.0008f + 0.0025f * rng.uniform())));
		}
		n += popSign * popAmp;
		popAmp *= popDecay;
		// surface hiss, a little coloured
		hissLp += onePoleCoef(4000.f, fs) * (rng.bipolar() - hissLp);
		n += (0.004f + 0.05f * a) * hissLp;
		l += n * e;
		r += n * e;
		// colouring: the band, then a light saturation
		float lp, hp, dummy;
		vinLpL.process(l, lp, dummy);
		vinHpL.process(lp, dummy, hp);
		l = std::tanh((1.f + a) * hp) / (1.f + a);
		vinLpR.process(r, lp, dummy);
		vinHpR.process(lp, dummy, hp);
		r = std::tanh((1.f + a) * hp) / (1.f + a);
	}
};

}  // namespace databender
