// The whole instrument, one program slot of it: the two LFOs, the key
// assigner (poly, legato, mono, unison), the arpeggiator and its echo, the
// morph, the sixteen voices and the outputs. Free of <rack.hpp> (see tests/
// and tools/render.cpp). The sources are listed at the top of Voice.hpp.
//
// Not here, though the machine has them: the three other slots and what
// combines them (layers, keyboard split, performances), the percussion kits,
// the program memory, and everything that goes through MIDI (the LFOs
// restarted by MIDI clock, the filter and amplifier envelopes or the morph
// triggered from another channel, aftertouch, the five jobs a control pedal can
// be given: here it doubles the wheel).
#pragma once
#include "Voice.hpp"

namespace lead2 {

// --- Rate of the engine --------------------------------------------------------
// The DSPs of the Nord Lead 2X run at 98.2 kHz [TUS]. The voices are computed
// at twice the rate of Rack when that is under 60 kHz (88.2 or 96 kHz) and at
// the rate of Rack above, so that the oscillators, the FM, the sync and the
// filter work in about the bandwidth they have in the machine.
static constexpr float kOversampleBelow = 60000.f;

// --- LFOs ------------------------------------------------------------------------
// LFO 1: "soft random", square, triangle, sawtooth, "random" [Manual p.48], in
// the order of the lights. The sawtooth jumps up and falls, as drawn on the
// panel [Manual p.47]. LFO 2 is a triangle [Manual p.51].
enum LfoWave { LW_SOFT, LW_SQUARE, LW_TRIANGLE, LW_SAW, LW_RANDOM };
// Rate. No figure in the manual, but one point: LFO 1 gives eighth notes at
// 120 BPM, 4 Hz, with the knob at "approximately 12 o'clock" [Manual p.64].
// The LFOs of [NM p.119-127] go from 62.9 s to 24.4 Hz, which is 127 semitones:
// a semitone a step of the knob. The same law through that point gives 0.1 Hz
// to 152 Hz (est., after [NM]).
static constexpr float kLfoMidHz = 4.f;
/** Frequency of an LFO for a position of its RATE knob. */
inline float lfoHz(float x) {
	return kLfoMidHz * std::exp2((clampf(x, 0.f, 1.f) * 127.f - 64.f) * (1.f / 12.f));
}

/** One LFO for all the voices of the sound, as on the Nord Lead, where "the
LFO is applied to all four voices simultaneously" [SOS95]. It runs on whatever
the keys do (est.). */
struct Lfo {
	// In double precision: at 0.1 Hz a float would be a few per cent off.
	double phase = 0.0;
	Noise dice;
	float from = 0.f, to = 0.f, held = 0.f;

	Lfo() {
		reset();
	}

	/** Back to the start of its cycle, the random waveforms to the same
	sequence. */
	void reset() {
		phase = 0.0;
		dice.state = 0x1EAD2u;
		from = 0.f;
		to = dice.next();
		held = dice.next();
	}

