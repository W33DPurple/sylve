// The page of the arrangement: what was played on a line of bars, a track a
// machine. Two tabs: what is being played (the take, kept by itself) and the
// piece (edited, saved). The data and the playback: app/engine/Arrangement.*.
#include "Shell.hpp"
#include "Kit.hpp"
#include "../engine/Arrangement.hpp"
#include "../host/Host.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/Session.hpp"
#include "../../src/core/SongLink.hpp"

using namespace rack;
using namespace kit;
using host::Item;
using arr::Lane;
using arr::Song;

namespace shell {
static host::Host& H() { return host::get(); }
static core::Transport& T() { return core::Registry::get().transport; }
using Arr = appeng::Arrangement;
static Arr& A() { return Arr::get(); }
static bool arrOpen = false;

struct Track {
	enum What { SCENES, TEMPO, MACRO, MACHINE } what = SCENES;
	int64_t id = -1;
	std::string name;
	NVGcolor color;
	float h = 40.f;
	Instrument* inst = nullptr;
	bool has(const Lane& l) const {
		return what == SCENES ? l.kind == arr::SCENE : what == TEMPO ? l.kind == arr::TEMPO : what == MACRO ? l.is(arr::MACRO, id) : l.kind >= arr::PATTERN && l.id == id;
	}
	arr::Kind main() const { return what == SCENES ? arr::SCENE : what == TEMPO ? arr::TEMPO : what == MACRO ? arr::MACRO : arr::PATTERN; }
	bool blocks() const { return what == SCENES || what == MACHINE; }
	bool same(const Track& b) const { return what == b.what && id == b.id; }
};

struct ArrangePage : widget::OpaqueWidget {
	struct Zone { Rect r; Fn click; };
	std::vector<Zone> zones;
	std::vector<Track> tracks;
	NVGcontext* vg = nullptr;
	Vec mouse{-1, -1};

	Arr::Source tab = Arr::TAKE;
	double left = 0.0, ppb = 40.0;  // the tick at the left, pixels a bar
	float down = 0.f, downMax = 0.f;
	bool follow = true;
	int32_t place = 0;
	uint32_t takeSerial = 0;
	int32_t takeGone = 0;
	arr::Clip clip;
	int32_t clipBar = 0;  // the time signature it was copied from

	bool selOn = false;
	int32_t selA = 0, selB = 0;
	std::vector<Track> sel;

	enum Drag { NONE, RULER, RECT, MOVE, STRETCH, OVERVIEW } drag = NONE;
	bool moved = false;
	Vec at, pressed;
	double grabT = 0.0;  // what was under the mouse when it was pressed
	int32_t dragT = 0, dragTo = 0;
	int dragTrack = -1;
	int32_t blockA = 0, blockB = 0;
	float blockV = 0.f;

	static constexpr float kNames = 128.f, kRuler = 82.f, kRows = 104.f, kUnder = 20.f;

	Song& song() { return tab == Arr::TAKE ? A().take.s : A().song; }
	bool edits() const { return tab == Arr::SONG; }
	Rect lane() const { return Rect(Vec(16.f + kNames, kRows), Vec(box.size.x - 32.f - kNames, std::max(20.f, box.size.y - kRows - kUnder - 10.f))); }
	double bar() { return std::max(1, song().bar); }
	float xOf(double t) { return lane().pos.x + float((t - left) * ppb / bar()); }
	double tOf(float x) { return left + (x - lane().pos.x) * bar() / ppb; }
	int32_t snap(double t, bool near) {
		const double u = (APP->window->getMods() & GLFW_MOD_SHIFT) ? arr::kBeat : bar();
		return int32_t(std::max(0.0, (near ? std::round(t / u) : std::floor(t / u)) * u));
	}
	static bool mod(int m) { return APP->window->getMods() & m; }

	// --- what there is
	void look() {
		tracks.clear();
		const Song& s = song();
		tracks.push_back({Track::SCENES, -1, "SCENES", hex(kText), 30.f, nullptr});
		for (Item& i : H().items) {
			auto* inst = dynamic_cast<Instrument*>(i.m);
			if (i.core ? !s.find(arr::LEVEL, i.id) : !inst || (inst->patterns.count.load() <= 0 && i.ch.level < 0)) continue;
			tracks.push_back({Track::MACHINE, i.id, i.core ? "MASTER" : i.name, i.color, i.core ? 28.f : 42.f, i.core ? nullptr : inst});
		}
		for (const Lane& l : s.lanes) {  // played by a machine that is no longer there
			if (l.kind != arr::PATTERN || H().find(l.id)) continue;  // (SESSION is there, with nothing to show)
			bool there = false;
			for (const Track& t : tracks) there |= t.what == Track::MACHINE && t.id == l.id;
			if (!there) tracks.push_back({Track::MACHINE, l.id, l.name + " (missing)", hex(kFaint), 42.f, nullptr});
		}
		tracks.push_back({Track::TEMPO, -1, "TEMPO", hex(kDim), 28.f, nullptr});
		for (int k = 0; k < appcore::kMacros; k++) {
			const Lane* l = s.find(arr::MACRO, k);
			bool used = false;
			if (l) for (const arr::Ev& e : l->ev) used |= e.v > 0.001f;
			if (used) tracks.push_back({Track::MACRO, k, H().core ? appcore::macro(H().core->m, k).name : string::f("MACRO %d", k + 1), nvgHSL(0.05f + 0.012f * k, 0.80f, 0.60f), 28.f, nullptr});
		}
	}
	static std::string valueName(const Track& t, float v) {
		if (v == arr::kStop) return "stop";
		if (v < 0.f) return "";
		if (t.what == Track::SCENES) {
			char b[16];
			session::sharedMap().label(int(v), b, sizeof(b));
			const std::string tag = session::sceneTag(int(v));
			return tag == b ? tag : tag + "  " + b;
		}
		return t.inst && t.inst->patterns.count.load() > session::kRows ? session::sceneTag(int(v)) : string::f("%d", int(v) + 1);
	}
	int trackAt(float y) const {
		const Rect r = lane();
		float q = r.pos.y - down;
		if (y < r.pos.y || y >= r.pos.y + r.size.y) return -1;
		for (size_t k = 0; k < tracks.size(); k++, q += 4.f) {
			if (y >= q && y < q + tracks[k].h) return int(k);
			q += tracks[k].h;
		}
		return -1;
	}
	/// The block of track `k` at `t`. False: nothing there.
	bool blockAt(int k, int32_t t, int32_t& a, int32_t& b, float& v) {
		if (k < 0 || !tracks[k].blocks()) return false;
		const Lane* l = song().find(tracks[k].main(), tracks[k].id);
		if (!l || t < 0 || t >= song().len) return false;
		auto it = std::upper_bound(l->ev.begin(), l->ev.end(), t, [](int32_t x, const arr::Ev& e) { return x < e.t; });
		if (it == l->ev.begin() || std::prev(it)->v == arr::kNone) return false;
		a = std::prev(it)->t, v = std::prev(it)->v, b = it == l->ev.end() ? song().len : std::min(song().len, it->t);
		return b > a;
	}
	bool selected(const Track& t) const {
		for (const Track& q : sel) if (q.same(t)) return true;
		return false;
	}
	arr::Pick picked() const {
		return [s = sel](const Lane& l) { for (const Track& t : s) if (t.has(l)) return true; return false; };
	}
	void select(int32_t a, int32_t b, std::vector<Track> t) { selOn = b > a && !t.empty(), selA = a, selB = b, sel = std::move(t); }
	/// A scene takes the machines with it (Alt: the scene alone).
	std::vector<Track> withScene(int k) {
		std::vector<Track> v{tracks[k]};
		if (tracks[k].what == Track::SCENES && !mod(GLFW_MOD_ALT))
			for (const Track& t : tracks) if (t.what == Track::MACHINE) v.push_back(t);
		return v;
	}

