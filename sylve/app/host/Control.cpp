#include "Control.hpp"
#include "Host.hpp"
#include "Keys.hpp"
#include "StaticPlugin.hpp"
#include "../engine/Arrangement.hpp"
#include "../engine/Setting.hpp"
#include "../../src/core/AppBridge.hpp"
#include "../../src/core/AppTouch.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/RackMacro.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/core/SongLink.hpp"
#include "../../src/core/SpscQueue.hpp"
#include <rack.hpp>
#include <atomic>
#include <memory>

using namespace rack;

namespace control {
static core::Transport& T() { return core::Registry::get().transport; }
static host::Host& H() { return host::get(); }
static constexpr float kSlow = 60.f, kFast = 200.f;  // the tempo from end to end of a knob

// --------------------------------------------------------------- audio thread

struct Row {
	uint32_t tag = 0;
	uint8_t channel = 0, cc = 0, how = 0;
	Way way = ABSOLUTE;
	Kind kind = SETTING;
	int64_t id = -1;            // the machine, or Core
	Module* m = nullptr;
	Instrument* inst = nullptr;
	int32_t key = -1;           // the setting, the param of Core, the macro
	int steps = 0;
	float lo = 0.f, hi = 1.f;
	// as it goes
	float last = -1.f, v0 = 0.f, n0 = 0.f, out = 0.f;
	int64_t wrote = INT64_MIN / 2;
	bool down = false;
};
struct Plan {
	std::vector<Row> rows;
	Module* core = nullptr;
	int64_t coreId = -1;
};
static SpscQueue<Event, 512> fromKeys;
static SpscQueue<Event, 1024> toUi;
static std::atomic<bool> learning_{false};
static std::atomic<uint32_t> recAsks{0};
static std::atomic<int64_t> shown_{-1};  // the machine the LIVE controls turn

void post(const Event& e) { fromKeys.push(e); }

struct Ctl : appeng::Listener {
	std::atomic<Plan*> next_{nullptr};
	SpscQueue<Plan*, 16> dead;
	Plan *plan = nullptr, *stuck = nullptr;
	int asked = -1;
	uint32_t askedLandings = 0;
	int64_t askedAt = 0;

	static bool there(int64_t id, Module* m) { return m && APP->engine->getModule_NoLock(id) == m; }
	static int turned(Way w, int v) { return w == TWOS ? (v < 64 ? v : v - 128) : w == OFFSET ? v - 64 : v & 64 ? -(v & 63) : v & 63; }

