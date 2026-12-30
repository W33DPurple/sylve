#include "Shell.hpp"
#include "Kit.hpp"
#include "MenuLook.hpp"
#include "Share.hpp"
#include "../host/Control.hpp"
#include "../host/Feedback.hpp"
#include "../host/Host.hpp"
#include "../host/Keys.hpp"
#include "../host/StaticPlugin.hpp"
#include "../host/Version.hpp"
#include "../../src/core/AppHelp.hpp"
#include "../../src/core/AppSpot.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/core/Meter.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/VirtualPush.hpp"
#include "../../src/push/PushLink.hpp"
#include "../../src/theory/Theory.hpp"
#include "../../src/push/Push23.hpp"
#include "../../src/facades/AppLinks.hpp"
#include <app/RackScrollWidget.hpp>
#include <app/RailWidget.hpp>
#include <patch.hpp>
#include <osdialog.h>

using namespace rack;
using namespace kit;
using host::Host;
using host::Item;

namespace shell {
static constexpr float kTop = 54.f, kSide = 236.f, kDeck = 262.f, kTabs = 34.f, kFoot = 24.f;
static Host& H() { return host::get(); }
static core::Transport& T() { return core::Registry::get().transport; }

struct Root;
static Root* root = nullptr;
static int64_t chosen = -1;
static int deck = 0;
static bool mixSide = false;  // MIXER: the channel chosen, opened beside the faders
static int mixBus = -1;       // in its place, a bus of the sends (0 = A)
static constexpr uint32_t kDips = 0xFF7A3C;  // what a duck takes, as in LINKS
static bool rackMode = false, fit = true;
static int cursorWant = 0;
void cursor(int shape) { cursorWant = shape; }
void refit() { fit = true; }
/// How high the deck is: as it was dragged, or as it comes; the panel keeps some room.
static bool sizing = false;
static constexpr float kAround = 8.f;  // the room around a panel, in its own units (24 before the 28/12)
/// (28/12) MIXER as it comes: a window too low for a whole page as wide as the stage takes it from the faders, down
/// to 200. By the old panels, the one counted is RACINE's (1080), so that the deck does not move from a machine to another.
static float mixerComes(float w, float h) {
	const float need = H().panels ? (RACK_GRID_HEIGHT + 2 * kAround) * (w - kSide) / (1080.f + 2 * kAround) : kPageLow * (w - kSide) / kPageWide;
	return math::clamp(h - kTop - 30.f - kFoot - need, 200.f, kDeck);
}
/// The lowest the page open can be; lower, it is folded.
static float deckLeast(int page) { return page == 6 ? 200.f : page == 0 ? (mixSide ? 230.f : 170.f) : kDeck; }
static float deckHigh(float h) {
	if (deck < 0) return kTabs;
	const float own = deck == 6 ? H().notesHeight : H().deckHeight, comes = deck == 6 ? math::clamp(0.36f * h, 330.f, 520.f) : deck == 0 ? mixerComes(APP->scene->box.size.x, h) : kDeck;
	const float least = deckLeast(deck);
	return std::round(math::clamp(own > 0.f ? own : comes, least, std::max(least, h - kTop - kFoot - 190.f)));
}

static Item* cur() { return H().find(chosen); }
static float param(int id) { return H().core && id >= 0 ? H().core->m->params[id].getValue() : 0.f; }
static void turnParam(int id, float v, uint64_t gesture = 0) {
	if (H().core) appcore::turnMix(H().core->m, id, v, gesture);
}
static void turnTempo(float v, uint64_t gesture = 0) {
	turnParam(appcore::coreParams().bpm, v, gesture);
}
static float pct(float v) { return v * 100.f; }
static bool noCard() { return H().audio && !H().audio->device; }
static ui::Menu* menuHere() {
	ui::Menu* m = createMenu();
	return m;
}
/// A machine is in SOLO.
static bool soloed() {
	for (const Item& i : H().items) if (i.ch.solo >= 0 && param(i.ch.solo) > 0.5f) return true;
	return false;
}
/// (voies) It is silent: its own mute, or the one of the channel it shares. M: it alone; heard again, its channel too.
static bool mutedNow(const Item& i) { return i.ch.mute >= 0 && (param(i.ch.mute) > 0.5f || param(i.ch.whole) > 0.5f); }
static void turnMute(const Item& i) {
	const bool on = mutedNow(i);
	const auto gesture = appcore::nextMixGesture();
	turnParam(i.ch.mute, on ? 0.f : 1.f, gesture);
	if (on && i.ch.whole != i.ch.mute && param(i.ch.whole) > 0.5f) turnParam(i.ch.whole, 0.f, gesture);
}
static const bool channelMenuOn = (appcore::channelMenu() = channelMenuOf, true);
static void toggleRec() {
	auto* r = H().rec;
	if (r->state() == appeng::Recorder::IDLE) H().record();
	else r->stop();
}
/// What played, saved afterwards.
static void rewindMenu(ui::Menu* m) {
	const int n = H().rewind->bars();
	const double s = H().rewind->seconds();
	m->addChild(createMenuLabel("Keep what was just played"));
	for (int k : {2, 4, 8, 16, 32, 64})
		if (k <= n) m->addChild(createMenuItem(string::f("The last %d bars", k), "", [k] { H().rewindSave(k, 0.0); }));
	for (int k : {30, 60, 120, 300, 600, 900})
		if (k < s) m->addChild(createMenuItem(k < 60 ? string::f("The last %d seconds", k) : k == 60 ? std::string("The last minute") : string::f("The last %d minutes", k / 60), "", [k] { H().rewindSave(0, k); }));
	m->addChild(createMenuItem(string::f("Everything kept (%d:%02d)", int(s) / 60, int(s) % 60), "", [s] { H().rewindSave(0, s); }, s < 1.0));
}
// --- the strip of a channel (core/AppBridge.hpp): turned here, one entry of Ctrl+Z a gesture
struct StripTurn : history::Action {
	int ch = 0, set = 0;
	float was[clairiere::kMouseSets], now[clairiere::kMouseSets];
	void read(float* t) const {
		for (int k = 0; k < clairiere::kMouseSets; k++) t[k] = H().core ? appcore::stripPlace(H().core->m, ch, k) : 0.f;
	}
	void back(const float* to, const float* from) {
		for (int k = 0; H().core && k < clairiere::kMouseSets; k++)
			if (to[k] != from[k]) appcore::stripPut(H().core->m, ch, k, to[k], true);
	}
	void undo() override { back(was, now); }
	void redo() override { back(now, was); }
};
static StripTurn* stripTurned = nullptr;  // the gesture that goes on: only while it is the last one of the window
static double stripTurnedAt = 0.0;
static StripTurn* stripGoesOn() {
	history::State& h = *APP->history;
	if (!stripTurned || h.actionIndex <= 0 || h.actions[h.actionIndex - 1] != stripTurned || system::getTime() - stripTurnedAt >= 0.7) return stripTurned = nullptr;
	return stripTurned = dynamic_cast<StripTurn*>(h.actions[h.actionIndex - 1]);  // (another one may have come at its address)
}
/// Once a frame: Core answers a moment after it is asked.
static void stripLook() {
	history::State& h = *APP->history;
	if (stripTurned && h.actionIndex > 0 && h.actions[h.actionIndex - 1] == stripTurned)
		if (auto* t = dynamic_cast<StripTurn*>(h.actions[h.actionIndex - 1])) t->read(t->now);
	stripGoesOn();
}
static void turnStrip(int ch, int set, float place) {
	if (!H().core) return;
	StripTurn* t = stripGoesOn();
	if (!t || t->ch != ch || t->set != set) {
		t = new StripTurn;
		t->ch = ch, t->set = set, t->name = "turn the mixer";
		t->read(t->was), t->read(t->now);
		APP->history->push(t);
		stripTurned = t;
	}
	stripTurnedAt = system::getTime();
	appcore::stripPut(H().core->m, ch, set, place);
}
/// A setting of the insert of a channel (k = -2: its MIX), taken back the same way as long as the effect is there.
struct InsertTurn : history::Action {
	int ch = 0, k = 0;
	std::string fx;
	float was = 0.f, now = 0.f;
	void put(float v) const { if (H().core && appcore::insertName(H().core->m, ch) == fx) appcore::insertPut(H().core->m, ch, k, v); }
	void undo() override { put(was); }
	void redo() override { put(now); }
};
static void turnInsert(int ch, int k, float place) {
	if (!H().core) return;
	static const history::Action* last = nullptr;
	static double at = 0.0;
	const double t = system::getTime();
	const std::string fx = appcore::insertName(H().core->m, ch);
	history::State& h = *APP->history;
	auto* a = h.actionIndex > 0 && h.actions[h.actionIndex - 1] == last ? dynamic_cast<InsertTurn*>(h.actions[h.actionIndex - 1]) : nullptr;
	if (!a || a->ch != ch || a->k != k || a->fx != fx || t - at > 0.7) {
		a = new InsertTurn;
		a->ch = ch, a->k = k, a->fx = fx, a->name = "turn an insert", a->was = appcore::insertKnob(H().core->m, ch, k).place;
		h.push(a), last = a;
	}
	at = t, a->now = place;
	appcore::insertPut(H().core->m, ch, k, place);
}
/// A bus of the sends: a setting (1 to 7) or its type (0), taken back the same way as long as it is that type.
struct BusTurn : history::Action {
	int bus = 0, k = 0, type = 0;
	float was = 0.f, now = 0.f;
	void put(float v) const { if (H().core && (!k || core::busesLink().type(bus) == type)) appcore::busPut(H().core->m, bus, k, v); }
	void undo() override { put(was); }
	void redo() override { put(now); }
};
static void turnBus(int bus, int k, float place) {
	if (!H().core) return;
	static const history::Action* last = nullptr;
	static double at = 0.0;
	const double t = system::getTime();
	const int type = core::busesLink().type(bus);
	history::State& h = *APP->history;
	auto* a = k && h.actionIndex > 0 && h.actions[h.actionIndex - 1] == last ? dynamic_cast<BusTurn*>(h.actions[h.actionIndex - 1]) : nullptr;
	if (!a || a->bus != bus || a->k != k || a->type != type || t - at > 0.7) {
		a = new BusTurn;
		a->bus = bus, a->k = k, a->type = type, a->name = k ? "turn a bus" : "change a bus", a->was = k ? appcore::busKnob(H().core->m, bus, k).place : float(type);
		h.push(a), last = a;
	}
	at = t, a->now = place;
	appcore::busPut(H().core->m, bus, k, place);
}
void busTurn(int bus, int k, float place) { turnBus(bus, k, place); }
/// The key of the rack's ducks: its position; that of a machine (FORÊT = its kick).
static int keyNow() { return H().core ? int(std::lround(appcore::stripPlace(H().core->m, 0, clairiere::ST_KEY) * (clairiere::kKeyPositions - 1))) : 0; }
static int keyOf(const Item& i) { return i.m->model->slug == "Foret" ? 0 : clairiere::keyPosition(i.ch.index); }
static std::string onChannel(int position) {  // the machine at that position of UNDER or KEY
	for (Item& i : H().items)
		if (i.ch.index >= 0 && clairiere::keyPosition(i.ch.index) == position) return i.name;
	return string::f("Channel %d", position < 9 ? position : position - 1);
}

void machineMenu(int64_t id) {
	Item* i = H().find(id);
	if (Item& v = H().seve; !i && v.mw && v.id == id) {  // SÈVE, on its page: what stands for it
		ui::Menu* m = menuHere();
		m->addChild(createMenuLabel(v.name));
		m->addChild(createMenuItem("Help, with examples to try", "H", [] { help(true); }));
		m->addChild(createMenuItem("The old panels in place of the pages", CHECKMARK(H().panels), [] { H().panels = !H().panels; }));
		m->addChild(createMenuItem("All the machine's settings…", "", [] { if (H().seve.mw) H().seve.mw->createContextMenu(); }));
		m->addChild(createMenuItem("Back to the factory settings", "", [] { if (H().seve.mw) H().seve.mw->resetAction(); }));
		return;
	}
	if (!i) return;
	ui::Menu* m = menuHere();
	m->addChild(createMenuLabel(i->name));
	m->addChild(createMenuItem("Help, with examples to try", "H", [=] { select(id), help(true); }));
	if (i->ch.index >= 0) {
		const int key = keyOf(*i);
		m->addChild(createMenuItem("Every duck listens to it", CHECKMARK(keyNow() == key), [=] { turnStrip(0, clairiere::ST_KEY, key / float(clairiere::kKeyPositions - 1)); }));
	}
	machineMore(m, id);
	channelItem(m, id);
	if (!i->core) m->addChild(createSubmenuItem("Its place in the list", "", [=](ui::Menu* s) {
		std::vector<int64_t> v;
		for (const Item& k : H().items) if (!k.core) v.push_back(k.id);
		const int n = int(v.size()), at = int(std::find(v.begin(), v.end(), id) - v.begin());
		s->addChild(createMenuLabel("Or drag it there"));
		s->addChild(createMenuItem("Up", "", [=] { H().carry(id, v[at - 1]); }, at < 1 || at >= n));
		s->addChild(createMenuItem("Down", "", [=] { H().carry(id, at + 2 < n ? v[at + 2] : -1); }, at + 1 >= n));
		s->addChild(createMenuItem("First", "", [=] { H().carry(id, v[0]); }, at < 1 || at >= n));
		s->addChild(createMenuItem("Last", "", [=] { H().carry(id, -1); }, at + 1 >= n));
	}));
	if (!i->core) m->addChild(createMenuItem("Silence it now: held notes, echoes and reverbs", "", [=] { panic(id); }));
	m->addChild(createMenuItem("Record this machine only", "", [=] { H().recordOnly(id); }, H().rec->state() != appeng::Recorder::IDLE || !(i->sounds || i->core)));
	m->addChild(createMenuItem("Arm for recording", CHECKMARK(H().armed.count(id)), [=] {
		if (!H().armed.erase(id)) H().armed.insert(id);
	}));
	if (H().takes(*i, "Turing") || H().takes(*i, "Knobs")) {
		const bool all = H().takes(*i, "Turing");
		m->addChild(createSubmenuItem("Add a guest", "", [=](ui::Menu* s) {
			for (const char* g : {"Turing", "Chords", "Keys", "Steps", "Chance", "Grain", "Keybed", "Knobs"}) {
				if (!all && std::string(g) != "Knobs") continue;
				const std::string slug = g;
				s->addChild(createMenuItem(host::label(plugin::getModel("PushRack", slug)), host::about(slug) + std::string("Guest: ").size(), [=] {
					if (engine::Module* k = H().addGuest(slug, id)) H().refresh(), select(k->id);
				}));
			}
		}));
	}
	if (i->sounds && !i->core) {
		if (H().ice(id)) m->addChild(createMenuItem("Unfreeze", "G", [=] { H().thaw(id); }));
		else m->addChild(createSubmenuItem("Freeze: its sound in a loop, almost no CPU", "", [=](ui::Menu* s) {
			for (int k : {1, 2, 4, 8, 16}) s->addChild(createMenuItem(string::f("%d bar%s", k, k > 1 ? "s" : ""), k == 4 ? "G" : "", [=] { H().freeze(id, k); }));
		}));
	}
	m->addChild(createMenuItem("Keep this sound", "", [=] { if (Item* k = H().find(id)) H().saveSound(*k, ""); }));
	m->addChild(new ui::MenuSeparator);
	m->addChild(createMenuItem("The old panels in place of the pages", CHECKMARK(H().panels), [] { H().panels = !H().panels; }));
	m->addChild(createMenuItem("All the machine's settings…", "", [=] {
		if (Item* k = H().find(id)) k->mw->createContextMenu();
	}));
	m->addChild(createMenuItem("Back to the factory settings", "", [=] { if (Item* k = H().find(id)) k->mw->resetAction(); }));
	if (!i->core) m->addChild(createMenuItem("Duplicate", "", [=] { if (Item* k = H().find(id)) k->mw->cloneAction(false); }));
	m->addChild(createMenuItem(i->m->isBypassed() ? "Switch back on" : "Switch off (no longer computes)", "", [=] {
		H().toggle(id);
	}));
	m->addChild(new ui::MenuSeparator);
	m->addChild(createMenuItem("Remove the machine", "", [=] { H().remove(id); }));
}

// ------------------------------------------------------------- the machines

/// A card of the list carried to another place: further than a click.
struct CardHeld {
	int64_t id = -1, before = -1;  // it goes before that one, -1 = the last
	Vec from;                      // where the button went down
	bool on = false, over = false; // carried; over the list
	float line = 0.f;              // where it would go, in the list
};
static CardHeld cardHeld;
struct Card : widget::OpaqueWidget, appcore::Spots {
	int64_t id = -1;
	bool hover = false, grab = false;
	/// "RACINE", "RACINE M", "RACINE S".
	bool spot(const char* word, Rect& out) override {
		Item* i = H().find(id);
		if (!i) return false;
		if (same(word, i->name.c_str())) return place(this, Rect(Vec(30, 6), Vec(90, 24)), out);
		for (int k : {0, 1}) if (same(word, (i->name + (k ? " S" : " M")).c_str())) return place(this, key(k), out);
		return false;
	}
	void onEnter(const EnterEvent&) override { hover = true; }
	void onLeave(const LeaveEvent&) override { hover = false; }
	Rect key(int k) const { return Rect(Vec(box.size.x - 26.f * (3 - k) - 4.f, 7), Vec(22, 20)); }
	void onDragStart(const DragStartEvent& e) override {
		if (!grab || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		cardHeld = CardHeld();
		cardHeld.id = id, cardHeld.from = APP->scene->mousePos;
	}
	void onDragMove(const DragMoveEvent&) override {
		if (cardHeld.id < 0) return;
		cardHeld.on = cardHeld.on || APP->scene->mousePos.minus(cardHeld.from).norm() > 7.f;
		if (cardHeld.on) shell::cursor(1);
	}
	void onDragEnd(const DragEndEvent&) override {
		const CardHeld c = cardHeld;
		cardHeld = CardHeld(), grab = false;
		if (c.id >= 0 && c.on && c.over) H().carry(c.id, c.before);
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS) return;
		grab = false;
		Item* i = H().find(id);
		if (!i) return;
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) return machineMenu(id);
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (key(0).contains(e.pos) && i->ch.mute >= 0) return turnMute(*i);
		if (key(1).contains(e.pos) && i->ch.solo >= 0) return turnParam(i->ch.solo, param(i->ch.solo) > 0.5f ? 0.f : 1.f, appcore::nextMixGesture());
		if (key(2).contains(e.pos) && (i->sounds || i->core)) {
			if (!H().armed.erase(id)) H().armed.insert(id);
			return;
		}
		grab = !i->core;
		select(id);
	}
	void draw(const DrawArgs& a) override {
		Item* i = H().find(id);
		if (!i) return;
		const bool on = id == chosen;
		kit::box(a.vg, box.zeroPos(), hex(on ? kHover : hover ? kRaised : kPanel), 7.f);
		if (on) kit::box(a.vg, Rect(Vec(0, 6), Vec(3, box.size.y - 12)), i->color, 1.5f);
		const bool off = i->m->isBypassed();
		const appeng::Frozen* ice = H().ice(id);
		const bool cut = i->ch.mute >= 0 && (mutedNow(*i) || (soloed() && param(i->ch.solo) < 0.5f));  // it plays on, nobody hears it
		nvgBeginPath(a.vg);
		nvgCircle(a.vg, 19, 17, 6.f);
		nvgStrokeWidth(a.vg, 2.2f);
		nvgStrokeColor(a.vg, alpha(i->color, off ? 0.3f : 1.f));
		nvgStroke(a.vg);
		text(a.vg, 33, 17.5f, i->name, 16.f, alpha(hex(kText), off ? 0.4f : cut ? 0.55f : 1.f), NVG_ALIGN_LEFT, on, 116.f);
		appeng::Slot* s = appeng::slotOf(i->m);
		const float load = s ? s->load.load() : 0.f;
		// the level, then the share of a core
		const float w = box.size.x - 64.f;
		if (i->aux && !i->sounds)
			text(a.vg, 33, 37, i->guestOf.empty() ? "alone: attach it to a machine" : "guest of " + i->guestOf, 12.f, hex(kDim), NVG_ALIGN_LEFT, false, w - 24.f);
		else for (int c = 0; c < 2; c++) {
			const Rect r(Vec(12, 35.f + c * 4.f), Vec(w, 3));
			kit::box(a.vg, r, hex(kGround), 1.f);
			const float v = s && (i->sounds || i->core) ? (c ? s->peakR : s->peakL).load() : 0.f;
			if (v > 1e-3f) kit::box(a.vg, Rect(r.pos, Vec(w * meterPos(v), 3)), cut ? hex(kFaint, 0.55f) : meterColor(v), 1.f);
		}
		text(a.vg, box.size.x - 8, 38, ice ? (ice->state >= appeng::Frozen::PLAY ? std::string("frozen") : ice->state == appeng::Frozen::RECORD ? string::f("freezing %.0f", pct(ice->progress)) : std::string("freezing…")) : off ? std::string("off") : string::f("%.0f %%", pct(load)), 12.f,
		     ice ? hex(0x8CD6F5) : hex(load > 0.35f ? kRed : load > 0.2f ? kAccent : kDim), NVG_ALIGN_RIGHT);
		const char* names[3] = {"M", "S", "●"};
		const bool has[3] = {i->ch.mute >= 0, i->ch.solo >= 0, i->sounds || i->core};
		const bool lit[3] = {mutedNow(*i), has[1] && param(i->ch.solo) > 0.5f, H().armed.count(id) > 0};
		const uint32_t tint[3] = {kRed, kAccent, kRed};
		for (int k = 0; k < 3; k++) {
			if (!has[k]) continue;
			const Rect r = key(k);
			if (k == 2) {
				dot(a.vg, r.getCenter(), 4.5f, lit[k] ? hex(kRed) : hex(kFaint, 0.7f));
				continue;
			}
			kit::box(a.vg, r, lit[k] ? hex(tint[k]) : hex(kGround, 0.7f), 4.f);
			text(a.vg, r.getCenter().x, r.getCenter().y + 0.5f, names[k], 12.f, lit[k] ? hex(kGround) : hex(kDim), NVG_ALIGN_CENTER, true);
		}
		const bool held = cardHeld.on && cardHeld.id == id;
		if ((hover || held) && !i->core)  // it can be carried
			for (int k = 0; k < 6; k++) dot(a.vg, Vec(5.f + 3.5f * (k % 2), 13.f + 4.f * (k / 2)), 1.f, hex(held ? kAccent : kDim));
		if (held) frame(a.vg, box.zeroPos(), hex(kAccent), 7.f, 1.5f);
	}
};

