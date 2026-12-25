// Jupiter 8: what sits around the eight voices. The key assigner (SOLO, UNISON,
// POLY 1, POLY 2), the arpeggiator, HOLD, the LFO and its delay, the bender
// section, the computer tuning and the output buses. Free of <rack.hpp>.
//
// One layer only: the WHOLE key mode, in which "the entire keyboard will react
// to one patch as a single, eight voice polyphonic instrument" [Manual p.11].
// DUAL and SPLIT, which give four voices to each of two patches, are not here.
//
// The frame of this engine (keys of the cable and of the panel, notes that the
// arpeggio plays by itself, twice the sample rate and a half-band filter)
// comes from NORDLEAD/src/dsp/Lead.hpp of this repository.
#pragma once
#include "Voice.hpp"

#include <cstring>

namespace jupiter8 {

static constexpr int kCables = 16;      // channels of a cable of Rack
static constexpr int kPanelKeys = 61;   // the keyboard: "61 Note, 5 Octaves" [Service p.1]
static constexpr int kKeys = kCables + kPanelKeys;
static constexpr int kShots = 8;        // notes played by the arpeggio
static constexpr int kNotes = kKeys + kShots;
/** The lowest C of the keyboard, two octaves under its centre C. */
static constexpr float kLowestKeyVolts = -2.f;
/** Under this sample rate of Rack the voices run at twice the rate. */
static constexpr float kOversampleBelow = 60000.f;

enum Assign { SOLO, UNISON, POLY1, POLY2 };
enum ArpMode { ARP_OFF, ARP_UP, ARP_DOWN, ARP_UP_DOWN, ARP_RANDOM };
enum LfoWave { LFO_SINE, LFO_SAW, LFO_SQUARE, LFO_RANDOM };
enum PwmMode { PWM_LFO, PWM_MANUAL, PWM_ENV1 };
enum FreqMod { MOD_VCO1, MOD_BOTH, MOD_VCO2 };
enum PortaMode { PORTA_UPPER, PORTA_OFF, PORTA_ON };

// --- LFO [Service p.1, p.29, p.36] ---------------------------------------------
// "Rate 0.05 - 40 Hz" in the specifications, but the adjustment sets the top
// of the slider at "exactly 3 complete cycles" in 100 ms: 30 Hz, which is
// followed. The rate goes through an exponential converter (a transistor
// pair): equal ratios for equal travel.
static constexpr float kLfoSlowest = 0.05f, kLfoFastest = 30.f;
inline float lfoHz(float slider) {
	return kLfoSlowest * std::pow(kLfoFastest / kLfoSlowest, clampf(slider, 0.f, 1.f));
}
/** "Delay Time 0 - 4 s"; "adjust CON VR8 so that VCO becomes being modulated
approx. 4 sec after the key first depressed" [Service p.1, p.29]. Nothing at
0; the law between is not written: 20 ms to 4 s, exponential (est.). */
inline float lfoDelaySeconds(float slider) {
	return slider > 0.f ? 0.02f * std::pow(200.f, clampf(slider, 0.f, 1.f)) : 0.f;
}
/** Share of the delay during which the LFO is still absent; it then comes in
along a ramp (est.: the diagram shows a ramp generator and a BA662 on the
LFO, their values were not read). */
static constexpr float kLfoDelayDead = 0.6f;

/** "Arpeggio Rate 1 - 20 Hz" [Service p.1]; exponential (est.). */
inline float arpHz(float slider) {
	return std::pow(20.f, clampf(slider, 0.f, 1.f));
}
/** Share of a step during which a note of the arpeggio is held (est.). */
static constexpr float kArpGate = 0.5f;

// --- Bender section ----------------------------------------------------------------
// "Press A3 key. Sway and hold BENDER lever at extreme left, adjust VCO BEND
// to display 1 cycle [of A2] ... Press A1 key, bender at extreme right, set
// VR3 for complete 1 cycle" [Service p.29]: the slider is brought to one
// octave, so its top is more. Taken as 16 semitones (est.); the filter is
// moved by the same voltage, on the scale of its cutoff: 2.4 octaves (est.).
static constexpr float kBendVcoOctaves = 16.f / 12.f;
static constexpr float kBendVcfOctaves = 2.4f;
/** Depth of the LFO MODULATION pad at the top of its sliders (est.). */
static constexpr float kPadVcoOctaves = 0.5f;
static constexpr float kPadVcfOctaves = 1.5f;
/** LFO MOD RISE TIME: a 500 k audio-taper pot and 3.3 k charge 2.2 uF
[Service p.18]. Seconds of time constant; the taper (15 % of the resistance
at half travel) is the usual one (est.). */
inline float riseTau(float knob) {
	knob = clampf(knob, 0.f, 1.f);
	float taper = knob < 0.5f ? 0.3f * knob : 0.15f + 1.7f * (knob - 0.5f);
	return (3.3e3f + 500e3f * taper) * 2.2e-6f;
}
/** The pad let go: the capacitor is emptied by a transistor (est. 5 ms). */
static constexpr float kPadFallTau = 0.005f;

/** "Master Tunable Range" +/-50 cents [Manual p.30]. */
static constexpr float kMasterTuneCents = 50.f;
/** VCO-2 FINE TUNE "+/-50 Cents" [Service p.1]. */
static constexpr float kFineTuneCents = 50.f;

// --- Output ------------------------------------------------------------------------
// One voice leaves its board at 3 V p-p [Service p.28]. Rack wants about 5 V
// for one voice: with VOLUME right up one voice at the nominal LEVEL gives
// +/-5 V. VOLUME opens at 7, where a voice gives +/-2.5 V and a chord stays
// under the 10 V of a Rack output; its law is the square of the knob (est.).
static constexpr float kOutVolts = 5.f / 1.5f;

/** Linear up to 8 V, then a soft knee that ends at 11 V (as the other
polyphonic instruments of this repository). */
inline float outputClip(float v) {
	if (!std::isfinite(v))
		return 0.f;
	float a = std::fabs(v);
	if (a <= 8.f)
		return v;
	float y = 8.f + 3.f * std::tanh((a - 8.f) / 3.f);
	return v < 0.f ? -y : y;
}

/** The sound: what a patch of the machine stores. Sliders 0..1. */
struct Patch {
	int range1 = 1;         // 16', 8', 4', 2'
	int wave1 = W1_SAW;
	float crossMod = 0.f;
	int range2 = 12;        // semitones above 16'
	float fine2 = 0.f;      // -1..1
	int wave2 = W2_SAW;
	bool sync = false, low2 = false;
	float vcoLfo = 0.f, vcoEnv = 0.f;
	int freqMod = MOD_BOTH;
	float pwm = 0.f;
	int pwmMode = PWM_MANUAL;
	float sourceMix = 0.f;  // 0: VCO-1, 1: VCO-2
	float hpf = 0.f;
	float cutoff = 1.f, resonance = 0.f;
	bool slope24 = true;
	float vcfEnv = 0.f;
	bool vcfEnv2 = false;
	float vcfLfo = 0.f, keyFollow = 0.f;
	float vcaLevel = kLevelNominal;
	int vcaLfo = 0;
	float a[2] = {}, d[2] = {}, s[2] = {1.f, 1.f}, r[2] = {};
	bool envKeyFollow[2] = {};
	bool invert1 = false;
	float lfoRate = 0.5f, lfoDelay = 0.f;
	int lfoWave = LFO_SINE;
};

/** What is played rather than stored, and what Rack adds. */
struct Controls {
	int assign = POLY1;
	bool hold = false;
	int arpMode = ARP_OFF, arpRange = 1;
	float arpRate = 0.5f;
	bool arpExternal = false;
	float portamento = 0.f;
	int portaMode = PORTA_OFF;
	float volume = 0.7f, balance = 0.5f, masterTune = 0.f;
	float bender = 0.f;
	float bendVco = 0.f, bendVcf = 0.f, padVco = 0.f, padVcf = 0.f, riseTime = 0.f;
	bool bendVco1 = true, bendVco2 = true, bendVcfOn = false, padVcoOn = true, padVcfOn = false;
	bool pad = false;
	bool phaseReset = false, spreadOut = false, tune = false;
	float voiceSpread = 1.f;
};

struct Inputs {
	int channels = 0;
	float pitch[kCables] = {}, gate[kCables] = {};
	uint64_t keys = 0;          // the keyboard of the panel, bit 0 its lowest C
	float bend = 0.f;           // +/-5 V
	float lfoMod = 0.f;         // 0..10 V: the pad, and how far it is pressed
	bool lfoModOn = false;
	float clock = 0.f;
	float vcf = 0.f;            // volts, 1 V per octave
	float vca = 10.f;           // 0..10 V
	bool vcaOn = false;
	float hold = 0.f;
	float portamento = 0.f;
	bool portamentoOn = false;
};

struct Outputs {
	float upper = 0.f, lower = 0.f, mix = 0.f;
	float cv = 0.f, gate = 0.f;  // the highest note
	bool arpStep = false;
	int sounding = 0;
	int gates = 0;               // bit i: voice i has its gate
	float lfo = 0.f;             // -1..1, for the light of the panel
};

/** The LFO [Service p.36]: a triangle oscillator around a BA662; the sine is
the triangle through two diodes, the sawtooth the triangle folded by a FET,
RANDOM a sample of the noise at each cycle. Sine, sawtooth and rectangle all
leave at 10 V p-p. The sawtooth is drawn on the panel as a jump followed by a
fall [Manual p.8]. */
struct Lfo {
	float phase = 0.f, held = 0.f;
	Noise dice{0x2F6E2B15u};

