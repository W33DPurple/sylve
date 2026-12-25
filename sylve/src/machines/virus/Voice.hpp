// Virus B: the sound program and one voice. Free of <rack.hpp>.
//
// The signal path of a voice [Manual p.33, p.39-40, p.112-116]:
//
//   OSC 1 --+                         FILTER BALANCE
//   OSC 2 --+-- OSC VOL --+           left of the centre: Filter 2 blended in
//   OSC 3 --+             |           centre: both in series
//   SUB ----+             +--> FILTER 1 --> SATURATION --> FILTER 2 --> AMP
//   RING MOD (1 x 2) -----+           right of the centre: Filter 1 blended out
//   NOISE ----------------+
//
// in the two serial routings; in PAR 4 the two filters are side by side and
// FILTER BALANCE mixes them; in SPLIT oscillator 1 and the sub-oscillator go
// to Filter 1, oscillator 2 and the noise to Filter 2, and each side has its
// place in the stereo picture.
#pragma once
#include "Env.hpp"
#include "Filter.hpp"
#include "Osc.hpp"

namespace virusb {

// FM MODE of oscillator 2 [Manual p.107-108]. The fifth, INPUT, modulates
// from the audio inputs of the machine and is not here.
enum FmMode { FM_POSTRI, FM_TRI, FM_WAVE, FM_NOISE, FM_MODES };
// OSCILLATOR 3 MODE [Manual p.108-109, p.265]: off, the twin of oscillator 2,
// then its own waveshapes: sawtooth, pulse, sine, triangle and the waves.
enum Osc3Mode { OSC3_OFF, OSC3_SLAVE, OSC3_SAW, OSC3_PULSE, OSC3_SINE, OSC3_TRIANGLE, OSC3_MODES = OSC3_SINE + kWaves };
// KEY MODE [Manual p.124-125]. HOLD is not here.
enum KeyMode { KEY_POLY, KEY_MONO1, KEY_MONO2, KEY_MONO3, KEY_MONO4, KEY_MODES };
// What the modulation wheel does. On the machine the wheel is one of the
// sources of the modulation matrix (ASSIGN), which has more than a hundred
// destinations [Manual p.129-130]; here the source is the wheel and these are
// the destinations.
enum ModDest {
	MOD_OFF,
	MOD_CUTOFF,
	MOD_CUTOFF2,
	MOD_RESONANCE,
	MOD_ENV_AMOUNT,
	MOD_FM_AMOUNT,
	MOD_OSC_VOL,
	MOD_PULSE_WIDTH,
	MOD_SHAPE,
	MOD_DETUNE,
	MOD_BALANCE,
	MOD_DESTS
};

/** A sound: every parameter of the synthesis core, in the units the machine
shows (0..127, or -64..+63 for the bipolar ones). The defaults are a neutral
sound: one sawtooth, the filters open, an organ envelope. */
struct Patch {
	// --- Oscillators [Manual p.104-110] ------------------------------------
	float osc1Shape = 64.f;   // 0 wave .. 64 sawtooth .. 127 pulse
	float osc1Pw = 0.f;       // 0 = 50 % .. 127 = 0 %
	int osc1Wave = 0;         // 0 sine, 1 triangle, 2..7 our own
	float osc1Semi = 0.f;     // -48..+48
	float osc2Shape = 64.f;
	float osc2Pw = 0.f;
	int osc2Wave = 0;
	float osc2Semi = 0.f;
	float osc2Detune = 0.f;   // 0..127
	bool sync = false;
	float fmAmount = 0.f;     // 0..127
	int fmMode = FM_POSTRI;
	float fenvPitch = 0.f;    // FILT ENV -> PITCH of oscillator 2, -64..+63
	float fenvFm = 0.f;       // FILT ENV -> FM, -64..+63
	int osc3Mode = OSC3_OFF;
	float osc3Volume = 64.f;  // 0..127
	float osc3Semi = 0.f;
	float osc3Detune = 0.f;
	float phaseInit = 0.f;    // 0 off, 1..127
	bool subTriangle = false;

