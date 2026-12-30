// The line above the panel shown: ALL SCENES on a machine that has it, LATCH while it is on. What the machine does and that no
// panel shows (its sounds in a list, GEN in a style, what was just played) is in the menu of its name, to the left.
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
	bool latch = false;
	std::string what, name;
	double at = 0.0;
	void step(int64_t now, double every) {
		if (now != id) id = now, count = 0, current = -1, latch = false, name.clear(), at = 0.0;
		Instrument* m = machine(id);
		if (!m) return;
		if (m->app.lock()) {
			if (m->app.soundSerial != seen) seen = m->app.soundSerial, count = m->app.count, current = m->app.current, latch = m->app.latch, what = m->app.what, name = m->app.name;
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
};
static const char* const kDirOn = " Foret Racine Spore Canopee Pollen Source Chant Epine Graine ";
static const char* const kDirSay[core::kPlayDirs] = {"Forward", "Backward", "Forward, then backward", "In a random order"};
bool isOn(const char* list, Item* i) { return i && std::strstr(list, (" " + i->m->model->slug + " ").c_str()); }

/// The names of the styles are those of the Push, eight letters: whole here.
static std::string styleName(int g) {
	static const std::map<std::string, const char*> whole = {{"DOWNTMPO", "DOWNTEMPO"}, {"HRDTECHN", "HARD TECHNO"}, {"DUBTECH", "DUB TECHNO"}, {"TRIPHOP", "TRIP HOP"},
	                                                         {"HIPHOP", "HIP HOP"}, {"DNB", "DRUM AND BASS"}, {"PROG", "PROGRESSIVE"}, {"CLASSIC", "CLASSICAL"}};
	const auto w = whole.find(core::rackgen::genreName(g));
	return w == whole.end() ? core::rackgen::genreName(g) : w->second;
}
void stylesIn(ui::Menu* mn, int64_t to) {
	Instrument* m = machine(to);
	if (!m) return;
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
		const bool said = own.empty() || own.substr(0, 3) == n.substr(0, 3) || own.substr(0, 3) == styleName(g).substr(0, 3);  // else the machine's nearest one
		mn->addChild(createMenuItem(styleName(g), said ? "" : "as " + own, [to, g] {
			if (Instrument* i = machine(to)) i->askRack(core::RACKGEN_GEN, random::u32(), g);
		}));
	}
}
void othersIn(ui::Menu* mn, int64_t to) {
	Item* i = H().find(to);
	for (const Two& t : kTwo) {
		if (!isOn(t.on, i)) continue;
		mn->addChild(createMenuItem(t.say, "", [to, t] {
			using push::PushEvent;
			keys::chord(to, t.held, PushEvent::buttonPress(t.tap, true), PushEvent::buttonPress(t.tap, false));
		}));
		mn->addChild(createMenuLabel(std::string("    ") + t.how));
	}
	if (!isOn(kDirOn, i)) return;
	mn->addChild(new ui::MenuSeparator);
	mn->addChild(createMenuLabel("Read the steps"));
	for (int d = 0; d < core::kPlayDirs; d++)
		mn->addChild(createMenuItem(kDirSay[d], "", [to, d] { keys::chord(to, push::Button::Double, push::PushEvent::lowerButton(d, true), push::PushEvent::lowerButton(d, false)); }));
}

