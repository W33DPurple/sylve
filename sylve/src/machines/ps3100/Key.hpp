// One key of the PS-3100: its low-pass filter, its envelope generator and its
// amplifier [Sch p13, KLM-69E "GATE", X-1210; four boards of twelve keys].
// "There is actually one EG and VCA built into the PS-3100 for each and every
// key in the keyboard... there is a separate VCF for each key" [Manual 1-3].
//
// What the sheet shows for one key, and what could not be read from it:
//
// Filter. A KORG35 (IC201~212), the two-transistor Sallen-Key cell of the
// MS-20, here without the amplifier and the two diodes that give the MS-20 its
// growl: the capacitors are C401~412 1000 pF and C701~712 470 pF (the sheet
// shows 0.0015 uF and 330 pF struck out beside them: an earlier revision), the
// signal comes in through 22k over
// R1001~1012 47 ohm, a few millivolts, and nothing after it is driven hard.
// Two poles, 12 dB/octave, as Korg said [SOS]. A linear filter here.
//   PEAK is not a potentiometer in the audio path, since one knob serves 48
// filters: it is a voltage (pin 5, R43 10k, C10) that feeds each cell through
// R1301~1312 470k, a diode D401~412 and C901~912 4700 pF. How much resonance
// that makes could not be worked out from the drawing. With unity gain and
// these two capacitors the cell has Q = 0.5 sqrt(1000 / 470) = 0.73: that is
// PEAK at 0. At 10 it is taken as Q = 10, a strong peak that does not
// oscillate (est.): [Manual 1-2, 2-3] speak of a sudden change of tone colour
// and of an "unreal sound", never of a filter that whistles.
//   Cutoff. One control voltage for all the keys [Sch p6, KLM-63, X-1216]:
// the fc knob and the two modulation inputs weigh the same (100k each into
// IC1, 100k back), and the sum reaches the cells through 750 ohm over 15 ohm:
// 19.6 mV per volt, 1.09 octave per volt at 18 mV per octave. Ten volts of
// knob are 10.9 octaves; where they sit is a trimmer (FC ADJ): 24 kHz at 10,
// 12.6 Hz at 0 (est.), "if you turn the Fc knob all the way to 0, the sound
// may become so rounded that it is inaudible" [Manual33 1-2].
//   KBD FILTER BALANCE. The sheet makes two voltages of the sum, FC U = sum +
// 0.8 BAL and FC L = sum - 0.667 BAL (R18 150k, R19 100k, R24 150k), each
// with 15 ohm behind it, and every board strings its keys along six 1 ohm
// resistors (R15~R20) between its FC L and FC U pins. With the four boards in
// a row (est.: the wiring between boards is not in the document) a key sits
// at (15 + 24 p) / 54 of the way, p from 0 at the lowest key to 1 at the
// highest: the pivot, where BAL does nothing, is 0.4 of the way up, the
// twentieth key, a C. The slope at full BAL is taken as one octave of cutoff
// per octave of keys (est.: the voltage across the pot is not in the
// document).
//   EXPAND. The knob is a voltage too (pin 37, buffered by IC3), brought to
// the control pin of each cell through R501~512 33k, and a diode D301~312
// ties that pin to the envelope of the key. So the knob does not scale the
// envelope: it is the ceiling the envelope can push the cutoff to. The cutoff
// rises with the envelope, one diode drop ahead of it, and stops at EXPAND.
// 33k into the 680 ohm of the cell is about one octave per volt; envelope and
// knob both taken as 10 V full scale (est.).
//
// Envelope. C201~212, 1 uF tantalum, one per key, is the envelope. It is
// charged by a transistor of a matched pair (Q201~212 against Q213, the
// ATTACK voltage on its base): a constant current, a straight line, as drawn
// in [Manual33 fig. 8]. A CD4007 (IC101~112) switches to the decay when the
// top is reached; the decay is another mirrored current (Q101~112 against
// Q113, DECAY on Q1/Q2) that stops at the SUSTAIN voltage. The release is a
// third (Q301~312 against Q313) set by one line for all the keys [Sch p3,
// KLM-62D, X-1215], which has three levels: DAMPED, HALF DAMPED (a trimmer),
// RELEASE.
//   The times are set by trimmers and currents that the document does not
// give. Taken here (est.): attack 1 ms to 10 s, decay 5 ms to 10 s from full
// level, both exponential laws of the knob (the knobs feed antilog pairs).
// The general envelope generator, the same design with the same 1 uF, is
// marked "max 10 sec" on its sheet [Sch p15], and at ATTACK 10 a key is heard
// "after a few seconds" [Manual 1-3]. DAMPED: 6 ms (est.). HALF DAMPED:
// "half a second or so" [SOS]. RELEASE: the decay current goes on after the
// key is let go, "it fades away in proportion to the decay and sustain
// settings" [Manual33 fig. 9].
//   EXT ATTACK (R10 221k against the 100k of the knob): 0.45 of the knob's
// effect per volt, taken as lengthening the attack when positive (est.).
//
// Amplifier. Q401~412, one transistor per key between the filter (through
// C601~612 33 uF and R801~812 330 ohm) and the mixing amplifier of its group
// of three keys, its base on the envelope through 1M. Its gain is taken as
// proportional to the envelope (est.). The transistors are sorted by colour
// and the gain of each group amplifier chosen to match (R25~R28): no spread
// between keys here.
//
// HOLD [Manual 1-3]: "all EM controls with the exception of the Attack knob
// are disconnected"; a key pressed goes on sounding, and "if you press the
// same key a second time, it acts to release the hold effect for that note".
// It "will have no effect if the Attack level is below 7", and "in order to
// release the Hold function, the Attack level must be turned down to below 3
// at the same time the Hold switch is turned off". All four are followed.
#pragma once
#include "../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include "Tones.hpp"

