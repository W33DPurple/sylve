#pragma once
// ÉPINE (lot 0412): the engines of the house as sources of one-shots. Pure
// C++17, no Rack header, nothing allocated while a sample is processed (the
// engines that own lines size them in their constructor or setSampleRate()).
//
// A voice of ÉPINE owns one Hosts (on the heap, made with the Engine: the
// biggest piece, spore::Body, is 200 kB) and plays a hosted family through it:
// the engine keeps its own state and its own settings, ÉPINE gives it a note,
// a gate and its knobs, and puts its one-shot envelope, its sweep of the
// pitch, its drive, crush, pan, spread and space around what comes out.
// Nothing here changes the engines: each is used as its machine uses it.
//
//   host      engine (header, unchanged)                  families of ÉPINE
//   BODY      spore::Body (spore/Bodies.hpp): RACINE's    303, PULSAR, DX FM, FM HOT,
//             and SPORE's families, each a replica's       VIRUS, WASP, CHAOS, BYTEBEAT,
//             engine (tb303, fm7, Mangrove, Plonk...)      THEREMIN, SYNTHI, RING, MANGROVE,
//                                                          PLONK, EASEL, X-MOD, CZ, NEURO,
//                                                          808 BOOM, DPO, BIA
//   CRY       spore::Body + spore::Cry (spore/Cry.hpp):    SCREAM (larsen), DIVEBOMB,
//             SPORE's cries on a body                       FORMANT, METAL
//   PERC      foret::perc::Voice (foret/Perc.hpp):          SIMMONS, DFAM, SYNCUSS, BLIP,
//             FORÊT's synth drums and percussion            CHIRP (its ZAP), GONG (tam-tam),
//                                                          TAIKO, MORSING
//   DRUM      drums::DrumVoice (instruments/DrumSynth.hpp)  NOISEFX (swept resonant noise)
//   SIREN     orage::sirenSample (orage/Risers2.hpp)        DUBSIREN (up, down, trill)
//   BINAURAL  brume::binaural::Binaural (brume/)            BINAURAL (beating ears, gated)
//   TANPURA   brume::tanpura::Tanpura (brume/)              TANPURA (its four strings plucked
//                                                          on the tempo, the jawari buzz)
//   NATURE    brume::nature::Voice (brume/Nature.hpp)       THUNDER, RAIN, FIRE, BIRDS
//   MALLET    canopee::cordes::mallet::Engine (canopee/)    MBIRA, BELLS, GAMELAN
// (LYRA of BRUME is left out: its engine is half a megabyte a copy.)
#include "../orage/Risers2.hpp"
#include "../spore/Bodies.hpp"
#include "../spore/Cry.hpp"
#include "../spore/Patches.hpp"
#include "../foret/Library.hpp"
#include "../canopee/Mallet.hpp"
#include "../brume/Binaural.hpp"
#include "../brume/Tanpura.hpp"
#include "../brume/Nature.hpp"
#include "../../instruments/DrumSynth.hpp"
#include "Params.hpp"

#include <cmath>
#include <cstdint>

