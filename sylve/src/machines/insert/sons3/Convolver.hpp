#pragma once
// (2026-11-17, lot SONS3, agent effets) A partitioned convolution of no
// latency: a mono sound into an impulse response of two sides (L, R).
//
//   head     the first 128 samples of the response as a plain FIR: the sound
//            of the response starts on the very sample it comes in;
//   level A  blocks of 64 (FFT of 128), the response from 128 to 1024;
//   level B  blocks of 512 (FFT of 1024), from 1024 to 8192;
//   level C  blocks of 4096 (FFT of 8192), from 8192 to the end (up to the
//            capacity given at construction: 2^19 samples, 10.9 s at 48 kHz,
//            for Push Core's send).
// Each level starts at twice its block (Gardner's rule), so its work for a
// block can be SPREAD over the next block's samples (its FFT stage by stage,
// its products partition by partition, its inverse FFT stage by stage): the
// cost of a sample stays near the average, no sample pays a whole 8192-point
// transform. The two sides share one transform: the response's spectra are
// stored as HL + i HR, so one complex product and one inverse transform give
// L (the real part) and R (the imaginary part).
//
// A new response (made elsewhere: makeSpectra(), never on the audio thread)
// comes in through `incoming`; at the next boundary of level C (where every
// level is at a boundary) each level computes its next block with both
// responses and crossfades them over that block, the head over 64 samples:
// no click, no gap, the input's history (the spectra kept, `fdl`) is the same
// for both. The response left goes back through `retired` (the UI thread
// deletes it). reset() is O(1) for the history: the partitions are counted
// from the reset, nothing of 8 MB is cleared on the audio thread.
// Nothing allocates after the constructor. Pure C++17.
#include "Fft.hpp"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace sons3 {

constexpr int kHead = 128;
constexpr int kHeadFade = 64;
constexpr int kLevels = 3;
constexpr int kLevelB[kLevels] = {64, 512, 4096};
constexpr int kLevelOff[kLevels] = {128, 1024, 8192};

/// Partitions of level `lv` for a response of `len` samples.
inline int levelParts(int lv, int len) {
	int off = kLevelOff[lv], b = kLevelB[lv];
	int end = lv + 1 < kLevels ? kLevelOff[lv + 1] : len;
	int top = std::min(end, len);
	return top <= off ? 0 : (top - off + b - 1) / b;
}

/// A response ready for the convolver: its head and the spectra of its
/// partitions, level by level.
struct IrSpectra {
	int length = 0;
	float head[2][kHead] = {};
	int parts[kLevels] = {};
	std::vector<Cpx> g[kLevels];
	char name[48] = {};
};

/// Allocates and transforms: never on the audio thread.
inline IrSpectra* makeSpectra(const float* l, const float* r, int len, const char* name = "") {
	IrSpectra* s = new IrSpectra;
	s->length = len < 0 ? 0 : len;
	for (int k = 0; k < kHead; k++) {
		s->head[0][k] = k < len ? l[k] : 0.f;
		s->head[1][k] = k < len ? r[k] : 0.f;
	}
	for (int lv = 0; lv < kLevels; lv++) {
		int b = kLevelB[lv], n = 2 * b, p = levelParts(lv, len);
		s->parts[lv] = p;
		s->g[lv].assign(static_cast<size_t>(p) * n, Cpx());
		if (!p)
			continue;
		Fft f;
		f.init(n);
		for (int q = 0; q < p; q++) {
			Cpx* d = &s->g[lv][static_cast<size_t>(q) * n];
			for (int i = 0; i < b; i++) {
				int at = kLevelOff[lv] + q * b + i;
				if (at < len) {
					d[i].re = l[at];
					d[i].im = r[at];
				}
			}
			f.forward(d);
		}
	}
	std::snprintf(s->name, sizeof(s->name), "%s", name ? name : "");
	return s;
}

