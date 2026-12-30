#pragma once
// SPORE: the BODY, the character voice of a sound, in nineteen families. Pure
// C++17, no Rack header.
//
// Never a rewritten sound: each family is an engine of a replica, held by a
// thin adapter that turns the 32 controls of a sound into what that engine
// takes, and the note of SPORE into its pitch, gate and trigger.
//
//   family   engine borrowed (header, unchanged)          what SPORE adds
//   SUB 808  r1000::Bd808, the TR-808 bass drum circuit     tuned to the note and held,
//            (tr1000/Voices.hpp), r1000::DiodeClip          its ring set in seconds;
//            (the 909 diode shaper) for the saturation      filter and contours below
//   ACID     tb303::Voice, the whole TB-303 voice            the knobs; slide and accent
//            (tb303/Voice.hpp)                              from the note; nothing else
//   MOOG     modeld::Engine, the whole Model D               the panel from the controls,
//            (minimoog/ModelD.hpp)                          through its V/OCT, GATE, TRIG
//   REESE    jp8000::SuperSaw and jp8000::Bridge             filter and contours below
//            (jp8000/SuperSaw.hpp, Bridge.hpp): seven saws
//   FM       fm7::Engine, the whole DX7 (dx7/Fm7.hpp),       filter and contours below
//            two operators of algorithm 1
//   DUB      taurus::Engine, the whole Taurus I              the VARIABLE preset from
//            (taurus/Taurus.hpp)                            the controls
//   PLUCKED  plonk::Engine (spore/plonk, a copy of          filter and contours below
//            PLONK's dsp): the String object, struck
//   ROLLING  mangrove::Channel (spore/mangrove, a copy      filter and contours below
//            of MANGROVE's dsp): the formant oscillator
//   SAW      sh101::Vco (sh101/Voice.hpp), once or twice     the detune, the mix;
//                                                           filter and contours below
//   SQUARE   sh101::Vco: its pulse and its sub-oscillator    the same
//   TRI      jp8000::OscSection (jp8000/Osc.hpp): TRIANGLE   the same
//            with its SHAPE, and the SAW "nearly a sine"
//   SYNC     prophet5::Vco x 2 (prophet5/Voice.hpp): A       the same
//            synced to B
//   SUPERSAW jp8000::OscSection: the Super Saw and OSC 2     the same
//   WAVETBL  wave22::WaveStore (ppgwave/Waves.hpp): the      the reading of a wave;
//            wave memory of the PPG Wave 2.2                filter and contours below
//   SINE     SPORE's own: a sine, its 2nd harmonic          filter and contours below
//   BASIC    SPORE's own: eight classic waves on Tone 1     the same
//   CZ PD    cz101::Upd933 (cz101/Upd933.hpp): the phase     the DCW opened by the
//            bend and the windows of the CZ-101's chip       filter contour
//   WEST     easel::Folder (easel/Easel.hpp): the complex    filter and contours below
//            oscillator of the Easel, folded, its FM
//   X-MOD    model2600::Vco x 2 (arp2600/Vco.hpp): VCO-2     VCO-1 kept on the note
//            into the exponential FM of VCO-1
// (SINE to X-MOD: 2026-11-02; CZ PD, WEST, X-MOD on the second page of the
// pads, Shift.)
//
// The sixteen families that are a source (808, Reese, FM, Plucked, Rolling and
// the eleven oscillators) go
// through the filter chosen by the Filter control (Filters.hpp), opened by the
// filter contour, then the amplitude contour: both are modeld::Contour, the
// Minimoog's contour generators. The three that are a whole voice (Acid, Moog,
// Dub) have their own filter and envelopes, set from the same controls.
// Drive, before or after the filter, is virusb::Saturation (the Virus's SOFT
// curve, its 12 dB of boost compensated after it).
//
// SNAP (SPORE's): the pitch starts higher and falls back in a few
// milliseconds: the click of a tight sixteenth. Each engine takes it where it
// takes a pitch.
#include "Filters.hpp"
#include "../../core/FastMath.hpp"  // KeptExp2
#include "../../core/Drive.hpp"  // (v1 drives) the types of drive
#include "../tr1000/Voices.hpp"
#include "../jp8000/SuperSaw.hpp"
#include "../jp8000/Bridge.hpp"
#include "../jp8000/Osc.hpp"
#include "../sh101/Voice.hpp"
#include "../prophet5/Voice.hpp"
#include "../ppgwave/Waves.hpp"
#include "../dx7/Fm7.hpp"
#include "../taurus/Taurus.hpp"
#include "../virus/Filter.hpp"
#include "../cz101/Upd933.hpp"
#include "../easel/Easel.hpp"
#include "../arp2600/Vco.hpp"
#include "../ms20/Ms20.hpp"  // (2026-11-13, ultime) the monosynths of the house
#include "../sem/Sem.hpp"
#include "../odyssey/Voice.hpp"
#include "../proone/Voice.hpp"
#include "../monopoly/Voice.hpp"
#include "../foret/bia/BiaEngine.hpp"  // (2026-11-13, ultime v2_a) BASIMILUS: FORET's copy, not duplicated
#include "../racine/subharm/Subharmonicon.hpp"  // (r1) SUBHARM: the replica's DSP, copied as it is
#include "../racine/dpo/Dpo.hpp"                // (r1) DPO: the replica's DSP, copied as it is
#include "Natives.hpp"                 // (r2) the NATIVE settings of each family
#include "../racine/plonk/Plonk.hpp"
#include "BassGtr.hpp"  // (SONS4) BASS GTR
#include "../racine/mangrove/Panel.hpp"
#include "Neuro.hpp"  // (2026-11-17, SONS3) NEURO: SPORE's own wavetable bass
#include "Sources.hpp"  // (v2-spore) CMOS HYPER FM HOT RING TRAUTO ONDES SYNTHI
#include "../racine/RfBodies.hpp"  // (lot 0312) VIRUS, WASP: RACINE's, used as they are
#include "Bytebeat.hpp"            // (lot 0312) BYTEBEAT
#include "../racine/RareBodies.hpp"  // (lot 0412 rares2) POLIVOKS, KOBOL, XPANDER: RACINE's, used as they are
#include "../racine/PhaseSeam.hpp"
#include "../onde/OndeBass.hpp"  // (lot1512 ondebasse) ONDE
#include "../onde/OndeSend.hpp"  // (lot2012 atelier4) ATELIER's tables (onde::SentShelf)
#include "../racine/XMod.hpp"  // (lot2012 basses) X-MOD (RACINE's)
#include "../../core/Benjolin.hpp"  // (lot 2412 moteurs) BENJOLIN
#include "../racine/Syrinx.hpp"  // (lot 2412 moteurs) SYRINX
#include "../racine/Sid.hpp"  // (lot 2412 moteurs) SID
#include "../racine/Oscar.hpp"  // (lot 2412 moteurs) OSCAR
#include "../racine/Monomachine.hpp"  // (lot 2412 basses) MONOMACH
#include "../racine/Mother32.hpp"  // (lot 2412 basses) MOTHER32
#include "../racine/Sub37.hpp"  // (lot 2412 basses) SUB 37
#include "../racine/MicroBrute.hpp"  // (lot 2412 basses) MBRUTE
#include "../racine/Traveler.hpp"  // (2026-12-25, moteurs 4)
#include "../racine/Cs30.hpp"
#include "../moteurs/puces/Corps.hpp"  // (2026-12-25, moteurs 5) BUZZER FM DAC RASP CHAIN 1 BIT GENDY
#include "../moteurs/Plaits.hpp"  // (lot 2412 moteurs 2) MACRO
#include "../moteurs/Braids.hpp"  // (lot 2412 moteurs 2) MACRO B
#include "../moteurs/Loquelic.hpp"  // (lot 2412 moteurs 2) LOQUEL
#include "../moteurs/Manis.hpp"  // (lot 2412 moteurs 2) MANIS
#include "../moteurs/Cursus.hpp"  // (lot 2412 moteurs 2) CURSUS
#include "../moteurs/Hertz.hpp"  // (lot 2412 moteurs 2) HERTZ
#include "../moteurs/Piston.hpp"  // (lot 2412 moteurs 2) PISTON
#include "../moteurs/Shifter.hpp"  // (lot 2412 moteurs 2) SHIFTER
#include "../moteurs/Cluster.hpp"  // (lot 2412 moteurs 3) CLUSTER
#include "../moteurs/Blippoo.hpp"  // (lot 2512, circuits)
#include "../moteurs/Punk.hpp"
#include "../moteurs/Lpc.hpp"
#include "../moteurs/Sam.hpp"
#include "../../core/Analog.hpp"

namespace spore {

constexpr float kC4 = 261.6256f;

/// The note as the body hears it, at one sample.
struct NoteIn {
	float pitch = -2.f;    // volts, 0 V = C4: the note, the octave and the tune of the sound (the target)
	float glided = -2.f;   // the same after the glide
	bool gate = false;
	bool trigger = false;  // a new attack at this sample
	bool slide = false;    // the note was slid into: no new attack
	float accent = 0.f;    // 0..1, the velocity and the Accent button through Vel>Acc
	float snap = 0.f;      // semitones the SNAP adds to the pitch at this sample
};

/// What the pressure and the LFO add, in the travel of the knobs; `pitch` in
/// semitones, `tone` to TONE 1, `level` a gain on the body.
struct Mods {
	float cutoff = 0.f, drive = 0.f, reso = 0.f;
	float pitch = 0.f, tone = 0.f, level = 1.f;
	// (2026-11-12) The LFO+'s second destination: the SUB's level (a gain),
	// the dose A<>B (added to the morph). The bodies never read them.
	float sub = 1.f, morph = 0.f;
	float fold = 0.f;  // (corr rythme, C13) the LFO+'s FOLD, added to the body's FOLD
	/// Two sets in between (the one body that plays a morph of one family).
	static Mods between(const Mods& a, const Mods& b, float m) {
		Mods o;
		o.fold = a.fold + (b.fold - a.fold) * m;
		o.sub = a.sub + (b.sub - a.sub) * m;
		o.morph = a.morph + (b.morph - a.morph) * m;
		o.cutoff = a.cutoff + (b.cutoff - a.cutoff) * m;
		o.drive = a.drive + (b.drive - a.drive) * m;
		o.reso = a.reso + (b.reso - a.reso) * m;
		o.pitch = a.pitch + (b.pitch - a.pitch) * m;
		o.tone = a.tone + (b.tone - a.tone) * m;
		o.level = a.level + (b.level - a.level) * m;
		return o;
	}
};

/// The cutoff law of the filters SPORE drives (the source families): 25 Hz to
/// 19 kHz over the knob, Env Amt up to six octaves at the top of the contour,
/// KEY TRK an octave per volt above C2.
inline float sourceCutoffHz(float knob, float env, float envAmt, float accent, float keyTrk, float pitch) {
	float oct = 9.6f * clampf(knob, 0.f, 1.2f) + 6.f * clampf(envAmt, 0.f, 1.f) * (1.f + accent) * env + keyTrk * (pitch + 2.f);
	return clampf(25.f * std::exp2(oct), 20.f, 20000.f);
}

// --- SUB 808 ----------------------------------------------------------------------------
struct Sub808Source {
	r1000::Bd808 drum;
	float sr = 48000.f;
	void setSampleRate(float rate) { sr = rate; }
	void reset() { drum = r1000::Bd808(); }
	void strike(float velocity) { drum.trigger(velocity); }
	float tuneAt = -1e30f, tuneIs = 0.f, decayAt = -1e30f, decayIs = 0.f;
	/// `hz` the pitch with the glide, `ring` seconds for the ring to fall by 1/e.
	float process(float hz, float ring, float click, float satur, float tone = 0.5f, float satGain = 4.f) {
		r1000::Controls c;
		// The tune control is +/-6 semitones around 49.5 Hz on the machine:
		// beyond its travel the same law gives any note.
		if (hz != tuneAt) {  // (relecture) once per move of the pitch, the same to the bit
			tuneAt = hz;
			tuneIs = 0.5f + std::log2(std::max(hz, 8.f) / 49.5f);
		}
		c.tune = tuneIs;
		// Decay sets the Q of the bridged-T: tau = Q / (pi f).
		float q = 3.14159265f * std::max(hz, 8.f) * std::max(ring, 0.01f);
		if (q != decayAt) {
			decayAt = q;
			decayIs = std::log(std::max(q, 0.5f) / 2.3f) / std::log(300.f / 2.3f);
		}
		c.decay = decayIs;
		c.c1 = tone;  // (r2) NATIVE Tone
		c.c2 = click;
		float y = drum.step(c, sr);
		if (satur > 0.f) {
			const r1000::DiodeClip& clip = r1000::shaperBd909();
			float d = 1.f + (satGain - 1.f) * satur;  // (r2) NATIVE Sat Gain (4: the 3 of before)
			y += satur * (clip.shape(clampf(y * d * 0.5f, -1.f, 1.f)) * 0.9f - y);
		}
		return 5.f * y;
	}
};

// --- ACID: the whole TB-303 voice ---------------------------------------------------------
// (lot 0812H, modules) SLOW: the envelope of Slow Acid (instruments/SlowEnv.hpp)
// in FILT ENV IN (and VCA ENV IN), as the module did next to the TB-303.
struct AcidVoice {
	tb303::Voice voice;
	slowacid::Envelope slow;
	slowacid::Settings slowSet;
	float slowRise = -1.f, slowFall = -1.f;  // the knobs the times were taken from
	void setSampleRate(float sr) { voice.setSampleRate(sr); }
	void reset() {
		voice.reset();
		slow.reset();
	}
	/// SLOW `mode` (1 RISE, 2 CLOSE, 3 RISE VCA, 4 CLOSE VCA) on the 303's inputs.
	void slowInto(tb303::VoiceInputs& v, int mode, float rise, float fall, float curve, float dt) {
		if (rise != slowRise) {
			slowRise = rise;
			slowSet.rise = slowacid::seconds(rise);
		}
		if (fall != slowFall) {
			slowFall = fall;
			slowSet.fall = slowacid::seconds(fall);
		}
		slowSet.shape = curve;
		slowSet.closes = mode == 2 || mode == 4;
		v.filterEnv = 10.f * slow.process(v.gate, slowSet, dt);
		v.filterEnvOn = true;
		if (mode >= 3) {
			v.vcaEnvIn = 10.f * slow.vcaOut();
			v.vcaEnvOn = true;
		}
	}
};

// --- MOOG: the whole Model D ----------------------------------------------------------------
struct MoogVoice {
	modeld::Engine engine;
	modeld::Params p;
	MoogVoice() { p = modeld::openingPanel(); }
	void setSampleRate(float sr) { engine.setSampleRate(sr); }
	void reset() { engine.reset(); }
};

// --- REESE: the Super Saw ------------------------------------------------------------------
struct ReeseSource {
	jp8000::SuperSaw saw;
	jp8000::SuperSawControl control;
	jp8000::Bridge bridge;
	jp8000::Noise random;
	double step = jp8000::kOscRate / 48000.0;
	void setSampleRate(float sr) { step = jp8000::kOscRate / static_cast<double>(sr); }
	void reset() {
		saw.clearFilter();
		bridge.reset();
	}
	void start(bool fixed) {
		if (fixed)
			saw.startFixed();
		else
			saw.start(random);
	}
	float process(float hz, float detune, float mix) {
		control.set(hz, detune * 127.f, mix * 127.f);
		return 5.f * bridge.process(step, [this]() { return saw.process(control); });
	}
};

// --- FM: two operators of the DX7 -------------------------------------------------------------
struct FmSource {
	fm7::Engine engine;
	fm7::Patch patch;
	fm7::Controls controls;
	uint8_t ratio = 255, index = 255, decay = 255, sustain = 255, sync = 255;
	// (r2) the NATIVE settings: modulator detune, carrier coarse, modulator fine, velocity, carrier release.
	uint8_t fb = 255, carCoarse = 255, modFine = 255, velSens = 255, carRel = 255;
	static constexpr uint8_t kCoarse[8] = {0, 1, 2, 3, 4, 5, 6, 7};  // 0 is 0.5

	FmSource() { build(0.25f, 0.5f, 0.4f, 0.f, true); }
	void setSampleRate(float sr) { engine.setSampleRate(sr); }
	void reset() {}  // the voice is let go by the gate: nothing to empty here
	/// Algorithm 1: operator 2 into operator 1; the other four are switched off.
	void build(float tone1, float tone2, float decayKnob, float sustainKnob, bool keySync, uint8_t nFb = 7, uint8_t nCar = 1, uint8_t nFine = 0,
	           uint8_t nVel = 3, uint8_t nRel = 45) {
		uint8_t r = static_cast<uint8_t>(clampi(static_cast<int>(tone1 * 7.999f), 0, 7));
		uint8_t i = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(tone2 * 99.f)), 0, 99));
		uint8_t d = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(92.f - decayKnob * 62.f)), 0, 99));
		uint8_t s = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(sustainKnob * 99.f)), 0, 99));
		uint8_t k = keySync ? 1 : 0;
		if (r == ratio && i == index && d == decay && s == sustain && k == sync && nFb == fb && nCar == carCoarse && nFine == modFine && nVel == velSens &&
		    nRel == carRel)
			return;
		fb = nFb;
		carCoarse = nCar;
		modFine = nFine;
		velSens = nVel;
		carRel = nRel;
		ratio = r;
		index = i;
		decay = d;
		sustain = s;
		sync = k;
		fm7::Patch p;
		p.algorithm = 0;
		p.feedback = 2;
		p.oscSync = k;
		// Operator 1, the carrier: open at once, held, a slow release (the
		// amplitude contour of SPORE shapes the note).
		fm7::OpPatch& c = p.op[0];
		const uint8_t cr[4] = {99, 99, 99, carRel}, cl[4] = {99, 99, 99, 0};
		std::memcpy(c.rate, cr, 4);
		std::memcpy(c.level, cl, 4);
		c.outputLevel = 99;
		c.coarse = carCoarse;
		c.on = 1;
		// Operator 2, the modulator: struck, then down to its sustain at the rate
		// of Decay: the metallic attack.
		fm7::OpPatch& m = p.op[1];
		const uint8_t mr[4] = {99, d, 99, 60};
		const uint8_t ml[4] = {99, s, s, 0};
		std::memcpy(m.rate, mr, 4);
		std::memcpy(m.level, ml, 4);
		m.outputLevel = i;
		m.coarse = kCoarse[r];
		m.fine = modFine;
		m.detune = fb;  // (r2) NATIVE Mod Det (7: none, as before)
		m.velocitySens = velSens;
		m.on = 1;
		for (int o = 2; o < fm7::kOps; o++) {
			p.op[o].outputLevel = 0;
			p.op[o].on = 0;
		}
		std::snprintf(p.name, sizeof(p.name), "SPORE FM");
		patch = p;
		engine.setPatch(patch);
	}
	float process(float pitch, bool gate, float velocity) {
		fm7::CvIn in;
		in.channels = 1;
		in.pitch[0] = pitch;
		in.gate[0] = gate ? 10.f : 0.f;
		in.velocity[0] = 10.f * clampf(velocity, 0.01f, 1.f);
		in.velocityOn = true;
		return engine.process(controls, in);
	}
};

// --- DUB: the whole Taurus ----------------------------------------------------------------------
struct DubVoice {
	taurus::Engine engine;
	taurus::Params p;
	DubVoice() {
		p.preset = taurus::VARIABLE;
		p.range = 0;
	}
	void setSampleRate(float sr) { engine.setSampleRate(sr); }
	void reset() { engine.reset(); }
};

// --- PLUCKED: the String of Plonk --------------------------------------------------------------
struct PluckedSource {
	plonk::Engine engine;
	float upAt = -99.f, up = 1.f;  // (lot 24)
	float params[plonk::P_COUNT];
	PluckedSource() {
		plonk::defaultParams(params);
		params[plonk::P_R_TYPE] = static_cast<float>(plonk::STRING);
		params[plonk::P_POLYPHONY] = 1.f;
		params[plonk::P_OCTAVE] = 4.f;
		params[plonk::P_MIX] = 0.f;          // the mallet alone
		params[plonk::P_R_TONE] = 40.f;      // the partials die faster as they rise: wood
		params[plonk::P_VEL_MODE] = 1.f;     // dynamics
	}
	void setSampleRate(float sr) { engine.setSampleRate(sr); }
	void reset() { engine.reset(); }
	/// (r2) The NATIVE settings: the object, its tone, inharmonicity, the noise of the exciter, the low cut, the pitch envelope.
	void natives(float type, float tone, float inharm, float noise, float lowCut, float penv) {
		params[plonk::P_R_TYPE] = type;
		params[plonk::P_R_TONE] = tone;
		params[plonk::P_R_INHARM] = inharm;
		params[plonk::P_MIX] = noise;
		params[plonk::P_R_LOWCUT] = lowCut;
		params[plonk::P_R_PENV_AMT] = penv;
	}
	float process(float pitch, bool gate, float velocity, float decayKnob, float position, float stiffness) {
		params[plonk::P_R_DECAY] = clampf(decayKnob, 0.f, 1.f) * 127.f;
		params[plonk::P_R_POSITION] = clampf(position, 0.f, 1.f) * 127.f;
		params[plonk::P_STIFFNESS] = clampf(stiffness, 0.f, 1.f) * 127.f;
		plonk::Controls c;
		c.params = params;
		c.pitchCv = pitch;
		c.trig = gate ? 10.f : 0.f;
		c.vel = 5.f * clampf(velocity, 0.05f, 1.f);
		c.velPatched = true;
		plonk::Outputs o;
		engine.process(c, o);
		// (lot 24) Its bar dies faster as it is shorter: over A3 it fell by 5 dB at A5, 11 at A6. Held up.
		if (pitch != upAt) {
			upAt = pitch;
			const float over = clampf(pitch + 0.25f, 0.f, 3.5f);
			up = over > 0.f ? std::pow(10.f, 0.06f * over * over) : 1.f;
		}
		return up * o.out;
	}
};