struct List : ui::ScrollWidget {
	/// Where the card carried would go.
	void aim() {
		if (cardHeld.id >= 0 && !APP->event->getDraggedWidget()) cardHeld = CardHeld();  // its machine went meanwhile
		if (!cardHeld.on) return;
		const Vec p = APP->scene->mousePos.minus(getAbsoluteOffset(Vec()));
		if (p.y < 20.f) offset.y -= 7.f;
		else if (p.y > box.size.y - 20.f) offset.y += 7.f;
		cardHeld.over = p.x > -20.f && p.x < box.size.x + 60.f;
		cardHeld.before = -1, cardHeld.line = 0.f;
		for (Widget* w : container->children) {
			auto* c = static_cast<Card*>(w);
			const Item* i = H().find(c->id);
			if (!i || i->core) continue;
			if (p.y + offset.y < c->box.getCenter().y) {
				cardHeld.before = c->id, cardHeld.line = c->box.pos.y - 3.f;
				return;
			}
			cardHeld.line = c->box.getBottom() + 1.f;
		}
	}
	void step() override {
		size_t k = 0;
		auto it = container->children.begin();
		for (Item& i : H().items) {
			Card* c;
			if (it == container->children.end()) {
				c = new Card;
				container->addChild(c);
				it = container->children.end();
			}
			else c = static_cast<Card*>(*it++);
			c->id = i.id;
			c->box = Rect(Vec(8, 6 + 52.f * k), Vec(box.size.x - 24, 48));
			k++;
		}
		while (container->children.size() > k) {
			Widget* w = container->children.back();
			container->removeChild(w);
			delete w;
		}
		aim();
		ScrollWidget::step();
	}
	void draw(const DrawArgs& a) override {
		ScrollWidget::draw(a);
		if (cardHeld.on && cardHeld.over) kit::box(a.vg, Rect(Vec(8.f, cardHeld.line - offset.y), Vec(box.size.x - 24.f, 3.f)), hex(kAccent), 1.5f);
	}
};

// ------------------------------------------------------------------ the top

struct Dial : widget::OpaqueWidget {  // the tempo: drag, wheel, double click = typed
	float grab = 0.f;
	uint64_t gesture = 0;
	Field* typed;
	int ask = 0;
	double last = -1.0;
	Dial() {
		typed = put(this, new Field, 0, 0, 104, 32);
		typed->visible = false;
		typed->enter = [this] {
			std::string s = typed->text;
			std::replace(s.begin(), s.end(), ',', '.');
			if (const float v = float(std::atof(s.c_str())); v > 0.f) turnTempo(math::clamp(v, 20.f, 300.f), appcore::nextMixGesture());
			APP->event->setSelectedWidget(nullptr);
		};
	}
	void step() override {
		if (ask > 0 && !--ask) APP->event->setSelectedWidget(typed);  // after the click that opened it
		else if (!ask && typed->visible && APP->event->getSelectedWidget() != typed) typed->visible = false;
		OpaqueWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (!kit::mine(this, e) || e.action != GLFW_PRESS) return;
		const double now = system::getTime();
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT || (e.button == GLFW_MOUSE_BUTTON_LEFT && now - last < 0.3)) {
			typed->setText(string::f("%.1f", T().bpm.load())), typed->selectAll();
			typed->visible = true, ask = 2;
		}
		last = now;
	}
	void onDragStart(const DragStartEvent&) override { gesture = appcore::nextMixGesture(), grab = T().bpm.load(); }
	void onDragMove(const DragMoveEvent& e) override {
		if (typed->visible) return;
		grab = math::clamp(grab - e.mouseDelta.y * ((APP->window->getMods() & GLFW_MOD_SHIFT) ? 0.02f : 0.2f), 20.f, 300.f);
		turnTempo(std::round(grab * 10.f) / 10.f, gesture);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (const int notch = core::wheelNotch(e.scrollDelta.y)) turnTempo(math::clamp(std::round(T().bpm.load()) + notch, 20.f, 300.f));
		e.consume(this);
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kGround), 5.f);
		text(a.vg, 10, box.size.y / 2 + 0.5f, string::f("%.1f", T().bpm.load()), 20.f, hex(kText), NVG_ALIGN_LEFT, true);
		text(a.vg, box.size.x - 9, box.size.y / 2 + 1.5f, "BPM", 11.f, hex(kDim), NVG_ALIGN_RIGHT);
		OpaqueWidget::draw(a);
	}
};

