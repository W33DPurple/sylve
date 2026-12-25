// The API 550b four-band equaliser: four resonant sections, each with a
// stepped frequency switch and a stepped boost / cut switch, whose bandwidth
// narrows as the boost or the cut grows ("Proportional Q"); the lowest and the
// highest band can be turned into shelves. Nothing here knows about Rack.
//
// Documents (ref/):
//   [A]  API, "550b four band switchable equalizer", the two-page sheet of the
//        maker (API_550b_manual_barryrudolph.pdf): features p.1; p.2 the front
//        panel, the specifications (the 28 frequencies, +/-12 dB, "Low and
//        High bands are Peak/Shelf switchable", clipping level +30 dBu,
//        distortion 0.07 % max at +18 dBu) and the graph "Proportional Q
//        characteristics of the 550B filter, from 0 to +12 dB of boost";
//   [W]  the page of the maker, apiaudio.com/product/550b (web/apiaudio_550b
//        .txt), and its photograph of the front panel (photo_api550b_front
//        .jpg): the steps engraved, 2, 4, 6, 9 and 12 each way;
//   [S]  "Model 550A equalizer schematic", drawing 613-759
//        (API_550A_schematic_mstas.jpg, a small scan): the three-band parent
//        of the 550b;
//   [G]  groupdiy.com thread 26824 (web/groupdiy_api_550b_schematic_26824
//        .txt): "550B schematics are non existent", its output section is
//        that of the 550A.
//
// 1. What the documents settle. The frequencies and the steps ([A] p.2, [W]).
//    That the curves are reciprocal ([A] p.1: "reciprocal and repeatable
//    filtering ... enables the user to undo what has been done"): the cut is
//    the exact inverse of the boost. That there is no band-pass filter switch
//    on the 550b: it is a feature of the 550A ([S]: S2, "bandpass filter",
//    50 Hz to 15 kHz), absent from the panel and from the sheet of the 550b.
//
// 2. Proportional Q, from the circuit. In [S] each band has a boost / cut
//    switch of three decks. The first deck is a symmetrical chain of
//    resistors between the two sides of the amplifier, a stepped
//    potentiometer whose wiper feeds the resonant network of the band: boost
//    on one side, cut on the other, the same network for both, hence the
//    reciprocal curves. The two other decks carry two more chains (low band:
//    3920 + 1180 + 1780 + 2800 + 4320 ohms and 6650 + 2030 + 2800 + 4420 +
//    7310 ohms, as far as the scan can be read) wired so that the same
//    resistors come in for a boost and for the cut of the same size. If one
//    chain grows while the other shrinks, their product stays within 8 %
//    (3920 x 23210, 5100 x 15900, 6880 x 11480, 9680 x 8680, 14000 x 6650):
//    the centre frequency does not move, and their ratio goes over 12.5 to 1,
//    which for a network of two resistors and fixed capacitors is a Q that
//    changes by the square root of that, 3.5 to 1, between the smallest step
//    and the largest. So the bandwidth is not a side effect: the gain switch
//    carries a second pair of decks that retunes the damping of the
//    resonator at each step. The scan is too coarse to follow every wire, so
//    the network is not solved here component by component; the model is its
//    form: H = 1 + (A - 1) BP(s) for a boost of A, BP the band-pass of a
//    resonator of the Q of that step, and 1 / H for the cut.
//
// 3. The Q of each step, from the graph of the maker ([A] p.2, read with
//    build/graph550b.py). Its six curves (2 to 12 dB) share their skirts:
//    each one leaves the common skirt near its top. The 12 dB curve is that
//    of a second-order resonance of Q = 1.35 (fitted at 2, 6, 9.6 dB of its
//    skirts: 1.32 to 1.36). Curves of the form above share their skirts when
//    Q^2 goes as A^2 - 1, which gives Q = 0.27, 0.43, 0.60, 0.92 and 1.35 for
//    2, 4, 6, 9 and 12 dB: a range of 5 to 1, the same order as the 3.5 to 1
//    read on the decks of [S]. The widths read on the graph at half the peak
//    (in dB): 5.7, 4.1, 3.4, 2.7, 2.3 and 1.9 octaves for 2, 4, 6, 8, 10 and
//    12 dB; the model gives 4.3, 3.4, 2.9, 2.5, 2.3 and 2.0. The graph is a
//    small bitmap, good to a quarter of a dB: the law of the common skirts
//    is what it shows best, and it is the one kept. Q at 12 dB is from the
//    graph; the Q of the other steps follow from the law and are (est.) to
//    that extent; the 9 dB step is not on the graph.
//
// 4. What no document settles, all (est.):
//    - the shelves. [S] has a PEAK / SHELF switch on the capacitors of the
//      low and of the high band and nothing legible about what it leaves. A
//      resonator whose series capacitor is taken out is a single RC: the
//      shelf is first order, 1 + (A - 1) / (1 + s / w) for the lows, with
//      its corner on the engraved frequency. The sheet's "filter slope 12 dB
//      per octave" is not understood as the slope of the shelves;
//    - how the bands combine. The 550b has two 2520 amplifiers for four
//      bands ([W]); which bands share one is not documented. The four
//      sections are in series, each one alone as documented;
//    - the amplifiers and the output transformer. The sheet gives one
//      figure, "0.07 % max at +18 dBu", and the clipping level, +30 dBu:
//      99.8 V in the level convention of this plugin, eight times what Rack
//      carries. No curve of distortion against level or frequency was found,
//      so no saturation is added: the path is linear up to a hard stop at
//      the documented clipping level.
#pragma once
#include "Common.hpp"

