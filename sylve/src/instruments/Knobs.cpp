// Knobs — eight parameters of any module in the rack, on the Push, with
// automation. No sound.
//
// Learn: press a lower-row button (it blinks), then click a knob or switch
// anywhere in Rack: that parameter belongs to that encoder. The encoders
// turn them (Shift = finer), the 8 pad columns are a fader wall for the same
// 8 (tap a row = a value in 8 steps; hold a pad longer than a moment and the
// value springs back to where it was when you let go: a "throw"). Scene
// buttons = 8 snapshots of the 8 values (hold 1 s to store, tap to recall on
// the next bar while the clock runs). Delete + lower = clear the lane, or
// forget the mapping when there is no lane.
//
// Automation is the one of every instrument (core/PlayWrite.hpp, the
// Automation button): recording starts at the next bar, every encoder you turn
// writes its own lane, Automation again stops; a lane takes the duration of
// the gesture (1 to 128 bars, or Fixed Length), it loops in phase with the
// bars, the hand always wins over the lane while you turn, Undo brings back
// the lanes as they were before the last pass. Here New arms it too, as it
// always did, and a lower-row tap mutes a lane.
//
// A machine next door: put Knobs directly next to a replica it knows (the
// table in core/KnobsMachines.hpp: Space Echo, Polysix, SH-101, MS-20, Easel...)
// and the encoders nobody learned take that machine's eight most played
// controls by themselves; the display and Core's instrument line name the
// machine. Nothing is bound for it: the neighbour is found again through
// Rack's expander pointers at every sample, so a module removed or replaced
// simply stops being turned. What was learned by hand always wins.
//
// Rack rules honoured here: a ParamHandle may only be (re)bound from the UI
// thread (the engine's updateParamHandle takes its exclusive lock), a
// parameter has one owner, and re-binding an identical mapping destroys it,
// so the widget does all binding and only when something changes.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/InstrumentPanel.hpp"
#include "../core/cernes/GuestGeom.hpp"  // (CERNES) its width, its identity
#include "../core/KnobsMachines.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSay.hpp"
#include "../core/AppSpot.hpp"
#include "../core/AppTouch.hpp"
#include "../core/SpscQueue.hpp"
#endif

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

using namespace push;

namespace {

constexpr int kKnobs = 8;
constexpr int kScenes = 8;
constexpr int kLegacyLaneTicks = 16 * core::kTicksPerWhole;  // the lanes of older patches: one value per tick
constexpr double kHoldSeconds = 1.0;
constexpr double kThrowSeconds = 0.25;
constexpr int kTextLen = 12;
const PushColor kHue = PushColor::Yellow;

}  // namespace

struct Knobs : Instrument {
	enum ParamId { NUM_PARAMS };
	enum InputId { NUM_INPUTS };
	enum OutputId { ENUMS(CV_OUTPUT, kKnobs), POLY_OUTPUT, NUM_OUTPUTS };
	enum LightId { NUM_LIGHTS };

	ParamHandle handles_[kKnobs];
	// Engine -> UI requests (the UI thread owns every handle change).
	std::atomic<int> learnSlot_{-1};
	std::atomic<uint32_t> unmapMask_{0};
	int64_t savedModule_[kKnobs];
	int savedParam_[kKnobs];
	std::atomic<bool> restorePending_{false};
	// Labels and values, written by the UI thread, read by render().
	char labelBuf_[2][kKnobs][kTextLen + 1] = {};
	char valueBuf_[2][kKnobs][kTextLen + 1] = {};
	char moduleBuf_[2][kKnobs][kTextLen + 1] = {};
	std::atomic<int> textFront_{0};
	float textTimer_ = 0.f;
	// The machine next door (audio thread; the atomics are for the UI thread
	// and for pushName()).
	const knobsmap::Machine* machine_ = nullptr;
	int64_t neighbourId_ = -1;                // the module it is
	int64_t seenRight_ = -1, seenLeft_ = -1;  // who was there at the last look
	uint32_t machineMask_ = 0;                // bit i: control i of the table is really there
	std::atomic<const knobsmap::Machine*> machineShown_{nullptr};
	// A PushRack machine next door (core/KnobsMachines.hpp, role()): this module
	// is then reached from that machine with the Device button, and has no
	// button of its own on the instrument row (core/Slots.hpp).
	std::atomic<int64_t> hostId_{-1};
	const char* hostName_ = nullptr;  // the machine's name on the Push (a literal of its module)
	std::atomic<int64_t> machineModuleId_{-1};
	std::atomic<uint32_t> machineMaskShown_{0};

	float scaled_[kKnobs] = {};
	float scenes_[kScenes][kKnobs] = {};
	bool sceneUsed_[kScenes] = {};
	double padDownTime_[kScenes] = {};
	int flashScene_ = -1;
	double flashUntil_ = 0.0;
	int pendingScene_ = -1;  // recalled on the next bar
	int lastScene_ = -1;     // the snapshot recalled last
	// Throw pads.
	float throwPrev_[kKnobs] = {};
	double throwDown_[kKnobs] = {};
	int64_t tick_ = 0;
	bool deleteHeld_ = false;
	int64_t frame_ = 0;
	double now_ = 0.0;
	float energy_ = 0.5f;

