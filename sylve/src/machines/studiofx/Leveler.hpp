// The LA-2A levelling amplifier: a resistive divider whose lower leg is the
// photo-resistor of the T4 cell, a side chain that lights the cell from the
// signal itself, and a tube line amplifier. Nothing here knows about Rack.
//
// Documents (ref/):
//   [M]  Teletronix "Instruction manual, Leveling amplifier model LA-2A",
//        Babcock Electronics, 3-66 (LA-2A_teletronix_manual.pdf): the
//        specifications p.2-3, the circuit description p.3-4, figure 1 p.8,
//        the schematic S-1014-1 p.9 and the addendum of 11-66 p.10;
//   [UA] Universal Audio "LA-2A user's guide" rev 1.3 (la2a_ua_manual.pdf):
//        theory of operation p.8-11 (figures 5 and 6 repeat the values of the
//        schematic);
//   [P]  J. F. Lawrence, US patent 3,258,707, "Variable gain amplifier system
//        utilizing a solid electroluminescent cell", 1966, the patent named
//        on the schematic (web/patent_US3258707.txt): the cell goes "from
//        many megohms in darkness to only a few hundred ohms";
//   [J]  A. Moore, "Objective analysis and perceptual evaluation of LA-2A
//        compressors and vocal recordings", J. Audio Eng. Soc. 74, 2026,
//        accepted manuscript (Moore_JAES_2026_LA-2A_objective_analysis_AAM
//        .pdf): six units measured, three Teletronix and three reissues;
//        response p.4 table 1, harmonics under 6 dB of reduction p.5 table 2,
//        times of a tone burst p.6 table 3;
//   [K]  Kenetek (maker of T4B cells) on groupdiy.com, thread 72265
//        (web/groupdiy_kenetek_t4b_72265.txt): the T4A and the T4B until
//        about 1969 hold a fast Clairex CL705 in parallel with the CL505 of
//        the audio path, "a dual time constant"; attack and release of a
//        cell go together;
//   [G]  groupdiy.com threads 79347, 50129 and 86194 (web/groupdiy_*.txt):
//        how the LIMIT / COMPRESS switch is wired on the later drawings.
//
// 1. The divider (schematic [M] p.9, [UA] fig.5). The secondary of the input
//    transformer T1, loaded by R5 68k, feeds R6 68k, then R7 2.7k, then the
//    photo-resistor of T4 (pins 7-8) to ground; the GAIN pot R1 100k lies
//    across the photo-resistor and its wiper goes to the grid of V1. The
//    PEAK REDUCTION pot R2 100k hangs from the side-chain tap to ground.
//    With Rc the photo-resistor and Rp = Rc || R1:
//      - tap on the junction R6/R7, as drawn in S-1014-1:
//          Zj = R2 || (R7 + Rp),  tap = Zj / (R6 + Zj),
//          audio = tap * Rp / (R7 + Rp)
//      - tap on the photo-resistor (after R7):
//          Zn = Rp || R2,  audio = tap = Zn / (R6 + R7 + Zn)
//    The second is a pure feedback compressor. In the first the side chain
//    keeps R7 / (R6 + R7) of the input however dark the audio node gets: a
//    feed-forward part that takes over at deep reduction and flattens the
//    curve. S-1014-1 (before serial 572, a limiter only: "the curve becomes
//    horizontal", [M] p.3) has the first; the LIMIT / COMPRESS switch of the
//    addendum ([M] p.10) "adjacent to the T4 socket" is then the choice
//    between the two taps. The copy of the schematic in the archive has the
//    switch pencilled across R7 with the labels the other way round. Those
//    who have read the later UREI drawing say the same thing as the circuit
//    ([G]: "in the compress position (switch closed) the sidechain signal is
//    derived directly across the opto ... in the limit position (switch open)
//    it is taken from the junction of the two resistors"): the labels follow
//    the circuit. The UREI drawing itself was not found.
//
// 2. The cell. Its conductance is the dark conductance plus a part that
//    grows as a power n of the voltage on the electro-luminescent panel:
//    1 / Rc = 1 / Rdark + y / R6, y = (drive)^n. For a feedback compressor
//    with that law the output grows as the input to the power 1 / (n + 1):
//    the addendum gives "a slope of approximately 3:1" in COMPRESS, hence
//    n = 2. With n = 2 and the tap before R7 the same circuit gives, with no
//    other constant, a curve that bends over 15 dB and then rises by less
//    than 1 dB for 20 dB of input: figure 1 and "the input increases an
//    additional 20 dB, but the output increases less than 1 dB" ([M] p.3).
//
// 3. Time. [M] p.2: "release time approximately 0.06 seconds for 50 %
//    release, 0.5 to 5 seconds for complete release depending upon amount of
//    previous reduction"; [UA] p.10: "it releases quickly (40-80
//    milliseconds) to approximately half ... The remainder can take place
//    over as much as several seconds", and the memory: "the release time is
//    slower if the unit has either been in compression for a while, or the
//    amount of compression is large". Neither manual gives the attack of
//    the cell (the 10 microseconds of [M] p.2 are those of the lamp alone);
//    the 10 ms usually quoted for the unit ("average attack time", in the
//    later descriptions of the maker) is taken as the target. [M] p.4, in
//    the circuit description, gives the longer figure for the tail: "about
//    60 milliseconds for 50 % release, and then a gradual release over a
//    period of 1 to 15 seconds to the point of complete release". The model
//    has a fast state and two slow ones, see Cell below; their time
//    constants are fitted to those figures and are (est.) as constants. No
//    document gives a curve of resistance against time or against the
//    voltage on the panel: the makers of replacement cells show such curves
//    as pictures only.
//
// 4. What the six units of [J] add (measured, +4 dBu in, 6 dB of reduction):
//    a third harmonic of -28 to -41 dB under the fundamental (median -33.5
//    dB, 2.1 %), the same from 63 Hz to 1 kHz, and a second one of -51 to
//    -75 dB. A third harmonic that does not depend on the frequency is not
//    the cell following the wave (that one falls 6 dB per octave and is in
//    the model already): it is a curvature of the cell itself, whose
//    current rises a little faster than the voltage across it. The size is
//    from [J]; the law (a conductance that grows as the square of the
//    voltage, then levels) is (est.). And the low end: half of the units
//    are 0.5 dB down at 30 Hz and 2.2 to 2.5 dB down "below 30 Hz", which
//    is what a second-order high-pass at 18 Hz does if the second figure is
//    read at 20 Hz, the bottom of the sweep (that reading is (est.)).
#pragma once
#include "Common.hpp"

