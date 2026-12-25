#pragma once
// The lo-fi and colour effects of the insert (2026-11-02): CRUSH (the Virus's
// bit and rate reducers), FOLD (a wavefolder at 2x), RING MOD, SHIFTER (a
// frequency shifter), VINYL (Data Bender's turntable, wow and flutter, and a
// tape stop). Free of <rack.hpp>.
#include "Common.hpp"
#include "../../minimoog/ModelD.hpp"
#include "../../orage/databender/Corrupt.hpp"
#include "../../virus/Filter.hpp"

#include <vector>

namespace housefx {

// --- CRUSH --------------------------------------------------------------------------------
/// Fewer bits and a lower sample rate, as the Virus's saturation stage does
/// them (SAT_BITREDUCER, SAT_RATEREDUCER: FORET's BITS and CRUSH), a drive in
/// front and a tone after to take the edge off the aliasing.
struct Crush {
	virusb::Saturation bits[2], rate[2];
	virusb::SatControl bitsCtl, rateCtl;
	OnePole tone[2];
	float sr = 48000.f, atBits = -1.f, atRate = -1.f, atTone = -1.f;
	void setSampleRate(float s) {
		sr = s;
		atBits = atRate = atTone = -1.f;
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			bits[c].reset();
			rate[c].reset();
			tone[c].reset();
		}
	}
	/// q: BITS, RATE, DRIVE, TONE.
	void process(float& l, float& r, const float* q, bool mono) {
		if (q[0] != atBits) {
			atBits = q[0];
			bitsCtl.set(virusb::SAT_BITREDUCER, 0.2f + 0.73f * q[0], 100.f, 1.f / sr);
		}
		if (q[1] != atRate) {
			atRate = q[1];
			rateCtl.set(virusb::SAT_RATEREDUCER, 0.02f + 0.98f * q[1], 100.f, 1.f / sr);
		}
		if (q[3] != atTone) {
			atTone = q[3];
			tone[0].set(expMap(q[3], 1000.f, 20000.f), sr);
			tone[1].set(expMap(q[3], 1000.f, 20000.f), sr);
		}
		float drive = 1.f + 4.f * q[2];
		for (int c = 0; c < (mono ? 1 : 2); c++) {
			// In units of one voice (5 V), as the Virus counts its steps.
			float u = 0.2f * (c ? r : l);
			if (q[2] > 0.f)
				u = std::tanh(drive * u) / std::tanh(drive);
			u = rate[c].process(bits[c].process(u, bitsCtl), rateCtl);
			(c ? r : l) = tone[c].lp(5.f * u);
		}
		if (mono)
			r = l;
	}
};

// --- FOLD ----------------------------------------------------------------------------------
constexpr const char* kLabelsFold[] = {"SINE", "TRI"};
/// The west coast folder: the wave driven past its ceiling folds back on
/// itself (SINE: round, as the Buchla 259's; TRI: sharp), SYMMETRY shifts it
/// for even harmonics. At 2x, brought back by the Minimoog's decimator.
struct Fold {
	modeld::Decimator dec[2];
	OnePole dc[2], tone[2];
	float last[2] = {};
	float sr = 48000.f, atTone = -1.f;
	void setSampleRate(float s) {
		sr = s;
		atTone = -1.f;
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			dec[c].design(0.21);
			dc[c].set(10.f, sr);
			dc[c].reset();
			tone[c].reset();
			last[c] = 0.f;
		}
	}
	static float fold(float t, bool tri) {
		if (!tri)
			return std::sin(0.5f * kPi * t);
		float f = 0.25f * (t + 1.f);
		f -= std::floor(f);
		return f < 0.5f ? 4.f * f - 1.f : 3.f - 4.f * f;
	}
	/// q: FOLD, SYMMETRY, SHAPE, TONE, LEVEL.
	void process(float& l, float& r, const float* q, bool mono) {
		if (q[3] != atTone) {
			atTone = q[3];
			tone[0].set(expMap(q[3], 1500.f, 20000.f), sr);
			tone[1].set(expMap(q[3], 1500.f, 20000.f), sr);
		}
		float g = 1.f + 7.f * q[0];
		float sym = 0.5f * bipolar(q[1]);
		bool tri = q[2] > 0.5f;
		float level = 5.f * 1.5f * q[4];
		for (int c = 0; c < (mono ? 1 : 2); c++) {
			float x = 0.2f * (c ? r : l);
			float y = 0.f;
			for (int i = 1; i <= 2; i++) {
				float u = last[c] + (x - last[c]) * (0.5f * static_cast<float>(i));
				y = dec[c].process(fold(g * u + sym, tri));
			}
			last[c] = x;
			(c ? r : l) = level * tone[c].lp(dc[c].hp(y));
		}
		if (mono)
			r = l;
	}
};

