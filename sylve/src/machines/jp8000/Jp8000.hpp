// JP 8000: the instrument. Eight voices, the keys of a polyphonic cable shared
// out among them, mono and legato, the arpeggiator, the two LFOs, the effects
// and the outputs. Free of <rack.hpp> so it can be rendered and tested with
// the host compiler.
//
// In scope: one patch, as the machine plays it in the SINGLE key mode. Not
// here: the second part and the DUAL and SPLIT key modes, the RPS patterns and
// the beat patterns of the arpeggiator beyond the six plain note values,
// motion control, the individual trigger, the synchronisation of the LFO, of
// the chorus and of the delay to the tempo.
#pragma once
#include "Effects.hpp"
#include "Voice.hpp"

namespace jp8000 {

/** What comes in on the cables. */
struct Inputs {
	int channels = 0;            // of the gate cable, 0..16
	float pitch[kKeys] = {};     // 1 V/oct, 0 V = C4
	float gate[kKeys] = {};      // a key is down above 1 V
	float velocity[kKeys] = {};  // 0..10 V
	bool velocityOn = false;     // nothing plugged in: every note at the standard velocity
	float bend = 0.f;            // the pitch bend lever, -5..+5 V
	float mod = 0.f;             // the modulation lever, 0..10 V
	bool clockOn = false;        // a cable in CLOCK: it steps the arpeggiator
	float clock = 0.f;
};

struct Outputs {
	float left = 0.f, right = 0.f;  // volts
	int voices = 0;                 // sounding
};

/** The arpeggiator [Manual p.75-76]: "The keys you press will sound in order
of pitch beginning with the lowest" (UP), "beginning with the highest" (DOWN),
"going from lowest to highest, and then back down to lowest" (UP&DOWN), "in
random order" (RND), over RANGE octaves. With ARP HOLD "the arpeggio ... will
continue playing even if you take your fingers off the keys. If you play a
different chord or key while the arpeggio ... is being held, the arpeggio ...
will change". */
struct Arp {
	bool down[kKeys] = {};     // keys under the fingers
	bool member[kKeys] = {};   // keys of the chord being played
	float pitch[kKeys] = {};
	float velocity[kKeys] = {};
	int position = -1;         // in the run of notes
	int direction = 1;
	bool sounding = false;     // its note is on
	float gateLeft = 0.f;      // seconds until that note ends
	float clockTime = 0.f;     // seconds until the next step of the internal clock
	float sinceClock = -1.f;   // seconds since the last external clock; negative before the first one
	float period = 0.125f;     // seconds between the last two external clocks
	bool clockHigh = false;
	bool fresh = false;        // a chord was just played with the arpeggio at rest
	Noise random;

	void reset() {
		for (int c = 0; c < kKeys; c++)
			down[c] = member[c] = false;
		position = -1;
		direction = 1;
		sounding = fresh = false;
		gateLeft = clockTime = 0.f;
		random.seed(0x7A3C91E5u);
	}

	int fingers() const {
		int n = 0;
		for (int c = 0; c < kKeys; c++)
			n += down[c] ? 1 : 0;
		return n;
	}

	int members() const {
		int n = 0;
		for (int c = 0; c < kKeys; c++)
			n += member[c] ? 1 : 0;
		return n;
	}

	void keyDown(int c, float volts, float vel) {
		// A key played after all the others were let go starts a new chord.
		if (fingers() == 0) {
			bool was = members() > 0;
			for (int i = 0; i < kKeys; i++)
				member[i] = false;
			if (!was) {
				// The arpeggiator was at rest: the first note comes at once.
				position = -1;
				direction = 1;
				clockTime = 0.f;
				fresh = true;
			}
		}
		down[c] = member[c] = true;
		pitch[c] = volts;
		velocity[c] = vel;
	}

	void keyUp(int c, bool hold) {
		down[c] = false;
		if (!hold)
			member[c] = false;
	}

	/** ARP HOLD was switched off: only the keys under the fingers remain. */
	void release() {
		for (int c = 0; c < kKeys; c++)
			member[c] = down[c];
	}

