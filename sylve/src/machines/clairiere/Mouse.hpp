#pragma once
// CLAIRIÈRE — (lot22) the channel strip under the mouse: the MIXER of the application. Each setting of a
// channel as a place 0..1 along its travel, with the laws, the ranges and the words of the Push's own
// pages (Console.hpp). appcore (core/AppBridge.hpp) reads them on the UI thread and asks for a change;
// Push Core makes it on the audio thread. Pure C++17.
#include "Console.hpp"
#include "MouseSets.hpp"

#include <cmath>
#include <cstdio>

namespace clairiere {
namespace mouse {

constexpr Knob kOne = {"", 0.f, 1.f, LAW_LIN, 0.f}, kBoth = {"", -1.f, 1.f, LAW_LIN, 0.f};

/// The setting `set` of a channel, and its range; nullptr = a switch (kill()) or nothing.
inline float* valueAt(Settings& s, core::ScBusSet& sc, int set, const Knob*& k) {
	k = &kOne;
	switch (set) {
		case ST_HIGH: k = &kBoth; return &s.eq[HI];
		case ST_MID: k = &kBoth; return &s.eq[MID];
		case ST_LOW: k = &kBoth; return &s.eq[LO];
		case ST_FILTER: k = &kBoth; return &s.filter;
		case ST_WIDTH: k = &kBoth; return &s.width;
		case ST_DRIVE: return &s.drive;
		case ST_COMP: return &s.comp;
		case ST_DUCK: return &s.duck;
		case ST_GATE: k = &kGateKnobs[0]; return &s.gThresh;
		case ST_RATIO: k = &kCompKnobs[0]; return &s.cRatio;
		case ST_THRESH: k = &kCompKnobs[1]; return &s.cThresh;
		case ST_MAKEUP: k = &kCompKnobs[6]; return &s.cMakeup;
		case ST_UNDER: k = &kDuckKnobs[0]; return &s.dSource;
		case ST_ATTACK: k = &kDuckKnobs[2]; return &s.dAttack;
		case ST_HOLD: k = &kDuckKnobs[3]; return &s.dHold;
		case ST_RELEASE: k = &kDuckKnobs[4]; return &s.dRelease;
		case ST_CURVE: k = &kDuckKnobs[5]; return &s.dCurve;
		case ST_BAND: k = &kDuckKnobs[6]; return &s.dBand;
		case ST_SHAPE: k = &kDuckKnobs[7]; return &s.dShape;
		case ST_KEY: k = &kScBusKnobs[0]; return &sc.key;
		case ST_LENGTH: k = &kScBusKnobs[2]; return &sc.length;
		default: k = nullptr; return nullptr;
	}
}
inline bool* killAt(Settings& s, int set) {
	return set == ST_KILL_HIGH ? &s.kill[HI] : set == ST_KILL_MID ? &s.kill[MID] : set == ST_KILL_LOW ? &s.kill[LO] : nullptr;
}
/// Where it is along its travel, 0..1.
inline float place(const Settings& cs, const core::ScBusSet& csc, int set) {
	Settings& s = const_cast<Settings&>(cs);
	if (const bool* b = killAt(s, set))
		return *b ? 1.f : 0.f;
	const Knob* k;
	const float* v = valueAt(s, const_cast<core::ScBusSet&>(csc), set, k);
	if (!v)
		return 0.f;
	if (k->law == LAW_LOG)
		return clampf(std::log(clampf(*v, k->lo, k->hi) / k->lo) / std::log(k->hi / k->lo), 0.f, 1.f);
	return clampf((*v - k->lo) / (k->hi - k->lo), 0.f, 1.f);
}
/// Put there. `plain`: that setting alone (an Undo); else as a hand does: the middle holds, SHAPE writes
/// its four settings and one of them turned is USER again, COMP leads its detail out of the 2A.
inline void put(Settings& s, core::ScBusSet& sc, int set, float at, bool plain) {
	if (bool* b = killAt(s, set)) {
		*b = at > 0.5f;
		return;
	}
	const Knob* k;
	float* v = valueAt(s, sc, set, k);
	if (!v || !std::isfinite(at))
		return;
	at = clampf(at, 0.f, 1.f);
	const bool glued = s.glue();
	if (k->law == LAW_LOG)
		*v = clampf(k->lo * std::pow(k->hi / k->lo, at), k->lo, k->hi);
	else
		*v = k->lo + at * (k->hi - k->lo);
	if (k->law == LAW_LIST)
		*v = std::round(*v);
	if (plain)
		return;
	if (k == &kBoth && std::fabs(*v) < 0.02f)
		*v = 0.f;
	if (k == &kOne && *v < 0.004f)
		*v = 0.f;
	if (set == ST_SHAPE)
		applyDuckShape(s);
	else if (set == ST_ATTACK || set == ST_HOLD || set == ST_RELEASE)
		s.dShape = DSHAPE_USER;
	else if (s.glue() && (set == ST_COMP || (set == ST_RATIO && !glued)))
		glueMacro(s);
}
/// What it says: the Push's words, a depth in decibels too.
inline void words(const Settings& s, const core::ScBusSet& sc, int set, char* out, size_t size) {
	static Mix m;  // (large: not on the stack; the UI thread alone calls)
	m.ch[0] = s;
	m.bus.sc = sc;
	char name[16];
	auto page = [&](int p) { valueText(m, p, 0, out, size); };
	auto detail = [&](int p, int enc) { detailText(m, p, 0, enc, name, sizeof(name), out, size); };
	switch (set) {
		case ST_HIGH: page(P_EQHI); break;
		case ST_MID: page(P_EQMID); break;
		case ST_LOW: page(P_EQLO); break;
		case ST_FILTER: page(P_FILTER); break;
		case ST_WIDTH: page(P_WIDTH); break;
		case ST_DRIVE: page(P_DRIVE); break;
		case ST_COMP: page(P_COMP); break;
		case ST_DUCK:
			if (s.duck > 0.f)
				std::snprintf(out, size, "%.1fdB", static_cast<double>(core::duckDb(s.duck)));
			else
				std::snprintf(out, size, "off");
			break;
		case ST_GATE: detail(P_GATE, 0); break;
		case ST_RATIO: detail(P_COMPD, 0); break;
		case ST_UNDER: detail(P_DUCKD, 0); break;
		case ST_ATTACK: detail(P_DUCKD, 2); break;
		case ST_HOLD: detail(P_DUCKD, 3); break;
		case ST_RELEASE: detail(P_DUCKD, 4); break;
		case ST_BAND: detail(P_DUCKD, 6); break;
		case ST_SHAPE: detail(P_DUCKD, 7); break;
		case ST_KEY: detail(P_SCBUS, 0); break;
		case ST_LENGTH: detail(P_SCBUS, 2); break;
		default: std::snprintf(out, size, "%s", ""); break;
	}
}
/// The positions of a list, 0 = not a list.
inline int positions(int set) {
	Settings s;
	core::ScBusSet sc;
	const Knob* k;
	return valueAt(s, sc, set, k) && k->law == LAW_LIST ? static_cast<int>(k->hi - k->lo + 1.5f) : 0;
}

}  // namespace mouse
}  // namespace clairiere
