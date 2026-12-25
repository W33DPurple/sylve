// JP 8000: the patch and one voice. Free of <rack.hpp>.
//
// The signal path of a voice [Manual p.49, p.59 diagram]:
//
//   LFO 1 -+- ENV (A, D) --> pitch of OSC 1+2, pitch of OSC 2, or X-MOD DEPTH
//          |
//   OSC 1 ---------------------+
//     ^ X-MOD     | SYNC       +-- OSC BALANCE --> FILTER --> AMP --> (effects)
//   OSC 2 ---- or RING (1 x 2) +                     ^          ^
//                                             ENV (A, D, S, R) each, LFO 1
//
// The two oscillators run at 44.1 kHz (Osc.hpp) and reach the filter through
// the Bridge; the filter and the amplifier run at the rate of Rack.
#pragma once
#include "Bridge.hpp"
#include "Filter.hpp"
#include "Osc.hpp"

namespace jp8000 {

// LFO 1 & ENV DESTINATION [Manual p.58].
enum ModDest { DEST_OSC12, DEST_OSC2, DEST_XMOD, DEST_COUNT };
// AUTO/MANUAL of the amplifier [Manual p.62].
enum PanMode { PAN_OFF, PAN_AUTO, PAN_MANUAL, PAN_MODES };
// MONO: dark, lit red, lit orange [Manual p.70].
enum MonoMode { MONO_OFF, MONO_ON, MONO_LEGATO, MONO_MODES };
// The modes of the arpeggiator [Manual p.75]. The fifth, RPS, is not here.
enum ArpMode { ARP_UP, ARP_DOWN, ARP_UP_DOWN, ARP_RANDOM, ARP_MODES };
// The six plain beat patterns of the arpeggiator [Manual p.76].
enum ArpBeat { BEAT_4, BEAT_6, BEAT_8, BEAT_12, BEAT_16, BEAT_32, ARP_BEATS };

/** A sound: every parameter of the patch [Manual p.123-124, the parameter
address map], in the units the machine shows (0..127, or -64..+63 for the
bipolar ones), and what the module adds. The defaults are a blank panel: the
centre sawtooth of the Super Saw alone, the filter open, an organ envelope. */
struct Patch {
	// --- OSC 1 [Manual p.55-56] ----------------------------------------------
	int osc1Wave = W1_SUPER_SAW;
	float osc1Ctrl1 = 0.f, osc1Ctrl2 = 0.f;  // 0..127: what they are depends on the waveform

	// --- OSC 2 [Manual p.57-58] ----------------------------------------------
	int osc2Wave = W2_SAW;
	bool sync = false;
	int osc2Range = 0;       // -25 (-WIDE), -24..+24 semitones, +25 (+WIDE)
	float osc2Fine = 0.f;    // -50..+50
	float osc2Ctrl1 = 0.f, osc2Ctrl2 = 0.f;  // PULSE WIDTH and PWM DEPTH

	// --- OSC COMMON [Manual p.58-59] -----------------------------------------
	float oscBalance = -64.f;  // -64 (OSC 1) .. +63 (OSC 2)
	bool ring = false;
	float xmod = 0.f;          // 0..127
	int modDest = DEST_OSC12;
	float oscLfo1 = 0.f, oscEnv = 0.f;             // -64..+63
	float oscEnvAttack = 0.f, oscEnvDecay = 40.f;  // 0..127

	// --- FILTER [Manual p.59-61] ---------------------------------------------
	int filterType = FILTER_LPF;
	bool fourPoles = false;  // the -12dB/-24dB button
	float cutoff = 127.f, resonance = 0.f;
	float keyFollow = 0.f, filterLfo1 = 0.f, filterEnv = 0.f;  // -64..+63
	float filterA = 0.f, filterD = 64.f, filterS = 127.f, filterR = 20.f;

	// --- AMP [Manual p.62] ---------------------------------------------------
	float level = kLevelUnity;
	int panMode = PAN_OFF;
	float ampLfo1 = 0.f;     // -64..+63: tremolo, depth of the auto pan, or the pan itself
	float ampA = 0.f, ampD = 64.f, ampS = 127.f, ampR = 20.f;

	// --- LFO 1 and LFO 2 [Manual p.63, p.73] -----------------------------------
	int lfo1Wave = LFO_TRIANGLE;
	float lfo1Rate = 80.f, lfo1Fade = 0.f;
	float lfo2Rate = 90.f;
	float lfo2Pitch = 0.f, lfo2Filter = 0.f, lfo2Amp = 0.f;  // -64..+63, the three depths of DEPTH

