// Push SEVE — the global modulation of the rack, played from the Push.
//
// The Rack side only: the 256 params (sixteen sources x eight settings and
// eight steps; the first eight sources first, as before: their numbers stay), the jacks, the ParamHandles of its own targets, the patch,
// the panel. The sources, the scenes, GEN / MUTATE and every gesture are in
// machines/seve/ (Rack-free, tested): Sources.hpp, PushSeve.hpp.
//
// Where the modulation goes:
//   * the original machines (FORET, RACINE, CANOPEE, CHANT, ROSEE, BRUME,
//     ORAGE, RECOLTE, ECORCE, SPORE, FRICHE): SEVE's eight sources are common
//     sources of their routes of MOD (core/ModIn.hpp, MSRC_SEVE1..8, read from
//     the rack bus core/RackMod.hpp). LEARN at the Push makes the routes there.
//   * any other module: targets of SEVE's own (ParamHandle, 8 a source),
//     learnt from a replica's Device page at the Push or with the mouse (the
//     panel's LEARN, then touch a knob). The value follows the hand.
// Jacks: IN (what FOLLOW hears when set to IN), TRIG (starts the envelopes set
// to TRIG IN), RESET (every phase from the start); a CV OUT a source (+-5 V).
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#ifdef PUSHRACK_APP
#include "../core/AppSpot.hpp"
#endif
#include "../core/FbCache.hpp"
#include "../core/PaintCache.hpp"
#include "../core/SongLink.hpp"
#include "../core/SpscQueue.hpp"
#include "../core/VoiceBus.hpp"
#include "../core/cernes/SeveGeom.hpp"
#include "../facades/Look.hpp"
#include "../facades/LiveMenu.hpp"
#include "../machines/seve/PushSeve.hpp"
#include "../machines/seve/SeveApp.hpp"
#include "../facades/SeveSheet.hpp"  // (app) its page

#include <memory>
#include <string>
#include <vector>

struct Seve;

/// The value of a setting written in the Push's words (the Rack tooltip).
struct SeveQuantity : engine::ParamQuantity {
	std::string getDisplayValueString() override;
};
/// (02/12) TYPE. CURVE (6) is one past its maximum (SEQ, as before): what is
/// saved or moved over 0..1 (a lane, a macro, a mapping, Randomize) keeps the
/// six types where they were, and never makes a CURVE. The patch, the panel
/// and the Push set it as any type.
// (lot 0812H, modules) TURING (7) past CURVE, the same way.
struct SeveTypeQuantity : engine::SwitchQuantity {
	bool curve(float v) const { return v > static_cast<float>(seve::T_CURVE) - 0.5f; }
	void setCurve(float v) {
		if (module)
			module->params[paramId].setValue(static_cast<float>(seve::typeOf(v)));
	}
	void setValue(float v) override {
		if (curve(v))
			setCurve(v);
		else
			engine::SwitchQuantity::setValue(v);
	}
};

struct Seve : Instrument, pushseve::AppPage {
	static constexpr int kOuts = seve::kColumns;  // (app_seve) CV OUT 1-8; 9-16 are on the bus
	enum ParamId { ENUMS(SET_PARAM, seve::kParams), PARAMS_LEN };
	enum InputId { IN_INPUT, TRIG_INPUT, RESET_INPUT, INPUTS_LEN };
	enum OutputId { ENUMS(CV_OUTPUT, kOuts), OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	std::unique_ptr<pushseve::Surface> surface_;
	engine::ParamHandle handles_[pushseve::kTargets];
	SpscQueue<pushseve::TargetAsk, 64> targetAsks_;  // the panel (UI) -> process()
	SpscQueue<pushseve::CurveAsk, 64> curveAsks_;    // (02/12) its mouse on a curve
	seve::CurveLink<seve::kSources> curves_;         // (02/12) the curves, for the panel and the save
	int curveCountdown_ = 0;
	// (app_seve) the page of the application: what it asks, what it reads.
	SpscQueue<pushseve::AppAsk, 256> appAsks_;
	pushseve::WordLink<pushseve::Beside> beside_;
	std::atomic<float> playsAt_[seve::kSources] = {};
	std::atomic<bool> inUse_{true};  // (the app) a route, a target, a jack: else the sources run at 750 Hz
	int span_ = kBlock;              // samples between two steps of the sources
	uint32_t fast_ = 0;              // the sources drawn between the steps (PACE)
	uint32_t voiceMask_ = 0, noteMask_ = 0;  // the machines FOLLOW and ENV NOTES hear
	float outNow_[seve::kSources] = {};
	std::atomic<uint64_t> unbind_{0};               // process() -> the panel: these handles to free
	std::atomic<int> learnAsk_{-2};                 // the panel's LEARN key: a source (-1 = off)
	std::atomic<int> sceneAsk_{-1};
	std::atomic<int> genAsk_{-1};  // (v4 balayage) the menu: GEN in a style (0..kStyles-1), kMutateAsk = MUTATE
	static constexpr int kMutateAsk = 1000;
	dsp::SchmittTrigger trigIn_, resetIn_;
	int64_t voiceSeen_[core::kRackMachines] = {};
	int64_t earSeen_[core::kRackMachines] = {};  // (lot 29) the looks at the others, one a sample in turn
	int earAt_ = 0;
	int voiceSame_[core::kRackMachines] = {};
	uint32_t saidSeen_ = 0;
	int targetCountdown_ = 0;
	static constexpr int kBlock = 4;  // the sources run every 4 samples
	int block_ = 0;
	uint32_t lucSeen_ = 0;    // (corr flux F18) LUCIOLE's beat seen
	int lucStill_ = 1 << 20;  // samples it stood still (capped)
	float inPeak_ = 0.f;
	float voicePeak_[core::kRackMachines] = {};
	// (lot2012 console2) ENV NOTES: the notes each machine an ENV listens to started
	// (its line on core/LineBus.hpp: a gate that rises, or a new note number under a held gate).
	uint32_t noteCount_[core::kRackMachinesV6] = {};
	float noteGate_[core::kRackMachinesV6][core::kLinkVoices] = {};
	uint16_t noteSerial_[core::kRackMachinesV6][core::kLinkVoices] = {};
	bool trigLatch_ = false;
	// A patch or a set recalled (dataFromJson, maybe under the engine's lock
	// while it plays): the handles are bound again on the UI thread, never there.
	int64_t pendModule_[pushseve::kTargets] = {};
	int pendParam_[pushseve::kTargets] = {};
	std::atomic<bool> pendBind_{false};
	// (v10 console) An Undo that brings targets back: these handles are bound
	// again (or freed, module -1) on the UI thread. The values are written
	// before the bit is set; the UI clears the bit before it reads them.
	std::atomic<int64_t> backModule_[pushseve::kTargets] = {};
	std::atomic<int> backParam_[pushseve::kTargets] = {};
	std::atomic<uint64_t> rebind_{0};
	/// Audio thread: handle `i` to free (a rebind still waiting is let go).
	void askUnbind(int i) {
		rebind_.fetch_and(~(1ull << i), std::memory_order_acq_rel);
		unbind_.fetch_or(1ull << i, std::memory_order_acq_rel);
	}
	/// Audio thread: what Undo put back (the surface's restoreTarget()).
	void takeTargetsBack() {
		pushseve::Surface& s = *surface_;
		if (!s.targetsBack)
			return;
		s.targetsBack = false;
		for (int i = 0; i < pushseve::kTargets; i++) {
			pushseve::Surface::TargetBack& b = s.targetBack[i];
			if (!b.rebind)
				continue;
			if (b.writeBack >= 0.f)
				if (engine::ParamQuantity* q = quantityOf(handles_[i]))
					q->setScaledValue(b.writeBack);
			b = pushseve::Surface::TargetBack();
			bool used = s.target[i].t.used();
			backModule_[i].store(used ? s.target[i].module : -1, std::memory_order_relaxed);
			backParam_[i].store(used ? s.target[i].param : 0, std::memory_order_relaxed);
			unbind_.fetch_and(~(1ull << i), std::memory_order_acq_rel);
			rebind_.fetch_or(1ull << i, std::memory_order_acq_rel);
		}
	}
	int learnPublished_ = -1;
	uint32_t learnTurns_ = 0;  // (corrmod, M12)
	float learnIdle_ = 0.f;
	/// What the panel draws, published at the redraw.
	struct Shown {
		float value[seve::kSources] = {};
		int learning = -1;
		int sel = 0;
		int now = -1;
		bool frozen = false;
		int targets[seve::kSources] = {};
		int routes[seve::kSources] = {};
		float curveAt[seve::kSources] = {};  // (02/12) where each CURVE reads, < 0: ONCE, at rest
		int curvePoint = 0;                  // the point chosen at the Push (of `sel`)
	};
	Shown shown_[2];
	std::atomic<int> shownFront_{0};
	/// The scope of each source, written at the redraw (60 Hz): the last 48 values.
	static constexpr int kScope = 48;
	float scope_[seve::kSources][kScope] = {};
	std::atomic<int> scopeAt_{0};

	Seve() {
		surface_ = std::make_unique<pushseve::Surface>();
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		using namespace seve;
		static const char* const kKnobNames[kKnobs] = {"Type", "Rate", "Shape", "Depth", "Offset", "Smooth", "Phase / trig / length", "Aux"};
		for (int s = 0; s < kSources; s++) {
			for (int k = 0; k < kKnobs; k++) {
				std::string name = string::f("SEVE %d %s", s + 1, kKnobNames[k]);
				int id = SET_PARAM + pid(s, k);
				if (k == K_TYPE)
					configSwitch<SeveTypeQuantity>(id, 0.f, kTypeMappedMax, Settings::defOf(pid(s, k)), name,
					                               {"LFO", "FREE", "ENV", "RANDOM", "FOLLOW", "SEQ", "CURVE", "TURING", "COMBO", "WOGGLE", "FRIENDS", "DEJAVU", "MUSE", "SHIFT", "GRID", "SLOPE"});
				else
					configParam<SeveQuantity>(id, Settings::minOf(k), Settings::maxOf(k), Settings::defOf(pid(s, k)), name);
			}
			for (int i = 0; i < kSteps; i++)
				configParam<SeveQuantity>(SET_PARAM + stepPid(s, i), -1.f, 1.f, Settings::defOf(stepPid(s, i)), string::f("SEVE %d step %d", s + 1, i + 1));
			if (s < kOuts)
				configOutput(CV_OUTPUT + s, string::f("SEVE %d (+-5 V)", s + 1));
		}
		configInput(IN_INPUT, "IN: what a FOLLOW source set to IN hears");
		configInput(TRIG_INPUT, "TRIG: starts the envelopes set to TRIG IN");
		configInput(RESET_INPUT, "RESET: every source from the start of its cycle");
		for (engine::ParamHandle& h : handles_) {
			h.color = nvgRGB(0xE8, 0x9A, 0xD0);
			APP->engine->addParamHandle(&h);
		}
		curves_.publish(surface_->set.curve);
	}
	~Seve() override {
		for (engine::ParamHandle& h : handles_)
			APP->engine->removeParamHandle(&h);
	}
	/// (v6, V3) Bypassed: its targets of its own back to their centre; on again,
	/// the centre taken from where they are.
	void onBypass(const BypassEvent& e) override {
		pushseve::Surface& s = *surface_;
		for (int i = 0; i < pushseve::kTargets; i++)
			if (s.target[i].t.used() && s.target[i].t.primed)
				if (engine::ParamQuantity* q = quantityOf(handles_[i]))
					q->setScaledValue(s.target[i].t.base);
		Instrument::onBypass(e);
	}
	void onUnBypass(const UnBypassEvent& e) override {
		pushseve::Surface& s = *surface_;
		for (int i = 0; i < pushseve::kTargets; i++)
			s.target[i].t.primed = false;
		Instrument::onUnBypass(e);
	}
	bool secondSaid_ = false;
	void onRemove(const RemoveEvent& e) override {
		// (v6, V3) its targets of its own back to their centre (they stayed on
		// the value modulated).
		pushseve::Surface& s = *surface_;
		for (int i = 0; i < pushseve::kTargets; i++)
			if (s.target[i].t.used() && s.target[i].t.primed)
				if (engine::ParamQuantity* q = quantityOf(handles_[i]))
					q->setScaledValue(s.target[i].t.base);
		core::RackMod::get().releaseSeve(id);
		Instrument::onRemove(e);
	}

