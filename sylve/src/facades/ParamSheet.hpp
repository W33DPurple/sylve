#pragma once
// (app) The panel of a small machine, as the page of the window reads it (core/AppSheet.hpp): its settings, its steps, its
// buttons. In place of facade::EditorWidget, which those machines have not. The settings are the Rack params the machine
// names and the values it keeps itself (core/AppSmall.hpp): a cell each, a gesture = one entry of the window's Undo.
// UI thread. Without the app, a small machine's panel is an InstrumentPanel, as it was: SmallPanel is the one or the other.
#include "../core/InstrumentPanel.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSheet.hpp"
#include "../core/AppSmall.hpp"
#include "../core/AppSpot.hpp"
#include "AppLinks.hpp"

#include <history.hpp>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <vector>

namespace facade {
struct ParamSheet : InstrumentPanel, appcore::Sheet, appcore::Steps, appcore::Does {
	using InstrumentPanel::InstrumentPanel;

	/// What a button of the page asks: the machine's own panel says which it knows.
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		(void) verb, (void) word, (void) n, (void) said;
		return false;
	}
	/// A button of the machine, done on its audio thread (appcore::Small::smallAsk, EA_ACTION).
	bool smallDo(int what, int arg = 0) {
		sheetMake();
		return mine && mine->editor.act(what, arg);
	}

	// --- the settings ---------------------------------------------------------------------
	struct Cell {
		std::string key;
		const appcore::SmallParam* p = nullptr;
		const appcore::SmallOwn* o = nullptr;
		int ref = 0, element = 0;  // the param; the ref of the machine's own value
	};
	std::vector<Cell> cells;
	appcore::Small* mine = nullptr;
	int sheetOn = 0;  // the element shown

	/// A value the machine keeps itself, set back: it is asked as the page asked it.
	struct OwnChange : history::ModuleAction {
		int ref = 0;
		float from = 0.f, to = 0.f;
		void put(float v) const {
			if (auto* s = dynamic_cast<appcore::Small*>(APP->engine->getModule(moduleId)))
				s->editor.set(ref, v, -1);
		}
		void undo() override { put(from); }
		void redo() override { put(to); }
	};