// --- RING MOD -------------------------------------------------------------------------------
constexpr const char* kLabelsRingWave[] = {"SINE", "TRI", "SQUARE"};
constexpr const char* kLabelsRingMode[] = {"RING", "AM"};
/// The sound times an oscillator: RING keeps only the sums and differences
/// (bells, metal), AM keeps the sound too (a tremolo that turns into
/// sidebands). The LFO on the tempo sweeps the carrier; SPREAD tunes the right
/// side's carrier up to half an octave apart.
struct RingMod {
	float ph[2] = {};
	SyncLfo lfo;
	float sr = 48000.f;
	void setSampleRate(float s) { sr = s; }
	void reset() {
		ph[0] = ph[1] = 0.f;
		lfo.reset();
	}
	static float wave(float p, int w) {
		switch (w) {
			case 1: return p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p;
			case 2: return p < 0.5f ? 1.f : -1.f;
			default: return std::sin(kTwoPi * p);
		}
	}
	/// q: FREQ, FINE, WAVE, MODE, SPREAD, RATE, DEPTH.
	void process(float& l, float& r, const float* q, const TempoClock& clock, bool mono) {
		float w = lfo.value(clock.phase(kSyncBeats[pos(q[5], kSyncCount)]), W_SINE);
		float hz = expMap(q[0], 20.f, 5000.f) * std::exp2(bipolar(q[1]) / 12.f + 2.f * q[6] * w);
		hz = std::min(hz, 0.45f * sr);
		int shape = pos(q[2], 3);
		bool am = q[3] > 0.5f;
		for (int c = 0; c < (mono ? 1 : 2); c++) {
			float f = c ? hz * std::exp2(0.5f * q[4]) : hz;
			ph[c] += std::min(f, 0.45f * sr) / sr;
			ph[c] -= std::floor(ph[c]);
			float m = wave(ph[c], shape);
			float& x = c ? r : l;
			x = am ? x * (0.5f + 0.5f * m) : x * m;
		}
		if (mono)
			r = l;
	}
};

// --- SHIFTER ---------------------------------------------------------------------------------
constexpr const char* kLabelsShiftRange[] = {"FINE", "WIDE"};
/// A frequency shifter, as Bode's: every partial moved by the same number of
/// hertz (up right of the centre, down left of it), so harmonics stop being
/// harmonic. FINE: up to 30 Hz (a phasing, a slow beating); WIDE: up to
/// 2 kHz. FEEDBACK sends it round again (the barber pole); SPREAD shifts the
/// right side the other way.
struct Shifter {
	Hilbert h[2];
	float phase[2] = {};
	float fb[2] = {};
	float sr = 48000.f;
	void setSampleRate(float s) { sr = s; }
	void reset() {
		for (int c = 0; c < 2; c++) {
			h[c].reset();
			phase[c] = 0.f;
			fb[c] = 0.f;
		}
	}
	/// q: SHIFT, RANGE, FEEDBACK, SPREAD.
	void process(float& l, float& r, const float* q, bool mono) {
		float a = bipolar(q[0]);
		float hz = (a < 0.f ? -1.f : 1.f) * a * a * (q[1] > 0.5f ? 2000.f : 30.f);
		float feedback = 0.9f * q[2];
		for (int c = 0; c < (mono ? 1 : 2); c++) {
			float f = c ? hz * (1.f - 2.f * q[3]) : hz;
			phase[c] += f / sr;
			phase[c] -= std::floor(phase[c]);
			float re, im;
			float& x = c ? r : l;
			h[c].process(x + feedback * fb[c], re, im);
			// The upper side band (im leads re by a quarter turn): up for f > 0.
			float y = re * std::cos(kTwoPi * phase[c]) + im * std::sin(kTwoPi * phase[c]);
			fb[c] = softLimit(y, 8.f);
			x = y;
		}
		if (mono)
			r = l;
	}
};

