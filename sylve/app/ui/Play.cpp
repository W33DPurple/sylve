// The KEYBOARD page of the deck: the pads of the machine shown, under the mouse and
// under the computer's keys (host/Keys.hpp). While it is open the letters play.
#include "Shell.hpp"
#include "Kit.hpp"
#include "../host/Host.hpp"
#include "../host/Keys.hpp"
#include "../../src/core/PushDraw.hpp"
#include "../../src/core/VirtualPush.hpp"

using namespace rack;
using namespace kit;
using host::Host;

namespace shell {
static Host& H() { return host::get(); }
static bool open = false;
static int from = 0;            // the row of pads under the lowest row of keys
static float force = 100.f / 127.f;
static int typed[push::kPadCount];  // the key that holds a pad, 0 = none

/// Four rows of eight keys, by their place (Z is where a French keyboard has W).
static const int kKeys[4][8] = {
	{GLFW_KEY_Z, GLFW_KEY_X, GLFW_KEY_C, GLFW_KEY_V, GLFW_KEY_B, GLFW_KEY_N, GLFW_KEY_M, GLFW_KEY_COMMA},
	{GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_F, GLFW_KEY_G, GLFW_KEY_H, GLFW_KEY_J, GLFW_KEY_K},
	{GLFW_KEY_Q, GLFW_KEY_W, GLFW_KEY_E, GLFW_KEY_R, GLFW_KEY_T, GLFW_KEY_Y, GLFW_KEY_U, GLFW_KEY_I},
	{GLFW_KEY_1, GLFW_KEY_2, GLFW_KEY_3, GLFW_KEY_4, GLFW_KEY_5, GLFW_KEY_6, GLFW_KEY_7, GLFW_KEY_8}};
static std::string keyWord(int key) {
	const char* n = glfwGetKeyName(key, 0);
	return n ? string::uppercase(n) : std::string();
}
static VirtualPushHost* vp() { return H().core ? dynamic_cast<VirtualPushHost*>(H().core->m) : nullptr; }

static void letGo() {
	for (int p = 0; p < push::kPadCount; p++)
		if (typed[p]) typed[p] = 0, keys::pad(false, p / 8, p % 8, 0);
}
static void rows(int to) {
	letGo();
	from = to;
}
bool playOpen() { return open; }
void playShown(bool on) {
	if (on == open) return;
	open = on;
	letGo();
	if (on) keys::show();
}
/// The keys of the page: letters and digits = pads, arrows = octave and rows.
bool playKey(const widget::Widget::HoverKeyEvent& e) {
	if (!open || (e.action != GLFW_PRESS && e.action != GLFW_RELEASE && e.action != GLFW_REPEAT)) return false;
	if (e.mods & (RACK_MOD_CTRL | GLFW_MOD_ALT) && e.action != GLFW_RELEASE) return false;
	for (int r = 0; r < 4; r++)
		for (int c = 0; c < 8; c++) {
			if (kKeys[r][c] != e.key) continue;
			if (e.action == GLFW_RELEASE) {
				for (int p = 0; p < push::kPadCount; p++)
					if (typed[p] == e.key) typed[p] = 0, keys::pad(false, p / 8, p % 8, 0);
			}
			else if (e.action == GLFW_PRESS) {
				const int p = (from + r) * 8 + c;
				if (typed[p]) return true;
				typed[p] = e.key;
				keys::pad(true, from + r, c, (e.mods & GLFW_MOD_SHIFT) ? 127 : math::clamp(int(force * 127.f), 1, 127));
			}
			return true;
		}
	if (e.action != GLFW_PRESS) return false;
	if (e.key == GLFW_KEY_LEFT) return keys::press(push::Button::OctaveDown), true;
	if (e.key == GLFW_KEY_RIGHT) return keys::press(push::Button::OctaveUp), true;
	if (e.key == GLFW_KEY_UP) return rows(4), true;
	if (e.key == GLFW_KEY_DOWN) return rows(0), true;
	return false;
}

struct Pads : widget::OpaqueWidget {
	int held = -1;  // the pad under the mouse button
	int hover = -1;
	int at(Vec p) const {
		const int c = int(std::floor(p.x / (box.size.x / 8))), r = 7 - int(std::floor(p.y / (box.size.y / 8)));
		return c < 0 || c > 7 || r < 0 || r > 7 ? -1 : r * 8 + c;
	}
	Rect cell(int p) const {
		const float w = box.size.x / 8, h = box.size.y / 8;
		return Rect(Vec((p % 8) * w, (7 - p / 8) * h), Vec(w - 3, h - 3));
	}
	void hold(int p) {
		if (p == held) return;
		if (held >= 0) keys::pad(false, held / 8, held % 8, 0);
		held = p;
		if (held >= 0) keys::pad(true, held / 8, held % 8, math::clamp(int(force * 127.f), 1, 127));
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		hold(e.action == GLFW_PRESS ? at(e.pos) : -1);
	}
	void onDragMove(const DragMoveEvent& e) override {  // slid from pad to pad
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && held >= 0)
			if (const int p = at(APP->scene->mousePos.minus(getAbsoluteOffset(Vec()))); p >= 0) hold(p);
	}
	void onDragEnd(const DragEndEvent& e) override { hold(-1); }
	void onHover(const HoverEvent& e) override { hover = at(e.pos), OpaqueWidget::onHover(e); }
	void onLeave(const LeaveEvent& e) override { hover = -1; }
	void draw(const DrawArgs& a) override {
		VirtualPushHost* v = vp();
		if (!v) return;
		const double t = system::getTime();
		for (int p = 0; p < push::kPadCount; p++) {
			const Rect r = cell(p);
			const push::PadState& s = v->surface().pad(p / 8, p % 8);
			const bool off = pushdraw::padIsOff(s), down = p == held || typed[p];
			const NVGcolor c = off ? hex(kRaised) : pushdraw::padColorAt(s, t);
			kit::box(a.vg, r, c, 4.f);
			if (down) kit::box(a.vg, r, hex(0xFFFFFF, 0.45f), 4.f);
			else if (p == hover) frame(a.vg, r, hex(kText), 4.f);
			const int k = p / 8 - from;
			if (k < 0 || k > 3) continue;
			const float light = 0.3f * c.r + 0.59f * c.g + 0.11f * c.b;
			text(a.vg, r.pos.x + r.size.x / 2, r.pos.y + r.size.y / 2 + 0.5f, keyWord(kKeys[k][p % 8]), 13.f, down || light > 0.42f ? hex(kGround) : hex(kText, off ? 0.55f : 0.9f), NVG_ALIGN_CENTER, true);
		}
	}
};

