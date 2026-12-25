#pragma once
// (2026-11-23, lot v2 moteurs) Sixteen inserts more, appended after CLIP
// (core/Insert.hpp), each in the family where the hand looks for it (encoder 1
// walks the catalogue family by family: core::insertWalk):
//   Filters        SMILE (QPAS, ORAGE's), MURF (Moogerfooger MuRF)
//   Lo-Fi & Color  RADIO (ORAGE's), BODE (frequency shifter, sidebands, feedback delay)
//   Glitch         GLITCH (Data Bender on the grid, ORAGE's)
//   Reverbs (new)  PLATE, 224, GATED (Send A's), RAINMAKER (Send B's), GRAMPIAN 636
//   Space Echo     ECHOREC (Binson)
//   Dynamics       API 550B, LA-2A, 2254 (ECORCE's studio circuits)
//   Scream & Larsen (new)  SCREAM (Black Polivoks, ORAGE's), LARSEN (feedback)
// Big Muff: already the FUZZ insert's MODEL MUFF; the transient shaper: TRANSIENT.
// Each is made on the UI thread the first time it is wanted (sons4::Lazy) and
// kept until the insert goes; until then the insert stays dry (a frame).
// Their settings: V2_INSERT_SPECS at the end (keys saved by text).
#include "Orage.hpp"
#include "Larsen.hpp"
#include "Reverbs.hpp"
#include "Classics.hpp"
#include "Studio.hpp"
#include "Phaser.hpp"  // (v4 balayage) the phaser of many stages

namespace insv2 {

enum Place {
	P_SMILE, P_MURF, P_RADIO, P_BODE, P_GLITCH, P_PLATE, P_HALL, P_GATED, P_RAIN, P_GRAMPIAN, P_ECHOREC,
	P_API, P_LA2A, P_2254, P_SCREAM, P_LARSEN,
	P_PHASER,  // (v4 balayage) after them: Classic FX, beside the PHASE 90
	kV2Fx
};

/// The 224 with its eight programs (PLATE: its three plates).
struct Hall : Lex {
	Hall() : Lex(false) {}
};

struct InsertFx {
	sons4::Lazy<Smile> smile;
	sons4::Lazy<Murf> murf;
	sons4::Lazy<Radio> radio;
	sons4::Lazy<Bode> bode;
	sons4::Lazy<Glitch> glitch;
	sons4::Lazy<Lex> plate;
	sons4::Lazy<Hall> hall;
	sons4::Lazy<Gated> gated;
	sons4::Lazy<Rain> rain;
	sons4::Lazy<Grampian> grampian;
	sons4::Lazy<Echorec> echorec;
	sons4::Lazy<Api550> api;
	sons4::Lazy<La2a> la2a;
	sons4::Lazy<N2254> neve;
	sons4::Lazy<Scream> scream;
	sons4::Lazy<Larsen> larsen;
	sons4::Lazy<Phaser> phaser;  // (v4 balayage)