	// --- Instrument ---------------------------------------------------------------------
	const char* pushName() const override { return "SEVE"; }
	push::PushColor pushColor() const override { return push::PushColor::Pink; }
	push::ButtonColor slotColor() const override { return push::ButtonColor::Red; }
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	const char* rateAbsent() const override { return "each source has its own RATE"; }
	int ownDevicePages() const override { return 1 + pushseve::kDevPages; }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override { surface_->devicePage(page); }
	const core::TabSet* deviceTabs() const override { return &pushseve::kTabs; }
	void legend(core::Legend& l, bool shiftLayer) const override { surface_->legend(l, shiftLayer); }
	bool surfaceLegend(bool shiftLayer) const override {
		(void) shiftLayer;
		return true;
	}
	int autoTarget(int encoder) const override {
		if (surface_->encPage() != pushseve::kPageSource || encoder < 0 || encoder >= seve::kKnobs)
			return -1;
		// (02/12) On a CURVE: PLAY, TRIG and SYNC are no params; TYPE has no
		// place over 0..1 (PAGE MUTATE or a lane would turn it to SEQ).
		if (surface_->set.type(surface_->sel) == seve::T_CURVE
		    && (encoder == seve::K_TYPE || encoder == seve::K_SHAPE || encoder == seve::K_PHASE || encoder == seve::K_AUX))
			return -1;
		if (surface_->set.type(surface_->sel) >= seve::T_TURING && encoder == seve::K_TYPE)  // (lot 0812H) past 0..1 too
			return -1;
		return SET_PARAM + seve::pid(surface_->set.homeOf(surface_->sel, encoder), encoder);
	}
	// (02/12) TYPE: over the six types of before, CURVE past the end (an Undo
	// of its value brings it back).
	static bool typeParam(int target) {
		return target >= SET_PARAM && target < SET_PARAM + seve::kParams && (target - SET_PARAM) % seve::kPerSource == seve::K_TYPE;
	}
	float autoRead(int target) const override {
		return typeParam(target) ? seve::typeToNorm(params[target].value) : Instrument::autoRead(target);
	}
	float tempParam(int t, float x) const override { return typeParam(t) ? seve::typeFromNorm(x) : Instrument::tempParam(t, x); }
	float* tempCell(int t) override { return t >= SET_PARAM && t < SET_PARAM + seve::kParams ? &surface_->set.v[t - SET_PARAM] : nullptr; }  // (corrjeu) TEMP
	void autoWrite(int target, float value) override {
		if (!typeParam(target)) {
			Instrument::autoWrite(target, value);
			return;
		}
		float v = seve::typeFromNorm(value);
		if (params[target].getValue() != v)
			params[target].setValue(v);
	}
	// Its scenes, for Session (32: one a rack scene).
	int patternCount() const override { return pushseve::kScenes; }
	int currentPattern() const override { return surface_->now; }
	int queuedPattern() const override { return surface_->queued; }
	uint32_t usedPatterns() const override { return surface_->used; }
	bool patternSilent() const override { return false; }  // it always gives something
	bool rackCopyHas() const override { return true; }
	bool rackCopyFromHas() const override { return true; }
	void rackCopyScene(int scene) override {
		if (!surface_->dirty)
			readPanel();
		surface_->copyScene(scene);
	}
	void rackCopySceneFrom(int from, int to) override {
		if (!surface_->dirty)
			readPanel();
		surface_->copySceneFrom(from, to);
	}
	void rackClearScene(int scene) override {
		if (!surface_->dirty)
			readPanel();
		surface_->clearScene(scene);
	}
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }
	void liveTurn(int slot, int delta, bool fine) override {
		if (!surface_->dirty)
			readPanel();
		surface_->liveEncoder(slot, delta, fine);
		if (surface_->dirty)
			writePanel();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}
	void selectPattern(int pattern) override { surface_->askScene(pattern, false, ctx()); }
	void launchPattern(int pattern) override { surface_->askScene(pattern, true, ctx()); }
	// (lot1512 surface) The rack crossfader (core/RackXfade.hpp): the sources slide
	// to their scene in rack scene B (the depths, offsets and steps by hand).
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override {
		readPanel();
		surface_->rackXfade(pattern, x);
		writePanel();
	}
	void onRackXfadeEnd(int how) override {
		readPanel();
		surface_->rackXfadeEnd(how);
		writePanel();
	}
	bool reloadStoredScene(int scene) override {
		if (scene < 0 || scene >= pushseve::kScenes || !((surface_->used >> scene) & 1u))
			return false;
		bool as = surface_->autoStore;
		surface_->autoStore = false;
		surface_->askScene(scene, true, ctx());
		surface_->autoStore = as;
		writePanel();
		return true;
	}
	bool rackGenHas() const override { return true; }
	bool genInProgress() const override { return surface_->genBar.waiting(); }
	void rackGen(uint32_t seed, int style, float amount, const char* label) override {
		(void) amount;
		(void) label;
		readPanel();
		if (seed)
			surface_->dice = seed;
		if (style >= 0)
			surface_->style = style % pushseve::kStyles;
		surface_->genPress();
		writePanel();
		sayAll();
	}
	// (lot 0812F, scenes) The scene held that does not play: its sources drawn
	// there, not played (SEVE has no NOTES / SOUND: the target ALL only).
	bool rackIntoHas() const override { return true; }
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		readPanel();
		if (seed)
			surface_->dice = seed;
		if (style >= 0)
			surface_->style = style % pushseve::kStyles;
		const bool done = surface_->genInto(pattern);
		writePanel();
		sayAll();
		if (!done)
			rackGen(seed, style, -1.f, "rack GEN");
	}
	// (lot 0812C, genrack) The style of the rack by SEVE's names (PSY ROLL is its FULL-ON, TEK PUMP its TECHNO).
	int rackStyleCount() const override { return pushseve::kStyles; }
	const char* rackStyleName(int i) const override { return pushseve::kStyleNames[i]; }
	// (lot 1212 styles) LIBERTE: Shift + New held + encoder 8 (Instrument), used by each GEN.
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { surface_->genLiberty = amount; }
	void newSpent() override { surface_->newUsed = true; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	bool libertyFree() const override { return surface_->style == pushseve::GS_FREE; }  // (lot2012 retourA)
	bool genPageShown() const override { return surface_->encPage() == pushseve::kPageGen; }  // (lot1512 surface) its GEN page (enc 6 too)
	void rackMutate(uint32_t seed, int kind, float amount, const char* label) override {
		(void) kind;
		(void) label;
		readPanel();
		if (seed)
			surface_->dice = seed;
		float was = surface_->mutateAmount;
		if (amount >= 0.f)
			surface_->mutateAmount = amount;
		surface_->mutatePress();
		surface_->mutateAmount = was;
		writePanel();
		sayAll();
	}
	void rackAnchor(const char* label) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourA)
		(void) label;
		readPanel();
		surface_->anchorPress();
		rackIdleIfNoKeep(stamp);  // (lot2012 retourA) no anchor: idle (the rack's Undo leaves it)
		writePanel();
		sayAll();
	}

	pushseve::Ctx ctx() const {
		pushseve::Ctx c;
		c.running = running();
		c.tick = currentTick();
		c.shift = shiftHeld();
		return c;
	}
	void readPanel() {
		for (int i = 0; i < seve::kParams; i++)
			surface_->set.v[i] = params[SET_PARAM + i].getValue();
	}
	void writePanel() {
		for (int i = 0; i < seve::kParams; i++)
			if (params[SET_PARAM + i].getValue() != surface_->set.v[i])
				params[SET_PARAM + i].setValue(surface_->set.v[i]);
		surface_->dirty = false;
	}
	void sayAll() {
		if (surface_->saidCount != saidSeen_) {
			saidSeen_ = surface_->saidCount;
			flash("%s", surface_->said);
		}
	}
	void onFocusChanged(bool f) override {
		if (!f)
			surface_->releaseAll();
		else if (surface_->learning >= 0) {  // back on SEVE: LEARN done
			surface_->learnToggle(surface_->learning);
			sayAll();
		}
	}
	void onPushEvent(const push::PushEvent& e) override {
		readPanel();
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e, ctx());
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { surface_->capture(s); });
		if (surface_->dirty)
			writePanel();
		// (corr2 surface, S8) LIBERTE turned on the page: the Instrument's dose too (saved)
		if (surface_->libertyTurned) {
			surface_->libertyTurned = false;
			askLiberty(surface_->genLiberty);
		}
		sayAll();
	}

	/// The value of a param of another module (0..1), nullptr-safe.
	static engine::ParamQuantity* quantityOf(const engine::ParamHandle& h) {
		if (!h.module || h.paramId < 0 || h.paramId >= static_cast<int>(h.module->paramQuantities.size()))
			return nullptr;
		return h.module->paramQuantities[h.paramId];
	}

	// --- (app_seve) the page of the application (UI thread) ---
	bool ask(const pushseve::AppAsk& a) override { return appAsks_.push(a); }
	bool askCurve(const pushseve::CurveAsk& a) override { return curveAsks_.push(a); }
	bool curve(int source, seve::Curve& out) const override { return source >= 0 && source < seve::kSources && curves_.read(source, out); }
	bool beside(pushseve::Beside& out) const override { return beside_.read(out); }
	float playsAt(int s) const override { return s >= 0 && s < seve::kSources ? playsAt_[s].load(std::memory_order_relaxed) : 0.f; }
	void words(int s, int k, char* name, size_t ns, char* value, size_t vs) const override { surface_->knobText(s, k, name, ns, value, vs); }
	bool target(int slot, int& source, float& depth, char* name, size_t size) const override {
		if (slot < 0 || slot >= pushseve::kTargets || !surface_->target[slot].t.used())
			return false;
		const pushseve::Target& t = surface_->target[slot];
		source = t.t.source;
		depth = t.t.depth;
		std::snprintf(name, size, "%.23s", t.name);
		return true;
	}
	void targetOff(int slot) override {
		pushseve::TargetAsk a;
		a.slot = slot;
		a.source = slot >= 0 && slot < pushseve::kTargets ? std::max(0, surface_->target[slot].t.source) : 0;
		a.remove = true;
		targetAsks_.push(a);
	}
	void targetTurn(int slot, float change) override {
		pushseve::TargetAsk a;
		a.slot = slot;
		a.source = slot >= 0 && slot < pushseve::kTargets ? std::max(0, surface_->target[slot].t.source) : 0;
		a.depth = change;
		targetAsks_.push(a);
	}
	void learn(int source) override { learnAsk_.store(source, std::memory_order_release); }
	int learning() const override { return core::RackMod::get().seveLearnOwner.load(std::memory_order_relaxed) == id ? core::RackMod::get().seveLearning() : -1; }
	void publishBeside() {
		const pushseve::Surface& s = *surface_;
		pushseve::Beside b;
		std::memset(static_cast<void*>(&b), 0, sizeof(b));
		std::memcpy(b.more, s.set.more, sizeof(b.more));
		std::memcpy(b.pulses, s.set.pulses, sizeof(b.pulses));
		std::memcpy(b.extra, s.set.extra, sizeof(b.extra));
		std::memcpy(b.pace, s.set.pace, sizeof(b.pace));
		std::memcpy(b.xFrom, s.set.xFrom, sizeof(b.xFrom));
		std::memcpy(b.xRate, s.set.xRate, sizeof(b.xRate));
		std::memcpy(b.xDepth, s.set.xDepth, sizeof(b.xDepth));
		b.sel = static_cast<uint8_t>(s.sel);
		b.frozen = s.eng.frozen;
		b.canUndo = s.undo.canUndo();
		b.canRedo = s.undo.canRedo();
		b.copied = static_cast<int8_t>(s.clipFrom);
		b.style = static_cast<uint8_t>(s.style);
		b.genAll = s.genAll;
		b.autoStore = s.autoStore;
		b.amount = s.mutateAmount;
		beside_.publish(b);
		for (int n = 0; n < seve::kSources; n++) {
			const seve::Source& o = s.eng.src[n];
			const int t = s.set.type(n);
			playsAt_[n].store(t == seve::T_CURVE ? (s.set.curve[n].once && !o.curveOn ? -1.f : o.curveShown) : t == seve::T_SEQ || t >= seve::T_MUSE ? o.seqPos : t == seve::T_FRIENDS ? static_cast<float>(s.eng.src[s.set.friendLead(n)].jf.at(0)) : static_cast<float>(o.phase),
			                  std::memory_order_relaxed);
		}
	}

	void processAudio(const ProcessArgs& args) override {
		// (app_seve) SEVE is always there in the application: what is only read by
		// the sources (the 256 params, the asks, the sounds followed) is read when
		// they step, one sample in kBlock, not at each.
		const bool step = ++block_ >= span_;
		if (step)
			stepAudio(args);
		betweenSteps(args, step);
	}
	void stepAudio(const ProcessArgs& args) {
		pushseve::Surface& s = *surface_;
		if (!s.dirty)
			readPanel();
		pushseve::Ctx c = ctx();
		// The panel's asks.
		s.takeLiveAsk();
		int la = learnAsk_.exchange(-2, std::memory_order_acq_rel);
		if (la >= -1) {
			if (la < 0 && s.learning >= 0)
				s.learnToggle(s.learning);
			else if (la >= 0)
				s.learnToggle(la);
		}
		int sa = sceneAsk_.exchange(-1, std::memory_order_acq_rel);
		if (sa >= 0)
			s.askScene(sa, true, c);
		int ga = genAsk_.exchange(-1, std::memory_order_acq_rel);
		if (ga == kMutateAsk)
			s.mutatePress();
		else if (ga >= 0 && ga < pushseve::kStyles) {
			s.style = ga;
			s.genPress();
		}
		pushseve::CurveAsk ca;  // (02/12)
		while (curveAsks_.pop(ca))
			s.takeCurveAsk(ca);
		pushseve::AppAsk aa;  // (app_seve)
		while (appAsks_.pop(aa))
			s.takeAppAsk(aa);
		pushseve::TargetAsk ta;
		while (targetAsks_.pop(ta)) {
			float now = 0.f;
			if (ta.slot >= 0 && ta.slot < pushseve::kTargets)
				if (engine::ParamQuantity* q = quantityOf(handles_[ta.slot]))
					now = q->getScaledValue();
			float wb = -1.f;
			int freed = s.takeTargetAsk(ta, now, wb);
			if (freed >= 0) {
				if (wb >= 0.f)
					if (engine::ParamQuantity* q = quantityOf(handles_[freed]))
						q->setScaledValue(wb);
				askUnbind(freed);
			}
		}
		if (s.clearTargetsAsk >= 0) {  // Delete + a source's top pad: its targets of its own off
			int src = s.clearTargetsAsk;
			s.clearTargetsAsk = -1;
			if (s.targetsOf(src) > 0)
				s.keep("SEVE %d targets off", src + 1);  // (v10)
			for (int i = 0; i < pushseve::kTargets; i++)
				if (s.target[i].t.source == src) {
					float wb = s.target[i].t.release();
					s.target[i].name[0] = 0;
					if (engine::ParamQuantity* q = quantityOf(handles_[i]))
						q->setScaledValue(wb);
					askUnbind(i);
				}
			s.say("SEVE %d: own targets off", src + 1);
		}
		takeTargetsBack();  // (v10) Undo
		// LEARN on the rack bus: the machines' encoders make routes of it.
		core::RackMod& rm = core::RackMod::get();
		// (corrmod, M12) It closes itself 30 s after it was opened or after the last turn it took.
		const uint32_t turns = rm.seveTurns.load(std::memory_order_relaxed);
		if (s.learning < 0 || s.learning != learnPublished_ || turns != learnTurns_) {
			learnTurns_ = turns;
			learnIdle_ = 0.f;
		}
		else if ((learnIdle_ += args.sampleTime * static_cast<float>(span_)) > 30.f)
			s.learnToggle(s.learning);
		if (s.learning != learnPublished_) {
			learnPublished_ = s.learning;
			if (s.learning >= 0) {
				rm.seveLearnOwner.store(id, std::memory_order_relaxed);
				rm.seveLearn.store(s.learning, std::memory_order_release);
			}
			else if (rm.seveLearnOwner.load(std::memory_order_relaxed) == id)
				rm.seveLearn.store(-1, std::memory_order_release);
		}
		const int span = block_;
		block_ = 0;
		readWorld(args);
		world(args, c, span);
		s.advance(args.sampleTime * static_cast<float>(span));
		voiceMask_ = noteMask_ = fast_ = 0;
		for (int n = 0; n < seve::kSources; n++) {
			const int type = s.set.type(n);
			if (type == seve::T_FOLLOW) {
				const int f = seve::followOf(s.set.at(n, seve::K_AUX));
				if (f >= seve::kFollowLast)
					voiceMask_ |= 1u << (core::kRackMachinesV6 + f - seve::kFollowLast);
				else if (f >= 2 && f < seve::kFollowMachines)
					voiceMask_ |= 1u << (f - 2);
			}
			else if (type == seve::T_ENV) {
				const int m = seve::envNoteMachine(s.set.at(n, seve::K_AUX));
				if (m >= 0)
					noteMask_ |= 1u << m;
			}
			if (s.set.paceFast(n))
				fast_ |= 1u << n;
		}
#ifdef PUSHRACK_APP
		span_ = inUse_.load(std::memory_order_relaxed) || rm.seveLearning() >= 0 ? kBlock : 16 * kBlock;
#endif
	}
	/// The world, every sample; the sources every kBlock samples (a modulation
	/// at 12 kHz: a quarter of the cost), the peaks of the sounds held meanwhile.
	void readWorld(const ProcessArgs& args) {
		inPeak_ = std::max(inPeak_, std::fabs(inputs[IN_INPUT].getVoltageSum()));
		trigLatch_ = trigIn_.process(inputs[TRIG_INPUT].getVoltage(), 0.1f, 1.f) || trigLatch_;
		if (resetIn_.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 1.f))
			surface_->eng.syncAll();
		if (voiceMask_)
			for (int k = 0; k < core::kRackMachines; k++) {
				if (!((voiceMask_ >> k) & 1u))
					continue;
				float l = 0.f, r = 0.f;
				core::VoiceBus::get().read(k, l, r, voiceSeen_[k], voiceSame_[k]);
				voicePeak_[k] = std::max(voicePeak_[k], std::fabs(0.5f * (l + r)));
			}
		{  // (lot 29) the machines no FOLLOW hears, one a sample in turn: GEN knows which ones sound
			const int k = earAt_ = (earAt_ + 1) % core::kRackMachines;
			float l = 0.f, r = 0.f;
			if (!((voiceMask_ >> k) & 1u) && core::VoiceBus::get().peek(k, l, r, earSeen_[k]))
				voicePeak_[k] = std::max(voicePeak_[k], std::fabs(0.5f * (l + r)));
		}
		// (lot2012 console2) ENV NOTES: the lines of the machines heard, every sample
		// (a line is kept written only while it is read).
		const uint32_t noteMask = noteMask_;
		for (int m = 0; noteMask && m < core::kRackMachinesV6; m++) {
			if (!((noteMask >> m) & 1u))
				continue;
			core::NoteFrame f;
			if (!core::LineBus::get().read(m, args.frame, f))
				continue;
			for (int v = 0; v < core::kLinkVoices; v++) {
				const bool on = v < f.channels && f.gate[v] >= 1.f;
				const bool was = noteGate_[m][v] >= 1.f;
				if (on && (!was || (f.serial[v] && f.serial[v] != noteSerial_[m][v])))
					noteCount_[m]++;
				noteGate_[m][v] = on ? f.gate[v] : 0.f;
				noteSerial_[m][v] = on ? f.serial[v] : 0;
			}
		}
	}
	void world(const ProcessArgs& args, const pushseve::Ctx& c, int span) {
		pushseve::Surface& s = *surface_;
		core::RackMod& rm = core::RackMod::get();
		{
			seve::World w;
			w.dt = args.sampleTime * static_cast<float>(span);
			w.bpm = transport().bpm.load(std::memory_order_relaxed);
			w.running = c.running;
			w.tick = c.tick;
			w.in = inPeak_;
			w.trigIn = trigLatch_;
			w.kick = rm.kick.load(std::memory_order_relaxed);
			// (corr flux F18) LUCIOLE's values (0 once it stood still half a second)
			const uint32_t lb = rm.lucioleBeat.load(std::memory_order_relaxed);
			lucStill_ = lb != lucSeen_ ? 0 : (lucStill_ < (1 << 20) ? lucStill_ + span : lucStill_);
			lucSeen_ = lb;
			for (int n = 0; n < core::kLucioleValues; n++)
				w.luciole[n] = lucStill_ < 24000 ? rm.luciole[n].load(std::memory_order_relaxed) : 0.f;
			for (int k = 0; k < core::kRackMachinesV6; k++)
				w.notes[k] = noteCount_[k];  // (lot2012 console2)
			for (int k = 0; k < core::kRackMachines; k++) {
				w.voice[k] = voicePeak_[k];
				voicePeak_[k] = 0.f;
			}
			w.here = 0;
			for (int k = 0; k < core::kRackMachinesV6; k++)
				w.here |= core::VoiceBus::get().held(k) ? 1u << k : 0u;
			w.landings = core::SongLink::get().landings.load(std::memory_order_relaxed);
			inPeak_ = 0.f;
			trigLatch_ = false;
			s.process(w, c);
		}
	}
	void betweenSteps(const ProcessArgs& args, bool step) {
		pushseve::Surface& s = *surface_;
		core::RackMod& rm = core::RackMod::get();
		if (!step)
			readWorld(args);
		// Out: the rack bus, the jacks, the targets of its own. A source that is not
		// drawn between the steps holds: its cells hold what they were given.
		bool heard = true;
		for (int n = 0; n < seve::kSources; n++) {
			if (n > 0 && !step && !((fast_ >> n) & 1u))
				continue;
			float v = s.eng.outAt(s.set, n, block_ + 1, span_);  // (lot 0812D modfm) a fast PACE between the blocks
			outNow_[n] = v;  // (corr flux F12) what the jacks and the bus get, the targets too
			heard = rm.publishSeve(id, n, v) && heard;
			if (n < kOuts)
				outputs[CV_OUTPUT + n].setVoltage(5.f * v);
		}
		if (!heard && !secondSaid_) {  // (v6, V4) a second SEVE: its jacks only, and it says so
			secondSaid_ = true;
			s.say("2nd SEVE: jacks only");
		}
		if (--targetCountdown_ <= 0 && !pendBind_.load(std::memory_order_acquire)) {
			targetCountdown_ = 4;  // (v6, V9) every 4 samples (16: a staircase on a cutoff with a strong DEPTH)
			for (int i = 0; i < pushseve::kTargets; i++) {
				seve::TargetTrack& t = s.target[i].t;
				if (!t.used())
					continue;
				if (handles_[i].moduleId != s.target[i].module || handles_[i].paramId != s.target[i].param)
					continue;  // (v10) brought back by Undo, not bound again yet
				engine::ParamQuantity* q = quantityOf(handles_[i]);
				if (!q)
					continue;
				float v = t.apply(q->getScaledValue(), outNow_[t.source]);  // (corr flux F12) between the blocks as the jacks (a fast PACE)
				q->setScaledValue(v);
				t.settle(q->getScaledValue());
			}
		}
		if (s.dirty)
			writePanel();
		if (--curveCountdown_ <= 0) {  // (02/12) the curves, whole, when one changed
			curveCountdown_ = 256;
			s.liveSet.publish();
			curves_.publish(s.set.curve);
			publishBeside();
		}
		sayAll();
	}

	void render(core::Canvas& cv) override {
		pushseve::Surface& s = *surface_;
		// The routes of the machines on each source (their published counts).
		int counts[seve::kSources] = {};
		char text[48] = "";
		size_t at = 0;
		int more = 0;
		core::Registry::get().forEach([&](Instrument* inst) {
			const uint64_t both[2] = {inst->seveRoutes.load(std::memory_order_relaxed), inst->seveRoutes2.load(std::memory_order_relaxed)};
			if (!both[0] && !both[1])
				return;
			int mine = 0;
			for (int k = 0; k < seve::kSources; k++) {
				int n = static_cast<int>((both[k >> 3] >> (8 * (k & 7))) & 0xFFu);
				counts[k] += n;
				if (k == s.sel)
					mine += n;
			}
			// (v6, V11) "FOR3 RAC1 ...", within the 34 characters of the line, "+n" for the others.
			if (mine > 0 && at + 7 <= 30) {
				int w = std::snprintf(text + at, sizeof(text) - at, "%s%.3s%d", at ? " " : "", inst->pushName(), mine);
				if (w > 0)
					at += static_cast<size_t>(w);
			}
			else if (mine > 0)
				more++;
		});
		if (more > 0 && at + 4 < sizeof(text))
			std::snprintf(text + at, sizeof(text) - at, " +%d", more);
		std::memcpy(s.routeCount, counts, sizeof(counts));
		{  // (app_seve) somebody reads the sources: they step at their full rate
			bool use = false;
			for (int n = 0; n < seve::kSources; n++)
				use = use || counts[n] > 0;
			for (int i = 0; i < pushseve::kTargets && !use; i++)
				use = s.target[i].t.used();
			for (int n = 0; n < kOuts && !use; n++)
				use = outputs[CV_OUTPUT + n].isConnected();
			inUse_.store(use, std::memory_order_relaxed);
		}
		std::snprintf(s.routeText, sizeof(s.routeText), "%s", text);
		s.render(cv, ctx());
		int back = 1 - shownFront_.load(std::memory_order_relaxed);
		Shown& sh = shown_[back];
		for (int n = 0; n < seve::kSources; n++) {
			sh.value[n] = s.eng.shown[n];
			sh.targets[n] = s.targetsOf(n);
			sh.routes[n] = counts[n];
			sh.curveAt[n] = s.set.curve[n].once && !s.eng.src[n].curveOn ? -1.f : s.eng.src[n].curveShown;
		}
		sh.curvePoint = s.curveChosen();
		sh.learning = s.learning;
		sh.sel = s.sel;
		sh.now = s.now;
		sh.frozen = s.eng.frozen;
		shownFront_.store(back, std::memory_order_release);
		int a = (scopeAt_.load(std::memory_order_relaxed) + 1) % kScope;
		for (int n = 0; n < seve::kSources; n++)
			scope_[n][a] = s.eng.shown[n];
		scopeAt_.store(a, std::memory_order_release);
		setStatus("S%d %s%s", s.sel + 1, seve::kTypeNames[s.set.type(s.sel)], s.learning >= 0 ? "  LEARN" : "");
	}
	const Shown& shown() const { return shown_[shownFront_.load(std::memory_order_acquire)]; }

	// --- the UI thread: LEARN turns from the Push (a replica's page), the mouse ---
	int askedSource_[pushseve::kTargets] = {};  // of a handle bound here, until process() takes its target (a fast turn: several asks a frame)
	/// A target of its own for (module, param): an existing slot of `source`, or a free one bound now.
	void learnTarget(int64_t moduleId, int paramId, int source, float depthTurn, bool remove) {
		if (moduleId < 0 || moduleId == id || source < 0 || source >= seve::kSources)
			return;
		int slot = -1, free = -1;
		for (int i = 0; i < pushseve::kTargets; i++) {
			const engine::ParamHandle& h = handles_[i];
			const seve::TargetTrack& now = surface_->target[i].t;
			if (h.moduleId == moduleId && h.paramId == paramId && (now.used() ? now.source : askedSource_[i]) == source)
				slot = i;
			if (free < 0 && h.moduleId < 0 && !surface_->target[i].t.used())
				free = i;
		}
		pushseve::TargetAsk a;
		a.source = source;
		if (slot >= 0) {
			a.slot = slot;
			a.remove = remove;
			a.depth = depthTurn;
			targetAsks_.push(a);
			return;
		}
		if (remove)
			return;
		if (free < 0) {
			pushseve::TargetAsk f;
			f.full = true;
			targetAsks_.push(f);
			return;
		}
		// A handle can hold a param only once: one already held by another of SEVE's sources is taken over
		// (takeTargetAsk lets that one go and keeps its centre).
		APP->engine->updateParamHandle(&handles_[free], moduleId, paramId, true);
		askedSource_[free] = source;
		a.slot = free;
		a.fresh = true;
		a.module = moduleId;  // (v10)
		a.param = paramId;
		a.depth = depthTurn;
		std::string name = "?";
		if (engine::Module* mod = APP->engine->getModule(moduleId)) {
			if (paramId >= 0 && paramId < static_cast<int>(mod->paramQuantities.size()))
				name = mod->paramQuantities[paramId]->getLabel();
			if (mod->model)
				name = mod->model->name.substr(0, 6) + " " + name;
		}
		std::snprintf(a.name, sizeof(a.name), "%s", name.c_str());
		targetAsks_.push(a);
	}
	/// Handles freed by process() (a target off): unbound here, on the UI thread.
	void serviceHandles() {
		if (pendBind_.exchange(false, std::memory_order_acq_rel))
			for (int i = 0; i < pushseve::kTargets; i++)
				APP->engine->updateParamHandle(&handles_[i], pendModule_[i], pendModule_[i] >= 0 ? pendParam_[i] : 0, true);
		uint64_t u = unbind_.exchange(0, std::memory_order_acq_rel);
		for (int i = 0; u && i < pushseve::kTargets; i++)
			if ((u >> i) & 1ull) {
				APP->engine->updateParamHandle(&handles_[i], -1, 0, true);
				u &= ~(1ull << i);
			}
		// (v10) after the ones let go: the targets an Undo brought back.
		uint64_t back = rebind_.exchange(0, std::memory_order_acq_rel);
		for (int i = 0; back && i < pushseve::kTargets; i++)
			if ((back >> i) & 1ull) {
				APP->engine->updateParamHandle(&handles_[i], backModule_[i].load(std::memory_order_relaxed),
				                               backParam_[i].load(std::memory_order_relaxed), true);
				back &= ~(1ull << i);
			}
		// (v6, V4) Only the SEVE that arms LEARN takes the turns (two SEVE took
		// them from one queue: the target could go to the other one).
		if (core::RackMod::get().seveLearnOwner.load(std::memory_order_relaxed) != id)
			return;
		core::SeveLearnTurn t;
		while (core::SeveLearnBus::get().take(t))
			learnTarget(t.module, t.param, t.source, t.delta * (t.fine ? 0.002f : 0.01f), t.remove);
	}

	void onReset() override {
		pushseve::Surface& s = *surface_;
		for (int i = 0; i < pushseve::kTargets; i++)
			if (s.target[i].t.used()) {
				pushseve::TargetAsk a;
				a.slot = i;
				a.source = s.target[i].t.source;
				a.remove = true;
				targetAsks_.push(a);
			}
		s.set.defaults();
		for (int k = 0; k < seve::kSources; k++) {  // (an2212 robot) the TURING loops too
			s.eng.src[k].turPrimed = false;
			s.eng.src[k].turReg = 0;
			s.eng.src[k].deja.loop = seve::DejaLoop();
		}
		s.style = s.sel = 0;
		s.liveSet.a.clear();
		s.liveSet.cancel();
		for (seve::Settings& sc : s.scene)
			sc = seve::Settings();
		for (pushseve::Loops& l : s.loops)
			l = pushseve::Loops();
		s.used = 0;
		s.now = s.queued = -1;
		s.autoStore = true;
		s.genAll = true;
		s.anchored = false;
		s.learning = -1;
		s.undo.clear();
		s.mousePoint = -1;
		s.curvePoint = s.curveView = 0;
		curves_.publish(s.set.curve);
		writePanel();
	}

	// --- the patch ---------------------------------------------------------------------
	/// (02/12) Eight curves as texts, null = the default one (Curve.hpp);
	/// nullptr: all are the default one (nothing is written).
	static json_t* curvesToJson(const seve::Curve* curve) {
		json_t* a = json_array();
		bool any = false;
		for (int k = 0; k < seve::kSources; k++) {
			if (curve[k].same(fresh().curve[k])) {
				json_array_append_new(a, json_null());
				continue;
			}
			char text[seve::kCurveText];
			seve::encodeCurve(curve[k], text, sizeof(text));
			json_array_append_new(a, json_string(text));
			any = true;
		}
		if (any)
			return a;
		json_decref(a);
		return nullptr;
	}
	/// (lot 0812D modfm) The PACE of the eight sources, null when all are x1 (a
