// The menus: see MenuLook.hpp.
#include "MenuLook.hpp"
#include "Kit.hpp"
#include <algorithm>
#include <map>

using namespace rack;
using namespace kit;

namespace menulook {
namespace {

constexpr float kFont = 16.f, kPad = 14.f, kEdge = 6.f, kTitle = 32.f, kField = 36.f;
constexpr int kLong = 15;  // rows: beyond, a word typed finds

struct Bar;
struct State {
	std::string find;                 // what was typed
	float slide = 0.f, head = 0.f, view = 0.f, all = 0.f, wide = 0.f;
	int rows = 0, seen = 0;           // the choices, those the word leaves
	bool placed = false, keys = false;  // opened on what is chosen; the row lit is the keys', not the mouse's
	ui::MenuItem* at = nullptr;       // that row
	Vec mouse;
	const widget::Widget* title = nullptr;
	std::vector<widget::Widget*> hid;  // by the word typed
	Bar* bar = nullptr;
	bool longOne() const { return rows > kLong; }
	float most() const { return std::max(0.f, all - view); }
};
std::map<const ui::Menu*, State> states;

/// The bar at the right of a list that slides: dragged, or clicked.
struct Bar : widget::OpaqueWidget {
	ui::Menu* menu = nullptr;
	Rect grip() const {
		const State& s = states[menu];
		const float h = std::max(24.f, box.size.y * s.view / std::max(1.f, s.all));
		return Rect(Vec(box.size.x - 8.f, (box.size.y - h) * (s.most() > 0.f ? s.slide / s.most() : 0.f)), Vec(4.f, h));
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		State& s = states[menu];
		const Rect g = grip();
		if (e.pos.y < g.pos.y || e.pos.y > g.getBottom()) s.slide = math::clamp((e.pos.y - g.size.y / 2) / std::max(1.f, box.size.y - g.size.y), 0.f, 1.f) * s.most();
	}
	void onDragMove(const DragMoveEvent& e) override {
		State& s = states[menu];
		s.slide = math::clamp(s.slide + e.mouseDelta.y * s.most() / std::max(1.f, box.size.y - grip().size.y), 0.f, s.most());
	}
	void draw(const DrawArgs& a) override {
		const bool on = APP->event->hoveredWidget == this || APP->event->getDraggedWidget() == this;
		kit::box(a.vg, Rect(Vec(box.size.x - 8.f, 0), Vec(4, box.size.y)), hex(kGround), 2.f);
		kit::box(a.vg, grip(), hex(on ? kDim : kFaint), 2.f);
	}
};

bool ends(const std::string& s, const std::string& with) { return s.size() >= with.size() && s.compare(s.size() - with.size(), with.size(), with) == 0; }

/// A row, as it is read: its name, what it says of it, what is at its right, chosen or not, a menu behind it.
struct Read {
	std::string name, more, right;
	bool chosen = false, opens = false;
	explicit Read(const ui::MenuItem* i) {
		name = string::trim(i->text), right = i->rightText;
		if (ends(right, RIGHT_ARROW)) opens = true, right.resize(right.size() - std::strlen(RIGHT_ARROW));
		if (const size_t k = right.find(CHECKMARK_STRING); k != std::string::npos) chosen = true, right.erase(k, std::strlen(CHECKMARK_STRING));
		right = string::trim(right);
		if (const size_t k = name.find("  ("); k != std::string::npos && k > 0 && name.back() == ')')  // "808 Dist  (distorted drill 808)"
			more = name.substr(k + 3, name.size() - k - 4), name.resize(k);
	}
};
bool fits(const std::string& hay, const std::string& find) { return string::lowercase(hay).find(find) != std::string::npos; }

ui::Menu* menuOf(const widget::Widget* w) { return dynamic_cast<ui::Menu*>(w->parent); }
State* stateOf(const widget::Widget* w) {
	const auto s = states.find(menuOf(w));
	return s == states.end() ? nullptr : &s->second;
}
bool isLit(const ui::MenuItem* i) {
	if (i->disabled) return false;
	const ui::Menu* m = menuOf(i);
	if (m && m->activeEntry == i) return true;
	const State* s = stateOf(i);
	return s && s->keys ? s->at == i : APP->event->hoveredWidget == i;
}
std::vector<ui::MenuItem*> choices(ui::Menu* m) {
	std::vector<ui::MenuItem*> v;
	for (widget::Widget* c : m->children)
		if (auto* i = dynamic_cast<ui::MenuItem*>(c); i && i->visible && !i->disabled) v.push_back(i);
	return v;
}
/// The word typed: the rows that have it, the whole group when its name has it.
void sift(ui::Menu* m, State& s) {
	bool group = false;
	widget::Widget* head = nullptr;
	auto hide = [&](widget::Widget* w) { w->visible = false, s.hid.push_back(w); };
	for (widget::Widget* c : m->children) {
		if (c == s.bar || c == s.title || !c->visible) continue;
		if (auto* l = dynamic_cast<ui::MenuLabel*>(c)) {
			group = fits(l->text, s.find), head = l;
			hide(l);
		}
		else if (auto* i = dynamic_cast<ui::MenuItem*>(c)) {
			if (!group && !fits(i->text + " " + i->rightText, s.find)) hide(i);
			else if (head) head->visible = true, head = nullptr;
		}
		else hide(c);
	}
}

}  // namespace

float top(ui::Menu* m) { return states[m].head; }
void gone(ui::Menu* m) { states.erase(m); }

void layout(ui::Menu* m) {
	State& s = states[m];
	for (widget::Widget* c : m->children)
		if (std::find(s.hid.begin(), s.hid.end(), c) != s.hid.end()) c->visible = true;
	s.hid.clear(), s.title = nullptr, s.rows = 0;
	const widget::Widget* first = nullptr;
	for (widget::Widget* c : m->children) {
		if (c == s.bar || !c->visible) continue;
		if (!first && dynamic_cast<ui::MenuLabel*>(c)) s.title = c;
		first = first ? first : c;
		s.rows += dynamic_cast<ui::MenuItem*>(c) != nullptr;
	}
	if (!s.find.empty()) sift(m, s);
	// Its size: as wide as its widest row, never narrower while a word is typed; no higher than the window.
	float w = std::max(s.wide, s.longOne() ? 250.f : 120.f);
	s.all = 0.f, s.seen = 0;
	const widget::Widget* chosen = nullptr;
	float chosenAt = 0.f;
	for (widget::Widget* c : m->children) {
		if (c == s.bar || !c->visible) continue;
		w = std::max(w, c->box.size.x);
		if (c == s.title) continue;
		if (auto* i = dynamic_cast<ui::MenuItem*>(c)) {
			s.seen++;
			if (!chosen && i->rightText.find(CHECKMARK_STRING) != std::string::npos) chosen = i, chosenAt = s.all;
		}
		s.all += c->box.size.y;
	}
	assert(m->parent);
	const Vec room = m->parent->box.size;
	s.wide = w = std::min(w, room.x - 8.f);
	s.head = (s.title ? kTitle : kEdge) + (s.longOne() ? kField : 0.f);
	m->box.size = Vec(w, std::min(s.head + std::max(s.all, kRow) + kEdge, room.y - 8.f));
	s.view = m->box.size.y - s.head - kEdge;
	if (!s.placed && s.rows) {
		s.placed = true;
		if (chosen) s.slide = chosenAt - s.view / 2 + kRow / 2;
	}
	s.slide = math::clamp(s.slide, 0.f, s.most());
	// The rows: one starts right under the head, those before it are above the menu, out of reach.
	float from = 0.f, y = 0.f;
	for (widget::Widget* c : m->children) {
		if (c == s.bar || c == s.title || !c->visible) continue;
		if (y < s.slide - 0.5f) from = y + c->box.size.y;
		y += c->box.size.y;
	}
	y = 0.f;
	for (widget::Widget* c : m->children) {
		if (c == s.bar || !c->visible) continue;
		c->box.size.x = w;
		if (c == s.title) {
			c->box.pos = Vec();
			continue;
		}
		c->box.pos = Vec(0.f, y < from ? y - from : s.head + y - from);
		y += c->box.size.y;
	}
	if (s.most() > 0.5f && !s.bar) s.bar = new Bar, s.bar->menu = m, m->addChild(s.bar);
	if (s.bar) s.bar->visible = s.most() > 0.5f, s.bar->box = Rect(Vec(w - 12.f, s.head), Vec(12.f, s.view));
	if (const Vec at = APP->scene->mousePos; !at.equals(s.mouse)) s.mouse = at, s.keys = false;
	if (s.keys && s.at && std::find(m->children.begin(), m->children.end(), s.at) == m->children.end()) s.at = nullptr;
	m->box = m->box.nudge(m->parent->box.zeroPos());
}

void draw(ui::Menu* m, const widget::Widget::DrawArgs& a) {
	State& s = states[m];
	const Rect r = m->box.zeroPos();
	NVGcontext* vg = a.vg;
	nvgBeginPath(vg);
	nvgRect(vg, -14, -10, r.size.x + 28, r.size.y + 30);
	nvgFillPaint(vg, nvgBoxGradient(vg, 0, 4, r.size.x, r.size.y, 8, 14, nvgRGBAf(0, 0, 0, 0.55f), nvgRGBAf(0, 0, 0, 0)));
	nvgFill(vg);
	kit::box(vg, r, hex(kRaised), 6.f);
	kit::frame(vg, r, hex(kLine), 6.f);
	if (s.longOne()) {
		const Rect f(Vec(9, s.head - kField + 2), Vec(r.size.x - 18, 27));
		kit::box(vg, f, hex(kGround), 5.f);
		kit::frame(vg, f, hex(s.find.empty() ? kLine : kAccent), 5.f);
		const float y = f.getCenter().y;
		nvgBeginPath(vg);
		nvgCircle(vg, f.pos.x + 13, y - 1.5f, 4.5f), nvgMoveTo(vg, f.pos.x + 16.3f, y + 1.8f), nvgLineTo(vg, f.pos.x + 20, y + 5.5f);
		nvgStrokeColor(vg, hex(kDim)), nvgStrokeWidth(vg, 1.5f);
		nvgStroke(vg);
		text(vg, f.pos.x + 28, y, s.find.empty() ? std::string("Type to find") : s.find, 15.f, hex(s.find.empty() ? kFaint : kText));
		if (!s.find.empty()) kit::box(vg, Rect(Vec(f.pos.x + 30 + textW(vg, s.find, 15.f), y - 8), Vec(1.5f, 16)), hex(kAccent), 0.f);
		text(vg, f.getRight() - 9, y, string::f("%d", s.seen), 13.f, hex(kFaint), NVG_ALIGN_RIGHT);
	}
	if (!s.seen && !s.find.empty()) text(vg, kPad, s.head + kRow / 2, "Nothing of that name", 15.f, hex(kDim));
	for (widget::Widget* c : m->children)
		if (c == s.title || c == s.bar)
			if (c->visible) m->drawChild(c, a);
	nvgSave(vg);
	nvgIntersectScissor(vg, 0, s.head, r.size.x, s.view);
	for (widget::Widget* c : m->children)
		if (c != s.title && c != s.bar && c->visible && c->box.pos.y >= s.head - 0.5f && c->box.pos.y < s.head + s.view) m->drawChild(c, a);
	nvgRestore(vg);
}

void wheel(ui::Menu* m, const widget::Widget::HoverScrollEvent& e) {
	State& s = states[m];
#if defined ARCH_MAC
	constexpr float way = 1.f;  // an Apple mouse gives points: the list follows the finger
#else
	constexpr float way = 1.56f;  // a notch: three rows
#endif
	s.slide = math::clamp(s.slide - e.scrollDelta.y * way, 0.f, s.most());
	e.consume(m);
}

float rowWidth(const ui::MenuItem* i) {
	const Read r(i);
	NVGcontext* vg = APP->window->vg;
	float w = 2 * kPad + 8.f + textW(vg, r.name, kFont, r.chosen);
	if (!r.more.empty()) w += 10.f + textW(vg, r.more, 14.f);
	if (!r.right.empty()) w += 26.f + textW(vg, r.right, 14.f);
	if (r.chosen) w += 26.f;
	if (r.opens) w += 16.f;
	return std::ceil(w);
}

void row(NVGcontext* vg, ui::MenuItem* i, float offset) {
	const Read r(i);
	const State* s = stateOf(i);
	const bool lit = isLit(i), bar = s && s->bar && s->bar->visible;
	const float w = i->box.size.x - (bar ? 8.f : 0.f), h = i->box.size.y, y = h / 2 + 0.5f;
	if (r.chosen) kit::box(vg, Rect(Vec(5, 1), Vec(w - 10, h - 2)), hex(kAccent, lit ? 0.24f : 0.14f), 4.f), kit::box(vg, Rect(Vec(5, 1), Vec(3, h - 2)), hex(kAccent), 1.f);
	else if (lit) kit::box(vg, Rect(Vec(5, 1), Vec(w - 10, h - 2)), hex(0x3A2E23), 4.f);
	float x = w - kPad;
	if (r.opens) {
		nvgBeginPath(vg);
		nvgMoveTo(vg, x - 5, y - 5), nvgLineTo(vg, x, y), nvgLineTo(vg, x - 5, y + 5);
		nvgStrokeColor(vg, hex(lit ? kText : kDim)), nvgStrokeWidth(vg, 1.6f);
		nvgStroke(vg);
		x -= 16.f;
	}
	if (r.chosen) {
		nvgBeginPath(vg);
		nvgMoveTo(vg, x - 11, y), nvgLineTo(vg, x - 7, y + 4), nvgLineTo(vg, x, y - 5);
		nvgStrokeColor(vg, hex(kAccent)), nvgStrokeWidth(vg, 2.f);
		nvgStroke(vg);
		x -= 26.f;
	}
	if (!r.right.empty()) text(vg, x, y, r.right, 14.f, hex(i->disabled ? kFaint : kDim), NVG_ALIGN_RIGHT), x -= textW(vg, r.right, 14.f) + 12.f;
	const float from = kPad + offset;
	text(vg, from, y, r.name, kFont, hex(i->disabled ? kFaint : r.chosen ? kAccent : kText), NVG_ALIGN_LEFT, r.chosen, x - from + 6.f);
	if (!r.more.empty()) {
		const float at = from + textW(vg, r.name, kFont, r.chosen) + 10.f;
		if (x - at > 20.f) text(vg, at, y, r.more, 14.f, hex(lit ? kDim : kFaint), NVG_ALIGN_LEFT, false, x - at + 6.f);
	}
}

/// The title of the menu; the name of a group, on its line; else words to read.
float labelWidth(const ui::MenuLabel* l) {
	const State* s = stateOf(l);
	const bool title = s && s->title == l;
	return std::ceil(2 * kPad + 8.f + textW(APP->window->vg, l->text, title ? 16.f : 14.f, true));
}
void label(NVGcontext* vg, ui::MenuLabel* l) {
	const State* s = stateOf(l);
	const float w = l->box.size.x;
	if (s && s->title == l) return text(vg, kPad, kTitle / 2 + 1.f, l->text, 16.f, hex(kAccent), NVG_ALIGN_LEFT, true, w - 2 * kPad + 6.f);
	const float y = l->box.size.y / 2 + 1.f;
	const bool group = l->text.size() <= 30;
	text(vg, kPad, y, l->text, group ? 13.f : 14.f, hex(kDim), NVG_ALIGN_LEFT, group, w - 2 * kPad + 6.f);
	if (const float from = kPad + textW(vg, l->text, 13.f, true) + 10.f; group && w - kPad - from > 12.f) kit::box(vg, Rect(Vec(from, std::round(y)), Vec(w - kPad - from, 1)), hex(kLine), 0.f);
}

// --- the keys

static ui::Menu* deepest() {
	ui::Menu* m = nullptr;
	for (widget::Widget* c : APP->scene->children)
		if (auto* o = dynamic_cast<ui::MenuOverlay*>(c); o && !o->requestedDelete)
			for (widget::Widget* k : o->children)
				if (auto* first = dynamic_cast<ui::Menu*>(k)) {
					m = first;
					break;
				}
	while (m && m->childMenu) m = m->childMenu;
	return m;
}
static void go(ui::Menu* m, State& s, ui::MenuItem* i) {
	s.at = i, s.keys = true;
	if (!i) return;
	layout(m);
	float y = 0.f;
	for (widget::Widget* c : m->children) {
		if (c == i) break;
		if (c != s.bar && c != s.title && c->visible) y += c->box.size.y;
	}
	if (y < s.slide) s.slide = y;
	if (y + i->box.size.y > s.slide + s.view) s.slide = y + i->box.size.y - s.view;
}
static ui::MenuItem* lit(ui::Menu* m, const State& s) {
	for (ui::MenuItem* i : choices(m))
		if (s.keys ? s.at == i : APP->event->hoveredWidget == i) return i;
	return nullptr;
}
static bool enter(ui::Menu* m, ui::MenuItem* i, bool act) {
	if (ui::Menu* child = i->createChildMenu()) {
		open(i, m, child);
		const auto v = choices(child);
		if (!v.empty()) go(child, states[child], v[0]);
		return true;
	}
	if (act) i->doAction();
	return act;
}

bool key(const widget::Widget::HoverKeyEvent& e) {
	if (e.action != GLFW_PRESS && e.action != GLFW_REPEAT) return false;
	ui::Menu* m = deepest();
	if (!m) return false;
	State& s = states[m];
	const int mods = e.mods & RACK_MOD_MASK;
	if (mods & ~GLFW_MOD_SHIFT) return false;
	const std::vector<ui::MenuItem*> v = choices(m);
	ui::MenuItem* now = lit(m, s);
	const int n = int(v.size()), at = int(std::find(v.begin(), v.end(), now) - v.begin());
	switch (e.key) {
		case GLFW_KEY_DOWN: if (n) go(m, s, v[now ? (at + 1) % n : 0]); return true;
		case GLFW_KEY_UP: if (n) go(m, s, v[now ? (at + n - 1) % n : n - 1]); return true;
		case GLFW_KEY_RIGHT: if (now) enter(m, now, false); return true;
		case GLFW_KEY_ENTER: case GLFW_KEY_KP_ENTER: if (now) enter(m, now, true); return true;
		case GLFW_KEY_LEFT:
			for (widget::Widget* c : m->parent->children)
				if (auto* p = dynamic_cast<ui::Menu*>(c); p && p->childMenu == m) {
					auto* row = dynamic_cast<ui::MenuItem*>(p->activeEntry);
					p->activeEntry = nullptr;
					p->setChildMenu(nullptr);  // `m` is gone
					go(p, states[p], row);
					break;
				}
			return true;
		case GLFW_KEY_BACKSPACE:
			while (!s.find.empty() && (uint8_t(s.find.back()) & 0xC0) == 0x80) s.find.pop_back();
			if (!s.find.empty()) s.find.pop_back();
			layout(m);
			return true;
		default: break;
	}
	std::string c = string::lowercase(e.keyName);
	if (e.key >= GLFW_KEY_0 && e.key <= GLFW_KEY_9) c = char('0' + e.key - GLFW_KEY_0);  // the row of digits, whatever the keyboard writes without Shift
	if (e.key >= GLFW_KEY_KP_0 && e.key <= GLFW_KEY_KP_9) c = char('0' + e.key - GLFW_KEY_KP_0);
	if (c.empty()) return false;
	if (s.longOne()) {
		s.find += c, s.slide = 0.f;
		layout(m);
		const auto left = choices(m);
		s.at = left.empty() ? nullptr : left[0], s.keys = true;
		return true;
	}
	for (int k = 1; k <= n; k++)  // a short one: the next row that starts so
		if (ui::MenuItem* i = v[(now ? at + k : k - 1) % n]; string::lowercase(i->text).rfind(c, 0) == 0) {
			go(m, s, i);
			break;
		}
	return true;
}

void theme() {
	BNDtheme t = *bndGetTheme();
	t.menuTheme.innerColor = hex(kRaised), t.menuTheme.textColor = hex(kDim), t.menuTheme.textSelectedColor = hex(kText);
	t.menuItemTheme.textColor = t.menuItemTheme.textSelectedColor = hex(kText), t.menuItemTheme.innerSelectedColor = hex(kHover);
	t.tooltipTheme.innerColor = hex(kRaised), t.tooltipTheme.textColor = hex(kText), t.tooltipTheme.outlineColor = hex(kLine);
	t.textFieldTheme.innerColor = hex(kGround), t.textFieldTheme.innerSelectedColor = hex(0x17120E), t.textFieldTheme.outlineColor = hex(kAccent);
	t.textFieldTheme.textColor = t.textFieldTheme.textSelectedColor = hex(kText), t.textFieldTheme.itemColor = hex(0xA8702A);
	t.sliderTheme.itemColor = hex(0xA8702A), t.sliderTheme.innerColor = hex(kGround), t.sliderTheme.innerSelectedColor = hex(kHover);
	bndSetTheme(t);
}

}  // namespace menulook