// --- VINYL ---------------------------------------------------------------------------------
constexpr const char* kLabelsStop[] = {"PLAY", "STOP"};
/// A record: Data Bender's VINYL (dust, pops, hiss, the band narrowing, the
/// image too) at AGE; WOW (a slow drift of the speed, an off-centre record)
/// and FLUTTER (a fast one); STOP brakes the platter to a halt over TIME
/// (0.2 to 3 s), PLAY puts the sound back (30 ms). The brake reads a line of
/// two seconds: made with the insert's big engines.
struct Vinyl {
	databender::Corrupt corrupt;
	FixedLine<8192> wow[2];
	std::vector<float> tape[2];
	int size = 0, w = 0;
	double readPos = 0.0;
	float speed = 1.f, stopMix = 0.f;
	float wowPh = 0.f, flutPh = 0.f, drift = 0.f;
	Noise rng;
	float sr = 48000.f;

	/// Allocates: never on the audio thread.
	void setSampleRate(float s) {
		sr = s;
		corrupt.setSampleRate(s);
		size = static_cast<int>(2.f * s) + 8;  // a 3 s brake lags 1.5 s behind at most
		tape[0].assign(static_cast<size_t>(size), 0.f);
		tape[1].assign(static_cast<size_t>(size), 0.f);
		reset();
	}
	void reset() {
		corrupt.reset();
		corrupt.rng.seed(0xC0FFEEu);
		wow[0].reset();
		wow[1].reset();
		w = 0;
		readPos = 0.0;
		speed = 1.f;
		stopMix = 0.f;
		wowPh = flutPh = drift = 0.f;
	}
	float readTape(int c, double p) const {
		double q = p - std::floor(p / size) * size;
		int i = static_cast<int>(q);
		float f = static_cast<float>(q - i);
		int j = i + 1 >= size ? 0 : i + 1;
		return tape[c][static_cast<size_t>(i)] + f * (tape[c][static_cast<size_t>(j)] - tape[c][static_cast<size_t>(i)]);
	}
	/// q: AGE, WOW, FLUTTER, STOP, TIME.
	void process(float& l, float& r, const float* q) {
		if (!size)
			return;
		// The brake: the platter slows from where it is, the line keeps the sound.
		tape[0][static_cast<size_t>(w)] = l;
		tape[1][static_cast<size_t>(w)] = r;
		bool stop = q[3] > 0.5f;
		if (stop) {
			if (stopMix == 0.f && speed >= 1.f)
				readPos = w - 1.0;  // the brake starts from the sound as it is
			stopMix = 1.f;
			float time = expMap(q[4], 0.2f, 3.f);
			speed = std::max(0.f, speed - 1.f / (time * sr));
			// Slower than the writing (speed <= 1): never past what was written.
			readPos += speed;
			float g = std::min(1.f, speed * 4.f);
			l = g * readTape(0, readPos);
			r = g * readTape(1, readPos);
		}
		else if (stopMix > 0.f) {
			// PLAY: back to the sound in 30 ms.
			stopMix = std::max(0.f, stopMix - 1.f / (0.03f * sr));
			readPos += speed;
			float g = std::min(1.f, speed * 4.f) * stopMix;
			l = g * readTape(0, readPos) + (1.f - stopMix) * l;
			r = g * readTape(1, readPos) + (1.f - stopMix) * r;
			if (stopMix == 0.f)
				speed = 1.f;
		}
		w = w + 1 >= size ? 0 : w + 1;
		// Wow and flutter: the speed wanders, the line is read nearer or further.
		wowPh += 0.55f / sr;
		wowPh -= std::floor(wowPh);
		flutPh += 6.3f / sr;
		flutPh -= std::floor(flutPh);
		drift += 0.0005f * (rng.next() - drift);
		float ms = 6.f + 3.f * q[1] * (std::sin(kTwoPi * wowPh) + 0.6f * drift * 20.f) + 0.35f * q[2] * std::sin(kTwoPi * flutPh);
		float d = std::max(1.f, ms * 0.001f * sr);
		wow[0].push(l);
		wow[1].push(r);
		float a = wow[0].read(d), b = wow[1].read(d);
		// The record, in Data Bender's units (1 = 5 V).
		a *= 0.2f;
		b *= 0.2f;
		corrupt.process(a, b, databender::VINYL, std::max(0.02f, q[0]));
		l = 5.f * a;
		r = 5.f * b;
	}
};

}  // namespace housefx