/// Under this width, the key, LINKS and SÈVE are in the session menu.
static bool narrow() { return APP->scene->box.size.x <= 1240.f; }
/// The key every machine plays in: its root, its scale (ROOT and MOOD of PUSH CORE).
static std::string keyName() {
	const appcore::CoreParams c = appcore::coreParams();
	return std::string(theory::noteName(int(param(c.root)))) + " " + theory::mood(int(param(c.mood))).name;
}
static void keyMenu(ui::Menu* m) {
	const appcore::CoreParams c = appcore::coreParams();
	m->addChild(createMenuLabel("Key of every machine"));
	m->addChild(createSubmenuItem("Root", theory::noteName(int(param(c.root))), [c](ui::Menu* s) {
		for (int k = 0; k < 12; k++)
			s->addChild(createMenuItem(theory::noteName(k), CHECKMARK(int(param(c.root)) == k), [c, k] { turnParam(c.root, float(k)); }));
	}));
	for (int k = 0; k < theory::kMoodCount; k++) {
		if (k % theory::kScalesPerPage == 0) m->addChild(createMenuLabel(theory::scalePageName(k / theory::kScalesPerPage)));
		const auto& q = theory::mood(k);
		m->addChild(createMenuItem(string::f("%s  (%s)", q.name, q.mode), CHECKMARK(int(param(c.mood)) == k), [c, k] { turnParam(c.mood, float(k)); }));
	}
}
void keyMenu() { keyMenu(menuHere()); }
struct Top : widget::OpaqueWidget {
	Btn *play, *rec, *session, *view, *link, *arr, *seveB, *find, *audioB, *key, *feed = nullptr;
	std::vector<double> taps;
	Top() {
		play = button(this, 96, 11, 66, 32, "", [] { T().askRun(!T().running.load()); });
		play->dynamic = [] { return std::string(T().running.load() ? "STOP" : "PLAY"); };
		play->lit = [] { return T().running.load(); };
		play->tint = hex(kGreen), play->bold = true;
		Btn* hush = button(this, 166, 11, 52, 32, "PANIC", [] { panic(); });
		hush->tip = "Silence now: every held note of every machine, echoes and reverbs included (P). What plays goes on";
		put(this, new Dial, 222, 11, 104, 32);
		Btn* tap = button(this, 330, 11, 44, 32, "TAP", nullptr);
		tap->action = [this] {
			const double n = system::getTime();
			if (!taps.empty() && n - taps.back() > 2.0) taps.clear();
			taps.push_back(n);
			if (taps.size() > 8) taps.erase(taps.begin());
			if (taps.size() >= 3) turnTempo(math::clamp(float(60.0 * (taps.size() - 1) / (taps.back() - taps.front())), 20.f, 300.f));
		};
		Btn* click = button(this, 378, 11, 52, 32, "CLICK", [] { const int p = appcore::coreParams().metro; turnParam(p, param(p) > 0.5f ? 0.f : 1.f, appcore::nextMixGesture()); });
		click->lit = [] { return param(appcore::coreParams().metro) > 0.5f; };
		key = button(this, 514, 11, 96, 32, "", [] { keyMenu(menuHere()); });
		key->dynamic = [] { return keyName() + " ▾"; };
		key->tip = "The key every machine plays in: root and scale";
		rec = button(this, 0, 11, 118, 32, "", [] { toggleRec(); });
		rec->tint = hex(kRed), rec->bold = true;
		rec->lit = [] { return H().rec->state() != appeng::Recorder::IDLE; };
		rec->dynamic = [] {
			auto* r = H().rec;
			if (r->state() == appeng::Recorder::IDLE) return std::string("● REC WAV");
			if (r->state() == appeng::Recorder::WAIT_BAR) return std::string(T().running.load() ? "ON THE BAR…" : "WAITS FOR PLAY");
			const int s = int(r->seconds());
			return string::f("■ %d:%02d", s / 60, s % 60);
		};
		rec->tip = "What you hear, into a WAV file (R)\nTo keep it in the song instead: ARRANGEMENT > Keep what I play";
		rec->right = [] {
			ui::Menu* m = menuHere();
			rewindMenu(m);
			m->addChild(new ui::MenuSeparator);
			m->addChild(createMenuItem("Recording settings", "", [] { page(2); }));
		};
		session = button(this, 0, 11, 210, 32, "", [] {
			ui::Menu* m = menuHere();
			m->addChild(createMenuItem("New session", "", [] { H().newSession(); }));
			m->addChild(createMenuItem("Open…", "Ctrl+O", [] { H().openDialog(); }));
			m->addChild(createMenuItem("Save", "Ctrl+S", [] { H().save(); }));
			m->addChild(createMenuItem("Save as…", "Ctrl+Shift+S", [] { H().saveAs(); }));
			m->addChild(new ui::MenuSeparator);
			m->addChild(createMenuItem("Save by itself, every minute", CHECKMARK(H().autoSaveOn), [] { H().autoSaveOn = !H().autoSaveOn; }));
			m->addChild(createSubmenuItem("Find an automatic copy", "", [](ui::Menu* s) {
				int n = 0;
				for (const std::string& p : H().copies())
					if (n++ < 20) s->addChild(createMenuItem(system::getStem(p), "", [p] { H().open(p); }));
				if (!n) s->addChild(createMenuLabel("None yet (one every 3 minutes)"));
			}));
			m->addChild(createMenuItem("Find a sound…", RACK_MOD_CTRL_NAME "+F", [] { finder(true); }));
			if (narrow()) {
				m->addChild(createSubmenuItem("Key of every machine", keyName(), [](ui::Menu* s) { keyMenu(s); }));
				m->addChild(createMenuItem("Links between the machines", "L", [] { links(!linksOpen()); }));
				m->addChild(createMenuItem("Sève: what modulates them", "S", [] { seve(!seveOpen()); }));
			}
			m->addChild(createMenuItem("Write the song to a WAV…", "", [] { exportMenu(true, 0, 0); }));
			m->addChild(createMenuItem("Import my rack from VCV Rack", "", [] { H().importRack(); }));
			m->addChild(new ui::MenuSeparator);
			m->addChild(createMenuItem("Welcome screen: something that plays", "", [] { welcome(true); }));
			m->addChild(createMenuItem("Show me around: five hints", "", [] { tour(true); }));
			m->addChild(createMenuItem("Help on the machine shown", "H", [] { help(true); }));
			m->addChild(createMenuItem("Read the guide", "", [] { system::openBrowser(asset::system("Guide.html")); }, !system::exists(asset::system("Guide.html"))));
			m->addChild(createMenuItem("Feedback: a problem, an idea", "", [] { feedback(true); }));
			m->addChild(createSubmenuItem("About Sylve", "", [](ui::Menu* s) {
				for (const char* l : {"Sylve " SYLVE_VERSION, "Free software under the GNU GPL version 3, with no warranty.", "Made from the code of VCV Rack 2.6.6, © 2016-2023 VCV (modified; not affiliated with VCV).",
				                      "The instrument brands named belong to their owners; no affiliation with them.", "ASIO is a trademark of Steinberg Media Technologies GmbH."})
					s->addChild(createMenuLabel(l));
				s->addChild(new ui::MenuSeparator);
				s->addChild(createMenuItem("Read the licences", "", [] { system::openDirectory(asset::system("licences")); }));
			}));
			if (!settings::recentPatchPaths.empty()) {
				m->addChild(new ui::MenuSeparator);
				m->addChild(createMenuLabel("Recent"));
				int n = 0;
				for (const std::string& p : settings::recentPatchPaths)
					if (n++ < 10) m->addChild(createMenuItem(system::getStem(p), "", [p] { H().open(p); }));
			}
		});
		session->dynamic = [] { return H().sessionName() + "  ▾"; };
		view = button(this, 0, 11, 92, 32, "", [] { rackView(!rackMode); });
		view->dynamic = [this] { return std::string(rackMode ? view->box.size.x < 80 ? "RACK" : "WHOLE RACK" : "MACHINE"); };
		view->lit = [] { return rackMode; };
		view->tip = "Every machine at once, or one of them (F4)\nClick on one: it opens in large";
		link = button(this, 0, 11, 76, 32, "LINKS", [] { links(!linksOpen()); });
		link->lit = [] { return linksOpen(); };
		link->tip = "What moves what: every link of every machine (L)";
		arr = button(this, 0, 11, 100, 32, "ARRANGEMENT", [] { arrangement(!arrangementOpen()); });
		arr->lit = [] { return arrangementOpen(); };
		seveB = button(this, 0, 11, 66, 32, "SÈVE", [] { seve(!seveOpen()); });
		seveB->lit = [] { return seveOpen(); };
		seveB->tip = "Sixteen movements, and the settings they move (S)";
		find = button(this, 0, 11, 44, 32, "FIND", [] { finder(!finderOpen()); });
		find->lit = [] { return finderOpen(); };
		find->tip = "Find a sound for the machine shown (" RACK_MOD_CTRL_NAME "+F)";
		feed = button(this, 0, 11, 76, 32, "FEEDBACK", [] { feedback(true); });
		audioB = button(this, 0, 11, 196, 32, "", [] { page(deck == 3 ? 0 : 3); });
		audioB->dynamic = [] {
			auto* a = H().audio;
			return a && a->running() ? string::f("%s  %.1f ms", a->getDriverName().c_str(), a->latencyMs()) : std::string("No sound card");
		};
		audioB->lit = noCard;
		audioB->tint = hex(kRed);
		audioB->flat = true;
	}
	void step() override {
		const float r = box.size.x;
		const bool compact = r < 1030.f, wide = r >= 1390.f;
		audioB->visible = wide;
		const float aw = r < 1500.f ? 132.f : 160.f;
		audioB->box.pos.x = r - 138.f - aw, audioB->box.size.x = aw;
		float x = wide ? r - 146.f - aw : r - (compact ? 78.f : 140.f);  // from the right, one after the other
		auto at = [&](Btn* b, float w) { x -= w, b->box.pos.x = x, b->box.size.x = w, x -= 5.f; };
		feed->visible = r >= 1500.f;  // a narrow window keeps it in the session menu
		link->visible = seveB->visible = key->visible = !narrow();  // and these three
		const float from = key->visible ? 615.f : 514.f;
		if (feed->visible) at(feed, 72.f);
		view->size = rec->size = compact ? 11.f : 14.f;
		at(rec, compact ? 73.f : 98.f), at(view, compact ? 63.f : 88.f), link->visible ? at(link, 56.f), at(seveB, 52.f) : void(), at(arr, 100.f);
		find->visible = x - from - 3.f > (key->visible ? 135.f : 150.f);  // no room: in the session menu
		if (find->visible) at(find, 44.f);
		session->box.pos.x = from, session->box.size.x = math::clamp(x - from - 3.f, 60.f, 300.f);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kPanel), 0.f);
		kit::box(a.vg, Rect(Vec(0, box.size.y - 1), Vec(box.size.x, 1)), hex(kLine), 0.f);
		for (int k = 0; k < 4; k++) {  // the rings of the trunk
			nvgBeginPath(a.vg);
			nvgCircle(a.vg, 22, 27, 3.f + 3.6f * k);
			nvgStrokeWidth(a.vg, 1.5f);
			nvgStrokeColor(a.vg, hex(kAccent, 1.f - 0.2f * k));
			nvgStroke(a.vg);
		}
		text(a.vg, 42, 27.5f, "sylve", 21.f, hex(kText), NVG_ALIGN_LEFT, true);
		// bar . beat
		const int64_t t = std::max<int64_t>(0, T().tick.load());
		const std::string songTime = arrangementCounter();
		text(a.vg, 440, 27.5f, !songTime.empty() ? songTime : string::f("%d . %d", int(core::meter::barIndex(t)) + 1, core::meter::beatInBar(t) + 1), 18.f, hex(T().running.load() ? kText : kDim), NVG_ALIGN_LEFT, true);
		// the load
		appeng::Meter& m = appeng::meter();
		const float meterW = box.size.x < 1030.f ? 60.f : 116.f;
		const float x = box.size.x - meterW - 12.f, av = m.average.load(), wo = m.worst.load();
		text(a.vg, x, 18, "CPU", 11.f, hex(kDim));
		text(a.vg, box.size.x - 12, 18, string::f("%.0f %%", pct(av)), meterW < 100.f ? 11.f : 14.f, hex(av > 0.7f ? kRed : kText), NVG_ALIGN_RIGHT, true);
		const Rect r(Vec(x, 32), Vec(meterW, 6));
		kit::box(a.vg, r, hex(kGround), 2.f);
		kit::box(a.vg, Rect(r.pos, Vec(meterW * math::clamp(wo, 0.f, 1.f), 6)), hex(kAccent, 0.35f), 2.f);
		kit::box(a.vg, Rect(r.pos, Vec(meterW * math::clamp(av, 0.f, 1.f), 6)), hex(av > 0.7f ? kRed : kGreen), 2.f);
		OpaqueWidget::draw(a);
	}
};

// ----------------------------------------------------------------- the deck

/// Left against right, on the strip of MASTER: to the right what is alike, red to the left what mono takes away. A click = heard in mono.
struct MonoMeter : widget::OpaqueWidget, appcore::Spots {
	ui::Tooltip* said = nullptr;
	~MonoMeter() override { hush(); }
	void hush() {
		if (said && said->parent) said->parent->removeChild(said);
		delete said, said = nullptr;
	}
	bool spot(const char* word, Rect& out) override { return same(word, "mono") && place(this, box.zeroPos(), out); }
	void onEnter(const EnterEvent&) override { APP->scene->addChild(said = new ui::Tooltip); }
	void onLeave(const LeaveEvent&) override { hush(); }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT || !H().audio) return;
		H().audio->mono = !H().audio->mono;
		H().notice(H().audio->mono ? "Heard in mono. What is recorded stays in stereo. Click MONO again to come back" : "Heard in stereo again");
	}
	void step() override {
		if (said && H().audio) {
			const float x = H().audio->sides.loss.load();
			said->text = (x < -1.f ? string::f("In mono the mix loses %.1f dB", -x) : std::string("The mix holds in mono")) + (H().audio->mono ? "\nClick: stereo again" : "\nClick: hear it in mono, as a club or a phone plays it");
		}
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		if (!H().audio) return;
		const Vec s = box.size;
		const bool on = H().audio->mono;
		const float x = math::clamp(H().audio->sides.alike.load(), -1.f, 1.f), mid = s.x / 2, to = mid + x * (mid - 1.f);
		kit::box(a.vg, box.zeroPos(), on ? hex(kAccent) : hex(kGround), 3.f);
		if (on) return text(a.vg, mid, s.y / 2 + 0.5f, "MONO", 11.f, hex(kGround), NVG_ALIGN_CENTER, true);
		kit::box(a.vg, Rect(Vec(std::min(mid, to), 3), Vec(std::fabs(to - mid), s.y - 6)), hex(x < -0.05f ? kRed : x < 0.25f ? kAccent : kGreen), 1.f);
		kit::box(a.vg, Rect(Vec(mid - 0.5f, 1), Vec(1, s.y - 2)), hex(kDim), 0.f);
	}
};

/// A channel carried to another place of the mixer, by its name or its number: the two exchange all they have (Share.hpp).
struct Carried {
	int from = -1, to = -1;  // channels
	Vec at;                  // where the button went down
	bool on = false;         // further than a click
	void take(int ch) {
		*this = Carried();
		from = ch, at = APP->scene->mousePos;
	}
	void move() {
		on = on || (from >= 0 && APP->scene->mousePos.minus(at).norm() > 7.f);
		if (on) shell::cursor(2);
	}
	/// True: it was carried, this is no click.
	bool drop() {
		const Carried c = *this;
		*this = Carried();
		if (c.on && c.to >= 0) swapChannels(c.from, c.to);
		return c.on;
	}
};
static Carried carried;