/// patch of before has no key).
static json_t* paceToJson(const seve::Settings& st) {
	bool any = false;
	for (int k = 0; k < seve::kSources; k++)
		any = any || seve::paceOf(st.pace[k]) != 0;
	if (!any)
		return nullptr;
	json_t* a = json_array();
	for (int k = 0; k < seve::kSources; k++)
		json_array_append_new(a, json_integer(seve::paceOf(st.pace[k])));
	return a;
}
static void paceFromJson(json_t* a, seve::Settings& st) {
	for (int k = 0; k < seve::kSources; k++) {
		json_t* x = json_array_get(a, k);
		st.pace[k] = x ? static_cast<float>(seve::paceOf(static_cast<float>(json_number_value(x)))) : 0.f;
	}
}
/// (corr flux F19) SEVE > SEVE of the eight sources: [from, rate, depth] each,
/// null when none (a patch of before has no key: none).
static json_t* crossToJson(const seve::Settings& st) {
	bool any = false;
	for (int k = 0; k < seve::kSources; k++)
		any = any || st.xFrom[k] != 0.f || st.xRate[k] != 0.f || st.xDepth[k] != 0.f;
	if (!any)
		return nullptr;
	json_t* a = json_array();
	for (int k = 0; k < seve::kSources; k++)
		json_array_append_new(a, json_pack("[i, f, f]", static_cast<int>(st.xFrom[k] + 0.5f), st.xRate[k], st.xDepth[k]));
	return a;
}
static void crossFromJson(json_t* a, seve::Settings& st) {
	for (int k = 0; k < seve::kSources; k++) {
		json_t* x = json_array_get(a, k);
		st.xFrom[k] = x ? static_cast<float>(json_number_value(json_array_get(x, 0))) : 0.f;
		st.xRate[k] = x ? static_cast<float>(json_number_value(json_array_get(x, 1))) : 0.f;
		st.xDepth[k] = x ? static_cast<float>(json_number_value(json_array_get(x, 2))) : 0.f;
	}
	st.sanitize();
}
/// (lot 0812H, modules) SEQ PULSES of the eight sources (8 x 8), null when all
/// are 1 (a patch of before has no key).
static json_t* pulsesToJson(const seve::Settings& st) {
	bool any = false;
	for (int k = 0; k < seve::kSources; k++)
		any = any || st.pulsed(k, seve::kSteps);
	if (!any)
		return nullptr;
	json_t* a = json_array();
	for (int k = 0; k < seve::kSources; k++)
		for (int i = 0; i < seve::kSteps; i++)
			json_array_append_new(a, json_integer(st.pulses[k][i]));
	return a;
}
static void pulsesFromJson(json_t* a, seve::Settings& st) {
	for (int k = 0; k < seve::kSources; k++)
		for (int i = 0; i < seve::kSteps; i++) {
			json_t* x = json_array_get(a, k * seve::kSteps + i);
			st.pulses[k][i] = seve::Settings::pulseOf(x ? static_cast<int>(json_integer_value(x)) : 1);
		}
}
/// (app_seve) The steps 9-64 of the SEQ: a list a source [steps added to the
/// LENGTH, step 9, step 10 ...] in 1/32767, null = a new SEVE's (sources 1-8:
/// none, what every patch of before has); no key when all are.
static const seve::Settings& fresh() {
	static const seve::Settings s;
	return s;
}
static json_t* stepsToJson(const seve::Settings& st) {
	json_t* a = json_array();
	bool any = false;
	for (int k = 0; k < seve::kSources; k++) {
		if (st.extra[k] == fresh().extra[k] && !std::memcmp(st.more[k], fresh().more[k], sizeof(st.more[k]))) {
			json_array_append_new(a, json_null());
			continue;
		}
		any = true;
		int last = seve::kMoreSteps;
		while (last > 0 && st.more[k][last - 1] == 0)
			last--;
		json_t* row = json_array();
		json_array_append_new(row, json_integer(st.extra[k]));
		for (int i = 0; i < last; i++)
			json_array_append_new(row, json_integer(st.more[k][i]));
		json_array_append_new(a, row);
	}
	if (any)
		return a;
	json_decref(a);
	return nullptr;
}
static void stepsFromJson(json_t* a, seve::Settings& st) {
	for (int k = 0; k < seve::kSources; k++) {
		json_t* row = json_array_get(a, k);
		if (!json_is_array(row)) {
			st.extra[k] = fresh().extra[k];
			std::memcpy(st.more[k], fresh().more[k], sizeof(st.more[k]));
			continue;
		}
		st.extra[k] = static_cast<uint8_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(row, 0))), 0, seve::kMoreSteps));
		for (int i = 0; i < seve::kMoreSteps; i++)
			st.more[k][i] = static_cast<int16_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(row, i + 1))), -32767, 32767));
	}
}
/// Absent, or not what is expected: the default curves.
	static void curvesFromJson(json_t* a, seve::Curve* curve) {
		for (int k = 0; k < seve::kSources; k++)
			if (!seve::decodeCurve(json_string_value(json_array_get(a, k)), curve[k]))
				curve[k] = fresh().curve[k];  // (app_seve) sources 1-8: the LINE, as before
	}
	json_t* dataToJson() override {
		pushseve::Surface& s = *surface_;
		json_t* root = json_object();
		json_object_set_new(root, "version", json_integer(1));
		json_object_set_new(root, "live", facade::liveToJson(s.liveSet, pushseve::liveTable()));
		json_t* scenes = json_array();
		for (int p = 0; p < pushseve::kScenes; p++) {
			if (!((s.used >> p) & 1u)) {
				json_array_append_new(scenes, json_null());
				continue;
			}
			json_t* a = json_array();
			for (int i = 0; i < seve::kParams; i++)
				json_array_append_new(a, json_real(s.scene[p].v[i]));
			json_array_append_new(scenes, a);
		}
		json_object_set_new(root, "scenes", scenes);
		json_object_set_new(root, "scene", json_integer(s.now));
		json_object_set_new(root, "autoStore", json_boolean(s.autoStore));
		json_object_set_new(root, "style", json_integer(s.style));
		if (!s.genAll)  // GEN on the source chosen (absent = ALL)
			json_object_set_new(root, "genAll", json_boolean(false));
		json_object_set_new(root, "mutate", json_real(s.mutateAmount));
		json_object_set_new(root, "sel", json_integer(s.sel));
		if (s.anchored) {
			json_t* a = json_array();
			for (int i = 0; i < seve::kParams; i++)
				json_array_append_new(a, json_real(s.anchor.v[i]));
			json_object_set_new(root, "anchor", a);
		}
		// (02/12) The curves: no key when none was drawn (a patch of before).
		seve::Curve now[seve::kSources];
		for (int k = 0; k < seve::kSources; k++) {
			bool whole = false;
			for (int tries = 0; tries < 100 && !whole; tries++)
				whole = curves_.read(k, now[k]);
			if (!whole)
				now[k] = s.set.curve[k];
		}
		if (json_t* a = curvesToJson(now))
			json_object_set_new(root, "curves", a);
		json_t* sceneCurves = nullptr;
		for (int p = 0; p < pushseve::kScenes; p++) {
			json_t* a = (s.used >> p) & 1u ? curvesToJson(s.scene[p].curve) : nullptr;
			if (!a)
				continue;
			if (!sceneCurves) {
				sceneCurves = json_array();
				for (int k = 0; k < pushseve::kScenes; k++)
					json_array_append_new(sceneCurves, json_null());
			}
			json_array_set_new(sceneCurves, p, a);
		}
		if (sceneCurves)
			json_object_set_new(root, "sceneCurves", sceneCurves);
		if (json_t* a = s.anchored ? curvesToJson(s.anchor.curve) : nullptr)
			json_object_set_new(root, "anchorCurves", a);
		// (lot 0812D modfm) PACE: of the sources, of the scenes stored, of the anchor (none at x1).
		if (json_t* a = paceToJson(s.set))
			json_object_set_new(root, "pace", a);
		json_t* scenePace = nullptr;
		for (int p = 0; p < pushseve::kScenes; p++) {
			json_t* a = (s.used >> p) & 1u ? paceToJson(s.scene[p]) : nullptr;
			if (!a)
				continue;
			if (!scenePace) {
				scenePace = json_array();
				for (int k = 0; k < pushseve::kScenes; k++)
					json_array_append_new(scenePace, json_null());
			}
			json_array_set_new(scenePace, p, a);
		}
		if (scenePace)
			json_object_set_new(root, "scenePace", scenePace);
		if (json_t* a = s.anchored ? paceToJson(s.anchor) : nullptr)
			json_object_set_new(root, "anchorPace", a);
		// (corr flux F19) SEVE > SEVE: of the sources, of the scenes stored, of the anchor (none: no key).
		if (json_t* a = crossToJson(s.set))
			json_object_set_new(root, "cross", a);
		json_t* sceneCross = nullptr;
		for (int p = 0; p < pushseve::kScenes; p++) {
			json_t* a = (s.used >> p) & 1u ? crossToJson(s.scene[p]) : nullptr;
			if (!a)
				continue;
			if (!sceneCross) {
				sceneCross = json_array();
				for (int k = 0; k < pushseve::kScenes; k++)
					json_array_append_new(sceneCross, json_null());
			}
			json_array_set_new(sceneCross, p, a);
		}
		if (sceneCross)
			json_object_set_new(root, "sceneCross", sceneCross);
		if (json_t* a = s.anchored ? crossToJson(s.anchor) : nullptr)
			json_object_set_new(root, "anchorCross", a);
		// (lot 0812H, modules) SEQ PULSES (none at 1), and the loops of the TURING sources.
		if (json_t* a = pulsesToJson(s.set))
			json_object_set_new(root, "pulses", a);
		json_t* scenePulses = nullptr;
		for (int p = 0; p < pushseve::kScenes; p++) {
			json_t* a = (s.used >> p) & 1u ? pulsesToJson(s.scene[p]) : nullptr;
			if (!a)
				continue;
			if (!scenePulses) {
				scenePulses = json_array();
				for (int k = 0; k < pushseve::kScenes; k++)
					json_array_append_new(scenePulses, json_null());
			}
			json_array_set_new(scenePulses, p, a);
		}
		if (scenePulses)
			json_object_set_new(root, "scenePulses", scenePulses);
		if (json_t* a = s.anchored ? pulsesToJson(s.anchor) : nullptr)
			json_object_set_new(root, "anchorPulses", a);
		// (app_seve) SEQ past the eighth step.
		if (json_t* a = stepsToJson(s.set))
			json_object_set_new(root, "steps", a);
		json_t* sceneSteps = nullptr;
		for (int p = 0; p < pushseve::kScenes; p++) {
			json_t* a = (s.used >> p) & 1u ? stepsToJson(s.scene[p]) : nullptr;
			if (!a)
				continue;
			if (!sceneSteps) {
				sceneSteps = json_array();
				for (int k = 0; k < pushseve::kScenes; k++)
					json_array_append_new(sceneSteps, json_null());
			}
			json_array_set_new(sceneSteps, p, a);
		}
		if (sceneSteps)
			json_object_set_new(root, "sceneSteps", sceneSteps);
		if (json_t* a = s.anchored ? stepsToJson(s.anchor) : nullptr)
			json_object_set_new(root, "anchorSteps", a);
		bool loops = false;
		for (int k = 0; k < seve::kSources; k++)
			loops = loops || s.eng.src[k].turPrimed;
		if (loops) {
			json_t* a = json_array();
			for (int k = 0; k < seve::kSources; k++)
				json_array_append_new(a, s.eng.src[k].turPrimed ? json_integer(s.eng.src[k].turReg) : json_null());
			json_object_set_new(root, "turing", a);
		}
		auto dejaJson = [](const seve::DejaLoop& d) {
			json_t* a = json_array();
			for (int i = 0; i < 2 * seve::kDejaMax; i++)
				json_array_append_new(a, json_integer(i < seve::kDejaMax ? d.x[i] : d.r[i - seve::kDejaMax]));
			return a;
		};
		json_t* dejas = nullptr;  // DEJAVU: the values, then the rhythm's draws
		for (int k = 0; k < seve::kSources; k++) {
			const seve::DejaLoop& d = s.eng.src[k].deja.loop;
			if (!d.primed)  // whatever the TYPE in the scene that plays: another scene may have it
				continue;
			json_t* a = dejaJson(d);
			if (!dejas)
				dejas = json_object();
			json_object_set_new(dejas, string::f("%d", k).c_str(), a);
		}
		if (dejas)
			json_object_set_new(root, "dejavu", dejas);
		json_t* sceneLoops = nullptr;  // by scene, then by source: a number (TURING) or the list of a DEJAVU
		for (int p = 0; p < pushseve::kScenes; p++) {
			const pushseve::Loops& l = s.loops[p];
			if (!((s.used >> p) & 1u) || !l.has)
				continue;
			json_t* o = nullptr;
			for (int k = 0; k < seve::kSources; k++) {
				const int type = s.scene[p].type(k);
				json_t* x = type == seve::T_TURING && l.turPrimed[k]      ? json_integer(l.turReg[k])
				            : type == seve::T_DEJAVU && l.deja[k].primed ? dejaJson(l.deja[k])
				                                                         : nullptr;
				if (!x)
					continue;
				if (!o)
					o = json_object();
				json_object_set_new(o, string::f("%d", k).c_str(), x);
			}
			if (!o)
				continue;
			if (!sceneLoops)
				sceneLoops = json_object();
			json_object_set_new(sceneLoops, string::f("%d", p).c_str(), o);
		}
		if (sceneLoops)
			json_object_set_new(root, "sceneLoops", sceneLoops);
		json_t* targets = json_array();
		for (int i = 0; i < pushseve::kTargets; i++) {
			const seve::TargetTrack& t = s.target[i].t;
			if (!t.used() || handles_[i].moduleId < 0)
				continue;
			json_t* o = json_object();
			json_object_set_new(o, "slot", json_integer(i));
			json_object_set_new(o, "module", json_integer(handles_[i].moduleId));
			json_object_set_new(o, "param", json_integer(handles_[i].paramId));
			json_object_set_new(o, "source", json_integer(t.source));
			json_object_set_new(o, "depth", json_real(t.depth));
			json_object_set_new(o, "base", json_real(t.base));
			json_object_set_new(o, "name", json_string(s.target[i].name));
			json_array_append_new(targets, o);
		}
		json_object_set_new(root, "targets", targets);
		return root;
	}
	/// (trous) Rack loads a param by its value held in its range, never by its quantity's
	/// fromJson(): a CURVE or a TURING came back a SEQ from each patch and each set.
	void fromJson(json_t* rootJ) override {
		Instrument::fromJson(rootJ);
		size_t k;
		json_t* o;
		json_array_foreach(json_object_get(rootJ, "params"), k, o) {
			json_t* idJ = json_object_get(o, "id");
			json_t* v = json_object_get(o, "value");
			const int64_t target = idJ ? json_integer_value(idJ) : static_cast<int64_t>(k);
			if (target < 0 || target >= PARAMS_LEN || !typeParam(static_cast<int>(target)) || !json_is_number(v))
				continue;
			const float type = static_cast<float>(seve::typeOf(static_cast<float>(json_number_value(v))));
			if (type > seve::kTypeMappedMax) {
				params[target].setValue(type);
				surface_->set.v[target - SET_PARAM] = type;
			}
		}
	}
	void dataFromJson(json_t* root) override {
		pushseve::Surface& s = *surface_;
		facade::liveFromJson(json_object_get(root, "live"), s.liveSet, pushseve::liveTable());
		s.used = 0;
		json_t* scenes = json_object_get(root, "scenes");
		for (int p = 0; p < pushseve::kScenes; p++) {
			json_t* a = json_array_get(scenes, p);
			s.scene[p] = seve::Settings();
			if (!json_is_array(a))
				continue;
			for (int i = 0; i < seve::kParams; i++)
				if (json_t* x = json_array_get(a, i))
					s.scene[p].v[i] = static_cast<float>(json_number_value(x));
			s.used |= 1u << p;
		}
		// (an2212 robot) what waited for the bar line was the sources of before's: it landed on these
		s.queued = -1;
		s.genBar.cancel();
		sceneAsk_.store(-1, std::memory_order_release);
		s.now = static_cast<int>(json_integer_value(json_object_get(root, "scene")));
		if (s.now < -1 || s.now >= pushseve::kScenes || !json_object_get(root, "scene"))  // (trous) an empty one stays: AUTO STORE writes the sources there when it is left
			s.now = -1;
		json_t* as = json_object_get(root, "autoStore");
		s.autoStore = !as || json_is_true(as);
		s.style = math::clamp(static_cast<int>(json_integer_value(json_object_get(root, "style"))), 0, pushseve::kStyles - 1);
		s.genAll = !json_is_false(json_object_get(root, "genAll"));
		if (json_t* m = json_object_get(root, "mutate"))
			s.mutateAmount = math::clamp(static_cast<float>(json_number_value(m)), 0.f, 1.f);
		s.sel = math::clamp(static_cast<int>(json_integer_value(json_object_get(root, "sel"))), 0, seve::kSources - 1);
		json_t* an = json_object_get(root, "anchor");
		s.anchored = json_is_array(an);
		if (s.anchored) {
			std::memcpy(s.anchor.v, fresh().v, sizeof(s.anchor.v));  // (app_seve) one of before holds eight sources
			for (int i = 0; i < seve::kParams; i++)
				if (json_t* x = json_array_get(an, i))
					s.anchor.v[i] = static_cast<float>(json_number_value(x));
		}
		// (02/12) The curves (a patch of before: none).
		s.mousePoint = -1;
		s.curvePoint = s.curveView = 0;
		curvesFromJson(json_object_get(root, "curves"), s.set.curve);
		json_t* sceneCurves = json_object_get(root, "sceneCurves");
		for (int p = 0; p < pushseve::kScenes; p++)
			if ((s.used >> p) & 1u)
				curvesFromJson(json_array_get(sceneCurves, p), s.scene[p].curve);
		curvesFromJson(json_object_get(root, "anchorCurves"), s.anchor.curve);
		paceFromJson(json_object_get(root, "pace"), s.set);  // (lot 0812D modfm)
		json_t* scenePace = json_object_get(root, "scenePace");
		for (int p = 0; p < pushseve::kScenes; p++)
			if ((s.used >> p) & 1u)
				paceFromJson(json_array_get(scenePace, p), s.scene[p]);
		paceFromJson(json_object_get(root, "anchorPace"), s.anchor);
		crossFromJson(json_object_get(root, "cross"), s.set);  // (corr flux F19) absent: none
		json_t* sceneCross = json_object_get(root, "sceneCross");
		for (int p = 0; p < pushseve::kScenes; p++)
			if ((s.used >> p) & 1u)
				crossFromJson(json_array_get(sceneCross, p), s.scene[p]);
		crossFromJson(json_object_get(root, "anchorCross"), s.anchor);
		pulsesFromJson(json_object_get(root, "pulses"), s.set);  // (lot 0812H, modules)
		json_t* scenePulses = json_object_get(root, "scenePulses");
		for (int p = 0; p < pushseve::kScenes; p++)
			if ((s.used >> p) & 1u)
				pulsesFromJson(json_array_get(scenePulses, p), s.scene[p]);
		pulsesFromJson(json_object_get(root, "anchorPulses"), s.anchor);
		stepsFromJson(json_object_get(root, "steps"), s.set);  // (app_seve) absent: none on 1-8
		json_t* sceneSteps = json_object_get(root, "sceneSteps");
		for (int p = 0; p < pushseve::kScenes; p++)
			if ((s.used >> p) & 1u)
				stepsFromJson(json_array_get(sceneSteps, p), s.scene[p]);
		stepsFromJson(json_object_get(root, "anchorSteps"), s.anchor);
		json_t* loops = json_object_get(root, "turing");
		for (int k = 0; k < seve::kSources; k++) {
			json_t* x = json_array_get(loops, k);
			s.eng.src[k].turPrimed = json_is_integer(x);
			s.eng.src[k].turReg = json_is_integer(x) ? static_cast<uint16_t>(json_integer_value(x) & 0xFFFF) : 0;
		}
		auto dejaFrom = [](json_t* a, seve::DejaLoop& d) {
			d = seve::DejaLoop();
			if (json_array_size(a) != 2 * seve::kDejaMax)
				return;
			for (int i = 0; i < 2 * seve::kDejaMax; i++) {
				const json_int_t x = json_integer_value(json_array_get(a, i)), low = i < seve::kDejaMax ? -32767 : 0;
				(i < seve::kDejaMax ? d.x[i] : d.r[i - seve::kDejaMax]) = static_cast<int16_t>(x < low ? low : (x > 32767 ? 32767 : x));
			}
			d.primed = true;
		};
		json_t* sceneLoops = json_object_get(root, "sceneLoops");  // absent: the loops that play go on
		for (int p = 0; p < pushseve::kScenes; p++) {
			pushseve::Loops& l = s.loops[p];
			l = pushseve::Loops();
			json_t* o = json_object_get(sceneLoops, string::f("%d", p).c_str());
			if (!json_is_object(o))
				continue;
			l.has = true;
			for (int k = 0; k < seve::kSources; k++) {
				json_t* x = json_object_get(o, string::f("%d", k).c_str());
				l.turCount[k] = s.eng.src[k].turCount;
				l.turPrimed[k] = json_is_integer(x);
				if (l.turPrimed[k])
					l.turReg[k] = static_cast<uint16_t>(json_integer_value(x) & 0xFFFF);
				else
					dejaFrom(x, l.deja[k]);
			}
		}
		json_t* dejas = json_object_get(root, "dejavu");
		for (int k = 0; k < seve::kSources; k++) {
			dejaFrom(json_object_get(dejas, string::f("%d", k).c_str()), s.eng.src[k].deja.loop);
		}
		curves_.publish(s.set.curve);
		// The targets of its own: their handles bound again by the panel (UI thread).
		for (int i = 0; i < pushseve::kTargets; i++) {
			s.target[i] = pushseve::Target();
			s.targetBack[i] = pushseve::Surface::TargetBack();  // (v10)
			pendModule_[i] = -1;
			pendParam_[i] = 0;
		}
		json_t* targets = json_object_get(root, "targets");
		size_t k;
		json_t* o;
		json_array_foreach(targets, k, o) {
			int slot = static_cast<int>(json_integer_value(json_object_get(o, "slot")));
			if (slot < 0 || slot >= pushseve::kTargets)
				continue;
			int64_t mid = json_integer_value(json_object_get(o, "module"));
			int param = static_cast<int>(json_integer_value(json_object_get(o, "param")));
			pendModule_[slot] = mid;
			pendParam_[slot] = param;
			s.target[slot].module = mid;  // (v10)
			s.target[slot].param = param;
			seve::TargetTrack& t = s.target[slot].t;
			t.source = math::clamp(static_cast<int>(json_integer_value(json_object_get(o, "source"))), 0, seve::kSources - 1);
			t.depth = math::clamp(static_cast<float>(json_number_value(json_object_get(o, "depth"))), -1.f, 1.f);
			t.base = math::clamp(static_cast<float>(json_number_value(json_object_get(o, "base"))), 0.f, 1.f);
			t.primed = false;
			t.restored = json_object_get(o, "base") != nullptr;  // (v6, V2) the saved centre, not the value modulated
			if (json_t* n = json_object_get(o, "name"))
				std::snprintf(s.target[slot].name, sizeof(s.target[slot].name), "%s", json_string_value(n) ? json_string_value(n) : "");
		}
		for (int p = 0; p < pushseve::kScenes; p++)
			s.scene[p].sanitize();
		if (s.anchored)
			s.anchor.sanitize();
		s.targetsBack = false;  // (v10)
		rebind_.store(0, std::memory_order_release);
		pendBind_.store(true, std::memory_order_release);
		s.undo.clear();
		readPanel();
		s.set.sanitize();
	}
};

