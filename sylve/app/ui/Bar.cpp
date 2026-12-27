// The bar above the panel shown, for the mouse: its help, its sounds one after the other with the name big,
// GEN, MUTATE, ANCHOR, UNDO, the pages of the tab, the panel close up. And the list of the sounds.
#include "Kit.hpp"
#include "Shell.hpp"
#include "../host/Host.hpp"
#include "../host/Keys.hpp"
#include "../../src/core/AllScenes.hpp"
#include "../../src/core/AppSpot.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/PlayDir.hpp"
#include "../../src/core/Shared.hpp"

namespace shell {
using namespace kit;
using host::Host;
using host::Item;
using L = core::AppLink;

namespace {
Host& H() { return host::get(); }
void gather(widget::Widget* w, std::vector<appcore::Spots*>& out) {
	if (auto* s = dynamic_cast<appcore::Spots*>(w)) out.push_back(s);
	for (widget::Widget* c : w->children)
		if (c->visible) gather(c, out);
}
std::vector<appcore::Spots*> spotsOf(int64_t id) {
	std::vector<appcore::Spots*> v;
	if (Item* i = H().find(id)) gather(i->mw, v);
	return v;
}
Instrument* machine(int64_t id) {
	Item* i = H().find(id);
	return i ? dynamic_cast<Instrument*>(i->m) : nullptr;
}

/// The sound that plays, as the machine says it.
struct Sound {
	int64_t id = -1;
	uint32_t seen = 0;
	int count = 0, current = -1;
	std::string what, name;
	double at = 0.0;
	void step(int64_t now, double every) {
		if (now != id) id = now, count = 0, current = -1, name.clear(), at = 0.0;
		Instrument* m = machine(id);
		if (!m) return;
		if (m->app.lock()) {
			if (m->app.soundSerial != seen) seen = m->app.soundSerial, count = m->app.count, current = m->app.current, what = m->app.what, name = m->app.name;
			m->app.unlock();
		}
		const double t = system::getTime();
		if (t > at) at = t + every, m->app.ask(L::W_SOUND);
	}
};
Sound sound;
void soundBy(int by) {
	if (Instrument* m = machine(sound.id)) m->app.go += by, m->app.ask(L::W_GO | L::W_SOUND);
}
bool listOpen = false;

/// What a machine does with two buttons of the Push held together, and that no panel has.
struct Two { const char *say, *how; push::Button held, tap; const char* on; };
static const Two kTwo[] = {
	{"Keep what I just played", "The last notes, played with nothing recording, written in time", push::Button::Shift, push::Button::Record, " Foret Racine Spore Canopee Pollen Source Chant Rosee "},
	{"Put it on the grid", "The small delays of the notes go", push::Button::None, push::Button::Quantize, " Foret Racine Spore Canopee Pollen Source Chant Rosee "},
	{"Write down what chance chose", "Notes with a probability or a condition: the last pass, as you heard it", push::Button::FixedLength, push::Button::New, " Foret Racine Spore Canopee Pollen Source Chant Rosee Epine "},
	{"All its notes off", "A note that hangs", push::Button::Shift, push::Button::Delete, " Canopee Pollen Source Lisiere "},
};
static const char* const kDirOn = " Foret Racine Spore Canopee Pollen Source Chant Epine Graine ";
static const char* const kGenList = " Brume Friche ";  // GEN on their panel opens the list of styles: STYLE is there for that
static const char* const kDirSay[core::kPlayDirs] = {"Forward", "Backward", "Forward, then backward", "In a random order"};
bool isOn(const char* list, Item* i) { return i && std::strstr(list, (" " + i->m->model->slug + " ").c_str()); }

struct Bar : widget::OpaqueWidget {
	static constexpr const char* kWords[5] = {"GEN", "MUTATE", "ANCHOR", "UNDO", "REDO"};
	static constexpr const char* kSay[5] = {"A new pattern and its sound. Right click: in a style", "The same, a little different. Again: further away", "Back to where MUTATE started from",
	                                        "One gesture back", "The gesture undone, again"};
	Btn *ask, *prev, *list, *next, *style, *act[5], *every, *more, *left, *right, *zoom;
	int64_t id = -1;
	int now = 0, all = 1;
	float nameW = 0.f, pageX = 0.f;
	bool everyHere = false, lost[6] = {};  // lost: no room for that word (5: STYLE), MORE has it
	Bar() {
		ask = button(this, 0, 5, 28, 28, "?", [] { help(!helpOpen()); });
		ask->lit = [] { return helpOpen(); };
		ask->bold = true, ask->size = 18.f, ask->tip = "What this machine does, and examples to try (H)";
		prev = button(this, 0, 5, 28, 28, "<", [] { soundBy(-1); });
		next = button(this, 0, 5, 28, 28, ">", [] { soundBy(1); });
		prev->bold = next->bold = true, prev->size = next->size = 18.f;
		prev->tip = "The sound before", next->tip = "The next sound";
		list = button(this, 0, 5, 200, 28, "", [] { soundList(!listOpen); });
		list->dynamic = [] { return (sound.name.empty() ? "Choose: " + string::lowercase(sound.what) : sound.name) + "  ▾"; };
		list->bold = true, list->size = 16.f, list->left = true;
		list->tip = "All its sounds: a click plays one, the list stays open";
		for (int k = 0; k < 5; k++) {
			act[k] = button(this, 0, 5, 60, 28, kWords[k], [this, k] { go(k); });
			act[k]->bold = k == 0;
			act[k]->tip = kSay[k];
		}
		act[0]->right = [this] { styles(); };
		style = button(this, 0, 5, 72, 28, "STYLE  ▾", [this] { styles(); });
		style->tip = "GEN in the style you choose";
		// ALL SCENES (src/core/AllScenes.hpp): the same switch as Shift + Select on the Push.
		every = button(this, 0, 5, 96, 28, "", [] { core::AllScenes::get().on = !core::AllScenes::lit(); });
		every->dynamic = [this] { return std::string(everyHere ? "ALL SCENES" : "NOT HERE"); };
		every->lit = [] { return core::AllScenes::lit(); };
		every->bold = true;
		every->tip = "Lit: a sound setting you turn changes in every filled scene of this machine (Push: Shift + Select)";
		more = button(this, 0, 5, 66, 28, "MORE  ▾", [this] { others(); });
		more->tip = "Keep what you just played, the order of the steps";
		left = button(this, 0, 5, 28, 28, "<", [this] { turn(-1); });
		right = button(this, 0, 5, 28, 28, ">", [this] { turn(1); });
		left->bold = right->bold = true, left->size = right->size = 18.f;
		left->tip = right->tip = "The controls of this tab, page by page (the wheel over them too)";
		zoom = button(this, 0, 5, 96, 28, "", [] { H().closeUp = !H().closeUp, refit(); });
		zoom->dynamic = [] { return std::string(H().closeUp ? "WHOLE PANEL" : "CLOSE UP"); };
		zoom->lit = [] { return H().closeUp; };
		zoom->tip = "CLOSE UP: only the part you play, bigger. WHOLE PANEL: with its jacks";
	}
	void go(int k) {
		static const int kAsk[3] = {core::RACKGEN_GEN, core::RACKGEN_MUTATE, core::RACKGEN_ANCHOR};
		if (!(k == 0 && isOn(kGenList, H().find(id))) && (panelButton(id, kWords[k], true) || k > 2)) return;
		if (Instrument* m = machine(id)) m->askRack(kAsk[k], random::u32());
	}
	void turn(int by) {
		for (appcore::Spots* s : spotsOf(id)) {
			int a, b;
			if (s->pages(a, b)) return s->pageBy(by);
		}
	}
	static bool hasMore(Item* i) {
		for (const Two& t : kTwo) if (isOn(t.on, i)) return true;
		return isOn(kDirOn, i);
	}
	void others() {
		Item* i = H().find(id);
		if (!i) return;
		ui::Menu* mn = createMenu();
		const int64_t to = id;
		if (lost[5]) mn->addChild(createSubmenuItem("Style", "", [this](ui::Menu* in) { stylesIn(in); }));
		for (int k : {2, 4})
			if (lost[k]) mn->addChild(createMenuItem(k == 2 ? "Anchor" : "Redo", "", [this, k] { go(k); })), mn->addChild(createMenuLabel("    " + act[k]->tip));
		if (!mn->children.empty()) mn->addChild(new ui::MenuSeparator);
		for (const Two& t : kTwo) {
			if (!isOn(t.on, i)) continue;
			mn->addChild(createMenuItem(t.say, "", [to, t] {
				using push::PushEvent;
				keys::chord(to, t.held, PushEvent::buttonPress(t.tap, true), PushEvent::buttonPress(t.tap, false));
			}));
			mn->addChild(createMenuLabel(std::string("    ") + t.how));
		}
		if (isOn(kDirOn, i)) {
			mn->addChild(new ui::MenuSeparator);
			mn->addChild(createMenuLabel("Read the steps"));
			for (int d = 0; d < core::kPlayDirs; d++)
				mn->addChild(createMenuItem(kDirSay[d], "", [to, d] { keys::chord(to, push::Button::Double, push::PushEvent::lowerButton(d, true), push::PushEvent::lowerButton(d, false)); }));
		}
	}
	void styles() {
		if (machine(id)) stylesIn(createMenu());
	}
	void stylesIn(ui::Menu* mn) {
		Instrument* m = machine(id);
		if (!m) return;
		const int64_t to = id;
		auto half = [&](int target, const char* say) {  // the other half stays; its own Undo
			if (!m->rackTargetCan(target, false)) return;
			mn->addChild(createMenuItem(say, "", [to, target] {
				if (Instrument* i = machine(to)) i->askRack(core::RACKGEN_GEN, random::u32(), -1, -1, target);
			}));
		};
		half(core::rackgen::T_NOTES, "New notes, the sound stays");
		half(core::rackgen::T_SOUND, "A new sound, the notes stay");
		mn->addChild(createMenuLabel("GEN in a style"));
		for (int g = 0; g < core::rackgen::kGenres; g++) {
			const int st = m->rackStyleFor(g);
			if (st < 0) continue;
			const std::string n = core::rackgen::genreName(g), own = st < m->rackStyleCount() ? m->rackStyleName(st) : "";
			mn->addChild(createMenuItem(n, own == n ? "" : own, [to, g] {
				if (Instrument* i = machine(to)) i->askRack(core::RACKGEN_GEN, random::u32(), g);
			}));
		}
	}
	/// For ALL SCENES: the knob of a panel the mouse holds, and where it was right before.
	void handOnKnob() {
		core::AllScenes::Mouse& m = core::AllScenes::get().mouse;
		app::ParamWidget* held = dynamic_cast<app::ParamWidget*>(APP->event->getDraggedWidget());
		if (held && held->module && held->paramId >= 0) {
			if (holds != held) {
				const bool seen = over == held->module->id && overParam == held->paramId;
				holds = held;
				m.param = held->paramId;
				m.from = seen ? overValue : held->module->params[held->paramId].getValue();
				m.press.fetch_add(1);
				m.module = held->module->id;
			}
			letGo = 0;
			return;
		}
		holds = nullptr;
		if (m.module >= 0 && ++letGo > 3) m.module = -1;  // the audio thread has seen the last move
		app::ParamWidget* h = dynamic_cast<app::ParamWidget*>(APP->event->getHoveredWidget());
		over = h && h->module && h->paramId >= 0 ? h->module->id : -1;
		if (over >= 0) overParam = h->paramId, overValue = h->module->params[h->paramId].getValue();
	}
	const void* holds = nullptr;
	int64_t over = -1;
	int overParam = -1, letGo = 0;
	float overValue = 0.f;
	void step() override {
		Item* i = H().find(current());
		id = i ? i->id : -1;
		sound.step(id, 0.1);
		const auto spots = spotsOf(id);
		Instrument* m = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
		const bool gen = m && m->rackGenHas();
		all = 1, now = 0;
		bool body = false;
		Rect r;
		for (appcore::Spots* s : spots) {
			if (all < 2 && !s->pages(now, all)) all = 1;
			body = body || s->spot("#editor", r);
		}
		bool has[5];
		for (int k = 0; k < 5; k++) {
			has[k] = k < 3 && gen;
			std::string tip;
			for (appcore::Spots* s : spots)
				if (s->button(kWords[k], false, &tip)) { has[k] = true; break; }
			if (k > 0) act[k]->tip = tip.empty() ? std::string(kSay[k]) : tip;  // not the words of the machine before
		}
		const bool sounds = sound.count > 1;
		// What there is room for, the least useful dropped first.
		nameW = i ? std::min(textW(APP->window->vg, i->name, 19.f, true), 170.f) : 0.f;
		const float w[5] = {58, 72, 72, 58, 58};
		everyHere = i && dynamic_cast<core::AllScenesMachine*>(i->m);
		const bool lit = i && core::AllScenes::lit();  // lit: it stays, a machine without it says so
		bool everyOn = everyHere || lit, dropped = false;
		bool pagesOn = all > 1, styleOn = gen, zoomOn = body, moreOn = hasMore(i);
		float soundW = sounds ? 260.f : 0.f;
		auto need = [&] {
			float x = 14 + nameW + 10 + 28 + 14 + (sounds ? soundW + 62 + 14 : 0.f) + (styleOn ? 75.f : 0.f) + (moreOn ? 69.f : 0.f) + (everyOn ? 99.f : 0.f) + (pagesOn ? 134.f : 0.f) + (zoomOn ? 108.f : 0.f);
			for (int k = 0; k < 5; k++) x += has[k] ? w[k] + 3 : 0.f;
			return x;
		};
		if (sounds && need() > box.size.x) soundW = std::max(150.f, soundW - (need() - box.size.x));
		const bool had[6] = {has[0], has[1], has[2], has[3], has[4], styleOn};
		for (bool* b : {&has[4], &has[2], &styleOn, &moreOn, &pagesOn, &has[3], &zoomOn, lit ? &dropped : &everyOn, &has[1]})
			if (need() > box.size.x) *b = false;
		for (int k = 0; k < 6; k++) lost[k] = had[k] && !(k < 5 ? has[k] : styleOn);
		if (sounds) soundW = std::max(60.f, std::min(320.f, soundW + std::max(0.f, box.size.x - need() - 20.f)));
		float x = 14 + nameW + 10;
		auto at = [&](Btn* b, bool on, float bw, float gap) {
			b->visible = on;
			if (on) b->box.pos.x = x, b->box.size.x = bw, x += bw + gap;
		};
		at(ask, i, 28, 14);
		at(prev, sounds, 28, 3), at(list, sounds, soundW, 3), at(next, sounds, 28, 14);
		for (int k = 0; k < 5; k++) {
			at(act[k], has[k], w[k], 3);
			if (k == 0) at(style, styleOn, 72, 3);
			if (k == 2) at(every, everyOn, 96, 3);
		}
		at(more, moreOn, 66, 3);
		zoom->visible = zoomOn, zoom->box.pos.x = box.size.x - 104;
		left->visible = right->visible = pagesOn;
		pageX = box.size.x - (zoomOn ? 112 : 8) - 126;
		left->box.pos.x = pageX, right->box.pos.x = pageX + 92;
		if (listOpen && !sounds) soundList(false);
		handOnKnob();
		OpaqueWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && e.getTarget() == this && e.pos.x < 14 + nameW + 6) help(!helpOpen());
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (list->visible && e.pos.x > prev->box.pos.x && e.pos.x < next->box.getRight() && e.scrollDelta.y) soundBy(e.scrollDelta.y > 0.f ? -1 : 1);
		e.consume(this);
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kPanel), 0.f);
		kit::box(a.vg, Rect(Vec(0, box.size.y - 1), Vec(box.size.x, 1)), hex(kLine), 0.f);
		Item* i = H().find(id);
		if (!i) return;
		text(a.vg, 14, box.size.y / 2, i->name, 19.f, i->color, NVG_ALIGN_LEFT, true, 170.f);
		if (left->visible) text(a.vg, pageX + 60, box.size.y / 2, string::f("%d / %d", now + 1, all), 15.f, hex(kText), NVG_ALIGN_CENTER, true);
		OpaqueWidget::draw(a);
	}
};
Bar* bar = nullptr;

