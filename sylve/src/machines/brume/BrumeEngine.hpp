#pragma once
#include "../../core/StepOffset.hpp"
// BRUME's sound: eight layers, their notes, the breath, the movement, the
// atmospheres and their morph, the voyage, Absorb, Freeze, the space and the
// rack transitions. Pure C++17, no Rack header (tests/test_brume.cpp,
// tools/render_brume.cpp). The Push surface (PushBrume.hpp) drives it; the
// module (src/instruments/Brume.cpp) keeps `knob` and its Rack params in step.
//
// Real time: nothing here allocates after setSampleRate(), which allocates the
// buffers of the grains (Arbhar, 13 s x 6 layers), the tape echo (2^21
// samples), the tape loop (24 s) and the freeze (4 s), and is called from the
// module's constructor and onSampleRateChange(), never from process(). An
// engine switch is not an allocation either: every column holds one of each
// light engine already (Mangrove x6, Easel x3, Solina, PS-3100, SMR, Plonk x6,
// Three Sisters x8: about 1.7 MB a column), and the two that hold seconds of
// audio, the grains and the tape loop, exist once and go to one column at a
// time. Only the engine a column plays is run, and not even that once the
// column has been silent for a second.
//
// Separate outputs (2026-10-27), as FORET: a layer whose LAYER output is
// cabled (`separate`) leaves the mix entirely: OUT L/R, what Push Core hears,
// Freeze, the sends to the echo and the reverb, and the "mix of the other
// layers" that a Grains or Tape layer takes. Its jack carries it as before
// (after its level and pan, before the space); a layer chosen by name as
// another's SOURCE still feeds it.
//
// (2026-11-03) An insert per layer (layerIns), as FORET's tracks: after the
// layer's own chain (its engine, its tone), before its level, pan and sends;
// its LAYER output carries it. None = the layer as it was, nothing run.
// Locks on the voyage (voyLock): each step of the voyage may hold values of
// its own for any control an atmosphere holds (and the inserts' doses); the
// step's atmosphere is reached with them, glided over the morph. AUTO STORE
// (autoStore, as RACINE's): the atmosphere left keeps what it played, its
// step's locks excepted.
#include "../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include "../../core/Tuning.hpp"  // (2026-11-17, SONS3 jeu) TUNING
#include "../../core/RackNrg.hpp"  // (lot 0812B) the rack's reach of its ENERGY
#include "../../core/SepFade.hpp"  // (v1 coherence) an own jack fades in / out of the mix
#include "../../core/Dyn.hpp"
#include "../../core/InsertMod.hpp"  // (r2, D9) the locks of the inserts' settings
#include "../../core/RackXfade.hpp"  // (2026-11-05) wave 4: the rack crossfader
#include "../../core/Doze.hpp"  // (r4 perf) the engine asleep in silence
#define BRUME_HAS_UNHEARD 1  // (lot 0812E dormir) brume::Engine::unheard (tools/perf_r4.cpp asks)
#include "Atmos.hpp"
#include "Freeze.hpp"
#include "Layers.hpp"
#include "Movement.hpp"
#include "Space.hpp"
#include "../../core/Temp.hpp"

#include <cstring>

namespace brume {

/// What the module hands over at every sample.
struct Context {
	const theory::Scale* scale = &theory::mood(0);
	int root = 0;
	float bpm = 120.f;
	bool running = false;
	float swing = 0.f;    // (lot2012 rosee4) Core's swing, 0..1: FRICHE's gates follow it
	bool swing8 = false;  // Core's swing in eighths
};

struct Voice {
	bool on = false;      // latched
	bool pedal = false;   // released while the pedal holds it
	float env = 0.f;
	float hz = 0.f, target = 0.f;
	float press = 0.f, swell = 0.f;
	float attack = 1.f, release = 1.f;  // seconds, for this note's current way
	double progress = 0., increment = 0.;
	float bend = 3.f;  // how fast the rise starts: 3 = as in 1.7, lower = more even
	float tail = 0.f, retrigger = 0.f;
	bool parked = false;
	float transport = 1.f;

	void advance(float dt) {
		transport = parked ? std::fmax(0.f, transport - dt * 50.f) : std::fmin(1.f, transport + dt * 50.f);
		if (progress >= 1. && retrigger <= 0.f)
			return;
		progress = std::fmin(1., progress + increment);
		float x = static_cast<float>(progress);
		// Rising: heard at once, so a short note is not lost. Falling: 42 dB evenly over the whole way.
		float level = on ? (1.f - fastd::exp2F(-1.442695f * bend * x)) / (1.f - fastd::exp2F(-1.442695f * bend))
		                 : (fastd::exp2F(7.f * (1.f - x)) - 1.f) / 127.f;
		retrigger = std::fmax(0.f, retrigger - dt * 200.f);
		env = on ? level + retrigger * (tail - level) : tail * level;
		if (progress >= 1.) env = on ? 1.f : 0.f;
	}
	float flash = 0.f;    // white on the pad after a tap
	// A note from outside (V/OCT + GATE, a driver next door): its own pitch,
	// semitones from C4 (its bend included), not the field's interval.
	bool ext = false;
	float extSemis = 0.f;
	float velGain = 1.f;  // the velocity of the pad that latched it (Vel to LEVEL)
	float force = 0.f;    // (lot 27) ... and what it does to the tone: -1 the softest, 0 a plain note (or one a GEN drew), 1 the hardest
	float pswell = 0.f;   // the pressure followed, for a destination other than SWELL
	uint8_t key = 0;      // (2026-12-01) its note of the KEYS view (Field.hpp), 0 = the field's own
};

struct LayerState {
	// All-pass copy in the side channel only. Remove its component in phase
	// with the centre, so a held sine does not move towards one speaker.
	float width = 0.f, phase[3] = {}, power = 0.f, cross = 0.f;
	float several = 0.f;  // 1 = more than one note held: only then do the notes part from each other
	void widen(float& a, float& b, float target, float dt) {
		width += std::fmin(1.f, dt * 160.f) * (target - width);
		if (target == 0.f && width < 1e-6f) width = 0.f;
		const float mid = (a + b) * 0.5f;
		float y = mid;
		for (int i = 0; i < 3; ++i) {
			float w = (i == 0 ? 500.f : i == 1 ? 3300.f : 19000.f) * dt;
			float k = (1.f - w) / (1.f + w);
			float next = phase[i] - k * y;
			phase[i] = y + k * next;
			y = next;
		}
		power += dt * 24.f * (mid * mid - power);
		cross += dt * 24.f * (mid * y - cross);
		if (width == 0.f) return;
		float side = width * (0.72f * (y - mid * clampR(cross / (power + 1e-9f), -1.f, 1.f)) + 0.25f * (a - b));
		a += side;
		b -= side;
	}
	// (2026-11-20, perf) The tone's coefficient of the exact path, kept.
	bool exactSet = false;
	float exactCut = 0.f, exactSr = 0.f, exactG = 0.f;
	int kind = K_MANGROVE;
	int want = K_MANGROVE;
	float switchGain = 1.f;
	float switchSeconds = 0.06f;
	float switchWait = 0.f;  // (lot 30) seconds its engine of before still plays (Engine::inTurn)
	float outL = 0.f, outR = 0.f;    // this sample, after level and pan (the layer's output)
	float prevL = 0.f, prevR = 0.f;  // the sample before (the sources)
	float sendL = 0.f, sendR = 0.f;
	float meter = 0.f;               // the level, for the pads and the panel
	float silent = 0.f;              // seconds without a note and without sound
	// Smoothed controls.
	float gain = 0.f, pan = 0.f, send = 0.f, cutoff = 1.f, mute = 1.f;
	// Targets, set every control block.
	float gainT = 0.f, panT = 0.f, sendT = 0.f, cutoffT = 1.f;
	float force = 0.f;  // (lot 27) the force of its notes, -1..1 (Voice::force)
	float voiceComp = 1.f;  // (v6) the gain for the notes held past three (Fin::voiceComp)
	float timbre = 0.5f, position = 0.5f, pitchCents = 0.f;
	float rootHz = 130.81f;
	float waveHz = 130.81f;
	bool limitWaveReso = false;
	float modShown = 0.f;            // the layer's modulation now, for the pads
	float press = 0.f;               // the pressure of its notes, where MOD sends it (not SWELL)
	// The tone: a two-pole low-pass (SVF, trapezoidal) per side.
	float ic1[2] = {}, ic2[2] = {};
	// (FINAL, CPU) The tone's coefficient and the pan's two gains, worked out at
	// the control block for its first and last sample and drawn in a line
	// between (the tan, exp2 and two sqrt of each sample, gone). Engine::
	// exactTone = true: the per-sample way of before (the tests compare them).
	float toneG = 0.f, toneGStep = 0.f, panL = 0.70710678f, panR = 0.70710678f, panLStep = 0.f, panRStep = 0.f;
	int coefStamp = -1;  // the control block its line was worked out for
	// (corr genres, G-15) The last block's cutoffs and pans and what they gave:
	// a cutoff and a pan that stay cost no tan, exp2 nor sqrt (the same bits).
	float memoC1 = -1.f, memoCN = -1.f, memoSr = 0.f, memoG1 = 0.f, memoGN = 0.f;
	float memoP1 = -2.f, memoPN = -2.f, memoL1 = 0.f, memoR1 = 0.f, memoLN = 0.f, memoRN = 0.f;
};

enum TransKind { TR_NONE, TR_BUILD, TR_CUT, TR_BREAKDOWN, TR_FADE };

// --- the locks of the voyage (2026-11-03) -------------------------------------------
/// The most locks a step of the voyage holds (the editor's kEditLocksMax).
constexpr int kVoyLocks = 16;
/// What a lock names: a Rack param of the table (< kParamCount, one an
/// atmosphere holds), the insert's MIX (kRefDose), a layer's insert MIX
/// (kRefDose + 1 + layer), or a native control of an engine of a layer
/// (nativeRef(layer, kind, index): the same as the jacks'; before the ultime
/// batch kRefNative + (layer * K_COUNT + kind) * 100 + index, K_COUNT being 9).
constexpr int kRefDose = 90000;
/// (r2, D9) A main setting of an insert (one of the five of core/InsertMod.hpp):
/// kRefInsLock + insert * kRefInsStride + place, insert 0 = the mix's, 1 + l
/// = layer l's (the same numbers as the jacks' refs, PushBrume kInsModRef).
/// Applied only where the atmosphere's insert holds that effect.
constexpr int kRefInsLock = 300000, kRefInsStride = 1000;
constexpr int kRefNative = 100000;
// (ultime) More engines than nine: the refs of the first nine keep the stride
// they were saved with (kKindStride = 9, frozen: a lock or an anchor of a
// patch of before names the same control), the engines past them live in a
// second space of their own (kRefNative2 + (layer * kKindsMax + kind) * 100 +
// index), below kRefNative + 100000 as the first (every "a native control"
// range test of before holds).
constexpr int kKindStride = 9;
constexpr int kKindsMax = 32;
constexpr int kRefNative2 = 120000;
// (lot 2412, moteurs) The engines from the 33rd on: a third space, after the
// second (its stride of 32 is saved: it does not move), eight more a layer.
constexpr int kKindsMore = 8;
constexpr int kRefNative3 = 160000;
static_assert(K_COUNT <= kKindsMax + kKindsMore, "the three spaces of the refs hold every engine");
static_assert(kRefNative2 + kLayers * kKindsMax * 100 <= kRefNative3, "the second space ends before the third");
static_assert(kRefNative3 + kLayers * kKindsMore * 100 <= kRefNative + 100000, "the third space stays under the star refs");
static_assert(kRefNative + kLayers * kKindStride * 100 <= kRefNative2, "the two spaces do not meet");
static_assert(kRefNative2 + kLayers * kKindsMax * 100 <= kRefNative + 100000, "the second space stays under the star refs");
/// The ref of native control `i` of engine `kind` of layer `layer`.
constexpr int nativeRef(int layer, int kind, int i) {
	return kind < kKindStride ? kRefNative + (layer * kKindStride + kind) * 100 + i
	       : kind < kKindsMax ? kRefNative2 + (layer * kKindsMax + kind) * 100 + i
	                          : kRefNative3 + (layer * kKindsMore + kind - kKindsMax) * 100 + i;
}
/// A ref of a native control back to its layer, engine and index (false: not one).
inline bool nativeRefParts(int ref, int& layer, int& kind, int& i) {
	if (ref >= kRefNative && ref < kRefNative + kLayers * kKindStride * 100) {
		int c = ref - kRefNative, lk = c / 100;
		i = c % 100;
		layer = lk / kKindStride;
		kind = lk % kKindStride;
		return true;
	}
	if (ref >= kRefNative2 && ref < kRefNative2 + kLayers * kKindsMax * 100) {
		int c = ref - kRefNative2, lk = c / 100;
		i = c % 100;
		layer = lk / kKindsMax;
		kind = lk % kKindsMax;
		return kind >= kKindStride && kind < K_COUNT;
	}
	if (ref >= kRefNative3 && ref < kRefNative3 + kLayers * kKindsMore * 100) {  // (lot 2412)
		int c = ref - kRefNative3, lk = c / 100;
		i = c % 100;
		layer = lk / kKindsMore;
		kind = kKindsMax + lk % kKindsMore;
		return kind < K_COUNT;
	}
	return false;
}
struct VoyLock {
	float lo = 0.f, hi = 0.f; // equal bounds mean historical absolute or a choice
	float play(float base) const {
		return hi > lo ? lo + (hi - lo) * core::stepPlay((base - lo) / (hi - lo), v) : v;
	}
	float mark() const { return hi > lo ? v : 0.f; }
	void store(float base, float played, float low, float high) {
		lo = low;
		hi = high;
		v = high > low ? core::stepStore((base - low) / (high - low), (played - low) / (high - low)) : played;
	}
	int ref = -1;  // -1 = free
	float v = 0.f;
};

// --- (corrlis) what the hand changed during a morph ---------------------------------------
// The filters of the layers, the pulse and the inserts of an atmosphere come half way. What
// differs by then from what played when the morph began is the hand's (a pad, an encoder, a
// macro, the XL, an automation: all write there): it stays, setting by setting; the rest is
// the atmosphere's.
template <typename T>
inline void handKeeps(T& to, const T& from, const T& now) {
	if (now != from)
		to = now;
}
inline friche::Pulse handOver(friche::Pulse to, const friche::Pulse& from, const friche::Pulse& now) {
	handKeeps(to.on, from.on, now.on);
	handKeeps(to.roll, from.roll, now.roll);
	handKeeps(to.grit, from.grit, now.grit);
	handKeeps(to.low, from.low, now.low);
	handKeeps(to.metal, from.metal, now.metal);
	handKeeps(to.motion, from.motion, now.motion);
	handKeeps(to.dark, from.dark, now.dark);
	for (int l = 0; l < kLayers; l++) {
		const uint16_t steps = static_cast<uint16_t>(from.pat[l] ^ now.pat[l]);
		to.pat[l] = static_cast<uint16_t>((to.pat[l] & ~steps) | (now.pat[l] & steps));
		uint32_t acc = from.acc[l] ^ now.acc[l];
		acc = (acc | (acc >> 1)) & 0x55555555u;
		acc |= acc << 1;  // both bits of a step whose level moved
		to.acc[l] = (to.acc[l] & ~acc) | (now.acc[l] & acc);
		handKeeps(to.div[l], from.div[l], now.div[l]);
		handKeeps(to.drift[l], from.drift[l], now.drift[l]);  // (lot 2512, machines)
		handKeeps(to.gate[l], from.gate[l], now.gate[l]);
		handKeeps(to.filt[l], from.filt[l], now.filt[l]);
	}
	return to;
}
inline LayerFilt handOver(LayerFilt to, const LayerFilt& from, const LayerFilt& now) {
	for (int l = 0; l < kLayers; l++) {
		handKeeps(to.model[l], from.model[l], now.model[l]);
		handKeeps(to.reso[l], from.reso[l], now.reso[l]);
		handKeeps(to.xfm[l], from.xfm[l], now.xfm[l]);
		handKeeps(to.env[l], from.env[l], now.env[l]);  // (corr3) ENV too
		for (int i = 0; i < core::shape::SH_COUNT; i++)  // (29/12)
			handKeeps(to.shape[l].v[i], from.shape[l].v[i], now.shape[l].v[i]);
	}
	return to;
}
/// An effect the hand chose comes with its settings and its MIX as heard.
inline core::InsertState handOver(core::InsertState to, const core::InsertState& from, const core::InsertState& now) {
	if (now == from)
		return to;
	const bool fxA = now.fx != from.fx, fxB = now.fx2 != from.fx2;
	const int plus = core::IFX_FPLUS;
	bool plusMoved = (fxA && now.fx == plus) || (fxB && now.fx2 == plus);
	for (int f = 0; f < core::IFX_COUNT; f++)
		for (int k = 0; k < core::kInsertParams; k++) {
			plusMoved = plusMoved || (f == plus && now.p[f][k] != from.p[f][k]);
			if ((fxA && f == now.fx) || (fxB && f == now.fx2))
				to.p[f][k] = now.p[f][k];
			else
				handKeeps(to.p[f][k], from.p[f][k], now.p[f][k]);
		}
	if (plusMoved && to.spare[1] != now.spare[1]) {  // FILTER+ on another scale of models: whole
		std::memcpy(to.p[plus], now.p[plus], sizeof(to.p[plus]));
		to.spare[1] = now.spare[1];
	}
	handKeeps(to.fx, from.fx, now.fx);
	handKeeps(to.fx2, from.fx2, now.fx2);
	handKeeps(to.pos, from.pos, now.pos);
	handKeeps(to.drive, from.drive, now.drive);
	handKeeps(to.spare[0], from.spare[0], now.spare[0]);
	if (fxA)
		to.mix = now.mix;
	else
		handKeeps(to.mix, from.mix, now.mix);
	if (fxB)
		to.mix2 = now.mix2;
	else
		handKeeps(to.mix2, from.mix2, now.mix2);
	for (int i = 0; i < core::InsertState::kLayerVals; i++)
		handKeeps(to.lay[i], from.lay[i], now.lay[i]);
	handKeeps(to.band, from.band, now.band);
	handKeeps(to.bandHz, from.bandHz, now.bandHz);
	handKeeps(to.bandOct, from.bandOct, now.bandOct);
	to.edit = now.edit;  // the slot the pages show
	return to;
}

struct Engine {
	static constexpr int kBlock = 16;
	float sr = 48000.f;
	float smoothK = 0.f, muteK = 0.f, duckK = 0.f;
	float knob[kParamCount];
	float native[kLayers][K_COUNT][kNativeMax];
	Voice voice[kLayers][kRows];
	LayerState layer[kLayers];
	float penvCents = 0.f;  // (lot1512 sounddesign) the pitch envelope of MOD:PITCH, cents (PushBrume sets it)
	MangroveLayer mangrove[kLayers];
	EaselLayer easel[kLayers];
	SolinaLayer solina[kLayers];
	Ps3100Layer ps3100[kLayers];
	SmrLayer smr[kLayers];
	PlonkLayer plonk[kLayers];
	SistersLayer sisters[kLayers];
	// (ultime) The three engines past the ninth, one of each a column (light:
	// a Taurus, four DX7 engines, eight wavetable oscillators reading one
	// shared bank).
	TaurusLayer taurus[kLayers];
	FmLayer fm[kLayers];
	nature::Layer natureL[kLayers];  // (SONS4)
	additive::Layer additiveL[kLayers];
	vox::Layer voxL[kLayers];  // (reana3) VOX
	// (v2 FRICHE) The industrial engines (Indus.hpp), one of each a column
	// (STORM plays natureL: a column plays one engine at a time).
	indus::Subharm subharmL[kLayers];
	indus::Feedback feedbackL[kLayers];
	indus::Metal metalL[kLayers];
	indus::Shepard shepardL[kLayers];
	indus::Rumble rumbleL[kLayers];
	indus::Hum humL[kLayers];
	indus::Lyra lyraL[kLayers];
	indus::Spectral spectralL[kLayers];
	tanpura::Tanpura tanpuraL[kLayers];  // (lot 0312)
	chaosdrone::ChaosDrone chaosL[kLayers];  // (lot 0312)
	xpander::Layer xpanderL[kLayers];  // (lot 0312 rares)
#ifdef PUSHRACK_APP
	// LINKS edits a copy of the packed matrix for this sample only.
	float xpLinked[kLayers][kNativeMax] = {};
	unsigned xpLinkedMask = 0;
#endif
	binaural::Binaural binauralL[kLayers];  // (lot 0312)
	synthidrone::Synthi synthiL[kLayers];  // (LOT0312) the Synthi AKS
	baschet::Baschet baschetL[kLayers];  // (lot 2412)
	scanned::Scanned scannedL[kLayers];  // (lot 2412)
	ans::Ans ansL[kLayers];  // (lot 2412)
	dronecmd::DroneCmd dronecmdL[kLayers];  // (lot 2412)
	resona::Pad resonaL[kLayers];  // (lot 2412 moteurs 2)
	fourses::Fourses foursesL[kLayers];  // (lot 2512, circuits)
	weird::Weird weirdL[kLayers];
	/// (v2 FRICHE) The tempo, in beats (0 .. indus::kBeatLoop): it runs at the
	/// tempo always (a drone pulses with the transport stopped too) and is put
	/// on Core's clock at each tick while it runs (syncBeat), so that the
	/// engines that pulse and the gates fall on the kick.
	double beat = 0.0;
	void syncBeat(int64_t tick) {
		double b = static_cast<double>(tick % static_cast<int64_t>(24 * indus::kBeatLoop)) / 24.0;
		beat = b;
		songTick = tick;
		subTick = 0.0;
		// (lot2012 mesure2) FRICHE's gates turn on the bars of the rack's meter: the beat
		// (of this loop) a bar line falls on. 4/4 from 0: none, as before.
		const core::meter::State ms = core::meter::current();
		if (ms.id == core::meter::M44 && ms.origin == 0) {
			fricheFx.meter = 0;
			fricheFx.originBeat = 0.0;
		}
		else {
			const int64_t span = static_cast<int64_t>(ms.ticksPerBar()) * 12, d = tick - ms.origin;
			fricheFx.meter = ms.id == core::meter::M44 ? -1 : ms.id;
			fricheFx.originBeat = b - static_cast<double>(((d % span) + span) % span) / 24.0;
		}
	}
	/// (2026-11-30) The tick of Core played last (-1: none since the stop) and
	/// the part of a tick since: the whole position since Play (`beat` wraps at
	/// kBeatLoop), for the modulators on the tempo.
	int64_t songTick = -1;
	double subTick = 0.0;
	double songPos = -1.0;  // songBeat() of this sample
	/// The beats since Play; -1 while stopped. Once a sample, asleep and frozen
	/// too: a Stop is seen there, and the phase is right at the wake.
	double songBeat() {
		if (!ctx.running)
			songTick = -1;
		if (songTick < 0)
			return -1.0;
		double at = (static_cast<double>(songTick) + subTick) / 24.0;
		subTick = std::fmin(0.999, subTick + static_cast<double>(ctx.bpm) / 60.0 * 24.0 / sr);
		return at;
	}
	WaveLayer wave[kLayers];
	MimeoLayer mimeo;  // (ultime) one, as the grains and the tape: its memory made on the UI thread when a column takes it
	GrainsLayer grains;
	TapeLayer tape;
	Movement move;
	Space space;
	Freeze freeze;
	Context ctx;
	int block = 0;
	int grainsOwner = 4, tapeOwner = 7;
	// The breath (ENERGY): the strip, the rack's offset, and its slow follow.
	float breath = 0.5f;
	float rackOffset = 0.f;
	// Rack transitions (see transition()).
	int transKind = TR_NONE;
	float transProgress = 0.f;
	float transStep = 0.f;  // progress per tick, from its pace (0: not known yet)
	float tEnergy = 0.f, tSend = 0.f, tShimmer = 0.f, tTone = 0.f, tMove = 0.f, tThin = 0.f, tSwell = 0.f;
	// (2026-11-17, fix) What the transition asks; the offsets above glide to it
	// (kTransGlide, at each control block): at the landing they went to 0 in one
	// block (a jump of 2.2 V at the arrival of a BUILD).
	float tEnergyT = 0.f, tSendT = 0.f, tShimmerT = 0.f, tToneT = 0.f, tMoveT = 0.f, tThinT = 0.f, tSwellT = 0.f;
	static constexpr float kTransGlide = 0.06f;  // s
#ifndef BRUME_TRANS_RELEASE
#define BRUME_TRANS_RELEASE 0.35f
#endif
	static constexpr float kTransRelease = BRUME_TRANS_RELEASE;  // s (fix2)
#ifndef BRUME_SHIMMER_TOP
#define BRUME_SHIMMER_TOP 3.f
#endif
	static constexpr float kShimmerTop = BRUME_SHIMMER_TOP;  // (fix2) the shimmer's law at the top
	static constexpr int kNotesFree = 3;  // notes held in a layer before its level is shared
	float duck = 1.f, duckT = 1.f;
	// Absorb, the pedal.
	bool absorb = false;
	float absL = 0.f, absR = 0.f;
	float absLevel = 0.f;
	bool sustain = false;
	// The controls added with the charter (Params.hpp, Extra): Rack params after
	// the table, the player's (an atmosphere does not hold them).
	float ext[X_COUNT];
	bool solo[kLayers] = {};
	// (2026-10-27) The LAYER outputs cabled, set by the module at every
	// sample: such a layer leaves the mix (OUT L/R, what Core hears, Freeze,
	// the sends to the echo and the reverb, the "mix of the other layers" a
	// Grains or Tape layer takes). All false = the sound of before.
	bool separate[kLayers] = {};
	core::SepFade sepFade[kLayers];  // (v1 coherence) a layer's own jack: out of the mix over 4 ms
	// Duck (FX): the side-chain bus (FORET's kick), 0..1, and how far it pulls.
	float sidechain = 0.f;
	float duckEnv = 0.f;
	// (2026-11-05, sound batch) Each layer's SEND A / SEND B to Push Core's
	// shared reverb / echo (core/SharedFx.hpp), 0..1, and the detail of the
	// Duck (core/Dyn.hpp; X_DUCK is its depth, X_DUCKREL its release, as
	// before). Saved with the patch ("coreFx") and in the Undo; an atmosphere
	// does not hold them (as Duck). Their defaults: nothing sent, the duck of before.
	struct CoreFx {
		float sendA[kLayers] = {}, sendB[kLayers] = {};
		float sendC[kLayers] = {}, sendD[kLayers] = {};  // (v1 coherence) to Core's buses C and D (FX 6/7 SENDS)
		float duckSource = 0.f;  // 0 = the kick of the side-chain bus (the only one here)
		float duckAttack = 0.f;  // 0..1: 0 .. 50 ms
		float duckHold = 0.f;    // 0..1: 0 .. 500 ms
		float duckCurve = 0.f;   // 0..1
	};
	CoreFx coreFx;
	core::dyn::Duck duckDyn;
	/// What the layers send to Core's shared FX this sample (volts, after the master and the duck).
	float coreAL = 0.f, coreAR = 0.f, coreBL = 0.f, coreBR = 0.f;
	float coreCL = 0.f, coreCR = 0.f, coreDL = 0.f, coreDR = 0.f;  // (v1 coherence) buses C, D
	/// Instant at 0 (the dip of before), 50 ms at the top.
	static float duckAttackMs(float x) { return 50.f * x * x; }
	static float duckHoldMs(float x) { return 500.f * x * x; }
	/// The release of before: 20 ms .. 0.8 s on X_DUCKREL.
	static float duckReleaseMs(float x) { return 20.f * core::fast::pow(40.f, x < 0.f ? 0.f : (x > 1.f ? 1.f : x)); }
	// Outputs of the sample.
	float outL = 0.f, outR = 0.f;
	float dryL = 0.f, dryR = 0.f;
	float modCv[kMods] = {};
	float masterMeter = 0.f;