	// --- what is asked
	void say(const std::string& s, bool bad = false) { H().notice(s, bad); }
	void go(int32_t t) {
		const std::string no = A().play(tab, t);
		if (!no.empty()) say(no, true);
		else follow = true;
	}
	void put(int32_t t) {
		place = std::max(0, std::min(t, std::max(0, song().floorBar(song().len - 1))));
		if (A().playing() && A().source() == tab) go(place);
	}
	void edit(const std::function<void(Song&)>& f) {
		if (!edits()) return say("First put this passage in the song, you edit it there", true);
		A().keep(), f(A().song), A().changed();
	}
	void toPiece() {
		const Song& t = A().take.s;
		int32_t a = 0, b = t.ceilBar(t.len);
		if (tab == Arr::TAKE && selOn) a = selA, b = std::min(selB, b);
		if (t.empty() || b <= a) return say("Nothing kept yet: press play and perform", true);
		if (!A().song.empty() && A().song.bar != t.bar) return say("This passage does not have the song's time signature", true);
		const arr::Clip c = t.copy(a, b, [](const Lane&) { return true; });
		A().keep();
		Song& s = A().song;
		if (s.empty()) s = Song(), s.bar = t.bar;
		const int32_t from = s.ceilBar(s.len);
		s.append(c), A().changed();
		tab = Arr::SONG, place = from, selOn = false, follow = false;
		show(0, s.len);
		say(string::f("%d bars added to the song, at bar %d", (b - a) / s.bar, from / s.bar + 1));
	}
	bool need() {
		if (!selOn) say("First choose a block, or drag a zone", true);
		return selOn;
	}
	void copy() { if (need()) clip = song().copy(selA, selB, picked()), clipBar = song().bar, say(string::f("Copied: %d bar(s)", int(std::ceil((selB - selA) / bar())))); }
	void erase() { if (need()) edit([&](Song& s) { s.erase(selA, selB, picked()); }); }
	void cut() { if (need() && edits()) copy(); erase(); }
	void paste(int32_t t) {
		if (!clip) return say("Nothing is copied", true);
		if (edits() && !A().song.empty() && A().song.bar != clipBar) return say("What you copied does not have the song's time signature", true);
		edit([&](Song& s) {
			if (s.empty()) s.bar = clipBar;
			s.paste(t, clip);
		});
		selOn = false, place = t;
	}
	void twice() {
		if (!need()) return;
		const int32_t n = selB - selA;
		edit([&](Song& s) { s.move(selA, selB, selB, picked(), true); });
		if (edits()) selA += n, selB += n;
	}
	void takeOut() {
		if (!need()) return;
		edit([&](Song& s) { s.removeTime(selA, selB); });
		if (edits()) place = std::min(place, selA), selOn = false;
	}
	void loopOn(int32_t a, int32_t b) {
		Song& s = song();
		s.loopA = s.floorBar(a), s.loopB = std::min(s.ceilBar(s.len), s.ceilBar(b)), s.loop = s.loopB > s.loopA;
		A().loopChanged(tab);
	}
	void paint(arr::Kind k, float v) {
		edit([&](Song& s) { for (const Track& t : sel) if (t.main() == (k >= arr::PATTERN ? arr::PATTERN : k)) s.paint(k, t.id, t.what == Track::MACHINE ? t.name : "", selA, selB, v); });
	}
	void menu(int k, int32_t t) {
		ui::Menu* m = createMenu();
		if (selOn) m->addChild(createMenuLabel(string::f("Bars %d to %d", int(selA / bar()) + 1, int(std::ceil(selB / bar()))) + (sel.size() == 1 ? "  " + sel[0].name : "")));
		m->addChild(createMenuItem("Copy", "Ctrl+C", [this] { copy(); }, !selOn));
		if (!edits()) {
			m->addChild(createMenuItem("Put into the song", "", [this] { toPiece(); }));
			m->addChild(createMenuItem("Loop over it", "", [this] { loopOn(selA, selB); }, !selOn));
			return;
		}
		m->addChild(createMenuItem("Cut", "Ctrl+X", [this] { cut(); }, !selOn));
		m->addChild(createMenuItem("Paste here", "", [this, t] { paste(t); }, !clip));
		m->addChild(createMenuItem("Repeat after itself", "Ctrl+D", [this] { twice(); }, !selOn));
		m->addChild(createMenuItem("Remove", "Del", [this] { erase(); }, !selOn));
		m->addChild(new ui::MenuSeparator);
		m->addChild(createMenuItem("Remove these bars from every track", "", [this] { takeOut(); }, !selOn));
		m->addChild(createMenuItem("Insert as many empty bars before", "", [this] { edit([&](Song& s) { s.insertTime(selA, selB - selA); }); }, !selOn));
		m->addChild(createMenuItem("Loop over it", "", [this] { loopOn(selA, selB); }, !selOn));
		if (!selOn || k < 0) return;
		const Track q = tracks[k];
		m->addChild(new ui::MenuSeparator);
		if (q.what == Track::SCENES)
			m->addChild(createSubmenuItem("Scene", "", [this, q](ui::Menu* s) {
				for (int n = 0; n < session::kScenes; n++) s->addChild(createMenuItem(valueName(q, float(n)), "", [this, n] {
					edit([&](Song& g) {  // the machines follow the scene there
						g.paint(arr::SCENE, -1, "", selA, selB, float(n));
						if (sel.size() > 1) g.erase(selA, selB, [](const Lane& l) { return l.kind == arr::PATTERN; });
					});
				}));
			}));
		else if (q.what == Track::MACHINE) {
			if (q.inst && q.inst->patterns.count.load() > 0) {
				m->addChild(createSubmenuItem("Pattern", "", [this, q](ui::Menu* s) {
					const uint32_t used = q.inst->patterns.used.load();
					for (int n = 0; n < q.inst->patterns.count.load(); n++) s->addChild(createMenuItem(valueName(q, float(n)), (used >> n) & 1u ? "" : "empty", [this, n] { paint(arr::PATTERN, float(n)); }));
					s->addChild(new ui::MenuSeparator);
					s->addChild(createMenuItem("Stop", "", [this] { paint(arr::PATTERN, arr::kStop); }));
					s->addChild(createMenuItem("The scene's own", "", [this] { paint(arr::PATTERN, arr::kNone); }));
				}));
			}
			Item* i = H().find(q.id);
			if (!i || i->ch.mute >= 0) {  // MASTER and a machine without a channel have no mute
				m->addChild(createMenuItem("Muted here", "", [this] { paint(arr::MUTE, 1.f); }));
				m->addChild(createMenuItem("Not muted here", "", [this] { paint(arr::MUTE, 0.f); }));
			}
			if (i)
				if (const int level = i->core ? appcore::coreParams().master : i->ch.level; H().core && level >= 0) {
					const float v = H().core->m->params[level].getValue();
					m->addChild(createMenuItem("The mixer's level now", string::f("%.0f %%", v * 100.f), [this, v] { paint(arr::LEVEL, v); }));
				}
		}
		else if (q.what == Track::TEMPO) {
			const float v = T().bpm.load();
			m->addChild(createMenuItem("The tempo now", string::f("%.1f", v), [this, v] { paint(arr::TEMPO, v); }));
		}
		else if (H().core) {
			const float v = appcore::macro(H().core->m, int(q.id)).value;
			m->addChild(createMenuItem("The value now", string::f("%.0f %%", v * 100.f), [this, v] { paint(arr::MACRO, v); }));
		}
	}

