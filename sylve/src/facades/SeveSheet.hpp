#pragma once
// (app) SEVE on a page of the window (app/ui/Page.cpp, res/pages/seve.js): its settings, source by source, its steps, its
// curves, its links, its buttons. The work is the one of its own page (app/ui/Seve.cpp): the same asks of
// machines/seve/SeveApp.hpp, taken on its audio thread with its Undo. UI thread.
// A setting that is a list for the type of its source is a position here, 0..n-1, whatever its param holds.
// tests/pages/liens.py reads the table kOf: an entry a line.
#ifdef PUSHRACK_APP
#include "../core/AppSheet.hpp"
#include "../core/AppSpot.hpp"
#include "../core/Editor.hpp"
#include "../core/Instrument.hpp"
#include "../machines/seve/SeveApp.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace facade {

struct SeveSheet : appcore::Sheet, appcore::Does {
	enum What : uint8_t { W_KNOB, W_SYNC, W_XFROM, W_XRATE, W_XDEPTH, W_STYLE, W_ALL, W_AMOUNT, W_STORE, W_SEEN };
	struct Of {
		const char *key, *name;
		uint8_t what, knob;
	};
	struct Cell {
		std::string key;
		const Of* of;
		int s;
	};
	static const Of* table(int& n) {
		static const Of kOf[] = {
			{"TYPE#", "Type", W_KNOB, seve::K_TYPE},
			{"RATE#", "Rate", W_KNOB, seve::K_RATE},
			{"SHAPE#", "Shape", W_KNOB, seve::K_SHAPE},
			{"PHASE#", "Phase", W_KNOB, seve::K_PHASE},
			{"AUX#", "Its fourth setting", W_KNOB, seve::K_AUX},
			{"DEPTH#", "Amplitude", W_KNOB, seve::K_DEPTH},
			{"OFFSET#", "Offset", W_KNOB, seve::K_OFFSET},
			{"SMOOTH#", "Smoothing", W_KNOB, seve::K_SMOOTH},
			{"SYNC#", "Time", W_SYNC, 0},
			{"XFROM#", "Moved by", W_XFROM, 0},
			{"XRATE#", "Its rate", W_XRATE, 0},
			{"XDEPTH#", "Its amplitude", W_XDEPTH, 0},
			{"STYLE", "Style", W_STYLE, 0},
			{"ALL", "What GEN changes", W_ALL, 0},
			{"AMOUNT", "How much MUTATE moves", W_AMOUNT, 0},
			{"STORE", "Auto store", W_STORE, 0},
			{"SEEN", "Seen", W_SEEN, 0},
		};
		n = static_cast<int>(sizeof(kOf) / sizeof(kOf[0]));
		return kOf;
	}

	engine::Module* seveM = nullptr;
	pushseve::AppPage* page = nullptr;
	Instrument* seveI = nullptr;
	std::vector<Cell> cells;
	pushseve::Beside b{};
	seve::Curve curves[seve::kSources];
	uint32_t revs[seve::kSources] = {};
	uint32_t linksRev = 0;
	int linksWait = 0;
	core::EditorLink scenes;  // the scenes the window asks: taken here, and asked as Session asks them

	void sheetFor(engine::Module* module) {
		seveM = module;
		page = dynamic_cast<pushseve::AppPage*>(module);
		seveI = dynamic_cast<Instrument*>(module);
		std::memset(static_cast<void*>(&b), 0, sizeof(b));
		int n = 0;
		const Of* of = table(n);
		for (int k = 0; k < n && page; k++) {
			const std::string key = of[k].key;
			const size_t at = key.find('#');
			for (int s = 0; s < (at == std::string::npos ? 1 : seve::kSources); s++)
				cells.push_back({at == std::string::npos ? key : key.substr(0, at) + std::to_string(s + 1), of + k, s});
		}
	}