struct Strip : widget::OpaqueWidget, appcore::Spots {
	int64_t id = -1;
	int grab = 0;  // the button went down: 1 on its name, 2 beside its fader
	Fader *fader, *pan;
	MonoMeter* sides;
	Btn* seq;  // its steps do not play: under its name
	/// "fader RACINE".
	bool spot(const char* word, Rect& out) override {
		Item* i = it();
		return i && same(word, ("fader " + (i->core ? std::string("MASTER") : i->name)).c_str()) && place(fader, fader->box.zeroPos(), out);
	}
	Item* it() const { return H().find(id); }
	int level() const { Item* i = it(); return !i ? -1 : i->core ? appcore::coreParams().master : i->ch.level; }
	appcore::StripLook look;
	float top = 0.f;  // the peak held a second and a half, volts
	double topAt = 0.0;
	float peak(bool right) const {
		Item* i = it();
		if (!i || !i->core) return look.peak;
		auto* s = appeng::slotOf(i->m);
		return s ? (right ? s->peakR : s->peakL).load() : 0.f;
	}
	Strip() {
		fader = put(this, new Fader, 0, 0, 34, 100);
		fader->vertical = true;
		fader->get = [this] { return param(level()); };
		fader->set = [this](float v) { turnParam(level(), v, fader->gesture); };
		fader->enabled = [this] { return level() >= 0; };
		// A machine: what leaves its fader (Core); MASTER: what leaves Core.
		fader->meterL = [this] { return peak(false); };
		fader->meterR = [this] { return peak(true); };
		fader->mean = [this] { return look.mean; };
		fader->held = [this] { return top; };
		sides = put(this, new MonoMeter, 0, 0, 60, 13);
		pan = put(this, new Fader, 0, 0, 60, 9);
		pan->centred = true, pan->home = 0.5f;
		auto range = [this](float& lo, float& hi) {
			Item* i = it();
			engine::ParamQuantity* q = i && H().core && i->ch.pan >= 0 ? H().core->m->getParamQuantity(i->ch.pan) : nullptr;
			lo = q ? q->minValue : 0.f, hi = q ? q->maxValue : 1.f;
		};
		pan->get = [=] { float lo, hi; range(lo, hi); Item* i = it(); return i && i->ch.pan >= 0 ? (param(i->ch.pan) - lo) / (hi - lo) : 0.5f; };
		pan->set = [=](float v) { float lo, hi; range(lo, hi); if (Item* i = it()) turnParam(i->ch.pan, lo + v * (hi - lo), pan->gesture); };
		pan->enabled = [=] { Item* i = it(); return i && i->ch.pan >= 0; };
		seq = kit::button(this, 0, 0, 60, 16, "", [this] { seqOn(id); });
		seq->dynamic = [this] { return std::string(seqOff(id) == 2 ? "next bar" : box.size.x < 60.f ? "OFF" : "SEQ OFF"); };
		seq->lit = [] { return true; };
		seq->tint = hex(kRed), seq->size = 11.f, seq->tip = "The clock runs, its steps do not play. Click: they play";
	}
	void step() override {
		seq->visible = seqOff(id);
		seq->box = Rect(Vec(4, 42), Vec(box.size.x - 8, 16));
		const float down = seq->visible ? 18.f : 0.f;
		fader->box = Rect(Vec(box.size.x / 2 - 17, 44 + down), Vec(34, box.size.y - 74 - down));
		pan->box = Rect(Vec(8, 29), Vec(box.size.x - 16, 9));
		Item* i = it();
		look = i && !i->core && H().core ? appcore::stripLook(H().core->m, i->ch.index) : appcore::StripLook();
		const float now = std::max(peak(false), peak(true));
		const double t = system::getTime();
		if (now >= top) top = now, topAt = t;
		else if (t - topAt > 1.5) top = std::max(now, top * 0.9f);
		pan->visible = i && !i->core;
		sides->visible = i && i->core && H().audio, sides->box = Rect(Vec(8, 27), Vec(box.size.x - 16, 13));
		if (const int p = level(); p >= 0 && H().core)
			if (engine::ParamQuantity* q = H().core->m->getParamQuantity(p)) fader->home = q->getDefaultValue();  // MASTER and a channel start at different places
		OpaqueWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.isConsumed() && e.getTarget() != this) return;
		if (e.action != GLFW_PRESS) return;
		grab = 0;
		Item* i = it();
		if (!i) return;
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) return machineMenu(id);
		if (e.pos.y > box.size.y - 26 && !i->core) {
			const int p = e.pos.x < box.size.x / 2 ? i->ch.whole : i->ch.solo;  // all that is on the channel
			if (p >= 0) turnParam(p, param(p) > 0.5f ? 0.f : 1.f, appcore::nextMixGesture());
			return;
		}
		if (!i->core) grab = e.pos.y < 26 ? 1 : 2;  // carried, or let go there: a click
		else if (e.pos.y < 26) named();
	}
	/// A click on its name: chosen, then opened beside the faders, then closed.
	void named() {
		const Item* i = it();
		if (!i) return;
		if (id == chosen && !i->core && mixBus < 0) mixSide = !mixSide;
		else select(id);
		mixBus = -1;
	}
	void onDragStart(const DragStartEvent& e) override {
		const Item* i = it();
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) grab = 0;
		if (grab && i && i->ch.index >= 0) carried.take(i->ch.index);
	}
	void onDragMove(const DragMoveEvent&) override { if (grab) carried.move(); }
	void onDragEnd(const DragEndEvent&) override {
		const int g = grab;
		grab = 0;
		if (g && !carried.drop() && g == 1) named();
	}
	void draw(const DrawArgs& a) override {
		Item* i = it();
		if (!i) return;
		const Item* c = cur();
		const bool mine = id == chosen || (c && !i->core && i->ch.index >= 0 && c->ch.index == i->ch.index);  // (voies) it is there, behind another
		kit::box(a.vg, box.zeroPos(), hex(mine ? kHover : kRaised), 7.f);
		kit::box(a.vg, Rect(Vec(8, 3), Vec(box.size.x - 16, 2)), i->color, 1.f);
		text(a.vg, box.size.x / 2, 17, i->core ? "MASTER" : i->name + (i->ch.many > 1 ? "+" : ""), box.size.x < 60.f ? 11.5f : 13.f, hex(kText), NVG_ALIGN_CENTER, true, box.size.x - 6);
		if (!i->core)
			for (int k = 0; k < 2; k++) {
				const int p = k ? i->ch.solo : i->ch.whole;
				const bool on = p >= 0 && param(p) > 0.5f;
				const Rect r(Vec(6 + k * (box.size.x / 2 - 3), box.size.y - 25), Vec(box.size.x / 2 - 9, 19));
				kit::box(a.vg, r, on ? hex(k ? kAccent : kRed) : hex(kGround), 4.f);
				text(a.vg, r.getCenter().x, r.getCenter().y + 0.5f, k ? "S" : "M", 12.f, on ? hex(kGround) : hex(p >= 0 ? kDim : kLine), NVG_ALIGN_CENTER, true);
			}
		else {
			appeng::Slot* s = appeng::slotOf(i->m);
			const float v = s ? std::max(s->peakL.load(), s->peakR.load()) : 0.f;
			text(a.vg, box.size.x / 2, box.size.y - 15, v > 1e-3f ? string::f("%+.1f dB", 20.f * std::log10(v * 0.1f)) : "–", 12.f, hex(v > 10.f ? kRed : kDim), NVG_ALIGN_CENTER);
		}
		OpaqueWidget::draw(a);
		if (look.taken > 0.2f) {  // what COMP and DUCK take: from the top of the fader down, 24 dB = all of it
			const Rect f = fader->box;
			kit::box(a.vg, Rect(Vec(std::min(f.pos.x + f.size.x + 3.f, box.size.x - 3.f), f.pos.y + 4.f), Vec(3.f, (f.size.y - 8.f) * std::min(look.taken / 24.f, 1.f))), hex(kDips), 1.5f);
		}
		if (carried.on && !i->core && i->ch.index >= 0) {
			if (carried.from == i->ch.index) kit::box(a.vg, box.zeroPos(), hex(kGround, 0.55f), 7.f);
			else if (carried.to == i->ch.index) frame(a.vg, box.zeroPos(), hex(kAccent), 7.f, 2.f);
		}
	}
};
#include "MixerSide.hpp"
#include "BusSide.hpp"
/// In the order of the channels, as the columns of the Launch Control: the eight of its page at least, those with nobody
/// narrow. A strip carried to another place: the two channels exchange all they have.
struct Faders : ui::ScrollWidget {
	/// The number of a channel, over its strip; alone, the place of a channel with nobody on it.
	struct Place : Btn, appcore::Spots {
		int ch = 0;
		bool empty = false;
		bool spot(const char* word, Rect& out) override { return same(word, string::f("channel %d", ch + 1).c_str()) && place(this, box.zeroPos(), out); }
		int grip() const override { return empty ? 0 : 2; }
		void onDragStart(const DragStartEvent& e) override { if (!empty && e.button == GLFW_MOUSE_BUTTON_LEFT) carried.take(ch); }
		void onDragMove(const DragMoveEvent&) override { carried.move(); }
		void onDragEnd(const DragEndEvent&) override { carried.drop(); }
		void draw(const DrawArgs& a) override {
			const bool to = carried.on && carried.to == ch && carried.from != ch, from = carried.on && carried.from == ch;
			const std::string n = string::f("%d", ch + 1);
			const float mid = box.size.x / 2;
			if (empty) {
				kit::box(a.vg, box.zeroPos(), hex(to ? kHover : kGround, 0.6f), 5.f);
				frame(a.vg, box.zeroPos(), hex(to ? kAccent : kLine), 5.f, to ? 2.f : 1.f);
				text(a.vg, mid, 12.f, n, 11.f, hex(to ? kAccent : kFaint), NVG_ALIGN_CENTER, true);
				if (H().core && appcore::audioFed(H().core->m, ch)) dot(a.vg, Vec(mid, 26.f), 2.5f, hex(kGreen));  // an audio track of the song
				return;
			}
			const NVGcolor c = hex(from || to ? kAccent : hover ? kText : kDim);
			text(a.vg, mid, box.size.y / 2 + 0.5f, n, 11.f, c, NVG_ALIGN_CENTER, true);
			for (int k = 0; k < 8; k++)  // it can be carried
				dot(a.vg, Vec(mid + (k < 4 ? -1.f : 1.f) * (12.f + 4.f * (k % 2)), box.size.y / 2 - 2.f + 4.f * (k / 2 % 2)), 1.f, alpha(c, 0.7f));
		}
	};
	std::vector<Strip*> strips;
	BusStrip* buses[4];  // between the machines and MASTER
	Place* places[16];
	static constexpr float kOver = 14.f, kNobody = 20.f;
	Faders() {
		for (int k = 0; k < 4; k++) container->addChild(buses[k] = new BusStrip), buses[k]->bus = k;
		for (int k = 0; k < 16; k++) {
			container->addChild(places[k] = new Place);
			places[k]->ch = k, places[k]->visible = false;
		}
	}
	/// Where the channel carried would go.
	void aim() {
		if (carried.from >= 0 && !APP->event->getDraggedWidget()) carried = Carried();  // its machine went meanwhile
		if (!carried.on) return;
		const Vec m = APP->scene->mousePos.minus(getAbsoluteOffset(Vec()));
		if (m.x < 16.f) offset.x -= 8.f;
		else if (m.x > box.size.x - 16.f) offset.x += 8.f;
		carried.to = -1;
		if (m.y < -30.f || m.y > box.size.y + 40.f) return;
		for (Place* p : places)
			if (p->visible && m.x + offset.x >= p->box.pos.x - 3.f && m.x + offset.x < p->box.getRight() + 3.f) carried.to = p->ch;
	}
	void step() override {
		int64_t at[16];
		for (int64_t& id : at) id = -1;
		int last = -1, many = 0;
		for (Item& i : H().items) {  // (voies) one strip a channel, by the name of the machine in front
			const int c = i.ch.index;
			if (i.core || i.ch.level < 0 || c < 0 || c > 15 || at[c] >= 0) continue;
			engine::Module* front = i.ch.many > 1 ? appcore::frontOf(c) : nullptr;
			at[c] = front && H().find(front->id) ? front->id : i.id;
			last = std::max(last, c), many++;
		}
		const bool has = H().core != nullptr;
		const int n = last < 0 ? 0 : std::max(8, last + 1);
		const size_t want = size_t(many) + (has ? 1 : 0);
		while (strips.size() < want) container->addChild(new Strip), strips.push_back(static_cast<Strip*>(container->children.back()));
		while (strips.size() > want) {
			Widget* w = strips.back();
			strips.pop_back();
			container->removeChild(w);
			delete w;
		}
		const float room = box.size.x - 12.f - float(n - many) * (kNobody + 6.f), h = box.size.y - kOver - 6.f;
		const float w = math::clamp(room / float(std::max<size_t>(1, want + (has ? 4 : 0))) - 6.f, mixSide ? 42.f : 62.f, 96.f), wb = std::min(w, 66.f);
		float x = 10.f;
		size_t k = 0;
		for (Place* p : places) {
			p->visible = p->ch < n, p->empty = at[p->ch] < 0;
			if (!p->visible) continue;
			p->tip = p->empty ? string::f("Channel %d: nobody. A strip carried here takes its place", p->ch + 1)
			                  : string::f("Channel %d, column %d of the Launch Control\nDrag it to another place: the two channels exchange all they have", p->ch + 1, p->ch % 8 + 1);
			if (p->empty) {
				p->box = Rect(Vec(x, kOver), Vec(kNobody, h)), x += kNobody + 6.f;
				continue;
			}
			p->box = Rect(Vec(x, 0.f), Vec(w, kOver));
			strips[k]->id = at[p->ch], strips[k]->box = Rect(Vec(x, kOver), Vec(w, h)), k++, x += w + 6.f;
		}
		for (BusStrip* b : buses) {
			b->visible = has;
			if (has) b->box = Rect(Vec(x, kOver), Vec(wb, h)), x += wb + 6.f;
		}
		if (has) strips[k]->id = H().core->id, strips[k]->box = Rect(Vec(x, kOver), Vec(w, h));
		aim();
		ScrollWidget::step();
	}
	void draw(const DrawArgs& a) override {
		if (!H().core) text(a.vg, 16, 30, "PUSH CORE is missing: add it to hear the machines.", 16.f, hex(kText));
		ScrollWidget::draw(a);
		if (!carried.on) return;
		const Vec m = APP->scene->mousePos.minus(getAbsoluteOffset(Vec()));
		const std::string s = carried.to < 0 || carried.to == carried.from ? string::f("Channel %d", carried.from + 1) : string::f("%d and %d exchange all they have", carried.from + 1, carried.to + 1);
		const float tw = textW(a.vg, s, 13.f, true) + 18.f;
		const Rect r(Vec(math::clamp(m.x + 14.f, 4.f, std::max(4.f, box.size.x - tw - 4.f)), math::clamp(m.y - 32.f, 2.f, std::max(2.f, box.size.y - 26.f))), Vec(tw, 24.f));
		kit::box(a.vg, r, hex(kAccent), 5.f);
		text(a.vg, r.getCenter().x, r.getCenter().y + 0.5f, s, 13.f, hex(kGround), NVG_ALIGN_CENTER, true);
	}
};
/// The faders, and beside them, when it is asked for, all of the channel chosen.
struct Mixer : widget::Widget {
	Faders* faders;
	MixerSide* side;
	BusSide* busSide;
	struct Edge : widget::OpaqueWidget, appcore::Spots {
		bool hover = false;
		ui::Tooltip* said = nullptr;
		~Edge() override { hush(); }
		void hush() {
			if (said && said->parent) said->parent->removeChild(said);
			delete said, said = nullptr;
		}
		bool spot(const char* word, Rect& out) override { return same(word, "channel detail") && place(this, box.zeroPos(), out); }
		void onEnter(const EnterEvent&) override { hover = true, APP->scene->addChild(said = new ui::Tooltip), said->text = mixSide ? "The faders alone" : "The EQ, filter, sends, insert, comp and duck of the machine chosen"; }
		void onLeave(const LeaveEvent&) override { hover = false, hush(); }
		void onButton(const ButtonEvent& e) override {
			OpaqueWidget::onButton(e);
			if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) hush(), mixSide = !mixSide;
		}
		void draw(const DrawArgs& a) override {
			kit::box(a.vg, box.zeroPos(), hex(hover ? kHover : kRaised), 5.f);
			const float x = box.size.x / 2, y = box.size.y / 2, w = mixSide ? 3.5f : -3.5f;
			nvgBeginPath(a.vg);
			nvgMoveTo(a.vg, x - w, y - 7.f), nvgLineTo(a.vg, x + w, y), nvgLineTo(a.vg, x - w, y + 7.f);
			nvgClosePath(a.vg);
			nvgFillColor(a.vg, hex(hover ? kText : kDim));
			nvgFill(a.vg);
		}
	} * edge;
	Mixer() {
		faders = put(this, new Faders, 0, 0, 100, 100);
		edge = put(this, new Edge, 0, 0, 18, 100);
		side = put(this, new MixerSide, 0, 0, 100, 100);
		busSide = put(this, new BusSide, 0, 0, 100, 100);
	}
	void step() override {
		stripLook();
		const float w = mixSide ? math::clamp(0.44f * box.size.x, 440.f, 620.f) : 0.f, x = box.size.x - w - (mixSide ? 6.f : 0.f);
		faders->box = Rect(Vec(), Vec(x - 24.f, box.size.y));
		edge->visible = H().core;
		edge->box = Rect(Vec(x - 21.f, 6), Vec(16, box.size.y - 12));
		side->visible = mixSide && H().core && mixBus < 0;
		busSide->visible = mixSide && H().core && mixBus >= 0;
		side->box = busSide->box = Rect(Vec(x, 6), Vec(w, box.size.y - 12));
		Widget::step();
	}
};

struct Sounds : widget::Widget {
	Field* name;
	ui::ScrollWidget* grid;
	int64_t shown = -2;
	double readAt = 0.0;
	std::vector<std::string> files;
	std::string current;
	Sounds() {
		name = put(this, new Field, 16, 38, 210, 30);
		name->placeholder = "Name of the sound (optional)";
		name->enter = [this] { keep(); };
		Btn* b = button(this, 16, 76, 210, 34, "Keep this sound", [this] { keep(); });
		b->bold = true;
		button(this, 16, 116, 102, 28, "Undo", [] { undoLast(false); })->enabled = [] { return undoCan(false); };
		button(this, 124, 116, 102, 28, "Redo", [] { undoLast(true); })->enabled = [] { return undoCan(true); };
		button(this, 16, 152, 210, 28, "Open the sounds folder", [] {
			if (Item* i = cur()) system::createDirectories(H().soundDir(*i)), system::openDirectory(H().soundDir(*i));
		});
		grid = put(this, new ui::ScrollWidget, 246, 6, 400, 200);
	}
	void keep() {
		if (Item* i = cur()) H().saveSound(*i, name->getText()), name->setText(""), readAt = 0.0;
		APP->event->setSelectedWidget(nullptr);  // Space and the letters are the music's again
	}
	void step() override {
		grid->box.size = box.size.minus(Vec(256, 12));
		const double now = system::getTime();
		if (visible && (chosen != shown || now > readAt)) {
			readAt = now + 2.0;
			Item* i = cur();
			std::vector<std::string> f = i ? H().sounds(*i) : std::vector<std::string>();
			if (f != files || chosen != shown) {
				files = f, shown = chosen;
				grid->container->clearChildren();
				for (const std::string& p : files) {
					Btn* b = button(grid->container, 0, 0, 10, 30, system::getStem(p), nullptr);
					b->left = true;
					b->lit = [this, p] { return current == p; };
					b->action = [this, p] { if (Item* k = cur()) H().loadSound(*k, p), current = p; };
					b->right = [this, p] {
						ui::Menu* m = menuHere();
						m->addChild(createMenuLabel(system::getStem(p)));
						m->addChild(createMenuItem("Replace with the current sound", "", [this, p] {
							if (Item* k = cur()) H().saveSound(*k, system::getStem(p), true);
						}));
						m->addChild(new ui::MenuSeparator);
						m->addChild(createMenuItem("Delete", "", [this, p] {
							const bool gone = H().putAside(p);
							H().notice(gone ? "“" + system::getStem(p) + "” is in the Replaced folder, beside the sounds" : "“" + system::getStem(p) + "” cannot be moved", !gone);
							readAt = 0.0;
						}));
					};
				}
			}
		}
		const int cols = std::max(1, int(grid->box.size.x / 176.f));
		int k = 0;
		for (Widget* w : grid->container->children) {
			w->box = Rect(Vec((k % cols) * 176.f, (k / cols) * 36.f), Vec(170, 30));
			k++;
		}
		Widget::step();
	}
	void draw(const DrawArgs& a) override {
		Item* i = cur();
		text(a.vg, 16, 20, i ? "Sounds of " + i->name : "Choose a machine", 15.f, i ? i->color : hex(kDim), NVG_ALIGN_LEFT, true);
		if (files.empty()) text(a.vg, 250, 24, "No sound kept for this machine. “Keep this sound” takes a full snapshot of it, recalled with one click.", 14.f, hex(kDim));
		Widget::draw(a);
	}
};

