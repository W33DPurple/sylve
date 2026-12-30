#include "LibertyPlace.hpp"  // (lot1512 surface)
#include "Instrument.hpp"
#include <thread>
#ifdef PUSHRACK_APP
#include "AppTouch.hpp"
#include "HarmonyLink.hpp"
#endif
#include "JeuRack.hpp"  // (2026-11-17, SONS3 jeu) "pushFeel"
#include "ScenePages.hpp"  // (patterns32) the scene buttons = the rack page shown
#include "RackNrg.hpp"  // (lot 0812B) the rack's reach of its ENERGY
#include "Drive.hpp"  // (lot 0812C live) its table, warmed below
#include "AllScenes.hpp"

// (corr2 flux F5, contract 6) MOD:ALL reads the machine's links through this
// (Instrument::modLinkCount / modLinkText / modLinkDelete, declared by onde).
namespace {
struct InstrumentLinks : core::ModLinks {
	Instrument* self;
	explicit InstrumentLinks(Instrument* s) : self(s) {}
	int count() const override { return self->modLinkCount(); }
	bool text(int i, char* src8, char* dst8, float& amount) const override { return self->modLinkText(i, src8, dst8, amount); }
	bool remove(int i) override { return self->modLinkDelete(i); }
};
}  // namespace

Instrument::Instrument() {
	doze_.holdSeconds = 4.f;  // (corr flux F21) a replica: 4 s of silence before it sleeps
	doze_.floor = 1e-3f;      // under 1 mV (-80 dB under 10 V): the leaks of the analog models count as silence
	cpuMeter_.clock = core::clockReadCost();  // (corr flux F22) measured once, here (UI thread)
	// Not in the registry yet: the derived machine is not built, and the audio thread would
	// give it the Push at once in an empty rack (its virtuals on a null surface): onAdd().
	// (lot 0812C live, ANALYSE_0712 D5) the drives' table of every insert
	// (CLIP, the bodies' drives) built here, not by the first DRIVE heard.
	core::drive::compTable();
}

Instrument::~Instrument() {
	// Already done by onRemove() for a module that was in the engine; this is
	// for the one that never was.
	core::Registry::get().remove(this);
	core::FreezeWorker::get().remove(&freeze_);  // (freeze, 22/11) no-op when onRemove did it
}

void Instrument::onAdd(const AddEvent& e) {
	Module::onAdd(e);
	core::Registry::get().add(this);  // built whole, the engine stopped
	// The bank of params (core/ParamBank.hpp): its buffers, before the first process().
	if (userFolder() && paramBank_.count() != static_cast<int>(params.size()))
		paramBank_.size(static_cast<int>(params.size()), userExtras(), [this](int id) { return userSaves(id); });
	// (freeze, 22/11) FREEZE: the room of what it watches, and the worker that
	// allocates its tape (core/MachineFreeze.hpp); nothing allocated in process().
	freezeOk_ = freezeHas();
	if (freezeOk_) {
#ifdef PUSHRACK_TESTHOOKS  // (v6, L14) the measures' hook: not in the plugin played
		if (const char* at = std::getenv("PUSHRACK_FREEZE_AT"))  // the measures' hook (Instrument.hpp)
			freezeAutoAt_ = static_cast<float>(std::atof(at));
#endif
		freezeParams_.reserve(params.size());
		freezeInputs_.reserve(inputs.size() * kFreezeChannels);
		freezeInCh_.assign(inputs.size(), 0);
		freezeOutCh_.assign(outputs.size(), 0);
		core::FreezeWorker::get().add(&freeze_);
	}
}

/// (lot2012 retourA) LIBERTE turned on the machine: its dose; on FREE the dose
/// a GEN plays (at least core::kFreeFloor), the hand's after it.
void Instrument::libertyFlash() {
	const int hand = core::libertyPercent(liberty_), played = core::libertyPercent(libertyPlayed());
	if (played != hand)
		flash("FREEDOM %d%%  FREE plays %d%%", hand, played);
	else
		flash(liberty_ > 0.f ? "FREEDOM %d%%  GEN leaves its style" : "FREEDOM %d%%  the style exact", hand);
}

void Instrument::onRemove(const RemoveEvent& e) {
	// Rack calls this with the engine stopped, before the module is destroyed:
	// from the next frame on, nobody finds this instrument in the registry, and
	// the handles others kept (Registry::Ref) resolve to nothing. Leaving the
	// table only in the destructor let Push Core read a module being freed.
	core::Registry::get().remove(this);
	focused.store(false, std::memory_order_relaxed);
	if (rackMachine_ >= 0)  // (2026-11-14, r2) what it published on the rack bus, at rest
		core::RackMod::get().publishMachine(rackMachine_, 0.f, 0.f);
	core::VoiceBus::get().drop(id);  // (SONS2 voix) its cell of the voice bus, free
	core::FreezeWorker::get().remove(&freeze_);  // (freeze, 22/11)
	Module::onRemove(e);
}

/// (corrjeu) The params and the data as they are without TEMP (Rack's autosave, a set, a
/// preset, a copy of the module: another thread than process()).
void Instrument::tempToSave() {
	if (temp_.active())
		temp_.openToSave([this](int k) { return tempRead(k); }, [this](int k, float v) { tempWrite(k, v); }, [this](int k) { return tempKept(k) == TK_DATA; });
}
json_t* Instrument::toJsonUnbent() {
	float own[core::Temp::kMax];
	int target[core::Temp::kMax], n = 0;
	auto lock = [this]() {
		while (tempBusy_.test_and_set(std::memory_order_acquire))
			std::this_thread::yield();
	};
	lock();
	tempSaving_.store(true, std::memory_order_relaxed);
	bool data = false;
	for (int i = 0; i < temp_.n; i++)
		data |= tempKept(temp_.item[i].target) == TK_DATA;
	if (data) {
		// What lies in the machine's own state is put back by process(), at its place in the
		// sample; the engine stopped, from here.
		tempAsk_.store(1, std::memory_order_relaxed);
		tempBusy_.clear(std::memory_order_release);
		const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(60);
		while (tempAsk_.load(std::memory_order_acquire) == 1 && std::chrono::steady_clock::now() < until)
			std::this_thread::sleep_for(std::chrono::microseconds(200));
		lock();
	}
	if (tempAsk_.exchange(0, std::memory_order_relaxed) != 2)
		tempToSave();
	n = temp_.n;
	for (int i = 0; i < n; i++) {
		target[i] = temp_.item[i].target;
		own[i] = temp_.item[i].base;
	}
	tempBusy_.clear(std::memory_order_release);
	json_t* rootJ = Module::toJson();
	lock();
	tempSaving_.store(false, std::memory_order_relaxed);
	tempBusy_.clear(std::memory_order_release);
	json_t* list = n ? json_object_get(rootJ, "params") : nullptr;
	size_t at;
	json_t* p;
	json_array_foreach(list, at, p) {
		json_t* id = json_object_get(p, "id");
		const int k = id ? static_cast<int>(json_integer_value(id)) : static_cast<int>(at);
		for (int i = 0; i < n; i++)
			if (target[i] == k && tempKept(k) == TK_PARAM)
				json_object_set_new(p, "value", json_real(tempParam(k, own[i])));
	}
	return rootJ;
}

json_t* Instrument::toJson() {
	json_t* rootJ = toJsonUnbent();
	if (play_.anything()) {
		std::string text;
		play_.save(text);
		json_object_set_new(rootJ, "pushPlay", json_stringn(text.c_str(), text.size()));
	}
	// (2026-11-14, r2) The common sources of the routes (absent: their defaults).
	if (core::ModIn* m = modGesture()) {
		if (!m->src.isDefault()) {
			json_t* o = json_object();
			json_object_set_new(o, "lfo2", json_integer(m->src.lfo2.pack()));
			json_object_set_new(o, "lfo3", json_integer(m->src.lfo3.pack()));
			json_object_set_new(o, "times", json_integer(m->src.packTimes()));
			json_object_set_new(o, "link", json_integer(m->src.link));
			if (m->src.velFrom != 0)  // (corr flux F16) FORET's VEL track (absent: the first)
				json_object_set_new(o, "velFrom", json_integer(m->src.velFrom));
			if (!m->src.note1.isDefault()) {  // (parnote)
				json_object_set_new(o, "noteEnv", json_integer(m->src.note1.packEnv()));
				json_object_set_new(o, "noteLfo", json_integer(m->src.note1.packLfo()));
			}
			json_object_set_new(rootJ, "pushModSrc", o);
		}
		// (lot1512 sounddesign) the followers, the macros, the pitch envelope, the
		// sound stage: absent = their defaults (a patch of before writes nothing more).
		if (!m->src.soundDesignDefault()) {
			json_t* o = json_object();
			json_t* amp = json_array();
			for (const core::AmpFollow& f : m->src.amp) {
				json_t* a = json_object();
				char k[16];
				core::ampFromKey(f.from, k, sizeof(k));
				json_object_set_new(a, "from", json_string(k));
				json_object_set_new(a, "p", json_integer(f.pack()));
				json_array_append_new(amp, a);
			}
			json_object_set_new(o, "amp", amp);
			json_t* mac = json_array();
			for (int n = 0; n < core::kMachineMacros; n++) {
				json_t* a = json_object();
				json_object_set_new(a, "v", json_real(m->src.macro[n]));
				if (m->src.macroSrc[n] >= 0) {
					json_object_set_new(a, "src", json_string(core::kModSourceKeysEvery[m->src.macroSrc[n]]));
					json_object_set_new(a, "amt", json_real(m->src.macroAmt[n]));
				}
				json_array_append_new(mac, a);
			}
			json_object_set_new(o, "mac", mac);
			json_object_set_new(o, "penv", json_integer(m->src.penvDecay | (m->src.penvCurve << 8)));
			if (m->src.penvSemis != 0.f)
				json_object_set_new(o, "penvSt", json_real(m->src.penvSemis));
			// (lot1512, suite) the macros' memory: [scene, macro, value], [step, macro, value]
			json_t* ms = json_array();
			for (int sc = 0; sc < core::ModSources::kMacroScenes; sc++)
				for (int n = 0; n < core::kMachineMacros; n++)
					if (m->src.macroSceneSet[sc] >> n & 1u)
						json_array_append_new(ms, json_pack("[iif]", sc, n, static_cast<double>(m->src.macroScene[sc][n])));
			if (json_array_size(ms))
				json_object_set_new(o, "macScene", ms);
			else
				json_decref(ms);
			json_t* mst = json_array();
			for (int st = 0; st < core::ModSources::kMacroSteps; st++)
				for (int n = 0; n < core::kMachineMacros; n++)
					if (m->src.macroStepSet[st] >> n & 1u)
						json_array_append_new(mst, json_pack("[iif]", st, n, static_cast<double>(m->src.macroStepVal[st][n])));
			if (json_array_size(mst))
				json_object_set_new(o, "macStep", mst);
			else
				json_decref(mst);
			json_object_set_new(rootJ, "pushSd", o);
		}
		if (!m->stage.isDefault()) {
			json_t* o = json_object();
			char k[16];
			core::ampFromKey(m->stage.from, k, sizeof(k));
			json_object_set_new(o, "from", json_string(k));
			json_object_set_new(o, "p", json_integer(m->stage.pack()));
			json_object_set_new(rootJ, "pushSound", o);
		}
		if (!m->followDefault()) {  // (lot1512 sounddesign) FOLLOW
			json_t* o = json_object();
			if (m->followFrom >= 0 && m->followFrom < core::kRackMachines)
				json_object_set_new(o, "from", json_string(core::kRackMachineKeys[m->followFrom]));
			json_object_set_new(o, "oct", json_integer(m->followOct));
			json_object_set_new(o, "semi", json_integer(m->followSemi));
			if (m->followDelay)
				json_object_set_new(o, "delay", json_integer(m->followDelay));
			if (m->followCond)
				json_object_set_new(o, "cond", json_integer(m->followCond));
			json_object_set_new(rootJ, "pushFollow", o);
		}
	}
	jeurack::feelToJson(rootJ, feelSet);  // (2026-11-17, SONS3 jeu) HUMAN
	if (playDir_ != core::DIR_FORWARD)  // (reanalyse 4, manques) DIRECTION: absent = FORWARD
		json_object_set_new(rootJ, "pushDir", json_integer(playDir_));
	// (lot 0812F finitions) The genre chosen in Browse, by its name (absent = ALL).
	if (browse_.genre >= 0)
		json_object_set_new(rootJ, "pushGenre", json_string(core::genreName(browse_.genre)));
	if (liberty_ > 0.f)  // (lot 1212 styles) LIBERTE: absent = 0
		json_object_set_new(rootJ, "pushLiberty", json_real(liberty_));
	return rootJ;
}

/// (an2212 robot) What this class holds of the state of before, dropped when another one is put in place
/// (a set recalled on a machine that plays, a preset, Initialize): what waited for its bar, the notes the
/// loop holds, the tape of BOUNCE, the Undo of the bank. The engine is locked (Rack calls with it held).
void Instrument::dropBefore() {
	Host host(this);
	play_.releaseLoopPads(host);  // before the state goes: a note of the loop let go in the machine that plays it
	pageDice_.cancel();
	launcher_ = core::Launcher();
	loopLauncher_ = core::Launcher();
	freezeThaw(core::FZW_EDIT);
	userUndo_ = false;
	surfaceUndo_.armed = false;
	modUndo_.clear();  // (ATELIER and LISIERE count on: their stamp does not say another state came)
	modUndo_.primed = false;
	xlKept_ = XlKept();
	nUserStages_ = 0;
	tempExit();  // (fus2412) not from process(): TEMP's lock is not kept
}

void Instrument::onReset(const ResetEvent& e) {
	dropBefore();
	temp_ = core::Temp();
	Module::onReset(e);  // the params, then the machine's own onReset()
	play_.loadNone();
	jeurack::feelFromJson(nullptr, feelSet);
	playDir_ = core::DIR_FORWARD;
	browse_.genre = -1;
	liberty_ = 0.f;
	libertySynced_ = false;
	if (core::ModIn* m = modGesture()) {
		m->src.defaults();
		m->src.soundDesignDefaults();
		m->stage.settingsFrom(core::SoundStage());
		m->followClear();
	}
}

void Instrument::fromJson(json_t* rootJ) {
	dropBefore();
	temp_ = core::Temp();
	Module::fromJson(rootJ);
	jeurack::feelFromJson(rootJ, feelSet);  // (2026-11-17, SONS3 jeu) HUMAN
	{
		json_t* d = json_object_get(rootJ, "pushDir");  // (reanalyse 4, manques) DIRECTION
		playDir_ = d ? core::clampPlayDir(static_cast<int>(json_integer_value(d))) : core::DIR_FORWARD;
	}

	if (json_t* v = json_object_get(rootJ, "pushPlay"))
		play_.load(json_string_value(v));
	else
		play_.loadNone();  // (an2212 robot) absent = nothing recorded: the lanes and the loops of the set before stayed
	// (lot 0812F finitions) The genre of Browse: absent (or unknown) = ALL;
	// Browse checks at its opening that this machine has it.
	browse_.genre = core::genreOfName(json_string_value(json_object_get(rootJ, "pushGenre")));
	{  // (lot 1212 styles) LIBERTE: absent = 0 (the style to the bit)
		json_t* l = json_object_get(rootJ, "pushLiberty");
		float v = l ? static_cast<float>(json_number_value(l)) : 0.f;
		liberty_ = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		libertySynced_ = false;  // given to the machine at its next block (its own load may reset it)
	}
	// (2026-11-14, r2) The common sources of the routes: absent = the defaults.
	if (core::ModIn* m = modGesture()) {
		m->src.defaults();
		if (json_t* o = json_object_get(rootJ, "pushModSrc")) {
			if (json_t* v = json_object_get(o, "lfo2"))
				m->src.lfo2.unpack(static_cast<int>(json_integer_value(v)));
			if (json_t* v = json_object_get(o, "lfo3"))
				m->src.lfo3.unpack(static_cast<int>(json_integer_value(v)));
			if (json_t* v = json_object_get(o, "times"))
				m->src.unpackTimes(static_cast<int>(json_integer_value(v)));
			if (json_t* v = json_object_get(o, "link")) {
				int l = static_cast<int>(json_integer_value(v));
				m->src.link = l >= 0 && l < core::ModSources::links() ? l : 0;
			}
			if (json_t* v = json_object_get(o, "velFrom")) {  // (corr flux F16)
				int f = static_cast<int>(json_integer_value(v));
				m->src.velFrom = f >= 0 && f < 64 ? f : 0;
			}
			if (json_t* v = json_object_get(o, "noteEnv"))  // (parnote)
				m->src.note1.unpack(static_cast<int>(json_integer_value(v)), static_cast<int>(json_integer_value(json_object_get(o, "noteLfo"))));
		}
		// (lot1512 sounddesign) absent = the defaults (nothing moves, nothing computed)
		m->src.soundDesignDefaults();
		if (json_t* o = json_object_get(rootJ, "pushSd")) {
			json_t* amp = json_object_get(o, "amp");
			for (int k = 0; k < core::kAmpFollowers && amp && k < static_cast<int>(json_array_size(amp)); k++) {
				json_t* a = json_array_get(amp, k);
				core::AmpFollow& f = m->src.amp[k];
				f.from = core::ampFromOfKey(json_string_value(json_object_get(a, "from")));
				if (json_t* p = json_object_get(a, "p"))
					f.unpack(static_cast<int>(json_integer_value(p)));
			}
			json_t* mac = json_object_get(o, "mac");
			for (int n = 0; n < core::kMachineMacros && mac && n < static_cast<int>(json_array_size(mac)); n++) {
				json_t* a = json_array_get(mac, n);
				const float v = static_cast<float>(json_number_value(json_object_get(a, "v")));
				m->src.macro[n] = std::isfinite(v) ? (v < 0.f ? 0.f : (v > 1.f ? 1.f : v)) : 0.f;
				const int src = core::modSourceOfKey(json_string_value(json_object_get(a, "src")));
				const float amt = static_cast<float>(json_number_value(json_object_get(a, "amt")));
				if (core::ModSources::macroSourceOk(src) && std::isfinite(amt)) {
					m->src.macroSrc[n] = static_cast<int8_t>(src);
					m->src.macroAmt[n] = amt < -1.f ? -1.f : (amt > 1.f ? 1.f : amt);
				}
			}
			if (json_t* p = json_object_get(o, "penv")) {
				const int v = static_cast<int>(json_integer_value(p));
				m->src.penvDecay = (v & 0xFF) < core::ModSources::kPenvDecays ? (v & 0xFF) : core::ModSources::kPenvDecayDefault;
				m->src.penvCurve = ((v >> 8) & 0xFF) < core::kRouteCurves ? ((v >> 8) & 0xFF) : core::RC_LIN;
			}
			if (json_t* p = json_object_get(o, "penvSt")) {
				const float st = static_cast<float>(json_number_value(p));
				m->src.penvSemis = std::isfinite(st) ? (st < -48.f ? -48.f : (st > 48.f ? 48.f : st)) : 0.f;
			}
			for (int kind = 0; kind < 2; kind++) {  // (lot1512, suite) the macros' memory
				json_t* arr = json_object_get(o, kind == 0 ? "macScene" : "macStep");
				for (size_t i = 0; arr && i < json_array_size(arr); i++) {
					json_t* e = json_array_get(arr, i);
					const int at = static_cast<int>(json_integer_value(json_array_get(e, 0)));
					const int n = static_cast<int>(json_integer_value(json_array_get(e, 1)));
					float v = static_cast<float>(json_number_value(json_array_get(e, 2)));
					if (n < 0 || n >= core::kMachineMacros || !std::isfinite(v))
						continue;
					v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
					if (kind == 0 && at >= 0 && at < core::ModSources::kMacroScenes) {
						m->src.macroScene[at][n] = v;
						m->src.macroSceneSet[at] |= static_cast<uint8_t>(1u << n);
					}
					else if (kind == 1)
						m->src.macroStepLock(at, n, v);
				}
			}
		}
		m->stage.settingsFrom(core::SoundStage());
		if (json_t* o = json_object_get(rootJ, "pushSound")) {
			const int f = core::ampFromOfKey(json_string_value(json_object_get(o, "from")));
			m->stage.from = core::SoundStage::fromOk(f) ? f : core::AF_OFF;
			if (json_t* p = json_object_get(o, "p"))
				m->stage.unpack(static_cast<int>(json_integer_value(p)));
		}
		m->followClear();  // (lot1512 sounddesign) FOLLOW, absent = off
		if (json_t* o = json_object_get(rootJ, "pushFollow")) {
			const char* k = json_string_value(json_object_get(o, "from"));
			for (int c = 0; k && c < core::kRackMachines; c++)
				if (std::strcmp(k, core::kRackMachineKeys[c]) == 0)
					m->followFrom = c;
			const int oc = static_cast<int>(json_integer_value(json_object_get(o, "oct")));
			const int se = static_cast<int>(json_integer_value(json_object_get(o, "semi")));
			m->followOct = oc < -3 ? -3 : (oc > 3 ? 3 : oc);
			m->followSemi = se < -12 ? -12 : (se > 12 ? 12 : se);
			const int dl = static_cast<int>(json_integer_value(json_object_get(o, "delay")));
			const int cd = static_cast<int>(json_integer_value(json_object_get(o, "cond")));
			m->followDelay = dl >= 0 && dl < core::kFollowDelays ? dl : 0;
			m->followCond = cd >= 0 && cd < core::kFollowConds ? cd : 0;
		}
	}
}

#ifdef PUSHRACK_APP
void Instrument::exampleDo() {
	const Example x = example_;
	example_.on = false;
	tempOpen();
	freezeThaw(core::FZW_RACK);
	macroRx_.rebase();
	rackIdle_ = false;
	rackTarget_ = core::rackgen::T_BOTH;
	{
		core::UndoFold one;
		const bool go = x.into >= 0 && x.into < patternCount() && x.into != currentPattern();
		if (go && exampleHow() == EX_INTO) {
			rackGenInto(x.into, x.seed, x.style);
			if (!rackIdle_)
				running() ? launchPattern(x.into) : selectPattern(x.into);
		}
		else {
			if (go)
				exampleGo(x.into);
			const int asks = one.asks;
			exampleGen(x.seed, x.style);
			if (one.asks > asks)  // the machine looks for a new entry of its Undo: it is the one of exampleGo()
				rackIdle_ = false;
		}
	}
	rackTarget_ = core::rackgen::T_ALL;
	rackDid.store(rackIdle_ ? 0 : 1, std::memory_order_release);
}
#endif
void Instrument::act(const core::Launcher::Act& a, bool isLoops, bool run, Host& host) {
	using core::Launcher;
	// (2026-11-12, final) A scene recalled: the rack macros take over softly
	// from where its controls are (core/RackMacro.hpp, MacroReceiver::rebase).
	if (!isLoops && (a.what == Launcher::Select || a.what == Launcher::Launch))
		macroRx_.rebase();
	switch (a.what) {
		case Launcher::Select:
			if (isLoops)
				play_.launchLoop(a.pattern, run, false, host);
			else
				selectPattern(a.pattern);
			break;
		case Launcher::Launch:
			if (isLoops)
				play_.launchLoop(a.pattern, run, true, host);
			else
				launchPattern(a.pattern);
			break;
		case Launcher::Stop:
			if (isLoops)
				play_.stopLoop(host);
			else if (patternStops()) {
				freezeThaw(core::FZW_SCENE);  // (corrlis) stopped from Session: the tape stops too
				stopPattern();
			}
			break;
		default:
			break;
	}
}

