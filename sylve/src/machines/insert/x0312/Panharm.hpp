#pragma once
// (2026-12-03, lot 0312 effets) PANHARM, after the Rossum Electro-Music
// Panharmonium ("mutating spectral resynthesizer"): the sound is analysed
// (an FFT of 2048 points every 512 samples), the strongest partials of each
// SLICE are picked (up to 33: VOICES), and a bank of oscillators plays them
// back, gliding from one slice to the next (GLIDE), in a WAVE of their own
// (sine, triangle, saw, square), OCTAVE up or down, FOCUS leaning the choice
// towards the lows or the highs, FREEZE holding the spectrum while the
// oscillators go on, FEEDBACK sending the result back into the analysis.
// Sources: Rossum Panharmonium user's guide (the 33 oscillators, SLICE,
// VOICES, BLUR / GLIDE, FREEZE, CENTER / BANDWIDTH, OCTAVE, WAVE, FEEDBACK);
// the analysis, the matching of partials to oscillators and every value here
// are (est.): the module's firmware is closed.
// The house rule (every insert falls silent by itself): FREEZE holds while
// sound comes in and for 12 s of silence after, then lets go over 2 s.
// The FFT's stages are spread over the samples after each hop (sons3::Fft,
// one stage a sample): no sample pays the whole transform. Everything is
// sized by setSampleRate(); nothing allocated in process().
#include "Studio12.hpp"
#include "../sons3/Fft.hpp"

#include <vector>

namespace ins12 {

constexpr int kPanVoicesMax = 33;
constexpr const char* kLabelsPanVoices[10] = {"1", "2", "3", "4", "6", "8", "12", "16", "24", "33"};
constexpr int kPanVoices[10] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 33};
constexpr const char* kLabelsPanOctave[5] = {"-2 OCT", "-1 OCT", "0", "+1 OCT", "+2 OCT"};
constexpr const char* kLabelsPanWave[4] = {"SINE", "TRI", "SAW", "SQUARE"};
constexpr const char* kLabelsOffOn12[2] = {"OFF", "ON"};