struct Convolver {
	struct Level {
		int b = 0, n = 0, maxParts = 0, stages = 0;
		Fft fft;
		std::vector<float> frame;  // n: the previous block, then the current one
		std::vector<Cpx> fdl;      // maxParts spectra of n: the input's history
		std::vector<Cpx> acc, accOld;
		std::vector<float> out[2][2];  // [buffer][side], b each
		int play = 0, fill = 0, newest = 0, valid = 0;
		// The block being computed.
		bool dual = false, dualNext = false;
		int phase = 4, idx = 0, pNew = 0, pOld = 0;
		int64_t done = 0, total = 0;
		const IrSpectra* irNew = nullptr;
		const IrSpectra* irOld = nullptr;
	};
	Level lv[kLevels];
	float hist[2 * kHead] = {};
	int histPos = 0;
	int headFade = kHeadFade;  // >= kHeadFade: no crossfade
	int capacity = 0;          // the longest response, in samples

	IrSpectra* cur = nullptr;   // the audio thread's
	IrSpectra* prev = nullptr;  // the one left, while the levels crossfade
	IrSpectra* retirePending = nullptr;
	std::atomic<IrSpectra*> incoming{nullptr};
	std::atomic<IrSpectra*> retired{nullptr};

	/// `cap` samples at most (rounded to whole blocks of level C). Allocates.
	explicit Convolver(int cap) {
		capacity = std::max(cap, kLevelOff[kLevels - 1]);
		for (int i = 0; i < kLevels; i++) {
			Level& L = lv[i];
			L.b = kLevelB[i];
			L.n = 2 * L.b;
			L.maxParts = std::max(1, levelParts(i, capacity));
			L.fft.init(L.n);
			L.stages = L.fft.stages();
			L.frame.assign(static_cast<size_t>(L.n), 0.f);
			L.fdl.assign(static_cast<size_t>(L.maxParts) * L.n, Cpx());
			L.acc.assign(static_cast<size_t>(L.n), Cpx());
			L.accOld.assign(static_cast<size_t>(L.n), Cpx());
			for (auto& buf : L.out)
				for (auto& side : buf)
					side.assign(static_cast<size_t>(L.b), 0.f);
		}
	}
	~Convolver() {
		delete cur;
		delete prev;
		delete retirePending;
		delete incoming.load();
		delete retired.load();
	}
	Convolver(const Convolver&) = delete;
	Convolver& operator=(const Convolver&) = delete;

	/// Not on the audio thread: the first response, at once (before any sound).
	void setFirst(IrSpectra* s) {
		delete cur;
		cur = s;
	}
	int length() const { return cur ? cur->length : 0; }

	/// Silence and the start (the history forgotten by count, not cleared).
	void reset() {
		for (Level& L : lv) {
			std::fill(L.frame.begin(), L.frame.end(), 0.f);
			for (auto& buf : L.out)
				for (auto& side : buf)
					std::fill(side.begin(), side.end(), 0.f);
			L.fill = 0;
			L.valid = 0;
			L.phase = 4;
			L.dual = L.dualNext = false;
			L.irNew = L.irOld = nullptr;
		}
		std::fill(hist, hist + 2 * kHead, 0.f);
		histPos = 0;
		headFade = kHeadFade;
		if (prev)
			retire();
		// Silent: a response waiting is taken at once (nothing to crossfade).
		if (!prev && !retirePending) {
			if (IrSpectra* in = incoming.exchange(nullptr, std::memory_order_acq_rel)) {
				prev = cur;
				cur = in;
				retire();
			}
		}
	}