namespace ps3100 {

// --- Laws of the knobs --------------------------------------------------------

static constexpr float kCutoffTop = 24000.f;      // (est.)
static constexpr float kCutoffOctaves = 10.9f;    // [Sch p6]
static constexpr float kFcOctPerVolt = 1.09f;     // [Sch p6]
static constexpr float kPeakQMin = 0.73f;         // [Sch p13]
static constexpr float kPeakQMax = 10.f;          // (est.)
static constexpr float kExpandVolts = 10.f;       // (est.)
static constexpr float kExpandDiode = 0.55f;
static constexpr float kExpandOctPerVolt = 1.f;   // (est.)
static constexpr float kPivot = 0.398f;           // [Sch p6, p13]
static constexpr float kCouplingHz = 5.f;         // C601~612 and what follows (est.)

/** Cutoff for a position of the fc knob alone. */
inline float cutoffHz(float knob) {
	return kCutoffTop * fastd::exp2F(kCutoffOctaves * (clampf(knob, 0.f, 1.f) - 1.f));
}
inline float peakQ(float knob) {
	return kPeakQMin * fastd::powF(kPeakQMax / kPeakQMin, clampf(knob, 0.f, 1.f));
}
/** Octaves that KBD FILTER BALANCE (-1..1) adds to the cutoff of a key. */
inline float filterBalanceOctaves(float balance, int key) {
	return balance * 4.f * (key / (float) (kKeys - 1) - kPivot);
}
/** Seconds from nothing to full level. */
inline float attackSeconds(float knob, float extVolts = 0.f) {
	return 0.001f * std::pow(10.f, 4.f * clampf(knob + 0.045f * extVolts, -0.25f, 1.25f));
}
/** Seconds from full level to nothing. */
inline float decaySeconds(float knob) {
	return 0.005f * std::pow(10.f, 3.301f * clampf(knob, 0.f, 1.f));
}
static constexpr float kDampedSeconds = 0.006f;
static constexpr float kHalfDampedSeconds = 0.5f;
static constexpr float kHoldArms = 0.7f, kHoldLetsGo = 0.3f;

// The RELEASE switch, from the bottom of the panel to the top.
enum Release { RELEASE_LONG, RELEASE_HALF, RELEASE_DAMPED };

/** What all the keys share, worked out once per sample. */
struct KeyBus {
	int wave = WAVE_SAW;
	float duty = 0.5f;
	float cutoff = kCutoffTop;       // Hz, knob and modulation
	float damping = 1.f / kPeakQMin;
	float expand = 0.f;              // volts
	float attackStep = 1.f, decayStep = 1.f, releaseStep = 1.f;
	float sustain = 1.f;
	float nyquist = 21600.f;         // the highest cutoff the rate allows
	float tanScale = kPi / 48000.f;
};

struct Key {
	enum Stage { IDLE, ATTACK, DECAY, HELD, RELEASE };