namespace la2a {

using sfx::clampf;

// --- The divider ([M] p.9) -------------------------------------------------
static constexpr float kR6 = 68e3f;
static constexpr float kR7 = 2.7e3f;
static constexpr float kR1 = 100e3f;     // GAIN
static constexpr float kR2 = 100e3f;     // PEAK REDUCTION
// A cadmium sulphide cell in the dark: "many megohms" ([P]); the Clairex
// sheet of the CL700 series (Clairex_CL700.pdf) gives at least 18.7 M, 5 s
// after the light, for the CL705HL that [K] and the opened cells of
// IGS_T4Bx.pdf name. 10 M (est.); against the 100 k of R1 the value hardly
// matters.
static constexpr float kDark = 10e6f;
// The least resistance of the lit cell: it sets the most reduction the unit
// can give. [P]: "only a few hundred ohms when excited by light". 200 ohms,
// the low end of that, lets the unit reach the "up to 40 dB" of [M] p.2 at
// +24 dBu (tests) and keeps LIMIT level up to there; the figure itself is
// (est.) inside what [P] says.
static constexpr float kLit = 200.f;
// The curvature of the lit cell, see 4 at the head of the file: its
// conductance grows by kBend times the square of the voltage across it, and
// by no more than kBendMost. The voltage is counted in volts of Rack at the
// input (the real cell sees 9.1 times the line voltage, T1 being 600 ohms to
// 50 k). kBend is fitted to the median of [J] table 2, a third harmonic of
// 2.1 % at 1 kHz, +4 dBu and 6 dB of reduction (tests); kBendMost is (est.).
static constexpr float kBend = 0.215f;
static constexpr float kBendMost = 1.f;

// --- The cell --------------------------------------------------------------
// n = 2 from the 3:1 slope of the addendum, see the head of the file.
// Side-chain gain: fitted so that, PEAK REDUCTION fully up, 1 dB of reduction
// is reached by a 1 kHz sine of -30 dBm, the "breakaway point" of figure 1
// ([M] p.3 and p.8). That the figure was drawn with the control fully up is
// (est.). In volts of Rack at the tap, see sfx::voltsOfDbu.
static constexpr float kDrive = 17.2f;
// EL phosphor and first lag of the cell: smooths the rectified drive (est.).
static constexpr float kGlowSeconds = 0.002f;
// Rise of the fast state. A signal that jumps 10 dB over what the unit lets
// through gives ten times the light the cell needs in the end, so the cell is
// there long before one time constant: with 80 ms, 63 % of a 10 dB reduction
// is reached in 10 ms (tests); sooner for a larger jump, as on a real cell.
static constexpr float kAttackSeconds = 0.080f;
// Fall of the fast state: 10 dB of reduction halves when the conductance
// has fallen to 0.36, one time constant: the 0.06 s of [M] p.2.
static constexpr float kReleaseSeconds = 0.060f;
// The slow state follows the fast one: it fills while the light is on
// ("how long light had been shining on it and how bright") and empties in
// seconds; the cell keeps the fraction kMemory of it. Fitted so that, after
// a few seconds of 10 dB of reduction, the first half goes in about 60 ms
// and the rest in 2 to 5 s; after a short burst nearly all of it goes at
// once. All three (est.).
static constexpr float kMemoryFillSeconds = 1.5f;
static constexpr float kMemoryEmptySeconds = 1.5f;
static constexpr float kMemory = 0.28f;
// A second, deeper memory, for the "1 to 15 seconds" of [M] p.4: it takes
// many seconds of light to fill and empties more slowly still, so that only
// a long and heavy passage leaves a tail of ten seconds or more, while 10 dB
// held for a few seconds are still gone in less than 5 s ([M] p.2). All
// three (est.), fitted to those two ranges (tests).
static constexpr float kDeepFillSeconds = 8.f;
static constexpr float kDeepEmptySeconds = 4.5f;
static constexpr float kDeepMemory = 0.07f;

// --- The side chain ----------------------------------------------------------
// R37, "LIM. RESP." on the schematic, a 1 M rheostat on the rear panel with
// C12 0.001 uF across it, between the plates of V3 (through C9) and the 1 M of
// R3 ([M] p.9, [UA] fig.6). At zero the side chain is flat, the factory
// setting ([UA] p.4). With the whole megohm the lows reach the driver through
// R37 / R3, 6 dB down, and the highs through C12, untouched: a shelf between
// 159 Hz and 318 Hz. [M] p.7 says of the control that it "will provide
// approximately 10 dB more reduction at 15 kc than at frequencies below
// 1 kc": the three values of the drawing give less than that (tests), and
// what else shapes the side chain (the cathode capacitor C8 of V3, the panel
// as a load of the 6AQ5) is in no document as a response. The model is the
// network of the drawing. That the track of R37 is linear is (est.).
static constexpr float kR37 = 1e6f;
static constexpr float kR3 = 1e6f;
static constexpr float kC12 = 1e-9f;

// --- The amplifier ---------------------------------------------------------
// [M] p.2: gain 40 dB +/- 1 dB (GAIN fully up, no reduction).
static constexpr float kMaxGain = 100.f;
// The GAIN position where the unit neither amplifies nor attenuates a signal
// under the threshold: audioTaper = 1 / 100.
static constexpr float kUnityGainKnob = 0.13376f;
// [M] p.2: "less than 0.35 % total harmonics at +10 dBm and less than 0.75 %
// at +16 dBm", +16 dBm being the largest peaks. A single-ended voltage
// amplifier inside 20 dB of feedback mostly makes a second harmonic, which
// grows as the level: y = x + a x^2 gives a second harmonic of a A / 2.
// 0.25 % at +10 dBm (9.98 V in Rack) -> a = 5e-4 / V. (est.) under the
// documented bound.
static constexpr float kSecond = 5.0e-4f;
// Above +16 dBm (19.9 V) the amplifier runs out: ceiling 36 V (est.), with
// the sharp knee of sfx::softCeiling, which leaves the total under 0.75 % at +16 dBm (tests).
static constexpr float kCeiling = 36.f;
// The low end of the output: [M] p.2 says +/-0.1 dB from 30 c/s, the units
// of [J] table 1 do not do it: -0.50, -0.50 and -0.71 dB at the worst between
// 30 Hz and 15 kHz, and -2.21, -2.45 and -2.31 dB "below 30 Hz" for the three
// whose main fault is there. A second-order high-pass of 18 Hz with no peak
// (the output transformer on its coupling capacitor) is 0.5 dB down at 30 Hz
// and 2.2 dB down at 20 Hz. The measured units are followed; that their
// second figure is the one at 20 Hz is (est.). The other three units lose
// 1 to 5 dB at the top instead, above 14 kHz: not modelled.
static constexpr float kLowCornerHz = 18.f;

// --- Meter and CV ----------------------------------------------------------
static constexpr float kCvPerDb = 0.25f;   // GR CV: 10 V for 40 dB

inline float parallel(float a, float b) {
	return a * b / (a + b);
}

/** The two ratios of the divider for a cell conductance `y` (in units of
1 / R6): what reaches the grid pot, and what reaches the side-chain tap, both
over the voltage of the transformer. */
inline void divider(float y, bool limit, float& audio, float& tap) {
	float rc = kLit + 1.f / (1.f / kDark + y / kR6);
	float rp = parallel(rc, kR1);
	if (limit) {
		float zj = parallel(kR2, kR7 + rp);
		tap = zj / (kR6 + zj);
		audio = tap * rp / (kR7 + rp);
	}
	else {
		float zn = parallel(rp, kR2);
		audio = tap = zn / (kR6 + kR7 + zn);
	}
}

/** How much more the lit cell conducts with `volts` across it. */
inline float bend(float volts) {
	float b = kBend * volts * volts;
	return b / (1.f + b / kBendMost);
}

/** The photo-resistor of the T4: what the light has done to it, in units of
conductance 1 / R6.
  - `glow` follows the rectified, squared drive;
  - `fast` rises to it (80 ms) and falls (60 ms);
  - `slow` drifts towards `fast` over seconds, both ways, and `deep` does the
    same over many seconds;
  - the conductance is the larger of `fast` and what the two memories hold,
    kMemory * `slow` + kDeepMemory * `deep`: when the light goes, the cell
    drops quickly to that, then follows it down. After a short burst the
    memories hold nothing. */
struct Cell {
	float glow = 0.f, fast = 0.f, slow = 0.f, deep = 0.f;
	float cGlow = 1.f, cUp = 1.f, cDown = 1.f, cFill = 1.f, cEmpty = 1.f, cDeepFill = 1.f, cDeepEmpty = 1.f;

