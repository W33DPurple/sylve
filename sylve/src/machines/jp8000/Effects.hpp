// JP 8000: what follows the voices. TONE CONTROL, DELAY and CHORUS, "connected
// as follows" [Manual p.65, diagram]: the tone control, then the delay, then
// the chorus, with the left and right outputs of the delay going round the
// chorus, then PAN. Free of <rack.hpp>.
//
// The manual names the twelve chorus types and the five delay types, says in
// a line what each one is, and gives the longest delay time of each delay
// type. Nothing else: every rate, depth, delay and corner frequency below is
// an estimate chosen to answer the line of the manual (est.).
#pragma once
#include "Common.hpp"

#include <vector>

namespace jp8000 {

// ---------------------------------------------------------------------------
// TONE CONTROL
// ---------------------------------------------------------------------------

/** BASS and TREBLE, -64..+63: "emphasizes/attenuates the low frequency range
... the high frequency range" [Manual p.64]. Two first-order shelves, +/-12 dB
below 200 Hz and above 4 kHz (est.). */
struct ToneControl {
	float low = 0.f, high = 0.f;
	float lowCoef = 0.f, highCoef = 0.f, bassGain = 0.f, trebleGain = 0.f;

	void reset() {
		low = high = 0.f;
	}

	void set(float bass, float treble, float sampleTime) {
		lowCoef = 1.f - std::exp(-2.f * kPi * 200.f * sampleTime);
		highCoef = 1.f - std::exp(-2.f * kPi * std::min(4000.f * sampleTime, 0.4f));
		bassGain = std::pow(10.f, 12.f * bipolar(bass) / 20.f) - 1.f;
		trebleGain = std::pow(10.f, 12.f * bipolar(treble) / 20.f) - 1.f;
	}

	float process(float x) {
		low += lowCoef * (x - low);
		high += highCoef * (x - high);
		// What is left of a note that ended does not linger as numbers too
		// small to hear and too small to compute fast.
		if (std::fabs(low) < 1e-12f)
			low = 0.f;
		if (std::fabs(high) < 1e-12f)
			high = 0.f;
		return x + bassGain * low + trebleGain * (x - high);
	}
};

// ---------------------------------------------------------------------------
// CHORUS
// ---------------------------------------------------------------------------

// "The JP-8000 provides 12 types of chorus" [Manual p.64], in the order of
// the display and of the MIDI implementation.
enum ChorusType {
	CHORUS_SUPER_SLOW,
	CHORUS_SUPER_MID,
	CHORUS_SUPER_FAST,
	CHORUS_SUPER_CLEAR,
	CHORUS_FLANGER_SLOW,
	CHORUS_FLANGER_DEEP,
	CHORUS_FLANGER_FAST,
	CHORUS_DEEP_PHASING,
	CHORUS_JET_PHASING,
	CHORUS_TWISTING,
	CHORUS_FREEZE_1,
	CHORUS_FREEZE_2,
	CHORUS_TYPES
};

enum ChorusKind { KIND_DELAY, KIND_PHASER };

struct ChorusSpec {
	int kind;
	float delayMs;   // the centre of the delay; for a phaser, the centre of the sweep in Hz
	float depthMs;   // how far the LFO moves it; for a phaser, in octaves each way
	float rateHz;
	float feedback;
	bool bright;     // the effect is taken from the high range only
	float spread;    // phase of the right side against the left, in cycles
};

inline const ChorusSpec& chorusSpec(int type) {
	static const ChorusSpec specs[CHORUS_TYPES] = {
		// "Slow chorus with deep modulation"
		{KIND_DELAY, 12.f, 4.f, 0.35f, 0.f, false, 0.5f},
		// "Chorus with medium modulation"
		{KIND_DELAY, 10.f, 2.5f, 0.9f, 0.f, false, 0.5f},
		// "Fast chorus with shallow modulation"
		{KIND_DELAY, 8.f, 1.f, 3.2f, 0.f, false, 0.5f},
		// "Chorus with a transparent feeling. More chorus will be applied to
		// the high range, producing a light sensation"
		{KIND_DELAY, 10.f, 2.5f, 0.6f, 0.f, true, 0.5f},
		// "Flanger with delayed modulation" (taken as slow)
		{KIND_DELAY, 3.f, 2.5f, 0.15f, 0.5f, false, 0.25f},
		// "Flanger with deep modulation"
		{KIND_DELAY, 4.f, 3.6f, 0.4f, 0.75f, false, 0.25f},
		// "Flanger with fast modulation"
		{KIND_DELAY, 2.f, 1.5f, 2.f, 0.5f, false, 0.25f},
		// "Slow phasing with deep modulation"
		{KIND_PHASER, 700.f, 2.2f, 0.2f, 0.6f, false, 0.25f},
		// "An effect reminiscent of a jet airplane taking off and landing"
		{KIND_DELAY, 3.2f, 3.f, 0.1f, 0.85f, false, 0.f},
		// "An effect as though the sound were being twisted"
		{KIND_PHASER, 900.f, 1.5f, 1.2f, -0.5f, false, 0.5f},
		// "A short delay. This is effective in adding a metallic resonance"
		{KIND_DELAY, 2.5f, 0.f, 0.f, 0.8f, false, 0.f},
		{KIND_DELAY, 5.3f, 0.f, 0.f, 0.8f, false, 0.f},
	};
	return specs[type < 0 ? 0 : (type >= CHORUS_TYPES ? CHORUS_TYPES - 1 : type)];
}

/** One input, two outputs: what the effect adds to the left and to the right
(the sound itself goes round it). LEVEL, 0..127, "Specify the amount of the
chorus effect" [Manual p.64]: linear (est.). */
struct Chorus {
	static constexpr int kStages = 6;
	std::vector<float> line[2];
	int mask = 0, write = 0;
	float sampleRate = 48000.f;
	float phase = 0.f;
	float fed[2] = {};           // what comes back from each side
	float allpass[2][kStages] = {};
	float tone[2] = {};          // the high-pass filter of the "clear" chorus
	int type = -1;

