// The Synthi AKS as a whole: its devices and its patchboard, and what the KS
// keyboard brings in. Free of <rack.hpp>. See Common.hpp for the sources.
//
// Each sample, every column takes the rows of the sample before through the
// pins (Matrix.hpp), then each device runs and writes its row: a patch may
// loop (an oscillator into its own frequency, [Handbook p.29]: "There are no
// forbidden combinations") and the loop takes one sample (est.).
//
// The KS keyboard [Handbook ch. IV]: the pitch voltage goes through input
// amplifier 1 to row 8, the dynamic voltage through input amplifier 2 to row
// 9, the trigger to the envelope shaper when the ENVELOPE SHAPER knob of the
// keyboard is at REALTIME. Here they come from Rack's V/OCT, GATE and VEL
// (added for Rack): the pitch is 0.32 V a Rack volt (one octave), the KS
// spread trimmer set, as the handbook tunes it, with one pin in row 8 and
// INPUT LEVEL 1 at 7 [Handbook p.51]; a second pin in that row flattens the
// pitch a little, as on the machine [Hinton]. The dynamic is "an inverted
// trapezoid" with no time controls [Handbook p.47]: VEL (0..10 V) to 2.5 V
// while the gate is held, 5 ms up, 50 ms down (est.). The sequencer of the KS
// (256 events) is not in this engine.
//
// Signal trigger [Handbook p.17]: with the channel 2 muting switch at
// TRIGGER, what reaches channel 2 starts the envelope shaper (over 1 V, again
// under 0.5 V; est.).
#pragma once
#include "Envelope.hpp"
#include "Filter.hpp"
#include "Matrix.hpp"
#include "Modules.hpp"
#include "Oscillators.hpp"

namespace synthi {

struct Params {
	// Oscillators: FREQUENCY, SHAPE and the LEVELs, dials 0..10.
	float osc1Freq = 6.0441f, osc1Shape = 5.f, osc1Sine = 0.f, osc1Ramp = 0.f;
	float osc2Freq = 6.0441f, osc2Shape = 5.f, osc2Square = 0.f, osc2Tri = 0.f;
	float osc3Freq = 5.f, osc3Shape = 5.f, osc3Square = 0.f, osc3Tri = 0.f;
	float noiseColour = 5.f, noiseLevel = 0.f;
	float filterFreq = 5.f, filterResponse = 0.f, filterLevel = 0.f;
	float envAttack = 0.f, envOn = 0.f, envDecay = 5.f, envOff = 10.f, envTrapezoid = 0.f, envSignal = 0.f;
	float ringLevel = 0.f;
	float reverbMix = 0.f, reverbLevel = 0.f;
	float input1 = 7.f, input2 = 0.f;
	float ch1Level = 0.f, ch1Filter = 5.f, ch1Pan = 5.f;
	float ch2Level = 0.f, ch2Filter = 5.f, ch2Pan = 5.f;
	int ch2Mode = 0;             // channel 2 muting switch: 0 SPEAKER, 1 MUTE, 2 TRIGGER
	float stickX = 0.f, stickY = 0.f;  // -1..1
	float stickRangeX = 5.f, stickRangeY = 5.f;
	bool attackButton = false;   // the ATTACK button by the joystick
	bool kbdRealtime = true;     // the keyboard's ENVELOPE SHAPER knob at REALTIME
	bool phaseReset = false;     // (added) each note starts the oscillators from 0
	bool pinTolerance = false;   // (added) the pins off by their tolerance
	bool pinLoading = true;      // (added) the rows sag under their pins
};

struct Inputs {
	float in1 = 0.f, in2 = 0.f;  // the line inputs (Rack volts)
	float voct = 0.f, gate = 0.f, vel = 10.f;
	bool voctOn = false, gateOn = false, velOn = false;
};

struct Outputs {
	float left = 0.f, right = 0.f;  // the signal outputs, Rack volts
	float ch1 = 0.f, ch2 = 0.f;     // the control outputs (rows 1 and 2)
	float scope = 0.f;              // the meter's input (column B)
	bool lamp = false;
};

// The KS spread trimmer: one red pin's load on row 8 at INPUT LEVEL 7.
inline float kbdSpread() {
	return 1.f + potOhms(7.f) / kPinOhms;
}
// The signal outputs at Rack level: 1 V of the machine (its 2 V p-p), panned to
// the middle (half of it each side), is 5 V.
static constexpr float kToRack = 10.f;

struct Engine {
	float sampleRate = 48000.f, sampleTime = 1.f / 48000.f;
	Matrix matrix;
	Osc1 osc1;
	OscPulseTri osc2, osc3;
	Noise noise;
	VcsFilter filter;
	EnvelopeShaper env;
	ReverbUnit reverb;
	OutputChannel ch[2];
	Pole outAc[2], dyn;
	float gOutAc = 0.f, gDynUp = 0.f, gDynDown = 0.f;
	float row[ROWS] = {}, col[COLS] = {};
	bool gateWas = false, signalArmed = true;

