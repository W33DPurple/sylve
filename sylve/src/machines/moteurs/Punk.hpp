#pragma once
// (lot 2512, circuits) PUNK: one timer that starts another, after the "stepped
// tone generator" of Forrest Mims, the Atari Punk Console (ref/moteurs/punk/SOURCES.md).
//
// Documented: an oscillator (half a 556) triggers a one-shot (the other half); the
// one-shot does not hear a trigger while it lasts; two knobs, the frequency of the
// first and the length of the second; the frequency that comes out steps down as the
// length grows, an undertone of the oscillator each time; a small speaker.
// So: with a one-shot of T turns of the oscillator, the output is the oscillator
// divided by the whole number above T, high for T.
// Ours: the oscillator stands TOP octaves over the note, STEPS keeps every undertone
// or the octaves only (the note is then always the note); FREE is the box itself,
// its one-shot in seconds. A second console beside the first.
// (est.): the ranges, the speaker (a resonance at 380 Hz, nothing under 200).
#include "Outils.hpp"
#include "../../core/MoteurParts.hpp"

namespace moteurs {
namespace punk {

constexpr const char* kTopSteps = "NOTE|+1 OCT|+2 OCT|+3 OCT|+4 OCT";
enum Steps { P_ALL, P_OCT, P_FREE, kStepKinds };
constexpr const char* kStepSteps = "ALL|OCTAVES|FREE";

/// One console: the turns of its oscillator, those of the one-shot under way.
struct Console {
	float at = 0.f;   // turns since the one-shot fired
	float held = 0.5f;  // its length, in turns, taken when it fires
	int turns = 1;
	bool high = true;
	core::mot::Edge edge;
	void reset() {
		at = 0.f;
		held = 0.5f;
		turns = 1;
		high = true;
		edge.reset();
	}
	void fire(float t, bool octaves) {
		held = std::max(0.04f, t);
		turns = static_cast<int>(std::ceil(held));
		turns = turns < 1 ? 1 : turns;
		if (octaves) {
			int n = 1;
			while (n < turns)
				n *= 2;
			turns = n;
		}
		held = std::min(held, static_cast<float>(turns) - std::max(0.06f, 0.04f * static_cast<float>(turns)));  // the timer needs a moment
	}
	/// `inc` turns a sample, `t` the one-shot's length now, in turns.
	float step(float inc, float t, bool octaves) {
		at += inc;
		if (high && at >= held) {
			high = false;
			edge.step(-2.f, (at - held) / inc);
		}
		if (at >= static_cast<float>(turns)) {
			at -= static_cast<float>(turns);
			fire(t, octaves);
			if (!high)
				edge.step(2.f, at / inc);
			high = true;
		}
		const float d = held / static_cast<float>(turns);
		return (edge.out(high ? 1.f : -1.f) - (2.f * d - 1.f)) * std::min(1.8f, 0.5f / std::sqrt(d * (1.f - d)));
	}
};

struct Source {
	float sr = 48000.f, isr = 1.f / 48000.f, k = 0.01f, sm[4] = {};
	bool fresh = true;
	Console a, b;
	Svf cone;
	float low = 0.f, kLow = 0.02f;
	DcBlock dc;
	Duck duck;
	void setSampleRate(float s) {
		sr = s;
		isr = 1.f / s;
		k = 1.f - std::exp(-1.f / (0.002f * s));
		kLow = 1.f - std::exp(-6.2831853f * 200.f / s);
		cone.set(380.f / s, 1.6f);
		dc.setSampleRate(s);
		duck.setSampleRate(s);
		reset();
	}
	void reset() {
		a.reset();
		b.reset();
		cone.reset();
		dc.reset();
		low = 0.f;
		fresh = true;
	}
	void start(bool sync) {
		if (sync) {
			const core::mot::Edge ea = a.edge, eb = b.edge;
			a.reset();
			b.reset();
			a.edge = ea;
			b.edge = eb;
		}
	}
	/// One sample, about +-4 V. `width` 0..1 = the one-shot from a tenth of a turn to
	/// sixteen; `second` 0..1 the other console, `detune` in semitones; `speaker` 0..1.
	float process(float hz, float width, float second, int top, int steps, float detune, float speaker) {
		duck.tick(top + 8 * steps);
		const float want[4] = {clampf(width, 0.f, 1.f), clampf(second, 0.f, 1.f), detune, speaker};
		for (int i = 0; i < 4; i++)
			sm[i] = fresh ? want[i] : sm[i] + k * (want[i] - sm[i]);
		fresh = false;
		const int up = duck.now & 7, how = duck.now >> 3;
		const float inc = std::min(0.45f, hz * static_cast<float>(1 << up) * isr);
		float t = 0.1f * pow2(7.32f * sm[0]);
		if (how == P_FREE)
			t *= inc * sr * (1.f / 1046.5f);  // seconds: a turn of C6
		t = std::min(t, 64.f);
		float y = a.step(inc, t, how == P_OCT);
		if (sm[1] > 0.001f)
			y = (y + sm[1] * b.step(std::min(0.45f, inc * pow2(sm[2] * (1.f / 12.f))), t, how == P_OCT)) / (1.f + 0.45f * sm[1]);
		y = dc.process(y);
		cone.step(y);
		low += kLow * (y - low);
		const float box = 1.1f * (0.55f * (y - low) + 1.1f * cone.bp);
		return 6.f * softClip(mixf(y, softClip(box), sm[3]) * (2.6f / 6.f)) * duck.g;
	}
};

}  // namespace punk
}  // namespace moteurs
