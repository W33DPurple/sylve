#pragma once
#include "StepOffset.hpp"
// (2026-11-13, ultime, socle) The main settings of the insert (core/Insert.hpp:
// the five of encoders 4-8 of INSERT, for each effect) as MOD targets and step
// locks: one table for every machine, added after the machine's own.
//
//   keys      "INS_<effect>_<n>": the effect by its saved key (kInsertSpecs),
//             n = its setting 1..8 ("INS_FILTER_1" = FILTER's CUTOFF,
//             "INS_RE201_3" = RE-201's INTENSITY). A machine with several
//             inserts puts the element before ("3INS_FILTER_1"). Saved by key:
//             never by number, a later version can reorder freely.
//   names     "FIL.CUTOFF": three letters of the effect, the setting (11 at most).
//   refs      refBase + place, place = effect * kInsertMain + m (m = the main
//             slot 0..4): the machine reserves kInsertModCount refs after its
//             own for each insert.
//
// What a machine does (the wiring, a next wave; README and RAPPORT_ULTIME.md):
//   1. at construction, after its table: insertModAdd(table, "", "", kInsRefBase,
//      TAB_FX, <the flat page of its INSERT>) (one call an insert);
//   2. each sample, before ModIn::apply: values[kInsRefBase + p] =
//      insertModValue(ins.s, p) for the places of the effect chosen
//      (insertModPlaces);
//   3. after apply (and after its step locks wrote their values there):
//      insertModPlay(ins, values, kInsRefBase), then ins.pre() / ins.post() as
//      before.
// Nothing routed, nothing locked: the insert gets nothing (Insert::play is never
// called): the sound of before, sample for sample (tests/test_ultime_socle_ins.cpp).
#include "Insert.hpp"
#include "ModIn.hpp"

#include <cstdio>
#include <cstring>