namespace epine {

enum HostKind : uint8_t { H_OWN, H_BODY, H_CRY, H_PERC, H_DRUM, H_SIREN, H_BINAURAL, H_TANPURA, H_NATURE, H_MALLET, H_SAMPLE };

/// How a hosted family's level is drawn over its LENGTH: the engine shapes
/// it (HOLD: 1, a fade over the last 15 %), or ÉPINE does (DECAY: (1-p)^1.5).
enum HostEnv : uint8_t { HE_HOLD, HE_DECAY, HE_SWELL };

struct HostDef {
	uint8_t host;   // HostKind
	int16_t sub;    // the engine's own choice: spore family, perc kind, scene, model...
	uint8_t env;    // HostEnv
	float gate;     // the share of LENGTH the gate is held (the engine's release after it)
	uint8_t cost;   // what a voice of it costs, tenths of a percent of a core (one voice
	                // of LENGTH 1 measured 4 s at -O3 with the space, rounded up:
	                // RAPPORT_LOT0412_epine.md; tests/test_epine_hosts.cpp): the heavy ones
	                // take the place of several voices (Engine::strike, kCostBudget)
};
/// What the voices may cost at once, tenths of a percent of a core: 8 voices
/// of the families of before are about 85; the space adds about 10.
constexpr int kCostBudget = 140;

/// The hosted families (index f - F_HOSTED). H_OWN for the thirteen of before.
inline const HostDef& hostDef(int f) {
	static const HostDef own = {H_OWN, 0, HE_HOLD, 1.f, 11};
	static const HostDef d[F_HANDS - F_HOSTED] = {
		{H_BODY, spore::F_ACID, HE_HOLD, 0.6f, 38},      // 303
		{H_BODY, spore::F_PULSAR, HE_HOLD, 0.7f, 27},    // PULSAR
		{H_BODY, spore::F_FM, HE_DECAY, 0.5f, 32},       // DX FM
		{H_BODY, spore::F_FMHOT, HE_DECAY, 0.6f, 29},    // FM HOT
		{H_BODY, spore::F_VIRUS, HE_HOLD, 0.6f, 22},     // VIRUS
		{H_BODY, spore::F_WASP, HE_HOLD, 0.6f, 115},      // WASP
		{H_BODY, spore::F_CHAOS, HE_HOLD, 0.7f, 63},     // CHAOS
		{H_BODY, spore::F_BYTEBEAT, HE_HOLD, 0.8f, 41},  // BYTEBEAT
		{H_BODY, spore::F_THEREMIN, HE_SWELL, 0.8f, 35}, // THEREMIN
		{H_BODY, spore::F_SYNTHI, HE_HOLD, 0.7f, 41},    // SYNTHI
		{H_BODY, spore::F_RING, HE_DECAY, 0.6f, 64},     // RING
		{H_BODY, spore::F_ROLLING, HE_HOLD, 0.7f, 115},   // MANGROVE
		{H_BODY, spore::F_PLUCKED, HE_HOLD, 0.3f, 29},   // PLONK
		{H_BODY, spore::F_WEST, HE_DECAY, 0.6f, 109},     // EASEL
		{H_BODY, spore::F_XMOD, HE_DECAY, 0.6f, 61},     // X-MOD
		{H_BODY, spore::F_CZ, HE_HOLD, 0.6f, 21},        // CZ
		{H_BODY, spore::F_NEURO, HE_HOLD, 0.7f, 70},     // NEURO
		{H_BODY, spore::F_SUB808, HE_HOLD, 0.4f, 31},    // 808 BOOM
		{H_BODY, spore::F_DPO, HE_DECAY, 0.5f, 55},      // DPO
		{H_BODY, spore::F_BASIMILUS, HE_HOLD, 0.3f, 42}, // BIA
		{H_CRY, spore::CRY_LARSEN, HE_HOLD, 0.75f, 76},  // SCREAM
		{H_CRY, spore::CRY_DIVE, HE_HOLD, 0.8f, 73},     // DIVEBOMB
		{H_CRY, spore::CRY_FORMANT, HE_HOLD, 0.75f, 49}, // FORMANT
		{H_CRY, spore::CRY_METAL, HE_DECAY, 0.4f, 36},   // METAL
		{H_PERC, foret::perc::SIMMONS, HE_HOLD, 1.f, 16},  // SIMMONS
		{H_PERC, foret::perc::DFAM, HE_HOLD, 1.f, 18},     // DFAM
		{H_PERC, foret::perc::SYNCUSS, HE_HOLD, 1.f, 19},  // SYNCUSS
		{H_PERC, foret::perc::BLIP, HE_HOLD, 1.f, 13},     // BLIP
		{H_PERC, foret::perc::ZAP, HE_HOLD, 1.f, 18},      // CHIRP
		{H_PERC, foret::perc::TAMTAM, HE_HOLD, 1.f, 12},   // GONG
		{H_PERC, foret::perc::TAIKO, HE_HOLD, 1.f, 13},    // TAIKO
		{H_PERC, foret::perc::MORSING, HE_HOLD, 1.f, 36},  // MORSING
		{H_DRUM, 13, HE_HOLD, 1.f, 36},                    // NOISEFX: Push Drums' "Noise 1" (Fx)
		{H_SIREN, 0, HE_HOLD, 1.f, 32},                    // DUBSIREN
		{H_BINAURAL, 0, HE_SWELL, 1.f, 38},                // BINAURAL
		{H_TANPURA, 0, HE_HOLD, 1.f, 29},                  // TANPURA
		{H_NATURE, brume::nature::SC_STORM, HE_HOLD, 1.f, 131},   // THUNDER
		{H_NATURE, brume::nature::SC_RAIN, HE_SWELL, 1.f, 80},   // RAIN
		{H_NATURE, brume::nature::SC_FIRE, HE_SWELL, 1.f, 27},   // FIRE
		{H_NATURE, brume::nature::SC_BIRDS, HE_HOLD, 1.f, 38},   // BIRDS
		{H_MALLET, canopee::cordes::mallet::M_MBIRA, HE_HOLD, 1.f, 20},    // MBIRA
		{H_MALLET, canopee::cordes::mallet::M_BELL, HE_HOLD, 1.f, 19},     // BELLS
		{H_MALLET, canopee::cordes::mallet::M_GAMELAN, HE_HOLD, 1.f, 18},  // GAMELAN
		{H_SAMPLE, 0, HE_HOLD, 1.f, 4},                                    // SAMPLE (Sampler.hpp, played by the Voice)
	};
	static_assert(sizeof(d) / sizeof(d[0]) == F_HANDS - F_HOSTED, "a line a hosted family");
	// (lot2012 epine2) the seven after SAMPLE are ÉPINE's own voices again (H_OWN), a little dearer
	// than the thirteen (several sines, filters and decays a sample: up to 1.7 x ZAP, build/tmp epine2_tool)
	static const HostDef hands = {H_OWN, 0, HE_HOLD, 1.f, 18};
	if (handFamily(f))
		return hands;
	return f >= F_HOSTED && f < F_HANDS ? d[f - F_HOSTED] : own;
}
inline bool hosted(int f) { return f >= F_HOSTED && f < F_HANDS; }

/// (lot 16) What each knob does in ÉPINE's own families ("-": nothing there), read in the voice
/// (Sounds.hpp). nullptr: the knob's own name says it.
inline const char* ownKnobName(int f, int k) {
	switch (f) {
		case F_ZAP: return k == K_SHAPE ? "Wave" : k == K_RATE ? "-" : k == K_FM ? "Grit" : k == K_NOISE ? "Click" : nullptr;
		case F_LASER: return k == K_SHAPE ? "Wave" : k == K_RATE ? "-" : k == K_FM ? "Metal" : nullptr;
		case F_ACID: return k == K_SWEEP ? "Slide" : k == K_SHAPE ? "Wave" : k == K_RATE ? "Wobble" : k == K_CURVE ? "WobDepth" : k == K_FM || k == K_NOISE ? "-" : nullptr;
		case F_BUBBLE: return k == K_SWEEP ? "Leap" : k == K_SHAPE ? "Body" : k == K_RATE ? "Bubbles" : k == K_RESO || k == K_FM || k == K_NOISE ? "-" : nullptr;
		case F_DROP: return k == K_SWEEP ? "Leap" : k == K_SHAPE ? "Body" : k == K_RATE ? "2nd Drip" : k == K_CURVE ? "Speed" : k == K_FM || k == K_NOISE ? "-" : nullptr;
		case F_RISE: case F_FALL: return k == K_SHAPE ? "Wave" : k == K_RATE || k == K_FM ? "-" : nullptr;
		case F_IMPACT: return k == K_SHAPE ? "Metal" : k == K_NOISE ? "Crack" : k == K_CURVE ? "Speed" : k == K_RATE || k == K_RESO || k == K_FM ? "-" : nullptr;
		case F_TAPE: return k == K_SWEEP ? "Stop" : k == K_SHAPE ? "Chord" : k == K_RATE || k == K_FM || k == K_NOISE ? "-" : nullptr;
		case F_ALIEN: return k == K_SHAPE ? "Throat" : k == K_RATE ? "Babble" : k == K_FM ? "Robot" : k == K_NOISE ? "Breath" : k == K_CURVE ? "-" : nullptr;
		case F_SIREN: return k == K_SWEEP ? "Depth" : k == K_SHAPE ? "Timbre" : k == K_CURVE ? "Wave" : k == K_FM || k == K_NOISE ? "-" : nullptr;
		case F_GLITCH: return k == K_SWEEP ? "Steps" : k == K_RATE ? "Pieces" : k == K_SHAPE || k == K_CURVE || k == K_FM ? "-" : nullptr;
		case F_VOX: return k == K_SWEEP ? "Morph" : k == K_SHAPE ? "Vowel" : k == K_RATE ? "Chop" : k == K_NOISE ? "Breath" : k == K_CURVE || k == K_FM ? "-" : nullptr;
		case F_CLAPS: return k == K_CURVE ? "Attack" : k == K_FM || k == K_NOISE ? "-" : nullptr;
		case F_CONGA: return k == K_RATE || k == K_RESO || k == K_FM || k == K_NOISE ? "-" : nullptr;
		case F_CLAVE: return k == K_FM ? "Bright" : k == K_RATE || k == K_NOISE ? "-" : nullptr;
		case F_STAB: case F_CYMBAL: return k == K_RATE || k == K_FM || k == K_NOISE ? "-" : nullptr;
		case F_BRUSH: return k == K_FM || k == K_NOISE ? "-" : nullptr;
		case F_VINYL: return k == K_RATE ? "Density" : k == K_NOISE ? "Hiss" : k == K_FM ? "-" : nullptr;
		default: return nullptr;
	}
}
/// (lot 16) A knob whose places have names in family `f` (a vowel, a chord, a kind of hit): that of `v`, else nullptr.
inline const char* knobPlaceName(int f, int k, float v) {
	const int quarter = v < 0.f ? 0 : (v >= 1.f ? 3 : static_cast<int>(v * 4.f));
	if (k == K_SHAPE) {
		static const char* const kKinds[F_COUNT - F_HANDS][4] = {
			{"CLAP", "SNAP", "SHAKER", "TAMBOUR"}, {"CONGA", "BONGO", "TIMBALE", "CAJON"}, {"CLAVE", "BLOCK", "COWBELL", "AGOGO"}, {"BRASS", "ORCH HIT", "STRINGS", "HOUSE"},
			{"SWEEP", "TAP", "RIMSHOT", "XSTICK"}, {"RIDE", "CRASH", "REVERSE", "TRIANGLE"}, {"CRACKLE", "SCRATCH", "SPINBACK", "78 RPM"}};
		if (handFamily(f))
			return kKinds[f - F_HANDS][quarter];
		switch (f) {
			case F_ACID: return v < 0.5f ? "SAW" : "SQUARE";
			case F_RISE: return v > 0.75f ? "SHEPARD" : nullptr;
			case F_FALL: return v > 0.75f ? "WHOOSH" : nullptr;
			case F_TAPE: return v < 0.33f ? "OCTAVE" : v < 0.66f ? "FIFTH" : "MINOR";
			case F_VOX: {
				static const char* const kV[9] = {"A", "A-E", "E", "E-I", "I", "I-O", "O", "O-U", "U"};
				return kV[v < 0.f ? 0 : (v > 1.f ? 8 : static_cast<int>(8.f * v + 0.5f))];
			}
			default: return nullptr;
		}
	}
	if (f == F_SAMPLE && k == K_RATE)  // sliceBeats (Sampler.hpp)
		return v < 0.2f ? "OFF" : v < 0.4f ? "1/4" : v < 0.6f ? "1/8" : v < 0.8f ? "1/16" : "1/32";
	if (f == F_SAMPLE && k == K_CURVE)
		return v < -0.1f ? "REVERSE" : "off";
	if (k == K_CURVE && f == F_SIREN)
		return v < -0.33f ? "RAMP DN" : v > 0.33f ? "RAMP UP" : "TRIANGLE";
	return nullptr;
}
/// The names of SON 2/3's knobs (SHAPE RATE CURVE RESO FM NOISE CRUSH) on a
/// host: what each moves there. nullptr = the knob's own name.
inline const char* hostKnobName(int f, int k) {
	if (handFamily(f) && k == K_SHAPE)  // (lot2012 epine2) SHAPE picks the kind (clap, snap, shaker...)
		return "Kind";
	if (const char* own = ownKnobName(f, k))
		return own;
	switch (hostDef(f).host) {
		case H_BODY:
			switch (k) {
				case K_SHAPE: return "Tone 1";
				case K_RATE: return "F.Decay";
				case K_FM: return "Tone 2";
				case K_NOISE: return "Env Amt";
				default: return nullptr;
			}
		case H_CRY:
			switch (k) {
				case K_SHAPE: return "Scream";
				case K_RATE: return "CryRate";
				case K_FM: return "Feedbk";
				case K_NOISE: return "Tone 1";
				default: return nullptr;
			}
		case H_PERC:
			switch (k) {
				case K_SHAPE: return "Ctrl 1";
				case K_FM: return "Ctrl 2";
				case K_RATE: return "X 1";
				case K_NOISE: return "X 2";
				case K_RESO: return "X 3";
				default: return nullptr;
			}
		case H_SAMPLE:
			switch (k) {
				case K_SHAPE: return "Start";
				case K_RATE: return "Slices";
				case K_CURVE: return "Reverse";
				case K_FM: return "-";
				case K_NOISE: return "-";
				default: return nullptr;
			}
		case H_MALLET:
			switch (k) {
				case K_SHAPE: return "Hardnes";
				case K_RATE: return "Positn";
				case K_FM: return "Spread";
				case K_NOISE: return "Click";
				case K_RESO: return "Buzz";
				default: return nullptr;
			}
		case H_NATURE:
			switch (k) {
				case K_SHAPE: return "Density";
				case K_RATE: return "Size";
				case K_FM: return "Gust";
				case K_NOISE: return "-";
				default: return nullptr;
			}
		case H_DRUM:  // (corr3) NOISEFX: its pitch, LENGTH and TONE alone
			switch (k) {
				case K_SHAPE: case K_RATE: case K_FM: case K_NOISE: return "-";
				default: return nullptr;
			}
		case H_SIREN:
			switch (k) {
				case K_SHAPE: return "Kind";
				case K_FM: case K_NOISE: return "-";
				default: return nullptr;
			}
		case H_TANPURA:
			switch (k) {
				case K_SHAPE: return "Jawari";
				case K_RATE: return "Rate";
				case K_FM: return "Symp";
				case K_NOISE: return "Drift";
				default: return nullptr;
			}
		case H_BINAURAL:
			switch (k) {
				case K_SHAPE: return "Beat";
				case K_RATE: return "Pulse";
				case K_FM: return "Harm";
				default: return nullptr;
			}
		default: return nullptr;
	}
}

/// What a hosted family gets at each control point: ÉPINE's knobs resolved.
struct HostIn {
	float hz = 110.f;      // the pitch now (ÉPINE's sweep in it)
	float f0 = 110.f;      // the pitch of the strike
	float tone = 0.5f, reso = 0.f, shape = 0.f, rate = 0.5f, rateHz = 2.f, curve = 0.f, fm = 0.f, noise = 0.f;
	float len01 = 0.35f;   // LENGTH 0..1
	float lenSec = 0.3f;
	float sweep = 0.f;
	float vel = 1.f, press = 0.f;
	bool gate = true;
	float bpm = 120.f;
};

/// The engines a voice may play through. One of each, its own state.
struct Hosts {
	float sr = 48000.f, dt = 1.f / 48000.f;
	int fam = -1;
	// BODY, CRY
	spore::Body body;
	spore::Cry cry;
	spore::CrySet crySet;
	float bs[spore::kSoundParams] = {};
	spore::Mods mods;
	bool bodyFirst = true;
	float bodyT = 0.f;
	// PERC
	foret::perc::Voice perc;
	foret::lib::Controls pc;
	foret::acoustic::Key key;
	// DRUM
	drums::DrumVoice drum;
	voice::Rng drumRng;
	// SIREN
	orage::RiserExtra siren;
	float sirenPh = 0.f;
	// BINAURAL, TANPURA (BRUME's: they read a layer's input)
	struct BrumeIn {
		struct V {
			bool on = false;
			float hz = 0.f, amp = 0.f;
		} v[8];
		float timbre = 0.5f, position = 0.5f, pitchCents = 0.f;
		const float* native = nullptr;
		float sampleRate = 48000.f;
		float beat = 0.f, bpm = 120.f;
	} bin;
	float nat[16] = {};
	brume::binaural::Binaural binaural;
	brume::tanpura::Tanpura tanpura;
	// NATURE
	brume::nature::Voice nature;
	// MALLET
	canopee::cordes::mallet::Engine mallet;
	int malletNote = 60;
	float pvNow = 0.f, semisNow = 0.f, toneNow = 0.f;  // (corr3) the pitch as each host takes it (control())

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dt = 1.f / sr;
		body.setSampleRate(sr);
		cry.setSampleRate(sr);
		binaural.setSampleRate(sr);
		tanpura.setSampleRate(sr);
		mallet.setSampleRate(sr);
		bin.sampleRate = sr;
	}