	Knobs() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		for (int i = 0; i < kKnobs; i++) {
			handles_[i].color = nvgRGB(0xff, 0xe2, 0x3c);
			handles_[i].text = string::f("Push Knobs %d", i + 1);
			APP->engine->addParamHandle(&handles_[i]);
			savedModule_[i] = -1;
			savedParam_[i] = 0;
			configOutput(CV_OUTPUT + i, string::f("Knob %d (0..10 V)", i + 1));
		}
		configOutput(POLY_OUTPUT, "All knobs (8 ch)");
	}

	~Knobs() override {
		for (int i = 0; i < kKnobs; i++)
			APP->engine->removeParamHandle(&handles_[i]);
	}

	/// The slot is named after the machine next door when there is one.
	const char* pushName() const override {
		const knobsmap::Machine* m = machineShown_.load(std::memory_order_relaxed);
		return m ? m->slot : "KNOBS";
	}
	PushColor pushColor() const override { return kHue; }
	ButtonColor slotColor() const override { return ButtonColor::Yellow; }
	const char* buttonMapName() const override { return "KNOBS"; }  // (corr surface, B16) its map, whatever it shows
	int64_t wantsHost() const override { return hostId_.load(std::memory_order_relaxed); }

	// --- the machine next door ---------------------------------------------------
	/// The neighbour the table knows, as Rack holds it right now (it clears the
	/// expander pointers when a module leaves): never kept from one call to the
	/// next.
	Module* neighbour() {
		if (neighbourId_ < 0)
			return nullptr;
		Module* r = rightExpander.module;
		if (r && r->id == neighbourId_)
			return r;
		Module* l = leftExpander.module;
		return l && l->id == neighbourId_ ? l : nullptr;
	}

	/// Every sample: who is next door. Only a change costs anything: the table
	/// is searched and each of its eight controls is checked against the params
	/// the neighbour really has (id in range, same name). No allocation.
	void lookNextDoor() {
		Module* side[2] = {rightExpander.module, leftExpander.module};
		int64_t rid = side[0] ? side[0]->id : -1, lid = side[1] ? side[1]->id : -1;
		if (rid == seenRight_ && lid == seenLeft_)
			return;
		seenRight_ = rid;
		seenLeft_ = lid;
		machine_ = nullptr;
		neighbourId_ = -1;
		machineMask_ = 0;
		for (Module* m : side) {
			if (!m || !m->model || !m->model->plugin)
				continue;
			const knobsmap::Machine* found = knobsmap::find(m->model->plugin->slug.c_str(), m->model->slug.c_str());
			if (!found)
				continue;
			machine_ = found;
			neighbourId_ = m->id;
			int count = static_cast<int>(m->paramQuantities.size());
			for (int i = 0; i < kKnobs; i++) {
				const knobsmap::Control& c = found->controls[i];
				ParamQuantity* q = c.paramId >= 0 && c.paramId < count ? m->paramQuantities[c.paramId] : nullptr;
				if (knobsmap::matches(c, count, q ? q->name.c_str() : nullptr))
					machineMask_ |= 1u << i;
			}
			break;  // the right-hand neighbour first
		}
		// No replica of the table on either side: a PushRack machine next door
		// takes this Knobs behind its Device button.
		auto slugs = [](Module* m) {
			knobsmap::Neighbour n;
			if (m && m->model && m->model->plugin) {
				n.plugin = m->model->plugin->slug.c_str();
				n.model = m->model->slug.c_str();
			}
			return n;
		};
		int at = 0;
		int64_t host = -1;
		hostName_ = nullptr;
		if (knobsmap::role(slugs(side[0]), slugs(side[1]), &at) == knobsmap::Role::Guest) {
			host = side[at]->id;
			if (auto* inst = dynamic_cast<Instrument*>(side[at]))
				hostName_ = inst->pushName();
		}
		hostId_.store(host, std::memory_order_relaxed);
		machineShown_.store(machine_, std::memory_order_relaxed);
		machineModuleId_.store(neighbourId_, std::memory_order_relaxed);
		machineMaskShown_.store(machineMask_, std::memory_order_relaxed);
	}

	// --- engine-side access to the mapped parameters --------------------------
	bool learned(int i) const { return handles_[i].module != nullptr; }
	knobsmap::Source source(int i) const { return knobsmap::source(learned(i), (machineMask_ >> i) & 1); }
	ParamQuantity* quantity(int i) {
		Module* m = nullptr;
		int p = -1;
		switch (source(i)) {
			case knobsmap::Source::Learned:
				m = handles_[i].module;
				p = handles_[i].paramId;
				break;
			case knobsmap::Source::Machine:
				m = neighbour();
				p = machine_->controls[i].paramId;
				break;
			default:
				break;
		}
		if (!m || p < 0 || p >= static_cast<int>(m->paramQuantities.size()))
			return nullptr;
		return m->paramQuantities[p];
	}
	/// An encoder has something to turn: learned by hand, or the machine's.
	bool mapped(int i) const { return source(i) != knobsmap::Source::None; }
	void setScaled(int i, float v) {
		if (ParamQuantity* q = quantity(i))
			q->setScaledValue(math::clamp(v, 0.f, 1.f));
	}
	// Snapshots 1-8, for Push Session: the same recall as a tap on a scene button.
	int patternCount() const override { return kScenes; }
	int currentPattern() const override { return lastScene_; }
	int queuedPattern() const override { return pendingScene_; }
	uint32_t usedPatterns() const override {
		uint32_t mask = 0;
		for (int s = 0; s < kScenes; s++)
			mask |= sceneUsed_[s] ? 1u << s : 0u;
		return mask;
	}
	void selectPattern(int s) override {
		if (!sceneUsed_[s])
			return;
		if (running())
			pendingScene_ = s;  // on the next bar
		else
			recallScene(s);
	}
	/// A scene on the bar: the caller is on the bar line already.
	void launchPattern(int s) override {
		if (!sceneUsed_[s])
			return;
		pendingScene_ = -1;
		recallScene(s);
	}

	void recallScene(int s) {
		lastScene_ = s;
		for (int i = 0; i < kKnobs; i++)
			if (mapped(i))
				setScaled(i, scenes_[s][i]);
	}

	// --- automation -----------------------------------------------------------------
	// The lanes are those of every instrument (core/PlayWrite.hpp): an encoder
	// writes the lane of its own number, whatever it is mapped to.
#ifdef PUSHRACK_APP
	bool appParamTargets() const override { return false; }  // the number of the knob
