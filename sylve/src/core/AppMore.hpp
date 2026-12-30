#pragma once
// (app) The settings of a machine that its panel has no knob for: on the Push they are a page, a pad, a gesture (the
// density of GEN, the arpeggio, FREEDOM, DIRECTION...). The page of the machine (app/ui/Page.cpp, res/pages) shows them all, so
// the machine gives them here, each with its way in and out; the page then has them as any setting of the panel, after
// those of the table. UI thread. A value goes to the audio thread as an action of the panel, kMoreAct + its number.
#include "ArpEngine.hpp"
#include "Editor.hpp"
#include <cmath>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace appcore {
struct More {
	const char* key = "";  // what res/pages/liens.js calls it
	const char* name = "";
	const char* page = "";  // the page it is on at the Push, "ONDE:OSC 1": the page of the machine groups by it what has no place of its own
	int element = 0;
	float min = 0.f, max = 1.f, def = 0.f;
	bool stepped = false;
	std::function<float()> get;
	std::function<void(float v)> set;
	std::function<std::string(float v)> words;  // none: per cent, or on and off
	std::function<void()> go;                    // what the button MUTATE of the page does while this one is not at 0
	int mod = -1;  // optional target in the machine's ModTable
};
/// The editor of a machine (facades/Editor.hpp, EditorConfig::more).
struct Mores {
	virtual ~Mores() = default;
	virtual void appMore(std::vector<More>& out) = 0;
	virtual uint32_t appMoreKey() { return 0; }  // another one: the list is not the same (another family of sounds)
};
/// An action from there on (core::EA_ACTION) sets the setting `a - kMoreAct` of the machine to moreOf(b).
constexpr int kMoreAct = 2000;
constexpr float kMoreUnit = 10000.f;
inline float moreOf(int b) { return static_cast<float>(b) / kMoreUnit; }

/// A word that stays (UI thread): what the lists of a machine work out.
inline const char* wordKept(const std::string& s) {
	static std::set<std::string> all;
	return all.insert(s).first->c_str();
}
inline void showArpeggio(core::EditorLink& link, const arp::Arp& a) {
	const float v[] = {float(a.on), float(a.mode), float(a.rate), a.gate, float(a.octaves), float(a.latch), float(arp::patShape(a.pat))};
	for (int i = 0; i < 7; i++)
		link.shownArp[i].store(v[i], std::memory_order_relaxed);
}
/// Writes the list of a machine, one line a setting.
struct MoreList {
	std::vector<More>& out;
	core::EditorLink* link = nullptr;
	int element = 0;
	const char* page = "";