	float process(int wave, float hz, float dt) {
		phase += (double) hz * dt;
		if (phase >= 1.0) {
			phase -= std::floor(phase);
			from = to;
			to = dice.next();
			held = dice.next();
		}
		float p = (float) phase;
		switch (wave) {
			case LW_SOFT: {
				// "Smooth random modulation" [Manual p.48]: from one random
				// level to the next in one cycle, without corners (est.).
				float t = p * p * (3.f - 2.f * p);
				return from + (to - from) * t;
			}
			case LW_SQUARE: return p < 0.5f ? 1.f : -1.f;
			case LW_TRIANGLE: return p < 0.25f ? 4.f * p : (p < 0.75f ? 2.f - 4.f * p : 4.f * p - 4.f);
			case LW_SAW: return 1.f - 2.f * p;
			default: return held;
		}
	}
};

// --- The sound -------------------------------------------------------------------

enum VoiceMode { POLY, LEGATO, MONO };
enum ArpSwitch { ARP_OFF, ARP_ON, ARP_HOLD };
enum ArpMode { ARP_UP, ARP_DOWN, ARP_UP_DOWN, ARP_RANDOM, ARP_ECHO };
enum OutMode { OUT_AUTO, OUT_MONO, OUT_STEREO };

/** One program: the 25 knobs, their morph ranges and the switches. As
constructed it is a blank sound: one sawtooth, the filter open, an organ
envelope, no modulation. */
struct Patch {
	float knob[K_COUNT];
	// Velocity/morph [Manual p.25-28]: how far each knob has moved at full
	// velocity, or with the modulation wheel at the top when the wheel is set
	// to MORPH. In travels of the knob, -1..1 (the patch stores -128..127 for
	// knobs of 0..127 [Manual p.98]).
	float morph[K_COUNT];
	int osc1Wave = SAW, osc2Wave = SAW;
	bool sync = false, ring = false;
	bool osc2Kbd = true;
	int filterType = LP24;
	int kbdTrack = 0;           // off, 1/3, 2/3, full
	bool velocity = false;
	bool distortion = false;
	int lfo1Wave = LW_TRIANGLE, lfo1Dest = L1_OSC12;
	int lfo2Dest = L2_OSC12;
	int arp = ARP_OFF, arpMode = ARP_UP;
	int modEnvDest = ME_NONE;
	int voiceMode = POLY;
	bool unison = false;
	bool autoPortamento = false;
	int octave = 0;             // OCT SHIFT, -2..2
	int wheelDest = W_LFO1;

	Patch() {
		for (int i = 0; i < K_COUNT; i++)
			knob[i] = morph[i] = 0.f;
		knob[K_SEMI] = knob[K_FINE] = knob[K_M_AMOUNT] = 0.5f;
		knob[K_CUTOFF] = knob[K_F_SUSTAIN] = knob[K_A_SUSTAIN] = knob[K_GAIN] = 1.f;
	}
};

// Pitch bend range, the nine settings of the System menu [Manual p.68].
static constexpr float kBendSemitones[9] = {1.f, 2.f, 3.f, 4.f, 7.f, 10.f, 12.f, 24.f, 48.f};
// The pitch stick: "the effect on pitch is logarithmic, that is, the further
// you move the stick away from the centre position, the more drastic the
// effect will be" [Manual p.16]: the square of its travel (est.). A voltage on
// the bend input is taken as it is, like a MIDI pitch bend.
// Unison detune, 1 to 9 in the System menu [Manual p.68, GM]: what each step
// is worth is not documented: 1.5 cents either side (est.).
static constexpr float kUnisonCents = 1.5f;
// Arpeggio range: OFF, 1, 2, 3, 4 octaves, printed around the knob 60 degrees
// apart from its lowest position [Manual p.49]: the mark nearest to the
// pointer (est.). With ECHO, 0 to 8 repeats [Manual p.50], spread over the
// travel (est.).
inline int arpRange(float x) {
	return std::min(4, (int) (clampf(x, 0.f, 1.f) * 5.f + 0.5f));
}
inline int echoRepeats(float x) {
	return (int) (clampf(x, 0.f, 1.f) * 8.f + 0.5f);
}
// An arpeggio note lasts half a step (est.).
static constexpr float kArpGate = 0.5f;

/** What is not part of a program: the controllers and the System menu. */
struct Controls {
	float master = 0.7f;    // MASTER LEVEL
	float bend = 0.f;       // pitch stick, -1..1
	float wheel = 0.f;      // modulation wheel, 0..1
	float tune = 0.f;       // master tune, cents, -99..99 [Manual p.59]
	int bendRange = 1;      // index in kBendSemitones
	int unisonDetune = 4;   // 1..9
	int outMode = OUT_AUTO;
	bool phaseReset = false;  // added for Rack, see Voice::noteOn
};

// Keys: the sixteen channels of a polyphonic cable, then the keyboard of the
// panel, four octaves from C to C [Manual p.69]; its lowest key is the C two
// octaves under middle C when OCT SHIFT is in the middle (est.).
static constexpr int kCables = 16;
static constexpr int kPanelKeys = 49;
static constexpr int kKeys = kCables + kPanelKeys;
static constexpr float kLowestKeyVolts = -2.f;
static constexpr int kShots = 48;

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

struct Inputs {
	// What Rack adds: one key per channel of a polyphonic cable.
	int channels = 0;               // of the GATE cable; 0 when it is not patched
	float pitch[kCables] = {};      // 1 V/oct, 0 V = C4
	float gate[kCables] = {};
	float velocity[kCables] = {};   // 0..10 V
	bool velocityOn = false;        // unpatched: every note at full velocity
	float wheel = 0.f;              // 0..10 V, added to the wheel
	float bend = 0.f;               // +/-5 V, added to the stick
	float clock = 0.f;              // steps the arpeggio, restarts LFO 2
	bool clockOn = false;
	// The keyboard of the panel: bit 0 is its lowest C.
	uint64_t keys = 0;
	float keyVelocity = 1.f;        // of the keys that go down now
	// Rear panel of the machine.
	float sustain = 0.f;            // sustain pedal: held while high
	float pedal = 0.f;              // control pedal, 0..10 V: doubles the wheel
};

struct Outputs {
	float left = 0.f, right = 0.f;  // OUT A and OUT B, volts
	int sounding = 0;               // voices in use
	bool arpStep = false;           // the arpeggio played a note at this sample
};

// Volts for one oscillator at full level with MASTER LEVEL at the top (est.:
// the level of Rack; the machine gives a line level).
static constexpr float kVolts = 5.f;

/** Linear up to 8 V, then a soft knee that ends at 11 V. */
inline float outputClip(float v) {
	if (!std::isfinite(v))
		return 0.f;
	float a = std::fabs(v);
	if (a <= 8.f)
		return v;
	float y = 8.f + 3.f * std::tanh((a - 8.f) / 3.f);
	return v < 0.f ? -y : y;
}

/** Brings the voices back from twice the rate of Rack: a half-band lowpass
(63 taps, Kaiser window, flat to 20 kHz at 96 kHz and 80 dB down from
28 kHz) and one sample out of two. */
struct Halfband {
	static constexpr int kTaps = 63;
	float h[kTaps];
	float buffer[64] = {};
	int pos = 0;