#endif
	int autoTarget(int encoder) const override { return encoder < kKnobs && mapped(encoder) ? encoder : -1; }
	float autoRead(int target) const override { return scaled_[target]; }
	int tempTarget(int) const override { return -1; }  // (corrjeu) another module's param: its patch would keep it bent
	void autoWrite(int target, float value) override { setScaled(target, value); }
	// A double tap: the default of the param this knob drives, on its own module.
	float autoDefault(int target) const override {
		const ParamQuantity* q = const_cast<Knobs*>(this)->quantity(target);
		if (!q || q->maxValue <= q->minValue)
			return -1.f;
		return math::clamp((q->defaultValue - q->minValue) / (q->maxValue - q->minValue), 0.f, 1.f);
	}
	void autoName(int target, char* out, size_t size) const override {
		const ParamQuantity* q = const_cast<Knobs*>(this)->quantity(target);
		std::snprintf(out, size, "%s", q ? q->name.c_str() : "PARAM");
	}

	void onTick(int64_t tick) override {
		tick_ = tick;
		bool bar = core::meter::isBarLine(tick);
		if (bar && pendingScene_ >= 0) {
			recallScene(pendingScene_);
			pendingScene_ = -1;
		}
	}

	void onTransportReset() override { tick_ = 0; }

	// --- Push events -------------------------------------------------------------
	void onPushEvent(const PushEvent& e) override {
		switch (e.type) {
			case PushEvent::Type::PadDown: {
				int i = e.col;
				if (!mapped(i))
					break;
				throwPrev_[i] = scaled_[i];
				throwDown_[i] = now_;
				play_.touchEncoder(i);  // a pad is a hand on that knob: it is written, the lane waits
				setScaled(i, e.row / 7.f);
				break;
			}
			case PushEvent::Type::PadUp: {
				int i = e.col;
				if (mapped(i) && throwDown_[i] > 0.0 && now_ - throwDown_[i] > kThrowSeconds)
					setScaled(i, throwPrev_[i]);  // a throw: back to where it was
				throwDown_[i] = 0.0;
				break;
			}
			case PushEvent::Type::LowerButton: {
				if (!e.down)
					break;
				int i = e.index;
				core::AutoLane* lane = autoLane(i);
				if (deleteHeld_) {
					if (lane)
						autoErase(i);
					else  // a control of the machine next door is not forgotten: it would come back
						unmapMask_.fetch_or(1u << i, std::memory_order_acq_rel);
				}
				else if (shiftHeld() || !lane)
					learnSlot_.store(learnSlot_.load() == i ? -1 : i, std::memory_order_release);
				else
					lane->muted = !lane->muted;
				break;
			}
			case PushEvent::Type::SceneButton:
				if (e.down)
					padDownTime_[e.index] = now_;
				else {
					bool shortPress = padDownTime_[e.index] > 0.0;
					padDownTime_[e.index] = 0.0;
					if (shortPress && sceneUsed_[e.index]) {
						if (running())
							pendingScene_ = e.index;  // on the next bar
						else
							recallScene(e.index);
					}
				}
				break;
			case PushEvent::Type::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i >= kKnobs)
					break;
				if (ParamQuantity* q = quantity(i)) {
					if (q->snapEnabled)
						q->setValue(q->getValue() + (e.delta > 0 ? 1.f : -1.f));
					else
						q->moveScaledValue(e.delta * (shiftHeld() ? 0.002f : 0.01f));
				}
				break;
			}
			case PushEvent::Type::Strip:
				energy_ = e.strip;
				break;
			case PushEvent::Type::Button:
				if (e.button == push::Button::Delete)
					deleteHeld_ = e.down;
				else if (!e.down)
					break;
				else if (e.button == push::Button::New)
					autoToggle();  // what the Automation button does: the gesture the player knows
				break;
			default:
				break;
		}
	}

	/// The names of the buttons, shown while Select or Shift is held.
	void legend(core::Legend& l, bool shiftLayer) const override {
		uint32_t mappedMask = 0, laneMask = 0, mutedMask = 0, sceneMask = 0;
		for (int i = 0; i < kKnobs; i++) {
			const core::AutoLane* lane = autoLane(i);
			mappedMask |= mapped(i) ? 1u << i : 0u;
			laneMask |= lane ? 1u << i : 0u;
			mutedMask |= lane && lane->muted ? 1u << i : 0u;
		}
		for (int s = 0; s < kScenes; s++)
			sceneMask |= sceneUsed_[s] ? 1u << s : 0u;
		knobsmap::legend(l, shiftLayer, mappedMask, laneMask, mutedMask, sceneMask, learnSlot_.load(std::memory_order_relaxed));
	}

	void onFocusChanged(bool focused) override {
		if (!focused) {
			deleteHeld_ = false;
#ifdef PUSHRACK_APP
			if (!learnByPage_.load(std::memory_order_relaxed))  // its page asked: the hand goes to another machine to turn one
#endif
			learnSlot_.store(-1);
		}
	}

