#pragma once
// (2026-12-03, lot 0312 effets) Ten inserts more, appended after PHASER
// (core/Insert.hpp: the numbers saved before do not move; the keys are saved
// anyway), each in the family where the hand looks for it (encoder 1 walks the
// catalogue family by family: core::insertWalk):
//   Dynamics       PULTEC (EQP-1A, the studiofx engine), 1176 (UREI 1176LN),
//                  670 (Fairchild 670)
//   Reverbs        SHIMMER (the 224 with an octave in its loop, Send A's on a track)
//   Space Echo     EP-3 (Maestro Echoplex), DUB (a dub echo on the tempo)
//   Motion         ADT (Abbey Road's artificial double tracking)
//   Filters        SHERMAN (Sherman Filterbank 2)
//   Lo-Fi & Color  BISCUIT (OTO Biscuit)
//   Sound Design   PANHARM (Rossum Panharmonium, a spectral resynthesis)
// What the plugin already had and is not made again (rapports/effets_existants.md):
// Big Muff (FUZZ), Bi-Phase (PHASER), Electric Mistress (FLANGER), Mu-Tron III
// (AUTO WAH), Echorec, MuRF, 224, plate, Grampian (lot v2), Studer (TAPE).
// Each is made on the UI thread the first time it is wanted (sons4::Lazy) and
// kept until the insert goes; until then the insert stays dry (a frame).
// Their settings: X0312_INSERT_SPECS at the end (keys saved by text).
#include "Studio12.hpp"
#include "Echoes12.hpp"
#include "Filters12.hpp"
#include "Shimmer12.hpp"
#include "Panharm.hpp"

namespace ins12 {

enum Place { P_PULTEC, P_1176, P_670, P_SHIMMER, P_EP3, P_DUB, P_ADT, P_SHERMAN, P_BISCUIT, P_PANHARM, kX12Fx };

struct InsertFx {
	sons4::Lazy<Pultec> pultec;
	sons4::Lazy<U1176> u1176;
	sons4::Lazy<Fair670> fair;
	sons4::Lazy<Shimmer> shimmer;
	sons4::Lazy<Ep3> ep3;
	sons4::Lazy<Dub> dub;
	sons4::Lazy<Adt> adt;
	sons4::Lazy<Sherman> sherman;
	sons4::Lazy<Biscuit> biscuit;
	sons4::Lazy<Panharm> panharm;