	// (2026-11-02) Silent: a scene of Session says "nothing". BRUME has no steps
	// to stop: its layers fade out over kRestSeconds (the echo and the reverb
	// ring out, the voyage waits), and fade back in when it plays again. The
	// notes stay as they are. Not saved.
	static constexpr float kRestSeconds = 1.f;
	bool transportStopped = false;
	float cloudGain = 1.f;
	bool resting = false;
	float restLevel = 1.f;  // 1 = as it plays, 0 = silent (the ramp, before its S curve)
	float restGain() const { return restLevel * restLevel * (3.f - 2.f * restLevel); }

	// --- the atmospheres ---------------------------------------------------------
	Atmos scene[kScenes];
	int current = -1;     // the scene last called (-1: none, or one loaded from Browse)
	struct Morph {
		bool active = false;
		float t = 1.f, seconds = 0.f;
		int target = -1;
		float from[kParamCount], to[kParamCount];
		bool held[kParamCount];
		bool nHeld[kLayers][kNativeMax] = {};  // (v10) the natives the hand turned during it
		float nFrom[kLayers][kNativeMax], nTo[kLayers][kNativeMax];
		bool sameKind[kLayers];
		bool there[kLayers] = {};  // (lot 30) this column's settings are already those of the end (settled)
		core::InsertState insTo;  // the atmosphere's insert, taken half way
		bool insPending = false;
		// (2026-11-03) The layers' inserts, taken half way too; and the doses
		// (the insert's MIX, then each layer's) a lock of the voyage glides.
		core::InsertState layerInsTo[kLayers];
		bool layerInsPending = false;
		bool doseGlide[1 + kLayers] = {};
		float doseFrom[1 + kLayers] = {}, doseTo[1 + kLayers] = {};
		friche::Pulse pulseTo;  // (v2 FRICHE) the atmosphere's pulse, taken half way
		bool pulsePending = false;
		LayerFilt filtTo;  // (lot2012 filtres) the layers' own filters, taken half way
		bool filtPending = false;
		// (corrlis) What played when it began (handOver); the doses as it last wrote them.
		core::InsertState insFrom, layerInsFrom[kLayers];
		friche::Pulse pulseFrom;
		LayerFilt filtFrom;
		float doseLast[1 + kLayers] = {};
	} morph;
	/// (corrlis) From here on what changes in the pulse, the filters and the inserts is the hand's.
	void morphFromHere() {
		morph.insFrom = ins.s;
		for (int l = 0; l < kLayers; l++)
			morph.layerInsFrom[l] = layerIns[l].s;
		morph.pulseFrom = pulse;
		morph.filtFrom = filt;
		for (int k = 0; k <= kLayers; k++)
			morph.doseLast[k] = doseNow(k);
	}
	float doseNow(int k) const { return k == 0 ? ins.s.mix : layerIns[k - 1].s.mix; }
	bool doseGlides(int k) const { return morph.doseGlide[k] && doseNow(k) == morph.doseLast[k]; }
	/// What the morph brings half way, the hand's changes kept (k: 0 the insert, 1 + l layer l's).
	core::InsertState insComing(int k) const {
		const core::InsertState& to = k == 0 ? morph.insTo : morph.layerInsTo[k - 1];
		core::InsertState r = handOver(to, k == 0 ? morph.insFrom : morph.layerInsFrom[k - 1], k == 0 ? ins.s : layerIns[k - 1].s);
		if (morph.doseGlide[k])  // it moves by itself, or the hand has it
			r.mix = doseGlides(k) ? to.mix : doseNow(k);
		return r;
	}
	friche::Pulse pulseComing() const { return handOver(morph.pulseTo, morph.pulseFrom, pulse); }
	LayerFilt filtComing() const { return handOver(morph.filtTo, morph.filtFrom, filt); }
	/// A dose that glides and that the hand turned is the hand's.
	void dosesOfHand() {
		for (int k = 0; k <= kLayers; k++)
			morph.doseGlide[k] = doseGlides(k);
	}
	/// They come: at half way, or when it ends before.
	void morphHalf() {
		Morph& m = morph;
		if (m.insPending)
			ins.s = insComing(0);  // a change of effect fades over 5 ms
		if (m.layerInsPending)
			for (int l = 0; l < kLayers; l++)
				layerIns[l].s = insComing(1 + l);
		if (m.pulsePending)  // (v2 FRICHE)
			pulse = pulseComing();
		if (m.filtPending)  // (lot2012 filtres)
			filt = filtComing();
		m.insPending = m.layerInsPending = m.pulsePending = m.filtPending = false;
	}
	/// Around a sample whose settings the jacks move (PushBrume, process()): what they put on
	/// a setting is not the hand's. Half way waits for the end of the sample, the settings back
	/// as the knobs hold them; a morph begun meanwhile (the voyage) starts from there too.
	bool jacksIn = false, fromDue = false;
	void jacksOn() {
		if (morph.active)
			dosesOfHand();
		jacksIn = true;
	}
	void jacksOff() {
		jacksIn = false;
		if (fromDue)
			morphFromHere();
		fromDue = false;
		const Morph& m = morph;
		if ((m.insPending || m.layerInsPending || m.pulsePending || m.filtPending) && (!m.active || m.t >= 0.5f))
			morphHalf();
	}
	/// (v2 FRICHE) The pulse that plays (Friche.hpp) and its sound. Off (a
	/// BRUME, every atmosphere of before): nothing run.
	friche::Pulse pulse;
	/// (an2212 moteurs) How much of the pulse is heard: switched on or off while the layers
	/// sound, its gates cut or opened them in one sample (0.8 V). Over 5 ms;
	/// -1 = nothing heard yet, taken as it is.
	float pulseW = -1.f;
	friche::Pulse pulseOut;  // the pulse while it is let go: Fx runs only one that is on
	const friche::Pulse& pulseHeard() {
		if (pulse.on)
			return pulse;
		pulseOut = pulse;
		pulseOut.on = true;
		return pulseOut;
	}
	friche::Fx fricheFx;
	/// (lot2012 filtres) Each layer's own filter past its Tone (LayerFilt.hpp): its
	/// settings (MODEL, RESO; a MOD jack moves them for a sample) and its cells.
	/// MODEL 0 everywhere (every patch of before): the Tone, nothing else run.
	LayerFilt filt;
	core::OwnFilter lfilt[kLayers];
	// (29/12) THE SHAPE OF EACH LAYER (filt.shape, core/SoundShape.hpp): the envelope of its filter (the
	// Tone, or its MODEL) starts again at each note and at each gate of the pulse; DECAY and SUSTAIN play
	// once its Swell is up, its Release is its notes' own; its drive and its fold stand before or after its
	// filter. ENV moves the Tone too. At rest: nothing runs, the layer of before to the bit.
	core::shape::Dirt shapeDirt[kLayers];
	core::shape::Envs shapeEnv[kLayers];
	bool shapeOn[kLayers] = {};
	int shapeHit[kLayers] = {};      // a note came: 1 over others, 2 from silence
	float shapeSwell[kLayers] = {};  // its Swell, seconds
	int shapeGate[kLayers] = {};     // the gates of the pulse heard
	int shapeTick[kLayers] = {};     // samples before the Tone's coefficient again
	float shapeG[kLayers] = {}, shapeLevel[kLayers] = {};  // that coefficient; the layer's level, for ENV (FILTER+'s: 3 ms up, 120 ms down)
	bool shapeMoves(int l) const { return shapeOn[l] && (shapeEnv[l].filtOn || filt.env[l] != 0.f); }
	/// At each control block.
	void shapeSet(int l) {
		core::shape::Envs& e = shapeEnv[l];
		const core::shape::Dirt& d = shapeDirt[l];
		e.set(filt.shape[l], true, sr, kBlock);
		const bool leaves = d.dr[0].at.in > 0.f || d.dr[1].at.in > 0.f || d.fo[0].active(0.f, 0.f) || d.fo[1].active(0.f, 0.f);
		shapeOn[l] = leaves || !filt.shape[l].plain() || e.vol.on || (filt.env[l] != 0.f && core::ownFilterModel(filt.model[l]) == 0);
	}
	void shapeStruck(int l, float swell) {
		bool sounds = false;
		for (int r = 0; r < kRows; r++)
			sounds = sounds || voice[l][r].env > 1e-3f;
		shapeHit[l] = sounds ? 1 : 2;
		shapeSwell[l] = swell;
	}
	/// A sample of layer `l` before its filter: its cutoff (0..1), moved. `held`: how many notes it holds.
	__attribute__((noinline)) float shapeBefore(int l, float cutoff, int held, float& a, float& b) {
		const core::shape::Set& s = filt.shape[l];
		core::shape::Envs& e = shapeEnv[l];
		if (shapeHit[l] || shapeGate[l] != fricheFx.opened[l]) {
			e.strike(s, true, sr, shapeHit[l] != 2);
			if (shapeHit[l]) {
				e.vol.wait[0] = static_cast<int>(shapeSwell[l] * sr);
				float vel = 0.f;
				for (int r = 0; r < kRows; r++)
					if (voice[l][r].on)
						vel = std::fmax(vel, (voice[l][r].velGain - 0.35f) / 0.65f);  // (noteOnExt)
				shapeDirt[l].vel = clamp01(vel);
			}
			shapeHit[l] = 0;
			shapeGate[l] = fricheFx.opened[l];
		}
		if (!held)
			e.release();
		shapeDirt[l].before(a, b, s, sr);
		if (!shapeMoves(l))
			return cutoff;
		float up = e.octaves(s);
		if (core::ownFilterModel(filt.model[l]) == 0 && filt.env[l] != 0.f) {  // a MODEL follows by itself
			const float in = 0.5f * (std::fabs(a) + std::fabs(b));
			shapeLevel[l] += std::fmin(1.f, 1.f / ((in > shapeLevel[l] ? 0.003f : 0.12f) * sr)) * (in - shapeLevel[l]);
			up += core::shape::kFilterOctaves * filt.env[l] * std::fmin(1.f, shapeLevel[l] / 5.f);
		}
		const float cut = clampR(cutoff + up / 8.5f, 0.f, 0.998f);
		if (--shapeTick[l] <= 0) {
			shapeTick[l] = 4;
			shapeG[l] = toneCoef(cut);
		}
		return cut;
	}
	__attribute__((noinline)) void shapeAfter(int l, float& a, float& b) {
		shapeDirt[l].after(a, b, filt.shape[l], sr);
		if (shapeEnv[l].vol.on) {
			const float g = shapeEnv[l].volume();
			a *= g;
			b *= g;
		}
	}
	// The insert (core/Insert.hpp): an effect of the house on the sound of the
	// machine, PRE (on the dry mix, before the space; the sends go to the echo
	// and the reverb as they are, in parallel) or POST (at the output, after
	// the duck). Each atmosphere keeps its own.
	core::Insert ins;
	// (2026-11-03) The insert of each layer: the same house insert, after the
	// layer's own chain (its engine and its tone), before its level, pan and
	// sends; its LAYER output carries it. One place (no PRE / POST). None
	// chosen (every patch and atmosphere of before): the layer as it was, to
	// the sample, nothing run. Each atmosphere keeps them (they come half way
	// through the morph, as the insert of the mix).
	core::Insert layerIns[kLayers];
	/// UI thread, at each frame: the Space Echo and the house's Big of the
	/// layers' inserts that want them (the insert of the mix: its label).
	void serviceLayerInserts() {
		for (core::Insert& i : layerIns)
			i.serviceUi();
		// (ultime) the Mimeophon's memory, made when a column takes it; (r1, S3)
		// given back when no column holds it and no atmosphere stored calls it.
		bool mimeoWanted = ownerOf(K_MIMEO) >= 0;
		for (int s = 0; s < kScenes && !mimeoWanted; s++)
			if (scene[s].used)
				for (int l = 0; l < kLayers && !mimeoWanted; l++)
					mimeoWanted = static_cast<int>(std::lround(scene[s].param[pB(l, B_ENGINE)])) == K_MIMEO;
		mimeo.serviceUi(mimeoWanted);
	}
	// The voyage.
	int voyageStep = -1;
	float voyageLeft = 0.f, voyageLength = 0.f;
	bool voyageWas = false;
	// (2026-11-03) The locks of each step of the voyage (not in the
	// atmospheres: the voyage's own, as its lengths), and the atmosphere a step
	// goes to with them.
	VoyLock voyLock[kVoyageSteps][kVoyLocks];
	Atmos voyTarget;
	int doseLockMask = 0;  // the doses the next morph glides (bit 0 the insert's, 1 + l a layer's)
	// AUTO STORE (as RACINE's): the atmosphere left keeps what it played.
	// Off here (a surface of the tests, a patch saved before it); the module
	// turns it on for a new BRUME.
	bool autoStore = false;
	// (2026-11-05, son) The detail of the space, +ESPACE 3/3 (Space.hpp): the
	// machine's, not an atmosphere's (a voyage does not move them); saved with
	// the patch ("spaceDetail"), in the Undo. At rest: the sound of before.
	struct SpaceDetail {
		float rvPre = kRvPreRest, rvTone = kRvToneRest, rvDiff = kRvDiffRest;
		int ecSync = 0;
		float ecWidth = 0.f;
	} detail;
	// (FINAL) The floor (the final batch): what lets BRUME sit under a kick
	// and a bass, and its ties to the rack. The machine's, not an atmosphere's;
	// saved with the patch ("final"), in the Undo. Here (a surface of the
	// tests, a patch saved before) everything as before; the module gives a
	// new BRUME fresh().
	//   lowCut    LOW CUT (+ESPACE 1/3 encoder 8): a 12 dB/oct high-pass on the
	//             whole machine (dry, echo and reverb), before its limiter.
	//   bassMono  BASS MONO (+ESPACE 3/3 encoder 7): the sides high-passed, so
	//             that the lows are mono.
	//   verbCut   Rv Cut (+ESPACE 3/3 encoder 4): a high-pass on the sends into
	//             the echo and the reverb (the 224 holds its lows 15 s).
	//   limitHold the master's limiter holds its peak 30 ms before it lets go:
	//             no ripple of its gain under a low note (no menu: on for a new
	//             BRUME, off for a patch of before).
	//   rackNrg   RACK NRG (AMPLI encoder 7): what Session's ENERGY does: OFF,
	//             or the breath (BREATH, as before).
	//   modSync   each modulator free (its Rate, as before) or one cycle in 1 ..
	//             32 bars of Core's tempo (Clip, a modulator: encoder 7; MOD 1/3
	//             encoder 8 for the layer's), its start on Play (2026-11-30).
	static constexpr float kForceTone = 0.3f;  // (lot 27) of the tone's travel (8.5 octaves)
	struct Fin {
		float lowCut = 0.f, bassMono = 0.f, verbCut = 0.f;
		bool limitHold = false;
		// (FINAL, CPU) the tone and the pan from the control block's line (not
		// bit for bit the samples of before: -79 dB apart). A patch of before
		// keeps the per-sample way, to the sample; a new BRUME the lighter one.
		bool fastTone = false;
		int rackNrg = 1;
		int modSync[kMods] = {};
		// (v6 textures) In a set, the pads added to a column raised BRUME by 9 LU in
		// 4 minutes (to the output's ceiling): past three notes held in a column,
		// -3 dB each time they double (gliding over 50 ms). A patch of before: off.
		bool voiceComp = false;
		// (corr3) The level shared between the notes the engine really adds up: a landscape
		// (Nature, Storm) or the Mimeophon no longer falls when notes are added. A patch of
		// before: off, its level stays.
		bool kindNotes = false;
		// (lot 27) The force of a note in the tone of its layer too; FRICHE's GEN accents its gates
		// (friche::genAccents). A patch of before: off.
		bool life = false;
		static Fin fresh() {
			Fin f;
			f.lowCut = kLowCutFresh;  // 30 Hz (fix2; was 80)
			f.bassMono = 0.486f;  // 120 Hz
			f.verbCut = 0.441f;   // 150 Hz
			f.limitHold = true;
			f.fastTone = true;
			f.voiceComp = true;
			f.kindNotes = true;
			f.life = true;
			f.rackNrg = kRackNrgSoft;  // (2026-11-17, fix; was OFF)
			return f;
		}
	} fin;
	// (FINAL) FILL (Session: Accent held = the rack FILL; Shift + Accent held
	// here): the breath, the movement and the sends open while held, the tone
	// brightens; back over a second and a half after.
	bool fillOn = false;
	float fillS = 0.f;
	// (FINAL, CPU) true = the tone and the pan worked out at every sample, as
	// before (the tests compare the two ways).
	bool exactTone = false;
	// (2026-11-05, the live batch) The atmospheres as stored by hand: the
	// first time AUTO STORE writes into atmosphere s, what the hand stored
	// there is kept in hand[s] (bit s of handKept); Select + its button takes
	// it back. A store by hand (a hold, GEN, a copy, a clear) drops it.
	Atmos hand[kScenes];
	uint32_t handKept = 0;  // (patterns32) a bit for each of the 32
	void handDrop(int s) {
		if (s >= 0 && s < kScenes)
			handKept = handKept & ~(1u << s);
	}
	// One more each time an atmosphere is called (a scene, the voyage): MUTATE's
	// anchor knows the material changed under it.
	uint32_t sceneSerial = 0;
	// Key changes.
	int lastRoot = -1;
	const theory::Scale* lastScale = nullptr;
	// (lot 0812C, C7) The chords: the degree of the mood the atmosphere stands
	// on (Atmos::degree), and CANOPEE's chord heard on the harmony bus (the
	// module reads it, a few times a second) with how the field follows it
	// (core::ChordFollowMode, OFF / ROOT / TONES / PEDAL; 0 = OFF, a patch of
	// before). Field.hpp fieldShift: the scale mode only (not the partials,
	// not the KEYS view, not a note from outside).
	int chordMode = 0;
	core::ChordNow chordIn;
	int degree = 0;
	FieldShift shiftOf(int l) const { return fieldShift(*ctx.scale, ctx.root, degree, chordMode, chordIn, l); }

