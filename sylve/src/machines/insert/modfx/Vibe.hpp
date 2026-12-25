// The Shin-ei Uni-Vibe: a preamplifier, four phase-shift stages swept by four
// photocells around one incandescent lamp, a phase-shift oscillator that
// drives the lamp, and a mixer. Free of <rack.hpp> (see tests/ and
// tools/render.cpp).
//
//   IN 1 --22k--+
//   IN 2 --22k--+--47k to ground
//               |
//            preamp x4.25 ---------------------------- dry --100k--+
//               |                                                  +-- CHORUS --+
//            stage 1 (15 nF) - stage 2 (220 nF)                    |            |
//               - stage 3 (470 pF) - stage 4 (4.7 nF) -- wet -100k-+        VOLUME -- OUT
//                    ^     ^     ^     ^                  |                     |
//                   LDR   LDR   LDR   LDR                 +--47k--+-- VIBRATO --+
//                      \    \   /    /                           220k
//                          lamp  <-- driver <-- INTENSITY <-- LFO <-- SPEED (pedal)
//
// Sources, in ref/:
//   [Keen]  R.G. Keen, "The Technology of the Univibe", geofex.com, 1998-2010
//           (geofex_univtech.txt and the six schematics geofex_univibe1..6.gif).
//   [DAFx]  C. Darabundit, R. Wedelich, P. Bilbao, "Digital grey box model of
//           the Uni-Vibe effects pedal", DAFx-19 (dafx19_univibe.pdf).
// What neither gives is marked (est.).
//
// Voltages: Rack's audio is +/-5 V. Inside, the numbers are the volts of the
// circuit; kInputScale says how many of them a Rack volt makes.
#pragma once
#include "Common.hpp"