namespace core {

/// Places of one insert's table (some empty: an effect with fewer than five).
constexpr int kInsertModCount = IFX_COUNT * kInsertMain;

/// Place `n` -> effect `fx` and its setting `k`; false for an empty place.
inline bool insertModAt(int n, int& fx, int& k) {
	fx = -1;
	k = -1;
	if (n < 0 || n >= kInsertModCount)
		return false;
	int f = n / kInsertMain, m = n % kInsertMain;
	const InsertSpec& s = kInsertSpecs[f];
	if (f == IFX_NONE || s.main[m] < 0 || s.main[m] >= s.count)
		return false;
	fx = f;
	k = s.main[m];
	return true;
}
/// The place of setting `k` of effect `fx`, -1 when it is not one of its five.
inline int insertModPlace(int fx, int k) {
	if (fx <= IFX_NONE || fx >= IFX_COUNT)
		return -1;
	for (int m = 0; m < kInsertMain; m++)
		if (kInsertSpecs[fx].main[m] == k && k >= 0)
			return fx * kInsertMain + m;
	return -1;
}
/// "INS_FILTER_1", or "3INS_FILTER_1" with `keyPrefix` "3".
inline void insertModKey(int fx, int k, const char* keyPrefix, char* out, size_t size) {
	std::snprintf(out, size, "%sINS_%s_%d", keyPrefix ? keyPrefix : "", insertSpec(fx).key, k + 1);
}
/// "FIL.CUTOFF" (11 characters at most).
inline void insertModName(int fx, int k, char* out, size_t size) {
	const InsertSpec& s = insertSpec(fx);
	char fxs[4] = {};
	int n = 0;
	for (const char* c = s.name; *c && n < 3; c++)
		if (*c != ' ' && *c != '-')
			fxs[n++] = *c;
	std::snprintf(out, size, "%s.%.7s", fxs, k >= 0 && k < s.count ? s.p[k].name : "");
}
/// The range a target of the table takes: a switch 0..steps-1 (stepped), else 0..1.
inline void insertModRange(int fx, int k, float& lo, float& hi, bool& stepped) {
	const int steps = insertNormSteps(fx, k);  // (lot2012 onde) FILTER+'s MODEL: the scale of before
	lo = 0.f;
	hi = steps > 0 ? steps - 1.f : 1.f;
	stepped = steps > 0;
}
/// (lot2012 restes) The same for the insert `s` (its locks, its lanes): FILTER+'s
/// MODEL on its 19 models unless `s` was saved before (InsertState::modelOld).
/// The MOD tables keep the one above (shared by every insert of a machine).
inline void insertModRange(const InsertState& s, int fx, int k, float& lo, float& hi, bool& stepped) {
	const int steps = insertNormSteps(s, fx, k);
	lo = 0.f;
	hi = steps > 0 ? steps - 1.f : 1.f;
	stepped = steps > 0;
}
/// (corrmod) Place `n` of insert `s` as a target of the rack's macros, the XL: its
/// value in the target's scale (false: its effect is not the one chosen), and set.
// m = -1 for mix, otherwise a main encoder of the current effect.
inline float insertStep(const InsertState& s, int m, float v, bool write = false) {
	if (m < 0) return write ? stepStore(s.mix, v) : stepPlay(s.mix, v);
	const auto& sp = insertSpec(s.fx);
	const int k = m < kInsertMain ? sp.main[m] : -1;
	if (k < 0 || k >= sp.count || insertNormSteps(s, s.fx, k) > 0)
		return hasOffset(v) ? 0.f : stepUnit(v);
	const float base = s.p[s.fx][k];
	return write ? stepStore(base, v) : stepPlay(base, v);
}
inline bool insertRefGet(const InsertState& s, int n, float& v) {
	int fx, k;
	if (!insertModAt(n, fx, k) || fx != s.fx)
		return false;
	v = s.p[fx][k];
	return true;
}
inline void insertRefSet(InsertState& s, int n, float v) {
	int fx, k;
	if (insertModAt(n, fx, k) && fx == s.fx)
		s.p[fx][k] = InsertState::clampSetting(v, insertSpec(fx).p[k].steps);
}
/// Adds the main settings of every effect of one insert to `table`, after the
/// machine's own (ModTable::add: tab `tab`, flat page `page`). `keyPrefix`
/// before the key, `element` the element's prefix ("" = the whole machine).
/// The count added (fewer when the table is full).
inline int insertModAdd(ModTable& table, const char* keyPrefix, const char* element, int refBase, int tab, int page) {
	int added = 0;
	for (int n = 0; n < kInsertModCount; n++) {
		int fx, k;
		if (!insertModAt(n, fx, k))
			continue;
		char key[24], name[12];
		insertModKey(fx, k, keyPrefix, key, sizeof(key));
		insertModName(fx, k, name, sizeof(name));
		float lo, hi;
		bool stepped;
		insertModRange(fx, k, lo, hi, stepped);
		ModTarget m;
		m.set(key, element, name, refBase + n, lo, hi, stepped);
		if (fx == IFX_FPLUS && k == 2)  // (lot2012 restes) HP 12, BP 12 chosen: MOD moves from there
			m.wideMax = housefx::kModelsPlus - 1.f;
		if (fx == IFX_MICROLP && k == 0)  // (lot 2512) the six ways after WARP, the same
			m.wideMax = ins25::MC_COUNT - 1.f;
		if (table.add(m, tab, page))
			added++;
	}
	return added;
}
/// (2026-11-14, r2, D-N7) The target `key` ("INS_FILTER_1", "3INS_VIBE_2") is a
/// setting of an insert whose effect is not the one chosen in `s`: it does
/// nothing now. `prefix` gets the element before "INS_" ("" or "3"). False for
/// a key that is no insert's.
inline bool insertTargetOf(const char* key, char* prefix, size_t prefixSize) {
	const char* at = key ? std::strstr(key, "INS_") : nullptr;
	if (!at || !prefixSize)
		return false;
	size_t n = static_cast<size_t>(at - key);
	if (n >= prefixSize)
		return false;
	std::memcpy(prefix, key, n);
	prefix[n] = 0;
	return true;
}
inline bool insertTargetIdle(const char* key, const InsertState& s) {
	const char* at = key ? std::strstr(key, "INS_") : nullptr;
	if (!at)
		return false;
	at += 4;
	const char* end = std::strrchr(at, '_');
	if (!end)
		return false;
	if (!s.on())
		return true;
	const char* chosen = insertSpec(s.fx).key;
	size_t len = static_cast<size_t>(end - at);
	return std::strlen(chosen) != len || std::strncmp(chosen, at, len) != 0;
}
/// The places of the effect chosen (up to kInsertMain), into `out`; the count.
inline int insertModPlaces(const InsertState& s, int* out) {
	int c = 0;
	for (int m = 0; m < kInsertMain; m++) {
		int n = s.fx * kInsertMain + m;
		int fx, k;
		if (insertModAt(n, fx, k))
			out[c++] = n;
	}
	return c;
}
/// The value at place `n` as the insert holds it (what goes into the machine's
/// values before its MOD and its locks).
inline float insertModValue(const InsertState& s, int n) {
	int fx, k;
	return insertModAt(n, fx, k) ? s.p[fx][k] : 0.f;
}
/// After the MOD and the locks: what they made of the effect chosen goes to the
/// insert for this sample (Insert::play), only where it differs from what the
/// insert holds. Audio thread, nothing allocated.
inline void insertModPlay(Insert& ins, const float* values, int refBase) {
	int places[kInsertMain];
	int c = insertModPlaces(ins.s, places);
	for (int i = 0; i < c; i++) {
		int fx, k;
		if (!insertModAt(places[i], fx, k))
			continue;  // (ultime v2_c) never (the places are valid); says so to -Warray-bounds
		float v = values[refBase + places[i]];
		if (v != ins.s.p[fx][k])
			ins.play(fx, k, v);
	}
}

}  // namespace core
