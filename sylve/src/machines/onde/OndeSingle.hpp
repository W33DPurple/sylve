#pragma once
// (lot 1412) One ONDE oscillator for a machine that brings its own voice (ROSEE's
// four voices: their gate, body, air and space follow): a table of ONDE's bank
// read band-limited (the octave for the note, a cubic between samples), its
// position, its fold (Fold: the west coast's gesture) and its symmetry, up to
// three voices of unison. Plain C++17, nothing allocated after the bank (built
// by the constructor: Bank::get(), never on the audio thread's first use).
#include "Onde.hpp"

namespace onde {

struct Single {
	static constexpr int kUni = 3;
	const Bank* bank = &Bank::get();
	float sr = 48000.f;
	float ph[kUni] = {0.f, 0.37f, 0.71f};
	Look look;
	Fold fold;
	int count = 0;  // the samples until the read is set again
	float fg = 1.f, fw = 0.f, fb = 0.f, inc[kUni] = {}, gain[kUni] = {1.f, 0.f, 0.f};
	int n = 1;
	float lev = 1.f;
	// (lot2012 rosee5) A table ATELIER sent (rosee/RoseeSent.hpp), read in the place of the
	// bank's: its first frame, its frames, its layout, the harmonics of its first octave, the
	// RMS of each frame (nullptr: 0.5, as ONDE's engine guesses a USER table). nullptr: the
	// bank's table, the code of before.
	const float* sentBase = nullptr;
	int sentFrames = kFrames;
	const Layout* sentLay = nullptr;
	int sentHarm0 = kBankHarm0;
	const float* sentRms = nullptr;
	/// Set at each block by the host; a new table is read from the next sample.
	void setSent(const float* base, int frames, const Layout* lay, int harm0, const float* rms) {
		if (base != sentBase || rms != sentRms)
			count = 0;
		sentBase = base && lay && frames > 0 ? base : nullptr;
		sentFrames = frames > 0 ? frames : kFrames;
		sentLay = lay;
		sentHarm0 = harm0 > 0 ? harm0 : kBankHarm0;
		sentRms = rms;
	}

	void setSampleRate(float rate) { sr = rate > 1000.f ? rate : 48000.f; }
	void reset() {
		ph[0] = 0.f;
		ph[1] = 0.37f;
		ph[2] = 0.71f;
		fold.reset();
		count = 0;
	}
	/// Table `t` (0..kTables-1) for a control 0..1.
	static int tableOf(float x) {
		int t = static_cast<int>(clamp01(x) * static_cast<float>(kTables));
		return t < kTables ? t : kTables - 1;
	}
	/// One sample (about +-1): `hz` the note, `pos` the position, `table` 0..1
	/// over the sixteen tables, `amount` the fold, `symm` its symmetry 0..1
	/// (0.5 = symmetric), `detune` 0: one voice, more: three voices apart (up to 25 cents).
	float process(float hz, float pos, float table, float amount, float symm, float detune) {
		if (--count < 0) {
			count = 31;
			const int t = tableOf(table);
			const float a = clamp01(amount);
			fw = Fold::blendOf(a);
			fg = 1.f + 3.f * a;  // gentler than the engine's (1 + 7a): ROSEE's Mod Indx often at 0.4, its voice filters dark: the fundamental kept
			fb = 0.5f * (2.f * clamp01(symm) - 1.f);  // half the engine's bias at most: at the full one the fold sits on the sine's top and its fundamental goes (ROSEE's Symmetry often at 1: -8 dB)
			const int h0 = sentBase ? sentHarm0 : kBankHarm0;  // (lot2012 rosee5)
			const float room = 0.45f * sr / (hz * static_cast<float>(h0 >> (kLevels - 1)));
			if (fw > 0.f) {
				if (Fold::spread(fg, fw) > room)
					fg = std::max(1.f, (room - 1.f) / (2.f * fw));
				if (Fold::spread(fg, fw) > room)
					fw = std::max(0.f, (room - 1.f) / 2.f);
			}
			const float spread = fw > 0.f ? Fold::spread(fg, fw) : 1.f;
			float r;
			if (sentBase) {  // (lot2012 rosee5) the table ATELIER sent
				look.set(sentBase, sentFrames, clamp01(pos), levelFor(hz, spread, sr, h0), *sentLay);
				const int fs = static_cast<int>(clamp01(pos) * static_cast<float>(sentFrames - 1) + 0.5f);
				r = sentRms ? sentRms[fs < 0 ? 0 : (fs >= sentFrames ? sentFrames - 1 : fs)] : 0.5f;
			}
			else {
				look.set(bank->table(t), kFrames, clamp01(pos), levelFor(hz, spread, sr), houseLayout());
				// The level of the frame read (the bank's measure), a fold pulling it
				// toward a folded sine's: every table and position about as loud.
				int fr = static_cast<int>(clamp01(pos) * static_cast<float>(kFrames - 1) + 0.5f);
				r = bank->rms[t][fr];
			}
			r += fw * (0.62f - r);
			lev = clampf(0.62f / std::max(r, 0.05f), 0.5f, 1.6f);  // a quiet table (bells: its peaks high) not past 1.6
			// Folded: its range back to +-1 (the bias moves it up to 1 + sin(pi b / 2)),
			// and what the fold sends up the voice's filter takes away given back.
			lev *= (1.f + 0.3f * fw * (fg - 1.f)) / (1.f + fw * std::fabs(sin01(0.25f * fb)));
			const float d = clamp01(detune);
			n = d > 0.01f ? kUni : 1;
			const float cents[kUni] = {0.f, -25.f * d, 25.f * d};
			for (int u = 0; u < kUni; u++)
				inc[u] = hz * exp2f_(cents[u] / 1200.f) / sr;
			const float side = n == 1 ? 0.f : clamp01(4.f * d);  // the two others come in over the first quarter
			const float norm = 1.f / std::sqrt(1.f + 2.f * side * side);
			gain[0] = norm;
			gain[1] = gain[2] = side * norm;
			if (room < 1.f)  // above the last octave: nothing that would fold back
				gain[0] = gain[1] = gain[2] = 0.f;
		}
		float y = 0.f;
		for (int u = 0; u < n; u++) {
			float p = ph[u] + inc[u];
			p -= ffloor(p);
			ph[u] = p;
			y += gain[u] * look.read(p);
		}
		y *= lev;
		if (fw > 0.f) {
			y = fold.run(0, y, fg, fw, fb);
			fold.primed = true;
		}
		return y;
	}
};

}  // namespace onde
