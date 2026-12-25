#pragma once
// (corr console, A15, 14/12) CORE MODULABLE: a small ModTable of Push Core's bus
// settings, run by a ModIn of its own (core/ModIn.hpp, its API as it is), so
// that SEVE's sources (and the rack macros, the rack LFO, the kick...) move them.
//
//   targets   RET A..D (the four returns), SEND x of each channel (16 x 4), and
//             the seven settings of each bus as Volume > Device > BUSES shows
//             them (whatever its TYPE: bus A's 224 DECAY = its size, bus B's
//             ECHO TIME and FEEDBACK...), 0..1 of their travel.
//   keys      "RETB", "SENDA_3" (channel 3), "BUSB_2" (bus B, encoder 2):
//             saved by key ("coreMod": "RETB:SEVE1:0.50000;..."), never by number.
//   (corr2 flux F4, G31) a route of a bus setting follows the SETTING, not the
//             encoder: it keeps the TYPE and the name it was made on ("224",
//             "DECAY"; saved after the amount: "BUSA_2:LFO2:0.30000:224/DECAY;",
//             absent = the TYPE the bus has when the patch plays). The TYPE
//             changed: the route goes to the encoder of the same name (DECAY
//             stays DECAY), or rests (idleNews: Core says it) when the new
//             TYPE has none. Created from the Push too: MOD held on Volume
//             (a top-row pad = its source) + a turn (Push Core).
//   gesture   SEVE LEARN on (a SEVE's source armed), the hand turns a return,
//             a send or a bus setting on Volume: that source's route on it
//             (1 % a detent, Shift 0.2 %; Delete held: removed). A rack macro
//             that learns does the same with its MACRO n on a return or a send
//             (the bus settings: CoreFx's own macro targets, as before).
//   sound     no route: nothing runs, nothing is read (the patch of before, to
//             the bit). A route: what it modulates is read from the settings,
//             moved, and played from a copy (the settings saved are the hand's).
//             The sources are ModSources' (3 ms smoothing): no click.
// Pure C++17, no Rack (tests/test_corr_console_coremod.cpp).
#include "CoreFx.hpp"
#include "ModIn.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace core {
namespace coremod {

constexpr int kBuses = 4;
constexpr int kChannels = 16;
constexpr int kKnobs = sfx::kEngineKnobs;  // encoders 2..8 of BUSES
enum : int { REF_RET = 0, REF_SEND = REF_RET + kBuses, REF_BUS = REF_SEND + kBuses * kChannels, kRefs = REF_BUS + kBuses * kKnobs };
inline int retRef(int b) { return REF_RET + (b & 3); }
inline int sendRef(int c, int b) { return REF_SEND + c * kBuses + (b & 3); }
/// Encoder `enc` (1..7) of bus `b`.
inline int busRef(int b, int enc) { return REF_BUS + (b & 3) * kKnobs + (enc - 1); }

struct CoreMod {
	ModTable table;
	ModIn in;
	int indexOf[kRefs];
	float v[kRefs] = {};
	bool routed[kRefs] = {};  // this sample: the ref is modulated (v[] is what plays)
	bool on = false;          // this sample: a route plays
	bool busOn[kBuses] = {};  // this sample: a setting of bus b is modulated
	// (corr2 flux F4) The setting a bus route was made on, per encoder ref of the
	// buses: its TYPE (sfx::kBusTypeList index, -1 = not known yet: the bus's
	// now) and its name; idle: that route rests now (its TYPE has no such setting).
	int8_t idType[kBuses * kKnobs];
	char idName[kBuses * kKnobs][16] = {};
	bool idle[kBuses * kKnobs] = {};
	uint32_t idleNews = 0;  // one more each time a route starts resting (Core says it)
	int idleRef = -1;       // the last that did

	CoreMod() {
		build();
		for (int8_t& t : idType)
			t = -1;
	}
	void build() {
		table.count = 0;
		table.lfo = false;
		ModTarget m;
		char key[24], name[12];
		for (int b = 0; b < kBuses; b++) {
			std::snprintf(key, sizeof(key), "RET%c", 'A' + b);
			std::snprintf(name, sizeof(name), "RET %c", 'A' + b);
			m.set(key, "", name, retRef(b), 0.f, 1.f, false);
			table.add(m, -1, 0);
		}
		for (int c = 0; c < kChannels; c++)
			for (int b = 0; b < kBuses; b++) {
				std::snprintf(key, sizeof(key), "SEND%c_%d", 'A' + b, c + 1);
				std::snprintf(name, sizeof(name), "SND %c %d", 'A' + b, c + 1);
				m.set(key, "", name, sendRef(c, b), 0.f, 1.f, false);
				table.add(m, -1, 0);
			}
		for (int b = 0; b < kBuses; b++)
			for (int e = 1; e <= kKnobs; e++) {
				std::snprintf(key, sizeof(key), "BUS%c_%d", 'A' + b, e);
				std::snprintf(name, sizeof(name), "BUS %c K%d", 'A' + b, e + 1);
				m.set(key, "", name, busRef(b, e), 0.f, 1.f, false);
				table.add(m, -1, 0);
			}
		for (int& i : indexOf)
			i = -1;
		for (int i = 0; i < table.count; i++)
			indexOf[table.t[i].ref] = i;
	}

