// (2026-12-27, Sylve 1.3) The voice board of the TB-303, from its circuit: the
// square shaper, the transistor ladder with every pair bending, the resonance
// loop, the two envelopes, the accent and the VCA. Free of <rack.hpp>.
//
// The voice before this one was fitted to somebody else's emulation. Played
// against 400 notes of a real TB-303 (Din Sync's recordings of 2010, every
// knob at five positions, saw and square, plain and accented) its harmonics
// stood 12 dB from the machine's; this one's stand close to it (see
// tools/tb303 for the measure).
//
// Sources, quoted by their short name:
//   [Notes]   Roland TB-303 service notes, 1982: the schematic and its values.
//   [Whittle] Robin Whittle, "Devil Fish" manual and circuit notes.
//   [Lemus]   Ro-Mono-303, https://lemusdev.org/ro-mono-303: what its author
//             measured on real units (the parts as they stand, the spread of
//             the trimmers, the shape of the envelopes). The measures are used
//             here; the code is not, this one is ours.
// Whatever is not from one of them is marked "(est.)".
//
// Units: volts, seconds, ohms, farads. Inside the ladder a voltage is counted
// in 2 V_T (51.4 mV), so that a pair's current is tanh(x).
#pragma once
#include <algorithm>
#include <cmath>

namespace tb303 {

/** tanh(x) / x, for the pairs of the ladder. */
inline float tanhOver(float x) {
	const float q = x * x;
	if (q > 20.25f)
		return 1.f / std::fabs(x);
	return (10395.f + q * (1260.f + q * 21.f)) / (10395.f + q * (4725.f + q * (210.f + q)));
}

/** What differs from one machine to the next. As constructed: a machine as Roland trimmed it. */
struct BoardParts {
	float megPeak = 9.6f;          // V, the main envelope at its top [Lemus: 9.2 .. 10.2]
	float c13 = 1.2e-6f;           // F, the accent sweep's capacitor (1 uF printed) [Lemus]
	float r72 = 91e3f;             // the sweep into the cutoff (100k printed) [Lemus]
	float vr4b = 45e3f;            // the second gang of RESONANCE (50k printed) [Lemus]
	float r63 = 220e3f;            // the envelope into the cutoff [Notes]
	float r119 = 47e3f, r120 = 22e3f;  // the accent into the VCA [Notes]
	float pinShift = -0.1f;        // V, on the VCA's control input [Lemus: -0.08 .. -0.135]
	float swing = 1.f;             // V, where the VCA's output flattens [Lemus: 0.6 .. 1.6]
	float loop = 18.3f;            // the resonance loop's gain at full RESONANCE: just under singing
	float duty = 0.f;              // added to the square's
	float cutoffLow = 313.8f, cutoffOctaves = 2.9317f;  // CUT OFF: Hz at the bottom, octaves to the top (2394 Hz)
	float envMid = 0.18f;          // ENV MOD's track at the middle of the knob [Lemus: 0.15 .. 0.225]
	float decayMin = 0.2f, decayMax = 2.5f;  // s, DECAY: down to a tenth [Notes: 200 ms .. 2.5 s]
	float vegTau = 1.92f, vegEnd = -0.17f;   // the VCA's envelope: its time, where it heads
	float release = 5.2e-3f;       // s, the fall after the key
	float slide = 0.022f;          // s, the slide's lag: 100k into 0.22 uF [Notes]
	float hzA = 71.6f, hzB = 155.7f;  // C21 and C22 into the VCA: 10 nF each [Notes]
	float open = 0.35e-3f;         // s, the VCA's opening, twice in a row: 1.5 ms in all [Lemus]
	float accentTime = 1.f;        // times the accented note's own decay (0.2 s down to a tenth)
	float drive = 1.f;             // times the VCO's level at the ladder's input
	float out = 6.1f;              // the module's volts for one at the VCA's output: the models as loud as each other
};

/** (2026-12-27) The machines on the board. MODEL_CLASSIC is the voice of before
(Voice::run, not this file). */
enum Model { MODEL_CLASSIC, MODEL_REAL, MODEL_LONG, MODEL_DEEP, MODEL_WILD, MODEL_COUNT };
constexpr const char* kModelSteps = "CLASSIC|REAL|LONG|DEEP|WILD";

inline BoardParts partsOf(int model) {
	BoardParts p;  // REAL: as Roland trimmed it
	switch (model) {
		case MODEL_LONG:
			// Long notes. On the machine a held note is gone in some three seconds:
			// here its VCA settles at half and stays, DECAY goes to 12 s, an accent
			// swells and falls over the note, the slides take their time.
			p.vegTau = 2.6f;
			p.vegEnd = 0.5f;
			p.decayMin = 0.5f;
			p.decayMax = 12.f;
			p.accentTime = 5.f;
			p.c13 = 4.7e-6f;
			p.slide = 0.065f;
			p.release = 45e-3f;
			p.open = 1.5e-3f;
			p.out = 4.45f;
			break;
		case MODEL_DEEP:
			// The lower CUT OFF that some owners solder (R47), with C21 and C22 larger:
			// the note's own weight, which the machine leaves out, and loud accents
			// that flatten late, as one of the measured units does [Lemus: 1.57 V].
			p.cutoffLow = 130.f;
			p.cutoffOctaves = 3.5f;
			p.hzA = 24.f;
			p.hzB = 45.f;
			p.swing = 1.57f;
			p.envMid = 0.225f;
			p.r63 = 205e3f;
			p.out = 5.25f;
			break;
		case MODEL_WILD:
			// The 303 of the hard acid records, into a pedal: three times the VCO into the ladder, a
			// loop that sings high on RESONANCE, a VCA that flattens at a quarter of the
			// machine's level (the pedal's clipping, on every note), a sweep that climbs
			// higher from one accent to the next.
			p.cutoffOctaves = 3.8f;
			p.swing = 0.28f;
			p.drive = 3.f;
			p.loop = 23.f;
			p.c13 = 2e-6f;
			p.r72 = 50e3f;
			p.r119 = 36e3f;
			p.r120 = 16e3f;
			p.out = 3.97f;
			break;
		default: break;
	}
	return p;
}

/** The circuit. The host's sample rate runs the envelopes, the oversampled one the sound. */
struct Board {
	// --- fixed parts
	static constexpr float kVt = 0.025693f;     // V, at 25 C
	static constexpr float kNodeE = 3.225f;     // V, where the cutoff's converter hangs [Lemus]
	static constexpr float kOctPerVolt = 56.15f;  // octaves for a volt on the converter: 1 / (V_T ln 2)
	static constexpr float kDiode = 0.46f;      // V, a signal diode at some 50 uA
	static constexpr float kC62 = 1e-6f;        // F, the main envelope's capacitor [Notes]
	static constexpr float kVegAmps = 47.6e-6f;  // A, the VCA's current at the top of a plain note
	static constexpr float kDriveSaw = 0.506f;  // the VCO's peak at the ladder's input: 2.625 V through 220k into 2.2k [Notes]
	static constexpr float kRing = 1.384f;      // the ring of this ladder, over the rate of its 33 nF stages

