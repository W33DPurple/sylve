#pragma once
// RACINE: the filters a body goes through, borrowed from the replicas. Pure
// C++17, no Rack header.
//
// None of these is rewritten: each adapter holds the filter of a replica's
// engine (the struct its engine runs, from the engine header copied into
// src/machines/<name>/, not edited) and feeds it the way that engine does: at
// the rate the engine runs it, with the same law from the knob to the
// coefficient, the input put on the scale of the circuit and the output
// brought back to Rack volts. What is RACINE's: the cutoff comes in hertz
// (the body computes it from Cutoff, Env Amt, the envelope and the keyboard),
// the resonance as the knob 0..1, and the signal as Rack volts (+/-5 V
// nominal) in and out, so that any of them can follow any source.
//
//   DIODE     tb303::DiodeLadder   (tb303/Voice.hpp) at 4x, the 303's feedback
//             law and loop high-passes, its gain given back as in the voice
//   LADDER    modeld::Ladder       (minimoog/Voice.hpp) at 4x, EMPHASIS law,
//             input over 2 Vt from the mixer node, the voice's output gain
//   MS-20     ms20::Korg35         (ms20/Ms20.hpp) at 4x, the low-pass cell
//             with its diode-limited amplifier, PEAK law, warped tan
//   POLIVOKS  polivcf::Engine      (racine/polivoks, a copy of POLIVOKSVCF's
//             dsp) whole: its own oversampler; the cutoff through its exact
//             1 V/oct input
//   SEM       sem::Svf             (sem/Sem.hpp) at the host rate, as the SEM
//             engine runs it, RESONANCE law and its residual damping
//   CMOS      wasp::Filter         (wasp/Circuit.hpp) at 4x, the circuit solved
//             at every step, bias current from the cutoff, Q pot, warp
// (2026-11-02) Eight more, reached with Shift on the filter row of the pads:
//   JUPITER   jupiter8::Ir3109     (jupiter8/Voice.hpp) at 4x, its four stages
//             and the BA662 of its resonance (throughPnp law, kResMax), the
//             24 dB output less its coupling capacitor
//   PROPHET   prophet5::Cem3320    (prophet5/Voice.hpp) at 4x, resLoop and
//             resLimit from the RESONANCE volts, read at its buffer
//   POLYSIX   p6::Ssm2044          (polysix/Voice.hpp) at the host rate, as the
//             Polysix runs it, filterFeedback law, the sawtooth as its 1
//   ODYSSEY   odyssey::Arp4075     (odyssey/Filters.hpp) at 4x, Runge-Kutta,
//             fed as its mixer feeds it (a sawtooth is millivolts at pin 1),
//             cutoff4075 ceiling, resonanceFractionII law
//   LOPASS G  easel::LoPassGate    (easel/LoPassGate.hpp) at 4x: the cutoff
//             becomes the light of its vactrol (the resistance that gives that
//             corner, measured: f * Rf = 1.03e8), so the contour opens it with
//             the lamp's lag and it closes slowly; Reso over half = COMBO
//             (it also closes the level, the "bongo")
//   FORMANT   ps3100::Resonators   (ps3100/Total.hpp) at the host rate: its
//             high-pass and three band-pass cells, wet only; the cutoff is the
//             first peak, Reso spreads the other two from "oo" to "ee"
//   HP 24     lead2::Filter HP24   (nordlead/Voice.hpp) at the host rate, its
//             resonanceQ law, on its scale (a sawtooth a quarter of its ceiling)
//   BANDPASS  lead2::Filter BP     the same, its band-pass
// HP 24, BANDPASS and FORMANT take the bottom away: the SUB is what keeps it.
// The 4x filters are fed by straight lines between the host samples and
// brought back by the eighth-order Butterworth of the Minimoog engine
// (modeld::Decimator), as the MS-20 and the Minimoog engines do.
#include "Params.hpp"
#include <limits>
#include "../tb303/Voice.hpp"
#include "../minimoog/ModelD.hpp"
#include "../ms20/Ms20.hpp"
#include "../sem/Sem.hpp"
#include "../wasp/Voice.hpp"
#include "../jupiter8/Voice.hpp"
#include "../prophet5/Voice.hpp"
#include "../polysix/Voice.hpp"
#include "../odyssey/Filters.hpp"
#include "../easel/LoPassGate.hpp"
#include "../ps3100/Total.hpp"
#include "../nordlead/Voice.hpp"
#include "polivoks/Panel.hpp"
#include "ExtraFilters.hpp"  // (corrfiltres) SYNTHI, the clean cells, NOTCH, the combs, VOWEL, MORPH
#include "belgrad/Belgrad.hpp"  // (r1) BELGRAD: the replica's DSP, copied as it is
#include "../../core/Analog.hpp"
#include "../../core/Halfband.hpp"