	// --- the audio thread ------------------------------------------------------
	/// Each sample, first: false (and nothing done) with no route. Else the
	/// sources `dt` later, and `base(ref)` read for each ref a route moves, then
	/// moved into v[] (routed[ref] true).
	template <class Base>
	bool run(float dt, float bpm, const Transport& t, Base base) {
		return run(dt, bpm, t, base, [](int ref) { return ref; });
	}
	/// (corr2 flux F4) The same, `remap(ref)` giving the ref a route plays on
	/// now (busRemap: a bus setting after a change of TYPE), -1 = it rests.
	template <class Base, class Remap>
	bool run(float dt, float bpm, const Transport& t, Base base, Remap remap) {
		if (!in.anyRoute()) {
			if (on) {
				on = false;
				clearRouted();
			}
			return false;
		}
		on = true;
		in.tickSources(dt, bpm, t, false, 0.f);
		clearRouted();
		for (int r = 0; r < kModRoutes; r++) {
			if (!in.routeActive(r) || !table.valid(in.a.route[r].target))
				continue;
			int ref = remap(table.t[in.a.route[r].target].ref);
			if (ref < 0 || ref >= kRefs || routed[ref])
				continue;
			routed[ref] = true;
			v[ref] = base(ref);
			if (ref >= REF_BUS)
				busOn[(ref - REF_BUS) / kKnobs] = true;
		}
		in.apply(table, v, remap);
		return true;
	}
	/// (corr2 flux F4, G31) Where a route made on `ref` plays now, the buses as
	/// `busOf(b)` (sfx::BusRef) gives them: `ref` itself (a return, a send, a bus
	/// of the TYPE it was made on), the encoder of the same name on the bus's new
	/// TYPE, or -1 (it rests: that TYPE has no such setting). Audio thread.
	template <class BusOf>
	int busRemap(int ref, BusOf busOf) {
		if (ref < REF_BUS || ref >= kRefs)
			return ref;
		const int x = ref - REF_BUS, b = x / kKnobs, k = 1 + x % kKnobs;
		const sfx::BusRef bus = busOf(b);
		const int type = sfx::busType(bus);
		if (idType[x] < 0) {  // not known yet (a route of before, a new one): the TYPE now
			idType[x] = static_cast<int8_t>(type);
			std::snprintf(idName[x], sizeof(idName[x]), "%s", sfx::busKnobName(bus, k));
		}
		int to = -1;
		if (idType[x] == type)
			to = ref;
		else if (idName[x][0])
			for (int kk = 1; kk <= kKnobs && to < 0; kk++)
				if (std::strcmp(sfx::busKnobName(bus, kk), idName[x]) == 0)
					to = busRef(b, kk);
		const bool rests = to < 0;
		if (rests && !idle[x]) {
			idleRef = ref;
			idleNews++;
		}
		idle[x] = rests;
		return to;
	}
	/// (corr2 flux F4) "A 224 DECAY" of a bus ref's route (its TYPE and setting).
	void busRouteName(int ref, char* out, size_t size) const {
		if (!size)
			return;
		out[0] = 0;
		if (ref < REF_BUS || ref >= kRefs)
			return;
		const int x = ref - REF_BUS;
		const int t = idType[x];
		std::snprintf(out, size, "%c %s %s", 'A' + x / kKnobs, t >= 0 && t < sfx::kBusTypes ? sfx::kBusTypeList[t].name : "?", idName[x]);
	}
	void clearRouted() {
		for (bool& r : routed)
			r = false;
		for (bool& b : busOn)
			b = false;
	}
	/// What a ref plays at: v[] when routed, else `now`.
	float value(int ref, float now) const { return on && routed[ref] ? v[ref] : now; }

