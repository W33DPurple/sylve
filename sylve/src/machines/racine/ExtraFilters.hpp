#pragma once
// (corrfiltres, 24/12, manques § 3) THE FILTERS EVERY LIST MISSED, one cell for
// all of them: RACINE's and SPORE's bodies (Filters.hpp), FILTER+ and so every
// machine with a MODEL (core/OwnFilter.hpp).
//   LP 12, LP 24, HP 12, BP 12   the clean state-variable cell of CLEAN 12 / 24
//   NOTCH    a wide notch (FORET's: a thin one is not heard), RESO narrows it
//   COMB +   a comb tuned to the cutoff (RESO its feedback): every harmonic
//   COMB -   the same with the echo turned over: the odd ones, an octave lower
//   VOWEL    three formants, the cutoff's ten octaves walk A E I O U, RESO sharpens
//   MORPH    a 12 dB cell with a set resonance: RESO walks low, band, high
// The volts of Rack (+-5). A comb's line (8192 samples) comes from a pool of
// fixed lines taken without a lock when it starts and given back when the cell
// is emptied: nothing is allocated on the audio thread, a cell that is not a
// comb holds none. The pool empty (128 stereo combs at once): the sound passes.
// SYNTHI: the Synthi AKS's ladder (synthi::VcsFilter), once SPORE's alone.
#include "../insert/house/Vowels.hpp"
#include "../synthi/Filter.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace xfilt {

enum Kind { X_LP12, X_LP24, X_HP12, X_BP12, X_NOTCH, X_COMBP, X_COMBM, X_VOWEL, X_MORPH, X_COUNT };
constexpr float kPi = 3.14159265358979f;

struct CombPool {
	static constexpr int kLen = 8192, kLines = 256;  // 8 MB of zero pages, touched only when a comb plays
	inline static float data[kLines][kLen];
	inline static std::atomic<uint32_t> used[kLines / 32];
	static int take() {
		for (int w = 0; w < kLines / 32; w++) {
			uint32_t u = used[w].load(std::memory_order_relaxed);
			while (u != 0xFFFFFFFFu) {
				int b = 0;
				while ((u >> b) & 1u)
					b++;
				if (used[w].compare_exchange_weak(u, u | (1u << b), std::memory_order_acquire, std::memory_order_relaxed))
					return w * 32 + b;
			}
		}
		return -1;
	}
	static void give(int i) { used[i / 32].fetch_and(~(1u << (i % 32)), std::memory_order_release); }
};
/// One line of the pool: moved with its cell; a copy starts without one.
struct CombLine {
	int id = -1;
	bool denied = false;  // the pool was empty: asked again at the next reset
	int at = 0, filled = 0;
	CombLine() = default;
	CombLine(const CombLine&) {}
	CombLine(CombLine&& o) noexcept { steal(o); }
	CombLine& operator=(const CombLine& o) {
		if (this != &o)
			drop();
		return *this;
	}
	CombLine& operator=(CombLine&& o) noexcept {
		if (this != &o) {
			drop();
			steal(o);
		}
		return *this;
	}
	~CombLine() { drop(); }
	void steal(CombLine& o) {
		id = o.id;
		denied = o.denied;
		at = o.at;
		filled = o.filled;
		o.id = -1;
		o.at = o.filled = 0;
	}
	void drop() {
		if (id >= 0)
			CombPool::give(id);
		id = -1;
		denied = false;
		at = filled = 0;
	}
	bool ready() {
		if (id < 0 && !denied) {
			id = CombPool::take();
			denied = id < 0;
			at = filled = 0;
		}
		return id >= 0;
	}
	float read(float d) const {
		const int i = static_cast<int>(d);
		const float fr = d - static_cast<float>(i);
		return tap(i) + fr * (tap(i + 1) - tap(i));
	}
	float tap(int i) const { return i > filled ? 0.f : CombPool::data[id][(at - i) & (CombPool::kLen - 1)]; }
	void write(float x) {
		CombPool::data[id][at] = x;
		at = (at + 1) & (CombPool::kLen - 1);
		filled = filled < CombPool::kLen - 2 ? filled + 1 : filled;
	}
};

/// (LOT0312) SYNTHI: the filter / oscillator of the Synthi AKS (synthi::VcsFilter,
/// the four-state diode ladder of the VCS3, at its own 4x and its decimator),
/// at the host rate. RESO 0..1 is its RESPONSE 0..7: it rings on its own from
/// RESPONSE 5 (RESO 0.71), as the machine does. The cutoff: at RESPONSE 0 the
/// ladder's corner (-3 dB) is 0.197 of the pitch it rings at (its dial); SPORE's
/// cutoff is that corner at RESO 0, the ringing pitch from RESPONSE 5, and
/// between the two the dial slides by octaves with the feedback (est.), so that
/// the sweep of the knob stays where the other filters have it. The input is put
/// on the machine's scale (5 V of Rack = 1 V, an oscillator of the Synthi) and
/// brought back.
struct SynthiFilter {
	synthi::VcsFilter f;
	static constexpr float kCornerOct = 2.341f;  // log2(1 / 0.197)
	static constexpr float kMaxResponse = 7.f;
	void setSampleRate(float rate) { f.setSampleRate(rate); }
	void reset() { f.reset(); }
	static float response(float reso) { return kMaxResponse * std::min(std::max(reso, 0.f), 1.f); }
	float process(float x, float hz, float reso) {
		float k = synthi::filterK(response(reso));
		float ring = hz * std::exp2(kCornerOct * (1.f - std::min(1.f, k / synthi::kFilterKRing)));
		return 5.f * f.process(0.2f * x, ring, k);
	}
};