	// --- the mouse
	bool over(Rect r) const { return r.contains(mouse) && drag == NONE; }
	void onHover(const HoverEvent& e) override { mouse = e.pos, OpaqueWidget::onHover(e); }
	void onLeave(const LeaveEvent&) override { mouse = Vec(-1, -1); }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.getTarget() != this || e.action != GLFW_PRESS) return;
		APP->event->setSelectedWidget(nullptr);
		const bool leftB = e.button == GLFW_MOUSE_BUTTON_LEFT, rightB = e.button == GLFW_MOUSE_BUTTON_RIGHT;
		at = pressed = e.pos, moved = false, drag = NONE;
		if (leftB)
			for (const Zone& z : zones)
				if (z.r.contains(e.pos)) return Fn(z.click)();
		const Rect r = lane();
		const int k = trackAt(e.pos.y);
		if (e.pos.x < r.pos.x) {  // a name: the whole track
			if (k >= 0 && (leftB || rightB)) select(0, song().ceilBar(song().len), {tracks[k]});
			if (rightB && k >= 0) menu(k, place);
			return;
		}
		if (e.pos.x > r.pos.x + r.size.x) return;
		const double t = tOf(e.pos.x);
		dragT = dragTo = snap(t, false), dragTrack = k, grabT = t;
		if (e.pos.y >= kRuler && e.pos.y < r.pos.y) {
			if (leftB) drag = RULER;
			else if (rightB) song().loop = false, A().loopChanged(tab);
			return;
		}
		if (e.pos.y >= r.pos.y + r.size.y) {
			if (leftB) drag = OVERVIEW, follow = false, slide(e.pos.x);
			return;
		}
		const bool in = selOn && t >= selA && t < selB && k >= 0 && selected(tracks[k]);
		const bool block = blockAt(k, int32_t(std::max(0.0, t)), blockA, blockB, blockV);
		if (rightB) {
			if (!in && k >= 0) block ? select(blockA, blockB, withScene(k)) : select(dragT, dragT + int32_t(bar()), {tracks[k]});
			return menu(k, snap(t, false));
		}
		if (!leftB) return;
		if (block && edits() && xOf(blockB) - e.pos.x < 7.f && xOf(blockB) - xOf(blockA) > 20.f) drag = STRETCH, dragTo = blockB;
		else if (in || block) {
			if (!in) select(blockA, blockB, withScene(k));
			drag = edits() ? MOVE : RECT;
			dragTo = selA;
			if (!A().playing()) place = song().floorBar(selA);
		}
		else drag = RECT, selOn = false;
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		const Rect r = lane();
		if (pressed.x >= r.pos.x && pressed.y >= kRuler && pressed.y < r.pos.y + r.size.y) put(song().floorBar(int32_t(std::max(0.0, tOf(pressed.x)))));
		OpaqueWidget::onDoubleClick(e);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (drag == NONE || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		at = at.plus(e.mouseDelta);
		if (!moved && at.minus(pressed).norm() < 4.f) return;
		moved = true;
		const Rect r = lane();
		if (drag == OVERVIEW) return slide(at.x);
		if (at.x > r.pos.x + r.size.x - 12.f) left += bar() * 8.0 / ppb;  // at an edge: it scrolls
		else if (at.x < r.pos.x + 12.f) left = std::max(0.0, left - bar() * 8.0 / ppb);
		const double t = tOf(at.x);
		if (drag == RULER || drag == RECT) {
			const int32_t a = std::min(dragT, snap(t, false)), b = std::max(dragT, snap(t, false)) + (mod(GLFW_MOD_SHIFT) ? arr::kBeat : int32_t(bar()));
			if (drag == RULER) selA = a, selB = b, selOn = false;
			else {
				int j = trackAt(math::clamp(at.y, r.pos.y, r.pos.y + r.size.y - 1.f));
				if (j < 0) j = dragTrack;
				const int i = dragTrack < 0 ? j : dragTrack;
				if (i >= 0 && i < int(tracks.size()) && j >= 0) select(a, b, std::vector<Track>(tracks.begin() + std::min(i, j), tracks.begin() + std::max(i, j) + 1));
			}
		}
		else if (drag == MOVE) dragTo = std::max(0, snap(selA + t - grabT, true));
		else if (drag == STRETCH) dragTo = std::max(blockA + (mod(GLFW_MOD_SHIFT) ? arr::kBeat : int32_t(bar())), snap(t, true));
	}
	void onDragEnd(const DragEndEvent& e) override {
		const Drag d = drag;
		drag = NONE;
		if (d == NONE || d == OVERVIEW) return;
		if (!moved) {
			if (d == RULER || (d == RECT && !selOn)) put(song().floorBar(dragT));
			return;
		}
		if (d == RULER) loopOn(selA, selB);
		else if (d == MOVE && (dragTo != selA || mod(GLFW_MOD_CONTROL))) {
			const int32_t to = dragTo, n = selB - selA;
			const bool keep = mod(GLFW_MOD_CONTROL);
			edit([&](Song& s) { s.move(selA, selB, to, picked(), keep); });
			selA = to, selB = to + n;
		}
		else if (d == STRETCH && dragTo != blockB && dragTrack >= 0 && dragTrack < int(tracks.size())) {
			const Track q = tracks[dragTrack];
			edit([&](Song& s) {
				if (dragTo < blockB) return s.paint(q.main(), q.id, q.name, dragTo, blockB, arr::kNone);
				s.paint(q.main(), q.id, q.what == Track::MACHINE ? q.name : "", blockB, dragTo, blockV);
				if (q.what == Track::SCENES) s.erase(blockB, dragTo, [](const Lane& l) { return l.kind == arr::PATTERN; });
				s.len = std::max(s.len, dragTo);
			});
			selOn = false;
		}
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		e.consume(this);
		const Rect r = lane();
		const float d = e.scrollDelta.y != 0.f ? e.scrollDelta.y : e.scrollDelta.x;
		if (e.pos.y < kRuler) return;
		if (e.pos.x < r.pos.x) return void(down = math::clamp(down - d, 0.f, downMax));
		follow = false;
		if (mod(GLFW_MOD_SHIFT) || e.scrollDelta.y == 0.f) left = std::max(0.0, left - d * bar() / ppb);
		else {
			const double t = tOf(e.pos.x);
			ppb = math::clamp(float(ppb * std::exp(d * 0.004f)), 1.5f, 800.f);
			left = std::max(0.0, t - (e.pos.x - r.pos.x) * bar() / ppb);
		}
	}
	double seen() { return lane().size.x * bar() / ppb; }  // ticks on the screen
	double whole() { return std::max<double>(song().ceilBar(song().len), 8 * bar()); }
	void slide(float x) {
		const Rect r = lane();
		left = std::max(0.0, (x - r.pos.x) / r.size.x * whole() - seen() / 2);
	}
	void show(int32_t a, int32_t b) {
		const double n = std::max(8.0, std::ceil((b - a) / bar()));
		ppb = math::clamp(float(lane().size.x / (n + 1.0)), 1.5f, 120.f), left = a;
	}
	void takeBack() {  // Undo, of the page shown: the song's, or the take cleared
		if (edits()) A().undo(false);
		else if (A().unwipe()) selOn = false;
	}
	bool key(const HoverKeyEvent& e) {
		auto is = [&](int k, int m = 0) { return e.isKeyCommand(k, m); };
		if (e.action != GLFW_PRESS) return false;
		if (is(GLFW_KEY_Z, RACK_MOD_CTRL)) takeBack();
		else if (is(GLFW_KEY_Z, RACK_MOD_CTRL | GLFW_MOD_SHIFT) || is(GLFW_KEY_Y, RACK_MOD_CTRL)) { if (edits()) A().undo(true); }
		else if (is(GLFW_KEY_C, RACK_MOD_CTRL)) copy();
		else if (is(GLFW_KEY_X, RACK_MOD_CTRL)) cut();
		else if (is(GLFW_KEY_V, RACK_MOD_CTRL)) paste(place);
		else if (is(GLFW_KEY_D, RACK_MOD_CTRL)) twice();
		else if (is(GLFW_KEY_A, RACK_MOD_CTRL)) select(0, song().ceilBar(song().len), tracks);
		else if (is(GLFW_KEY_DELETE) || is(GLFW_KEY_BACKSPACE)) erase();
		else return false;
		return true;
	}

