// Wave 2.2: the instrument. Eight voices, the LFO, the assignment of the keys
// and the two output channels. Free of <rack.hpp>.
//
// Sources: those of Waves.hpp and Voice.hpp.
//
// What is not here. A program of the machine holds two sounds, "group A" and
// "group B", and the keyboard modes 1 to 8 play them together or on two
// halves of the keyboard [OM p.26, p.28]. This engine has one sound, the one
// on the panel: of the keyboard modes it has 0 (eight voices) and, with that
// one sound on every voice, 1, 2 and 3 (two, four and eight voices per key).
// The sequencer, the arpeggio, the cassette and the bus of the Waveterm are
// not here either, nor wavetable 31 (the "transient" sounds).
#pragma once
#include "Voice.hpp"

namespace wave22 {

static constexpr int kChannels = 16;  // of a polyphonic cable

struct Inputs {
	int channels = 0;  // of the gate cable: the keys
	float gate[kChannels] = {};
	float pitch[kChannels] = {};
	float velocity[kChannels] = {};
	bool velocityOn = false;  // no cable: every key at full velocity
	float touch = 0.f;        // 0..10 V: the pressure sensor of the keyboard
	float wheel = 0.f;        // 0..10 V, added to the modulation wheel
	float bend = 0.f;         // -5..+5 V: the bender
	float waves = 0.f;        // 0..10 V: 63 waves (added for Rack)
	float vcf = 0.f;          // volts into the VCF jack
};

struct Outputs {
	float left = 0.f, right = 0.f;  // CH 2 and CH 1 [OM p.49]
	float lfo = 0.f;                // -1..1
};

struct Engine {
	Voice voices[kVoices];
	Kernel kernel;
	Shared shared;
	UserWaves user;
	float sampleRate = 0.f;
	// The keys.
	bool held[kChannels] = {};
	int owner[kVoices];
	int next = 0;
	// The LFO, stepped by the control program.
	double lfoPosition = 0.0;
	int lfoUntil = 0;
	float lfoPhase = 0.f;
	int deriveUntil = 0;

	Engine() {
		// The tables are computed here, once, and not at the first note.
		WaveStore::get();
		setSampleRate(48000.f);
		reset();
	}

	void setSampleRate(float rate) {
		sampleRate = rate;
		shared.sampleRate = rate;
		shared.ratio = kOscRate / rate;
		shared.kernel = &kernel;
		// Just under half the lower of the two rates.
		kernel.design(0.45 * std::min(1.0, rate / kOscRate));
		float dt = 1.f / rate;
		for (int i = 0; i < 4; i++)
			shared.lag[i] = lagCoef(kLagSeconds[i], dt);
		shared.highpassIn = lagCoef(1.f / (2.f * (float) kPi * kInputHighpassHz), dt);
		shared.highpassOut = lagCoef(1.f / (2.f * (float) kPi * kOutputHighpassHz), dt);
		for (int v = 0; v < kVoices; v++)
			voices[v].quiet();
		deriveUntil = 0;
	}

	void reset() {
		for (int v = 0; v < kVoices; v++) {
			voices[v].reset(v);
			owner[v] = -1;
		}
		std::fill(held, held + kChannels, false);
		next = 0;
		lfoPosition = 0.0;
		lfoUntil = 0;
		lfoPhase = 0.f;
		shared.lfo = 0.f;
		deriveUntil = 0;
	}

	/** The table of the owner's file, WAVETABLE 16. */
	void setUser(const UserWaves& waves) {
		user = waves;
	}

	/** Voices per key: KEYB 0 "8-stimmig polyphon", 1 "4-stimmig", 2
	"2-stimmig", 3 "1-stimmig. Alle 16 Oszillatoren erklingen auf einer Taste"
	[OM p.28]. */
	static int voicesPerKey(int keyb) {
		return 1 << clampi(keyb, 0, 3);
	}

	/** WAVESHAPE: four zones on the dial, drawn as a triangle, two sawteeth
	and a square [the panel]. Which sawtooth rises is read from the drawing
	(est.). */
	static float lfoShape(int shape, float phase) {
		switch (shape) {
			case 0: return phase < 0.5f ? 4.f * phase - 1.f : 3.f - 4.f * phase;
			case 1: return 2.f * phase - 1.f;
			case 2: return 1.f - 2.f * phase;
			default: return phase < 0.5f ? 1.f : -1.f;
		}
	}

	void stepLfo(const Patch& p) {
		lfoPhase += lfoHz(p.lfoRate) * kControlPeriod;
		lfoPhase -= std::floor(lfoPhase);
		// WAVESHAPE has 4 steps [OM p.31].
		shared.lfo = lfoShape(steps16(p.lfoShape) >> 2, lfoPhase);
	}