	Halfband() {
		// Modified Bessel function of order 0, for the window.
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
		// Every other tap is zero, except the one in the middle.
		float y = h[kTaps / 2] * buffer[(pos - kTaps / 2) & 63];
		for (int i = 0; i < kTaps; i += 2)
			y += h[i] * buffer[(pos - i) & 63];
		return y;
	}
};

struct Engine {
	float hostRate = 48000.f;
	int over = 2;
	Shared shared;
	Voice voices[kVoices];
	Lfo lfo1, lfo2;
	Halfband decimA, decimB;

	// --- Keys -------------------------------------------------------------------
	bool down[kKeys] = {};          // the key is down
	bool held[kKeys] = {};          // down, or kept by the pedal or by HOLD
	float keyPitch[kKeys] = {};
	float keyVelocity[kKeys] = {};
	uint64_t keyTime[kKeys] = {};   // order in which the keys went down
	int downCount = 0;
	bool panelBusy = false;         // a key of the panel is down or kept
	bool pedal = false, clockHigh = false;

	// --- Notes ------------------------------------------------------------------
	// A note is a key, or a "shot": a note that the arpeggio or the echo plays
	// by itself. Its number is the key, or kKeys plus the shot.
	struct Shot {
		bool used = false, started = false;
		int key = -1, repeat = 0;
		float pitch = 0.f, velocity = 1.f;
		int64_t onAt = 0, offAt = -1;
	};
	Shot shots[kShots];
	bool anyShot = false;
	int owner[kVoices];             // the note a voice plays, -1 none
	uint64_t voiceTime[kVoices] = {};  // when it was given its note, or let go
	int monoNote = -1;
	float lastPitch = 0.f;
	float lastVelocity = 1.f;
	uint64_t stamp = 1;
	int64_t now = 0;                // samples of Rack
	int lastMode = -1;
	bool lastUnison = false, lastArpRun = false, lastEcho = false;