	/// The strike of family `f` (`seed` the pad's dice).
	void strike(int f, const HostIn& in, uint32_t seed) {
		fam = f;
		const HostDef& d = hostDef(f);
		switch (d.host) {
			case H_BODY:
			case H_CRY: {
				int sf = d.host == H_BODY ? d.sub : cryBody(d.sub);
				spore::familySound(sf, bs);
				bs[spore::S_ATTACK] = 0.f;
				bs[spore::S_SUSTAIN] = 0.9f;
				bs[spore::S_RELEASE] = 0.12f;
				bs[spore::S_DRIVE] = 0.f;
				bs[spore::S_GLIDE] = 0.f;
				bs[spore::S_SNAP] = 0.f;
				bs[spore::S_PHASE] = 1.f;
				body.choose(sf);
				body.reset();
				body.natOff = nullptr;
				body.userTable = nullptr;
				body.hand = 1.f;
				body.fmMul = 1.f;
				bodyFirst = true;
				bodyT = 0.f;
				if (d.host == H_CRY) {
					cry.reset();
					crySet = spore::CrySet();
					crySet.cry = d.sub;
				}
				control(in);
				break;
			}
			case H_PERC: {
				control(in);
				perc.strike(d.sub, in.vel, key);
				break;
			}
			case H_DRUM: {
				drumRng = voice::Rng();
				drum.trigger(in.vel, sr, drums::kSoundDefs[d.sub]);
				break;
			}
			case H_SIREN: {
				siren = orage::RiserExtra();
				sirenPh = 0.f;
				break;
			}
			case H_BINAURAL: {
				binaural.reset();
				binaural.seed = 0xB1AA0A1u ^ seed;
				bin.beat = 0.f;
				control(in);
				break;
			}
			case H_TANPURA: {
				tanpura.reset();
				tanpura.seed = 0x7A4B0A1u ^ (seed | 1u);
				bin.beat = 0.f;
				control(in);
				break;
			}
			case H_NATURE: {
				nature.reset(seed | 1u);
				nature.thunderWait = 0.f;  // THUNDER: at once
				for (int b = 0; b < 3; b++)
					nature.bird[b].rest = 0.01f + 0.08f * static_cast<float>(b);  // BIRDS: they sing at once
				break;
			}
			case H_MALLET: {
				mallet.setSampleRate(sr);  // every bar from rest
				control(in);
				float m = 69.f + 12.f * std::log2(std::fmax(in.f0, 8.f) / 440.f);
				malletNote = static_cast<int>(std::lround(m));
				malletNote = malletNote < 12 ? 12 : (malletNote > 115 ? 115 : malletNote);
				mallet.bendSemis = m - static_cast<float>(malletNote);
				mallet.noteOn(malletNote, in.vel);
				break;
			}
			default: break;
		}
	}
	/// The spore family a cry is put on.
	static int cryBody(int cry) {
		switch (cry) {
			case spore::CRY_LARSEN: return spore::F_CMOS;
			case spore::CRY_DIVE: return spore::F_HYPER;
			case spore::CRY_FORMANT: return spore::F_SAW;
			default: return spore::F_FM;
		}
	}

