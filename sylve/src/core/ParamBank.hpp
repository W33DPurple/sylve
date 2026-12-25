#pragma once
// The bank of the replicas (2026-11-04): User saves the params of the machine,
// Browse > PERSO loads them back, for every replica that makes a sound (the
// unified charter, § 4, which the ultimate machines had alone). The machine
// says only its folder (Instrument::userFolder()) and, when it has some,
// which params are not part of its sound (Instrument::userSaves()) and how
// its Undo keeps the panel a load replaces (userLoading() / userLoaded()):
// Instrument's default user*() hooks do the rest with this.
// Pure C++17, no Rack dependency (tests/test_param_bank.cpp).
//
// THE FILE (Instrument::userEncode / userDecode, the JSON around this):
//   {"machine": "<folder>", "version": 1, "params": {"<param id>": value, ...},
//    "extra": {"0": value, ...}}
// ("extra" only for a machine with values of its own beyond its params,
// Instrument::userExtras(): MonoPoly's chord memory, the DX7's voice name.)
// The params are keyed by their id, as a Rack patch keys them: a param
// appended to the machine later is missing from an older file and keeps its
// value; an id the machine does not have (or does not save) is ignored.
//
// THREADS (core/UserBank.hpp says when each runs):
//   UI thread     size() once (Instrument::onAdd, before the first process),
//                 encode() from the snapshot, decodeBegin() / decodeOne() into
//                 the incoming buffer.
//   audio thread  capture() into the snapshot, apply() from the incoming
//                 buffer. Both copy into buffers sized by size(): nothing is
//                 allocated, nothing locked.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace core {

struct ParamBank {
	static constexpr int kVersion = 1;
	static constexpr int kMaxExtra = 64;  // values of a machine beyond its params

	// --- UI thread, once ------------------------------------------------------------
	/// `n` params, `saves(id)` = that param is part of the sound; and `extras`
	/// values of the machine's own that are not params (its chord memory, the
	/// name of its voice...), 0..kMaxExtra.
	template <typename Saves>
	void size(int n, int extras, Saves saves) {
		n = n < 0 ? 0 : n;
		extras = extras < 0 ? 0 : (extras > kMaxExtra ? kMaxExtra : extras);
		size_t all = static_cast<size_t>(n + extras);
		params_ = n;
		snap_.assign(all, 0.f);
		in_.assign(all, 0.f);
		has_.assign(all, 0);
		before_.assign(all, 0.f);  // (2026-11-04) the extras too: the Undo of a load gives them back
		beforeHas_.assign(all, 0);
		saved_.assign(all, 1);
		for (int i = 0; i < n; i++)
			saved_[static_cast<size_t>(i)] = saves(i) ? 1 : 0;
		captured_ = false;
	}
	int count() const { return params_; }
	int extras() const { return static_cast<int>(saved_.size()) - params_; }
	bool saves(int id) const { return id >= 0 && id < params_ && saved_[static_cast<size_t>(id)]; }

	// --- audio thread -----------------------------------------------------------------
	/// User pressed: `get(id)` = the value of param `id` now, for every param
	/// saved; `extra(i)` = extra value `i`. False: not sized yet (nothing to save).
	template <typename Get, typename Extra>
	bool capture(Get get, Extra extra) {
		if (saved_.empty())
			return false;
		for (int i = 0; i < params_; i++)
			if (saved_[static_cast<size_t>(i)])
				snap_[static_cast<size_t>(i)] = get(i);
		for (int i = 0; i < extras(); i++)
			snap_[static_cast<size_t>(params_ + i)] = extra(i);
		captured_ = true;
		return true;
	}
	/// A sound decoded: `set(id, value)` for every param the file had, then
	/// `setExtra(i, value)` for every extra value it had. How many params.
	template <typename Set, typename SetExtra>
	int apply(Set set, SetExtra setExtra) const {
		int n = 0;
		for (int i = 0; i < params_; i++)
			if (has_[static_cast<size_t>(i)]) {
				set(i, in_[static_cast<size_t>(i)]);
				n++;
			}
		for (int i = 0; i < extras(); i++)
			if (has_[static_cast<size_t>(params_ + i)])
				setExtra(i, in_[static_cast<size_t>(params_ + i)]);
		return n;
	}

