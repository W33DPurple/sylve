// The tape loop of the RE-201 and its transport: one record head, three
// playback heads further along the tape, a motor whose speed is the REPEAT
// RATE control. Free of <rack.hpp>.
//
// How the delay is made. After S. Arnardottir, J. Abel and J. Smith, "A
// Digital Model of the Echoplex Tape Delay", AES 125th Convention, 2008
// (https://aes2.org/publications/elibrary-page/?id=14800): the delay of a tape
// echo is not a number, it is the time the tape takes to travel from the
// record head to the playback head, and the tape speed moves all the time
// (the control, the inertia of the motor, wow and flutter). So the tape is a
// circular buffer, and next to every recorded sample is stored the place of
// the tape that was under the record head at that instant. A playback head at
// distance d reads the sample whose place is d behind the present one. A
// change of speed then does what it does on the machine: what is already on
// the tape between the heads is played faster or slower, and its pitch glides.
// Nothing is crossfaded.
//
// Sources of the numbers:
//   - tape speed, 12 to 40 cm/s "(approx)": Roland, RE-201/101 Service Notes,
//     second edition, July 30 1978, p. 18
//     (https://archive.org/details/roland_RE-101_RE-201_SERVICE_NOTES);
//   - delay of each head at both ends of REPEAT RATE, measured on a RE-201:
//     Universal Audio, Galaxy Tape Echo manual, head 1 69-177 ms, head 2
//     131-337 ms, head 3 189-489 ms (quoted in
//     https://www.kvraudio.com/forum/viewtopic.php?p=6792955). The spacing of
//     the heads follows: 1 : 1.90 : 2.75;
//   - inertia of the motor: J. Downing and C. Terjesen, "Real-time digital
//     modeling of the Roland Space Echo", University of Rochester, 2016
//     (https://hajim.rochester.edu/ece/sites/zduan/teaching/ece472/projects/2016/Downing_Terjesen_paper.pdf):
//     time constants of 1.07 s towards shorter delays and 1.89 s towards
//     longer ones; and a drift of the delay below 1 Hz.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace re201 {

static constexpr float kPi = 3.14159265358979f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What comes from a cable: finite, and within reason. */
inline float sanitize(float v, float limit = 24.f) {
	return std::isfinite(v) ? clampf(v, -limit, limit) : 0.f;
}

static constexpr int kHeads = 3;
// The fastest speed is the service notes' 40 cm/s. The distances are that
// speed times the shortest delays measured by Universal Audio, the ratios
// being the mean of the two ends of their table (est.: nobody publishes the
// distances themselves).
static constexpr float kSpeedMax = 40.f;  // cm/s
static constexpr float kHeadCm[kHeads] = {2.76f, 2.76f * 1.90f, 2.76f * 2.75f};
// The slowest speed is the one that gives the 177 ms measured for head 1. The
// service notes say 12 cm/s, "approx".
static constexpr float kSpeedMin = 2.76f / 0.177f;  // 15.6 cm/s
// A clock may ask for less than the motor can do: down to one second for head 1.
static constexpr float kSyncDelayMax = 1.f;
// Below this the tape is considered stopped (pinch roller lifted, power off).
static constexpr float kSpeedFloor = 1.f;  // cm/s

inline float delayToSpeed(float seconds) {
	return kHeadCm[0] / seconds;
}

/** The tape itself. */
struct Tape {
	// 2^21 samples: 2.7 s at 768 kHz, the highest rate of Rack, 10.9 s at
	// 192 kHz. Allocated once, here.
	static constexpr int kSize = 1 << 21;
	static constexpr int kMask = kSize - 1;
	// Places are kept modulo 64 cm in 32 bits (0.15 nm per unit), so they
	// wrap without ever losing precision. Only differences are used, and the
	// heads are 7.6 cm apart at most.
	static constexpr double kUnitsPerCm = 4294967296.0 / 64.0;

	std::vector<float> audio;
	std::vector<uint32_t> place;
	uint32_t pos = 0;
	double fraction = 0.0;
	int writeIdx = 0;
	int readIdx[kHeads] = {};
	uint32_t headUnits[kHeads] = {};

	Tape() : audio(kSize, 0.f), place(kSize, 0u) {
		for (int k = 0; k < kHeads; k++)
			headUnits[k] = (uint32_t) (kHeadCm[k] * kUnitsPerCm);
		clear();
	}

	/** A blank tape. */
	void clear() {
		// Only what the heads can read before it is recorded again: they start at
		// writeIdx - 2, never pass writeIdx - 1 and read one cell before to two after;
		// the rest is written over before they come to it. (16 MB at every Stop.)
		for (int k = -8; k <= 8; k++) {
			audio[(writeIdx + k) & kMask] = 0.f;
			place[(writeIdx + k) & kMask] = pos;
		}
		fraction = 0.0;
		for (int k = 0; k < kHeads; k++)
			readIdx[k] = (writeIdx - 2) & kMask;
	}

	/** Moves the tape by `cm`. */
	void advance(double cm) {
		fraction += cm * kUnitsPerCm;
		uint32_t whole = (uint32_t) fraction;
		fraction -= whole;
		pos += whole;
	}

