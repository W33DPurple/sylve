// The Neve 2254 limiter and compressor: one gain control element, a bridge of
// four diodes between two transformers, driven by two side chains that both
// work in a closed loop, and a class A line amplifier. Nothing here knows
// about Rack.
//
// Documents (ref/):
//   [E]  Neve drawing L/10,004/E, "2254/E limiter and compressor", 20-9-72
//        (neve2254eSchem.jpg): the wiring of the module around its four cards
//        (BA185/A control element and limit side chain, BA191 compress side
//        chain, BA283 amplifier, BA192 meter), with the parts on the switches:
//        the recovery resistors, the AUTO networks, the two decks of the
//        ratio switch. The cards themselves are boxes on it;
//   [J]  AMS Neve "33609/J limiter/compressor, technical handbook 527-149
//        issue 3" (Neve_33609J_manual.pdf): the specification p.1-3, the
//        circuit description p.5-6, the block diagram with its levels
//        (PN33609/J sheet 4) and the full circuit of the limiter board
//        EX11475. The 33609 is the 2254 put in a rack: same diode bridge
//        between two transformers, same two side chains, same switches. It
//        stands here for the cards that [E] does not show; every value taken
//        from it is marked [J] and is an assumption as far as a 2254 goes;
//   [R]  AMS Neve "2254/R limiter compressor, user manual 527-386 issue 2.4"
//        (Neve_2254R_user_manual_iss2_4.pdf), the reissue "based on the
//        classic 2254": principles of operation p.4, controls p.6-8,
//        specification p.17;
//   [S]  Sound On Sound, review of the 2254/R (web/www_soundonsound_com_
//        reviews_neve_2254r.txt): the topology in words;
//   [P]  photographs of a 2254/A and of two 2254/E (photo_2254*.jpg): the
//        panel.
// The drawing of the 2254/A itself could not be fetched (the archive that
// holds it refused the request); the panel copied is that of the 2254/A, the
// wiring is that of the 2254/E, which differs by its limiter attack switch.
//
// 1. Levels. [J] block diagram, for 0 dBu in: -6 dBu after the input
//    transformer, -31 dB at the bridge, -25 dBu after the second transformer,
//    then the preset and the amplifier bring it back to 0 dBu. On EX11475 the
//    secondary feeds the bridge through R48 and R49, 47 k each, with R11 5k6
//    across the bridge: 5.6 / 99.6 is the 25 dB.
//
// 2. The bridge ([J], D14 to D17). Two diodes go from the control node to the
//    two legs of the balanced line, two from the legs to ground. With a
//    control current through them each diode is a resistance a / I
//    (a = n kT / q), and the bridge shunts the line. For a line voltage vd
//    the bridge takes 2 I sinh(vd / 2a): a resistance that falls on the
//    peaks, and it is odd, so the distortion is the third harmonic and it
//    grows with the signal on the bridge and with the reduction. The control
//    node is not stiff: it is fed through R36 1 k and the preset RV2 5 k and
//    tied to ground by R45 220 and D10; the current the bridge draws on the
//    peaks, 2 I cosh(vd / 2a), pulls the node down and takes some of the
//    distortion back. Both effects are solved together, see Bridge. What the
//    node sees depends on where RV2 sits, from about 200 ohms to 1.3 k, and
//    RV2 is a preset: where the factory leaves it is not documented. The
//    500 ohms used are (est.), chosen inside that range so that the model
//    stays under the one published figure, "0.45 % maximum (limit in,
//    recovery 800 ms, input level +22 dBu)" ([J] p.3; the model gives 0.38 %,
//    tests); the ideality factor of the diodes, 1.9, is (est.) too. With
//    them the third harmonic rises with the reduction up to 6 to 8 dB, then
//    levels off and falls back (tests); how far that curve matches a given
//    unit is not documented.
//
// 3. The side chains ([R] p.4, [S], [J] p.5-6). The compressor listens after
//    the bridge and before the amplifier, the limiter at the output of the
//    amplifier; the larger of the two control voltages drives the bridge.
//    Attack: [J] "TR8 charges C13 via R31", 560 ohms and 10 uF, 5.6 ms, the
//    "5 mS" of [R] p.17; for the limiter R28 1k6 and C14 10 uF. Recovery:
//    the capacitor empties in the resistor chosen by the switch; [E] gives
//    39 k, 82 k and a third that reads 150 k or 180 k for the compressor
//    (0.39 s, 0.82 s and the "1.5 S" of the panel with 10 uF) and 6k2, 18 k,
//    82 k for the limiter (62, 180 and 820 ms for the "100, 200, 800 mS" of
//    the panel; the handbook measures something else than a time constant,
//    see the tests). AUTO, [E]: 3k9 in series with 125 uF across the
//    capacitor, and 68 k across the 125 uF: an isolated peak empties into the
//    large capacitor in 36 ms, a long passage fills it in half a second and
//    then releases over 8.5 s, the "slowly moving gain platform" of [R] p.6.
//
// 4. The ratios. [E] shows the two decks of the ratio switch ("top end law"
//    68, 910, 3k3, 10 k, 33 k and "initial law" 10 k, 18 k, 39 k, 47 k, 68 k)
//    but not the card they shape, so the law is not solved from the parts:
//    it is the law a closed loop needs for a ratio R, a control of R - 1 dB
//    per dB of output above the threshold, with a knee. A capacitor that is
//    charged on the peaks only and empties all the time settles a little
//    under what the peaks ask, so the slopes are set somewhat above R - 1:
//    they are fitted to the test table of [J] p.3 (tests) and are (est.) as
//    constants. The knee width is (est.), from "the true ratio being reached
//    within the first 5 to 10 dB above the threshold" ([R] p.7).
#pragma once
#include "Common.hpp"
#include "../../core/FastMathD.hpp"  // (lot 0812E) expF, log10F, log1pF