	// --- Arpeggio ---------------------------------------------------------------
	int arpKeys[kKeys];
	int arpHeld = 0;                // keys held at the last sample
	int arpPos = -1, arpDirection = 1;
	double arpPhase = 0.0;
	float period = 12000.f;         // of a step, samples of Rack
	int64_t lastClock = -1;
	Noise arpDice;

	Engine() {
		for (int& o : owner)
			o = -1;
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		hostRate = clampf(std::isfinite(sr) ? sr : 48000.f, 8000.f, 768000.f);
		over = hostRate < kOversampleBelow ? 2 : 1;
		shared.rate = hostRate * over;
		shared.dt = 1.f / shared.rate;
		reset();
	}

	/** Back to silence, nothing held. */
	void reset() {
		for (Voice& v : voices)
			v.reset();
		for (int i = 0; i < kKeys; i++)
			down[i] = held[i] = false;
		downCount = 0;
		panelBusy = false;
		allOff();
		lfo1.reset();
		lfo2.reset();
		decimA.reset();
		decimB.reset();
		arpPhase = 0.0;
		arpHeld = 0;
		lastClock = -1;
		pedal = clockHigh = false;
	}

	/** Every note ends; the keys that are down stay down. */
	void allOff() {
		for (int v = 0; v < kVoices; v++) {
			voices[v].noteOff();
			owner[v] = -1;
		}
		for (Shot& s : shots)
			s.used = false;
		anyShot = false;
		monoNote = -1;
		arpPos = -1;
		arpDirection = 1;
	}

	int sounding() const {
		int n = 0;
		for (const Voice& v : voices)
			n += v.active ? 1 : 0;
		return n;
	}

	// --- Notes to voices ----------------------------------------------------------

	float pitchOf(int note) const {
		return note < kKeys ? keyPitch[note] : shots[note - kKeys].pitch;
	}

	/** The morph of a voice: the velocity of its note, or the wheel when the
	wheel is set to MORPH [Manual p.28]. */
	void setKnobs(Voice& v, const Patch& p, float wheel) const {
		float m = p.wheelDest == W_MORPH ? wheel : v.velocity;
		for (int i = 0; i < K_COUNT; i++)
			v.k[i] = clampf(p.knob[i] + p.morph[i] * m, 0.f, 1.f);
	}

	/** A group of `size` voices for a new note. A key struck again keeps its
	voices; otherwise the group that has been at rest the longest, then the one
	whose key was let go first, then the oldest note (est.: the manual does not
	say how the voices are shared out). */
	int pickGroup(int note, int size) const {
		int groups = kVoices / size;
		int best = -1, bestRank = 4;
		uint64_t bestTime = 0;
		for (int g = 0; g < groups; g++) {
			bool mine = false, active = false, gated = false;
			uint64_t time = 0;
			for (int j = 0; j < size; j++) {
				int v = g * size + j;
				mine = mine || owner[v] == note;
				active = active || voices[v].active;
				gated = gated || voices[v].gate;
				time = std::max(time, voiceTime[v]);
			}
			int rank = mine ? 0 : (!active ? 1 : (!gated ? 2 : 3));
			if (rank < bestRank || (rank == bestRank && time < bestTime)) {
				best = g;
				bestRank = rank;
				bestTime = time;
			}
		}
		return best;
	}

	/** Detuning of voice `j` of a unison group, volts. Two voices per key in
	POLY, four in MONO and LEGATO [Manual p.55]: "slightly detuned but
	otherwise identical versions of the voice" [SOS95]. */
	float unisonDetune(int j, int size, int setting) const {
		if (size < 2)
			return 0.f;
		static const float spread[4] = {-1.f, 1.f, 1.f / 3.f, -1.f / 3.f};
		return spread[j & 3] * kUnisonCents * clampf((float) setting, 1.f, 9.f) * (1.f / 1200.f);
	}

