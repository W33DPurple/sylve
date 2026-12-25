#pragma once
// (2026-11-17, lot SONS3, agent effets) The convolution reverb, as Push Core's
// send REVERB plays it (engine CONV, core/SharedFx.hpp) and as the insert
// CONV REV does (core/Insert.hpp): a mono sound (the two sides summed) through
// a pre-delay, into the convolver (Convolver.hpp: no latency, the work spread),
// out on two sides, then WIDTH (mid / side), TONE (a low pass), LOW CUT (the
// insert's: a high pass).
//
// Its settings (the order of both): SPACE, SIZE, DAMP, PRE-DLY, WIDTH, TONE,
// VARIANT, LOW CUT. SPACE, SIZE, DAMP and VARIANT make the response
// (IrGen.hpp): the audio thread only publishes what they are (atomics, as the
// MOD, an LFO, a step lock or a rack macro play them); the UI thread
// (serviceUi(), each frame) sees a change, waits two frames that it settles,
// and builds the new response on a thread of its own (tens of milliseconds:
// nothing on the audio thread, nothing that blocks the panel); the convolver
// crossfades to it at its next boundary (85 ms at most at 48 kHz). The others
// act at once. The first response is built where the reverb is made (its
// first setSampleRate(), not on the audio thread): it sounds at once.
// A rate that changes later: the response is built again at the new rate
// (until then the old one plays, a little longer or shorter).
#include "Convolver.hpp"
#include "IrGen.hpp"

#include <atomic>
#include <cmath>
#include <string>
#include <thread>
#include <vector>

