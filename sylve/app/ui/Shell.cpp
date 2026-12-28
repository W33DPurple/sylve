#include "Shell.hpp"
#include "Kit.hpp"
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
static bool rackMode = false, fit = true;
static int cursorWant = 0;
void cursor(int shape) { cursorWant = shape; }
void refit() { fit = true; }
/// How high the deck is: as it was dragged, or as it comes; the panel keeps some room.
static bool sizing = false;
static float deckHigh(float h) {
	if (deck < 0) return kTabs;
	const float own = deck == 6 ? H().notesHeight : H().deckHeight, comes = deck == 6 ? math::clamp(0.36f * h, 330.f, 520.f) : kDeck;
	const float least = deck == 6 ? 200.f : deck == 0 ? 170.f : kDeck;
	return std::round(math::clamp(own > 0.f ? own : comes, least, std::max(least, h - kTop - kFoot - 190.f)));
}

static Item* cur() { return H().find(chosen); }
static float param(int id) { return H().core && id >= 0 ? H().core->m->params[id].getValue() : 0.f; }
static void setParam(int id, float v) {
	if (H().core && id >= 0) APP->engine->setParamValue(H().core->m, id, v);
}
static float pct(float v) { return v * 100.f; }
static bool noCard() { return H().audio && !H().audio->device; }
static ui::Menu* menuHere() {
	ui::Menu* m = createMenu();
	return m;
}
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
static void machineMenu(int64_t id) {
	Item* i = H().find(id);
	if (!i) return;
	ui::Menu* m = menuHere();
	m->addChild(createMenuLabel(i->name));
	m->addChild(createMenuItem("Help, with examples to try", "H", [=] { select(id), help(true); }));
	machineMore(m, id);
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

struct Card : widget::OpaqueWidget, appcore::Spots {
	int64_t id = -1;
	bool hover = false;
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
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS) return;
		Item* i = H().find(id);
		if (!i) return;
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) return machineMenu(id);
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (key(0).contains(e.pos) && i->ch.mute >= 0) return setParam(i->ch.mute, param(i->ch.mute) > 0.5f ? 0.f : 1.f);
		if (key(1).contains(e.pos) && i->ch.solo >= 0) return setParam(i->ch.solo, param(i->ch.solo) > 0.5f ? 0.f : 1.f);
		if (key(2).contains(e.pos) && (i->sounds || i->core)) {
			if (!H().armed.erase(id)) H().armed.insert(id);
			return;
		}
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
		nvgBeginPath(a.vg);
		nvgCircle(a.vg, 19, 17, 6.f);
		nvgStrokeWidth(a.vg, 2.2f);
		nvgStrokeColor(a.vg, alpha(i->color, off ? 0.3f : 1.f));
		nvgStroke(a.vg);
		text(a.vg, 33, 17.5f, i->name, 16.f, alpha(hex(kText), off ? 0.4f : 1.f), NVG_ALIGN_LEFT, on, 116.f);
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
			if (v > 1e-3f) kit::box(a.vg, Rect(r.pos, Vec(w * meterPos(v), 3)), meterColor(v), 1.f);
		}
		text(a.vg, box.size.x - 8, 38, ice ? (ice->state >= appeng::Frozen::PLAY ? std::string("frozen") : ice->state == appeng::Frozen::RECORD ? string::f("freezing %.0f", pct(ice->progress)) : std::string("freezing…")) : off ? std::string("off") : string::f("%.0f %%", pct(load)), 12.f,
		     ice ? hex(0x8CD6F5) : hex(load > 0.35f ? kRed : load > 0.2f ? kAccent : kDim), NVG_ALIGN_RIGHT);
		const char* names[3] = {"M", "S", "●"};
		const bool has[3] = {i->ch.mute >= 0, i->ch.solo >= 0, i->sounds || i->core};
		const bool lit[3] = {has[0] && param(i->ch.mute) > 0.5f, has[1] && param(i->ch.solo) > 0.5f, H().armed.count(id) > 0};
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
	}
};

struct List : ui::ScrollWidget {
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
		ScrollWidget::step();
	}
	void draw(const DrawArgs& a) override {
		ScrollWidget::draw(a);
	}
};