	// --- the picture
	void btn(Rect r, const std::string& s, bool lit, Fn f, bool ok = true, NVGcolor tint = hex(kAccent)) {
		kit::box(vg, r, lit ? tint : hex(over(r) && ok ? kHover : kRaised), 5.f);
		text(vg, r.getCenter().x, r.getCenter().y + 0.5f, s, 13.f, lit ? hex(kGround) : hex(ok ? kText : kFaint), NVG_ALIGN_CENTER, lit, r.size.x - 8.f);
		if (ok) zones.push_back({r, std::move(f)});
	}
	void steps(const Lane& l, Rect r, NVGcolor c, float lo, float hi, bool fill) {
		const double end = std::min<double>(song().len, tOf(r.pos.x + r.size.x));
		auto it = std::upper_bound(l.ev.begin(), l.ev.end(), int32_t(left), [](int32_t x, const arr::Ev& e) { return x < e.t; });
		if (it != l.ev.begin()) --it;
		float px = -1e9f;
		nvgBeginPath(vg);
		bool pen = false;
		for (; it != l.ev.end() && it->t < end; ++it) {
			const auto n = std::next(it);
			const float a = std::max(r.pos.x, xOf(it->t)), b = std::min(r.pos.x + r.size.x, xOf(n == l.ev.end() ? end : std::min<double>(end, n->t)));
			if (b < px + 1.f && n != l.ev.end()) continue;  // many in a pixel: one
			px = a;
			if (it->v < 0.f) { pen = false; continue; }
			const float y = r.pos.y + r.size.y - math::clamp((it->v - lo) / (hi - lo), 0.f, 1.f) * r.size.y;
			if (fill) nvgRect(vg, a, y, std::max(1.f, b - a), r.pos.y + r.size.y - y);
			else pen ? nvgLineTo(vg, a, y) : nvgMoveTo(vg, a, y), nvgLineTo(vg, std::max(b, a + 0.5f), y), pen = true;
		}
		if (fill) nvgFillColor(vg, c), nvgFill(vg);
		else nvgStrokeWidth(vg, 1.4f), nvgStrokeColor(vg, c), nvgStroke(vg);
	}
	/// Each stretch of the lane on the screen.
	void spans(const Lane& l, const std::function<void(float, float, float)>& f) {
		const Rect r = lane();
		const double end = std::min<double>(song().len, tOf(r.pos.x + r.size.x));
		auto it = std::upper_bound(l.ev.begin(), l.ev.end(), int32_t(left), [](int32_t x, const arr::Ev& e) { return x < e.t; });
		if (it != l.ev.begin()) --it;
		for (; it != l.ev.end() && it->t < end; ++it) {
			const auto n = std::next(it);
			f(xOf(it->t), xOf(n == l.ev.end() ? song().len : std::min(song().len, n->t)), it->v);
		}
	}
	void row(const Track& t, Rect r) {
		const Song& s = song();
		kit::box(vg, r, hex(kGround, 0.55f), 3.f);
		const Lane* l = s.find(t.main(), t.id);
		if (t.what == Track::TEMPO) {
			if (!l) return;
			float lo = 1e9f, hi = 0.f;
			for (const arr::Ev& e : l->ev) if (e.v > 0.f) lo = std::min(lo, e.v), hi = std::max(hi, e.v);
			steps(*l, Rect(r.pos.plus(Vec(0, 4)), r.size.minus(Vec(0, 8))), hex(kDim), lo - 4.f, hi + 4.f, false);
			float px = -100.f;
			spans(*l, [&](float a, float, float v) {
				a = std::max(a, r.pos.x);
				if (v > 0.f && a > px + 38.f) text(vg, a + 4, r.pos.y + 9, string::f("%.4g", v), 11.f, hex(kText)), px = a;
			});
			return;
		}
		if (t.what == Track::MACRO) {
			if (l) steps(*l, Rect(r.pos.plus(Vec(0, 2)), r.size.minus(Vec(0, 3))), alpha(t.color, 0.55f), 0.f, 1.f, true);
			return;
		}
		if (l)
			spans(*l, [&](float a, float b, float v) {
				if (v == arr::kNone) return;
				const Rect q(Vec(a + 0.5f, r.pos.y + 1), Vec(std::max(1.f, b - a - 1.f), r.size.y - 2));
				if (v == arr::kStop) return text(vg, std::max(a, r.pos.x) + 6, r.pos.y + 11, b - a > 40.f ? "stop" : "", 11.f, hex(kFaint));
				kit::box(vg, q, alpha(t.what == Track::SCENES ? nvgHSL(std::fmod(0.08f + 0.13f * v, 1.f), 0.45f, 0.55f) : t.color, 0.38f + 0.12f * (int(v) % 3)), 3.f);
				const float x = std::max(a, r.pos.x) + 6.f;
				if (b - x > 12.f) text(vg, x, r.pos.y + (t.what == Track::SCENES ? r.size.y / 2 : 11.f), valueName(t, v), 12.5f, hex(kText), NVG_ALIGN_LEFT, true, b - x - 2.f);
			});
		if (t.what != Track::MACHINE) return;
		if (const Lane* v = s.find(arr::LEVEL, t.id)) steps(*v, Rect(r.pos.plus(Vec(0, 4)), r.size.minus(Vec(0, 6))), hex(kText, 0.6f), 0.f, 1.f, false);
		if (const Lane* m = s.find(arr::MUTE, t.id))
			spans(*m, [&](float a, float b, float v) {
				if (v <= 0.5f) return;
				kit::box(vg, Rect(Vec(a, r.pos.y), Vec(b - a, r.size.y)), hex(kGround, 0.72f), 0.f);
				kit::box(vg, Rect(Vec(a, r.pos.y + r.size.y - 3), Vec(b - a, 3)), hex(kRed, 0.8f), 0.f);
				if (b - a > 40.f) text(vg, std::max(a, r.pos.x) + 6, r.pos.y + r.size.y - 11, "muted", 11.f, hex(kRed));
			});
		if (const Lane* o = s.find(arr::SOLO, t.id))
			spans(*o, [&](float a, float b, float v) { if (v > 0.5f) kit::box(vg, Rect(Vec(a, r.pos.y), Vec(b - a, 3)), hex(kAccent), 0.f); });
	}
	bool byHand(const Track& t) {
		if (!A().playing() || A().source() != tab) return false;
		if (t.what != Track::MACHINE) return A().hand(t.main(), t.id);
		for (arr::Kind k : {arr::PATTERN, arr::MUTE, arr::SOLO, arr::LEVEL}) if (A().hand(k, t.id)) return true;
		return false;
	}
	void step() override {
		OpaqueWidget::step();
		if (!arrOpen) return;
		look();
		if (tab == Arr::TAKE) {  // the oldest bars went
			const arr::Take& t = A().take;
			if (t.serial != takeSerial) takeSerial = t.serial, takeGone = 0, left = 0.0, place = 0, selOn = false;
			if (const int32_t n = t.gone - takeGone) left = std::max(0.0, left - n), place = std::max(0, place - n), selA -= n, selB -= n, selOn = selOn && selA >= 0;
			takeGone = t.gone;
		}
		place = std::min(place, std::max(0, song().len));
		if (follow && drag == NONE) {
			const bool plays = A().playing() && A().source() == tab;
			const double t = plays ? A().pos() : tab == Arr::TAKE && A().take.on ? song().len : -1.0;
			if (t >= 0.0 && (t > left + seen() * 0.9 || t < left)) left = std::max(0.0, t - seen() * (plays ? 0.1 : 0.7));
		}
	}
	void draw(const DrawArgs& a) override {
		vg = a.vg, zones.clear();
		const Song& s = song();
		const bool plays = A().playing(), mine = plays && A().source() == tab;
		kit::box(vg, box.zeroPos(), hex(kPanel), 0.f);
		float x = 16.f;
		text(vg, x, 23.5f, "ARRANGEMENT", 17.f, hex(kText), NVG_ALIGN_LEFT, true);
		x += 114.f;
		auto put = [&](float w, float y, const std::string& t, bool lit, Fn f, bool ok = true, NVGcolor c = hex(kAccent)) { btn(Rect(Vec(x, y), Vec(w, 28)), t, lit, std::move(f), ok, c), x += w + 5.f; };
		auto show = [this](Arr::Source t) { if (tab != t) tab = t, selOn = false, place = 0, left = 0.0, down = 0.f, follow = true; };
		put(118, 9, "WHAT I PLAY", tab == Arr::TAKE, [=] { show(Arr::TAKE); });
		put(82, 9, "SONG", tab == Arr::SONG, [=] { show(Arr::SONG); });
		x += 8.f;
		put(158, 9, "● Keep what I play", A().keeping(), [] { A().keeping(!A().keeping()); }, true, hex(kRed));
		put(92, 9, plays ? A().waiting() ? "Waiting…" : "Stop" : "Replay", plays, [=] { plays ? A().stop() : go(place); }, plays || !s.empty(), hex(kGreen));
		const int n = A().hands();
		put(112, 9, n ? string::f("Take back (%d)", n) : "Take back", n > 0, [] { A().resume(); }, n > 0);
		put(64, 9, "Loop", s.loop, [this] {
			Song& q = song();
			if (!q.loop && q.loopB <= q.loopA) return say("Drag a zone on the bar numbers", true);
			q.loop = !q.loop, A().loopChanged(tab);
		});
		put(62, 9, "Follow", follow, [this] { follow = !follow; });
		btn(Rect(Vec(box.size.x - 156, 9), Vec(72, 28)), "Undo", false, [this] { takeBack(); }, edits() ? A().canUndo() : A().canUnwipe() && !mine);
		btn(Rect(Vec(box.size.x - 79, 9), Vec(63, 28)), "Close", false, [] { arrangement(false); });
		x = 16.f;
		if (tab == Arr::TAKE) {
			put(198, 44, selOn ? "Put the zone into the song" : "Put everything into the song", false, [this] { toPiece(); }, !s.empty());
			put(60, 44, "Clear", false, [] { A().wipe(); }, !s.empty() && !mine);
		}
		else {
			put(66, 44, "Copy", false, [this] { copy(); }, selOn);
			put(66, 44, "Cut", false, [this] { cut(); }, selOn);
			put(66, 44, "Paste", false, [this] { paste(place); }, bool(clip));
			put(70, 44, "Repeat", false, [this] { twice(); }, selOn);
			put(70, 44, "Remove", false, [this] { erase(); }, selOn);
			put(134, 44, "Remove the bars", false, [this] { takeOut(); }, selOn);
			put(60, 44, "Clear", false, [this] { edit([](Song& q) { const int32_t b = q.bar; q = Song(), q.bar = b; }), selOn = false, place = 0; }, !s.empty());
		}
		const int32_t now = mine ? A().pos() : place;
		const std::string where = string::f("bar %d . %d", int(now / s.bar) + 1, int(now % s.bar / arr::kBeat) + 1) + (s.empty() ? "" : string::f("  of %d", s.bars()));
		text(vg, box.size.x - 16, 58, where, 14.f, hex(mine ? kText : kDim), NVG_ALIGN_RIGHT, true);
		const float hx = x + 6.f, hw = box.size.x - 16.f - textW(vg, where, 14.f, true) - 16.f - hx;
		if (hw > 80.f)
			text(vg, hx, 58, tab == Arr::TAKE ? "The last 20 minutes, kept by themselves. Drag a zone to take only a passage." : "Drag a block to move it, Ctrl = copy, Shift = to the nearest beat. Right click: everything else.", 12.5f, hex(kFaint), NVG_ALIGN_LEFT, false, hw);

		const Rect r = lane();
		nvgSave(vg);
		nvgIntersectScissor(vg, r.pos.x, kRuler, r.size.x, r.pos.y + r.size.y + kUnder - kRuler);
		// the bars
		kit::box(vg, Rect(Vec(r.pos.x, kRuler), Vec(r.size.x, r.pos.y - kRuler - 4)), hex(kGround), 3.f);
		int32_t la = s.loopA, lb = s.loopB;
		if (drag == RULER && moved) la = selA, lb = selB;
		if (lb > la) kit::box(vg, Rect(Vec(xOf(la), kRuler), Vec(xOf(lb) - xOf(la), r.pos.y - kRuler - 4)), hex(kAccent, s.loop || drag == RULER ? 0.45f : 0.15f), 3.f);
		int every = 1;
		while (every * ppb < 34.0) every *= 2;
		const int b0 = int(left / bar()), b1 = int(tOf(r.pos.x + r.size.x) / bar()) + 1;
		for (int b = b0 / every * every; b <= b1; b += every) {
			const float bx = xOf(b * bar());
			kit::box(vg, Rect(Vec(bx, kRuler), Vec(1, r.pos.y + r.size.y - kRuler)), hex(kLine, b % (4 * every) ? 0.45f : 0.9f), 0.f);
			text(vg, bx + 4, kRuler + 9.5f, string::f("%d", b + 1), 11.5f, hex(kDim));
		}
		if (ppb > 90.0)
			for (int b = b0; b <= b1; b++)
				for (int q = arr::kBeat; q < s.bar; q += arr::kBeat) kit::box(vg, Rect(Vec(xOf(b * bar() + q), r.pos.y), Vec(1, r.size.y)), hex(kLine, 0.25f), 0.f);
		nvgRestore(vg);
		// the tracks
		nvgSave(vg);
		nvgIntersectScissor(vg, 16, r.pos.y, box.size.x - 32, r.size.y);
		float y = r.pos.y - down, all = 0.f;
		for (const Track& t : tracks) {
			if (y + t.h > r.pos.y && y < r.pos.y + r.size.y) {
				const Rect name(Vec(16, y), Vec(kNames - 6, t.h));
				const bool hand = byHand(t);
				kit::box(vg, name, hex(over(name) ? kHover : kRaised), 4.f);
				kit::box(vg, Rect(name.pos.plus(Vec(0, 4)), Vec(3, t.h - 8)), t.color, 1.f);
				text(vg, 26, y + (hand && t.h > 34.f ? t.h / 2 - 7 : t.h / 2), t.name, 13.5f, t.what == Track::MACHINE ? t.color : hex(kText), NVG_ALIGN_LEFT, true, kNames - 22.f - (hand && t.h < 34.f ? 34.f : 0.f));
				if (hand) t.h > 34.f ? text(vg, 26, y + t.h / 2 + 9, "by hand", 11.f, hex(kRed)) : text(vg, 16 + kNames - 12, y + t.h / 2, "hand", 11.f, hex(kRed), NVG_ALIGN_RIGHT);
				nvgSave(vg);
				nvgIntersectScissor(vg, r.pos.x, y, r.size.x, t.h);
				row(t, Rect(Vec(r.pos.x, y), Vec(r.size.x, t.h)));
				if (selOn && selected(t)) {
					const Rect q(Vec(xOf(selA), y), Vec(xOf(selB) - xOf(selA), t.h));
					kit::box(vg, q, hex(kText, 0.10f), 3.f), frame(vg, q, hex(kText, 0.9f), 3.f, 1.4f);
					if (drag == MOVE && moved) {
						const Rect g(Vec(xOf(dragTo), y), q.size);
						kit::box(vg, g, hex(kAccent, 0.25f), 3.f), frame(vg, g, hex(kAccent), 3.f, 1.4f);
					}
				}
				if (drag == STRETCH && moved && dragTrack >= 0 && dragTrack < int(tracks.size()) && tracks[dragTrack].same(t)) frame(vg, Rect(Vec(xOf(blockA), y), Vec(xOf(dragTo) - xOf(blockA), t.h)), hex(kAccent), 3.f, 1.6f);
				nvgRestore(vg);
			}
			y += t.h + 4.f, all += t.h + 4.f;
		}
		downMax = std::max(0.f, all - r.size.y), down = std::min(down, downMax);
		if (s.empty()) {
			const char* l1 = tab == Arr::TAKE ? "Nothing kept yet." : "The song is empty.";
			const char* l2 = tab == Arr::TAKE ? "Press play and perform: everything you change is written here." : "In “What I play”, take a passage: it lands here, after the rest.";
			text(vg, r.getCenter().x, r.pos.y + 70, l1, 15.f, hex(kText), NVG_ALIGN_CENTER, true);
			text(vg, r.getCenter().x, r.pos.y + 92, l2, 14.f, hex(kDim), NVG_ALIGN_CENTER);
		}
		nvgRestore(vg);
		// where it starts, where it is
		nvgSave(vg);
		nvgIntersectScissor(vg, r.pos.x, kRuler, r.size.x, r.pos.y + r.size.y - kRuler);
		if (!s.empty()) {
			const float px = xOf(place);
			nvgBeginPath(vg), nvgMoveTo(vg, px, kRuler + 3), nvgLineTo(vg, px + 9, kRuler + 9), nvgLineTo(vg, px, kRuler + 15), nvgClosePath(vg);
			nvgFillColor(vg, hex(kText)), nvgFill(vg);
			kit::box(vg, Rect(Vec(px, kRuler), Vec(1, r.pos.y + r.size.y - kRuler)), hex(kText, 0.35f), 0.f);
			if (tab == Arr::TAKE && A().take.on) kit::box(vg, Rect(Vec(xOf(s.len) - 1, kRuler), Vec(2, r.pos.y + r.size.y - kRuler)), hex(kRed), 0.f);
			if (mine) kit::box(vg, Rect(Vec(xOf(A().pos()) - 1, kRuler), Vec(2, r.pos.y + r.size.y - kRuler)), hex(kGreen), 0.f);
		}
		nvgRestore(vg);
		// the whole of it, and the part on the screen
		const Rect u(Vec(r.pos.x, r.pos.y + r.size.y + 6), Vec(r.size.x, 10));
		kit::box(vg, u, hex(kGround), 4.f);
		const float ua = math::clamp(float(left / whole()), 0.f, 1.f), ub = math::clamp(float((left + seen()) / whole()), 0.f, 1.f);
		kit::box(vg, Rect(Vec(u.pos.x + ua * u.size.x, u.pos.y), Vec(std::max(8.f, (ub - ua) * u.size.x), 10)), hex(kLine), 4.f);
		if (mine) kit::box(vg, Rect(Vec(u.pos.x + float(A().pos() / whole()) * u.size.x, u.pos.y), Vec(2, 10)), hex(kGreen), 0.f);
		OpaqueWidget::draw(a);
	}
};
static ArrangePage* arrPage = nullptr;

