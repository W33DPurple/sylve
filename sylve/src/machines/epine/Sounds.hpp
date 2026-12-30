#pragma once
// ÉPINE: the voices of the thirteen families and the machine's space (a
// reverb and an echo on the tempo). Pure C++17, no Rack header, nothing
// allocated while a sample is processed (the lines are sized by
// setSampleRate()); tests/test_epine.cpp plays every family.
//
// A voice plays one pad from its strike to the end of its LENGTH (one-shots:
// a tap plays the whole sound; the pressure of the pad still moves it). Its
// progress p goes 0 -> 1 over LENGTH; each family draws its pitch, its filter
// and its level along p:
//   ZAP      a sine-to-square whose pitch falls from very high (SWEEP < 0: it
//            rises), the curve of the fall (CURVE), FM grit, a click of noise
//   LASER    "pew": a saw or square that falls an octave or more, a resonant
//            low-pass that follows it, a ring of FM (the metal of a laser)
//   ACID     a squelch: a saw / square through two low-passes (24 dB), the
//            first very resonant, its cutoff thrown by an envelope, a wobble
//            at RATE (depth: CURVE), a slide of up to an octave (SWEEP)
//   BUBBLE   a train of blips (RATE: how many), each a sine whose pitch jumps
//            up (a bubble that bursts), their times and pitches from the pad's
//            dice
//   DROP     a water drop: a sine that leaps up an octave or two in a few
//            milliseconds, then a second smaller drip (RATE: how soon)
//   RISE     a short uplifter: noise through a band that climbs and a tone
//            that rises, the level swells; SHAPE high = ORAGE's Shepard tones
//   FALL     a downlifter: the same falling, fading out; SHAPE high = ORAGE's
//            WHOOSH (something passes)
//   IMPACT   a boom that drops from high (SWEEP), a crack of noise, a metal
//            layer (SHAPE), long tail
//   TAPESTOP a chord of saws that slows down to nothing (SWEEP: how much of
//            the length is the stop, CURVE its law), the filter closing with it
//   ALIEN    babble: a buzz through two formants that jump to a new vowel at
//            RATE, syllables, a ring of FM for the robot
//   SIREN    a square under an LFO at RATE (SWEEP its depth, CURVE: saw down,
//            triangle, saw up)
//   GLITCH   fragments at RATE: tone bursts at random pitches, noise bursts,
//            repeats (stutters), gaps, crushed; SWEEP steps the pitch
//   VOX      a synthetic vocal chop: a glottal buzz through three formants of a
//            vowel (SHAPE: A E I O U) that morphs (SWEEP), chopped at RATE
// After the family: DRIVE, CRUSH, a DC blocker, the level (velocity curved),
// the pan (PAN) and SPREAD (the sound wanders across and its far side comes a
// few milliseconds late), the send to the space (SPACE).
//
// Reused: orage/Fx.hpp (Svf, OnePole, DcBlock, polyBLEP, Noise, Line),
// orage/Risers2.hpp (the Shepard glissando, WHOOSH, the fast sine).
#include "../orage/Risers2.hpp"
#include "Hosts.hpp"  // (lot 0412) the engines of the house as sources
#include "Sampler.hpp"  // (lot 0412) the takes of the other machines
#include "Params.hpp"
#include "PadRack.hpp"
#include "Drive.hpp"  // (lot 16) DRIVE without its aliases
#include "Halls.hpp"  // (lot 16) the other spaces
#include "Trace.hpp"  // (lot 16) what the panel shows of each pad

#include <memory>

#include <cmath>
#include <cstdint>

namespace epine {

using orage::clampf;
using orage::kPi;
using orage::kTwoPi;

constexpr float kOutVolts = 5.f;   // a pad at LEVEL 1, velocity 1: about 5 V peak (the machines' level)
constexpr int kControl = 8;         // the pitch, the filters, the envelope: every 8 samples

inline uint32_t hash32(uint32_t x) {
	x ^= x >> 16;
	x *= 0x7FEB352Du;
	x ^= x >> 15;
	x *= 0x846CA68Bu;
	x ^= x >> 16;
	return x;
}
inline float unit01(uint32_t h) { return static_cast<float>(h >> 8) * (1.f / 16777216.f); }

struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed = 1) : s(seed ? seed : 1u) {}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uni() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	float bi() { return 2.f * uni() - 1.f; }
	int in(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<uint32_t>(hi - lo + 1)); }
	bool chance(float p) { return uni() < p; }
	float range(float lo, float hi) { return lo + (hi - lo) * uni(); }
};

/// The base pitch of each family (Hz, at PITCH 0).
constexpr float kFamBase[] = {110.f, 330.f, 55.f, 400.f, 600.f, 110.f, 220.f, 45.f, 110.f, 140.f, 440.f, 220.f, 196.f,
	// (lot 0412) the hosted families (the perc voices: Hosts::kHostRef = their own pitch)
	110.f, 220.f, 220.f, 110.f, 110.f, 110.f, 110.f, 220.f, 440.f, 110.f, 220.f, 165.f,  // 303 .. MANGROVE
	220.f, 220.f, 110.f, 110.f, 55.f, 45.f, 110.f, 110.f,                              // PLONK .. BIA
	220.f, 440.f, 220.f, 220.f,                                                        // the cries
	100.f, 100.f, 100.f, 100.f, 100.f, 100.f, 100.f, 100.f,                            // FORET's (kHostRef)
	1100.f, 440.f,                                                                     // NOISEFX DUBSIREN
	110.f, 130.81f, 1000.f, 1000.f, 1000.f, 2000.f,                                    // BRUME's
	523.25f, 261.63f, 392.f,                                                           // CANOPEE's
	261.63f,                                                                           // SAMPLE: PITCH 0 = as taken
	1000.f, 200.f, 800.f, 220.f, 1000.f, 400.f, 1000.f};                               // (lot2012 epine2) CLAPS .. VINYL
