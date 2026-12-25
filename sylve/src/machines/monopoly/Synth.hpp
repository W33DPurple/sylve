// The Korg Mono/Poly as one engine: four VCOs handed out by the key assigner,
// the EFFECTS section that ties them together (sync, cross modulation), the
// passive mixer, one filter and one amplifier with an envelope each, the two
// modulation generators and the wheels. One call of process() is one sample.
// Free of <rack.hpp>.
//
// Sources: see Voice.hpp ([SM], [OM], [DS33], [DS44]).
#pragma once
#include "Assigner.hpp"

namespace monopoly {

// ---------------------------------------------------------------------------
// Pitch (KLM-354)
// ---------------------------------------------------------------------------

// Each VCO sums its voltages on the op-amp of the SSM2033, 100k for one octave
// per volt [SM p.6, DS33 p.3]. A source that comes through R moves the pitch
// by 100k / R octaves per volt.
//
// MASTER TUNE and the TUNE of VCO 2, 3, 4: a 10k pot between the rails,
// through 100k over 1k, then 240k: +/-62 mV, +/-74 cents (calc). "+/-50 cents
// or more" [SM p.1].
static constexpr float kTuneCents = 74.f;
// DETUNE: a pot from +15 V to ground. It reaches VCO 4 through 100k over 1k
// and 510k, and VCO 2 through an inverter of gain 0.47 and the same network:
// +35 and -35 cents at 10 (calc). VCO 1 and VCO 3 do not move. [SM p.1]:
// "VCO4 (-35 ~ +35) when VCO2 is (+35 ~ -35)".
static constexpr float kDetuneCents = 35.f;
// PORTAMENTO: one gang of a 2M pot in front of the capacitor that holds each
// key voltage, 0.22 uF for VCO 1 and 2, 0.27 uF for VCO 3 and 4 [SM p.6]:
// an exponential glide whose time constant goes from 0 to 0.44 s and 0.54 s
// (calc). The four VCOs do not arrive together.
static constexpr float kPortamentoTau[kVcos] = {0.44f, 0.44f, 0.54f, 0.54f};

// ---------------------------------------------------------------------------
// Wheels (KLM-353)
// ---------------------------------------------------------------------------

// A wheel turns a 10k pot of 300 degrees over about 60 degrees (est.: the
// travel is not printed). BEND: the pot is between the rails, +/-3 V at the
// two stops; R12 100k into the INTENSITY pot VR2 10k, 1 / 11.
static constexpr float kBendVolts = 3.f / 11.f;
// MG1 wheel: the pot is fed by MG1 and returns to ground, a fifth of MG1 at
// the stop; R13 300k into VR3 100k, a quarter.
static constexpr float kMgWheelGain = 0.2f * 0.25f;
// Where the two buses go [SM p.6, p.8] (calc): PITCH through 55k (bend) and
// 100k (MG1), VCO1/SLAVE through 55k and 49.9k, VCF through R76 30k and R75
// 15k into the cutoff summer (R80 287k).
static constexpr float kBendPitch = 100.f / 55.f, kBendSlave = 100.f / 55.f;
static constexpr float kMgPitch = 1.f, kMgSlave = 100.f / 49.9f;
static constexpr float kBendVcf = 287.f / 30.f * kOctPerSummerVolt, kMgVcf = 287.f / 15.f * kOctPerSummerVolt;

// ---------------------------------------------------------------------------
// EFFECTS (KLM-354)
// ---------------------------------------------------------------------------

// FREQ MOD: the filter envelope (0 to 5 V) or MG1, through the INTENSITY pot
// and a follower, 100k into each slave: one octave per volt at 10 (calc).
static constexpr float kFreqModEgVolts = 5.f;
// X-MOD. The waveform selected on the master (2.5 V peak, after its coupling
// capacitor) goes through 6.8k (VCO 1) or 10k (VCO 3) to the X-MOD pot, 10k,
// and from its wiper through 47k over 47k and 47k into the pitch summer of
// each slave: exponential frequency modulation, not linear (the linear input
// of the chip is not used). With X-MOD at 10, in octaves per VCO unit of the
// master (calc): 2.09 for the three slaves of SINGLE, which load the pot
// together; in DOUBLE 2.70 for VCO 1 on VCO 2 and 2.19 for VCO 3 on VCO 4.
static constexpr float kXmodSingle = 2.09f, kXmodDouble12 = 2.70f, kXmodDouble34 = 2.19f;
// Where the VCOs restart with PHASE RESET (added for Rack): the middle of the
// sawtooth, where it crosses zero.
static constexpr float kResetPhase = 0.5f;

enum Waveform { WAVE_TRIANGLE, WAVE_SAW, WAVE_PWM, WAVE_PW };
enum EffectMode { FX_XMOD, FX_BOTH, FX_SYNC };
enum WheelDest { DEST_VCF, DEST_PITCH, DEST_SLAVE };
enum PwmSource { PWM_MG2, PWM_MG1, PWM_EG };
enum OutputSwitch { OUT_OFF, OUT_LOW, OUT_HIGH };

struct Params {
	// VCO bank
	int waveform[kVcos] = {WAVE_SAW, WAVE_SAW, WAVE_SAW, WAVE_SAW};
	int octave[kVcos] = {1, 1, 1, 1};  // 16', 8', 4', 2'
	float level[kVcos] = {1.f, 1.f, 1.f, 1.f};
	float tune[kVcos] = {};            // -1..1; [0] is not on the panel
	float noise = 0.f;
	// Pitch
	float masterTune = 0.f;            // -1..1
	float detune = 0.f, portamento = 0.f;
	int transpose = 1;                 // DOWN, NORMAL, UP
	// VCF and its envelope
	float cutoff = 1.f, resonance = 0.f, egIntensity = 0.f /* -1..1 */, kbdTrack = 0.f;
	float filterA = 0.f, filterD = 0.f, filterS = 1.f, filterR = 0.f;
	// VCA
	float ampA = 0.f, ampD = 0.f, ampS = 1.f, ampR = 0.f;
	bool multiple = true, autoDamp = true;
	// MG, PWM
	float mg1Freq = 0.5f, mg2Freq = 0.5f;
	int mg1Wave = MG_TRIANGLE;
	int pwmSource = PWM_MG1;
	float pwmIntensity = 0.f, pw = 0.5f;
	// EFFECTS
	bool effects = false, single = true;
	int effectMode = FX_SYNC;
	float xmod = 0.f, freqMod = 0.f;
	bool freqModEg = true;             // VCF EG, or MG1
	// Keys
	int keyMode = MODE_UNISON;
	bool hold = false;
	int arp = ARP_OFF, arpMode = ARP_UP, arpRange = ARP_1OCT;
	// Wheels, output
	float bend = 0.f /* -1..1 */, mgWheel = 0.f;
	float bendIntensity = 0.5f, mgIntensity = 0.5f;
	int bendDest = DEST_PITCH, mgDest = DEST_PITCH;
	float volume = 1.f;
	int output = OUT_HIGH;
	// Added for Rack
	bool phaseReset = false;
};

struct Inputs {
	// The keyboard: channels of V/OCT and GATE.
	int channels = 0;
	float pitch[kMaxKeys] = {};
	float gate[kMaxKeys] = {};
	// The rear panel.
	float cvIn = 0.f, trigIn = 0.f, fcmIn = 0.f, fmIn = 0.f, arpTrig = 0.f, portamento = 0.f;
	bool cvOn = false, trigOn = false, arpTrigOn = false, portamentoOn = false;
};

struct Outputs {
	float audio = 0.f, phones = 0.f, cv = 0.f, trig = 0.f;
	bool vcoLed[kVcos] = {};
	bool mg1Led = false, mg2Led = false;
};

/** A gate input: on above 2 V, off under 1 V. */
struct Schmitt {
	bool high = false;
	bool process(float v) {
		if (high ? v < 1.f : v >= 2.f)
			high = !high;
		return high;
	}
};

struct Engine {
	float sampleRate = 48000.f, sampleTime = 1.f / 48000.f;