namespace vibe {

using namespace modfx;

static constexpr int kStages = 4;

// --- Phase stages ---------------------------------------------------------
// Phasing capacitors, in the order of the stages [Keen: "The correct values
// are 0.015uF, 0.22uF, 470pF, and 0.0047uF"; DAFx table 1].
static constexpr float kPhaseCap[kStages] = {15e-9f, 220e-9f, 470e-12f, 4.7e-9f};
// The capacitor that blocks the DC between the emitter and the photocell,
// 1 uF, and the resistor in series with the photocell, 4.7k [Keen, schematic
// of the phase stage: "1u", "4k7"; C_DC and R6 of DAFx].
static constexpr float kBlockCap = 1e-6f;
static constexpr float kSeriesR = 4.7e3f;
// Gains of the two halves of each phase splitter, measured: alpha from the
// emitter (not inverted), beta from the collector (inverted) [DAFx table 1].
static constexpr float kAlpha[kStages] = {1.01f, 0.98f, 0.97f, 0.95f};
static constexpr float kBeta[kStages] = {1.11f, 1.09f, 1.10f, 1.09f};
// The four photocells of the unit measured by [DAFx table 1]: the smallest
// and the largest resistance each one reached, in ohms.
static constexpr float kLdrMin[kStages] = {12.7e3f, 6.86e3f, 7.69e3f, 6.22e3f};
static constexpr float kLdrMax[kStages] = {2.79e6f, 2.59e6f, 3.32e6f, 4.16e6f};

/** Centre frequency of a stage for a photocell of `ldr` ohms [DAFx eq. 8]:
w0 = (1 / R') (C_DC + Cp) / (Cp C_DC), with R' = LDR + R6. It is the corner
of R' with the two capacitors in series; at that frequency the stage shifts
the phase by about 90 degrees. */
inline float stageCornerHz(int n, float ldr) {
	float series = kPhaseCap[n] * kBlockCap / (kPhaseCap[n] + kBlockCap);
	return 1.f / (2.f * kPi * (ldr + kSeriesR) * series);
}

// Each stage, with x its input and LP the first-order low-pass at w0
// [DAFx eq. 9]:
//   H = alpha ke w0 / (w0 + s) - beta (kc w0 + s) / (w0 + s)
//     = (alpha ke - beta kc + beta) LP - beta
// with kc = Cp / (Cp + C_DC) and ke = C_DC / (Cp + C_DC) [eq. 6, 7]. At low
// frequencies it is about +1, at high frequencies -beta: not quite an
// all-pass, the treble comes out 1.1 times louder at each stage.
inline float stageLowGain(int n) {
	float kc = kPhaseCap[n] / (kPhaseCap[n] + kBlockCap);
	float ke = kBlockCap / (kPhaseCap[n] + kBlockCap);
	return kAlpha[n] * ke - kBeta[n] * kc + kBeta[n];
}

// A phase stage clips beyond about 3.4 V peak on a 15 V supply [Keen, "the
// stage can handle a signal of about 3.4V peak"]. [DAFx 3.2.1] found the
// clipping asymmetric and modelled it with a biased tanh, without publishing
// the bias: 0.25 V here (est.).
static constexpr float kStageLimit = 3.4f;
static constexpr float kStageBias = 0.25f;

// --- Preamp and mixer ------------------------------------------------------
// The two inputs go through 22k each to a 47k to ground [Keen, preamp]. One
// plug: 47 / (22 + 47) = 0.681. Two plugs, each source holding its end of
// its 22k: each arrives through 22k onto 22k // 47k = 14.99k, 0.405.
static constexpr float kInputOne = 0.681f;
static constexpr float kInputTwo = 0.405f;
// The preamp is a discrete op-amp of gain 1 + 3.9k / 1.2k = 4.25 [Keen, text;
// his schematic prints 3.3k, which would give 3.75].
static constexpr float kPreampGain = 4.25f;
// Its 330 pF compensation capacitor dulls the treble [Keen, mods]; the corner
// is not derived there: 12 kHz (est.).
static constexpr float kPreampHighCut = 12000.f;
// The 1 uF coupling capacitors into 100k or more: 1 / (2 pi 100k 1u) = 1.6 Hz.
static constexpr float kCouplingHz = 1.6f;
// Mixer [Keen, output mixer]. CHORUS: dry and wet through 100k each to a
// node loaded by the 100k VOLUME pot: (dry + wet) / 2 * 100 / (50 + 100)
// = (dry + wet) / 3. VIBRATO: wet through 47k, 220k to ground, then the pot:
// 220 / 267 = 0.824, source 38.7k, times 100 / 138.7 = 0.721: 0.594 wet.
static constexpr float kChorusGain = 1.f / 3.f;
static constexpr float kVibratoGain = 0.594f;
// How many volts of the circuit a Rack volt makes (est.): 5 V of Rack are
// the 0.5 V peak of a hot guitar, which leaves the 7 dB of headroom that a
// guitar has under the 3.4 V of the phase stages. The output is multiplied
// back by the inverse.
static constexpr float kInputScale = 0.1f;

// --- Oscillator ------------------------------------------------------------
// A phase-shift oscillator: three 1 uF capacitors and two resistive legs,
// each 4.7k in series with one half of the 100k pedal pot, that half having
// 220k across it [Keen, LFO]. The frequency goes as 1 / R of a leg:
//   toe down:  R = 4.7k
//   heel down: R = 4.7k + 100k // 220k = 73.45k
// The fastest speed measured is 7.6 Hz [DAFx 2.1]; the slowest is then
// 7.6 * 4.7 / 73.45 = 0.486 Hz.
static constexpr float kLfoMaxHz = 7.6f;
static constexpr float kLegR = 4.7e3f;
static constexpr float kPedalPot = 100e3f;
static constexpr float kPedalShunt = 220e3f;
// The pedal pot is a log taper [Keen]: a tenth of its resistance at half
// travel (est., the usual "A" law), R = 100k (b^(1-x) - 1) / (b - 1), b = 81.
static constexpr float kPedalTaper = 81.f;
// With the heel right down the pedal opens the cancel switch and the lamp
// goes out [DAFx 2.1]: the last 2 % of the travel here (est.).
static constexpr float kCancelBelow = 0.02f;
// "The LFO amplitude goes up with increasing speed" [Keen], by how much is
// not said: from 0.8 to 1 (est.).
static constexpr float kLfoSlowAmplitude = 0.8f;

inline float pedalResistance(float pedal) {
	float x = clampf(pedal, 0.f, 1.f);
	float pot = kPedalPot * (std::pow(kPedalTaper, 1.f - x) - 1.f) / (kPedalTaper - 1.f);
	return kLegR + pot * kPedalShunt / (pot + kPedalShunt);
}
/** Speed of the oscillator for a pedal position, 0 heel down to 1 toe down. */
inline float lfoHz(float pedal) {
	return kLfoMaxHz * kLegR / pedalResistance(pedal);
}

// --- Lamp ------------------------------------------------------------------
// The driver idles the lamp "about halfway to normal brightness" and at full
// INTENSITY swings it "from almost dark to very bright" [Keen, lamp driver]:
// idle at half the full voltage, swing of half the full voltage.
static constexpr float kLampBias = 0.5f;
static constexpr float kLampSwing = 0.5f;
// A tungsten filament, by the usual rerating exponents of lamp makers: the
// power goes as V^1.6 (the resistance rises with temperature) and the light
// as V^3.4. With the heat lost by radiation, T^4, the temperature settles at
// T = V^0.4 (in units of the temperature at full voltage) and the light is
// T^8.5.
static constexpr float kLampPowerExp = 1.6f;
static constexpr float kLampLightExp = 8.5f;
// Thermal lag: dT/dt = (P - (T^4 - T0^4)) / tau. Around full brightness the
// lamp then answers in tau / 4 = 30 ms, at idle in 68 ms, slower still as it
// goes dark (est.: [Keen] gives a 28 V 40 mA bulb and says it averages the
// current more and more as the speed rises; [DAFx] calls it fast for a lamp).
static constexpr float kLampTau = 0.12f;
// The room, against a filament at about 2800 K.
static constexpr float kLampAmbient = 0.1f;

// --- Photocells --------------------------------------------------------------
// Cadmium sulphide: R = Rmin * L^-gamma, gamma 0.8 (est., typical 0.7 to
// 0.9), Rmin the smallest resistance of [DAFx table 1], reached at full
// light, and never more than the largest of that table (in parallel).
static constexpr float kLdrGamma = 0.8f;
// They are quick to conduct and slow to recover in the dark: "the LDRs
// having different turn-on and turn-off times" [DAFx 4.2]. The times are not
// published: 8 ms and 60 ms on the conductance (est.).
static constexpr float kLdrOnTau = 0.008f;
static constexpr float kLdrOffTau = 0.06f;

// VOLUME half way is 1 / 10 of the travel of an audio pot; a square law here
// (est.).
// The corners are recomputed every few samples: the photocells are slow.
static constexpr int kControlRate = 4;

struct Params {
	float volume = 0.72f;     // 0..1
	float intensity = 0.5f;   // 0..1
	float speed = 0.5f;       // the pedal: 0 heel down (cancel), 1 toe down
	bool vibrato = false;     // false CHORUS, true VIBRATO
	bool power = true;
};

struct Inputs {
	float in1 = 0.f, in2 = 0.f;
	bool in1On = true, in2On = false;
	float speedCv = 0.f;      // FOOT CONTROL: 10 V = the whole travel
	// What Rack needs and the hardware lacks: a second channel around the
	// same lamp.
	float inR = 0.f;
	bool rOn = false;
};

struct Outputs {
	float out = 0.f, outR = 0.f;
	float lamp = 0.f;         // what the eye sees of the lamp, 0..1
};

/** The audio path of one channel. */
struct Channel {
	OnePole preLoss, coupleIn, coupleOut;
	OnePole stage[kStages];