	/** `legato`: another note is being held. */
	void startNote(int note, float velocity, bool legato, const Patch& p, const Controls& c, float wheel) {
		float pitch = pitchOf(note);
		// AUTO: "the pitch only slides if you play legato, that is if you play
		// a new key before lifting the previous" [Manual p.55].
		bool glide = p.knob[K_PORTAMENTO] > 0.f && (!p.autoPortamento || legato);
		bool mono = p.voiceMode != POLY;
		int size = p.unison ? (mono ? 4 : 2) : 1;
		int first = 0;
		// LEGATO: "if you press a key without releasing the previous, the
		// pitch will change, but the envelopes will not start over". MONO:
		// "the envelopes are still retriggered" [Manual p.54].
		bool trigger = true;
		if (mono) {
			trigger = p.voiceMode == MONO || monoNote < 0;
			monoNote = note;
		}
		else {
			first = pickGroup(note, size) * size;
		}
		for (int j = 0; j < size; j++) {
			int i = first + j;
			Voice& v = voices[i];
			owner[i] = note;
			voiceTime[i] = stamp++;
			// The glide starts from the note played before (est.).
			if (glide && !v.active)
				v.pitch = lastPitch;
			v.glide = glide;
			v.target = pitch;
			v.detune = unisonDetune(j, size, c.unisonDetune);
			v.velocity = velocity;
			setKnobs(v, p, wheel);
			v.noteOn(velocity, trigger, c.phaseReset);
		}
		if (trigger && c.phaseReset) {
			// With PHASE RESET the LFOs start over with the note too, so that
			// two notes are the same down to the modulation.
			lfo1.reset();
			lfo2.reset();
		}
		lastPitch = pitch;
		lastVelocity = velocity;
	}

	/** The key pressed last among those still held, other than `note`. */
	int lastHeld(int note) const {
		int best = -1;
		for (int i = 0; i < kKeys; i++)
			if (held[i] && i != note && (best < 0 || keyTime[i] > keyTime[best]))
				best = i;
		return best;
	}

	/** `keysSound`: the keys play the voices themselves (no arpeggio). */
	void stopNote(int note, bool keysSound, const Patch& p, const Controls& c, float wheel) {
		if (p.voiceMode != POLY) {
			if (note != monoNote)
				return;
			// "If you press a key, hold it, press a new key and then release
			// that, the first note is also retriggered" [Manual p.54].
			int back = keysSound && note < kKeys ? lastHeld(note) : -1;
			if (back >= 0) {
				startNote(back, keyVelocity[back], true, p, c, wheel);
				return;
			}
			monoNote = -1;
		}
		for (int i = 0; i < kVoices; i++) {
			if (owner[i] != note)
				continue;
			if (voices[i].gate) {
				voices[i].noteOff();
				voiceTime[i] = stamp++;
			}
			// A shot is over for good: its number will serve another note.
			if (note >= kKeys)
				owner[i] = -1;
		}
	}

	// --- Shots: arpeggio and echo ---------------------------------------------------

	Shot* newShot() {
		for (Shot& s : shots)
			if (!s.used) {
				s = Shot();
				s.used = true;
				anyShot = true;
				return &s;
			}
		return nullptr;
	}

	/** "The same note is triggered (played) again the set number of times,
	with gradually decreasing velocity" [Manual p.50]: the repeats copy the
	key, each one RATE period later, and their velocity goes down in equal
	steps (est.). */
	void scheduleEcho(int key, int repeats) {
		for (int r = 1; r <= repeats; r++) {
			Shot* s = newShot();
			if (!s)
				return;
			s->key = key;
			s->repeat = r;
			s->pitch = keyPitch[key];
			s->velocity = keyVelocity[key] * (1.f - (float) r / (repeats + 1));
			s->onAt = now + (int64_t) (r * period);
		}
	}

	void endEcho(int key) {
		for (Shot& s : shots)
			if (s.used && s.key == key && s.offAt < 0)
				s.offAt = now + (int64_t) (s.repeat * period);
	}