	/** The next note of the run, or false when there is no chord. */
	bool next(int mode, int range, float& volts, float& vel) {
		int order[kKeys], n = 0;
		for (int c = 0; c < kKeys; c++) {
			if (!member[c])
				continue;
			int i = n++;
			while (i > 0 && pitch[order[i - 1]] > pitch[c]) {
				order[i] = order[i - 1];
				i--;
			}
			order[i] = c;
		}
		if (n == 0) {
			position = -1;
			direction = 1;
			return false;
		}
		range = range < 1 ? 1 : (range > 4 ? 4 : range);
		int length = n * range;
		switch (mode) {
			case ARP_DOWN:
				position = position <= 0 || position >= length ? length - 1 : position - 1;
				break;
			case ARP_UP_DOWN:
				// The two ends are played once (est.).
				if (length == 1) {
					position = 0;
				}
				else {
					if (position < 0 || position >= length) {
						position = 0;
						direction = 1;
					}
					else {
						if (position + direction < 0 || position + direction >= length)
							direction = -direction;
						position += direction;
					}
				}
				break;
			case ARP_RANDOM:
				position = (int) (random.unit() * length) % length;
				break;
			default:
				position = position < 0 || position + 1 >= length ? 0 : position + 1;
				break;
		}
		int key = order[position % n];
		volts = pitch[key] + (float) (position / n);
		vel = velocity[key];
		return true;
	}
};

/** Steps of the arpeggiator per quarter note, for the beat patterns "1/4, 1/6,
1/8, 1/12, 1/16, 1/32" [Manual p.76]. */
inline float stepsPerBeat(int beat) {
	static const float steps[ARP_BEATS] = {1.f, 1.5f, 2.f, 3.f, 4.f, 8.f};
	return steps[beat < 0 ? 0 : (beat >= ARP_BEATS ? ARP_BEATS - 1 : beat)];
}

struct Engine {
	// The seventeenth key is the note the arpeggiator plays.
	static constexpr int kArpKey = kKeys;
	static constexpr int kNotes = kKeys + 1;

	Voice voices[kVoices];
	int voiceKey[kVoices];            // the key each voice plays, -1 for none
	uint64_t voiceAge[kVoices] = {};  // when it was given its note
	Shared shared;
	Lfo lfo1, lfo2;
	ToneControl tone;
	Chorus chorus;
	Delay delay;
	Arp arp;
	float sampleRate = 48000.f;
	int tick = 0;                     // samples until the next control block
	// The keys, as the cable shows them.
	bool down[kKeys] = {};
	bool pending[kKeys] = {};         // went down at the last sample: starts now
	// The notes being held, for the mono modes.
	bool held[kNotes] = {};
	float heldPitch[kNotes] = {};
	float heldVelocity[kNotes] = {};
	uint64_t heldAge[kNotes] = {};
	int monoNote = -1;
	uint64_t clock = 0;
	float lastPitch = 0.f;            // where a polyphonic portamento starts from
	bool wasMono = false, wasArp = false, wasHold = false;
	float panLeft = 1.f, panRight = 1.f, panSmooth = 1.f;  // the pan moves in 2 ms
	// The sliders of the envelopes, to know when the rates are due.
	float envKnobs[10] = {-1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f};

	Engine() {
		for (int v = 0; v < kVoices; v++) {
			voices[v].seed((uint32_t) v);
			voiceKey[v] = -1;
		}
		lfo1.restart();
		lfo2.restart();
		arp.reset();
		setSampleRate(48000.f);
	}

	void setSampleRate(float rate) {
		sampleRate = rate;
		shared.sampleTime = 1.f / rate;
		shared.step = kOscRate / (double) rate;
		panSmooth = 1.f - std::exp(-shared.sampleTime / 0.002f);
		chorus.setSampleRate(rate);
		delay.setSampleRate(rate);
		tone.reset();
		envKnobs[0] = -1.f;
		tick = 0;
	}

	/** Silence, and the keys forgotten. The phases of the free-running
	oscillators and of the LFOs are left where they are. */
	void reset() {
		for (int v = 0; v < kVoices; v++) {
			voices[v].reset();
			voiceKey[v] = -1;
		}
		for (int c = 0; c < kKeys; c++)
			down[c] = pending[c] = false;
		for (int n = 0; n < kNotes; n++)
			held[n] = false;
		monoNote = -1;
		arp.reset();
		chorus.reset();
		delay.reset();
		tone.reset();
		tick = 0;
	}

	/** "When Feedback Oscillator is selected, only one note at a time will
	sound" [Manual p.56]. */
	static bool isMono(const Patch& p) {
		return p.mono != MONO_OFF || p.osc1Wave == W1_FEEDBACK;
	}

	bool anyGate() const {
		for (int v = 0; v < kVoices; v++)
			if (voices[v].gate)
				return true;
		return false;
	}

	/** Every note stopped: the key mode or the arpeggiator changed. */
	void allNotesOff() {
		for (int v = 0; v < kVoices; v++) {
			if (voices[v].gate)
				voices[v].noteOff();
			voiceKey[v] = -1;
		}
		for (int n = 0; n < kNotes; n++)
			held[n] = false;
		monoNote = -1;
		arp.sounding = false;
	}