// --- ROLLING: the formant oscillator of Mangrove -------------------------------------------------
struct RollingSource {
	mangrove::Channel channel;
	mangrove::Controls c;
	RollingSource() {
		c.constant = mangrove::CONSTANT_WAVE;
		c.airAmount = 0.f;
		c.acOut = true;
		c.air = 0.62f;
	}
	void setSampleRate(float sr) { channel.setSampleRate(sr); }
	void reset() { channel.reset(); }
	float process(float pitch, bool gate, float formant, float barrel, bool phaseReset) {
		c.formant = clampf(0.15f + 0.55f * formant, 0.f, 1.f);
		c.barrel = clampf(barrel, 0.f, 1.f);
		c.phaseReset = phaseReset;
		mangrove::Inputs in;
		in.v8 = pitch;
		in.gate = gate ? 10.f : 0.f;
		mangrove::Outputs o;
		channel.process<false>(c, in, o);
		return o.formant;
	}
};

// --- the plain oscillators ------------------------------------------------------------------------
// Six families of one or two oscillators, each those of a replica, nothing of
// SPORE's own but the mix of the two and the mapping of TONE 1 / TONE 2. They
// go through the Filter control and the two contours like the other sources.
// The LFO's PWM / TONE destination moves TONE 1: the width of SQUARE (PWM), the
// ratio of SYNC (the sync sweep), the fold of TRI, the wave of WAVETABLE...