std::string SeveQuantity::getDisplayValueString() {
	Seve* m = dynamic_cast<Seve*>(module);
	if (!m || paramId < Seve::SET_PARAM || paramId >= Seve::SET_PARAM + seve::kParams)
		return ParamQuantity::getDisplayValueString();
	int i = paramId - Seve::SET_PARAM;
	int s = i / seve::kPerSource, k = i % seve::kPerSource;
	if (k >= seve::kKnobs)
		return string::f("%+d%%", static_cast<int>(getValue() * 100.f));
	if (m->surface_->set.type(s) == seve::T_CURVE && (k == seve::K_SHAPE || k == seve::K_PHASE || k == seve::K_AUX))
		return "--";  // (02/12) a CURVE reads none of them (PLAY, TRIG, SYNC are the curve's own)
	char name[16], value[16];
	m->surface_->knobText(s, k, name, sizeof(name), value, sizeof(value));
	return value[0] ? value : string::f("%d%%", static_cast<int>(getValue() * 100.f));
}

// ---------------------------------------------------------------------------
// The panel, in CERNES.
// ---------------------------------------------------------------------------
namespace {
namespace VG = cernes::seveGeom;
const cernes::Identity& seveId() { return cernes::identity(cernes::kIdSeve); }

const facade::Help kSeveHelp = {
    "the global modulation: eight sources for any setting of any machine",
    "No cable needed for the original machines (their routes of MOD read SEVE); CV OUT 1-8 for the rest of the modular.",
    {
        "On the Push, SEVE's button: a column of pads a source. The top pad chooses it; the seven under it show what it "
        "gives now (from the middle up and down, or from the bottom for an envelope or a follower); on an ENV source they "
        "start it, the velocity its height.",
        "CURVE (the type after SEQ) is a curve you draw: SEQ on the row opens it. A pad = a point (its column = an eighth of "
        "the curve, its row = the value), Shift + a pad = the value of END, Delete + a pad = its point off, Left / Right = the "
        "whole, its halves; the encoders: POINT, POS, VALUE, SHAPE (LINE, FAST, SLOW, HOLD: how it goes to the next point), "
        "GRID, RATE (8 BAR ... 1/16), PLAY (LOOP, or ONCE at each TRIG: it ends on END and stays there), TRIG; SYNC (TEMPO, "
        "FREE in seconds) is encoder 8 of SOURCE. New held + row 2 = PLUCK, BOUNCE, SWELL, STAIRS, GATE, WOBBLE, RANDOM, VARY, "
        "+ row 3 pad 1 = LINE: that source only, one Undo each. DICE = another random curve. With the mouse: a click on the "
        "little screen of a CURVE opens its drawing (a click = a point, drag it, Shift = off the grid, Ctrl + click = off, "
        "right click = its SHAPE).",
        "The encoders, the source chosen: TYPE (LFO on the tempo, FREE in Hz, ENV, RANDOM, FOLLOW, SEQ), RATE (a division, "
        "Hz, a decay or a release), SHAPE (sine, tri, saws, square, steps; ATTACK, JUMP, GAIN, GLIDE), DEPTH, OFFSET, "
        "SMOOTH, PHASE (ENV: TRIG = PAD, 1/4 ... 8 BAR, SCENE, KICK, TRIG IN; SEQ: LENGTH), HEARS (FOLLOW: IN, the kick, or "
        "a machine).",
        "LEARN: the source's top pad held + Device (or LEARN on the row under the display). Then go to any machine (its "
        "button), any page, and turn its controls: each one turned becomes a target of that source, the depth = how far "
        "you turned it (both ways); the value of the control does not move. Turned back to 0 % = it leaves; Delete + a turn "
        "= removed. Back on SEVE (or Note) = LEARN off.",
        "On the original machines a target is a route of their MOD (SEVE 1-8 among the common sources: the machine's MOD "
        "pages show it, ~ before the value, saved with the machine, never in its scenes). On a replica, LEARN takes the "
        "control of its Device page; on any module, click LEARN under a column here and touch a knob with the mouse: a "
        "target of SEVE's own (8 a source; the knob moves, and where the hand leaves it is the new centre).",
        "The row: LEARN, TARGETS (the source's own targets: the encoders = their depth), SEQ (the pads = the eight steps, a "
        "column a step, a row a value; the encoders too), HOLD (every source holds), SYNC (every phase from the start), "
        "DICE (the source chosen made again at random), TRIG (its envelope), AUTOST (AUTO STORE).",
        "The scene buttons: SEVE's 32 scenes, the eight of the rack's page shown (the rack's scenes call them as any "
        "machine's): tap = on the next bar (Shift = now), held = stored (an empty scene or the one that plays; a filled one: Delete + it first), Delete + scene = cleared; AUTO STORE keeps what you "
        "changed in the scene you leave.",
        "New = MUTATE (rates, shapes, depths move a little), Shift + New = GEN in the style of Device > SEQ/GEN 2/2 (PSY "
        "ROLL, TEK PUMP, ACID WOB, DUBDRIFT, AMB TIDE, HCSTROBE, GLITCH, BREATH, then HI-TECH, GOA, FOREST, DARK, TRIBE, "
        "HARDTEK, HRDTECHN, DOWNTMPO, PSYCHILL; WHICH: all eight or the source chosen); New held + a pad of row 1 = GEN in that style "
        "(New held + Right = the second page, Left = back; MUTATE and GEN act when New is let go), "
        "Delete + New = back to the anchor. Undo / Shift + Undo, 16 levels.",
        "Jacks: IN (FOLLOW set to IN), TRIG (ENV set to TRIG IN), RESET (SYNC); CV OUT 1-8, +-5 V.",
    },
    false,
};

void seveMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	using namespace cernes;
	NVGcolor c = rgb(id.resin);
	Rand r(0x5EFEu);
	for (int k = 0; k < 7; k++) {
		float x = r.in(x0 + 10.f, x1 - 10.f);
		nvgBeginPath(vg);
		nvgMoveTo(vg, x, h);
		nvgBezierTo(vg, x + r.in(-10.f, 10.f), h * 0.6f, x + r.in(-14.f, 14.f), h * 0.3f, x + r.in(-18.f, 18.f), 2.f);
		nvgStrokeColor(vg, alpha(c, 0.10f));
		nvgStrokeWidth(vg, r.in(0.8f, 1.8f));
		nvgStroke(vg);
		disc(vg, x + r.in(-6.f, 6.f), r.in(6.f, h - 6.f), r.in(1.4f, 2.6f), alpha(c, 0.14f));
	}
}