namespace api550 {

using sfx::clampf;

static constexpr int kBands = 4;        // 0 low, 1 low-mid, 2 mid-high, 3 high
static constexpr int kFreqSteps = 7;
static constexpr int kGainSteps = 11;
static constexpr int kFlatStep = 5;     // the position of 0 dB

// [A] p.2, "Filter frequency centers".
static const float kFrequency[kBands][kFreqSteps] = {
	{30.f, 40.f, 50.f, 100.f, 200.f, 300.f, 400.f},
	{75.f, 150.f, 180.f, 240.f, 500.f, 700.f, 1000.f},
	{800.f, 1500.f, 3000.f, 5000.f, 8000.f, 10000.f, 12500.f},
	{2500.f, 5000.f, 7000.f, 10000.f, 12500.f, 15000.f, 20000.f},
};
// The engraving of the panel ([W], [A] p.2).
static const float kGainDb[kGainSteps] = {-12.f, -9.f, -6.f, -4.f, -2.f, 0.f, 2.f, 4.f, 6.f, 9.f, 12.f};

// Q of the resonance at 12 dB, read on the graph of [A] p.2, see 3.
static constexpr double kQ12 = 1.35;
// [A] p.2: "Clipping level: +30 dBu".
static constexpr float kClipDbu = 30.f;

inline double ratioOfDb(double db) {
	return std::pow(10.0, db / 20.0);
}

/** Q of the resonator for a boost or a cut of `db`: the curves of all the
steps share their skirts, see 3 at the head of the file. */
inline double qOfGain(double db) {
	double a = ratioOfDb(std::fabs(db)), top = ratioOfDb(12.0);
	return kQ12 * std::sqrt(std::max(a * a - 1.0, 1e-9) / (top * top - 1.0));
}

enum Shape { PEAK, LOW_SHELF, HIGH_SHELF };

/** Gain of one band, as a ratio, at `hz`: the circuit, not the simulation. */
inline double bandMagnitude(Shape shape, double centreHz, double db, double hz) {
	if (db == 0.0)
		return 1.0;
	double a = ratioOfDb(std::fabs(db)), x = hz / centreHz, boost;
	if (shape == PEAK) {
		double q = qOfGain(db), d = 1.0 - x * x, num = d * d + (a * x / q) * (a * x / q), den = d * d + (x / q) * (x / q);
		boost = std::sqrt(num / den);
	}
	else if (shape == LOW_SHELF)
		boost = std::sqrt((x * x + a * a) / (x * x + 1.0));
	else
		boost = std::sqrt((a * a * x * x + 1.0) / (x * x + 1.0));
	return db > 0.0 ? boost : 1.0 / boost;
}

struct Params {
	int freq[kBands] = {3, 3, 3, 3};                                        // 0..6, the lowest first
	int gain[kBands] = {kFlatStep, kFlatStep, kFlatStep, kFlatStep};        // 0..10, see kGainDb
	bool lowShelf = false;
	bool highShelf = false;
	bool in = true;
};

inline Shape shapeOf(const Params& p, int band) {
	if (band == 0 && p.lowShelf)
		return LOW_SHELF;
	if (band == kBands - 1 && p.highShelf)
		return HIGH_SHELF;
	return PEAK;
}

/** Response of the whole equaliser in dB at `hz`, IN pressed. */
inline double responseDb(const Params& p, double hz) {
	double g = 1.0;
	for (int b = 0; b < kBands; b++) {
		int freq = std::min(std::max(p.freq[b], 0), kFreqSteps - 1);
		int gain = std::min(std::max(p.gain[b], 0), kGainSteps - 1);
		g *= bandMagnitude(shapeOf(p, b), kFrequency[b][freq], kGainDb[gain], hz);
	}
	return 20.0 * std::log10(g);
}

/** One second-order section, y = (b0 + b1 z^-1 + b2 z^-2) / (1 + a1 z^-1 +
a2 z^-2) x. */
struct Coefs {
	double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
};

/** The section for a band. The poles are those of the circuit carried over
exactly (z = exp(s T)); the numerator is the one that gives the circuit's
gain at 0 Hz, at the centre and at half the sample rate (M. Vicanek, "Matched
second order digital filters", 2016). A bilinear transform would bring the
gain to 0 dB at half the sample rate and squeeze the top bells. Even so a
bell whose centre is close to half the sample rate leans (20 kHz at 44.1 kHz:
2.7 dB off on its lower skirt), so under 80 kHz the engine runs its sections
at twice the sample rate, where the worst case is 0.3 dB (tests). The cut is
the boost turned over: numerator and denominator change places. */
inline Coefs design(Shape shape, double centreHz, double db, double sampleRate) {
	Coefs c;
	if (db == 0.0)
		return c;
	const double pi = 3.14159265358979323846;
	double a = ratioOfDb(std::fabs(db));
	double w = 2.0 * pi * centreHz / sampleRate;      // radians per sample
	double x = pi / w;                                // half the sample rate over the centre
	double n0, n1, n2, d1, d2;
	if (shape == PEAK) {
		double q = qOfGain(db);
		double r = std::exp(-w / (2.0 * q));
		double k = 1.0 / (4.0 * q * q);
		d1 = k < 1.0 ? -2.0 * r * std::cos(w * std::sqrt(1.0 - k)) : -2.0 * r * std::cosh(w * std::sqrt(k - 1.0));
		d2 = r * r;
		double A0 = (1.0 + d1 + d2) * (1.0 + d1 + d2), A1 = (1.0 - d1 + d2) * (1.0 - d1 + d2), A2 = -4.0 * d2;
		double dd = 1.0 - x * x;
		double atNyquist = (dd * dd + (a * x / q) * (a * x / q)) / (dd * dd + (x / q) * (x / q));
		double p1 = std::sin(0.5 * w) * std::sin(0.5 * w), p0 = 1.0 - p1, p2 = 4.0 * p0 * p1;
		double B0 = A0, B1 = A1 * atNyquist;
		double B2 = (a * a * (A0 * p0 + A1 * p1 + A2 * p2) - B0 * p0 - B1 * p1) / p2;
		double W = 0.5 * (std::sqrt(B0) + std::sqrt(B1));
		n0 = 0.5 * (W + std::sqrt(std::max(W * W + B2, 0.0)));
		n1 = 0.5 * (std::sqrt(B0) - std::sqrt(B1));
		n2 = -B2 / (4.0 * n0);
	}
	else {
		d1 = -std::exp(-w);
		d2 = 0.0;
		double atZero = shape == LOW_SHELF ? a : 1.0;
		double atNyquist = shape == LOW_SHELF ? std::sqrt((x * x + a * a) / (x * x + 1.0)) : std::sqrt((a * a * x * x + 1.0) / (x * x + 1.0));
		double s0 = (1.0 + d1) * atZero, s1 = (1.0 - d1) * atNyquist;
		n0 = 0.5 * (s0 + s1);
		n1 = 0.5 * (s0 - s1);
		n2 = 0.0;
	}
	if (db > 0.0) {
		c.b0 = n0;
		c.b1 = n1;
		c.b2 = n2;
		c.a1 = d1;
		c.a2 = d2;
	}
	else {
		c.b0 = 1.0 / n0;
		c.b1 = d1 / n0;
		c.b2 = d2 / n0;
		c.a1 = n1 / n0;
		c.a2 = n2 / n0;
	}
	return c;
}

/** Gain of a section, as a ratio, at `hz`: the simulation. */
inline double sectionMagnitude(const Coefs& c, double hz, double sampleRate) {
	const double pi = 3.14159265358979323846;
	double w = 2.0 * pi * hz / sampleRate;
	double cr = std::cos(w), ci = -std::sin(w), c2r = std::cos(2.0 * w), c2i = -std::sin(2.0 * w);
	double nr = c.b0 + c.b1 * cr + c.b2 * c2r, ni = c.b1 * ci + c.b2 * c2i;
	double dr = 1.0 + c.a1 * cr + c.a2 * c2r, di = c.a1 * ci + c.a2 * c2i;
	return std::sqrt((nr * nr + ni * ni) / (dr * dr + di * di));
}

struct Inputs {
	float audio[2] = {0.f, 0.f};
	bool second = false;           // a cable in the right input
};

struct Outputs {
	float audio[2] = {0.f, 0.f};
};

/** The rate the sections are worked out for: twice the sample rate under
80 kHz. */
inline double designRate(double sampleRate) {
	return sampleRate < 80000.0 ? 2.0 * sampleRate : sampleRate;
}

struct Engine {
	// Twice the sample rate and back: 127 taps, flat to 0.46 of the sample
	// rate (20 kHz at 44.1 kHz), 63 samples of delay. The dry signal of OUT
	// waits the same time, so that IN and OUT can be compared and cross-faded.
	typedef sfx::Halfband2x<16> Resampler;
	static constexpr int kDelay = 63;
	// A switch that moves does not click: the coefficients of its section
	// glide to their new values in kGlideSeconds. Every point between two
	// stable sections is a stable section (the region is convex).
	static constexpr float kGlideSeconds = 0.004f;
	// IN and OUT cross-fade ([A]: "silent IN/OUT switch").
	static constexpr float kFadeSeconds = 0.003f;

