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
			learnSlot_.store(-1);
		}
	}

	// --- audio-rate ------------------------------------------------------------------
	void processAudio(const ProcessArgs& args) override {
		frame_++;
		now_ = frame_ * static_cast<double>(args.sampleTime);
		lookNextDoor();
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

struct KnobsWidget : InstrumentPanel {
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
		if (auto* m = dynamic_cast<Knobs*>(module))
			m->uiStep(APP->window->getLastFrameDuration());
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
			}));
		}
	}
};

Model* modelKnobs = createModel<Knobs, KnobsWidget>("Knobs");