// (02/12) The curves on the panel.
int seveTypeOf(const Seve* m, int src) {
	return m ? seve::typeOf(m->params[Seve::SET_PARAM + seve::pid(src, seve::K_TYPE)].value) : src % seve::kTypes;
}
/// The curve as a path from (x, y), `w` wide; the value 1 at `y`, -1 at `y + h`.
void seveCurvePath(NVGcontext* vg, const seve::Curve& c, float x, float y, float w, float h) {
	auto py = [&](float v) { return y + (1.f - v) * 0.5f * h; };
	nvgBeginPath(vg);
	nvgMoveTo(vg, x, py(c.y[0]));
	for (int i = 0; i + 1 < c.n; i++) {
		float x0 = c.x[i], x1 = c.x[i + 1];
		if (c.form[i] == seve::CF_HOLD) {
			nvgLineTo(vg, x + x1 * w, py(c.y[i]));
			nvgLineTo(vg, x + x1 * w, py(c.y[i + 1]));
			continue;
		}
		int parts = c.form[i] == seve::CF_LINE ? 1 : 12;
		for (int k = 1; k < parts; k++) {
			float at = x0 + (x1 - x0) * static_cast<float>(k) / static_cast<float>(parts);
			nvgLineTo(vg, x + at * w, py(c.at(at)));
		}
		nvgLineTo(vg, x + x1 * w, py(c.y[i + 1]));
	}
}
void seveAskCurve(Seve* m, int src, pushseve::CurveOp op, int value = 0, int point = 0) {
	pushseve::CurveAsk a;
	a.op = op;
	a.source = static_cast<uint8_t>(src);
	a.value = static_cast<uint8_t>(value);
	a.point = static_cast<uint8_t>(point);
	m->curveAsks_.push(a);
}
/// A setting of the curve `src` as a list of a menu; `now` reads it in the curve published.
void seveCurveList(ui::Menu* menu, Seve* m, int src, pushseve::CurveOp op, const char* const* names, int count, uint8_t seve::Curve::*now) {
	for (int k = 0; k < count; k++)
		menu->addChild(createCheckMenuItem(names[k], "",
		                                   [m, src, k, now]() {
			                                   seve::Curve c;
			                                   return m->curves_.read(src, c) && c.*now == k;
		                                   },
		                                   [m, src, op, k]() { seveAskCurve(m, src, op, k); }));
}
enum SeveCurveKey { CK_SHAPES, CK_RANDOM, CK_VARY, CK_PLAY, CK_TRIG, CK_SYNC, CK_GRID, CK_CLOSE };
constexpr const char* kPlayNames[2] = {"LOOP", "ONCE"};
constexpr const char* kSyncNames[2] = {"TEMPO", "FREE"};
void seveCurveKeyMenu(ui::Menu* menu, Seve* m, int src, int key) {
	switch (key) {
		case CK_SHAPES:
			for (int k = 0; k < seve::kCurveStarts; k++)
				menu->addChild(createMenuItem(seve::kCurveStartNames[k], "", [m, src, k]() { seveAskCurve(m, src, pushseve::CO_START, k); }));
			break;
		case CK_PLAY: seveCurveList(menu, m, src, pushseve::CO_PLAY, kPlayNames, 2, &seve::Curve::once); break;
		case CK_TRIG: seveCurveList(menu, m, src, pushseve::CO_TRIG, seve::kTrigNames, seve::kTrigs, &seve::Curve::trig); break;
		case CK_SYNC: seveCurveList(menu, m, src, pushseve::CO_SYNC, kSyncNames, 2, &seve::Curve::freeTime); break;
		case CK_GRID: seveCurveList(menu, m, src, pushseve::CO_GRID, seve::kCurveGridNames, seve::kCurveGrids, &seve::Curve::grid); break;
		default: break;
	}
}