struct Bar : widget::OpaqueWidget {
	Btn *every, *latch, *seq;
	bool everyHere = false;
	Bar() {
		// ALL SCENES (src/core/AllScenes.hpp): the same switch as Shift + Select on the Push.
		every = button(this, 8, 3, 132, 24, "", [] { core::AllScenes::get().on = !core::AllScenes::lit(); });
		every->dynamic = [this] { return std::string(!everyHere ? "ALL SCENES: NOT HERE" : core::AllScenes::lit() ? "ALL SCENES: ON" : "ALL SCENES: OFF"); };
		every->lit = [] { return core::AllScenes::lit(); };
		every->tip = "ON: a sound setting you turn changes in all the scenes of this machine, never their notes (Push: Shift + Select)";
		latch = button(this, 148, 3, 176, 24, "", [] { if (Instrument* m = machine(sound.id)) m->app.ask(L::W_LATCH | L::W_SOUND); });
		latch->dynamic = [] { return std::string(latchWord()) + " ON: click = off"; };
		latch->lit = [] { return true; };
		latch->tint = hex(kRed);
		latch->tip = "What you play stays after you let go. A click turns it off and lets the notes go";
		latch->visible = false;
		seq = button(this, 148, 3, 262, 24, "", [] { seqOn(sound.id); });
		seq->dynamic = [] { return std::string(seqOffSays(sound.id)); };
		seq->lit = [] { return true; };
		seq->tint = hex(kRed);
		seq->tip = "The clock runs, but the sequencer of this machine is off: its steps are silent, only what you play is heard";
		seq->visible = false;
	}
	/// The word the machine has for it.
	static const char* latchWord() {
		Item* i = H().find(sound.id);
		const std::string s = i ? i->m->model->slug : "";
		return s == "Orage" || s == "Lisiere" ? "HOLD" : s == "Rosee" ? "FREEZE" : "LATCH";
	}
	/// Lit, it stays: a machine without it says so.
	bool wanted() const {
		const Item* i = H().find(sound.id);
		const bool localLatch = i && (i->m->model->slug == "Keys" || i->m->model->slug == "Grain");
		return everyHere || (sound.latch && !localLatch) || seqOff(sound.id) || (H().find(current()) && core::AllScenes::lit()); }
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
		sound.step(i ? i->id : -1, 0.1);
		every->visible = everyHere || core::AllScenes::lit();
		latch->visible = sound.latch;
		seq->visible = seqOff(sound.id);
		float x = 8.f;
		for (Btn* b : {every, latch, seq}) if (b->visible) b->box.pos.x = x, x = b->box.getRight() + 8.f;
		everyHere = i && dynamic_cast<core::AllScenesMachine*>(i->m);
		static double all = 0.0;
		if (const double t = system::getTime(); t > all) {  // whose sounds are a list: the menu of its name says so
			all = t + 2.0;
			for (Item& k : H().items)
				if (Instrument* m = k.id != sound.id ? machine(k.id) : nullptr; m && !m->app.count) m->app.ask(L::W_SOUND);
		}
		handOnKnob();
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kPanel), 0.f);
		kit::box(a.vg, Rect(Vec(0, box.size.y - 1), Vec(box.size.x, 1)), hex(kLine), 0.f);
		OpaqueWidget::draw(a);
	}
};
Bar* bar = nullptr;