// ------------------------------------------------------------------ the top

struct Dial : widget::OpaqueWidget {  // the tempo: drag, wheel, double click = typed
	float grab = 0.f;
	Field* typed;
	int ask = 0;
	double last = -1.0;
	Dial() {
		typed = put(this, new Field, 0, 0, 104, 32);
		typed->visible = false;
		typed->enter = [this] {
			std::string s = typed->text;
			std::replace(s.begin(), s.end(), ',', '.');
			if (const float v = float(std::atof(s.c_str())); v > 0.f) T().askBpm(math::clamp(v, 20.f, 300.f));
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
	void onDragStart(const DragStartEvent&) override { grab = T().bpm.load(); }
	void onDragMove(const DragMoveEvent& e) override {
		if (typed->visible) return;
		grab = math::clamp(grab - e.mouseDelta.y * ((APP->window->getMods() & GLFW_MOD_SHIFT) ? 0.02f : 0.2f), 20.f, 300.f);
		T().askBpm(std::round(grab * 10.f) / 10.f);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		T().askBpm(math::clamp(std::round(T().bpm.load()) + (e.scrollDelta.y > 0 ? 1.f : -1.f), 20.f, 300.f));
		e.consume(this);
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kGround), 5.f);
		text(a.vg, 10, box.size.y / 2 + 0.5f, string::f("%.1f", T().bpm.load()), 20.f, hex(kText), NVG_ALIGN_LEFT, true);
		text(a.vg, box.size.x - 9, box.size.y / 2 + 1.5f, "BPM", 11.f, hex(kDim), NVG_ALIGN_RIGHT);
		OpaqueWidget::draw(a);
	}
};

struct Top : widget::OpaqueWidget {
	Btn *play, *rec, *session, *view, *link, *arr, *seveB, *audioB, *feed = nullptr;
	std::vector<double> taps;
	Top() {
		play = button(this, 96, 11, 84, 32, "", [] { T().askRun(!T().running.load()); });
		play->dynamic = [] { return std::string(T().running.load() ? "STOP" : "PLAY"); };
		play->lit = [] { return T().running.load(); };
		play->tint = hex(kGreen), play->bold = true;
		put(this, new Dial, 186, 11, 104, 32);
		Btn* tap = button(this, 294, 11, 44, 32, "TAP", nullptr);
		tap->action = [this] {
			const double n = system::getTime();
			if (!taps.empty() && n - taps.back() > 2.0) taps.clear();
			taps.push_back(n);
			if (taps.size() > 8) taps.erase(taps.begin());
			if (taps.size() >= 3) T().askBpm(math::clamp(float(60.0 * (taps.size() - 1) / (taps.back() - taps.front())), 20.f, 300.f));
		};
		Btn* click = button(this, 342, 11, 52, 32, "CLICK", [] { const int p = appcore::coreParams().metro; setParam(p, param(p) > 0.5f ? 0.f : 1.f); });
		click->lit = [] { return param(appcore::coreParams().metro) > 0.5f; };
		rec = button(this, 0, 11, 118, 32, "", [] { toggleRec(); });
		rec->tint = hex(kRed), rec->bold = true;
		rec->lit = [] { return H().rec->state() != appeng::Recorder::IDLE; };
		rec->dynamic = [] {
			auto* r = H().rec;
			if (r->state() == appeng::Recorder::IDLE) return std::string("● REC");
			if (r->state() == appeng::Recorder::WAIT_BAR) return std::string(T().running.load() ? "ON THE BAR…" : "WAITS FOR PLAY");
			const int s = int(r->seconds());
			return string::f("■ %d:%02d", s / 60, s % 60);
		};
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
		view->dynamic = [] { return std::string(rackMode ? "WHOLE RACK" : "MACHINE"); };
		view->lit = [] { return rackMode; };
		link = button(this, 0, 11, 76, 32, "LINKS", [] { links(!linksOpen()); });
		link->lit = [] { return linksOpen(); };
		arr = button(this, 0, 11, 100, 32, "ARRANGEMENT", [] { arrangement(!arrangementOpen()); });
		arr->lit = [] { return arrangementOpen(); };
		seveB = button(this, 0, 11, 66, 32, "SÈVE", [] { seve(!seveOpen()); });
		seveB->lit = [] { return seveOpen(); };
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
		const bool wide = r > 1300.f;
		audioB->visible = wide;
		const float aw = r < 1500.f ? 132.f : 160.f;
		audioB->box.pos.x = r - 138.f - aw, audioB->box.size.x = aw;
		float x = wide ? r - 146.f - aw : r - 140.f;  // from the right, one after the other
		auto at = [&](Btn* b, float w) { x -= w, b->box.pos.x = x, b->box.size.x = w, x -= 5.f; };
		feed->visible = r > 1400.f;  // a narrow window keeps it in the session menu
		if (feed->visible) at(feed, 72.f);
		at(rec, 98.f), at(view, 88.f), at(link, 56.f), at(seveB, 52.f), at(arr, 100.f);
		session->box.pos.x = 478.f, session->box.size.x = math::clamp(x - 481.f, 60.f, 300.f);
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
		text(a.vg, 404, 27.5f, string::f("%d . %d", int(core::meter::barIndex(t)) + 1, core::meter::beatInBar(t) + 1), 18.f, hex(T().running.load() ? kText : kDim), NVG_ALIGN_LEFT, true);
		// the load
		appeng::Meter& m = appeng::meter();
		const float x = box.size.x - 128.f, av = m.average.load(), wo = m.worst.load();
		text(a.vg, x, 18, "CPU", 11.f, hex(kDim));
		text(a.vg, box.size.x - 12, 18, string::f("%.0f %%", pct(av)), 14.f, hex(av > 0.7f ? kRed : kText), NVG_ALIGN_RIGHT, true);
		const Rect r(Vec(x, 32), Vec(116, 6));
		kit::box(a.vg, r, hex(kGround), 2.f);
		kit::box(a.vg, Rect(r.pos, Vec(116 * math::clamp(wo, 0.f, 1.f), 6)), hex(kAccent, 0.35f), 2.f);
		kit::box(a.vg, Rect(r.pos, Vec(116 * math::clamp(av, 0.f, 1.f), 6)), hex(av > 0.7f ? kRed : kGreen), 2.f);
		OpaqueWidget::draw(a);
	}
};