struct Cell {
	struct Svf {
		float ic1 = 0.f, ic2 = 0.f, lp = 0.f, bp = 0.f, hp = 0.f;
		void step(float x, float g, float k) {
			const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2, v3 = x - ic2;
			const float v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
			ic1 = 2.f * v1 - ic1;
			ic2 = 2.f * v2 - ic2;
			lp = v2;
			bp = v1;
			hp = x - k * v1 - v2;
		}
	};
	float sr = 48000.f;
	Svf s[2], v[3];
	CombLine line;
	float dly = 0.f, damp = 0.f, glide = 0.01f;
	float gHz = -1.f, g = 0.f;
	float vHz = -1.f, vReso = -1.f, vg[3] = {}, vk[3] = {1.f, 1.f, 1.f}, va[3] = {};
	static constexpr float kMorphK = 1.3f;  // MORPH's resonance (the RESO of LP 12 at 8 %)

	void setSampleRate(float rate) {
		sr = rate;
		glide = 1.f - std::exp(-1.f / (0.002f * rate));
		gHz = vHz = -1.f;
		reset();
	}
	void reset() {
		for (Svf& c : s)
			c = Svf();
		for (Svf& c : v)
			c = Svf();
		line.drop();
		dly = damp = 0.f;
	}
	void vowelAt(float hz, float reso) {
		vHz = hz;
		vReso = reso;
		const float w = std::min(1.f, std::max(0.f, std::log2(hz / 20.f) / 10.f)) * 4.f;
		const int i = std::min(3, static_cast<int>(w));
		const float t = w - static_cast<float>(i), sharp = 0.5f + 2.5f * reso, lift = std::exp2(1.66f * reso);
		for (int n = 0; n < 3; n++) {
			const housefx::Formant &a = housefx::kVowels[i], &b = housefx::kVowels[i + 1];
			const float f = a.hz[n] * std::pow(b.hz[n] / a.hz[n], t);
			vg[n] = std::tan(kPi * std::min(f, 0.45f * sr) / sr);
			vk[n] = std::min(2.f, std::max(0.02f, (a.bw[n] + (b.bw[n] - a.bw[n]) * t) / f / sharp));
			va[n] = 2.f * lift * (a.amp[n] + (b.amp[n] - a.amp[n]) * t) * vk[n];
		}
	}
	float process(int kind, float x, float hz, float reso) {
		x = std::isfinite(x) ? std::min(std::max(x, -30.f), 30.f) : 0.f;
		hz = std::min(std::max(hz, 10.f), 0.45f * sr);
		reso = std::min(std::max(reso, 0.f), 1.f);
		float y = 0.f;
		if (kind == X_COMBP || kind == X_COMBM) {
			if (!line.ready())
				return x;
			const float want = std::min(std::max(sr / hz, 2.f), static_cast<float>(CombPool::kLen - 4));
			dly = dly <= 0.f ? want : dly + (want - dly) * glide;
			// Its loop's tone falls a little (0.6 a sample) and folds softly at 8 V.
			damp += 0.6f * (line.read(dly) - damp);
			const float fb = 0.4f + 0.58f * reso;
			const float w = x + (kind == X_COMBP ? fb : -fb) * damp;
			y = (1.f - 0.5f * fb) * w;
			line.write(8.f * std::tanh(0.125f * w));
		}
		else if (kind == X_VOWEL) {
			if (hz != vHz || reso != vReso)
				vowelAt(hz, reso);
			for (int n = 0; n < 3; n++) {
				v[n].step(x, vg[n], vk[n]);
				y += va[n] * v[n].bp;
			}
		}
		else {
			if (hz != gHz) {
				gHz = hz;
				g = std::tan(kPi * hz / sr);
			}
			const float k = 1.4142136f - 1.38f * reso;
			switch (kind) {
				case X_LP24:
					s[0].step(x, g, 1.847759f);
					s[1].step(s[0].lp, g, 0.765367f - 0.745f * reso);
					y = s[1].lp;
					break;
				case X_HP12: s[0].step(x, g, k); y = s[0].hp; break;
				case X_BP12: s[0].step(x, g, k); y = k * s[0].bp; break;
				case X_NOTCH: s[0].step(x, g, 6.f - 5.f * reso); y = s[0].lp + s[0].hp; break;
				case X_MORPH: {
					s[0].step(x, g, kMorphK);
					const float b = kMorphK * s[0].bp;
					y = reso < 0.5f ? s[0].lp + (b - s[0].lp) * (2.f * reso) : b + (s[0].hp - b) * (2.f * reso - 1.f);
					break;
				}
				default: s[0].step(x, g, k); y = s[0].lp; break;
			}
		}
		if (!std::isfinite(y)) {
			reset();
			y = 0.f;
		}
		return y;
	}
};

}  // namespace xfilt