/// SAW: the CEM3340 core of the SH-101 replica (sh101::Vco, its sawtooth with
/// the two-sample correction of its step), once, or twice with the second one
/// detuned. TONE 1 Detune: up to 50 cents (the square of the knob: fine at the
/// bottom); TONE 2 Osc 2: the level of the second (0 = one oscillator).
struct SawSource {
	sh101::Vco osc[2];
	float dt = 1.f / 48000.f;
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() {
		osc[0].reset();
		osc[1].reset();
		osc[1].phase = 0.37f;  // the two do not start as one
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	core::fast::KeptExp2 detuned;  // (relecture)
	float process(float hz, float detune, float mix, float detMax = 50.f) {
		float cents = detMax * detune * detune;
		osc[0].process(hz * dt, 0.5f, sh101::SUB_1OCT);
		float y = osc[0].saw;
		if (mix > 0.001f) {
			osc[1].process(hz * detuned(cents / 1200.f) * dt, 0.5f, sh101::SUB_1OCT);
			y = (y + mix * osc[1].saw) / (1.f + 0.6f * mix);
		}
		return 4.f * y;
	}
};

/// SQUARE: the same SH-101 VCO, its pulse (the comparator against the width)
/// and its sub-oscillator one octave down. TONE 1 Width: 50 % at 0 down to 5 %
/// at the top (where PWM sweeps); TONE 2 Sub Sqr: the level of the sub square.
struct SquareSource {
	sh101::Vco osc;
	float dt = 1.f / 48000.f;
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() { osc.reset(); }
	void start(bool fixed) {
		if (fixed)
			osc.reset();
	}
	float process(float hz, float width, float sub, float pwMax = 0.45f) {
		osc.process(hz * dt, 0.5f - pwMax * clampf(width, 0.f, 1.f), sh101::SUB_1OCT);
		return 4.f * (osc.pulse + 0.8f * clampf(sub, 0.f, 1.f) * osc.sub) / (1.f + 0.5f * sub);
	}
};

/// TRI: the shaped oscillators of the JP-8000 (jp8000::OscSection, computed at
/// its 44.1 kHz and brought to Rack's rate by its own converter, as REESE).
/// Oscillator 1 is its TRIANGLE, whose SHAPE folds it (a triangle, thinner,
/// then folded by a sine: "more overtones"); oscillator 2 its SAW with SHAPE at
/// the top, "nearly a sine", synced to the first. TONE 1 Fold: the SHAPE of the
/// triangle; TONE 2 Sine: from the folded triangle to the sine (OSC BALANCE).
struct TriSource {
	jp8000::OscSection osc;
	jp8000::OscControl control;
	jp8000::Bridge bridge;
	jp8000::Noise random;
	double step = jp8000::kOscRate / 48000.0;
	float foldSet = -1.f;
	TriSource() {
		control.wave1 = jp8000::W1_TRIANGLE;
		control.shape2.setSaw(1.f);
		control.sync = true;
	}
	void setSampleRate(float sr) { step = jp8000::kOscRate / static_cast<double>(sr); }
	void reset() {
		bridge.reset();
		osc.osc1.reset(jp8000::startPhase(jp8000::SHAPE_TRIANGLE), true);
		osc.osc2.reset(0.0, true);
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	float process(float hz, float fold, float sine, float sineLvl = 0.8f) {
		fold = clampf(fold, 0.f, 1.f);
		if (fold != foldSet) {
			foldSet = fold;
			control.shape1.setTriangle(fold);
		}
		control.inc1 = control.inc2 = clampf(hz, 0.f, 15000.f) / jp8000::kOscRate;
		sine = clampf(sine, 0.f, 1.f);
		control.gain1 = 1.f - sine;
		control.gain2 = sineLvl * sine;
		return 4.f * bridge.process(step, [this]() { return osc.process(control); });
	}
};

/// SYNC: the two VCOs of the Prophet-5 replica (prophet5::Vco), its hard sync:
/// oscillator A, whose sawtooth is heard, starts its ramp again every time B's
/// falls; B plays the note. TONE 1 Sync: A from the note up to three octaves
/// over it (the sweep a sync lead is played with); TONE 2 Osc B: B's own
/// sawtooth mixed in.
struct SyncSource {
	prophet5::Vco a, b;
	float dt = 1.f / 48000.f;
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() {
		a.reset();
		b.reset();
	}
	void start(bool fixed) {
		if (fixed) {
			a.restart(0.5f);
			b.restart(0.5f);
		}
	}
	core::fast::KeptExp2 synced;  // (relecture)
	float process(float hz, float sync, float mixB, float octaves = 3.f) {
		float ratio = synced(octaves * clampf(sync, 0.f, 1.f));
		b.process(hz * dt, 0.5f);
		a.process(hz * ratio * dt, 0.5f, b.fell, b.fellAgo);
		mixB = clampf(mixB, 0.f, 1.f);
		// The ramps go from 0 to 1: centred here.
		return 4.f * ((2.f * a.saw - 1.f) + mixB * (2.f * b.saw - 1.f)) / (1.f + 0.6f * mixB);
	}
};

/// SUPERSAW: the JP-8000 as it is known for it (jp8000::OscSection): the Super
/// Saw on oscillator 1, its MIX high (the six side sawtooths loud), and its
/// oscillator 2, a sawtooth an octave down, under it. TONE 1 Detune: the
/// Super Saw's DETUNE; TONE 2 Sub Saw: the level of oscillator 2 (OSC BALANCE).
/// (REESE is the Super Saw alone, its MIX on TONE 2.)
struct SuperSawSource {
	jp8000::OscSection osc;
	jp8000::OscControl control;
	jp8000::Bridge bridge;
	jp8000::Noise random;
	double step = jp8000::kOscRate / 48000.0;
	SuperSawSource() { control.wave1 = jp8000::W1_SUPER_SAW; }
	void setSampleRate(float sr) { step = jp8000::kOscRate / static_cast<double>(sr); }
	void reset() {
		bridge.reset();
		osc.superSaw.clearFilter();
	}
	void start(bool fixed) {
		if (fixed) {
			osc.superSaw.startFixed();
			osc.osc1.reset(0.0, false);
			osc.osc2.reset(jp8000::startPhase(jp8000::SHAPE_SAW), false);
		}
		else
			osc.seed(random);
	}
	float process(float hz, float detune, float sub, float ssMix = 100.f) {
		hz = clampf(hz, 0.f, 15000.f);
		control.superSaw.set(hz, 127.f * clampf(detune, 0.f, 1.f), ssMix);
		control.inc1 = hz / jp8000::kOscRate;
		control.inc2 = 0.5 * control.inc1;
		sub = clampf(sub, 0.f, 1.f);
		control.gain1 = 1.f;
		control.gain2 = 0.7f * sub;
		return 4.f * bridge.process(step, [this]() { return osc.process(control); }) / (1.f + 0.4f * sub);
	}
};

/// WAVETABLE: the wave memory of the PPG Wave 2.2 replica (wave22::WaveStore:
/// its sixteen tables of 64 waves of 128 bytes, built once). As on the
/// machine one wave of the table plays at a time, never a mixture: the wave
/// changes in steps, here at the start of a cycle (no click). The wave is read
/// between its bytes (SPORE's: the PPG reads it at 195 kHz behind a filter).
/// TONE 1 Wave: the place in the table (0..59, the course through it); TONE 2
/// Table: which of the sixteen (Reso Sweep, Sine to Saw, Drawbars, Vowels...).
struct WaveSource {
	const wave22::WaveStore* store = nullptr;
	double phase = 0.0;
	float dt = 1.f / 48000.f;
	int table = 1, wave = 0;
	WaveSource() { store = &wave22::WaveStore::get(); }  // built here, never on the audio thread
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() { phase = 0.0; }
	void start(bool fixed) {
		if (fixed)
			phase = 0.0;
	}
	static int tableOf(float x) { return clampi(static_cast<int>(clampf(x, 0.f, 1.f) * (wave22::kOwnTables - 0.001f)), 0, wave22::kOwnTables - 1); }
	static int waveOf(float x) { return clampi(static_cast<int>(std::lround(clampf(x, 0.f, 1.f) * (wave22::kSweepWaves - 1))), 0, wave22::kSweepWaves - 1); }
	float process(float hz, float where, float which) {
		phase += static_cast<double>(clampf(hz, 0.f, 15000.f) * dt);
		if (phase >= 1.0) {
			phase -= std::floor(phase);
			table = tableOf(which);
			wave = waveOf(where);
		}
		const uint8_t* w = store->own[table][wave];
		double x = phase * wave22::kWaveLength;
		int i = static_cast<int>(x);
		float f = static_cast<float>(x - i);
		float s0 = w[i & (wave22::kWaveLength - 1)], s1 = w[(i + 1) & (wave22::kWaveLength - 1)];
		return 4.f * ((s0 + (s1 - s0) * f) - 127.5f) / 127.5f;
	}
};

/// SINE (SPORE's own, 2026-11-02: no replica plays a pure sine): a sine on
/// the note, nothing else at 0. TONE 1 Harm 2: its second harmonic (the sine
/// heard on small speakers); TONE 2 Oct Up: a sine an octave up, in phase.
struct SineSource {
	double phase = 0.0;
	float dt = 1.f / 48000.f;
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() { phase = 0.0; }
	void start(bool fixed) {
		if (fixed)
			phase = 0.0;
	}
	float process(float hz, float harm2, float octUp) {
		phase += static_cast<double>(clampf(hz, 0.f, 15000.f) * dt);
		phase -= std::floor(phase);
		float x = static_cast<float>(phase) * 6.2831853f;
		harm2 = clampf(harm2, 0.f, 1.f);
		octUp = clampf(octUp, 0.f, 1.f);
		// The second harmonic as a waveshaper would make it (in phase with the
		// fundamental's peaks), and the octave up as a second oscillator.
		float y = std::sin(x) + 0.5f * harm2 * (1.f - std::cos(2.f * x)) - 0.25f * harm2 + 0.6f * octUp * std::sin(2.f * x);
		return 4.f * y / (1.f + 0.4f * harm2 + 0.5f * octUp);
	}
};
/// BASIC (SPORE's own, 2026-11-02): the waves of a plain synthesizer and of
/// a home organ on one knob, band-limited (polyBLEP on the saw's step and on
/// the edges of the pulses, the triangle by integration of the square).
/// TONE 1 Wave: eight waves, one every 1/7 of the travel, crossfaded in
/// between: SINE, TRIANGLE, SAW, SQUARE, PULSE 25 %, PULSE 10 % (thin, nasal),
/// HALF SINE (the sine with its lower half cut: a soft octave in it, a tuba),
/// ORGAN (8', 4', 2 2/3', 2' drawbars); TONE 2 Osc 2: a second one, the same
/// wave, 8 cents up.
struct BasicSource {
	static constexpr int kWaves = 8;
	static constexpr const char* kWaveNames[kWaves] = {"Sine", "Triangle", "Saw", "Square", "Pulse 25", "Pulse 10", "HalfSine", "Organ"};
	static constexpr const char* kWaveAbbrev[kWaves] = {"Sin", "Tri", "Saw", "Sqr", "P25", "P10", "Hlf", "Org"};
	/// The place of Tone 1 among the eight: 0..7, the fraction the crossfade.
	static float placeOf(float x) { return clampf(x, 0.f, 1.f) * (kWaves - 1); }
	struct Osc {
		double phase = 0.0;
		float tri = 0.f;  // the leaky integral of the square
		static float blep(float t, float dt) {
			if (t < dt) {
				t /= dt;
				return t + t - t * t - 1.f;
			}
			if (t > 1.f - dt) {
				t = (t - 1.f) / dt;
				return t * t + t + t + 1.f;
			}
			return 0.f;
		}
		/// A pulse up for `width` of the cycle, its mean taken out.
		static float pulse(float t, float width, float dt) {
			float t2 = t + 1.f - width;
			t2 -= std::floor(t2);
			return (t < width ? 1.f : -1.f) + blep(t, dt) - blep(t2, dt) - (2.f * width - 1.f);
		}
		float wave(int w, float t, float inc, float saw, float sq, float sine) const {
			switch (w) {
				case 0: return sine;
				case 1: return tri;
				case 2: return saw;
				case 3: return sq;
				case 4: return 0.85f * pulse(t, 0.25f, inc);
				case 5: return 0.75f * pulse(t, 0.1f, inc);
				case 6: return 1.6f * (std::max(sine, 0.f) - 0.3183099f);  // its mean, 1/pi, taken out
				default: {
					float x = 6.2831853f * t;
					return 0.55f * (sine + 0.75f * std::sin(2.f * x) + 0.5f * std::sin(3.f * x) + 0.375f * std::sin(4.f * x));
				}
			}
		}
		float process(float inc, float place) {
			phase += inc;
			phase -= std::floor(phase);
			float t = static_cast<float>(phase);
			float saw = 2.f * t - 1.f - blep(t, inc);
			float t2 = t + 0.5f;
			t2 -= std::floor(t2);
			float sq = (t < 0.5f ? 1.f : -1.f) + blep(t, inc) - blep(t2, inc);
			tri = 0.999f * tri + 4.f * inc * sq;
			float sine = std::sin(6.2831853f * t);
			int w = clampi(static_cast<int>(place), 0, kWaves - 1);
			float f = place - static_cast<float>(w);
			float a = wave(w, t, inc, saw, sq, sine);
			if (f <= 0.f || w == kWaves - 1)
				return a;
			return a + (wave(w + 1, t, inc, saw, sq, sine) - a) * f;
		}
	};
	Osc osc[2];
	float dt = 1.f / 48000.f;
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() {
		osc[0] = Osc();
		osc[1] = Osc();
		osc[1].phase = 0.37;
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	float process(float hz, float wave, float mix, float ratio2 = 1.004631f) {
		float inc = clampf(hz, 0.f, 15000.f) * dt;
		float place = placeOf(wave);
		float y = osc[0].process(inc, place);
		mix = clampf(mix, 0.f, 1.f);
		if (mix > 0.001f)
			y = (y + mix * osc[1].process(inc * ratio2, place)) / (1.f + 0.6f * mix);
		return 4.f * y;
	}
};

/// CZ PD (2026-11-02): phase distortion, the waves of the CZ-101's chip. The
/// counter, the bend of the phase and the window are the uPD933's own
/// (cz101::Upd933::transfer, windowAt, and its table of (1 - cos) / 2), read
/// at the host rate between two steps of the counter (the chip makes 40 kHz
/// and holds them; no envelope of the chip here: SPORE's contours do it).
/// TONE 1 DCW: how far the phase is bent (0 a sine, the top the full wave),
/// opened further by the filter contour through Env Amt, as the CZ's DCW
/// envelope does; TONE 2 Wave: the eight of the panel, SAW, SQUARE, PULSE,
/// DOUBLE SINE, SAW-PULSE, RESONANCE I, II, III (the cosine at 1 + DCW / 64
/// times the note, under a saw, a triangle, a trapezoid window). A steady
/// voltage the windows leave is taken out at 5 Hz.
struct CzSource {
	static constexpr int kWaves = 8;
	static constexpr const char* kWaveNames[kWaves] = {"Saw", "Square", "Pulse", "DblSine", "SawPulse", "Reso 1", "Reso 2", "Reso 3"};
	static constexpr int kWave[kWaves] = {cz101::Upd933::W_SAW, cz101::Upd933::W_SQUARE, cz101::Upd933::W_PULSE,
		cz101::Upd933::W_DOUBLE_SINE, cz101::Upd933::W_SAW_PULSE, cz101::Upd933::W_RESONANCE, cz101::Upd933::W_RESONANCE,
		cz101::Upd933::W_RESONANCE};
	static constexpr int kWindow[kWaves] = {cz101::Upd933::WIN_NONE, cz101::Upd933::WIN_NONE, cz101::Upd933::WIN_NONE,
		cz101::Upd933::WIN_NONE, cz101::Upd933::WIN_NONE, cz101::Upd933::WIN_SAW, cz101::Upd933::WIN_TRIANGLE,
		cz101::Upd933::WIN_TRAPEZOID};
	/// The DCW the chip takes at most (the pivot of the bend stays above 0).
	static constexpr int kDcwMax = 1016;
	static int waveOf(float x) { return clampi(static_cast<int>(std::lround(clampf(x, 0.f, 1.f) * (kWaves - 1))), 0, kWaves - 1); }
	float cosine[0x800];
	double phase = 0.0;
	float dt = 1.f / 48000.f, dc = 0.f, dcCoef = 0.f;
	int wave = 0;
	CzSource() {
		cz101::Upd933* chip = new cz101::Upd933();  // its table, built here, never on the audio thread
		for (int i = 0; i < 0x800; i++)
			cosine[i] = chip->cosine[i] / 4095.f;
		delete chip;
	}
	void setSampleRate(float sr) {
		dt = 1.f / sr;
		dcCoef = 1.f - std::exp(-2.f * 3.14159265f * 5.f * dt);
	}
	void reset() {
		phase = 0.0;
		dc = 0.f;
	}
	void start(bool fixed) {
		if (fixed)
			phase = 0.0;
	}
	/// The chip's sample at counter position `pos` (0..0x7ff), 0..1.
	float at(int w, int pos, int dcw) const {
		float s = cosine[cz101::Upd933::transfer(kWave[w], pos & 0x7ff, dcw)];
		int win = cz101::Upd933::windowAt(kWindow[w], pos & 0x7ff);
		return win ? s * static_cast<float>(0x800 - win) / 0x800 : s;
	}
	float process(float hz, float dcwKnob, float which) {
		phase += static_cast<double>(clampf(hz, 0.f, 15000.f) * dt);
		if (phase >= 1.0) {
			phase -= std::floor(phase);
			wave = waveOf(which);
		}
		int dcw = clampi(static_cast<int>(clampf(dcwKnob, 0.f, 1.f) * kDcwMax), 0, kDcwMax);
		double x = phase * 0x800;
		int pos = static_cast<int>(x);
		float f = static_cast<float>(x - pos);
		float s0 = at(wave, pos, dcw);
		// The step after, unless the cycle starts again there (a reset of the
		// resonance waves is a step, not a slope).
		float s1 = pos + 1 < 0x800 ? at(wave, pos + 1, dcw) : s0;
		// Centred as the chip centres it: half the volume taken off.
		float y = 1.f - 2.f * (s0 + (s1 - s0) * f);
		dc += dcCoef * (y - dc);
		return 4.f * (y - dc);
	}
};

/// WEST (2026-11-02): the complex oscillator of the Easel (easel/Easel.hpp),
/// as its engine runs it, four times the host rate brought back by its FIR:
/// the sine shaped from its triangle into the timbre circuit of card 9
/// (easel::Folder, the five deadband cells, the diodes, C3), and the linear
/// FM of card 7 from the modulation oscillator, a triangle on the note (so
/// that the folds and the sidebands stay harmonics of it). TONE 1 Timbre:
/// the drive of the folder, from the plain sine to past its fifth fold
/// (kTimbreDriveMin..Max); TONE 2 FM Index: the depth of the FM, fmDeviation()'s
/// law, kept under 100 % (the oscillator stops beyond it on the machine).
struct WestSource {
	easel::Folder folder;
	easel::Decimator down;
	float phaseOsc = 0.f, phaseMod = 0.f;
	float sr = 48000.f, foldLp = 0.f;
	/// The index at which the deviation reaches 100 % (fmDeviation = 1).
	static float maxIndex() { return std::pow(1.f / easel::kFmMax, 1.f / easel::kFmLaw); }
	void setSampleRate(float rate) {
		sr = rate;
		foldLp = 1.f - std::exp(-2.f * easel::kPi * easel::Folder::kCutoff / (rate * easel::kOversample));
	}
	void reset() {
		folder.reset();
		down.buf.fill(0.f);  // its taps stay (built with the body)
		down.pos = 0;
		phaseOsc = phaseMod = 0.f;
	}
	void start(bool fixed) {
		if (fixed)
			phaseOsc = phaseMod = 0.f;
	}
	float process(float hz, float timbre, float index, float modRatio = 1.f) {
		float d0 = clampf(hz, 0.f, 15000.f) / (sr * easel::kOversample);
		float drive = easel::lerp(easel::kTimbreDriveMin, easel::kTimbreDriveMax, clampf(timbre, 0.f, 1.f));
		float fm = easel::fmDeviation(clampf(index, 0.f, 1.f) * maxIndex());
		for (int i = 0; i < easel::kOversample; i++) {
			phaseMod += d0 * modRatio;
			if (phaseMod >= 1.f)
				phaseMod -= std::floor(phaseMod);
			float mod = 4.f * std::fabs(phaseMod - 0.5f) - 1.f;
			phaseOsc += std::min(d0 * std::max(0.f, 1.f + fm * mod), 0.45f);
			if (phaseOsc >= 1.f)
				phaseOsc -= 1.f;
			down.push(folder.step(std::sin(2.f * easel::kPi * phaseOsc) * drive, foldLp));
		}
		return 4.f * down.read();
	}
};

/// X-MOD (2026-11-02): two VCOs of the ARP 2600 (model2600::Vco, arp2600/
/// Vco.hpp), the sine of VCO-2 into the exponential FM input of VCO-1, whose
/// sawtooth is heard: the growl of a 2600 patched on itself. Exponential FM
/// raises the mean pitch (by I0 of the depth in nepers): SPORE's part is to
/// lower VCO-1 by that much, so that the pair stays on the note and its
/// partials on its harmonics (the 1 % of third harmonic of the 2600's sine is
/// left out of that mean: a drift of a hundredth of the fundamental at most). TONE 1 X-Mod: the depth, up to three octaves
/// each way; TONE 2 Ratio: VCO-2 at half the note, the note, twice, three times.
struct XmodSource {
	static constexpr int kRatios = 4;
	static constexpr float kRatio[kRatios] = {0.5f, 1.f, 2.f, 3.f};
	static constexpr const char* kRatioNames[kRatios] = {"x1/2", "x1", "x2", "x3"};
	static constexpr float kDepthOctaves = 3.f;
	static int ratioOf(float x) { return clampi(static_cast<int>(std::lround(clampf(x, 0.f, 1.f) * (kRatios - 1))), 0, kRatios - 1); }
	model2600::Vco vco1, vco2;
	float dt = 1.f / 48000.f;
	float depthSet = -1.f, mean = 1.f;
	/// The modified Bessel function I0: the mean of exp(a sin) over a cycle.
	static float besselI0(float a) {
		float sum = 1.f, term = 1.f;
		for (int k = 1; k < 16; k++) {
			term *= (0.5f * a / k) * (0.5f * a / k);
			sum += term;
		}
		return sum;
	}
	XmodSource() { vco2.random.seed(0x5BD1E995u); }
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() {
		vco1.reset(0.f);
		vco2.reset(0.f);
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	float process(float hz, float depth, float ratio) {
		float oct = kDepthOctaves * clampf(depth, 0.f, 1.f);
		if (oct != depthSet) {
			depthSet = oct;
			mean = besselI0(oct * 0.6931472f);
		}
		hz = clampf(hz, 0.f, 15000.f);
		// (2026-11-05, son) The two VCOs wander as on the 2600 (its kDriftCents)
		// with Core's "Analog character"; each its own way (VCO-2 is seeded
		// apart). Off: held, as before.
		float drift = core::analogOn() ? 1.f : 0.f;
		vco2.process(hz * kRatio[ratioOf(ratio)], dt, 0.5f, true, drift);
		float fm = oct * vco2.sine / model2600::kBalancedPeak;  // octaves
		vco1.process(hz * std::exp2(fm) / mean, dt, 0.5f, false, drift);
		// The ramp goes 0 to 10 V: centred here.
		return 0.8f * (vco1.saw - 0.5f * model2600::kSawVolts);
	}
};

// --- (2026-11-13, ultime) the monosynths of the house ---------------------------------------
// Seven families more, each the oscillators (or the whole voice) of a replica
// already in PushRack, held as the others are: nothing of the engines changed.
// The sources go through the filter chosen; their FAM INIT chooses the
// replica's own (MS-20 -> MS-20, SEM -> SEM, ODYSSEY -> ODYSSEY, PRO-ONE ->
// PROPHET: the same CEM3320, MONO/POLY -> POLYSIX: the same SSM2044, 2600 ->
// LADDER: the 4012 is a ladder). SH-101 is a whole voice (its IR3109 and its
// envelope inside). Their outputs are centred by a 5 Hz high-pass of SPORE's
// (the replicas' ramps run 0..1 or 0..10 V).
struct DcBlock {
	float x1 = 0.f, y1 = 0.f, k = 0.9993f;
	void setSampleRate(float sr) { k = 1.f - 2.f * 3.14159265f * 5.f / sr; }
	void reset() { x1 = y1 = 0.f; }
	float process(float x) {
		float y = x - x1 + k * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};

/// MS-20: VCO 1 and VCO 2 of the MS-20 replica (ms20::Vco). TONE 1 Wave: the
/// sawtooth into the square, then the pulse narrowing (the PW knob of VCO 1);
/// TONE 2 VCO 2: the level of VCO 2, a sawtooth 8 cents above (16' on 16').
struct Ms20Source {
	ms20::Vco v1, v2;
	float st = 1.f / 48000.f;
	DcBlock dc;
	void setSampleRate(float sr) {
		st = 1.f / sr;
		dc.setSampleRate(sr);
	}
	void reset() {
		v1 = ms20::Vco();
		v2 = ms20::Vco();
		v2.phase = 0.37f;  // as the replica: two free oscillators are never in step
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed) {
			v1.phase = 0.f;
			v2.phase = 0.37f;
		}
	}
	float process(float hz, float wave, float level2, float ratio2 = 1.0046f) {
		hz = clampf(hz, 0.f, 15000.f);
		v1.advance(hz, st);
		v2.advance(hz * ratio2, st);
		float w = clampf(wave, 0.f, 1.f);
		float a = w < 0.5f ? v1.saw() + (v1.pulse(0.5f) - v1.saw()) * (2.f * w) : v1.pulse(0.5f - 0.84f * (w - 0.5f));
		float y = a + clampf(level2, 0.f, 1.f) * v2.saw();
		return 4.f * dc.process(y);
	}
};

/// SEM: the two VCOs of the SEM replica (sem::Vco). TONE 1 Width: the sawtooth
/// into the pulse, then its width (the SEM's PW knob); TONE 2 Osc 2: the
/// second VCO, 7 cents above, and synced to the first past three quarters.
struct SemSource {
	sem::Vco a, b;
	float st = 1.f / 48000.f;
	DcBlock dc;
	void setSampleRate(float sr) {
		st = 1.f / sr;
		dc.setSampleRate(sr);
	}
	void reset() {
		a.reset();
		b.reset();
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	float process(float hz, float width, float osc2, float ratio2 = 1.0041f) {
		hz = clampf(hz, 0.f, 15000.f);
		float w = clampf(width, 0.f, 1.f);
		a.step(hz, st, 0.5f - 0.42f * w, false, 0.f);
		float o2 = clampf(osc2, 0.f, 1.f);
		bool sync = o2 > 0.75f && a.wrapped;
		b.step(hz * (o2 > 0.75f ? 1.f + 2.f * (o2 - 0.75f) * 4.f : ratio2), st, 0.5f, sync, a.wrapX);
		float sawA = 2.f * a.saw - 1.f, pulseA = 2.f * a.pulse - 1.f;
		float y = sawA + (pulseA - sawA) * std::min(1.f, 3.f * w) + std::min(1.f, 2.f * o2) * (2.f * b.saw - 1.f);
		return 3.5f * dc.process(y);
	}
};

/// ODYSSEY: the two VCOs of the Odyssey replica (odyssey::Vco), VCO 2 synced
/// to VCO 1 (its SYNC switch on). TONE 1 Sync: VCO 2 up to two octaves above,
/// the sync sweep; TONE 2 Osc Mix: VCO 1's sawtooth into VCO 2's.
struct OdysseySource {
	odyssey::Vco v1, v2;
	float dt = 1.f / 48000.f;
	DcBlock dc;
	void setSampleRate(float sr) {
		dt = 1.f / sr;
		dc.setSampleRate(sr);
	}
	void reset() {
		v1.reset();
		v2.reset();
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed) {
			v1.restart(0.5f);
			v2.restart(0.5f);
		}
	}
	core::fast::KeptExp2 synced;  // (relecture)
	float process(float hz, float sync, float mix, float octaves = 2.f) {
		hz = clampf(hz, 0.f, 15000.f);
		v1.process(hz * dt, 0.5f);
		v2.process(hz * synced(octaves * clampf(sync, 0.f, 1.f)) * dt, 0.5f, v1.fell, v1.fellAgo);
		float m = clampf(mix, 0.f, 1.f);
		float y = (1.f - m) * (2.f * v1.saw - 1.f) + m * (2.f * v2.saw - 1.f);
		return 4.f * dc.process(y);
	}
};

/// PRO-ONE: oscillators A and B of the Pro-One replica (proone::Vco), A synced
/// to B (A's sync on, B an octave under the note: the bass of the Pro-One).
/// TONE 1 Width: A's sawtooth into its pulse, the pulse narrowing; TONE 2 Osc
/// B: the level of B.
struct ProOneSource {
	proone::Vco a, b;
	float dt = 1.f / 48000.f;
	DcBlock dc;
	void setSampleRate(float sr) {
		dt = 1.f / sr;
		dc.setSampleRate(sr);
	}
	void reset() {
		a.reset();
		b.reset();
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed) {
			a.restart(0.5f);
			b.restart(0.5f);
		}
	}
	float process(float hz, float width, float levelB, float ratioB = 0.5f) {
		hz = clampf(hz, 0.f, 15000.f);
		b.process(ratioB * hz * dt, 0.5f);
		float w = clampf(width, 0.f, 1.f);
		a.process(hz * dt, 0.5f - 0.42f * w, b.fell, b.fellAgo);
		float sawA = 2.f * a.saw - 1.f, pulseA = 2.f * a.pulse - 1.f;
		float y = sawA + (pulseA - sawA) * std::min(1.f, 3.f * w) + clampf(levelB, 0.f, 1.f) * (2.f * b.saw - 1.f);
		return 3.5f * dc.process(y);
	}
};

/// MONO/POLY: the four VCOs of the Mono/Poly replica (monopoly::Vco) in its
/// MONO mode, the four on the note, spread. TONE 1 Detune: the spread (VCO 2
/// up, 3 down, 4 an octave under); TONE 2 Wave: the sawtooths into the pulses.
struct MonoPolySource {
	monopoly::Vco v[4];
	float dt = 1.f / 48000.f;
	DcBlock dc;
	void setSampleRate(float sr) {
		dt = 1.f / sr;
		dc.setSampleRate(sr);
	}
	void reset() {
		static const float kStart[4] = {0.f, 0.21f, 0.47f, 0.73f};
		for (int i = 0; i < 4; i++)
			v[i].reset(kStart[i]);
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	float process(float hz, float detune, float wave, float spread = 0.012f) {
		hz = clampf(hz, 0.f, 15000.f);
		float d = spread * clampf(detune, 0.f, 1.f);
		const float ratio[4] = {1.f, 1.f + d, 1.f - 0.8f * d, 0.5f * (1.f + 0.5f * d)};
		float w = clampf(wave, 0.f, 1.f);
		float y = 0.f;
		for (int i = 0; i < 4; i++) {
			monopoly::Vco::Out o;
			v[i].process(hz * ratio[i] * dt, 0.5f - 0.4f * w, -1.f, o);
			y += o.saw + (o.pulse - o.saw) * w;
		}
		return 1.6f * dc.process(y);
	}
};

/// 2600: the three VCOs of the ARP 2600 replica (model2600::Vco): VCO 1's
/// sawtooth, VCO 2's pulse, VCO 3's sawtooth an octave under. TONE 1 Detune:
/// VCO 2 and 3 away from the note; TONE 2 VCO 3: its level.
struct Arp2600Source {
	model2600::Vco v1, v2, v3;
	float dt = 1.f / 48000.f;
	DcBlock dc;
	Arp2600Source() {
		v2.random.seed(0x2600A2u);
		v3.random.seed(0x2600A3u);
	}
	void setSampleRate(float sr) {
		dt = 1.f / sr;
		dc.setSampleRate(sr);
	}
	void reset() {
		v1.reset(0.f);
		v2.reset(0.33f);
		v3.reset(0.66f);
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	float process(float hz, float detune, float level3, float level2 = 0.7f, float detMax = 0.01f) {
		hz = clampf(hz, 0.f, 15000.f);
		float d = detMax * clampf(detune, 0.f, 1.f);
		float drift = core::analogOn() ? 1.f : 0.f;
		v1.process(hz, dt, 0.5f, false, drift);
		v2.process(hz * (1.f + d), dt, 0.5f, false, drift);
		v3.process(0.5f * hz * (1.f - d), dt, 0.5f, false, drift);
		float y = v1.saw + level2 * v2.pulse + clampf(level3, 0.f, 1.f) * v3.saw;  // 0..10 V each, centred below
		return 0.35f * dc.process(y);
	}
};

/// SH-101: the whole voice of the SH-101 replica (sh101::Voice): its VCO, its
/// sub-oscillator, its IR3109 and its envelope (ADSR from AMPLI), the filter
/// from FILTRE. TONE 1 Wave: the sawtooth into the pulse (its sliders);
/// TONE 2 Sub: the sub-oscillator's level.
struct Sh101Voice {
	sh101::Voice voice;
	sh101::VoiceParams p;
	void setSampleRate(float sr) { voice.setSampleRate(sr); }
	void reset() { voice.reset(); }
};

/// (2026-11-13, ultime v2_a) BASIMILUS: the voice of the Basimilus Iteritas
/// Alter replica (bia::Engine, the header FORET already carries in
/// foret/bia/, included as it is), struck at each new note and tuned to it
/// (a slide bends the ringing voice), in SKIN; then SPORE's filter and amp
/// contour as every source. TONE 1 Harm: from one tone to the six modes;
/// TONE 2 Morph: the oscillators' wave, sine > triangle > saw > square; DECAY
/// (FILTRE) its ring, 10 ms to 8 s; an accent adds the noise of ATTACK
/// left of centre (the click).
struct BasimilusSource {
	bia::Engine voice;
	float sr = 48000.f;
	void setSampleRate(float rate) { sr = rate; }
	void reset() { voice.reset(); }
	bia::Controls controls(float pitch, float tone1, float tone2, float decay, float accent, float spread = 0.f, float fold = 0.f, int mode = bia::SKIN) const {
		bia::Controls c;
		c.pitch = pitch;  // octaves from C4, as SPORE's: ALTO puts 0 V on C4
		c.range = bia::ALTO;
		c.mode = mode;
		c.harm = clampf(tone1, 0.f, 1.f);
		c.morph = clampf(tone2, 0.f, 1.f);
		c.spread = spread;
		c.fold = fold;
		c.decay = clampf(decay, 0.f, 1.f);
		c.attack = 0.5f - 0.35f * clampf(accent, 0.f, 1.f);
		return c;
	}
	void strike(const bia::Controls& c) { voice.trigger(c); }
	float process(const bia::Controls& c) { return voice.process(c, static_cast<double>(sr)); }
};

/// (r1) SUBHARM: one VCO of the Subharmonicon replica (subh::Voice) and its two
/// subharmonic oscillators, locked to it (an exact division, as its dividers).
/// TONE 1 Sub 1: the divider of the first sub, 1/1 to 1/8 (up = deeper);
/// TONE 2 Sub 2: the second, 1/2 to 1/16. The VCO, the two subs at their
/// levels of the panel's mixer (est.: VCO 0.6, each sub 0.5), sawtooths.
struct SubharmSource {
	subh::Voice v;
	float st = 1.f / 48000.f;
	DcBlock dc;
	void setSampleRate(float sr) {
		st = 1.f / sr;
		dc.setSampleRate(sr);
	}
	void reset() {
		v.reset();
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed)
			v.reset();
	}
	float process(float hz, float sub1, float sub2, float vcoLvl = 0.6f, float subLvl = 0.5f, int wave = subh::WAVE_SAW) {
		hz = clampf(hz, 0.f, 12000.f);
		int div[2] = {1 + static_cast<int>(std::lround(7.f * clampf(sub1, 0.f, 1.f))), 2 + static_cast<int>(std::lround(14.f * clampf(sub2, 0.f, 1.f)))};
		float o[3];
		v.process(hz * st, div, wave, false, 0.f, o);
		return 2.6f * dc.process(vcoLvl * o[0] + subLvl * o[1] + subLvl * o[2]);
	}
};

/// (r1) DPO: the Dual Prismatic Oscillator replica (dpo::Engine), both VCOs on
/// the note, B into A's linear FM, A's FINAL (shape, then the folder) out;
/// each new note STRIKEs it (the vactrol opens the folder, as a hit on its
/// strip). TONE 1 Fold: the folder; TONE 2 FM B>A: the index (its vactrol).
struct DpoSource {
	dpo::Engine e;
	dpo::Params p;
	dpo::Inputs in;
	dpo::Outputs out;
	int strikeLeft = 0;
	float sr = 48000.f;
	DcBlock dc;
	DpoSource() {
		e.used = 32u;  // FINAL only: the other decimators are skipped
		p.shape = 0.5f;
		p.aLin = 0.7f;
		p.phaseReset = false;
	}
	void setSampleRate(float rate) {
		sr = rate;
		e.setSampleRate(rate);
		dc.setSampleRate(rate);
	}
	void reset() {
		e.reset();
		strikeLeft = 0;
		dc.reset();
	}
	void strike(float accent) {
		strikeLeft = std::max(1, static_cast<int>(sr * 0.003f));
		in.strike = 2.5f + 2.5f * clampf(accent, 0.f, 1.f);
	}
	float process(float pitch, float fold, float index, float shape = 0.5f, float bFine = 0.f, float angle = 0.f) {
		p.shape = shape;
		p.bFine = bFine;  // (r2) NATIVE B Fine: B off A (the FM's ratio)
		p.angle = angle;
		in.aVoct = pitch;
		in.bVoct = pitch;
		p.fold = clampf(fold, 0.f, 1.f);
		p.fmIndex = clampf(index, 0.f, 1.f);
		if (strikeLeft > 0)
			strikeLeft--;
		else
			in.strike = 0.f;  // the strike: a 3 ms gate at each new note
		e.process(p, in, out);
		return 0.5f * dc.process(out.final);
	}
};

/// The level of each family against the others at its default controls, so
/// that a patch is levelled by its own Level and the machine's Volume (est.,
/// from the renders: see tools/render_racine.cpp).
// (v2-spore) ACID x2.1 and SQUARE x2.5 two octaves up, in a lead (they fell
// 6.5 and 9 dB under SAW there: tools/render_spore.cpp, section 2).
constexpr float kFamilyGain[] = {1.0f, 2.3f, 0.85f, 0.9f, 1.6f, 1.4f, 1.6f, 0.85f,
	1.f, 2.5f, 1.f, 0.7f, 1.f, 1.6f, 1.f, 1.f, 0.6f, 0.6f, 1.2f,
	// (2026-11-13) MS-20, SEM, ODYSSEY, PRO-ONE, SH-101, MONO/POLY, 2600: measured
	// against SAW (tests/test_ultime_racine_3.cpp, the RMS of each at FAM INIT).
	0.64f, 0.45f, 1.5f, 2.2f, 0.83f, 1.43f, 1.f,
	// (v2_a) BASIMILUS: measured against SAW (tests/test_ultime_racine_3.cpp:
	// raw 0.74 of SAW's RMS at FAM INIT).
	1.35f,
	// (r1) SUBHARM, DPO: measured against SAW (tests/test_r1_racine_foret_son.cpp).
	1.f, 1.f,
	// (SONS3) NEURO: measured against SAW (tests/test_sons3_neuro.cpp).
	0.63f,
	// (SONS4) BASS GTR: measured against SAW (tests/test_sons4_racine.cpp: raw -9.1 dB of SAW's RMS at FAM INIT).
	2.8f,
	// (v2-spore) CMOS HYPER FM HOT RING TRAUTO ONDES SYNTHI: measured against SAW
	// at their FAM INIT on a riff (tools/render_spore.cpp, section 2: +1.3 +1.2
	// +7.8 +3.9 -1.1 +5.9 +2.2 dB before), brought to it.
	0.86f, 0.87f, 0.41f, 0.64f, 1.13f, 0.51f,
	0.455f,  // (LOT0312) SYNTHI on the replica's engine through its filter: +4.7 dB at 0.78 (tests/test_lot0312_synthi.cpp)
	// (lot 0312) CHAOS: measured against SAW (tests/test_lot0312_chaos_spore.cpp, the riff at FAM INIT: +2.1 dB at 1).
	0.79f,
	// (lot 0312) PULSAR: measured against SAW (tests/test_lot0312_pulsar.cpp, the riff at FAM INIT).
	1.f,
	// (lot 0312) VIRUS, WASP: RACINE's gains (racine/Bodies.hpp, measured against
	// SAW there); BYTEBEAT measured against SAW at its FAM INIT (tests/test_lot0312_petits.cpp).
	0.52f, 1.2f, 0.8f,
	// (lot0312) THEREMIN: measured against SAW at its FAM INIT on the riff (tests/test_theremin.cpp: +1.6 dB raw).
	0.83f,
	// (lot 0412 rares2) POLIVOKS, KOBOL, XPANDER: measured against SAW at their FAM INIT
	// on the riff (tests/test_lot0412_spore_rares.cpp: -1.4 -1.4 -1.5 dB with RACINE's
	// 0.51 1.74 0.88), brought to it.
	0.60f, 2.04f, 1.04f,
	// (lot1512 ondebasse) ONDE: measured against SAW at its FAM INIT (tests/test_lot1512_ondebasse.cpp).
	0.68f,
	// (lot 2412 moteurs) BENJOLIN SYRINX SID OSCAR: measured against SAW at their FAM INIT (tests/moteurs/corps.cpp).
	0.414f, 0.811f, 0.35f, 0.349f,
	// (lot 2412 basses) DEVIL MONOMACH MOTHER32 SUB 37 MBRUTE: measured against SAW at their FAM INIT (tests/moteurs/corps_basses.cpp).
	1.21f, 0.93f, 0.83f, 0.51f, 0.52f,
	// (lot 2412 moteurs 2) MACRO MACRO B LOQUEL MANIS CURSUS HERTZ PISTON SHIFTER: measured against SAW at their FAM INIT (tests/moteurs/corps2.cpp),
	// up to 3 dB over it: GEN's draws darken them more (tools/oscillos_genlevel.cpp).
	0.83f, 0.905f, 0.76f, 0.845f, 1.465f, 0.777f, 0.755f, 0.8f,
	0.7f,  // (lot 2412 moteurs 3) CLUSTER
	// (lot 2512, circuits) BLIPPOO PUNK SPELL MOUTH: measured against SAW (tests/moteurs/corps4.cpp).
	0.9f, 0.8f, 0.64f, 0.74f,
	// (2026-12-25, moteurs 4) TRAVELER CS-30: measured against SAW (tests/moteurs/corps5.cpp).
	0.64f, 0.5f,
	// (2026-12-25, moteurs 5) BUZZER FM DAC RASP CHAIN 1 BIT GENDY: measured against SAW (tests/moteurs/corps6.cpp).
	0.81f, 0.45f, 0.72f, 0.69f, 0.6f, 0.62f,
	// (1.3) TB-303: ACID's (its models are at the level of ACID's voice, tools/tb303).
	2.3f};
static_assert(sizeof(kFamilyGain) / sizeof(kFamilyGain[0]) == F_COUNT, "kFamilyGain: one entry per family (lot 0812D)");

/// (2026-11-18, fix2) dB taken off a family's whistle at RESO 1 (on top of
/// BodyFilter::resoTrim, which was set on SAW): the whistle of a cell does not
/// follow the family's level, so the quiet ones that kFamilyGain lifts
/// (BASS GTR x2.8) whistled up to +10.6 LU over their own FAM INIT, XMOD,
/// ODYSSEY, SH-101, SUBHARM +6.6 to +7.7. Measured with RESO alone at 1
/// (tools/reana_rythme_probe2.cpp), each left about 2 LU over its FAM INIT.
/// Through BodyFilter: as far as the cell whistles (BodyFilter::whistle); the
/// whole voices (MOOG, SH-101): from RESO 0.6.
constexpr float kFamilyWhistleDb[] = {
	0.f, 0.f, 5.5f, 0.f, 0.f, 0.5f, 0.f, 0.f,     // SUB808 ACID MOOG REESE FM DUB PLUCK ROLL
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 6.5f,      // SAW SQUARE TRI SYNC SUPSAW WAVE SINE BASIC
	0.f, 0.f, 9.f, 0.f, 0.f, 8.f, 5.f, 10.f,      // CZ WEST XMOD MS-20 SEM ODYSSEY PRO-ONE SH-101
	1.2f, 3.5f, 5.5f, 7.5f, 0.f, 0.f, 13.f,       // MONO/POLY 2600 BIA SUBHARM DPO NEURO BASS GTR
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,           // (v2-spore) CMOS HYPER FM HOT RING TRAUTO ONDES SYNTHI
	0.f, 0.f,                                    // (lot 0312) CHAOS PULSAR
	0.f, 0.f, 0.f,                              // (lot 0312) VIRUS WASP BYTEBEAT
	0.f,                                          // (lot0312) THEREMIN
	0.f, 0.f, 0.f,                                // (lot 0412 rares2) POLIVOKS KOBOL XPANDER
	0.f,                                         // (lot1512 ondebasse) ONDE
	0.f, 0.f, 0.f, 0.f,  // (lot 2412 moteurs) BENJOLIN SYRINX SID OSCAR
	0.f, 0.f, 10.f, 7.5f, 4.5f,  // (lot 2412 basses) DEVIL MONOMACH MOTHER32 SUB 37 MBRUTE ((mot5 son) +11.8, +9.4, +6.5 LU at RESO 1: tests/son)
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,  // (lot 2412 moteurs 2) MACRO MACRO B LOQUEL MANIS CURSUS HERTZ PISTON SHIFTER
	0.f,  // (lot 2412 moteurs 3) CLUSTER
	0.f, 0.f, 0.f, 0.f,  // (lot 2512, circuits)
	0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f,  // (2026-12-25, moteurs 5) BUZZER FM DAC RASP CHAIN 1 BIT GENDY
	0.f};
static_assert(sizeof(kFamilyWhistleDb) / sizeof(kFamilyWhistleDb[0]) == F_COUNT, "kFamilyWhistleDb: one entry per family (lot 0812D)");
inline float familyWhistleTrim(int family, float amount) {
	if (family < 0 || family >= F_COUNT || amount <= 0.f || kFamilyWhistleDb[family] <= 0.f)
		return 1.f;
	return std::pow(10.f, -kFamilyWhistleDb[family] * std::min(1.f, amount) / 20.f);
}

/// (reana3) BASS GTR through each filter with everything at its top (Cutoff,
/// Reso, Env, Drive, Accent 1): -20.8 to -8.2 LUFS, 12.6 LU from one filter to
/// the other (tools/reana_rythme_racine.cpp families, FAM_DETAIL=BASGTR): the
/// string has little above its fundamental, so the high-pass, band-pass,
/// formant and diode cells lose it, the whistling ones keep it. dB that bring
/// each towards -13 LUFS (measured after: -18.2 .. -11.5 then, see below), applied only as far as Reso and Cutoff both are in
/// their last 40 % (bassGtrFilterTrim): nothing moves at the usual settings.
constexpr float kBassGtrFilterDb[FT_COUNT] = {
	6.f, -2.6f, -2.7f, -4.5f, -4.f, 1.f, 5.f, 2.f,  // DIODE LADDER MS-20 POLIVOKS SEM CMOS JUPITER PROPHET
	0.f, -4.8f, -4.f, 0.f, 0.f, 0.f, -2.8f, -4.5f,  // POLYSIX ODYSSEY LPG FORMANT HP24 BANDPASS BELGRAD (v2-spore) SCREAM
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};  // (LOT0312) SYNTHI: not measured; (corrfiltres) the clean ones: left alone
// (HP 24, BANDPASS and FORMANT at Cutoff 1 take the whole string away: what is
// left is the SUB, -20.8 LUFS, and a gain on the body lifts nothing but the
// pluck's click (FORMANT +4 dB: -4.3 -> -0.3 dBTP, the same LUFS): left alone.)
inline float bassGtrFilterTrim(int type, float reso, float cutoff) {
	if (type < 0 || type >= FT_COUNT)
		return 1.f;
	float a = clampf((reso - 0.6f) / 0.4f, 0.f, 1.f) * clampf((cutoff - 0.6f) / 0.4f, 0.f, 1.f);
	return a > 0.f ? std::pow(10.f, kBassGtrFilterDb[type] * a / 20.f) : 1.f;
}

/// (lot 2412 moteurs 2) The filters under the oscillators of src/machines/moteurs
/// (F_MACRO and after), dB: GEN's draws came out 12 dB under the LADDER's in the 303,
/// 6 over in the SYNTHI (tools/oscillos_genlevel.cpp, 1600 draws). The families of before as they were.
constexpr float kOscilloFilterDb[] = {9.f, 0.f, 0.f, -3.5f, -2.f, 0.f, 1.f, 2.f, 2.5f, 2.5f, 0.f, 0.f, 0.f, 0.f, -2.f, -4.f, -5.f, 0.f, -2.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f};
static_assert(sizeof(kOscilloFilterDb) / sizeof(float) == FT_COUNT, "kOscilloFilterDb: one entry per filter");
inline float oscilloFilterTrim(int type) {
	static const struct Gains {
		float g[FT_COUNT];
		Gains() {
			for (int i = 0; i < FT_COUNT; i++)
				g[i] = std::pow(10.f, kOscilloFilterDb[i] / 20.f);
		}
	} t;
	return type >= 0 && type < FT_COUNT ? t.g[type] : 1.f;
}

/// (2026-12-02, lot fm_wt) The families that take the FM of another machine
/// (core/AudioFm.hpp): their engine reads its pitch at every sample. Not the
/// others (the page FM says so): SUB 808 is a resonator struck (its pitch is a
/// filter's, its level would move with it), TAURUS holds its pitch in a
/// capacitor (smoothed, and frozen by its glide), PLONK reads it every 16
/// samples, BASIMILUS works its laws out again at each new pitch (and jumps
/// from one internal rate to the other), BASS GTR's string changes its length
/// by whole samples (clicks).
constexpr bool fmFamily(int family) {
	// (lot 0312) BYTEBEAT says no: its note is an integer counter (the formula reads
	// its bits), a slow FM only nudges the count, with no tone of its own to bend.
	return family != F_SUB808 && family != F_DUB && family != F_PLUCKED && family != F_BASIMILUS && family != F_BASSGTR && family != F_BYTEBEAT &&
	       family != F_ONDE &&  // (lot1512 ondebasse) ONDE reads its pitch once a block of 16
	       family != F_MACRO && family != F_MACROB &&  // (lot 2412 moteurs 2) they read theirs 4000 times a second
	       family != F_CLUSTER;  // (lot 2412 moteurs 3) and it 750 times
}

/// (lot2012 basses) The families that take X-MOD (XMod.hpp): every source (the filter
/// after it), not the whole voices (ACID, MOOG, SH-101, TAURUS: their filter inside) nor
/// ONDE (its warps, its FM and its sync are its own).
constexpr bool xmodFamily(int family) {
	return family != F_ACID && family != F_MOOG && family != F_SH101 && family != F_DUB && family != F_ONDE && family != F_DEVIL && family != F_BOARD;
}

/// One body: the nineteen adapters, of which the family of the sound runs.
struct Body {
	int family = -1;
	float sr = 48000.f, dt = 1.f / 48000.f;
	Sub808Source sub808;
	AcidVoice acid;
	MoogVoice moog;
	ReeseSource reese;
	FmSource fm;
	DubVoice dub;
	PluckedSource plucked;
	RollingSource rolling;
	SawSource saw;
	SquareSource square;
	TriSource tri;
	SyncSource sync;
	SuperSawSource superSaw;
	WaveSource wavetable;
	SineSource sine;
	BasicSource basic;
	CzSource cz;
	WestSource west;
	XmodSource xmod;
	Ms20Source ms20;  // (2026-11-13, ultime)
	SemSource semOsc;
	OdysseySource odyssey;
	ProOneSource proOne;
	Sh101Voice sh101;
	MonoPolySource monoPoly;
	Arp2600Source arp2600;
	BasimilusSource basimilus;  // (2026-11-13, ultime v2_a)
	SubharmSource subharm;      // (r1)
	DpoSource dpoOsc;           // (r1)
	neuro::Source neuroOsc;     // (SONS3)
	bassgtr::Source bassGtr;    // (SONS4)
	// (v2-spore) SPORE's sources (Sources.hpp)
	srcs::CmosSource cmos;
	srcs::HyperSource hyper;
	srcs::FmHotSource fmHot;
	srcs::RingSource ring;
	srcs::TrautoSource trauto;
	srcs::OndesSource ondes;
	srcs::SynthiSource synthi;
	srcs::ChaosSource chaos;  // (lot 0312)
	core::pulsar::Source pulsarOsc;
	racine::VirusSource virusOsc;  // (lot 0312) RACINE's
	racine::WaspSource waspOsc;
	bytebeat::Source bytebeat;     // (lot 0312)
	// (lot 0312) Core's clock, for BYTEBEAT's rhythm (the engine sets them; beat < 0: stopped).
	float bpm = 120.f;
	double beat = -1.0;
	srcs::ThereminSource theremin;  // (lot0312)
	racine::PolivoksSource polivoksOsc;  // (lot 0412 rares2) RACINE's
	racine::KobolSource kobolOsc;
	racine::XpanderSource xpanderOsc;
	core::benjolin::Source benjoOsc;
	core::benjolin::Filter benjoFilt;  // (lot 2412 moteurs)
	racine::SyrinxSource syrinxOsc;
	racine::SyrinxFilter syrinxFilt;  // (lot 2412 moteurs)
	racine::SidSource sidOsc;
	racine::SidFilter sidFilt;  // (lot 2412 moteurs)
	racine::OscarSource oscarOsc;
	racine::OscarFilter oscarFilt;  // (lot 2412 moteurs)
	racine::MonomachineSource monoOsc;  // (lot 2412 basses)
	racine::Mother32Source motherOsc;
	racine::Mother32Filter motherFilt;
	racine::Sub37Source sub37Osc;
	racine::Sub37Filter sub37Filt;
	racine::MicroBruteSource bruteOsc;
	racine::MicroBruteFilter bruteFilt;
	racine::TravelerSource travelOsc;  // (2026-12-25, moteurs 4)
	racine::TravelerFilter travelFilt;
	racine::Cs30Source cs30Osc;
	racine::Cs30Filter cs30Filt;
	puces::Corps<puces::Buzzer> buzzOsc;
	puces::Corps<puces::FmDac> fmDacOsc;
	puces::Corps<puces::Rasp> raspOsc;
	puces::Corps<puces::Chain> chainOsc;
	puces::Corps<puces::OneBit> bitOsc;
	puces::Corps<puces::Gendy> gendyOsc;
	moteurs::plaits::Source macroOsc;  // (lot 2412 moteurs 2)
	moteurs::braids::Source macroBOsc;  // (lot 2412 moteurs 2)
	moteurs::loquelic::Source loquelOsc;  // (lot 2412 moteurs 2)
	moteurs::manis::Source manisOsc;  // (lot 2412 moteurs 2)
	moteurs::cursus::Source cursusOsc;  // (lot 2412 moteurs 2)
	moteurs::hertz::Source hertzOsc;  // (lot 2412 moteurs 2)
	moteurs::piston::Source pistonOsc;  // (lot 2412 moteurs 2)
	moteurs::shifter::Source shifterOsc;  // (lot 2412 moteurs 2)
	moteurs::cluster::Source clusterOsc;  // (lot 2412 moteurs 3)
	moteurs::blippoo::Source blippooOsc;  // (lot 2512, circuits)
	moteurs::punk::Source punkOsc;
	moteurs::lpc::Source spellOsc;
	moteurs::sam::Source mouthOsc;
	onde::bass::Body ondeOsc;        // (lot1512 ondebasse) its engine made here (UI thread), never on the audio thread
	const float* ondeOff = nullptr;  // (lot1512 ondebasse) the sound's (Son::ond; nullptr = the init)
	// (lot 0412 rares2) The matrix of the XPANDER family (Son::xpm of the sound:
	// offsets from racine::xpm::defaults; null or all 0 = none), the pressure of
	// the pad (its PRESS source). The tempo is `bpm` above.
	const float* xpmOff = nullptr;
	float press = 0.f;
	BodyFilter filter;
	modeld::Contour fenv, aenv;
	virusb::Saturation sat;
	virusb::SatControl satControl;
	// (2026-11-23, lot v1 drives) The TYPE of the drive (core/Drive.hpp), set by
	// the engine from the sound's Son: SOFT runs `sat` as before; the others
	// `hard`, at the level SOFT gives at that amount (hardTrim).
	int driveType = core::drive::DT_SOFT, hardType = core::drive::DT_SOFT;
	// A change of the drive's TYPE or of its place while it plays (RACINE's, v10): out
	// over 3 ms, the change, back in over 3 ms. The first sample takes them at once; at
	// rest the gain is 1 exactly.
	int drvOn = core::drive::DT_SOFT;
	bool postOn = false, swPrimed = false;
	float swGain = 1.f;
	/// 0..1 with no corner at either end.
	static float smoothFade(float x) { return x <= 0.f ? 0.f : x >= 1.f ? 1.f : x * x * x * (10.f + x * (6.f * x - 15.f)); }
	core::drive::Set hardSet;
	core::drive::Stage hard;
	// (lot 0812, A7) The four whole voices (ACID, MOOG, SH-101, TAURUS): Drv Pos
	// PRE puts a hard type (HARD .. STACK) inside the voice, between its
	// oscillators and its filter (the 303 that screams into its diode ladder),
	// at the voice's own rate; before, it went after the voice whatever the
	// place said. SOFT stays after the voice at both places: every patch of
	// before is SOFT, and stays the sound of before to the sample
	// (tests/test_drive_racine.cpp).
	core::drive::Set preSet;
	core::drive::Stage preStage;
	int preType = -1;
	static float preDrive(void* ctx, float x) {
		Body* b = static_cast<Body*>(ctx);
		return b->preStage.process(x, b->preSet);
	}
	/// (lot 2412 basses) DEVIL's times, worked out once a turn: knob 0..1 to seconds.
	float dvAt[3] = {-1.f, -1.f, -1.f}, dvSec[3] = {}, dvOvAt = -1.f, dvOv = 1.f;
	float dvTime(int k, float knob) {
		knob = clampf(knob, 0.f, 1.f);
		if (knob != dvAt[k]) {
			dvAt[k] = knob;
			dvSec[k] = k == 2 ? 0.016f * std::pow(187.5f, knob) : 0.03f * std::pow(100.f, knob);
		}
		return dvSec[k];
	}
	static bool wholeVoice4(int f) { return f == F_ACID || f == F_DEVIL || f == F_BOARD || f == F_MOOG || f == F_SH101 || f == F_DUB; }
	/// SOFT on a whole voice: after it at both places (see preSet).
	bool placeIgnored() const { return wholeVoice4(family) && !filtList && (swPrimed ? drvOn : driveType) == core::drive::DT_SOFT; }
	/// Arms the drive inside a whole voice when the place is PRE; false: the drive goes after it.
	template <typename In>
	bool armPre(In& in, bool post, float amount, float rate) {
		const int dType = swPrimed ? drvOn : driveType;
		if (post || amount <= 0.001f || dType == core::drive::DT_SOFT)
			return false;
		if (dType != preType) {
			preType = dType;
			preStage.reset();
		}
		preSet.set(dType, amount, rate);
		in.preFilter = &Body::preDrive;
		in.preCtx = this;
		return true;
	}
	/// What the voice gives out more with the drive inside it, taken back: the
	/// level of SOFT after it at the same Drive (measured, 4 bars of a line of 16,
	/// tools/lot0812_drive_measure.cpp: +1.7 dB on TAURUS at the default 0.15).
	static float preTrim(float amount, float perAmount) { return 1.f / (1.f + perAmount * amount); }
	// --- (corr rythme, C13, G12) The FOLD stage (core::drive::Fold) -------------------------
	// Set by the engine from the sound's Son (FILTRE 2/2 FOLD). PRE: between the
	// source and the filter (a whole voice: inside it, before its own filter,
	// through its preFilter as Drv Pos PRE's hard types); POST: after the filter.
	// Nothing set and nothing modulating: the stage does not run (the body of
	// before to the bit, no cost).
	float foldAmt = 0.f, foldSym = 0.f, foldEnvAmt = 0.f, foldVelAmt = 0.f;
	bool foldPost = false;
	core::drive::Fold fold;
	bool foldRan = false, foldPreArm = false, preDriveArm = false;
	float foldNow = 0.f, foldRate = 48000.f, foldVel = 0.f;
	modeld::Contour foldEnv;  // a whole voice's (its filter's contour is inside it)
	void foldFrom(float amount, float symmetry, float place, float envAmt, float velAmt) {
		foldAmt = clampf(amount, 0.f, 1.f);
		foldSym = clampf(symmetry, -1.f, 1.f);
		foldPost = place >= 0.5f;
		foldEnvAmt = clampf(envAmt, -1.f, 1.f);
		foldVelAmt = clampf(velAmt, 0.f, 1.f);
	}
	bool foldWanted(const Mods& m) const { return foldAmt > 0.f || foldEnvAmt != 0.f || foldVelAmt > 0.f || m.fold != 0.f; }
	/// FOLD as it plays this sample: the setting, the envelope `env` (0..1), the velocity, the LFO.
	float foldLevel(float env, const Mods& m) const { return clampf(foldAmt + foldEnvAmt * env + foldVelAmt * foldVel + m.fold, 0.f, 1.f); }
	float foldRun(float x, float rate) {
		foldRan = true;
		return fold.process(x, foldNow, foldSym, rate);
	}
	/// A whole voice's preFilter with FOLD PRE: the fold, then Drv Pos PRE's drive when it is armed.
	static float preChain(void* ctx, float x) {
		Body* b = static_cast<Body*>(ctx);
		if (b->foldPreArm)
			x = 0.2f * b->foldRun(5.f * x, b->foldRate);  // (29/12) +-1 there is 5 V: the first half of FOLD only made it louder
		return b->preDriveArm ? b->preStage.process(x, b->preSet) : x;
	}
	/// After armPre(): FOLD PRE inside a whole voice (its rate `rate`); false: the fold goes after the voice.
	template <typename In>
	bool armFoldPre(In& in, bool preDrive, bool on, float rate) {
		preDriveArm = preDrive;
		foldPreArm = on && !foldPost;
		if (!foldPreArm)
			return false;
		foldRate = rate;
		in.preFilter = &Body::preChain;
		in.preCtx = this;
		return true;
	}
	// --- (29/12) A whole voice taken apart (Son's fmx FX_OWNE, FX_OWNF, FX_OWNK) ---------------
	// ENVELOPE FULL: the two contours of the other sounds in the place of those the voice was built with (the two decays
	// of a 303, TAURUS's, the one envelope an SH-101 has for both); its accent, its slide and its filter stay.
	// FILTER of the list: the voice's oscillators, taken before its own filter (where Drv Pos PRE goes in), through the
	// cell of S_FILTER, with the voice's own envelopes or the FULL ones; a voice made of a source leaves its filter out.
	// KEY: Key Trk on a filter that did not follow the keys. A change waits for the fade of a switch (swGain).
	bool envSet = false, filtSet = false, keyOn = false;  // what the sound asks
	bool envAsk = false, filtAsk = false;                 // the same, as far as its family has such a thing
	bool envFull = false, filtList = false;               // as they play
	float envF = 0.f, envA = 0.f;  // FULL's two contours, 0..1
	float tapNow = 0.f;            // the oscillators before the filter, at the host's rate
	int tapTimes = 1;
	bool tapPre = false, tapFold = false;
	modeld::Decimator tapDec;
	void ownFrom(float env, float filt, float key, float foldType) {
		envSet = env >= 0.5f;
		filtSet = filt >= 0.5f;
		keyOn = key >= 0.5f;
		fold.type = core::drive::foldTypeOf(foldType);
	}
	/// Taken while nothing is heard (the first sample, or swGain at 0).
	void ownTake(int filterType, bool held) {
		if (envAsk != envFull) {
			envFull = envAsk;
			fenv.reset();
			aenv.reset();
			fenv.rising = aenv.rising = held;  // the note that plays went by before them: they start now (a step's lock, a hand)
		}
		if (filtAsk != filtList) {
			filtList = filtAsk;
			listReset(filterType);
			tapDec.design(0.42 / tapTimes);
			tapNow = 0.f;
		}
	}
	bool fullEnv(const float* s, const NoteIn& n, bool strike) {
		if (!envFull)
			return false;
		envF = fenv.process(n.gate, strike, s[S_FATTACK], s[S_DECAY], s[S_FSUSTAIN], true) / modeld::kFilterContourPeak;
		envA = aenv.process(n.gate, strike, s[S_ATTACK], n.gate ? s[S_ADECAY] : s[S_RELEASE], s[S_SUSTAIN], true) / modeld::kLoudnessContourPeak;
		return true;
	}
	static float preTap(void* ctx, float x) {
		Body* b = static_cast<Body*>(ctx);
		if (b->tapFold)
			x = 0.2f * b->foldRun(5.f * x, b->foldRate);
		if (b->tapPre)
			x = b->preStage.process(x, b->preSet);
		b->tapNow = b->tapTimes > 1 ? b->tapDec.process(x) : x;
		return x;
	}
	/// After armPre() and armFoldPre(): what the oscillators give is kept for the filter of the list.
	template <typename In>
	void armTap(In& in, bool preDrive, bool preFold, float rate) {
		const int times = std::max(1, static_cast<int>(std::lround(rate * dt)));
		if (times != tapTimes) {
			tapTimes = times;
			tapDec.design(0.42 / times);
		}
		tapPre = preDrive;
		tapFold = preFold;
		in.preFilter = &Body::preTap;
		in.preCtx = this;
	}
	/// What a voice gives before its filter, brought to the level of the other sources (measured: tests/moteurs/voix_ouvertes.cpp).
	static float listGain(int f) {
		switch (f) {
			case F_ACID: return 1.33f;
			case F_BOARD: return 1.3f;
			case F_DEVIL: return 1.42f;
			case F_MOOG: return 3.48f;
			case F_SH101: return 2.57f;
			case F_DUB: return 3.24f;
			case F_XPANDER: return 0.96f;
			case F_SYRINX: return 0.6f;
			case F_SID: return 1.04f;
			case F_OSCAR: return 1.11f;
			case F_MOTHER32: return 0.66f;
			case F_SUB37: return 1.13f;
			case F_MICROBRUTE: return 1.28f;
			case F_TRAVELER: return 0.77f;
			case F_CS30: return 1.92f;
			case F_BENJOLIN: return 0.88f;
			default: return 1.f;
		}
	}
	/// A 303's volume goes to five times its own on an accent (its filter eats most of it); here to 1.6, as the others'.
	static float accentHeld(float amp) { return amp <= 1.f ? amp : 1.f + 0.6f * std::min(1.f, (amp - 1.f) * 0.25f); }
	/// A whole voice through the filter of the list. `fe` 0..1: what moves the cutoff; `amp`: its volume; `keys`: the
	/// pitch the cutoff follows, volts.
	float throughList(const float* s, float fe, float amp, float keys, float accent, bool pre, bool post, bool foldOn, float driveAmount, float cutoffKnob, float reso) {
		float src = listGain(family) * tapNow;
		tapSource = src;
		if (!post && !pre)
			src = drive(src, driveAmount);
		const float cutoff = sourceCutoffHz(cutoffKnob, fe, s[S_ENVAMT], accent, s[S_KEYTRK], keys);
		envShown = amp;
		return amp * listFilter(src, s, cutoff, cutoffKnob, reso, post, foldOn, driveAmount);
	}
	float hardTrim = 1.f, hardTrimAt = -1.f;
	// (fm_wt) What the pitch of this sample is multiplied by (the engine's
	// core::AudioFm); 1 = nothing, the sound of before to the bit.
	float fmMul = 1.f;
	// (lot2012 basses) X-MOD (XMod.hpp): set by the engine from the sound's Son::fmx
	// (MODE, AMOUNT, RATIO). The families of a source (the filter after it), not ONDE
	// (its warps, FM and sync are its own) nor the whole voices. OFF: nothing runs.
	float xmMode = 0.f, xmAmt = 0.f, xmRatio = 0.5f;
	racine::xmod::XMod xm;
	void xmodFrom(float mode, float amount, float ratio) {
		xmMode = mode;
		xmAmt = amount;
		xmRatio = ratio;
	}
	// (lot 0812D modfm, G5) F.FM: octaves per 5 V of the cutoff moved by the
	// oscillator (the 303's filter or family ACID, the LADDER); 0 = as before.
	float ffmOct = 0.f;
	static bool takesFfm(int t) { return t == FT_DIODE || t == FT_LADDER; }
	const neurotable::Table* userTable = nullptr;  // (fm_wt) NEURO's, nullptr = the factory's
	// (lot0312) THEREMIN: the volume hand the engine hands it (0..1, the pads'
	// pressure as the surface doses it; 1 = nothing presses), smoothed here over
	// about 20 ms. The other families never read it.
	float hand = 1.f, handNow = 1.f;
	/// `t` is still read here (the shelf keeps it until it is not). Another
	/// family: what NEURO held is forgotten when it comes back (choose()).
	bool readsTable(const neurotable::Table* t) const { return family == F_NEURO && neuroOsc.reads(t); }
	bool gateWas = false;  // the gate handed to the engines at the sample before
	float out = 0.f;       // the last sample, volts
	float tapSource = 0.f; // the source of a source family, before drive and filter (for the tests)
	float envShown = 0.f;  // the amplitude it was given, for the panel
	core::Drift drift;     // (2026-11-05, son) the wander of the body's pitch
	// (r2) The NATIVE offsets of the sound this body plays (Natives.hpp; null or
	// 0 = the family's own value, the sound of before).
	const float* natOff = nullptr;
	float N(int k) const { return natValue(family, k, natOff ? natOff[k] : 0.f); }
	bool natMoved(int k) const { return natOff && natOff[k] != 0.f; }
	int Ni(int k) const { return static_cast<int>(std::lround(N(k))); }

