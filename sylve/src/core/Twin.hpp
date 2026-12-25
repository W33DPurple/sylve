#pragma once
// TWINNED (2026-11-03): a melody machine (CHANT) shows, on its own dark tabs
// FILTRE, AMPLI and FX, the controls of those tabs of the synth it plays, and
// turns them from its page; its steps can lock them. Pure C++17, no Rack
// header (tests/test_chant_twin.cpp).
//
// Nobody drives another module's params from its own thread. The synth (any
// Instrument, core/Instrument.cpp) publishes what its three tabs show (names,
// values as text, positions 0..1) into its TwinLink, a few hundred times a
// second while a machine watches it, and takes the asks of that machine (a
// control to a position 0..1) on its own audio thread, before its
// processAudio(), as a turn of its own knob would be.
//
//   owner   the module that plays it and shows its tabs (one at a time:
//           claim / release, by module id); nobody = nothing published.
//   map     double-buffered, written by the synth, read by the owner.
//   asks    owner -> synth (single producer: the owner).
//
// What the tabs are on each synth (Instrument::twinSubs / twinCell / twinSet):
// an ultimate machine its own FILTRE, AMPLI and FX pages (RACINE, CANOPEE); a
// replica its Device pages that fit (a page named FILTER / VCF / ..., AMP /
// VCA / ENV / LOUDNESS..., FX / EFFECTS / REVERB / CHORUS...), else its first
// pages, one a tab (twinPagesOf below).
#include "Shared.hpp"
#include "SpscQueue.hpp"
#include "Tabs.hpp"

#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

/// The three tabs a twin shows: FILTRE, AMPLI, FX (index 0..2), up to four
/// sub-pages each, eight controls a page.
constexpr int kTwinTabs = 3;
constexpr int kTwinSubs = 4;
constexpr int kTwinCells = kTwinTabs * kTwinSubs * push::kEncoders;  // 96
constexpr Tab kTwinTab[kTwinTabs] = {TAB_FILTRE, TAB_AMPLI, TAB_FX};
/// The twin index of a tab of the charter (-1 = not a twin tab).
inline int twinOfTab(int tab) {
	for (int t = 0; t < kTwinTabs; t++)
		if (kTwinTab[t] == tab)
			return t;
	return -1;
}
/// Control `enc` of sub-page `sub` of twin tab `t`, as one number 0..95.
inline int twinSlot(int t, int sub, int enc) { return (t * kTwinSubs + sub) * push::kEncoders + enc; }
inline int twinSlotTab(int slot) { return slot / (kTwinSubs * push::kEncoders); }
inline int twinSlotSub(int slot) { return (slot / push::kEncoders) % kTwinSubs; }
inline int twinSlotEnc(int slot) { return slot % push::kEncoders; }

/// One control as the synth shows it.
struct TwinCell {
	bool on = false;      // a control is there
	char name[10] = {};   // "Cutoff" (8 shown)
	char value[10] = {};  // "62%" (8 shown)
	float norm = 0.f;     // its position, 0..1 over its travel
	int16_t positions = 0;  // a switch or a number: how many positions; 0 = continuous
};

/// What the synth publishes: its three tabs.
struct TwinMap {
	uint8_t subs[kTwinTabs] = {};       // sub-pages of each tab (0 = none: the tab stays dark)
	char page[kTwinTabs][kTwinSubs][20] = {};  // "VCF", "FILTRE"; (dekel vue) 12 -> 20: "REVERB/ECHO/DUCK"
	char machine[12] = {};              // "CANOPEE", "JUNO"
	TwinCell cell[kTwinCells];
	uint32_t serial = 0;                // one more at each publish
	int total() const { return subs[0] + subs[1] + subs[2]; }
	const TwinCell& at(int t, int sub, int enc) const { return cell[twinSlot(t, sub, enc)]; }
};

/// An ask of the owner: control `slot` to position `norm` (0..1).
struct TwinAsk {
	int16_t slot = -1;
	float norm = 0.f;
};

struct TwinLink {
	std::atomic<int64_t> owner{-1};
	SpscQueue<TwinAsk, 128> asks;
	TwinMap map[2];
	std::atomic<int> front{0};

