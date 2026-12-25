#pragma once
// (2026-11-23, lot v4 balayage) PHASER: the phasers of many stages the goa,
// the psy and the dub sweep with (MANQUES_STYLES § 7.3, rank 6; the house had
// only the four stages of the PHASE 90 and the Bode's barber pole):
//   STAGES   4 (Electro-Harmonix Small Stone), 6, 8, 12 (Maestro / Bi-Phase's
//            two six-stage sections in series): more stages = more notches
//   RATE     the sweep, 0.03 Hz .. 8 Hz, free (SYNC FREE)
//   SYNC     FREE, or a sweep locked to Core's bars: 1/4, 1/2, 1 BAR, 2, 4, 8
//            BARS (the psy phaser that breathes with the phrase)
//   DEPTH    how far the notches travel (around MANUAL)
//   MANUAL   where they sit (100 Hz .. 4 kHz, exponential)
//   COLOR    the feedback of the last stage into the first (the Small Stone's
//            COLOR switch, continuous here, signed: negative = the hollow side)
//   SPREAD   the right side's sweep ahead of the left (the Bi-Phase's two
//            sections in quadrature: 0 = mono sweep, 1 = half a turn)
// First-order all-passes (one tangent a side a sample), a triangle sweep as
// the Small Stone's; the wet is the dry plus the all-passed (the notches
// come from their sum, as the box makes them), at the level of the dry.
// Volts in and out; nothing allocated in process().
#include "Common.hpp"

namespace insv2 {

constexpr const char* kLabelsPhaserStages[] = {"4", "6", "8", "12"};
constexpr int kPhaserStageCounts[4] = {4, 6, 8, 12};
constexpr const char* kLabelsPhaserSync[] = {"FREE", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
constexpr double kPhaserSyncBeats[7] = {0.0, 1.0, 2.0, 4.0, 8.0, 16.0, 32.0};

struct Phaser {
	static constexpr int kMaxStages = 12;
	float z[2][kMaxStages] = {};  // each all-pass's state (x[n-1] - a y[n-1], transposed form)
	float fb[2] = {};
	float ph = 0.f, sr = 48000.f;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			for (float& v : z[c])
				v = 0.f;
			fb[c] = 0.f;
		}
		ph = 0.f;
	}
	int latency() const { return 0; }
	static float tri(float p) {
		p -= std::floor(p);
		return p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p;
	}
	/// q: STAGES, RATE, SYNC, DEPTH, MANUAL, COLOR, SPREAD.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		int stages = kPhaserStageCounts[pos(q[0], 4)];
		int sync = pos(q[2], 7);
		float phase;
		if (sync > 0) {
			double per = kPhaserSyncBeats[sync];
			phase = static_cast<float>(c.beats / per - std::floor(c.beats / per));
		}
		else {
			ph += expMap(clampf(q[1], 0.f, 1.f), 0.03f, 8.f) / sr;
			ph -= std::floor(ph);
			phase = ph;
		}
		float depth = clampf(q[3], 0.f, 1.f);
		float centre = std::log2(100.f) + clampf(q[4], 0.f, 1.f) * (std::log2(4000.f) - std::log2(100.f));
		float color = 0.85f * bipolar(q[5]);
		float spread = 0.5f * clampf(q[6], 0.f, 1.f);
		for (int ch = 0; ch < (mono ? 1 : 2); ch++) {
			float sweep = tri(phase + (ch ? spread : 0.f));
			float hz = std::exp2(clampf(centre + 2.5f * depth * sweep, 4.f, 14.2f));
			float t = std::tan(kPi * clampf(hz, 20.f, 0.45f * sr) / sr);
			float a = (1.f - t) / (1.f + t);
			float x = (ch ? r : l);
			float y = x + color * fb[ch];
			for (int s = 0; s < stages; s++) {
				// first-order all-pass: out = -a in + z; z = in + a out
				float o = -a * y + z[ch][s];
				z[ch][s] = y + a * o;
				y = o;
			}
			fb[ch] = sat(y, 8.f);
			if (!std::isfinite(fb[ch])) {
				for (float& v : z[ch])
					v = 0.f;
				fb[ch] = 0.f;
				y = 0.f;
			}
			(ch ? r : l) = 0.5f * (x + y);
		}
		if (mono)
			r = l;
	}
};

}  // namespace insv2