	Engine() {
		buildTables();
		for (int i = 0; i < kParamCount; i++)
			knob[i] = param(i).def;
		for (int x = 0; x < X_COUNT; x++)
			ext[x] = extraDef(x).def;
		for (int l = 0; l < kLayers; l++) {
			for (int k = 0; k < K_COUNT; k++)
				nativeDefaults(k, native[l][k]);
			layer[l].kind = layer[l].want = kHomeKind[l];
			layer[l].pan = layer[l].panT = knob[pA(l, A_PAN)];
		}
		const Atmos* f = factory::table();
		for (int s = 0; s < kScenes; s++)
			scene[s] = s < 8 ? f[s] : Atmos();  // (patterns32) the eight of before: A1-A8
		std::memset(morph.held, 0, sizeof(morph.held));
		setSampleRate(48000.f);
	}

	// --- set-up (not the audio thread) ---------------------------------------------
	void setSampleRate(float rate) {
		sr = rate;
		for (int l = 0; l < kLayers; l++) {
			mangrove[l].setSampleRate(rate);
			easel[l].setSampleRate(rate);
			solina[l].setSampleRate(rate);
			ps3100[l].setSampleRate(rate);
			smr[l].setSampleRate(rate);
			plonk[l].setSampleRate(rate);
			sisters[l].setSampleRate(rate);
			taurus[l].setSampleRate(rate);  // (ultime)
			fm[l].setSampleRate(rate);
		natureL[l].setSampleRate(rate);
		additiveL[l].setSampleRate(rate);
		voxL[l].setSampleRate(rate);
			subharmL[l].setSampleRate(rate);  // (v2 FRICHE)
			feedbackL[l].setSampleRate(rate);
			metalL[l].setSampleRate(rate);
			shepardL[l].setSampleRate(rate);
			rumbleL[l].setSampleRate(rate);
			humL[l].setSampleRate(rate);
			lyraL[l].eng.prepare(rate);
			tanpuraL[l].prepare(rate);
			lyraL[l].setSampleRate(rate);
			spectralL[l].setSampleRate(rate);
			tanpuraL[l].setSampleRate(rate);  // (lot 0312)
			chaosL[l].setSampleRate(rate);
			xpanderL[l].setSampleRate(rate);  // (lot 0312 rares)
			binauralL[l].setSampleRate(rate);  // (lot 0312)
			synthiL[l].setSampleRate(rate);  // (LOT0312)
			baschetL[l].setSampleRate(rate);  // (lot 2412)
			scannedL[l].setSampleRate(rate);  // (lot 2412)
			ansL[l].setSampleRate(rate);  // (lot 2412)
			dronecmdL[l].setSampleRate(rate);  // (lot 2412)
			resonaL[l].setSampleRate(rate);  // (lot 2412 moteurs 2)
			foursesL[l].setSampleRate(rate);  // (lot 2512, circuits)
			weirdL[l].setSampleRate(rate);
			wave[l].setSampleRate(rate);
		}
		grains.setSampleRate(rate);
		tape.setSampleRate(rate);
		mimeo.setSampleRate(rate);  // (ultime)
		move.setSampleRate(rate);
		space.setSampleRate(rate);
		freeze.setSampleRate(rate);
		fricheFx.setSampleRate(rate);  // (v2 FRICHE)
		ins.setSampleRate(rate);
		for (core::Insert& li : layerIns)
			li.setSampleRate(rate);
		for (core::OwnFilter& f : lfilt) {  // (lot2012 filtres)
			f.midSide = true;                // (lot2012 filtres2) MS-20 and WASP in mono per layer
			f.setSampleRate(rate);
		}
		smoothK = 1.f - std::exp(-1.f / (0.01f * rate));
		muteK = 1.f - std::exp(-1.f / (0.15f * rate));
		duckK = 1.f - std::exp(-1.f / (0.008f * rate));
		duckDyn.setSampleRate(rate);
	}
	void ramp(Voice& v, float seconds, bool rising) {
		v.progress = 0.;
		v.increment = 1. / (std::fmax(seconds, 0.005f) * sr);
		v.bend = clampR(4.f / std::fmax(seconds, 0.005f), 0.75f, 3.f);
		v.tail = v.env;
		v.retrigger = rising && v.env > 0.f ? 1.f : 0.f;
	}
	void transportChanged(bool run) {
		transportStopped = !run;
		for (auto& column : voice)
			for (Voice& v : column)
				v.parked = !run;
	}
	static bool isEngineParam(int id) { return id >= kBBase && id < kModBase && (id - kBBase) % B_COUNT == B_ENGINE; }