	// --- TONE CONTROL, CHORUS, DELAY [Manual p.64-65] --------------------------
	float bass = 0.f, treble = 0.f;  // -64..+63
	int chorusType = 0;
	float chorusLevel = 0.f;
	int delayType = 0;
	float delayTime = 64.f, delayFeedback = 40.f, delayLevel = 0.f;

	// --- Keyboard [Manual p.68-73] ---------------------------------------------
	float bendUp = 2.f, bendDown = 2.f;  // semitones, 0..24
	bool portamento = false;
	float portamentoTime = 40.f;
	int mono = MONO_OFF;
	int oscShift = 0;                    // octaves, -2..+2
	// Velocity: the machine stores a width for every slider and knob [Manual
	// p.124]; the module keeps three of them.
	bool velocityOn = false;
	float velLevel = 0.f, velCutoff = 0.f, velEnv = 0.f;  // -127..+127

	// --- Arpeggiator [Manual p.75-76] --------------------------------------------
	bool arpOn = false;
	int arpMode = ARP_UP;
	int arpRange = 1;     // octaves, 1..4
	bool arpHold = false;
	float tempo = 120.f;  // beats per minute
	int arpBeat = BEAT_16;
	float arpGate = 50.f; // added for Rack: length of a note, per cent of a step

	// --- The machine -----------------------------------------------------------------
	float volume = kLevelUnity;
	bool phaseReset = false;  // added for Rack
};

/** What all the voices share. */
struct Shared {
	float sampleTime = 1.f / 48000.f;
	double step = kOscRate / 48000.0;  // samples of the oscillators per sample of Rack
	EnvRates filterEnv, ampEnv;
	float pitchAttack = 1.f, pitchDecay = 1.f;  // per control block
	float lfo1 = 0.f, lfo2 = 0.f;  // -1..1
	float lever = 0.f;             // the modulation lever, 0..1
	float bend = 0.f;              // semitones
};

/** The shape an oscillator starts in when PHASE RESET is on. */
inline int shapeOfWave1(int wave) {
	switch (wave) {
		case W1_SQUARE: return SHAPE_SQUARE;
		case W1_TRIANGLE: return SHAPE_TRIANGLE;
		case W1_TRIANGLE_MOD: return SHAPE_TRIANGLE_MOD;
		default: return SHAPE_SAW;
	}
}
inline int shapeOfWave2(int wave) {
	return wave == W2_SQUARE ? SHAPE_SQUARE : (wave == W2_TRIANGLE ? SHAPE_TRIANGLE : SHAPE_SAW);
}

struct Voice {
	// --- Sound sources and what shapes them ----------------------------------
	OscSection osc;
	OscControl oscControl;
	Bridge bridge;
	Filter filter;
	Envelope filterEnv, ampEnv;
	PitchEnvelope pitchEnv;
	Noise random;

	// --- The note ------------------------------------------------------------
	bool gate = false;
	bool started = false;      // has played since the last reset
	bool fresh = false;        // a note began: the control values are due now
	int wait = 0;              // samples until the next control block, counted from the note
	float velocity = kStandardVelocity;  // 0..127
	float pitchTarget = 0.f;   // volts
	float pitch = 0.f;         // after the portamento
	bool glide = false;
	float fade = 1.f;          // LFO 1 FADE, 0..1
	LagCoef portaLag;

	// --- Control values, computed every kControl samples ---------------------
	float g = 1.f, gStep = 0.f, k = 2.f;
	float amp = 0.f, ampStep = 0.f;
	int type = FILTER_LPF;
	bool fourPoles = false;
	bool wasSounding = false;  // the filter coefficient is that of this note

	void seed(uint32_t s) {
		random.seed(0x9E3779B9u * (s + 1));
		osc.seed(random);
	}

	void reset() {
		osc.osc1.pending = osc.osc2.pending = 0.f;
		osc.superSaw.clearFilter();
		osc.noise.clear();
		osc.feedback.clear();
		osc.last2 = 0.f;
		bridge.reset();
		filter.reset();
		filterEnv.reset();
		ampEnv.reset();
		pitchEnv.reset();
		gate = started = fresh = wasSounding = false;
	}

	bool active() const {
		return ampEnv.stage != Envelope::OFF;
	}