	Body() {
		fenv.peak = modeld::kFilterContourPeak;
		aenv.peak = modeld::kLoudnessContourPeak;
		drift.setup(core::analogSeed(0x52414349u), 48000.f);
		setSampleRate(48000.f);
	}

	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
		drift.setSampleRate(rate);
		sub808.setSampleRate(rate);
		acid.setSampleRate(rate);
		moog.setSampleRate(rate);
		reese.setSampleRate(rate);
		fm.setSampleRate(rate);
		dub.setSampleRate(rate);
		plucked.setSampleRate(rate);
		rolling.setSampleRate(rate);
		saw.setSampleRate(rate);
		square.setSampleRate(rate);
		tri.setSampleRate(rate);
		sync.setSampleRate(rate);
		superSaw.setSampleRate(rate);
		wavetable.setSampleRate(rate);
		sine.setSampleRate(rate);
		basic.setSampleRate(rate);
		cz.setSampleRate(rate);
		west.setSampleRate(rate);
		xmod.setSampleRate(rate);
		ms20.setSampleRate(rate);
		semOsc.setSampleRate(rate);
		odyssey.setSampleRate(rate);
		proOne.setSampleRate(rate);
		sh101.setSampleRate(rate);
		monoPoly.setSampleRate(rate);
		arp2600.setSampleRate(rate);
		basimilus.setSampleRate(rate);
		subharm.setSampleRate(rate);
		dpoOsc.setSampleRate(rate);
		neuroOsc.setSampleRate(rate);
		bassGtr.setSampleRate(rate);
		cmos.setSampleRate(rate);
		hyper.setSampleRate(rate);
		fmHot.setSampleRate(rate);
		ring.setSampleRate(rate);
		trauto.setSampleRate(rate);
		ondes.setSampleRate(rate);
		synthi.setSampleRate(rate);
		chaos.setSampleRate(rate);  // (lot 0312)
		pulsarOsc.setSampleRate(rate);
		virusOsc.setSampleRate(rate);  // (lot 0312)
		waspOsc.setSampleRate(rate);
		bytebeat.setSampleRate(rate);
		theremin.setSampleRate(rate);  // (lot0312)
		polivoksOsc.setSampleRate(rate);  // (lot 0412 rares2)
		kobolOsc.setSampleRate(rate);
		xpanderOsc.setSampleRate(rate);
		benjoOsc.setSampleRate(rate);  // (lot 2412 moteurs)
		syrinxOsc.setSampleRate(rate);  // (lot 2412 moteurs)
		syrinxFilt.setSampleRate(rate);
		sidOsc.setSampleRate(rate);  // (lot 2412 moteurs)
		sidFilt.setSampleRate(rate);
		oscarOsc.setSampleRate(rate);  // (lot 2412 moteurs)
		oscarFilt.setSampleRate(rate);
		macroOsc.setSampleRate(rate);  // (lot 2412 moteurs 2)
		macroBOsc.setSampleRate(rate);  // (lot 2412 moteurs 2)
		loquelOsc.setSampleRate(rate);  // (lot 2412 moteurs 2)
		manisOsc.setSampleRate(rate);  // (lot 2412 moteurs 2)
		cursusOsc.setSampleRate(rate);  // (lot 2412 moteurs 2)
		hertzOsc.setSampleRate(rate);  // (lot 2412 moteurs 2)
		pistonOsc.setSampleRate(rate);  // (lot 2412 moteurs 2)
		shifterOsc.setSampleRate(rate);  // (lot 2412 moteurs 2)
		clusterOsc.setSampleRate(rate);  // (lot 2412 moteurs 3)
		blippooOsc.setSampleRate(rate);  // (lot 2512, circuits)
		punkOsc.setSampleRate(rate);
		spellOsc.setSampleRate(rate);
		mouthOsc.setSampleRate(rate);
		ondeOsc.setSampleRate(rate);  // (lot1512 ondebasse)
		monoOsc.setSampleRate(rate);  // (lot 2412 basses)
		motherOsc.setSampleRate(rate);
		motherFilt.setSampleRate(rate);
		sub37Osc.setSampleRate(rate);
		sub37Filt.setSampleRate(rate);
		bruteOsc.setSampleRate(rate);
		bruteFilt.setSampleRate(rate);
		travelOsc.setSampleRate(rate);  // (2026-12-25, moteurs 4)
		travelFilt.setSampleRate(rate);
		cs30Osc.setSampleRate(rate);
		cs30Filt.setSampleRate(rate);
		buzzOsc.setSampleRate(rate);
		fmDacOsc.setSampleRate(rate);
		raspOsc.setSampleRate(rate);
		chainOsc.setSampleRate(rate);
		bitOsc.setSampleRate(rate);
		gendyOsc.setSampleRate(rate);
		filter.setSampleRate(rate);
		fenv.setSampleRate(rate);
		aenv.setSampleRate(rate);
		satControl.set(virusb::SAT_SOFT, 0.f, 100.f, dt);
		reset();
	}