static_assert(sizeof(kFamBase) / sizeof(kFamBase[0]) == F_COUNT, "kFamBase: one entry per family (lot 0812D)");
/// Each family's gain: measured at the middle of its recipe, velocity 1
/// (build/tools epine_levels, tests/test_epine.cpp epine_families_level): peaks
/// 3.5-5 V, and ACID, ALIEN, VOX (dense, their RMS three times the others')
/// brought down so that their weight stays near the short hits'.
constexpr float kFamGain[] = {1.15f, 1.0f, 0.4f, 1.1f, 1.1f, 1.2f, 1.1f, 1.0f, 0.9f, 1.0f, 0.95f, 0.9f, 1.1f,
	// (lot 0412) the hosted families: volts in, about the others' peak out
	// (tests/test_epine_hosts.cpp epine_hosted_families_level)
	1.01f, 1.02f, 1.00f, 1.44f, 1.03f, 1.04f, 1.10f, 0.84f, 1.14f, 0.92f, 1.14f, 0.92f, 1.04f, 1.20f, 1.10f, 0.87f, 0.95f, 0.96f, 1.16f, 1.11f, 1.18f, 1.14f, 1.15f, 1.00f, 2.55f, 2.02f, 2.27f, 3.23f, 2.38f, 9.30f, 2.15f, 2.07f, 2.16f, 1.83f, 2.56f, 1.23f, 0.52f, 2.82f, 1.02f, 4.0f, 1.11f, 1.01f, 1.07f,
	1.f,   // SAMPLE: the machine's own level
	// (lot2012 epine2) CLAPS CONGA CLAVE STAB BRUSH SOFT CYM VINYL: 1, their level is kHandTrim's (by kind)
	1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
static_assert(sizeof(kFamGain) / sizeof(kFamGain[0]) == F_COUNT, "kFamGain: one entry per family (lot 0812D)");
/// (lot 30) By ear, on a new EPINE (Engine::even): kFamGain holds the peaks together, and a RISE stood 20 dB over
/// a TAIKO. The loudest 200 ms of 7680 pads of GEN (K weighted, its median by family, the median of all of them
/// -15.7 LUFS): what is more than 2.5 dB away comes back to it, the soft ones no further than 7 V of peak nine
/// times in ten. 21 dB between families, 12 so; 5 for eight in ten.
constexpr float kFamEven[] = {1.f, 1.f, 1.f, 1.22f, 1.f, 0.58f, 0.64f, 1.f, 1.f, 0.69f, 0.83f, 1.f, 0.78f,       // BUBBLE RISE FALL ALIEN SIREN VOX
	1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 0.80f, 1.f, 1.23f, 1.f, 1.62f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f,     // THEREMIN RING PLONK
	1.38f, 0.69f, 0.91f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.42f, 1.67f, 1.f, 1.92f, 0.63f, 1.f, 1.f, 1.f,  // BIA SCREAM DIVEBOMB GONG TAIKO NOISEFX DUBSIREN
	1.16f, 1.83f, 0.68f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.10f, 1.f, 1.f, 1.f, 1.f, 1.f};                              // RAIN FIRE BIRDS CONGA
static_assert(sizeof(kFamEven) / sizeof(kFamEven[0]) == F_COUNT, "kFamEven: one entry per family");
/// (lot2012 epine2) The four kinds of each of the seven (SHAPE in quarters), evened out: a
/// shaker as loud as a clap, a cowbell as a clave (measured, build/tmp epine2_tool).
constexpr float kHandTrim[F_COUNT - F_HANDS][4] = {
	// each kind to the median peak and RMS of the 56 families of before (2.97 V, 0.72 V: the
	// geometric mean of the two ratios, dry, 48 draws); the crackle and the rimshot held at 5 V of peak
	{1.31f, 0.92f, 1.24f, 0.44f},  // CLAPS: clap, snap, shaker, tambourine
	{0.62f, 0.67f, 0.78f, 0.67f},  // CONGA: conga, bongo, timbale, cajon
	{0.66f, 0.70f, 0.44f, 0.68f},  // CLAVE: clave, wood block, cowbell, agogo
	{0.58f, 0.74f, 0.76f, 1.03f},  // STAB: brass, orchestra hit, strings, house chord
	{0.65f, 1.58f, 0.70f, 0.79f},  // BRUSH: sweep, tap, rimshot, cross stick
	{1.08f, 1.41f, 0.96f, 0.78f},  // SOFT CYM: ride, soft crash, reverse, triangle
	{1.20f, 0.47f, 0.48f, 0.96f},  // VINYL: crackle, scratch, spin back, 78's surface
};
/// (lot2012 epine2) Which of its four kinds a pad of the seven plays: SHAPE in quarters.
inline int handKindOf(float shape) {
	int k = static_cast<int>(shape * 4.f);
	return k < 0 ? 0 : (k > 3 ? 3 : k);
}

/// The knobs of a pad as they play: its own, the machine's offsets (+ GLOBAL),
/// the velocity and the pressure.
struct Resolved {
	float f0 = 110.f, sweep = 0.f, len = 0.3f, space = 0.f, drive = 0.f, tone = 0.5f, spread = 0.f, level = 0.7f;
	float shape = 0.f, rate = 2.f, curve = 0.f, reso = 0.f, fm = 0.f, noise = 0.f, crush = 0.f, pan = 0.f;
};
inline float c01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
inline float cbi(float x) { return x < -1.f ? -1.f : (x > 1.f ? 1.f : x); }
/// `g` = the machine's controls (Settings::v), `vel` 0..1, `press` 0..1.
inline Resolved resolve(const Sound& s, const float* g, float vel, float press, bool wantLen = true) {
	Resolved r;
	float pd = g[P_PRESS] * press;
	float pitch = s.k[K_PITCH] + g[P_GPITCH] + 2.f * pd;
	r.f0 = kFamBase[s.fam < F_COUNT ? s.fam : 0] * std::exp2(clampf(pitch, -48.f, 48.f) / 12.f);
	r.sweep = cbi(s.k[K_SWEEP] + g[P_GSWEEP]);
	if (wantLen)  // (corr3) not at the control points: the length is the strike's
		r.len = lengthSeconds(c01(s.k[K_LENGTH] + 0.5f * g[P_GLENGTH]));
	r.space = c01(s.k[K_SPACE] + g[P_GSPACE]);
	r.drive = c01(s.k[K_DRIVE] + g[P_GDRIVE]);
	r.tone = c01(s.k[K_TONE] + g[P_GTONE] + g[P_VELTONE] * (vel - 0.7f) * 0.5f + 0.35f * pd);
	r.spread = c01(s.k[K_SPREAD] + g[P_GSPREAD]);
	r.level = c01(s.k[K_LEVEL] + 0.5f * g[P_GLEVEL]);
	r.shape = c01(s.k[K_SHAPE]);
	r.rate = rateHz(s.k[K_RATE]) * (1.f + 1.5f * pd);
	r.curve = cbi(s.k[K_CURVE]);
	r.reso = c01(s.k[K_RESO] + 0.25f * pd);
	r.fm = c01(s.k[K_FM]);
	r.noise = c01(s.k[K_NOISE]);
	r.crush = c01(s.k[K_CRUSH]);
	r.pan = cbi(s.k[K_PAN]);
	return r;
}

/// How fast a SAMPLE pad goes through its take (1: at its own speed); `f0`: its pitch, resolve()'s.
inline double sampleSpeed(const Sound& s, float f0) {
	return s.k[K_STRETCH] != 0.f || s.k[K_FORM] != 0.f ? std::exp2(-static_cast<double>(s.k[K_STRETCH])) : static_cast<double>(f0 / kFamBase[F_SAMPLE]);
}

/// sine (0) -> triangle (1/3) -> saw (2/3) -> square (1), band-limited where it matters.
inline float morphWave(float ph, float dt, float shape) {
	if (shape < 0.333f) {
		float s = orage::fastSin01(ph);
		float u = shape * 3.f;
		float t2 = ph < 0.25f ? 4.f * ph : (ph < 0.75f ? 2.f - 4.f * ph : 4.f * ph - 4.f);  // a triangle in phase with the sine
		return s + (t2 - s) * u;
	}
	float saw = 2.f * ph - 1.f - orage::polyBlep(ph, dt);
	if (shape < 0.666f) {
		float t2 = ph < 0.25f ? 4.f * ph : (ph < 0.75f ? 2.f - 4.f * ph : 4.f * ph - 4.f);
		float u = (shape - 0.333f) * 3.f;
		return t2 + (saw - t2) * u;
	}
	float p2 = ph + 0.5f;
	if (p2 >= 1.f)
		p2 -= 1.f;
	float sq = (ph < 0.5f ? 1.f : -1.f) + orage::polyBlep(ph, dt) - orage::polyBlep(p2, dt);
	float u = (shape - 0.666f) * 3.f;
	return saw + (sq - saw) * u;
}
inline float pulseWave(float ph, float dt, float width) {
	float p2 = ph + (1.f - width);
	if (p2 >= 1.f)
		p2 -= 1.f;
	return (ph < width ? 1.f : -1.f) + orage::polyBlep(ph, dt) - orage::polyBlep(p2, dt) + (1.f - 2.f * width);
}
/// p^e with e from CURVE (-1 fast start .. +1 slow start).
inline float curved(float p, float curve) { return std::pow(c01(p), std::exp2(curve * 2.f)); }
inline float wrap01(float x) { return x - std::floor(x); }

constexpr int kHaas = 2048;  // the far side's delay line (SPREAD), up to ~10 ms at 192 kHz

struct Voice {
	float penvSemis = 0.f;  // (lot1512 sounddesign) MOD:PITCH now, semitones (Engine::penvSemis)
	bool active = false;
	int pad = -1;
	uint8_t layer = 0;            // (lot 0412) 0 = the pad's sound, 1 = its layer B
	int wait = 0;                 // samples before it starts (layer B's delay)
	bool even = false;            // (lot 30) kFamEven on its next strike (Engine::even)
	float evenGain = 1.f;
	uint32_t order = 0;
	Sound snd;
	Resolved r;
	float vel = 0.f, press = 0.f;
	int n = 0, total = 1;        // samples since the strike, samples of LENGTH
	float sr = 48000.f, dt = 1.f / 48000.f;
	float bpmNow = 120.f;        // (lot 0412) Core's tempo (the hosts that play on it)
	float volSemis = 0.f, volPan = 0.f;  // (corr3) what a BURST adds to this hit (volleyRun), kept by retune()
	float driveTanh = 1.f;       // (corr3) DRIVE's own peak, from the control points
	// control rate
	int ctl = 0;
	float env0 = 0.f, env1 = 0.f, envStep = 0.f, env = 0.f;  // the level, interpolated between control points
	float hz = 110.f, hz2 = 0.f, cut = 1000.f;
	// oscillators
	float ph[3] = {}, fmPh = 0.f, lfoPh = 0.f;
	orage::Noise noise{1};
	Rng rng{1};
	orage::Svf a, b, f1, f2, f3;
	orage::OnePole soft;
	orage::DcBlock dc;
	orage::DcBlock dcSide;       // (corr rythme, C8) a stereo engine's side (FIRE): 0.05 V of DC came out there
	orage::RiserExtra riser;     // RISE / FALL: ORAGE's Shepard and WHOOSH
	// events (BUBBLE, DROP, ALIEN, GLITCH, VOX)
	int evLeft = 0, evLen = 1, evKind = 0, evCount = 0;
	float evHz = 0.f, evAmp = 0.f, evPrevHz = 0.f;
	float fA = 500.f, fB = 1500.f, fAt = 500.f, fBt = 1500.f, syll = 1.f;
	// after the family
	float crushHeld = 0.f;
	int crushLeft = 0;
	float choke = 1.f;            // 1 = playing; falls to 0 in 5 ms when the row's next hit cuts it
	bool choking = false;
	float panPh = 0.f;
	float haas[kHaas] = {};
	int haasW = 0;
	bool haasRight = true;
	int lineLeft = 0;              // samples of the strike before still in the far side's line
	int over = 0;                  // > 0: the voice is over, its far side has these samples to say
	float last = 0.f;              // the last sample out (mono), for the next strike's declick
	float click = 0.f;             // the old sound of a voice taken, fading out over 2 ms
	// (lot 0412) a hosted family: the engines this voice owns (the Engine's), what they get
	Hosts* host = nullptr;
	HostIn hin;
	// (lot 0412) SAMPLE: the takes (the Engine's), where it reads
	const Sampler* smp = nullptr;
	SamplePlan plan;
	double spos = 0.0;
	// (lot 16) A file of the disk; its time and its mouth apart from its pitch.
	const FileTake* taken = nullptr;  // the one struck: only compared, never followed (it may be gone)
	bool elastic = false;             // STRETCH or FORMANT moved: read by grains of its own periods
	double headStep = 1.0, formStep = 1.0;
	elastic::Reader reader;
	float side = 0.f;              // a stereo engine's side (L - R) / 2, this sample

	// (lot2012 filtres3) The pad's filter MODEL after its sound (Sound::model).
	core::OwnFilter own;
	// (29/12) Its drive and its fold, before or after that filter; its two envelopes (Sound::shape).
	core::shape::Dirt dirt;
	core::shape::Envs shapeEnv;
	// (lot 16) Its lines, its movers, its effect. All of it asleep while their depths are 0: the
	// sound of before, to the sample.
	PadFx fx;
	float fxMix = 0.f, mixStep = 0.f;  // heard: slid to what the knob and the movers ask, as the level is
	float panNow = 0.f, panStep = 0.f;  // what the movers add to PAN, slid too
	bool tailed = false;          // struck over the tail of its own effect: that one goes on
	float fed = 0.f;              // the last sample the effect was given
	float inClick = 0.f;          // the old sound fading out before the effect (`click`: after)
	CleanDrive cleaner;
	Halve halve;                  // the wave of a pad made since, at twice the rate
	float fmWas = 0.f;
	int edge = 144;               // the last 3 ms
	MoverRun run[kMovers];
	bool rings = false;           // the sound is over, its effect still has something to say
	int ringLeft = 0;             // for eight seconds at most, the last two fading out
	float ringGain = 1.f;
	bool glide = false;           // the pitch slides between two control points (a line, a mover)
	float hzStep = 0.f, bend = 1.f;  // bend: what the lines add to the notes BUBBLE and GLITCH drew
	double drawBeat = 0.0;        // beats since the strike, for a line on the tempo
	int drawN = 0;                // `n` then
	float drawnLevel = -1.f;      // smoothed, a line's level (-1: just struck)
	float moveLevel = -1.f;
	/// What the lines and the movers add at a control point.
	struct Moves {
		bool on = false;
		float semis = 0.f, tone = 0.f, level = 1.f, pan = 0.f, shape = 0.f, reso = 0.f, fm = 0.f, noise = 0.f, crush = 0.f, fxa = 0.f, fxb = 0.f, fxmix = 0.f;
	} mv;
	/// Samples until its end, as far as one knows: what the panel draws along.
	int bodySamples() const {
		if (snd.fam != F_SAMPLE || !(plan.to > plan.from + 1.0))
			return total;
		const double step = elastic ? headStep : static_cast<double>(hz / kFamBase[F_SAMPLE]) * takeRate * dt;
		return static_cast<int>(std::fmin(static_cast<double>(total), (plan.to - plan.from) / std::fmax(1e-3, step)));
	}
	double takeRate = 48000.0;        // the file's or the takes'
	/// STRETCH and FORMANT at a control point.
	void elasticControl() {
		if (!elastic && (snd.k[K_STRETCH] != 0.f || snd.k[K_FORM] != 0.f)) {
			elastic = true;
			reader.reset(hash32(snd.seed ^ order));
		}
		if (elastic) {
			headStep = takeRate * dt * std::exp2(-static_cast<double>(snd.k[K_STRETCH]));
			formStep = takeRate * dt * std::exp2(static_cast<double>(snd.k[K_FORM]) / 12.0);
		}
	}
	/// One sample of the take, volts. False: it is over, or there is none.
	bool sampleRead(float& tl, float& tr) {
		tl = tr = 0.f;
		if (!smp || !(plan.to > plan.from + 1.0))
			return false;
		const FileTake* f = nullptr;
		if (snd.slot >= kSmpSlots && ((f = smp->file(snd.slot)) == nullptr || f != taken))
			return false;  // its file went away
		const double speed = static_cast<double>(hz / kFamBase[F_SAMPLE]) * takeRate * dt;
		double step = speed;
		if (elastic) {
			static const pitchmap::Map none;
			step = headStep;
			if (f)
				reader.sample(*f, f->map, plan.from, plan.to, spos, speed, formStep, 2.0, 0.f, true, tl, tr);
			else {
				const pitchmap::Map* m = smp->files ? smp->files->takeMap(snd.slot, smp->slot[snd.slot].stamp) : nullptr;
				reader.sample(TakeView{smp, snd.slot, smp->slot[snd.slot].len, takeRate}, m ? *m : none, plan.from, plan.to, spos, speed, formStep, 2.0, 0.f, true, tl, tr);
			}
			const float v = f ? f->volt : kSmpVolt;
			tl *= v;
			tr *= v;
		}
		else if (f) {
			f->read(spos, tl, tr);
			tl *= f->volt;
			tr *= f->volt;
		}
		else
			smp->frame(snd.slot, spos, tl, tr);
		spos += plan.reverse ? -step : step;
		const double left = plan.reverse ? spos - plan.from : plan.to - spos;
		const float edge = static_cast<float>(left / (0.003 * sr));  // 3 ms to the end of the slice
		if (edge < 1.f) {
			tl *= edge > 0.f ? edge : 0.f;
			tr *= edge > 0.f ? edge : 0.f;
		}
		return edge > 0.f;
	}
	/// The note it plays now, Hz; 0: none to show (a noise, a take).
	float heardHz() const {
		if (snd.fam == F_SAMPLE || rings)
			return 0.f;
		return snd.fam == F_BUBBLE || snd.fam == F_GLITCH ? evHz : hz;
	}
	bool moving() const {
		for (int i = K_DPITCH; i <= K_MOVE2; i++)
			if (snd.k[i] != 0.f)
				return true;
		return false;
	}
	/// How far in the sound: LENGTH, or the take where it ends sooner.
	float progress() const {
		float p = static_cast<float>(n) / static_cast<float>(total);
		if (snd.fam == F_SAMPLE && plan.to > plan.from + 1.0) {
			const double w = plan.to - plan.from;
			p = std::fmax(p, static_cast<float>((plan.reverse ? plan.to - spos : spos - plan.from) / w));
		}
		return c01(p);
	}
	float drawnAt(int which, float p) const {
		const Drawn& d = snd.draw[which];
		if (d.cycle == 0)
			return d.at(p);
		const double turn = drawBeat / static_cast<double>(kDrawBeats[d.cycle]);
		return d.at(static_cast<float>(turn - std::floor(turn)));
	}
	void moves(float p) {
		mv = Moves();
		if (!moving())
			return;
		mv.on = true;
		if (snd.k[K_DPITCH] != 0.f)
			mv.semis = snd.k[K_DPITCH] * drawnAt(DR_PITCH, p);
		if (snd.k[K_DTONE] != 0.f)
			mv.tone = snd.k[K_DTONE] * drawnAt(DR_TONE, p);
		const float step = kControl * dt;
		for (int i = 0; i < kMovers; i++) {
			const float depth = snd.k[K_MOVE1 + i];
			if (depth == 0.f)
				continue;
			const Mover& m = snd.move[i];
			const float v = run[i].next(m, p, step, bpmNow), d = depth * v;
			switch (m.to) {
				case MT_PITCH: mv.semis += 24.f * d * std::fabs(depth); break;  // fine near 0: a vibrato, then two octaves
				case MT_TONE: mv.tone += 0.6f * d; break;
				case MT_LEVEL: mv.level *= 1.f - std::fabs(depth) * (0.5f - (depth < 0.f ? -0.5f : 0.5f) * v); break;
				case MT_PAN: mv.pan += d; break;
				case MT_SHAPE: mv.shape += 0.5f * d; break;
				case MT_RESO: mv.reso += 0.5f * d; break;
				case MT_FM: mv.fm += 0.5f * d; break;
				case MT_NOISE: mv.noise += 0.5f * d; break;
				case MT_CRUSH: mv.crush += 0.5f * d; break;
				case MT_FXA: mv.fxa += 0.5f * d; break;
				case MT_FXB: mv.fxb += 0.5f * d; break;
				case MT_FXMIX: mv.fxmix += 0.5f * d; break;
				default: break;
			}
		}
		r.tone = c01(r.tone + mv.tone);
		r.shape = c01(r.shape + mv.shape);
		r.reso = c01(r.reso + mv.reso);
		r.fm = c01(r.fm + mv.fm);
		r.noise = c01(r.noise + mv.noise);
		r.crush = c01(r.crush + mv.crush);
	}
	/// `now` on its way to `to`, `step` a sample until the next control point: what a mover does
	/// to PAN and to FX MIX does not jump. `once`: there at once (a sound that starts).
	static void slide(float& now, float& step, float to, bool once) {
		if (once)
			now = to;
		const float d = to - now;
		step = (std::fabs(d) < 1e-4f ? d : 0.4f * d) / kControl;
	}
	void slideOn() {
		fxMix += mixStep;
		panNow += panStep;
	}
	/// The family's level `e` under the line drawn (which takes its place) and the movers;
	/// `inside`: what the family does inside a sound (syllables, chops), kept.
	float movedLevel(float e, float inside, float p) {
		const float amount = c01(snd.k[K_DLEVEL]);
		if (amount > 0.f) {
			const float to = c01(drawnAt(DR_LEVEL, p));
			drawnLevel = drawnLevel < 0.f ? to : drawnLevel + (to - drawnLevel) * 0.4f;
			const float end = std::fmin(1.f, static_cast<float>(total - n) * dt / 0.003f);
			e += (drawnLevel * inside * end - e) * amount;
		}
		moveLevel = moveLevel < 0.f ? mv.level : moveLevel + (mv.level - moveLevel) * 0.4f;
		return e * moveLevel;
	}
	/// The voice (units of 5 V) onto the volts FILTER+'s cells are made for, and back.
	static constexpr float kOwnIn = 5.f, kOwnOut = 1.f / 5.f;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dt = 1.f / sr;
		edge = static_cast<int>(0.003f * sr) + 1;
		CleanDrive::tables();  // built here, not at the first DRIVE
		dc.set(sr);
		dcSide.set(sr);
		own.setSampleRate(sr);  // (lot2012 filtres3)
		fx.setSampleRate(sr);
	}
	/// (lot2012 filtres3) The model on the pad's sound: TONE = its cutoff (60 Hz at
	/// 0, 2.2 kHz at 0.6, 23.5 kHz at 1), RESO its resonance. ORIG: nothing.
	float modelFilter(float y) {
		own.step(snd.model < core::kOwnFilters ? snd.model : 0);
		float yo = y, yr = y;
		float pl = kOwnIn * y, pr = pl;
		own.plus(pl, pr, 1.6f + 8.6f * r.tone, r.reso, true, snd.fenv);  // (corrfiltres) + ENV
		own.blend(yo, yr, pl * kOwnOut, pr);
		return yo;
	}
	/// The strike: `g` the machine's controls.
	void strike(int padIndex, const Sound& s, float velocity, const float* g, uint32_t ord) {
		// The same pad struck again: what the far side has still to say stays in its line.
		const bool line = active && pad == padIndex && haasRight == ((hash32(s.seed) & 1u) != 0);
		lineLeft = line ? farDelay() : 0;
		// (lot 16) The effect starts with the sound; the pad struck again keeps its tail: the old sound
		// then fades out before the effect (what it says after is already in the tail).
		const int kind = s.k[K_FXMIX] > 0.f || movesFx(s) ? static_cast<int>(s.fx) : static_cast<int>(PX_OFF);
		tailed = line && !choking && over == 0 && kind != PX_OFF && kind == fx.kind && kind != PX_STUTTER;
		if (!tailed) {
			click = active ? last : 0.f;
			fed = 0.f;
		}
		inClick = fed;
		fx.strike(kind, tailed);
		if (tailed && ringGain < 1.f)
			fx.soften(ringGain);
		ringGain = 1.f;
		over = 0;
		rings = false;
		cleaner.reset();
		halve.reset();
		fmWas = 0.f;
		drawBeat = 0.0;
		drawN = 0;
		drawnLevel = moveLevel = -1.f;
		for (int i = 0; i < kMovers; i++)
			run[i].strike(s.move[i], hash32(s.seed ^ (ord * 0x9E3779B9u) ^ static_cast<uint32_t>(i * 7919)));
		active = true;
		pad = padIndex;
		layer = 0;
		wait = 0;
		order = ord;
		snd = s;
		volSemis = volPan = 0.f;
		vel = c01(velocity);
		press = 0.f;
		r = resolve(snd, g, vel, press);
		r.level *= evenGain = even && snd.fam < F_COUNT ? kFamEven[snd.fam] : 1.f;
		n = 0;
		total = static_cast<int>(r.len * sr) + 1;
		ctl = 0;
		env = env0 = env1 = envStep = 0.f;
		ph[0] = ph[1] = ph[2] = fmPh = 0.f;
		lfoPh = 0.f;
		noise = orage::Noise(hash32(s.seed ^ 0xA511E9B3u));
		rng = Rng(hash32(s.seed + 0x68E31DA4u));
		a.reset();
		b.reset();
		f1.reset();
		f2.reset();
		f3.reset();
		soft.reset();
		riser = orage::RiserExtra();
		evLeft = 0;
		evLen = 1;
		evKind = 0;
		evCount = 0;
		evHz = evPrevHz = r.f0;
		evAmp = 1.f;
		fA = fAt = 500.f;
		fB = fBt = 1500.f;
		syll = 1.f;
		crushHeld = 0.f;
		crushLeft = 0;
		choke = 1.f;
		choking = false;
		if (!tailed)
			panPh = unit01(hash32(s.seed * 7u + 3u));
		haasRight = (hash32(s.seed) & 1u) != 0;
		if (!line) {
			for (float& h : haas)
				h = 0.f;
			haasW = 0;
		}
		last = 0.f;
		side = 0.f;
		dcSide.reset();
		// (lot2012 filtres3) A new strike: the pad's model at once, from rest (no fade from the last pad's).
		own.reset();
		own.model = snd.model < core::kOwnFilters ? snd.model : 0;
		dirt.strike();  // (29/12)
		dirt.vel = vel;
		shapeEnv.reset();
		shapeEnv.strike(snd.shape, false, sr, false);
		if (snd.fam == F_SAMPLE && smp) {
			taken = smp->file(snd.slot);
			SampleSlot of;  // (lot 16) a file, one that is not read yet: silent
			if (snd.slot < kSmpSlots)
				of = smp->slot[snd.slot];
			else if (taken)
				of.len = taken->frames, of.head = taken->head;
			takeRate = taken ? taken->rate : smp->sr;
			elastic = false;
			plan = samplePlan(of, c01(snd.k[K_SHAPE]), c01(snd.k[K_RATE]), snd.k[K_CURVE], bpmNow, static_cast<float>(takeRate));
			if (taken && plan.reverse && sliceBeats(c01(snd.k[K_RATE])) <= 0.f && c01(snd.k[K_LENGTH]) < 0.999f)  // (lot 16) a file: START and LENGTH say which piece, turned round
				plan.to = std::fmin(plan.to, plan.from + r.len * takeRate * sampleSpeed(snd, r.f0));
			spos = plan.reverse ? plan.to - 1.0 : plan.from;
			if (c01(snd.k[K_LENGTH]) >= 0.999f) {  // (lot2012 epine2) LENGTH 100 %: the whole take (up to 8 s, slower if pitched down)
				r.len = snd.slot < kSmpSlots && snd.k[K_STRETCH] <= 0.f ? 4.f * kSmpMaxSec : 16.f * kFileMaxSec;  // (lot 16) a file, a take stretched: longer
				total = static_cast<int>(r.len * sr) + 1;
			}
		}
		if (hosted(snd.fam) && host) {
			hostIn(0.f);
			hin.hz = r.f0;
			host->strike(snd.fam, hin, s.seed);
		}
		control(g);
		env0 = 0.f;
	}
	/// (lot 0412) ÉPINE's knobs as a host takes them; `p` the progress.
	void hostIn(float p) {
		hin.f0 = r.f0;
		hin.tone = r.tone;
		hin.reso = r.reso;
		hin.shape = r.shape;
		hin.rate = c01(snd.k[K_RATE]);
		hin.rateHz = r.rate;
		hin.curve = r.curve;
		hin.fm = r.fm;
		hin.noise = r.noise;
		hin.len01 = c01(snd.k[K_LENGTH]);
		hin.lenSec = r.len;
		hin.sweep = r.sweep;
		hin.vel = vel;
		hin.press = press;
		hin.gate = p < hostDef(snd.fam).gate;
	}
	void cut5ms() { choking = true; }
	static bool movesFx(const Sound& s) {
		for (int i = 0; i < kMovers; i++)
			if (s.k[K_MOVE1 + i] != 0.f && s.move[i].to == MT_FXMIX)
				return true;
		return false;
	}
	/// (lot 16) At the control points: the effect's settings.
	void fxControl(bool once) {
		const float want = c01(snd.k[K_FXMIX] + mv.fxmix);
		const bool leaves = fx.kind == snd.fx && fxMix > 1e-3f;  // MIX at 0: it is let go once it is not heard
		const int kind = snd.fx < PX_COUNT && (want > 0.f || leaves || movesFx(snd)) ? static_cast<int>(snd.fx) : static_cast<int>(PX_OFF);
		if (kind != PX_OFF || fx.kind != PX_OFF)
			fx.control(kind, c01(snd.k[K_FXA] + mv.fxa), c01(snd.k[K_FXB] + mv.fxb), r.f0, bpmNow);
		slide(fxMix, mixStep, want, once || kind == PX_OFF);
	}
	/// Every kControl samples: the knobs again (the pressure, the machine's
	/// offsets move a sounding pad), the pitch, the filters, the level.
	void control(const float* g) {
		float lenWas = r.len;
		r = resolve(snd, g, vel, press, false);
		r.level *= evenGain;
		r.len = lenWas;  // the length is the strike's: the progress stays smooth
		shapeEnv.set(snd.shape, false, sr, kControl);  // (29/12) its filter's envelope moves TONE: the MODEL's cutoff, or the family's own filter
		if (shapeEnv.filtOn)
			r.tone = c01(r.tone + shapeEnv.octaves(snd.shape, kControl) / 8.6f);
		if (snd.model == 0 && snd.fenv != 0.f)  // its ENV on the family's own filter too (a MODEL has it in OwnFilter)
			r.tone = c01(r.tone + 0.35f * snd.fenv * std::fmin(1.f, env1));
		if (r.drive > 0.005f)
			driveTanh = std::tanh(1.f + 12.f * r.drive);  // (corr3) r moves here alone
		if (penvSemis != 0.f)  // (lot1512 sounddesign) the pitch envelope of MOD:PITCH (0 at rest: as before)
			r.f0 *= std::exp2(penvSemis / 12.f);
		float p = static_cast<float>(n) / static_cast<float>(total);
		float t = static_cast<float>(n) * dt;
		float e = 0.f;
		// (lot 16) The lines and the movers.
		drawBeat += static_cast<double>(n - drawN) / static_cast<double>(sr) * static_cast<double>(bpmNow > 1.f ? bpmNow : 120.f) / 60.0;
		drawN = n;
		const float pm = moving() ? progress() : p, hzWas = hz;
		moves(pm);
		const bool once = n == 0 && !tailed;
		slide(panNow, panStep, mv.pan, once);
		bend = 1.f;
		if (mv.semis != 0.f) {
			bend = std::exp2(clampf(mv.semis, -72.f, 72.f) / 12.f);
			if (snd.fam != F_BUBBLE && snd.fam != F_GLITCH)
				r.f0 *= bend;
		}
		fxControl(once);
		float inside = 1.f;  // the syllables, the chops: a drawn level keeps them
		const float sw = r.sweep, asw = std::fabs(sw);
		switch (snd.fam) {
			case F_ZAP: {
				float A = (1.5f + 5.5f * asw);
				float ex = 3.f * std::exp2(r.curve * 1.5f);
				float oct = sw >= 0.f ? A * std::pow(1.f - p, ex) : A * std::pow(p, 1.f / ex);
				hz = r.f0 * std::exp2(oct);
				cut = hz * (2.f + 30.f * r.tone);
				a.set(cut, 0.7f + 6.f * r.reso, sr);
				e = std::pow(1.f - p, 2.f);
				break;
			}
			case F_LASER: {
				float A = 1.f + 3.f * asw;
				float q = curved(p, r.curve);
				float oct = sw >= 0.f ? A * (1.f - q) : A * q;
				hz = r.f0 * std::exp2(oct);
				cut = hz * (1.5f + 10.f * r.tone);
				a.set(cut, 1.f + 12.f * r.reso, sr);
				e = std::pow(1.f - p, 1.5f);
				break;
			}
			case F_ACID: {
				float slide = sw * std::pow(std::fmax(0.f, 1.f - p / 0.4f), 2.f);
				hz = r.f0 * std::exp2(slide);
				float fenv = std::exp(-p * (3.5f + 4.f * (1.f - r.tone)));
				float wob = std::fabs(r.curve) * 1.5f * orage::fastSin01(wrap01(lfoPh));
				float base = 80.f * std::exp2(r.tone * 6.f);
				cut = base * std::exp2((0.6f + 0.4f * asw) * 5.f * fenv + wob);
				a.set(cut, 1.f + 18.f * r.reso, sr);
				b.set(cut * 1.1f, 0.7f, sr);
				e = p < 0.85f ? 1.f : (1.f - p) / 0.15f;
				break;
			}
			case F_BUBBLE: {
				hz = evHz * bend;
				a.set(1500.f + 9000.f * r.tone, 0.7f, sr);
				e = std::sqrt(std::fmax(0.f, 1.f - p));
				break;
			}
			case F_DROP: {
				float oct = (0.8f + 2.f * asw) * (sw >= 0.f ? 1.f : -1.f);
				float tau = 0.004f + 0.02f * (0.5f + 0.5f * r.curve);
				float t2 = evCount > 0 ? t - evAmp : t;  // the second drip restarts the leap
				float lp = 1.f - std::exp(-std::fmax(0.f, t2) / tau);
				hz = r.f0 * (evCount > 0 ? 1.3f : 1.f) * std::exp2(oct * lp);
				a.set(hz * 2.f, 1.f + 8.f * r.reso, sr);
				float d1 = std::exp(-6.f * p) * (1.f - p);
				e = evCount > 0 ? d1 + 0.5f * std::exp(-std::fmax(0.f, t2) * 18.f) * (1.f - p) : d1;
				break;
			}
			case F_RISE: {
				float q = curved(p, r.curve);
				float oct = (0.5f + 3.f * asw) * (sw >= 0.f ? q : -q);
				hz = r.f0 * std::exp2(oct);
				cut = 150.f * std::exp2(p * (3.f + 5.f * r.tone));
				a.set(cut, 1.f + 6.f * r.reso, sr);
				e = std::pow(p, 1.5f) * (p > 0.95f ? (1.f - p) / 0.05f : 1.f);
				break;
			}
			case F_FALL: {
				float q = curved(p, r.curve);
				float oct = (0.5f + 3.f * asw) * (sw >= 0.f ? -q : q);
				hz = r.f0 * std::exp2(oct);
				cut = 8000.f * std::exp2(-p * (3.f + 5.f * (1.f - r.tone)));
				a.set(cut, 1.f + 6.f * r.reso, sr);
				e = std::pow(1.f - p, 1.6f);
				break;
			}
			case F_IMPACT: {
				float tau = 0.01f + 0.06f * (0.5f + 0.5f * r.curve);
				hz = r.f0 * std::exp2((1.f + 3.f * asw) * std::exp(-t / tau));
				a.set(2000.f + 8000.f * r.tone, 0.8f, sr);
				e = std::exp(-p * 3.f) * (1.f - p);
				break;
			}
			case F_TAPE: {
				float h = 0.1f + 0.5f * (1.f - asw);
				float s = 1.f;
				if (p > h) {
					float u = (p - h) / (1.f - h);
					s = std::pow(1.f - u, 1.f + (0.5f + 0.5f * r.curve) * 2.f);
				}
				hz = r.f0 * s * (1.f + 0.004f * orage::fastSin01(wrap01(5.f * t)));
				cut = (500.f + 8000.f * r.tone) * std::pow(s, 1.5f) + 40.f;
				a.set(cut, 0.7f + 3.f * r.reso, sr);
				e = std::pow(s, 0.3f) * (p > 0.98f ? (1.f - p) / 0.02f : 1.f);
				break;
			}
			case F_ALIEN: {
				hz = r.f0 * std::exp2(sw * p + 0.08f * (evPrevHz / std::fmax(1.f, r.f0) - 1.f));
				fA += (fAt - fA) * 0.2f;
				fB += (fBt - fB) * 0.2f;
				float q = 4.f + 10.f * r.reso;
				f1.set(fA, q, sr);
				f2.set(fB, q, sr);
				e = (p > 0.9f ? (1.f - p) / 0.1f : 1.f) * syll;
				inside = syll;
				break;
			}
			case F_SIREN: {
				float depth = 0.1f + 1.4f * asw;
				float ph0 = wrap01(lfoPh);
				float lfo;
				if (r.curve < -0.33f)
					lfo = 1.f - ph0;
				else if (r.curve > 0.33f)
					lfo = ph0;
				else
					lfo = ph0 < 0.5f ? 2.f * ph0 : 2.f - 2.f * ph0;
				hz = r.f0 * std::exp2(depth * (sw >= 0.f ? lfo : -lfo));
				cut = 600.f + 9000.f * r.tone * (0.65f + 0.35f * lfo);
				a.set(cut, 0.7f + 4.f * r.reso, sr);
				e = (t < 0.005f ? t / 0.005f : 1.f) * (p > 0.9f ? (1.f - p) / 0.1f : 1.f);
				break;
			}
			case F_GLITCH: {
				hz = evHz * bend;
				a.set(evKind == 1 ? 1200.f + 6000.f * r.tone : 300.f + 12000.f * r.tone, 0.7f + 4.f * r.reso, sr);
				e = std::pow(1.f - p, 0.3f);
				break;
			}
			case F_VOX: {
				float slide = sw * 0.25f * std::fmax(0.f, 1.f - p / 0.3f);
				hz = r.f0 * std::exp2(slide + 0.025f * orage::fastSin01(wrap01(5.2f * t)) * r.shape);
				float vpos = c01(r.shape + r.sweep * 0.5f * p) * 4.f;
				int vi = static_cast<int>(vpos);
				vi = vi > 3 ? 3 : vi;
				float fr = vpos - vi;
				float q = 6.f + 10.f * r.reso;
				f1.set(kVowel[vi][0] + (kVowel[vi + 1][0] - kVowel[vi][0]) * fr, q, sr);
				f2.set(kVowel[vi][1] + (kVowel[vi + 1][1] - kVowel[vi][1]) * fr, q, sr);
				f3.set(kVowel[vi][2] + (kVowel[vi + 1][2] - kVowel[vi][2]) * fr, q * 1.3f, sr);
				soft.set(1200.f + 6000.f * r.tone, sr);
				float chopEnv = 1.f;
				if (r.rate > 3.f) {  // chopped: a gate every period, attack 3 ms, decay
					float per = 2.f / r.rate;
					float tc = std::fmod(t, per);
					chopEnv = (tc < 0.003f ? tc / 0.003f : std::exp(-(tc - 0.003f) * 6.f / per));
				}
				e = (t < 0.005f ? t / 0.005f : 1.f) * (p > 0.8f ? (1.f - p) / 0.2f : 1.f) * chopEnv;
				inside = chopEnv;
				break;
			}
			case F_CLAPS:  // (lot2012 epine2) the seven after SAMPLE: ÉPINE's own voices
			case F_CONGA:
			case F_CLAVE:
			case F_STAB:
			case F_BRUSH:
			case F_CYMBAL:
			case F_VINYL: e = handControl(p, t); break;
			default: {  // (lot 0412) a hosted family: its engine, ÉPINE's sweep and envelope around it
				const HostDef& hd = hostDef(snd.fam);
				float A = 3.f * asw;
				float q = curved(p, r.curve);
				float oct = sw >= 0.f ? A * (1.f - q) : -A * (1.f - q);  // falls onto the note from above, or rises onto it
				hz = r.f0 * std::exp2(oct);
				float at = t < 0.002f ? t / 0.002f : 1.f;
				switch (hd.env) {
					case HE_DECAY: e = at * std::pow(1.f - p, 1.5f); break;
					case HE_SWELL: e = std::fmin(1.f, p / 0.2f) * (p > 0.8f ? (1.f - p) / 0.2f : 1.f); break;
					default: e = at * (p > 0.85f ? (1.f - p) / 0.15f : 1.f); break;
				}
				if (snd.fam == F_SAMPLE) {  // its filter, left and right
					elasticControl();  // (lot 16)
					float cutHz = 80.f * std::exp2(8.f * r.tone);
					a.set(cutHz, 0.7f + 4.f * r.reso, sr);
					b.set(cutHz, 0.7f + 4.f * r.reso, sr);
				}
				if (host) {
					hostIn(p);
					hin.hz = hz;
					hin.bpm = bpmNow;
					host->control(hin);
				}
				break;
			}
		}
		if (mv.on)  // (lot 16)
			e = movedLevel(e, inside, pm);
		if (!(e >= 0.f))
			e = 0.f;
		glide = (mv.on || snd.clean) && n > 0;
		if (glide) {  // slid over the eight samples: a fast line does not step
			hzStep = (hz - hzWas) / kControl;
			hz = hzWas;
		}
		env0 = env1;
		env1 = e;
		envStep = (env1 - env0) / kControl;
		env = env0;
	}

	// --- (lot2012 epine2) CLAPS CONGA CLAVE STAB BRUSH SOFT CYM VINYL ---------------------------
	// The hits the jazzy, the classic and the groovy ask for, made by ÉPINE's own means (its
	// oscillators, noise and filters): SHAPE in quarters picks the kind (handKindOf), TONE
	// brightens, RESO sharpens the bands, SWEEP bends the strike onto the note (CURVE: how fast),
	// RATE the clap's spread, the shakes, the scratch's strokes, the crackle's density. Each
	// kind decays in its own time, LENGTH stretching it; the control envelope only opens it and
	// closes it at the end of LENGTH.
	int handKind() const { return handKindOf(r.shape); }
	/// Every kControl samples: the pitch, the filters; the level's frame.
	float handControl(float p, float t) {
		const int kind = handKind();
		const float tau = 0.008f + 0.04f * (0.5f + 0.5f * r.curve);
		hz = r.f0 * std::exp2(0.5f * r.sweep * std::exp(-t / tau));
		const float tone = r.tone, reso = r.reso, L = r.len;
		switch (snd.fam) {
			case F_CLAPS:
				if (kind == 0) {
					f1.set(hz * (0.8f + 0.8f * tone), 1.f + 3.f * reso, sr);
					f2.set(hz * 0.4f, 0.7f, sr);
				}
				else if (kind == 1)
					f1.set(hz * (2.f + tone), 2.f + 4.f * reso, sr);
				else if (kind == 2) {
					b.set(hz * (3.5f + 4.f * tone), 0.7f, sr);
					a.set(std::fmin(hz * 12.f, 16000.f), 0.7f, sr);
				}
				else {
					const float q = 6.f + 10.f * reso;
					f1.set(hz * 6.2f, q, sr);
					f2.set(hz * 8.1f, q, sr);
					f3.set(hz * 10.3f, q, sr);
					b.set(hz * 5.f, 0.7f, sr);
				}
				break;
			case F_CONGA:
				if (kind == 3)
					a.set(2500.f + 2000.f * tone, 0.9f, sr);
				else
					a.set(1200.f + 4000.f * tone, 1.2f, sr);
				break;
			case F_CLAVE:
				if (kind == 1)
					a.set(hz * 2.4f, 3.f, sr);
				else if (kind == 2)
					f1.set(hz * (0.9f + 0.4f * tone), 1.5f + 3.f * reso, sr);
				break;
			case F_STAB: {
				float cut;
				if (kind == 0) {
					const float fe = t < 0.025f ? t / 0.025f : std::exp(-(t - 0.025f) / (0.06f + 0.15f * L));
					cut = hz * (1.2f + (2.f + 10.f * tone) * fe);
				}
				else if (kind == 1)
					cut = 300.f + (2000.f + 8000.f * tone) * std::exp(-t / (0.08f + 0.2f * L));
				else if (kind == 2)
					cut = hz * (1.5f + (3.f + 10.f * tone) * std::exp(-t / (0.05f + 0.1f * L)));
				else
					cut = hz * (1.5f + (2.f + 8.f * tone) * std::exp(-t / (0.04f + 0.1f * L)));
				a.set(cut, 0.7f + 3.f * reso, sr);
				break;
			}
			case F_BRUSH:
				if (kind == 0)
					a.set(hz * (2.f + 3.f * tone) * (1.f + 0.35f * orage::fastSin01(wrap01(r.rate * 0.25f * t))), 0.8f + reso, sr);
				else if (kind == 1) {
					b.set(hz * (4.f + 4.f * tone), 0.6f, sr);
					a.set(hz * 2.5f, 0.9f, sr);
				}
				else if (kind == 2) {
					f1.set(hz * 0.5f, 14.f, sr);
					f2.set(hz * 0.5f * 3.4f * (0.8f + 0.5f * tone), 9.f, sr);
				}
				else
					a.set(hz * 1.8f, 2.f, sr);
				break;
			case F_CYMBAL:
				if (kind == 0) {
					b.set(hz * (6.f + 6.f * tone), 0.7f, sr);
					a.set(std::fmin(hz * 30.f, 16000.f), 0.7f, sr);
				}
				else if (kind == 1) {
					a.set(hz * (8.f + 8.f * tone), 0.6f, sr);
					b.set(hz * 4.f, 0.7f, sr);
				}
				else if (kind == 2)
					b.set(hz * (5.f + 5.f * tone), 0.7f, sr);
				break;
			case F_VINYL:
				if (kind == 0 || kind == 3) {
					a.set(1500.f + 3000.f * tone, 0.7f, sr);
					b.set(2500.f + 5000.f * tone, 0.6f, sr);
				}
				else if (kind == 1)
					f1.set(700.f + 1500.f * tone, 1.5f + 4.f * reso, sr);
				else
					a.set(400.f + (1500.f + 6000.f * tone) * (1.f - 0.7f * p), 0.8f + 2.f * reso, sr);
				break;
			default: break;
		}
		return (t < 0.001f ? t / 0.001f : 1.f) * (p > 0.97f ? (1.f - p) / 0.03f : 1.f);
	}
	/// One sample of the seven (before the trim of its kind).
	float handSample(float t) {
		const int kind = handKind();
		const float L = std::fmax(0.02f, r.len);
		const float p = static_cast<float>(n) / static_cast<float>(total);
		const float nz = noise.white();
		auto sine = [this](float& ph0, float f) {
			ph0 = wrap01(ph0 + clampf(f * dt, 0.f, 0.45f));
			return orage::fastSin01(ph0);
		};
		auto saw = [this](float& ph0, float f) {
			const float d = clampf(f * dt, 0.f, 0.45f);
			ph0 = wrap01(ph0 + d);
			return 2.f * ph0 - 1.f - orage::polyBlep(ph0, d);
		};
		auto sq = [this](float& ph0, float f) {
			const float d = clampf(f * dt, 0.f, 0.45f);
			ph0 = wrap01(ph0 + d);
			return pulseWave(ph0, d, 0.5f);
		};
		auto dec = [](float x, float tau) { return std::exp(-x / std::fmax(1e-4f, tau)); };
		auto att = [](float x, float a0) { return x < a0 ? x / a0 : 1.f; };
		float y = 0.f;
		switch (snd.fam) {
			case F_CLAPS:
				if (kind == 0) {  // the clap: three bursts a few ms apart (RATE spreads them), the room's tail
					const float sp = 0.006f + 0.008f * c01(snd.k[K_RATE]);
					const int bi = static_cast<int>(t / sp);
					const float env = bi < 3 ? dec(t - static_cast<float>(bi) * sp, 0.0032f) : 0.85f * dec(t - 3.f * sp, 0.12f * L + 0.01f);
					f1.process(nz);
					f2.process(nz);
					y = (1.6f * f1.bp + 0.4f * f2.bp) * env;
				}
				else if (kind == 1) {  // the finger snap: a bright crack, a short knock
					f1.process(nz);
					y = 1.4f * f1.bp * att(t, 0.0008f) * dec(t, 0.012f + 0.03f * L) + 0.6f * sine(ph[0], hz * 1.7f) * dec(t, 0.006f);
				}
				else if (kind == 2) {  // the shaker: high noise swelled in (CURVE: the attack), RATE the shakes
					const float a0 = 0.004f + 0.03f * (0.5f + 0.5f * r.curve);
					float env = t < a0 ? (t / a0) * (t / a0) : dec(t - a0, 0.25f * L + 0.01f);
					if (r.rate > 3.f) {
						const float per = 1.f / r.rate;
						if (t > per)
							env += 0.6f * dec(std::fmod(t, per), 0.03f) * dec(t, 0.5f * L + 0.02f);
					}
					b.process(nz);
					a.process(b.hp);
					y = 1.2f * a.lp * env * (0.55f + 0.45f * std::fabs(noise.white()));
				}
				else {  // the tambourine: the jingles ringing, their second rattle
					f1.process(nz);
					f2.process(nz);
					f3.process(nz);
					b.process(nz);
					const float jit = 1.f + 0.5f * dec(std::fabs(t - 0.011f), 0.004f);
					y = (0.35f * (f1.bp + f2.bp + f3.bp) + 0.5f * b.hp) * att(t, 0.001f) * dec(t, 0.3f * L + 0.02f) * jit;
				}
				break;
			case F_CONGA: {  // conga, bongo, timbale (the shell rings), cajon (a low thump, the wires)
				static const float kMul[4] = {1.f, 1.9f, 1.6f, 0.55f};
				static const float kTau[4] = {0.3f, 0.18f, 0.45f, 0.14f};
				const float f = hz * kMul[kind];
				float body;
				if (kind == 2)
					body = 0.55f * (sine(ph[0], f) + 0.5f * sine(ph[1], f * 1.47f) + 0.35f * sine(ph[2], f * 2.09f) + 0.25f * sine(fmPh, f * 2.56f));
				else
					body = sine(ph[0], f) + 0.22f * sine(ph[1], f * 1.59f) * dec(t, 0.05f) + 0.12f * sine(ph[2], f * 2.14f) * dec(t, 0.03f);
				a.process(nz);
				const float slap = kind == 3 ? 0.9f * dec(t, 0.05f * L + 0.01f) : (0.25f + 0.7f * r.tone) * (kind == 1 ? 1.2f : 1.f) * dec(t, 0.006f);
				y = body * att(t, 0.0006f) * dec(t, kTau[kind] * L + 0.015f) + a.bp * slap;
				break;
			}
			case F_CLAVE:
				if (kind == 0)  // the clave: one hard wooden mode
					y = 1.2f * sine(ph[0], hz * 3.1f) * att(t, 0.0003f) * dec(t, 0.025f + 0.08f * L);
				else if (kind == 1) {  // the wood block: two modes and the knock
					a.process(nz);
					y = (sine(ph[0], hz) * dec(t, 0.02f + 0.06f * L) + 0.5f * sine(ph[1], hz * 2.37f) * dec(t, 0.012f + 0.03f * L)) * att(t, 0.0004f)
					    + 0.5f * a.bp * dec(t, 0.002f);
				}
				else if (kind == 2) {  // the cowbell (808's): two squares, banded, a fast drop then the ring
					f1.process(sq(ph[0], hz * 0.68f) + sq(ph[1], hz));
					y = 0.8f * f1.bp * att(t, 0.0005f) * (0.65f * dec(t, 0.012f) + 0.35f * dec(t, 0.3f * L + 0.02f));
				}
				else {  // the agogo: a bright FM bell, its index falling (FM: how bright)
					const float idx = 0.5f + 2.5f * dec(t, 0.03f + 0.05f * L) * (0.4f + r.fm);
					fmPh = wrap01(fmPh + clampf(hz * 1.6f * 2.76f * dt, 0.f, 0.45f));
					ph[0] = wrap01(ph[0] + clampf(hz * 1.6f * dt, 0.f, 0.45f));
					y = orage::fastSin01(wrap01(ph[0] + 0.159f * idx * orage::fastSin01(fmPh))) * att(t, 0.0005f) * dec(t, 0.3f * L + 0.02f);
				}
				break;
			case F_STAB: {  // the filter's cutoff moves at control rate (handControl)
				float w, env;
				if (kind == 0) {  // brass: three saws a hair apart
					w = 0.4f * (saw(ph[0], hz) + saw(ph[1], hz * 1.006f) + saw(ph[2], hz * 0.994f));
					env = att(t, 0.008f) * dec(t, 0.6f * L + 0.02f);
				}
				else if (kind == 1) {  // the orchestra hit: the note, its fifth, the octaves, a burst
					w = 0.3f * (saw(ph[0], hz) + 0.8f * saw(ph[1], hz * 1.4983f) + 0.7f * saw(ph[2], hz * 2.f) + 0.9f * saw(fmPh, hz * 0.5f)) + 0.8f * nz * dec(t, 0.02f);
					env = att(t, 0.002f) * dec(t, 0.35f * L + 0.02f);
				}
				else if (kind == 2) {  // the strings' stab: bowed hard, short
					w = 0.4f * (saw(ph[0], hz) + saw(ph[1], hz * 1.004f) + 0.5f * saw(ph[2], hz * 2.002f));
					env = att(t, 0.004f) * dec(t, 0.22f * L + 0.015f);
				}
				else {  // the house chord: a minor seventh (or a major one, by the seed)
					const bool maj = ((snd.seed >> 3) & 1u) != 0;
					w = 0.3f * (saw(ph[0], hz) + saw(ph[1], hz * (maj ? 1.2599f : 1.1892f)) + saw(ph[2], hz * 1.4983f) + saw(fmPh, hz * (maj ? 1.8877f : 1.7818f)));
					env = att(t, 0.002f) * dec(t, 0.25f * L + 0.015f);
				}
				a.process(w);
				y = a.lp * env;
				break;
			}
			case F_BRUSH:
				if (kind == 0) {  // the brush's sweep across the head: swelled and swept
					a.process(nz);
					y = 1.6f * a.bp * std::pow(std::sin(kPi * c01(p)), 1.5f);
				}
				else if (kind == 1) {  // the brush tapped: a soft attack, a short wash
					b.process(nz);
					a.process(b.lp);
					y = (0.7f * b.lp + 0.6f * a.bp) * att(t, 0.004f) * dec(t, 0.04f + 0.2f * L) * (0.6f + 0.4f * std::fabs(noise.white()));
				}
				else if (kind == 2) {  // the rimshot: the rim's two modes, the stick's click
					const float exc = nz * dec(t, 0.0015f);
					f1.process(exc);
					f2.process(exc);
					y = 3.f * (1.6f * f1.bp + 1.1f * f2.bp + 0.3f * sq(ph[0], hz) * dec(t, 0.0015f)) * dec(t, 0.03f + 0.1f * L);
				}
				else {  // the cross stick: a woody knock on the rim
					a.process(nz);
					y = (sine(ph[0], hz * 1.2f) * dec(t, 0.015f + 0.03f * L) + 0.6f * sine(ph[1], hz * 0.38f) * dec(t, 0.025f + 0.04f * L)) * att(t, 0.0003f)
					    + 0.6f * a.bp * dec(t, 0.002f);
				}
				break;
			case F_CYMBAL: {
				// the metal: two pairs of squares ring-modulated (sums and differences, inharmonic)
				auto metal = [&]() { return 0.5f * (sq(ph[0], hz) * sq(ph[1], hz * 1.4826f) + sq(ph[2], hz * 1.8003f) * sq(fmPh, hz * 2.6304f)); };
				if (kind == 0) {  // the ride: the metal high-passed, its wash, the bell's ping
					b.process(metal() + 0.3f * nz);
					a.process(b.hp);
					y = (a.lp + 0.25f * sine(lfoPh, hz * 5.1f) * dec(t, 0.1f + 0.2f * L)) * att(t, 0.0008f) * dec(t, 0.45f * L + 0.03f);
				}
				else if (kind == 1) {  // the soft crash: a mallet, its slow bloom (CURVE: the bloom)
					a.process(0.6f * metal() + 0.6f * nz);
					b.process(a.bp);
					const float a0 = 0.02f + 0.06f * (0.5f + 0.5f * r.curve);
					y = 1.3f * b.hp * (t < a0 ? t / a0 : dec(t - a0, 0.45f * L + 0.03f));
				}
				else if (kind == 2) {  // the reverse cymbal: it grows to the end of LENGTH, then stops
					b.process(0.5f * metal() + 0.7f * nz);
					y = b.hp * std::pow(c01(p), 2.2f);
				}
				else {  // the triangle: three bright partials, long
					const float f = hz * 6.5f;
					y = 0.6f * (sine(ph[0], f) + 0.5f * sine(ph[1], f * 2.03f) + 0.3f * sine(ph[2], f * 3.17f)) * att(t, 0.0005f) * dec(t, 0.5f * L + 0.03f);
				}
				break;
			}
			case F_VINYL:
				if (kind == 0 || kind == 3) {  // the crackle; 3: a 78's surface (denser, the hum, the needle's drop)
					const float dens = (kind == 0 ? 4.f : 12.f) + 3.f * r.rate;  // clicks a second
					if (rng.uni() < dens * dt) {
						evAmp = rng.range(0.25f, 1.f) * (rng.chance(0.5f) ? 1.f : -1.f);
						evLeft = 1 + rng.in(0, static_cast<int>(0.0006f * sr));
					}
					const float click = evLeft > 0 ? evAmp : 0.f;
					if (evLeft > 0)
						evLeft--;
					a.process(click);
					b.process(nz);
					y = 1.5f * a.hp + (0.04f + 0.25f * r.noise) * b.lp;
					if (kind == 3)
						y += 0.1f * (sine(ph[0], 60.f) + 0.5f * sine(ph[1], 120.f)) + 0.8f * sine(ph[2], 70.f) * dec(t, 0.06f);
					y *= att(t, 0.01f);
				}
				else if (kind == 1) {  // the scratch: a record pushed back and forth (RATE: the strokes)
					const float v = std::fabs(std::cos(kTwoPi * (1.5f + 0.15f * r.rate) * t));
					f1.process(saw(ph[0], hz * 0.3f * (0.15f + 1.85f * v)) + 0.4f * nz);
					y = 1.2f * f1.bp * std::sqrt(v);
				}
				else {  // the spin back: wound backwards, faster and faster
					const float s = 1.f + 6.f * p * p;
					a.process(saw(ph[0], hz * 0.25f * s) + 0.7f * saw(ph[1], hz * 0.25f * s * 1.4983f) + 0.3f * nz);
					y = 0.7f * a.lp * (1.f - 0.3f * p);
				}
				break;
			default: break;
		}
		return std::isfinite(y) ? y : 0.f;
	}

	/// (lot 16) The wave of ÉPINE's own families at twice the rate, for the pads made since: the edges of
	/// a siren or a laser up there, the ring of the robot, folded back as a second sound going up.
	float cleanWave(float hzDt) {
		const float d = 0.5f * hzDt;
		float two[2];
		for (float& w : two) {
			ph[0] = wrap01(ph[0] + d);
			switch (snd.fam) {
				case F_ZAP: {
					static constexpr float kRatio[5] = {1.f, 1.5f, 2.f, 3.01f, 0.5f};
					float m = 0.f;
					if (r.fm > 0.001f) {
						fmPh = wrap01(fmPh + d * kRatio[snd.seed % 5u]);
						m = 0.159f * r.fm * 5.f * env * orage::fastSin01(fmPh);
					}
					const float step = std::fabs(d + m - fmWas);  // how fast it goes with its FM: what the edges need
					fmWas = m;
					w = morphWave(wrap01(ph[0] + m), clampf(step, 1e-5f, 0.45f), r.shape);
					break;
				}
				case F_LASER:
					w = morphWave(ph[0], d, 0.5f + 0.5f * r.shape);
					if (r.fm > 0.001f) {
						fmPh = wrap01(fmPh + d * 1.414f);
						w *= (1.f - r.fm) + r.fm * 1.6f * orage::fastSin01(fmPh);
					}
					break;
				case F_ACID:
					w = r.shape < 0.5f ? 2.f * ph[0] - 1.f - orage::polyBlep(ph[0], d) : pulseWave(ph[0], d, 0.5f);
					w = std::tanh(w * (1.f + 3.f * r.drive));
					break;
				case F_ALIEN:
					w = pulseWave(ph[0], d, 0.1f + 0.4f * r.shape);
					if (r.fm > 0.001f) {
						fmPh = wrap01(fmPh + d * 2.f);
						w *= (1.f - r.fm) + r.fm * 1.5f * orage::fastSin01(fmPh);
					}
					break;
				case F_SIREN: w = morphWave(ph[0], d, 0.66f + 0.34f * (1.f - r.shape)); break;
				case F_RISE: case F_FALL:
					ph[1] = wrap01(ph[1] + d * 1.006f);
					w = 0.6f * (morphWave(ph[0], d, 0.4f + 0.6f * r.shape) + morphWave(ph[1], d, 0.4f + 0.6f * r.shape));
					break;
				default: w = 2.f * ph[0] - 1.f - orage::polyBlep(ph[0], d); break;  // VOX
			}
		}
		return halve.next(two[0], two[1]);
	}
	/// One sample: adds the voice to `l`, `r` (volts) and its send to `sl`, `sr2`.
	void process(const float* g, float& l, float& rr, float& sl, float& sr2) {
		if (!active)
			return;
		if (over > 0) {
			last = 0.f;
			place(0.f, 0.f, l, rr, sl, sr2);
			if (--over == 0)
				active = false;
			return;
		}
		if (wait > 0) {  // (lot 0412) layer B waits its delay
			if (!choking)
				wait--;
			if (tailed && (inClick != 0.f || fx.ringing())) {  // (lot 16) the tail of its effect does not wait
				tailOnly(1.f, l, rr, sl, sr2);
				if (lineLeft > 0)
					lineLeft--;
				if (choke <= 0.f)
					active = false;
				return;
			}
			if (click != 0.f || lineLeft > 0) {  // the B of before fades out now, not at the end of the wait
				last = click;
				place(click, 0.f, l, rr, sl, sr2);
				clickFade(click);
				if (lineLeft > 0)
					lineLeft--;
			}
			else {
				last = 0.f;
				if (choking)
					active = false;
			}
			return;
		}
		if (rings) {  // (lot 16) the sound is over: its effect's tail
			ringOn(g, l, rr, sl, sr2);
			return;
		}
		if (ctl <= 0) {
			ctl = kControl;
			control(g);
		}
		ctl--;
		env += envStep;
		slideOn();
		if (glide)
			hz += hzStep;
		float t = static_cast<float>(n) * dt;
		float y = 0.f;
		const float hzDt = clampf(hz * dt, 0.f, 0.45f);
		switch (snd.fam) {
			case F_ZAP: {
				float m = 0.f, w = 0.f;
				if (snd.clean)
					w = cleanWave(hzDt);
				else
					ph[0] = wrap01(ph[0] + hzDt);
				if (r.fm > 0.001f && !snd.clean) {
					static const float kRatio[5] = {1.f, 1.5f, 2.f, 3.01f, 0.5f};
					float ratio = kRatio[snd.seed % 5u];
					fmPh = wrap01(fmPh + hzDt * ratio);
					m = r.fm * 5.f * env * orage::fastSin01(fmPh);
				}
				if (!snd.clean)
					w = morphWave(wrap01(ph[0] + 0.159f * m), hzDt, r.shape);
				float nz = noise.white() * (r.noise * (0.25f * env + std::exp(-t / 0.002f)));
				a.process((w + nz) * c01(t * 500.f));
				y = a.lp;
				break;
			}
			case F_LASER: {
				float w = snd.clean ? cleanWave(hzDt) : 0.f;
				if (!snd.clean) {
					ph[0] = wrap01(ph[0] + hzDt);
					w = morphWave(ph[0], hzDt, 0.5f + 0.5f * r.shape);
				}
				if (r.fm > 0.001f && !snd.clean) {
					fmPh = wrap01(fmPh + hzDt * 1.414f);
					w *= (1.f - r.fm) + r.fm * 1.6f * orage::fastSin01(fmPh);
				}
				w += noise.white() * r.noise * (0.3f + 0.9f * env * env);
				a.process(w);
				y = a.lp;
				break;
			}
			case F_ACID: {
				lfoPh += r.rate * dt;
				float w = snd.clean ? cleanWave(hzDt) : 0.f;
				if (!snd.clean) {
					ph[0] = wrap01(ph[0] + hzDt);
					w = r.shape < 0.5f ? 2.f * ph[0] - 1.f - orage::polyBlep(ph[0], hzDt) : pulseWave(ph[0], hzDt, 0.5f);
					w = std::tanh(w * (1.f + 3.f * r.drive));
				}
				a.process(w);
				b.process(a.lp);
				y = 1.4f * b.lp;
				break;
			}
			case F_BUBBLE: {
				if (evLeft <= 0) {  // the next bubble
					int count = 1 + static_cast<int>(std::lround(r.rate / 4.f));
					float gap = r.len / static_cast<float>(count) * rng.range(0.4f, 1.4f);
					evLen = static_cast<int>(sr * gap) + 1;
					evLeft = evLen;
					evPrevHz = r.f0 * std::exp2(r.spread * 1.5f * rng.bi() + 0.5f * rng.bi());
					evAmp = rng.range(0.55f, 1.f);
					evCount++;
				}
				float tb = static_cast<float>(evLen - evLeft) * dt;
				float d = 0.015f + 0.06f * (1.f - r.tone);
				float up = (0.6f + 1.2f * std::fabs(r.sweep)) * curved(std::fmin(1.f, tb / d), r.curve) * (r.sweep >= 0.f ? 1.f : -1.f);
				evHz = evPrevHz * std::exp2(up);
				if (bend != 1.f)
					evHz *= bend;
				ph[0] = wrap01(ph[0] + clampf(evHz * dt, 0.f, 0.45f));
				float be = tb < 0.001f ? tb / 0.001f : std::exp(-(tb - 0.001f) / (0.38f * d));
				float w = orage::fastSin01(ph[0]);
				w += r.shape * 0.3f * w * w * w;
				a.process(w * be * evAmp);
				y = 1.15f * a.lp;
				evLeft--;
				break;
			}
			case F_DROP: {
				if (evCount == 0 && r.rate > 2.f) {
					float when = 0.08f + 0.4f * (1.f - c01((r.rate - 2.f) / 38.f));
					if (t >= when) {
						evCount = 1;
						evAmp = t;
					}
				}
				ph[0] = wrap01(ph[0] + hzDt);
				float w = orage::fastSin01(ph[0]);
				w += r.shape * 0.25f * orage::fastSin01(wrap01(2.f * ph[0]));
				a.process(w);
				y = w * (1.f - 0.5f * r.tone) + a.bp * 0.6f * r.tone;
				break;
			}
			case F_RISE:
			case F_FALL: {
				bool rise = snd.fam == F_RISE;
				float p = static_cast<float>(n) / static_cast<float>(total);
				float tone = 0.f;
				if (r.shape > 0.75f) {
					float yl = 0.f, yr = 0.f;
					if (rise)
						orage::shepardSample(riser, p, (1.f + 3.f * std::fabs(r.sweep)) * (r.sweep >= 0.f ? 1.f : -1.f), 0, 0.1f, sr, yl, yr);
					else
						orage::whooshSample(riser, p, r.tone, noise.white(), noise.white(), sr, yl, yr);
					tone = 0.5f * (yl + yr);
				}
				else if (snd.clean)
					tone = cleanWave(hzDt);
				else {
					ph[0] = wrap01(ph[0] + hzDt);
					ph[1] = wrap01(ph[1] + hzDt * 1.006f);
					tone = 0.6f * (morphWave(ph[0], hzDt, 0.4f + 0.6f * r.shape) + morphWave(ph[1], hzDt, 0.4f + 0.6f * r.shape));
				}
				float nz = noise.white();
				a.process(nz);
				float nmix = rise ? a.bp * 2.2f : a.lp * 1.4f;
				y = nmix * r.noise + tone * (1.f - (rise ? 0.75f : 0.78f) * r.noise);
				break;
			}
			case F_IMPACT: {
				ph[0] = wrap01(ph[0] + hzDt);
				float boom = orage::fastSin01(ph[0]);
				float crackEnv = 0.75f * std::exp(-t / 0.038f);
				float nz = noise.white() * crackEnv * r.noise * 2.f;
				a.process(nz);
				float metal = 0.f;
				if (r.shape > 0.01f) {
					fmPh = wrap01(fmPh + clampf(hz * 2.76f * 3.f * dt, 0.f, 0.45f));
					metal = r.shape * 0.5f * orage::fastSin01(fmPh) * std::exp(-t / 0.12f);
				}
				float click = std::exp(-t / 0.0015f) * 0.6f;
				y = std::tanh((boom + a.lp + metal + click) * (1.f + 3.f * r.drive));
				break;
			}
			case F_TAPE: {
				static const float kChord[3][3] = {{1.f, 1.007f, 0.497f}, {1.f, 1.4983f, 2.f}, {1.f, 1.1892f, 1.4983f}};
				int ci = r.shape < 0.33f ? 0 : (r.shape < 0.66f ? 1 : 2);
				float w = 0.f;
				for (int k = 0; k < 3; k++) {
					float d = clampf(hz * kChord[ci][k] * dt, 0.f, 0.45f);
					ph[k] = wrap01(ph[k] + d);
					w += 2.f * ph[k] - 1.f - orage::polyBlep(ph[k], d);
				}
				a.process(0.45f * w);
				y = a.lp;
				break;
			}
			case F_ALIEN: {
				if (evLeft <= 0) {  // a new syllable: a vowel, a pitch, a length
					float per = 1.f / std::fmax(0.5f, r.rate);
					evLen = static_cast<int>(sr * per * rng.range(0.6f, 1.4f)) + 1;
					evLeft = evLen;
					fAt = rng.range(250.f, 900.f);
					fBt = rng.range(700.f, 2600.f) * (0.7f + 0.6f * r.tone);
					evPrevHz = r.f0 * std::exp2(0.5f * rng.bi());
				}
				float sp = 1.f - static_cast<float>(evLeft) / static_cast<float>(evLen);
				if (ctl <= 0)  // (corr3) the sample the next control point reads
					syll = std::sqrt(std::fmax(0.f, std::sin(kPi * sp)));
				float w = snd.clean ? cleanWave(hzDt) : 0.f;
				if (!snd.clean) {
					ph[0] = wrap01(ph[0] + hzDt);
					w = pulseWave(ph[0], hzDt, 0.1f + 0.4f * r.shape);
				}
				if (r.fm > 0.001f && !snd.clean) {
					fmPh = wrap01(fmPh + hzDt * 2.f);
					w *= (1.f - r.fm) + r.fm * 1.5f * orage::fastSin01(fmPh);
				}
				w += noise.white() * r.noise * 0.4f;
				f1.process(w);
				f2.process(w);
				y = 1.28f * (f1.bp + 0.53f * f2.bp);
				evLeft--;
				break;
			}
			case F_SIREN: {
				lfoPh += r.rate * 0.25f * dt;
				float w = snd.clean ? cleanWave(hzDt) : 0.f;
				if (!snd.clean) {
					ph[0] = wrap01(ph[0] + hzDt);
					w = morphWave(ph[0], hzDt, 0.66f + 0.34f * (1.f - r.shape));
				}
				a.process(w);
				y = a.lp;
				break;
			}
			case F_GLITCH: {
				if (evLeft <= 0) {  // the next fragment
					float per = 1.f / std::fmax(0.5f, r.rate * 2.f);
					evLen = static_cast<int>(sr * per * rng.range(0.3f, 1.f)) + 1;
					evLeft = evLen;
					float u = rng.uni();
					int prev = evKind;
					if (evCount > 0 && u < 0.3f)
						evKind = prev;  // a repeat: the same fragment again
					else if (u < 0.3f + 0.25f * (1.f - r.noise))
						evKind = 0;  // a tone
					else if (u < 0.85f)
						evKind = 1;  // noise
					else
						evKind = 3;  // a gap
					if (evKind == 0 && !(evCount > 0 && u < 0.3f))
						evPrevHz = r.f0 * std::exp2(rng.range(-1.f, 2.f));
					evPrevHz *= std::exp2(r.sweep * 2.f / 12.f);
					evHz = evPrevHz;
					evAmp = rng.range(0.6f, 1.f);
					ph[0] = 0.f;
					evCount++;
				}
				int pos = evLen - evLeft;
				int ramp = static_cast<int>(0.001f * sr) + 1;
				float gate = pos < ramp ? static_cast<float>(pos) / ramp : (evLeft < ramp ? static_cast<float>(evLeft) / ramp : 1.f);
				// Release each fragment before the next gate, even on a repeat.
				gate *= c01(6.f * static_cast<float>(evLeft) / evLen);
				float w = 0.f;
				if (evKind == 0) {
					ph[0] = wrap01(ph[0] + hzDt);
					w = pulseWave(ph[0], hzDt, 0.5f);
				}
				else if (evKind == 1)
					w = noise.white();
				a.process(w);
				y = (evKind == 1 ? a.bp * 1.6f : a.lp) * gate * evAmp;
				evLeft--;
				break;
			}
			case F_VOX: {
				float glot = snd.clean ? cleanWave(hzDt) : 0.f;
				if (!snd.clean) {
					ph[0] = wrap01(ph[0] + hzDt);
					glot = 2.f * ph[0] - 1.f - orage::polyBlep(ph[0], hzDt);
				}
				glot = soft.lp(glot);
				float in = glot + noise.white() * r.noise * 0.5f;
				f1.process(in);
				f2.process(in);
				f3.process(in);
				y = 2.f * (f1.bp + 0.48f * f2.bp + 0.18f * f3.bp);
				break;
			}
			case F_SAMPLE: {  // (lot 0412) a take of another machine
				float tl = 0.f, tr = 0.f;
				if (!sampleRead(tl, tr))
					n = total - 1;  // its end, or an empty slot: over at once
				a.process(tl);
				b.process(tr);
				y = 0.5f * (a.lp + b.lp) * 0.2f;  // volts into ÉPINE's units
				side = 0.5f * (a.lp - b.lp) * 0.2f;
				if (!std::isfinite(y) || !std::isfinite(side))
					y = side = 0.f;
				break;
			}
			case F_CLAPS:  // (lot2012 epine2)
			case F_CONGA:
			case F_CLAVE:
			case F_STAB:
			case F_BRUSH:
			case F_CYMBAL:
			case F_VINYL: y = handSample(t) * kHandTrim[snd.fam - F_HANDS][handKindOf(r.shape)]; break;
			default: {  // (lot 0412) a hosted family
				if (host)
					host->process(hin, y, side);
				y *= 0.2f;  // the engines' volts into ÉPINE's units (1 = kOutVolts)
				side *= 0.2f;
				if (!std::isfinite(y) || !std::isfinite(side))
					y = side = 0.f;
				break;
			}
		}
		y *= env;
		// DRIVE (peak kept), CRUSH, DC.
		if (r.drive > 0.005f && snd.fam != F_ACID && snd.fam != F_IMPACT) {
			float gd = 1.f + 12.f * r.drive;
			y = (snd.clean ? cleaner.process(y, gd) : std::tanh(gd * y)) / driveTanh;
		}
		if (r.crush > 0.01f) {
			int hold = 1 + static_cast<int>(r.crush * r.crush * 30.f);
			if (--crushLeft <= 0) {
				crushLeft = hold;
				float q = std::exp2(16.f - 13.f * r.crush);
				crushHeld = std::round(y * q) / q;
			}
			y = crushHeld;
		}
		y = dc.process(y);
		if (snd.clean && total - n < edge)  // what the DC filter still holds at the end of a low sound was cut dry
			y *= static_cast<float>(total - n) / static_cast<float>(edge);
		dirt.before1(y, snd.shape, sr, 1.f);  // (29/12)
		if (snd.model != 0 || own.needPlus())
			y = modelFilter(y);  // (lot2012 filtres3) the pad's filter MODEL
		dirt.after1(y, snd.shape, sr, 1.f);
		if ((snd.shape.v[core::shape::SH_DRIVE] > 0.f || snd.shape.folds()) && total - n < edge)  // what they still hold at the end is not cut dry
			y *= static_cast<float>(total - n) / static_cast<float>(edge);
		if (shapeEnv.vol.on) {
			const float gv = shapeEnv.volume();
			y *= gv;
			side *= gv;
		}
		const float velAmp = 0.25f + 0.75f * vel * vel;
		float wide = 0.f;
		const bool insert = fx.kind != PX_OFF;
		if (insert) {  // (lot 16) its own effect: it takes the engine's width too
			const float k = kFamGain[snd.fam < F_COUNT ? snd.fam : 0] * velAmp;  // every family at one level in it; a tail keeps the velocity of its hit
			wide = side * env * k;
			side = 0.f;
			y = y * k + inClick;
			clickFade(inClick);
			fed = std::isfinite(y) ? y : 0.f;
			fx.process(y, wide, fxMix);
		}
		if (choking) {
			choke -= dt / 0.005f;
			if (choke <= 0.f) {
				choke = 0.f;
				finish();
			}
		}
		float out = insert ? y * r.level * choke : y * kFamGain[snd.fam < F_COUNT ? snd.fam : 0] * velAmp * r.level * choke;
		if (!std::isfinite(out))
			out = 0.f;
		if (click != 0.f) {
			out += click;
			clickFade(click);
		}
		last = out;
		float sd = 0.f;
		if (side != 0.f) {  // (lot 0412) a stereo engine's width, beside the pan
			sd = dcSide.process(side * env) * kFamGain[snd.fam < F_COUNT ? snd.fam : 0] * velAmp * r.level * choke * kOutVolts;
			if (!std::isfinite(sd))
				sd = 0.f;
		}
		if (wide != 0.f)
			sd += wide * r.level * choke * kOutVolts;
		place(out, sd, l, rr, sl, sr2);
		n++;
		if (n >= total && active && over == 0) {
			if (fx.kind != PX_OFF && fx.ringing() && !choking) {
				rings = true;
				env = 0.f;
				ringLeft = static_cast<int>(8.f * sr);
			}
			else
				finish();
		}
	}
	/// (lot 16) One sample of the effect alone, with the level, the place and the sends of the pad.
	void tailOnly(float gain, float& l, float& rr, float& sl, float& sr2) {
		float y = inClick, wide = 0.f;
		clickFade(inClick);
		fed = y;
		if (fx.kind != PX_OFF)
			fx.process(y, wide, fxMix);
		if (choking)
			choke = std::fmax(0.f, choke - dt / 0.005f);
		const float k = r.level * choke * gain;
		float out = y * k;
		if (!std::isfinite(out))
			out = 0.f;
		if (click != 0.f) {
			out += click;
			clickFade(click);
		}
		last = out;
		place(out, wide * k * kOutVolts, l, rr, sl, sr2);
	}
	/// The sound is over, its effect is not. The movers stay where they were.
	void ringOn(const float* g, float& l, float& rr, float& sl, float& sr2) {
		if (ctl <= 0) {
			ctl = kControl;
			const float lenWas = r.len;
			r = resolve(snd, g, vel, press, false);
			r.level *= evenGain;
			r.len = lenWas;
			slide(panNow, panStep, mv.pan, false);
			fxControl(false);
		}
		ctl--;
		slideOn();
		ringGain = std::fmin(1.f, static_cast<float>(ringLeft) / (2.f * sr));
		ringGain *= ringGain;
		tailOnly(ringGain, l, rr, sl, sr2);
		if (fx.kind == PX_OFF || !fx.ringing() || choke <= 0.f || --ringLeft <= 0) {
			rings = false;
			finish();
		}
	}
	void clickFade(float& c) const {
		c *= 1.f - dt / 0.002f;
		if (std::fabs(c) < 1e-5f)
			c = 0.f;
	}
	/// The far side's delay (SPREAD), samples.
	int farDelay() const {
		const int d = static_cast<int>(r.spread * 0.006f * sr);
		return d >= kHaas ? kHaas - 1 : d;
	}
	/// The voice is over: its far side says its last samples (6 ms at most), nothing else runs.
	void finish() {
		over = farDelay();
		active = over > 0;
	}
	/// PAN and SPREAD: the sound wanders, its far side late; `sd` a stereo engine's width.
	void place(float out, float sd, float& l, float& rr, float& sl, float& sr2) {
		panPh = wrap01(panPh + (0.3f + 2.f * r.spread) * dt);
		float pan = cbi((panNow != 0.f ? cbi(r.pan + panNow) : r.pan) + r.spread * 0.8f * orage::fastSin01(panPh));
		float gl = std::cos(0.25f * kPi * (1.f + pan)), gr = std::sin(0.25f * kPi * (1.f + pan));
		haas[haasW] = out;
		float late = haas[(haasW - farDelay()) & (kHaas - 1)];
		haasW = (haasW + 1) & (kHaas - 1);
		float lo = haasRight ? out : late, ro = haasRight ? late : out;
		float vl = kOutVolts * 1.41f * gl * lo + sd, vr = kOutVolts * 1.41f * gr * ro - sd;
		l += vl;
		rr += vr;
		sl += vl * r.space;
		sr2 += vr * r.space;
	}
};

