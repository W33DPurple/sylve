#pragma once
// ECORCE — (2026-11-23, v2 styles melo) A MASTER IN A STYLE, drawn by GEN
// (the owner prefers a GEN to a list of presets). Pure C++17, nothing
// allocated, no Rack header (tests/test_v2_styles_melo.cpp).
//
//   New held + a pad of the bottom row   GEN: a master of that style into
//                                        what plays (the scene it came from
//                                        is left: hold an empty scene to keep it)
//   New let go alone                     GEN again in the last style (another seed)
//
// A style starts from the factory master nearest to it (CLUB, PSY LOUD,
// CHILL, DUB, STREAM), sets what makes it that style (the loudness target, the
// clipper of the hard ones, the mono of the bass, the width...) and draws the
// rest in its ranges (the EQ's gains, the glue, the push): two GEN of a style
// are two masters of the same family, never a fixed preset.
//   TEKNO     tribe / tekno / hardtek: loud (-9 LUFS), the low end up, the clipper
//   HARD      hard techno / hardcore: louder (-8), clipped harder, the mids pushed
//   PSY       goa / full-on: -10, bright and wide, the low end tight
//   DARKPSY   -10, darker (the air down), the low mids up
//   HI-TECH   -9, very bright, tight, fast recovery
//   PSYCHILL  -14, warm, wide, the glue gentle
//   AMBIENT   -18, open, wide, hardly limited
//   DOWNTMPO  -13, the low end round, a little vintage (the high cut)
// (v4 balayage, 2026-11-23) A second page (New held + Right; the display says
// the page), after the eight of before (their numbers stay):
//   TRIBE     -9, the low end and the mids up (the acid), clipped
//   HARDTEK   -8, scooped low mids, clipped hard, fast recovery
//   HARDCORE  -7, the loudest and the most clipped, the fastest recovery
//   GOA       -10, brilliant (the high shelf up), wide
//   FULL-ON   -9, the rolling bass and the air up, wide, a little clipped
//   FOREST    -12, dynamic and airy: the glue gentle, wide, hardly clipped
// (lot 0812) Two more on page 2 (the analysis of 07/12: his genres had none):
//   TECHNO    -9, techno of the clubs (TEKNO is tribe / hardtek): the 50 Hz
//             up, the low mids down a little, clipped 1.5, auto recovery
//   MENTAL    -8, mental / acidcore: the 303's bite (3-5 kHz) up, the acid
//             in the centre, the bass in mono under 150 Hz, clipped 3, fast
// (lot 0812I kickbasse) Three more on page 3, named as the rack's genres (the
// analysis of 09/12: ACID and ACIDCORE fell on MENTAL, DUB kept any style):
//   ACIDCORE  -8, the free party's 200 BPM acid: the 303's bite up, the
//             bass in mono under 150 Hz, clipped 4 (HARDCORE stays the most)
//   ACID      -9, acid techno: the 303 in the high mids, the 50 Hz up,
//             clipped 2, auto recovery
//   DUB       -12, dub / dub techno: DUB's master, the low end round, the
//             top rolled off, gentle glue, no clipper
// (corr genres, G27) Four more on page 3, named as the rack's genres (the
// final analysis: JAZZ, CLASSIC, HOUSE, DNB fell on DOWNTMPO / AMBIENT / TECHNO):
//   JAZZ      -14, the CHILL master: no clipper, the glue gentle and slow
//             (the limiter's recovery 800 ms), a little width, the top open
//   CLASSIC   -18, no glue (the LA-2A out): the limiter alone, released slow,
//             no clipper, no bass in mono, the width as it came
//   HOUSE     -9, the CLUB master: the low end up, clipped 1.5, auto recovery
//   DNB       -8, the sub and the top up, clipped 2.5, fast recovery
#include "Params.hpp"

#include <cstdint>