	/// One sample in, its two sides out (the response's own level).
	void process(float x, float& yl, float& yr) {
		// The head: the first 128 samples of the response, on this very sample.
		histPos = histPos > 0 ? histPos - 1 : kHead - 1;
		hist[histPos] = hist[histPos + kHead] = x;
		const float* w = hist + histPos;
		float al = 0.f, ar = 0.f;
		if (cur) {
			const float* hl = cur->head[0];
			const float* hr = cur->head[1];
			for (int k = 0; k < kHead; k++) {
				al += hl[k] * w[k];
				ar += hr[k] * w[k];
			}
		}
		if (headFade < kHeadFade && prev) {
			float bl = 0.f, br = 0.f;
			const float* hl = prev->head[0];
			const float* hr = prev->head[1];
			for (int k = 0; k < kHead; k++) {
				bl += hl[k] * w[k];
				br += hr[k] * w[k];
			}
			float g = (headFade + 0.5f) / kHeadFade;
			al = bl + g * (al - bl);
			ar = br + g * (ar - br);
			headFade++;
		}
		// The levels: the sample in, their block out, their work advanced.
		bool boundary[kLevels];
		for (int i = 0; i < kLevels; i++) {
			Level& L = lv[i];
			L.frame[static_cast<size_t>(L.b + L.fill)] = x;
			al += L.out[L.play][0][static_cast<size_t>(L.fill)];
			ar += L.out[L.play][1][static_cast<size_t>(L.fill)];
			int s = L.fill++;
			if (L.phase < 4) {
				int64_t target = L.total * (s + 1) / L.b;
				while (L.phase < 4 && L.done < target)
					step(L);
			}
			boundary[i] = L.fill >= L.b;
		}
		// Level C's boundary: every level is at one. The response left goes,
		// a new one comes (each level's next block crossfades them).
		if (boundary[kLevels - 1]) {
			if (prev)
				retire();
			if (retirePending && !retired.load(std::memory_order_acquire)) {
				retired.store(retirePending, std::memory_order_release);
				retirePending = nullptr;
			}
			if (!prev && !retirePending) {
				IrSpectra* in = incoming.exchange(nullptr, std::memory_order_acq_rel);
				if (in) {
					prev = cur;
					cur = in;
					for (Level& L : lv)
						L.dualNext = prev != nullptr;
					headFade = prev ? 0 : kHeadFade;
				}
			}
		}
		for (int i = 0; i < kLevels; i++)
			if (boundary[i])
				startBlock(lv[i]);
		yl = al;
		yr = ar;
	}