	// --- the gesture (UI / event thread) ------------------------------------------
	/// A turn of `delta` on `ref` with source `source` (MSRC_SEVE1 + n,
	/// MSRC_MACRO1 + n...): its amount moves; `del` = removed. The amount after
	/// (0 = none), or -2 when the eight routes are taken.
	float learn(int ref, int source, int delta, bool fine, bool del) {
		if (ref < 0 || ref >= kRefs || indexOf[ref] < 0)
			return 0.f;
		int i = indexOf[ref];
		if (del) {
			in.setRoute(i, source, 0.f);
			return 0.f;
		}
		if (ref >= REF_BUS && !routedAtAll(i)) {  // (corr2 flux F4) a first route there: the TYPE of now
			idType[ref - REF_BUS] = -1;
			idle[ref - REF_BUS] = false;
		}
		float was = in.routeAmount(i, source);
		float now = was + static_cast<float>(delta) * (fine ? 0.002f : 0.01f);
		if (!in.setRoute(i, source, now))
			return -2.f;
		return in.routeAmount(i, source);
	}
	void clear() { in.a.clearRoutes(); }
	/// (corr2 flux F4) Any route on target `i` (any source).
	bool routedAtAll(int i) const {
		for (int r = 0; r < kModRoutes; r++)
			if (in.routeActive(r) && in.a.route[r].target == i)
				return true;
		return false;
	}
	/// (corr2 flux F5) Route `r` removed (Delete on MOD:ALL).
	bool removeRoute(int r) {
		if (!in.routeActive(r))
			return false;
		in.a.route[r] = ModRoute();
		return true;
	}

	// --- the patch -----------------------------------------------------------------
	/// "RETB:SEVE1:0.50000;BUSB_2:MACRO3:-0.25000;" ("" = no route: not saved).
	void toText(char* out, size_t size) const {
		if (!size)
			return;
		out[0] = 0;
		size_t n = 0;
		for (int r = 0; r < kModRoutes; r++) {
			const char* key = in.routeKey(r, table);
			if (!key[0])
				continue;
			const int ref = table.valid(in.a.route[r].target) ? table.t[in.a.route[r].target].ref : -1;
			const int x = ref >= REF_BUS && ref < kRefs ? ref - REF_BUS : -1;
			int w;
			if (x >= 0 && idType[x] >= 0 && idType[x] < sfx::kBusTypes && idName[x][0])  // (corr2 flux F4) its TYPE and setting
				w = std::snprintf(out + n, size - n, "%s:%s:%.5f:%s/%s;", key, ModIn::routeSourceKey(in.a.route[r].source), in.a.route[r].amount,
				                  sfx::kBusTypeList[idType[x]].name, idName[x]);
			else
				w = std::snprintf(out + n, size - n, "%s:%s:%.5f;", key, ModIn::routeSourceKey(in.a.route[r].source), in.a.route[r].amount);
			if (w < 0 || static_cast<size_t>(w) >= size - n)
				break;
			n += static_cast<size_t>(w);
		}
	}
	/// Read back; an unknown key or source is left out (the others stay).
	void fromText(const char* text) {
		in.a.clearRoutes();
		for (int8_t& t : idType)  // (corr2 flux F4) absent: the TYPE the bus has when it plays
			t = -1;
		for (bool& b : idle)
			b = false;
		if (!text)
			return;
		int r = 0;
		const char* p = text;
		while (*p && r < kModRoutes) {
			const char* end = std::strchr(p, ';');
			size_t len = end ? static_cast<size_t>(end - p) : std::strlen(p);
			char item[96];
			if (len > 0 && len < sizeof(item)) {
				std::memcpy(item, p, len);
				item[len] = 0;
				char* c1 = std::strchr(item, ':');
				char* c2 = c1 ? std::strchr(c1 + 1, ':') : nullptr;
				if (c1 && c2) {
					*c1 = 0;
					*c2 = 0;
					float amount = static_cast<float>(std::atof(c2 + 1));
					if (modSourceOfKey(c1 + 1) >= 0 && table.find(item) >= 0) {
						in.setRouteKey(r, table, item, c1 + 1, amount);
						// (corr2 flux F4) ":224/DECAY" after the amount: the setting it was made on
						char* c3 = std::strchr(c2 + 1, ':');
						char* sl = c3 ? std::strchr(c3 + 1, '/') : nullptr;
						const int ref = table.t[table.find(item)].ref;
						if (sl && ref >= REF_BUS && ref < kRefs) {
							*sl = 0;
							const int ty = sfx::busTypeOf(c3 + 1);
							if (ty >= 0) {
								idType[ref - REF_BUS] = static_cast<int8_t>(ty);
								std::snprintf(idName[ref - REF_BUS], sizeof(idName[0]), "%s", sl + 1);
							}
						}
						r++;
					}
				}
			}
			if (!end)
				break;
			p = end + 1;
		}
	}
};

/// The bus settings of `ref` (a REF_BUS) as CoreFx sees them on `fx`: its
/// target, -1 when the encoder turns nothing there (TYPE, a module's bus).
inline int busTargetOfRef(const corefx::Fx& fx, int ref) {
	if (ref < REF_BUS || ref >= kRefs)
		return -1;
	int x = ref - REF_BUS;
	return corefx::busPageTarget(fx, x / kKnobs, 1 + x % kKnobs);
}

}  // namespace coremod
}  // namespace core