	/// The Undo of a machine with none of its own for a whole panel
	/// (Instrument, 2026-11-04): before apply(), `get(id)` = the value now of
	/// every param the incoming sound has.
	template <typename Get>
	void keepBefore(Get get) {
		keepBefore(get, [](int) { return 0.f; }, false);
	}
	/// (2026-11-04) The same with the extra values the sound has (`getExtra(i)`
	/// = extra `i` now): MonoPoly's chord memory, the DX7's voice name come
	/// back with the params at Undo.
	template <typename Get, typename GetExtra>
	void keepBefore(Get get, GetExtra getExtra, bool withExtras = true) {
		for (int i = 0; i < params_; i++) {
			beforeHas_[static_cast<size_t>(i)] = has_[static_cast<size_t>(i)];
			if (has_[static_cast<size_t>(i)])
				before_[static_cast<size_t>(i)] = get(i);
		}
		for (int i = 0; i < extras(); i++) {
			size_t at = static_cast<size_t>(params_ + i);
			beforeHas_[at] = withExtras ? has_[at] : 0;
			if (beforeHas_[at])
				before_[at] = getExtra(i);
		}
	}
	/// Undo (and again, Redo): the params kept and the params now change
	/// places, `set(id, value)` for each. How many.
	template <typename Get, typename Set>
	int swapBefore(Get get, Set set) {
		return swapBefore(get, set, [](int) { return 0.f; }, [](int, float) {});
	}
	/// (2026-11-04) The same with the extra values kept (keepBefore with getExtra).
	template <typename Get, typename Set, typename GetExtra, typename SetExtra>
	int swapBefore(Get get, Set set, GetExtra getExtra, SetExtra setExtra) {
		int n = 0;
		for (int i = 0; i < params_; i++)
			if (beforeHas_[static_cast<size_t>(i)]) {
				float now = get(i);
				set(i, before_[static_cast<size_t>(i)]);
				before_[static_cast<size_t>(i)] = now;
				n++;
			}
		for (int i = 0; i < extras(); i++) {
			size_t at = static_cast<size_t>(params_ + i);
			if (beforeHas_[at]) {
				float now = getExtra(i);
				setExtra(i, before_[at]);
				before_[at] = now;
			}
		}
		return n;
	}

	// --- UI thread --------------------------------------------------------------------
	/// The snapshot: `put(key, value, extra)` for every param saved (by id,
	/// extra false), then for every extra value (by its number, extra true).
	/// False: no snapshot taken.
	template <typename Put>
	bool encode(Put put) const {
		if (!captured_)
			return false;
		char key[16];
		for (int i = 0; i < static_cast<int>(saved_.size()); i++)
			if (saved_[static_cast<size_t>(i)]) {
				bool extra = i >= params_;
				keyOf(extra ? i - params_ : i, key, sizeof(key));
				put(static_cast<const char*>(key), snap_[static_cast<size_t>(i)], extra);
			}
		return true;
	}
	/// The file is one of this machine's: its "machine" is `folder`.
	static bool accepts(const char* machine, const char* folder) {
		return machine && folder && std::strcmp(machine, folder) == 0;
	}
	/// A new sound into the incoming buffer: nothing in it yet.
	void decodeBegin() {
		for (uint8_t& h : has_)
			h = 0;
	}
	/// Param `key` of the file (extra value `key` with `extra`) = `value`.
	/// False: one this machine does not save (or not a number): ignored, the
	/// rest loads.
	bool decodeOne(const char* key, double value, bool extra = false) {
		int id = idOf(key);
		if (extra ? id < 0 || id >= extras() : !saves(id))
			return false;
		if (!std::isfinite(value))
			return false;
		size_t at = static_cast<size_t>(extra ? params_ + id : id);
		in_[at] = static_cast<float>(value);
		has_[at] = 1;
		return true;
	}
	/// How many params (not extras) the incoming buffer holds.
	int decoded() const {
		int n = 0;
		for (int i = 0; i < params_; i++)
			n += has_[static_cast<size_t>(i)];
		return n;
	}

	/// "12": the key of param 12.
	static void keyOf(int id, char* out, size_t size) { std::snprintf(out, size, "%d", id); }
	/// The id a key names, -1 = none (empty, a sign, a letter, too long).
	static int idOf(const char* key) {
		if (!key || !*key)
			return -1;
		int id = 0;
		for (const char* p = key; *p; p++) {
			if (*p < '0' || *p > '9' || id > 100000)
				return -1;
			id = id * 10 + (*p - '0');
		}
		return id;
	}

private:
	int params_ = 0;
	std::vector<float> snap_, in_;          // params, then the extras
	std::vector<uint8_t> has_, saved_;
	std::vector<float> before_;             // the params a load replaced (keepBefore)
	std::vector<uint8_t> beforeHas_;

	bool captured_ = false;
};

}  // namespace core