	void reset() {
		phase = 0.f;
		dice.reset();
		held = dice.next();
	}
	float process(int wave, float hz, float dt) {
		phase += hz * dt;
		if (phase >= 1.f) {
			phase -= std::floor(phase);
			held = dice.next();
		}
		switch (wave) {
			case LFO_SINE: return std::sin(2.f * kPi * phase);
			case LFO_SAW: return 1.f - 2.f * phase;
			case LFO_SQUARE: return phase < 0.5f ? 1.f : -1.f;
			default: return held;
		}
	}
};

/** Brings the voices back from twice the rate of Rack: a half-band lowpass
(63 taps, Kaiser window, flat to 20 kHz at 96 kHz and 80 dB down from 28 kHz)
and one sample out of two. From NORDLEAD/src/dsp/Lead.hpp. */
struct Halfband {
	static constexpr int kTaps = 63;
	float h[kTaps];
	float buffer[64] = {};
	int pos = 0;

	Halfband() {
		auto bessel = [](double x) {
			double sum = 1.0, term = 1.0;
			for (int n = 1; n < 30; n++) {
				term *= (x / (2.0 * n)) * (x / (2.0 * n));
				sum += term;
			}
			return sum;
		};
		const double beta = 8.0;
		const int centre = kTaps / 2;
		double total = 0.0;
		for (int i = 0; i < kTaps; i++) {
			int n = i - centre;
			double sinc = n == 0 ? 1.0 : std::sin(0.5 * 3.14159265358979 * n) / (0.5 * 3.14159265358979 * n);
			double r = (double) n / centre;
			double w = bessel(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / bessel(beta);
			h[i] = (float) (0.5 * sinc * w);
			total += h[i];
		}
		for (float& v : h)
			v = (float) (v / total);
	}
	void reset() {
		for (float& v : buffer)
			v = 0.f;
	}
	void push(float x) {
		pos = (pos + 1) & 63;
		buffer[pos] = x;
	}
	/** The filtered sample, to be read after every second push. */
	float out() const {
		float y = h[kTaps / 2] * buffer[(pos - kTaps / 2) & 63];
		for (int i = 0; i < kTaps; i += 2)
			y += h[i] * buffer[(pos - i) & 63];
		return y;
	}
};

struct Engine {
	float hostRate = 48000.f;
	Shared shared;
	Voice voices[kVoices];
	Lfo lfo;
	Noise noiseGen[2] = {Noise(0x1F123BB5u), Noise(0x5A17C3E9u)};
	Halfband decimUpper, decimLower;

