#pragma once
// (lot 0812D repliques, G9 of ANALYSE_0712/SYNTHESE.md) GEN / MUTATE of a PPG
// Wave 2.2 sound, drawn in a frame by role (r_digital, proposal 1): the
// wavetable (one of the 16 of the module, never the user file), the place in
// it and the way ENV 1 walks it, the SSM2044 filter, the two envelopes. Written
// into the values of a program (wave22::ParamId); MASTER, BASIS, TTUNE, the
// keyboard mode and the SEMIT of the voices are not touched. Pure C++17.
#include "Panel.hpp"
#include "../SoundGen.hpp"

namespace genppg {

enum Style { ST_PAD, ST_BASS, ST_BELL, ST_LEAD, ST_TEXTURE, ST_COUNT };
constexpr const char* kStyleNames[ST_COUNT] = {"PAD", "BASS", "BELL", "LEAD", "TEXTURE"};

/// The tables of each role (Waves.hpp: 0 Reso Sweep, 1 Sine to Saw, 2 Drawbars,
/// 3 Vowels, 4 Choir, 5 Bell, 6 Glass, 7 Pulse Width, 8 Sync, 9 Hollow, 10
/// Phaser Strings, 11 Alternator, 12 Sub Bass, 13 Grit, 14 Ladder, 15 Wild).
inline const int (&tables(int st))[6] {
	static const int kTables[ST_COUNT][6] = {
		{3, 4, 10, 6, 2, 9}, {12, 1, 0, 8, 13, 14}, {5, 6, 11, 2, 5, 6}, {1, 8, 7, 13, 15, 1}, {15, 11, 0, 3, 13, 14}};
	return kTables[st >= 0 && st < ST_COUNT ? st : 0];
}

inline void genSound(int st, sgen::Dice& d, float* k) {
	using namespace wave22;
	if (st < 0 || st >= ST_COUNT)
		st = ST_PAD;
	auto r = [&](int lo, int hi) { return static_cast<float>(d.range(lo, hi)); };
	k[P_WAVETABLE] = static_cast<float>(tables(st)[d.below(6)]);
	k[P_WAVES_SUB] = 0.f;
	k[P_ENV2_LOUD] = 63.f;
	k[P_SW] = 3.f;
	k[P_MOD_WHEEL] = 0.f;
	k[P_LFO_DELAY] = 0.f;
	k[P_LFO_SHAPE] = 0.f;
	k[P_ATTACK3] = 0.f;
	k[P_DECAY3] = 20.f;
	k[P_ENV3_ATT] = 32.f;
	k[P_UW] = 0.f;
	k[P_DETU] = 0.f;
	k[P_KW] = k[P_KF] = 0.f;
	k[P_KL] = 4.f;
	switch (st) {
		case ST_PAD:
			k[P_WAVES_OSC] = r(10, 50);
			k[P_ENV1_WAVES] = r(15, 40);
			k[P_A1] = r(25, 45), k[P_D1] = r(35, 50), k[P_S1] = r(20, 45), k[P_R1] = r(30, 45);
			k[P_CUTOFF] = r(35, 55), k[P_EMPHASIS] = r(0, 20), k[P_ENV1_VCF] = r(5, 20);
			k[P_A2] = r(20, 40), k[P_D2] = 40.f, k[P_S2] = r(50, 60), k[P_R2] = r(30, 45);
			k[P_DETU] = r(1, 3);
			k[P_LFO_RATE] = r(20, 35);
			break;
		case ST_BASS:
			k[P_WAVES_OSC] = r(0, 30);
			k[P_ENV1_WAVES] = r(20, 45);
			k[P_A1] = 0.f, k[P_D1] = r(15, 28), k[P_S1] = r(0, 15), k[P_R1] = 15.f;
			k[P_CUTOFF] = r(16, 30), k[P_EMPHASIS] = r(10, 35), k[P_ENV1_VCF] = r(20, 40);
			k[P_A2] = 0.f, k[P_D2] = r(20, 35), k[P_S2] = r(45, 60), k[P_R2] = r(8, 15);
			k[P_LFO_RATE] = 40.f;
			break;
		case ST_BELL:
			k[P_WAVES_OSC] = r(0, 40);
			k[P_ENV1_WAVES] = r(10, 30);
			k[P_A1] = 0.f, k[P_D1] = r(30, 45), k[P_S1] = 0.f, k[P_R1] = r(25, 40);
			k[P_CUTOFF] = r(45, 63), k[P_EMPHASIS] = r(0, 15), k[P_ENV1_VCF] = r(0, 15);
			k[P_A2] = 0.f, k[P_D2] = r(32, 45), k[P_S2] = 0.f, k[P_R2] = r(30, 42);
			k[P_LFO_RATE] = 40.f;
			break;
		case ST_LEAD:
			k[P_WAVES_OSC] = r(20, 55);
			k[P_ENV1_WAVES] = r(5, 25);
			k[P_A1] = 0.f, k[P_D1] = r(20, 35), k[P_S1] = r(20, 40), k[P_R1] = 20.f;
			k[P_CUTOFF] = r(36, 54), k[P_EMPHASIS] = r(15, 35), k[P_ENV1_VCF] = r(10, 30);
			k[P_A2] = r(0, 5), k[P_D2] = 30.f, k[P_S2] = r(55, 63), k[P_R2] = r(15, 25);
			k[P_DETU] = r(1, 2);
			k[P_LFO_RATE] = 40.f;
			break;
		default:  // TEXTURE
			k[P_WAVES_OSC] = r(0, 63);
			k[P_ENV1_WAVES] = r(30, 63);
			k[P_A1] = r(30, 55), k[P_D1] = r(40, 55), k[P_S1] = r(10, 50), k[P_R1] = r(35, 50);
			k[P_CUTOFF] = r(40, 58), k[P_EMPHASIS] = r(10, 35), k[P_ENV1_VCF] = r(0, 25);
			k[P_A2] = r(15, 32), k[P_D2] = 40.f, k[P_S2] = r(55, 63), k[P_R2] = r(35, 50);
			k[P_LFO_RATE] = r(10, 40);
			break;
	}
}

/// MUTATE: around the sound in `k` (the anchor), the place in the table and
/// how ENV 1 walks it, the filter, the decay of ENV 1; now and then another
/// table of the role.
inline void mutateSound(int st, sgen::Dice& d, float* k) {
	using namespace wave22;
	int moved = 0;
	struct M {
		int id;
		float p, spread;
	};
	static const M kMoves[] = {{P_WAVES_OSC, 0.6f, 0.10f}, {P_ENV1_WAVES, 0.5f, 0.12f}, {P_CUTOFF, 0.5f, 0.08f},
	                           {P_EMPHASIS, 0.3f, 0.10f}, {P_D1, 0.3f, 0.08f}};
	for (const M& m : kMoves)
		if (d.chance(m.p)) {
			k[m.id] = sgen::nudge(d, k[m.id], kParams[m.id].min, kParams[m.id].max, m.spread);
			moved++;
		}
	if (d.chance(0.12f) || moved == 0)
		k[P_WAVETABLE] = static_cast<float>(tables(st)[d.below(6)]);
}

}  // namespace genppg
