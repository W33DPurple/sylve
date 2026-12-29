// Ctrl+Z and Ctrl+Y: the last gesture made, wherever it was kept. A machine keeps its own (GEN, its panel, the
// Push), and apart from them the links and the settings of MOD; the window keeps the machines added and taken
// away, the sounds loaded, the knobs of PUSH CORE. The order they came in is kept here, read once a frame.
#include "Shell.hpp"
#include "../host/Host.hpp"
#include "../host/Keys.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/facades/Editor.hpp"
#include <history.hpp>
#include <algorithm>
#include <map>

using namespace rack;
using host::Item;

namespace shell {
namespace {
host::Host& H() { return host::get(); }

struct Step {  // a gesture
	int64_t id = -1;  // the machine, -1 = the window
	bool mod = false; // core::ModUndo's
	bool operator==(const Step& o) const { return id == o.id && mod == o.mod; }
};
using Steps = std::vector<Step>;
const Step kWindow{};

struct Eye {  // on a machine
	engine::Module* m = nullptr;
	WeakPtr<app::ModuleWidget> mw;  // a session opened again makes the same numbers, sometimes at the same address: another panel
	core::EditorLink* link = nullptr;  // lives as long as `mw`
	uint32_t stamp = 0, asked[2] = {};  // its Undo: the entries; the Undo and the Redo its panel was asked
	int at = 0;           // where its Undo stands (core::UndoPlace): one back when the Push took one back
	uint32_t modStamp = 0;
	int modCount = 0;
	int owed = 0, modOwed = 0;  // moves of the stamps to come that are no gesture: the answer to an Undo, a sound just loaded
	double until = 0.0;
};
std::map<int64_t, Eye> eyes;
Steps done, undone;
int index_ = 0;
const history::Action* top_ = nullptr;

bool pass(Steps& from, Steps& to, const Step& s) {
	const auto it = std::find(from.rbegin(), from.rend(), s);
	if (it == from.rend()) return false;
	from.erase(std::next(it).base());
	to.push_back(s);
	return true;
}
void drop(Steps& v) {  // the last one of the window
	const auto it = std::find(v.rbegin(), v.rend(), kWindow);
	if (it != v.rend()) v.erase(std::next(it).base());
}
void lose(Steps& v, int64_t id) {
	v.erase(std::remove_if(v.begin(), v.end(), [id](const Step& s) { return s.id == id; }), v.end());
}
void made(const Step& s) {
	undone.clear();
	if (!(s == kWindow) && std::count(done.begin(), done.end(), s) >= (s.mod ? core::ModUndo::kDeep : 16))  // what its Undo holds
		done.erase(std::find(done.begin(), done.end(), s));
	done.push_back(s);
}
const history::Action* top() {
	const auto& h = *APP->history;
	return h.actionIndex > 0 ? h.actions[h.actionIndex - 1] : nullptr;
}
int64_t moduleOf(const history::Action* a) {
	auto* m = dynamic_cast<const history::ModuleAction*>(a);
	return m ? m->moduleId : -1;
}
void quiet(int64_t id) {  // what a machine keeps while the window changes it is no gesture
	const auto it = eyes.find(id);
	if (it != eyes.end()) it->second.owed = it->second.modOwed = 1000, it->second.until = system::getTime() + 0.25;
}
}  // namespace

void undoLook() {
	if (const int w = appcore::undoWanted()) {  // the button of a page
		appcore::undoWanted() = 0;
		return undoLast(w == 2);
	}
	const double now = system::getTime();
	if (const int n = APP->history->actionIndex - index_; n || top() != top_) {
		index_ += n, top_ = top();
		for (int k = n; k < 0; k++) drop(done);  // a session opened, or taken back elsewhere
		if (n >= 0)
			for (int k = std::max(n, 1); k > 0; k--) made(kWindow);
		quiet(moduleOf(top_));
	}
	for (auto it = eyes.begin(); it != eyes.end();) {
		const Item* i = H().find(it->first);
		if (i && i->m == it->second.m && i->mw && it->second.mw.get() == i->mw) { ++it; continue; }
		lose(done, it->first), lose(undone, it->first);  // gone, its Undo with it
		it = eyes.erase(it);
	}
	for (Item& i : H().items) {
		auto* m = dynamic_cast<Instrument*>(i.m);
		if (!m) continue;
		Eye& e = eyes[i.id];
		const Step own{i.id, false}, mod{i.id, true};
		const uint32_t stamp = m->undoStamp(), modStamp = m->modUndo_.serial;
		const int at = m->play_.place.peek(m->undoStampHere() + modStamp), modCount = m->modUndo_.nUndo;
		if (!e.m) {
			e.m = i.m, e.mw = i.mw, e.stamp = stamp, e.at = at, e.modStamp = modStamp, e.modCount = modCount;
			if (auto* w = i.mw->getFirstDescendantOfType<facade::EditorWidget>()) e.link = w->cfg.link;
			if (e.link) e.asked[0] = e.link->asked[0], e.asked[1] = e.link->asked[1];
			quiet(i.id);
			continue;
		}
		if (now > e.until) e.owed = e.modOwed = 0;
		for (int redo = 0; e.link && redo < 2; redo++)
			for (; e.asked[redo] != e.link->asked[redo]; e.asked[redo]++) {
				if (!(redo ? pass(undone, done, own) : pass(done, undone, own)) && !redo) undone.push_back(own);
				e.owed++, e.until = now + 0.5;
			}
		int d = int(stamp - e.stamp);
		const bool back = at < e.at;
		e.stamp = stamp, e.at = at;
		for (; d < 0 && !done.empty() && done.back() == own; d++) done.pop_back();  // an entry dropped: its gesture moved nothing
		if (d > 0) {
			const int answer = std::min(d, e.owed);
			e.owed -= answer;
			for (d = std::min(d - answer, 16); d > 0; d--) {
				if (!back) made(own);
				else pass(done, undone, own);  // Undo on the Push
			}
		}
		d = int(modStamp - e.modStamp);
		const bool modBack = modCount < e.modCount;
		e.modStamp = modStamp, e.modCount = modCount;
		if (d > 0) {
			const int answer = std::min(d, e.modOwed);
			e.modOwed -= answer;
			for (d = std::min(d - answer, 8); d > 0; d--) {
				if (!modBack) made(mod);
				else pass(done, undone, mod);
			}
		}
		while (!e.modOwed && std::count(done.begin(), done.end(), mod) > modCount) done.erase(std::find(done.begin(), done.end(), mod));  // another set
	}
}

void undoLast(bool redo) {
	if (appcore::undoHere() && appcore::undoHere()(redo)) return;
	H().refresh();
	undoLook();
	Steps &from = redo ? undone : done, &to = redo ? done : undone;
	history::State& h = *APP->history;
	while (!from.empty()) {
		const Step s = from.back();
		if (!(s == kWindow)) {
			const size_t n = from.size();
			Item* i = H().find(s.id);
			auto* m = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
			const auto e = eyes.find(s.id);
			core::ModIn* links = m && s.mod ? m->modGesture() : nullptr;
			if (!m || e == eyes.end() || (s.mod && !links)) { from.pop_back(); continue; }
			if (links) links->appSets.push({redo ? core::ModIn::AS_REDO : core::ModIn::AS_UNDO, 0, 0.f}), e->second.modOwed++, e->second.until = system::getTime() + 0.5;
			else if (panelButton(s.id, redo ? "REDO" : "UNDO", true)) undoLook();
			else {  // a guest, no such button on its panel: as on the Push
				e->second.owed++, e->second.until = system::getTime() + 0.5;
				keys::chord(s.id, redo ? push::Button::Shift : push::Button::None, push::PushEvent::buttonPress(push::Button::Undo, true), push::PushEvent::buttonPress(push::Button::Undo, false));
			}
			if (from.size() == n) from.pop_back(), to.push_back(s);
			if (s.id != played()) H().notice((redo ? "Redo: " : "Undo: ") + i->name);
			return;
		}
		from.pop_back();
		if (redo ? !h.canRedo() : !h.canUndo()) continue;
		const history::Action* a = h.actions[redo ? h.actionIndex : h.actionIndex - 1];
		const std::string what = a->name;
		const int64_t id = moduleOf(a);
		if (redo) h.redo();
		else h.undo();
		to.push_back(kWindow);
		index_ = h.actionIndex, top_ = top();
		H().refresh();
		quiet(id);
		return H().notice((redo ? "Redo: " : "Undo: ") + what);
	}
	panelButton(played(), redo ? "REDO" : "UNDO", true);  // what the machine shown kept before
}
bool undoCan(bool redo) { return !(redo ? undone : done).empty(); }

}  // namespace shell
