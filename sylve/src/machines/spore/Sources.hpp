#pragma once
// SPORE (v2-spore, 23/11): its own sources, after RACINE's families. Pure
// C++17, no Rack header (tests/test_spore.cpp).
//
// Each is a source of the family pattern of Bodies.hpp: setSampleRate, reset,
// start (a new note; `fixed` = PHASE RESET), process(hz, TONE 1, TONE 2,
// natives...) -> volts (about 4 V of peak, as SAW). The filter, the drive and
// the contours of the body come after them.
//
//   CMOS    the Wasp (wasp/Voice.hpp): its sawtooth and pulse generator
//           (wasp::Generator, the polyBLEP edges of the replica) on oscillator
//           1, the 50 % square of its footage divider on oscillator 2, detuned
//           (TONE 1) and mixed (TONE 2); the 5 V logic levels leave the
//           square hard. NATIVE: the WIDTH of the pulse, the noise register.
//   HYPER   a stack of three to nine Virus oscillators (virus/Osc.hpp,
//           virusb::Osc, the replica's band-limited saw / pulse / wave
//           tables), spread over up to +/- 45 cents (TONE 1); TONE 2 is the
//           Virus's SHAPE: the formant wave (its own 5) at 0, the sawtooth in
//           the middle, the pulse at the top. The Virus B has no HyperSaw:
//           this is the stack the Virus C made a switch of (est.).
//   FM HOT  two operators, phase modulation as the DX7's: the modulator fed
//           back into itself (TONE 1 Feedback: the DX7's average of the last two
//           samples up to 0.75, then the plain last sample, which tips into
//           noise: the "hot" of the name), TONE 2 Index (up to 9 radians).
//           NATIVE: the modulator's ratio, the carrier's own feedback.
//   RING    two oscillators of the ARP 2600's kind: VCO 1 a sawtooth (the
//           SH-101's polyBLEP VCO), VCO 2 a triangle at TONE 1's ratio (0.5 to
//           4.5); the ring modulator multiplies them; the sample & hold, clocked
//           by VCO 2's cycles (every S&H Div), steps VCO 2's pitch by TONE 2
//           (up to an octave each way): the 2600's burbling.
//   TRAUTO  the Trautonium: a sawtooth (its neon tube) and two of its
//           subharmonics, divisions locked to it (TONE 1 the first, 1/2 to 1/8;
//           NATIVE Sub 2 and its level), through two formant peaks (TONE 2:
//           400 Hz to 2.8 kHz, the second 1.8 times higher), sour and nasal.
//   ONDES   the Ondes Martenot: TONE 1 goes from the sine through "creux"
//           (odd harmonics) and "nasillard" (a narrow pulse) to the metallic
//           timbre (the sine ring-modulated by an inharmonic partial); TONE 2 is
//           the ribbon's vibrato (up to +/- 35 cents), which comes in a quarter
//           second after the note, as a finger does; NATIVE: its rate, the
//           "palme" (three inharmonic modes ringing, the gong speaker).
//   SYNTHI  (LOT0312) the Synthi AKS replica's devices (synthi/, copied):
//           three oscillators, noise, ring modulator, trapezoid and springs on
//           a small patchboard of eight patches (NATIVE Patch), the pins into
//           the frequencies scaled by TONE 1 (X-Mod), the oscillators spread by
//           TONE 2; FAM INIT puts it through the filter SYNTHI (the diode
//           ladder of the VCS3). Before LOT0312: three naive oscillators.
//   CHAOS   (lot 0312) the attractors of core/Chaos.hpp (Rossler, Chua, the
//           logistic map) on the note: TONE 1 Chaos (a plain cycle .. the full
//           band), TONE 2 Lock (free, the pitch in the mean .. put back on the
//           note at every period); NATIVE Attract (the system), Smooth.
//   PULSAR  (lot 0312) core/Pulsar.hpp's pulsar / VOSIM trains (Bodies.hpp
//           holds core::pulsar::Source directly): TONE 1 Formant, TONE 2 Duty.
//   THEREMIN (lot0312) the RCA theremin and the Moog Etherwave: a fixed and a
//           variable RF oscillator mixed, the note their difference. What the
//           detector gives of the two summed is the envelope of their sum,
//           sqrt(1 + k^2 + 2k cos(theta)), theta the difference phase, k the
//           ratio of the two RF levels: a sine when k is small, a rounder,
//           then a peaked wave (harmonics falling as k^n) as k comes near 1:
//           TONE 1 Timbre. The variable oscillator is pulled by the fixed one
//           near the zero beat (Adler's law: the phase runs slower on one half
//           of the cycle), which leans the wave; the volume hand fills it
//           with harmonics too (est.: k rises with the volume, as the
//           Etherwave's sound thickens when loud). TONE 2 the hand's vibrato,
//           which waits (NATIVE Vib Wait) and drifts as a hand does, and fades
//           while the pitch hand glides (more than half an octave a second);
//           NATIVE Formant, the tone filter (a peak from 350 Hz to 2.8 kHz,
//           the Etherwave's BRIGHTNESS, the RCA's tone switch, est.). The pitch
//           hand (the touch strip), the volume hand (the pressure), the range
//           and the pull to the scale are the surface's (PushSpore.hpp).
//           Sources: RCA Theremin Service Notes (1929); R. Moog, "The
//           Theremin", Radio & TV News, Jan. 1954; Etherwave manual (Moog
//           Music); R. Adler, "A study of locking phenomena in oscillators",
//           Proc. IRE 34 (1946).
#include "Params.hpp"
#include "../wasp/Voice.hpp"
#include "../virus/Osc.hpp"
#include "../sh101/Voice.hpp"
#include "../synthi/Envelope.hpp"     // (LOT0312) the Synthi AKS replica
#include "../synthi/Modules.hpp"
#include "../synthi/Oscillators.hpp"
#include "../../core/Chaos.hpp"  // (lot 0312) CHAOS