namespace racine {

/// How many internal samples per host sample the circuits want (they run at
/// 176 kHz or more in their engines).
inline int oversamplingFor(float sr) { return sr < 60000.f ? 4 : (sr < 120000.f ? 2 : 1); }

// --- TB-303 diode ladder ------------------------------------------------------------
struct DiodeFilter {
	tb303::DiodeLadder ladder;
	tb303::OnePole preHighpass;
	int os = 4;
	float rate = 192000.f;

	void setSampleRate(float sr) {
		os = oversamplingFor(sr);
		rate = sr * os;
		ladder.setSampleRate(rate);
		preHighpass.set(44.486f, rate);
		reset();
	}
	void reset() {
		ladder.reset();
		preHighpass.reset();
	}
	/// The resonance as the 303's feedback hears it (tb303::Voice::process).
	static float feedback(float knob) { return (1.f - std::exp(-3.f * clampf(knob, 0.f, 1.f))) * 1.0523957f; }
	/// One internal sample: x in units of the 303's VCO (1 = its peak).
	float step(float x, float k) { return ladder.process(preHighpass.highpass(x), k); }
};

// --- Minimoog ladder ----------------------------------------------------------------
struct LadderFilter {
	modeld::Ladder ladder;
	float rate = 192000.f, maxCutoff = 19000.f;
	/// Rack volts to the voltage at the mixer node: one sawtooth at full volume
	/// (+/-5 V on the taps of the replica) is 1.75 V of the oscillator board
	/// through the 33k of the mixer into the 470 ohm of the node.
	static constexpr float kNode = (modeld::kSawPeak / 5.f) * modeld::kNodeOhm / (modeld::kOscMixOhm + modeld::kNodeOhm);
	void setSampleRate(float sr, int os) {
		rate = sr * os;
		maxCutoff = std::min(modeld::kCutoffMaxHz, modeld::Ladder::kMaxCutoffPerRate * rate);
		reset();
	}
	void reset() { ladder.reset(); }
	float step(float volts, float hz, float k) {
		float x = volts * kNode / modeld::kTwoVt;
		float fc = clampf(hz, modeld::kCutoffMinHz, maxCutoff);
		return ladder.process(x, k, 2.f * modeld::kPi * fc / rate) * modeld::kOutputGain;
	}
};

// --- MS-20 KORG35 -------------------------------------------------------------------
struct Ms20Filter {
	ms20::Korg35 cell;
	float rate = 192000.f;
	/// The low-pass of the MS-20 is fed by the high-pass: the mixer through
	/// 20k over 47 ohm, the amplifier of that cell (58.4), then 2.2k over 47 ohm.
	/// One VCO at full level is 2.5 V at the mixer; +/-5 V here is one VCO.
	static constexpr float kAmp = 1.f + ms20::kAmpRf / ms20::kAmpRg;
	static constexpr float kIn = 0.5f * ms20::kHpfInput * kAmp * ms20::kLpfInput;
	void setSampleRate(float sr, int os) {
		rate = sr * os;
		reset();
	}
	void reset() { cell.reset(); }
	float step(float volts, float hz, float peak) {
		float t = ms20::Engine::warp(std::min(hz, 0.2f * rate) / rate);
		float a = cell.step(t, peak, volts * kIn, 0.f);
		// Back to the volts that went in, at the pass band.
		return a / (kAmp * kIn);
	}
};

// --- Polivoks -----------------------------------------------------------------------
struct PolivoksFilter {
	polivcf::Engine engine;
	polivcf::Params p;
	/// The cutoff the converter gives at the middle of its pot and no voltage:
	/// the 1 V/oct input takes it to the frequency asked for.
	double centreHz = 1000.0;
	void setSampleRate(float sr) {
		engine.setSampleRate(sr);
		p = polivcf::Params();
		p.cutoff = 0.5f;
		p.inLevel = 1.f;
		polivcf::Inputs none;
		centreHz = engine.cutoffFor(p, none);
		reset();
	}
	void reset() { engine.reset(); }
	float process(float volts, float hz, float reso) {
		p.resonance = clampf(reso, 0.f, 1.f);
		polivcf::Inputs in;
		in.in = volts;
		in.voct = static_cast<float>(std::log2(std::max(hz, 5.f) / centreHz));
		// The core inverts the low-pass and DA1B inverts it back [Sch].
		return engine.process(p, in);
	}
};

// --- SEM state-variable ---------------------------------------------------------------
struct SemFilter {
	sem::Svf svf;
	float sampleTime = 1.f / 48000.f, sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		sampleTime = 1.f / rate;
		reset();
	}
	void reset() { svf.reset(); }
	float process(float volts, float hz, float reso) {
		float damping = sem::resonanceDamping(reso) + sem::kResidualDamping;
		float f = clampf(hz, 0.5f, std::min(sem::kVcfMaxHz, 0.45f * sr));
		// The summer A12 inverts; the low-pass is read at its follower.
		svf.step(std::tan(sem::kPi * f * sampleTime), damping, -volts);
		return -svf.lp;
	}
};