	float read(const Row& r) const {  // < 0: not there
		switch (r.kind) {
			case SETTING: return appeng::settingRead(r.inst, r.how, r.key);
			case TEMPO: return math::clamp((T().bpm.load() - kSlow) / (kFast - kSlow), 0.f, 1.f);
			case MACRO: return appcore::macroNow(r.m, r.key);
			default: return math::clamp((r.m->params[r.key].getValue() - r.lo) / (r.hi - r.lo), 0.f, 1.f);
		}
	}
	void write(const Row& r, float v, float was) {
		switch (r.kind) {
			case SETTING: {
				appcore::Touch t;
				t.module = r.id, t.key = r.key, t.how = r.how, t.was = was;
				appcore::Touched::get().post(t);  // the arrangement keeps it, as any hand's
				appeng::settingWrite(r.inst, r.how, r.key, v);
				break;
			}
			case TEMPO: T().askBpm(kSlow + v * (kFast - kSlow)); break;
			case MACRO: appcore::arrange(r.m, appcore::ARR_MACRO, r.key, v); break;
			default: r.m->params[r.key].setValue(r.lo + (r.steps ? std::round(v * r.steps) / r.steps : v) * (r.hi - r.lo));
		}
	}
	/// The scene of the rack after the one that plays, or before it, among those where a machine has something.
	void scene(int by, int64_t frame) {
		if (!there(plan->coreId, plan->core)) return;
		uint32_t used = 0;
		core::Registry::get().forEach([&](Instrument* i) { used |= i->patterns.used.load(); });
		const core::SongLink& s = core::SongLink::get();
		const uint32_t landings = s.landings.load();
		// pressed twice before the bar: two scenes further
		int from = asked >= 0 && landings == askedLandings && frame - askedAt < int64_t(10.f * APP->engine->getSampleRate()) ? asked : s.playing.load();
		if (from < 0) from = by > 0 ? -1 : 32;
		for (int k = 1; k <= 32; k++) {
			const int n = ((from + by * k) % 32 + 32) % 32;
			if (!(used >> n & 1u)) continue;
			appcore::arrange(plan->core, appcore::ARR_SCENE, n, T().running.load() ? 1.f : 0.f);
			asked = n, askedLandings = landings, askedAt = frame;
			return;
		}
	}
	void turn(Row& r, int value, int64_t frame) {
		const float v = float(value) / 127.f, last = r.last;
		r.last = v;
		const bool spins = r.way == TWOS || r.way == OFFSET || r.way == SIGN;
		const int by = spins ? turned(r.way, value) : 0;
		bool press = r.way == LATCH;
		if (!spins && !press) {
			const bool down = r.way == BUTTON ? value > 0 : value >= 64;
			press = down && !r.down, r.down = down;
		}
		if (r.kind >= PLAY) {
			if (r.kind == NEXT || r.kind == PREVIOUS) {
				if (spins ? by != 0 : press) scene(spins ? (by > 0 ? 1 : -1) : r.kind == NEXT ? 1 : -1, frame);
			}
			else if (press && r.kind == PLAY) T().askRun(!T().running.load());
			else if (press) recAsks.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		if (r.kind == LIVE) {  // as an encoder of Note: detents, of the machine shown now
			const int64_t id = shown_.load(std::memory_order_relaxed);
			auto* inst = id >= 0 ? dynamic_cast<Instrument*>(APP->engine->getModule_NoLock(id)) : nullptr;
			const int d = spins ? by : r.way == BUTTON || r.way == LATCH ? int(press) : last < 0.f ? 0 : int(std::lround((v - last) * 127.f));
			if (inst && d) inst->askLiveTurn(r.key, d, false);
			return;
		}
		if (!there(r.id, r.m)) return;
		const bool fresh = frame - r.wrote < 2048;  // Core takes a macro, a tempo, at its next turn: what was asked stands
		const float now = fresh ? r.out : read(r);
		if (!(now >= 0.f)) return;
		float out = now;
		if (r.way == BUTTON || r.way == LATCH) {
			if (!press) return;
			out = r.steps ? float((int(std::lround(now * r.steps)) + 1) % (r.steps + 1)) / r.steps : now > 0.5f ? 0.f : 1.f;
		}
		else if (spins) out = math::clamp(now + by * (r.steps ? 1.f / r.steps : r.kind == TEMPO ? 1.f / (kFast - kSlow) : 0.01f), 0.f, 1.f);
		else {
			// no jump: from where the setting is, the whole travel, in step with the knob
			if (last < 0.f || (!fresh && std::fabs(now - r.out) > (r.steps ? 0.6f / r.steps : 0.01f))) r.v0 = last < 0.f ? v : last, r.n0 = now;
			out = core::macroResorb(v, r.v0, r.n0, 0.f, 1.f);
			if (std::fabs(out - v) < 0.004f) r.v0 = r.n0 = out = v;
		}
		if (std::fabs(out - now) > 1e-5f) write(r, out, now), r.wrote = frame;
		r.out = out;
	}
	void quantum(int64_t frame, int) override {
		if (stuck && dead.push(stuck)) stuck = nullptr;
		if (!stuck && next_.load(std::memory_order_relaxed)) {
			stuck = plan, plan = next_.exchange(nullptr, std::memory_order_acq_rel);
			if (stuck && dead.push(stuck)) stuck = nullptr;
		}
		const bool off = learning_.load(std::memory_order_relaxed);
		for (Event e; fromKeys.pop(e);) {
			toUi.push(e);
			if (off || !plan) continue;
			for (Row& r : plan->rows)
				if (r.cc == e.cc && r.channel == e.channel && r.tag == e.tag) turn(r, e.value, frame);
		}
	}
};
static Ctl& ctl() {
	static Ctl* c = new Ctl;  // never destroyed, as the arrangement
	return *c;
}
appeng::Listener& get() { return ctl(); }

// ------------------------------------------------------------------ UI thread

static const char* const kWays[WAYS] = {"Knob or fader", "Endless encoder (1 / 127)", "Endless encoder (65 / 63)", "Endless encoder (1 / 65)", "Button: 127, then 0", "Button: one message a press"};
static const char* const kKinds[KINDS] = {"setting", "level", "pan", "mute", "solo", "send", "master", "return", "swing", "tempo", "macro", "live", "play", "rec", "next", "previous"};
const char* wayName(int w) { return kWays[math::clamp(w, 0, WAYS - 1)]; }
uint32_t tagOf(const std::string& s) {
	uint32_t h = 2166136261u;
	for (char c : s) h = (h ^ uint8_t(c)) * 16777619u;
	return h ? h : 1u;
}

/// What a map is in this session.
struct Live {
	int64_t id = -1;
	Module* m = nullptr;
	Instrument* inst = nullptr;
	appeng::Setting s;
	int param = -1;
};
static std::vector<Map> maps_;
static std::vector<Live> live_;
static uint32_t version = 1;

static host::Item* itemOf(const Target& t) {
	for (host::Item& i : H().items)
		if (i.nth == t.nth && i.m->model->slug == t.slug) return &i;
	return nullptr;
}
static Target of(const host::Item& i, Kind k, const char* name, int arg = 0) {
	Target t;
	t.kind = k, t.slug = i.m->model->slug, t.nth = i.nth, t.arg = arg, t.name = name;
	return t;
}
static Target own(Kind k, const std::string& name, int arg = 0) {
	Target t;
	t.kind = k, t.name = name, t.arg = arg;
	return t;
}
/// The param of Core that holds it, -1 = none.
static int paramOf(const Target& t) {
	const appcore::CoreParams c = appcore::coreParams();
	switch (t.kind) {
		case MASTER: return c.master;
		case SWING: return c.swing;
		case RETURN: return appcore::returnParam(t.arg);
		case LEVEL: case PAN: case MUTE: case SOLO: case SEND: break;
		default: return -1;
	}
	const host::Item* i = itemOf(t);
	if (!i || i->ch.index < 0) return -1;
	return t.kind == LEVEL ? i->ch.level : t.kind == PAN ? i->ch.pan : t.kind == MUTE ? i->ch.mute : t.kind == SOLO ? i->ch.solo : appcore::sendParam(t.arg, i->ch.index);
}
/// The session moved, or the maps: the audio thread has the new ones at its next turn.
static void sync() {
	static uint64_t was = 0;
	uint64_t h = version;
	auto mix = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
	for (const host::Item& i : H().items) mix(uint64_t(i.id)), mix(uint64_t(uintptr_t(i.m))), mix(uint64_t(i.ch.index + 1)), mix(uint64_t(i.ch.level + 1)), mix(uint64_t(i.ch.mute + 1));  // (voies) its mute is its own on a channel it shares
	Ctl& c = ctl();
	for (Plan* p; c.dead.pop(p);) delete p;
	if (h == was) return;
	was = h;
	auto plan = std::make_unique<Plan>();
	if (H().core) plan->core = H().core->m, plan->coreId = H().core->id;
	live_.assign(maps_.size(), Live());
	for (size_t n = 0; n < maps_.size(); n++) {
		const Map& m = maps_[n];
		Live& l = live_[n];
		Row r;
		r.tag = tagOf(m.device), r.channel = uint8_t(m.channel), r.cc = uint8_t(m.cc), r.way = m.way, r.kind = m.to.kind;
		if (m.to.kind == SETTING) {
			host::Item* i = itemOf(m.to);
			l.inst = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
			if (!l.inst) continue;
			l.s = appeng::settingOf(l.inst, m.to.how, m.to.key);
			if (!l.s) continue;
			l.id = i->id, l.m = i->m;
			r.inst = l.inst, r.how = m.to.how, r.key = m.to.key, r.steps = l.s.steps;
		}
		else {
			if (!H().core) continue;
			l.id = H().core->id, l.m = H().core->m;
			if (m.to.kind == MACRO) r.key = math::clamp(m.to.arg, 0, appcore::kMacros - 1);
			else if (m.to.kind == LIVE) r.key = math::clamp(m.to.arg, 0, 7);
			else if (m.to.kind != TEMPO && m.to.kind < PLAY) {
				l.param = r.key = paramOf(m.to);
				engine::ParamQuantity* q = r.key >= 0 ? l.m->getParamQuantity(r.key) : nullptr;
				if (!q || !(q->maxValue > q->minValue)) {
					l.m = nullptr;
					continue;
				}
				r.lo = q->minValue, r.hi = q->maxValue, r.steps = m.to.kind == MUTE || m.to.kind == SOLO ? 1 : 0;
			}
		}
		r.id = l.id, r.m = l.m;
		plan->rows.push_back(r);
	}
	delete c.next_.exchange(plan.release(), std::memory_order_acq_rel);
}

const std::vector<Map>& maps() { return maps_; }
void way(int n, Way w) {
	if (n >= 0 && n < int(maps_.size())) maps_[n].way = w, version++;
}

// --- LEARN: a setting turned and a control moved, in the order one likes

struct Learn {
	bool target = false, heard = false;
	Target to, done;          // done: the last one learnt
	double doneAt = -1e9, toAt = -1e9, heardAt = -1e9;
	Event e;
	int last = -1;            // its map: what it sends is looked at a little longer
	Event lastE;
	std::vector<uint8_t> sent;
	uint32_t turns = 0;
	std::vector<std::pair<Target, float>> was;  // of Core
	int eight = -1;           // LIVE 1 to 8 asked one after the other: the one it waits for
	std::string said;
};
static Learn L;
static bool same(const Event& a, const Event& b) { return a.tag == b.tag && a.channel == b.channel && a.cc == b.cc; }
static std::string label(const Target& t) {
	if (t.kind > SEND) return t.name;
	const host::Item* i = itemOf(t);
	plugin::Model* m = i ? nullptr : plugin::getModel("PushRack", t.slug);
	return (i ? i->name : m ? host::label(m) + (t.nth ? " " + std::to_string(t.nth + 1) : "") : t.slug) + " " + t.name;
}
static std::string called(int channel, int cc) { return string::f("CC %d", cc) + (channel ? string::f(" ch. %d", channel + 1) : ""); }

/// What sends such values. -1: cannot be said yet.
static int guess(const std::vector<uint8_t>& s, bool over) {
	if (s.empty()) return -1;
	bool ends = true, low = false, above = false, below = false;
	int again = 0;
	for (size_t k = 0; k < s.size(); k++) {
		const int v = s[k];
		ends = ends && (v == 0 || v == 127);
		low = low || (v >= 1 && v <= 10), above = above || (v >= 65 && v <= 74), below = below || (v >= 54 && v <= 63);
		again += k && s[k - 1] == s[k];
	}
	const bool small = std::all_of(s.begin(), s.end(), [](int v) { return v != 0 && v != 64 && (v <= 10 || v >= 118 || (v >= 54 && v <= 74)); });
	if (small && s.size() >= 3 && again * 2 >= int(s.size()) - 1) return below ? OFFSET : low && above ? SIGN : above ? OFFSET : TWOS;
	if (ends) {
		if (std::find(s.begin(), s.end(), 0) != s.end() && std::find(s.begin(), s.end(), 127) != s.end()) return BUTTON;
		return over && s.back() == 127 ? LATCH : BUTTON;
	}
	return s.size() >= 3 || over ? ABSOLUTE : -1;
}
static void look(bool over) {
	if (L.last < 0 || L.last >= int(maps_.size())) return;
	if (const int w = guess(L.sent, over); w >= 0 && w != maps_[L.last].way) way(L.last, Way(w));
}
static Target liveOf(int slot) { return own(LIVE, string::f("LIVE %d of the machine shown", slot + 1), slot); }
static void marry() {
	if (!L.target || !L.heard) return;
	Map m;
	m.device = keys::nameOf(L.e.tag), m.channel = L.e.channel, m.cc = L.e.cc, m.to = L.to;
	L.heard = false;
	if (m.device.empty()) return;  // unplugged since
	maps_.erase(std::remove_if(maps_.begin(), maps_.end(), [&](const Map& x) { return x.device == m.device && x.channel == m.channel && x.cc == m.cc; }), maps_.end());
	maps_.push_back(m), live_.clear(), version++;  // live_ follows at the next sync()
	L.target = false, L.done = L.to, L.last = int(maps_.size()) - 1, L.lastE = L.e, L.doneAt = L.toAt = system::getTime();
	L.said = called(m.channel, m.cc) + ": " + label(m.to) + ". The next one?";
	look(false);
	if (L.eight >= 0) {
		L.eight = L.eight < 7 ? L.eight + 1 : -1;
		if (L.eight >= 0) L.to = liveOf(L.eight), L.target = true;
		else L.said = "The eight knobs turn LIVE 1 to 8 of the machine shown. Click LEARN to finish.";
	}
}
void pick(const Target& t) {
	if (!learning()) learn(true);
	L.to = t, L.target = true, L.eight = -1, L.said.clear();
	marry();
}
void pick(int64_t machine, uint8_t how, int32_t key) {
	for (const host::Item& i : H().items) {
		Instrument* k = i.id == machine ? dynamic_cast<Instrument*>(i.m) : nullptr;
		const appeng::Setting s = k ? appeng::settingOf(k, how, key) : appeng::Setting();
		if (!s) continue;
		Target t = of(i, SETTING, s.name.c_str());
		t.how = how, t.key = key;
		return pick(t);
	}
}
void eight() {
	if (!learning()) learn(true);
	L.heard = false, L.to = liveOf(0), L.target = true, L.eight = 0, L.said.clear();
}
int asking() { return learning() ? L.eight : -1; }
void shown(int64_t machine) { shown_.store(machine, std::memory_order_relaxed); }
static void touched(const Target& t) {
	const double now = system::getTime();
	if (L.done.same(t) && !L.target && now - L.toAt < 1.0) return void(L.toAt = now);  // the same gesture goes on
	pick(t);
}
void live(int slot) {
	if (learning() && slot >= 0 && slot < 8) touched(liveOf(slot));
}
static void hear(const Event& e) {
	const double now = system::getTime();
	if (L.last >= 0 && same(e, L.lastE) && (now - L.doneAt < 1.0 || !e.value || L.eight > 0)) {  // the same gesture; a button let go late
		L.doneAt = now, L.sent.push_back(e.value);
		return look(false);
	}
	if (!L.heard || !same(e, L.e)) {
		if (!e.value && L.heard) return;  // a button let go is no choice
		L.sent.clear();
	}
	L.last = -1, L.e = e, L.heard = true, L.said.clear();
	L.sent.push_back(e.value);
	marry();
}
/// What is in Core: the channels, the returns, the master, the tempo, the macros.
static std::vector<std::pair<Target, float>> ofCore() {
	std::vector<std::pair<Target, float>> v;
	if (!H().core) return v;
	Module* c = H().core->m;
	auto put = [&](const Target& t, int id) {
		if (id >= 0) v.push_back({t, c->params[id].getValue()});
	};
	for (const host::Item& i : H().items) {
		if (i.ch.index < 0) continue;
		put(of(i, LEVEL, "Level"), i.ch.level), put(of(i, PAN, "Pan"), i.ch.pan), put(of(i, MUTE, "Mute"), i.ch.mute), put(of(i, SOLO, "Solo"), i.ch.solo);
		for (int b = 0; b < 4; b++) put(of(i, SEND, ("Send " + std::string(1, char('A' + b))).c_str(), b), appcore::sendParam(b, i.ch.index));
	}
	const appcore::CoreParams p = appcore::coreParams();
	put(own(MASTER, "Master level"), p.master), put(own(SWING, "Swing"), p.swing), put(own(TEMPO, "Tempo"), p.bpm);
	for (int b = 0; b < 4; b++) put(own(RETURN, "Return " + std::string(1, char('A' + b)), b), appcore::returnParam(b));
	for (int n = 0; n < appcore::kMacros; n++) v.push_back({own(MACRO, string::f("Macro %d", n + 1), n), appcore::macroNow(c, n)});
	return v;
}
bool learning() { return learning_.load(std::memory_order_relaxed); }
void learn(bool on) {
	if (on == learning()) return;
	learning_ = on;
	L = Learn();
	L.turns = appeng::Arrangement::get().turns;
	if (on) L.was = ofCore();
	else version++;  // every control starts from where its setting is now
}
std::string says() {
	if (!learning()) return maps_.empty() ? "Click LEARN, turn a setting here or on the Push, then move a knob of your controller." : "Click LEARN to add a control. Right click on one: what it sends, forget it.";
	if (L.eight >= 0) return string::f("Knob %d of 8: turn the %s knob of your controller. It will turn LIVE %d of the machine shown.", L.eight + 1, L.eight ? "next" : "first", L.eight + 1);
	if (L.target) return label(L.to) + ": now move a knob, a fader or a button of the controller";
	if (L.heard) return called(L.e.channel, L.e.cc) + " of " + keys::nameOf(L.e.tag) + ": now turn a setting, here or on the Push";
	return !L.said.empty() ? L.said : "Turn a setting, here or on the Push, and move a control of the controller: either one first";
}

void step() {
	std::vector<std::string> names;
	for (const Map& m : maps_)
		if (std::find(names.begin(), names.end(), m.device) == names.end()) names.push_back(m.device);
	keys::controllers(learning(), names);
	static uint32_t recSeen = 0;
	if (const uint32_t n = recAsks.load(std::memory_order_relaxed); n != recSeen) {
		recSeen = n;
		if (appeng::Recorder* r = H().rec) {
			if (r->state() == appeng::Recorder::IDLE) H().record();
			else r->stop();
		}
	}
	for (Event e; toUi.pop(e);)
		if (learning()) hear(e);
	if (learning()) {
		appeng::Arrangement& a = appeng::Arrangement::get();
		if (a.turns != L.turns) {
			L.turns = a.turns;
			for (const host::Item& i : H().items) {
				Instrument* k = i.id == a.turned.module ? dynamic_cast<Instrument*>(i.m) : nullptr;
				if (!k) continue;
				if (const appeng::Setting s = appeng::settingOf(k, a.turned.how, a.turned.key)) {
					Target t = of(i, SETTING, s.name.c_str());
					t.how = a.turned.how, t.key = a.turned.key;
					touched(t);
				}
				break;
			}
		}
		std::vector<std::pair<Target, float>> now = ofCore();
		int moved = 0, which = -1;
		if (now.size() == L.was.size())
			for (size_t k = 0; k < now.size(); k++)
				if (now[k].second != L.was[k].second) moved++, which = int(k);
		if (moved == 1 && !a.playing()) touched(now[which].first);  // several at once: a scene, no hand
		L.was = std::move(now);
		if (L.last >= 0 && system::getTime() - L.doneAt > 1.0 && L.doneAt > 0.0) look(true), L.doneAt = 0.0;
	}
	sync();
}

View view(int n) {
	View v;
	if (n < 0 || n >= int(maps_.size())) return v;
	const Map& m = maps_[n];
	v.control = called(m.channel, m.cc), v.target = label(m.to);
	if (n >= int(live_.size()) || !live_[n].m) return v;
	if (m.to.kind == LIVE) {
		const host::Item* i = H().find(shown_.load(std::memory_order_relaxed));
		auto* k = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
		if (!k || !k->liveShown.on.load(std::memory_order_relaxed)) return v;
		const core::LiveShown::Page p = k->liveShown.read();
		v.there = true, v.target = string::f("LIVE %d", m.to.arg + 1) + "  " + i->name + " " + p.name[m.to.arg], v.value = p.value[m.to.arg];
		return v;
	}
	const Live& l = live_[n];
	v.there = true;
	switch (m.to.kind) {
		case SETTING:
			if (const float x = appeng::settingNow(l.inst, m.to.how, m.to.key); x >= 0.f) v.value = appeng::settingSays(l.inst, l.s, x);
			break;
		case TEMPO: v.value = string::f("%.1f", T().bpm.load()); break;
		case MACRO: v.value = string::f("%.0f %%", 100.f * appcore::macroNow(l.m, m.to.arg)); break;
		case PLAY: v.value = T().running.load() ? "plays" : "stopped"; break;
		case REC: v.value = H().rec && H().rec->state() != appeng::Recorder::IDLE ? "on" : "off"; break;
		case NEXT: case PREVIOUS: break;
		case MUTE: case SOLO: v.value = l.m->params[l.param].getValue() > 0.5f ? "on" : "off"; break;
		default:
			if (engine::ParamQuantity* q = l.m->getParamQuantity(l.param)) v.value = m.to.kind == PAN ? string::f("%+.0f", 100.f * q->getValue()) : string::f("%.0f %%", 100.f * q->getScaledValue());
	}
	return v;
}
void forget(int n) {
	if (n < 0) maps_.clear();
	else if (n < int(maps_.size())) maps_.erase(maps_.begin() + n);
	L.last = -1, live_.clear(), version++;
}

void load(json_t* a) {
	maps_.clear(), live_.clear(), version++;
	size_t k;
	json_t* j;
	json_array_foreach(a, k, j) {
		auto word = [&](const char* n) { const char* s = json_string_value(json_object_get(j, n)); return std::string(s ? s : ""); };
		auto num = [&](const char* n) { return int(json_integer_value(json_object_get(j, n))); };
		Map m;
		int kind = -1;
		for (int i = 0; i < KINDS; i++) if (word("does") == kKinds[i]) kind = i;
		m.device = word("device"), m.channel = num("channel") & 15, m.cc = num("cc") & 127;
		if (kind < 0 || m.device.empty()) continue;
		m.way = Way(math::clamp(num("sends"), 0, WAYS - 1));
		m.to.kind = Kind(kind), m.to.slug = word("machine"), m.to.nth = std::max(0, num("nth")), m.to.arg = math::clamp(num("arg"), 0, 7);
		m.to.how = uint8_t(num("how")), m.to.key = num("key"), m.to.name = word("name");
		if (kind == SEND || kind == RETURN) m.to.arg &= 3;
		maps_.push_back(m);
	}
}
json_t* save() {
	json_t* a = json_array();
	for (const Map& m : maps_) {
		json_t* j = json_object();
		json_object_set_new(j, "device", json_string(m.device.c_str()));
		json_object_set_new(j, "channel", json_integer(m.channel));
		json_object_set_new(j, "cc", json_integer(m.cc));
		json_object_set_new(j, "sends", json_integer(m.way));
		json_object_set_new(j, "does", json_string(kKinds[m.to.kind]));
		json_object_set_new(j, "name", json_string(m.to.name.c_str()));
		if (m.to.kind <= SEND) json_object_set_new(j, "machine", json_string(m.to.slug.c_str())), json_object_set_new(j, "nth", json_integer(m.to.nth));
		if (m.to.kind == SETTING) json_object_set_new(j, "how", json_integer(m.to.how)), json_object_set_new(j, "key", json_integer(m.to.key));
		if (m.to.arg) json_object_set_new(j, "arg", json_integer(m.to.arg));
		json_array_append_new(a, j);
	}
	return a;
}
}  // namespace control