	/** A key goes down. `retrigger` restarts the envelopes (a legato note does
	not); `from` is the pitch the portamento starts at. */
	void noteOn(const Patch& p, float volts, float vel, bool retrigger, float from) {
		bool silent = !active();
		pitchTarget = volts;
		glide = p.portamento && p.portamentoTime > 0.f && started;
		pitch = glide ? from : volts;
		started = true;
		gate = true;
		fresh = true;
		if (!retrigger)
			return;
		velocity = vel;
		fade = 0.f;
		if (silent) {
			// Nothing of the note before is left: start from a clean slate.
			filter.reset();
			filterEnv.reset();
			osc.superSaw.clearFilter();
			osc.noise.clear();
			osc.feedback.clear();
		}
		if (p.phaseReset) {
			// Added for Rack: every note starts at the same point of every
			// wave, so that a bass repeats identically.
			osc.osc1.reset(startPhase(shapeOfWave1(p.osc1Wave)), silent);
			osc.osc2.reset(startPhase(shapeOfWave2(p.osc2Wave)), silent);
			osc.superSaw.startFixed();
			osc.noise.white.seed(0x2545F491u);
			if (silent) {
				osc.last2 = 0.f;
				bridge.reset();
			}
		}
		else {
			// "Each note trigger produces a random value for the phase input
			// of the oscillator" [Szabo]. The two other phase counters go on
			// from where they are (est.).
			osc.superSaw.start(random);
		}
		filterEnv.gateOn();
		ampEnv.gateOn();
		pitchEnv.gateOn();
	}

	void noteOff() {
		gate = false;
		filterEnv.gateOff();
		ampEnv.gateOff();
	}

	static double hertz(float semitones) {
		return (double) kFreqC4 * std::exp2((double) semitones * (1.0 / 12.0));
	}

	static double increment(double hz) {
		double inc = hz / kOscRate;
		return inc < 0.0 ? 0.0 : (inc > 0.45 ? 0.45 : inc);
	}

	/** A square, a sawtooth or a triangle from its two sliders. */
	static void setShape(ShapeControl& s, int shape, float ctrl1, float ctrl2, float lfo1) {
		if (shape == SHAPE_SQUARE)
			s.setSquare(pulseWidth(ctrl1, ctrl2, lfo1));
		else if (shape == SHAPE_SAW)
			s.setSaw(shapeOf(ctrl1, ctrl2, lfo1));
		else
			s.setTriangle(shapeOf(ctrl1, ctrl2, lfo1));
	}