	template <class F>
	void each(F f) {
		f(P_SMILE, smile);
		f(P_MURF, murf);
		f(P_RADIO, radio);
		f(P_BODE, bode);
		f(P_GLITCH, glitch);
		f(P_PLATE, plate);
		f(P_HALL, hall);
		f(P_GATED, gated);
		f(P_RAIN, rain);
		f(P_GRAMPIAN, grampian);
		f(P_ECHOREC, echorec);
		f(P_API, api);
		f(P_LA2A, la2a);
		f(P_2254, neve);
		f(P_SCREAM, scream);
		f(P_LARSEN, larsen);
		f(P_PHASER, phaser);
	}
	/// UI thread: makes what is chosen (by the insert's slot A, its slot B, the menu).
	void serviceUi(int chosen, int asked, float sr) {
		each([&](int p, auto& z) { z.service(chosen == p || asked == p, sr); });
	}
	bool ready(int p) {
		bool ok = true;
		each([&](int q, auto& z) {
			if (q == p)
				ok = z.take();
		});
		return ok;
	}
	void setSampleRate(float sr) {
		each([&](int, auto& z) {
			if (z.audio)
				z.audio->setSampleRate(sr);
		});
	}
	void reset(int p) {
		each([&](int q, auto& z) {
			if ((q == p || p < 0) && z.audio)
				z.audio->reset();
		});
	}
	int latency(int p) {
		int n = 0;
		each([&](int q, auto& z) {
			if (q == p && z.audio)
				n = z.audio->latency();
		});
		return n;
	}
	void process(int p, float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		each([&](int k, auto& z) {
			if (k == p && z.audio)
				z.audio->process(l, r, q, mono, c);
		});
	}
};

/// Seconds of nothing in and nothing out before place `p` may sleep: longer
/// than the silences inside its sound (a pre-delay, the gap between two
/// heads, a memory played back).
inline float idleSeconds(int p) {
	switch (p) {
		case P_PLATE:
		case P_HALL:
		case P_GATED: return 0.3f;     // the 224's pre-delay (100 ms at most)
		case P_GRAMPIAN: return 0.2f;
		case P_ECHOREC: return 2.2f;   // the fourth head up to 2 s away
		case P_RAIN: return 6.f;       // its rhythm delay's taps
		case P_GLITCH: return 4.f;     // the Data Bender plays its buffer back
		case P_BODE: return 0.6f;      // its feedback delay
		case P_LARSEN: return 0.3f;
		default: return 0.05f;
	}
}
/// How far over what comes in the wet side may go (core::insertAllow): the EQ
/// as the house's EQ (never held: a boost is what it is for); the leveller
/// and the 2254 +12 dB (their makeup); LARSEN and GLITCH never (a larsen is
/// louder than what feeds it; the bender plays back what came); +6 dB else.
inline float allow(int p) {
	switch (p) {
		case P_API: return 0.f;
		case P_LARSEN:
		case P_GLITCH: return 0.f;
		case P_LA2A: return 2.f;  // (v10 console) GAIN at its top rode the 10 V rail (+11.3 dB, +5.2 dBTP): +6 dB as the others
		case P_2254: return 3.981f;
		default: return 2.f;
	}
}
/// Brought up when far under what comes in (core::insertLift): the narrow
/// outputs (SMILE's pass, MURF's bands) to 6 dB under.
inline float lift(int p) { return p == P_SMILE || p == P_MURF ? 7.943f : 1.f; }

}  // namespace insv2