	void setSampleRate(float sr) {
		float dt = 1.f / sr;
		cGlow = sfx::lagCoef(kGlowSeconds, dt);
		cUp = sfx::lagCoef(kAttackSeconds, dt);
		cDown = sfx::lagCoef(kReleaseSeconds, dt);
		cFill = sfx::lagCoef(kMemoryFillSeconds, dt);
		cEmpty = sfx::lagCoef(kMemoryEmptySeconds, dt);
		cDeepFill = sfx::lagCoef(kDeepFillSeconds, dt);
		cDeepEmpty = sfx::lagCoef(kDeepEmptySeconds, dt);
	}
	void reset() {
		glow = fast = slow = deep = 0.f;
	}
	/** `drive` is the voltage on the panel, already scaled. */
	float process(float drive) {
		// The 6AQ5 cannot swing without limit: beyond this the light would be
		// far past what the cell can use anyway.
		float d = std::min(std::fabs(drive), 1e3f);
		glow += cGlow * (d * d - glow);
		fast += (glow > fast ? cUp : cDown) * (glow - fast);
		slow += (fast > slow ? cFill : cEmpty) * (fast - slow);
		deep += (fast > deep ? cDeepFill : cDeepEmpty) * (fast - deep);
		return conductance();
	}
	float conductance() const {
		return std::max(fast, kMemory * slow + kDeepMemory * deep);
	}
};

/** Second-order high-pass with no peak (Q = 0.707), the same at every
sample rate: the low end of the output, see kLowCornerHz. */
struct LowCut {
	float g = 0.f, d = 1.f, s1 = 0.f, s2 = 0.f;
	static constexpr float k = 1.41421356f;
	void set(float hz, float sampleRate) {
		g = std::tan(sfx::kPi * hz / sampleRate);
		d = 1.f / (1.f + g * (g + k));
	}
	void reset() {
		s1 = s2 = 0.f;
	}
	float process(float x) {
		float hp = (x - (g + k) * s1 - s2) * d;
		float bp = g * hp + s1;
		s1 = g * hp + bp;
		float lp = g * bp + s2;
		s2 = g * bp + lp;
		return hp;
	}
};

struct Params {
	float gain = kUnityGainKnob;   // 0..1, the knob marked 0 to 100
	float peakReduction = 0.f;     // 0..1
	bool limit = false;            // LIMIT / COMPRESS
	bool power = true;
	float emphasis = 0.f;          // R37: 0 flat (the factory setting), 1 the whole megohm
};

struct Inputs {
	float audio[2] = {0.f, 0.f};
	bool second = false;           // a cable in the right input
	float sidechain = 0.f;
	bool external = false;         // a cable in the side-chain input
};

struct Outputs {
	float audio[2] = {0.f, 0.f};
	float reductionDb = 0.f;       // positive
	float cv = 0.f;
	float level = 0.f;             // rectified average of the output, for the meter
};

struct Engine {
	Cell cell;
	LowCut lowCut[2];
	float sampleRate = 48000.f;
	// R37: what the low-pass holds, and the shelf worked out when it moves.
	float emphasisKnob = -1.f, emphasisDepth = 0.f, emphasisCoef = 1.f, emphasisState = 0.f;
	float gainSmooth = 0.01f, driveSmooth = 0.f, cSmooth = 1.f;
	// The laws of the two pots, worked out again only when a knob has moved.
	float gainKnob = -1.f, gainTarget = 0.f, driveKnob = -1.f, driveTarget = 0.f;
	float level = 0.f, cLevel = 1.f;
	float gainNow = 1.f, reductionDb = 0.f;
	unsigned tick = 0;
	float darkAudio[2] = {1.f, 1.f}, darkTap[2] = {1.f, 1.f};

