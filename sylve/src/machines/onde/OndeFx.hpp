#pragma once
// ONDE (lot1512 atelier): the effects of the sound, six slots in an order of
// the player's, each holding any effect of the house (core::Insert: every type
// of our engines, about 85). Held by the machine that plays the sound (ATELIER),
// not in Engine::v (the 320 params of CANOPÉE's locks): their settings are an
// FxState of their own, written as a line of text per slot (InsertState::write)
// so that they go with the sound to another machine (core::kInsertTextMax a
// slot).
//
// DICE per family: an effect of the family drawn with its settings (InsertDice:
// near their defaults, the risky ones lower), MIX 30-60 %. The effects that
// do not keep a sound (gates, freezes, larsens, vocoders) are not drawn.
//
// The audio thread: process(l, r) every sample (the slots in their order, an
// empty slot passes). The UI thread: serviceUi() (the Space Echo's tape, the
// house's big buffers are made there). Pure C++17, no Rack header.
#include "../../core/Insert.hpp"
#include "../../core/InsertDice.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

namespace onde {

constexpr int kFxSlots = 6;

/// What is saved and moved with the sound: the effect of each slot, its settings, the order.
struct FxState {
	core::InsertState slot[kFxSlots];
	int8_t order[kFxSlots] = {0, 1, 2, 3, 4, 5};
	FxState() {
		for (auto& s : slot)
			s.pos = core::INS_POST;
	}
	bool any() const {
		for (const auto& s : slot)
			if (s.fx != core::IFX_NONE)
				return true;
		return false;
	}
	/// The order kept a permutation of the six slots (a patch with a bad order: 0..5).
	void sane() {
		bool seen[kFxSlots] = {};
		bool ok = true;
		for (int i = 0; i < kFxSlots; i++) {
			const int o = order[i];
			if (o < 0 || o >= kFxSlots || seen[o])
				ok = false;
			else
				seen[o] = true;
		}
		if (!ok)
			for (int i = 0; i < kFxSlots; i++)
				order[i] = static_cast<int8_t>(i);
	}
	/// Slot `a` moved to place `to` in the order (the others keep theirs).
	void moveTo(int a, int to) {
		if (a < 0 || a >= kFxSlots || to < 0 || to >= kFxSlots)
			return;
		int at = 0;
		for (int i = 0; i < kFxSlots; i++)
			if (order[i] == a)
				at = i;
		while (at < to) {
			std::swap(order[at], order[at + 1]);
			at++;
		}
		while (at > to) {
			std::swap(order[at], order[at - 1]);
			at--;
		}
	}
	/// "2,0,1,3,4,5" (the order), then each slot's line (InsertState::write).
	void writeOrder(char* out, size_t n) const {
		std::snprintf(out, n, "%d,%d,%d,%d,%d,%d", order[0], order[1], order[2], order[3], order[4], order[5]);
	}
	void readOrder(const char* t) {
		int o[kFxSlots] = {0, 1, 2, 3, 4, 5};
		if (t && std::sscanf(t, "%d,%d,%d,%d,%d,%d", &o[0], &o[1], &o[2], &o[3], &o[4], &o[5]) == kFxSlots)
			for (int i = 0; i < kFxSlots; i++)
				order[i] = static_cast<int8_t>(o[i]);
		sane();
	}
};

/// An effect that keeps a sound (DICE may draw it).
inline bool fxKeepsSound(int f) {
	if (f <= core::IFX_NONE || f >= core::IFX_COUNT || f == core::IFX_FPLUS)
		return false;
	const char* k = core::insertSpec(f).key;
	if (!std::strcmp(k, "SCREAMER"))  // (atelier fx) the 808 drive, not a SCREAM
		return true;
	for (const char* bad : {"GATE", "FREEZE", "LARSEN", "VOCOD", "SCREAM", "STUTTER"})
		if (std::strstr(k, bad))
			return false;
	return true;
}

/// DICE: an effect of family `fam` (core::IFAM_*; IFAM_NONE: any family) drawn
/// into slot `k` of `s`, with its settings and a MIX of 30-60 %. `role`:
/// core::insdice::Role (the settings drawn for a bass, a lead, a pad...).
/// Returns the effect (IFX_NONE: the family has none that keeps a sound).
inline int fxDice(FxState& s, int k, int fam, int role, uint32_t seed, bool lean = false) {
	if (k < 0 || k >= kFxSlots)
		return core::IFX_NONE;
	core::insdice::Rng rng(seed ? seed : 1u);
	int pool[core::IFX_COUNT], n = 0;
	for (int f = 1; f < core::IFX_COUNT; f++)
		if (fxKeepsSound(f) && (fam == core::IFAM_NONE || core::kInsertSpecs[f].family == fam) && !(lean && core::insdice::costly(f)))
			pool[n++] = f;
	if (!n)
		return core::IFX_NONE;
	const int f = pool[rng.below(n)];
	core::InsertState& st = s.slot[k];
	st.edit = 0;
	st.fx = static_cast<uint8_t>(f);
	st.pos = core::INS_POST;
	core::insdice::drawSettings(st, f, role, rng);
	st.mix = 0.3f + 0.3f * rng.uniform();
	return f;
}

/// The six slots running (the machine's: about 0.6 MB with their engines).
struct FxChain {
	std::unique_ptr<core::Insert> ins[kFxSlots];
	int8_t order[kFxSlots] = {0, 1, 2, 3, 4, 5};
	FxChain() {
		for (auto& i : ins) {
			i = std::make_unique<core::Insert>();
			i->s.pos = core::INS_POST;
		}
	}
	void setSampleRate(float sr) {
		for (auto& i : ins)
			i->setSampleRate(sr);
	}
	/// The state handed (the audio thread, at a block: the inserts fade to it, no click).
	void take(const FxState& st) {
		for (int k = 0; k < kFxSlots; k++) {
			core::InsertState s = st.slot[k];
			s.pos = core::INS_POST;
			if (ins[k]->s != s)
				ins[k]->s = s;
			order[k] = st.order[k];
		}
	}
	bool sounding() const {
		for (const auto& i : ins)
			if (i->sounding())
				return true;
		return false;
	}
	void process(float& l, float& r) {
		for (int i = 0; i < kFxSlots; i++) {
			const int k = order[i];
			if (k >= 0 && k < kFxSlots)
				ins[k]->post(l, r);
		}
	}
	void serviceUi() {
		for (auto& i : ins)
			i->serviceUi();
	}
};

}  // namespace onde
