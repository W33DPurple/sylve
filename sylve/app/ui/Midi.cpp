// The page MIDI of the deck: the controls of any controller, learnt one by one (app/host/Control.hpp).
#include "Kit.hpp"
#include "Shell.hpp"
#include "../host/Control.hpp"
#include "../host/Keys.hpp"
#include "../../src/core/AppSpot.hpp"

using namespace rack;
using namespace kit;

namespace shell {
namespace {

/// One control learnt: what it is, what it turns, where that is now.
struct Line : widget::OpaqueWidget, appcore::Spots {
	int n = 0;
	bool hover = false;
	Rect cross() const { return Rect(Vec(box.size.x - 26, 4), Vec(22, box.size.y - 8)); }
	/// "CC 21": the line; "x CC 21": its cross.
	bool spot(const char* word, Rect& out) override {
		const std::string t = control::view(n).control;
		if (same(word, t.c_str())) return place(this, Rect(Vec(8, 4), Vec(box.size.x - 40, box.size.y - 8)), out);
		return same(word, ("x " + t).c_str()) && place(this, cross(), out);
	}
	void onEnter(const EnterEvent&) override { hover = true; }
	void onLeave(const LeaveEvent&) override { hover = false; }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS || n >= int(control::maps().size())) return;
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && cross().contains(e.pos)) return control::forget(n);
		if (e.button != GLFW_MOUSE_BUTTON_RIGHT) return;
		const int k = n;
		const control::Map& m = control::maps()[k];
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(control::view(k).control + " of " + m.device));
		menu->addChild(createMenuLabel("What it sends"));
		for (int w = 0; w < control::WAYS; w++) menu->addChild(createMenuItem(control::wayName(w), CHECKMARK(m.way == w), [k, w] { control::way(k, control::Way(w)); }));
		menu->addChild(new ui::MenuSeparator);
		menu->addChild(createMenuItem("Forget it", "", [k] { control::forget(k); }));
	}
	void draw(const DrawArgs& a) override {
		if (n >= int(control::maps().size())) return;
		const control::Map& m = control::maps()[n];
		const control::View v = control::view(n);
		const float y = box.size.y / 2;
		kit::box(a.vg, box.zeroPos(), hex(hover ? kHover : kRaised), 5.f);
		text(a.vg, 10, y - 7, v.target, 14.f, hex(v.there ? kText : kFaint), NVG_ALIGN_LEFT, true, box.size.x - 120);
		text(a.vg, 10, y + 9, v.control + "  " + m.device, 12.f, hex(kDim), NVG_ALIGN_LEFT, false, box.size.x - 120);
		text(a.vg, box.size.x - 34, y, v.there ? v.value : "not here", 13.f, hex(v.there ? kAccent : kFaint), NVG_ALIGN_RIGHT, false, 76.f);
		const Vec c = cross().getCenter();
		nvgBeginPath(a.vg);
		nvgMoveTo(a.vg, c.x - 4, c.y - 4), nvgLineTo(a.vg, c.x + 4, c.y + 4), nvgMoveTo(a.vg, c.x + 4, c.y - 4), nvgLineTo(a.vg, c.x - 4, c.y + 4);
		nvgStrokeColor(a.vg, hex(hover ? kText : kFaint)), nvgStrokeWidth(a.vg, 1.4f);
		nvgStroke(a.vg);
	}
};
struct Lines : ui::ScrollWidget {
	void step() override {
		const size_t want = control::maps().size();
		while (container->children.size() < want) container->addChild(new Line);
		while (container->children.size() > want) {
			Widget* w = container->children.back();
			container->removeChild(w);
			delete w;
		}
		const float room = box.size.x - 14.f;
		const int cols = std::max(1, int(room / 270.f));
		const float w = std::floor(room / cols) - 6.f;
		int k = 0;
		for (Widget* c : container->children) {
			static_cast<Line*>(c)->n = k;
			c->box = Rect(Vec((k % cols) * (w + 6.f), (k / cols) * 40.f), Vec(w, 35));
			k++;
		}
		ScrollWidget::step();
	}
};

