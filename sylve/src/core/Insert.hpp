#pragma once
// The insert of the machines (2026-10-25): in the FX tab of FORET, RACINE,
// CANOPEE, ROSEE and BRUME, one place where an effect of the house is put on
// the machine's sound. The effects are the replicas' own engines, copied
// unchanged (make machines-check):
//
//   family      effect           engine                        jacks of the engine
//   ModFX       VIBE             vibe::Engine (Uni-Vibe)        stereo (R IN of the replica)
//               MEMORY           memoryman::Engine (Memory Man) stereo (IN R)
//   Classic FX  DIM 320          sdd320::Engine (Dimension D)   stereo
//               PHASE 90         p90::Engine                    stereo (IN 2)
//               DELAY 2          dm2::Engine (Boss DM-2)        stereo (IN 2)
//   DriveFX     808              drivefx::Screamer x 2          mono: one a side
//               RAT              drivefx::Rat x 2               mono: one a side
//               LP 101           drivefx::LowPass101 x 2        mono: one a side
//   Space Echo  RE-201           re201::Engine                  mono: on the sum, the same on both sides
//
// Then the house effects (2026-11-02, machines/insert/house/: small pieces
// around engines of the plugin, see House.hpp), appended after the replicas':
//   Filters     FILTER           the filters of the ladder, 303, MS-20, Polivoks, SEM, Wasp
//               DJ FILT          virusb::Filter, low pass / high pass on one knob
//               AUTO WAH         virusb::Svf on an envelope follower
//               VOWEL            three virusb::Svf on the formants of A E I O U
//               COMB             a comb with feedback, a synced sweep
//   Rhythm FX   GATE             a trance gate, 14 patterns of 16 steps
//               PUMP             the side-chain pump, from the tempo
//               REPEAT           a beat repeat (a 1 s slice: Big)
//   Lo-Fi       CRUSH            virusb bit and rate reducers
//               FOLD             a wavefolder at 2x
//               RING MOD         ring / AM
//               SHIFTER          a frequency shifter (Hilbert pair)
//               VINYL            databender::Corrupt VINYL, wow, flutter, a tape stop (Big)
//   Chorus &    JUNO CH          juno::Chorus (Juno-106)
//   Space       ENSEMBLE         solina::Ensemble (String Ensemble)
//               SPRING           easel::SpringLine x 2 (Big)
// Then the Dynamics (2026-11-05, sound batch, core/InsertDyn.hpp):
//   Dynamics    COMP             core::dyn::Glue in detail (the MIX: parallel)
//               EQ               a low shelf, a bell, a high shelf
//               LIMIT            a peak limiter looking 1.5 ms ahead
// Then the Downtempo family (2026-11-17, lot Dekel, house/Dekel.hpp):
//   Downtempo   BOUNCE           each attack bounces as a ball, on the tempo (made apart)
//               REVERSE          synced windows played backwards, a crescendo on the beat (made apart)
//               GROWL            the house's FOLD then its VOWEL, the vowel on the tempo or the level
// Then the Voice family (2026-11-17, lot SONS2 voix, house/Voice.hpp):
//   Voice       VOCODER          a channel vocoder (8-32 bands) or a talk box; the modulator from the
//                                voice bus (core/VoiceBus.hpp: another machine, ORAGE's VOX IN) or the
//                                machine itself, the carrier the machine, CANOPEE, a chord, noise
// Then the Rotary family (2026-11-17, lot SONS2, core/InsertLeslie.hpp):
//   Rotary      LESLIE           the rotating speaker: horn and drum apart, SLOW / FAST with inertia
// Then the families of SONS3 / SONS4 (machines/insert/sons3/, sons4/), and
// (2026-11-19, FIX5, machines/insert/fix5/Fix5.hpp):
//   Fuzz & Gate FUZZ             Big Muff, Fuzz Face, Octavia, a starved fuzz (ADAA)
//               HARDGATE         a noise gate / expander: hold, range (gated reverbs)
//   Glitch      SHUFFLE          the slices of Core's grid replayed out of order
// (2026-11-23, lot v1 drives, machines/insert/house/Clip.hpp), a family of
// its own at the end (encoder 1 walks the families in order):
//   Clip & Shape CLIP            the types of drive of core/Drive.hpp: HARD, RECTIFY,
//                                DIGITAL, SHAPER, FUZZ, FOLD, TUBE, STACK (and SOFT),
//                                DRIVE, TONE, LEVEL, TIGHT (a high-pass before)
// (2026-11-23, v1 drives) InsertState also carries the TYPE of the DRIVE of
// what the insert sits on (a FORET track's: InsertState::drive, see there).
// (2026-11-05) MIX under 100 % no longer combs: the dry side waits for the
// wet as long as the effect's own processing delays it (the oversamplers of
// the 808, the RAT, the LP 101, the FILTER and the FOLD, LIMIT's look-ahead:
// insertLatency()), as the LP 101 already did inside. MIX at 100 % is the
// effect as before, sample for sample.
// The synced ones (FILTER's LFO, VOWEL, COMB, GATE, PUMP, REPEAT, RING MOD's
// LFO, BOUNCE, REVERSE, GROWL's LFO) read Push Core's clock (Registry's transport): on its beat when it
// runs, at its tempo when it is stopped.
//
// What a machine does with it (the whole wiring, see PushRacine.hpp):
//   - a core::Insert in its surface; its state (InsertState, a plain struct)
//     in the state of its Undo, in each of its scenes and in its user bank;
//   - at each sample, pre(l, r) where its own effects start and post(l, r)
//     at its very end (post() also moves the fades: call it every sample);
//   - two sub-pages more in its FX tab: draw(canvas, sub), turn(sub, enc,
//     delta, fine) with a keepGesture() of its Undo before;
//   - the patch: write() / read() a line of text under the key "insert".
// With no effect chosen (the default, and every patch saved before) pre()
// and post() return at once: the machine's sound, sample for sample.
//
// The two sub-pages (Device > FX, after the machine's own):
//   INSERT    encoder 1 = the effect (none, then family after family; line 1
//             names the family, line 2 the effect), 2 = MIX (dry / wet, 100 %
//             = the pedal as it is), 3 = POSITION (PRE: before the machine's
//             own effects, its echo and reverb take the insert's sound; POST:
//             after them, at the output), 4-8 = the effect's five main
//             settings;
//   INSERT 2  encoders 1-8 = all its settings (eight at most), short names.
// A change of effect or of position fades out over 5 ms, swaps, and fades in:
// no click. The engine taken is reset (its echoes do not come back from the
// last time it played).
// (v10 console) The 8 effects that clicked all the same (TAPE, LIMIT, API 550B,
// 2254, LP 101, FILTER, PITCH, MB DRIVE; 11 to 16 of the 69 one notch at a time
// in BRUME and FRICHE, RACINE's INSERT type): the dry side, late by the
// effect's latency, jumped to the sound as it comes when the effect went (and
// read an emptied line when it came, or after a flush). Now the late dry is
// crossfaded with the dry as it comes (lagW) before the swap and after it, the
// new engine runs on the sound for its latency and a few ms (hold, its cold
// start) before its wet side fades in, and a flush keeps the dry line.
//
// Every engine exists once in each insert, made with it (never on the audio
// thread); only the one chosen runs: about 70 kB in all (and the house's
// Small). The Space Echo is the exception: its tape is 16 MB, so it is made
// only when it is chosen, on the UI thread (serviceUi(), called at each frame
// by the insert's label on the panel), and kept; until it is there (a frame)
// the insert stays dry. The house's Big (REPEAT, VINYL, SPRING) the same way.
// Memory and processor: tests/test_insert.cpp.
#include "Shared.hpp"
#include "Drive.hpp"  // (2026-11-23, v1 drives) the types of drive
#include "Families.hpp"  // (2026-12-24, familles) the walk of encoder 1, FILTER+'s models
#include "InsertBand.hpp"  // (corr console, A6) BAND of slot B
#include "../machines/insert/modfx/MemoryMan.hpp"
#include "../machines/insert/modfx/Vibe.hpp"
#include "../machines/orage/drivefx/LowPass101.hpp"
#include "../machines/orage/drivefx/Rat.hpp"
#include "../machines/orage/drivefx/Screamer.hpp"
#include "../machines/orage/effects/Delay.hpp"
#include "../machines/orage/effects/Dimension.hpp"
#include "../machines/orage/effects/Phaser.hpp"
#include "../machines/orage/spaceecho/SpaceEcho.hpp"
#include "../machines/insert/house/House.hpp"
#include "../machines/insert/house/FilterPlus.hpp"  // (corr console, A5) FILTER+
#include "InsertDyn.hpp"
#include "InsertDeEss.hpp"  // (lot 1212 jointures) DE-ESS
#include "FbGuard.hpp"
#include "../machines/insert/house/Voice.hpp"  // (SONS2 voix) VOCODER
#include "HarmonyLink.hpp"  // (SONS2 voix) the chord of the VOCODER's CHORD carrier
#include "VoiceBus.hpp"     // (SONS2 voix) the modulator and the carrier from another machine
#include "../theory/Theory.hpp"
#include "InsertLeslie.hpp"
#include "../machines/insert/sons3/Sons3.hpp"  // (2026-11-17, SONS3) the Sound Design family
#include "../machines/insert/fix5/Fix5.hpp"  // (2026-11-19, FIX5) Fuzz & Gate, Glitch
#include "../machines/insert/sons4/Sons4.hpp"  // (2026-11-18, SONS4) Motion, Pitch, Mix Tools, Tape & Amp, Sync Delays
#include "../machines/insert/v2/V2.hpp"  // (2026-11-23, lot v2 moteurs) sixteen more, Reverbs, Scream & Larsen
#include "../machines/insert/x0312/X0312.hpp"  // (2026-12-03, lot 0312 effets) ten more: PULTEC .. PANHARM
#include "../machines/insert/x1512/X1512.hpp"  // (lot1512 effets) MORPH, SPLIT, DYN EQ, EXCITER, REV DLY
#include "../machines/insert/x2412/X2412.hpp"  // (lot 2412) ERBE, SPACE ST
#include "../machines/insert/x2412b/X2412b.hpp"  // (lot 2412) XONE, MIST, BLACKHL, MICROLP, GENLOSS, ECHOPHN
#include "../machines/insert/x2512/X2512.hpp"  // (lot 2512) STRETCH, WEARLOOP, MEMDRIFT, TARECHO, DUOSHIFT, BIASTUBE
#include "../machines/insert/x2512b/X2512b.hpp"  // (lot 2512b) NONLIN, ROOM 250, GRISTLE, RES EQ, CODEC, PLL
#include "../machines/insert/x2512c/X2512c.hpp"  // (lot 2512c) CHAINSAW .. FORMANT
#include "../machines/insert/x2612/X2612.hpp"  // (lot 6, effets) FLIPDYN .. BITSEQ
#include "../machines/insert/x2812/X2812.hpp"  // (lot 2812, effets) ORBIT3D, CLEANUP
#include "../machines/insert/x0812h/Guitar.hpp"  // (2026-12-09, lot 0812H entree) GTR AMP, GTR CAB, GTR GATE

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <cstring>
#include <memory>
#include <chrono>  // (lot1512 effets) when the INSERT page was last drawn