	void sheetMake() {
		if (mine || !module)
			return;
		mine = dynamic_cast<appcore::Small*>(module);
		if (!mine)
			return;
		const auto add = [this](const char* key, int count, int ref, const appcore::SmallParam* p, const appcore::SmallOwn* o) {
			for (int e = 0; e < count; e++) {
				Cell c;
				c.key = key;
				const size_t at = c.key.find('#');
				if (at != std::string::npos)
					c.key.replace(at, 1, std::to_string(e + 1));
				c.p = p, c.o = o, c.ref = ref + e, c.element = e;
				cells.push_back(c);
			}
		};
		int n = 0;
		const appcore::SmallParam* p = mine->smallParams(n);
		for (int k = 0; k < n; k++)
			add(p[k].key, p[k].count, p[k].param, p + k, nullptr);
		const appcore::SmallOwn* o = mine->smallOwns(n);
		for (int k = 0; k < n; k++)
			add(o[k].key, o[k].count, k * appcore::Small::kWide, nullptr, o + k);
	}
	bool sheetHas(int n) const { return n >= 0 && n < static_cast<int>(cells.size()); }
	engine::ParamQuantity* quantity(const Cell& c) const { return module->paramQuantities[c.ref]; }
	static bool notched(engine::ParamQuantity* q) { return q->snapEnabled || dynamic_cast<engine::SwitchQuantity*>(q); }
	float sheetNow(int n) const {
		const Cell& c = cells[n];
		return c.p ? quantity(c)->getValue() : mine->editor.shown(c.ref);
	}
	int sheetCount(uint32_t& key) override {
		sheetMake();
		key = 1;  // always the same table
		return static_cast<int>(cells.size());
	}
	void sheetCell(int n, appcore::SheetCell& out) override {
		if (!sheetHas(n))
			return;
		const Cell& c = cells[n];
		out.key = c.key.c_str();
		out.enc = n % 8, out.element = c.element;
		std::snprintf(out.page, sizeof(out.page), "%s", spec.title);
		if (c.o) {
			out.name = c.o->name;
			out.min = c.o->min, out.max = c.o->max, out.def = c.o->def, out.stepped = c.o->stepped();
			return;
		}
		engine::ParamQuantity* q = quantity(c);
		out.name = q->name.c_str();
		out.min = q->minValue, out.max = q->maxValue, out.def = q->defaultValue, out.stepped = notched(q);
	}
	int sheetValue(int n, float& v, float& played) override {
		v = played = sheetHas(n) ? sheetNow(n) : 0.f;
		return 0;
	}
	struct Moved {
		int n;
		float from, to;
	};
	std::vector<Moved> moved;  // the gesture going on
	void sheetSet(int n, float v, bool first) override {
		if (!sheetHas(n) || !std::isfinite(v))
			return;
		if (first)
			sheetEnd();
		const Cell& c = cells[n];
		const float was = sheetNow(n);
		size_t k = 0;
		while (k < moved.size() && moved[k].n != n)
			k++;
		if (k == moved.size())
			moved.push_back({n, was, was});
		if (c.p) {
			engine::ParamQuantity* q = quantity(c);
			v = math::clamp(v, q->minValue, q->maxValue);
			if (notched(q))
				v = std::round(v);
			if (v != was && inst && inst->appParamTargets()) {  // LEARN takes it, the arrangement keeps it
				AppLinks& a = AppLinks::get();
				a.turned = c.ref, a.turns++;
				if (a.touch)
					a.touch(module->id, c.ref, was);
			}
			q->setValue(v);
		}
		else {
			v = math::clamp(v, c.o->min, c.o->max);
			mine->editor.set(c.ref, c.o->stepped() ? std::round(v) : v, -1);
		}
		moved[k].to = v;
	}
	void sheetEnd() override {
		std::vector<Moved> did;
		did.swap(moved);
		std::vector<history::Action*> entries;
		for (const Moved& m : did) {
			if (m.from == m.to)
				continue;
			const Cell& c = cells[m.n];
			if (c.p) {
				auto* h = new history::ParamChange;
				h->name = "change " + quantity(c)->name;
				h->moduleId = module->id, h->paramId = c.ref;
				h->oldValue = m.from, h->newValue = m.to;
				entries.push_back(h);
			}
			else {
				auto* h = new OwnChange;
				h->name = std::string("change ") + c.o->name;
				h->moduleId = module->id, h->ref = c.ref + mine->undoPlace(c.ref / appcore::Small::kWide);
				h->from = m.from, h->to = m.to;
				entries.push_back(h);
			}
		}
		if (entries.empty())
			return;
		if (entries.size() == 1)
			return APP->history->push(entries[0]);
		auto* all = new history::ComplexAction;
		all->name = entries[0]->name;
		for (history::Action* h : entries)
			all->push(h);
		APP->history->push(all);
	}
	std::string sheetSays(int n, float v) const {
		const Cell& c = cells[n];
		if (c.o) {
			if (c.o->words)
				return c.o->words[math::clamp(static_cast<int>(std::lround(v - c.o->min)), 0, static_cast<int>(std::lround(c.o->max - c.o->min)))];
			return string::f(c.o->format, v * c.o->scale);
		}
		engine::ParamQuantity* q = quantity(c);
		if (c.p->says) {
			char text[32] = {};
			c.p->says(v, text, sizeof(text));
			return text;
		}
		if (c.p->format)
			return string::f(c.p->format, (c.p->of ? c.p->of(v) : v) * c.p->scale);
		if (auto* s = dynamic_cast<engine::SwitchQuantity*>(q)) {
			const int i = static_cast<int>(std::lround(v - q->minValue));
			if (i >= 0 && i < static_cast<int>(s->labels.size()))
				return s->labels[i];
		}
		if (std::fabs(v - q->getValue()) < 1e-6f)
			return q->getDisplayValueString() + q->getUnit();
		float d = v;  // another value than its own: as ParamQuantity::getDisplayValue() makes it
		if (q->displayBase < 0.f)
			d = std::log(d) / std::log(-q->displayBase);
		else if (q->displayBase > 0.f)
			d = std::pow(q->displayBase, d);
		return string::f("%.*g", q->displayPrecision, math::normalizeZero(d * q->displayMultiplier + q->displayOffset)) + q->getUnit();
	}
	void sheetWords(int n, float v, char* out, size_t size) override {
		if (size)
			std::snprintf(out, size, "%s", sheetHas(n) ? sheetSays(n, v).c_str() : "");
	}
	void sheetUnlock(int n) override { (void) n; }  // no step of theirs keeps a setting
	void sheetOnce(int n, float v) { sheetSet(n, v, true), sheetEnd(); }
	void sheetMenu(int n, bool list) override {
		if (!sheetHas(n))
			return;
		appcore::SheetCell c;
		sheetCell(n, c);
		const int places = c.stepped ? static_cast<int>(std::lround(c.max - c.min)) + 1 : 0;
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(c.name));
		if (places > 1 && places <= 32) {
			for (int k = 0; k < places; k++) {
				const float v = c.min + static_cast<float>(k);
				menu->addChild(createCheckMenuItem(sheetSays(n, v), "", [this, n, v]() { return std::fabs(sheetNow(n) - v) < 0.5f; }, [this, n, v]() { sheetOnce(n, v); }));
			}
			if (list)
				return;
		}
		else {
			menu->addChild(createMenuLabel("Value: " + sheetSays(n, sheetNow(n))));
			menu->addChild(createMenuLabel("Type a value (" + sheetSays(n, c.min) + " .. " + sheetSays(n, c.max) + "), Enter:"));
			auto* field = new appcore::WordField;
			field->box.size.x = 120.f;
			field->most = 12, field->caps = false;
			field->text = sheetSays(n, sheetNow(n));
			field->why = createMenuLabel("");
			field->done = [this, n](const std::string& s) { return sheetTyped(n, s); };
			menu->addChild(field), menu->addChild(field->why);
		}
		menu->addChild(new MenuSeparator);
		const float def = c.def;
		if (cells[n].p && inst && inst->appParamTargets() && AppLinks::get().learn) {
			const int64_t id = module->id;
			const int param = cells[n].ref;
			menu->addChild(createMenuItem("Learn a MIDI knob", "", [id, param]() { AppLinks::get().learn(id, param); }));
		}
		menu->addChild(createMenuItem("Initialize (" + sheetSays(n, def) + ")", "", [this, n, def]() { sheetOnce(n, def); }, std::fabs(sheetNow(n) - def) < 1e-6f));
	}
	/// A number typed, in the units it says. "" = done, else what is wrong.
	std::string sheetTyped(int n, const std::string& s) {
		char* end = nullptr;
		double d = std::strtod(s.c_str(), &end);
		if (end == s.c_str())
			return "A number";
		const Cell& c = cells[n];
		const float scale = c.o ? c.o->scale : c.p->format ? c.p->scale : 0.f;
		if (c.p && c.p->format && c.p->of) {  // looked for
			const engine::ParamQuantity* q = quantity(c);
			float lo = q->minValue, hi = q->maxValue;
			for (int k = 0; k < 40; k++) {
				const float mid = 0.5f * (lo + hi);
				(c.p->of(mid) * scale < d ? lo : hi) = mid;
			}
			d = hi;
		}
		else if (scale != 0.f)
			d /= scale;
		else {
			const engine::ParamQuantity* q = quantity(c);
			d = q->displayMultiplier != 0.f ? (d - q->displayOffset) / q->displayMultiplier : d;
			if (q->displayBase < 0.f)
				d = std::pow(-q->displayBase, d);
			else if (q->displayBase > 0.f)
				d = std::log(d) / std::log(q->displayBase);
		}
		if (!std::isfinite(d))
			return "Out of its range";
		sheetOnce(n, static_cast<float>(d));
		return "";
	}
	void sheetElement(int element) override { sheetOn = element < 0 ? 0 : element; }
	int sheetElementNow() const override { return sheetOn; }
	const char* sheetButton(int n, int& state) override {
		(void) n, (void) state;
		return nullptr;
	}
	bool sheetPress(const char* name) override {
		const bool redo = !std::strcmp(name, "REDO");
		if (!redo && std::strcmp(name, "UNDO"))
			return false;
		appcore::undoWanted() = redo ? 2 : 1;  // the last gesture, on this machine or in the window, as Ctrl + Z
		return true;
	}
	core::EditorLink* sheetLink() override {
		sheetMake();
		return mine ? &mine->editor : nullptr;
	}

	// --- the steps: the board of the machine (core/AppSteps.hpp), as facade::EditorWidget reads it --------------
	std::deque<core::EditAsk> stepAsks;  // those the queue had no room for yet
	int stepGesture = -1;
	appcore::StepsBoard* board() {
		core::EditorLink* l = sheetLink();
		return l && l->steps.ready() ? &l->steps : nullptr;
	}
	int lineOf(const char* line) {
		const appcore::StepsBoard* b = board();
		return b ? b->line(line) : -1;
	}
	void sendStep(int op, int line, int step, int word, float v) {
		core::EditAsk e;
		e.op = static_cast<uint8_t>(op);
		e.element = static_cast<int8_t>(line);
		e.a = static_cast<int16_t>(word);
		e.b = step, e.v = v, e.gesture = stepGesture;
		mine->editor.steps.sent += op == core::EA_STEP;
		stepAsks.push_back(e);
		flushSteps();
	}
	void flushSteps() {
		while (!stepAsks.empty() && mine->editor.ask(stepAsks.front()))
			stepAsks.pop_front();
	}
	const char* stepsLine(int n) override {
		const appcore::StepsBoard* b = board();
		return b && n >= 0 && n < b->lines ? b->names[n] : nullptr;
	}
	uint32_t stepsKey(const char* line) override {
		const int ln = lineOf(line);
		if (ln < 0)
			return 0;
		appcore::StepsBoard& b = *board();
		flushSteps();
		b.want();
		return b.up.load(std::memory_order_acquire) && b.done.load(std::memory_order_acquire) == b.sent ? b.rev[ln].load(std::memory_order_acquire) : 0;
	}
	void stepsRead(const char* line, std::vector<std::string>& json, int& length) override {
		const int ln = lineOf(line);
		json.clear();
		if (ln < 0)
			return;
		const appcore::StepsBoard& b = *board();
		length = b.length[ln].load(std::memory_order_relaxed);
		json.reserve(b.kSteps);
		for (int s = 0; s < b.kSteps; s++) {
			std::string t = "{";
			for (int w = 0; w < b.count; w++) {  // (no list among their words)
				const int v = b.at(ln, s, w);
				t += string::f(w ? ",\"%s\":" : "\"%s\":", b.words[w].name);
				t += v == appcore::kNoWord ? std::string("null") : string::f("%g", static_cast<double>(v) * static_cast<double>(b.words[w].unit));
			}
			json.push_back(t + "}");
		}
	}
	int stepsPlaying(const char* line) override {
		const int ln = lineOf(line);
		return ln < 0 ? -1 : board()->playing[ln].load(std::memory_order_relaxed);
	}
	std::string stepsTitle(const char* line, int& flags) override {
		const int ln = lineOf(line);
		flags = ln < 0 ? 0 : board()->flags[ln].load(std::memory_order_relaxed);
		std::string t;
		for (uint64_t n = ln < 0 ? 0 : board()->title[ln].load(std::memory_order_relaxed); n; n >>= 8)
			t += static_cast<char>(n & 0xFF);
		return t;
	}
	int stepsNote(const char* line) override {
		const int ln = lineOf(line);
		return ln < 0 ? -1 : board()->root[ln].load(std::memory_order_relaxed);
	}
	void stepsWrite(const char* line, int step, const std::string& json, bool first) override {
		const int ln = lineOf(line);
		if (ln < 0 || step < 0 || step >= appcore::StepsBoard::kSteps)
			return;
		const appcore::StepsBoard& b = *board();
		if (first || stepGesture < 0)
			stepGesture = core::kEditGestureBase + (++stepSerial & 0xFFFF);
		json_error_t bad;
		json_t* o = json_loads(json.c_str(), 0, &bad);
		if (!o)
			return;
		if (json_t* x = json_object_get(o, "x"); x && json_number_value(x) != 0.0)
			sendStep(core::EA_STEP, ln, step, appcore::kStepClear, 1.f);
		if (json_t* c = json_object_get(o, "cp"); json_is_number(c))
			sendStep(core::EA_STEP, ln, step, appcore::kStepCopy, static_cast<float>(json_number_value(c)));
		if (json_object_get(o, "end"))
			sendStep(core::EA_STEP, ln, step, appcore::kStepEnd, 1.f);
		for (const char* w : {"mute", "solo"})
			if (json_t* c = json_object_get(o, w))
				sendStep(core::EA_STEP, ln, step, *w == 'm' ? appcore::kLineMute : appcore::kLineSolo, json_number_value(c) != 0.0 ? 1.f : 0.f);
		const char* key;
		json_t* v;
		json_object_foreach (o, key, v) {
			const int w = b.word(key);
			if (w < 0 || json_is_array(v))
				continue;
			const double n = (json_is_true(v) ? 1.0 : json_number_value(v)) / static_cast<double>(b.words[w].unit);
			sendStep(core::EA_STEP, ln, step, w, json_is_null(v) ? static_cast<float>(appcore::kNoWord) : static_cast<float>(std::lround(math::clamp(static_cast<float>(n), -32767.f, 32767.f))));
		}
		json_decref(o);
	}
	int stepSerial = 0;
	void stepsLock(const char* line, int step) override { (void) line, (void) step; }  // no step of theirs keeps a setting
	bool stepsDo(const char* what, int arg) override {
		const appcore::StepsBoard* b = board();
		const int h = b ? b->headOf(what) : -1;
		if (h < 0)
			return false;
		sendStep(core::EA_HEAD, 0, arg, h, 0.f);
		return true;
	}
	int stepsState(const char* what) override {
		const appcore::StepsBoard* b = board();
		const int h = b ? b->headOf(what) : -1;
		return h < 0 ? -1 : b->head[h].load(std::memory_order_relaxed);
	}
};
}  // namespace facade
using SmallPanel = facade::ParamSheet;
#else
using SmallPanel = InstrumentPanel;
#endif