// ----------------------------------------------------------------- the deck

struct Strip : widget::OpaqueWidget, appcore::Spots {
	int64_t id = -1;
	Fader *fader, *pan;
	/// "fader RACINE".
	bool spot(const char* word, Rect& out) override {
		Item* i = it();
		return i && same(word, ("fader " + (i->core ? std::string("MASTER") : i->name)).c_str()) && place(fader, fader->box.zeroPos(), out);
	}
	Item* it() const { return H().find(id); }
	int level() const { Item* i = it(); return !i ? -1 : i->core ? appcore::coreParams().master : i->ch.level; }
	Strip() {
		fader = put(this, new Fader, 0, 0, 34, 100);
		fader->vertical = true;
		fader->get = [this] { return param(level()); };
		fader->set = [this](float v) { setParam(level(), v); };
		fader->enabled = [this] { return level() >= 0; };
		fader->meterL = [this] { Item* i = it(); auto* s = i && (i->sounds || i->core) ? appeng::slotOf(i->m) : nullptr; return s ? s->peakL.load() : 0.f; };
		fader->meterR = [this] { Item* i = it(); auto* s = i && (i->sounds || i->core) ? appeng::slotOf(i->m) : nullptr; return s ? s->peakR.load() : 0.f; };
		pan = put(this, new Fader, 0, 0, 60, 9);
		pan->centred = true, pan->home = 0.5f;
		auto range = [this](float& lo, float& hi) {
			Item* i = it();
			engine::ParamQuantity* q = i && H().core && i->ch.pan >= 0 ? H().core->m->getParamQuantity(i->ch.pan) : nullptr;
			lo = q ? q->minValue : 0.f, hi = q ? q->maxValue : 1.f;
		};
		pan->get = [=] { float lo, hi; range(lo, hi); Item* i = it(); return i && i->ch.pan >= 0 ? (param(i->ch.pan) - lo) / (hi - lo) : 0.5f; };
		pan->set = [=](float v) { float lo, hi; range(lo, hi); if (Item* i = it()) setParam(i->ch.pan, lo + v * (hi - lo)); };
		pan->enabled = [=] { Item* i = it(); return i && i->ch.pan >= 0; };
	}
	void step() override {
		fader->box = Rect(Vec(box.size.x / 2 - 17, 44), Vec(34, box.size.y - 74));
		pan->box = Rect(Vec(8, 29), Vec(box.size.x - 16, 9));
		Item* i = it();
		pan->visible = i && !i->core;
		if (const int p = level(); p >= 0 && H().core)
			if (engine::ParamQuantity* q = H().core->m->getParamQuantity(p)) fader->home = q->getDefaultValue();  // MASTER and a channel start at different places
		OpaqueWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.isConsumed() && e.getTarget() != this) return;
		if (e.action != GLFW_PRESS) return;
		Item* i = it();
		if (!i) return;
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) return machineMenu(id);
		if (e.pos.y > box.size.y - 26 && !i->core) {
			const int p = e.pos.x < box.size.x / 2 ? i->ch.mute : i->ch.solo;
			if (p >= 0) setParam(p, param(p) > 0.5f ? 0.f : 1.f);
			return;
		}
		if (e.pos.y < 26) select(id);
	}
	void draw(const DrawArgs& a) override {
		Item* i = it();
		if (!i) return;
		kit::box(a.vg, box.zeroPos(), hex(id == chosen ? kHover : kRaised), 7.f);
		kit::box(a.vg, Rect(Vec(8, 3), Vec(box.size.x - 16, 2)), i->color, 1.f);
		text(a.vg, box.size.x / 2, 17, i->core ? "MASTER" : i->name, 13.f, hex(kText), NVG_ALIGN_CENTER, true, box.size.x - 8);
		if (!i->core)
			for (int k = 0; k < 2; k++) {
				const int p = k ? i->ch.solo : i->ch.mute;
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
	}
};
struct Mixer : ui::ScrollWidget {
	void step() override {
		std::vector<int64_t> want;
		for (Item& i : H().items)
			if (!i.core && i.ch.level >= 0) want.push_back(i.id);
		if (H().core) want.push_back(H().core->id);
		while (container->children.size() < want.size()) container->addChild(new Strip);
		while (container->children.size() > want.size()) {
			Widget* w = container->children.back();
			container->removeChild(w);
			delete w;
		}
		size_t k = 0;
		const float w = math::clamp((box.size.x - 12.f) / std::max<size_t>(1, want.size()) - 6.f, 62.f, 96.f);
		for (Widget* c : container->children) {
			static_cast<Strip*>(c)->id = want[k];
			c->box = Rect(Vec(10 + k * (w + 6.f), 6), Vec(w, box.size.y - 12));
			k++;
		}
		ScrollWidget::step();
	}
	void draw(const DrawArgs& a) override {
		if (!H().core) text(a.vg, 16, 30, "PUSH CORE is missing: add it to hear the machines.", 16.f, hex(kText));
		ScrollWidget::draw(a);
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
		for (const std::string& f : done) {
			if ((y += 19) > box.size.y - 12) break;
			text(a.vg, 476, y, system::getFilename(f), 13.f, hex(kText), NVG_ALIGN_LEFT, false, w);
		}
		Widget::draw(a);
	}
};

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
		row(16, 188, [] { return std::string("Card inputs to channels  ▾"); }, [=] {
			ui::Menu* m = menuHere();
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
		});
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
		row(300, 189, [] { return string::f("Interface size: %.0f %%  ▾", H().uiScale * 100.f); }, [] {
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
	/// The top of the deck: dragged, it is higher or lower; a double click puts it back.
	struct Grip : widget::OpaqueWidget {
		float grab = 0.f;
		double last = -1.0;
		bool hover = false;
		static float& own() { return deck == 6 ? H().notesHeight : H().deckHeight; }
		void onEnter(const EnterEvent&) override { hover = true; }
		void onLeave(const LeaveEvent&) override { hover = false; }
		void onHover(const HoverEvent& e) override {
			OpaqueWidget::onHover(e);
			if (deck >= 0) shell::cursor(1);
		}
		void onButton(const ButtonEvent& e) override {
			OpaqueWidget::onButton(e);
			if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT || deck < 0) return;
			const double now = system::getTime();
			if (now - last < 0.3) own() = 0.f, fit = true;
			last = now;
		}
		void onDragStart(const DragStartEvent& e) override { grab = deckHigh(APP->scene->box.size.y) + APP->scene->mousePos.y, sizing = deck >= 0; }
		void onDragMove(const DragMoveEvent& e) override {
			if (!sizing || std::fabs(e.mouseDelta.y) < 0.01f) return;
			own() = std::max(1.f, grab - APP->scene->mousePos.y);
			own() = deckHigh(APP->scene->box.size.y);
			shell::cursor(1);
		}
		void onDragEnd(const DragEndEvent& e) override { sizing = false, fit = true; }
		void draw(const DrawArgs& a) override {
			if (deck < 0 || box.size.y < kTabs) return;  // the edge above the tabs is taken too, without the drawing
			const float x = std::max(box.size.x - 70.f, 0.f);
			for (int k = 0; k < 3; k++) kit::box(a.vg, Rect(Vec(x, 11.f + k * 5.f), Vec(40, 2)), hex(hover || sizing ? kAccent : kFaint), 1.f);
		}
	};
	Grip *grip, *edge;
	Deck() {
		const char* n[kPages] = {"MIXER", "SOUNDS", "RECORDING", "SETTINGS", "XL AND MACROS", "KEYBOARD", "NOTES", "MIDI"};
		const float w[kPages] = {72, 70, 92, 80, 118, 88, 66, 52};
		float x = 12;
		for (int k : {0, 6, 1, 4, 7, 2, 3, 5}) {
			Btn* b = button(this, x, 5, w[k], 25, n[k], [k] { page(deck == k ? -1 : k); });
			b->lit = [k] { return deck == k; };
			b->flat = true, b->size = 13.f;
			tabs[k] = b;
			x += w[k] + 4;
		}
		pages[0] = new Mixer, pages[1] = new Sounds, pages[2] = new Recording, pages[3] = new Settings, pages[4] = new XlPage, pages[5] = createPlay(), pages[6] = createNotes(), pages[7] = createMidi();
		static const char* const say[kPages] = {"How loud each machine is, left or right, mute, solo", "The sounds you kept, and the factory ones", "Record what plays, keep what was just played", "The sound card, the CPU, the screen, the help",
		                                        "The Launch Control XL and the macros", "Play the machine shown with the letters of the keyboard", "The notes of the machine shown, big: click to write", "The knobs, faders and buttons of any MIDI controller"};
		for (int k = 0; k < kPages; k++) addChild(pages[k]), pages[k]->visible = false, tabs[k]->tip = say[k];
		grip = put(this, new Grip, x, 0, 10, kTabs), edge = put(this, new Grip, 0, 0, 10, 5);
	}
	void step() override {
		playShown(deck == 5), notesShown(deck == 6);
		grip->box.size.x = std::max(0.f, box.size.x - grip->box.pos.x), edge->box.size.x = grip->box.pos.x;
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
		for (plugin::Model* m : plugin::plugins[0]->models) {
			auto* t = new Tile;
			t->model = m;
			addChild(t);
		}
	}
	void step() override {
		const float w = 292, g = 10;
		const int cols = math::clamp(int((box.size.x - 60) / (w + g)), 1, 4), rows = (int(children.size()) + cols - 1) / cols;
		const float h = math::clamp((box.size.y - 80.f) / rows - g, 42.f, 62.f);  // all of them, on a small window too
		const Vec o((box.size.x - cols * (w + g) + g) / 2, std::max(60.f, (box.size.y - rows * (h + g)) / 2));
		int k = 0;
		for (Widget* c : children) {
			c->box = Rect(o.plus(Vec((k % cols) * (w + g), (k / cols) * (h + g))), Vec(w, h));
			k++;
		}
		OpaqueWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && e.getTarget() == this) gallery(false);
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kGround, 0.94f), 0.f);
		if (!children.empty()) text(a.vg, children.front()->box.pos.x, children.front()->box.pos.y - 26, "Add a machine", 22.f, hex(kText), NVG_ALIGN_LEFT, true);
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
		else if (playOpen()) text(a.vg, 12, y, "The letters and the digits play     Shift: harder     Left / right: octave     Up / down: rows     Space: play / stop     Tab: next machine     Ctrl+Z: undo     The other shortcuts come back when KEYBOARD is closed", 13.f, hex(kFaint), NVG_ALIGN_LEFT, false, box.size.x - 24);
		else text(a.vg, 12, y, "H: help     Space: play / stop     R: record     Tab: next machine     F4: whole rack     L: links     S: sève     A: arrangement     K: catch up     G: freeze     Ctrl + wheel: zoom     Right click: every setting", 13.f, hex(kFaint), NVG_ALIGN_LEFT, false, box.size.x - 24);
	}
};