#ifdef PUSHRACK_APP
	// --- (app) what its page and its menu ask of the movements, done here on the audio thread ---
	enum AskWhat : uint8_t { ASK_LASTS, ASK_STOP, ASK_CLEAR, ASK_CLEAR_ALL, ASK_TURN, ASK_RECALL, ASK_REC };
	struct Ask {
		uint8_t what = 0, knob = 0;
		int16_t value = 0;
	};
	SpscQueue<Ask, 32> asks_;
	/// One of the eight kept settings, as it must be.
	struct Kept {
		int s = 0;
		bool used = false;
		float v[kKnobs] = {};
	};
	SpscQueue<Kept, 8> keeps_;
	/// A piece of a movement drawn with the mouse (PlayWrite::drawLane).
	struct Drawn {
		uint8_t knob = 0, from = 0, count = 0;
		bool first = false;
		uint8_t v[core::PlayWrite::kDrawn] = {};
	};
	SpscQueue<Drawn, 32> drawn_;
	uint32_t handSeen_ = 0;  // UI thread: LEARN, the settings a hand turned before it was asked
	int learnWas_ = -1;
	std::atomic<bool> learnByPage_{false};
	void ask(uint8_t what, int knob = 0, int value = 0) {
		Ask a;
		a.what = what;
		a.knob = static_cast<uint8_t>(knob);
		a.value = static_cast<int16_t>(value);
		asks_.push(a);
	}
	void takeAsks() {
		Ask a;
		while (asks_.pop(a)) {
			const int i = a.knob < kKnobs ? a.knob : 0;
			Host h(this);
			if (a.what == ASK_LASTS)
				play_.stretchLane(play_.bank.find(ownTarget(i)), a.value * static_cast<int>(core::meter::ticksPerBar()), h);
			else if (a.what == ASK_STOP) {
				if (core::AutoLane* l = autoLane(i))
					l->muted = a.value != 0;
			}
			else if (a.what == ASK_CLEAR)
				autoErase(i);
			else if (a.what == ASK_CLEAR_ALL)
				play_.eraseAll(h);
			else if (a.what == ASK_TURN && mapped(i)) {  // as its encoder: it is written, the lane waits
				play_.touchEncoder(i);
				setScaled(i, static_cast<float>(a.value) / 10000.f);
			}
			else if (a.what == ASK_RECALL)
				selectPattern(i);
			else if (a.what == ASK_REC)
				autoToggle();
		}
		for (Kept k; keeps_.pop(k);) {
			if (k.s < 0 || k.s >= kScenes)
				continue;
			std::copy(k.v, k.v + kKnobs, scenes_[k.s]);
			sceneUsed_[k.s] = k.used;
			lastScene_ = k.used ? k.s : lastScene_ == k.s ? -1 : lastScene_;
			if (!k.used && pendingScene_ == k.s)
				pendingScene_ = -1;
			if (k.used) {
				flashScene_ = k.s;
				flashUntil_ = now_ + 0.6;
			}
		}
		for (Drawn d; drawn_.pop(d);)
			if (d.knob < kKnobs && mapped(d.knob)) {
				Host h(this);
				play_.drawLane(ownTarget(d.knob), 4 * static_cast<int>(core::meter::ticksPerBar()), scaled_[d.knob], d.from, d.count, d.v, d.first, h);
			}
	}
	/// UI thread: what knob `i` turns, learned or of the machine beside it; nullptr = nothing.
	Module* turns(int i, int& param) const {
		param = handles_[i].paramId;
		if (handles_[i].module)
			return handles_[i].module;
		const knobsmap::Machine* beside = machineShown_.load(std::memory_order_relaxed);
		if (!beside || !((machineMaskShown_.load(std::memory_order_relaxed) >> i) & 1))
			return nullptr;
		param = beside->controls[i].paramId;
		return APP->engine->getModule(machineModuleId_.load(std::memory_order_relaxed));
	}
	ParamQuantity* turned(int i) const {
		int p = -1;
		Module* m = turns(i, p);
		return m && p >= 0 && p < static_cast<int>(m->paramQuantities.size()) ? m->paramQuantities[p] : nullptr;
	}
	/// UI thread: all its page draws (res/pages/knobs.js). A knob: [machine, its number, setting, what it says, 1 learned or 2 of
	/// the machine beside it, the bars of its movement, stopped, once, its kDrawn places in hexadecimal].
	std::string pageState() const {
		std::string o = "{\"k\":[";
		const int front = textFront_.load(std::memory_order_acquire);
		for (int i = 0; i < kKnobs; i++) {
			int p = -1;
			Module* m = turns(i, p);
			const ParamQuantity* q = turned(i);
			auto* inst = dynamic_cast<Instrument*>(m);
			const std::string who = !q ? "" : inst ? inst->pushName() : m->model ? m->model->name : "?";
			const core::AutoLane* l = q ? autoLane(i) : nullptr;
			o += string::f("%s[%s,\"%lld\",%s,%s,%d,%d,%d,%d,\"", i ? "," : "", appcore::quoted(who.c_str()).c_str(), static_cast<long long>(q ? m->id : -1), appcore::quoted(q ? q->name.c_str() : "").c_str(),
			               appcore::quoted(q ? valueBuf_[front][i] : "").c_str(), !q ? 0 : learned(i) ? 1 : 2, l ? movementBars(i) : 0, l && l->muted, l && l->mode == core::AutoLane::Once);
			for (int k = 0; l && k < core::PlayWrite::kDrawn; k++)
				o += string::f("%02x", drawnShown_[i][k].load(std::memory_order_relaxed));
			o += "\"]";
		}
		o += string::f("],\"learn\":%d,\"rec\":%d,\"last\":%d,\"wait\":%d,\"snap\":[", learnSlot_.load(), play_.autoRec ? 2 : play_.autoArmed ? 1 : 0, lastScene_, pendingScene_);
		for (int s = 0; s < kScenes; s++) {
			o += s ? ",[" : "[";
			for (int i = 0; sceneUsed_[s] && i < kKnobs; i++)
				o += string::f(i ? ",%d" : "%d", static_cast<int>(100.f * scenes_[s][i] + 0.5f));
			o += "]";
		}
		o += "],\"m\":[";
		bool first = true;
		core::Registry::get().forEach([&](Instrument* inst) {
			if (inst == this)
				return;
			o += string::f("%s[%s,\"%lld\"]", first ? "" : ",", appcore::quoted(inst->pushName()).c_str(), static_cast<long long>(inst->id));
			first = false;
		});
		return o + "]}";
	}
	/// Audio thread, now and then: how far each movement is, and its places as the page draws them (the lane itself may be
	/// written again meanwhile).
	std::atomic<int16_t> movedShown_[kKnobs] = {};
	std::atomic<uint8_t> drawnShown_[kKnobs][core::PlayWrite::kDrawn] = {};
	void showMoves() {
		for (int i = 0; i < kKnobs; i++) {
			const core::AutoLane* l = autoLane(i);
			movedShown_[i].store(l && !l->muted ? static_cast<int16_t>(1000 * l->position(tick_) / l->length) : int16_t(-1), std::memory_order_relaxed);
			const int n = l ? l->count() : 0;
			for (int k = 0; n > 0 && k < core::PlayWrite::kDrawn; k++)
				drawnShown_[i][k].store(static_cast<uint8_t>(l->points[std::min(n - 1, k * n / (core::PlayWrite::kDrawn - 1))] >> 8), std::memory_order_relaxed);
		}
	}
	/// What moves: the eight values 0..10000, how far each movement is, 0..1000 (-1: none).
	std::string pageMoves() const {
		std::string o = "[[", at;
		for (int i = 0; i < kKnobs; i++) {
			o += string::f(i ? ",%d" : "%d", static_cast<int>(std::lround(math::clamp(scaled_[i], 0.f, 1.f) * 10000.f)));
			at += string::f(i ? ",%d" : "%d", static_cast<int>(movedShown_[i].load(std::memory_order_relaxed)));
		}
		return o + "],[" + at + "]]";
	}
	/// The settings of a machine: those of its eight encoders first, then all of them. [name, its param] each.
	static std::string settingsOf(Instrument* inst) {
		std::string o = "[";
		std::vector<bool> there(inst->paramQuantities.size(), false);
		const auto add = [&](int p) {
			if (!inst->appParam(p) || there[static_cast<size_t>(p)])
				return;
			there[static_cast<size_t>(p)] = true;
			const ParamQuantity* q = inst->paramQuantities[p];
			if (!q->name.empty() && q->maxValue > q->minValue)
				o += string::f("%s[%s,%d]", o.size() > 1 ? "," : "", appcore::quoted(q->name.c_str()).c_str(), p);
		};
		for (int i = 0; i < kKnobs && inst->appParamTargets(); i++)
			add(inst->autoTarget(i));
		for (int p = 0; p < static_cast<int>(inst->paramQuantities.size()); p++)
			add(p);
		return o + "]";
	}
	/// UI thread: the bars its movement lasts, 0 = it has none.
	int movementBars(int i) const {
		const core::AutoLane* l = autoLane(i);
		return l ? static_cast<int>(l->length / core::meter::ticksPerBar()) : 0;
	}
	bool movementStopped(int i) const {
		const core::AutoLane* l = autoLane(i);
		return l && l->muted;
	}