widget::Widget* createArrangement() { return arrPage = new ArrangePage; }
bool arrangementOpen() { return arrOpen; }
void arrangementShown(bool on) {
	arrOpen = on;
	if (!on || !arrPage) return;
	arrPage->follow = true, arrPage->selOn = false;
	if (A().take.s.empty() && !A().song.empty()) arrPage->tab = Arr::SONG;
}
bool arrangementKey(const widget::Widget::HoverKeyEvent& e) { return arrOpen && arrPage && arrPage->key(e); }
void arrangementStep() {
	std::vector<Arr::Machine> v;
	for (Item& i : H().items) {
		Arr::Machine m;
		m.id = i.id, m.m = i.m, m.name = i.core ? "MASTER" : i.name;
		m.inst = i.core ? nullptr : dynamic_cast<Instrument*>(i.m);
		m.level = i.core ? appcore::coreParams().master : i.ch.level, m.mute = i.ch.mute, m.solo = i.ch.solo;
		if (m.inst || m.level >= 0) v.push_back(m);
	}
	A().step(H().core ? H().core->m : nullptr, v);
	if (A().ended()) H().notice("End of the arrangement: what plays goes on");
	if (A().cleared()) H().notice("The time signature changed: what you play is kept from here");
}

// ------------------------------------------------------------------- the tests

