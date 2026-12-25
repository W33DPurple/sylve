#pragma once
// (lot 2512b, effets) GRISTLE: one oscillator that chops and wrings, from a slow
// swell up to a buzz one hears as a note; after Roy Gwinn's Guitar Effects Pedal
// (1975), the "Gristleizer". TREMOLO moves a level cleanly and stops at 20 Hz,
// FILTER sweeps on the beat, RING MOD multiplies by a pure wave: here a FET, bent
// by the sound itself, is the volume or a band-pass, and BIAS decides what is left.
//
// Build notes and a kit's guide (ref/moteurs/gristleizer/SOURCES.md): SPEED,
// DEPTH, BIAS, a rotary for the wave, VCA / VCF on a switch, one 2N3819; in VCA,
// BIAS changes the depth's shape, the distortion and the level; in VCF, the
// centre of a band-pass. (est.): the four waves (two ramps, a square, a
// triangle), the speeds, the FET's law, the band. BOTH, SYNC, SPREAD: the house's.
#include "../sons4/Kit4.hpp"

namespace ins27 {
using sons4::clamp01;

enum { GW_UP, GW_DOWN, GW_SQUARE, GW_TRI, kGristleWaves };
constexpr const char* kLabelsGristleWave[kGristleWaves] = {"RAMP UP", "RAMP DN", "SQUARE", "TRIANGLE"};
constexpr const char* kLabelsGristleMode[] = {"VCA", "VCF", "BOTH"};
constexpr int kGristleSyncs = 9;
constexpr const char* kLabelsGristleSync[kGristleSyncs] = {"FREE", "1/32", "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/2", "1 BAR"};
constexpr float kGristleBeats[kGristleSyncs] = {0.f, 0.125f, 0.25f, 1.f / 3.f, 0.5f, 0.75f, 1.f, 2.f, 4.f};

struct GristleFx {
	float sr = 48000.f, soft[2][2] = {}, z1[2] = {}, z2[2] = {}, k = 1.f, depth = 0.f, bias = 0.5f, grit = 0.f, modeA = 0.f, modeF = 0.f, hp[2] = {}, eIn = 0.f, eOut = 0.f, gain = 1.f;
	double ph = 0.0;
	bool first = true;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		// The square's corners: 0.15 ms (the capacitor of the notes that stops the ticks).
		k = 1.f - std::exp(-1.f / (0.00015f * sr));
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++)
			soft[c][0] = soft[c][1] = z1[c] = z2[c] = hp[c] = 0.f;
		ph = 0.0;
		eIn = eOut = 0.f;
		gain = 1.f;
		first = true;
	}
	static int latency() { return 0; }
	static float hz(float v) { return sons4::expMap(v, 0.1f, 250.f); }
	static float wave(int w, float p) {
		switch (w) {
			case GW_UP: return 2.f * p - 1.f;
			case GW_DOWN: return 1.f - 2.f * p;
			case GW_SQUARE: return p < 0.5f ? 1.f : -1.f;
			default: return p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p;
		}
	}
	/// q: SPEED, DEPTH, BIAS, WAVE, MODE, GRIT, SYNC, SPREAD.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		const int w = sons4::pos(q[3], kGristleWaves), m = sons4::pos(q[4], 3), sy = sons4::pos(q[6], kGristleSyncs);
		const float a = first ? 1.f : 100.f / sr;
		depth += (clamp01(q[1]) - depth) * a;
		bias += (clamp01(q[2]) - bias) * a;
		grit += (clamp01(q[5]) - grit) * a;
		modeA += ((m == 1 ? 0.f : 1.f) - modeA) * a;
		modeF += ((m == 0 ? 0.f : 1.f) - modeF) * a;
		float p;
		if (sy > 0) {
			const double t = c.beats / static_cast<double>(kGristleBeats[sy]);
			p = static_cast<float>(t - std::floor(t));
			ph = p;
		}
		else {
			ph += static_cast<double>(hz(q[0])) / sr;
			ph -= std::floor(ph);
			p = static_cast<float>(ph);
		}
		float* io[2] = {&l, &r};
		const float in = l * l + r * r;
		for (int s = 0; s < 2; s++) {
			if (s && mono) {
				r = l;
				break;
			}
			float pp = p + (s ? 0.5f * clamp01(q[7]) : 0.f);
			pp -= std::floor(pp);
			const float v = wave(w, pp);
			if (first)
				soft[s][0] = soft[s][1] = v;
			soft[s][0] += k * (v - soft[s][0]);
			soft[s][1] += k * (soft[s][0] - soft[s][1]);
			const float ctl = bias + 0.5f * depth * soft[s][1];
			float x = 0.2f * *io[s];
			if (modeF > 1e-4f) {
				const float u = clamp01(ctl), f = std::min(90.f * std::exp2(6.f * u), 0.4f * sr);
				const float g = std::tan(3.1415927f * f / sr), R = 0.16f, d = 1.f / (1.f + g * (g + 2.f * R));
				const float v1 = d * (z1[s] + g * (x - z2[s])), v2 = z2[s] + g * v1;
				z1[s] = 2.f * v1 - z1[s];
				z2[s] = 2.f * v2 - z2[s];
				// 2R v1: one at its centre; what a band leaves out is given back halfway.
				x += modeF * (2.4f * (2.f * R * v1) - x);
			}
			// The FET: its opening is the control less what the sound does to its own gate;
			// shut under 0; the drain's knee over it.
			const float drive = 1.f + 5.f * grit * grit, xd = x * drive;
			const float open = 2.f * ctl - 0.9f * grit * xd / (1.f + std::fabs(xd));
			const float amp = open <= 0.f ? 0.f : open * open / (0.35f + open);
			const float full = 1.f - 0.45f * grit * xd / (1.f + std::fabs(xd));
			float y = xd * (modeA * 1.55f * amp + (1.f - modeA) * full);
			const float knee = 1.f + 2.f * grit;
			y = grit < 1e-4f ? y : y * (1.f - std::min(1.f, 4.f * grit)) + std::min(1.f, 4.f * grit) * std::tanh(knee * y) / knee * (1.f + 0.4f * grit);
			// The band-pass opened and shut off centre leaves a constant: out.
			y /= 1.f + 0.9f * grit;
			hp[s] += (6.2831853f * 12.f / sr) * (y - hp[s]);
			*io[s] = 5.f * (y - hp[s]);
		}
		// What the chopping and the band take, given back over a second or so, 10 dB at most
		// (est.): slow enough to leave every beat of it, and BIAS low stays low.
		const float kg = 1.f / (0.8f * sr);
		eIn += kg * (in - eIn);
		eOut += kg * (l * l + r * r - eOut);
		const float want = eIn < 1e-5f ? gain : std::sqrt(std::max(1.f, std::min(10.f, 1.25f * eIn / (eOut + 1e-9f))));
		gain += (want - gain) * (4.f / sr);
		l *= gain;
		r *= gain;
		first = false;
	}
};

}  // namespace ins27
