#pragma once
// (lot 0812D repliques, G9 of ANALYSE_0712/SYNTHESE.md) GEN / MUTATE of a
// CZ-101 tone, drawn in a frame by role (r_digital, proposal 1): the pair of
// waves and the line select, the DCW envelope (the "filter" of phase
// distortion), the DCA envelope, a vibrato on the held ones. Built as a Tone
// (presets.hpp's helpers), then written into the 128 values. Pure C++17,
// nothing allocated.
#include "presets.hpp"
#include "../SoundGen.hpp"

namespace gencz {

enum Style { ST_BASS, ST_RESO, ST_BELL, ST_PAD, ST_LEAD, ST_COUNT };
constexpr const char* kStyleNames[ST_COUNT] = {"BASS", "RESO", "BELL", "PAD", "LEAD"};

/// A new tone of role `st`.
inline cz101::Tone genTone(int st, sgen::Dice& d) {
	using namespace cz101;
	if (st < 0 || st >= ST_COUNT)
		st = ST_BASS;
	Tone t;
	auto r = [&](int lo, int hi) { return d.range(lo, hi); };
	auto line = [&](LineData& l, int wave) {
		l.first = static_cast<uint8_t>(wave);
		l.second = 0;
		switch (st) {
			case ST_BASS:
				l.env[ENV_DCW] = envelope({{99, r(70, 99)}, {r(55, 75), r(5, 25)}, {70, 0}}, 2);
				l.env[ENV_DCA] = envelope({{99, 99}, {r(45, 60), r(80, 92)}, {80, 0}}, 2);
				break;
			case ST_RESO:
				l.env[ENV_DCW] = envelope({{99, r(50, 90)}, {r(50, 72), r(5, 30)}, {70, 0}}, 2);
				l.env[ENV_DCA] = envelope({{99, 99}, {r(45, 60), r(80, 92)}, {80, 0}}, 2);
				break;
			case ST_BELL:
				l.env[ENV_DCW] = envelope({{99, r(60, 90)}, {r(30, 45), r(0, 20)}, {50, 0}}, 2);
				l.env[ENV_DCA] = envelope({{99, 99}, {r(30, 42), 0}}, 0);
				break;
			case ST_PAD:
				l.env[ENV_DCW] = envelope({{r(35, 55), r(40, 70)}, {r(25, 40), r(20, 50)}, {45, 0}}, 2);
				l.env[ENV_DCA] = envelope({{r(40, 60), 99}, {30, r(88, 95)}, {r(40, 50), 0}}, 2);
				break;
			default:
				l.env[ENV_DCW] = envelope({{99, r(60, 90)}, {r(45, 60), r(40, 70)}, {65, 0}}, 2);
				l.env[ENV_DCA] = envelope({{r(85, 99), 99}, {50, r(90, 96)}, {r(60, 75), 0}}, 2);
				break;
		}
	};
	static const int kWave[ST_COUNT][3] = {{1, 2, 5}, {6, 7, 8}, {2, 3, 4}, {1, 4, 2}, {1, 5, 3}};
	line(t.line[0], kWave[st][d.below(3)]);
	switch (st) {
		case ST_BASS:
			if (d.chance(0.5f)) {  // a sub an octave under, a near-sine
				t.lineSelect = LINE_1_2;
				detune(t, true, 1, 0, 0);
				line(t.line[1], 1);
				t.line[1].env[ENV_DCW] = envelope({{70, r(5, 20)}, {50, 0}}, 1);
			}
			break;
		case ST_RESO:
			t.lineSelect = LINE_1;
			break;
		case ST_BELL:
			t.lineSelect = LINE_1_2;
			t.ring = 1;
			detune(t, false, d.below(2), d.pick({7, 4, 0, 10}), r(0, 20));
			line(t.line[1], kWave[st][d.below(3)]);
			break;
		case ST_PAD:
		case ST_LEAD:
			t.lineSelect = LINE_1_1;
			detune(t, false, 0, 0, st == ST_PAD ? r(4, 12) : r(3, 8));
			vibrato(t, 1, r(20, 50), r(20, 40), st == ST_PAD ? r(3, 10) : r(2, 6));
			break;
	}
	// The level by role, measured against the factory tones (a chord of three,
	// tests/test_lot0812d_repliques_gensound.cpp): the amplitude levels come
	// down (0.61 dB a level), most for the held ones on two lines.
	static const int kDcaDrop[ST_COUNT] = {7, 8, 0, 14, 18};
	for (LineData& l : t.line)
		for (uint8_t& lv : l.env[ENV_DCA].level)
			lv = static_cast<uint8_t>(lv > kDcaDrop[st] ? lv - kDcaDrop[st] : 0);
	return t;
}

/// MUTATE: around the tone in `k` (the anchor's values), the DCW levels and
/// rates of the lines, the DCA's fall, now and then a wave of the same family.
inline void mutateValues(int st, sgen::Dice& d, float* k) {
	using namespace cz101;
	int moved = 0;
	for (int ln = 0; ln < 2; ln++) {
		for (int step = 0; step < 2; step++) {
			if (d.chance(0.5f)) {
				float& lv = k[levelParam(ln, ENV_DCW, step)];
				lv = sgen::nudge(d, lv, 0.f, 99.f, 0.12f);
				moved++;
			}
			if (d.chance(0.3f)) {
				float& rt = k[rateParam(ln, ENV_DCW, step + 1)];
				rt = sgen::nudge(d, rt, 0.f, 99.f, 0.08f);
				moved++;
			}
		}
		if (d.chance(0.25f)) {
			float& rt = k[rateParam(ln, ENV_DCA, 1)];
			rt = sgen::nudge(d, rt, 0.f, 99.f, 0.06f);
			moved++;
		}
	}
	if (d.chance(0.15f) || moved == 0) {
		static const int kWave[ST_COUNT][3] = {{1, 2, 5}, {6, 7, 8}, {2, 3, 4}, {1, 4, 2}, {1, 5, 3}};
		k[waveParam(0, 0)] = static_cast<float>(kWave[st >= 0 && st < ST_COUNT ? st : 0][d.below(3)]);
	}
}

}  // namespace gencz