	/// Every control point (8 samples): the knobs into the engine's settings.
	void control(const HostIn& in) {
		const HostDef& d = hostDef(fam);
		if (d.host == H_BODY || d.host == H_CRY) {  // (corr3) in.hz moves here alone: its log once, not at every sample
			pvNow = std::log2(std::fmax(in.hz, 4.f) / spore::kC4);
			pvNow = pvNow < -6.f ? -6.f : (pvNow > 6.f ? 6.f : pvNow);
		}
		else if (d.host == H_DRUM) {
			semisNow = 12.f * std::log2(std::fmax(in.hz, 1.f) / drums::kSoundDefs[d.sub].basePitch);
			semisNow = semisNow < -48.f ? -48.f : (semisNow > 48.f ? 48.f : semisNow);
		}
		else if (d.host == H_SIREN) {
			toneNow = std::log2(std::fmax(in.hz, 1.f) / 220.f) / std::log2(1500.f / 220.f);
			toneNow = toneNow < 0.f ? 0.f : (toneNow > 1.f ? 1.f : toneNow);
		}
		switch (d.host) {
			case H_BODY:
			case H_CRY: {
				bs[spore::S_CUTOFF] = 0.12f + 0.85f * in.tone;
				bs[spore::S_RESO] = in.reso;
				if (d.host == H_BODY) {
					bs[spore::S_TONE1] = in.shape;
					bs[spore::S_TONE2] = in.fm;
				}
				else
					bs[spore::S_TONE1] = in.noise;
				bs[spore::S_ENVAMT] = d.host == H_BODY ? in.noise : 0.4f;
				bs[spore::S_DECAY] = in.rate;
				if (d.host == H_CRY) {
					crySet.scream = in.shape;
					crySet.feedback = d.sub == spore::CRY_LARSEN ? 0.45f + 0.55f * in.fm : 0.3f * in.fm;
					crySet.metal = d.sub == spore::CRY_METAL ? 0.4f + 0.6f * in.reso : 0.f;
					crySet.dive = d.sub == spore::CRY_DIVE ? 0.3f + 0.7f * std::fabs(in.sweep) : 0.f;
					crySet.rate = static_cast<int>(std::lround(in.rate * 6.f));
					crySet.pressure = in.press;
					crySet.bpm = in.bpm;
					crySet.beat = -1.0;
				}
				break;
			}
			case H_PERC: {
				pc.tune = 0.5f;
				pc.decay = 0.15f + 0.85f * in.len01;
				pc.c1 = in.shape;
				pc.c2 = in.fm;
				pc.press = 0.f;
				pc.x[0] = in.rate;
				pc.x[1] = in.noise;
				pc.x[2] = in.reso;
				pc.x[3] = in.tone;
				pc.x[4] = 0.f;  // DFAM: its sequence off (a one-shot)
				pc.x[5] = 0.5f;
				pc.pitch = std::fmin(4.f, std::fmax(-4.f, std::log2(std::fmax(in.hz, 1.f) / kHostRef)));
				break;
			}
			case H_BINAURAL: {
				nat[brume::binaural::BN_BEAT] = 0.5f + 11.5f * in.shape;
				nat[brume::binaural::BN_PULSE] = in.rate;
				nat[brume::binaural::BN_RATE] = static_cast<float>(std::lround(in.curve * 2.f + 2.f));
				nat[brume::binaural::BN_SOFT] = 0.5f;
				nat[brume::binaural::BN_WIDTH] = 0.9f;
				nat[brume::binaural::BN_HARM] = in.fm;
				nat[brume::binaural::BN_NOISE] = in.noise * 0.5f;
				nat[brume::binaural::BN_DRIFT] = 0.3f;
				nat[brume::binaural::BN_FOLD] = 0.f;
				bin.timbre = 0.5f;
				bin.position = 0.5f;
				break;
			}
			case H_TANPURA: {
				nat[brume::tanpura::TP_RATE] = in.rate;
				nat[brume::tanpura::TP_JAWARI] = in.shape;
				nat[brume::tanpura::TP_STRING1] = 0.5f;
				nat[brume::tanpura::TP_DAMP] = 1.f - in.len01;
				nat[brume::tanpura::TP_SYMP] = in.fm;
				nat[brume::tanpura::TP_BRIGHT] = in.tone;
				nat[brume::tanpura::TP_SPREAD] = 0.6f;
				nat[brume::tanpura::TP_DRIFT] = in.noise;
				bin.timbre = 0.5f;
				bin.position = 0.5f;
				break;
			}
			case H_MALLET: {
				using namespace canopee::cordes::mallet;
				mallet.p[MP_MODEL] = static_cast<float>(d.sub);
				mallet.p[MP_HARDNESS] = in.shape;
				mallet.p[MP_POSITION] = in.rate;
				mallet.p[MP_DECAY] = 0.2f + 0.8f * in.len01;
				mallet.p[MP_BRIGHT] = in.tone;
				mallet.p[MP_TUBE] = 0.5f;
				mallet.p[MP_SPREAD] = in.fm;
				mallet.p[MP_PEDAL] = 1.f;
				mallet.p[MP_NOISE] = in.noise;
				mallet.p[MP_VELOCITY] = 0.7f;
				mallet.p[MP_WIDTH] = 0.6f;
				mallet.p[MP_TUNE] = 0.5f;
				mallet.p[MP_LEVEL] = 1.f;
				mallet.p[MP_BUZZ] = in.reso;
				float m = 69.f + 12.f * std::log2(std::fmax(in.hz, 8.f) / 440.f);
				float bend = m - static_cast<float>(malletNote);
				mallet.bendSemis = bend < -24.f ? -24.f : (bend > 24.f ? 24.f : bend);
				break;
			}
			default: break;
		}
	}