	BoardParts part;
	float sampleRate = 48000.f, dt = 1.f / 48000.f, osRate = 192000.f, osDt = 1.f / 192000.f;

	// --- the envelopes and the accent (host rate)
	float c62 = 0.f, iMeg = 0.f;    // the main envelope: its capacitor, the current out of it
	float meg = 0.f;                // V
	float veg = 0.f, vegAge = 1.f;  // the VCA's envelope, 0..1, and the time since the note
	float gateFall = 0.f;           // 1 while the gate is up, then its fall
	float c36 = 0.f, c13 = 0.f;     // V, the accent's two capacitors (C13 from node E)
	float vSum = 0.f, sweepWiper = 0.f;  // V, the summing node and the sweep's wiper, from node E
	bool accent = false;            // latched: the line holds until the next note [Notes]
	float iVca = 0.f;               // A, into the VCA
	float iAccentNow = 0.f;         // A, the accent's part of it
	float open1 = 0.f, open2 = 0.f;

	// --- the sound (oversampled rate)
	float s1 = 0.f, s2 = 0.f, s3 = 0.f, s4 = 0.f;  // the ladder's capacitors
	float y1 = 0.f, y2 = 0.f, y3 = 0.f, y4 = 0.f, y0 = 0.f;
	float zIn = 0.f, zTop = 0.f, zLoop = 0.f, zA = 0.f, zB = 0.f, zOut = 0.f;
	float gIn = 0.f, gTop = 0.f, gLoop = 0.f, gA = 0.f, gB = 0.f, gOut = 0.f, gLeak = 0.f;
	float g = 0.01f, ampNow = 0.f;
	float droop = 0.f, droopK = 1.f, dutyHz = -1.f, dutyNow = 0.52f, highAtWrap = 1.f;
	float openK = 1.f;