namespace n2254 {

using sfx::clampf;

// --- The panel ([P], [R]) --------------------------------------------------
// COMPRESS THRESHOLD: -20 to +10 dBu in 2 dB steps ([R] p.7), 16 positions.
static constexpr int kThresholdSteps = 16;
inline float thresholdDbu(int step) {
	return -20.f + 2.f * std::min(std::max(step, 0), kThresholdSteps - 1);
}
// COMPRESS RATIO ([R] p.7, [P]).
static constexpr int kRatios = 5;
static constexpr float kRatio[kRatios] = {1.5f, 2.f, 3.f, 4.f, 6.f};
// dB of control per dB above the threshold for each ratio: R - 1 and a
// little more, fitted to [J] p.3, see the head of the file (est.).
static constexpr float kSlope[kRatios] = {0.53f, 1.08f, 2.2f, 3.6f, 7.f};
// GAIN MAKE UP: 0 to 20 dB in 2 dB steps ([R] p.7), 11 positions.
static constexpr int kMakeupSteps = 11;
inline float makeupDb(int step) {
	return 2.f * std::min(std::max(step, 0), kMakeupSteps - 1);
}
// LIMIT LEVEL of the 2254/A: the panel is engraved +4, +6, +8, +10, +12 over
// 240 degrees with three dots between two figures ([P]): half-decibel steps
// on a 15 degree switch, 17 positions, as on the 33609 ([J] block diagram).
// The count of dots is read on a small photograph.
static constexpr int kLimitSteps = 17;
inline float limitDbu(int step) {
	return 4.f + 0.5f * std::min(std::max(step, 0), kLimitSteps - 1);
}
// Recovery switches: three times and AUTO.
static constexpr int kRecoveries = 4;
static constexpr int kAuto = 3;

// --- Levels ----------------------------------------------------------------
/** Real peak volts for one volt in Rack: 0 dBu is 0.7746 V RMS. */
static const float kRealPerRack = 0.7746f * 1.41421356f / sfx::voltsOfDbu(0.f);
// [J] block diagram: -6 dB in the input transformer.
static constexpr float kInputStep = 0.5f;

// --- The bridge ([J] EX11475) ----------------------------------------------
static constexpr float kR48 = 47e3f, kR49 = 47e3f, kR11 = 5.6e3f;
static constexpr float kBridgeDivider = kR11 / (kR48 + kR49 + kR11);              // -25 dB
static constexpr float kBridgeSource = (kR48 + kR49) * kR11 / (kR48 + kR49 + kR11);   // 5285 ohms
// n kT / q of the diodes at 300 K: n = 1.9 (est.).
static constexpr float kDiodeVolts = 1.9f * 0.02585f;
// Resistance seen by the control node (est.), see the head of the file.
static constexpr float kControlSource = 500.f;
static constexpr float kControlRatio = kControlSource / kBridgeSource;
/** Rack volts at the input to the normalised source of the bridge, in units
of twice the diode voltage. */
static const float kDrive = kRealPerRack * kInputStep * kBridgeDivider / (2.f * kDiodeVolts);
// [R] p.4: "a single control element ... capable of some 50 dB of gain change".
static constexpr float kMaxReductionDb = 50.f;

// --- The side chains -------------------------------------------------------
static constexpr float kStore = 10e-6f;                 // C13, C14 [J]
static constexpr float kCompressAttack = 560.f * kStore;   // R31 [J]: 5.6 ms
static constexpr float kLimitAttack = 1.6e3f * kStore;     // R28 [J]: 16 ms, the "slow" of the 33609
// Recovery resistors of [E] times the 10 uF of [J]. The third compressor
// resistor is not legible (150 k or 180 k): the 1.5 s of the panel is used.
static constexpr float kCompressRecovery[3] = {39e3f * kStore, 82e3f * kStore, 1.5f};
static constexpr float kLimitRecovery[3] = {6.2e3f * kStore, 18e3f * kStore, 82e3f * kStore};
// AUTO [E]: 3k9 to 125 uF, 68 k across the 125 uF.
static constexpr float kAutoSeries = 3.9e3f;
static constexpr float kAutoStore = 125e-6f;
static constexpr float kAutoBleed = 68e3f;
// A 125 uF capacitor left out of the circuit loses its charge slowly (est.).
static constexpr float kAutoLeakSeconds = 30.f;
// Knee of the compressor, in dB (est., see the head of the file), and the
// limiter: [R] p.17 "ratio > 100:1"; the slope is (est.), set so that the
// output moves by 0.1 to 0.2 dB for 10 dB at the input ([J] p.2: 0.1 dB).
static constexpr float kCompressKnee = 2.5f;
static constexpr float kLimitSlope = 300.f;
static constexpr float kLimitKnee = 0.05f;

// --- The amplifier ---------------------------------------------------------
// [R] p.17: distortion 0.03 % at 0 dBu and 0.2 % at +15 dBu. A class A stage
// makes a second harmonic that grows as the level: y = x + k x^2 gives
// k A / 2, and 0.03 % at 0 dBu (3.155 V here) then gives 0.17 % at +15 dBu:
// both figures with the one constant.
static const float kSecond = 2.f * 0.0003f / sfx::voltsOfDbu(0.f);
// [R] p.17: maximum output +26 dBu.
static const float kCeiling = sfx::voltsOfDbu(26.f);
// What leaves the module never goes beyond this (the ceiling and the second
// harmonic on top of it).
static const float kOutputLimit = 1.02f * kCeiling;
// [R] p.17: flat within 1 dB from 20 Hz. The corner of the transformers is
// put at 5 Hz (est.).
static constexpr float kLowCorner = 5.f;

// --- The meter ([R] p.8, [P]) ----------------------------------------------
// "Rapid attack and slow decay times, that correspond to the typical PPM
// characteristic". The figures are those of a BBC programme meter (est. for
// this unit): about 2.5 ms of integration, 24 dB of fall in 2.8 s.
static constexpr float kMeterRise = 0.0025f;
static constexpr float kMeterFallDbPerSecond = 24.f / 2.8f;
enum MeterMode { METER_IN, METER_CONTROL, METER_OUT };

/** The diode bridge between its source and the control node, without any
memory: for a source voltage and a rest current it gives the line voltage.
In units of twice the diode voltage, with s the open voltage of the source,
u the voltage on the line, q = (source resistance) x (rest current) / a, so
that the small-signal gain is 1 / (1 + q), and d the fall of the control
node, in units of 2a, under the current the bridge draws:
    u + q e^d sinh(u) = s
    k (e^d cosh(u) - 1) + d = 0,     k = q x kControlRatio
Newton on both, started from the last answer. */
struct Bridge {
	float u = 0.f, d = 0.f;