	/// The reference pitch of the perc voices: their own pitch at PITCH 0.
	static constexpr float kHostRef = 100.f;

	/// One sample: mid `m` and side `s` (volts, about 5 V peak at the
	/// engines' level; the family's gain is ÉPINE's).
	void process(const HostIn& in, float& m, float& s) {
		m = s = 0.f;
		const HostDef& d = hostDef(fam);
		switch (d.host) {
			case H_BODY:
			case H_CRY: {
				spore::NoteIn n;
				const float pv = pvNow;
				float cp = 0.f;
				if (d.host == H_CRY) {
					cry.gestures(0);
					cp = cry.pitchOffset(crySet, bodyFirst);
				}
				n.pitch = n.glided = pv + cp;
				n.gate = in.gate;
				n.trigger = bodyFirst;
				n.slide = false;
				n.accent = in.vel;
				n.snap = 0.f;
				bodyT += dt;
				body.bpm = in.bpm;
				body.beat = bodyT * in.bpm / 60.f;
				float y = body.process(bs, n, mods);
				if (d.host == H_CRY)
					y = cry.process(y, pv + cp, in.gate, crySet);
				bodyFirst = false;
				m = y;
				break;
			}
			case H_PERC: {
				m = perc.step(pc, sr, true);
				break;
			}
			case H_DRUM: {
				const drums::SoundDef& def = drums::kSoundDefs[d.sub];
				m = drum.process(dt, sr, def, semisNow, in.len01, in.tone, 0.f, drumRng);
				break;
			}
			case H_SIREN: {
				sirenPh += in.rateHz * 0.25f * dt;
				sirenPh -= std::floor(sirenPh);
				int kind = in.shape < 0.34f ? orage::RCK_SIREN_UP : (in.shape < 0.67f ? orage::RCK_SIREN_DN : orage::RCK_TRILL);
				m = orage::sirenSample(siren, sirenPh, kind, toneNow, sr);
				break;
			}
			case H_BINAURAL:
			case H_TANPURA: {
				bin.v[0].on = in.gate;
				bin.v[0].hz = in.hz;
				bin.v[0].amp = in.gate ? 1.f : 0.f;
				bin.native = nat;
				bin.bpm = in.bpm;
				bin.beat += in.bpm / 60.f * dt;
				float l = 0.f, r = 0.f;
				if (d.host == H_BINAURAL)
					binaural.process(bin, l, r);
				else
					tanpura.process(bin, l, r);
				m = 0.5f * (l + r);
				s = 0.5f * (l - r);
				break;
			}
			case H_NATURE: {
				float l = 0.f, r = 0.f;
				float hz[1] = {in.hz};
				nature.process(d.sub, in.shape, in.rate, in.fm, in.tone, 0.8f, hz, 1, sr, l, r);
				m = 0.5f * (l + r);
				s = 0.5f * (l - r);
				break;
			}
			case H_MALLET: {
				float l = 0.f, r = 0.f;
				mallet.process(l, r);
				m = 0.5f * (l + r);
				s = 0.5f * (l - r);
				break;
			}
			default: break;
		}
	}
};

}  // namespace epine