/// The machine's space: an echo on the tempo (ping-pong, damped) into a
/// reverb of four lines (Householder, as SPORE's SPACE), stereo out.
struct Space {
	float sr = 48000.f, dt = 1.f / 48000.f;
	orage::Line el, er;           // the echo, left and right
	static constexpr int kLines = 4;
	orage::Line rv[kLines];
	int rvLen[kLines] = {};
	float rvLp[kLines] = {};
	float eLpL = 0.f, eLpR = 0.f;
	float eTime = 12000.f;        // samples, glided
	float sizeNow = 0.f;          // (corr3) SIZE as the lines read it, glided (0: taken at once)
	int fadeLeft = 0, fadeLen = 1;  // (corr3) cut(): the space fades out, then it is empty
	float quiet = 10.f;           // seconds the space has been silent
	bool idle = true;
	Halls halls;                  // (lot 16) the kinds after ORIG
	int kind = SPK_ORIG;          // the one that sounds: another asked, it goes in 20 ms and the other opens
	float kindGain = 1.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dt = 1.f / sr;
		halls.setSampleRate(sr);
		el.alloc(static_cast<int>(sr * 3.2f));
		er.alloc(static_cast<int>(sr * 3.2f));
		static const float kMs[kLines] = {31.3f, 37.9f, 43.1f, 49.7f};
		for (int i = 0; i < kLines; i++) {
			rvLen[i] = static_cast<int>(sr * kMs[i] * 0.001f);
			rv[i].alloc(static_cast<int>(rvLen[i] * 2.2f) + 8);
		}
		reset();
	}
	void reset() {
		el.clear();
		er.clear();
		for (auto& l : rv)
			l.clear();
		for (float& z : rvLp)
			z = 0.f;
		eLpL = eLpR = 0.f;
		quiet = 10.f;
		idle = true;
		fadeLeft = 0;
		halls.rest();
		kindGain = 1.f;
	}
	/// (corr3) Emptied in 10 ms, without a click (Stop again).
	void cut() {
		if (!idle)
			fadeLeft = fadeLen = static_cast<int>(sr * 0.01f) + 1;
	}
	/// `inL`, `inR` the sends (volts); `g` the machine's controls; adds the wet to `l`, `r`.
	void process(float inL, float inR, const float* g, float bpm, float energyBoost, float& l, float& r) {
		bool in = std::fabs(inL) + std::fabs(inR) > 1e-7f;
		if (idle)
			kind = static_cast<int>(clampf(std::round(g[P_SPACE]), 0.f, SPK_COUNT - 1));  // (lot 16) nothing sounds: at once
		if (in) {
			if (idle)
				sizeNow = 0.f;
			idle = false;
			quiet = 0.f;
		}
		if (idle)
			return;
		float beats = kEchoBeats[static_cast<int>(clampf(std::round(g[P_ETIME]), 0.f, ET_COUNT - 1))];
		float target = clampf(beats * 60.f / (bpm > 20.f ? bpm : 120.f) * sr, 16.f, sr * 3.f);
		eTime += (target - eTime) * 0.0005f;
		float fb = clampf(g[P_EFB], 0.f, 0.95f);
		float echo = c01(g[P_ECHO]);
		float ol = el.tap(eTime), orr = er.tap(eTime);
		const float dampA = 0.35f;
		eLpL += (ol - eLpL) * dampA;
		eLpR += (orr - eLpR) * dampA;
		float mono = 0.5f * (inL + inR);
		el.push(mono * echo + fb * eLpR);  // ping-pong: left takes the right's return
		er.push(fb * eLpL);
		const int asked = static_cast<int>(clampf(std::round(g[P_SPACE]), 0.f, SPK_COUNT - 1));
		if (asked != kind) {  // (lot 16)
			kindGain -= dt / 0.02f;
			if (kindGain <= 0.f) {
				kind = asked;
				kindGain = 0.f;
				halls.rest();
				for (auto& l0 : rv)
					l0.clear();
				for (float& z : rvLp)
					z = 0.f;
			}
		}
		else if (kindGain < 1.f)
			kindGain = std::fmin(1.f, kindGain + dt / 0.02f);
		// The reverb, fed by the dry sends and the echo.
		const float sizeTo = 0.6f + 0.9f * c01(g[P_SIZE]);
		if (sizeNow <= 0.f || std::fabs(sizeTo - sizeNow) < 1e-6f)
			sizeNow = sizeTo;
		else
			sizeNow += (sizeTo - sizeNow) * 0.0005f;  // (corr3) glided, as the echo's time: no click
		const float size = sizeNow;
		float decay = clampf(0.55f + 0.42f * c01(g[P_DECAY] + 0.3f * energyBoost), 0.f, 0.97f);
		float damp = 0.15f + 0.6f * c01(g[P_DAMP]);
		float rl, rrv;
		if (kind == SPK_ORIG) {
			float o[kLines];
			for (int i = 0; i < kLines; i++) {
				float v = rv[i].tap(static_cast<float>(rvLen[i]) * size);
				rvLp[i] += (v - rvLp[i]) * (1.f - damp);
				o[i] = rvLp[i];
			}
			float sum = 0.5f * (o[0] + o[1] + o[2] + o[3]);
			float feed = 0.25f * (mono + 0.6f * (eLpL + eLpR));
			for (int i = 0; i < kLines; i++)
				rv[i].push(decay * (o[i] - sum) + feed);
			rl = 0.9f * (o[0] + o[2]), rrv = 0.9f * (o[1] + o[3]);
		}
		else
			halls.process(kind - 1, inL + 0.6f * eLpL, inR + 0.6f * eLpR, c01(g[P_SIZE]), c01(g[P_DECAY] + 0.3f * energyBoost), c01(g[P_DAMP]), rl, rrv);
		if (kindGain != 1.f)
			rl *= kindGain, rrv *= kindGain;
		float w = c01(g[P_WIDTH]);
		float mid = 0.5f * (rl + rrv);
		rl = mid + (rl - mid) * w;
		rrv = mid + (rrv - mid) * w;
		float wl = rl + eLpL * echo, wr = rrv + eLpR * echo;
		if (!std::isfinite(wl + wr)) {
			reset();
			return;
		}
		if (fadeLeft > 0) {  // (corr3) cut()
			const float k = static_cast<float>(--fadeLeft) / static_cast<float>(fadeLen);
			l += wl * k;
			r += wr * k;
			if (fadeLeft == 0)
				reset();
			return;
		}
		l += wl;
		r += wr;
		if (!in && std::fabs(wl) + std::fabs(wr) < 2e-5f) {
			quiet += dt;
			// The echo waits in its line, unheard, for as long as its time.
			if (quiet > (echo > 0.f ? std::fmax(0.5f, eTime * dt + 0.02f) : 0.5f)) {
				idle = true;
				reset();
			}
		}
		else if (!in)
			quiet = 0.f;
	}
};