namespace ecorce {
namespace styles {

enum Style { MS_TEKNO, MS_HARD, MS_PSY, MS_DARKPSY, MS_HITECH, MS_PSYCHILL, MS_AMBIENT, MS_DOWNTEMPO,
             // (v4 balayage) the second page
             MS_TRIBE, MS_HARDTEK, MS_HARDCORE, MS_GOA, MS_FULLON, MS_FOREST,
             MS_TECHNO, MS_MENTAL,  // (lot 0812) at the end
             MS_ACIDCORE, MS_ACID, MS_DUB,  // (lot 0812I kickbasse) at the end
             MS_JAZZ, MS_CLASSIC, MS_HOUSE, MS_DNB,  // (corr genres) at the end
             MS_SWING,  // (lot2012 schant) at the end
             MS_FUNK,
             MS_HIPHOP, MS_IDM,
             MS_COUNT };
constexpr int kStylesOld = 8;  // (v4 balayage) the eight of before (page 1)
constexpr const char* kStyleNames[MS_COUNT] = {"TEKNO", "HARD", "PSY", "DARKPSY", "HI-TECH", "PSYCHILL", "AMBIENT", "DOWNTMPO",
                                               "TRIBE", "HARDTEK", "HARDCORE", "GOA", "FULL-ON", "FOREST", "TECHNO", "MENTAL",
                                               "ACIDCORE", "ACID", "DUB",  // (lot 0812I kickbasse)
                                               "JAZZ", "CLASSIC", "HOUSE", "DNB",  // (corr genres)
                                               "SWING",  // (lot2012 schant)
                                               "FUNK", "HIPHOP", "IDM"};

constexpr float DC_TUBE_STYLE = 1.f;  // (lot2012 console2) Chain.hpp DC_TUBE (Styles.hpp does not include the chain)

/// A range a control is drawn in (a stepped control: whole steps).
struct Range {
	int id;
	float lo, hi;
};
struct Recipe {
	int base;              // the factory master it starts from (preset())
	Preset::Set set[10];   // what makes the style ({-1, 0} ends)
	Range draw[8];         // what is drawn ({-1, ...} ends)
};
// The factory masters: 0 CLUB, 1 STREAM, 2 CHILL, 3 PSY LOUD, 4 DUB, 5 VINYL, 6 LIVESAFE, 7 BYPASS.
inline const Recipe& recipe(int s) {
	static const Recipe k[MS_COUNT] = {
		// TEKNO
		{0, {{P_TARGET, -9}, {P_CLIP, 2.f}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {P_CEIL, -1.f}, {-1, 0}},
		 {{P_EQ_G1, 6, 8}, {P_EQ_G4, 5, 7}, {P_GLUE_PEAK, 0.35f, 0.5f}, {P_DRIVE, 11, 13}, {P_EQ_G2, 5, 6}, {-1, 0, 0}}},
		// HARD
		{0, {{P_TARGET, -8}, {P_CLIP, 3.5f}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {P_CEIL, -1.f}, {P_LIM_REC, 1}, {-1, 0}},
		 {{P_EQ_G1, 6, 8}, {P_EQ_G3, 6, 7}, {P_GLUE_PEAK, 0.45f, 0.6f}, {P_DRIVE, 12, 12}, {P_EQ_G4, 5, 6}, {-1, 0, 0}}},
		// PSY
		{3, {{P_TARGET, -10}, {P_CLIP, 1.f}, {P_MONOBASS, 4}, {-1, 0}},
		 {{P_EQ_G4, 6, 8}, {P_EQ_G1, 5, 7}, {P_WIDTH, 1.05f, 1.2f}, {P_GLUE_PEAK, 0.4f, 0.5f}, {P_DRIVE, 10, 12}, {-1, 0, 0}}},
		// DARKPSY ((v10 console, pass 2) the limiter 1 dB lower (8, PSY LOUD's 10 before) and INPUT 1.5 dB
		// (4 before): it came out louder than FULL-ON, -7.6 LUFS against -8.0, with a target 1 LU under its)
		{3, {{P_TARGET, -10}, {P_CLIP, 1.5f}, {P_MONOBASS, 4}, {P_EQ_F2, 2}, {P_INPUT, 1.5f}, {P_LIM_LEVEL, 8}, {-1, 0}},
		 {{P_EQ_G4, 4, 5}, {P_EQ_G2, 6, 7}, {P_EQ_G1, 6, 7}, {P_GLUE_PEAK, 0.4f, 0.55f}, {P_DRIVE, 10, 12}, {-1, 0, 0}}},
		// HI-TECH
		{3, {{P_TARGET, -9}, {P_CLIP, 1.5f}, {P_MONOBASS, 4}, {P_LIM_REC, 0}, {-1, 0}},
		 {{P_EQ_G4, 7, 9}, {P_EQ_G3, 6, 7}, {P_WIDTH, 1.1f, 1.25f}, {P_GLUE_PEAK, 0.35f, 0.5f}, {P_DRIVE, 11, 12}, {-1, 0, 0}}},
		// PSYCHILL
		{2, {{P_TARGET, -14}, {P_MONOBASS, 2}, {-1, 0}},
		 {{P_WIDTH, 1.05f, 1.2f}, {P_GLUE_PEAK, 0.2f, 0.3f}, {P_GLUE_EMPH, 0.2f, 0.4f}, {P_EQ_G4, 5, 6}, {P_EQ_G2, 5, 6}, {P_DRIVE, 6, 8}, {-1, 0, 0}}},
		// AMBIENT
		{2, {{P_TARGET, -18}, {P_MONOBASS, 1}, {P_GLUE_PEAK, 0.15f}, {-1, 0}},
		 {{P_WIDTH, 1.1f, 1.3f}, {P_EQ_G4, 5, 7}, {P_DRIVE, 3, 5}, {-1, 0, 0}}},
		// DOWNTEMPO
		{4, {{P_TARGET, -13}, {P_MONOBASS, 3}, {-1, 0}},
		 {{P_CUT_HI, 8, 10}, {P_EQ_G1, 6, 7}, {P_GLUE_PEAK, 0.3f, 0.4f}, {P_GLUE_EMPH, 0.2f, 0.5f}, {P_DRIVE, 8, 10}, {-1, 0, 0}}},
		// --- (v4 balayage) the second page ---
		// TRIBE
		{0, {{P_TARGET, -9}, {P_CLIP, 2.5f}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {P_CEIL, -1.f}, {-1, 0}},
		 {{P_EQ_G1, 7, 8}, {P_EQ_G3, 6, 7}, {P_GLUE_PEAK, 0.35f, 0.5f}, {P_DRIVE, 11, 12}, {P_EQ_G4, 5, 6}, {-1, 0, 0}}},
		// HARDTEK
		{0, {{P_TARGET, -8}, {P_CLIP, 3.f}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {P_CEIL, -1.f}, {P_LIM_REC, 1}, {-1, 0}},
		 {{P_EQ_G1, 7, 8}, {P_EQ_G2, 4, 5}, {P_EQ_G3, 6, 7}, {P_GLUE_PEAK, 0.45f, 0.55f}, {P_DRIVE, 12, 12}, {-1, 0, 0}}},
		// HARDCORE
		{0, {{P_TARGET, -7}, {P_CLIP, 5.f}, {P_MONOBASS, 4}, {P_GLUE_SCHP, 2}, {P_CEIL, -1.f}, {P_LIM_REC, 0}, {-1, 0}},
		 {{P_EQ_G1, 7, 9}, {P_EQ_G3, 6, 8}, {P_EQ_G4, 6, 7}, {P_GLUE_PEAK, 0.5f, 0.65f}, {P_DRIVE, 12, 12}, {-1, 0, 0}}},
		// GOA ((lot 9) the high shelf +4 or +6 dB, up to +9 before: 5 dB more highs than the mix, 3 more than HI-TECH)
		{3, {{P_TARGET, -10}, {P_CLIP, 1.f}, {P_MONOBASS, 4}, {P_EQ_HISHELF, 1}, {-1, 0}},
		 {{P_EQ_G4, 7, 8}, {P_EQ_G3, 6, 7}, {P_WIDTH, 1.1f, 1.25f}, {P_GLUE_PEAK, 0.35f, 0.45f}, {P_DRIVE, 10, 11}, {-1, 0, 0}}},
		// FULL-ON
		{3, {{P_TARGET, -9}, {P_CLIP, 1.5f}, {P_MONOBASS, 4}, {P_LIM_REC, 1}, {-1, 0}},
		 {{P_EQ_G1, 6, 7}, {P_EQ_G4, 6, 8}, {P_WIDTH, 1.1f, 1.2f}, {P_GLUE_PEAK, 0.4f, 0.55f}, {P_DRIVE, 11, 12}, {-1, 0, 0}}},
		// FOREST
		{1, {{P_TARGET, -12}, {P_CLIP, 0.5f}, {P_MONOBASS, 4}, {-1, 0}},
		 {{P_EQ_G4, 6, 7}, {P_EQ_G2, 4, 5}, {P_WIDTH, 1.1f, 1.3f}, {P_GLUE_PEAK, 0.2f, 0.3f}, {P_GLUE_EMPH, 0.2f, 0.4f}, {P_DRIVE, 6, 9}, {-1, 0, 0}}},
		// --- (lot 0812) at the end ---
		// TECHNO (CLUB's low shelf at 50 Hz; the bass in mono under 120 Hz, the glue's side chain at 90 Hz)
		{0, {{P_TARGET, -9}, {P_CLIP, 1.5f}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {P_CEIL, -1.f}, {P_LIM_REC, 3}, {P_EQ_F1, 2}, {-1, 0}},
		 {{P_EQ_G1, 5, 7}, {P_EQ_G2, 4, 5}, {P_EQ_G4, 5, 6}, {P_GLUE_PEAK, 0.3f, 0.45f}, {P_DRIVE, 10, 12}, {-1, 0, 0}}},
		// MENTAL (the high mids at 3 or 5 kHz, the side chain at 120 Hz, the 2254 back in 100 ms)
		{0, {{P_TARGET, -8}, {P_CLIP, 3.f}, {P_MONOBASS, 4}, {P_GLUE_SCHP, 3}, {P_CEIL, -1.f}, {P_LIM_REC, 0}, {-1, 0}},
		 {{P_EQ_G1, 6, 7}, {P_EQ_F3, 2, 3}, {P_EQ_G3, 6, 8}, {P_EQ_G4, 5, 6}, {P_WIDTH, 0.95f, 1.05f}, {P_GLUE_PEAK, 0.35f, 0.5f}, {P_DRIVE, 11, 12}, {-1, 0, 0}}},
		// --- (lot 0812I kickbasse) at the end ---
		// ACIDCORE (MENTAL's bite, harder: clipped 4, under HARDCORE's 5; the 2254 back fast)
		{0, {{P_TARGET, -8}, {P_CLIP, 4.f}, {P_MONOBASS, 4}, {P_GLUE_SCHP, 3}, {P_CEIL, -1.f}, {P_LIM_REC, 0}, {-1, 0}},
		 {{P_EQ_G1, 7, 8}, {P_EQ_F3, 2, 3}, {P_EQ_G3, 7, 8}, {P_EQ_G4, 5, 6}, {P_WIDTH, 0.95f, 1.05f}, {P_GLUE_PEAK, 0.4f, 0.55f}, {P_DRIVE, 12, 12}, {-1, 0, 0}}},
		// ACID (TECHNO's 50 Hz, the 303 at 3 kHz, clipped 2, auto recovery)
		{0, {{P_TARGET, -9}, {P_CLIP, 2.f}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {P_CEIL, -1.f}, {P_LIM_REC, 3}, {P_EQ_F1, 2}, {P_EQ_F3, 2}, {-1, 0}},
		 {{P_EQ_G1, 5, 7}, {P_EQ_G3, 6, 7}, {P_EQ_G4, 5, 6}, {P_GLUE_PEAK, 0.3f, 0.45f}, {P_DRIVE, 10, 12}, {-1, 0, 0}}},
		// DUB (the factory DUB: its low shelf, the top rolled off; wide, gentle, no clipper)
		{4, {{P_TARGET, -12}, {P_CLIP, 0.f}, {P_MONOBASS, 3}, {-1, 0}},
		 {{P_CUT_HI, 8, 10}, {P_EQ_G1, 6, 8}, {P_WIDTH, 1.0f, 1.15f}, {P_GLUE_PEAK, 0.25f, 0.35f}, {P_GLUE_EMPH, 0.2f, 0.4f}, {P_DRIVE, 7, 9}, {-1, 0, 0}}},
		// --- (corr genres) at the end ---
		// JAZZ (CHILL's master, no clipper, the 2254 back in 800 ms: the glue slow; INPUT +1 dB,
		// CHILL's -2 before: at -21 LUFS in it came out at -16.8, 2.8 LU under its target)
		{2, {{P_TARGET, -14}, {P_CLIP, 0.f}, {P_MONOBASS, 2}, {P_LIM_REC, 2}, {P_INPUT, 1.f}, {-1, 0}},
		 {{P_WIDTH, 1.0f, 1.1f}, {P_GLUE_PEAK, 0.15f, 0.25f}, {P_GLUE_EMPH, 0.1f, 0.3f}, {P_EQ_G4, 5, 6}, {P_DRIVE, 5, 7}, {-1, 0, 0}}},
		// CLASSIC (the LA-2A out, the limiter alone and slow, nothing in mono; INPUT -0.5 dB, CHILL's -2 before: -1.5 LU)
		{2, {{P_TARGET, -18}, {P_CLIP, 0.f}, {P_MONOBASS, 0}, {P_GLUE_IN, 0}, {P_LIM_REC, 2}, {P_WIDTH, 1.f}, {P_INPUT, -0.5f}, {-1, 0}},
		 {{P_EQ_G4, 5, 6}, {P_DRIVE, 2, 4}, {-1, 0, 0}}},
		// HOUSE (CLUB's master: the low end up, clipped 1.5, auto recovery)
		{0, {{P_TARGET, -9}, {P_CLIP, 1.5f}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {P_CEIL, -1.f}, {P_LIM_REC, 3}, {-1, 0}},
		 {{P_EQ_G1, 6, 7}, {P_EQ_G4, 5, 7}, {P_WIDTH, 1.0f, 1.15f}, {P_GLUE_PEAK, 0.3f, 0.45f}, {P_DRIVE, 10, 12}, {-1, 0, 0}}},
		// DNB (the sub and the top up, clipped 2.5, the 2254 back fast)
		{0, {{P_TARGET, -8}, {P_CLIP, 2.5f}, {P_MONOBASS, 4}, {P_GLUE_SCHP, 2}, {P_CEIL, -1.f}, {P_LIM_REC, 0}, {-1, 0}},
		 {{P_EQ_G1, 7, 8}, {P_EQ_G4, 6, 8}, {P_WIDTH, 1.05f, 1.2f}, {P_GLUE_PEAK, 0.4f, 0.55f}, {P_DRIVE, 11, 12}, {-1, 0, 0}}},
		// --- (lot2012 schant) at the end ---
		// SWING (the electro swing: HOUSE's club master, -10, the 30s samples' top and bottom rolled
		// off as a record, the glue's emphasis; it was JAZZ's chill master at -14)
		// (lot2012 console2) its LoCut at 70 Hz left: it took the kick's weight and SWING came out
		// 1.0 LU under its -10 after LEARN (the others 0.2 to 0.9; the DC blocker does the cleaning)
		{0, {{P_TARGET, -10}, {P_CLIP, 1.f}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {P_CEIL, -1.f}, {P_LIM_REC, 3}, {-1, 0}},
		 {{P_EQ_G1, 6, 7}, {P_CUT_HI, 9, 10}, {P_GLUE_EMPH, 0.3f, 0.5f}, {P_WIDTH, 1.0f, 1.1f}, {P_GLUE_PEAK, 0.3f, 0.4f}, {P_DRIVE, 9, 11}, {-1, 0, 0}}},
		// --- (lot2012 console2) at the end ---
		// FUNK (funk, hip-hop: -11, the low end round, the glue slow: the VCA bus compressor at
		// 2:1, 30 ms of attack, auto release, a few dB; the tube circuit into the 2254; no clipper.
		// They fell on HOUSE's -9 and DUB's -12)
		{0, {{P_TARGET, -11}, {P_CLIP, 0.f}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {P_LIM_REC, 2}, {P_GLUE_MODE, 2}, {P_BUS_RATIO, 0}, {P_BUS_ATK, 5}, {P_DRV_TYPE, DC_TUBE_STYLE}, {-1, 0}},
		 {{P_EQ_G1, 6, 7}, {P_EQ_G4, 5, 6}, {P_WIDTH, 1.0f, 1.1f}, {P_BUS_THR, -16.f, -12.f}, {P_GLUE_GAIN, 1.5f, 3.f}, {P_DRIVE, 8, 10}, {-1, 0, 0}}},
		// HIPHOP: centred sub, slow bus attack for the kick and snare, room for the vocal.
		{0, {{P_TARGET, -11}, {P_CLIP, 0.5f}, {P_MONOBASS, 4}, {P_GLUE_SCHP, 2}, {P_LIM_REC, 3}, {P_GLUE_MODE, 2}, {P_BUS_RATIO, 0}, {P_BUS_ATK, 5}, {P_CEIL, -1.f}, {-1, 0}},
		 {{P_EQ_G1, 7, 8}, {P_EQ_G2, 5, 6}, {P_WIDTH, 0.95f, 1.05f}, {P_BUS_THR, -15.f, -12.f}, {P_GLUE_GAIN, 1.f, 2.f}, {P_DRIVE, 7, 9}, {-1, 0, 0}}},
		// IDM: leave transient contrast intact, open stereo field above a mono low end.
		{2, {{P_TARGET, -13}, {P_CLIP, 0.f}, {P_MONOBASS, 2}, {P_GLUE_SCHP, 2}, {P_LIM_REC, 1}, {P_CEIL, -1.f}, {P_INPUT, 1.f}, {-1, 0}},
		 {{P_EQ_G2, 5, 6}, {P_EQ_G4, 6, 7}, {P_WIDTH, 1.1f, 1.25f}, {P_GLUE_PEAK, 0.12f, 0.22f}, {P_DRIVE, 3, 5}, {-1, 0, 0}}},
	};
	return k[s < 0 ? 0 : (s >= MS_COUNT ? MS_COUNT - 1 : s)];
}

/// (lot 2512, machines) What a GEN left alone: every master of a style went through the same
/// circuit, the same glue, no MULTI, the same widths, and only the gains moved (two draws of
/// TEKNO: five knobs of 50 apart). By how loud the style is, on dice of its own: the circuit
/// into the limiter, now and then the VCA bus in the LA-2A's place, MULTI, the widths of the
/// two ends, the dynamic EQ of the harsh ones, the EQ's frequencies a step away. What a
/// recipe sets (FUNK's tube, HIPHOP's VCA) stays; CLASSIC stays bare.
inline void genDetail(int st, uint32_t seed, Settings& out) {
	if (st == MS_CLASSIC)
		return;
	uint32_t s = (seed ^ 0xEC0DE7A1u) * 2654435761u + static_cast<uint32_t>(st) * 0x85EBCA6Bu;
	s = s ? s : 1u;
	auto u = [&s] {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(s >> 8) / 16777216.f;
	};
	auto in = [&u](float lo, float hi) { return lo + (hi - lo) * u(); };
	auto set = [&out](int id, float v) {
		const ParamDef& d = param(id);
		if (stepped(id))
			v = std::floor(v + 0.5f);
		out.v[id] = v < d.min ? d.min : (v > d.max ? d.max : v);
	};
	u();
	const float tgt = out.v[P_TARGET];
	const bool hard = tgt >= -9.5f, soft = tgt <= -12.5f;
	if (out.step(P_DRV_TYPE) == 0) {  // clean, tube, tape, clip, iron, air
		static constexpr float kHard[6] = {0.28f, 0.1f, 0.2f, 0.2f, 0.17f, 0.05f}, kMid[6] = {0.33f, 0.2f, 0.17f, 0.f, 0.17f, 0.13f}, kSoft[6] = {0.42f, 0.13f, 0.25f, 0.f, 0.f, 0.2f};
		const float* w = hard ? kHard : soft ? kSoft : kMid;
		float x = u();
		int k = 0;
		while (k < 5 && x >= w[k])
			x -= w[k++];
		set(P_DRV_TYPE, static_cast<float>(k));
	}
	if (out.on(P_GLUE_IN) && out.step(P_GLUE_MODE) == 0 && u() < 0.3f) {
		set(P_GLUE_MODE, 2.f);
		set(P_BUS_THR, in(-15.f, -11.f));
		set(P_BUS_RATIO, u() < 0.65f ? 0.f : 1.f);
		set(P_BUS_ATK, in(3.f, 5.f));
		set(P_BUS_REL, u() < 0.6f ? 4.f : in(1.f, 2.f));
		set(P_GLUE_GAIN, out.v[P_GLUE_GAIN] + in(0.8f, 1.8f));
	}
	if (u() < 0.3f) {
		set(P_MB_IN, 1.f);
		set(P_MB_DEPTH, in(0.12f, hard ? 0.35f : 0.25f));
		set(P_MB_TIME, in(0.25f, 0.75f));
		set(P_MB_STYLE, in(-0.9f, soft ? -0.2f : 0.2f));
		set(P_MB_LOX, in(1.f, 3.f));
		set(P_MB_HIX, in(0.f, 2.f));
		set(P_MB_LOW, in(-1.f, 1.f));
		set(P_MB_HIGH, in(-1.f, 1.f));
	}
	if (u() < 0.55f) {
		set(P_WID_HI, in(0.95f, soft ? 1.4f : 1.28f));
		set(P_WID_LO, in(0.4f, 1.f));
		set(P_WID_LOX, in(0.f, 2.f));
		set(P_WID_HIX, in(0.f, 3.f));
	}
	if (u() < (hard ? 0.45f : 0.25f)) {
		set(P_DEQ_FREQ, in(0.f, 3.f));
		set(P_DEQ_THR, in(-27.f, -20.f));
		set(P_DEQ_DEPTH, in(1.5f, 4.5f));
	}
	for (int f : {P_EQ_F1, P_EQ_F2, P_EQ_F3, P_EQ_F4})
		if (u() < 0.35f)
			set(f, out.v[f] + (u() < 0.5f ? -1.f : 1.f));
}

/// GEN: a master of style `st` from `seed` into `out` (ENERGY kept as it was).
inline void genMaster(int st, uint32_t seed, Settings& out) {
	const Recipe& r = recipe(st);
	float energy = out.v[P_ENERGY];
	presetInto(r.base, out);
	for (const Preset::Set& x : r.set) {
		if (x.id < 0)
			break;
		out.v[x.id] = x.v;
	}
	uint32_t s = seed * 2654435761u + static_cast<uint32_t>(st) * 0x9E3779B9u + 1u;
	auto unit = [&] {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(s >> 8) / 16777216.f;
	};
	for (const Range& g : r.draw) {
		if (g.id < 0)
			break;
		float v = g.lo + (g.hi - g.lo) * unit();
		if (stepped(g.id))
			v = static_cast<float>(static_cast<int>(v + 0.5f));
		const ParamDef& d = param(g.id);
		out.v[g.id] = v < d.min ? d.min : (v > d.max ? d.max : v);
	}
	genDetail(st, seed, out);
	out.v[P_ENERGY] = energy;
}

}  // namespace styles
}  // namespace ecorce