	/** One step of the arpeggio [Manual p.49]: the keys held, from the bottom
	to the top over `range` octaves, or the other way, or both, or "in random
	order and in random octaves". */
	void arpStep(const Patch& p, int range) {
		int count = 0;
		for (int i = 0; i < kKeys; i++)
			if (held[i])
				arpKeys[count++] = i;
		if (count == 0)
			return;
		std::sort(arpKeys, arpKeys + count, [&](int a, int b) { return keyPitch[a] < keyPitch[b]; });
		int total = count * range;
		switch (p.arpMode) {
			case ARP_UP:
				arpPos = arpPos < 0 ? 0 : (arpPos + 1) % total;
				break;
			case ARP_DOWN:
				arpPos = arpPos <= 0 ? total - 1 : std::min(arpPos, total) - 1;
				break;
			case ARP_UP_DOWN:
				// The notes at the two ends are played once (est.).
				if (arpPos < 0) {
					arpPos = 0;
					arpDirection = 1;
				}
				else if (total > 1) {
					if (arpPos >= total - 1)
						arpDirection = -1;
					else if (arpPos <= 0)
						arpDirection = 1;
					arpPos += arpDirection;
				}
				break;
			default:
				arpPos = (int) ((arpDice.next() * 0.5f + 0.5f) * total) % total;
				break;
		}
		arpPos = std::max(0, std::min(arpPos, total - 1));
		int key = arpKeys[arpPos % count];
		Shot* s = newShot();
		if (!s)
			return;
		s->key = key;
		s->pitch = keyPitch[key] + (float) (arpPos / count);
		s->velocity = keyVelocity[key];
		s->onAt = now;
		s->offAt = now + std::max((int64_t) 1, (int64_t) (kArpGate * period));
	}

	// --- One sample of Rack ------------------------------------------------------------