struct Recording : widget::Widget {
	Recording() {
		struct P { const char* n; int k; } presets[] = {{"The master", 0}, {"The chosen machine", 1}, {"All, separate", 2}, {"All + the master", 3}};
		for (auto& p : presets) {
			const int k = p.k;
			Btn* b = button(this, 16, 34 + 34.f * k, 200, 29, p.n, [k] {
				auto& s = H().armed;
				s.clear();
				for (Item& i : H().items)
					if ((k == 0 && i.core) || (k == 1 && i.id == chosen) || (k >= 2 && i.sounds) || (k == 3 && i.core)) s.insert(i.id);
			});
			b->left = true;
			b->tint = hex(kRed);
			b->lit = [k] {
				std::set<int64_t> w;
				for (Item& i : H().items)
					if ((k == 0 && i.core) || (k == 1 && i.id == chosen) || (k >= 2 && i.sounds) || (k == 3 && i.core)) w.insert(i.id);
				return !w.empty() && w == H().armed;
			};
		}
		Btn* go = button(this, 16, 170, 200, 27, "", [] { toggleRec(); });
		go->dynamic = [] { return std::string(H().rec->state() == appeng::Recorder::IDLE ? "RECORD" : "STOP"); };
		go->bold = true, go->tint = hex(kRed);
		go->lit = [] { return H().rec->state() != appeng::Recorder::IDLE; };
		Btn* self = button(this, 16, 201, 200, 27, "", [] { H().recSelf = !H().recSelf; });
		self->left = true, self->tint = hex(kRed);
		self->dynamic = [] { return std::string(H().recSelf ? "REC by itself on play: yes" : "REC by itself on play: no"); };
		self->lit = [] { return H().recSelf; };
		Btn* bar = button(this, 246, 34, 200, 29, "Start on the bar", [] { H().recOpt.onBar = !H().recOpt.onBar; });
		bar->left = true, bar->lit = [] { return H().recOpt.onBar; };
		Btn* len = button(this, 246, 68, 200, 29, "", [] {
			ui::Menu* m = menuHere();
			for (int n : {0, 1, 2, 4, 8, 16, 32, 64})
				m->addChild(createMenuItem(n ? string::f("%d bar%s", n, n > 1 ? "s" : "") : "Until stopped", CHECKMARK(H().recOpt.bars == n), [n] {
					H().recOpt.bars = n;
					if (n) H().recOpt.onBar = true;
				}));
		});
		len->left = true;
		len->dynamic = [] { const int n = H().recOpt.bars; return n ? string::f("Length: %d bar%s  ▾", n, n > 1 ? "s" : "") : std::string("Length: until stopped  ▾"); };
		Btn* fmt = button(this, 246, 102, 200, 29, "", [] { H().recOpt.float32 = !H().recOpt.float32; });
		fmt->left = true;
		fmt->dynamic = [] { return std::string(H().recOpt.float32 ? "32-bit float WAV" : "24-bit WAV"); };
		button(this, 246, 136, 98, 29, "Folder…", [] {
			char* p = osdialog_file(OSDIALOG_OPEN_DIR, H().recordings().c_str(), nullptr, nullptr);
			if (p) H().recOpt.folder = p, std::free(p);
		})->left = true;
		Btn* back = button(this, 246, 170, 200, 27, "Catch what was just played  ▾", [] { rewindMenu(menuHere()); });
		back->left = true, back->tint = hex(0x8CD6F5);
		Btn* mem = button(this, 246, 201, 200, 27, "", [] {
			ui::Menu* m = menuHere();
			for (int k : {0, 2, 5, 10, 15})
				m->addChild(createMenuItem(k ? string::f("The last %d minutes", k) : "Nothing", CHECKMARK(H().rewind->minutes == k), [k] { H().rewind->minutes = k; }));
			m->addChild(createMenuItem("Also keep each machine, separate", CHECKMARK(H().rewindAll), [] { H().rewindAll = !H().rewindAll; }));
		});
		mem->left = true;
		mem->dynamic = [] { const int k = H().rewind->minutes; return k ? string::f("Memory: %d min, %d MB  ▾", k, int(H().rewind->memory() >> 20)) : std::string("Memory: off  ▾"); };
		button(this, 348, 136, 98, 29, "Open it", [] { system::createDirectories(H().recordings()), system::openDirectory(H().recordings()); });
	}
	void draw(const DrawArgs& a) override {
		text(a.vg, 16, 18, "What", 13.f, hex(kDim));
		text(a.vg, 246, 18, "How", 13.f, hex(kDim));
		text(a.vg, 476, 18, "Files", 13.f, hex(kDim));
		std::string who;
		for (Item& i : H().items)
			if (H().armed.count(i.id)) who += (who.empty() ? "" : ", ") + (i.core ? std::string("MASTER") : i.name);
		float y = 44.f;
		const float w = box.size.x - 490.f;
		text(a.vg, 476, y, who.empty() ? "Nothing armed: it will be the master. The red dot of a machine, on the left, arms it." : "Armed: " + who, 14.f, hex(kText), NVG_ALIGN_LEFT, false, w);
		text(a.vg, 476, y += 22, "Each machine is taken before its mixer channel; the master, as you hear it.", 13.f, hex(kDim), NVG_ALIGN_LEFT, false, w);
		if (H().rec->lost()) text(a.vg, 476, y += 22, string::f("The disk could not keep up: %d samples lost", int(H().rec->lost())), 14.f, hex(kRed));
		y += 8;
		std::vector<std::string> done = H().caught;
		for (const std::string& f : H().rec->files()) done.push_back(f);
		std::reverse(done.begin(), done.end());  // the last one first
		for (size_t k = 0; k < done.size(); k++) {
			const std::string& f = done[k];
			if ((y += 19) > box.size.y - 12) break;
			if (y + 19 > box.size.y - 12 && k + 1 < done.size()) {
				text(a.vg, 476, y, string::f("and %d more, in the folder", int(done.size() - k)), 13.f, hex(kDim), NVG_ALIGN_LEFT, false, w);
				break;
			}
			text(a.vg, 476, y, system::getFilename(f), 13.f, hex(kText), NVG_ALIGN_LEFT, false, w);
		}
		Widget::draw(a);
	}
};

/// The curve of the headphones: a file of filters, where it goes.
static void phonesMenu() {
	auto* A = H().audio;
	ui::Menu* m = menuHere();
	const appeng::PhonesCurve* c = A->phones.curve();
	m->addChild(createMenuLabel(c ? c->name : std::string("Headphones made flat")));
	const char* const where[4] = {"Off", "On the master outputs", "On the phones outputs (CUE)", "On both"};
	for (int k = -1; k <= 2; k++) m->addChild(createMenuItem(where[k + 1], CHECKMARK(c ? A->phones.where == k : k < 0), [=] { A->phones.where = k; }, !c));
	m->addChild(new ui::MenuSeparator);
	m->addChild(createMenuItem("Load a curve (ParametricEQ.txt)…", "", [=] {
		osdialog_filters* f = osdialog_filters_parse("Filters of Equalizer APO or AutoEq:txt");
		DEFER({ osdialog_filters_free(f); });
		char* path = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, f);
		if (!path) return;
		DEFER({ std::free(path); });
		std::string text;
		try {
			if (system::getFileSize(path) < 65536) {
				const std::vector<uint8_t> b = system::readFile(path);
				text.assign(b.begin(), b.end());
			}
		}
		catch (std::exception&) {}
		std::unique_ptr<appeng::PhonesCurve> k = appeng::PhonesCurve::read(text);
		if (!k) return H().notice("No filter in this file. It takes a ParametricEQ.txt, as AutoEq and Equalizer APO write it", true);
		k->name = system::getStem(path);
		H().notice(string::f("%s: %d filters, on the master outputs", k->name.c_str(), int(k->f.size())));
		A->phones.set(std::move(k));
		if (A->phones.where < 0) A->phones.where = 0;
	}));
	m->addChild(createMenuLabel("AutoEq has one for most models. A stream of this PC's sound hears it too"));
}
struct Settings : widget::Widget {
	Btn* row(float x, float y, std::function<std::string()> v, Fn f, float w = 250.f) {
		Btn* b = button(this, x, y, w, 27, "", std::move(f));
		b->left = true, b->dynamic = std::move(v);
		return b;
	}
	Settings() {
		auto A = [] { return H().audio; };
		row(16, 34, [=] { return "Driver: " + (A()->driver ? A()->getDriverName() : std::string("none")) + "  ▾"; }, [=] {
			ui::Menu* m = menuHere();
			for (int id : audio::getDriverIds())
				m->addChild(createMenuItem(audio::getDriver(id)->getName(), CHECKMARK(id == A()->getDriverId()), [=] { A()->automatic = false, A()->setDriverId(id); }));
		});
		row(16, 65, [=] { return (A()->device ? A()->getDeviceName(A()->deviceId) : std::string("Choose the sound card")) + "  ▾"; }, [=] {
			ui::Menu* m = menuHere();
			m->addChild(createMenuItem("None", CHECKMARK(!A()->device), [=] { A()->automatic = false, A()->forget(); }));
			for (int id : A()->getDeviceIds())
				if (A()->getDeviceNumOutputs(id) > 0)
					m->addChild(createMenuItem(A()->getDeviceName(id), CHECKMARK(id == A()->deviceId), [=] {
						A()->automatic = false, A()->setDeviceId(id);
						if (!A()->device) H().notice("This card would not open (taken by another program?)", true);
					}));
		});
		row(16, 96, [=] { return string::f("%.0f Hz  ▾", A()->device ? A()->getSampleRate() : APP->engine->getSampleRate()); }, [=] {
			ui::Menu* m = menuHere();
			for (float r : A()->getSampleRates())
				if (r >= 44100.f) m->addChild(createMenuItem(string::f("%.0f Hz", r), CHECKMARK(r == A()->getSampleRate()), [=] { A()->setSampleRate(r); }));
		}, 122.f);
		row(144, 96, [=] { return string::f("Buffer: %d  ▾", A()->getBlockSize()); }, [=] {
			ui::Menu* m = menuHere();
			for (int b : A()->getBlockSizes())
				m->addChild(createMenuItem(string::f("%d  (%.1f ms)", b, 1000.f * b / std::max(1.f, A()->getSampleRate())), CHECKMARK(b == A()->getBlockSize()), [=] { A()->setBlockSize(b); }));
		}, 122.f);
		auto outs = [=](int now, std::function<void(int)> set, bool none) {
			ui::Menu* m = menuHere();
			if (none) m->addChild(createMenuItem("None", CHECKMARK(now < 0), [=] { set(-1); }));
			for (int k = 0; k + 1 < std::max(2, A()->device ? A()->device->getNumOutputs() : 2); k += 2)
				m->addChild(createMenuItem(string::f("Outputs %d-%d", k + 1, k + 2), CHECKMARK(now == k), [=] { set(k); }));
		};
		row(16, 127, [=] { return string::f("Master: %d-%d  ▾", A()->outputOffset + 1, A()->outputOffset + 2); }, [=] { outs(A()->outputOffset, [=](int k) { A()->outputOffset = k; }, false); }, 122.f);
		row(144, 127, [=] { const int c = A()->cueOut; return c < 0 ? std::string("Phones: none  ▾") : string::f("Phones: %d-%d  ▾", c + 1, c + 2); }, [=] { outs(A()->cueOut, [=](int k) { A()->cueOut = k; }, true); }, 122.f);
		Fader* v = put(this, new Fader, 16, 160, 250, 22);
		v->get = [=] { return A()->volume.load(); };
		v->set = [=](float x) { A()->volume = x; };
		v->home = 1.f;
		v->value = [=] { const float x = A()->volume; return x <= 0.f ? std::string("Volume: silent") : string::f("Volume: %.1f dB", 20.f * std::log10(x)); };
		row(16, 188, [] { return std::string("Card inputs  ▾"); }, [=] {
			ui::Menu* m = menuHere();
			m->addChild(createMenuLabel("Card inputs to channels"));
			const int n = A()->device ? std::min(8, A()->device->getNumInputs()) : 0;
			if (!n) m->addChild(createMenuLabel("This card has no input"));
			for (int i = 0; i < n; i++)
				m->addChild(createSubmenuItem(string::f("Input %d", i + 1), "", [=](ui::Menu* s) {
					auto& in = A()->in[i];
					s->addChild(createMenuItem("No channel", CHECKMARK(in.channel < 0), [=] { A()->in[i].channel = -1; }));
					for (int c = 0; c < 8; c++)
						s->addChild(createSubmenuItem(string::f("Channel %d", c + 1), CHECKMARK(in.channel == c), [=](ui::Menu* t) {
							const char* sides[] = {"Left", "Right", "Both"};
							for (int d : {2, 0, 1})
								t->addChild(createMenuItem(sides[d], CHECKMARK(A()->in[i].channel == c && A()->in[i].side == d), [=] { A()->in[i].side = d, A()->in[i].channel = c; }));
						}));
				}));
		}, 122.f);
		row(144, 188, [=] { return std::string(A()->phones.curve() && A()->phones.where >= 0 ? "Phones EQ: on  ▾" : "Phones EQ: off  ▾"); }, [=] { phonesMenu(); }, 122.f)
			->tip = "Your headphones made flat, with the curve measured for their model. What is recorded is not touched";
		// the engine
		row(300, 34, [] { const int t = appeng::settings().threads; return (t ? string::f("Cores: %d", t) : string::f("Cores: automatic (%d)", appeng::autoThreads())) + "  ▾"; }, [] {
			ui::Menu* m = menuHere();
			m->addChild(createMenuItem(string::f("Automatic (%d)", appeng::autoThreads()), CHECKMARK(appeng::settings().threads == 0), [] { appeng::settings().threads = 0; }));
			for (int k = 1; k <= std::max(1, appeng::fastCores()); k++)
				m->addChild(createMenuItem(string::f("%d", k), CHECKMARK(appeng::settings().threads == k), [k] { appeng::settings().threads = k; }));
		});
		row(300, 65, [] { return string::f("Internal block: %d samples  ▾", appeng::settings().quantum.load()); }, [] {
			ui::Menu* m = menuHere();
			for (int k : {16, 32, 64})
				m->addChild(createMenuItem(string::f("%d%s", k, k == 16 ? "  (tightest links)" : k == 64 ? "  (lightest)" : ""), CHECKMARK(appeng::settings().quantum == k), [k] { appeng::settings().quantum = k; }));
		});
		row(300, 96, [] { return string::f("Screen: %.0f fps  ▾", H().fps); }, [] {
			ui::Menu* m = menuHere();
			for (int k : {20, 30, 40, 60})
				m->addChild(createMenuItem(string::f("%d images/s", k), CHECKMARK(H().fps == k), [k] { H().fps = k; }));
		}, 122.f);
		row(428, 96, [] { return string::f("Encoders: %d %%  ▾", push::encoderPercent().load()); }, [] {
			ui::Menu* m = menuHere();
			m->addChild(createMenuLabel("Sensitivity of the Push encoders"));
			for (int k : {100, 90, 80, 70, 60, 50, 40})
				m->addChild(createMenuItem(string::f("%d %%%s", k, k == 100 ? "  (full)" : ""), CHECKMARK(push::encoderPercent() == k), [k] { push::encoderPercent() = k; }));
		}, 122.f);
		row(300, 189, [] { return string::f("Interface size: %.0f %%  ▾", settings::pixelRatio * 100.f); }, [] {
			ui::Menu* m = menuHere();
			for (int k : {100, 110, 125, 150, 175, 200})
				m->addChild(createMenuItem(string::f("%d %%", k), CHECKMARK(std::round(H().uiScale * 100.f) == k), [k] { H().uiScale = k / 100.f; }));
		});
		row(300, 127, [] { return std::string(APP->window->isFullScreen() ? "Window (F11)" : "Full screen (F11)"); }, [] { APP->window->setFullScreen(!APP->window->isFullScreen()); }, 122.f);
		row(428, 127, [] { return std::string(H().helpFrench ? "Help: French" : "Help: English"); }, [] { H().helpFrench = !H().helpFrench; }, 122.f);
		row(584, 189, [] { return std::string(H().followPush ? "The panel follows the Push: yes" : "The panel follows the Push: no"); }, [] { H().followPush = !H().followPush; }, 216.f);
		row(584, 158, [] { return std::string(push::trial23() ? "Push 2 and 3 (trial): on  ▾" : "Push 2 and 3 (trial): off  ▾"); }, [] {
			ui::Menu* m = menuHere();
			const std::string now = H().core ? appcore::push23Said(H().core->m) : "";
			m->addChild(createMenuItem("Use a Push 2 or a Push 3", CHECKMARK(push::trial23()), [] { H().push23(!push::trial23()); }));
			if (!now.empty()) m->addChild(createMenuLabel(now));
			m->addChild(createMenuLabel("Not tried on a real device yet. A Push 1 is taken first"));
		}, 216.f);
		row(300, 158, [] { return std::string("Reset counters"); }, [] { appeng::meter().late = 0, H().audio->clips = 0; }, 122.f);
		row(428, 158, [] { return std::string(H().door ? "Door: open" : "Door: closed"); }, [] {  // Porte.hpp
			H().door = !H().door;
			H().notice(H().door ? "Door open: another program on this PC can read and play Sylve" : "Door closed: nothing outside reads or plays Sylve any more");
		}, 122.f);
	}
	void draw(const DrawArgs& a) override {
		text(a.vg, 16, 18, "Sound", 13.f, hex(kDim));
		text(a.vg, 300, 18, "CPU and screen", 13.f, hex(kDim));
		text(a.vg, 584, 18, "Status", 13.f, hex(kDim));
		appeng::Meter& m = appeng::meter();
		struct L { std::string n, v; bool bad; };
		const auto* A = H().audio;
		const std::vector<L> rows = {
			{"Average CPU time", string::f("%.0f %%", pct(m.average)), m.average > 0.7f},
			{"Worst block", string::f("%.0f %%", pct(m.worst)), m.worst > 0.95f},
			{"Late blocks", string::f("%u", m.late.load()), m.late.load() > 0},
			{"Cores at work", string::f("%d", m.threads.load()), false},
			{"Total sound delay", string::f("%.1f ms", H().audio->latencyMs()), false},
			{"Clipped samples", string::f("%u", A->clips.load()), A->clips.load() > 0},
		};
		float y = 44.f;
		for (const L& l : rows) {
			text(a.vg, 584, y, l.n, 14.f, hex(kDim));
			text(a.vg, std::min(800.f, box.size.x - 14.f), y, l.v, 14.f, hex(l.bad ? kRed : kText), NVG_ALIGN_RIGHT, true);
			y += 20.f;
		}
		// who costs what
		std::vector<std::pair<float, Item*>> c;
		for (Item& i : H().items)
			if (auto* s = appeng::slotOf(i.m)) c.push_back({s->load.load(), &i});
		std::sort(c.begin(), c.end(), [](auto& p, auto& q) { return p.first > q.first; });
		const float x = 840.f, w = box.size.x - x - 16.f;
		if (w > 150.f) {
			text(a.vg, x, 18, "Per machine (share of a core)", 13.f, hex(kDim));
			y = 40.f;
			for (size_t k = 0; k < c.size() && k < 9; k++, y += 20.f) {
				text(a.vg, x, y, c[k].second->name, 13.f, hex(kText), NVG_ALIGN_LEFT, false, 84);
				const float len = w - 134.f;
				kit::box(a.vg, Rect(Vec(x + 90, y - 4), Vec(len, 8)), hex(kGround), 2.f);
				kit::box(a.vg, Rect(Vec(x + 90, y - 4), Vec(len * math::clamp(c[k].first * 2.f, 0.f, 1.f), 8)), c[k].second->color, 2.f);
				text(a.vg, x + w, y, string::f("%.1f %%", pct(c[k].first)), 13.f, hex(kDim), NVG_ALIGN_RIGHT);
			}
		}
		Widget::draw(a);
	}
};

