#pragma once
// The shared effects of Push Core (2026-11-05, sound batch): ONE reverb on
// Send A and ONE echo on Send B, for the whole rack, set on one page of the
// console (Volume > SENDS, its pages REVERB and ECHO) and heard at Core's
// Return A / Return B. Every machine sends to them: its channel's SEND A / B
// on the console, and each of its elements (a FORET track, a BRUME layer, a
// ROSEE voice, CANOPEE's two sounds, RACINE, a RECOLTE track) with its own
// SEND A / SEND B in its FX tab (core::Instrument::shareSends).
// Pure C++17, no Rack (tests/test_shared_fx.cpp).
//
//   REVERB   the Lexicon 224 of the plugin (machines/orage/lexicon224, the
//            one ROSEE, BRUME and ORAGE play), all of it reachable: PROGRAM
//            (its eight), DECAY, PRE-DELAY, TONE (the treble decay), BASS
//            (the bass time against the mid time), DIFFUSION, MOD (mode
//            enhancement: the slow movement of the taps; 0 = still).
//   ECHO     a stereo tape echo built here (none of the echoes of the plugin
//            has a tempo, a ping-pong and filters in its loop at once): the
//            time on Core's tempo (1/32 .. 1 bar, straight, dotted, triplet),
//            FEEDBACK (up to a little past 100 %: it runs away, the tape
//            saturation holds it), LOW CUT and HIGH CUT in the loop, WOW
//            (wow and flutter), PING PONG (0 = straight stereo, 1 = the
//            repeats bounce L, R, L...), MODE: TAPE (warm saturation in the
//            loop), BBD (darker, grittier), DIGITAL (clean). Read in Hermite;
//            a change of time glides like a tape (no click).
//
// Who answers on a bus (decided 2026-11-05): an ORAGE declared on that bus
// (core/SendBus.hpp) wins: Core's shared effect of that bus is silent (it
// does not run). A cable in RETURN A (B) is the hand's own effect: Core's
// shared effect of that bus stays silent too. Otherwise, the shared effect
// when it is ON. A patch saved before 2026-11-05 loads both OFF (its sends
// went nowhere, they still do); a new Core has both ON.
//
// Nothing runs while nothing is sent and the tail is gone (the 224 sleeps:
// no processor). Levels: volts in, volts out (a send of 5 V peak gives a
// return of about the same loudness, at Return 0 dB).
//
// (2026-11-13, ultime) An ENGINE on each bus: encoder 1 of REVERB and ECHO
// is no longer ON / OFF but OFF, then the engines of the bus (the engines of
// the plugin, unchanged, wrapped here):
//   Send A   224 (the reverb above, as it was), ROOM, WASH, SHIMMER, FREEZE
//            (recipes of ORAGE on the same 224: one instance), SPRING (the
//            RE-201's three springs, as ORAGE's SPRING).
//   Send B   ECHO (the echo above, as it was), SPACE ECHO (re201::Engine, its
//            echo alone), MIMEOPHON (mimeo::Engine, ROSEE's; HOLD = the
//            freeze), MEMORY MAN (memoryman::Engine, echo only), DM-2
//            (dm2::Engine, its echo alone). SYNC (SPACE ECHO, MEMORY MAN, DM-2)
//            clocks the pedal on Core's tempo; MIMEOPHON SYNC sends it the beat.
// Encoders 2-8 follow the engine (their names on line 2). A change of engine
// dips the return over 30 ms, swaps, resets the new engine and comes back: no
// click, no old tail. The SPACE ECHO's tape (16 MB) and the MIMEOPHON's
// memory (33 MB at 48 kHz) are made on the UI thread when first chosen
// (serviceUi(), called by Core's widget each frame); until then the return is
// silent. `on` keeps its meaning: 0 = OFF. A patch without the engine (every
// patch of before) = 224 and ECHO: the sound of before, sample for sample
// (the code of the 224 and of the echo runs as it did).
#include "../machines/orage/lexicon224/Reverb224.hpp"
#include "../machines/orage/Fx.hpp"                   // orage::Shifter (SHIMMER)
#include "../machines/orage/spaceecho/SpaceEcho.hpp"  // re201::Engine, re201::SpringLine
#include "../machines/rosee/mimeophon/Engine.hpp"     // mimeo::Engine
#include "../machines/insert/modfx/MemoryMan.hpp"     // memoryman::Engine
#include "../machines/orage/effects/Delay.hpp"        // dm2::Engine
#include "../machines/rainmaker/Rainmaker.hpp"        // (2026-11-13, r1) rainmaker::Engine
#include "Families.hpp"                              // (2026-12-24, familles) the TYPEs by groups
#include "FbGuard.hpp"                               // (2026-11-17) the feedbacks held under runaway
#include "../machines/rainmaker/Presets.hpp"          // its presets (read on the UI thread)
#include "../machines/insert/sons3/ConvReverb.hpp"    // (2026-11-17, SONS3) CONV: the convolution reverb
#include "../machines/insert/sons4/SendA4.hpp"        // (2026-11-18, SONS4) GATED, REVERSE
#include "../machines/insert/sons3/Grains.hpp"        // (2026-11-20, volume2) GRAINS on a send bus
#include "../machines/juno106/Chorus.hpp"             // (2026-11-20, volume2) CHORUS: the Juno-106's
#include "../machines/insert/house/Space.hpp"         // (lot2012 reverbes) EASEL SP: the insert's housefx::Spring
#include "../machines/insert/house/Color.hpp"         // (lot2012 reverbes) LO-FI: the insert's housefx::Crush
#include "../machines/insert/v2/Grampian.hpp"         // (lot2012 reverbes) GRAMPIAN: the insert's insv2::Grampian
#include "../machines/insert/x2412b/Blackhole.hpp"    // (lot 2412) BLACKHL: the insert's ins25::Hole
#include "../machines/insert/x2412/SpaceStation.hpp"  // (lot 2412) SPACE ST, ERBE: the inserts' ins24::Station, ins24::Erbe
#include "../machines/insert/x2512b/Room250.hpp"      // (lot 2512b) NONLIN, ROOM 250: the inserts' ins27::NonLin, ins27::Room250

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

