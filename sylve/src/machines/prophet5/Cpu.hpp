// The microcomputer of the Prophet-5 as far as the sound knows it: it reads
// the knobs, turns them and the keys into control voltages through one DAC and
// 38 sample/holds, assigns the five voices and tunes the ten oscillators. The
// program itself is not documented ("it is proprietary" [Tech 2-9]) and none
// was looked at: what is here is what the technical manual says the hardware
// must do. Free of <rack.hpp>.
#pragma once
#include "Voice.hpp"

namespace prophet5 {

// --- DAC and sample/holds [Tech 2-4, 2-12] --------------------------------------
// "The DACs full scale voltage is 10.67V, but most CVs are limited to 10V by
// the software." "Most CVs in the Prophet are quantized by only the most
// significant seven bits of a fourteen-bit DAC into 128 83.3-mV steps ... the
// OSC S/H CVs are quantized by the full fourteen bits into 16,384 651-uV
// steps", 1/128 of a semitone.
static constexpr float kDacVolts = 32.f / 3.f;
static constexpr float kStep7 = kDacVolts / 128.f;
static constexpr float kStep14 = kDacVolts / 16384.f;
// A knob is a 5 V pot compared with half the DAC: 121 positions, 0 to 10 V
// ("trim R334 ADC GAIN to read as close to 10.000V as the 83-mV quantized
// voltage steps will allow" with FILT CUTOFF at 10 [Tech 4-14]). The cutoff
// therefore moves by semitones.
static constexpr int kPotSteps = 120;
/** The voltage a sample/hold gets for a knob at x (0..1). */
inline float potVolts(float x) {
	return (float) std::lround(clampf(x, 0.f, 1.f) * kPotSteps) * kStep7;
}
// "The basic program loops every 6 ms (166 times per second) ... Any status
// change such as a keystroke or control operation extends the loop time to
// about 11 ms" [Tech 2-9]: every voltage of the patch is refreshed once per
// loop. The 6 ms are kept all the time here.
static constexpr float kLoopSeconds = 0.006f;
// What is not modelled of the sample/holds: their droop ("up to 1/2-mV over
// 7 ms" at worst [Tech 2-12], half a cent of sawtooth at the loop rate on an
// oscillator), and the two-step hysteresis the program applies to a moving
// knob, which a noiseless knob does not need.

// --- Keys -----------------------------------------------------------------------
// 61 keys, C0 to C5: key number over twelve, in volts. With both FREQUENCY
// knobs "up two octaves", the third C is middle C: that key is the 0 V of
// Rack.
static constexpr int kKeys = 61;
static constexpr int kMiddleKey = 24;
static constexpr float kKeyVoltsAtZero = kMiddleKey / 12.f;  // keyboard volts for 0 V at V/OCT
static constexpr int kChannels = 16;

// GATE and V/OCT are added for Rack. They are handled the way the machine
// handles its own SEQUENCER GATE IN [Tech 2-14]: the gate is delayed by 2 ms
// (R311, C316) "to allow SEQ CV IN time to settle", then the voltage is
// converted and the voice gated. A sequencer whose pitch arrives a sample or
// a millisecond after its gate plays the right note, and every note is late
// by the same 2 ms, with none of the jitter of the keyboard scan.
static constexpr float kGateDelay = 0.002f;
// GATE (added): high above 2.5 V, low under 1.5 V (est.). SEQUENCER GATE IN:
// "any signal which switches through at least +3.5V" [Manual 3-3].
static constexpr float kGateOn = 2.5f, kGateOff = 1.5f, kSeqGateOn = 3.5f;
// A voice that is taken for a new note while its gate is still high (stolen)
// must see its gate fall to be triggered again. How long the program leaves
// it low is not documented: half a millisecond (est.).
static constexpr float kGateGap = 0.0005f;

// --- TUNE [Tech 2-13] -------------------------------------------------------------
// "The microcomputer samples each VCO frequency at octaves, while using
// successive-approximation to determine the exact 14-bit CV required to tune
// the VCO to a reference ... Biases for each oscillator are determined at the
// ten C's (C0 - C9) ... the computer determines the new note's position
// between octave bias-points, and calculates the exact bias for that
// semitone." What is left of the error of an oscillator is the last bit of
// the DAC at each C, up to half of 1/128 semitone either way, and whatever
// has moved since TUNE was last pressed: "it will occasionally be necessary
// to retune" [Manual 1-6]. (The bend of a CEM3340 inside one octave, which a
// straight line between two C's cannot follow, is a tenth of a cent
// [CEM3340]: left out.)
static constexpr int kTunePoints = 11;
// How far an oscillator wanders between two TUNEs is not written: a cent and
// a half either way, over several minutes (est.).
static constexpr float kDriftVolts = 1.5f / 1200.f;

/** The knobs and switches of the panel, as they stand. Knobs 0..1. */
struct Controls {
	// POLY-MOD
	float pmodEnv = 0.f, pmodOscB = 0.f;
	bool pmodFreqA = false, pmodPwA = false, pmodFilter = false;
	// LFO, WHEEL-MOD
	float lfoFreq = 0.5f;
	bool lfoSaw = false, lfoTri = false, lfoSquare = false;
	float wmodMix = 0.f;
	bool wFreqA = false, wFreqB = false, wPwA = false, wPwB = false, wFilter = false;
	// Oscillator A
	int freqA = 24;           // semitones, 0..48
	bool sawA = true, pulseA = false;
	float pwA = 0.5f;
	bool sync = false;
	// Oscillator B
	int freqB = 24;
	float fine = 0.f;
	bool sawB = false, triB = false, pulseB = false;
	float pwB = 0.5f;
	bool loFreq = false, kbdB = true;
	// Mixer
	float mixA = 1.f, mixB = 0.f, mixNoise = 0.f;
	// Filter
	float cutoff = 1.f, resonance = 0.f, envAmount = 0.f;
	bool filterKbd = true;
	float filterA = 0.f, filterD = 0.f, filterS = 1.f, filterR = 0.f;
	// Amplifier
	float ampA = 0.f, ampD = 0.f, ampS = 1.f, ampR = 0.f;
	// The rest of the panel
	float glide = 0.f;
	bool unison = false, release = true;
	bool a440 = false;
	bool tune = false;        // the TUNE switch, while it is pressed
	// Not processed by the computer: they go straight to the common analog board.
	float masterTune = 0.4525f;  // 0..1 along its track
	float volume = 1.f;
	float pitchWheel = 0.f;   // -1..1
	float modWheel = 0.f;     // 0..1
	// Added for Rack
	bool phaseReset = false;
};

/** What the computer gives the common analog board: sample/holds (volts) and
latched switches [Tech SD333]. */
struct CommonCv {
	float cutoff = 10.f;      // FILT CUTOFF CV
	float pwA = 5.f, pwB = 5.f;
	float glide = 0.f;        // GLIDE CV: only in UNISON
	float lfoFreq = 5.f;
	float wmodMix = 0.f;      // WMOD SRC MIX CV
	float unison = 0.f;       // UNISON CV: the keyboard, in UNISON; 0 V otherwise
	float noise = 0.f;        // MIX NOISE CV
	bool lfoSaw = false, lfoTri = false, lfoSquare = false;
	bool wFreqA = false, wFreqB = false, wPwA = false, wPwB = false, wFilter = false;
	bool kbdB = true, filterKbd = true;  // OSC B KBD S, FILT KBD S: the keyboard, in UNISON
	bool loFreq = false;
	bool a440 = false;
};

/** Keys from outside the panel. */
struct KeyInputs {
	uint64_t keys = 0;        // the keyboard: bit 0 is C0, bit 60 is C5
	// V/OCT and GATE (added): each channel of the cable is one more key.
	int channels = 0;
	float voct[kChannels] = {};
	float gate[kChannels] = {};
	// SEQUENCER VOLTAGE IN and GATE IN: "any time a plug is inserted into the
	// GATE IN jack, the computer disconnects Voice 5 from the keyboard"
	// [Manual 3-3].
	bool seqOn = false;
	float seqCv = 0.f, seqGate = 0.f;
	// RELEASE FOOTSWITCH: "only operates when the RELEASE switch is off"
	// [Manual 1-5].
	bool footswitch = false;
};

struct Cpu {
	// One of the things that can hold a voice: a channel of the cable, a key, or
	// the sequencer input.
	struct Slot {
		bool high = false;    // its gate, after the comparator
		bool active = false;  // its note has been taken
		int pending = -1;     // samples before it is
		int voice = -1;       // the voice it holds, in polyphonic mode
		float volts = 0.f;    // keyboard volts
	};
	static constexpr int kSlots = kChannels + kKeys + 1;
	static constexpr int kSeqSlot = kChannels + kKeys;
	Slot slots[kSlots];

