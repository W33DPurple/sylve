// (app) The end of PushCore.cpp when it is built into the application.
#include "AppBridge.hpp"
namespace appcore {
int cutIndex(int param) { return param - PushCore::cutP(0, 0); }
void prepareMix(rack::engine::Module* core, const MixAhead& next) {
	if (auto* pc = dynamic_cast<PushCore*>(core)) pc->mixAhead_ = next;
}
float masterFilter(rack::engine::Module* core, int k, float set) {
	auto* pc = dynamic_cast<PushCore*>(core);
	if (!pc || k < 0 || k >= 5) return -1.f;
	auto& x = pc->bus_.xone;
	float* fields[] = {&x.freq, &x.reso, &x.type, &x.lfo, &x.rate};
	const auto& law = clairiere::kXoneKnobs[k];
	if (set >= 0.f) *fields[k] = law.law == clairiere::LAW_LIST ? std::round(std::min(set, 1.f) * law.hi) : std::min(set, 1.f);
	return *fields[k] / law.hi;
}
void restorePage(rack::engine::Module* core, int key, float v) {
	if (auto* pc = dynamic_cast<PushCore*>(core))
		pc->pageAsks_.push({key >> 16, (key >> 8) & 255, key & 255, int(v), 0, true});
}
bool readMixEdit(rack::engine::Module* core, MixEdit& edit) {
	auto* pc = dynamic_cast<PushCore*>(core);
	return pc && pc->mixEdits_.pop(edit);
}
bool isCore(rack::engine::Module* m) { return dynamic_cast<PushCore*>(m) != nullptr; }
Channel channelOf(rack::engine::Module* core, rack::engine::Module* machine) {
	Channel c;
	auto* pc = dynamic_cast<PushCore*>(core);
	auto* inst = dynamic_cast<Instrument*>(machine);
	if (!pc || !inst) return c;
	wall::Route r = pc->routeOf(inst);
	if (r.kind != wall::Route::Core || r.channel < 0 || r.channel >= kChannels) return c;
	c.index = r.channel;
	c.level = PushCore::levelP(r.channel), c.pan = PushCore::panP(r.channel);
	c.mute = c.whole = PushCore::muteP(r.channel), c.solo = PushCore::soloP(r.channel);
	const PushCore::Spot at = pc->spotOf(inst);  // (voies) it shares it: its own mute
	c.many = std::max(1, chorder::countOf(pc->chHeard_[r.channel].load(std::memory_order_relaxed)));
	if (at.ch == r.channel && at.k >= 0) c.mute = PushCore::cutP(at.ch, at.k);
	return c;
}
// --- (voies) SEVERAL MACHINES ON ONE CHANNEL
static_assert(kOnChannel == chorder::kShare, "AppBridge.hpp says how many machines a channel takes");
static PushCore* firstCore() { return PushCore::sPrimary_.load(std::memory_order_relaxed); }
int channelOf(rack::engine::Module* machine) { return channelOf(firstCore(), machine).index; }
std::string setChannel(rack::engine::Module* machine, int ch) {
	PushCore* pc = firstCore();
	return pc ? pc->putOnChannel(dynamic_cast<Instrument*>(machine), ch) : "PUSH CORE is missing";
}
std::string swapChannels(int a, int b) {
	PushCore* pc = firstCore();
	return pc ? pc->swapChannels(a, b) : "PUSH CORE is missing";
}
bool channelByHand(rack::engine::Module* machine) {
	PushCore* pc = firstCore();
	int c = 0, k = 0;
	return pc && machine && pc->seats_.find(machine->id, c, k) && pc->seats_.hand[c][k];
}
int machinesOf(int ch, rack::engine::Module* out[kOnChannel]) {
	PushCore* pc = firstCore();
	int n = 0;
	if (pc && ch >= 0 && ch < kChannels) pc->eachOn(ch, [&](Instrument* i) { if (n < kOnChannel) out[n++] = i; });
	return n;
}
rack::engine::Module* frontOf(int ch) {
	PushCore* pc = firstCore();
	return pc ? pc->xlChannelMachine(ch) : nullptr;
}
bool machineMuted(rack::engine::Module* machine) {
	PushCore* pc = firstCore();
	const Channel c = channelOf(pc, machine);
	return c.mute >= 0 && (pc->params[c.mute].getValue() > 0.5f || pc->params[c.whole].getValue() > 0.5f);
}
void muteMachine(rack::engine::Module* machine, bool on) {
	PushCore* pc = firstCore();
	const Channel c = channelOf(pc, machine);
	if (c.mute < 0) return;
	const auto gesture = nextMixGesture();
	turnMix(pc, c.mute, on ? 1.f : 0.f, gesture);
	if (!on && c.whole != c.mute) turnMix(pc, c.whole, 0.f, gesture);
}
void looksAt(rack::engine::Module* machine) {
	if (PushCore* pc = firstCore()) pc->onScreen_ = machine ? machine->id : -1;
}
Channel channelAt(int index) {
	Channel c;
	if (index < 0 || index >= kChannels) return c;
	c.index = index;
	c.level = PushCore::levelP(index), c.pan = PushCore::panP(index), c.mute = c.whole = PushCore::muteP(index), c.solo = PushCore::soloP(index);
	return c;
}
bool channelFree(rack::engine::Module* core, int index) {
	auto* pc = dynamic_cast<PushCore*>(core);
	if (!pc || index < 0 || index >= kChannels) return false;
	if (index < kInChannels && (pc->inputs[PushCore::IN_L_INPUT + index].isConnected() || pc->inputs[PushCore::IN_R_INPUT + index].isConnected())) return false;
	bool free = true;
	pc->eachOn(index, [&](Instrument*) { free = false; });
	return free;
}
CoreParams coreParams() {
	return {PushCore::BPM_PARAM, PushCore::SWING_PARAM, PushCore::RUN_PARAM, PushCore::METRO_PARAM, PushCore::ROOT_PARAM, PushCore::MOOD_PARAM, PushCore::MASTER_PARAM};
}
int clockOf(rack::engine::Module* core) {
	auto* c = dynamic_cast<PushCore*>(core);
	const int m = c ? c->syncMode_.load(std::memory_order_relaxed) : int(midisync::OFF);
	return m == midisync::LINK ? 2 : m == midisync::FOLLOW ? 1 : 0;
}

std::string push23Said(rack::engine::Module* core) {
	auto* c = dynamic_cast<PushCore*>(core);
	return c ? c->io_.modernText() : "";
}
void push23Look(rack::engine::Module* core) {
	if (auto* c = dynamic_cast<PushCore*>(core)) c->io_.requestScan();
}
void push23Message(rack::engine::Module* core, const std::vector<uint8_t>& bytes) {
	if (auto* c = dynamic_cast<PushCore*>(core)) c->io_.pretendMessage(bytes);
}

int sendParam(int b, int c) { return b >= 0 && b < 4 && c >= 0 && c < kChannels ? PushCore::sendP(b, c) : -1; }
int returnParam(int b) { return b >= 0 && b < 4 ? PushCore::retP(b) : -1; }
std::string busName(int t) { return core::sfx::kBusTypeList[core::sfx::clampBusType(t)].name; }

// --- MIXER (lot22)
static PushCore* coreAt(rack::engine::Module* m, int c) {
	auto* pc = dynamic_cast<PushCore*>(m);
	return c >= 0 && c < kChannels ? pc : nullptr;
}
StripLook stripLook(rack::engine::Module* core, int c) {
	StripLook l;
	if (PushCore* p = coreAt(core, c)) {
		const auto lo = std::memory_order_relaxed;
		l.peak = p->chPeak_[c].load(lo), l.mean = p->chMean_[c].load(lo), l.taken = p->taken_[c].load(lo);
		const uint8_t f = p->duckFlags_[c].load(lo);
		l.self = f & 1, l.twice = f & 2;
	}
	return l;
}
float stripPlace(rack::engine::Module* core, int c, int set) {
	PushCore* p = coreAt(core, c);
	return p ? clairiere::mouse::place(p->chStrip_[c], p->bus_.sc, set) : 0.f;
}
float stripHome(int set) { return clairiere::mouse::place(clairiere::Settings(), core::ScBusSet(), set); }
std::string stripSays(rack::engine::Module* core, int c, int set) {
	char t[32] = "";
	if (PushCore* p = coreAt(core, c)) clairiere::mouse::words(p->chStrip_[c], p->bus_.sc, set, t, sizeof(t));
	return t;
}
int stripPositions(int set) { return clairiere::mouse::positions(set); }
std::string stripPosition(int set, int k) {
	clairiere::Settings s;
	core::ScBusSet sc;
	char t[32] = "";
	clairiere::mouse::put(s, sc, set, float(k) / std::max(1, stripPositions(set) - 1), true);
	clairiere::mouse::words(s, sc, set, t, sizeof(t));
	return t;
}
static void askStrip(PushCore* p, uint8_t op, int a, float v) {
	if (!p) return;
	PushCore::XlAsk q;
	q.op = op, q.a = a, q.v = v;
	p->xlAsks_.push(q);
}
void stripPut(rack::engine::Module* core, int c, int set, float at, bool alone) { askStrip(coreAt(core, c), PushCore::XlAsk::STRIP, c + 256 * set + (alone ? 65536 : 0), at); }
std::string insertName(rack::engine::Module* core, int c) {
	PushCore* p = coreAt(core, c);
	const int f = p ? p->chIns_[c]->shownFx.load(std::memory_order_relaxed) : 0;
	return f > core::IFX_NONE && f < core::IFX_COUNT ? core::insertSpec(f).name : "";
}
InsertKnob insertKnob(rack::engine::Module* core, int c, int k) {
	InsertKnob r;
	PushCore* p = coreAt(core, c);
	if (!p) return r;
	const core::InsertShown& s = p->chIns_[c]->shown;
	const auto lo = std::memory_order_relaxed;
	const bool b = s.edit.load(lo) != 0;
	const int f = (b ? s.fx2 : s.fx).load(lo);
	if (f <= core::IFX_NONE || f >= core::IFX_COUNT) return r;
	if (k == -2) {
		r.place = (b ? s.mix2 : s.mix).load(lo), r.home = 1.f, r.name = "MIX", r.text = rack::string::f("%.0f%%", r.place * 100.f);
		return r;
	}
	const core::InsertSpec& sp = core::insertSpec(f);
	if (k < 0 || k >= sp.count) return r;
	const float top = std::max(1, sp.p[k].steps - 1), v = s.p[k].load(lo);
	char t[24] = "";
	core::insertValueText(f, k, v, t, sizeof(t));
	r.name = sp.p[k].name, r.text = t, r.positions = sp.p[k].steps, r.place = v / top, r.home = sp.p[k].def / top;
	return r;
}
void insertPut(rack::engine::Module* core, int c, int k, float at) {
	const InsertKnob n = insertKnob(core, c, k);
	askStrip(coreAt(core, c), PushCore::XlAsk::INSERT, c + 256 * (k + 8), n.positions > 1 ? std::round(at * (n.positions - 1)) : at);
}
void insertMenu(rack::engine::Module* core, int c, rack::ui::Menu* m) {
	if (PushCore* p = coreAt(core, c)) facade::insertMenu(m, p->chIns_[c].get());
}

std::vector<BusType> busTypes() {
	std::vector<BusType> v;
	for (int r = 0; r < core::sfx::kBusTypes; r++) {
		const int t = core::sfx::busTypeAtRank(r);
		if (core::sfx::moduleOfBusType(t) == static_cast<int>(core::sfx::MOD_NONE)) v.push_back({t, core::sfx::busWordOf(t), t ? core::sfx::kBusTypeTable.list().name(t) : ""});
	}
	return v;
}
std::string busWord(int t) { return core::sfx::busWordOf(t); }
InsertKnob busKnob(rack::engine::Module* core, int b, int k) {
	InsertKnob r;
	auto* p = dynamic_cast<PushCore*>(core);
	if (!p || b < 0 || b > 3) return r;
	const core::corefx::Fx fx = p->coreFx();
	const int t = core::corefx::busPageTarget(fx, b, k);
	if (t < 0) return r;
	const core::sfx::BusRef& now = fx.bus[b];
	char s[24] = "";
	core::sfx::busKnobText(now, k, s, sizeof(s));
	r.name = core::sfx::busKnobName(now, k), r.text = s;
	r.place = core::corefx::read(fx, t), r.positions = core::corefx::slotOf(fx, t).steps;
	core::sfx::ReverbSet rv;  // the same type, new: where a double click puts it back
	core::sfx::EchoSet ec;
	core::sfx::BusMore more;
	if (now.rv) rv.engine = now.rv->engine;
	if (now.ec) ec.engine = now.ec->engine;
	more.family = now.m->family;
	core::corefx::Fx fresh;
	fresh.bus[b] = core::sfx::BusRef{&rv, &ec, &more};
	r.home = std::max(0.f, core::corefx::read(fresh, t));
	return r;
}
void busPut(rack::engine::Module* core, int b, int k, float at) {
	if (b >= 0 && b < 4 && k >= 0 && k <= core::sfx::kEngineKnobs) askStrip(dynamic_cast<PushCore*>(core), PushCore::XlAsk::BUS, b + 256 * k, at);
}

// --- the XL and the macros
static PushCore* coreOf(rack::engine::Module* m) { return dynamic_cast<PushCore*>(m); }
static void askXl(rack::engine::Module* core, uint8_t op, int a, float v = 0.f, uint64_t gesture = 0) {
	if (PushCore* c = coreOf(core)) {
		PushCore::XlAsk q;
		q.op = op, q.a = a, q.v = v, q.gesture = gesture;
		c->xlAsks_.push(q);
	}
}
using XA = PushCore::XlAsk;
Xl xl(rack::engine::Module* core) {
	Xl x;
	PushCore* c = coreOf(core);
	if (!c) return x;
	const auto& f = c->xlFinder_;
	const bool automatic = c->xlAuto_.load(std::memory_order_relaxed);
	if (automatic ? f.state == xldev::Finder::OPEN : c->xlIn_.getDeviceId() >= 0) {
		x.state = c->xlBusy_ ? Xl::BUSY : Xl::FOUND;
		x.model = c->xlModel_.load(std::memory_order_relaxed) == xldev::M_XL3 ? "Launch Control XL 3" : "Launch Control XL";
		x.port = automatic ? f.chosen.inName : c->xlIn_.getDeviceName(c->xlIn_.getDeviceId());
	}
	else if (automatic && f.state == xldev::Finder::PROBING) x.state = Xl::ASKING;
	x.mode = c->xlMode(), x.plane = c->xlPlane2() ? 1 : 0, x.pair = c->xlPair_.load(std::memory_order_relaxed);
	const wall::Banks bk = c->wallBanks();
	x.base = lcxl::baseOf(bk, bk.clamp(c->console_.bank)), x.more = bk.core > 1;
	x.learn = c->xlLearn_, x.picked = c->xlLearnCtl_, x.learnt = c->xlAssign_.count();
	return x;
}
const char* xlModeName(int m) { return m >= 0 && m < xlmode::kModes ? xlmode::kModeNames[m] : ""; }
XlCell xlCell(rack::engine::Module* core, int k, const std::string& slug) {
	XlCell r;
	PushCore* c = coreOf(core);
	if (!c) return r;
	const int mode = c->xlMode(), plane = c->xlPlane2() ? 1 : 0;
	if (const xlmode::Assign* as = c->xlAssign_.at(mode, plane, k)) {
		char current[17] = {};
		r.text = std::string(as->who) + " " + PushCore::trackControlName(as->module, as->target, as->name, current), r.learnt = true;
		return r;
	}
	const xlmode::Builtin b = xlmode::builtin(mode, plane, k, c->xlPair_.load(std::memory_order_relaxed));
	r.channel = b.col >= 0;
	switch (b.what) {
		case xlmode::B_LEVEL: r.text = "Level"; break;
		case xlmode::B_SEND: r.text = std::string("Send ") + char('A' + (b.arg & 3)); break;
		case xlmode::B_PAN: r.text = "Pan"; break;
		case xlmode::B_WIDTH: r.text = "Width"; break;
		case xlmode::B_FILTER: r.text = "Filter"; break;
		case xlmode::B_DRIVE: r.text = "Drive"; break;
		case xlmode::B_COMP: r.text = "Comp"; break;
		case xlmode::B_EQ: r.text = b.arg == 2 ? "Highs" : b.arg == 1 ? "Mids" : "Lows"; break;
		case xlmode::B_SPACE: r.text = b.arg ? "Echo" : "Reverb"; break;
		case xlmode::B_RETURN: r.text = std::string("Return ") + char('A' + (b.arg & 3)); break;
		case xlmode::B_PLAY: r.text = xlplay::label(xlplay::find(slug.c_str()), b.arg); break;
		case xlmode::B_LIVE: r.text = "LIVE " + std::to_string(b.arg + 1); break;
		case xlmode::B_ORAGE: r.text = xlmode::kOrage[b.arg].label; break;
		case xlmode::B_MACRO: r.text = "Macro " + std::to_string(b.arg + 1); break;
		case xlmode::B_MACRO_LFO: r.text = "LFO " + std::to_string(b.arg + 1); break;
		case xlmode::B_MUTE: r.text = "Mute"; break;
		case xlmode::B_SOLO: r.text = "Solo"; break;
		case xlmode::B_SELECT: r.text = "Select"; break;
		case xlmode::B_TRACK: r.text = "Track " + std::to_string(b.col + 1); break;
		case xlmode::B_FILL: r.text = "FILL"; break;
		case xlmode::B_GEN: r.text = "GEN"; break;
		case xlmode::B_MUTATE: r.text = "MUTATE"; break;
		case xlmode::B_UNDO: r.text = "Undo"; break;
		case xlmode::B_XFADE: r.text = "Crossfade"; break;
		case xlmode::B_GSWING: r.text = "Swing"; break;
		case xlmode::B_GNUDGE: r.text = "Nudge"; break;
		default: break;
	}
	return r;
}
void xlMode(rack::engine::Module* core, int m) { askXl(core, XA::MODE, m); }
void xlPlane(rack::engine::Module* core, int p) { askXl(core, XA::PLANE, p); }
void xlPair(rack::engine::Module* core, int p) { askXl(core, XA::PAIR, p); }
void xlBank(rack::engine::Module* core, bool right) { askXl(core, XA::BANK, right); }
void xlLearn(rack::engine::Module* core, bool on) { askXl(core, XA::LEARN, on); }
void xlPick(rack::engine::Module* core, int k) { askXl(core, XA::PICK, k); }
void xlForget(rack::engine::Module* core, int k) { askXl(core, XA::FORGET, k); }
void xlForgetAll(rack::engine::Module* core) {
	if (PushCore* c = coreOf(core)) c->xlClearAsk_.store(true, std::memory_order_release);
}
void xlSearch(rack::engine::Module* core) {
	if (PushCore* c = coreOf(core)) {
		c->xlAuto_.store(true, std::memory_order_relaxed);
		c->xlRelease();
		c->xlFinder_.reset();
		c->xlScan_ = 2.f;
	}
}
bool xlTake(rack::engine::Module* core, rack::engine::Module* machine, int param) {
	PushCore* c = coreOf(core);
	if (!c || !machine || param < 0 || param >= int(machine->params.size())) return false;
	PushCore::XlAsk q;
	q.op = XA::TAKE;
	core::MacroLearnTurn& t = q.turn;
	t.module = machine->id;
	if (machine == core) {  // Core: the strips' levels, pans, sends
		for (int ch = 0; ch < kChannels && t.target < 0; ch++) {
			int w = param == PushCore::levelP(ch) ? int(PushCore::XC_LEVEL) : param == PushCore::panP(ch) ? int(PushCore::XC_PAN) : -1;
			for (int s = 0; s < 4 && w < 0; s++)
				if (param == PushCore::sendP(s, ch)) w = PushCore::XC_SEND0 + s;
			if (w < 0) continue;
			t.target = xlmode::consoleTarget(ch, w);
			std::snprintf(t.who, sizeof(t.who), "CORE");
			std::snprintf(t.name, sizeof(t.name), "ch %d %s", ch + 1, PushCore::xlChWhat(w));
		}
		if (t.target < 0) return false;
	}
	else {
		auto* inst = dynamic_cast<Instrument*>(machine);
		rack::engine::ParamQuantity* p = machine->getParamQuantity(param);
		if (!inst || !p) return false;
		t.target = param, t.kind = core::MK_PARAM;
		std::snprintf(t.who, sizeof(t.who), "%s", inst->pushName());
		std::snprintf(t.name, sizeof(t.name), "%s", p->getLabel().c_str());
	}
	c->xlAsks_.push(q);
	return true;
}
Macro macro(rack::engine::Module* core, int n) {
	Macro r;
	PushCore* c = coreOf(core);
	if (!c || !core::MacroSet::valid(n)) return r;
	const core::Macro& m = c->macro_.set.m[n];
	r.named = m.name[0], r.name = r.named ? m.name : "MACRO " + std::to_string(n + 1);
	r.value = m.value;
	for (int i = 0; i < core::kMacroTargets; i++)
		if (m.t[i].used()) {
			char line[48];
			auto t = m.t[i];
			char current[17] = {};
			PushCore::trackControlName(t.module, t.target, t.name, current);
			if (*current) std::snprintf(t.name, sizeof(t.name), "%s", current);
			core::MacroSet::targetText(t, line, sizeof(line));
			r.targets.push_back({i, line, t.module, t.name, t.depth});
		}
	return r;
}
int macroLearning(rack::engine::Module* core) { PushCore* c = coreOf(core); return c ? c->macro_.learning : -1; }
void macroLearn(rack::engine::Module* core, int n) { askXl(core, XA::M_LEARN, n); }
void macroValue(rack::engine::Module* core, int n, float v, uint64_t gesture) { askXl(core, XA::M_VALUE, n, v, gesture); }
void restoreMacro(rack::engine::Module* core, int n, float v) { askXl(core, XA::A_MACRO, n, v); }
static void askMacro(rack::engine::Module* core, uint8_t op, int n, int index = -1, float v = 0.f, const char* name = "") {
	if (PushCore* c = coreOf(core)) {
		core::MacroAsk a;
		a.op = op, a.macro = int8_t(n), a.index = int8_t(index), a.v = v;
		std::snprintf(a.name, sizeof(a.name), "%s", name);
		c->macroAsks_.push(a);
	}
}
void macroName(rack::engine::Module* core, int n, const std::string& s) { askMacro(core, core::MacroAsk::RENAME, n, -1, 0.f, s.c_str()); }
void macroClear(rack::engine::Module* core, int n) { askMacro(core, core::MacroAsk::CLEAR, n); }
void macroRemove(rack::engine::Module* core, int n, int i) { askMacro(core, core::MacroAsk::REMOVE, n, i); }
void macroDepth(rack::engine::Module* core, int n, int i, float d) { askMacro(core, core::MacroAsk::DEPTH, n, i, d); }
static bool macroRoom(PushCore* c, int n, int64_t module, int target, int kind) {
	if (!core::MacroSet::valid(n)) return false;
	for (const core::MacroTarget& t : c->macro_.set.m[n].t)
		if (!t.used() || t.same(module, target, kind)) return true;
	return false;
}
Take macroTake(rack::engine::Module* core, int n, rack::engine::Module* machine, int param) {
	PushCore* c = coreOf(core);
	auto* inst = dynamic_cast<Instrument*>(machine);
	rack::engine::ParamQuantity* p = machine && param >= 0 && param < int(machine->params.size()) ? machine->getParamQuantity(param) : nullptr;
	if (!c || !inst || !p) return TAKE_NO;
	if (!macroRoom(c, n, machine->id, param, core::MK_PARAM)) return TAKE_FULL;
	core::MacroAsk a;
	a.op = core::MacroAsk::ADD, a.macro = int8_t(n), a.module = machine->id, a.target = param, a.v = p->getScaledValue();
	std::snprintf(a.who, sizeof(a.who), "%s", inst->pushName());
	std::snprintf(a.name, sizeof(a.name), "%s", p->getLabel().c_str());
	c->macroAsks_.push(a);
	return TAKE_DONE;
}
Take settingTake(rack::engine::Module* core, int n, rack::engine::Module* machine, int setting, std::string& name) {
	PushCore* c = coreOf(core);
	auto* inst = dynamic_cast<Instrument*>(machine);
	const core::ModTable* t = inst ? inst->refTable() : nullptr;
	const int i = t && setting >= 0 ? t->findAuto(setting) : -1;
	if (!c || i < 0) return TAKE_NO;
	const core::ModTarget& r = t->t[i];
	char say[24] = "";
	if (!inst->refShown(i, say, sizeof(say)))
		std::snprintf(say, sizeof(say), "%s%s%s", r.prefix, r.prefix[0] ? ":" : "", r.name);
	name = say;
	float v = 0.f;
	if (!inst->refGet(r.ref, v) || !(r.max > r.min)) return TAKE_NO;
	if (n < 0) {
		PushCore::XlAsk q;
		q.op = XA::TAKE;
		q.turn.module = machine->id, q.turn.target = setting, q.turn.kind = core::MK_AUTO;
		std::snprintf(q.turn.who, sizeof(q.turn.who), "%s", inst->pushName());
		std::snprintf(q.turn.name, sizeof(q.turn.name), "%.16s", say);
		c->xlAsks_.push(q);
		return TAKE_DONE;
	}
	if (!macroRoom(c, n, machine->id, setting, core::MK_AUTO)) return TAKE_FULL;
	core::MacroAsk a;
	a.op = core::MacroAsk::ADD, a.macro = int8_t(n), a.module = machine->id, a.target = setting, a.kind = core::MK_AUTO;
	a.v = rack::math::clamp((v - r.min) / (r.max - r.min), 0.f, 1.f);
	std::snprintf(a.who, sizeof(a.who), "%s", inst->pushName());
	std::snprintf(a.name, sizeof(a.name), "%.16s", say);
	c->macroAsks_.push(a);
	return TAKE_DONE;
}
// --- the arrangement
float macroNow(rack::engine::Module* core, int n) {
	PushCore* c = coreOf(core);
	return c && core::MacroSet::valid(n) ? c->macro_.set.m[n].value : -1.f;
}
bool arrange(rack::engine::Module* core, ArrangeOp op, int a, float v) {
	PushCore* c = coreOf(core);
	if (!c) return false;
	PushCore::XlAsk q;
	q.op = op == ARR_SCENE ? XA::A_SCENE : op == ARR_MACRO ? XA::A_MACRO : XA::A_PLAYS, q.a = a, q.v = v;
	return c->arrAsks_.push(q);
}
// --- the page of SESSION
static bool sceneAsk(uint8_t op, int a, int b) {
	PushCore* pc = firstCore();
	PushCore::SceneAsk q;
	q.op = op, q.a = a, q.b = b;
	return pc && pc->sceneAsks_.push(q);
}
bool sceneChange(SceneOp op, int n, int from) {
	using A = PushCore::SceneAsk;
	return op == SCENE_COPY ? sceneAsk(A::COPY, from, n) : sceneAsk(op == SCENE_ROW ? A::SAME_ROW : A::EMPTY, n, n);
}
bool sceneTell(SceneTell what, int a, int b, float v, int64_t key, const char* text) {
	PushCore* pc = firstCore();
	PushCore::SceneAsk q;
	q.op = PushCore::SceneAsk::TELL, q.tell = what, q.a = a, q.b = b, q.v = v, q.key = key;
	std::snprintf(q.text, sizeof(q.text), "%s", text);
	return pc && pc->sceneAsks_.push(q);
}
RackNow rackNow() {
	RackNow r;
	if (PushCore* pc = firstCore()) {
		r.plays = pc->appPlays_.load(std::memory_order_relaxed), r.waits = pc->appWaits_.load(std::memory_order_relaxed);
		r.to = pc->appFadeTo_.load(std::memory_order_relaxed), r.fade = pc->appFade_.load(std::memory_order_relaxed);
		r.mutesBack = pc->sceneMutesOn_, r.fxBack = pc->sceneFxOn_, r.soft = pc->softTakeover_.load(std::memory_order_relaxed);
	}
	r.page = session::clampScenePage(session::sharedPage().load(std::memory_order_relaxed));
	r.onBar = core::Registry::get().sceneOnBar.load(std::memory_order_relaxed);
	return r;
}
rack::engine::Module* theCore() { return firstCore(); }
std::vector<RackSet> rackSets() {
	std::vector<RackSet> l;
	if (PushCore* pc = firstCore()) {
		const livesets::Shelf& sh = pc->sets_.shelf.read();
		for (int k = 0; k < livesets::kSets; k++)
			if (sh.has[k]) l.push_back({k, sh.name[k], sh.info[k], pc->sets_.lander.current == k});
	}
	return l;
}
int rackSetKeep() {
	PushCore* pc = firstCore();
	if (!pc || pc->sets_.lander.saveAsk.load() >= 0) return 0;
	const livesets::Shelf& sh = pc->sets_.shelf.read();
	for (int k = 0; k < livesets::kSets; k++)
		if (!sh.has[k]) return pc->sets_.lander.saveAsk.store(k, std::memory_order_release), k + 1;
	return 0;
}
bool rackSetGo(int slot) { return sceneAsk(PushCore::SceneAsk::SET_GO, slot, 0); }
}  // namespace appcore