	void setSampleRate(float rate) {
		sampleRate = rate;
		int size = 256;
		while (size < (int) (0.03f * rate) + 8)
			size *= 2;
		mask = size - 1;
		for (int c = 0; c < 2; c++)
			line[c].assign(size, 0.f);
		reset();
	}

	void reset() {
		for (int c = 0; c < 2; c++) {
			std::fill(line[c].begin(), line[c].end(), 0.f);
			fed[c] = tone[c] = 0.f;
			for (float& a : allpass[c])
				a = 0.f;
		}
		write = 0;
	}

	static float triangle(float p) {
		p -= std::floor(p);
		return p < 0.25f ? 4.f * p : (p < 0.75f ? 2.f - 4.f * p : 4.f * p - 4.f);
	}

	void process(float x, int newType, float level, float& left, float& right) {
		if (line[0].empty())
			return;
		if (newType != type) {
			type = newType;
			reset();
		}
		float amount = unit(level);
		if (amount <= 0.f) {
			// Off: the lines are fed so that the effect comes in without a hole.
			line[0][write] = line[1][write] = x;
			write = (write + 1) & mask;
			return;
		}
		const ChorusSpec& spec = chorusSpec(type);
		phase += spec.rateHz / sampleRate;
		phase -= std::floor(phase);
		float wet[2];
		for (int c = 0; c < 2; c++) {
			float lfo = triangle(phase + (c ? spec.spread : 0.f));
			if (spec.kind == KIND_DELAY) {
				float d = (spec.delayMs + spec.depthMs * lfo) * 0.001f * sampleRate;
				d = clampf(d, 1.f, (float) mask - 2.f);
				line[c][write] = x + spec.feedback * fed[c];
				float r = (float) write - d;
				if (r < 0.f)
					r += (float) (mask + 1);
				int i = (int) r;
				float t = r - i;
				float a = line[c][i & mask], b = line[c][(i + 1) & mask];
				wet[c] = a + t * (b - a);
				fed[c] = wet[c];
			}
			else {
				// Six all-pass stages swept together, mixed with the sound.
				float hz = spec.delayMs * std::exp2(spec.depthMs * lfo);
				float g = std::tan(kPi * std::min(hz / sampleRate, 0.45f));
				float coef = (1.f - g) / (1.f + g);
				float y = x + spec.feedback * fed[c];
				for (int s = 0; s < kStages; s++) {
					float out = -coef * y + allpass[c][s];
					allpass[c][s] = y + coef * out;
					y = out;
				}
				fed[c] = y;
				wet[c] = y;
			}
			if (spec.bright) {
				tone[c] += (1.f - std::exp(-2.f * kPi * 1500.f / sampleRate)) * (wet[c] - tone[c]);
				wet[c] -= tone[c];
			}
		}
		write = (write + 1) & mask;
		left += amount * wet[0];
		right += amount * wet[1];
	}
};

// ---------------------------------------------------------------------------
// DELAY
// ---------------------------------------------------------------------------

// "The JP-8000 provides 5 types of delay" [Manual p.65].
enum DelayType { DELAY_PAN_LR, DELAY_PAN_RL, DELAY_PAN_SHORT, DELAY_MONO_SHORT, DELAY_MONO_LONG, DELAY_TYPES };

/** "When [TIME] is rotated fully toward the right, the delay time for each
delay type will be as follows. MONO LONG = 1250 ms; PANNING L->R/R->L = 625 ms;
PANNING SHORT, MONO SHORT = 156 ms" [Manual p.65]. */
inline float delayMaxSeconds(int type) {
	switch (type) {
		case DELAY_MONO_LONG: return 1.25f;
		case DELAY_PAN_LR:
		case DELAY_PAN_RL: return 0.625f;
		default: return 0.156f;
	}
}

/** TIME 0..127 in seconds: a straight line from 1 ms to the longest time of
the type (est.). */
inline float delaySeconds(int type, float value) {
	return std::max(0.001f, delayMaxSeconds(type) * unit(value));
}

/** One input, two outputs: the echoes. A panning delay is one line twice the
delay time long, heard on one side at its middle and on the other at its end:
"The delayed sound is assigned to left and right in the order of left ->
right" [Manual p.65]. FEEDBACK is the level of an echo against the one before,
up to 0.9, and LEVEL the level of the first one, up to that of the sound
(est. for both). The delay time glides when the knob moves (est.). */
struct Delay {
	std::vector<float> line;
	int size = 0, write = 0;
	float sampleRate = 48000.f;
	float length = -1.f;  // the delay time in samples, as it glides