	/** What is under playback head k. To be called after advance() and before
	record(). */
	float play(int k) {
		uint32_t target = pos - headUnits[k];
		int last = (writeIdx - 1) & kMask;
		int j = readIdx[k];
		// The head never reads what was recorded more than a buffer ago.
		if (((writeIdx - j) & kMask) > kSize - 8)
			j = (writeIdx - (kSize - 8)) & kMask;
		// Catch up with the place the head is over. One step per sample at a
		// steady speed, a few more when the tape accelerates.
		while (j != last && (int32_t) (place[(j + 1) & kMask] - target) <= 0)
			j = (j + 1) & kMask;
		readIdx[k] = j;

		uint32_t span = place[(j + 1) & kMask] - place[j];
		float t = span > 0 ? clampf((float) (int32_t) (target - place[j]) / (float) span, 0.f, 1.f) : 0.f;
		// Third-order Hermite interpolation between the recorded samples.
		float xm = audio[(j - 1) & kMask], x0 = audio[j];
		float x1 = audio[(j + 1) & kMask], x2 = audio[(j + 2) & kMask];
		float c1 = 0.5f * (x1 - xm);
		float c2 = xm - 2.5f * x0 + 2.f * x1 - 0.5f * x2;
		float c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
		return ((c3 * t + c2) * t + c1) * t + x0;
	}

	/** Records one sample at the present place. */
	void record(float x) {
		audio[writeIdx] = x;
		place[writeIdx] = pos;
		writeIdx = (writeIdx + 1) & kMask;
	}
};

/** Motor, pinch roller, wow and flutter: gives the speed of the tape. */
struct Transport {
	// Inertia (Downing and Terjesen)
	static constexpr float kFasterTime = 1.07f;
	static constexpr float kSlowerTime = 1.89f;
	// The pinch roller is pulled against the motor shaft by a solenoid
	// (service notes, p. 13); the ECHO CANCEL foot switch is in the circuit of
	// that solenoid (PS-15 board: "JACK 6 / PLUNGER MAGNET"). Times (est.).
	static constexpr float kEngageTime = 0.06f;
	static constexpr float kReleaseTime = 0.03f;
	// Wow and flutter, as fractions of the speed (est.: about 0.15 % rms in
	// all, usual for a small tape echo in good order). The slow drift is
	// noise below 1 Hz (Downing and Terjesen); the two periodic parts turn
	// with the motor shaft and the pinch roller (Arnardottir et al.), whose
	// diameters are guessed.
	static constexpr float kDriftDepth = 0.0012f;
	static constexpr float kShaftDepth = 0.0004f;
	static constexpr float kRollerDepth = 0.0006f;
	static constexpr float kShaftCm = 0.5f;   // diameter (est.)
	static constexpr float kRollerCm = 2.f;   // diameter (est.)

	float sampleRate = 48000.f;
	// Double: with a time constant of seconds, a float would stop short of its
	// target by a quarter of a percent.
	double motor = 0.0;  // cm/s
	float engage = 1.f;
	bool started = false;
	float wowAmount = 1.f;  // 0 for a perfect transport (tests)

	uint32_t rng = 0x2545F491u;
	float drift = 0.f, drift2 = 0.f;
	float driftCoef = 0.f, driftGain = 0.f, drift2Coef = 0.f;
	float shaftPhase = 0.f, rollerPhase = 0.25f;
	double fasterCoef = 0.0, slowerCoef = 0.0;
	float engageCoef = 0.f, releaseCoef = 0.f;

	void setSampleRate(float sr) {
		sampleRate = sr;
		fasterCoef = 1.0 - std::exp(-1.0 / ((double) kFasterTime * sr));
		slowerCoef = 1.0 - std::exp(-1.0 / ((double) kSlowerTime * sr));
		engageCoef = 1.f - std::exp(-1.f / (kEngageTime * sr));
		releaseCoef = 1.f - std::exp(-1.f / (kReleaseTime * sr));
		driftCoef = 1.f - std::exp(-2.f * kPi * 1.f / sr);
		drift2Coef = 1.f - std::exp(-2.f * kPi * 5.f / sr);
		// White noise of variance 1/3 through a one-pole: variance a / (3 (2 - a)).
		driftGain = std::sqrt(3.f * (2.f - driftCoef) / driftCoef);
	}

	void reset() {
		started = false;
		engage = 1.f;
		drift = drift2 = 0.f;
	}

	/** One sample. `target` is the speed asked for (0 when the power is off),
	`pinched` is false while the foot switch cancels the echo. Returns cm/s. */
	float step(float target, bool pinched) {
		if (!started) {
			// The machine is found running, not starting.
			started = true;
			motor = target;
		}
		motor += (target > motor ? fasterCoef : slowerCoef) * (target - motor);
		engage += (pinched ? engageCoef * (1.f - engage) : -releaseCoef * engage);

		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		float white = (rng >> 8) * (2.f / 16777216.f) - 1.f;
		drift += driftCoef * (white - drift);
		drift2 += drift2Coef * (drift * driftGain - drift2);

		float speed = (float) motor * engage;
		shaftPhase += speed / (kPi * kShaftCm * sampleRate);
		shaftPhase -= std::floor(shaftPhase);
		rollerPhase += speed / (kPi * kRollerCm * sampleRate);
		rollerPhase -= std::floor(rollerPhase);
		float wow = kDriftDepth * drift2 + kShaftDepth * std::sin(2.f * kPi * shaftPhase)
			+ kRollerDepth * std::sin(2.f * kPi * rollerPhase);
		return speed * (1.f + wowAmount * wow);
	}
};

}  // namespace re201