	// --- helpers -------------------------------------------------------------------
	int kindParam(int l) const { return static_cast<int>(std::lround(clampR(knob[pB(l, B_ENGINE)], 0.f, K_COUNT - 1.f))); }
	float* nativeOf(int l) { return native[l][layer[l].kind]; }
	const float* nativeOf(int l) const { return native[l][layer[l].kind]; }
	bool partials() const { return knob[pG(G_TUNING)] > 0.5f; }
	int octaveOf(int l) const { return static_cast<int>(std::lround(knob[pB(l, B_OCTAVE)])); }
	int bankOf(int l) const { return knob[pB(l, B_BANK)] > 0.5f ? 1 : 0; }
	float targetHz(int l, int r) const {
		const Voice& v = voice[l][r];
		if (v.ext)
			return kC4Hz * fastd::exp2F(v.extSemis / 12.f);
		if (v.key) {  // (2026-12-01) the KEYS view: tempered, or Core's tuning
			float st = static_cast<float>(keySemis(*ctx.scale, ctx.root, l, octaveOf(l), v.key));
			return kC4Hz * fastd::exp2F((core::tuning::on() ? core::tuning::semis(st, ((ctx.root % 12) + 12) % 12) : st) / 12.f);
		}
		// (lot 0812C, C7) The field on the atmosphere's chord or CANOPEE's.
		if (!partials()) {
			const FieldShift f = shiftOf(l);
			if (f.moves()) {
				const float st = static_cast<float>(scaleSemisOn(*ctx.scale, ctx.root, l, octaveOf(l), r, f));
				return kC4Hz * fastd::exp2F((core::tuning::on() ? core::tuning::semis(st, ((ctx.root % 12) + 12) % 12) : st) / 12.f);
			}
		}
		// (2026-11-17, SONS3 jeu) Core's tuning on the mood's notes (the partials are just already).
		if (!partials() && core::tuning::on())
			return kC4Hz * fastd::exp2F(core::tuning::semis(static_cast<float>(scaleSemis(*ctx.scale, ctx.root, l, octaveOf(l), r)), ((ctx.root % 12) + 12) % 12) / 12.f);
		return padHz(*ctx.scale, ctx.root, l, octaveOf(l), r, partials(), bankOf(l));
	}
	int extInt(int x) const { return static_cast<int>(std::lround(ext[x])); }
	bool anySolo() const {
		for (bool s : solo)
			if (s)
				return true;
		return false;
	}
	float rootHz(int l) const { return kC4Hz * fastd::exp2F(rootSemis(ctx.root, l, octaveOf(l)) / 12.f); }
	/// Who holds a singleton engine (-1 = nobody).
	int ownerOf(int kind) const {
		for (int l = 0; l < kLayers; l++)
			if (layer[l].kind == kind || layer[l].want == kind)
				return l;
		return -1;
	}
	/// May layer l take `kind` (the grains and the tape are on one column at a time)?
	bool mayTake(int l, int kind) const {
		if (!singleton(kind))
			return true;
		int o = ownerOf(kind);
		return o < 0 || o == l;
	}
	float morphSeconds() const { return morphBars(knob[pG(G_MORPH)]) * 240.f / std::fmax(ctx.bpm, 20.f); }
	float energy() const { return clamp01(breath + tEnergy + 0.3f * fillS); }  // (FINAL) + FILL
	bool layerSounds(int l) const {
		for (int r = 0; r < kRows; r++)
			if (voice[l][r].on || voice[l][r].env > 0.f)
				return true;
		return false;
	}
	uint8_t notesOf(int l) const {
		uint8_t m = 0;
		for (int r = 0; r < kRows; r++)
			if (voice[l][r].on)
				m |= static_cast<uint8_t>(1u << r);
		return m;
	}

	// --- notes -----------------------------------------------------------------------
	void noteOn(int l, int r, float attackScale = 1.f, uint8_t key = 0) {
		Voice& v = voice[l][r];
		v.key = key;
		v.attack = attackSeconds(knob[pA(l, A_ATTACK)]) * attackScale;
		v.parked = false;
		ramp(v, v.attack, true);
		v.ext = false;
		v.velGain = 1.f;
		v.force = 0.f;
		if (!v.on && v.env <= 0.f)
			v.hz = v.target = targetHz(l, r);
		shapeStruck(l, v.attack);  // (29/12)
		v.on = true;
		v.pedal = false;
		v.flash = 0.15f;
	}
	/// (lot 27) The force of a pad (0..1) as the tone hears it (Voice::force): a pad at 100 of 127 is a plain one.
	static float forceOf(float vel) {
		constexpr float kPlain = 100.f / 127.f;
		const float f = vel < 0.f ? 0.f : (vel > 1.f ? 1.f : vel);
		return f >= kPlain ? (f - kPlain) / (1.f - kPlain) : (f - kPlain) / kPlain;
	}
	/// A note from outside on row r of layer l: its own pitch (semitones from C4).
	void noteOnExt(int l, int r, float semis, float gain, float attackScale = 1.f) {
		Voice& v = voice[l][r];
		bool fresh = !v.on && v.env <= 0.f;
		noteOn(l, r, attackScale);
		v.ext = true;
		v.extSemis = semis;
		v.velGain = gain;
		v.force = forceOf((gain - 0.35f) / 0.65f);
		if (fresh)
			v.hz = v.target = targetHz(l, r);
	}
	/// `force`: even with the pedal down (Delete + a layer).
	void noteOff(int l, int r, float releaseScale = 1.f, bool force = false) {
		Voice& v = voice[l][r];
		if (!v.on)
			return;
		if (sustain && !force) {
			v.pedal = true;  // the pedal holds every note
			return;
		}
		v.release = releaseSeconds(knob[pA(l, A_RELEASE)]) * releaseScale;
		ramp(v, v.release, false);
		v.on = false;
		v.flash = 0.15f;
	}
	/// A tap: the note sounds and stays; tapped again it fades out.
	void toggle(int l, int r) {
		Voice& v = voice[l][r];
		if (v.on && !v.pedal && !v.parked)
			noteOff(l, r);
		else {
			v.pedal = false;
			noteOn(l, r);
		}
	}
	void setPressure(int l, int r, float p) { voice[l][r].press = clamp01(p); }
	void setSustain(bool on) {
		sustain = on;
		if (on)
			return;
		for (int l = 0; l < kLayers; l++)
			for (int r = 0; r < kRows; r++)
				if (voice[l][r].pedal) {
					voice[l][r].pedal = false;
					voice[l][r].on = true;
					noteOff(l, r);
				}
	}
	/// (lot36) PANIC of the window: every note of every layer gone in 50 ms, whatever its Release; the pedal up.
	void hush() {
		sustain = false;
		for (int l = 0; l < kLayers; l++)
			for (int r = 0; r < kRows; r++) {
				Voice& v = voice[l][r];
				v.on = v.pedal = false;
				v.release = 0.05f;
				ramp(v, v.release, false);
			}
	}
	bool anyOn() const {
		for (int l = 0; l < kLayers; l++)
			for (int r = 0; r < kRows; r++)
				if (voice[l][r].on)
					return true;
		return false;
	}
	void clearLayer(int l) {
		for (int r = 0; r < kRows; r++) {
			voice[l][r].pedal = false;
			noteOff(l, r, 1.f, true);
		}
	}
	/// `key`: the layer's notes of the KEYS view (nullptr: the field's own); a
	/// note that stays and changes glides there, as with a new key.
	void setNotes(int l, uint8_t mask, float attackScale, float releaseScale, const uint8_t* key = nullptr) {
		for (int r = 0; r < kRows; r++) {
			bool want = (mask >> r) & 1;
			const uint8_t k = key && key[r] <= kKeyMax ? key[r] : 0;
			if (want && !voice[l][r].on)
				noteOn(l, r, attackScale, k);
			else if (want)
				voice[l][r].key = k;
			else if (!want && voice[l][r].on)
				noteOff(l, r, releaseScale);
		}
	}

	// --- engines ---------------------------------------------------------------------
	/// The column takes another engine (fading out, switching, fading in).
	void requestKind(int l, int kind, float fadeSeconds = 0.06f) {
		if (kind == layer[l].want)
			return;
		if (!mayTake(l, kind)) {
			knob[pB(l, B_ENGINE)] = static_cast<float>(layer[l].want);
			return;
		}
		layer[l].want = kind;
		layer[l].switchSeconds = fadeSeconds < 0.02f ? 0.02f : fadeSeconds;
		layer[l].switchWait = 0.f;
	}
	/// (lot 30) A morph of `seconds` where several columns take another engine: in turn. They all went out
	/// together over its first half and came back over the second: a GEN over a BRUME that played left a hole
	/// of 5 dB (one in ten: 14, at most 17) four seconds in. Now a column nobody hears changes at once; of the
	/// others the quieter ones first, the louder ones once those are back. `turns`: the columns that change.
	void inTurn(uint8_t turns, float seconds) {
		int heard[kLayers], n = 0;
		bool others = false;  // something else holds the bed: a column that stays, one that comes in
		for (int l = 0; l < kLayers; l++) {
			LayerState& L = layer[l];
			const bool sounds = L.meter > 0.02f && L.gain * L.mute > 1e-3f;
			if (!((turns >> l) & 1)) {
				others = others || (sounds && notesOf(l));
				continue;
			}
			if (sounds) {
				int i = n++;
				for (; i > 0 && layer[heard[i - 1]].meter > L.meter; i--)
					heard[i] = heard[i - 1];
				heard[i] = l;
				continue;
			}
			others = others || notesOf(l);
			L.switchSeconds = 0.02f;
		}
		for (int i = 0; i < n; i++) {
			LayerState& L = layer[heard[i]];
			L.switchSeconds = clampR(0.15f * seconds, 0.06f, 2.f);
			// The grains and the tape are one for all: let go in the first turn, taken in the second.
			if (!singleton(L.kind) && (singleton(L.want) || i >= (others ? n / 2 : (n + 1) / 2)))
				L.switchWait = std::fmin(0.4f * seconds, 6.f);
		}
		for (int l = 0; l < kLayers; l++)
			if (((turns >> l) & 1) && layer[l].switchSeconds <= 0.02f && singleton(layer[l].want))
				for (int o = 0; o < kLayers; o++)
					if (o != l && layer[o].kind == layer[l].want)
						layer[l].switchWait = std::fmin(0.4f * seconds, 6.f);
	}
	void resetKind(int l, int kind) {
		switch (kind) {
			case K_MANGROVE: mangrove[l].reset(); break;
			case K_EASEL: easel[l].reset(); break;
			case K_SOLINA: solina[l].reset(); break;
			case K_PS3100: ps3100[l].reset(); break;
			case K_SMR: smr[l].reset(); break;
			case K_PLONK: plonk[l].reset(); break;
			case K_SISTERS: sisters[l].reset(); break;
			case K_TAURUS: taurus[l].reset(); break;  // (ultime)
			case K_FM: fm[l].reset(); break;
			case K_WAVE: wave[l].reset(); break;
			case K_NATURE: natureL[l].reset(); break;  // (SONS4)
			case K_ADDITIVE: additiveL[l].reset(); break;
			case K_VOX: voxL[l].reset(); break;  // (reana3)
			case K_SUBHARM: subharmL[l].reset(); break;  // (v2 FRICHE)
			case K_FEEDBACK: feedbackL[l].reset(); break;
			case K_METAL: metalL[l].reset(); break;
			case K_SHEPARD: shepardL[l].reset(); break;
			case K_RUMBLE: rumbleL[l].reset(); break;
			case K_HUM: humL[l].reset(); break;
			case K_LYRA: lyraL[l].reset(); break;
			case K_SPECTRAL: spectralL[l].reset(); break;
			case K_STORM: natureL[l].reset(); break;
			case K_TANPURA: tanpuraL[l].reset(); break;  // (lot 0312)
			case K_CHAOS: chaosL[l].reset(); break;
			case K_XPANDER: xpanderL[l].reset(); break;  // (lot 0312 rares)
			case K_BINAURAL: binauralL[l].reset(); break;  // (lot 0312)
			case K_BASCHET: baschetL[l].reset(); break;  // (lot 2412)
			case K_SCANNED: scannedL[l].reset(); break;  // (lot 2412)
			case K_ANS: ansL[l].reset(); break;  // (lot 2412)
			case K_DRONECMD: dronecmdL[l].reset(); break;  // (lot 2412)
			case K_RESONA: resonaL[l].reset(); break;  // (lot 2412 moteurs 2)
			case K_FOURSES: foursesL[l].reset(); break;  // (lot 2512, circuits)
			case K_WEIRD: weirdL[l].reset(); break;
			case K_SYNTHI: synthiL[l].reset(); break;  // (LOT0312)
			default: break;  // the grains and the tape keep what they hold
		}
	}
	static constexpr float kCrest = 2.45f;  // (v6) V: SUBHARM's and STORM's crests rounded under it
	void runKind(int l, const LayerIn& in, float& a, float& b) {
		switch (layer[l].kind) {
			case K_MANGROVE: mangrove[l].process(in, a, b); break;
			case K_EASEL: easel[l].process(in, a, b); break;
			case K_SOLINA: solina[l].process(in, a, b); break;
			case K_PS3100: ps3100[l].process(in, a, b); break;
			case K_SMR: smr[l].process(in, a, b); break;
			case K_GRAINS: grains.process(in, a, b); break;
			case K_PLONK: plonk[l].process(in, a, b); break;
			case K_SISTERS: sisters[l].process(in, a, b); break;
			case K_TAURUS: taurus[l].process(in, a, b); break;  // (ultime)
			case K_FM: fm[l].process(in, a, b); break;
			case K_WAVE: wave[l].process(in, a, b); break;
			case K_MIMEO: mimeo.process(in, a, b); break;
			case K_NATURE:  // (SONS4)
				natureL[l].crest = 0.f;
				natureL[l].process(in, a, b);
				break;
			case K_ADDITIVE: additiveL[l].process(in, a, b); break;
			case K_VOX: voxL[l].process(in, a, b); break;  // (reana3)
			case K_SUBHARM:  // (v2 FRICHE)
				subharmL[l].process(in, a, b);
				// (v6) +6 dB inside (it sat 6 dB under the other engines): its crests
				// rounded under 2.45 V (Undrtow reached 4.8 V), as the others stay.
				a = kCrest * indus::soft(a * (1.f / kCrest));
				b = kCrest * indus::soft(b * (1.f / kCrest));
				break;
			case K_FEEDBACK: feedbackL[l].process(in, a, b); break;
			case K_METAL: metalL[l].process(in, a, b); break;
			case K_SHEPARD: shepardL[l].process(in, a, b); break;
			case K_RUMBLE: rumbleL[l].process(in, a, b); break;
			case K_HUM: humL[l].process(in, a, b); break;
			case K_LYRA: lyraL[l].process(in, a, b); break;
			case K_SPECTRAL: spectralL[l].process(in, a, b); break;
			case K_STORM: {  // NATURE's engine; its storm scene in the dark (tone low) brought up to the others
				natureL[l].stormGain = 4.4f;  // (v6: x2, it sat 6 dB under the other engines)
				natureL[l].crest = kCrest;    // (v6) its crests rounded, as SUBHARM's
				natureL[l].process(in, a, b);
				break;
			}
			case K_TANPURA: tanpuraL[l].process(in, a, b); break;  // (lot 0312)
			case K_CHAOS: chaosL[l].process(in, a, b); break;
			case K_XPANDER: xpanderL[l].process(in, a, b); break;  // (lot 0312 rares)
			case K_BINAURAL: binauralL[l].process(in, a, b); break;  // (lot 0312)
			case K_BASCHET: baschetL[l].process(in, a, b); break;  // (lot 2412)
			case K_SCANNED: scannedL[l].process(in, a, b); break;  // (lot 2412)
			case K_ANS: ansL[l].process(in, a, b); break;  // (lot 2412)
			case K_DRONECMD: dronecmdL[l].process(in, a, b); break;  // (lot 2412)
			case K_RESONA: resonaL[l].process(in, a, b); break;  // (lot 2412 moteurs 2)
			case K_FOURSES: foursesL[l].process(in, a, b); break;  // (lot 2512, circuits)
			case K_WEIRD: weirdL[l].process(in, a, b); break;
			case K_SYNTHI: synthiL[l].process(in, a, b); break;  // (LOT0312)
			default: tape.process(in, a, b); break;
		}
	}