void Instrument::takeAsk(core::PatternLink& link, core::Launcher& launcher, bool isLoops, bool run, Host& host) {
	core::PatternLink::Ask ask = link.takeAsk();
	if (!ask)
		return;
	int count = isLoops ? (recordMode() == core::RecordMode::Loop ? core::PlayWrite::kLoops : 0) : patternCount();
	act(launcher.onAsk(ask, count, run), isLoops, run, host);
}

// (2026-11-05) wave 3: a rack macro learns (core/RackMacro.hpp). An encoder
// of the focused machine turned: what it turns (as the lanes see it, or the
// Rack param of a page of controls) joins the macro, its range by the turn;
// the control does not move. An encoder that turns nothing a macro can take
// is swallowed too (Core says so).
bool Instrument::macroLearnEvent(const push::PushEvent& e) {
	core::MacroBus& bus = core::MacroBus::get();
	if (e.type != push::PushEvent::Type::Encoder || bus.learning.load(std::memory_order_relaxed) < 0)
		return false;
	int enc = static_cast<int>(e.encoder);
	if (enc < 0 || enc >= push::kEncoders || e.delta == 0)
		return false;
	core::MacroLearnTurn t;
	t.module = id;
	bool paged = devicePage_ > 0 && !modPages_.open();  // a page of the DeviceMap: its Rack param
	t.target = hereTarget(enc);  // (corrmod) a page of MOD, a setting of the table too
	if (t.target < 0 && !paged)
		t.target = learnOnly(enc);  // (lot 7) a choice of the page: a knob may turn it, no lane
	t.kind = paged ? core::MK_PARAM : core::MK_AUTO;
	t.delta = e.delta;
	t.fine = shift_ ? 1 : 0;
	std::snprintf(t.who, sizeof(t.who), "%s", pushName());
	if (t.target >= 0) {
		t.now = paged ? paramNorm(t.target) : targetRead(t.target);
		t.max = macroMaxOf(t.kind, t.target);  // (2026-11-14, r2 B3)
		targetName(t.target, t.name, sizeof(t.name));
	}
	bus.post(t);
	return true;
}

// (reanalyse 4, manques) DIRECTION (core/PlayDir.hpp): Double held + lower button 1-4.
void Instrument::playDirAsk(int d) {
	d = core::clampPlayDir(d);
	if (!playDirHas()) {
		if (const char* where = playDirElsewhere())
			guide_.say("DIRECTION: %s", where);
		else
			guide_.say("DIRECTION: %s has none", pushName());
		return;
	}
	if (d != playDir_)
		play_.keepParam(Host(this), kDirTarget, "DIRECTION %s", core::kPlayDirNames[playDir_]);  // (corrjeu) one Undo
	playDir_ = d;
	guide_.say("DIRECTION: %s", core::kPlayDirNames[d]);
}

// (corrjeu) LAST (core/StepExtras.hpp): the step `ahead` ticks from now is on the last pass
// (of `lap` ticks) before another scene. All in ticks of the machine (its RATE).
bool Instrument::lastLap(int64_t lap, int64_t ahead) const {
	if (lastTick_ < 0)
		return false;
	const int r = rateParam() >= 0 ? core::clampRate(ratePlaying()) : static_cast<int>(core::RATE_NORMAL);
	auto own = [r](int64_t t) { return (t * core::kRateNum[r] + core::kRateDen[r] - 1) / core::kRateDen[r]; };
	int64_t best = -1;
	auto add = [&best](int64_t left) {
		if (left > 0 && (best < 0 || left < best))
			best = left;
	};
	const int64_t bar = core::meter::nextBar(lastTick_) - lastTick_;
	const int now = currentPattern(), next = queuedPattern();
	if (launcher_.held >= 0 && launcher_.held != now)
		add(own(bar));
	if (next >= 0 && next != now)
		add(queuedLeft() > 0 ? queuedLeft() : own(bar));
	add(own(transport().sceneEnd.load(std::memory_order_relaxed) - lastTick_));
	if (const int bars = chainBarsLeft())
		add(own(bar + core::meter::bars(bars - 1)));
	add(chainTicksLeft());
	return best > ahead && best - ahead <= (lap > 0 ? lap : own(core::meter::ticksPerBar()));
}

// (corrjeu) TEMP (core/Temp.hpp): User held + an encoder bends what it turns, User let go
// brings it back in 50 ms. The turn is this class's: no entry of Undo, no lane, no lock.
void Instrument::tempOpen() {
	if (temp_.active() && tempEnter())
		temp_.open([this](int k) { return tempRead(k); }, [this](int k, float v) { tempWrite(k, v); });
}
/// (corrmod) `target`'s own value, whatever the ids TEMP bends it by (EPINE, GRAINE, ATELIER, LISIERE).
float Instrument::tempOwn(int target) {
	if (!temp_.active() || !tempEnter() || temp_.opened)  // (fus2412) the patch being saved: nothing is bent
		return targetRead(target);
	for (int i = 0; i < temp_.n; i++)
		if (temp_.item[i].target == target)
			return temp_.item[i].base;
	tempOpen();
	const float v = targetRead(target);
	if (!tempSaving_.load(std::memory_order_relaxed))
		temp_.service(0.f, [this](int k) { return tempRead(k); }, [this](int k, float x) { tempWrite(k, x); });
	return v;
}
bool Instrument::tempEvent(const push::PushEvent& e) {
	using T = push::PushEvent::Type;
	if (e.type == T::Button && e.button == push::Button::User) {
		tempKey_ = e.down && !browse_.open && !namePage_.open && !ownBrowseOpen();  // let go: process() releases
	}
	if (e.type == T::Button || e.type == T::LowerButton)
		guide_.hush("TEMP");  // User let go, another view: its message is over
	if (tempKey_ && !modHeld_ && static_cast<int>(e.encoder) < push::kEncoders) {
		if (e.type == T::EncoderTouch && e.down)
			return true;  // no double tap, no lane under the finger
		if (e.type == T::Encoder && e.delta != 0) {
			const int enc = static_cast<int>(e.encoder);
			userArmed_ = false;  // User let go saves nothing
			const bool page = modPages_.open() || sharedFxPage_.open();
			const int target = page ? -1 : tempTarget(enc);
			if (target < 0) {
				flash("TEMP: not this encoder");
				return true;
			}
			freezeThaw(core::FZW_KNOB);
			if (!tempEnter() || !temp_.turn(target, tempSteps(target), e.delta, shift_, [this](int k) { return tempRead(k); }))
				return true;
			char name[32];
			tempName(target, name, sizeof(name));
			flash("TEMP %.14s  let go = back", name);
			return true;
		}
	}
	if (temp_.active() && (e.type != T::EncoderTouch || e.down))
		tempOpen();  // the machine reads and keeps its own values
	return false;
}

// (reanalyse 4, manques) PAGE MUTATE / DICE (core/PageDice.hpp).
void Instrument::pageDiceAsk(bool dice, bool running) {
	const char* what = dice ? "PAGE DICE" : "PAGE MUTATE";
	if (!pageDiceAllowed()) {
		guide_.say("%s: not on %s", what, pushName());
		return;
	}
	Host host(this);
	core::PageDiceItem items[push::kEncoders];
	int levels = 0;
	for (int e = 0; e < push::kEncoders; e++) {
		core::PageDiceItem& it = items[e];
		it.target = hereTarget(e);
		if (it.target < 0)
			continue;
		char name[32];
		targetName(it.target, name, sizeof(name));
		it.level = core::pageDiceIsLevel(name);
		levels += it.level ? 1 : 0;
		it.now = targetRead(it.target);
		it.steps = targetSteps(it.target);
	}
	pageDice_.rng.seed(static_cast<uint32_t>(id * 2654435761u) ^ pageDice_.rng.next() ^ static_cast<uint32_t>(lastTick_));
	int n = pageDice_.ask(dice ? core::PD_DICE : core::PD_MUTATE, items, push::kEncoders);
	if (n == 0)
		guide_.say(levels ? "%s: only levels here" : "%s: no knob here", what);
	else if (running)
		guide_.say("%s: %d, on the bar", what, n);
	else
		pageDiceLand();
}

void Instrument::pageDiceLand() {
	if (!pageDice_.take())
		return;
	Host host(this);
	const char* what = pageDice_.kind == core::PD_DICE ? "PAGE DICE" : "PAGE MUTATE";
	tempOpen();  // (corrjeu)
	play_.keepPage(host, pageDice_.target, pageDice_.count, what);
	for (int i = 0; i < pageDice_.count; i++)
		targetWrite(pageDice_.target[i], pageDice_.value[i]);
	guide_.say("%s: %d knob%s", what, pageDice_.count, pageDice_.count == 1 ? "" : "s");
}

int Instrument::bypassKey(const push::PushEvent& e, bool& down) {
	using T = push::PushEvent::Type;
	down = e.down;
	switch (e.type) {
		case T::PadDown: down = true; return (e.row & 7) * 8 + (e.col & 7);
		case T::PadUp: down = false; return (e.row & 7) * 8 + (e.col & 7);
		case T::Button: return 64 + (static_cast<int>(e.button) & 127);
		case T::LowerButton: return 192 + (e.index & 7);
		case T::SceneButton: return 200 + (e.index & 7);
		default: return -1;
	}
}
void Instrument::processBypass(const ProcessArgs& args) {
	push::PushEvent e;
	while (events.pop(e)) {
		bool down = false;
		const int k = bypassKey(e, down);
		if (k < 0)
			continue;
		if (down)
			bypassDown_[k] = true;
		else if (bypassDown_[k])
			bypassDown_[k] = false;
		else if (bypassUpCount_ < kBypassKeys)
			bypassUps_[bypassUpCount_++] = e;
	}
	Module::processBypass(args);
}
bool Instrument::nextEvent(push::PushEvent& e) {
	if (bypassUpAt_ < bypassUpCount_) {
		e = bypassUps_[bypassUpAt_++];
		if (bypassUpAt_ >= bypassUpCount_) {
			bypassUpAt_ = bypassUpCount_ = 0;
			for (bool& d : bypassDown_)
				d = false;
		}
		return true;
	}
	return events.pop(e);
}

#ifdef PUSHRACK_APP
// (app, all scenes) core/AllScenes.hpp: the switch by the Push, the knob the mouse holds.
namespace {
/// Shift held, Select tapped alone (nothing in between): ALL SCENES on, off.
const char* allTap(Instrument& in, const push::PushEvent& e, bool shift, double now) {
	using T = push::PushEvent::Type;
	core::AllScenes& a = core::AllScenes::get();
	if (e.type != T::Button || e.button != push::Button::Select) {
		if (e.down || e.type == T::Encoder || e.type == T::PadDown || (e.type == T::Button && e.button == push::Button::Shift))
			a.tapArmed = false;
		return nullptr;
	}
	if (e.down) {
		a.tapArmed = shift, a.tapAt = now;
		return nullptr;
	}
	if (!a.tapArmed || now - a.tapAt > 0.7)
		return nullptr;
	a.tapArmed = false;
	const bool on = !core::AllScenes::lit();
	a.on.store(on, std::memory_order_relaxed);
	return !on ? "ALL SCENES: off" : dynamic_cast<core::AllScenesMachine*>(&in) ? "ALL SCENES: on" : "ALL SCENES: not on this machine";
}
/// A Rack param held by the mouse: what it moved since the last look, into the scenes. True: `say` for the display.
bool allMouse(Instrument& in, double now, char* say, size_t size) {
	core::AllScenes::Mouse& m = core::AllScenes::get().mouse;
	if (m.module.load(std::memory_order_acquire) != in.id || ++m.wait < 256)
		return false;
	m.wait = 0;
	const int p = m.param.load(std::memory_order_relaxed);
	if (!core::AllScenes::lit() || p < 0 || p >= static_cast<int>(in.params.size()))
		return false;
	const uint32_t press = m.press.load(std::memory_order_relaxed);
	if (press != m.seen)
		m.seen = press, m.last = m.from.load(std::memory_order_relaxed);
	const float v = in.params[p].getValue();
	if (v == m.last)
		return false;
	core::AllScenesMachine* all = dynamic_cast<core::AllScenesMachine*>(&in);
	if (!all) {
		m.last = v;
		std::snprintf(say, size, "ALL SCENES: not on this machine");
		return true;
	}
	const int gesture = 9000 + static_cast<int>(press & 1023u);
	in.params[p].setValue(m.last);  // its Undo: the sound of before
	char label[48] = {};
	if (!std::strcmp(in.pushName(), "FORET")) in.autoName(p, label, sizeof(label));
	all->allKeep(gesture, *label ? label : in.paramQuantities[p] ? in.paramQuantities[p]->name.c_str() : "");
	in.params[p].setValue(v);
	const core::AllDone d = all->allKnob(p, m.last);
	if (!d.moved)
		all->allKeepIdle();
	m.last = v;
	return core::allText(say, size, d, &in, gesture, now, true);
}
}  // namespace
#define ALL_TAP(e) [&] { if (const char* say = allTap(*this, e, shift_, eventClock_)) flash("%s", say); }()
#else
#define ALL_TAP(e) void()
#endif

void Instrument::process(const ProcessArgs& args) {
	// (lot 0812C live) cpuShare: one call in 16 timed, whatever path returns.
	// (corr flux F22) core/CpuShare.hpp: drawn, not every 16th.
	struct CpuMeter {
		Instrument* inst;
		float sampleRate;
		bool on;
		std::chrono::steady_clock::time_point t0;
		~CpuMeter() {
			if (!on)
				return;
			// (corr flux F22) the clock's own read off, a call held up by the system capped
			const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
			const float was = inst->cpuShare.load(std::memory_order_relaxed);
			inst->cpuShare.store(inst->cpuMeter_.add(was, s, sampleRate), std::memory_order_relaxed);
		}
	};
	if (trackMuteAsk.load(std::memory_order_relaxed) != 0) {  // (lot 0812C live) the XL's TRACKS
		const uint32_t ask = trackMuteAsk.exchange(0, std::memory_order_acq_rel);
		freezeThaw(core::FZW_BUTTON);  // (corrlis) the tape held the track muted
		for (int k = 0; k < 31; k++)
			if ((ask >> k) & 1u)
				trackMuteTake(k, (ask & 0x80000000u) != 0);
	}
	const bool cpuOn = cpuMeter_.due();  // (corr flux F22) not in step with the machines' own periods
	if (cpuOn)
		rackBare.store(rackGenBare(), std::memory_order_relaxed);  // (corrjeu)
	CpuMeter cpuMeter{this, args.sampleRate, cpuOn, cpuOn ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point()};
	Host host(this);
	Sounds sounds(this);
	const core::Transport& t = transport();
	struct TempBusy {  // (corrjeu) the patch may be saved meanwhile (toJsonUnbent)
		Instrument* i;
		~TempBusy() { i->tempExit(); }
	} tempBusy{this};
	if (temp_.active() && tempEnter()) {
		if (!tempKey_)
			temp_.release();
		if (tempAsk_.load(std::memory_order_relaxed) == 1) {
			tempToSave();
			tempAsk_.store(2, std::memory_order_release);
		}
	}
	rackFrameNow_ = args.frame;  // (dekel vue) CORE FX: Core's link compares its frame
	// (corrjeu) TEMP: while settings are bent, what keeps a state finds them on their own value.
	struct TempScope {
		core::TempHook hook;
		~TempScope() { core::tempHook() = nullptr; }
	} tempScope;
	tempScope.hook.ctx = this;
	tempScope.hook.leave = [](void* self) {
		Instrument* i = static_cast<Instrument*>(self);
		if (!i->temp_.opened && i->tempEnter()) {
			i->tempOpen();
			i->temp_.pause = 0.002f;  // the machine writes what it changes to its params first
			for (int k = 0; k < i->temp_.n; k++) {
				const int t = i->temp_.item[k].target;
				if (float* live = t >= 0 && t < i->getNumParams() ? i->tempCell(t) : nullptr)
					*live = i->params[t].getValue();
			}
		}
	};
	core::tempHook() = temp_.active() ? &tempScope.hook : nullptr;
	struct LapScope {  // (corrjeu) LAST: its steps ask this machine what comes
		core::LapHook hook;
		~LapScope() { core::lapHook() = nullptr; }
	} lapScope;
	lapScope.hook.ctx = this;
	lapScope.hook.last = [](void* self, int64_t lap, int64_t ahead) { return static_cast<Instrument*>(self)->lastLap(lap, ahead); };
	core::lapHook() = &lapScope.hook;
	// (freeze, 22/11) FREEZE asked from the menu; what moved since the last sample.
	if (freezeOk_) {
		freezeSr_ = args.sampleRate;
		if (freeze_.menuAsk.load(std::memory_order_relaxed) != 0 && freeze_.menuAsk.exchange(0, std::memory_order_acq_rel) != 0)
			freezeToggle();
		if (bounce_.left > 0.f && bounce_.advance(args.sampleTime) == core::BounceHold::FIRE)
			freezeToggle();  // (lot 0812I, gestes2) Select + Record held one second
		if (freeze_.active())
			freezeLook();
		else if (freezeTempoBack_) {  // (lot 0812C live) frozen again once the tempo stands still
			const float bpm = t.bpm.load(std::memory_order_relaxed);
			if (bpm != freezeTempoSeen_ || !t.running.load(std::memory_order_relaxed)) {
				freezeTempoSeen_ = bpm;
				freezeTempoStill_ = 0.f;
			}
			else if ((freezeTempoStill_ += args.sampleTime) >= kFreezeBackBars * 4.f * 60.f / std::max(bpm, 20.f)) {
				freezeTempoBack_ = false;
				freezeToggle();
			}
		}
		if (freezeAutoAt_ > 0.f && transport().running.load(std::memory_order_relaxed)) {
			freezeAutoRun_ += args.sampleTime;
			if (freezeAutoRun_ >= freezeAutoAt_) {
				freezeAutoAt_ = 0.f;  // once
				freezeToggle();
			}
		}
	}
	// Focus edge.
	bool f = focused.load(std::memory_order_relaxed);
	if (f != wasFocused_) {
		wasFocused_ = f;
		if (!f) {
			shift_ = false;
			dupHeld_ = clipTaken_ = false;  // Duplicate + Clip (core/StepClip.hpp)
			tempKey_ = false;  // (corrjeu) TEMP: it comes back
			userArmed_ = false;  // User still held: let go elsewhere, it saves nothing
			guide_.hush("TEMP");
			libNewShift_ = libNewTurned_ = initDelete_ = initTaken_ = false;  // (ergo) let go elsewhere: nothing stays held
			rateGesture_.release();
			guide_.release();
			browse_.drop();
			namePage_.close();  // the NAME page: the old name kept
			play_.onFocusLost(host);
			tabJump_.drop();  // (2026-11-14, r2, bugs.md M-b) a tab held: its release goes elsewhere
			sharedFxPage_.close();  // (dekel vue) CORE FX goes with the Push
			bounce_.drop();  // (freeze; lot 0812I, gestes2) Select + Record held
			selectMap_.drop();
			buttonMap_.drop();
			}
			else
				buttonMap_.arrive();  // (lot 0812C, gestes, E1) the map of its buttons, line 4
			onFocusChanged(f);
	}

	// The page of controls Push Core asked for (the Device button).
	uint32_t pageAsk = devicePageAsk.load(std::memory_order_acquire);
	if (pageAsk != devicePageSeen_) {
		devicePageSeen_ = pageAsk;
		if (namePage_.open) {
			namePage_.close();  // another page asked: the old name kept
			flash("%s KEPT", namePage_.from);
		}
		if (browse_.open) {  // (corrjeu) a page asked: the list goes, nothing loaded
			Sounds listed(this);
			browse_.close(false, listed);
		}
		const core::DeviceMap* map = deviceMap();
		int page = static_cast<int>(pageAsk & 0xFF), total = map ? map->total() : 1;
		if (ownDevicePages() > 0 && sharedFxAsk(page)) {
			// (dekel vue) CORE FX took it (core/SharedFxPage.hpp)
		}
		else if (ownDevicePages() > 0 && modPagesAsk(page)) {
			// (2026-11-14, r2) the common pages of the sources took it (core/ModPages.hpp)
		}
		else if (ownDevicePages() > 0) {
			// The machine draws its pages (and its tabs) itself: it says where it is.
			devicePage_ = 0;
			ownDevicePage(page);
		}
		else {
			devicePage_ = page < total ? page : 0;
			if (const core::DevicePage* pg = map ? map->at(devicePage_) : nullptr)
				flash("DEVICE: page %d/%d %s", devicePage_ + 1, total, pg->name);
			else if (total > 1)
				flash("DEVICE: page 1/%d", total);
		}
	}

	// Push events routed by Core. Automation, Record, Fixed Length, Quantize,
	// Double and the pedals are the same on every instrument: PlayWrite takes
	// what is its own first.
	if (!libertySynced_) {  // (lot 1212 styles) LIBERTE to the machine (a patch loaded, its first block)
		libertySynced_ = true;
		libertySet(liberty_);
	}
	if (libertyAsk.load(std::memory_order_relaxed) >= 0.f) {  // (corr surface, B10) the rack's LIBERTE from Session
		const float v = libertyAsk.exchange(-1.f, std::memory_order_acq_rel);
		if (v >= 0.f && libertyHas()) {
			liberty_ = v;
			libertySet(liberty_);
		}
	}
	if (dirAsk.load(std::memory_order_relaxed) >= 0)  // (app)
		playDirAsk(dirAsk.exchange(-1, std::memory_order_acq_rel));
	bool savingBefore = userFolder() && userBank_.saving();  // a save asked by a Push event: NAME page after
	push::PushEvent e;
	push::PushEvent replay[2];  // a tap of Double, played when it is let go (RATE)
	int replayCount = 0, replayAt = 0;
	// (corrjeu) turnDone: the turn just handled, kept by the machine's Undo or by PlayWrite's.
	while (play_.turnDone(host), armEnd(), replayAt < replayCount || nextEvent(e)) {
		dozePoke_ = true;  // (corr flux F21) an event wakes a replica asleep
		if (e.type == push::PushEvent::Type::Strip)  // (corr flux F17) STRIP, a source of the routes (the machine still gets it)
			if (core::ModIn* sm = modGesture())
				sm->src.strip = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
		if (replayAt < replayCount)
			e = replay[replayAt++];
		else if ((selectMapEvent(e), ALL_TAP(e), freezeEvent(e)))
			continue;  // (freeze, 22/11; lot 0812I, gestes2) Select + Record held 1 s: BOUNCE / back live
		else if ((rateParam() >= 0 || rateAbsent()) && !browse_.open) {
			// (reanalyse 4, manques) Double held + lower button 1-4: DIRECTION.
			if (e.type == push::PushEvent::Type::LowerButton && e.index < 8 && (rateGesture_.hold || ((dirLower_ >> e.index) & 1u))) {
				uint8_t bit = static_cast<uint8_t>(1u << e.index);
				if (e.down && rateGesture_.hold) {
					dirLower_ = static_cast<uint8_t>(dirLower_ | bit);
					rateGesture_.used = true;  // Double let go: no tap of Double
					if (static_cast<int>(e.index) < core::kPlayDirs)
						playDirAsk(static_cast<int>(e.index));
				}
				else if (!e.down)
					dirLower_ = static_cast<uint8_t>(dirLower_ & ~bit);
				continue;
			}
			int chosen = -1;
			if (rateGesture_.onEvent(e, shift_, chosen, replay, replayCount)) {
				replayAt = 0;
				if (chosen >= 0 && rateParam() < 0)
					flash("RATE: %s has none", pushName());
				else if (chosen >= 0) {
					params[rateParam()].setValue(static_cast<float>(chosen));
					bool waits = t.running.load(std::memory_order_relaxed) && chosen != ratePlaying();
					flash("RATE: %s%s", core::kRateNames[chosen], waits ? " on the bar" : "");
				}
				continue;
			}
		}
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Shift)
			shift_ = e.down;
		// (corrmod) a turn a LEARN takes is a turn: the next touch is no double tap (it reset the setting learnt)
		if (e.type == push::PushEvent::Type::Encoder && e.delta != 0 && static_cast<int>(e.encoder) < push::kEncoders)
			play_.tapTurned[static_cast<int>(e.encoder)] = true;
		if (tempEvent(e))
			continue;
		// (lot 0812C, gestes, E1) a press that takes line 4 (the row, Shift, Select) ends the map
		if (e.down && (e.type == push::PushEvent::Type::LowerButton ||
		               (e.type == push::PushEvent::Type::Button && (e.button == push::Button::Shift || e.button == push::Button::Select))))
			buttonMap_.drop();
		// (reanalyse 4, manques) PAGE MUTATE, + Shift = PAGE DICE (core/PageDice.hpp),
		// before the feel and the machine see New. (lot 0812I, gestes2) Duplicate +
		// New now (Select is the help only: Select + New says where it went).
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::New) {
			int png = e.down && !browse_.open && !namePage_.open ? core::pageNewGesture(dupHeld_, selectHeld()) : core::PNG_NONE;
			if (png != core::PNG_NONE) {
				pageDiceNewDown_ = true;
				if (png == core::PNG_PAGE) {
					stepsAbort();  // no TIE of a step record when Duplicate is let go
					pageDiceAsk(shift_, t.running.load(std::memory_order_relaxed));
				}
				else
					flash("PAGE MUTATE: Duplicate + New");
				continue;
			}
			if (!e.down && pageDiceNewDown_) {
				pageDiceNewDown_ = false;
				continue;
			}
		}
		// (fusion 6) Undo while a PAGE MUTATE / DICE waits for the bar: that one
		// goes, nothing else (as live's Undo of a waiting GEN / MUTATE).
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Undo && e.down) {
			const char* what = pageDice_.kind == core::PD_DICE ? "PAGE DICE" : "PAGE MUTATE";
			if (pageDice_.undoCancels(shift_)) {
				flash("%s cancelled", what);
				continue;
			}
		}
		// (lot 1212 styles) LIBERTE: Shift + New held + encoder 8 (core/Liberty.hpp),
		// on the machines that have it; New itself stays the machine's (let go = GEN).
		// (ergo) Shift may be let go first ("only the last one held"): New held alone, once
		// LIBERTE was turned, fires nothing when let go. Shift still held = GEN, as before.
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::New) {
			if (!e.down && libNewTurned_ && !shift_) {
				newSpent();
				feelSet.newSpent();
			}
			libNewTurned_ = false;
			libNewShift_ = e.down && shift_ && !browse_.open && !namePage_.open && libertyHas();
		}
		// (ergo) INIT: Delete held + Browse, the lists closed (soundInit()). The release goes with it.
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Delete)
			initDelete_ = e.down;
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Browse) {
			if (e.down && initDelete_ && !shift_ && !dupHeld_ && !selectHeld() && !browse_.open && !namePage_.open && !ownBrowseOpen() && soundInitHas()) {
				initTaken_ = true;
				soundInit();
				continue;
			}
			if (!e.down && initTaken_) {
				initTaken_ = false;
				continue;
			}
		}
		// (lot1512 surface) LIBERTE at its place: Select + encoder 1 (Style; (familles) Shift = the next family of styles) on the GEN page.
		if (e.type == push::PushEvent::Type::Encoder && !browse_.open && !namePage_.open
		    && core::libertyPlaceTurn(libertyHas(), genPageShown(), selectHeld(), static_cast<int>(e.encoder), e.delta)) {
			libertyTurn(e.delta);
			libertyFlash();  // (lot2012 retourA) FREE: the dose it plays
			continue;
		}
		if (libNewShift_ && e.type == push::PushEvent::Type::Encoder && e.encoder == push::Encoder::E8 && e.delta != 0) {
			libNewTurned_ = true;
			libertyTurn(e.delta);
			libertyFlash();  // (lot2012 retourA) FREE: the dose it plays
			continue;
		}
		play_.undoFollow(host);
		feelSet.follow(play_.place.pos);  // (corrjeu) where the Undo of the machine stands
		feelSet.onEvent(e, shift_);  // (2026-11-17, SONS3 jeu) New / Shift + New / Delete + New: the feel too
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Duplicate)
			dupHeld_ = e.down;
