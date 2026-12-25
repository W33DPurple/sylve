// The sound path of the Odyssey: the two oscillators, the noise generator, the
// ring modulator, the sample and hold mixer, the audio mixer, the filter (one
// of three, see Filters.hpp), the high pass filter and the amplifier. Free of
// <rack.hpp> so it can be rendered and tested with the host compiler.
//
// Sources, quoted in the comments below by their short name:
//   [Service] ARP Odyssey Service Manual, models 2800 through 2823 (January
//       1978), ref/ARP_Odyssey_service_manual.pdf: circuit descriptions
//       (section 2), trim procedures (3), test points (4), schematics.
//       "[B-II]", "[C-II]", "[A-II]" are the schematics of the three boards of
//       the models 2810 to 2823 (PDF pages 32, 36 and 28), "[C-I]" the board C
//       of the model 2800 (PDF page 34); "[B-II] R115" is a part read there.
//       https://archive.org/details/arp_ODYSSEY_SERVICE_MANUAL
//   [Manual] Odyssey Owner's Manual, second edition, March 1976,
//       ref/ARP_Odyssey_owners_manual.pdf
//       https://archive.org/details/synthmanual-arp-odyssey-owners-manual
//   [4023] [4035] [4075] the drawings of the three filter modules, see
//       Filters.hpp
// Whatever is not from one of them is marked "(est.)".
//
// The boards followed are those of the models 2810 to 2823 (A-II, B-II, C-II);
// only the filter and what is wired around it change with FILTER TYPE.
//
// Inside, voltages are those of the machine: a sawtooth is 0 to 5.3 V, an
// envelope 0 to 10 V. At the edges they follow the Rack conventions: audio is
// +/-5 V nominal, pitch is 1 V/oct with 0 V = C4.
#pragma once
#include "Filters.hpp"

#include <cstring>