struct Panharm {
	static constexpr int kN = 2048, kHop = 512, kTable = 4096;
	static constexpr float kFreezeHold = 12.f, kFreezeFade = 2.f;
	sons3::Fft fft;
	std::vector<float> ring, window, table, mag;
	std::vector<sons3::Cpx> buf;
	int w = 0, hopCount = 0, stage = -1, slices = 0, ctl = 0;
	float sr = 48000.f, fbOut = 0.f, norm = 1.f, normT = 1.f, silent = 0.f;
	struct Voice {
		float phase = 0.f, lf = 0.f, lfT = 0.f, amp = 0.f, ampT = 0.f, inc = 0.f;
	} v[kPanVoicesMax];
	// what the last analysis found: the partials, strongest first
	float pf[kPanVoicesMax] = {}, pa[kPanVoicesMax] = {};
	int found = 0;
	bool locked = false;  // FREEZE holds what an analysis of sound found
	float fed = 0.f;     // seconds of sound since FREEZE came on
	// (corrfiltres, S9) A long SLICE looked at its last 43 ms only: chords played short, on the tempo,
	// fell between two looks and the insert went silent (0.34 s, SLICE at its top). From kLongSlice hops
	// on, the loudest window of the slice stands in when the last one is 6 dB under it or more.
	static constexpr int kLongSlice = 6;
	std::vector<float> best;
	float bestMs = 0.f;

	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		fft.init(kN);
		ring.assign(kN, 0.f);
		window.assign(kN, 0.f);
		for (int i = 0; i < kN; i++)
			window[static_cast<size_t>(i)] = 0.5f - 0.5f * std::cos(kTwoPi * static_cast<float>(i) / kN);
		table.assign(kTable + 1, 0.f);
		for (int i = 0; i <= kTable; i++)
			table[static_cast<size_t>(i)] = std::sin(kTwoPi * static_cast<float>(i) / kTable);
		mag.assign(kN / 2, 0.f);
		buf.assign(kN, sons3::Cpx());
		best.assign(kN, 0.f);
		reset();
	}
	void reset() {
		std::fill(ring.begin(), ring.end(), 0.f);
		w = hopCount = slices = ctl = 0;
		stage = -1;
		fbOut = 0.f;
		norm = normT = 1.f;
		silent = 0.f;
		for (auto& x : v)
			x = Voice();
		found = 0;
		locked = false;
		fed = bestMs = 0.f;
	}
	int latency() const { return 0; }
	float sine(float ph) const {
		float x = ph * kTable;
		int i = static_cast<int>(x);
		float f = x - static_cast<float>(i);
		i &= kTable - 1;
		return table[static_cast<size_t>(i)] + f * (table[static_cast<size_t>(i + 1)] - table[static_cast<size_t>(i)]);
	}
	/// One voice's sample in `wave`, its harmonics under 0.45 of the rate.
	float voice(float ph, float hz, int wave) const {
		float s = sine(ph);
		if (wave == 0)
			return s;
		float lim = 0.45f * sr;
		float y = s;
		if (wave == 1) {  // triangle: odd harmonics, 1 / n^2, alternating
			static const float a[3] = {-1.f / 9.f, 1.f / 25.f, -1.f / 49.f};
			for (int k = 0; k < 3; k++) {
				float h = static_cast<float>(2 * k + 3);
				if (h * hz > lim)
					break;
				float p = ph * h;
				y += a[k] * sine(p - std::floor(p));
			}
			return 1.2f * y;
		}
		if (wave == 2) {  // saw: every harmonic, 1 / n
			for (int h = 2; h <= 6; h++) {
				if (static_cast<float>(h) * hz > lim)
					break;
				float p = ph * static_cast<float>(h);
				y += sine(p - std::floor(p)) / static_cast<float>(h);
			}
			return 0.75f * y;
		}
		for (int h = 3; h <= 9; h += 2) {  // square: odd harmonics, 1 / n
			if (static_cast<float>(h) * hz > lim)
				break;
			float p = ph * static_cast<float>(h);
			y += sine(p - std::floor(p)) / static_cast<float>(h);
		}
		return 0.75f * y;
	}
	/// The partials of the transform in `buf`: the local peaks between 30 Hz
	/// and 12 kHz, scored by FOCUS, the `want` strongest kept.
	void analyse(int want, float focus) {
		const float binHz = sr / kN;
		int lo = std::max(2, static_cast<int>(30.f / binHz)), hi = std::min(kN / 2 - 3, static_cast<int>(12000.f / binHz));
		double total = 0.0;
		for (int k = 1; k < kN / 2; k++) {
			float e = buf[static_cast<size_t>(k)].re * buf[static_cast<size_t>(k)].re + buf[static_cast<size_t>(k)].im * buf[static_cast<size_t>(k)].im;
			mag[static_cast<size_t>(k)] = e;
			if (k >= lo && k <= hi)
				total += e;
		}
		// a partial of amplitude A gives about 3 N^2 A^2 / 32 over its bins (a Hann window)
		const float ampOf = std::sqrt(32.f / 3.f) / static_cast<float>(kN);
		const float floorE = 1e-7f * static_cast<float>(kN) * static_cast<float>(kN);  // about -70 dB under 5 V
		found = 0;
		float score[kPanVoicesMax];
		double kept = 0.0;
		for (int k = lo; k <= hi; k++) {
			float e = mag[static_cast<size_t>(k)];
			if (e < floorE || e <= mag[static_cast<size_t>(k - 1)] || e < mag[static_cast<size_t>(k + 1)])
				continue;
			float a = std::log(mag[static_cast<size_t>(k - 1)] + 1e-20f), b = std::log(e), c = std::log(mag[static_cast<size_t>(k + 1)] + 1e-20f);
			float den = a - 2.f * b + c;
			float d = std::fabs(den) > 1e-9f ? clampf(0.5f * (a - c) / den, -0.5f, 0.5f) : 0.f;
			float hz = (static_cast<float>(k) + d) * binHz;
			float en = mag[static_cast<size_t>(k - 1)] + e + mag[static_cast<size_t>(k + 1)] + mag[static_cast<size_t>(k - 2)] + mag[static_cast<size_t>(k + 2)];
			float sc = en * std::pow(hz / 700.f, 2.f * focus);
			// keep the `want` best scores (insertion into a short sorted list)
			int at = found;
			if (found == want) {
				if (sc <= score[want - 1])
					continue;
				at = want - 1;
			}
			else
				found++;
			while (at > 0 && score[at - 1] < sc) {
				score[at] = score[at - 1];
				pf[at] = pf[at - 1];
				pa[at] = pa[at - 1];
				at--;
			}
			score[at] = sc;
			pf[at] = hz;
			pa[at] = ampOf * std::sqrt(en);
		}
		for (int i = 0; i < found; i++)
			kept += static_cast<double>(pa[i]) * pa[i] * (3.0 * kN * kN / 32.0);
		// what the partials left out carried, given back in part (at most +8 dB)
		normT = kept > 1e-12 ? clampf(std::sqrt(static_cast<float>(total / kept)), 1.f, 2.5f) : normT;
		normT = std::sqrt(normT);
	}
	/// The partials found to the oscillators: each to the nearest sounding
	/// one (it glides), else to the quietest (it starts there).
	void assign(int voices, float octave, bool freeze) {
		bool used[kPanVoicesMax] = {};
		if (!freeze) {
			for (int i = 0; i < found; i++) {
				float lt = std::log2(std::max(pf[i], 1.f)) + octave;
				int best = -1;
				float bd = 0.35f;
				for (int k = 0; k < voices; k++) {
					if (used[k] || v[k].amp < 1e-4f)
						continue;
					float dd = std::fabs(v[k].lf - lt);
					if (dd < bd) {
						bd = dd;
						best = k;
					}
				}
				if (best < 0) {
					float qa = 1e9f;
					for (int k = 0; k < voices; k++)
						if (!used[k] && v[k].amp < qa) {
							qa = v[k].amp;
							best = k;
						}
				}
				if (best < 0)
					break;
				used[best] = true;
				if (v[best].amp < 1e-4f)
					v[best].lf = lt;
				v[best].lfT = lt;
				v[best].ampT = pa[i];
			}
			for (int k = 0; k < kPanVoicesMax; k++)
				if (!used[k] || k >= voices)
					v[k].ampT = 0.f;
		}
		else
			for (int k = voices; k < kPanVoicesMax; k++)
				v[k].ampT = 0.f;
	}
	/// q: VOICES, SLICE, GLIDE, FREEZE, OCTAVE, WAVE, FOCUS, FEEDBACK.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		float inL = l, inR = mono ? l : r;
		float mid = 0.5f * (inL + inR);
		int voices = kPanVoices[pos(q[0], 10)];
		int every = 1 + static_cast<int>(std::lround(31.f * std::pow(clampf(q[1], 0.f, 1.f), 2.f)));
		bool freeze = pos(q[3], 2) == 1;
		if (!freeze) {
			locked = false;
			fed = 0.f;
		}
		else if (std::fabs(mid) > 1e-3f)
			fed += 1.f / sr;
		float octave = static_cast<float>(pos(q[4], 5) - 2);
		int wave = pos(q[5], 4);
		// FREEZE lets go after 12 s of silence (the house rule)
		silent = std::fabs(mid) > 1e-3f ? 0.f : silent + 1.f / sr;
		float hold = freeze && locked ? clampf(1.f - (silent - kFreezeHold) / kFreezeFade, 0.f, 1.f) : 1.f;
		float fbk = 0.8f * clampf(q[7], 0.f, 1.f);
		ring[static_cast<size_t>(w)] = mid + fbk * fbOut;
		w = (w + 1) & (kN - 1);
		if (++hopCount >= kHop) {
			hopCount = 0;
			bool older = false;
			if (every >= kLongSlice) {
				float ms = 0.f;
				for (float x : ring)
					ms += x * x;
				if (ms > bestMs) {
					bestMs = ms;
					for (int i = 0; i < kN; i++)
						best[static_cast<size_t>(i)] = ring[static_cast<size_t>((w + i) & (kN - 1))];
				}
				older = bestMs > 4.f * ms;
			}
			if (++slices >= every && stage < 0) {
				slices = 0;
				bestMs = 0.f;
				for (int i = 0; i < kN; i++) {
					sons3::Cpx& c = buf[static_cast<size_t>(i)];
					c.re = (older ? best[static_cast<size_t>(i)] : ring[static_cast<size_t>((w + i) & (kN - 1))]) * window[static_cast<size_t>(i)];
					c.im = 0.f;
				}
				stage = 0;
			}
		}
		if (stage >= 0) {
			fft.stage(buf.data(), stage, false);
			if (++stage >= fft.stages()) {
				stage = -1;
				// FREEZE set before any sound came would hold silence: until a tenth of
				// a second of sound has been analysed it goes on listening
				bool hold2 = freeze && locked;
				if (!hold2) {
					analyse(voices, bipolar(clampf(q[6], 0.f, 1.f)));
					if (freeze && found > 0 && fed >= 0.1f)
						locked = true;
				}
				assign(voices, octave, hold2);
			}
		}
		// the oscillators: glide and levels at a control rate of 16 samples
		if ((ctl++ & 15) == 0) {
			float slice = static_cast<float>(every * kHop) / sr;
			float kg = lagCoef(0.003f + 1.5f * std::pow(clampf(q[2], 0.f, 1.f), 2.f), sr / 16.f);
			float ka = lagCoef(std::max(0.012f, 0.4f * slice), sr / 16.f);
			norm += lagCoef(0.2f, sr / 16.f) * (normT - norm);
			for (int k = 0; k < kPanVoicesMax; k++) {
				Voice& x = v[k];
				x.lf += kg * (x.lfT - x.lf);
				x.amp += ka * (x.ampT * hold - x.amp);
				if (x.amp < 1e-6f && x.ampT <= 0.f)
					x.amp = 0.f;
				float hz = std::exp2(x.lf);
				x.inc = hz < 0.45f * sr ? hz / sr : 0.f;
			}
		}
		float ol = 0.f, orr = 0.f;
		for (int k = 0; k < kPanVoicesMax; k++) {
			Voice& x = v[k];
			if (x.amp <= 0.f)
				continue;
			x.phase += x.inc;
			x.phase -= std::floor(x.phase);
			float y = x.amp * voice(x.phase, x.inc * sr, wave);
			// the voices a little apart: the even ones left, the odd ones right
			float side = (k & 1) ? 0.35f : -0.35f;
			ol += y * (1.f - side);
			orr += y * (1.f + side);
		}
		ol *= norm;
		orr *= norm;
		fbOut = clampf(0.5f * (ol + orr), -10.f, 10.f);
		l = stageCeiling(ol, 8.f, 10.f);
		r = stageCeiling(orr, 8.f, 10.f);
	}
};

}  // namespace ins12