	// --- what the module holds ------------------------------------------------------------
	float param(int s, int k) const { return seveM->params[seve::pid(s, k)].getValue(); }
	int type(int s) const { return seve::typeOf(param(s, seve::K_TYPE)); }
	/// FRIENDS side by side share the settings of the first (Settings::friendLead).
	int lead(int s) const {
		int n = 0;
		while (type(s) == seve::T_FRIENDS && n < s && type(s - 1 - n) == seve::T_FRIENDS)
			n++;
		return s - n % seve::JustFriends::kN;
	}
	float at(int s, int k) const { return param(k == seve::K_TYPE || k == seve::K_DEPTH || k == seve::K_OFFSET ? s : lead(s), k); }
	int length(int s) const {  // of a SEQ
		const int n = seve::seqLenOf(at(s, seve::K_PHASE));
		return n < seve::kSteps ? n : n + b.extra[s];
	}
	float stepOf(int s, int i) const {
		if (type(s) == seve::T_MUSE && i < static_cast<int>(muse::kSliders)) {  // none set: the places that play
			bool unset = true;
			for (int k = 0; k < static_cast<int>(muse::kSliders); k++)
				unset = unset && seveM->params[seve::stepPid(s, k)].getValue() == 0.f;
			if (unset)
				return seve::museStepOf(seve::Settings::kMuseFirst[i]);
		}
		return i < seve::kSteps ? seveM->params[seve::stepPid(s, i)].getValue() : b.more[s][i - seve::kSteps] / 32767.f;
	}
	static uint32_t mix(uint32_t h, const void* data, size_t size) {
		const auto* p = static_cast<const uint8_t*>(data);
		for (size_t i = 0; i < size; i++)
			h = (h ^ p[i]) * 16777619u;
		return h;
	}
	/// Once a frame.
	void refresh() {
		page->beside(b);
		for (int s = 0; s < seve::kSources; s++) {
			page->curve(s, curves[s]);
			uint32_t h = mix(2166136261u, &curves[s], sizeof(curves[s]));
			h = mix(h, b.more[s], sizeof(b.more[s])), h = mix(h, b.pulses[s], sizeof(b.pulses[s])), h = mix(h, &b.extra[s], 1);
			for (int i = -1; i < seve::kSteps; i++) {
				const float v = i < 0 ? param(s, seve::K_TYPE) : seveM->params[seve::stepPid(s, i)].getValue();
				h = mix(h, &v, sizeof(v));
			}
			revs[s] = h;
		}
		if (--linksWait < 0) {
			linksWait = 10;
			const std::string l = linksSaid();
			linksRev = mix(2166136261u, l.data(), l.size());
		}
		core::EditAsk a;
		while (scenes.take(a)) {
			if (a.op != core::EA_SCENE || !seveI || a.b < 0 || a.b >= seveI->patternCount())
				continue;
			if (a.a == core::SC_GO || a.a == core::SC_NOW)
				seveI->patterns.ask(a.b);
			else if (a.a == core::SC_CLEAR)
				seveI->patterns.askClear(a.b);
			else if (a.a == core::SC_STORE)
				ask(pushseve::AP_KEEP, 0, 0, a.b);
		}
	}