namespace odyssey {

static constexpr float kFreqC4 = 261.6256f;

/** A pot used as a divider (wiper at fraction t of its track) whose wiper
feeds a resistor: what reaches the load, as a fraction of what the top of the
pot would give. `ratio` is the pot over the load resistor. The ends are exact,
the middle sags. (From PROONE/src/dsp/Voice.hpp.) */
inline float loaded(float t, float ratio) {
	t = clampf(t, 0.f, 1.f);
	return t / (1.f + ratio * t * (1.f - t));
}

// The sliders are 100k or 1M, "LIN" or "AUD" on the schematics and in the
// parts lists [Service 7]. The curve of the audio ones is not given. The
// legend printed beside LFO FREQ is: .2 Hz at the bottom, 2 Hz in the middle,
// 20 Hz at the top [Service p. 15], which the circuit of the LFO gives with
// 10 % of the track under the wiper at half travel (see lfoHz() in
// Synth.hpp). That figure is kept for every audio slider; the smooth curve
// through it is (est.).
static constexpr float kTaperBase = 81.f;  // (sqrt(b) - 1) / (b - 1) = 0.10

/** Fraction of the track of an audio slider under the wiper. */
inline float taperA(float x) {
	return (std::pow(kTaperBase, clampf(x, 0.f, 1.f)) - 1.f) / (kTaperBase - 1.f);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

/** Linear up to 8 V, then a soft knee that ends at 11 V. (From PROONE.) */
inline float outputClip(float v) {
	if (!std::isfinite(v))
		return 0.f;
	float a = std::fabs(v);
	if (a <= 8.f)
		return v;
	float y = 8.f + 3.f * std::tanh((a - 8.f) / 3.f);
	return v < 0.f ? -y : y;
}

/** 1 - exp(-dt / tau), recomputed only when tau changes. In double: a time
constant of several seconds is a million samples. (From PROONE.) */
struct LagCoef {
	float tau = -1.f, dt = -1.f;
	double k = 1.0;
	double get(float newTau, float newDt) {
		if (newTau != tau || newDt != dt) {
			tau = newTau;
			dt = newDt;
			k = tau > 1e-7f ? -std::expm1(-(double) dt / tau) : 1.0;
		}
		return k;
	}
};

/** A function of a slider, recomputed only when the slider moves. */
struct Cached {
	float x = -1e9f, y = 0.f;
	template <typename F>
	float get(float newX, F f) {
		if (newX != x) {
			x = newX;
			y = f(x);
		}
		return y;
	}
};

/** Numbers spread evenly over -1..1 (xorshift), and bell-shaped ones. */
struct Random {
	uint32_t state = 0x0D155E1u;
	float uniform() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (int32_t) state * (1.f / 2147483648.f);
	}
	/** The sum of three: a variance of 1, never beyond +/-3. */
	float bell() {
		return uniform() + uniform() + uniform();
	}
};

// --- Exponential converters [B-II, 4035, 4075] -----------------------------------
// Both oscillators and the three filters sum their control voltages, each
// through its resistor, on the base of a transistor that R113, R48 (R19 of
// the 4023 and of the 4035, R28 of the 4075) holds to ground: 1.87k, 3 %,
// +3400 ppm per degree, which follows kT/q. The current doubles for each
// Vt ln 2 = 17.9 mV there: a volt through 104k is an octave, and a volt
// through R is 104k / R octaves.
static constexpr float kOctaveOhm = 1870.f / (kVt * 0.693147181f);
// The keyboard voltage comes through two 49.9k and a trimmer (R105, R107,
// R104 "VCO 1 V/OCT"), set for an octave per volt: "adjust the frequency of
// VCO 1 to exactly 800 Hz", three octaves above the 100 Hz of the low C
// [Service 3.3].

// --- Oscillators [Service 2.5.3, 3.3, 4.5, B-II] ----------------------------------
// C15 (C11 for VCO 2), 680 pF, is charged to +15 V and discharged at constant
// current by Q14; a comparator (Z6A, Z6B) recharges it through Q15 when it has
// lost about 7.5 V. "Put the COARSE FREQUENCY slider DOWN fully, the FINE TUNE
// slider exactly in the MIDDLE, pin low C: adjust the VCO CAL trimmer for a
// 50 msec. period, or 20 Hz" [Service 3.3]. The low C of the keyboard is 0 V
// [Service 2.4.6].
static constexpr float kVcoBaseHz = 20.f;
// COARSE: R114 (R38), 100k linear between +15 V and 0 V, into R115 (R39)
// 221k: 7.1 octaves, 20 Hz to 2.7 kHz for the low C (the panel prints 20 Hz,
// 200 Hz in the middle, 2 KHz).
static constexpr float kCoarseOct = 15.f * kOctaveOhm / 221e3f;
static constexpr float kCoarseLoad = 100.f / 221.f;
// FINE: R116 (R40), 100k linear between +15 V and -15 V, into R117 (R41) 3.3M:
// 0.47 octave each way ("a range of about one octave" [Manual p. 12]).
static constexpr float kFineOct = 15.f * kOctaveOhm / 3.3e6f;
// AUDIO KYBD ON / LF KYBD OFF (VCO 1 only): the switch takes the keyboard
// voltage away and puts R102 to -15 V in its place: "lowers the frequency of
// VCO 1 by a factor of about one hundred" [Manual p. 12]; "VCO 1 in low freq.
// mode, .2 Hz to 20 Hz" [Service 1.9]; the panel prints .2, 2 and 20 Hz beside
// the same slider. (R102 reads 270k on the scan of [B-II], which through the
// V/OCT network would lower it 5 times only: the three statements are
// followed, not that reading.)
static constexpr float kLfOct = -6.643856f;  // log2(1 / 100)
// With no control at all the generators still pass a little; and nothing is
// heard above. Octaves from 20 Hz.
static constexpr float kVcoFloorOct = -11.f, kVcoTopOct = 10.3f;

/** Octaves the COARSE slider adds. */
inline float coarseOct(float x) {
	return kCoarseOct * loaded(x, kCoarseLoad);
}
/** Position of COARSE for a frequency of the low C (0 V), FINE in the middle. */
inline float coarseFor(float hz) {
	float lo = 0.f, hi = 1.f;
	float target = std::log2(hz / kVcoBaseHz);
	for (int i = 0; i < 40; i++) {
		float mid = 0.5f * (lo + hi);
		if (coarseOct(mid) < target)
			lo = mid;
		else
			hi = mid;
	}
	return 0.5f * (lo + hi);
}
// Where COARSE stands when the module is created: 0 V at V/OCT is then middle
// C, and the module in tune with the rest of the rack. (The instrument has no
// such mark: it is tuned by ear with these two sliders.) The value of
// coarseFor(kFreqC4), which a test checks.
static constexpr float kCoarseDefault = 0.5813346f;

// Frequency modulation: each oscillator has two sliders (100k audio) into
// 100k (R112, R109; R52, R50): 1.04 octave per volt at the top.
static constexpr float kFmOctPerVolt = kOctaveOhm / 100e3f;
/** What an FM slider lets through of a voltage at its top. */
inline float fmSlider(float x) {
	return loaded(taperA(x), 1.f);
}
// The square of the LFO reaches the first slider of VCO 1 through R110 390k,
// which with the slider and R112 leaves 1.52 V of its 13.4 V at the top: "LFO
// square wave, +1.5 oct." [Service 1.9]. It only goes up: "the bottom note of
// the trill stays the same and the top note moves" [Manual p. 18].
/** Volts that drive R112 for one volt of LFO square in front of R110. */
inline float fmSquareSlider(float x) {
	float a = taperA(x);
	if (a <= 0.f)
		return 0.f;
	// Conductances in units of 1 / 100k: under the wiper, R112, above the wiper.
	float under = 1.f / a + 1.f, above = 1.f - a;
	float seen = under / (1.f + above * under);  // what R110 feeds
	float top = (1.f / 3.9f) / (1.f / 3.9f + seen);
	return top / (1.f + above * under);
}
// The ADSR reaches the second slider through a diode (CR7, CR6), which takes
// 0.6 V away: "ADSR +9 oct." [Service 1.9].
static constexpr float kFmDiodeVolts = 0.6f;

// Waveforms. The capacitor is read by a follower and the phase splitter Q18
// (Q12): "the waveform on the emitter is 7.5 VPP negative going (+7.5 volts
// offset), and the collector is about 5 VPP positive going (zero referenced)"
// [Service 2.5.3]: R134 4.7k in the emitter, R135 3.3k in the collector, a
// ramp that rises from 0 to 7.5 * 3.3 / 4.7 = 5.3 V and falls at once
// ("sawtooth output: 6 V" [Service 4.5, TP-6]).
static constexpr float kSawVolts = 7.5f * 3.3f / 4.7f;
// The pulse is a CMOS gate on +15 V behind R151 10k and R152 4.7k (R90, R91):
// 0 or 4.8 V ("square wave output: 5 V" [TP-5]).
static constexpr float kPulseVolts = 15.f * 4.7f / 14.7f;

// Pulse width [B-II]. The ramp of the emitter (15 V falling to 7.5 V) goes
// through R136 88.7k to a comparator (Z6C, Z6D) whose other side is at 7.86 V
// (R147 100k, R148 110k), and a current Ic is taken from the same point by
// Z6E, base on 0 V. The pulse is high once the ramp has fallen under
// 7.86 V + 88.7k * Ic: at the end of each cycle. The 50 % trimmer (R141
// through R140 274k) sets Ic to 38 uA with the sliders down: "the pulse wave
// should be square" [Service 2.2.3]. Each 84.6 uA more moves the edge by the
// whole cycle.
static constexpr float kPwUnitAmps = 7.5f / 88.7e3f;
// Z6E cannot give less than nothing: the pulse cannot be wider than this, the
// other way.
static constexpr float kPwMax = 0.5f + (11.25f - 15.f * 110.f / 210.f) / 88.7e3f / kPwUnitAmps;
// The emitter of Z6E is a diode under 0 V; the sliders pull current from it.
static constexpr float kPwNodeVolts = 0.6f;
/** Where in the cycle (0..1) the pulse rises, for the WIDTH slider alone: R143
(R82), 100k linear between 0 V and -15 V, into R142 (R81) 390k. 0.5 at the
bottom; 0.045 at MIN, the top: "only about five percent" [Manual p. 13]. */
inline float pulseEdge(float x) {
	x = clampf(x, 0.f, 1.f);
	float amps = (15.f * x - kPwNodeVolts) / (390e3f + 100e3f * x * (1.f - x)) + kPwNodeVolts / 390e3f;
	return 0.5f - amps / kPwUnitAmps;
}
// Pulse width modulation: the MOD slider (100k audio) into R139 (R78) 56k. Its
// switch gives it the sine of the LFO, 0.55 V each way: 12 % of the cycle
// ("LFO +15%" [Service 1.9]); or the ADSR turned over and reduced by Z1B (R17
// 100k, R18 39k), 0 to -3.9 V: more than the 45 % there are between the square
// and nothing ("ADSR +45%"). With the slider at the top an envelope above 6 V
// closes the pulse altogether.
static constexpr float kAdsrInverter = 39.f / 100.f;

/** A waveform with steps, given one sample late so that the sample before a
step can be rounded as well as the one after (the two-sample polynomial
correction of a band-limited step). From PROONE/src/dsp/Voice.hpp. */
struct Stepped {
	float held = 0.f;         // the sample that is about to leave
	float before = 0.f;       // correction of that sample by the steps that follow it
	float after = 0.f;        // correction of the next one by the steps before it