	void reset() {
		u = d = 0.f;
	}

	float solve(float s, float q) {
		if (q < 1e-5f) {
			u = s;
			d = 0.f;
			return s;
		}
		float k = q * kControlRatio;
		float limit = std::fabs(s);
		// The last answer is a good start unless the source has jumped.
		if (!(std::fabs(u) <= limit))
			u = s / (1.f + q);
		for (int i = 0; i < 4; i++) {
			float e = fastd::expF(u), ei = 1.f / e;  // (lot 0812E) the same float, 5x faster
			float sh = 0.5f * (e - ei), ch = 0.5f * (e + ei);
			float E = fastd::expF(d);
			float f1 = u + q * E * sh - s;
			float f2 = k * (E * ch - 1.f) + d;
			float a11 = 1.f + q * E * ch, a12 = q * E * sh;
			float a21 = k * E * sh, a22 = k * E * ch + 1.f;
			float det = a11 * a22 - a12 * a21;
			float du = (f1 * a22 - f2 * a12) / det;
			float dd = (a11 * f2 - a21 * f1) / det;
			u = clampf(u - du, -limit, limit);
			d = clampf(d - dd, -30.f, 0.f);
			// Started from the last answer, one or two steps are enough.
			if (std::fabs(du) <= 1e-5f * std::fabs(u) && std::fabs(dd) < 1e-6f)
				break;
		}
		if (!std::isfinite(u) || !std::isfinite(d)) {
			u = s / (1.f + q);
			d = 0.f;
		}
		return u;
	}
};

/** The storage capacitor of one side chain and what hangs on it. The state is
the gain reduction it asks for, in dB. */
struct Store {
	float v = 0.f;       // the 10 uF
	float big = 0.f;     // the 125 uF of AUTO
	float cAttack = 1.f, dt = 1.f / 48000.f;
	float recovery[3] = {1.f, 1.f, 1.f};