	// --- the positions of its lists ---------------------------------------------------------
	/// How many setting `k` has on a source of type `t`; 0: a knob.
	int places(int s, int k) const {
		using namespace seve;
		const int t = type(s);
		switch (k) {
			case K_TYPE: return kTypes;
			case K_RATE:
				if (t == T_CURVE)
					return curves[s].freeTime ? 0 : kCurveDivs;
				return t == T_COMBO ? kSources : t == T_FREE || t == T_ENV || t == T_FOLLOW || t == T_SLOPE ? 0 : kDivs;
			case K_SHAPE:
				return t == T_LFO || t == T_FREE ? kShapes : t == T_COMBO ? kCombos : t == T_MUSE ? 31 : t == T_SHIFT ? kStages : t == T_GRID ? kDivs : t == T_CURVE ? 2 : 0;
			case K_PHASE:
				return t == T_ENV ? kTrigs : t == T_SEQ ? kMaxSteps : t == T_CURVE ? kCurveGrids : t == T_TURING ? kTuringBits - 1 : t == T_MUSE ? kMuseLoops : t == T_COMBO || t == T_SHIFT || t == T_SLOPE ? kSources : 0;
			case K_AUX:
				if (pacesOf(t) > 1)
					return pacesOf(t);
				return t == T_ENV ? kFollowMachines - 1 : t == T_FOLLOW ? kFollows : t == T_CURVE ? kTrigs : t == T_TURING ? kTuringSteps : t == T_WOGGLE ? WO_COUNT : t == T_FRIENDS ? kFriendPlays
				     : t == T_DEJAVU ? kDejaPlays : t == T_MUSE ? kMuseOuts : t == T_GRID ? kGridPaths : t == T_SLOPE ? kSlopes : 0;
			default: return 0;
		}
	}
	/// The param for its position `i`, and back (those its params hold: not a CURVE's PLAY, GRID, TRIG, a PACE, a SEQ's LENGTH).
	float valueOf(int s, int k, int i) const {
		using namespace seve;
		const int t = type(s);
		if (k == K_TYPE)
			return static_cast<float>(i);
		if (k == K_RATE && t == T_CURVE)
			return curveRateOf(i);
		if (k == K_AUX)
			return t == T_ENV ? (i ? static_cast<float>(i + 1) * kFollowStep : 0.f) : static_cast<float>(i) * kFollowStep;
		return static_cast<float>(i) / static_cast<float>(std::max(1, places(s, k) - 1));
	}
	int placeOf(int s, int k, float v) const {
		using namespace seve;
		const int t = type(s), n = places(s, k);
		if (k == K_TYPE)
			return typeOf(v);
		if (k == K_RATE && t == T_CURVE)
			return curveDivOf(v);
		if (k == K_AUX && t == T_ENV) {
			const int f = followOf(v);
			return f < 2 || f >= kFollowMachines ? 0 : f - 1;
		}
		return math::clamp(static_cast<int>(std::lround(k == K_AUX ? v / kFollowStep : v * static_cast<float>(n - 1))), 0, std::max(0, n - 1));
	}
	float now(const Cell& c) const {
		using namespace seve;
		const int s = c.s, k = c.of->knob, t = type(s);
		switch (c.of->what) {
			case W_KNOB:
				if (t == T_CURVE && k == K_SHAPE)
					return curves[s].once ? 1.f : 0.f;
				if (t == T_CURVE && (k == K_PHASE || k == K_AUX))
					return static_cast<float>(k == K_PHASE ? curves[s].grid : curves[s].trig);
				if (t == T_SEQ && k == K_PHASE)
					return static_cast<float>(length(s) - 1);
				if (k == K_AUX && pacesOf(t) > 1)
					return static_cast<float>(std::min(paceOf(b.pace[s]), pacesOf(t) - 1));
				return places(s, k) ? static_cast<float>(placeOf(s, k, at(s, k))) : at(s, k);
			case W_SYNC: return curves[s].freeTime ? 1.f : 0.f;
			case W_XFROM: return std::round(b.xFrom[s]);
			case W_XRATE: return b.xRate[s];
			case W_XDEPTH: return b.xDepth[s];
			case W_STYLE: return static_cast<float>(b.style);
			case W_ALL: return b.genAll ? 0.f : 1.f;
			case W_AMOUNT: return b.amount;
			case W_STORE: return b.autoStore ? 1.f : 0.f;
			default: break;
		}
		uint32_t h = mix(linksRev | 1u, revs, sizeof(revs));  // changes with what the page draws: it reads it again
		const uint8_t more[5] = {b.sel, b.frozen, b.canUndo, b.canRedo, static_cast<uint8_t>(b.copied)};
		h = mix(h, more, sizeof(more));
		return static_cast<float>((h ^ (h >> 20)) & 0xFFFFF);
	}

	// --- its asks -----------------------------------------------------------------------------
	bool touched = false;
	int linkHeld = -1;  // the link a gesture moves
	bool ask(int op, int s, int k = 0, int value = 0, float x = 0.f, float y = 0.f) {
		pushseve::AppAsk a;
		a.op = static_cast<uint8_t>(op), a.source = static_cast<uint8_t>(math::clamp(s, 0, seve::kSources - 1));
		a.k = static_cast<uint8_t>(k), a.value = static_cast<uint8_t>(value), a.x = x, a.y = y;
		return page && page->ask(a);
	}
	bool askCurve(int op, int s, int value) {
		pushseve::CurveAsk a;
		a.op = static_cast<uint8_t>(op), a.source = static_cast<uint8_t>(s), a.value = static_cast<uint8_t>(value);
		return page && page->askCurve(a);
	}