	// --- Mixer [Manual p.112-113] --------------------------------------------
	float oscBalance = -64.f;  // -64 oscillator 1 .. +63 oscillator 2
	float subLevel = 0.f;      // 0..127
	float oscVolume = 0.f;     // -64 silent .. 0 full .. +63 full saturation
	float noiseLevel = 0.f;    // 0..127
	float noiseColor = 0.f;    // -64..+63
	float ringLevel = 0.f;     // 0..127

	// --- Filters [Manual p.114-121] --------------------------------------------
	float cutoff = 127.f;      // 0..127
	float cutoff2 = 0.f;       // -64..+63: an offset, or the cutoff itself
	bool cutoffLink = true;
	float resonance[2] = {0.f, 0.f};
	float envAmount[2] = {0.f, 0.f};
	bool envNegative[2] = {false, false};
	float keyFollow[2] = {0.f, 0.f};  // -64..+63
	float keyBase = kKeyBaseDefault;  // MIDI note
	float balance = 0.f;       // -64..+63
	int mode[2] = {MODE_LP, MODE_LP};
	// "the default setting (Ser4)" [Scarr p.27]
	int routing = ROUTE_SER4;
	int satCurve = SAT_OFF;

	// --- Envelopes ---------------------------------------------------------------
	EnvKnobs filterEnv;
	EnvKnobs ampEnv;
	float punch = 0.f;         // 0..127

	// --- LFO 1 and 2 [Manual p.95-101] ------------------------------------------
	float lfoRate[2] = {64.f, 64.f};
	int lfoShape[2] = {LFO_TRIANGLE, LFO_TRIANGLE};
	bool lfoEnvMode[2] = {false, false};
	float lfoTrig[2] = {0.f, 0.f};  // 0 off, 1..127
	float lfo1Osc1 = 0.f, lfo1Osc2 = 0.f, lfo1Pw = 0.f, lfo1Reso = 0.f;      // -64..+63
	float lfo2Shape = 0.f, lfo2Filter1 = 0.f, lfo2Filter2 = 0.f, lfo2Pan = 0.f;

	// --- Common [Manual p.122-128] ------------------------------------------------
	int keyMode = KEY_POLY;
	float portamento = 0.f;    // 0..127
	int unison = 1;            // voices per note, 1..16
	float unisonDetune = 48.f; // 0..127
	float unisonSpread = 127.f; // 0..127
	int transpose = 0;         // octaves, -2..+2
	float patchVolume = kPatchVolumeUnity;  // 0..127
	float panorama = 0.f;      // -64..+63
	float masterVolume = 127.f;
	float velVolume = 0.f;     // -64..+63
	float velFilter = 0.f;     // -64..+63
	int modDest = MOD_OFF;
	float modAmount = 0.f;     // -64..+63

	Patch() {
		filterEnv.sustain = 0.f;
		filterEnv.release = 16.f;
	}
};

/** What all the voices share during a block of kControl samples. */
struct Shared {
	float sampleTime = 1.f / 48000.f;
	EnvRates filterEnv, ampEnv;
	float punchDecay = 0.f;  // per sample
	float modWheel = 0.f;    // 0..1
};

/** -64..+63 as -1..+1 (a little more on the left, as on the machine). */
inline float bipolar(float amount) {
	return clampf(amount, -64.f, 63.f) / 63.f;
}

struct Voice {
	// --- Sound sources -----------------------------------------------------------
	Osc osc[3];
	SubOsc sub;
	NoiseSource noise;
	Filter filter[2];
	Saturation saturation;
	Envelope filterEnv, ampEnv;
	Lfo lfo[2];