#ifdef PUSHRACK_APP
		if (e.type == push::PushEvent::Type::Encoder && e.delta != 0)  // (courbes)
			appTouched(static_cast<int>(e.encoder));
#endif
		// (corrmod) A LEARN open on a page of the rack: it learns, or says it does not;
		// the lanes record the settings of MOD's pages; a source armed; the finger.
		if ((modPages_.open() || sharedFxPage_.open()) && learnOnPage(e))
			continue;
		if (modPages_.open() && (e.type == push::PushEvent::Type::Encoder || e.type == push::PushEvent::Type::EncoderTouch)
		    && play_.onEvent(e, shift_, t.running.load(std::memory_order_relaxed), t.tick.load(std::memory_order_relaxed), host))
			continue;
		armEvent(e);
		if (xlUndoEvent(e, play_.undoTakes(host, shift_)) || busUndoEvent(e))
			continue;
		if (modUndoEvent(e, play_.undoTakes(host, shift_)))
			continue;
		// (2026-11-14, r2) The common pages of the sources, while one is up.
		if (modPagesEvent(e))
			continue;
		// (dekel vue) CORE FX, while it is up.
		if (sharedFxEvent(e))
			continue;
		// (2026-11-14, r2) The name over an encoder turned (autoName's fallback).
		if (e.type == push::PushEvent::Type::Encoder && e.delta != 0)
			noteAutoName(static_cast<int>(e.encoder));
		// (v3 SEVE) SEVE learns: the turns become routes of its source (a
		// machine with routes), or SEVE's own targets (a replica's Device page).
		seveLearnEvent(e);
		if (seveParamLearn(e))
			continue;
		// (2026-11-05) wave 3: a rack macro learns: the encoders' turns are its.
		if (macroLearnEvent(e))
			continue;
		// (2026-11-05) MOD by gesture: Add Track held (core/ModIn.hpp).
		{
			bool taken = false;
			modGestureEvent(e, taken);
			if (taken)
				continue;
			// (corrmod, M8) a link asked on what takes none: said, nothing moves
			refusal_.target = -1;
			if (e.type == push::PushEvent::Type::Encoder && e.delta != 0 && (modHeld_ || armedNow_ || seveGesture_) && !browse_.open && !namePage_.open
			    && modGesture() && modGesture()->gesture() && modRefuses(static_cast<int>(e.encoder)))
				continue;
		}
		// (2026-11-12, final) The button of the tab shown pressed again = its next
		// sub-page (round), as Device; it did nothing before. The machine still gets
		// the press (its tab, as ever); the sub-page moves after the events.
		// (2026-11-13, r1) A tab's button held + scene button n = its sub-page n
		// (core/Tabs.hpp TabJump), while a page of the tabs is up.
		if (ownDevicePages() > 0 && deviceTabs()) {
			if (ownDevicePageShown() <= 0 && tabJump_.held >= 0)
				tabJump_.held = -1;  // (2026-11-14, r2, M-b) the pages closed while a tab was held
			if (e.type == push::PushEvent::Type::LowerButton)
				tabJump_.lower(e.down && (ownDevicePageShown() <= 0 || shift_) ? -1 : static_cast<int>(e.index), e.down);
			if (e.type == push::PushEvent::Type::SceneButton) {
				int to = tabJump_.scene(*deviceTabs(), static_cast<int>(e.index), e.down);
				// (2026-11-14, r2) MOD held + scene button n past its sub-pages: the common pages.
				int past = to == 0 && e.down && tabJump_.held == core::TAB_MOD ? static_cast<int>(e.index) - deviceTabs()->pages[core::TAB_MOD] : -1;
				// (dekel vue) FX held + the scene button past its sub-pages: CORE FX
				// (after the last one, REVERB/ECHO/DUCK on every machine but a twin's).
				if (past < 0 && to == 0 && e.down && tabJump_.held == core::TAB_FX && sendDuckPage() > 0 &&
				    static_cast<int>(e.index) == deviceTabs()->pages[core::TAB_FX]) {
					ownDevicePage(sendDuckPage());
					if (sendDuckShown()) {
						modPages_.close();
						sharedFxPage_.show();
						flash("FX:%s  A-D, all machines", core::kCoreBusesPageName);
					}
					continue;
				}
				if (past >= 0 && past < core::modPagesOf(modGesture()) && modGesture() && !modPagesHidden()) {
					ownDevicePage(deviceTabs()->page(core::TAB_MOD, deviceTabs()->pages[core::TAB_MOD] - 1));
					modPages_.show(past);
					flash("MOD:%s", core::kModPageNames[past]);
					continue;
				}
				if (to > 0)
					tabJumpTo_ = to;
				else if (to == 0 && e.down)
					flash("%s: %d sub-page%s", core::kTabNames[tabJump_.held < 0 ? 0 : tabJump_.held],
					      deviceTabs()->pages[tabJump_.held < 0 ? 0 : tabJump_.held], deviceTabs()->pages[tabJump_.held < 0 ? 0 : tabJump_.held] == 1 ? "" : "s");
				if (to >= 0)
					continue;
			}
		}
		if (e.type == push::PushEvent::Type::LowerButton && e.down && !shift_ && ownDevicePages() > 0) {
			const core::TabSet* tabs = deviceTabs();
			int shown = ownDevicePageShown();
			if (tabs && shown > 0) {
				int t = tabs->tabOf(shown);
				if (t >= 0 && t == static_cast<int>(e.index) && tabs->pages[t] > 1) {
					tabAgain_ = true;
					tabAgainFrom_ = shown;
				}
			}
		}
		// (2026-11-04) Duplicate + Clip: the steps of one machine into another
		// (core/StepClip.hpp). The press and its release are this class's; Clip
		// alone, and Duplicate itself, are the machine's as before.
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Clip && stepsHas()) {
			if (e.down && dupHeld_) {
				int64_t from = -1;
				int len = 0;
				char nm[4];
				int look = core::stepBoard().look(from, len, nm, sizeof(nm));
				int act = core::clipGestureOf(look, from, id, shift_);
				if (act >= 0)
					stepClipDo(act);
				else {
					stepsAbort();  // (2026-11-04) busy: nothing done, and no TIE when Duplicate is let go
					flash("STEPS: clipboard busy, again");
				}
				clipTaken_ = true;
				continue;
			}
			if (!e.down && clipTaken_) {
				clipTaken_ = false;
				continue;
			}
		}
		// The NAME page (core/NamePage.hpp), while it is up: the eight encoders,
		// User (= that name) and Delete (= keep the old one); any other button
		// closes it, the old name kept, and does what it does.
		if (namePage_.open) {
			core::NamePage::Act act = core::NamePage::kNone;
			bool taken = namePage_.onEvent(e, act);
			if (act == core::NamePage::kConfirm)
				nameConfirm();
			else if (act == core::NamePage::kCancel)
				flash("%s KEPT", namePage_.from);
			if (taken)
				continue;
		}
		// The Browse list (core/Browse.hpp), while it is up: its button, the
		// first encoder, the row above the pads and the scene buttons.
		if (!browse_.open && ownBrowseEvent(e, shift_))
			continue;
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::User && !e.down
		    && userDrop.exchange(false, std::memory_order_relaxed))
			userArmed_ = false;  // a page of Core came while it was held
		if (browse_.open && e.type == push::PushEvent::Type::Button && e.down
		    && (e.button == push::Button::Note || e.button == push::Button::Clip || e.button == push::Button::Track))
			browse_.close(false, sounds);  // (corrjeu) another view: the list goes, nothing loaded
		if (browse_.onEvent(e, shift_, sounds))
			continue;
		// User (the list closed) = the machine's own bank; Add Effect = the FX
		// tab (the unified charter, § 4). Both are this class's, for everybody.
		// (corrjeu, 24/12) User saves when it is let go, and only if nothing was done
		// while it was held (User + a pad kept one sound more each time).
		if (userArmed_ && (e.type == push::PushEvent::Type::PadDown || e.type == push::PushEvent::Type::Encoder
		                   || ((e.type == push::PushEvent::Type::LowerButton || e.type == push::PushEvent::Type::SceneButton
		                        || (e.type == push::PushEvent::Type::Button && e.button != push::Button::User)) && e.down)))
			userArmed_ = false;
		if (e.type == push::PushEvent::Type::Button && (e.button == push::Button::User || e.button == push::Button::AddEffect)) {
			if (e.button == push::Button::User && e.down)
				userArmed_ = true;
			else if (e.button == push::Button::User && userArmed_) {
				userArmed_ = false;
				if (!userFolder())
					flash("USER: %s has no bank of its own", pushName());
				else if (userBank_.saving())
					flash("USER: still writing the last one");
				else {
					userCapture();
					userStageOut_.store(userStageNow(), std::memory_order_relaxed);  // (lot2012 effets2)
					userBank_.askSave();
					flash("USER: saving...");
				}
			}
			else if (e.down && e.button == push::Button::AddEffect) {
				const core::TabSet* tabs = deviceTabs();
				if (tabs && tabs->active(core::TAB_FX) && ownDevicePages() > 0)
					ownDevicePage(kDeviceFx);
				else
					flash("ADD EFFECT: %s has no FX tab", pushName());
			}
			continue;
		}
		// Undo after a sound of the bank was loaded into a machine with no Undo
		// of its own for it (userLoading() false): the params it replaced back,
		// and again = the sound back. Something kept since has the button.
		if (userUndo_ && e.type == push::PushEvent::Type::Button && e.button == push::Button::Undo) {
			if (undoStamp() + userUndoSerial_ == userUndoStamp_ && !play_.undoTakes(host, shift_)) {
				if (e.down) {
					paramBank_.swapBefore([this](int id) { return params[id].getValue(); }, [this](int id, float v) { params[id].setValue(v); },
					                      [this](int i) { return userExtra(i); }, [this](int i, float v) { userExtraSet(i, v); });
					userLoaded();
					userUndone_ = !userUndone_;
					userStageUndo(play_.place.pos - (userUndone_ ? 0 : 1), !userUndone_);
					modUndo_.machineDid(!userUndone_, undoStampHere());
					flash("%s: %s loaded", userUndone_ ? "UNDO" : "REDO", userUndoName_);
				}
				continue;
			}
			userUndo_ = false;
		}
		// (corr2 surface, S18 / T12) a replica with no Undo: one gesture back, Shift + Delete = ALL OFF
		if (surfaceUndoHas()) {
			const int np = static_cast<int>(params.size());
			if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Undo && !play_.undoTakes(host, shift_)) {
				if (e.down) {
					if (surfaceUndo_.swap([this](int id) { return params[id].getValue(); }, [this](int id, float v) { params[id].setValue(v); }))
						flash("%s: the last gesture", surfaceUndo_.undone ? "UNDO" : "REDO");
					else
						flash("UNDO: nothing to undo");
				}
				continue;
			}
			if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Delete && e.down && shift_) {
				if (latchState() == 1)
					latchToggle();
				onFocusChanged(false);  // the pads let go (the replicas release them there)
				flash("ALL OFF: notes and latch");
				continue;
			}
			if (surfaceUndo_.begins(e))
				surfaceUndo_.keep(np, [this](int id) { return params[id].getValue(); });
		}
		if (play_.onEvent(e, shift_, t.running.load(std::memory_order_relaxed), t.tick.load(std::memory_order_relaxed), host))
			continue;
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Undo && e.down) {
			feelSet.undo(shift_);  // (corrjeu) the machine's own Undo: the player of HUMAN with the notes
			userStageUndo(play_.place.pos, shift_);
		}

		guide_.onEvent(e, shift_);
		// A page of controls is shown: the eight encoders are the page's, the
		// machine does not get them (everything else is the machine's as ever).
		if (devicePage_ > 0 && (e.type == push::PushEvent::Type::Encoder || e.type == push::PushEvent::Type::EncoderTouch)
		    && static_cast<int>(e.encoder) < push::kEncoders) {
			const core::DeviceMap* map = deviceMap();
			const core::DeviceControl* c = map ? map->control(devicePage_, static_cast<int>(e.encoder)) : nullptr;
			if (c && e.type == push::PushEvent::Type::Encoder) {
#ifdef PUSHRACK_APP
				core::AllScenesMachine* all = e.delta != 0 && core::AllScenes::lit() ? dynamic_cast<core::AllScenesMachine*>(this) : nullptr;
				if (all)
					all->allKeep(8100 + c->param, c->name), all->allOpen();
#endif
				PageParams pp(this);
				core::deviceNudge(*c, pp, e.delta, shift_);
#ifdef PUSHRACK_APP
				if (all) {
					char say[64];
					const core::AllDone d = all->allClose();
					if (!d.moved)
						all->allKeepIdle();
					if (core::allText(say, sizeof(say), d, this, 8100 + c->param, eventClock_, true))
						flash("%s", say);
				}
#endif
			}
			continue;
		}
		// (reanalyse 4, manques) Scene held + Shift + another scene: the machine
		// chains them as ever (its Undo), then the chain becomes "?" (at random).
		int anyFrom = -1, anyTo = -1;
		core::ChainLink anyBefore;
		if (e.type == push::PushEvent::Type::SceneButton) {
			int idx = static_cast<int>(e.index);
			{
				// (patterns32) A machine of 32 scenes: the button is the scene of the
				// rack's page shown (B3 on page B).
				int n0 = 0;
				if (chainLinks(n0) && n0 > push::kSceneButtons)
					idx = e.down ? session::buttonPattern(idx) : session::heldPattern(sceneHeldAny_, idx);
			}
			if (e.down) {
				int n = 0;
				core::ChainLink* links = chainLinks(n);
				if (links && shift_ && sceneHeldAny_ >= 0 && sceneHeldAny_ != idx && sceneHeldAny_ < n && idx < n && !selectHeld() && !dupHeld_) {
					anyFrom = sceneHeldAny_;
					anyTo = idx;
					anyBefore = links[anyFrom];
				}
				else if (sceneHeldAny_ < 0)
					sceneHeldAny_ = idx;
			}
			else if (idx == sceneHeldAny_)
				sceneHeldAny_ = -1;
		}
		{
			// (corrmod, M2) The links of a machine whose own Undo does not hold them.
			core::ModIn* km = modKeptByBase() && (e.type == push::PushEvent::Type::Encoder || e.type == push::PushEvent::Type::PadDown || e.type == push::PushEvent::Type::Button)
			                      ? modGesture() : nullptr;
			core::ModAssign was;
			if (km)
				was = km->a;
#ifdef PUSHRACK_APP
			// (app, all scenes) The turn of an encoder, and what it moved into the other scenes.
			const bool allLit = core::AllScenes::lit() && e.type == push::PushEvent::Type::Encoder && e.delta != 0 && static_cast<int>(e.encoder) < push::kEncoders;
			core::AllScenesMachine* all = allLit ? dynamic_cast<core::AllScenesMachine*>(this) : nullptr;
			const uint32_t allStamp = allLit ? undoStampHere() : 0;
			char allName[push::kDisplayColumnWidth + 1] = "";
			if (all) {
				columnName(autoNameLine(), static_cast<int>(e.encoder), allName, sizeof(allName));
				all->allOpen();
			}
#endif
			onPushEvent(e);
#ifdef PUSHRACK_APP
			if (all) {
				char say[64];
				if (core::allText(say, sizeof(say), all->allClose(), this, static_cast<int>(e.encoder), eventClock_, undoStampHere() != allStamp, allName))
					flash("%s", say);
			}
			else if (allLit)
				flash("ALL SCENES: not on this machine");
#endif
			modRefusalAfter();
			modTouch(e);
			if (km && !km->a.same(was)) {
				core::ModKept before;
				before.take(*km);
				before.a = was;
				modUndo_.see(undoStampHere());
				const bool hold = modHeld_ || armedNow_ || seveGesture_;
				modUndo_.made(hold ? (1 << 20) + holdSerial_ : (1 << 16) + (static_cast<int>(e.type) << 8) + static_cast<int>(e.encoder), eventClock_, before, "MOD links", hold);
			}
			if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Undo && e.down && undoStampHere() != modUndo_.stampSeen)
				modUndo_.machineDid(shift_, undoStampHere());
		}
		if (anyFrom >= 0) {
			int n = 0;
			core::ChainLink* links = chainLinks(n);
			if (links && anyFrom < n && links[anyFrom] != anyBefore) {  // the machine took it as a chain
				core::ChainLink& l = links[anyFrom];
				if (anyBefore.any && anyBefore.next == anyTo) {
					l.next = -1;
					l.any = false;
					guide_.say("%s: no chain", session::sceneTag(anyFrom));
				}
				else {
					l.next = static_cast<int8_t>(anyTo);
					l.any = true;
					if (l.times < 1)
						l.times = 1;
					guide_.say("%s ? > %s (at random)", session::sceneTag(anyFrom), session::sceneTag(anyTo));
				}
			}
		}
	}
	if (tabJumpTo_ > 0) {  // (2026-11-13, r1) a tab held + scene button n
		tabAgain_ = false;  // the tab's own press does not move it on as well
		ownDevicePage(tabJumpTo_);
		if (const core::TabSet* tabs = deviceTabs()) {
			char title[24];
			tabs->title(tabJumpTo_, title, sizeof(title));
			if (tabs->tabOf(tabJumpTo_) == core::TAB_MOD && modGesture() && !modPagesHidden() && tabs->pages[core::TAB_MOD] > 1) {
				char name[12];  // (corr2 flux F6, G26) "MOD 4/9": the common pages counted
				tabs->tabName(core::TAB_MOD, name, sizeof(name));
				std::snprintf(title, sizeof(title), "%s %d/%d", name, tabs->subOf(tabJumpTo_) + 1, tabs->pages[core::TAB_MOD] + core::modPagesOf(modGesture()));
			}
			flash("%s", title);
		}
		tabJumpTo_ = 0;
	}
	if (tabAgain_) {  // (2026-11-12, final) the tab shown pressed again: its next sub-page
		tabAgain_ = false;
		if (ownDevicePageShown() == tabAgainFrom_)  // (ECORCE does it itself: not twice)
			ownDevicePage(kDeviceNext);
	}
	// (2026-11-05, live) The NAME page after a save only with Shift + User or
	// Select + User: a plain User saves ("USER 03 SAVED") and leaves the
	// encoders to the machine.
	if (userFolder() && !savingBefore && userBank_.saving())
		nameAfterSave_ = shift_ || guide_.select;
	// "Copy steps" / "Paste steps from ..." of the Rack menu (core/StepClipMenu.hpp).
	// (2026-11-20, perf) Each ask is read first (a plain load) and exchanged
	// only when there is one: a locked exchange at every sample, 19 of them
	// per machine, cost 2-4 % of the engine in the rack (rackprof).