/// The drawing of a CURVE source, over the knobs: opened by a click on its
/// little screen, closed by its X, the same click, or another type. Every
/// edit goes to the audio thread (takeCurveAsk), which publishes it back.
struct SeveCurveEditor : widget::OpaqueWidget {
	Seve* module = nullptr;
	int src = -1;
	Vec mouse;
	bool dragging = false;
	seve::Curve shown;
	facade::FbCache cache{1.f / 30.f};
	SeveCurveEditor() { visible = false; }
	void toggle(int s) {
		bool close = visible && src == s;
		drop();
		src = s;
		visible = !close && module;
	}
	void drop() {
		if (dragging)
			seveAskCurve(module, src, pushseve::CO_END);
		dragging = false;
	}
	void step() override {
		if (visible && (!module || seveTypeOf(module, src) != seve::T_CURVE)) {
			drop();
			visible = false;
		}
		if (visible) {
			module->curves_.read(src, shown);
			const Seve::Shown& sh = module->shown();
			core::PaintSig g;
			g.addInt(src);
			g.addBytes(&shown, sizeof(shown));
			g.addFloat(sh.curveAt[src]);
			g.addFloat(module->params[Seve::SET_PARAM + seve::pid(src, seve::K_RATE)].value);
			g.addInt(sh.sel == src ? sh.curvePoint : -1);
			cache.step(this, g.h);
		}
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		if (src < 0 || !module)
			return;
		NVGcontext* vg = args.vg;
		using namespace cernes;
		const NVGcolor res = rgb(seveId().resin);
		rrect(vg, 0.f, 0.f, box.size.x, box.size.y, 5.f, rgb(kWellRim));
		char title[24];
		std::snprintf(title, sizeof(title), "%d CURVE", src + 1);
		text(vg, 5.f, VG::kCurveKeyY + VG::kCurveKeyH / 2.f, title, kFontSection, res, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		const char* words[VG::kCurveKeys] = {"SHAPES",
		                                     "RANDOM",
		                                     "VARY",
		                                     kPlayNames[shown.once & 1],
		                                     shown.once ? seve::kTrigNames[shown.trig < seve::kTrigs ? shown.trig : 0] : "TRIG",
		                                     kSyncNames[shown.freeTime & 1],
		                                     seve::kCurveGridNames[shown.grid < seve::kCurveGrids ? shown.grid : 0],
		                                     "X"};
		for (int k = 0; k < VG::kCurveKeys; k++)
			key(vg, VG::curveKeyX(k), VG::kCurveKeyY, VG::kCurveKeyPitch - 3.f, VG::kCurveKeyH, false, res, words[k], kFontSection,
			    k == CK_TRIG && !shown.once);
		well(vg, 2.f, VG::kCurveKeyH + 5.f, box.size.x - 4.f, box.size.y - VG::kCurveKeyH - 7.f, 4.f);
		// The grid (its cells too close: the eighths of the curve), the middle.
		int ticks = seve::kCurveDivTicks[seve::curveDivOf(module->params[Seve::SET_PARAM + seve::pid(src, seve::K_RATE)].value)];
		float cell = shown.cell(ticks);
		if (cell < 1.f / 64.f)
			cell = 0.125f;
		for (float x = 0.f; x < 1.0005f; x += cell)
			vline(vg, VG::plotX(x), VG::kPlotY, VG::kPlotY + VG::kPlotH, ink(0.06f));
		hline(vg, VG::kPlotX, VG::kPlotX + VG::kPlotW, VG::plotY(0.f), ink(0.12f));
		seveCurvePath(vg, shown, VG::kPlotX, VG::kPlotY, VG::kPlotW, VG::kPlotH);
		nvgStrokeColor(vg, res);
		nvgStrokeWidth(vg, 1.5f);
		nvgStroke(vg);
		const Seve::Shown& sh = module->shown();
		for (int i = 0; i < shown.n; i++)
			disc(vg, VG::plotX(shown.x[i]), VG::plotY(shown.y[i]), 3.4f, sh.sel == src && sh.curvePoint == i ? ink() : res);
		float at = sh.curveAt[src];
		if (at >= 0.f) {
			vline(vg, VG::plotX(at), VG::kPlotY, VG::kPlotY + VG::kPlotH, ink(0.35f));
			disc(vg, VG::plotX(at), VG::plotY(shown.at(at)), 2.4f, ink());
		}
		else  // ONCE, at rest: on END
			rstroke(vg, VG::plotX(1.f) - 6.f, VG::plotY(shown.y[shown.n - 1]) - 6.f, 12.f, 12.f, 6.f, ink(0.5f), 1.f);
	}
	bool fine() const { return (APP->window->getMods() & RACK_MOD_MASK) == GLFW_MOD_SHIFT; }
	void ask(pushseve::CurveOp op, int point = 0) {
		pushseve::CurveAsk a;
		a.op = op;
		a.source = static_cast<uint8_t>(src);
		a.point = static_cast<uint8_t>(point);
		a.fine = fine();
		a.x = VG::plotToX(mouse.x);
		a.y = VG::plotToY(mouse.y);
		module->curveAsks_.push(a);
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS || !module || src < 0)
			return;
		e.consume(this);
		mouse = e.pos;
		bool left = e.button == GLFW_MOUSE_BUTTON_LEFT;
		if (e.pos.y < VG::kCurveKeyY + VG::kCurveKeyH) {
			int k = e.pos.x < VG::kCurveTitleW ? -1 : static_cast<int>((e.pos.x - VG::kCurveTitleW) / VG::kCurveKeyPitch);
			if (!left || k < 0 || k >= VG::kCurveKeys)
				return;
			if (k == CK_CLOSE)
				toggle(src);
			else if (k == CK_RANDOM)
				ask(pushseve::CO_RANDOM);
			else if (k == CK_VARY)
				ask(pushseve::CO_VARY);
			else
				seveCurveKeyMenu(createMenu(), module, src, k);
			return;
		}
		int i = VG::curveHit(shown.x, shown.y, shown.n, e.pos.x, e.pos.y);
		if (left) {
			if ((e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL) {
				if (i >= 0)
					ask(pushseve::CO_ERASE, i);
				return;
			}
			ask(i >= 0 ? pushseve::CO_GRAB : pushseve::CO_ADD, i >= 0 ? i : 0);
			dragging = true;
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_RIGHT || i < 0)
			return;
		Seve* m = module;
		int s = src;
		ui::Menu* menu = createMenu();
		bool end = i == shown.n - 1;
		menu->addChild(createMenuLabel(i == 0 ? std::string("START") : (end ? std::string("END") : string::f("Point %d", i + 1))));
		if (!end)
			for (int f = 0; f < seve::kCurveForms; f++)
				menu->addChild(createCheckMenuItem(seve::kCurveFormNames[f], "", [this, i, f]() { return i < shown.n && shown.form[i] == f; },
				                                   [m, s, f, i]() { seveAskCurve(m, s, pushseve::CO_SHAPE, f, i); }));
		if (i > 0 && !end)
			menu->addChild(createMenuItem("Delete", "Ctrl + click", [m, s, i]() { seveAskCurve(m, s, pushseve::CO_ERASE, 0, i); }));
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!dragging || e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		mouse = mouse.plus(e.mouseDelta.div(getAbsoluteZoom()));
		ask(pushseve::CO_MOVE);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			drop();
	}
};

/// A column's little screen: what the source gave over the last 0.8 s; a
/// CURVE: its curve and where it reads (a click = its drawing).
struct SeveScope : widget::Widget {
	Seve* module = nullptr;
	int src = 0;
	SeveCurveEditor* editor = nullptr;
	facade::FbCache cache{1.f / 30.f};
	void onButton(const ButtonEvent& e) override {
		if (editor && module && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && seveTypeOf(module, src) == seve::T_CURVE) {
			editor->toggle(src);
			e.consume(this);
			return;
		}
		Widget::onButton(e);
	}
	void step() override {
		core::PaintSig g;
		if (module) {
			g.addInt(module->scopeAt_.load(std::memory_order_relaxed));
			g.addInt(module->shown().learning);
			g.addInt(module->shown().sel);
			g.addInt(seveTypeOf(module, src) == seve::T_CURVE ? static_cast<int>(module->curves_.seq.load(std::memory_order_relaxed)) : -1);
		}
		cache.step(this, g.h);
		Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!module)
			paint(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module && !cache.draw(args))
			paint(args);
		Widget::drawLayer(args, layer);
	}
	void paint(const DrawArgs& args) {
		NVGcontext* vg = args.vg;
		using namespace cernes;
		NVGcolor res = rgb(seveId().resin);
		float w = box.size.x, h = box.size.y;
		hline(vg, 3.f, w - 3.f, h / 2.f, ink(0.08f));
		if (seveTypeOf(module, src) == seve::T_CURVE) {  // (02/12)
			seve::Curve c;
			if (module)
				module->curves_.read(src, c);
			else
				c.start(seve::CS_BOUNCE);  // the browser of Rack
			seveCurvePath(vg, c, 3.f, 4.f, w - 6.f, h - 8.f);
			nvgStrokeColor(vg, module && module->shown().learning == src ? rgb(kRec) : res);
			nvgStrokeWidth(vg, 1.4f);
			nvgStroke(vg);
			float where = module ? module->shown().curveAt[src] : 0.125f;
			float x = where < 0.f ? 1.f : where;  // ONCE at rest: on END
			disc(vg, 3.f + x * (w - 6.f), h / 2.f - c.at(x) * (h / 2.f - 4.f), 2.2f, where < 0.f ? dim() : ink());
			if (module && module->shown().sel == src)
				rstroke(vg, 0.5f, 0.5f, w - 1.f, h - 1.f, 5.f, ink(0.35f), 1.f);
			return;
		}
		nvgBeginPath(vg);
		int at = module ? module->scopeAt_.load(std::memory_order_acquire) : 0;
		for (int i = 0; i < Seve::kScope; i++) {
			float v = module ? module->scope_[src][(at + 1 + i) % Seve::kScope] : std::sin(i * 0.25f + src);
			float x = 3.f + (w - 6.f) * i / (Seve::kScope - 1);
			float y = h / 2.f - v * (h / 2.f - 4.f);
			if (i == 0)
				nvgMoveTo(vg, x, y);
			else
				nvgLineTo(vg, x, y);
		}
		bool learn = module && module->shown().learning == src;
		nvgStrokeColor(vg, learn ? rgb(kRec) : res);
		nvgStrokeWidth(vg, 1.4f);
		nvgStroke(vg);
		if (module && module->shown().sel == src)
			rstroke(vg, 0.5f, 0.5f, w - 1.f, h - 1.f, 5.f, ink(0.35f), 1.f);
	}
};

