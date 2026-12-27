#pragma once
// (lot 6, effets) DIVE: a pitch that goes from here to there in the time asked and lands on
// the beat: a whole machine that climbs an octave over a bar and falls back on the one, a
// dive bomb on the last beat, a run up the scale. PITCH jumps by semitones, TIMEBEND bends
// the time too (tests/moteurs/x2612_voisins.cpp).
//
// After the Whammy of DigiTech; the manual of its Ricochet (ref/moteurs/dive/SOURCES.md):
// "bends the pitch of the incoming note at a rate determined by the SHIFT and RETURN
// controls", up or down to two octaves, "octave + dry". (est.): the times taken from the
// tempo, EVERY, the way up the scale, the splice.
#include "../sons4/Pitch.hpp"
#include "Common.hpp"

namespace ins29 {
constexpr int kDiveRides = 8, kDiveEvery = 6, kDiveWays = 3;
constexpr const char* kLabelsDiveRide[kDiveRides] = {"NOW", "1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS"};
constexpr const char* kLabelsDiveEvery[kDiveEvery] = {"HAND", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS"};
constexpr const char* kLabelsDiveWay[kDiveWays] = {"SMOOTH", "STEPS", "SCALE"};

struct DiveFx {
	Ring m;
	Knobs<7> k;
	Shift head;
	sons4::PeriodDetector det;
	float sr = 48000.f, place = 0.f, semis = 0.f, note = 1e6f, ratio = 1.f, ratioOf = 0.f;
	bool listens = false;  // WAY SCALE alone asks for the note
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		m.prepare(0.3f, sr);
		det.setSampleRate(sr);
		reset();
	}
	void reset() {
		m.clear();
		k.reset();
		head.reset();
		det.reset();
		place = semis = 0.f;
		note = 1e6f;
		listens = false;
		ratio = 1.f;
		ratioOf = 0.f;
	}
	static constexpr int latency() { return 2; }  // read at w - 3, the newest is at w - 1
	/// q: TO, PEDAL, RIDE, BACK, EVERY, WAY, DRY.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		m.put(l, r);
		constexpr float rides[kDiveRides] = {0.f, 0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f, 16.f}, every[kDiveEvery] = {0.f, 4.f, 8.f, 16.f, 32.f, 64.f};
		const float beat = 60.f / clampf(c.bpm, 20.f, 400.f) * sr;
		const float ride = rides[pos(q[2], kDiveRides)], back = rides[pos(q[3], kDiveRides)], turn = every[pos(q[4], kDiveEvery)];
		// Where the pedal is asked to be: the hand, or the way that ends on the one.
		float want = clamp01(q[1]);
		if (turn > 0.f) {
			const float way = std::max(0.03f, std::min(ride, turn - 0.5f));
			const float x = static_cast<float>(c.beats / turn - std::floor(c.beats / turn)) * turn;
			if (x >= turn - way)
				want = std::max(want, (x - turn + way) / way);
		}
		const float upBy = 1.f / std::max(0.006f * sr, turn > 0.f ? 0.03f * beat : ride * beat), downBy = 1.f / std::max(0.006f * sr, back * beat);
		place = want > place ? std::min(want, place + upBy) : std::max(want, place - downBy);
		const int way = pos(q[5], kDiveWays);
		if (way == 2 && !listens) {  // the note of before is an old one
			note = 1e6f;
			det.voiced = false;
		}
		listens = way == 2;
		det.feed(0.5f * (l + r), listens);
		if (listens && det.voiced && det.period > 1.f)
			note = sons4::hzToSemis(sr / det.period);
		float to = static_cast<float>(pos(q[0], sons4::kShiftSteps) - 24) * place;
		if (way == 1)
			to = std::round(to);
		else if (way == 2 && place > 0.f) {
			const float from = note > 1e5f ? static_cast<float>(c.root) : std::round(note);
			to = place >= 1.f ? to : sons4::nearestInScale(from + to, c.root, c.mood) - from;
		}
		semis += (to - semis) * std::min(1.f, 1.f / ((way ? 0.003f : 0.0012f) * sr));
		if (std::fabs(to - semis) < 0.001f)
			semis = to;
		if (semis != ratioOf) {
			ratioOf = semis;
			ratio = std::exp2(semis / 12.f);
		}
		float a, b;
		// A low window for what goes down, a short one for what climbs: no flutter, no flam.
		head.read(m, 0.0, ratio, sr, a, b, semis < 0.f ? 0.06f : 0.042f);
		const float dry = k[6], in = semis == 0.f ? 0.f : smooth01(std::fabs(semis));
		const float g = 1.f / (1.f + 0.55f * dry * in);
		l = g * (a + dry * in * l);
		r = g * (b + dry * in * r);
		if (mono)
			r = l = 0.5f * (l + r);
	}
};
}  // namespace ins29