	Assigner assigner;
	Vco vco[kVcos];
	// Octaves added to each VCO by the host (PushRack's analog drift). 0
	// here: as the replica.
	float drift[kVcos] = {};
	OnePole coupling[kVcos];
	float gateGain[kVcos] = {};
	float glide[kVcos] = {};
	Mixer mixer;
	Noise noise;
	Ssm2044 filter;
	Decimator decimator;
	Eg filterEg, ampEg;
	Mg1 mg1;
	Mg2 mg2;
	OnePole outHighpass;
	Schmitt keyGate[kMaxKeys], trigGate, arpGate, portaGate;
	float track = 0.f;   // the key voltage the filter follows
	float vcoHz[kVcos] = {};  // what each VCO was asked for, before cross modulation
	float cutoffNow = 0.f;    // the cutoff of the filter, in Hz
	int trigDip = 0;     // samples of TRIG OUT left low after a new attack
	bool lastGate = false;
	float glideKnob = -1.f, glideCoef[kVcos] = {1.f, 1.f, 1.f, 1.f};
	float gateOnCoef = 1.f, gateOffCoef = 1.f;

	// What is only worked out again when a knob moves.
	float mixKey[kVcos + 1] = {-1.f, -1.f, -1.f, -1.f, -1.f};
	bool mixOpen[kVcos] = {};
	float egKnob[6] = {-1.f, -1.f, -1.f, -1.f, -1.f, -1.f};
	float egCoef[6] = {};
	float noiseScale = 1.f;