	Engine() {
		for (int m = 0; m < 2; m++)
			divider(0.f, m == 1, darkAudio[m], darkTap[m]);
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		cell.setSampleRate(sampleRate);
		// The output transformer and the coupling capacitors, see
		// kLowCornerHz.
		for (LowCut& d : lowCut)
			d.set(kLowCornerHz, sampleRate);
		emphasisKnob = -1.f;
		cSmooth = sfx::lagCoef(0.01f, 1.f / sampleRate);
		cLevel = sfx::lagCoef(0.02f, 1.f / sampleRate);
		reset();
	}

	void reset() {
		cell.reset();
		for (LowCut& d : lowCut)
			d.reset();
		emphasisState = 0.f;
		level = 0.f;
		gainNow = 1.f;
		reductionDb = 0.f;
		tick = 0;
		gainSmooth = gainTarget;
		driveSmooth = driveTarget;
	}

	/** Gain, as a ratio, for a GAIN position. */
	static float gainOfKnob(float knob) {
		return kMaxGain * sfx::audioTaper(knob);
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		float x[2];
		x[0] = sfx::sanitize(in.audio[0]);
		x[1] = in.second ? sfx::sanitize(in.audio[1]) : x[0];
		int channels = in.second ? 2 : 1;

		if (!p.power) {
			// A switched-off LA-2A passes nothing. Here OFF is a bypass, so
			// that the unit can be compared with the dry signal; the cell
			// goes dark at its own pace.
			cell.process(0.f);
			out.audio[0] = x[0];
			out.audio[1] = x[1];
			out.reductionDb = 0.f;
			out.cv = 0.f;
			level += cLevel * (0.f - level);
			out.level = level;
			return;
		}

		// The pots move without steps.
		if (p.gain != gainKnob) {
			// The first time, there is nothing to glide from.
			bool first = gainKnob < 0.f;
			gainKnob = p.gain;
			gainTarget = gainOfKnob(p.gain);
			if (first)
				gainSmooth = gainTarget;
		}
		// R2, an audio taper (est.: with it, half-way gives a few dB of
		// reduction at +4 dBu, as on the hardware).
		if (p.peakReduction != driveKnob) {
			bool first = driveKnob < 0.f;
			driveKnob = p.peakReduction;
			driveTarget = sfx::audioTaper(p.peakReduction);
			if (first)
				driveSmooth = driveTarget;
		}
		gainSmooth += cSmooth * (gainTarget - gainSmooth);
		driveSmooth += cSmooth * (driveTarget - driveSmooth);

		// R37 and C12 in front of R3: the lows reach the driver through the
		// rheostat, the highs through the capacitor.
		if (p.emphasis != emphasisKnob) {
			emphasisKnob = p.emphasis;
			float r37 = kR37 * clampf(p.emphasis, 0.f, 1.f);
			emphasisDepth = r37 / (kR3 + r37);
			// The pole of the shelf; with R37 at zero it is out of the band
			// and its depth is nothing.
			float pole = r37 > 1.f ? (kR3 + r37) / (2.f * sfx::kPi * kR3 * r37 * kC12) : 1e9f;
			emphasisCoef = 1.f - std::exp(-2.f * sfx::kPi * std::min(pole, 0.45f * sampleRate) / sampleRate);
		}

		// The divider with the cell as the light left it one sample ago: the
		// cell takes milliseconds, the loop can wait for one sample. The lit
		// cell conducts a little more at the top of the wave: the divider is
		// worked out once to know the voltage across it, then once more with
		// the conductance that voltage gives.
		int mode = p.limit ? 1 : 0;
		float y = cell.conductance();
		float audio, tap, audioNow[2], tapNow[2];
		divider(y, p.limit, audio, tap);
		float g = audio / darkAudio[mode];
		for (int c = 0; c < channels; c++)
			divider(y * (1.f + bend(audio * x[c])), p.limit, audioNow[c], tapNow[c]);

		// What feeds R2. Two linked units share the plate voltage of their
		// V3 through terminal 6 ([M] p.4-5): the two side chains are averaged
		// as voltages, before the lamp. An external side chain replaces the
		// tap, at the level the tap has when nothing is reduced.
		float sc;
		if (in.external)
			sc = darkTap[mode] * sfx::sanitize(in.sidechain);
		else if (channels == 2)
			sc = 0.5f * (tapNow[0] * x[0] + tapNow[1] * x[1]);
		else
			sc = tapNow[0] * x[0];
		emphasisState += emphasisCoef * (sc - emphasisState);
		sc -= emphasisDepth * emphasisState;
		cell.process(kDrive * driveSmooth * sc);

		float sum = 0.f;
		for (int c = 0; c < channels; c++) {
			float v = sfx::softCeiling(gainSmooth * audioNow[c] / darkAudio[mode] * x[c], kCeiling);
			v += kSecond * v * v;
			v = lowCut[c].process(v);
			out.audio[c] = v;
			sum += std::fabs(v);
		}
		if (channels == 1)
			out.audio[1] = out.audio[0];
		level += cLevel * (sum / channels - level);
		out.level = level;
		gainNow = g;
		// The logarithm is for the meter and the CV: every 8th sample will do.
		if ((tick++ & 7) == 0)
			reductionDb = -20.f * std::log10(std::max(g, 1e-4f));
		out.reductionDb = reductionDb;
		out.cv = kCvPerDb * reductionDb;
	}
};

// --- The meter -------------------------------------------------------------
// The needle of a VU meter moves as the voltage: 0 VU is at 10^(-3/20) = 71 %
// of the way to +3 VU.
enum MeterMode { METER_PLUS10, METER_REDUCTION, METER_PLUS4 };

inline float needleOfVu(float vu) {
	return std::pow(10.f, (vu - 3.f) / 20.f);
}

/** Where the needle wants to be (0 at rest on the left, 1 at +3 VU). */
inline float meterTarget(int mode, const Outputs& out, bool power) {
	if (!power)
		return 0.f;
	if (mode == METER_REDUCTION)
		return needleOfVu(-out.reductionDb);
	// 0 VU is a sine of +4 or +10 dBm ([M] p.5), whose rectified average is
	// 2 / pi of its peak.
	float reference = (2.f / sfx::kPi) * sfx::voltsOfDbu(mode == METER_PLUS4 ? 4.f : 10.f);
	return std::min(needleOfVu(0.f) * out.level / reference, 1.3f);
}

}  // namespace la2a