	struct Band {
		Coefs now, step, target;
		int remaining = 0;
		int freq = -1, gain = -1;
		Shape shape = PEAK;
		bool flat = true;
		double s1[2] = {0.0, 0.0}, s2[2] = {0.0, 0.0};
	};
	Band bands[kBands];
	Resampler resampler[2];
	float held[2][64] = {};
	int heldPos = 0;
	bool twice = true;
	float sampleRate = 48000.f;
	float clip = 100.f;
	float mix = 1.f, cMix = 1.f;
	int glide = 192;

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		twice = designRate(sampleRate) > sampleRate;
		glide = std::max(1, (int) (kGlideSeconds * designRate(sampleRate)));
		cMix = sfx::lagCoef(kFadeSeconds, 1.f / sampleRate);
		clip = sfx::voltsOfDbu(kClipDbu);
		for (Band& b : bands)
			b.freq = b.gain = -1;
		reset();
	}

	void reset() {
		for (Band& b : bands) {
			b.s1[0] = b.s1[1] = b.s2[0] = b.s2[1] = 0.0;
			// The next settings are taken at once, with no glide.
			b.freq = b.gain = -1;
		}
		for (Resampler& r : resampler)
			r.reset();
		for (int ch = 0; ch < 2; ch++)
			for (float& h : held[ch])
				h = 0.f;
		heldPos = 0;
		mix = -1.f;
	}