	struct Assigned {
		bool held = false;    // its gate
		int slot = -1;
		int note = -1000;     // the key it last played
		uint32_t used = 0;    // when it was last given a note
		float volts = 0.f;    // keyboard volts
		int gap = 0;          // samples its gate is still held low
	};
	Assigned voices[kVoices];
	uint32_t counter = 0;

	Patch patch;
	VoiceCv cv[kVoices];
	CommonCv common;
	float sampleRate = 48000.f;
	int loopSamples = 288, loopAt = 0, delaySamples = 96, gapSamples = 24;
	bool started = false;
	bool unisonWas = false, seqWas = false, tuneWas = false;
	bool unisonGate = false;
	float unisonVolts = 0.f;
	// SEQUENCER VOLTAGE OUT and TRIGGER OUT
	int lastSlot = -1;
	float seqOutVolts = kKeyVoltsAtZero;
	int seqOutGap = 0;
	bool seqOutGate = false;
	// TUNE
	float residue[2 * kVoices][kTunePoints] = {};
	float driftPhase[2 * kVoices] = {}, driftRate[2 * kVoices] = {}, driftAtTune[2 * kVoices] = {};
	double seconds = 0.0;
	Noise dice;
	Controls now;             // the panel as the last loop read it
	// For the tests: loops done.
	int loops = 0;

