#pragma once
// The chorus and space effects of the insert (2026-11-02): JUNO CH (the
// Juno-106's chorus, juno::Chorus), ENSEMBLE (the String Ensemble's three
// lines, solina::Ensemble), SPRING (the Easel's two springs, easel::SpringLine).
// The engines run as their machines run them; what is the house's is how a
// stereo sound goes in and out. Free of <rack.hpp>.
#include "Common.hpp"
#include "../../easel/Spring.hpp"
#include "../../juno106/Chorus.hpp"
#include "../../solina/Ensemble.hpp"

namespace housefx {

// --- JUNO CH ---------------------------------------------------------------------------------
constexpr const char* kLabelsJunoMode[] = {"I", "II", "I+II"};
/// The Juno's two bucket brigades on the middle of the sound, their two
/// delayed copies added to each side as the Juno adds them to its own
/// outputs (the sides themselves pass, as its dry sound does). SPEED
/// multiplies its LFO (the CHORUS RATE cable of the replica), WIDTH narrows
/// the two copies towards the middle.
struct JunoChorus {
	juno::Chorus ch;
	void setSampleRate(float sr) { ch.setSampleRate(sr); }
	void reset() {
		ch.setMode(2);
		ch.reset();  // on at once: nothing to fade in from
	}
	/// q: MODE, SPEED, WIDTH.
	void process(float& l, float& r, const float* q) {
		ch.setMode(1 + pos(q[0], 3));
		ch.speed = fastd::exp2F(2.f * bipolar(q[1]));
		// In units of one voice (5 V), as the Juno's line counts its noise.
		float m = 0.1f * (l + r), a, b;
		ch.process(m, a, b);
		float wl = 5.f * (a - m), wr = 5.f * (b - m);
		float mid = 0.5f * (wl + wr), side = 0.5f * (wl - wr) * q[2];
		l += mid + side;
		r += mid - side;
	}
};

// --- ENSEMBLE --------------------------------------------------------------------------------
/// The Solina's ensemble on the middle of the sound: three lines swept by the
/// chorus and the tremolo oscillators a third of a turn apart; there is no dry
/// sound in it (MIX brings it back). SPEED and TREMOLO multiply the two
/// oscillators (x 0.25 to x 4, the replica's rate cables), WIDTH spreads lines
/// I and III apart.
struct Ensemble {
	solina::Ensemble e;
	void setSampleRate(float sr) { e.setSampleRate(sr); }
	void reset() { e.reset(); }
	/// q: SPEED, TREMOLO, WIDTH.
	void process(float& l, float& r, const float* q) {
		e.chorusSpeed = fastd::exp2F(2.f * bipolar(q[0]));
		e.tremoloSpeed = fastd::exp2F(2.f * bipolar(q[1]));
		float sum, a, b;
		e.process(0.5f * (l + r), true, sum, a, b);
		l = sum + q[2] * (a - sum);
		r = sum + q[2] * (b - sum);
	}
};

// --- SPRING ----------------------------------------------------------------------------------
constexpr const char* kLabelsSpringSize[] = {"SHORT", "MEDIUM", "LONG"};
/// A two-spring tank (the Easel's springs, after Valimaki, Parker and Abel):
/// DWELL drives the coil (harder, it saturates and drips more), REVERB is how
/// much of the tank comes back over the sound, TONE darkens it, SIZE sets the
/// two lengths (the Easel's 33 and 41 ms at MEDIUM). 340 kB of springs: made
/// with the insert's big engines.
struct Spring {
	easel::SpringLine a, b;
	OnePole tone[2];
	float sr = 48000.f, atTone = -1.f;
	int size = -1;
	void setSampleRate(float s) {
		sr = s;
		atTone = -1.f;
		size = -1;
		configure(1);
	}
	void configure(int sz) {
		if (sz == size)
			return;
		size = sz;
		static const float scale[3] = {0.6f, 1.f, 1.6f};
		a.configure(0.033f * scale[sz], sr, 0x1234567u);
		b.configure(0.041f * scale[sz], sr, 0x7654321u);
	}
	void reset() {
		a.clear();
		b.clear();
		tone[0].reset();
		tone[1].reset();
	}
	/// q: REVERB, DWELL, TONE, SIZE.
	void process(float& l, float& r, const float* q) {
		configure(pos(q[3], 3));
		if (q[2] != atTone) {
			atTone = q[2];
			tone[0].set(expMap(q[2], 700.f, 6000.f), sr);
			tone[1].set(expMap(q[2], 700.f, 6000.f), sr);
		}
		float drive = 0.5f + 3.f * q[1];
		float in = 5.f * std::tanh(0.1f * (l + r) * drive) / std::sqrt(drive);
		float wa = a.step(in), wb = b.step(in);
		float g = 0.9f * q[0];
		l += g * tone[0].lp(wa + 0.3f * wb);
		r += g * tone[1].lp(wb + 0.3f * wa);
	}
};

}  // namespace housefx