	/** Everything that moves slower than the sound: pitches, shapes, levels,
	the filter frequency. Called every kControl samples, counted from the start
	of the note so that every note is cut into the same blocks. */
	void control(const Patch& p, const Shared& s) {
		float block = s.sampleTime * kControl;

		// --- Portamento ---------------------------------------------------------
		if (glide && p.portamento && p.portamentoTime > 0.f)
			pitch += portaLag.get(portamentoTau(p.portamentoTime), block) * (pitchTarget - pitch);
		else
			pitch = pitchTarget;

		// --- LFO 1 and the envelope of OSC COMMON ---------------------------------
		// FADE: "the time from when you press the key and the LFO 1 begins to
		// apply until the modulation reaches the amount specified" [Manual
		// p.63].
		float fadeTime = fadeSeconds(p.lfo1Fade);
		fade = fadeTime > 0.f ? std::min(1.f, fade + block / fadeTime) : 1.f;
		float lfo1 = s.lfo1 * fade;
		float env = pitchEnv.process(s.pitchAttack, s.pitchDecay);
		// LFO 1 DEPTH and ENV DEPTH go where LFO 1 & ENV DESTINATION sends
		// them: both oscillators, oscillator 2, or X-MOD DEPTH [Manual p.58].
		float bent = kLfoPitchSemitones * squareLaw(p.oscLfo1) * lfo1 + kEnvPitchSemitones * squareLaw(p.oscEnv) * env;
		float both = p.modDest == DEST_OSC12 ? bent : 0.f;
		float second = p.modDest == DEST_OSC2 ? bent : 0.f;
		float crossed = p.modDest == DEST_XMOD ? 127.f * (bipolar(p.oscLfo1) * lfo1 + bipolar(p.oscEnv) * env) : 0.f;

		// --- Pitch ----------------------------------------------------------------
		// The bender and LFO 2 (through the modulation lever) move both
		// oscillators [Manual p.72-73].
		float semis1 = 12.f * (pitch + (float) p.oscShift) + s.bend + kLfoPitchSemitones * squareLaw(p.lfo2Pitch) * s.lfo2 * s.lever + both;
		float semis2 = semis1 + second + osc2Semitones(p.osc2Range, p.osc2Fine);
		double hz1 = hertz(semis1);
		OscControl& c = oscControl;
		c.inc1 = increment(hz1);
		c.inc2 = increment(hertz(semis2));

		// --- Oscillator 1 -----------------------------------------------------------
		c.wave1 = p.osc1Wave;
		switch (p.osc1Wave) {
			case W1_SUPER_SAW:
				c.superSaw.set(hz1, p.osc1Ctrl1, p.osc1Ctrl2);
				break;
			case W1_TRIANGLE_MOD:
				c.shape1.setTriangleMod(triangleModGain(p.osc1Ctrl1, p.osc1Ctrl2, lfo1));
				break;
			case W1_NOISE: {
				double cutoff = hz1 * std::exp2((double) noiseCutoffSemitones(p.osc1Ctrl1) * (1.0 / 12.0));
				c.noiseG = (float) std::tan(3.14159265358979323846 * std::min(std::max(cutoff / kOscRate, 1e-5), 0.45));
				c.noiseK = NoiseOsc::damping(p.osc1Ctrl2);
				c.noiseNorm = NoiseOsc::level(c.noiseK);
				break;
			}
			case W1_FEEDBACK:
				// The sawtooth that excites the loop is a plain one.
				c.shape1.setSaw(0.3f);
				FeedbackOsc::tune(c.inc1, feedbackHarmonic(p.osc1Ctrl1), c.feedbackDelay, c.feedbackG);
				c.feedbackAmount = 0.95f * unit(p.osc1Ctrl2);
				break;
			default:
				setShape(c.shape1, shapeOfWave1(p.osc1Wave), p.osc1Ctrl1, p.osc1Ctrl2, lfo1);
				break;
		}

		// --- Oscillator 2 -----------------------------------------------------------
		// PULSE WIDTH and PWM DEPTH are what the panel calls its two sliders
		// [Service p.2]; the MIDI implementation calls them "OSC2 Control1" and
		// "OSC2 Control2" [Manual p.123]: with the sawtooth and the triangle
		// they are taken as SHAPE and LFO 1 DEPTH, as on oscillator 1 (est.).
		setShape(c.shape2, shapeOfWave2(p.osc2Wave), p.osc2Ctrl1, p.osc2Ctrl2, lfo1);
		c.sync = p.sync;
		c.ring = p.ring;
		c.xmod = xmodDepth(clampf(p.xmod + crossed, 0.f, 127.f));
		// OSC BALANCE: "In the center position, OSC 1 and OSC 2 will have the
		// same volume" [Manual p.58]. Both whole at the centre, one of them
		// fading on each side (est.).
		float balance = bipolar(p.oscBalance);
		c.gain1 = clampf(1.f - balance, 0.f, 1.f);
		c.gain2 = clampf(1.f + balance, 0.f, 1.f);

		// --- Filter -------------------------------------------------------------------
		float cutoff = p.cutoff;
		float envDepth = p.filterEnv;
		float level = p.level;
		if (p.velocityOn) {
			cutoff += velocityOffset(p.velCutoff, velocity);
			envDepth = clampf(envDepth + velocityOffset(p.velEnv, velocity), -64.f, 63.f);
			level = clampf(level + velocityOffset(p.velLevel, velocity), 0.f, 127.f);
		}
		cutoff += kFilterEnvSteps * bipolar(envDepth) * filterEnv.level;
		cutoff += kFilterLfoSteps * (bipolar(p.filterLfo1) * lfo1 + bipolar(p.lfo2Filter) * s.lfo2 * s.lever);
		// KEY FOLLOW turns round C4, 0 V [Manual p.61].
		cutoff += kCutoffStepsPerOctave * keyFollow(p.keyFollow) * (pitch + (float) p.oscShift);
		float target = filterG(cutoffHz(cutoff), s.sampleTime);
		if (fresh && !wasSounding)
			g = target;
		gStep = (target - g) / kControl;
		k = resonanceDamping(p.resonance);
		type = p.filterType;
		fourPoles = p.fourPoles;

		// --- Amplifier ------------------------------------------------------------------
		// LFO 1 DEPTH with AUTO/MANUAL dark: "LFO 1 [...] will cyclically modulate the
		// volume" [Manual p.62]; at the end of the knob the volume goes down to
		// nothing (est.). The amplifier depth of LFO 2 does the same through
		// the modulation lever.
		float gain = levelGain(level);
		if (p.panMode == PAN_OFF) {
			float d = bipolar(p.ampLfo1);
			gain *= 1.f - 0.5f * fade * (std::fabs(d) - d * s.lfo1);
		}
		float d2 = bipolar(p.lfo2Amp);
		gain *= 1.f - 0.5f * s.lever * (std::fabs(d2) - d2 * s.lfo2);
		if (fresh && !wasSounding)
			amp = gain;
		ampStep = (gain - amp) / kControl;

		fresh = false;
		wasSounding = true;
	}

	/** One sample at the rate of Rack. */
	float process(const Shared& s) {
		float x = bridge.process(s.step, [this]() { return osc.process(oscControl); });
		g += gStep;
		amp += ampStep;
		filterEnv.process(s.filterEnv);
		float y = filter.process(x, g, k, type, fourPoles);
		float env = ampEnv.process(s.ampEnv);
		if (ampEnv.stage == Envelope::OFF)
			wasSounding = false;
		return amp * env * y;
	}
};

}  // namespace jp8000