/// (v10 console, the PERF report: 148 us a frame of processor, stopped, 43 of
/// them the knobs) A knob that does not show its own picture: SeveKnobRow
/// shows the 24 in one. Rack's mark of a mapped param stays (draw()).
struct SeveKnob : look::Knob {
	SeveKnob() { kfb->visible = false; }
};
/// The 24 knobs in one framebuffer, painted again only when one of them moves.
struct SeveKnobRow : widget::Widget {
	std::vector<SeveKnob*> knobs;
	facade::FbCache cache{0.f};
	void step() override {
		core::PaintSig g;
		for (SeveKnob* k : knobs)
			if (engine::ParamQuantity* q = k->getParamQuantity())
				g.addFloat(q->getScaledValue());
		cache.step(this, g.h);
		Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		for (SeveKnob* k : knobs) {
			nvgSave(args.vg);
			nvgTranslate(args.vg, k->box.pos.x - box.pos.x, k->box.pos.y - box.pos.y);
			k->paintKnob(args.vg);
			nvgRestore(args.vg);
		}
	}
};

/// The type of a column (a click = its menu) or its LEARN key.
struct SeveKey : widget::OpaqueWidget
#ifdef PUSHRACK_APP
	, appcore::Menus
#endif
{
	Seve* module = nullptr;
	int src = 0;
	bool learnKey = false;
#ifdef PUSHRACK_APP
	bool menuOf(const char* what, int n) override { return module && !learnKey && n == src && !std::strcmp(what, "source") && (typeMenu(), true); }
#endif
	facade::FbCache cache{0.f, 2.f};
	int typeNow() const { return seveTypeOf(module, src); }
	bool lit() const { return learnKey ? (module && module->shown().learning == src) : (module && module->shown().sel == src); }
	void step() override {
		core::PaintSig g;
		g.addInt(typeNow());
		g.addBool(lit());
		if (module)
			g.addInt(module->shown().targets[src] * 64 + module->shown().routes[src]);
		cache.step(this, g.h);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		NVGcontext* vg = args.vg;
		using namespace cernes;
		NVGcolor c = learnKey ? rgb(kRec) : rgb(seveId().resin);
		char w[24];
		if (learnKey) {
			int n = module ? module->shown().targets[src] + module->shown().routes[src] : 0;
			std::snprintf(w, sizeof(w), n ? "LEARN %d" : "LEARN", n);
		}
		else
			std::snprintf(w, sizeof(w), "%d %s", src + 1, seve::kTypeNames[typeNow()]);
		key(vg, 0.f, 0.f, box.size.x, box.size.y, lit(), c, w, kFontSection);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action != GLFW_PRESS || !module)
			return;
		e.consume(this);
		Seve* m = module;
		int s = src;
		if (learnKey) {
			if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
				bool on = m->shown().learning == s;
				m->learnAsk_.store(on ? -1 : s, std::memory_order_release);
				if (!on && APP && APP->scene && APP->scene->rack)
					APP->scene->rack->setTouchedParam(nullptr);  // the next knob touched is the target
			}
			return;
		}
		typeMenu();
	}
	void typeMenu() {
		Seve* m = module;
		int s = src;
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("SEVE %d", s + 1)));
		for (int t = 0; t < seve::kTypes; t++)
			menu->addChild(createCheckMenuItem(seve::kTypeNames[t], "", [m, s, t]() { return seve::typeOf(m->params[Seve::SET_PARAM + seve::pid(s, seve::K_TYPE)].getValue()) == t; },
			                                   [m, s, t]() { m->params[Seve::SET_PARAM + seve::pid(s, seve::K_TYPE)].setValue(static_cast<float>(t)); }));
		menu->addChild(new MenuSeparator);
		bool curve = typeNow() == seve::T_CURVE;
		if (curve) {  // (02/12) its drawing: a click on the little screen
			menu->addChild(createMenuLabel("Draw: click its little screen"));
			static const struct {
				const char* name;
				int key;
			} kLists[] = {{"Shape to start from", CK_SHAPES}, {"Play", CK_PLAY}, {"Trig (ONCE)", CK_TRIG}, {"Sync", CK_SYNC}, {"Grid", CK_GRID}};
			for (const auto& l : kLists) {
				int which = l.key;
				menu->addChild(createSubmenuItem(l.name, "", [m, s, which](ui::Menu* sub) { seveCurveKeyMenu(sub, m, s, which); }));
			}
			menu->addChild(createMenuItem("Random curve", "", [m, s]() { seveAskCurve(m, s, pushseve::CO_RANDOM); }));
			menu->addChild(createMenuItem("Vary the curve", "", [m, s]() { seveAskCurve(m, s, pushseve::CO_VARY); }));
			menu->addChild(new MenuSeparator);
		}
		for (int k = seve::K_OFFSET; k < (curve ? static_cast<int>(seve::K_PHASE) : static_cast<int>(seve::kKnobs)); k++) {
			ui::Slider* sl = new ui::Slider;
			sl->quantity = m->paramQuantities[Seve::SET_PARAM + seve::pid(s, k)];
			sl->box.size.x = 220.f;
			menu->addChild(sl);
		}
	}
};

}  // namespace