	Cpu() {
		dice.state = 0x7E57u;
		for (int o = 0; o < 2 * kVoices; o++) {
			// Each oscillator wanders at its own pace: one turn in three to seven
			// minutes (est.).
			driftRate[o] = 2.f * kPi / (180.f + 240.f * (0.5f + 0.5f * dice.next()));
			driftPhase[o] = kPi * dice.next();
		}
		tune();
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		loopSamples = std::max(1, (int) std::lround(kLoopSeconds * sr));
		delaySamples = std::max(1, (int) std::lround(kGateDelay * sr));
		gapSamples = std::max(1, (int) std::lround(kGateGap * sr));
	}

	/** Every key up, every gate low; the tuning is kept. */
	void reset() {
		for (Slot& s : slots)
			s = Slot();
		for (Assigned& a : voices)
			a = Assigned();
		for (VoiceCv& v : cv)
			v = VoiceCv();
		counter = 0;
		loopAt = 0;
		started = false;
		unisonGate = false;
		lastSlot = -1;
		seqOutGate = false;
		seqOutGap = 0;
	}

	/** The TUNE routine, done at once (the machine takes two to eight seconds,
	in silence): new biases, nothing has drifted yet, and "the first voice
	assigned after the TUNE routine is Voice 1" [Tech 4-0]. */
	void tune() {
		for (int o = 0; o < 2 * kVoices; o++) {
			for (int i = 0; i < kTunePoints; i++)
				residue[o][i] = 0.5f * kStep14 * dice.next();
			driftAtTune[o] = std::sin(driftPhase[o] + driftRate[o] * (float) seconds);
		}
		for (Assigned& a : voices) {
			a.used = 0;
			a.note = -1000;
		}
		counter = 0;
	}

	/** What an oscillator (0..4 the A's, 5..9 the B's) is off by, volts, for
	the voltage the computer asks of it. */
	float tuneError(int o, float volts) const {
		float x = clampf(volts, 0.f, kTunePoints - 1.001f);
		int i = (int) x;
		float between = residue[o][i] + (residue[o][i + 1] - residue[o][i]) * (x - i);
		// PHASE RESET (added) wants one note to be the next: nothing may move.
		if (now.phaseReset)
			return between;
		return between + kDriftVolts * (std::sin(driftPhase[o] + driftRate[o] * (float) seconds) - driftAtTune[o]);
	}

	// --- Voice assignment [Tech 2-2, Manual 1-7] -----------------------------------
	// "Voice 1 is assigned to the first key hit. Voice 2 to the second key, and
	// so on. After the five initial assignments the system is 'last note
	// priority.' The earliest-used voice is reassigned to each new note played.
	// Repeated notes key the same voice." A voice whose key is still down is
	// only taken when all five are ("adding A 'steals' Voice 1 from the C-key,
	// whose pitch disappears even though the key may still be held").
	int pool() const {
		return seqWas ? kVoices - 1 : kVoices;
	}