void arrangementShake(int a, int b, int c) {
	if (!arrPage) return;
	Song& s = A().song;
	const int32_t t = b % 24 * 96, n = (1 + c % 8) * 48;
	auto some = [&](const Lane& l) { return (l.id + b) % 3 != 0; };
	switch (a % 12) {
		case 0: arrangement(!arrOpen); break;
		case 1: arrPage->tab = b % 2 ? Arr::SONG : Arr::TAKE; break;
		case 2: arrPage->toPiece(); break;
		case 3: case 4: A().play(b % 2 ? Arr::SONG : Arr::TAKE, t); break;
		case 5: A().stop(); break;
		case 6: A().resume(); break;
		case 7: A().keep(), s.move(t, t + n, c % 30 * 96, some, b % 2), A().changed(); break;
		case 8: A().keep(), b % 2 ? s.removeTime(t, t + n) : s.erase(t, t + n, some), A().changed(); break;
		case 9: s.loopA = t, s.loopB = t + 96 * (1 + c % 4), s.loop = c % 3 > 0, A().loopChanged(Arr::SONG); break;
		case 10: A().undo(b % 2); break;
		case 11: if (!(c % 4)) A().keeping(!A().keeping()); break;
	}
}

/// Eight bars moved here and there, taken into the piece, played back, compared.
bool arrangementTest() {
	static int phase = 0, k = 0, frames = 0, bad = 0;
	static int32_t from = 0;
	static Item m[2];
	static Song kept;
	auto line = [&](const std::string& s, bool ok) { bad += !ok, std::printf("arrangement : %s%s\n", s.c_str(), ok ? "" : "   <<< FAUX"), std::fflush(stdout); };
	auto set = [&](int p, float v) { APP->engine->setParamValue(H().core->m, p, v); };
	auto get = [&](int p) { return H().core->m->params[p].getValue(); };
	if (++frames > 40 * 180) return line("trop long, arrêté à l'étape " + std::to_string(phase), false), true;
	const int64_t tick = T().tick.load();
	switch (phase) {
		case 0: {
			int n = 0;
			for (Item& i : H().items) {
				auto* inst = i.core ? nullptr : dynamic_cast<Instrument*>(i.m);
				if (n < 2 && inst && i.ch.level >= 0 && inst->patterns.count.load() > 3) m[n++] = i;
			}
			if (n < 2 || !H().core) return line("il faut deux machines à motifs et PUSH CORE", false), true;
			T().askRun(false), arrangement(true);
			phase = 1, k = 0;
			return false;
		}
		case 1:
			if (++k < 20 || T().running.load()) return false;
			A().load(nullptr);
			set(m[0].ch.mute, 0.f), set(m[1].ch.mute, 0.f), set(m[0].ch.solo, 0.f), set(m[1].ch.solo, 0.f), set(m[1].ch.level, 0.7f);
			appcore::macroValue(H().core->m, 0, 0.f);
			T().askBpm(170.f);
			phase = 2, k = 0;
			return false;
		case 2:
			if (++k == 10) T().askRun(true);
			if (k > 10 && T().running.load()) phase = 3, k = 0;
			return false;
		case 3: {  // the hand
			auto* p = dynamic_cast<Instrument*>(m[1].m);
			const struct { int t; Fn f; } acts[] = {
				{40, [&] { core::SongLink::get().ask(1, 0, 1, false, false); }},
				{96 * 2 + 10, [&] { set(m[0].ch.mute, 1.f); }},
				{96 * 2 + 50, [&] { set(m[1].ch.level, 0.35f); }},
				{96 * 3 + 5, [&] { appcore::macroValue(H().core->m, 0, 0.6f); }},
				{96 * 3 + 60, [&] { set(m[0].ch.mute, 0.f); }},
				{96 * 4 + 30, [&] { p->patterns.ask(2, true); }},
				{96 * 5 + 20, [&] { T().askBpm(155.f); }},
				{96 * 6 + 8, [&] { set(m[1].ch.solo, 1.f); }},
				{96 * 6 + 70, [&] { set(m[1].ch.solo, 0.f); }},
				{96 * 7 + 10, [&] { appcore::macroValue(H().core->m, 0, 0.2f); }},
			};
			while (k < 10 && tick >= acts[k].t) acts[k++].f();
			if (tick < 96 * 8 + 6) return false;
			arrPage->select(0, 96 * 8, arrPage->tracks), arrPage->toPiece();
			kept = A().song;
			line(string::f("pris : %d mesures, %d pistes, %d changements", kept.bars(), int(kept.lanes.size()), int(kept.events())), kept.bars() == 8 && kept.events() > 12);
			T().askRun(false), phase = 4, k = 0;
			return false;
		}
		case 4:
			if (++k < 20 || T().running.load()) return false;
			set(m[1].ch.level, 0.9f), set(m[0].ch.mute, 1.f), T().askBpm(120.f);
			phase = 5, k = 0;
			return false;
		case 5:
			if (++k < 10) return false;
			from = A().take.s.ceilBar(A().take.s.len);
			{
				const std::string no = A().play(Arr::SONG, 0);
				line("rejoué depuis le début" + (no.empty() ? "" : " : " + no), no.empty());
				if (!no.empty()) return true;
			}
			phase = 6, k = 0;
			return false;
		case 6: {
			if (++k < 40 || A().playing()) return false;
			const Song& t = A().take.s;
			static int late = 0;  // the end of the take is written by the window, some images after the player's
			if (t.len < from + kept.len && ++late < 60) return false;
			line(string::f("relu : %d mesures", (t.len - from) / t.bar), t.len >= from + kept.len);
			for (const Lane& l : kept.lanes) {
				const Lane* q = t.find(l.kind, l.id);
				std::vector<arr::Ev> a = l.read(0, kept.len), b = q ? q->read(from, from + kept.len) : std::vector<arr::Ev>();
				// nothing known before the first change (no scene yet): what played then is not a fault
				if (!a.empty() && !b.empty() && a[0].t > 0 && b[0].t == 0 && std::fabs(q->at(from + a[0].t) - a[0].v) < 0.02f) {
					while (b.size() > 1 && b[1].t <= a[0].t) b.erase(b.begin());
					b[0].t = a[0].t;
				}
				int worst = 0, wrong = a.size() != b.size();
				for (size_t i = 0; i < a.size() && i < b.size(); i++) worst = std::max(worst, std::abs(a[i].t - b[i].t)), wrong += std::fabs(a[i].v - b[i].v) > 0.02f;
				static const char* const kn[] = {"scènes", "tempo", "macro", "motifs", "mute", "solo", "niveau"};
				if (a.size() > 1 || wrong || worst > 1)
					line(string::f("%s %s : %d changements, écart %d tick", l.name.c_str(), kn[l.kind], int(a.size()), worst) + (wrong ? "\n     joué  " + arr::toText(a) + "\n     relu  " + arr::toText(b) : ""), !wrong && worst <= 1);
			}
			json_t* j = json_object();
			A().save(j);
			const Song was = A().song;
			json_t* r = json_object();
			A().load(j), A().save(r);
			line("sauvé et relu à l'identique", json_equal(json_object_get(j, "arrangement"), json_object_get(r, "arrangement")) && A().song.lanes.size() == was.lanes.size());
			json_decref(j), json_decref(r);
			line(A().play(Arr::SONG, 96 * 3).empty() ? "rejoué en marche, depuis la mesure 4" : "refus", true);
			phase = 7, k = 0;
			return false;
		}
		case 7:
			if (A().waiting() || A().pos() < 96 * 3 + 30) return false;
			set(m[1].ch.level, 0.81f), phase = 8, k = 0;
			return false;
		case 8:
			if (++k == 10) line(string::f("niveau touché : à la main %s", A().hand(arr::LEVEL, m[1].id) ? "oui" : "non"), A().hand(arr::LEVEL, m[1].id) && A().hands() == 1 && get(m[1].ch.level) > 0.8f), A().resume();
			if (k < 20) return false;
			line(string::f("« Reprendre » : niveau %.2f (attendu 0.35)", get(m[1].ch.level)), std::fabs(get(m[1].ch.level) - 0.35f) < 0.01f && !A().hands());
			A().stop(), arrPage->show(0, A().song.len);
			line(string::f("fini, %d faute(s)", bad), !bad);
			return true;
	}
	return true;
}
}  // namespace shell