	Engine() {
		setSampleRate(48000.f);
		reset();
	}

	void setSampleRate(float rate) {
		sampleRate = rate;
		sampleTime = 1.f / rate;
		for (OnePole& c : coupling)
			c.set(kCouplingHz, 2.f * rate);
		outHighpass.set(kOutputHighpassHz, rate);
		gateOnCoef = lagCoef(kGateOn, rate);
		gateOffCoef = lagCoef(kGateOff, rate);
		for (float& k : egKnob)
			k = -1.f;
		glideKnob = -1.f;
		// White noise keeps the same density whatever the rate.
		noiseScale = kNoiseSource * std::sqrt(2.f * rate / 96000.f);
	}

	void reset() {
		assigner.reset();
		for (int i = 0; i < kVcos; i++) {
			vco[i].reset(kStartPhase[i]);
			coupling[i].reset();
			gateGain[i] = 0.f;
			glide[i] = 0.f;
		}
		noise.reset();
		filter.reset();
		decimator.reset();
		filterEg.reset();
		ampEg.reset();
		mg1 = Mg1();
		mg2 = Mg2();
		outHighpass.reset();
		for (Schmitt& s : keyGate)
			s.high = false;
		trigGate.high = arpGate.high = portaGate.high = false;
		track = 0.f;
		trigDip = 0;
		lastGate = false;
		for (float& m : mixKey)
			m = -1.f;
	}