	/** Samples between the input and the output, IN or OUT. */
	int latency() const {
		return twice ? kDelay : 0;
	}

	/** Reads the switches of a band; works the section out again only when
	one has moved. */
	void update(int i, const Params& p) {
		Band& b = bands[i];
		int freq = std::min(std::max(p.freq[i], 0), kFreqSteps - 1);
		int gain = std::min(std::max(p.gain[i], 0), kGainSteps - 1);
		Shape shape = shapeOf(p, i);
		if (freq == b.freq && gain == b.gain && shape == b.shape)
			return;
		bool first = b.freq < 0;
		// The frequency switch of a band on 0 changes nothing that is heard.
		if (!first && gain == kFlatStep && b.flat) {
			b.freq = freq;
			b.shape = shape;
			return;
		}
		b.freq = freq;
		b.gain = gain;
		b.shape = shape;
		// The highest centres stay under half the sample rate.
		double rate = designRate(sampleRate);
		double centre = std::min((double) kFrequency[i][freq], 0.49 * rate);
		b.target = design(shape, centre, kGainDb[gain], rate);
		if (first) {
			b.now = b.target;
			b.remaining = 0;
		}
		else {
			b.remaining = glide;
			double k = 1.0 / glide;
			b.step.b0 = (b.target.b0 - b.now.b0) * k;
			b.step.b1 = (b.target.b1 - b.now.b1) * k;
			b.step.b2 = (b.target.b2 - b.now.b2) * k;
			b.step.a1 = (b.target.a1 - b.now.a1) * k;
			b.step.a2 = (b.target.a2 - b.now.a2) * k;
		}
		b.flat = gain == kFlatStep && b.remaining == 0;
	}