	/// The owner: this synth is shown by module `id` from now on. False: another
	/// machine shows it already (the first one keeps it).
	bool claim(int64_t id) {
		int64_t none = -1;
		return owner.load(std::memory_order_acquire) == id || owner.compare_exchange_strong(none, id);
	}
	void release(int64_t id) {
		int64_t me = id;
		if (owner.compare_exchange_strong(me, -1))
			layer.store(-1, std::memory_order_relaxed);  // (ultime) the next owner starts on the sound edited
	}
	/// (ultime) Which element of the synth the owner's tabs turn (CHANT's LINK >
	/// Twin: -1 = the one the synth edits, as before; 0 / 1 = CANOPEE's SON 1 /
	/// SON 2). Written by the owner, read by the synth on its own thread.
	std::atomic<int> layer{-1};
	void setLayer(int64_t id, int n) {
		if (ownedBy(id))
			layer.store(n < 0 ? -1 : n, std::memory_order_relaxed);
	}
	bool ownedBy(int64_t id) const { return id >= 0 && owner.load(std::memory_order_acquire) == id; }
	bool watched() const { return owner.load(std::memory_order_relaxed) >= 0; }
	/// The owner: an ask (dropped when the queue is full or it does not own it).
	bool ask(int64_t id, int slot, float norm) {
		if (!ownedBy(id) || slot < 0 || slot >= kTwinCells)
			return false;
		TwinAsk a;
		a.slot = static_cast<int16_t>(slot);
		a.norm = norm < 0.f ? 0.f : (norm > 1.f ? 1.f : norm);
		return asks.push(a);
	}
	/// The synth: the buffer to fill, then done().
	TwinMap& back() { return map[1 - front.load(std::memory_order_relaxed)]; }
	void done() { front.store(1 - front.load(std::memory_order_relaxed), std::memory_order_release); }
	/// The owner: what the synth shows now (copy it: the other buffer is written).
	const TwinMap& read() const { return map[front.load(std::memory_order_acquire)]; }
};

/// A replica's Device pages (names `names[0..count)`) dealt to the three tabs:
/// `out[t][k]` = the page (1-based, as core::DeviceMap counts) shown on
/// sub-page k of tab t, `subs[t]` how many. A page goes to every tab whose
/// words it holds ("VCF+VCA": FILTRE and AMPLI); a tab no page fits takes the
/// first page no tab has (a replica without a filter page still shows
/// something in FILTRE), in the order FILTRE, AMPLI; FX never (réanalyse 3).
inline void twinPagesOf(const char* const* names, int count, int out[kTwinTabs][kTwinSubs], uint8_t subs[kTwinTabs]) {
	static const char* const kWords[kTwinTabs][8] = {
		{"FILT", "VCF", "HPF", "LPF", "DCW", "WAVES", nullptr, nullptr},
		{"AMP", "VCA", "ENV", "EG", "LOUD", "DCA", "OUTPUT", nullptr},
		{"FX", "EFFECT", "REVERB", "CHORUS", "DELAY", "ECHO", "SPRING", nullptr},
	};
	bool used[64] = {};
	for (int t = 0; t < kTwinTabs; t++) {
		subs[t] = 0;
		for (int k = 0; k < kTwinSubs; k++)
			out[t][k] = 0;
	}
	for (int t = 0; t < kTwinTabs; t++)
		for (int p = 0; p < count && subs[t] < kTwinSubs; p++) {
			char up[24];
			std::snprintf(up, sizeof(up), "%s", names[p] ? names[p] : "");
			for (char* c = up; *c; c++)
				*c = static_cast<char>(std::toupper(static_cast<unsigned char>(*c)));
			bool fits = false;
			for (const char* wd : kWords[t])
				if (wd && std::strstr(up, wd))
					fits = true;
			if (!fits)
				continue;
			out[t][subs[t]++] = p + 1;
			if (p < 64)
				used[p] = true;
		}
	// (réanalyse 3, melodie) FX takes no page of another kind: a synth without
	// effects (the Minimoog) showed its CONTROL page under FX; FX stays dark
	// ("FX: the synth's (none linked)"). FILTRE and AMPLI still take one.
	for (int t = 0; t < kTwinTabs; t++) {
		if (subs[t] > 0 || t == kTwinTabs - 1)
			continue;
		for (int p = 0; p < count && p < 64; p++)
			if (!used[p]) {
				used[p] = true;
				out[t][subs[t]++] = p + 1;
				break;
			}
	}
}

/// A control turned from the owner, on its position: the law of every page
/// (2 % of the travel a detent, a tenth with `fine`); a switch or a number
/// one position a turn event.
inline float twinNudge(float norm, int16_t positions, int delta, bool fine) {
	if (delta == 0)
		return norm;
	float v;
	if (positions > 1) {
		float step = 1.f / static_cast<float>(positions - 1);
		float at = std::floor(norm / step + 0.5f);
		v = (at + (delta > 0 ? 1.f : -1.f)) * step;
	}
	else
		v = norm + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
	return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}

}  // namespace core