	/// Silence: what the family holds is emptied (a family taken up again
	/// starts from rest).
	void reset() {
		switch (family) {
			case F_SUB808: sub808.reset(); break;
			case F_ACID:
			case F_BOARD:
			case F_DEVIL: acid.reset(); break;  // (lot 2412 basses) the same voice
			case F_MOOG: moog.reset(); break;
			case F_REESE: reese.reset(); break;
			case F_FM: fm.reset(); break;
			case F_DUB: dub.reset(); break;
			case F_PLUCKED: plucked.reset(); break;
			case F_ROLLING: rolling.reset(); break;
			case F_SAW: saw.reset(); break;
			case F_SQUARE: square.reset(); break;
			case F_TRI: tri.reset(); break;
			case F_SYNC: sync.reset(); break;
			case F_SUPERSAW: superSaw.reset(); break;
			case F_WAVETABLE: wavetable.reset(); break;
			case F_SINE: sine.reset(); break;
			case F_BASIC: basic.reset(); break;
			case F_CZ: cz.reset(); break;
			case F_WEST: west.reset(); break;
			case F_XMOD: xmod.reset(); break;
			case F_MS20: ms20.reset(); break;
			case F_SEM: semOsc.reset(); break;
			case F_ODYSSEY: odyssey.reset(); break;
			case F_PROONE: proOne.reset(); break;
			case F_SH101: sh101.reset(); break;
			case F_MONOPOLY: monoPoly.reset(); break;
			case F_ARP2600: arp2600.reset(); break;
			case F_BASIMILUS: basimilus.reset(); break;
			case F_SUBHARM: subharm.reset(); break;
			case F_DPO: dpoOsc.reset(); break;
			case F_NEURO: neuroOsc.reset(); break;
			case F_BASSGTR: bassGtr.reset(); break;
			case F_CMOS: cmos.reset(); break;
			case F_HYPER: hyper.reset(); break;
			case F_FMHOT: fmHot.reset(); break;
			case F_RING: ring.reset(); break;
			case F_TRAUTO: trauto.reset(); break;
			case F_ONDES: ondes.reset(); break;
			case F_SYNTHI: synthi.reset(); break;
			case F_CHAOS: chaos.reset(); break;  // (lot 0312)
			case F_PULSAR: pulsarOsc.reset(); break;
			case F_VIRUS: virusOsc.reset(); break;  // (lot 0312)
			case F_WASP: waspOsc.reset(); break;
			case F_BYTEBEAT: bytebeat.reset(); break;
			case F_THEREMIN:  // (lot0312)
				theremin.reset();
				handNow = hand;
				break;
			case F_POLIVOKS: polivoksOsc.reset(); break;  // (lot 0412 rares2)
			case F_KOBOL: kobolOsc.reset(); break;
			case F_XPANDER: xpanderOsc.reset(); break;
			case F_BENJOLIN:  // (lot 2412 moteurs)
				benjoOsc.reset();
				benjoFilt.reset();
				break;
			case F_SYRINX:  // (lot 2412 moteurs)
				syrinxOsc.reset();
				syrinxFilt.reset();
				break;
			case F_SID:  // (lot 2412 moteurs)
				sidOsc.reset();
				sidFilt.reset();
				break;
			case F_OSCAR:  // (lot 2412 moteurs)
				oscarOsc.reset();
				oscarFilt.reset();
				break;
			case F_MONOMACH: monoOsc.reset(); break;  // (lot 2412 basses)
			case F_MOTHER32:
				motherOsc.reset();
				motherFilt.reset();
				break;
			case F_SUB37:
				sub37Osc.reset();
				sub37Filt.reset();
				break;
			case F_MICROBRUTE:
				bruteOsc.reset();
				bruteFilt.reset();
				break;
			case F_TRAVELER:  // (2026-12-25, moteurs 4)
				travelOsc.reset();
				travelFilt.reset();
				break;
			case F_CS30:
				cs30Osc.reset();
				cs30Filt.reset();
				break;
			case F_BUZZER: buzzOsc.reset(); break;
			case F_FMDAC: fmDacOsc.reset(); break;
			case F_RASP: raspOsc.reset(); break;
			case F_CHAIN: chainOsc.reset(); break;
			case F_ONEBIT: bitOsc.reset(); break;
			case F_GENDY: gendyOsc.reset(); break;
			case F_MACRO: macroOsc.reset(); break;  // (lot 2412 moteurs 2)
			case F_MACROB: macroBOsc.reset(); break;  // (lot 2412 moteurs 2)
			case F_LOQUEL: loquelOsc.reset(); break;  // (lot 2412 moteurs 2)
			case F_MANIS: manisOsc.reset(); break;  // (lot 2412 moteurs 2)
			case F_CURSUS: cursusOsc.reset(); break;  // (lot 2412 moteurs 2)
			case F_HERTZ: hertzOsc.reset(); break;  // (lot 2412 moteurs 2)
			case F_PISTON: pistonOsc.reset(); break;  // (lot 2412 moteurs 2)
			case F_SHIFTER: shifterOsc.reset(); break;  // (lot 2412 moteurs 2)
			case F_CLUSTER: clusterOsc.reset(); break;  // (lot 2412 moteurs 3)
			case F_BLIPPOO: blippooOsc.reset(); break;  // (lot 2512, circuits)
			case F_PUNK: punkOsc.reset(); break;
			case F_SPELL: spellOsc.reset(); break;
			case F_MOUTH: mouthOsc.reset(); break;
			case F_ONDE: ondeOsc.reset(); break;  // (lot1512 ondebasse)
			default: break;
		}
		filter.reset();
		fenv.reset();
		aenv.reset();
		sat.reset();
		hard.reset();  // (v1 drives)
		preStage.reset();  // (lot 0812, A7)
		fold.reset();  // (corr rythme, C13)
		foldRan = false;
		foldEnv.reset();
		xm.reset();  // (lot2012 basses)
		preType = -1;
		gateWas = false;
		phaseSeam.reset();
		famWas = famSeam = 0.f;
		accEnv = 0.f;
		out = 0.f;
		envShown = 0.f;
	}