#include <cmath>
#include <cstdint>

namespace spore {
namespace srcs {

constexpr float kTwoPi = 6.28318530718f;

/// A cheap noise (a 32-bit xorshift), -1..1.
struct Noise {
	uint32_t s = 0x1234567u;
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(static_cast<int32_t>(s)) * (1.f / 2147483648.f);
	}
};

/// A sine by its phase (0..1).
inline float sine01(float ph) { return std::sin(kTwoPi * ph); }
inline float wrap01(float x) { return x - std::floor(x); }

/// The state-variable band-pass of the formants and the resonators (Simper's
/// trapezoidal SVF: stable up to near Nyquist), normalised: 1 at its peak,
/// whatever its Q (the plain band output has Q there).
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float g = 0.f, k = 1.f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
	void set(float hz, float q, float sr) {
		float f = clampf(hz, 20.f, 0.45f * sr);
		g = std::tan(3.14159265f * f / sr);
		k = 1.f / std::max(q, 0.3f);
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	float bp(float x) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		return k * v1;
	}
	void reset() { ic1 = ic2 = 0.f; }
};

// --- CMOS: the Wasp -------------------------------------------------------------------
struct CmosSource {
	wasp::Generator g1, g2;
	Noise noise;
	float dt = 1.f / 48000.f;
	float noiseHeld = 0.f, noisePhase = 0.f;
	float dc = 0.f;
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() {
		g1 = wasp::Generator();
		g2 = wasp::Generator();
		g2.phase = 0.31;
		dc = 0.f;
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	float process(float hz, float detune, float mix, float width, float noiseLvl) {
		hz = clampf(hz, 1.f, 12000.f);
		float cents = 45.f * detune * detune;
		g1.step = clampf(hz * dt, 0.f, 0.45f);
		g1.rise = 3.f;
		g1.held = 0.f;
		g1.pulseEnd = 0.12f + 0.38f * clampf(width, 0.f, 1.f);
		g2.step = clampf(hz * std::exp2(cents / 1200.f) * dt, 0.f, 0.45f);
		g2.rise = 3.f;
		g2.held = 0.f;
		g2.pulseEnd = 0.5f;
		g1.process();
		g2.process();
		// Centred: the sawtooth around its middle, the logic levels around 2.5 V.
		float saw = g1.saw - (wasp::kNortonVolts + 0.5f * (g1.top() - wasp::kNortonVolts));
		float o1 = 0.62f * saw + 0.3f * (g1.pulse - 2.5f);
		float o2 = 0.42f * (g2.pulse - 2.5f);
		float y = (o1 + clampf(mix, 0.f, 1.f) * o2) / (1.f + 0.45f * mix);
		if (noiseLvl > 0.f) {
			// the noise register: two levels, clocked at 6.25 kHz
			noisePhase += wasp::kNoiseClockHz * dt;
			if (noisePhase >= 1.f) {
				noisePhase -= 1.f;
				noiseHeld = noise.next() >= 0.f ? 1.f : -1.f;
			}
			y += 1.2f * noiseLvl * noiseHeld;
		}
		dc += (y - dc) * 0.0005f;
		return 2.4f * (y - dc);
	}
};

// --- HYPER: a stack of Virus oscillators ------------------------------------------------
struct HyperSource {
	static constexpr int kMax = 9;
	virusb::Osc osc[kMax];
	virusb::Osc sub;
	float dt = 1.f / 48000.f;
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() {
		for (int i = 0; i < kMax; i++)
			osc[i].reset(0.137f * static_cast<float>(i * i % 7), true);
		sub.reset(0.f, true);
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	float process(float hz, float spread, float shape, float voicesF, float subLvl) {
		int voices = clampi(static_cast<int>(std::lround(voicesF)), 3, kMax);
		virusb::OscShape s;
		s.set(clampf(shape, 0.f, 1.f) * 127.f, 64.f, 4);  // the fifth wave: a formant
		float y = 0.f;
		float cents = 45.f * clampf(spread, 0.f, 1.f);
		for (int i = 0; i < voices; i++) {
			float pos = voices > 1 ? 2.f * static_cast<float>(i) / static_cast<float>(voices - 1) - 1.f : 0.f;
			// the JP-8000's law: the outer ones further out than a straight line
			float c = cents * pos * (0.6f + 0.4f * std::fabs(pos));
			float step = clampf(hz * std::exp2(c / 1200.f) * dt, 0.f, 0.45f);
			y += osc[i].process(step, s);
		}
		y *= 1.f / std::sqrt(static_cast<float>(voices));
		if (subLvl > 0.f) {
			virusb::OscShape ss;
			ss.set(64.f, 64.f, 0);
			y += 0.8f * subLvl * sub.process(clampf(0.5f * hz * dt, 0.f, 0.45f), ss);
		}
		return 2.6f * y;
	}
};

// --- FM HOT: two operators, the feedback pushed into noise ------------------------------
struct FmHotSource {
	float phM = 0.f, phC = 0.f;
	float fb1 = 0.f, fb2 = 0.f, cfb = 0.f;
	float dt = 1.f / 48000.f;
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() { phM = phC = fb1 = fb2 = cfb = 0.f; }
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	float process(float hz, float feedback, float index, float ratioStep, float carFb) {
		static const float kRatio[8] = {0.5f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f};
		float ratio = kRatio[clampi(static_cast<int>(std::lround(ratioStep)), 0, 7)];
		hz = clampf(hz, 1.f, 12000.f);
		phM = wrap01(phM + clampf(hz * ratio * dt, 0.f, 0.49f));
		phC = wrap01(phC + clampf(hz * dt, 0.f, 0.49f));
		feedback = clampf(feedback, 0.f, 1.f);
		// The DX7 averages the last two outputs of the operator (its feedback is
		// stable up to its level 7); past three quarters SPORE takes the last
		// one alone and goes on to 2.2 rad: the loop tips over into noise.
		float beta, fbIn;
		if (feedback <= 0.75f) {
			beta = 1.3f * feedback / 0.75f;
			fbIn = 0.5f * (fb1 + fb2);
		}
		else {
			beta = 1.3f + 3.6f * (feedback - 0.75f);
			fbIn = fb1;
		}
		float m = std::sin(kTwoPi * phM + beta * fbIn);
		fb2 = fb1;
		fb1 = m;
		float c = std::sin(kTwoPi * phC + 9.f * clampf(index, 0.f, 1.f) * m + 1.6f * clampf(carFb, 0.f, 1.f) * cfb);
		cfb = c;
		return 3.6f * c;
	}
};

// --- RING: the ARP 2600's ring modulator and sample & hold ------------------------------
struct RingSource {
	sh101::Vco vco1;
	float ph2 = 0.f;
	int cycles = 0;
	float held = 0.f;
	Noise noise;
	float dt = 1.f / 48000.f;
	void setSampleRate(float sr) { dt = 1.f / sr; }
	void reset() {
		vco1.reset();
		ph2 = 0.25f;
		cycles = 0;
		held = 0.f;
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	float process(float hz, float ratioKnob, float sh, float divF, float noiseLvl) {
		hz = clampf(hz, 1.f, 12000.f);
		float ratio = 0.5f + 4.f * clampf(ratioKnob, 0.f, 1.f);
		vco1.process(hz * dt, 0.5f, sh101::SUB_1OCT);
		float f2 = hz * ratio * std::exp2(clampf(sh, 0.f, 1.f) * held);
		ph2 += clampf(f2 * dt, 0.f, 0.45f);
		if (ph2 >= 1.f) {
			ph2 -= std::floor(ph2);
			if (++cycles >= clampi(static_cast<int>(std::lround(divF)), 1, 16)) {
				cycles = 0;
				// the S/H samples the noise (and VCO 1, as the 2600's normal does)
				held = clampf((1.f - noiseLvl) * vco1.saw + noiseLvl * noise.next(), -1.f, 1.f);
			}
		}
		float tri = 4.f * std::fabs(ph2 - 0.5f) - 1.f;
		float ring = vco1.saw * tri;
		return 4.2f * (0.85f * ring + 0.15f * vco1.saw);
	}
};

// --- TRAUTO: a sawtooth and its subharmonics through a nasal formant --------------------
struct TrautoSource {
	float ph = 0.f;
	int count1 = 0, count2 = 0;
	float ph1 = 0.f, ph2 = 0.f;
	Svf f1, f2;
	float sr = 48000.f, dt = 1.f / 48000.f;
	float formantAt = -1.f;
	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
		formantAt = -1.f;
	}
	void reset() {
		ph = ph1 = ph2 = 0.f;
		count1 = count2 = 0;
		f1.reset();
		f2.reset();
	}
	void start(bool fixed) {
		if (fixed)
			reset();
	}
	static float blep(float t, float d) {
		if (t < d) {
			t /= d;
			return t + t - t * t - 1.f;
		}
		if (t > 1.f - d) {
			t = (t - 1.f) / d;
			return t * t + t + t + 1.f;
		}
		return 0.f;
	}
	static float saw(float p, float d) { return 2.f * p - 1.f - blep(p, d); }
	float process(float hz, float subKnob, float formant, float sub2F, float mix2) {
		hz = clampf(hz, 1.f, 12000.f);
		int n1 = 2 + clampi(static_cast<int>(std::lround(clampf(subKnob, 0.f, 1.f) * 6.f)), 0, 6);
		int n2 = clampi(static_cast<int>(std::lround(sub2F)), 2, 8);
		float d = clampf(hz * dt, 0.f, 0.45f);
		// The subharmonics are divisions of the master: they start their cycle
		// on one of its cycles, every n (locked, as the Trautonium's dividers).
		ph1 += d / static_cast<float>(n1);
		ph2 += d / static_cast<float>(n2);
		ph += d;
		if (ph >= 1.f) {
			ph -= 1.f;
			if (++count1 >= n1) {
				count1 = 0;
				ph1 = ph / static_cast<float>(n1);
			}
			if (++count2 >= n2) {
				count2 = 0;
				ph2 = ph / static_cast<float>(n2);
			}
		}
		ph1 = wrap01(ph1);
		ph2 = wrap01(ph2);
		float y = 0.55f * saw(ph, d) + 0.5f * saw(ph1, d / n1) + 0.5f * clampf(mix2, 0.f, 1.f) * saw(ph2, d / n2);
		if (formant != formantAt) {
			formantAt = formant;
			float fz = 400.f * std::pow(7.f, clampf(formant, 0.f, 1.f));
			f1.set(fz, 4.f, sr);
			f2.set(1.8f * fz, 5.f, sr);
		}
		float z = 0.4f * y + 1.6f * f1.bp(y) + 1.2f * f2.bp(y);
		return 2.8f * z;
	}
};

// --- ONDES: the Ondes Martenot ----------------------------------------------------------
struct OndesSource {
	float ph = 0.f, phM = 0.f, vib = 0.f;
	float since = 0.f;
	Svf palme[3];
	float sr = 48000.f, dt = 1.f / 48000.f;
	float palmeHz = -1.f;
	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
		palmeHz = -1.f;
	}
	void reset() {
		ph = phM = vib = 0.f;
		since = 0.f;
		for (auto& p : palme)
			p.reset();
	}
	/// A new note: the vibrato waits for the finger again.
	void start(bool fixed) {
		since = 0.f;
		if (fixed) {
			ph = phM = 0.f;
		}
	}
	/// (fm_wt) `fm`: the oscillator alone (the palme rings on the note).
	float process(float hz, float timbre, float vibrato, float vibHz, float palmeLvl, float fm = 1.f) {
		hz = clampf(hz, 1.f, 12000.f);
		since += dt;
		float come = clampf((since - 0.25f) / 0.35f, 0.f, 1.f);
		vib = wrap01(vib + clampf(vibHz, 0.5f, 12.f) * dt);
		float cents = 35.f * clampf(vibrato, 0.f, 1.f) * come * std::sin(kTwoPi * vib);
		float f = hz * std::exp2(cents / 1200.f);
		if (fm != 1.f)
			f *= fm;
		float d = clampf(f * dt, 0.f, 0.45f);
		ph = wrap01(ph + d);
		phM = wrap01(phM + clampf(2.76f * f * dt, 0.f, 0.45f));
		float s = sine01(ph);
		float t = clampf(timbre, 0.f, 1.f) * 3.f;
		float y;
		if (t < 1.f) {
			// "creux": the odd harmonics, a rounded square (three of them)
			float creux = s + 0.33f * sine01(3.f * ph) + 0.2f * sine01(5.f * ph) * (d < 0.09f ? 1.f : 0.f);
			y = s + (0.8f * creux - s) * t;
		}
		else if (t < 2.f) {
			float creux = s + 0.33f * sine01(3.f * ph) + 0.2f * sine01(5.f * ph) * (d < 0.09f ? 1.f : 0.f);
			// "nasillard": a narrow pulse, its harmonics strong and even
			float nas = 0.f;
			for (int k = 1; k <= 8; k++)
				if (d * k < 0.45f)
					nas += sine01(k * ph) * (1.f - 0.08f * k);
			nas *= 0.32f;
			float u = t - 1.f;
			y = 0.8f * creux + (nas - 0.8f * creux) * u;
		}
		else {
			float nas = 0.f;
			for (int k = 1; k <= 8; k++)
				if (d * k < 0.45f)
					nas += sine01(k * ph) * (1.f - 0.08f * k);
			nas *= 0.32f;
			// the metallic timbre: the sine rings against an inharmonic partial
			float metal = s * (0.5f + 0.5f * sine01(phM)) + 0.4f * s * sine01(phM);
			float u = t - 2.f;
			y = nas + (metal - nas) * u;
		}
		if (palmeLvl > 0.f) {
			if (std::fabs(hz - palmeHz) > 0.5f) {
				palmeHz = hz;
				palme[0].set(2.03f * hz, 60.f, sr);
				palme[1].set(3.17f * hz, 70.f, sr);
				palme[2].set(4.41f * hz, 80.f, sr);
			}
			y += palmeLvl * 6.f * (palme[0].bp(y) + 0.8f * palme[1].bp(y) + 0.6f * palme[2].bp(y));
		}
		return 3.6f * y;
	}
};

// --- SYNTHI (LOT0312): the devices of the Synthi AKS replica on a small patchboard ----------
// The oscillators, the noise, the ring modulator, the envelope shaper (its
// trapezoid, recycling on its own) and the two springs are those of the replica
// (synthi/*.hpp, SYNTHI/src/dsp, copied unchanged), at the machine's volts:
// oscillators of 1 V peak, 0.32 V an octave into oscillators 1 and 2, 0.26 V
// into oscillator 3. The diode ladder is SPORE's filter SYNTHI (FAM INIT).
//
// Where the replica has a 16 x 16 patchboard, the source has seven rows (OSC 1,
// OSC 2, OSC 3 square, OSC 3 triangle, NOISE, RING, TRAPEZOID) and six columns
// (the output, the two inputs of the ring modulator, the three frequencies),
// and eight patches of pins on it, NATIVE Patch (GEN and MUTATE draw it):
//   X-MOD   the three oscillators each into the next one's frequency (what the
//           family was before LOT0312)
//   RING    oscillators 1 and 2 ring-modulated, oscillator 3 slow as a vibrato
//   BLEEP   oscillator 3's slow square jumps oscillator 1 by octaves
//   DRONE   three oscillators held, the trapezoid and the noise wandering them
//   NOISE   noise ring-modulated by oscillator 1, oscillator 3 sweeping it
//   CHAOS   the three in a loop, and the ring of two of them
//   TRAPEZ  the trapezoid cycling into oscillator 1 and the ring (wah, drip)
//   RUN     oscillator 3 fast into the first two: the trill of "On the Run"
// The pins of the frequency columns are scaled by TONE 1 (X-Mod); TONE 2
// (Spread) sets oscillators 2 and 3 against the note (audio) or the rate of
// oscillator 3 (0.3 to 12 Hz, slow). NATIVE: Osc 3 (its level in the output),
// Chaos (a pin from oscillator 3 back into oscillator 1), Patch, Ring (the
// ring modulator's level), Spring (the springs' mix), Trapez (the speed of the
// trapezoid's cycle). The columns take the rows of the sample before, as on
// the replica's board.
struct SynthiPatchDef {
	const char* name;
	bool osc3Audio;
	float shape1, ramp1;  // oscillator 1: SHAPE of the sine (0..10), level of its ramp (0..1)
	float shape2, tri2;   // oscillator 2: SHAPE, the triangle's share against the square
	float shape3;
	// Pins: OSC1 OSC2 O3SQ O3TRI NOISE RING TRAP. The output and the ring's
	// inputs pass the row's volts by this; the frequencies by this x TONE 1.
	float out[7], ringA[7], ringB[7], f1[7], f2[7], f3[7];
};
constexpr int kSynthiPatches = 8;
constexpr SynthiPatchDef kSynthiPatch[kSynthiPatches] = {
	{"X-MOD", true, 5.f, 0.f, 9.f, 1.f, 5.f,
	 {1.f, 0.6f, 0.5f, 0.f, 0.f, 0.f, 0.f}, {}, {},
	 {0.f, 0.12f, 0.f, 0.f, 0.f, 0.f, 0.f}, {0.45f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f}, {0.f, 0.4f, 0.f, 0.f, 0.f, 0.f, 0.f}},
	{"RING", false, 5.f, 0.f, 5.f, 0.f, 5.f,
	 {0.12f, 0.f, 0.f, 0.f, 0.f, 0.5f, 0.f}, {0.75f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f}, {0.f, 0.7f, 0.f, 0.f, 0.f, 0.f, 0.f},
	 {0.f, 0.f, 0.f, 0.08f, 0.f, 0.f, 0.f}, {}, {}},
	{"BLEEP", false, 5.f, 0.f, 3.f, 0.f, 5.f,
	 {1.f, 0.3f, 0.f, 0.f, 0.f, 0.4f, 0.f}, {0.75f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f}, {0.f, 0.75f, 0.f, 0.f, 0.f, 0.f, 0.f},
	 {0.f, 0.f, 0.3f, 0.f, 0.f, 0.f, 0.f}, {0.f, 0.f, 0.3f, 0.f, 0.f, 0.f, 0.f}, {}},
	{"DRONE", true, 4.f, 0.3f, 5.f, 1.f, 5.f,
	 {0.9f, 0.9f, 0.f, 0.8f, 0.f, 0.f, 0.f}, {}, {},
	 {0.f, 0.f, 0.f, 0.f, 0.05f, 0.f, 0.f}, {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.15f}, {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.1f}},
	{"NOISE", false, 5.f, 0.f, 5.f, 0.f, 5.f,
	 {0.f, 0.f, 0.f, 0.f, 0.36f, 0.48f, 0.f}, {0.f, 0.f, 0.f, 0.f, 0.8f, 0.f, 0.f}, {1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f},
	 {0.f, 0.f, 0.f, 0.2f, 0.f, 0.f, 0.f}, {}, {}},
	{"CHAOS", true, 7.f, 0.f, 8.f, 0.5f, 3.f,
	 {0.8f, 0.8f, 0.f, 0.f, 0.f, 0.8f, 0.f}, {0.f, 0.75f, 0.f, 0.f, 0.f, 0.f, 0.f}, {0.f, 0.f, 0.4f, 0.f, 0.f, 0.f, 0.f},
	 {0.f, 0.f, 0.5f, 0.f, 0.f, 0.f, 0.f}, {0.5f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f}, {0.f, 0.5f, 0.f, 0.f, 0.f, 0.f, 0.f}},
	{"TRAPEZ", true, 5.f, 0.5f, 5.f, 0.f, 5.f,
	 {0.8f, 0.f, 0.f, 0.f, 0.f, 0.6f, 0.f}, {0.f, 0.75f, 0.f, 0.f, 0.f, 0.f, 0.f}, {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, -0.25f},
	 {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.3f}, {}, {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.3f}},
	{"RUN", false, 5.f, 1.f, 6.f, 0.f, 5.f,
	 {0.9f, 0.75f, 0.f, 0.f, 0.22f, 0.f, 0.f}, {}, {},
	 {0.f, 0.f, 0.2f, 0.f, 0.f, 0.f, 0.f}, {0.f, 0.f, 0.f, 0.15f, 0.f, 0.f, 0.f}, {}},
};

struct SynthiSource {
	enum { O1, O2, O3S, O3T, NZ, RG, TR, kRows };
	synthi::Osc1 osc1;
	synthi::OscPulseTri osc2, osc3;
	synthi::Noise noise;
	synthi::EnvelopeShaper trap;
	synthi::ReverbUnit spring;
	float row[kRows] = {};
	float dt = 1.f / 48000.f;
	void setSampleRate(float sr) {
		dt = 1.f / sr;
		noise.setSampleRate(sr);
		spring.setSampleRate(sr);
		reset();
	}
	void reset() {
		osc1.reset(0.f);
		osc2.reset(0.33f);
		osc3.reset(0.66f);
		noise.reset();
		trap.reset();
		for (float& r : row)
			r = 0.f;
		if (!spring.idle)
			spring.clear();
	}
	void start(bool fixed) {
		if (!fixed)
			return;
		osc1.reset(0.f);
		osc2.reset(0.33f);
		osc3.reset(0.66f);
		noise.reset();
		trap.reset();
		for (float& r : row)
			r = 0.f;
	}
	/// `patch` 0..7 (NATIVE Patch), `ringLvl` 0..1 (0.5 = the patch as drawn),
	/// `springMix` 0..1, `trapRate` 0..1.
	float process(float hz, float xmod, float spread, float lvl3, float chaos, int patch = 0, float ringLvl = 0.5f, float springMix = 0.f,
		float trapRate = 0.4f) {
		const SynthiPatchDef& P = kSynthiPatch[clampi(patch, 0, kSynthiPatches - 1)];
		hz = clampf(hz, 1.f, 12000.f);
		xmod = clampf(xmod, 0.f, 1.f);
		spread = clampf(spread, 0.f, 1.f);
		// The columns, from the rows of the sample before.
		float out = 0.f, ra = 0.f, rb = 0.f, f1 = 0.f, f2 = 0.f, f3 = 0.f;
		for (int r = 0; r < kRows; r++) {
			float v = row[r];
			out += P.out[r] * v;
			ra += P.ringA[r] * v;
			rb += P.ringB[r] * v;
			f1 += P.f1[r] * v;
			f2 += P.f2[r] * v;
			f3 += P.f3[r] * v;
		}
		f1 = xmod * f1 + 0.6f * clampf(chaos, 0.f, 1.f) * row[O3T];
		f2 *= xmod;
		f3 *= xmod;
		// The devices.
		float r2 = 1.f + 1.01f * spread, r3 = 0.5f + 1.52f * spread;
		float hz3 = P.osc3Audio ? hz * r3 : 0.3f * std::exp2(5.32f * spread);
		osc1.process(std::min(hz * std::exp2(clampf(f1, -8.f, 8.f) / synthi::kOsc12VoltsPerOct), 18000.f), P.shape1, dt);
		float d2 = synthi::shapeDuty(P.shape2), d3 = synthi::shapeDuty(P.shape3);
		osc2.process(std::min(hz * r2 * std::exp2(clampf(f2, -8.f, 8.f) / synthi::kOsc12VoltsPerOct), 18000.f), d2, dt);
		osc3.process(std::min(hz3 * std::exp2(clampf(f3, -8.f, 8.f) / synthi::kOsc3VoltsPerOct), 18000.f), d3, dt);
		float a = 9.f - 8.f * clampf(trapRate, 0.f, 1.f);
		float tz = trap.process(a, 0.f, a, 2.f, 0.f, false, dt);
		// The rows for the next sample.
		row[O1] = osc1.sine + P.ramp1 * osc1.ramp;
		row[O2] = (1.f - P.tri2) * osc2.square + P.tri2 * synthi::triPeak(d2) * osc2.tri;
		row[O3S] = 2.f * clampf(lvl3, 0.f, 1.f) * osc3.square;
		row[O3T] = 2.f * synthi::triPeak(d3) * osc3.tri;
		row[NZ] = noise.process(5.f);
		row[RG] = 2.f * clampf(ringLvl, 0.f, 1.f) * synthi::ringModulate(ra, rb);
		row[TR] = -synthi::kTrapezoidVolts * tz;
		// The output: Rack volts (the sum of about 2 V of the machine, as 4 V),
		// through the springs when Spring is up.
		float y = out;
		float mix = clampf(springMix, 0.f, 1.f);
		if (mix > 0.f)
			y = (1.f - mix) * y + mix * spring.wet(y);
		else if (!spring.idle)
			spring.clear();
		return 2.f * y;
	}
};

/// (lot 0312) CHAOS: an attractor on the note (core/Chaos.hpp), about 4 V of peak.
struct ChaosSource {
	core::chaos::Osc osc;
	int type = 0;
	void setSampleRate(float sr) { osc.setSampleRate(sr); }
	void reset() { osc.reset(); }
	/// A new note: `fixed` (PHASE RESET) = a fresh point of the attractor each time.
	void start(bool fixed, int attract, float chaos) {
		type = core::chaos::typeOf(static_cast<float>(attract));
		if (fixed || osc.type != type)
			osc.start(type, chaos);
	}
	float process(float hz, float chaos, float lock, float attract, float smooth) {
		type = core::chaos::typeOf(attract);
		return 3.2f * osc.process(hz, type, chaos, lock, smooth);
	}
};

// --- THEREMIN: two RF oscillators beating (lot0312) -------------------------------------
struct ThereminSource {
	float ph = 0.f;               // the difference phase, 0..1
	float vib = 0.f, since = 0.f;  // the vibrato's phase, the time since the note (or the glide)
	float lastOct = 0.f, motion = 0.f;
	float wob = 0.f, wobTo = 0.f;  // the hand's drift (-1..1), renewed every 0.3 s or so
	int wobLeft = 0;
	float dc = 0.f;
	Noise noise;
	Svf form;
	float formHz = -1.f, formQ = 2.2f;
	float sr = 48000.f, dt = 1.f / 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
		formHz = -1.f;
	}
	void reset() {
		ph = vib = since = 0.f;
		lastOct = motion = 0.f;
		wob = wobTo = 0.f;
		wobLeft = 0;
		dc = 0.f;
		form.reset();
	}
	/// A new note: the vibrato waits again. The RF oscillators never stop: the
	/// phase goes on (PHASE RESET only starts it from the top).
	void start(bool fixed) {
		since = 0.f;
		if (fixed)
			ph = 0.f;
	}
	/// `hz` the note (the strip and the glide in it), `timbre` TONE 1, `vibrato`
	/// TONE 2, `vibHz`, `wait` (s), `bright` the natives, `hand` the volume
	/// hand (0..1: 1 when nothing presses), `fm` (fm_wt) the oscillator's factor.
	float process(float hz, float timbre, float vibrato, float vibHz, float wait, float bright, float hand, float fm = 1.f) {
		hz = clampf(hz, 1.f, 12000.f);
		since += dt;
		// The pitch hand: how fast it moves (octaves a second, smoothed over 30 ms);
		// a glide holds the vibrato back and makes it wait again after.
		float oct = std::log2(hz);
		float v = std::fabs(oct - lastOct) * sr;
		lastOct = oct;
		motion += (std::min(v, 50.f) - motion) * std::min(1.f, dt / 0.03f);
		if (motion > 2.f)
			since = std::min(since, std::max(0.f, wait - 0.1f));
		float duck = 1.f / (1.f + motion / 0.6f);
		// The hand's drift: the rate and the depth wander by a few percent.
		if (--wobLeft <= 0) {
			wobLeft = static_cast<int>((0.2f + 0.2f * (noise.next() * 0.5f + 0.5f)) * sr);
			wobTo = noise.next();
		}
		wob += (wobTo - wob) * std::min(1.f, dt / 0.25f);
		float come = clampf((since - clampf(wait, 0.f, 3.f)) / 0.45f, 0.f, 1.f);
		vib = wrap01(vib + clampf(vibHz, 0.5f, 12.f) * (1.f + 0.07f * wob) * dt);
		float depth = clampf(vibrato, 0.f, 1.f);
		float cents = 45.f * depth * depth * (1.f + 0.15f * wob) * come * duck * std::sin(kTwoPi * vib);
		float f = hz * std::exp2(cents / 1200.f);
		if (fm != 1.f)
			f *= fm;
		// The pull near the zero beat (Adler): the phase slows on one half of the
		// cycle; the mean pitch kept (divided by sqrt(1 - p^2)).
		float t = clampf(timbre, 0.f, 1.f);
		float h = clampf(hand, 0.f, 1.f);
		float pull = 0.08f + 0.32f * t;
		float d = clampf(f * dt, 0.f, 0.45f);
		float c = std::cos(kTwoPi * ph);
		ph = wrap01(ph + d * (1.f - pull * std::sin(kTwoPi * ph)) / std::sqrt(1.f - pull * pull));
		// The detector: the envelope of the two summed. Its harmonics fall as k^n:
		// k is held under what would fold back over Nyquist (1e-3 at 0.45 sr).
		float k = 0.12f + 0.8f * t * (0.65f + 0.35f * h);
		float kMax = std::pow(10.f, -3.f * d / 0.45f);
		k = clampf(std::min(k, kMax), 0.02f, 0.95f);
		float env = std::sqrt(1.f + k * k + 2.f * k * c);
		float y = (env - (1.f + 0.25f * k * k)) / k;  // about its mean, its swing 2 (the mean: 1 + k^2/4 + ...)
		dc += (y - dc) * std::min(1.f, 6.f * dt);     // what the series leaves of the mean
		y -= dc;
		// The tone filter: a peak added, 350 Hz .. 2.8 kHz.
		float b = clampf(bright, 0.f, 1.f);
		float fhz = 350.f * std::exp2(3.f * b);
		if (std::fabs(fhz - formHz) > 1.f) {
			formHz = fhz;
			form.set(fhz, formQ, sr);
		}
		y += 1.4f * b * form.bp(y);
		return 3.4f * y / (1.f + 0.5f * b);
	}
};

}  // namespace srcs
}  // namespace spore
