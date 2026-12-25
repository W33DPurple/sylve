#pragma once
// (2026-11-17, lot SONS3, agent effets) KEY RES: six resonators (combs with
// their feedback damped and bounded) tuned to Push Core's KEY and MOOD, read
// from its transport as it plays: a drum loop, a noise, a voice ring in the
// key of the song. NOTES chooses which notes (OCTAVES of the root, FIFTHS,
// the TRIAD of the mood, its SEVENTH, SUS4, the first six degrees of its
// SCALE: the third is minor in a minor mood), OCTAVE moves them (+/-2), DECAY
// is the ring's time (0.1 .. 10 s), DAMP darkens it, SPREAD opens them left
// and right (and detunes the right side a little), TONE is what excites them
// (a low pass on the sound that goes in). A change of key or of mood glides
// (20 ms). Nothing was tuned to the key in the house: the insert's COMB has
// a frequency, ORAGE's COMB a note.
// The feedback stays under 1 and a soft limit sits in each loop: the ring
// always dies away by itself once the sound stops, settings at their ends
// included. Free of <rack.hpp>; nothing allocates in process().
#include "../../../theory/Theory.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace sons3 {

enum KeyKnob { KR_NOTES, KR_OCTAVE, KR_DECAY, KR_DAMP, KR_SPREAD, KR_TONE, kKeyKnobs };
constexpr int kKeyModes = 6;
constexpr const char* kLabelsKeyNotes[kKeyModes] = {"OCTAVES", "FIFTHS", "TRIAD", "SEVENTH", "SUS4", "SCALE"};
constexpr const char* kLabelsOctave5[5] = {"-2", "-1", "0", "+1", "+2"};

struct KeyRes {
	static constexpr int kRes = 6;
	std::vector<float> buf[2][kRes];
	int size = 0, w = 0;
	float sr = 48000.f;
	float dNow[2][kRes] = {}, dWant[2][kRes] = {}, fb[kRes] = {}, inG[kRes] = {}, lp[2][kRes] = {};
	float panL[kRes] = {}, panR[kRes] = {};
	float toneZ[2] = {}, toneA = 1.f, dampA = 1.f, glide = 0.001f;
	int count = 0;
	int keyFor = -1;
	float outG = 1.f, outNow = -1.f;  // (FIX2) OCTAVE and DAMP: the level given back (retune()), gliding
	float setFor[kKeyKnobs] = {};
	// (v10 console) A 10 Hz high-pass at the output: the combs' DC gain gave
	// 0.27 V of DC at the defaults, 0.96 V with OCTAVE +2, 0.76 V with DAMP 1.
	float dcX[2] = {}, dcY[2] = {}, dcR = 0.9987f;

