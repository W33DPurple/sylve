#include "Arrangement.hpp"
#include "AudioTracks.hpp"
#include "Setting.hpp"
#include "../host/StaticPlugin.hpp"
#include "../../src/core/AppBridge.hpp"
#include "../../src/core/SongLink.hpp"
#include <rack.hpp>

using namespace rack;
using arr::PlayLane;

namespace appeng {

static core::Transport& T() { return core::Registry::get().transport; }
static constexpr int32_t kEndless = 1 << 26;  // of a song that records
static constexpr int kMachineCells = 4 + MixCount;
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
	static float param(engine::Module* c, int k) { return c && k >= 0 && k < int(c->params.size()) ? c->params[k].getValue() : arr::kNone; }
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
	Instrument* inst(int64_t id) const {
		for (const Machine& m : p->machines) if (m.id == id) return m.inst && there(id) == m.m ? m.inst : nullptr;
		return nullptr;
	}
	int knob(const PlayLane& l) const {
		if (l.kind == arr::TEMPO) return appcore::coreParams().bpm;
		if (l.machine < 0) return -1;
		const Machine& m = p->machines[l.machine];
		return l.kind == arr::LEVEL ? m.level : l.kind == arr::MUTE ? m.mute : l.kind == arr::SOLO ? m.solo : -1;
	}
	float mix(const Machine& m, int key, float v = arr::kNone) const {
		if (!core || key < 0 || key >= MixCount) return arr::kNone;
		if (key >= TrackMute) {
			if (!m.inst || there(m.id) != m.m || !m.inst->songTracks()) return arr::kNone;
			const int bit = key - TrackMute;
			if (v >= 0.f) m.inst->songSwitch(bit, v >= 0.5f, -1);
			return float(m.inst->songSwitches() >> bit & 1);
		}
		if (key >= Filter && m.m != core) return arr::kNone;
		if (key >= Filter && key < ReturnA) return appcore::masterFilter(core, key - Filter, v);
		const int k = key < Filter ? appcore::sendParam(key, m.channel) : appcore::returnParam(key - ReturnA);
		if (v >= 0.f && k >= 0 && k < int(core->params.size())) core->params[k].setValue(std::min(v, 1.f));
		return param(core, k);
	}
	float read(const PlayLane& l) override {
		if (l.kind == arr::CONTROL && l.how == kMixControl) return l.machine >= 0 ? mix(p->machines[l.machine], l.key) : arr::kNone;
		switch (l.kind) {
			case arr::SCENE: { const int n = core::SongLink::get().playing.load(); return n >= 0 ? float(n) : arr::kNone; }
			case arr::MACRO: return core ? appcore::macroNow(core, int(l.id)) : arr::kNone;
			case arr::PATTERN: { const Instrument* i = inst(l); return i ? pattern(i) : arr::kNone; }
			case arr::CONTROL: { const float v = settingRead(inst(l), l.how, l.key); return v >= 0.f ? v : arr::kNone; }
			case arr::MUTE: return l.machine < 0 ? arr::kNone : muted(p->machines[l.machine]);
			default: return param(core, knob(l));
		}
	}
	float muted(const Machine& m) const {
		const float own = param(core, m.mute);
		return m.whole < 0 || m.whole == m.mute ? own : std::max(own, param(core, m.whole));
	}
	void set(const PlayLane& l, float v) override {
		if (l.kind == arr::CONTROL && l.how == kMixControl) {
			if (l.machine >= 0) mix(p->machines[l.machine], l.key, v);
			return;
		}
		if (l.kind == arr::CONTROL) return settingWrite(inst(l), l.how, l.key, v);
		if (!core) return;
		if (l.kind == arr::TEMPO) return T().askBpm(v);  // a ramp under way ends
		if (l.kind == arr::MACRO) return void(appcore::arrange(core, appcore::ARR_MACRO, int(l.id), v));
		const int k = knob(l);
		if (k >= 0 && k < int(core->params.size())) core->params[k].setValue(math::clamp(v, 0.f, 1.f));
		if (l.kind == arr::MUTE && l.machine >= 0 && v < 0.5f)  // heard again: its channel too (Shell.cpp, turnMute)
			if (const int w = p->machines[l.machine].whole; w >= 0 && w < int(core->params.size()) && w != k && core->params[w].getValue() > 0.5f) core->params[w].setValue(0.f);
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
	void clearAhead() {
		appcore::prepareMix(core, {});
		for (const Machine& m : p->machines)
			if (m.inst && there(m.id) == m.m && m.inst->songTracks()) m.inst->songSwitch(-1, false, -1);
	}
	void plays(bool on) override {
		if (!on) clearAhead();
		appcore::arrange(core, appcore::ARR_PLAYS, on);
	}
	// The first hit can precede the listener that sees its tick. Give CORE
	// the same advance notice as a pending live mute, including solo exclusions.
	void ahead(arr::Player& player, int64_t tick, int left) {
		clearAhead();
		if (!core || !player.on()) return;
		for (int d = 1; d <= 8 && d <= left; ++d) {
			const bool jump = d == left && player.jump >= 0;
			if (!jump && player.mode != arr::Player::ON) continue;
			int at = jump ? player.jump : player.pos() + d;
			const bool loop = player.loop && player.loopB > player.loopA && at == player.loopB;
			if (loop) at = player.loopA;
			if (at >= player.len) return;
			appcore::MixAhead a;
			for (int i = 0; i < player.count; ++i) {
				const PlayLane& l = player.lane(i);
				const bool track = l.kind == arr::CONTROL && l.how == kMixControl && l.key >= TrackMute && l.key < MixCount;
				if ((!track && l.kind != arr::MUTE && l.kind != arr::SOLO) || l.machine < 0 || l.hand.load()) continue;
				if (!jump && !loop && !arr::eventAt(l.ev, at)) continue;
				const float v = arr::valueAt(l.ev, at);
				if (v < 0.f) continue;
				const Machine& m = p->machines[l.machine];
				if (track) {
					if (auto* inst = this->inst(l)) inst->songSwitch(l.key - TrackMute, v >= 0.5f, tick + d);
					a.tick = tick + d;
					continue;
				}
				if (m.channel < 0 || m.channel >= 16) continue;
				a.tick = tick + d;
				const unsigned mask = 1u << m.channel;
				if (l.kind == arr::SOLO) {
					a.solo |= mask;
					if (v >= 0.5f) a.soloOn |= mask;
				}
				else {
					if (m.mute != m.whole) {
						const int bit = appcore::cutIndex(m.mute);
						if (bit < 0 || bit >= 64) continue;
						a.cuts |= uint64_t(1) << bit;
						if (v >= 0.5f) { a.cutsOn |= uint64_t(1) << bit; continue; }
					}
					a.mute |= mask;
					if (v >= 0.5f) a.muteOn |= mask;
				}
			}
			if (a.tick >= 0) { appcore::prepareMix(core, a); return; }
		}
	}
	void run() override { T().askRun(true); }
	void halt() override { T().askRun(false); }
	float patternOf(const PlayLane& l) override { const Instrument* i = inst(l); return i ? pattern(i) : arr::kNone; }
};

/// True when it went (a full queue: said again at the next look).
bool Arrangement::said(float& last, float v, arr::Kind k, int64_t id) {
	if (v == last) return true;
	Heard h; h.session = plan_->session;
	h.kind = k, h.id = id, h.tick = lastTick_, h.v = v;
	if (k == arr::SCENE || k == arr::PATTERN)  // seen a tick beside the bar line it landed on
		h.tick += inBar_ == 1 ? -1 : inBar_ == bar_ - 1 ? 1 : 0;
	if (!heard_.push(h)) return false;
	last = v;
	return true;
}
bool Arrangement::tellOf(const Watch& w, Heard::Op op, float v) {
	Heard h; h.session = plan_->session;
	h.op = op, h.kind = arr::CONTROL, h.id = w.id, h.key = w.key, h.how = w.how, h.tick = lastTick_, h.v = v, h.was = w.was;
	return heard_.push(h);
}
/// That setting is followed from here on; `was`: its value before, < 0 not known.
void Arrangement::watch(int64_t id, int32_t key, uint8_t how, float was) {
	auto rank = [&](const Watch& w) { return !w.used ? 0u : (w.left > 0 ? 0x80000000u : 0x40000000u) - std::min(watchAge_ - w.age, 0x3fffffffu); };
	Watch* w = &watch_[0];
	for (Watch& q : watch_) {
		if (q.used && q.id == id && q.key == key && q.how == how) { w = &q; break; }
		if (rank(q) < rank(*w)) w = &q;
	}
	if (!w->used || w->id != id || w->key != key || w->how != how) {
		if (w->used && w->left > 0) return;  // as many as there are, all under a hand
		*w = Watch();
		w->used = true, w->id = id, w->key = key, w->how = how, w->was = was;
		if (was >= 0.f) w->last = was;
		w->grace = -1;  // its pattern is not known yet
	}
	w->left = kFollow, w->calm = 0, w->age = ++watchAge_;
}
void Arrangement::watched(Rack& r) {
	for (int k = 0; k < player_.count; k++) {  // what a curve moves is played too
		const PlayLane& l = player_.lane(k);
		if (l.how != kMixControl && player_.mode == arr::Player::ON && player_.says(l) != arr::kNone) watch(l.id, l.key, l.how, arr::kNone);
	}
	for (Watch& w : watch_) {
		if (!w.used) continue;
		Instrument* i = r.inst(w.id);
		const float v = settingRead(i, w.how, w.key);
		if (v < 0.f) {  // it is not there any more
			if (tellOf(w, Heard::END, 0.f)) w.used = false;
			continue;
		}
		const float n = r.pattern(i);
		if (w.grace >= 0 && n != w.under) w.grace = arr::Player::kGrace;
		else if (w.grace != 0) w.grace = std::max(0, w.grace - 1);
		w.under = n;
		w.calm++, w.still++;
		if (std::isnan(w.last)) {  // said again
			if (tellOf(w, Heard::VALUE, v)) w.last = v, w.was = arr::kNone, w.moves++, w.still = 0;
		}
		else if (std::fabs(v - w.last) > 1e-4f) {
			const bool loop = (w.how == core::MK_AUTO || i->appParamTargets()) && i->appLanePlays(w.key);
			if (w.left > 0 && !loop && !(w.grace > 0 && w.calm > 2)) {
				if (tellOf(w, Heard::VALUE, v)) w.last = v, w.was = arr::kNone, w.moves++, w.still = 0;
			}
			else {  // not a hand
				if (tellOf(w, Heard::VALUE, arr::kNone) && tellOf(w, Heard::END, 0.f)) w.used = false;
				continue;
			}
		}
		if (w.left > 0) w.left--;
		if (w.moves > 0 && (w.left == 0 || w.still >= kFollow || w.moves >= kStretch) && tellOf(w, Heard::END, 0.f)) w.moves = 0;
	}
}
/// A loop of the Push (Record, Automation) waits while a curve says something of its setting.
void Arrangement::hold(Rack& r) {
	for (int k = 0; k < player_.count; k++) {
		const PlayLane& l = player_.lane(k);
		if (l.kind != arr::CONTROL || l.how == kMixControl || player_.says(l) == arr::kNone) continue;
		Instrument* i = r.inst(l);
		if (i && (l.how == core::MK_AUTO || i->appParamTargets())) i->appHold(l.key);
	}
}
/// What everybody does, once the tick has reached everybody.
void Arrangement::look(Rack& r) {
	age_ = -1;
	const uint32_t landings = core::SongLink::get().landings.load();
	player_.observe(landings != landings_, r);
	landings_ = landings;
	if (!keep_.load(std::memory_order_relaxed)) {
		for (Watch& w : watch_) w.used = false;
		return void(needRun_ = true);
	}
	if (!plan_) return;
	if (needRun_) {
		Heard h; h.session = plan_->session;
		h.op = Heard::RUN, h.tick = lastTick_, h.inBar = int16_t(inBar_), h.bar = int16_t(bar_);
		if (!heard_.push(h)) return;
		needRun_ = false;
		std::fill(plan_->last.begin(), plan_->last.end(), NAN);
		for (Watch& w : watch_) w.last = NAN, w.was = arr::kNone, w.moves = 0;
	}
	float* last = plan_->last.data();
	for (Machine& m : plan_->machines) {
		if (r.there(m.id) == m.m) {
			if (m.inst) said(last[0], r.pattern(m.inst), arr::PATTERN, m.id);
			if (m.mute >= 0) said(last[1], r.muted(m), arr::MUTE, m.id);
			if (m.solo >= 0) said(last[2], r.param(r.core, m.solo), arr::SOLO, m.id);
			if (m.level >= 0) said(last[3], r.param(r.core, m.level), arr::LEVEL, m.id);
			// Keep the initial mix too: a file may be rendered after a change at Stop.
			auto capture = [&](int key, float value) {
				float& was = last[4 + key];
				if (value < 0.f || was == value) return;
				Heard h;
				h.session = plan_->session, h.kind = arr::CONTROL, h.how = kMixControl;
				h.id = m.id, h.key = key, h.tick = lastTick_, h.v = value;
				if (heard_.push(h)) was = value;
			};
			if (m.channel >= 0) for (int k = SendA; k < Filter; ++k) capture(k, r.mix(m, k));
			if (m.m == r.core) for (int k = Filter; k < TrackMute; ++k) capture(k, r.mix(m, k));
			if (m.inst && m.inst->songTracks()) {
				const int bits = m.inst->songSwitches();
				for (int k = TrackMute; k < MixCount; ++k) capture(k, float(bits >> (k - TrackMute) & 1));
			}
		}
		last += kMachineCells;
	}
	watched(r);
	if (!r.core) return;
	const int n = core::SongLink::get().playing.load();
	said(last[0], n >= 0 ? float(n) : arr::kNone, arr::SCENE, -1);
	said(last[1], r.param(r.core, appcore::coreParams().bpm), arr::TEMPO, -1);
	for (int k = 0; k < appcore::kMacros; k++) said(last[2 + k], appcore::macroNow(r.core, k), arr::MACRO, k);
}

void Arrangement::quantum(int64_t frame, int n) {
	bool last = false;
	moves(n, last);
	AudioTracks::Clock c;
	c.on = player_.mode == arr::Player::ON && plan_ && T().running.load();
	c.tick = player_.pos(), c.bar = bar_, c.last = last, c.bpm = T().bpm.load();
	AudioTracks::get().quantum(frame, n, c);
}
void Arrangement::moves(int n, bool& last) {
	if (stuck_ && dead_.push(stuck_)) stuck_ = nullptr;
	if (!stuck_ && next_.load(std::memory_order_relaxed)) {
		if (Plan* p = next_.exchange(nullptr, std::memory_order_acq_rel)) {
			Plan* old = plan_;
			if (old && old->session != p->session) {
				// Stop before edited() can apply the previous transport to the new rack.
				Rack rack(p);
				player_.stop(rack);
				player_ = arr::Player();
				for (Watch& w : watch_) w.used = false;
				wasRunning_ = needStop_ = false;
				age_ = -1;
				needRun_ = true;
			}
			else if (old)
				for (int i = 0; i < p->count; i++)
					for (int k = 0; k < old->count; k++)
						if (old->lanes[k].kind == p->lanes[i].kind && old->lanes[k].id == p->lanes[i].id && old->lanes[k].key == p->lanes[i].key && old->lanes[k].how == p->lanes[i].how) {
							p->lanes[i].hand.store(old->lanes[k].hand.load(std::memory_order_relaxed), std::memory_order_relaxed);
							break;
						}
			plan_ = p;
			player_.lanes = &p->lanes, player_.count = p->count, player_.len = p->len;
			player_.loop = p->loop, player_.loopA = p->loopA, player_.loopB = p->loopB, player_.stops = p->stops;
			Rack r(p);
			player_.edited(r);
			hold(r);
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
		if (cmd_.session != plan_->session) continue;
		if (cmd_.op == Cmd::PLAY) player_.play(cmd_.at, running, r);
		else if (cmd_.op == Cmd::STOP) player_.stop(r);
		else player_.resume(r);
		hold(r);
	}
	if (forget_.load(std::memory_order_relaxed) && forget_.exchange(false))
		for (Watch& w : watch_) w.used = false;
	for (appcore::Touch t; appcore::Touched::get().take(t);) {
		Heard h; h.session = plan_->session;
		h.op = Heard::TURNED, h.id = t.module, h.key = t.key, h.how = t.how, h.v = h.was = t.was;
		heard_.push(h);
		if (!running) continue;
		player_.touched(t.module, t.key, t.how);
		if (const Instrument* i = r.inst(t.module); i && (t.how == core::MK_AUTO || i->appParamTargets()) && i->appLanePlays(t.key)) t.was = arr::kNone;  // its loop had it
		if (keep_.load(std::memory_order_relaxed)) watch(t.module, t.key, t.how, t.was);
	}
	if (!running) {
		if (wasRunning_) {
			needStop_ = true;
			for (Watch& w : watch_)
				if (w.used && w.moves > 0) tellOf(w, Heard::END, 0.f), w.moves = w.left = 0;
		}
		wasRunning_ = false, age_ = -1;
		if (needStop_) {
			Heard h; h.session = plan_->session;
			h.op = Heard::STOP;
			needStop_ = !heard_.push(h);
		}
		player_.idle(r);
		if (player_.mode == arr::Player::STARTING) hold(r);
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
			if (player_.on()) r.ahead(player_, tick, bar_ - inBar_);
			hold(r);
			age_ = since_ = glid_ = 0;
		}
		else {
			if ((since_ += n) - glid_ >= 64) {  // the lines go on between two ticks
				glid_ = since_;
				player_.glide(since_ * double(std::max(1.f, T().bpm.load())) * arr::kBeat / (60.0 * std::max(1.f, APP->engine->getSampleRate())), r);
			}
			if (age_ >= 0 && (age_ += n) >= 448) look(r);  // a scene goes through Core, then the machines
		}
		wasRunning_ = true;
	}
	last = player_.ended && player_.stops;
	if (player_.ended) player_.ended = false, ended_.store(true, std::memory_order_relaxed);
	mode_.store(player_.mode, std::memory_order_relaxed);
	pos_.store(player_.pos(), std::memory_order_relaxed);
}

// ---------------------------------------------------------------- UI thread

void Arrangement::publish() {
	auto* p = new Plan;
	p->serial = ++serial_, p->session = sessionGeneration;
	p->core = core_, p->coreId = core_ ? core_->id : -1;
	p->machines = machines_;
	p->last.assign(machines_.size() * kMachineCells + kRackCells, NAN);
	p->lanes.reset(new PlayLane[played_.lanes.size() + 1]);
	for (const arr::Lane& l : played_.lanes) {
		if (l.ev.empty()) continue;
		PlayLane& q = p->lanes[p->count++];
		q.kind = l.kind, q.id = l.id, q.key = l.key, q.how = l.how, q.ev = l.ev;
		for (size_t k = 1; k < l.ev.size() && !q.lines; k++) q.lines = arr::goes(l.ev[k - 1], l.ev[k]);
		for (size_t k = 0; k < machines_.size(); k++)
			if (machines_[k].id == l.id && l.kind >= arr::PATTERN) q.machine = int(k);
	}
	p->len = to_ > 0 ? to_ : played_.len, p->loop = played_.loop && to_ <= 0, p->loopA = played_.loopA, p->loopB = played_.loopB, p->stops = stops_;
	newest_ = p;
	delete next_.exchange(p, std::memory_order_acq_rel);  // one that was never taken
}
void Arrangement::tell(Cmd::Op op, int32_t at) {
	Cmd c;
	c.op = op, c.at = at, c.serial = serial_, c.session = sessionGeneration;
	cmds_.push(c);
}

void Arrangement::step(engine::Module* core, const std::vector<Machine>& machines) {
	for (Plan* p; dead_.pop(p);) delete p;
	if (core != core_ || machines != machines_ || !newest_) core_ = core, machines_ = machines, publish();
	sounds();
	for (Heard h; heard_.pop(h);) {
		if (h.session != sessionGeneration) continue;
		if (h.op == Heard::RUN) {
			if (take.s.len > 0 && take.s.bar != h.bar) cleared_ = true;
			take.run(h.tick, h.inBar, h.bar);
			ranAt_ = h.tick, began_.clear();
			for (arr::Lane& l : take.s.lanes)  // what was turned while the clock was stopped is not known
				if (l.kind == arr::CONTROL && l.how != kMixControl) l.push(int32_t(std::max<int64_t>(0, h.tick - take.zero)), arr::kNone);
		}
		else if (h.op == Heard::TURNED) {
			turned.module = h.id, turned.key = h.key, turned.how = h.how, turned.was = h.v;
			turns++;
		}
		else if (h.op == Heard::END || h.kind == arr::CONTROL) heard(h);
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

void Arrangement::layTakes() {
	AudioTracks& a = AudioTracks::get();
	std::vector<AudioTracks::Take> takes;
	const bool over = a.recording() == AudioTracks::NO;  // (asked first: then every one of them is there)
	for (AudioTracks::Take t; a.done(t);) takes.push_back(t);
	const bool endless = over && to_ >= kEndless;
	if (endless) to_ = 0;  // the song has its end again
	if (takes.empty()) {
		if (endless) publish();
		if (over) others_ = false;
		return;
	}
	if (others_) {  // another session was opened meanwhile
		others_ = !over, audioTakes++;
		audioSaid = "The recording under way is not in this session, it is kept: " + takes[0].file;
		return;
	}
	keep();
	uint32_t lost = 0;
	for (const AudioTracks::Take& t : takes) {
		if (t.track < 0 || t.track >= arr::kAudioTracks || !song.audio.tracks[t.track].on) continue;  // taken away meanwhile: the file stays in the folder
		arr::AudioClip c;
		c.track = t.track, c.t = t.from, c.len = t.to - t.from, c.file = t.file, c.bpm = t.bpm;
		c.follow = t.steady;  // the tempo moved while it was played: it has no single one, and runs as it was played
		song.put(c), lost += t.lost;
	}
	audioTakes++;
	audioSaid = lost ? string::f("Recorded, but the disk was too slow: %u samples are silent", lost) : "Recorded: " + system::getFilename(takes[0].file) + (takes.size() > 1 ? string::f(" and %d more", int(takes.size()) - 1) : "");
	if (!takes[0].steady) audioSaid += ". The tempo moved meanwhile: it keeps its own speed";
	changed();
}
/// The audio tracks: files read, takes recorded.
void Arrangement::sounds() {
	AudioTracks& a = AudioTracks::get();
	for (arr::AudioClip& c : song.audio.clips)  // a session just read: its names are from its folder, known only now
		if (const std::string f = a.resolve(c.file); f != c.file && system::exists(f)) c.file = f;
	static double waits = 0.0;
	if (a.recording() != AudioTracks::WAITING || playing()) waits = system::getTime();
	else if (system::getTime() - waits > 2.0) a.cancel(), waits = 1e18, audioTakes++, audioSaid = "The clock did not start: nothing is recorded";
	layTakes();
	const float rate = APP->engine->getSampleRate(), bpm = T().bpm.load();
	if (a.step(core_) || rate != audioRate_ || (std::fabs(bpm - audioBpm_) > 0.01f && !song.audio.clips.empty() && !song.find(arr::TEMPO, -1))) audioChanged();
}
void Arrangement::audioChanged() {
	audioRate_ = APP->engine->getSampleRate(), audioBpm_ = T().bpm.load();
	AudioTracks::get().publish(song, audioBpm_, source_ == SONG);
}
std::string Arrangement::record(int32_t at, int cardInputs, int roundTrip) {
	AudioTracks& a = AudioTracks::get();
	if (others_) {
		// Drain the previous session before starting even between two UI steps.
		if (a.recording() != AudioTracks::NO) return "The last recording is being written: a moment";
		layTakes();
	}
	std::string no = a.record(song, cardInputs, roundTrip);
	if (!no.empty()) return no;
	no = play(SONG, at, kEndless / song.bar * song.bar + song.bar);  // past its end if need be, and without its loop
	if (!no.empty()) a.cancel();
	return no;
}

/// A gesture on a knob: a step a tick while it lasts, then the few lines that draw it.
void Arrangement::heard(const Heard& h) {
	auto b = std::find_if(began_.begin(), began_.end(), [&](const Began& q) { return q.id == h.id && q.key == h.key && q.how == h.how; });
	const Machine* m = nullptr;
	for (const Machine& q : machines_) if (q.id == h.id) m = &q;
	arr::Lane like{arr::CONTROL, h.id, m ? m->name : "", {}, h.key, h.how, ""};
	const arr::Lane* had = take.s.find(arr::CONTROL, h.id, h.key, h.how);
	if (h.op == Heard::END) {
		if (b == began_.end()) return;
		if (had && m && !settingOf(m->inst, h.how, h.key).steps) take.s.lane(like).smooth(int32_t(std::max<int64_t>(0, b->tick - take.zero)), 0.004f);
		began_.erase(b);
		return;
	}
	if (!take.on || (!had && h.v < 0.f)) return;
	if (h.how == kMixControl) {
		like.what = mixSetting(h.key).name;
		take.set(like, h.tick, h.v);
		return;
	}
	if (!had) like.what = settingOf(m ? m->inst : nullptr, h.how, h.key).name;
	const int32_t t = int32_t(std::max<int64_t>(0, h.tick - take.zero));
	if (h.v < 0.f) return void(take.set(like, take.zero + std::max(0, t - 3), arr::kNone));  // before the sound of the pattern that came: played back, the curve must not cover it
	if (h.was >= 0.f && (!had || had->at(t) == arr::kNone)) {  // nobody had moved it since that pattern came: it was there
		int64_t from = std::max(ranAt_, take.zero);
		if (had && !had->ev.empty()) from = std::max(from, take.zero + had->ev.back().t);
		if (const arr::Lane* p = take.s.find(arr::PATTERN, h.id); p && !p->ev.empty()) from = std::max(from, take.zero + p->ev.back().t);
		if (from < h.tick) take.set(like, from, h.was);
	}
	if (b == began_.end()) began_.push_back({h.id, h.key, h.how, h.tick});
	take.set(like, h.tick, h.v);
}

std::string Arrangement::play(Source s, int32_t at, int32_t to, bool stops) {
	const arr::Song& from = s == TAKE ? take.s : song;
	if (from.empty()) return s == TAKE ? "Nothing kept yet: press play and perform" : "The song is empty";
	if (!core_) return "PUSH CORE is missing";
	const int64_t since = APP->engine->getFrame() - core::SongLink::get().aliveFrame.latest();
	if (since > -8192 && since < core::SongLink::kAliveFrames) return "SENTIER is playing its song: stop it first";
	source_ = s, played_ = from, to_ = std::max(0, to), stops_ = stops;
	publish(), audioChanged();
	tell(Cmd::PLAY, from.floorBar(std::max(0, std::min(at, from.len - 1))));
	return "";
}
void Arrangement::stop() {
	if (AudioTracks::get().recording() == AudioTracks::WAITING) AudioTracks::get().cancel();
	tell(Cmd::STOP);
}
void Arrangement::resume() { tell(Cmd::RESUME); }
int Arrangement::hands() const {
	int n = 0;
	if (playing() && newest_)
		for (int k = 0; k < newest_->count; k++) n += newest_->lanes[k].hand.load(std::memory_order_relaxed);
	return n;
}
bool Arrangement::hand(arr::Kind k, int64_t id, int32_t key, uint8_t how) const {
	if (playing() && newest_)
		for (int i = 0; i < newest_->count; i++)
			if (newest_->lanes[i].kind == k && newest_->lanes[i].id == id && (k != arr::CONTROL || (newest_->lanes[i].key == key && newest_->lanes[i].how == how))) return newest_->lanes[i].hand.load(std::memory_order_relaxed);
	return false;
}

void Arrangement::keep() {
	undo_.push_back(song), redo_.clear();
	if (undo_.size() > 60) undo_.erase(undo_.begin());
}
void Arrangement::changed() {
	song.tidy();
	if (song.empty()) ++viewGeneration;
	audioChanged();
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
	++viewGeneration;
	changed();
	return true;
}

static const char* const kKeys[arr::kKinds] = {"scene", "tempo", "macro", "pattern", "mute", "solo", "level", "control", "audio"};
static json_t* audioJson(const arr::AudioLanes& s) {
	const AudioTracks& a = AudioTracks::get();
	json_t *j = json_object(), *tracks = json_array(), *clips = json_array();
	for (int k = 0; k < arr::kAudioTracks; k++) {
		const arr::AudioTrack& t = s.tracks[k];
		if (t.on) json_array_append_new(tracks, json_pack("{s:i,s:s,s:i,s:i,s:b,s:f,s:b}", "track", k, "name", t.name.c_str(), "channel", t.channel, "input", t.input, "stereo", int(t.stereo), "gain", double(t.gain), "muted", int(t.muted)));
	}
	for (const arr::AudioClip& c : s.clips) {
		json_t* o = json_pack("{s:i,s:i,s:i,s:i,s:i,s:f,s:b,s:f,s:i,s:i,s:b}", "track", c.track, "t", int(c.t), "len", int(c.len), "in", int(c.in), "loop", int(c.loop), "bpm", c.bpm, "follow", int(c.follow),
		                      "gain", double(c.gain), "fadeIn", int(c.fadeIn), "fadeOut", int(c.fadeOut), "muted", int(c.muted));
		// from the session's folder, so that the two can be moved together; and where it is now
		json_object_set_new(o, "file", json_string(a.shortened(c.file).c_str())), json_object_set_new(o, "was", json_string(a.resolve(c.file).c_str()));
		json_array_append_new(clips, o);
	}
	json_object_set_new(j, "tracks", tracks), json_object_set_new(j, "clips", clips);
	return j;
}
static void audioFrom(json_t* j, arr::Song& s) {
	auto num = [](json_t* o, const char* k, double lo, double hi) { return std::max(lo, std::min(json_number_value(json_object_get(o, k)), hi)); };
	auto text = [](json_t* o, const char* k) { const char* p = json_string_value(json_object_get(o, k)); return std::string(p ? p : ""); };
	size_t i;
	json_t* o;
	json_array_foreach(json_object_get(j, "tracks"), i, o) {
		const int k = int(num(o, "track", -1, arr::kAudioTracks));
		if (k < 0 || k >= arr::kAudioTracks) continue;
		arr::AudioTrack& t = s.audio.tracks[k];
		t.on = true, t.name = text(o, "name"), t.channel = int(num(o, "channel", -1, 15)), t.input = int(num(o, "input", 0, 7)), t.stereo = json_is_true(json_object_get(o, "stereo"));
		t.gain = float(num(o, "gain", -96, 24)), t.muted = json_is_true(json_object_get(o, "muted"));
	}
	json_array_foreach(json_object_get(j, "clips"), i, o) {
		arr::AudioClip c;
		c.track = int(num(o, "track", -1, arr::kAudioTracks)), c.file = text(o, "file");
		if (c.track < 0 || c.track >= arr::kAudioTracks || !s.audio.tracks[c.track].on || c.file.empty()) continue;
		c.t = int32_t(num(o, "t", 0, 1e8)), c.len = int32_t(num(o, "len", 0, 1e8)), c.in = int32_t(num(o, "in", 0, 1e8)), c.loop = int32_t(num(o, "loop", 0, 1e8));
		c.bpm = num(o, "bpm", 20, 999), c.follow = json_is_true(json_object_get(o, "follow")), c.gain = float(num(o, "gain", -96, 24)), c.muted = json_is_true(json_object_get(o, "muted"));
		c.fadeIn = int32_t(num(o, "fadeIn", 0, c.len)), c.fadeOut = int32_t(num(o, "fadeOut", 0, c.len - c.fadeIn));
		if (const std::string was = text(o, "was"); !was.empty()) AudioTracks::get().elsewhere(c.file, was);
		s.audio.put(c);
	}
}
static json_t* songJson(const arr::Song& s, int32_t len) {
	json_t* j = json_object();
	json_object_set_new(j, "bar", json_integer(s.bar));
	json_object_set_new(j, "len", json_integer(len));
	if (s.loopB > s.loopA) json_object_set_new(j, "loop", json_pack("[i,i,b]", int(s.loopA), int(s.loopB), int(s.loop)));
	json_t* a = json_array();
	for (const arr::Lane& l : s.lanes)
		if (!l.ev.empty()) {
			json_t* o = json_pack("{s:s,s:I,s:s,s:s}", "kind", l.kind == arr::CONTROL && l.how == kMixControl ? "mix" : kKeys[l.kind], "id", (json_int_t) l.id, "name", l.name.c_str(), "ev", arr::toText(l.ev).c_str());
			if (l.kind == arr::CONTROL) json_object_set_new(o, "key", json_integer(l.key)), json_object_set_new(o, "how", json_integer(l.how)), json_object_set_new(o, "what", json_string(l.what.c_str()));
			json_t* cuts = json_array();
			for (const arr::Ev& e : l.ev) if (e.bend == arr::kCut) json_array_append_new(cuts, json_integer(e.t));
			if (json_array_size(cuts)) json_object_set_new(o, "cuts", cuts);
			else json_decref(cuts);
			json_array_append_new(a, o);
		}
	json_object_set_new(j, "lanes", a);
	if (!s.parts.empty()) {
		json_t* p = json_array();
		for (const arr::Part& q : s.parts) json_array_append_new(p, json_pack("[i,s]", int(q.t), q.name.c_str()));
		json_object_set_new(j, "parts", p);
	}
	if (!s.audio.empty()) json_object_set_new(j, "audio", audioJson(s.audio));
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
		// An older reader skips "mix" instead of applying these keys to synth knobs.
		const bool mix = k && !std::strcmp(k, "mix");
		for (int n = 0; k && n < arr::AUDIO; n++)
			if (!std::strcmp(k, kKeys[n]) || (n == arr::CONTROL && mix)) {
				arr::Lane like{arr::Kind(n), int64_t(json_integer_value(json_object_get(l, "id"))), name ? name : "", {}, -1, 0, ""};
				if (n == arr::CONTROL) {
					const char* what = json_string_value(json_object_get(l, "what"));
					like.key = int32_t(json_integer_value(json_object_get(l, "key")));
					like.how = mix ? kMixControl : json_integer_value(json_object_get(l, "how")) == core::MK_PARAM ? core::MK_PARAM : core::MK_AUTO;
					if (mix && like.key >= MixCount) break;
					like.what = what ? what : "";
					if (like.key < 0) break;
				}
				arr::Lane& q = s.lane(like);
				q.ev = arr::fromText(json_string_value(json_object_get(l, "ev")));
				if (n == arr::SCENE || n == arr::PATTERN) {
					size_t c;
					json_t* at;
					json_array_foreach(json_object_get(l, "cuts"), c, at)
						for (arr::Ev& e : q.ev) if (json_integer_value(at) == e.t && e.v >= 0.f) e.bend = arr::kCut;
				}
				q.tidy();
			}
	}
	json_t* lo = json_object_get(j, "loop");
	const json_int_t a = json_integer_value(json_array_get(lo, 0)), b = json_integer_value(json_array_get(lo, 1));
	if (a >= 0 && b > a && b <= 100000000) s.loopA = int32_t(a), s.loopB = int32_t(b), s.loop = json_is_true(json_array_get(lo, 2));
	json_array_foreach(json_object_get(j, "parts"), i, l) {
		const json_int_t t = json_integer_value(json_array_get(l, 0));
		const char* name = json_string_value(json_array_get(l, 1));
		if (name && t >= 0 && t < 100000000 && s.parts.size() < 200) s.part(int32_t(t), std::string(name).substr(0, 40));
	}
	audioFrom(json_object_get(j, "audio"), s);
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
	++viewGeneration, ++sessionGeneration;
	if (playing()) stop();
	AudioTracks& a = AudioTracks::get();
	if (a.recording() == AudioTracks::WAITING) a.cancel();
	// Even NO can have a completed take waiting in the writer's queue.
	others_ = true;
	core_ = nullptr;
	machines_.clear();
	source_ = SONG, to_ = 0, stops_ = false;
	a.armed = 0;
	for (Heard h; heard_.pop(h);) {}  // of the rack of before
	const uint32_t serial = take.serial + 1;
	take = arr::Take(), take.serial = serial;
	song = played_ = arr::Song();
	publish();  // invalidate the old plan even when IDs and addresses are reused
	undo_.clear(), redo_.clear(), wiped_ = arr::Song();
	if (json_t* j = json_object_get(rootJ, "arrangement")) song = songFrom(j);
	if (json_t* j = json_object_get(rootJ, "arrangementTake")) take.s = songFrom(j);
	keep_ = !json_is_false(json_object_get(rootJ, "arrangementKeep"));
	forget_ = true, began_.clear();
	audioRate_ = 0.f;  // its sounds at the next step: its folder is not known yet
	again_ = true;
}
}  // namespace appeng

namespace host {
void orderSave(json_t* rootJ);  // the machines as they were carried in the list (host/Host.cpp)
void orderLoad(json_t* rootJ);
void arrangementSave(json_t* rootJ) { appeng::Arrangement::get().save(rootJ), orderSave(rootJ); }
void arrangementLoad(json_t* rootJ) { appeng::Arrangement::get().load(rootJ), orderLoad(rootJ); }
}  // namespace host