	/// The family of the sound; another one starts from rest.
	void choose(int f) {
		f = clampi(f, 0, F_COUNT - 1);
		if (f == family)
			return;
		family = f;
		// (an2212 moteurs) FAMILY turned under a held note: the one left stopped in one
		// sample (TAURUS 7.7 V, MOOG 4.3 V). From where it stood to the new one in 6 ms.
		const float was = out;
		reset();
		if (std::fabs(was) > 0.005f) {
			famWas = was;
			famSeam = 1.f;
		}
	}
	float famWas = 0.f, famSeam = 0.f;
	racine::PhaseSeam phaseSeam;  // (2026-12-26) PHASE RESET over a note that still sounds
	core::fast::KeptExp2 keptBasic, keptRing, keptNote;  // (relecture)
	float accGain = 1.f, accEnv = 0.f;
	/// (2026-12-26) The gain of the accent, 1 to 1.6: there at once for a note that starts from silence, in 2 ms over a
	/// tail (`a`, the amplitude contour, 5 % and over): in one sample it was a click at each repeated note.
	float accentGain(float a, float accent) {
		const float to = 1.f + 0.6f * accent, d = to - accGain;
		// (the fall at the end of a note comes smoothed from the engine: its steps are under 0.004)
		if (accEnv < 0.05f || std::fabs(d) < 0.004f)
			accGain = to;
		else
			accGain += d * std::min(1.f, dt / 0.002f);
		accEnv = a;
		return accGain;
	}
	/// The families whose note is struck or plucked: PHASE RESET does nothing there.
	/// (lot 24) A strike over a note that still sounds broke the wave (BASIMIL 0.74 V in one sample, SUB
	/// 808 0.38): the seam there, PHASE RESET or not; the strike from silence as it was.
	bool strikesOver() const { return family == F_BASIMILUS || family == F_SUB808; }
	/// (lot 24) Its wave does not start at zero (CZ PD 0.36 V, FM DAC 0.20 at the first sample of a note).
	bool startsHigh() const { return family == F_CZ || family == F_FMDAC || family == F_HERTZ; }
	bool startsPhase() const {
		switch (family) {
			case F_SUB808:
			case F_PLUCKED:
			case F_BASIMILUS:
			case F_DPO:
			case F_BASSGTR:
				return false;
			case F_DUB: return Ni(5) > 0;  // the Minitaur's Note Sync only
			default: return true;
		}
	}

	float whistleAt = -1.f, whistleGain = 1.f;  // (fix2) familyWhistleTrim() as last computed
	int whistleFam = -1;
	float whistleTrim(float amount) {
		amount = clampf(amount, 0.f, 1.f);
		if (amount != whistleAt || family != whistleFam) {
			whistleAt = amount;
			whistleFam = family;
			whistleGain = familyWhistleTrim(family, amount);
		}
		return whistleGain;
	}
	float driveSet = -1.f;
	/// (v1 drives) What SOFT gives a full-scale sine at `amount`, against what
	/// it was (RMS): the hard types are brought there, so that the type changes
	/// the colour, not the level (SPORE's SOFT is level-compensated by the
	/// Virus's law, its peaks squeezed: a hard type at its own level was louder).
	static float softRmsGain(float amount) {
		virusb::SatControl c;
		c.set(virusb::SAT_SOFT, clampf(amount, 0.f, 1.f), 100.f, 1.f / 48000.f);
		double s2 = 0.0;
		constexpr int n = 32;
		struct Sine {  // (relecture) the same 32 values, made once
			float x[n];
			Sine() {
				for (int k = 0; k < n; k++)
					x[k] = std::sin(2.f * 3.14159265f * (k + 0.5f) / n);
			}
		};
		static const Sine sine;
		for (int k = 0; k < n; k++) {
			float x = sine.x[k];  // 5 V, in the curve's units of 1
			float y = c.post * virusb::kSoftCeiling * std::tanh(c.pre * x / virusb::kSoftCeiling);
			s2 += static_cast<double>(y) * y;
		}
		// (and 2 dB under: a hard curve is denser than SOFT at the same RMS, and
		// its peaks stay higher; measured on the ACID body, tests/test_drive_racine.cpp)
		return 0.8f * static_cast<float>(std::sqrt(s2 / n) / 0.70710678);
	}
	float drive(float x, float amount) {
		if (amount <= 0.001f)
			return x;
		const int dType = swPrimed ? drvOn : driveType;  // the type that plays (a change waits for the fade)
		if (dType != core::drive::DT_SOFT) {  // (v1 drives) a hard type
			if (dType != hardType) {
				hardType = dType;
				hard.reset();
			}
			hardSet.set(dType, amount, 1.f / dt);
			if (amount != hardTrimAt) {
				hardTrimAt = amount;
				hardTrim = softRmsGain(amount);
			}
			return 5.f * hardTrim * hard.process(x * 0.2f, hardSet);
		}
		if (amount != driveSet) {  // the curve's gains, when the amount moves
			driveSet = amount;
			satControl.set(virusb::SAT_SOFT, clampf(amount, 0.f, 1.f), 100.f, dt);
		}
		// (2026-11-05, son) Core's "Analog character": the curve at twice the
		// rate, with a hint of asymmetry (off: as before, to the sample).
		bool analog = core::analogOn();
		satControl.setAnalog(analog, analog ? core::kAsym : 0.f);
		return 5.f * sat.process(x * 0.2f, satControl);
	}

	/// (lot 24) DRIVE after a 303: its plain note is about 1 V, under where SOFT starts to bend (Drive from 0 to 1
	/// moved ACID by 0.2 dB and 0.5 dB of timbre). Fed up to four times as hard, and given back.
	float drive303(float y, float amount) {
		if (amount <= 0.001f || (swPrimed ? drvOn : driveType) != core::drive::DT_SOFT)
			return drive(y, amount);
		const float g = 1.f + 3.f * amount;
		return drive(y * g, amount) * ((1.f + 0.45f * amount) / g);
	}

	/// The source through the filter of the list, the drive and the fold after it (POST). (29/12) process()'s own, now
	/// shared with the whole voices.
	float listFilter(float src, const float* s, float cutoff, float cutoffKnob, float reso, bool post, bool foldOn, float driveAmount) {
		const float rateNow = 1.f / dt;
		{
			// (an2212 moteurs) FILTER turned under a note: the new cell starts
			// empty (1.4 V in one sample); the jump is let go as FAMILY's.
			const int was = filter.type;
			filter.choose(static_cast<int>(std::lround(s[S_FILTER])));
			if (was != filter.type && std::fabs(out) > 0.005f) {
				famWas = out;
				famSeam = 1.f;
			}
		}
		float y = filter.process(src, cutoff, reso, takesFfm(filter.type) ? ffmOct : 0.f);
		// (fix2) the family's whistle, as far as the cell whistles
		float wg = filtList ? 1.f : whistleTrim(BodyFilter::whistle(filter.type, reso));
		float trim = filter.trimGain * wg;
		y *= wg;
		if (post)  // (2026-11-17) the filter's trim after the drive, as before it (BodyFilter::resoTrim)
			y = drive(y / trim, driveAmount) * trim;
		if (foldOn && foldPost)  // (corr rythme, C13) FOLD POST, at the filter's level as the drive
			y = foldRun(y / trim, rateNow) * trim;
		if (family == F_BASSGTR)  // (reana3) its filters evened out at their extremes
			y *= bassGtrFilterTrim(filter.type, reso, cutoffKnob);
		if (family >= F_MACRO)  // (lot 2412 moteurs 2)
			y *= oscilloFilterTrim(filter.type);
		return y;
	}
	void listReset(int filterType) {
		filter.choose(filterType);
		filter.reset();
	}

