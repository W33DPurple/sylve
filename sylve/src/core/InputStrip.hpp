#pragma once
// (2026-12-09, lot 0812H entree) What Push Core shows and sets of a channel
// that has a cable in (a guitar, a microphone through Rack's Audio module):
// its IN GAIN, the peak of what comes in, the clip light, and a tuner. Rack-free
// (tests/test_lot0812h_entree_input.cpp); core/PushCore.cpp does the Rack side.
//
// The gesture (Volume page, the channel chosen): Shift + Add Effect = the
// INPUT view of that channel, when a cable comes into it from outside the
// house (not a machine's outputs):
//   pads      rows 1-6: the tuner's bar (the centre two green = in tune,
//             one column left / right per 12.5 cents, yellow then red), row
//             8: the level that comes in (6 dB a pad, red at the top: CLIP);
//   encoder 1 IN GAIN, -inf .. +24 dB (0.5 dB a notch, Shift: 0.1 dB);
//   display   the note and its cents, the peak, CLIP for 1.5 s after a clip;
//   Shift + Add Effect again, Volume, Note, Device, Add Effect: back.
// The audio thread writes into the tuner's ring only while the view is open
// on that channel (nothing at rest); the pitch is found on the UI thread (a
// YIN over 43 ms of the signal at half the rate, ten times a second).
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace inputstrip {

// --- IN GAIN ------------------------------------------------------------------------------
constexpr float kGainMinDb = -60.f;  // under it: -inf (silence)
constexpr float kGainMaxDb = 24.f;
constexpr float kOffDb = -100.f;     // the value kept for -inf
/// One notch of encoder 1 (Shift: fine) from `db`.
inline float gainStep(float db, int delta, bool fine) {
	if (delta == 0)
		return db;
	if (db <= kGainMinDb - 0.5f) {  // from -inf, up to the bottom of the range
		if (delta < 0)
			return kOffDb;
		db = kGainMinDb;
		return db;
	}
	db += (fine ? 0.1f : 0.5f) * static_cast<float>(delta);
	if (db < kGainMinDb)
		return kOffDb;
	return db > kGainMaxDb ? kGainMaxDb : db;
}
inline float gainLinear(float db) { return db <= kGainMinDb - 0.5f ? 0.f : std::pow(10.f, db / 20.f); }
/// "+6.0dB", "-inf".
inline void gainText(char* out, size_t size, float db) {
	if (db <= kGainMinDb - 0.5f)
		std::snprintf(out, size, "-inf");
	else
		std::snprintf(out, size, "%+.1fdB", static_cast<double>(db));
}

// --- the level that comes in ---------------------------------------------------------------
constexpr float kFullScale = 10.f;     // volts of 0 dBFS (Rack's Audio module: +/-10 V)
constexpr float kClipVolts = 9.95f;    // at the interface's ceiling (or pushed there by IN GAIN)
constexpr float kClipHoldSeconds = 1.5f;
/// The peak in dBFS of `volts` (-99 for nothing).
inline float peakDb(float volts) { return volts > 1e-5f ? 20.f * std::log10(volts / kFullScale) : -99.f; }
/// "IN -12dB", "IN CLIP", "IN --".
inline void peakText(char* out, size_t size, float volts, bool clip) {
	if (clip)
		std::snprintf(out, size, "IN CLIP");
	else if (volts < 1e-4f)
		std::snprintf(out, size, "IN --");
	else
		std::snprintf(out, size, "IN %ddB", static_cast<int>(std::lround(peakDb(volts))));
}
/// The pads lit in a row of eight for a peak (6 dB a pad, -48 .. 0 dBFS).
inline int meterPads(float volts) {
	float db = peakDb(volts);
	if (db <= -48.f)
		return volts > 1e-4f ? 1 : 0;
	int n = static_cast<int>(std::ceil((db + 48.f) / 6.f));
	return n < 1 ? 1 : (n > 8 ? 8 : n);
}
/// The peak meter of one channel (audio thread): instant attack, about 20 dB a
/// second down; published every 64 samples.
struct Peak {
	float v = 0.f, fall = 0.9999f;
	int count = 0;
	void setSampleRate(float sr) { fall = std::pow(10.f, -20.f / 20.f / (sr > 1000.f ? sr : 48000.f)); }
	/// One sample (both sides); true when it is time to publish.
	bool feed(float a) {
		v = a > v ? a : v * fall;
		if (++count >= 64) {
			count = 0;
			return true;
		}
		return false;
	}
};

// --- the tuner ----------------------------------------------------------------------------
/// What the audio thread hands the tuner: the sound at half the rate, a short
/// low pass first (the harmonics of a string fool the pitch less).
struct Ring {
	static constexpr int kSize = 4096;  // a power of two
	float buf[kSize] = {};
	std::atomic<uint32_t> written{0};
	float lp = 0.f, half = 0.f;
	bool odd = false;
	/// Audio thread, one sample.
	void push(float x) {
		lp += 0.35f * (x - lp);
		if (!odd)
			half = lp;
		else {
			uint32_t w = written.load(std::memory_order_relaxed);
			buf[w & (kSize - 1)] = 0.5f * (half + lp);
			written.store(w + 1, std::memory_order_release);
		}
		odd = !odd;
	}
	/// UI thread: the last `n` samples, oldest first (a sample being written may be torn: a tuner does not mind).
	void last(float* out, int n) const {
		uint32_t w = written.load(std::memory_order_acquire);
		for (int i = 0; i < n; i++)
			out[i] = buf[(w - static_cast<uint32_t>(n) + static_cast<uint32_t>(i)) & (kSize - 1)];
	}
};

struct Pitch {
	bool ok = false;
	float hz = 0.f;
	float clarity = 0.f;  // 1 = a pure period
};
/// The pitch of x[0, n) at `rate` (YIN, de Cheveigne and Kawahara 2002: the
/// difference function, its cumulative mean, the first dip under 0.15, a
/// parabola through it). Nothing under -50 dBFS, nothing outside 40 .. 1400 Hz.
/// `work` holds n / 2 floats.
inline Pitch detect(const float* x, int n, float rate, float* work) {
	Pitch p;
	const int w = n / 2;
	double e = 0.0;
	for (int i = 0; i < n; i++)
		e += static_cast<double>(x[i]) * x[i];
	if (n < 64 || std::sqrt(e / n) < kFullScale * 0.00316f)  // -50 dBFS rms
		return p;
	int tauMin = static_cast<int>(rate / 1400.f), tauMax = static_cast<int>(rate / 40.f);
	if (tauMax >= w)
		tauMax = w - 1;
	if (tauMin < 2)
		tauMin = 2;
	if (tauMax <= tauMin + 2)
		return p;
	double run = 0.0;
	work[0] = 1.f;
	for (int tau = 1; tau <= tauMax; tau++) {
		double d = 0.0;
		for (int j = 0; j < w; j++) {
			double v = static_cast<double>(x[j]) - x[j + tau];
			d += v * v;
		}
		run += d;
		work[tau] = run > 0.0 ? static_cast<float>(d * tau / run) : 1.f;
	}
	int best = -1;
	for (int tau = tauMin; tau < tauMax; tau++)
		if (work[tau] < 0.15f) {
			while (tau + 1 < tauMax && work[tau + 1] < work[tau])
				tau++;
			best = tau;
			break;
		}
	if (best < 0) {  // no clear dip: the lowest, if it is clear enough
		float m = 1.f;
		for (int tau = tauMin; tau < tauMax; tau++)
			if (work[tau] < m) {
				m = work[tau];
				best = tau;
			}
		if (m > 0.35f)
			return p;
	}
	float a = work[best - 1], b = work[best], c = work[best + 1];
	float den = a - 2.f * b + c;
	float shift = std::fabs(den) > 1e-9f ? 0.5f * (a - c) / den : 0.f;
	if (shift > 1.f || shift < -1.f)
		shift = 0.f;
	p.hz = rate / (static_cast<float>(best) + shift);
	p.clarity = 1.f - b;
	p.ok = p.hz >= 40.f && p.hz <= 1400.f;
	return p;
}

/// The note nearest to `hz` (A4 = 440 Hz) and how far, in cents (-50 .. +50).
struct Note {
	int midi = 0;
	float cents = 0.f;
};
inline Note noteOf(float hz) {
	Note n;
	float m = 69.f + 12.f * std::log2(hz / 440.f);
	n.midi = static_cast<int>(std::lround(m));
	n.cents = 100.f * (m - static_cast<float>(n.midi));
	return n;
}
/// "E2", "C#4".
inline void noteName(char* out, size_t size, int midi) {
	static const char* const kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
	int k = ((midi % 12) + 12) % 12;
	std::snprintf(out, size, "%s%d", kNames[k], midi / 12 - 1);
}
constexpr float kInTuneCents = 3.f;
constexpr float kColumnCents = 12.5f;
/// The columns of the bar for `cents`: in tune = 3 and 4; flat = 3, 2, 1, 0
/// every 12.5 cents; sharp = 4, 5, 6, 7. `second` = -1 but in tune.
inline void barColumns(float cents, int& first, int& second) {
	second = -1;
	if (std::fabs(cents) <= kInTuneCents) {
		first = 3;
		second = 4;
		return;
	}
	int k = static_cast<int>((std::fabs(cents) - kInTuneCents) / kColumnCents);
	k = k > 3 ? 3 : k;
	first = cents < 0.f ? 3 - k : 4 + k;
}
/// The colour of the bar: 0 = in tune (green), 1 = near (yellow), 2 = far (red).
inline int barShade(float cents) {
	float a = std::fabs(cents);
	return a <= kInTuneCents ? 0 : (a <= kColumnCents + kInTuneCents ? 1 : 2);
}
/// A line of 17 characters for the display: "   <<<<|    " flat, ">>" sharp, "==|==" in tune.
inline void barText(char* out, size_t size, float cents) {
	char b[18];
	for (int i = 0; i < 17; i++)
		b[i] = i == 8 ? '|' : '-';
	b[17] = 0;
	if (std::fabs(cents) <= kInTuneCents) {
		b[6] = b[7] = b[9] = b[10] = '=';
	}
	else {
		int k = static_cast<int>(std::lround(std::fabs(cents) / 50.f * 8.f));
		k = k < 1 ? 1 : (k > 8 ? 8 : k);
		for (int i = 1; i <= k; i++)
			b[cents < 0.f ? 8 - i : 8 + i] = cents < 0.f ? '<' : '>';
	}
	std::snprintf(out, size, "%s", b);
}

/// The tuner's reading, steadied on the UI thread: the note held while it
/// is the same, its cents smoothed; forgotten after half a second of nothing.
struct Reading {
	bool on = false;
	int midi = 0;
	float cents = 0.f;
	float hz = 0.f;
	double lastSeen = -1.0;
	void take(const Pitch& p, double now) {
		if (!p.ok) {
			if (on && now - lastSeen > 0.5)
				on = false;
			return;
		}
		Note n = noteOf(p.hz);
		if (!on || n.midi != midi) {
			midi = n.midi;
			cents = n.cents;
		}
		else
			cents += 0.5f * (n.cents - cents);
		hz = p.hz;
		on = true;
		lastSeen = now;
	}
};

}  // namespace inputstrip