  private:
	void retire() {
		if (!prev)
			return;
		IrSpectra* expect = nullptr;
		if (!retired.compare_exchange_strong(expect, prev, std::memory_order_acq_rel)) {
			if (!retirePending)
				retirePending = prev;
			else {
				// Both places taken (the UI thread has not run for a while):
				// keep the oldest waiting, this one is kept as the new pending.
				// Never deleted here (no free on the audio thread).
				return;
			}
		}
		prev = nullptr;
		headFade = kHeadFade;
	}
	/// The block that ends: its computed buffer plays, the next one starts.
	void startBlock(Level& L) {
		while (L.phase < 4)
			step(L);  // (never more than the last slice: the spread ends at the boundary)
		L.play ^= 1;
		L.fill = 0;
		L.dual = L.dualNext && prev != nullptr;
		L.dualNext = false;
		L.irNew = cur;
		L.irOld = L.dual ? prev : nullptr;
		int lvIndex = static_cast<int>(&L - lv);
		int pn = L.irNew ? L.irNew->parts[lvIndex] : 0;
		int po = L.irOld ? L.irOld->parts[lvIndex] : 0;
		bool need = pn > 0 || po > 0;
		if (need) {
			L.newest = (L.newest + 1) % L.maxParts;
			Cpx* d = &L.fdl[static_cast<size_t>(L.newest) * L.n];
			for (int i = 0; i < L.n; i++) {
				d[i].re = L.frame[static_cast<size_t>(i)];
				d[i].im = 0.f;
			}
			L.valid = std::min(L.valid + 1, L.maxParts);
		}
		else
			L.valid = 0;  // a gap in the history: the partitions count again from here
		std::memmove(L.frame.data(), L.frame.data() + L.b, sizeof(float) * static_cast<size_t>(L.b));
		L.pNew = std::min(pn, L.valid);
		L.pOld = std::min(po, L.valid);
		int k = L.dual ? 2 : 1;
		if (need) {
			L.phase = 0;
			L.total = static_cast<int64_t>(L.stages) * (L.n / 2) + static_cast<int64_t>(std::max(L.pNew, L.pOld)) * L.n * k +
			          static_cast<int64_t>(L.stages) * (L.n / 2) * k + L.b;
		}
		else {
			L.phase = 3;
			L.total = L.b;
		}
		L.idx = 0;
		L.done = 0;
	}
	/// One step of the block's work.
	void step(Level& L) {
		switch (L.phase) {
			case 0: {  // the forward transform of the input's block, stage by stage
				L.fft.stage(&L.fdl[static_cast<size_t>(L.newest) * L.n], L.idx, false);
				L.done += L.n / 2;
				if (++L.idx >= L.stages) {
					L.phase = 1;
					L.idx = 0;
					std::fill(L.acc.begin(), L.acc.end(), Cpx());
					if (L.dual)
						std::fill(L.accOld.begin(), L.accOld.end(), Cpx());
				}
				return;
			}
			case 1: {  // the products, partition by partition
				int pmax = std::max(L.pNew, L.pOld);
				if (L.idx < pmax) {
					int k = L.idx;
					int slot = (L.newest - k + L.maxParts) % L.maxParts;
					const float* xs = reinterpret_cast<const float*>(&L.fdl[static_cast<size_t>(slot) * L.n]);
					int lvIndex = static_cast<int>(&L - lv);
					if (k < L.pNew)
						mac(reinterpret_cast<float*>(L.acc.data()),
						    xs, reinterpret_cast<const float*>(&L.irNew->g[lvIndex][static_cast<size_t>(k) * L.n]), L.n);
					if (L.dual && k < L.pOld)
						mac(reinterpret_cast<float*>(L.accOld.data()),
						    xs, reinterpret_cast<const float*>(&L.irOld->g[lvIndex][static_cast<size_t>(k) * L.n]), L.n);
					L.done += static_cast<int64_t>(L.n) * (L.dual ? 2 : 1);
					L.idx++;
				}
				if (L.idx >= pmax) {
					L.phase = 2;
					L.idx = 0;
				}
				return;
			}
			case 2: {  // the inverse transform, stage by stage
				L.fft.stage(L.acc.data(), L.idx, true);
				if (L.dual)
					L.fft.stage(L.accOld.data(), L.idx, true);
				L.done += static_cast<int64_t>(L.n / 2) * (L.dual ? 2 : 1);
				if (++L.idx >= L.stages) {
					L.phase = 3;
					L.idx = 0;
				}
				return;
			}
			case 3: {  // the valid half: the block that plays next
				int c = L.play ^ 1;
				float* ol = L.out[c][0].data();
				float* orr = L.out[c][1].data();
				if (L.pNew == 0 && L.pOld == 0) {
					std::fill(ol, ol + L.b, 0.f);
					std::fill(orr, orr + L.b, 0.f);
				}
				else {
					const float sc = 1.f / static_cast<float>(L.n);
					const Cpx* z = L.acc.data() + L.b;
					if (!L.dual) {
						for (int i = 0; i < L.b; i++) {
							ol[i] = z[i].re * sc;
							orr[i] = z[i].im * sc;
						}
					}
					else {
						const Cpx* zo = L.accOld.data() + L.b;
						for (int i = 0; i < L.b; i++) {
							float g = (i + 0.5f) / static_cast<float>(L.b);
							ol[i] = (zo[i].re + g * (z[i].re - zo[i].re)) * sc;
							orr[i] = (zo[i].im + g * (z[i].im - zo[i].im)) * sc;
						}
					}
				}
				L.done += L.b;
				L.phase = 4;
				return;
			}
			default: return;
		}
	}
	/// acc += x * g over `n` complex bins (interleaved floats).
	static void mac(float* __restrict acc, const float* __restrict x, const float* __restrict g, int n) {
		for (int i = 0; i < 2 * n; i += 2) {
			float xr = x[i], xi = x[i + 1], gr = g[i], gi = g[i + 1];
			acc[i] += xr * gr - xi * gi;
			acc[i + 1] += xr * gi + xi * gr;
		}
	}
};

}  // namespace sons3