	int pick(int note) const {
		int n = pool(), best = -1;
		for (int v = 0; v < n; v++)
			if (!voices[v].held && voices[v].note == note)
				return v;
		for (int v = 0; v < n; v++)
			if (!voices[v].held && (best < 0 || voices[v].used < voices[best].used))
				best = v;
		if (best >= 0)
			return best;
		best = 0;
		for (int v = 1; v < n; v++)
			if (voices[v].used < voices[best].used)
				best = v;
		return best;
	}

	void give(int v, int slot, float volts) {
		Assigned& a = voices[v];
		if (a.slot >= 0)
			slots[a.slot].voice = -1;
		if (a.held)
			a.gap = gapSamples;
		a.held = true;
		a.slot = slot;
		a.volts = volts;
		a.note = (int) std::lround(volts * 12.f);
		a.used = ++counter;
		slots[slot].voice = v;
		write(v);
	}

	void release(int v) {
		Assigned& a = voices[v];
		if (a.slot >= 0)
			slots[a.slot].voice = -1;
		a.held = false;
		a.slot = -1;
	}

	/** UNISON: "assigns all five voices to the lowest note played", and "the
	envelope generators only re-trigger if no keys are held" [Manual 2-8,
	Tech 2-2]. */
	void unisonKeys() {
		bool any = false;
		float lowest = 0.f;
		int which = -1;
		for (int i = 0; i < kSeqSlot; i++) {
			if (slots[i].active && (!any || slots[i].volts < lowest)) {
				any = true;
				lowest = slots[i].volts;
				which = i;
			}
		}
		if (any) {
			if (which != lastSlot || lowest != unisonVolts)
				sequencerOut(which, lowest, !unisonGate);
			unisonVolts = lowest;
			writeUnison();
		}
		unisonGate = any;
		int n = pool();
		for (int v = 0; v < n; v++) {
			voices[v].held = any;
			voices[v].slot = -1;
			write(v);
		}
	}

	/** UNISON CV. The keyboard only asks for semitones; V/OCT gets the
	fourteen bits of the DAC. It may also go below the lowest key, which a DAC
	cannot do: added, so that 0 V is middle C whatever the note. */
	void writeUnison() {
		common.unison = now.unison ? (float) std::lround(clampf(unisonVolts, -4.f, kDacVolts) / kStep14) * kStep14 : 0.f;
	}

	/** SEQUENCER VOLTAGE OUT and TRIGGER OUT: "the keyboard CV and a trigger
	pulse for the most recently played note in polyphonic mode, and for the
	lowest note played in UNISON mode" [Tech 2-14]. */
	void sequencerOut(int slot, float volts, bool pulse) {
		lastSlot = slot;
		seqOutVolts = clampf((float) std::lround(volts / kStep7) * kStep7, 0.f, 127.f * kStep7);
		if (pulse)
			seqOutGap = seqOutGate ? loopSamples : 0;
	}

	void noteOn(int i) {
		Slot& s = slots[i];
		s.active = true;
		if (i == kSeqSlot) {
			give(kVoices - 1, i, s.volts);
			return;
		}
		if (now.unison) {
			unisonKeys();
			return;
		}
		give(pick((int) std::lround(s.volts * 12.f)), i, s.volts);
		sequencerOut(i, s.volts, true);
	}

	void noteOff(int i) {
		Slot& s = slots[i];
		s.active = false;
		s.pending = -1;
		if (now.unison && i != kSeqSlot)
			unisonKeys();
		else if (s.voice >= 0)
			release(s.voice);
	}

	/** Octaves the FREQUENCY knob of oscillator B adds. "The INIT FREQ control
	doubles its range (to 9V) when OSC B LO FREQ is ON" [Tech 2-4]. The knob
	here is 48 semitones over its travel; the same travel is then 108. */
	static float freqVoltsB(int semitones, bool loFreq) {
		semitones = std::min(std::max(semitones, 0), 48);
		return (loFreq ? std::min(108.f, std::round(2.25f * semitones)) : (float) semitones) / 12.f;
	}