// --- Wasp CMOS --------------------------------------------------------------------
struct CmosFilter {
	float qAt = -1.f, hzAt = -1.f;
	double warp = 1., amps = 0.;
	wasp::Filter filter;
	float rate = 192000.f, dc = 0.f, dcCoef = 0.f;
	static constexpr double kBus = 1. / 150e3;  // one sawtooth into the mixing node
	void setSampleRate(float sr, int os) {
		rate = sr * os;
		filter.setSampleRate(rate);
		filter.setBus(kBus);
		dcCoef = 1.f - std::exp(-2.f * 3.14159265f * 5.f / rate);
		restOk = false;
		reset();
		rest = filter;  // (r4, live) the rest, once a rate
		restOk = true;
	}
	/// (r4, live) The rest is the same every time for a rate (settle() runs
	/// 30 ms of the circuit from fixed voltages: 0.94 ms of CPU at 2x): it is
	/// computed once in setSampleRate() and copied, to the bit. FORÊT resets
	/// its filters at each change of filter type (a scene, a lock): every
	/// scene of a kit with two filter types cost about 2 ms in one sample.
	wasp::Filter rest;
	bool restOk = false;
	void reset() {
		qAt = hzAt = -1.f;
		if (restOk)
			filter = rest;
		else {
			filter.setQ(0.f);
			filter.settle(wasp::kLogicHigh * 0.5f);
		}
		dc = static_cast<float>(filter.l);
	}
	/// The bias current of each CA3080 for a cutoff (wasp::filterHz backwards).
	static double ampsFor(float hz) {
		double a = static_cast<double>(hz) * 2. * 3.14159265358979 * wasp::kIntegratorCap * wasp::kOtaVolts / wasp::kOtaInput;
		return std::min(a, static_cast<double>(wasp::kFilterAmpsMax));
	}
	float step(float volts, float hz, float q) {
		// Same controls throughout the oversampled steps.
		if (q != qAt || qAt < 0.f) {
			filter.setQ(q);
			qAt = q;
		}
		if (hz != hzAt || hzAt < 0.f) {
			double x = 3.14159265358979 * hz / rate;
			warp = x > 1e-4 ? std::tan(std::min(x, 1.4)) / x : 1.;
			amps = ampsFor(hz);
			hzAt = hz;
		}
		// A CMOS sawtooth swings between the rails: +/-5 V here is 0..5 V there.
		filter.process(wasp::kLogicHigh * 0.5 + 0.5 * volts, amps, warp);
		if (!filter.finite())
			reset();
		float l = static_cast<float>(filter.l);
		dc += dcCoef * (l - dc);
		return (l - dc) * 4.f;
	}
};