	void set(float attackSeconds, const float* recoverySeconds, float sampleTime) {
		dt = sampleTime;
		cAttack = sfx::lagCoef(attackSeconds, dt);
		for (int i = 0; i < 3; i++)
			recovery[i] = dt / recoverySeconds[i];
	}
	void reset() {
		v = big = 0.f;
	}
	/** `ask` is what the detector wants at this instant; it can only charge. */
	float process(float ask, int position) {
		if (ask > v)
			v += cAttack * (ask - v);
		if (position >= kAuto) {
			float flow = (v - big) * dt / (kAutoSeries * kStore);
			v -= flow;
			big += flow * (kStore / kAutoStore);
			big -= big * dt / (kAutoBleed * kAutoStore);
		}
		else {
			v -= v * recovery[std::max(position, 0)];
			big -= big * dt / kAutoLeakSeconds;
		}
		return v;
	}
};

/** What a detector asks for a signal `level` (rectified, volts) against a
threshold: `slope` dB of reduction per dB above, behind a knee. */
inline float demand(float level, float threshold, float slope, float knee) {
	// Twelve knees under the threshold the demand is nil. (v10 console) Said
	// before the logarithm: twelve knees under is a ratio of 10^(-0.6 knee),
	// never less than 1 - 1.5 knee: the limiter's knee is 0.05 dB, it took a
	// logarithm at every sample to answer 0. The same answers, to the bit.
	float far = 1.f - 1.5f * knee;
	if (level < threshold * (far > 1e-3f ? far : 1e-3f))
		return 0.f;
	float over = 20.f * fastd::log10F(level / threshold);  // (lot 0812E) core/FastMathD.hpp: the same floats
	float x = over / knee;
	if (x < -12.f)
		return 0.f;
	float soft = x > 12.f ? over : knee * fastd::log1pF(fastd::expF(x));
	return std::min(slope * soft, kMaxReductionDb);
}

struct Params {
	int threshold = 10;        // 0 .. 15: -20 .. +10 dBu
	int ratio = 2;             // 0 .. 4
	int compressRecovery = 1;  // 0 .. 3, 3 = AUTO
	int makeup = 0;            // 0 .. 10: 0 .. 20 dB
	int limitLevel = 8;        // 0 .. 16: +4 .. +12 dBu
	int limitRecovery = 1;     // 0 .. 3, 3 = AUTO
	bool limit = true;
	bool compress = true;
	bool in = true;            // the IN rocker: out, the input goes to the output
};

struct Inputs {
	float audio[2] = {0.f, 0.f};
	bool second = false;       // a cable in the right input
	float sidechain = 0.f;
	bool external = false;     // a cable in the side-chain input
};

struct Outputs {
	float audio[2] = {0.f, 0.f};
	float reductionDb = 0.f;   // positive
	float levelIn = 0.f;       // programme meter, volts peak
	float levelOut = 0.f;
};

struct Engine {
	Bridge bridge[2];
	Store compress[2], limit[2];
	sfx::DcBlock dc[2];
	sfx::Halfband2x<8> over[2];
	float sampleRate = 48000.f;
	int factor = 2;
	float reduction = 0.f;        // dB, the larger of all the stores
	float makeupSmooth = 1.f, cSmooth = 1.f;
	float inSmooth = 1.f, cIn = 1.f;
	float meterIn = 0.f, meterOut = 0.f, cMeterRise = 1.f, meterFall = 1.f;

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		// The bridge makes third and fifth harmonics: at twice 44.1 or 48 kHz
		// those of the whole audio band stay under half the rate or fold back
		// above 20 kHz.
		factor = sampleRate < 80000.f ? 2 : 1;
		float dt = 1.f / (factor * sampleRate);
		for (int c = 0; c < 2; c++) {
			compress[c].set(kCompressAttack, kCompressRecovery, dt);
			limit[c].set(kLimitAttack, kLimitRecovery, dt);
			dc[c].set(kLowCorner, factor * sampleRate);
		}
		cSmooth = sfx::lagCoef(0.005f, dt);
		cIn = sfx::lagCoef(0.003f, 1.f / sampleRate);
		cMeterRise = sfx::lagCoef(kMeterRise, 1.f / sampleRate);
		meterFall = std::pow(10.f, -kMeterFallDbPerSecond / (20.f * sampleRate));
		reset();
	}