	void reset(float v) {
		held = v;
		before = after = 0.f;
	}
	/** A step of `height` happened d samples (0..1) before the newest sample. */
	void step(float height, float d) {
		before += 0.5f * height * d * d;
		after -= 0.5f * height * (1.f - d) * (1.f - d);
	}
	/** Takes the newest sample, returns the one before it, corrected. */
	float push(float v) {
		float out = held + before;
		held = v + after;
		before = after = 0.f;
		return out;
	}
};

/** One oscillator seen through its sawtooth: a ramp that falls when it
reaches the top, and the pulse, high from the moment the ramp passes the pulse
width threshold until it falls.

"When the SYNC switch is on, the reset pulse from VCO 1 is applied [...] which
causes VCO 2 to reset at the same time as VCO 1" [Service 2.2.3]: Q10
discharges the capacitor of VCO 2, whose comparator then recharges it: its
ramp starts again from the bottom. */
struct Vco {
	static constexpr int kMaxEdges = 8;
	float phase = 0.f;        // 0..1 along the ramp
	bool high = false;        // the pulse
	Stepped sawOut, pulseOut;
	// One sample late, like the ring modulator made from them. 0..1.
	float saw = 0.f, pulse = 0.f;
	// The ramp fell of its own during the last sample, `fellAgo` samples
	// before its end: what VCO 2 is synchronised to.
	bool fell = false;
	float fellAgo = 0.f;
	// The edges of the pulse during the last sample, in order, for the ring
	// modulator: how long before the end of the sample each one was. They
	// alternate, starting from `startHigh`.
	bool startHigh = false;
	int edges = 0;
	float edgeAgo[kMaxEdges] = {};

	void reset() {
		phase = 0.f;
		high = startHigh = false;
		sawOut.reset(0.f);
		pulseOut.reset(0.f);
		saw = pulse = 0.f;
		fell = false;
		edges = 0;
	}

	/** PHASE RESET: the capacitor just recharged, and no memory of the wave
	before. */
	void restart(float edge) {
		phase = 0.f;
		high = startHigh = edge < 0.f;
		sawOut.reset(0.f);
		pulseOut.reset(high ? 1.f : 0.f);
		saw = 0.f;
		pulse = high ? 1.f : 0.f;
		fell = false;
		edges = 0;
	}

	void flip(bool to, float ago) {
		high = to;
		pulseOut.step(to ? 1.f : -1.f, ago);
		if (edges < kMaxEdges)
			edgeAgo[edges++] = ago;
	}

	/** `inc` is the frequency over the sample rate, `edge` the point of the
	ramp where the pulse rises (0 or less: it is always high; it cannot be 1).
	`sync`: the other oscillator fell `syncAgo` samples (0..1) before the end
	of this sample. */
	void process(float inc, float edge, bool sync = false, float syncAgo = 0.f) {
		inc = clampf(inc, 0.f, 0.45f);
		float p = phase, t = 0.f;  // t: time since the last sample, 0..1
		startHigh = high;
		edges = 0;
		fell = false;
		// The threshold moved past the ramp without the ramp crossing it.
		bool now = p > edge;
		if (now != high)
			flip(now, 1.f);
		float syncAt = sync ? 1.f - clampf(syncAgo, 0.f, 1.f) : 2.f;
		for (int guard = 0; guard < 8; guard++) {
			// What comes first: the ramp reaching the threshold, its top, or the sync?
			float next = 1.f;
			int what = 0;
			if (inc > 0.f) {
				float top = t + (1.f - p) / inc;
				if (!high) {
					float cross = t + (edge - p) / inc;
					if (cross < next && cross <= top) {
						next = cross;
						what = 1;
					}
				}
				if (what == 0 && top < next) {
					next = top;
					what = 2;
				}
			}
			if (syncAt >= t && syncAt < next) {
				next = syncAt;
				what = 3;
			}
			if (what == 0)
				break;
			p += (next - t) * inc;
			t = next;
			float ago = 1.f - t;
			if (what == 1) {
				flip(true, ago);
			}
			else {
				if (what == 2) {
					sawOut.step(-1.f, ago);
					fell = true;
					fellAgo = ago;
				}
				else {
					sawOut.step(-p, ago);
					syncAt = 2.f;
				}
				p = 0.f;
				bool again = edge < 0.f;
				if (again != high)
					flip(again, ago);
			}
		}
		p += (1.f - t) * inc;
		phase = p;
		saw = sawOut.push(p);
		pulse = pulseOut.push(high ? 1.f : 0.f);
	}
};

// --- Ring modulator [Service 2.5.4 (2.2.4), B-II] ---------------------------------
// "Type: digital" [Service 1.9]: two CMOS gates (Z4B, Z4C) and Q20 "in an
// exclusive 'or' function" on the two pulse waves, pulse width included. The
// two pulses and their two inverses are averaged two by two (R94 to R97 150k)
// and the higher average goes to Q20 through CR8, CR9: its emitter, on R100
// and R101 (22k to +15 V and to 0 V), is at 13.8 V when the two pulses are
// alike and at 7.5 V when they differ.
static constexpr float kRingLow = 7.5f, kRingHigh = 15.f - 1.2f;

struct RingMod {
	Stepped out;
	float value = 1.f;  // 1 when the two pulses are alike; one sample late

	void reset() {
		out.reset(1.f);
		value = 1.f;
	}