	// --- Keys -------------------------------------------------------------------
	bool down[kKeys] = {};          // the key is down
	bool held[kKeys] = {};          // down, or kept by HOLD
	float keyPitch[kKeys] = {};
	uint64_t keyTime[kKeys] = {};   // order in which the keys went down
	int downCount = 0, heldCount = 0;
	bool panelBusy = false;         // a key of the panel is down or kept
	int quiet = 0;                  // samples since a voice last sounded
	bool holdHigh = false, clockHigh = false, padHigh = false, portaHigh = false;

	// --- Notes ------------------------------------------------------------------
	// A note is a key, or a "shot": a note that the arpeggio plays by itself.
	// Its number is the key, or kKeys plus the shot.
	struct Shot {
		bool used = false;
		float pitch = 0.f;
		int64_t offAt = 0;
	};
	Shot shots[kShots];
	bool sounding[kNotes] = {};     // the note asks for a voice
	uint64_t noteTime[kNotes] = {};
	int owner[kVoices];             // the note a voice plays, -1 none
	uint64_t voiceTime[kVoices];    // when it was last given a note
	uint64_t stamp = kVoices + 1;
	int64_t now = 0;                // samples of Rack
	int lastAssign = -1;
	bool lastArpRun = false;

	// --- Arpeggio ---------------------------------------------------------------
	int arpKeys[kKeys];
	int arpHeld = 0;
	int arpPos = -1;
	double arpPhase = 0.0;
	float period = 12000.f;         // of a step, samples of Rack
	int64_t lastClock = -1;
	Noise arpDice{0x77A1D00Du};

	// --- LFO delay, pad, tuning ------------------------------------------------------
	float delayClock = 1e9f;        // seconds since the first key
	float padLevel = 0.f;
	LagCoef padRise, padFall;
	Noise tuneDice{0x0C0FFEE5u};
	int driftCount = 0;
	bool lastTune = false;

	// --- What follows from the panel alone, worked out again only when a
	// control has moved.
	Patch seenPatch;
	Controls seenControls;
	bool seen = false;
	float lfoRate = 1.f, lfoDelay = 0.f, arpRate = 1.f, padRiseTau = 0.f, glide = 0.f;
	float cutoffBase = 0.f, levelBase = 1.f, master = 0.f;

	Engine() {
		for (int i = 0; i < kVoices; i++) {
			owner[i] = -1;
			voiceTime[i] = i;
			voices[i].board = i / 4;
		}
		buildVoices();
		setSampleRate(48000.f);
	}

	/** The differences between the eight voices: the same on every start, as
	those of one instrument are. */
	void buildVoices() {
		Noise dice(0x3C6EF372u);
		for (Voice& v : voices) {
			for (int o = 0; o < 2; o++) {
				v.tol.tune[o] = 0.35f * dice.next();
				v.tol.scale[o] = 0.6f * dice.next();
				v.drift[o] = 0.f;
			}
			v.tol.cutoff = 0.04f * dice.next();
			v.tol.envTime = 0.07f * dice.next();
			v.tol.level = 0.05f * dice.next();
			v.tol.pulse = 0.004f * dice.next();
		}
	}