/// The voices and the space: what the surface plays.
struct Engine {
	PadRack padRack;
	float penvSemis = 0.f;  // (lot1512 sounddesign) MOD:PITCH, semitones (PushEpine sets it)
	Voice voice[kVoices];
	Space space;
	float sr = 48000.f;
	uint32_t order = 0;
	float envSum = 0.f;           // the voices' levels, summed (CV OUT, the panel)
	float bpmNow = 120.f;         // Core's tempo at the last sample (a BURST's first gap)
	float trim = 1.f;             // (lot 0812I, niveaux) the kit's trim as heard (Surface glides it), after the Master
	// (corr2 rythme, R15, D3) No DC out of ÉPINE: a voice's own blocker (10 Hz) stops with the
	// voice, its tail's half cut off (HI-TECH n° 3 0.029 V, GOA n° 4, HARDCORE n° 1 over 0.01 V);
	// the mix after the space high-passed at 5 Hz (-0.1 dB at 30 Hz).
	float dcX[2] = {}, dcY[2] = {}, dcR = 0.f, dcSr = 0.f;
	// (lot 0412) The engines of the hosted families, one set a voice: made here,
	// never on the audio thread (the Engine is made with the module).
	std::unique_ptr<Hosts[]> hosts;
	Sampler sampler;              // (lot 0412) the takes of the other machines
	Trace trace[kPads];           // (lot 16) the panel's pictures; layer A's voice draws them
	Tracer pen[kVoices];
	/// After voice `i`'s sample.
	void draw(int i) {
		const Voice& v = voice[i];
		Tracer& t = pen[i];
		if (!v.active || v.layer != 0 || v.pad < 0 || v.pad >= kPads) {
			t.stop(!v.active && !v.choking);
			return;
		}
		if (!t.to || t.order != v.order) {
			t.stop(false);
			t.start(trace[v.pad], v.order, v.bodySamples(), sr);
		}
		t.feed(v.last, v.heardHz());
	}