	// --- the atmospheres -------------------------------------------------------------
	void snapshot(Atmos& a) const {
		for (int i = 0; i < kParamCount; i++)
			a.param[i] = knob[i];
		for (int l = 0; l < kLayers; l++) {
			a.notes[l] = notesOf(l);
			for (int r = 0; r < kRows; r++)
				a.key[l][r] = voice[l][r].on ? voice[l][r].key : 0;
			a.param[pB(l, B_ENGINE)] = static_cast<float>(layer[l].want);
			std::memcpy(a.native[l], native[l][layer[l].want], sizeof(a.native[l]));
		}
		a.ins = ins.s;
		for (int l = 0; l < kLayers; l++)
			a.layerIns[l] = layerIns[l].s;
		a.pulse = pulse;  // (v2 FRICHE)
		a.filt = filt;  // (lot2012 filtres)
		a.degree = static_cast<int8_t>(degree);  // (lot 0812C, C7)
		a.used = true;
	}
	/// (2026-11-03) What plays into `a` (its name and `used` as they are),
	/// where a morph on its way is going: the controls it moves at their
	/// target (those the hand took during it: as the hand left them), its
	/// inserts and doses as they will be. AUTO STORE and MUTATE's anchor take it.
	void nowInto(Atmos& a) const {
		bool used = a.used;
		snapshot(a);
		a.used = used;
		const Morph& m = morph;
		if (!m.active)
			return;
		for (int i = 0; i < kParamCount; i++)
			if (param(i).atmos && !m.held[i])
				a.param[i] = m.to[i];
		for (int l = 0; l < kLayers; l++)
			if (m.sameKind[l] && !m.held[pB(l, B_ENGINE)])
				for (int i = 0; i < kNativeMax; i++)
					if (!m.nHeld[l][i])  // (v10) as the hand left them
						a.native[l][i] = m.nTo[l][i];
		if (m.insPending)
			a.ins = insComing(0);
		if (m.layerInsPending)
			for (int l = 0; l < kLayers; l++)
				a.layerIns[l] = insComing(1 + l);
		if (m.pulsePending)  // (v2 FRICHE)
			a.pulse = pulseComing();
		if (m.filtPending)  // (lot2012 filtres)
			a.filt = filtComing();
		if (doseGlides(0))
			a.ins.mix = m.doseTo[0];
		for (int l = 0; l < kLayers; l++)
			if (doseGlides(1 + l))
				a.layerIns[l].mix = m.doseTo[1 + l];
	}

	// --- the locks of the voyage (2026-11-03) --------------------------------------------
	/// Can a step of the voyage lock `ref`? A control an atmosphere holds (not
	/// the engine of a layer: a step does not swap engines), a native control of
	/// an engine, an insert's dose. Not the player's (MORPH, the breath, Absorb,
	/// the master, the voyage itself, the jacks' amounts).
	static bool lockable(int ref) {
		if (ref >= kRefDose && isLayerShape(ref - kRefDose))
			return true;
		if (ref >= 0 && ref < kParamCount)
			return param(ref).atmos && !isEngineParam(ref);
		if (ref >= kRefDose && ref <= kRefDose + kLayers)
			return true;
		if (ref >= kRefDose + kSurfFiltModel0 && ref < kRefDose + kSurfFiltEnv0 + kLayers)  // (lot2012 filtres; restes3: + XFM; corrfiltres: + ENV)
			return true;
		int e = 0, fx = 0, k = 0;
		if (insLockParts(ref, e, fx, k))  // (r2, D9)
			return true;
		int l = 0, kd = 0, i = 0;
		if (nativeRefParts(ref, l, kd, i))  // (ultime) the two spaces of the refs
			return i < nativeTable(kd).count;
		return false;
	}
	/// (r2, D9) A lock of an insert's setting: insert `e`, effect `fx`, setting `k`.
	static bool insLockParts(int ref, int& e, int& fx, int& k) {
		if (ref < kRefInsLock || ref >= kRefInsLock + (1 + kLayers) * kRefInsStride)
			return false;
		e = (ref - kRefInsLock) / kRefInsStride;
		return core::insertModAt((ref - kRefInsLock) % kRefInsStride, fx, k);
	}
	/// Where `ref` lives in atmosphere `a` (a native control: only while the
	/// layer holds that engine there), nullptr = nowhere.
	static float* atmosRef(Atmos& a, int ref) {
		if (ref >= kRefDose && isLayerShape(ref - kRefDose))
			return &a.filt.shape[shapeLayer(ref - kRefDose)].v[shapeIndex(ref - kRefDose)];
		if (ref >= 0 && ref < kParamCount)
			return &a.param[ref];
		if (ref == kRefDose)
			return &a.ins.mix;
		if (ref > kRefDose && ref <= kRefDose + kLayers)
			return &a.layerIns[ref - kRefDose - 1].mix;
		if (ref >= kRefDose + kSurfFiltModel0 && ref < kRefDose + kSurfFiltReso0)  // (lot2012 filtres) a layer's own filter
			return &a.filt.model[ref - kRefDose - kSurfFiltModel0];
		if (ref >= kRefDose + kSurfFiltReso0 && ref < kRefDose + kSurfFiltReso0 + kLayers)
			return &a.filt.reso[ref - kRefDose - kSurfFiltReso0];
		if (ref >= kRefDose + kSurfFiltXfm0 && ref < kRefDose + kSurfFiltXfm0 + kLayers)  // (lot2012 restes3)
			return &a.filt.xfm[ref - kRefDose - kSurfFiltXfm0];
		if (ref >= kRefDose + kSurfFiltEnv0 && ref < kRefDose + kSurfFiltEnv0 + kLayers)  // (corrfiltres)
			return &a.filt.env[ref - kRefDose - kSurfFiltEnv0];
		int e = 0, fx = 0, k = 0;
		if (insLockParts(ref, e, fx, k)) {  // (r2, D9) only where that insert holds that effect
			core::InsertState& s = e == 0 ? a.ins : a.layerIns[e - 1];
			return s.fx == fx ? &s.p[fx][k] : nullptr;
		}
		int l = 0, kd = 0, i = 0;
		if (nativeRefParts(ref, l, kd, i)) {  // (ultime) the two spaces of the refs
			if (i >= nativeTable(kd).count || std::lround(a.param[pB(l, B_ENGINE)]) != kd)
				return nullptr;
			return &a.native[l][i];
		}
		return nullptr;
	}
	/// The lock of `ref` on step `s` (its index), -1 = none.
	int lockOf(int s, int ref) const {
		if (s < 0 || s >= kVoyageSteps || ref < 0)
			return -1;
		for (int k = 0; k < kVoyLocks; k++)
			if (voyLock[s][k].ref == ref)
				return k;
		return -1;
	}
	int locksOn(int s) const {
		int n = 0;
		for (int k = 0; s >= 0 && s < kVoyageSteps && k < kVoyLocks; k++)
			n += voyLock[s][k].ref >= 0;
		return n;
	}
	/// Lock `ref` on step `s` to `v`. False: not lockable, or the step is full.
	bool setLock(int s, int ref, float v) {
		if (s < 0 || s >= kVoyageSteps || !lockable(ref) || !std::isfinite(v))
			return false;
		int k = lockOf(s, ref);
		for (int j = 0; k < 0 && j < kVoyLocks; j++)
			if (voyLock[s][j].ref < 0)
				k = j;
		if (k < 0)
			return false;
		voyLock[s][k] = VoyLock();
		voyLock[s][k].ref = ref;
		voyLock[s][k].v = isLayerShape(ref - kRefDose) ? core::shape::clampCtl(shapeIndex(ref - kRefDose), v) : v;
		return true;
	}
	bool clearLock(int s, int ref) {
		int k = lockOf(s, ref);
		if (k < 0)
			return false;
		voyLock[s][k] = VoyLock();
		return true;
	}
	void clearLocks(int s) {
		for (int k = 0; s >= 0 && s < kVoyageSteps && k < kVoyLocks; k++)
			voyLock[s][k] = VoyLock();
	}
	/// Step `s`'s locks over atmosphere `t` (a native control only where the
	/// layer holds that engine).
	void applyLocks(Atmos& t, int s) const {
		for (int k = 0; s >= 0 && s < kVoyageSteps && k < kVoyLocks; k++)
			if (float* p = voyLock[s][k].ref >= 0 ? atmosRef(t, voyLock[s][k].ref) : nullptr)
				*p = voyLock[s][k].play(*p);
	}
	/// The doses step `s` locks (bit 0 the insert's, 1 + l layer l's).
	int doseMaskOf(int s) const {
		int m = 0;
		for (int k = 0; s >= 0 && s < kVoyageSteps && k < kVoyLocks; k++) {
			int r = voyLock[s][k].ref;
			if (r >= kRefDose && r <= kRefDose + kLayers)
				m |= 1 << (r - kRefDose);
		}
		return m;
	}
	/// AUTO STORE: what plays, into the atmosphere that plays (the one being
	/// left), as a store does (its name kept), with no entry of Undo of its own
	/// (the recall's covers both). The controls the voyage's step `step` locks
	/// keep the atmosphere's own values: the lock is the step's, not the
	/// atmosphere's. Off, or no atmosphere playing: nothing.
	void keepLeaving(int step) {
		core::tempLeave();  // (corrjeu) TEMP
		if (xfActive())
			rackXfadeEnd(core::XF_DROP);  // another comes with the crossfader between the two
		// (2026-11-05) wave 4: the rack crossfader took the atmosphere that
		// comes: the one left keeps what it played before the hand slid it.
		bool xfKept = xfTaken && xfTakenFrom == current;
		xfTaken = false;
		if (!autoStore || current < 0 || current >= kScenes || !scene[current].used)
			return;
		Atmos& a = scene[current];
		if (!((handKept >> current) & 1u)) {  // (2026-11-05) the hand's copy, kept once
			hand[current] = a;
			handKept = handKept | (1u << current);
		}
		bool locked = step >= 0 && step < kVoyageSteps && voyageAtmos(step) == current;
		float own[kVoyLocks] = {};
		bool has[kVoyLocks] = {};
		for (int k = 0; locked && k < kVoyLocks; k++)
			if (float* p = voyLock[step][k].ref >= 0 ? atmosRef(a, voyLock[step][k].ref) : nullptr) {
				own[k] = *p;
				has[k] = true;
			}
		nowInto(a);
		if (xfKept) {  // (2026-11-05) wave 4
			char name[sizeof(a.name)];
			std::memcpy(name, a.name, sizeof(name));
			a = xfFrom;
			std::memcpy(a.name, name, sizeof(name));
			a.used = true;
		}
		for (int k = 0; k < kVoyLocks; k++)
			if (has[k])
				if (float* p = atmosRef(a, voyLock[step][k].ref))
					*p = own[k];
	}
	/// Store the state into scene s (a hold of its button).
	void store(int s, const char* name = nullptr) {
		handDrop(s);  // (2026-11-05) a store by hand: the hand's copy is this one
		Atmos& a = scene[s];
		char keep[9];
		std::snprintf(keep, sizeof(keep), "%s", a.used && a.name[0] ? a.name : "");
		snapshot(a);
		if (name)
			std::snprintf(a.name, sizeof(a.name), "%s", name);
		else if (keep[0])
			std::snprintf(a.name, sizeof(a.name), "%s", keep);
		else
			std::snprintf(a.name, sizeof(a.name), "Atmos %d", s + 1);
		current = s;
	}
	/// Go to an atmosphere, gliding over `seconds` (0 = at once). Its insert
	/// comes half way (`withInsert` false: the insert stays, a factory one).
	// (corr melodie, M14) `withLayerInserts`: the layers' inserts come half way even when
	// the machine's insert stays (a GEN of sound: its chorus, its drive).
	void morphTo(const Atmos& a, float seconds, int target, bool withInsert = true, bool withLayerInserts = false) {
		Morph& m = morph;
		m.insTo = a.ins;
		m.insPending = withInsert;
		for (int l = 0; l < kLayers; l++)
			m.layerInsTo[l] = a.layerIns[l];
		m.layerInsPending = withInsert || withLayerInserts;
		m.pulseTo = a.pulse;  // (v2 FRICHE) the pulse comes half way
		degree = a.degree;  // (lot 0812C, C7) its chord: the notes glide there (GLIDE)
		m.pulsePending = true;
		m.filtTo = a.filt;  // (lot2012 filtres) the layers' filters come half way
		m.filtPending = true;
		// The doses a lock of the voyage moves glide (the voyage says which).
		for (int k = 0; k <= kLayers; k++) {
			m.doseGlide[k] = (doseLockMask >> k) & 1;
			m.doseFrom[k] = k == 0 ? ins.s.mix : layerIns[k - 1].s.mix;
			m.doseTo[k] = k == 0 ? a.ins.mix : a.layerIns[k - 1].mix;
		}
		doseLockMask = 0;
		morphFromHere();  // (corrlis)
		fromDue = jacksIn && seconds > 0.f;
		for (int i = 0; i < kParamCount; i++) {
			m.from[i] = knob[i];
			m.to[i] = param(i).atmos ? a.param[i] : knob[i];
			m.held[i] = false;
		}
		std::memset(m.nHeld, 0, sizeof(m.nHeld));
		std::memset(m.there, 0, sizeof(m.there));
		float fade = seconds <= 0.f ? 0.06f : clampR(0.45f * seconds, 0.06f, 6.f);
		float stretch = seconds;
		// The grains and the tape: whoever lets one go does it first.
		int order[kLayers * 2], n = 0;
		uint8_t turns = 0;  // (lot 30)
		for (int pass = 0; pass < 2; pass++)
			for (int l = 0; l < kLayers; l++) {
				int k = static_cast<int>(std::lround(a.param[pB(l, B_ENGINE)]));
				bool takesSingleton = singleton(k) && layer[l].want != k;
				if ((pass == 0) != takesSingleton)
					order[n++] = l;
			}
		for (int i = 0; i < n; i++) {
			int l = order[i];
			int k = static_cast<int>(std::lround(clampR(a.param[pB(l, B_ENGINE)], 0.f, K_COUNT - 1.f)));
			std::memcpy(m.nFrom[l], native[l][layer[l].want], sizeof(m.nFrom[l]));
			std::memcpy(m.nTo[l], a.native[l], sizeof(m.nTo[l]));
			m.sameKind[l] = k == layer[l].want;
			if (!m.sameKind[l]) {
				if (mayTake(l, k)) {
					std::memcpy(native[l][k], a.native[l], sizeof(a.native[l]));
					requestKind(l, k, fade);
					turns = static_cast<uint8_t>(turns | (1u << l));
				}
				else
					m.to[pB(l, B_ENGINE)] = static_cast<float>(layer[l].want);
			}
			// The notes: those of the target come over the morph's first half,
			// those it does not hold go over it.
			float atk = attackSeconds(a.param[pA(l, A_ATTACK)]);
			float rel = releaseSeconds(a.param[pA(l, A_RELEASE)]);
			float aScale = stretch > 0.f && atk < 0.5f * stretch ? 0.5f * stretch / atk : 1.f;
			float rScale = stretch > 0.f && rel < 0.5f * stretch ? 0.5f * stretch / rel : 1.f;
			setNotes(l, a.notes[l], aScale, rScale, a.key[l]);
		}
		if (fin.life && turns && seconds > 0.5f)
			inTurn(turns, seconds);
		m.target = target;
		m.seconds = seconds;
		m.t = 0.f;
		m.active = true;
		if (seconds <= 0.f)
			finishMorph();
	}
	/// (lot 30) Column l has just changed its engine, silent: its settings are there at once. The new engine
	/// came in with those of the old one still gliding (its level, its filter): up to 7 dB too loud for two seconds.
	void settled(int l) {
		morph.there[l] = true;
		for (int c = 0; c < A_COUNT + B_COUNT; c++) {
			const int i = c < A_COUNT ? pA(l, c) : pB(l, c - A_COUNT);
			if (!isEngineParam(i) && !morph.held[i] && param(i).atmos)
				knob[i] = morph.from[i] = morph.to[i];
		}
	}
	void finishMorph() {
		Morph& m = morph;
		for (int i = 0; i < kParamCount; i++)
			if (!m.held[i] && param(i).atmos)
				knob[i] = m.to[i];
		for (int l = 0; l < kLayers; l++)
			if (m.sameKind[l] && !m.held[pB(l, B_ENGINE)])
				for (int i = 0; i < kNativeMax; i++)
					if (!m.nHeld[l][i])  // (v10) what the hand turned stays
						native[l][layer[l].want][i] = m.nTo[l][i];
		m.t = 1.f;
		m.active = false;
		if (!jacksIn) {
			dosesOfHand();
			morphHalf();
		}
		for (int k = 0; k <= kLayers; k++)
			if (m.doseGlide[k]) {
				(k == 0 ? ins.s : layerIns[k - 1].s).mix = m.doseTo[k];
				m.doseGlide[k] = false;
			}
	}
	void stepMorph(float dt) {
		Morph& m = morph;
		if (!m.active)
			return;
		m.t += m.seconds > 0.f ? dt / m.seconds : 1.f;
		if (m.t >= 1.f) {
			finishMorph();
			return;
		}
		float s = m.t * m.t * (3.f - 2.f * m.t);
		if (!jacksIn) {
			dosesOfHand();
			if (m.t >= 0.5f)
				morphHalf();
		}
		for (int k = 0; k <= kLayers; k++)
			if (m.doseGlide[k])
				(k == 0 ? ins.s : layerIns[k - 1].s).mix = m.doseLast[k] = m.doseFrom[k] + (m.doseTo[k] - m.doseFrom[k]) * s;
		for (int i = 0; i < kParamCount; i++) {
			const ParamDef& d = param(i);
			if (m.held[i] || !d.atmos || isEngineParam(i))
				continue;
			knob[i] = d.stepped ? (m.t >= 0.5f ? m.to[i] : m.from[i]) : m.from[i] + (m.to[i] - m.from[i]) * s;
		}
		for (int l = 0; l < kLayers; l++) {
			// (v10) an engine the hand chose during the morph stays chosen, and the
			// morph leaves the natives of that layer to the hand
			if (m.held[pB(l, B_ENGINE)])
				continue;
			knob[pB(l, B_ENGINE)] = m.to[pB(l, B_ENGINE)];
			if (!m.sameKind[l])
				continue;
			const NativeTable& t = nativeTable(layer[l].want);
			float* n = native[l][layer[l].want];
			for (int i = 0; i < t.count; i++) {
				if (m.nHeld[l][i])  // (v10) turned by the hand during the morph
					continue;
				bool stepped = t.defs[i].kind == core::DEV_SWITCH || t.defs[i].kind == core::DEV_NUMBER;
				n[i] = stepped ? (m.t >= 0.5f ? m.nTo[l][i] : m.nFrom[l][i]) : m.nFrom[l][i] + (m.nTo[l][i] - m.nFrom[l][i]) * s;
			}
		}
	}
	/// (corr3) How many notes an engine adds up (Nature, Storm, Mimeo: the loudest one alone).
	static int notesAdded(int kind) {
		return kind == K_NATURE || kind == K_STORM || kind == K_MIMEO ? 1 : (kind >= 0 && kind < K_COUNT ? kKindVoices[kind] : kRows);
	}
	/// (corr3) A sound or a blank given to layer l by the hand during a morph: all its natives stay.
	void handMovedSound(int l) {
		for (int n = 0; n < kNativeMax; n++)
			handMovedNative(l, n);
	}
	/// The hand moved a control during a morph: it keeps it.
	void handMoved(int id) {
		if (morph.active && id >= 0 && id < kParamCount)
			morph.held[id] = true;
	}
	/// (v10) The hand turned native control n of layer l during a morph: it keeps it.
	void handMovedNative(int l, int n) {
		if (morph.active && l >= 0 && l < kLayers && n >= 0 && n < kNativeMax)
			morph.nHeld[l][n] = true;
	}
	float morphProgress() const { return morph.active ? morph.t : 1.f; }
	void goScene(int s, float seconds) {
		if (s < 0 || s >= kScenes || !scene[s].used)
			return;
		keepLeaving(voyageStep);  // AUTO STORE: the atmosphere left keeps what it played
		current = s;
		sceneSerial++;
		morphTo(scene[s], seconds, s);
	}