	/** TUNE: the computer measures the sixteen VCOs again [Service p.39].
	What it leaves is again within half a step of its converter, and what had
	drifted since is taken up. */
	void tune() {
		for (Voice& v : voices)
			for (int o = 0; o < 2; o++) {
				v.tol.tune[o] = 0.35f * tuneDice.next();
				v.drift[o] = 0.f;
			}
	}

	void setSampleRate(float sr) {
		hostRate = clampf(std::isfinite(sr) ? sr : 48000.f, 8000.f, 768000.f);
		shared.over = hostRate < kOversampleBelow ? 2 : 1;
		shared.rate = hostRate * shared.over;
		shared.dt = 1.f / shared.rate;
		shared.hostDt = 1.f / hostRate;
		// The coupling capacitors: 0.47 uF and 100 k on the resonance (3.4 Hz),
		// 1 uF and 100 k on the output (1.6 Hz); one corner for all, 3 Hz.
		shared.dcK = 1.f - std::exp(-2.f * kPi * 3.f * shared.dt);
		seen = false;
		reset();
	}

	/** The part of the sound that only the panel decides. */
	void derive(const Patch& p, const Controls& c) {
		Shared& s = shared;
		s.wave1 = p.wave1;
		s.wave2 = p.wave2;
		s.sync = p.sync;
		s.low2 = p.low2;
		s.mod1 = p.freqMod != MOD_VCO2 ? 1.f : 0.f;
		s.mod2 = p.freqMod != MOD_VCO1 ? 1.f : 0.f;
		s.vcoEnv = throughPnp(p.vcoEnv) * kVcoEnvOctaves;
		s.xmod = kXmodOctavesAt5 / softTanh(kXmodDrive * kWaveVolts) * throughPnp(p.crossMod) / throughPnp(0.5f);
		s.pwmMode = p.pwmMode;
		s.pwm = throughPnp(p.pwm);
		// SOURCE MIX: one level goes up as the other goes down, "the same
		// volume changes" each way and "an equal amount" at 12 o'clock
		// [Service p.37]; the curve between is not written: straight (est.).
		s.mix2 = clampf(p.sourceMix, 0.f, 1.f);
		s.mix1 = 1.f - s.mix2;
		s.hpfG = std::tan(kPi * std::min(hpfHz(p.hpf) * s.dt, 0.45f));
		s.keyFollow = kKeyFollowMax * throughPnp(p.keyFollow);
		s.vcfEnv = kVcfEnvOctaves * throughPnp(p.vcfEnv);
		s.vcfEnv2 = p.vcfEnv2;
		s.resonance = kResMax * throughPnp(p.resonance);
		s.slope24 = p.slope24;
		for (int i = 0; i < 2; i++) {
			s.tauA[i] = attackSeconds(p.a[i]) * kAttackTauPerSecond;
			s.tauD[i] = decaySeconds(p.d[i]) * kDecayTauPerSecond;
			s.tauR[i] = decaySeconds(p.r[i]) * kDecayTauPerSecond;
			s.sustain[i] = clampf(p.s[i], 0.f, 1.f);
			s.keyFollowEnv[i] = p.envKeyFollow[i];
		}
		s.invert1 = p.invert1;
		s.spread = clampf(c.voiceSpread, 0.f, 4.f);
		s.phaseReset = c.phaseReset;
		lfoRate = lfoHz(p.lfoRate);
		lfoDelay = lfoDelaySeconds(p.lfoDelay);
		arpRate = arpHz(c.arpRate);
		padRiseTau = riseTau(c.riseTime);
		glide = c.portaMode != PORTA_OFF ? glideTau(c.portamento) : 0.f;
		cutoffBase = kCutoffOctaves * clampf(p.cutoff, 0.f, 1.f);
		// VCA: "Loudness increases as the slider control is raised, with
		// silence when the control is lowered to 0" [Manual p.20].
		levelBase = clampf(p.vcaLevel, 0.f, 1.f) * (1.f / kLevelNominal);
		master = clampf(c.masterTune, -1.f, 1.f) * kMasterTuneCents * (1.f / 1200.f);
	}

	/** Back to silence, nothing held. */
	void reset() {
		for (Voice& v : voices)
			v.reset();
		for (int i = 0; i < kKeys; i++)
			down[i] = held[i] = false;
		downCount = heldCount = 0;
		panelBusy = false;
		quiet = 0;
		allOff();
		lfo.reset();
		for (Noise& n : noiseGen)
			n.reset();
		decimUpper.reset();
		decimLower.reset();
		arpPhase = 0.0;
		arpHeld = 0;
		lastClock = -1;
		holdHigh = clockHigh = padHigh = portaHigh = false;
		delayClock = 1e9f;
		padLevel = 0.f;
	}