	/// One sample of the body, volts. `s`: the 32 controls of the sound.
	float process(const float* s, const NoteIn& n, const Mods& m) {
		const int familyWas = family;
		choose(static_cast<int>(std::lround(s[S_FAMILY])));
		envAsk = envSet && ownEnvelope(family);
		filtAsk = filtSet && wholeVoice(family);
		if (family != familyWas)  // another family starts from rest: at once
			ownTake(clampi(static_cast<int>(std::lround(s[S_FILTER])), 0, FT_COUNT - 1), n.gate);
		float accent = clampf(n.accent, 0.f, 1.f) * clampf(s[S_ACCENT], 0.f, 1.f);
		float driveAmount = clampf(s[S_DRIVE] + m.drive, 0.f, 1.f);
		{  // the drive's switches wait for the fade (swGain): out, change, in
			const bool postWant = s[S_DRVPOS] >= 0.5f;
			if (!swPrimed) {
				drvOn = driveType;
				postOn = postWant;
				ownTake(clampi(static_cast<int>(std::lround(s[S_FILTER])), 0, FT_COUNT - 1), n.gate);
			}
			// Where the place changes nothing (SOFT on a whole voice), it is taken at once.
			if (postWant != postOn && driveType == drvOn && placeIgnored())
				postOn = postWant;
			const float stepG = dt / 0.003f;
			if (driveType != drvOn || postWant != postOn || envAsk != envFull || filtAsk != filtList) {
				swGain -= stepG;
				if (swGain <= 0.f) {
					swGain = 0.f;
					drvOn = driveType;
					postOn = postWant;
					ownTake(clampi(static_cast<int>(std::lround(s[S_FILTER])), 0, FT_COUNT - 1), n.gate);
				}
			}
			else if (swGain < 1.f)
				swGain = swGain + stepG >= 1.f ? 1.f : swGain + stepG;
			swPrimed = true;
		}
		bool post = postOn;
		bool phaseReset = s[S_PHASE] >= 0.5f;
		float cutoffKnob = clampf(s[S_CUTOFF] + m.cutoff, 0.f, 1.f);
		float reso = clampf(s[S_RESO] + m.reso, 0.f, 1.f);
		float tone1 = clampf(s[S_TONE1] + m.tone, 0.f, 1.f);
		float bendV = m.pitch / 12.f;  // the LFO on the pitch
		// (2026-11-05, son) Core's "Analog character": the whole body wanders
		// a little, as an instrument warmed up does (core::Drift, octaves).
		if (core::analogOn())
			bendV += drift.step();
		float pitch = n.glided + n.snap / 12.f + bendV;
		// (fm_wt) FM: a factor for the oscillators, octaves for the voices that
		// take volts (their FM / OSC input: after the glide, the filter untouched).
		const bool fmOn = fmMul != 1.f && fmFamily(family);
		const float fmOct = fmOn ? std::log2(fmMul) : 0.f;
		bool retrig = n.trigger && n.gate;
		// The engines that start a note on a rising gate only (the Taurus, the
		// DX7's cable, Plonk's TRIG, Mangrove's gate) get one sample low before
		// a new attack that comes while the gate is up; a slide keeps it up.
		bool gateNow = n.gate;
		if (retrig && !n.slide && gateWas)
			gateNow = false;
		gateWas = gateNow;

		// (corr rythme, C13) FOLD as it plays this sample (nothing set: not run at all).
		const bool foldOn = foldWanted(m);
		if (!foldOn && foldRan) {
			fold.reset();
			foldRan = false;
		}
		if (foldOn) {
			foldVel = clampf(n.accent, 0.f, 1.f);
			const float fenvNow = foldEnvAmt != 0.f ? foldEnv.process(n.gate, retrig && !n.slide, s[S_FATTACK], s[S_DECAY], s[S_FSUSTAIN], true) / modeld::kFilterContourPeak : 0.f;
			foldNow = foldLevel(fenvNow, m);
		}
		const float rateNow = 1.f / dt;

		float y = 0.f;
		switch (family) {
			case F_ACID: {
				tb303::VoiceParams p;
				p.tune = s[S_TONE2] * 2.f - 1.f;
				p.tune *= 5.f / 12.f;
				p.cutoff = cutoffKnob;
				p.resonance = reso;
				p.envMod = s[S_ENVAMT];
				p.decay = s[S_DECAY];
				p.accent = s[S_ACCENT];
				p.volume = N(0);  // (r2) NATIVE Volume
				// (relecture) as RACINE: the accent's decay (off its own value only), the soft attack, 0 .. 100 ms
				if (N(5) != natInfo(F_ACID, 5).def)
					p.accentDecay = 0.05f * std::exp2(5.3219281f * N(5));
				p.softAttack = 0.1f * s[S_ATTACK] * s[S_ATTACK];
				p.wave = tone1;
				p.morph = true;
				tb303::VoiceInputs v;
				// The 303's own slide when nothing asks for a longer glide.
				bool nativeSlide = s[S_GLIDE] < 0.02f;
				v.pitch = (nativeSlide ? n.pitch : n.glided) + bendV;
				v.slide = nativeSlide && n.slide;
				v.gate = n.gate;
				v.trigger = retrig && !n.slide;
				v.accent = n.accent >= 0.5f;
				v.fm = n.snap / 12.f + fmOct;
				v.filterFm = ffmOct;  // (lot 0812D modfm) octaves per 5 V of the VCO
				if (v.trigger && phaseReset)
					acid.voice.phase = 0.f;
				if (fullEnv(s, n, retrig && !n.slide)) {
					v.filterEnv = 10.f * envF;
					v.ampEnv = envA;
					v.filterEnvOn = v.ampEnvOn = true;
					p.softAttack = 0.f;
				}
				if (keyOn)
					v.cutoffOct = s[S_KEYTRK] * (n.glided + 2.f);
				if (const int slowMode = Ni(1))  // (lot 0812H, modules) SLOW (OFF: as before, nothing read)
					acid.slowInto(v, slowMode, N(2), N(3), N(4), dt);
				else if (acid.slow.phase > 0.f || acid.slow.vca > 0.f)
					acid.slow.reset();
				const bool pre = armPre(v, post, driveAmount, acid.voice.osRate);  // (lot 0812, A7)
				const bool fpre = foldOn && armFoldPre(v, pre, foldOn, acid.voice.osRate);  // (corr rythme, C13)
				if (filtList)
					armTap(v, pre, fpre, acid.voice.osRate);
				y = acid.voice.process(p, v);
				if (filtList) {
					const float vol = clampf(p.volume, 0.f, 1.f) * (1.f / 0.75f);
					y = vol * vol * throughList(s, v.filterEnvOn ? 0.1f * v.filterEnv : acid.voice.meg, accentHeld(acid.voice.amp), acid.voice.cv, accent, pre, post, foldOn, driveAmount, cutoffKnob, reso);
					break;
				}
				y = pre ? y * preTrim(driveAmount, 0.5f) : drive303(y, driveAmount);
				if (foldOn && !fpre)
					y = foldRun(y, rateNow);
				break;
			}
			case F_BOARD: {  // (1.3) the 303 from its circuit: Model, Volume, Slow, Rise, Fall, Acc Dec
				tb303::VoiceParams p;
				p.model = tb303::MODEL_REAL + Ni(0);
				p.tune = (s[S_TONE2] * 2.f - 1.f) * (5.f / 12.f);
				p.cutoff = cutoffKnob;
				p.resonance = reso;
				p.envMod = s[S_ENVAMT];
				p.decay = s[S_DECAY];
				p.accent = s[S_ACCENT];
				p.volume = N(1);
				if (N(5) != natInfo(F_BOARD, 5).def)  // as ACID: off its own value only
					p.accentDecay = 0.05f * std::exp2(5.3219281f * N(5));
				p.softAttack = 0.1f * s[S_ATTACK] * s[S_ATTACK];
				p.wave = tone1;
				p.morph = true;
				tb303::VoiceInputs v;
				const bool nativeSlide = s[S_GLIDE] < 0.02f;
				v.pitch = (nativeSlide ? n.pitch : n.glided) + bendV;
				v.slide = nativeSlide && n.slide;
				v.gate = n.gate;
				v.trigger = retrig && !n.slide;
				v.accent = n.accent >= 0.5f;
				v.fm = n.snap / 12.f + fmOct;
				v.filterFm = ffmOct;
				if (v.trigger && phaseReset)
					acid.voice.phase = 0.f;
				if (fullEnv(s, n, retrig && !n.slide)) {
					v.filterEnv = 10.f * envF;
					v.ampEnv = envA;
					v.filterEnvOn = v.ampEnvOn = true;
					p.softAttack = 0.f;
				}
				if (keyOn)
					v.cutoffOct = s[S_KEYTRK] * (n.glided + 2.f);
				if (const int slowMode = Ni(2))
					acid.slowInto(v, slowMode, N(3), N(4), 0.f, dt);
				else if (acid.slow.phase > 0.f || acid.slow.vca > 0.f)
					acid.slow.reset();
				const bool pre = armPre(v, post, driveAmount, acid.voice.osRate);
				const bool fpre = foldOn && armFoldPre(v, pre, foldOn, acid.voice.osRate);
				if (filtList)
					armTap(v, pre, fpre, acid.voice.osRate);
				y = acid.voice.process(p, v);
				if (filtList) {
					const float vol = clampf(p.volume, 0.f, 1.f) * (1.f / 0.75f);
					y = vol * vol * throughList(s, v.filterEnvOn ? 0.1f * v.filterEnv : acid.voice.meg, accentHeld(acid.voice.amp), acid.voice.cv, accent, pre, post, foldOn, driveAmount, cutoffKnob, reso);
					break;
				}
				y = pre ? y * preTrim(driveAmount, 0.5f) : drive303(y, driveAmount);
				if (foldOn && !fpre)
					y = foldRun(y, rateNow);
				break;
			}
			case F_DEVIL: {  // (lot 2412 basses) the 303 of ACID, its Devil Fish on: Overdrv, Sweep, Acc Dec, Muffler, HiReso, Filt FM
				tb303::VoiceParams p;
				p.devil = true;
				p.tune = (s[S_TONE2] * 2.f - 1.f) * (5.f / 12.f);
				p.cutoff = cutoffKnob;
				p.resonance = reso;
				p.envMod = s[S_ENVAMT];
				p.accent = s[S_ACCENT];
				p.wave = tone1;
				p.morph = true;
				const float ov = clampf(N(0), 0.f, 1.f);  // none .. the stock level at a quarter .. 66.6 times
				if (ov != dvOvAt) {
					dvOvAt = ov;
					dvOv = ov <= 0.25f ? 4.f * ov : std::pow(66.6f, (ov - 0.25f) * (1.f / 0.75f));
				}
				p.df.overdrive = dvOv;
				p.df.decay = dvTime(0, s[S_DECAY]);       // Normal Decay, 30 ms .. 3 s
				p.accentDecay = dvTime(1, N(2));          // Accent Decay, the same
				p.df.vegDecay = dvTime(2, 2.f * s[S_ADECAY]);  // 16 ms .. 3 s on the lower half, then the sustain
				p.df.vegSustain = clampf(2.f * s[S_ADECAY] - 1.f, 0.f, 1.f);
				p.softAttack = 0.03f * s[S_ATTACK] * s[S_ATTACK];
				p.df.sweep = Ni(1);
				p.df.muffler = Ni(3);
				p.df.hiReso = Ni(4) != 0;
				p.df.filterFm = 4.f * N(5);
				p.df.tracking = 2700.f * s[S_KEYTRK] * s[S_KEYTRK];
				tb303::VoiceInputs v;
				const bool nativeSlide = s[S_GLIDE] < 0.02f;
				v.pitch = (nativeSlide ? n.pitch : n.glided) + bendV;
				v.slide = nativeSlide && n.slide;
				v.gate = n.gate;
				v.trigger = retrig && !n.slide;
				v.accent = n.accent >= 0.5f;
				v.fm = n.snap / 12.f + fmOct;
				v.filterFm = ffmOct;
				if (v.trigger && phaseReset)
					acid.voice.phase = 0.f;
				if (fullEnv(s, n, retrig && !n.slide)) {
					v.filterEnv = 10.f * envF;
					v.ampEnv = envA;
					v.filterEnvOn = v.ampEnvOn = true;
					p.softAttack = 0.f;
				}
				const bool pre = armPre(v, post, driveAmount, acid.voice.osRate);
				const bool fpre = foldOn && armFoldPre(v, pre, foldOn, acid.voice.osRate);
				if (filtList)
					armTap(v, pre, fpre, acid.voice.osRate);
				y = acid.voice.process(p, v);
				if (filtList) {
					const float vol = clampf(p.volume, 0.f, 1.f) * (1.f / 0.75f);
					y = vol * vol * throughList(s, v.filterEnvOn ? 0.1f * v.filterEnv : acid.voice.meg, accentHeld(acid.voice.amp), acid.voice.cv, accent, pre, post, foldOn, driveAmount, cutoffKnob, reso);
					break;
				}
				y = pre ? y * preTrim(driveAmount, 0.5f) : drive303(y, driveAmount);
				if (foldOn && !fpre)
					y = foldRun(y, rateNow);
				break;
			}
			case F_MOOG: {
				modeld::Params& p = moog.p;
				p.range[0] = p.range[1] = 3;  // 8': V/OCT is the note
				p.range[2] = Ni(3);           // oscillator 3 an octave under it ((r2) NATIVE Osc3 Rng)
				p.wave[0] = Ni(0);            // (r2) NATIVE Osc1 / Osc2 / Osc3 Wav: SAW, SAW, SQUARE
				p.wave[1] = Ni(1);
				p.wave[2] = Ni(2);
				p.freq3 = N(4);
				p.oscOn[0] = p.oscOn[1] = true;
				p.oscOn[2] = s[S_TONE2] > 0.01f;
				p.level[0] = 0.8f;
				p.level[1] = 0.75f;
				p.level[2] = s[S_TONE2];
				p.freq2 = (tone1 - 0.5f) * 0.3f;
				p.noiseOn = N(5) > 0.f;  // (r2) NATIVE Noise
				if (p.noiseOn)
					p.noiseLevel = N(5);
				p.cutoff = cutoffKnob;
				p.emphasis = reso;
				p.contourAmount = clampf(s[S_ENVAMT] * (1.f + 0.5f * accent), 0.f, 1.f);
				p.filterAttack = s[S_FATTACK];
				p.filterSustain = s[S_FSUSTAIN];
				p.loudnessAttack = s[S_ATTACK];
				// The DECAY switch on: the release is the decay knob, which takes
				// the Release control while no key is down.
				p.loudnessDecay = n.gate ? s[S_ADECAY] : s[S_RELEASE];
				p.filterDecay = n.gate ? s[S_DECAY] : s[S_RELEASE];
				p.loudnessSustain = s[S_SUSTAIN];
				p.decayOn = true;
				p.kbd1 = s[S_KEYTRK] > 0.33f;
				p.kbd2 = s[S_KEYTRK] > 0.66f;
				p.glideOn = n.slide;
				p.glide = 0.15f + 0.6f * s[S_GLIDE];
				p.volume = 1.f;
				modeld::Inputs in;
				in.voct = n.pitch + bendV;
				in.gate = n.gate ? 10.f : 0.f;
				in.osc = n.snap / 12.f + fmOct;
				// TRIG: the contours attack again while the gate stays up; SYNC: the
				// three oscillators start from the top of their ramp.
				in.trig = retrig && !n.slide ? 10.f : 0.f;
				in.sync = retrig && !n.slide && phaseReset ? 10.f : 0.f;
				modeld::Outputs o;
				const bool pre = armPre(in, post, driveAmount, moog.engine.voice.rate);  // (lot 0812, A7)
				const bool fpre = foldOn && armFoldPre(in, pre, foldOn, moog.engine.voice.rate);  // (corr rythme, C13)
				if (filtList)
					armTap(in, pre, fpre, moog.engine.voice.rate);
				moog.engine.process(p, in, o);
				if (filtList) {
					y = throughList(s, 0.1f * o.filterContour, 0.1f * o.loudnessContour, n.glided, accent, pre, post, foldOn, driveAmount, cutoffKnob, reso);
					break;
				}
				y = o.high * whistleTrim((reso - 0.6f) / 0.4f);  // (fix2) its whistle
				y = pre ? y * preTrim(driveAmount, 0.7f) : drive(y, driveAmount);
				if (foldOn && !fpre)
					y = foldRun(y, rateNow);
				break;
			}
			case F_SH101: {
				// (2026-11-13, ultime) the whole SH-101: its IR3109 and its ADSR.
				sh101::VoiceParams& p = sh101.p;
				p.sawLevel = 1.f - clampf(tone1, 0.f, 1.f);
				p.pulseLevel = clampf(2.f * tone1, 0.f, 1.f);
				p.pulseWidth = clampf(tone1 - 0.5f, 0.f, 0.5f) * 1.6f;
				p.subLevel = clampf(s[S_TONE2], 0.f, 1.f);
				p.subMode = Ni(1);  // (r2) NATIVE Sub Mode, Range, Noise, Trig
				p.range = Ni(2);
				p.noiseLevel = N(0);
				p.cutoff = cutoffKnob;
				p.resonance = reso;
				p.vcfEnv = clampf(s[S_ENVAMT] * (1.f + 0.5f * accent), 0.f, 1.f);
				p.vcfKybd = clampf(s[S_KEYTRK], 0.f, 1.f);
				p.vcaMode = sh101::VCA_ENV;
				p.attack = s[S_ATTACK];
				p.decay = s[S_ADECAY];
				p.sustain = s[S_SUSTAIN];
				p.release = s[S_RELEASE];
				p.trigMode = sh101::TRIG_GATE_TRIG;
				p.portamento = n.slide ? 0.2f + 0.5f * s[S_GLIDE] : 0.f;
				p.volume = 1.f;
				sh101::VoiceInputs v;
				v.pitch = n.pitch + n.snap / 12.f + bendV;
				v.fm = fmOct;
				v.gate = n.gate;
				v.glide = n.slide;
				v.envTrig = retrig && !n.slide;
				if (v.envTrig && phaseReset) {
					v.sync = true;
					v.syncX = 0.f;
				}
				const bool pre = armPre(v, post, driveAmount, sh101.voice.sampleRate);  // (lot 0812, A7)
				const bool fpre = foldOn && armFoldPre(v, pre, foldOn, sh101.voice.sampleRate);  // (corr rythme, C13)
				if (fullEnv(s, n, retrig && !n.slide)) {
					v.vcfEnvIn = envF;
					v.vcfEnvOn = true;
				}
				if (filtList) {
					armTap(v, pre, fpre, sh101.voice.sampleRate);
					sh101.voice.process(p, v);
					y = throughList(s, sh101.voice.vcfEnvNow, sh101.voice.gainNow, n.glided, accent, pre, post, foldOn, driveAmount, cutoffKnob, reso);
					break;
				}
				y = sh101.voice.process(p, v) * whistleTrim((reso - 0.6f) / 0.4f);  // (fix2) its whistle
				if (!pre)
					y = drive(y, driveAmount);
				if (foldOn && !fpre)
					y = foldRun(y, rateNow);
				break;
			}
			case F_DUB: {
				taurus::Params& p = dub.p;
				p.preset = taurus::VARIABLE;
				p.range = Ni(1);  // (r2) NATIVE Range, Osc B, Pedal, Loudness, Tune
				p.oscB = N(0);
				p.filter = N(2);
				p.loudness = N(3);
				p.tune = N(4);
				p.minitaur = Ni(5);  // (lot 2412 basses) 0 = the Taurus as before
				p.octave = false;
				p.cutoff = cutoffKnob;
				p.emphasis = reso;
				p.contour = clampf(s[S_ENVAMT] * (1.f + 0.5f * accent), 0.f, 1.f);
				p.contourAttack = s[S_FATTACK];
				p.contourDecay = s[S_DECAY];
				p.attack = s[S_ATTACK];
				p.sustain = s[S_SUSTAIN];
				p.decay = s[S_RELEASE];
				p.decayOn = true;
				p.beat = tone1;
				p.mix = s[S_TONE2];
				p.glideOn = n.slide;
				p.glide = 0.2f + 0.6f * s[S_GLIDE];
				taurus::Inputs in;
				in.voct = n.pitch + n.snap / 12.f + bendV;  // 0 V is the note itself (measured: tests/test_racine.cpp)
				in.gate = gateNow ? 10.f : 0.f;
				in.noteSync = p.minitaur > 0 && phaseReset && retrig && !n.slide;  // its Note Sync
				taurus::Outputs o;
				const bool pre = armPre(in, post, driveAmount, dub.engine.voice.rate);  // (lot 0812, A7)
				const bool fpre = foldOn && armFoldPre(in, pre, foldOn, dub.engine.voice.rate);  // (corr rythme, C13)
				if (fullEnv(s, n, retrig && !n.slide)) {
					in.ampEnv = envA;
					in.filtEnv = envF;
					in.envOn = true;
				}
				if (keyOn)
					in.cutoffOct = s[S_KEYTRK] * (n.glided + 2.f);
				if (filtList)
					armTap(in, pre, fpre, dub.engine.voice.rate);
				dub.engine.process(p, in, o);
				if (filtList) {
					const float open = envFull ? envF : p.contour > 0.001f ? clampf(dub.engine.tapContour / (8.7f * p.contour), 0.f, 1.2f) : 0.f;
					y = throughList(s, open, clampf(dub.engine.tapLoudness / 11.4f, 0.f, 1.f), n.glided, accent, pre, post, foldOn, driveAmount, cutoffKnob, reso);
					break;
				}
				y = pre ? o.audio * preTrim(driveAmount, 1.25f) : drive(o.audio, driveAmount);
				if (foldOn && !fpre)
					y = foldRun(y, rateNow);
				break;
			}
			default: {
				// A source, then the filter and the two contours.
				const float hzNote = kC4 * keptNote(clampf(pitch, -6.f, 6.f));
				const float hz = fmOn ? hzNote * fmMul : hzNote;  // (fm_wt)
				const float pitchFm = fmOn ? pitch + fmOct : pitch;
				float src = 0.f;
				float fe = fenv.process(n.gate, retrig && !n.slide, s[S_FATTACK], s[S_DECAY], s[S_FSUSTAIN], true) / modeld::kFilterContourPeak;
				switch (family) {
					case F_SUB808: {
						if (retrig && !n.slide)
							sub808.strike(0.6f + 0.4f * accent);
						float ring = 0.05f * keptRing(6.f * s[S_DECAY]);
						src = sub808.process(hz, ring, tone1, s[S_TONE2], N(0), N(1));
						break;
					}
					case F_REESE:
						if (retrig && !n.slide)
							reese.start(phaseReset);
						src = reese.process(hz, tone1, s[S_TONE2]);
						break;
					case F_FM:
						fm.build(tone1, s[S_TONE2], s[S_DECAY], s[S_FSUSTAIN], phaseReset, static_cast<uint8_t>(Ni(0)), static_cast<uint8_t>(Ni(1)),
						         static_cast<uint8_t>(Ni(2)), static_cast<uint8_t>(Ni(3)), static_cast<uint8_t>(Ni(4)));
						src = fm.process(pitchFm, gateNow, 0.5f + 0.5f * accent);
						break;
					case F_PLUCKED:
						plucked.natives(N(0), N(1), N(2), N(3), N(4), N(5));  // (r2) NATIVE
						src = plucked.process(pitch, gateNow, 0.55f + 0.45f * accent, s[S_DECAY], tone1, s[S_TONE2]);
						break;
					case F_SAW:
						if (retrig && !n.slide)
							saw.start(phaseReset);
						src = saw.process(hz, tone1, s[S_TONE2], N(0));
						break;
					case F_SQUARE:
						if (retrig && !n.slide)
							square.start(phaseReset);
						src = square.process(hz, tone1, s[S_TONE2], N(0));
						break;
					case F_TRI:
						if (retrig && !n.slide)
							tri.start(phaseReset);
						src = tri.process(hz, tone1, s[S_TONE2], N(0));
						break;
					case F_SYNC:
						if (retrig && !n.slide)
							sync.start(phaseReset);
						src = sync.process(hz, tone1, s[S_TONE2], N(0));
						break;
					case F_SUPERSAW:
						if (retrig && !n.slide)
							superSaw.start(phaseReset);
						src = superSaw.process(hz, tone1, s[S_TONE2], N(0));
						break;
					case F_WAVETABLE:
						if (retrig && !n.slide)
							wavetable.start(phaseReset);
						src = wavetable.process(hz, tone1, s[S_TONE2]);
						break;
					case F_SINE:
						if (retrig && !n.slide)
							sine.start(phaseReset);
						src = sine.process(hz, tone1, s[S_TONE2]);
						break;
					case F_BASIC:
						if (retrig && !n.slide)
							basic.start(phaseReset);
						src = basic.process(hz, tone1, s[S_TONE2], natMoved(0) ? keptBasic(N(0) / 1200.f) : 1.004631f);
						break;
					case F_CZ:
						if (retrig && !n.slide)
							cz.start(phaseReset);
						// The filter contour opens the DCW too (the CZ's DCW envelope).
						src = cz.process(hz, tone1 + clampf(s[S_ENVAMT], 0.f, 1.f) * (1.f + accent) * fe, s[S_TONE2]);
						break;
					case F_WEST:
						if (retrig && !n.slide)
							west.start(phaseReset);
						src = west.process(hz, tone1, s[S_TONE2], N(0));
						break;
					case F_XMOD:
						if (retrig && !n.slide)
							xmod.start(phaseReset);
						src = xmod.process(hz, tone1, s[S_TONE2]);
						break;
					// (2026-11-13, ultime) the monosynths of the house.
					case F_MS20:
						if (retrig && !n.slide)
							ms20.start(phaseReset);
						src = ms20.process(hz, tone1, s[S_TONE2], natMoved(0) ? 1.f + N(0) : 1.0046f);
						break;
					case F_SEM:
						if (retrig && !n.slide)
							semOsc.start(phaseReset);
						src = semOsc.process(hz, tone1, s[S_TONE2], natMoved(0) ? 1.f + N(0) : 1.0041f);
						break;
					case F_ODYSSEY:
						if (retrig && !n.slide)
							odyssey.start(phaseReset);
						src = odyssey.process(hz, tone1, s[S_TONE2], N(0));
						break;
					case F_PROONE:
						if (retrig && !n.slide)
							proOne.start(phaseReset);
						src = proOne.process(hz, tone1, s[S_TONE2], Ni(0) == 1 ? 0.5f : Ni(0) == 0 ? 0.25f : 1.f);
						break;
					case F_MONOPOLY:
						if (retrig && !n.slide)
							monoPoly.start(phaseReset);
						src = monoPoly.process(hz, tone1, s[S_TONE2], N(0));
						break;
					case F_ARP2600:
						if (retrig && !n.slide)
							arp2600.start(phaseReset);
						src = arp2600.process(hz, tone1, s[S_TONE2], N(0), N(1));
						break;
					case F_BASIMILUS: {  // (2026-11-13, ultime v2_a) struck at each new note
						bia::Controls bc = basimilus.controls(pitch, tone1, s[S_TONE2], s[S_DECAY], accent, N(0), N(1), Ni(2));
						if (retrig && !n.slide)
							basimilus.strike(bc);
						src = basimilus.process(bc);
						break;
					}
					case F_SUBHARM:  // (r1)
						if (retrig && !n.slide)
							subharm.start(phaseReset);
						src = subharm.process(hz, tone1, s[S_TONE2], N(0), N(1), Ni(2));
						break;
					case F_DPO:  // (r1) struck at each new note
						if (retrig && !n.slide)
							dpoOsc.strike(accent);
						src = dpoOsc.process(pitchFm, tone1, s[S_TONE2], N(0), N(1), N(2));
						break;
					case F_NEURO:  // (SONS3) the position: TONE 1, the filter contour (Env>Pos), the cutoff (Cut>Pos)
						if (retrig && !n.slide)
							neuroOsc.start(phaseReset);
						src = neuroOsc.process(hzNote, tone1 + N(0) * fe + N(1) * (cutoffKnob - 0.5f), s[S_TONE2], N(2), N(3), N(4), N(5), fmOn ? fmMul : 1.f, userTable);
						break;  // (fusion)
					case F_BASSGTR:  // (SONS4) plucked at each new note, a slide keeps the string
						src = bassGtr.process(pitch, n.glided, n.pitch, n.gate, retrig && !n.slide, accent, s[S_DECAY], tone1, s[S_TONE2],
						                      Ni(0), Ni(1), Ni(2), N(3), N(4), N(5));
						break;
					// (v2-spore) SPORE's own sources (Sources.hpp)
					case F_CMOS:
						if (retrig && !n.slide)
							cmos.start(phaseReset);
						src = cmos.process(hz, tone1, s[S_TONE2], N(0), N(1));
						break;
					case F_HYPER:
						if (retrig && !n.slide)
							hyper.start(phaseReset);
						src = hyper.process(hz, tone1, s[S_TONE2], N(0), N(1));
						break;
					case F_FMHOT:
						if (retrig && !n.slide)
							fmHot.start(phaseReset);
						src = fmHot.process(hz, tone1, s[S_TONE2], N(0), N(1));
						break;
					case F_RING:
						if (retrig && !n.slide)
							ring.start(phaseReset);
						src = ring.process(hz, tone1, s[S_TONE2], N(0), N(1));
						break;
					case F_TRAUTO:
						if (retrig && !n.slide)
							trauto.start(phaseReset);
						src = trauto.process(hz, tone1, s[S_TONE2], N(0), N(1));
						break;
					case F_ONDES:
						if (retrig && !n.slide)
							ondes.start(phaseReset);
						src = ondes.process(hzNote, tone1, s[S_TONE2], N(0), N(1), fmOn ? fmMul : 1.f);
						break;
					case F_SYNTHI:
						if (retrig && !n.slide)
							synthi.start(phaseReset);
						src = synthi.process(hz, tone1, s[S_TONE2], N(0), N(1), Ni(2), N(3), N(4), N(5));  // (LOT0312)
						break;
					case F_CHAOS:  // (lot 0312) TONE 1 Chaos, TONE 2 Lock, NATIVE Attract, Smooth
						if (retrig && !n.slide)
							chaos.start(phaseReset, Ni(0), tone1);
						src = chaos.process(hz, tone1, s[S_TONE2], N(0), N(1));
						break;
					case F_PULSAR:  // (lot 0312) TONE 1 Formant, TONE 2 Duty; Mode, Formant, Window, Mask, Decay, Env>Fmt
						if (retrig && !n.slide)
							pulsarOsc.start(phaseReset);
						src = pulsarOsc.process(hz, tone1, s[S_TONE2], Ni(0), Ni(1), Ni(2), N(3), N(4), N(5), fe);
						break;
					// (lot 0312) RACINE's VIRUS and WASP (racine/RfBodies.hpp), played as RACINE plays them
					case F_VIRUS:  // Semi 2, Detune, Sync, FM Amt, Punch, Wave
						if (retrig && !n.slide)
							virusOsc.start(phaseReset);
						src = virusOsc.process(hz, tone1, s[S_TONE2], N(0), N(1), Ni(2) != 0, N(3), N(4), Ni(5));
						break;
					case F_WASP: {  // Wave 1, Wave 2, Width, Foot 2, Noise, Tuning (the dividers' error: WASP)
						if (retrig && !n.slide)
							waspOsc.start(phaseReset);
						float whz = Ni(5) == 0 ? hzNote * static_cast<float>(wasp::dividerError(static_cast<int>(std::lround(12.f * pitch)))) : hzNote;
						src = waspOsc.process(whz, tone1, s[S_TONE2], Ni(0), Ni(1), N(2), Ni(3) - 1, N(4), fmOn ? fmMul : 1.f);
						break;
					}
					case F_BYTEBEAT:  // (lot 0312) Op, Flip, Rate, Bits, Smooth; the rhythm on Core's clock
						if (retrig && !n.slide)
							bytebeat.start(phaseReset);
						src = bytebeat.process(hz, tone1, s[S_TONE2], Ni(0), Ni(1), Ni(2), Ni(3), N(4), bpm, beat);
						break;
					case F_THEREMIN:  // (lot0312) the volume hand smoothed (20 ms): its timbre here, its gain after the contour
						handNow += (clampf(hand, 0.f, 1.f) - handNow) * std::min(1.f, 50.f * dt);
						if (retrig && !n.slide)
							theremin.start(phaseReset);
						src = theremin.process(hzNote, tone1, s[S_TONE2], N(0), N(1), N(2), handNow, fmOn ? fmMul : 1.f);
						break;
					// (lot 0412 rares2) RACINE's POLIVOKS, KOBOL, XPANDER (racine/RareBodies.hpp), played as RACINE plays them
					case F_POLIVOKS: {  // Wave 2, Foot 2, Tune 2, X-Mod, Noise, Mix Lvl
						if (retrig && !n.slide)
							polivoksOsc.start(phaseReset);
						// As in RACINE, offset mixer normalization above the initial level.
						const float extra = std::max(0.f, (s[S_TONE2] - 0.6f) / 0.4f);
						src = polivoksOsc.process(hz, tone1, s[S_TONE2] + extra * extra, Ni(0), Ni(1), N(2), N(3), N(4), N(5));
						break;
					}
					case F_KOBOL:  // Wave 2, Semi 2, Detune, Sync, Env>Wave, Noise
						if (retrig && !n.slide)
							kobolOsc.start(phaseReset);
						src = kobolOsc.process(hz, tone1 + N(4) * fe, s[S_TONE2], N(0), N(1), N(2), Ni(3) != 0, N(5));
						break;
					case F_XPANDER:  // Mode (its filter, below), Wave 1, Wave 2, Detune, Sync, FM; its matrix
						if (retrig && !n.slide)
							xpanderOsc.start(phaseReset);
						xpanderOsc.widthPulse = true;
						if (xpanderOsc.mx.step(xpmOff, hzNote, envShown, accent, press, bpm, n.gate, retrig && !n.slide, dt)) {
							namespace xpm = racine::xpm;
							const float* xm = xpanderOsc.mx.voice.mod;
							const float r1 = xm[xpm::DS_PITCH] != 0.f || xm[xpm::DS_PITCH1] != 0.f ? std::exp2(xm[xpm::DS_PITCH] + xm[xpm::DS_PITCH1]) : 1.f;
							float r2 = xm[xpm::DS_PITCH2] != 0.f ? std::exp2(7.f * xm[xpm::DS_PITCH2] / 12.f) : 1.f;
							if (xm[xpm::DS_PITCH] != 0.f)
								r2 *= std::exp2(xm[xpm::DS_PITCH]);
							const float l2 = xm[xpm::DS_VCO2LVL] != 0.f ? clampf(1.f + xm[xpm::DS_VCO2LVL], 0.f, 2.f) : 1.f;
							src = xpanderOsc.process(hz, clampf(tone1 + 0.9f * xm[xpm::DS_PW], 0.f, 1.f), s[S_TONE2], Ni(1), Ni(2), N(3), Ni(4) != 0,
							                         clampf(N(5) + xm[xpm::DS_FM], 0.f, 1.f), 1.f, r1, r2, l2);
						}
						else
							src = xpanderOsc.process(hz, tone1, s[S_TONE2], Ni(1), Ni(2), N(3), Ni(4) != 0, N(5));
						break;
					case F_BENJOLIN:  // (lot 2412 moteurs) Run 2, Run Filt, Sweep (its filter, below), Out, Loop, Clock
						if (retrig && !n.slide)
							benjoOsc.start(phaseReset);
						src = benjoOsc.process(hz, tone1, s[S_TONE2], N(0), Ni(3), Ni(4) != 0, Ni(5) != 0);
						break;
					case F_SYRINX:  // (lot 2412 moteurs) Wire, Peak Gap, Peak Q (its filters, below), Wave, Detune, Ring/Noi
						if (retrig && !n.slide)
							syrinxOsc.start(phaseReset);
						src = syrinxOsc.process(hz, s[S_TONE2], Ni(3), N(4), N(5));
						break;
					case F_SID:  // (lot 2412 moteurs) Wave, Mod, Voice 3, Filter and Grit (its filter, below), Arp
						if (retrig && !n.slide)
							sidOsc.start(phaseReset);
						src = sidOsc.process(hz, tone1, s[S_TONE2], Ni(0), Ni(1), N(2), Ni(4));
						break;
					case F_OSCAR:  // (lot 2412 moteurs) Mode, Separat, Overdrv (its filters, below), Duo, Detune, PWM
						if (retrig && !n.slide)
							oscarOsc.start(phaseReset);
						src = oscarOsc.process(hz, tone1, s[S_TONE2], N(3), N(4), N(5));
						break;
					case F_MONOMACH:  // (lot 2412 basses) Model, Width, Extra, Motion, Bits
						if (retrig && !n.slide)
							monoOsc.start(phaseReset);
						src = monoOsc.process(hz, Ni(0), tone1, s[S_TONE2], N(1), N(2), N(3), N(4), fe);
						break;
					case F_MOTHER32: {  // (lot 2412 basses) VCF and Feedbk (its filter, below), Width, LFO Rate, LFO>Frq, LFO>PW
						if (retrig && !n.slide)
							motherOsc.start(phaseReset);
						// Give the last part of the saw-to-pulse crossfade more travel.
						const float wave = tone1 - std::max(0.f, tone1 - 0.25f) * (1.f - tone1);
						src = motherOsc.process(hz, wave, 0.7f * s[S_TONE2], N(1), N(2), N(3), N(4));
						break;
					}
					case F_SUB37:  // (lot 2412 basses) MultiDrv and Slope (its filter, below), Osc2 Frq, Sync, Sub, Feedbk
						if (retrig && !n.slide)
							sub37Osc.start(phaseReset);
						src = sub37Osc.process(hz, tone1, s[S_TONE2], N(2), Ni(3) != 0, N(4), N(5));
						break;
					case F_TRAVELER:  // (2026-12-25, moteurs 4) HiPass (its filter, below), Osc2 Frq, Ring, Noise, Bend, Speed
						if (retrig && !n.slide)
							travelOsc.start(phaseReset);
						src = travelOsc.process(hz, tone1, s[S_TONE2], N(1), N(2), N(3), N(4), N(5));
						break;
					case F_CS30:  // (2026-12-25, moteurs 4) Route, Mode 1, Mode 2, Gap, Env 2 (its filters, below), Ring
						if (retrig && !n.slide)
							cs30Osc.start(phaseReset);
						src = cs30Osc.process(hz, tone1, s[S_TONE2], N(5));
						break;
					case F_BUZZER:  // (2026-12-25, moteurs 5) its settings in the order of moteurs/puces/Buzzer.hpp
						if (retrig && !n.slide)
							buzzOsc.start(phaseReset);
						src = buzzOsc.process(hz, N(0), N(1), tone1, N(2), s[S_TONE2], N(3), N(5), N(4) * fe, aenv.v / modeld::kLoudnessContourPeak, bpm);
						break;
					case F_FMDAC:  // (2026-12-25, moteurs 5) its settings in the order of moteurs/puces/FmDac.hpp
						if (retrig && !n.slide)
							fmDacOsc.start(phaseReset);
						src = fmDacOsc.process(hz, N(0), tone1, N(2), N(1), N(3), N(4), s[S_TONE2], N(5) * fe, aenv.v / modeld::kLoudnessContourPeak, bpm);
						break;
					case F_RASP:  // (2026-12-25, moteurs 5) its settings in the order of moteurs/puces/Rasp.hpp
						if (retrig && !n.slide)
							raspOsc.start(phaseReset);
						src = raspOsc.process(hz, N(0), N(1), N(2), tone1, s[S_TONE2], N(3), N(4), N(5) * fe, aenv.v / modeld::kLoudnessContourPeak, bpm);
						break;
					case F_CHAIN:  // (2026-12-25, moteurs 5) its settings in the order of moteurs/puces/Chain.hpp
						if (retrig && !n.slide)
							chainOsc.start(phaseReset);
						src = chainOsc.process(hz, N(0), N(1), tone1, s[S_TONE2], N(2), N(3), N(4), N(5) * fe, aenv.v / modeld::kLoudnessContourPeak, bpm);
						break;
					case F_ONEBIT:  // (2026-12-25, moteurs 5) its settings in the order of moteurs/puces/OneBit.hpp
						if (retrig && !n.slide)
							bitOsc.start(phaseReset);
						src = bitOsc.process(hz, N(0), N(1), tone1, N(2), s[S_TONE2], N(3), N(4), N(5) * fe, aenv.v / modeld::kLoudnessContourPeak, bpm);
						break;
					case F_GENDY:  // (2026-12-25, moteurs 5) its settings in the order of moteurs/puces/Gendy.hpp
						if (retrig && !n.slide)
							gendyOsc.start(phaseReset);
						src = gendyOsc.process(hz, N(0), tone1, s[S_TONE2], N(1), N(4), N(2), N(3), N(5) * fe, aenv.v / modeld::kLoudnessContourPeak, bpm);
						break;
					case F_MICROBRUTE:  // (lot 2412 basses) Mode and Brute (its filter, below), Mix, Overtone, Sub>5th, Width; the contour on the Metalizer
						if (retrig && !n.slide)
							bruteOsc.start(phaseReset);
						src = bruteOsc.process(hz, clampf(tone1 + 0.5f * s[S_ENVAMT] * fe * (1.f - tone1), 0.f, 1.f), s[S_TONE2], N(2), N(3), N(4), N(5));
						break;
					case F_MACRO:  // (lot 2412 moteurs 2) Model, Harmo, Aux, Env>Tim, Env>Mor
						if (retrig && !n.slide)
							macroOsc.start(phaseReset);
						src = macroOsc.process(hz, Ni(0), tone1 + N(3) * fe, s[S_TONE2] + N(4) * fe, N(1), N(2));
						break;
					case F_MACROB: {  // (lot 2412 moteurs 2) Model, Bits, Rate, Env>Tim, Env>Col
						if (retrig && !n.slide)
							macroBOsc.start(phaseReset);
						// Keep room for a positive contour above the initial Timbre.
						const float rise = N(3) * fe;
						const float room = clampf((1.f - tone1) / 0.65f, 0.f, 1.f);
						src = macroBOsc.process(hz, Ni(0), tone1 + (rise > 0.f ? rise * room : rise), s[S_TONE2] + N(4) * fe, Ni(1), Ni(2));
						break;
					}
					case F_LOQUEL:  // (lot 2412 moteurs 2) Algo, Pitch A, Mod, Fold, Sync, Env>Dmp
						if (retrig && !n.slide)
							loquelOsc.start(phaseReset);
						src = loquelOsc.process(hz, Ni(0), clampf(tone1 + N(5) * fe, 0.f, 1.f), s[S_TONE2], N(2), N(3), N(1), Ni(4));
						break;
					case F_MANIS:  // (lot 2412 moteurs 2) Mode, Profund, Bash, Decay, LPF
						if (retrig && !n.slide)
							manisOsc.start(phaseReset);
						src = manisOsc.process(hz, Ni(0), tone1, s[S_TONE2], N(1), N(2), N(3), N(4));
						break;
					case F_CURSUS:  // (lot 2412 moteurs 2) Set, Struct, Tilt, Edge, Fold, Env>Cen
						if (retrig && !n.slide)
							cursusOsc.start(phaseReset);
						src = cursusOsc.process(hz, Ni(0), clampf(tone1 + N(5) * fe, 0.f, 1.f), s[S_TONE2], N(1), N(2), N(3), N(4));
						break;
					case F_HERTZ:  // (lot 2412 moteurs 2) Dest, Mod Pit, Shaper, Wave, Env>Amt
						if (retrig && !n.slide)
							hertzOsc.start(phaseReset);
						src = hertzOsc.process(hz, clampf(tone1 + N(4) * fe, 0.f, 1.f), s[S_TONE2], Ni(0), N(1), Ni(2), Ni(3));
						break;
					case F_PISTON:  // (lot 2412 moteurs 2) Z, Osc 2, Pitch 2, Unison, Drive, Env>X
						if (retrig && !n.slide)
							pistonOsc.start(phaseReset);
						src = pistonOsc.process(hz, clampf(tone1 + N(5) * fe, 0.f, 1.f), s[S_TONE2], N(0), N(1), N(2), N(3), N(4), 0);
						break;
					case F_SHIFTER:  // (lot 2412 moteurs 2) Combo, Bank, Ratio, Fold, Echo, Chord
						if (retrig && !n.slide)
							shifterOsc.start(phaseReset);
						src = shifterOsc.process(hz, tone1, s[S_TONE2], Ni(0), Ni(1), Ni(2), N(3), N(4), Ni(5));
						break;
					case F_CLUSTER:  // (lot 2412 moteurs 3) Scale, Balance, Cross, Twist, Shape, Detune
						if (retrig && !n.slide)
							clusterOsc.start(phaseReset);
						src = clusterOsc.process(hz, tone1, s[S_TONE2], Ni(0), N(1), N(2), N(3), Ni(4), N(5));
						break;
					case F_BLIPPOO: {  // (lot 2512, circuits) Peak, Gap, Rate 2, Sweep, Twist, Leap
						if (retrig && !n.slide)
							blippooOsc.start(phaseReset);
						const int h1 = Ni(0);
						src = blippooOsc.process(hz, tone1, s[S_TONE2], h1, h1 + Ni(1), N(2), N(3), N(4), N(5));
						break;
					}
					case F_PUNK:  // (lot 2512, circuits) Top, Steps, Detune, Env>Len, Speaker
						if (retrig && !n.slide)
							punkOsc.start(phaseReset);
						src = punkOsc.process(hz, clampf(tone1 + N(3) * fe, 0.f, 1.f), s[S_TONE2], Ni(0), Ni(1), N(2), N(4));
						break;
					case F_SPELL:  // (lot 2512, circuits) Phrase, Read, Speed, Rough, Breath, Buzz
						if (retrig && !n.slide)
							spellOsc.start(phaseReset);
						src = spellOsc.process(hz, tone1, s[S_TONE2], Ni(0), Ni(1), N(2), N(4), Ni(3), N(5));
						break;
					case F_MOUTH:  // (lot 2512, circuits) Phrase, Read, Speed, Bits, Bend, Breath
						if (retrig && !n.slide)
							mouthOsc.start(phaseReset);
						src = mouthOsc.process(hz, tone1, s[S_TONE2], Ni(0), Ni(1), N(2), Ni(3), N(4), N(5));
						break;
					case F_ONDE: {  // (lot1512 ondebasse) as RACINE: started at each new attack, held while the contour sounds
						const float lv[onde::bass::L_COUNT] = {N(0), N(1), N(2), N(3), N(4), N(5)};
						ondeOsc.setLevels(lv);
						ondeOsc.defaultWarp = true;
						ondeOsc.off = ondeOff;
						ondeOsc.tone1 = tone1;
						ondeOsc.tone2 = s[S_TONE2];
						if ((retrig && !n.slide) || (n.gate && !ondeOsc.running()))
							ondeOsc.attack(hzNote, clampf(n.accent, 0.f, 1.f), phaseReset);
						src = ondeOsc.process(hzNote, envShown, n.gate);
						break;
					}
					default:
						rolling.c.air = N(0);  // (r2) NATIVE Air, Air Amt, Constant
						rolling.c.airAmount = N(1);
						rolling.c.constant = Ni(2);
						src = rolling.process(pitchFm, gateNow, tone1, s[S_TONE2], phaseReset);
						break;
				}
				if (family != F_ONDE && (xmMode >= 0.5f || !xm.idle())) {  // (lot2012 basses) X-MOD: the source and oscillator 2
					if (retrig && !n.slide && phaseReset)
						xm.restart();
					src = xm.process(src, hz, racine::xmod::clampMode(xmMode), xmAmt, xmRatio, dt);
				}
				if (filtList)  // (29/12) what went to the voice's filter by another way joins it
					src = listGain(family) * (family == F_SYRINX ? src + syrinxOsc.aux : family == F_CS30 ? 0.7f * (src + cs30Osc.b) : src);
				tapSource = src;
				if (foldOn && !foldPost)  // (corr rythme, C13) FOLD PRE: between the source and the filter
					src = foldRun(src, rateNow);
				if (!post)
					src = drive(src, driveAmount);
				if (!filtList && (family == F_BENJOLIN || family == F_SYRINX || family == F_SID || family == F_OSCAR)) {  // (lot 2412 moteurs) whole voices: their own filters
					const float cutoff = sourceCutoffHz(cutoffKnob, fe, s[S_ENVAMT], accent, s[S_KEYTRK], n.glided);
					switch (family) {
						case F_BENJOLIN: y = benjoFilt.process(src, cutoff, reso, N(2), N(1), benjoOsc); break;
						case F_SYRINX: {
							// TONE 1 the middle of the peaks, 120 Hz to 4 kHz; the contour and the keyboard on them too, at half
							const float peak = 120.f * std::exp2(5.f * tone1 + 1.5f * s[S_ENVAMT] * fe + 0.5f * s[S_KEYTRK] * (n.glided + 2.f));
							y = syrinxFilt.process(src, syrinxOsc.aux, cutoff, reso, peak, N(1), N(2), Ni(0));
							break;
						}
						case F_SID: y = sidFilt.process(src, cutoff, reso, Ni(3), N(5)); break;
						case F_OSCAR: y = oscarFilt.process(src, cutoff, reso, Ni(0), N(1), N(2)); break;
						default: break;
					}
					if (post)
						y = drive(y, driveAmount);
					if (foldOn && foldPost)
						y = foldRun(y, rateNow);
					const float a = aenv.process(n.gate, retrig && !n.slide, s[S_ATTACK], n.gate ? s[S_ADECAY] : s[S_RELEASE], s[S_SUSTAIN], true)
					              / modeld::kLoudnessContourPeak;
					envShown = a;
					y *= a * accentGain(a, accent);
					break;
				}
				if (!filtList && (family == F_MOTHER32 || family == F_SUB37 || family == F_MICROBRUTE || family == F_TRAVELER || family == F_CS30)) {  // (lot 2412 basses) whole voices: their own filters
					const float cutoff = sourceCutoffHz(cutoffKnob, fe, s[S_ENVAMT], accent, s[S_KEYTRK], n.glided);
					y = family == F_MOTHER32 ? motherFilt.process(src, cutoff, reso, Ni(0), N(5))
					    : family == F_SUB37  ? sub37Filt.process(src, cutoff, reso, Ni(1), N(0))
					    : family == F_MICROBRUTE ? bruteFilt.process(src, cutoff, reso, Ni(0), N(1))
					    : family == F_TRAVELER   ? travelFilt.process(src, cutoff, reso, N(0))
					    // the second filter: GAP octaves away, the contour on it by its own amount, up or down
					                             : cs30Filt.process(src, cs30Osc.b, cutoff,
					                                                clampf(sourceCutoffHz(cutoffKnob, 0.f, 0.f, accent, s[S_KEYTRK], n.glided) * std::exp2(N(3) + 5.f * N(4) * fe), 20.f, 20000.f),
					                                                reso, Ni(0), Ni(1), Ni(2));
					y *= whistleTrim((reso - 0.6f) / 0.4f);  // (mot5 son) their whistle, as MOOG's and SH-101's
					if (post)
						y = drive(y, driveAmount);
					if (foldOn && foldPost)
						y = foldRun(y, rateNow);
					const float a = aenv.process(n.gate, retrig && !n.slide, s[S_ATTACK], n.gate ? s[S_ADECAY] : s[S_RELEASE], s[S_SUSTAIN], true)
					              / modeld::kLoudnessContourPeak;
					envShown = a;
					y *= a * accentGain(a, accent);
					break;
				}
				if (!filtList && family == F_XPANDER) {  // (lot 0412 rares2) a whole voice: its own filter, its Mode, its matrix (RACINE's)
					namespace xpm = racine::xpm;
					float cutoff = sourceCutoffHz(cutoffKnob, fe, s[S_ENVAMT], accent, s[S_KEYTRK], n.glided);
					const bool mxOn = xpanderOsc.mx.live;
					const float* xm = xpanderOsc.mx.voice.mod;
					if (mxOn && xm[xpm::DS_CUTOFF] != 0.f)
						cutoff = clampf(cutoff * std::exp2(3.f * xm[xpm::DS_CUTOFF]), 10.f, 22000.f);
					y = xpanderOsc.filter.process(src, cutoff, mxOn ? clampf(reso + xm[xpm::DS_RESO], 0.f, 1.f) : reso, Ni(0));
					if (post)
						y = drive(y, driveAmount);
					if (foldOn && foldPost)  // (corr rythme, C13) FOLD POST
						y = foldRun(y, rateNow);
					float a = aenv.process(n.gate, retrig && !n.slide, s[S_ATTACK], n.gate ? s[S_ADECAY] : s[S_RELEASE], s[S_SUSTAIN], true)
					        / modeld::kLoudnessContourPeak;
					envShown = a;
					y *= a * accentGain(a, accent);
					if (mxOn && xm[xpm::DS_LEVEL] != 0.f)
						y *= clampf(1.f + xm[xpm::DS_LEVEL], 0.f, 2.f);
					break;
				}
				float cutoff = sourceCutoffHz(cutoffKnob, fe, s[S_ENVAMT], accent, s[S_KEYTRK], n.glided);
				float level = 1.f;
				if (family == F_XPANDER && xpanderOsc.mx.live) {  // (29/12) its matrix plays on the filter of the list too
					namespace xpm = racine::xpm;
					const float* xm = xpanderOsc.mx.voice.mod;
					cutoff = clampf(cutoff * std::exp2(3.f * xm[xpm::DS_CUTOFF]), 10.f, 22000.f);
					reso = clampf(reso + xm[xpm::DS_RESO], 0.f, 1.f);
					level = clampf(1.f + xm[xpm::DS_LEVEL], 0.f, 2.f);
				}
				y = level * listFilter(src, s, cutoff, cutoffKnob, reso, post, foldOn, driveAmount);
				float a = aenv.process(n.gate, retrig && !n.slide, s[S_ATTACK], n.gate ? s[S_ADECAY] : s[S_RELEASE], s[S_SUSTAIN], true)
				        / modeld::kLoudnessContourPeak;
				envShown = a;
				y *= a * accentGain(a, accent);
				if (family == F_THEREMIN)  // (lot0312) the volume hand
					y *= handNow;
				break;
			}
		}
		y *= kFamilyGain[family] * 2.f * clampf(s[S_BODYLVL], 0.f, 1.f) * 0.5f * clampf(m.level, 0.f, 1.f);
		// (corr rythme, C13) A fold is louder than the plain body (its harmonics,
		// K-weighted, through the filter and the drive after it too): 0.2 to 1.8 LU
		// over six GEN DARKPSY draws at FOLD 0.27-0.49. -4 dB at FOLD 1, after
		// the whole body, takes it within 1 LU (tests/test_corr_rythme_fold.cpp).
		if (foldOn)
			y *= 1.f - 0.37f * foldNow;
		if (swGain < 1.f)
			y *= smoothFade(swGain);
		if (!std::isfinite(y)) {
			reset();
			y = 0.f;
		}
		y = phaseSeam.join(y, retrig, dt, n.slide, phaseReset && startsPhase(), strikesOver(), startsHigh(), (family == F_SUB808 && s[S_TONE1] > 0.f));
		if (famWas != 0.f) {  // (an2212 moteurs) see choose(): from where it stood to the new one, 6 ms
			y += famSeam * famSeam * (3.f - 2.f * famSeam) * (famWas - y);
			famSeam -= dt / 0.006f;
			if (famSeam <= 0.f)
				famWas = 0.f;
		}
		out = y;
		return y;
	}
};

/// (lot 0812C live, ANALYSE_0712 D5) The tables the bodies build at their
/// first use, built now: the module's constructor (the UI thread) calls this.
/// Before, the first FM note after a GEN built the DX7's tables in one sample
/// of the audio thread (SPORE 3.2 ms, ROSEE 1.2 to 7 ms), the first SUPERSAW
/// the JP-8000's bridge, the first CRY its drive's table, the first 808 sub
/// its diode clip.
inline void warmTables() {
	racine::mono::warm();  // (lot 2412 basses)
	racine::oscar::warm();  // (lot 2412 moteurs)
	moteurs::plaits::warm();  // (lot 2412 moteurs 2)
	(void)oscilloFilterTrim(0);
	moteurs::cursus::warm();  // (lot 2412 moteurs 2)
	moteurs::ondes::warm();  // (lot 2412 moteurs 2)
	moteurs::cluster::warm();  // (lot 2412 moteurs 3)
	moteurs::lpc::warm();  // (lot 2512, circuits) the words analysed
	fm7::tables();
	jp8000::bridgeTable();
	core::drive::compTable();
	r1000::warmShapers();
	plonk::ModeTables::get();
	dpo::ShapeTable::get();
	virusb::waveTables();
	wave22::WaveStore::get();
}

}  // namespace spore