// --------------------------------------------------------------- the window

struct Root : app::Scene {
	Top* top;
	List* list;
	Deck* deckW;
	Foot* foot;
	Gallery* gal;
	Feedback* fb;
	widget::Widget *linksW, *arrW, *seveW, *decksW, *banner, *wel, *tourW, *barW, *helpW, *soundsW, *light, *exportW;
	Btn* addB;
	widget::Widget* rail = nullptr;
	Rect stage;
	bool fitted = false;  // in this frame
	double saveAt = 0.0, startAt = system::getTime() + 5.0;
	Root() {
		for (Widget* w : rack->children)
			if (dynamic_cast<app::RailWidget*>(w)) rail = w;
		list = new List, addChild(list);
		addB = button(this, 0, 0, 10, 10, "+  Add a machine", [] { gallery(true); });
		linksW = createLinks(), addChild(linksW), linksW->hide();
		arrW = createArrangement(), addChild(arrW), arrW->hide();
		seveW = createSeve(), addChild(seveW), seveW->hide();
		decksW = createDecks(), addChild(decksW), decksW->hide();
		banner = createBanner(), addChild(banner), banner->hide();
		barW = createBar(), addChild(barW);
		helpW = createHelp(), addChild(helpW), helpW->hide();
		deckW = new Deck, addChild(deckW);
		top = new Top, addChild(top);
		foot = new Foot, addChild(foot);
		light = createLight(), addChild(light);
		soundsW = createSoundList(), addChild(soundsW), soundsW->hide();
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
		top->box = Rect(Vec(), Vec(w, kTop));
		foot->box = Rect(Vec(0, h - kFoot), Vec(w, kFoot));
		list->box = Rect(Vec(0, kTop), Vec(kSide, h - kTop - kFoot - 46));
		addB->box = Rect(Vec(8, h - kFoot - 40), Vec(kSide - 16, 32));
		deckW->box = Rect(Vec(kSide, h - kFoot - d), Vec(w - kSide, d));
		gal->box = fb->box = wel->box = tourW->box = light->box = soundsW->box = exportW->box = Rect(Vec(), box.size);
		soundsW->visible = soundListOpen();
		tourW->visible = tourOpen() && !gal->visible && !fb->visible && !wel->visible;
		if (const int st = feedbackpost::state(); st > 1) {  // the answer came
			feedbackpost::seen();
			if (st == 2) fb->words->setText(""), feedback(false);
			H().notice(st == 2 ? "Thank you, it is sent." : "No answer from the internet: your words stay in the window and in feedback.txt. SEND tries again.", st != 2);
		}
		helpW->visible = helpOpen() && !linksOpen() && !arrangementOpen();
		const float hw = helpW->visible ? std::min(H().helpWidth, std::max(280.f, w - kSide - 430.f)) : 0.f;
		helpW->box = Rect(Vec(w - hw, kTop), Vec(hw, h - kTop - kFoot - d));
		const bool decks = !rackMode && !linksOpen() && !arrangementOpen() && !seveOpen() && decksHere();  // CONFLUENCE: its page, over the whole place
		barW->visible = !decks && !rackMode && !linksOpen() && !arrangementOpen() && !seveOpen() && barWanted();
		barW->box = Rect(Vec(kSide, kTop), Vec(w - kSide - hw, 30));
		const float bh = barW->visible ? barW->box.size.y : 0.f;
		const Rect s(Vec(kSide, kTop + bh), Vec(w - kSide - hw, h - kTop - bh - kFoot - d));
		if (!(s.size.x == stage.size.x && s.size.y == stage.size.y)) fit = true;
		stage = s;
		rackScroll->box = s;
		rackScroll->visible = !decks && !linksOpen() && !arrangementOpen() && !seveOpen();
		linksW->visible = linksOpen(), linksW->box = s;
		arrW->visible = arrangementOpen(), arrW->box = s;
		arrangementStep();
		midiStep();
		{  // one LEARN at a time: the last one asked
			static bool was = false, other = false;
			const bool xl = MouseLearn::on();
			if (control::learning() && xl && !was) MouseLearn::stop();
			else if (control::learning() && xl && !other) control::learn(false);
			was = control::learning(), other = xl;
		}
		exportStep();
		imageStep();
		banner->visible = linkArmed() && !linksOpen() && !arrangementOpen() && !seveOpen();
		seveW->visible = seveOpen(), seveW->box = s;
		decksW->visible = decks, decksW->box = s;
		decksStep();
		banner->box = Rect(s.pos.plus(Vec(12, 10)), Vec(std::min(760.f, s.size.x - 24.f), 34));
		rackScroll->hideScrollbars = !rackMode;
		if (rail) rail->visible = false;
		rack->getCableContainer()->visible = rackMode;
		rack->getPlugContainer()->visible = rackMode;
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
			else if (Item* i = cur()) rackScroll->zoomToBound(i->mw->box);
		}
		settings::frameRateLimit = (playOpen() || exporting()) && H().fps > 0.f ? std::max(H().fps, 60.f) : H().fps;  // a key is heard at the next image; an export waits for the machines' services
		if (settings::pixelRatio != H().uiScale) settings::pixelRatio = H().uiScale, fit = true;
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
		if (H().audio && now > saveAt && !exporting()) {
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
		if ((d && d != rackScroll) || (pulled && !d)) rackScroll->offset = kept;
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
		if (e.action == GLFW_PRESS) {
			auto is = [&](int key, int mods = 0) { return e.isKeyCommand(key, mods); };
			bool done = true;
			if (is(GLFW_KEY_ESCAPE) && gal->visible) gallery(false);
			else if (is(GLFW_KEY_ESCAPE) && wel->visible) welcome(false);
			else if (is(GLFW_KEY_ESCAPE) && soundListOpen()) soundList(false);
			else if (is(GLFW_KEY_F1)) help(!helpOpen());
			else if (is(GLFW_KEY_ESCAPE) && linkArmed()) disarm();
			else if (is(GLFW_KEY_ESCAPE) && MouseLearn::on()) MouseLearn::stop();
			else if (is(GLFW_KEY_ESCAPE) && control::learning()) control::learn(false);
			else if (is(GLFW_KEY_ESCAPE) && linksOpen()) links(false);
			else if (is(GLFW_KEY_ESCAPE) && arrangementOpen()) arrangement(false);
			else if (arrangementKey(e)) {}
			else if (is(GLFW_KEY_ESCAPE) && seveOpen()) seve(false);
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
			else if (is(GLFW_KEY_Z, RACK_MOD_CTRL)) undoLast(false);
			else if (is(GLFW_KEY_Z, RACK_MOD_CTRL | GLFW_MOD_SHIFT) || is(GLFW_KEY_Y, RACK_MOD_CTRL)) undoLast(true);
			else if (is(GLFW_KEY_F11)) APP->window->setFullScreen(!APP->window->isFullScreen());
			else if (is(GLFW_KEY_F4)) rackView(!rackMode);
			else if (is(GLFW_KEY_SPACE)) T().askRun(!T().running.load());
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
	return root = new Root;
}
void select(int64_t id) {
	if (seveOpen()) seve(false);
	chosen = id, fit = true;
}
void page(int d) { deck = d; }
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