	/** Every note ends; the keys that are down stay down. */
	void allOff() {
		for (int v = 0; v < kVoices; v++) {
			voices[v].noteOff();
			owner[v] = -1;
		}
		for (bool& s : sounding)
			s = false;
		for (Shot& s : shots)
			s.used = false;
		arpPos = -1;
	}

	int soundingVoices() const {
		int n = 0;
		for (const Voice& v : voices)
			n += v.active ? 1 : 0;
		return n;
	}

	// --- Notes to voices ----------------------------------------------------------

	float pitchOf(int note) const {
		return note < kKeys ? keyPitch[note] : shots[note - kKeys].pitch;
	}

	void give(int v, int note, bool trigger, const Controls& c) {
		owner[v] = note;
		voices[v].target = pitchOf(note);
		voices[v].noteOn(trigger, c.phaseReset);
		if (trigger && c.phaseReset) {
			// With PHASE RESET the LFO, its delay and the noise start over
			// with the note, so that two notes are the same down to the
			// modulation.
			lfo.reset();
			delayClock = 0.f;
			for (Noise& n : noiseGen)
				n.reset();
		}
	}

	/** SOLO: "using only one voice ... The Solo Mode uses Low Note priority"
	[Manual p.12]. A key that takes the pitch by being pressed starts the
	envelopes again; when it is let go the pitch goes back to the lowest key
	still held without a new attack (est.: the manual says neither). */
	void solo(int pressed, const Controls& c) {
		int low = -1;
		for (int n = 0; n < kNotes; n++)
			if (sounding[n] && (low < 0 || pitchOf(n) < pitchOf(low)))
				low = n;
		Voice& v = voices[0];
		if (low < 0) {
			if (v.gate)
				v.noteOff();
			return;
		}
		if (owner[0] != low || !v.gate) {
			voiceTime[0] = stamp++;
			give(0, low, low == pressed || !v.gate, c);
		}
	}

	/** UNISON: "All 8 synthesizers will be assigned to any one key pressed,
	dividing to four each for two keys, and so on until eight notes are played
	with one synthesizer each" [Manual p.12]. First-note priority: the eight
	oldest keys. Which voice goes to which key is not written: in turn
	(est.). */
	void unison(int pressed, const Controls& c) {
		int list[kVoices];
		int n = 0;
		for (int i = 0; i < kNotes; i++) {
			if (!sounding[i])
				continue;
			int at = n < kVoices ? n++ : kVoices;
			while (at > 0 && noteTime[list[at - 1]] > noteTime[i]) {
				if (at < kVoices)
					list[at] = list[at - 1];
				at--;
			}
			if (at < kVoices)
				list[at] = i;
		}
		for (int i = 0; i < kVoices; i++) {
			Voice& v = voices[i];
			if (n == 0) {
				if (v.gate)
					v.noteOff();
				continue;
			}
			int note = list[i % n];
			if (owner[i] != note || !v.gate) {
				voiceTime[i] = stamp++;
				give(i, note, note == pressed || !v.gate, c);
			}
		}
	}

	/** POLY 1 and POLY 2: "each key pressed is assigned one voice ... When
	eight notes are played and held, no new notes can be sounded until one of
	the original eight is released. When eight notes have been played and
	released (even if their Release time is incomplete), new notes will take
	over the voices of the previous notes in the order originally played"
	[Manual p.12]. A key struck again takes its own voice back (est.: in the
	test mode the service notes describe POLY 1 as handing the same key to
	the modules "from A to H one by one", as something the normal mode does
	not do [Service p.24]). With HOLD on and every voice taken, "voices will
	be taken in the order that they were originally used so long as their
	keys are not physically held" [Manual p.13]. */
	void polyOn(int note, const Controls& c, bool keep) {
		// POLY 2: "only the last note or notes played together receive their
		// natural Release length".
		if (c.assign == POLY2)
			for (Voice& v : voices)
				v.damp();
		int best = -1;
		for (int v = 0; v < kVoices; v++)
			if (owner[v] == note)
				best = v;
		if (best < 0) {
			for (int v = 0; v < kVoices; v++)
				if (!voices[v].gate && (best < 0 || voiceTime[v] < voiceTime[best]))
					best = v;
		}
		if (best < 0 && keep) {
			for (int v = 0; v < kVoices; v++) {
				bool physical = owner[v] >= 0 && owner[v] < kKeys && down[owner[v]];
				if (!physical && (best < 0 || voiceTime[v] < voiceTime[best]))
					best = v;
			}
			if (best >= 0 && owner[best] >= 0 && owner[best] < kKeys) {
				if (held[owner[best]])
					heldCount--;
				held[owner[best]] = false;
				sounding[owner[best]] = false;
			}
		}
		if (best < 0)
			return;
		voiceTime[best] = stamp++;
		give(best, note, true, c);
	}

	void startNote(int note, const Controls& c, bool keep) {
		sounding[note] = true;
		noteTime[note] = stamp++;
		if (c.assign == SOLO)
			solo(note, c);
		else if (c.assign == UNISON)
			unison(note, c);
		else
			polyOn(note, c, keep);
	}