	/** After the two oscillators have done their sample. */
	void process(const Vco& a, const Vco& b) {
		bool ha = a.startHigh, hb = b.startHigh;
		int i = 0, j = 0;
		while (i < a.edges || j < b.edges) {
			float ago;
			if (j >= b.edges || (i < a.edges && a.edgeAgo[i] >= b.edgeAgo[j])) {
				ha = !ha;
				ago = a.edgeAgo[i++];
			}
			else {
				hb = !hb;
				ago = b.edgeAgo[j++];
			}
			out.step(ha == hb ? 1.f : -1.f, ago);
		}
		value = out.push(ha == hb ? 1.f : 0.f);
	}
};

// --- Noise generator [Service 2.4.9, A-II] ----------------------------------------
// "Produces 10 VPP white and pink noise signals": the junction of Q5 in
// avalanche, a buffer, then Z5, which "amplifies and clips" it a hundred
// times (R42 1M, R43 10k). R44 1.5k, R45 2.2k and R37 2.2k divide its output:
// 0.37 of it is the white noise, +/-5 V when Z5 is against its supplies.
static constexpr float kNoiseTap = 2.2f / 5.9f;
// How hard Z5 clips is not written. If the noise before the clipping is twice
// what the amplifier can give (est.), both figures are met: the white noise is
// then +/-5 V most of the time, and the pink one, computed below from its
// filter, peaks at 5 V too.
static constexpr float kNoiseDrive = 2.f;
// C19 3300 pF on the divider: 43 kHz.
static constexpr float kNoiseHz = 1.f / (2.f * kPi * 3300e-12f * (1.5e3f * 4.4e3f / 5.9e3f));
// "Z3 filters the noise to provide pink noise": the middle of the divider
// through C13 0.1 uF and R35 100k (16 Hz) into an inverter whose feedback is
// R34 1M beside C9 1000 pF and beside R33 39k in series with C10 0.01 uF:
// 10 times at the bottom, falling from 14 Hz, level again from 408 Hz and
// falling again from 4.6 kHz. A staircase around -3 dB per octave.
static constexpr float kPinkGain = 10.f;
static constexpr float kPinkHighpassHz = 1.f / (2.f * kPi * 0.1e-6f * 100e3f);
static constexpr float kPinkPole1Hz = 14.05f, kPinkZeroHz = 408.1f, kPinkPole2Hz = 4634.f;
// The switch gives white or pink to the audio mixer; the sample and hold
// mixer always takes the pink one ("NOISE B") [A-II; Service 1.9].

struct NoiseGenerator {
	Random random;
	float tap = 0.f;          // the middle of the divider
	float coupling = 0.f, low = 0.f, shelf = 0.f;
	float kTap = 1.f, kCoupling = 0.f, kLow = 0.f, kShelf = 0.f;
	float white = 0.f, pink = 0.f;

	void setSampleRate(float sr) {
		auto k = [&](float hz) { return 1.f - std::exp(-2.f * kPi * hz / sr); };
		kTap = k(kNoiseHz);
		kCoupling = k(kPinkHighpassHz);
		kLow = k(kPinkPole1Hz);
		kShelf = k(kPinkPole2Hz);
	}

	void reset() {
		tap = coupling = low = shelf = white = pink = 0.f;
	}