	// --- (2026-11-05) wave 4: the rack crossfader (core/RackXfade.hpp) ----------------
	// Session, Shift + the strip: the hand slides BRUME from what it played
	// when the hand came (xfFrom) to the atmosphere of rack scene B, as the
	// morph of an atmosphere does, the hand being the time: every control an
	// atmosphere holds glides (the layers' levels, tones, sends, the space, the
	// breath...; the switches at half way), and the engines' own controls of a
	// layer that keeps its engine. At half way: a layer's other engine (its
	// usual 60 ms swap), the notes that sound (they swell in and fade out over
	// their own attack and release), the inserts. The voyage's morphs wait
	// while the hand holds the controls.
	Atmos xfFrom;          // what played when the hand came
	int xfPattern = -1;    // the atmosphere it goes to, -1 = not crossfading
	float xfX = 0.f;
	bool xfHalf = false;   // the notes, engines, inserts on B's side
	bool xfTaken = false;  // TAKE, DROP: the atmosphere left keeps xfFrom (AUTO STORE)
	int xfTakenFrom = -1;
	bool xfActive() const { return xfPattern >= 0; }
	static float xfMix(float a, float b, float t) { return t <= 0.f ? a : (t >= 1.f ? b : a + (b - a) * t); }
	/// Audio thread: the hand at `x` between what played (0) and atmosphere
	/// `p` (1).
	void rackXfade(int p, float x) {
		if (p < 0 || p >= kScenes || !scene[p].used) {
			if (xfActive())
				rackXfade(xfPattern, 0.f);  // B asks nothing of BRUME: back where it was
			return;
		}
		morph.active = false;  // the hand has the controls (a morph on its way stops where it is)
		if (!xfActive()) {
			snapshot(xfFrom);
			xfHalf = false;
		}
		xfPattern = p;
		x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		xfX = x;
		const Atmos& A = xfFrom;
		const Atmos& B = scene[p];
		bool half = x >= 0.5f;
		const Atmos& side = half ? B : A;
		for (int i = 0; i < kParamCount; i++) {
			const ParamDef& d = param(i);
			if (!d.atmos || isEngineParam(i))
				continue;
			knob[i] = d.stepped ? side.param[i] : xfMix(A.param[i], B.param[i], x);
		}
		for (int l = 0; l < kLayers; l++) {
			int ka = static_cast<int>(std::lround(clampR(A.param[pB(l, B_ENGINE)], 0.f, K_COUNT - 1.f)));
			int kb = static_cast<int>(std::lround(clampR(B.param[pB(l, B_ENGINE)], 0.f, K_COUNT - 1.f)));
			if (ka == kb) {
				if (layer[l].want == ka) {
					const NativeTable& t = nativeTable(ka);
					float* n = native[l][ka];
					for (int i = 0; i < t.count; i++) {
						bool st = t.defs[i].kind == core::DEV_SWITCH || t.defs[i].kind == core::DEV_NUMBER;
						n[i] = st ? side.native[l][i] : xfMix(A.native[l][i], B.native[l][i], x);
					}
				}
			}
			else {
				int k = half ? kb : ka;
				if (layer[l].want != k && mayTake(l, k)) {
					std::memcpy(native[l][k], side.native[l], sizeof(side.native[l]));
					requestKind(l, k);
				}
			}
			knob[pB(l, B_ENGINE)] = static_cast<float>(layer[l].want);
		}
		if (half != xfHalf) {
			xfHalf = half;
			for (int l = 0; l < kLayers; l++) {
				setNotes(l, side.notes[l], 1.f, 1.f, side.key[l]);
				layerIns[l].s = side.layerIns[l];  // a change of effect fades over 5 ms
			}
			ins.s = side.ins;
			pulse = side.pulse;  // (v2 FRICHE)
			filt = side.filt;  // (lot2012 filtres)
		}
	}
	/// Audio thread: it ends, core::XF_TAKE (the atmosphere comes, as a tap:
	/// its sound stays, the one left will keep xfFrom), XF_BACK (what played
	/// back) or XF_DROP (as it is).
	void rackXfadeEnd(int how) {
		if (!xfActive())
			return;
		if (how == core::XF_BACK)
			rackXfade(xfPattern, 0.f);
		else if (how == core::XF_TAKE) {
			rackXfade(xfPattern, 1.f);
			xfTaken = current != xfPattern;  // already there: nothing to keep
			xfTakenFrom = current;
		}
		else {  // DROP: what is heard stays, the one left keeps what played before the slide
			xfTaken = current != xfPattern;
			xfTakenFrom = current;
		}
		xfPattern = -1;
	}

	// --- the voyage ------------------------------------------------------------------
	int voyageAtmos(int step) const { return static_cast<int>(std::lround(knob[kVoyageStep + step])) - 1; }
	int nextVoyageStep(int from) const {
		for (int k = 1; k <= kVoyageSteps; k++) {
			int s = (from + k) % kVoyageSteps;
			int a = voyageAtmos(s);
			if (a >= 0 && scene[a].used)
				return s;
		}
		return -1;
	}
	/// The voyage reaches `step`: its atmosphere with the step's locks over it
	/// (2026-11-03), gliding over MORPH as before; the doses it locks (or the
	/// step before locked) glide too. AUTO STORE: the atmosphere left keeps
	/// what it played, the step before's locks excepted.
	void voyageGo(int step) {
		int prev = voyageStep;
		voyageStep = step;
		if (step < 0)
			return;
		voyageLength = voyageLeft = voyageBars(knob[kVoyageDur + step]) * 240.f / std::fmax(ctx.bpm, 20.f);
		int a = voyageAtmos(step);
		if (a < 0 || a >= kScenes || !scene[a].used)
			return;
		keepLeaving(prev);
		voyTarget = scene[a];
		applyLocks(voyTarget, step);
		doseLockMask = doseMaskOf(step) | doseMaskOf(prev);
		current = a;
		sceneSerial++;
		morphTo(voyTarget, morphSeconds(), a);
	}
	void stepVoyage(float dt) {
		bool on = knob[kVoyageOn] > 0.5f;
		if (on && !voyageWas)
			voyageGo(nextVoyageStep(kVoyageSteps - 1));
		if (!on)
			voyageStep = -1;
		voyageWas = on;
		if (!on || voyageStep < 0)
			return;
		voyageLeft -= dt;
		if (voyageLeft <= 0.f)
			voyageGo(nextVoyageStep(voyageStep));
	}

	// --- rack transitions ---------------------------------------------------------------
	/// A rack transition in progress. kind: 0 = none, 1 = BUILD, 2 = CUT,
	/// 3 = BREAKDOWN, 4 = FADE; progress 0 -> 1 over the waiting bars, once per
	/// Core tick; at the landing downbeat progress = 1, then kind = 0.
	/// BRUME's part:
	///   BUILD      the breath swells (the energy climbs with the square of
	///              the progress), the movement deepens, the sends and the
	///              shimmer open, and over the last eighth every note swells
	///              as if pressed;
	///   CUT        the layers thin a little, then on the last 6 % (the last
	///              beat of four bars) the dry layers drop out in 30 ms: only
	///              the space breathes until the downbeat;
	///   BREAKDOWN  everything opens and thins: the tone opens, the deep
	///              layers (a root under C3) fade towards a third, the sends,
	///              the shimmer and the movement grow;
	///   FADE       nothing of its own: the morph of the new scene is the
	///              transition.
	/// With kind 0 every offset is exactly zero and the duck exactly one.
	/// (2026-11-17, fix) `spanTicks` > 0: its length from Core's plan (the pace
	/// known from the first tick, as ORAGE).
	void transition(int kind, float progress, int spanTicks = 0) {
		float p = clamp01(progress);
		if (kind != transKind)
			transStep = spanTicks > 0 ? 1.f / static_cast<float>(spanTicks) : 0.f;
		else if (p > transProgress)
			transStep = p - transProgress;
		transKind = kind;
		transProgress = p;
		tEnergyT = tSendT = tShimmerT = tToneT = tMoveT = tThinT = tSwellT = 0.f;
		duckT = 1.f;
		switch (kind) {
			case TR_BUILD:
				tEnergyT = 0.45f * p * p;
				tMoveT = 0.8f * p;
				tSendT = 0.6f * p;
				tShimmerT = 0.3f * p;
				tToneT = 0.15f * p;
				tSwellT = p > 0.875f ? (p - 0.875f) / 0.125f : 0.f;
				break;
			case TR_CUT:
				tEnergyT = -0.1f * p;
				// The last beat before the landing (24 ticks, whatever the length),
				// from the pace of the progress.
				duckT = transStep > 0.f && p < 1.f && (1.f - p) / transStep <= core::kPPQN + 0.5f ? 0.f : 1.f;
				break;
			case TR_BREAKDOWN:
				tToneT = 0.4f * p;
				tThinT = 0.7f * p;
				tSendT = 0.8f * p;
				tShimmerT = 0.4f * p;
				tMoveT = 0.5f * p;
				break;
			default:
				break;
		}
	}
	/// The rack's energy from Session: added to the strip's, clamped.
	void rackEnergy(float offset) { rackOffset = clampR(offset, -1.f, 1.f); }

	// --- the control block ----------------------------------------------------------------
	void control() {
		float dt = kBlock / sr;
		// Morph, voyage (silent: the voyage waits).
		if (!resting)
			stepVoyage(dt);
		stepMorph(dt);
		// (2026-11-17, fix) The offsets of a transition glide to what it asks
		// (exactly 0 once there: kind 0 leaves no trace).
		{
			// (2026-11-18, fix2) After the landing (kind 0) they go back over
			// kTransRelease: in 60 ms the BUILD's energy, sends and shimmer
			// still clicked twice, 0.3 and 0.7 s after the downbeat (0.84 V).
			float gk = 1.f - std::exp(-dt / (transKind == 0 ? kTransRelease : kTransGlide));
			auto glideTo = [gk](float& v, float t) {
				v += (t - v) * gk;
				if (std::fabs(t - v) < 1e-4f)
					v = t;
			};
			glideTo(tEnergy, tEnergyT);
			glideTo(tSend, tSendT);
			glideTo(tShimmer, tShimmerT);
			glideTo(tTone, tToneT);
			glideTo(tMove, tMoveT);
			glideTo(tThin, tThinT);
			glideTo(tSwell, tSwellT);
		}
		// The breath. (2026-11-17, fix) RACK NRG SOFT: the rack's ENERGY over a quarter of the breath.
		float want = clamp01(knob[pG(G_BREATH)] + rackNrgDepth(core::reachMode(fin.rackNrg, 0, kRackNrgSoft)) * rackOffset);  // (lot 0812B) the rack's ALL: OFF = SOFT  // (FINAL) RACK NRG OFF: the rack's ENERGY leaves BRUME
		breath += (want - breath) * (1.f - std::exp(-dt / 1.2f));
		// (FINAL) FILL: up in half a second, down in a second and a half.
		fillS += ((fillOn ? 1.f : 0.f) - fillS) * (1.f - std::exp(-dt / (fillOn ? 0.5f : 1.5f)));
		if (!fillOn && fillS < 1e-4f)
			fillS = 0.f;
		float e = energy();
		fricheFx.swing = ctx.swing;  // (lot2012 rosee4) the gates swing with Core

		fricheFx.swing8 = ctx.swing8;
		if (pulse.on || pulseW > 0.f)  // (v2 FRICHE) the gates, the dirt; the strip is MENACE
			fricheFx.control(pulseHeard(), e, kC4Hz * std::exp2(static_cast<float>(ctx.root - 24) / 12.f));
		float gainB = 0.3f + 1.4f * e, toneB = (e - 0.5f) * 0.5f + tTone + 0.2f * fillS;
		float moveB = (0.4f + 1.2f * e) * (1.f + tMove + 0.6f * fillS), spaceB = (0.5f + e) * (1.f + tSend + 0.5f * fillS);
		// The key: a change of root or mood glides.
		bool keyMoved = ctx.root != lastRoot || ctx.scale != lastScale;
		lastRoot = ctx.root;
		lastScale = ctx.scale;
		float glide = glideSeconds(knob[pG(G_GLIDE)]);
		float gk = glide > 0.f ? 1.f - std::exp(-dt * 4.f / glide) : 1.f;
		(void) keyMoved;
		// The modulation of each layer.
		float mod[kLayers][T_COUNT] = {};
		for (int m = 0; m < kMods; m++) {
			float v = move.out(m, knob);
			modCv[m] = 5.f * v;
			int targets = static_cast<int>(std::lround(knob[pM(m, M_TARGETS)]));
			int at = static_cast<int>(std::lround(knob[pM(m, M_LAYER)]));
			for (int l = 0; l < kLayers; l++) {
				if (at != 8 && at != l)
					continue;
				float d = v * knob[pA(l, A_MOVE)] * moveB;
				for (int t = 0; t < T_COUNT; t++)
					if ((targets >> t) & 1)
						mod[l][t] += d;
			}
		}
		int pressTo = extInt(X_PRESSTO);
		for (int l = 0; l < kLayers; l++) {
			LayerState& L = layer[l];
			// Engines asked for by a hand, the browser, an atmosphere.
			int k = kindParam(l);
			if (k != L.want)
				requestKind(l, k, morph.active ? clampR(0.45f * morph.seconds, 0.06f, 6.f) : 0.06f);
			shapeSet(l);  // (29/12)
			float* mm = mod[l];
			L.modShown = mm[T_LEVEL] + mm[T_TONE] + mm[T_TIMBRE] + mm[T_POSITION];
			float level = knob[pA(l, A_LEVEL)];
			float g = level * level * gainB * (1.f + 0.6f * mm[T_LEVEL]);
			// (lot 0812B) The level of the starting point the hand called (Sounds.hpp).
			if (float sdb = native[l][L.kind][kSoundLevelSlot])
				g *= fastd::powF(10.f, sdb / 20.f);
			// (2026-11-17, fix) Past three notes held, a layer no longer adds up
			// note by note (1 / sqrt: eight notes of the PS-3100 alone reached the
			// limiter's ceiling, 64 pads crushed it by 24 dB).
			{
				int n = 0;
				for (int r = 0; r < kRows; r++)
					n += voice[l][r].on ? 1 : 0;
				if (fin.kindNotes && n > notesAdded(L.kind))
					n = notesAdded(L.kind);
				if (n > kNotesFree)
					g *= std::sqrt(static_cast<float>(kNotesFree) / static_cast<float>(n));
			}
			if (tThin > 0.f && rootSemis(ctx.root, l, octaveOf(l)) < -12.f)
				g *= 1.f - tThin;
			L.gainT = g < 0.f ? 0.f : g;
			L.panT = clampR(knob[pA(l, A_PAN)] + 0.8f * mm[T_PAN], -1.f, 1.f);
			// (2026-11-17, fix) SEND climbs past half its travel (spaceLaw), up to
			// twice the send of before: 0 -> 100 % moved the sound by 2.9 dB.
			L.sendT = clampR(spaceLaw(knob[pA(l, A_SEND)], 0.5f, 2.f) * spaceB + 0.4f * mm[T_SEND], 0.f, 2.f);
			const int model = core::ownFilterPlus(core::ownFilterModel(filt.model[l]));
			float tone = clamp01(knob[pA(l, A_TONE)] + toneB + 0.35f * mm[T_TONE]);
			// Weight force by the sounding voices of this layer.
			if (fin.life) {
				float sum = 0.f, all = 0.f;
				for (int r = 0; r < kRows; r++) {
					const float w = voice[l][r].env * voice[l][r].velGain;
					sum += w * voice[l][r].force;
					all += w;
				}
				if (all > 1e-3f)
					L.force = sum / all;
				// On PPG, keep the first formant close to the note. Sweeping
				// SCREAM's resonant peak with velocity can reverse the dynamics.
				float depth = kForceTone;
				if (L.kind == K_WAVE && model == housefx::P_FORMANT)
					depth = 0.05f;
				if (L.kind == K_WAVE && model == housefx::P_SCREAM)
					depth = 0.f;
				tone = clamp01(tone + depth * L.force);
			}
			L.cutoffT = tone;
			L.timbre = clamp01(knob[pA(l, A_TIMBRE)] + 0.35f * mm[T_TIMBRE]);
			// The pressure where MOD sends it (SWELL is the notes' own, below).
			if (pressTo == PRESS_TONE)
				L.cutoffT = clamp01(L.cutoffT + 0.45f * L.press);
			else if (pressTo == PRESS_TIMBRE)
				L.timbre = clamp01(L.timbre + 0.45f * L.press);
			else if (pressTo == PRESS_SEND)
				L.sendT = clamp01(L.sendT + 0.6f * L.press);
			L.position = clamp01(knob[pB(l, B_POSITION)] + 0.4f * mm[T_POSITION]);
			L.pitchCents = 25.f * mm[T_PITCH];
			L.rootHz = rootHz(l);
			// The notes: their pitch (gliding to a new key; a note from outside
			// follows its own at once), their swell.
			float press = 0.f;
			for (int r = 0; r < kRows; r++) {
				Voice& v = voice[l][r];
				if (!v.on && v.env <= 0.f)
					continue;
				v.target = targetHz(l, r);
				if (v.hz <= 0.f || v.ext)
					v.hz = v.target;
				else if (v.hz != v.target)
					v.hz *= fastd::powF(v.target / v.hz, gk);
				float sw = std::fmax(pressTo == PRESS_SWELL ? v.press : 0.f, tSwell);
				v.swell += (sw - v.swell) * (1.f - std::exp(-dt / (sw > v.swell ? 0.6f : 4.f)));
				float ps = pressTo == PRESS_SWELL || pressTo == PRESS_OFF ? 0.f : v.press;
				v.pswell += (ps - v.pswell) * (1.f - std::exp(-dt / (ps > v.pswell ? 0.3f : 2.f)));
				press = std::fmax(press, v.pswell);
				if (v.flash > 0.f)
					v.flash -= dt;
			}
			L.press = press;
			const bool band = model == housefx::P_BANDPASS || model == housefx::P_BP12;
			L.limitWaveReso = L.kind == K_WAVE && (band || model == housefx::P_HP24 || model == housefx::P_HP12);
			// FORMANT and MORPH also track pitch, but Reso sets spread or response.
			const bool shape = model == housefx::P_FORMANT || model == housefx::P_MORPH;
			if (L.limitWaveReso || (L.kind == K_WAVE && shape)) {
				// One cutoff per chord, slewed with Tone. Keep it through silence.
				float weighted = 0.f, weight = 0.f;
				for (const Voice& v : voice[l]) {
					const float w = v.on ? v.velGain : v.env * v.velGain;
					weighted += w * v.hz;
					weight += w;
				}
				if (weight > 0.f)
					L.waveHz = weighted / weight;
				L.cutoffT = waveTone(L.cutoffT, L.waveHz, band || shape);
			}
		}
	}