#ifdef PUSHRACK_APP
	if (app.want.load(std::memory_order_relaxed) != 0)
		appTake();
#endif
	if (stepClipAsk.load(std::memory_order_relaxed) != 0)
	if (int ask = stepClipAsk.exchange(0, std::memory_order_acq_rel))
		if (stepsHas())
			stepClipDo(ask == 2 ? core::CLIP_PASTE : core::CLIP_COPY);
	if (patternAsk.load(std::memory_order_relaxed) != 0)  // (souris) Copy, Paste, Double, Clear pattern
		patternTake(patternAsk.exchange(0, std::memory_order_acq_rel));

	// The LIVE encoders turned from Push Core's console (core/Live.hpp).
	for (int i = 0; i < core::kLiveAll; i++)
		if (liveAsk[i].load(std::memory_order_relaxed) != 0)
		if (int d = liveAsk[i].exchange(0, std::memory_order_acq_rel)) {
			liveTurn(i, d, liveAskFine.load(std::memory_order_relaxed));
			freezeThaw(core::FZW_KNOB);  // (freeze) Core's console turned it
		}
	// LEARN armed from Push Core's deck (page 2, core/Live.hpp).
	{
		int s = liveLearnAsk.load(std::memory_order_relaxed) < 0 ? -1 : liveLearnAsk.exchange(-1, std::memory_order_acq_rel);
		if (core::Live* live = s >= 0 ? liveAssigns() : nullptr)
			live->armSlot(s);
	}

	// (2026-11-13, ultime) The rack's GEN / MUTATE / ANCHOR (Session: a scene held + New).
	// (corrjeu) after the copies asked before it
	if (int a = rackAsk.load(std::memory_order_relaxed) == core::RACKGEN_NONE || patterns.copyPending() ? core::RACKGEN_NONE
	                                                                             : rackAsk.exchange(core::RACKGEN_NONE, std::memory_order_acq_rel)) {
		uint32_t seed = rackAskSeed.load(std::memory_order_relaxed);
		tempOpen();  // (corrjeu)
		// (lot 0812C, genrack) The style of the rack, as this machine names it;
		// the scene held that does not play: GEN written into its pattern, not launched.
		const int genre = rackAskGenre.load(std::memory_order_relaxed);
		const int into = rackAskPattern.load(std::memory_order_relaxed);
		const int style = genre >= 0 ? rackStyleFor(genre) : -1;
		freezeThaw(core::FZW_RACK);  // (freeze)
		rackIdle_ = false;  // (lot2012 retourA) a relay that does nothing says so (rackIdle)
		// (lot 0812F, scenes) The target of the rack, read by the relays during the call.
		rackTarget_ = a == core::RACKGEN_GEN ? rackAskTarget.load(std::memory_order_relaxed) : core::rackgen::T_ALL;
#ifdef PUSHRACK_APP
		const bool example = rackTarget_ == core::rackgen::T_BOTH;
		if (example)
			example_ = {seed, style, into, true};  // (souris) on the bar, or below when stopped
		else
#endif
		if (a == core::RACKGEN_GEN && into >= 0 && into != currentPattern() && rackIntoHas())
			rackGenInto(into, seed, style);  // what plays (its feel too) goes on as it is
		else if (rackTarget_ != core::rackgen::T_ALL && !rackTargetCan(rackTarget_, false)) {
			// (lot 0812F, scenes) it cannot GEN that alone: left as it plays (Push Core counted it)
			rackIdle_ = true;
		}
		else {
			play_.undoFollow(Host(this));
			feelSet.follow(play_.place.pos);
			feelSet.onRack(a, seed);  // (2026-11-17, SONS3 jeu) the feel too
			if (a == core::RACKGEN_GEN)
				rackGen(seed, style, -1.f, "rack GEN");
			else if (a == core::RACKGEN_MUTATE)
				rackMutate(seed, -1, -1.f, "rack MUTATE");
			else if (a == core::RACKGEN_ANCHOR)
				rackAnchor("rack: back to the anchor");
		}
		rackTarget_ = core::rackgen::T_ALL;
#ifdef PUSHRACK_APP
		if (!example)
#endif
		rackDid.store(rackIdle_ ? 0 : 1, std::memory_order_release);  // (lot2012 retourA) read by the rack's Undo
	}

	bool run = t.running.load(std::memory_order_relaxed);
	// (2026-11-05) wave 3: the rack crossfader (core/RackXfade.hpp), before a
	// scene asked: a TAKE comes with the launch of its scene.
	xfadeRx_.take(xfadeAsk.load(std::memory_order_acquire), [this](int p, float x) { freezeThaw(core::FZW_RACK); tempOpen(); onRackXfade(p, x); },
	              [this](int how) { freezeThaw(core::FZW_RACK); tempOpen(); onRackXfadeEnd(how); });
	// (2026-11-05, live) Select + a rack scene: that scene as stored by hand,
	// before the scene itself is asked (just below).
	if (int r = patterns.takeReload(); r >= 0) {
		freezeThaw(core::FZW_SCENE);  // (freeze)
		tempOpen();  // (corrjeu)
		reloadStoredScene(r);
		macroRx_.rebase();  // (2026-11-12, final) soft takeover of the rack macros
	}
	// (lot 0812) Duplicate + a rack scene: what plays copied into that scene.
	const bool copies = rackCopyHas();
	if (patterns.copies.load(std::memory_order_relaxed) != copies)  // a plain load at each sample (2026-11-20, perf)
		patterns.copies.store(copies, std::memory_order_relaxed);
	// (lot 0812F finitions) Duplicate + scene + another scene: a scene copied into another.
	const bool copiesFrom = rackCopyFromHas();
	if (patterns.copiesFrom.load(std::memory_order_relaxed) != copiesFrom)
		patterns.copiesFrom.store(copiesFrom, std::memory_order_relaxed);
	// (corrjeu) In the order asked, one a sample: a scene is asked once they are done.
	if (core::PatternLink::Copy c; patterns.nextCopy(c)) {
		const bool can = c.op == core::PatternLink::Copy::PLAYING ? copies : copiesFrom;
		if (can) {
			tempOpen();  // (corrjeu)
			if (c.op == core::PatternLink::Copy::PLAYING) {
				freezeThaw(core::FZW_SCENE);  // (freeze)
				rackCopyScene(c.to);
			}
			else if (c.op == core::PatternLink::Copy::FROM)
				rackCopySceneFrom(c.from, c.to);
			else
				rackClearScene(c.to);
		}
		patterns.copyDone(c, can);
	}
	// A pattern or a loop asked for from outside (the Session page).
	if (!patterns.copyPending())
		takeAsk(patterns, launcher_, false, run, host);
	takeAsk(loops, loopLauncher_, true, run, host);

	// Clock.
	grooveLook();  // (lot2012 rack) the GROOVE Core gives this machine
	int64_t reset = t.resetCount.load(std::memory_order_relaxed);
	if (reset != lastReset_) {
		lastReset_ = reset;
		lastTick_ = tickNow(t) - 1;
		play_.onTransportReset();
		onTransportReset();
	}
	// (lot 0812F finitions) Core's PANIC: what rings for ever, emptied.
	{
		const uint32_t pc = t.panicCount.load(std::memory_order_relaxed);
		if (!panicSeen_) {
			panicSeen_ = true;
			lastPanic_ = pc;
		}
		else if (pc != lastPanic_) {
			lastPanic_ = pc;
			tempOpen();  // (corrjeu) TEMP: back at once
			if (tempInside_)
				temp_.n = 0;
			tempKey_ = false;
			onPanic();
		}
	}
	// (lot36) PANIC of the window: what it holds let go, its sequence plays on.
	{
		const uint32_t hc = t.hushCount.load(std::memory_order_relaxed);
		if (!hushSeen_) {
			hushSeen_ = true;
			lastHush_ = hc;
		}
		else if (hc != lastHush_) {
			lastHush_ = hc;
			onHush();
		}
	}
	// The rack energy of the Session page (core/Transition.hpp), when it moved.
	// (lot 0812B) The rack's reach NONE: every machine is told 0 (core/RackNrg.hpp).
	{
		float e = core::reachEnergy(transition::shared().energy.load(std::memory_order_relaxed));
		int reach = core::rackReach().load(std::memory_order_relaxed);
		if (e != transition_.energy || reach != rackReachSeen_) {  // ALL / EACH: the machine applies it again
			transition_.energy = e;
			rackReachSeen_ = reach;
			freezeThaw(core::FZW_RACK);
			rackEnergyNow_ = e;
			onRackEnergy(e);
		}
	}
	transition_.onFill(transition::shared(), [this](bool on) { freezeThaw(core::FZW_RACK); rackFillNow_ = on; onRackFill(on); }, fillAsk.load(std::memory_order_relaxed));  // (2026-11-05) the rack FILL
	transition_.onSongMute(transition::shared(), [this](uint8_t m) { freezeThaw(core::FZW_RACK); onSongMute(m); });  // (lot 1212 jointures) SENTIER's mutes
	if (run) {
		int64_t now = tickNow(t);
		if (lastTick_ < 0 || now - lastTick_ > core::kTicksPerWhole)
			lastTick_ = now - 1;  // (re)start: do not replay a backlog
		while (lastTick_ < now) {
			lastTick_++;
			// A scene waiting for the bar: everybody takes it here, before the
			// tick of the bar is played.
			act(loopLauncher_.onTick(lastTick_), true, run, host);
			act(launcher_.onTick(lastTick_), false, run, host);
#ifdef PUSHRACK_APP
			if (example_.on && core::meter::isBarLine(lastTick_))
				exampleDo();
#endif
			// A rack transition: its progress, after the scene of the landing bar.
			transition_.onTick(transition::shared(), lastTick_, [this](int k, float p) {
				if (k != 0)
					freezeThaw(core::FZW_RACK);  // (freeze) a transition under way
				onTransition(k, p);
			});
			if (pageDice_.pending && core::meter::isBarLine(lastTick_)) {
				freezeThaw(core::FZW_EDIT);  // (freeze)
				pageDiceLand();  // (reanalyse 4, manques) PAGE MUTATE / DICE, on the bar
			}
			play_.onTick(lastTick_, host);  // the lanes and the loop first: the instrument plays what they set
			onTick(lastTick_);
			if (freezeOk_ && freeze_.active()) {  // (freeze, 22/11) the tape on Core's ticks
				int was = freeze_.state;
				freeze_.onTick(lastTick_);
				if (was != core::FZ_REC && freeze_.state == core::FZ_REC && freezeWatchesParams()) {
					freezeParams_.take(params.size(), [this](size_t i) { return params[i].getValue(); });
					freezeParamsTaken_ = true;
				}
				freeze_.shownBar.store(freeze_.recBar(lastTick_), std::memory_order_relaxed);
			}
		}
	}
	else {
		lastTick_ = -1;
		if (wasRunning_)
			play_.onStop(host);
		if (pageDice_.pending) {
			freezeThaw(core::FZW_EDIT);  // (freeze)
			pageDiceLand();  // (reanalyse 4, manques) stopped before its bar: it lands now
		}
		act(loopLauncher_.onStopped(), true, run, host);
		act(launcher_.onStopped(), false, run, host);
#ifdef PUSHRACK_APP
		if (example_.on)
			exampleDo();
#endif
		transition_.onStopped([this](int k, float p) { onTransition(k, p); });
	}
	wasRunning_ = run;

	play_.advance(args.sampleTime, host);
	browse_.advance(args.sampleTime);
	serviceTwin();  // (2026-11-03) a machine next door shows this one's tabs (core/Twin.hpp)
	// (2026-11-05) wave 3: Core's rack macros write their targets here (a turn
	// of a macro), and the rack crossfader slides the sound (core/RackMacro.hpp,
	// core/RackXfade.hpp).
	if (int cp = currentPattern(); cp != macroPatternSeen_) {  // (2026-11-12, final)
		if (macroPatternSeen_ != -2)
			macroRx_.rebase();
		macroPatternSeen_ = cp;
	}
	macroRx_.take(id, core::MacroBus::get(), [this](int kind, int target, float v) {
		freezeThaw(core::FZW_KNOB);  // (freeze) a rack macro turned
		tempOpen();  // (corrmod) TEMP: its own value moves, the bend goes on over it (service() below)
		if (kind == core::MK_PARAM)
			setParamNorm(target, v);
		else
			targetWrite(target, v);
	}, [this](int kind, int target) { return macroRead(kind, target); }, [this](int kind, int target, float v) {
		// (2026-11-13, r1) A macro learnt before 13/11 on a stepped control whose
		// range grew since: its value is over the old range (same sound as before).
		return macroOldValue(kind, target, v);
		}, [this](int kind, int target, float v, float lmax) {
		// (2026-11-14, r2 B3) Learnt over a control whose range has grown since.
		return macroMaxValue(kind, target, v, lmax);
		}, [&](int, int target) { return run && play_.lanePlays(host, target, lastTick_); });  // (corrmod)
#ifdef PUSHRACK_APP
	char allSay[64];
	if (allMouse(*this, eventClock_, allSay, sizeof(allSay)))  // (app, all scenes) a knob of the panel turned by the mouse
		flash("%s", allSay);
