#pragma once
#include "../../core/StepOffset.hpp"
// Push RECOLTE — the engine of the live audio looper. Pure C++17, no Rack
// header: tests/test_recolte.cpp drives it with the host compiler.
//
// Eight stereo tracks of loops that follow Push Core's bars. Each track takes
// its sound without a cable from a source of its own (Core's master, the
// machine of a slot of the Push, or the IN jacks: the module reads it and
// hands it over at every sample).
//
// MEMORY. Ten buffers of the same size are allocated with the engine (never
// on the audio thread): one per track, the SPARE (the take before the last
// gesture, for Undo) and the RING (the last bars of the selected track's
// source, always recording). Samples are 16-bit (full scale = 10 V), so a
// buffer of kDefaultFrames frames (64 s at 48 kHz: 16 bars down to 60 BPM)
// costs 12 MB, the ten 123 MB. Nothing is ever copied in bulk on the audio
// thread: a capture, a retro capture, a clear and an Undo only rotate the
// buffers' indices (ring -> track, spare -> ring, track -> spare); an overdub
// pass writes the old take plus the input into the spare, a frame per frame
// as the loop plays, and swaps at the end of the pass.
//
//   capture   from the next bar line, N bars; the take is exactly the frames
//             the ring got between the two bar lines (the first frame is
//             beat 1). The track is silent while it captures.
//   retro     the last N bars that were played, already in the ring: the
//             take ends on the last bar line and keeps playing in phase.
//   overdub   passes of one loop length; Record again = the pass in progress
//             ends without the input, then the dub stops. Undo = the take
//             before the last complete pass.
//   play      the read head follows Core's clock (24 ppqn): a phase locked to
//             the ticks, corrected softly at each tick, jumped (crossfaded)
//             when it is far. A tempo change plays the loop faster or slower
//             (varispeed: the pitch follows, like a turntable), always on the
//             bar. HALF = half speed (the loop over twice its bars), REV =
//             backwards, both in phase with the bars.
//   slices    eight per loop (eighths of its length): a tap jumps there on the
//             next 1/16 (QUANT), plays that slice and the loop is back in
//             phase; held = the slice loops. Stutter (Repeat) = every playing
//             track repeats its last 1/16 (STUT rate) while it is held.
//   filter    per track one knob: left low-pass, right high-pass (SVF), RESO;
//             the strip sweeps the same filter on the whole output.
//   separate  (2026-10-27, as FORET) a track whose TRACK output is cabled
//             (`separate`) leaves the mix: not in OUT L/R, nor in what Push
//             Core hears and sends to its SPACE (send A), nor under the
//             SWEEP. Its jack carries it as before (after its filter, level
//             and pan); its meter keeps moving.
//   (2026-11-05, the live batch) three controls more, after the others (the
//   ids of before do not move): RACK NRG (what Session's ENERGY does: off by
//   default, or the SWEEP), KEEP per track (what an overdub pass keeps of the
//   pass before: 100 % = all, as before, down to 70 %: the loopers'
//   feedback) and START per track (the slice the loop starts on: the loop
//   played from there, in phase with the bars; 1 = as before). THE MEMORY
//   follows its source, not the track selected: it records `memSrc`, which
//   changes when the Source of the selected track is turned (or a capture,
//   an overdub on another source), never when another track is selected.
#include "../../core/Device.hpp"
#include "../../core/FastMathD.hpp"  // (lot 0812E) powF
#include "../../core/SepFade.hpp"  // (v1 coherence) an own jack fades in / out of the mix
#include "../../core/Insert.hpp"  // (2026-11-13, ultime) an insert per track, as FORET's
#include "../../core/OwnFilter.hpp"  // (lot2012 filtres3) a track's filter MODEL
#include "../../core/SoundShape.hpp"  // (29/12) a track's envelopes, drive and fold
#include "../../core/Shared.hpp"
#include "../MeterGrid.hpp"  // (lot2012 mesure2) the bars of the rack's meter
#include "../../core/StepExtras.hpp"  // (lot 0812F recolte, G11) the steps' conditions, lock slide
#include "BreakCut.hpp"  // (sons2, breaks) the hits of a take
#include "Stretch.hpp"   // (sons2, breaks) PITCH stretch
#include "../../core/VelVol.hpp"  // (lot 29) the force of a pad on its slice
#include "Scratch.hpp"   // (reana3) SCRATCH: a loop as a record
#include "Genes.hpp"     // (moteurs) GENES: a take as the Morphagene plays it
#include "Wear.hpp"      // (moteurs) WEAR: a loop that ages turn after turn (Lubadh)

#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace recolte {

constexpr int kTracks = 8;
constexpr int kSlices = 8;
// (lot2012 recolte2) SLICES 16 / 32 / 64: a track's slices at most (8 = the eighths of before).
constexpr int kMaxSlices = 64;
// (patterns32, 2026-11-22) one scene per rack scene, A1-D8 (core/ScenePages.hpp).
constexpr int kScenes = 32;
constexpr int kMaxBars = 16;
constexpr int kOverview = 128;  // peaks per take, for the panel and the pads
#ifdef PUSHRACK_APP
constexpr int kFine = 512;       // (app) the same for its page, 0..255 each
#endif
// (lot1512 resample, nuit) + 3 for AUDIO UNDO (Engine::attic): made only when
// UNDO asks more than one take kept (none: the memory of before).
constexpr int kAttic = 3;
constexpr int kBuffers = kTracks + 2 + kAttic + kTracks;  // the last ones: Engine::userOut (empty until a User entry comes)
constexpr int kDefaultFrames = 64 * 48000;
constexpr float kFullScale = 10.f;  // volts at the 16-bit full scale
constexpr int kBarChoices[5] = {1, 2, 4, 8, 16};
// (2026-12-11, long WAV) A WAV file is no longer rounded to 1, 2, 4, 8 or 16
// bars: it keeps all its frames and plays at (Core's tempo / its own tempo),
// its own found by TempoDetect.hpp or given by its name. Its buffer is made
// on the UI thread at its size (never smaller than the engine's `cap`), plus
// kFilePadSeconds of zeros, so that a File BPM turned later (x2, /2, RAW)
// finds the silence to round the loop up to whole bars without allocating.
// The ceiling: kMaxFileSeconds of audio (and kMaxFileFrames frames whatever
// the rate: 300 s at 48 kHz, 150 s at 96 kHz), 57.6 MB of 16-bit stereo, 59
// MB with the pad. Past it the file is refused ("LOAD T1: over 5 min").
// Captures stay at kMaxBars (the ring is the engine's `cap`: 64 s).
constexpr int kMaxFileSeconds = 300;
constexpr int kMaxFileFrames = kMaxFileSeconds * 48000;
constexpr int kFilePadSeconds = 8;  // a bar at 30 BPM
constexpr float kFileBpmMin = 30.f, kFileBpmMax = 300.f;
constexpr int kMaxFileBars = 512;  // 300 s at 300 BPM: 375
/// The frames of the zeros a file's buffer gets after it (a bar at kFileBpmMin).
inline int filePadFrames(float rate) { return static_cast<int>(std::ceil(kFilePadSeconds * static_cast<double>(rate))) + 4; }
/// A file of `frames` at `rate` is within the ceiling.
inline bool fileFitsCeiling(int64_t frames, float rate) {
	return frames > 0 && frames <= kMaxFileFrames && frames <= static_cast<int64_t>(kMaxFileSeconds * static_cast<double>(rate)) + 1;
}
/// (2026-12-11) A file of `content` frames at `rate` played at its tempo
/// `fileBpm`: the whole bars it takes (`bars`) and the frames of the take
/// (`frames`: the content and the zeros after it up to the last bar line).
/// A tail of 3 % of a bar at most (a reverb's last breath, 60 ms at 120 BPM)
/// is left out rather than a bar of silence added. False when `room` frames
/// cannot hold the take (then frames = content, bars the nearest whole: the
/// tempo a little off, nothing cut).
inline bool fileFit(int content, float rate, float fileBpm, int room, int& frames, int& bars) {
	double fpb = 240.0 / std::max(1.0, static_cast<double>(fileBpm)) * std::max(1.f, rate);
	double x = content / fpb;
	bars = std::max(1, std::min(kMaxFileBars, static_cast<int>(std::ceil(x - 0.03))));
	int64_t f = std::llround(bars * fpb);
	if (f <= room && f > 0) {
		frames = static_cast<int>(f);
		return true;
	}
	frames = std::min(content, room);
	bars = std::max(1, std::min(kMaxFileBars, static_cast<int>(std::lround(x))));
	return false;
}

// Sources, as the T_SOURCE switch counts them.
// (2026-11-05) wave 3: MASTER-RECOLTE appended (core/MasterMinus.hpp: Core's
// master without RECOLTE's own channel, no feedback); the default of a new
// track. The saved numbers of the others never move.
// (lot 1212 jointures) + CH 1-8 IN (19-26) and CH 1-8 FX (27-34): a channel of
// Push Core before / after its insert (core/ChannelTap.hpp).
// (lot1512 resample) + RECOLTE T1-T8 (35-42): a track of RECOLTE itself, after
// its grains, filter and insert, before its level, pan and mute (the
// Octatrack's resampling: a track recorded by another, or by itself, muted or
// not). The engine writes it into the ring after the tracks (Engine::tapL).
// (lot1512 resample, nuit) + Core BUS A-D (43-46): a return of Core before its
// fader (core/ChannelTap.hpp busTap): the reverb or the echo alone, resampled.
constexpr int kSrcMaster = 0, kSrcSlot1 = 1, kSrcSlots = 16, kSrcJacks = 17, kSrcMasterMinus = 18, kSrcChIn1 = 19, kSrcChFx1 = 27, kSrcChs = 8,
              kSrcTrack1 = 35, kSrcBus1 = 43, kSrcBuses = 4, kSources = 47;
constexpr const char* kSourceSteps =
    "master|slot 1|slot 2|slot 3|slot 4|slot 5|slot 6|slot 7|slot 8|slot 9|slot 10|slot 11|slot 12|slot 13|slot 14|slot 15|slot 16|jacks|master - RECOLTE"
    "|Core ch 1 in|Core ch 2 in|Core ch 3 in|Core ch 4 in|Core ch 5 in|Core ch 6 in|Core ch 7 in|Core ch 8 in"
    "|Core ch 1 fx|Core ch 2 fx|Core ch 3 fx|Core ch 4 fx|Core ch 5 fx|Core ch 6 fx|Core ch 7 fx|Core ch 8 fx"
    "|RECOLTE T1|RECOLTE T2|RECOLTE T3|RECOLTE T4|RECOLTE T5|RECOLTE T6|RECOLTE T7|RECOLTE T8"  // (lot1512 resample)
    "|Core bus A|Core bus B|Core bus C|Core bus D";  // (lot1512 resample, nuit) a return of Core
/// (lot1512 resample) A source that is a track of RECOLTE (its number), else -1.
constexpr int trackSource(int src) { return src >= kSrcTrack1 && src < kSrcTrack1 + kTracks ? src - kSrcTrack1 : -1; }
constexpr int kQuantTicks[4] = {6, 12, 24, core::kTicksPer16Steps};
constexpr const char* kQuantSteps = "1/16|1/8|1/4|bar";
constexpr const char* kStutSteps = "1/4|1/4t|1/8|1/8t|1/16|1/16t|1/32|1/32t";

// --- the params (Rack ids: never moved, new ones at the end) -----------------------
enum TrackParam { T_LEVEL, T_PAN, T_FILTER, T_RESO, T_HALF, T_REV, T_SOURCE, T_MUTE, T_COUNT };
// (2026-11-05) G_RACKNRG after the eight of before; then KEEP and START of
// each track (pKeep, pStart): new ids at the end, nothing moved.
enum GlobalParam { G_MASTER, G_SPACE, G_QUANT, G_STUT, G_MONITOR, G_INGAIN, G_SWEEP, G_XFADE, G_RACKNRG, G_COUNT };
constexpr int kGlobalBase = kTracks * T_COUNT;
constexpr int kTrackExtraBase = kGlobalBase + G_COUNT;  // (2026-11-05) KEEP x 8, then START x 8
// (2026-11-05, sound batch) then SEND A x 8, SEND B x 8: each track's sends to
// Push Core's shared reverb / echo (core/SharedFx.hpp), FX encoders 4-5.
// (2026-11-05, son) then PITCH x 8 (after the sends): a track's loop keeps its pitch when the
// tempo (or HALF) changes its speed (a light time-stretch), or follows it as a
// turntable (as before, the default).
// (2026-11-13, ultime) then SLICES x 8 (eighths | onsets: the slices' edges on
// the attacks), TRANSPOSE x 8 (-24..+24 semitones, the tempo kept), PLAY x 8
// (loop | one-shot: a slice tapped plays once at the take's own speed). Their
// defaults are the sound of before.
// (v1 coherence, 2026-11-23) then SEND C x 8, SEND D x 8: each track's sends to
// Core's buses C and D (volume2). On the Rack side they come after the MOD
// amounts (instruments/Recolte.cpp: the ids of an old patch do not move).
constexpr int kParamCountOld = kTrackExtraBase + 8 * kTracks;
// (v2 ECORCE / RECOLTE, 2026-11-23) then FADE x 8: a start fades in, a stop
// fades out, over beats or bars (off, the default: as before, to the sample).
// (v6, R7) then QUANT x 8: a start or a stop on the next bar (as before),
// at the loop's end, or on the phrase (a multiple of the loop since the
// transport's start).
// (lot1512 resample) then THRU x 8: the track plays its source live (the
// Octatrack's thru / neighbor machines), through its grains, deformations,
// filter and insert, instead of its take. Off (the default): as before.
// (lot1512 resample, nuit) then MUTED TAKE, one for the module: a slot that a
// track takes (its SOURCE, the ring, THRU) plays on when Core mutes it
// (Instrument::mutedTakeAt). Off (the default): the mute of before.
constexpr int pMuteTake = kTrackExtraBase + 13 * kTracks;
// (lot1512 resample, nuit) then MORPH, one for the module: the rack crossfader
// (Session, Shift + the strip) slides the settings too, from what they are to
// the ones scene B stored (the Octatrack's crossfader between scenes A and B).
// Off (the default): the crossfader moves the tracks' gains only, as before.
constexpr int pMorph = pMuteTake + 1;
// (lot1512 resample, nuit) then AUDIO UNDO, one for the module: how many takes
// replaced Undo can bring back (1, the spare: as before; up to 4, each more one
// buffer of the engine's size, 12 MB at 48 kHz, made when it is turned up).
constexpr int pUndo = pMorph + 1;
// (lot2012 filtres3) then MODEL x 8: the track's filter model (core/OwnFilter.hpp):
// ORIG (0, the default) = its low / high pass as before; 1..19 = FILTER+'s
// cells in its place, the FILTER knob their cutoff over its whole travel (20 Hz
// at the left, 23.5 kHz at the right), RESO their resonance.
constexpr int pFModel0 = pUndo + 1;
// (lot2012 recolte2) then GRID x 8: the steps of the track over its loop
// (LOOP: sixteen, the default, as before) or on the bars (BAR: sixteen a bar,
// the loop's bars x 16 steps up to 64; past 4 bars a step is longer).
constexpr int pGrid0 = pFModel0 + kTracks;
// (corrfiltres, M13) then ENV x 8: the track's level moves its MODEL's cutoff
// (FILTER+'s ENV; 0, the default: as before).
constexpr int pFEnv0 = pGrid0 + kTracks;
// (29/12) then the shape of each track (core/SoundShape.hpp), a block of 8 for each setting of its
// list of a sound that is hit: the envelope of its filter, the one over its volume (Attack, Hold,
// Decay), its drive, its fold. At their defaults: the sound of before.
constexpr int pShape0 = pFEnv0 + kTracks;
constexpr int kParamCount = pShape0 + kTracks * core::shape::kHitCount;
/// The setting (core::shape::Ctl) of param `id` (pShape0 on).
constexpr int shapeCtl(int id) { return core::shape::kHitList[(id - pShape0) / kTracks]; }
/// The param of setting `i` (core::shape::Ctl) of track `t`; -1: a track has not this one.
constexpr int pShape(int t, int i) {
	for (int k = 0; k < core::shape::kHitCount; k++)
		if (core::shape::kHitList[k] == i)
			return pShape0 + k * kTracks + t;
	return -1;
}
constexpr int pFEnv(int t) { return pFEnv0 + t; }
constexpr int pGrid(int t) { return pGrid0 + t; }
constexpr int pFModel(int t) { return pFModel0 + t; }
constexpr const char* kFModelSteps = "ORIG|" OWN_FILTER_TAIL;
constexpr int pT(int t, int k) { return t * T_COUNT + k; }
constexpr int pG(int g) { return kGlobalBase + g; }
constexpr int pKeep(int t) { return kTrackExtraBase + t; }
constexpr int pStart(int t) { return kTrackExtraBase + kTracks + t; }
constexpr int pSendA(int t) { return kTrackExtraBase + 2 * kTracks + t; }
constexpr int pSendB(int t) { return kTrackExtraBase + 3 * kTracks + t; }
constexpr int pPitch(int t) { return kTrackExtraBase + 4 * kTracks + t; }  // (2026-11-05, son) after CORE's sends
constexpr int pSlices(int t) { return kTrackExtraBase + 5 * kTracks + t; }     // (2026-11-13, ultime)
constexpr int pTranspose(int t) { return kTrackExtraBase + 6 * kTracks + t; }  // (2026-11-13, ultime)
constexpr int pOneShot(int t) { return kTrackExtraBase + 7 * kTracks + t; }    // (2026-11-13, ultime)
constexpr int pSendC(int t) { return kTrackExtraBase + 8 * kTracks + t; }      // (v1 coherence) Core's bus C
constexpr int pSendD(int t) { return kTrackExtraBase + 9 * kTracks + t; }      // (v1 coherence) Core's bus D
constexpr int pFade(int t) { return kTrackExtraBase + 10 * kTracks + t; }       // (v2) FADE
constexpr int pQuant(int t) { return kTrackExtraBase + 11 * kTracks + t; }      // (v6, R7) QUANT
constexpr int pThru(int t) { return kTrackExtraBase + 12 * kTracks + t; }       // (lot1512 resample) THRU
constexpr int kQuantBar = 0, kQuantLoop = 1, kQuantPhrase = 2;
constexpr const char* kTrackQuantSteps = "bar|loop end|phrase";
/// (v2) FADE: the beats a fade lasts (a quarter note a beat), by step.
constexpr float kFadeBeats[6] = {0.f, 1.f, 4.f, 8.f, 16.f, 32.f};
constexpr const char* kFadeSteps = "off|1 beat|1 bar|2 bars|4 bars|8 bars";
constexpr int kTransposeMax = 24;
/// (2026-11-05) The track a control belongs to (-1: the machine's).
constexpr int trackOf(int id) {
	return id >= 0 && id < kGlobalBase                     ? id / T_COUNT
	       : id >= kTrackExtraBase && id < pMuteTake       ? (id - kTrackExtraBase) % kTracks
	       : id >= pFModel0 && id < pFModel0 + kTracks     ? id - pFModel0  // (lot2012 filtres3)
	       : id >= pGrid0 && id < pGrid0 + kTracks         ? id - pGrid0    // (lot2012 recolte2)
	       : id >= pFEnv0 && id < pFEnv0 + kTracks         ? id - pFEnv0    // (corrfiltres)
	       : id >= pShape0 && id < kParamCount             ? (id - pShape0) % kTracks  // (29/12)
	                                                       : -1;
}
constexpr const char* kRackNrgSteps = "off|sweep";
constexpr const char* kStartSteps = "1|2|3|4|5|6|7|8";

struct ParamDef {
	const char* name = "";
	const char* shortName = "";
	float min = 0.f, max = 1.f, def = 0.f;
	uint8_t kind = core::DEV_DIAL;
	const char* steps = nullptr;
	bool stepped = false;
};