	static float onePole(float hz, float rate) {
		const float t = std::tan(3.14159265f * std::min(hz / rate, 0.45f));
		return t / (1.f + t);
	}

	void setRates(float host, float internal) {
		sampleRate = host;
		dt = 1.f / host;
		osRate = internal;
		osDt = 1.f / internal;
		gIn = onePole(0.72f, internal);    // C17 1 uF, 220k [Notes]
		gTop = onePole(60.f, internal);    // C25 0.1 uF into the amplifier's input [Notes, Lemus]
		gLoop = onePole(17.8f, internal);  // C14, C15 and C23 together: 3.2, 1.6 and 13 Hz [Notes]
		setParts(part);
		gOut = onePole(3.2f, internal);    // the couplings of the output
		gLeak = 0.5f * osDt * 572.f;       // the top capacitor's load: 33 nF into 53k
		droopK = std::exp(-osDt / 8.4e-3f);
		reset();
	}

	/** Another machine on the same board; the sound goes on. */
	void setParts(const BoardParts& p) {
		part = p;
		gA = onePole(part.hzA, osRate);  // C21, 222k: the filter into the VCA
		gB = onePole(part.hzB, osRate);  // C22, 102k: RESONANCE's wiper into the VCA
		openK = 1.f - std::exp(-dt / part.open);
	}

	void reset() {
		c62 = iMeg = meg = veg = gateFall = c36 = c13 = vSum = sweepWiper = iVca = iAccentNow = open1 = open2 = 0.f;
		vegAge = 1.f;
		accent = false;
		s1 = s2 = s3 = s4 = y0 = y1 = y2 = y3 = y4 = 0.f;
		zIn = zTop = zLoop = zA = zB = zOut = 0.f;
		ampNow = droop = 0.f;
	}

	/** ENV MOD's track: an audio pot, two straight segments of carbon [Lemus]. */
	float taperA(float x) const {
		return x < 0.5f ? 2.f * part.envMid * x : part.envMid + 2.f * (1.f - part.envMid) * (x - 0.5f);
	}

	/** A note strikes: C62 is filled, the VCA's envelope starts again. */
	void strike(float rDecay) {
		c62 = 11.2f;
		iMeg = 9.7f / rDecay;
		veg = 1.f;
		vegAge = 0.f;
	}

	/** One host sample of the envelopes. `rDecay`: what C62 empties through. */
	void envelopes(bool gate, float rDecay, float accentKnob, float resonance) {
		// C62 empties through the DECAY pot into three diodes in a row, the last
		// one kept open by 0.19 mA [Notes]: one Newton step from the last current.
		{
			constexpr float n = 1.9f * kVt, is = 4e-9f, bias = 0.19e-3f;
			const float a = iMeg + is, b = iMeg + bias;
			const float string = n * std::log(a * a * b * (1.f / (is * is * is)));
			const float step = (iMeg * rDecay + string - c62) / (rDecay + n * (2.f / a + 1.f / b));
			iMeg = std::max(0.02f * iMeg, iMeg - step);
			c62 = std::max(0.f, c62 - iMeg * dt / kC62);
			meg = std::max(0.f, c62 - 1.25f) * (part.megPeak * (1.f / 9.95f));
		}
		// The VCA's envelope: C42 fills through 1.5M, slower while the pulse that
		// emptied it dies away; the current it leaves ends at nothing [Lemus].
		vegAge += dt;
		veg = std::max(0.f, veg - (veg - part.vegEnd) * (dt / part.vegTau) * std::min(1.f, 0.25f + vegAge * 3.f));
		// The gate: whole for a moment after the key, then down in some 10 ms [Whittle].
		gateFall = gate ? 3.f : gateFall * (1.f - dt / part.release);

		// The accent: the envelope through the ACCENT pot, into the VCA (C36) and
		// into the sweep (D24, RESONANCE's second gang, C13).
		const float x7 = clamp01(accentKnob);
		const float top = accent ? meg * x7 : 0.f, r7 = accent ? 50e3f * x7 * (1.f - x7) + 200.f : 50e3f * x7 + 1.f;
		const float w = clamp01(resonance);
		const float g72 = 1.f / part.r72, gc = 1.f / (part.vr4b * (1.f - w) + 10.f + dt / part.c13);
		const float rest = (gc * c13 + g72 * vSum) / (gc + g72);  // the sweep's wiper, nothing coming, from node E
		const float rSweep = 47e3f + part.vr4b * w + 1.f / (gc + g72);
		const float wall = rest + kNodeE + kDiode;                // what the pot must pass for the sweep to take anything
		float node = (top / r7 + c36 / part.r119) / (1.f / r7 + 1.f / part.r119);
		float iSweep = 0.f;
		if (node > wall) {
			node = (top / r7 + c36 / part.r119 + wall / rSweep) / (1.f / r7 + 1.f / part.r119 + 1.f / rSweep);
			iSweep = std::max(0.f, (node - wall) / rSweep);
		}
		const float wiper = rest + iSweep / (gc + g72);
		c13 += (wiper - c13) * gc * dt / part.c13;
		sweepWiper = wiper;
		// C36 33 nF, then 22k and a diode into the VCA's input (0.65 V and 450 ohm).
		const float pin = 0.65f + part.pinShift + kDiode, r = part.r120 + 450.f, k = dt / 33e-9f;
		float next = (c36 + k * node / part.r119) / (1.f + k / part.r119);
		float iAccent = 0.f;
		if (next > pin) {
			next = (c36 + k * (node / part.r119 + pin / r)) / (1.f + k * (1.f / part.r119 + 1.f / r));
			iAccent = std::max(0.f, (next - pin) / r);
		}
		c36 = next;

		const float plain = kVegAmps * veg * std::min(1.f, gateFall);
		iVca = plain + iAccent;
		iAccentNow = iAccent;
	}