#endif
	xlStep();  // (lot 0612, lcxl2) the Launch Control XL's knobs on this machine
	// (lot 0612, xlultime) The XL's free controls on this machine (one atomic load while none).
	xlfree::step(id, xlfree::bus(), xlFree_, [this](int kind, int target, float v) {
		freezeThaw(core::FZW_KNOB);  // (freeze) the XL turned it
		tempOpen();  // (corrmod)
#ifdef PUSHRACK_APP
		appPost(kind == xlfree::K_PARAM ? core::MK_PARAM : core::MK_AUTO, target);  // (courbes)
#endif
		if (kind == xlfree::K_PARAM)
			setParamNorm(target, v);
		else
			targetWrite(target, v);
	}, [this](int kind, int target) {
		tempOpen();  // (corrmod)
		return kind == xlfree::K_PARAM ? paramNorm(target) : targetRead(target);
	});
	if (temp_.active() && tempInside_ && !tempSaving_.load(std::memory_order_relaxed))  // (corrjeu)
		temp_.service(args.sampleTime, [this](int k) { return tempRead(k); }, [this](int k, float v) { tempWrite(k, v); });
	// (2026-11-14, r2) The common sources of the routes (core/ModIn.hpp ModSources):
	// the machine's note, then every source a sample later; its envelope and its
	// LFO 2 on the rack bus for the others' routes.
	if (core::ModIn* m = modGesture()) {
		m->idleOf = &Instrument::modIdleThunk;  // (r2, D-N7) what does nothing now
		m->idleCtx = this;
		m->noteOf = modHasNotes() ? &Instrument::modNoteThunk : nullptr;  // (parnote)
		m->noteCtx = this;
		m->feed = &guestFeed;  // (réanalyse 4) a guest machine feeds the jacks with no cable
#ifdef PUSHRACK_APP
		if (m->askDone) {  // (app LIENS) a link asked by the screen: kept, as the Push's
			m->askDone = false;
			if (modKeptByBase() && !m->a.same(m->askWas)) {
				core::ModKept before;
				before.take(*m);
				before.a = m->askWas;
				modUndo_.see(undoStampHere());
				modUndo_.made((1 << 22) + (m->askRun & 0xFFFF), eventClock_, before, "MOD links", true);
			}
		}
		core::ModIn::AppSet q;  // (app LIENS)
		while (m->appSets.pop(q)) {
			core::ModKept before;
			before.take(*m);
			switch (q.op) {
				case core::ModIn::AS_PAGE: core::modPageWrite(*m, q.id, q.v); break;
				case core::ModIn::AS_FROM:
					m->followFrom = q.id >= 0 && q.id < core::kRackMachines ? q.id : -1;
					m->appFromPending.store(-2, std::memory_order_release);
					break;
				case core::ModIn::AS_DELAY: m->followDelay = q.id >= 0 && q.id < core::kFollowDelays ? q.id : 0; break;
				case core::ModIn::AS_COND: m->followCond = q.id >= 0 && q.id < core::kFollowConds ? q.id : 0; break;
				case core::ModIn::AS_UNLINK: modLinkDelete(q.id); break;
				case core::ModIn::AS_SEVE_REMOVE:
					if (q.id >= 0 && q.v >= 0 && q.v < core::kSeveSources)
						m->setRoute(q.id, core::seveSource(int(q.v)), 0.f);
					break;
				case core::ModIn::AS_AMPFROM:
					if ((q.id >> 8) >= 0 && (q.id >> 8) < core::kAmpFollowers && (q.id & 255) < core::kAmpFroms)
						m->src.amp[q.id >> 8].from = q.id & 255;
					break;
				case core::ModIn::AS_STAGEFROM:
					if (core::SoundStage::fromOk(q.id) && q.id != core::AF_MACH1 + m->stage.selfCell)
						m->stage.from = q.id;
					break;
				case core::ModIn::AS_UNDO:
				case core::ModIn::AS_REDO: {  // Ctrl+Z (app/ui/Undo.cpp): the last gesture is one of these
					const bool redo = q.op == core::ModIn::AS_REDO;
					modUndo_.see(undoStampHere());
					if (redo && modUndo_.nRedo > 0)
						modUndo_.redo[modUndo_.nRedo - 1].at = modUndo_.clock;
					if (!redo && modUndo_.nUndo > 0)
						modUndo_.undo[modUndo_.nUndo - 1].at = modUndo_.clock;
					if (const char* what = redo ? modUndo_.again(*m) : modUndo_.back(*m)) {
						flash("%s: %s", redo ? "REDO" : "UNDO", what);
						play_.place.pressed(redo);
					}
					break;
				}
			}
			if (q.op == core::ModIn::AS_UNDO || q.op == core::ModIn::AS_REDO || q.op == core::ModIn::AS_UNLINK)
				continue;  // (UNLINK: the machine keeps its own links)
			core::ModKept now;
			now.take(*m);
			if (!now.same(before)) {
				modUndo_.see(undoStampHere());
				if (q.op == core::ModIn::AS_SEVE_REMOVE) modUndo_.runKey = -1;  // one click per link
				modUndo_.made((1 << 23) + (q.op << 20) + (q.id & 0xFFFFF), eventClock_, before, "MOD");
			}
		}
#endif
		float vel = 0.f;
		bool note = modNoteNow(vel);
		if (note)
			noteCount.fetch_add(1, std::memory_order_relaxed);  // (corr console, A1) the musical mute
		float pitch = 0.f;
		if (note && modNotePitch(pitch))  // (corr flux F17) NOTE
			m->src.notePitch(pitch);
		m->penvHas = pitchEnvHas();  // (lot1512 sounddesign) MOD:PITCH heard on its notes
		followBpm_ = t.bpm.load(std::memory_order_relaxed);  // (lot1512, suite) FOLLOW's Delay
		m->src.macroSceneNow = currentPattern();  // (lot1512, suite) the macros' scenes and step locks
		m->src.macroStepNow = macroStepHeard();  // (lot1512, suite) its own step, or the step of the line it follows
		m->macroLockStep = macroStepHeld();
		m->tickSources(args.sampleTime, t.bpm.load(std::memory_order_relaxed), t, note, vel);
		if (rackMachine_ == -2)
			rackMachine_ = core::rackMachineSlot(rackName());
		if (rackMachine_ >= 0)
			core::RackMod::get().publishMachine(rackMachine_, m->src.env, m->src.now[core::MSRC_LFO2]);
	}
	// (freeze, 22/11) The tape: where this sample is (the machine skips its
	// engine while freezeEngineOff()), then its cabled outputs through it.
	if (freezeOk_)
		freeze_.begin();
	// (corr flux F21, analyse finale G70) A replica stopped and silent sleeps
	// (core/Doze.hpp): Core stopped, no event of the Push, no note linked, no
	// cable in, nothing out over -114 dBFS for 4 s; a look of 64 samples every
	// 0.1 s; the first event, note, cable or Play wakes it this very sample.
	bool dozed = false;
	if (dozeReplica()) {
		// (corr2 flux F8, U48) Core running wakes only a replica that plays on its
		// clock: its own sequencer, a loop or a lane of the Push, a pattern on.
		const bool running = t.running.load(std::memory_order_relaxed);
		const bool clocked = running && core::dozeClockWakes(running, dozeOnClock(), play_.anything(), currentPattern() >= 0);
		bool busy = dozePoke_ || clocked || followWants() || noteLink.live(args.frame) || melodyLink.live(args.frame) || (freezeOk_ && freeze_.active());
		dozePoke_ = false;
		for (size_t i = 0; !busy && i < inputs.size(); i++)
			busy = inputs[i].isConnected();
		dozed = !doze_.run(busy, args.sampleTime);
	}
	if (dozed)
		shareAudio(args, 0.f, 0.f, dozePatched_);  // Core and the voice bus see the frame, silent
	else {
		dozeShared_ = 0.f;
		if (!namedTick(args))  // (29/12) CHANT's WHO PLAYS IT, into a machine that takes no driver next door
			followTick(args);  // (lot1512 sounddesign) FOLLOW: the line of another machine into the note link
		processAudio(args);
#ifdef PUSHRACK_APP
		if ((args.frame & 31) == 0) {
			const bool busy = rackAsk.load(std::memory_order_relaxed) == core::RACKGEN_GEN || genInProgress();
			if (busy != genWriting.load(std::memory_order_relaxed))
				genWriting.store(busy, std::memory_order_release);
		}
#endif
		lineShare(args);  // (lot1512 sounddesign) its own line, while a follower wants it
		if (dozeReplica()) {
			float most = dozeShared_;
			for (size_t i = 0; i < outputs.size(); i++)  // what is heard: the shared sound, the outputs cabled
				if (outputs[i].isConnected())             // (a patch bay's LFO, noise... uncabled: nobody hears them)
					most = std::fmax(most, std::fabs(outputs[i].getVoltage()));
			doze_.heard(most, args.sampleTime);
		}
	}
	if (freezeOk_ && freeze_.active()) {
		freezeOutputs();
		freeze_.end();
	}
	guide_.advance(args.sampleTime);
	eventClock_ += args.sampleTime;
	// The bank: what the UI thread did, and a sound it read (core/UserBank.hpp).
	if (userFolder()) {
		if (const char* said = userBank_.takeSaid())
			flash("%s", said);
		// (2026-11-04) A save with a name, asked from the Rack menu (core/BankMenu.hpp).
		if (userBank_.takeNamedAsk()) {
			if (userBank_.saving())
				flash("USER: still writing the last one");
			else {
				userCapture();
				userStageOut_.store(userStageNow(), std::memory_order_relaxed);  // (lot2012 effets2)
				userBank_.askSaveNamed();
				flash("USER: saving...");
			}
		}
		// The save asked from the Push is on the disk: the NAME page on it.
		char savedName[core::UserBank::kNameLen + 1];
		bool savedOk = false;
		if (userBank_.takeSaved(savedName, sizeof(savedName), savedOk) && nameAfterSave_) {
			nameAfterSave_ = false;
			if (savedOk && savedName[0] && focused.load(std::memory_order_relaxed))
				namePage_.start(savedName);
		}
		if (namePage_.waiting) {
			int r = userBank_.renameResult(namePage_.ticket);
			if (r >= 0)
				namePage_.result(r);
		}
		int index = -1;
		if (userBank_.holdIncoming(index)) {
			freezeThaw(core::FZW_EDIT);  // (freeze) a sound of the bank
			userIncoming_ = index;
			const int stageWas = userStageNow(), place = play_.place.peek(undoStampHere() + modUndo_.serial);
			userApply();
			userStageApply(userStageIn_);  // (lot2012 effets2) its WIDTH and MONO<, when it has them
			userStageKeep(place + 1, stageWas);
			userIncoming_ = -1;
			userBank_.incomingDone();  // (2026-11-04) only now may the UI thread decode the next one
			flash("USER: %s loaded (Undo = back)", userBank_.name(index));
		}
	}

	// Canvas at ~60 Hz.
	if (--renderCountdown_ <= 0) {
		renderCountdown_ = std::max(1, static_cast<int>(args.sampleRate / 60.f));
		int back = 1 - front_.load(std::memory_order_relaxed);
		canvas_[back].clear();
		core::Insert::drawer() = this;  // (lot1512 effets) the INSERT page drawn is this machine's
		render(canvas_[back]);
		core::Insert::drawer() = nullptr;
		if (libertyHas() && genPageShown()) {  // (lot1512 surface) LIBERTE shown on the GEN page (Select + enc 1 turns it)
			char lb[18];
			core::libertyPlaceText(lb, sizeof(lb), liberty_, libertyFree());  // (lot2012 retourA) FREE: the dose played
			canvas_[back].setBlock(0, 3, lb);
		}
		{  // (lot 0812C, gestes, E8) "?": the scene drawn blinks amber on its button, on every machine (as Session's)
			int scenes = 0;
			int due = chainAnyDue(scenes);
			int b = core::chainSceneButton(due, scenes, session::shownPage());
			if (b >= 0)
				canvas_[back].setScene(b, push::ButtonColor::Amber, push::Led::Blink);
		}
		// (v3 SEVE) The routes on SEVE's sources, for its TARGETS page; its LEARN let go.
		if (core::ModIn* m = modGesture()) {
			uint64_t both[2] = {0, 0};  // (app_seve) 1-8, 9-16
			for (int r = 0; r < core::kModRoutes; r++) {
				int src = core::seveOf(m->a.route[r].source);
				if (m->routeActive(r) && src >= 0) {
					uint64_t& packed = both[src >> 3];
					int k = src & 7;
					uint64_t n = (packed >> (8 * k)) & 0xFFu;
					packed = (packed & ~(0xFFull << (8 * k))) | (((n + 1) & 0xFFu) << (8 * k));
				}
			}
			seveRoutes.store(both[0], std::memory_order_relaxed);
			seveRoutes2.store(both[1], std::memory_order_relaxed);
			if (seveGesture_ && core::RackMod::get().seveLearning() < 0 && !modHeld_) {
				m->gestureHold(false);
				seveGesture_ = false;
			}
		}
		// (2026-11-14, r2, jeu.md J8) A tab's button held on a page: line 4 names
		// what each scene button opens (a tab held + scene button n = sub-page n).
		if (tabJump_.held >= 0 && ownDevicePages() > 0 && ownDevicePageShown() > 0)
			if (const core::TabSet* tabs = deviceTabs())
				if (tabs->active(tabJump_.held)) {
					core::subPagesLine(canvas_[back], *tabs, tabJump_.held, subPageNames(tabJump_.held));
					// (2026-11-14, r2) after MOD's own: the common pages of the sources
					if (tabJump_.held == core::TAB_FX && sendDuckPage() > 0 && tabs->pages[core::TAB_FX] < push::kSceneButtons) {
						char b[16];  // (dekel vue) CORE FX after FX's own
						std::snprintf(b, sizeof(b), "%d BUSES", tabs->pages[core::TAB_FX] + 1);  // (console) CORE BUSES
						canvas_[back].setBottomColumn(tabs->pages[core::TAB_FX], b);
					}
					if (tabJump_.held == core::TAB_MOD && modGesture() && !modPagesHidden())
						for (int k = 0; k < core::modPagesOf(modGesture()) && tabs->pages[core::TAB_MOD] + k < push::kSceneButtons; k++) {
							char b[16];
							std::snprintf(b, sizeof(b), "%d %s", tabs->pages[core::TAB_MOD] + k + 1, core::kModPageNames[k]);
							canvas_[back].setBottomColumn(tabs->pages[core::TAB_MOD] + k, b);
						}
				}
		// (lot 0812C, gestes, E1) The Push just arrived: line 4 = what Accent,
		// Repeat, Octave, Record... do on this machine (core/ButtonMap.hpp).
		if (buttonMap_.shown()) {
			buttonMap_.advance(1.f / 60.f);
			const char* bm = core::buttonMapOf(buttonMapName());
			if (bm && tabJump_.held < 0 && !browse_.open && !namePage_.open)
				canvas_[back].setBottom(bm);
		}
		// A page of controls: its names and values take the two lines of the
		// encoders, unless a legend has the display (Select, or Shift with no
		// encoder under the hand, on a machine that names that layer).
		const core::DeviceMap* map = deviceMap();
		bool paged = devicePage_ > 0 && map && map->at(devicePage_);
		bool legendUp = guide_.covers(shift_);
		if (paged) {
			// The surface does not see the encoders of a page: with Shift held it
			// shows its Shift legend even while one is turned. The page takes the
			// display back then (Shift is also the fine adjustment).
			bool surfaceShift = !guide_.select && shift_ && surfaceLegend(true);
			legendUp = (guide_.select && surfaceLegend(false)) || (surfaceShift && !guide_.encoderBusy());
			if (!legendUp) {
				if (surfaceShift)
					for (int l = 0; l < 3; l++)
						canvas_[back].setLine(l, "");
				PageParams pp(this);
				core::deviceDraw(canvas_[back], *map, devicePage_, pp);
			}
		}
		play_.draw(canvas_[back], shift_, legendUp, paged ? 1 : autoNameLine(), host);
		// (2026-11-14, r2) The common pages of the sources over the machine's last MOD page.
		if (modPages_.open()) {
			const core::TabSet* tabs = deviceTabs();
			if (!modGesture() || !tabs || ownDevicePages() <= 0 || tabs->tabOf(ownDevicePageShown()) != core::TAB_MOD || modPagesHidden())
				modPages_.close();  // the machine left its MOD tab (its own gesture): the pages go with it
			else {
				modPages_.ownPages = tabs->pages[core::TAB_MOD];  // (corr2 flux F6) "MOD 5/9 LFO 2"
				InstrumentLinks links(this);                       // (corr2 flux F5) MOD:ALL
				modPages_.links = &links;
				if (!modGesture()->seenTable)
					modGesture()->seenTable = refTable();
				modPages_.draw(canvas_[back], *modGesture(), pushName());
				modPages_.links = nullptr;
			}
		}
		else if (modGesture() && !modPagesHidden() && ownDevicePages() > 0) {
			// (corr2 flux F6, G26) The machine's own MOD sub-page: "MOD 4/4" -> "MOD 4/9"
			// (the five common pages come after it); within the header's 33 characters.
			const core::TabSet* tabs = deviceTabs();
			if (tabs && tabs->tabOf(ownDevicePageShown()) == core::TAB_MOD)
				core::modTitleCountsCommon(canvas_[back].lines[0], 2 * push::kDisplayBlockWidth - 1, tabs->pages[core::TAB_MOD], core::modPagesOf(modGesture()));
		}
		// (dekel vue) CORE FX over the machine's REVERB/ECHO/DUCK page.
		if (sharedFxPage_.open()) {
			if (ownDevicePages() <= 0 || ownDevicePageShown() <= 0 || !sendDuckShown())
				sharedFxPage_.close();  // the machine left that page (its own gesture): CORE FX goes with it
			else
				sharedFxPage_.draw(canvas_[back], core::busesLink(), rackFrameNow_, pushName());
		}
		// Select / Shift held, or a button just pressed: the names (Guide.hpp).
		// (corr2 surface, S10 / H1) one message on line 1: the base's message ("USER: saving",
		// "AUTOMATION: off") takes the right half alone while it shows, no half of the
		// machine's own message left beside it ("QUANTIZE: KICK onAUTOMATION: off")
		if (guide_.saying())
			canvas_[back].setBlock(0, 2, "");
		guide_.apply(canvas_[back], shift_, [this](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
#ifdef PUSHRACK_APP
		if (core::AllScenes::lit()) {  // (app, all scenes) lit: Select blinks, and line 1 says it where it is free
			canvas_[back].setButton(push::Button::Select, push::Led::Blink);
			for (int b = push::kDisplayWidth / push::kDisplayBlockWidth - 1; b > 0 && !guide_.saying(); b--) {
				const char* at = canvas_[back].lines[0] + b * push::kDisplayBlockWidth;
				int k = 0;
				while (k < push::kDisplayBlockWidth && (at[k] == ' ' || at[k] == 0))
					k++;
				if (k == push::kDisplayBlockWidth) {
					canvas_[back].setBlock(0, b, "   ALL SCENES ON");
					break;
				}
			}
		}
#endif
		// RATE: Double held, the scene buttons are the eight rates.
		if (rateParam() >= 0)
			rateGesture_.draw(canvas_[back], pushName(), rateAsked(), ratePlaying());
		else if (const char* why = rateAbsent())
			rateGesture_.drawNone(canvas_[back], pushName(), why);
		// (reanalyse 4, manques) Double held: the lower row 1-4 = the DIRECTION.
		if (rateGesture_.hold && (rateParam() >= 0 || rateAbsent())) {
			bool has = playDirHas();
			if (has && rateParam() < 0)
				canvas_[back].setLine(2, "lower row 1-4: DIRECTION, the order its steps play in");
			for (int i = 0; i < push::kRowButtons; i++) {
				if (i < core::kPlayDirs && has)
					canvas_[back].setLower(i, i == playDir_ ? push::ButtonColor::Green : push::ButtonColor::Amber, i == playDir_ ? push::Led::Full : push::Led::Dim);
				else
					canvas_[back].setLower(i, push::ButtonColor::Amber, push::Led::Off);
				canvas_[back].setColumn(3, i, i < core::kPlayDirs && has ? core::kPlayDirShort[i] : "");
			}
		}

		armDraw(canvas_[back]);  // (corrmod) the source armed
		learnWatch(canvas_[back]);
		if (freezeOk_)
			freezeDraw(canvas_[back]);  // (freeze, 22/11) BOUNCED on the display
		// (lot 0812I, gestes2) Select held alone a second: the map of the buttons
		// on the three lower lines, as long as it is held (core/SelectHelp.hpp).
		selectMap_.advance(1.f / 60.f);
		if (selectMap_.shown() && !browse_.open && !namePage_.open && tabJump_.held < 0)
			selectMapDraw(canvas_[back]);
		// The Browse list goes over everything the instrument drew for itself.
		browse_.draw(canvas_[back], shift_, sounds, guide_.select);
		namePage_.draw(canvas_[back]);  // the NAME page over everything
		browse_.drawButton(canvas_[back], sounds);
		if (ownBrowseOpen())
			canvas_[back].setButton(push::Button::Browse, push::Led::Full);
		patterns.publish(patternCount(), currentPattern(), launcher_.queued(queuedPattern()), usedPatterns(), patternStops(),
		                 patternSilent() ? 1 : 0);
#ifdef PUSHRACK_APP
		app.seqOff.store(appSeqOff(), std::memory_order_relaxed);
		{  // (lot36) when the scene that waits comes in: the beats left are said on its button
			int64_t at = -1;
			if (lastTick_ >= 0 && launcher_.queued(queuedPattern()) >= 0) {
				const int r = rateParam() >= 0 ? core::clampRate(ratePlaying()) : static_cast<int>(core::RATE_NORMAL);
				const int64_t own = launcher_.held >= 0 ? -1 : queuedLeft();  // in ticks of the machine
				at = own > 0 ? lastTick_ + (own * core::kRateDen[r] + core::kRateNum[r] - 1) / core::kRateNum[r] : core::meter::nextBar(lastTick_);
			}
			app.landsAt.store(at, std::memory_order_relaxed);
		}
#endif
		bool looper = recordMode() == core::RecordMode::Loop;
		loops.publish(looper ? core::PlayWrite::kLoops : 0, looper ? play_.loopPlaying() : -1,
		              looper ? loopLauncher_.queued(play_.pendingSlot) : -1, looper ? play_.loopsUsed() : 0u, true);
		devicePage.store(devicePage_, std::memory_order_relaxed);
		devicePages.store(map ? map->total() : 1, std::memory_order_relaxed);
		if (ownDevicePages() > 0) {
			devicePage.store(ownDevicePageShown(), std::memory_order_relaxed);
			devicePages.store(ownDevicePages(), std::memory_order_relaxed);
		}
		deviceTabbed.store(deviceTabs() != nullptr && ownDevicePages() > 0, std::memory_order_relaxed);
		devicePageTaken.store(devicePageSeen_, std::memory_order_release);
		// User and Add Effect: lit when they do something here.
		canvas_[back].setButton(push::Button::User, tempKey_ && temp_.active() ? push::Led::Full : !userFolder() ? push::Led::Off : (browse_.open && browse_.user) || namePage_.open ? push::Led::Full : push::Led::Dim);
		{
			const core::TabSet* tabs = deviceTabs();
			bool fx = tabs && tabs->active(core::TAB_FX) && ownDevicePages() > 0;
			canvas_[back].setButton(push::Button::AddEffect, !fx ? push::Led::Off : tabs->tabOf(ownDevicePageShown()) == core::TAB_FX ? push::Led::Full : push::Led::Dim);
			// (2026-11-05) Add Track = MOD: lit when the machine has routes to give.
			canvas_[back].setButton(push::Button::AddTrack, !modGesture() ? push::Led::Off : modHeld_ ? push::Led::Full : push::Led::Dim);
		}
		// The LIVE page as the others read it (Push Core's console, the panel).
		if (liveHas()) {
			core::LiveShown::Page& lp = liveShown.back();
			for (int i = 0; i < core::kLiveAll; i++)
				lp.target[i] = static_cast<int16_t>(liveText(i, lp.name[i], core::kLiveText, lp.value[i], core::kLiveText));
			liveShown.done();
			liveShown.on.store(true, std::memory_order_relaxed);
		}
		laneCount.store(play_.bank.count(), std::memory_order_relaxed);
		front_.store(back, std::memory_order_release);
	}
}

bool Instrument::modNoteThunk(const void* ctx, const core::ModTable& table, int index, int source) {  // (parnote)
	const Instrument* self = static_cast<const Instrument*>(ctx);
	return self && table.valid(index) && self->modTargetNote(table, index, source);
}

// (2026-11-14, r2, modulation.md D-N7) A target of the machine's table that does
// nothing now: an insert's setting of an effect not chosen, or what the machine says.
bool Instrument::modIdleThunk(const void* ctx, const core::ModTable& table, int index) {
	const Instrument* self = static_cast<const Instrument*>(ctx);
	if (!self || !table.valid(index))
		return false;
	const core::ModTarget& m = table.t[index];
	char prefix[8];
	if (core::insertTargetOf(m.key, prefix, sizeof(prefix)))
		if (const core::InsertState* s = self->modInsertState(prefix))
			return core::insertTargetIdle(m.key, *s);
	return self->modTargetIdle(table, index);
}

// (2026-11-14, r2) The common pages of the sources of the routes (core/ModPages.hpp):
// after the machine's last sub-page of MOD, reached with Device (and MOD held +
// scene button n). The machine's own pages are left as they are.
bool Instrument::modPagesAsk(int page) {
	const core::TabSet* tabs = deviceTabs();
	bool can = modGesture() && tabs && tabs->active(core::TAB_MOD) && !modPagesHidden();
	if (!can) {
		modPages_.close();
		return false;
	}
	int first = tabs->page(core::TAB_MOD, 0), last = tabs->page(core::TAB_MOD, tabs->pages[core::TAB_MOD] - 1);
	if (modPages_.open()) {
		InstrumentLinks links(this);  // (corr2 flux F5) MOD:ALL: the next eight lines first
		modPages_.links = &links;
		const bool scrolled = page == kDeviceNext && modGesture() && modPages_.scrollAll(*modGesture());
		modPages_.links = nullptr;
		if (scrolled) {
			flash("MOD:ALL  Device = more");
			return true;
		}
		if (page == kDeviceNext && modGesture() && modPages_.scrollRoutes(*modGesture())) {  // (lot1512) past 8 routes
			flash("MOD:%s %d-%d", core::kModPageNames[modPages_.shown], modPages_.routeFirst + 1, modPages_.routeFirst + push::kEncoders);
			return true;
		}
		if (page == kDeviceNext) {
			if (modPages_.shown + 1 < core::modPagesOf(modGesture()))
				modPages_.show(modPages_.shown + 1);
			else {
				modPages_.close();
				ownDevicePage(first);
				return true;
			}
		}
		else if (page == kDeviceBack) {
			if (modPages_.shown > 0)
				modPages_.show(modPages_.shown - 1);
			else {
				modPages_.close();
				ownDevicePage(last);
				return true;
			}
		}
		else {
			modPages_.close();  // another page asked: the machine's
			return false;
		}
		flash("MOD:%s", core::kModPageNames[modPages_.shown]);
		return true;
	}
	int shown = ownDevicePageShown();
	if (page == kDeviceNext && shown == last) {
		modPages_.show(core::MP_LFO2);
		flash("MOD:%s  Device = LFO3/ENV/ROUTES", core::kModPageNames[0]);
		return true;
	}
	if (page == kDeviceBack && shown == first) {
		ownDevicePage(last);
		modPages_.show(core::modPagesOf(modGesture()) - 1);
		flash("MOD:%s", core::kModPageNames[modPages_.shown]);
		return true;
	}
	return false;
}

// (dekel vue) CORE FX (core/SharedFxPage.hpp): after the machine's REVERB/ECHO/DUCK
// page. Device there = CORE FX; Device on CORE FX = what Device did on
// REVERB/ECHO/DUCK (the machine's next page); Shift + Device = back to it.
bool Instrument::sharedFxAsk(int page) {
	if (sharedFxPage_.open()) {
		sharedFxPage_.close();
		if (page == kDeviceNext) {
			ownDevicePage(kDeviceNext);  // the machine goes on from REVERB/ECHO/DUCK, as before
			return true;
		}
		if (page == kDeviceBack) {
			flash("FX:%s", core::kSendDuckPageName);  // still up under it
			return true;
		}
		return false;  // another page asked: the machine's
	}
	if (page == kDeviceNext && sendDuckShown()) {
		modPages_.close();
		sharedFxPage_.show();
		flash("FX:%s  A-D, all machines", core::kCoreBusesPageName);
		return true;
	}
	return false;
}

/// Undo on CORE BUSES: the turns made there first, then the machine's own.
bool Instrument::busUndoEvent(const push::PushEvent& e) {
	if (!sharedFxPage_.open() || e.type != push::PushEvent::Type::Button || e.button != push::Button::Undo || !e.down)
		return false;
	char said[core::Guide::kTextLen + 1] = "";
	if (busStamp_ != undoStampHere())
		return false;  // something was made since (a GEN)
	if (!sharedFxPage_.undo(core::busesLink(), rackFrameNow_, shift_, said, sizeof(said)))
		return false;
	modUndoTaken_ = true;  // the release is ours too
	flash("%s", said);
	return true;
}

bool Instrument::sharedFxEvent(const push::PushEvent& e) {
	if (!sharedFxPage_.open())
		return false;
	using T = push::PushEvent::Type;
	if (e.type == T::LowerButton && e.down) {
		sharedFxPage_.close();  // a tab: the machine's, as ever
		return false;
	}
	if (e.type == T::Encoder && static_cast<int>(e.encoder) < push::kEncoders) {
		char said[core::Guide::kTextLen + 1];
		busStamp_ = undoStampHere();
		sharedFxPage_.turn(core::busesLink(), rackFrameNow_, eventClock_, static_cast<int>(e.encoder), e.delta, shift_, said, sizeof(said));
		if (said[0])
			flash("%s", said);
		return true;
	}
	if (e.type == T::EncoderTouch && static_cast<int>(e.encoder) < push::kEncoders)
		return true;
	return false;
}

bool Instrument::modPagesEvent(const push::PushEvent& e) {
	if (!modPages_.open())
		return false;
	using T = push::PushEvent::Type;
	if (e.type == T::Button && e.button == push::Button::Delete)
		deleteHeld_ = e.down;
	if (e.type == T::LowerButton && e.down) {
		modPages_.close();  // a tab: the machine's, as ever
		return false;
	}
	if (e.type == T::Encoder && static_cast<int>(e.encoder) < push::kEncoders) {
		core::ModIn* m = modGesture();
		char said[core::Guide::kTextLen + 1];
		if (m) {
			InstrumentLinks links(this);  // (corr2 flux F5) MOD:ALL
			modPages_.links = &links;
			if (!m->seenTable)
				m->seenTable = refTable();  // (corrmod) FIND, before anything was modulated
			core::ModKept before, after;  // (corrmod, M2) the Undo of these pages
			before.take(*m);
			modPages_.turn(*m, static_cast<int>(e.encoder), e.delta, shift_, deleteHeld_, said, sizeof(said));
			modPages_.links = nullptr;
			after.take(*m);
			if (!after.same(before)) {
				modUndo_.see(undoStampHere());
				modUndo_.made(modPages_.shown * 64 + modPages_.ampShown * 8 + static_cast<int>(e.encoder), eventClock_, before, core::kModPageNames[modPages_.shown]);
			}
			if (said[0])
				flash("%s", said);
		}
		return true;
	}
	if (e.type == T::EncoderTouch && static_cast<int>(e.encoder) < push::kEncoders)
		return true;
	return false;
}

// (2026-11-14, r2) The common fallback of autoName(): the name the display had
// over the encoder when it turned a setting that is no Rack param.
void Instrument::noteAutoName(int enc) {
	if (enc < 0 || enc >= push::kEncoders)
		return;
	int target = pageTarget(enc);
	if (isRefTarget(target))
		return;  // (corrmod) its table names it
	if (target < 0 || (target < static_cast<int>(paramQuantities.size()) && paramQuantities[target]))
		return;
	int line = devicePage_ > 0 ? 1 : autoNameLine();
	if (line < 0 || line >= 3)
		return;
	const core::Canvas& c = frontCanvas();
	char name[push::kDisplayColumnWidth + 1];
	std::memcpy(name, c.lines[line] + push::displayColumnOffset(enc), push::kDisplayColumnWidth);
	name[push::kDisplayColumnWidth] = 0;
	int n = static_cast<int>(std::strlen(name));
	while (n > 0 && (name[n - 1] == ' ' || name[n - 1] == '*' || name[n - 1] == '~'))
		name[--n] = 0;
	int lead = 0;
	while (name[lead] == ' ')
		lead++;
	if (!name[lead])
		return;
	AutoSeen* slot = nullptr;
	for (AutoSeen& s : autoSeen_)
		if (s.target == target)
			slot = &s;
	if (!slot) {
		slot = &autoSeen_[autoSeenNext_];
		autoSeenNext_ = (autoSeenNext_ + 1) % kAutoSeen;
	}
	slot->target = target;
	std::snprintf(slot->name, sizeof(slot->name), "%s", name + lead);
}

// --- twinned (core/Twin.hpp, 2026-11-03) ------------------------------------------------
int Instrument::twinDevicePage(int t, int sub) const {
	const core::DeviceMap* map = deviceMap();
	if (!map || map->count <= 0 || t < 0 || t >= core::kTwinTabs || sub < 0 || sub >= core::kTwinSubs)
		return 0;
	if (twinDealtFrom_ != map->pages || twinDealtCount_ != map->count) {
		const char* names[64];
		int n = map->count < 64 ? map->count : 64;
		for (int p = 0; p < n; p++)
			names[p] = map->pages[p].name;
		core::twinPagesOf(names, n, twinDealt_, twinDealtSubs_);
		twinDealtFrom_ = map->pages;
		twinDealtCount_ = map->count;
	}
	return sub < twinDealtSubs_[t] ? twinDealt_[t][sub] : 0;
}

int Instrument::twinSubs(int t, char* pageName, int sub, size_t nameSize) const {
	const core::DeviceMap* map = deviceMap();
	int n = 0;
	while (n < core::kTwinSubs && twinDevicePage(t, n) > 0)
		n++;
	if (pageName && nameSize) {
		int pg = twinDevicePage(t, sub);
		const core::DevicePage* p = map && pg > 0 ? map->at(pg) : nullptr;
		std::snprintf(pageName, nameSize, "%s", p ? p->name : "");
	}
	return n;
}

bool Instrument::twinCell(int t, int sub, int enc, core::TwinCell& cell) const {
	cell = core::TwinCell();
	const core::DeviceMap* map = deviceMap();
	int pg = twinDevicePage(t, sub);
	const core::DeviceControl* c = map && pg > 0 ? map->control(pg, enc) : nullptr;
	if (!c)
		return false;
	PageParams pp(const_cast<Instrument*>(this));
	float lo = pp.deviceMin(c->param), hi = pp.deviceMax(c->param), v = pp.deviceGet(c->param);
	cell.on = true;
	std::snprintf(cell.name, sizeof(cell.name), "%s", c->name);
	core::deviceValue(*c, pp, cell.value, push::kDisplayColumnWidth + 1);
	cell.norm = hi > lo ? math::clamp((v - lo) / (hi - lo), 0.f, 1.f) : 0.f;
	if (c->kind == core::DEV_SWITCH)
		cell.positions = static_cast<int16_t>(core::deviceStepCount(c->steps));
	else if (c->kind == core::DEV_NUMBER)
		cell.positions = static_cast<int16_t>(std::lround(hi - lo) + 1);
	return true;
}

void Instrument::twinSet(int t, int sub, int enc, float norm) {
	const core::DeviceMap* map = deviceMap();
	int pg = twinDevicePage(t, sub);
	const core::DeviceControl* c = map && pg > 0 ? map->control(pg, enc) : nullptr;
	if (!c)
		return;
	PageParams pp(this);
	float lo = pp.deviceMin(c->param), hi = pp.deviceMax(c->param);
	float v = lo + (hi - lo) * math::clamp(norm, 0.f, 1.f);
	if (c->kind == core::DEV_SWITCH || c->kind == core::DEV_NUMBER)
		v = std::round(v);
	pp.deviceSet(c->param, v);
}

void Instrument::serviceTwin() {
	if (!twin.watched()) {
		twinCountdown_ = 0;
		return;
	}
	core::TwinAsk a;
	while (twin.asks.pop(a)) {
		freezeThaw(core::FZW_KNOB);  // (freeze, 22/11) the machine next door turned it
		twinSet(core::twinSlotTab(a.slot), core::twinSlotSub(a.slot), core::twinSlotEnc(a.slot), a.norm);
		twinCountdown_ = twinCountdown_ > 32 ? 32 : twinCountdown_;  // shown again soon
	}
	if (--twinCountdown_ > 0)
		return;
	twinCountdown_ = kTwinPublish;
	core::TwinMap& m = twin.back();
	std::snprintf(m.machine, sizeof(m.machine), "%s", pushName());
	for (int t = 0; t < core::kTwinTabs; t++) {
		int n = twinSubs(t);
		m.subs[t] = static_cast<uint8_t>(n < 0 ? 0 : (n > core::kTwinSubs ? core::kTwinSubs : n));
		for (int s = 0; s < core::kTwinSubs; s++) {
			if (s < m.subs[t])
				twinSubs(t, m.page[t][s], s, sizeof(m.page[t][s]));
			else
				m.page[t][s][0] = 0;
			for (int e = 0; e < push::kEncoders; e++) {
				core::TwinCell& c = m.cell[core::twinSlot(t, s, e)];
				if (s >= m.subs[t] || !twinCell(t, s, e, c))
					c = core::TwinCell();
			}
		}
	}
	m.serial = twin.read().serial + 1;
	twin.done();
}

// --- the bank of params (core/ParamBank.hpp, 2026-11-04) ------------------------------
// What a replica's User saves when it says nothing more than its folder: its
// params, by id. The ultimate machines override the four.

// (lot2012 effets2) WIDTH and MONO< of MOD:SOUND in a sound of the bank.
int Instrument::userStageNow() {
	core::ModIn* m = modGesture();
	return m ? ((m->stage.width & 0xFF) | ((m->stage.mono & 0xF) << 8)) : -1;
}
void Instrument::userStageApply(int value) {
	core::ModIn* m = modGesture();
	if (!m || value < 0)
		return;
	m->stage.width = value & 0xFF;
	m->stage.mono = (value >> 8) & 0xF;
}
void Instrument::userStageKeep(int pos, int before) {
	while (nUserStages_ > 0 && userStages_[nUserStages_ - 1].pos >= pos)
		nUserStages_--;  // undone, and loaded over
	const int after = userStageNow();
	if (after == before)
		return;
	if (nUserStages_ == 8) {
		for (int i = 1; i < 8; i++)
			userStages_[i - 1] = userStages_[i];
		nUserStages_--;
	}
	UserStage& k = userStages_[nUserStages_++];
	k.pos = pos;
	k.before = before;
	k.after = after;
}
void Instrument::userStageUndo(int pos, bool redo) {
	for (int i = 0; i < nUserStages_; i++)
		if (userStages_[i].pos == pos + (redo ? 1 : 0))
			userStageApply(redo ? userStages_[i].after : userStages_[i].before);
}

void Instrument::userCapture() {
	paramBank_.capture([this](int id) { return params[id].getValue(); }, [this](int i) { return userExtra(i); });
}

json_t* Instrument::userEncode() {
	const char* folder = userFolder();
	if (!folder)
		return nullptr;
	json_t* list = json_object();
	json_t* extra = json_object();
	if (!paramBank_.encode([list, extra](const char* key, float v, bool x) { json_object_set_new(x ? extra : list, key, json_real(v)); })) {
		json_decref(list);
		json_decref(extra);
		return nullptr;
	}
	json_t* rootJ = json_object();
	json_object_set_new(rootJ, "machine", json_string(folder));
	json_object_set_new(rootJ, "version", json_integer(core::ParamBank::kVersion));
	json_object_set_new(rootJ, "params", list);
	if (json_object_size(extra) > 0)
		json_object_set_new(rootJ, "extra", extra);
	else
		json_decref(extra);
	return rootJ;
}

bool Instrument::userDecode(json_t* rootJ) {
	json_t* machine = json_object_get(rootJ, "machine");
	json_t* list = json_object_get(rootJ, "params");
	if (!core::ParamBank::accepts(json_string_value(machine), userFolder()) || !json_is_object(list))
		return false;
	paramBank_.decodeBegin();
	const char* key;
	json_t* v;
	json_object_foreach(list, key, v) {
		if (json_is_number(v))
			paramBank_.decodeOne(key, json_number_value(v));
	}
	if (json_t* extra = json_object_get(rootJ, "extra")) {
		json_object_foreach(extra, key, v) {
			if (json_is_number(v))
				paramBank_.decodeOne(key, json_number_value(v), true);
		}
	}
	return true;
}

void Instrument::userApply() {
	const char* name = userBank_.name(userIncoming_);
	bool ownUndo = userLoading(name);
	if (!ownUndo)
		paramBank_.keepBefore([this](int id) { return params[id].getValue(); }, [this](int i) { return userExtra(i); });
	paramBank_.apply([this](int id, float v) {
		// Within the param's range, a switch on a position (a file edited by hand).
		if (engine::ParamQuantity* q = id < static_cast<int>(paramQuantities.size()) ? paramQuantities[id] : nullptr) {
			v = math::clamp(v, std::min(q->minValue, q->maxValue), std::max(q->minValue, q->maxValue));
			if (q->snapEnabled)
				v = std::round(v);
		}
		if (params[id].getValue() != v)
			params[id].setValue(v);
	}, [this](int i, float v) { userExtraSet(i, v); });
	userLoaded();
	if (!ownUndo) {
		// Undo is Instrument's until the machine (or the lanes) keeps something newer.
		userUndoSerial_++;
		userUndoStamp_ = undoStamp() + userUndoSerial_;
		userUndo_ = true;
		userUndone_ = false;
		std::snprintf(userUndoName_, sizeof(userUndoName_), "%s", name);
	}
}

void Instrument::nameConfirm() {
	char n[core::UserBank::kNameLen + 1];
	namePage_.name(n, sizeof(n));
	if (!n[0] || !std::strcmp(n, namePage_.from)) {
		namePage_.close();
		flash("%s KEPT", namePage_.from);
		return;
	}
	namePage_.ticket = userBank_.askRename(namePage_.from, n);
	namePage_.waiting = true;
}

void Instrument::serviceUser() {
	const char* folder = userFolder();
	if (!folder)
		return;
	std::string dir = asset::user(std::string("PushRack/user/") + folder);
	userBank_.service(
	    dir,
	    [this](std::string& text) {
		    json_t* j = userEncode();
		    if (!j)
			    return false;
		    const int st = userStageOut_.load(std::memory_order_relaxed);  // (lot2012 effets2)
		    if (st >= 0 && json_is_object(j)) {
			    json_t* o = json_object();
			    json_object_set_new(o, "width", json_integer(st & 0xFF));
			    json_object_set_new(o, "mono", json_integer((st >> 8) & 0xF));
			    json_object_set_new(j, "pushWidth", o);
		    }
		    char* s = json_dumps(j, JSON_INDENT(1));
		    json_decref(j);
		    if (!s)
			    return false;
		    text = s;
		    std::free(s);
		    return true;
	    },
	    [this](const std::string& text) {
		    json_error_t err;
		    json_t* j = json_loads(text.c_str(), 0, &err);
		    if (!j)
			    return false;
		    bool ok = userDecode(j);
		    userStageIn_ = -1;  // (lot2012 effets2) absent: the machine's stay
		    json_t* w = ok ? json_object_get(j, "pushWidth") : nullptr;
		    if (json_is_object(w)) {
			    core::SoundStage d;
			    const int wd = static_cast<int>(json_integer_value(json_object_get(w, "width")));
			    const int mo = static_cast<int>(json_integer_value(json_object_get(w, "mono")));
			    userStageIn_ = (wd >= 0 && wd <= 200 ? wd : d.width) | ((mo >= 0 && mo < core::SoundStage::kMonos ? mo : d.mono) << 8);
		    }
		    json_decref(j);
		    return ok;
	    },
	    // The bank by family (FORÊT's): the others give none, their list stays by name.
	    userTagged() ? std::function<int(const std::string&)>([this](const std::string& text) {
		    json_error_t err;
		    json_t* j = json_loads(text.c_str(), 0, &err);
		    if (!j)
			    return -1;
		    int tag = userTagOf(j);
		    json_decref(j);
		    return tag;
	    })
	                 : std::function<int(const std::string&)>(),
	    userTagged() ? std::function<bool(std::string&, int)>([this](std::string& text, int tag) {
		    json_error_t err;
		    json_t* j = json_loads(text.c_str(), 0, &err);
		    if (!j)
			    return false;
		    bool ok = userRetag(j, tag);
		    char* s = ok ? json_dumps(j, JSON_INDENT(1)) : nullptr;
		    json_decref(j);
		    if (!s)
			    return false;
		    text = s;
		    std::free(s);
		    return true;
	    })
	                 : std::function<bool(std::string&, int)>());
}

// (2026-11-04) Duplicate + Clip, or the Rack menu: the steps of one machine
// into another (core/StepClip.hpp). The clips are members: nothing on the stack,
// nothing allocated.
void Instrument::stepClipDo(int act) {
	// (2026-11-04) Whatever happens below (busy, nothing copied, refused), the
	// Duplicate held for this was no tap of step record: its release writes no TIE.
	stepsAbort();
	char name[12];
	core::clipName(pushName(), name, sizeof(name));
	char why[40] = {};
	if (act == core::CLIP_COPY) {
		stepIn_.clear();
		if (!stepsCopy(stepIn_, why, sizeof(why)) || stepIn_.empty()) {
			flash("COPY: %s", why[0] ? why : "no steps here");
			return;
		}
		if (stepIn_.length > core::StepClip::kMaxSteps)
			stepIn_.length = core::StepClip::kMaxSteps;
		std::snprintf(stepIn_.source, sizeof(stepIn_.source), "%s", name);
		stepIn_.sourceId = id;
		if (!core::stepBoard().put(stepIn_)) {
			flash("COPY: clipboard busy, again");
			return;
		}
		flash("COPIED %s %d steps", name, stepIn_.length);
		return;
	}
	int got = core::stepBoard().takeOr(stepIn_);
	if (got <= 0) {
		flash(got < 0 ? "PASTE: clipboard busy, again" : "PASTE: nothing copied yet");
		return;
	}
	core::fitClip(stepIn_, stepsTarget(), stepFit_);
	if (!stepsPaste(stepFit_, why, sizeof(why))) {
		flash("PASTE: %s", why[0] ? why : "not here");
		return;
	}
	flash("PASTED from %s %d steps", stepIn_.source, stepFit_.length);
}

// (souris) Copy, Paste, Double, Clear pattern of the menus (core/PatternClip.hpp).
void Instrument::patternTake(uint32_t asked) {
	const core::PatternAsk a = core::PatternAsk::of(asked);
	if (a.op == core::PT_NONE || patternCan() == core::PC_NONE)
		return;
	if (a.op != core::PT_COPY)
		freezeThaw(core::FZW_KNOB);
	char said[48] = {};
	const int did = patternDo(a, said, sizeof(said));
	// Copied where the steps are edited: the notes go to the clipboard of the other machines too.
	if (a.op == core::PT_COPY && did == core::PD_EDITED && stepsHas()) {
		char why[40] = {};
		stepIn_.clear();
		if (stepsCopy(stepIn_, why, sizeof(why)) && !stepIn_.empty()) {
			if (stepIn_.length > core::StepClip::kMaxSteps)
				stepIn_.length = core::StepClip::kMaxSteps;
			core::clipName(pushName(), stepIn_.source, sizeof(stepIn_.source));
			stepIn_.sourceId = id;
			core::stepBoard().put(stepIn_);
		}
	}
	if (said[0])
		flash("%s", said);
}

#ifdef PUSHRACK_APP
// --- the window of the application (core/AppLink.hpp) ---------------------------------------
bool Instrument::appHole(int i) const {
	if (browseGap(i))
		return true;
	char id[16] = {}, name[40] = {};
	browseItem(i, id, sizeof(id), name, sizeof(name));
	return id[0] == '?' || name[0] == '?' || !std::strcmp(name, "DICE");
}
int Instrument::appChord(int row, int degree, int* out) const {
	if (stepsTarget().voices < 3)
		return 0;
	const theory::Chord c = theory::buildChord(scale(), root(), degree, theory::kChordRows[row & 3]);
	int n = 0;
	for (; n < c.size && n < core::ClipStep::kNotes; n++)
		out[n] = c.pitches[n];
	return n;
}
void Instrument::appTake() {
	using L = core::AppLink;
	uint32_t w = app.want.exchange(0, std::memory_order_acq_rel);
	if (w & (L::W_AGAIN | L::W_AGAIN_ONE)) {
		tempOpen();
		freezeThaw(core::FZW_SCENE);
		if (w & L::W_AGAIN) appStartAgain();
		else appStartOne();
		macroRx_.rebase();
	}
	if (w & L::W_TRACK)
		appTrackPick(app.trackTo.load(std::memory_order_relaxed));
	if ((w & L::W_LATCH) && latchShown())
		latchOff();
	if ((w & L::W_SEQON) && appSeqOff()) {
		freezeThaw(core::FZW_SCENE);
		appSeqOn();
	}
	else if ((w & L::W_SEQOFF) && !appSeqOff())
		appSeqRest();
	if (w & L::W_HUSH) {
		onHush();
		flash("SILENCE: notes let go, tails cut");
	}
	if (w & L::W_SCENE) {  // before the scene is asked: it never plays half made
		L::SceneCommand cmd;
		if (app.scenes.pop(cmd)) {
			app.ask(L::W_SCENE);  // one per sample, so the launcher consumes each request
			const int from = cmd.from, to = cmd.to;
			if (to >= 0 && to < patterns.count.load(std::memory_order_relaxed) && from != to) {
				tempOpen();
				if (from < 0) {
					if (to != currentPattern() && !(usedPatterns() & (1u << to)))
						appSceneBlank(to);
				}
				else if (from == currentPattern() && rackCopyHas()) {
					freezeThaw(core::FZW_SCENE);
					rackCopyScene(to);  // as it plays, what was just written too
				}
				else if (rackCopyFromHas())
					rackCopySceneFrom(from, to);
				if (cmd.go)
					patterns.ask(to, !cmd.now && running(), cmd.now);
			}
		}
	}
	if (w & L::W_GO) {
		const int by = app.go.exchange(0, std::memory_order_acq_rel), to = app.goTo.exchange(-1, std::memory_order_acq_rel);
		const int n = browseCount();
		int i = to;
		if (by && n > 0) {
			i = browseCurrent();
			if (i < 0 || i >= n)
				i = by > 0 ? -1 : n;
			for (int left = by < 0 ? -by : by; left > 0; left--)
				for (int k = 0; k < n; k++) {
					i = (i + (by > 0 ? 1 : n - 1) + (i < 0 ? n : 0)) % n;
					if (!appHole(i))
						break;
				}
		}
		if (i >= 0 && i < n) {
			freezeThaw(core::FZW_KNOB);
			tempOpen();
			browseLoad(i);
		}
	}
	w &= L::W_STEPS | L::W_SOUND | L::W_LIST | L::W_EDIT | L::W_PASTE | L::W_BEAT;
	if (!w)
		return;
	if (!app.lock()) {
		app.ask(w);  // the window reads: at the next sample
		return;
	}
	if ((w & L::W_EDIT) && stepsHas()) {
		freezeThaw(core::FZW_KNOB);
		app.edit.edit = true;
		char why[40] = {};
		if (!stepsPaste(app.edit, why, sizeof(why)))
			flash("%s", why[0] ? why : "not here");
	}
	if ((w & (L::W_PASTE | L::W_BEAT)) && app.pasteAsk != app.took.serial) {  // the notes of a piece (CONFLUENCE)
		freezeThaw(core::FZW_KNOB);
		L::Took& t = app.took;
		t = L::Took();
		t.serial = app.pasteAsk;
		const char* from = app.pasteBeat ? app.beat[0].source : app.edit.source;
		if (app.pasteBeat) {
			t.done = stepsBeat(app.beat, t.why, sizeof(t.why));
			t.length = app.beat[0].length;
		}
		else if (stepsHas()) {
			app.edit.edit = false;
			core::fitClip(app.edit, stepsTarget(), stepFit_);
			t.done = stepsPaste(stepFit_, t.why, sizeof(t.why));
			t.length = stepFit_.length;
		}
		if (t.done)
			flash("PASTED from %s %d steps", from, t.length);
		else
			flash("PASTE: %s", t.why[0] ? t.why : "not here");
	}
	if (w & L::W_STEPS) {
		app.steps.clear();
		app.steps.edit = true;
		app.why[0] = 0;
		app.has = stepsHas() && stepsCopy(app.steps, app.why, sizeof(app.why)) && app.steps.length > 0;
		app.target = stepsTarget();
		app.playing = running() ? appPlaying() : -1;
		app.root = theory::floorMod(root(), 12);
		uint16_t m = 0;
		const theory::Scale& s = scale();
		for (int k = 0; k < s.size; k++)
			m = static_cast<uint16_t>(m | 1u << ((app.root + s.semis[k]) % 12));
		app.scale = m ? m : 0xFFF;
		for (int r = 0; r < L::kPiles; r++) {
			for (L::Pile& p : app.pile[r])
				p.n = 0;
			for (int k = 0; k < s.size; k++) {
				int notes[core::ClipStep::kNotes], low = 1 << 20;
				const int n = appChord(r, k, notes);
				for (int i = 0; i < n; i++)
					low = notes[i] < low ? notes[i] : low;
				L::Pile& p = app.pile[r][(app.root + s.semis[k]) % 12];
				for (int i = 0; i < n; i++)
					if (notes[i] - low < 60)
						p.up[p.n++] = static_cast<int8_t>(notes[i] - low);
			}
		}
		core::HarmonyFrame f;
		app.chord = core::HarmonyBus::get().read(rackFrameNow_, f) && f.chord ? f.mask : 0;
		app.tracks = appTracks();
		app.track = appTrack();
		appTrackName(app.track, app.trackName, sizeof(app.trackName));
		app.stepsSerial++;
	}
	auto item = [this](int i, char* id, size_t idSize, char* name, size_t nameSize) {
		id[0] = name[0] = 0;
		browseItem(i, id, idSize, name, nameSize);
	};
	if (w & L::W_SOUND) {
		app.latch = latchShown();
		app.count = browseCount();
		app.current = app.count > 0 ? browseCurrent() : -1;
		std::snprintf(app.what, sizeof(app.what), "%s", browseWhat());
		app.name[0] = 0;
		if (app.current >= 0 && app.current < app.count) {
			char id[12], name[24];
			item(app.current, id, sizeof(id), name, sizeof(name));
			std::snprintf(app.name, sizeof(app.name), name[0] ? "%s  %s" : "%s", id, name);
		}
		app.soundSerial++;
	}
	if (w & L::W_LIST) {
		const int n = browseCount(), from = app.listFrom.load(std::memory_order_relaxed);
		app.listAt = from;
		app.listN = 0;
		for (int i = from; i >= 0 && i < n && app.listN < L::kList; i++) {
			L::Item& x = app.list[app.listN++];
			item(i, x.id, sizeof(x.id), x.name, sizeof(x.name));
			x.hole = appHole(i);
		}
		browsePageName(from / core::Browse::kPage, app.page, sizeof(app.page));
		app.listSerial++;
	}
	app.unlock();
}
#endif

// --- MOD by gesture (2026-11-05) ----------------------------------------------------------
// Add Track = MOD. Held + an encoder that turns a setting = that setting
// modulated by the machine's LFO (the amount = how far it is turned, both
// ways); a pad held as well = by the pressure of the pads; Delete held as
// well = removed; Shift + MOD = the LFO page (MOD tab, sub-page 1). The turn
// itself reaches the machine as ever: its LEARN path (core::ModIn::learnWants
// / learnTurn) takes it while the gesture is on (ModIn::learning = kGestureLfo
// / kGesturePress). The pads pressed while MOD is held are this class's: they
// choose the pressure and play nothing (nor do their release and pressure).
void Instrument::modGestureEvent(const push::PushEvent& e, bool& taken) {
	using T = push::PushEvent::Type;
	taken = false;
	if (e.type == T::Button && e.button == push::Button::Delete)
		deleteHeld_ = e.down;
	core::ModIn* m = modGesture();
	// The pressure of the pads, for the routes of PRESS (every pad, MOD or not).
	if (m && (e.type == T::PadDown || e.type == T::PadUp || e.type == T::PadPressure || e.type == T::ChannelPressure)) {
		static_assert(push::kPadRows * push::kPadCols <= 64, "a bit a pad");
		if (e.type == T::ChannelPressure)
			m->pressNow = static_cast<float>(e.value) / 127.f;
		else if (e.row < push::kPadRows && e.col < push::kPadCols) {
			int i = e.row * push::kPadCols + e.col;
			padPress_[i] = e.type == T::PadPressure ? e.value : 0;
			uint8_t top = 0;
			for (uint8_t p : padPress_)
				top = p > top ? p : top;
			m->pressNow = static_cast<float>(top) / 127.f;
		}
	}
	if (e.type == T::Button && e.button == push::Button::AddTrack) {
		taken = true;
		if (!m) {
			if (e.down)
				flash("MOD: %s has no LFO to route", pushName());
			return;
		}
		if (e.down && shift_) {
			const core::TabSet* tabs = deviceTabs();
			if (tabs && tabs->active(core::TAB_MOD) && ownDevicePages() > 0) {
				ownDevicePage(tabs->page(core::TAB_MOD, 0));
				// (lot 0812C, gestes, E5) the page it opens, by its name (not every
				// machine has an LFO there: ECORCE ENERGY, LUCIOLE CV IN)
				char nm[16];
				if (core::subPageName(subPageNames(core::TAB_MOD), 0, tabs->pages[core::TAB_MOD], nm, sizeof(nm)))
					flash("MOD 1: %s", nm);
				else
					flash("MOD: its first page");
			}
			else
				flash("MOD: %s has no MOD tab", pushName());
			return;
		}
		if (e.down) {
			modHeld_ = true;
			modPads_ = 0;
			holdSerial_++;
			armCandidate_ = -1;
			modSlot_ = -1;
			m->gestureHold(true);
			if (armedSource_ >= 0) {  // (corrmod) MOD again = the source armed let go
				armedSource_ = -1;
				flash("MOD: source let go");
			}
			else
				flash("%s", core::kModGesturePadsHint);  // (2026-11-14, r2) the pads of the top row
		}
		else if (modHeld_) {
			modHeld_ = false;
			m->gestureHold(false);
			if (armCandidate_ >= 0) {  // (corrmod, M9) a source chosen, nothing turned: it waits for an encoder
				armedSource_ = armCandidate_;
				armedLeft_ = 30.f;
				armedRun_ = -1;
				flash("%s: turn a control  MOD = off", core::kModSourceNamesEvery[armedSource_]);
			}
			armCandidate_ = -1;
		}
		return;
	}
	bool pad = e.type == T::PadDown || e.type == T::PadUp || e.type == T::PadPressure;
	uint64_t bit = pad && e.row < push::kPadRows && e.col < push::kPadCols ? uint64_t(1) << (e.row * push::kPadCols + e.col) : 0;
	if (!modHeld_ || !m) {
		// A pad pressed while MOD was held, let go after: its release is ours too.
		if (bit && (modPads_ & bit)) {
			taken = true;
			if (e.type == T::PadUp)
				modPads_ &= ~bit;
		}
		return;
	}
	if (!m->gesture()) {  // the machine ended it (a page closed...): held again = on
		m->gestureHold(true);
		if (modSlot_ >= 0)
			m->learning = modSlot_;
	}
	if (e.type == T::Encoder) {
		m->gestureDelta = e.delta;
		m->gestureFine = shift_;
		m->gestureDelete = deleteHeld_;
		armCandidate_ = -2;           // (corrmod) turned in this hold: nothing to arm
		guide_.flash = core::Guide::Flash::None;  // (corrmod, M5) the hint leaves the amount its place
		return;  // the machine's LEARN path takes the turn
	}
	if (!bit)
		return;
	taken = true;
	if (e.type == T::PadDown) {
		modPads_ |= bit;
		// (2026-11-12, final) pad 7 / 8 of the top row: the rack LFO / the kick
		// (core/RackMod.hpp); any other pad: the pressure, as before.
		m->gesturePadAt(e.row, e.col, true);
		modSlot_ = m->learning;
		if (armCandidate_ != -2)
			armCandidate_ = m->gestureSource();
		if (m->gestureSource() == core::MSRC_RACK_LFO)
			flash("MOD+pad 7: turn = RACK LFO amount");
		else if (m->gestureSource() == core::MSRC_KICK)
			flash("MOD+pad 8: turn = KICK amount");
		else if (core::noteSource(m->gestureSource()))  // (parnote) row 5
			flash("MOD+%s: each note its own", core::kModSourceNamesEvery[m->gestureSource()]);
		else if (core::ModIn::padSourceBelow(e.row, e.col) >= 0)  // (lot1512 sounddesign) rows 6-7
			flash("MOD+%s: turn = amount", core::kModSourceNamesEvery[m->gestureSource()]);
		else if (core::commonSource(m->gestureSource()))  // (2026-11-14, r2) pads 1-6 of the top row
			flash("MOD+pad %d: turn = %s amount", e.col + 1, core::kModSourceNamesEvery[m->gestureSource()]);
		else
			flash("MOD+pad: turn = PRESSURE amount");
	}
	else if (e.type == T::PadUp)
		modPads_ &= ~bit;  // (corrmod) the source tapped last stays the encoders' until MOD is let go
}

// --- (corrmod, 24/12) MOD: the Undo of its pages, a source armed, refusals, the finger ------
/// Undo (Shift: again) of the pages of MOD and of the links no machine keeps,
/// in the order of the gestures (core/ModKeep.hpp).
bool Instrument::modUndoEvent(const push::PushEvent& e, bool lanesOurs) {
	if (e.type != push::PushEvent::Type::Button || e.button != push::Button::Undo)
		return false;
	if (!e.down) {
		const bool ours = modUndoTaken_;
		modUndoTaken_ = false;
		return ours;
	}
	core::ModIn* m = modGesture();
	if (!m || browse_.open || namePage_.open)
		return false;
	modUndo_.see(undoStampHere());
	if (lanesOurs)  // PlayWrite's is the one this press gives back or makes again
		return false;
	const char* what = shift_ ? modUndo_.again(*m) : modUndo_.back(*m);
	if (!what)
		return false;
	flash("%s: %s", shift_ ? "REDO" : "UNDO", what);
	play_.place.pressed(shift_);  // (corrjeu) one gesture back: PlayWrite's under it come next
	modUndoTaken_ = true;
	return true;
}

/// A LEARN open while a page of the rack (MOD's common pages, CORE BUSES) has the
/// encoders: before, the turn moved the page's setting and nothing was learnt.
bool Instrument::learnOnPage(const push::PushEvent& e) {
	if (e.type != push::PushEvent::Type::Encoder || e.delta == 0 || static_cast<int>(e.encoder) >= push::kEncoders)
		return false;
	if (macroLearnEvent(e))  // a rack macro, the XL: a setting of MOD's pages is taken
		return true;
	const int seve = core::RackMod::get().seveLearning();
	if (seve >= 0 && seve < core::kSeveSources && modGesture()) {
		flash("SEVE %d: no target on this page", seve + 1);
		return true;
	}
	const core::ModIn* m = modGesture();
	const core::Live* live = liveAssigns();
	if ((m && m->learning >= 0 && m->learning < core::kModSlots) || (live && live->learning >= 0)) {
		flash("LEARN: no target on this page");
		return true;
	}
	return false;
}

/// The source armed (MOD + its pad, all let go) and an encoder turned: this turn is
/// the gesture's, as if MOD and the pad were held; one Undo for a run of turns.
void Instrument::armEvent(const push::PushEvent& e) {
	using T = push::PushEvent::Type;
	if ((e.type == T::PadDown || e.type == T::PadUp) && e.row < push::kPadRows && e.col < push::kPadCols && !modHeld_) {
		const uint64_t bit = uint64_t(1) << (e.row * push::kPadCols + e.col);
		if (!(modPads_ & bit))
			padDown_ = e.type == T::PadDown ? padDown_ | bit : padDown_ & ~bit;
	}
	else if (e.type == T::PadUp && e.row < push::kPadRows && e.col < push::kPadCols)
		padDown_ &= ~(uint64_t(1) << (e.row * push::kPadCols + e.col));
	if (e.type == T::Button && e.button == push::Button::Note && e.down)
		learnClose();  // (corrmod, M12)
	if (armedSource_ < 0)
		return;
	if (e.type == T::Button && e.button == push::Button::Note && e.down) {
		armedSource_ = -1;
		return;
	}
	core::ModIn* m = modGesture();
	const core::Live* live = liveAssigns();
	const int seve = core::RackMod::get().seveLearning();
	if (e.type != T::Encoder || e.delta == 0 || static_cast<int>(e.encoder) >= push::kEncoders || !m || modHeld_ || m->learning >= 0 || padDown_ || seve >= 0
	    || (live && live->learning >= 0) || core::MacroBus::get().learning.load(std::memory_order_relaxed) >= 0 || browse_.open || namePage_.open
	    || sharedFxPage_.open() || (modPages_.open() && modPages_.shown != core::MP_MACRO))
		return;
	const int enc = static_cast<int>(e.encoder);
	const bool run = enc == armedRun_ && eventClock_ - armedRunAt_ < core::ModUndo::kRunSeconds;
	if (!run)
		holdSerial_++;
	m->gestureHold(true);
	m->learning = core::kGestureLfo + armedSource_;
	m->gestureKept = run;
	m->gestureDelta = e.delta;
	m->gestureFine = shift_;
	m->gestureDelete = deleteHeld_;
	armedNow_ = true;
	armedRun_ = enc;
	armedRunAt_ = eventClock_;
	guide_.flash = core::Guide::Flash::None;  // the amount takes the line
	armedLeft_ = 3.f;  // the hand goes on, or the source is let go
}
void Instrument::armEnd() {
	if (!armedNow_)
		return;
	armedNow_ = false;
	if (core::ModIn* m = modGesture())
		m->gestureHold(false);
}
/// 60 times a second: the time it waits, its name on line 1, its button.
void Instrument::armDraw(core::Canvas& c) {
	if (refusal_.late >= 0) {
		if (std::fabs(targetRead(refusal_.late) - refusal_.was) > 1e-6f)
			targetWrite(refusal_.late, refusal_.was);
		if (--refusal_.frames <= 0)
			refusal_.late = -1;
	}
	if (armedSource_ < 0)
		return;
	armedLeft_ -= 1.f / 60.f;
	if (armedLeft_ <= 0.f || !focused.load(std::memory_order_relaxed)) {  // another machine: let go, and no longer said
		armedSource_ = -1;
		if (guide_.saying() && std::strstr(guide_.text, "turn a control  MOD = off"))
			guide_.flash = core::Guide::Flash::None;
		return;
	}
	c.setButton(push::Button::AddTrack, push::Led::Blink);
	if (guide_.saying() || armedRun_ >= 0)  // turned: the line says the link and its amount
		return;
	char b[push::kDisplayBlockWidth + 1];
	std::snprintf(b, sizeof(b), "ARMED %s", core::kModSourceNamesEvery[armedSource_]);
	c.setBlock(0, 3, b);
}

/// (corrmod, M12) The LEARN open: 0-5 a slot of MOD, 100 + n a LIVE encoder, -1 none.
int Instrument::learnNow() {
	if (const core::ModIn* m = modGesture())
		if (m->learning >= 0 && m->learning < core::kModSlots)
			return m->learning;
	if (const core::Live* live = liveAssigns())
		if (live->learning >= 0)
			return 100 + live->learning;
	return -1;
}
void Instrument::learnClose() {
	const int l = learnNow();
	if (l < 0)
		return;
	char n[16];
	if (l >= 100) {
		liveAssigns()->learning = -1;
		std::snprintf(n, sizeof(n), "LIVE %d", l - 99);
	}
	else {
		modGesture()->learning = -1;
		core::ModIn::slotName(l, n, sizeof(n));
	}
	learnOpen_ = -1;
	flash("%s: LEARN closed", n);
}
/// 60 times a second.
void Instrument::learnWatch(core::Canvas& c) {
	const int seve = core::RackMod::get().seveLearning();
	const bool front = focused.load(std::memory_order_relaxed);
	if (seve < 0 && seveSeen_ >= 0 && front)
		flash("SEVE %d: LEARN closed", seveSeen_ + 1);
	seveSeen_ = seve;
	const int l = learnNow();
	if (l != learnOpen_) {
		learnOpen_ = l;
		learnLeft_ = kLearnSeconds;
		learnFocus_ = false;
	}
	if (l >= 0) {
		learnLeft_ -= 1.f / 60.f;
		if (learnLeft_ <= 0.f || (learnFocus_ && !front)) {
			learnClose();
			return;
		}
		learnFocus_ = learnFocus_ || front;
	}
	if ((l < 0 && seve < 0) || !(modPages_.open() || sharedFxPage_.open()) || guide_.saying())
		return;
	char b[push::kDisplayBlockWidth + 1], n[12];  // a page of the rack is over the machine's own line
	if (l >= 0 && l < 100)
		core::ModIn::slotName(l, n, sizeof(n));
	else
		std::snprintf(n, sizeof(n), l >= 100 ? "LIVE %d" : "SEVE %d", l >= 100 ? l - 99 : seve + 1);
	std::snprintf(b, sizeof(b), "LEARN %s", n);
	c.setBlock(0, 3, b);
}

/// The word of the display over encoder `enc` on line `line`, its marks and spaces off.
void Instrument::columnName(int line, int enc, char* out, size_t size) const {
	out[0] = 0;
	if (line < 0 || line >= 4 || enc < 0 || enc >= push::kEncoders)
		return;
	char b[push::kDisplayColumnWidth + 1];
	std::memcpy(b, frontCanvas().lines[line] + push::displayColumnOffset(enc), push::kDisplayColumnWidth);
	b[push::kDisplayColumnWidth] = 0;
	int n = static_cast<int>(std::strlen(b)), k = 0;
	while (n > 0 && (b[n - 1] == ' ' || b[n - 1] == '*' || b[n - 1] == '~'))
		b[--n] = 0;
	while (b[k] == ' ')
		k++;
	std::snprintf(out, size, "%s", b + k);
}

/// (M8) A choice, an action, an empty place: MOD takes none of them. Before, the turn
/// moved the choice (an engine, an effect) or did nothing, with no word.
bool Instrument::modRefuses(int enc) {
	core::ModIn* m = modGesture();
	if (!m || enc < 0 || enc >= push::kEncoders || padDown_ || modPassUnder(enc))
		return false;
	char name[push::kDisplayColumnWidth + 1];
	columnName(devicePage_ > 0 ? 1 : autoNameLine(), enc, name, sizeof(name));
	const int target = pageTarget(enc);
	if (target < 0) {
		const core::ModTable* t = refTable();
		if (t && t->findRef(modRefUnder(enc)) >= 0)
			return false;
		flash("%s: no MOD here", name[0] ? name : "MOD");
		return true;
	}
	refusal_.target = target;
	if (refusal_.late != target)  // (a run of turns: the value before the first one)
		refusal_.was = targetRead(target);
	refusal_.late = -1;
	refusal_.turns = m->gestureTurns;
	std::snprintf(refusal_.name, sizeof(refusal_.name), "%s", name);
	return false;
}
/// ... and one the machine did not take: put back where it was.
void Instrument::modRefusalAfter() {
	const int target = refusal_.target;
	refusal_.target = -1;
	core::ModIn* m = modGesture();
	if (target < 0 || !m || m->gestureTurns != refusal_.turns)
		return;
	if (std::fabs(targetRead(target) - refusal_.was) > 1e-6f)
		targetWrite(target, refusal_.was);
	refusal_.late = target;
	refusal_.frames = 4;
	flash("%s: no MOD here", refusal_.name[0] ? refusal_.name : "MOD");
}

/// (M10) A finger on a setting something moves ('~' before its value): what, and how
/// much. The machine's own LEARN path says which setting it is (core::ModIn::probing).
void Instrument::modTouch(const push::PushEvent& e) {
	if (e.type != push::PushEvent::Type::EncoderTouch || !e.down)
		return;
	const int enc = static_cast<int>(e.encoder);
	core::ModIn* m = modGesture();
	const core::Live* live = liveAssigns();
	if (!m || enc >= push::kEncoders || m->learning >= 0 || shift_ || deleteHeld_ || padDown_ || modPages_.open() || browse_.open
	    || (live && live->learning >= 0) || !(m->any() || m->anyRoute()))
		return;
	if (const core::ModTable* t = refTable()) {  // the machine says which entry it is
		const int i = t->findRef(modRefUnder(enc));
		if (i >= 0) {
			char text[64];
			if (m->movedByText(*t, i, text, sizeof(text)) > 0)
				flash("%.34s", text);
			return;
		}
	}
	const int at = push::displayColumnOffset(enc);
	bool moved = false;
	for (int l = 1; l < 4 && !moved; l++)
		for (int k = 0; k < push::kDisplayColumnWidth && !moved; k++)
			moved = frontCanvas().lines[l][at + k] == '~';
	if (!moved)
		return;
	const int target = pageTarget(enc);
	const float was = target >= 0 ? targetRead(target) : 0.f;
	push::PushEvent turn = e;
	turn.type = push::PushEvent::Type::Encoder;
	turn.delta = 1;
	turn.down = false;
	m->gestureHold(true);
	m->gestureDelta = 0;
	m->probing = true;
	m->probeTable = nullptr;
	m->probeIndex = -1;
	onPushEvent(turn);
	m->probing = false;
	m->gestureHold(false);
	if (m->probeIndex < 0 || !m->probeTable) {
		if (target >= 0 && std::fabs(targetRead(target) - was) > 1e-6f)
			targetWrite(target, was);
		return;
	}
	char text[64];
	if (m->movedByText(*m->probeTable, m->probeIndex, text, sizeof(text)) > 0)
		flash("%.34s", text);
}

// --- (v3 SEVE) SEVE's LEARN (machines/seve/, core/RackMod.hpp) -----------------------------
void Instrument::seveLearnEvent(const push::PushEvent& e) {
	core::ModIn* m = modGesture();
	if (!m || modHeld_)
		return;
	int seve = core::RackMod::get().seveLearning();
	if (seve < 0 || seve >= core::kSeveSources) {
		if (seveGesture_) {
			m->gestureHold(false);
			seveGesture_ = false;
		}
		return;
	}
	if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Delete)
		deleteHeld_ = e.down;
	if (e.type != push::PushEvent::Type::Encoder || e.delta == 0)
		return;
	if (!seveGesture_ || !m->gesture()) {
		m->gestureHold(true);  // one Undo entry for the turns of this LEARN
		seveGesture_ = true;
	}
	core::RackMod::get().seveTurns.fetch_add(1, std::memory_order_relaxed);  // (corrmod, M12)
	m->learning = core::kGestureLfo + core::seveSource(seve);
	m->gestureDelta = e.delta;
	m->gestureFine = shift_;
	m->gestureDelete = deleteHeld_;
	// the machine's LEARN path takes the turn (its value does not move)
}