#include "Xl.inl"

struct Deck : widget::OpaqueWidget {
	static constexpr int kPages = 8;
	widget::Widget* pages[kPages];
	Btn* tabs[kPages];
	/// The top of the deck: dragged, it is higher or lower, down to folded, and up again; a double click puts it back.
	struct Grip : widget::OpaqueWidget {
		float grab = 0.f, was = 0.f;
		double last = -1.0;
		bool hover = false;
		static float& own() { return deck == 6 ? H().notesHeight : H().deckHeight; }
		void onEnter(const EnterEvent&) override { hover = true; }
		void onLeave(const LeaveEvent&) override { hover = false; }
		void onHover(const HoverEvent& e) override {
			OpaqueWidget::onHover(e);
			shell::cursor(1);
		}
		void onButton(const ButtonEvent& e) override {
			OpaqueWidget::onButton(e);
			if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
			const double now = system::getTime();
			if (now - last < 0.3) {
				if (deck < 0) page(H().deckAt);
				own() = 0.f, fit = true;
			}
			last = now;
		}
		void onDragStart(const DragStartEvent& e) override {
			sizing = e.button == GLFW_MOUSE_BUTTON_LEFT;
			grab = deckHigh(APP->scene->box.size.y) + APP->scene->mousePos.y, was = own();
		}
		void onDragMove(const DragMoveEvent& e) override {
			if (!sizing || std::fabs(e.mouseDelta.y) < 0.01f) return;
			const float want = grab - APP->scene->mousePos.y;
			if (deck < 0) {  // pulled up: the page left last
				if (want < 0.5f * deckLeast(H().deckAt) + 10.f) return;
				page(H().deckAt), was = own();
			}
			else if (want < 0.5f * deckLeast(deck)) return own() = was, page(-1);  // open again, it has the height of before
			own() = std::max(1.f, want);
			own() = deckHigh(APP->scene->box.size.y);
			shell::cursor(1);
		}
		void onDragEnd(const DragEndEvent& e) override { sizing = false, fit = true; }
		void draw(const DrawArgs& a) override {
			if (box.size.y < kTabs) return;  // the edge above the tabs is taken too, without the drawing
			const float x = std::max(box.size.x / 2.f - 20.f, 0.f);
			for (int k = 0; k < 3; k++) kit::box(a.vg, Rect(Vec(x, 11.f + k * 5.f), Vec(40, 2)), hex(hover || sizing ? kAccent : kFaint), 1.f);
		}
	};
	Grip *grip, *edge;
	/// Always at the same place: the deck folded to its tabs, then open again as it was.
	struct Fold : Btn {
		void draw(const DrawArgs& a) override {
			const Rect r = box.zeroPos();
			kit::box(a.vg, r, hex(hover ? kHover : kRaised), 5.f);
			text(a.vg, 10.f, r.size.y / 2 + 0.5f, dynamic(), 13.f, hex(kText));
			const float x = r.size.x - 14.f, y = r.size.y / 2, d = deck < 0 ? -1.f : 1.f;
			nvgBeginPath(a.vg);
			nvgMoveTo(a.vg, x - 5.f, y - 3.f * d), nvgLineTo(a.vg, x + 5.f, y - 3.f * d), nvgLineTo(a.vg, x, y + 3.f * d);
			nvgClosePath(a.vg);
			nvgFillColor(a.vg, hex(hover ? kAccent : kDim));
			nvgFill(a.vg);
		}
	}* fold;
	static constexpr float kFold = 66.f;
	Deck() {
		const char* n[kPages] = {"MIXER", "SOUNDS", "RECORDING", "SETTINGS", "XL AND MACROS", "KEYBOARD", "NOTES", "MIDI"};
		for (int k = 0; k < kPages; k++) {
			Btn* b = button(this, 0, 5, 10, 25, n[k], [k] { page(deck == k ? -1 : k); });
			b->lit = [k] { return deck == k; };
			b->flat = true, b->size = 13.f;
			tabs[k] = b;
		}
		pages[0] = new Mixer, pages[1] = new Sounds, pages[2] = new Recording, pages[3] = new Settings, pages[4] = new XlPage, pages[5] = createPlay(), pages[6] = createNotes(), pages[7] = createMidi();
		static const char* const say[kPages] = {"How loud each machine is, left or right, mute, solo", "The sounds you kept, and the factory ones", "Record what plays, keep what was just played", "The sound card, the CPU, the screen, the help",
		                                        "The Launch Control XL and the macros", "Play the machine shown with the letters of the keyboard", "The notes of the machine shown, big: click to write", "The knobs, faders and buttons of any MIDI controller"};
		for (int k = 0; k < kPages; k++) addChild(pages[k]), pages[k]->visible = false, tabs[k]->tip = say[k];
		grip = put(this, new Grip, 0, 0, 10, kTabs), edge = put(this, new Grip, 0, 0, 10, 5);
		fold = put(this, new Fold, 0, 5, kFold, 25);
		fold->dynamic = [] { return std::string(deck < 0 ? "SHOW" : "HIDE"); };
		fold->tip = "Fold this bar to its tabs, or open it again\nIts top edge is dragged too: higher, lower, folded";
		fold->action = [] { page(deck < 0 ? H().deckAt : -1); };
	}
	void step() override {
		playShown(deck == 5), notesShown(deck == 6);
		fold->box.pos.x = box.size.x - kFold - 10.f;
		static constexpr float kTabW[kPages] = {72, 70, 92, 80, 118, 88, 66, 52};
		float all = 0.f, x = 12.f;
		for (float w : kTabW) all += w;
		const float k1 = std::min(1.f, std::max(0.3f, (fold->box.pos.x - x - 4.f * kPages) / all));  // a narrow window: closer
		for (int k : {0, 6, 1, 4, 7, 2, 3, 5}) tabs[k]->box.pos.x = x, tabs[k]->box.size.x = kTabW[k] * k1, x += kTabW[k] * k1 + 4.f;
		grip->box.pos.x = x;
		grip->box.size.x = std::max(0.f, fold->box.pos.x - 4.f - grip->box.pos.x), edge->box.size.x = box.size.x;
		for (int k = 0; k < kPages; k++) {
			pages[k]->visible = deck == k && (k != 3 || H().audio);  // the robot renders the sound itself: no card to set
			pages[k]->box = Rect(Vec(0, kTabs), box.size.minus(Vec(0, kTabs)));
		}
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kPanel), 0.f);
		kit::box(a.vg, Rect(Vec(), Vec(box.size.x, 1)), hex(kLine), 0.f);
		OpaqueWidget::draw(a);
	}
};

// -------------------------------------------------------------- the gallery

struct Gallery : widget::OpaqueWidget {
	struct Tile : widget::OpaqueWidget, appcore::Spots {
		plugin::Model* model;
		int group = 0;
		bool hover = false;
		bool spot(const char* word, Rect& out) override { return same(word, host::label(model).c_str()) && place(this, box.zeroPos(), out); }
		void onEnter(const EnterEvent&) override { hover = true; }
		void onLeave(const LeaveEvent&) override { hover = false; }
		void onButton(const ButtonEvent& e) override {
			OpaqueWidget::onButton(e);
			if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
			if (model->slug == "Seve" && H().seve.m) return gallery(false), seve(true);  // always there
			engine::Module* m = host::isAux(model->slug) ? H().addGuest(model->slug, chosen) : H().add(model->slug);
			if (m) H().refresh(), select(m->id);
			if (Instrument* i = m && !host::isAux(model->slug) ? dynamic_cast<Instrument*>(m) : nullptr) {
				auto* p = H().core ? dynamic_cast<VirtualPushHost*>(H().core->m) : nullptr;
				H().notice(host::label(model) + " added." + (!i->rackGenHas() ? "" : p && p->connected() ? " It is empty. On the Push: its button under the screen, then Shift + New" : " It is empty: GEN on its panel writes a first pattern, or play it from KEYBOARD"));
			}
			gallery(false);
		}
		void draw(const DrawArgs& a) override {
			const NVGcolor c = host::color(model);
			kit::box(a.vg, box.zeroPos(), hex(hover ? kHover : kRaised), 8.f);
			kit::box(a.vg, Rect(Vec(0, 10), Vec(3, box.size.y - 20)), c, 1.5f);
			text(a.vg, 16, box.size.y * 0.35f, host::label(model), 17.f, c, NVG_ALIGN_LEFT, true);
			text(a.vg, 16, box.size.y * 0.71f, host::about(model->slug), 13.f, hex(kDim), NVG_ALIGN_LEFT, false, box.size.x - 26);
		}
	};
	Gallery() {
		std::vector<Tile*> v;
		for (plugin::Model* m : plugin::plugins[0]->models) {
			auto* t = new Tile;
			t->model = m;
			t->group = host::isAux(m->slug) ? 2 : std::strstr(" Orage Ecorce Confluence Luciole Seve Sentier ", (" " + m->slug + " ").c_str()) ? 1 : 0;
			v.push_back(t);
		}
		std::stable_sort(v.begin(), v.end(), [](Tile* a, Tile* b) { return a->group < b->group; });
		for (Tile* t : v) addChild(t);
	}
	static constexpr float kHead = 26.f;
	void step() override {
		const float g = box.size.y < 680.f ? 6.f : 10.f;
		const int cols = math::clamp(int((box.size.x - 40) / (270.f + g)), 1, 4);
		const float w = std::min(292.f, (box.size.x - 40.f + g) / cols - g);
		int n[3] = {}, rows = 0;
		for (Widget* c : children) n[static_cast<Tile*>(c)->group]++;
		for (int k : n) rows += (k + cols - 1) / cols;
		const float h = math::clamp((box.size.y - 80.f - 3 * kHead) / std::max(1, rows) - g, 38.f, 62.f);  // all of them, on a small window too
		const Vec o((box.size.x - cols * (w + g) + g) / 2, std::max(60.f, (box.size.y - rows * (h + g) - 3 * kHead) / 2));
		limit = std::max(0.f, o.y + rows * (h + g) + 3 * kHead + 12.f - box.size.y);
		offset = math::clamp(offset, 0.f, limit);
		float y = o.y - offset;
		int k = 0, in = -1;
		for (Widget* c : children) {
			const int now = static_cast<Tile*>(c)->group;
			if (now != in) {
				if (in >= 0) y += (n[in] + cols - 1) / cols * (h + g);
				in = now, k = 0, y += kHead, heads[now] = Vec(o.x, y - 13.f);
			}
			c->box = Rect(Vec(o.x + (k % cols) * (w + g), y + (k / cols) * (h + g)), Vec(w, h));
			k++;
		}
		OpaqueWidget::step();
	}
	Vec heads[3];
	float offset = 0.f, limit = 0.f;
	void onHoverScroll(const HoverScrollEvent& e) override {
		offset = math::clamp(offset - e.scrollDelta.y, 0.f, limit);
		e.consume(this);
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && e.getTarget() == this) gallery(false);
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kGround, 0.94f), 0.f);
		if (limit > 0.f) {
			const float h = box.size.y - 16.f, thumb = h * h / (h + limit);
			kit::box(a.vg, Rect(Vec(box.size.x - 12.f, 8.f + (h - thumb) * offset / limit), Vec(5.f, thumb)), hex(kDim), 2.f);
		}
		if (!children.empty()) text(a.vg, children.front()->box.pos.x, children.front()->box.pos.y - kHead - 18, "Add a machine", 22.f, hex(kText), NVG_ALIGN_LEFT, true);
		static const char* const kHeads[3] = {"MACHINES: they play", "EFFECTS, MIX, PICTURE", "GUESTS: they play the machine shown"};
		for (int i = 0; i < 3; i++)
			if (heads[i].x > 0.f) text(a.vg, heads[i].x, heads[i].y, kHeads[i], 13.f, hex(kDim), NVG_ALIGN_LEFT, true);
		OpaqueWidget::draw(a);
	}
};
/// A few words to the author, without a browser or an account. Nothing leaves before SEND.
struct Feedback : widget::OpaqueWidget {
	Area* words;
	Field* contact;
	Btn *send, *close;
	int kind = 0, focus = 0;
	std::string about;
	static constexpr const char* kKinds[3] = {"Problem", "Idea", "I like"};
	Feedback() {
		for (int k = 0; k < 3; k++) {
			Btn* b = button(this, 0, 0, 0, 0, kKinds[k], [this, k] { kind = k, focus = 2; });
			b->lit = [this, k] { return kind == k; };
			kinds[k] = b;
		}
		words = new Area, addChild(words);
		words->placeholder = "What happened, or what would make it better?";
		contact = new Field, addChild(contact);
		contact->placeholder = "Optional: where to answer you";
		contact->enter = [this] { go(); };
		send = button(this, 0, 0, 0, 0, "", [this] { go(); });
		send->dynamic = [] { return std::string(feedbackpost::state() == 1 ? "SENDING" : "SEND"); };
		send->lit = [this] { return send->enabled(); };
		send->enabled = [this] { return feedbackpost::state() != 1 && !string::trim(words->text).empty(); };
		send->tint = hex(kGreen), send->bold = true;
		close = button(this, 0, 0, 0, 0, "CLOSE", [] { feedback(false); });
	}
	Btn* kinds[3];
	void go() {
		if (!send->enabled()) return;
		feedbackpost::send({kKinds[kind], string::trim(words->text), string::trim(contact->text), about});
	}
	Rect card() const { return Rect(Vec(std::round((box.size.x - 620) / 2), std::round((box.size.y - 440) / 2)), Vec(620, 440)); }
	void step() override {
		const Vec o = card().pos;
		about = "Sylve " SYLVE_VERSION + (cur() ? ", " + cur()->name : std::string());
		for (int k = 0; k < 3; k++) kinds[k]->box = Rect(o.plus(Vec(24 + k * 104, 62)), Vec(96, 32));
		words->box = Rect(o.plus(Vec(24, 108)), Vec(572, 190));
		contact->box = Rect(o.plus(Vec(24, 310)), Vec(572, 32));
		close->box = Rect(o.plus(Vec(388, 388)), Vec(96, 34));
		send->box = Rect(o.plus(Vec(492, 388)), Vec(104, 34));
		if (focus > 0 && !--focus) APP->event->setSelectedWidget(words);  // after the click that opened the window
		OpaqueWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && !card().contains(e.pos)) feedback(false);
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kGround, 0.8f), 0.f);
		const Rect c = card();
		kit::box(a.vg, c, hex(kPanel), 10.f);
		frame(a.vg, c, hex(kLine), 10.f);
		text(a.vg, c.pos.x + 24, c.pos.y + 34, "Tell me what to make better", 21.f, hex(kText), NVG_ALIGN_LEFT, true);
		text(a.vg, c.pos.x + 24, c.pos.y + 362, "Sent with it: " + about + ". Nothing else, and nothing before SEND.", 13.f, hex(kDim));
		OpaqueWidget::draw(a);
	}
};
/// What Rack's rack opens by itself (a right click on its empty part).
struct BrowserStub : widget::Widget {
	void onShow(const ShowEvent&) override { hide(), gallery(true); }
};