	void strike(const Patch& p, Voice& voice, float volts, float vel, bool retrigger, float from) {
		if (p.phaseReset && retrigger && !anyGate()) {
			// PHASE RESET: whatever else makes two notes differ starts again
			// too, the LFOs and the blocks of the control rate.
			lfo1.restart();
			lfo2.restart();
			tick = 0;
		}
		voice.noteOn(p, volts, vel, retrigger, from);
		lastPitch = volts;
	}

	// --- Notes -----------------------------------------------------------------
	// A note has a number: 0 to 15 for the keys of the cable, 16 for the note of
	// the arpeggiator.

	/** "If incoming data requests more than this number of notes, the
	last-received notes will be given priority, and already-sounding notes will
	be turned off one by one, starting with the oldest" [Manual p.49]. A voice
	that is silent is taken first, then the oldest one whose key is up (est.
	for those two). */
	int freeVoice() const {
		int best = -1;
		for (int v = 0; v < kVoices; v++)
			if (!voices[v].active() && (best < 0 || voiceAge[v] < voiceAge[best]))
				best = v;
		if (best >= 0)
			return best;
		for (int v = 0; v < kVoices; v++)
			if (!voices[v].gate && (best < 0 || voiceAge[v] < voiceAge[best]))
				best = v;
		if (best >= 0)
			return best;
		best = 0;
		for (int v = 1; v < kVoices; v++)
			if (voiceAge[v] < voiceAge[best])
				best = v;
		return best;
	}

	int latestHeld() const {
		int best = -1;
		for (int n = 0; n < kNotes; n++)
			if (held[n] && (best < 0 || heldAge[n] > heldAge[best]))
				best = n;
		return best;
	}

	void startNote(const Patch& p, int note, float volts, float vel) {
		held[note] = true;
		heldPitch[note] = volts;
		heldVelocity[note] = vel;
		heldAge[note] = ++clock;
		if (isMono(p)) {
			// MONO: "Notes will be articulated individually"; LEGATO: "when you
			// play the next key before taking your finger off the
			// previously-played key, the new note will be played without an
			// attack, and only the pitch will change" [Manual p.70]. The last
			// key pressed plays (est.).
			// "If Mono and Portamento are combined, the sound will always
			// change smoothly. However if Legato is selected, two notes will be
			// seamlessly joined only when you play legato."
			Voice& voice = voices[0];
			bool legato = p.mono == MONO_LEGATO && voice.gate;
			bool slide = voice.started && (p.mono != MONO_LEGATO || voice.gate);
			strike(p, voice, volts, vel, !legato, slide ? voice.pitch : volts);
			voiceKey[0] = note;
			voiceAge[0] = clock;
			monoNote = note;
			return;
		}
		int v = freeVoice();
		strike(p, voices[v], volts, vel, true, lastPitch);
		voiceKey[v] = note;
		voiceAge[v] = clock;
	}

	void stopNote(const Patch& p, int note) {
		if (!held[note])
			return;
		held[note] = false;
		if (isMono(p)) {
			if (note != monoNote)
				return;
			// The key that sounded came up: an older one still down takes
			// over, with a new attack in MONO and without one in LEGATO (est.).
			int back = latestHeld();
			Voice& voice = voices[0];
			if (back >= 0) {
				strike(p, voice, heldPitch[back], heldVelocity[back], p.mono != MONO_LEGATO, voice.pitch);
				voiceKey[0] = back;
				monoNote = back;
			}
			else {
				if (voice.gate)
					voice.noteOff();
				monoNote = -1;
			}
			return;
		}
		for (int v = 0; v < kVoices; v++)
			if (voiceKey[v] == note && voices[v].gate)
				voices[v].noteOff();
	}

	/** The voltage of a key that is down changed: the note follows, without a
	new attack (and through the portamento, if it is on). */
	void moveNote(const Patch& p, int note, float volts) {
		if (!held[note] || heldPitch[note] == volts)
			return;
		heldPitch[note] = volts;
		for (int v = 0; v < kVoices; v++) {
			if (voiceKey[v] == note && voices[v].gate && (!isMono(p) || note == monoNote)) {
				voices[v].pitchTarget = volts;
				voices[v].glide = p.portamento && p.portamentoTime > 0.f;
				lastPitch = volts;
			}
		}
	}