	More& add(const char* key, const char* name, float min, float max, float def, bool stepped, std::function<float()> get, std::function<void(float)> set) {
		More m;
		m.key = key, m.name = name, m.element = element, m.page = page, m.min = min, m.max = max, m.def = def, m.stepped = stepped;
		m.get = std::move(get), m.set = std::move(set);
		out.push_back(std::move(m));
		return out.back();
	}
	std::function<void(float)> sets(int k) const {
		return [l = link, k](float v) { if (l) l->act(kMoreAct + k, static_cast<int>(std::lround(v * kMoreUnit))); };
	}
	/// The key of the element: "3_FREEZE", of the third.
	const char* of(const char* key) const { return wordKept(std::to_string(element + 1) + "_" + key); }
	/// Number `k` of the machine: a knob, 0 to 1 unless said.
	More& knob(const char* key, const char* name, int k, float def, std::function<float()> get, float min = 0.f, float max = 1.f) { return add(key, name, min, max, def, false, std::move(get), sets(k)); }
	/// A list of `count` names.
	More& list(const char* key, const char* name, int k, int count, const char* const* names, int def, std::function<int()> get) {
		More& m = add(key, name, 0.f, static_cast<float>(count - 1), static_cast<float>(def), true, [get] { return static_cast<float>(get()); }, sets(k));
		if (names)
			m.words = [names, count](float v) { const int i = static_cast<int>(std::lround(v)); return std::string(i >= 0 && i < count ? names[i] : ""); };
		return m;
	}
	More& toggle(const char* key, const char* name, int k, bool def, std::function<bool()> get) { return add(key, name, 0.f, 1.f, def ? 1.f : 0.f, true, [get] { return get() ? 1.f : 0.f; }, sets(k)); }
	/// An action the panel has already: one that turns something over, one that takes a position, a button.
	More& flip(const char* key, const char* name, int action, bool def = false) {
		return add(key, name, 0.f, 1.f, def ? 1.f : 0.f, true, [l = link, action] { return l && l->actionState(action) > 0 ? 1.f : 0.f; },
		           [l = link, action](float v) { if (l && (v > 0.5f) != (l->actionState(action) > 0)) l->act(action); });
	}
	/// The same for the element: its bit of what the action shows, and the element is what it is asked.
	More& flipOf(const char* key, const char* name, int action) {
		return add(of(key), name, 0.f, 1.f, 0.f, true, [l = link, action, e = element] { return l && ((l->actionState(action) >> e) & 1) ? 1.f : 0.f; },
		           [l = link, action, e = element](float v) { if (l && (v > 0.5f) != (((l->actionState(action) >> e) & 1) != 0)) l->act(action, e); });
	}
	More& pick(const char* key, const char* name, int action, int count, const char* const* names, int def = 0) {
		More& m = list(key, name, 0, count, names, def, [l = link, action] { return l ? l->actionState(action) : 0; });
		m.set = [l = link, action](float v) { if (l) l->act(action, static_cast<int>(std::lround(v))); };
		return m;
	}
	/// What MUTATE changes: kept in the link, the button MUTATE of the page asks `action` for that kind; 0 = all of it.
	More& kinds(int action, int count, const char* const* names) {
		More& m = list("MUTATE_KIND", "Changes", 0, count, names, 0, [l = link] { return l ? l->mutateKind.load() : 0; });
		m.set = [l = link](float v) { if (l) l->mutateKind.store(static_cast<int>(std::lround(v))); };
		m.words = [names, count](float v) { const int i = static_cast<int>(std::lround(v)); return std::string(i > 0 && i < count ? names[i] : "ALL"); };
		m.go = [l = link, action] { if (l) l->act(action, l->mutateKind.load() * (action >= kMoreAct ? static_cast<int>(kMoreUnit) : 1)); };
		return m;
	}
	More& button(const char* key, const char* name, int action, int arg = 0) {
		return add(key, name, 0.f, 1.f, 0.f, true, [] { return 0.f; }, [l = link, action, arg](float v) { if (l && v > 0.5f) l->act(action, arg); });
	}
	/// Held: 1 while the mouse is on it, 0 when it lets go; or a button of the machine itself.
	More& hold(const char* key, const char* name, std::function<void(bool)> set) {
		return add(key, name, 0.f, 1.f, 0.f, true, [] { return 0.f; }, [set](float v) { set(v > 0.5f); });
	}
	/// The motif of an arpeggio, number `k`: its shapes as the display writes them, then the dice.
	More& motif(int k, std::function<int()> get) {
		More& m = list("ARP_PAT", "Motif", k, arp::kPatShapes + 1, nullptr, 0, std::move(get));
		m.words = [](float v) { const int i = static_cast<int>(std::lround(v)); return std::string(i <= 0 ? "every step" : i < arp::kPatShapes ? arp::kPatShapeText[i] : "dice"); };
		return m;
	}
	More& motif(int k, const arp::Arp* a) { return motif(k, [a] { return arp::patShape(a->pat); }); }
	/// The whole page ARP of RACINE, SPORE and ATELIER, numbers `k` to `k` + 6 in the order of its encoders (arpSet).
	void arpeggio(int k, int modes) {
		const auto read = [l = link](int i) { return l ? l->shownArp[i].load(std::memory_order_relaxed) : 0.f; };
		toggle("ARP", "Arp", k, false, [read] { return read(0) != 0.f; });
		list("ARP_MODE", "Order", k + 1, modes, arp::kArpModeNames, 0, [read] { return int(read(1)); });
		list("ARP_RATE", "Speed", k + 2, arp::kRates, arp::kRateNames, 3, [read] { return int(read(2)); });
		knob("ARP_GATE", "Gate", k + 3, 0.5f, [read] { return read(3); }, 0.05f, 1.f);
		add("ARP_OCT", "Octaves", 1.f, 3.f, 1.f, true, [read] { return read(4); }, sets(k + 4));
		toggle("ARP_LATCH", "Latch", k + 5, false, [read] { return read(5) != 0.f; });
		motif(k + 6, [read] { return int(read(6)); });
	}
};
/// The motif in place `v`; the dice draw one from `seed`.
inline int arpMotif(float v, uint32_t seed) {
	const int s = static_cast<int>(std::lround(v));
	return s >= arp::kPatShapes ? arp::patDraw(seed) : arp::patFromText(arp::kPatShapeText[s < 0 ? 0 : s]);
}
/// Encoder `enc` of that page set to `v` (audio thread); 0, on and off, is the machine's.
inline void arpSet(arp::Arp& a, int enc, float v, int modes, uint32_t seed) {
	const int i = static_cast<int>(std::lround(v));
	switch (enc) {
		case 1: a.mode = i < 0 ? 0 : i >= modes ? modes - 1 : i; break;
		case 2: a.rate = i < 0 ? 0 : i >= arp::kRates ? arp::kRates - 1 : i; break;
		case 3: a.gate = v < 0.05f ? 0.05f : v > 1.f ? 1.f : v; break;
		case 4: a.octaves = i < 1 ? 1 : i > 3 ? 3 : i; break;
		case 5: a.setLatch(i > 0); break;
		case 6: a.pat = arpMotif(v, seed); break;
		default: break;
	}
}
}  // namespace appcore