	void stopNote(int note, const Controls& c) {
		if (!sounding[note])
			return;
		sounding[note] = false;
		if (c.assign == SOLO) {
			solo(-1, c);
		}
		else if (c.assign == UNISON) {
			unison(-1, c);
		}
		else {
			for (int v = 0; v < kVoices; v++)
				if (owner[v] == note && voices[v].gate)
					voices[v].noteOff();
		}
	}

	// --- Arpeggio ---------------------------------------------------------------------

	/** One step [Manual p.12-13]: "The Jupiter-8 will sequence any notes
	played on the keyboard, in the order that they are played ... any
	sequence of eight notes in length". UP: the pattern, then again one
	octave higher at each repeat over RANGE octaves, then from the bottom.
	DOWN "follows the same procedure in a downward direction": the same
	sequence read backwards (est.). U&D: up, then down, the two ends played
	once (est.). RANDOM: "notes at random from among those played ... over
	the distance selected by the Range selectors". */
	void arpStep(const Controls& c) {
		int count = 0;
		for (int i = 0; i < kKeys; i++) {
			if (!held[i])
				continue;
			int at = count < kVoices ? count++ : kVoices;
			while (at > 0 && keyTime[arpKeys[at - 1]] > keyTime[i]) {
				if (at < kVoices)
					arpKeys[at] = arpKeys[at - 1];
				at--;
			}
			if (at < kVoices)
				arpKeys[at] = i;
		}
		if (count == 0)
			return;
		int range = std::min(4, std::max(1, c.arpRange));
		int total = count * range;
		int index = 0;
		switch (c.arpMode) {
			case ARP_UP:
				arpPos = arpPos < 0 ? 0 : (arpPos + 1) % total;
				index = arpPos;
				break;
			case ARP_DOWN:
				arpPos = arpPos < 0 ? 0 : (arpPos + 1) % total;
				index = total - 1 - arpPos;
				break;
			case ARP_UP_DOWN: {
				int cycle = total > 1 ? 2 * total - 2 : 1;
				arpPos = arpPos < 0 ? 0 : (arpPos + 1) % cycle;
				index = arpPos < total ? arpPos : cycle - arpPos;
				break;
			}
			default:
				arpPos = 0;
				index = (int) ((arpDice.next() * 0.5f + 0.5f) * total) % total;
				break;
		}
		index = std::min(total - 1, std::max(0, index));
		for (int j = 0; j < kShots; j++) {
			Shot& s = shots[j];
			if (s.used)
				continue;
			s.used = true;
			s.pitch = keyPitch[arpKeys[index % count]] + (float) (index / count);
			s.offAt = now + std::max((int64_t) 1, (int64_t) (kArpGate * period));
			startNote(kKeys + j, c, false);
			return;
		}
	}

	void keyUp(int key, bool arpRun, const Controls& c) {
		if (held[key])
			heldCount--;
		held[key] = false;
		if (!arpRun)
			stopNote(key, c);
	}

	// --- One sample of Rack ------------------------------------------------------------