	// --- The note ----------------------------------------------------------------
	bool gate = false;
	bool started = false;      // has played since the last reset
	bool fresh = false;        // a note began: the control values are due now
	int wait = 0;              // samples until the next control block, counted from the note
	float velocity = 1.f;
	float pitchTarget = 0.f;   // volts
	float pitch = 0.f;         // after the portamento
	bool glide = false;
	float punch = 0.f;         // 1 at the start of a note, then dying away
	float detune = 0.f;        // octaves, the unison spread
	float spread = 0.f;        // -1..1, the place in the unison
	float level = 1.f;         // gain of a voice among its unison
	float lfoRateScale = 1.f;  // "deviates slightly from voice to voice"
	LagCoef portaLag;

	// --- Control values, computed every kControl samples ----------------------
	float dt[3] = {};          // phase steps of the three oscillators
	OscShape shape[3];
	float gain[3] = {};        // of the oscillators into the mixer
	float subGain = 0.f, ringGain = 0.f, noiseGain = 0.f;
	bool osc3On = false, needNoise = false;
	int fmMode = FM_POSTRI;
	float fmDepth = 0.f;
	const float* fmTable = nullptr;
	float g[2] = {1.f, 1.f}, gStep[2] = {}, k[2] = {2.f, 2.f};
	SatControl sat;
	float blendLeft = 0.f, blendRight = 0.f;  // FILTER BALANCE, the two halves
	float mix1 = 0.5f, mix2 = 0.5f;           // and as a mix of the two filters
	float panL[2] = {1.f, 1.f}, panR[2] = {1.f, 1.f};  // of the two filter paths
	float amp = 1.f;
	int routing = ROUTE_SER4;
	int mode[2] = {MODE_LP, MODE_LP};
	bool sync = false, subTriangle = false;
	float noiseColor = 0.f, punchGain = 0.f;
	bool wasSounding = false;  // the filter coefficients are those of this note

	void seed(uint32_t s) {
		noise.white.seed(0x9E3779B9u * (s + 1));
		for (int i = 0; i < 2; i++) {
			lfo[i].random.seed(0x85EBCA6Bu * (s + 3 + i));
			// "The LFOs oscillate in different phase positions for each voice"
			lfo[i].phase = 0.5f * (lfo[i].random.next() + 1.f) * 0.999f;
			lfo[i].next = lfo[i].random.next();
		}
		Noise r;
		r.seed(0xC2B2AE35u * (s + 7));
		// Free-running oscillators start anywhere.
		for (int i = 0; i < 3; i++)
			osc[i].phase = 0.5f * (r.next() + 1.f) * 0.999f;
		lfoRateScale = 1.f + kLfoRateSpread * r.next();
	}

	void reset() {
		for (int i = 0; i < 3; i++)
			osc[i].pending = 0.f;
		sub.pending = 0.f;
		filter[0].reset();
		filter[1].reset();
		saturation.reset();
		filterEnv.reset();
		ampEnv.reset();
		gate = started = fresh = wasSounding = false;
		punch = 0.f;
	}

	bool active() const {
		return ampEnv.stage != Envelope::OFF;
	}

	/** A key goes down. `retrigger` restarts the envelopes (a legato note of a
	single-trigger key mode does not). */
	void noteOn(const Patch& p, float volts, float vel, bool retrigger, bool glideNow) {
		bool silent = !active();
		pitchTarget = volts;
		if (!started || !glideNow || p.portamento <= 0.f)
			pitch = volts;
		glide = glideNow;
		started = true;
		gate = true;
		fresh = true;
		if (!retrigger)
			return;
		velocity = vel;
		if (silent) {
			// Nothing of the note before is left: start from a clean slate, so
			// that two notes alike sound alike.
			filter[0].reset();
			filter[1].reset();
			saturation.reset();
			filterEnv.reset();
		}
		// OSCILLATORS PHASE INIT [Manual p.110]: "At a value of 0, all
		// oscillators oscillate freely much like in a traditional analog
		// synthesizer. At values of 1 and higher, Oscillator 1 starts the note
		// with a phase angle of 0, whereas the phase position of the second
		// oscillator is shifted increasingly at ascending values. The Phase
		// position of oscillator 3 is shifted to the opposite direction."
		// [Scarr p.82-83] looked at it: oscillator 1 "always starts at the top
		// of the wave", 90 degrees of a sine, whatever the value; 1, 64 and 127
		// put oscillator 2 on a zero crossing and 32 and 96 on a peak, so
		// 1..127 is 0..360 degrees. The sub-oscillator starts its own cycle
		// with oscillator 1 (est.).
		if (p.phaseInit >= 0.5f) {
			float shift = (clampf(p.phaseInit, 1.f, 127.f) - 1.f) / 126.f;
			osc[0].reset(0.25f, silent);
			osc[1].reset(shift, silent);
			osc[2].reset(1.f - shift, silent);
			sub.reset(silent);
		}
		filterEnv.gateOn();
		ampEnv.gateOn();
		punch = 1.f;
		for (int i = 0; i < 2; i++)
			lfo[i].trigger(p.lfoTrig[i], p.lfoEnvMode[i]);
	}