	void process() {
		float z5 = clampf(kNoiseDrive * kRail * random.bell(), -kRail, kRail);
		tap += kTap * (z5 * 4.4f / 5.9f - tap);
		white = 0.5f * tap;
		coupling += kCoupling * (tap - coupling);
		low += kLow * (tap - coupling - low);
		shelf += kShelf * (low - shelf);
		const float r = kPinkPole2Hz / kPinkZeroHz;
		pink = clampf(kPinkGain * (r * low - (r - 1.f) * shelf), -kRail, kRail);
	}
};

// --- Sample and hold mixer [Service 2.5.1, B-II] -----------------------------------
// Two sliders (R1, R2, 100k linear), each into 100k (R3, R4) onto R5 10k, and
// Z1A with a gain of 5.7 (R7 47k, R6 10k): 0.475 of a source at the top, 2.5 V
// for a sawtooth. The first slider takes the sawtooth or the square of VCO 1,
// the second the pink noise or the square of VCO 2.
static constexpr float kShMixGain = 1.f + 47.f / 10.f;
/** What the mixer gives of the source of slider `x`, the other one at `other`. */
inline float shMixGain(float x, float other) {
	x = clampf(x, 0.f, 1.f);
	other = clampf(other, 0.f, 1.f);
	// Conductances in units of 1 / 100k.
	float mine = 1.f / (1.f + x * (1.f - x)), theirs = 1.f / (1.f + other * (1.f - other));
	return kShMixGain * x * mine / (10.f + mine + theirs);
}

// --- Audio mixer [C-II, C-I] ------------------------------------------------------
// Three sliders (R78 to R80, 100k audio): noise or ring modulator, VCO 1
// sawtooth or square, VCO 2 sawtooth or square. No amplifier: each wiper goes
// through a resistor straight into the input of the filter module.
//   Models 2810 to 2823: R1 to R3 680k, into the 3.3k of pin 1 of the 4035 or
//   of the 4075. A sawtooth arrives as 13 mV each way.
//   Model 2800: R1 to R3 100k, into the 100 ohm of pin 1 of the 4023: 2.6 mV.
// ("Change R1, 2, & 3 to 680K" is the first line of the field change that
// puts a 4075 in a 2800 [Service 1.4.3].)
enum FilterType { FILTER_4023, FILTER_4035, FILTER_4075 };

/** Volts at the input of the filter for one volt at the top of a slider. */
inline float mixSlider(float x, int type) {
	float a = taperA(x);
	if (type == FILTER_4023)
		return a * 100.f / (100.1e3f + 100e3f * a * (1.f - a));
	return a * 3.3e3f / (683.3e3f + 100e3f * a * (1.f - a));
}
// The sum goes through C13 and C1, 0.22 uF each, side by side, in front of
// the 3.3k: with the three 680k that is 1.6 Hz. On the model 2800 it is C1
// alone and the three 100k: 22 Hz, and the low notes lose a little there.
static constexpr float kMixHighpassHz = 1.f / (2.f * kPi * 0.44e-6f * (680e3f / 3.f + 3.3e3f));
static constexpr float kMixHighpassHz2800 = 1.f / (2.f * kPi * 0.22e-6f * (100e3f / 3.f + 100.f));
// EXT AUDIO INPUT: R22 82k to the same point, no slider: "500 millivolts for
// full output" [Service 1.9]. A Rack cable carries ten times that (est.):
// +/-5 V in is then one and a half times a sawtooth. The model 2800 had no
// such jack; the resistor is taken in the same proportion to its mixer (est.).
static constexpr float kExtGain = 0.1f * 3.3e3f / 85.3e3f;
static constexpr float kExtGain2800 = 0.1f * 100.f / (82e3f * 100.f / 680.f + 100.f);
// What starts an oscillation when nothing is fed to the filter: a microvolt
// of hiss at its input (est.).
static constexpr float kInputHiss = 1e-6f;

// --- Filter control [C-II] ----------------------------------------------------------
// The control input of the module (pin 4) is one of the 1.87k nodes above.
//   VCF FREQ   R72, 100k linear between 0 V and -15 V, into R10 150k: 10.4
//              octaves (the module wants a negative voltage to open). "Adjust
//              the VCF CUTOFF trimmer for a 62.5 msec. period, or 16 Hz" with
//              the slider down and RESONANCE at maximum [Service 3.4, 3.8]:
//              16 Hz to 22 kHz (the panel prints 16 Hz and 16 KHz).
// The trimmer is set on a filter that oscillates, and an oscillating filter
// is not where its poles are: the swing that holds it back also slows it, by
// 6 % in the 4023 and by 10 % in the 4075; in the 4035 the output capacitors,
// which turn the phase at 16 Hz, raise it by 15 % there. Where the poles are
// once the procedure has been followed, for each module (tools/calib.cpp
// does it and prints these figures):
static constexpr float kVcfBaseHz[3] = {17.08f, 13.88f, 17.79f};
static constexpr float kVcfFreqOct = 15.f * kOctaveOhm / 150e3f;
static constexpr float kVcfFreqLoad = 100.f / 150.f;
//   The three sliders under the filter (R81 to R83, 100k linear) are summed
//   by Z1 and reach pin 4 through R66 100k. The gain of Z1 is trimmed (R68
//   "VCF V/OCT") so that the first one, R4 100k, gives an octave per volt at
//   its top: "adjust the VCF FREQUENCY slider for 100 Hz [low C], adjust the
//   VCF V/OCT trimmer for 800 Hz [high C]" [Service 3.8].
//     1  KYBD CV, or the S/H MIXER (or the PEDAL)   R4 100k
//     2  S/H through R23 12k, or the LFO sine       R5 33k: 3 octaves per volt
//     3  ADSR or AR                                 R6 100k: 10 octaves
/** Octaves per volt of the first and third sliders. */
inline float vcfSlider(float x) {
	return loaded(x, 1.f);
}
/** Octaves per volt of the second one, on the LFO. */
inline float vcfSliderLfo(float x) {
	x = clampf(x, 0.f, 1.f);
	return x * 100.f / (33.f + 100.f * x * (1.f - x));
}
/** And on the sample and hold, behind its 12k. */
inline float vcfSliderSh(float x) {
	x = clampf(x, 0.f, 1.f);
	float open = 100.f * x / 112.f, source = 100.f * x * (12.f + 100.f * (1.f - x)) / 112.f;
	return open * 100.f / (33.f + source);
}

// --- High pass filter [C-II] --------------------------------------------------------
// One capacitor, C3 0.02 uF, between the filter and the amplifier, and to
// ground R13 1.8k in series with the slider R74, "1M AUD, HPF CUTOFF (REVERSE
// TAPER)", beside the megohm of the amplifier input: 6 dB per octave, from
// 16 Hz with the slider down (the panel prints 16 Hz) to 4.4 kHz at the top
// (the panel prints 16 KHz; these parts do not give it).
/** Corner of the high pass filter for a position of its slider. */
inline float hpfHz(float x) {
	float slider = 1.8e3f + 1e6f * taperA(1.f - clampf(x, 0.f, 1.f));
	float ohm = slider * 1.033e6f / (slider + 1.033e6f);
	return 1.f / (2.f * kPi * 0.02e-6f * ohm);
}

// --- Amplifier [Service 2.3.2, 3.8, C-II, C-I] --------------------------------------
// A CA3080 (Z2). Its + input takes the signal divided by R16 1M and R17 33k:
// 1/31. The model 2800 divides by R16 1M and R17 3.3k, ten times more, and
// the 4023 gives it twice the voltage: the amplifier of the later boards
// works five times nearer to where its input pair bends (Iabc tanh(v / 2 Vt)),
// and rounds the peaks of a resonant filter. With FILTER TYPE on I the
// divider and the load are those of the model 2800: it is its filter board,
// input resistors, resonance slider and amplifier input, that is exchanged.
static constexpr float kVcaDivider = 33.f / 1033.f, kVcaDivider2800 = 3.3f / 1003.3f;
// Its current comes from Q1, base on 0 V, emitter on the two controls:
//   VCA GAIN  R75, 100k linear between +15 V and 0 V, into R8 68k
//   AR or ADSR, through the slider R84 (100k audio) into R7 47k
// Nothing flows until the sum lifts the emitter a diode above 0 V: with VCA
// GAIN down, the envelope must pass 1.1 V of its 10 V before the amplifier
// opens, which is what shuts it completely at the end of a release.
static constexpr float kVcaNodeVolts = 0.6f;
/** Amperes of the VCA GAIN slider (negative at the bottom). */
inline float vcaGainAmps(float x) {
	x = clampf(x, 0.f, 1.f);
	return (15.f * x - kVcaNodeVolts) / (68e3f + 100e3f * x * (1.f - x));
}
// The output current goes into R18 and the VCA GAIN trimmer.
//   Models 2810 to 2823: "VCO 1 square wave to the audio mixer, VCF FREQUENCY
//   and VCA GAIN at maximum: adjust the VCA GAIN trimmer so that the amplitude
//   of the waveform on the output is 2 VPP" [Service 3.8]: 11.7k (R18 4.7k and
//   R69 25k allow 4.7k to 29.7k).
//   Model 2800: "so that the amplitude on the output is the same as [at pin
//   10 of the 4023]" [Service 3.4]: 74k (R18 39k and T1 100k).
static constexpr float kVcaLoad = 11.65e3f, kVcaLoad2800 = 74.2e3f;
// Then the follower Q2, C4 0.22 uF and R65 1k to the output jack, "100K
// impedance" [Service 1.9]: 7 Hz.
static constexpr float kOutHighpassHz = 1.f / (2.f * kPi * 0.22e-6f * 101e3f);
// Volts of Rack for a volt at the output: what makes one sawtooth, its mixer
// slider and the envelope slider of the amplifier at the top, the filter
// open, +/-5 V (est.: the machine gives 1 V there, 1.5 V on the model 2800).
static constexpr float kOutScale[3] = {3.46f, 4.97f, 5.05f};

// --- The voice -------------------------------------------------------------------

/** The sliders and switches of the sound path. Sliders are 0..1; switches
are 1 in their upper position, as on the panel. Nothing but floats: the voice
compares two of these to know whether a control moved. */
struct VoiceParams {
	// VCO 1
	float coarse1 = kCoarseDefault, fine1 = 0.5f;
	float fm1a = 0.f, fm1aSine = 1.f;   // LFO sine (up) or LFO square
	float fm1b = 0.f, fm1bSh = 1.f;     // S/H (up) or ADSR
	float pw1 = 0.f;
	float pwm1 = 0.f, pwm1Lfo = 1.f;    // LFO sine (up) or ADSR
	float kybd1 = 1.f;                  // AUDIO KYBD ON (up) or LF KYBD OFF
	// VCO 2
	float coarse2 = kCoarseDefault, fine2 = 0.5f;
	float fm2a = 0.f, fm2aSine = 1.f;   // LFO sine (up) or S/H MIXER OR PEDAL
	float fm2b = 0.f, fm2bSh = 1.f;
	float pw2 = 0.f;
	float pwm2 = 0.f, pwm2Lfo = 1.f;
	float syncOff = 1.f;                // SYNC OFF (up) or ON
	// Noise, sample and hold mixer
	float noiseWhite = 1.f;             // WHITE (up) or PINK
	float shA = 0.f, shASaw = 1.f;      // VCO 1 sawtooth (up) or square
	float shB = 0.f, shBNoise = 1.f;    // NOISE GEN (up) or VCO 2 square
	// Audio mixer
	float mixNoise = 0.f, mixIsNoise = 1.f;  // NOISE (up) or RING MOD
	float mix1 = 1.f, mix1Saw = 1.f;         // sawtooth (up) or square
	float mix2 = 0.f, mix2Saw = 1.f;
	// Filter
	float vcfFreq = 1.f, vcfRes = 0.f;
	float vcf1 = 0.f, vcf1Kybd = 1.f;   // KYBD CV (up) or S/H MIXER OR PEDAL
	float vcf2 = 0.f, vcf2Sh = 1.f;     // S/H (up) or LFO sine
	float vcf3 = 0.f, vcf3Adsr = 1.f;   // ADSR (up) or AR
	float hpf = 0.f;
	// Amplifier
	float vcaGain = 0.f;
	float vcaEnv = 1.f, vcaAr = 1.f;    // AR (up) or ADSR
	// Added for Rack
	float filterType = (float) FILTER_4035;
	float phaseReset = 0.f;
};

/** What reaches the voice at each sample. */
struct VoiceInputs {
	float kbdCv = 0.f;        // keyboard voltage after portamento, transpose and bend; 0 V = low C
	float second = 0.f;       // second voice: what VCO 2 gets on top of it
	float lfoSine = 0.f;      // volts
	float lfoSquare = 0.f;    // volts, 0 or 13.4
	float sh = 0.f;           // output of the sample and hold, after its lag
	float adsr = 0.f, ar = 0.f;  // 0..10 V
	float pedal = 0.f;        // PEDAL jack, volts...
	bool pedalOn = false;     // ...when a plug is in: it takes the place of the S/H mixer
	float ext = 0.f;          // EXT AUDIO INPUT, volts of Rack
	bool noteOn = false;      // a keyboard trigger at this sample
};

/** A lowpass (windowed sinc, Kaiser, 80 dB) that brings the voice back to the
audio rate: flat up to 20 kHz at 48 kHz, shut above half the output rate, one
sample kept out of `factor`. It delays the output by 30 samples of the audio
rate, 0.6 ms. (The filter of PROONE/src/dsp/Voice.hpp, for any factor.) */
struct Decimator {
	static constexpr int kMaxTaps = 241, kSize = 256;
	float h[kMaxTaps] = {};
	float line[kSize] = {};
	int taps = 1, at = 0;