// --- Jupiter-8 IR3109 -------------------------------------------------------------
struct JupiterFilter {
	jupiter8::Ir3109 chip;
	float rate = 192000.f, dcK = 0.f;
	void setSampleRate(float sr, int os) {
		rate = sr * os;
		// The coupling capacitors of the resonance, 3 Hz (jupiter8::Engine).
		dcK = 1.f - std::exp(-2.f * jupiter8::kPi * 3.f / rate);
		reset();
	}
	void reset() { chip.reset(); }
	/// `volts`: a sawtooth of the Jupiter is 10 V peak to peak, +/-5 V here.
	float step(float volts, float hz, float reso) {
		float fc = std::min(hz, std::min(jupiter8::kCutoffMaxHz, 0.45f * rate));
		float g = std::tan(jupiter8::kPi * fc / rate);
		chip.process(volts, g, jupiter8::kResMax * jupiter8::throughPnp(reso), dcK);
		// SLOPE 24 dB: the fourth stage less what its coupling capacitor holds,
		// brought back from the 68/150 at the first stage.
		return (chip.out4 - chip.fbDc) / jupiter8::kStageInput;
	}
};

// --- Prophet-5 CEM3320 ------------------------------------------------------------
struct ProphetFilter {
	prophet5::Cem3320 chip;
	float rate = 192000.f;
	/// Volts at the first stage for +/-5 V: a sawtooth of the mixer at 10
	/// leaves its amplifier a little under the 5.7 V where the cells bend (est.).
	static constexpr float kIn = 0.6f;
	void setSampleRate(float sr, int os) {
		rate = sr * os;
		reset();
	}
	void reset() { chip.reset(); }
	float step(float volts, float hz, float reso) {
		float v = 10.f * clampf(reso, 0.f, 1.f);  // FILT RESONANCE CV, 0 to 10 V
		float fc = clampf(hz, 1.f, std::min(prophet5::kPoleHzMax, 0.45f * rate));
		float y = chip.process(volts * kIn, fc, prophet5::resLoop(v), prophet5::resLimit(v), rate);
		return y / (prophet5::kBufferGain * kIn);
	}
};

// --- Polysix SSM2044 -----------------------------------------------------------------
struct PolysixFilter {
	p6::Ssm2044 chip;
	float sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		reset();
	}
	void reset() { chip.reset(); }
	/// The Polysix's sawtooth is the 1 of the chip's scale: +/-5 V here.
	float process(float volts, float hz, float reso) {
		float fc = clampf(hz, 5.f, 0.45f * sr);
		return 5.f * chip.process(0.2f * volts, std::tan(p6::kPi * fc / sr), p6::filterFeedback(reso));
	}
};

// --- Odyssey ARP 4075 -----------------------------------------------------------------
struct OdysseyFilter {
	odyssey::Arp4075 chip;
	float rate = 192000.f;
	/// A sawtooth through a mixer slider at the top: 2.6 V of the oscillator
	/// over 3.3k / 683k, 12.7 mV at pin 1 (odyssey::mixSlider) for +/-5 V here.
	static constexpr float kIn = 0.5f * 7.5f * 3.3f / 4.7f * 3.3e3f / 683.3e3f / 5.f;
	/// The small-signal gain of the input pair and the first stage.
	static constexpr float kGain = odyssey::k75InputVolts / odyssey::kTwoVt;
	void setSampleRate(float sr, int os) {
		rate = sr * os;
		chip.setSampleRate(rate);
		reset();
	}
	void reset() { chip.reset(); }
	float step(float volts, float hz, float reso) {
		float fc = std::min(odyssey::cutoff4075(std::max(hz, 1.f)), odyssey::kMaxCutoffPerRate * rate);
		float y = chip.process(volts * kIn, 2.f * odyssey::kPi * fc / rate, odyssey::resonanceFractionII(reso));
		return y / (kGain * kIn);
	}
};