/// The seventeen entries (v4 balayage: + PHASER) of core::kInsertSpecs (expanded there, after CLIP).
#define V2_INSERT_SPECS                                                                                               \
	{"SMILE", "SMILE", "Smile Pass (the QPAS of ORAGE)", IFAM_FILTER, 5,                                              \
	 {{"FREQ", "FREQ", 0.5f, 0, nullptr},                                                                             \
	  {"Q", "Q", 0.5f, 0, nullptr},                                                                                   \
	  {"RADIATE", "RADIATE", 0.3f, 0, nullptr},                                                                       \
	  {"OUT", "OUT", 0.f, 4, insv2::kLabelsSmileOut},                                                                 \
	  {"SPREAD", "SPREAD", 0.f, 0, nullptr}},                                                                         \
	 {0, 1, 2, 3, 4}},                                                                                                \
	{"MURF", "MURF", "MuRF (8 resonant bands on a pattern, on the tempo)", IFAM_FILTER, 6,                            \
	 {{"PATTERN", "PATTERN", 10.f, insv2::kMurfPatterns, insv2::kLabelsMurfPattern},                                   \
	  {"RATE", "RATE", 1.f, 4, insv2::kLabelsMurfRate},                                                               \
	  {"ENV", "ENV", 0.3f, 0, nullptr},                                                                               \
	  {"RES", "RES", 0.5f, 0, nullptr},                                                                               \
	  {"SHIFT", "SHIFT", 0.5f, 0, kInsertBipolar},                                                                    \
	  {"SPREAD", "SPREAD", 0.f, 0, nullptr}},                                                                         \
	 {0, 1, 2, 3, 4}},                                                                                                \
	{"RADIO", "RADIO", "Radio (a narrow band, hiss, grit: ORAGE's)", IFAM_LOFI, 4,                                    \
	 {{"FREQ", "FREQ", 0.5f, 0, nullptr},                                                                             \
	  {"NOISE", "NOISE", 0.25f, 0, nullptr},                                                                          \
	  {"GRIT", "GRIT", 0.4f, 0, nullptr},                                                                             \
	  {"BAND", "BAND", 0.4f, 0, nullptr}},                                                                            \
	 {0, 1, 2, 3, -1}},                                                                                               \
	{"BODE", "BODE", "Bode Frequency Shifter (sidebands, feedback delay)", IFAM_LOFI, 5,                              \
	 {{"SHIFT", "SHIFT", 0.62f, 0, kInsertBipolar},                                                                   \
	  {"RANGE", "RANGE", 1.f, 3, insv2::kLabelsBodeRange},                                                            \
	  {"SIDE", "SIDE", 1.f, 0, kInsertBipolar},                                                                       \
	  {"FEEDBACK", "FEEDBACK", 0.f, 0, nullptr},                                                                      \
	  {"DELAY", "DELAY", 0.3f, 0, nullptr}},                                                                          \
	 {0, 1, 2, 3, 4}},                                                                                                \
	{"GLITCH", "GLITCH", "Glitch (the Data Bender on Core's grid: ORAGE's)", IFAM_GLITCH, 4,                          \
	 {{"RATE", "RATE", 1.f, 4, insv2::kLabelsGlitchRate},                                                             \
	  {"BEND", "BEND", 0.5f, 0, nullptr},                                                                             \
	  {"BREAK", "BREAK", 0.4f, 0, nullptr},                                                                           \
	  {"CORRUPT", "CORRUPT", 0.f, 0, nullptr}},                                                                       \
	 {0, 1, 2, 3, -1}},                                                                                               \
	{"PLATE", "PLATE", "Plate (the 224's three plates, as Send A)", IFAM_REVERB, 8,                                   \
	 {{"PLATE", "PLATE", 0.f, 3, insv2::kLabelsPlate3},                                                               \
	  {"DECAY", "DECAY", 0.4f, 0, nullptr},                                                                           \
	  {"TONE", "TONE", 0.6f, 0, nullptr},                                                                             \
	  {"PREDELAY", "PRE-DLY", 0.05f, 0, nullptr},                                                                     \
	  {"AMOUNT", "AMOUNT", 0.35f, 0, nullptr},                                                                        \
	  {"BASS", "BASS", 0.4f, 0, nullptr},                                                                             \
	  {"DIFFUSE", "DIFFUSE", 0.8f, 0, nullptr},                                                                       \
	  {"MOD", "MOD", 0.3f, 0, nullptr}},                                                                              \
	 {0, 1, 2, 4, 3}},                                                                                                \
	{"LEX224", "224", "Lexicon 224 (its eight programs, as Send A)", IFAM_REVERB, 8,                                  \
	 {{"PROGRAM", "PROGRAM", 0.f, 8, insv2::kLabelsProgram224},                                                       \
	  {"DECAY", "DECAY", 0.35f, 0, nullptr},                                                                          \
	  {"TONE", "TONE", 0.6f, 0, nullptr},                                                                             \
	  {"PREDELAY", "PRE-DLY", 0.1f, 0, nullptr},                                                                      \
	  {"AMOUNT", "AMOUNT", 0.3f, 0, nullptr},                                                                         \
	  {"BASS", "BASS", 0.4f, 0, nullptr},                                                                             \
	  {"DIFFUSE", "DIFFUSE", 0.7f, 0, nullptr},                                                                       \
	  {"MOD", "MOD", 0.3f, 0, nullptr}},                                                                              \
	 {0, 1, 2, 4, 3}},                                                                                                \
	{"GATEDREV", "GATED", "Gated Reverb (the 224 opened, held, shut)", IFAM_REVERB, 8,                                \
	 {{"TYPE", "TYPE", 0.f, 4, insv2::kLabelsGated4},                                                                 \
	  {"SIZE", "SIZE", 0.5f, 0, nullptr},                                                                             \
	  {"HOLD", "HOLD", 0.35f, 0, nullptr},                                                                            \
	  {"RELEASE", "RELEASE", 0.2f, 0, nullptr},                                                                       \
	  {"THRESH", "THRESH", 0.4f, 0, nullptr},                                                                         \
	  {"TONE", "TONE", 0.6f, 0, nullptr},                                                                             \
	  {"AMOUNT", "AMOUNT", 0.5f, 0, nullptr},                                                                         \
	  {"PREDELAY", "PRE-DLY", 0.f, 0, nullptr}},                                                                      \
	 {0, 1, 2, 3, 6}},                                                                                                \
	{"RAINMAKR", "RAINMAKR", "Rainmaker (rhythm delay and comb: PSY 3/16, METAL ...)", IFAM_REVERB, 8,                \
	 {{"TYPE", "TYPE", 1.f, core::sfx::kRainTypes, core::sfx::kLabelsRainType},                                       \
	  {"SYNC", "SYNC", 2.f, core::sfx::kRainSyncs, core::sfx::kLabelsRainSync},                                       \
	  {"FEEDBACK", "FEEDBACK", 0.5f, 0, kInsertBipolar},                                                              \
	  {"TONE", "TONE", 0.5f, 0, kInsertBipolar},                                                                      \
	  {"PITCH", "PITCH", 0.5f, 0, kInsertBipolar},                                                                    \
	  {"COMBFB", "COMB FB", 0.5f, 0, kInsertBipolar},                                                                 \
	  {"COMBSIZE", "COMB SZ", 0.5f, 0, kInsertBipolar},                                                               \
	  {"AMOUNT", "AMOUNT", 0.45f, 0, nullptr}},                                                                       \
	 {0, 1, 2, 7, 3}},                                                                                                \
	{"GRAMPIAN", "GRAMPIAN", "Grampian 636 (germanium preamp and springs)", IFAM_REVERB, 5,                          \
	 {{"DRIVE", "DRIVE", 0.35f, 0, nullptr},                                                                          \
	  {"REVERB", "REVERB", 0.45f, 0, nullptr},                                                                        \
	  {"TONE", "TONE", 0.55f, 0, nullptr},                                                                            \
	  {"SIZE", "SIZE", 1.f, 3, insv2::kLabelsSize3},                                                                  \
	  {"DRY", "DRY", 1.f, 2, insv2::kLabelsGrampDry}},                                                                \
	 {0, 1, 2, 3, 4}},                                                                                                \
	{"ECHOREC", "ECHOREC", "Echorec (Binson: a drum, four heads, swell)", IFAM_ECHO, 7,                              \
	 {{"TIME", "TIME", 0.45f, 0, nullptr},                                                                            \
	  {"HEADS", "HEADS", 7.f, insv2::kEchorecHeads, insv2::kLabelsEchorecHeads},                                      \
	  {"SWELL", "SWELL", 0.35f, 0, nullptr},                                                                          \
	  {"TONE", "TONE", 0.5f, 0, nullptr},                                                                             \
	  {"WOW", "WOW", 0.25f, 0, nullptr},                                                                              \
	  {"AMOUNT", "AMOUNT", 0.45f, 0, nullptr},                                                                        \
	  {"SYNC", "SYNC", 0.f, 5, insv2::kLabelsEchorecSync}},                                                           \
	 {0, 1, 2, 5, 6}},                                                                                                \
	{"API550B", "API 550B", "API 550B EQ (ECORCE's: four bands, stepped)", IFAM_DYN, 8,                               \
	 {{"LOW", "LOW", 7.f, 11, insv2::kLabelsApiGain},                                                                 \
	  {"LOWFREQ", "LO FREQ", 3.f, 7, insv2::kLabelsApiF0},                                                            \
	  {"LOMID", "LO-MID", 5.f, 11, insv2::kLabelsApiGain},                                                            \
	  {"LOMIDFREQ", "LM FREQ", 3.f, 7, insv2::kLabelsApiF1},                                                          \
	  {"HIMID", "HI-MID", 6.f, 11, insv2::kLabelsApiGain},                                                            \
	  {"HIMIDFREQ", "HM FREQ", 2.f, 7, insv2::kLabelsApiF2},                                                          \
	  {"HIGH", "HIGH", 7.f, 11, insv2::kLabelsApiGain},                                                               \
	  {"HIGHFREQ", "HI FREQ", 3.f, 7, insv2::kLabelsApiF3}},                                                          \
	 {0, 2, 4, 6, 1}},                                                                                                \
	{"LA2A", "LA-2A", "LA-2A Leveler (ECORCE's optical compressor)", IFAM_DYN, 4,                                     \
	 {{"PEAKRED", "PEAK RED", 0.4f, 0, nullptr},                                                                      \
	  {"GAIN", "GAIN", 0.2f, 0, nullptr},                                                                             \
	  {"MODE", "MODE", 0.f, 2, insv2::kLabelsLa2aMode},                                                               \
	  {"EMPHASIS", "EMPHASIS", 0.f, 0, nullptr}},                                                                     \
	 {0, 1, 2, 3, -1}},                                                                                               \
	{"NEVE2254", "2254", "Neve 2254 (ECORCE's compressor and limiter)", IFAM_DYN, 6,                                  \
	 {{"THRESH", "THRESH", 6.f, 16, insv2::kLabelsNThresh},                                                           \
	  {"RATIO", "RATIO", 2.f, 5, insv2::kLabelsNRatio},                                                               \
	  {"RECOVER", "RECOVER", 1.f, 4, insv2::kLabelsNRecover},                                                         \
	  {"MAKEUP", "MAKEUP", 2.f, 11, insv2::kLabelsNMakeup},                                                           \
	  {"LIMIT", "LIMIT", 8.f, 17, insv2::kLabelsNLimit},                                                              \
	  {"LIMITER", "LIMITER", 1.f, 2, insv2::kLabelsOffOn}},                                                           \
	 {0, 1, 3, 4, 2}},                                                                                                \
	{"SCREAM", "SCREAM", "Scream (the Black Polivoks driven: ORAGE's)", IFAM_SCREAM, 5,                               \
	 {{"CUTOFF", "CUTOFF", 0.45f, 0, nullptr},                                                                        \
	  {"RESONANCE", "RESO", 0.7f, 0, nullptr},                                                                        \
	  {"DRIVE", "DRIVE", 0.5f, 0, nullptr},                                                                           \
	  {"MODE", "MODE", 0.f, 2, insv2::kLabelsScreamMode},                                                             \
	  {"ENV", "ENV", 0.65f, 0, kInsertBipolar}},                                                                      \
	 {0, 1, 2, 3, 4}},                                                                                                \
	{"LARSEN", "LARSEN", "Larsen (feedback tuned to Core's key; FEED = the pressure)", IFAM_SCREAM, 6,                \
	 {{"FEED", "FEED", 0.65f, 0, nullptr},                                                                             \
	  {"PITCH", "PITCH", 0.5f, 0, kInsertBipolar},                                                                    \
	  {"MODE", "MODE", 0.f, 3, insv2::kLabelsLarsenMode},                                                             \
	  {"TONE", "TONE", 0.5f, 0, nullptr},                                                                             \
	  {"DRIVE", "DRIVE", 0.4f, 0, nullptr},                                                                           \
	  {"SPREAD", "SPREAD", 0.3f, 0, nullptr}},                                                                        \
	 {0, 1, 2, 3, 4}},                                                                                            \
	{"PHASER", "PHASER", "Phaser (4 to 12 stages: Small Stone, Bi-Phase; synced to the bars)", IFAM_CLASSIC, 7,   \
	 {{"STAGES", "STAGES", 1.f, 4, insv2::kLabelsPhaserStages},                                                   \
	  {"RATE", "RATE", 0.3f, 0, nullptr},                                                                         \
	  {"SYNC", "SYNC", 0.f, 7, insv2::kLabelsPhaserSync},                                                         \
	  {"DEPTH", "DEPTH", 0.7f, 0, nullptr},                                                                       \
	  {"MANUAL", "MANUAL", 0.45f, 0, nullptr},                                                                    \
	  {"COLOR", "COLOR", 0.75f, 0, kInsertBipolar},                                                               \
	  {"SPREAD", "SPREAD", 0.25f, 0, nullptr}},                                                                   \
	 {3, 1, 2, 5, 4}}