	void reset() {
		for (int c = 0; c < 2; c++) {
			bridge[c].reset();
			compress[c].reset();
			limit[c].reset();
			dc[c].reset();
			over[c].reset();
		}
		reduction = 0.f;
		meterIn = meterOut = 0.f;
	}

	/** Delay of the unit in host samples: that of the oversampling filter. */
	float latency() const {
		return factor == 2 ? 30.5f : 0.f;
	}

	/** What the switches mean, worked out when one of them moves. */
	struct Derived {
		float makeup = 1.f, compThreshold = 1.f, limitThreshold = 1.f, slope = 1.f;
		int threshold = -1, ratio = -1, makeupStep = -1, limitLevel = -1;
		bool compress = false;
	};
	Derived derived;

	/** One sample of the whole loop at the inner rate. `x` and `y` hold one
	value per channel. */
	void loop(const Params& p, const Inputs& in, const Derived& k, const float* x, int channels, float key, float* y) {
		makeupSmooth += cSmooth * (k.makeup - makeupSmooth);
		// The rest current of the bridge for the reduction asked a sample ago:
		// the capacitors take milliseconds, the loop can wait for one sample.
		float gain = fastd::expF(-0.11512925f * reduction);
		float q = 1.f / gain - 1.f;
		float compThreshold = k.compThreshold, limitThreshold = k.limitThreshold, slope = k.slope;
		float most = 0.f;
		for (int c = 0; c < channels; c++) {
			float line = bridge[c].solve(kDrive * x[c], q) / kDrive;
			float v = sfx::softCeiling(makeupSmooth * line, kCeiling);
			v += kSecond * v * v;
			v = dc[c].process(v);
			y[c] = v;
			// What the two side chains hear. An external signal (added) takes
			// the place of the programme at the same two points: it is reduced
			// by the gain of the bridge, as the audio of a linked unit would be.
			float heardComp = in.external ? gain * key : line;
			float heardLimit = in.external ? gain * makeupSmooth * key : v;
			// [J]: one transistor detects for the compressor (one polarity),
			// a phase splitter and two diodes for the limiter (both).
			float askComp = p.compress ? demand(std::max(heardComp, 0.f), compThreshold, slope, kCompressKnee) : 0.f;
			float askLimit = p.limit ? demand(std::fabs(heardLimit), limitThreshold, kLimitSlope, kLimitKnee) : 0.f;
			float a = compress[c].process(askComp, p.compressRecovery);
			float b = limit[c].process(askLimit, p.limitRecovery);
			most = std::max(most, std::max(a, b));
		}
		// [J] p.5: "a signal equal to the larger of the compressor or limiter
		// sidechain signals"; [R] p.10, linked units: the one with the most
		// reduction applies it to the others.
		reduction = std::min(most, kMaxReductionDb);
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		float x[2];
		x[0] = sfx::sanitize(in.audio[0]);
		x[1] = in.second ? sfx::sanitize(in.audio[1]) : x[0];
		int channels = in.second ? 2 : 1;
		float key = in.external ? sfx::sanitize(in.sidechain) : 0.f;
		float y[2] = {0.f, 0.f};
		Derived& k = derived;
		if (p.threshold != k.threshold || p.ratio != k.ratio || p.makeup != k.makeupStep || p.limitLevel != k.limitLevel
			|| p.compress != k.compress) {
			k.threshold = p.threshold;
			k.ratio = p.ratio;
			k.makeupStep = p.makeup;
			k.limitLevel = p.limitLevel;
			k.compress = p.compress;
			// [J] p.6: the make-up gain is in the amplifier "when the compress
			// in switch is closed".
			k.makeup = p.compress ? std::pow(10.f, makeupDb(p.makeup) / 20.f) : 1.f;
			k.compThreshold = sfx::voltsOfDbu(thresholdDbu(p.threshold));
			k.limitThreshold = sfx::voltsOfDbu(limitDbu(p.limitLevel));
			k.slope = kSlope[std::min(std::max(p.ratio, 0), kRatios - 1)];
		}
		if (factor == 1) {
			loop(p, in, k, x, channels, key, y);
		}
		else {
			float a[2] = {0.f, 0.f}, b[2] = {0.f, 0.f}, ya[2], yb[2];
			for (int c = 0; c < channels; c++)
				over[c].up(x[c], a[c], b[c]);
			// The key is not band-limited again: it only feeds a rectifier.
			loop(p, in, k, a, channels, key, ya);
			loop(p, in, k, b, channels, key, yb);
			for (int c = 0; c < channels; c++)
				y[c] = over[c].down(ya[c], yb[c]);
		}
		// The IN rocker: on the unit a wire from the input to the output. Here
		// the same, with 3 ms of crossfade so that it does not click.
		inSmooth += cIn * ((p.in ? 1.f : 0.f) - inSmooth);
		float peakIn = 0.f, peakOut = 0.f;
		for (int c = 0; c < channels; c++) {
			// The filter that brings a flattened wave back to the host rate
			// rings a little above the ceiling: cut what sticks out.
			float wet = clampf(y[c], -kOutputLimit, kOutputLimit);
			float v = x[c] + inSmooth * (wet - x[c]);
			out.audio[c] = std::isfinite(v) ? v : 0.f;
			peakIn = std::max(peakIn, std::fabs(x[c]));
			peakOut = std::max(peakOut, std::fabs(out.audio[c]));
		}
		if (channels == 1)
			out.audio[1] = out.audio[0];
		out.reductionDb = p.in ? reduction : 0.f;
		meterIn = peakIn > meterIn ? meterIn + cMeterRise * (peakIn - meterIn) : meterIn * meterFall;
		meterOut = peakOut > meterOut ? meterOut + cMeterRise * (peakOut - meterOut) : meterOut * meterFall;
		out.levelIn = meterIn;
		out.levelOut = meterOut;
	}
};