	void process(const Patch& p, const Controls& c, const Inputs& in, Outputs& out) {
		now++;
		bool arpRun = c.arpMode != ARP_OFF;
		// Changing the way the keys are played ends the notes (est.).
		if (c.assign != lastAssign || arpRun != lastArpRun) {
			allOff();
			if (!arpRun)
				for (int i = 0; i < kKeys; i++)
					if (held[i])
						startNote(i, c, false);
			lastAssign = c.assign;
			lastArpRun = arpRun;
		}
		if (c.tune && !lastTune)
			tune();
		lastTune = c.tune;
		if (!seen || std::memcmp(&p, &seenPatch, sizeof(Patch)) != 0 || std::memcmp(&c, &seenControls, sizeof(Controls)) != 0) {
			derive(p, c);
			std::memcpy(&seenPatch, &p, sizeof(Patch));
			std::memcpy(&seenControls, &c, sizeof(Controls));
			seen = true;
		}

		// --- Clock of the arpeggio ---------------------------------------------------
		bool step = false;
		if (c.arpExternal) {
			// "The rhythm of the Arpeggios can be determined by Triggers
			// injected into the Arpeggio Clock External Control socket"
			// [Manual p.13]: one note per pulse.
			float clock = sane(in.clock);
			bool high = clockHigh ? clock > 0.1f : clock >= 1.f;
			if (high && !clockHigh) {
				step = true;
				if (lastClock >= 0)
					period = clampf((float) (now - lastClock), 1.f, 10.f * hostRate);
				lastClock = now;
			}
			clockHigh = high;
		}
		else {
			clockHigh = false;
			lastClock = -1;
			period = hostRate / arpRate;
			arpPhase += (double) arpRate / hostRate;
			if (arpPhase >= 1.0) {
				arpPhase -= std::floor(arpPhase);
				step = true;
			}
		}

		// --- Keys --------------------------------------------------------------------
		{
			float h = sane(in.hold);
			holdHigh = holdHigh ? h > 0.1f : h >= 1.f;
		}
		bool keep = c.hold || holdHigh;
		// The keyboard of the panel is only looked at while it is played.
		bool panel = in.keys != 0 || panelBusy;
		int keyCount = panel ? kKeys : kCables;
		for (int i = 0; i < keyCount; i++) {
			bool d = false;
			float pitch = 0.f;
			if (i < kCables) {
				if (i < in.channels) {
					// Schmitt trigger, 0.1 V / 1 V.
					float g = sane(in.gate[i]);
					d = down[i] ? g > 0.1f : g >= 1.f;
					pitch = sane(in.pitch[i]);
				}
			}
			else {
				d = (in.keys >> (i - kCables)) & 1;
				pitch = kLowestKeyVolts + (i - kCables) * (1.f / 12.f);
			}
			if (d)
				keyPitch[i] = pitch;
			if (d && !down[i]) {
				// With HOLD, the first key of a new chord lets the arpeggio
				// kept so far go (est.).
				if (keep && arpRun && downCount == 0)
					for (int j = 0; j < kKeys; j++)
						if (held[j])
							keyUp(j, arpRun, c);
				// The delay of the LFO counts from "the key first depressed"
				// [Service p.29].
				if (heldCount == 0)
					delayClock = 0.f;
				down[i] = true;
				downCount++;
				keyTime[i] = stamp++;
				if (held[i])
					keyUp(i, arpRun, c);
				held[i] = true;
				heldCount++;
				if (!arpRun)
					startNote(i, c, keep);
			}
			else if (!d && down[i]) {
				down[i] = false;
				downCount--;
				if (!keep)
					keyUp(i, arpRun, c);
			}
		}
		if (!keep && heldCount > downCount) {
			for (int i = 0; i < kKeys; i++)
				if (held[i] && !down[i])
					keyUp(i, arpRun, c);
		}
		if (panel) {
			panelBusy = false;
			for (int i = kCables; i < kKeys; i++)
				panelBusy = panelBusy || held[i] || down[i];
		}

		// --- Arpeggio ----------------------------------------------------------------
		out.arpStep = false;
		if (arpRun) {
			// The first key starts the arpeggio at once, from its first note
			// (est.).
			if (heldCount > 0 && arpHeld == 0 && !c.arpExternal) {
				arpPhase = 0.0;
				step = true;
			}
			if (heldCount == 0)
				arpPos = -1;
			arpHeld = heldCount;
			for (int j = 0; j < kShots; j++) {
				if (shots[j].used && now >= shots[j].offAt) {
					stopNote(kKeys + j, c);
					shots[j].used = false;
				}
			}
			if (step && heldCount > 0) {
				arpStep(c);
				out.arpStep = true;
			}
		}
		else {
			arpHeld = 0;
		}

		// --- The LFO, its delay, the pad ---------------------------------------------
		float raw = lfo.process(p.lfoWave, lfoRate, shared.hostDt);
		float delay = lfoDelay;
		float fade = 1.f;
		if (delay > 0.f) {
			delayClock = std::min(delayClock + shared.hostDt, 1e9f);
			fade = clampf((delayClock - kLfoDelayDead * delay) / ((1.f - kLfoDelayDead) * delay), 0.f, 1.f);
		}
		float delayed = raw * fade;
		// The LFO MODULATION pad "allows any LFO shape and rate set in a Patch
		// program to be applied as needed during performance", "introduced
		// gradually after the pad is pressed" [Manual p.14]. On the jack the
		// voltage is also how far it is pressed.
		float pressed = c.pad ? 1.f : 0.f;
		if (in.lfoModOn) {
			float m = sane(in.lfoMod);
			padHigh = padHigh ? m > 0.1f : m >= 1.f;
			if (padHigh)
				pressed = std::max(pressed, clampf(0.1f * m, 0.f, 1.f));
		}
		else {
			padHigh = false;
		}
		if (pressed > padLevel)
			padLevel += (pressed - padLevel) * padRise.get(padRiseTau, shared.hostDt);
		else
			padLevel += (pressed - padLevel) * padFall.get(kPadFallTau, shared.hostDt);
		float perform = raw * padLevel;
		float bend = clampf(c.bender + 0.2f * sane(in.bend), -1.f, 1.f);

		// --- What the voices share ---------------------------------------------------
		Shared& s = shared;
		float padVco = c.padVcoOn ? perform * c.padVco * kPadVcoOctaves : 0.f;
		float bendVco = bend * c.bendVco * kBendVcoOctaves;
		s.pitch1 = (float) (p.range1 - 1) + master + padVco + (c.bendVco1 ? bendVco : 0.f);
		s.pitch2 = (p.range2 - 12) * (1.f / 12.f) + p.fine2 * kFineTuneCents * (1.f / 1200.f) + master + padVco + (c.bendVco2 ? bendVco : 0.f);
		s.vcoLfo = delayed * clampf(p.vcoLfo, 0.f, 1.f) * kVcoLfoOctaves;
		s.lfo = delayed;
		s.cutoff = cutoffBase
			+ delayed * clampf(p.vcfLfo, 0.f, 1.f) * kVcfLfoOctaves
			+ (c.bendVcfOn ? bend * c.bendVcf * kBendVcfOctaves : 0.f)
			+ (c.padVcfOn ? perform * c.padVcf * kPadVcfOctaves : 0.f)
			+ clampf(sane(in.vcf), -12.f, 12.f);
		// VCA: the slider, the LFO in three depths, and the VCA jack of the
		// rear panel, here 0..10 V for nothing to everything.
		float level = levelBase;
		level *= 1.f + kVcaLfoDepth * kVcaLfoShare[std::min(3, std::max(0, p.vcaLfo))] * delayed;
		if (in.vcaOn)
			level *= clampf(0.1f * sane(in.vca), 0.f, 1.f);
		s.level = std::max(0.f, level);
		// Portamento: the switch, and the pedal jack, which "allows ... to
		// remote control the Portamento function between Off and the settings
		// in the Performance Control Section" [Manual p.14]. In the WHOLE mode
		// UPPER ONLY is taken as ON (est.).
		bool pedal = true;
		if (in.portamentoOn) {
			float g = sane(in.portamento);
			portaHigh = portaHigh ? g > 0.1f : g >= 1.f;
			pedal = portaHigh;
		}
		s.glideTau = pedal ? glide : 0.f;

		// The tuning drifts between two presses of TUNE: a slow walk of each
		// VCO, a third of a cent wide over minutes (est.). Held still by PHASE
		// RESET, which wants two notes alike.
		if (++driftCount >= 4096) {
			driftCount = 0;
			for (Voice& v : voices)
				for (int o = 0; o < 2; o++) {
					if (c.phaseReset)
						v.drift[o] = 0.f;
					else
						v.drift[o] += 0.02f * tuneDice.next() - 0.0005f * v.drift[o];
				}
		}

		// The key of a cable can move while it is held, which no key of the
		// machine does: the voice follows without a new attack, and slides if
		// the portamento is on (the tied notes of a Rack sequencer).
		out.gates = 0;
		for (int i = 0; i < kVoices; i++) {
			Voice& v = voices[i];
			if (v.gate && owner[i] >= 0)
				v.target = pitchOf(owner[i]);
			if (v.gate)
				out.gates |= 1 << i;
			v.control(s);
		}

		// --- The voices --------------------------------------------------------------
		// Voices A to D sit on the upper board and E to H on the lower one,
		// each with its own output bus. In the WHOLE mode "the Lower and Upper
		// Outputs ... will present the same signal in equal amounts" and "the
		// Balance control is inoperative" [Manual p.11]. SPREAD, added for
		// Rack, leaves each bus on its own output, as DUAL does; BALANCE then
		// works.
		float upper = 0.f, lower = 0.f;
		out.sounding = soundingVoices();
		// Nothing sounds and the half-band filters have run empty: nothing to
		// compute.
		quiet = out.sounding > 0 ? 0 : std::min(quiet + 1, 1000);
		for (int o = 0; o < s.over && quiet < 80; o++) {
			for (int b = 0; b < 2; b++) {
				// Noise: "dense signal peaks approx. 5 V p-p" at the generator,
				// 10 V at the voice [Service p.29, p.12]; near-gaussian.
				Noise& n = noiseGen[b];
				s.noise[b] = 1.67f * (n.next() + n.next() + n.next());
			}
			float a = 0.f, b = 0.f;
			for (int i = 0; i < 4; i++)
				a += voices[i].process(s);
			for (int i = 4; i < kVoices; i++)
				b += voices[i].process(s);
			if (s.over == 2) {
				decimUpper.push(a);
				decimLower.push(b);
			}
			else {
				upper = a;
				lower = b;
			}
		}
		if (s.over == 2 && quiet < 80) {
			upper = decimUpper.out();
			lower = decimLower.out();
		}

		float volume = clampf(c.volume, 0.f, 1.f);
		float volts = kOutVolts * volume * volume;
		if (c.spreadOut) {
			float balance = clampf(c.balance, 0.f, 1.f);
			upper *= volts * std::min(1.f, 2.f * balance);
			lower *= volts * std::min(1.f, 2.f * (1.f - balance));
			out.upper = outputClip(upper);
			out.lower = outputClip(lower);
			out.mix = outputClip(upper + lower);
		}
		else {
			out.upper = out.lower = out.mix = outputClip((upper + lower) * volts);
		}

		// "Highest Note Output": the pitch and the gate of the highest key
		// [Manual p.6], here in the volts of Rack.
		int top = -1;
		for (int i = 0; i < kKeys && heldCount > 0; i++)
			if (held[i] && (top < 0 || keyPitch[i] > keyPitch[top]))
				top = i;
		if (top >= 0)
			out.cv = keyPitch[top];
		out.gate = top >= 0 ? 10.f : 0.f;
		out.lfo = delayed;
		if (!std::isfinite(out.upper) || !std::isfinite(out.lower)) {
			// Cannot happen with sane inputs; if it does, start again clean.
			reset();
			out.upper = out.lower = out.mix = 0.f;
		}
	}
};

}  // namespace jupiter8