	Engine() : hosts(new Hosts[kVoices]) {
		for (int i = 0; i < kVoices; i++) {
			voice[i].host = &hosts[i];
			voice[i].smp = &sampler;
		}
	}
	Engine(const Engine&) = delete;
	Engine& operator=(const Engine&) = delete;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		for (Voice& v : voice)
			v.setSampleRate(sr);
		for (int i = 0; i < kVoices; i++)
			hosts[i].setSampleRate(sr);
		sampler.setSampleRate(sr);
		space.setSampleRate(sr);
	}
	void reset() {
		padRack.cut(true);
		for (Voice& v : voice)
			v.active = false;
		for (Volley& b : volley)
			b.pad = -1;
		for (Tracer& t : pen)
			t.stop(false);
		space.reset();
	}
	/// (corr3) The BURSTS on their way stop there; what sounds ends as it would.
	void volleyStop() {
		for (Volley& b : volley)
			b.pad = -1;
	}
	/// (corr3) Silence without a click: the voices in 5 ms, the space in 10 (Stop again).
	void silence() {
		padRack.cut(false);
		volleyStop();
		for (Voice& v : voice)
			if (v.active)
				v.cut5ms();
		space.cut();
	}
	/// (lot 2512, machines) A pad's BURST on its way: the hits after the first.
	struct Volley {
		int pad = -1, next = 0;  // the hit that comes
		float wait = 0.f;        // samples before it
		float vel = 0.f;
		bool choke = false;
		Sound s;
	};
	static constexpr int kVolleys = 6;
	Volley volley[kVolleys];
	void volleyStart(int pad, const Sound& s, float vel, bool choke, float bpm) {
		int at = -1;
		for (int i = 0; i < kVolleys; i++) {
			if (volley[i].pad == pad || (choke && volley[i].pad >= 0 && rowOf(volley[i].pad) == rowOf(pad)))
				volley[i].pad = -1;
			if (volley[i].pad < 0 && at < 0)
				at = i;
		}
		if (s.burst.n == 0 || at < 0)
			return;
		Volley& b = volley[at];
		b.pad = pad;
		b.next = 1;
		b.vel = vel;
		b.choke = choke;
		b.s = s;
		b.wait = volleyGap(b.s.burst, 0, bpm);
	}
	float volleyGap(const Burst& b, int i, float bpm) const { return std::fmax(0.004f, b.beats(i) * 60.f / (bpm > 1.f ? bpm : 120.f)) * sr; }
	/// The hits that fall on this sample: the pad's own voice struck again (its layer B
	/// stays the first hit's: a tail under the volley), a little left, a little right.
	void volleyRun(const float* g, float bpm) {
		for (Volley& b : volley) {
			if (b.pad < 0 || (b.wait -= 1.f) > 0.f)
				continue;
			const int i = b.next++;
			Sound h = b.s;
			h.k[K_PITCH] = clampKnob(K_PITCH, h.k[K_PITCH] + static_cast<float>(i * h.burst.climb));
			h.k[K_PAN] = clampKnob(K_PAN, h.k[K_PAN] + (i & 1 ? 0.6f : -0.6f) * c01(h.k[K_SPREAD]));
			const int pick = take(b.pad, 0, h.fam, -1);
			voice[pick].bpmNow = bpm;  // (corr3) a SAMPLE's slices are planned at the strike
			voice[pick].even = even;
			voice[pick].strike(b.pad, h, b.vel * h.burst.level(i), g, ++order);
			voice[pick].volSemis = h.k[K_PITCH] - b.s.k[K_PITCH];
			voice[pick].volPan = h.k[K_PAN] - b.s.k[K_PAN];
			if (b.next >= b.s.burst.hits())
				b.pad = -1;
			else
				b.wait += volleyGap(b.s.burst, i, bpm);
		}
	}
	/// The voice for layer `layer` of pad `pad` (family `fam`): its own voice
	/// if it still plays, else a free one, else the oldest. (lot 0412) What the
	/// voices cost at once stays under kCostBudget: a heavy family takes the
	/// place of the oldest voices (cut in 5 ms); one voice always plays,
	/// whatever it costs. `keep`: a voice not to take nor cut (-1 = none).
	int take(int pad, int layer, int fam, int keep) {
		int pick = -1;
		for (int i = 0; i < kVoices; i++)
			if (i != keep && voice[i].active && voice[i].pad == pad && voice[i].layer == layer)
				pick = i;
		const int cost = hostDef(fam).cost;
		for (int guard = 0; guard < kVoices; guard++) {
			int sum = 0, old = -1;
			uint32_t oldest = 0xFFFFFFFFu;
			for (int i = 0; i < kVoices; i++)
				if (voice[i].active && !voice[i].choking && voice[i].over == 0 && i != pick) {
					sum += voice[i].rings ? 1 : hostDef(voice[i].snd.fam).cost;  // (lot 16) a tail is only its effect
					if (i != keep && voice[i].order < oldest) {
						oldest = voice[i].order;
						old = i;
					}
				}
			if (sum + cost <= kCostBudget || old < 0)
				break;
			voice[old].cut5ms();
		}
		if (pick < 0)
			for (int i = 0; i < kVoices; i++)
				if (i != keep && !voice[i].active) {
					pick = i;
					break;
				}
		if (pick < 0) {
			uint32_t oldest = 0xFFFFFFFFu;
			for (int i = 0; i < kVoices; i++) {
				const uint32_t age = voice[i].over > 0 ? 0u : voice[i].rings ? voice[i].order / 2u : voice[i].order;  // one that is over first, then a tail
				if (i != keep && age < oldest) {
					oldest = age;
					pick = i;
				}
			}
		}
		return pick;
	}
	bool even = false;  // (lot 30) the families by ear (kFamEven): a new EPINE (Surface::drawLaw)
	/// Strike pad `pad` with sound `s` (and its layer B if it has one).
	/// `choke`: the row's other voices are cut.
	int strike(int pad, const Sound& s, float vel, const float* g, bool choke) {
		if (!s.on)
			return -1;
		volleyStart(pad, s, vel, choke, bpmNow);
		int pick = take(pad, 0, s.fam, -1);
		voice[pick].bpmNow = bpmNow;  // (corr3) the tempo of now, not that of its last sound
		voice[pick].even = even;
		voice[pick].strike(pad, s, vel * s.burst.level(0), g, ++order);
		int pickB = -1;
		if (s.layer.on) {
			Sound b = layerSound(s);
			pickB = take(pad, 1, b.fam, pick);
			if (pickB >= 0) {
				voice[pickB].bpmNow = bpmNow;
				voice[pickB].even = even;
				voice[pickB].strike(pad, b, vel, g, ++order);
				voice[pickB].layer = 1;
				voice[pickB].wait = static_cast<int>(clampDelay(s.layer.delay) * sr);
			}
		} else
			for (int i = 0; i < kVoices; i++)  // a layer B of before goes with the pad
				if (voice[i].active && voice[i].pad == pad && voice[i].layer == 1)
					voice[i].cut5ms();
		if (choke)
			for (int i = 0; i < kVoices; i++)
				if (i != pick && i != pickB && voice[i].active && rowOf(voice[i].pad) == rowOf(pad))
					voice[i].cut5ms();
		return pick;
	}
	void pressure(int pad, float p) {
		for (Voice& v : voice)
			if (v.active && v.pad == pad)
				v.press = c01(p);
	}
	/// A pad's sound changed while it rings: the voices take the new knobs.
	void retune(int pad, const Sound& s) {
		Sound b = s.layer.on ? layerSound(s) : s;
		for (Volley& w : volley)
			if (w.pad == pad && w.s.fam == s.fam && s.burst.n != 0) {
				w.s = s;
				if (w.next >= s.burst.hits())
					w.pad = -1;
			}
		for (Voice& v : voice) {
			if (!v.active || v.pad != pad)
				continue;
			const Sound& to = v.layer == 0 ? s : b;
			if ((v.layer == 1 && !s.layer.on) || v.snd.fam != to.fam)
				continue;
			float len = v.r.len;
			v.snd = to;
			if (v.volSemis != 0.f || v.volPan != 0.f) {  // (corr3) a hit of a BURST keeps its climb and its side
				v.snd.k[K_PITCH] = clampKnob(K_PITCH, v.snd.k[K_PITCH] + v.volSemis);
				v.snd.k[K_PAN] = clampKnob(K_PAN, v.snd.k[K_PAN] + v.volPan);
			}
			v.r.len = len;
		}
	}
	bool busy() const {
		for (const Voice& v : voice)
			if (v.active)
				return true;
		for (const Volley& b : volley)
			if (b.pad >= 0)
				return true;
		return !space.idle || padRack.ringing;
	}
	core::Insert* ins = nullptr;  // (29/12) the insert of the whole machine (the surface's; its post() is there)
	/// One sample (volts). `energyBoost` 0..1: ENERGY over the middle, the space grows.
	void process(const float* g, float bpm, float energyBoost, float& l, float& r) {
		l = r = 0.f;
		float sl = 0.f, sr2 = 0.f;
		envSum = 0.f;
		bpmNow = bpm;
		volleyRun(g, bpm);
		for (int i = 0; i < kVoices; i++) {
			Voice& v = voice[i];
			if (v.active) {
				v.bpmNow = bpm;
				v.penvSemis = penvSemis;  // (lot1512 sounddesign)
				if (auto* x = padRack.input(v.pad)) {
					// Layers and bursts share the pad bus. Only the processed
					// result reaches the room, once, at the pad's send level.
					float a = 0.f, b = 0.f;
					v.process(g, x->l, x->r, a, b);
					x->send = v.r.space;
				}
				else
					v.process(g, l, r, sl, sr2);
				envSum += v.env;
				draw(i);
			}
		}
		if (padRack.ringing)
			padRack.render(l, r, sl, sr2);
		if (ins)  // (29/12) the insert at PRE: the pads, before their room and echo come round them (none: nothing touched)
			ins->pre(l, r);
		float boost = 1.f + energyBoost;
		space.process(sl * boost, sr2 * boost, g, bpm, energyBoost, l, r);
		if (dcSr != sr) {  // (corr2 rythme, R15)
			dcSr = sr;
			dcR = 1.f - 2.f * 3.14159265f * 5.f / sr;
		}
		float* io[2] = {&l, &r};
		for (int c = 0; c < 2; c++) {
			const float x = *io[c];
			dcY[c] = x - dcX[c] + dcR * dcY[c];
			dcX[c] = x;
			if (!std::isfinite(dcY[c]))
				dcX[c] = dcY[c] = 0.f;
			*io[c] = dcY[c];
		}
		float lvl = 2.f * c01(g[P_LEVEL]) / 1.4f * trim;  // LEVEL 0.7 = unity; (lot 0812I) times the GEN's trim (1: as before)
		l = orage::soft(l * lvl, 10.f);
		r = orage::soft(r * lvl, 10.f);
	}
	/// The voice of pad `pad` that plays, its level (the pads flash with it), 0 = none.
	float padLevel(int pad) const {
		float e = 0.f;
		for (const Voice& v : voice)
			if (v.active && v.pad == pad && v.env > e)
				e = v.env;
		return e;
	}
};

}  // namespace epine