	void noteOff() {
		gate = false;
		filterEnv.gateOff();
		ampEnv.gateOff();
	}

	/** A silent voice: its LFOs go on turning. Called every kControl samples. */
	void idle(const Patch& p, const Shared& s) {
		float block = s.sampleTime * kControl;
		for (int i = 0; i < 2; i++)
			lfo[i].process(lfoHz(p.lfoRate[i]) * lfoRateScale, block, p.lfoShape[i], p.lfoEnvMode[i]);
	}

	/** Phase step of an oscillator `semitones` above the key. */
	float stepOf(float semitones, float sampleTime) const {
		float hz = kFreqC4 * std::exp2(pitch + detune + semitones * (1.f / 12.f));
		return clampf(hz * sampleTime, 0.f, 0.45f);
	}

	/** Everything that moves slower than the sound: LFOs, pitches, shapes,
	levels, filter frequencies. Called every kControl samples, counted from the
	start of the note so that every note is cut into the same blocks. */
	void control(const Patch& p, const Shared& s) {
		float block = s.sampleTime * kControl;

		for (int i = 0; i < 2; i++)
			lfo[i].process(lfoHz(p.lfoRate[i]) * lfoRateScale, block, p.lfoShape[i], p.lfoEnvMode[i]);
		float lfo1 = lfo[0].value, lfo2 = lfo[1].value;
		float fenv = filterEnv.level;

		// The modulation wheel: the amount is the travel of the destination,
		// in its own units, for the whole wheel; 63 is its whole range (est.).
		float wheel[MOD_DESTS] = {};
		if (p.modDest > MOD_OFF && p.modDest < MOD_DESTS)
			wheel[p.modDest] = 127.f * bipolar(p.modAmount) * s.modWheel;

		// --- Portamento -----------------------------------------------------
		if (glide && p.portamento > 0.f)
			pitch += portaLag.get(portamentoTau(p.portamento), block) * (pitchTarget - pitch);
		else
			pitch = pitchTarget;
		float key = 12.f * (pitch + p.transpose);  // semitones above C4
		// UNISON DETUNE: the voices of a note are spread evenly between -d and
		// +d (est.).
		detune = spread * unisonCents(p.unisonDetune) * (1.f / 1200.f);

		// --- Oscillators ------------------------------------------------------
		float wobble = pitchModSemitones(p.lfo1Osc1) * lfo1;
		float semi1 = 12.f * p.transpose + p.osc1Semi + wobble;
		// DETUNE of oscillator 2 goes up; in the SLAVE mode oscillator 3 takes
		// every setting of oscillator 2 except that "this parameter runs
		// counter to that of Oscillator 2" [Manual p.109].
		float detune2 = detuneCents(p.osc2Detune + wheel[MOD_DETUNE]) * 0.01f;
		float semi2 = 12.f * p.transpose + p.osc2Semi + pitchModSemitones(p.lfo1Osc2) * lfo1
			+ pitchModSemitones(p.fenvPitch) * fenv;
		dt[0] = stepOf(semi1, s.sampleTime);
		dt[1] = stepOf(semi2 + detune2, s.sampleTime);

		// LFO 2 on SHAPE 1+2 and LFO 1 on PW 1+2: the whole range of the knob
		// at the end of the amount (est.).
		float shapeMod = 127.f * bipolar(p.lfo2Shape) * lfo2 + wheel[MOD_SHAPE];
		float pwMod = 127.f * bipolar(p.lfo1Pw) * lfo1 + wheel[MOD_PULSE_WIDTH];
		shape[0].set(p.osc1Shape + shapeMod, p.osc1Pw + pwMod, p.osc1Wave);
		shape[1].set(p.osc2Shape + shapeMod, p.osc2Pw + pwMod, p.osc2Wave);

		// OSC VOL: "In the left half of its control range up to the center
		// position, OSC VOL determines the master volume of the three
		// oscillators ... The Noise Generator and the Ringmodulator are not
		// affected" [Manual p.113]. Linear (est.).
		float oscVol = clampf(p.oscVolume + wheel[MOD_OSC_VOL], -64.f, 63.f);
		float oscGain = clampf((oscVol + 64.f) / 64.f, 0.f, 1.f);
		// OSC BAL, a straight crossfade (est.): at the centre both are at the
		// level oscillator 3 has at 64 [Scarr p.31].
		float bal = clampf((p.oscBalance + 64.f) / 127.f, 0.f, 1.f);
		gain[0] = (1.f - bal) * oscGain;
		gain[1] = bal * oscGain;
		subGain = clampf(p.subLevel / 127.f, 0.f, 1.f) * oscGain;
		// "OSC VOL does NOT affect the ring modulator level"; "the ring
		// modulator gets half of its input from oscillator 2, whatever the
		// value of OSC BAL is" [Manual p.112, Scarr p.60].
		ringGain = clampf(p.ringLevel / 127.f, 0.f, 1.f);
		noiseGain = clampf(p.noiseLevel / 127.f, 0.f, 1.f);

		osc3On = p.osc3Mode != OSC3_OFF;
		if (p.osc3Mode == OSC3_SLAVE) {
			dt[2] = stepOf(semi2 - detune2, s.sampleTime);
			shape[2] = shape[1];
			gain[2] = gain[1];
		}
		else if (osc3On) {
			// Its own SEMITONE and DETUNE; "all other parameters as well as
			// the settings for the oscillator modulations (LFO pulse width
			// modulation and so forth) are dictated by Oscillator 2".
			dt[2] = stepOf(12.f * p.transpose + p.osc3Semi + detuneCents(p.osc3Detune) * 0.01f
				+ pitchModSemitones(p.lfo1Osc2) * lfo1, s.sampleTime);
			if (p.osc3Mode == OSC3_SAW)
				shape[2].set(64.f, 0.f, 0);
			else if (p.osc3Mode == OSC3_PULSE)
				shape[2].set(127.f, p.osc2Pw + pwMod, 0);
			else
				shape[2].set(0.f, 0.f, p.osc3Mode - OSC3_SINE);
			gain[2] = clampf(p.osc3Volume / 127.f, 0.f, 1.f) * oscGain;
		}

		// FM AMOUNT, with what the filter envelope adds to it.
		fmMode = p.fmMode;
		fmDepth = virusb::fmDepth(p.fmAmount + 127.f * bipolar(p.fenvFm) * fenv + wheel[MOD_FM_AMOUNT]);
		fmTable = waveTables().pick(p.osc1Wave, dt[0]);
		needNoise = noiseGain > 0.f || (fmMode == FM_NOISE && fmDepth > 0.f);

		// --- Filters ------------------------------------------------------------
		// VELOCITY on the envelope amount: at +63 the amount is in proportion
		// to the velocity, at -63 the other way round (est.).
		float velEnv = 1.f - std::fabs(bipolar(p.velFilter)) * (p.velFilter >= 0.f ? 1.f - velocity : velocity);
		float note = 60.f + key;  // MIDI note
		for (int i = 0; i < 2; i++) {
			float c;
			if (i == 0)
				c = p.cutoff + wheel[MOD_CUTOFF];
			else if (p.cutoffLink)
				c = p.cutoff + wheel[MOD_CUTOFF] + p.cutoff2 + wheel[MOD_CUTOFF2];
			else
				c = p.cutoff2 + 64.f + wheel[MOD_CUTOFF2];
			float amount = clampf(p.envAmount[i] + wheel[MOD_ENV_AMOUNT], 0.f, 127.f) * (kEnvAmountRange / 127.f);
			c += (p.envNegative[i] ? -amount : amount) * velEnv * fenv;
			c += (p.keyFollow[i] / kKeyFollowFull) * (note - p.keyBase);
			// LFO 2 on the cutoff: semitones (est.).
			c += (i == 0 ? p.lfo2Filter1 : p.lfo2Filter2) * lfo2;
			float target = filterG(cutoffHz(c), s.sampleTime);
			if (fresh && !wasSounding)
				g[i] = target;
			gStep[i] = (target - g[i]) / kControl;
			// LFO 1 on RESO 1+2: the whole range at the end (est.).
			float res = p.resonance[i] + wheel[MOD_RESONANCE] + 127.f * bipolar(p.lfo1Reso) * lfo1;
			k[i] = 1.f / resonanceQ(res);
		}

		float noteHz = kFreqC4 * std::exp2(key * (1.f / 12.f));
		sat.set(p.satCurve, oscVol / 63.f, noteHz, s.sampleTime);

		// FILTER BALANCE [Manual p.114]: "When the knob is set to the far left
		// position, you will hear Filter-1/Saturation exclusively, whereas
		// Filter-2 is blended into the mix as you rotate the knob towards the
		// center position. When the knob is set to the far right position, you
		// will hear Filter-2 exclusively, whereas Filter-1/Saturation is
		// blended into the mix as you rotate the knob towards the center."
		float b = bipolar(p.balance + wheel[MOD_BALANCE]);
		blendLeft = clampf(1.f + b, 0.f, 1.f);   // how much of Filter 2, left half
		blendRight = clampf(b, 0.f, 1.f);        // how much Filter 1 is bypassed
		mix2 = clampf(0.5f * (b + 1.f), 0.f, 1.f);
		mix1 = 1.f - mix2;

		// --- Amplifier and stereo ----------------------------------------------
		// VELOCITY VOLUME: at +63 the level is in proportion to the velocity
		// (est.).
		float velGain = 1.f - std::fabs(bipolar(p.velVolume)) * (p.velVolume >= 0.f ? 1.f - velocity : velocity);
		amp = level * velGain;
		float spreadAmount = clampf(p.unisonSpread / 127.f, 0.f, 1.f);
		float pan = bipolar(p.panorama) + bipolar(p.lfo2Pan) * lfo2 + spread * spreadAmount;
		// In SPLIT the two filters "can be spread in the panorama via the
		// UNISON Pan Spread parameter" [Manual p.238].
		float side = p.routing == ROUTE_SPLIT ? spreadAmount : 0.f;
		for (int i = 0; i < 2; i++) {
			float x = clampf(pan + (i == 0 ? -side : side), -1.f, 1.f);
			panL[i] = std::min(1.f, 1.f - x);
			panR[i] = std::min(1.f, 1.f + x);
		}
		routing = p.routing;
		mode[0] = p.mode[0];
		mode[1] = p.mode[1];
		sync = p.sync;
		subTriangle = p.subTriangle;
		noiseColor = p.noiseColor;
		punchGain = kPunchGain * clampf(p.punch / 127.f, 0.f, 1.f);
		fresh = false;
		wasSounding = true;
	}