bool Instrument::seveParamLearn(const push::PushEvent& e) {
	if (e.type != push::PushEvent::Type::Encoder || e.delta == 0 || modGesture())
		return false;
	core::RackMod& rm = core::RackMod::get();
	int seve = rm.seveLearning();
	if (seve < 0 || seve >= core::kSeveSources || devicePage_ <= 0)
		return false;
	int enc = static_cast<int>(e.encoder);
	if (enc < 0 || enc >= push::kEncoders)
		return false;
	int target = pageTarget(enc);
	if (target < 0)
		return false;
	core::SeveLearnTurn t;
	t.module = id;
	t.param = target;
	t.source = seve;
	t.delta = e.delta;
	t.fine = shift_;
	t.remove = deleteHeld_;
	core::SeveLearnBus::get().post(t);
	rm.seveTurns.fetch_add(1, std::memory_order_relaxed);  // (corrmod, M12)
	char name[32];
	autoName(target, name, sizeof(name));
	flash("SEVE %d > %s %s", seve + 1, pushName(), name);
	return true;
}

// --- FREEZE (core/MachineFreeze.hpp, 22/11) ----------------------------------------------

namespace {
int freezeWhat_ = -1;  // which param / port moved last (the measures' hook's log only)
}

// (lot 0812I, gestes2) The map of the buttons, Select held alone a second:
// line 1 what every machine has (BOUNCE, PAGE MUTATE), lines 2-4 its own.
void Instrument::selectMapDraw(core::Canvas& cv) {
	const core::ButtonMapEntry* m = core::buttonMapLines(buttonMapName());
	if (!m)
		return;  // none written: the Select legend stays
	char title[push::kDisplayWidth + 1];
	std::snprintf(title, sizeof(title), "%.10s BUTTONS%s%s", pushName(), freezeOk_ ? "  SEL+REC 1s=BOUNCE" : "",
	              pageDiceAllowed() ? "  DUP+NEW=PAGE MUTATE" : "");
	cv.setLine(0, title);
	cv.setLine(1, m->line[0]);
	cv.setLine(2, m->line[1]);
	cv.setBottom(m->line[2]);
}