	void setSampleRate(float rate) {
		sampleRate = rate;
		size = (int) (1.3f * rate) + 16;
		line.assign(size, 0.f);
		write = 0;
		length = -1.f;
	}

	void reset() {
		std::fill(line.begin(), line.end(), 0.f);
		length = -1.f;
	}

	float tap(float delay) const {
		float r = (float) write - delay;
		while (r < 0.f)
			r += (float) size;
		int i = (int) r;
		if (i >= size) {  // (v10) write - delay + size can round to size exactly in float: one past the end
			i -= size;
			r -= (float) size;
		}
		float t = r - i;
		int j = i + 1 >= size ? 0 : i + 1;
		return line[i] + t * (line[j] - line[i]);
	}

	void process(float x, int type, float time, float feedback, float level, float& left, float& right) {
		if (size == 0)
			return;
		float target = delaySeconds(type, time) * sampleRate;
		if (length < 0.f)
			length = target;
		length += (target - length) * (1.f - std::exp(-1.f / (0.05f * sampleRate)));
		float fb = 0.9f * unit(feedback), gain = unit(level);
		bool panning = type == DELAY_PAN_LR || type == DELAY_PAN_RL || type == DELAY_PAN_SHORT;
		float first = tap(length);
		if (panning) {
			float second = tap(2.f * length);
			line[write] = x + fb * fb * second;
			float a = gain * first, b = gain * fb * second;
			if (type == DELAY_PAN_RL) {
				right += a;
				left += b;
			}
			else {
				left += a;
				right += b;
			}
		}
		else {
			line[write] = x + fb * first;
			left += gain * first;
			right += gain * first;
		}
		if (++write >= size)
			write = 0;
	}
};

}  // namespace jp8000