namespace core {

// --- the effects ------------------------------------------------------------------------
/// The effects, family after family (the order of encoder 1 and of the menu).
/// Saved by key, never by number.
/// New effects go at the end, family by family (encoder 1 walks this order).
enum InsertFx : uint8_t {
	IFX_NONE, IFX_VIBE, IFX_MEMORY, IFX_DIM, IFX_P90, IFX_DM2, IFX_808, IFX_RAT, IFX_LP101, IFX_RE201,
	// the house's (2026-11-02)
	IFX_FILTER, IFX_DJ, IFX_WAH, IFX_VOWEL, IFX_COMB,
	IFX_GATE, IFX_PUMP, IFX_REPEAT,
	IFX_CRUSH, IFX_FOLD, IFX_RING, IFX_SHIFT, IFX_VINYL,
	IFX_JUNO, IFX_ENSEMBLE, IFX_SPRING,
	// the Dynamics (2026-11-05)
	IFX_COMP, IFX_EQ, IFX_LIMIT,
	// the Downtempo (2026-11-17, lot Dekel)
	IFX_BOUNCE, IFX_REVERSE, IFX_GROWL,
	// the Voice (2026-11-17, lot SONS2 voix)
	IFX_VOCODER,
	// the Rotary (2026-11-17, lot SONS2)
	IFX_LESLIE,
	// the Sound Design (2026-11-17, lot SONS3, machines/insert/sons3/)
	IFX_CONV, IFX_MBDRIVE, IFX_SPECTRAL, IFX_KEYRES, IFX_GRAINS,
	// (2026-11-18, lot SONS4, machines/insert/sons4/)
	IFX_TREMOLO, IFX_FLANGER, IFX_PITCH, IFX_TRANSIENT, IFX_MULTIBAND, IFX_WIDTH, IFX_TAPE, IFX_AMP, IFX_SYNCDLY, IFX_GRAINDLY,
	// (2026-11-19, FIX5, machines/insert/fix5/)
	IFX_FUZZ, IFX_HARDGATE, IFX_SHUFFLE,
	// (2026-11-23, lot v1 drives, machines/insert/house/Clip.hpp)
	IFX_CLIP,
	// (2026-11-23, lot v2 moteurs, machines/insert/v2/): placed in their families by
	// insertWalk() (encoder 1), whatever their number
	IFX_SMILE, IFX_MURF, IFX_RADIO, IFX_BODE, IFX_GLITCH, IFX_PLATE, IFX_LEX224, IFX_GATEDREV, IFX_RAIN, IFX_GRAMPIAN,
	IFX_ECHOREC, IFX_API550, IFX_LA2A, IFX_N2254, IFX_SCREAM, IFX_LARSEN,
	IFX_PHASER,  // (2026-11-23, lot v4 balayage) insert/v2/Phaser.hpp, in Classic FX
	// (2026-12-03, lot 0312 effets, machines/insert/x0312/): in their families by insertWalk()
	IFX_PULTEC, IFX_1176, IFX_670, IFX_SHIMMER, IFX_EP3, IFX_DUB, IFX_ADT, IFX_SHERMAN, IFX_BISCUIT, IFX_PANHARM,
	// (2026-12-09, lot 0812H entree, machines/insert/x0812h/): the Guitar family
	IFX_GTRAMP, IFX_GTRCAB, IFX_GTRGATE,
	// (lot 1212 jointures, core/InsertDeEss.hpp): in Dynamics by insertWalk()
	IFX_DEESS,
	// (corr console, A5, machines/insert/house/FilterPlus.hpp): in Filters by insertWalk()
	IFX_FPLUS,
	// (lot1512 effets, machines/insert/x1512/): in their families by insertWalk()
	IFX_MORPH, IFX_SPLIT, IFX_DYNEQ, IFX_EXCITER, IFX_REVDLY,
	// (lot 2412, machines/insert/x2412/): in Reverbs by insertWalk()
	IFX_ERBE, IFX_SPACEST,
	// (lot 2412, machines/insert/x2412b/): in their families by insertWalk()
	IFX_XONE, IFX_MIST, IFX_BLACKHL, IFX_MICROLP, IFX_GENLOSS, IFX_ECHOPHN,
	// (lot 2512, machines/insert/x2512/)
	IFX_STRETCH, IFX_WEARLOOP, IFX_MEMDRIFT, IFX_TARECHO, IFX_DUOSHIFT, IFX_BIASTUBE,
	// (lot 2512b, machines/insert/x2512b/)
	IFX_NONLIN, IFX_ROOM250, IFX_GRISTLE, IFX_RESEQ, IFX_CODEC, IFX_PLL,
	// (lot 2512c, machines/insert/x2512c/)
	IFX_CHAINSAW, IFX_UNSTABLE, IFX_VARICLK, IFX_HOSE, IFX_HAMMER, IFX_SUBWOOF, IFX_DISPERSE, IFX_SPECDLY, IFX_FLYBY, IFX_TIMEBEND, IFX_FORMANT,
	// (lot 6, effets, machines/insert/x2612/)
	IFX_FLIPDYN, IFX_LASTBAR, IFX_TENSION, IFX_REEL, IFX_SWEEPSYN, IFX_TRIECHO, IFX_DIVE, IFX_BITSEQ,
	// (lot 2812, effets, machines/insert/x2812/)
	IFX_ORBIT, IFX_CLEANUP,
	IFX_COUNT
};
static_assert(IFX_PULTEC - IFX_SMILE == insv2::kV2Fx, "the v2 inserts: one entry each");
static_assert(IFX_GTRAMP - IFX_PULTEC == ins12::kX12Fx, "the inserts of lot 0312: one entry each");
static_assert(IFX_DEESS - IFX_GTRAMP == insgtr::kGtrFx, "the inserts of lot 0812H: one entry each");
static_assert(IFX_FPLUS - IFX_DEESS == 1, "the inserts of lot 1212: one entry each");
static_assert(IFX_MORPH - IFX_FPLUS == 1, "(corr console) FILTER+: one entry");
static_assert(IFX_ERBE - IFX_MORPH == ins15::kX15Fx, "(lot1512 effets) the inserts of the lot: one entry each");
static_assert(IFX_XONE - IFX_ERBE == ins24::kX24Fx, "(lot 2412) the inserts of the lot: one entry each");
static_assert(IFX_STRETCH - IFX_XONE == ins25::kX25Fx, "(lot 2412) the six of x2412b: one entry each");
static_assert(IFX_NONLIN - IFX_STRETCH == ins26::kX26Fx, "(lot 2512) the six of x2512: one entry each");
static_assert(IFX_CHAINSAW - IFX_NONLIN == ins27::kX27Fx, "(lot 2512b) the six of x2512b: one entry each");
static_assert(IFX_FLIPDYN - IFX_CHAINSAW == ins28::kX28Fx, "(lot 2512c) the eleven of x2512c: one entry each");
static_assert(IFX_ORBIT - IFX_FLIPDYN == ins29::kX29Fx, "(lot 6, effets) the eight of x2612: one entry each");
static_assert(IFX_COUNT - IFX_ORBIT == ins30::kX30Fx, "(lot 2812, effets) the two of x2812: one entry each");
enum InsertFamily : uint8_t { IFAM_NONE, IFAM_MODFX, IFAM_CLASSIC, IFAM_DRIVE, IFAM_ECHO, IFAM_FILTER, IFAM_RHYTHM, IFAM_LOFI, IFAM_SPACE, IFAM_DYN, IFAM_DOWNTEMPO,
                              IFAM_VOICE, IFAM_ROTARY, IFAM_DESIGN, IFAM_MOTION, IFAM_PITCH, IFAM_MIXTOOLS, IFAM_TAPEAMP, IFAM_DELAYS,
                              IFAM_FUZZGATE, IFAM_GLITCH, IFAM_CLIP, IFAM_REVERB, IFAM_SCREAM, IFAM_GUITAR, IFAM_COUNT };
constexpr const char* kInsertFamilyNames[IFAM_COUNT] = {"None", "ModFX", "Classic FX", "DriveFX", "Space Echo",
                                                        "Filters", "Rhythm FX", "Lo-Fi & Color", "Chorus & Space", "Dynamics", "Downtempo",
                                                        "Voice", "Rotary", "Sound Design", "Motion", "Pitch", "Mix Tools", "Tape & Amp", "Sync Delays",
                                                        "Fuzz & Gate", "Glitch", "Clip & Shape", "Reverbs", "Scream & Larsen", "Guitar"};
constexpr const char* kInsertFamilyShort[IFAM_COUNT] = {"INSERT", "MODFX", "CLASSIC", "DRIVEFX", "ECHO", "FILTERS", "RHYTHM", "LO-FI", "SPACE", "DYNAMICS", "DOWNTEMP",
                                                        "VOICE", "ROTARY", "DESIGN", "MOTION", "PITCH", "MIXTOOLS", "TAPE+AMP", "DELAYS",
                                                        "FUZZGATE", "GLITCH", "CLIP", "REVERBS", "SCREAM", "GUITAR"};
/// The effects that need the house's Big (made on the UI thread).
inline bool insertNeedsBig(int f) { return f == IFX_REPEAT || f == IFX_VINYL || f == IFX_SPRING; }
constexpr int kInsertParams = 8;  // settings of an effect, at most
constexpr int kInsertMain = 5;    // on encoders 4-8 of INSERT
constexpr int kInsertPages = 2;   // INSERT, INSERT 2
enum InsertPos : uint8_t { INS_PRE, INS_POST };

struct InsertParam {
	const char* key;            // saved
	const char* name;           // <= 8 characters, the display
	float def;                  // a continuous setting: 0..1; a switch: its position
	uint8_t steps;              // 0 = continuous 0..1, n = a switch of n positions
	const char* const* labels;  // the switch's positions (<= 8 characters)
};
struct InsertSpec {
	const char* key;       // saved: "VIBE"
	const char* name;      // the display: "VIBE"
	const char* longName;  // the menu: "Vibe (Uni-Vibe)"
	uint8_t family;
	uint8_t count;         // settings
	InsertParam p[kInsertParams];
	int8_t main[kInsertMain];  // the settings on encoders 4-8 of INSERT, -1 = none
};

constexpr const char* kLabelsChorusVibrato[] = {"CHORUS", "VIBRATO"};
constexpr const char* kLabelsDimMode[] = {"1", "2", "3", "4", "1+3", "1+4", "2+3", "2+4"};
/// The buttons of the Dimension D (bit 0 = button 1): one, or one of 1-2 with one of 3-4.
constexpr int kDimMasks[8] = {1, 2, 4, 8, 5, 9, 6, 10};
constexpr const char* kLabelsStereoMono[] = {"STEREO", "MONO"};
constexpr const char* kLabelsLogo[] = {"SCRIPT", "BLOCK"};
constexpr const char* kLabelsPoles[] = {"2-POLE", "4-POLE"};
constexpr const char* kLabelsEnv[] = {"SMOOTH", "FAST"};
constexpr const char* kLabelsRe201Mode[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "RVB"};
constexpr const char* kLabelsSlope[] = {"12 DB", "24 DB"};
/// The `labels` of a continuous setting read around its centre: "-40%" .. "+100%".
constexpr const char* kInsertBipolar[] = {"+/-"};

/// The settings and their defaults are those of the replicas' panels (the
/// Dimension D at mode 2, its OFF being the insert's "none").
constexpr InsertSpec kInsertSpecs[IFX_COUNT] = {
	{"NONE", "--", "None", IFAM_NONE, 0, {}, {-1, -1, -1, -1, -1}},
	{"VIBE", "VIBE", "Vibe (Uni-Vibe)", IFAM_MODFX, 4,
	 {{"SPEED", "SPEED", 0.3f, 0, nullptr},
	  {"INTENSITY", "INTENS", 0.6f, 0, nullptr},
	  {"MODE", "MODE", 0.f, 2, kLabelsChorusVibrato},
	  {"VOLUME", "VOLUME", 0.72f, 0, nullptr}},
	 {0, 1, 2, 3, -1}},
	{"MEMORY", "MEMORY", "Memory Delay (Deluxe Memory Man)", IFAM_MODFX, 6,
	 {{"DELAY", "DELAY", 0.5f, 0, nullptr},
	  {"FEEDBACK", "FEEDBACK", 0.35f, 0, nullptr},
	  {"BLEND", "BLEND", 0.4f, 0, nullptr},
	  {"DEPTH", "DEPTH", 0.f, 0, nullptr},
	  {"LEVEL", "LEVEL", 0.f, 0, nullptr},
	  {"MODE", "MODE", 0.f, 2, kLabelsChorusVibrato}},
	 {0, 1, 2, 3, 4}},
	{"DIM320", "DIM 320", "Dimension 320 (SDD-320)", IFAM_CLASSIC, 2,
	 {{"MODE", "MODE", 1.f, 8, kLabelsDimMode},
	  {"INPUT", "INPUT", 0.f, 2, kLabelsStereoMono}},
	 {0, 1, -1, -1, -1}},
	{"PHASE90", "PHASE 90", "Phase 90", IFAM_CLASSIC, 2,
	 {{"SPEED", "SPEED", 0.5f, 0, nullptr},
	  {"LOGO", "LOGO", 0.f, 2, kLabelsLogo}},
	 {0, 1, -1, -1, -1}},
	{"DELAY2", "DELAY 2", "Delay 2 (DM-2)", IFAM_CLASSIC, 3,
	 {{"RATE", "RATE", 0.5f, 0, nullptr},
	  {"INTENSITY", "INTENS", 0.3f, 0, nullptr},
	  {"ECHO", "ECHO", 0.5f, 0, nullptr}},
	 {0, 1, 2, -1, -1}},
	{"SCREAMER", "808", "Screamer 808", IFAM_DRIVE, 3,
	 {{"DRIVE", "DRIVE", 0.5f, 0, nullptr},
	  {"TONE", "TONE", 0.5f, 0, nullptr},
	  {"LEVEL", "LEVEL", 0.9f, 0, nullptr}},
	 {0, 1, 2, -1, -1}},
	{"RAT", "RAT", "Rat", IFAM_DRIVE, 3,
	 {{"DISTORTION", "DIST", 0.5f, 0, nullptr},
	  {"FILTER", "FILTER", 0.3f, 0, nullptr},
	  {"VOLUME", "VOLUME", 0.7f, 0, nullptr}},
	 {0, 1, 2, -1, -1}},
	{"LP101", "LP 101", "LowPass 101", IFAM_DRIVE, 7,
	 {{"CUTOFF", "CUTOFF", 0.5f, 0, nullptr},
	  {"RESONANCE", "RESO", 0.f, 0, nullptr},
	  {"AMOUNT", "ENV AMT", 0.f, 0, nullptr},
	  {"DRIVE", "DRIVE", 1.f / 3.f, 0, nullptr},
	  {"MIX", "MIX", 1.f, 0, nullptr},
	  {"POLES", "POLES", 1.f, 2, kLabelsPoles},
	  {"SPEED", "ENV", 0.f, 2, kLabelsEnv}},
	 {0, 1, 2, 3, 4}},
	{"RE201", "RE-201", "Space Echo 201", IFAM_ECHO, 8,
	 {{"MODE", "MODE", 4.f, 12, kLabelsRe201Mode},
	  {"RATE", "RATE", 0.5f, 0, nullptr},
	  {"INTENSITY", "INTENS", 0.3f, 0, nullptr},
	  {"ECHO", "ECHO", 0.5f, 0, nullptr},
	  {"REVERB", "REVERB", 0.5f, 0, nullptr},
	  {"BASS", "BASS", 0.5f, 0, nullptr},
	  {"TREBLE", "TREBLE", 0.5f, 0, nullptr},
	  {"INSTRUMENT", "INPUT", 0.5f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	// --- the house's (2026-11-02): the defaults are heard at once, on the beat ---
	{"FILTER", "FILTER", "Filter Box (Ladder, 303, MS-20, Polivoks, SEM, Wasp)", IFAM_FILTER, 8,
	 {{"CUTOFF", "CUTOFF", 0.6f, 0, nullptr},
	  {"RESONANCE", "RESO", 0.35f, 0, nullptr},
	  {"MODEL", "MODEL", 0.f, housefx::kModels, housefx::kLabelsModel},
	  {"ENV", "ENV", 0.5f, 0, kInsertBipolar},
	  {"RATE", "RATE", 4.f, housefx::kSyncCount, housefx::kLabelsSync},
	  {"DEPTH", "DEPTH", 0.f, 0, nullptr},
	  {"SHAPE", "SHAPE", 0.f, housefx::kWaves, housefx::kLabelsWave},
	  {"DRIVE", "DRIVE", 0.2f, 0, nullptr}},
	 {0, 1, 2, 3, 5}},
	{"DJFILTER", "DJ FILT", "DJ Filter (low pass / high pass)", IFAM_FILTER, 3,
	 {{"FILTER", "FILTER", 0.3f, 0, kInsertBipolar},
	  {"RESONANCE", "RESO", 0.3f, 0, nullptr},
	  {"SLOPE", "SLOPE", 1.f, 2, kLabelsSlope}},
	 {0, 1, 2, -1, -1}},
	{"AUTOWAH", "AUTO WAH", "Auto-Wah (envelope filter)", IFAM_FILTER, 8,
	 {{"SENS", "SENS", 0.6f, 0, nullptr},
	  {"FREQ", "FREQ", 0.25f, 0, nullptr},
	  {"RANGE", "RANGE", 0.7f, 0, nullptr},
	  {"RESONANCE", "RESO", 0.6f, 0, nullptr},
	  {"MODE", "MODE", 1.f, 3, housefx::kLabelsWahMode},
	  {"ATTACK", "ATTACK", 0.2f, 0, nullptr},
	  {"RELEASE", "RELEASE", 0.35f, 0, nullptr},
	  {"DIRECTION", "DIR", 0.f, 2, housefx::kLabelsDir}},
	 {0, 1, 2, 3, 4}},
	{"VOWEL", "VOWEL", "Vowel Filter (A E I O U)", IFAM_FILTER, 6,
	 {{"VOWEL", "VOWEL", 0.f, 0, nullptr},
	  {"SHIFT", "SHIFT", 0.5f, 0, kInsertBipolar},
	  {"RESONANCE", "RESO", 0.5f, 0, nullptr},
	  {"RATE", "RATE", 5.f, housefx::kSyncCount, housefx::kLabelsSync},
	  {"DEPTH", "DEPTH", 0.5f, 0, nullptr},
	  {"ENV", "ENV", 0.5f, 0, kInsertBipolar}},
	 {0, 1, 2, 4, 3}},
	{"COMB", "COMB", "Comb Filter (resonator, flanger)", IFAM_FILTER, 6,
	 {{"FREQ", "FREQ", 0.5f, 0, nullptr},
	  {"FEEDBACK", "FEEDBACK", 0.85f, 0, kInsertBipolar},
	  {"DAMP", "DAMP", 0.3f, 0, nullptr},
	  {"RATE", "RATE", 4.f, housefx::kSyncCount, housefx::kLabelsSync},
	  {"DEPTH", "DEPTH", 0.f, 0, nullptr},
	  {"SPREAD", "SPREAD", 0.2f, 0, nullptr}},
	 {0, 1, 2, 4, 3}},
	{"GATE", "GATE", "Trance Gate (patterns on the tempo)", IFAM_RHYTHM, 5,
	 {{"PATTERN", "PATTERN", 5.f, housefx::kGatePatterns, housefx::kLabelsGatePattern},
	  {"RATE", "RATE", 2.f, 6, housefx::kLabelsGateRate},
	  {"DEPTH", "DEPTH", 1.f, 0, nullptr},
	  {"LENGTH", "LENGTH", 0.6f, 0, nullptr},
	  {"SMOOTH", "SMOOTH", 0.3f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	{"PUMP", "PUMP", "Pump (side-chain on the tempo)", IFAM_RHYTHM, 5,
	 {{"RATE", "RATE", 2.f, 5, housefx::kLabelsPumpRate},
	  {"DEPTH", "DEPTH", 0.7f, 0, nullptr},
	  {"RELEASE", "RELEASE", 0.6f, 0, nullptr},
	  {"CURVE", "CURVE", 0.5f, 0, kInsertBipolar},
	  {"OFFSET", "OFFSET", 0.f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	{"REPEAT", "REPEAT", "Beat Repeat (stutter on the tempo)", IFAM_RHYTHM, 7,
	 {{"GRID", "GRID", 5.f, 7, housefx::kLabelsGrid},
	  {"INTERVAL", "INTERVAL", 0.f, 5, housefx::kLabelsInterval},
	  {"OFFSET", "OFFSET", 0.5f, 0, nullptr},
	  {"GATE", "GATE", 0.5f, 0, nullptr},
	  {"CHANCE", "CHANCE", 1.f, 0, nullptr},
	  {"DECAY", "DECAY", 0.f, 0, nullptr},
	  {"PITCH", "PITCH", 0.f, 0, nullptr}},
	 {0, 1, 3, 4, 5}},
	{"CRUSH", "CRUSH", "Bit Crusher (bits, sample rate)", IFAM_LOFI, 5,
	 {{"BITS", "BITS", 0.5f, 0, nullptr},
	  {"RATE", "DOWNSMP", 0.3f, 0, nullptr},  // (v1 cohérence) ORAGE's word for the same thing
	  {"DRIVE", "DRIVE", 0.2f, 0, nullptr},
	  {"TONE", "TONE", 0.8f, 0, nullptr},
	  {"MODEL", "MODEL", 0.f, sons4::kVintageModels, sons4::kLabelsVintage}},  // (2026-11-18, SONS4) FREE = as before
	 {0, 1, 2, 3, 4}},
	{"FOLD", "FOLD", "Wavefolder (west coast)", IFAM_LOFI, 5,
	 {{"FOLD", "FOLD", 0.4f, 0, nullptr},
	  {"SYMMETRY", "SYMMETRY", 0.5f, 0, kInsertBipolar},
	  {"SHAPE", "SHAPE", 0.f, 2, housefx::kLabelsFold},
	  {"TONE", "TONE", 0.8f, 0, nullptr},
	  {"LEVEL", "LEVEL", 0.6f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	{"RINGMOD", "RING MOD", "Ring Modulator", IFAM_LOFI, 7,
	 {{"FREQ", "FREQ", 0.45f, 0, nullptr},
	  {"FINE", "FINE", 0.5f, 0, kInsertBipolar},
	  {"WAVE", "WAVE", 0.f, 3, housefx::kLabelsRingWave},
	  {"MODE", "MODE", 0.f, 2, housefx::kLabelsRingMode},
	  {"SPREAD", "SPREAD", 0.f, 0, nullptr},
	  {"RATE", "RATE", 4.f, housefx::kSyncCount, housefx::kLabelsSync},
	  {"DEPTH", "DEPTH", 0.f, 0, nullptr}},
	 {0, 1, 2, 3, 6}},
	{"SHIFTER", "SHIFTER", "Frequency Shifter", IFAM_LOFI, 4,
	 {{"SHIFT", "SHIFT", 0.6f, 0, kInsertBipolar},
	  {"RANGE", "RANGE", 1.f, 2, housefx::kLabelsShiftRange},
	  {"FEEDBACK", "FEEDBACK", 0.f, 0, nullptr},
	  {"SPREAD", "SPREAD", 0.f, 0, nullptr}},
	 {0, 1, 2, 3, -1}},
	{"VINYL", "VINYL", "Vinyl and Tape Stop", IFAM_LOFI, 5,
	 {{"AGE", "AGE", 0.35f, 0, nullptr},
	  {"WOW", "WOW", 0.3f, 0, nullptr},
	  {"FLUTTER", "FLUTTER", 0.2f, 0, nullptr},
	  {"STOP", "TAPESTOP", 0.f, 2, housefx::kLabelsStop},  // (v1 cohérence) ORAGE's word
	  {"TIME", "TIME", 0.5f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	{"JUNO", "JUNO CH", "Juno-106 Chorus", IFAM_SPACE, 3,
	 {{"MODE", "MODE", 1.f, 3, housefx::kLabelsJunoMode},
	  {"SPEED", "SPEED", 0.5f, 0, kInsertBipolar},
	  {"WIDTH", "WIDTH", 1.f, 0, nullptr}},
	 {0, 1, 2, -1, -1}},
	{"ENSEMBLE", "ENSEMBLE", "String Ensemble (Solina)", IFAM_SPACE, 3,
	 {{"SPEED", "SPEED", 0.5f, 0, kInsertBipolar},
	  {"TREMOLO", "TREMOLO", 0.5f, 0, kInsertBipolar},
	  {"WIDTH", "WIDTH", 1.f, 0, nullptr}},
	 {0, 1, 2, -1, -1}},
	{"SPRING", "EASEL SP", "Spring Reverb (the Easel's tank; SPRING = the RE-201's, Core and ORAGE)", IFAM_REVERB, 4,  // (v2) with the reverbs
	 {{"REVERB", "REVERB", 0.5f, 0, nullptr},
	  {"DWELL", "DWELL", 0.5f, 0, nullptr},
	  {"TONE", "TONE", 0.6f, 0, nullptr},
	  {"SIZE", "SIZE", 1.f, 3, housefx::kLabelsSpringSize}},
	 {0, 1, 2, 3, -1}},
	// --- the Dynamics (2026-11-05, core/InsertDyn.hpp) ---
	{"COMP", "COMP", "Compressor (the house's glue, in detail)", IFAM_DYN, 7,
	 {{"THRESHOLD", "THRESH", 0.55f, 0, nullptr},
	  {"RATIO", "RATIO", 3.f, insdyn::kCompRatios, insdyn::kLabelsCompRatio},
	  {"ATTACK", "ATTACK", 0.33f, 0, nullptr},
	  {"RELEASE", "RELEASE", 0.47f, 0, nullptr},
	  {"KNEE", "KNEE", 0.33f, 0, nullptr},
	  {"SCHP", "SC HP", 0.f, insdyn::kCompScHps, insdyn::kLabelsCompScHp},
	  {"MAKEUP", "MAKEUP", 0.2f, 0, nullptr}},
	 {0, 1, 2, 3, 6}},
	{"EQ", "EQ", "Equalizer (low shelf, bell, high shelf)", IFAM_DYN, 8,
	 {{"LOW", "LOW", 0.6f, 0, kInsertBipolar},
	  {"LOWFREQ", "LO FREQ", 0.5f, 0, nullptr},
	  {"MID", "MID", 0.5f, 0, kInsertBipolar},
	  {"MIDFREQ", "MID FREQ", 0.5f, 0, nullptr},
	  {"WIDTH", "Q", 0.4f, 0, nullptr},
	  {"HIGH", "HIGH", 0.6f, 0, kInsertBipolar},
	  {"HIGHFREQ", "HI FREQ", 0.6f, 0, nullptr},
	  {"SLOPE", "SLOPE", insdyn::kEqSlopeDef, 0, nullptr}},  // (lot1512 effets) the shelves' slope (default: as before)
	 {0, 2, 5, 3, 4}},
	{"LIMIT", "LIMIT", "Limiter (looks 1.5 ms ahead)", IFAM_DYN, 3,
	 {{"DRIVE", "DRIVE", 0.25f, 0, nullptr},
	  {"CEILING", "CEILING", 0.7f, 0, nullptr},
	  {"RELEASE", "RELEASE", 0.5f, 0, nullptr}},
	 {0, 1, 2, -1, -1}},
	// --- the Downtempo (2026-11-17, lot Dekel, machines/insert/house/Dekel.hpp) ---
	{"BOUNCE", "BOUNCE", "Bounce (each attack bounces, on the tempo)", IFAM_DOWNTEMPO, 7,
	 {{"RATE", "RATE", 3.f, housefx::kBounceRates, housefx::kLabelsBounceRate},
	  {"DAMP", "DAMP", 0.35f, 0, nullptr},
	  {"PITCH", "PITCH", 0.4f, 0, kInsertBipolar},
	  {"TONE", "TONE", 0.75f, 0, nullptr},
	  {"SPREAD", "SPREAD", 0.6f, 0, nullptr},
	  {"GRAIN", "GRAIN", 0.4f, 0, nullptr},
	  {"SENS", "SENS", 0.5f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	{"REVERSE", "REVERSE", "Reverse (synced, a crescendo on the beat)", IFAM_DOWNTEMPO, 5,
	 {{"LENGTH", "LENGTH", 0.f, housefx::kRevLengths, housefx::kLabelsRevLength},
	  {"FADE", "FADE", 0.6f, 0, nullptr},
	  {"MODE", "MODE", 1.f, housefx::kRevModes, housefx::kLabelsRevMode},
	  {"TONE", "TONE", 0.75f, 0, nullptr},
	  {"FEEDBACK", "FEEDBACK", 0.f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	{"GROWL", "GROWL", "Growl (moving formants and drive)", IFAM_DOWNTEMPO, 7,
	 {{"VOWEL", "VOWEL", 0.25f, 0, nullptr},
	  {"RATE", "RATE", 2.f, housefx::kGrowlRates, housefx::kLabelsGrowlRate},
	  {"DEPTH", "DEPTH", 0.7f, 0, nullptr},
	  {"DRIVE", "DRIVE", 0.45f, 0, nullptr},
	  {"TONE", "TONE", 0.6f, 0, nullptr},
	  {"RESONANCE", "RESO", 0.6f, 0, nullptr},
	  {"SUB", "SUB", 0.5f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	// --- the Voice (2026-11-17, lot SONS2 voix, machines/insert/house/Voice.hpp) ---
	// Heard at once on its own: the machine's sound talks through a chord of the house.
	{"VOCODER", "VOCODER", "Vocoder (bands or talk box, from another machine)", IFAM_VOICE, 8,
	 {{"MOD", "MOD", 0.f, housefx::kVocMods, housefx::kLabelsVocMod},
	  {"CARRIER", "CARRIER", 2.f, housefx::kVocCarriers, housefx::kLabelsVocCarrier},
	  {"BANDS", "BANDS", 2.f, housefx::kVocBandChoices, housefx::kLabelsVocBands},
	  {"FORMANT", "FORMANT", 0.5f, 0, kInsertBipolar},
	  {"SIBIL", "SIBIL", 0.4f, 0, nullptr},
	  {"REACT", "REACT", 0.5f, 0, nullptr},
	  {"MODE", "MODE", 0.f, housefx::kVocModes, housefx::kLabelsVocMode},
	  {"WIDTH", "WIDTH", 0.5f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	// --- the Rotary (2026-11-17, lot SONS2, core/InsertLeslie.hpp) ---
	{"LESLIE", "LESLIE", "Leslie (rotating speaker, horn and drum)", IFAM_ROTARY, 8,
	 {{"SPEED", "SPEED", 0.f, 2, insleslie::kLabelsSpeed},
	  {"DRIVE", "DRIVE", 0.15f, 0, nullptr},
	  {"DISTANCE", "DISTANCE", 0.35f, 0, nullptr},
	  {"BALANCE", "BALANCE", 0.5f, 0, kInsertBipolar},
	  {"INERTIA", "INERTIA", 0.5f, 0, kInsertBipolar},
	  {"SPREAD", "SPREAD", 0.75f, 0, nullptr},
	  {"TONE", "TONE", 0.6f, 0, nullptr},
	  {"LOWMODE", "SLOW IS", 0.f, 2, insleslie::kLabelsLowMode}},
	 {0, 1, 2, 3, 4}},
	// --- the Sound Design (2026-11-17, lot SONS3, machines/insert/sons3/) ---
	{"CONVOLVE", "CONV REV", "Convolution Reverb (generated spaces, your IR)", IFAM_REVERB, 8,  // (v2) with the reverbs
	 {{"SPACE", "SPACE", 2.f, sons3::kSpaces, sons3::kLabelsSpace},
	  {"SIZE", "SIZE", 0.5f, 0, nullptr},
	  {"DAMP", "DAMP", 0.4f, 0, nullptr},
	  {"PREDELAY", "PRE-DLY", 0.1f, 0, nullptr},
	  {"WIDTH", "WIDTH", 0.5f, 0, nullptr},
	  {"TONE", "TONE", 0.8f, 0, nullptr},
	  {"VARIANT", "VARIANT", 0.f, sons3::kVariants, sons3::kLabelsVariant},
	  {"LOWCUT", "LOW CUT", 0.f, 0, nullptr}},
	 {0, 1, 2, 3, 6}},
	{"MBDRIVE", "MB DRIVE", "Multiband Drive (3 bands, the bass mono)", IFAM_DESIGN, 8,
	 {{"LOX", "LO X", 0.5f, 0, nullptr},
	  {"HIX", "HI X", 0.5f, 0, nullptr},
	  {"LOTYPE", "LO TYPE", 0.f, sons3::kDriveTypes, sons3::kLabelsDriveType},
	  {"MIDTYPE", "MID TYPE", 2.f, sons3::kDriveTypes, sons3::kLabelsDriveType},
	  {"HITYPE", "HI TYPE", 1.f, sons3::kDriveTypes, sons3::kLabelsDriveType},
	  {"LODRIVE", "LO DRV", 0.2f, 0, nullptr},
	  {"MIDDRIVE", "MID DRV", 0.5f, 0, nullptr},
	  {"HIDRIVE", "HI DRV", 0.35f, 0, nullptr}},
	 {6, 7, 5, 3, 4}},
	{"SPECTRAL", "SPECTRAL", "Spectral (freeze, blur, shift)", IFAM_DESIGN, 8,
	 {{"FREEZE", "FREEZE", 0.f, 2, sons3::kLabelsHold},
	  {"BLUR", "BLUR", 0.5f, 0, nullptr},
	  {"SHIFT", "SHIFT", 0.5f, 0, kInsertBipolar},
	  {"THIN", "THIN", 0.f, 0, nullptr},
	  {"FADE", "FADE", 0.3f, 0, nullptr},
	  {"TILT", "TILT", 0.5f, 0, kInsertBipolar},
	  {"MODE", "MODE", 0.f, 2, sons3::kLabelsShiftMode},
	  {"LAYER", "LAYER", 0.f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	{"KEYRES", "KEY RES", "Key Resonators (tuned to Core's key)", IFAM_DESIGN, 6,
	 {{"NOTES", "NOTES", 2.f, sons3::kKeyModes, sons3::kLabelsKeyNotes},
	  {"OCTAVE", "OCTAVE", 2.f, 5, sons3::kLabelsOctave5},
	  {"DECAY", "DECAY", 0.6f, 0, nullptr},
	  {"DAMP", "DAMP", 0.4f, 0, nullptr},
	  {"SPREAD", "SPREAD", 0.5f, 0, nullptr},
	  {"TONE", "TONE", 0.6f, 0, nullptr}},
	 {0, 2, 3, 1, 4}},
	{"GRAINS", "GRAINS", "Live Grains (the sound resampled)", IFAM_DESIGN, 8,
	 {{"SIZE", "SIZE", 0.45f, 0, nullptr},
	  {"DENSITY", "DENSITY", 0.5f, 0, nullptr},
	  {"PITCH", "PITCH", 12.f, sons3::kPitchSteps, sons3::kLabelsPitch25},
	  {"SPRAY", "SPRAY", 0.3f, 0, nullptr},
	  {"HOLD", "HOLD", 0.f, 2, sons3::kLabelsHold},
	  {"REVERSE", "REVERSE", 0.2f, 0, nullptr},
	  {"SPREAD", "SPREAD", 0.6f, 0, nullptr},
	  {"SYNC", "SYNC", 0.f, sons3::kGrainSyncs, sons3::kLabelsGrainSync}},
	 {0, 1, 2, 3, 4}},
	// --- (2026-11-18, lot SONS4, machines/insert/sons4/Sons4.hpp) ---
	SONS4_INSERT_SPECS,
	// --- (2026-11-19, FIX5, machines/insert/fix5/Fix5.hpp) ---
	FIX5_INSERT_SPECS,
	// --- (2026-11-23, lot v1 drives, machines/insert/house/Clip.hpp) ---
	{"CLIP", "CLIP", "Clip / Shaper (hard, rectify, digital, fuzz, fold, tube, stack)", IFAM_CLIP, 5,
	 {{"TYPE", "TYPE", 1.f, core::drive::kTypes, housefx::kLabelsClipType},
	  {"DRIVE", "DRIVE", 0.35f, 0, nullptr},
	  {"TONE", "TONE", 0.75f, 0, nullptr},
	  {"LEVEL", "LEVEL", 0.667f, 0, nullptr},  // -2 dB: a drum loop driven comes out at its level
	  {"TIGHT", "TIGHT", 0.f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	// --- (2026-11-23, lot v2 moteurs, machines/insert/v2/V2.hpp) ---
	V2_INSERT_SPECS,
	// --- (2026-12-03, lot 0312 effets, machines/insert/x0312/X0312.hpp) ---
	X0312_INSERT_SPECS,
	// --- (2026-12-09, lot 0812H entree, machines/insert/x0812h/Guitar.hpp) ---
	X0812H_INSERT_SPECS,
	// --- (lot 1212 jointures, core/InsertDeEss.hpp) ---
	{"DEESS", "DE-ESS", "De-esser (the S of a voice, 3-10 kHz)", IFAM_DYN, 4,
	 {{"FREQ", "FREQ", 0.45f, 0, nullptr},
	  {"THRESH", "THRESH", 0.5f, 0, nullptr},
	  {"RANGE", "RANGE", 0.5f, 0, nullptr},
	  {"LISTEN", "LISTEN", 0.f, 2, insdeess::kLabelsListen}},
	 {0, 1, 2, 3, -1}},
	// --- (corr console, A5, machines/insert/house/FilterPlus.hpp) ---
	{"FILTERP", "FILTER+", "Filter+ (LP / BP / HP / NOTCH: the replicas' filters, CLEAN, RACINE's nine)", IFAM_FILTER, 8,
	 {{"CUTOFF", "CUTOFF", 0.6f, 0, nullptr},
	  {"RESONANCE", "RESO", 0.35f, 0, nullptr},
	  {"MODEL", "MODEL", 0.f, housefx::kModelsPlus, housefx::kLabelsModelPlus},
	  {"MODE", "MODE", 0.f, housefx::kFModes, housefx::kLabelsFMode},
	  {"ENV", "ENV", 0.5f, 0, kInsertBipolar},
	  {"RATE", "RATE", 4.f, housefx::kSyncCount, housefx::kLabelsSync},
	  {"DEPTH", "DEPTH", 0.f, 0, nullptr},
	  {"DRIVE", "DRIVE", 0.2f, 0, nullptr}},
	 {0, 1, 2, 3, 4}},
	// --- (lot1512 effets, machines/insert/x1512/X1512.hpp) ---
	X1512_INSERT_SPECS,
	// --- (lot 2412, machines/insert/x2412/X2412.hpp) ---
	X2412_INSERT_SPECS,
	// --- (lot 2412, machines/insert/x2412b/X2412b.hpp) ---
	X2412B_INSERT_SPECS,
	// --- (lot 2512, machines/insert/x2512/X2512.hpp) ---
	X2512_INSERT_SPECS,
	// --- (lot 2512b, machines/insert/x2512b/X2512b.hpp) ---
	X2512B_INSERT_SPECS,
	X2512C_INSERT_SPECS,
	X2612_INSERT_SPECS,
	X2812_INSERT_SPECS,
};
/// (2026-11-17, Dekel) A big engine made on the UI thread the first time it is
/// wanted, handed to the audio thread through `ready`, kept until the insert
/// goes (as the Space Echo and the house's Big are).
template <class T>
struct InsertLazy {
	T* audio = nullptr;  // the audio thread's
	std::atomic<T*> ready{nullptr};
	std::atomic<bool> wanted{false};
	InsertLazy() = default;
	InsertLazy(const InsertLazy&) = delete;
	InsertLazy& operator=(const InsertLazy&) = delete;
	~InsertLazy() { delete ready.load(std::memory_order_acquire); }
	/// UI thread: makes it when `want` (or the audio thread asked) and not there yet.
	void service(bool want, float rate) {
		if (ready.load(std::memory_order_acquire) || (!want && !wanted.load(std::memory_order_relaxed)))
			return;
		T* t = new T;
		t->setSampleRate(rate);
		ready.store(t, std::memory_order_release);
	}
	/// Audio thread: true once made (asks for it otherwise).
	bool take() {
		if (!audio)
			audio = ready.load(std::memory_order_acquire);
		if (!audio)
			wanted.store(true, std::memory_order_relaxed);
		return audio != nullptr;
	}
};
/// (2026-11-05) Samples the effect `f` delays its sound by, at rate `sr`, as
/// its processing does it (the oversamplers, a look-ahead): the dry side of
/// MIX waits as long. Measured (tests/test_son_core.cpp); 0 for the effects
/// whose delay is the effect itself (the echoes, the chorus).
inline int insertLatency(int f, float sr) {
	switch (f) {
		case IFX_808: return 36;
		case IFX_RAT: return 35;
		case IFX_LP101: return sr < 100000.f ? 31 : 0;
		case IFX_FILTER: return sr < 60000.f ? 3 : (sr < 120000.f ? 4 : 5);
		case IFX_FPLUS: return sr < 60000.f ? 3 : (sr < 120000.f ? 4 : 5);  // (corr console) its oversampled cells (CLEAN: none)
		case IFX_FOLD: return sr < 60000.f ? 2 : 3;
		case IFX_CLIP: return core::drive::Stage::kLatency + 2;  // (v1 drives) the half-band; (corr2 console, A7) +2 measured (align)
		case IFX_FUZZ: return 6;  // (corr2 console, A7) its 4x (corr console A4): 6 measured, was 0
		case IFX_LIMIT: {
			int n = static_cast<int>(std::lround(insdyn::kLookSeconds * sr));
			return n < 1 ? 1 : (n >= insdyn::Limit::kMax ? insdyn::Limit::kMax - 1 : n);
		}
		default:  // (SONS3) MB DRIVE's half band; (SONS4) TAPE's line
			if (f >= IFX_CONV && f < IFX_CONV + sons3::kS3Fx)
				return sons3::InsertFx::latency(f - IFX_CONV, sr);
			return f >= IFX_TREMOLO && f < IFX_TREMOLO + sons4::kS4Fx ? sons4::InsertFx::latency(f - IFX_TREMOLO, sr) : 0;
	}
}
inline const InsertSpec& insertSpec(int fx) { return kInsertSpecs[fx >= 0 && fx < IFX_COUNT ? fx : IFX_NONE]; }
/// (lot2012 onde) The positions setting `k` of effect `fx` is scaled over as a MOD
/// target, a lock or a lane (0..1): FILTER+'s MODEL keeps the 17 models of before
/// (HP 12, BP 12 after them: by hand only), a lock or a route of before lands on
/// the same model.
inline int insertNormSteps(int fx, int k) {
	if (fx == IFX_FPLUS && k == 2)
		return housefx::kModelsPlusOld;
	if (fx == IFX_MICROLP && k == 0)  // (lot 2512) the six ways after WARP: by hand, a lock of before lands on its own
		return ins25::kMicroOld;
	return k >= 0 && k < kInsertParams ? insertSpec(fx).p[k].steps : 0;
}
/// (2026-12-24, familles) The SHELVES: what encoder 1, the display and the menus show.
/// The 24 families above had one effect each for some (Rotary, Voice, Space Echo): too
/// long a list again. They stay what the dice and the styles draw from (their seeds do
/// not move); a new effect takes a `case` here, or nothing compiles.
enum InsertShelf : uint8_t { ISH_NONE, ISH_MOD, ISH_DELAY, ISH_REVERB, ISH_DRIVE, ISH_AMP, ISH_FILTER, ISH_RHYTHM, ISH_LOFI, ISH_DYN, ISH_TONE, ISH_DESIGN, ISH_COUNT };
constexpr const char* kInsertShelfShort[ISH_COUNT] = {"INSERT", "MOD", "DELAYS", "REVERBS", "DRIVES", "TAPE+AMP", "FILTERS", "RHYTHM", "LO-FI", "DYNAMICS", "EQ TONE", "DESIGN"};
constexpr const char* kInsertShelfNames[ISH_COUNT] = {"None", "Modulation", "Delays", "Reverbs", "Drives", "Tape & Amp", "Filters", "Rhythm", "Lo-Fi", "Dynamics", "EQ & Tone", "Sound Design"};
constexpr uint8_t insertShelfOf(int f) {
	switch (f) {
		case IFX_NONE: return ISH_NONE;
		case IFX_VIBE: case IFX_DIM: case IFX_P90: case IFX_JUNO: case IFX_ENSEMBLE: case IFX_LESLIE: case IFX_TREMOLO: case IFX_FLANGER: case IFX_PHASER: case IFX_ADT: case IFX_GRISTLE: case IFX_FLYBY: case IFX_ORBIT:
			return ISH_MOD;
		case IFX_MEMORY: case IFX_DM2: case IFX_RE201: case IFX_SYNCDLY: case IFX_GRAINDLY: case IFX_ECHOREC: case IFX_EP3: case IFX_DUB: case IFX_REVDLY: case IFX_ECHOPHN: case IFX_MEMDRIFT: case IFX_TARECHO: case IFX_VARICLK: case IFX_HOSE: case IFX_SPECDLY: case IFX_LASTBAR: case IFX_TRIECHO:
			return ISH_DELAY;
		case IFX_SPRING: case IFX_CONV: case IFX_PLATE: case IFX_LEX224: case IFX_GATEDREV: case IFX_RAIN: case IFX_GRAMPIAN: case IFX_SHIMMER: case IFX_ERBE: case IFX_SPACEST: case IFX_BLACKHL: case IFX_NONLIN: case IFX_ROOM250:
			return ISH_REVERB;
		case IFX_808: case IFX_RAT: case IFX_LP101: case IFX_FOLD: case IFX_MBDRIVE: case IFX_FUZZ: case IFX_CLIP: case IFX_SCREAM: case IFX_BIASTUBE: case IFX_PLL: case IFX_CHAINSAW: case IFX_UNSTABLE:
			return ISH_DRIVE;
		case IFX_TAPE: case IFX_AMP: case IFX_GTRAMP: case IFX_GTRCAB: case IFX_GTRGATE: case IFX_GENLOSS:
			return ISH_AMP;
		case IFX_FILTER: case IFX_FPLUS: case IFX_DJ: case IFX_WAH: case IFX_VOWEL: case IFX_COMB: case IFX_SMILE: case IFX_MURF: case IFX_SHERMAN: case IFX_MORPH: case IFX_XONE: case IFX_DISPERSE: case IFX_SWEEPSYN:
			return ISH_FILTER;
		case IFX_GATE: case IFX_PUMP: case IFX_REPEAT: case IFX_BOUNCE: case IFX_REVERSE: case IFX_SHUFFLE: case IFX_GLITCH: case IFX_MICROLP: case IFX_WEARLOOP: case IFX_TIMEBEND: case IFX_REEL:
			return ISH_RHYTHM;
		case IFX_CRUSH: case IFX_RING: case IFX_SHIFT: case IFX_VINYL: case IFX_RADIO: case IFX_BODE: case IFX_BISCUIT: case IFX_CODEC: case IFX_BITSEQ:
			return ISH_LOFI;
		case IFX_COMP: case IFX_LIMIT: case IFX_TRANSIENT: case IFX_MULTIBAND: case IFX_HARDGATE: case IFX_LA2A: case IFX_N2254: case IFX_1176: case IFX_670: case IFX_SPLIT: case IFX_DEESS: case IFX_HAMMER: case IFX_FLIPDYN:
			return ISH_DYN;
		case IFX_EQ: case IFX_API550: case IFX_PULTEC: case IFX_DYNEQ: case IFX_WIDTH: case IFX_EXCITER: case IFX_RESEQ: case IFX_SUBWOOF: case IFX_CLEANUP:
			return ISH_TONE;
		case IFX_GROWL: case IFX_VOCODER: case IFX_SPECTRAL: case IFX_KEYRES: case IFX_GRAINS: case IFX_PITCH: case IFX_LARSEN: case IFX_PANHARM: case IFX_MIST: case IFX_STRETCH: case IFX_DUOSHIFT: case IFX_FORMANT: case IFX_TENSION: case IFX_DIVE:
			return ISH_DESIGN;
		default: return families::NO_FAMILY;
	}
}
constexpr auto kInsertShelves = families::tableOf<IFX_COUNT>(insertShelfOf, kInsertShelfShort);
static_assert(kInsertShelves.complete(), "an insert without a shelf (insertShelfOf)");
/// (2026-11-23, lot v2 moteurs) The catalogue as encoder 1 walks it: shelf
/// after shelf, in each by number. NONE first.
struct InsertWalk {
	uint8_t order[IFX_COUNT];  // walk position -> effect
	uint8_t at[IFX_COUNT];     // effect -> walk position
	InsertWalk() {
		int n = 0;
		for (int s = 0; s < ISH_COUNT; s++)
			for (int f = 0; f < IFX_COUNT; f++)
				if (kInsertShelves.fam[f] == s && f != IFX_FPLUS) {
					order[n++] = static_cast<uint8_t>(f);
					if (f == IFX_FILTER)  // (lot2012 onde) FILTER+ right after FILTER (it was last of Filters)
						order[n++] = IFX_FPLUS;
				}
		for (int i = 0; i < IFX_COUNT; i++)
			at[order[i]] = static_cast<uint8_t>(i);
	}
};
inline const InsertWalk& insertWalk() {
	static const InsertWalk w;
	return w;
}
/// Shift + encoder 1: the first effect of the next (d > 0) or previous shelf; `f` at the ends.
inline int insertJump(int f, int d) { return families::jump(kInsertShelves.list(), f >= 0 && f < IFX_COUNT ? f : 0, d); }
static_assert(families::covers(families::kFilterVocab, housefx::kLabelsModelPlus), "FILTER+: a model without a family");
/// The effect of key `key`, IFX_NONE when unknown.
inline int insertFind(const char* key) {
	if (!key)
		return IFX_NONE;
	for (int f = 0; f < IFX_COUNT; f++)
		if (!std::strcmp(kInsertSpecs[f].key, key))
			return f;
	return IFX_NONE;
}

// --- what is saved, undone, stored in a scene -----------------------------------------------
/// (FIX2, re-analysis: the line was cut at 1023 characters, the effect chosen lost
/// its settings once some twenty others had been touched) The room every machine
/// gives InsertState::write()'s line: every setting of every effect off its
/// default fits (about 10 kB with 49 effects; tests/test_insert.cpp checks it).
constexpr size_t kInsertTextMax = 16384;
/// A plain struct (the Undo copies it whole). Each effect keeps its settings
/// while another one is chosen.
struct InsertState {
	uint8_t fx = IFX_NONE;
	uint8_t pos = INS_PRE;
	// (2026-11-23, lot v1 drives) The TYPE of the DRIVE of what this insert
	// sits on (core/Drive.hpp: SOFT = 0, the curve of before): a FORET track's
	// insert carries its track's drive type, so that it goes wherever the
	// track's insert goes (Undo, scenes, kits, the user bank, a sound saved).
	// Not the insert's own sound: the effects never read it. Written "drv=HARD"
	// only when not SOFT: a patch of before reads SOFT.
	uint8_t drive = 0;
	// (2026-11-23, lot v2 moteurs) SLOT B: a second effect right after the first
	// (where the first sits, PRE or POST), with its own MIX. Each effect keeps its
	// settings once (p[][]): the same effect in A and B shares them. `edit`: the
	// slot the pages show and turn (0 = A, 1 = B), not saved, not compared.
	uint8_t fx2 = IFX_NONE;  // (was a spare byte: no padding, the layout of before)
	float mix = 1.f;
	uint8_t edit = 0;
	uint8_t spare[3] = {0, 0, 0};  // [0] SLIDE OFF, [1] the scale of the models, [2] ROSEE's marks of GEN (not saved)
	float mix2 = 1.f;
	float p[IFX_COUNT][kInsertParams];
	// (2026-11-23, lot v3 couches) The LAYERS of a FORET track (machines/foret/
	// Layers.hpp: the CIRCUIT's level, a SAMPLE and a MODAL body struck with it),
	// kept here for the reason of `drive`: they go wherever the track's insert
	// goes (Undo, scenes, kits, the bank, a sound saved). The effects never read
	// them; the other machines leave them at their defaults (nothing written).
	// Written "lay=..." only when one differs: a patch of before reads the
	// defaults (the circuit alone, at full level: the sound of before).
	static constexpr int kLayerVals = 10;
	float lay[kLayerVals];
	// (29/12) The place of a FORET track's DRIVE and its FOLD (machines/foret/Dirt.hpp),
	// kept here for the reason of `drive`; the other machines leave them at rest.
	// Written "dirt<n>=..." only when one differs: a patch of before reads the
	// defaults (the drive before the filter, no fold: the sound of before).
	static constexpr int kDirtVals = 7;
	float dirt[kDirtVals];
	// (corr console, A6) BAND of slot B (core/InsertBand.hpp): B treats only the
	// highs, the lows or a middle band. Floats (no padding: operator== compares
	// bytes). Written "band=HI bandHz=2000.0 bandOct=2.0" only when not ALL: a
	// patch of before reads ALL.
	float band = 0.f, bandHz = 1000.f, bandOct = 2.f;
	int bandMode() const { int b = static_cast<int>(band); return b < 0 || b >= band::kModes ? band::B_ALL : b; }
	/// (corr2 console, A12, U12) SLIDE OFF: the step locks of this insert land at
	/// once (1 sample), not glided over 10 ms (25 ms for a cut-off). spare[0]
	/// (compared, copied, no change of layout); saved "slide=OFF".
	bool slideOff() const { return spare[0] != 0; }
	/// spare[2] (compared, copied): what a GEN put itself (ROSEE's, Gen.hpp): bits 0 and 2
	/// slot A, 1 and 3 slot B. Written "gen=" when set; the effect turned by hand: cleared.
	/// (lot2012 restes) FILTER+'s MODEL on the scale of before (17 models) for the
	/// locks, lanes, macros of this insert: a line of before that holds FILTER+
	/// (chosen, or a setting of it moved) and no "fpw" key. 0 (a new insert, a
	/// line with "fpw=1"): the 19 models, HP 12 and BP 12 too. spare[1] (compared,
	/// copied, no change of layout).
	bool modelOld() const { return spare[1] == 1; }
	/// (corrfiltres) The models the locks, lanes and macros of this insert are scaled
	/// over: spare[1] 0 all of them ("fpw=2", a new insert), 2 the nineteen of lot2012
	/// ("fpw=1"), 1 the seventeen of before (no key).
	int modelScale() const { return spare[1] == 1 ? housefx::kModelsPlusOld : spare[1] == 2 ? housefx::kModelsPlus19 : housefx::kModelsPlus; }
	/// FILTER+ is in this insert: chosen in A or B, or a setting of it moved.
	bool plusUsed() const {
		if (fx == IFX_FPLUS || fx2 == IFX_FPLUS)
			return true;
		for (int k = 0; k < kInsertSpecs[IFX_FPLUS].count; k++)
			if (std::fabs(p[IFX_FPLUS][k] - kInsertSpecs[IFX_FPLUS].p[k].def) > 1e-6f)
				return true;
		return false;
	}
	static float layerDefault(int i) {
		static const float d[kLayerVals] = {0.f, 1.f, 0.5f, 1.f, 0.f, 0.f, 0.5f, 0.5f, 0.5f, 1.f};
		return i >= 0 && i < kLayerVals ? d[i] : 0.f;
	}
	static float dirtDefault(int i) { return i == 5 ? 1.f : 0.f; }  // the fold after the filter
	bool layersAtRest() const {
		for (int i = 0; i < kLayerVals; i++)
			if (std::fabs(lay[i] - layerDefault(i)) > 1e-6f)
				return false;
		return true;
	}

	InsertState() { clear(); }
	/// No effect, every setting at its default.
	void clear() {
		fx = IFX_NONE;
		pos = INS_PRE;
		drive = 0;
		fx2 = IFX_NONE;
		mix = 1.f;
		edit = 0;
		spare[0] = spare[1] = spare[2] = 0;
		mix2 = 1.f;
		for (int f = 0; f < IFX_COUNT; f++)
			for (int k = 0; k < kInsertParams; k++)
				p[f][k] = k < kInsertSpecs[f].count ? kInsertSpecs[f].p[k].def : 0.f;
		for (int i = 0; i < kLayerVals; i++)  // (v3 couches)
			lay[i] = layerDefault(i);
		for (int i = 0; i < kDirtVals; i++)  // (29/12)
			dirt[i] = dirtDefault(i);
		band = 0.f;  // (corr console, A6)
		bandHz = 1000.f;
		bandOct = 2.f;
	}
	/// An effect in A or in B (v2).
	bool on() const { return fx != IFX_NONE || fx2 != IFX_NONE; }
	/// (v2) The effect of the slot the pages show (A or B), its MIX.
	int editFx() const { return edit ? fx2 : fx; }
	float& editMix() { return edit ? mix2 : mix; }
	float editMix() const { return edit ? mix2 : mix; }
	/// Setting `k` of the effect chosen, as the engine takes it.
	float value(int k) const { return k >= 0 && k < kInsertParams ? p[fx][k] : 0.f; }
	int position(int f, int k) const { return static_cast<int>(std::lround(p[f][k])); }
	/// Byte for byte, the slot shown (`edit`) aside.
	bool operator==(const InsertState& o) const {
		const char* a = reinterpret_cast<const char*>(this);
		const char* b = reinterpret_cast<const char*>(&o);
		size_t e = offsetof(InsertState, edit), after = offsetof(InsertState, mix2);
		return std::memcmp(a, b, e) == 0 && std::memcmp(a + after, b + after, sizeof(InsertState) - after) == 0 &&
		       std::memcmp(spare, o.spare, sizeof(spare)) == 0;
	}
	bool operator!=(const InsertState& o) const { return !(*this == o); }

	/// The patch: "fx=VIBE pos=PRE mix=1.00000 VIBE.SPEED=0.30000 ...": the
	/// effect, then every setting that is not at its default (each effect's).
	void write(char* out, size_t size) const {
		if (!size)
			return;
		size_t n = 0;
		auto put = [&](const char* fmt, auto... args) {
			if (n >= size)
				return;
			int w = std::snprintf(out + n, size - n, fmt, args...);
			if (w > 0 && static_cast<size_t>(w) < size - n)
				n += static_cast<size_t>(w);
			else {  // (FIX2) a setting that does not fit whole is not half written
				out[n] = 0;
				n = size;
			}
		};
		put("fx=%s pos=%s mix=%.5f", kInsertSpecs[fx < IFX_COUNT ? fx : 0].key, pos == INS_POST ? "POST" : "PRE", mix);
		if (drive > 0 && drive < core::drive::kTypes)  // (v1 drives)
			put(" drv=%s", core::drive::kTypeKeys[drive]);
		if (fx2 > IFX_NONE && fx2 < IFX_COUNT)  // (v2) SLOT B: only when used (a patch of before reads none)
			put(" fx2=%s", kInsertSpecs[fx2].key);
		if (!modelOld() && plusUsed())  // (lot2012 restes) FILTER+'s 19 models (early: never cut)
			put(" fpw=%d", spare[1] == 2 ? 1 : 2);
		if (std::fabs(mix2 - 1.f) > 1e-6f)
			put(" mix2=%.5f", mix2);
		if (bandMode() != band::B_ALL) {  // (corr console, A6)
			static const char* kBandKeys[band::kModes] = {"ALL", "HI", "LO", "MID", "SIDE", "CENTRE"};  // (corr2 console, A11)
			put(" band=%s bandHz=%.1f bandOct=%.2f", kBandKeys[bandMode()], bandHz, bandOct);
		}
		for (int i = 0; i < kLayerVals; i++)  // (v3 couches) the layers of a FORET track, those moved
			if (std::fabs(lay[i] - layerDefault(i)) > 1e-6f)
				put(" lay%d=%.5f", i, lay[i]);
		for (int i = 0; i < kDirtVals; i++)  // (29/12) the fold of a FORET track, what moved
			if (std::fabs(dirt[i] - dirtDefault(i)) > 1e-6f)
				put(" dirt%d=%.5f", i, dirt[i]);
		if (slideOff())  // (corr2 console, A12) only when set (a patch of before: the glide)
			put(" slide=OFF");
		if (spare[2])
			put(" gen=%d", spare[2]);
		// (FIX2) the effect chosen first: a short room loses the others, never it
		// ((v2) then B's)
		for (int pass = 0; pass < 2; pass++) {
			int f = pass ? fx2 : fx;
			if (f <= IFX_NONE || f >= IFX_COUNT || (pass && f == fx))
				continue;
			for (int k = 0; k < kInsertSpecs[f].count; k++)
				if (std::fabs(p[f][k] - kInsertSpecs[f].p[k].def) > 1e-6f)
					put(" %s.%s=%.5f", kInsertSpecs[f].key, kInsertSpecs[f].p[k].key, p[f][k]);
		}
		for (int f = 1; f < IFX_COUNT; f++) {
			if (f == fx || f == fx2)
				continue;
			for (int k = 0; k < kInsertSpecs[f].count; k++)
				if (std::fabs(p[f][k] - kInsertSpecs[f].p[k].def) > 1e-6f)
					put(" %s.%s=%.5f", kInsertSpecs[f].key, kInsertSpecs[f].p[k].key, p[f][k]);
		}
	}
	/// Reads write()'s line (an empty or unknown text = no effect, the
	/// defaults). Unknown keys are left out.
	void read(const char* text) {
		clear();
		if (!text)
			return;
		int wide = 0;  // (lot2012 restes) "fpw=1"
		const char* c = text;
		while (*c) {
			while (*c == ' ')
				c++;
			const char* start = c;
			while (*c && *c != ' ')
				c++;
			char tok[64];
			size_t len = static_cast<size_t>(c - start);
			if (!len || len >= sizeof(tok))
				continue;
			std::memcpy(tok, start, len);
			tok[len] = 0;
			char* eq = std::strchr(tok, '=');
			if (!eq)
				continue;
			*eq = 0;
			const char* v = eq + 1;
			if (!std::strcmp(tok, "fx"))
				fx = static_cast<uint8_t>(insertFind(v));
			else if (!std::strcmp(tok, "pos"))
				pos = !std::strcmp(v, "POST") ? INS_POST : INS_PRE;
			else if (!std::strcmp(tok, "mix"))
				mix = clampSetting(static_cast<float>(std::atof(v)), 0);
			else if (!std::strcmp(tok, "drv"))  // (v1 drives)
				drive = static_cast<uint8_t>(core::drive::typeByKey(v));
			else if (!std::strcmp(tok, "fx2"))  // (v2) SLOT B
				fx2 = static_cast<uint8_t>(insertFind(v));
			else if (!std::strcmp(tok, "mix2"))
				mix2 = clampSetting(static_cast<float>(std::atof(v)), 0);
			else if (!std::strcmp(tok, "band"))  // (corr console, A6)
				band = !std::strcmp(v, "HI") ? 1.f : (!std::strcmp(v, "LO") ? 2.f : (!std::strcmp(v, "MID") ? 3.f
				     : !std::strcmp(v, "SIDE") ? 4.f : !std::strcmp(v, "CENTRE") ? 5.f : 0.f));  // (corr2 console, A11)
			else if (!std::strcmp(tok, "bandHz")) {
				float f = static_cast<float>(std::atof(v));
				bandHz = std::isfinite(f) ? (f < 50.f ? 50.f : (f > 16000.f ? 16000.f : f)) : 1000.f;
			}
			else if (!std::strcmp(tok, "slide"))  // (corr2 console, A12)
				spare[0] = !std::strcmp(v, "OFF") ? 1 : 0;
			else if (!std::strcmp(tok, "gen"))
				spare[2] = static_cast<uint8_t>(std::atoi(v) & 15);
			else if (!std::strcmp(tok, "fpw"))  // (lot2012 restes)
				wide = std::atoi(v);
			else if (!std::strcmp(tok, "bandOct")) {
				float f = static_cast<float>(std::atof(v));
				bandOct = std::isfinite(f) ? (f < 0.5f ? 0.5f : (f > 4.f ? 4.f : f)) : 2.f;
			}
			else if (!std::strncmp(tok, "lay", 3) && tok[3] >= '0' && tok[3] <= '9' && !tok[4]) {  // (v3 couches)
				float f = static_cast<float>(std::atof(v));
				lay[tok[3] - '0'] = std::isfinite(f) ? (f < 0.f ? 0.f : (f > 64.f ? 64.f : f)) : layerDefault(tok[3] - '0');
			}
			else if (!std::strncmp(tok, "dirt", 4) && tok[4] >= '0' && tok[4] < '0' + kDirtVals && !tok[5]) {  // (29/12)
				float f = static_cast<float>(std::atof(v));
				dirt[tok[4] - '0'] = std::isfinite(f) ? (f < -1.f ? -1.f : (f > 16.f ? 16.f : f)) : dirtDefault(tok[4] - '0');
			}
			else if (char* dot = std::strchr(tok, '.')) {
				*dot = 0;
				int f = insertFind(tok);
				if (f == IFX_NONE)
					continue;
				for (int k = 0; k < kInsertSpecs[f].count; k++)
					if (!std::strcmp(kInsertSpecs[f].p[k].key, dot + 1))
						p[f][k] = clampSetting(static_cast<float>(std::atof(v)), kInsertSpecs[f].p[k].steps);
			}
		}
		// (lot2012 restes) A line of before with FILTER+ in it: its MODEL's locks,
		// lanes, macros were made on the 17 models; they keep that scale.
		spare[1] = !plusUsed() || wide >= 2 ? 0 : wide == 1 ? 2 : 1;
	}
	static float clampSetting(float v, int steps) {
		if (!std::isfinite(v))
			v = 0.f;
		if (steps > 0) {
			float r = static_cast<float>(std::lround(v));
			return r < 0.f ? 0.f : (r > steps - 1 ? static_cast<float>(steps - 1) : r);
		}
		return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
	}
};

/// (lot2012 restes) The same for the insert `s`: FILTER+'s MODEL on its 19 models
/// unless `s` was saved before (InsertState::modelOld: a lock, a lane of before
/// lands on the same model).
inline int insertNormSteps(const InsertState& s, int fx, int k) {
	if (fx == IFX_FPLUS && k == 2)
		return s.modelScale();
	return insertNormSteps(fx, k);
}

/// Setting `k` of effect `f`, as the display says it: "72%" or the switch's position.
inline void insertValueText(int f, int k, float v, char* out, size_t size) {
	const InsertSpec& s = insertSpec(f);
	if (k < 0 || k >= s.count) {
		std::snprintf(out, size, "%s", "");
		return;
	}
	const InsertParam& q = s.p[k];
	if (q.steps > 0) {
		int i = static_cast<int>(std::lround(v));
		i = i < 0 ? 0 : (i >= q.steps ? q.steps - 1 : i);
		std::snprintf(out, size, "%s", q.labels ? q.labels[i] : "");
	}
	else if (f >= IFX_XONE && f < IFX_XONE + ins25::kX25Fx && ins25::valueText(f - IFX_XONE, k, v, out, size))
		return;  // (lot 2412) Hz, semitones, a time
	else if (f >= IFX_STRETCH && f < IFX_STRETCH + ins26::kX26Fx && ins26::valueText(f - IFX_STRETCH, k, v, out, size))
		return;  // (lot 2512)
	else if (f >= IFX_NONLIN && f < IFX_NONLIN + ins27::kX27Fx && ins27::valueText(f - IFX_NONLIN, k, v, out, size))
		return;  // (lot 2512b) a time, Hz, dB
	else if (f >= IFX_CHAINSAW && f < IFX_CHAINSAW + ins28::kX28Fx && ins28::valueText(f - IFX_CHAINSAW, k, v, out, size))
		return;  // (lot 2512b) a time, Hz, dB
	else if (f >= IFX_FLIPDYN && f < IFX_FLIPDYN + ins29::kX29Fx && ins29::valueText(f - IFX_FLIPDYN, k, v, out, size))
		return;  // (lot 6, effets)
	else if (f >= IFX_ORBIT && f < IFX_ORBIT + ins30::kX30Fx && ins30::valueText(f - IFX_ORBIT, k, v, out, size))
		return;  // (lot 2812) degrees, metres, dB
	else if (q.labels == kInsertBipolar)
		std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround((2.f * v - 1.f) * 100.f)));
	else
		std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
}

// --- the two sub-pages, on a state (a machine that keeps the state elsewhere,
// CANOPEE in each layer of its sound, turns and draws it there) ------------------------
// (2026-11-23, lot v2 moteurs) SLOT B: the pages show and turn the slot `edit`
// of the state (A or B): encoder 1 its effect, 2 its MIX, 4-8 / INSERT 2 its
// settings. Encoder 3 = POSITION (the chain's, A then B), Shift + encoder 3 =
// SLOT A / B; on an insert with no POSITION (a FORET track, a layer, a voice)
// encoder 3 = SLOT. Nothing in B (every patch of before): the pages as they were.
constexpr int kInsertNothing = -100;
constexpr int kInsertSlotAB = -4;  // (v2) the slot shown, A / B
constexpr int kInsertBandB = -5;   // the panel's: slot B's BAND, its place on band::walkOf (insertSet() alone)
/// What encoder `enc` of sub-page `sub` turns: -3 the effect, -2 MIX, -1
/// POSITION, -4 SLOT (v2), 0..7 a setting of the effect, kInsertNothing none.
/// `positioned` false (2026-11-02, FORET's track inserts: one place, after
/// the track's EQ): encoder 3 turns the SLOT, no POSITION.
inline int insertSlotOf(const InsertState& s, int sub, int enc, bool positioned = true) {
	const InsertSpec& sp = insertSpec(s.editFx());
	if (sub == 0) {
		if (enc == 0)
			return -3;
		if (enc == 1)
			return -2;
		if (enc == 2)
			return positioned ? -1 : kInsertSlotAB;
		int m = enc - 3 >= 0 && enc - 3 < kInsertMain ? sp.main[enc - 3] : -1;
		return m >= 0 && m < sp.count ? m : kInsertNothing;
	}
	if (sub == 1)
		return enc >= 0 && enc < sp.count ? enc : kInsertNothing;
	return kInsertNothing;
}
/// (v2) The effect after `f` (d > 0) or before it on encoder 1 (family after
/// family, insertWalk()); `f` itself at the ends.
inline int insertStep(int f, int d) {
	const InsertWalk& w = insertWalk();
	int i = w.at[f >= 0 && f < IFX_COUNT ? f : 0] + (d > 0 ? 1 : -1);
	return i < 0 || i >= IFX_COUNT ? f : w.order[i];
}
/// Slot B's BAND to place `w` of its walk. True when it moved.
inline bool insertBandTo(InsertState& s, int w) {
	const int was = band::walkOf(s.bandMode(), s.bandHz, s.bandOct);
	w = w < 0 ? 0 : (w >= band::kWalk ? band::kWalk - 1 : w);
	if (w == was)
		return false;
	int m = band::B_ALL;
	band::fromWalk(w, m, s.bandHz, s.bandOct);
	s.band = static_cast<float>(m);
	return true;
}
/// Turns encoder `enc` of sub-page `sub` (0 INSERT, 1 INSERT 2): the law of
/// every encoder (2 % of the travel a step, Shift a tenth; a list or a
/// switch one position a turn event; the effect with Shift: a family a turn
/// event; (v2) POSITION with Shift: the SLOT). True when something moved. The machine
/// keeps its Undo before (insertSlotOf() != kInsertNothing: it does something).
/// With no POSITION (encoder 3 = the SLOT), Shift + encoder 3 turns what POSITION's
/// ends and slot B's encoder 3 give elsewhere: A shown, SLIDE of its step locks
/// (`slides` false: none there, the SLOT as without Shift); B shown, its BAND.
inline bool insertTurn(InsertState& s, int sub, int enc, int delta, bool fine, bool positioned = true, bool slides = true) {
	int slot = insertSlotOf(s, sub, enc, positioned);
	if (slot == kInsertNothing || delta == 0)
		return false;
	int d = delta > 0 ? 1 : -1;
	uint8_t& fx = s.edit ? s.fx2 : s.fx;
	if (slot == -3) {
		int f = fine ? insertJump(fx, d) : insertStep(fx, d);  // Shift: a shelf at a time, to its first effect
		if (f == fx)
			return false;
		fx = static_cast<uint8_t>(f);
		s.spare[2] &= static_cast<uint8_t>(s.edit ? ~10 : ~5);
		return true;
	}
	if (slot == kInsertSlotAB && fine && s.edit)
		return insertBandTo(s, band::walkOf(s.bandMode(), s.bandHz, s.bandOct) + d);
	if (slot == kInsertSlotAB && fine && slides) {
		const uint8_t cut = d > 0 ? 1 : 0;
		if (cut == s.spare[0])
			return false;
		s.spare[0] = cut;
		return true;
	}
	if (slot == kInsertSlotAB || (slot == -1 && fine)) {
		uint8_t e = d > 0 ? 1 : 0;
		if (e == s.edit)
			return false;
		s.edit = e;
		return true;
	}
	if (slot == -1 && s.edit)  // (corr console, A6) slot B shown: encoder 3 = its BAND
		return insertBandTo(s, band::walkOf(s.bandMode(), s.bandHz, s.bandOct) + d);
	if (slot == -1) {
		// (corr2 console, A12) POSITION walks PRE cut, PRE, POST, POST cut: "cut" =
		// SLIDE OFF of the step locks (past the ends of PRE / POST, as before between them).
		int i = s.pos == INS_POST ? (s.slideOff() ? 3 : 2) : (s.slideOff() ? 0 : 1), was = i;
		i += d > 0 ? 1 : -1;
		i = i < 0 ? 0 : (i > 3 ? 3 : i);
		if (i == was)
			return false;
		s.pos = i >= 2 ? INS_POST : INS_PRE;
		s.spare[0] = (i == 0 || i == 3) ? 1 : 0;
		return true;
	}
	float& v = slot == -2 ? s.editMix() : s.p[s.editFx()][slot];
	int steps = slot == -2 ? 0 : insertSpec(s.editFx()).p[slot].steps;
	float was = v;
	if (steps > families::kLongList && insertSpec(s.editFx()).p[slot].labels) {  // (familles) FILTER+'s MODEL
		const char* const* names = insertSpec(s.editFx()).p[slot].labels;
		v = static_cast<float>(families::namedTurn(families::kFilterVocab, steps, [names](int i) { return names[i]; }, static_cast<int>(std::lround(v)), d, fine));
	}
	else if (steps > 0)
		v = InsertState::clampSetting(v + d, steps);
	else
		v = InsertState::clampSetting(v + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f), 0);
	return v != was;
}
/// The name (line 2) and the value (line 3) over encoder `enc` of sub-page `sub`.
inline void insertColumn(const InsertState& s, int sub, int enc, char* name, size_t ns, char* value, size_t vs, bool positioned = true) {
	int fx = s.editFx();
	const InsertSpec& sp = insertSpec(fx);
	int slot = insertSlotOf(s, sub, enc, positioned);
	const char* n = "";
	char tag[16];
	bool chain = s.edit || s.fx2 != IFX_NONE;  // (v2) B in use or shown: the slot is said
	if (vs)
		value[0] = 0;
	if (slot == -3) {
		n = kInsertShelfShort[insertShelfOf(fx)];
		if (chain) {
			std::snprintf(tag, sizeof(tag), "%c:%.5s", s.edit ? 'B' : 'A', n);  // (corr2 console, A14) 7 at most: "A:DYNAM"
			n = tag;
		}
		std::snprintf(value, vs, "%s", fx == IFX_NONE ? "none" : sp.name);
	}
	else if (slot == -2) {
		n = chain ? (s.edit ? "MIX B" : "MIX A") : "MIX";
		std::snprintf(value, vs, "%d%%", static_cast<int>(std::lround(s.editMix() * 100.f)));
	}
	else if (slot == -1 && s.edit) {  // (corr console, A6) slot B: its BAND
		n = "BAND B";
		band::text(s.bandMode(), s.bandHz, s.bandOct, value, vs);
	}
	else if (slot == -1) {
		n = "POSITION";
		if (chain && !s.slideOff())  // (eight letters: "POST A cut" lost its end; encoders 1 and 2 say A)
			std::snprintf(value, vs, "%s %c", s.pos == INS_POST ? "POST" : "PRE", s.edit ? 'B' : 'A');
		else
			std::snprintf(value, vs, "%s%s", s.pos == INS_POST ? "POST" : "PRE", s.slideOff() ? " cut" : "");  // (corr2 console, A12)
	}
	else if (slot == kInsertSlotAB) {
		n = s.edit && s.bandMode() != band::B_ALL ? "SLOT B" : "SLOT";
		if (s.edit && s.bandMode() != band::B_ALL)
			band::text(s.bandMode(), s.bandHz, s.bandOct, value, vs);
		else
			std::snprintf(value, vs, "%s", s.edit ? "B" : s.slideOff() ? "A cut" : (s.fx2 != IFX_NONE ? "A (+B)" : "A"));
	}
	else if (slot >= 0) {
		n = sp.p[slot].name;
		insertValueText(fx, slot, s.p[fx][slot], value, vs);
		// (corr console, A5) FILTER+: a MODE its circuit has not: what plays, said
		if (fx == IFX_FPLUS && slot == 3) {
			int m = housefx::pos(s.p[fx][2], housefx::kModelsPlus), md = housefx::pos(s.p[fx][3], housefx::kFModes);
			int pl = housefx::plusModePlayed(m, md);
			if (pl != md)
				std::snprintf(value, vs, "%s only", housefx::kLabelsFMode[pl]);
		}
	}
	std::snprintf(name, ns, "%s", n);
}
/// Lines 2 and 3 of the display (columns of eight) for sub-page `sub`.
/// (2026-11-18, REANALYSE2 gestes) INSERT 2 with no effect chosen was a blank
/// page (two empty lines under the header): it now says where the effect is
/// chosen. insertDrawEmpty() is that text alone, for a machine that draws the
/// insert column by column (CANOPEE): true = it wrote lines 2-3.
inline bool insertDrawEmpty(Canvas& c, const InsertState& s, int sub) {
	if (sub != 1 || insertSpec(s.editFx()).count != 0)
		return false;
	// Word by word in the columns (every page keeps its eight columns aligned).
	static const char* const kSay[2][8] = {{"INSERT 2", "= more", "of the", "effect", "chosen", "on", "INSERT", ""},
	                                       {"none", "yet:", "INSERT", "enc. 1", "chooses", "it", "", ""}};
	for (int l = 0; l < 2; l++)
		for (int enc = 0; enc < 8; enc++)
			c.setColumn(1 + l, enc, kSay[l][enc]);
	return true;
}
inline void insertDraw(Canvas& c, const InsertState& s, int sub, bool positioned = true) {
	if (insertDrawEmpty(c, s, sub))
		return;
	for (int enc = 0; enc < 8; enc++) {
		char name[16], value[24];
		insertColumn(s, sub, enc, name, sizeof(name), value, sizeof(value), positioned);
		value[push::kDisplayColumnWidth] = 0;
		c.setColumnAsIs(1, enc, name);  // (corr2 fusion) the insert's own ECHO / REVERB / GRAINS, not a bus
		c.setColumn(2, enc, value);
	}
}
/// The name of what encoder `enc` of sub-page `sub` shows (a message, the Undo).
inline const char* insertNameOf(const InsertState& s, int sub, int enc, bool positioned = true) {
	int slot = insertSlotOf(s, sub, enc, positioned);
	return slot == -3 ? (s.edit ? "INSERT B" : "INSERT") : slot == -2 ? "MIX" : slot == -1 ? (s.edit ? "BAND B" : "POSITION") : slot == kInsertSlotAB ? "SLOT" :
	       slot >= 0 ? insertSpec(s.editFx()).p[slot].name : "";
}
/// What Shift + encoder 3 has just set where there is no POSITION, for a message.
inline void insertSlotText(const InsertState& s, char* out, size_t size) {
	char b[16];
	band::text(s.bandMode(), s.bandHz, s.bandOct, b, sizeof(b));
	if (s.edit)
		std::snprintf(out, size, "SLOT B   BAND %s", b);
	else
		std::snprintf(out, size, "SLOT A   step locks %s", s.slideOff() ? "CUT (no slide)" : "SLIDE");
}
/// "INSERT: Vibe (Uni-Vibe)", for a message; (v2) "INSERT: CLIP > RAT" with B.
inline void insertSayText(const InsertState& s, char* out, size_t size) {
	if (s.fx2 != IFX_NONE) {
		std::snprintf(out, size, "INSERT: %s > %s%s", s.fx == IFX_NONE ? "--" : insertSpec(s.fx).name, insertSpec(s.fx2).name,
		              s.pos == INS_POST ? " (POST)" : "");
		return;
	}
	std::snprintf(out, size, "INSERT: %s%s", s.fx == IFX_NONE ? "none" : insertSpec(s.fx).longName,
	              s.fx != IFX_NONE && s.pos == INS_POST ? " (POST)" : "");
}

/// The editor of the panel (core/Editor.hpp, EA_INSERT): slot `slot` of
/// insertSlotOf (-3 the effect, -2 MIX, -1 POSITION, -4 SLOT, 0..7 a setting of the
/// effect chosen) to `v` (the effect's number, 0..1, INS_PRE / INS_POST, A / B, or
/// the setting as the state keeps it). True when something moved. The machine
/// keeps its Undo before. (v2) The effect, MIX and settings of the slot shown.
inline bool insertSet(InsertState& s, int slot, float v) {
	if (!std::isfinite(v))
		return false;
	if (slot == -3) {
		int f = static_cast<int>(std::lround(v));
		f = f < 0 ? 0 : (f >= IFX_COUNT ? IFX_COUNT - 1 : f);
		uint8_t& fx = s.edit ? s.fx2 : s.fx;
		if (f == fx)
			return false;
		fx = static_cast<uint8_t>(f);
		return true;
	}
	if (slot == -1) {
		uint8_t p = v >= 0.5f ? INS_POST : INS_PRE;
		if (p == s.pos)
			return false;
		s.pos = p;
		return true;
	}
	if (slot == kInsertBandB)
		return insertBandTo(s, static_cast<int>(std::lround(std::max(0.f, std::min(v, static_cast<float>(band::kWalk))))));
	if (slot == kInsertSlotAB) {
		uint8_t e = v >= 0.5f ? 1 : 0;
		if (e == s.edit)
			return false;
		s.edit = e;
		return true;
	}
	int fx = s.editFx();
	if (fx >= IFX_COUNT || (slot != -2 && (slot < 0 || slot >= insertSpec(fx).count || slot >= kInsertParams)))
		return false;
	float& x = slot == -2 ? s.editMix() : s.p[fx][slot];
	float was = x;
	x = InsertState::clampSetting(v, slot == -2 ? 0 : insertSpec(fx).p[slot].steps);
	return x != was;
}

/// An InsertState as the panel reads it (atomics, published by the audio
/// thread): the effect, its position, MIX and the settings of the effect.
#define INSERT_SHOWN_BOTH  // (app) facades/Editor.hpp: the page of the window shows the settings of both slots
struct InsertShown {
	std::atomic<int> fx{IFX_NONE}, pos{INS_PRE};
	std::atomic<float> mix{1.f};
	std::atomic<float> p[kInsertParams];  // (v2) the settings of the slot shown
	std::atomic<float> other[kInsertParams];  // those of the other one
	std::atomic<int> fx2{IFX_NONE}, edit{0};  // (v2) SLOT B
	std::atomic<float> mix2{1.f};
	std::atomic<float> band{0.f}, bandHz{1000.f}, bandOct{2.f};  // slot B's BAND
	std::atomic<int> cut{0};                                     // SLIDE OFF
	InsertShown() {
		for (auto& x : p)
			x.store(0.f, std::memory_order_relaxed);
		for (auto& x : other)
			x.store(0.f, std::memory_order_relaxed);
	}
	void publish(const InsertState& s) {
		fx.store(s.fx, std::memory_order_relaxed);
		pos.store(s.pos, std::memory_order_relaxed);
		mix.store(s.mix, std::memory_order_relaxed);
		fx2.store(s.fx2, std::memory_order_relaxed);
		edit.store(s.edit, std::memory_order_relaxed);
		mix2.store(s.mix2, std::memory_order_relaxed);
		band.store(s.band, std::memory_order_relaxed);
		bandHz.store(s.bandHz, std::memory_order_relaxed);
		bandOct.store(s.bandOct, std::memory_order_relaxed);
		cut.store(s.spare[0], std::memory_order_relaxed);
		int e = s.editFx() < IFX_COUNT ? s.editFx() : IFX_NONE;
		for (int k = 0; k < kInsertParams; k++)
			p[k].store(s.p[e][k], std::memory_order_relaxed);
		const int o = s.edit ? s.fx : s.fx2;
		for (int k = 0; k < kInsertParams; k++)
			other[k].store(s.p[o < IFX_COUNT ? o : 0][k], std::memory_order_relaxed);
	}
	/// UI thread: a state to draw from (the settings of the other effects at
	/// their defaults).
	InsertState read() const {
		InsertState s;
		int f = fx.load(std::memory_order_relaxed);
		s.fx = static_cast<uint8_t>(f < 0 || f >= IFX_COUNT ? IFX_NONE : f);
		int f2 = fx2.load(std::memory_order_relaxed);
		s.fx2 = static_cast<uint8_t>(f2 < 0 || f2 >= IFX_COUNT ? IFX_NONE : f2);
		s.edit = edit.load(std::memory_order_relaxed) ? 1 : 0;
		s.pos = pos.load(std::memory_order_relaxed) == INS_POST ? INS_POST : INS_PRE;
		s.mix = mix.load(std::memory_order_relaxed);
		s.mix2 = mix2.load(std::memory_order_relaxed);
		s.band = band.load(std::memory_order_relaxed);
		s.bandHz = bandHz.load(std::memory_order_relaxed);
		s.bandOct = bandOct.load(std::memory_order_relaxed);
		s.spare[0] = cut.load(std::memory_order_relaxed) ? 1 : 0;
		for (int k = 0; k < kInsertParams; k++)
			s.p[s.editFx()][k] = p[k].load(std::memory_order_relaxed);
		return s;
	}
};

// --- the insert: its engines, the fades, the pages -------------------------------------------
/// (2026-11-17, crash test) The level guard of each effect (Insert::level()):
/// how far over what comes in its wet side may go (linear; 6 dB, or 3 dB over
/// what its defaults give on a chord when they are louder: 808, RAT, FOLD,
/// CRUSH, RE-201), and how far it is brought up when it falls far under (1:
/// never). Measured with tools/fix_insert_levels.cpp.
inline float insertAllow(int f) {
	switch (f) {
		// (FIX5, reanalysis 3: all at the top RAT came out +9.9 dB, 808 +8.8, FOLD
		// +8.4, RE-201 +6.2) +6 dB as the others: within 6 dB of what comes in.
		case IFX_808: return 2.f;
		case IFX_RAT: return 2.f;
		case IFX_RE201: return 2.f;
		case IFX_CRUSH: return 2.f;
		case IFX_FOLD: return 2.f;
		case IFX_EQ: return 0.f;        // never: a boost is what it is for (its own +-15 dB)
		case IFX_REPEAT:
		case IFX_BOUNCE:
		case IFX_REVERSE: return 0.f;   // never: they play back what came, at its level
		default:
			// (fusion) SONS4's own: MULTIBAND / TRANSIENT never, PITCH +9 dB.
			if (f >= IFX_TREMOLO && f < IFX_TREMOLO + sons4::kS4Fx)
				return sons4::allow(f - IFX_TREMOLO);
			if (f >= IFX_FUZZ && f < IFX_FUZZ + fix5::kF5Fx)  // (FIX5)
				return fix5::allow(f - IFX_FUZZ);
			if (f >= IFX_SMILE && f < IFX_SMILE + insv2::kV2Fx)  // (v2)
				return insv2::allow(f - IFX_SMILE);
			if (f >= IFX_PULTEC && f < IFX_PULTEC + ins12::kX12Fx)  // (lot 0312)
				return ins12::allow(f - IFX_PULTEC);
			if (f >= IFX_GTRAMP && f < IFX_GTRAMP + insgtr::kGtrFx)  // (lot 0812H)
				return insgtr::allow(f - IFX_GTRAMP);
			if (f >= IFX_MORPH && f < IFX_MORPH + ins15::kX15Fx)  // (lot1512 effets)
				return ins15::allow(f - IFX_MORPH);
			if (f >= IFX_ERBE && f < IFX_ERBE + ins24::kX24Fx)  // (lot 2412)
				return ins24::allow(f - IFX_ERBE);
			if (f >= IFX_XONE && f < IFX_XONE + ins25::kX25Fx)
				return ins25::allow(f - IFX_XONE);
			if (f >= IFX_STRETCH && f < IFX_STRETCH + ins26::kX26Fx)
				return ins26::allow(f - IFX_STRETCH);
			if (f >= IFX_NONLIN && f < IFX_NONLIN + ins27::kX27Fx)  // (lot 2512b)
				return ins27::allow(f - IFX_NONLIN);
			if (f >= IFX_CHAINSAW && f < IFX_CHAINSAW + ins28::kX28Fx)  // (lot 2512c)
				return ins28::allow(f - IFX_CHAINSAW);
			if (f >= IFX_FLIPDYN && f < IFX_FLIPDYN + ins29::kX29Fx)  // (lot 6, effets)
				return ins29::allow(f - IFX_FLIPDYN);
			if (f >= IFX_ORBIT && f < IFX_ORBIT + ins30::kX30Fx)  // (lot 2812)
				return ins30::allow(f - IFX_ORBIT);
			return 2.f;  // +6 dB (an effect added later too)
	}
}
/// (2026-11-17) Seconds of nothing in and out after which effect `f` sleeps
/// (Insert::apply()): the echoes and the spring longer than their longest
/// time; 0 = never (what plays back a memory later: REPEAT, VINYL's stop,
/// BOUNCE, REVERSE).
inline float insertIdleSeconds(int f) {
	switch (f) {
		// (corr console, A13) They slept never (what they keep plays later): now
		// once silent in and out for longer than what they keep. REPEAT: its
		// slice (1 s at most); VINYL: its brake's line (2 s); REVERSE: two
		// windows (4.1 s each) and its room; BOUNCE: no voice left either
		// (Insert::engineQuiet()).
		case IFX_REPEAT: return 1.2f;
		case IFX_VINYL: return 2.2f;
		case IFX_BOUNCE: return 0.05f;
		case IFX_REVERSE: return 8.8f;
		// (fusion) VOCODER: its modulator (another machine, VOX IN) and its
		// carrier (CANOPEE) speak while nothing comes in. (corr console, A13)
		// Asleep only while they are silent too (Insert::engineQuiet() reads
		// them every sample, asleep or not), its bands let go.
		case IFX_VOCODER: return 0.3f;
		case IFX_MEMORY:
		case IFX_DM2:
		case IFX_RE201:
		case IFX_COMB:
		case IFX_SPRING: return 2.5f;
		// (FIX2, re-analysis: a hit then silence put them to sleep before they spoke)
		case IFX_CONV: return sons3::kPreMaxSeconds + 0.15f;  // the reverb waits its pre-delay
		case IFX_GRAINS: return 2.6f;                         // the grains read up to 2.5 s back
		case IFX_SPECTRAL: return 1.f;                        // its frames and its FADE
		default:
			// (fusion) SONS4's own: the sync and grain delays longer than their gaps.
			if (f >= IFX_TREMOLO && f < IFX_TREMOLO + sons4::kS4Fx)
				return sons4::idleSeconds(f - IFX_TREMOLO);
			if (f >= IFX_FUZZ && f < IFX_FUZZ + fix5::kF5Fx)  // (FIX5)
				return fix5::idleSeconds(f - IFX_FUZZ);
			if (f >= IFX_SMILE && f < IFX_SMILE + insv2::kV2Fx)  // (v2)
				return insv2::idleSeconds(f - IFX_SMILE);
			if (f >= IFX_PULTEC && f < IFX_PULTEC + ins12::kX12Fx)  // (lot 0312)
				return ins12::idleSeconds(f - IFX_PULTEC);
			if (f >= IFX_GTRAMP && f < IFX_GTRAMP + insgtr::kGtrFx)  // (lot 0812H)
				return insgtr::idleSeconds(f - IFX_GTRAMP);
			if (f >= IFX_MORPH && f < IFX_MORPH + ins15::kX15Fx)  // (lot1512 effets)
				return ins15::idleSeconds(f - IFX_MORPH);
			if (f >= IFX_ERBE && f < IFX_ERBE + ins24::kX24Fx)  // (lot 2412)
				return ins24::idleSeconds(f - IFX_ERBE);
			if (f >= IFX_XONE && f < IFX_XONE + ins25::kX25Fx)
				return ins25::idleSeconds(f - IFX_XONE);
			if (f >= IFX_STRETCH && f < IFX_STRETCH + ins26::kX26Fx)
				return ins26::idleSeconds(f - IFX_STRETCH);
			if (f >= IFX_NONLIN && f < IFX_NONLIN + ins27::kX27Fx)  // (lot 2512b)
				return ins27::idleSeconds(f - IFX_NONLIN);
			if (f >= IFX_CHAINSAW && f < IFX_CHAINSAW + ins28::kX28Fx)  // (lot 2512c)
				return ins28::idleSeconds(f - IFX_CHAINSAW);
			if (f >= IFX_FLIPDYN && f < IFX_FLIPDYN + ins29::kX29Fx)  // (lot 6, effets)
				return ins29::idleSeconds(f - IFX_FLIPDYN);
			if (f >= IFX_ORBIT && f < IFX_ORBIT + ins30::kX30Fx)  // (lot 2812)
				return ins30::idleSeconds(f - IFX_ORBIT);
			return 0.05f;
	}
}
/// (FIX5) +18 dB (was +12): AUTO WAH at its top fell 21-27 dB under the dry.
/// (FIX5, reanalysis 3) The others whose level falls only as a side effect of
/// their sound (not a gate, a duck, a stop: GATE, PUMP, VINYL, REVERSE,
/// HARDGATE keep their silences): LESLIE far away, SPECTRAL and CONV at their
/// top +18 dB; DJ FILT at its ends (32 Hz / 10 kHz) +24 dB, a level-kept DJ
/// filter. Brought up to 6 dB under what comes in, while it plays.
inline float insertLift(int f) {
	switch (f) {
		case IFX_WAH:
		case IFX_VOWEL:
		case IFX_LESLIE:
		case IFX_SPECTRAL:
		case IFX_CONV: return 7.943f;
		case IFX_DJ: return 7.943f;  // (v10 console) +18 dB as the others (+24: FILTER at 1 lifted the hats to +3.2 dBTP)
		default:
			if (f >= IFX_PULTEC && f < IFX_PULTEC + ins12::kX12Fx)  // (lot 0312)
				return ins12::lift(f - IFX_PULTEC);
			if (f >= IFX_GTRAMP && f < IFX_GTRAMP + insgtr::kGtrFx)  // (lot 0812H)
				return insgtr::lift(f - IFX_GTRAMP);
			return f >= IFX_SMILE && f < IFX_SMILE + insv2::kV2Fx ? insv2::lift(f - IFX_SMILE) : 1.f;  // (v2)
	}
}
/// (FIX5, reanalysis 3) The output-level knob of a replica (VIBE VOLUME, 808
/// LEVEL, RAT VOLUME, FOLD LEVEL, RE-201 INPUT) at 0 made the insert silent:
/// under its floor it stays there (about 20-25 dB under its default; above,
/// the knob as it was, to the sample). -1: no such knob.
inline int insertLevelKnob(int f) {
	switch (f) {
		case IFX_VIBE: return 3;
		case IFX_808: return 2;
		case IFX_RAT: return 2;
		case IFX_FOLD: return 4;
		case IFX_RE201: return 7;
		default: return -1;
	}
}
/// (v10 console) The wet side's trim, dB, at every setting: the effects whose
/// defaults sat far from the dry on the console's loop (SCREAMER and RAT +6.0,
/// FOLD +5.2, LARSEN +4.7 (+8.4 in BRUME and FRICHE), LA-2A +3.9) brought within
/// 2.5 dB; COMP (-6.3) +2 dB only. 0 for the others (untouched, to the sample).
inline float insertTrimDb(int f) {
	switch (f) {
		case IFX_808: return -4.f;
		case IFX_RAT: return -5.5f;
		case IFX_FOLD: return -3.5f;
		case IFX_LARSEN: return -3.f;
		case IFX_LA2A: return -2.5f;
		// (corrfiltres, S8) 3 to 4 dB over the dry on drums, bass and pad alike (MIX 100 %)
		case IFX_JUNO: return -3.8f;
		case IFX_SPRING: return -3.3f;
		case IFX_API550: return -3.2f;
		case IFX_CRUSH: return -3.1f;
		case IFX_RE201: return -3.f;
		case IFX_COMP: return 2.f;  // (its attack lets the hits through: more pushed them to the ceiling)
		default: return 0.f;
	}
}
/// The floor of each (their laws differ: VIBE, 808, RAT are audio tapers).
inline float insertLevelFloor(int f) { return f == IFX_VIBE || f == IFX_808 || f == IFX_RAT ? 0.2f : 0.06f; }

struct Insert {
	InsertState s;

	// The engines, one of each (two of the mono ones), made with the insert.
	std::unique_ptr<vibe::Engine> vibe;
	std::unique_ptr<memoryman::Engine> memory;
	std::unique_ptr<sdd320::Engine> dim;
	std::unique_ptr<p90::Engine> phaser;
	std::unique_ptr<dm2::Engine> delay;
	std::unique_ptr<drivefx::Screamer> screamer[2];
	std::unique_ptr<drivefx::Rat> rat[2];
	std::unique_ptr<drivefx::LowPass101> lp[2];
	// The Space Echo: made on the UI thread when it is first wanted (16 MB of
	// tape), handed over through echoReady, kept until the insert goes.
	re201::Engine* echo = nullptr;               // the audio thread's
	std::atomic<re201::Engine*> echoReady{nullptr};
	std::atomic<bool> echoWanted{false};
	std::atomic<float> srShared{48000.f};
	// The house's effects (machines/insert/house/House.hpp): Small made with
	// the insert, Big (REPEAT, VINYL, SPRING: 1.5 MB at 48 kHz) as the Space
	// Echo is, on the UI thread when it is first wanted.
	std::unique_ptr<housefx::Small> house;
	// (2026-11-05) The Dynamics, and the dry side's wait (insertLatency()).
	std::unique_ptr<insdyn::Comp> comp;
	std::unique_ptr<insdyn::Eq> eq;
	std::unique_ptr<insdyn::Limit> limit;
	std::unique_ptr<insleslie::Leslie> leslie;  // (2026-11-17, SONS2) about 40 kB
	static constexpr int kDryMax = 4096;  // (lot 2512b; 512 before) CODEC: a frame, to 96 kHz
	float dryRing[2][kDryMax] = {};
	int dryPos = 0, dryLag = 0;
	housefx::Big* big = nullptr;                  // the audio thread's
	std::atomic<housefx::Big*> bigReady{nullptr};
	std::atomic<bool> bigWanted{false};
	// (2026-11-17, Dekel) BOUNCE's grains, REVERSE's windows (3 MB at 48 kHz).
	InsertLazy<housefx::Bounce> bounce;
	InsertLazy<housefx::Reverse> reverse;
	// (2026-11-17, SONS2 voix) VOCODER: its bank (about 8 kB), what it reads of
	// the voice bus (a pair a cell read: the modulator, CANOPEE), the chord's watch.
	std::unique_ptr<housefx::Vocoder> vocoder;
	int64_t vocSeen[2] = {-1, -1};
	int vocSame[2] = {0, 0};
	int vocChordCount = 0;
	// (FIX2) the dip of a change, the stand-ins of a missing modulator / carrier, VOX's level
	float vocQ[kInsertParams] = {}, vocGain = 1.f, vocSelf = 0.f, vocCarSelf = 0.f, vocEnv = 0.f, vocAgc = 1.f, vocEnvCoef = 0.f;
	int vocKey = -1, vocDip = 0;
	int crushModel = -1, crushDip = 0;  // (FIX2) CRUSH's MODEL: a dip to the clean sound
	float crushG = 1.f;
	// (2026-11-17, SONS3) the Sound Design: each made on the UI thread when first wanted.
	sons3::InsertFx s3;
	static int s3Place(int f) { return f >= IFX_CONV && f < IFX_CONV + sons3::kS3Fx ? f - IFX_CONV : -1; }
	// (2026-11-18, SONS4) the ten of the lot: each made on the UI thread when first wanted.
	sons4::InsertFx s4;
	static int s4Place(int f) { return f >= IFX_TREMOLO && f < IFX_TREMOLO + sons4::kS4Fx ? f - IFX_TREMOLO : -1; }
	// (2026-11-19, FIX5) FUZZ, HARDGATE, SHUFFLE: each made on the UI thread when first wanted.
	fix5::InsertFx f5;
	static int f5Place(int f) { return f >= IFX_FUZZ && f < IFX_FUZZ + fix5::kF5Fx ? f - IFX_FUZZ : -1; }
	// (2026-11-23, lot v2 moteurs) the sixteen of machines/insert/v2: each made on the UI thread when first wanted.
	insv2::InsertFx v2;
	static int v2Place(int f) { return f >= IFX_SMILE && f < IFX_SMILE + insv2::kV2Fx ? f - IFX_SMILE : -1; }
	// (2026-12-03, lot 0312 effets) the ten of machines/insert/x0312: each made on the UI thread when first wanted.
	ins12::InsertFx x12;
	static int x12Place(int f) { return f >= IFX_PULTEC && f < IFX_PULTEC + ins12::kX12Fx ? f - IFX_PULTEC : -1; }
	// (2026-12-09, lot 0812H entree) the Guitar family: each made on the UI thread when first wanted.
	insgtr::InsertFx gtr;
	insdeess::DeEss deess;  // (lot 1212 jointures) small: always here
	InsertLazy<housefx::FilterPlus> fplus;  // (corr console, A5) FILTER+ (RACINE's cells: made when chosen)
	static int gtrPlace(int f) { return f >= IFX_GTRAMP && f < IFX_GTRAMP + insgtr::kGtrFx ? f - IFX_GTRAMP : -1; }
	// (lot1512 effets) the five of machines/insert/x1512: each made on the UI thread when first wanted.
	ins15::InsertFx x15;
	static int x15Place(int f) { return f >= IFX_MORPH && f < IFX_MORPH + ins15::kX15Fx ? f - IFX_MORPH : -1; }
	ins24::InsertFx x24;  // (lot 2412) ERBE, SPACE ST, the same way
	static int x24Place(int f) { return f >= IFX_ERBE && f < IFX_ERBE + ins24::kX24Fx ? f - IFX_ERBE : -1; }
	ins25::InsertFx x25;  // (lot 2412) XONE .. ECHOPHN, the same way
	static int x25Place(int f) { return f >= IFX_XONE && f < IFX_XONE + ins25::kX25Fx ? f - IFX_XONE : -1; }
	ins26::InsertFx x26;  // (lot 2512) STRETCH .. BIASTUBE, the same way
	static int x26Place(int f) { return f >= IFX_STRETCH && f < IFX_STRETCH + ins26::kX26Fx ? f - IFX_STRETCH : -1; }
	ins27::InsertFx x27;  // (lot 2512b) NONLIN .. PLL, the same way
	static int x27Place(int f) { return f >= IFX_NONLIN && f < IFX_NONLIN + ins27::kX27Fx ? f - IFX_NONLIN : -1; }
	ins28::InsertFx x28;  // (lot 2512c) CHAINSAW .. FORMANT, the same way
	static int x28Place(int f) { return f >= IFX_CHAINSAW && f < IFX_CHAINSAW + ins28::kX28Fx ? f - IFX_CHAINSAW : -1; }
	ins29::InsertFx x29;  // (lot 6, effets) FLIPDYN .. BITSEQ, the same way
	static int x29Place(int f) { return f >= IFX_FLIPDYN && f < IFX_FLIPDYN + ins29::kX29Fx ? f - IFX_FLIPDYN : -1; }
	ins30::InsertFx x30;  // (lot 2812) ORBIT3D, CLEANUP, the same way
	static int x30Place(int f) { return f >= IFX_ORBIT && f < IFX_ORBIT + ins30::kX30Fx ? f - IFX_ORBIT : -1; }
	// (2026-11-23, lot v2 moteurs) SLOT B: a second insert of its own (every
	// engine again), made on the UI thread the first time B is chosen (about
	// 100 kB and what its effect needs), kept until the insert goes. It plays
	// right after A, where the chain sits (chainPos follows s.pos with a fade);
	// its effect, its MIX and its settings come from s (fx2, mix2, p[fx2]).
	Insert* chain = nullptr;  // the audio thread's
	std::atomic<Insert*> chainReady{nullptr};
	std::atomic<bool> chainWanted{false};
	uint8_t chainPos = INS_PRE;

	float sr = 48000.f;
	uint8_t cur = IFX_NONE;     // the effect that sounds now
	uint8_t curPos = INS_PRE;   // where it sounds now
	float gain = 0.f;           // the fade, 0..1
	float fadeStep = 1.f / 240.f;
	// (v10 console) The late dry (dryLag) against the dry as it comes: 1 while
	// the effect plays, 0 before it comes and after it goes (crossfaded at
	// fadeStep); `hold`: samples the new engine runs unheard before its wet
	// side fades in (its latency and kWarmSeconds: it starts cold).
	float lagW = 1.f;
	int hold = 0;
	// (v10) the wet side comes in over 20 ms (5 ms out): a drive brought in at
	// +6 to +9 LU (FUZZ, CRUSH, FOLD, LARSEN in BRUME / FRICHE) no longer snaps in.
	float fadeInStep = 1.f / 960.f;
	static constexpr float kWarmSeconds = 0.02f;
	/// The time an engine takes to give its steady sound from cold, past its
	/// latency (a chorus's line fills: DIM 320's first sound came in at 15 ms,
	/// a step); PITCH reads 50 ms windows (they start on an empty line).
	static float warmSeconds(int f) { return f == IFX_PITCH ? 0.06f : kWarmSeconds; }
	int warmFor(int f) const { return f == IFX_NONE ? 0 : dryLag + static_cast<int>(warmSeconds(f) * sr); }
	float mixNow = 1.f, mixCoef = 0.01f;
	float peak = 0.f;           // what it gave, for the tests
	// (2026-11-17) Asleep after idleAfter samples of nothing (apply()).
	static constexpr float kIdleVolts = 1e-4f;
	int idle = 0, idleAfter = 0;  // (set for the effect by resetEngine())
	// (lot 0812E inserts, CPU) The effect may rest at MIX 0: its tail is short
	// (it sleeps after 50 ms or less; not the echoes, reverbs, grains, loops).
	bool restOk = false;
	float wetEnv = 0.f, envCoef = 0.002f;  // (FIX2) the Space Echo's mean out, for its sleep
	float trimG = 1.f;  // (v10) insertTrimDb() of the effect that sounds
	// (2026-11-17) The level guard (level()): what comes in and what the effect
	// gives (mean squares over 0.4 s), the gain that holds it.
	float msIn = 0.f, msWet = 0.f, guard = 1.f, guardTo = 1.f;
	float msCoef = 0.f, downCoef = 0.f, upCoef = 0.f;
	float msFast = 0.f, fastCoef = 0.f;  // what comes in over 30 ms
	// (FIX2) after a flush: the tails held to their own level (level())
	float msWetFast = 0.f, flushRef = 0.f, guardPlay = 1.f, tailFloor = 0.f;
	int afterTicks = 0;
	bool afterFlush = false, recover = false;
	// (v10 console, pass 2) LA-2A: its ceiling comes down with GAIN, 10 V at 0.3
	// and under (as before) to 8.5 V from 0.5 on: what is squared at 10 V
	// passes between the samples (+1.1 dBTP on the first hits). Only what
	// passes 80 % of it is bent: the level stays. (What comes in over 0 dBTP
	// by itself can still come out over it.)
	float ceilK = 1.f;
	float ceilFor(int f) const {
		if (f != IFX_LA2A)
			return 1.f;
		float g = (playedMask && playedFx == f && ((playedMask >> 1) & 1u)) ? played[1] : s.p[f][1];
		float t = (g - 0.3f) / 0.2f;
		return 1.f - 0.15f * (t < 0.f ? 0.f : (t > 1.f ? 1.f : t));
	}
	int guardTick = 0;

	// (2026-11-13, ultime) What the machine's MOD and step locks make of the
	// effect's settings for this sample (core/InsertMod.hpp): play() before
	// pre(), post() forgets it. Never called: the settings as they are.
	float played[kInsertParams] = {};
	uint8_t playedMask = 0;
	uint8_t playedFx = IFX_NONE;
	/// Setting `k` of effect `fx` plays at `v` this sample (its own units,
	/// clamped as the state is); an effect that is not the one chosen is ignored.
	void play(int fx, int k, float v) {
		if (fx <= IFX_NONE || fx >= IFX_COUNT || fx != s.fx || k < 0 || k >= kInsertParams || k >= kInsertSpecs[fx].count)
			return;
		if (playedMask && playedFx != fx)
			playedMask = 0;
		playedFx = static_cast<uint8_t>(fx);
		played[k] = InsertState::clampSetting(v, kInsertSpecs[fx].p[k].steps);
		playedMask = static_cast<uint8_t>(playedMask | (1u << k));
	}

	// The panel (UI thread): which effect, and the menu's ask.
	std::atomic<int> shownFx{IFX_NONE};
	std::atomic<int> ask{-1};
	InsertShown shown;  // the whole state, for the editor of the panel

	Insert() {
		insertWalk();  // (corrlis) made here, not at the first turn of encoder 1 on the audio thread
		vibe = std::make_unique<vibe::Engine>();
		memory = std::make_unique<memoryman::Engine>();
		dim = std::make_unique<sdd320::Engine>();
		phaser = std::make_unique<p90::Engine>();
		delay = std::make_unique<dm2::Engine>();
		for (int c = 0; c < 2; c++) {
			screamer[c] = std::make_unique<drivefx::Screamer>();
			rat[c] = std::make_unique<drivefx::Rat>();
			lp[c] = std::make_unique<drivefx::LowPass101>();
		}
		house = std::make_unique<housefx::Small>();
		comp = std::make_unique<insdyn::Comp>();
		eq = std::make_unique<insdyn::Eq>();
		limit = std::make_unique<insdyn::Limit>();
		vocoder = std::make_unique<housefx::Vocoder>();
		leslie = std::make_unique<insleslie::Leslie>();
		setSampleRate(48000.f);
	}
	~Insert() {
		const Insert* me = this;  // (lot1512 effets) no longer on the display
		shownLast().compare_exchange_strong(me, nullptr);
		delete echoReady.load(std::memory_order_acquire);
		delete bigReady.load(std::memory_order_acquire);
		delete chainReady.load(std::memory_order_acquire);  // (v2)
	}
	Insert(const Insert&) = delete;
	Insert& operator=(const Insert&) = delete;
	/// UI thread, at each frame: makes the Space Echo (and the house's Big)
	/// when it is wanted (the effect chosen, or asked by the menu) and not
	/// there yet.
	void serviceUi() {
		int a = ask.load(std::memory_order_relaxed);
		bounce.service(s.fx == IFX_BOUNCE || a == IFX_BOUNCE, srShared.load(std::memory_order_relaxed));
		reverse.service(s.fx == IFX_REVERSE || a == IFX_REVERSE, srShared.load(std::memory_order_relaxed));
		s3.serviceUi(s3Place(s.fx), s3Place(a), srShared.load(std::memory_order_relaxed));  // (SONS3)
		s4.serviceUi(s4Place(s.fx), s4Place(a), srShared.load(std::memory_order_relaxed));  // (SONS4)
		f5.serviceUi(f5Place(s.fx), f5Place(a), srShared.load(std::memory_order_relaxed));  // (FIX5)
		v2.serviceUi(v2Place(s.fx), v2Place(a), srShared.load(std::memory_order_relaxed));  // (v2)
		x12.serviceUi(x12Place(s.fx), x12Place(a), srShared.load(std::memory_order_relaxed));  // (lot 0312)
		gtr.serviceUi(gtrPlace(s.fx), gtrPlace(a), srShared.load(std::memory_order_relaxed));  // (lot 0812H)
		fplus.service(s.fx == IFX_FPLUS || a == IFX_FPLUS, srShared.load(std::memory_order_relaxed));  // (corr console, A5)
		x15.serviceUi(x15Place(s.fx), x15Place(a), srShared.load(std::memory_order_relaxed));  // (lot1512 effets)
		x24.serviceUi(x24Place(s.fx), x24Place(a), srShared.load(std::memory_order_relaxed));  // (lot 2412)
		x25.serviceUi(x25Place(s.fx), x25Place(a), srShared.load(std::memory_order_relaxed));
		x26.serviceUi(x26Place(s.fx), x26Place(a), srShared.load(std::memory_order_relaxed));
		x27.serviceUi(x27Place(s.fx), x27Place(a), srShared.load(std::memory_order_relaxed));
		x28.serviceUi(x28Place(s.fx), x28Place(a), srShared.load(std::memory_order_relaxed));
		x29.serviceUi(x29Place(s.fx), x29Place(a), srShared.load(std::memory_order_relaxed));
		x30.serviceUi(x30Place(s.fx), x30Place(a), srShared.load(std::memory_order_relaxed));
		// (v2) SLOT B: its insert, then what its effect needs (its own serviceUi).
		if (!chainReady.load(std::memory_order_acquire) && (s.fx2 != IFX_NONE || chainWanted.load(std::memory_order_relaxed))) {
			Insert* c = new Insert;
			c->setSampleRate(srShared.load(std::memory_order_relaxed));
			c->s.fx = s.fx2;
			chainReady.store(c, std::memory_order_release);
		}
		if (Insert* c = chainReady.load(std::memory_order_acquire))
			c->serviceUi();
		if (!bigReady.load(std::memory_order_acquire) &&
		    (bigWanted.load(std::memory_order_relaxed) || insertNeedsBig(s.fx) || insertNeedsBig(a))) {
			housefx::Big* b = new housefx::Big;
			b->setSampleRate(srShared.load(std::memory_order_relaxed));
			bigReady.store(b, std::memory_order_release);
		}
		if (echoReady.load(std::memory_order_acquire))
			return;
		if (!echoWanted.load(std::memory_order_relaxed) && s.fx != IFX_RE201 && a != IFX_RE201)
			return;
		re201::Engine* e = new re201::Engine;
		e->setSampleRate(srShared.load(std::memory_order_relaxed));
		echoReady.store(e, std::memory_order_release);
	}
	/// True when the effect `f` can sound now (the Space Echo, the house's
	/// Big, once made).
	bool ready(int f) {
		if (f == IFX_BOUNCE)
			return bounce.take();
		if (f == IFX_REVERSE)
			return reverse.take();
		if (s3Place(f) >= 0)
			return s3.ready(s3Place(f));  // (SONS3)
		if (s4Place(f) >= 0)
			return s4.ready(s4Place(f));  // (SONS4)
		if (f5Place(f) >= 0)
			return f5.ready(f5Place(f));  // (FIX5)
		if (v2Place(f) >= 0)
			return v2.ready(v2Place(f));  // (v2)
		if (x12Place(f) >= 0)
			return x12.ready(x12Place(f));  // (lot 0312)
		if (gtrPlace(f) >= 0)
			return gtr.ready(gtrPlace(f));  // (lot 0812H)
		if (f == IFX_FPLUS)
			return fplus.take();  // (corr console, A5)
		if (x15Place(f) >= 0)
			return x15.ready(x15Place(f));  // (lot1512 effets)
		if (x24Place(f) >= 0)
			return x24.ready(x24Place(f));  // (lot 2412)
		if (x25Place(f) >= 0)
			return x25.ready(x25Place(f));
		if (x26Place(f) >= 0)
			return x26.ready(x26Place(f));
		if (x27Place(f) >= 0)
			return x27.ready(x27Place(f));
		if (x28Place(f) >= 0)
			return x28.ready(x28Place(f));
		if (x29Place(f) >= 0)
			return x29.ready(x29Place(f));
		if (x30Place(f) >= 0)
			return x30.ready(x30Place(f));
		if (insertNeedsBig(f)) {
			if (!big)
				big = bigReady.load(std::memory_order_acquire);
			if (!big)
				bigWanted.store(true, std::memory_order_relaxed);
			return big != nullptr;
		}
		if (f != IFX_RE201)
			return true;
		if (!echo)
			echo = echoReady.load(std::memory_order_acquire);
		if (!echo)
			echoWanted.store(true, std::memory_order_relaxed);
		return echo != nullptr;
	}
	/// Allocates (the Space Echo's tape): never on the audio thread but where
	/// the machine sets its own sample rate.
	void setSampleRate(float rate) {
		rideRel = std::exp(-1.f / (0.15f * (rate > 1000.f ? rate : 48000.f)));  // (corr console, A4)
		rideAtt = 1.f - std::exp(-1.f / (0.001f * (rate > 1000.f ? rate : 48000.f)));
		sr = rate > 1000.f ? rate : 48000.f;
		vibe->setSampleRate(sr);
		memory->setSampleRate(sr);
		dim->setSampleRate(sr);
		phaser->setSampleRate(sr);
		delay->setSampleRate(sr);
		for (int c = 0; c < 2; c++) {
			screamer[c]->setSampleRate(sr);
			rat[c]->setSampleRate(sr);
			lp[c]->setSampleRate(sr);
		}
		house->setSampleRate(sr);
		comp->setSampleRate(sr);
		eq->setSampleRate(sr);
		limit->setSampleRate(sr);
		vocoder->setSampleRate(sr);
		leslie->setSampleRate(sr);
		srShared.store(sr, std::memory_order_relaxed);
		if (echo)
			echo->setSampleRate(sr);
		if (big)
			big->setSampleRate(sr);
		if (bounce.audio)
			bounce.audio->setSampleRate(sr);
		if (reverse.audio)
			reverse.audio->setSampleRate(sr);
		s3.setSampleRate(sr);  // (SONS3)
		s4.setSampleRate(sr);  // (SONS4)
		f5.setSampleRate(sr);  // (FIX5)
		v2.setSampleRate(sr);  // (v2)
		x12.setSampleRate(sr);  // (lot 0312)
		gtr.setSampleRate(sr);  // (lot 0812H)
		deess.setSampleRate(sr);  // (lot 1212 jointures)
		if (fplus.audio)
			fplus.audio->setSampleRate(sr);  // (corr console, A5)
		x15.setSampleRate(sr);  // (lot1512 effets)
		x24.setSampleRate(sr);  // (lot 2412)
		x25.setSampleRate(sr);
		x26.setSampleRate(sr);
		x27.setSampleRate(sr);
		x28.setSampleRate(sr);
		x29.setSampleRate(sr);
		x30.setSampleRate(sr);
		if (Insert* c = chainReady.load(std::memory_order_acquire))
			c->setSampleRate(sr);  // (v2) SLOT B (not on the audio thread: where the machine sets its rate)
		fadeStep = 1.f / (0.005f * sr);
		fadeInStep = 1.f / (0.02f * sr);  // (v10)
		mixCoef = 1.f - std::exp(-1.f / (0.01f * sr));
		msCoef = 1.f - std::exp(-1.f / (0.4f * sr));
		fastCoef = 1.f - std::exp(-1.f / (0.03f * sr));
		envCoef = 1.f - std::exp(-1.f / (0.01f * sr));
		vocEnvCoef = 1.f - std::exp(-1.f / (1.f * sr));
		downCoef = 1.f - std::exp(-1.f / (0.15f * sr));
		upCoef = 1.f - std::exp(-1.f / (1.5f * sr));
		resetEngine(cur);
		clearDry();  // (v10)
	}
	/// (v10 console) The dry line emptied (a new start).
	void clearDry() {
		for (auto& c : dryRing)
			for (float& x : c)
				x = 0.f;
	}
	/// `keepGuard` (FIX2): a flush of the same effect keeps the level guard where the
	/// playing put it (it was set back to 1: an effect held 9 dB down came back that
	/// much louder on the tails that kept coming in, MEMORY -5 dB after the Stop
	/// against -15 dB while playing).
	void resetEngine(int f, bool keepGuard = false) {
		rideEnv = 0.f;  // (corr console, A4)
		rideG = 1.f;
		idle = 0;  // (2026-11-17)
		wetEnv = 0.f;
		idleAfter = static_cast<int>(insertIdleSeconds(f) * sr);
		restOk = insertIdleSeconds(f) > 0.f && insertIdleSeconds(f) <= 0.05f;
		{
			float tdb = insertTrimDb(f);  // (v10)
			trimG = tdb != 0.f ? std::pow(10.f, tdb / 20.f) : 1.f;
		}
		if (!keepGuard) {
			msIn = msWet = msFast = 0.f;
			guard = guardTo = 1.f;
			guardTick = 0;
			afterFlush = recover = false;
			ceilK = ceilFor(f);  // (v10)
		}
		msWetFast = 0.f;
		// (2026-11-05) The dry side waits as long as this effect delays.
		dryLag = insertLatency(f, sr);
		if (f == IFX_FPLUS || f == IFX_FILTER)  // (corr2 console, A5) as its model delays
			dryLag = std::min(housefx::plusLatency(modelOfFilter(f), sr), kDryMax - 1);
		lagFrom = -1;
		if (v2Place(f) >= 0) {  // (v2) as its engine says (made: f is ready)
			v2.reset(v2Place(f));
			dryLag = std::min(v2.latency(v2Place(f)), kDryMax - 1);
		}
		if (x12Place(f) >= 0) {  // (lot 0312) the same way
			x12.reset(x12Place(f));
			dryLag = std::min(x12.latency(x12Place(f)), kDryMax - 1);
		}
		if (gtrPlace(f) >= 0) {  // (lot 0812H) the same way
			gtr.reset(gtrPlace(f));
			dryLag = std::min(gtr.latency(gtrPlace(f)), kDryMax - 1);
		}
		if (x15Place(f) >= 0) {  // (lot1512 effets) the same way
			x15.reset(x15Place(f));
			dryLag = std::min(x15.latency(x15Place(f)), kDryMax - 1);
		}
		if (x24Place(f) >= 0)  // (lot 2412) no latency
			x24.reset(x24Place(f));
		if (x26Place(f) >= 0) {  // (lot 2512) BIASTUBE: its half bands' delay
			x26.reset(x26Place(f));
			dryLag = std::min(x26.latency(x26Place(f)), kDryMax - 1);
		}
		if (x27Place(f) >= 0) {  // (lot 2512b) CODEC: its frame
			x27.reset(x27Place(f));
			dryLag = std::min(x27.latency(x27Place(f)), kDryMax - 1);
		}
		if (x28Place(f) >= 0) {  // (lot 2512c) FORMANT: its frame; the half bands of two
			x28.reset(x28Place(f));
			dryLag = std::min(x28.latency(x28Place(f)), kDryMax - 1);
		}
		if (x29Place(f) >= 0) {  // (lot 6, effets) FLIPDYN: it looks 2 ms ahead
			x29.reset(x29Place(f));
			dryLag = std::min(x29.latency(x29Place(f)), kDryMax - 1);
		}
		if (x30Place(f) >= 0) {  // (lot 2812) CLEANUP: a frame late
			x30.reset(x30Place(f));
			dryLag = std::min(x30.latency(x30Place(f)), kDryMax - 1);
		}
		if (x25Place(f) >= 0) {  // (lot 2412) GENLOSS: its head's delay
			x25.reset(x25Place(f));
			dryLag = std::min(x25.latency(x25Place(f)), kDryMax - 1);
		}
		// (corr2 console, A7) what the engines say against what they do (finale2_effets
		// align at 48 kHz): MB DRIVE +2 (its dry through its crossover), TAPE +3, PULTEC -1.
		if (sr < 60000.f)
			dryLag = std::max(0, dryLag + (f == IFX_MBDRIVE ? 2 : f == IFX_TAPE ? 3 : f == IFX_PULTEC ? -1 : 0));
		// (v10 console) The dry line is no longer emptied here (a flush read zeros
		// for the latency: a click); restart() and a new rate empty it, a swap
		// does not read it before it is full again (lagW 0 for the hold).
		switch (f) {
			case IFX_COMP: comp->reset(); break;
			case IFX_EQ: eq->reset(); break;
			case IFX_LIMIT: limit->reset(); break;
			case IFX_DEESS: deess.reset(); break;  // (lot 1212 jointures)
			case IFX_FPLUS:
				if (fplus.audio)
					fplus.audio->reset();
				break;
			case IFX_VIBE: vibe->reset(); break;
			case IFX_MEMORY: memory->reset(); break;
			case IFX_DIM: dim->reset(); break;
			case IFX_P90: phaser->reset(); break;
			case IFX_DM2: delay->reset(); break;
			case IFX_808: screamer[0]->reset(); screamer[1]->reset(); break;
			case IFX_RAT: rat[0]->reset(); rat[1]->reset(); break;
			case IFX_LP101: lp[0]->reset(); lp[1]->reset(); break;
			case IFX_RE201:
				if (echo)
					echo->reset();
				break;
			case IFX_FILTER: house->filter.reset(); break;
			case IFX_DJ: house->dj.reset(); break;
			case IFX_WAH: house->wah.reset(); break;
			case IFX_VOWEL: house->vowel.reset(); break;
			case IFX_COMB: house->comb.reset(); break;
			case IFX_GATE: house->gate.reset(); break;
			case IFX_PUMP: house->pump.reset(); break;
			case IFX_CRUSH:
				house->crush.reset();
				s4.vintage.reset();  // (SONS4) MODEL
				crushModel = -1;
				crushDip = 0;
				crushG = 1.f;
				break;
			case IFX_FOLD: house->fold.reset(); break;
			case IFX_CLIP: house->clip.reset(); break;  // (v1 drives)
			case IFX_RING: house->ring.reset(); break;
			case IFX_SHIFT: house->shifter.reset(); break;
			case IFX_JUNO: house->juno.reset(); break;
			case IFX_ENSEMBLE: house->ensemble.reset(); break;
			case IFX_REPEAT:
				if (big)
					big->repeat.reset();
				break;
			case IFX_VINYL:
				if (big)
					big->vinyl.reset();
				break;
			case IFX_SPRING:
				if (big)
					big->spring.reset();
				break;
			case IFX_BOUNCE:
				if (bounce.audio)
					bounce.audio->reset();
				break;
			case IFX_REVERSE:
				if (reverse.audio)
					reverse.audio->reset();
				break;
			case IFX_GROWL: house->growl.reset(); break;
			case IFX_VOCODER:
				vocoder->reset();
				vocChordCount = 0;
				vocKey = -1;
				vocDip = 0;
				vocGain = 1.f;
				vocEnv = 0.f;
				vocAgc = 1.f;
				break;
			case IFX_LESLIE: leslie->reset(); break;
			default:
				if (s3Place(f) >= 0)
					s3.reset(s3Place(f));  // (SONS3)
				else if (s4Place(f) >= 0) {
					s4.reset(s4Place(f));  // (SONS4)
					if (f == IFX_MULTIBAND && s4.multiband.audio)
						s4.multiband.audio->guarded = true;  // (FIX2) +6 dB at most, before its knee
				}
				else if (f5Place(f) >= 0)
					f5.reset(f5Place(f));  // (FIX5)
				break;
		}
	}
	/// Everything to silence and to the state saved (a patch loaded, a reset):
	/// the effect chosen sounds at once, from its start.
	void restart() {
		smoothReset();  // (corr console, A3) the settings at their target
		flushing = false;
		cur = ready(s.fx) ? s.fx : static_cast<uint8_t>(IFX_NONE);
		curPos = s.pos;
		gain = cur != IFX_NONE ? 1.f : 0.f;
		mixNow = s.mix;
		resetEngine(cur);
		clearDry();  // (v10) from silence, as before
		lagW = 1.f;
		hold = 0;
		if (takeChain()) {  // (v2) SLOT B from its start too
			chainPos = s.pos;
			chainSync();
			chain->restart();
		}
	}

	/// (2026-11-17, crash test) Stop / ALL OFF / UNLATCH: the effect's tail
	/// (echoes, a ringing filter, a spring) goes. The wet side fades out over
	/// 5 ms, the engine is emptied, then it fades back in (no click; the dry
	/// sound under MIX goes on). Audio thread, any number of times; nothing
	/// with no effect. The machines call it where they stop their own effects.
	bool flushing = false;
	/// `stop`: the first Stop, that LAST BAR's HOLD goes over (Stop again empties it).
	void flush(bool stop = false) {
		if (cur != IFX_NONE && !(stop && x29.holds(x29Place(cur))))
			flushing = true;
		if (chain)
			chain->flush(stop);  // (v2)
	}

	// --- (v2) SLOT B ------------------------------------------------------------------------
	/// Audio thread: true once B's insert is made (asks for it when B is chosen).
	bool takeChain() {
		if (!chain)
			chain = chainReady.load(std::memory_order_acquire);
		if (!chain && s.fx2 != IFX_NONE)
			chainWanted.store(true, std::memory_order_relaxed);
		return chain != nullptr;
	}
	/// B sounds (or fades out, or the split of its BAND closes after it).
	bool chainLive() const { return s.fx2 != IFX_NONE || (chain && (chain->cur != IFX_NONE || bandSplit.modeNow != band::B_ALL)); }
	/// B's insert told what s says: its effect (none while the chain moves to
	/// the other position: out, moved, back in), its MIX, its settings.
	void chainSync() {
		uint8_t want = s.fx2;
		if (s.pos != chainPos) {
			want = IFX_NONE;
			if (chain->cur == IFX_NONE && bandSplit.modeNow == band::B_ALL)
				chainPos = s.pos;
		}
		chain->s.fx = want;
		chain->s.pos = INS_PRE;
		chain->s.mix = s.mix2;
		chain->s.spare[0] = s.spare[0];  // (corr2 console, A12) B's locks as A's
		chain->lockedA = lockedB;
		if (want != IFX_NONE)
			std::memcpy(chain->s.p[want], s.p[want], sizeof(s.p[want]));
	}
	/// One sample of B where it sits (`at` PRE or POST), its fades moved by post().
	void chainApply(float& l, float& r, int at, bool mono = false) {
		if (chain && chainPos == at && (chain->cur != IFX_NONE || bandSplit.modeNow != band::B_ALL)) {
			// (corr console, A6) BAND: only its band through B, the rest round it
			// (as late as B's latency), summed again. ALL: as before. B gone: the
			// split closes over its 10 ms (its two halves are not the sound as it came).
			const bool there = chain->cur != IFX_NONE;
			int bm = there ? s.bandMode() : static_cast<int>(band::B_ALL);
			if (bandSplit.idle(bm)) {
				chain->apply(l, r, mono);
				return;
			}
			if (bandSplit.sr != sr)
				bandSplit.setSampleRate(sr);
			float x[2] = {l, r}, in[2], rest[2];
			bandSplit.process(bm, s.bandHz, s.bandOct, x, in, rest);
			if (there)
				chain->apply(in[0], in[1], mono);
			int lag = chain->dryLag;
			if (bandLag < 0)
				bandLag = lag;
			else if (lag != bandLag && bandLagFrom < 0) {  // (corr2 console, A5)
				bandLagFrom = bandLag;
				bandLag = lag;
				bandX = 0.f;
			}
			bandRing[0][bandPos] = rest[0];
			bandRing[1][bandPos] = rest[1];
			int rd = (bandPos - bandLag) & (kDryMax - 1);
			float ol = bandRing[0][rd], orr = bandRing[1][rd];
			if (bandLagFrom >= 0) {
				int ro = (bandPos - bandLagFrom) & (kDryMax - 1);
				ol = bandRing[0][ro] + bandX * (ol - bandRing[0][ro]);
				orr = bandRing[1][ro] + bandX * (orr - bandRing[1][ro]);
				bandX += 1.f / (0.01f * sr);
				if (bandX >= 1.f)
					bandLagFrom = -1;
			}
			bandPos = (bandPos + 1) & (kDryMax - 1);
			if (band::stereoMode(bandSplit.modeNow) && bandSplit.fade > 0.f) {
				// (corr2 console, A11) B's out brought back to the side (or the centre)
				// alone: the other half stays as it came, to the bit (faded with the split).
				const float k = bandSplit.fade;
				const bool side = bandSplit.modeNow == band::B_SIDE;
				const float bs = side ? 0.5f * (in[0] - in[1]) : 0.5f * (in[0] + in[1]);
				const float pl = in[0] + ol, pr = in[1] + orr;
				const float ql = side ? ol + bs : bs + ol, qr = side ? orr - bs : bs + orr;
				l = k >= 1.f ? ql : pl + k * (ql - pl);
				r = k >= 1.f ? qr : pr + k * (qr - pr);
			}
			else {
				l = in[0] + ol;
				r = in[1] + orr;
			}
		}
	}
	core::band::Split bandSplit;  // (corr console, A6)
	// (corr console, A11) True: what comes in is a cable from outside the house
	// (a guitar, a mic: Core's channel with IN GAIN), set by its owner each
	// sample; false (every machine's insert): GTR AMP trims a machine's level.
	bool liveInput = false;
	float bandRing[2][kDryMax] = {};
	int bandPos = 0;
	// (corr2 console, A5) B's delay changed (an effect swapped, a model): the part
	// round the band read at both delays, crossfaded over 10 ms.
	int bandLag = -1, bandLagFrom = -1;
	float bandX = 1.f;
	// (corr2 console, A5) the dry side's delay changed in place (FILTER / FILTER+'s model)
	int lagFrom = -1;
	float lagX = 1.f;
	// (corr2 console, A7) MULTIBAND / MB DRIVE: their dry side through their crossover, faded in
	int apFx = -1;
	float apW = 0.f;
	/// The MODEL of FILTER / FILTER+ as saved (FILTER's six are FILTER+'s first six).
	int modelOfFilter(int f) const {
		return housefx::pos(s.p[f == IFX_FPLUS ? IFX_FPLUS : IFX_FILTER][2], f == IFX_FPLUS ? housefx::kModelsPlus : housefx::kModels);
	}

	bool sounding() const { return cur != IFX_NONE || s.fx != IFX_NONE || chainLive(); }
	/// True: pre() changes the sound now (a machine that feeds its own effects
	/// from elsewhere takes the insert's sound only then).
	bool preActive() const {
		return (cur != IFX_NONE && curPos == INS_PRE) || (chain && chainPos == INS_PRE && (chain->cur != IFX_NONE || bandSplit.modeNow != band::B_ALL));
	}

	// --- audio ---------------------------------------------------------------------------
	/// Where the machine's own effects start.
	void pre(float& l, float& r) {
		if (cur != IFX_NONE && curPos == INS_PRE)
			apply(l, r);
		chainApply(l, r, INS_PRE);  // (v2)
	}
	/// pre() on a machine whose sound is `volts` times smaller than Rack's
	/// (its own units): scaled up for the effect and back (untouched with none).
	void preScaled(float& l, float& r, float volts) {
		if (!preActive())
			return;
		float a = l * volts, b = r * volts;
		if (cur != IFX_NONE && curPos == INS_PRE)
			apply(a, b);
		chainApply(a, b, INS_PRE);  // (v2)
		l = a / volts;
		r = b / volts;
	}
	/// At the machine's very end, every sample (it moves the fades).
	void post(float& l, float& r) {
		if (diceState.load(std::memory_order_relaxed) == 2)  // (lot1512 effets) a DICE the machine took
			diceLand();
		bool b = chainLive();
		if (cur == IFX_NONE && s.fx == IFX_NONE && !b) {
			playedMask = 0;  // (2026-11-13)
			lockedA = lockedB = false;
			return;
		}
		advance();
		if (b && takeChain()) {  // (v2) SLOT B: told, its fades moved
			chainSync();
			chain->advance();
		}
		if (cur != IFX_NONE && curPos == INS_POST)
			apply(l, r);
		chainApply(l, r, INS_POST);  // (v2)
		playedMask = 0;  // (2026-11-13) the MOD and the locks: this sample only
		lockedA = lockedB = false;
	}
	/// Where the machine's own effects start, on a mono sound: what the insert
	/// gives on its two sides (a stereo effect, a Dimension D, widens it). The
	/// mono effects (808, RAT, LP 101) run once, not twice.
	void preMono(float x, float& l, float& r) {
		l = r = x;
		if (cur != IFX_NONE && curPos == INS_PRE)
			apply(l, r, true);
		chainApply(l, r, INS_PRE, cur == IFX_NONE || curPos != INS_PRE);  // (v2) mono while A left it so
	}

	void advance() {
		bool moving = s.fx != cur || (s.pos != curPos && s.fx != IFX_NONE);
		if (moving && cur == IFX_NONE && !ready(s.fx))
			moving = false;  // waiting for the Space Echo: nothing to fade
		if (flushing && !moving) {  // (2026-11-17) flush(): out, empty, back in
			gain -= fadeStep;
			if (gain <= 0.f) {
				gain = 0.f;
				if (!afterFlush) {
					guardPlay = guard;
					flushRef = std::max(msIn, msFast);
				}
				resetEngine(cur, true);
				hold = warmFor(cur);  // (v10) the emptied engine runs unheard first (its latency: nothing out yet)
				afterFlush = true;
				tailFloor = std::max(msFast, 1e-12f);
				afterTicks = 0;
				flushing = false;
			}
		}
		else if (moving) {
			flushing = false;  // the swap empties the engine anyway
			gain -= fadeStep;
			if (gain <= 0.f || cur == IFX_NONE) {
				gain = 0.f;
				// (v10 console) A late dry comes back to the sound as it comes
				// before the swap (it jumped by the latency: TAPE +24 dB, LIMIT +21).
				if (cur != IFX_NONE && dryLag > 0 && lagW > 0.f) {
					lagW -= fadeStep;
					if (lagW > 0.f) {
						mixNow += (s.mix - mixNow) * mixCoef;
						return;
					}
				}
				lagW = 0.f;
				// The Space Echo not made yet: dry until it is (serviceUi()).
				cur = ready(s.fx) ? s.fx : static_cast<uint8_t>(IFX_NONE);
				curPos = s.pos;
				resetEngine(cur);
				hold = warmFor(cur);  // (v10) its latency filled, its cold start unheard
			}
		}
		else if (hold > 0)
			hold--;  // (v10) the engine warms up, dry as it comes (or the late dry of a flush)
		else {
			if (gain < 1.f)
				gain = std::min(1.f, gain + fadeInStep);
			if (lagW < 1.f)
				lagW = std::min(1.f, lagW + fadeStep);  // (v10) the dry as late as the wet, crossfaded
		}
		mixNow += (s.mix - mixNow) * mixCoef;
	}

	void apply(float& l, float& r, bool mono = false) {
		float wl = l, wr = r;
		// (2026-11-17, crash test: 8 RE-201 or RAT ~70 % of a core) Asleep: the
		// effect gave nothing (under -100 dBFS) for 50 ms and nothing comes in:
		// it is not run until something comes (a drum's track between hits).
		float in = std::fabs(l) + std::fabs(r);
		bool inner = engineQuiet(cur);  // (corr console, A13) what speaks from inside or elsewhere
		bool sleep = idleAfter > 0 && idle >= idleAfter && in < kIdleVolts && inner;
		// (lot 0812E inserts, CPU) At rest: MIX turned to 0 and its glide
		// there (the wet side weighs exactly nothing), an effect with a short
		// tail is not run either: the output is the dry, as before to the bit;
		// its state is kept as asleep (an insert parked at MIX 0 as a bypass
		// cost as much as one playing).
		if (restOk && s.mix == 0.f && gain * mixNow == 0.f)
			sleep = true;
		// The Space Echo hisses at -70 dBFS on its own; (FIX2, re-analysis) the Juno's
		// chorus at -68.5 dBFS and the FILTER's Wasp at -74 never slept either.
		float quiet = cur == IFX_RE201 || cur == IFX_JUNO ? 0.02f : (cur == IFX_FILTER ? 0.005f : kIdleVolts);
		if (cur == IFX_ENSEMBLE || cur == IFX_MEMORY)
			quiet = 6.3e-4f;  // (corr console, A13) -90 dBFS a side: their own floor (-96 and -99 dBFS) kept them awake
		if (!sleep) {
			run(cur, l, r, wl, wr, mono);
			if (!std::isfinite(wl) || !std::isfinite(wr)) {
				resetEngine(cur);
				return;
			}
			if (trimG != 1.f) {  // (v10) the level of its defaults
				wl *= trimG;
				wr *= trimG;
			}
			// (FIX2, re-analysis: RE-201 at its defaults never slept, its hiss's peaks
			// passed 0.01 V) The Space Echo is judged on its mean (10 ms), not its peaks.
			float outNow = std::fabs(wl) + std::fabs(wr);
			if (quiet > kIdleVolts) {
				wetEnv += envCoef * (outNow - wetEnv);
				outNow = wetEnv;
			}
			if (in < kIdleVolts && outNow < quiet && inner)
				idle++;
			else
				idle = 0;
			// (2026-11-17, crash test: COMP +17 dB, 808 +16, RAT +16 at the top)
			// The level: no more than insertAllow() over what comes in.
			level(l, r, wl, wr);
			if (cur == IFX_LA2A) {  // (v10)
				ceilK += (ceilFor(cur) - ceilK) * mixCoef;
				wl = ceilK * fbguard::softCeiling(wl / ceilK);
				wr = ceilK * fbguard::softCeiling(wr / ceilK);
			}
			else {
				if (rides(cur))  // (corr console, A4) a distortion at the top: its level brought under the ceiling, not bent by it
					ride(wl, wr);
				wl = fbguard::softCeiling(wl);  // (FIX2) no crest over 10 V
				wr = fbguard::softCeiling(wr);
			}
		}
		else
			idle = idleAfter;
		// (corr2 console, A5) FILTER / FILTER+: the model changed, its delay too: the
		// dry side read at both delays and crossfaded over 10 ms (no jump in time).
		// (corr2 console, A7) GTR AMP: its 2x / 4x path, the same way. MULTIBAND: its
		// dry side through its own crossover (in phase with its bands).
		// Faded in over 10 ms once the engine runs (a swap into it: its line starts empty).
		{
			const bool mbOn = cur == IFX_MULTIBAND && s4.multiband.audio && !sleep;
			const bool mdOn = cur == IFX_MBDRIVE && s3.drive.audio && !sleep;
			if (cur != apFx || !(mbOn || mdOn)) {
				apFx = cur;
				apW = 0.f;
			}
			if (mbOn || mdOn) {
				apW = apW + 1.f / (0.01f * sr) < 1.f ? apW + 1.f / (0.01f * sr) : 1.f;
				const float al = mbOn ? s4.multiband.audio->apL : s3.drive.audio->apL;
				const float ar = mbOn ? s4.multiband.audio->apR : s3.drive.audio->apR;
				l += apW * (al - l);
				r = mono ? l : r + apW * (ar - r);
			}
		}
		if ((cur == IFX_FPLUS || cur == IFX_FILTER || cur == IFX_GTRAMP) && lagFrom < 0) {
			int want = cur == IFX_GTRAMP ? (gtr.latencyNow(gtrPlace(cur)) >= 0 ? gtr.latencyNow(gtrPlace(cur)) : dryLag)
			         : housefx::plusLatency(cur == IFX_FPLUS && fplus.audio ? fplus.audio->modelPlayed() : modelOfFilter(cur), sr);
			want = std::min(want, kDryMax - 1);
			if (want != dryLag) {
				lagFrom = dryLag;
				dryLag = want;
				lagX = 0.f;
			}
		}
		// (2026-11-05) The dry side as late as the wet (no comb under 100 %).
		if (dryLag > 0 || lagFrom >= 0) {
			dryRing[0][dryPos] = l;
			dryRing[1][dryPos] = r;
			int rd = (dryPos - dryLag) & (kDryMax - 1);
			float dl = dryRing[0][rd], dr = dryRing[1][rd];
			if (lagFrom >= 0) {  // (corr2 console, A5)
				int ro = (dryPos - lagFrom) & (kDryMax - 1);
				dl = dryRing[0][ro] + lagX * (dl - dryRing[0][ro]);
				dr = dryRing[1][ro] + lagX * (dr - dryRing[1][ro]);
				lagX += 1.f / (0.01f * sr);
				if (lagX >= 1.f)
					lagFrom = -1;
			}
			if (lagW >= 1.f) {
				l = dl;
				r = dr;
			}
			else if (lagW > 0.f) {  // (v10 console) crossfaded with the dry as it comes
				l += lagW * (dl - l);
				r += lagW * (dr - r);
			}
			dryPos = (dryPos + 1) & (kDryMax - 1);
		}
		float m = gain * mixNow * dipG;  // (corr2 console, A4) dipG: a stepped setting's dip
		l += m * (wl - l);
		r += m * (wr - r);
		float a = std::max(std::fabs(wl), std::fabs(wr));
		if (a > peak)
			peak = a;
	}

	/// (corr console, A13) False while effect `f` still has something to say
	/// that is not in its output yet: BOUNCE's voices waiting for their next
	/// bounce; VOCODER's modulator or CANOPEE carrier speaking elsewhere (read
	/// from the voice bus every sample, asleep too: it wakes when they speak).
	bool engineQuiet(int f) {
		if (f == IFX_BOUNCE) {
			if (!bounce.audio)
				return true;
			for (const auto& v : bounce.audio->v)
				if (v.on)
					return false;
			return true;
		}
		if (f != IFX_VOCODER)
			return true;
		const float* q = s.p[IFX_VOCODER];
		int m = housefx::pos(q[housefx::VQ_MOD], housefx::kVocMods);
		int c = housefx::pos(q[housefx::VQ_CARRIER], housefx::kVocCarriers);
		static constexpr int kCellOf[housefx::kVocMods] = {-1,         VB_VOX,   VB_FORET,  VB_RACINE, VB_CANOPEE, VB_CHANT,
		                                                   VB_ROSEE,   VB_BRUME, VB_RECOLTE,  // (corr2 console, A18) the new ones:
		                                                   VB_SPORE,   VB_LIANE, VB_EPINE,  VB_GRAINE, VB_FRICHE,  VB_POLLEN, VB_SOURCE};
		VoiceBus& bus = VoiceBus::get();
		float lv = 0.f, a = 0.f, b = 0.f;
		if (m != housefx::VM_SELF && bus.read(kCellOf[m], a, b, extSeen[0], extSame[0]))
			lv += std::fabs(a) + std::fabs(b);
		if (c == housefx::VC_CANOPEE && bus.read(VB_CANOPEE, a, b, extSeen[1], extSame[1]))
			lv += std::fabs(a) + std::fabs(b);
		extEnv = lv > extEnv ? lv : extEnv * 0.9995f;  // (about 40 ms at 48 kHz)
		return extEnv < kIdleVolts;
	}
	int64_t extSeen[2] = {-1, -1};
	int extSame[2] = {0, 0};
	float extEnv = 0.f;
	/// (corr console, A4) The distortions (FUZZ, CLIP, AMP, MB DRIVE, GTR AMP; COMP and its MAKEUP)
	/// at the top come out as squares over 8 V: the soft ceiling (fbguard) bent
	/// them at the rate, and what it bends folds back (CLIP at the top: -39 dB).
	/// Their peaks are held under 7.5 V by a gain that follows them (at once up,
	/// 150 ms down, glided 1 ms): a level, no bend; under 7.5 V, untouched (the
	/// gain exactly 1).
	static bool rides(int f) {
		return f == IFX_FUZZ || f == IFX_CLIP || f == IFX_AMP || f == IFX_MBDRIVE || f == IFX_GTRAMP || f == IFX_COMP;
	}
	float rideEnv = 0.f, rideG = 1.f, rideRel = 0.9999f, rideAtt = 0.02f;
	void ride(float& wl, float& wr) {
		float a = std::max(std::fabs(wl), std::fabs(wr));
		rideEnv = a > rideEnv ? a : rideEnv * rideRel;
		float want = rideEnv > 7.5f ? 7.5f / rideEnv : 1.f;
		rideG += (want < rideG ? rideAtt : 10.f * (1.f - rideRel)) * (want - rideG);
		if (rideG > 0.99995f && want >= 1.f)
			rideG = 1.f;
		if (rideG < 1.f) {
			wl *= rideG;
			wr *= rideG;
		}
	}
	/// (2026-11-17, crash test) The level of the wet side held near what comes
	/// in: at most insertAllow() over it (an effect pushed to the top no longer
	/// jumps 16 dB), at most insertLift() brought up when it falls far under
	/// (VOWEL, AUTO WAH). Slow (0.4 s means, 0.15 s down, 1.5 s up): a level,
	/// not a compressor; it waits while nothing comes in (the echoes' tails ring
	/// on at the gain they had). Under the limits (the defaults): untouched.
	void level(float l, float r, float& wl, float& wr) {
		float e = 0.5f * (l * l + r * r);
		msIn += msCoef * (e - msIn);
		msFast += fastCoef * (e - msFast);
		msWet += msCoef * (0.5f * (wl * wl + wr * wr) - msWet);
		float we = 0.5f * (wl * wl + wr * wr);
		msWetFast += fastCoef * (we - msWetFast);
		if (++guardTick >= 32) {
			guardTick = 0;
			// (FIX2, re-analysis: MEMORY at the top, emptied by the Stop, came back
			// at -5 dB on the tails of the voices still sounding, louder than while
			// playing) After a flush, as long as no note comes again, the wet side
			// is held to the level of what still comes in (0 dB over the tails).
			if (afterFlush) {
				// A note again: what comes in rises 6 dB over its lowest since the
				// flush (tails only fall), or still plays at its level 1.5 s on (a drone).
				tailFloor = std::min(msFast, tailFloor * 1.0005f);
				afterTicks++;
				bool rises = msFast > 4.f * tailFloor;
				bool held = afterTicks * 32 > static_cast<int>(1.5f * sr) && msFast > 0.25f * flushRef;
				if (msFast > 1e-4f && (rises || held)) {
					afterFlush = false;  // notes again: the guard of the playing
					guardTo = guardPlay;
					recover = true;
				}
				else if (msFast > 1e-10f)
					guardTo = std::min(guardPlay, std::sqrt(msFast / std::max(msWetFast, 1e-12f)));
			}
			// Only while something is played (not while it dies away: a tail
			// of echoes is not pulled down as the notes stop).
			else if (msFast > 1e-4f && msFast > 0.25f * msIn) {
				float ratio = std::sqrt(msIn / std::max(msWet, 1e-12f));
				float up = insertAllow(cur), lift = insertLift(cur);
				guardTo = up > 0.f ? std::min(1.f, up * ratio) : 1.f;
				if (lift > 1.f && guardTo >= 1.f)
					guardTo = std::max(1.f, std::min(lift, ratio * 0.5f));  // (FIX5) brought up to 6 dB under (was 9: AUTO WAH -9.5 dB on drums)
			}
		}
		bool quick = afterFlush || recover;
		if (recover && std::fabs(guardTo - guard) < 0.01f)
			recover = false;
		guard += (quick ? fastCoef : (guardTo < guard ? downCoef : upCoef)) * (guardTo - guard);
		wl *= guard;
		wr *= guard;
	}

	// --- (corr console, A3) the settings of the effect played, smoothed ----------------
	// A setting that JUMPS (a step lock, a scene, Undo, GEN, the XL's pickup, an
	// encoder turned fast: more than kSmoothJump in one sample) glides to its new
	// value over kSmoothSeconds; a setting that moves slowly (a MOD route, a
	// knob) is played as it is (to the bit). Switches (steps > 0) never glide.
	// Engines that remake costly coefficients on each change (EQ, the Lexicons,
	// the convolution) take the glide in steps of kSmoothBlock samples. Back to
	// the target at a change of effect and at restart(). smoothDry: no glide (an
	// owner that wants its step locks dry: SLIDE OFF, corr2 console A12).
	static constexpr float kSmoothSeconds = 0.010f;
	static constexpr float kSmoothJump = 0.002f;
	static constexpr int kSmoothBlock = 16;
	float smV[kInsertParams] = {}, smT[kInsertParams] = {};
	int smLeft[kInsertParams] = {};
	int smFx = -1, smTick = 0;
	bool smoothDry = false;
	/// A step's locks lent straight into s.p for this sample (FORET, GRAINE: not
	/// through play()), of slot A, of slot B; post() clears them.
	bool lockedA = false, lockedB = false;
	bool cutBefore = false;  // the sample before played a lock with SLIDE OFF
	// A resonant cut-off swept in 10 ms sings: the settings that move a filter
	// (CUTOFF, FREQ, FILTER, ENV) glide over 25 ms (not DJ FILTER: LP to HP
	// through its middle, shorter is cleaner).
	static constexpr float kSmoothSlowSeconds = 0.025f;
	// (corr2 console, A16, D14) SCREAM: its ENV sweeps a filter that rings, faster
	// than 25 ms still clicked (ENV +12.5 dB / 172 mV, CUTOFF +8.7 dB); 40 ms left
	// ENV +8.2 dB / 105 mV (finale_effets zip): 80 ms, ENV 0.0 dB, CUTOFF 0.0 dB.
	static constexpr float kSmoothScreamSeconds = 0.080f;
	static bool smoothSlow(const char* name) {
		return name && (!std::strncmp(name, "CUTOFF", 6) || !std::strncmp(name, "FREQ", 4) || !std::strncmp(name, "FILTER", 6)
		                || !std::strcmp(name, "ENV"));
	}
	static bool smoothCostly(int f) {
		return f == IFX_EQ || f == IFX_LEX224 || f == IFX_PLATE || f == IFX_CONV || f == IFX_PULTEC || f == IFX_API550;
	}
	void smoothReset() {
		smFx = -1;
		dipFx = -1;  // (corr2 console, A4)
		dipG = 1.f;
		dipPhase = 0;
	}
	// (corr2 console, A4, E5) A stepped setting that changes (a TYPE, a MODE, a
	// MODEL, a SIZE...) while it plays: the wet side goes down in 3 ms, the step is
	// taken at the bottom (the engine changes unheard), it comes back in 3 ms. The
	// dry side under MIX goes on. FILTER+'s MODEL and MODE crossfade their cells
	// instead (house/FilterPlus.hpp). At rest: a compare per stepped setting.
	float dipHeld[kInsertParams] = {}, dipQ[kInsertParams] = {};
	float dipG = 1.f;
	int dipFx = -1, dipPhase = 0;  // 0 none, 1 down, 2 up
	static constexpr float kDipSeconds = 0.003f;
	static bool dipSkips(int f, int k) { return f == IFX_FPLUS && (k == 2 || k == 3); }
	const float* stepDip(int f, const float* q) {
		const InsertSpec& sp = kInsertSpecs[f];
		int n = sp.count < kInsertParams ? sp.count : kInsertParams;
		if (f != dipFx) {
			dipFx = f;
			for (int k = 0; k < kInsertParams; k++)
				dipHeld[k] = q[k];
			dipPhase = 0;
			dipG = 1.f;
			return q;
		}
		bool differs = false;
		for (int k = 0; k < n; k++)
			if (sp.p[k].steps > 0 && q[k] != dipHeld[k] && !dipSkips(f, k))
				differs = true;
		if (!differs && dipPhase == 0)
			return q;
		const float st = 1.f / (kDipSeconds * sr);
		if (differs && dipPhase != 1)
			dipPhase = 1;
		if (dipPhase == 1) {
			dipG -= st;
			if (dipG <= 0.f) {
				dipG = 0.f;
				for (int k = 0; k < n; k++)
					if (sp.p[k].steps > 0 && !dipSkips(f, k))
						dipHeld[k] = q[k];
				dipPhase = 2;
			}
		}
		else if (dipPhase == 2) {
			dipG += st;
			if (dipG >= 1.f) {
				dipG = 1.f;
				dipPhase = 0;
			}
		}
		for (int k = 0; k < kInsertParams; k++)
			dipQ[k] = k < n && sp.p[k].steps > 0 && !dipSkips(f, k) ? dipHeld[k] : q[k];
		return dipQ;
	}
	const float* smooth(int f, const float* q) {
		const InsertSpec& sp = kInsertSpecs[f];
		int n = sp.count < kInsertParams ? sp.count : kInsertParams;
		if (f != smFx || smoothDry) {
			smFx = f;
			for (int k = 0; k < kInsertParams; k++) {
				smV[k] = smT[k] = q[k];
				smLeft[k] = 0;
			}
			return q;
		}
		bool costly = smoothCostly(f);
		bool tick = !costly || ++smTick >= kSmoothBlock;
		if (tick)
			smTick = 0;
		bool any = false;
		for (int k = 0; k < n; k++) {
			if (sp.p[k].steps > 0) {
				smV[k] = smT[k] = q[k];
				smLeft[k] = 0;
				continue;
			}
			if (q[k] != smT[k]) {
				if (std::fabs(q[k] - smT[k]) > kSmoothJump)
					smLeft[k] = std::max(1, static_cast<int>((f == IFX_SCREAM && smoothSlow(sp.p[k].name) ? kSmoothScreamSeconds  // (corr2 console, A16)
					                                          : f != IFX_DJ && smoothSlow(sp.p[k].name) ? kSmoothSlowSeconds : kSmoothSeconds) * sr));
				smT[k] = q[k];
			}
			if (smLeft[k] > 0) {
				if (tick) {
					int st = costly ? std::min(kSmoothBlock, smLeft[k]) : 1;
					smV[k] += (smT[k] - smV[k]) * static_cast<float>(st) / static_cast<float>(smLeft[k]);
					smLeft[k] -= st;
					if (smLeft[k] <= 0)
						smV[k] = smT[k];
				}
				any = true;
			}
			else
				smV[k] = smT[k];
		}
		if (!any)
			return q;
		for (int k = n; k < kInsertParams; k++)
			smV[k] = q[k];
		return smV;
	}

	/// The effect `f` on (l, r): what its engine gives, as the replica's module
	/// hands it its knobs. `mono`: l and r are one sound, a mono engine runs once.
	void run(int f, float l, float r, float& ol, float& orr, bool mono = false) {
		const float* q = s.p[f];
		// (2026-11-13, ultime) The settings as the MOD and the locks play them.
		float qm[kInsertParams];
		if (playedMask && playedFx == f) {
			for (int k = 0; k < kInsertParams; k++)
				qm[k] = (playedMask >> k) & 1u ? played[k] : q[k];
			q = qm;
		}
		// (2026-11-17, crash test) The feedbacks and resonances that run away
		// on their own: their last part held just under (core/FbGuard.hpp).
		float qg[kInsertParams];
		int gk = -1;
		float gv = 0.f;
		switch (f) {
			case IFX_MEMORY: gk = 1; gv = fbguard::memoryFeedback(q[1]); break;
			case IFX_DM2: gk = 1; gv = fbguard::dm2Intensity(q[1]); break;
			case IFX_RE201: {
				// (FIX2) capped by the heads its MODE plays (two or three: runaway at 0.25 / 0.17)
				int m = static_cast<int>(std::lround(q[0]));
				m = m < 0 ? 0 : (m >= re201::kModes ? re201::kModes - 1 : m);
				int hm = re201::kModeHeads[m], heads = (hm & 1) + ((hm >> 1) & 1) + ((hm >> 2) & 1);
				gk = 2;
				gv = fbguard::spaceIntensity(q[2], heads);
				break;
			}
			case IFX_LP101: gk = 1; gv = fbguard::lp101Resonance(q[1]); break;
			case IFX_FILTER: {
				int m = static_cast<int>(std::lround(q[2]));
				if (m == housefx::M_LADDER || m == housefx::M_POLIVOKS) {
					gk = 1;
					gv = fbguard::ladderResonance(q[1]);
				}
				else if (m == housefx::M_MS20) {  // (FIX2) it was not held: -14 dBFS for ever
					gk = 1;
					gv = fbguard::ms20Resonance(q[1]);
				}
				break;
			}
			case IFX_FPLUS: {  // (corr console, A5) the same cells held as in FILTER
				int m = static_cast<int>(std::lround(q[2]));
				if (m == housefx::P_LADDER || m == housefx::P_POLIVOKS) {
					gk = 1;
					gv = fbguard::ladderResonance(q[1]);
				}
				else if (m == housefx::P_MS20) {
					gk = 1;
					gv = fbguard::ms20Resonance(q[1]);
				}
				break;
			}
			default: break;
		}
		if (gk >= 0 && gv != q[gk]) {
			for (int k = 0; k < kInsertParams; k++)
				qg[k] = q[k];
			qg[gk] = gv;
			q = qg;
		}
		// (FIX5) the level knob's floor: 0 no longer silent
		float ql[kInsertParams];
		int lk = insertLevelKnob(f);
		if (lk >= 0) {
			for (int k = 0; k < kInsertParams; k++)
				ql[k] = q[k];
			ql[lk] = std::max(q[lk], insertLevelFloor(f));  // untouched above the floor
			q = ql;
		}
		// (corr2 console, A12) SLIDE OFF: the locks at once, and the way back from the last one too.
		const bool cut = s.slideOff() && (lockedA || (playedMask && playedFx == f));
		smoothDry = cut || cutBefore;
		cutBefore = cut;
		q = smooth(f, q);  // (corr console, A3) a jump of a setting glides
		q = stepDip(f, q);  // (corr2 console, A4) a stepped setting: a dip of 3 ms
		switch (f) {
			case IFX_VIBE: {
				vibe::Params p;
				p.speed = q[0];
				p.intensity = q[1];
				p.vibrato = q[2] > 0.5f;
				p.volume = q[3];
				p.power = true;
				vibe::Inputs in;
				in.in1 = l;
				in.in1On = true;
				in.in2On = false;
				in.inR = r;
				in.rOn = true;
				vibe::Outputs o;
				vibe->process(p, in, o);
				ol = o.out;
				orr = o.outR;
				break;
			}
			case IFX_MEMORY: {
				memoryman::Params p;
				p.delay = q[0];
				p.feedback = q[1];
				p.blend = q[2];
				p.depth = q[3];
				p.level = q[4];
				p.vibrato = q[5] > 0.5f;
				p.engaged = true;
				p.power = true;
				memoryman::Inputs in;
				in.in = l;
				in.inR = r;
				in.rOn = true;
				memoryman::Outputs o;
				memory->process(p, in, o);
				ol = o.echo;
				orr = o.echoR;
				break;
			}
			case IFX_DIM: {
				sdd320::Params p;
				int m = static_cast<int>(std::lround(q[0]));
				p.modeMask = kDimMasks[m < 0 ? 0 : (m > 7 ? 7 : m)];
				p.mono = q[1] > 0.5f;
				p.bypass = false;
				p.power = true;
				sdd320::Inputs in;
				in.left = l;
				in.right = r;
				sdd320::Outputs o;
				dim->process(p, in, o);
				ol = o.left;
				orr = o.right;
				break;
			}
			case IFX_P90: {
				p90::Params p;
				p.speed = q[0];
				p.block = q[1] > 0.5f;
				p.effect = true;
				p90::Inputs in;
				in.audio[0] = l;
				in.audio[1] = r;
				in.second = true;
				p90::Outputs o;
				phaser->process(p, in, o);
				// (lot 0812D repliques) The pedal's mixer inverts: at a partial
				// MIX its low end cancelled the dry's (-10 dB at 60 Hz at 50 %).
				// Put back in phase, as ORAGE's (lot 0812B basse).
				ol = -o.audio[0];
				orr = -o.audio[1];
				break;
			}
			case IFX_DM2: {
				dm2::Params p;
				p.rate = q[0];
				p.intensity = q[1];
				p.echo = q[2];
				p.effect = true;
				dm2::Inputs in;
				in.audio[0] = l;
				in.audio[1] = r;
				in.second = true;
				dm2::Outputs o;
				delay->process(p, in, o);
				ol = o.audio[0];
				orr = o.audio[1];
				break;
			}
			case IFX_808:
				ol = static_cast<float>(screamer[0]->process(l, q[0], q[1], q[2], true));
				orr = mono ? ol : static_cast<float>(screamer[1]->process(r, q[0], q[1], q[2], true));
				break;
			case IFX_RAT:
				ol = static_cast<float>(rat[0]->process(l, q[0], q[1], q[2], true));
				orr = mono ? ol : static_cast<float>(rat[1]->process(r, q[0], q[1], q[2], true));
				break;
			case IFX_LP101: {
				drivefx::LowPass101::Params p;
				p.cutoff = q[0];
				p.resonance = q[1];
				p.amount = q[2];
				p.drive = q[3];
				p.mix = q[4];
				p.fourPole = q[5] > 0.5f;
				p.fast = q[6] > 0.5f;
				p.on = true;
				for (int c = 0; c < (mono ? 1 : 2); c++) {
					drivefx::LowPass101::Inputs in;
					in.audio = c ? r : l;
					drivefx::LowPass101::Outputs o;
					lp[c]->process(p, in, o);
					(c ? orr : ol) = static_cast<float>(o.audio);
				}
				if (mono)
					orr = ol;
				break;
			}
			case IFX_RE201: {
				re201::Params p;
				int m = static_cast<int>(std::lround(q[0]));
				p.mode = m < 0 ? 0 : (m >= re201::kModes ? re201::kModes - 1 : m);
				p.rate = q[1];
				p.intensity = q[2];
				p.echo = q[3];
				p.reverb = q[4];
				p.bass = q[5];
				p.treble = q[6];
				p.instrument = q[7];
				p.mic1 = p.mic2 = 0.f;
				p.normal = false;
				p.outputLevel = 0;
				p.power = true;
				re201::Inputs in;
				in.instrument = 0.5f * (l + r);
				re201::Outputs o;
				if (!echo) {
					ol = l;
					orr = r;
					break;
				}
				echo->process(p, in, o);
				ol = orr = o.audio;
				break;
			}
			case IFX_COMP: comp->process(q, l, r, ol, orr); break;
			case IFX_EQ: eq->process(q, l, r, ol, orr); break;
			case IFX_LIMIT: limit->process(q, l, r, ol, orr); break;
			case IFX_VOCODER: runVocoder(q, l, r, ol, orr, mono); break;
			default:
				ol = l;
				orr = r;
				if ((f >= IFX_FILTER && f < IFX_COMP) || f >= IFX_BOUNCE)
					runHouse(f, q, ol, orr, mono);
				break;
		}
	}
	/// (2026-11-17, SONS2 voix) VOCODER: the modulator and the carrier read
	/// here (the voice bus, the chord), the bank in housefx::Vocoder.
	void runVocoder(const float* q, float l, float r, float& ol, float& orr, bool mono) {
		VoiceBus& bus = VoiceBus::get();
		// (FIX2, re-analysis: MOD, BANDS, MODE turned while it talked: clicks of 0.65 V)
		// A change of modulator, carrier, bands or mode dips the vocoder over 5 ms,
		// changes, and comes back over 5 ms; meanwhile it plays the settings it had.
		int key = housefx::pos(q[housefx::VQ_MOD], housefx::kVocMods) * 1000 + housefx::pos(q[housefx::VQ_CARRIER], housefx::kVocCarriers) * 100 +
		          housefx::pos(q[housefx::VQ_BANDS], housefx::kVocBandChoices) * 10 + housefx::pos(q[housefx::VQ_MODE], housefx::kVocModes);
		if (vocKey < 0) {
			vocKey = key;
			for (int k = 0; k < kInsertParams; k++)
				vocQ[k] = q[k];
		}
		if (key != vocKey && vocDip == 0)
			vocDip = -1;
		if (vocDip < 0) {
			vocGain -= fadeStep;
			if (vocGain <= 0.f) {
				vocGain = 0.f;
				vocKey = key;
				vocDip = 1;
			}
		}
		else {
			for (int k = 0; k < kInsertParams; k++)
				vocQ[k] = q[k];
			if (vocDip > 0 && (vocGain += fadeStep) >= 1.f) {
				vocGain = 1.f;
				vocDip = 0;
			}
		}
		if (vocDip >= 0)
			for (int k = 0; k < kInsertParams; k++)
				vocQ[k] = q[k];
		const float* qv = vocQ;
		int m = housefx::pos(qv[housefx::VQ_MOD], housefx::kVocMods);
		float self = 0.5f * (l + r), mod = self;
		bool got = true;
		if (m != housefx::VM_SELF) {
			// The voice bus's cell of that machine (VOX IN: ORAGE's jack).
			// (v6) by name: RECOLTE read ORAGE's cell (its place counted from FORET, ORAGE not on the list).
			static constexpr int kCellOf[housefx::kVocMods] = {-1,         VB_VOX,   VB_FORET,  VB_RACINE, VB_CANOPEE, VB_CHANT,
		                                                   VB_ROSEE,   VB_BRUME, VB_RECOLTE,  // (corr2 console, A18) the new ones:
		                                                   VB_SPORE,   VB_LIANE, VB_EPINE,  VB_GRAINE, VB_FRICHE,  VB_POLLEN, VB_SOURCE};
			int cell = kCellOf[m];
			float a = 0.f, b = 0.f;
			got = bus.read(cell, a, b, vocSeen[0], vocSame[0]);
			mod = 0.5f * (a + b);
			// (FIX2, re-analysis: a low microphone, a vocoder nearly silent) VOX IN's
			// level brought to a speaking level (1 s, up to +18 dB, not under -60 dBFS).
			if (m == housefx::VM_VOX && got) {
				vocEnv += vocEnvCoef * (mod * mod - vocEnv);
				if (vocEnv > 1e-4f) {
					float want = std::min(8.f, std::max(1.f, 0.5f / std::sqrt(vocEnv)));
					vocAgc += vocEnvCoef * (want - vocAgc);
				}
				mod *= vocAgc;
			}
		}
		// (FIX2, re-analysis: MOD on a machine that is not in the rack (DICE, a FOREST
		// track at the top) = silence) No one writes that cell: the machine itself
		// speaks (crossfaded over 10 ms); its own voice comes back when it is there.
		vocSelf += mixCoef * ((got ? 0.f : 1.f) - vocSelf);
		mod += vocSelf * (self - mod);
		float cl = 0.f, cr = 0.f;
		int carrier = housefx::pos(qv[housefx::VQ_CARRIER], housefx::kVocCarriers);
		if (carrier == housefx::VC_CANOPEE) {
			// (FIX2: CARRIER CANOPEE with no CANOPEE was -18 dB) the machine's sound instead.
			bool there = bus.read(VB_CANOPEE, cl, cr, vocSeen[1], vocSame[1]);
			vocCarSelf += mixCoef * ((there ? 0.f : 1.f) - vocCarSelf);
			cl += vocCarSelf * (l - cl);
			cr += vocCarSelf * ((mono ? l : r) - cr);
		}
		else if (carrier == housefx::VC_CHORD && --vocChordCount <= 0) {
			vocChordCount = 256;
			vocoderChord();
		}
		ol = l;
		orr = r;
		vocoder->process(ol, orr, mod, cl, cr, qv, mono);
		ol *= vocGain;
		orr *= vocGain;
	}
	/// The CHORD carrier's notes: the chord of the rack (core::HarmonyBus: a
	/// Push Chords, CANOPEE's keys), else the triad of Core's key and mood.
	void vocoderChord() {
		int pcs[4] = {0, 4, 7, 12};
		int n = 0, rootPc = 0;
		HarmonyFrame h;
		if (HarmonyBus::get().read(VoiceBus::get().frame(), h) && h.chord && h.any()) {
			rootPc = h.rootPc;
			for (int i = 0; i < 12 && n < 4; i++)
				if (h.mask & (1u << ((rootPc + i) % 12)))
					pcs[n++] = i;
		}
		else {
			const Transport& t = Registry::get().transport;
			rootPc = ((t.root.load(std::memory_order_relaxed) % 12) + 12) % 12;
			const theory::Scale& sc = theory::mood(t.mood.load(std::memory_order_relaxed));
			for (int d = 0; d < 5 && n < 3; d += 2)
				pcs[n++] = theory::degreeToSemitone(sc, theory::chordStep(sc, 0, d));
		}
		// Root in the third octave (C3 = 130.8 Hz, F#3 and over an octave down),
		// the others over it, then the chord again an octave up for the voices left.
		float hz[4];
		for (int i = 0; i < 4; i++) {
			int semis = i < n ? pcs[i] : 12 + pcs[(i - n) % (n > 0 ? n : 1)];
			hz[i] = 130.81f * std::exp2(static_cast<float>(rootPc + semis) / 12.f) * (rootPc > 6 ? 0.5f : 1.f);
		}
		vocoder->setChord(hz);
	}
	/// The house's effects, in place on (l, r).
	void runHouse(int f, const float* q, float& l, float& r, bool mono) {
		housefx::Small& h = *house;
		const Transport& t = Registry::get().transport;
		h.clock.step(t.running.load(std::memory_order_relaxed), t.tick.load(std::memory_order_relaxed),
		             t.bpm.load(std::memory_order_relaxed), sr);
		switch (f) {
			case IFX_FILTER: h.filter.process(l, r, q, h.clock, mono); break;
			case IFX_DJ: h.dj.process(l, r, q, mono); break;
			case IFX_WAH: h.wah.process(l, r, q, mono); break;
			case IFX_VOWEL: h.vowel.process(l, r, q, h.clock, mono); break;
			case IFX_COMB: h.comb.process(l, r, q, h.clock, mono); break;
			case IFX_GATE: {
				float g = h.gate.process(q, h.clock);
				l *= g;
				r *= g;
				break;
			}
			case IFX_PUMP: {
				float g = h.pump.process(q, h.clock);
				l *= g;
				r *= g;
				break;
			}
			case IFX_CRUSH: {
				// (FIX2, re-analysis: a change of MODEL jumped 3 V) the crushed sound gives
				// way to the clean one over 5 ms, the model changes, and it comes back.
				int mdl = static_cast<int>(std::lround(q[4]));
				if (crushModel < 0)
					crushModel = mdl;
				if (mdl != crushModel && crushDip == 0)
					crushDip = -1;
				float qq[kInsertParams];
				for (int k = 0; k < kInsertParams; k++)
					qq[k] = q[k];
				qq[4] = static_cast<float>(crushModel);
				float dl = l, dr = r;
				if (crushModel >= 1)
					s4.vintage.process(l, r, qq, mono);  // (SONS4) MODEL: SP1200, MPC60, S950, 8-BIT; (moteurs) LM-1
				else
					h.crush.process(l, r, qq, mono);
				if (crushDip < 0 && (crushG -= fadeStep) <= 0.f) {
					crushG = 0.f;
					crushModel = mdl;
					crushDip = 1;
				}
				else if (crushDip > 0 && (crushG += fadeStep) >= 1.f) {
					crushG = 1.f;
					crushDip = 0;
				}
				l = dl + crushG * (l - dl);
				r = dr + crushG * (r - dr);
				break;
			}
			case IFX_FOLD: h.fold.process(l, r, q, mono); break;
			case IFX_CLIP: h.clip.process(l, r, q, mono); break;  // (v1 drives)
			case IFX_RING: h.ring.process(l, r, q, h.clock, mono); break;
			case IFX_SHIFT: h.shifter.process(l, r, q, mono); break;
			case IFX_JUNO: h.juno.process(l, r, q); break;
			case IFX_ENSEMBLE: h.ensemble.process(l, r, q); break;
			case IFX_REPEAT:
				if (big)
					big->repeat.process(l, r, q, h.clock);
				break;
			case IFX_VINYL:
				if (big)
					big->vinyl.process(l, r, q);
				break;
			case IFX_SPRING:
				if (big)
					big->spring.process(l, r, q);
				break;
			case IFX_BOUNCE:
				if (bounce.audio)
					bounce.audio->process(l, r, q, h.clock, mono);
				break;
			case IFX_REVERSE:
				if (reverse.audio)
					reverse.audio->process(l, r, q, h.clock, mono);
				break;
			case IFX_GROWL: h.growl.process(l, r, q, h.clock, mono); break;
			case IFX_LESLIE: leslie->process(l, r, q, mono); break;
			case IFX_DEESS: deess.process(l, r, q); break;  // (lot 1212 jointures)
			case IFX_FPLUS:  // (corr console, A5)
				if (fplus.audio)
					fplus.audio->process(l, r, q, h.clock, mono);
				break;
			default:
				if (s3Place(f) >= 0)  // (SONS3) Core's clock and key
					s3.process(s3Place(f), l, r, q, mono, h.clock.beats, t.root.load(std::memory_order_relaxed),
					           t.mood.load(std::memory_order_relaxed));
				else if (s4Place(f) >= 0) {  // (SONS4) Core's clock and key
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					c.root = t.root.load(std::memory_order_relaxed);
					c.mood = t.mood.load(std::memory_order_relaxed);
					s4.process(s4Place(f), l, r, q, mono, c);
				}
				else if (f5Place(f) >= 0) {  // (FIX5) Core's clock (SHUFFLE)
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					c.root = t.root.load(std::memory_order_relaxed);
					c.mood = t.mood.load(std::memory_order_relaxed);
					f5.process(f5Place(f), l, r, q, mono, c);
				}
				else if (v2Place(f) >= 0) {  // (v2) Core's clock and key
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					c.root = t.root.load(std::memory_order_relaxed);
					c.mood = t.mood.load(std::memory_order_relaxed);
					v2.process(v2Place(f), l, r, q, mono, c);
				}
				else if (x12Place(f) >= 0) {  // (lot 0312) Core's clock
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					c.root = t.root.load(std::memory_order_relaxed);
					c.mood = t.mood.load(std::memory_order_relaxed);
					x12.process(x12Place(f), l, r, q, mono, c);
				}
				else if (x15Place(f) >= 0) {  // (lot1512 effets) Core's clock
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					x15.process(x15Place(f), l, r, q, mono, c);
				}
				else if (x24Place(f) >= 0) {  // (lot 2412) no clock
					sons4::Ctx c;
					x24.process(x24Place(f), l, r, q, mono, c);
				}
				else if (x26Place(f) >= 0) {  // (lot 2512) Core's clock
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					x26.process(x26Place(f), l, r, q, mono, c);
				}
				else if (x27Place(f) >= 0) {  // (lot 2512b) Core's clock
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					x27.process(x27Place(f), l, r, q, mono, c);
				}
				else if (x28Place(f) >= 0) {  // (lot 2512c) Core's clock and key
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					c.root = t.root.load(std::memory_order_relaxed);
					c.mood = t.mood.load(std::memory_order_relaxed);
					x28.process(x28Place(f), l, r, q, mono, c);
				}
				else if (x29Place(f) >= 0) {  // (lot 6, effets) Core's clock and key
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					c.root = t.root.load(std::memory_order_relaxed);
					c.mood = t.mood.load(std::memory_order_relaxed);
					c.running = t.running.load(std::memory_order_relaxed);
					x29.process(x29Place(f), l, r, q, mono, c);
				}
				else if (x30Place(f) >= 0) {  // (lot 2812) Core's clock
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					x30.process(x30Place(f), l, r, q, mono, c);
				}
				else if (x25Place(f) >= 0) {  // (lot 2412) Core's clock and key
					sons4::Ctx c;
					c.beats = h.clock.beats;
					c.bpm = h.clock.bpm;
					c.root = t.root.load(std::memory_order_relaxed);
					c.mood = t.mood.load(std::memory_order_relaxed);
					x25.process(x25Place(f), l, r, q, mono, c);
				}
				else if (gtrPlace(f) >= 0) {  // (lot 0812H) no clock
					// (corr console, A11) GTR AMP is set for a guitar (-12 dBFS); a
					// machine comes 9 dB hotter (-8.7 dB out): 12 dB down into the
					// amp, 12 dB up after it. A cable from outside (liveInput): as is.
					bool trim = f == IFX_GTRAMP && !liveInput;
					if (trim) {
						l *= 0.25118864f;
						r *= 0.25118864f;
					}
					gtr.process(gtrPlace(f), l, r, q, mono);
					if (trim) {  // (corr2 console, A8) +6 dB after (was +12: a machine came out 5.5 dB over its dry)
						l *= 1.99526231f;
						r *= 1.99526231f;
					}
				}
				break;
		}
	}

	// --- the Push: the two sub-pages of FX (the state's, see insertTurn...) -----------------
	static constexpr int kNothing = kInsertNothing;
	int slotOf(int sub, int enc) const { return insertSlotOf(s, sub, enc); }
	bool turns(int sub, int enc) const { return insertSlotOf(s, sub, enc) != kInsertNothing; }
	bool turn(int sub, int enc, int delta, bool fine) { return insertTurn(s, sub, enc, delta, fine); }
	void draw(Canvas& c, int sub) const {
		insertDraw(c, s, sub);
		markShown();  // (lot1512 effets)
	}
	/// The header's place: "FX:INSERT", "FX:INSERT 2".
	static void title(int sub, char* out, size_t size) { std::snprintf(out, size, "%s", sub == 1 ? "FX:INSERT 2" : "FX:INSERT"); }
	const char* nameOf(int sub, int enc) const { return insertNameOf(s, sub, enc); }
	void sayText(char* out, size_t size) const { insertSayText(s, out, size); }

	// --- (lot1512 effets) DICE on a machine's own insert ---------------------------------------
	// Core draws (core/InsertDice.hpp) and hands the result here (askDice); the
	// machine takes it as it takes the menu's effect (takeAsk: its Undo kept
	// first, then s.fx = the effect), and post() lays the settings, the MIX and
	// the BAND on after it (diceLand): one Undo takes the whole draw back. Slot B:
	// the machine set A, post() puts A back and the draw in B.
	struct DiceAsk {
		uint8_t fx = IFX_NONE, slot = 0, oldA = IFX_NONE;
		float p[kInsertParams] = {};
		float mix = 1.f, band = 0.f, bandHz = 1000.f, bandOct = 2.f;
	};
	DiceAsk diceAsk;
	std::atomic<int> diceState{0};  // 0 nothing, 1 asked, 2 the machine took it (post() lays it)
	/// Core's thread: the draw `n` (its slot shown: n.edit) for this insert.
	void askDice(const InsertState& n) {
		if (diceState.load(std::memory_order_acquire) != 0)
			return;  // the last one not taken yet
		const int f = n.edit ? n.fx2 : n.fx;
		if (f <= IFX_NONE || f >= IFX_COUNT)
			return;
		diceAsk.fx = static_cast<uint8_t>(f);
		diceAsk.slot = n.edit ? 1 : 0;
		for (int k = 0; k < kInsertParams; k++)
			diceAsk.p[k] = n.p[f][k];
		diceAsk.mix = n.edit ? n.mix2 : n.mix;
		diceAsk.band = n.band;
		diceAsk.bandHz = n.bandHz;
		diceAsk.bandOct = n.bandOct;
		diceState.store(1, std::memory_order_release);
		ask.store(f, std::memory_order_release);
	}
	/// Audio thread (post()): the draw laid on once the machine set s.fx.
	void diceLand() {
		const DiceAsk& d = diceAsk;
		if (s.fx != d.fx)
			return;  // not set yet (or the machine said no: it stays asked until it does)
		if (d.slot) {
			s.fx = d.oldA;
			s.fx2 = d.fx;
			s.mix2 = d.mix;
			s.band = d.band;
			s.bandHz = d.bandHz;
			s.bandOct = d.bandOct;
		}
		else
			s.mix = d.mix;
		for (int k = 0; k < kInsertParams; k++)
			s.p[d.fx][k] = d.p[k];
		diceState.store(0, std::memory_order_release);
	}
	/// Right after takeAsk(): it is a DICE, its settings to lay on even when it drew the effect already
	/// there; diceNow(): laid at once, before the machine lends the MIX to a lock or a jack.
	bool diced() const { return diceState.load(std::memory_order_relaxed) == 2; }
	void diceNow() {
		if (!diced())
			return;
		s.fx = diceAsk.fx;
		diceLand();
	}
	/// A DICE taken, laid on a state kept elsewhere (CANOPEE's layer, copied into `s` after).
	void diceInto(InsertState& t) {
		const DiceAsk& d = diceAsk;
		if (d.slot) {
			t.fx2 = d.fx;
			t.mix2 = d.mix;
			t.band = d.band;
			t.bandHz = d.bandHz;
			t.bandOct = d.bandOct;
		}
		else {
			t.fx = d.fx;
			t.mix = d.mix;
		}
		for (int k = 0; k < kInsertParams; k++)
			t.p[d.fx][k] = d.p[k];
		diceState.store(0, std::memory_order_release);
	}
	/// (lot1512 effets) The insert whose INSERT page the Push shows (draw() marks
	/// it): Core's New with a finger on encoder 1 DICEs it. Cleared when it goes.
	static std::atomic<const Insert*>& shownLast() {
		static std::atomic<const Insert*> p{nullptr};
		return p;
	}
	static std::atomic<int64_t>& shownAtMs() {
		static std::atomic<int64_t> t{0};
		return t;
	}
	/// Who draws (the machine whose canvas this is: Instrument::process sets it
	/// around render(), on its own thread); the insert shown is remembered with it.
	static const void*& drawer() {
		static thread_local const void* who = nullptr;
		return who;
	}
	static std::atomic<const void*>& shownBy() {
		static std::atomic<const void*> p{nullptr};
		return p;
	}
	static int64_t nowMs() {
		return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}
	void markShown() const {
		shownBy().store(drawer(), std::memory_order_relaxed);
		shownLast().store(this, std::memory_order_relaxed);
		shownAtMs().store(nowMs(), std::memory_order_relaxed);
	}
	/// The insert drawn in the last `ms` milliseconds by `owner` (the machine the
	/// Push shows; nullptr: whoever drew), nullptr when none.
	static Insert* shownNow(const void* owner = nullptr, int64_t ms = 250) {
		const Insert* p = shownLast().load(std::memory_order_relaxed);
		if (!p || nowMs() - shownAtMs().load(std::memory_order_relaxed) > ms)
			return nullptr;
		if (owner && shownBy().load(std::memory_order_relaxed) != owner)
			return nullptr;
		return const_cast<Insert*>(p);
	}

	// --- the panel's menu (UI thread) -> the audio thread ----------------------------------
	void askEffect(int f) { ask.store(f >= 0 && f < IFX_COUNT ? f : IFX_NONE, std::memory_order_release); }
	/// Audio thread: the menu's ask, if any (the machine keeps its Undo, then s.fx = f).
	bool takeAsk(int& f) {
		// Polled at audio rate. Only exchange when the menu has published a request.
		const int v = ask.load(std::memory_order_relaxed) == -1 ? -1 : ask.exchange(-1, std::memory_order_acq_rel);
		if (v < 0)
			return false;
		f = v;
		if (diceState.load(std::memory_order_acquire) == 1 && v == diceAsk.fx) {  // (lot1512 effets) a DICE
			diceAsk.oldA = s.fx;
			diceState.store(2, std::memory_order_release);
		}
		return true;
	}
	void publish() {
		shownFx.store(s.fx, std::memory_order_relaxed);
		shown.publish(s);
	}
};

/// Add Effect: the INSERT sub-page when an effect is chosen, else the FX tab
/// where it was left. `insertPage` is the flat page of INSERT.
inline int insertAddEffect(const Insert& ins, int fxPage, int insertPage) { return ins.s.fx != IFX_NONE ? insertPage : fxPage; }

/// The hints of the two sub-pages (Select held).
constexpr const char* kInsertHint = "enc 1 effect (Sh: family) 2 mix 3 PRE/POST (Sh: slot B) 4-8 settings";
constexpr const char* kInsert2Hint = "enc 1-8 every setting of the effect  Shift = fine  Device = back";

/// For "How to play": the same words on every machine.
constexpr const char* kInsertHelp =
    "INSERT: one effect of the house on the machine's sound (Device > FX, the sub-page INSERT; Add Effect opens it when "
    "an effect is chosen). Encoder 1 = the effect (ModFX: Vibe, Memory Delay; Classic FX: Dimension 320, Phase 90, "
    "Delay 2; DriveFX: Screamer 808, Rat, LowPass 101; Space Echo 201; Filters: Filter Box, DJ Filter, Auto-Wah, Vowel, "
    "Comb; Rhythm FX: Trance Gate, Pump, Beat Repeat, on the tempo; Lo-Fi: Crush, Fold, Ring Mod, Shifter, Vinyl; "
    "Chorus & Space: Juno-106 Chorus, String Ensemble, Spring; Dynamics: Comp, EQ, Limit; Downtempo: Bounce, "
    "Reverse, Growl, on the tempo; Voice: Vocoder, its talk box; Rotary: Leslie, SPEED slow / fast with the rotors' inertia; "
    "Sound Design: Convolution Reverb, Multiband Drive, Spectral freeze / blur, Key "
    "Resonators tuned to Core's key, Live Grains; Motion: Tremolo / Auto-Pan, Flanger; Pitch: shift, octaver, harmony in Core's key, "
    "tune; Mix Tools: Transient, Multiband, Width; Tape & Amp: Tape, Amp & Cab; Sync Delays: Sync Delay, Grain Delay; Fuzz & Gate: Fuzz (Muff, Face, Octave, "
    "Gated), Hard Gate (hold, range: gated reverbs); Glitch: Shuffle, the slices replayed out of order; Clip & Shape: Clip, the hard "
    "drives, Hard, Rectify, Digital, Shaper, Fuzz, Fold, Tube, Stack; Reverbs: Plate, 224, Gated, Rainmaker, Grampian 636, Erbe Verb, Space Station, "
    "Easel spring, Convolution; Scream & Larsen: Scream (Polivoks), Larsen (feedback tuned to the key, FEED = the "
    "pressure); and Smile (QPAS), MuRF, Radio, Bode shifter, Glitch (Data Bender), Echorec, API 550B, LA-2A, Neve 2254, Phaser (4 to 12 stages, synced to the bars), "
    "Pultec EQP-1A, 1176, Fairchild 670, Shimmer (an octave in the reverb's loop), Echoplex EP-3, Dub Echo (the big filter in its loop), ADT (Abbey Road "
    "double tracking), Xone (a DJ table's filter), Mist (a cloud of grains), Black Hole (reverb), Micro Loops (on the clock), Gen Loss (a worn cassette), "
    "Echophon (echo and pitch, a spiral), NonLin (a burst with an end on every sound), Room 250 (the first digital reverb's way), Gristle (a FET chopper, from a swell to a buzz), "
    "Res EQ (bands that ring, FEED), Codec (too few bits, packets lost), PLL (an oscillator that chases the note), "
    "Chainsaw (the Swedish wall of distortion), Unstable (a fuzz that sings when you let go; KEY in tune), VariClk (a delay played by its clock, HOLD = a loop at seven speeds), Hose (tubes of air), "
    "Hammer (a compressor from nothing to NUKE), Subwoof (an octave under), Disperse (every frequency at its own time), SpecDly (an echo for each band), Flyby (it goes past, on the tempo), "
    "TimeBend (the last bar under a hand), Formant (the size of the body, the note kept), "
    "Flip Dyn (dynamics turned over: loud comes out under quiet), Last Bar (its last bar goes on when the machine falls silent), Tension (one knob: it climbs or sinks for ever), "
    "Reel (the hand on the reel, back on the beat), SweepSyn (each note starts a filter's sweep), Tri Echo (a note comes back as an arpeggio of the scale), Dive (a pitch bend that lands on the one), "
    "Bit Seq (a crusher whose clock plays a line), Sherman Filterbank, Biscuit (8 bits cut or inverted), Panharmonium (spectral resynthesis), "
    "each in its family), 2 = MIX, 3 = POSITION (PRE: before the "
    "machine's own echo and reverb; POST: at its output), 4-8 = its main settings; INSERT 2 = all of them. "
    "SLOT B: a second effect right after the first: Shift + encoder 3 (encoder 3 alone where there is no POSITION) "
    "shows slot B, then encoder 1 chooses its effect, 2 its MIX, 4-8 its settings; A then B, both at the POSITION. "
    "Click the "
    "effect's name on the panel = the same choice. Kept in the scenes and the user bank; Undo takes a change back.";

}  // namespace core