struct SeveWidget : ModuleWidget
#ifdef PUSHRACK_APP
	, facade::SeveSheet
#endif
{
	bool roomMade = false;
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(seveId());
		return c;
	}
	SeveWidget(Seve* module) {
		setModule(module);
#ifdef PUSHRACK_APP
		sheetFor(module);
#endif
		box.size = Vec(VG::kW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		look::addPlate(this, [](NVGcontext* vg) {
			using namespace cernes;
			const Identity& id = seveId();
			plate(vg, VG::kW, kPanelH, id);
			header(vg, VG::kW, id, "the global modulation", -1.f, seveMotif);
			static const char* const kKnobWords[VG::kKnobs] = {"RATE", "SHAPE", "DEPTH"};
			for (int c = 0; c < VG::kCols; c++) {
				if (c > 0)
					vline(vg, VG::colX(c), VG::kTypeY, VG::kOutY + 14.f, ink(0.05f));
				well(vg, VG::colCx(c) - VG::kScopeW / 2.f, VG::kScopeY, VG::kScopeW, VG::kScopeH, 5.f);
				for (int k = 0; k < VG::kKnobs; k++)
					text(vg, VG::colCx(c), VG::knobY(k) - VG::kKnobLabelUp, kKnobWords[k], kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, 0.6f);
			}
			hline(vg, kMargin, VG::kW - kMargin, VG::kRuleY, ink(0.08f));
			static const char* const kInWords[VG::kIns] = {"IN", "TRIG", "RESET"};
			for (int i = 0; i < VG::kIns; i++)
				text(vg, VG::inX(i) + kJackR + 8.f, VG::kInY, kInWords[i], kFontLabel, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			text(vg, VG::kW - kMargin, VG::kInY, "CV \xC2\xB1" "5 V", kFontSection, faint(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
		});
		Seve* m = module;
		look::addTag(this, m, Vec(VG::kTagX, VG::kTagY), VG::kTagW);
		const NVGcolor res = cernes::rgb(seveId().resin);
		auto* row = new SeveKnobRow;  // (v10) under the knobs, which take the mouse
		{
			const float r = cernes::kKnobMid + 4.f;
			row->box.pos = Vec(0.f, VG::knobY(0) - r);
			row->box.size = Vec(VG::kW, VG::knobY(VG::kKnobs - 1) - VG::knobY(0) + 2.f * r);
			addChild(row);
		}
		auto* ed = new SeveCurveEditor;  // (02/12) over the knobs: added after them
		ed->module = m;
		ed->box.pos = Vec(VG::kCurveX, VG::kCurveY);
		ed->box.size = Vec(VG::kCurveW, VG::kCurveH);
		for (int c = 0; c < VG::kCols; c++) {
			auto* tk = new SeveKey;
			tk->module = m;
			tk->src = c;
			tk->box.pos = Vec(VG::colCx(c) - VG::kTypeW / 2.f, VG::kTypeY);
			tk->box.size = Vec(VG::kTypeW, VG::kTypeH);
			addChild(tk);
			auto* sc = new SeveScope;
			sc->module = m;
			sc->src = c;
			sc->editor = ed;
			sc->box.pos = Vec(VG::colCx(c) - VG::kScopeW / 2.f, VG::kScopeY);
			sc->box.size = Vec(VG::kScopeW, VG::kScopeH);
			addChild(sc);
			static const int kKnobIds[VG::kKnobs] = {seve::K_RATE, seve::K_SHAPE, seve::K_DEPTH};
			for (int k = 0; k < VG::kKnobs; k++)
				row->knobs.push_back(look::addKnob<SeveKnob>(this, Vec(VG::colCx(c), VG::knobY(k)), Seve::SET_PARAM + seve::pid(c, kKnobIds[k]), cernes::kKnobMid, res));
			auto* lk = new SeveKey;
			lk->module = m;
			lk->src = c;
			lk->learnKey = true;
			lk->box.pos = Vec(VG::colCx(c) - VG::kTypeW / 2.f, VG::kLearnY);
			lk->box.size = Vec(VG::kTypeW, VG::kLearnH);
			addChild(lk);
			look::addJack(this, Vec(VG::colCx(c), VG::kOutY), Seve::CV_OUTPUT + c, true, res);
		}
		look::addJack(this, Vec(VG::inX(0), VG::kInY), Seve::IN_INPUT, false);
		look::addJack(this, Vec(VG::inX(1), VG::kInY), Seve::TRIG_INPUT, false);
		look::addJack(this, Vec(VG::inX(2), VG::kInY), Seve::RESET_INPUT, false);
		addChild(ed);
	}
	void step() override {
		look::Scope scope(chrome());
		look::makeRoom(this, roomMade);
		if (Seve* m = dynamic_cast<Seve*>(module)) {
			m->serviceHandles();
			// The mouse's LEARN: the next knob touched of another module.
			int learning = m->shown().learning;
			if (learning >= 0 && APP && APP->scene && APP->scene->rack) {
				app::ParamWidget* pw = APP->scene->rack->getTouchedParam();
				if (pw && pw->module && pw->module != m) {
					m->learnTarget(pw->module->id, pw->paramId, learning, 0.5f, false);
					APP->scene->rack->setTouchedParam(nullptr);
				}
			}
		}
		ModuleWidget::step();
	}
	void draw(const DrawArgs& args) override {
		look::Scope scope(chrome());
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		look::Scope scope(chrome());
		ModuleWidget::drawLayer(args, layer);
	}
	void appendContextMenu(Menu* menu) override {
		Seve* m = dynamic_cast<Seve*>(module);
		facade::appendMenu(menu, m, kSeveHelp);
		if (!m)
			return;
		menu->addChild(createSubmenuItem("LIVE (Core deck)", "", [m](ui::Menu* sub) {
			for (int i = 0; i < core::kLiveAll; ++i) {
				const std::string own = std::to_string(i % seve::kColumns + 1) + (i < core::kLiveSlots ? " Depth" : " Rate");
				sub->addChild(createSubmenuItem("LIVE " + std::to_string(i + 1), "", [m, i, own](ui::Menu* choices) {
					facade::liveSlotMenu(choices, &m->surface_->liveSet, &pushseve::liveTable(), i, own);
				}));
			}
		}));
		// (v4 balayage) GEN in each style, MUTATE: the mouse as the Push.
		menu->addChild(createSubmenuItem("GEN in a style", "", [m](ui::Menu* sub) {
			for (int st = 0; st < pushseve::kStyles; st++)
				sub->addChild(createCheckMenuItem(pushseve::kStyleNames[st], "", [m, st]() { return m->surface_->style == st; },
				                                  [m, st]() { m->genAsk_.store(st, std::memory_order_release); }));
		}));
		menu->addChild(createMenuItem("MUTATE", "New", [m]() { m->genAsk_.store(Seve::kMutateAsk, std::memory_order_release); }));
	}
};

Model* modelSeve = createModel<Seve, SeveWidget>("Seve");