#endif

	// --- audio-rate ------------------------------------------------------------------
	void processAudio(const ProcessArgs& args) override {
		frame_++;
		now_ = frame_ * static_cast<double>(args.sampleTime);
		lookNextDoor();
#ifdef PUSHRACK_APP
		takeAsks();
		if ((frame_ & 511) == 0)
			showMoves();
#endif
		for (int s = 0; s < kScenes; s++)
			if (padDownTime_[s] > 0.0 && now_ - padDownTime_[s] > kHoldSeconds) {
				for (int i = 0; i < kKnobs; i++)
					scenes_[s][i] = scaled_[i];
				sceneUsed_[s] = true;
				padDownTime_[s] = 0.0;
				flashScene_ = s;
				flashUntil_ = now_ + 0.6;
			}
		outputs[POLY_OUTPUT].setChannels(kKnobs);
		for (int i = 0; i < kKnobs; i++) {
			if (ParamQuantity* q = quantity(i))
				scaled_[i] = q->getScaledValue();
			outputs[CV_OUTPUT + i].setVoltage(scaled_[i] * 10.f);
			outputs[POLY_OUTPUT].setVoltage(scaled_[i] * 10.f, i);
		}
	}

	// --- Push view -----------------------------------------------------------------------
	void render(core::Canvas& c) override {
		int learn = learnSlot_.load(std::memory_order_acquire);
		bool blink = std::fmod(now_, 0.5) < 0.25;
		int front = textFront_.load(std::memory_order_acquire);
		for (int col = 0; col < 8; col++) {
			bool has = mapped(col);
			const core::AutoLane* L = autoLane(col);
			PushColor hue = L ? (L->muted ? PushColor::Amber : PushColor::Green) : kHue;
			int lit = has ? static_cast<int>(std::lround(scaled_[col] * 7.f)) : -1;
			for (int row = 0; row < 8; row++) {
				PushColor pc = !has ? PushColor::Off : row <= lit ? (row == lit ? light(hue) : dim(hue)) : PushColor::DarkGrey;
				if (col == learn && blink)
					pc = PushColor::Red;
				if (play_.autoRec && play_.touch[col] > 0.f && row == lit)
					pc = PushColor::Red;
				c.setPad(row, col, pc);
			}
			ButtonColor bc = col == learn ? (blink ? ButtonColor::Red : ButtonColor::Off)
			               : L ? (L->muted ? ButtonColor::Amber : ButtonColor::Green)
			               : has ? ButtonColor::Yellow : ButtonColor::Amber;
			c.setLower(col, bc, col == learn || has ? Led::Full : Led::Dim);
		}
		for (int s = 0; s < kScenes; s++) {
			bool flash = s == flashScene_ && now_ < flashUntil_;
			bool pending = s == pendingScene_ && blink;
			c.setScene(s, flash || pending ? ButtonColor::Green : sceneUsed_[s] ? ButtonColor::Amber : ButtonColor::Off,
			           flash || pending ? Led::Full : Led::Dim);
		}
		c.setButton(push::Button::New, play_.autoRec ? (blink ? Led::Full : Led::Dim) : play_.autoArmed ? Led::Blink : Led::Dim);
		c.setButton(push::Button::Undo, Led::Off);  // lit by the base class when a pass or an erase can be taken back
		c.setButton(push::Button::Delete, deleteHeld_ ? Led::Full : Led::Dim);
		c.setButton(push::Button::Shift, shiftHeld() ? Led::Full : Led::Dim);

		int n = 0, lanes = 0;
		for (int i = 0; i < kKnobs; i++) {
			n += mapped(i);
			lanes += autoLane(i) != nullptr;
		}
		char buf[24];
		char title[24];
		std::snprintf(title, sizeof(title), "KNOBS > %s", hostName_ ? hostName_ : "");
		c.setBlock(0, 0, machine_ ? machine_->title : hostName_ ? title : "KNOBS");
		std::snprintf(buf, sizeof(buf), "%d mapped  %d lanes", n, lanes);
		c.setBlock(0, 1, buf);
		if (learn >= 0)
			std::snprintf(buf, sizeof(buf), "click a knob in Rack");
		else
			std::snprintf(buf, sizeof(buf), "Autom = rec moves");
		c.setBlock(0, 2, buf);
		c.setBlock(0, 3, learn >= 0 ? "" : "lower: learn / mute lane");
		for (int i = 0; i < kKnobs; i++) {
			c.setColumn(1, i, mapped(i) ? labelBuf_[front][i] : "-");
			c.setColumn(2, i, mapped(i) ? valueBuf_[front][i] : "");
		}
		if (play_.autoRec)
			setStatus("recording moves, bar %d", static_cast<int>((tick_ - play_.recStart) / core::meter::ticksPerBar()) + 1);
		else if (learn >= 0)
			setStatus("learning knob %d: click a parameter", learn + 1);
		else
			setStatus("%s%s%d/8 mapped, %d lanes", machine_ ? machine_->slot : "", machine_ ? ": " : "", n, lanes);
	}

	// --- persistence ---------------------------------------------------------------------
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "version", json_integer(2));
		json_object_set_new(rootJ, "energy", json_real(energy_));
		json_t* maps = json_array();
		for (int i = 0; i < kKnobs; i++) {
			json_t* m = json_object();
			json_object_set_new(m, "moduleId", json_integer(handles_[i].moduleId));
			json_object_set_new(m, "paramId", json_integer(handles_[i].paramId));
			json_array_append_new(maps, m);
		}
		json_object_set_new(rootJ, "maps", maps);
		json_t* scenes = json_array();
		for (int s = 0; s < kScenes; s++) {
			if (!sceneUsed_[s]) {
				json_array_append_new(scenes, json_null());
				continue;
			}
			json_t* vals = json_array();
			for (int i = 0; i < kKnobs; i++)
				json_array_append_new(vals, json_real(scenes_[s][i]));
			json_array_append_new(scenes, vals);
		}
		json_object_set_new(rootJ, "scenes", scenes);
		// The lanes are saved by the base class, with those of every instrument.
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		if (json_t* v = json_object_get(rootJ, "energy"))
			energy_ = math::clamp(static_cast<float>(json_real_value(v)), 0.f, 1.f);
		if (json_t* maps = json_object_get(rootJ, "maps")) {
			for (int i = 0; i < kKnobs && i < static_cast<int>(json_array_size(maps)); i++) {
				json_t* m = json_array_get(maps, i);
				json_t* mid = json_object_get(m, "moduleId");
				json_t* pid = json_object_get(m, "paramId");
				savedModule_[i] = mid ? json_integer_value(mid) : -1;
				savedParam_[i] = pid ? static_cast<int>(json_integer_value(pid)) : 0;
			}
			restorePending_.store(true, std::memory_order_release);
		}
		if (json_t* scenes = json_object_get(rootJ, "scenes"))
			for (int s = 0; s < kScenes && s < static_cast<int>(json_array_size(scenes)); s++) {
				json_t* vals = json_array_get(scenes, s);
				sceneUsed_[s] = vals && json_is_array(vals);
				if (sceneUsed_[s])
					for (int i = 0; i < kKnobs && i < static_cast<int>(json_array_size(vals)); i++)
						scenes_[s][i] = static_cast<float>(json_real_value(json_array_get(vals, i)));
			}
		// A patch saved before the lanes moved to the base class: one value per
		// tick, up to 16 bars. (A newer patch has none here; its own lanes are
		// read after this, and replace everything.)
		if (json_t* lanes = json_object_get(rootJ, "lanes")) {
			static float points[kLegacyLaneTicks];
			for (int i = 0; i < kKnobs && i < static_cast<int>(json_array_size(lanes)); i++) {
				json_t* lane = json_array_get(lanes, i);
				if (!lane || !json_is_object(lane))
					continue;
				int len = static_cast<int>(json_integer_value(json_object_get(lane, "length")));
				json_t* pts = json_object_get(lane, "points");
				if (len <= 0 || len > kLegacyLaneTicks || !pts)
					continue;
				for (int t = 0; t < len; t++)
					points[t] = t < static_cast<int>(json_array_size(pts)) ? static_cast<float>(json_real_value(json_array_get(pts, t))) : 0.f;
				play_.importLane(i, len, points, json_boolean_value(json_object_get(lane, "muted")));
			}
		}
	}

	// --- UI thread ---------------------------------------------------------------------------
	void bind(int i, int64_t moduleId, int paramId) {
		ParamHandle& h = handles_[i];
		if (h.moduleId == moduleId && (moduleId < 0 || h.paramId == paramId))
			return;  // identical binding: re-asserting it would drop it
		APP->engine->updateParamHandle(&h, moduleId, paramId, true);
	}

	void uiStep(float dt) {
		if (restorePending_.exchange(false, std::memory_order_acq_rel))
			for (int i = 0; i < kKnobs; i++)
				bind(i, savedModule_[i], savedParam_[i]);
		uint32_t unmap = unmapMask_.exchange(0, std::memory_order_acq_rel);
		for (int i = 0; i < kKnobs; i++)
			if (unmap & (1u << i))
				bind(i, -1, 0);
		int learn = learnSlot_.load(std::memory_order_acquire);
		if (learn >= 0) {
			Widget* w = APP->event->getSelectedWidget();
			if (auto* pw = dynamic_cast<ParamWidget*>(w))
				if (pw->module && pw->module != this && pw->module->id >= 0) {
					bind(learn, pw->module->id, pw->paramId);
					learnSlot_.store(-1, std::memory_order_release);
					APP->event->setSelectedWidget(nullptr);
				}
		}
#ifdef PUSHRACK_APP
		appcore::Touch hand;  // LEARN takes a setting turned on any page of the window, or on the Push
		const bool turnedOne = appcore::Touched::get().since(handSeen_, hand);
		if (learn >= 0 && learn == learnWas_ && turnedOne && hand.how == core::MK_PARAM && hand.module != id && hand.key >= 0) {
			bind(learn, hand.module, hand.key);
			learnSlot_.store(-1, std::memory_order_release);
		}
		learnWas_ = learn;
		if (learn < 0)
			learnByPage_.store(false, std::memory_order_relaxed);
#endif
		textTimer_ += dt;
		if (textTimer_ < 0.1f)
			return;
		textTimer_ = 0.f;
		int back = 1 - textFront_.load(std::memory_order_relaxed);
		// The machine next door, as the audio thread found it: the module is
		// asked from the engine by its id, never taken from the other thread.
		const knobsmap::Machine* machine = machineShown_.load(std::memory_order_relaxed);
		uint32_t machineMask = machineMaskShown_.load(std::memory_order_relaxed);
		Module* next = machine ? APP->engine->getModule(machineModuleId_.load(std::memory_order_relaxed)) : nullptr;
		if (next && !(next->model && next->model->slug == machine->model))
			next = nullptr;
		for (int i = 0; i < kKnobs; i++) {
			Module* m = handles_[i].module;
			int p = handles_[i].paramId;
			bool fromMachine = !m && next && ((machineMask >> i) & 1);
			if (fromMachine) {
				m = next;
				p = machine->controls[i].paramId;
			}
			ParamQuantity* q = m && p >= 0 && p < static_cast<int>(m->paramQuantities.size()) ? m->paramQuantities[p] : nullptr;
			if (!q || !m) {
				labelBuf_[back][i][0] = valueBuf_[back][i][0] = moduleBuf_[back][i][0] = 0;
				continue;
			}
			// A control of the table has its own short name, made for the display.
			std::string label = fromMachine ? machine->controls[i].label : q->getLabel();
			std::string value = q->getDisplayValueString() + q->getUnit();
			std::string mod = fromMachine ? machine->title : m->model ? m->model->name : "?";
			std::snprintf(labelBuf_[back][i], kTextLen + 1, "%.*s", kTextLen, label.c_str());
			std::snprintf(valueBuf_[back][i], kTextLen + 1, "%.*s", kTextLen, value.c_str());
			std::snprintf(moduleBuf_[back][i], kTextLen + 1, "%.*s", kTextLen, mod.c_str());
		}
		textFront_.store(back, std::memory_order_release);
	}
};