struct Midi : widget::OpaqueWidget {
	static constexpr float kLeft = 372.f;
	Btn* all;
	Lines* lines;
	Midi() {
		Btn* b = button(this, 16, 12, 120, 34, "LEARN", [] { control::learn(!control::learning()); });
		b->lit = [] { return control::learning(); };
		b->bold = true, b->tip = "Lit: a setting turned here or on the Push goes to the next control moved, or the other way round. Esc: finish";
		Btn* eight = button(this, 146, 12, 92, 34, "8 KNOBS", [] { control::asking() >= 0 ? control::learn(false) : control::eight(); });
		eight->lit = [] { return control::asking() >= 0; };
		eight->tip = "Turn your eight knobs one after the other: they turn LIVE 1 to 8, the tab LIVE of the machine shown, whichever it is";
		all = button(this, 248, 12, 100, 34, "FORGET ALL", [] {
			ui::Menu* m = createMenu();
			m->addChild(createMenuItem("Forget the " + std::to_string(control::maps().size()) + " controls", "", [] { control::forget(-1); }));
		});
		all->enabled = [] { return !control::maps().empty(); };
		static const struct { const char *label, *name, *tip; control::Kind kind; } k[4] = {
			{"PLAY / STOP", "Play / stop", "Then a button of the controller: play and stop", control::PLAY},
			{"REC", "Record", "Then a button of the controller: REC, as at the top of the window", control::REC},
			{"SCENE -", "Previous scene", "Then a button of the controller: the scene of the rack before, on the bar", control::PREVIOUS},
			{"SCENE +", "Next scene", "Then a button of the controller: the scene of the rack after, on the bar", control::NEXT}};
		for (int i = 0; i < 4; i++) {
			const auto& c = k[i];
			Btn* p = button(this, 16 + i * 86, 160, 80, 27, c.label, [c] {
				control::Target t;
				t.kind = c.kind, t.name = c.name;
				control::pick(t);
			});
			p->tip = c.tip, p->size = 13.f;
		}
		lines = put(this, new Lines, kLeft, 12, 10, 10);
	}
	void step() override {
		lines->box.size = Vec(std::max(100.f, box.size.x - kLeft - 8.f), std::max(40.f, box.size.y - 20.f));
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		const bool on = control::learning();
		std::string open, held;
		for (const keys::Seen& s : keys::seen()) {
			std::string& to = s.state == keys::Seen::HELD ? held : open;
			to += (to.empty() ? "" : ", ") + s.name;
		}
		nvgSave(a.vg);
		font(a.vg, false);
		nvgFontSize(a.vg, 14.f);
		nvgTextAlign(a.vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
		nvgTextLineHeight(a.vg, 1.15f);
		nvgFillColor(a.vg, hex(on ? kAccent : kDim));
		nvgTextBox(a.vg, 16, 56, kLeft - 36, control::says().c_str(), nullptr);
		nvgRestore(a.vg);
		text(a.vg, 16, 122, open.empty() && held.empty() ? std::string("No controller found: plug it in, it is seen within two seconds") : open.empty() ? std::string() : "Found: " + open, 13.f, hex(kDim), NVG_ALIGN_LEFT, false, kLeft - 36);
		if (!held.empty()) text(a.vg, 16, 140, "Held by another program: " + held, 13.f, hex(kRed), NVG_ALIGN_LEFT, false, kLeft - 36);
		text(a.vg, 16, 204, "Knobs, faders and buttons that send CC. The Launch Control XL has its own page.", 12.f, hex(kFaint), NVG_ALIGN_LEFT, false, kLeft - 36);
		if (control::maps().empty()) text(a.vg, kLeft, 28, "Nothing learnt yet. What you learn here is kept for every session.", 14.f, hex(kFaint), NVG_ALIGN_LEFT, false, box.size.x - kLeft - 16);
		OpaqueWidget::draw(a);
	}
};

}  // namespace

widget::Widget* createMidi() { return new Midi; }
void midiStep() { control::shown(played()), control::step(); }

}  // namespace shell
