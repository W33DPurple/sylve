// The first time: something that plays, or an empty session. Then five hints beside
// the real commands. Both come back from the session menu.
#include "Shell.hpp"
#include "Kit.hpp"
#include "../host/Host.hpp"
#include "../host/Keys.hpp"
#include "../../src/core/AppSpot.hpp"
#include "../../src/core/Shared.hpp"
#include <history.hpp>
#include <patch.hpp>

using namespace rack;
using namespace kit;
using host::Host;

namespace shell {
static Host& H() { return host::get(); }
static int at = -1;  // the hint shown, -1 = none

static const struct { const char *title, *words; } kHints[] = {
	{"PLAY starts everything", "The space bar does the same. The tempo is beside it: drag it, or turn the wheel over it."},
	{"One line, one machine", "A click shows its panel. M takes it out and brings it back, S plays it alone. The faders are in the MIXER below."},
	{"GEN writes a new pattern", "It plays at once, in the scale. MUTATE changes a few notes only. Ctrl+Z goes back."},
	{"FILTER opens and closes the sound", "Drag a knob up or down while it plays; a double click puts it back. The other tabs are the rest of the sound. Right click: every setting."},
	{"KEYBOARD plays the machine", "With the letters of the computer, the mouse or a MIDI keyboard. To add a machine: the button at the bottom left."},
};
static constexpr int kHintCount = sizeof(kHints) / sizeof(kHints[0]);

struct Welcome : widget::OpaqueWidget {
	struct Choice : widget::OpaqueWidget {
		std::string title, words;
		Fn action;
		bool first = false, hover = false;
		void onEnter(const EnterEvent&) override { hover = true; }
		void onLeave(const LeaveEvent&) override { hover = false; }
		void onButton(const ButtonEvent& e) override {
			OpaqueWidget::onButton(e);
			if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) action();
		}
		void draw(const DrawArgs& a) override {
			const Rect r = box.zeroPos();
			kit::box(a.vg, r, first ? hex(hover ? 0xA5DE80 : kGreen) : hex(hover ? kHover : kRaised), 9.f);
			const NVGcolor c = hex(first ? kGround : kText);
			text(a.vg, 20, 32, title, 21.f, c, NVG_ALIGN_LEFT, true);
			font(a.vg, false);
			nvgFontSize(a.vg, 14.5f);
			nvgTextAlign(a.vg, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
			nvgTextLineHeight(a.vg, 1.35f);
			nvgFillColor(a.vg, first ? hex(kGround, 0.85f) : hex(kDim));
			nvgTextBox(a.vg, 20, 60, r.size.x - 40, words.c_str(), nullptr);
		}
	};
	Choice *some, *none;
	Btn *card_, *mine = nullptr;
	Welcome() {
		some = new Choice, none = new Choice;
		some->title = "Play something now", some->first = true;
		some->words = "Drums, a bass, chords and a lead start together. Turn anything: nothing can break.";
		some->action = [] { if (H().startSession()) welcome(false), core::Registry::get().transport.askRun(true), tour(true); };
		none->title = "Start empty";
		none->words = "The same machines with nothing in them. GEN writes a first pattern, or draw your own.";
		none->action = [] {
			welcome(false);
			if (!empty()) H().newSession();
			tour(true);
		};
		addChild(some), addChild(none);
		card_ = button(this, 0, 0, 0, 0, "", [] { welcome(false), page(3); });
		card_->flat = card_->left = true;
		card_->dynamic = [] {
			auto* a = H().audio;
			if (!a || !a->device) return std::string("No sound card found. Plug in headphones or speakers, or choose one here");
			return "Sound: " + a->getDeviceName(a->deviceId) + ". Another one?";
		};
		const std::string local = host::localAppData();
		if (!local.empty() && system::exists(system::join(local, "Rack2/autosave/patch.json"))) {
			mine = button(this, 0, 0, 0, 0, "Bring the rack left open in VCV Rack (its PushRack machines)", [] { if (H().importRack()) welcome(false); });
			mine->flat = mine->left = true;
		}
	}
	/// Is there anything to lose? A session just made: no.
	static bool empty() { return APP->patch->path.empty() && APP->history->isSaved() && H().firstRun; }
	Rect card() const {
		const float h = mine ? 354.f : 322.f;
		return Rect(Vec(std::round((box.size.x - 680) / 2), std::round((box.size.y - h) / 2)), Vec(680, h));
	}
	void step() override {
		const Vec o = card().pos;
		some->box = Rect(o.plus(Vec(24, 98)), Vec(310, 144));
		none->box = Rect(o.plus(Vec(346, 98)), Vec(310, 144));
		card_->box = Rect(o.plus(Vec(16, 262)), Vec(648, 30));
		if (mine) mine->box = Rect(o.plus(Vec(16, 294)), Vec(648, 30));
		OpaqueWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && !card().contains(e.pos)) welcome(false);
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kGround, 0.82f), 0.f);
		const Rect c = card();
		kit::box(a.vg, c, hex(kPanel), 12.f);
		frame(a.vg, c, hex(kLine), 12.f);
		text(a.vg, c.pos.x + 24, c.pos.y + 36, "Welcome to Sylve", 25.f, hex(kText), NVG_ALIGN_LEFT, true);
		text(a.vg, c.pos.x + 24, c.pos.y + 68, "Machines that write and play together, in the same scale and the same tempo.", 15.f, hex(kDim), NVG_ALIGN_LEFT, false, 632);
		OpaqueWidget::draw(a);
	}
};