// --- Easel low pass gate ---------------------------------------------------------------
struct LpgFilter {
	easel::LoPassGate gate;
	float rate = 192000.f;
	/// The light of the vactrol for each of 256 steps and the log of the
	/// resistance it gives, to find the light a cutoff asks for (built once).
	static constexpr int kSteps = 256;
	float logOhms[kSteps];
	/// The corner of the gate against its resistance, measured on the model in
	/// the LOPASS position: f Rf = 1.03e8 from 40 Hz to 25 kHz.
	static constexpr double kHzOhms = 1.03e8;
	LpgFilter() {
		for (int i = 0; i < kSteps; i++)
			logOhms[i] = static_cast<float>(std::log(easel::LoPassGate::resistance(10.0 * i / (kSteps - 1))));
	}
	void setSampleRate(float sr, int os) {
		rate = sr * os;
		reset();
	}
	void reset() { gate = easel::LoPassGate(); }
	/// The light that gives `hz` (the resistance falls as the light rises).
	float lightFor(float hz) const {
		float want = static_cast<float>(std::log(kHzOhms / std::max(hz, 1.f)));
		if (want >= logOhms[0])
			return 0.f;
		int lo = 0, hi = kSteps - 1;
		if (want <= logOhms[hi])
			return 1.f;
		while (hi - lo > 1) {
			int mid = (lo + hi) / 2;
			(logOhms[mid] > want ? lo : hi) = mid;
		}
		float f = (logOhms[lo] - want) / (logOhms[lo] - logOhms[hi]);
		return (lo + f) / (kSteps - 1);
	}
	float step(float volts, float light, float reso) {
		return gate.step(volts, light, reso >= 0.5f ? easel::GATE_COMBO : easel::GATE_LOPASS, rate);
	}
};

// --- PS-3100 resonators ------------------------------------------------------------------
struct FormantFilter {
	ps3100::Resonators reso;
	float sr = 48000.f;
	/// The two upper peaks against the first, for Reso 0 ("oo") and 1 ("ee")
	/// (est., the ratios of the formants of those vowels).
	static constexpr float kLow[2] = {1.6f, 3.2f}, kHigh[2] = {5.f, 7.5f};
	void setSampleRate(float rate) {
		sr = rate;
		reso.setSampleRate(rate);
		reset();
	}
	void reset() { reso.reset(); }
	float process(float volts, float hz, float spread) {
		spread = clampf(spread, 0.f, 1.f);
		float target[3];
		float first = clampf(hz, 60.f, 6000.f);
		for (int i = 0; i < 3; i++) {
			float r = i == 0 ? 1.f : kLow[i - 1] + (kHigh[i - 1] - kLow[i - 1]) * spread;
			// The volts on each converter that put its peak there.
			target[i] = std::log2(first * r / ps3100::kResoLowHz) / ps3100::kResoOctPerVolt;
		}
		// INTENSITY at the top: the three peaks alone.
		return reso.process(volts, target, 1.f);
	}
};

// --- Nord Lead 2 high-pass and band-pass ---------------------------------------------------
struct LeadFilter {
	lead2::Filter filter;
	float sr = 48000.f;
	float lastReso = -1.f, q = lead2::kQMin;
	void setSampleRate(float rate) {
		sr = rate;
		reset();
	}
	void reset() { filter.reset(); }
	float process(float volts, float hz, float reso, int type) {
		// The cutoff can move every sample while the Q control stands still.
		if (reso != lastReso) {
			lastReso = reso;
			q = lead2::resonanceQ(reso);
		}
		filter.set(type, clampf(hz, 20.f, 0.45f * sr), q, sr);
		// One oscillator is a quarter of the ceiling (lead2::kFilterLevel).
		float drive = lead2::kFilterLevel / 5.f * lead2::resonanceGain(type, reso);
		return filter.process(volts * drive) * (5.f / lead2::kFilterLevel);
	}
};