	float velocityOf(const Inputs& in, int c) const {
		return in.velocityOn ? 127.f * clampf(sane(in.velocity[c]) / 10.f, 0.f, 1.f) : kStandardVelocity;
	}

	void keyDown(const Patch& p, const Inputs& in, int c) {
		float volts = sane(in.pitch[c]), vel = velocityOf(in, c);
		if (p.arpOn)
			arp.keyDown(c, volts, vel);
		else
			startNote(p, c, volts, vel);
	}

	void keyUp(const Patch& p, int c) {
		if (p.arpOn)
			arp.keyUp(c, p.arpHold);
		else
			stopNote(p, c);
	}

	// --- The arpeggiator --------------------------------------------------------

	void arpStep(const Patch& p, float stepSeconds) {
		if (arp.sounding) {
			stopNote(p, kArpKey);
			arp.sounding = false;
		}
		float volts, vel;
		if (!arp.next(p.arpMode, p.arpRange, volts, vel))
			return;
		startNote(p, kArpKey, volts, vel);
		arp.sounding = true;
		// Added for Rack: how much of the step a note lasts. On the machine it
		// is part of the beat pattern.
		arp.gateLeft = stepSeconds * clampf(p.arpGate, 1.f, 100.f) * 0.01f;
	}

	/** The cable in CLOCK, read at every sample whether the arpeggiator runs or
	not, so that the length of a step is already known when it starts: the time
	between two pulses, never the time from the plugging of the cable or from
	the switching of the arpeggiator to the first pulse (that made a first note
	of one sample). True at a rising edge. */
	bool readClock(const Inputs& in) {
		if (!in.clockOn) {
			arp.sinceClock = -1.f;
			arp.clockHigh = false;
			return false;
		}
		if (arp.sinceClock >= 0.f)
			arp.sinceClock += shared.sampleTime;
		float clockVolts = sane(in.clock);
		if (!arp.clockHigh && clockVolts >= 1.f) {
			arp.clockHigh = true;
			if (arp.sinceClock >= 0.f && arp.sinceClock < 4.f)
				arp.period = arp.sinceClock;
			arp.sinceClock = 0.f;
			return true;
		}
		if (arp.clockHigh && clockVolts < 0.5f)
			arp.clockHigh = false;
		return false;
	}

	void runArp(const Patch& p, const Inputs& in, bool clockEdge) {
		float dt = shared.sampleTime;
		if (arp.sounding && p.arpGate < 99.5f) {
			arp.gateLeft -= dt;
			if (arp.gateLeft <= 0.f) {
				stopNote(p, kArpKey);
				arp.sounding = false;
			}
		}
		// TEMPO, 20 to 250 beats per minute [Manual p.75], and the note value
		// of the beat pattern.
		float stepSeconds = 60.f / (clampf(p.tempo, 20.f, 250.f) * stepsPerBeat(p.arpBeat));
		if (in.clockOn) {
			// A cable in CLOCK: one step at each rising edge, whatever TEMPO
			// and the beat pattern say.
			// (2026-12-26) A chord that comes just after its edge, the arpeggio at
			// rest, starts on it: a sequencer's note goes down a sample after the
			// edge of the same tick, and one shorter than a step was never heard
			// ("Arp Pluck Delay" silent on CANOPEE's sequence). Up to a quarter of a
			// step late; later, the next edge as before.
			const bool late = arp.fresh && arp.sinceClock >= 0.f && arp.sinceClock < 0.25f * arp.period;
			arp.fresh = false;
			if (clockEdge || late)
				arpStep(p, arp.period);
			return;
		}
		arp.fresh = false;
		// Until two pulses of a cable have been seen, a step lasts what TEMPO
		// gives it.
		arp.period = stepSeconds;
		arp.clockTime -= dt;
		if (arp.clockTime <= 0.f) {
			arp.clockTime += stepSeconds;
			if (arp.clockTime <= 0.f)
				arp.clockTime = stepSeconds;
			arpStep(p, stepSeconds);
		}
	}

	// --- One sample ---------------------------------------------------------------