// (lot 0812I, gestes2) Select held alone a second = the map of the buttons;
// any other press (a button, a pad, an encoder turned) gives the legend back.
void Instrument::selectMapEvent(const push::PushEvent& e) {
	using T = push::PushEvent::Type;
	if (e.type == T::Button && e.button == push::Button::Select)
		selectMap_.select(e.down);
	else if ((e.down && e.type != T::EncoderTouch) || (e.type == T::Encoder && e.delta != 0) || e.type == T::PadDown)
		selectMap_.other();
}

bool Instrument::freezeEvent(const push::PushEvent& e) {
	using T = push::PushEvent::Type;
	// (lot 0812I, gestes2) Select + Record held one second (core/SelectHelp.hpp):
	// a quick press while reading the help changes nothing. Taken on every
	// machine (one without a tape says so) so that Select + Record never records.
	if (e.type == T::Button && e.button == push::Button::Select) {
		if (bounce_.onSelect(e.down) == core::BounceHold::TOO_SHORT)
			flash("BOUNCE: hold Select+Record 1 s");
		// not taken: Select is everybody's
	}
	if (e.type == T::Button && e.button == push::Button::Record) {
		int r = bounce_.onRecord(e.down);
		if (r == core::BounceHold::STARTED) {
			if (!freezeOk_) {
				bounce_.left = 0.f;
				flash("BOUNCE: none on %s", pushName());
			}
			else
				flash(freeze_.active() ? "BOUNCE: hold 1 s = live again" : "BOUNCE: hold 1 s");
			return true;
		}
		if (r == core::BounceHold::TOO_SHORT) {
			flash("BOUNCE: hold Select+Record 1 s");
			return true;
		}
		if (r == core::BounceHold::TAKEN)
			return true;
	}
	if (freezeOk_ && freeze_.active())
		if (int why = core::freezeEventWhy(e))
			if (e.type != T::Strip || stripTurns(e.strip))
				freezeThaw(why);
	return false;
}

