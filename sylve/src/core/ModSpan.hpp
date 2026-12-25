#pragma once
// (r1, G1) A switch whose list grew at its end (RACINE's FAMILY 0..18 -> 0..26,
// FORET's VOICE 0..105 -> 0..109): a MOD jack or a route adds
// cv x amount x (max - min) of its target, so the same jack of an old patch
// lands on another sound once the list is longer. After ModIn::apply(), this
// replays the jacks and routes that went to one value with the span of before
// (`oldMax`), clamped as before (0..oldMax while the value set is one of the
// list of before). The new entries stay reachable by hand, by lock, by GEN.
// Added by the lot racine_foret (r1): no change elsewhere in core.
#include "ModIn.hpp"

namespace core {

/// `values[ref]` again from `base` (its value before apply()), for the jacks
/// and routes that went to `ref` at that apply(), each scaled from the
/// table's span to oldMax - min. `source(src, target)` as given to apply().
/// Nothing went there: nothing changes.
template <class Source>
inline void modOldSpan(ModIn& mod, const ModTable& table, float* values, int ref, float base, float oldMax, Source source) {
	if (ref < 0)
		return;
	bool any = false;
	float v = base;
	auto step = [&](int target, float off) {
		const ModTarget& m = table.t[target];
		float span = m.max - m.min;
		float hi = base <= oldMax + 1e-3f ? oldMax : m.max;
		v += span > 0.f ? off * (oldMax - m.min) / span : 0.f;
		v = v < m.min ? m.min : (v > hi ? hi : v);
		any = true;
	};
	for (int s = 0; s < kModIns; s++)
		if (mod.appliedRef[s] == ref && table.valid(mod.a.target[s]))
			step(mod.a.target[s], mod.offset(s, table));
	for (int k = 0; k < kModRoutes; k++)
		if (mod.routeRef[k] == ref && table.valid(mod.a.route[k].target))
			step(mod.a.route[k].target, mod.routeOffset(k, table, source(mod.a.route[k].source, mod.a.route[k].target)));
	if (!any)
		return;
	values[ref] = v;
	for (int s = 0; s < kModIns; s++)
		if (mod.appliedRef[s] == ref)
			mod.modded[s] = v;
	for (int k = 0; k < kModRoutes; k++)
		if (mod.routeRef[k] == ref)
			mod.routeModded[k] = v;
}

/// (corrfiltres) Before any jack is applied: the targets `isIt(ref)` of a table keep the
/// span of their `oldSteps` first positions (ModTarget::max); a value past them, set
/// by hand or by a GEN, is kept (wideMax). The editor's cells keep the whole list.
template <class IsIt>
inline void modGrown(ModTable& t, IsIt isIt, int oldSteps) {
	const float top = static_cast<float>(oldSteps - 1);
	for (int i = 0; i < t.count; i++)
		if (isIt(t.t[i].ref) && t.t[i].max > top) {
			t.t[i].wideMax = t.t[i].max;
			t.t[i].max = top;
		}
}

}  // namespace core