namespace sons3 {

enum ConvKnob { CK_SPACE, CK_SIZE, CK_DAMP, CK_PRE, CK_WIDTH, CK_TONE, CK_VARIANT, CK_LOWCUT, kConvKnobs };
constexpr float kConvDefaults[kConvKnobs] = {static_cast<float>(SP_HALL), 0.5f, 0.4f, 0.1f, 0.5f, 0.8f, 0.f, 0.f};
/// Push Core's send: 10.9 s at 48 kHz (16 MB with its response); an insert: 5.5 s.
constexpr int kCoreCap = 1 << 19;
constexpr int kInsertCap = 1 << 18;
constexpr float kPreMaxSeconds = 0.2f;
inline float convToneHz(float v) { return 1500.f * std::pow(12.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }
inline float convLowCutHz(float v) { return 20.f * std::pow(50.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }

struct ConvReverb {
	Convolver conv;
	int cap;
	float sr = 48000.f;
	bool made = false;
	std::vector<float> pre;
	int preW = 0;
	float toneZ[2] = {}, toneA = 1.f, toneFor = -1.f;
	float lcZ[2] = {}, lcA = 0.f, lcFor = -1.f, lcG = 1.f;
	float preNow = -1.f;  // the pre-delay, in samples, gliding
	// What the response is made from, as the audio thread plays it.
	std::atomic<int> wSpace{SP_HALL}, wSize{100}, wDamp{80}, wVar{0};
	std::atomic<float> wSr{48000.f};
	int cSpace = -1, cSize = -1, cDamp = -1, cVar = -1;
	// The builder (UI thread).
	std::thread th;
	std::atomic<bool> busy{false};
	IrSpectra* result = nullptr;  // the worker's, read once `busy` is false
	IrSpec asked, seen;
	int stable = 0;
	std::string userDir;    // "" = <Documents>\PushRack\IR (a test gives its own)
	std::string shownName;  // the response playing (or coming), for a display

	explicit ConvReverb(int capacity = kCoreCap) : conv(capacity), cap(capacity) {}
	~ConvReverb() {
		if (th.joinable())
			th.join();
		delete result;
	}
	ConvReverb(const ConvReverb&) = delete;
	ConvReverb& operator=(const ConvReverb&) = delete;

	IrSpec wanted() const {
		IrSpec s;
		s.space = wSpace.load(std::memory_order_relaxed);
		s.sizeQ = wSize.load(std::memory_order_relaxed);
		s.dampQ = wDamp.load(std::memory_order_relaxed);
		s.variant = wVar.load(std::memory_order_relaxed);
		s.sr = wSr.load(std::memory_order_relaxed);
		s.cap = cap;
		s.userDir = userDir;
		return s;
	}
	/// The first call (where the reverb is made) allocates and builds the
	/// first response; later ones (the audio thread's) allocate nothing.
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		wSr.store(sr, std::memory_order_relaxed);
		toneFor = lcFor = -1.f;
		preNow = -1.f;
		if (made)
			return;
		pre.assign(static_cast<size_t>(std::max(sr, 96000.f) * (kPreMaxSeconds + 0.01f)) + 8, 0.f);
		IrSpec s = wanted();
		IrOut o;
		irGenerate(s, o);
		conv.setFirst(makeSpectra(o.l.data(), o.r.data(), o.length(), o.name.c_str()));
		shownName = o.name;
		asked = seen = s;
		made = true;
	}
	/// Silence (a patch loaded, an engine taken): the tail forgotten.
	void reset() {
		conv.reset();
		std::fill(pre.begin(), pre.end(), 0.f);
		preW = 0;
		toneZ[0] = toneZ[1] = lcZ[0] = lcZ[1] = 0.f;
		preNow = -1.f;
	}
	/// Seconds the tail lasts after the last sound in (the response, the pre-delay).
	float tailSeconds() const { return static_cast<float>(conv.length()) / sr + kPreMaxSeconds + 0.05f; }

	/// One sample; `k` the settings (kConvKnobs; LOW CUT 0 = none).
	void process(float inL, float inR, const float* k, float& ol, float& orr) {
		publish(k);
		float x = 0.5f * (inL + inR);
		float yl = 0.f, yr = 0.f;
		if (!pre.empty()) {
			int size = static_cast<int>(pre.size());
			pre[static_cast<size_t>(preW)] = x;
			float want = clampf(k[CK_PRE], 0.f, 1.f) * kPreMaxSeconds * sr;
			want = std::min(want, static_cast<float>(size - 2));
			preNow = preNow < 0.f ? want : preNow + (want - preNow) * 0.0005f;
			// The whole samples and the fraction apart (a float near the
			// buffer's length would round onto it).
			int di = static_cast<int>(preNow);
			float f = preNow - static_cast<float>(di);
			int i0 = preW - di;
			if (i0 < 0)
				i0 += size;
			int i1 = i0 > 0 ? i0 - 1 : size - 1;  // one sample older
			x = pre[static_cast<size_t>(i0)] + f * (pre[static_cast<size_t>(i1)] - pre[static_cast<size_t>(i0)]);
			preW = preW + 1 >= size ? 0 : preW + 1;
		}
		conv.process(x, yl, yr);
		// WIDTH: 0 = mono, 50 % = the response as it is, 100 % = twice its sides.
		// (FIX2, re-analysis: WIDTH at its end +3.5 dB, at 0 -2.3 dB) the loudness
		// kept: the response's two sides are about as strong as its middle.
		float wd = clampf(k[CK_WIDTH], 0.f, 1.f);
		float wg = std::sqrt(2.f / (1.f + 4.f * wd * wd));
		float m = 0.5f * (yl + yr) * wg, s = 0.5f * (yl - yr) * 2.f * wd * wg;
		yl = m + s;
		yr = m - s;
		float tone = clampf(k[CK_TONE], 0.f, 1.f);
		if (tone < 0.995f) {
			if (tone != toneFor) {
				toneFor = tone;
				toneA = 1.f - std::exp(-6.2831853f * std::min(convToneHz(tone), 0.45f * sr) / sr);
			}
			yl = toneZ[0] += toneA * (yl - toneZ[0]);
			yr = toneZ[1] += toneA * (yr - toneZ[1]);
		}
		float lc = clampf(k[CK_LOWCUT], 0.f, 1.f);
		if (lc > 0.001f) {
			if (lc != lcFor) {
				lcFor = lc;
				lcA = 1.f - std::exp(-6.2831853f * convLowCutHz(lc) / sr);
				lcG = std::pow(std::max(convLowCutHz(lc), 100.f) / 100.f, 0.45f);
			}
			lcZ[0] += lcA * (yl - lcZ[0]);
			lcZ[1] += lcA * (yr - lcZ[1]);
			// (FIX2, re-analysis: LOW CUT at its end -10.8 dB on a chord, -12.5 on
			// drums) what it takes given back, as the WASH of the send does.
			yl = (yl - lcZ[0]) * lcG;
			yr = (yr - lcZ[1]) * lcG;
		}
		if (!std::isfinite(yl) || !std::isfinite(yr)) {
			reset();
			yl = yr = 0.f;
		}
		ol = yl;
		orr = yr;
	}

	/// UI thread, each frame: the response the settings ask for, built on a
	/// thread of its own once they settle; the one left deleted.
	void serviceUi() {
		if (IrSpectra* r = conv.retired.exchange(nullptr, std::memory_order_acq_rel))
			delete r;
		if (th.joinable() && !busy.load(std::memory_order_acquire)) {
			th.join();
			hand(result);
			result = nullptr;
		}
		if (!made)
			return;
		IrSpec want = wanted();
		if (want != seen) {
			seen = want;
			stable = 0;
			return;
		}
		if (++stable < 2 || busy.load(std::memory_order_acquire) || th.joinable() || want == asked)
			return;
		asked = want;
		busy.store(true, std::memory_order_release);
		th = std::thread([this, want]() {
			try {
				IrOut o;
				irGenerate(want, o);
				result = makeSpectra(o.l.data(), o.r.data(), o.length(), o.name.c_str());
			}
			catch (const std::exception&) {  // (corr 2212) no memory left: the response of before stays
				result = nullptr;
			}
			busy.store(false, std::memory_order_release);
		});
	}
	/// Tests, tools: the response wanted now, built here and handed over.
	void buildNow() {
		if (th.joinable())
			th.join();
		hand(result);
		result = nullptr;
		if (IrSpectra* r = conv.retired.exchange(nullptr, std::memory_order_acq_rel))
			delete r;
		IrSpec want = wanted();
		IrOut o;
		irGenerate(want, o);
		hand(makeSpectra(o.l.data(), o.r.data(), o.length(), o.name.c_str()));
		asked = seen = want;
		stable = 0;
	}

	/// The settings that make the response, as they play (the audio thread;
	/// process() does it too): also while the reverb sleeps.
	void publish(const float* k) {
		int sp = static_cast<int>(std::lround(clampf(std::isfinite(k[CK_SPACE]) ? k[CK_SPACE] : 0.f, 0.f, kSpaces - 1.f)));
		int sz = irQuant(k[CK_SIZE]), dm = irQuant(k[CK_DAMP]);
		int vr = static_cast<int>(std::lround(clampf(std::isfinite(k[CK_VARIANT]) ? k[CK_VARIANT] : 0.f, 0.f, kVariants - 1.f)));
		if (sp != cSpace)
			wSpace.store(cSpace = sp, std::memory_order_relaxed);
		if (sz != cSize)
			wSize.store(cSize = sz, std::memory_order_relaxed);
		if (dm != cDamp)
			wDamp.store(cDamp = dm, std::memory_order_relaxed);
		if (vr != cVar)
			wVar.store(cVar = vr, std::memory_order_relaxed);
	}

  private:
	static float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
	void hand(IrSpectra* res) {
		if (!res)
			return;
		shownName = res->name;
		delete conv.incoming.exchange(res, std::memory_order_acq_rel);  // one never taken: replaced
	}
};

}  // namespace sons3