	void design(int factor) {
		taps = factor > 1 ? 60 * factor + 1 : 1;
		const int mid = taps / 2;
		// The corner, in cycles per sample of the fast rate.
		const double beta = 8.0, cut = 22.0 / (48.0 * factor), pi = 3.141592653589793;
		auto bessel = [](double x) {
			double sum = 1.0, term = 1.0;
			for (int k = 1; k < 30; k++) {
				term *= (x / (2.0 * k)) * (x / (2.0 * k));
				sum += term;
			}
			return sum;
		};
		double total = 0.0;
		double c[kMaxTaps];
		for (int i = 0; i < taps; i++) {
			int n = i - mid;
			double sinc = n == 0 ? 2.0 * cut : std::sin(2.0 * pi * cut * n) / (pi * n);
			double r = mid > 0 ? (double) n / mid : 0.0;
			c[i] = sinc * bessel(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / bessel(beta);
			total += c[i];
		}
		for (int i = 0; i < taps; i++)
			h[i] = (float) (c[i] / total);
		reset();
	}

	void reset() {
		for (float& v : line)
			v = 0.f;
	}
	void push(float v) {
		at = (at + 1) & (kSize - 1);
		line[at] = v;
	}
	float out() const {
		float acc = 0.f;
		for (int i = 0; i < taps; i++)
			acc += h[i] * line[(at - i) & (kSize - 1)];
		return acc;
	}
};

struct Voice {
	float sampleRate = 48000.f, dt = 1.f / 48000.f;
	int oversample = 4;
	float fastRate = 192000.f, fastDt = 1.f / 192000.f;
	Vco vco1, vco2;
	// Octaves added to each VCO by the host (PushRack's analog drift). 0
	// here: as the replica.
	float drift[2] = {};
	RingMod ring;
	NoiseGenerator noise;
	Random hiss;
	Arp4023 f4023;
	Arp4035 f4035;
	Arp4075 f4075;
	Decimator down;
	float mixDc = 0.f;        // C13, C1
	float hpfLow = 0.f;       // C3
	float outLow = 0.f;       // C4
	float shMix = 0.f;        // output of the sample and hold mixer, volts
	bool cold = true;         // nothing has been played since the reset
	VoiceParams last;
	bool fresh = true;

	// What the sliders come to, recomputed when one of them moves.
	int type = FILTER_4035;
	float oct1 = 0.f, oct2 = 0.f;
	float fm1a = 0.f, fm1b = 0.f, fm2a = 0.f, fm2b = 0.f;
	float edge1 = 0.5f, edge2 = 0.5f;
	float pwm1Gain = 0.f, pwm1Rest = 0.f, pwm2Gain = 0.f, pwm2Rest = 0.f;
	float shGainA = 0.f, shGainB = 0.f;
	float mixGainN = 0.f, mixGain1 = 0.f, mixGain2 = 0.f, extGain = 0.f;
	float kMixDc = 0.f;
	float vcfOct = 0.f, vcfGain1 = 0.f, vcfGain2 = 0.f, vcfGain3 = 0.f;
	float resonance = 0.f;
	float kHpf = 0.f, kOut = 0.f;
	float gainAmps = 0.f, envGain = 0.f, envOhm = 47e3f;
	float vcaDivider = kVcaDivider, vcaLoad = kVcaLoad;
	float maxHz = 30000.f;