	/** Octaves the envelope and the accent add to CUT OFF; 0 = the knob's own
	frequency, ENV MOD at its minimum. `env`: the main envelope, volts. */
	float octaves(float envModKnob, float env) {
		const float t = taperA(clamp01(envModKnob));
		const float ra = 10e3f + 50e3f * t, rb = 50e3f * (1.f - t) + 1.f, share = ra / (ra + rb);
		const float g5 = 1.f / (share * rb + part.r63), g72 = 1.f / part.r72, g71 = 1.f / 2.2e3f;
		vSum = ((env - kNodeE) * share * g5 + sweepWiper * g72) / (g5 + g72 + g71);
		const float gRest = 1.f / (8.333e3f + part.r63);  // ENV MOD at its minimum, the envelope at rest
		const float restVolts = kNodeE * (-1.f / 6.f) * gRest / (gRest + g72 + g71);
		return (vSum - restVolts) * kOctPerVolt;
	}

	/** The ladder's rate for a ring at `hz`: its converter gives no more than some 40 kHz. */
	float rate(float hz) const {
		hz = std::max(8.f, hz);
		const float q = hz * (1.f / 40000.f);
		hz /= std::sqrt(1.f + q * q);
		return std::tan(3.14159265f * std::min(hz * osDt, 0.42f)) * (1.f / kRing);
	}

	/** The square, cut out of the falling saw by one transistor. `phase` runs up
	from 0; `edge` is the band-limited step at 0. High for the end of the ramp,
	it comes up slowly, sags while it lasts and falls with the saw [Notes, Lemus]. */
	float square(float phase, float inc, float hz, float edge) {
		if (hz != dutyHz) {  // the higher the note, the shorter the pulse: 0.60 at C1, 0.52 at C2, 0.44 at C4
			dutyHz = hz;
			dutyNow = 0.38f + 0.143f * std::exp2(-0.6f * std::log2(std::max(hz, 8.f) * (1.f / 65.4f))) + part.duty;
		}
		const float x = (phase - (1.f - dutyNow)) * 120.f;
		const float up = x < -6.f ? 0.f : x > 6.f ? 1.f : 0.5f + 0.5f * x * tanhOver(x);
		const float high = 0.70f + 0.552f * droop;
		if (up < 0.5f || phase < inc)
			droop = 1.f;
		else
			droop *= droopK;
		// Half of the step is before the wrap, half after: `edge` spreads it.
		if (phase > 1.f - 2.f * inc)
			highAtWrap = high;
		return up * high - 0.5f * edge * highAtWrap - 0.55f;
	}