#ifdef PUSHRACK_APP
/// What the eight turn, before and after, in the Undo of the window.
struct KnobsTurn : history::ModuleAction {
	struct All {
		int64_t module[kKnobs];
		int param[kKnobs];
	};
	All was, now;
	static All of(const Knobs* m) {
		All a;
		for (int i = 0; i < kKnobs; i++)
			a.module[i] = m->handles_[i].moduleId, a.param[i] = m->handles_[i].paramId;
		return a;
	}
	void put(const All& a) const {
		if (auto* m = dynamic_cast<Knobs*>(APP->engine->getModule(moduleId)))
			for (int i = 0; i < kKnobs; i++)
				m->bind(i, a.module[i], a.param[i]);
	}
	void undo() override { put(was); }
	void redo() override { put(now); }
	static void done(const Knobs* m, const All& before) {
		auto* a = new KnobsTurn;
		a->name = "what the KNOBS turn";
		a->moduleId = m->id;
		a->was = before;
		a->now = of(m);
		APP->history->push(a);
	}
};
/// One of the eight kept settings, before and after.
struct KnobsKept : history::ModuleAction {
	Knobs::Kept was, now;
	void put(const Knobs::Kept& k) const {
		if (auto* m = dynamic_cast<Knobs*>(APP->engine->getModule(moduleId)))
			m->keeps_.push(k);
	}
	void undo() override { put(was); }
	void redo() override { put(now); }
};
struct KnobsWidget : InstrumentPanel, appcore::Does {
	history::ParamChange* turn_ = nullptr;  // the last one its page made: the gesture may go on (only compared)
	double turnAt_ = 0.0;
	/// The place `s` takes the eight values (`on`), or is empty again.
	static void keepAt(Knobs* m, int s, bool on) {
		auto* a = new KnobsKept;
		a->name = on ? "keep the eight KNOBS" : "a kept setting of KNOBS cleared";
		a->moduleId = m->id;
		a->was.s = a->now.s = s;
		a->was.used = m->sceneUsed_[s];
		a->now.used = on;
		for (int k = 0; k < kKnobs; k++)
			a->was.v[k] = m->scenes_[s][k], a->now.v[k] = on ? m->scaled_[k] : 0.f;
		APP->history->push(a);
		a->put(a->now);
	}
	/// Knob `i` turned on its page, to `v` 0..1: one Undo a gesture.
	void turnTo(Knobs* m, int i, float v) {
		int p = -1;
		Module* to = m->turns(i, p);
		ParamQuantity* q = m->turned(i);
		if (!to || !q)
			return;
		history::State& h = *APP->history;
		const double t = system::getTime();
		const float value = q->snapEnabled ? std::round(q->minValue + (q->maxValue - q->minValue) * v) : q->minValue + (q->maxValue - q->minValue) * v;
		auto* a = turn_ && h.actionIndex > 0 && h.actions[h.actionIndex - 1] == turn_ && t - turnAt_ < 1.0 ? dynamic_cast<history::ParamChange*>(h.actions[h.actionIndex - 1]) : nullptr;
		if (!a || a->moduleId != to->id || a->paramId != p) {
			a = new history::ParamChange;
			a->name = "a knob of KNOBS";
			a->moduleId = to->id;
			a->paramId = p;
			a->oldValue = q->getValue();
			h.push(a);
			turn_ = a;
		}
		a->newValue = value;
		turnAt_ = t;
		m->ask(Knobs::ASK_TURN, i, static_cast<int>(std::lround(v * 10000.f)));
	}
	static Instrument* machineOf(const char* number) {
		Instrument* who = nullptr;
		const long long id = std::atoll(number);
		core::Registry::get().forEach([&](Instrument* inst) {
			if (static_cast<long long>(inst->id) == id)
				who = inst;
		});
		return who;
	}
	/// The hands on its page. `n`: a value or a place; `word`: the knob, 0 to 7, and the rest.
	bool pageHand(Knobs* m, const char* verb, const char* word, int n, bool& done, std::string& said) {
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		done = true;
		if (is("state"))
			return said = m->pageState(), true;
		if (is("curves"))
			return said = m->pageMoves(), true;
		if (is("settings")) {
			Instrument* who = machineOf(word);
			return said = who ? Knobs::settingsOf(who) : "[]", true;
		}
		if (is("rec"))
			return m->ask(Knobs::ASK_REC), true;
		if (is("recall") || is("keepat") || is("drop")) {
			if (n < 0 || n >= kScenes)
				return done = false, true;
			if (is("recall"))
				m->ask(Knobs::ASK_RECALL, n);
			else
				keepAt(m, n, is("keepat"));
			return true;
		}
		if (is("learn") || is("forget") || is("clear")) {  // the open knob: `n`
			if (n < 0 || n >= kKnobs)
				return done = false, true;
			if (is("learn")) {
				const bool on = m->learnSlot_.load() != n;
				m->learnByPage_.store(on, std::memory_order_relaxed);
				m->learnSlot_.store(on ? n : -1);
				return said = on ? "Now turn any knob, in any machine" : "It no longer waits", true;
			}
			if (is("clear")) {
				if (!m->movementBars(n))
					return said = "It has no movement", done = false, true;
				return m->ask(Knobs::ASK_CLEAR, n), said = "Cleared", true;
			}
			if (!m->learned(n))
				return said = m->turned(n) ? "The machine beside it gives it this one" : "It turns nothing", done = false, true;
			const KnobsTurn::All before = KnobsTurn::of(m);
			m->bind(n, -1, 0);
			KnobsTurn::done(m, before);
			return said = "Forgotten", true;
		}
		if (is("forgetall")) {
			const KnobsTurn::All before = KnobsTurn::of(m);
			for (int i = 0; i < kKnobs; i++)
				m->bind(i, -1, 0);
			KnobsTurn::done(m, before);
			return said = "Forgotten", true;
		}
		int i = -1, from = 0;
		if (is("turn") || is("lasts") || is("stop") || is("draw") || is("aim")) {
			if (std::sscanf(word, "%d %n", &i, &from) < 1 || i < 0 || i >= kKnobs)
				return done = false, true;
			const char* rest = word + from;
			if (is("turn"))
				turnTo(m, i, math::clamp(static_cast<float>(n) / 10000.f, 0.f, 1.f));
			else if (is("lasts"))
				m->ask(Knobs::ASK_LASTS, i, n);
			else if (is("stop"))
				m->ask(Knobs::ASK_STOP, i, n);
			else if (is("draw")) {  // "3 12 80ff..": from place 12
				Knobs::Drawn d;
				int at = 0, used = 0;
				if (std::sscanf(rest, "%d %n", &at, &used) < 1 || at < 0 || at >= core::PlayWrite::kDrawn)
					return done = false, true;
				d.knob = static_cast<uint8_t>(i);
				d.from = static_cast<uint8_t>(at);
				d.first = n != 0;
				unsigned v = 0;
				for (const char* c = rest + used; at + d.count < core::PlayWrite::kDrawn && std::sscanf(c, "%2x", &v) == 1; c += 2) {
					d.v[d.count++] = static_cast<uint8_t>(v);
					if (!c[1])
						break;
				}
				done = d.count > 0 && m->drawn_.push(d);
			}
			else {  // "3 <the machine> <its param>"
				long long id = -1;
				int p = -1;
				if (std::sscanf(rest, "%lld %d", &id, &p) != 2)
					return done = false, true;
				Module* to = APP->engine->getModule(id);
				if (!to || p < 0 || p >= static_cast<int>(to->paramQuantities.size()))
					return done = false, true;
				const KnobsTurn::All before = KnobsTurn::of(m);
				m->bind(i, id, p);
				KnobsTurn::done(m, before);
			}
			return true;
		}
		return false;
	}
	/// The buttons of its page.
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		Knobs* m = dynamic_cast<Knobs*>(module);
		if (!m)
			return false;
		bool done = false;
		if (pageHand(m, verb, word, n, done, said))
			return done;
		if (!std::strcmp(verb, "clearall")) {
			int lanes = 0;
			for (int i = 0; i < kKnobs; i++)
				lanes += m->movementBars(i) > 0;
			if (!lanes)
				return said = "No movement to clear", false;
			m->ask(Knobs::ASK_CLEAR_ALL);
			return said = "Cleared", true;
		}
		if (!std::strcmp(verb, "keep")) {
			int s = 0;
			while (s < kScenes && m->sceneUsed_[s])
				s++;
			if (s == kScenes)
				return said = "The eight places are full", false;
			keepAt(m, s, true);
			return said = string::f("Kept in %d", s + 1), true;
		}
		if (!std::strcmp(verb, "take")) {  // what the eight encoders of the machine it is with turn now, on the knobs that have nothing
			if (m->machineModuleId_.load(std::memory_order_relaxed) >= 0)
				return said = "It has them already", true;
			const int64_t id = m->hostId_.load(std::memory_order_relaxed);
			Instrument* host = id >= 0 ? dynamic_cast<Instrument*>(APP->engine->getModule(id)) : nullptr;
			if (!host)
				return said = "No machine beside it", false;
			int took = 0, left = 0;
			const KnobsTurn::All before = KnobsTurn::of(m);
			for (int i = 0; i < kKnobs; i++) {
				if (m->learned(i))
					continue;
				left++;
				const int t = host->appParamTargets() ? host->autoTarget(i) : -1;
				if (!host->appParam(t))
					continue;
				m->bind(i, id, t);
				took++;
			}
			if (!left)
				return said = "The eight are taken: forget one first", false;
			if (!took)
				return said = std::string(host->pushName()) + ": nothing to take on this page", false;
			KnobsTurn::done(m, before);
			return said = string::f("%d taken", took), true;
		}
		return false;
	}
