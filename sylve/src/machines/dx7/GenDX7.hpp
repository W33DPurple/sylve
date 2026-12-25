#pragma once
// (lot 0812D repliques, G9 of ANALYSE_0712/SYNTHESE.md) GEN / MUTATE of a DX7
// voice, drawn in a frame by role (r_digital, proposal 1): the algorithm, the
// ratios (whole numbers, or inharmonic for the bells), the index (the levels
// of the modulators), their fall, the pitch envelope of the zaps. Written into
// the 151 values of a voice (fm7::ParamId). Pure C++17, nothing allocated.
#include "Params.hpp"
#include "Fm7.hpp"
#include "../SoundGen.hpp"

namespace gendx7 {

enum Style { ST_BASS, ST_BELL, ST_ZAP, ST_PAD, ST_LEAD, ST_COUNT };
constexpr const char* kStyleNames[ST_COUNT] = {"BASS", "BELL", "ZAP", "PAD", "LEAD"};

/// The operators an algorithm hears (bit n = operator n + 1): as
/// pushdx7::carriers reads the algorithm ROM.
inline uint8_t carrierMask(int algorithm) {
	fm7::AlgStep step[fm7::kOps];
	fm7::decodeAlgorithm(algorithm, step);
	uint8_t m = 0;
	for (int i = 0; i < fm7::kOps; i++) {
		bool kept = step[i].add != 0;
		for (int j = i + 1; j < fm7::kOps; j++)
			kept = kept && step[j].hold != 0;
		if (kept)
			m = static_cast<uint8_t>(m | (1u << (fm7::kOps - 1 - i)));
	}
	return m;
}

inline void setEg(float* k, int op, int r1, int r2, int r3, int r4, int l1, int l2, int l3, int l4 = 0) {
	const int r[4] = {r1, r2, r3, r4}, l[4] = {l1, l2, l3, l4};
	for (int i = 0; i < 4; i++) {
		k[fm7::opParam(op, fm7::OP_RATE + i)] = static_cast<float>(fm7::clampi(r[i], 0, 99));
		k[fm7::opParam(op, fm7::OP_LEVEL + i)] = static_cast<float>(fm7::clampi(l[i], 0, 99));
	}
}

/// A new voice of role `st` into `k` (the values of the params).
inline void genVoice(int st, sgen::Dice& d, float* k) {
	if (st < 0 || st >= ST_COUNT)
		st = ST_BASS;
	static const int kAlgs[ST_COUNT][7] = {
		{0, 1, 4, 6, 15, 17, 0},    // BASS: stacks of two or three
		{4, 5, 21, 28, 30, 4, 5},   // BELL: several carriers
		{0, 1, 15, 16, 0, 1, 15},   // ZAP
		{4, 5, 18, 21, 23, 30, 31}, // PAD
		{0, 1, 6, 15, 17, 0, 1},    // LEAD
	};
	int alg = kAlgs[st][d.below(7)];
	uint8_t car = carrierMask(alg);
	k[fm7::PARAM_ALGORITHM] = static_cast<float>(alg);
	static const int kFb[ST_COUNT][2] = {{2, 6}, {0, 3}, {4, 7}, {0, 3}, {5, 7}};
	k[fm7::PARAM_FEEDBACK] = static_cast<float>(d.range(kFb[st][0], kFb[st][1]));
	k[fm7::PARAM_OSC_SYNC] = (st == ST_BASS || st == ST_ZAP) ? 1.f : 0.f;
	k[fm7::PARAM_TRANSPOSE] = 24.f;
	// The pitch envelope: flat, but the zap's fall from up high.
	for (int i = 0; i < 4; i++) {
		k[fm7::PARAM_PITCH_RATE + i] = 99.f;
		k[fm7::PARAM_PITCH_LEVEL + i] = 50.f;
	}
	if (st == ST_ZAP) {
		k[fm7::PARAM_PITCH_LEVEL + 3] = static_cast<float>(d.range(82, 99));  // where a note starts
		k[fm7::PARAM_PITCH_RATE + 0] = static_cast<float>(d.range(55, 78));
	}
	// LFO: a slow vibrato on the pads, nothing elsewhere.
	k[fm7::PARAM_LFO_SPEED] = static_cast<float>(st == ST_PAD ? d.range(20, 35) : 35);
	k[fm7::PARAM_LFO_DELAY] = st == ST_PAD ? 40.f : 0.f;
	k[fm7::PARAM_LFO_PITCH_DEPTH] = static_cast<float>(st == ST_PAD ? d.range(2, 6) : 0);
	k[fm7::PARAM_LFO_AMP_DEPTH] = 0.f;
	k[fm7::PARAM_LFO_SYNC] = 0.f;
	k[fm7::PARAM_LFO_WAVE] = 4.f;  // sine
	k[fm7::PARAM_PITCH_MOD_SENS] = st == ST_PAD ? 3.f : 0.f;
	int nCar = 0;
	for (int op = 0; op < fm7::kOps; op++)
		nCar += (car >> op) & 1;
	for (int op = 0; op < fm7::kOps; op++) {
		bool isCar = (car >> op) & 1;
		auto set = [&](int which, int v) { k[fm7::opParam(op, which)] = static_cast<float>(v); };
		set(fm7::OP_ON, 1);
		set(fm7::OP_MODE, 0);
		set(fm7::OP_BREAK_POINT, 39);
		set(fm7::OP_LEFT_DEPTH, 0);
		set(fm7::OP_RIGHT_DEPTH, isCar ? 0 : d.range(0, 20));  // the modulators soften up the keyboard
		set(fm7::OP_LEFT_CURVE, 0);
		set(fm7::OP_RIGHT_CURVE, 0);
		set(fm7::OP_RATE_SCALING, d.range(1, 3));
		set(fm7::OP_AMP_MOD_SENS, 0);
		set(fm7::OP_VELOCITY_SENS, isCar ? 1 : d.range(1, 3));
		set(fm7::OP_DETUNE, st == ST_PAD && isCar ? (op % 2 ? d.range(3, 5) : d.range(9, 11)) : d.range(6, 8));
		set(fm7::OP_FINE, 0);
		if (isCar) {
			static const int kCarRatio[ST_COUNT][3] = {{1, 1, 0}, {1, 2, 1}, {1, 1, 1}, {1, 1, 2}, {1, 1, 1}};
			set(fm7::OP_COARSE, kCarRatio[st][d.below(3)]);
			// Several carriers sound louder: a little less each (the chip already
			// divides by their number, est. by ear-less arithmetic).
			// The level by role, measured against the factory voices (a chord of
			// three, tests/test_lot0812d_repliques_gensound.cpp): the lead holds
			// loud, it starts 8 dB lower.
			static const int kCarLevel[ST_COUNT] = {99, 99, 99, 97, 88};
			set(fm7::OP_OUTPUT_LEVEL, kCarLevel[st] - (nCar > 2 ? d.range(4, 8) : 0));
			switch (st) {
				case ST_BASS: setEg(k, op, 99, d.range(35, 60), d.range(20, 40), d.range(55, 75), 99, d.range(70, 92), d.range(60, 85)); break;
				case ST_BELL: setEg(k, op, 99, d.range(25, 40), d.range(18, 30), d.range(30, 45), 99, d.range(40, 70), 0); break;
				case ST_ZAP: setEg(k, op, 99, d.range(35, 50), 30, 60, 99, d.range(60, 85), 0); break;
				case ST_PAD: setEg(k, op, d.range(30, 55), d.range(25, 40), 25, d.range(30, 45), 99, d.range(85, 95), d.range(80, 92)); break;
				default: setEg(k, op, d.range(85, 99), d.range(40, 60), 30, d.range(55, 70), 99, 95, d.range(88, 96)); break;
			}
		}
		else {
			static const int kModRatio[ST_COUNT][5] = {{1, 1, 2, 3, 1}, {3, 5, 7, 1, 2}, {1, 2, 3, 1, 5}, {1, 2, 1, 3, 2}, {1, 2, 3, 1, 2}};
			int r = kModRatio[st][d.below(5)];
			set(fm7::OP_COARSE, r);
			if (st == ST_BELL)  // inharmonic: x3.50, x1.41, x2.76...
				set(fm7::OP_FINE, d.pick({50, 41, 38, 0, 76}));
			static const int kIndex[ST_COUNT][2] = {{62, 84}, {55, 78}, {75, 92}, {45, 70}, {70, 88}};
			set(fm7::OP_OUTPUT_LEVEL, d.range(kIndex[st][0], kIndex[st][1]));
			switch (st) {
				case ST_BASS: setEg(k, op, 99, d.range(45, 70), d.range(25, 45), 70, 99, d.range(0, 45), d.range(0, 40)); break;
				case ST_BELL: setEg(k, op, 99, d.range(30, 50), 25, 40, 99, d.range(30, 60), 0); break;
				case ST_ZAP: setEg(k, op, 99, d.range(55, 75), 40, 70, 99, 0, 0); break;
				case ST_PAD: setEg(k, op, d.range(30, 60), 30, 25, 40, d.range(80, 99), d.range(60, 90), d.range(50, 85)); break;
				default: setEg(k, op, 99, d.range(40, 60), 30, 60, 99, d.range(70, 90), d.range(60, 85)); break;
			}
		}
	}
}

/// MUTATE: around the voice in `k` (the anchor), the index (levels of the
/// modulators), now and then a ratio, the feedback and the fall move a little.
inline void mutateVoice(int st, sgen::Dice& d, float* k) {
	uint8_t car = carrierMask(fm7::clampi(static_cast<int>(k[fm7::PARAM_ALGORITHM]), 0, 31));
	int moved = 0;
	for (int op = 0; op < fm7::kOps; op++) {
		if ((car >> op) & 1)
			continue;
		float& lv = k[fm7::opParam(op, fm7::OP_OUTPUT_LEVEL)];
		if (d.chance(0.6f)) {
			lv = sgen::nudge(d, lv, 0.f, 99.f, 0.08f);
			moved++;
		}
		if (d.chance(0.12f)) {
			static const int kRatios[] = {1, 2, 3, 1, 4};
			k[fm7::opParam(op, fm7::OP_COARSE)] = static_cast<float>(st == ST_BELL ? d.pick({3, 5, 7, 2}) : d.pick(kRatios));
			moved++;
		}
		if (d.chance(0.35f)) {
			float& r2 = k[fm7::opParam(op, fm7::OP_RATE + 1)];
			r2 = sgen::nudge(d, r2, 0.f, 99.f, 0.1f);
			moved++;
		}
	}
	if (d.chance(0.3f) || moved == 0)
		k[fm7::PARAM_FEEDBACK] = sgen::nudge(d, k[fm7::PARAM_FEEDBACK], 0.f, 7.f, 0.2f);
}

}  // namespace gendx7
