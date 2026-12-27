#pragma once
// (2026-11-18, lot SONS4, agent effets) PITCH: pitch shifter, octaver,
// harmoniser in Core's key, pitch correction.
//
// Started from orage::Shifter (machines/orage/Fx.hpp, SHIMMER's: two taps of a
// line sweeping in opposite phase, each faded by a raised cosine) and made
// better in three ways:
//   - the period is detected (YIN [de Cheveigne & Kawahara 2002] on the sound
//     brought down to about 12 kHz, every 8 ms, 55 Hz .. 1 kHz), and the taps'
//     window is a whole number of periods (about 30 ms) on a tone that has
//     one: the jump of a tap falls on the same place of the wave (less
//     warble on held notes);
//   - on a tone with a period, a second shifter: grains two periods long,
//     taken a whole number of periods apart and laid at the new period
//     (TD-PSOLA): the FORMANTS STAY where they were (a voice a fifth up is
//     a higher singer, not a chipmunk); FORMANT moves them on their own
//     (+/-12 semitones: the "gender" knob, the chipmunk when it follows SHIFT);
//   - ALGO AUTO crossfades the two (grains on a tone, taps on a chord, a drum,
//     a noise: 30 ms), POLY keeps the taps, MONO the grains.
// MODE
//   SHIFT     SHIFT (-24 .. +24 semitones) and FINE (+/-50 cents);
//   OCTAVER   one and two octaves down under the sound (BLEND: -1 .. -2);
//   HARMONY   one or two voices at INTERVAL in Core's scale (KEY and MOOD:
//             a third is major or minor as the scale has it), under or over,
//             BLEND their level against the sound;
//   TUNE      pitch correction: the note detected pulled to the nearest note
//             of Core's scale, SPEED from hard and robotic (1 ms) to a natural
//             glide (200 ms); SHIFT and FINE still apply after.
// What it gives is about as loud as what comes in (each voice at unity) and
// stays under 12 V. Latency: the effect itself (25 to 30 ms, as a shifter
// is), not compensated in the dry side of MIX (HARMONY and OCTAVER hold the
// sound itself, unshifted and on time, inside the effect).
// Allocates in setSampleRate() only.
#include "Kit4.hpp"

#include <vector>