	Engine() {
		setSampleRate(48000.f);
	}
	void setSampleRate(float sr) {
		sampleRate = std::max(8000.f, sr);
		sampleTime = 1.f / sampleRate;
		noise.setSampleRate(sampleRate);
		filter.setSampleRate(sampleRate);
		reverb.setSampleRate(sampleRate);
		ch[0].setSampleRate(sampleRate);
		ch[1].setSampleRate(sampleRate);
		gOutAc = poleGainHz(10.f, sampleTime);  // the signal outputs are AC (est.)
		gDynUp = 1.f - std::exp(-sampleTime / 0.005f);
		gDynDown = 1.f - std::exp(-sampleTime / 0.05f);
		reset();
	}
	void reset() {
		osc1.reset(0.f);
		osc2.reset(0.37f);
		osc3.reset(0.71f);
		noise.reset();
		filter.reset();
		env.reset();
		if (!reverb.idle)
			reverb.clear();
		ch[0].reset();
		ch[1].reset();
		outAc[0] = outAc[1] = dyn = Pole();
		for (float& r : row)
			r = 0.f;
		for (float& c : col)
			c = 0.f;
		gateWas = false;
		signalArmed = true;
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		const float dt = sampleTime;
		matrix.setTolerance(p.pinTolerance);

		// --- keyboard
		bool gate = in.gateOn && in.gate >= 1.f;
		bool noteOn = gate && !gateWas;
		gateWas = gate;
		float dynTarget = gate ? 0.25f * clampf(in.velOn ? in.vel : 10.f, 0.f, 10.f) : 0.f;
		float dynV = dyn.low(dynTarget, dynTarget > dyn.y ? gDynUp : gDynDown);
		float kbdV = in.voctOn ? kOsc12VoltsPerOct * kbdSpread() * sanitize(in.voct, 10.f) : 0.f;
		if (p.phaseReset && noteOn) {
			osc1.reset(0.f);
			osc2.reset(0.f);
			osc3.reset(0.f);
			noise.reset();
			filter.reset();
			ch[0].reset();
			ch[1].reset();
			for (int r : {R_OSC1, R_OSC2, R_OSC3_SQ, R_OSC3_TRI, R_NOISE, R_FILTER, R_RING})
				row[r] = 0.f;
		}

		// --- the patchboard: the rows of the sample before into the columns
		float ohms[ROWS] = {};
		if (p.pinLoading) {
			ohms[R_OSC1] = potOhms(std::max(p.osc1Sine, p.osc1Ramp));
			ohms[R_OSC2] = potOhms(std::max(p.osc2Square, p.osc2Tri));
			ohms[R_OSC3_SQ] = potOhms(p.osc3Square);
			ohms[R_OSC3_TRI] = potOhms(p.osc3Tri);
			ohms[R_NOISE] = potOhms(p.noiseLevel);
			ohms[R_IN1] = potOhms(p.input1);
			ohms[R_IN2] = potOhms(p.input2);
			ohms[R_FILTER] = potOhms(p.filterLevel);
			ohms[R_ENV] = potOhms(p.envSignal);
			ohms[R_RING] = potOhms(p.ringLevel);
			ohms[R_REVERB] = potOhms(p.reverbLevel);
		}
		matrix.route(row, ohms, col);

		// --- envelope shaper (its trigger first: it is read below)
		bool sigTrig = false;
		if (p.ch2Mode == 2) {
			float v = std::fabs(col[C_CH2]);
			if (signalArmed && v > 1.f) {
				sigTrig = true;
				signalArmed = false;
			}
			else if (v < 0.5f)
				signalArmed = true;
		}
		bool envGate = p.attackButton || (p.kbdRealtime && gate);
		if (sigTrig)
			env.trigger();
		float trap = env.process(p.envAttack, p.envOn, p.envDecay, p.envOff, col[C_DECAY], envGate, dt);
		float envOut = softLimit(softLimit(col[C_ENV], 2.5f) * EnvelopeShaper::gainOf(trap) * p.envSignal / 10.f, 2.5f);

		// --- oscillators, noise
		osc1.process(osc12Hz(p.osc1Freq, col[C_OSC1]), p.osc1Shape, dt);
		float d2 = shapeDuty(p.osc2Shape), d3 = shapeDuty(p.osc3Shape);
		osc2.process(osc12Hz(p.osc2Freq, col[C_OSC2]), d2, dt);
		osc3.process(osc3Hz(p.osc3Freq, col[C_OSC3]), d3, dt);
		float nz = noise.process(p.noiseColour);

		// --- filter, ring modulator, reverberation
		float filt = filter.process(col[C_FILTER], filterHz(p.filterFreq, col[C_FILT_FREQ]), filterK(p.filterResponse));
		float ring = ringModulate(col[C_RING_A], col[C_RING_B]);
		float mix = reverbMix(p.reverbMix, col[C_REV_MIX]);
		float rev = 0.f;
		if (p.reverbLevel > 0.f && mix > 0.f)
			rev = (1.f - mix) * col[C_REVERB] + mix * reverb.wet(col[C_REVERB]);
		else {
			if (!reverb.idle)
				reverb.clear();
			rev = col[C_REVERB];
		}
		rev = softLimit(rev * p.reverbLevel / 10.f, 2.5f);

		// --- output channels
		float c1 = ch[0].process(col[C_CH1], p.ch1Level, p.ch1Filter, col[C_CH1_LEVEL]);
		float c2 = ch[1].process(col[C_CH2], p.ch2Level, p.ch2Filter, col[C_CH2_LEVEL]);

		// --- the rows for the next sample
		row[R_CH1] = c1;
		row[R_CH2] = c2;
		row[R_OSC1] = p.osc1Sine / 10.f * osc1.sine + p.osc1Ramp / 10.f * osc1.ramp;
		row[R_OSC2] = p.osc2Square / 10.f * osc2.square + p.osc2Tri / 10.f * triPeak(d2) * osc2.tri;
		row[R_OSC3_SQ] = p.osc3Square / 10.f * 2.f * osc3.square;
		row[R_OSC3_TRI] = p.osc3Tri / 10.f * 2.f * triPeak(d3) * osc3.tri;
		row[R_NOISE] = p.noiseLevel / 10.f * nz;
		row[R_IN1] = inputLevel(p.input1) * (kLineIn * sanitize(in.in1) + kbdV);
		row[R_IN2] = inputLevel(p.input2) * (kLineIn * sanitize(in.in2) + dynV);
		row[R_FILTER] = p.filterLevel / 10.f * filt;
		row[R_TRAPEZOID] = -kTrapezoidVolts * p.envTrapezoid / 10.f * trap;
		row[R_ENV] = envOut;
		row[R_RING] = p.ringLevel / 10.f * ring;
		row[R_REVERB] = rev;
		row[R_STICK_X] = 1.5f * clampf(p.stickX, -1.f, 1.f) * p.stickRangeX / 10.f;
		row[R_STICK_Y] = 1.5f * clampf(p.stickY, -1.f, 1.f) * p.stickRangeY / 10.f;

		// --- outputs: panned signal outputs (channel 2 muted unless SPEAKER),
		// unpanned control outputs, the meter
		float s2 = p.ch2Mode == 0 ? c2 : 0.f;
		float pan1 = clampf(p.ch1Pan, 0.f, 10.f) / 10.f, pan2 = clampf(p.ch2Pan, 0.f, 10.f) / 10.f;
		float l = (1.f - pan1) * c1 + (1.f - pan2) * s2;
		float r = pan1 * c1 + pan2 * s2;
		out.left = kToRack * softLimit(outAc[0].high(l, gOutAc), 1.25f * kSignalOutPeak);
		out.right = kToRack * softLimit(outAc[1].high(r, gOutAc), 1.25f * kSignalOutPeak);
		out.ch1 = c1;
		out.ch2 = c2;
		out.scope = col[C_METER];
		out.lamp = env.lamp();
	}
};

}  // namespace synthi