	// Taps, read-only on the signal path, for the tests: the two oscillators
	// (hertz, and the point where the pulse rises), the input of the filter
	// (volts at pin 1), its output (pin 10), the cutoff asked and the current
	// of the amplifier.
	float tapHz1 = 0.f, tapHz2 = 0.f, tapEdge1 = 0.5f, tapEdge2 = 0.5f;
	float tapMix = 0.f, tapFilter = 0.f, tapCutoff = 0.f, tapVcaAmps = 0.f;
	float tapWhite = 0.f, tapPink = 0.f, tapRing = 0.f, tapSaw1 = 0.f, tapPulse1 = 0.f;

	Voice() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(std::isfinite(sr) ? sr : 48000.f, 8000.f, 768000.f);
		dt = 1.f / sampleRate;
		oversample = sampleRate < 60000.f ? 4 : (sampleRate < 120000.f ? 2 : 1);
		fastRate = sampleRate * oversample;
		fastDt = 1.f / fastRate;
		noise.setSampleRate(fastRate);
		f4035.setSampleRate(fastRate);
		f4075.setSampleRate(fastRate);
		down.design(oversample);
		kOut = 1.f - std::exp(-2.f * kPi * kOutHighpassHz * dt);
		maxHz = std::min(30000.f, kMaxCutoffPerRate * fastRate);
		fresh = true;
	}

	void reset() {
		vco1.reset();
		vco2.reset();
		ring.reset();
		noise.reset();
		f4023.reset();
		f4035.reset();
		f4075.reset();
		down.reset();
		mixDc = hpfLow = outLow = shMix = 0.f;
		cold = true;
	}

	/** The sliders moved: what they come to. */
	void update(const VoiceParams& p) {
		type = (int) clampf(std::round(p.filterType), 0.f, 2.f);
		oct1 = coarseOct(p.coarse1) + kFineOct * (2.f * clampf(p.fine1, 0.f, 1.f) - 1.f);
		oct2 = coarseOct(p.coarse2) + kFineOct * (2.f * clampf(p.fine2, 0.f, 1.f) - 1.f);
		fm1a = kFmOctPerVolt * (p.fm1aSine > 0.5f ? fmSlider(p.fm1a) : fmSquareSlider(p.fm1a));
		fm1b = kFmOctPerVolt * fmSlider(p.fm1b);
		fm2a = kFmOctPerVolt * fmSlider(p.fm2a);
		fm2b = kFmOctPerVolt * fmSlider(p.fm2b);
		edge1 = pulseEdge(p.pw1);
		edge2 = pulseEdge(p.pw2);
		auto pwm = [](float x, float& gain, float& rest) {
			float a = taperA(x), ohm = 56e3f + 100e3f * a * (1.f - a);
			gain = a / (ohm * kPwUnitAmps);
			rest = (kPwNodeVolts / 56e3f - kPwNodeVolts / ohm) / kPwUnitAmps;
		};
		pwm(p.pwm1, pwm1Gain, pwm1Rest);
		pwm(p.pwm2, pwm2Gain, pwm2Rest);
		shGainA = shMixGain(p.shA, p.shB);
		shGainB = shMixGain(p.shB, p.shA);
		mixGainN = mixSlider(p.mixNoise, type);
		mixGain1 = mixSlider(p.mix1, type);
		mixGain2 = mixSlider(p.mix2, type);
		extGain = type == FILTER_4023 ? kExtGain2800 : kExtGain;
		float mixHz = type == FILTER_4023 ? kMixHighpassHz2800 : kMixHighpassHz;
		kMixDc = 1.f - std::exp(-2.f * kPi * mixHz * fastDt);
		vcfOct = kVcfFreqOct * loaded(p.vcfFreq, kVcfFreqLoad);
		vcfGain1 = vcfSlider(p.vcf1);
		vcfGain2 = p.vcf2Sh > 0.5f ? vcfSliderSh(p.vcf2) : vcfSliderLfo(p.vcf2);
		vcfGain3 = vcfSlider(p.vcf3);
		resonance = type == FILTER_4023 ? resonanceFraction4023(p.vcfRes) : resonanceFractionII(p.vcfRes);
		kHpf = 1.f - std::exp(-2.f * kPi * hpfHz(p.hpf) * fastDt);
		gainAmps = vcaGainAmps(p.vcaGain);
		float a = taperA(p.vcaEnv);
		envGain = a;
		envOhm = 47e3f + 100e3f * a * (1.f - a);
		vcaDivider = type == FILTER_4023 ? kVcaDivider2800 : kVcaDivider;
		vcaLoad = type == FILTER_4023 ? kVcaLoad2800 : kVcaLoad;
	}

	/** Amperes into the CA3080 for an envelope, volts. */
	float vcaAmps(float env) const {
		return std::max(0.f, gainAmps + (env * envGain - kVcaNodeVolts) / envOhm);
	}

	/** Hertz for a sum of control voltages, in octaves from 20 Hz. */
	static float vcoHz(float oct) {
		return kVcoBaseHz * std::exp2(clampf(oct, kVcoFloorOct, kVcoTopOct));
	}