#else
struct KnobsWidget : InstrumentPanel {
#endif
	KnobsWidget(Knobs* module)
		: InstrumentPanel(module, cernes::guestGeom::kHpKnobs, PanelSpec{
			"KNOBS", 0xFFE23C,
			"8 parameters of any module, encoders, pads, automation",
			false,
			"map a knob: lower-row button, then click the knob in Rack",
			{
				"Learn: press a lower-row button on the Push (it blinks red), then click any knob, "
				"slider or switch in the rack. That parameter now belongs to the encoder of that "
				"column. Right-click the panel for the same.",
				"Next to a machine it knows (Space Echo, Polysix, SH-101, MS-20, SEM, Easel, CR-78, TR-606, "
				"Subharmonicon, Labyrinth, the pedals and the studio effects), the encoders nobody learned take "
				"its eight most played controls by themselves. What you learn by hand wins.",
				"Encoders turn the 8 parameters (Shift = finer). The pad columns are a fader wall for "
				"the same 8: tap a row for a value; hold the pad and let go and the value springs "
				"back (a throw).",
				"Automation: the Automation button (or New) arms, recording starts at the next bar, every "
				"encoder you turn writes its own lane, the button again stops. The lane's length comes from "
				"the gesture (1 to 128 bars; Fixed Length + a scene button sets it beforehand) and loops with "
				"the bars; the hand wins while you turn. Lower-row tap = mute the lane, Delete + lower = clear "
				"it (or forget the mapping), Automation held + lower = loop / once / muted, Undo = the lanes before.",
				"Scene buttons = 8 snapshots of the 8 values: hold 1 s to store, tap to recall on the "
				"next bar. The CV outputs follow the values (0..10 V).",
			},
			{
				// (CERNES) the eight values in two rows of four, the poly bus beside them
				{"VALUES  0-10 V", {
					{Knobs::CV_OUTPUT + 0, "1"}, {Knobs::CV_OUTPUT + 1, "2"}, {Knobs::CV_OUTPUT + 2, "3"}, {Knobs::CV_OUTPUT + 3, "4"},
					{Knobs::CV_OUTPUT + 4, "5"}, {Knobs::CV_OUTPUT + 5, "6"}, {Knobs::CV_OUTPUT + 6, "7"}, {Knobs::CV_OUTPUT + 7, "8"},
				}, 4},
				{"ALL", {
					{Knobs::POLY_OUTPUT, "×8", JackKind::Poly},
				}},
			}, cernes::kIdKnobs, "SH-101: 8/8 mapped, 3 lanes"}) {}

