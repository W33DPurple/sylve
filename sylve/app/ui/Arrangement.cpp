// The page of the arrangement: a line of bars, a track a machine, a line under it for each
// of its knobs that moves. One song, two ways to it (28/12): played, then taken from the band
// over it (the last twenty minutes, kept by themselves) and worked on; or built block by block,
// the patterns of a machine dragged onto its line. Under the tracks, what is done to what is
// chosen: ArrangePanel.hpp. WHAT I PLAY opens the band at its full size.
// The data and the playback: app/engine/Arrangement.*. In the song, audio tracks too:
// files dropped, the card's inputs recorded (app/engine/AudioTracks.*).
#include "Shell.hpp"
#include "Kit.hpp"
#include "Share.hpp"
#include "../engine/Arrangement.hpp"
#include "../engine/AudioTracks.hpp"
#include "../engine/Setting.hpp"
#include "../host/Control.hpp"
#include "../host/Host.hpp"
#include "../../src/core/AllScenes.hpp"
#include "../../src/core/AppSpot.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/Session.hpp"
#include "../../src/core/SongLink.hpp"
#include "../../src/facades/AppLinks.hpp"
#include <osdialog.h>
#include <patch.hpp>
#include <map>
#include <set>
#include <tuple>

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
static appeng::AudioTracks& W() { return appeng::AudioTracks::get(); }
static bool arrOpen = false;

struct Track {
	enum What { SCENES, TEMPO, MACRO, MACHINE, CURVE, AUDIO } what = SCENES;  // AUDIO: `id` is its number
	int64_t id = -1;
	std::string name;
	NVGcolor color;
	float h = 40.f;
	Instrument* inst = nullptr;
	// CURVE: of a setting of the machine, or of its level
	arr::Kind kind = arr::CONTROL;
	appeng::Setting set{};  // CONTROL: `name` is its name
	std::string owner{};    // the machine's name
	float lo = 0.f, hi = 1.f;
	int curves = 0;        // MACHINE: under it
	/// Its lane, with nothing in it.
	Lane bare() const { return {main(), what == SCENES || what == TEMPO ? -1 : id, what == MACHINE ? name : owner, {}, set.key, set.how, what == CURVE && kind == arr::CONTROL ? name : ""}; }
	bool lines() const { return what == CURVE || what == TEMPO || what == MACRO; }
	bool has(const Lane& l) const {
		if (what == CURVE) return l.is(kind, id, set.key, set.how);
		return what == SCENES ? l.kind == arr::SCENE : what == TEMPO ? l.kind == arr::TEMPO : what == MACRO ? l.is(arr::MACRO, id) : what == AUDIO ? l.is(arr::AUDIO, id) : l.kind >= arr::PATTERN && l.kind != arr::AUDIO && l.id == id;
	}
	arr::Kind main() const { return what == SCENES ? arr::SCENE : what == TEMPO ? arr::TEMPO : what == MACRO ? arr::MACRO : what == CURVE ? kind : what == AUDIO ? arr::AUDIO : arr::PATTERN; }
	bool blocks() const { return what == SCENES || what == MACHINE; }
	bool same(const Track& b) const { return what == b.what && id == b.id && (what != CURVE || (kind == b.kind && set.same(b.set.how, b.set.key))); }
};

/// What the mouse takes from the panel, or from the band, onto the tracks.
struct Carry {
	enum What { NO, PATTERN, SCENE, PASSAGE } what = NO;
	int64_t id = -1;  // PATTERN: of that machine
	int v = 0;
};
/// What is under the tracks.
struct Panel {
	enum Tab { BLOCK, NOTES, CURVES, MIX, AUDIO, WHOLE, kTabs } tab = BLOCK;
	bool shut = false;
	std::string page;                    // CURVES: the page of the machine's settings
	int64_t of = -1;                     // whose they are
	std::vector<appeng::Setting> sets;   // asked again each second
	double asked = -10.0;
	float pagesDown = 0.f, setsDown = 0.f;
};
struct ArrangePage;
static void panelDraw(ArrangePage& p, Rect r);

struct ArrangePage : widget::OpaqueWidget, appcore::Spots {
	struct Zone {
		Rect r;
		Fn click;
		Carry carry{};                                // dragged from there onto the tracks
		std::function<void(float, bool)> turn{};      // a knob: its value, true = a new gesture
		float from = 0.f, home = 0.f;
	};
	std::vector<Zone> zones;
	std::vector<Track> tracks;
	std::vector<std::pair<std::string, Rect>> words;  // where its buttons, its tracks ("TEMPO", "TEMPO line") are: the tests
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

	// the panel, what it speaks of; what the mouse holds from it
	Panel panel;
	Track aim;                 // the last line touched
	bool aimed = false;
	Zone held;                 // CARRY, TURN: where it was taken
	double wheelAt = -1.0;     // TURN with the wheel: one Undo a gesture
	Vec wheelOn;
	const Rect* inside = nullptr;  // a list that scrolls: its buttons out of it are not there
	struct Scroll { Rect r; float* down; float most; };
	std::vector<Scroll> scrolls;
	// the band of what was just played, over the song: the passage chosen in it
	int32_t bandA = 0, bandB = 0, bandGone = 0;
	uint32_t bandSerial = 0;
	Rect band;                 // where it is drawn
	int partGrab = -1;         // PARTS: the one dragged
	/// The song playing over a passage while the hands change it; then what was heard replaces it.
	struct Over { int phase = 0, wait = 0; int32_t a = 0, b = 0, last = -1; int64_t off = 0; } again;

	enum Drag { NONE, RULER, RECT, MOVE, STRETCH, OVERVIEW, PARTS, BAND, CARRY, TURN, EDGE_A, EDGE_B, FADE_A, FADE_B, POINT, BEND, DRAW } drag = NONE;
	bool moved = false;
	Vec at, pressed, before;  // `before`: where the click before this one was
	double aloneAt = -1.0;    // when a double click was two clicks at two places: the second may be the first of a real one
	double grabT = 0.0;  // what was under the mouse when it was pressed
	int32_t dragT = 0, dragTo = 0;
	int dragTrack = -1;
	int32_t blockA = 0, blockB = 0;
	float blockV = 0.f;

	// the curves
	bool drawing = false;      // the mouse writes a held value a step, not points and lines
	int32_t grid = 6;          // of the steps and of the points: a sixteenth
	std::set<int64_t> folded;  // machines whose curves are not shown
	std::set<int64_t> levels;  // machines whose level has a line of its own
	std::set<int64_t> macros;  // macros asked for
	std::map<std::tuple<int64_t, int, int32_t>, appeng::Setting> names;
	int namesAge = 0;
	Track workT;               // the one under the mouse, and its lane while it is changed
	Lane work;
	int grab = -1;             // its event
	bool added = false;
	double addedAt = -1.0;
	Vec off;
	float bent = 0.f, drawnV = 0.f;
	double drawnT = 0.0;
	struct Near { int point = -1, seg = -1; bool line = false; } hit;  // `hit`: under the last right click

	// the audio tracks
	arr::AudioClip was, now;   // the piece under the mouse, before and as it is changed
	int dragRow = -1;          // MOVE of a piece alone: the track it goes to
	struct Drop { int track; int32_t t; std::vector<std::string> files; };
	std::vector<Drop> drops;   // files being read, laid once they are

	// the block whose notes are under the song (the page NOTES of the deck)
	struct Shown { int64_t id = -1; int pattern = -1; int32_t a = 0, b = 0; } shown;
	int asks = 0;              // the clock stopped, its machine is asked to go there: how many times more
	double askedAt = 0.0;
	int reveal = 0;            // its track is brought on the screen: at the next images, once the page has its size
	int newBars = 4;           // how long a new block is

	static constexpr float kNames = 128.f, kUnder = 20.f, kPanel_ = 150.f, kBandY = 44.f, kPartsY = 74.f;