struct Foot : widget::OpaqueWidget {
	bool lost() const { return noCard() && system::getTime() - H().noticeAt >= 12.0; }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && lost()) page(3);
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kGround), 0.f);
		const double age = system::getTime() - H().noticeAt;
		const float y = box.size.y / 2 + 0.5f;
		if (age < 12.0) text(a.vg, 12, y, H().noticeText, 13.f, alpha(hex(H().noticeBad ? kRed : kText), age > 11.0 ? float(12.0 - age) : 1.f), NVG_ALIGN_LEFT, false, box.size.x - 24);
		else if (lost()) text(a.vg, 12, y, "No sound: no sound card is open. Click here to choose one.", 13.f, hex(kRed), NVG_ALIGN_LEFT, true, box.size.x - 24);
		else if (control::learning()) text(a.vg, 12, y, "LEARN (MIDI) is on     " + control::says() + "     Esc: finish", 13.f, hex(kAccent), NVG_ALIGN_LEFT, false, box.size.x - 24);
		else if (playOpen()) text(a.vg, 12, y, "KEYBOARD is open: the letters play, H, F, L... wait until it is closed     Shift: harder     Left / right: octave     Up / down: rows     Space: play / stop     Tab: next machine     Ctrl+Z: undo", 13.f, hex(kAccent), NVG_ALIGN_LEFT, false, box.size.x - 24);
		else if (const std::string h = pageHint(); !h.empty()) text(a.vg, 12, y, h, 13.f, hex(kText), NVG_ALIGN_LEFT, false, box.size.x - 24);
		else text(a.vg, 12, y, "H: help     Space: play / stop     R: record     Tab: next machine     F4: whole rack     L: links     S: sève     A: arrangement     K: catch up     G: freeze     Ctrl + wheel: zoom     Right click: every setting", 13.f, hex(kFaint), NVG_ALIGN_LEFT, false, box.size.x - 24);
	}
};

// --------------------------------------------------------------- the window

/// Over the machine shown alone: Rack's own keys on it (removed, everything at random, switched off, its
/// cables pulled, doubled), under the mouse and without a word, are those of the whole rack only, by the old panels.
struct RackKeys : widget::Widget {
	void onHoverKey(const HoverKeyEvent& e) override {
		if (rackMode || (e.action != GLFW_PRESS && e.action != GLFW_REPEAT)) return;
		const bool gone = e.isKeyCommand(GLFW_KEY_DELETE) || e.isKeyCommand(GLFW_KEY_BACKSPACE);
		bool other = false;
		for (int k : {GLFW_KEY_R, GLFW_KEY_E, GLFW_KEY_I, GLFW_KEY_U, GLFW_KEY_D}) other = other || e.isKeyCommand(k, RACK_MOD_CTRL);
		other = other || e.isKeyCommand(GLFW_KEY_D, RACK_MOD_CTRL | GLFW_MOD_SHIFT);
		if (!gone && !other) return;
		if (Item* i = cur()) H().notice(gone ? "Nothing removed. To remove " + i->name + ": right click on it, in the list" : std::string(H().panels ? "This key acts on a machine in the whole rack (F4). Here: r" : "R") + "ight click on " + i->name + ", in the list");
		e.consume(this);
	}
};

