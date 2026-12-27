#include "Arrangement.hpp"
#include "../host/StaticPlugin.hpp"
#include "../../src/core/AppBridge.hpp"
#include "../../src/core/SongLink.hpp"
#include <rack.hpp>

using namespace rack;
using arr::PlayLane;

namespace appeng {

static core::Transport& T() { return core::Registry::get().transport; }
static constexpr int kRackCells = 2 + appcore::kMacros;  // the scene, the tempo, the macros

Arrangement& Arrangement::get() {
	static Arrangement* a = new Arrangement;  // never destroyed: the engine's last quantum may still call it
	return *a;
}

/// The rack, for the player and for what is heard. Audio thread, every module at rest.
struct Arrangement::Rack : arr::Port {
	Plan* p;
	engine::Module* core;
	explicit Rack(Plan* plan) : p(plan) { core = p && p->core && there(p->coreId) == p->core ? p->core : nullptr; }
	static engine::Module* there(int64_t id) { return id >= 0 ? APP->engine->getModule_NoLock(id) : nullptr; }
	static float param(engine::Module* c, int k) { return c && k >= 0 ? c->params[k].getValue() : arr::kNone; }
	static float pattern(const Instrument* i) {
		const core::PatternLink& l = i->patterns;
		if (l.count.load() <= 0) return arr::kNone;
		if (l.silent.load() && l.stoppable.load()) return arr::kStop;
		const int c = l.current.load();
		return c >= 0 ? float(c) : arr::kNone;
	}
	Instrument* inst(const PlayLane& l) const {
		if (l.machine < 0) return nullptr;
		const Machine& m = p->machines[l.machine];
		return m.inst && there(m.id) == m.m ? m.inst : nullptr;
	}
	int knob(const PlayLane& l) const {
		if (l.kind == arr::TEMPO) return appcore::coreParams().bpm;
		if (l.machine < 0) return -1;
		const Machine& m = p->machines[l.machine];
		return l.kind == arr::LEVEL ? m.level : l.kind == arr::MUTE ? m.mute : l.kind == arr::SOLO ? m.solo : -1;
	}
	float read(const PlayLane& l) override {
		switch (l.kind) {
			case arr::SCENE: { const int n = core::SongLink::get().playing.load(); return n >= 0 ? float(n) : arr::kNone; }
			case arr::MACRO: return core ? appcore::macroNow(core, int(l.id)) : arr::kNone;
			case arr::PATTERN: { const Instrument* i = inst(l); return i ? pattern(i) : arr::kNone; }
			default: return param(core, knob(l));
		}
	}
	void set(const PlayLane& l, float v) override {
		if (!core) return;
		if (l.kind == arr::TEMPO) return T().askBpm(v);  // a ramp under way ends
		if (l.kind == arr::MACRO) return void(appcore::arrange(core, appcore::ARR_MACRO, int(l.id), v));
		const int k = knob(l);
		if (k >= 0) core->params[k].setValue(math::clamp(v, 0.f, 1.f));
	}
	void askPattern(const PlayLane& l, float v, bool onBar) override {
		Instrument* i = inst(l);
		if (!i) return;
		if (v == arr::kStop) i->patterns.askStop(onBar);
		else if (v >= 0.f && v < float(i->patterns.count.load())) i->patterns.ask(int(v), onBar);
	}
	void askScene(int n, bool onBar) override { appcore::arrange(core, appcore::ARR_SCENE, n, onBar ? 1.f : 0.f); }
	int waiting(const PlayLane& l) override { const Instrument* i = inst(l); return i ? i->patterns.queued.load() : -1; }
	bool chains(const PlayLane& l) override { const Instrument* i = inst(l); return i && (i->chainBarsLeft() > 0 || i->chainTicksLeft() > 0); }
	void plays(bool on) override { appcore::arrange(core, appcore::ARR_PLAYS, on); }
	void run() override { T().askRun(true); }
};

/// True when it went (a full queue: said again at the next look).
bool Arrangement::said(float& last, float v, arr::Kind k, int64_t id) {
	if (v == last) return true;
	Heard h;
	h.kind = k, h.id = id, h.tick = lastTick_, h.v = v;
	if (k == arr::SCENE || k == arr::PATTERN)  // seen a tick beside the bar line it landed on
		h.tick += inBar_ == 1 ? -1 : inBar_ == bar_ - 1 ? 1 : 0;
	if (!heard_.push(h)) return false;
	last = v;
	return true;
}
/// What everybody does, once the tick has reached everybody.
void Arrangement::look(Rack& r) {
	age_ = -1;
	const uint32_t landings = core::SongLink::get().landings.load();
	player_.observe(landings != landings_, r);
	landings_ = landings;
	if (!keep_.load(std::memory_order_relaxed)) return void(needRun_ = true);
	if (!plan_) return;
	if (needRun_) {
		Heard h;
		h.op = Heard::RUN, h.tick = lastTick_, h.inBar = int16_t(inBar_), h.bar = int16_t(bar_);
		if (!heard_.push(h)) return;
		needRun_ = false;
		std::fill(plan_->last.begin(), plan_->last.end(), NAN);
	}
	float* last = plan_->last.data();
	for (Machine& m : plan_->machines) {
		if (r.there(m.id) == m.m) {
			if (m.inst) said(last[0], r.pattern(m.inst), arr::PATTERN, m.id);
			if (m.mute >= 0) said(last[1], r.param(r.core, m.mute), arr::MUTE, m.id);
			if (m.solo >= 0) said(last[2], r.param(r.core, m.solo), arr::SOLO, m.id);
			if (m.level >= 0) said(last[3], r.param(r.core, m.level), arr::LEVEL, m.id);
		}
		last += 4;
	}
	if (!r.core) return;
	const int n = core::SongLink::get().playing.load();
	said(last[0], n >= 0 ? float(n) : arr::kNone, arr::SCENE, -1);
	said(last[1], r.param(r.core, appcore::coreParams().bpm), arr::TEMPO, -1);
	for (int k = 0; k < appcore::kMacros; k++) said(last[2 + k], appcore::macroNow(r.core, k), arr::MACRO, k);
}

void Arrangement::quantum(int64_t, int n) {
	if (stuck_ && dead_.push(stuck_)) stuck_ = nullptr;
	if (!stuck_ && next_.load(std::memory_order_relaxed)) {
		if (Plan* p = next_.exchange(nullptr, std::memory_order_acq_rel)) {
			Plan* old = plan_;
			if (old)
				for (int i = 0; i < p->count; i++)
					for (int k = 0; k < old->count; k++)
						if (old->lanes[k].kind == p->lanes[i].kind && old->lanes[k].id == p->lanes[i].id) {
							p->lanes[i].hand.store(old->lanes[k].hand.load(std::memory_order_relaxed), std::memory_order_relaxed);
							break;
						}
			plan_ = p;
			player_.lanes = &p->lanes, player_.count = p->count, player_.len = p->len;
			player_.loop = p->loop, player_.loopA = p->loopA, player_.loopB = p->loopB;
			Rack r(p);
			player_.edited(r);
			if (player_.on()) r.plays(true);  // Core may be another one
			if (old && !dead_.push(old)) stuck_ = old;
		}
	}
	if (!plan_) return;
	Rack r(plan_);
	const bool running = T().running.load();
	if (again_.load(std::memory_order_relaxed) && again_.exchange(false)) needRun_ = true;
	while (cmdHeld_ || cmds_.pop(cmd_)) {
		cmdHeld_ = int32_t(plan_->serial - cmd_.serial) < 0;
		if (cmdHeld_) break;
		if (cmd_.op == Cmd::PLAY) player_.play(cmd_.at, running, r);
		else if (cmd_.op == Cmd::STOP) player_.stop(r);
		else player_.resume(r);
	}
	if (!running) {
		if (wasRunning_) needStop_ = true;
		wasRunning_ = false, age_ = -1;
		if (needStop_) {
			Heard h;
			h.op = Heard::STOP;
			needStop_ = !heard_.push(h);
		}
		player_.idle(r);
	}
	else {
		const int64_t tick = T().tick.load();
		const core::meter::State st = core::meter::current();
		if (!wasRunning_ || tick < lastTick_ || st.ticksPerBar() != bar_) {
			if (wasRunning_ && age_ >= 0) look(r);
			needRun_ = true;
			lastTick_ = -1;
		}
		if (tick != lastTick_) {
			if (age_ >= 0) look(r);
			lastTick_ = tick, bar_ = st.ticksPerBar();
			inBar_ = int(((st.tickInBar(tick)) % bar_ + bar_) % bar_);
			player_.advance(tick, inBar_, bar_, r);
			age_ = 0;
		}
		else if (age_ >= 0 && (age_ += n) >= 448) look(r);  // a scene goes through Core, then the machines
		wasRunning_ = true;
	}
	if (player_.ended) player_.ended = false, ended_.store(true, std::memory_order_relaxed);
	mode_.store(player_.mode, std::memory_order_relaxed);
	pos_.store(player_.pos(), std::memory_order_relaxed);
}

// ---------------------------------------------------------------- UI thread

void Arrangement::publish() {
	auto* p = new Plan;
	p->serial = ++serial_;
	p->core = core_, p->coreId = core_ ? core_->id : -1;
	p->machines = machines_;
	p->last.assign(machines_.size() * 4 + kRackCells, NAN);
	p->lanes.reset(new PlayLane[played_.lanes.size() + 1]);
	for (const arr::Lane& l : played_.lanes) {
		if (l.ev.empty()) continue;
		PlayLane& q = p->lanes[p->count++];
		q.kind = l.kind, q.id = l.id, q.ev = l.ev;
		for (size_t k = 0; k < machines_.size(); k++)
			if (machines_[k].id == l.id && l.kind >= arr::PATTERN) q.machine = int(k);
	}
	p->len = played_.len, p->loop = played_.loop, p->loopA = played_.loopA, p->loopB = played_.loopB;
	newest_ = p;
	delete next_.exchange(p, std::memory_order_acq_rel);  // one that was never taken
}
void Arrangement::tell(Cmd::Op op, int32_t at) {
	Cmd c;
	c.op = op, c.at = at, c.serial = serial_;
	cmds_.push(c);
}

void Arrangement::step(engine::Module* core, const std::vector<Machine>& machines) {
	for (Plan* p; dead_.pop(p);) delete p;
	if (core != core_ || machines != machines_ || !newest_) core_ = core, machines_ = machines, publish();
	for (Heard h; heard_.pop(h);) {
		if (h.op == Heard::RUN) {
			if (take.s.len > 0 && take.s.bar != h.bar) cleared_ = true;
			take.run(h.tick, h.inBar, h.bar);
		}
		else if (h.op == Heard::STOP) take.on = false;
		else {
			std::string name;
			for (const Machine& m : machines_) if (m.id == h.id) name = m.name;
			take.set(arr::Kind(h.kind), h.id, h.kind >= arr::PATTERN ? name : "", h.tick, h.v);
		}
	}
	if (!keeping()) take.on = false;
	if (take.on && T().running.load()) take.reach(T().tick.load());
	if (!(playing() && source_ == TAKE)) take.trim(T().bpm.load());
}

std::string Arrangement::play(Source s, int32_t at) {
	const arr::Song& from = s == TAKE ? take.s : song;
	if (from.empty()) return s == TAKE ? "Nothing kept yet: press play and perform" : "The song is empty";
	if (!core_) return "PUSH CORE is missing";
	const int64_t since = APP->engine->getFrame() - core::SongLink::get().aliveFrame.latest();
	if (since > -8192 && since < core::SongLink::kAliveFrames) return "SENTIER is playing its song: stop it first";
	source_ = s, played_ = from;
	publish();
	tell(Cmd::PLAY, from.floorBar(std::max(0, std::min(at, from.len - 1))));
	return "";
}
void Arrangement::stop() { tell(Cmd::STOP); }
void Arrangement::resume() { tell(Cmd::RESUME); }
int Arrangement::hands() const {
	int n = 0;
	if (playing() && newest_)
		for (int k = 0; k < newest_->count; k++) n += newest_->lanes[k].hand.load(std::memory_order_relaxed);
	return n;
}
bool Arrangement::hand(arr::Kind k, int64_t id) const {
	if (playing() && newest_)
		for (int i = 0; i < newest_->count; i++)
			if (newest_->lanes[i].kind == k && newest_->lanes[i].id == id) return newest_->lanes[i].hand.load(std::memory_order_relaxed);
	return false;
}

void Arrangement::keep() {
	undo_.push_back(song), redo_.clear();
	if (undo_.size() > 60) undo_.erase(undo_.begin());
}
void Arrangement::changed() {
	song.tidy();
	if (source_ != SONG) return;
	played_ = song;
	if (playing()) publish();
}
void Arrangement::loopChanged(Source s) {
	if (s != source_ || !playing()) return;
	const arr::Song& f = s == TAKE ? take.s : song;
	played_.loop = f.loop, played_.loopA = f.loopA, played_.loopB = f.loopB;
	publish();
}
void Arrangement::wipe() {
	wiped_ = take.s;
	take.clear(), refresh();
}
bool Arrangement::unwipe() {
	if (wiped_.empty() || (!take.s.empty() && take.s.bar != wiped_.bar)) return false;
	const arr::Clip since = take.s.copy(0, take.s.len, [](const arr::Lane&) { return true; });
	const int32_t at = wiped_.ceilBar(wiped_.len);
	take.s = std::move(wiped_), wiped_ = arr::Song();
	take.s.append(since);
	take.zero -= at;  // the clock goes on where it is
	take.trim(T().bpm.load());
	refresh();
	return true;
}
bool Arrangement::undo(bool redo) {
	auto &a = redo ? redo_ : undo_, &b = redo ? undo_ : redo_;
	if (a.empty()) return false;
	b.push_back(song), song = a.back(), a.pop_back();
	changed();
	return true;
}

static const char* const kKeys[arr::kKinds] = {"scene", "tempo", "macro", "pattern", "mute", "solo", "level"};
static json_t* songJson(const arr::Song& s, int32_t len) {
	json_t* j = json_object();
	json_object_set_new(j, "bar", json_integer(s.bar));
	json_object_set_new(j, "len", json_integer(len));
	if (s.loopB > s.loopA) json_object_set_new(j, "loop", json_pack("[i,i,b]", int(s.loopA), int(s.loopB), int(s.loop)));
	json_t* a = json_array();
	for (const arr::Lane& l : s.lanes)
		if (!l.ev.empty()) json_array_append_new(a, json_pack("{s:s,s:I,s:s,s:s}", "kind", kKeys[l.kind], "id", (json_int_t) l.id, "name", l.name.c_str(), "ev", arr::toText(l.ev).c_str()));
	json_object_set_new(j, "lanes", a);
	return j;
}
static arr::Song songFrom(json_t* j) {
	arr::Song s;
	const json_int_t bar = json_integer_value(json_object_get(j, "bar")), len = json_integer_value(json_object_get(j, "len"));
	if (bar < 24 || bar > 960 || len < 1 || len > 100000000) return s;
	s.bar = int32_t(bar), s.len = int32_t(len);
	size_t i;
	json_t* l;
	json_array_foreach(json_object_get(j, "lanes"), i, l) {
		const char* k = json_string_value(json_object_get(l, "kind"));
		const char* name = json_string_value(json_object_get(l, "name"));
		for (int n = 0; k && n < arr::kKinds; n++)
			if (!std::strcmp(k, kKeys[n])) {
				arr::Lane& q = s.lane(arr::Kind(n), json_integer_value(json_object_get(l, "id")), name ? name : "");
				q.ev = arr::fromText(json_string_value(json_object_get(l, "ev")));
				q.tidy();
			}
	}
	json_t* lo = json_object_get(j, "loop");
	const json_int_t a = json_integer_value(json_array_get(lo, 0)), b = json_integer_value(json_array_get(lo, 1));
	if (a >= 0 && b > a && b <= 100000000) s.loopA = int32_t(a), s.loopB = int32_t(b), s.loop = json_is_true(json_array_get(lo, 2));
	s.tidy();
	return s;
}
void Arrangement::save(json_t* rootJ) {
	if (!song.empty()) json_object_set_new(rootJ, "arrangement", songJson(song, song.len));
	if (!take.s.empty()) json_object_set_new(rootJ, "arrangementTake", songJson(take.s, take.s.ceilBar(take.s.lastEvent() + 1)));
	if (!keeping()) json_object_set_new(rootJ, "arrangementKeep", json_false());
}
/// A rack emptied, or a patch read: what is not in it is not there.
void Arrangement::load(json_t* rootJ) {
	if (playing()) stop();
	for (Heard h; heard_.pop(h);) {}  // of the rack of before
	const uint32_t serial = take.serial + 1;
	take = arr::Take(), take.serial = serial;
	song = played_ = arr::Song();
	undo_.clear(), redo_.clear(), wiped_ = arr::Song();
	if (json_t* j = json_object_get(rootJ, "arrangement")) song = songFrom(j);
	if (json_t* j = json_object_get(rootJ, "arrangementTake")) take.s = songFrom(j);
	keep_ = !json_is_false(json_object_get(rootJ, "arrangementKeep"));
	again_ = true;
}
}  // namespace appeng

namespace host {
void arrangementSave(json_t* rootJ) { appeng::Arrangement::get().save(rootJ); }
void arrangementLoad(json_t* rootJ) { appeng::Arrangement::get().load(rootJ); }
}  // namespace host