	Song& song() { return tab == Arr::TAKE ? A().take.s : A().song; }
	bool edits() const { return tab == Arr::SONG; }
	/// The numbers of the bars; in the song, the band and the parts are over them.
	float ruler() const { return edits() ? 96.f : 82.f; }
	/// The panel under the tracks: of the song, when there is room and the notes are not open.
	float panelH() const { return !edits() || deckPage() == 6 || box.size.y < 380.f ? 0.f : panel.shut ? 30.f : kPanel_; }
	Rect lane() const { return Rect(Vec(16.f + kNames, ruler() + 22.f), Vec(box.size.x - 32.f - kNames, std::max(20.f, box.size.y - ruler() - 22.f - kUnder - 10.f - panelH()))); }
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
		std::vector<Item*> order;  // (voies) the machines of one channel together: they answer each other there
		for (Item& i : H().items) {
			if (std::find(order.begin(), order.end(), &i) != order.end()) continue;
			order.push_back(&i);
			if (!i.core && i.ch.index >= 0 && i.ch.many > 1)
				for (Item& j : H().items) if (!j.core && j.ch.index == i.ch.index && std::find(order.begin(), order.end(), &j) == order.end()) order.push_back(&j);
		}
		for (Item* o : order) {
			Item& i = *o;
			auto* inst = dynamic_cast<Instrument*>(i.m);
			bool said = false;
			for (const Lane& l : s.lanes) said |= l.id == i.id && l.kind == arr::CONTROL;
			if (i.core ? !edits() && !s.find(arr::LEVEL, i.id) : !inst || (inst->patterns.count.load() <= 0 && i.ch.level < 0 && !said)) continue;
			const std::string name = i.core ? "MASTER" : i.name;
			const size_t at = tracks.size();
			tracks.push_back({Track::MACHINE, i.id, name, i.color, i.core ? 28.f : 42.f, i.core ? nullptr : inst});
			int n = 0;
			for (const Lane& l : s.lanes) {
				if (l.id != i.id || (l.kind != arr::CONTROL && !(l.kind == arr::LEVEL && leveled(i.id)))) continue;
				// A pasted passage ends with kNone. Its unchanged mix is a
				// starting value, not another curve to draw under the machine.
				if (l.kind == arr::CONTROL && l.how == appeng::kMixControl
				    && (l.ev.size() < 2 || (l.ev.size() == 2 && l.ev.back().v == arr::kNone))) continue;
				n++;
				if (folded.count(i.id)) continue;
				Track t{Track::CURVE, i.id, "Level", i.color, 46.f, i.core ? nullptr : inst};
				t.kind = l.kind, t.owner = name;
				if (l.kind == arr::CONTROL) {
					t.set = l.how == appeng::kMixControl ? appeng::mixSetting(l.key) : named(inst, l.id, l.how, l.key);
					t.name = t.set ? t.set.name : l.what;
					if (!t.set) t.set.where = "not there now";
					t.set.key = l.key, t.set.how = l.how;
				}
				tracks.push_back(t);
			}
			tracks[at].curves = n;
		}
		for (const Lane& l : s.lanes) {  // played by a machine that is no longer there
			if ((l.kind != arr::PATTERN && l.kind != arr::CONTROL) || H().find(l.id)) continue;  // (SESSION is there, with nothing to show)
			bool there = false;
			for (const Track& t : tracks) there |= t.what == Track::MACHINE && t.id == l.id;
			if (!there) tracks.push_back({Track::MACHINE, l.id, l.name + " (missing)", hex(kFaint), 42.f, nullptr});
		}
		if (edits())
			for (int k = 0; k < arr::kAudioTracks; k++)
				if (const arr::AudioTrack& t = s.audio.tracks[k]; t.on) tracks.push_back({Track::AUDIO, k, t.name, nvgHSL(0.52f + 0.045f * k, 0.55f, 0.60f), 56.f, nullptr});
		const float h = edits() ? 44.f : 28.f;
		tracks.push_back({Track::TEMPO, -1, "TEMPO", hex(kDim), h, nullptr});
		float lo = T().bpm.load(), hi = lo;
		if (const Lane* l = s.find(arr::TEMPO, -1))
			for (const arr::Ev& e : l->ev) if (e.v > 0.f) lo = std::min(lo, e.v), hi = std::max(hi, e.v);
		tracks.back().lo = std::max(20.f, std::floor(lo - 10.f)), tracks.back().hi = std::ceil(hi + 10.f);
		for (int k = 0; k < appcore::kMacros; k++) {
			const Lane* l = s.find(arr::MACRO, k);
			bool used = macros.count(k);
			if (l) for (const arr::Ev& e : l->ev) used |= e.v > 0.001f;
			if (used) tracks.push_back({Track::MACRO, k, H().core ? appcore::macro(H().core->m, k).name : string::f("MACRO %d", k + 1), nvgHSL(0.05f + 0.012f * k, 0.80f, 0.60f), h, nullptr});
		}
	}
	/// Its level is drawn on a line of its own: asked for, or it does more than sit somewhere in the song.
	bool leveled(int64_t id) const {
		if (levels.count(id)) return true;
		const Lane* l = edits() ? A().song.find(arr::LEVEL, id) : nullptr;
		return l && l->ev.size() > 1;
	}
	/// Asked at each image: remembered for a second.
	const appeng::Setting& named(Instrument* i, int64_t id, uint8_t how, int32_t key) {
		auto it = names.find({id, how, key});
		if (it == names.end()) it = names.emplace(std::make_tuple(id, int(how), key), appeng::settingOf(i, how, key)).first;
		return it->second;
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
		if (k >= int(tracks.size())) return false;
		if (k >= 0 && tracks[k].what == Track::AUDIO) {
			const arr::AudioClip* c = song().audio.at(int(tracks[k].id), t);
			return c ? a = c->t, b = c->end(), v = 0.f, true : false;
		}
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
	void aimAt(const Track& t) { aim = t, aimed = true; }
	/// The line the panel speaks of: the last one touched, else the machine chosen in the window.
	int focus() const {
		if (aimed) {
			if (const int k = rowOf(aim); k >= 0) return k;
			for (size_t k = 0; k < tracks.size(); k++) if (aim.what == Track::CURVE && tracks[k].what == Track::MACHINE && tracks[k].id == aim.id) return int(k);
		}
		for (size_t k = 0; k < tracks.size(); k++) if (tracks[k].what == Track::MACHINE && tracks[k].id == shell::current()) return int(k);
		for (size_t k = 0; k < tracks.size(); k++) if (tracks[k].what == Track::MACHINE && tracks[k].inst) return int(k);
		return tracks.empty() ? -1 : 0;
	}
	/// A change made by a knob: one Undo for the gesture.
	void turned(bool fresh, const std::function<void(Song&)>& f) {
		if (fresh) A().keep();
		f(A().song), A().changed();
	}
	/// A scene takes the machines and the sounds with it (Alt: the scene alone).
	std::vector<Track> withScene(int k) {
		std::vector<Track> v{tracks[k]};
		if (tracks[k].what == Track::SCENES && !mod(GLFW_MOD_ALT))
			for (const Track& t : tracks) if (t.what == Track::MACHINE || t.what == Track::AUDIO) v.push_back(t);
		return v;
	}

	// --- a curve
	int32_t end() { return song().empty() ? 8 * int32_t(bar()) : song().ceilBar(song().len); }
	const Lane* laneOf(const Track& t) {
		if (drag >= POINT && workT.same(t)) return &work;
		return song().find(t.main(), t.id, t.set.key, t.set.how);
	}
	Rect rowOf(int k) const {
		const Rect r = lane();
		float y = r.pos.y - down;
		for (int i = 0; i < k; i++) y += tracks[i].h + 4.f;
		return Rect(Vec(r.pos.x, y), Vec(r.size.x, tracks[k].h));
	}
	int rowOf(const Track& t) const {
		for (size_t k = 0; k < tracks.size(); k++) if (tracks[k].same(t)) return int(k);
		return -1;
	}
	static float yOf(const Track& t, Rect r, float v) { return r.pos.y + r.size.y - 6.f - math::clamp((v - t.lo) / (t.hi - t.lo), 0.f, 1.f) * (r.size.y - 12.f); }
	static float vOf(const Track& t, Rect r, float y) {
		float x = math::clamp((r.pos.y + r.size.y - 6.f - y) / (r.size.y - 12.f), 0.f, 1.f);
		if (t.set.steps > 0) x = std::round(x * t.set.steps) / t.set.steps;
		if (t.what == Track::TEMPO) return std::round((t.lo + x * (t.hi - t.lo)) * 10.f) / 10.f;
		return x;
	}
	static std::string says(const Track& t, float v) {
		if (v < 0.f) return "";
		if (t.what == Track::TEMPO) return string::f("%.4g bpm", v);
		if (t.what == Track::CURVE && t.kind == arr::CONTROL && t.set.how == appeng::kMixControl) return t.set.steps ? (v >= 0.5f ? "On" : "Off") : string::f("%.0f %%", v * 100.f);
		if (t.what == Track::CURVE && t.kind == arr::CONTROL && t.inst) return appeng::settingSays(t.inst, t.set, v);
		return string::f("%.0f %%", v * 100.f);
	}
	/// Its value now, kNone: not there.
	static float nowOf(const Track& t) {
		if (t.what == Track::TEMPO) return T().bpm.load();
		if (t.what == Track::CURVE && t.kind == arr::CONTROL && t.set.how == appeng::kMixControl) return arr::kNone;
		if (t.what == Track::CURVE && t.kind == arr::CONTROL) return t.inst ? appeng::settingNow(t.inst, t.set.how, t.set.key) : arr::kNone;
		if (!H().core) return arr::kNone;
		if (t.what == Track::MACRO) return appcore::macro(H().core->m, int(t.id)).value;
		const Item* i = H().find(t.id);
		const int level = !i ? -1 : i->core ? appcore::coreParams().master : i->ch.level;
		return level >= 0 ? H().core->m->params[level].getValue() : arr::kNone;
	}
	Near nearOf(int k, Vec p) {
		Near n;
		if (k < 0 || !tracks[k].lines()) return n;
		const Track& t = tracks[k];
		const Lane* l = laneOf(t);
		if (!l) return n;
		const Rect r = rowOf(k);
		float best = 7.f;
		for (size_t i = 0; i < l->ev.size(); i++) {
			const arr::Ev& e = l->ev[i];
			const float x = xOf(e.t);
			if (x < p.x + 0.5f) n.seg = int(i);
			if (e.v < 0.f || std::fabs(x - p.x) > 8.f) continue;
			if (const float d = Vec(x, yOf(t, r, e.v)).minus(p).norm(); d < best) best = d, n.point = int(i);
		}
		const float v = l->at(tOf(p.x));
		n.line = v >= 0.f && std::fabs(yOf(t, r, v) - p.y) < 7.f;
		return n;
	}
	void begin(const Track& t) {
		const Lane* l = song().find(t.main(), t.id, t.set.key, t.set.how);
		work = l ? *l : t.bare(), workT = t, grab = -1, added = false;
	}
	int32_t onGrid(double t) { return math::clamp(mod(GLFW_MOD_SHIFT) ? int32_t(std::lround(t)) : int32_t(std::lround(t / grid)) * grid, 0, end()); }
	/// A point of `work` there; its place.
	int point(Rect r, Vec p) {
		const int32_t t = onGrid(tOf(p.x));
		const float v = vOf(workT, r, p.y);
		auto& ev = work.ev;
		auto it = std::lower_bound(ev.begin(), ev.end(), t, [](const arr::Ev& e, int32_t x) { return e.t < x; });
		if (it != ev.end() && it->t == t) return it->v = v, int(it - ev.begin());
		int8_t bend = workT.set.steps > 0 ? arr::kHold : 0;
		if (it != ev.begin() && !bend) {
			arr::Ev& was = *std::prev(it);
			if (it == ev.end()) was.bend = was.bend == arr::kHold ? 0 : was.bend;  // the last one held: it goes there now
			else if (was.v >= 0.f && was.bend == arr::kHold) bend = arr::kHold;    // a step cut in two
		}
		// insert can reallocate. Never subtract an iterator evaluated before it.
		const int index = int(it - ev.begin());
		ev.insert(it, {t, v, bend});
		return index;
	}
	void start(Song& s) { if (s.empty()) s.bar = core::meter::ticksPerBar(), s.len = 8 * s.bar; }
	void commit() {
		edit([&](Song& s) {
			start(s);
			Lane& l = s.lane(work);
			l.ev = work.ev, l.tidy();
		});
	}
	/// The mouse on a curve of the song. False: it does something else there.
	bool grabbed(int k, Vec p, bool in) {
		if (drawing) {
			if (in || mod(GLFW_MOD_ALT)) return false;
			begin(tracks[k]), drag = DRAW, drawnT = tOf(p.x), drawnV = vOf(workT, rowOf(k), p.y);
			return drawn(k, p), true;
		}
		const Near n = nearOf(k, p);
		if (n.point < 0 && !n.line) return false;
		begin(tracks[k]);
		const auto& ev = work.ev;
		if (mod(GLFW_MOD_ALT) && n.seg >= 0 && n.seg + 1 < int(ev.size()) && ev[n.seg].v >= 0.f && ev[n.seg + 1].v >= 0.f) {
			grab = n.seg, drag = BEND, bent = ev[grab].bend == arr::kHold ? 0.f : ev[grab].bend;
			hit = n;
			return true;
		}
		added = n.point < 0, grab = added ? point(rowOf(k), p) : n.point;
		off = Vec(xOf(work.ev[grab].t), yOf(workT, rowOf(k), work.ev[grab].v)).minus(p);
		drag = POINT, hit.point = hit.seg = grab;
		return true;
	}
	/// From where the mouse was to where it is: a value held on each step of the grid.
	void drawn(int k, Vec p) {
		const double most = end() - 1, t = std::max(0.0, std::min(tOf(p.x), most));
		const float v = vOf(workT, rowOf(k), p.y);
		const int a = int(std::max(0.0, std::min(drawnT, most)) / grid), b = int(t / grid);
		for (int i = std::min(a, b); i <= std::max(a, b); i++) {
			float x = a == b ? v : drawnV + (v - drawnV) * float(i - a) / float(b - a);
			if (workT.set.steps > 0) x = std::round(x * workT.set.steps) / workT.set.steps;
			if (i != a || a == b) work.write(i * grid, std::min(end(), (i + 1) * grid), {{0, x, arr::kHold}});
		}
		drawnT = t, drawnV = v;
	}
	void pulled() {
		const int k = rowOf(workT);
		if (k < 0) return;
		const Rect r = rowOf(k);
		if (drag == DRAW) return drawn(k, at);
		auto& ev = work.ev;
		if (grab < 0 || grab + (drag == BEND) >= int(ev.size())) return;
		arr::Ev& e = ev[grab];
		if (drag == BEND) {
			const float up = ev[grab + 1].v >= e.v ? 1.f : -1.f;
			e.bend = int8_t(math::clamp(bent + (at.y - pressed.y) * up * 1.5f, -100.f, 100.f));
			return;
		}
		const Vec p = at.plus(off);
		e.v = vOf(workT, r, p.y);
		if (!added && std::fabs(at.x - pressed.x) < 5.f) return;
		const int32_t lo = grab > 0 ? ev[grab - 1].t + 1 : 0, hi = grab + 1 < int(ev.size()) ? ev[grab + 1].t - 1 : end();
		if (hi >= lo) e.t = math::clamp(onGrid(tOf(p.x)), lo, hi);
	}
	void removePoint(const Track& t, int i) {
		begin(t);
		if (i < 0 || i >= int(work.ev.size())) return;
		work.ev.erase(work.ev.begin() + i), commit();
	}
	void shape(const Track& t, int i, int8_t bend) {
		begin(t);
		if (i >= 0 && i < int(work.ev.size())) work.ev[i].bend = bend, commit();
	}
	void ramp(const Track& t, bool up) {
		if (!need()) return;
		edit([&](Song& s) {
			start(s);
			Lane& l = s.lane(t.bare());
			float v = l.at(selA);
			if (v < 0.f) v = nowOf(t);
			const float to = up ? t.hi : t.lo;
			if (v < 0.f || std::fabs(v - to) < 0.05f * (t.hi - t.lo)) v = up ? t.lo : t.hi;
			l.write(selA, selB, {{0, v, 0}, {std::max(1, selB - selA - 1), to, arr::kHold}});
		});
	}
	void fewer(const Track& t) {
		if (!need()) return;
		edit([&](Song& s) {
			Lane& l = s.lane(t.bare());
			Lane part;
			for (int32_t k = 0; k < selB - selA; k += t.set.steps ? 1 : 2) part.push(k, l.at(selA + k));
			if (t.set.steps) return;
			part.smooth(0, 0.02f * (t.hi - t.lo));
			if (!part.ev.empty()) l.write(selA, selB, part.ev);
		});
	}
	/// What Record or Automation wrote on the Push for that setting, over the zone or the whole song.
	void loopHere(const Track& t) {
		auto g = std::make_unique<core::AutoLane>();
		if (!t.inst || !t.inst->appLane(t.set.key, *g)) return say("The Push has no loop on this setting", true);
		Lane one;
		for (int32_t k = 0; k < g->length; k += t.set.steps ? 1 : 2) one.push(k, g->valueAt(k));
		if (!t.set.steps) one.smooth(0, 0.004f);
		const int32_t a = selOn ? selA : 0;
		edit([&](Song& s) {
			start(s);
			const int32_t b = selOn ? selB : s.ceilBar(s.len);
			std::vector<arr::Ev> in;
			for (int32_t from = 0; from < b - a; from += g->length) {
				for (const arr::Ev& e : one.ev) in.push_back({from + e.t, e.v, e.bend});
				if (g->mode == core::AutoLane::Once) break;
			}
			s.lane(t.bare()).write(a, b, in);
		});
	}
	void addCurve(const Lane& like, bool steps, float now) {
		folded.erase(like.id);
		if (like.kind == arr::LEVEL) levels.insert(like.id);
		if (like.kind == arr::MACRO) macros.insert(like.id);
		if (A().song.find(like.kind, like.id, like.key, like.how)) return;
		edit([&](Song& s) {
			start(s);
			s.lane(like).ev = {{0, now >= 0.f ? now : 0.5f, steps ? arr::kHold : int8_t(0)}};
		});
	}
	void addMenu(ui::Menu* m, const Track& q) {
		m->addChild(createSubmenuItem("Add a curve", "", [this, q](ui::Menu* s) {
			if (q.what != Track::MACHINE && q.what != Track::CURVE) {
				if (H().core)
					for (int k = 0; k < appcore::kMacros; k++) {
						const appcore::Macro c = appcore::macro(H().core->m, k);
						s->addChild(createMenuItem(c.name, string::f("%.0f %%", c.value * 100.f), [this, k, v = c.value] { addCurve(Lane{arr::MACRO, k, "", {}, -1, 0, ""}, false, v); }));
					}
				return;
			}
			const std::string owner = q.what == Track::MACHINE ? q.name : q.owner;
			Instrument* inst = q.inst;
			auto add = [=](ui::Menu* to, const appeng::Setting& c) {
				const Lane like{arr::CONTROL, q.id, owner, {}, c.key, c.how, c.name};
				const float now = appeng::settingNow(inst, c.how, c.key);
				const bool there = A().song.find(arr::CONTROL, q.id, c.key, c.how);
				to->addChild(createMenuItem(c.name, there ? CHECKMARK_STRING : appeng::settingSays(inst, c, now), [=] { addCurve(like, c.steps > 0, now); }));
			};
			if (inst) {
				if (A().turned.module == q.id)
					if (const appeng::Setting c = appeng::settingOf(inst, A().turned.how, A().turned.key)) {
						s->addChild(createMenuLabel("The last one turned"));
						add(s, c), s->addChild(new ui::MenuSeparator);
					}
				// a page of the panel a submenu; the pages of a sound, of a track together when there are many
				struct Page { std::string top, name; std::vector<appeng::Setting> v; };
				std::vector<Page> pages;
				for (const appeng::Setting& c : appeng::settingsOf(inst)) {
					size_t k = 0;
					while (k < pages.size() && pages[k].name != c.where) k++;
					if (k == pages.size()) pages.push_back({c.where.substr(0, c.where.find(" · ")), c.where, {}});
					pages[k].v.push_back(c);
				}
				auto page = [=](ui::Menu* to, const Page& p) { to->addChild(createSubmenuItem(p.name, "", [=](ui::Menu* g) { for (const appeng::Setting& c : p.v) add(g, c); })); };
				if (pages.size() <= 24) for (const Page& p : pages) page(s, p);
				else {
					std::vector<std::string> tops;
					for (const Page& p : pages) if (std::find(tops.begin(), tops.end(), p.top) == tops.end()) tops.push_back(p.top);
					for (const std::string& top : tops) {
						std::vector<Page> in;
						for (const Page& p : pages) if (p.top == top) in.push_back(p);
						if (in.size() == 1) page(s, in[0]);
						else s->addChild(createSubmenuItem(top, "", [=](ui::Menu* g) { for (const Page& p : in) page(g, p); }));
					}
				}
				s->addChild(new ui::MenuSeparator);
			}
			Item* i = H().find(q.id);
			if (const int level = !i ? -1 : i->core ? appcore::coreParams().master : i->ch.level; H().core && level >= 0) {
				const float v = H().core->m->params[level].getValue();
				s->addChild(createMenuItem("Level", string::f("%.0f %%", v * 100.f), [this, q, owner, v] { addCurve(Lane{arr::LEVEL, q.id, owner, {}, -1, 0, ""}, false, v); }));
			}
		}));
	}
	void curveMenu(ui::Menu* m, const Track q) {
		const Lane* l = song().find(q.main(), q.id, q.set.key, q.set.how);
		const int n = l ? int(l->ev.size()) : 0, p = hit.point, g = hit.seg;
		if (p >= 0 && p < n) m->addChild(createMenuItem("Remove this point", says(q, l->ev[p].v), [=] { removePoint(q, p); }));
		if (g >= 0 && g + 1 < n && l->ev[g].v >= 0.f && l->ev[g + 1].v >= 0.f) {
			const int8_t now = l->ev[g].bend;
			m->addChild(createSubmenuItem("To the next point", "", [=](ui::Menu* s) {
				const struct { const char* name; int8_t bend; bool on; } ways[] = {{"Straight", 0, now == 0}, {"Slow, then fast", 45, now > 0}, {"Fast, then slow", -45, now < 0 && now != arr::kHold}, {"Held, then a jump", arr::kHold, now == arr::kHold}};
				for (const auto& w : ways) s->addChild(createMenuItem(w.name, CHECKMARK(w.on), [=, bend = w.bend] { shape(q, g, bend); }));
			}));
		}
		m->addChild(createMenuItem("Rise over the zone", "", [=] { ramp(q, true); }, !selOn));
		m->addChild(createMenuItem("Fall over the zone", "", [=] { ramp(q, false); }, !selOn));
		const float v = nowOf(q);
		m->addChild(createMenuItem("The value now, held", says(q, v), [=] { edit([&](Song& s) { start(s), s.lane(q.bare()).write(selA, selB, {{0, v, arr::kHold}}); }); }, !selOn || v < 0.f));
		m->addChild(createMenuItem("Fewer points", "", [=] { fewer(q); }, !selOn || !n));
		if (q.what == Track::CURVE && q.kind == arr::CONTROL && q.inst) {
			auto loop = std::make_unique<core::AutoLane>();
			if (q.inst->appLane(q.set.key, *loop)) m->addChild(createMenuItem("Copy the Push loop here", string::f("%d ticks", int(loop->length)), [=] { loopHere(q); }));
		}
		m->addChild(createMenuItem(drawing ? "Points and lines" : "Draw step by step", "", [=] { drawing = !drawing; }));
		if (n) m->addChild(createMenuItem("Remove this curve", "", [=] {
			levels.erase(q.id);
			if (q.what == Track::MACRO) macros.erase(q.id);
			edit([&](Song& s) { s.lane(q.bare()).ev.clear(); });
		}));
	}

	// --- the audio tracks
	static bool file(const std::string& path) {
		const std::string e = string::lowercase(system::getExtension(path));
		return e == ".wav" || e == ".aif" || e == ".aiff";
	}
	static double tempoAt(const Song& s, int32_t t) {
		const Lane* l = s.find(arr::TEMPO, -1);
		const float v = l ? l->at(t) : 0.f;
		return v > 1.f ? v : std::max(1.f, T().bpm.load());
	}
	/// How long the file is at that tempo: whole beats when it nearly is.
	static int32_t ticksOf(const appeng::Sound& s, double bpm) {
		const double b = s.seconds() * bpm / 60.0, whole = std::round(b);
		return whole >= 1.0 && std::fabs(b - whole) < 0.06 ? int32_t(whole) * arr::kBeat : std::max(1, int32_t(std::ceil(b * arr::kBeat)));
	}
	/// The file's own tempo, `song` when it is not known. Found and not said by its name: twice or half as fast is the same to an ear.
	static double tempoOf(const appeng::Sound& s, const std::string& f, double song) {
		double b = s.bpm;
		if (!(b > 0.0)) return song;
		if (breakcut::bpmOfName(system::getStem(f).c_str()) > 0.f) return b;
		while (b > song * 1.45) b /= 2.0;
		while (b < song * 0.7) b *= 2.0;
		return b;
	}
	/// The same sound under another tempo of its file: the bars it covers change, not what is heard of it.
	static void retime(arr::AudioClip& c, double bpm) {
		bpm = std::max(20.0, std::min(bpm, 999.0));
		const double q = bpm / c.bpm;
		auto x = [&](int32_t v) { return int32_t(std::lround(v * q)); };
		c.in = x(c.in), c.loop = c.loop > 0 ? std::max(1, x(c.loop)) : 0, c.len = std::max(1, x(c.len)), c.fadeIn = std::min(c.len, x(c.fadeIn)), c.fadeOut = std::min(c.len - c.fadeIn, x(c.fadeOut));
		c.bpm = bpm;
	}
	int newTrack(Song& s) {
		start(s);
		const int k = s.audio.add("");
		engine::Module* core = H().core ? H().core->m : nullptr;
		if (k < 0) return k;
		const int c = s.audio.tracks[k].channel = W().freeChannel(s, core);
		if (!appcore::channelFree(core, c)) return k;
		const appcore::Channel ch = appcore::channelAt(c);  // as the last machine left it: at zero, or muted
		if (core->params[ch.level].getValue() < 0.01f) APP->engine->setParamValue(core, ch.level, 0.7f);
		if (core->params[ch.mute].getValue() > 0.5f) APP->engine->setParamValue(core, ch.mute, 0.f);
		return k;
	}
	void addTrack() {
		int k = -1;
		edit([&](Song& s) { k = newTrack(s); });
		if (k < 0) return say("There are eight audio tracks already", true);
		look();
		float y = 0.f;  // on the screen
		for (const Track& t : tracks) {
			y += t.h + 4.f;
			if (t.what == Track::AUDIO && t.id == k) down = std::max(down, y - lane().size.y);
		}
		say(string::f("%s on channel %d of the mixer: drop a WAV on it, or press its red dot to record", A().song.audio.tracks[k].name.c_str(), A().song.audio.tracks[k].channel + 1));
	}
	/// Files, one after the other from `t` on; track -1: a new one.
	void lay(int track, int32_t t, std::vector<std::string> files) {
		files.erase(std::remove_if(files.begin(), files.end(), [](const std::string& f) { return !file(f); }), files.end());
		if (files.empty()) return say("Not a WAV or AIFF file", true);
		if (tab != Arr::SONG) tab = Arr::SONG, selOn = false, down = 0.f;
		for (std::string& f : files) f = system::getAbsolute(f), W().sound(f);
		say("Reading " + system::getFilename(files[0]) + "…");
		drops.push_back({track, t, std::move(files)});
	}
	void laid() {
		for (size_t k = 0; k < drops.size(); k++) {
			bool reads = false;
			for (const std::string& f : drops[k].files) reads |= W().sound(f)->state.load() == appeng::Sound::LOADING;
			if (reads) continue;
			const Drop d = drops[k];
			drops.erase(drops.begin() + k);
			std::string no, done;
			std::vector<std::string> ok;
			for (const std::string& f : d.files) {
				const auto s = W().sound(f);
				if (s->ready()) ok.push_back(f);
				else no = system::getFilename(f) + ": " + s->why;
			}
			if (ok.empty()) return say(no, true);
			Song& s = A().song;
			A().keep();
			start(s);
			const int track = d.track >= 0 && d.track < arr::kAudioTracks && s.audio.tracks[d.track].on ? d.track : newTrack(s);
			if (track < 0) return A().changed(), say("There are eight audio tracks already", true);
			int32_t t = d.t;
			for (const std::string& f : ok) {
				const auto q = W().sound(f);
				arr::AudioClip c;
				c.track = track, c.t = t, c.file = f, c.bpm = tempoOf(*q, f, tempoAt(s, t));
				c.len = ticksOf(*q, c.bpm);
				s.put(c), t = s.ceilBar(c.end());
				done = string::f("%s: %s", system::getFilename(f).c_str(), q->bpm > 0.f ? string::f("%.4g bpm, it follows the song", c.bpm).c_str() : "no tempo found, it plays as it is at this one");
			}
			A().changed();
			look();
			say(no.empty() ? done : no, !no.empty());
			return;
		}
	}
	/// One piece changed: an Undo of its own.
	void change(const arr::AudioClip& c, const std::function<void(arr::AudioClip&)>& f) {
		edit([&](Song& s) {
			auto& v = s.audio.clips;
			auto it = std::find(v.begin(), v.end(), c);
			if (it == v.end()) return;
			v.erase(it);
			arr::AudioClip q = c;
			f(q), s.put(q);
			if (selOn && selA == c.t && selB == c.end()) selA = q.t, selB = q.end();
		});
	}
	/// As change(), but it does not eat into the piece that follows.
	void retimed(const arr::AudioClip& c, double bpm, bool follow) {
		change(c, [&](arr::AudioClip& q) {
			retime(q, bpm), q.follow = follow;
			for (const arr::AudioClip& o : A().song.audio.clips) if (o.track == q.track && o.t > c.t) q.len = std::min(q.len, o.t - q.t);
			q.fadeIn = std::min(q.fadeIn, q.len), q.fadeOut = std::min(q.fadeOut, q.len - q.fadeIn);
		});
	}
	void split(int32_t t) {
		arr::AudioLanes& a = A().song.audio;
		bool any = false;
		for (const Track& q : sel) if (const arr::AudioClip* c = q.what == Track::AUDIO && edits() ? a.at(int(q.id), t) : nullptr) any |= c->t < t;
		if (!any) return say("Point at a block: it is cut under the mouse. Or click in a sound: it is cut at the white line", true);
		A().keep();
		for (const Track& q : sel) if (q.what == Track::AUDIO) a.split(int(q.id), t);
		A().changed(), selOn = false;
	}
	/// The mouse on an end or a corner of a piece. False: on the piece itself, or beside.
	bool grabbedPiece(int k, Vec p) {
		const arr::AudioClip* c = song().audio.at(int(tracks[k].id), int32_t(std::max(0.0, tOf(p.x))));
		if (!c) return false;
		const float a = xOf(c->t), b = xOf(c->end());
		if (b - a < 20.f) return false;
		if (p.y < rowOf(k).pos.y + 14.f && b - a > 40.f && std::fabs(p.x - 5.f - xOf(c->t + c->fadeIn)) < 7.f) drag = FADE_A;
		else if (p.y < rowOf(k).pos.y + 14.f && b - a > 40.f && std::fabs(p.x + 5.f - xOf(c->end() - c->fadeOut)) < 7.f) drag = FADE_B;
		else if (p.x - a < 7.f) drag = EDGE_A;
		else if (b - p.x < 7.f) drag = EDGE_B;
		else return false;
		was = now = *c;
		select(c->t, c->end(), {tracks[k]});
		return true;
	}
	void pulledPiece() {
		const int32_t step = mod(GLFW_MOD_SHIFT) ? 1 : grid;
		const double by = tOf(at.x) - grabT;
		const int32_t t = std::max(0, int32_t(std::lround(((drag == EDGE_A ? was.t : was.end()) + by) / step)) * step);
		arr::AudioClip& c = now;
		c = was;
		if (drag == EDGE_A) {
			const int32_t x = math::clamp(t, c.loop > 0 ? 0 : std::max(0, c.t - c.in), c.end() - 3), less = x - c.t;
			c.t = x, c.len -= less, c.in += less;
			if (c.loop > 0) c.in = (c.in % c.loop + c.loop) % c.loop;
		}
		else if (drag == EDGE_B) {
			c.len = std::max(3, t - c.t);
			const auto s = W().sound(c.file);
			if (const int32_t n = s->ready() ? ticksOf(*s, c.bpm) : 0; !c.loop && n > 0 && c.in + c.len > n) c.loop = n;  // past its end: it turns
		}
		else if (drag == FADE_A) c.fadeIn = math::clamp(c.fadeIn + int32_t(std::lround(by)), 0, c.len - c.fadeOut);
		else c.fadeOut = math::clamp(c.fadeOut - int32_t(std::lround(by)), 0, c.len - c.fadeIn);
		if (c.fadeIn < 2) c.fadeIn = 0;
		if (c.fadeOut < 2) c.fadeOut = 0;
		c.fadeIn = std::min(c.fadeIn, c.len), c.fadeOut = std::min(c.fadeOut, c.len - c.fadeIn);
	}
	/// One piece alone is moved: it may go to another audio track.
	bool alone() const { return sel.size() == 1 && sel[0].what == Track::AUDIO; }
	void movedPieces(int32_t to, bool keep) {
		const int a = int(sel[0].id), b = dragRow >= 0 && dragRow < int(tracks.size()) && tracks[dragRow].what == Track::AUDIO ? int(tracks[dragRow].id) : a;
		const int32_t n = selB - selA;
		edit([&](Song& s) {
			auto in = s.audio.copy(selA, selB, [&](int k) { return k == a; });
			if (!keep) s.audio.erase(selA, selB, [&](int k) { return k == a; });
			for (arr::AudioClip& c : in) c.t += to, c.track = b, s.put(c);
		});
		select(to, to + n, {b == a ? sel[0] : tracks[dragRow]});
	}
	void recordPressed() {
		const auto r = W().recording();
		if (r == appeng::AudioTracks::WAITING) return A().stop();
		if (r == appeng::AudioTracks::ROLLING) return W().punchOut(), say("It stops on the next bar line. Stop: at once");
		if (r != appeng::AudioTracks::NO) return;
		if (exporting()) return;
		int one = -1, n = 0;
		for (int k = 0; k < arr::kAudioTracks; k++) if (A().song.audio.tracks[k].on) one = k, n++;
		if (n == 1) W().armed = 1u << one;  // the only one there is
		const std::string no = A().record(place, H().audio ? H().audio->getNumInputs() : 0, H().audio ? H().audio->roundTrip() : 0);
		if (!no.empty()) return say(no, true);
		follow = true;
		say(T().running.load() ? "It records from the next bar line on" : "Recording");
	}
	void arm(int k) {
		W().armed ^= 1u << k;
		if (((W().armed >> k) & 1u) && (!H().audio || H().audio->getNumInputs() <= 0)) say("This sound card has no input: choose another one in SETTINGS", true);
	}
	void channelMenu(ui::Menu* m, int k) {
		m->addChild(createMenuLabel("It goes to this channel of the mixer, over what is there"));
		for (int c = 0; c < 16; c++) {
			std::string who;
			for (const Item& i : H().items) if (!i.core && i.ch.index == c) who += (who.empty() ? "" : ", ") + i.name;
			for (int q = 0; q < arr::kAudioTracks; q++) if (const arr::AudioTrack& t = A().song.audio.tracks[q]; q != k && t.on && t.channel == c) who += (who.empty() ? "" : ", ") + t.name;
			m->addChild(createMenuItem(string::f("Channel %d", c + 1) + (A().song.audio.tracks[k].channel == c ? "  " CHECKMARK_STRING : ""), who, [=] { edit([&](Song& s) { s.audio.tracks[k].channel = c; }); }));
		}
	}
	void inputMenu(ui::Menu* m, int k) {
		const int n = H().audio ? std::min(8, H().audio->getNumInputs()) : 0;
		const arr::AudioTrack t = A().song.audio.tracks[k];
		if (!n) m->addChild(createMenuLabel("This sound card has no input: choose another one in SETTINGS"));
		auto set = [=](int in, bool two) { edit([&](Song& s) { s.audio.tracks[k].input = in, s.audio.tracks[k].stereo = two; }); };
		for (int i = 0; i < n; i++) m->addChild(createMenuItem(string::f("Input %d", i + 1), CHECKMARK(t.input == i && !t.stereo), [=] { set(i, false); }));
		for (int i = 0; i + 1 < n; i += 2) m->addChild(createMenuItem(string::f("Inputs %d and %d, stereo", i + 1, i + 2), CHECKMARK(t.input == i && t.stereo), [=] { set(i, true); }));
		m->addChild(new ui::MenuSeparator);
		m->addChild(createMenuItem("Hear it while its dot is red", CHECKMARK((W().hear >> k) & 1u), [k] { W().hear ^= 1u << k; }));
		m->addChild(createSubmenuItem("What is recorded comes", string::f("%+.1f ms", 1000.0 * W().trim.load() / std::max(8000.f, APP->engine->getSampleRate())), [](ui::Menu* s) {
			s->addChild(createMenuLabel("The card's own delay is taken out already. Still late: earlier"));
			const float rate = std::max(8000.f, APP->engine->getSampleRate());
			for (const float ms : {10.f, 1.f, -1.f, -10.f}) s->addChild(createMenuItem(string::f("%.0f ms %s", std::fabs(ms), ms > 0.f ? "earlier" : "later"), "", [=] { W().trim = math::clamp(W().trim.load() + int(std::lround(ms * 0.001f * rate)), -20000, 20000); }));
			s->addChild(createMenuItem("As the card says", "", [] { W().trim = 0; }));
		}));
	}
	static ui::TextField* fieldIn(ui::Menu* m, const std::string& now, std::function<void(std::string)> done) {
		auto* f = new Field;
		f->box.size = Vec(180, 28), f->text = now;
		f->enter = [f, done = std::move(done)] {
			const std::string s = string::trim(f->text);
			if (auto* o = f->getAncestorOfType<ui::MenuOverlay>()) o->requestDelete();
			if (!s.empty()) done(s);
		};
		m->addChild(f);
		APP->event->setSelectedWidget(f), f->selectAll();
		return f;
	}
	void gainMenu(ui::Menu* m, float now, std::function<void(float)> set) {
		for (const float db : {12.f, 9.f, 6.f, 3.f, 0.f, -3.f, -6.f, -9.f, -12.f, -18.f, -24.f}) m->addChild(createMenuItem(string::f("%+.0f dB", db), CHECKMARK(std::fabs(now - db) < 0.05f), [=] { set(db); }));
	}
	static std::string askFile() {
		osdialog_filters* f = osdialog_filters_parse("WAV or AIFF:wav,WAV,aif,aiff");
		char* p = osdialog_file(OSDIALOG_OPEN, H().recordings().c_str(), nullptr, f);
		osdialog_filters_free(f);
		const std::string s = p ? p : "";
		std::free(p);
		return s;
	}
	void audioMenu(ui::Menu* m, const Track q, int32_t t) {
		const int k = int(q.id);
		const arr::AudioTrack track = A().song.audio.tracks[k];
		if (const arr::AudioClip* p = t >= 0 ? A().song.audio.at(k, t) : nullptr) {
			const arr::AudioClip c = *p;
			const auto s = W().sound(c.file);
			m->addChild(createMenuLabel(system::getFilename(c.file)));
			const int32_t cutAt = math::clamp(int32_t(std::lround(double(t) / grid)) * grid, c.t, c.end());
			m->addChild(createMenuItem("Cut it in two here", "Ctrl+E: at the white line", [=] { select(c.t, c.end(), {q}), split(cutAt); }, cutAt <= c.t || cutAt >= c.end()));
			m->addChild(createMenuItem("Follow the tempo", CHECKMARK(c.follow), [=] {
				if (c.follow) retimed(c, tempoAt(A().song, c.t), false);
				else retimed(c, tempoOf(*s, c.file, c.bpm), true);
			}));
			if (c.follow)
				m->addChild(createSubmenuItem("The file's tempo", string::f("%.5g bpm", c.bpm), [=](ui::Menu* g) {
					g->addChild(createMenuLabel("Another one: type it, then Enter"));
					fieldIn(g, string::f("%.5g", c.bpm), [=](std::string v) { if (const double b = std::atof(v.c_str()); b >= 20.0 && b <= 999.0) retimed(c, b, true); else say("A tempo from 20 to 999", true); });
					if (s->bpm > 0.f) g->addChild(createMenuItem("As found in the file", string::f("%.5g", s->bpm), [=] { retimed(c, s->bpm, true); }));
					g->addChild(createMenuItem("Twice as fast", string::f("%.5g", c.bpm * 2.0), [=] { retimed(c, c.bpm * 2.0, true); }));
					g->addChild(createMenuItem("Half as fast", string::f("%.5g", c.bpm / 2.0), [=] { retimed(c, c.bpm / 2.0, true); }));
					g->addChild(createMenuItem("The song's, here", string::f("%.5g", tempoAt(A().song, c.t)), [=] { retimed(c, tempoAt(A().song, c.t), true); }));
					if (!s->ready()) return;
					g->addChild(new ui::MenuSeparator);
					g->addChild(createMenuLabel("The whole file lasts"));
					for (const int n : {1, 2, 4, 8, 16, 32})
						if (const double b = n * double(A().song.bar) / arr::kBeat * 60.0 / s->seconds(); b >= 40.0 && b <= 260.0) g->addChild(createMenuItem(string::f("%d bar%s", n, n > 1 ? "s" : ""), string::f("%.5g bpm", b), [=] { retimed(c, b, true); }));
				}));
			m->addChild(createMenuItem("Loop", CHECKMARK(c.loop > 0), [=] {
				change(c, [&](arr::AudioClip& x) {
					const int32_t n = s->ready() ? ticksOf(*s, c.bpm) : c.len;
					if (!x.loop) return void(x.loop = n);
					x.loop = 0, x.in = std::min(x.in, n - 1), x.len = std::min(x.len, n - x.in);
				});
			}));
			m->addChild(createSubmenuItem("Gain", string::f("%+.0f dB", c.gain), [=](ui::Menu* g) { gainMenu(g, c.gain, [=](float v) { change(c, [&](arr::AudioClip& x) { x.gain = v; }); }); }));
			m->addChild(createMenuItem("Muted", CHECKMARK(c.muted), [=] { change(c, [](arr::AudioClip& x) { x.muted = !x.muted; }); }));
			if (c.fadeIn || c.fadeOut) m->addChild(createMenuItem("No fades", "", [=] { change(c, [](arr::AudioClip& x) { x.fadeIn = x.fadeOut = 0; }); }));
			m->addChild(createMenuItem("Another file in its place…", "", [=] {
				const std::string f = askFile();
				if (!f.empty()) change(c, [&](arr::AudioClip& x) { x.file = system::getAbsolute(f); });
			}));
			m->addChild(new ui::MenuSeparator);
		}
		m->addChild(createMenuLabel(track.name));
		m->addChild(createMenuItem("Put a file here…", "or drop it", [=] {
			const std::string f = askFile();
			if (!f.empty()) lay(k, t < 0 ? place : snap(t, false), {f});
		}));
		m->addChild(createSubmenuItem("Channel", string::f("%d", track.channel + 1), [=](ui::Menu* g) { channelMenu(g, k); }));
		m->addChild(createSubmenuItem("Records", string::f("input %d", track.input + 1) + (track.stereo ? string::f(" and %d", track.input + 2) : ""), [=](ui::Menu* g) { inputMenu(g, k); }));
		m->addChild(createSubmenuItem("Gain of the track", string::f("%+.0f dB", track.gain), [=](ui::Menu* g) { gainMenu(g, track.gain, [=](float v) { edit([&](Song& s) { s.audio.tracks[k].gain = v; }); }); }));
		m->addChild(createSubmenuItem("Name", track.name, [=](ui::Menu* g) { fieldIn(g, track.name, [=](std::string v) {
			size_t n = std::min<size_t>(v.size(), 40);
			while (n < v.size() && n > 0 && (v[n] & 0xC0) == 0x80) n--;  // not in the middle of a letter
			edit([&](Song& s) { s.audio.tracks[k].name = v.substr(0, n); });
		}); }));
		m->addChild(createMenuItem("Remove this track", "", [=] { W().armed &= ~(1u << k), selOn = false, edit([&](Song& s) { s.audio.remove(k); }); }));
	}
	void onPathDrop(const PathDropEvent& e) override {
		e.consume(this);
		if (exporting()) return;
		const Rect r = lane();
		const int k = edits() ? trackAt(e.pos.y) : -1;
		lay(k >= 0 && tracks[k].what == Track::AUDIO ? int(tracks[k].id) : -1, e.pos.x >= r.pos.x && edits() ? snap(tOf(e.pos.x), false) : edits() ? place : 0, e.paths);
	}

	// --- what is asked
	void say(const std::string& s, bool bad = false) { H().notice(s, bad); }
	void go(int32_t t) {
		const std::string no = A().play(tab, t, 0, tab == Arr::SONG);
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
	/// Bars of what was played, into the song at `at`, over what is there; `at` < 0: after its end. Where they went, -1: they did not.
	int32_t putPassage(int32_t a, int32_t b, int32_t at) {
		const Song& t = A().take.s;
		b = std::min(b, t.ceilBar(t.len));
		if (t.empty() || b <= a) return say("Nothing kept yet: press play and perform", true), -1;
		if (!A().song.empty() && A().song.bar != t.bar) return say("This passage does not have the song's time signature", true), -1;
		const arr::Clip c = t.copy(a, b, [](const Lane&) { return true; });
		A().keep();
		Song& s = A().song;
		if (s.empty()) {
			Song none;
			none.bar = t.bar, none.audio = s.audio, s = none;
		}
		const int32_t from = at < 0 ? s.ceilBar(s.len) : s.floorBar(at);
		s.paste(from, c);
		std::vector<Track> v;
		for (const Track& q : tracks) if (q.blocks()) v.push_back(q);
		apart(s, v, {from, from + c.len}), A().changed();
		say(string::f("%d bars in the song, at bar %d", c.len / s.bar, from / s.bar + 1));
		return from;
	}
	void toPiece() {
		const Song& t = A().take.s;
		const bool zone = tab == Arr::TAKE && selOn;
		const int32_t from = putPassage(zone ? selA : 0, zone ? selB : t.ceilBar(t.len), -1);
		if (from < 0) return;
		tab = Arr::SONG, place = from, selOn = false, follow = false;
		show(0, A().song.len);
	}

	// --- the band: what was just played, over the song
	/// The last bars, whole ones.
	void lastBars(int n) {
		const Song& t = A().take.s;
		bandB = A().take.on ? t.floorBar(t.len) : t.ceilBar(t.len), bandA = n > 0 ? std::max(0, bandB - n * t.bar) : 0;
		if (bandB <= bandA) say("Nothing kept yet: press play and perform", true);
	}
	bool banded() const { return bandB > bandA; }
	int32_t bandT(float x) const {
		const Song& t = A().take.s;
		return int32_t(math::clamp((x - band.pos.x) / std::max(1.f, band.size.x), 0.f, 1.f) * float(t.ceilBar(t.len)));
	}
	float bandX(double t) const { return band.pos.x + float(t / std::max(1, A().take.s.ceilBar(A().take.s.len))) * band.size.x; }
	/// The oldest bars went: the passage chosen goes with what it holds.
	void bandStep() {
		const arr::Take& t = A().take;
		// A drag started against the old window must not drop a different passage.
		if ((t.serial != bandSerial || t.gone != bandGone) &&
		    (drag == BAND || (drag == CARRY && held.carry.what == Carry::PASSAGE) ||
		     (tab == Arr::TAKE && (drag == RECT || drag == RULER))))
			drag = NONE, held = Zone();
		if (t.serial != bandSerial) bandSerial = t.serial, bandGone = 0, bandA = bandB = 0;
		if (const int32_t n = t.gone - bandGone) bandA = std::max(0, bandA - n), bandB = std::max(0, bandB - n);
		bandGone = t.gone, bandB = std::min(bandB, t.s.ceilBar(t.s.len));
	}
	void listen() {
		if (A().playing()) return A().stop();
		if (!banded()) lastBars(8);
		if (!banded()) return;
		const std::string no = A().play(Arr::TAKE, bandA, bandB);
		if (!no.empty()) say(no, true);
	}
	void openPassage() {
		const int32_t a = bandA, b = bandB;
		tab = Arr::TAKE, down = 0.f, follow = false;
		look();
		if (b > a) select(a, b, tracks), show(a, b), place = a;
		else selOn = false, show(0, song().len);
	}

	// --- a passage of the song, played over
	void overPressed() {
		if (again.phase == 1) return A().stop();
		if (again.phase || exporting()) return;
		const Song& s = A().song;
		if (s.empty()) return say("The song is empty: lay a block, or put what you played in it", true);
		const int32_t a = s.floorBar(selOn ? selA : place), b = selOn ? s.ceilBar(selB) : s.ceilBar(s.len);
		if (b <= a) return say("First choose a zone, or put the white line where it starts", true);
		A().keeping(true);
		const std::string no = A().play(Arr::SONG, a, b);
		if (!no.empty()) return say(no, true);
		again = {1, 0, a, b, -1, 0}, follow = true;
		say(string::f("Bars %d to %d: what your hands change replaces what the song says there", a / s.bar + 1, b / s.bar));
	}
	void overStep() {
		if (again.phase == 1) {
			if (A().playing()) {
				if (A().source() != Arr::SONG) again.phase = 0;
				else if (!A().waiting()) again.last = A().pos(), again.off = T().tick.load() - again.last;
			}
			else if (again.last < 0) again.phase = ++again.wait > 40 ? 0 : 1;  // the sound has not taken it yet, or it stopped before it began
			else again.phase = 2, again.wait = 0;
			return;
		}
		if (again.phase != 2 || ++again.wait < 45) return;  // what was heard comes some images later
		again.phase = 0;
		const arr::Take& t = A().take;
		const int32_t end = again.b - again.last <= 12 ? again.b : again.last, n = end - again.a;
		const int64_t raw = again.off + again.a - t.zero;
		const int32_t from = int32_t(std::floor(double(raw) / t.s.bar + 0.5)) * t.s.bar;  // the bars of both are those of the clock
		if (n < arr::kBeat || t.s.bar != A().song.bar) return;
		if (from < 0 || from + n > t.s.ceilBar(t.s.len)) return say("This passage was not kept", true);
		std::vector<Lane> in;
		for (const Lane& l : t.s.lanes) {
			Lane now = l.bare();
			now.ev = l.read(from, from + n);
			const Lane* was = A().song.find(l.kind, l.id, l.key, l.how);
			if ((was ? *was : l.bare()).other(now, again.a, n, l.kind == arr::TEMPO ? 0.6f : 0.025f)) in.push_back(std::move(now));
		}
		A().resume();
		if (in.empty()) return say("Nothing was changed: the song is as it was");
		A().keep();  // not edit(): the hand may be on another page by now
		for (const Lane& l : in) A().song.lane(l).write(again.a, end, l.ev);
		A().changed();
		say(string::f("Bars %d to %d: %d line%s of the song changed by what you played", again.a / t.s.bar + 1, (end + t.s.bar - 1) / t.s.bar, int(in.size()), in.size() > 1 ? "s" : ""));
	}

	// --- the parts of the song
	static const std::vector<std::string>& partNames() {
		static const std::vector<std::string> v = {"INTRO", "VERSE", "BUILD", "DROP", "BREAK", "CHORUS", "BRIDGE", "OUTRO"};
		return v;
	}
	static NVGcolor partColor(const std::string& s) {
		const auto& v = partNames();
		size_t k = size_t(std::find(v.begin(), v.end(), s) - v.begin());
		if (k == v.size()) for (const char c : s) k = k * 31 + uint8_t(c);
		static constexpr float hue[] = {0.55f, 0.30f, 0.12f, 0.02f, 0.62f, 0.08f, 0.45f, 0.75f};
		return nvgHSL(hue[k % 8], 0.55f, 0.55f);
	}
	/// The part of the zone, else of the white line. -1: it has no name.
	int partNow() const { return A().song.partAt(selOn ? selA : place); }
	/// The zone gets that name (what follows keeps the one it had); without a zone, from the white line to the next part.
	void namePart(const std::string& name) {
		size_t n = std::min<size_t>(name.size(), 24);
		while (n < name.size() && n > 0 && (name[n] & 0xC0) == 0x80) n--;
		edit([&](Song& s) {
			start(s);
			const int32_t a = s.floorBar(selOn ? selA : place), b = selOn ? s.ceilBar(selB) : 0;
			const int i = s.partAt(b);  // what follows the zone keeps the name it has
			if (i >= 0 && b > a && b < s.partEnd(i) && b < s.len) s.part(b, std::string(s.parts[size_t(i)].name));
			std::vector<arr::Part> in;
			for (const arr::Part& q : s.parts) if (q.t > a && q.t < b) in.push_back(q);  // inside the zone: it is one part now
			for (const arr::Part& q : in) s.part(q.t, "");
			s.part(a, name.substr(0, n));
		});
	}
	void selectPart(int i) {
		const Song& s = A().song;
		if (i < 0 || i >= int(s.parts.size())) return;
		const int32_t a = s.parts[size_t(i)].t, b = std::min(s.partEnd(i), s.ceilBar(s.len));
		select(a, b, tracks);
		if (!A().playing()) place = a;
	}
	/// The bars of the zone, on every track, before what is at `to`.
	void moveBars(int32_t a, int32_t b, int32_t to, bool keep) {
		if (b <= a || (!keep && to >= a && to <= b)) return;
		int32_t now = a;
		edit([&](Song& s) { now = s.moveBars(a, b, to, keep); });
		look(), select(now, now + b - a, tracks);
		if (!A().playing()) place = now;
	}
	/// The part one place earlier or later.
	void partBy(int by) {
		const Song& s = A().song;
		const int i = partNow(), n = int(s.parts.size());
		if (i < 0) return say("First name this part", true);
		const int32_t a = s.parts[size_t(i)].t, b = std::min(s.partEnd(i), s.ceilBar(s.len));
		if (by < 0 ? a <= 0 : i + 1 >= n) return say(by < 0 ? "It is the first one" : "It is the last one", true);
		moveBars(a, b, by < 0 ? (i > 0 ? s.parts[size_t(i) - 1].t : 0) : s.partEnd(i + 1), false);
	}
	/// What a hand did, tidied over the zone or the whole song: the changes on the lines, the curves with fewer points.
	void tidyHand(int32_t unit) {
		if (A().song.empty()) return say("The song is empty", true);
		const int32_t a = selOn ? selA : 0, b = selOn ? selB : A().song.ceilBar(A().song.len);
		edit([&](Song& s) { for (Lane& l : s.lanes) if (l.kind == arr::SCENE || (l.kind >= arr::PATTERN && l.kind <= arr::SOLO)) l.onLines(a, b, unit); });
		say(unit == A().song.bar ? "Scenes, patterns and mutes: on the bar lines" : "Scenes, patterns and mutes: on the beats");
	}
	void fewerAll() {
		if (A().song.empty()) return say("The song is empty", true);
		const int32_t a = selOn ? selA : 0, b = selOn ? selB : A().song.ceilBar(A().song.len);
		size_t was = 0, now = 0;
		edit([&](Song& s) {
			for (Lane& l : s.lanes) {
				if (l.kind != arr::TEMPO && l.kind != arr::MACRO && l.kind != arr::LEVEL && l.kind != arr::CONTROL) continue;
				if (l.kind == arr::CONTROL) {  // a list keeps its places
					const Item* i = H().find(l.id);
					auto* m = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
					if (!m || named(m, l.id, l.how, l.key).steps > 0) continue;
				}
				was += l.ev.size();
				Lane part;
				for (int32_t k = 0; k < b - a; k += 2) part.push(k, l.at(a + k));
				part.smooth(0, l.kind == arr::TEMPO ? 0.5f : 0.02f);
				if (!part.ev.empty() && part.ev.size() < l.ev.size()) l.write(a, b, part.ev);
				now += l.ev.size();
			}
		});
		say(string::f("The curves: %d points, they had %d", int(now), int(was)));
	}

	// --- a block laid from the panel
	/// The song goes on to `b`; the blocks that went to its end stop where they did.
	static void grow(Song& s, int32_t b) {
		if (s.ceilBar(b) <= s.len) return;
		for (Lane& l : s.lanes) if ((l.kind == arr::SCENE || l.kind == arr::PATTERN) && !l.ev.empty() && l.ev.back().t < s.len && l.ev.back().v >= 0.f) l.ev.push_back({s.len, l.kind == arr::PATTERN ? arr::kStop : arr::kNone});
		s.len = s.ceilBar(b);
	}
	/// A pattern of that machine, or a scene, from `a` to `b`.
	void layBlock(const Track q, int32_t a, int32_t b, int n) {
		if (A().song.empty()) {  // it takes the time signature there is
			const int32_t was = int32_t(bar()), now = core::meter::ticksPerBar();
			a = a / was * now, b = std::max(a + now, b / was * now);
		}
		edit([&](Song& s) {
			start(s), grow(s, b);
			s.paint(q.main(), q.id, q.what == Track::MACHINE ? q.name : "", a, b, float(n));
			if (q.what == Track::SCENES) s.erase(a, b, [](const Lane& l) { return l.kind == arr::PATTERN; });  // the machines follow the scene there
			apart(s, {q}, {a, b}), quiet(s, {q}, a, b);
		});
		select(a, b, {q}), aimAt(q);
		if (!A().playing()) place = A().song.floorBar(a);
	}
	/// A pattern pressed in the panel: the zone plays it; no zone on that line: a block at the white line.
	void playHere(const Track q, int n) {
		const bool zone = selOn && selected(q);
		layBlock(q, zone ? selA : place, zone ? selB : place + newBars * int32_t(bar()), n);
	}
	/// Where what the mouse holds would go: its line (-1: all of them), its bars. False: nowhere there.
	bool aims(int& k, int32_t& a, int32_t& b) {
		const Rect r = lane();
		if (drag != CARRY || !moved || at.x < r.pos.x || at.x > r.pos.x + r.size.x || at.y < kPartsY || at.y > r.pos.y + r.size.y) return false;
		a = snap(tOf(at.x), false), k = -1;
		if (held.carry.what == Carry::PASSAGE) return b = a + (bandB - bandA), b > a;
		b = a + newBars * int32_t(bar());
		for (size_t i = 0; i < tracks.size(); i++)
			if (held.carry.what == Carry::SCENE ? tracks[i].what == Track::SCENES : tracks[i].what == Track::MACHINE && tracks[i].id == held.carry.id) k = int(i);
		return k >= 0;
	}
	void dropped() {
		int k = -1;
		int32_t a = 0, b = 0;
		if (!aims(k, a, b)) return;
		if (held.carry.what != Carry::PASSAGE) return layBlock(Track(tracks[size_t(k)]), a, b, held.carry.v);
		const int32_t n = bandB - bandA, from = putPassage(bandA, bandB, a);
		if (from >= 0) look(), select(from, from + n, tracks), place = A().playing() ? place : from;
	}

	// --- the blocks of a machine and their notes
	static std::string tagOf(const Instrument* m, int n) { return m->patterns.count.load() > session::kRows ? session::sceneTag(n) : string::f("%d", n + 1); }
	static bool writes(const Track& t) { return t.what == Track::MACHINE && t.inst && t.inst->patterns.count.load() > 0 && notesCan(t.id); }
	/// A scene of its own for a block: one that holds nothing and that no block of the song plays. -1: none left.
	int freeOf(const Track& t) {
		const core::PatternLink& p = t.inst->patterns;
		uint32_t taken = p.used.load();
		if (const Lane* l = A().song.find(arr::PATTERN, t.id))
			for (const arr::Ev& e : l->ev) if (e.v >= 0.f && e.v < 32.f) taken |= 1u << int(e.v);
		for (const int n : {p.queued.load(), t.inst->appEmptyPlays() ? -1 : p.current.load()}) if (n >= 0 && n < 32) taken |= 1u << n;
		for (int k = 0; k < std::min(p.count.load(), 32); k++) if (!((taken >> k) & 1u)) return k;
		return -1;
	}
	std::string full(const Track& t) { return string::f("%s has no free scene left: its %d scenes hold something or are in the song. Nothing was changed. Below, PATTERNS: one of them again", t.name.c_str(), t.inst->patterns.count.load()); }
	/// Scene `to` made by the machine itself: a copy of `from`, or (-1) its sound and no note. `go`: then it goes there.
	static void sceneAsk(const Track& t, int from, int to, bool go) {
		core::AppLink& l = t.inst->app;
		l.askScene(from, to, go);
	}
	/// Where nothing is played on its track from `t` on: up to there.
	int32_t emptyTo(const Track& q, int32_t t) {
		if (const Lane* l = song().find(arr::PATTERN, q.id))
			for (const arr::Ev& e : l->ev) if (e.t > t && e.v >= 0.f) return e.t;
		return 100000000;
	}
	/// What is empty is silent, on a machine that can stop, unless a scene plays there: it went on with the block before.
	static void quiet(Song& s, const std::vector<Track>& v, int32_t a, int32_t b) {
		const Lane* sc = s.find(arr::SCENE, -1);
		auto scene = [&](int32_t t) { return sc && sc->at(t) >= 0.f; };
		for (const Track& q : v) {
			if (q.what != Track::MACHINE || !q.inst || !q.inst->patterns.stoppable.load()) continue;
			for (Lane& l : s.lanes) {
				if (!l.is(arr::PATTERN, q.id) || l.ev.empty()) continue;
				bool any = false;
				for (const arr::Ev& e : l.ev) any |= e.v >= 0.f;
				if (!any) { l.ev.clear(); continue; }  // no block left: the machine is left alone
				for (arr::Ev& e : l.ev) if (e.v == arr::kNone && e.t >= a && e.t <= b && !scene(e.t)) e.v = arr::kStop;
				if (l.ev.front().t > 0 && !scene(0)) l.ev.insert(l.ev.begin(), {0, arr::kStop});
				l.tidy();
			}
		}
	}
	/// Two blocks side by side stay two, the same pattern in both.
	static void apart(Song& s, const std::vector<Track>& v, std::initializer_list<int32_t> at) {
		for (const Track& q : v) if (q.blocks()) for (const int32_t t : at) s.cut(t, [&](const Lane& l) { return q.has(l); });
	}
	/// The notes of a block, under the song.
	void showBlock(const Track& q, int32_t a, int32_t b, int n) {
		shown = {q.id, n, a, b}, asks = 5, askedAt = system::getTime(), reveal = 4;
		shell::select(q.id);
		if (deckPage() != 6) shell::page(6);
	}
	/// `now`: asked by a double click, the machine goes there on the bar when the clock runs without the song.
	void openBlock(const Track q, int32_t a, int32_t b, int n, bool now) {
		if (!writes(q)) return say(q.name + " has no notes to write here: its pattern is on its panel", true);
		core::PatternLink& p = q.inst->patterns;
		const bool runs = T().running.load(), go = !A().playing() && (now || !runs);
		if (p.current.load() != n) {
			if (!((p.used.load() >> n) & 1u) && !q.inst->appEmptyPlays()) sceneAsk(q, -1, n, go);  // it refuses a scene with nothing in it
			else if (go) p.ask(n, runs);
		}
		showBlock(q, a, b, n);
	}
	void newBlock(const Track q, int32_t a, int32_t b) {
		if (!writes(q)) return say(q.name + " has no notes to write here. Below, PATTERNS: one of its scenes", true);
		const int n = freeOf(q);
		if (n < 0) return say(full(q), true);
		if (A().song.empty()) {  // it takes the time signature there is
			const int32_t was = int32_t(bar()), now = core::meter::ticksPerBar();
			a = a / was * now, b = std::max(a + now, b / was * now);
		}
		sceneAsk(q, -1, n, !A().playing());  // before the song says it: it is ready when it is asked
		edit([&](Song& s) {
			start(s);
			grow(s, b);
			s.paint(arr::PATTERN, q.id, q.name, a, b, float(n));
			quiet(s, {q}, a, b);
		});
		select(a, b, {q});
		if (!A().playing()) place = A().song.floorBar(a);
		showBlock(q, a, b, n);
		const int32_t one = A().song.bar;
		say(string::f("%s, bar%s %d%s: a new block, on its scene %s. Its notes are below", q.name.c_str(), b - a > one ? "s" : "", a / one + 1, b - a > one ? string::f(" to %d", (b + one - 1) / one).c_str() : "", tagOf(q.inst, n).c_str()));
	}
	/// The block gets its own scene, a copy of the one it plays: its notes change alone.
	void ownCopy(const Track q, int32_t a, int32_t b, int from) {
		const core::PatternLink& p = q.inst->patterns;
		const bool holds = ((p.used.load() >> from) & 1u) || p.current.load() == from;  // the one that plays: what was just written, not stored yet
		if (holds && !p.copiesFrom.load()) return say(q.name + " cannot copy a scene into another", true);
		const int n = freeOf(q);
		if (n < 0) return say(full(q), true);
		const bool open = deckPage() == 6 && writes(q);
		sceneAsk(q, holds ? from : -1, n, open && !A().playing() && !T().running.load());
		edit([&](Song& s) { s.paint(arr::PATTERN, q.id, q.name, a, b, float(n)); });
		select(a, b, {q});
		if (open) showBlock(q, a, b, n);
		say(string::f("This block plays %s now, a copy of %s: its notes change alone", tagOf(q.inst, n).c_str(), tagOf(q.inst, from).c_str()));
	}
	/// Where Ctrl+E cuts a block: under the mouse, at the nearest bar line, at the nearest beat when it is no longer than that. -1: no block there.
	int32_t cutAt(int k, float x) {
		int32_t a, b;
		float v;
		const double t = tOf(x);
		if (x < lane().pos.x || t < 0.0 || k < 0 || !tracks[k].blocks() || !blockAt(k, int32_t(t), a, b, v) || v < 0.f) return -1;
		for (const double u : {bar(), double(arr::kBeat)})
			if (const int32_t c = int32_t(std::lround(t / u) * u); c > a && c < b) return c;
		return -1;
	}
	void cutBlocks(int k, int32_t t) {
		const std::vector<Track> v = selOn && selected(tracks[k]) && t > selA && t < selB ? sel : std::vector<Track>{tracks[k]};
		edit([&](Song& s) {
			apart(s, v, {t});
			for (const Track& q : v) if (q.what == Track::AUDIO) s.audio.split(int(q.id), t);
		});
		selOn = false;
	}
	/// Each image: the block moved, or gone (Undo, Del); the clock stopped, its machine goes to its scene.
	void lookBlock() {
		if (shown.id < 0) return;
		const Item* i = H().find(shown.id);
		auto* m = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
		const Lane* l = m && edits() ? A().song.find(arr::PATTERN, shown.id) : nullptr;
		bool there = false;
		const int32_t at = shown.a;
		for (size_t k = 0; l && k < l->ev.size(); k++) {
			if (l->ev[k].v != float(shown.pattern)) continue;
			const int32_t a = l->ev[k].t, b = k + 1 < l->ev.size() ? l->ev[k + 1].t : A().song.len;
			const bool here = at >= a && at < b;
			if (there && !here) continue;  // another block of the same pattern, when it is no longer where it was
			there = true, shown.a = a, shown.b = b;
			if (here) break;
		}
		if (!there && deckPage() == 6) return shown.id = -1, shell::page(-1);  // its block is gone: the patterns are there again
		if (deckPage() != 6) return void(shown.id = -1);
		if (m->patterns.current.load() == shown.pattern) return void(asks = 0);
		if (asks <= 0 || T().running.load() || A().playing() || system::getTime() - askedAt < 0.25) return;
		asks--, askedAt = system::getTime(), m->patterns.ask(shown.pattern);
	}
	/// "A3  bars 5 to 8", "": the notes under the song are not those of a block. `waits`: why they cannot be seen yet.
	std::string blockSays(std::string& waits) {
		const Item* i = shown.id >= 0 && shown.id == played() ? H().find(shown.id) : nullptr;
		auto* m = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
		if (!m) return "";
		const std::string tag = tagOf(m, shown.pattern);
		if (const int now = m->patterns.current.load(); now != shown.pattern) {
			if (m->patterns.queued.load() == shown.pattern) waits = i->name + " goes to " + tag + " on the next bar.";
			else if (T().running.load()) waits = i->name + (now >= 0 ? " plays " + tagOf(m, now) + " now" : " is silent now") + ": the notes of " + tag + " are seen while it plays.";
			else waits = i->name + " goes to " + tag + "…";
		}
		const int32_t one = A().song.bar;
		const int a = shown.a / one + 1, b = (shown.b + one - 1) / one;
		return tag + (b > a ? string::f("  bars %d to %d", a, b) : string::f("  bar %d", a));
	}
	bool need() {
		if (!selOn) say("First choose a block, or drag a zone", true);
		return selOn;
	}
	void copy() { if (need()) clip = song().copy(selA, selB, picked()), clipBar = song().bar, say(string::f("Copied: %d bar(s)", int(std::ceil((selB - selA) / bar())))); }
	void erase() { if (need()) edit([&](Song& s) { s.erase(selA, selB, picked()), quiet(s, sel, selA, selB); }); }
	void cut() { if (need() && edits()) copy(); erase(); }
	void paste(int32_t t) {
		if (!clip) return say("Nothing is copied", true);
		if (edits() && !A().song.empty() && A().song.bar != clipBar) return say("What you copied does not have the song's time signature", true);
		edit([&](Song& s) {
			if (s.empty()) s.bar = clipBar;
			s.paste(t, clip);
			std::vector<Track> v;
			for (const Track& q : tracks)
				for (const Lane& c : clip.lanes) if (q.blocks() && c.is(q.main(), q.id)) v.push_back(q);
			apart(s, v, {t, t + clip.len}), quiet(s, v, t, t + clip.len);
		});
		selOn = false, place = t;
	}
	void twice() {
		if (!need()) return;
		const int32_t n = selB - selA;
		edit([&](Song& s) { s.move(selA, selB, selB, picked(), true), apart(s, sel, {selB, selB + n}), quiet(s, sel, selB, selB + n); });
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
	/// On the track of a machine: what is done to a block. The rest is under the tracks (ArrangePanel.hpp).
	void machineMenu(ui::Menu* m, int k, int32_t there) {
		const Track q = tracks[k];
		int32_t a = 0, b = 0;
		float v = arr::kNone;
		const bool on = pressed.x >= lane().pos.x, block = on && blockAt(k, int32_t(std::max(0.0, tOf(pressed.x))), a, b, v) && v >= 0.f && q.inst;
		if (block) {
			const int n = int(v);
			int same = 0;
			if (const Lane* l = song().find(arr::PATTERN, q.id)) for (const arr::Ev& e : l->ev) same += e.v == v;
			m->addChild(createMenuItem("Edit its notes", "double click", [=] { openBlock(q, a, b, n, true); }, !writes(q)));
			m->addChild(createMenuItem("Make it its own copy", same > 1 ? string::f("%s is in %d blocks", tagOf(q.inst, n).c_str(), same) : "", [=] { ownCopy(q, a, b, n); }));
			m->addChild(createMenuItem("Duplicate", "Ctrl+D", [this] { twice(); }, !selOn));
			const int32_t c = cutAt(k, pressed.x);
			m->addChild(createMenuItem("Cut it in two here", "Ctrl+E", [=] { if (const int j = rowOf(q); j >= 0) cutBlocks(j, c); }, c < 0));
		}
		else if (on && selOn && writes(q)) {
			const int32_t from = selA, one = int32_t(bar()), room = emptyTo(q, from);
			if (selB - selA > one) m->addChild(createMenuItem("New block on this zone", "", [=, to = std::min(selB, room)] { newBlock(q, from, to); }));
			else
				m->addChild(createSubmenuItem("New block here", "double click", [=](ui::Menu* s) {
					for (const int n : {1, 2, 4, 8, 16}) s->addChild(createMenuItem(string::f("%d bar%s", n, n > 1 ? "s" : ""), CHECKMARK(n == newBars), [=] { newBars = n, newBlock(q, from, std::min(from + n * one, room)); }));
				}));
		}
		m->addChild(createMenuItem("Loop here", "", [this] { loopOn(selA, selB); }, !selOn));
		m->addChild(new ui::MenuSeparator);
		m->addChild(createMenuItem("Copy", "Ctrl+C", [this] { copy(); }, !selOn));
		m->addChild(createMenuItem("Cut", "Ctrl+X", [this] { cut(); }, !selOn));
		m->addChild(createMenuItem("Paste here", "", [this, there] { paste(there); }, !clip));
		m->addChild(createMenuItem("Remove", "Del", [this] { erase(); }, !selOn));
	}
	void menu(int k, int32_t t) {
		ui::Menu* m = createMenu();
		if (selOn) m->addChild(createMenuLabel(string::f("Bars %d to %d", int(selA / bar()) + 1, int(std::ceil(selB / bar()))) + (sel.size() == 1 ? "  " + sel[0].name : "")));
		if (edits() && k >= 0 && tracks[k].what == Track::MACHINE) return machineMenu(m, k, t < 0 ? place : t);
		m->addChild(createMenuItem("Copy", "Ctrl+C", [this] { copy(); }, !selOn));
		if (!edits()) {
			m->addChild(createMenuItem("Put into the song", "", [this] { toPiece(); }));
			m->addChild(createMenuItem("Loop over it", "", [this] { loopOn(selA, selB); }, !selOn));
			return;
		}
		m->addChild(createMenuItem("Cut", "Ctrl+X", [this] { cut(); }, !selOn));
		const int32_t there = t < 0 ? place : k >= 0 && tracks[k].what == Track::AUDIO ? snap(t, false) : t;
		m->addChild(createMenuItem("Paste here", "", [this, there] { paste(there); }, !clip));
		m->addChild(createMenuItem("Repeat after itself", "Ctrl+D", [this] { twice(); }, !selOn));
		m->addChild(createMenuItem("Remove", "Del", [this] { erase(); }, !selOn));
		m->addChild(new ui::MenuSeparator);
		m->addChild(createMenuItem("Remove these bars from every track", "", [this] { takeOut(); }, !selOn));
		m->addChild(createMenuItem("Insert as many empty bars before", "", [this] { edit([&](Song& s) { s.insertTime(selA, selB - selA); }); }, !selOn));
		m->addChild(createMenuItem("Loop over it", "", [this] { loopOn(selA, selB); }, !selOn));
		if (k < 0) return;
		const Track q = tracks[k];
		m->addChild(new ui::MenuSeparator);
		if (q.what == Track::AUDIO) return audioMenu(m, q, t);
		if (q.lines()) curveMenu(m, q);
		if (q.id >= 0 || q.what == Track::SCENES || q.what == Track::TEMPO) addMenu(m, q);
	}

	// --- the mouse
	bool over(Rect r) const { return r.contains(mouse) && drag == NONE; }
	void onHover(const HoverEvent& e) override { mouse = e.pos, OpaqueWidget::onHover(e); }
	void onLeave(const LeaveEvent&) override { mouse = Vec(-1, -1); }
	void onButton(const ButtonEvent& e) override {
		if (viewGeneration != A().viewGeneration) return;
		OpaqueWidget::onButton(e);
		if (!kit::mine(this, e) || e.action != GLFW_PRESS) return;
		APP->event->setSelectedWidget(nullptr);
		const bool leftB = e.button == GLFW_MOUSE_BUTTON_LEFT, rightB = e.button == GLFW_MOUSE_BUTTON_RIGHT;
		before = pressed, at = pressed = e.pos, moved = false, drag = NONE, hit = Near();
		struct After {
			ArrangePage* p;
			~After() { if (p) { DoubleClickEvent d; p->onDoubleClick(d); } }
		} after{leftB && system::getTime() - aloneAt < 0.3 && pressed.minus(before).norm() <= 6.f ? this : nullptr};
		aloneAt = -1.0;
		if (leftB)
			for (const Zone& z : zones)
				if (z.r.contains(e.pos)) {
					if (z.carry.what != Carry::NO || z.turn) return void((held = z, drag = z.turn ? TURN : CARRY));
					return Fn(z.click)();
				}
		const Rect r = lane();
		const int k = trackAt(e.pos.y);
		if (k >= 0) aimAt(Track(tracks[k]));
		if (e.pos.y < ruler()) return over_(e.pos, leftB);
		if (e.pos.x < r.pos.x) {  // a name: the whole track
			if (k >= 0 && (leftB || rightB)) select(0, song().ceilBar(song().len), {tracks[k]});
			if (rightB && k >= 0) menu(k, tracks[k].what == Track::AUDIO ? -1 : place);
			return;
		}
		if (e.pos.x > r.pos.x + r.size.x) return;
		const double t = tOf(e.pos.x);
		dragT = dragTo = snap(t, false), dragTrack = k, grabT = t;
		if (e.pos.y < r.pos.y) {
			if (leftB) drag = RULER;
			else if (rightB) song().loop = false, A().loopChanged(tab);
			return;
		}
		if (e.pos.y >= r.pos.y + r.size.y) {
			if (leftB && e.pos.y < r.pos.y + r.size.y + kUnder) drag = OVERVIEW, follow = false, slide(e.pos.x);
			return;
		}
		const bool in = selOn && t >= selA && t < selB && k >= 0 && selected(tracks[k]);
		const bool block = blockAt(k, int32_t(std::max(0.0, t)), blockA, blockB, blockV);
		if (leftB && edits() && k >= 0 && tracks[k].lines() && grabbed(k, e.pos, in)) return;
		if (leftB && k >= 0 && tracks[k].what == Track::AUDIO && grabbedPiece(k, e.pos)) return;
		dragRow = k;
		if (rightB) {
			if (edits()) hit = nearOf(k, e.pos);
			if (!in && k >= 0) block ? select(blockA, blockB, withScene(k)) : select(dragT, dragT + int32_t(bar()), {tracks[k]});
			return menu(k, k >= 0 && tracks[k].what == Track::AUDIO ? int32_t(std::max(0.0, t)) : snap(t, false));
		}
		if (!leftB) return;
		if (block && edits() && tracks[k].what != Track::AUDIO && xOf(blockB) - e.pos.x < 7.f && xOf(blockB) - xOf(blockA) > 20.f) drag = STRETCH, dragTo = blockB;
		else if (in || block) {
			if (!in) select(blockA, blockB, withScene(k));
			drag = edits() ? MOVE : RECT;
			dragTo = selA;
			if (!A().playing()) place = song().floorBar(selA);
		}
		else drag = RECT, selOn = false;
	}
	/// Over the bars: the band of what was played, the parts of the song.
	void over_(Vec p, bool leftB) {
		if (!edits() || !leftB) return;
		if (band.contains(p)) {
			const int32_t t = bandT(p.x);
			if (banded() && t >= bandA && t < bandB) held = Zone{band, nullptr, Carry{Carry::PASSAGE, -1, 0}}, drag = CARRY;
			else drag = BAND, dragT = A().take.s.floorBar(t);
			return;
		}
		const Rect r = lane();
		if (p.y < kPartsY || p.x < r.pos.x || p.x > r.pos.x + r.size.x) return;
		const int32_t t = song().floorBar(int32_t(std::max(0.0, tOf(p.x))));
		panel.tab = Panel::WHOLE, panel.shut = false;
		partGrab = t < song().ceilBar(song().len) ? song().partAt(t) : -1;
		if (partGrab >= 0) return selectPart(partGrab), void((drag = PARTS, dragTo = selA));
		selOn = false, put(t);
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		if (viewGeneration != A().viewGeneration) return;
		if (pressed.minus(before).norm() > 6.f) return aloneAt = system::getTime(), OpaqueWidget::onDoubleClick(e);  // two quick clicks at two places: each its own
		const Rect r = lane();
		if (drag == RULER) return;  // the second press may still draw a loop
		drag = NONE;
		if (edits() && band.contains(pressed)) return openPassage(), OpaqueWidget::onDoubleClick(e);
		for (const Zone& z : zones)
			if (z.turn && z.r.contains(pressed)) return std::function<void(float, bool)>(z.turn)(z.home, true), OpaqueWidget::onDoubleClick(e);
		if (pressed.y < ruler()) return OpaqueWidget::onDoubleClick(e);
		if (const int k = pressed.x >= r.pos.x ? trackAt(pressed.y) : -1; k >= 0 && edits() && tracks[k].lines()) {  // a point goes; not the one its first click has just put
			const Near n = nearOf(k, pressed);
			drag = NONE;
			if (!drawing && n.point >= 0 && system::getTime() - addedAt > 0.8) removePoint(Track(tracks[k]), n.point);
			return OpaqueWidget::onDoubleClick(e);
		}
		if (const int k = pressed.x >= r.pos.x && pressed.x <= r.pos.x + r.size.x ? trackAt(pressed.y) : -1; k >= 0 && edits() && tracks[k].what == Track::MACHINE && tracks[k].inst) {
			const Track q = tracks[k];
			const int32_t t = int32_t(std::max(0.0, tOf(pressed.x))), one = int32_t(bar());
			int32_t a, b;
			float v;
			drag = NONE;
			if (blockAt(k, t, a, b, v) && v >= 0.f) select(a, b, {q}), openBlock(q, a, b, int(v), true);  // its notes, under the song
			else a = t / one * one, newBlock(q, a, std::min(a + newBars * one, emptyTo(q, a)));
			return OpaqueWidget::onDoubleClick(e);
		}
		if (pressed.x >= r.pos.x && pressed.y < r.pos.y + r.size.y) put(song().floorBar(int32_t(std::max(0.0, tOf(pressed.x)))));
		OpaqueWidget::onDoubleClick(e);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (viewGeneration != A().viewGeneration) return;
		if (drag == NONE || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		at = at.plus(e.mouseDelta);
		if (!moved && at.minus(pressed).norm() < 4.f) return;
		moved = true;
		const Rect r = lane();
		if (drag == OVERVIEW) return slide(at.x);
		if (drag == TURN) {
			const float v = math::clamp(held.from + (pressed.y - at.y) / (mod(GLFW_MOD_SHIFT) ? 900.f : 150.f), 0.f, 1.f);
			const bool fresh = held.home > -1.f;
			return held.home = -2.f, std::function<void(float, bool)>(held.turn)(v, fresh);
		}
		if (drag == BAND) {
			const Song& t = A().take.s;
			const int32_t x = bandT(at.x);
			return void((bandA = std::min(dragT, t.floorBar(x)), bandB = std::min(t.ceilBar(t.len), std::max(dragT, t.floorBar(x)) + t.bar)));
		}
		if (drag == CARRY && (at.y < kPartsY || at.y > r.pos.y + r.size.y)) return;
		if (at.x > r.pos.x + r.size.x - 12.f) left += bar() * 8.0 / ppb;  // at an edge: it scrolls
		else if (at.x < r.pos.x + 12.f) left = std::max(0.0, left - bar() * 8.0 / ppb);
		if (drag >= POINT) return pulled();
		if (drag >= EDGE_A) return pulledPiece();
		const double t = tOf(at.x);
		if (drag == PARTS) {
			dragTo = std::min(snap(t, true), A().song.ceilBar(A().song.len));
			for (const arr::Part& q : A().song.parts) if (std::fabs(xOf(q.t) - at.x) < 14.f) dragTo = q.t;
			return;
		}
		if (drag == RULER || drag == RECT) {
			const int32_t a = std::min(dragT, snap(t, false)), b = std::max(dragT, snap(t, false)) + (mod(GLFW_MOD_SHIFT) ? arr::kBeat : int32_t(bar()));
			if (drag == RULER) selA = a, selB = b, selOn = false;
			else {
				int j = trackAt(math::clamp(at.y, r.pos.y, r.pos.y + r.size.y - 1.f));
				if (j < 0) j = dragTrack;
				const int i = dragTrack < 0 ? j : dragTrack;
				if (i >= 0 && i < int(tracks.size()) && j >= 0 && j < int(tracks.size())) select(a, b, std::vector<Track>(tracks.begin() + std::min(i, j), tracks.begin() + std::max(i, j) + 1));
			}
		}
		else if (drag == MOVE) {
			dragTo = std::max(0, snap(selA + t - grabT, true));
			if (!alone()) return;
			if (mod(GLFW_MOD_SHIFT)) dragTo = std::max(0, int32_t(std::lround((selA + t - grabT) / grid)) * grid);
			if (const int j = trackAt(at.y); j >= 0 && tracks[j].what == Track::AUDIO) dragRow = j;
		}
		else if (drag == STRETCH) dragTo = std::max(blockA + (mod(GLFW_MOD_SHIFT) ? arr::kBeat : int32_t(bar())), snap(t, true));
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (viewGeneration != A().viewGeneration) return;
		const Drag d = drag;
		drag = NONE;
		if (d == NONE || d == OVERVIEW || d == TURN) return;
		if (d == CARRY) {
			if (!moved) return held.click ? Fn(held.click)() : void();
			return drag = CARRY, dropped(), void(drag = NONE);  // aims() asks what is held
		}
		if (d == BAND) {
			if (!moved) bandA = bandB = 0;
			return;
		}
		if (d == PARTS) {
			if (moved) moveBars(selA, selB, dragTo, mod(GLFW_MOD_CONTROL));
			return;
		}
		if (d >= POINT) {
			if (moved || added || d == DRAW) commit();
			addedAt = d == POINT && added && !moved ? system::getTime() : -1.0;
			return;
		}
		if (d >= EDGE_A) {
			if (!moved || now == was) return;
			const arr::AudioClip to = now;
			change(was, [&](arr::AudioClip& c) { c = to; });
			return;
		}
		if (const int k = d == RECT && !moved && !selOn && edits() && !drawing ? trackAt(pressed.y) : -1; k >= 0 && tracks[k].lines()) {  // a click beside the line: a point there
			begin(tracks[k]), hit.point = hit.seg = point(rowOf(k), pressed), commit(), addedAt = system::getTime();
			return;
		}
		if (!moved) {
			if (d == RULER || (d == RECT && !selOn)) put(song().floorBar(dragT));
			// the notes are open: they follow the block chosen
			if (d == MOVE && deckPage() == 6 && sel.size() == 1 && writes(sel[0]) && selA == blockA && selB == blockB && blockV >= 0.f) openBlock(Track(sel[0]), blockA, blockB, int(blockV), false);
			return;
		}
		if (d == RULER) loopOn(selA, selB);
		else if (d == MOVE && alone()) {
			if (dragTo != selA || dragRow != rowOf(sel[0]) || mod(GLFW_MOD_CONTROL)) movedPieces(dragTo, mod(GLFW_MOD_CONTROL));
		}
		else if (d == MOVE && (dragTo != selA || mod(GLFW_MOD_CONTROL))) {
			const int32_t to = dragTo, n = selB - selA;
			const bool keep = mod(GLFW_MOD_CONTROL);
			edit([&](Song& s) {
				s.move(selA, selB, to, picked(), keep), apart(s, sel, {to, to + n});
				quiet(s, sel, keep ? to + n : std::min(selA, to), keep ? to + n : std::max(selB, to + n));
			});
			if (shown.id >= 0 && shown.a == selA && !keep) shown.a = to;
			selA = to, selB = to + n;
		}
		else if (d == STRETCH && dragTo != blockB && dragTrack >= 0 && dragTrack < int(tracks.size())) {
			const Track q = tracks[dragTrack];
			edit([&](Song& s) {
				if (dragTo < blockB) return s.paint(q.main(), q.id, q.name, dragTo, blockB, arr::kNone), quiet(s, {q}, dragTo, blockB);
				s.paint(q.main(), q.id, q.what == Track::MACHINE ? q.name : "", blockB, dragTo, blockV);
				if (q.what == Track::SCENES) s.erase(blockB, dragTo, [](const Lane& l) { return l.kind == arr::PATTERN; });
				s.len = std::max(s.len, dragTo);
				apart(s, {q}, {dragTo});  // the one it was pulled over stays another block
			});
			selOn = false;
		}
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (viewGeneration != A().viewGeneration) return;
		e.consume(this);
		const Rect r = lane();
		const float d = e.scrollDelta.y != 0.f ? e.scrollDelta.y : e.scrollDelta.x;
		for (const Scroll& s : scrolls)
			if (s.r.contains(e.pos)) return void(*s.down = math::clamp(*s.down - d, 0.f, s.most));
		for (const Zone& z : zones)
			if (z.turn && z.r.contains(e.pos)) {
				const double now = system::getTime();
				const bool fresh = now - wheelAt > 0.8 || !wheelOn.equals(z.r.pos);
				wheelAt = now, wheelOn = z.r.pos;
				return std::function<void(float, bool)>(z.turn)(math::clamp(z.from + (d > 0.f ? 0.02f : -0.02f), 0.f, 1.f), fresh);
			}
		if (e.pos.y < ruler() || e.pos.y > r.pos.y + r.size.y + kUnder) return;
		if (e.pos.x < r.pos.x) return void(down = math::clamp(down - d, 0.f, downMax));
		// As in NOTES: the wheel goes down the tracks (along the song when all of them are seen), Shift along, Ctrl closer.
		const bool closer = mod(RACK_MOD_CTRL), along = mod(GLFW_MOD_SHIFT) || std::fabs(e.scrollDelta.x) > std::fabs(e.scrollDelta.y);
		if (!closer && !along && downMax > 0.f) return void(down = math::clamp(down - d, 0.f, downMax));
		follow = false;
		if (!closer) left = std::max(0.0, left - (along && std::fabs(e.scrollDelta.x) > std::fabs(d) ? e.scrollDelta.x : d) * bar() / ppb);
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
		if (viewGeneration != A().viewGeneration) return false;
		auto is = [&](int k, int m = 0) { return e.isKeyCommand(k, m); };
		if (e.action != GLFW_PRESS) return false;
		if (is(GLFW_KEY_Z, RACK_MOD_CTRL)) takeBack();
		else if (is(GLFW_KEY_Z, RACK_MOD_CTRL | GLFW_MOD_SHIFT) || is(GLFW_KEY_Y, RACK_MOD_CTRL)) { if (edits()) A().undo(true); }
		else if (is(GLFW_KEY_C, RACK_MOD_CTRL)) copy();
		else if (is(GLFW_KEY_X, RACK_MOD_CTRL)) cut();
		else if (is(GLFW_KEY_V, RACK_MOD_CTRL)) paste(place);
		else if (is(GLFW_KEY_D, RACK_MOD_CTRL)) twice();
		else if (is(GLFW_KEY_E, RACK_MOD_CTRL) && edits()) {
			const int k = trackAt(mouse.y);
			const int32_t c = cutAt(k, mouse.x);
			c > 0 ? cutBlocks(k, c) : split(place);
		}
		else if (is(GLFW_KEY_A, RACK_MOD_CTRL)) select(0, song().ceilBar(song().len), tracks);
		else if (is(GLFW_KEY_DELETE) || is(GLFW_KEY_BACKSPACE)) erase();
		else return false;
		return true;
	}

	bool spot(const char* word, Rect& out) override {
		for (const auto& w : words)
			if (w.first == word) {
				const Vec a = getAbsoluteOffset(w.second.pos), b = getAbsoluteOffset(w.second.pos.plus(w.second.size));
				return out = Rect(a, b.minus(a)), true;
			}
		return false;
	}

	// --- the picture
	void btn(Rect r, const std::string& s, bool lit, Fn f, bool ok = true, NVGcolor tint = hex(kAccent)) {
		kit::box(vg, r, lit ? tint : hex(over(r) && ok ? kHover : kRaised), 5.f);
		text(vg, r.getCenter().x, r.getCenter().y + 0.5f, s, 13.f, lit ? hex(kGround) : hex(ok ? kText : kFaint), NVG_ALIGN_CENTER, lit, r.size.x - 8.f);
		if (inside && (r.pos.y < inside->pos.y - 1.f || r.pos.y + r.size.y > inside->pos.y + inside->size.y + 1.f)) return;  // of a list, out of sight
		if (ok) zones.push_back({r, std::move(f)});
		words.push_back({s, r});
	}
	/// What was played, small, over the song: a line a machine, a shade a pattern; the passage chosen in it.
	void drawBand() {
		const Song& t = A().take.s;
		const Rect r = lane();
		const bool plays = A().playing() && A().source() == Arr::TAKE;
		const float right = r.pos.x + r.size.x, tools = 306.f;
		band = Rect(Vec(r.pos.x, kBandY), Vec(std::max(60.f, r.size.x - tools - 8.f), 26.f));
		text(vg, 16.f, kBandY + 8.f, "WHAT I PLAYED", 12.5f, hex(kText), NVG_ALIGN_LEFT, true, kNames - 8.f);
		text(vg, 16.f, kBandY + 21.f, t.empty() ? "nothing yet" : string::f("the last %d bars", t.bars()), 11.f, hex(kFaint), NVG_ALIGN_LEFT, false, kNames - 8.f);
		kit::box(vg, band, hex(kGround), 4.f);
		words.push_back({"WHAT I PLAYED band", band});
		if (t.empty()) text(vg, band.pos.x + 10.f, band.getCenter().y, "Play: scenes, mutes, knobs. It is written here by itself, drag what you like down into the song", 12.f, hex(kFaint), NVG_ALIGN_LEFT, false, band.size.x - 16.f);
		nvgSave(vg);
		nvgIntersectScissor(vg, band.pos.x, band.pos.y, band.size.x, band.size.y);
		int n = 0, k = 0;
		for (const Track& q : tracks) n += q.what == Track::MACHINE && t.find(arr::PATTERN, q.id);
		const float h = std::min(6.f, 22.f / std::max(1, n));
		for (const Track& q : tracks) {
			const Lane* l = q.what == Track::MACHINE ? t.find(arr::PATTERN, q.id) : nullptr;
			if (!l) continue;
			const float y = band.pos.y + 2.f + h * k++;
			float px = -1.f;
			for (size_t i = 0; i < l->ev.size(); i++) {
				if (l->ev[i].v < 0.f) continue;
				const float a = std::max(px, bandX(l->ev[i].t)), b = bandX(i + 1 < l->ev.size() ? l->ev[i + 1].t : t.len);
				if (b < a + 0.7f) continue;
				kit::box(vg, Rect(Vec(a, y), Vec(std::max(0.7f, b - a - 0.5f), std::max(1.f, h - 1.f))), alpha(q.color, 0.35f + 0.18f * (int(l->ev[i].v) % 4)), 0.f), px = b;
			}
		}
		if (banded()) {
			const Rect q(Vec(bandX(bandA), band.pos.y), Vec(std::max(3.f, bandX(bandB) - bandX(bandA)), band.size.y));
			kit::box(vg, q, hex(kText, 0.14f), 3.f), frame(vg, q, hex(kAccent), 3.f, 1.6f);
		}
		if (plays) kit::box(vg, Rect(Vec(bandX(A().pos()) - 1.f, band.pos.y), Vec(2.f, band.size.y)), hex(kGreen), 0.f);
		if (A().take.on && !t.empty()) kit::box(vg, Rect(Vec(band.pos.x + band.size.x - 2.f, band.pos.y), Vec(2.f, band.size.y)), hex(kRed), 0.f);
		nvgRestore(vg);
		float x = right - tools;
		text(vg, x, band.getCenter().y, "Last", 12.f, hex(kDim)), x += 26.f;
		for (const int bars : {4, 8, 16, 32}) {
			const bool lit = banded() && bandB - bandA == bars * t.bar && bandB >= t.floorBar(t.len) - t.bar;
			btn(Rect(Vec(x, kBandY), Vec(28, 26)), string::f("%d", bars), lit, [this, bars] { lastBars(bars); }, !t.empty()), x += 31.f;
		}
		btn(Rect(Vec(x, kBandY), Vec(56, 26)), plays ? "Stop it" : "Listen", plays, [this] { listen(); }, !t.empty(), hex(kGreen)), x += 60.f;
		btn(Rect(Vec(x, kBandY), Vec(right - x, 26)), "Put it at the end", false, [this] {
			if (!banded()) lastBars(8);
			if (const int32_t n_ = bandB - bandA, from = putPassage(bandA, bandB, -1); from >= 0) look(), select(from, from + n_, tracks), show(0, A().song.len);
		}, !t.empty());
	}
	/// The parts, over the numbers of the bars.
	void drawParts() {
		const Song& s = song();
		const Rect r = lane();
		btn(Rect(Vec(16.f, kPartsY), Vec(kNames - 6.f, 18.f)), "WHOLE SONG", panel.tab == Panel::WHOLE && !panel.shut && panelH() > 0.f, [this] {
			if (deckPage() == 6) shell::page(-1);
			panel.tab = Panel::WHOLE, panel.shut = false;
			if (!panelH()) exportMenu(true, 0, 0);
		});
		nvgSave(vg);
		nvgIntersectScissor(vg, r.pos.x, kPartsY, r.size.x, 18.f);
		kit::box(vg, Rect(Vec(r.pos.x, kPartsY), Vec(r.size.x, 18.f)), hex(kGround, 0.6f), 3.f);
		for (size_t i = 0; i < s.parts.size(); i++) {
			const float a = xOf(s.parts[i].t), b = xOf(std::min(s.partEnd(int(i)), s.ceilBar(s.len))), from = std::max(a, r.pos.x), to = std::min(b, r.pos.x + r.size.x);
			if (to <= from) continue;
			const Rect q(Vec(a + 0.5f, kPartsY), Vec(std::max(2.f, b - a - 1.f), 18.f));
			const bool on = selOn && selA == s.parts[i].t && int(i) == partNow();
			kit::box(vg, q, alpha(partColor(s.parts[i].name), on ? 0.95f : 0.55f), 3.f);
			if (to - from > 18.f) text(vg, from + 7.f, kPartsY + 9.5f, s.parts[i].name, 12.f, hex(on ? kGround : kText), NVG_ALIGN_LEFT, true, to - from - 10.f);
			words.push_back({s.parts[i].name + " part", Rect(Vec(from, kPartsY), Vec(to - from, 18.f))});
		}
		if (s.parts.empty() && !s.empty()) text(vg, r.pos.x + 8.f, kPartsY + 9.5f, "Click: INTRO, DROP... a part moves in one piece", 11.5f, hex(kFaint));
		nvgRestore(vg);
	}
	/// What the mouse holds, where it would go.
	void drawCarry() {
		if (drag == PARTS && moved) {
			const Rect r = lane();
			const float x = xOf(dragTo);
			if (x >= r.pos.x - 1.f && x <= r.pos.x + r.size.x) kit::box(vg, Rect(Vec(x - 1.5f, kPartsY), Vec(3.f, r.pos.y + r.size.y - kPartsY)), hex(kAccent), 0.f);
			return;
		}
		if (drag != CARRY || !moved) return;
		const Rect r = lane();
		int k = -1;
		int32_t a = 0, b = 0;
		const bool take = held.carry.what == Carry::PASSAGE;
		if (aims(k, a, b)) {
			nvgSave(vg);
			nvgIntersectScissor(vg, r.pos.x, r.pos.y, r.size.x, r.size.y);
			const Rect line = k < 0 ? r : rowOf(k);
			const Rect q(Vec(xOf(a), line.pos.y), Vec(xOf(b) - xOf(a), line.size.y));
			kit::box(vg, q, hex(kAccent, 0.25f), 3.f), frame(vg, q, hex(kAccent), 3.f, 1.6f);
			nvgRestore(vg);
		}
		const std::string s = take ? string::f("%d bars", (bandB - bandA) / std::max(1, A().take.s.bar)) : held.carry.what == Carry::SCENE ? "scene " + std::string(session::sceneTag(held.carry.v)) : string::f("%s, %d bar%s", k >= 0 && k < int(tracks.size()) && tracks[size_t(k)].inst ? tagOf(tracks[size_t(k)].inst, held.carry.v).c_str() : "pattern", newBars, newBars > 1 ? "s" : "");
		const float w = textW(vg, s, 12.5f, true) + 14.f;
		const Rect q(Vec(math::clamp(at.x + 10.f, 4.f, box.size.x - w - 4.f), at.y - 22.f), Vec(w, 20.f));
		kit::box(vg, q, hex(kAccent), 4.f), text(vg, q.getCenter().x, q.getCenter().y + 0.5f, s, 12.5f, hex(kGround), NVG_ALIGN_CENTER, true);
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
	void curve(const Track& t, Rect r) {
		const Lane* l = laneOf(t);
		const int k = mouse.x >= r.pos.x && drag == NONE ? trackAt(mouse.y) : -1;
		const bool over = k >= 0 && tracks[k].same(t), mine = drag >= POINT && workT.same(t);
		if (drawing && edits() && grid * ppb / bar() > 5.0)
			for (double g = std::floor(left / grid) * grid; g < tOf(r.pos.x + r.size.x); g += grid) kit::box(vg, Rect(Vec(xOf(g), r.pos.y), Vec(1, r.size.y)), hex(kLine, 0.35f), 0.f);
		if (!l || l->ev.empty()) {
			if (edits()) text(vg, r.pos.x + 8, r.getCenter().y, drawing ? "Drag to draw it, step by step" : "Click to put a point", 11.5f, hex(kFaint));
			return;
		}
		const auto& ev = l->ev;
		const double end = std::min<double>(std::max(song().len, mine ? this->end() : 0), tOf(r.pos.x + r.size.x));
		auto it = std::upper_bound(ev.begin(), ev.end(), int32_t(left), [](int32_t x, const arr::Ev& e) { return x < e.t; });
		const size_t from = it == ev.begin() ? 0 : size_t(it - ev.begin()) - 1;
		std::vector<Vec> run;
		auto flush = [&] {
			if (run.size() > 1) {
				nvgBeginPath(vg), nvgMoveTo(vg, run[0].x, r.pos.y + r.size.y);
				for (const Vec& p : run) nvgLineTo(vg, p.x, p.y);
				nvgLineTo(vg, run.back().x, r.pos.y + r.size.y), nvgClosePath(vg);
				nvgFillColor(vg, alpha(t.color, 0.16f)), nvgFill(vg);
				nvgBeginPath(vg), nvgMoveTo(vg, run[0].x, run[0].y);
				for (const Vec& p : run) nvgLineTo(vg, p.x, p.y);
				nvgLineJoin(vg, NVG_ROUND), nvgStrokeWidth(vg, 1.6f), nvgStrokeColor(vg, t.color), nvgStroke(vg);
			}
			run.clear();
		};
		float px = -1e9f;
		for (size_t i = from; i < ev.size() && ev[i].t <= end; i++) {
			const bool last = i + 1 == ev.size();
			const float a = xOf(ev[i].t), b = xOf(last ? end : std::min<double>(end, ev[i + 1].t));
			if (b < px + 0.8f && !last) continue;  // many in a pixel: one
			px = a;
			if (ev[i].v < 0.f) { flush(); continue; }
			run.push_back(Vec(a, yOf(t, r, ev[i].v)));
			if (!last && arr::goes(ev[i], ev[i + 1]))
				for (int q = 1, n = ev[i].bend ? 16 : 1; q <= n; q++) {
					const double x = ev[i].t + double(ev[i + 1].t - ev[i].t) * q / n;
					run.push_back(Vec(xOf(x), yOf(t, r, arr::between(ev[i], ev[i + 1], x))));
				}
			else run.push_back(Vec(std::max(b, a + 0.5f), run.back().y));
		}
		flush();
		const Near n = over && edits() ? nearOf(k, mouse) : Near();
		if (edits() && !drawing) {
			float was = -1e9f;
			for (size_t i = from; i < ev.size() && ev[i].t <= end; i++) {
				const float x = xOf(ev[i].t);
				const bool lit = mine ? int(i) == grab : int(i) == n.point;
				if (ev[i].v < 0.f || (x < was + 6.f && !lit)) continue;
				was = x;
				dot(vg, Vec(x, yOf(t, r, ev[i].v)), lit ? 5.f : 3.2f, lit ? hex(kText) : t.color);
			}
		}
		// its value, at the mouse
		if (!over && !mine) return;
		const Vec m = mine ? at : mouse;
		const float v = mine && drag == POINT ? ev[std::min<size_t>(std::max(0, grab), ev.size() - 1)].v : l->at(std::max(0.0, tOf(m.x)));
		if (v < 0.f || (!mine && tOf(m.x) > song().len)) return;
		const std::string s = says(t, v);
		const float w = textW(vg, s, 12.f, true) + 12.f, y = math::clamp(yOf(t, r, v) - 13.f, r.pos.y + 9.f, r.pos.y + r.size.y - 9.f);
		const float x = std::min(m.x + 12.f, r.pos.x + r.size.x - w);
		kit::box(vg, Rect(Vec(x, y - 8.f), Vec(w, 16.f)), hex(kGround, 0.85f), 4.f);
		text(vg, x + 6.f, y, s, 12.f, hex(kText), NVG_ALIGN_LEFT, true);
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
	/// The sound of a piece between two places of the screen, as loud as it is heard.
	void wave(const arr::AudioClip& c, const appeng::Sound& s, Rect r, float a, float b, NVGcolor color) {
		constexpr float kStep = 2.f;
		const int64_t n = int64_t(s.wave.size() / 2);
		const double tick = 60.0 / (c.bpm * arr::kBeat) * s.rate / appeng::Sound::kWave, px = kStep * bar() / ppb;  // of the wave a tick; ticks a step
		const float loud = s.scale * 32767.f * std::pow(10.f, (c.gain + song().audio.tracks[c.track].gain) / 20.f) / 127.f, mid = r.getCenter().y + 5.f, h = r.size.y / 2 - 8.f;
		std::vector<Vec> up, low;
		for (float x = a; x <= b; x += kStep) {
			const double t = tOf(x), in = c.in + t - c.t;
			float lo = 0.f, hi = 0.f;
			const double from = (c.loop > 0 ? std::fmod(std::max(0.0, in), double(c.loop)) : in) * tick;
			const int64_t i0 = int64_t(std::floor(from)), i1 = std::max(i0 + 1, int64_t(std::ceil(from + px * tick)));
			for (int64_t i = std::max<int64_t>(0, i0), by = std::max<int64_t>(1, (i1 - i0) / 24); i < std::min(n, i1); i += by) lo = std::min(lo, float(s.wave[size_t(i) * 2])), hi = std::max(hi, float(s.wave[size_t(i) * 2 + 1]));
			float g = loud;
			if (c.fadeIn > 0) g *= std::sin(float(M_PI / 2) * math::clamp(float(t - c.t) / c.fadeIn, 0.f, 1.f));
			if (c.fadeOut > 0) g *= std::sin(float(M_PI / 2) * math::clamp(float(c.end() - t) / c.fadeOut, 0.f, 1.f));
			up.push_back(Vec(x, mid - std::max(0.6f, h * std::min(1.f, hi * g)))), low.push_back(Vec(x, mid + std::max(0.6f, h * std::min(1.f, -lo * g))));
		}
		if (up.size() < 2) return;
		nvgBeginPath(vg), nvgMoveTo(vg, up[0].x, up[0].y);
		for (const Vec& p : up) nvgLineTo(vg, p.x, p.y);
		for (size_t k = low.size(); k-- > 0;) nvgLineTo(vg, low[k].x, low[k].y);
		nvgClosePath(vg), nvgFillColor(vg, color), nvgFill(vg);
	}
	void piece(const Track& t, const arr::AudioClip& c, Rect r) {
		const float a = xOf(c.t), b = xOf(c.end()), left = std::max(a, r.pos.x), right = std::min(b, r.pos.x + r.size.x);
		if (right <= left) return;
		const bool quiet = c.muted || song().audio.tracks[c.track].muted;
		const std::string stem = system::getStem(c.file);
		words.push_back({stem + " piece", Rect(Vec(left, r.pos.y), Vec(right - left, r.size.y))});
		words.push_back({stem + " start", Rect(Vec(a, r.pos.y), Vec(6, r.size.y))}), words.push_back({stem + " end", Rect(Vec(b - 6, r.pos.y), Vec(6, r.size.y))});
		const auto s = W().sound(c.file);
		const int st = s->state.load(std::memory_order_acquire);
		kit::box(vg, Rect(Vec(a + 0.5f, r.pos.y + 1), Vec(std::max(1.f, b - a - 1.f), r.size.y - 2)), st == appeng::Sound::MISSING ? hex(kRed, 0.18f) : alpha(t.color, quiet ? 0.10f : 0.26f), 3.f);
		if (st == appeng::Sound::READY && right - left > 3.f) wave(c, *s, r, left, right, alpha(t.color, quiet ? 0.30f : 0.95f));
		if (const float w = float(c.loop * ppb / bar()); c.loop > 0 && w > 6.f)  // where it comes round
			for (float x = a + float((c.loop - c.in % c.loop) * ppb / bar()); x < right; x += w) if (x > left) kit::box(vg, Rect(Vec(x, r.pos.y + 1), Vec(1, r.size.y - 2)), hex(kGround, 0.9f), 0.f);
		nvgBeginPath(vg);
		if (c.fadeIn) nvgMoveTo(vg, a, r.pos.y + r.size.y - 2), nvgLineTo(vg, xOf(c.t + c.fadeIn), r.pos.y + 2);
		if (c.fadeOut) nvgMoveTo(vg, xOf(c.end() - c.fadeOut), r.pos.y + 2), nvgLineTo(vg, b, r.pos.y + r.size.y - 2);
		nvgStrokeWidth(vg, 1.2f), nvgStrokeColor(vg, hex(kText, 0.8f)), nvgStroke(vg);
		if (right - left > 26.f) {
			std::string say = stem;
			if (st == appeng::Sound::MISSING) say += ": " + s->why;
			else if (st == appeng::Sound::LOADING) say += ": reading…";
			else {
				say += c.follow ? string::f("  %.4g", c.bpm) : "  own speed";
				if (std::fabs(c.gain) >= 0.05f) say += string::f("  %+.0f dB", c.gain);
				if (quiet) say += "  muted";
			}
			text(vg, left + 6.f, r.pos.y + 9.f, say, 11.5f, st == appeng::Sound::MISSING ? hex(kRed) : hex(quiet ? kFaint : kText), NVG_ALIGN_LEFT, true, right - left - 10.f);
		}
		if (b - a <= 40.f || !(mouse.y >= r.pos.y && mouse.y < r.pos.y + r.size.y && mouse.x >= a && mouse.x < b) || (drag != NONE && drag < EDGE_A)) return;
		dot(vg, Vec(xOf(c.t + c.fadeIn) + 5.f, r.pos.y + 6.f), 3.6f, hex(kText)), dot(vg, Vec(xOf(c.end() - c.fadeOut) - 5.f, r.pos.y + 6.f), 3.6f, hex(kText));  // the fades: pulled from there
	}
	void audioRow(const Track& t, Rect r) {
		const arr::AudioLanes& l = song().audio;
		const bool mine = drag >= EDGE_A && drag <= FADE_B;
		bool any = false;
		for (const arr::AudioClip& c : l.clips)
			if (c.track == t.id && !(mine && c == was)) piece(t, c, r), any = true;
		if (mine && was.track == t.id) piece(t, now, r), any = true;
		const auto rec = W().recording();
		if (((W().armed >> t.id) & 1u) && rec == appeng::AudioTracks::ROLLING && A().playing()) {
			const float a = xOf(W().from()), b = xOf(A().pos());
			if (b > a) kit::box(vg, Rect(Vec(a, r.pos.y + 1), Vec(b - a, r.size.y - 2)), hex(kRed, 0.45f), 3.f), any = true;
		}
		if (!any) text(vg, r.pos.x + 8, r.getCenter().y, "Drop a WAV here. Or press the red dot, then Record", 11.5f, hex(kFaint));
	}
	/// Under its name: record, mute, its channel, its input.
	void audioName(const Track& t, Rect name) {
		const int k = int(t.id);
		const arr::AudioTrack q = song().audio.tracks[k];
		const Rect r = lane();
		const float y = name.pos.y + 28.f;
		const bool armed = (W().armed >> k) & 1u;
		float x = name.pos.x + 5.f;
		auto cell = [&](float w, const std::string& s, bool lit, NVGcolor c, const char* word, Fn f) {
			const Rect b(Vec(x, y), Vec(w, 20));
			kit::box(vg, b, lit ? c : hex(over(b) ? kLine : kGround), 4.f);
			if (s.empty()) dot(vg, b.getCenter(), 4.5f, lit ? hex(kGround) : hex(kRed));
			else text(vg, b.getCenter().x, b.getCenter().y + 0.5f, s, 11.5f, lit ? hex(kGround) : hex(kDim), NVG_ALIGN_CENTER, true, w - 4.f);
			if (b.pos.y > r.pos.y - 1.f && b.pos.y + b.size.y < r.pos.y + r.size.y + 1.f) zones.push_back({b, std::move(f)}), words.push_back({t.name + " " + word, b});
			x += w + 3.f;
		};
		cell(22, "", armed, hex(kRed), "arm", [this, k] { arm(k); });
		cell(20, "M", q.muted, hex(kAccent), "mute", [this, k] { edit([&](Song& s) { s.audio.tracks[k].muted = !s.audio.tracks[k].muted; }); });
		cell(32, string::f("ch %d", std::max(0, q.channel) + 1), false, hex(kAccent), "channel", [this, k] { channelMenu(createMenu(), k); });
		cell(32, q.stereo ? string::f("%d+%d", q.input + 1, q.input + 2) : string::f("in %d", q.input + 1), false, hex(kAccent), "input", [this, k] { inputMenu(createMenu(), k); });
		if (!armed) return;  // what comes in
		const Rect b(Vec(name.pos.x + 7.f, name.pos.y + name.size.y - 6.f), Vec(name.size.x - 12.f, 3));
		const float v = 10.f * std::max(W().inPeak(q.input), q.stereo ? W().inPeak(q.input + 1) : 0.f);
		kit::box(vg, b, hex(kGround), 1.f), kit::box(vg, Rect(b.pos, Vec(b.size.x * meterPos(v), 3)), meterColor(v), 1.f);
	}
	void row(const Track& t, Rect r) {
		const Song& s = song();
		kit::box(vg, r, hex(kGround, 0.55f), 3.f);
		if (t.what == Track::AUDIO) return audioRow(t, r);
		const Lane* l = s.find(t.main(), t.id);
		if (t.lines()) curve(t, r);
		if (t.what == Track::TEMPO) {
			if (!l) return;
			float px = -100.f;
			spans(*l, [&](float a, float, float v) {
				a = std::max(a, r.pos.x);
				if (v > 0.f && a > px + 38.f) text(vg, a + 4, r.pos.y + 9, string::f("%.4g", v), 11.f, hex(kText)), px = a;
			});
			return;
		}
		if (t.lines()) return;
		if (l)
			spans(*l, [&](float a, float b, float v) {
				if (v == arr::kNone) return;
				const Rect q(Vec(a + 0.5f, r.pos.y + 1), Vec(std::max(1.f, b - a - 1.f), r.size.y - 2));
				if (v == arr::kStop) return text(vg, std::max(a, r.pos.x) + 6, r.pos.y + 11, b - a > 40.f ? "stop" : "", 11.f, hex(kFaint));
				kit::box(vg, q, alpha(t.what == Track::SCENES ? nvgHSL(std::fmod(0.08f + 0.13f * v, 1.f), 0.45f, 0.55f) : t.color, 0.38f + 0.12f * (int(v) % 3)), 3.f);
				const float x = std::max(a, r.pos.x) + 6.f;
				if (b - x > 12.f) text(vg, x, r.pos.y + (t.what == Track::SCENES ? r.size.y / 2 : 11.f), valueName(t, v), 12.5f, hex(kText), NVG_ALIGN_LEFT, true, b - x - 2.f);
				const float from = std::max(a, r.pos.x), to = std::min(b, r.pos.x + r.size.x);
				if (to - from > 4.f) words.push_back({t.name + " " + valueName(t, v), Rect(Vec(from, r.pos.y), Vec(to - from, r.size.y))});
				if (t.what == Track::MACHINE && t.id == shown.id && int(v) == shown.pattern && deckPage() == 6 && std::fabs(xOf(shown.a) - a) < 1.f) {  // its notes are below
					frame(vg, q, hex(kAccent), 3.f, 2.f);
					if (b - x > 90.f) text(vg, std::min(b, r.pos.x + r.size.x) - 6.f, r.pos.y + r.size.y - 9.f, "notes below", 11.f, hex(kAccent), NVG_ALIGN_RIGHT);
				}
			});
		if (t.what == Track::MACHINE && edits() && drag == NONE && mouse.x >= r.pos.x && mouse.x < r.pos.x + r.size.x && mouse.y >= r.pos.y && mouse.y < r.pos.y + r.size.y && writes(t)) {  // what a double click lays there
			const int32_t m = int32_t(std::max(0.0, tOf(mouse.x))), one = int32_t(bar()), a = m / one * one;
			if (!l || m >= s.len || l->at(m) < 0.f) {
				const Rect g(Vec(xOf(a), r.pos.y + 1), Vec(xOf(std::min(a + newBars * one, emptyTo(t, a))) - xOf(a), r.size.y - 2));
				frame(vg, g, hex(kFaint), 3.f, 1.f);
				if (g.size.x > 60.f) text(vg, std::max(g.pos.x, r.pos.x) + 6.f, r.pos.y + r.size.y - 10.f, "Double click: a new block", 11.5f, hex(kDim), NVG_ALIGN_LEFT, false, g.size.x - 10.f);
			}
		}
		if (t.what != Track::MACHINE) return;
		if (const Lane* v = s.find(arr::LEVEL, t.id); v && !leveled(t.id)) steps(*v, Rect(r.pos.plus(Vec(0, 4)), r.size.minus(Vec(0, 6))), hex(kText, 0.6f), 0.f, 1.f, false);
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
		if (t.what != Track::MACHINE) return A().hand(t.main(), t.id, t.set.key, t.set.how);
		for (arr::Kind k : {arr::PATTERN, arr::MUTE, arr::SOLO, arr::LEVEL}) if (A().hand(k, t.id)) return true;
		if (folded.count(t.id))
			for (const Lane& l : song().lanes) if (l.kind == arr::CONTROL && l.id == t.id && A().hand(l.kind, l.id, l.key, l.how)) return true;
		return false;
	}
	uint32_t viewGeneration = 0, sessionGeneration = 0;
	void step() override {
		OpaqueWidget::step();
		if (viewGeneration != A().viewGeneration) {
			viewGeneration = A().viewGeneration;
			drag = NONE, grab = dragTrack = -1, hit = Near(), held = Zone();
			if (shown.id >= 0 && deckPage() == 6) shell::page(-1);
			sel.clear(), selOn = aimed = false, shown.id = -1, asks = reveal = 0;
			zones.clear(), names.clear(), scrolls.clear(), addedAt = aloneAt = wheelAt = -1.0;
			dragRow = partGrab = -1;
			again = {};
			if (sessionGeneration != A().sessionGeneration) {
				sessionGeneration = A().sessionGeneration;
				drops.clear(), tracks.clear(), folded.clear(), levels.clear(), macros.clear();
				panel.of = -1, panel.sets.clear(), panel.asked = -10.0;
				left = down = place = 0;
			}
		}
		laid();
		overStep();
		if (!arrOpen) return;
		bandStep();
		if (++namesAge > 40) namesAge = 0, names.clear();
		look();
		if (tab == Arr::TAKE) {  // the oldest bars went
			const arr::Take& t = A().take;
			if (t.serial != takeSerial) takeSerial = t.serial, takeGone = 0, left = 0.0, place = 0, selOn = false;
			if (const int32_t n = t.gone - takeGone) left = std::max(0.0, left - n), place = std::max(0, place - n), selA -= n, selB -= n, selOn = selOn && selA >= 0;
			takeGone = t.gone;
		}
		place = std::min(place, std::max(0, song().len - 1));
		if (selOn && drag == NONE) {
			selB = std::min(selB, end());
			for (Track& q : sel) {
				const int k = rowOf(q);
				if (k < 0 || tracks[k].inst != q.inst) { selOn = false; break; }
				q = tracks[k];
			}
			if (selA >= selB) selOn = false;
		}
		lookBlock();
		if (reveal > 0 && shown.id >= 0) {
			reveal--;
			float y = 0.f;
			for (const Track& t : tracks) {
				if (t.what == Track::MACHINE && t.id == shown.id) down = math::clamp(down, std::max(0.f, y + t.h + 4.f - lane().size.y), y);
				y += t.h + 4.f;
			}
		}
		if (follow && drag == NONE) {
			const bool plays = A().playing() && A().source() == tab;
			const double t = plays ? A().pos() : tab == Arr::TAKE && A().take.on ? song().len : -1.0;
			if (t >= 0.0 && (t > left + seen() * 0.9 || t < left)) left = std::max(0.0, t - seen() * (plays ? 0.1 : 0.7));
		}
	}
	void draw(const DrawArgs& a) override {
		if (viewGeneration != A().viewGeneration) return;
		vg = a.vg, zones.clear(), words.clear(), scrolls.clear();
		const float kRuler = ruler();
		const Song& s = song();
		const bool plays = A().playing(), mine = plays && A().source() == tab;
		kit::box(vg, box.zeroPos(), hex(kPanel), 0.f);
		float x = 16.f;
		const bool small = box.size.x < 880.f, tight = box.size.x < 1024.f;
		if (small) x = 6.f;  // a small window: the buttons before the title
		if (box.size.x >= 1190.f) text(vg, x, 23.5f, "ARRANGEMENT", 17.f, hex(kText), NVG_ALIGN_LEFT, true), x += 114.f;
		auto put = [&](float w, float y, const std::string& t, bool lit, Fn f, bool ok = true, NVGcolor c = hex(kAccent)) { btn(Rect(Vec(x, y), Vec(w, 28)), t, lit, std::move(f), ok, c), x += w + 5.f; };
		auto show = [this](Arr::Source t) { if (tab != t) tab = t, selOn = false, place = 0, left = 0.0, down = 0.f, follow = true; };
		put(small ? 94 : 118, 9, "WHAT I PLAY", tab == Arr::TAKE, [=] { show(Arr::TAKE); });
		put(small ? 49 : 82, 9, "SONG", tab == Arr::SONG, [=] { show(Arr::SONG); });
		if (!small) x += 8.f;
		put(small ? 57 : tight ? 70 : 142, 9, tight ? "● Keep" : "● Keep what I play", A().keeping(), [] { A().keeping(!A().keeping()); }, true, hex(kRed));
		put(small ? 66 : 92, 9, plays ? A().waiting() ? "Waiting…" : "Stop" : "Replay", plays, [=] { plays ? A().stop() : go(place); }, plays || !s.empty(), hex(kGreen));
		if (edits()) put(small ? 76 : tight ? 84 : 92, 9, again.phase == 1 ? "● Playing" : "● Play over", again.phase > 0, [this] { overPressed(); }, !s.empty() || again.phase, hex(kRed));
		const int n = A().hands();
		put(small ? 72 : tight ? 82 : 112, 9, n && !tight ? string::f("Take back (%d)", n) : "Take back", n > 0, [] { A().resume(); }, n > 0);
		put(small ? 44 : 64, 9, "Loop", s.loop, [this] {
			Song& q = song();
			if (!q.loop && q.loopB <= q.loopA) return say("Drag a zone on the bar numbers", true);
			q.loop = !q.loop, A().loopChanged(tab);
		});
		put(small ? 53 : 62, 9, "Follow", follow, [this] { follow = !follow; });
		btn(Rect(Vec(box.size.x - (small ? 110 : 156), 9), Vec(small ? 48 : 72, 28)), "Undo", false, [this] { takeBack(); }, edits() ? A().canUndo() : A().canUnwipe() && !mine);
		btn(Rect(Vec(box.size.x - (small ? 57 : 79), 9), Vec(small ? 50 : 63, 28)), "Close", false, [] { arrangement(false); });
		x = 16.f;
		if (tab == Arr::TAKE) {
			put(198, 44, selOn ? "Put the zone into the song" : "Put everything into the song", false, [this] { toPiece(); }, !s.empty());
			put(60, 44, "Clear", false, [] { A().wipe(); }, !s.empty() && !mine);
			put(66, 44, "Export", false, [this] { exportMenu(false, selOn ? selA : 0, selOn ? selB : 0); }, !s.empty());
		}
		else drawBand(), drawParts();
		const int32_t now = mine ? A().pos() : place;
		const std::string where = string::f("bar %d . %d", int(now / s.bar) + 1, int(now % s.bar / arr::kBeat) + 1) + (s.empty() ? "" : string::f("  of %d", s.bars()));
		text(vg, 16.f, kRuler + 9.5f, where, 13.f, hex(mine ? kText : kDim), NVG_ALIGN_LEFT, true, kNames - 8.f);
		if (tab == Arr::TAKE && box.size.x - x > 120.f) text(vg, x + 6.f, 58, "20 min: patterns, mix, sends, filter, drum mutes. No CORE EQ, inserts or FX edits.", 12.5f, hex(kFaint), NVG_ALIGN_LEFT, false, box.size.x - 22.f - x);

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
				words.push_back({t.name, name}), words.push_back({t.name + " line", Rect(Vec(r.pos.x, y), Vec(r.size.x, t.h))});
				kit::box(vg, name, hex(over(name) ? kHover : kRaised), 4.f);
				kit::box(vg, Rect(name.pos.plus(Vec(0, 4)), Vec(3, t.h - 8)), t.color, 1.f);
				const bool sub = t.what == Track::CURVE && t.set && !hand;  // where it is on the panel
				const Item* on = t.what == Track::MACHINE && t.h > 34.f ? H().find(t.id) : nullptr;
				const bool ch = on && !on->core && on->ch.index >= 0;  // (voies) its channel, under its name
				if (t.what == Track::MACHINE || t.what == Track::CURVE)  // the machines of one channel hold together
					if (const Item* m = H().find(t.id); m && !m->core && m->ch.index >= 0 && m->ch.many > 1) {
						const size_t j = size_t(&t - tracks.data()) + 1;
						const Item* next = j < tracks.size() && (tracks[j].what == Track::MACHINE || tracks[j].what == Track::CURVE) ? H().find(tracks[j].id) : nullptr;
						kit::box(vg, Rect(Vec(10.f, y), Vec(3.f, t.h + (next && !next->core && next->ch.index == m->ch.index ? 4.5f : 0.f))), hex(kDim), 0.f);
					}
				const float under = ch ? 64.f : 26.f;
				text(vg, t.what == Track::CURVE ? 30 : 26, y + (t.what == Track::AUDIO ? 14.f : (hand || sub || ch) && t.h > 34.f ? t.h / 2 - 7 : t.h / 2), t.name, t.what == Track::CURVE ? 12.5f : 13.5f, t.what == Track::MACHINE ? t.color : hex(kText), NVG_ALIGN_LEFT, true, kNames - 22.f - (hand && t.h < 34.f ? 34.f : 0.f) - (t.curves ? 26.f : 0.f));
				if (t.what == Track::AUDIO) audioName(t, name);
				if (sub) text(vg, 30, y + t.h / 2 + 9, t.set.where, 11.f, hex(kFaint), NVG_ALIGN_LEFT, false, kNames - 26.f);
				if (t.curves) {  // how many under it: folded, or not
					const bool shut = folded.count(t.id);
					const Rect q(Vec(name.pos.x + name.size.x - 28, y + t.h / 2 - 9), Vec(26, 18));
					text(vg, q.pos.x + 11, q.getCenter().y, string::f("%d", t.curves), 11.5f, hex(kDim), NVG_ALIGN_RIGHT);
					const Vec c(q.pos.x + 19, q.getCenter().y);
					nvgBeginPath(vg);
					if (shut) nvgMoveTo(vg, c.x - 2, c.y - 4), nvgLineTo(vg, c.x + 3, c.y), nvgLineTo(vg, c.x - 2, c.y + 4);
					else nvgMoveTo(vg, c.x - 4, c.y - 2), nvgLineTo(vg, c.x + 4, c.y - 2), nvgLineTo(vg, c.x, c.y + 3);
					nvgClosePath(vg), nvgFillColor(vg, hex(kDim)), nvgFill(vg);
					if (q.pos.y > r.pos.y && q.pos.y + q.size.y < r.pos.y + r.size.y) zones.push_back({q, [this, id = t.id] { if (!folded.erase(id)) folded.insert(id); }});
				}
				if (ch) {
					const Rect q(Vec(26, y + t.h - 17), Vec(34, 14));
					words.push_back({t.name + " channel", q});
					kit::box(vg, q, hex(over(q) ? kLine : kGround), 3.f), text(vg, q.getCenter().x, q.getCenter().y + 0.5f, string::f(on->ch.many > 1 ? "ch %d+" : "ch %d", on->ch.index + 1), 11.f, hex(on->ch.many > 1 ? kText : kDim), NVG_ALIGN_CENTER, true, 32.f);
					if (q.pos.y > r.pos.y && q.pos.y + q.size.y < r.pos.y + r.size.y) zones.push_back({q, [id = t.id] { channelMenuOf(id); }});
				}
				if (t.what == Track::MACHINE && t.h > 34.f && !hand && seqOff(t.id)) {  // the clock runs, its steps do not play
					const Rect q(Vec(under, y + t.h - 17), Vec(58, 14));
					words.push_back({t.name + " SEQ OFF", q});
					kit::box(vg, q, hex(kRed), 3.f), text(vg, q.getCenter().x, q.getCenter().y + 0.5f, seqOff(t.id) == 2 ? "next bar" : "SEQ OFF", 11.f, hex(kGround), NVG_ALIGN_CENTER, true);
					if (q.pos.y > r.pos.y && q.pos.y + q.size.y < r.pos.y + r.size.y) zones.push_back({q, [id = t.id] { seqOn(id); }});
				}
				if (hand) t.h > 34.f ? text(vg, under, y + t.h / 2 + 9, "by hand", 11.f, hex(kRed)) : text(vg, 16 + kNames - 12, y + t.h / 2, "hand", 11.f, hex(kRed), NVG_ALIGN_RIGHT);
				nvgSave(vg);
				nvgIntersectScissor(vg, r.pos.x, y, r.size.x, t.h);
				row(t, Rect(Vec(r.pos.x, y), Vec(r.size.x, t.h)));
				if (selOn && selected(t)) {
					const Rect q(Vec(xOf(selA), y), Vec(xOf(selB) - xOf(selA), t.h));
					kit::box(vg, q, hex(kText, 0.10f), 3.f), frame(vg, q, hex(kText, 0.9f), 3.f, 1.4f);
					if (drag == MOVE && moved && !alone()) {
						const Rect g(Vec(xOf(dragTo), y), q.size);
						kit::box(vg, g, hex(kAccent, 0.25f), 3.f), frame(vg, g, hex(kAccent), 3.f, 1.4f);
					}
				}
				if (drag == MOVE && moved && alone() && rowOf(t) == dragRow) {
					const Rect g(Vec(xOf(dragTo), y), Vec(xOf(selB) - xOf(selA), t.h));
					kit::box(vg, g, hex(kAccent, 0.25f), 3.f), frame(vg, g, hex(kAccent), 3.f, 1.4f);
				}
				if (drag == STRETCH && moved && dragTrack >= 0 && dragTrack < int(tracks.size()) && tracks[dragTrack].same(t)) frame(vg, Rect(Vec(xOf(blockA), y), Vec(xOf(dragTo) - xOf(blockA), t.h)), hex(kAccent), 3.f, 1.6f);
				nvgRestore(vg);
			}
			y += t.h + 4.f, all += t.h + 4.f;
		}
		if (edits()) {
			const Rect q(Vec(16, y), Vec(kNames - 6, 24));
			if (q.pos.y > r.pos.y - 1.f && q.pos.y + q.size.y < r.pos.y + r.size.y + 1.f) btn(q, "+ Audio track", false, [this] { addTrack(); });
			all += 28.f;
		}
		downMax = std::max(0.f, all - r.size.y), down = std::min(down, downMax);
		if (s.empty()) {
			std::vector<std::string> l;
			if (tab == Arr::TAKE) l = {"Nothing kept yet.", "Press play and perform: everything you change is written here."};
			else
				l = {"Two ways to a song, and they mix.",
				     "Play, then take what you like from the band above: drag it down here.",
				     "Or build it: drag a pattern from below onto the line of its machine. Double click a line: an empty block, its notes open.",
				     "Space, or Replay above, plays the song from the white line."};
			float w = 0.f;
			for (size_t k = 0; k < l.size(); k++) w = std::max(w, textW(vg, l[k], k ? 14.f : 15.f, !k));
			const Rect q(Vec(r.getCenter().x - w / 2 - 18, r.pos.y + 50), Vec(w + 36, 18 + 22 * l.size()));
			kit::box(vg, q, hex(kPanel, 0.92f), 6.f);
			for (size_t k = 0; k < l.size(); k++) text(vg, r.getCenter().x, q.pos.y + 20 + 22 * k, l[k], k ? 14.f : 15.f, hex(k ? kDim : kText), NVG_ALIGN_CENTER, !k, r.size.x - 8.f);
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
		if (const float h = panelH(); h > 0.f) panelDraw(*this, Rect(Vec(12.f, box.size.y - h), Vec(box.size.x - 24.f, h - 6.f)));
		drawCarry();
		OpaqueWidget::draw(a);
	}
};
#include "ArrangePanel.hpp"

static ArrangePage* arrPage = nullptr;

widget::Widget* createArrangement() { return arrPage = new ArrangePage; }
bool arrangementOpen() { return arrOpen; }
std::string arrangementBlock(std::string& waits) { return arrOpen && arrPage && arrPage->tab == Arr::SONG ? arrPage->blockSays(waits) : ""; }
bool arrangementRests(int64_t id) {
	const Lane* l = A().playing() ? A().song.find(arr::PATTERN, id) : nullptr;
	return l && l->at(A().pos()) == arr::kStop;
}
void arrangementToBlock() {
	if (arrPage && arrPage->shown.id >= 0) arrPage->go(arrPage->shown.a);
}
std::string arrangementCounter() {
	if (!A().playing()) return {};
	const int t = std::max(0, A().pos()), bar = std::max(1, A().source() == Arr::SONG ? A().song.bar : A().take.s.bar);
	return string::f("%d . %d", t / bar + 1, t % bar / arr::kBeat + 1);
}
bool arrangementSpace() {
	if (!arrOpen || !arrPage || !arrPage->edits() || A().song.empty() || T().running.load()) return false;
	return arrPage->go(arrPage->place), true;
}
void arrangementShown(bool on) {
	arrOpen = on;
	if (arrPage) arrPage->shown.id = -1;
	if (!on || !arrPage) return;
	arrPage->follow = true, arrPage->selOn = false;
	if (A().take.s.empty() && !A().song.empty()) arrPage->tab = Arr::SONG;
}
bool arrangementKey(const widget::Widget::HoverKeyEvent& e) { return arrOpen && arrPage && arrPage->key(e); }
/// A setting turned with the mouse: a cell of a panel, a knob of a panel.
static void panelTouched(int64_t module, int setting, float was) {
	const Item* i = H().find(module);
	auto* inst = i && !i->core ? dynamic_cast<Instrument*>(i->m) : nullptr;
	appcore::Touch t;
	t.module = module, t.was = was;
	if (inst && appeng::settingTurned(inst, setting, t.was, t.how, t.key)) appcore::Touched::get().post(t);
}
/// "Learn a MIDI knob", in the menu of a setting: LEARN waits for the knob, on the page MIDI.
static void learnTouched(int64_t module, int setting) {
	const Item* i = H().find(module);
	auto* inst = i && !i->core ? dynamic_cast<Instrument*>(i->m) : nullptr;
	float v = 0.f;
	uint8_t how = 0;
	int32_t key = -1;
	if (!inst || !appeng::settingTurned(inst, setting, v, how, key)) return H().notice("This setting cannot be learnt. Put it on LIVE 1-8: a knob learnt there turns it");
	control::pick(module, how, key);
	shell::page(7);
}
static void knobTouched() {
	static const void* held = nullptr;
	static float last = 0.f;
	auto* w = dynamic_cast<app::ParamWidget*>(APP->event->getDraggedWidget());
	auto* inst = w && w->module ? dynamic_cast<Instrument*>(w->module) : nullptr;
	const engine::ParamQuantity* q = inst && w->paramId >= 0 ? inst->paramQuantities[w->paramId] : nullptr;
	if (!q || !(q->maxValue > q->minValue)) return void(held = nullptr);
	const float now = inst->params[w->paramId].getValue();
	if (held != w) {
		const auto& m = core::AllScenes::get().mouse;  // what it was right before the press
		held = w, last = m.module.load() == inst->id && m.param.load() == w->paramId ? m.from.load() : now;
	}
	if (now == last) return;
	appcore::Touch t;
	t.module = inst->id, t.key = w->paramId, t.how = core::MK_PARAM, t.was = math::clamp((last - q->minValue) / (q->maxValue - q->minValue), 0.f, 1.f);
	appcore::Touched::get().post(t);
	last = now;
}
void arrangementStep() {
	facade::AppLinks::get().touch = panelTouched, facade::AppLinks::get().learn = learnTouched, facade::AppLinks::get().live = control::live;
	knobTouched();
	std::vector<Arr::Machine> v;
	for (Item& i : H().items) {
		Arr::Machine m;
		m.id = i.id, m.m = i.m, m.name = i.core ? "MASTER" : i.name;
		m.inst = i.core ? nullptr : dynamic_cast<Instrument*>(i.m);
		m.channel = i.ch.index;
		m.level = i.core ? appcore::coreParams().master : i.ch.level, m.mute = i.ch.mute, m.whole = i.ch.whole, m.solo = i.ch.solo;
		if (m.inst || m.level >= 0) v.push_back(m);
	}
	W().place(APP->patch->path, H().recordings());
	A().step(H().core ? H().core->m : nullptr, v);
	static int takes = 0;
	if (A().audioTakes != takes) takes = A().audioTakes, H().notice(A().audioSaid);
	static std::set<std::string> gone;  // the files that are not there: said once
	static int often = 0;
	if (++often % 60 == 0 && W().ready()) {
		std::set<std::string> now;
		for (const arr::AudioClip& c : A().song.audio.clips) if (const auto s = W().sound(c.file); s->state.load() == appeng::Sound::MISSING) now.insert(c.file);
		std::string first;
		for (const std::string& f : now) if (!gone.count(f) && first.empty()) first = f;
		if (!first.empty()) H().notice(system::getFilename(first) + ": " + W().sound(first)->why + (now.size() > 1 ? string::f(", and %d more", int(now.size()) - 1) : "") + ". Its place is kept in the song: put the file back, or right click it", true);
		gone = std::move(now);
	}
	if (A().ended()) H().notice(A().source() == Arr::SONG ? "End of song" : "End of take. Live playback continues");
	if (A().cleared()) H().notice("The time signature changed: what you play is kept from here");
}

// ------------------------------------------------------------------- the tests

/// Two seconds of a sine, to shake.
static void testWav(const std::string& path) {
	FILE* f = std::fopen(path.c_str(), "wb");
	if (!f) return;
	const uint32_t rate = 44100, n = 2 * rate, head[] = {0x46464952, 36 + n * 2, 0x45564157, 0x20746d66, 16, 0x00010001, rate, rate * 2, 0x00100002, 0x61746164, n * 2};
	std::fwrite(head, 4, 11, f);
	for (uint32_t k = 0; k < n; k++) {
		const int16_t v = int16_t(9000.0 * std::sin(2.0 * M_PI * 220.0 * k / rate));
		std::fwrite(&v, 2, 1, f);
	}
	std::fclose(f);
}
/// The robot: a file laid at that bar (0: the first). `bpm` 0: as it is found. It is there some images later: arrangementAudio().
void arrangementLay(const std::string& path, int track, int bar) {
	if (!arrPage) return;
	arrPage->tab = Arr::SONG;
	arrPage->lay(track, int32_t(bar * arrPage->bar()), {path});
}
/// What is on the audio tracks, a line each; "…": a file is still being read.
void arrangementSwap(int a, int b) {
	bool any = false;
	for (arr::AudioTrack& t : A().song.audio.tracks)
		if (t.on && (t.channel == a || t.channel == b)) t.channel = t.channel == a ? b : a, any = true;
	if (any) A().changed();
}
std::string arrangementAudio() {
	if (arrPage && (!arrPage->drops.empty() || !W().ready())) return "…";
	std::string r;
	for (const arr::AudioClip& c : A().song.audio.clips)
		r += string::f("%s%d %s %d+%d in %d loop %d bpm %.5g%s ch %d", r.empty() ? "" : " | ", c.track + 1, system::getStem(c.file).c_str(), int(c.t), int(c.len), int(c.in), int(c.loop), c.bpm, c.follow ? "" : " own speed", A().song.audio.tracks[c.track].channel + 1)
		     + (W().sound(c.file)->ready() ? "" : " missing");
	return r;
}
void arrangementShake(int a, int b, int c) {
	if (!arrPage) return;
	Song& s = A().song;
	const int32_t t = b % 24 * 96, n = (1 + c % 8) * 48;
	auto some = [&](const Lane& l) { return (l.id + b) % 3 != 0; };
	switch (a % 22) {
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
		case 12: {  // a curve on any setting of any machine
			std::vector<Track> m;
			for (const Track& q : arrPage->tracks) if (q.what == Track::MACHINE && q.inst) m.push_back(q);
			if (m.empty()) break;
			const Track& q = m[b % m.size()];
			const auto all = appeng::settingsOf(q.inst);
			if (all.empty()) break;
			const appeng::Setting& k = all[c % all.size()];
			A().keep(), arrPage->start(s);
			s.lane(Lane{arr::CONTROL, q.id, q.name, {}, k.key, k.how, k.name}).write(t, t + n, {{0, (c % 10) / 9.f, b % 3 ? int8_t(0) : arr::kHold}, {n / 2, (b % 7) / 6.f, 40}, {n - 1, (c % 5) / 4.f, 0}});
			A().changed();
			break;
		}
		case 13: {
			std::vector<Track> m;
			for (const Track& q : arrPage->tracks) if (q.lines()) m.push_back(q);
			if (m.empty() || !arrPage->edits()) break;
			const Track q = m[c % m.size()];
			arrPage->select(t, t + n, {q}), b % 3 ? arrPage->ramp(q, b % 2) : arrPage->fewer(q);
			break;
		}
		case 14: arrPage->drawing = b % 2, arrPage->folded.clear(); break;
		case 15: {  // a piece of sound anywhere
			const std::string f = system::join(asset::user(""), "essai_audio.wav");
			if (!system::exists(f)) testWav(f);
			A().keep(), arrPage->start(s);
			int q = b % arr::kAudioTracks;
			if (!s.audio.tracks[q].on) q = arrPage->newTrack(s);
			if (q >= 0) {
				arr::AudioClip k;
				k.track = q, k.t = t + b % 7, k.len = n + c % 50, k.file = c % 11 ? f : "not there.wav", k.in = c % 90, k.loop = b % 3 ? 0 : 12 + c % 200, k.bpm = 70 + c % 120, k.follow = b % 4;
				if (k.loop) k.in %= k.loop;
				k.fadeIn = b % 2 ? 0 : n / 4, k.fadeOut = c % 2 ? 0 : n / 4, s.put(k);
			}
			A().changed();
			break;
		}
		case 16: {
			if (s.audio.clips.empty()) break;
			const arr::AudioClip k = s.audio.clips[size_t(b) % s.audio.clips.size()];
			const Arr::Source was = arrPage->tab;
			arrPage->tab = Arr::SONG;
			if (c % 4 == 0) A().keep(), s.audio.split(k.track, k.t + k.len / 2), A().changed();
			else if (c % 4 == 1) arrPage->retimed(k, 60 + b % 140, !k.follow);
			else if (c % 4 == 2) arrPage->change(k, [&](arr::AudioClip& x) { x.gain = float(b % 24 - 12), x.muted = b % 5 == 0; });
			else arrPage->sel = {}, arrPage->change(k, [&](arr::AudioClip& x) { x.t = t, x.track = b % arr::kAudioTracks; });
			arrPage->tab = was;
			break;
		}
		case 17: A().keep(), c % 3 ? void(s.audio.tracks[b % arr::kAudioTracks].channel = c % 16) : s.audio.remove(b % arr::kAudioTracks), A().changed(); break;
		case 18: arrPage->tab = Arr::SONG, arrPage->place = std::min(t, std::max(0, s.len - 1)), arrPage->selOn = false, arrPage->namePart(c % 5 ? ArrangePage::partNames()[size_t(c) % 8] : ""); break;
		case 19: if (!s.empty()) arrPage->tab = Arr::SONG, arrPage->moveBars(s.floorBar(std::min(t, s.len - 1)), s.ceilBar(std::min(t + n, s.len)), s.floorBar(c % 30 * 96), b % 2); break;
		case 20: arrPage->tab = Arr::SONG, arrPage->selOn = false, b % 2 ? arrPage->tidyHand(c % 2 ? arr::kBeat : s.bar) : arrPage->fewerAll(); break;
		case 21: arrPage->tab = Arr::SONG, arrPage->lastBars(1 + c % 12), arrPage->putPassage(arrPage->bandA, arrPage->bandB, b % 3 ? t : -1), arrPage->panel.tab = Panel::Tab(b % Panel::kTabs); break;
	}
}

/// Eight bars moved here and there, taken into the piece, played back, compared.
bool arrangementTest() {
	static int phase = 0, k = 0, frames = 0, bad = 0;
	static int32_t from = 0;
	static Item m[2];
	static Song kept;
	static appeng::Setting knob;  // one of the second machine, turned by a hand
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
			knob = appeng::Setting();
			if (auto* i = dynamic_cast<Instrument*>(m[1].m)) {
				const auto all = appeng::settingsOf(i);
				for (const appeng::Setting& c : all) if (!knob && c.how == core::MK_PARAM && !c.steps) knob = c;
				line(string::f("%s : %d réglages, tourné : %s (%s)", m[1].name.c_str(), int(all.size()), knob.name.c_str(), knob.where.c_str()), !all.empty());
			}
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
			if (knob && tick >= 96 * 2 + 20 && tick < 96 * 3 + 20) {  // a bar of it, up
				const engine::ParamQuantity* q = p->paramQuantities[knob.key];
				appcore::Touch t;
				t.module = m[1].id, t.key = knob.key, t.how = knob.how, t.was = appeng::settingNow(p, knob.how, knob.key);
				appcore::Touched::get().post(t);
				APP->engine->setParamValue(p, knob.key, q->minValue + (q->maxValue - q->minValue) * (0.2f + 0.6f * float(tick - 96 * 2 - 20) / 96.f));
			}
			if (tick < 96 * 8 + 6) return false;
			arrPage->select(0, 96 * 8, arrPage->tracks), arrPage->toPiece();
			kept = A().song;
			line(string::f("pris : %d mesures, %d pistes, %d changements", kept.bars(), int(kept.lanes.size()), int(kept.events())), kept.bars() == 8 && kept.events() > 12);
			if (knob) {
				const Lane* l = kept.find(arr::CONTROL, m[1].id, knob.key, knob.how);
				line(string::f("la courbe du bouton : %d points, « %s »", l ? int(l->ev.size()) : 0, l ? l->what.c_str() : ""), l && l->ev.size() > 1 && l->ev.size() < 40 && std::fabs(l->at(96 * 3 - 28) - 0.5f) < 0.05f);
			}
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
				const Lane* q = t.find(l.kind, l.id, l.key, l.how);
				if (l.kind == arr::CONTROL) {  // a line: its values, not its points
					float off = q ? 0.f : 1.f;
					for (int32_t x = 0; q && x < kept.len; x += 6)
						if (const float v = l.at(x); v >= 0.f && x > 3 && l.at(x - 3) >= 0.f && l.at(x + 3) >= 0.f) off = std::max(off, std::fabs(q->at(from + x) - v));
					line(string::f("%s : courbe relue, écart %.3f", l.what.c_str(), off) + (off > 0.03f ? "\n     joué  " + arr::toText(l.ev) + "\n     relu  " + arr::toText(q ? q->read(from, from + kept.len) : std::vector<arr::Ev>()) : ""), off <= 0.03f);
					continue;
				}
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