	// --- appcore::Sheet -----------------------------------------------------------------------
	bool sheetHas(int n) const { return page && n >= 0 && n < static_cast<int>(cells.size()); }
	int sheetCount(uint32_t& key) override {
		if (!page)
			return key = 1, 0;
		refresh();
		uint32_t h = 2166136261u;  // another type: other lists
		for (int s = 0; s < seve::kSources; s++) {
			const uint8_t t[2] = {static_cast<uint8_t>(type(s)), curves[s].freeTime};
			h = mix(h, t, sizeof(t));
		}
		key = h | 1u;
		return static_cast<int>(cells.size());
	}
	void sheetCell(int n, appcore::SheetCell& out) override {
		if (!sheetHas(n))
			return;
		const Cell& c = cells[n];
		out.key = c.key.c_str(), out.name = c.of->name;
		out.enc = n % 8, out.element = c.s;
		std::snprintf(out.page, sizeof(out.page), "SEVE");
		switch (c.of->what) {
			case W_KNOB: {
				const int k = c.of->knob, p = places(c.s, k);
				const float def = seveM->paramQuantities[seve::pid(c.s, k)]->defaultValue;
				out.min = k == seve::K_OFFSET ? -1.f : 0.f, out.max = p ? static_cast<float>(p - 1) : 1.f, out.stepped = p > 0;
				out.def = p ? static_cast<float>(placeOf(c.s, k, def)) : def;
				break;
			}
			case W_XRATE:
			case W_XDEPTH: out.min = -1.f; break;
			case W_XFROM: out.max = static_cast<float>(seve::kSources), out.stepped = true; break;
			case W_STYLE: out.max = static_cast<float>(pushseve::kStyles - 1), out.stepped = true; break;
			case W_AMOUNT: out.def = 0.3f; break;
			case W_STORE: out.def = 1.f, out.stepped = true; break;
			case W_SEEN: out.max = 1048575.f, out.stepped = true; break;
			default: out.stepped = true; break;
		}
	}
	int sheetValue(int n, float& v, float& played) override {
		v = played = sheetHas(n) ? now(cells[n]) : 0.f;
		return 0;
	}
	void sheetSet(int n, float v, bool first) override {
		using namespace pushseve;
		if (!sheetHas(n) || !std::isfinite(v))
			return;
		if (first)
			sheetEnd();
		const Cell& c = cells[n];
		const int s = c.s, k = c.of->knob, t = type(s), i = static_cast<int>(std::lround(v));
		touched = true;
		switch (c.of->what) {
			case W_KNOB: {
				const int p = places(s, k), at = math::clamp(i, 0, std::max(0, p - 1));
				if (t == seve::T_CURVE && (k == seve::K_SHAPE || k == seve::K_PHASE || k == seve::K_AUX))
					askCurve(k == seve::K_SHAPE ? CO_PLAY : k == seve::K_PHASE ? CO_GRID : CO_TRIG, s, at);
				else if (t == seve::T_SEQ && k == seve::K_PHASE)
					ask(AP_LENGTH, s, 0, at + 1);
				else if (k == seve::K_AUX && seve::pacesOf(t) > 1)
					ask(AP_PACE, s, 0, at);
				else
					ask(AP_KNOB, s, k, 0, p ? valueOf(s, k, at) : v);
				break;
			}
			case W_SYNC: askCurve(CO_SYNC, s, i ? 1 : 0); break;
			case W_XFROM:
				ask(AP_CROSS, s, 0, math::clamp(i, 0, seve::kSources));
				if (i > 0 && b.xRate[s] == 0.f && b.xDepth[s] == 0.f)
					ask(AP_CROSS, s, 2, 0, 0.5f);  // it is heard at once
				break;
			case W_XRATE: ask(AP_CROSS, s, 1, 0, v); break;
			case W_XDEPTH: ask(AP_CROSS, s, 2, 0, v); break;
			case W_STYLE: ask(AP_STYLE, 0, 0, math::clamp(i, 0, static_cast<int>(kStyles) - 1)); break;
			case W_ALL: ask(AP_ALL, 0, 0, i ? 0 : 1); break;
			case W_AMOUNT: ask(AP_AMOUNT, 0, 0, 0, v); break;
			case W_STORE: ask(AP_STORE, 0, 0, i ? 1 : 0); break;
			default: break;
		}
	}
	void sheetEnd() override {
		if (touched)
			ask(pushseve::AP_END, 0);
		touched = false, linkHeld = -1;
	}
	static std::string secs(float t) { return t <= 0.f ? "0 ms" : t < 0.0995f ? string::f("%.0f ms", t * 1000.f) : string::f(t < 9.95f ? "%.2f s" : "%.0f s", t); }
	std::string says(int n, float v) const {
		using namespace seve;
		const Cell& c = cells[n];
		const int s = c.s, k = c.of->knob, t = type(s), i = static_cast<int>(std::lround(v));
		const auto percent = [v]() { return string::f("%.0f %%", v * 100.f); };
		const auto among = [i](const char* const* names, int count) { return std::string(names[math::clamp(i, 0, count - 1)]); };
		const auto source = [i]() { return string::f("Curve %d", i + 1); };
		switch (c.of->what) {
			case W_KNOB: break;
			case W_SYNC: return i ? "in seconds" : "on the tempo";
			case W_XFROM: return i ? string::f("Curve %d", i) : "none";
			case W_STYLE: return among(pushseve::kStyleNames, pushseve::kStyles);
			case W_ALL: return i ? "the chosen one" : "the sixteen";
			case W_STORE: return i ? "ON" : "OFF";
			case W_XRATE:
			case W_XDEPTH: return string::f("%+.0f %%", v * 100.f);
			default: return percent();
		}
		if (k == K_TYPE)
			return among(kTypeNames, kTypes);
		if (k == K_RATE) {
			if (t == T_CURVE && !curves[s].freeTime)
				return among(kCurveDivNames, kCurveDivs);
			if (t == T_COMBO)
				return source();
			if (places(s, k))
				return kDivNames[kDivOrder[math::clamp(i, 0, kDivs - 1)]];
			return t == T_FREE ? string::f("%.2f Hz", freeHz(v) * (paceOf(b.pace[s]) ? kFreeFast : 1.f)) : t == T_ENV ? secs(decaySec(v)) : t == T_FOLLOW ? secs(releaseSec(v)) : t == T_SLOPE ? secs(slopeSec(v)) : percent();
		}
		if (k == K_SHAPE) {
			if (t == T_LFO || t == T_FREE)
				return among(kShapeNames, kShapes);
			if (t == T_COMBO)
				return among(kComboNames, kCombos);
			if (t == T_GRID)
				return kDivNames[kDivOrder[math::clamp(i, 0, kDivs - 1)]];
			if (t == T_CURVE)
				return i ? "Once" : "Looping";
			if (t == T_MUSE || t == T_SHIFT)
				return string::f("%d", t == T_SHIFT ? i + 1 : i);
			return t == T_ENV ? secs(attackSec(v)) : t == T_FOLLOW ? string::f("x%.1f", followGain(v)) : t == T_SLOPE ? secs(slopeSec(v)) : percent();
		}
		if (k == K_PHASE) {
			if (t == T_ENV)
				return among(kTrigNames, kTrigs);
			if (t == T_CURVE)
				return among(kCurveGridNames, kCurveGrids);
			if (t == T_SEQ)
				return string::f(i ? "%d steps" : "%d step", i + 1);
			if (t == T_TURING)
				return string::f("%d", i + 2);
			if (t == T_MUSE)
				return among(kMuseLoopNames, kMuseLoops);
			if (t == T_COMBO || t == T_SHIFT || t == T_SLOPE)
				return source();
			return t == T_LFO || t == T_FREE ? string::f("%.0f\xC2\xB0", v * 360.f) : percent();
		}
		if (k == K_AUX) {
			if (pacesOf(t) > 1)
				return t == T_FREE && i ? "x10" : among(kPaceNames, kPaces);
			switch (t) {
				case T_ENV: return i ? kFollowNames[math::clamp(i + 1, 0, kFollows - 1)] : "no one";
				case T_FOLLOW: return among(kFollowNames, kFollows);
				case T_CURVE: return among(kTrigNames, kTrigs);
				case T_FRIENDS: return among(kFriendPlayNames, kFriendPlays);
				case T_MUSE: return among(kMuseOutNames, kMuseOuts);
				case T_GRID: return among(kGridPathNames, kGridPaths);
				case T_SLOPE: return among(kSlopeNames, kSlopes);
				case T_DEJAVU: {
					const int d = math::clamp(i, 0, kDejaPlays - 1);
					return string::f("%d%s", kDejaLen[d % kDejaLens], kDejaRhythmNames[d / kDejaLens]);
				}
				case T_WOGGLE: return kWoggleOuts[kWoggleOf[math::clamp(i, 0, static_cast<int>(WO_COUNT) - 1)]];
				case T_TURING: return i ? string::f("%d levels", i + 1) : "free";
				default: return string::f("%d", i + 1);
			}
		}
		if (k == K_OFFSET)
			return string::f("%+.0f %%", v * 100.f);
		if (k == K_SMOOTH && t != T_FRIENDS)
			return smoothSec(v) > 0.f ? secs(smoothSec(v)) : "off";
		return percent();
	}
	void sheetWords(int n, float v, char* out, size_t size) override {
		if (size)
			std::snprintf(out, size, "%s", sheetHas(n) ? says(n, v).c_str() : "");
	}
	void sheetUnlock(int n) override { (void) n; }
	void sheetOnce(int n, float v) { sheetSet(n, v, true), sheetEnd(); }
	void sheetMenu(int n, bool list) override {
		if (!sheetHas(n))
			return;
		appcore::SheetCell c;
		sheetCell(n, c);
		const int count = c.stepped ? static_cast<int>(std::lround(c.max - c.min)) + 1 : 0;
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(c.name));
		if (count > 1 && count <= 64) {
			for (int k = 0; k < count; k++) {
				const float v = c.min + static_cast<float>(k);
				menu->addChild(createCheckMenuItem(says(n, v), "", [this, n, v]() { return std::fabs(now(cells[n]) - v) < 0.5f; }, [this, n, v]() { sheetOnce(n, v); }));
			}
			if (list)
				return;
		}
		else
			menu->addChild(createMenuLabel("Value: " + says(n, now(cells[n]))));
		menu->addChild(new MenuSeparator);
		const float def = c.def;
		menu->addChild(createMenuItem("Initialize (" + says(n, def) + ")", "", [this, n, def]() { sheetOnce(n, def); }, std::fabs(now(cells[n]) - def) < 1e-6f));
	}
	void sheetElement(int element) override {
		if (element >= 0 && element != b.sel)
			ask(pushseve::AP_SELECT, element);
	}
	int sheetElementNow() const override { return b.sel; }
	const char* sheetButton(int n, int& state) override {
		(void) n, (void) state;
		return nullptr;
	}
	bool sheetPress(const char* name) override {
		const bool redo = !std::strcmp(name, "REDO");
		if (!redo && std::strcmp(name, "UNDO")) return false;
		if (auto undo = pushseve::linksDoor().undo) return undo(redo), true;
		return ask(redo ? pushseve::AP_REDO : pushseve::AP_UNDO, 0);
	}
	core::EditorLink* sheetLink() override { return page ? &scenes : nullptr; }

	// --- appcore::Does: its buttons, what the page reads ---------------------------------------
	static constexpr int kLearnt = 1000;  // from there on: a target it learnt (its slot)
	/// [[source, machine, "#colour", setting, amount, off, its number, "id" of the machine, number of the setting], ...]: the links
	/// of the window, then what it learnt.
	std::string linksSaid() const {
		json_t* all = json_array();
		const auto text = [](const char* t) {  // a name cut in the middle of a letter is no text for json_string
			json_t* j = json_string(t);
			return j ? j : json_string("a setting");
		};
		const auto add = [all, text](int s, const char* machine, uint32_t color, const char* name, float amount, bool off, int id, long long of, int target) {
			json_t* l = json_array();
			json_array_append_new(l, json_integer(s)), json_array_append_new(l, text(machine));
			json_array_append_new(l, json_string(string::f("#%06X", static_cast<unsigned>(color & 0xFFFFFFu)).c_str()));
			json_array_append_new(l, text(name)), json_array_append_new(l, json_real(std::round(amount * 1000.f) / 1000.0));
			json_array_append_new(l, json_integer(off ? 1 : 0)), json_array_append_new(l, json_integer(id));
			json_array_append_new(l, json_string(std::to_string(of).c_str())), json_array_append_new(l, json_integer(target));
			json_array_append_new(all, l);
		};
		if (pushseve::linksDoor().links) {
			int id = 0;
			for (const pushseve::LinksDoor::Link& l : pushseve::linksDoor().links())
				add(l.source, l.machine.c_str(), l.color, l.name.c_str(), l.amount, l.off, id++, l.id, l.target);
		}
		for (int slot = 0; slot < pushseve::kTargets; slot++) {
			int s = 0;
			float depth = 0.f;
			char name[24] = {};
			if (page->target(slot, s, depth, name, sizeof(name)))
				add(s, "LEARNT", 0xA8A8B0, name, depth, false, kLearnt + slot, -1, -1);
		}
		char* t = json_dumps(all, JSON_COMPACT);
		const std::string said = t ? t : "[]";
		std::free(t);
		json_decref(all);
		return said;
	}
	/// {"pas":[64 steps, -1..1],"pulse":[8],"pts":[[x, y, form], ...]}
	std::string curveSaid(int s) const {
		std::string t = "{\"pas\":[";
		for (int i = 0; i < seve::kMaxSteps; i++)
			t += string::f(i ? ",%.4g" : "%.4g", static_cast<double>(stepOf(s, i)));
		t += "],\"pulse\":[";
		for (int i = 0; i < seve::kSteps; i++)
			t += string::f(i ? ",%d" : "%d", std::max(1, static_cast<int>(b.pulses[s][i])));
		t += "],\"pts\":[";
		const seve::Curve& c = curves[s];
		for (int i = 0; i < c.n && i < seve::kCurvePoints; i++)
			t += string::f(i ? ",[%.5g,%.5g,%d]" : "[%.5g,%.5g,%d]", static_cast<double>(c.x[i]), static_cast<double>(c.y[i]), static_cast<int>(c.form[i]));
		return t + "]}";
	}
	/// A curve drawn whole: "x,y,form;x,y,form;...".
	bool drawn(int s, const char* word) {
		int n = 0;
		for (const char* p = word; *p && n < seve::kCurvePoints; n++) {
			float x = 0.f, y = 0.f;
			int form = 0;
			if (std::sscanf(p, "%f,%f,%d", &x, &y, &form) != 3)
				return false;
			ask(pushseve::AP_DRAFT, s, n, math::clamp(form, 0, static_cast<int>(seve::kCurveForms) - 1), x, y);
			p = std::strchr(p, ';');
			if (!p)
				p = "";
			else
				p++;
		}
		return n >= 2 && ask(pushseve::AP_DRAW, s, n);
	}
	bool linkSet(int id, float amount, bool cut, bool turnOff) {
		const pushseve::LinksDoor& d = pushseve::linksDoor();
		if (id >= kLearnt) {
			int s = 0;
			float depth = 0.f;
			char name[24] = {};
			if (!page->target(id - kLearnt, s, depth, name, sizeof(name)))
				return false;
			if (cut)
				page->targetOff(id - kLearnt);
			else if (!turnOff)
				page->targetTurn(id - kLearnt, amount - depth);
			return !turnOff || cut;
		}
		if (!d.links || !d.set)
			return false;
		const std::vector<pushseve::LinksDoor::Link> l = d.links();
		if (id < 0 || id >= static_cast<int>(l.size()))
			return false;
		const bool going = !cut && !turnOff && linkHeld == id;
		d.set(id, cut ? 0.f : turnOff ? l[id].amount : std::fabs(amount) < 0.005f ? 0.005f : amount, turnOff != l[id].off && !cut, going);
		linkHeld = cut || turnOff ? -1 : id;
		linksWait = 0;
		return true;
	}
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		using namespace pushseve;
		if (!page)
			return false;
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		const int s = math::clamp(n, 0, seve::kSources - 1);
		const float x = math::clamp(static_cast<float>(std::atof(word)), -1.f, 1.f);
		if (is("revs")) {  // a number a source, then: the one chosen, HOLD, the one copied, what UNDO and REDO have
			for (uint32_t r : revs)
				said += std::to_string(r) + ",";
			said += string::f("%d,%d,%d,%d,%d,%u", b.sel, b.frozen, b.copied, b.canUndo, b.canRedo, static_cast<unsigned>(linksRev));
			return true;
		}
		if (is("curve"))
			return said = curveSaid(s), true;
		if (is("links"))
			return said = linksSaid(), true;
		if (is("now")) {  // what each of the sixteen gives, -1..1, then where source n is: a step, a place of its curve (< 0: at rest)
			for (int k = 0; k < seve::kSources; k++)
				said += string::f("%.3f,", static_cast<double>(math::clamp(core::RackMod::get().seve[k].latest(), -1.f, 1.f)));
			said += string::f("%.4g", static_cast<double>(page->playsAt(s)));
			return true;
		}
		if (is("step") || is("pulse")) {  // n = source * 64 + step
			const int of = n / seve::kMaxSteps, k = n % seve::kMaxSteps;
			if (n < 0 || of >= seve::kSources)
				return false;
			touched = true;
			return is("step") ? ask(AP_STEP, of, k, 0, x) : k < seve::kSteps && ask(AP_PULSES, of, k, math::clamp(std::atoi(word), 1, seve::kMaxPulses));
		}
		if (is("fill"))  // n = source * 16 + which
			return n >= 0 && n / 16 < seve::kSources && ask(AP_FILL, n / 16, 0, n % 16);
		if (is("start"))
			return n >= 0 && n / 16 < seve::kSources && askCurve(CO_START, n / 16, n % 16);
		if (is("friends"))  // n = source * 8 + how many
			return n >= 0 && n / 8 < seve::kSources && ask(AP_FRIENDS, n / 8, 0, n % 8);
		if (is("draw"))
			return drawn(s, word);
		if (is("dice"))
			return ask(AP_ROLL, s);
		if (is("other"))
			return ask(AP_OTHER, s);
		if (is("vary"))
			return ask(AP_VARY, s, 0, 0, std::max(0.02f, b.amount));
		if (is("copy"))
			return ask(AP_COPY, s);
		if (is("paste"))
			return b.copied >= 0 && ask(AP_PASTE, s);
		if (is("clear"))
			return ask(AP_CLEAR, s);
		if (is("trig"))
			return ask(AP_TRIG, s, 0, 0, 1.f);
		if (is("hold"))
			return ask(AP_HOLD, 0);
		if (is("sync"))
			return ask(AP_SYNC, 0);
		if (is("link"))
			return linkSet(n, x, false, false);
		if (is("mute"))
			return linkSet(n, 0.f, false, true);
		if (is("cut"))
			return linkSet(n, 0.f, true, false);
		if (is("arm"))
			return linksDoor().arm && (linksDoor().arm(s, *word ? std::strtoll(word, nullptr, 10) : -1), true);
		if (is("machines"))
			return linksDoor().machines && (said = linksDoor().machines(), true);
		if (is("goals"))  // word: a machine, or "?" and what is searched
			return linksDoor().goals && (said = *word == '?' ? linksDoor().goals("", word + 1) : linksDoor().goals(word, ""), true);
		if (is("make")) {  // word: the machine, the number of its setting, by how much (0: no more)
			long long id = -1;
			int target = -1;
			float amount = 0.f;
			if (!linksDoor().make || std::sscanf(word, "%lld,%d,%f", &id, &target, &amount) != 3)
				return false;
			linksDoor().make(s, id, target, math::clamp(amount, -1.f, 1.f));
			linksWait = 0;
			return true;
		}
		return false;
	}
};

}  // namespace facade
#endif
