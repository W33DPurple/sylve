// Virus B: the instrument. Sixteen voices, the keys of a polyphonic cable
// shared out among them, the key modes, unison and the outputs. Free of
// <rack.hpp> so it can be rendered and tested with the host compiler.
//
// In scope: the synthesis core of one SINGLE program (oscillators, mixer,
// filters, saturation, envelopes, LFO 1 and 2 as far as the panel shows them,
// unison, key modes, portamento). Not here: the 62 ROM waves, LFO 3, the
// modulation matrix beyond one slot for the wheel, the effects, the
// arpeggiator, the MULTI mode, the audio inputs and the vocoder.
#pragma once
#include "Voice.hpp"

namespace virusb {

/** What comes in on the cables. */
struct Inputs {
	int channels = 0;              // of the gate cable, 0..16
	float pitch[kVoices] = {};     // 1 V/oct, 0 V = C4
	float gate[kVoices] = {};      // a key is down above 1 V
	float velocity[kVoices] = {};  // 0..10 V
	bool velocityOn = false;       // nothing plugged in: every note at full velocity
	float modWheel = 0.f;          // 0..10 V
};

struct Outputs {
	float left = 0.f, right = 0.f;  // volts
	float lfo[2] = {};              // LFO 1 and 2 of the last voice played, -1..1
	int voices = 0;                 // sounding
};

struct Engine {
	Voice voices[kVoices];
	Shared shared;
	float sampleRate = 48000.f;
	int tick = 0;                   // samples until the next control block
	// The keys, as the cable shows them.
	bool down[kVoices] = {};
	uint64_t pressed[kVoices] = {}; // when each key went down, for the mono modes
	uint64_t clock = 0;
	int monoKey = -1;               // the key a mono mode is playing
	int lastVoice = 0;

	Engine() {
		for (int v = 0; v < kVoices; v++)
			voices[v].seed((uint32_t) v);
		setSampleRate(48000.f);
	}

	void setSampleRate(float rate) {
		sampleRate = rate;
		shared.sampleTime = 1.f / rate;
		shared.punchDecay = std::exp(-shared.sampleTime / kPunchTau);
		tick = 0;
	}

	/** Silence, and the keys forgotten. The phases of the free-running
	oscillators and of the LFOs are left where they are. */
	void reset() {
		for (int v = 0; v < kVoices; v++)
			voices[v].reset();
		for (int c = 0; c < kVoices; c++) {
			down[c] = false;
			pressed[c] = 0;
		}
		monoKey = -1;
		tick = 0;
	}

	/** UNISON MODE "determines how many voices the Virus will use to render a
	played note" [Manual p.127]: this many, as far as the sixteen voices go
	round the keys of the cable. */
	static int voicesPerKey(const Patch& p, int keys) {
		int unison = p.unison < 1 ? 1 : (p.unison > kVoices ? kVoices : p.unison);
		if (p.keyMode != KEY_POLY || keys <= 1)
			return unison;
		return std::max(1, std::min(unison, kVoices / keys));
	}

	/** The place of voice `index` among the `count` of a note, from -1 to +1:
	its detune and its side follow from it. The voices are spread evenly
	(est.), and each is turned down so that a stack is not louder than its
	square root (est.). */
	static void place(Voice& voice, int index, int count) {
		voice.spread = count > 1 ? 2.f * index / (count - 1.f) - 1.f : 0.f;
		voice.level = 1.f / std::sqrt((float) count);
	}

	float velocityOf(const Inputs& in, int key) const {
		return in.velocityOn ? clampf(sane(in.velocity[key]) / 10.f, 0.f, 1.f) : 1.f;
	}

	/** POLY: key c of the cable plays the voices c * n .. c * n + n - 1. */
	void assignPoly(const Patch& p, const Inputs& in, int keys) {
		int n = voicesPerKey(p, keys);
		for (int v = 0; v < kVoices; v++) {
			Voice& voice = voices[v];
			int key = v / n;
			bool want = key < keys && down[key];
			if (want) {
				float volts = sane(in.pitch[key]);
				if (!voice.gate) {
					place(voice, v % n, n);
					voice.noteOn(p, volts, velocityOf(in, key), true, true);
					lastVoice = v;
				}
				else {
					voice.pitchTarget = volts;
				}
			}
			else if (voice.gate) {
				voice.noteOff();
			}
		}
	}

