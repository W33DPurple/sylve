// COLOR: the filter network every repeat goes through. Free of <rack.hpp>.
//
// What is documented:
//   - "COLOR controls a network of morphing filters which give the Mimeophon a
//     wide variety of feedback characteristics. It's loosely based on the
//     classic delays I analyzed, so in certain ranges the network gets a
//     deeper slope, in other ranges it becomes more resonant." [Erbe]; the
//     delays he names are the Roland Space Echo, the Echoplex, the Deltalab
//     Effectron, the Gibson/Telray oil can and pedals by Moog and Malekko.
//   - From left to right it goes "from the darkest oil-can echo, to a warm
//     BBD, to mid-range crunch BBD, to tape echo, to a crispy clean delay, to a
//     thin sizzling early digital delay line" [Manual p.12].
//   - "Unity" is at about 3:00, "where Repeats will be closest to uncolored"
//     [Manual p.7]; the filter is in the feedback path, so its effect adds up
//     at each repeat ("Color modulation is cumulative" [Manual p.16]).
// What is estimated (est.): every number below. The six characters are set
// at six points of the travel (0, 9:00, 11:00, 1:00, 3:00, full right) with
// the cut-offs, resonances, slopes and drives we chose to suggest each kind
// of machine, and the knob morphs between them.
#pragma once
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846  // not in strict C++17 on MinGW
#endif

namespace mimeo {

/** A two-pole state-variable filter, trapezoidal (Zavalishin, "The Art of VA
Filter Design", ch. 4): stable under fast modulation. */
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float g = 0.f, k = 1.4142f, a1 = 0.f, a2 = 0.f, a3 = 0.f;

	void set(float fc, float q, float fs) {
		fc = std::min(fc, 0.47f * fs);
		g = std::tan(float(M_PI) * fc / fs);
		k = 1.f / q;
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}

	/** Returns the low pass; `hp` gets the high pass. */
	float process(float x, float& hp) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		hp = x - k * v1 - v2;
		return v2;
	}

	void reset() {
		ic1 = ic2 = 0.f;
	}
};

/** The settings of the network at one point of the COLOR travel. */
struct ColorPoint {
	float pos;
	float lpHz, lpQ;  // low pass: cut-off and resonance of its first stage
	float lpOn;       // 1: the low pass is in; 0: bypassed (clean and digital)
	float slope;      // 0: 12 dB/octave; 1: 24 dB/octave (a second stage)
	float hpHz;       // the 12 dB/octave high pass in front
	float drive;      // 0: clean; 1: a soft saturation of the repeats
	float shelfDb;    // a high shelf above 3.5 kHz (the "sizzle")
};

// (est.) all of it; see the header.
static const ColorPoint kColorPoints[] = {
	// pos   lpHz    lpQ   lpOn slope hpHz  drive shelf
	{0.00f, 650.f, 0.60f, 1.f, 1.0f, 170.f, 0.35f, 0.f},   // oil can: dark, deep slope
	{0.20f, 2100.f, 0.75f, 1.f, 1.0f, 90.f, 0.40f, 0.f},   // warm BBD
	{0.40f, 3400.f, 1.80f, 1.f, 0.0f, 320.f, 1.00f, 0.f},  // mid-range crunch BBD: resonant, driven
	{0.60f, 6500.f, 0.85f, 1.f, 0.0f, 55.f, 0.45f, 0.f},   // tape
	{0.75f, 16000.f, 0.71f, 0.f, 0.0f, 18.f, 0.00f, 0.f},  // clean ("unity" at 3:00)
	{1.00f, 16000.f, 0.71f, 0.f, 0.0f, 420.f, 0.00f, 2.5f}, // thin, sizzling early digital
};
constexpr int kColorPointCount = sizeof(kColorPoints) / sizeof(kColorPoints[0]);

inline ColorPoint colorAt(float c) {
	c = std::max(0.f, std::min(1.f, c));
	int i = 0;
	while (i < kColorPointCount - 2 && c > kColorPoints[i + 1].pos)
		i++;
	const ColorPoint& a = kColorPoints[i];
	const ColorPoint& b = kColorPoints[i + 1];
	float t = (c - a.pos) / (b.pos - a.pos);
	t = std::max(0.f, std::min(1.f, t));
	auto lin = [t](float x, float y) { return x + (y - x) * t; };
	auto lg = [t](float x, float y) { return x * std::pow(y / x, t); };
	ColorPoint p;
	p.pos = c;
	p.lpHz = lg(a.lpHz, b.lpHz);
	p.lpQ = lin(a.lpQ, b.lpQ);
	p.lpOn = lin(a.lpOn, b.lpOn);
	p.slope = lin(a.slope, b.slope);
	p.hpHz = lg(a.hpHz, b.hpHz);
	p.drive = lin(a.drive, b.drive);
	p.shelfDb = lin(a.shelfDb, b.shelfDb);
	return p;
}

/** One channel of the network. */
struct ColorFilter {
	Svf hp, lp1, lp2;
	float shelfLp = 0.f, shelfA = 0.f, shelfGain = 1.f;
	float lpOn = 0.f, slope = 0.f, drive = 0.f;
	float quant = 0.f;  // 0: none; else 2^(bits-1), the word of the "early digital" end

	void set(float color, float fs) {
		ColorPoint p = colorAt(color);
		hp.set(p.hpHz, 0.7071f, fs);
		lp1.set(p.lpHz, p.lpQ, fs);
		lp2.set(p.lpHz, 0.7071f, fs);
		lpOn = p.lpOn;
		slope = p.slope;
		drive = p.drive;
		shelfGain = std::pow(10.f, p.shelfDb / 20.f);
		shelfA = 1.f - std::exp(-2.f * float(M_PI) * 3500.f / fs);
		// (est.) the last stretch of the travel also shortens the word: from
		// 16 bits at 0.85 to 11 bits fully right, the grain of an early
		// digital line. Silence stays silent (0 quantizes to 0).
		quant = color > 0.85f ? std::pow(2.f, 15.f - (color - 0.85f) / 0.15f * 5.f) : 0.f;
	}

	float process(float x) {
		float h, unused;
		float y = x;
		hp.process(y, h);
		y = h;
		if (lpOn > 0.001f) {
			float l1 = lp1.process(y, unused);
			float l = l1;
			if (slope > 0.001f)
				l = l1 + slope * (lp2.process(l1, unused) - l1);
			y = y + lpOn * (l - y);
		}
		if (drive > 0.001f) {
			// A soft saturation whose small-signal gain is 1.
			float s = std::tanh(1.5f * y) / 1.5f;
			y = y + drive * (s - y);
		}
		if (shelfGain != 1.f) {
			shelfLp += shelfA * (y - shelfLp);
			y = shelfLp + shelfGain * (y - shelfLp);
		}
		if (quant > 0.f)
			y = std::round(y * quant) / quant;
		return y;
	}

	void reset() {
		hp.reset();
		lp1.reset();
		lp2.reset();
		shelfLp = 0.f;
	}
};

}  // namespace mimeo