	void step() override {
		InstrumentPanel::step();
		if (auto* m = dynamic_cast<Knobs*>(module)) {
#ifdef PUSHRACK_APP
			const bool waits = m->learnSlot_.load() >= 0;
			const KnobsTurn::All before = KnobsTurn::of(m);
#endif
			m->uiStep(APP->window->getLastFrameDuration());
#ifdef PUSHRACK_APP
			const KnobsTurn::All after = KnobsTurn::of(m);
			if (waits && std::memcmp(&before, &after, sizeof(after)) != 0)
				KnobsTurn::done(m, before);
#endif
		}
	}

	void appendContextMenu(Menu* menu) override {
		InstrumentPanel::appendContextMenu(menu);
		auto* m = dynamic_cast<Knobs*>(module);
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Mappings"));
		int front = m->textFront_.load();
		for (int i = 0; i < kKnobs; i++) {
			std::string right = m->moduleBuf_[front][i][0] ? std::string(m->moduleBuf_[front][i]) + " / " + m->labelBuf_[front][i] : "empty";
			menu->addChild(createSubmenuItem(string::f("Knob %d", i + 1), right, [m, i](Menu* sub) {
				sub->addChild(createMenuItem("Learn (then click a knob in the rack)", "", [m, i]() { m->learnSlot_.store(i); }));
				sub->addChild(createMenuItem("Forget", "", [m, i]() { m->unmapMask_.fetch_or(1u << i); }, !m->learned(i)));
#ifdef PUSHRACK_APP
				const bool moves = m->movementBars(i) > 0;
				sub->addChild(createSubmenuItem("Its movement lasts", moves ? string::f("%d", m->movementBars(i)) : "none", [m, i, moves](Menu* bars) {
					for (int b : {1, 2, 4, 8, 16})
						bars->addChild(createCheckMenuItem(b == 1 ? "1 bar" : string::f("%d bars", b), "", [m, i, b]() { return m->movementBars(i) == b; },
						                                   [m, i, b]() { m->ask(Knobs::ASK_LASTS, i, b); }, !moves));
				}));
				sub->addChild(createCheckMenuItem("Stop its movement", "", [m, i]() { return m->movementStopped(i); },
				                                  [m, i]() { m->ask(Knobs::ASK_STOP, i, m->movementStopped(i) ? 0 : 1); }, !moves));
				sub->addChild(createMenuItem("Clear its movement", "", [m, i]() { m->ask(Knobs::ASK_CLEAR, i); }, !moves));
#endif
			}));
		}
	}
};

Model* modelKnobs = createModel<Knobs, KnobsWidget>("Knobs");