	KeyTone tone;
	StateVariable filter;
	OnePole coupling;
	float envelope = 0.f;
	float tilt = 1.f;        // what KBD FILTER BALANCE makes of the cutoff of this key
	float level = 1.f;       // what KBD VOLUME BALANCE makes of its level
	int stage = IDLE;
	bool down = false;       // the key is pressed
	bool latched = false;    // HOLD keeps it

	void reset() {
		tone.reset();
		filter.reset();
		coupling.y = 0.f;
		envelope = 0.f;
		stage = IDLE;
		down = latched = false;
	}

	bool sounding() const {
		return stage != IDLE;
	}

	/** The key goes down. `hold` is true when the HOLD switch is on and the
	ATTACK knob high enough for it to act. */
	void press(bool hold) {
		down = true;
		if (latched) {
			// A second press lets a held note go.
			latched = false;
			stage = RELEASE;
			return;
		}
		latched = hold;
		if (stage == IDLE) {
			filter.reset();
			coupling.y = 0.f;
			tone.reset();
		}
		stage = ATTACK;
	}

	void release() {
		down = false;
		if (!latched && stage != IDLE)
			stage = RELEASE;
	}

	/** HOLD is switched off with ATTACK low: every held note is let go. */
	void unlatch() {
		if (latched) {
			latched = false;
			if (!down && stage != IDLE)
				stage = RELEASE;
		}
	}

	void stepEnvelope(const KeyBus& bus) {
		switch (stage) {
			case ATTACK:
				envelope += bus.attackStep;
				if (envelope >= 1.f) {
					envelope = 1.f;
					stage = latched ? HELD : DECAY;
				}
				break;
			case DECAY:
				if (latched)
					stage = ATTACK;
				else if (envelope > bus.sustain)
					envelope = std::max(bus.sustain, envelope - bus.decayStep);
				else
					envelope = std::min(bus.sustain, envelope + bus.attackStep);
				break;
			case HELD:
				envelope = 1.f;
				if (!latched)
					stage = DECAY;
				break;
			case RELEASE:
				envelope -= bus.releaseStep;
				if (envelope <= 0.f) {
					envelope = 0.f;
					stage = IDLE;
				}
				break;
			default:
				break;
		}
	}

	/** One sample of this key. */
	float process(const ToneGenerator& g, int key, const KeyBus& bus) {
		stepEnvelope(bus);
		float x = tone.process(g, tapOfKey(key), bus.wave, bus.duty);
		// The envelope pushes the cutoff up to the ceiling set by EXPAND.
		float lift = std::min(kExpandVolts * envelope + kExpandDiode, bus.expand);
		float fc = bus.cutoff * tilt;
		if (lift > 0.f)
			fc *= fastExp2(kExpandOctPerVolt * lift);
		fc = clampf(fc, 5.f, bus.nyquist);
		filter.step(x, fastTan(bus.tanScale * fc), bus.damping);
		return coupling.highpass(filter.low) * envelope * level;
	}
};

}  // namespace ps3100