namespace core {
namespace sfx {

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
/// (corr console, A14) std::lround of a stored index, without the libm calls
/// (isfinite = __fpclassifyf, lround) that ran several times per bus and per
/// sample: the same result as the plugin's lround (MinGW, the flags of Rack:
/// half away from zero, in float: 0.49999997 -> 1 as it did) for every finite
/// value within +-1e6 (tests/test_corr_console_core.cpp); `def` when not finite.
inline int roundIndex(float v, int def) {
	if (!__builtin_isfinite(v))
		return def;
	v = v < -1e6f ? -1e6f : (v > 1e6f ? 1e6f : v);
	return static_cast<int>(v < 0.f ? v - 0.5f : v + 0.5f);
}

// --- (2026-11-13) the engines of the two buses ----------------------------------------
/// Saved by number: new engines go at the end only.
// (lot2012 reverbes) EASEL SP and GRAMPIAN: the inserts' springs (their code,
// machines/insert/house/Space.hpp and v2/Grampian.hpp, the reverb alone);
// DARKHALL, CHAMBER, PAD VERB, LO-FI: recipes on the same 224 as ROOM and WASH
// (PAD VERB: the Juno's chorus on its tail; LO-FI: the insert's CRUSH on it).
enum ReverbEngine : uint8_t { RV_OFF, RV_224, RV_ROOM, RV_WASH, RV_SHIMMER, RV_FREEZE, RV_SPRING, RV_CONV, RV_GATED, RV_REVERSE, RV_PLATE,
	                          RV_EASEL, RV_GRAMPIAN, RV_DARKHALL, RV_CHAMBER, RV_PADVERB, RV_LOFI,
	                          RV_RAIN,   // (lot2012 effets2) RAINMAKR: Send B's RainBox, its own
	                          RV_STATION, RV_ERBE, RV_HOLE,
	                          RV_NONLIN, RV_ROOM250, kReverbEngines };  // (lot 2412) the Space Station, the Erbe-Verb, the Blackhole
/// (lot2012 reverbes) The engines of before: their settings saved where they were.
constexpr int kReverbEnginesV1 = RV_PLATE + 1;  // (SONS3 CONV, then SONS4 GATED, REVERSE; volume2 PLATE)
constexpr const char* kReverbEngineNames[kReverbEngines] = {"OFF", "224", "ROOM", "WASH", "SHIMMER", "FREEZE", "SPRING", "CONV", "GATED", "REV VERB", "PLATE",
	                                                              "EASEL SP", "GRAMPIAN", "DARKHALL", "CHAMBER", "PAD VERB", "LO-FI", "RAINMAKR", "SPACE ST", "ERBE", "BLACKHL", "NONLIN", "ROOM 250"};  // (v1 cohérence) REV VERB: REVERSE is the insert's and ORAGE's
enum EchoEngine : uint8_t { EC_OFF, EC_ECHO, EC_SPACE, EC_MIMEO, EC_MEMORY, EC_DM2, EC_RAIN, kEchoEngines };
constexpr const char* kEchoEngineNames[kEchoEngines] = {"OFF", "ECHO", "SPACE EC", "MIMEO", "MEM MAN", "DM-2", "RAIN"};
/// Encoders 2-8 of an engine that is not the first of its bus.
constexpr int kEngineKnobs = 7;
enum KnobShow : uint8_t { SH_NONE, SH_PCT, SH_LIST, SH_SEC, SH_HZ, SH_MS, SH_BI, SH_MSX };  // (r1) SH_BI: -100..+100 %, 50 % = 0; (volume2) SH_MSX: ms, lo..hi exponentially
struct FxKnob {
	const char* name;           // <= 8 characters
	float def;                  // 0..1, or a list's position
	uint8_t steps;              // 0 = continuous 0..1, n = a list
	const char* const* labels;  // the list's words
	uint8_t show;               // how the value reads
	float lo, hi;               // SH_SEC, SH_HZ: lo..hi exponentially; SH_MS: 0..hi
};
constexpr FxKnob kNoKnob = {"", 0.f, 0, nullptr, SH_NONE, 0.f, 0.f};
constexpr const char* kLabelsInterval[4] = {"+12", "+7", "+24", "-12"};
constexpr float kShimmerRatio[4] = {2.f, 1.5f, 4.f, 0.5f};
constexpr const char* kLabelsHold[2] = {"OFF", "HOLD"};
constexpr const char* kLabelsOnOff[2] = {"OFF", "ON"};
constexpr const char* kLabelsSpaceMode[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "RVB"};
constexpr const char* kLabelsZone[8] = {"1", "2", "3", "4", "5", "6", "7", "8"};
constexpr const char* kLabelsChoVib[2] = {"CHORUS", "VIBRATO"};
// (2026-11-20, volume2) PLATE: the three plates of the 224.
constexpr const char* kLabelsPlate[3] = {"VOCAL", "PERC", "CONST"};
// (2026-11-13, r1) RAINMAKER (machines/rainmaker, the replica's engine): its
// TYPE (the blank panel, a single tap, then its eight presets), its beat on
// Core's tempo (FREE: the preset's own time), and the large knobs around the
// type's own values (0 = the type's).
constexpr int kRainTypes = 9;
constexpr const char* kLabelsRainType[kRainTypes] = {"BASIC", "PSY 3/16", "DUB", "METAL", "CASCADE", "DRONE", "STRING", "SPECTRAL", "REVERSE"};
constexpr int kRainSyncs = 5;
constexpr const char* kLabelsRainSync[kRainSyncs] = {"FREE", "1/2", "1/4", "1/8", "1/16"};
constexpr float kRainSyncBeats[kRainSyncs] = {0.f, 2.f, 1.f, 0.5f, 0.25f};
/// SYNC: FREE (the pedal's own knob), then the times of ECHO.
constexpr int kSyncSteps = 14;
constexpr const char* kLabelsSync[kSyncSteps] = {"FREE", "1/32", "1/16T", "1/16", "1/16D", "1/8T", "1/8",
                                                 "1/8D", "1/4T", "1/4", "1/4D", "1/2", "1/2D", "1 BAR"};
constexpr const char* kLabelsStationLoop[2] = {"REVERB", "ECHO"};  // (lot 2412)
constexpr FxKnob kReverbKnobs[kReverbEngines][kEngineKnobs] = {
	{kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob},  // OFF
	{kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob},  // 224: ReverbSet's own
	{{"SIZE", 0.4f, 0, nullptr, SH_SEC, 0.6f, 2.5f},  // ROOM: ROOM A, a short room
	 {"TONE", 0.6f, 0, nullptr, SH_HZ, 2000.f, 10000.f},
	 {"PRE-DLY", 0.1f, 0, nullptr, SH_MS, 0.f, 100.f},
	 {"DIFFUSE", 0.6f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"MOD", 0.3f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 kNoKnob, kNoKnob},
	{{"SIZE", 0.5f, 0, nullptr, SH_SEC, 4.f, 35.f},  // WASH: SMALL HALL A, 4-35 s, a high-pass before
	 {"LOW CUT", 0.f, 0, nullptr, SH_HZ, 80.f, 1500.f},  // (r1) 80 Hz by default (was 0.4: 258 Hz, -14.5 dB on drums)
	 {"TONE", 0.5f, 0, nullptr, SH_HZ, 1500.f, 9000.f},
	 {"PRE-DLY", 0.3f, 0, nullptr, SH_MS, 0.f, 200.f},
	 {"MOD", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 kNoKnob, kNoKnob},
	{{"DECAY", 0.5f, 0, nullptr, SH_SEC, 2.f, 16.f},  // SHIMMER: a pitch shifter in the loop of VOCAL PLATE
	 {"INTERVAL", 0.f, 4, kLabelsInterval, SH_LIST, 0.f, 0.f},
	 {"SHIMMER", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TONE", 0.7f, 0, nullptr, SH_HZ, 2000.f, 10000.f},
	 {"PRE-DLY", 0.1f, 0, nullptr, SH_MS, 0.f, 200.f},
	 {"MOD", 0.4f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 kNoKnob},
	{{"FREEZE", 0.f, 2, kLabelsHold, SH_LIST, 0.f, 0.f},  // FREEZE: HOLD = 70 s, the input closed
	 {"DECAY", 0.4f, 0, nullptr, SH_SEC, 1.f, 8.f},
	 {"TONE", 0.6f, 0, nullptr, SH_HZ, 2000.f, 10000.f},
	 {"PRE-DLY", 0.f, 0, nullptr, SH_MS, 0.f, 200.f},
	 kNoKnob, kNoKnob, kNoKnob},
	{{"TONE", 0.5f, 0, nullptr, SH_HZ, 2000.f, 9000.f},  // SPRING: the RE-201's three springs
	 {"DRIVE", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"WIDTH", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"LOW CUT", 0.2f, 0, nullptr, SH_HZ, 40.f, 600.f},
	 kNoKnob, kNoKnob, kNoKnob},
	// (2026-11-17, SONS3) CONV: the convolution reverb (machines/insert/sons3/ConvReverb.hpp)
	{{"SPACE", 2.f, sons3::kSpaces, sons3::kLabelsSpace, SH_LIST, 0.f, 0.f},
	 {"SIZE", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"DAMP", 0.4f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"PRE-DLY", 0.1f, 0, nullptr, SH_MS, 0.f, 200.f},
	 {"WIDTH", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TONE", 0.8f, 0, nullptr, SH_HZ, 1500.f, 18000.f},
	 {"VARIANT", 0.f, sons3::kVariants, sons3::kLabelsVariant, SH_LIST, 0.f, 0.f}},
	// (2026-11-18, SONS4) GATED and REVERSE (machines/insert/sons4/SendA4.hpp)
	{{"SIZE", 0.5f, 0, nullptr, SH_SEC, 1.f, 5.f},
	 {"HOLD", 0.4f, 0, nullptr, SH_MS, 0.f, 600.f},
	 {"RELEASE", 0.2f, 0, nullptr, SH_MS, 0.f, 300.f},
	 {"THRESH", 0.4f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TONE", 0.6f, 0, nullptr, SH_HZ, 2000.f, 10000.f},
	 {"PRE-DLY", 0.1f, 0, nullptr, SH_MS, 0.f, 100.f},
	 {"TYPE", 0.f, sons4::kGatedTypes, sons4::kLabelsGatedType, SH_LIST, 0.f, 0.f}},
	{{"LENGTH", 1.f, sons4::kRevLengths, sons4::kLabelsRevLength4, SH_LIST, 0.f, 0.f},
	 {"DECAY", 0.5f, 0, nullptr, SH_SEC, 1.f, 8.f},
	 {"FADE", 0.4f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TONE", 0.6f, 0, nullptr, SH_HZ, 2000.f, 10000.f},
	 {"PRE-DLY", 0.f, 0, nullptr, SH_MS, 0.f, 100.f},
	 kNoKnob, kNoKnob},
	// (2026-11-20, volume2) PLATE: a plate program of the 224 (as ROOM and WASH are recipes on it)
	{{"PLATE", 0.f, 3, kLabelsPlate, SH_LIST, 0.f, 0.f},
	 {"DECAY", 0.4f, 0, nullptr, SH_SEC, 0.5f, 8.f},
	 {"TONE", 0.6f, 0, nullptr, SH_HZ, 2000.f, 12000.f},
	 {"PRE-DLY", 0.05f, 0, nullptr, SH_MS, 0.f, 100.f},
	 {"BASS", 0.4f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"DIFFUSE", 0.7f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"MOD", 0.3f, 0, nullptr, SH_PCT, 0.f, 0.f}},
	// (lot2012 reverbes) EASEL SP: the insert's Easel tank, its REVERB at the top
	{{"DWELL", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TONE", 0.6f, 0, nullptr, SH_HZ, 700.f, 6000.f},
	 {"SIZE", 1.f, 3, housefx::kLabelsSpringSize, SH_LIST, 0.f, 0.f},
	 kNoKnob, kNoKnob, kNoKnob, kNoKnob},
	// GRAMPIAN: the insert's 636 (germanium preamp into two springs), the springs alone
	{{"DRIVE", 0.35f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TONE", 0.55f, 0, nullptr, SH_HZ, 800.f, 7000.f},
	 {"SIZE", 1.f, 3, insv2::kLabelsSize3, SH_LIST, 0.f, 0.f},
	 kNoKnob, kNoKnob, kNoKnob, kNoKnob},
	// DARKHALL: LARGE HALL B, long, its treble dying early, its bass long
	{{"DECAY", 0.5f, 0, nullptr, SH_SEC, 2.f, 20.f},
	 {"TONE", 0.3f, 0, nullptr, SH_HZ, 600.f, 5000.f},
	 {"BASS", 0.7f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"PRE-DLY", 0.2f, 0, nullptr, SH_MS, 0.f, 150.f},
	 {"DIFFUSE", 0.6f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"MOD", 0.35f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 kNoKnob},
	// CHAMBER: the 224's CHAMBER, short, dense, bright
	{{"SIZE", 0.4f, 0, nullptr, SH_SEC, 0.25f, 2.f},
	 {"TONE", 0.65f, 0, nullptr, SH_HZ, 2000.f, 14000.f},
	 {"PRE-DLY", 0.1f, 0, nullptr, SH_MS, 0.f, 50.f},
	 {"BASS", 0.3f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"MOD", 0.1f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 kNoKnob, kNoKnob},
	// PAD VERB: a long hall, the Juno's chorus slowed down on its tail
	{{"DECAY", 0.55f, 0, nullptr, SH_SEC, 2.f, 16.f},
	 {"DEPTH", 0.6f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"RATE", 0.3f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TONE", 0.45f, 0, nullptr, SH_HZ, 1500.f, 9000.f},
	 {"PRE-DLY", 0.25f, 0, nullptr, SH_MS, 0.f, 200.f},
	 {"MOD", 0.7f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 kNoKnob},
	// LO-FI: a hall through a narrow band, then the insert's CRUSH (bits, rate)
	{{"DECAY", 0.45f, 0, nullptr, SH_SEC, 0.6f, 6.f},
	 {"BITS", 0.4f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"RATE", 0.4f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"LOW CUT", 0.5f, 0, nullptr, SH_HZ, 100.f, 1500.f},
	 {"HI CUT", 0.4f, 0, nullptr, SH_HZ, 1000.f, 8000.f},
	 {"DRIVE", 0.3f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 kNoKnob},
	// (lot2012 effets2) RAINMAKR: Send B's RAIN (RainBox), its TYPE, its beat on
	// Core's tempo, FEEDBACK and TONE around the type's own (PITCH, COMB: the type's)
	{{"TYPE", 4.f, kRainTypes, kLabelsRainType, SH_LIST, 0.f, 0.f},
	 {"SYNC", 2.f, kRainSyncs, kLabelsRainSync, SH_LIST, 0.f, 0.f},
	 {"FEEDBACK", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f},
	 {"TONE", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f},
	 kNoKnob, kNoKnob, kNoKnob},
	// (lot 2412) SPACE ST: one line of 255 ms; the pattern of the taps heard, the
	// loop (the fifteen taps that move, or the echo's), its two decays
	{{"PROGRAM", 10.f, ins24::kStationPatterns, ins24::kStationNames, SH_LIST, 0.f, 0.f},
	 {"DECAY", 0.6f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"ECHO", 0.7f, 0, nullptr, SH_MS, 0.f, 255.f},
	 {"MOTION", 0.4f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"LOW DCY", 0.6f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"HI DCY", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"LOOP", 0.f, 2, kLabelsStationLoop, SH_LIST, 0.f, 0.f}},
	// ERBE: every dimension continuous; DECAY: the walls' gain, for ever from 83 %
	{{"SIZE", 0.6f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"DECAY", 0.72f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"PRE-DLY", 0.05f, 0, nullptr, SH_MS, 0.f, 500.f},
	 {"ABSORB", 0.45f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"DEPTH", 0.4f, 0, nullptr, SH_BI, 0.f, 0.f},
	 {"SPEED", 0.4f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TILT", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f}},
	// BLACKHL: GRAVITY left of the middle the inverse decay; FEEDBK: for ever over 90 %, frozen over 97 %
	{{"GRAVITY", 0.72f, 0, nullptr, SH_BI, 0.f, 0.f},
	 {"SIZE", 0.6f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"PRE-DLY", 0.f, 0, nullptr, SH_MS, 0.f, 2000.f},
	 {"FEEDBK", 0.f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"MOTION", 0.35f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"LOW", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f},
	 {"HIGH", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f}},
	// (lot 2512b) NONLIN: a burst on every sound, then nothing; SHAPE left of the middle: it swells
	{{"TIME", 0.6f, 0, nullptr, SH_MSX, 0.04f, 1.f},
	 {"SHAPE", 0.55f, 0, nullptr, SH_BI, 0.f, 0.f},
	 {"DENSITY", 0.8f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TONE", 0.7f, 0, nullptr, SH_HZ, 900.f, 18000.f},
	 {"PRE-DLY", 0.f, 0, nullptr, SH_MS, 0.f, 300.f},
	 {"IMAGE", 0.f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"LOW CUT", 0.3f, 0, nullptr, SH_HZ, 20.f, 900.f}},
	// ROOM 250: loops side by side, each drifting; the decay of the lows and the highs apart
	{{"DECAY", 0.5f, 0, nullptr, SH_SEC, 0.4f, 10.f},
	 {"LOW DCY", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f},
	 {"HI DCY", 0.45f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"MOTION", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"PRE-DLY", 0.06f, 0, nullptr, SH_MS, 0.f, 200.f},
	 {"DIFFUSE", 0.45f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TONE", 0.6f, 0, nullptr, SH_HZ, 1500.f, 12000.f}},
};
constexpr FxKnob kEchoKnobs[kEchoEngines][kEngineKnobs] = {
	{kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob},  // OFF
	{kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob},  // ECHO: EchoSet's own
	{{"MODE", 0.f, 12, kLabelsSpaceMode, SH_LIST, 0.f, 0.f},  // SPACE ECHO: head 1 = the SYNC time
	 {"SYNC", 7.f, kSyncSteps, kLabelsSync, SH_LIST, 0.f, 0.f},
	 {"RATE", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"INTENS", 0.35f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"BASS", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"TREBLE", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"SPRING", 0.f, 0, nullptr, SH_PCT, 0.f, 0.f}},
	{{"ZONE", 3.f, 8, kLabelsZone, SH_LIST, 0.f, 0.f},  // MIMEOPHON
	 {"RATE", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"REPEATS", 0.4f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"COLOR", 0.6f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"HALO", 0.2f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"HOLD", 0.f, 2, kLabelsHold, SH_LIST, 0.f, 0.f},
	 {"SYNC", 1.f, 2, kLabelsOnOff, SH_LIST, 0.f, 0.f}},
	{{"SYNC", 0.f, kSyncSteps, kLabelsSync, SH_LIST, 0.f, 0.f},  // MEMORY MAN, echo only
	 {"DELAY", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"FEEDBACK", 0.35f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"DEPTH", 0.2f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"MODE", 0.f, 2, kLabelsChoVib, SH_LIST, 0.f, 0.f},
	 {"LEVEL", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 kNoKnob},
	{{"SYNC", 0.f, kSyncSteps, kLabelsSync, SH_LIST, 0.f, 0.f},  // DM-2, its echo alone
	 {"RATE", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"INTENS", 0.35f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 {"ECHO", 0.6f, 0, nullptr, SH_PCT, 0.f, 0.f},
	 kNoKnob, kNoKnob, kNoKnob},
	{{"TYPE", 0.f, kRainTypes, kLabelsRainType, SH_LIST, 0.f, 0.f},  // (2026-11-13, r1) RAINMAKER
	 {"SYNC", 2.f, kRainSyncs, kLabelsRainSync, SH_LIST, 0.f, 0.f},
	 {"FEEDBACK", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f},
	 {"TONE", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f},
	 {"PITCH", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f},
	 {"COMB FB", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f},
	 {"COMB SZ", 0.5f, 0, nullptr, SH_BI, 0.f, 0.f}},
};
/// (2026-11-13, r1) The level of each engine against its bus's first one (the
/// 224, the ECHO: 1, untouched), set so that a percussive send and a held one
/// both come out within 3 dB of it (son.md D8; tests/test_r1_socle_fx.cpp
/// measures them). Engines added on 13/11: no patch of before plays them.
/// Measured (chords / drums against the 224, the ECHO), before -> after:
/// WASH -1.2 / -14.5 -> +2.8 / -2.0 (its LOW CUT 258 -> 80 Hz by default, -2 dB),
/// SHIMMER +0.5 / +3.7 -> -1.0 / +2.2 (-1.5 dB), FREEZE +3.2 / +0.8 -> +2.2 /
/// -0.2 (-1 dB), SPRING -1.3 / -4.7 -> +0.7 / -2.7 (+2 dB), MIMEOPHON -1.3 /
/// -3.6 -> +0.2 / -2.1 (+1.5 dB). ROOM, SPACE ECHO, MEMORY MAN, DM-2 were within.
constexpr float kReverbTrim[kReverbEngines] = {1.f, 1.f, 1.f, 0.7943f, 0.8414f, 0.8913f, 1.2589f, 0.5888f, 0.7244f, 1.5668f, 1.1885f,
                                                0.3323f, 0.3864f, 0.7153f, 1.4174f, 0.5781f, 1.9611f,  // (lot2012 reverbes) EASEL SP .. LO-FI: PLATE's level on a FORET loop at the defaults (-9.6, -8.3, -2.9, +3.0, -4.8, +5.9 dB before)  // (SONS3) CONV: -4.6 dB; (SONS4) GATED -2.8 dB, REVERSE +3.9 dB; (volume2) PLATE +1.5 dB: measured
                                                1.f,  // (lot2012 effets2) RAINMAKR: its trim is per TYPE (kRainRevTrim)
                                                ins24::kStationLevel, ins24::kErbeLevel, ins25::kHoleLevel, ins27::kNonLinLevel, ins27::kRoom250Level};  // (lot 2412) PLATE's level: measured
constexpr float kEchoTrim[kEchoEngines] = {1.f, 1.f, 1.f, 1.1885f, 1.f, 1.f, 1.f};
/// (2026-11-13, r1) A change of engine: the engine left goes on with its tail
/// (nothing more sent into it) over these seconds while the new one starts.
constexpr float kReverbTailSeconds = 3.f;
constexpr float kEchoTailSeconds = 4.f;   // the echoes' long memories: a longer fade
constexpr float kTailCutSeconds = 0.03f;  // a tail still there at the next change: out first
/// (2026-11-17, crash test) The engine taken comes in over this time (was 30 ms:
/// ROOM's and SPRING's steep starts jumped out of the return at a change).
constexpr float kEngineInSeconds = 0.08f;
/// (2026-11-13, r1) Seconds an engine with a big memory stays made once left
/// (its tail done) before the UI thread gives its memory back.
constexpr float kMemoryKeepSeconds = 10.f;

/// A knob's value, as the display says it.
inline void fxKnobText(const FxKnob& k, float v, char* out, size_t n) {
	switch (k.show) {
		case SH_PCT: std::snprintf(out, n, "%d%%", static_cast<int>(std::lround(clampf(v, 0.f, 1.f) * 100.f))); return;
		case SH_LIST: {
			int i = static_cast<int>(std::lround(v));
			i = i < 0 ? 0 : (i >= k.steps ? k.steps - 1 : i);
			std::snprintf(out, n, "%s", k.labels ? k.labels[i] : "");
			return;
		}
		case SH_SEC: {
			float s = k.lo * std::pow(k.hi / k.lo, clampf(v, 0.f, 1.f));
			std::snprintf(out, n, s < 10.f ? "%.1fs" : "%.0fs", static_cast<double>(s));
			return;
		}
		case SH_HZ: {
			float hz = k.lo * std::pow(k.hi / k.lo, clampf(v, 0.f, 1.f));
			if (hz >= 1000.f)
				std::snprintf(out, n, "%.1fk", static_cast<double>(hz / 1000.f));
			else
				std::snprintf(out, n, "%dHz", static_cast<int>(std::lround(hz)));
			return;
		}
		case SH_MS: std::snprintf(out, n, "%dms", static_cast<int>(std::lround(k.hi * clampf(v, 0.f, 1.f)))); return;
		case SH_BI: std::snprintf(out, n, "%+d%%", static_cast<int>(std::lround((clampf(v, 0.f, 1.f) - 0.5f) * 200.f))); return;
		case SH_MSX: std::snprintf(out, n, "%dms", static_cast<int>(std::lround(1000.f * k.lo * std::pow(k.hi / k.lo, clampf(v, 0.f, 1.f))))); return;
		default: std::snprintf(out, n, "%s", ""); return;
	}
}
inline float fxKnobClamp(const FxKnob& k, float v) {
	if (!std::isfinite(v))
		return k.def;
	if (k.steps > 0)
		return clampf(static_cast<float>(std::lround(v)), 0.f, k.steps - 1.f);
	return clampf(v, 0.f, 1.f);
}
/// exp map of a knob of SH_SEC / SH_HZ.
inline float fxKnobMap(const FxKnob& k, float v) { return k.lo * std::pow(k.hi / k.lo, clampf(v, 0.f, 1.f)); }

// --- the settings (plain structs: Undo, the patch) ---------------------------------------
struct ReverbSet {
	float on = 1.f;         // 0 / 1
	float program = 2.f;    // 0..7, the 224's programs (2 = Large Hall B)
	float decay = 0.45f;    // 0..1: 0.6 .. 12 s
	float predelay = 0.15f; // 0..1: 0 .. 200 ms
	float tone = 0.55f;     // 0..1: treble decay 1.5 .. 10 kHz
	float bass = 0.55f;     // 0..1: bass time 0.5x .. 2x the mid time
	float diffusion = 0.6f; // 0..1
	float mod = 0.4f;       // 0..1: 0 = no mode enhancement
	// (2026-11-13) The engine when `on` (ReverbEngine, RV_224 .. ; absent = 224)
	// and the settings of each other engine (each keeps its own).
	float engine = 1.f;
	float x[kReverbEngines][kEngineKnobs];
	ReverbSet() {
		for (int e = 0; e < kReverbEngines; e++)
			for (int k = 0; k < kEngineKnobs; k++)
				x[e][k] = kReverbKnobs[e][k].def;
	}
	/// The engine that sounds when on (RV_224 .. kReverbEngines - 1).
	int engineIndex() const {
		int e = roundIndex(engine, RV_224);
		return e < RV_224 ? RV_224 : (e >= kReverbEngines ? kReverbEngines - 1 : e);
	}
};
enum EchoMode : uint8_t { ECHO_TAPE, ECHO_BBD, ECHO_DIGITAL, kEchoModes };
constexpr const char* kEchoModeNames[kEchoModes] = {"TAPE", "BBD", "DIGITAL"};
/// The times of ECHO, in beats (a quarter note = 1).
constexpr int kEchoTimes = 13;
constexpr float kEchoBeats[kEchoTimes] = {0.125f, 1.f / 6.f, 0.25f, 0.375f, 1.f / 3.f, 0.5f, 0.75f,
                                          2.f / 3.f, 1.f, 1.5f, 2.f, 3.f, 4.f};
constexpr const char* kEchoTimeNames[kEchoTimes] = {"1/32", "1/16T", "1/16", "1/16D", "1/8T", "1/8", "1/8D",
                                                    "1/4T", "1/4", "1/4D", "1/2", "1/2D", "1 BAR"};
struct EchoSet {
	float on = 1.f;        // 0 / 1
	float time = 6.f;      // index in kEchoTimes (1/8D)
	float feedback = 0.4f; // 0..1.1
	float lowCut = 0.25f;  // 0..1: 20 .. 1000 Hz in the loop
	float highCut = 0.6f;  // 0..1: 1 .. 18 kHz in the loop
	float wow = 0.25f;     // 0..1
	float pingPong = 0.f;  // 0..1
	float mode = 0.f;      // EchoMode
	// (2026-11-13) The engine when `on` (EchoEngine, EC_ECHO .. ; absent = ECHO).
	float engine = 1.f;
	float x[kEchoEngines][kEngineKnobs];
	EchoSet() {
		for (int e = 0; e < kEchoEngines; e++)
			for (int k = 0; k < kEngineKnobs; k++)
				x[e][k] = kEchoKnobs[e][k].def;
	}
	int engineIndex() const {
		int e = roundIndex(engine, EC_ECHO);
		return e < EC_ECHO ? EC_ECHO : (e >= kEchoEngines ? kEchoEngines - 1 : e);
	}
};
constexpr const char* kReverbProgramShort[lex224::PROGRAMS] = {"SM HALL", "V PLATE", "LG HALL", "CHAMBER",
                                                               "P PLATE", "HALL A",  "ROOM A",  "CD PLATE"};

inline float reverbSeconds(float decay) {
	float d = clampf(decay, 0.f, 1.f);
	return 0.6f + 11.4f * d * d;
}
inline float lowCutHz(float v) { return 20.f * std::pow(50.f, clampf(v, 0.f, 1.f)); }
inline float highCutHz(float v) { return 1000.f * std::pow(18.f, clampf(v, 0.f, 1.f)); }
/// Seconds of one echo at `bpm`.
inline float echoSeconds(const EchoSet& s, float bpm) {
	int i = static_cast<int>(std::lround(s.time));
	i = i < 0 ? 0 : (i >= kEchoTimes ? kEchoTimes - 1 : i);
	float b = bpm > 1.f ? bpm : 120.f;
	return kEchoBeats[i] * 60.f / b;
}

// (Moved up from the echo, 2026-11-13: the reverb's engines use them too.)
struct OnePoleLp {
	float z = 0.f, a = 1.f;
	void set(float hz, float sr) { a = 1.f - std::exp(-2.f * 3.14159265f * clampf(hz, 10.f, 0.45f * sr) / sr); }
	float process(float x) { return z += a * (x - z); }
};
struct OnePoleHp {
	OnePoleLp lp;
	void set(float hz, float sr) { lp.set(hz, sr); }
	float process(float x) { return x - lp.process(x); }
};

/// (2026-11-13, r1) RAINMAKER on Send B: the replica's engine (16-tap rhythm
/// delay and 64-tap comb, machines/rainmaker, unchanged), its parameters, and
/// its nine TYPES (the blank panel, then its eight presets), all made with it
/// on the UI thread (44 s of stereo lines: 17 MB at 48 kHz). Wet only.
struct RainBox {
	rainmaker::Engine e;
	float type[kRainTypes][rainmaker::P_COUNT];
	float p[rainmaker::P_COUNT];
	int typeNow = -1;
	// (an2212 moteurs) TYPE or SYNC turned while it rings: the taps jumped (up to 7 V in
	// one sample). 12 ms out, changed, 48 ms for the taps to glide there, 12 ms in.
	int syncNow = 0;
	float dip = 1.f;
	RainBox() {
		const std::vector<rainmaker::PresetDef>& pre = rainmaker::factoryPresets();
		for (int t = 0; t < kRainTypes; t++) {
			rainmaker::defaultParams(type[t]);
			if (t > 0 && t - 1 < static_cast<int>(pre.size()))
				for (const rainmaker::PresetValue& v : pre[static_cast<size_t>(t - 1)].values)
					if (v.id >= 0 && v.id < rainmaker::P_COUNT)
						type[t][v.id] = v.value;
		}
		std::memcpy(p, type[0], sizeof(p));
	}
	/// Allocates (its lines): never on the audio thread.
	void setSampleRate(float sr) { e.setSampleRate(sr); }
	void reset() {
		e.reset();
		typeNow = -1;
	}
	/// One sample, the settings `kn` (kEchoKnobs[EC_RAIN]).
	void process(const float* kn, float bpm, float l, float r, float& yl, float& yr) {
		using namespace rainmaker;
		int t = static_cast<int>(std::lround(clampf(kn[0], 0.f, kRainTypes - 1.f)));
		int sy = static_cast<int>(std::lround(core::sfx::clampf(kn[1], 0.f, kRainSyncs - 1.f)));
		if (typeNow >= 0 && (t != typeNow || sy != syncNow)) {
			dip -= 1.f / (0.012f * e.sr);
			if (dip > 0.f) {
				t = typeNow;
				sy = syncNow;
			}
			else
				dip = -4.f;
		}
		else if (dip < 1.f)
			dip = std::min(1.f, dip + 1.f / (0.012f * e.sr));
		syncNow = sy;
		if (t != typeNow) {
			std::memcpy(p, type[t], sizeof(p));
			typeNow = t;
		}
		const float* b = type[t];
		auto around = [](float base, float k) { return core::sfx::clampf(base + (k - 0.5f), 0.f, 1.f); };
		p[P_MIX] = 1.f;
		p[P_DLY_FB] = around(b[P_DLY_FB], kn[2]);
		p[P_TONE] = around(b[P_TONE], kn[3]);
		p[P_PITCH] = around(b[P_PITCH], kn[4]);
		p[P_CFB] = around(b[P_CFB], kn[5]);
		p[P_CSIZE] = around(b[P_CSIZE], kn[6]);
		float bp = bpm > 1.f ? bpm : 120.f;
		p[P_TIME] = sy > 0 ? beatParam(kRainSyncBeats[sy] * 60000.f / bp) : b[P_TIME];
		Controls c;
		c.params = p;
		c.inL = l;
		c.inR = r;
		c.inRPatched = true;
		Outputs o;
		e.process(c, o);
		yl = o.outL;
		yr = o.outR;
		if (dip < 1.f) {
			yl *= std::max(0.f, dip);
			yr *= std::max(0.f, dip);
		}
	}
};

/// (an2212 moteurs) The seconds of silence at the input an engine is given before it
/// sleeps follow its settings: DECAY, FEEDBACK or TIME turned down (HOLD let go)
/// long after the last note made that wait shorter than the silence already
/// counted, and the tail still ringing was cut dead in one sample (-21 dBFS, ECHO).
/// A wait that shrinks (over 2 %: a clock's jitter is not a knob) counts again from there.
struct TailWait {
	float at = 0.f;
	/// True: asleep now. `quiet`: the caller's count of seconds.
	bool over(float& quiet, float wait) {
		if (wait < 0.98f * at) {
			quiet = 0.f;
			at = wait;
		}
		else if (wait > at)
			at = wait;
		return quiet > wait;
	}
};

// --- the reverb ---------------------------------------------------------------------------
struct Reverb {
	lex224::Engine eng;
	lex224::Params vp;
	// (2026-11-20, perf) set()'s 224 laws, kept while the settings stay.
	bool netSet_ = false, netEnh_ = false;
	float netIn_[6] = {}, netMid_ = 0.f, netBass_ = 0.f, netTreble_ = 0.f;
	int netPre_ = 0, netDiff_ = 0, netShift_ = 1;
	float sr = 48000.f;
	int program = -1, programAsked = 2;
	float progGain = 0.f;
	float quiet = 1e9f;  // seconds the input has been silent (asleep at first)
	TailWait wait;       // (an2212 moteurs)
	bool awake = false;
	// (2026-11-13) The engines: the one asked, the one sounding, the dip
	// between them; the recipes' own pieces (made here, never on the audio
	// thread).
	int engineAsked = RV_224, engine = RV_224;
	float engGain = 1.f;
	float knob[kEngineKnobs] = {};  // the settings of the engine asked
	lex224::Params rp;              // the recipes' 224
	orage::Shifter shifter;         // SHIMMER
	float shmFb = 0.f;
	std::unique_ptr<re201::SpringLine> springs[3];  // SPRING
	OnePoleHp washHp[2][2];         // WASH: 12 dB an octave before the 224
	float washComp = 1.f;           // (2026-11-17) its LOW CUT's loss given back
	// (v10 console, pass 2) PLATE: what DECAY and BASS over their defaults add
	// taken back (+8.6 dB over the 224 with all at the top, 7.9 V): 9 dB and
	// 3 dB a whole turn. At the defaults and under: 1, to the sample.
	float plateComp = 1.f, plateTo = 1.f, plateFor[2] = {-1.f, -1.f};
	int plateNow = -1;      // (an2212 moteurs) the plate that sounds, its dip while another is asked
	float plateDip = 1.f;
	int gatedNow = -1;      // the same for GATED's TYPE
	float gatedDip = 1.f;
	// The laws of `knob` (a pow each), worked out again only when the setting moves.
	struct Mapped {
		int engine = -1;
		float knob = 0.f, value = 0.f;
	} mappedAt[kEngineKnobs];
	float mapped(int k) {
		Mapped& m = mappedAt[k];
		if (m.engine != engine || m.knob != knob[k]) {
			m.engine = engine;
			m.knob = knob[k];
			m.value = fxKnobMap(kReverbKnobs[engine][k], knob[k]);
		}
		return m.value;
	}
	float lofiKnob = -1.f, lofiCut = 0.f, lofiTone = 0.f;  // the same for lofiPost (HI CUT)
	// recipeTail()'s laws, kept too.
	mutable int tailLawEngine = -1;
	mutable float tailLawKnob[kEngineKnobs] = {}, tailLaw = 0.f;
	template <typename F>
	float tailKept(F law) const {
		if (tailLawEngine != engine || std::memcmp(tailLawKnob, knob, sizeof(tailLawKnob)) != 0) {
			tailLawEngine = engine;
			std::memcpy(tailLawKnob, knob, sizeof(tailLawKnob));
			tailLaw = law();
		}
		return tailLaw;
	}
	float easelSize = -1.f, easelDip = 1.f;
	static float plateCompOf(float decay, float bass) {
		float d = clampf(decay, 0.f, 1.f) - kReverbKnobs[RV_PLATE][1].def, b = clampf(bass, 0.f, 1.f) - kReverbKnobs[RV_PLATE][4].def;
		float db = 9.f * (d > 0.f ? d : 0.f) + 3.f * (b > 0.f ? b : 0.f);
		return db > 0.f ? std::pow(10.f, -db / 20.f) : 1.f;
	}
	OnePoleHp springHp[2];
	sons4::SendA4 a4;  // (2026-11-18, SONS4) GATED, REVERSE (and Core's tempo: a4.bpm)
	OnePoleLp springLp[2];
	float filtHz[3] = {-1.f, -1.f, -1.f};  // the frequencies the filters are set for
	// (lot2012 reverbes) The new engines' pieces, made here (never on the audio
	// thread): the inserts' Easel tank and Grampian (their springs: 340 kB
	// each), the Juno chorus of PAD VERB, the CRUSH and the band of LO-FI.
	std::unique_ptr<housefx::Spring> easel;
	std::unique_ptr<insv2::Grampian> gramp;
	juno::Chorus padChorus;
	housefx::Crush crush;
	OnePoleHp lofiHp[2][2];
	OnePoleLp lofiLp[2];
	float lofiHz[2] = {-1.f, -1.f};
	/// The engines that do not run on the 224 (their tail rings on their own lines).
	static bool springLike(int e) { return e == RV_SPRING || e == RV_EASEL || e == RV_GRAMPIAN; }
	// (lot2012 effets2) RAINMAKR: Send B's RainBox (the replica's engine, 17 MB
	// of lines), made on the UI thread when first wanted (serviceRain()), then
	// kept until the bus goes. Silent until it is there.
	RainBox* rain = nullptr;  // the audio thread's
	std::atomic<RainBox*> rainReady{nullptr};
	std::atomic<bool> rainWanted{false};
	std::atomic<float> rainSr{48000.f};
	/// springLike(), and RAINMAKR: the tail rings on the engine's own lines.
	static bool ownLines(int e) { return springLike(e) || e == RV_RAIN || isLot2412(e); }
	static bool isLot2412(int e) { return e == RV_STATION || e == RV_ERBE || e == RV_HOLE || e == RV_NONLIN || e == RV_ROOM250; }
	// (lot 2412) SPACE ST, ERBE: their lines (0.2 and 2.4 MB, for 192 kHz) made on the
	// UI thread when first wanted, as RAINMAKR's; silent until they are there.
	template <class T>
	struct Late {
		T* audio = nullptr;  // the audio thread's
		std::atomic<T*> ready{nullptr};
		std::atomic<bool> wanted{false};
		~Late() { delete ready.load(std::memory_order_acquire); }
		T* take() {
			if (!audio) {
				audio = ready.load(std::memory_order_acquire);
				if (!audio)
					wanted.store(true, std::memory_order_relaxed);
				else
					fresh = true;
			}
			return audio;
		}
		void service(float sr) {
			if (!ready.load(std::memory_order_acquire) && wanted.load(std::memory_order_relaxed)) {
				T* e = new T;
				e->prepare(192000.f);  // no rate change allocates after this
				e->setSampleRate(sr);
				ready.store(e, std::memory_order_release);
			}
		}
		bool fresh = false;
	};
	Late<ins24::Station> station;
	Late<ins24::Erbe> erbe;
	Late<ins25::Hole> hole;  // BLACKHL: 9 MB
	Late<ins27::NonLin> nonlin;  // (lot 2512b) 4 MB, 2.4 MB
	Late<ins27::Room250> room250;
	static ins27::NonLinSet nonlinSet(const float* kn) {
		ins27::NonLinSet s;
		s.time = kn[0];
		s.shape = kn[1];
		s.density = kn[2];
		s.tone = kn[3];
		s.pre = kn[4];
		s.image = kn[5];
		s.low = kn[6];
		return s;
	}
	static ins27::Room250Set room250Set(const float* kn) {
		ins27::Room250Set s;
		s.decay = kn[0];
		s.low = kn[1];
		s.high = kn[2];
		s.motion = kn[3];
		s.pre = kn[4];
		s.diffuse = kn[5];
		s.tone = kn[6];
		return s;
	}
	static ins24::StationSet stationSet(const float* kn) {
		ins24::StationSet s;
		s.pattern = roundIndex(kn[0], 0);
		s.pattern = s.pattern < 0 ? 0 : (s.pattern >= ins24::kStationPatterns ? ins24::kStationPatterns - 1 : s.pattern);
		s.decay = kn[1];
		s.echo = kn[2];
		s.motion = kn[3];
		s.low = kn[4];
		s.high = kn[5];
		s.mode = kn[6];
		return s;
	}
	static ins24::ErbeSet erbeSet(const float* kn) {
		ins24::ErbeSet s;
		s.size = kn[0];
		s.decay = kn[1];
		s.pre = kn[2];
		s.absorb = kn[3];
		s.depth = kn[4];
		s.speed = kn[5];
		s.tilt = kn[6];
		return s;
	}
	static ins25::HoleSet holeSet(const float* kn) {
		ins25::HoleSet s;
		s.gravity = kn[0];
		s.size = kn[1];
		s.pre = kn[2];
		s.feedback = kn[3];
		s.motion = kn[4];
		s.low = kn[5];
		s.high = kn[6];
		return s;
	}
	void runLot2412(int e, const float* kn, float l, float r, float& yl, float& yr) {
		yl = yr = 0.f;
		if (e == RV_STATION) {
			if (ins24::Station* s = station.take()) {
				if (station.fresh && s->sr != sr)  // the rate moved while it was made
					s->setSampleRate(sr);
				station.fresh = false;
				s->process(stationSet(kn), l, r, yl, yr);
			}
		}
		else if (e == RV_HOLE) {
			if (ins25::Hole* h = hole.take()) {
				if (hole.fresh && h->sr != sr)
					h->setSampleRate(sr);
				hole.fresh = false;
				h->process(holeSet(kn), l, r, yl, yr);
			}
		}
		else if (e == RV_NONLIN) {
			if (ins27::NonLin* n = nonlin.take()) {
				if (nonlin.fresh && n->sr != sr)
					n->setSampleRate(sr);
				nonlin.fresh = false;
				n->process(nonlinSet(kn), l, r, yl, yr);
			}
		}
		else if (e == RV_ROOM250) {
			if (ins27::Room250* m = room250.take()) {
				if (room250.fresh && m->sr != sr)
					m->setSampleRate(sr);
				room250.fresh = false;
				m->process(room250Set(kn), l, r, yl, yr);
			}
		}
		else if (ins24::Erbe* b = erbe.take()) {
			if (erbe.fresh && b->sr != sr)
				b->setSampleRate(sr);
			erbe.fresh = false;
			b->process(erbeSet(kn), l, r, yl, yr);
		}
		// Over 100 % the loops fill up: never over 10 V out of the bus.
		yl = fbguard::softCeiling(yl);
		yr = fbguard::softCeiling(yr);
	}
	/// UI thread, each frame: RAINMAKR's memory when wanted.
	void serviceRain() {
		if (!rainReady.load(std::memory_order_acquire) && rainWanted.load(std::memory_order_relaxed)) {
			RainBox* e = new RainBox;
			e->setSampleRate(rainSr.load(std::memory_order_relaxed));
			rainReady.store(e, std::memory_order_release);
		}
		station.service(rainSr.load(std::memory_order_relaxed));  // (lot 2412)
		erbe.service(rainSr.load(std::memory_order_relaxed));
		hole.service(rainSr.load(std::memory_order_relaxed));
		nonlin.service(rainSr.load(std::memory_order_relaxed));
		room250.service(rainSr.load(std::memory_order_relaxed));
	}
	/// RAINMAKR, one sample: its four settings `kn` (TYPE, SYNC, FEEDBACK, TONE)
	/// as Send B's seven (PITCH, COMB FB, COMB SZ: the type's own).
	void runRain(const float* kn, float l, float r, float& yl, float& yr) {
		if (!rain) {
			rain = rainReady.load(std::memory_order_acquire);
			if (!rain) {
				rainWanted.store(true, std::memory_order_relaxed);
				yl = yr = 0.f;
				return;
			}
		}
		const float q[kEngineKnobs] = {kn[0], kn[1], kn[2], kn[3], 0.5f, 0.5f, 0.5f};
		rain->process(q, a4.bpm, l, r, yl, yr);
		// Each TYPE at CHAMBER's level (its defaults, the same send: a loop of chords
		// and drums, SYNC 1/4 at 120 BPM). Measured before: BASIC +6.3, PSY 3/16 +2.8,
		// DUB +9.0, METAL -1.6, CASCADE +7.3, DRONE +2.9, STRING +4.6, SPECTRAL -5.3,
		// REVERSE +6.9 dB.
		static constexpr float kRainRevTrim[kRainTypes] = {0.4842f, 0.7253f, 0.3544f, 1.1954f, 0.4305f, 0.7170f, 0.5861f, 1.8302f, 0.4529f};
		const float g = kRainRevTrim[std::max(0, rain->typeNow)];  // (an2212 moteurs) the TYPE that sounds, not the one asked
		yl *= g;
		yr *= g;
	}
	/// EASEL SP / GRAMPIAN: the reverb alone (the insert's dry taken off), `kn` its settings.
	void runSpringsOf(int e, const float* kn, float l, float r, float& yl, float& yr) {
		float al = l, ar = r;
		if (e == RV_EASEL) {
			// (an2212 moteurs) another SIZE of spring while it rings: 12 ms out, changed, 12 ms in
			if (easelSize < 0.f)
				easelSize = kn[2];
			if (kn[2] != easelSize) {
				easelDip -= 1.f / (0.012f * sr);
				if (easelDip <= 0.f) {
					easelDip = 0.f;
					easelSize = kn[2];
				}
			}
			else if (easelDip < 1.f)
				easelDip = std::min(1.f, easelDip + 1.f / (0.012f * sr));
			const float q[4] = {1.f, kn[0], kn[1], easelSize};  // REVERB at the top, DWELL, TONE, SIZE
			easel->process(al, ar, q);
			yl = (al - l) * easelDip;
			yr = (ar - r) * easelDip;
			return;
		}
		else {
			const float q[5] = {kn[0], 1.f, kn[1], kn[2], 0.f};  // DRIVE, REVERB at the top, TONE, SIZE, DRY clean
			static const sons4::Ctx ctx;
			gramp->process(al, ar, q, false, ctx);
		}
		yl = al - l;
		yr = ar - r;
	}
	/// PAD VERB after its 224: the middle through the Juno's chorus (mode I, its
	/// LFO slowed to 0.08 .. 0.55 Hz), the copies added to each side.
	void padPost(const float* kn, float& yl, float& yr) {
		padChorus.speed = 0.15f + 0.85f * clampf(kn[2], 0.f, 1.f);
		float m = 0.5f * (yl + yr), cl = m, cr = m;
		padChorus.process(m, cl, cr);
		float d = 1.6f * clampf(kn[1], 0.f, 1.f);
		yl += d * (cl - m);
		yr += d * (cr - m);
	}
	/// LO-FI after its 224: the CRUSH (BITS, RATE up to a fifth of its travel,
	/// DRIVE, its tone at HI CUT), then HI CUT once more (a narrower band).
	void lofiPost(const float* kn, float& yl, float& yr) {
		if (kn[4] != lofiKnob) {
			lofiKnob = kn[4];
			lofiCut = fxKnobMap(kReverbKnobs[RV_LOFI][4], kn[4]);
			lofiTone = std::log(lofiCut / 1000.f) / std::log(20.f);
		}
		const float hc = lofiCut;
		if (hc != lofiHz[1]) {
			lofiHz[1] = hc;
			lofiLp[0].set(hc, sr);
			lofiLp[1].set(hc, sr);
		}
		const float q[4] = {clampf(kn[1], 0.f, 1.f), 0.2f * clampf(kn[2], 0.f, 1.f), clampf(kn[5], 0.f, 1.f),
		                    lofiTone};
		crush.process(yl, yr, q, false);
		yl = lofiLp[0].process(yl);
		yr = lofiLp[1].process(yr);
	}
	// (2026-11-13, r1) The TAIL of the engine left: the 224 has a second
	// instance, so the one left keeps ringing on its own (`old`) while the new
	// engine starts on the other (`cur`); SPRING's lines ring on as they are.
	// Both made here, never on the audio thread; swapped by pointer.
	lex224::Engine engB;
	lex224::Engine* cur = &eng;
	lex224::Engine* old = &engB;
	struct Tail {
		int engine = RV_OFF;  // RV_OFF = none
		float gain = 0.f, rate = 0.f, level = 1.f;
		lex224::Params p;
		float knob[kEngineKnobs] = {};
	} tail;
	float runKnob[kEngineKnobs] = {};  // the settings of the engine that sounded last sample
	// (2026-11-17, SONS3) CONV: made here with its first response (16 MB).
	std::unique_ptr<sons3::ConvReverb> conv;
	float convKnob(const float* kn, int k) const { return k < kEngineKnobs ? kn[k] : 0.f; }
	float freezeFed = 0.f;  // (FIX2) seconds of sound FREEZE has taken since it was emptied
	void runConv(const float* kn, float l, float r, float& yl, float& yr) {
		float k[sons3::kConvKnobs];
		for (int i = 0; i < sons3::kConvKnobs; i++)
			k[i] = convKnob(kn, i);  // LOW CUT: none (Core's MASTER+ RV LOCUT is before)
		conv->process(l, r, k, yl, yr);
		yl = fbguard::softCeiling(yl);  // (FIX2) its crests at the top: never over 10 V
		yr = fbguard::softCeiling(yr);
	}

	Reverb() {
		vp.mix = 1.f;
		rp.mix = 1.f;
		shifter.alloc(192000.f);  // the longest window it will need (0.05 s at 192 kHz)
		for (auto& s : springs)
			s = std::make_unique<re201::SpringLine>();
		conv = std::make_unique<sons3::ConvReverb>(sons3::kCoreCap);  // (SONS3)
		easel = std::make_unique<housefx::Spring>();     // (lot2012 reverbes)
		gramp = std::make_unique<insv2::Grampian>();
		padChorus.setMode(1);
		setSampleRate(48000.f);
	}
	~Reverb() { delete rainReady.load(std::memory_order_acquire); }  // (lot2012 effets2)
	Reverb(const Reverb&) = delete;
	Reverb& operator=(const Reverb&) = delete;
	/// (No allocation: the audio thread calls it when the rate changes.)
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		eng.setSampleRate(sr);
		engB.setSampleRate(sr);  // (2026-11-13, r1)
		conv->setSampleRate(sr);  // (SONS3) the first time only it allocates (in the constructor)
		a4.setSampleRate(sr);  // (SONS4) nothing allocated
		tail.engine = RV_OFF;
		awake = false;
		quiet = 1e9f;
		shifter.window = 0.05f * sr;
		filtHz[0] = filtHz[1] = filtHz[2] = -1.f;
		for (int i = 0; i < 3; i++)
			springs[i]->configure(re201::kSpringTime[i], sr, 0x1234567u + 0x1111111u * i);
		easel->setSampleRate(sr);  // (lot2012 reverbes) nothing allocated
		easel->reset();
		gramp->setSampleRate(sr);
		padChorus.setSampleRate(sr);
		crush.setSampleRate(sr);
		lofiHz[0] = lofiHz[1] = -1.f;
		rainSr.store(sr, std::memory_order_relaxed);  // (lot2012 effets2) its lines: the UI thread's
		if (station.audio)  // (lot 2412) nothing allocated
			station.audio->setSampleRate(sr);
		if (erbe.audio)
			erbe.audio->setSampleRate(sr);
		if (hole.audio)
			hole.audio->setSampleRate(sr);
		if (nonlin.audio)
			nonlin.audio->setSampleRate(sr);
		if (room250.audio)
			room250.audio->setSampleRate(sr);
	}
	void set(const ReverbSet& s) {
		programAsked = static_cast<int>(std::lround(clampf(s.program, 0.f, lex224::PROGRAMS - 1.f)));
		// (2026-11-20, perf) set() comes at every sample: the 224's laws (exp2,
		// lround: MinGW's x87) worked out again only when a setting moved.
		if (!netSet_ || s.decay != netIn_[0] || s.bass != netIn_[1] || s.predelay != netIn_[2] || s.tone != netIn_[3]
		    || s.diffusion != netIn_[4] || s.mod != netIn_[5]) {
			netSet_ = true;
			netIn_[0] = s.decay, netIn_[1] = s.bass, netIn_[2] = s.predelay;
			netIn_[3] = s.tone, netIn_[4] = s.diffusion, netIn_[5] = s.mod;
			netMid_ = reverbSeconds(s.decay);
			netBass_ = netMid_ * (0.5f + 1.5f * clampf(s.bass, 0.f, 1.f));
			netPre_ = static_cast<int>(std::lround(200.f * clampf(s.predelay, 0.f, 1.f)));
			netTreble_ = 1500.f * std::exp2(clampf(s.tone, 0.f, 1.f) * 2.8f);
			netDiff_ = static_cast<int>(std::lround(1.f + 62.f * clampf(s.diffusion, 0.f, 1.f)));
			float m = clampf(s.mod, 0.f, 1.f);
			netEnh_ = m > 0.005f;
			netShift_ = 1 + static_cast<int>(std::lround(15.f * m));
		}
		vp.net.midTime = netMid_;
		vp.net.bassTime = netBass_;
		vp.net.predelayMs = netPre_;
		vp.net.trebleHz = netTreble_;
		vp.net.diffusion = netDiff_;
		vp.net.modeEnhancement = netEnh_;
		vp.net.pitchShift = netShift_;
		vp.net.enhanceRate = 2;
		vp.net.keepTail = true;  // (an2212 moteurs) MOD down to 0: the taps stand still, the tail stays
		// (2026-11-13) The engine, and its settings.
		engineAsked = s.engineIndex();
		for (int k = 0; k < kEngineKnobs; k++)
			knob[k] = s.x[engineAsked][k];
		if (engineAsked == RV_CONV) {  // (SONS3) what makes its response, even asleep
			float k8[sons3::kConvKnobs] = {};
			for (int k = 0; k < kEngineKnobs; k++)
				k8[k] = knob[k];
			conv->publish(k8);
		}
	}
	/// Seconds of silence after which it sleeps: the decay, the pre-delay, a margin.
	/// (an2212 moteurs) The longer of the mids and the bass (BASS at the top: twice the mids).
	float tailSeconds() const { return 1.6f * std::max(vp.net.midTime, vp.net.bassTime) + 1.f; }
	bool asleep() const { return !awake; }
	/// (2026-11-13) True while an engine change dips the return.
	bool switching() const { return engineAsked != engine || engGain < 1.f; }
	/// (2026-11-17) Everything to silence now (SharedFx::flush(), after its fade).
	void flushNow() {
		if (tail.engine != RV_OFF)
			endTail();
		resetEngine(engine);
		quiet = 1e9f;
	}
	/// (2026-11-13, r1) The bus does not run (OFF, a cable, an ORAGE): no tail.
	void rest() {
		if (tail.engine != RV_OFF)
			endTail();
	}
	void process(float l, float r, float& ol, float& orr) {
		if (engineAsked == RV_224 && engine == RV_224 && engGain >= 1.f && tail.engine == RV_OFF) {
			process224(l, r, ol, orr);  // the reverb of before, as it was
			return;
		}
		processEngines(l, r, ol, orr);
	}
	/// (2026-11-13) The engine taken: from silence (no old tail comes back).
	void resetEngine(int e) {
		wait = TailWait();
		plateNow = -1;
		plateDip = 1.f;
		gatedNow = -1;
		gatedDip = 1.f;
		easelSize = -1.f;
		easelDip = 1.f;
		cur->reset();
		program = -1;
		progGain = 0.f;
		shmFb = 0.f;
		if (e == RV_SHIMMER)
			shifter.reset();
		// (2026-11-13, r1) The pieces of `e` only: SPRING's lines and filters
		// may be ringing a tail meanwhile (WASH's are before its 224: idle).
		if (e == RV_SPRING) {
			for (auto& s : springs)
				s->clear();
			for (int c = 0; c < 2; c++) {
				springHp[c].lp.z = 0.f;
				springLp[c].z = 0.f;
			}
		}
		if (e == RV_CONV)
			conv->reset();  // (SONS3)
		if (e == RV_FREEZE)
			freezeFed = 0.f;  // (FIX2)
		if (e == RV_GATED)
			a4.resetGate();  // (SONS4)
		if (e == RV_REVERSE)
			a4.resetWindows();  // (SONS4)
		if (e == RV_WASH)
			for (auto& side : washHp)
				for (OnePoleHp& f : side)
					f.lp.z = 0.f;
		if (e == RV_EASEL)  // (lot2012 reverbes)
			easel->reset();
		if (e == RV_GRAMPIAN)
			gramp->reset();
		if (e == RV_PADVERB)
			padChorus.reset();
		if (e == RV_RAIN && rain)  // (lot2012 effets2)
			rain->reset();
		if (e == RV_STATION && station.audio)  // (lot 2412)
			station.audio->reset();
		if (e == RV_ERBE && erbe.audio)
			erbe.audio->reset();
		if (e == RV_HOLE && hole.audio)
			hole.audio->reset();
		if (e == RV_NONLIN && nonlin.audio)  // (lot 2512b)
			nonlin.audio->reset();
		if (e == RV_ROOM250 && room250.audio)
			room250.audio->reset();
		if (e == RV_LOFI) {
			crush.reset();
			for (int c = 0; c < 2; c++) {
				lofiHp[c][0].lp.z = lofiHp[c][1].lp.z = 0.f;
				lofiLp[c].z = 0.f;
			}
		}
		awake = false;
		quiet = 1e9f;
	}
	/// (2026-11-13, r1) The engine that sounds becomes the tail (if it rings).
	void beginTail() {
		bool rings = awake && engGain > 0.f;
		if (!rings)
			return;
		tail.engine = engine;
		tail.gain = engGain;
		tail.rate = 1.f / kReverbTailSeconds;
		tail.level = engine == RV_224 ? progGain : kReverbTrim[engine] * (engine == RV_WASH ? washComp : engine == RV_PLATE ? plateComp : 1.f);
		tail.p = engine == RV_224 ? vp : rp;
		if (engine == RV_224 && program >= 0)
			tail.p.net.program = program;
		for (int k = 0; k < kEngineKnobs; k++)
			tail.knob[k] = runKnob[k];
		if (!ownLines(engine))  // (lot2012 reverbes) EASEL SP, GRAMPIAN: their own lines too (effets2: RAINMAKR)
			std::swap(cur, old);  // the tail keeps its 224, the new engine takes the other
	}
	void endTail() {
		if (!ownLines(tail.engine) && tail.engine != RV_OFF)
			old->reset();  // ready for the next change (from silence)
		tail.engine = RV_OFF;
		tail.gain = 0.f;
	}
	/// (2026-11-13, r1) One sample of the tail, added to (ol, orr).
	void runTail(float dt, float& ol, float& orr) {
		if (tail.engine == RV_OFF)
			return;
		float yl = 0.f, yr = 0.f;
		if (tail.engine == RV_CONV)
			runConv(tail.knob, 0.f, 0.f, yl, yr);  // (SONS3) its tail rings on, nothing more in
		else if (tail.engine == RV_SPRING) {
			float s0 = springs[0]->step(0.f), s1 = springs[1]->step(0.f), s2 = springs[2]->step(0.f);
			float w = clampf(tail.knob[2], 0.f, 1.f);
			float mid = 0.5f * (s0 + s2);
			float a = mid + w * (s0 - mid) + 0.5f * s1, b = mid + w * (s2 - mid) + 0.5f * s1;
			yl = 1.5f * springHp[0].process(springLp[0].process(a));
			yr = 1.5f * springHp[1].process(springLp[1].process(b));
		}
		else if (tail.engine == RV_EASEL || tail.engine == RV_GRAMPIAN)
			runSpringsOf(tail.engine, tail.knob, 0.f, 0.f, yl, yr);  // (lot2012 reverbes)
		else if (tail.engine == RV_RAIN)
			runRain(tail.knob, 0.f, 0.f, yl, yr);  // (lot2012 effets2)
		else if (isLot2412(tail.engine))
			runLot2412(tail.engine, tail.knob, 0.f, 0.f, yl, yr);
		else {
			lex224::Inputs i;
			lex224::Outputs o;
			old->process(tail.p, i, o);
			yl = 0.5f * (o.out[0] + o.out[1]);
			yr = 0.5f * (o.out[2] + o.out[3]);
			if (tail.engine == RV_REVERSE)
				a4.reverseApply(tail.knob, yl, yr);  // (SONS4) its tail still backwards
			else if (tail.engine == RV_PADVERB)
				padPost(tail.knob, yl, yr);  // (lot2012 reverbes) its pieces: the new engine is another
			else if (tail.engine == RV_LOFI)
				lofiPost(tail.knob, yl, yr);
		}
		float g = tail.gain * tail.level;
		if (std::isfinite(yl) && std::isfinite(yr)) {
			ol += yl * g;
			orr += yr * g;
		}
		tail.gain -= dt * tail.rate;
		if (tail.gain <= 0.f)
			endTail();
	}
	/// Seconds of silence after which an engine of the recipes sleeps.
	float recipeTail() const {
		if (engine == RV_FREEZE && knob[0] > 0.5f)
			return 1e9f;  // held: it rings as long as it is held
		if (springLike(engine))
			return 4.f;
		if (engine == RV_RAIN)  // (lot2012 effets2) as Send B's RAIN
			return knob[2] > 0.8f ? 1e9f : 20.f;
		if (engine == RV_HOLE) {
			const float t = quiet < 1.f ? 2.f : ins25::Hole::tailSeconds(holeSet(knob));
			return t > 0.f ? t + 2.f * knob[2] : 1e9f;
		}
		if (engine == RV_NONLIN)  // (lot 2512b)
			return tailKept([this] { return ins27::NonLin::tailSeconds(nonlinSet(knob)); });
		if (engine == RV_ROOM250)
			return quiet < 1.f ? 2.f : 1.6f * tailKept([this] { return ins27::Room250::tailSeconds(room250Set(knob)); });
		if (engine == RV_STATION || engine == RV_ERBE) {  // (lot 2412) 0: it never ends
			if (quiet < 1.f)
				return 2.f;  // (their laws are not worked out while it plays)
			const float t = tailKept([this] {
				return engine == RV_ERBE ? ins24::Erbe::tailSeconds(erbeSet(knob)) + 0.5f : ins24::Station::tailSeconds(stationSet(knob));
			});
			return (engine == RV_ERBE ? t > 0.5f : t > 0.f) ? 1.6f * t : 1e9f;
		}
		if (engine == RV_CONV)
			return conv->tailSeconds();  // (SONS3)
		if (engine == RV_REVERSE)
			return a4.reverseTail(knob);  // (SONS4)
		return (engine == RV_SHIMMER ? 3.2f : 1.6f) * std::max(rp.net.midTime, rp.net.bassTime) + 1.f;  // (an2212 moteurs) the bass too
	}
	void processEngines(float l, float r, float& ol, float& orr) {
		float dt = 1.f / sr;
		// (2026-11-13, r1) A change: the engine left rings on as a tail (fading
		// over kReverbTailSeconds, nothing more sent into it) and the new one
		// starts at once, from silence. A tail still there goes first (30 ms).
		if (engineAsked != engine) {
			if (tail.engine != RV_OFF)
				tail.rate = std::max(tail.rate, 1.f / kTailCutSeconds);
			else {
				beginTail();
				engine = engineAsked;
				resetEngine(engine);
				engGain = 0.f;
			}
		}
		else if (engGain < 1.f)
			engGain = std::min(1.f, engGain + dt / kEngineInSeconds);
		processNow(dt, l, r, ol, orr);
		runTail(dt, ol, orr);
	}
	/// The engine that sounds, one sample.
	void processNow(float dt, float l, float r, float& ol, float& orr) {
		for (int k = 0; k < kEngineKnobs; k++) {
			if (engineAsked == engine)
				runKnob[k] = knob[k];
			else
				knob[k] = runKnob[k];  // its last 30 ms before a tail goes: its own settings
		}
		if (engine == RV_224) {
			process224(l, r, ol, orr);
			ol *= engGain;
			orr *= engGain;
			return;
		}
		bool in = std::fabs(l) > 1e-6f || std::fabs(r) > 1e-6f;
		if (in) {
			quiet = 0.f;
			awake = true;
		}
		else
			quiet += dt;
		if (!awake) {
			ol = orr = 0.f;
			return;
		}
		if (wait.over(quiet, recipeTail() + 0.2f)) {
			resetEngine(engine);
			ol = orr = 0.f;
			return;
		}
		const FxKnob* kk = kReverbKnobs[engine];
		float yl = 0.f, yr = 0.f;
		auto run224 = [&](float il, float ir) {
			lex224::Inputs i;
			i.left = il;
			i.right = ir;
			lex224::Outputs o;
			cur->process(rp, i, o);
			yl = 0.5f * (o.out[0] + o.out[1]);
			yr = 0.5f * (o.out[2] + o.out[3]);
		};
		auto modOf = [&](float m) {
			m = clampf(m, 0.f, 1.f);
			rp.net.modeEnhancement = m > 0.005f;
			rp.net.pitchShift = 1 + static_cast<int>(std::lround(15.f * m));
			rp.net.enhanceRate = 2;
			rp.net.keepTail = true;  // (an2212 moteurs)
		};
		switch (engine) {
			case RV_ROOM: {
				rp.net.program = lex224::ROOM_A;
				rp.net.midTime = rp.net.bassTime = mapped(0);
				rp.net.trebleHz = mapped(1);
				rp.net.predelayMs = static_cast<int>(std::lround(kk[2].hi * clampf(knob[2], 0.f, 1.f)));
				rp.net.diffusion = static_cast<int>(std::lround(1.f + 62.f * clampf(knob[3], 0.f, 1.f)));
				modOf(knob[4]);
				run224(l, r);
				break;
			}
			case RV_WASH: {
				float hz = mapped(1);
				float il = l, ir = r;
				if (hz != filtHz[0]) {
					filtHz[0] = hz;
					// (2026-11-17, crash test) What the LOW CUT takes, given back:
					// at 1.5 kHz the return fell 20 dB under the other engines.
					washComp = std::pow(std::max(hz, 80.f) / 80.f, 0.5f);
					for (int c = 0; c < 2; c++)
						for (OnePoleHp& f : washHp[c])
							f.set(hz, sr);
				}
				il = washHp[0][1].process(washHp[0][0].process(il));
				ir = washHp[1][1].process(washHp[1][0].process(ir));
				rp.net.program = lex224::SMALL_HALL_A;
				rp.net.midTime = rp.net.bassTime = mapped(0);
				rp.net.trebleHz = mapped(2);
				rp.net.predelayMs = static_cast<int>(std::lround(kk[3].hi * clampf(knob[3], 0.f, 1.f)));
				rp.net.diffusion = 63;
				modOf(knob[4]);
				run224(il, ir);
				yl *= washComp;
				yr *= washComp;
				break;
			}
			case RV_SHIMMER: {
				int iv = static_cast<int>(std::lround(clampf(knob[1], 0.f, 3.f)));
				float mono = 0.5f * (l + r);
				float shifted = shifter.process(mono + 0.6f * fbguard::shimmerAmount(clampf(knob[2], 0.f, 1.f)) * shmFb, kShimmerRatio[iv]);  // (v10) FbGuard
				rp.net.program = lex224::VOCAL_PLATE;
				rp.net.midTime = rp.net.bassTime = mapped(0);
				rp.net.trebleHz = mapped(3);
				rp.net.predelayMs = static_cast<int>(std::lround(kk[4].hi * clampf(knob[4], 0.f, 1.f)));
				rp.net.diffusion = 63;
				modOf(knob[5]);
				run224(0.5f * mono + shifted, 0.5f * mono + shifted);
				shmFb = clampf(0.5f * (yl + yr), -8.f, 8.f);
				break;
			}
			case RV_FREEZE: {
				// (FIX2, re-analysis: HOLD set before playing froze the silence) HOLD
				// closes the input once a tenth of a second of sound has come in.
				if (std::fabs(l) + std::fabs(r) > 1e-3f && freezeFed < 0.1f)
					freezeFed += dt;
				bool held = knob[0] > 0.5f && freezeFed >= 0.1f;
				rp.net.program = lex224::SMALL_HALL_B;
				rp.net.midTime = rp.net.bassTime = held ? 70.f : mapped(1);
				rp.net.trebleHz = mapped(2);
				rp.net.predelayMs = static_cast<int>(std::lround(kk[3].hi * clampf(knob[3], 0.f, 1.f)));
				rp.net.diffusion = 63;
				modOf(0.f);
				if (held)
					quiet = 0.f;  // never asleep while held
				run224(held ? 0.f : l, held ? 0.f : r);
				break;
			}
			case RV_SPRING: {
				float mono = 0.5f * (l + r);
				float x = mono * 0.4f * std::max(clampf(knob[1], 0.f, 1.f), 0.1f);  // (FIX2) DRIVE 0 was silence
				float s0 = springs[0]->step(x), s1 = springs[1]->step(x), s2 = springs[2]->step(x);
				float tone = mapped(0), cut = mapped(3);
				float w = clampf(knob[2], 0.f, 1.f);
				float mid = 0.5f * (s0 + s2);
				float a = mid + w * (s0 - mid) + 0.5f * s1, b = mid + w * (s2 - mid) + 0.5f * s1;
				if (tone != filtHz[1] || cut != filtHz[2]) {
					filtHz[1] = tone;
					filtHz[2] = cut;
					for (int c = 0; c < 2; c++) {
						springLp[c].set(tone, sr);
						springHp[c].set(cut, sr);
					}
				}
				yl = 1.5f * springHp[0].process(springLp[0].process(a));
				yr = 1.5f * springHp[1].process(springLp[1].process(b));
				break;
			}
			case RV_CONV: runConv(knob, l, r, yl, yr); break;  // (SONS3)
			case RV_GATED: {  // (SONS4)
				// another TYPE: 30 ms out, changed, 30 ms in, as PLATE (the 224 was emptied at once: a click)
				const int gtAsked = sons4::pos(knob[sons4::GK4_TYPE], sons4::kGatedTypes);
				if (gatedNow < 0)
					gatedNow = gtAsked;
				if (gtAsked != gatedNow) {
					gatedDip -= dt / 0.03f;
					if (gatedDip <= 0.f) {
						gatedDip = 0.f;
						gatedNow = gtAsked;
					}
				}
				else if (gatedDip < 1.f)
					gatedDip = std::min(1.f, gatedDip + dt / 0.03f);
				a4.gated224(rp, knob, gatedNow);
				run224(l, r);
				a4.gatedApply(knob, gatedNow, l, r, yl, yr);
				yl *= gatedDip;
				yr *= gatedDip;
				break;
			}
			case RV_REVERSE:  // (SONS4)
				a4.reverse224(rp, knob);
				run224(l, r);
				a4.reverseApply(knob, yl, yr);
				break;
			case RV_PLATE: {  // (2026-11-20, volume2) a plate of the 224
				static const int kPlateProgram[3] = {lex224::VOCAL_PLATE, lex224::PERCUSSION_PLATE, lex224::CONSTANT_PLATE};
				// (an2212 moteurs) another plate: 30 ms out, changed, 30 ms in (the 224 was emptied at once: a click)
				const int plAsked = static_cast<int>(std::lround(clampf(knob[0], 0.f, 2.f)));
				if (plateNow < 0)
					plateNow = plAsked;
				if (plAsked != plateNow) {
					plateDip -= dt / 0.03f;
					if (plateDip <= 0.f) {
						plateDip = 0.f;
						plateNow = plAsked;
					}
				}
				else if (plateDip < 1.f)
					plateDip = std::min(1.f, plateDip + dt / 0.03f);
				rp.net.program = kPlateProgram[plateNow];
				rp.net.midTime = mapped(1);
				rp.net.bassTime = rp.net.midTime * (0.5f + 1.5f * clampf(knob[4], 0.f, 1.f));
				rp.net.trebleHz = mapped(2);
				rp.net.predelayMs = static_cast<int>(std::lround(kk[3].hi * clampf(knob[3], 0.f, 1.f)));
				rp.net.diffusion = static_cast<int>(std::lround(1.f + 62.f * clampf(knob[5], 0.f, 1.f)));
				modOf(knob[6]);
				run224(l, r);
				if (knob[1] != plateFor[0] || knob[4] != plateFor[1]) {  // (v10)
					bool first = plateFor[0] < 0.f;
					plateFor[0] = knob[1];
					plateFor[1] = knob[4];
					plateTo = plateCompOf(knob[1], knob[4]);
					if (first)
						plateComp = plateTo;
				}
				if (plateComp != plateTo) {  // gliding over 20 ms: a knob turned does not step
					plateComp += (plateTo - plateComp) * std::min(1.f, dt / 0.02f);
					if (std::fabs(plateTo - plateComp) < 1e-5f)
						plateComp = plateTo;
				}
				yl *= plateComp * plateDip;
				yr *= plateComp * plateDip;
				break;
			}
			// (lot2012 reverbes) the new engines
			case RV_EASEL:
			case RV_GRAMPIAN: runSpringsOf(engine, knob, l, r, yl, yr); break;
			case RV_RAIN: runRain(knob, l, r, yl, yr); break;  // (lot2012 effets2)
			case RV_STATION:
			case RV_ERBE:
			case RV_NONLIN:
			case RV_ROOM250:
			case RV_HOLE: runLot2412(engine, knob, l, r, yl, yr); break;  // (lot 2412)
			case RV_DARKHALL:
				rp.net.program = lex224::LARGE_HALL_B;
				rp.net.midTime = mapped(0);
				rp.net.bassTime = rp.net.midTime * (0.5f + 1.5f * clampf(knob[2], 0.f, 1.f));
				rp.net.trebleHz = mapped(1);
				rp.net.predelayMs = static_cast<int>(std::lround(kk[3].hi * clampf(knob[3], 0.f, 1.f)));
				rp.net.diffusion = static_cast<int>(std::lround(1.f + 62.f * clampf(knob[4], 0.f, 1.f)));
				modOf(knob[5]);
				run224(l, r);
				break;
			case RV_CHAMBER:
				rp.net.program = lex224::CHAMBER;
				rp.net.midTime = mapped(0);
				rp.net.bassTime = rp.net.midTime * (0.5f + 1.5f * clampf(knob[3], 0.f, 1.f));
				rp.net.trebleHz = mapped(1);
				rp.net.predelayMs = static_cast<int>(std::lround(kk[2].hi * clampf(knob[2], 0.f, 1.f)));
				rp.net.diffusion = 63;
				modOf(knob[4]);
				run224(l, r);
				break;
			case RV_PADVERB:
				rp.net.program = lex224::LARGE_HALL_B;
				rp.net.midTime = rp.net.bassTime = mapped(0);
				rp.net.trebleHz = mapped(3);
				rp.net.predelayMs = static_cast<int>(std::lround(kk[4].hi * clampf(knob[4], 0.f, 1.f)));
				rp.net.diffusion = 63;
				modOf(knob[5]);
				run224(l, r);
				padPost(knob, yl, yr);
				break;
			case RV_LOFI: {
				float lc = mapped(3);
				if (lc != lofiHz[0]) {
					lofiHz[0] = lc;
					for (int c = 0; c < 2; c++)
						for (OnePoleHp& f : lofiHp[c])
							f.set(lc, sr);
				}
				float il = lofiHp[0][1].process(lofiHp[0][0].process(l));
				float ir = lofiHp[1][1].process(lofiHp[1][0].process(r));
				rp.net.program = lex224::SMALL_HALL_B;
				rp.net.midTime = rp.net.bassTime = mapped(0);
				rp.net.trebleHz = mapped(4);
				rp.net.predelayMs = 10;
				rp.net.diffusion = 63;
				modOf(0.2f);
				run224(il, ir);
				lofiPost(knob, yl, yr);
				break;
			}
			default: break;
		}
		if (!std::isfinite(yl) || !std::isfinite(yr)) {
			resetEngine(engine);
			yl = yr = 0.f;
		}
		ol = yl * engGain * kReverbTrim[engine];  // (2026-11-13, r1) the trim
		orr = yr * engGain * kReverbTrim[engine];
	}
	void process224(float l, float r, float& ol, float& orr) {
		bool in = std::fabs(l) > 1e-6f || std::fabs(r) > 1e-6f;
		if (in) {
			quiet = 0.f;
			awake = true;
		}
		else
			quiet += 1.f / sr;
		if (!awake) {
			ol = orr = 0.f;
			return;
		}
		if (wait.over(quiet, tailSeconds() + 0.2f)) {
			awake = false;
			cur->reset();
			ol = orr = 0.f;
			return;
		}
		float dt = 1.f / sr;
		if (programAsked != program) {
			progGain -= dt / 0.03f;
			if (progGain <= 0.f || program < 0) {
				progGain = 0.f;
				program = programAsked;
				vp.net.program = program;
			}
		}
		else if (progGain < 1.f)
			progGain = std::min(1.f, progGain + dt / 0.03f);
		lex224::Inputs i;
		i.left = l;
		i.right = r;
		lex224::Outputs o;
		cur->process(vp, i, o);  // (2026-11-13, r1) `eng` until a change of engine
		ol = 0.5f * (o.out[0] + o.out[1]) * progGain;
		orr = 0.5f * (o.out[2] + o.out[3]) * progGain;
	}
};

// --- the echo -----------------------------------------------------------------------------

/// (2026-11-12) The low cut on what goes into the reverb (Core's MASTER+ RV
/// LOCUT): two one-pole high-passes a side (12 dB an octave). The 224's lows
/// ring longer than its mids (3.9 s under 160 Hz against 2.8 s at 1 kHz,
/// measured): cut before it, the tail stays out of the kick and the bass.
/// 0 Hz = off: the send as it is, sample for sample.
struct ReverbLowCut {
	OnePoleHp f[2][2];
	float hzFor = -1.f, srFor = 0.f;
	void process(float hz, float sr, float& l, float& r) {
		if (!(hz > 0.f)) {
			if (hzFor != 0.f) {
				for (auto& side : f)
					for (OnePoleHp& x : side)
						x.lp.z = 0.f;
				hzFor = 0.f;
			}
			return;
		}
		if (hz != hzFor || sr != srFor) {
			for (auto& side : f)
				for (OnePoleHp& x : side)
					x.set(hz, sr);
			hzFor = hz;
			srFor = sr;
		}
		l = f[0][1].process(f[0][0].process(l));
		r = f[1][1].process(f[1][0].process(r));
	}
};

struct Echo {
	static constexpr float kMaxSeconds = 4.5f;
	std::vector<float> buf[2];
	int size = 0, w = 0;
	float sr = 48000.f;
	float delayNow = -1.f;   // samples, gliding
	float glide = 0.f;
	float wowPh = 0.f, flutPh = 0.f, drift = 0.f;
	uint32_t rng = 0x1234567u;
	OnePoleHp hp[2];
	OnePoleLp lp[2], lp2[2];
	float lowFor = -1.f, highFor = -1.f, modeFor = -1.f;
	float quiet = 1e9f;
	TailWait wait, engWait;  // (an2212 moteurs)
	float wowNow = -1.f;     // (an2212 moteurs) WOW as it plays, gliding (it moved the tape by itself: a click)
	bool awake = false;
	// (2026-11-13) The engines of Send B. MEMORY MAN and DM-2 made here; the
	// SPACE ECHO and the MIMEOPHON on the UI thread when first wanted
	// (serviceUi()), handed over through the atomics, kept.
	int engineAsked = EC_ECHO, engine = EC_ECHO;
	float engGain = 1.f;
	float knob[kEngineKnobs] = {};
	std::unique_ptr<memoryman::Engine> memory;
	std::unique_ptr<dm2::Engine> dm2e;
	re201::Engine* space = nullptr;  // the audio thread's
	mimeo::Engine* mim = nullptr;
	std::atomic<re201::Engine*> spaceReady{nullptr};
	std::atomic<mimeo::Engine*> mimReady{nullptr};
	std::atomic<bool> spaceWanted{false}, mimWanted{false};
	std::atomic<float> srShared{48000.f};
	mimeo::Frame frame;
	float clkPhase = 0.f, clkHigh = 0.f;  // SYNC: Core's tempo as a clock
	float engQuiet = 1e9f;
	bool engAwake = false;
	// (2026-11-13, r1) The TAIL of the engine left (each engine of Send B is its
	// own object: the one left rings on, nothing more sent into it, with its
	// own SYNC clock), the engine chosen waiting for its memory, and the big
	// memories given back (S3): the audio thread lets go of one it no longer
	// uses (state 1), the UI thread deletes it then (or keeps it, chosen again).
	int tailEngine = EC_OFF;
	float tailGain = 0.f, tailRate = 0.f;
	float tClkPhase = 0.f, tClkHigh = 0.f;
	bool needReset = false, memWait = false;
	float spaceIdle = 0.f, mimIdle = 0.f;
	std::atomic<int> spaceState{0}, mimState{0};
	// (2026-11-13, r1) RAINMAKER, made on the UI thread as the MIMEOPHON.
	RainBox* rain = nullptr;
	std::atomic<RainBox*> rainReady{nullptr};
	std::atomic<bool> rainWanted{false};
	std::atomic<int> rainState{0};
	float rainIdle = 0.f;

	Echo() {
		memory = std::make_unique<memoryman::Engine>();
		dm2e = std::make_unique<dm2::Engine>();
		frame.mix = 1.f;  // wet only
		frame.inRConnected = true;
		setSampleRate(48000.f);
	}
	~Echo() {
		delete spaceReady.load(std::memory_order_acquire);
		delete mimReady.load(std::memory_order_acquire);
		delete rainReady.load(std::memory_order_acquire);
	}
	Echo(const Echo&) = delete;
	Echo& operator=(const Echo&) = delete;
	/// Allocates: never on the audio thread.
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		size = static_cast<int>(kMaxSeconds * sr) + 8;
		for (auto& b : buf)
			b.assign(static_cast<size_t>(size), 0.f);
		w = 0;
		delayNow = -1.f;
		glide = 1.f - std::exp(-1.f / (0.25f * sr));
		lowFor = highFor = modeFor = -1.f;
		awake = false;
		quiet = 1e9f;
		// (2026-11-13)
		memory->setSampleRate(sr);
		dm2e->setSampleRate(sr);
		srShared.store(sr, std::memory_order_relaxed);
		if (re201::Engine* e = spaceReady.load(std::memory_order_acquire))
			e->setSampleRate(sr);
		if (mimeo::Engine* e = mimReady.load(std::memory_order_acquire))
			e->setSampleRate(sr);
		if (RainBox* e = rainReady.load(std::memory_order_acquire))
			e->setSampleRate(sr);
		engAwake = false;
		engQuiet = 1e9f;
		tailEngine = EC_OFF;  // (2026-11-13, r1)
	}
	/// (2026-11-13) UI thread, each frame: makes the SPACE ECHO's tape and the
	/// MIMEOPHON's memory when they are wanted (`s` the settings shown: the
	/// engine chosen) and not there yet. (r1) And deletes one the audio thread
	/// let go of (state 1), unless it is wanted again meanwhile.
	void serviceUi(const EchoSet* s = nullptr) {
		int want = s && s->on > 0.5f ? s->engineIndex() : EC_OFF;
		giveBack(spaceReady, spaceState, spaceWanted, want == EC_SPACE);
		giveBack(mimReady, mimState, mimWanted, want == EC_MIMEO);
		giveBack(rainReady, rainState, rainWanted, want == EC_RAIN);
		if (!rainReady.load(std::memory_order_acquire) && rainState.load(std::memory_order_acquire) == 0
		    && (want == EC_RAIN || rainWanted.load(std::memory_order_relaxed))) {
			RainBox* e = new RainBox;
			e->setSampleRate(srShared.load(std::memory_order_relaxed));
			rainReady.store(e, std::memory_order_release);
		}
		if (!spaceReady.load(std::memory_order_acquire) && spaceState.load(std::memory_order_acquire) == 0
		    && (want == EC_SPACE || spaceWanted.load(std::memory_order_relaxed))) {
			re201::Engine* e = new re201::Engine;
			e->setSampleRate(srShared.load(std::memory_order_relaxed));
			spaceReady.store(e, std::memory_order_release);
		}
		if (!mimReady.load(std::memory_order_acquire) && mimState.load(std::memory_order_acquire) == 0
		    && (want == EC_MIMEO || mimWanted.load(std::memory_order_relaxed))) {
			mimeo::Engine* e = new mimeo::Engine;
			e->setSampleRate(srShared.load(std::memory_order_relaxed));
			mimReady.store(e, std::memory_order_release);
		}
	}
	/// (2026-11-13, r1) UI thread: a memory the audio thread let go of (state 1)
	/// is deleted, or kept when wanted again (the audio thread takes it back).
	template <class T>
	static void giveBack(std::atomic<T*>& ready, std::atomic<int>& state, std::atomic<bool>& wanted, bool shown) {
		if (state.load(std::memory_order_acquire) != 1)
			return;
		if (!shown && !wanted.load(std::memory_order_relaxed))
			delete ready.exchange(nullptr, std::memory_order_acq_rel);
		state.store(0, std::memory_order_release);
	}
	/// True when engine `e` can sound now (its memory made).
	bool ready(int e) {
		if (e == EC_SPACE) {
			if (!space && spaceState.load(std::memory_order_acquire) == 0)
				space = spaceReady.load(std::memory_order_acquire);
			if (!space)
				spaceWanted.store(true, std::memory_order_relaxed);
			return space != nullptr;
		}
		if (e == EC_MIMEO) {
			if (!mim && mimState.load(std::memory_order_acquire) == 0)
				mim = mimReady.load(std::memory_order_acquire);
			if (!mim)
				mimWanted.store(true, std::memory_order_relaxed);
			return mim != nullptr;
		}
		if (e == EC_RAIN) {
			if (!rain && rainState.load(std::memory_order_acquire) == 0)
				rain = rainReady.load(std::memory_order_acquire);
			if (!rain)
				rainWanted.store(true, std::memory_order_relaxed);
			return rain != nullptr;
		}
		return true;
	}
	/// True while the engine chosen waits for its memory (the display says so).
	bool waiting() const { return memWait; }
	/// (2026-11-13, r1) Audio thread: a big memory neither chosen, nor asked,
	/// nor ringing a tail for kMemoryKeepSeconds is let go of (the UI thread
	/// deletes it at its next frame).
	void account(float dt) {
		bool spaceUsed = engine == EC_SPACE || engineAsked == EC_SPACE || tailEngine == EC_SPACE;
		if (space && !spaceUsed) {
			spaceIdle += dt;
			if (spaceIdle > kMemoryKeepSeconds) {
				space = nullptr;
				spaceWanted.store(false, std::memory_order_relaxed);
				spaceState.store(1, std::memory_order_release);
				spaceIdle = 0.f;
			}
		}
		else
			spaceIdle = 0.f;
		bool mimUsed = engine == EC_MIMEO || engineAsked == EC_MIMEO || tailEngine == EC_MIMEO;
		if (mim && !mimUsed) {
			mimIdle += dt;
			if (mimIdle > kMemoryKeepSeconds) {
				mim = nullptr;
				mimWanted.store(false, std::memory_order_relaxed);
				mimState.store(1, std::memory_order_release);
				mimIdle = 0.f;
			}
		}
		else
			mimIdle = 0.f;
		bool rainUsed = engine == EC_RAIN || engineAsked == EC_RAIN || tailEngine == EC_RAIN;
		if (rain && !rainUsed) {
			rainIdle += dt;
			if (rainIdle > kMemoryKeepSeconds) {
				rain = nullptr;
				rainWanted.store(false, std::memory_order_relaxed);
				rainState.store(1, std::memory_order_release);
				rainIdle = 0.f;
			}
		}
		else
			rainIdle = 0.f;
	}
	/// (2026-11-13, r1) The bus does not run (OFF, a cable, an ORAGE): no
	/// tail; a big memory left is still given back.
	void rest(float dt) {
		tailEngine = EC_OFF;
		account(dt);
	}
	/// (2026-11-17) Everything to silence now (SharedFx::flush(), after its fade).
	void flushNow() {
		tailEngine = EC_OFF;
		if (ready(engine))
			resetEngine(engine);
	}
	void resetEngine(int e) {
		switch (e) {
			case EC_ECHO:
				// Back to the tape echo: its tape from silence (a one-off, the return
				// at zero; nothing allocated).
				for (auto& b : buf)
					std::fill(b.begin(), b.end(), 0.f);
				delayNow = -1.f;
				awake = false;
				quiet = 1e9f;
				break;
			case EC_MEMORY: memory->reset(); break;
			case EC_DM2: dm2e->reset(); break;
			case EC_SPACE:
				if (space)
					space->reset();
				break;
			case EC_MIMEO:
				if (mim)
					mim->reset();
				break;
			case EC_RAIN:
				if (rain)
					rain->reset();
				break;
			default: break;
		}
		clkPhase = 0.f;
		clkHigh = 0.f;
		(e == EC_ECHO ? wait : engWait) = TailWait();  // (an2212 moteurs)
		engAwake = false;
		engQuiet = 1e9f;
	}
	/// Seconds of silence after which an engine sleeps (1e9: never).
	float engineTail() const {
		switch (engine) {
			// (2026-11-17) The feedbacks held under runaway (FbGuard.hpp): every
			// tail dies away; only HOLD keeps one for ever.
			case EC_SPACE: return knob[3] > 0.55f ? 20.f : 12.f;
			case EC_MIMEO: {
				if (knob[5] > 0.5f)
					return 1e9f;
				float d = mim ? std::max(mim->lastDelay[0], mim->lastDelay[1]) : 1.f;
				// (2026-11-17) As many repeats as it takes to fall 60 dB (12 at least).
				float g = mimeo::repeatsGain(fbguard::mimeoRepeats(clampf(knob[2], 0.f, 1.f)));
				float n = g > 0.01f && g < 0.999f ? -3.f / std::log10(g) : 12.f;
				return std::min(std::max(n, 12.f), 400.f) * d + 6.f;
			}
			case EC_MEMORY: return knob[2] > 0.7f ? 45.f : 10.f;
			case EC_DM2: return knob[2] > 0.85f ? 12.f : 8.f;
			case EC_RAIN: return knob[2] > 0.8f || knob[5] > 0.8f ? 1e9f : 20.f;  // its lines hold up to 20 s
			default: return 0.f;
		}
	}
	/// One sample of Send B on the engine chosen in `s`.
	void process(const EchoSet& s, float bpm, float l, float r, float& ol, float& orr) {
		engineAsked = s.engineIndex();
		float dt = 1.f / sr;
		if (engineAsked == EC_ECHO && engine == EC_ECHO && engGain >= 1.f && tailEngine == EC_OFF) {
			processTape(s, bpm, l, r, ol, orr);  // the echo of before, as it was
			if (space || mim || rain)
				account(dt);  // (2026-11-13, r1) a big memory left: given back
			memWait = false;
			return;
		}
		// (2026-11-13, r1) A change: the engine left rings on as a tail (fading
		// over kEchoTailSeconds, nothing more sent into it, its SYNC clock its
		// own) and the new one starts at once, from silence, when its memory is
		// there (silent until then). A tail still there goes first (30 ms).
		if (engineAsked != engine) {
			if (tailEngine != EC_OFF)
				tailRate = std::max(tailRate, 1.f / kTailCutSeconds);
			else {
				bool rings = engGain > 0.f && (engine == EC_ECHO ? awake : engAwake);
				if (rings) {
					tailEngine = engine;
					tailGain = engGain;
					tailRate = 1.f / kEchoTailSeconds;
					tClkPhase = clkPhase;
					tClkHigh = clkHigh;
				}
				engine = engineAsked;
				needReset = true;
				engGain = 0.f;
			}
		}
		else if (engGain < 1.f && !needReset)
			engGain = std::min(1.f, engGain + dt / kEngineInSeconds);
		bool now = ready(engine);
		memWait = !now;  // the engine chosen waits for its memory (silent meanwhile)
		if (needReset && now) {
			resetEngine(engine);
			needReset = false;
		}
		ol = orr = 0.f;
		if (now)
			processNow(s, bpm, dt, l, r, ol, orr);
		// The tail.
		if (tailEngine != EC_OFF) {
			float tl = 0.f, tr = 0.f;
			if (tailEngine == EC_ECHO)
				processTape(s, bpm, 0.f, 0.f, tl, tr);
			else if (ready(tailEngine))
				runEngine(tailEngine, s.x[tailEngine], bpm, dt, 0.f, 0.f, tl, tr, tClkPhase, tClkHigh);
			float g = tailGain * kEchoTrim[tailEngine];
			if (std::isfinite(tl) && std::isfinite(tr)) {
				ol += tl * g;
				orr += tr * g;
			}
			tailGain -= dt * tailRate;
			if (tailGain <= 0.f)
				tailEngine = EC_OFF;  // (its memory is reset when it is chosen again)
		}
		account(dt);
	}
	/// The engine that sounds, one sample (its settings `s.x[engine]`).
	void processNow(const EchoSet& s, float bpm, float dt, float l, float r, float& ol, float& orr) {
		if (engine == EC_ECHO) {
			processTape(s, bpm, l, r, ol, orr);
			ol *= engGain;
			orr *= engGain;
			return;
		}
		for (int k = 0; k < kEngineKnobs; k++)
			knob[k] = s.x[engine][k];
		bool in = std::fabs(l) > 1e-6f || std::fabs(r) > 1e-6f;
		if (in) {
			engQuiet = 0.f;
			engAwake = true;
		}
		else
			engQuiet += dt;
		if (!engAwake || engWait.over(engQuiet, engineTail()) || !ready(engine)) {
			engAwake = false;
			ol = orr = 0.f;
			return;
		}
		float yl = 0.f, yr = 0.f;
		runEngine(engine, knob, bpm, dt, l, r, yl, yr, clkPhase, clkHigh);
		if (!std::isfinite(yl) || !std::isfinite(yr)) {
			resetEngine(engine);
			yl = yr = 0.f;
		}
		ol = yl * engGain * kEchoTrim[engine];  // (2026-11-13, r1) the trim
		orr = yr * engGain * kEchoTrim[engine];
	}
	/// (2026-11-13, r1) One sample of engine `e` (not ECHO) with settings `kn`,
	/// its SYNC clock in (ph, hi): the engine that sounds, or the tail.
	void runEngine(int e, const float* kn, float bpm, float dt, float l, float r, float& yl, float& yr, float& ph, float& hi) {
		// SYNC: a clock on Core's tempo, a 2 ms pulse at each time.
		auto clock = [&](int sync) -> float {
			if (sync <= 0)
				return 0.f;
			float b = bpm > 1.f ? bpm : 120.f;
			float period = kEchoBeats[sync - 1 < kEchoTimes ? sync - 1 : kEchoTimes - 1] * 60.f / b;
			ph += dt / period;
			if (ph >= 1.f) {
				ph -= std::floor(ph);
				hi = 0.002f;
			}
			float v = hi > 0.f ? 5.f : 0.f;
			hi -= dt;
			return v;
		};
		switch (e) {
			case EC_SPACE: {
				re201::Params p;
				int m = static_cast<int>(std::lround(kn[0]));
				p.mode = m < 0 ? 0 : (m >= re201::kModes ? re201::kModes - 1 : m);
				p.rate = clampf(kn[2], 0.f, 1.f);
				{
					// (FIX2) capped by the heads its MODE plays, as the insert's RE-201
					int hm = re201::kModeHeads[p.mode];
					p.intensity = fbguard::spaceIntensity(clampf(kn[3], 0.f, 1.f), (hm & 1) + ((hm >> 1) & 1) + ((hm >> 2) & 1));
				}
				p.bass = clampf(kn[4], 0.f, 1.f);
				p.treble = clampf(kn[5], 0.f, 1.f);
				p.reverb = clampf(kn[6], 0.f, 1.f);
				p.echo = 0.7f;
				p.instrument = 0.5f;
				p.mic1 = p.mic2 = 0.f;
				p.normal = false;
				p.outputLevel = 0;
				p.power = true;
				re201::Inputs i;
				i.instrument = 0.5f * (l + r);
				i.paOn = true;  // a plug in FROM P.A.: the echo alone
				int sync = static_cast<int>(std::lround(kn[1]));
				i.clockOn = sync > 0;
				i.clock = clock(sync);
				re201::Outputs o;
				space->process(p, i, o);
				yl = yr = o.audio;
				break;
			}
			case EC_MIMEO: {
				frame.zone = std::round(clampf(kn[0], 0.f, 7.f));
				frame.rate = clampf(kn[1], 0.f, 1.f);
				frame.repeats = fbguard::mimeoRepeats(clampf(kn[2], 0.f, 1.f));  // (2026-11-17) was up to 0.95: past unity (0.82)
				{
					// (FIX2, re-analysis: the far zones at the top still rang at -36 dBFS
					// 40 s on, -1 dB a repeat ten seconds apart) the last part of REPEATS
					// also bounded by the time: 60 dB down within 45 s (mimeo's gain law
					// inverted: gain = (k / 0.82)^0.85); from half way only.
					double t = std::max(mim->tap[0].cur, mim->tap[1].cur);
					if (frame.repeats > 0.5f && t > 0.5) {
						float capG = std::pow(10.f, -3.f * static_cast<float>(t) / 45.f);
						float capK = 0.82f * std::pow(std::min(capG, 1.f), 1.f / 0.85f);
						frame.repeats = std::min(frame.repeats, std::max(capK, 0.5f));
					}
				}
				frame.color = clampf(kn[3], 0.f, 1.f);
				frame.halo = clampf(kn[4], 0.f, 1.f);
				frame.hold = kn[5] > 0.5f;
				frame.tempo = kn[6] > 0.5f ? clock(9) : 0.f;  // the beat (a quarter)
				frame.inL = l;
				frame.inR = r;
				mim->process(frame, yl, yr);
				break;
			}
			case EC_MEMORY: {
				memoryman::Params p;
				p.delay = clampf(kn[1], 0.f, 1.f);
				p.feedback = fbguard::memoryFeedback(clampf(kn[2], 0.f, 1.f));  // (2026-11-17)
				p.depth = clampf(kn[3], 0.f, 1.f);
				p.vibrato = kn[4] > 0.5f;
				p.level = clampf(kn[5], 0.f, 1.f);
				p.blend = 1.f;  // echo only
				p.engaged = true;
				p.power = true;
				memoryman::Inputs i;
				i.in = l;
				i.inR = r;
				i.rOn = true;
				int sync = static_cast<int>(std::lround(kn[0]));
				i.clockOn = sync > 0;
				i.clock = clock(sync);
				memoryman::Outputs o;
				memory->process(p, i, o);
				// (A trim: at its defaults as loud as ECHO's, measured in tests/test_ultime_socle_fx.cpp.)
				yl = 0.55f * o.echo;
				yr = 0.55f * o.echoR;
				break;
			}
			case EC_DM2: {
				dm2::Params p;
				p.rate = clampf(kn[1], 0.f, 1.f);
				p.intensity = fbguard::dm2Intensity(clampf(kn[2], 0.f, 1.f));  // (2026-11-17)
				p.echo = clampf(kn[3], 0.f, 1.f);
				p.effect = true;
				dm2::Inputs i;
				i.audio[0] = l;
				i.audio[1] = r;
				i.second = true;
				int sync = static_cast<int>(std::lround(kn[0]));
				i.clockOn = sync > 0;
				i.clock = clock(sync);
				dm2::Outputs o;
				dm2e->process(p, i, o);
				// The pedal hands back its direct sound with the echo: the echo alone.
				// (A trim, as MEMORY MAN's.)
				yl = fbguard::softTop(2.5f * (o.audio[0] - cfx::sanitize(l)));
				yr = fbguard::softTop(2.5f * (o.audio[1] - cfx::sanitize(r)));
				break;
			}
			case EC_RAIN:  // (2026-11-13, r1)
				rain->process(kn, bpm, l, r, yl, yr);
				break;
			default: break;
		}
	}

	float read(int c, float d) const {
		// Hermite, d samples back (d >= 2).
		float pos = static_cast<float>(w) - d;
		while (pos < 0.f)
			pos += static_cast<float>(size);
		int i1 = static_cast<int>(pos);
		if (i1 >= size) {  // (v10) w - d + size can round to size exactly in float: one past the end
			i1 -= size;
			pos -= static_cast<float>(size);
		}
		float t = pos - static_cast<float>(i1);
		const float* b = buf[c].data();
		int i0 = i1 - 1 < 0 ? i1 - 1 + size : i1 - 1;
		int i2 = i1 + 1 >= size ? i1 + 1 - size : i1 + 1;
		int i3 = i2 + 1 >= size ? i2 + 1 - size : i2 + 1;
		float y0 = b[i0], y1 = b[i1], y2 = b[i2], y3 = b[i3];
		float c1 = 0.5f * (y2 - y0);
		float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
		float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
		return ((c3 * t + c2) * t + c1) * t + y1;
	}
	float tailFb = -1.f, tailTime = -1.f, tailBpm = -1.f, tailWas = 0.f;  // tailSeconds() for those
	float tailKept(const EchoSet& s, float bpm) {
		if (s.feedback != tailFb || s.time != tailTime || bpm != tailBpm) {
			tailFb = s.feedback;
			tailTime = s.time;
			tailBpm = bpm;
			tailWas = tailSeconds(s, bpm);
		}
		return tailWas;
	}
	float tailSeconds(const EchoSet& s, float bpm) const {
		float fb = fbguard::echoFeedback(clampf(s.feedback, 0.f, 1.1f));  // (2026-11-17) under 1: it dies away
		if (fb >= 0.98f)
			return 1e9f;  // it may run away: never asleep while it does
		// Repeats down to -80 dB.
		float n = fb > 0.01f ? -80.f / (20.f * std::log10(fb)) : 1.f;
		return echoSeconds(s, bpm) * (n + 1.f) + 0.5f;
	}
	/// The echo of before (ECHO), as it was.
	void processTape(const EchoSet& s, float bpm, float l, float r, float& ol, float& orr) {
		bool in = std::fabs(l) > 1e-6f || std::fabs(r) > 1e-6f;
		if (in) {
			quiet = 0.f;
			awake = true;  // (what the tape kept is below -80 dB: no clearing on the audio thread)
		}
		else
			quiet += 1.f / sr;
		if (!awake || wait.over(quiet, tailKept(s, bpm))) {
			awake = false;
			ol = orr = 0.f;
			return;
		}
		int mode = static_cast<int>(std::lround(clampf(s.mode, 0.f, kEchoModes - 1.f)));
		if (s.lowCut != lowFor) {
			lowFor = s.lowCut;
			for (auto& f : hp)
				f.set(lowCutHz(s.lowCut), sr);
		}
		if (s.highCut != highFor || s.mode != modeFor) {
			highFor = s.highCut;
			modeFor = s.mode;
			float hc = highCutHz(s.highCut);
			if (mode == ECHO_BBD)
				hc = std::min(hc, 4500.f);
			for (int c = 0; c < 2; c++) {
				lp[c].set(hc, sr);
				lp2[c].set(mode == ECHO_BBD ? hc : std::min(0.45f * sr, hc * 1.6f), sr);
			}
		}
		// The time: on the tempo, gliding as a tape does.
		float want = clampf(echoSeconds(s, bpm) * sr, 4.f, static_cast<float>(size - 8));
		if (delayNow < 0.f)
			delayNow = want;
		delayNow += glide * (want - delayNow);
		// Wow and flutter.
		float wow = clampf(s.wow, 0.f, 1.f);
		if (wowNow < 0.f)
			wowNow = wow;
		if (wow != wowNow) {  // (an2212 moteurs) over about a tenth of a second
			wowNow += (wow - wowNow) * std::min(1.f, 12.f / sr);
			if (std::fabs(wow - wowNow) < 1e-4f)
				wowNow = wow;
			wow = wowNow;
		}
		float mod = 0.f;
		if (wow > 0.f) {
			wowPh += 0.55f / sr;
			flutPh += 6.3f / sr;
			if (wowPh >= 1.f)
				wowPh -= 1.f;
			if (flutPh >= 1.f)
				flutPh -= 1.f;
			rng = rng * 1664525u + 1013904223u;
			float n = static_cast<float>(rng >> 9) * (1.f / 8388608.f) - 1.f;
			drift += (n - drift) * (2.f / sr);
			mod = wow * (0.0022f * std::sin(6.2831853f * wowPh) + 0.02f * drift
			             + 0.00025f * std::sin(6.2831853f * flutPh)) * sr;
		}
		float dl = clampf(delayNow + mod, 3.f, static_cast<float>(size - 8));
		float dr = clampf(delayNow - 0.7f * mod, 3.f, static_cast<float>(size - 8));
		float yl = read(0, dl), yr = read(1, dr);
		// The loop: filters, saturation, feedback, crossed for the ping-pong.
		float fb = fbguard::echoFeedback(clampf(s.feedback, 0.f, 1.1f));  // (2026-11-17) under 1: it dies away
		// (FIX2, re-analysis: DIGITAL at 110 %, 1 BAR: -25 dBFS 40 s on, 0.3 dB lost a
		// repeat, nothing in its loop saturates) DIGITAL's last part also bounded by the
		// time: the repeats 80 dB down within 40 s (a short echo keeps its long trail).
		if (mode == ECHO_DIGITAL && fb > fbguard::kEchoKnee)
			fb = std::min(fb, std::max(fbguard::kEchoKnee, std::pow(10.f, -4.f * (delayNow / sr) / 40.f)));
		float p = clampf(s.pingPong, 0.f, 1.f);
		float loopIn[2] = {yl, yr};
		float back[2];
		for (int c = 0; c < 2; c++) {
			float x = hp[c].process(loopIn[c]);
			x = lp2[c].process(lp[c].process(x));
			if (mode == ECHO_TAPE)
				x = 7.f * std::tanh(x / 7.f);
			else if (mode == ECHO_BBD)
				x = 5.5f * std::tanh(x / 5.5f + 0.04f) - 5.5f * std::tanh(0.04f);
			else
				x = clampf(x, -15.f, 15.f);
			back[c] = x * fb;
		}
		float toL = (1.f - p) * back[0] + p * back[1];
		float toR = (1.f - p) * back[1] + p * back[0];
		float mono = 0.5f * (l + r);
		float inL = (1.f - p) * l + p * mono;
		float inR = (1.f - p) * r;
		buf[0][static_cast<size_t>(w)] = inL + toL;
		buf[1][static_cast<size_t>(w)] = inR + toR;
		if (++w >= size)
			w = 0;
		ol = std::isfinite(yl) ? yl : 0.f;
		orr = std::isfinite(yr) ? yr : 0.f;
		if (!std::isfinite(yl) || !std::isfinite(yr)) {
			for (auto& b : buf)
				std::fill(b.begin(), b.end(), 0.f);
		}
		if (mode == ECHO_DIGITAL) {  // (FIX2) its crests at 100-110 %: 14 V -> under 10 V
			ol = fbguard::softCeiling(ol);
			orr = fbguard::softCeiling(orr);
		}
	}
};

/// The two of Core.
struct SharedFx {
	Reverb reverb;
	Echo echo;
	/// Allocates (the echo's tape): never on the audio thread.
	void setSampleRate(float sr) {
		reverb.setSampleRate(sr);
		echo.setSampleRate(sr);
		if (RainBox* e = reverb.rainReady.load(std::memory_order_acquire))  // (lot2012 effets2) as the echo's
			e->setSampleRate(sr);
	}
	/// The audio thread, every sample: a rate that changed without
	/// setSampleRate() (nothing allocated: the echo keeps its tape, its
	/// longest time may be shorter until setSampleRate() comes).
	void follow(float sr) {
		if (!(sr > 1000.f))
			return;
		if (sr != reverb.sr)
			reverb.setSampleRate(sr);
		if (sr != echo.sr) {
			echo.sr = sr;
			echo.glide = 1.f - std::exp(-1.f / (0.25f * sr));
			echo.lowFor = echo.highFor = echo.modeFor = -1.f;
			echo.delayNow = -1.f;
			echo.memory->setSampleRate(sr);  // (2026-11-13) nothing allocated
			echo.dm2e->setSampleRate(sr);
		}
	}
	/// (2026-11-13) UI thread, each frame: the engines with a big memory.
	void serviceUi(const EchoSet* echoShown) {
		echo.serviceUi(echoShown);
		reverb.serviceRain();     // (lot2012 effets2) RAINMAKR's lines
		reverb.conv->serviceUi();  // (SONS3) CONV's responses, built on their own thread
	}
	/// (2026-11-17, crash test) The tails go: the returns fade out over 10 ms
	/// (flushStep(), every sample, is their gain), both engines are emptied,
	/// and they fade back in. Audio thread.
	float flushGain = 1.f;
	bool flushing = false;
	void flush() { flushing = true; }
	float flushStep(float dt) {
		if (flushing) {
			flushGain -= dt / 0.01f;
			if (flushGain <= 0.f) {
				flushGain = 0.f;
				reverb.flushNow();
				echo.flushNow();
				flushing = false;
			}
		}
		else if (flushGain < 1.f)
			flushGain = std::min(1.f, flushGain + dt / 0.01f);
		return flushGain;
	}
};

// --- the encoders and the display (Volume > SENDS > REVERB, ECHO) ---------------------------
constexpr int kReverbSlots = 8, kEchoSlots = 8;
constexpr const char* kReverbNames[kReverbSlots] = {"REVERB", "PROGRAM", "DECAY", "PRE-DLY", "TONE", "BASS", "DIFFUSE", "MOD"};
constexpr const char* kEchoNames[kEchoSlots] = {"ECHO", "TIME", "FEEDBACK", "LOW CUT", "HI CUT", "WOW", "PINGPONG", "MODE"};

inline float* reverbSlot(ReverbSet& s, int k) {
	float* v[kReverbSlots] = {&s.on, &s.program, &s.decay, &s.predelay, &s.tone, &s.bass, &s.diffusion, &s.mod};
	return k >= 0 && k < kReverbSlots ? v[k] : nullptr;
}
inline float* echoSlot(EchoSet& s, int k) {
	float* v[kEchoSlots] = {&s.on, &s.time, &s.feedback, &s.lowCut, &s.highCut, &s.wow, &s.pingPong, &s.mode};
	return k >= 0 && k < kEchoSlots ? v[k] : nullptr;
}
/// Steps of a switch (0 = continuous 0..1; FEEDBACK goes to 1.1).
inline int reverbSteps(int k) { return k == 0 ? 2 : (k == 1 ? lex224::PROGRAMS : 0); }
inline int echoSteps(int k) { return k == 0 ? 2 : (k == 1 ? kEchoTimes : (k == 7 ? kEchoModes : 0)); }

/// One encoder event on a slot: a switch one position, a value 2 % (Shift a tenth).
inline bool turnSlot(float* v, int steps, float hi, int delta, bool fine) {
	if (!v || delta == 0)
		return false;
	float was = *v;
	if (steps > 0)
		*v = clampf(static_cast<float>(std::lround(*v)) + (delta > 0 ? 1.f : -1.f), 0.f, steps - 1.f);
	else
		*v = clampf(*v + 0.02f * delta * (fine ? 0.1f : 1.f), 0.f, hi);
	return *v != was;
}
/// (2026-12-24, familles) The groups of the reverbs (OFF with the halls).
enum ReverbGroup : uint8_t { RVG_HALLS, RVG_PLATES, RVG_WILD, RVG_COUNT };
constexpr const char* kReverbGroups[RVG_COUNT] = {"HALLS", "PLATES", "WILD"};
constexpr uint8_t reverbGroupOf(int engine) {
	switch (engine) {
		case RV_OFF:
		case RV_224:
		case RV_ROOM:
		case RV_CONV:
		case RV_DARKHALL:
		case RV_CHAMBER:
		case RV_ROOM250:
		case RV_STATION: return RVG_HALLS;
		case RV_PLATE:
		case RV_SPRING:
		case RV_EASEL:
		case RV_GRAMPIAN: return RVG_PLATES;
		case RV_SHIMMER:
		case RV_WASH:
		case RV_FREEZE:
		case RV_GATED:
		case RV_REVERSE:
		case RV_PADVERB:
		case RV_LOFI:
		case RV_RAIN:
		case RV_ERBE:
		case RV_NONLIN:
		case RV_HOLE: return RVG_WILD;
		default: return core::families::NO_FAMILY;
	}
}
constexpr auto kReverbTable = core::families::tableOf<kReverbEngines>(reverbGroupOf, kReverbGroups);
static_assert(kReverbTable.complete(), "a reverb without a group (reverbGroupOf)");
/// (2026-11-13) Encoder 1: OFF, then the engines of the bus (`on` and `engine`
/// together; the engine is kept while OFF).
template <class Set>
inline bool engineTurn(Set& s, int count, int delta, const core::families::List& by = {}, bool group = false) {
	int c = s.on > 0.5f ? s.engineIndex() : 0;
	int was = c;
	if (by.valid(c))  // (familles) by groups, Shift = the next one
		c = core::families::turn(by, c, delta, group);
	else
		c += delta > 0 ? 1 : -1;
	c = c < 0 ? 0 : (c >= count ? count - 1 : c);
	if (c == was)
		return false;
	s.on = c > 0 ? 1.f : 0.f;
	if (c > 0)
		s.engine = static_cast<float>(c);
	return true;
}
inline bool reverbTurn(ReverbSet& s, int k, int delta, bool fine) {
	if (k == 0 && delta != 0)
		return engineTurn(s, kReverbEngines, delta, kReverbTable.list(), fine);
	int e = s.engineIndex();
	if (e != RV_224 && k >= 1 && k < kReverbSlots) {
		const FxKnob& kn = kReverbKnobs[e][k - 1];
		return kn.show != SH_NONE && turnSlot(&s.x[e][k - 1], kn.steps, 1.f, delta, fine);
	}
	return turnSlot(reverbSlot(s, k), reverbSteps(k), 1.f, delta, fine);
}
inline bool echoTurn(EchoSet& s, int k, int delta, bool fine) {
	if (k == 0 && delta != 0)
		return engineTurn(s, kEchoEngines, delta);
	int e = s.engineIndex();
	if (e != EC_ECHO && k >= 1 && k < kEchoSlots) {
		const FxKnob& kn = kEchoKnobs[e][k - 1];
		return kn.show != SH_NONE && turnSlot(&s.x[e][k - 1], kn.steps, 1.f, delta, fine);
	}
	return turnSlot(echoSlot(s, k), echoSteps(k), k == 2 ? 1.1f : 1.f, delta, fine);
}
/// (2026-11-13) The name over encoder `k` (line 2): it follows the engine.
inline const char* reverbName(const ReverbSet& s, int k) {
	if (k < 0 || k >= kReverbSlots)
		return "";
	int e = s.engineIndex();
	if (k == 0 || e == RV_224)
		return kReverbNames[k];
	return kReverbKnobs[e][k - 1].name;
}
inline const char* echoName(const EchoSet& s, int k) {
	if (k < 0 || k >= kEchoSlots)
		return "";
	int e = s.engineIndex();
	if (k == 0 || e == EC_ECHO)
		return kEchoNames[k];
	return kEchoKnobs[e][k - 1].name;
}

inline void reverbText(const ReverbSet& s, int k, char* out, size_t n) {
	int e = s.engineIndex();
	if (k >= 1 && k < kReverbSlots && e != RV_224) {  // (2026-11-13)
		fxKnobText(kReverbKnobs[e][k - 1], s.x[e][k - 1], out, n);
		return;
	}
	switch (k) {
		case 0: std::snprintf(out, n, "%s", s.on > 0.5f ? kReverbEngineNames[e] : "OFF"); return;
		case 1: std::snprintf(out, n, "%s", kReverbProgramShort[static_cast<int>(std::lround(clampf(s.program, 0.f, 7.f)))]); return;
		case 2: std::snprintf(out, n, "%.1fs", static_cast<double>(reverbSeconds(s.decay))); return;
		case 3: std::snprintf(out, n, "%dms", static_cast<int>(std::lround(200.f * s.predelay))); return;
		case 4: {
			float hz = 1500.f * std::exp2(clampf(s.tone, 0.f, 1.f) * 2.8f);
			std::snprintf(out, n, "%.1fk", static_cast<double>(hz / 1000.f));
			return;
		}
		case 5: std::snprintf(out, n, "x%.2f", static_cast<double>(0.5f + 1.5f * clampf(s.bass, 0.f, 1.f))); return;
		default: break;
	}
	const float* v = k == 6 ? &s.diffusion : &s.mod;
	if (k == 7 && *v <= 0.005f)
		std::snprintf(out, n, "off");
	else if (k == 6 || k == 7)
		std::snprintf(out, n, "%d%%", static_cast<int>(std::lround(*v * 100.f)));
	else
		std::snprintf(out, n, "%s", "");
}
inline void echoText(const EchoSet& s, int k, char* out, size_t n) {
	int e = s.engineIndex();
	if (k >= 1 && k < kEchoSlots && e != EC_ECHO) {  // (2026-11-13)
		fxKnobText(kEchoKnobs[e][k - 1], s.x[e][k - 1], out, n);
		return;
	}
	switch (k) {
		case 0: std::snprintf(out, n, "%s", s.on > 0.5f ? kEchoEngineNames[e] : "OFF"); return;
		case 1: std::snprintf(out, n, "%s", kEchoTimeNames[static_cast<int>(std::lround(clampf(s.time, 0.f, kEchoTimes - 1.f)))]); return;
		case 2: std::snprintf(out, n, "%d%%", static_cast<int>(std::lround(s.feedback * 100.f))); return;
		case 3: std::snprintf(out, n, "%dHz", static_cast<int>(std::lround(lowCutHz(s.lowCut)))); return;
		case 4: std::snprintf(out, n, "%.1fk", static_cast<double>(highCutHz(s.highCut) / 1000.f)); return;
		case 5: std::snprintf(out, n, "%d%%", static_cast<int>(std::lround(s.wow * 100.f))); return;
		case 6: std::snprintf(out, n, "%d%%", static_cast<int>(std::lround(s.pingPong * 100.f))); return;
		case 7: std::snprintf(out, n, "%s", kEchoModeNames[static_cast<int>(std::lround(clampf(s.mode, 0.f, kEchoModes - 1.f)))]); return;
		default: std::snprintf(out, n, "%s", ""); return;
	}
}

// --- the patch: eight numbers each ------------------------------------------------------------
inline void packReverb(const ReverbSet& s, float* v) {
	ReverbSet t = s;
	for (int k = 0; k < kReverbSlots; k++)
		v[k] = *reverbSlot(t, k);
}
inline void packEcho(const EchoSet& s, float* v) {
	EchoSet t = s;
	for (int k = 0; k < kEchoSlots; k++)
		v[k] = *echoSlot(t, k);
}
/// Back from the patch (`n` numbers; the rest at the defaults; nonsense too).
inline ReverbSet unpackReverb(const float* v, int n) {
	ReverbSet s;
	for (int k = 0; k < kReverbSlots && k < n; k++)
		if (std::isfinite(v[k])) {
			int st = reverbSteps(k);
			*reverbSlot(s, k) = st > 0 ? clampf(static_cast<float>(std::lround(v[k])), 0.f, st - 1.f) : clampf(v[k], 0.f, 1.f);
		}
	return s;
}
inline EchoSet unpackEcho(const float* v, int n) {
	EchoSet s;
	for (int k = 0; k < kEchoSlots && k < n; k++)
		if (std::isfinite(v[k])) {
			int st = echoSteps(k);
			*echoSlot(s, k) = st > 0 ? clampf(static_cast<float>(std::lround(v[k])), 0.f, st - 1.f)
			                         : clampf(v[k], 0.f, k == 2 ? 1.1f : 1.f);
		}
	return s;
}

// --- (2026-11-13) the patch, prolonged: after the eight numbers of before, the
// engine, then the settings of each engine that is not the first of its bus.
// Fewer numbers (every patch of before): the engine of before (224, ECHO).
// (lot2012 reverbes) The engines added after PLATE are saved after everything
// else of their array (kReverbExtra, packReverbExtra): the numbers of before stay
// where they were, a patch of before reads as it did.
constexpr int kReverbMore = 1 + (kReverbEnginesV1 - 2) * kEngineKnobs;
constexpr int kReverbExtra = (kReverbEngines - kReverbEnginesV1) * kEngineKnobs;
constexpr int kEchoMore = 1 + (kEchoEngines - 2) * kEngineKnobs;
constexpr int kReverbSaved = kReverbSlots + kReverbMore;
constexpr int kEchoSaved = kEchoSlots + kEchoMore;
template <int Engines>
inline void packMore(float engine, const float (*x)[kEngineKnobs], float* v) {
	v[0] = engine;
	int i = 1;
	for (int e = 2; e < Engines; e++)
		for (int k = 0; k < kEngineKnobs; k++)
			v[i++] = x[e][k];
}
inline void packReverbMore(const ReverbSet& s, float* v) { packMore<kReverbEnginesV1>(static_cast<float>(s.engineIndex()), s.x, v); }
inline void packEchoMore(const EchoSet& s, float* v) { packMore<kEchoEngines>(static_cast<float>(s.engineIndex()), s.x, v); }
/// `n` numbers at `v` (those after the eight).
/// (lot2012 reverbes) `Stored`: the engines whose settings follow (the engine
/// itself may be any of `Engines`).
template <int Engines, int Stored = Engines>
inline void unpackMore(float& engine, float (*x)[kEngineKnobs], const FxKnob (*knobs)[kEngineKnobs], const float* v, int n) {
	if (n <= 0 || !v)
		return;
	if (std::isfinite(v[0]))
		engine = clampf(static_cast<float>(std::lround(v[0])), 1.f, Engines - 1.f);
	int i = 1;
	for (int e = 2; e < Stored; e++)
		for (int k = 0; k < kEngineKnobs; k++, i++)
			if (i < n)
				x[e][k] = knobs[e][k].show == SH_NONE ? knobs[e][k].def : fxKnobClamp(knobs[e][k], v[i]);
}
inline void unpackReverbMore(ReverbSet& s, const float* v, int n) {
	unpackMore<kReverbEngines, kReverbEnginesV1>(s.engine, s.x, kReverbKnobs, v, n < kReverbMore ? n : kReverbMore);
}
/// (lot2012 reverbes) The settings of the engines after PLATE (kReverbExtra numbers).
inline void packReverbExtra(const ReverbSet& s, float* v) {
	int i = 0;
	for (int e = kReverbEnginesV1; e < kReverbEngines; e++)
		for (int k = 0; k < kEngineKnobs; k++)
			v[i++] = s.x[e][k];
}
/// `n` numbers at `v` (fewer, none: the defaults stay).
inline void unpackReverbExtra(ReverbSet& s, const float* v, int n) {
	if (n <= 0 || !v)
		return;
	int i = 0;
	for (int e = kReverbEnginesV1; e < kReverbEngines; e++)
		for (int k = 0; k < kEngineKnobs; k++, i++)
			if (i < n)
				s.x[e][k] = kReverbKnobs[e][k].show == SH_NONE ? kReverbKnobs[e][k].def : fxKnobClamp(kReverbKnobs[e][k], v[i]);
}
inline void unpackEchoMore(EchoSet& s, const float* v, int n) { unpackMore<kEchoEngines>(s.engine, s.x, kEchoKnobs, v, n); }

// =============================================================================
// (2026-11-20, volume2) FOUR SEND BUSES, A B C D, each with a TYPE.
//
// Push Core sends to four buses (its SEND A-D jacks, the RETURN A-D jacks),
// each played by Core's own effect unless a cable is in its RETURN (the hand's
// effect) or an ORAGE is declared on it (core/SendBus.hpp). The effect of a
// bus is its TYPE, one list for the four (encoder 1 of Volume > Device >
// BUSES):
//   OFF, 224 (the Lexicon 224, its eight programs: the reverb of before),
//   PLATE, SPRING, SHIMMER, ROOM, WASH, FREEZE, CONV, GATED, REVERSE (the
//   engines of the reverb, a 224 recipe or the plugin's own engines),
//   ECHO (the tape echo of before: TAPE / BBD / DIGITAL), SPACE EC, MIMEO,
//   MEM MAN, DM-2, RAIN (the echoes),
//   GRAINS (the SONS3 cloud of grains, machines/insert/sons3/Grains.hpp),
//   CHORUS (the Juno-106's BBD chorus, machines/juno106/Chorus.hpp).
// Encoders 2-8: the settings of the type (each family keeps its own sets,
// each engine its own settings, as before).
//
// The settings of a bus: its FAMILY (reverb, echo, grains, chorus) and one set
// for each family. Bus A's reverb set and bus B's echo set are the ones of
// before (clairiere::Bus::reverb / ::echo: the CORE FX page of the machines,
// the rack macros, the rack scenes keep reading them); the others are in
// BusMore. A patch of before: A = its reverb, B = its echo, C and D OFF. A
// new Core: A 224, B ECHO, C GRAINS, D SHIMMER.
//
// A bus with nothing sent and its tail gone sleeps (no processor), as the
// reverb always did.
// =============================================================================
// (2026-11-23, plateau) FAM_MODULE: a module of the rack in place of an engine
// of the plugin, by an invisible cable (core/ModuleBus.hpp): engine 1 = Valley
// Plateau, 2 = Alright Devices Chronoblob2. Its sound and its settings are the
// module's; Core only carries the send there and the return back.
enum BusFamily : uint8_t { FAM_REVERB, FAM_ECHO, FAM_GRAINS, FAM_CHORUS, FAM_MODULE, kBusFamilies };
enum BusModuleKind : uint8_t { MOD_NONE, MOD_PLATEAU, MOD_CHRONO, kBusModuleKinds };
constexpr int kBusCount = 4;

/// GRAINS: SIZE, DENSITY, PITCH, SPRAY, REVERSE, SPREAD, SYNC (sons3::Grains
/// without its HOLD: FREEZE is the reverb's).
constexpr FxKnob kGrainKnobs[kEngineKnobs] = {
	{"SIZE", 0.5f, 0, nullptr, SH_MSX, 0.02f, 0.5f},
	{"DENSITY", 0.45f, 0, nullptr, SH_PCT, 0.f, 0.f},
	{"PITCH", 12.f, sons3::kPitchSteps, sons3::kLabelsPitch25, SH_LIST, 0.f, 0.f},
	{"SPRAY", 0.35f, 0, nullptr, SH_PCT, 0.f, 0.f},
	{"REVERSE", 0.2f, 0, nullptr, SH_PCT, 0.f, 0.f},
	{"SPREAD", 0.7f, 0, nullptr, SH_PCT, 0.f, 0.f},
	{"SYNC", 0.f, sons3::kGrainSyncs, sons3::kLabelsGrainSync, SH_LIST, 0.f, 0.f}};
/// CHORUS: the Juno's MODE (I, II, I+II) and the speed of its LFO.
constexpr const char* kLabelsJunoMode[3] = {"I", "II", "I+II"};
constexpr FxKnob kChorusKnobs[kEngineKnobs] = {
	{"MODE", 0.f, 3, kLabelsJunoMode, SH_LIST, 0.f, 0.f},
	{"RATE", 0.5f, 0, nullptr, SH_PCT, 0.f, 0.f},
	kNoKnob, kNoKnob, kNoKnob, kNoKnob, kNoKnob};

struct KnobSet {
	float on = 1.f;
	float x[kEngineKnobs] = {};
};
inline KnobSet knobSetOf(const FxKnob* k) {
	KnobSet s;
	for (int i = 0; i < kEngineKnobs; i++)
		s.x[i] = k[i].def;
	return s;
}
struct BusMore {
	float family = FAM_REVERB;  // BusFamily
	ReverbSet reverb;           // unused on bus A (clairiere::Bus::reverb)
	EchoSet echo;               // unused on bus B (clairiere::Bus::echo)
	KnobSet grains = knobSetOf(kGrainKnobs);
	KnobSet chorus = knobSetOf(kChorusKnobs);
	// (2026-11-23, plateau) FAM_MODULE: on, and which module (BusModuleKind).
	float modOn = 0.f;
	float modKind = MOD_PLATEAU;
	int moduleKind() const {
		int k = roundIndex(modKind, MOD_PLATEAU);
		return k < MOD_PLATEAU ? MOD_PLATEAU : (k >= kBusModuleKinds ? kBusModuleKinds - 1 : k);
	}
	int familyIndex() const {
		int f = roundIndex(family, FAM_REVERB);
		return f < 0 ? 0 : (f >= kBusFamilies ? kBusFamilies - 1 : f);
	}
};

/// The settings of one bus, wherever they are.
struct BusRef {
	ReverbSet* rv = nullptr;
	EchoSet* ec = nullptr;
	BusMore* m = nullptr;
	int family() const { return m ? m->familyIndex() : FAM_REVERB; }
};

/// The TYPE list (one for the four buses).
struct BusTypeDef {
	const char* name;
	uint8_t family, engine;
};
constexpr BusTypeDef kBusTypeList[] = {
	{"OFF", FAM_REVERB, RV_OFF},       {"224", FAM_REVERB, RV_224},         {"PLATE", FAM_REVERB, RV_PLATE},
	{"SPRING", FAM_REVERB, RV_SPRING}, {"SHIMMER", FAM_REVERB, RV_SHIMMER}, {"ROOM", FAM_REVERB, RV_ROOM},
	{"WASH", FAM_REVERB, RV_WASH},     {"FREEZE", FAM_REVERB, RV_FREEZE},   {"CONV", FAM_REVERB, RV_CONV},
	{"GATED", FAM_REVERB, RV_GATED},   {"REVERSE", FAM_REVERB, RV_REVERSE}, {"ECHO", FAM_ECHO, EC_ECHO},
	{"SPACE EC", FAM_ECHO, EC_SPACE},  {"MIMEO", FAM_ECHO, EC_MIMEO},       {"MEM MAN", FAM_ECHO, EC_MEMORY},
	{"DM-2", FAM_ECHO, EC_DM2},        {"RAIN", FAM_ECHO, EC_RAIN},         {"GRAINS", FAM_GRAINS, 1},
	{"CHORUS", FAM_CHORUS, 1},         {"PLATEAU", FAM_MODULE, MOD_PLATEAU}, {"CHRONO", FAM_MODULE, MOD_CHRONO},
	// (lot2012 reverbes) saved by number: at the end (the encoder shows them after REVERSE, kBusTypeOrder)
	{"EASEL SP", FAM_REVERB, RV_EASEL}, {"GRAMPIAN", FAM_REVERB, RV_GRAMPIAN}, {"DARKHALL", FAM_REVERB, RV_DARKHALL},
	{"CHAMBER", FAM_REVERB, RV_CHAMBER}, {"PAD VERB", FAM_REVERB, RV_PADVERB}, {"LO-FI", FAM_REVERB, RV_LOFI},
	{"RAINMAKR", FAM_REVERB, RV_RAIN},  // (lot2012 effets2)
	{"SPACE ST", FAM_REVERB, RV_STATION}, {"ERBE", FAM_REVERB, RV_ERBE}, {"BLACKHL", FAM_REVERB, RV_HOLE},
	{"NONLIN", FAM_REVERB, RV_NONLIN}, {"ROOM 250", FAM_REVERB, RV_ROOM250}};  // (lot 2412)
constexpr int kBusTypes = static_cast<int>(sizeof(kBusTypeList) / sizeof(kBusTypeList[0]));
static_assert(kBusTypes == 1 + (kReverbEngines - 1) + (kEchoEngines - 1) + 2 + (kBusModuleKinds - 1),
              "every engine of the plugin is a TYPE, and every module of the rack Core can carry a bus to");
/// The TYPE of module `kind` (MOD_PLATEAU: "PLATEAU").
inline int busTypeOfModule(int kind) {
	for (int t = 0; t < kBusTypes; t++)  // (lot2012 reverbes) no longer the last two
		if (kBusTypeList[t].family == FAM_MODULE && kBusTypeList[t].engine == (kind == MOD_CHRONO ? MOD_CHRONO : MOD_PLATEAU))
			return t;
	return 0;
}
/// (2026-12-24, familles) The TYPEs by groups: a turn walks one, Shift = the next. A TYPE
/// added at the end takes its place in the group it is given here.
enum BusTypeGroup : uint8_t { BTG_ECHOES = RVG_COUNT, BTG_OTHERS, BTG_COUNT };  // after the reverbs
constexpr const char* kBusTypeGroups[BTG_COUNT] = {"HALLS", "PLATES", "WILD", "ECHOES", "OTHERS"};
constexpr uint8_t busTypeGroupOf(int t) {
	const BusTypeDef& d = kBusTypeList[t];
	if (d.family == FAM_ECHO)
		return BTG_ECHOES;
	if (d.family != FAM_REVERB)
		return BTG_OTHERS;
	return reverbGroupOf(d.engine);
}
constexpr auto kBusTypeTable = core::families::tableOf<kBusTypes>(busTypeGroupOf, kBusTypeGroups);
static_assert(kBusTypeTable.complete(), "a TYPE of bus without a group (busTypeGroupOf)");
/// (lot2012 reverbes) The order the TYPE encoder (and the lists) walk, (familles) group by
/// group from the table. The numbers saved stay kBusTypeList's.
struct BusTypeOrder {
	int at[kBusTypes] = {};
	constexpr int operator[](int r) const { return at[r]; }
};
constexpr BusTypeOrder busTypeOrder() {
	BusTypeOrder o;
	int n = 0;
	for (int g = 0; g < BTG_COUNT; g++)
		for (int t = 0; t < kBusTypes; t++)
			if (kBusTypeTable.fam[t] == g)
				o.at[n++] = t;
	return o;
}
constexpr BusTypeOrder kBusTypeOrder = busTypeOrder();
/// The place of TYPE `t` in kBusTypeOrder.
inline int busTypeRank(int t) {
	for (int r = 0; r < kBusTypes; r++)
		if (kBusTypeOrder[r] == t)
			return r;
	return 0;
}
/// The TYPE at place `r` of kBusTypeOrder (clamped).
inline int busTypeAtRank(int r) { return kBusTypeOrder[r < 0 ? 0 : (r >= kBusTypes ? kBusTypes - 1 : r)]; }
/// TYPE `t` moved `delta` places in the order (no wrap); (familles) `group` (Shift): the next group.
inline int busTypeStep(int t, int delta, bool group = false) {
	return group ? core::families::jump(kBusTypeTable.list(), t < 0 || t >= kBusTypes ? 0 : t, delta) : busTypeAtRank(busTypeRank(t) + delta);
}
/// The module of TYPE `t` (MOD_NONE: an engine of the plugin, or OFF).
inline int moduleOfBusType(int t) {
	return t >= 0 && t < kBusTypes && kBusTypeList[t].family == FAM_MODULE ? static_cast<int>(kBusTypeList[t].engine) : static_cast<int>(MOD_NONE);
}
/// The TYPE index of a name ("SHIMMER"), -1 = none.
inline int busTypeOf(const char* name) {
	for (int t = 0; t < kBusTypes; t++)
		if (std::strcmp(kBusTypeList[t].name, name) == 0)
			return t;
	return -1;
}

/// The TYPE of a bus (0 = OFF).
inline int busType(const BusRef& b) {
	int f = b.family();
	bool on = false;
	int eng = 1;
	switch (f) {
		case FAM_REVERB:
			on = b.rv && b.rv->on > 0.5f;
			eng = b.rv ? b.rv->engineIndex() : RV_224;
			break;
		case FAM_ECHO:
			on = b.ec && b.ec->on > 0.5f;
			eng = b.ec ? b.ec->engineIndex() : EC_ECHO;
			break;
		case FAM_GRAINS: on = b.m && b.m->grains.on > 0.5f; break;
		case FAM_MODULE:
			on = b.m && b.m->modOn > 0.5f;
			eng = b.m ? b.m->moduleKind() : MOD_PLATEAU;
			break;
		default: on = b.m && b.m->chorus.on > 0.5f; break;
	}
	if (!on)
		return 0;
	// (corr console, A14) A table built once, not a search per call (the same
	// first match as the loop over kBusTypeList it replaces).
	struct Map {
		int8_t t[kBusFamilies][32];  // (lot2012 reverbes) 17 reverb engines
		Map() {
			std::memset(t, 0, sizeof(t));
			for (int k = kBusTypes - 1; k >= 1; k--)
				if (kBusTypeList[k].family < kBusFamilies && kBusTypeList[k].engine < 32)
					t[kBusTypeList[k].family][kBusTypeList[k].engine] = static_cast<int8_t>(k);
		}
	};
	static const Map map;
	return f >= 0 && f < kBusFamilies && eng >= 0 && eng < 32 ? map.t[f][eng] : 0;
}
/// Bus `b` set to TYPE `t` (0 = OFF: the family and its engine are kept).
inline void setBusType(BusRef& b, int t) {
	if (!b.m)
		return;
	t = t < 0 ? 0 : (t >= kBusTypes ? kBusTypes - 1 : t);
	int f = b.family();
	auto setOn = [&](int fam, bool on) {
		float v = on ? 1.f : 0.f;
		if (fam == FAM_REVERB && b.rv)
			b.rv->on = v;
		else if (fam == FAM_ECHO && b.ec)
			b.ec->on = v;
		else if (fam == FAM_GRAINS)
			b.m->grains.on = v;
		else if (fam == FAM_CHORUS)
			b.m->chorus.on = v;
		else if (fam == FAM_MODULE)
			b.m->modOn = v;
	};
	if (t == 0) {
		setOn(f, false);
		return;
	}
	const BusTypeDef& d = kBusTypeList[t];
	if (d.family != f)
		setOn(f, false);  // the family left is off (it keeps its settings)
	b.m->family = static_cast<float>(d.family);
	setOn(d.family, true);
	if (d.family == FAM_REVERB && b.rv)
		b.rv->engine = static_cast<float>(d.engine);
	if (d.family == FAM_ECHO && b.ec)
		b.ec->engine = static_cast<float>(d.engine);
	if (d.family == FAM_MODULE)
		b.m->modKind = static_cast<float>(d.engine);
}
inline const char* busTypeName(const BusRef& b) { return kBusTypeList[busType(b)].name; }

// --- (2026-11-22, console) what the screens call a bus ---------------------------------
// The global reverb is bus A, the global echo bus B (their TYPE by default: 224
// and ECHO): the screens say REVERB and ECHO for them, the TYPE's name for any
// other (C GRAINS, D SHIMMER, A PLATE when A was set to the plate), OFF.
/// Two letters a TYPE, for the columns of Volume > SENDS ("RV 40%").
constexpr const char* kBusTypeTags[kBusTypes] = {"--", "RV", "PL", "SP", "SH", "RM", "WA", "FZ", "CV", "GT",
                                                 "RE", "EC", "SE", "MI", "MM", "DM", "RN", "GR", "CH", "PT", "CB",
                                                 "ES", "GP", "DK", "CM", "PD", "LF", "RK", "SS", "EB", "BH", "NL", "R2"};
static_assert(kBusTypeTags[kBusTypes - 1] != nullptr, "a tag for every TYPE");
inline int clampBusType(int t) { return t < 0 ? 0 : (t >= kBusTypes ? kBusTypes - 1 : t); }
/// The word of TYPE `t`: REVERB (the 224), ECHO (the tape echo), else its name; OFF.
inline const char* busWordOf(int t) {
	t = clampBusType(t);
	if (t == 0)
		return "OFF";
	const BusTypeDef& d = kBusTypeList[t];
	if (d.family == FAM_REVERB && d.engine == RV_224)
		return "REVERB";
	if (d.family == FAM_ECHO && d.engine == EC_ECHO)
		return "ECHO";
	if (d.family == FAM_REVERB && d.engine == RV_REVERSE)
		return "REV VERB";  // (v1 cohérence) the key stays REVERSE; REVERSE is the insert's and ORAGE's
	return d.name;
}
inline const char* busTagOf(int t) { return kBusTypeTags[clampBusType(t)]; }
// --- (corr2 console, A15, contract 5) the word of a bus, for every page ----------------------
/// Three letters a TYPE: the console's "RET REV", "SND DLY" (7 at most).
constexpr const char* kBusTypeTag3[kBusTypes] = {"OFF", "REV", "PLT", "SPR", "SHM", "ROM", "WSH", "FRZ", "CNV", "GAT", "RVS",
                                                 "DLY", "SPC", "MIM", "MEM", "DM2", "RAN", "GRN", "CHO", "PLX", "CHR",
                                                 "ESP", "GRM", "DRK", "CHM", "PAD", "LOF", "RNM", "SST", "ERB", "BLH", "NLN", "R25"};
static_assert(kBusTypeTag3[kBusTypes - 1] != nullptr, "a word for every TYPE");
inline const char* busTag3Of(int t) { return kBusTypeTag3[clampBusType(t)]; }
/// The word of TYPE `t` in 7 letters at most: REVERB, ECHO (the tape echo), the
/// TYPE's name (PLATE, GRAINS, SHIMMER), "SPACE" (SPACE EC), "MEMORY" (MEM MAN),
/// "REVERSE" (REV VERB), OFF.
inline const char* busWord7Of(int t) {
	t = clampBusType(t);
	const BusTypeDef& d = kBusTypeList[t];
	if (t == 0)
		return "OFF";
	if (d.family == FAM_REVERB && d.engine == RV_224)
		return "REVERB";
	if (d.family == FAM_ECHO && d.engine == EC_ECHO)
		return "ECHO";
	if (d.family == FAM_ECHO && d.engine == EC_SPACE)
		return "SPACE";
	if (d.family == FAM_ECHO && d.engine == EC_MEMORY)
		return "MEMORY";
	if (d.family == FAM_REVERB && d.engine >= kReverbEnginesV1) {  // (lot2012 reverbes) eight letters: seven
		static const char* const kW7[kReverbEngines - kReverbEnginesV1] = {"EASEL", "GRAMPN", "DRKHALL", "CHAMBER", "PADVERB", "LO-FI", "RAINMKR", "SPACEST", "ERBE", "BLACKHL", "NONLIN", "ROOM250"};
		return kW7[d.engine - kReverbEnginesV1];
	}
	return d.name;  // the others: 7 letters at most (test_corr2_console_busword)
}
/// The TYPE of each of Core's four buses, as the primary Core shows them (written
/// once a frame by it, read anywhere; -1 = no Core yet).
inline std::atomic<int>* publishedBusTypes() {
	static std::atomic<int> t[4] = {{-1}, {-1}, {-1}, {-1}};
	return t;
}
inline void publishBusType(int bus, int type) {
	if (bus >= 0 && bus < 4)
		publishedBusTypes()[bus].store(type, std::memory_order_relaxed);
}
/// (contract 5) The word of Core's bus `bus` (0 = A): "REVERB", "ECHO", "GRAINS"...
/// (7 letters at most, the real TYPE of the bus); before any Core: REVERB for A,
/// ECHO for B (their TYPE by default), (lot1512 surface) GRAINS, SHIMMER: the
/// TYPE of C and D on a new Core (were "BUS C", "BUS D").
inline const char* busWord(int bus) {
	static const char* kNone[4] = {"REVERB", "ECHO", "GRAINS", "SHIMMER"};
	bus = bus < 0 ? 0 : (bus > 3 ? 3 : bus);
	int t = publishedBusTypes()[bus].load(std::memory_order_relaxed);
	return t < 0 ? kNone[bus] : busWord7Of(t);
}
/// The name of bus `bus` (0 = A) of TYPE `t` in eight characters: "A REVERB",
/// "B ECHO", "C GRAINS", "SHIMMER" (a word of seven letters keeps the room alone).
inline void busLabel(char* out, size_t n, int bus, int t) {
	const char* w = busWordOf(t);
	if (std::strlen(w) <= 6)
		std::snprintf(out, n, "%c %s", 'A' + (bus < 0 ? 0 : bus > 3 ? 3 : bus), w);
	else
		std::snprintf(out, n, "%.8s", w);
}

/// The name over encoder `k` (0 = TYPE, 1..7 = the type's settings).
inline const char* busKnobName(const BusRef& b, int k) {
	if (k == 0)
		return kBusTypeTable.list().name(busType(b));  // (familles) its group, over its name
	if (k < 0 || k > kEngineKnobs)
		return "";
	switch (b.family()) {
		case FAM_REVERB: return b.rv ? reverbName(*b.rv, k) : "";
		case FAM_ECHO: return b.ec ? echoName(*b.ec, k) : "";
		case FAM_GRAINS: return kGrainKnobs[k - 1].name;
		case FAM_MODULE: return "";  // the module's own (Core reads them in the rack)
		default: return kChorusKnobs[k - 1].name;
	}
}
inline void busKnobText(const BusRef& b, int k, char* out, size_t n) {
	if (n)
		out[0] = 0;
	if (k == 0) {
		std::snprintf(out, n, "%s", busTypeName(b));
		return;
	}
	if (k < 0 || k > kEngineKnobs)
		return;
	switch (b.family()) {
		case FAM_REVERB:
			if (b.rv)
				reverbText(*b.rv, k, out, n);
			return;
		case FAM_ECHO:
			if (b.ec)
				echoText(*b.ec, k, out, n);
			return;
		case FAM_GRAINS:
			if (b.m)
				fxKnobText(kGrainKnobs[k - 1], b.m->grains.x[k - 1], out, n);
			return;
		case FAM_MODULE: return;  // the module's own
		default:
			if (b.m)
				fxKnobText(kChorusKnobs[k - 1], b.m->chorus.x[k - 1], out, n);
			return;
	}
}
/// Encoder `k` of a bus turned. True: something moved.
inline bool busTurn(BusRef& b, int k, int delta, bool fine) {
	if (delta == 0)
		return false;
	if (k == 0) {
		int was = busType(b);
		int t = busTypeStep(was, delta > 0 ? 1 : -1, fine);  // (lot2012 reverbes) in kBusTypeOrder; (familles) Shift = the next group
		if (t == was)
			return false;
		setBusType(b, t);
		return true;
	}
	if (k < 0 || k > kEngineKnobs)
		return false;
	switch (b.family()) {
		case FAM_REVERB: return b.rv && reverbTurn(*b.rv, k, delta, fine);
		case FAM_ECHO: return b.ec && echoTurn(*b.ec, k, delta, fine);
		case FAM_GRAINS: {
			const FxKnob& kn = kGrainKnobs[k - 1];
			return b.m && turnSlot(&b.m->grains.x[k - 1], kn.steps, 1.f, delta, fine);
		}
		case FAM_MODULE: return false;  // the module's own (Core turns them in the rack)
		default: {
			const FxKnob& kn = kChorusKnobs[k - 1];
			return b.m && kn.show != SH_NONE && turnSlot(&b.m->chorus.x[k - 1], kn.steps, 1.f, delta, fine);
		}
	}
}

// --- the patch of a bus (volume2: the key "buses") ---------------------------------
/// [family, grains on + 7, chorus on + 7, then (bus != A) the reverb's numbers,
/// then (bus != B) the echo's]. Fewer numbers: the defaults.
constexpr int kBusMoreHead = 1 + 2 * (1 + kEngineKnobs);
/// (2026-11-23, plateau) Then [module on, module kind] after all the above: a
/// patch of before has none (its bus is not a module).
constexpr int kBusMoreModule = 2;
/// (lot2012 reverbes) Then (bus != A) the settings of the reverb's engines after PLATE.
constexpr int kBusMoreMax = kBusMoreHead + kReverbSaved + kEchoSaved + kBusMoreModule + kReverbExtra;
inline int packBusMore(const BusMore& m, int bus, float* v) {
	int i = 0;
	v[i++] = static_cast<float>(m.familyIndex());
	v[i++] = m.grains.on;
	for (float x : m.grains.x)
		v[i++] = x;
	v[i++] = m.chorus.on;
	for (float x : m.chorus.x)
		v[i++] = x;
	if (bus != 0) {
		packReverb(m.reverb, v + i);
		packReverbMore(m.reverb, v + i + kReverbSlots);
		i += kReverbSaved;
	}
	if (bus != 1) {
		packEcho(m.echo, v + i);
		packEchoMore(m.echo, v + i + kEchoSlots);
		i += kEchoSaved;
	}
	v[i++] = m.modOn;
	v[i++] = static_cast<float>(m.moduleKind());
	if (bus != 0) {  // (lot2012 reverbes)
		packReverbExtra(m.reverb, v + i);
		i += kReverbExtra;
	}
	return i;
}
inline void unpackBusMore(BusMore& m, int bus, const float* v, int n) {
	auto at = [&](int i, float def) { return i < n && std::isfinite(v[i]) ? v[i] : def; };
	m.family = clampf(static_cast<float>(std::lround(at(0, m.family))), 0.f, kBusFamilies - 1.f);
	auto knobs = [&](KnobSet& s, const FxKnob* k, int base) {
		s.on = at(base, s.on) > 0.5f ? 1.f : 0.f;
		for (int j = 0; j < kEngineKnobs; j++)
			s.x[j] = k[j].show == SH_NONE ? k[j].def : fxKnobClamp(k[j], at(base + 1 + j, s.x[j]));
	};
	knobs(m.grains, kGrainKnobs, 1);
	knobs(m.chorus, kChorusKnobs, 2 + kEngineKnobs);
	int i = kBusMoreHead;
	if (bus != 0) {
		int rn = n - i;
		if (rn > 0) {
			m.reverb = unpackReverb(v + i, rn);
			unpackReverbMore(m.reverb, v + i + kReverbSlots, rn - kReverbSlots);
		}
		i += kReverbSaved;
	}
	if (bus != 1) {
		int en = n - i;
		if (en > 0) {
			m.echo = unpackEcho(v + i, en);
			unpackEchoMore(m.echo, v + i + kEchoSlots, en - kEchoSlots);
		}
		i += kEchoSaved;
	}
	m.modOn = at(i, 0.f) > 0.5f ? 1.f : 0.f;
	m.modKind = static_cast<float>(std::lround(clampf(at(i + 1, MOD_PLATEAU), MOD_PLATEAU, kBusModuleKinds - 1.f)));
	i += kBusMoreModule;
	if (bus != 0 && n > i)  // (lot2012 reverbes)
		unpackReverbExtra(m.reverb, v + i, n - i);
}

// --- the effect of a bus (the audio) ----------------------------------------------------
/// What plays a bus: the reverb and the echo of before (SharedFx), the cloud
/// of grains, the Juno chorus. Only the family of the bus runs; a change of
/// family dips the return over 30 ms (no click). Made on the UI thread.
struct BusFx {
	SharedFx fx;
	sons3::Grains grains;
	juno::Chorus chorus;
	int famNow = -1;
	float famGain = 1.f;
	float offGain = 0.f;  // TYPE put on OFF: the return goes in 30 ms, then rest()
	float quiet = 1e9f;  // GRAINS / CHORUS: seconds of silence in
	bool awake = false;
	float sr = 48000.f;
	BusFx() {
		grains.setSampleRate(48000.f);
		chorus.setMode(1);
		chorus.setSampleRate(48000.f);
	}
	/// Allocates (the echo's tape, the ring of the grains): not on the audio thread.
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		fx.setSampleRate(sr);
		grains.setSampleRate(sr);
		chorus.setSampleRate(sr);
		awake = false;
		quiet = 1e9f;
	}
	/// The audio thread: a rate that changed without setSampleRate().
	void follow(float rate) {
		fx.follow(rate);
		sr = rate > 1000.f ? rate : sr;
	}
	/// OFF: process() is still wanted, the return is going.
	bool leaving() const { return offGain > 0.f; }
	/// The bus does not run (OFF, a cable, an ORAGE): no tail. The family of
	/// before (A REVERB, B ECHO) rests as it did.
	void rest(int family, float dt) {
		offGain = 0.f;
		// Emptied, once: what rang would go on from here when the TYPE comes back.
		if (fx.reverb.awake)
			fx.reverb.flushNow();
		if (fx.echo.engine == EC_ECHO ? fx.echo.awake : fx.echo.engAwake)
			fx.echo.flushNow();
		if (family == FAM_REVERB || fx.reverb.tail.engine != RV_OFF)
			fx.reverb.rest();
		if (family == FAM_ECHO || fx.echo.tailEngine != EC_OFF || fx.echo.space || fx.echo.mim || fx.echo.rain)
			fx.echo.rest(dt);
		if (awake) {
			awake = false;
			grains.reset();
			chorus.reset();
		}
	}
	/// GRAINS / CHORUS: asleep once the input has been silent long enough.
	bool wake(float l, float r, float tail, float dt) {
		if (std::fabs(l) > 1e-6f || std::fabs(r) > 1e-6f) {
			quiet = 0.f;
			awake = true;
		}
		else
			quiet += dt;
		if (awake && quiet > tail) {
			awake = false;
			grains.reset();
			chorus.reset();
		}
		return awake;
	}
	/// One sample of the bus, its send (l, r) in, its return out. `bpm`, `beats`:
	/// Core's clock. A REVERB and an ECHO run as they did (the low cuts and the
	/// tempo of the reverse are Core's, before this).
	void process(const BusRef& b, float bpm, double beats, float l, float r, float& ol, float& orr) {
		float dt = 1.f / sr;
		int f = b.family();
		if (busType(b) == 0) {  // OFF: no tail, then nothing runs
			offGain -= dt / 0.03f;
			if (offGain <= 0.f) {
				rest(famNow < 0 ? f : famNow, dt);
				ol = orr = 0.f;
				return;
			}
			l = r = 0.f;
		}
		else
			offGain = offGain <= 0.f ? 1.f : std::min(1.f, offGain + dt / 0.03f);
		if (famNow < 0)
			famNow = f;
		if (f != famNow) {
			famGain -= dt / 0.03f;
			if (famGain <= 0.f) {
				famGain = 0.f;
				rest(famNow, dt);
				famNow = f;
			}
		}
		else if (famGain < 1.f)
			famGain = std::min(1.f, famGain + dt / 0.03f);
		ol = orr = 0.f;
		switch (famNow) {
			case FAM_REVERB:
				if (b.rv) {
					fx.reverb.set(*b.rv);
					fx.reverb.process(l, r, ol, orr);
				}
				break;
			case FAM_ECHO:
				if (b.ec)
					fx.echo.process(*b.ec, bpm, l, r, ol, orr);
				break;
			case FAM_MODULE: break;  // the module plays it (Core carries it there and back)
			case FAM_GRAINS: {
				if (!b.m || !wake(l, r, 3.f, dt))
					break;
				const float* x = b.m->grains.x;
				const float q[sons3::kGrainKnobs] = {x[0], x[1], x[2], x[3], 0.f, x[4], x[5], x[6]};
				float gl = l, gr = r;
				grains.process(gl, gr, q, beats);
				ol = gl;
				orr = gr;
				break;
			}
			default: {
				if (!b.m || !wake(l, r, 0.1f, dt))
					break;
				const float* x = b.m->chorus.x;
				chorus.setMode(1 + static_cast<int>(std::lround(clampf(x[0], 0.f, 2.f))));
				chorus.speed = 0.25f * std::pow(16.f, clampf(x[1], 0.f, 1.f));
				float mono = 0.5f * (l + r), cl, cr;
				chorus.process(mono, cl, cr);
				ol = cl - mono;  // the wet only: the dry is the channel's
				orr = cr - mono;
				break;
			}
		}
		if (famGain < 1.f || offGain < 1.f) {
			ol *= famGain * offGain;
			orr *= famGain * offGain;
		}
		if (!std::isfinite(ol) || !std::isfinite(orr))
			ol = orr = 0.f;
	}
	/// Is the effect asleep (nothing sent, the tail gone)?
	bool asleep(int family) const {
		switch (family) {
			case FAM_REVERB: return fx.reverb.asleep();
			case FAM_ECHO: return !fx.echo.awake && !fx.echo.engAwake;
			case FAM_MODULE: return true;
			default: return !awake;
		}
	}
};

}  // namespace sfx
}  // namespace core