	void setSampleRate(float sr) {
		preLoss.set(kPreampHighCut, sr);
		coupleIn.set(kCouplingHz, sr);
		coupleOut.set(kCouplingHz, sr);
	}
	void clear() {
		preLoss.clear();
		coupleIn.clear();
		coupleOut.clear();
		for (OnePole& s : stage)
			s.clear();
	}
};

/** A transistor pair that clips a little sooner on one side. The offset it
makes is taken out, as the coupling capacitors do. */
inline float stageClip(float x) {
	static const float rest = std::tanh(kStageBias / kStageLimit);
	return kStageLimit * (std::tanh((x + kStageBias) / kStageLimit) - rest);
}

struct Engine {
	float sampleRate = 48000.f;
	Channel left, right;
	float lowGain[kStages];
	float G[kStages] = {};       // coefficient of each stage's low-pass
	// Oscillator, lamp, photocells
	float phase = 0.f;           // 0..1
	float lampTemp = kLampAmbient;
	float light = 0.f;           // 0..1
	float cell = 0.f;            // conductance of the cells, 0..1 of their maximum
	float lfoStep = 0.f;         // of the phase, per sample
	float ldr[kStages] = {};     // ohms
	float onCoef = 0.f, offCoef = 0.f;
	int controlPhase = 0;
	bool rightIdle = true;
	// Smoothed controls
	float sVolume = 0.f, sIntensity = 0.f, sMode = 0.f, sPower = 0.f;
	float smoothCoef = 0.f;

	Engine() {
		for (int n = 0; n < kStages; n++)
			lowGain[n] = stageLowGain(n);
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		left.setSampleRate(sampleRate);
		right.setSampleRate(sampleRate);
		onCoef = lagCoef(kLdrOnTau, sampleRate / kControlRate);
		offCoef = lagCoef(kLdrOffTau, sampleRate / kControlRate);
		smoothCoef = lagCoef(0.005f, sampleRate);
		controlPhase = 0;
		left.clear();
		right.clear();
		updateStages();
	}

	void reset() {
		left.clear();
		right.clear();
		rightIdle = true;
		phase = 0.f;
		lampTemp = kLampAmbient;
		light = 0.f;
		cell = 0.f;
		controlPhase = 0;
		updateStages();
	}