/// One of the fourteen, chosen by the Filter control; only the one chosen runs.
/// (r1) BELGRAD: one channel of the Belgrad replica (belgrad::Channel, at its
/// own 2x), in LB (its lowpass and a band-pass peak, half an octave apart:
/// the two-peak voice of the module), the cutoff as its FREQ, RESO its RESO.
struct BelgradFilter {
	belgrad::Channel ch;
	belgrad::Controls c;
	belgrad::Inputs in;
	belgrad::Outputs out;
	BelgradFilter() {
		c.mode = belgrad::MODE_LB;
		c.span = 0.3f;
	}
	void setSampleRate(float rate) { ch.setSampleRate(rate); }
	void reset() { ch.reset(); }
	float process(float x, float hz, float reso) {
		c.freq = clampf(belgrad::freqKnobFor(clampf(hz, 20.f, 18000.f)), 0.f, 1.f);
		c.reso = clampf(reso, 0.f, 1.f);
		in.in = x;
		ch.process(c, in, out);
		return out.out;
	}
};

struct BodyFilter {
	int type = FT_MS20;
	int os = 4;
	float sr = 48000.f;
	float last = 0.f;  // the host sample before, for the straight lines of the 4x filters
	DiodeFilter diode;
	LadderFilter ladder;
	Ms20Filter ms20;
	PolivoksFilter polivoks;
	SemFilter sem;
	CmosFilter cmos;
	JupiterFilter jupiter;
	ProphetFilter prophet;
	PolysixFilter polysix;
	OdysseyFilter odyssey;
	LpgFilter lpg;
	FormantFilter formant;
	LeadFilter lead;
	BelgradFilter belgradF;  // (r1)
	xfilt::SynthiFilter synthiF;  // (corrfiltres) SCREAM is `polivoks` pushed
	xfilt::Cell extra;
	modeld::Decimator decimator;
	// (2026-11-05, son) With Core's "Analog character" the 4x filters are fed
	// and brought back by the shared half-band (core/Halfband.hpp) instead
	// of straight lines and the Butterworth: no images of the input above
	// the band for the cell to bend into the audio.
	halfband::Oversampler half;

	void setSampleRate(float rate, const CmosFilter* prepared = nullptr) {
		sr = rate;
		os = oversamplingFor(rate);
		diode.setSampleRate(rate);
		ladder.setSampleRate(rate, os);
		ms20.setSampleRate(rate, os);
		polivoks.setSampleRate(rate);
		sem.setSampleRate(rate);
		if (prepared && prepared->restOk && prepared->rate == rate * os) {
			cmos = *prepared;
			cmos.reset();
		}
		else
			cmos.setSampleRate(rate, os);
		jupiter.setSampleRate(rate, os);
		prophet.setSampleRate(rate, os);
		polysix.setSampleRate(rate);
		odyssey.setSampleRate(rate, os);
		lpg.setSampleRate(rate, os);
		formant.setSampleRate(rate);
		lead.setSampleRate(rate);
		belgradF.setSampleRate(rate);
		synthiF.setSampleRate(rate);
		extra.setSampleRate(rate);
		reset();
	}
	/// The filter that was chosen starts from rest.
	void reset() {
		switch (type) {
			case FT_DIODE: diode.reset(); break;
			case FT_LADDER: ladder.reset(); break;
			case FT_MS20: ms20.reset(); break;
			case FT_POLIVOKS:
			case FT_SCREAM: polivoks.reset(); break;
			case FT_SEM: sem.reset(); break;
			case FT_JUPITER: jupiter.reset(); break;
			case FT_PROPHET: prophet.reset(); break;
			case FT_POLYSIX: polysix.reset(); break;
			case FT_ODYSSEY: odyssey.reset(); break;
			case FT_LPG: lpg.reset(); break;
			case FT_FORMANT: formant.reset(); break;
			case FT_HP24:
			case FT_BANDPASS: lead.reset(); break;
			case FT_BELGRAD: belgradF.reset(); break;
			case FT_SYNTHI: synthiF.reset(); break;
			case FT_LP12: case FT_LP24: case FT_HP12: case FT_BP12: case FT_NOTCH: case FT_COMBP: case FT_COMBM: case FT_VOWEL: case FT_MORPH:
				extra.reset();
				break;
			default: cmos.reset(); break;
		}
		decimator.design(0.42 / os);
		half.setFactor(os);
		last = 0.f;
	}
	/// Run at the host rate (the others at the oversampled rate).
	static bool atHostRate(int t) {
		return t == FT_POLIVOKS || t == FT_SEM || t == FT_POLYSIX || t == FT_FORMANT || t == FT_HP24 || t == FT_BANDPASS || t >= FT_BELGRAD;
	}
	void choose(int t) {
		t = clampi(t, 0, FT_COUNT - 1);
		if (t == type)
			return;
		if (type >= FT_LP12)
			extra.reset();  // (corrfiltres) a comb gives its line back
		type = t;
		reset();
	}