	/** MONO 1 to 4 [Manual p.124-125]: one note, the last key pressed (est.
	for the priority). MONO 1 and 2 restart the envelopes at every key, MONO 3
	and 4 only at the first of a legato run; in MONO 2 and 4 the portamento
	works only "when you play legato". */
	void assignMono(const Patch& p, const Inputs& in, int keys, bool newKey) {
		int n = voicesPerKey(p, keys);
		int key = -1, held = 0;
		for (int c = 0; c < keys; c++) {
			if (!down[c])
				continue;
			held++;
			if (key < 0 || pressed[c] > pressed[key])
				key = c;
		}
		bool multi = p.keyMode == KEY_MONO1 || p.keyMode == KEY_MONO2;
		bool legatoGlide = p.keyMode == KEY_MONO2 || p.keyMode == KEY_MONO4;
		for (int v = 0; v < kVoices; v++) {
			Voice& voice = voices[v];
			if (v >= n || key < 0) {
				if (voice.gate)
					voice.noteOff();
				continue;
			}
			float volts = sane(in.pitch[key]);
			if (!voice.gate || (newKey && key != monoKey) || (newKey && held == 1)) {
				// A key other than the one sounding, or the first one.
				bool legato = voice.gate && held > 1;
				place(voice, v, n);
				voice.noteOn(p, volts, velocityOf(in, key), multi || !legato, legatoGlide ? legato : true);
				lastVoice = v;
			}
			else if (key != monoKey) {
				// The key sounding was let go and an older one is still down.
				voice.pitchTarget = volts;
				voice.glide = true;
			}
			else {
				voice.pitchTarget = volts;
			}
		}
		monoKey = key;
	}

	void process(const Patch& p, const Inputs& in, Outputs& out) {
		// --- Keys ---------------------------------------------------------------
		int keys = in.channels < 0 ? 0 : (in.channels > kVoices ? kVoices : in.channels);
		bool newKey = false;
		for (int c = 0; c < kVoices; c++) {
			float g = c < keys ? sane(in.gate[c]) : 0.f;
			// A key goes down at 1 V and comes up under 0.5 V.
			if (!down[c] && g >= 1.f) {
				down[c] = true;
				pressed[c] = ++clock;
				newKey = true;
			}
			else if (down[c] && g < 0.5f) {
				down[c] = false;
			}
		}
		if (p.keyMode == KEY_POLY) {
			assignPoly(p, in, keys);
			monoKey = -1;
		}
		else {
			assignMono(p, in, keys, newKey);
		}

		// --- Control block ------------------------------------------------------
		bool block = tick <= 0;
		if (block) {
			tick = kControl;
			shared.filterEnv.set(p.filterEnv, shared.sampleTime);
			shared.ampEnv.set(p.ampEnv, shared.sampleTime);
			shared.modWheel = clampf(sane(in.modWheel) / 10.f, 0.f, 1.f);
		}
		tick--;

		// --- Voices ---------------------------------------------------------------
		float left = 0.f, right = 0.f;
		int sounding = 0;
		for (int v = 0; v < kVoices; v++) {
			Voice& voice = voices[v];
			if (!voice.active()) {
				if (block)
					voice.idle(p, shared);
				continue;
			}
			if (voice.fresh || voice.wait <= 0) {
				voice.control(p, shared);
				voice.wait = kControl;
			}
			voice.wait--;
			voice.process(shared, left, right);
			sounding++;
		}

		// --- Outputs ----------------------------------------------------------------
		// PATCH VOLUME: "Its nominal value is set to 100 so that you have a
		// reserve of 27 volume increments" [Manual p.122]. Both volumes are
		// taken as linear (est.).
		float volume = kOutVolts * clampf(p.patchVolume, 0.f, 127.f) / kPatchVolumeUnity
			* clampf(p.masterVolume, 0.f, 127.f) / 127.f;
		out.left = outputClip(left * volume);
		out.right = outputClip(right * volume);
		out.lfo[0] = voices[lastVoice].lfo[0].value;
		out.lfo[1] = voices[lastVoice].lfo[1].value;
		out.voices = sounding;
	}
};

}  // namespace virusb