struct Play : widget::Widget {
	Pads* pads;
	Btn *low, *high, *less, *more, *notes, *steps, *track, *rec, *midiB, *own, *inKey;
	Fader* f;
	int64_t of = -2;
	keys::Layout l;
	Play() {
		pads = put(this, new Pads, 16, 8, 500, 210);
		less = button(this, 0, 0, 92, 25, "Octave -", [] { keys::press(push::Button::OctaveDown); });
		more = button(this, 0, 0, 92, 25, "Octave +", [] { keys::press(push::Button::OctaveUp); });
		low = button(this, 0, 0, 92, 25, "Lower rows", [] { rows(0); });
		low->lit = [] { return from == 0; };
		high = button(this, 0, 0, 92, 25, "Upper rows", [] { rows(4); });
		high->lit = [] { return from == 4; };
		notes = button(this, 0, 0, 60, 25, "NOTES", [] { keys::press(push::Button::Note); });
		notes->lit = [this] { return !steps->lit() && !track->lit(); };
		track = button(this, 0, 0, 60, 25, "TRACK", [] { keys::press(push::Button::Track); });
		track->lit = [] { VirtualPushHost* v = vp(); return v && v->surface().button(push::Button::Track) == push::Led::Full; };
		track->tip = "RACINE, SPORE: pads that change the line while it plays (higher, half, double, holes, loops). The others: mute, solo, level";
		steps = button(this, 0, 0, 60, 25, "STEPS", [] { keys::press(push::Button::Clip); });
		steps->lit = [] { VirtualPushHost* v = vp(); return v && v->surface().button(push::Button::Clip) == push::Led::Full; };
		rec = button(this, 0, 0, 188, 25, "● RECORD WHAT I PLAY", [] { keys::press(push::Button::Record); });
		rec->tint = hex(kRed);
		rec->lit = [] { VirtualPushHost* v = vp(); const push::Led l = v ? v->surface().button(push::Button::Record) : push::Led::Off; return l != push::Led::Off && l != push::Led::Dim; };
		f = put(this, new Fader, 0, 0, 188, 22);
		f->get = [] { return force; };
		f->set = [](float v) { force = std::max(v, 0.01f); };
		f->home = 100.f / 127.f;
		f->value = [] { return string::f("How hard: %d %%", int(std::lround(force * 100.f))); };
		midiB = button(this, 0, 0, 188, 25, "", [] {
			ui::Menu* m = createMenu();
			m->addChild(createMenuLabel("A MIDI keyboard plays the machine shown"));
			m->addChild(createMenuItem("Any keyboard plugged in", CHECKMARK(keys::midi.empty()), [] { keys::midi.clear(); }));
			m->addChild(createMenuItem("None", CHECKMARK(keys::midi == "-"), [] { keys::midi = "-"; }));
			const std::vector<std::string> v = keys::inputs();
			for (const std::string& n : v) m->addChild(createMenuItem(n, CHECKMARK(keys::midi == n), [n] { keys::midi = n; }));
			if (v.empty()) m->addChild(createMenuLabel("None found. Plug it in: it is seen within two seconds"));
		});
		midiB->dynamic = [] {
			const std::string p = keys::playing();
			return (keys::midi == "-" ? std::string("MIDI keyboard: none") : !p.empty() ? p : !keys::busy().empty() ? std::string("MIDI keyboard: in use") : std::string("MIDI keyboard: not found")) + "  ▾";
		};
		midiB->lit = [] { return keys::heard(); };
		midiB->left = true;
		own = button(this, 0, 0, 92, 25, "AS PLAYED", [] { keys::asPlayed = true; });
		own->lit = [] { return keys::asPlayed.load(); };
		own->tip = "A key of the MIDI keyboard plays its own note, in the scale or not";
		inKey = button(this, 0, 0, 92, 25, "IN KEY", [] { keys::asPlayed = false; });
		inKey->lit = [] { return !keys::asPlayed; };
		inKey->tip = "A key of the MIDI keyboard plays the nearest note of the scale";
	}
	void step() override {
		const float w = math::clamp(box.size.x - 470.f, 330.f, 640.f), x = 16 + w + 14;
		pads->box = Rect(Vec(16, 8), Vec(w, box.size.y - 16));
		less->box.pos = Vec(x, 26), more->box.pos = Vec(x + 96, 26);
		low->box.pos = Vec(x, 54), high->box.pos = Vec(x + 96, 54);
		notes->box.pos = Vec(x, 82), steps->box.pos = Vec(x + 64, 82), track->box.pos = Vec(x + 128, 82);
		rec->box.pos = Vec(x, 110), f->box.pos = Vec(x, 139);
		midiB->box.pos = Vec(x, 165), own->box.pos = Vec(x, 193), inKey->box.pos = Vec(x + 96, 193);
		host::Item* i = H().find(played());
		if (const int64_t id = i ? i->id : -1; id != of) {
			of = id;
			l = keys::layout(i ? i->m->model->slug : "");
			letGo();
			if (open) keys::show();
		}
		Widget::step();
	}
	void draw(const DrawArgs& a) override {
		const float x = pads->box.getRight() + 14;
		host::Item* i = H().find(played());
		if (!H().core || !i) return text(a.vg, 16, 30, "Choose a machine on the left: the keyboard plays it.", 16.f, hex(kText));
		text(a.vg, x, 14, i->name, 15.f, i->color, NVG_ALIGN_LEFT, true, 188);
		const float tx = x + 204, w = box.size.x - tx - 14;
		if (w > 110.f) {
			nvgSave(a.vg);
			font(a.vg, false);
			nvgFontSize(a.vg, 13.f);
			nvgTextAlign(a.vg, NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE);
			nvgTextLineHeight(a.vg, 1.3f);
			float y = 23.f;
			const std::string busy = keys::busy(), hears = keys::playing();
			const std::string midi = !busy.empty() ? busy + ": another program is using it. Close that program: Sylve hears it within half a minute." : hears.empty() ? "" : !keys::asPlayed && l.rows > 0 ? "On a MIDI keyboard every key is the nearest note of the scale." : l.midi;
			for (const std::string& s : {std::string(l.what), midi, std::string("While this page is open the letters play; Shift = harder. Left and right arrows: octave. Up and down: rows. Space still plays and stops."),
			                             std::string("RECORD writes what you play into the pattern of the machine, while Sylve plays.")}) {
				if (s.empty()) continue;
				nvgFillColor(a.vg, hex(y < 24.f || (s == midi && !busy.empty()) ? kText : kDim));
				nvgTextBox(a.vg, tx, y, w, s.c_str(), nullptr);
				float b[4];
				nvgTextBoxBounds(a.vg, tx, y, w, s.c_str(), nullptr, b);
				y = b[3] + 20.f;
				if (y > box.size.y - 10) break;
			}
			nvgRestore(a.vg);
		}
		Widget::draw(a);
	}
};
widget::Widget* createPlay() { return new Play; }
}  // namespace shell