	/** One oversampled sample: `x` in units of the saw's peak. `rate` from rate(),
	`wiper` from resonanceWiper(), `amps` into the VCA. Volts at the VCA's output;
	`filtered` is what reaches its input. */
	float sound(float x, float rate_, float wiper, float amps, float hzNow, float& filtered) {
		// C17
		x *= kDriveSaw * part.drive;
		const float vIn = (x - zIn) * gIn, lpIn = zIn + vIn;
		zIn = lpIn + vIn;
		const float in = x - lpIn;

		// The pairs, as they stand around the last sample.
		const float g4 = rate_, g1 = rate_ * (33.f / 18.f);
		const float loss = hzNow * (1.f / 71000.f);
		const float k = part.loop * wiper / (1.f + loss * loss);
		const float hT = 1.f - gTop, oT = -zTop * hT;    // hp(y4) = hT y4 + oT
		const float hL = 1.f - gLoop, oL = -zLoop * hL;
		float w = 0.f, amp = 0.f;
		float p0 = y0, p1 = y1, p2 = y2, p3 = y3, p4 = y4;
		for (int pass = 0; pass < 2; pass++) {
			const float t0 = tanhOver(p0), t1 = g4 * tanhOver(p1 - p2), t2 = g4 * tanhOver(p2 - p3), t3 = g4 * tanhOver(p3 - p4), t4 = g4 * tanhOver(p4);
			const float ratio = 33.f / 18.f, a0 = g1 * t0;
			const float t5 = tanhOver(hT * p4 + oT);
			// Each stage as "own part + gain * the next one + gain * y0", from the input end.
			const float i1 = 1.f / (1.f + ratio * t1);
			const float b1 = s1 * i1, c1 = a0 * i1, n1 = ratio * t1 * i1;
			const float i2 = 1.f / (1.f + t1 + t2 - t1 * n1);
			const float b2 = (s2 + t1 * b1) * i2, c2 = t1 * c1 * i2, n2 = t2 * i2;
			const float i3 = 1.f / (1.f + t2 + t3 - t2 * n2);
			const float b3 = (s3 + t2 * b2) * i3, c3 = t2 * c2 * i3, n3 = t3 * i3;
			const float i4 = 1.f / (1.f + t3 + t4 + gLeak * hT - t3 * n3);
			const float beta = (s4 - gLeak * oT + t3 * b3) * i4, alpha = t3 * c3 * i4;
			// The loop: y0 = in - k hp(tanh(hp(y4)))
			const float kx = k * hL * t5 * hT, ko = k * (hL * t5 * oT + oL);
			p4 = (beta + alpha * (in - ko)) / (1.f + alpha * kx);
			p0 = in - kx * p4 - ko;
			p3 = b3 + n3 * p4 + c3 * p0;
			p2 = b2 + n2 * p3 + c2 * p0;
			p1 = b1 + n1 * p2 + c1 * p0;
			w = hT * p4 + oT;
			amp = w * t5;
		}
		y0 = p0, y1 = p1, y2 = p2, y3 = p3, y4 = p4;
		s1 = 2.f * y1 - s1;
		s2 = 2.f * y2 - s2;
		s3 = 2.f * y3 - s3;
		s4 = 2.f * y4 - s4;
		zTop += 2.f * (y4 - zTop) * gTop;
		zLoop += 2.f * (amp - zLoop) * gLoop;

		// Two ways into the VCA: the filter's output, and RESONANCE's wiper, which
		// gives back the level that the resonance takes [Notes].
		const float vA = (amp - zA) * gA, lpA = zA + vA;
		zA = lpA + vA;
		const float vB = (amp * wiper - zB) * gB, lpB = zB + vB;
		zB = lpB + vB;
		filtered = 1.052f * (amp - lpA) + 2.287f * (amp * wiper - lpB);
		// The VCA: a pair, 52.5k, and an output that runs into its limit.
		const float d = filtered / (1.f + amps * 400.f);
		float v = 51.7e3f * amps * d * tanhOver(d);
		const float over = std::fabs(v) / part.swing;
		if (over > 0.8f) {
			const float q = (over - 0.8f) * 5.f;
			v = std::copysign(part.swing * (0.8f + 0.2f * q * tanhOver(q)), v);
		}
		const float vO = (v - zOut) * gOut, lpO = zOut + vO;
		zOut = lpO + vO;
		return v - lpO;
	}

	/** RESONANCE's wiper under its two loads; the pot stops at 97 % of its track [Lemus]. */
	static float resonanceWiper(float knob) {
		const float k = 0.97f * clamp01(knob);
		return k / (1.f + k * (1.f - k));
	}

	static float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
};

}  // namespace tb303