	/// One host sample. `hz`: the cutoff, `reso`: the knob 0..1.
	/// (lot 0812D modfm, G5) `fmOct`: F.FM, the cutoff of the 303 and of the
	/// LADDER moved by what goes in (octaves per 5 V), at their own rate; 0 =
	/// as before, to the bit. The other cells do not take it.
	float process(float x, float hz, float reso, float fmOct = 0.f) {
		x = sane(x, 30.f);
		float y = 0.f;
		if (atHostRate(type)) {
			switch (type) {
				case FT_POLIVOKS: y = polivoks.process(x, hz, reso); break;
				case FT_SEM: y = sem.process(x, hz, reso); break;
				case FT_POLYSIX: y = polysix.process(x, hz, reso); break;
				case FT_FORMANT: y = formant.process(x, hz, reso); break;
				case FT_HP24: y = lead.process(x, hz, reso, lead2::HP24); break;
				case FT_BELGRAD: y = belgradF.process(x, hz, reso); break;
				case FT_SCREAM: y = 0.5f * polivoks.process(2.5f * x, hz, 0.35f + 0.65f * clampf(reso, 0.f, 1.f)); break;  // (corrfiltres) SPORE's: ORAGE's
				case FT_SYNTHI: y = synthiF.process(x, hz, reso); break;
				case FT_LP12: case FT_LP24: case FT_HP12: case FT_BP12: case FT_NOTCH: case FT_COMBP: case FT_COMBM: case FT_VOWEL: case FT_MORPH:
					y = extra.process(xfilt::X_LP12 + (type - FT_LP12), x, hz, reso);  // (corrfiltres)
					break;
				default: y = lead.process(x, hz, reso, lead2::BP); break;
			}
		}
		else {
			// (lot 0812E voix) exp() and pow() of RESO once per move of RESO (the
			// same calls on the same float: to the bit).
			if (reso != kAtReso) {
				kAtReso = reso;
				kFb = DiodeFilter::feedback(reso);
				kMoogAt = modeld::emphasisK(reso);
				kPeakAt = ms20::peakFeedback(reso);
			}
			float k303 = tb303::kMaxFeedback * kFb;
			float kMoog = kMoogAt;
			float peak = kPeakAt;
			float diodeHz = clampf(hz, 10.f, std::min(20000.f, 0.4f * diode.rate));
			if (type == FT_DIODE)
				diode.ladder.setCutoff(diodeHz);
			float light = type == FT_LPG ? lpg.lightFor(hz) : 0.f;
			bool hb = core::analogOn();
			float buf[4] = {};
			if (hb)
				half.up(x, buf);
			for (int i = 1; i <= os; i++) {
				float u = hb ? buf[i - 1] : last + (x - last) * (static_cast<float>(i) / static_cast<float>(os));
				float v;
				switch (type) {
					case FT_DIODE:
						if (fmOct != 0.f)
							diode.ladder.setCutoff(diodeHz * std::exp2(clampf(fmOct * u * 0.2f, -6.f, 6.f)));
						v = 5.f * (1.f + kFb) * diode.step(u * 0.2f, k303);
						break;
					case FT_LADDER: v = ladder.step(u, fmOct != 0.f ? hz * std::exp2(clampf(fmOct * u * 0.2f, -6.f, 6.f)) : hz, kMoog); break;
					case FT_MS20: v = ms20.step(u, hz, peak); break;
					case FT_JUPITER: v = jupiter.step(u, hz, reso); break;
					case FT_PROPHET: v = prophet.step(u, hz, reso); break;
					case FT_ODYSSEY: v = odyssey.step(u, hz, reso); break;
					case FT_LPG: v = lpg.step(u, light, reso); break;
					default: v = cmos.step(u, hz, reso); break;
				}
				if (hb)
					buf[i - 1] = v;
				else
					y = os > 1 ? decimator.process(v) : v;
			}
			if (hb)
				y = half.down(buf);
		}
		last = x;
		if (!std::isfinite(y)) {
			reset();
			y = 0.f;
		}
		// (2026-11-17, crash test) The cells that ring on their own came 8 to
		// 15 LU over the others with RESO at the top: brought down as their
		// own whistle comes (nothing under the RESO where it starts).
		if (reso != trimReso || type != trimType) {
			trimReso = reso;
			trimType = type;
			trimGain = resoTrim(type, reso);
		}
		return y * trimGain;
	}
	float trimReso = -1.f, trimGain = 1.f;
	float kAtReso = std::numeric_limits<float>::quiet_NaN(), kFb = 0.f, kMoogAt = 0.f, kPeakAt = 0.f;  // (lot 0812E voix)
	int trimType = -1;
	/// (2026-11-18, fix2) How far the cell of type `t` is into its own whistle
	/// at `reso`: 0 under the RESO where resoTrim() starts, 1 at the top (0 for
	/// the cells that do not ring on their own).
	static float whistle(int t, float reso) {
		float r0 = 1.f;
		switch (t) {
			case FT_LADDER: r0 = 0.5f; break;
			case FT_POLIVOKS: r0 = 0.45f; break;
			case FT_MS20: case FT_ODYSSEY: case FT_PROPHET: r0 = 0.8f; break;
			case FT_POLYSIX: r0 = 0.5f; break;
			case FT_BELGRAD: r0 = 0.6f; break;
			case FT_SCREAM: r0 = 0.2f; break;  // (corrfiltres) as SPORE's
			case FT_SYNTHI: r0 = 0.71f; break;
			default: return 0.f;
		}
		return reso <= r0 ? 0.f : std::min(1.f, (reso - r0) / (1.f - r0));
	}
	static float resoTrim(int t, float reso) {
		float r0 = 1.f, k = 0.f;
		switch (t) {
			case FT_LADDER: r0 = 0.5f; k = 10.f; break;
			case FT_POLIVOKS: r0 = 0.45f; k = 16.f; break;  // (fix2) 12 before: the loudest whistle of all at the top (PRO-ONE, BASS GTR)
			case FT_MS20: r0 = 0.8f; k = 8.f; break;
			case FT_ODYSSEY: r0 = 0.8f; k = 12.f; break;
			case FT_PROPHET: r0 = 0.8f; k = 7.f; break;
			case FT_POLYSIX: r0 = 0.5f; k = 8.f; break;
			case FT_BELGRAD: r0 = 0.6f; k = 8.f; break;
			case FT_SCREAM: r0 = 0.2f; k = 14.f; break;  // (corrfiltres) as SPORE's
			case FT_SEM: r0 = 0.6f; k = 5.f; break;  // (lot 24) 17.5 V at the top on a saw
			case FT_SYNTHI: r0 = 0.71f; k = 13.f; break;  // (lot 24) 8 before: 20.5 V there
			case FT_LP12: r0 = 0.6f; k = 11.f; break;  // (lot 24) 8 before: 13.4 V
			case FT_LP24: case FT_HP12: r0 = 0.6f; k = 8.f; break;  // (corrfiltres) no whistle, but Q 29 at the top (15 V on a kick of 5)
			default: return 1.f;
		}
		if (reso <= r0)
			return 1.f;
		float a = std::min(1.f, (reso - r0) / (1.f - r0));
		return std::pow(10.f, -k * a / 20.f);
	}
};

}  // namespace racine