	void process(const Patch& p, const Inputs& in, Outputs& out) {
		// --- Keys ---------------------------------------------------------------
		bool mono = isMono(p);
		if (mono != wasMono || p.arpOn != wasArp) {
			allNotesOff();
			arp.reset();
			wasMono = mono;
			wasArp = p.arpOn;
		}
		if (wasHold && !p.arpHold)
			arp.release();
		wasHold = p.arpHold;

		int keys = in.channels < 0 ? 0 : (in.channels > kKeys ? kKeys : in.channels);
		for (int c = 0; c < kKeys; c++) {
			float gateVolts = c < keys ? sane(in.gate[c]) : 0.f;
			// A key that went down at the last sample starts now: a pitch that
			// settles one sample after its gate is the pitch of the note.
			if (pending[c]) {
				pending[c] = false;
				keyDown(p, in, c);
			}
			// A key goes down at 1 V and comes up under 0.5 V.
			if (!down[c] && gateVolts >= 1.f) {
				down[c] = true;
				pending[c] = true;
			}
			else if (down[c] && gateVolts < 0.5f) {
				down[c] = false;
				if (pending[c]) {
					pending[c] = false;
					keyDown(p, in, c);
				}
				keyUp(p, c);
			}
			else if (down[c] && !pending[c]) {
				float volts = sane(in.pitch[c]);
				if (p.arpOn)
					arp.pitch[c] = volts;
				else
					moveNote(p, c, volts);
			}
		}
		bool clockEdge = readClock(in);
		if (p.arpOn)
			runArp(p, in, clockEdge);

		// --- Control block ------------------------------------------------------
		if (tick <= 0) {
			tick = kControl;
			float block = shared.sampleTime * kControl;
			const float knobs[10] = {p.filterA, p.filterD, p.filterS, p.filterR, p.ampA, p.ampD, p.ampS, p.ampR, p.oscEnvAttack, p.oscEnvDecay};
			bool moved = false;
			for (int i = 0; i < 10; i++)
				moved = moved || knobs[i] != envKnobs[i];
			if (moved) {
				for (int i = 0; i < 10; i++)
					envKnobs[i] = knobs[i];
				shared.filterEnv.set(p.filterA, p.filterD, p.filterS, p.filterR, shared.sampleTime);
				shared.ampEnv.set(p.ampA, p.ampD, p.ampS, p.ampR, shared.sampleTime);
				shared.pitchAttack = attackCoef(attackSeconds(p.oscEnvAttack), block);
				shared.pitchDecay = fallCoef(fallSeconds(p.oscEnvDecay), block);
			}
			lfo1.process(lfoHz(p.lfo1Rate), block, p.lfo1Wave);
			// "The LFO 2 waveform is triangle wave" [Manual p.73].
			lfo2.process(lfoHz(p.lfo2Rate), block, LFO_TRIANGLE);
			shared.lfo1 = lfo1.value;
			shared.lfo2 = lfo2.value;
			shared.lever = clampf(sane(in.mod) / 10.f, 0.f, 1.f);
			// The bender: its two ranges are set apart, up to two octaves each
			// [Manual p.72].
			float bend = clampf(sane(in.bend) / 5.f, -1.f, 1.f);
			shared.bend = bend >= 0.f ? bend * clampf(p.bendUp, 0.f, 24.f) : bend * clampf(p.bendDown, 0.f, 24.f);
			tone.set(p.bass, p.treble, shared.sampleTime);
		}
		tick--;

		// --- Voices ---------------------------------------------------------------
		float sum = 0.f;
		int sounding = 0;
		for (int v = 0; v < kVoices; v++) {
			Voice& voice = voices[v];
			if (!voice.active())
				continue;
			if (voice.fresh || voice.wait <= 0) {
				voice.control(p, shared);
				voice.wait = kControl;
			}
			voice.wait--;
			sum += voice.process(shared);
			sounding++;
		}

		// --- Effects [Manual p.65, diagram] -----------------------------------------
		float x = tone.process(sum);
		float left = x, right = x;
		delay.process(x, p.delayType, p.delayTime, p.delayFeedback, p.delayLevel, left, right);
		chorus.process(x, p.chorusType, p.chorusLevel, left, right);
		// PAN is the last block: "AUTO PAN [...]: LFO 1 will cyclically shift the
		// panning between left and right. MANUAL PAN [...]: Adjust [LFO1 DEPTH] to pan
		// the sound to left or right" [Manual p.62]. One side fades, the other
		// stays (est.).
		float pan = 0.f;
		if (p.panMode == PAN_AUTO)
			pan = bipolar(p.ampLfo1) * lfo1.value;
		else if (p.panMode == PAN_MANUAL)
			pan = bipolar(p.ampLfo1);
		panLeft += panSmooth * (clampf(1.f - pan, 0.f, 1.f) - panLeft);
		panRight += panSmooth * (clampf(1.f + pan, 0.f, 1.f) - panRight);

		float volume = kOutVolts * levelGain(p.volume);
		out.left = outputClip(left * panLeft * volume);
		out.right = outputClip(right * panRight * volume);
		out.voices = sounding;
	}
};

}  // namespace jp8000