inline const ParamDef& param(int id) {
	static const struct Table {
		ParamDef d[kParamCount];
		Table() {
			static const char* const trackNames[kTracks] = {"Track 1", "Track 2", "Track 3", "Track 4",
			                                                "Track 5", "Track 6", "Track 7", "Track 8"};
			(void) trackNames;
			for (int t = 0; t < kTracks; t++) {
				d[pT(t, T_LEVEL)] = {"Level", "Level", 0.f, 1.f, 1.f, core::DEV_PERCENT, nullptr, false};
				d[pT(t, T_PAN)] = {"Pan", "Pan", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, false};
				d[pT(t, T_FILTER)] = {"Filter (left low-pass, right high-pass)", "Filter", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, false};
				d[pT(t, T_RESO)] = {"Resonance", "Reso", 0.f, 1.f, 0.2f, core::DEV_PERCENT, nullptr, false};
				d[pT(t, T_HALF)] = {"Half speed", "Half", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true};
				d[pT(t, T_REV)] = {"Reverse", "Rev", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true};
				d[pT(t, T_SOURCE)] = {"Source", "Source", 0.f, kSources - 1.f, static_cast<float>(kSrcMasterMinus), core::DEV_SWITCH, kSourceSteps, true};  // (2026-11-05) wave 3: default MASTER-RECOLTE
				d[pT(t, T_MUTE)] = {"Mute", "Mute", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true};
			}
			d[pG(G_MASTER)] = {"Master level", "Master", 0.f, 1.f, 1.f, core::DEV_PERCENT, nullptr, false};
			d[pG(G_SPACE)] = {"Reverb of RECOLTE's mix (Push Core's shared reverb, once Space)", "MstRvb", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr, false};  // (v10, pass 2) the sends to Core are called REVERB; a track's own is next to it
			d[pG(G_QUANT)] = {"Slice quantize", "SlcQuant", 0.f, 3.f, 0.f, core::DEV_SWITCH, kQuantSteps, true};  // (v10) two "Quant" before (the track's start / stop too)
			d[pG(G_STUT)] = {"Stutter rate (Repeat)", "Stutter", 0.f, 7.f, 4.f, core::DEV_SWITCH, kStutSteps, true};
			d[pG(G_MONITOR)] = {"Monitor the IN jacks", "Monitor", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true};
			d[pG(G_INGAIN)] = {"Input gain (capture)", "In gain", 0.f, 2.f, 1.f, core::DEV_PERCENT, nullptr, false};
			d[pG(G_SWEEP)] = {"Sweep (the strip: filter on the whole output)", "Sweep", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, false};
			d[pG(G_XFADE)] = {"Jump crossfade (ms)", "Xfade", 1.f, 20.f, 3.f, core::DEV_NUMBER, nullptr, true};
			// (2026-11-05) the live batch.
			d[pG(G_RACKNRG)] = {"Rack ENERGY (Session's strip: off, or the sweep)", "RackNrg", 0.f, 1.f, 0.f, core::DEV_SWITCH, kRackNrgSteps, true};
			for (int t = 0; t < kTracks; t++) {
				d[pKeep(t)] = {"Overdub keep (what a pass keeps of the one before)", "Keep", 0.f, 1.f, 1.f, core::DEV_PERCENT, nullptr, false};
				d[pStart(t)] = {"Loop start (the slice it starts on)", "Start", 0.f, 7.f, 0.f, core::DEV_SWITCH, kStartSteps, true};
				// (dekel vue) named after where they go (once Send A / Send B); the ids do not move.
				d[pSendA(t)] = {"REVERB (Push Core's shared reverb, once Send A)", "REVERB", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr, false};
				d[pSendB(t)] = {"ECHO (Push Core's shared echo, once Send B)", "ECHO", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr, false};
				// (sons2, breaks) a third place: STRETCH (Stretch.hpp: the hits played
				// whole, the room between them time-stretched); 0 and 1 as before.
				d[pPitch(t)] = {"Pitch when the tempo moves the loop (follows it, keeps it: a light time-stretch, or stretch: the hits whole)", "Pitch", 0.f,
				                2.f, 0.f, core::DEV_SWITCH, "follows|keeps|stretch", true};
				// (2026-11-13, ultime)
				// (lot2012 recolte2) then 16, 32, 64 slices (equal parts, or on the attacks): at the end, 0-1 as before.
				d[pSlices(t)] = {"Slices (eighths of the loop, 16, 32 or 64 parts; or their edges moved onto the attacks)", "Slices", 0.f, 7.f, 0.f,
				                 core::DEV_SWITCH, "eighths|onsets|16|16 onset|32|32 onset|64|64 onset", true};
				d[pTranspose(t)] = {"Transpose (semitones, the tempo kept)", "Transp", static_cast<float>(-kTransposeMax), static_cast<float>(kTransposeMax),
				                    0.f, core::DEV_NUMBER, nullptr, true};
				d[pOneShot(t)] = {"Play (a loop on the bars, or one-shot: a slice tapped plays once)", "Play", 0.f, 1.f, 0.f, core::DEV_SWITCH,
				                  "loop|one-shot", true};
				// (v1 coherence) the buses C and D of Core (volume2), as RACINE's SEND C / SEND D.
				d[pSendC(t)] = {"SEND C (Push Core's bus C)", core::words::kGrains, 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr, false};
				d[pSendD(t)] = {"SEND D (Push Core's bus D)", core::words::kShimmer, 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr, false};
				// (v2) FADE: a start fades in, a stop fades out (RC-505's FADE IN / FADE OUT).
				d[pFade(t)] = {"Fade (a start fades in, a stop fades out, over beats or bars)", "Fade", 0.f, 5.f, 0.f, core::DEV_SWITCH, kFadeSteps, true};
				// (v6, R7) bar = as before.
				d[pQuant(t)] = {"Quantize of a start / stop (next bar, the loop's end, the phrase)", "Quant", 0.f, 2.f, 0.f, core::DEV_SWITCH, kTrackQuantSteps,
				                true};
				// (lot1512 resample) off = as before.
				d[pThru(t)] = {"Thru (the track plays its source live, through its grains, filter and insert)", "Thru", 0.f, 1.f, 0.f, core::DEV_SWITCH,
				               "off|on", true};
			}
			// (lot1512 resample, nuit) off = the mute of before.
			d[pMuteTake] = {"Muted take (a machine taken plays on when Core mutes it)", "MuteTk", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true};
			d[pMorph] = {"Morph (the rack crossfader slides the settings toward scene B's too)", "Morph", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", true};
			d[pUndo] = {"Audio undo (takes replaced that Undo brings back; each more: 12 MB)", "Undo", 0.f, static_cast<float>(kAttic), 0.f, core::DEV_SWITCH,
			            "1|2|3|4", true};
			for (int t = 0; t < kTracks; t++)  // (lot2012 filtres3)
				d[pFModel(t)] = {"Filter model (ORIG = the track's low / high pass; a model: FILTER is its cutoff)", "Model", 0.f,
				                 core::kOwnFilters - 1.f, 0.f, core::DEV_SWITCH, kFModelSteps, true};
			for (int t = 0; t < kTracks; t++)  // (lot2012 recolte2) LOOP = as before
				d[pGrid(t)] = {"Steps grid (16 over the loop, or 16 a bar: up to 64 steps)", "Grid", 0.f, 1.f, 0.f, core::DEV_SWITCH, "loop|bar", true};
			for (int t = 0; t < kTracks; t++)  // (corrfiltres) 0 = as before
				d[pFEnv(t)] = {"Filter envelope (the track's level moves the cutoff of its MODEL)", "Env", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr, false};
			for (int id = pShape0; id < kParamCount; id++) {  // (29/12) 0 or their rest = as before
				const core::shape::Def& s = core::shape::kDefs[shapeCtl(id)];
				ParamDef& p = d[id];
				p.name = s.hint;
				p.shortName = s.name;
				p.min = s.min;
				p.max = s.max;
				p.def = s.def;
				p.kind = s.steps ? core::DEV_SWITCH : s.min < 0.f ? core::DEV_BIPOLAR : core::DEV_PERCENT;
				p.steps = s.steps;
				p.stepped = s.steps != nullptr;
			}
		}
	} table;
	static const ParamDef none{};
	return id >= 0 && id < kParamCount ? table.d[id] : none;
}

/// (lot1512 resample, nuit) A setting MORPH slides: a continuous one of the
/// tracks or of the module (not a switch, a source, a mute, a stepped number).
inline bool morphable(int id) {
	if (id < 0 || (id >= pMuteTake && id < pShape0) || id >= kParamCount)  // (29/12) its shape too
		return false;
	const ParamDef& d = param(id);
	return d.kind != core::DEV_SWITCH && !d.stepped;
}

inline int floorMod64(int64_t a, int64_t m) {
	int64_t r = a % m;
	return static_cast<int>(r < 0 ? r + m : r);
}
inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
inline int16_t toSample(float volts) {
	float v = volts / kFullScale;
	v = v < -1.f ? -1.f : (v > 1.f ? 1.f : v);
	return static_cast<int16_t>(std::lround(v * 32767.f));
}
inline float toVolts(int16_t s) { return static_cast<float>(s) * (kFullScale / 32767.f); }
/// Frames of one bar at `bpm` and `sr`.
inline double framesPerBar(float bpm, float sr) { return 4.0 * 60.0 / std::max(1.0, static_cast<double>(bpm)) * sr; }

/// A recorded take: what a buffer holds. gen = 0: none.
struct Take {
	uint32_t gen = 0;
	int frames = 0;   // its length
	int start = 0;    // its first frame in the buffer (a retro take starts anywhere in the ring)
	int recBars = 0;  // the bars it was recorded over
	/// (lot2012 mesure2) The rack's meter (core::meter::Id) its bars were recorded in:
	/// a bar of it lasts that meter's bar (72 ticks in 3/4), whatever the meter that
	/// plays now (a take of before, a file: 4/4). Saved by a "w" line when not 4/4.
	int8_t meter = 0;
	float recRate = 48000.f;
	// (2026-11-05, son) Frames of the source just before its first frame, still
	// in the buffer (the ring recorded them before the bar line): the loop's
	// junction crossfades the end into them (they lead into the first frame
	// without a seam). 0 = none (an overdub pass, a copy, a WAV): the dip of before.
	int pre = 0;
	// How alike the end and those frames are (0..1, measured at the capture):
	// alike (a held note, a drone), the crossfade keeps the level (equal gain);
	// unlike, it keeps the power (equal power).
	float alike = 0.f;
	// (v6, R4) An overdub pass made of a take that had its junction: the
	// crossfade is in the audio, the loop wraps without the dip.
	bool joined = false;
	// (2026-12-11, long WAV) A take loaded from a file: its audio's frames
	// (`content`, 0 = not a file take: a capture, a dub pass, a copy), the
	// tempo it was played at (`fileBpm`, 0 = not known) and RAW (its own
	// speed, whatever Core's tempo: `rawBpm` the tempo it was fitted to).
	// The take's frames are the content and the zeros up to its last bar line.
	int content = 0;
	float fileBpm = 0.f;
	bool raw = false;
	float rawBpm = 0.f;
	// (corr flux F9, analyse finale E30, T46) Captured from the IN jacks (a voice,
	// a guitar): a tempo moved more than 10 % from its own plays it at PITCH
	// keeps (the screen says "keeps IN"), PITCH at follows. A machine's loop
	// follows as before. Saved in the patch ("i" line); none = follows.
	bool fromIn = false;
	/// Taken from the master: how much louder it plays, to come back as it was heard through
	/// RECOLTE's fader and the master's (core::masterMinusMake). Its audio is as recorded.
	/// Saved in the patch ("mk" line); none = 1, as before.
	float make = 1.f;
	bool isFile() const { return content > 0 && gen != 0; }
	bool empty() const { return gen == 0 || frames <= 0; }
};
/// (corr flux F9) A tempo more than this far from the take's own: an IN take keeps its pitch.
constexpr double kInKeepsRatio = 0.10;
/// (2026-12-11) A take that is no longer the file it was (a dub pass, a copy).
inline void forgetFile(Take& k) {
	k.content = 0;
	k.fileBpm = 0.f;
	k.raw = false;
	k.rawBpm = 0.f;
}
/// (2026-11-05, son) The junction of a loop: 10 ms, equal power.
constexpr double kJunctionSeconds = 0.010;

/// A state-variable filter (Simper's), stereo.
struct Svf {
	float g = 0.f, k = 1.f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
	float ic1[2] = {}, ic2[2] = {};
	int mode = 0;  // 0 off, 1 low-pass, 2 high-pass
	void set(float knob, float reso, float sr) {
		if (std::fabs(knob) < 0.02f) {
			mode = 0;
			return;
		}
		float fc;
		if (knob < 0.f) {
			mode = 1;
			fc = 20000.f * std::pow(80.f / 20000.f, -knob);
		}
		else {
			mode = 2;
			fc = 20.f * std::pow(8000.f / 20.f, knob);
		}
		fc = std::min(fc, sr * 0.45f);
		g = std::tan(3.14159265f * fc / sr);
		k = 2.f - 1.9f * clamp01(reso);  // 1/Q: 0.5 .. 10
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	/// (29/12) set(), `oct` octaves from the knob (an envelope), on the side the knob is (open: the
	/// low-pass). Never off: an envelope that crossed the middle would switch it at each turn.
	void move(float knob, float oct, float reso, float sr) {
		if (knob > 0.02f)
			set(std::max(0.021f, std::min(1.f, knob + oct / 8.644f)), reso, sr);
		else
			set(std::min(-0.021f, std::max(-1.f, std::min(knob, 0.f) + oct / 7.966f)), reso, sr);
	}
	bool primed[2] = {true, true};  // (v10) on from the start: from 0 as before; primed after an off
	float run(int c, float v0) {
		if (mode == 0) {
			primed[c] = false;
			return v0;
		}
		if (!primed[c]) {  // (v10 console) turned on: it starts where the sound is (it fell to 0: a click)
			ic1[c] = 0.f;
			ic2[c] = mode == 1 ? v0 : 0.f;
			primed[c] = true;
		}
		float v3 = v0 - ic2[c];
		float v1 = a1 * ic1[c] + a2 * v3;
		float v2 = ic2[c] + a2 * ic1[c] + a3 * v3;
		ic1[c] = 2.f * v1 - ic1[c];
		ic2[c] = 2.f * v2 - ic2[c];
		if (!std::isfinite(ic1[c]) || !std::isfinite(ic2[c]))
			ic1[c] = ic2[c] = 0.f;
		return mode == 1 ? v2 : v0 - k * v1 - v2;
	}
	/// (lot1512 resample) run() for THRU, the same arithmetic in a function of
	/// its own: a second caller of run() changed how the compiler builds the
	/// loop of the tracks (-O3, unsafe math: one ulp off on a patch of before).
	__attribute__((noinline)) float runThru(int c, float v0) {
		if (mode == 0) {
			primed[c] = false;
			return v0;
		}
		if (!primed[c]) {
			ic1[c] = 0.f;
			ic2[c] = mode == 1 ? v0 : 0.f;
			primed[c] = true;
		}
		float v3 = v0 - ic2[c];
		float v1 = a1 * ic1[c] + a2 * v3;
		float v2 = ic2[c] + a2 * ic1[c] + a3 * v3;
		ic1[c] = 2.f * v1 - ic1[c];
		ic2[c] = 2.f * v2 - ic2[c];
		if (!std::isfinite(ic1[c]) || !std::isfinite(ic2[c]))
			ic1[c] = ic2[c] = 0.f;
		return mode == 1 ? v2 : v0 - k * v1 - v2;
	}
};

// (lot 0812F recolte, G11) A step of a track's lane (sixteen over its loop).
// (lot2012 recolte2) up to 64 (GRID BAR: sixteen a bar); GRID LOOP: the first 16, as before.
constexpr int kLaneSteps = 64;
constexpr int kLaneLoopSteps = 16;
enum LaneFlag : uint8_t { LF_REV = 1, LF_HALF = 2, LF_STUT = 4, LF_CUT = 8, LF_ALL = 15 };
constexpr float kLaneNoVol = -1.f, kLaneNoFilt = -2.f;
/// (lot 29) The half of a windowed sinc (eight zero crossings, Kaiser), for the takes read at another speed.
struct SincTable {
	static constexpr int kZ = 8, kRes = 128;
	float h[kZ * kRes + 2] = {};
	SincTable() {
		auto i0 = [](double v) {
			double t = 1.0, a = 1.0;
			for (int k = 1; k < 30; k++) {
				t *= (v / (2.0 * k)) * (v / (2.0 * k));
				a += t;
			}
			return a;
		};
		for (int i = 0; i < kZ * kRes; i++) {
			const double u = static_cast<double>(i) / kRes, p = 3.141592653589793 * u, q = u / kZ;
			h[i] = static_cast<float>((i ? std::sin(p) / p : 1.0) * i0(7.0 * std::sqrt(std::max(0.0, 1.0 - q * q))) / i0(7.0));
		}
	}
};
inline const SincTable kSincTable;
struct LaneStep {
	int8_t slice = -1;        // 0..63 (the track's SLICES), -1 = the loop as it is
	uint8_t flags = 0;        // LaneFlag
	float vol = kLaneNoVol;   // VOL lock 0..1, < 0 = none
	float filt = kLaneNoFilt; // FILTER lock -1..1 (the knob's), < -1.5 = none
	uint8_t prob = 100;       // percent
	uint8_t cond = 0;         // core::TrigCond
	uint8_t glide = 0;        // SLIDE: the locks glide to the next step's
	// (lot1512 resample, nuit) TAKE, the Octatrack's sample lock: the step plays
	// another track's take (0..7) at that step (or at its SLICE), at that track's
	// speed; -1 = its own (every step of before).
	int8_t take = -1;
	// (lot 29) PART, what GEN writes: the step plays from inside its slice, 1 + the quarters of a
	// step after the slice's first frame (1 = its first frame), and starts again there even when the
	// step before named the same slice. 0 = as every step of before (and of the hand): the slice from
	// its start, two alike in a row play on. A lane of 16 over 8 slices could not name a sixteenth.
	uint8_t part = 0;
	bool on() const { return slice >= 0 || flags != 0 || vol >= 0.f || filt > -1.5f || take >= 0; }
	bool moves() const { return slice >= 0 || (flags & (LF_REV | LF_HALF | LF_STUT)) != 0 || take >= 0; }
	bool locked() const { return vol >= 0.f || filt > -1.5f; }
	bool operator==(const LaneStep& o) const {
		return slice == o.slice && flags == o.flags && vol == o.vol && filt == o.filt && prob == o.prob && cond == o.cond && glide == o.glide
		       && take == o.take && part == o.part;
	}
};

/// (lot 29) One frame of a take, both channels, for the search of a grain (Stretch::search).
struct GrainMono {
	const int16_t* b;
	int start, frames, wrap;
	float mono(double p) const {
		const double n = static_cast<double>(frames);
		double f = p;
		if (f >= n || f <= -n)
			f = f >= n && f < 2.0 * n ? f - n : std::fmod(p, n);
		if (f < 0.0)
			f += frames;
		const int at = start + static_cast<int>(f);
		const size_t i = static_cast<size_t>(at < wrap ? at : at % wrap) * 2;
		return static_cast<float>(b[i]) + static_cast<float>(b[i + 1]);
	}
};

struct Track {
	Take take;
	uint32_t inKeepsGen = 0;  // (corr flux F9) the take (gen) that plays at "keeps IN" (latched until another take)
	int buf = 0;               // its buffer
	int bars = 4;              // bars played (and the length of its next capture)
	bool playing = false;
	bool queuedStart = false, queuedStop = false;
	int64_t startTick = 0;     // the tick of its bar 1
	double phase = 0.0;        // 0..1 of its cycle (bars, twice that at HALF)
	double corr = 0.0;         // the soft correction, per sample, until the next tick
	// A slice or a stutter playing instead of the clock (timeline frames).
	bool ov = false, ovHold = false;
	double ovStart = 0.0, ovLen = 0.0, ovPos = 0.0;
	int pendSlice = -1;
	bool pendHold = false;
	float pendForce = core::velvol::kPlain;  // (lot 29) VEL>VOL: the force of the pad, the slice that waits
	float hitVel = core::velvol::kPlain;     // (29/12) of the slice that plays, for its fold
	float forceG = 1.f, heardG = 1.f, oldG = 1.f;  // the gain of the slice that plays, of the sample before, of the head left
	bool sliceWait = false;  // started by a slice: silent until it comes
	double overP = -1.0, overFr = -1.0, over = 0.0;  // fmod(timeline, take), kept until one of them moves
	// The crossfade of a jump: the old head, read on for xfLeft samples.
	double xfPos = 0.0, xfStep = 0.0;
	int xfLeft = 0, xfLen = 1;
	int xfBuf = -1;  // the old head reads another take (Undo, RETRO: takeTurns()); -1: the track's own
	Take xfTake;
	float gain = 0.f;          // the play gain, ramped (start, stop, mute)
	float meter = 0.f;
	float outL = 0.f, outR = 0.f;
	// (lot 29) The seams of the cuts (seamLook): where the head read last, how far it went on by, the
	// take it was in; the rise of the new head (samples, 0 = a jump of the hand: XFADE).
	double seamPos = 0.0, seamInc = 0.0;
	uint32_t seamGen = 0;
	bool seamOn = false;
	int xfRise = 0;
	float xfAlike = 0.f;  // the two heads' likeness (headsAlike): their crossfade keeps its level
	float gainUp = 0.f, laneUp = 0.f;  // how fast the track, the step after a CUT, come in
	uint32_t hardGen = 0;  // the take whose first frame was looked at
	bool hardStart = false;
	double grainNat = 0.0;  // the speed the two grains read at
	Svf filter;
	// (lot2012 filtres3) The filter MODEL (pFModel): 0 = `filter` alone, as before.
	core::OwnFilter own;
	int fModel = 0;
	float fEnv = 0.f;  // (corrfiltres) its ENV
	float fOct = 5.1f, fReso = 0.2f, ownSr = -1.f;
	bool copying = false;      // a Duplicate is filling its buffer
	// (2026-11-05, son) PITCH keeps: two grains read at the take's own speed,
	// each started where the tempo's head is, windowed so that they add to 1.
	double grainStart[2] = {};
	int grainAge[2] = {0, 0};
	bool grainsOn = false;
	int directIn = 0;  // on return to unity, renew both windows on the timeline
	// (2026-11-13, ultime) PLAY one-shot: the slice tapped, read once at the
	// take's own speed (content frames, osBegin..osEnd), no clock.
	bool os = false;
	double osPos = 0.0, osBegin = 0.0, osEnd = 0.0;
	bool osHard = false;   // (lot 29) the slice starts on an attack
	double ovIn = 0.0;     // (lot 29) the frames a slice held or a stutter comes in over
	int osSemis = 0;  // (r2) KEYS: the semitones of the pad, on top of TRANSPOSE
	breakcut::Stretch st;  // (sons2, breaks) PITCH stretch
	uint32_t stGen = 0;    // the take it was playing
	// (v2) FADE: the fade's own gain (heard as its square), rising after a
	// start, falling after a stop (the track stops when it reaches 0).
	float fade = 1.f;
	bool fadingIn = false, fadingOut = false;
	bool queuedFade = true;  // the start / stop waiting for its bar line fades (FADE on)
	// (v10 console) START, HALF, REV as last played (playKey()): a change from
	// anywhere (Push, panel, scene, Undo, MOD) is crossfaded by resync().
	int seenKey = -1;
	// (v10 console) Where the head read last (content frames) and its step: the
	// old head of a resync() (REV and START crossfaded the new head with itself:
	// +29 dB, 208 mV; +20 dB, 74 mV).
	double lastPos = 0.0, lastStep = 0.0;
	// (v10 console) DELETE of a track that sounds: the old take (now in the
	// spare) read on, fading out over 5 ms (it stopped dead: +25 dB, 120 mV).
	int ghostBuf = -1, ghostLeft = 0, ghostLen = 1;
	double ghostPos = 0.0, ghostStep = 0.0;
	Take ghostTake;
	float ghostGL = 0.f, ghostGR = 0.f;
	// (lot 0812F recolte, G11) The steps: the one playing (-1: none yet), the
	// steps that play on this pass (bit k), the gain of CUT / VOL (ramped).
	int laneK = -1;
	uint64_t laneFired = 0;  // (lot2012 recolte2) 64 steps
	float laneG = 1.f, laneAdd = 0.f;
	// (lot1512 resample) THRU as it plays now: a turn of THRU fades the path
	// that plays out (5 ms), then the other in (thruSw: on the way).
	bool thruCur = false, thruSw = false;
};
// --- (r1) GRAINS: a track played as a cloud of grains (the laws of the GR-1
// reconstruction, machines vcv\GRANULAR: density as a clock 0.5..80 grains a
// second, a grain of 10 ms..0.5 s whatever its pitch, spray around the head,
// a voice levelled by 1 / sqrt(grains sounding at once)); off = the reading
// of before, sample for sample.
enum GrainCtl { GR_ON, GR_SIZE, GR_DENS, GR_SPRAY, GR_COUNT };
constexpr float kGrainDefaults[GR_COUNT] = {0.f, 0.55f, 0.6f, 0.15f};  // 86 ms, 10.5 a second: about one grain at a time
// (lot 0812H, modules) The deformations of the module Grain on each track,
// after GRAINS in the same places (Engine::grain, refs kGrRef + GR_*): CRUSH
// (bits and rate), RING (a ring modulator on Core's root, octave 4), COMB (a
// comb on the root, octave 3, its feedback), WOW (a tape's wobble: a delay of
// 12 ms moved by two slow sines). Each 0 = off (the default: the sound of
// before, to the sample), up to 1. FX 4/4 encoders 5-8; saved as "d" lines.
enum DeformCtl : int { GR_CRUSH = GR_COUNT, GR_RING, GR_COMB, GR_WOW, GR_ALL };
// (moteurs) GENES, the Morphagene (Genes.hpp), after them in the same places:
// SOURCE 2/2 encoders 1-6; saved as "e" lines (a scene's: "z"), absent = off.
enum GeneCtl : int { GN_ON = GR_ALL, GN_SPEED, GN_SIZE, GN_SLIDE, GN_MORPH, GN_ORG,
                     GN_SHIFT,  // SHIFT: gene after gene on the clock (Phonogene), or a place that runs at its own pace (Nebulae); encoder 8
                     GN_WEAR,   // WEAR, of the whole track: FILTRE encoder 8
                     GR_EVERY };
static_assert(GR_EVERY <= 16, "the places of Engine::grain and the refs' stride");
constexpr float kGeneDefaults[GR_EVERY - GN_ON] = {0.f, genes::kSpeedOne, 0.f, 0.f, 0.3f, 0.f, 0.f, 0.f};
inline bool grainSwitch(int g) { return g == GR_ON || g == GN_ON; }
inline float grainDefault(int g) {
	return g >= 0 && g < GR_COUNT ? kGrainDefaults[g] : (g >= GN_ON && g < GR_EVERY ? kGeneDefaults[g - GN_ON] : 0.f);
}
/// The state of a track's deformations; their lines (COMB, WOW: 2 x 2 x
/// kDeformBuf) are in Engine::deformMem, allocated with the engine.
struct DeformState {
	float hold[2] = {};
	float count = 0.f;
	double ringPh = 0.0, wowPh = 0.0;
	int combPos = 0, wowPos = 0;
	float wowMix = 0.f, wowAmt = 0.f;  // WOW comes and goes over 5 ms (it moved the track 12 ms at once), its last depth
	int wowFresh = 0;                  // samples in its line since the deformations woke
};
/// 2^(n/12), n semitones: worked out once (it was at every sample of a track transposed).
struct SemiTable {
	double v[97];  // -32 .. +64: TRANSPOSE and a pad of KEYS
	SemiTable() {
		for (int n = -32; n <= 64; n++)
			v[n + 32] = std::pow(2.0, n / 12.0);
	}
};
inline const SemiTable kSemiTable;
inline double semiRatio(int n) { return n >= -32 && n <= 64 ? kSemiTable.v[n + 32] : std::pow(2.0, n / 12.0); }
/// fmod(x, m), without the division where its answer is known exactly (as readFrom()).
inline double modTake(double x, double m) { return x > -m && x < m ? x : (x >= m && x < 2.0 * m ? x - m : std::fmod(x, m)); }
constexpr int kGrainsMax = 24;  // grains a track at once
/// (lot 0812C live, ANALYSE_0712 D5) A budget for the whole machine: 64 grains
/// at once over its eight tracks (it was 24 a track, 192: eight tracks of
/// GRAINS at the top took 61 % of a core in one module, more than a thread
/// can give with the rest of the rack). With one or two tracks in GRAINS
/// nothing changes; from three, each has its share (64 / tracks), the cloud
/// thinner, its level kept (the 1 / sqrt of the grains that can sound).
constexpr int kGrainsBudget = 64;
struct Grain1 {
	double pos = 0.0, inc = 0.0;
	int age = 0, len = 0;
	float gl = 0.f, gr = 0.f;
	bool on = false;
};
// (lot 0812E inserts, CPU) powF of core/FastMathD.hpp: the library's float in
// 10 ns instead of 75 (both read at every sample of every track in GRAINS).
inline float grainSizeSeconds(float x) { return 0.01f * fastd::powF(50.f, x < 0.f ? 0.f : (x > 1.f ? 1.f : x)); }
inline float grainDensityHz(float x) { return 0.5f * fastd::powF(160.f, x < 0.f ? 0.f : (x > 1.f ? 1.f : x)); }
/// (2026-11-13, ultime) The onsets' analysis: a hop of frames, the shortest slice.
constexpr int kOnsetHop = 256;
constexpr double kOnsetMinSeconds = 0.06;
/// (2026-11-05, son) The grains of PITCH keeps: 80 ms.
constexpr double kGrainSeconds = 0.08;

struct Engine {
	// Context, set by the module before each sample.
	float sr = 48000.f;
	float bpm = 120.f;
	bool running = false;

	std::vector<int16_t> buffer[kBuffers];
	int cap = 0;  // frames per buffer
	Track track[kTracks];
	int spareBuf = kTracks, ringBuf = kTracks + 1;
	Take spareTake;  // what the spare holds (for Undo)
	// (lot1512 resample, nuit) AUDIO UNDO: the takes the spare held before,
	// oldest first (atticPush), each in a buffer of its own; Undo finds them
	// (restoreTake). UNDO at 1 (the default): never used, nothing made.
	struct AtticEntry {
		int buf = -1;
		Take take;
	};
	AtticEntry attic[kAttic];
	std::atomic<int> atticCount{0};
	std::atomic<std::vector<int16_t>*> atticReserve{nullptr};  // made by the UI thread (serviceBuffers)
	std::atomic<std::vector<int16_t>*> atticSpent{nullptr};    // the empty vector handed back
	/// The loops the last User entry replaced, a place a track: Undo finds them
	/// (restoreTake); the next entry gives them to the UI thread (load).
	struct UserOut {
		int buf = -1;
		Take take;
		bool on = false;  // an entry came
	};
	UserOut userOut[kTracks];
	int undoLevels() const { return 1 + std::max(0, std::min(kAttic, ki(pUndo))); }
	/// A buffer nobody holds (a track, the spare, the ring, the attic): -1 none.
	int unheldBuffer() const {
		bool held[kBuffers] = {};
		for (int t = 0; t < kTracks; t++)
			held[track[t].buf] = true;
		held[spareBuf] = held[ringBuf] = true;
		for (int i = 0; i < atticCount.load(std::memory_order_relaxed); i++)
			held[attic[i].buf] = true;
		for (const UserOut& u : userOut)
			held[u.buf] = true;
		for (int i = 0; i < kBuffers; i++)
			if (!held[i])
				return i;
		return -1;
	}
	/// Audio thread, before the spare is given away or written: what it holds
	/// goes up to the attic (UNDO > 1), the spare gets a buffer of its own (the
	/// UI's reserve, or the oldest take kept, given up). `full`: the new spare
	/// must hold a buffer (it will be written); a file's load brings its own.
	void atticPush(bool full = true) {
		const int levels = undoLevels();
		int n = atticCount.load(std::memory_order_relaxed);
		if (levels <= 1 || spareTake.gen == 0 || buffer[spareBuf].empty())
			return;
		int nb = -1;
		if (n < levels - 1) {
			int u = unheldBuffer();
			if (u >= 0) {
				if (!buffer[u].empty() || !full)
					nb = u;
				else if (!lazy) {
					buffer[u].assign(static_cast<size_t>(cap) * 2, 0);  // the tests' rigs: made here
					nb = u;
				}
				else if (!atticSpent.load(std::memory_order_acquire)) {
					if (std::vector<int16_t>* r = atticReserve.exchange(nullptr, std::memory_order_acq_rel)) {
						buffer[u].swap(*r);
						atticSpent.store(r, std::memory_order_release);  // the UI frees the empty vector
						nb = u;
					}
				}
			}
		}
		if (nb < 0 && n > 0 && (!full || !buffer[attic[0].buf].empty())) {  // the oldest take kept gives its buffer up
			nb = attic[0].buf;
			for (int i = 1; i < n; i++)
				attic[i - 1] = attic[i];
			n--;
		}
		if (nb < 0)
			return;  // nothing to put it in: lost, as before
		attic[n].buf = spareBuf;
		attic[n].take = spareTake;
		atticCount.store(n + 1, std::memory_order_relaxed);
		spareBuf = nb;
		spareTake = Take{};
	}
	float knob[kParamCount] = {};
	bool solo[kTracks] = {};
	int selected = 0;
	uint32_t genCounter = 0;
	int64_t tick = 0;
	bool tickSeen = false;
	int sinceTick = 0;  // samples since the last tick
	double straight = -1.0;  // Core's position without the swing nor the GROOVE, in ticks, set before each tick (< 0: unknown)
	double barLate = 0.0;    // how far behind it the last bar line came (a NUDGE), in ticks
	double tickLate = 0.0;   // how much further behind this tick came (SWING, GROOVE): the loops follow the straight clock

	// The ring: the last frames of the source of `ringTrack()`.
	int ringSrc = -1;
	// (2026-11-05) The memory's own source: the ring records it when no
	// capture nor overdub asks for another. It follows a turn of the Source of
	// the selected track (here, the panel, an automation), never a selection.
	int memSrc = kSrcMaster;
	int memSel = 0, memSelSrc = kSrcMaster;
	// (2026-11-05) RACK NRG on SWEEP: Session's ENERGY (-1..+1) added to it.
	float rackSweep = 0.f;
	int64_t ringTotal = 0;                 // frames written since its last reset
	int64_t ringSince = 0;                 // (2026-11-05, son) ringTotal when the ring's buffer began this recording
	int64_t barAt[kMaxBars + 1] = {};      // ringTotal at the last bar lines (a ring of them)
	int barCount = 0;                      // bar lines seen since the reset
	int64_t lastBarTick = 0;

	// Capture (one at a time), overdub, a Duplicate.
	struct Capture {
		int track = -1, bars = 0;
		bool armed = false, active = false;
		int64_t startTick = 0, startTotal = 0;
		int8_t meter = 0;  // (lot2012 mesure2) the rack's meter when it started
		int src = 0;       // the source it records to its end (SOURCE turned meanwhile: the next capture's)
	} cap_;
	struct Dub {
		int track = -1;
		bool on = false, stopping = false;
		int playFrames = 0;
		int64_t written = 0;
		int last = -1;  // the last timeline frame written
		float in = 0.f;  // (v6, R2) the input's gain, ramped over 4 ms at both edges of the dub
		bool waiting = false;  // (v6, R5) armed: the first pass starts on the next bar line
		// (moteurs) A jump of the head: the frames it left out, still to come from
		// the take before (up to half the loop: written in one sample they stopped the sound).
		struct Gap {
			int at = 0, left = 0;
		} gap[4];
		int gaps = 0;
	} dub;
	int gapNow = 128;  // (moteurs) frames of a gap a sample (tests: all at once, as before)
	struct Copy {
		int src = -1, dst = -1;
		uint32_t srcGen = 0;
		int pos = 0;
	} copy;
	bool stutter = false;
	int stutterTicks = 6;
	Scratch scr;  // (reana3) SCRATCH (Scratch.hpp): one track at a time, -1 = none

	// Analysis (the peaks of each take, a little at each sample).
	float peak[kTracks][kOverview] = {};
	uint32_t anaGen[kTracks] = {};
	int anaTrack = 0, anaPos = 0;
	uint32_t anaWorking = 0;
	float anaAcc[kOverview] = {};
#ifdef PUSHRACK_APP
	uint8_t fine[kTracks][kFine] = {}, fineAcc[kFine] = {};
#endif
	// (2026-11-13, ultime) SLICES onsets: the slices' first frames in each take
	// (content frames from its first one; [kSlices] = its length), found a hop
	// at each sample on the audio thread without allocating (onsetEnv: one hop
	// a value, allocated with the engine). Valid when onsetGen == the take's gen.
	int sliceAt[kTracks][kMaxSlices + 1] = {};
	uint32_t onsetGen[kTracks] = {};
	int onsetN[kTracks] = {};  // (lot2012 recolte2) the slices the edges were found for
	std::vector<float> onsetEnv;
	// (sons2, breaks) Every hit of each take (BreakCut.hpp: first frames, in
	// order, hitAt[t][0] = 0), found with the eight edges above from the same
	// rises: what PITCH stretch plays whole, the slices a break takes to FORET.
	int hitAt[kTracks][breakcut::kMaxHits + 1] = {};
	std::vector<float> hitLog;  // the log energy of each hop (one a hop, allocated with the engine)
	int hitCount[kTracks] = {};
	int onTrack = 0, onHop = 0;
	uint32_t onWorking = 0;
	int onWorkingN = 0;
	/// (moteurs) The search over the hops, once they are all read: an edge, 128
	/// hops or a hit a sample (all of it in one sample stopped the sound).
	enum OnStage : uint8_t { ON_EDGES, ON_HITS, ON_FINE };
	OnStage onStage = ON_EDGES;
	int onEdge = 0, onPrev = 0;
	breakcut::HitPicker onPick;
	float onLast = 0.f;

	// What happened, for the surface's messages (cleared by it).
	enum Event { EV_NONE, EV_CAPTURED, EV_CAPTURE_STARTED, EV_DUB_PASS, EV_DUB_ENDED, EV_TOO_LONG, EV_COPIED, EV_DUB_STARTED };
	int event = EV_NONE, eventTrack = -1;

	float outL = 0.f, outR = 0.f;
	// (2026-11-05) What the tracks send to Core's shared reverb (A) / echo (B), volts, after the master.
	float coreAL = 0.f, coreAR = 0.f, coreBL = 0.f, coreBR = 0.f;
	float coreCL = 0.f, coreCR = 0.f, coreDL = 0.f, coreDR = 0.f;  // (v1 coherence) buses C, D
	float inLevel = 0.f;
	// (2026-12-09, lot 0812H entree) The IN jacks, whatever the source: their
	// peak (volts, about 20 dB a second down), a clip held 1.5 s (samples
	// left), a cable in IN L (set by the module). The SOURCE column shows them.
	float jackLevel = 0.f;
	int jackClip = 0;
	bool jacksCabled = false;
	// (2026-10-27) The TRACK outputs cabled, set by the module at every
	// sample: such a track leaves the mix (OUT L/R, what Core hears and sends
	// to its SPACE). All false = the sound of before.
	bool separate[kTracks] = {};
	core::SepFade sepFade[kTracks];  // (v1 coherence) a track's own jack: out of the mix over 4 ms
	// (lot1512 resample) What each track plays after its grains, filter and
	// insert, before its level, pan and mute (the sources RECOLTE T1-T8): set at
	// each sample by the tracks that sound or that somebody reads (tapWant, a
	// mask: the ring's source, a THRU track's). 0 for a track at rest.
	float tapL[kTracks] = {}, tapR[kTracks] = {};
	unsigned tapWant = 0;
	// The THRU tracks (thruMask) and the tracks they read (thruTapMask), counted
	// again with the coefficients (every 4 to 32 samples): nothing per sample at rest.
	unsigned thruMask = 0, thruTapMask = 0;
	// (lot1512 resample, nuit) The tracks another machine reads (GRAINE RES.SRC
	// REC T n, core::recolteTrackTap): set by the module, 0 = as before.
	unsigned extTapMask = 0;
	// (lot1512 resample) THRU: each THRU track's own source, fetched by the
	// module before each sample (thruOk false: nothing there), and the last
	// frames of it for its live grains (kLiveFrames a track, made with the engine).
	float thruL[kTracks] = {}, thruR[kTracks] = {};
	bool thruOk[kTracks] = {};
	int kLiveFrames = 65536, kDeformBuf = 2048;
	void prepareHistory(float rate) {
		const int frames = std::max(64, int(std::ceil(rate * (65536.0 / 48000.0))));
		if (frames == kLiveFrames) return;
		kLiveFrames = frames;
		kDeformBuf = std::max(64, int(std::ceil(rate * (4096.0 / 96000.0))));
		std::vector<float>(size_t(kTracks) * 4 * kDeformBuf).swap(deformMem);
		std::vector<float>(size_t(kTracks) * 2 * kLiveFrames).swap(liveMem);
		for (int t = 0; t < kTracks; ++t) {
			deformSt[t] = {};
			livePos[t] = 0;
		}
	}
	std::vector<float> liveMem;
	int livePos[kTracks] = {};
	bool thruOn(int t) const { return kb(pThru(t)); }
	// (r2) The rack crossfader (PushRecolte rackXfade): a gain per track on
	// top of LEVEL, gliding to its target (1 = as before, to the sample).
	// While the hand holds it (xfHold), a track that fell silent keeps its
	// gain; after, a silent track goes back to 1.
	float xfg[kTracks] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f}, xfgT[kTracks] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
	bool xfHold = false;
	float xfGlide = 0.02f;  // s for the whole travel
	float xfGain(int t) {
		float& g = xfg[t];
		if (g != xfgT[t]) {
			float step = 1.f / (xfGlide * sr);
			g += g < xfgT[t] ? std::min(step, xfgT[t] - g) : -std::min(step, g - xfgT[t]);
		}
		return g;
	}
	void xfRest(int t) {
		if (!xfHold)
			xfg[t] = xfgT[t] = 1.f;
	}
	Svf sweep;
	int coefCountdown = 0;
	// (v10 console) FILTER, RESO and SWEEP glide (15 ms) to their knob between two
	// settings of the coefficients (FILTER jumped: +27 dB, 160 mV).
	float filtSm[kTracks] = {}, resoSm[kTracks] = {}, sweepSm = 0.f;
	bool smInit = false, smMoving = false;
	float smC = 0.f, smSr = 0.f;
	// (2026-11-13, ultime) TRK INSERT: an insert per track (core/Insert.hpp, as
	// FORET's tracks: one place, after the track's filter, before its level and
	// pan). None chosen (every patch of before): nothing run, the sound of
	// before. The small engines are made with the machine; the Space Echo and
	// the house's Big on the UI thread when chosen (serviceInserts()).
	core::Insert trackIns[kTracks];
	void serviceInserts() {
		for (core::Insert& i : trackIns)
			i.serviceUi();
	}
	/// The track's insert on (l, r), when one sounds.
	void insertRun(int t, float& l, float& r) {
		core::Insert& ti = trackIns[t];
		if (!ti.sounding())
			return;
		ti.pre(l, r);
		ti.post(l, r);
		if (!std::isfinite(l) || !std::isfinite(r))
			l = r = 0.f;
	}

	// (v10 console, the PERF report: 119 MB for an empty RECOLTE) `lazy`: only
	// the ring and the spare are made at once; a track's buffer comes with its
	// first take (the ring or the spare it is given), and the spare a rotation
	// leaves empty is filled from `reserve`, a buffer the UI thread keeps ready
	// (serviceBuffers(), each frame). 37 MB instead of 123 MB at the start.
	// Not lazy (the tests' rigs, no UI thread): every buffer at once, as before.
	std::atomic<std::vector<int16_t>*> reserve{nullptr};
	std::atomic<std::vector<int16_t>*> spent{nullptr};  // the empty vector handed back
	bool lazy = false;
	~Engine() {
		delete reserve.exchange(nullptr);
		delete spent.exchange(nullptr);
		delete atticReserve.exchange(nullptr);  // (lot1512 resample, nuit)
		delete atticSpent.exchange(nullptr);
	}
	Engine(const Engine&) = delete;
	Engine& operator=(const Engine&) = delete;
	/// UI thread, each frame: a buffer ready for the next spare, the spent one freed.
	void serviceBuffers() {
		if (!lazy)
			return;
		delete spent.exchange(nullptr, std::memory_order_acq_rel);
		// (lot1512 resample, nuit) AUDIO UNDO turned up: one buffer ready for the attic.
		delete atticSpent.exchange(nullptr, std::memory_order_acq_rel);
		if (atticCount.load(std::memory_order_relaxed) < undoLevels() - 1 && !atticReserve.load(std::memory_order_acquire)) {
			auto* v = new std::vector<int16_t>(static_cast<size_t>(cap) * 2, 0);
			std::vector<int16_t>* none = nullptr;
			if (!atticReserve.compare_exchange_strong(none, v, std::memory_order_acq_rel))
				delete v;
		}
		if (!reserve.load(std::memory_order_acquire)) {
			auto* v = new std::vector<int16_t>(static_cast<size_t>(cap) * 2, 0);
			std::vector<int16_t>* none = nullptr;
			if (!reserve.compare_exchange_strong(none, v, std::memory_order_acq_rel))
				delete v;
		}
	}
	/// Audio thread: an empty spare takes the reserve (a swap, nothing allocated).
	void fillSpare() {
		if (!buffer[spareBuf].empty() || spent.load(std::memory_order_acquire))
			return;
		std::vector<int16_t>* r = reserve.exchange(nullptr, std::memory_order_acq_rel);
		if (!r)
			return;
		buffer[spareBuf].swap(*r);
		spent.store(r, std::memory_order_release);  // the UI frees the empty vector
	}
	/// The spare can be written (a capture, a dub, a Duplicate need it).
	bool spareReady() {
		fillSpare();
		return !buffer[spareBuf].empty();
	}

	explicit Engine(int framesPerBuffer = kDefaultFrames, bool lazyBuffers = false) {
		cap = std::max(1024, framesPerBuffer);
		lazy = lazyBuffers;
		for (int i = 0; i < kTracks + 2; i++)  // (lot1512 resample, nuit) the attic's: when UNDO asks them
			if (!lazy || i == spareBuf || i == ringBuf)
				buffer[i].assign(static_cast<size_t>(cap) * 2, 0);
		// (2026-11-13, ultime) (2026-12-11, long WAV) for the longest file too: 250 KB.
		onsetEnv.assign(static_cast<size_t>(std::max(cap, kMaxFileFrames + filePadFrames(192000.f)) / kOnsetHop + 2), 0.f);
		deformMem.assign(static_cast<size_t>(kTracks) * 4 * kDeformBuf, 0.f);
		hitLog.assign(onsetEnv.size(), 0.f);  // (sons2, breaks)
		liveMem.assign(static_cast<size_t>(kTracks) * kLiveFrames * 2, 0.f);  // THRU grain history
		for (int t = 0; t < kTracks; t++) {
			track[t].buf = t;
			userOut[t].buf = kTracks + 2 + kAttic + t;
		}
		for (int t = 0; t < kTracks; t++)  // (r1) GRAINS: off
			for (int g = 0; g < GR_EVERY; g++)
				grain[t][g] = grainDefault(g);
		for (int i = 0; i < kParamCount; i++)
			knob[i] = param(i).def;
		for (int t = 0; t < kTracks; t++)
			knob[pT(t, T_SOURCE)] = static_cast<float>(kSrcMasterMinus);  // (2026-11-05) wave 3: MASTER without RECOLTE
		ringSrc = kSrcMasterMinus;  // the selected track's: the ring records from the first sample
		memSrc = memSelSrc = kSrcMasterMinus;
	}

	// --- knobs ---------------------------------------------------------------------
	float kv(int id) const { return knob[id]; }
	int ki(int id) const { return static_cast<int>(std::lround(knob[id])); }
	bool kb(int id) const { return knob[id] > 0.5f; }
	int sourceOf(int t) const { return std::max(0, std::min(kSources - 1, ki(pT(t, T_SOURCE)))); }
	bool half(int t) const { return kb(pT(t, T_HALF)); }
	bool rev(int t) const { return kb(pT(t, T_REV)); }
	bool anySolo() const {
		for (bool s : solo)
			if (s)
				return true;
		return false;
	}
	bool audible(int t) const { return !kb(pT(t, T_MUTE)) && (!anySolo() || solo[t]); }

	// --- lengths -------------------------------------------------------------------
	/// Frames of one bar of take `t` (as it was recorded).
	double takeBarFrames(int t) const {
		const Take& k = track[t].take;
		return k.recBars > 0 ? static_cast<double>(k.frames) / k.recBars : framesPerBar(bpm, sr) * barmap::steps(k.meter) / 16.0;
	}
	/// The timeline: frames of the take played over `bars`.
	double playFrames(int t) const { return takeBarFrames(t) * track[t].bars; }
	/// (corr flux F9) The tempo the take was played at (its bars at its rate).
	double takeBpm(int t) const {
		const double fpb = takeBarFrames(t);
		return fpb > 0.0 ? 240.0 * track[t].take.recRate / fpb * barSteps(t) / 16.0 : bpm;  // a bar of its meter
	}
	/// (corr flux F9) An IN take that plays at "keeps IN" now.
	bool inKeeps(int t) const {
		const Track& tr = track[t];
		return tr.take.fromIn && !tr.take.empty() && ki(pPitch(t)) == 0 && tr.inKeepsGen == tr.take.gen;
	}
	/// (corr flux F9) The take's IN mark (the patch's "i" line, the UI thread before it plays).
	void setFromIn(int t, bool on) { track[t].take.fromIn = on; }
	void setMake(int t, float g) { track[t].take.make = std::isfinite(g) ? std::max(1.f, std::min(4.f, g)) : 1.f; }
	float makeNow = 1.f;  // the module's: what a take of the master loses on its way back, now
	/// What a source is worth in the mix: the master's as it was heard, the others as they are.
	float makeOf(int src) const { return src == kSrcMaster || src == kSrcMasterMinus ? makeNow : 1.f; }
	float roof = 1.f;     // the output's ceiling: the loudest of those that play, so that they are not bent
	/// (lot2012 mesure2) The sixteenths of a bar of take `t` (its meter's: 16 in 4/4).
	int barSteps(int t) const { return barmap::steps(track[t].take.meter); }
	int cycleTicks(int t) const { return track[t].bars * barSteps(t) * (core::kPPQN / 4) * (half(t) ? 2 : 1); }
	/// (lot2012 mesure2) Frames of a bar of the rack's meter at the tempo now (4/4: framesPerBar).
	double meterBarFrames() const { return framesPerBar(bpm, sr) * core::meter::stepsPerBar() / 16.0; }
	double samplesPerTick() const { return sr * 60.0 / (std::max(1.f, bpm) * core::kPPQN); }
	/// Bars that fit a buffer at the tempo now.
	int barsThatFit() const {
		double fpb = meterBarFrames();  // (lot2012 mesure2)
		int n = 0;
		for (int b = 1; b <= kMaxBars; b++)  // (lot 1212, longueurs) every bar, no more 1 2 4 8 16
			if (b * fpb <= cap)
				n = b;
		return n;
	}
	bool fits(int bars) const { return bars * meterBarFrames() <= cap; }  // (lot2012 mesure2) bars of the rack's meter

	// --- reading ---------------------------------------------------------------------
	/// One frame of take `t` at content position `pos` (frames, any value: it
	/// wraps over the take), interpolated.
	/// `inc`: the speed it is read at (frames a sample; 1 = its own).
	void readTake(int t, double pos, float& l, float& r, double inc = 1.0) const { readFrom(track[t].take, track[t].buf, pos, l, r, inc); }
	/// (v10) Take `k` of buffer `bi` at `pos` (readTake's, the buffer given).
	void readFrom(const Take& k, int bi, double pos, float& l, float& r, double inc = 1.0) const {
		if (k.empty()) {
			l = r = 0.f;
			return;
		}
		// (lot 0812E inserts, CPU) fmod (x87 on MinGW, at every read of every
		// grain) skipped where its answer is known exactly: pos itself inside
		// the take or less than a take under it, pos - frames (exact) one take on.
		const double frames = static_cast<double>(k.frames);
		double f = pos > -frames && pos < frames ? pos : (pos >= frames && pos < 2.0 * frames ? pos - frames : std::fmod(pos, frames));
		if (f < 0.0)
			f += k.frames;
		if (f >= k.frames)  // (v10) a tiny negative f + frames rounds to frames: one past the end
			f = 0.0;
		int i = static_cast<int>(f);
		float x = static_cast<float>(f - i);
		// (2026-11-05, son) Hermite on four frames (the loop wraps around them):
		// the highs stay at every speed (the linear read dulled them).
		int n = k.frames;
		// (lot 29) Another speed than its own (TRANSPOSE, KEYS, a tempo 2 % away): a band-limited read.
		// Hermite folded what passes 24 kHz: a saw an octave up came with 11 % of partials of its own.
		const double a = std::fabs(inc);
		if ((a > 1.02 || a < 0.98) && a > 1e-3 && n > 256) {
			sincRead(k, bi, i, x, static_cast<float>(a > 1.0 ? 1.0 / std::min(a, 5.0) : 1.0), l, r);
			return;
		}
		// (lot 29) before its first frame, the one that led to it when it is kept (the junction's), not
		// the last of the loop: a corner of one sample at every turn, on a pad 50 dB under it
		int i0 = i - 1 < 0 ? (k.pre >= 19 ? -1 : n - 1) : i - 1, i2 = i + 1 >= n ? i + 1 - n : i + 1, i3 = i + 2 >= n ? i + 2 - n : i + 2;
		if (i3 < 0)
			i3 = 0;
		hermiteBuf(bi, k.start + i0, k.start + i, k.start + i2, k.start + i3, x, l, r, wrapOf(k));
	}
	/// (lot 29) Take `k` at frame `i` + `x` through a windowed sinc cut at `fc` of its band.
	__attribute__((noinline)) void sincRead(const Take& k, int bi, int i, float x, float fc, float& l, float& r) const {
		const int16_t* b = buffer[bi].data();
		const int n = k.frames, wrap = wrapOf(k);
		const float half = static_cast<float>(SincTable::kZ) / fc;
		const int from = -static_cast<int>(half - x), to = static_cast<int>(half + x);
		const float scale = fc * static_cast<float>(SincTable::kRes);
		float sl = 0.f, sr2 = 0.f, sum = 0.f;
		int at = i + from;
		at = at < 0 && k.pre <= 45 ? at + n : at;  // the frames that led to the first one, when kept
		for (int j = from; j <= to; j++, at++) {
			if (at >= n)
				at -= n;
			const float u = std::fabs(static_cast<float>(j) - x) * scale;
			const int iu = static_cast<int>(u);
			if (iu >= SincTable::kZ * SincTable::kRes)
				continue;
			const float w = kSincTable.h[iu] + (u - static_cast<float>(iu)) * (kSincTable.h[iu + 1] - kSincTable.h[iu]);
			int m = k.start + at;
			m = m >= wrap ? m - wrap : (m < 0 ? m + wrap : m);
			m = m >= wrap ? m % wrap : m;
			sl += w * static_cast<float>(b[static_cast<size_t>(m) * 2]);
			sr2 += w * static_cast<float>(b[static_cast<size_t>(m) * 2 + 1]);
			sum += w;
		}
		const float g = sum > 1e-6f ? toVolts(1) / sum : 0.f;
		l = sl * g;
		r = sr2 * g;
	}
	/// Four frames of track `t`'s buffer (absolute indices, any sign: wrapped
	/// on the buffer) read in Hermite at `x` between the second and the third.
	void hermiteAt(int t, int i0, int i1, int i2, int i3, float x, float& l, float& r) const {
		hermiteBuf(track[t].buf, i0, i1, i2, i3, x, l, r, wrapOf(track[t].take));
	}
	/// (2026-12-11, long WAV) The frames a take's positions wrap on: the
	/// buffer's `cap` (a capture, a retro take starts anywhere in the ring), a
	/// file longer than it (its own buffer, from frame 0) its own frames.
	int wrapOf(const Take& k) const { return k.frames > cap ? k.frames : cap; }
	/// The frames buffer `bi` holds (never fewer than `cap`; a file's more).
	int roomOf(int bi) const { return static_cast<int>(buffer[bi].size() / 2); }
	void hermiteBuf(int bi, int i0, int i1, int i2, int i3, float x, float& l, float& r, int wrap) const {
		const int16_t* b = buffer[bi].data();
		auto at = [&](int i, int ch) {
			int m = i % wrap;
			if (m < 0)
				m += wrap;
			return toVolts(b[static_cast<size_t>(m) * 2 + ch]);
		};
		for (int ch = 0; ch < 2; ch++) {
			float y0 = at(i0, ch), y1 = at(i1, ch), y2 = at(i2, ch), y3 = at(i3, ch);
			float c1 = 0.5f * (y2 - y0);
			float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
			float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
			(ch ? r : l) = ((c3 * x + c2) * x + c1) * x + y1;
		}
	}
	/// (2026-11-05, son) The frames before the take, `off` < 0 frames from its
	/// first one (they lead into it: off + 1 and on are the take's first frames).
	void readPre(int t, double off, float& l, float& r) const {
		const Take& k = track[t].take;
		int i = static_cast<int>(std::floor(off));
		float x = static_cast<float>(off - i);
		hermiteAt(t, k.start + i - 1, k.start + i, k.start + i + 1, k.start + i + 2, x, l, r);
	}
	/// (2026-11-05, son) The correlation (0..1) of the take's last frames and of
	/// the frames before it, over the junction: once, at the capture (a few
	/// hundred frames).
	float junctionAlike(int t) const {
		double jf = junctionFrames(t);
		if (jf <= 0.0)
			return 0.f;
		const Take& k = track[t].take;
		const int16_t* b = buffer[track[t].buf].data();
		const int wrap = wrapOf(k);
		auto mono = [&](int i) {
			int m = (k.start + i) % wrap;
			if (m < 0)
				m += wrap;
			return static_cast<double>(b[static_cast<size_t>(m) * 2]) + b[static_cast<size_t>(m) * 2 + 1];
		};
		int n = static_cast<int>(jf);
		double xy = 0.0, xx = 0.0, yy = 0.0;
		for (int i = 0; i < n; i++) {
			double x = mono(k.frames - n + i), y = mono(i - n);
			xy += x * y;
			xx += x * x;
			yy += y * y;
		}
		if (xx <= 0.0 || yy <= 0.0)
			return 0.f;
		return static_cast<float>(std::max(-0.75, std::min(1.0, xy / std::sqrt(xx * yy))));  // (lot 29) in opposite phase too: no hole
	}
	/// The length of the junction's crossfade of track `t` (frames), 0 = none:
	/// the dip of before.
	double junctionFrames(int t) const {
		const Take& k = track[t].take;
		double d = std::min({kJunctionSeconds * k.recRate, static_cast<double>(k.pre - 3), 0.25 * k.frames});
		return d >= 16.0 ? d : 0.0;
	}
	/// (v6, R4) The take of track `t` at `at` with the junction's crossfade
	/// (what the head hears), for an overdub pass to keep it.
	/// (lot 29) A take without the frames that led to it: a dip of 1.5 ms where its end meets its start,
	/// wherever it is read from (the head, the grains, the head a jump leaves: the dip was the clock's
	/// head alone, the one left behind came back whole for 3 ms).
	void takeEdge(int t, double at, float& ol, float& orr) const {
		const Take& k = track[t].take;
		if (k.joined)
			return;
		const double fr = static_cast<double>(k.frames), d = 0.0015 * k.recRate;
		double b = modTake(at, fr);
		if (b < 0.0)
			b += fr;
		const double e = std::min(b / (track[t].hardStart ? 0.2 * d : d), (fr - b) / d);
		if (e < 1.0) {
			ol *= static_cast<float>(e);
			orr *= static_cast<float>(e);
		}
	}
	void readJoined(int t, double at, float& ol, float& orr) const {
		readTake(t, at, ol, orr);
		double jf = junctionFrames(t);
		if (jf <= 0.0) {
			takeEdge(t, at, ol, orr);
			return;
		}
		const Take& k = track[t].take;
		double fr = static_cast<double>(k.frames);
		double b = modTake(at, fr);
		if (b < 0.0)
			b += fr;
		if (b > fr - jf) {
			double u = (b - (fr - jf)) / jf;
			u = u * u * (3.0 - 2.0 * u);  // (lot 29) no corner at its two ends
			float pl, pr;
			readPre(t, b - fr, pl, pr);
			float c = static_cast<float>(std::cos(1.5707963267948966 * u)), sn = static_cast<float>(std::sin(1.5707963267948966 * u));
			float norm = 1.f / std::sqrt(1.f + 2.f * k.alike * c * sn);
			c *= norm;
			sn *= norm;
			ol = ol * c + pl * sn;
			orr = orr * c + pr * sn;
		}
	}
	/// The content position of the timeline position `tl` (REV mirrors it).
	double contentOf(int t, double tl) const {
		double P = playFrames(t);
		// (lot 0812F recolte, G11) the steps first: a step that names a slice
		// plays it whatever the GEN of slices drew. No step: tl as it is.
		bool sliced = false;
		if (laneOn[t] && !track[t].ov)
			tl = laneTl(t, tl, sliced);
		if (!sliced)
			tl = orderTl(t, tl);  // (r1) the GEN of slices (off: tl as it is)
		return (rev(t) ? P - tl : tl) + startOffset(t);
	}
	// --- (lot 0812F recolte, G11) THE STEPS: sixteen per track over its loop ---------------
	// A step of the lane plays a slice (0-7) or the loop as it is (-1), with
	// flags (REV backwards, HALF half speed, STUT the STUTTER rate repeated,
	// CUT silent) and two locks (VOL, a gain 0..1; FILTER, the knob's -1..1),
	// its PROB and its COND (core::TrigCond) and SLIDE (its locks glide to the
	// next step's). Two steps in a row with the same slice and flags play it on
	// (a slice is two steps long). An empty lane (every patch of before): the
	// sound of before to the sample, nothing computed.
	bool laneOn[kTracks] = {};
	LaneStep lane[kTracks][kLaneSteps];
	bool laneFill = false;  // FILL held (Shift + Accent, the rack's): the FILL condition
	uint32_t laneRng = 0x2545F491u;
	/// The lane of track `t` was edited: is anything in it.
	// (lot1512 resample, nuit) A step of track t plays another track (LaneStep::take): none = nothing read.
	bool laneTakes[kTracks] = {};
	void laneChanged(int t) {
		bool on = false;
		uint64_t& f = track[t].laneFired;
		laneTakes[t] = false;
		for (int k = 0; k < kLaneSteps; k++) {
			const LaneStep& s = lane[t][k];
			on = on || s.on();
			laneTakes[t] = laneTakes[t] || (s.take >= 0 && s.take != t);
			// A step written now plays at once when no dice decide it.
			if (!s.on())
				f &= ~(uint64_t(1) << k);
			else if (s.cond == core::TC_NONE && s.prob >= 100)
				f |= uint64_t(1) << k;
		}
		if (laneVary[t] > 0.f) {  // (lot 2512, machines) the steps as written until the next pass
			on = true;
			for (int k = 0; k < kLaneSteps; k++)
				heard[t][k] = lane[t][k];
		}
		laneOn[t] = on;
		if (!on) {
			track[t].laneK = -1;
			track[t].laneFired = 0;
		}
	}
	void laneClear(int t) {
		for (LaneStep& s : lane[t])
			s = LaneStep{};
		laneVary[t] = 0.f;
		laneChanged(t);
	}
	/// (lot2012 recolte2) The steps of track `t`'s lane: 16 over the loop (GRID
	/// LOOP, as before), or 16 a bar (GRID BAR), 64 at most.
	/// (lot2012 mesure2) A bar of the take's meter a bar (12 in 3/4, 24 in 12/8; eighths when
	/// that passes 64: 12/8 over 4 bars = 48); GRID LOOP: a bar's steps over the loop.
	int laneN(int t) const {
		const int bs = barSteps(t), b = std::max(1, track[t].bars);
		if (bs == 16)  // 4/4: as before
			return kb(pGrid(t)) ? std::max(kLaneLoopSteps, std::min(kLaneSteps, 16 * b)) : kLaneLoopSteps;
		if (!kb(pGrid(t)))
			return bs;
		return bs * b <= kLaneSteps ? bs * b : (bs / 2) * b <= kLaneSteps ? (bs / 2) * b : kLaneSteps;
	}
	double laneLen(int t) const { return playFrames(t) / laneN(t); }
	int laneStepAt(int t, double tl) const {
		double L = laneLen(t);
		int n = laneN(t);
		int k = L > 0.0 ? static_cast<int>(tl / L) : 0;
		return k < 0 ? 0 : (k >= n ? n - 1 : k);
	}
	// (lot 2512, machines) VARY of a track: its steps change by themselves. One pass in four is
	// the steps as written; the three others move away from them, further each time (a slice of
	// the same place in another beat, a repeat, a reversal, a hole off the beat), then home.
	// The dice are the pass's: the same pass is always the same cuts. 0 = the steps as written,
	// to the sample; on a lane with no step the loop itself is cut so.
	float laneVary[kTracks] = {};
	LaneStep heard[kTracks][kLaneSteps];  // what plays while VARY is up
	const LaneStep& ls(int t, int k) const { return laneVary[t] > 0.f ? heard[t][k] : lane[t][k]; }
	void setVary(int t, float v) {
		laneVary[t] = v > 0.f ? std::min(v, 1.f) : 0.f;
		laneChanged(t);
	}
	/// Step `k` of track `t` as pass `pass` plays it.
	void laneHear(int t, int k, int64_t pass) {
		LaneStep s = lane[t][k];
		const int away = static_cast<int>(pass & 3), n = laneN(t), N = nSl(t);
		uint32_t h = static_cast<uint32_t>(pass) * 0x9E3779B1u ^ static_cast<uint32_t>(t + 1) * 0x85EBCA6Bu ^ static_cast<uint32_t>(k + 1) * 0xC2B2AE35u;
		h ^= h >> 15;
		h *= 0x2C1B3C6Du;
		h ^= h >> 12;
		h *= 0x297A2D39u;
		h ^= h >> 15;
		const float roll = static_cast<float>(h & 0xFFFFu) / 65536.f;
		const bool beat = k % 4 == 0;
		if (away && k > 0 && s.take < 0 && roll < laneVary[t] * (beat ? 0.16f : 0.28f) * static_cast<float>(1 + away) / 2.f) {
			const uint32_t kind = (h >> 16) & 31u;
			const int own = s.slice >= 0 ? s.slice : std::min(N - 1, k * N / std::max(1, n));
			if (kind < 15u)  // the same place of another beat
				s.slice = static_cast<int8_t>((own + std::max(1, N / 4) * static_cast<int>(1u + ((h >> 21) % 3u))) % std::max(1, N));
			else if (kind < 22u) {
				s.slice = static_cast<int8_t>(own);
				s.flags = static_cast<uint8_t>((s.flags & ~LF_CUT) | LF_STUT);
			}
			else if (kind < 27u) {
				s.slice = static_cast<int8_t>(own);
				s.flags = static_cast<uint8_t>(s.flags ^ LF_REV);
			}
			else if (beat || kind < 29u) {
				s.slice = static_cast<int8_t>(own);
				s.flags = static_cast<uint8_t>(s.flags ^ LF_HALF);
			}
			else
				s.flags = static_cast<uint8_t>(s.flags ^ LF_CUT);
		}
		heard[t][k] = s;
	}
	/// Step `k` plays on this pass (its PROB and COND as drawn when it began).
	bool laneFires(int t, int k) const { return ls(t, k).on() && ((track[t].laneFired >> k) & 1u); }  // (64 bits)
	/// Step `k` changes what the head reads (a slice, REV, HALF, STUT).
	bool laneMoves(int t, int k) const { return laneFires(t, k) && ls(t, k).moves(); }
	bool laneSameRun(int t, int a, int b) const {
		const LaneStep &x = ls(t, a), &y = ls(t, b);
		return x.slice >= 0 && x.slice == y.slice && x.flags == y.flags && !x.part && !y.part && laneFires(t, a) && laneFires(t, b);
	}
	/// The STUTTER length on track `t`'s timeline (frames).
	double laneStutLen(int t) const {
		int s = std::max(0, std::min(7, ki(pG(G_STUT))));
		return std::max(16.0, static_cast<double>(core::kRepeatRateTicks[s]) / std::max(1, cycleTicks(t)) * playFrames(t));
	}
	/// The timeline position the steps play at `tl`; `sliced`: a step names a slice.
	double laneTl(int t, double tl, bool& sliced) const {
		int k = laneStepAt(t, tl);
		if (!laneMoves(t, k))
			return tl;
		const LaneStep& s = ls(t, k);
		double L = laneLen(t);
		int r = k, e = k;
		while (r > 0 && laneSameRun(t, r - 1, k))
			r--;
		while (e < laneN(t) - 1 && s.slice >= 0 && !s.part && !ls(t, e + 1).part && ls(t, e + 1).slice == s.slice && ls(t, e + 1).flags == s.flags && ls(t, e + 1).on())
			e++;
		double x = tl - r * L, span = (e - r + 1) * L;
		if (s.flags & LF_HALF) {
			x *= 0.5;
			span *= 0.5;
		}
		if (s.flags & LF_STUT) {
			double sl = laneStutLen(t);
			if (sl < span) {
				x = std::fmod(x, sl);
				span = sl;
			}
		}
		if (s.flags & LF_REV)
			x = span - x;
		sliced = s.slice >= 0;
		return (sliced ? sliceTl(t, s.slice) + (s.part ? (s.part - 1) * 0.25 * L : 0.0) : r * L) + x;
	}
	/// (lot 29) Step `s` plays what step `q` of the lane holds (`quarters`: of a step further on),
	/// whatever SLICES says: its slice and its PART.
	void lanePlace(int t, LaneStep& s, int q, int quarters = 0) const {
		const int n = laneN(t), N = nSl(t), at = std::min(N - 1, q * N / n);
		s.slice = static_cast<int8_t>(at);
		s.part = static_cast<uint8_t>(1 + ((q * N - at * n) * 4 + N / 2) / N + quarters);
	}
	/// (lot 29) Does what the take holds from `pos` on (read by `inc`) start with an attack: three
	/// times the peak of the millisecond before it, within 4 ms? Its first instant must be heard.
	__attribute__((noinline)) bool attackAt(int t, double pos, double inc) const {
		const Take& k = track[t].take;
		if (k.empty())
			return false;
		const int16_t* b = buffer[track[t].buf].data();
		const int wrap = wrapOf(k);
		auto peak = [&](double from, int n) {
			int top = 0;
			for (int i = 0; i < n; i++) {
				double f = std::fmod(from + i * 2.0 * inc, static_cast<double>(k.frames));
				if (f < 0.0)
					f += k.frames;
				const size_t at = static_cast<size_t>((k.start + static_cast<int>(f)) % wrap) * 2;
				top = std::max(top, std::max(std::abs(static_cast<int>(b[at])), std::abs(static_cast<int>(b[at + 1]))));
			}
			return top;
		};
		const int ms = std::max(8, static_cast<int>(0.0005 * k.recRate));  // every other frame: 1 ms
		const int before = peak(pos - 2.0 * ms * inc, ms), after = peak(pos, 4 * ms);
		return after > 3 * before && after > 60;
	}
	/// (lot 29) After a jump of the hand (a slice, a repeat, the loop back): an attack there comes in
	/// whole under the crossfade (its first 4 ms were 4 to 6 dB down).
	void hardIn(int t) {
		Track& tr = track[t];
		const bool hard = attackAt(t, contentOf(t, timeline(t)), stepOf(t));
		tr.ovIn = (hard ? 0.0003 : 0.0015) * tr.take.recRate;
		if (tr.xfBuf >= 0)
			return;
		if (hard) {
			tr.xfRise = std::max(4, static_cast<int>(0.0004f * sr));
			tr.xfAlike = 0.f;
		}
		else if (tr.xfLeft > 0) {  // from the head that goes on to this one, at equal level (XFADE long)
			tr.ovIn = 0.0;
			tr.xfRise = tr.xfLen;
			tr.xfAlike = headsAlike(t, tr.xfPos, tr.xfStep, contentOf(t, timeline(t)), tr.xfLen);
		}
	}
	/// (lot 29) How alike (-0.75..1) what plays on from `a` and what comes in at `b` are over the `n`
	/// samples of their crossfade: two basses in opposite phase left a hole of 10 dB between them.
	__attribute__((noinline)) float headsAlike(int t, double a, double inc, double b, int n) const {
		const Take& k = track[t].take;
		const int16_t* d = buffer[track[t].buf].data();
		const int wrap = wrapOf(k);
		auto mono = [&](double at) {
			double f = std::fmod(at, static_cast<double>(k.frames));
			if (f < 0.0)
				f += k.frames;
			const size_t i = static_cast<size_t>((k.start + static_cast<int>(f)) % wrap) * 2;
			return static_cast<double>(d[i]) + d[i + 1];
		};
		double xy = 0.0, xx = 1.0, yy = 1.0;
		for (int i = 0; i < n; i += 6) {
			const double x = mono(a + i * inc), y = mono(b + i * inc);
			xy += x * y;
			xx += x * x;
			yy += y * y;
		}
		return static_cast<float>(std::max(-0.75, std::min(1.0, xy / std::sqrt(xx * yy))));
	}
	/// (lot 29) A take without the frames before it (a file) that starts near silence, then hits.
	bool hardFirst(int t) const {
		const Take& k = track[t].take;
		const int16_t* b = buffer[track[t].buf].data();
		const int wrap = wrapOf(k), n = std::min(k.frames, static_cast<int>(0.004 * k.recRate));
		int first = 0, top = 0;
		for (int i = 0; i < n; i++) {
			const size_t at = static_cast<size_t>((k.start + i) % wrap) * 2;
			const int v = std::max(std::abs(static_cast<int>(b[at])), std::abs(static_cast<int>(b[at + 1])));
			first = i < 3 ? std::max(first, v) : first;
			top = std::max(top, v);
		}
		return top > 60 && first * 6 < top;
	}
	/// (lot 29) The cuts' seams: where the head jumps (another slice, a repeat, the loop's end cut
	/// short), what played goes on under the new place and fades out; the new one comes in over 0.4 ms
	/// when it is an attack, over 4 ms (equal power) when it is a sound that lasts. Where the content
	/// goes on (slice 3 after slice 2), nothing. Before: a hole of 3 ms at each step edge.
	void seamLook(int t, double pos, double step, bool heads) {
		Track& tr = track[t];
		if (!tr.seamOn || tr.seamGen != tr.take.gen || (tr.xfLeft > 0 && tr.xfBuf >= 0)) {
			tr.seamOn = true;
			tr.seamGen = tr.take.gen;
			tr.seamInc = step;
			tr.seamPos = pos;
			return;
		}
		const double fr = static_cast<double>(tr.take.frames);
		double d = pos - tr.seamPos;
		d -= fr * std::floor(d / fr + 0.5);
		if (std::fabs(d) <= 4.0 * std::max(1.0, std::fabs(step))) {
			tr.seamInc = d;
			tr.seamPos = pos;
			return;
		}
		if (heads) {
			tr.xfBuf = -1;
			tr.xfPos = tr.seamPos + tr.seamInc;
			tr.xfStep = tr.seamInc;
			if (tr.grainsOn) {  // PITCH keeps: the grain most heard goes on; the new ones start here
				const int G = std::max(64, static_cast<int>(kGrainSeconds * sr));
				const int g = std::abs(tr.grainAge[0] - G / 2) <= std::abs(tr.grainAge[1] - G / 2) ? 0 : 1;
				tr.xfPos = tr.grainStart[g] + tr.grainNat * tr.grainAge[g];
				tr.xfStep = tr.grainNat;
				tr.grainsOn = false;
			}
			const bool hard = attackAt(t, pos, tr.seamInc);
			tr.xfRise = std::max(4, static_cast<int>((hard ? 0.0004f : 0.008f) * sr));
			tr.xfLen = std::max(8, static_cast<int>((hard ? 0.0015f : 0.008f) * sr));
			tr.xfLeft = tr.xfLen;
			tr.xfAlike = hard ? 0.f : headsAlike(t, tr.xfPos, tr.xfStep, pos, tr.xfLen);
		}
		tr.seamPos = pos;
	}
	/// (lot1512 resample, nuit) TAKE of a step: the step of track `t` at `tl`
	/// names another track: that track's take at the same step (its SLICE when
	/// the step names one), at its own speed. Its own sound otherwise (untouched).
	__attribute__((noinline)) void stepTake(int t, double tl, float& l, float& r) const {
		const int k = laneStepAt(t, tl);
		const LaneStep& st = ls(t, k);
		const int s = st.take;
		if (s < 0 || s >= kTracks || s == t || !laneFires(t, k) || track[s].take.empty())
			return;
		const double Ps = playFrames(s);
		if (Ps <= 1.0)
			return;
		const double ratio = stepOf(s) / std::max(1e-9, std::fabs(stepOf(t)));
		const double x = (tl - k * laneLen(t)) * std::fabs(ratio);
		double ss = std::fmod((st.slice >= 0 ? sliceTl(s, st.slice) : k * laneLen(s)) + x, Ps);
		if (ss < 0.0)
			ss += Ps;
		readTake(s, (rev(s) ? Ps - ss : ss) + startOffset(s), l, r);
	}
	/// A seam at the edge before step `j` (0..16): the head jumps there.
	bool laneSeam(int t, int j) const {
		const int n = laneN(t);
		int a = (j + n - 1) % n, b = j % n;
		if (!laneMoves(t, a) && !laneMoves(t, b))
			return false;
		return j % n == 0 || !laneSameRun(t, a, b);
	}
	/// Frames from `tl` to the nearest seam of the steps (a dip of 1.5 ms there).
	double laneEdge(int t, double tl) const {
		int k = laneStepAt(t, tl);
		double L = laneLen(t), off = tl - k * L, d = 1e30;
		if (laneSeam(t, k))
			d = off;
		if (laneSeam(t, k + 1))
			d = std::min(d, L - off);
		const LaneStep& s = ls(t, k);
		if (laneFires(t, k) && (s.flags & LF_STUT)) {
			// The repeats inside the run (laneTl's: from the run's first step).
			int r = k;
			while (r > 0 && laneSameRun(t, r - 1, k))
				r--;
			double half = (s.flags & LF_HALF) ? 2.0 : 1.0;
			double sl = laneStutLen(t) * half;  // in timeline frames
			double u = std::fmod(tl - r * L, sl);
			d = std::min({d, u, sl - u});
		}
		return d;
	}
	/// Each sample of a playing track whose lane has steps: a step begins and
	/// the next one is drawn (its PROB and COND, once a pass: a step ahead, so
	/// that the seam between them is known on both sides), the gain of CUT /
	/// VOL glides.
	void laneSample(int t) {
		Track& tr = track[t];
		int k = laneStepAt(t, tr.phase * playFrames(t));
		if (k != tr.laneK) {
			int64_t c = std::max(1, cycleTicks(t));
			int64_t pass = tick >= tr.startTick ? (tick - tr.startTick) / c : 0;
			const int n = laneN(t);
			if (laneVary[t] > 0.f) {  // (lot 2512, machines) the pass's cuts: at its first step, the next one's first a step ahead
				if (tr.laneK < 0 || k == 0)
					for (int j = tr.laneK < 0 ? 0 : 1; j < n; j++)
						laneHear(t, j, pass);
				if (k == n - 1)
					laneHear(t, 0, pass + 1);
			}
			if (tr.laneK < 0)
				laneDraw(t, k, pass);  // the first step of a start
			tr.laneK = k;
			laneDraw(t, (k + 1) % n, k == n - 1 ? pass + 1 : pass, c / n);
		}
		float target = laneLock(t, true, 1.f);
		const float add = laneLock(t, true, 0.f, true);
		tr.laneAdd += std::max(-1.f / (0.002f * sr), std::min(1.f / (0.002f * sr), add - tr.laneAdd));
		const float slow = 1.f / (0.002f * sr);
		if (target <= tr.laneG)
			tr.laneUp = 0.f;
		else if (tr.laneUp <= 0.f)  // (lot 29) out of a CUT onto an attack: whole
			tr.laneUp = tr.laneG < 0.05f && attackAt(t, contentOf(t, timeline(t)), stepOf(t)) ? 1.f / (0.0004f * sr) : slow;
		const float rate = target > tr.laneG ? tr.laneUp : slow;
		tr.laneG += tr.laneG < target ? std::min(rate, target - tr.laneG) : -std::min(rate, tr.laneG - target);
	}
	/// Step `k` of track `t` on pass `pass`: it plays or not (PROB, COND).
	void laneDraw(int t, int k, int64_t pass, int64_t ahead = 0) {
		Track& tr = track[t];
		core::lapIs(cycleTicks(t), ahead);  // (corrjeu) LAST
		const LaneStep& s = ls(t, k);
		bool fire = s.on();
		if (fire && s.cond != core::TC_NONE) {
			bool nei = t > 0 ? lanePre[t - 1] : false;
			fire = core::trigCondPasses(s.cond, pass, laneFill, lanePre[t], nei);
		}
		if (fire && s.prob < 100) {
			laneRng ^= laneRng << 13;
			laneRng ^= laneRng >> 17;
			laneRng ^= laneRng << 5;
			fire = static_cast<int>((laneRng >> 8) % 100u) < s.prob;
		}
		if (s.on() && (s.cond != core::TC_NONE || s.prob < 100) && !core::trigCondReadsOthers(s.cond))
			lanePre[t] = fire;
		if (fire)
			tr.laneFired |= uint64_t(1) << k;
		else
			tr.laneFired &= ~(uint64_t(1) << k);
	}
	/// The lock of the step playing on track `t`: VOL (`vol`, CUT = 0) or
	/// FILTER, sliding to the next step's when its SLIDE says LOCK; none = `own`.
	float laneLock(int t, bool vol, float own, bool additive = false) const {
		const Track& tr = track[t];
		int k = tr.laneK;
		if (k < 0 || !laneFires(t, k))
			return own;
		const LaneStep& s = ls(t, k);
		auto valueOf = [&](const LaneStep& x, bool fires) {
			if (!fires)
				return own;
			if (vol) {
				if (x.flags & LF_CUT) return 0.f;
				if (core::hasOffset(x.vol)) return additive ? x.vol - 3.f : 1.f;
				return !additive && x.vol >= 0.f ? x.vol : own;
			}
			if (core::hasOffset(x.filt)) return 2.f * core::stepPlay((own + 1.f) * 0.5f, x.filt) - 1.f;
			return x.filt > -1.5f ? x.filt : own;
		};
		float v = valueOf(s, true);
		if (s.glide) {
			int n = (k + 1) % laneN(t);
			double L = laneLen(t), off = tr.phase * playFrames(t) - k * L;
			v = core::lockSlideAt(v, valueOf(ls(t, n), ls(t, n).on()), core::stepPhase(off, L));
		}
		return v;
	}
	bool lanePre[kTracks] = {};
	// --- (r1) GRAINS --------------------------------------------------------------------------
	/// Each track's settings (GrainCtl; 16 places, the refs' stride), its grains.
	float grain[kTracks][16] = {};
	Grain1 grains[kTracks][kGrainsMax];
	double grainClock[kTracks] = {};
	int grainCount[kTracks] = {};  // (lot 0812C live) the grains of each track sounding (last sample)
	float grainMix[kTracks] = {};  // 0 = the head, 1 = the cloud (5 ms from one to the other, as geneMix)
	/// The cloud's share of track `t` at this sample; `rest`: the track is silent (turned at once).
	float grainTurn(int t, float ramp, bool rest) {
		const float to = grainsHeard(t) ? 1.f : 0.f;
		if (grainMix[t] != to) {
			if (grainMix[t] <= 0.f) {  // on: none of the grains left from the last time, the first one now
				for (Grain1& g : grains[t])
					g.on = false;
				grainCount[t] = 0;
				if (!rest)
					grainClock[t] = 1.0;
			}
			grainMix[t] = rest ? to : (to > grainMix[t] ? std::min(to, grainMix[t] + ramp) : std::max(to, grainMix[t] - ramp));
		}
		return grainMix[t];
	}
	uint32_t grainRng = 0x1234567u;
	bool grainsHeard(int t) const { return grain[t][GR_ON] > 0.5f; }
	// --- (lot 0812H, modules) the deformations of Grain ---------------------------------------
	DeformState deformSt[kTracks];
	std::vector<float> deformMem;  // per track: COMB L, COMB R, WOW L, WOW R (kDeformBuf each)
	float* deformLine(int t, int k) { return deformMem.data() + (static_cast<size_t>(t) * 4 + static_cast<size_t>(k)) * kDeformBuf; }
	int keyRoot = 0, rootFor = -1;
	float rootHz = 261.62558f;  // Core's root (0 = C), set by the module: RING and COMB are tuned to it
	bool deformed(int t) const {
		const float* g = grain[t];
		return g[GR_CRUSH] > 0.f || g[GR_RING] > 0.f || g[GR_COMB] > 0.f || g[GR_WOW] > 0.f || deformSt[t].wowMix > 0.f;  // WOW on its way out
	}
	static float deformSoft(float v) {  // a soft clip of the comb's loop, in volts (10 V = the full scale)
		float x = v * 0.1f;
		x = x < -1.5f ? -1.5f : (x > 1.5f ? 1.5f : x);
		return 10.f * (x - x * x * x / 6.75f);
	}
	/// One sample of track `t` through its deformations (only when deformed(t)).
	void deformRun(int t, float& l, float& r) {
		DeformState& d = deformSt[t];
		const float* g = grain[t];
		float* combL = deformLine(t, 0);
		float* combR = deformLine(t, 1);
		float* wowL = deformLine(t, 2);
		float* wowR = deformLine(t, 3);
		if (rootFor != keyRoot) {  // octave 4, worked out when the root changes
			rootFor = keyRoot;
			rootHz = 261.62558f * fastd::powF(2.f, static_cast<float>(((keyRoot % 12) + 12) % 12) / 12.f);
		}
		const float wowA = g[GR_WOW], crush = g[GR_CRUSH], ring = g[GR_RING], comb = g[GR_COMB];
		{  // WOW: the delay line written as soon as one of the four is on, heard once it holds no old sound
			wowL[d.wowPos] = l;
			wowR[d.wowPos] = r;
			const int full = std::min(kDeformBuf, static_cast<int>(0.022f * sr) + 2);
			if (d.wowFresh < full)
				d.wowFresh++;
			if (wowA > 0.f)
				d.wowAmt = wowA;
			const float to = wowA > 0.f && d.wowFresh >= full ? 1.f : 0.f;
			if (d.wowMix != to) {
				const float step = 1.f / (0.005f * sr);
				d.wowMix = to > d.wowMix ? std::min(to, d.wowMix + step) : std::max(to, d.wowMix - step);
			}
			if (d.wowMix > 0.f) {
				d.wowPh += 0.7 / sr;
				d.wowPh -= std::floor(d.wowPh);
				const float ph = static_cast<float>(d.wowPh) * 6.2831853f;
				const float m = std::sin(ph) * (1.f + 0.5f * std::sin(ph * 3.3f)) / 1.5f;  // -1..1
				float dl = (0.012f + 0.010f * d.wowAmt * m) * sr;  // 2 .. 22 ms: about 8 % of pitch at the top (Grain: 12)
				dl = dl < 1.f ? 1.f : (dl > kDeformBuf - 2 ? static_cast<float>(kDeformBuf - 2) : dl);
				const int i0 = static_cast<int>(dl);
				const float fr = dl - static_cast<float>(i0);
				const int a = (d.wowPos - i0 + kDeformBuf) % kDeformBuf, b = (a - 1 + kDeformBuf) % kDeformBuf;
				const float wl = wowL[a] + (wowL[b] - wowL[a]) * fr;
				const float wr = wowR[a] + (wowR[b] - wowR[a]) * fr;
				l = d.wowMix >= 1.f ? wl : l + (wl - l) * d.wowMix;
				r = d.wowMix >= 1.f ? wr : r + (wr - r) * d.wowMix;
			}
			d.wowPos = (d.wowPos + 1) % kDeformBuf;
		}
		if (crush > 0.f) {  // CRUSH: held 1..31 samples, 14..3 bits
			d.count += 1.f;
			if (d.count >= 1.f + crush * 30.f) {
				d.count = 0.f;
				const float levels = fastd::powF(2.f, 14.f - 11.f * crush);
				d.hold[0] = std::round(l * 0.1f * levels) / levels * 10.f;
				d.hold[1] = std::round(r * 0.1f * levels) / levels * 10.f;
			}
			l = d.hold[0];
			r = d.hold[1];
		}
		if (ring > 0.f) {  // RING: on the root, octave 4
			d.ringPh += rootHz / sr;
			d.ringPh -= std::floor(d.ringPh);
			const float m = std::sin(static_cast<float>(d.ringPh) * 6.2831853f);
			l = l * (1.f - ring) + l * m * ring;
			r = r * (1.f - ring) + r * m * ring;
		}
		{  // COMB: on the root, octave 3 (written always: no stale ring when it is turned up)
			float dl = sr / (0.5f * rootHz);
			const int delay = dl < 2.f ? 2 : (dl > kDeformBuf - 1 ? kDeformBuf - 1 : static_cast<int>(dl));
			const int rp = (d.combPos - delay + kDeformBuf) % kDeformBuf;
			const float cl = combL[rp], cr = combR[rp];
			if (comb > 0.f) {
				const float fb = 0.3f + 0.65f * comb;
				combL[d.combPos] = deformSoft(l + cl * fb);
				combR[d.combPos] = deformSoft(r + cr * fb);
				l = l * (1.f - 0.5f * comb) + cl * 0.7f * comb;
				r = r * (1.f - 0.5f * comb) + cr * 0.7f * comb;
			}
			else {
				combL[d.combPos] = l;
				combR[d.combPos] = r;
			}
			d.combPos = (d.combPos + 1) % kDeformBuf;
		}
	}
	float grainUni() {
		grainRng ^= grainRng << 13;
		grainRng ^= grainRng >> 17;
		grainRng ^= grainRng << 5;
		return (grainRng >> 8) * (1.f / 16777216.f);
	}
	/// One sample of track `t` in grains around the content position `pos`
	/// (the head on the clock), each read at `speed` (content frames a sample).
	void grainSample(int t, double pos, double speed, float& l, float& r) {
		const Take& k = track[t].take;
		double size = grainSizeSeconds(grain[t][GR_SIZE]);
		double dens = grainDensityHz(grain[t][GR_DENS]);
		int len = std::max(16, static_cast<int>(size * sr));
		// (lot 0812C live) this track's share of the machine's budget.
		int inGrains = 0;
		for (int u = 0; u < kTracks; u++)
			inGrains += grainsHeard(u) ? 1 : 0;
		const int share = inGrains > 0 ? std::min(kGrainsMax, kGrainsBudget / inGrains) : kGrainsMax;
		grainClock[t] += dens / sr;
		if (grainClock[t] >= 1.0) {
			grainClock[t] -= std::floor(grainClock[t]);
			Grain1* g = nullptr;
			if (grainCount[t] < share)
				for (Grain1& c : grains[t])
					if (!c.on) {
						g = &c;
						break;
					}
			if (g) {
				double spray = static_cast<double>(grain[t][GR_SPRAY]) * 0.25 * k.frames;
				g->on = true;
				g->age = 0;
				g->len = len;
				g->inc = speed;
				g->pos = pos + (2.0 * grainUni() - 1.0) * spray - speed * 0.5 * len;  // centred on the head
				float pan = (2.f * grainUni() - 1.f) * 0.5f * grain[t][GR_SPRAY];
				g->gl = std::sqrt(0.5f * (1.f - pan));
				g->gr = std::sqrt(0.5f * (1.f + pan));
			}
		}
		// The level: 1 / sqrt(the grains sounding at once), floored at half a grain (a
		// sparse cloud is pushed 3 dB at most), the Hann window's power made up for.
		float many = static_cast<float>(dens * size);
		if (share < kGrainsMax && many > static_cast<float>(share))
			many = static_cast<float>(share);  // (lot 0812C live) the budget thins the cloud, not its level
		float norm = 1.6329932f / std::sqrt(many > 0.5f ? many : 0.5f);
		l = r = 0.f;
		int count = 0;
		for (Grain1& g : grains[t]) {
			if (!g.on)
				continue;
			count++;
			double s0 = std::sin(3.141592653589793 * g.age / g.len);
			float w = static_cast<float>(s0 * s0) * norm;
			float a, b;
			readJoined(t, g.pos, a, b);  // (lot 29) a grain across the end of the take: no tick
			l += w * a * g.gl * 1.41421356f;
			r += w * b * g.gr * 1.41421356f;
			g.pos += g.inc;
			if (++g.age >= g.len)
				g.on = false;
		}
		grainCount[t] = count;
	}
	// --- (moteurs) GENES (Genes.hpp) ----------------------------------------------------------
	genes::Player gene[kTracks];
	int64_t geneStep[kTracks] = {};  // SHIFT: the step of the clock heard last
	double genePhase[kTracks] = {};
	Wear wear[kTracks];
	float geneMix[kTracks] = {};  // 0 = the clock's head, 1 = the genes (5 ms from one to the other)
	bool genesHeard(int t) const { return grain[t][GN_ON] > 0.5f; }
	/// The splices of the takes a track, the spare or the attic can hold.
	static constexpr int kMarkSets = kTracks + 1 + kAttic + kTracks + 3;
	genes::Marks marks[kMarkSets];
	int64_t ringMark[genes::kSplicesMax] = {};  // the marks of what is being recorded (ringTotal)
	int ringMarks = 0;
	const genes::Marks* marksOf(uint32_t gen) const {
		for (const genes::Marks& m : marks)
			if (gen != 0 && m.gen == gen)
				return &m;
		return nullptr;
	}
	/// The marks of take `gen` to write: its own, else a place no take holds.
	genes::Marks* marksFor(uint32_t gen) {
		for (genes::Marks& m : marks)
			if (m.gen == gen)
				return &m;
		for (genes::Marks& m : marks) {
			bool held = m.gen != 0 && spareTake.gen == m.gen;
			for (int t = 0; t < kTracks; t++)
				held = held || (m.gen != 0 && track[t].take.gen == m.gen);
			for (int i = 0; i < atticCount.load(std::memory_order_relaxed); i++)
				held = held || (m.gen != 0 && attic[i].take.gen == m.gen);
			for (const UserOut& u : userOut)
				held = held || (m.gen != 0 && u.take.gen == m.gen);
			if (!held) {
				m = genes::Marks();
				m.gen = gen;
				return &m;
			}
		}
		return nullptr;
	}
	void copyMarks(uint32_t from, uint32_t to) {
		const genes::Marks* a = marksOf(from);
		if (!a || a->n == 0 || from == to)
			return;
		const genes::Marks keep = *a;
		if (genes::Marks* b = marksFor(to)) {
			*b = keep;
			b->gen = to;
		}
	}
	/// A splice here: in what is being recorded for track `t`, else in its take
	/// where it plays now. The marks it has then (-1: refused).
	int markNow(int t) {
		if ((cap_.active && cap_.track == t) || track[t].take.empty()) {
			if (ringMarks >= genes::kSplicesMax || (ringMarks > 0 && ringTotal - ringMark[ringMarks - 1] < 240))
				return -1;
			ringMark[ringMarks++] = ringTotal;
			return ringMarks;
		}
		genes::Marks* m = marksFor(track[t].take.gen);
		if (!m || !m->add(headFrame(t), track[t].take.frames))
			return -1;
		return m->n;
	}
	/// The splice nearest the head goes (recording: the last made). What is left, -1 = none there.
	int unmark(int t) {
		if ((cap_.active && cap_.track == t) || track[t].take.empty())
			return ringMarks > 0 ? --ringMarks : -1;
		genes::Marks* m = const_cast<genes::Marks*>(marksOf(track[t].take.gen));
		return m && m->removeNear(headFrame(t)) ? m->n : -1;
	}
	int headFrame(int t) const {
		const double f = std::fmod(track[t].lastPos, static_cast<double>(std::max(1, track[t].take.frames)));
		return static_cast<int>(f < 0.0 ? f + track[t].take.frames : f);
	}
	int markCount(int t) const {
		const genes::Marks* m = marksOf(track[t].take.gen);
		return m ? m->n : 0;
	}
	/// Splice `k` of `count` and its frames. No mark: 0 = the whole take, then
	/// its slices (SLICES: on the attacks once found, else equal).
	int spliceCount(int t) const {
		const int n = markCount(t);
		return n > 0 ? n + 1 : nSl(t) + 1;
	}
	int spliceNow(int t) const {
		const int n = spliceCount(t);
		return std::max(0, std::min(n - 1, static_cast<int>(clamp01(grain[t][GN_ORG]) * static_cast<float>(n))));
	}
	void spliceSpan(int t, int k, double& from, double& to) const {
		const Take& take = track[t].take;
		const genes::Marks* m = marksOf(take.gen);
		if (m && m->n > 0) {
			from = k > 0 ? m->at[std::min(k, m->n) - 1] : 0.0;
			to = k < m->n ? m->at[k] : take.frames;
			return;
		}
		from = 0.0;
		to = take.frames;
		if (k <= 0)
			return;
		const int N = nSl(t);
		if (onsetsAsked(t) && onsetsReady(t)) {
			from = sliceAt[t][k - 1];
			to = sliceAt[t][k];
		}
		else {
			from = (k - 1) * static_cast<double>(take.frames) / N;
			to = k * static_cast<double>(take.frames) / N;
		}
	}
	/// One sample of track `t` in genes: free of the clock (its own speed).
	void geneSample(int t, float& l, float& r) {
		const Take& k = track[t].take;
		double from, to;
		spliceSpan(t, spliceNow(t), from, to);
		double sp = gene[t].speedFor(grain[t][GN_SPEED]) * k.recRate / sr * (rev(t) ? -1.0 : 1.0) * (half(t) ? 0.5 : 1.0);
		if (const int semis = transpose(t))
			sp *= semiRatio(semis);
		// (moteurs) SHIFT
		const float shift = grain[t][GN_SHIFT];
		if (!(shift > 0.02f))
			gene[t].walked = 0.0;
		else if (const int c = genes::shiftClock(shift); c >= 0) {
			const Track& tr = track[t];
			const int64_t at = static_cast<int64_t>(std::floor(tr.phase * cycleTicks(t) / (core::kPPQN * genes::kShiftBeats[c]) + 1e-9));
			if (at != geneStep[t] || tr.phase < genePhase[t]) {
				geneStep[t] = at;
				gene[t].shiftGene();
			}
			genePhase[t] = tr.phase;
		}
		else
			gene[t].walked += genes::scanOf(shift) * k.recRate / sr;
		gene[t].sample([this, t](double p, float& a, float& b) { readTake(t, p, a, b); }, from, to, grain[t][GN_SIZE], grain[t][GN_SLIDE], grain[t][GN_MORPH], sp,
		               k.recRate, sr, l, r);
	}
	// --- (r1) the GEN of slices: an order of the eight slices drawn on the loop --------------
	/// Slice k of the timeline plays slice sliceOrder[t][k] & 7, backwards when
	/// bit 3 is set; orderOn false = the loop intact (the anchor: what a patch
	/// of before has). (lot2012 recolte2) Past 8 SLICES, the order moves eighths
	/// of the loop (groups of SLICES / 8 slices, their edges the slices').
	uint8_t sliceOrder[kTracks][kSlices] = {};
	bool orderOn[kTracks] = {};
	/// (lot2012 recolte2) Eighth `g` (0..8) of the loop for the order: its first slice's place.
	double groupTl(int t, int g) const { return sliceTl(t, g * (nSl(t) / kSlices)); }
	int groupOfTl(int t, double tl) const { return sliceOfTl(t, tl) / (nSl(t) / kSlices); }
	/// The timeline position whose content plays at `tl`, the order applied.
	double orderTl(int t, double tl) const {
		if (!orderOn[t])
			return tl;
		int k = groupOfTl(t, tl);
		double off = tl - groupTl(t, k);
		int j = sliceOrder[t][k] & 7;
		double ja = groupTl(t, j), len = groupTl(t, j + 1) - ja;
		off = std::max(0.0, std::min(off, len));
		if (sliceOrder[t][k] & 8)
			off = len - off;
		return ja + off;
	}
	/// Frames from `tl` to the nearer edge of its slice (the dip at each seam of an order).
	double orderEdge(int t, double tl) const {
		int k = groupOfTl(t, tl);
		return std::min(tl - groupTl(t, k), groupTl(t, k + 1) - tl);
	}
	/// (lot2012 recolte2) The slices of track `t`: 8 (eighths | onsets, as
	/// before), 16, 32 or 64 (SLICES 2-7, each count equal parts | onsets).
	int nSl(int t) const { return kSlices << (std::max(0, std::min(7, ki(pSlices(t)))) >> 1); }
	bool onsetsAsked(int t) const { return (std::max(0, std::min(7, ki(pSlices(t)))) & 1) != 0; }
	/// (2026-11-05) START: the loop played from eighth n (content frames);
	/// (lot2012 recolte2) counted in the track's slices.
	int startSlice(int t) const { return std::max(0, std::min(kSlices - 1, ki(pStart(t)))) * (nSl(t) / kSlices); }
	double startOffset(int t) const {
		if (onsetsOn(t))
			return sliceAt[t][startSlice(t)];
		return startSlice(t) * playFrames(t) / nSl(t);
	}
	// --- (2026-11-13, ultime) SLICES onsets ----------------------------------------------
	/// The take's slices on its attacks are known (analysed for this take).
	bool onsetsReady(int t) const { return !track[t].take.empty() && onsetGen[t] == track[t].take.gen && onsetN[t] == nSl(t); }
	/// SLICES onsets heard: asked, analysed, and the timeline is the take (no
	/// REV, played over the bars it was recorded on); else the eighths.
	bool onsetsOn(int t) const {
		return onsetsAsked(t) && onsetsReady(t) && !rev(t) && track[t].bars == track[t].take.recBars;
	}
	/// Content frame of slice `j` (past the last, a take further).
	double sliceContent(int t, int j) const {
		const int n = nSl(t);
		return sliceAt[t][j % n] + static_cast<double>(j / n) * track[t].take.frames;
	}
	/// Where slice (pad) `k` of track `t` starts on its timeline, k = SLICES: the end.
	double sliceTl(int t, int k) const {
		if (!onsetsOn(t))
			return k * playFrames(t) / nSl(t);
		int s = startSlice(t);
		return sliceContent(t, k + s) - sliceContent(t, s);
	}
	/// The slice of the timeline position `tl`.
	int sliceOfTl(int t, double tl) const {
		const int n = nSl(t);
		if (!onsetsOn(t))
			return std::max(0, std::min(n - 1, static_cast<int>(tl / playFrames(t) * n)));
		// By halves: sliceTl() grows with the slice (it was read from the first one, twice a sample).
		const int s = startSlice(t);
		const double from = sliceContent(t, s);
		int a = 0, b = n - 1;
		while (a < b) {
			const int m = (a + b) / 2;
			if (sliceContent(t, m + 1 + s) - from <= tl)
				a = m + 1;
			else
				b = m;
		}
		return a;
	}
	/// Content frames of slice `k` of the take as recorded (no START, no REV):
	/// the copy for FORET, the one-shots, the panel's marks.
	void sliceSpan(int t, int k, int& from, int& to) const {
		const Take& tk = track[t].take;
		const int n = nSl(t);
		k = std::max(0, std::min(n - 1, k));
		if (onsetsAsked(t) && onsetsReady(t)) {
			from = sliceAt[t][k];
			to = sliceAt[t][k + 1];
		}
		else {
			from = static_cast<int>(static_cast<int64_t>(tk.frames) * k / n);
			to = static_cast<int>(static_cast<int64_t>(tk.frames) * (k + 1) / n);
		}
	}
	/// A hop of the analysis of the onsets (each sample): the energy of the
	/// next kOnsetHop frames of the take in work; at its end the eight edges.
	void onsetStep() {
		for (int n = 0; n < kTracks; n++) {
			const Track& tr = track[onTrack];
			if (!tr.take.empty() && !tr.copying && !onsetsReady(onTrack))
				break;
			onTrack = (onTrack + 1) % kTracks;
			onHop = 0;
		}
		const Track& tr = track[onTrack];
		if (tr.take.empty() || tr.copying || onsetsReady(onTrack))
			return;
		const int N = nSl(onTrack);  // (lot2012 recolte2) the slices asked
		if (onHop > 0 && (onWorking != tr.take.gen || onWorkingN != N))
			onHop = 0;  // the take (or SLICES) changed under the analysis: again
		onWorking = tr.take.gen;
		onWorkingN = N;
		int H = std::min(static_cast<int>(onsetEnv.size()) - 1, tr.take.frames / kOnsetHop);
		if (H < 16) {
			// Too short to look for attacks: the eighths.
			for (int k = 0; k <= N; k++)
				sliceAt[onTrack][k] = static_cast<int>(static_cast<int64_t>(tr.take.frames) * k / N);
			hitAt[onTrack][0] = 0;  // (sons2, breaks)
			hitCount[onTrack] = 1;
			onsetGen[onTrack] = tr.take.gen;
			onsetN[onTrack] = N;
			onHop = 0;
			return;
		}
		if (onHop < H) {
			const int16_t* b = buffer[tr.buf].data();
			double e = 0.0;
			for (int i = 0; i < kOnsetHop; i++) {
				size_t a = static_cast<size_t>((tr.take.start + onHop * kOnsetHop + i) % wrapOf(tr.take)) * 2;
				double x = static_cast<double>(b[a]) + b[a + 1];
				e += x * x;
			}
			float lg = static_cast<float>(std::log(1.0 + e / kOnsetHop));
			hitLog[static_cast<size_t>(onHop)] = breakcut::logEnergy(e / kOnsetHop);  // (sons2, breaks)
			onsetEnv[static_cast<size_t>(onHop)] = onHop == 0 ? 0.f : std::max(0.f, lg - onLast);  // the rise of the energy
			onLast = lg;
			onHop++;
			onStage = ON_EDGES;
			onEdge = 0;
			return;
		}
		// The eight edges: slice 0 on the bar line; each other one on the
		// strongest attack within a sixteenth of its eighth (none: the eighth),
		// never closer than kOnsetMinSeconds to the one before.
		int* at = sliceAt[onTrack];
		if (onStage == ON_EDGES) {
			if (onEdge == 0) {
				at[0] = 0;
				onPrev = 0;
				onEdge = 1;
				return;
			}
			if (onEdge < kSlices) {
				const int k = onEdge++;
				int minGap = std::max(1, static_cast<int>(kOnsetMinSeconds * tr.take.recRate / kOnsetHop));
				int c = static_cast<int>(static_cast<int64_t>(H) * k / kSlices);
				int w = std::max(1, H / 16);
				int lo = std::max(onPrev + minGap, c - w), hi = std::min(H - minGap * (kSlices - k), c + w);
				int best = -1;
				float bv = 1.0f;  // an attack: the energy rises by e (4.3 dB) or more
				for (int h = lo; h <= hi; h++)
					if (onsetEnv[static_cast<size_t>(h)] > bv) {
						bv = onsetEnv[static_cast<size_t>(h)];
						best = h;
					}
				int frame;
				if (best >= 0)
					frame = std::max(0, best * kOnsetHop - static_cast<int>(0.002 * tr.take.recRate));  // 2 ms before the hop of the attack
				else
					frame = static_cast<int>(static_cast<int64_t>(tr.take.frames) * k / kSlices);
				frame = std::max(frame, at[k - 1] + 1);
				at[k] = frame;
				onPrev = std::max(onPrev, frame / kOnsetHop);
				return;
			}
			at[kSlices] = tr.take.frames;
			for (int k = kSlices - 1; k > 0; k--)
				if (at[k] >= at[k + 1])
					at[k] = at[k + 1] - 1;
			// (sons2, breaks) Every hit, from the same rises: the mono frames of the
			// take for their attacks.
			onPick.begin(hitLog.data(), H, tr.take.recRate, tr.take.frames, hitAt[onTrack], breakcut::kMaxHits);
			onStage = ON_HITS;
			return;
		}
		if (onStage == ON_HITS) {
			const int16_t* b = buffer[tr.buf].data();
			const int st = tr.take.start, cp = wrapOf(tr.take);
			auto mono = [b, st, cp](int i) {
				size_t a = static_cast<size_t>((st + i) % cp) * 2;
				return static_cast<float>(b[a]) + static_cast<float>(b[a + 1]);
			};
			if (!onPick.step(mono, 128))
				return;
			hitCount[onTrack] = onPick.count;
			hitAt[onTrack][hitCount[onTrack]] = tr.take.frames;
			onStage = ON_FINE;
			return;
		}
		if (N > kSlices)  // (lot2012 recolte2) 16 / 32 / 64: the edges from the hits, below
			fineEdges(onTrack, N);
		onsetGen[onTrack] = tr.take.gen;
		onsetN[onTrack] = N;
		onHop = 0;
	}
	/// (lot2012 recolte2) SLICES 16 / 32 / 64 on the attacks: edge k on the hit
	/// (BreakCut's first frames, a millisecond before the attack) nearest its
	/// equal part within half a slice, each hit once, in order; none there:
	/// the equal part. Slice 0 on the bar line.
	void fineEdges(int t, int N) {
		const Track& tr = track[t];
		int* at = sliceAt[t];
		const int F = tr.take.frames, nh = hitCount[t];
		const int64_t half = std::max<int64_t>(1, static_cast<int64_t>(F) / (2 * N));
		at[0] = 0;
		int h = 1;  // the next hit not used (hit 0 = frame 0)
		for (int k = 1; k < N; k++) {
			const int64_t c = static_cast<int64_t>(F) * k / N;
			while (h < nh && (hitAt[t][h] <= at[k - 1] || hitAt[t][h] < c - half))
				h++;
			int best = -1;
			int64_t bd = half + 1;
			for (int j = h; j < nh && hitAt[t][j] <= c + half; j++) {
				int64_t d = std::llabs(static_cast<int64_t>(hitAt[t][j]) - c);
				if (d < bd) {
					bd = d;
					best = j;
				}
			}
			int frame = best >= 0 ? hitAt[t][best] : static_cast<int>(c);
			if (best >= 0)
				h = best + 1;
			at[k] = std::max(frame, at[k - 1] + 1);
		}
		at[N] = F;
		for (int k = N - 1; k > 0; k--)
			if (at[k] >= at[k + 1])
				at[k] = at[k + 1] - 1;
	}
	/// Where the head of track `t` is on its timeline (frames).
	double timeline(int t) const {
		const Track& tr = track[t];
		double P = playFrames(t);
		if (tr.ov) {
			double p = tr.ovStart + tr.ovPos;
			return std::fmod(p, P);
		}
		return tr.phase * P;
	}
	/// Content frames per sample (signed: negative backwards).
	double stepOf(int t) const {
		double dphi = 1.0 / (cycleTicks(t) * samplesPerTick());
		double s = dphi * playFrames(t);
		return rev(t) ? -s : s;
	}
	/// The slice the head is in (0..7), -1 when the track does not play.
	int sliceNow(int t) const {
		if (!track[t].playing || track[t].take.empty())
			return -1;
		if (onsetsOn(t))  // (2026-11-13, ultime)
			return sliceOfTl(t, timeline(t));
		double P = playFrames(t);
		return std::max(0, std::min(nSl(t) - 1, static_cast<int>(timeline(t) / P * nSl(t))));
	}
	/// The bar of the loop the head is in.
	int barNow(int t) const {
		if (!track[t].playing || track[t].take.empty())
			return -1;
		return std::max(0, std::min(track[t].bars - 1, static_cast<int>(timeline(t) / playFrames(t) * track[t].bars)));
	}

	/// (lot2012 filtres3) A track's filter: its MODEL (or one leaving), else its
	/// low / high pass exactly as before.
	void trackFilter(Track& tr, float& l, float& r) {
		if (tr.fModel != 0 || tr.own.needPlus()) {
			modelRun(tr, l, r, false);
			return;
		}
		l = tr.filter.run(0, l);
		r = tr.filter.run(1, r);
	}
	/// The model on l, r (stereo, the track's volts as FILTER+'s cells take them);
	/// 15 ms from / to the track's own filter (core::OwnFilter). Out of line: the
	/// loop of the tracks stays as it was compiled for a patch of before.
	__attribute__((noinline)) void modelRun(Track& tr, float& l, float& r, bool thru) {
		if (tr.ownSr != sr) {
			tr.ownSr = sr;
			tr.own.setSampleRate(sr);
		}
		tr.own.step(tr.fModel);
		float ol = l, orr = r;
		if (tr.own.needOwn()) {
			if (tr.own.ownFresh())
				tr.filter.primed[0] = tr.filter.primed[1] = false;  // back from a model: it starts where the sound is
			ol = thru ? tr.filter.runThru(0, l) : tr.filter.run(0, l);
			orr = thru ? tr.filter.runThru(1, r) : tr.filter.run(1, r);
		}
		float pl = l, pr = r;
		tr.own.plus(pl, pr, tr.fOct, tr.fReso, false, tr.fEnv);
		tr.own.blend(ol, orr, pl, pr);
		l = ol;
		r = orr;
	}
	// (29/12) THE SHAPE OF A TRACK (core/SoundShape.hpp; its params: pShape0): an envelope over its
	// volume and one on its filter, that start again at each slice (SLICES), at each step that plays,
	// at each slice under a finger, at each one-shot; a drive and a fold, before or after its filter.
	// ENV moves its own low / high pass too. At rest: nothing runs, the path of before.
	core::shape::Set shp[kTracks];
	core::shape::Dirt shpDirt[kTracks];
	core::shape::Envs shpEnv[kTracks];
	bool shaped[kTracks] = {};
	int shpKey[kTracks] = {-1, -1, -1, -1, -1, -1, -1, -1};  // what plays: a slice, a step; -1: nothing yet
	double shpOv[kTracks] = {};     // where the slice under the finger was
	int shpTick[kTracks] = {};      // samples before its own filter follows again
	float shpLevel[kTracks] = {};   // its level, for ENV (FILTER+'s: 3 ms up, 120 ms down)
	/// Its own filter is moved by an envelope: shapeRun() sets it.
	bool shpMoves(int t) const { return shaped[t] && track[t].fModel == 0 && (shpEnv[t].filtOn || track[t].fEnv != 0.f); }
	/// With the coefficients: the settings of track `t`, `calls` samples after the last time.
	__attribute__((noinline)) void shapeSet(int t, int calls) {
		core::shape::Set& s = shp[t];
		for (int k = 0; k < core::shape::kHitCount; k++)
			s.v[core::shape::kHitList[k]] = core::shape::clampCtl(core::shape::kHitList[k], knob[pShape0 + k * kTracks + t]);
		core::shape::Envs& e = shpEnv[t];
		e.set(s, false, sr, calls);
		const core::shape::Dirt& d = shpDirt[t];
		const bool leaves = d.dr[0].at.in > 0.f || d.dr[1].at.in > 0.f || d.fo[0].active(0.f, 0.f) || d.fo[1].active(0.f, 0.f);
		shaped[t] = leaves || !s.plain() || e.vol.on || (track[t].fEnv != 0.f && track[t].fModel == 0);
	}
	/// Its envelopes follow what plays (nothing else needs to know).
	bool shapeHears(int t) const { return shaped[t] && (shpEnv[t].vol.on || shpEnv[t].filtOn || shp[t].v[core::shape::SH_FVEL] > 0.f); }
	/// Something new plays, of force `vel`. `fresh`: from silence; `hard`: on an attack of the take.
	/// A jump: the head that leaves keeps the level it had, the new one starts at its own.
	void shapeStrike(int t, float vel, bool fresh, bool hard) {
		Track& tr = track[t];
		core::shape::Envs& e = shpEnv[t];
		shpDirt[t].vel = vel;
		if (!shaped[t])
			return;
		const bool jump = tr.xfLeft > 0 && tr.xfLeft == tr.xfLen, now = shp[t].v[core::shape::SH_ATK] <= 0.f;
		if (now && jump && e.vol.on)
			tr.heardG *= e.vol.level[0];  // forced() gives it to the head that leaves
		e.strike(shp[t], false, sr, !(fresh || (now && (jump || hard))));
	}
	/// The strikes of a loop: a step that plays, else a slice of the loop; the slice under the finger.
	__attribute__((noinline)) void shapeLoop(int t, double pos, double step) {
		Track& tr = track[t];
		const bool own = !tr.ov && laneOn[t] && tr.laneK >= 0 && laneFires(t, tr.laneK);
		const int key = own ? 1024 + tr.laneK : (tr.ov ? 2048 : 0) + std::max(0, sliceNow(t));
		const bool again = tr.ov && tr.ovPos < shpOv[t];
		shpOv[t] = tr.ov ? tr.ovPos : 0.0;
		if (key == shpKey[t] && !again)
			return;
		const bool fresh = shpKey[t] < 0;
		shpKey[t] = key;
		float vel = tr.ov ? tr.hitVel : core::velvol::kPlain;
		if (own && ls(t, tr.laneK).vol >= 0.f)
			vel = core::stepPlay(kv(pT(t, T_LEVEL)), ls(t, tr.laneK).vol);
		const bool low = shpEnv[t].vol.on && shpEnv[t].vol.level[0] < 0.05f;
		shapeStrike(t, vel, fresh, low && attackAt(t, pos, step));
	}
	/// THRU: its source plays all the time, the clock cuts it as the loop would be cut; no clock: open.
	__attribute__((noinline)) void shapeThru(int t) {
		const int key = running ? static_cast<int>(phaseNow(t) * nSl(t)) : 4096;
		if (key != shpKey[t]) {
			const bool fresh = shpKey[t] < 0;
			shpKey[t] = key;
			shapeStrike(t, core::velvol::kPlain, fresh, false);
		}
		if (!running)
			shpEnv[t].vol.wait[0] = 1 << 20;
	}
	/// l, r of track `t` through its dirt, its filter and its volume's envelope, in the place of trackFilter().
	__attribute__((noinline)) void shapeRun(int t, float& l, float& r, bool thru) {
		Track& tr = track[t];
		core::shape::Envs& e = shpEnv[t];
		shpDirt[t].before(l, r, shp[t], sr);
		const float up = e.octaves(shp[t]);
		if (shpMoves(t)) {
			const float in = 0.5f * (std::fabs(l) + std::fabs(r));
			shpLevel[t] += std::min(1.f, 1.f / ((in > shpLevel[t] ? 0.003f : 0.12f) * sr)) * (in - shpLevel[t]);
			if (--shpTick[t] <= 0) {
				shpTick[t] = 4;
				tr.filter.move(filtSm[t], up + 6.f * tr.fEnv * std::min(1.f, shpLevel[t] / 5.f), resoSm[t], sr);
			}
		}
		if (tr.fModel != 0 || tr.own.needPlus()) {
			const float own = tr.fOct;
			tr.fOct = std::max(0.f, std::min(10.2f, own + up));
			modelRun(tr, l, r, thru);
			tr.fOct = own;
		}
		else if (thru) {
			l = tr.filter.runThru(0, l);
			r = tr.filter.runThru(1, r);
		}
		else {
			l = tr.filter.run(0, l);
			r = tr.filter.run(1, r);
		}
		shpDirt[t].after(l, r, shp[t], sr);
		if (e.vol.on) {
			const float g = e.volume();
			l *= g;
			r *= g;
		}
	}
	/// (v10 console) One sample of a deleted take fading out (clear()): read on
	/// where it was, through the track's filter, at the level it had.
	void ghostSample(int t, float& mixL, float& mixR) {
		Track& tr = track[t];
		float l, r;
		readFrom(tr.ghostTake, tr.ghostBuf, tr.ghostPos, l, r, tr.ghostStep);
		tr.ghostPos += tr.ghostStep;
		float g = static_cast<float>(tr.ghostLeft) / static_cast<float>(tr.ghostLen);
		g *= g;
		if (shaped[t])
			shapeRun(t, l, r, false);
		else
			trackFilter(tr, l, r);  // (lot2012 filtres3) its MODEL or its filter
		tr.outL = l * tr.ghostGL * g;
		tr.outR = r * tr.ghostGR * g;
		mixL += tr.outL;
		mixR += tr.outR;
		if (--tr.ghostLeft <= 0) {
			tr.outL = tr.outR = 0.f;
			tr.ghostTake = Take{};
		}
	}
	/// A jump: the old head fades out over the crossfade while the new one comes in.
	void beginJump(int t) {
		Track& tr = track[t];
		tr.xfBuf = -1;
		tr.xfPos = contentOf(t, timeline(t));
		tr.xfStep = stepOf(t);
		tr.xfLen = std::max(1, static_cast<int>(kv(pG(G_XFADE)) * 0.001f * sr));
		tr.xfLeft = tr.gain > 0.f ? tr.xfLen : 0;
		tr.xfRise = 0;
	}
	/// Track `t` plays slices, no clock (PLAY one-shot, KEYS).
	bool shotPath(int t) const { return kb(pOneShot(t)) || keysTrack == t; }
	/// Before track `t`'s take is replaced: what sounds fades out over the
	/// crossfade from where it is, in its own buffer (its audio stays there).
	void takeTurns(int t) {
		Track& tr = track[t];
		tr.xfLeft = 0;
		tr.xfRise = 0;
		tr.xfBuf = -1;
		const bool shots = shotPath(t);
		if (tr.gain <= 0.f || tr.take.empty() || tr.copying || tr.thruCur || (shots && !tr.os))
			return;
		tr.xfTake = tr.take;
		tr.xfBuf = tr.buf;
		tr.xfPos = shots ? tr.osPos : tr.lastPos + tr.lastStep;
		tr.xfStep = shots ? shotStep(t) : tr.lastStep;
		tr.xfLen = std::max(1, static_cast<int>(kv(pG(G_XFADE)) * 0.001f * sr));
		tr.xfLeft = tr.xfLen;
		tr.xfRise = 0;
	}
	/// The crossfade's old head at xfPos.
	void readOld(int t, float& l, float& r) const {
		const Track& tr = track[t];
		if (tr.xfBuf >= 0)
			readFrom(tr.xfTake, tr.xfBuf, tr.xfPos, l, r, tr.xfStep);
		else {
			readTake(t, tr.xfPos, l, r, tr.xfStep);
			if (junctionFrames(t) <= 0.0)
				takeEdge(t, tr.xfPos, l, r);
		}
	}
	/// Before track `t`'s take leaves it empty: what sounds fades out over 5 ms where it was.
	void ghostStart(int t) {
		Track& tr = track[t];
		if (tr.gain <= 0.f || !running || tr.take.empty() || tr.copying || tr.thruCur || shotPath(t))
			return;
		tr.ghostTake = tr.take;
		tr.ghostBuf = tr.buf;  // its audio stays there (the spare after the swap)
		tr.ghostPos = tr.lastPos + tr.lastStep;
		tr.ghostStep = tr.lastStep;
		tr.ghostLen = std::max(1, static_cast<int>(0.005f * sr));
		tr.ghostLeft = tr.ghostLen;
		float level = kv(pT(t, T_LEVEL)) * tr.gain * xfGain(t) * tr.fade * tr.fade * tr.take.make;
		float pan = kv(pT(t, T_PAN));
		tr.ghostGL = level * std::min(1.f, 1.f - pan);
		tr.ghostGR = level * std::min(1.f, 1.f + pan);
	}
	double expectedPhase(int t, int64_t at) const {
		int c = cycleTicks(t);
		if (c <= 0)
			return 0.0;
		double p = (floorMod64(at - track[t].startTick, c) + tickLate) / static_cast<double>(c);
		return p - std::floor(p);
	}
	/// The phase the clock asks for at this very sample (the samples since the tick counted).
	double phaseNow(int t) const {
		int c = cycleTicks(t);
		if (c <= 0)
			return 0.0;
		double frac = std::min(1.0, sinceTick / samplesPerTick());
		double p = (floorMod64(tick - track[t].startTick, c) + tickLate + frac) / c;
		return p - std::floor(p);
	}
	/// (v10) START, HALF and REV in one number (what resync() last played).
	int playKey(int t) const { return startSlice(t) | (half(t) ? 8 : 0) | (rev(t) ? 16 : 0); }
	/// Back on the clock now (a mode changed: HALF, REV, a length).
	void resync(int t) {
		Track& tr = track[t];
		tr.seenKey = playKey(t);  // (v10)
		if (!tr.playing)
			return;
		if (tr.xfBuf < 0 || tr.xfLeft <= 0) {  // else the take has just been replaced: its old head goes on
			beginJump(t);
			// (v10) the old head is where it read, not where the new settings put it
			tr.xfPos = tr.lastPos + tr.lastStep;
			tr.xfStep = tr.lastStep;
		}
		tr.phase = phaseNow(t);
		tr.corr = 0.0;
	}

	// --- the ring ----------------------------------------------------------------------
	/// The track whose source the ring records: the one capturing, else the one
	/// overdubbing, else the selected one.
	int ringTrack() const {
		if (cap_.armed || cap_.active)
			return cap_.track;
		if (dub.on)
			return dub.track;
		return selected;
	}
	/// (2026-11-05) A capture or an overdub records its track's source; else
	/// the memory's own (memSrc), whatever track is selected.
	int ringSource() const {
		if (cap_.active)
			return cap_.src;
		return cap_.armed || dub.on ? sourceOf(ringTrack()) : memSrc;
	}
	/// The selected track's Source turned (anywhere): the memory follows it;
	/// another track selected: it does not. Called before each sample.
	void followSelection() {
		int s = sourceOf(selected);
		if (selected != memSel) {
			memSel = selected;
			memSelSrc = s;
			return;
		}
		if (s != memSelSrc) {
			memSelSrc = s;
			memSrc = s;
		}
	}
	void ringReset() {
		ringTotal = 0;
		ringSince = 0;
		barCount = 0;
		ringMarks = 0;  // (moteurs)
	}
	/// Whole bars the ring holds now (ending on the last bar line).
	int ringBars() const {
		if (!running) {
			double fpb = meterBarFrames();  // (lot2012 mesure2)
			return static_cast<int>(std::min<int64_t>(ringTotal, cap) / fpb);
		}
		int n = 0;
		for (int b = 1; b <= kMaxBars && b < barCount; b++) {
			int64_t from = barAt[(barCount - 1 - b) % (kMaxBars + 1)];
			if (ringTotal - from > cap)
				break;
			n = b;
		}
		return n;
	}

	// --- gestures --------------------------------------------------------------------
	bool busy() const { return cap_.armed || cap_.active || dub.on || copy.dst >= 0; }
	/// The ring's buffer becomes track `t`'s take, the spare the ring, the
	/// track's old buffer the spare (Undo).
	/// (lot2012 mesure2) The meter the next grab() was recorded in (-1: the rack's now).
	int grabMeter = -1;
	void setTakeMeter(int t, int m) { track[t].take.meter = static_cast<int8_t>(core::meter::clampId(m)); }
	void grab(int t, int64_t startTotal, int64_t endTotal, int bars, int64_t startTick) {
		Track& tr = track[t];
		if (!dub.on)
			atticPush();  // (lot1512 resample, nuit) UNDO > 1: the spare's take kept
		takeTurns(t);
		int old = tr.buf;
		spareTake = tr.take;
		tr.buf = ringBuf;
		ringBuf = spareBuf;
		spareBuf = old;
		tr.take.gen = ++genCounter;
		tr.take.frames = static_cast<int>(endTotal - startTotal);
		tr.take.start = static_cast<int>(startTotal % cap);
		// (2026-11-05, son) The frames before the bar line that the buffer still
		// holds of this recording (not older than the ring's start, not
		// overwritten by the end of the take).
		tr.take.pre = static_cast<int>(std::max<int64_t>(0, std::min<int64_t>({startTotal - ringSince, static_cast<int64_t>(cap) - tr.take.frames - 1,
		                                                                        static_cast<int64_t>(0.05 * sr)})));
		ringSince = ringTotal;  // the new ring (the old spare) begins here
		tr.take.alike = junctionAlike(t);
		tr.take.recBars = bars;
		tr.take.meter = static_cast<int8_t>(grabMeter >= 0 ? grabMeter : core::meter::id());  // (lot2012 mesure2)
		grabMeter = -1;
		tr.take.recRate = sr;
		tr.take.fromIn = ringSrc == kSrcJacks;  // (corr flux F9)
		tr.take.make = makeOf(ringSrc);  // what the ring recorded (RETRO: maybe not the track's source)
		tr.bars = bars;
		tr.playing = true;
		tr.queuedStart = tr.queuedStop = false;
		tr.startTick = startTick;
		tr.ov = false;
		tr.pendSlice = -1;
		tr.sliceWait = false;
		tr.phase = phaseNow(t);
		tr.corr = 0.0;
		fadeStart(t, false);  // a FADE going out ends here: the new take plays
		if (ringMarks > 0)  // (moteurs) the splices marked while it recorded
			if (genes::Marks* m = marksFor(tr.take.gen))
				for (int i = 0; i < ringMarks; i++)
					if (ringMark[i] > startTotal && ringMark[i] < endTotal)
						m->add(static_cast<int>(ringMark[i] - startTotal), tr.take.frames);
		ringReset();
	}
	/// Capture `bars` bars into track `t` from the next bar line. 0 = done, else a reason.
	enum Refusal { OK = 0, R_STOPPED, R_BUSY, R_TOO_LONG, R_EMPTY, R_MASTER, R_MODES, R_NOTHING, R_SELF };  // (lot1512 resample) R_SELF
	int armCapture(int t, int bars) {
		if (!running)
			return R_STOPPED;
		if (busy() || !spareReady())  // (v10) the spare becomes the ring
			return R_BUSY;
		if (!fits(bars))
			return R_TOO_LONG;
		follow(t);
		cap_.track = t;
		cap_.bars = bars;
		cap_.armed = true;
		cap_.active = false;
		return OK;
	}
	void cancelCapture() { cap_ = Capture{}; }
	/// Retro: the last `bars` bars (fewer when the ring holds fewer). `got` = the bars taken.
	int retro(int t, int bars, int& got) {
		got = 0;
		if (busy() || !spareReady())  // (v10)
			return R_BUSY;
		// (2026-11-05) the memory, whatever track it goes to: what was heard
		// (the surface says when its source is not the track's).
		if (!running) {
			double fpb = meterBarFrames();  // (lot2012 mesure2)
			int have = static_cast<int>(std::min<int64_t>(ringTotal, cap) / fpb);
			got = std::min(bars, have);
			if (got <= 0)
				return R_NOTHING;
			int64_t L = static_cast<int64_t>(std::lround(got * fpb));
			grab(t, ringTotal - L, ringTotal, got, 0);
			return OK;
		}
		int have = ringBars();
		got = std::min(bars, have);
		if (got <= 0)
			return R_NOTHING;
		int64_t end = barAt[(barCount - 1) % (kMaxBars + 1)];
		int64_t from = barAt[(barCount - 1 - got) % (kMaxBars + 1)];
		grab(t, from, end, got, lastBarTick - static_cast<int64_t>(got) * core::meter::ticksPerBar());  // (lot2012 mesure2)
		return OK;
	}
	/// Overdub on track `t` (passes until stopDub()).
	int startDub(int t) {
		Track& tr = track[t];
		if (tr.take.empty())
			return R_EMPTY;
		if (busy() || !spareReady())  // (v10) the dub writes the spare
			return R_BUSY;
		if (sourceOf(t) == kSrcMaster)
			return R_MASTER;
		if (trackSource(sourceOf(t)) == t)  // (lot1512 resample) a dub of its own output: a feedback, refused
			return R_SELF;
		if (half(t) || rev(t) || kb(pOneShot(t)))  // (2026-11-13, ultime) a one-shot track has no loop to dub
			return R_MODES;
		if (!running || !tr.playing)
			return R_STOPPED;
		int P = static_cast<int>(std::lround(playFrames(t)));
		if (P > cap || P < 2)
			return R_TOO_LONG;
		follow(t);
		dub = Dub{};
		dub.track = t;
		dub.on = true;
		dub.playFrames = P;
		dub.waiting = true;  // (v6, R5) it started at once, anywhere in the bar
		return OK;
	}
	/// Record again: the pass in progress ends without the input, then the dub
	/// stops. (v6) Still waiting for its bar line: the dub is let go.
	void stopDub() {
		if (dub.on && dub.waiting)
			dub = Dub{};
		else if (dub.on)
			dub.stopping = true;
	}
	/// Undo while dubbing: the pass in progress is dropped (the track keeps the
	/// take of the last complete pass).
	void dropDub() { dub = Dub{}; }
	/// The take before the last complete pass (what the surface keeps for Undo).
	Take passOld;
	void finishPass() {
		Track& tr = track[dub.track];
		int old = tr.buf;
		passOld = tr.take;
		bool joined = dub.playFrames == tr.take.frames && (tr.take.joined || junctionFrames(dub.track) > 0.0);
		tr.buf = spareBuf;
		spareBuf = old;
		float rate = tr.take.recRate;
		tr.take.gen = ++genCounter;
		tr.take.frames = dub.playFrames;
		tr.take.start = 0;
		tr.take.pre = 0;
		tr.take.recBars = tr.bars;
		tr.take.recRate = rate;
		if (dub.playFrames == passOld.frames)
			copyMarks(passOld.gen, tr.take.gen);  // (moteurs) its splices stay
		tr.take.joined = joined;
		tr.take.alike = 0.f;
		forgetFile(tr.take);  // (2026-12-11) the spare past the pass holds no zeros
		event = EV_DUB_PASS;
		eventTrack = dub.track;
		if (dub.stopping) {
			// The dub ends: the spare keeps the take before this pass (Undo).
			spareTake = passOld;
			event = EV_DUB_ENDED;
			dub = Dub{};
		}
		else {
			// The next pass writes the spare at once: the take before this one goes
			// to the attic (AUDIO UNDO past 1), else no Undo of this one past it.
			spareTake = passOld;
			atticPush();
			spareTake = Take{};
			dub.written = 0;
		}
	}
	/// The ring takes track `t`'s source now (a capture or a dub on another
	/// source than the selected track's must not count the old frames).
	void follow(int t) {
		memSrc = sourceOf(t);  // (2026-11-05) the memory stays on it after
		if (sourceOf(t) != ringSrc) {
			ringSrc = sourceOf(t);
			ringReset();
		}
	}
	/// Undo / Redo: track `t` back to the take `want`. False: that audio is no
	/// longer kept (only the last take replaced is: one level of audio).
	bool restoreTake(int t, const Take& want) {
		Track& tr = track[t];
		if (want.gen == tr.take.gen) {
			// (2026-12-11) a File BPM / RAW undone: the same audio fitted again.
			if (want.isFile() && (want.fileBpm != tr.take.fileBpm || want.raw != tr.take.raw || want.frames != tr.take.frames))
				setFileTempo(t, want.fileBpm, want.raw);
			return true;
		}
		if (cap_.track == t)
			cancelCapture();
		if (dub.on && dub.track == t)
			dub = Dub{};
		if (copy.dst == t || copy.src == t) {
			track[copy.dst].copying = false;
			copy = Copy{};
		}
		if (want.gen == 0) {
			ghostStart(t);
			if (userOut[t].on && userOut[t].take.gen == 0) {  // empty in the User entry (its Redo), or before it (its Undo)
				std::swap(tr.buf, userOut[t].buf);
				std::swap(tr.take, userOut[t].take);
				tr.playing = tr.queuedStart = tr.queuedStop = false;
				return true;
			}
			// Back to empty: the take waits in the spare (Redo).
			if (!dub.on)
				atticPush();  // (lot1512 resample, nuit)
			int old = tr.buf;
			tr.buf = spareBuf;
			spareBuf = old;
			spareTake = tr.take;
			tr.take = Take{};
			tr.playing = tr.queuedStart = tr.queuedStop = false;
			return true;
		}
		if (spareTake.gen != want.gen) {
			// (lot1512 resample, nuit) AUDIO UNDO: a take of the attic (the one now takes its place: Redo)
			const int n = atticCount.load(std::memory_order_relaxed);
			for (int i = 0; i < n; i++)
				if (attic[i].take.gen == want.gen && want.gen != 0) {
					takeTurns(t);
					std::swap(tr.buf, attic[i].buf);
					std::swap(tr.take, attic[i].take);
					tr.ov = false;
					tr.copying = false;
					resync(t);
					return true;
				}
			for (UserOut& u : userOut)
				if (u.take.gen == want.gen) {  // replaced by a User entry (the one now takes its place: Redo)
					takeTurns(t);
					std::swap(tr.buf, u.buf);
					std::swap(tr.take, u.take);
					tr.ov = false;
					tr.copying = false;
					resync(t);
					return true;
				}
			return false;
		}
		takeTurns(t);
		std::swap(tr.buf, spareBuf);
		std::swap(tr.take, spareTake);
		tr.ov = false;
		tr.copying = false;
		resync(t);
		return true;
	}
	/// Delete: the track's take goes to the spare (Undo brings it back); `user`: to userOut.
	void clear(int t, bool user = false) {
		Track& tr = track[t];
		if (cap_.track == t)
			cancelCapture();
		if (dub.on && dub.track == t)
			dub = Dub{};
		if (copy.dst == t || copy.src == t)
			copy = Copy{};
		if (user) {
			userOut[t].on = true;
			if (tr.take.empty())
				userOut[t].take = Take{};  // nothing to find there
		}
		if (tr.take.empty())
			return;
		// (v10 console) A take that sounds fades out over 5 ms where it was.
		ghostStart(t);
		if (user) {
			std::swap(tr.buf, userOut[t].buf);
			userOut[t].take = tr.take;
			tr.take = Take{};
		}
		else if (dub.on) {
			// (v6, R1) a dub on another track writes the spare: the take is let
			// go without passing by it (no Undo of the audio), the dub goes on.
			tr.take = Take{};
		}
		else {
			atticPush();  // (lot1512 resample, nuit)
			int old = tr.buf;
			tr.buf = spareBuf;
			spareBuf = old;
			spareTake = tr.take;
			tr.take = Take{};
		}
		tr.playing = tr.queuedStart = tr.queuedStop = false;
		tr.ov = false;
		tr.copying = false;
	}
	/// Duplicate: track `src`'s take into `dst` (a little at each sample; the
	/// old take of `dst` goes to the spare).
	int duplicate(int src, int dst) {
		if (src == dst || track[src].take.empty())
			return R_EMPTY;
		if (busy() || !spareReady())  // (v10) the copy goes into the spare
			return R_BUSY;
		if (track[src].take.frames > roomOf(spareBuf))  // (2026-12-11) a long file: the spare is the engine's size
			return R_TOO_LONG;
		atticPush();  // (lot1512 resample, nuit)
		if (track[src].take.frames > roomOf(spareBuf) || buffer[spareBuf].empty())
			return R_BUSY;  // the attic's buffer not ready yet
		Track& d = track[dst];
		ghostStart(dst);
		d.gain = 0.f;  // it rests until it starts (the copy was heard at the level left)
		int old = d.buf;
		d.buf = spareBuf;
		spareBuf = old;
		spareTake = d.take;
		d.take = track[src].take;
		forgetFile(d.take);  // (2026-12-11) a copy: its length stays as it is
		d.take.gen = ++genCounter;
		d.take.start = 0;
		d.take.pre = 0;
		d.bars = track[src].bars;
		d.playing = false;
		d.queuedStart = d.queuedStop = false;
		d.ov = false;
		d.copying = true;
		copy.src = src;
		copy.dst = dst;
		copy.srcGen = track[src].take.gen;
		copy.pos = 0;
		copyMarks(track[src].take.gen, d.take.gen);  // (moteurs)
		return OK;
	}
	void runCopy() {
		if (copy.dst < 0)
			return;
		Track& s = track[copy.src];
		Track& d = track[copy.dst];
		if (s.take.gen != copy.srcGen) {
			// The source changed under the copy (a pass ended): start again.
			if (s.take.empty()) {
				d.copying = false;
				d.take = Take{};
				copy = Copy{};
				return;
			}
			copy.srcGen = s.take.gen;
			uint32_t g = d.take.gen;
			if (s.take.frames > roomOf(d.buf)) {  // (2026-12-11) grew past the spare (a File BPM turned)
				d.copying = false;
				d.take = Take{};
				copy = Copy{};
				return;
			}
			d.take = s.take;
			forgetFile(d.take);
			d.take.gen = g;
			d.take.start = 0;
			d.take.pre = 0;
			copy.pos = 0;
		}
		const int16_t* from = buffer[s.buf].data();
		int16_t* to = buffer[d.buf].data();
		int n = std::min(2048, s.take.frames - copy.pos);
		for (int i = 0; i < n; i++) {
			size_t a = static_cast<size_t>((s.take.start + copy.pos + i) % wrapOf(s.take)) * 2;
			size_t b = static_cast<size_t>(copy.pos + i) * 2;
			to[b] = from[a];
			to[b + 1] = from[a + 1];
		}
		copy.pos += n;
		if (copy.pos >= s.take.frames) {
			d.copying = false;
			event = EV_COPIED;
			eventTrack = copy.dst;
			copy = Copy{};
		}
	}

	/// Start / stop on the next bar line (now when `now`).
	// --- (v2) FADE ----------------------------------------------------------------------
	float fadeBeats(int t) const { return kFadeBeats[std::max(0, std::min(5, ki(pFade(t))))]; }
	/// A start / stop of track `t` fades: FADE on, a loop (a one-shot has its own edges).
	bool fadeOn(int t) const { return fadeBeats(t) > 0.f && !kb(pOneShot(t)); }
	/// Track `t` plays, or will on the bar line, and is not fading out to its stop.
	bool goingOn(int t) const {
		const Track& tr = track[t];
		return (tr.playing && !tr.queuedStop && !tr.fadingOut) || tr.queuedStart;
	}
	/// The track starts: from silence when it fades, else at once (as before).
	void fadeStart(int t, bool fade) {
		Track& tr = track[t];
		tr.fadingOut = false;
		tr.fadingIn = fade && fadeOn(t);
		tr.fade = tr.fadingIn ? 0.f : 1.f;
	}
	/// The track stops: fades out to its stop, or stops now (as before).
	void fadeStop(int t, bool fade) {
		Track& tr = track[t];
		if (fade && running && fadeOn(t) && tr.playing && tr.fade > 0.f) {
			tr.fadingOut = true;
			tr.fadingIn = false;
			return;
		}
		tr.playing = false;
		tr.fadingIn = tr.fadingOut = false;
	}
	/// One sample of the fades of track `t` (before its gain).
	void fadeSample(int t) {
		Track& tr = track[t];
		float beats = fadeBeats(t);
		if (beats <= 0.f) {  // FADE turned off meanwhile: where it was going, at once
			if (tr.fadingOut)
				tr.playing = false;
			tr.fade = tr.fadingOut ? 0.f : 1.f;
			tr.fadingIn = tr.fadingOut = false;
			return;
		}
		float step = bpm / (60.f * beats * std::max(1000.f, sr));
		if (tr.fadingIn) {
			tr.fade += step;
			if (tr.fade >= 1.f) {
				tr.fade = 1.f;
				tr.fadingIn = false;
			}
		}
		else {
			tr.fade -= step;
			if (tr.fade <= 0.f) {
				tr.fade = 0.f;
				tr.fadingOut = false;
				tr.playing = false;
			}
		}
	}
	/// `fade` false: no fade whatever FADE says (Undo, a patch, the bank, the
	/// rack crossfader, a file loaded: a state put back, not a gesture).
	void askPlay(int t, bool play, bool now, bool fade = true) {
		Track& tr = track[t];
		if (play && tr.take.empty())
			return;
		if (play)
			tr.sliceWait = false;
		// (v2) Asked to play while it fades out: it comes back from where it
		// is, in phase (fading in again when it fades).
		if (play && tr.fadingOut) {
			tr.queuedStart = tr.queuedStop = false;
			tr.fadingOut = false;
			tr.fadingIn = fade && fadeOn(t);
			if (!tr.fadingIn)
				tr.fade = 1.f;
			return;
		}
		if (!running || now) {
			tr.queuedStart = tr.queuedStop = false;
			if (play && !tr.playing) {
				tr.playing = true;
				tr.startTick = core::meter::barStart(tick);
				tr.phase = phaseNow(t);
				tr.corr = 0.0;
				tr.ov = false;
				fadeStart(t, fade && running);  // (v2)
			}
			else if (!play)
				fadeStop(t, fade);  // (v2) as before: playing = false
			return;
		}
		tr.queuedStart = play && !tr.playing;
		tr.queuedStop = !play && tr.playing && !tr.fadingOut;
		tr.queuedFade = fade;  // (v2)
	}
	/// A slice: on the next quantize point; `hold` = it loops while held.
	void slice(int t, int k, bool hold, float force = core::velvol::kPlain) {
		Track& tr = track[t];
		if (tr.take.empty() || !running)
			return;
		if (!tr.playing) {
			tr.playing = true;
			tr.queuedStart = tr.queuedStop = false;
			tr.startTick = core::meter::barStart(tick);
			tr.phase = phaseNow(t);
			tr.corr = 0.0;
			tr.sliceWait = !stutter;  // the loop was heard from the clock's place until the slice
		}
		tr.pendSlice = std::max(0, std::min(nSl(t) - 1, k));
		tr.pendHold = hold;
		tr.pendForce = force;
	}
	void sliceRelease(int t) {
		Track& tr = track[t];
		tr.pendHold = false;
		tr.ovHold = false;
	}
	/// FILL held or let go: a step already drawn ahead that asks for it is drawn again.
	void fillIs(bool on) {
		if (on == laneFill)
			return;
		laneFill = on;
		for (int t = 0; t < kTracks; t++) {
			const Track& tr = track[t];
			if (!laneOn[t] || !tr.playing || tr.laneK < 0)
				continue;
			const int n = laneN(t), next = (tr.laneK + 1) % n;
			const LaneStep& s = ls(t, next);
			if (s.cond != core::TC_FILL && s.cond != core::TC_NOT_FILL)
				continue;
			const int64_t c = std::max(1, cycleTicks(t));
			const int64_t pass = tick >= tr.startTick ? (tick - tr.startTick) / c : 0;
			laneDraw(t, next, next == 0 ? pass + 1 : pass, c / n);
		}
	}
	/// The tracks with a step on FILL or !FILL: FILL plays those, not the STUTTER over them.
	uint8_t fillLanes() const {
		uint8_t m = 0;
		for (int t = 0; t < kTracks; t++)
			for (int k = 0; laneOn[t] && k < laneN(t); k++)
				if (lane[t][k].on() && (lane[t][k].cond == core::TC_FILL || lane[t][k].cond == core::TC_NOT_FILL))
					m = static_cast<uint8_t>(m | (1u << t));
		return m;
	}
	uint8_t stutSkip = 0;  // the tracks this STUTTER leaves alone (FILL's), until it ends
	void setStutter(bool on) {
		if (on == stutter)
			return;
		stutter = on;
		stutterTicks = core::kRepeatRateTicks[std::max(0, std::min(7, ki(pG(G_STUT))))];
		for (int t = 0; t < kTracks; t++) {
			Track& tr = track[t];
			if (on)
				tr.sliceWait = false;  // a slice waits for the STUTTER's end: not in silence
			if (!tr.playing || tr.take.empty() || ((stutSkip >> t) & 1u))
				continue;
			if (on) {
				if (!shotPath(t))
					beginJump(t);  // the head goes on under the 1.5 ms edge (it fell to 0 at once)
				double P = playFrames(t);
				double len = static_cast<double>(stutterTicks) / cycleTicks(t) * P;
				tr.ovStart = timeline(t);
				tr.ovLen = std::max(16.0, len);
				tr.ovPos = 0.0;
				tr.ov = true;
				tr.ovHold = true;
				tr.forceG = 1.f;  // a STUTTER: the loop as it is
				tr.hitVel = core::velvol::kPlain;
				hardIn(t);
			}
			else if (tr.ov) {
				beginJump(t);
				tr.ov = false;
				hardIn(t);
			}
		}
		if (!on)
			stutSkip = 0;
	}

	// --- (reana3) SCRATCH (Scratch.hpp) ----------------------------------------------
	/// Track `t` can be scratched: it plays a loop on the clock.
	bool scratchable(int t) const {
		return t >= 0 && t < kTracks && running && track[t].playing && !track[t].take.empty() && !track[t].copying && !kb(pOneShot(t)) && keysTrack != t;
	}
	/// The record caught where the head of `t` is; a gesture of two STUTTER lengths.
	bool scratchCatch(int t) {
		if (!scratchable(t) || (scr.on() && scr.track != t && scr.mix > 0.f))
			return false;
		int s = std::max(0, std::min(7, ki(pG(G_STUT))));
		bool same = scr.on() && scr.track == t;
		scr.track = t;
		scr.held = true;
		scr.ticks = std::max(2, 2 * core::kRepeatRateTicks[s]);
		scr.anchor = contentOf(t, timeline(t));
		scr.span = kScratchSpan * scr.ticks * samplesPerTick() * std::fabs(stepOf(t));
		scr.u = 0.0;
		if (!same) {
			scr.mix = 0.f;
			scr.gate = 1.f;
		}
		return true;
	}
	/// The moves (Shift + Repeat held): `move`, one of ScratchMove.
	bool scratchBegin(int t, int move) {
		if (!scratchCatch(t))
			return false;
		scr.hand = false;
		scr.move = move;
		scr.now = scr.moveOf();
		return true;
	}
	/// The move of the next gestures (a scene while Repeat is held).
	void scratchMove(int move) {
		scr.move = move;
		if (scr.on() && !scr.hand && scr.u < 0.02)
			scr.now = scr.moveOf();
	}
	/// The platter (Shift + the strip): the finger on it.
	bool scratchHand(int t) {
		if (!scratchCatch(t))
			return false;
		scr.hand = true;
		scr.handPos = scr.handGoal = 0.0;
		scr.handRef = -1.f;
		return true;
	}
	/// The strip under the finger (0..1): the record follows it.
	void scratchHandAt(float strip) {
		if (!scr.on() || !scr.hand)
			return;
		if (scr.handRef < 0.f)
			scr.handRef = strip;
		scr.handGoal = (strip - scr.handRef) * kScratchHandSpans;
	}
	/// Let go: back on the clock (5 ms).
	void scratchEnd() { scr.held = false; }
	/// One sample of the scratch on track `t`, over the clock's head (l, r).
	void scratchSample(int t, float& l, float& r) {
		Scratch& c = scr;
		double pos = 0.0;
		float g = 1.f;
		if (c.hand) {
			c.handPos += (c.handGoal - c.handPos) / (1.0 + 0.008 * sr);  // the weight of the platter (8 ms)
			pos = c.handPos;
		}
		else {
			scratchShape(c.now, c.u, pos, g);
			c.u += 1.0 / (c.ticks * samplesPerTick());
			if (c.u >= 1.0) {
				c.u -= std::floor(c.u);
				c.now = c.moveOf();
			}
		}
		c.gate += (g - c.gate) / (1.f + 0.001f * sr);  // the fader's edge: 1 ms
		float ramp = 1.f / (0.005f * sr);
		c.mix = c.held ? std::min(1.f, c.mix + ramp) : std::max(0.f, c.mix - ramp);
		if (!c.held && c.mix <= 0.f) {
			c.track = -1;
			return;
		}
		float sl, sR;
		readTake(t, c.anchor + pos * c.span, sl, sR);
		l = l * (1.f - c.mix) + sl * c.gate * c.mix;
		r = r * (1.f - c.mix) + sR * c.gate * c.mix;
	}

	// --- the clock ---------------------------------------------------------------------
	void onTransportReset() {
		tick = 0;
		cancelCapture();
		barCount = 0;
		for (Track& tr : track) {
			tr.startTick = 0;
			tr.phase = 0.0;
			tr.corr = 0.0;
		}
	}
	/// One tick of Core (24 ppqn), before the sample it falls on.
	void onTick(int64_t now) {
		tick = now;
		tickSeen = true;
		sinceTick = 0;
		bool bar = core::meter::isBarLine(now);
		const double late = straight >= 0.0 ? straight - static_cast<double>(now) : 0.0;
		if (bar)
			barLate = late;
		tickLate = std::fabs(late - barLate) * samplesPerTick() < 1.5 ? 0.0 : late - barLate;  // under a sample and a half: the whole ticks
		if (bar) {
			// Capture: ends here (the ring then starts again on this bar line), or starts here.
			if (cap_.active && now - cap_.startTick >= static_cast<int64_t>(cap_.bars) * barmap::steps(cap_.meter) * (core::kPPQN / 4)) {  // (lot2012 mesure2) bars of its meter
				int t = cap_.track;
				int bars = cap_.bars;
				const int capMeter = cap_.meter;
				int64_t st = cap_.startTick, from = cap_.startTotal;
				cap_ = Capture{};
				if (ringTotal - from > cap || !spareReady()) {  // (v10) no spare to become the ring: given up
					event = EV_TOO_LONG;
					eventTrack = t;
				}
				else {
					grabMeter = capMeter;
					grab(t, from, ringTotal, bars, st);
					event = EV_CAPTURED;
					eventTrack = t;
				}
			}
			barAt[barCount % (kMaxBars + 1)] = ringTotal;
			barCount++;
			lastBarTick = now;
			if (dub.on && dub.waiting) {
				dub.waiting = false;  // (v6, R5) the dub's first pass starts on the bar line
				atticPush();          // (lot1512 resample, nuit) UNDO > 1: kept in the attic
				spareTake = Take{};   // the spare is written now: what it held is gone
				event = EV_DUB_STARTED;
				eventTrack = dub.track;
			}
			if (cap_.armed) {
				cap_.armed = false;
				cap_.active = true;
				cap_.startTick = now;
				cap_.startTotal = ringTotal;
				cap_.src = sourceOf(cap_.track);
				cap_.meter = static_cast<int8_t>(core::meter::id());  // (lot2012 mesure2) its bars: the rack's meter's
				event = EV_CAPTURE_STARTED;
				eventTrack = cap_.track;
			}
			for (int t = 0; t < kTracks; t++) {
				Track& tr = track[t];
				// (v6, R7) QUANT: a start waits for the phrase (loop end: the same,
				// the track has no loop going yet); a stop for the loop's end or
				// the phrase.
				int qm = ki(pQuant(t));
				int64_t L = std::max(1, cycleTicks(t));
				const int64_t mo = core::meter::current().origin;  // (lot2012 mesure2) the phrase from the meter's bar lines (0 in 4/4)
				if (tr.queuedStart && qm != kQuantBar && !tr.playing && floorMod64(now - mo, L) != 0)
					continue;
				if (tr.queuedStop && !tr.queuedStart && qm != kQuantBar && tr.playing
				    && floorMod64(qm == kQuantLoop ? now - tr.startTick : now - mo, L) != 0)
					continue;
				if (tr.queuedStart && !tr.take.empty()) {
					tr.playing = true;
					tr.startTick = now;
					tr.phase = 0.0;
					tr.corr = 0.0;
					tr.ov = false;
					fadeStart(t, tr.queuedFade);  // (v2)
				}
				if (tr.queuedStop)
					fadeStop(t, tr.queuedFade);  // (v2) as before: playing = false
				tr.queuedStart = tr.queuedStop = false;
			}
		}
		double spt = samplesPerTick();
		for (int t = 0; t < kTracks; t++) {
			Track& tr = track[t];
			if (!tr.playing || tr.take.empty())
				continue;
			// The phase locked to the ticks.
			double want = expectedPhase(t, now);
			double err = want - tr.phase;
			err -= std::floor(err + 0.5);
			double P = playFrames(t);
			if (std::fabs(err) * P > 0.01 * sr * std::fabs(stepOf(t))) {
				if (!tr.ov && !shotPath(t))  // its slices have no clock: the loop waits in phase, unheard
					beginJump(t);
				tr.phase = want;
				tr.corr = 0.0;
			}
			else
				tr.corr = err / spt;
			// A slice waiting for its quantize point.
			int q = kQuantTicks[std::max(0, std::min(3, ki(pG(G_QUANT))))];
			const bool qDue = q == core::kTicksPer16Steps ? core::meter::isBarLine(now) : floorMod64(now, q) == 0;  // (lot2012 mesure2) BAR: the meter's bar line
			if (tr.pendSlice >= 0 && qDue && !stutter) {
				beginJump(t);
				if (onsetsOn(t)) {  // (2026-11-13, ultime) the slice between its attacks
					tr.ovStart = sliceTl(t, tr.pendSlice);
					tr.ovLen = std::max(16.0, sliceTl(t, tr.pendSlice + 1) - tr.ovStart);
				}
				else {
					tr.ovStart = tr.pendSlice * P / nSl(t);
					tr.ovLen = P / nSl(t);
				}
				tr.ovPos = 0.0;
				tr.ov = true;
				tr.ovHold = tr.pendHold;
				tr.forceG = core::velvol::gain(velVol, tr.pendForce);
				tr.hitVel = tr.pendForce;
				tr.pendSlice = -1;
				hardIn(t);
				if (tr.sliceWait) {
					tr.sliceWait = false;
					if (audible(t) && !busy() && !tr.thruCur)
						tr.gain = 1.f;  // the attack is the slice's own (its 1.5 ms edge), as a one-shot's
				}
			}
		}
	}

	// --- audio ---------------------------------------------------------------------------
	/// One sample. `inL/inR`: the source of the ring (ringSource()), in volts;
	/// `jackL/jackR`: the IN jacks (monitor).
	void process(float inL, float inR, float jackL, float jackR) {
		if (lazy)
			fillSpare();  // (v10)
		// (2026-12-11, long WAV) A RAW file keeps its speed: its whole bars at a
		// tempo of Core that moved are counted again (no allocation: its pad).
		for (int t = 0; t < kTracks; t++) {
			const Take& k = track[t].take;
			if (k.raw && k.isFile() && std::fabs(k.rawBpm - bpm) > 0.005f)
				setFileTempo(t, k.fileBpm, true);
		}
		// The clock stopped: a capture waiting for its bar line is given up.
		if (!running && (cap_.armed || cap_.active))
			cancelCapture();
		// The ring follows its source (2026-11-05: the memory's, not the selection's).
		followSelection();
		int src = ringSource();
		if (src != ringSrc) {
			ringSrc = src;
			ringReset();
		}
		float ig = kv(pG(G_INGAIN));
		float wl = inL * ig, wr = inR * ig;
		auto writeRing = [this](float rl, float rr) {
			int16_t* b = buffer[ringBuf].data();
			size_t a = static_cast<size_t>(ringTotal % cap) * 2;
			b[a] = toSample(rl);
			b[a + 1] = toSample(rr);
			ringTotal++;
			// A capture longer than the ring: given up at once.
			if (cap_.active && ringTotal - cap_.startTotal > cap) {
				event = EV_TOO_LONG;
				eventTrack = cap_.track;
				cap_ = Capture{};
			}
			float lv = std::max(std::fabs(rl), std::fabs(rr)) / 5.f;
			inLevel = lv > inLevel ? lv : inLevel * (1.f - 6.f / sr);
		};
		// (lot1512 resample) A track of RECOLTE as the ring's source: written
		// after the tracks, this sample's frame (the same frame index as a source
		// from outside: a capture keeps its first frame on beat 1).
		const int tapTrack = trackSource(src);
		tapWant = (tapTrack >= 0 ? 1u << tapTrack : 0u) | thruTapMask | extTapMask;
		if (tapTrack < 0)
			writeRing(wl, wr);
		{  // (lot 0812H entree) the IN jacks' peak and clip (nothing changes the sound)
			float ja = std::max(std::fabs(jackL), std::fabs(jackR));
			jackLevel = ja > jackLevel ? ja : jackLevel * (1.f - 2.3f / sr);
			if (ja >= 9.95f)
				jackClip = static_cast<int>(1.5f * sr);
			else if (jackClip > 0)
				jackClip--;
		}

		if (--coefCountdown <= 0) {
			// (v10 console) the knobs glide over 30 ms (they landed at once: a
			// click), the coefficients set every 4 samples while they glide
			// (steps of 32 samples clicked too), every 32 as before once there.
			coefCountdown = smMoving ? 4 : 32;
			if (smSr != sr) {
				smSr = sr;
				smC = 1.f - std::exp(-4.f / (0.03f * sr));
			}
			smMoving = false;
			float sw = std::max(-1.f, std::min(1.f, kv(pG(G_SWEEP)) + rackSweep));
			auto glide = [this](float& v, float to) {
				v += (smInit ? smC : 1.f) * (to - v);
				if (std::fabs(to - v) < 1e-4f)
					v = to;
				else
					smMoving = true;
			};
			for (int t = 0; t < kTracks; t++) {
				// (lot 0812F recolte, G11) a FILTER lock of the step playing (no step: the knob)
				glide(filtSm[t], laneOn[t] ? laneLock(t, false, kv(pT(t, T_FILTER))) : kv(pT(t, T_FILTER)));
				glide(resoSm[t], kv(pT(t, T_RESO)));
				// (lot2012 filtres3) the MODEL's: FILTER over its whole travel, 20 Hz .. 23.5 kHz
				track[t].fModel = core::ownFilterModel(kv(pFModel(t)));
				track[t].fEnv = kv(pFEnv(t));
				shapeSet(t, coefCountdown);  // (29/12)
				if (!shpMoves(t))
					track[t].filter.set(filtSm[t], resoSm[t], sr);
				track[t].fOct = (filtSm[t] + 1.f) * 5.1f;
				track[t].fReso = resoSm[t];
				if (!deformed(t))
					deformSt[t].wowFresh = 0;  // its line rests: old sound
			}
			glide(sweepSm, sw);
			smInit = true;
			thruMask = thruTapMask = 0;  // (lot1512 resample)
			for (int t = 0; t < kTracks; t++)
				if (thruOn(t)) {
					thruMask |= 1u << t;
					if (trackSource(sourceOf(t)) >= 0)
						thruTapMask |= 1u << trackSource(sourceOf(t));
				}
			sweep.set(sweepSm, 0.3f, sr);
		}

		runCopy();
		if (dub.on) {
			if (tapTrack >= 0)  // (lot1512 resample) a track's output: the frame before (one sample late)
				dubSample(tapL[tapTrack] * ig, tapR[tapTrack] * ig);
			else
				dubSample(wl, wr);
		}

		float mixL = 0.f, mixR = 0.f;
		float cAL = 0.f, cAR = 0.f, cBL = 0.f, cBR = 0.f;  // (2026-11-05) to Core's shared FX
		float cCD[4] = {};  // (v1 coherence) C L, C R, D L, D R
		const float ramp = 1.f / (0.005f * sr);
		if (scr.on() && !scr.held) {  // SCRATCH let go on a track nobody hears (muted, THRU, one-shot, KEYS): no fade to wait for
			const int t = scr.track;
			if (track[t].thruCur || shotPath(t) || (track[t].gain <= 0.f && !((tapWant >> t) & 1u))) {
				scr.mix = 0.f;
				scr.track = -1;
			}
		}
		for (int t = 0; t < kTracks; t++) {
			Track& tr = track[t];
			{  // (lot1512 resample) THRU: its source live (off: as before)
				const bool want = (thruMask >> t) & 1u;
				if (tr.thruCur != want && tr.gain <= 0.f)
					tr.thruCur = want;
				tr.thruSw = tr.thruCur != want;
				if (tr.thruCur) {
					thruSample(t, ramp, mixL, mixR, cAL, cAR, cBL, cBR, cCD);
					continue;
				}
			}
			if ((tapWant >> t) & 1u)
				tapL[t] = tapR[t] = 0.f;  // (lot1512 resample) at rest: nothing
			if (kb(pOneShot(t)) || keysTrack == t) {  // (2026-11-13, ultime) PLAY one-shot: no clock; (r2) KEYS too
				oneShotSample(t, ramp, mixL, mixR, cAL, cAR, cBL, cBR, cCD);
				continue;
			}
			if (tr.seenKey != playKey(t)) {
				if (tr.seenKey < 0)
					tr.seenKey = playKey(t);  // the first sample: nothing changed (a patch plays as before)
				else
					resync(t);  // (v10) START / HALF / REV changed from anywhere: crossfaded
			}
			if ((tr.fadingIn || tr.fadingOut) && running)  // (v2) FADE
				fadeSample(t);
			bool active = running && tr.playing && !tr.take.empty() && !tr.copying;
			// (lot1512 resample) a track captured from its own output plays on (the take changes at the end)
			bool on = active && audible(t) && !((cap_.armed || cap_.active) && cap_.track == t && tapTrack != t) && !tr.thruSw && !tr.sliceWait;
			float target = on ? 1.f : 0.f;
			if (tr.gain <= 0.f && target > 0.f)  // (lot 29) a loop that starts on its kick: the kick whole (5 ms of ramp took its head)
				tr.gainUp = attackAt(t, contentOf(t, timeline(t)), stepOf(t)) ? 1.f / (0.0004f * sr) : ramp;
			tr.gain += tr.gain < target ? std::min(std::max(ramp, tr.gainUp), target - tr.gain) : -std::min(ramp, tr.gain - target);
			if (tr.gain <= 0.f)
				xfRest(t);  // (r2) silent (muted, stopped): the rack crossfader's gain back to 1
			// A playing track keeps its phase while it is silent (muted, captured
			// into); a stopped one fades out over 5 ms, then rests.
			if ((!active && tr.gain <= 0.f) || tr.take.empty() || tr.copying) {
				// (v2) At rest: a fade that was going out ends as its stop (the
				// clock stopped meanwhile), the next start begins whole.
				if (tr.fadingOut)
					tr.playing = false;
				tr.fade = 1.f;
				tr.fadingIn = tr.fadingOut = false;
				tr.outL = tr.outR = 0.f;
				tr.meter *= 0.9995f;
				tr.xfLeft = 0;
				tr.st.reset();  // (sons2, breaks)
				tr.laneK = -1;  // (lot 0812F recolte) its next start draws its step again
				shpKey[t] = -1;  // (29/12) its envelopes start with it
				grainTurn(t, ramp, true);
				xfRest(t);  // (r2)
				if (scr.track == t)
					scr.track = -1;  // (reana3) a stopped track lets the record go
				if (tr.ghostLeft > 0)
					ghostSample(t, mixL, mixR);  // (v10) a deleted take fading out
				continue;
			}
			// (lot 0812F recolte, G11) the steps (an empty lane: nothing)
			if (laneOn[t])
				laneSample(t);
			else {
				tr.laneG = std::min(1.f, tr.laneG + 1.f / (0.002f * sr));
				tr.laneAdd -= std::max(-1.f / (0.002f * sr), std::min(1.f / (0.002f * sr), tr.laneAdd));
			}
			double P = playFrames(t);
			double step = stepOf(t);
			double tl = timeline(t);
			double pos = contentOf(t, tl);
			tr.lastPos = pos;  // (v10) for a resync's crossfade
			tr.lastStep = step;
			float l = 0.f, r = 0.f;
			const bool tapped = (tapWant >> t) & 1u;  // (lot1512 resample) read even muted
			if (tr.gain > 0.f || tapped) {
				// A dip of a millisecond where the take or the timeline wraps.
				const double d = 0.0015 * tr.take.recRate;
				double a = modTake(pos, static_cast<double>(tr.take.frames));
				if (a < 0.0)
					a += tr.take.frames;
				// (2026-11-05, son) With the frames before the bar line in the
				// buffer, the end of the take crossfades into them (equal power,
				// 10 ms): they lead into the first frame, no dip, no tick. REV
				// crosses the same place the other way. Without: the dip.
				double env = 1.0;
				double jf = junctionFrames(t);
				double fr = static_cast<double>(tr.take.frames);
				if (tr.hardGen != tr.take.gen) {  // (lot 29) a file that starts on its kick: the kick whole
					tr.hardGen = tr.take.gen;
					tr.hardStart = hardFirst(t);
				}
				auto readLoop = [&](double at, float& ol, float& orr, double inc) {
					readTake(t, at, ol, orr, inc);
					if (jf <= 0.0) {
						takeEdge(t, at, ol, orr);
						return;
					}
					double b = modTake(at, fr);
					if (b < 0.0)
						b += fr;
					if (b > fr - jf) {
						double u = (b - (fr - jf)) / jf;
						u = u * u * (3.0 - 2.0 * u);  // (lot 29) no corner at its two ends
						float pl, pr;
						readPre(t, b - fr, pl, pr);
						float c = static_cast<float>(std::cos(1.5707963267948966 * u)), sn = static_cast<float>(std::sin(1.5707963267948966 * u));
						float norm = 1.f / std::sqrt(1.f + 2.f * tr.take.alike * c * sn);  // alike: equal gain; else equal power
						c *= norm;
						sn *= norm;
						ol = ol * c + pl * sn;
						orr = orr * c + pr * sn;
					}
				};
				// (2026-11-05, son) PITCH keeps: the tempo moves the head, the
				// grains play the take at its own speed from where the head is.
				double natural = tr.take.recRate / sr * (rev(t) ? -1.0 : 1.0);
				// (2026-11-13, ultime) TRANSPOSE: the grains read faster or
				// slower than the speed they would have (keeps: the take's
				// own; follows: the tempo's), the head stays on the tempo.
				// 0 = as before.
				// (corr flux F9) an IN take, the tempo more than 10 % from its own: keeps (latched)
				if (tr.take.fromIn && tr.inKeepsGen != tr.take.gen && ki(pPitch(t)) == 0 && !tr.take.isFile()
				    && std::fabs(bpm / takeBpm(t) - 1.0) > kInKeepsRatio)
					tr.inKeepsGen = tr.take.gen;
				bool keeps = kb(pPitch(t)) || (inKeeps(t) && !half(t));
				int semis = transpose(t);
				if (semis != 0)
					natural = (keeps ? natural : step) * semiRatio(semis);
				// (sons2, breaks) PITCH stretch (Stretch.hpp): from the first sample the
				// head's speed is not the take's (or TRANSPOSE moves), then for good
				// (until the track rests, another take, another PITCH, REV).
				const float cloud = grainTurn(t, ramp, false);
				bool stretch = ki(pPitch(t)) == 2 && !rev(t) && cloud < 1.f;
				// The timeline's wrap: a seam only when the loop is not a whole
				// number of takes (LENGTH shorter than the take, START moved it).
				if (tr.overP != P || tr.overFr != fr) {
					tr.overP = P;
					tr.overFr = fr;
					tr.over = std::fmod(P, fr);
				}
				const bool cutShort = tr.over > 1.0 && tr.over < fr - 1.0;
				// (lot 29) the seams of the steps, of the slices' order and of a loop cut short
				const bool dips = tr.ov || (laneTakes[t] && laneOn[t]);  // a step that plays another track: the dip of before
				if (!dips && (laneOn[t] || orderOn[t] || cutShort))
					seamLook(t, pos, step, !(stretch && tr.st.on) && cloud < 1.f);
				else
					tr.seamOn = false;
				if (!stretch || tr.stGen != tr.take.gen) {
					tr.st.reset();
					tr.stGen = tr.take.gen;
				}
				// (moteurs) GENES take the place of the clock's head, 5 ms from one to the other.
				const float geneTo = genesHeard(t) ? 1.f : 0.f;
				if (geneMix[t] != geneTo) {
					if (geneMix[t] <= 0.f)
						gene[t].reset();
					geneMix[t] = geneTo > geneMix[t] ? std::min(geneTo, geneMix[t] + ramp) : std::max(geneTo, geneMix[t] - ramp);
				}
				if (geneMix[t] >= 1.f)
					tr.grainsOn = false;
				else if (cloud >= 1.f) {  // (r1) GRAINS: the cloud around the head (TRANSPOSE = its pitch)
					tr.grainsOn = false;
					grainSample(t, pos, natural, l, r);
				}
				else if (stretch && (tr.st.on || std::fabs(step - natural) > 1e-6 * std::fabs(natural))) {
					tr.grainsOn = false;
					struct Src {
						decltype(readLoop)& loop;
						const int16_t* b;
						int start, frames, cap;
						double inc;
						void read(double p, float& a, float& c) { loop(p, a, c, inc); }
						float mono(double p) const {
							// (moteurs) fmod and % only past a turn: 700 of them in the sample of a search
							const double n = static_cast<double>(frames);
							double f = p;
							if (f >= n || f <= -n)
								f = f >= n && f < 2.0 * n ? f - n : std::fmod(p, n);
							if (f < 0.0)
								f += frames;
							int at = start + static_cast<int>(f);
							size_t i = static_cast<size_t>(at < cap ? at : at % cap) * 2;
							return static_cast<float>(b[i]) + static_cast<float>(b[i + 1]);
						}
					} src{readLoop, buffer[tr.buf].data(), tr.take.start, tr.take.frames, wrapOf(tr.take), natural};
					int nh = onsetsReady(t) ? hitCount[t] : 0;
					tr.st.sample(src, pos, step, natural, hitAt[t], nh, tr.take.frames, sr, l, r);
				}
				else if (tr.grainsOn || ((keeps || semis != 0) && std::fabs(step - natural) > 1e-6 * std::fabs(natural))) {
					int G = std::max(64, static_cast<int>(kGrainSeconds * sr));
					const bool direct = !(keeps || semis != 0) || std::fabs(step - natural) <= 1e-6 * std::fabs(natural);
					if (direct) natural = step;
					else tr.directIn = G;
					// Keep both heads where they were when the pitch changed.
					if (tr.grainsOn && natural != tr.grainNat)
						for (int g = 0; g < 2; ++g)
							tr.grainStart[g] += (tr.grainNat - natural) * tr.grainAge[g];
					tr.grainNat = natural;
					if (!tr.grainsOn) {
						tr.grainsOn = true;
						tr.grainAge[0] = 0;
						tr.grainAge[1] = G / 2;
						tr.grainStart[0] = pos + (step - natural) * (G / 2);
						tr.grainStart[1] = pos - natural * (G / 2);
					}
					l = r = 0.f;
					for (int g = 0; g < 2; g++) {
						if (tr.grainAge[g] >= G) {
							// (lot 29) Its loudest moment on the head (it was 40 ms late an octave down, early an
							// octave up), and moved by 9.5 ms at most to where it goes on from the other grain:
							// started anywhere, the two cancelled each other 25 times a second on a held chord.
							tr.grainAge[g] = 0;
							tr.st.hop = G / 2;
							const GrainMono mono{buffer[tr.buf].data(), tr.take.start, tr.take.frames, wrapOf(tr.take)};
							tr.grainStart[g] = direct ? pos : tr.st.search(mono, tr.grainStart[1 - g] + natural * tr.grainAge[1 - g], pos + (step - natural) * (G / 2),
							                                0.0095 * tr.take.recRate, natural, sr);
						}
						double s0 = std::sin(3.141592653589793 * tr.grainAge[g] / G);
						float w = static_cast<float>(s0 * s0);
						float gl, gr;
						readLoop(tr.grainStart[g] + natural * tr.grainAge[g], gl, gr, natural);
						l += w * gl;
						r += w * gr;
						tr.grainAge[g]++;
					}
					if (direct && --tr.directIn <= 0) tr.grainsOn = false;
				}
				else {
					tr.grainsOn = false;
					readLoop(pos, l, r, step);
				}
				if (cloud > 0.f && cloud < 1.f && geneMix[t] < 1.f) {  // GRAINS being turned on or off
					float gl, gr;
					grainSample(t, pos, natural, gl, gr);
					l += (gl - l) * cloud;
					r += (gr - r) * cloud;
				}
				if (laneTakes[t] && laneOn[t] && !tr.ov)  // (lot1512 resample, nuit) a step plays another track
					stepTake(t, tl, l, r);
				if (cutShort && dips)
					env = std::min({env, tl / d, (P - tl) / d});
				if (tr.ov)
					// (lot 29) its end is the crossfade's (beginJump): faded out first, it came back whole
					// for the 3 ms of the jump: a step of 0.6 V on a pad, of 1.8 V on a bass, at each tap
					env = tr.ovIn > 0.0 ? std::min(env, tr.ovPos / tr.ovIn) : env;
				if (orderOn[t] && dips)  // (r1) the GEN of slices: a dip of a millisecond at each seam
					env = std::min(env, orderEdge(t, tl) / d);
				if (laneOn[t] && dips && !tr.ov)  // (lot 0812F recolte, G11) a dip at each seam of the steps
					env = std::min(env, laneEdge(t, tl) / d);
				env = std::max(0.0, env);
				l *= static_cast<float>(env);
				r *= static_cast<float>(env);
				if (shapeHears(t))  // (29/12) its envelopes start again
					shapeLoop(t, pos, step);
				forced(tr, tr.ov ? tr.forceG : 1.f, l, r);  // (lot 29) VEL>VOL: a slice under the finger
				if (tr.xfLeft > 0) {
					float ol, orr;
					readOld(t, ol, orr);
					ol *= tr.oldG;
					orr *= tr.oldG;
					float g = static_cast<float>(tr.xfLeft) / tr.xfLen, in = 1.f - g;
					if (tr.xfRise > 0) {  // (lot 29) a seam of the cuts
						auto turn = [](float u) { return 1.5707963f * u * u * (3.f - 2.f * u); };
						const int gone = tr.xfLen - tr.xfLeft;
						in = gone >= tr.xfRise ? 1.f : std::sin(turn(static_cast<float>(gone) / static_cast<float>(tr.xfRise)));
						g = std::cos(turn(1.f - g));
						const float norm = 1.f / std::sqrt(1.f + 2.f * tr.xfAlike * in * g);
						in *= norm;
						g *= norm;
					}
					l = l * in + ol * g;
					r = r * in + orr * g;
					tr.xfPos += tr.xfStep;
					if (--tr.xfLeft <= 0)
						tr.xfRise = 0;
				}
				if (geneMix[t] > 0.f) {  // (moteurs)
					float gl, gr;
					geneSample(t, gl, gr);
					l += (gl - l) * geneMix[t];
					r += (gr - r) * geneMix[t];
				}
				if (scr.track == t)
					scratchSample(t, l, r);  // (reana3) SCRATCH: the record over the clock's head
			}
			// The clock phase moves on underneath, always.
			double dphi = 1.0 / (cycleTicks(t) * samplesPerTick());
			tr.phase += dphi + tr.corr;
			tr.phase -= std::floor(tr.phase);
			if (tr.ov) {
				tr.ovPos += std::fabs(step);
				if (tr.ovPos >= tr.ovLen) {
					if (tr.ovHold || (stutter && tr.ovHold)) {
						beginJump(t);
						tr.ovPos -= tr.ovLen;
					}
					else {
						beginJump(t);
						tr.ov = false;
					}
					hardIn(t);
				}
			}
			if (!wear[t].rests(grain[t][GN_WEAR])) {  // (moteurs) WEAR (0: nothing)
				const double all = std::max(1.0, static_cast<double>(tr.take.frames)), in = pos / all;
				wear[t].sample(grain[t][GN_WEAR], tr.take.gen, step / all, in - std::floor(in), sr, l, r);
			}
			if (deformed(t))  // (lot 0812H, modules) Grain's CRUSH RING COMB WOW (all 0: nothing)
				deformRun(t, l, r);
			// Filter, level, balance.
			if (shaped[t])  // (29/12) its envelopes, its drive, its fold around it
				shapeRun(t, l, r, false);
			else
				trackFilter(tr, l, r);  // (lot2012 filtres3) its MODEL or its filter
			insertRun(t, l, r);  // (2026-11-13, ultime) none: nothing
			if (tapped) {  // (lot1512 resample) RECOLTE T n (only when read: the path of before untouched)
				tapL[t] = l;
				tapR[t] = r;
			}
			float level = core::stepUnit(kv(pT(t, T_LEVEL)) + tr.laneAdd) * tr.gain * xfGain(t) * tr.take.make;  // (r2) the rack crossfader: 1 = as before
			if (tr.fade < 1.f)  // (v2) FADE, heard as its square (1: as before, to the sample)
				level *= tr.fade * tr.fade;
			if (tr.laneG != 1.f)  // (lot 0812F recolte, G11) CUT / VOL of the step (1: as before)
				level *= tr.laneG;
			float pan = kv(pT(t, T_PAN));
			float gl = level * std::min(1.f, 1.f - pan), gr = level * std::min(1.f, 1.f + pan);
			tr.outL = l * gl;
			tr.outR = r * gr;
			float m = std::max(std::fabs(tr.outL), std::fabs(tr.outR)) / 5.f;
			tr.meter = m > tr.meter ? m : tr.meter * 0.9995f;
			// A track whose own output is cabled leaves the mix.
			const float sepW = sepFade[t].step(separate[t], sr);  // (v1 coherence) 1 = no cable, as before
			if (sepW > 0.f) {
				const float oL = tr.outL * sepW, oR = tr.outR * sepW;
				mixL += oL;
				mixR += oR;
				// (2026-11-05) Its sends to Core's shared reverb / echo.
				float sa = kv(pSendA(t)), sb = kv(pSendB(t));
				cAL += oL * sa;
				cAR += oR * sa;
				cBL += oL * sb;
				cBR += oR * sb;
				sendCD(t, oL, oR, cCD);
			}
		}
		if (tapTrack >= 0)  // (lot1512 resample) the ring takes the track's output now
			writeRing(tapL[tapTrack] * ig, tapR[tapTrack] * ig);
		// Monitor: the IN jacks heard through RECOLTE (Core already hears the
		// master and the machines).
		if (kb(pG(G_MONITOR))) {
			mixL += jackL;
			mixR += jackR;
		}
		mixL = sweep.run(0, mixL);
		mixR = sweep.run(1, mixR);
		float master = kv(pG(G_MASTER));
		float up = 1.f;
		for (int t = 0; t < kTracks; t++)
			if (track[t].take.make > up && !track[t].take.empty() && track[t].gain > 0.f)
				up = track[t].take.make;
		if (up != roof) {
			roof += (up - roof) * std::min(1.f, 1.f / (0.005f * sr));
			if (std::fabs(up - roof) < 1e-4f)
				roof = up;
		}
		outL = roof == 1.f ? soft(mixL * master) : roof * soft(mixL * master / roof);
		outR = roof == 1.f ? soft(mixR * master) : roof * soft(mixR * master / roof);
		coreAL = cAL * master;
		coreAR = cAR * master;
		coreBL = cBL * master;
		coreBR = cBR * master;
		coreCL = cCD[0] * master;
		coreCR = cCD[1] * master;
		coreDL = cCD[2] * master;
		coreDR = cCD[3] * master;
		analyse();
		onsetStep();  // (2026-11-13, ultime)
		if (running)
			sinceTick++;
	}
	/// (lot 29) VEL>VOL (core/VelVol.hpp), one for the machine: how far the force of a pad moves the
	/// level of the slice, the one-shot or the KEYS note it plays. 0: every tap alike, as before.
	float velVol = 0.f;
	/// The head heard at gain `now` from its first sample, the one it leaves at its own to the end of
	/// the crossfade: a soft tap over the loop starts soft, the loop comes back whole.
	static void forced(Track& tr, float now, float& l, float& r) {
		if (tr.xfLeft > 0 && tr.xfLeft == tr.xfLen)
			tr.oldG = tr.heardG;
		tr.heardG = now;
		if (now != 1.f) {
			l *= now;
			r *= now;
		}
	}
	/// (2026-11-13, ultime) TRANSPOSE of track `t`, semitones.
	int transpose(int t) const { return std::max(-kTransposeMax, std::min(kTransposeMax, ki(pTranspose(t)))); }
	/// (2026-11-13, ultime) PLAY one-shot: slice `k` of the take as recorded,
	/// once, at its own speed (TRANSPOSE: faster or slower, a sampler's), REV
	/// backwards; a tap again starts it again (crossfaded). No clock needed.
	// (r2) KEYS (PushRecolte): one slice of track `keysTrack` played
	// chromatically from the pads, as a sampler: the track plays one-shots of
	// that slice (its loop rests meanwhile, in phase); -1 = none (as before).
	int keysTrack = -1, keysSlice = 0;
	void keysNote(int semis, float force = core::velvol::kPlain) {
		if (keysTrack < 0)
			return;
		track[keysTrack].osSemis = semis;
		shot(keysTrack, keysSlice, force);
	}
	void keysEnd() {
		if (keysTrack >= 0) {
			Track& tr = track[keysTrack];
			if (tr.os && tr.gain > 0.f) {  // the slice fades into the loop (or the next slice)
				tr.xfBuf = -1;
				tr.xfPos = tr.osPos;
				tr.xfStep = shotStep(keysTrack);
				tr.xfLen = std::max(1, static_cast<int>(kv(pG(G_XFADE)) * 0.001f * sr));
				tr.xfLeft = tr.xfLen;
				tr.xfRise = 0;
			}
			if (tr.playing)
				tr.phase = phaseNow(keysTrack);
			tr.os = false;
			tr.osSemis = 0;
		}
		keysTrack = -1;
	}
	void shot(int t, int k, float force = core::velvol::kPlain) {
		Track& tr = track[t];
		if (tr.take.empty() || tr.copying)
			return;
		tr.forceG = core::velvol::gain(velVol, force);
		int a, b;
		sliceSpan(t, k, a, b);
		if (tr.os && tr.gain > 0.f) {
			tr.xfBuf = -1;
			tr.xfPos = tr.osPos;
			tr.xfStep = shotStep(t);
			tr.xfLen = std::max(1, static_cast<int>(kv(pG(G_XFADE)) * 0.001f * sr));
			tr.xfLeft = tr.xfLen;
			tr.xfRise = 0;
		}
		tr.os = true;
		if (audible(t))
			tr.gain = 1.f;  // the attack is the slice's own (its 1.5 ms edge), not a 5 ms ramp
		tr.osBegin = a;
		tr.osEnd = std::max(a + 1, b);
		tr.osPos = rev(t) ? tr.osEnd - 1.0 : tr.osBegin;
		tr.osHard = !rev(t) && attackAt(t, tr.osBegin, 1.0);
		if (tr.osHard && tr.xfLeft > 0) {
			tr.xfRise = std::max(4, static_cast<int>(0.0004f * sr));
			tr.xfAlike = 0.f;
		}
		shapeStrike(t, force, tr.xfLeft <= 0, true);  // (29/12)
	}
	/// The slice a one-shot plays, -1 = none.
	int shotSlice(int t) const {
		const Track& tr = track[t];
		if (!tr.os || tr.take.empty())
			return -1;
		for (int k = nSl(t) - 1; k >= 0; k--) {
			int a, b;
			sliceSpan(t, k, a, b);
			if (tr.osBegin >= a)
				return k;
		}
		return 0;
	}
	double shotStep(int t) const {
		double s = track[t].take.recRate / sr;
		int semis = transpose(t) + track[t].osSemis;  // (r2) KEYS: + the pad's
		if (semis != 0)
			s *= semiRatio(semis);
		return rev(t) ? -s : s;
	}
	/// One sample of a one-shot track (the tail as the loops': filter, level, pan, the mix).
	/// (v1 coherence) Track `t`'s sends to Core's buses C and D (0: nothing, as before).
	void sendCD(int t, float oL, float oR, float* cCD) {
		float sc = kv(pSendC(t)), sd = kv(pSendD(t));
		cCD[0] += oL * sc;
		cCD[1] += oR * sc;
		cCD[2] += oL * sd;
		cCD[3] += oR * sd;
	}
	void oneShotSample(int t, float ramp, float& mixL, float& mixR, float& cAL, float& cAR, float& cBL, float& cBR, float* cCD) {
		Track& tr = track[t];
		bool active = tr.os && !tr.take.empty() && !tr.copying;
		bool on = active && audible(t) && !((cap_.armed || cap_.active) && cap_.track == t) && !tr.thruSw;  // (lot1512 resample) thruSw
		float target = on ? 1.f : 0.f;
		tr.gain += tr.gain < target ? std::min(ramp, target - tr.gain) : -std::min(ramp, tr.gain - target);
		if ((!active && tr.gain <= 0.f) || tr.take.empty() || tr.copying) {
			if (tr.take.empty())
				tr.os = false;
			tr.outL = tr.outR = 0.f;
			tr.meter *= 0.9995f;
			tr.xfLeft = 0;
			xfRest(t);
			xfg[t] = xfgT[t];  // silent: the next hit at the crossfader's place
			return;
		}
		float l = 0.f, r = 0.f;
		double st = shotStep(t);
		if (tr.os) {
			readTake(t, tr.osPos, l, r, st);
			const double d = 0.0015 * tr.take.recRate;
			// 1.5 ms at both edges of the slice (whichever way it is read). (lot 29) 0.3 ms before an attack: it was cut 4 dB.
			double env = std::max(0.0, std::min({1.0, (tr.osPos - tr.osBegin) / (tr.osHard ? 0.2 * d : d), (tr.osEnd - tr.osPos) / d}));
			l *= static_cast<float>(env);
			r *= static_cast<float>(env);
			tr.osPos += st;
			if (tr.osPos >= tr.osEnd || tr.osPos < tr.osBegin)
				tr.os = false;
		}
		forced(tr, tr.forceG, l, r);  // (lot 29) VEL>VOL
		if (tr.xfLeft > 0) {
			float ol, orr;
			readOld(t, ol, orr);
			ol *= tr.oldG;
			orr *= tr.oldG;
			float g = static_cast<float>(tr.xfLeft) / tr.xfLen;
			const float in = tr.xfRise > 0 ? std::min(1.f, static_cast<float>(tr.xfLen - tr.xfLeft) / static_cast<float>(tr.xfRise)) : 1.f - g;
			l = l * in + ol * g;
			r = r * in + orr * g;
			tr.xfPos += tr.xfStep;
			if (--tr.xfLeft <= 0)
				tr.xfRise = 0;
		}
		if (!wear[t].rests(grain[t][GN_WEAR])) {  // WEAR, as the loops: what plays of the take wears it
			const double all = std::max(1.0, static_cast<double>(tr.take.frames)), in = tr.osPos / all;
			wear[t].sample(grain[t][GN_WEAR], tr.take.gen, st / all, in - std::floor(in), sr, l, r);
		}
		if (deformed(t))  // CRUSH RING COMB WOW, as the loops
			deformRun(t, l, r);
		if (shaped[t])  // (29/12) as the loops
			shapeRun(t, l, r, false);
		else
			trackFilter(tr, l, r);  // (lot2012 filtres3) its MODEL or its filter
		insertRun(t, l, r);
		if ((tapWant >> t) & 1u) {  // (lot1512 resample) RECOLTE T n
			tapL[t] = l;
			tapR[t] = r;
		}
		float level = kv(pT(t, T_LEVEL)) * tr.gain * xfGain(t) * tr.take.make;  // the rack crossfader, as the loops
		float pan = kv(pT(t, T_PAN));
		float gl = level * std::min(1.f, 1.f - pan), gr = level * std::min(1.f, 1.f + pan);
		tr.outL = l * gl;
		tr.outR = r * gr;
		float m = std::max(std::fabs(tr.outL), std::fabs(tr.outR)) / 5.f;
		tr.meter = m > tr.meter ? m : tr.meter * 0.9995f;
		const float sepW = sepFade[t].step(separate[t], sr);  // (v1 coherence) 1 = no cable, as before
		if (sepW > 0.f) {
			const float oL = tr.outL * sepW, oR = tr.outR * sepW;
			mixL += oL;
			mixR += oR;
			float sa = kv(pSendA(t)), sb = kv(pSendB(t));
			cAL += oL * sa;
			cAR += oR * sa;
			cBL += oL * sb;
			cBR += oR * sb;
			sendCD(t, oL, oR, cCD);
		}
	}
	/// (lot1512 resample) THRU: track `t` plays its source live (thruL/R, or the
	/// output of another track of RECOLTE: the one before it this sample, one
	/// after it the sample before), through its grains (GRAINS on: a cloud
	/// behind the live head), deformations, filter and insert, then its level,
	/// pan, sends and the mix as a loop would. Its take is kept, not heard.
	/// Muted (and nobody reads it): nothing runs.
	__attribute__((noinline)) void thruSample(int t, float ramp, float& mixL, float& mixR, float& cAL, float& cAR, float& cBL, float& cBR, float* cCD) {
		Track& tr = track[t];
		const int from = trackSource(sourceOf(t));
		const bool tapped = (tapWant >> t) & 1u;
		float target = audible(t) && !tr.thruSw ? 1.f : 0.f;
		tr.gain += tr.gain < target ? std::min(ramp, target - tr.gain) : -std::min(ramp, tr.gain - target);
		if (tr.gain <= 0.f && !tapped) {
			xfRest(t);
			grainTurn(t, ramp, true);
			tapL[t] = tapR[t] = 0.f;
			tr.outL = tr.outR = 0.f;
			tr.meter *= 0.9995f;
			return;
		}
		float l = 0.f, r = 0.f;
		// No loop back into itself: MASTER holds RECOLTE (MASTER - RECOLTE does
		// not), and a THRU track is read only by a track after it.
		if (from >= 0 && from != t && (from < t || !thruOn(from))) {
			l = tapL[from];
			r = tapR[from];
		}
		else if (from < 0 && thruOk[t] && sourceOf(t) != kSrcMaster) {
			l = thruL[t];
			r = thruR[t];
		}
		{  // the live frames, for its grains
			float* m = liveMem.data() + static_cast<size_t>(t) * kLiveFrames * 2;
			int p = livePos[t];
			m[p * 2] = l;
			m[p * 2 + 1] = r;
			livePos[t] = (p + 1) % kLiveFrames;
		}
		const float cloud = grainTurn(t, ramp, false);
		if (cloud > 0.f) {
			float gl, gr;
			liveGrainSample(t, gl, gr);
			l = cloud < 1.f ? l + (gl - l) * cloud : gl;
			r = cloud < 1.f ? r + (gr - r) * cloud : gr;
		}
		if (deformed(t))
			deformRun(t, l, r);
		if (shaped[t]) {  // (29/12) as the loops
			if (shapeHears(t))
				shapeThru(t);
			shapeRun(t, l, r, true);
		}
		else if (tr.fModel != 0 || tr.own.needPlus())
			modelRun(tr, l, r, true);  // (lot2012 filtres3) its MODEL
		else {
			l = tr.filter.runThru(0, l);
			r = tr.filter.runThru(1, r);
		}
		insertRun(t, l, r);
		tapL[t] = l;
		tapR[t] = r;
		float level = kv(pT(t, T_LEVEL)) * tr.gain * xfGain(t);
		float pan = kv(pT(t, T_PAN));
		float gl = level * std::min(1.f, 1.f - pan), gr = level * std::min(1.f, 1.f + pan);
		tr.outL = l * gl;
		tr.outR = r * gr;
		float mt = std::max(std::fabs(tr.outL), std::fabs(tr.outR)) / 5.f;
		tr.meter = mt > tr.meter ? mt : tr.meter * 0.9995f;
		const float sepW = sepFade[t].step(separate[t], sr);
		if (sepW > 0.f) {
			const float oL = tr.outL * sepW, oR = tr.outR * sepW;
			mixL += oL;
			mixR += oR;
			float sa = kv(pSendA(t)), sb = kv(pSendB(t));
			cAL += oL * sa;
			cAR += oR * sa;
			cBL += oL * sb;
			cBR += oR * sb;
			sendCD(t, oL, oR, cCD);
		}
	}
	/// (lot1512 resample) Live grains of a THRU track: GRAINS' SIZE, DENS and
	/// SPRAY (the same laws as on a take), each grain started behind the live
	/// head (SPRAY: up to 0.6 s further back) and read at TRANSPOSE's pitch,
	/// never past the head. The same level law as grainSample().
	__attribute__((noinline)) void liveGrainSample(int t, float& l, float& r) {
		const float* m = liveMem.data() + static_cast<size_t>(t) * kLiveFrames * 2;
		double size = grainSizeSeconds(grain[t][GR_SIZE]);
		double dens = grainDensityHz(grain[t][GR_DENS]);
		double speed = semiRatio(transpose(t));
		// A grain and the room it needs behind the head stay inside the live frames.
		const double history = std::min(double(kLiveFrames), sr * (65536.0 / 48000.0));
		int len = std::max(16, std::min(static_cast<int>(history / (2.0 * (speed + 1.0))), static_cast<int>(size * sr)));
		int inGrains = 0;
		for (int u = 0; u < kTracks; u++)
			inGrains += grainsHeard(u) ? 1 : 0;
		const int share = inGrains > 0 ? std::min(kGrainsMax, kGrainsBudget / inGrains) : kGrainsMax;
		grainClock[t] += dens / sr;
		if (grainClock[t] >= 1.0) {
			grainClock[t] -= std::floor(grainClock[t]);
			Grain1* g = nullptr;
			if (grainCount[t] < share)
				for (Grain1& c : grains[t])
					if (!c.on) {
						g = &c;
						break;
					}
			if (g) {
				// Far enough back that a grain read faster than the head never reaches it.
				double back = 2.0 + std::max(0.0, (speed - 1.0) * len) + grainUni() * grain[t][GR_SPRAY] * std::min(0.6 * sr, history * 0.5);
				back = std::min(back, kLiveFrames - 2.0 - std::max(1.0, speed) * len);
				g->on = true;
				g->age = 0;
				g->len = len;
				g->inc = speed;
				g->pos = -std::max(2.0, back);  // frames from the live head when it starts
				float pan = (2.f * grainUni() - 1.f) * 0.5f * grain[t][GR_SPRAY];
				g->gl = std::sqrt(0.5f * (1.f - pan));
				g->gr = std::sqrt(0.5f * (1.f + pan));
			}
		}
		float many = static_cast<float>(dens * size);
		if (share < kGrainsMax && many > static_cast<float>(share))
			many = static_cast<float>(share);
		float norm = 1.6329932f / std::sqrt(many > 0.5f ? many : 0.5f);
		l = r = 0.f;
		int count = 0;
		const int head = livePos[t] - 1;  // the frame just written
		for (Grain1& g : grains[t]) {
			if (!g.on)
				continue;
			count++;
			double s0 = std::sin(3.141592653589793 * g.age / g.len);
			float w = static_cast<float>(s0 * s0) * norm;
			// g.pos is relative to the head when the grain started; the head moved on by g.age.
			double at = head + g.pos - g.age + g.age * g.inc;
			double f = std::floor(at);
			float x = static_cast<float>(at - f);
			int i0 = static_cast<int>(((static_cast<int64_t>(f) % kLiveFrames) + kLiveFrames) % kLiveFrames);
			int i1 = (i0 + 1) % kLiveFrames;
			float a = m[i0 * 2] + (m[i1 * 2] - m[i0 * 2]) * x;
			float b = m[i0 * 2 + 1] + (m[i1 * 2 + 1] - m[i0 * 2 + 1]) * x;
			l += w * a * g.gl * 1.41421356f;
			r += w * b * g.gr * 1.41421356f;
			if (++g.age >= g.len)
				g.on = false;
		}
		grainCount[t] = count;
	}
	/// Linear up to 6 V, then bent towards 10 V.
	static float soft(float x) {
		float a = std::fabs(x);
		if (a <= 6.f)
			return x;
		float y = 6.f + (a - 6.f) / (1.f + (a - 6.f) / 4.f);
		return x < 0.f ? -y : y;
	}

	/// Overdub: the old take plus the input into the spare, at the timeline
	/// frames the head passes over; the pass is done after a whole loop.
	void dubSample(float wl, float wr) {
		Track& tr = track[dub.track];
		if (!tr.playing || tr.take.empty() || !running) {
			dub = Dub{};
			return;
		}
		int P = dub.playFrames;
		int cur = static_cast<int>(tr.phase * P) % P;
		if (dub.last < 0)
			dub.last = (cur - 1 + P) % P;
		if (dub.waiting) {
			dub.last = cur;  // (v6, R5) armed: the head is followed, nothing written yet
			return;
		}
		int gap = (cur - dub.last + P) % P;
		if (dub.gaps > 0)
			dubGaps(P);
		if (gap == 0 || gap > P / 2)
			return;  // the head did not move on (or went back a little): nothing new
		int16_t* to = buffer[spareBuf].data();
		// (v6, R2) The input comes in and goes out over 4 ms (it went 0 -> 1 at
		// once: a click written into the loop, heard at each turn).
		float target = dub.stopping ? 0.f : 1.f;
		float ramp = 1.f / std::max(1.f, 0.004f * sr);
		// (2026-11-05) KEEP: what the pass keeps of the one before (1 = all);
		// START: the frame heard at the head is the loop's from its start slice.
		// (v6, R3) KEEP holds to the end of the last pass (it went to 1 at the
		// stop: a step of level in the loop).
		float keep = kv(pKeep(dub.track));
		const float worth = makeOf(sourceOf(dub.track)) / tr.take.make;  // the layer as loud against the take as it was heard
		wl *= worth;
		wr *= worth;
		int off = static_cast<int>(std::lround(startOffset(dub.track))) % P;
		int from = 1;
		if (gap > gapNow && dub.gaps < 4) {  // (moteurs) all but the last of them: gapNow a sample from here on
			dub.gap[dub.gaps++] = {(dub.last + 1 + off) % P, gap - 1};
			const float most = ramp * static_cast<float>(gap - 1);
			dub.in += dub.in < target ? std::min(most, target - dub.in) : -std::min(most, dub.in - target);
			from = gap;
		}
		for (int i = from; i <= gap; i++) {
			int idx = (dub.last + i + off) % P;
			float ol, orr;
			readJoined(dub.track, idx, ol, orr);  // (v6, R4) the junction's crossfade goes into the pass
			size_t a = static_cast<size_t>(idx) * 2;
			dub.in += dub.in < target ? std::min(ramp, target - dub.in) : -std::min(ramp, dub.in - target);
			float g = dub.in;
			// The frames the head passed over get the input (a faster tempo skips
			// some); after a jump, only the old take.
			float add = gap <= 4 ? g : (i == gap ? g : 0.f);
			// (v6, R8) bent towards full scale (it clipped hard at 10 V).
			to[a] = toSample(soft(ol * keep + wl * add));
			to[a + 1] = toSample(soft(orr * keep + wr * add));
			dub.written++;
		}
		dub.last = cur;
		if (dub.written >= P && dub.gaps == 0)
			finishPass();
	}
	/// (moteurs) The frames a jump left out: gapNow of them, the take before (KEEP).
	void dubGaps(int P) {
		Dub::Gap& g = dub.gap[0];
		int16_t* to = buffer[spareBuf].data();
		const float keep = kv(pKeep(dub.track));
		for (int n = std::min(gapNow, g.left); n > 0; n--) {
			float ol, orr;
			readJoined(dub.track, g.at, ol, orr);
			const size_t a = static_cast<size_t>(g.at) * 2;
			to[a] = toSample(soft(ol * keep));
			to[a + 1] = toSample(soft(orr * keep));
			g.at = g.at + 1 < P ? g.at + 1 : 0;
			g.left--;
			dub.written++;
		}
		if (g.left > 0)
			return;
		dub.gaps--;
		for (int i = 0; i < dub.gaps; i++)
			dub.gap[i] = dub.gap[i + 1];
	}

	/// The peaks of each take, 64 frames a sample, one track after the other.
	void analyse() {
		for (int n = 0; n < kTracks; n++) {
			Track& tr = track[anaTrack];
			if (tr.take.gen != anaGen[anaTrack] && !tr.copying)
				break;
			anaTrack = (anaTrack + 1) % kTracks;
			anaPos = 0;
		}
		Track& tr = track[anaTrack];
		if (tr.take.gen == anaGen[anaTrack] || tr.copying)
			return;
		if (anaPos > 0 && tr.take.gen != anaWorking)
			anaPos = 0;  // the take changed under the analysis: again
		anaWorking = tr.take.gen;
		if (tr.take.empty()) {
			std::fill(peak[anaTrack], peak[anaTrack] + kOverview, 0.f);
#ifdef PUSHRACK_APP
			std::fill(fine[anaTrack], fine[anaTrack] + kFine, uint8_t(0));
#endif
			anaGen[anaTrack] = tr.take.gen;
			return;
		}
		if (anaPos == 0)
			std::fill(anaAcc, anaAcc + kOverview, 0.f);
#ifdef PUSHRACK_APP
		if (anaPos == 0)
			std::fill(fineAcc, fineAcc + kFine, uint8_t(0));
#endif
		const int16_t* b = buffer[tr.buf].data();
		int end = std::min(tr.take.frames, anaPos + 64);
		for (int i = anaPos; i < end; i++) {
			size_t a = static_cast<size_t>((tr.take.start + i) % wrapOf(tr.take)) * 2;
			float v = std::max(std::abs(static_cast<int>(b[a])), std::abs(static_cast<int>(b[a + 1]))) / 32767.f;
			int bin = static_cast<int>(static_cast<int64_t>(i) * kOverview / tr.take.frames);
			anaAcc[bin] = std::max(anaAcc[bin], v);
#ifdef PUSHRACK_APP
			uint8_t& f = fineAcc[static_cast<int64_t>(i) * kFine / tr.take.frames];
			f = std::max(f, static_cast<uint8_t>(std::min(255.f, v * 255.f)));
#endif
		}
		anaPos = end;
		if (anaPos >= tr.take.frames) {
			std::copy(anaAcc, anaAcc + kOverview, peak[anaTrack]);
#ifdef PUSHRACK_APP
			std::copy(fineAcc, fineAcc + kFine, fine[anaTrack]);
#endif
			anaGen[anaTrack] = tr.take.gen;
			anaPos = 0;
		}
	}
	/// Loudness of slice `k` of track `t` (0..1) as it plays (HALF, REV, the bars).
	float sliceLevel(int t, int k) const {
		const Track& tr = track[t];
		if (tr.take.empty())
			return 0.f;
		double P = playFrames(t);
		float m = 0.f;
		bool on = onsetsOn(t);  // (2026-11-13, ultime)
		double a = on ? sliceTl(t, k) : 0.0, b = on ? sliceTl(t, k + 1) : 0.0;
		for (int j = 0; j < 8; j++) {
			double tl = on ? a + (j + 0.5) / 8.0 * (b - a) : (k + (j + 0.5) / 8.0) * P / nSl(t);
			double c = std::fmod(contentOf(t, tl), static_cast<double>(tr.take.frames));
			if (c < 0.0)
				c += tr.take.frames;
			int bin = std::max(0, std::min(kOverview - 1, static_cast<int>(c / tr.take.frames * kOverview)));
			m = std::max(m, peak[t][bin]);
		}
		return m;
	}

	// --- loading (the module: a take read from a file, its vector swapped in) -------------
	/// Audio thread: `data` (cap * 2 samples, read on the UI thread) becomes
	/// track `t`'s buffer; `data` gets the old one back (the UI frees it).
	/// (2026-12-11) `data` may be longer than cap (a long file: its own size).
	/// `user`: the old take goes to userOut (Undo), `data` gets what waited there.
	bool load(int t, std::vector<int16_t>& data, int frames, float rate, int recBars, int bars, bool user = false) {
		if (!bufferOk(data, frames))
			return false;
		Track& tr = track[t];
		if (cap_.track == t)
			cancelCapture();
		if (dub.on && dub.track == t)
			dub = Dub{};
		cancelCopyOf(t);  // (2026-11-13, ultime, bug D.12) a Duplicate into it would go on writing the take loaded
		if (user) {
			std::swap(tr.buf, userOut[t].buf);
			userOut[t].take = tr.take;
			userOut[t].on = true;
		}
		buffer[tr.buf].swap(data);
		tr.take.gen = ++genCounter;
		tr.take.frames = frames;
		tr.take.start = 0;
		tr.take.pre = 0;
		tr.take.recRate = rate;
		tr.take.fromIn = false;  // (corr flux F9) the patch's "i" line says so (setFromIn)
		tr.take.make = 1.f;      // and its "mk" line (setMake)
		forgetFile(tr.take);  // (2026-12-11) setFileInfo() says when it is a file
		if (recBars <= 0) {
			// No length saved: the bars it holds at the tempo now.
			double b = frames / rate * bpm / 240.0;
			recBars = 1;
			for (int c : kBarChoices)
				if (std::fabs(c - b) < std::fabs(recBars - b))
					recBars = c;
		}
		tr.take.recBars = std::max(1, std::min(kMaxFileBars, recBars));
		tr.bars = std::max(1, std::min(kMaxFileBars, bars > 0 ? bars : tr.take.recBars));
		tr.phase = phaseNow(t);
		return true;
	}
	/// (2026-12-11, long WAV) A buffer handed in from the UI thread: at least
	/// the engine's size, its frames within it and the ceiling.
	bool bufferOk(const std::vector<int16_t>& data, int frames) const {
		size_t n = data.size() / 2;
		return data.size() % 2 == 0 && n >= static_cast<size_t>(cap) && n <= static_cast<size_t>(std::max(cap, kMaxFileFrames + 2 * filePadFrames(384000.f))) &&
		       frames > 0 && static_cast<size_t>(frames) <= n;
	}
	/// (2026-12-11) The patch said track `t`'s take is a file (after load()):
	/// its content, its tempo, RAW. Nothing else moves (the take as saved).
	void setFileInfo(int t, int content, float fileBpm, bool raw) {
		Take& k = track[t].take;
		if (k.empty() || content <= 0)
			return;
		k.content = std::min(content, k.frames);
		k.fileBpm = fileBpm >= kFileBpmMin && fileBpm <= kFileBpmMax ? fileBpm : 0.f;
		k.raw = raw || k.fileBpm <= 0.f;
		k.rawBpm = bpm;
	}
	/// (2026-12-11, long WAV) Track `t`'s file played at `fileBpm` (Core's
	/// tempo / it = the speed; PITCH keeps it at its pitch), or RAW: at its own
	/// speed, the loop the whole bars of Core's tempo it lasts (followed when
	/// the tempo moves). The take's frames and bars fitted again, the same
	/// audio (the same gen: Undo knows it). False: not a file take, or busy.
	bool setFileTempo(int t, float fileBpm, bool raw) {
		if (t < 0 || t >= kTracks)
			return false;
		Track& tr = track[t];
		Take& k = tr.take;
		if (!k.isFile() || tr.copying || (dub.on && dub.track == t) || copy.src == t)
			return false;
		float b = fileBpm >= kFileBpmMin && fileBpm <= kFileBpmMax ? fileBpm : 0.f;
		raw = raw || b <= 0.f;
		int frames = 0, bars = 0;
		fileFit(k.content, k.recRate, raw ? bpm : b, roomOf(tr.buf), frames, bars);
		bool whole = tr.bars >= k.recBars;  // LEN had not shortened it
		k.fileBpm = b;
		k.raw = raw;
		k.rawBpm = bpm;
		if (frames == k.frames && bars == k.recBars)
			return true;
		k.frames = frames;
		k.recBars = bars;
		if (whole || tr.bars > bars)
			tr.bars = bars;
		// The analyses (the panel's peaks, the onsets) again over the new length.
		anaGen[t] = 0;
		onsetGen[t] = 0;
		if (anaTrack == t)
			anaPos = 0;
		if (onTrack == t)
			onHop = 0;
		tr.phase = phaseNow(t);
		tr.corr = 0.0;
		tr.xfLeft = 0;
		// The head jumps (another length, the same phase): the old one goes on under it.
		// Not on the stretch (its own fade), nor when the head read another take.
		if (running && tr.playing && tr.gain > 0.f && !tr.st.on && tr.stGen == k.gen && !tr.thruCur && !shotPath(t)) {
			tr.xfBuf = -1;
			tr.xfPos = tr.lastPos + tr.lastStep;
			tr.xfStep = tr.lastStep;
			tr.xfLen = std::max(1, static_cast<int>(kv(pG(G_XFADE)) * 0.001f * sr));
			tr.xfLeft = tr.xfLen;
			tr.xfRise = 0;
		}
		return true;
	}
	/// The speed a file plays at now (1 = its own; RAW: 1).
	double fileSpeed(int t) const {
		const Take& k = track[t].take;
		if (!k.isFile() || k.raw || k.fileBpm <= 0.f)
			return 1.0;
		return bpm / k.fileBpm;
	}
	/// (2026-11-13, ultime) A Duplicate from or into track `t` stops (the track
	/// changes under it); the track it filled is left empty-handed as Undo would.
	void cancelCopyOf(int t) {
		if (copy.dst < 0 || (copy.dst != t && copy.src != t))
			return;
		track[copy.dst].copying = false;
		copy = Copy{};
	}
	/// (2026-11-13, ultime) The bars a file of `frames` at `rate` lasts at the
	/// tempo now (the exact value; load() takes the nearest of 1, 2, 4, 8, 16).
	double barsOfFile(int frames, float rate) const { return frames / std::max(1.f, rate) * bpm / 240.0; }
	static int nearestBars(double b) {
		int n = 1;
		for (int c : kBarChoices)
			if (std::fabs(c - b) < std::fabs(n - b))
				n = c;
		return n;
	}
	/// (2026-11-13, ultime) A WAV file chosen by hand into track `t` (audio
	/// thread; `data` read on the UI thread, cap * 2 samples): it goes in by
	/// the SPARE, as a capture does, so that Undo brings the take it replaces
	/// back (one level of audio, as everywhere). `data` gets a buffer back for
	/// the UI to free. A dub running on another track writes the spare: then
	/// the file goes straight in (no Undo of the audio), `undoable` says so.
	/// The track plays on (in phase), or starts on the next bar line.
	/// (2026-12-11, long WAV) `data` at least cap * 2 samples (a long file: its
	/// size and the pad); recBars 0: the nearest of 1, 2, 4, 8, 16 at the tempo
	/// now, as before; the surface then fits it to its tempo (setFileTempo()).
	bool loadFile(int t, std::vector<int16_t>& data, int frames, float rate, int recBars, bool& undoable) {
		undoable = false;
		if (!bufferOk(data, frames) || t < 0 || t >= kTracks)
			return false;
		Track& tr = track[t];
		if (cap_.track == t)
			cancelCapture();
		if (dub.on && dub.track == t)
			dub = Dub{};
		cancelCopyOf(t);
		bool wasPlaying = tr.playing && !tr.take.empty();
		tr.xfLeft = 0;  // the old head cannot be read once the buffers turn: the new take comes in over 5 ms
		tr.gain = 0.f;
		for (Track& u : track) {  // nor what another track still reads of the buffer going out
			if (u.xfBuf >= 0)
				u.xfLeft = 0;
			u.ghostLeft = 0;
		}
		if (!dub.on) {
			atticPush(false);  // (lot1512 resample, nuit) the file brings its own buffer
			buffer[spareBuf].swap(data);
			int old = tr.buf;
			tr.buf = spareBuf;
			spareBuf = old;
			spareTake = tr.take;
			undoable = true;
		}
		else
			buffer[tr.buf].swap(data);
		tr.take = Take{};
		tr.take.gen = ++genCounter;
		tr.take.frames = frames;
		tr.take.start = 0;
		tr.take.recRate = rate;
		tr.take.recBars = std::max(1, std::min(kMaxFileBars, recBars > 0 ? recBars : nearestBars(barsOfFile(frames, rate))));
		tr.bars = tr.take.recBars;
		tr.ov = false;
		tr.os = false;
		tr.pendSlice = -1;
		tr.sliceWait = false;
		tr.copying = false;
		if (wasPlaying) {
			tr.phase = phaseNow(t);
			tr.corr = 0.0;
			fadeStart(t, false);  // a FADE going out ends here: the file plays
		}
		else
			askPlay(t, true, false, false);  // (v2) a file loaded: no fade
		return true;
	}
	/// UI thread (saving): the frames of track `t`'s take, in order, into `out`
	/// (interleaved). False when the take changed meanwhile or there is none.
	bool copyOut(int t, std::vector<int16_t>& out, Take& k) const {
		const Track& tr = track[t];
		Take before = tr.take;
		int b = tr.buf;
		if (before.empty() || tr.copying)
			return false;
		out.resize(static_cast<size_t>(before.frames) * 2);
		const int16_t* src = buffer[b].data();
		for (int i = 0; i < before.frames; i++) {
			size_t a = static_cast<size_t>((before.start + i) % wrapOf(before)) * 2;
			out[static_cast<size_t>(i) * 2] = src[a];
			out[static_cast<size_t>(i) * 2 + 1] = src[a + 1];
		}
		k = before;
		return tr.take.gen == before.gen && tr.buf == b;
	}
};

}  // namespace recolte