	/** What the program works out once for the eight voices. */
	void derive(const Patch& p) {
		Shared& s = shared;
		const WaveStore& store = WaveStore::get();
		int table = clampi(p.wavetable, 0, kTables - 1);
		bool own = table < kOwnTables || !user.loaded;
		// Without a file, WAVETABLE 16 is the first table.
		s.lower = own ? store.own[table < kOwnTables ? table : 0] : user.lower;
		s.upper = !own && user.hasUpper ? user.upper : store.upper;
		s.attack1 = attackTime(p.a1);
		s.decay1 = lagCoef(decayTau(p.d1), kControlPeriod);
		// SUSTAIN of envelope 1 has 32 steps, that of envelope 2 has 64
		// [OM p.31-32].
		s.sustain1 = steps32(p.s1) / 31.f;
		s.release1 = lagCoef(decayTau(p.r1), kControlPeriod);
		s.attack2 = attackTime(p.a2);
		s.decay2 = lagCoef(decayTau(p.d2), kControlPeriod);
		s.sustain2 = clampi(p.s2, 0, 63) / 63.f;
		s.release2 = lagCoef(decayTau(p.r2), kControlPeriod);
		s.attack3 = attack3Time(p.attack3);
		s.decay3 = lagCoef(decay3Tau(p.decay3), kControlPeriod);
		s.delay = delayTime(p.lfoDelay);
	}

	void strike(int channel, const Patch& p, const Inputs& in) {
		float velocity = in.velocityOn ? clampf(sane(in.velocity[channel]) / 10.f, 0.f, 1.f) : 1.f;
		int count = voicesPerKey(p.keyb);
		if (p.phaseReset) {
			// With PHASE RESET the LFO starts again too, so that two notes
			// are the same.
			lfoPhase = 0.f;
			lfoPosition = 0.0;
			lfoUntil = 0;
		}
		for (int i = 0; i < count; i++) {
			// "the next voice gets enabled. (in the sequence 1.2.3.4.5.6.7.8)"
			// [SM22 p.3, each time a key is pressed]: the next voice that no key
			// holds; if every one is held, the next one all the same.
			int v = next;
			for (int n = 0; n < kVoices; n++) {
				int candidate = (next + n) % kVoices;
				if (owner[candidate] < 0) {
					v = candidate;
					break;
				}
			}
			next = (v + 1) % kVoices;
			owner[v] = channel;
			voices[v].noteOn(sane(in.pitch[channel]), velocity, shared);
		}
	}

	void readCables(const Patch& p, const Inputs& in) {
		int channels = clampi(in.channels, 0, kChannels);
		for (int c = 0; c < kChannels; c++) {
			bool high = c < channels && in.gate[c] >= 1.f;
			if (high && !held[c]) {
				held[c] = true;
				strike(c, p, in);
			}
			else if (!high && held[c]) {
				held[c] = false;
				for (int v = 0; v < kVoices; v++)
					if (owner[v] == c) {
						owner[v] = -1;
						voices[v].noteOff(shared);
					}
			}
			else if (high) {
				// The voltage moves under a held gate: the pitch follows, the
				// envelopes go on.
				float volts = sane(in.pitch[c]);
				for (int v = 0; v < kVoices; v++)
					if (owner[v] == c)
						voices[v].setPitch(volts, shared);
			}
		}
	}

	/** One sample of the host. */
	void process(const Patch& p, const Inputs& in, Outputs& out) {
		Shared& s = shared;
		s.patch = &p;
		// The laws of the knobs are worked out again 1500 times a second.
		if (--deriveUntil <= 0) {
			derive(p);
			deriveUntil = 32;
		}
		// The position of the wheel is part of the sound [OM p.27]; the cable
		// adds to it.
		s.wheel = clampf(p.modWheel / 63.f + sane(in.wheel) / 10.f, 0.f, 1.f);
		s.touch = clampf(sane(in.touch) / 10.f, 0.f, 1.f);
		s.bend = clampf(sane(in.bend) / 5.f, -1.f, 1.f);
		s.wavesIn = clampf(sane(in.waves) / 10.f, 0.f, 1.f);
		s.vcfIn = sane(in.vcf);

		readCables(p, in);

		lfoPosition += s.ratio;
		int n = (int) lfoPosition;
		lfoPosition -= n;
		lfoUntil -= n;
		if (lfoUntil <= 0) {
			lfoUntil += kControlSamples;
			stepLfo(p);
		}

		// Voices 1, 3, 5, 7 on one channel and 2, 4, 6, 8 on the other: in the
		// keyboard modes that play two voices per key, "A und B werden dann je
		// einem Ausgangskanal zugeordnet", and A has the odd voices [OM p.28].
		// Which channel has which is not said: the odd ones on CH 1, the right
		// one (est.).
		float odd = 0.f, even = 0.f;
		for (int v = 0; v < kVoices; v++) {
			float x = voices[v].process(s);
			if (v & 1)
				even += x;
			else
				odd += x;
		}
		// BASIS: "links Mono, rechts Stereo mit Zwischenwerten" [OM p.11].
		// The output matrix of the mother board was not read: each channel
		// keeps its own voices and takes less and less of the others (est.).
		float cross = 1.f - clampf(p.basis, 0.f, 1.f);
		float volume = clampf(p.master, 0.f, 63.f) / 44.f;
		float gain = kVoiceVolts * volume * volume;
		out.right = (odd + cross * even) * gain;
		out.left = (even + cross * odd) * gain;
		out.lfo = s.lfo;
	}
};

}  // namespace wave22