	/** lagCoef of an envelope time constant, kept until its knob moves. */
	float egCoefOf(int i, float knob, float potOhms) {
		if (knob != egKnob[i]) {
			egKnob[i] = knob;
			egCoef[i] = lagCoef(egTau(knob, potOhms), sampleRate);
		}
		return egCoef[i];
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		// --- Modulation generators -------------------------------------------
		float mg1Volts = mg1.process(mg1Hz(p.mg1Freq), p.mg1Wave, sampleTime);
		float mg2Volts;
		bool tick = mg2.process(mg2Hz(p.mg2Freq), sampleTime, mg2Volts);

		// --- Keys, arpeggiator --------------------------------------------------
		bool gates[kMaxKeys];
		float pitches[kMaxKeys];
		int channels = std::max(0, std::min(in.channels, kMaxKeys));
		for (int ch = 0; ch < kMaxKeys; ch++) {
			gates[ch] = keyGate[ch].process(ch < channels ? sane(in.gate[ch]) : 0.f);
			pitches[ch] = ch < channels ? sane(in.pitch[ch]) : 0.f;
		}
		AssignControl c;
		c.mode = p.keyMode;
		c.hold = p.hold;
		c.autoDamp = p.autoDamp;
		c.multiple = p.multiple;
		c.arp = p.arp;
		c.arpMode = p.arpMode;
		c.arpRange = p.arpRange;
		bool ext = arpGate.process(in.arpTrigOn ? sane(in.arpTrig) : 0.f);
		AssignEvents ev;
		assigner.process(c, channels, pitches, gates, tick, mg2.phase, in.arpTrigOn, ext, ev);
		if (ev.restartClock && !in.arpTrigOn)
			mg2.restart();

		// TRIG IN "overrides the internally generated VCO and EG triggering. In
		// effect, all VCOs are forced into their on status" [OM p.4].
		bool gate = ev.gate, trigger = ev.trigger;
		bool wasHigh = trigGate.high;
		bool trigHigh = trigGate.process(in.trigOn ? sane(in.trigIn) : 0.f);
		if (in.trigOn) {
			gate = trigHigh;
			trigger = trigHigh && !wasHigh;
		}

		// --- Envelopes ----------------------------------------------------------
		if (trigger) {
			filterEg.trigger();
			ampEg.trigger();
		}
		float filterEnv = filterEg.process(gate, egCoefOf(0, p.filterA, kAttackPotOhms),
			egCoefOf(1, p.filterD, kDecayPotOhms), egCoefOf(2, p.filterR, kDecayPotOhms), clampf(p.filterS, 0.f, 1.f));
		float ampEnv = ampEg.process(gate, egCoefOf(3, p.ampA, kAttackPotOhms),
			egCoefOf(4, p.ampD, kDecayPotOhms), egCoefOf(5, p.ampR, kDecayPotOhms), clampf(p.ampS, 0.f, 1.f));

		// --- Which VCOs sound -----------------------------------------------------
		bool open[kVcos];
		bool anyRestart = false;
		for (int i = 0; i < kVcos; i++) {
			open[i] = in.trigOn || assigner.slot[i].on;
			gateGain[i] += ((open[i] ? 1.f : 0.f) - gateGain[i]) * (open[i] ? gateOnCoef : gateOffCoef);
			bool restart = in.trigOn ? trigger : ev.restart[i];
			if (p.phaseReset && restart) {
				// The oscillator and what remembers its past: the charge of its
				// coupling capacitor.
				vco[i].reset(kResetPhase);
				coupling[i].reset();
				anyRestart = true;
			}
		}
		if (anyRestart)
			noise.reset();

		// The mixer: its gains change with the LEVEL knobs and with the gates.
		bool mixChanged = p.noise != mixKey[kVcos];
		for (int i = 0; i < kVcos; i++)
			mixChanged = mixChanged || p.level[i] != mixKey[i] || open[i] != mixOpen[i];
		if (mixChanged) {
			for (int i = 0; i < kVcos; i++) {
				mixKey[i] = p.level[i];
				mixOpen[i] = open[i];
			}
			mixKey[kVcos] = p.noise;
			mixer.set(p.level, p.noise, open);
		}

		// --- Pitch ------------------------------------------------------------------
		float transpose = (float) (p.transpose - 1);
		float bendBus = kBendVolts * clampf(p.bend, -1.f, 1.f) * clampf(p.bendIntensity, 0.f, 1.f);
		float mgBus = mg1Volts * kMgWheelGain * clampf(p.mgWheel, 0.f, 1.f) * clampf(p.mgIntensity, 0.f, 1.f);
		// Who is a slave: VCO 2, 3, 4 in SINGLE, VCO 2 and 4 in DOUBLE. With
		// EFFECTS off, VCO1/SLAVE VCO means VCO 1 alone and PITCH the four of
		// them; with EFFECTS on, the slaves and the masters [OM p.37, chart].
		bool slave[kVcos] = {false, p.effects, p.effects && p.single, p.effects};
		float freqMod = 0.f;
		if (p.effects)
			freqMod = clampf(p.freqMod, 0.f, 1.f) * (p.freqModEg ? kFreqModEgVolts * filterEnv : mg1Volts);
		// PORTAMENTO jack: a footswitch; with a cable in it, the glide only acts
		// while it is held [OM p.3].
		bool porta = !in.portamentoOn || portaGate.process(sane(in.portamento));
		if (p.portamento != glideKnob) {
			glideKnob = p.portamento;
			for (int i = 0; i < kVcos; i++)
				glideCoef[i] = lagCoef(kPortamentoTau[i] * clampf(p.portamento, 0.f, 1.f), sampleRate);
		}
		float fm = sane(in.fmIn);

		float freq[kVcos];
		for (int i = 0; i < kVcos; i++) {
			// CV IN "overrides the internally generated control voltages, and
			// forces all VCOs into a monophonic (unison) mode" [OM p.4].
			float target = (in.cvOn ? sane(in.cvIn) : assigner.pitchOf(i)) + transpose;
			glide[i] += (target - glide[i]) * (porta ? glideCoef[i] : 1.f);

			float cents = kUnitCents[i] + kTuneCents * clampf(p.masterTune, -1.f, 1.f);
			if (i > 0)
				cents += kTuneCents * clampf(p.tune[i], -1.f, 1.f);
			if (i == 1)
				cents -= kDetuneCents * clampf(p.detune, 0.f, 1.f);
			if (i == 3)
				cents += kDetuneCents * clampf(p.detune, 0.f, 1.f);

			float v = glide[i] + (float) (p.octave[i] - 1) + cents * (1.f / 1200.f) + fm;
			bool first = p.effects ? slave[i] : i == 0;  // touched by VCO1/SLAVE VCO
			bool all = p.effects ? !slave[i] : true;     // touched by PITCH
			if (p.bendDest == DEST_SLAVE && first)
				v += kBendSlave * bendBus;
			else if (p.bendDest == DEST_PITCH && all)
				v += kBendPitch * bendBus;
			if (p.mgDest == DEST_SLAVE && first)
				v += kMgSlave * mgBus;
			else if (p.mgDest == DEST_PITCH && all)
				v += kMgPitch * mgBus;
			if (slave[i])
				v += freqMod;
			v += drift[i];
			v += stretch(v);
			freq[i] = kFreqC4 * std::exp2(clampf(v, -10.f, 8.f));
			vcoHz[i] = freq[i];
		}

		// --- Pulse width -------------------------------------------------------------
		float pwDuty = kPwVoltsMax * clampf(p.pw, 0.f, 1.f) * 0.1f;
		float wiper;
		if (p.pwmSource == PWM_EG)
			wiper = kPwmFromEg * 5.f * filterEnv;
		else if (p.pwmSource == PWM_MG1)
			wiper = kPwmFromMg1 * (mg1Volts + 2.94f);
		else
			wiper = kPwmFromMg2 * mg2Volts;
		float pwmDuty = (kPwmRestVolts + kPwmGain * clampf(p.pwmIntensity, 0.f, 1.f) * wiper) * 0.1f;

		// --- Filter cutoff --------------------------------------------------------------
		float top = in.cvOn ? sane(in.cvIn) : assigner.highest();
		if (top > -50.f)
			track = top + transpose;
		float octaves = kCutoffRange * (clampf(p.cutoff, 0.f, 1.f) - 1.f)
			+ kKbdTrackMax * clampf(p.kbdTrack, 0.f, 1.f) * (track - kKbdPivot)
			+ kEgIntOctaves * clampf(p.egIntensity, -1.f, 1.f) * filterEnv
			+ kFcmOctPerVolt * sane(in.fcmIn);
		if (p.bendDest == DEST_VCF)
			octaves += kBendVcf * bendBus;
		if (p.mgDest == DEST_VCF)
			octaves += kMgVcf * mgBus;
		float osRate = 2.f * sampleRate;
		float fc = clampf(kCutoffTop * std::exp2(clampf(octaves, -16.f, 4.f)), 2.f, std::min(30000.f, 0.45f * osRate));
		cutoffNow = fc;
		float g = std::tan(kPi * fc / osRate);
		float k = filterFeedback(p.resonance);
		float makeup = 1.f + kResonanceMakeup * k;

		// --- Oscillators and filter, twice per sample --------------------------------------
		bool sync = p.effects && p.effectMode != FX_XMOD;
		bool cross = p.effects && p.effectMode != FX_SYNC;
		float depth = cross ? clampf(p.xmod, 0.f, 1.f) : 0.f;
		for (int half = 0; half < 2; half++) {
			float wave[kVcos] = {};
			Vco::Out o[kVcos] = {};
			float mix = 0.f;
			for (int i = 0; i < kVcos; i++) {
				// The master of this VCO: VCO 1, or VCO 3 for VCO 4 in DOUBLE.
				int master = (i == 3 && !p.single) ? 2 : 0;
				float f = freq[i];
				float syncAt = -1.f;
				if (slave[i]) {
					if (depth > 0.f) {
						float range = p.single ? kXmodSingle : (i == 1 ? kXmodDouble12 : kXmodDouble34);
						f *= std::exp2(clampf(depth * range * wave[master], -6.f, 6.f));
					}
					if (sync && o[master].wrapped)
						syncAt = o[master].wrapAt;
				}
				float duty = p.waveform[i] == WAVE_PWM ? pwmDuty : pwDuty;
				vco[i].process(f / osRate, duty, syncAt, o[i]);
				float raw = p.waveform[i] == WAVE_TRIANGLE ? o[i].tri : (p.waveform[i] == WAVE_SAW ? o[i].saw : o[i].pulse);
				wave[i] = coupling[i].highpass(raw);
				mix += mixer.gain[i] * gateGain[i] * wave[i];
			}
			if (mixer.noiseGain > 0.f)
				mix += mixer.noiseGain * noiseScale * noise.process();
			decimator.push(filter.process(mix * kMixToPin * makeup, g, k));
		}

		// --- Amplifier, output ----------------------------------------------------------------
		float y = std::tanh(decimator.out() * kVcaDrive) * ampEnv * kOutVolts;
		y = outHighpass.highpass(y) * clampf(p.volume, 0.f, 1.f);
		if (!std::isfinite(y)) {
			y = 0.f;
			filter.reset();
			decimator.reset();
			outHighpass.reset();
		}
		// PHONES is taken before the OUTPUT switch, which "does not affect the
		// headphone output" [OM p.36].
		out.phones = y;
		out.audio = p.output == OUT_HIGH ? y : (p.output == OUT_LOW ? y * kOutputLow : 0.f);

		// CV OUT is the voltage of VCO 1, transposed like it [SM p.7, OM p.4];
		// TRIG OUT "follows the SINGLE/MULTIPLE trigger switch": it drops for a
		// millisecond at each new attack under a held gate (est. for the
		// length).
		out.cv = assigner.pitchOf(0) + transpose;
		if (trigger && gate && lastGate)
			trigDip = (int) (0.001f * sampleRate);
		lastGate = gate;
		out.trig = (gate && trigDip <= 0) ? 10.f : 0.f;
		if (trigDip > 0)
			trigDip--;

		for (int i = 0; i < kVcos; i++)
			out.vcoLed[i] = open[i];
		out.mg1Led = mg1Volts > 0.f;
		out.mg2Led = mg2.phase < 0.5f;
	}

};

}  // namespace monopoly