	/** One sample, added to the two outputs. */
	void process(const Shared& s, float& left, float& right) {
		// --- Sources ------------------------------------------------------------
		float o1 = osc[0].process(dt[0], shape[0]);
		float n = needNoise ? noise.process(noiseColor, s.sampleTime) : 0.f;
		float dt2 = dt[1];
		if (fmDepth > 0.f) {
			// What oscillator 1 sends [Manual p.107-108]: POSTRI, "one-way FM
			// with a positive triangle"; TRI, "linear FM with a bipolar
			// triangle"; WAVE, its selected wave; NOISE, the noise generator.
			float source;
			switch (fmMode) {
				case FM_POSTRI: source = 0.5f * (triAt(osc[0].phase) + 1.f); break;
				case FM_TRI: source = triAt(osc[0].phase); break;
				case FM_WAVE: source = waveAt(fmTable, osc[0].phase); break;
				default: source = n; break;
			}
			dt2 = clampf(dt2 * (1.f + fmDepth * source), 0.f, 0.45f);
		}
		float o2 = (sync && osc[0].wrapped) ? osc[1].processSync(dt2, shape[1], osc[0].wrapAlpha, kSyncPhase)
			: osc[1].process(dt2, shape[1]);
		float o3 = osc3On ? osc[2].process(dt[2], shape[2]) : 0.f;
		float sb = sub.process(osc[0], subTriangle);
		// "The ring modulator multiplies the output of both oscillator 1 and 2"
		float ring = ringGain * o1 * o2;

		// --- Filters ------------------------------------------------------------
		g[0] += gStep[0];
		g[1] += gStep[1];
		filterEnv.process(s.filterEnv);
		float y1, y2 = 0.f;
		if (routing == ROUTE_SER4 || routing == ROUTE_SER6) {
			float x = gain[0] * o1 + gain[1] * o2 + gain[2] * o3 + subGain * sb + ring + noiseGain * n;
			float a = saturation.process(filter[0].process(x, g[0], k[0], mode[0], routing == ROUTE_SER6), sat);
			// Right of the centre Filter 2 hears less and less of Filter 1 and
			// more and more of the mixer; left of it, it is itself faded out.
			float f2 = filter[1].process(a + blendRight * (x - a), g[1], k[1], mode[1], false);
			y1 = a + blendLeft * (f2 - a);
		}
		else if (routing == ROUTE_PAR4) {
			// "In the parallel FILTER ROUTING operating modes PAR 4 and SPLIT,
			// it controls the balance of volume levels between the two filters
			// - or in actuality SATURATION and Filter-2."
			float x = gain[0] * o1 + gain[1] * o2 + gain[2] * o3 + subGain * sb + ring + noiseGain * n;
			float a = saturation.process(filter[0].process(x, g[0], k[0], mode[0], false), sat);
			y1 = mix1 * a + mix2 * filter[1].process(x, g[1], k[1], mode[1], false);
		}
		else {
			// SPLIT: "Oscillator 1 and the SubOscillator are routed to
			// Filter-1, whereas Oscillator 2 and the Noise Generator are
			// routed to Filter-2" [Manual p.40]. Oscillator 3, the twin of
			// oscillator 2, goes with it, and the ring modulator with
			// oscillator 1 (est.).
			float x1 = gain[0] * o1 + subGain * sb + ring;
			float x2 = gain[1] * o2 + gain[2] * o3 + noiseGain * n;
			y1 = mix1 * saturation.process(filter[0].process(x1, g[0], k[0], mode[0], false), sat);
			y2 = mix2 * filter[1].process(x2, g[1], k[1], mode[1], false);
		}

		// --- Amplifier ------------------------------------------------------------
		float env = ampEnv.process(s.ampEnv);
		punch *= s.punchDecay;
		float a = amp * env * (1.f + punchGain * punch);
		left += a * (y1 * panL[0] + y2 * panL[1]);
		right += a * (y1 * panR[0] + y2 * panR[1]);
		if (ampEnv.stage == Envelope::OFF)
			wasSounding = false;
	}
};

}  // namespace virusb