// --- The meter -------------------------------------------------------------
// An edgewise meter with two scales ([P]): on the left, in red, the level,
// +12 at the top to -12; on the right the reduction. The pointer position is
// a fraction of the scale, 0 at the bottom. The level scale is even in dB;
// the figures of the reduction scale sit, on the photograph, beside those of
// the level scale as listed here (read on a small picture: est.).
static constexpr float kMeterBottomDbu = -14.f, kMeterTopDbu = 14.f;

inline float meterOfDbu(float dbu) {
	return clampf((dbu - kMeterBottomDbu) / (kMeterTopDbu - kMeterBottomDbu), 0.f, 1.f);
}

static constexpr int kReductionMarks = 9;
static constexpr float kReductionMarkDb[kReductionMarks] = {0.f, 1.f, 2.f, 3.f, 4.f, 6.f, 8.f, 12.f, 16.f};
static constexpr float kReductionMarkAt[kReductionMarks] = {-14.f, -12.f, -8.f, -4.f, 0.f, 2.f, 4.f, 8.f, 12.f};

inline float meterOfReduction(float db) {
	db = std::max(db, 0.f);
	for (int i = 1; i < kReductionMarks; i++)
		if (db <= kReductionMarkDb[i]) {
			float t = (db - kReductionMarkDb[i - 1]) / (kReductionMarkDb[i] - kReductionMarkDb[i - 1]);
			return meterOfDbu(kReductionMarkAt[i - 1] + t * (kReductionMarkAt[i] - kReductionMarkAt[i - 1]));
		}
	return meterOfDbu(kReductionMarkAt[kReductionMarks - 1] + 0.25f * (db - kReductionMarkDb[kReductionMarks - 1]));
}

/** Where the pointer wants to be, 0 (bottom) to 1. */
inline float meterTarget(int mode, const Outputs& out) {
	if (mode == METER_CONTROL)
		return meterOfReduction(out.reductionDb);
	float volts = mode == METER_IN ? out.levelIn : out.levelOut;
	if (volts < 1e-4f)
		return 0.f;
	return meterOfDbu(sfx::kNominalDbu + 20.f * std::log10(volts / sfx::kNominalVolts));
}

}  // namespace n2254