struct Root : app::Scene {
	Top* top;
	List* list;
	Deck* deckW;
	Foot* foot;
	Gallery* gal;
	Feedback* fb;
	widget::Widget *linksW, *arrW, *seveW, *decksW, *pagesW, *wallW, *scenesW, *banner, *wel, *tourW, *barW, *helpW, *soundsW, *finderW, *light, *exportW;
	Btn *addB, *soloB;
	widget::Widget* rail = nullptr;
	RackKeys* keysW;
	Rect stage;
	bool fitted = false;  // in this frame
	double saveAt = 0.0, startAt = system::getTime() + 5.0;
	Root() {
		for (Widget* w : rack->children)
			if (dynamic_cast<app::RailWidget*>(w)) rail = w;
		menulook::theme();
		addChild(keysW = new RackKeys);
		list = new List, addChild(list);
		addB = button(this, 0, 0, 10, 10, "+  Add a machine", [] { gallery(true); });
		soloB = button(this, 0, 0, 10, 10, "", [] {  // a solo forgotten: all the others silent, and nothing says why
			const auto gesture = appcore::nextMixGesture();
			for (Item& i : H().items) if (i.ch.solo >= 0 && param(i.ch.solo) > 0.5f) turnParam(i.ch.solo, 0.f, gesture);
		});
		soloB->dynamic = [] {
			std::string s;
			for (Item& i : H().items) if (i.ch.solo >= 0 && param(i.ch.solo) > 0.5f) s += (s.empty() ? "" : ", ") + i.name;
			return "SOLO  " + s + "   ×";
		};
		soloB->lit = [] { return true; };
		soloB->size = 13.f, soloB->tip = "Only this is heard, the others are silent\nclick = everyone is heard again";
		linksW = createLinks(), addChild(linksW), linksW->hide();
		arrW = createArrangement(), addChild(arrW), arrW->hide();
		seveW = createSeve(), addChild(seveW), seveW->hide();
		decksW = createDecks(), addChild(decksW), decksW->hide();
		pagesW = createPages(), addChild(pagesW), pagesW->hide();
		wallW = createWall(), addChild(wallW), wallW->hide();  // after the pages: it takes them
		scenesW = createSceneLights(), addChild(scenesW), scenesW->hide();
		banner = createBanner(), addChild(banner), banner->hide();
		barW = createBar(), addChild(barW);
		helpW = createHelp(), addChild(helpW), helpW->hide();
		deckW = new Deck, addChild(deckW);
		top = new Top, addChild(top);
		foot = new Foot, addChild(foot);
		light = createLight(), addChild(light);
		soundsW = createSoundList(), addChild(soundsW), soundsW->hide();
		finderW = createFinder(), addChild(finderW), finderW->hide();
		tourW = createTour(), addChild(tourW);
		gal = new Gallery, addChild(gal);
		gal->hide();
		fb = new Feedback, addChild(fb);
		fb->hide();
		wel = createWelcome(), addChild(wel), wel->hide();
		exportW = createExport(), addChild(exportW), exportW->hide();
		menuBar = new widget::Widget, menuBar->hide(), addChild(menuBar);
		browser = new BrowserStub, browser->hide(), addChild(browser);
		saveAt = system::getTime() + 20.0;
	}
	void step() override {
		H().refresh();
		H().keepSeve();
		H().keep();
		undoLook();
		appcore::looksAt(cur() ? cur()->m : nullptr);
		if (!cur() && !H().items.empty()) {
			Item* first = nullptr;
			for (Item& i : H().items)
				if (!i.core && !first) first = &i;
			select(first ? first->id : H().items[0].id);
		}
		follow();
		{
			Item* i = H().find(played());
			keys::target(i ? i->id : -1, i ? i->m->model->slug : "");
			keys::step(system::getTime());
		}
		const float w = box.size.x, h = box.size.y, d = deckHigh(h);
		if (!linksOpen() && !arrangementOpen() && !seveOpen()) {  // kept for the next time; a big page folds it too, and gives it back
			H().deckShut = deck < 0;
			if (deck >= 0) H().deckAt = deck;
		}
		top->box = Rect(Vec(), Vec(w, kTop));
		foot->box = Rect(Vec(0, h - kFoot), Vec(w, kFoot));
		soloB->visible = soloed();
		soloB->box = Rect(Vec(8, h - kFoot - 76), Vec(kSide - 16, 30));
		list->box = Rect(Vec(0, kTop), Vec(kSide, h - kTop - kFoot - (soloB->visible ? 82 : 46)));
		addB->box = Rect(Vec(8, h - kFoot - 40), Vec(kSide - 16, 32));
		deckW->box = Rect(Vec(kSide, h - kFoot - d), Vec(w - kSide, d));
		gal->box = fb->box = wel->box = tourW->box = light->box = soundsW->box = finderW->box = exportW->box = Rect(Vec(), box.size);
		soundsW->visible = soundListOpen(), finderW->visible = finderOpen();
		tourW->visible = tourOpen() && !finderW->visible && !gal->visible && !fb->visible && !wel->visible;
		if (const int st = feedbackpost::state(); st > 1) {  // the answer came
			feedbackpost::seen();
			if (st == 2) fb->words->setText(""), feedback(false);
			H().notice(st == 2 ? "Thank you, it is sent." : "No answer from the internet: your words stay in the window and in feedback.txt. SEND tries again.", st != 2);
		}
		helpW->visible = helpOpen();
		const float keeps = linksOpen() || arrangementOpen() ? 900.f : 430.f;  // what their buttons need, side by side
		const float hw = helpW->visible ? std::min(H().helpWidth, std::max(280.f, w - kSide - keeps)) : 0.f;
		helpW->box = Rect(Vec(w - hw, kTop), Vec(hw, h - kTop - kFoot - d));
		const bool decks = !rackMode && !linksOpen() && !arrangementOpen() && !seveOpen() && decksHere();  // CONFLUENCE: its page, over the whole place
		const bool page = !decks && (!rackMode || seveOpen()) && !linksOpen() && !arrangementOpen() && pageHere();  // SÈVE has its own too
		barW->visible = !decks && !rackMode && !linksOpen() && !arrangementOpen() && !seveOpen() && barWanted();
		barW->box = Rect(Vec(kSide, kTop), Vec(w - kSide - hw, 30));
		const float bh = barW->visible ? barW->box.size.y : 0.f;
		const Rect s(Vec(kSide, kTop + bh), Vec(w - kSide - hw, h - kTop - bh - kFoot - d));
		if (!(s.size.x == stage.size.x && s.size.y == stage.size.y)) fit = true;
		stage = s;
		rackScroll->box = s;
		const bool wall = rackMode && !H().panels && !linksOpen() && !arrangementOpen() && !seveOpen();  // the pages of all of them, where the panels were
		rackScroll->visible = !decks && !page && !wall && !linksOpen() && !arrangementOpen() && !seveOpen();
		scenesW->visible = rackScroll->visible && !rackMode, scenesW->box = s;
		const Rect wide(s.pos, Vec(std::max(s.size.x, std::min(w - kSide, 900.f)), s.size.y));  // in a small window the help lies over their end
		linksW->visible = linksOpen(), linksW->box = wide;
		arrW->visible = arrangementOpen(), arrW->box = wide;
		arrangementStep();
		midiStep();
		shareStep();
		{  // one LEARN at a time: the last one asked
			static bool was = false, other = false;
			const bool xl = MouseLearn::on();
			if (control::learning() && xl && !was) MouseLearn::stop();
			else if (control::learning() && xl && !other) control::learn(false);
			was = control::learning(), other = xl;
		}
		exportStep();
		imageStep();
		banner->visible = linkArmed() && !linkTaken() && !linksOpen() && !arrangementOpen() && !seveOpen();
		seveW->visible = seveOpen() && !page, seveW->box = s;  // the old one, when its page is not there or not wanted
		decksW->visible = decks, decksW->box = s;
		pagesW->visible = page, pagesW->box = s;
		wallW->visible = wall, wallW->box = s;
		decksStep();
		banner->box = Rect(s.pos.plus(Vec(12, 10)), Vec(std::min(760.f, s.size.x - 24.f), 34));
		rackScroll->hideScrollbars = !rackMode;
		keysW->box = rackScroll->box;
		if (rail) rail->visible = false;
		// One machine shown: its own cables are seen, one pulled there by mistake too; the others, in the whole rack.
		for (Widget* w : rack->getCableContainer()->children)
			if (auto* cw = dynamic_cast<app::CableWidget*>(w)) {
				auto mine = [](app::PortWidget* p) { return p && p->module && p->module->id == chosen; };
				cw->visible = rackMode || !cw->isComplete() || mine(cw->inputPort) || mine(cw->outputPort);
				cw->inputPlug->visible = cw->outputPlug->visible = cw->visible;
			}
		for (Item& i : H().items) i.mw->visible = rackMode || i.id == chosen;
		if (Item& v = H().seve; v.mw) {  // an old session with cables on it: seen with the rack
			bool wired = false;
			for (auto& p : v.m->outputs) wired = wired || p.isConnected();
			for (auto& p : v.m->inputs) wired = wired || p.isConnected();
			v.mw->visible = rackMode && wired;
		}
		fitted = fit && s.size.x > 50 && s.size.y > 50;
		if (fitted) {
			fit = false;
			if (rackMode) {  // all of them, but the SÈVE that is not shown
				Rect b;
				for (Widget* m : rack->getModuleContainer()->children)
					if (m->visible) b = b.size.x > 0.f ? b.expand(m->box) : m->box;
				if (b.size.x > 0.f) rackScroll->zoomToBound(b);
			}
			else if (Item* i = cur()) rackScroll->zoomToBound(i->mw->box.shrink(Vec(24.f - kAround, 24.f - kAround)));  // Rack grows it by 24
		}
		settings::frameRateLimit = (playOpen() || exporting()) && H().fps > 0.f ? std::max(H().fps, 60.f) : H().fps;  // a key is heard at the next image; an export waits for the machines' services
		// Keep the requested zoom for when the window grows again.
		int fw = 0, fh = 0;
		glfwGetFramebufferSize(APP->window->win, &fw, &fh);
		if (fw > 0 && fh > 0) {
			const float zoom = std::min(H().uiScale, std::min(fw / 910.f, fh / 512.f));
			if (settings::pixelRatio != zoom) settings::pixelRatio = zoom, fit = true;
		}
		const double now = system::getTime();
		if (startAt > 0.0 && now > startAt) startAt = 0.0, appeng::meter().late = 0;  // the first blocks, everything still cold
		static uint32_t told = 0;
		appeng::LateLog& log = appeng::lateLog();
		for (const uint32_t n = log.count.load(std::memory_order_acquire); told < n; told++) {
			if (n - told > 32) told = n - 32;
			const appeng::Late& l = log.l[told % 32];
			Item* i = H().find(l.module);
			INFO("Late block: %.0f %%, wait %.0f %%, the longest %s %.0f %% in a quantum of %d", pct(l.used), pct(l.wait), i ? i->name.c_str() : "?", pct(l.top), l.quantum);
		}
		holdMachine();
		shape();
		mouseLearn().step();
		if (H().raiseAt > 0.0 && now > H().raiseAt) H().raise();
		if (H().audio && !exporting()) H().audio->service(now);  // a card found again would change the rate
		if (H().audio && now > saveAt && !exporting() && H().genReady()) {
			saveAt = now + 20.0;
			APP->patch->saveAutosave();
			settings::save();
			H().saveSettings();
			static double copyAt = now + 160.0, writeAt = now + 40.0;
			if (now > writeAt) writeAt = now + 60.0, H().autoSave();
			if (now > copyAt) copyAt = now + 180.0, H().keepCopy();
		}
		Widget::step();
	}
	/// The mouse has the shape of what it can do there.
	void shape() {
		static GLFWcursor* made[4] = {};
		static const int kind[4] = {GLFW_ARROW_CURSOR, GLFW_VRESIZE_CURSOR, GLFW_HRESIZE_CURSOR, GLFW_HAND_CURSOR};
		static int now = 0;
		const int want = math::clamp(cursorWant, 0, 3);
		if (want == now || APP->window->isCursorLocked()) return;
		now = want;
		if (want && !made[want]) made[want] = glfwCreateStandardCursor(kind[want]);
		glfwSetCursor(APP->window->win, want ? made[want] : nullptr);
	}
	void onHover(const HoverEvent& e) override {
		cursorWant = 0;
		Scene::onHover(e);
		Widget* t = cursorWant ? nullptr : e.getTarget();
		if (!t) return;
		if (auto* s = dynamic_cast<appcore::Spots*>(t)) cursorWant = s->grip();
		else if (auto* k = dynamic_cast<app::Knob*>(t)) cursorWant = k->horizontal ? 2 : 1;
	}
	/// The machine the Push goes to is the one shown (and the one G freezes). A click
	/// on another card holds until the Push goes elsewhere.
	void follow() {
		static int64_t seen = -1;
		int64_t now = -1;
		for (Item& i : H().items)
			if (auto* m = dynamic_cast<Instrument*>(i.m))
				if (m->focused.load()) now = i.id;
		if (now < 0 || now == seen || APP->event->getDraggedWidget()) return;  // held by the mouse: seen when it lets go
		seen = now;
		if (!H().followPush || now == chosen) return;
		chosen = now;
		if (!rackMode) fit = true;
	}
	/// One machine on the screen: a drag beside its panel neither selects it nor
	/// scrolls it away; panned out of sight, it comes back.
	void holdMachine() {
		static math::Vec kept;
		settings::lockModules = !rackMode;  // a drag on a panel does not move the machine
		if (rackMode) return;
		widget::Widget* d = APP->event->getDraggedWidget();
		static bool pulled = false;  // the frame after too: Rack's scroll comes later in the frame
		if (fitted) {  // the stage has just changed, under the mouse too: the deck, the help dragged
			kept = rackScroll->offset, pulled = false;
			return;
		}
		static float zoom = 0.f;
		if ((d && d != rackScroll) || (pulled && !d)) rackScroll->offset = kept;
		else if (Item* i = d ? nullptr : cur(); i && rackScroll->getZoom() == zoom) {  // all of it is seen: the wheel beside a setting has nowhere to go
			const Vec s = i->mw->box.size.mult(zoom);
			if (s.x <= rackScroll->box.size.x + 1.f && s.y <= rackScroll->box.size.y + 1.f) rackScroll->offset = kept;
		}
		zoom = rackScroll->getZoom();
		pulled = d && d != rackScroll;
		kept = rackScroll->offset;
		if (rack->hasSelection()) rack->deselectAll();
		Item* i = cur();
		if (!i || d || fit) return;
		const float z = rackScroll->getZoom();
		const Rect p(i->mw->box.pos.mult(z).minus(rackScroll->offset), i->mw->box.size.mult(z)), v = p.intersect(Rect(Vec(), rackScroll->box.size));
		if (v.size.x < 0.2f * std::min(p.size.x, rackScroll->box.size.x) || v.size.y < 0.2f * std::min(p.size.y, rackScroll->box.size.y)) fit = true;
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(0x0A0806), 0.f);
		kit::box(a.vg, Rect(Vec(0, kTop), Vec(kSide, box.size.y - kTop)), hex(kPanel), 0.f);
		kit::box(a.vg, Rect(Vec(kSide - 1, kTop), Vec(1, box.size.y - kTop - kFoot)), hex(kLine), 0.f);
		Widget::draw(a);
	}
	void next(int dir) {
		auto& v = H().items;
		if (v.empty()) return;
		int k = 0;
		for (size_t i = 0; i < v.size(); i++)
			if (v[i].id == chosen) k = int(i);
		select(v[(k + dir + v.size()) % v.size()].id);
	}
	void onHoverKey(const HoverKeyEvent& e) override {
		if (exporting() && e.action != GLFW_RELEASE) {
			if (e.isKeyCommand(GLFW_KEY_ESCAPE)) exportCancel();
			return e.consume(this);
		}
		if (fb->visible && e.action != GLFW_RELEASE) {  // what is typed there never plays with the music behind
			if (e.isKeyCommand(GLFW_KEY_ESCAPE)) feedback(false);
			return e.consume(this);
		}
		if (e.action == GLFW_PRESS && e.isKeyCommand(GLFW_KEY_ESCAPE)) {  // the menu on top first, then the page under it
			bool menu = false;
			for (Widget* c : children)
				if (dynamic_cast<ui::MenuOverlay*>(c) && !c->requestedDelete) c->requestDelete(), menu = true;
			if (menu) return e.consume(this);
		}
		if (menulook::key(e)) return e.consume(this);
		if (finderKey(e)) return e.consume(this);
		if (pageKeys(e)) return e.consume(this);
		if (e.isKeyCommand(GLFW_KEY_TAB) || e.isKeyCommand(GLFW_KEY_TAB, GLFW_MOD_SHIFT))  // a menu open is about the machine shown: it stays
			for (Widget* c : children)
				if (dynamic_cast<ui::MenuOverlay*>(c) && !c->requestedDelete) return e.consume(this);
		if (e.action == GLFW_PRESS) {
			auto is = [&](int key, int mods = 0) { return e.isKeyCommand(key, mods); };
			bool done = true;
			if (is(GLFW_KEY_ESCAPE) && gal->visible) gallery(false);
			else if (is(GLFW_KEY_ESCAPE) && wel->visible) welcome(false);
			else if (is(GLFW_KEY_ESCAPE) && soundListOpen()) soundList(false);
			else if (is(GLFW_KEY_F1)) help(!helpOpen());
			else if (is(GLFW_KEY_ESCAPE) && linkArmed()) linkTaken() && pageEscape() ? void() : disarm();  // taken: the page closes its window
			else if (is(GLFW_KEY_ESCAPE) && MouseLearn::on()) MouseLearn::stop();
			else if (is(GLFW_KEY_ESCAPE) && control::learning()) control::learn(false);
			else if (is(GLFW_KEY_ESCAPE) && linksOpen()) links(false);
			else if (is(GLFW_KEY_ESCAPE) && arrangementOpen()) deck == 6 ? page(-1) : arrangement(false);  // the notes under it first
			else if (!(deck == 6 && deckW->box.contains(APP->scene->mousePos)) && arrangementKey(e)) {}  // over the notes, the keys are theirs
			else if (is(GLFW_KEY_ESCAPE) && seveOpen()) pageEscape() ? void() : seve(false);
			else if (is(GLFW_KEY_ESCAPE) && tourOpen()) tour(false);
			else if (is(GLFW_KEY_ESCAPE) && helpOpen()) help(false);
			else if (seveOpen() && is(GLFW_KEY_Z, RACK_MOD_CTRL)) seveUndo(false);
			else if (seveOpen() && (is(GLFW_KEY_Z, RACK_MOD_CTRL | GLFW_MOD_SHIFT) || is(GLFW_KEY_Y, RACK_MOD_CTRL))) seveUndo(true);
			else if (is(GLFW_KEY_S, RACK_MOD_CTRL)) H().save();
			else if (is(GLFW_KEY_S, RACK_MOD_CTRL | GLFW_MOD_SHIFT)) H().saveAs();
			else if (is(GLFW_KEY_O, RACK_MOD_CTRL)) H().openDialog();
			else if (is(GLFW_KEY_N, RACK_MOD_CTRL)) {
				if (H().sureToStop(1, "It is playing: Ctrl+N again within 3 seconds to stop it and start a new session")) H().newSession();
			}
			else if (is(GLFW_KEY_F, RACK_MOD_CTRL)) finder(true);
			else if (is(GLFW_KEY_Z, RACK_MOD_CTRL)) undoLast(false);
			else if (is(GLFW_KEY_Z, RACK_MOD_CTRL | GLFW_MOD_SHIFT) || is(GLFW_KEY_Y, RACK_MOD_CTRL)) undoLast(true);
			else if (is(GLFW_KEY_F11)) APP->window->setFullScreen(!APP->window->isFullScreen());
			else if (is(GLFW_KEY_F4)) rackView(!rackMode);
			else if (is(GLFW_KEY_SPACE) && arrangementSpace()) {}
			else if (is(GLFW_KEY_SPACE)) T().askRun(!T().running.load());
			else if (is(GLFW_KEY_P)) panic();
			else if (is(GLFW_KEY_TAB)) next(1);
			else if (is(GLFW_KEY_TAB, GLFW_MOD_SHIFT)) next(-1);
			else done = false;
			if (done) return e.consume(this);
		}
		if ((e.action == GLFW_RELEASE || !(gal->visible || wel->visible)) && playKey(e)) return e.consume(this);
		OpaqueWidget::onHoverKey(e);
		if (e.isConsumed()) return;
		if (e.action == GLFW_PRESS && e.isKeyCommand(GLFW_KEY_R)) toggleRec(), e.consume(this);
		if (e.action == GLFW_PRESS && e.isKeyCommand(GLFW_KEY_G)) H().ice(chosen) ? H().thaw(chosen) : H().freeze(chosen, 4), e.consume(this);
		if (e.action == GLFW_PRESS && e.isKeyCommand(GLFW_KEY_K)) H().rewindSave(8, 60.0) || true, e.consume(this);
		if (e.action == GLFW_PRESS && e.isKeyCommand(GLFW_KEY_L)) links(!linksOpen()), e.consume(this);
		if (e.action == GLFW_PRESS && e.isKeyCommand(GLFW_KEY_A)) arrangement(!arrangementOpen()), e.consume(this);
		if (e.action == GLFW_PRESS && e.isKeyCommand(GLFW_KEY_S)) seve(!seveOpen()), e.consume(this);
		if (e.action == GLFW_PRESS && e.isKeyCommand(GLFW_KEY_H)) help(!helpOpen()), e.consume(this);
	}
	void onHoverText(const HoverTextEvent& e) override {
		if (pageText(e.codepoint)) return e.consume(this);
		OpaqueWidget::onHoverText(e);
	}
	void onPathDrop(const PathDropEvent& e) override {
		if (exporting()) return e.consume(this);
		if (!e.paths.empty() && system::getExtension(e.paths[0]) == ".vcv") {
			H().open(e.paths[0]);
			return e.consume(this);
		}
		OpaqueWidget::onPathDrop(e);
	}
};

rack::app::Scene* create() {
	appcore::openHelp = [](int64_t id) { select(id), help(true); };
	facade::AppLinks::get().find = [](int64_t id) { select(id), finder(true); };
	appcore::openMachine() = [](int64_t id) { if (H().find(id)) select(id); };
	appcore::putMachine() = putOnChannel;
	appcore::channelsSwapped() = arrangementSwap;
	appcore::mainPeak() = [](bool right) {
		auto* s = H().core ? appeng::slotOf(H().core->m) : nullptr;
		return s ? (right ? s->peakR : s->peakL).load() : 0.f;
	};
	return root = new Root;
}
void select(int64_t id) {
	if (seveOpen()) seve(false);
	chosen = id, fit = true;
}
void page(int d) {
	deck = d, fit = true;
	if (d >= 0) H().deckAt = d;
}
int deckPage() { return deck; }
int64_t current() { return chosen; }
int64_t played() {
	auto plays = [](Item* i) { return i && !i->core && !i->aux && dynamic_cast<Instrument*>(i->m); };
	if (plays(cur())) return chosen;
	for (Item& i : H().items)
		if (plays(&i) && dynamic_cast<Instrument*>(i.m)->focused.load()) return i.id;
	return -1;
}
/// One big page at a time, over the whole height: the deck comes back after.
static void big(bool open) {
	static int before = 0;
	if (open && !linksOpen() && !arrangementOpen() && !seveOpen()) before = deck;
	if (open) deck = -1;
	else if (deck < 0) deck = before;
	fit = true;
}
void links(bool open) {
	if (open == linksOpen()) return;
	big(open);
	if (open) arrangementShown(false), seveShown(false, -1);
	linksShown(open);
}
void arrangement(bool open) {
	if (open == arrangementOpen()) return;
	big(open);
	if (open) linksShown(false), seveShown(false, -1);
	arrangementShown(open);
}
void seve(bool open, int source) {
	if (open != seveOpen()) big(open);
	if (open) linksShown(false), arrangementShown(false);
	seveShown(open, source);
}
void rackView(bool on) { rackMode = on, fit = true; }
void welcome(bool open) { if (root) root->wel->visible = open; }
/// The words of a panel, wherever they are in it.
static bool spotOf(Widget* w, const char* word, Rect& r) {
	if (auto* s = dynamic_cast<appcore::Spots*>(w))
		if (s->spot(word, r)) return true;
	for (Widget* c : w->children)
		if (c->visible && spotOf(c, word, r)) return true;
	return false;
}
void hintShown(int k) {
	if (k == 4 && deck < 0) deck = 0;
	if (k != 2 && k != 3) return;
	links(false), arrangement(false), seve(false), rackView(false);
	Rect r;
	if (Item* i = cur(); i && spotOf(i->mw, "GEN", r) && spotOf(i->mw, "FILTER", r)) return;
	for (Item& i : H().items)
		if (spotOf(i.mw, "GEN", r) && spotOf(i.mw, "FILTER", r)) return select(i.id);
}
Rect hintAim(int k) {
	auto of = [](Widget* w) { return Rect(w->getAbsoluteOffset(Vec()), w->box.size); };
	Rect r;
	if (!root) return r;
	if (k == 0) return of(root->top->play);
	if (k == 1) {
		for (Widget* c : root->list->container->children)
			if (static_cast<Card*>(c)->id == chosen) return of(c);
	}
	if (k == 2 || k == 3)
		if (Item* i = cur()) spotOf(i->mw, k == 2 ? "GEN" : "FILTER", r);
	if (k == 4) return of(root->deckW->tabs[5]);
	return r;
}
void gallery(bool open) { if (root) root->gal->visible = open; }
void feedback(bool open) {
	if (!root) return;
	root->fb->visible = open;
	root->fb->focus = open ? 2 : 0;
	if (!open) APP->event->setSelectedWidget(nullptr);
}
}  // namespace shell

// The base of the window: Rack's class, without its menus, its browser and its keys.
namespace rack {
namespace app {
struct Scene::Internal {};
Scene::Scene() {
	internal = new Internal;
	menuBar = browser = nullptr;
	rackScroll = new RackScrollWidget;
	addChild(rackScroll);
	rack = rackScroll->rackWidget;
}
Scene::~Scene() { delete internal; }
math::Vec Scene::getMousePos() { return mousePos; }
void Scene::step() { Widget::step(); }
void Scene::draw(const DrawArgs& args) { Widget::draw(args); }
void Scene::onHover(const HoverEvent& e) { mousePos = e.pos; OpaqueWidget::onHover(e); }
void Scene::onDragHover(const DragHoverEvent& e) { mousePos = e.pos; OpaqueWidget::onDragHover(e); }
void Scene::onHoverKey(const HoverKeyEvent& e) { OpaqueWidget::onHoverKey(e); }
void Scene::onPathDrop(const PathDropEvent& e) { OpaqueWidget::onPathDrop(e); }
}  // namespace app
}  // namespace rack