/// Thirty-two sounds at a time; a click plays one and the list stays: the next one is a click away.
struct SoundList : widget::OpaqueWidget {
	static constexpr float kW = 270.f, kH = 25.f, kHead = 44.f;
	int from = 0, n = 0, hover = -1;
	int64_t id = -1;
	uint32_t seen = 0;
	double at = 0.0;
	std::string page;
	L::Item item[L::kList] = {};
	Btn *less, *more, *shut;
	SoundList() {
		less = button(this, 0, 0, 34, 28, "<", [this] { go(from - L::kList); });
		more = button(this, 0, 0, 34, 28, ">", [this] { go(from + L::kList); });
		shut = button(this, 0, 0, 60, 28, "CLOSE", [] { soundList(false); });
		less->enabled = [this] { return from > 0; };
		more->enabled = [this] { return from + L::kList < sound.count; };
	}
	void go(int to) { from = math::clamp(to, 0, std::max(0, sound.count - 1)) / L::kList * L::kList, n = 0, at = 0.0; }
	void opened() { id = sound.id, go(std::max(0, sound.current)); }
	int rows() const { return std::min(16, std::max(sound.count - from, sound.count > L::kList ? 16 : 1)); }
	Rect card() const {
		const int cols = sound.count > 16 ? 2 : 1;
		const Vec s(cols * kW + 16, kHead + rows() * kH + 10);
		const Vec p = bar->list->getAbsoluteOffset(Vec(-31, bar->list->box.size.y + 8));
		return Rect(Vec(math::clamp(p.x, 4.f, std::max(4.f, box.size.x - s.x - 4)), math::clamp(p.y, 4.f, std::max(4.f, box.size.y - s.y - 4))), s);
	}
	Rect cell(int k) const { return Rect(card().pos.plus(Vec(8 + (k / 16) * kW, kHead + (k % 16) * kH)), Vec(kW - 4, kH - 2)); }
	int cellAt(Vec p) const {
		for (int k = 0; k < n; k++)
			if (cell(k).contains(p)) return k;
		return -1;
	}
	void step() override {
		if (!listOpen) return OpaqueWidget::step();  // closed: nothing is asked of the machine
		if (sound.id != id) soundList(false);
		Instrument* m = machine(id);
		if (m && m->app.lock()) {
			if (m->app.listSerial != seen) {
				seen = m->app.listSerial;
				if (m->app.listAt == from) n = m->app.listN, page = m->app.page, std::copy(m->app.list, m->app.list + n, item);
			}
			m->app.unlock();
		}
		const double t = system::getTime();
		if (m && t > at) at = t + 0.5, m->app.listFrom = from, m->app.ask(L::W_LIST);
		const Rect c = card();
		less->box.pos = c.pos.plus(Vec(8, 8)), more->box.pos = c.pos.plus(Vec(46, 8)), shut->box.pos = c.pos.plus(Vec(c.size.x - 68, 8));
		OpaqueWidget::step();
	}
	void onHover(const HoverEvent& e) override { hover = cellAt(e.pos), OpaqueWidget::onHover(e); }
	void onLeave(const LeaveEvent& e) override { hover = -1; }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS || e.getTarget() != this) return;
		if (!card().contains(e.pos)) return soundList(false);
		const int k = cellAt(e.pos);
		Instrument* m = machine(id);
		if (k < 0 || !m || item[k].hole) return;
		m->app.goTo = from + k, m->app.ask(L::W_GO | L::W_SOUND);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (e.scrollDelta.y > 0.f && from > 0) go(from - L::kList);
		if (e.scrollDelta.y < 0.f && from + L::kList < sound.count) go(from + L::kList);
		e.consume(this);
	}
	void onHoverKey(const HoverKeyEvent& e) override {
		const bool up = e.isKeyCommand(GLFW_KEY_UP), down = e.isKeyCommand(GLFW_KEY_DOWN);
		if ((e.action != GLFW_PRESS && e.action != GLFW_REPEAT) || (!up && !down)) return OpaqueWidget::onHoverKey(e);
		soundBy(up ? -1 : 1);
		e.consume(this);
	}
	void draw(const DrawArgs& a) override {
		const Rect c = card();
		kit::box(a.vg, box.zeroPos(), hex(kGround, 0.35f), 0.f);
		kit::box(a.vg, c, hex(kPanel), 8.f);
		frame(a.vg, c, hex(kLine), 8.f);
		text(a.vg, c.pos.x + 90, c.pos.y + 22, string::f("%s%s%d-%d of %d", page.c_str(), page.empty() ? "" : "   ", from + 1, std::min(from + L::kList, sound.count), sound.count), 14.f, hex(kDim), NVG_ALIGN_LEFT, false, c.size.x - 166);
		for (int k = 0; k < n; k++) {
			const Rect r = cell(k);
			const bool on = from + k == sound.current;
			if (on || (k == hover && !item[k].hole)) kit::box(a.vg, r, hex(on ? kAccent : kHover), 4.f);
			const NVGcolor t = on ? hex(kGround) : hex(item[k].hole ? kFaint : kText);
			text(a.vg, r.pos.x + 8, r.getCenter().y, item[k].id, 13.f, on ? t : hex(kDim));
			text(a.vg, r.pos.x + 58, r.getCenter().y, item[k].name, 15.f, t, NVG_ALIGN_LEFT, on, r.size.x - 64);
		}
		OpaqueWidget::draw(a);
	}
};
SoundList* listW = nullptr;
}  // namespace

bool panelButton(int64_t id, const char* word, bool press, std::string* tip) {
	for (appcore::Spots* s : spotsOf(id))
		if (s->button(word, press, tip)) return true;
	return false;
}
widget::Widget* createBar() { return bar = new Bar; }
widget::Widget* createSoundList() { return listW = new SoundList; }
bool soundListOpen() { return listOpen; }
void soundList(bool on) {
	if (on == listOpen || !listW) return;
	listOpen = on;
	if (on) listW->opened();
}

}  // namespace shell