	/// Allocates: never on the audio thread.
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		size = static_cast<int>(sr / 15.f) + 8;
		for (auto& side : buf)
			for (auto& b : side)
				b.assign(static_cast<size_t>(size), 0.f);
		glide = 1.f - std::exp(-1.f / (0.02f * sr));
		dcR = std::exp(-6.2831853f * 10.f / sr);  // (v10)
		reset();
	}
	void reset() {
		for (auto& side : buf)
			for (auto& b : side)
				std::fill(b.begin(), b.end(), 0.f);
		w = 0;
		for (int c = 0; c < 2; c++)
			for (int i = 0; i < kRes; i++) {
				lp[c][i] = 0.f;
				dNow[c][i] = 0.f;
			}
		toneZ[0] = toneZ[1] = 0.f;
		dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0.f;  // (v10)
		keyFor = -1;
		count = 0;
		outNow = -1.f;
	}
	/// The semitones of resonator `i` above the root, mode `m`, in mood `s`.
	static int semis(int m, int i, const theory::Scale& s) {
		static const int kOct[kRes] = {-12, 0, 12, 24, 36, 48};
		static const int kFifth[kRes] = {0, 7, 12, 19, 24, 31};
		static const int kDeg[4][kRes] = {{0, 2, 4, 7, 9, 11}, {0, 2, 4, 6, 7, 9}, {0, 3, 4, 7, 10, 11}, {0, 1, 2, 3, 4, 5}};
		if (m == 0)
			return kOct[i];
		if (m == 1)
			return kFifth[i];
		// A degree of the mood (a scale of fewer notes wraps by octaves).
		// (GAMMES) The chords of a scale that is not stacked: theory::chordSteps.
		int set = std::min(std::max(m - 2, 0), 3);
		return theory::degreeToSemitone(s, set < 3 ? theory::chordStep(s, 0, kDeg[set][i]) : kDeg[set][i]);
	}
	void retune(const float* q, int root, int mood) {
		int m = std::min(std::max(static_cast<int>(std::lround(q[KR_NOTES])), 0), kKeyModes - 1);
		int oct = std::min(std::max(static_cast<int>(std::lround(q[KR_OCTAVE])), 0), 4) - 2;
		const theory::Scale& s = theory::mood(mood);
		float t60 = 0.1f * std::pow(100.f, std::min(std::max(q[KR_DECAY], 0.f), 1.f));
		float spread = std::min(std::max(q[KR_SPREAD], 0.f), 1.f);
		for (int i = 0; i < kRes; i++) {
			int note = 48 + ((root % 12) + 12) % 12 + 12 * oct + semis(m, i, s);
			float hz = 440.f * std::exp2((note - 69) / 12.f);
			hz = std::min(std::max(hz, 16.f), 0.4f * sr);
			float d = sr / hz;
			dWant[0][i] = d;
			dWant[1][i] = d * std::exp2(-spread * 8.f / 1200.f);
			float g = std::pow(10.f, -3.f * (d / sr) / t60);
			fb[i] = std::min(g, 0.9995f);
			inG[i] = std::sqrt(std::max(1.f - fb[i] * fb[i], 1e-4f)) * 0.9f;
			float p = (i % 2 ? 1.f : -1.f) * spread * (0.5f + 0.1f * i);
			panL[i] = std::sqrt(1.f - p);
			panR[i] = std::sqrt(1.f + p);
		}
		float damp = std::min(std::max(q[KR_DAMP], 0.f), 1.f);
		dampA = 1.f - std::exp(-6.2831853f * std::min(18000.f * std::pow(1.f / 18.f, damp), 0.45f * sr) / sr);
		// (FIX2, re-analysis: OCTAVE went +10 .. -8 dB, 18 dB on one switch; DAMP at
		// its end -9.5 dB) A comb an octave up has half as many teeth on the sound:
		// 4 dB an octave given back; what DAMP darkens the same (its default 0.4: 0 dB).
		float dampDb = damp < 0.4f ? -3.7f * (0.4f - damp) / 0.4f : 8.f * (damp - 0.4f) / 0.6f;
		outG = std::pow(10.f, (4.f * static_cast<float>(oct) + dampDb) / 20.f);
		float tone = std::min(std::max(q[KR_TONE], 0.f), 1.f);
		toneA = 1.f - std::exp(-6.2831853f * std::min(300.f * std::pow(40.f, tone), 0.45f * sr) / sr);
	}
	static float soft(float v) {
		float x = v * 0.125f;
		x = x > 3.f ? 3.f : (x < -3.f ? -3.f : x);
		return 8.f * x * (27.f + x * x) / (27.f + 9.f * x * x);
	}
	void process(float& l, float& r, const float* q, int root, int mood) {
		if (size <= 0)
			return;
		// The tuning: each 64 samples, or at once when the key moved.
		int key = (((root % 12) + 12) % 12) * 16 + mood;
		bool moved = key != keyFor;
		for (int k = 0; k < kKeyKnobs && !moved; k++)
			moved = q[k] != setFor[k];
		if (moved || --count <= 0) {
			bool first = keyFor < 0;
			retune(q, root, mood);
			for (int k = 0; k < kKeyKnobs; k++)
				setFor[k] = q[k];
			keyFor = key;
			count = 64;
			if (first)
				for (int c = 0; c < 2; c++)
					for (int i = 0; i < kRes; i++)
						dNow[c][i] = dWant[c][i];
		}
		float in[2] = {l, r}, out[2] = {0.f, 0.f};
		for (int c = 0; c < 2; c++) {
			float x = toneZ[c] += toneA * (in[c] - toneZ[c]);
			for (int i = 0; i < kRes; i++) {
				dNow[c][i] += glide * (dWant[c][i] - dNow[c][i]);
				float rp = static_cast<float>(w) - dNow[c][i];
				while (rp < 0.f)
					rp += static_cast<float>(size);
				int i0 = static_cast<int>(rp);
				float f = rp - static_cast<float>(i0);
				if (i0 >= size)
					i0 -= size;
				int i1 = i0 + 1 >= size ? 0 : i0 + 1;
				const std::vector<float>& b = buf[c][i];
				float y = b[static_cast<size_t>(i0)] + f * (b[static_cast<size_t>(i1)] - b[static_cast<size_t>(i0)]);
				lp[c][i] += dampA * (y - lp[c][i]);
				float v = soft(x * inG[i] + fb[i] * lp[c][i]);
				buf[c][i][static_cast<size_t>(w)] = v;
				out[c] += y * (c ? panR[i] : panL[i]);
			}
		}
		w = w + 1 >= size ? 0 : w + 1;
		outNow = outNow < 0.f ? outG : outNow + glide * (outG - outNow);
		const float norm = 0.41f * outNow;  // 1 / sqrt(6)
		l = out[0] * norm;
		r = out[1] * norm;
		// (v10) the DC taken away (10 Hz, one pole)
		float hl = l - dcX[0] + dcR * dcY[0], hr = r - dcX[1] + dcR * dcY[1];
		dcX[0] = l;
		dcX[1] = r;
		dcY[0] = hl;
		dcY[1] = hr;
		l = hl;
		r = hr;
		if (!std::isfinite(l) || !std::isfinite(r)) {
			reset();
			l = r = 0.f;
		}
	}
};

}  // namespace sons3