	// --- one sample ------------------------------------------------------------------
	/// (FINAL, CPU) The tone's coefficient for a cutoff 0..1 (the law of before).
	float toneCoef(float cutoff) const {
		float hz = 60.f * fastd::exp2F(cutoff * 8.5f);
		return std::tan(3.14159265f * std::fmin(hz, 0.45f * sr) / sr);
	}
	/// (FINAL, CPU) For a layer awake, at its first sample of a control block
	/// (n samples left in it, this one counted; the smoothing of this sample
	/// already done): the tone's coefficient and the pan's gains now and at the
	/// block's last sample (the smoothing of before followed exactly), a line
	/// between them. A sleeping layer costs nothing.
	int blockStamp = 0;
	void layerCoefs(LayerState& L, int n) {
		float keepN = n > 1 ? fastd::powF(1.f - smoothK, static_cast<float>(n - 1)) : 1.f;
		float c1 = L.cutoff, cN = L.cutoffT + (c1 - L.cutoffT) * keepN;
		float p1 = L.pan, pN = L.panT + (p1 - L.panT) * keepN;
		float steps = n > 1 ? static_cast<float>(n - 1) : 1.f;
		if (c1 != L.memoC1 || cN != L.memoCN || sr != L.memoSr) {  // (corr genres, G-15)
			L.memoG1 = toneCoef(c1);
			L.memoGN = cN == c1 ? L.memoG1 : toneCoef(cN);
			L.memoC1 = c1, L.memoCN = cN, L.memoSr = sr;
		}
		float g1 = L.memoG1, gN = L.memoGN;
		L.toneG = g1;
		L.toneGStep = (gN - g1) / steps;
		if (p1 != L.memoP1 || pN != L.memoPN) {  // (corr genres, G-15)
			L.memoL1 = std::sqrt(0.5f * (1.f - p1)), L.memoR1 = std::sqrt(0.5f * (1.f + p1));
			L.memoLN = std::sqrt(0.5f * (1.f - pN)), L.memoRN = std::sqrt(0.5f * (1.f + pN));
			L.memoP1 = p1, L.memoPN = pN;
		}
		float l1 = L.memoL1, r1 = L.memoR1, lN = L.memoLN, rN = L.memoRN;
		L.panL = l1;
		L.panR = r1;
		L.panLStep = (lN - l1) / steps;
		L.panRStep = (rN - r1) / steps;
		L.coefStamp = blockStamp;
	}
	// (2026-11-19, r4 perf) The whole engine asleep after 1 s of silence with
	// no note held, nothing at ABSORB, no voyage nor CUT under way (core/Doze.hpp;
	// a probe every 0.1 s: a TAPE loop, a frozen cloud, an echo that rings stay
	// awake). BRUME stopped cost 16 to 27 % of a core.
	core::Doze doze;
	// (lot 0812E dormir) A layer at level 0 (down there and asked so) or
	// muted (out of the solo): its notes held play nothing, they do not keep
	// BRUME awake (every layer at 0 = the drone held in silence: it sleeps
	// once its space has rung out, as with no note). Grains, Tape and the
	// Mimeophon listen to the others: their notes keep it awake, as before.
	// Every layer at 0 (or asleep with no note): the listeners have nothing
	// to hear but their own memory; theirs is kept as it is while BRUME sleeps.
	bool levelShut(int l, bool soloing) const {
		const LayerState& L = layer[l];
		const bool muted = knob[pB(l, B_MUTE)] > 0.5f || (soloing && !solo[l]);
		return (L.gainT <= 0.f && L.gain < 1e-7f) || (muted && L.mute < 1e-7f);
	}
	static bool listens(int kind) {
		return kind == K_GRAINS || kind == K_TAPE || kind == K_MIMEO;
	}
	bool allShut(bool soloing) const {
		for (int l = 0; l < kLayers; l++) {
			if (levelShut(l, soloing))
				continue;
			if (layer[l].silent < 1.f || listens(layer[l].kind))
				return false;
			for (int r = 0; r < kRows; r++)
				if (voice[l][r].on || voice[l][r].env > 0.f)
					return false;
		}
		return true;
	}
	bool dozeBusy() const {
		if (absL != 0.f || absR != 0.f || transKind != TR_NONE || morph.active)
			return true;
		const bool soloing = anySolo();
		bool listenerActive = false;
		for (int l = 0; l < kLayers; l++) {
			if (layer[l].want != layer[l].kind || layer[l].switchGain < 1.f)
				return true;
			const bool listener = listens(layer[l].kind);
			if (listener ? listenerActive : levelShut(l, soloing))
				continue;
			for (const Voice& v : voice[l]) {
				if (!v.on && !(v.env > 0.f))
					continue;
				if (!listener)
					return true;
				listenerActive = true;
				break;
			}
		}
		// Only a listener with a note or tail needs the other layers checked.
		return listenerActive && !allShut(soloing);
	}
	static constexpr float kSleepMeter = 3e-3f;  // (v10) a column with no note under this (V, L + R) for 1 s sleeps
	bool frozen = false;  // (freeze, 22/11) set by the module at each sample (core/MachineFreeze.hpp)
	// (lot 0812E dormir) Nobody hears BRUME (set by the module at each sample:
	// core::Instrument::nobodyHears, its channel of Core muted, out of the solo
	// or its fader at 0, not cued, no cable, nobody else reading its sound):
	// after kUnheardHold the engine sleeps, its drone held where it was (the
	// voices, the space keep their state; the tempo's beat goes on). Heard
	// again: it goes on from there, its outputs faded in over kWakeFade (Core's
	// own fade comes up from 0 as well). BRUME cost ~22 % of a core muted.
	bool unheard = false;
	float unheardFor = 0.f;
	float wakeGain = 1.f;  // 1 = awake for a while: the outputs untouched
	unsigned long long unheardSkipped = 0;  // samples not computed (for the measures)
	static constexpr float kUnheardHold = 1.f, kWakeFade = 0.01f;
	bool deaf(float dt) {
		if (!unheard) {
			unheardFor = 0.f;
			return false;
		}
		if (unheardFor < kUnheardHold) {
			unheardFor += dt;
			return false;
		}
		return true;
	}
	void process() {
		songPos = songBeat();
		// (lot 0812E dormir) unheard: asleep, the Doze left as it was.
		const bool asleepUnheard = !frozen && deaf(1.f / sr);
		if (asleepUnheard) {
			unheardSkipped++;
			wakeGain = 0.f;
			beat += static_cast<double>(ctx.bpm) / 60.0 / sr;  // the pulse stays on the rack's tempo
			if (beat >= indus::kBeatLoop)
				beat -= indus::kBeatLoop;
		}
		// (freeze) FROZEN: nothing computed, as asleep (the module plays its tape);
		// the Doze left as it was.
		if (frozen || asleepUnheard || !doze.run(dozeBusy(), 1.f / sr)) {
			// (v10) asleep, the control block goes on (the breath, the levels glide to
			// where the hand put them, as awake): a few hundred operations a block
			if (!frozen && --block <= 0) {
				block = kBlock;
				control();
				blockStamp++;
			}
			outL = outR = dryL = dryR = 0.f;
			coreAL = coreAR = coreBL = coreBR = 0.f;
			coreCL = coreCR = coreDL = coreDR = 0.f;
			for (int l = 0; l < kLayers; l++) {
				LayerState& L = layer[l];
				L.outL = L.outR = L.sendL = L.sendR = L.prevL = L.prevR = 0.f;
				L.meter *= 0.9998f;
			}
			masterMeter *= 0.9998f;
			return;
		}
		processAwake();
		if (wakeGain < 1.f) {  // (lot 0812E dormir) heard again: from 0, no click
			wakeGain = std::fmin(1.f, wakeGain + 1.f / (kWakeFade * sr));
			outL *= wakeGain, outR *= wakeGain;
			coreAL *= wakeGain, coreAR *= wakeGain, coreBL *= wakeGain, coreBR *= wakeGain;
			coreCL *= wakeGain, coreCR *= wakeGain, coreDL *= wakeGain, coreDR *= wakeGain;
		}
		float m = std::fmax(std::fmax(std::fabs(outL), std::fabs(outR)), std::fmax(std::fabs(coreAL) + std::fabs(coreAR), std::fabs(coreBL) + std::fabs(coreBR)));
		for (int l = 0; l < kLayers; l++)
			if (separate[l])
				m = std::fmax(m, std::fmax(std::fabs(layer[l].outL), std::fabs(layer[l].outR)));
		// (v10) Nothing goes into the space (every column asleep, the dry mix at 0)
		// and its tail is down to the hiss of the tape echo and of the 224 (1.3 mV
		// rms, -63 dBFS peak), never under the Doze's floor: an empty BRUME stayed
		// awake for ever (11.7 % of a core). Then it counts as silence and the
		// Doze's probes give nothing out. An infinite space never ends.
		const float dt = 1.f / sr;
		if (std::fabs(dryL) < 1e-6f && std::fabs(dryR) < 1e-6f)
			dryQuietFor += dt;
		else
			dryQuietFor = 0.f;
		echoRms += (space.echoOut * space.echoOut - echoRms) * (1.f - mEchoK.exp(-dt / 0.3f));
		const bool tailDone = !reverbInfinite(knob[pG(G_REV_DECAY)]) && dryQuietFor > 2.f && space.revOut < kHissRms && echoRms < kEchoHissRms * kEchoHissRms;
		if (tailDone) {
			m = 0.f;
			if (doze.asleep) {  // a probe: computed (the state goes on), not heard
				outL = outR = 0.f;
				coreAL = coreAR = coreBL = coreBR = coreCL = coreCR = coreDL = coreDR = 0.f;
			}
		}
		doze.heard(m, dt);
	}
	float dryQuietFor = 0.f;  // (v10) seconds with nothing in the dry mix
	float echoRms = 0.f;      // (v10) the echo's mean square (300 ms)
	static constexpr float kHissRms = 2.5e-3f;      // (v10) V rms: the 224's own hiss is 1.3 mV (-72 dBFS: a tail under it is gone)
	static constexpr float kEchoHissRms = 8e-3f;    // (v10) V rms at the tape's output (its hiss: 4.1 mV; heard through ECHO's return)
	Memo mFzSize, mFzRel, mLowCut, mBassMono, mVerbCut, mDuckRel, mEchoK;  // (corrlis) the settings of processAwake
	void processAwake() {
		const float pulseTo = pulse.on ? 1.f : 0.f;
		if (pulseW < 0.f)
			pulseW = pulseTo;
		else if (pulseW != pulseTo)
			pulseW = pulseTo > pulseW ? std::fmin(1.f, pulseW + 200.f / sr) : std::fmax(0.f, pulseW - 200.f / sr);
		if (--block <= 0) {
			block = kBlock;
			control();
			blockStamp++;  // (FINAL, CPU) a new control block: each awake layer works its line out
		}
		move.process(knob, fin.modSync, ctx.bpm, songPos);  // (FINAL) a modulator on the tempo, (2026-11-30) on the bars
		float dt = 1.f / sr;
		beat += static_cast<double>(ctx.bpm) / 60.0 * dt;  // (v2 FRICHE) the tempo
		if (beat >= indus::kBeatLoop)
			beat -= indus::kBeatLoop;
		float mixL = 0.f, mixR = 0.f, sendL = 0.f, sendR = 0.f;
		float cAL = 0.f, cAR = 0.f, cBL = 0.f, cBR = 0.f;  // (2026-11-05) to Core's shared FX
		float cCL = 0.f, cCR = 0.f, cDL = 0.f, cDR = 0.f;  // (v1 coherence) buses C, D
		float prevSumL = 0.f, prevSumR = 0.f;
		for (int l = 0; l < kLayers; l++) {
			if (separate[l])
				continue;  // a layer out on its own jack is not in the mix
			prevSumL += layer[l].prevL;
			prevSumR += layer[l].prevR;
		}
		// Silent or back: the ramp of the layers' level.
		if (resting ? restLevel > 0.f : restLevel < 1.f) {
			float k = dt / kRestSeconds;
			restLevel = resting ? std::fmax(0.f, restLevel - k) : std::fmin(1.f, restLevel + k);
		}
		float rest = restLevel >= 1.f ? 1.f : restGain();
		float absG = 2.f * knob[pG(G_ABSORB_GAIN)];
		float aL = absL * absG, aR = absR * absG;
		absLevel = std::fmax(std::fabs(aL), absLevel * 0.9997f);
		const bool soloing = anySolo();
		for (int l = 0; l < kLayers; l++) {
			LayerState& L = layer[l];
			// The engine switch.
			if (L.switchWait > 0.f)
				L.switchWait -= dt;
			else if (L.want != L.kind) {
				L.switchGain -= dt / L.switchSeconds;
				if (L.switchGain <= 0.f) {
					L.switchGain = 0.f;
					L.kind = L.want;
					resetKind(l, L.kind);
					L.silent = 0.f;
					if (morph.active && fin.life)
						settled(l);
				}
			}
			else if (L.switchGain < 1.f)
				L.switchGain = std::fmin(1.f, L.switchGain + dt / L.switchSeconds);
			// The envelopes of the notes.
			LayerIn in;
			const bool keys = keyed(L.kind);
			bool any = false;
			int held = 0;  // (v6) the notes on in this column
			for (int r = 0; r < kRows; r++) {
				Voice& v = voice[l][r];
				if (v.on || v.env > 0.f) v.advance(dt);
				held += v.on;  // the shared contour stays held across a transport pause
				in.v[r].on = v.on && v.transport > 0.f;
				in.v[r].hz = v.hz > 0.f ? v.hz : L.rootHz;
				// Binary keyboards used to play at full level. Ease velocity
				// toward unity on firm hits, keeping Swell and release intact.
				const float vel = keys ? v.velGain * (2.f - v.velGain) : v.velGain;
				in.v[r].amp = v.transport * v.env * (1.f + 0.8f * v.swell) * vel;
				any = any || v.on || v.env > 0.f;
			}
			float muteT = knob[pB(l, B_MUTE)] > 0.5f || (soloing && !solo[l]) ? 0.f : 1.f;
			L.mute += (muteT - L.mute) * muteK;
			// A column with nothing playing and nothing left to hear sleeps.
			// (A millivolt: the Solina's delay lines hiss for ever, as the instrument's.)
			// (v10) 3 mV (L + R: -76 dBFS a side): the Solina's hiss sat at 1.2 mV with no
			// note, just over 1 mV, and kept an empty BRUME awake (11.7 % of a core).
			if (!any && L.meter < kSleepMeter && L.kind != K_GRAINS && L.kind != K_TAPE && L.kind != K_MIMEO)  // (ultime) the Mimeophon listens on
				L.silent += dt;
			else if (any)
				L.silent = 0.f;
			float a = 0.f, b = 0.f;
			bool awake = L.silent < 1.f || L.kind == K_GRAINS || L.kind == K_TAPE || L.kind == K_MIMEO;
			if (!awake) {
				L.outL = L.outR = L.sendL = L.sendR = 0.f;
				L.meter *= 0.9998f;
				continue;
			}
			{
				in.timbre = L.timbre;
				in.position = L.position;
				in.pitchCents = penvCents == 0.f ? L.pitchCents : L.pitchCents + penvCents;  // (lot1512 sounddesign) the pitch envelope (0 at rest)
				in.rootHz = L.rootHz;
				in.spread = knob[pB(l, B_SPREAD)];
				L.several += std::fmin(1.f, dt * 6.f) * ((held > 1 ? 1.f : 0.f) - L.several);
				in.rowSpread = in.spread * L.several;
				in.feed = knob[pB(l, B_FEED)];
				in.native = native[l][L.kind];
#ifdef PUSHRACK_APP
				if (L.kind == K_XPANDER && (xpLinkedMask & (1u << l)))
					in.native = xpLinked[l];
#endif
				in.partials = partials();
				in.sampleRate = sr;
				in.life = fin.life;  // (lot 27)
				in.beat = static_cast<float>(beat);  // (v2 FRICHE)
				in.bpm = ctx.bpm;
				in.swing = ctx.swing;  // (lot2012 brume2) GRAIN SYNC swings with Core
				in.swing8 = ctx.swing8;
				// The source: the layer's own (SMR: its noise; Grains and Tape:
				// the mix of the other layers), another layer, or Absorb.
				int src = static_cast<int>(std::lround(knob[pB(l, B_SOURCE)]));
				bool takesAbsorb = absorb && (L.kind == K_GRAINS || L.kind == K_SMR || L.kind == K_MIMEO);  // (ultime) + the Mimeophon
				if (takesAbsorb || src == 9) {
					in.srcL = aL;
					in.srcR = aR;
					in.srcOn = true;
				}
				else if (src >= 1 && src <= 8 && src - 1 != l) {
					in.srcL = layer[src - 1].prevL;
					in.srcR = layer[src - 1].prevR;
					in.srcOn = true;
				}
				else if (L.kind != K_SMR) {
					in.srcL = separate[l] ? prevSumL : prevSumL - L.prevL;
					in.srcR = separate[l] ? prevSumR : prevSumR - L.prevR;
					in.srcOn = true;
				}
				// (lot2012 restes3) XFM: the sound of the sample before of the layer named in
				// SOURCE (1-8), else of the neighbour (1<>2, 3<>4...), moves the pitch of the
				// notes (+/- 2 octaves at the top; the engines read it every 16-32 samples: a
				// grainy FM, not a clean one). 0: nothing touched.
				if (filt.xfm[l] > 0.f) {
					const LayerState& P = layer[src >= 1 && src <= 8 && src - 1 != l ? src - 1 : l ^ 1];
					float m = 0.1f * (P.prevL + P.prevR);
					m = m < -1.f ? -1.f : (m > 1.f ? 1.f : m);
					const float k = fastd::exp2F(2.f * filt.xfm[l] * m);
					for (int r = 0; r < kRows; r++)
						in.v[r].hz *= k;
				}
				// These keyboards take binary keys. Keep the keys down through
				// the release and apply the contour to their shared output.
				float peak = 0.f;
				if (keys) for (auto& v : in.v) {
					v.on = v.on || v.amp > 0.f;
					peak = std::fmax(peak, v.amp);
				}
				runKind(l, in, a, b);
				if (keys) { a *= peak; b *= peak; }
			}
			if (fin.voiceComp) {  // (v6) see Fin::voiceComp
				int nn = held;
				if (nn > 3 && fin.kindNotes && nn > notesAdded(L.kind))
					nn = notesAdded(L.kind);
				float want = nn > 3 ? std::sqrt(3.f / static_cast<float>(nn)) : 1.f;
				L.voiceComp += (want - L.voiceComp) * (20.f / sr);
				a *= L.voiceComp;
				b *= L.voiceComp;
			}
			// Tone, level, pan.
			L.gain += (L.gainT - L.gain) * smoothK;
			L.pan += (L.panT - L.pan) * smoothK;
			L.send += (L.sendT - L.send) * smoothK;
			L.cutoff += (L.cutoffT - L.cutoff) * smoothK;
			// (FINAL, CPU) The coefficient from the block's line (exactTone: as before).
			bool exact = exactTone || !fin.fastTone;  // (FINAL, CPU) a patch of before: as it was
			bool fresh = !exact && L.coefStamp != blockStamp;
			if (fresh)
				layerCoefs(L, block);  // block = the samples left in it, this one counted
			float tg = L.toneG;
			if (!exact && !fresh)
				tg = L.toneG += L.toneGStep;
			// (lot2012 filtres) The layer's own filter: MODEL 0 = the Tone below, as
			// before; a model = FILTER+'s cell at the Tone's cutoff (15 ms between them).
			core::OwnFilter& lf = lfilt[l];
			lf.step(core::ownFilterModel(filt.model[l]));
			const bool shaped = shapeOn[l];  // (29/12) its envelopes, its drive and its fold around it
			const float cut = shaped ? shapeBefore(l, L.cutoff, held, a, b) : L.cutoff;
			const float lfInL = a, lfInR = b;
			if (lf.needOwn() && lf.ownFresh())
				L.ic1[0] = L.ic1[1] = L.ic2[0] = L.ic2[1] = 0.f;
			if (lf.needOwn()) {
				float g = tg;
				if (shaped && shapeMoves(l))
					g = shapeG[l];
				else if (exact) {
					// (2026-11-20, perf) exp2 + tan kept while the cutoff and the
					// rate stay (the smoothing settles on the target): the same float.
					if (!L.exactSet || L.cutoff != L.exactCut || sr != L.exactSr) {
						L.exactSet = true;
						L.exactCut = L.cutoff;
						L.exactSr = sr;
						L.exactG = toneCoef(L.cutoff);
					}
					g = L.exactG;
				}
				// (29/12) RESO rings the Tone too, past its rest (kOwnFilterReso: the Tone of before)
				const float rs = filt.reso[l] - core::kOwnFilterReso;
				float k = rs > 0.f ? 1.2f - 1.05f * std::fmin(1.f, rs / (1.f - core::kOwnFilterReso)) : 1.2f, a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
				float x[2] = {a, b};
				for (int c = 0; c < 2; c++) {
					float v3 = x[c] - L.ic2[c];
					float v1 = a1 * L.ic1[c] + a2 * v3;
					float v2 = L.ic2[c] + a2 * L.ic1[c] + a3 * v3;
					L.ic1[c] = 2.f * v1 - L.ic1[c];
					L.ic2[c] = 2.f * v2 - L.ic2[c];
					x[c] = v2;
				}
				// Keep the filter running at full Tone and ease into the dry signal.
				const float dry = clamp01((cut - 0.97f) / 0.03f);
				a = x[0] + dry * (a - x[0]);
				b = x[1] + dry * (b - x[1]);
			}
			if (lf.needPlus()) {  // (lot2012 filtres)
				float pl = lfInL, pr = lfInR;
				const float reso = L.limitWaveReso ? waveReso(filt.reso[l]) : filt.reso[l];
				lf.plus(pl, pr, layerFiltOct(cut), reso, false, filt.env[l]);
				lf.blend(a, b, pl, pr);
			}
			if (shaped)
				shapeAfter(l, a, b);
			// (v2 FRICHE) The pulse: the layer's gate, its filter on the step, its dirt.
			if (pulseW > 0.f) {
				const float a0 = a, b0 = b;
				fricheFx.layer(l, static_cast<float>(beat), a, b);
				if (pulseW < 1.f) {
					a = a0 + (a - a0) * pulseW;
					b = b0 + (b - b0) * pulseW;
				}
			}
			// (2026-11-03) The layer's insert, after its chain, before its level
			// (the level, a mute, the duck do not move what a drive hears).
			core::Insert& li = layerIns[l];
			if (li.sounding()) {
				li.pre(a, b);
				li.post(a, b);
			}
			L.widen(a, b, knob[pB(l, B_SPREAD)], dt);
			float g = L.gain * L.mute * L.switchGain * duck * rest;
			float pl, pr;
			if (exact) {
				pl = std::sqrt(0.5f * (1.f - L.pan));
				pr = std::sqrt(0.5f * (1.f + L.pan));
			}
			else {  // (FINAL, CPU) the block's line
				if (!fresh) {
					L.panL += L.panLStep;
					L.panR += L.panRStep;
				}
				pl = L.panL;
				pr = L.panR;
			}
			L.outL = a * g * pl * 1.41421f;
			L.outR = b * g * pr * 1.41421f;
			if (!std::isfinite(L.outL) || !std::isfinite(L.outR)) {
				L.outL = L.outR = 0.f;
				resetKind(l, L.kind);
				L.ic1[0] = L.ic1[1] = L.ic2[0] = L.ic2[1] = 0.f;
				lf.reset();  // (lot2012 filtres)
				shapeDirt[l].reset();
			}
			L.meter = std::fmax(std::fabs(L.outL) + std::fabs(L.outR), L.meter * 0.9998f);
			L.sendL = L.outL * L.send;
			L.sendR = L.outR * L.send;
			// A layer whose own output is cabled leaves the mix and the sends.
			const float sepW = sepFade[l].step(separate[l], sr);  // (v1 coherence) 1 = no cable, as before
			if (sepW > 0.f) {
				const float oL = L.outL * sepW, oR = L.outR * sepW;
				mixL += oL;
				mixR += oR;
				sendL += L.sendL * sepW;
				sendR += L.sendR * sepW;
				cAL += oL * coreFx.sendA[l];
				cAR += oR * coreFx.sendA[l];
				cBL += oL * coreFx.sendB[l];
				cBR += oR * coreFx.sendB[l];
				cCL += oL * coreFx.sendC[l];
				cCR += oR * coreFx.sendC[l];
				cDL += oL * coreFx.sendD[l];
				cDR += oR * coreFx.sendD[l];
			}
		}
		for (int l = 0; l < kLayers; l++) {
			layer[l].prevL = layer[l].outL;
			layer[l].prevR = layer[l].outR;
		}
		// The duck of a CUT (and back, exactly).
		duck += (duckT - duck) * duckK;
		if (transKind == TR_NONE && std::fabs(duck - 1.f) < 1e-4f)  // (a one-pole stalls a few ulps short)
			duck = 1.f;
		// Freeze: the dry mix, held as a cloud.
		float fl = 0.f, fr = 0.f;
		freeze.process(mixL, mixR, mFzSize.of(knob[pG(G_FREEZE_SIZE)], freezeGrainSeconds), mFzRel.of(knob[pG(G_FREEZE_RELEASE)], freezeReleaseSeconds), fl, fr);
		cloudGain = transportStopped ? std::fmax(0.f, cloudGain - dt * 50.f) : std::fmin(1.f, cloudGain + dt * 50.f);
		fl *= rest * cloudGain;
		fr *= rest * cloudGain;
		mixL += fl;
		mixR += fr;
		sendL += 0.6f * fl;
		sendR += 0.6f * fr;
		// (v2 FRICHE) The pulse on the mix: DEPTH, METAL, DARK.
		if (pulseW > 0.f) {
			const float l0 = mixL, r0 = mixR;
			fricheFx.mix(pulseHeard(), static_cast<float>(beat), mixL, mixR);
			if (pulseW < 1.f) {
				mixL = l0 + (mixL - l0) * pulseW;
				mixR = r0 + (mixR - r0) * pulseW;
			}
		}
		// The insert, PRE: on the dry mix (the sends stay as they are).
		ins.pre(mixL, mixR);
		dryL = mixL;
		dryR = mixR;
		SpaceIn si;
		si.sendL = sendL;
		si.sendR = sendR;
		si.dryL = mixL;
		si.dryR = mixR;
		si.revDecay = knob[pG(G_REV_DECAY)];
		// (2026-11-17, fix) The space's levels climb past their knee (spaceLaw): on
		// a factory atmosphere RevLevel / EchoLvl 0 -> 100 % moved 1 dB, Shimmer 0.1.
		// (2026-11-18, fix2) Shimmer up to 3 at the top (was 1.5: 0.3 dB and no
		// brightness over all its travel on Lagon); as before up to half (the
		// factory atmospheres); the guard of the tail keeps it from growing.
		si.shimmer = spaceLaw(clamp01(knob[pG(G_SHIMMER)] + tShimmer), 0.5f, kShimmerTop);
		si.revReturn = spaceLaw(knob[pG(G_REV_RETURN)], 0.6f, 2.f);
		si.program = static_cast<int>(std::lround(knob[pG(G_REV_SIZE)]));
		si.echoRate = knob[pG(G_ECHO_TIME)];
		si.echoFeedback = knob[pG(G_ECHO_FEEDBACK)];
		si.echoReturn = spaceLaw(knob[pG(G_ECHO_RETURN)], 0.5f, 2.f);
		si.master = knob[pG(G_MASTER)];
		si.revPre = detail.rvPre;
		si.revTone = detail.rvTone;
		si.revDiff = detail.rvDiff;
		si.echoSync = detail.ecSync;
		si.echoWidth = detail.ecWidth;
		si.bpm = ctx.bpm;
		si.lowCutHz = mLowCut.of(fin.lowCut, lowCutHz);  // (FINAL) the floor
		si.bassMonoHz = mBassMono.of(fin.bassMono, bassMonoHz);
		si.sendCutHz = mVerbCut.of(fin.verbCut, verbCutHz);
		si.limitHold = fin.limitHold;
		space.process(si, outL, outR);
		// Duck (FX): the side-chain bus lowers everything; at 0 it is exactly 1.
		// (2026-11-05) core::dyn::Duck: Duck = its depth, DuckRel its release
		// (the law of before), attack / hold / curve on FX 6/6 (0 = as before).
		core::dyn::DuckSet ds;
		ds.depth = clamp01(ext[X_DUCK]);
		ds.attackMs = duckAttackMs(coreFx.duckAttack);
		ds.holdMs = duckHoldMs(coreFx.duckHold);
		ds.releaseMs = mDuckRel.of(ext[X_DUCKREL], duckReleaseMs);
		ds.curve = coreFx.duckCurve;
		float dg = duckDyn.process(ds, clamp01(sidechain));
		duckEnv = 1.f - dg;
		if (dg != 1.f) {
			outL *= dg;
			outR *= dg;
		}
		{
			float g = dg * space.masterS * Space::kMasterGain;  // as the layers' own sound leaves (Space: the master)
			coreAL = cAL * g;
			coreAR = cAR * g;
			coreBL = cBL * g;
			coreBR = cBR * g;
			coreCL = cCL * g;
			coreCR = cCR * g;
			coreDL = cDL * g;
			coreDR = cDR * g;
		}
		// The insert, POST: at the very end (it also moves its fades).
		ins.post(outL, outR);
		masterMeter = std::fmax(std::fabs(outL) + std::fabs(outR), masterMeter * 0.9998f);
		mimeo.audioTick();  // (r1, S3) after every layer of this sample
	}
};

}  // namespace brume