	float process(const VoiceParams& p, const VoiceInputs& in) {
		if (fresh || std::memcmp(&p, &last, sizeof(VoiceParams)) != 0) {
			bool typeChanged = fresh || p.filterType != last.filterType;
			last = p;
			fresh = false;
			update(p);
			if (typeChanged) {
				// Another board: its capacitors are where the sound left them.
				f4023.reset();
				f4035.reset();
				f4075.reset();
				hpfLow = 0.f;
			}
		}
		bool kybd1 = p.kybd1 > 0.5f, sync = p.syncOff < 0.5f;
		bool mixIsNoise = p.mixIsNoise > 0.5f, noiseWhite = p.noiseWhite > 0.5f;
		bool mix1Saw = p.mix1Saw > 0.5f, mix2Saw = p.mix2Saw > 0.5f;
		bool shASaw = p.shASaw > 0.5f, shBNoise = p.shBNoise > 0.5f;

		// --- Oscillators: what does not move within a sample --------------------
		float kbd = clampf(in.kbdCv, -12.f, 12.f);
		float adsrFm = std::max(0.f, in.adsr - kFmDiodeVolts);
		float octA = (kybd1 ? kbd : kLfOct) + oct1
			+ fm1a * (p.fm1aSine > 0.5f ? in.lfoSine : in.lfoSquare)
			+ fm1b * (p.fm1bSh > 0.5f ? in.sh : adsrFm);
		float octB = kbd + clampf(in.second, -12.f, 12.f) + oct2
			+ fm2b * (p.fm2bSh > 0.5f ? in.sh : adsrFm);
		// The first slider of VCO 2 takes the mixer of the sample and hold as it
		// is, at audio rate, unless a pedal is plugged in.
		bool fmAudio = false;
		if (p.fm2aSine > 0.5f)
			octB += fm2a * in.lfoSine;
		else if (in.pedalOn)
			octB += fm2a * sane(in.pedal);
		else
			fmAudio = fm2a > 0.f;
		octA += drift[0];
		octB += drift[1];
		float hz1 = vcoHz(octA), hz2 = vcoHz(octB);

		float adsrPw = kAdsrInverter * in.adsr;
		float e1 = std::min(kPwMax, edge1 - pwm1Gain * (p.pwm1Lfo > 0.5f ? -in.lfoSine : adsrPw) - pwm1Rest);
		float e2 = std::min(kPwMax, edge2 - pwm2Gain * (p.pwm2Lfo > 0.5f ? -in.lfoSine : adsrPw) - pwm2Rest);

		// --- Filter ---------------------------------------------------------------
		// Z1 cannot give more than its supplies: 13 octaves either way.
		float vcfMod = vcfGain2 * (p.vcf2Sh > 0.5f ? in.sh : in.lfoSine)
			+ vcfGain3 * (p.vcf3Adsr > 0.5f ? in.adsr : in.ar);
		bool vcfAudio = false;
		if (p.vcf1Kybd > 0.5f)
			vcfMod += vcfGain1 * kbd;
		else if (in.pedalOn)
			vcfMod += vcfGain1 * sane(in.pedal);
		else
			vcfAudio = vcfGain1 > 0.f;
		auto cutoff = [&](float mod) {
			float hz = kVcfBaseHz[type] * std::exp2(clampf(vcfOct + clampf(mod, -kRail, kRail), -6.f, 14.f));
			if (type == FILTER_4075)
				hz = cutoff4075(hz);
			else if (type == FILTER_4023)
				hz = std::min(hz, k23MaxHz);
			return clampf(hz, 0.5f, maxHz);
		};
		float hz = cutoff(vcfMod);
		float wT = 2.f * kPi * hz * fastDt;

		// --- Amplifier ---------------------------------------------------------------
		float amps = vcaAmps(p.vcaAr > 0.5f ? in.ar : in.adsr);
		float level = amps * vcaLoad;
		float ext = extGain * sane(in.ext);

		// Where the mean of the waves leaves the capacitors of the mixer.
		auto rest = [&]() {
			float w1 = 1.f - clampf(e1, 0.f, 1.f), w2 = 1.f - clampf(e2, 0.f, 1.f);
			float alike = w1 * w2 + (1.f - w1) * (1.f - w2);
			float n = mixIsNoise ? 0.f : kRingLow + (kRingHigh - kRingLow) * alike;
			float a = mix1Saw ? 0.5f * kSawVolts : kPulseVolts * w1;
			float b = mix2Saw ? 0.5f * kSawVolts : kPulseVolts * w2;
			return mixGainN * n + mixGain1 * a + mixGain2 * b;
		};
		// A module that has just been created is a machine that has been
		// switched on for a while: the first note has no thump.
		if (cold) {
			cold = false;
			mixDc = rest();
		}

		// --- PHASE RESET (added) ----------------------------------------------------
		// Both capacitors recharged at the note. If the amplifier is shut at that
		// moment nothing of what the filter holds can be heard: everything behind
		// the oscillators is put where silence would leave it, so that nothing of
		// the note before colours the attack and one note is the next one, sample
		// for sample. If it is open (notes that touch, a long release, VCA GAIN
		// raised), the filter is left alone: emptying it would click.
		if (p.phaseReset > 0.5f && in.noteOn) {
			vco1.restart(e1);
			vco2.restart(e2);
			ring.reset();
			if (tapVcaAmps <= 0.f) {
				f4023.reset();
				f4035.reset();
				f4075.reset();
				noise.reset();
				noise.random = Random();
				hiss = Random();
				mixDc = rest();
				hpfLow = outLow = shMix = 0.f;
				down.reset();
			}
		}
		tapVcaAmps = amps;

		for (int n = 0; n < oversample; n++) {
			vco1.process(hz1 * fastDt, e1);
			float f2 = fmAudio ? vcoHz(octB + fm2a * shMix) : hz2;
			vco2.process(f2 * fastDt, e2, sync && vco1.fell, vco1.fellAgo);
			ring.process(vco1, vco2);
			noise.process();

			float saw1 = kSawVolts * vco1.saw, pulse1 = kPulseVolts * vco1.pulse;
			float saw2 = kSawVolts * vco2.saw, pulse2 = kPulseVolts * vco2.pulse;
			float ringVolts = kRingLow + (kRingHigh - kRingLow) * ring.value;

			// The mixer of the sample and hold.
			shMix = clampf(shGainA * (shASaw ? saw1 : pulse1) + shGainB * (shBNoise ? noise.pink : pulse2),
				-kRail, kRail);

			// Audio mixer, straight into the filter module.
			float mix = mixGainN * (mixIsNoise ? (noiseWhite ? noise.white : noise.pink) : ringVolts)
				+ mixGain1 * (mix1Saw ? saw1 : pulse1) + mixGain2 * (mix2Saw ? saw2 : pulse2) + ext;
			mixDc += kMixDc * (mix - mixDc);
			float vin = mix - mixDc + kInputHiss * hiss.uniform();

			if (vcfAudio) {
				hz = cutoff(vcfMod + vcfGain1 * shMix);
				wT = 2.f * kPi * hz * fastDt;
			}
			float out;
			if (type == FILTER_4023)
				out = f4023.process(vin, wT, resonance);
			else if (type == FILTER_4035)
				out = f4035.process(vin, wT, resonance);
			else
				out = f4075.process(vin, wT, resonance);

			// High pass filter, then the amplifier.
			hpfLow += kHpf * (out - hpfLow);
			float hp = out - hpfLow;
			down.push(level * tanhFast(hp * vcaDivider / kTwoVt));

			if (n == oversample - 1) {
				tapHz1 = hz1;
				tapHz2 = f2;
				tapEdge1 = e1;
				tapEdge2 = e2;
				tapMix = vin;
				tapFilter = out;
				tapCutoff = hz;
				tapWhite = noise.white;
				tapPink = noise.pink;
				tapRing = ringVolts;
				tapSaw1 = saw1;
				tapPulse1 = pulse1;
			}
		}
		float y = down.out();
		outLow += kOut * (y - outLow);
		// Once the amplifier is shut, what C4 holds is soon nothing.
		if (amps <= 0.f && std::fabs(outLow) < 1e-9f)
			outLow = 0.f;
		return (y - outLow) * kOutScale[type];
	}
};

}  // namespace odyssey