/// The hint: a card that lets everything under and around it be played.
struct Tour : widget::Widget {
	struct Card : widget::OpaqueWidget {
		Btn *next, *close;
		Card() {
			next = button(this, 0, 0, 72, 26, "", [] { tour(at + 1 < kHintCount, at + 1); });
			next->dynamic = [] { return std::string(at + 1 < kHintCount ? "NEXT" : "DONE"); };
			next->lit = [] { return true; };
			close = button(this, 0, 0, 92, 26, "No more hints", [] { tour(false); });
			close->flat = true, close->size = 13.f;
		}
		void draw(const DrawArgs& a) override {
			if (at < 0 || at >= kHintCount) return;
			kit::box(a.vg, box.zeroPos(), hex(0x30261C), 9.f);
			frame(a.vg, box.zeroPos(), hex(kAccent), 9.f, 1.5f);
			text(a.vg, 16, 23, kHints[at].title, 17.f, hex(kText), NVG_ALIGN_LEFT, true, box.size.x - 32);
			font(a.vg, false);
			nvgFontSize(a.vg, 14.f);
			nvgTextAlign(a.vg, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
			nvgTextLineHeight(a.vg, 1.3f);
			nvgFillColor(a.vg, hex(kText, 0.85f));
			nvgTextBox(a.vg, 16, 50, box.size.x - 32, kHints[at].words, nullptr);
			text(a.vg, 16, box.size.y - 23, string::f("%d / %d", at + 1, kHintCount), 13.f, hex(kDim));
			OpaqueWidget::draw(a);
		}
	}* card;
	Rect aim;  // what the hint speaks of
	Tour() { card = new Card, addChild(card); }
	/// Nothing under the pointer but the card itself.
	void step() override {
		if (at >= 0) {
			aim = hintAim(at);
			const Vec s(330, 148);
			Vec p;
			if (aim.size.x <= 0.f) p = Vec((box.size.x - s.x) / 2, 90);
			else if (aim.getBottom() + 16 + s.y < box.size.y - 30) p = Vec(aim.getCenter().x - s.x / 2, aim.getBottom() + 14);  // under it
			else p = Vec(aim.getCenter().x - s.x / 2, aim.pos.y - s.y - 14);                                              // over it
			if (aim.size.x > 0.f && aim.pos.x < 60.f && aim.size.y > 60.f) p = Vec(aim.getRight() + 14, aim.pos.y);            // the list: beside it
			p.x = math::clamp(p.x, 10.f, std::max(10.f, box.size.x - s.x - 10.f));
			p.y = math::clamp(p.y, 10.f, std::max(10.f, box.size.y - s.y - 10.f));
			card->box = Rect(p.round(), s);
			card->next->box.pos = Vec(s.x - 88, s.y - 36);
			card->close->box.pos = Vec(s.x - 188, s.y - 36);
		}
		Widget::step();
	}
	void draw(const DrawArgs& a) override {
		if (at < 0) return;
		if (aim.size.x > 0.f) {
			const float beat = 0.5f + 0.5f * std::sin(float(std::fmod(system::getTime(), 60.0)) * 4.f);
			frame(a.vg, aim.grow(Vec(4, 4)), hex(kAccent, 0.55f + 0.45f * beat), 8.f, 2.5f);
		}
		Widget::draw(a);
	}
};

widget::Widget* createWelcome() { return new Welcome; }
widget::Widget* createTour() { return new Tour; }
bool tourOpen() { return at >= 0; }
void tour(bool open, int hint) { at = open ? hint : -1; if (open) hintShown(hint); }
}  // namespace shell
