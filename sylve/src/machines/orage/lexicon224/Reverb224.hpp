// The machine: two inputs in volts, four outputs in volts, at the rate of
// the host. Inside, the analogue filters, the converters, and the network
// running at its own 20 kHz.
//
//   in -> level -> 8 kHz elliptic -> pre-emphasis -> sampled at 20 kHz -> ADC
//      -> network -> DAC -> back to the host rate -> de-emphasis -> 8 kHz
//      elliptic -> out
//
// The passage to 20 kHz is a true resampling: the elliptic filter (the real
// anti-alias filter of the machine) runs at the host rate, and the samples
// are then read between host samples by a windowed sinc; on the way back
// the 20 kHz samples are interpolated by a windowed sinc and the elliptic
// reconstruction filter removes what is left above 10 kHz.
#pragma once
#include "Converters.hpp"
#include "Network.hpp"

namespace lex224 {

struct Params {
	NetworkParams net;
	/** Input level, dB, 0 = 5 V is full scale; -6, the default, 10 V. The mainframe has a screwdriver
	trimmer for it, of 15 dB [SM]. The outputs are turned the other way by the
	same amount, so that this only moves the working point of the converters. */
	float inputLevelDb = -6.f;
	/** Output level, dB. The mainframe has screwdriver trimmers for it too:
	"output levels range from less than +8dBm to greater than +18dBm peak"
	[OM 2.1], about 5 dB either side of the factory setting. [E] here it is a
	plain gain after the output board, and the output amplifier gives no more
	than 12 V. */
	float outputLevelDb = 0.f;
	/** [E] Added: 0 is the direct sound alone, 1 the reverberation alone, as
	the machine gives it. */
	float mix = 1.f;
	/** The 12 bit gain-ranging converters and their pre-emphasis. Off, the
	words are not quantised; the bandwidth stays. */
	bool converters = true;
};

struct Inputs {
	float left = 0.f, right = 0.f;
};

struct Outputs {
	float out[4] = {};        // A, B, C, D
	float headroom[2] = {};   // peak of each input, 1 = full scale
	bool overflow = false;    // a word of the processor saturated
};

struct Engine {
	static constexpr int kInTaps = 16, kOutTaps = 24;
	static constexpr int kInMask = 63, kOutMask = 63;

	Network network;
	Elliptic inFilter[2], outFilter[4];
	Shelf pre[2], de[4];
	SincTable inTable, outTable;
	float inRing[2][kInMask + 1] = {};
	float outRing[4][kOutMask + 1] = {};
	int inIndex = 0, outIndex = 0;
	float sampleRate = 0.f, ratio = 1.f, phase = 0.f;
	float peak[2] = {};
	float overflowHold = 0.f;
	bool converters = true;
	float levelDb = 1e9f, inGain = 0.2f;
	float outLevelDb = 0.f, outLevel = 1.f;

	Engine() {
		inTable.build(kInTaps, 8.0);
		outTable.build(kOutTaps, 8.0);
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		ratio = kMachineRate / sr;
		for (int i = 0; i < 2; i++) {
			inFilter[i].setSampleRate(sr);
			pre[i].set(sr, true);
		}
		for (int i = 0; i < 4; i++) {
			outFilter[i].setSampleRate(sr);
			de[i].set(sr, false);
		}
		reset();
	}

	void reset() {
		network.clear();
		for (int i = 0; i < 2; i++) {
			inFilter[i].reset();
			pre[i].x1 = pre[i].y1 = 0.f;
			std::memset(inRing[i], 0, sizeof(inRing[i]));
			peak[i] = 0.f;
		}
		for (int i = 0; i < 4; i++) {
			outFilter[i].reset();
			de[i].x1 = de[i].y1 = 0.f;
			std::memset(outRing[i], 0, sizeof(outRing[i]));
		}
		phase = 0.f;
		overflowHold = 0.f;
	}

	/** Seconds between a sound at the input and the same sound at the output
	of a network that would pass it at once: the two interpolators. */
	float latency() const {
		return kInTaps / 2 / sampleRate + kOutTaps / 2 / kMachineRate;
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		if (p.converters != converters) {
			converters = p.converters;
			for (int i = 0; i < 2; i++)
				pre[i].x1 = pre[i].y1 = 0.f;
			for (int i = 0; i < 4; i++)
				de[i].x1 = de[i].y1 = 0.f;
		}
		network.configure(p.net);
		if (p.inputLevelDb != levelDb) {
			levelDb = p.inputLevelDb;
			inGain = std::pow(10.f, levelDb / 20.f) / kFullScaleVolts;
		}
		if (p.outputLevelDb != outLevelDb) {
			outLevelDb = p.outputLevelDb;
			outLevel = std::pow(10.f, clampf(outLevelDb, -24.f, 12.f) / 20.f);
		}
		float outGain = outLevel / inGain;

		// The input board, at the host rate.
		const float dry[2] = {in.left, in.right};
		inIndex = (inIndex + 1) & kInMask;
		for (int c = 0; c < 2; c++) {
			float x = clampf(dry[c], -100.f, 100.f) * inGain;
			if (!std::isfinite(x))
				x = 0.f;
			x = inFilter[c].process(x);
			if (converters)
				x = pre[c].process(x);
			inRing[c][inIndex] = x;
		}

		// The 20 kHz clock.
		phase += ratio;
		while (phase >= 1.f) {
			phase -= 1.f;
			// The sampling instant fell d host samples ago.
			float d = clampf(phase / ratio, 0.f, 1.f);
			int base = inIndex - kInTaps / 2 - 1;
			float x[2], y[4];
			for (int c = 0; c < 2; c++) {
				x[c] = inTable.read(inRing[c], kInMask, base, 1.f - d);
				float a = std::fabs(x[c]);
				peak[c] = a > peak[c] ? a : peak[c] * 0.9995f;
				bool clipped = false;
				if (converters)
					x[c] = adc(x[c], &clipped);
				else
					x[c] = clampf(x[c], -1.f, 1.f);
			}
			network.overflow = false;
			network.tick(x, y);
			if (network.overflow)
				overflowHold = 0.1f * kMachineRate;
			else if (overflowHold > 0.f)
				overflowHold -= 1.f;
			outIndex = (outIndex + 1) & kOutMask;
			for (int c = 0; c < 4; c++)
				outRing[c][outIndex] = converters ? dac(y[c]) : clampf(y[c], -1.f, 1.f);
		}

		// The output board, at the host rate.
		float wet = clampf(p.mix, 0.f, 1.f);
		for (int c = 0; c < 4; c++) {
			float y = outTable.read(outRing[c], kOutMask, outIndex - kOutTaps / 2, phase);
			if (converters)
				y = de[c].process(y);
			// [E] the output amplifier gives no more than 1.2 times full scale.
			y = clampf(outFilter[c].process(y), -1.2f, 1.2f);
			// [E] the direct sound: left on A and B, right on C and D.
			float mixed = wet * y * outGain + (1.f - wet) * dry[c / 2];
			out.out[c] = std::isfinite(mixed) ? clampf(mixed, -12.f, 12.f) : 0.f;
		}
		out.headroom[0] = peak[0];
		out.headroom[1] = peak[1];
		out.overflow = overflowHold > 0.f;
	}
};

}  // namespace lex224