	/** The three sample/holds of a voice. */
	void write(int v) {
		const Controls& c = now;
		const Assigned& a = voices[v];
		// "If UNISON mode is on, the KBD CVs are removed from the OSC S/Hs": the
		// keyboard then comes through UNISON CV and the glide.
		float kbd = a.volts;
		if (c.unison)  // (voice 5 under the sequencer still gets UNISON CV: it is taken off, est.)
			kbd = v < pool() ? 0.f : a.volts - unisonVolts;
		auto dac = [](float volts) {
			// The DAC also carries the tuning bias of the oscillator, about 0.7 V
			// (see kFreqC0 in Voice.hpp): what is left of its range.
			return (float) std::lround(clampf(volts, -0.6f, kDacVolts - 0.7f) / kStep14) * kStep14;
		};
		float knobA = std::min(std::max(c.freqA, 0), 48) / 12.f;
		float voltsA = dac(kbd + knobA);
		// FINE: the seven bits of its knob are the seven low bits of the DAC,
		// 1/128 semitone each: 0 to 94 cents.
		float voltsB = dac((c.kbdB ? kbd : 0.f) + freqVoltsB(c.freqB, c.loFreq)
			+ (float) std::lround(clampf(c.fine, 0.f, 1.f) * kPotSteps) * kStep14);
		cv[v].oscA = voltsA + tuneError(v, voltsA);
		cv[v].oscB = voltsB + tuneError(kVoices + v, voltsB);
		// The filter has seven bits: it follows the keyboard by semitones.
		cv[v].filter = c.filterKbd ? (float) std::lround(clampf(kbd, -4.f, 127.f * kStep7) / kStep7) * kStep7 : 0.f;
	}

	/** One loop of the program: the panel is read and every voltage of the
	patch is written again. */
	void loop(const Controls& c, const KeyInputs& in) {
		loops++;
		// TUNE
		if (c.tune && !tuneWas)
			tune();
		tuneWas = c.tune;
		// UNISON switched: every voice is let go; the keys that are down will
		// be found again by the new mode.
		bool modeChanged = started && c.unison != unisonWas;
		now = c;
		if (modeChanged) {
			for (int v = 0; v < kVoices; v++)
				if (slots[kSeqSlot].voice != v)
					release(v);
			unisonGate = false;
			if (c.unison)
				unisonKeys();
		}
		unisonWas = c.unison;
		started = true;

		// --- Switches ----------------------------------------------------------
		Patch& p = patch;
		p.sawA = c.sawA;
		p.pulseA = c.pulseA;
		p.sync = c.sync;
		p.sawB = c.sawB;
		p.triB = c.triB;
		p.pulseB = c.pulseB;
		p.pmodFreqA = c.pmodFreqA;
		p.pmodPwA = c.pmodPwA;
		p.pmodFilter = c.pmodFilter;
		p.phaseReset = c.phaseReset;
		CommonCv& k = common;
		k.lfoSaw = c.lfoSaw;
		k.lfoTri = c.lfoTri;
		k.lfoSquare = c.lfoSquare;
		k.wFreqA = c.wFreqA;
		k.wFreqB = c.wFreqB;
		k.wPwA = c.wPwA;
		k.wPwB = c.wPwB;
		k.wFilter = c.wFilter;
		k.kbdB = c.kbdB;
		k.filterKbd = c.filterKbd;
		k.loFreq = c.loFreq;
		k.a440 = c.a440;

		// --- Patch CVs [Tech SD333] ----------------------------------------------
		p.mixA = pnpAmps(potVolts(c.mixA), kMixOhms) / kVoices;
		p.mixB = pnpAmps(potVolts(c.mixB), kMixOhms) / kVoices;
		p.envAmt = pnpAmps(potVolts(c.envAmount), kEnvAmtOhms) / kVoices;
		p.pmodEnv = pnpAmps(potVolts(c.pmodEnv), kPmodEnvOhms) / kVoices;
		p.pmodOscB = pnpAmps(potVolts(c.pmodOscB), kPmodOscBOhms) / kVoices;
		p.resVolts = potVolts(c.resonance);
		// "The computer inverts its normal 0 to +10V output" for the six times.
		auto time = [](float knob) { return envTau(kPotSteps * kStep7 - potVolts(knob)); };
		// RELEASE off: "the filter and amplifier release times are programmed to
		// a minimal setting" [Manual 2-8], unless the footswitch is down.
		bool release = c.release || in.footswitch;
		p.filterA = time(c.filterA);
		p.filterD = time(c.filterD);
		p.filterS = kSustainGain * potVolts(c.filterS);
		p.filterR = time(release ? c.filterR : 0.f);
		p.ampA = time(c.ampA);
		p.ampD = time(c.ampD);
		p.ampS = kSustainGain * potVolts(c.ampS);
		p.ampR = time(release ? c.ampR : 0.f);
		k.cutoff = potVolts(c.cutoff);
		k.pwA = potVolts(c.pwA);
		k.pwB = potVolts(c.pwB);
		k.lfoFreq = potVolts(c.lfoFreq);
		k.wmodMix = potVolts(c.wmodMix);
		k.noise = potVolts(c.mixNoise);
		// "GLIDE CV is also switched on in UNISON" [Tech 2-12].
		k.glide = c.unison ? potVolts(c.glide) : 0.f;

		// --- Keys that moved under a held gate -------------------------------------
		// A channel whose voltage changes while its gate stays high is a key that
		// slides: the note follows at the next loop, without a new attack.
		bool moved = false;
		for (int i = 0; i < kChannels; i++) {
			Slot& s = slots[i];
			if (!s.active)
				continue;
			float volts = sane(in.voct[i]) + kKeyVoltsAtZero;
			if (volts == s.volts)
				continue;
			s.volts = volts;
			moved = true;
			if (!c.unison && s.voice >= 0) {
				voices[s.voice].volts = volts;
				voices[s.voice].note = (int) std::lround(volts * 12.f);
				if (i == lastSlot)
					sequencerOut(i, volts, false);
			}
		}
		if (c.unison && moved)
			unisonKeys();

		// --- Individual CVs ----------------------------------------------------------
		for (int v = 0; v < kVoices; v++)
			write(v);
		// In UNISON the keyboard is one voltage for all.
		writeUnison();
	}