void Instrument::freezeToggle() {
	if (!freezeOk_) {
		flash("BOUNCE: none on %s", pushName());
		return;
	}
	if (freeze_.active()) {
		freezeThaw(core::FZW_HAND);
		return;
	}
	// (v6, F1 / F2) What the tape cannot keep: a route on a living source of
	// the rack, LIANE's hits, a SEVE target (it played a frozen loop of the
	// modulation, or thawed at once without saying why).
	int live = freezeLiveWhy();
	if (live != core::FZW_NONE) {
		flash("BOUNCE: no, %s", core::freezeWhyText(live));
		return;
	}
	const core::Transport& t = transport();
	int extra = freezeTaps();
	for (size_t o = 0; o < outputs.size(); o++)
		if (outputs[o].isConnected())
			extra += std::max(1, std::min(outputs[o].getChannels(), kFreezeChannels));
	// (lot0212) The loop holds the modulations on the tempo too (the machine's
	// LFOs, the routes on LFO 2 / 3): none, the pattern's length as before.
	core::FreezeMods mods;
	freezeMods(mods);
	if (core::ModIn* m = modGesture())
		m->freezeLfos(mods);
	const int64_t seq = freezeLoopTicks();
	const int64_t want = core::freezeLoopWith(seq, mods);
	const float bpm = t.bpm.load(std::memory_order_relaxed);
	const bool running = t.running.load(std::memory_order_relaxed);
	int r = freeze_.ask(want, freezeSr_, bpm, running, extra);
	if (r == core::FZW_TOO_LONG && want != seq)
		r = freeze_.ask(seq, freezeSr_, bpm, running, extra);  // too slow for the whole loop: the pattern's, said cut
	if (r != core::FZW_NONE) {
		flash("BOUNCE: %s", core::freezeWhyText(r));
		return;
	}
	freezeTake();
	char said[96];
	core::freezeAskText(said, sizeof(said), freeze_.bars, want, mods.free);
	flash("%s", said);
}

int Instrument::freezeLiveWhy() {
	if (freezeHearsOthers())
		return core::FZW_FM;
	if (core::ModIn* m = modGesture())
		for (int r = 0; r < core::kModRoutes; r++) {
			if (!m->routeActive(r))
				continue;
			int s = m->a.route[r].source;
			if (core::rackSource(s) || (s >= core::MSRC_OTHER1 && s < core::MSRC_OTHER2) || s >= core::MSRC_OTHER2)
				return core::FZW_LIVE;
		}
	if (rackMachine_ == 0 || rackMachine_ == 4) {  // FORET, ROSEE: LIANE's hits
		bool liane = false;
		core::Registry::get().forEach([&](Instrument* inst) {
			const char* n = inst->pushName();
			liane |= n && std::strcmp(n, "Liane") == 0;
		});
		if (liane)
			return core::FZW_LIVE;
	}
	if (APP && APP->engine)
		for (size_t i = 0; i < params.size(); i++)
			if (engine::ParamHandle* h = APP->engine->getParamHandle(id, static_cast<int>(i)))
				if (h->color.r > 0.9f && std::fabs(h->color.g - 0x9A / 255.f) < 0.01f && std::fabs(h->color.b - 0xD0 / 255.f) < 0.01f)
					return core::FZW_SEVE;  // SEVE's pink (instruments/Seve.cpp)
	return core::FZW_NONE;
}

void Instrument::freezeThaw(int why) {
	if (!freezeOk_ || !freeze_.active())
		return;
	int was = freeze_.state;
	freeze_.thaw(why);
	if (was == core::FZ_PLAY)
		freeze_.fadeG_ = 0.f;  // (corrlis) thawed from inside a machine's sample: that sample is the tape's still (a click)
	// (lot 0812C live) the tempo moved under a frozen machine: frozen again
	// when it stands still; any other reason: it stays live, as before.
	freezeTempoBack_ = why == core::FZW_TEMPO && (was == core::FZ_PLAY || was == core::FZ_FADE);
	freezeTempoSeen_ = transport().bpm.load(std::memory_order_relaxed);
	freezeTempoStill_ = 0.f;
	if (was == core::FZ_PLAY && freezeTempoBack_)
		flash("LIVE: tempo, bounces again after");
	else if (was == core::FZ_PLAY)
		flash("LIVE AGAIN: %s", core::freezeWhyText(why));
	else if (was != core::FZ_FADE)
		flash("BOUNCE cancelled: %s", core::freezeWhyText(why));
}

void Instrument::freezeNotes(bool took, const core::NoteFrame& f) {
	if (!freeze_.active())
		return;
	core::NoteFrame now;
	if (took)
		now = f;
	if (!freezeNoteHas_) {
		freezeNote_ = now;
		freezeNoteHas_ = true;
		return;
	}
	bool same = now.channels == freezeNote_.channels;
	for (int c = 0; same && c < now.channels && c < core::kLinkVoices; c++)
		same = now.pitch[c] == freezeNote_.pitch[c] && now.gate[c] == freezeNote_.gate[c] && now.vel[c] == freezeNote_.vel[c] &&
		       now.serial[c] == freezeNote_.serial[c];
	if (!same)
		freezeThaw(core::FZW_NOTES);
}

// (lot2012 rack) GROOVE (core/Groove.hpp): Core's word for this machine, by
// its cell of the Registry, every 256 samples; none without a Core.
void Instrument::grooveLook() {
	if (grooveCount_++ % 256u != 0)
		return;
	core::Registry& reg = core::Registry::get();
	if (grooveCell_ < 0 || grooveCount_ % 4096u == 1) {
		const core::Registry::Ref r = reg.refOf(this);
		grooveCell_ = r ? static_cast<int>(r & 0xFFu) - 1 : -1;
	}
	uint32_t g = 0;
	if (grooveCell_ >= 0 && grooveCell_ < core::Registry::kMaxInstruments && hasCore())
		g = reg.groove[grooveCell_].load(std::memory_order_relaxed);
	grooveRaw_.store(g, std::memory_order_relaxed);
}
// The tick this machine plays now: Core's, or with a GROOVE its own clock
// made from Core's straight position.
int64_t Instrument::tickNow(const core::Transport& t) {
	const uint32_t g = grooveRaw_.load(std::memory_order_relaxed);
	if (!g)
		return t.tick.load(std::memory_order_relaxed);
	const double pos = groove::position(t.beatTicks.load(std::memory_order_relaxed), groove::Set::unpack(g),
	                                    t.swing.load(std::memory_order_relaxed), t.swing8.load(std::memory_order_relaxed),
	                                    t.bpm.load(std::memory_order_relaxed));
	const int64_t k = static_cast<int64_t>(std::floor(pos));
	grooveTick_.store(k, std::memory_order_relaxed);
	return k;
}

core::FreezeSeen Instrument::freezeNow() const {
	const core::Transport& t = transport();
	core::FreezeSeen n;
	n.run = t.running.load(std::memory_order_relaxed);
	n.reset = t.resetCount.load(std::memory_order_relaxed);
	n.bpm = t.bpm.load(std::memory_order_relaxed);
	n.swing = t.swing.load(std::memory_order_relaxed);
	if (const uint32_t g = grooveNow())  // (lot2012 rack) a GROOVE moved: not the same sound
		n.swing = -1.f - static_cast<float>(g & 0xFFFFFFu);
	n.root = t.root.load(std::memory_order_relaxed);
	n.mood = t.mood.load(std::memory_order_relaxed);
	n.pattern = currentPattern();
	n.loop = play_.loopPlaying();
	n.undo = undoStamp() + userUndoSerial_;
	n.voice = voiceOn();
	n.sampleRate = freezeSr_;
	return n;
}

void Instrument::freezeTake() {
	freezeSeen_ = freezeNow();
	freezeParamsTaken_ = false;
	freezeNoteHas_ = false;
	for (size_t i = 0; i < inputs.size() && i < freezeInCh_.size(); i++) {
		if (freezeIgnoresInput(static_cast<int>(i)))
			freezeInCh_[i] = 0xFF;
		else
			freezeInCh_[i] = static_cast<uint8_t>(inputs[i].isConnected() ? std::max(1, std::min(inputs[i].getChannels(), kFreezeChannels)) : 0);
	}
	freezeInputs_.take(inputs.size() * kFreezeChannels, [this](size_t k) {
		size_t i = k / kFreezeChannels;
		int c = static_cast<int>(k % kFreezeChannels);
		return i < freezeInCh_.size() && freezeInCh_[i] != 0xFF && c < freezeInCh_[i] ? inputs[i].getVoltage(c) : 0.f;
	});
	for (size_t o = 0; o < outputs.size() && o < freezeOutCh_.size(); o++)
		freezeOutCh_[o] = static_cast<uint8_t>(outputs[o].isConnected() ? std::max(1, std::min(outputs[o].getChannels(), kFreezeChannels)) : 0);
}

void Instrument::freezeLook() {
	int why = core::freezeChanged(freezeSeen_, freezeNow());
	if (why == core::FZW_NONE && freezeParamsTaken_ && freezeParams_.moved(params.size(), 16, [this](size_t i) { return params[i].getValue(); }))
		why = core::FZW_KNOB, freezeWhat_ = static_cast<int>(freezeParams_.next);
	if (why == core::FZW_NONE) {
		for (size_t o = 0; o < outputs.size() && o < freezeOutCh_.size() && why == core::FZW_NONE; o++) {
			uint8_t ch = static_cast<uint8_t>(outputs[o].isConnected() ? std::max(1, std::min(outputs[o].getChannels(), kFreezeChannels)) : 0);
			if (ch != freezeOutCh_[o])
				why = core::FZW_CABLE, freezeWhat_ = 1000 + static_cast<int>(o) * 100 + ch;
		}
		for (size_t i = 0; i < inputs.size() && i < freezeInCh_.size() && why == core::FZW_NONE; i++) {
			uint8_t was = freezeInCh_[i];
			if (was == 0xFF)
				continue;  // in the tape (an audio input)
			uint8_t ch = static_cast<uint8_t>(inputs[i].isConnected() ? std::max(1, std::min(inputs[i].getChannels(), kFreezeChannels)) : 0);
			if (ch != was)
				why = core::FZW_CABLE, freezeWhat_ = 5000 + static_cast<int>(i) * 100 + ch;
			else
				for (int c = 0; c < ch; c++)
					if (inputs[i].getVoltage(c) != freezeInputs_.was[i * kFreezeChannels + static_cast<size_t>(c)]) {
						why = core::FZW_CV, freezeWhat_ = 5000 + static_cast<int>(i) * 100;
						break;
					}
		}
	}
	if (why != core::FZW_NONE)
		freezeThaw(why);
}

void Instrument::freezeOutputs() {
	int ch = core::FZS_COUNT + freezeTaps();
	for (size_t o = 0; o < outputs.size() && o < freezeOutCh_.size(); o++) {
		int n = freezeOutCh_[o];
		for (int c = 0; c < n; c++)
			outputs[o].setVoltage(freeze_.tap(ch++, outputs[o].getVoltage(c)), c);
	}
}

void Instrument::freezeDraw(core::Canvas& c) {
	int st = freeze_.state;
	// What stopped it on its own (no tape, the loop too long): said once.
	if (st == core::FZ_OFF && freezeWas_ != core::FZ_OFF && freezeWas_ != core::FZ_FADE &&
	    (freeze_.why == core::FZW_LONG || freeze_.why == core::FZW_MEMORY))
		flash("BOUNCE cancelled: %s", core::freezeWhyText(freeze_.why));
	freezeWas_ = st;
	if (freezeAutoAt_ >= 0.f && st != freezeLogged_) {  // the measures' hook only
		INFO("FREEZE %s: %d -> %d (%s #%d) %d bars, tape %.1f MB", pushName(), freezeLogged_, st, core::freezeWhyText(freeze_.why), freezeWhat_, freeze_.bars,
		     static_cast<double>(freeze_.tapeBytes.load()) / (1024.0 * 1024.0));
		freezeLogged_ = st;
	}
	char tag[push::kDisplayColumnWidth + 1] = {};
	if (st == core::FZ_ASKED || st == core::FZ_ARMED)
		std::snprintf(tag, sizeof(tag), "BNC WAIT");
	else if (st == core::FZ_REC)
		std::snprintf(tag, sizeof(tag), "BNC %d/%d", freeze_.shownBar.load(std::memory_order_relaxed), freeze_.bars);
	else if (st == core::FZ_PLAY)
		std::snprintf(tag, sizeof(tag), " BOUNCED");
	if (!tag[0])
		return;
	// The end of the top line (the last column's name: an encoder turned thaws anyway).
	char* line = c.lines[0];
	for (int k = 0; k < push::kDisplayColumnWidth; k++)
		line[push::kDisplayWidth - push::kDisplayColumnWidth + k] = tag[k] ? tag[k] : ' ';
	// Record (the gesture's button): blinking while it waits or records, lit FROZEN.
	c.setButton(push::Button::Record, st == core::FZ_PLAY ? push::Led::Full : push::Led::Blink);
}

// --- (lot 0612, lcxl2) the Launch Control XL plays the machine (core/XlPlay.hpp) ---------
int Instrument::xlResolve(int entry, int k, bool& param) const {
	param = false;
	const xlplay::Machine* m = xlplay::at(entry);
	if (!m || k < 0 || k >= xlplay::kKnobs)
		return -1;
	const xlplay::Knob& kn = m->k[k];
	const int n = static_cast<int>(paramQuantities.size());
	switch (kn.how) {
		case xlplay::PARAM:
		case xlplay::SOUND: {
			int id = kn.how == xlplay::SOUND ? xlSoundParam(kn.target) : kn.target;
			param = true;
			return id >= 0 && id < n && paramQuantities[id] ? id : -1;
		}
		case xlplay::ENCODER: {
			int t = ownTarget(kn.target);
			param = t >= 0 && t < n && paramQuantities[t];  // the replicas: a Rack param
			return t;
		}
		case xlplay::OWN: return xlOwnTarget(kn.target);
		default: return -1;
	}
}

/// Before knob `k` writes: a new gesture when it is another moment, or when something was done since.
void Instrument::xlKeep(int k, int target, bool param) {
	const uint32_t stamp = undoStampHere();
	XlKept& x = xlKept_;
	if (!x.armed || x.undone || x.stamp != stamp || x.mod != modUndo_.serial || eventClock_ - x.at > core::ModUndo::kRunSeconds) {
		x = XlKept();
		x.armed = true, x.stamp = stamp, x.mod = modUndo_.serial;
	}
	x.at = eventClock_;
	if (x.on[k] && x.target[k] == target && x.param[k] == param)
		return;
	x.on[k] = true, x.target[k] = target, x.param[k] = param;
	x.was[k] = param ? paramNorm(target) : targetRead(target);
}
/// Undo right after the XL's knobs: their values of before (Shift + Undo: again). A second Undo is the machine's.
bool Instrument::xlUndoEvent(const push::PushEvent& e, bool lanesOurs) {
	XlKept& x = xlKept_;
	if (!x.armed || e.type != push::PushEvent::Type::Button || e.button != push::Button::Undo || !e.down)
		return false;
	if (lanesOurs || browse_.open || namePage_.open)
		return false;
	if (x.undone != shift_ || x.stamp != undoStampHere() || x.mod != modUndo_.serial) {
		x.armed = false;
		return false;
	}
	tempOpen();
	const char* what = "";
	int n = 0;
	for (int k = 0; k < xlplay::kKnobs; k++) {
		if (!x.on[k])
			continue;
		const float now = x.param[k] ? paramNorm(x.target[k]) : targetRead(x.target[k]);
		if (x.param[k])
			setParamNorm(x.target[k], x.was[k]);
		else
			targetWrite(x.target[k], x.was[k]);
		x.was[k] = now;
		what = xlplay::label(xlEntry.load(std::memory_order_relaxed), k);
		n++;
	}
	x.undone = !x.undone;
	modUndoTaken_ = true;  // the release is ours too
	if (n > 1)
		flash("%s: XL, %d knobs", shift_ ? "REDO" : "UNDO", n);
	else
		flash("%s: XL %s", shift_ ? "REDO" : "UNDO", what);
	return true;
}

#ifdef PUSHRACK_APP
// --- (courbes) the settings as the arrangement and the MIDI controllers see them (app/engine/Setting.hpp)
float Instrument::appRead(int kind, int target) {
	if (kind == core::MK_PARAM)
		return appParam(target) ? macroRead(kind, target) : -1.f;
	if (isRefTarget(target)) {
		const core::ModTarget* r = refOf(target);
		float v = 0.f;
		if (!r || !refGet(r->ref, v))
			return -1.f;
	}
	return target >= 0 ? macroRead(kind, target) : -1.f;
}
void Instrument::appWrite(int kind, int target, float v) {
	const float now = appRead(kind, target);
	if (now < 0.f || !std::isfinite(v))
		return;
	v = math::clamp(v, 0.f, 1.f);
	const int places = kind == core::MK_PARAM ? 0 : targetSteps(target);
	if (kind == core::MK_PARAM ? params[target].getValue() == paramAt(target, v) : places > 0 ? std::lround(now * places) == std::lround(v * places) : std::fabs(now - v) < 1e-6f)
		return;  // it is there
	freezeThaw(core::FZW_KNOB);
	if (kind == core::MK_PARAM)
		setParamNorm(target, v);
	else
		targetWrite(target, v);
}
void Instrument::appPost(int kind, int target) {
	appcore::Touch t;
	t.module = id, t.key = target, t.how = static_cast<uint8_t>(appKind(kind, target));
	if (!appLanePlays(target))  // its lane moved it until now: that is no value of its own
		t.was = kind == core::MK_PARAM ? paramNorm(target) : targetRead(target);
	appcore::Touched::get().post(t);
}
void Instrument::appTouched(int enc) {
	if (enc < 0 || enc >= push::kEncoders || browse_.open || namePage_.open)
		return;
	const int t = hereTarget(enc);
	if (t >= 0)
		appPost(devicePage_ > 0 && !modPages_.open() ? core::MK_PARAM : core::MK_AUTO, t);
}
#endif

void Instrument::xlStep() {
	int e = xlEntry.load(std::memory_order_relaxed);
	if (e == -2) {
		e = model ? xlplay::find(model->slug.c_str()) : -1;  // once: its model is known from the first sample
		xlEntry.store(e, std::memory_order_relaxed);
	}
	if (e < 0 || !xlplay::live().load(std::memory_order_relaxed))
		return;
	bool asked = false;
	for (int k = 0; k < xlplay::kKnobs; k++)
		asked = asked || xlAskSeq[k].load(std::memory_order_relaxed) != xlDone_[k];
	// Nothing asked: the values published every 32 samples (the pickup sees a
	// scene, the Push, a lane move the control 0.7 ms later at most).
	if (!asked && ++xlPublish_ < 32)
		return;
	xlPublish_ = 0;
	tempOpen();  // (corrmod) TEMP: the controls on their own values, bent again right after
	for (int k = 0; k < xlplay::kKnobs; k++) {
		bool param = false;
		const int t = xlResolve(e, k, param);
		const uint32_t a = xlAskSeq[k].load(std::memory_order_acquire);
		if (a != xlDone_[k]) {
			const float v = xlAskValue[k].load(std::memory_order_relaxed);
			if (t >= 0) {
				freezeThaw(core::FZW_KNOB);  // (freeze) the XL turned it
#ifdef PUSHRACK_APP
				appPost(param ? core::MK_PARAM : core::MK_AUTO, t);  // (courbes)
				core::AllScenesMachine* all = core::AllScenes::lit() ? dynamic_cast<core::AllScenesMachine*>(this) : nullptr;
				if (all)  // (app, all scenes) its Undo is the machine's: every scene at once
					all->allKeep(8000 + k, xlplay::label(e, k)), all->allOpen();
				else
#endif
				xlKeep(k, t, param);
				if (param)
					setParamNorm(t, v);
				else
					targetWrite(t, v);
#ifdef PUSHRACK_APP
				if (all) {
					char say[64];
					const core::AllDone d = all->allClose();
					if (!d.moved)
						all->allKeepIdle();
					if (core::allText(say, sizeof(say), d, this, 8000 + k, eventClock_, true))
						flash("%s", say);
				}
				else if (core::AllScenes::lit())
					flash("ALL SCENES: not on this machine");
#endif
			}
		}
		const float now = t >= 0 ? (param ? paramNorm(t) : targetRead(t)) : -1.f;
		if (a != xlDone_[k]) {
			xlTook[k].store(now, std::memory_order_relaxed);
			xlDone_[k] = a;
		}
		xlNow[k].store(now, std::memory_order_relaxed);
		xlDoneSeq[k].store(a, std::memory_order_release);
	}
}