/// Over the scene buttons of the panel shown: the one that waits beats with the clock and says how many beats are left, one
/// that holds something has a line under its name, an empty one is hollow. A button held says what letting go will do.
struct SceneLights : widget::Widget {
	static constexpr int kCells = 8;
	appcore::Spots* row = nullptr;  // the row of buttons: only compared or asked right after look()
	Rect cell[kCells];              // in this widget
	int64_t id = -1;
	Vec from;
	float zoom = 0.f;
	int page = -1;
	double lookAt = 0.0, held = 0.0, gone = 0.0;
	int hold = -1, kept = -1, source = -1;
	uint32_t had = 0;
	bool look(Item* i) {
		row = nullptr;
		for (appcore::Spots* s : spotsOf(i->id)) {
			int k = 0;
			while (k < kCells && s->spot(session::sceneTag(session::buttonPattern(k)), cell[k])) k++;
			if (k < kCells) continue;
			for (Rect& r : cell) r.pos = r.pos.minus(getAbsoluteOffset(Vec()));
			return row = s, true;
		}
		return false;
	}
	void step() override {
		Item* i = H().find(current());
		Instrument* m = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
		if (!m || m->patterns.count.load() < kCells) return void((row = nullptr, id = -1, hold = kept = -1));
		const Vec p = i->mw->getAbsoluteOffset(Vec()).minus(getAbsoluteOffset(Vec()));
		const float z = i->mw->getAbsoluteZoom();
		const double t = system::getTime();
		if (id != i->id || !(p.x == from.x && p.y == from.y) || z != zoom || page != session::buttonPattern(0) || t > lookAt) {
			if (id != i->id) hold = kept = -1;
			id = i->id, from = p, zoom = z, page = session::buttonPattern(0), lookAt = t + 0.4;
			look(i);
		}
		// held: half a second, and what plays goes into it (core/SceneHold.hpp)
		widget::Widget* d = APP->event->getDraggedWidget();
		const bool mine = row && d && APP->event->dragButton == GLFW_MOUSE_BUTTON_LEFT && dynamic_cast<appcore::Spots*>(d) == row;
		if (mine && hold < 0) {
			const Vec at = APP->scene->mousePos.minus(getAbsoluteOffset(Vec()));
			for (int k = 0; k < kCells; k++) if (cell[k].contains(at)) hold = session::buttonPattern(k), held = t, had = m->patterns.used.load(), source = m->patterns.current.load();
		}
		else if (!mine && hold >= 0) kept = t - held >= core::kSceneStoreSeconds && !((had >> hold) & 1u) && hold != source ? hold : -1, gone = t, hold = -1;
		if (kept >= 0 && ((m->patterns.used.load() >> kept) & 1u))
			H().notice(string::f("%s: scene %s is now a copy of %s, its button was held. A short click only goes there. Undo takes it back", i->name.c_str(), session::sceneTag(kept), source >= 0 ? session::sceneTag(source) : "what plays")), kept = -1;
		if (t - gone > 0.7) kept = -1;
		Widget::step();
	}
	void draw(const DrawArgs& a) override {
		Instrument* m = row ? machine(id) : nullptr;
		if (!m) return;
		NVGcontext* vg = a.vg;
		const core::PatternLink& p = m->patterns;
		const int now = p.current.load(), next = p.queued.load();
		const uint32_t used = p.used.load();
		nvgSave(vg);
		nvgIntersectScissor(vg, 0, 0, box.size.x, box.size.y);
		for (int k = 0; k < kCells; k++) {
			const int n = session::buttonPattern(k);
			const Rect r(cell[k].pos.plus(Vec(0.5f, 0.5f)), cell[k].size.minus(Vec(1, 1)));
			if (n == next && n != now) {
				const auto& clock = core::Registry::get().transport;
				const int64_t tick = clock.tick.load(), at = m->app.landsAt.load();
				const int beats = std::max(1, int((at - tick + 23) / 24));
				const float s = math::clamp(r.size.y * 0.62f, 10.f, 15.f);
				std::string w = string::f("%s  %d", session::sceneTag(n), beats);
				if (textW(vg, w, s, true) > r.size.x - 4.f) w = string::f("%d", beats);
				kit::box(vg, r, hex(kGround), 4.f), kit::box(vg, r, hex(kAccent, 1.f - 0.65f * float(tick % 24) / 24.f), 4.f);
				text(vg, r.getCenter().x, r.getCenter().y + 0.5f, at < 0 ? std::string(session::sceneTag(n)) : w, s, hex(kGround), NVG_ALIGN_CENTER, true);
			}
			else if (n == now) continue;
			else if (!((used >> n) & 1u)) kit::box(vg, r, hex(kGround, 0.6f), 4.f);
			else kit::box(vg, Rect(Vec(r.pos.x + 4.f, r.pos.y + r.size.y - 3.5f), Vec(r.size.x - 8.f, 2.f)), hex(kText, 0.75f), 1.f);
		}
		if (hold >= 0 && system::getTime() - held >= core::kSceneStoreSeconds)
			for (int k = 0; k < kCells; k++) {
				if (session::buttonPattern(k) != hold) continue;
				const std::string tag = session::sceneTag(hold);
				const std::string s = hold == source ? "Let go: its sound is kept in " + tag : (had >> hold) & 1u ? tag + " holds something: let go, nothing changes" : source >= 0 ? "Let go: " + std::string(session::sceneTag(source)) + " is copied into " + tag : "Let go: what plays is kept in " + tag;
				const float w = textW(vg, s, 14.f, true) + 20.f;
				const Rect q(Vec(math::clamp(cell[k].getCenter().x - w / 2, 2.f, std::max(2.f, box.size.x - w - 2.f)), cell[k].pos.y + cell[k].size.y + 4.f), Vec(w, 26));
				kit::box(vg, q, hex(kGround, 0.95f), 5.f), frame(vg, q, hex(kAccent), 5.f, 1.2f);
				text(vg, q.getCenter().x, q.getCenter().y + 0.5f, s, 14.f, hex(kText), NVG_ALIGN_CENTER, true);
			}
		nvgRestore(vg);
	}
};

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
		const Vec p = bar->box.pos.plus(Vec(8, 8));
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
		const int notch = core::wheelNotch(e.scrollDelta.y);
		if (notch > 0 && from > 0) go(from - L::kList);
		if (notch < 0 && from + L::kList < sound.count) go(from + L::kList);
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
bool nextPage() {
	int a, b;
	for (appcore::Spots* s : spotsOf(current()))
		if (s->pages(a, b)) return s->pageBy(1), true;
	return false;
}
widget::Widget* createSceneLights() { return new SceneLights; }
int seqOff(int64_t id) {
	Instrument* m = machine(id);
	if (!m || !core::Registry::get().transport.running.load() || !m->app.seqOff.load() || arrangementRests(id)) return 0;
	return m->patterns.queued.load() >= 0 ? 2 : 1;
}
void seqOn(int64_t id) {
	if (Instrument* m = seqOff(id) == 1 ? machine(id) : nullptr) m->app.ask(L::W_SEQON);
}
const char* seqOffSays(int64_t id) { return seqOff(id) == 2 ? "The steps play on the next bar" : "SEQ OFF: click to play the steps"; }
bool barWanted() { return bar && bar->wanted(); }
void panic(int64_t id) {
	keys::letGo();
	if (Instrument* m = id >= 0 ? machine(id) : nullptr) return m->app.ask(L::W_HUSH);
	core::Transport& t = core::Registry::get().transport;
	if (H().core && t.owned.load()) return void(t.hushAsk.fetch_add(1));  // Core first silent, then all of them
	for (Item& i : H().items)
		if (Instrument* m = machine(i.id)) m->app.ask(L::W_HUSH);
}
/// What the machine does and that its panel does not show, for the menu of its name.
void machineMore(ui::Menu* m, int64_t id) {
	Item* i = H().find(id);
	Instrument* k = machine(id);
	if (!k) return;
	bool any = false;
	if (k->app.count > 1) m->addChild(createMenuItem("Its sounds, in a list…", "", [=] { select(id), soundList(true); })), any = true;
	if (k->rackGenHas()) m->addChild(createSubmenuItem("GEN in a style", "", [=](ui::Menu* s) { stylesIn(s, id); })), any = true;
	bool other = isOn(kDirOn, i);
	for (const Two& t : kTwo) other = other || isOn(t.on, i);
	if (other) m->addChild(createSubmenuItem("What was just played, the order of the steps", "", [=](ui::Menu* s) { othersIn(s, id); })), any = true;
	if (any) m->addChild(new ui::MenuSeparator);
}
/// A right click on the GEN of a panel: the same, in a style.
static void genStyles(int64_t id) {
	Instrument* k = machine(id);
	if (k && k->rackGenHas()) stylesIn(createMenu(), id);
}
static const bool genStylesOn = (appcore::genMenu() = genStyles, true);
widget::Widget* createSoundList() { return listW = new SoundList; }
bool soundListOpen() { return listOpen; }
void soundList(bool on) {
	if (on == listOpen || !listW) return;
	listOpen = on;
	if (on) sound.step(current(), 0.1), listW->opened();
}

}  // namespace shell