	template <class F>
	void each(F f) {
		f(P_PULTEC, pultec);
		f(P_1176, u1176);
		f(P_670, fair);
		f(P_SHIMMER, shimmer);
		f(P_EP3, ep3);
		f(P_DUB, dub);
		f(P_ADT, adt);
		f(P_SHERMAN, sherman);
		f(P_BISCUIT, biscuit);
		f(P_PANHARM, panharm);
	}
	/// UI thread: makes what is chosen (by the insert's slot A, the menu).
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
/// than the silences inside its sound (a pre-delay, the time to the echo, an
/// analysis window).
inline float idleSeconds(int p) {
	switch (p) {
		case P_SHIMMER: return 0.3f;   // its pre-delay (120 ms at most)
		case P_EP3: return 1.2f;       // the head at 750 ms (1 s synced)
		case P_DUB: return 4.5f;       // 1 BAR at 60 BPM
		case P_ADT: return 0.1f;
		case P_PANHARM: return 0.8f;   // a window, a slice of 32 hops, the glide
		default: return 0.05f;
	}
}
/// How far over what comes in the wet side may go (core::insertAllow): the
/// PULTEC as the other EQs (never held: a boost is what it is for); +6 dB else.
inline float allow(int p) { return p == P_PULTEC ? 0.f : 2.f; }
/// Brought up when far under what comes in (core::insertLift): none.
inline float lift(int) { return 1.f; }

}  // namespace ins12

/// The ten entries of core::kInsertSpecs (expanded there, after the v2 ones).
#define X0312_INSERT_SPECS                                                                                            \
	{"PULTEC", "PULTEC", "Pultec EQP-1A (program EQ: the low boost and cut trick)", IFAM_DYN, 8,                     \
	 {{"LOWFREQ", "LO FREQ", 2.f, 4, ins12::kLabelsPultecCps},                                                        \
	  {"LOWBOOST", "LO BOOST", 0.35f, 0, nullptr},                                                                    \
	  {"LOWATTEN", "LO ATTEN", 0.2f, 0, nullptr},                                                                     \
	  {"HIGHFREQ", "HI FREQ", 4.f, 7, ins12::kLabelsPultecKcs},                                                       \
	  {"HIGHBOOST", "HI BOOST", 0.25f, 0, nullptr},                                                                   \
	  {"BANDWIDTH", "BANDWDTH", 0.5f, 0, nullptr},                                                                    \
	  {"HIGHATTEN", "HI ATTEN", 0.f, 0, nullptr},                                                                     \
	  {"ATTENSEL", "ATT SEL", 2.f, 3, ins12::kLabelsPultecAtten}},                                                    \
	 {1, 2, 4, 6, 0}},                                                                                                \
	{"UREI1176", "1176", "1176 (UREI FET limiter: 4, 8, 12, 20, ALL)", IFAM_DYN, 5,                                  \
	 {{"INPUT", "INPUT", 0.3f, 0, nullptr},                                                                           \
	  {"OUTPUT", "OUTPUT", 0.5f, 0, kInsertBipolar},                                                                  \
	  {"ATTACK", "ATTACK", 0.5f, 0, nullptr},                                                                         \
	  {"RELEASE", "RELEASE", 0.5f, 0, nullptr},                                                                       \
	  {"RATIO", "RATIO", 0.f, 5, ins12::kLabels1176Ratio}},                                                           \
	 {0, 4, 2, 3, 1}},                                                                                                \
	{"FAIR670", "670", "Fairchild 670 (vari-mu valve compressor, LAT/VERT)", IFAM_DYN, 5,                            \
	 {{"INPUT", "INPUT", 0.4f, 0, nullptr},                                                                           \
	  {"THRESH", "THRESH", 0.25f, 0, nullptr},                                                                        \
	  {"TIME", "TIME", 1.f, 6, ins12::kLabels670Time},                                                                \
	  {"MODE", "MODE", 0.f, 3, ins12::kLabels670Mode},                                                                \
	  {"OUTPUT", "OUTPUT", 0.5f, 0, kInsertBipolar}},                                                                 \
	 {1, 0, 2, 3, 4}},                                                                                                \
	{"SHIMMER", "SHIMMER", "Shimmer (the 224 with an octave in its loop)", IFAM_REVERB, 8,                            \
	 {{"DECAY", "DECAY", 0.5f, 0, nullptr},                                                                           \
	  {"SHIMMER", "SHIMMER", 0.5f, 0, nullptr},                                                                       \
	  {"INTERVAL", "INTERVAL", 0.f, 4, ins12::kLabelsShimmerInterval},                                                \
	  {"TONE", "TONE", 0.55f, 0, nullptr},                                                                            \
	  {"AMOUNT", "AMOUNT", 0.4f, 0, nullptr},                                                                         \
	  {"PREDELAY", "PRE-DLY", 0.1f, 0, nullptr},                                                                      \
	  {"MOD", "MOD", 0.4f, 0, nullptr},                                                                               \
	  {"SPACE", "SPACE", 0.f, 3, ins12::kLabelsShimmerSpace}},                                                        \
	 {0, 1, 2, 4, 3}},                                                                                                \
	{"EP3", "EP-3", "Echoplex EP-3 (sliding head, its preamp)", IFAM_ECHO, 7,                                        \
	 {{"DELAY", "DELAY", 0.45f, 0, nullptr},                                                                          \
	  {"REPEATS", "REPEATS", 0.35f, 0, nullptr},                                                                      \
	  {"ECHO", "ECHO", 0.5f, 0, nullptr},                                                                             \
	  {"PREAMP", "PREAMP", 0.4f, 0, nullptr},                                                                         \
	  {"WOW", "WOW", 0.3f, 0, nullptr},                                                                               \
	  {"AGE", "AGE", 0.3f, 0, nullptr},                                                                               \
	  {"SYNC", "SYNC", 0.f, 6, ins12::kLabelsEp3Sync}},                                                               \
	 {0, 1, 2, 3, 6}},                                                                                                \
	{"DUBECHO", "DUB", "Dub Echo (the big filter in the loop, on the tempo)", IFAM_ECHO, 8,                           \
	 {{"TIME", "TIME", 6.f, core::sfx::kEchoTimes, core::sfx::kEchoTimeNames},                                        \
	  {"FEEDBACK", "FEEDBACK", 0.55f, 0, nullptr},                                                                    \
	  {"FILTER", "FILTER", 0.62f, 0, kInsertBipolar},                                                                 \
	  {"RESO", "RESO", 0.3f, 0, nullptr},                                                                             \
	  {"DRIVE", "DRIVE", 0.3f, 0, nullptr},                                                                           \
	  {"WOBBLE", "WOBBLE", 0.15f, 0, nullptr},                                                                        \
	  {"PING", "PING", 0.5f, 0, nullptr},                                                                             \
	  {"AMOUNT", "AMOUNT", 0.45f, 0, nullptr}},                                                                       \
	 {0, 1, 2, 3, 7}},                                                                                                \
	{"ADT", "ADT", "ADT (Abbey Road double tracking, flange to double)", IFAM_MOTION, 6,                              \
	 {{"DELAY", "DELAY", 0.55f, 0, nullptr},                                                                          \
	  {"WOBBLE", "WOBBLE", 0.35f, 0, nullptr},                                                                        \
	  {"SPEED", "SPEED", 0.35f, 0, nullptr},                                                                          \
	  {"SPREAD", "SPREAD", 0.7f, 0, nullptr},                                                                         \
	  {"TONE", "TONE", 0.7f, 0, nullptr},                                                                             \
	  {"BLEND", "BLEND", 0.8f, 0, nullptr}},                                                                          \
	 {0, 1, 2, 3, 5}},                                                                                                \
	{"SHERMAN", "SHERMAN", "Sherman Filterbank (two screaming filters, driven)", IFAM_FILTER, 8,                     \
	 {{"FREQ", "FREQ", 0.45f, 0, nullptr},                                                                            \
	  {"SPACE", "SPACE", 0.6f, 0, kInsertBipolar},                                                                    \
	  {"RESO", "RESO", 0.55f, 0, nullptr},                                                                            \
	  {"DRIVE", "DRIVE", 0.35f, 0, nullptr},                                                                          \
	  {"ENV", "ENV", 0.65f, 0, kInsertBipolar},                                                                       \
	  {"TYPE", "TYPE", 0.f, 5, ins12::kLabelsShermanType},                                                            \
	  {"ROUTE", "ROUTE", 0.f, 2, ins12::kLabelsShermanRoute},                                                         \
	  {"LFO", "LFO", 0.f, 7, ins12::kLabelsShermanLfo}},                                                              \
	 {0, 2, 3, 4, 5}},                                                                                                \
	{"BISCUIT", "BISCUIT", "Biscuit (OTO: 8 bits cut or inverted, its filter)", IFAM_LOFI, 8,                         \
	 {{"BITS", "BITS", 2.f, ins12::kBiscuitPatterns, ins12::kLabelsBiscuitBits},                                      \
	  {"MODE", "MODE", 0.f, 2, ins12::kLabelsBiscuitMode},                                                            \
	  {"RATE", "RATE", 0.8f, 0, nullptr},                                                                             \
	  {"DRIVE", "DRIVE", 0.3f, 0, nullptr},                                                                           \
	  {"CUTOFF", "CUTOFF", 0.75f, 0, nullptr},                                                                        \
	  {"RESO", "RESO", 0.3f, 0, nullptr},                                                                             \
	  {"FILTER", "FILTER", 0.f, 3, ins12::kLabelsBiscuitFilter},                                                      \
	  {"ENV", "ENV", 0.5f, 0, kInsertBipolar}},                                                                       \
	 {0, 1, 2, 4, 5}},                                                                                                \
	{"PANHARM", "PANHARM", "Panharmonium (spectral resynthesis, 33 voices)", IFAM_DESIGN, 8,                          \
	 {{"VOICES", "VOICES", 6.f, 10, ins12::kLabelsPanVoices},                                                         \
	  {"SLICE", "SLICE", 0.25f, 0, nullptr},                                                                          \
	  {"GLIDE", "GLIDE", 0.2f, 0, nullptr},                                                                           \
	  {"FREEZE", "FREEZE", 0.f, 2, ins12::kLabelsOffOn12},                                                            \
	  {"OCTAVE", "OCTAVE", 2.f, 5, ins12::kLabelsPanOctave},                                                          \
	  {"WAVE", "WAVE", 0.f, 4, ins12::kLabelsPanWave},                                                                \
	  {"FOCUS", "FOCUS", 0.5f, 0, kInsertBipolar},                                                                    \
	  {"FEEDBACK", "FEEDBACK", 0.f, 0, nullptr}},                                                                     \
	 {0, 1, 2, 3, 4}}