	/** Pedal position with the control voltage of FOOT CONTROL. */
	static float pedal(const Params& p, const Inputs& in) {
		return clampf(p.speed + 0.1f * sanitize(in.speedCv), 0.f, 1.f);
	}

	void updateStages() {
		for (int n = 0; n < kStages; n++) {
			ldr[n] = 1.f / (cell / kLdrMin[n] + 1.f / kLdrMax[n]);
			// Stage 3 turns above the audio band when the lamp is bright,
			// and above half of the lower sample rates: held under it.
			float hz = std::min(stageCornerHz(n, ldr[n]), 0.45f * sampleRate);
			float g = std::tan(kPi * hz / sampleRate);
			G[n] = g / (1.f + g);
		}
	}

	/** Oscillator, driver, lamp and photocells. Only the phase of the
	oscillator moves at each sample; the rest, which is slow, is computed
	every kControlRate samples. */
	void sweep(const Params& p, const Inputs& in) {
		phase += lfoStep;
		if (phase >= 1.f)
			phase -= 1.f;
		if (controlPhase++ % kControlRate)
			return;
		controlPhase = 1;
		float position = pedal(p, in);
		float hz = lfoHz(position);
		lfoStep = hz / sampleRate;
		bool lit = p.power && position >= kCancelBelow;
		float power = 0.f;
		if (lit) {
			float amplitude = kLfoSlowAmplitude + (1.f - kLfoSlowAmplitude) * hz / kLfoMaxHz;
			float volts = clampf(kLampBias + kLampSwing * sIntensity * amplitude * std::sin(2.f * kPi * phase), 0.f, 1.f);
			power = std::pow(volts, kLampPowerExp);
		}
		// Filament: heated by the electrical power, cooled by radiation.
		float t2 = lampTemp * lampTemp;
		float a2 = kLampAmbient * kLampAmbient;
		lampTemp += (power - (t2 * t2 - a2 * a2)) * kControlRate / (kLampTau * sampleRate);
		lampTemp = clampf(lampTemp, kLampAmbient, 1.2f);
		light = std::pow(lampTemp, kLampLightExp);
		// Photocells: all four see the same light.
		float target = std::pow(light, kLdrGamma);
		cell += (target > cell ? onCoef : offCoef) * (target - cell);
		updateStages();
	}

	/** `x`: volts at the base of the preamp. Returns the volts at the top of
	the VOLUME pot. */
	float channel(Channel& c, float x) {
		// Preamp: its gain, its dulled treble, the limits of its supply.
		float dry = stageClip(c.preLoss.lp(kPreampGain * c.coupleIn.hp(x)));
		float w = dry;
		for (int n = 0; n < kStages; n++) {
			float low = c.stage[n].lpG(w, G[n]);
			// The network, then the pair of transistors that buffers it.
			w = stageClip(lowGain[n] * low - kBeta[n] * w);
		}
		float chorus = kChorusGain * (dry + w);
		float vibrato = kVibratoGain * w;
		return c.coupleOut.hp(chorus + sMode * (vibrato - chorus));
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		float c = smoothCoef;
		float volume = clampf(p.volume, 0.f, 1.f);
		sVolume += c * (volume * volume - sVolume);
		sIntensity += c * (clampf(p.intensity, 0.f, 1.f) - sIntensity);
		sMode += c * ((p.vibrato ? 1.f : 0.f) - sMode);
		sPower += c * ((p.power ? 1.f : 0.f) - sPower);

		sweep(p, in);

		float mix = in.in1On && in.in2On ? kInputTwo : kInputOne;
		float x = mix * kInputScale * (sanitize(in.in1) + sanitize(in.in2));
		float gain = sPower * sVolume / kInputScale;
		float y = gain * channel(left, x);
		float yR = y;
		if (in.rOn) {
			yR = gain * channel(right, kInputOne * kInputScale * sanitize(in.inR));
			rightIdle = false;
		}
		else if (!rightIdle) {
			right.clear();
			rightIdle = true;
		}
		if (!std::isfinite(y) || !std::isfinite(yR)) {
			// Should never happen; if it does, start again from silence.
			left.clear();
			right.clear();
			y = yR = 0.f;
		}
		out.out = y;
		out.outR = yR;
		// The pilot lamp of the hardware only says that the power is on; here
		// it also follows the lamp inside (the eye is less sensitive than a
		// photocell to the top of the swing, hence the root).
		out.lamp = p.power ? 0.25f + 0.75f * clampf(std::sqrt(std::sqrt(light)), 0.f, 1.f) : 0.f;
	}
};

}  // namespace vibe