	/** The four sections on one sample of each channel, at the rate of the
	sections. */
	void sections(double* v, int channels) {
		for (int i = 0; i < kBands; i++) {
			Band& b = bands[i];
			if (b.remaining > 0) {
				b.now.b0 += b.step.b0;
				b.now.b1 += b.step.b1;
				b.now.b2 += b.step.b2;
				b.now.a1 += b.step.a1;
				b.now.a2 += b.step.a2;
				if (--b.remaining == 0) {
					b.now = b.target;
					b.flat = b.gain == kFlatStep;
				}
			}
			if (b.flat) {
				// A band on 0 is a wire; what its section held is let go.
				b.s1[0] = b.s1[1] = b.s2[0] = b.s2[1] = 0.0;
				continue;
			}
			const Coefs& c = b.now;
			for (int ch = 0; ch < channels; ch++) {
				double y = c.b0 * v[ch] + b.s1[ch];
				b.s1[ch] = c.b1 * v[ch] - c.a1 * y + b.s2[ch];
				b.s2[ch] = c.b2 * v[ch] - c.a2 * y;
				v[ch] = y;
			}
		}
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		float x[2];
		x[0] = sfx::sanitize(in.audio[0]);
		x[1] = in.second ? sfx::sanitize(in.audio[1]) : x[0];
		int channels = in.second ? 2 : 1;

		bool allFlat = true;
		for (int i = 0; i < kBands; i++) {
			update(i, p);
			allFlat = allFlat && bands[i].flat;
		}

		float wet[2], dry[2];
		if (twice) {
			float first[2], second[2];
			for (int ch = 0; ch < channels; ch++)
				resampler[ch].up(x[ch], first[ch], second[ch]);
			double v[2] = {first[0], first[1]};
			sections(v, channels);
			double u[2] = {second[0], second[1]};
			sections(u, channels);
			for (int ch = 0; ch < channels; ch++)
				wet[ch] = resampler[ch].down((float) v[ch], (float) u[ch]);
			// The dry signal, kDelay samples late.
			heldPos = (heldPos + 1) & 63;
			for (int ch = 0; ch < channels; ch++) {
				held[ch][heldPos] = x[ch];
				dry[ch] = held[ch][(heldPos - kDelay) & 63];
			}
		}
		else {
			double v[2] = {x[0], x[1]};
			sections(v, channels);
			for (int ch = 0; ch < channels; ch++) {
				wet[ch] = (float) v[ch];
				dry[ch] = x[ch];
			}
		}

		// With IN released, and also with every band on 0, the output is the
		// input itself (late by latency()): the equaliser at rest adds
		// nothing, not even the ripple of its resampling.
		float target = p.in && !allFlat ? 1.f : 0.f;
		if (mix < 0.f)
			mix = target;
		mix += cMix * (target - mix);
		if (std::fabs(target - mix) < 1e-5f)
			mix = target;
		for (int ch = 0; ch < channels; ch++) {
			// The amplifier stops at its clipping level; the wire of OUT
			// does not.
			float w = clampf(wet[ch], -clip, clip);
			out.audio[ch] = mix == 0.f ? dry[ch] : dry[ch] + mix * (w - dry[ch]);
		}
		if (channels == 1)
			out.audio[1] = out.audio[0];
	}
};

}  // namespace api550