namespace sons4 {

enum PitchKnob { PT_MODE, PT_SHIFT, PT_FINE, PT_INTERVAL, PT_FORMANT, PT_SPEED, PT_BLEND, PT_ALGO, kPitchKnobs };
constexpr int kPitchModes = 4;
constexpr const char* kLabelsPitchMode[kPitchModes] = {"SHIFT", "OCTAVER", "HARMONY", "TUNE"};
enum PitchMode { PM_SHIFT, PM_OCTAVER, PM_HARMONY, PM_TUNE };
constexpr int kShiftSteps = 49;  // -24 .. +24
constexpr const char* kLabelsShift49[kShiftSteps] = {
    "-24", "-23", "-22", "-21", "-20", "-19", "-18", "-17", "-16", "-15", "-14", "-13", "-12", "-11", "-10", "-9", "-8",
    "-7",  "-6",  "-5",  "-4",  "-3",  "-2",  "-1",  "0",   "+1",  "+2",  "+3",  "+4",  "+5",  "+6",  "+7",  "+8",
    "+9",  "+10", "+11", "+12", "+13", "+14", "+15", "+16", "+17", "+18", "+19", "+20", "+21", "+22", "+23", "+24"};
/// HARMONY's intervals, in degrees of Core's scale (one or two voices).
constexpr int kHarmonies = 10;
constexpr const char* kLabelsHarmony[kHarmonies] = {"3RD UP", "4TH UP", "5TH UP", "6TH UP", "3+5 UP", "OCT UP", "3RD DN", "4TH DN", "5TH DN", "3+5 DN"};
constexpr int kHarmonySteps[kHarmonies][2] = {{2, 0}, {3, 0}, {4, 0}, {5, 0}, {2, 4}, {7, 0}, {-2, 0}, {-3, 0}, {-4, 0}, {-2, -4}};
constexpr int kPitchAlgos = 3;
constexpr const char* kLabelsPitchAlgo[kPitchAlgos] = {"AUTO", "POLY", "MONO"};

/// The period of what comes in: YIN on the sound brought down near 12 kHz.
struct PeriodDetector {
	static constexpr int kRing = 1024, kW = 256, kTauMax = 220, kHop = 96;
	float ring[kRing] = {};
	float win[kW + kTauMax] = {};
	float d[kTauMax + 1] = {};
	int w = 0, cnt = 0, hop = 0, decim = 4;
	float fsd = 12000.f;
	Lr4 aa;
	float period = 0.f;  // full-rate samples, 0 = none yet
	float conf = 0.f;    // 0..1
	bool voiced = false;
	void setSampleRate(float sr) {
		decim = std::max(1, static_cast<int>(std::lround(sr / 12000.f)));
		fsd = sr / static_cast<float>(decim);
		aa.set(Biquad::LP, std::min(0.4f * fsd, 3500.f), sr);
		reset();
	}
	void reset() {
		std::fill(ring, ring + kRing, 0.f);
		aa.reset();
		w = cnt = hop = 0;
		period = 0.f;
		conf = 0.f;
		voiced = false;
	}
	/// `look` false: what comes in is kept, nothing is looked for (nobody reads it now).
	void feed(float x, bool look = true) {
		x = aa.process(x);
		if (++cnt < decim)
			return;
		cnt = 0;
		ring[w] = x;
		w = (w + 1) & (kRing - 1);
		if (++hop >= kHop) {
			hop = 0;
			if (look)
				analyse();
		}
	}
	void analyse() {
		const int n = kW + kTauMax;
		float energy = 0.f;
		for (int j = 0; j < n; j++) {
			win[j] = ring[(w - n + j) & (kRing - 1)];
			if (j < kW)
				energy += win[j] * win[j];
		}
		if (energy < kW * 4e-4f) {  // under about 20 mV rms: nothing to follow
			voiced = false;
			conf = 0.f;
			return;
		}
		const int tauMin = std::max(2, static_cast<int>(fsd / 1000.f));
		d[0] = 1.f;
		float run = 0.f;
		for (int tau = 1; tau <= kTauMax; tau++) {
			float s = 0.f;
			for (int j = 0; j < kW; j++) {
				float e = win[j] - win[j + tau];
				s += e * e;
			}
			run += s;
			d[tau] = run > 0.f ? s * static_cast<float>(tau) / run : 1.f;
		}
		int best = -1;
		for (int tau = tauMin; tau < kTauMax; tau++)
			if (d[tau] < 0.18f) {
				while (tau + 1 < kTauMax && d[tau + 1] < d[tau])
					tau++;
				best = tau;
				break;
			}
		if (best < 0) {
			// No dip under the threshold: the deepest one, if deep enough.
			float m = 1e9f;
			for (int tau = tauMin; tau < kTauMax; tau++)
				if (d[tau] < m) {
					m = d[tau];
					best = tau;
				}
			if (m > 0.35f) {
				voiced = false;
				conf = 0.f;
				return;
			}
		}
		float t = static_cast<float>(best);
		if (best > 1 && best < kTauMax) {
			float a = d[best - 1], b = d[best], c = d[best + 1];
			float den = a - 2.f * b + c;
			if (std::fabs(den) > 1e-9f)
				t += clampf(0.5f * (a - c) / den, -0.5f, 0.5f);
		}
		period = t * static_cast<float>(decim);
		conf = clamp01(1.f - d[best] / 0.35f);
		voiced = d[best] < 0.25f;
	}
};

/// One side's ring of the sound, read between samples.
struct Ring {
	std::vector<float> buf;
	int mask = 0;
	int64_t now = 0;  // samples written
	void alloc(int minLen) {
		int n = 1;
		while (n < minLen)
			n <<= 1;
		buf.assign(static_cast<size_t>(n), 0.f);
		mask = n - 1;
		now = 0;
	}
	void reset() {
		std::fill(buf.begin(), buf.end(), 0.f);
		now = 0;
	}
	void push(float x) {
		buf[static_cast<size_t>(now & mask)] = x;
		now++;
	}
	/// At absolute (fractional) sample index `t` (< now).
	float at(double t) const {
		double f = std::floor(t);
		int64_t i = static_cast<int64_t>(f);
		float u = static_cast<float>(t - f);
		float a = buf[static_cast<size_t>(i & mask)], b = buf[static_cast<size_t>((i + 1) & mask)];
		return a + u * (b - a);
	}
};

/// orage::Shifter's two taps, their window a whole number of periods when
/// the sound has one.
struct TwoTap {
	float phase = 0.f, window = 2400.f;
	void reset() { phase = 0.f; }
	float process(const Ring& r, float ratio, float wantWindow, float aWin) {
		window += aWin * (wantWindow - window);
		phase += (1.f - ratio) / window;
		phase -= std::floor(phase);
		float p2 = phase + 0.5f;
		p2 -= std::floor(p2);
		double now = static_cast<double>(r.now);
		float a = r.at(now - 1.0 - phase * window), b = r.at(now - 1.0 - p2 * window);
		float wa = 0.5f - 0.5f * std::cos(kTwoPi * phase), wb = 0.5f - 0.5f * std::cos(kTwoPi * p2);
		return a * wa + b * wb;
	}
};

/// Grains two periods long, a whole number of periods apart in the sound,
/// laid at the new period (TD-PSOLA); read at `formant` speed inside.
struct Psola {
	static constexpr int kGrains = 12;
	struct Grain {
		double src = 0.0;  // the grain's centre in the ring
		float u = 0.f, half = 0.f, rate = 1.f, period = 1.f;
		bool on = false;
	} g[kGrains];
	double nextOut = 0.0, lastSrc = -1.0;
	void reset() {
		for (Grain& x : g)
			x.on = false;
		nextOut = 0.0;
		lastSrc = -1.0;
	}
	float process(const Ring& r, float period, float ratio, float formant, float latency) {
		double now = static_cast<double>(r.now);
		ratio = clampf(ratio, 0.2f, 5.f);
		formant = clampf(formant, 0.5f, 2.f);
		if (now >= nextOut) {
			double target = now - static_cast<double>(latency);
			double s = target;
			if (lastSrc >= 0.0) {
				double k = std::round((target - lastSrc) / period);
				s = lastSrc + k * period;
				if (std::fabs(s - target) > period)
					s = target;
			}
			lastSrc = s;
			int slot = 0;
			float oldest = -1e9f;
			for (int i = 0; i < kGrains; i++) {
				if (!g[i].on) {
					slot = i;
					oldest = 1e9f;
					break;
				}
				float done = g[i].u / std::max(g[i].half, 1.f);
				if (done > oldest) {
					oldest = done;
					slot = i;
				}
			}
			Grain& n = g[slot];
			n.src = s;
			n.period = period;
			n.rate = formant;
			n.half = period / formant;
			n.u = -n.half;
			n.on = true;
			nextOut = (nextOut < now - 4.0 * period ? now : nextOut) + static_cast<double>(period / ratio);
		}
		float y = 0.f;
		for (Grain& x : g) {
			if (!x.on)
				continue;
			float k = x.u / x.half;  // -1..1
			float wnd = 0.5f + 0.5f * std::cos(kPi * k);
			y += wnd * r.at(x.src + static_cast<double>(x.u * x.rate));
			x.u += 1.f;
			if (x.u >= x.half)
				x.on = false;
		}
		// Hann windows 2P / formant long every P / ratio: they sum to ratio / formant.
		float sum = ratio / formant;
		return y / clampf(sum, 0.6f, 8.f);
	}
};

struct Pitch {
	float sr = 48000.f;
	PeriodDetector det;
	Ring ring[2];
	struct Voice {
		TwoTap tt[2];
		Psola ps[2];
		void reset() {
			for (int c = 0; c < 2; c++) {
				tt[c].reset();
				ps[c].reset();
			}
		}
	} voice[2];
	float auto_ = 0.f;          // 0 = the taps, 1 = the grains (ALGO AUTO)
	float tuneNow = 0.f;        // TUNE: the correction now (semitones)
	float tuneTarget = 1e9f;    // the note it pulls to
	float harmSemis[2] = {0.f, 0.f};
	float lastPeriod = 480.f;
	float aAuto = 0.f, aWin = 0.f, aHarm = 0.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		det.setSampleRate(sr);
		for (Ring& r : ring)
			r.alloc(static_cast<int>(0.12f * sr));
		aAuto = lag(0.03f, sr);
		aWin = lag(0.05f, sr);
		aHarm = lag(0.015f, sr);
		reset();
	}
	void reset() {
		det.reset();
		for (Ring& r : ring)
			r.reset();
		voice[0].reset();
		voice[1].reset();
		for (int v = 0; v < 2; v++)
			voice[v].tt[0].window = voice[v].tt[1].window = 0.05f * sr;
		auto_ = 0.f;
		tuneNow = 0.f;
		tuneTarget = 1e9f;
		harmSemis[0] = harmSemis[1] = 0.f;
		lastPeriod = 0.01f * sr;
	}
	/// One voice at `ratio` on side `c` (AUTO: grains and taps crossfaded).
	float voiceOut(int v, int c, float ratio, float formant, int algo, float period, float window) {
		Voice& vo = voice[v];
		float a = 0.f, b = 0.f;
		bool taps = algo != 2 && (algo == 1 || auto_ < 0.999f);
		bool grains = algo != 1 && (algo == 2 || auto_ > 0.001f);
		if (taps)
			a = vo.tt[c].process(ring[c], ratio, window, aWin);
		if (grains)
			b = vo.ps[c].process(ring[c], period, ratio, formant, 0.025f * sr);
		if (algo == 1)
			return a;
		if (algo == 2)
			return b;
		return a + auto_ * (b - a);
	}
	void process(float& l, float& r, const float* q, bool mono, const Ctx& c) {
		const int mode = pos(q[PT_MODE], kPitchModes), algo = pos(q[PT_ALGO], kPitchAlgos);
		const float shift = static_cast<float>(pos(q[PT_SHIFT], kShiftSteps) - 24) + 1.f * bip(q[PT_FINE]) * 0.5f;
		const float formant = fastd::exp2F(bip(q[PT_FORMANT]));
		const float blend = clamp01(q[PT_BLEND]);
		float in[2] = {l, mono ? l : r};
		const int sides = mono ? 1 : 2;
		det.feed(mono ? l : 0.5f * (l + r));
		for (int s = 0; s < sides; s++)
			ring[s].push(in[s]);
		if (det.voiced && det.period > 1.f)
			lastPeriod = det.period;
		const float period = clampf(lastPeriod, 0.0009f * sr, 0.019f * sr);
		auto_ += aAuto * ((det.voiced ? 1.f : 0.f) - auto_);
		// The taps' window: a whole number of periods near 30 ms on a tone, 50 ms otherwise.
		float window = 0.05f * sr;
		if (det.voiced) {
			float n = std::max(2.f, std::round(0.03f * sr / period));
			window = n * period;
		}
		const float inSemis = det.period > 1.f ? hzToSemis(sr / det.period) : 0.f;
		float out[2] = {0.f, 0.f};
		switch (mode) {
			case PM_OCTAVER: {
				for (int s = 0; s < sides; s++) {
					float o1 = voiceOut(0, s, 0.5f, 1.f, algo, period, window);
					float o2 = voiceOut(1, s, 0.25f, 1.f, algo, period, window);
					out[s] = in[s] + 1.1f * ((1.f - blend) * o1 + blend * o2);
				}
				break;
			}
			case PM_HARMONY: {
				int h = pos(q[PT_INTERVAL], kHarmonies);
				int nv = kHarmonySteps[h][1] ? 2 : 1;
				for (int v = 0; v < nv; v++) {
					float want = det.voiced ? static_cast<float>(scaleInterval(inSemis, kHarmonySteps[h][v], c.root, c.mood))
					                        : harmSemis[v];
					if (std::fabs(want - harmSemis[v]) > 6.f)
						harmSemis[v] = want;  // a new note far away: at once
					harmSemis[v] += aHarm * (want - harmSemis[v]);
				}
				float g = blend * (nv == 2 ? 0.8f : 1.f);
				for (int s = 0; s < sides; s++) {
					float y = in[s];
					for (int v = 0; v < nv; v++)
						y += g * voiceOut(v, s, fastd::exp2F((harmSemis[v] + shift) / 12.f), formant, algo, period, window);
					out[s] = y;
				}
				break;
			}
			case PM_TUNE: {
				if (det.voiced) {
					if (tuneTarget > 1e8f || std::fabs(inSemis - tuneTarget) > 0.65f)
						tuneTarget = nearestInScale(inSemis, c.root, c.mood);
					float want = clampf(tuneTarget - inSemis, -1.f, 1.f);
					float sp = clamp01(q[PT_SPEED]);
					tuneNow += lag(0.001f + 0.2f * sp * sp, sr) * (want - tuneNow);
				}
				float ratio = fastd::exp2F((tuneNow + shift) / 12.f);
				for (int s = 0; s < sides; s++)
					out[s] = voiceOut(0, s, ratio, formant, algo == 0 ? 2 : algo, period, window);
				break;
			}
			default: {
				float ratio = fastd::exp2F(shift / 12.f);
				for (int s = 0; s < sides; s++)
					out[s] = voiceOut(0, s, ratio, formant, algo, period, window);
				break;
			}
		}
		l = knee12(out[0]);
		r = knee12(mono ? out[0] : out[1]);
	}
};

}  // namespace sons4