	void process(const Controls& c, const KeyInputs& in) {
		seconds += 1.0 / sampleRate;
		if (!started)
			loop(c, in);

		// --- Gates ---------------------------------------------------------------------
		bool seqChanged = in.seqOn != seqWas;
		if (seqChanged) {
			// A plug in GATE IN takes voice 5 from the keyboard; out, it gives it back.
			release(kVoices - 1);
			slots[kSeqSlot] = Slot();
			seqWas = in.seqOn;
			if (now.unison)
				unisonKeys();
		}
		for (int i = 0; i < kSlots; i++) {
			Slot& s = slots[i];
			bool high;
			if (i < kChannels) {
				float g = i < in.channels ? sane(in.gate[i]) : 0.f;
				high = s.high ? g > kGateOff : g >= kGateOn;
			}
			else if (i < kSeqSlot)
				high = (in.keys >> (i - kChannels)) & 1;
			else {
				float g = in.seqOn ? sane(in.seqGate) : 0.f;
				high = s.high ? g > kSeqGateOn - 1.f : g >= kSeqGateOn;
			}
			if (high && !s.high)
				s.pending = delaySamples;
			else if (!high && s.high)
				noteOff(i);
			s.high = high;
			if (s.pending > 0 && --s.pending == 0) {
				s.pending = -1;
				// The voltage is read now, when it has settled.
				if (i < kChannels)
					s.volts = sane(in.voct[i]) + kKeyVoltsAtZero;
				else if (i < kSeqSlot)
					s.volts = (i - kChannels) / 12.f;
				else  // "digitized by the microcomputer to maintain tuning with the other four voices"
					s.volts = (float) std::lround((sane(in.seqCv) + kKeyVoltsAtZero) / kStep7) * kStep7;
				noteOn(i);
			}
		}

		// --- The loop of the program -------------------------------------------------
		if (++loopAt >= loopSamples) {
			loopAt = 0;
			loop(c, in);
		}

		for (int v = 0; v < kVoices; v++) {
			Assigned& a = voices[v];
			if (a.gap > 0)
				a.gap--;
			cv[v].gate = a.held && a.gap == 0;
		}
		// TRIGGER OUT: high while the key of the last note is down; it falls for
		// one loop when another note takes its place (est.).
		bool held = now.unison ? unisonGate : (lastSlot >= 0 && slots[lastSlot].active);
		if (seqOutGap > 0)
			seqOutGap--;
		seqOutGate = held && seqOutGap == 0;
	}
};

}  // namespace prophet5