	void process(const Patch& p, const Controls& c, const Inputs& in, Outputs& out) {
		now++;
		// The control pedal "will have the same function as the Modulation
		// wheel", the first of its settings [Manual p.18].
		float wheel = clampf(c.wheel + 0.1f * sane(in.wheel) + 0.1f * sane(in.pedal), 0.f, 1.f);
		// Velocity/morph of what the voices share (the LFOs): the last note
		// played [SOS95], or the wheel.
		float morph = p.wheelDest == W_MORPH ? wheel : lastVelocity;
		auto knob = [&](int i) { return clampf(p.knob[i] + p.morph[i] * morph, 0.f, 1.f); };

		int range = arpRange(knob(K_L2_AMOUNT));
		bool echo = p.arp != ARP_OFF && p.arpMode == ARP_ECHO;
		bool arpRun = p.arp != ARP_OFF && !echo && range > 0;
		bool hold = p.arp == ARP_HOLD;
		// Changing the way the keys are played ends the notes (est.).
		if (p.voiceMode != lastMode || p.unison != lastUnison || arpRun != lastArpRun || echo != lastEcho) {
			allOff();
			lastMode = p.voiceMode;
			lastUnison = p.unison;
			lastArpRun = arpRun;
			lastEcho = echo;
		}

		// --- Clock of the arpeggio ---------------------------------------------------
		float hz2 = lfoHz(knob(K_L2_RATE));
		bool step = false, restart = false;
		if (in.clockOn) {
			// Added for Rack: each pulse is one step, the RATE knob waits. (On
			// the machine a MIDI clock restarts the arpeggio and LFO 2 at a
			// chosen note value [Manual p.63-64].)
			float clock = sane(in.clock);
			bool high = clockHigh ? clock > 0.1f : clock >= 1.f;
			if (high && !clockHigh) {
				step = restart = true;
				if (lastClock >= 0)
					period = clampf((float) (now - lastClock), 1.f, 10.f * hostRate);
				lastClock = now;
			}
			clockHigh = high;
		}
		else {
			clockHigh = false;
			lastClock = -1;
			period = hostRate / hz2;
			arpPhase += (double) hz2 / hostRate;
			if (arpPhase >= 1.0) {
				arpPhase -= std::floor(arpPhase);
				step = true;
			}
		}

		// --- Keys --------------------------------------------------------------------
		{
			float s = sane(in.sustain);
			pedal = pedal ? s > 0.1f : s >= 1.f;
		}
		bool keep = pedal || hold;
		// The keyboard of the panel is only looked at while it is played.
		bool panel = in.keys != 0 || panelBusy;
		int keyCount = panel ? kKeys : kCables;
		for (int i = 0; i < keyCount; i++) {
			bool d = false;
			float pitch = 0.f, velocity = 1.f;
			if (i < kCables) {
				if (i < in.channels) {
					// Schmitt trigger, 0.1 V / 1 V.
					float g = sane(in.gate[i]);
					d = down[i] ? g > 0.1f : g >= 1.f;
					pitch = sane(in.pitch[i]);
					if (in.velocityOn)
						velocity = clampf(0.1f * sane(in.velocity[i]), 0.f, 1.f);
				}
			}
			else {
				int key = i - kCables;
				d = (in.keys >> key) & 1;
				pitch = kLowestKeyVolts + key * (1.f / 12.f);
				velocity = clampf(in.keyVelocity, 0.f, 1.f);
			}
			if (d)
				keyPitch[i] = pitch;
			if (d && !down[i]) {
				// With HOLD, a new chord takes the place of the one that was
				// kept (est.).
				if (hold && downCount == 0) {
					for (int j = 0; j < kKeys; j++)
						if (held[j] && !down[j])
							keyUp(j, arpRun, echo, p, c, wheel);
				}
				down[i] = true;
				downCount++;
				keyVelocity[i] = velocity;
				keyTime[i] = stamp++;
				if (held[i])
					keyUp(i, arpRun, echo, p, c, wheel);
				held[i] = true;
				if (!arpRun) {
					startNote(i, velocity, lastHeld(i) >= 0, p, c, wheel);
					if (echo)
						scheduleEcho(i, echoRepeats(knob(K_L2_AMOUNT)));
				}
			}
			else if (!d && down[i]) {
				down[i] = false;
				downCount--;
				if (!keep)
					keyUp(i, arpRun, echo, p, c, wheel);
			}
		}
		if (!keep) {
			for (int i = 0; i < keyCount; i++)
				if (held[i] && !down[i])
					keyUp(i, arpRun, echo, p, c, wheel);
		}
		if (panel) {
			panelBusy = false;
			for (int i = kCables; i < kKeys; i++)
				panelBusy = panelBusy || held[i] || down[i];
		}

		// --- Arpeggio ----------------------------------------------------------------
		out.arpStep = false;
		if (arpRun) {
			int count = 0;
			for (int i = 0; i < kKeys; i++)
				count += held[i] ? 1 : 0;
			// The first key starts the arpeggio at once, from its first note
			// (est.).
			if (count > 0 && arpHeld == 0 && !in.clockOn) {
				arpPhase = 0.0;
				step = true;
			}
			if (count == 0) {
				arpPos = -1;
				arpDirection = 1;
			}
			arpHeld = count;
			if (step && count > 0) {
				arpStep(p, range);
				out.arpStep = true;
			}
		}
		else {
			arpHeld = 0;
		}
		if (anyShot) {
			anyShot = false;
			for (int j = 0; j < kShots; j++) {
				Shot& s = shots[j];
				if (!s.used)
					continue;
				if (!s.started && now >= s.onAt) {
					s.started = true;
					startNote(kKeys + j, s.velocity, false, p, c, wheel);
				}
				if (s.started && s.offAt >= 0 && now >= s.offAt) {
					stopNote(kKeys + j, false, p, c, wheel);
					s.used = false;
				}
				anyShot = anyShot || s.used;
			}
		}

		// --- What the voices share ---------------------------------------------------
		shared.osc1Wave = p.osc1Wave;
		shared.osc2Wave = p.osc2Wave;
		shared.sync = p.sync;
		shared.ring = p.ring;
		shared.osc2Kbd = p.osc2Kbd;
		shared.filterType = p.filterType;
		shared.kbdTrack = std::min(3, std::max(0, p.kbdTrack)) * (1.f / 3.f);
		shared.velocity = p.velocity;
		shared.distortion = p.distortion;
		shared.lfo1Dest = p.lfo1Dest;
		// "When the indicator over the button is lit or blinks, LFO 2 works as
		// an arpeggiator" [Manual p.49], and modulates nothing.
		shared.lfo2Dest = p.arp == ARP_OFF ? p.lfo2Dest : (int) L2_NONE;
		shared.modEnvDest = p.modEnvDest;
		shared.wheelDest = p.wheelDest;
		shared.wheel = wheel;
		shared.lfo1Amount = clampf(knob(K_L1_AMOUNT) + (p.wheelDest == W_LFO1 ? kWheelLfoAmount * wheel : 0.f), 0.f, 1.f);
		shared.lfo2Amount = knob(K_L2_AMOUNT);
		shared.octave = (float) std::min(2, std::max(-2, p.octave));
		float stick = clampf(c.bend, -1.f, 1.f);
		float bend = clampf(stick * std::fabs(stick) + 0.2f * sane(in.bend), -1.f, 1.f);
		shared.bend = (bend * kBendSemitones[std::min(8, std::max(0, c.bendRange))] + 0.01f * clampf(c.tune, -99.f, 99.f)) * (1.f / 12.f);
		shared.phaseReset = c.phaseReset;
		float hz1 = lfoHz(knob(K_L1_RATE));
		if (restart && p.arp == ARP_OFF)
			lfo2.reset();

		// The key of a cable can move while it is held, which no key of the
		// machine does: taken as a new note played legato, it slides if the
		// portamento is up (added for the tied notes of a Rack sequencer).
		for (int i = 0; i < kVoices; i++) {
			Voice& v = voices[i];
			if (!v.active)
				continue;
			if (owner[i] >= 0 && v.gate) {
				float pitch = pitchOf(owner[i]);
				if (pitch != v.target) {
					v.glide = p.knob[K_PORTAMENTO] > 0.f;
					v.target = pitch;
				}
			}
			setKnobs(v, p, wheel);
		}

		// --- The voices --------------------------------------------------------------
		// Mono: "a Program appears with equal level at two outputs". Stereo:
		// "the voices appear alternating between the two outputs". The first
		// Out Mode is mono, "except if Unison is activated in which case the
		// instrument automatically switches to stereo" [Manual p.59-60].
		bool stereo = c.outMode == OUT_STEREO || (c.outMode == OUT_AUTO && p.unison);
		float left = 0.f, right = 0.f;
		for (int o = 0; o < over; o++) {
			shared.lfo1 = lfo1.process(p.lfo1Wave, hz1, shared.dt);
			shared.lfo2 = lfo2.process(LW_TRIANGLE, hz2, shared.dt);
			float a = 0.f, b = 0.f;
			for (int i = 0; i < kVoices; i++) {
				Voice& v = voices[i];
				if (!v.active)
					continue;
				float y = v.process(shared);
				if (stereo && (i & 1))
					b += y;
				else
					a += y;
			}
			if (!stereo)
				b = a;
			if (over == 2) {
				decimA.push(a);
				decimB.push(b);
			}
			else {
				left = a;
				right = b;
			}
		}
		if (over == 2) {
			left = decimA.out();
			right = decimB.out();
		}

		// MASTER LEVEL: the square of the knob (est.).
		float master = clampf(c.master, 0.f, 1.f);
		float volts = kVolts * master * master;
		out.left = outputClip(left * volts);
		out.right = outputClip(right * volts);
		out.sounding = sounding();
		if (!std::isfinite(out.left) || !std::isfinite(out.right)) {
			// Cannot happen with sane inputs; if it does, start again clean.
			reset();
			out.left = out.right = 0.f;
		}
	}

	void keyUp(int key, bool arpRun, bool echo, const Patch& p, const Controls& c, float wheel) {
		held[key] = false;
		if (arpRun)
			return;
		stopNote(key, true, p, c, wheel);
		if (echo)
			endEcho(key);
	}
};

}  // namespace lead2
