// Push ECORCE — the mastering of the rack, after ORAGE, played from the Push.
//
// The Rack side only: params, jacks, the master insert, patch JSON, the bank
// and the panel. The pads, the encoders, the strip, the masters and the chain
// are in machines/ecorce/ (Rack-free, tested): PushEcorce.hpp, Chain.hpp
// around the engines of the STUDIOFX replica (machines/studiofx/,
// copied unchanged), Loudness.hpp (BS.1770).
//
// Two ways onto the master:
//   cable     Core's Main out (or ORAGE's OUT) into IN L / R, OUT L / R to the
//             audio interface;
//   no cable  nothing in IN L / R (and "Master insert" on, the default):
//             ECORCE takes the second place of Push Core's master insert
//             (core/MasterInsert.hpp): after ORAGE when ORAGE is there,
//             else alone. Core plays what comes back (three samples late with
//             both, two with one); OUT L / R are silent then. ECORCE removed,
//             bypassed or switched off: Core's master is what it was.
// ENERGY: a CV added to ENERGY (+-10 V = +-1).
// THE LIVE BATCH (2026-11-05): a new ECORCE (and Initialize) starts on master
// 8, BYPASS (an old patch loads as saved: its params and its "state"); the
// LIVE page ("live" in the patch), the editor of the panel ("editor"), the
// alarm of the true peak on the upper row (Instrument::slotAlarm), Select +
// scene from Session (reloadStoredScene).
#include "../core/GenreTables.hpp"  // (lot 0812C genre)
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/MasterInsert.hpp"
#include "../core/RackStyleNow.hpp"  // (lot 0812I kickbasse) the style of the rack
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"  // (2026-11-05) the routes of MOD in the patch
#include "../machines/ecorce/PushEcorce.hpp"

#include <memory>

#ifdef PUSHRACK_APP
struct Ecorce : Instrument, core::AllScenesMachine {
	ALL_SCENES_MODULE(*surface_, readPanel(), writePanel(), 0)
#else
struct Ecorce : Instrument {
#endif
	enum ParamId {
		ENUMS(PANEL_PARAM, ecorce::P_COUNT),
		PARAMS_LEN
	};
	enum InputId {
		IN_L_INPUT,
		IN_R_INPUT,
		ENERGY_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		OUT_L_OUTPUT,
		OUT_R_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		LIGHTS_LEN
	};

	std::unique_ptr<pushecorce::Surface> surface_;
	std::atomic<bool> insertWanted{true};
	std::atomic<bool> insertOn{false};  // for the panel
	// What the panel asks (UI thread), taken in processAudio().

	std::atomic<int> askTool{-1};   // a pad of row 1 (pushecorce::Tool), kAskLearn = LEARN
	static constexpr int kAskLearn = 100;  // (v2)
	static constexpr int kAskDelta = 101, kAskDeltaOff = 102;  // (corr3) Shift + A/B; the panel hidden
	std::atomic<bool> askRefOff{false};  // (lot 9) the panel that asked for the reference is hidden

	std::atomic<bool> askUserSave{false};
	int editorCountdown_ = 0;  // (2026-11-05) the editor of the panel, 30 times a second
	uint32_t rackStyleSeen_ = core::rackgen::styleNow().serial.load(std::memory_order_relaxed);  // (lot 0812I kickbasse)

	Ecorce() {
		surface_ = std::make_unique<pushecorce::Surface>();
		surface_->genSeed = rack::random::u32() | 1u;  // (2026-12-10) a new machine: its own dice, not the same first GEN every time
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		using namespace ecorce;
		for (int i = 0; i < P_COUNT; i++) {
			const ParamDef& d = param(i);
			if (d.unit == U_SWITCH) {
				std::vector<std::string> labels;
				char buf[24];
				for (int k = 0; core::deviceStepName(d.steps, k, buf, sizeof(buf)); k++)
					labels.push_back(buf);
				configSwitch(i, d.min, d.max, d.def, d.name, labels);
			}
			else if (i == P_LIM_LEVEL) {
				std::vector<std::string> labels;
				char buf[24];
				for (int k = 0; k <= 16; k++) {
					std::snprintf(buf, sizeof(buf), "%.1f dBFS (+%.1f dBu)", static_cast<double>(limitDbfs(k)), static_cast<double>(n2254::limitDbu(k)));
					labels.push_back(buf);
				}
				configSwitch(i, d.min, d.max, d.def, d.name, labels);
			}
			else if (d.unit == U_DB)
				configParam(i, d.min, d.max, d.def, d.name, " dB");
			else if (d.unit == U_DBFS)
				configParam(i, d.min, d.max, d.def, d.name, " dBFS");
			else if (d.unit == U_LUFS)
				configParam(i, d.min, d.max, d.def, d.name, " LUFS");
			else if (d.unit == U_OCT)  // (lot 10) the knob counts octaves
				configParam(i, d.min, d.max, d.def, d.name, " Hz", 2.f, 20.f);
			else if (d.unit == U_Q)
				configParam(i, d.min, d.max, d.def, d.name, "", 2.f, 1.f);
			else if (d.unit == U_BAL)
				configParam(i, d.min, d.max, d.def, d.name, " %", 0.f, 100.f);
			else
				configParam(i, d.min, d.max, d.def, d.name, " %", 0.f, 100.f);
		}
		configInput(IN_L_INPUT, "Master left (Push Core's Main out, or ORAGE's). Nothing here: ECORCE is Core's master insert after ORAGE, no cable");
		configInput(IN_R_INPUT, "Master right (normalled to left)");
		configInput(ENERGY_INPUT, "ENERGY CV (+-10 V = +-1, added to the strip)");
		configOutput(OUT_L_OUTPUT, "Left (silent while ECORCE is Core's master insert)");
		configOutput(OUT_R_OUTPUT, "Right");
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
		surface_->setSampleRate(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f);
		startFresh();  // (lot 0812) a new ECORCE: a GEN with LEARN (BYPASS before: -4 dB on the rack)
	}
	/// (2026-11-05) The start of a new ECORCE: master 8 BYPASS recalled, the
	/// params with it. A patch is read over it (its params, its state).
	void startBypass() {
		surface_->startBypass();
		writePanel();
	}
	/// (lot 0812) A new ECORCE: BYPASS, then a GEN of pushecorce::kStartStyle
	/// whose LEARN waits for the sound. A patch is read over it (its params,
	/// its state: an old patch on BYPASS stays on BYPASS).
	void startFresh() {
		surface_->startFresh();
		writePanel();
	}
	~Ecorce() override { core::masterInsert().releasePost(id); }
	void onRemove(const RemoveEvent& e) override {
		core::masterInsert().releasePost(id);
		Instrument::onRemove(e);
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Module::onSampleRateChange(e);
		surface_->setSampleRate(e.sampleRate);
	}

	// --- Instrument -----------------------------------------------------------------------
	const char* pushName() const override { return "Ecorce"; }
	push::PushColor pushColor() const override { return push::PushColor::Orange; }
	push::ButtonColor slotColor() const override { return push::ButtonColor::Amber; }
	float* tempCell(int t) override { return t >= PANEL_PARAM && t < PANEL_PARAM + ecorce::P_COUNT ? &surface_->set.v[t - PANEL_PARAM] : nullptr; }  // (corrjeu) TEMP
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override { return t.ref >= 0 && t.ref < ecorce::P_COUNT ? PANEL_PARAM + t.ref : -1; }
#endif
	int autoTarget(int encoder) const override { return surface_->encoderParam(encoder); }
	// (corrmod) its settings are its Rack params: what moves one is said under the finger
	const core::ModTable* refTable() const override { return &pushecorce::modTable(); }
	int modRefUnder(int encoder) const override { return surface_->encoderParam(encoder); }
	bool pageDiceAllowed() const override { return false; }  // (reanalyse 4, manques) the master: no dice
	core::ChainLink* chainLinks(int& n) override {  // (reanalyse 4, manques) "?" chains
		n = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return surface_->sceneChain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return core::chainAnyDue(surface_->sceneChain);
	}
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	const char* rateAbsent() const override { return "it shapes the master: no clock of its own"; }
	int ownDevicePages() const override { return 1 + pushecorce::kDevPages; }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override { surface_->devicePage(page); }
	const core::TabSet* deviceTabs() const override { return &pushecorce::kTabs; }
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_->legend(l, shiftLayer);
		return !l.empty();
	}
	// The masters, for Session.
#ifdef PUSHRACK_APP
	bool appEmptyPlays() const override { return false; }
	void appSceneBlank(int scene) override { surface_->blankScene(scene); }
#endif
	int patternCount() const override { return ecorce::kScenes; }
	int currentPattern() const override { return surface_->sceneNow; }
	int queuedPattern() const override { return surface_->queued; }
	uint32_t usedPatterns() const override { return surface_->usedScenes(); }
	void selectPattern(int pattern) override { surface_->askScene(pattern, false); }
	void launchPattern(int pattern) override { surface_->askScene(pattern, true); }
	// (lot1512 surface) The rack crossfader (core/RackXfade.hpp): the master slides
	// to its master in rack scene B.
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
	// Browse: the factory masters, then the eight of the scene buttons; User = the bank.
	int browseCount() const override { return surface_->browseCount(); }
	int browseCurrent() const override { return surface_->browseCurrent(); }
	const char* browseWhat() const override { return "MASTER"; }
	void browseItem(int index, char* idBuf, size_t idSize, char* name, size_t nameSize) const override {
		surface_->browseItem(index, idBuf, idSize, name, nameSize);
	}
	void browsePageName(int page, char* out, size_t size) const override { surface_->browsePageName(page, out, size); }
	// (lot 0812C genre) The eight factory masters by what they are used in
	// (core/GenreTables.hpp); the scenes have none. GEN's style follows.
	uint32_t browseGenres(int index) const override {
		return index >= 0 && index < ecorce::kPresetCount ? core::genreOfNamed(ecorce::preset(index).name) : 0u;
	}
	int browseGenreOfGen() const override { return core::genreFirst(core::genreOfNamed(ecorce::styles::kStyleNames[surface_->genStyle])); }
	void browseGenrePick(int g) override {
		const int st = core::genreStyleForMaskNamed(g, ecorce::styles::MS_COUNT, surface_->genStyle, [](int k) { return core::genreOfNamed(ecorce::styles::kStyleNames[k]); }, [](int k) { return ecorce::styles::kStyleNames[k]; });
		if (st < 0 || st == surface_->genStyle)
			return;
		surface_->genStyle = st;
		surface_->guide.say("GEN style: %s", ecorce::styles::kStyleNames[st]);
	}
	void browseLoad(int index) override {
		readPanel();
		surface_->browseLoad(index);
		writePanel();
	}

	// The bank of its own (User, core/UserBank.hpp): the controls, in
	// <Rack user folder>/PushRack/user/Ecorce/.
	const char* userFolder() const override { return "Ecorce"; }
	void userCapture() override {
		readPanel();
		surface_->userCapture();
	}
	json_t* userEncode() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Ecorce"));
		json_object_set_new(rootJ, "version", json_integer(1));
		json_object_set_new(rootJ, "name", json_string(surface_->userName));
		json_t* v = json_array();
		for (float x : surface_->userSnap.v)
			json_array_append_new(v, json_real(x));
		json_object_set_new(rootJ, "values", v);
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* v = json_object_get(rootJ, "values");
		if (!machine || std::string(json_string_value(machine) ? json_string_value(machine) : "") != "Ecorce" || !json_is_array(v))
			return false;
		ecorce::Settings& s = surface_->userIn;
		for (int i = 0; i < ecorce::P_COUNT; i++) {
			const ecorce::ParamDef& d = ecorce::param(i);
			json_t* x = json_array_get(v, i);
			s.v[i] = x ? math::clamp(static_cast<float>(json_number_value(x)), d.min, d.max) : d.def;
		}
		return true;
	}
	bool soundInitHas() const override { return true; }  // (corrmod, M18) INIT: Delete + Browse
#ifdef PUSHRACK_APP
	void appStartAgain() override {
		readPanel();
		surface_->startAgain();
		writePanel();
	}
#endif
	void soundInit() override {
		readPanel();
		surface_->soundInit();
		writePanel();
	}
	void userApply() override {
		readPanel();
		surface_->userApply();
		writePanel();
	}

	machine::Context context() const {
		machine::Context c;
		c.scale = &scale();
		c.root = root();
		c.running = running();
		c.shift = shiftHeld();
		c.swing = swing();
		return c;
	}
	void readPanel() {
		pushecorce::Surface& s = *surface_;
		// (lot 0812) INPUT or OUTPUT moved on the panel (a knob, Core's double
		// touch, automation) while LEARN runs or waits: the hand has the level.
		if ((s.learning() || s.learnWait) && !s.dirty
		    && (params[PANEL_PARAM + ecorce::P_INPUT].getValue() != s.set.v[ecorce::P_INPUT]
		        || params[PANEL_PARAM + ecorce::P_OUT].getValue() != s.set.v[ecorce::P_OUT]))
			s.learnStop();
		for (int i = 0; i < ecorce::P_COUNT; i++)
			s.set.v[i] = params[PANEL_PARAM + i].getValue();
	}
	void writePanel() {
		for (int i = 0; i < ecorce::P_COUNT; i++)
			if (params[PANEL_PARAM + i].getValue() != surface_->set.v[i])
				params[PANEL_PARAM + i].setValue(surface_->set.v[i]);
		surface_->dirty = false;
	}
	void onFocusChanged(bool f) override {
		if (!f)
			surface_->releaseAll();
	}
	void onPushEvent(const push::PushEvent& e) override {
		readPanel();
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e, context());
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { surface_->capture(s); });
		if (surface_->dirty)
			writePanel();
	}
	void onTick(int64_t tick) override { surface_->onTick(tick); }
	void onRackEnergy(float offset) override { surface_->rackEnergy(offset); }
	// (2026-11-05) Session's Select + scene: no AUTO STORE here, the master as stored.
	bool reloadStoredScene(int scene) override {
		readPanel();
		bool ok = surface_->reloadScene(scene);
		writePanel();
		return ok;
	}
	// (lot 0812) Duplicate + a rack scene on the Session page: a real copy.
	bool rackCopyHas() const override { return true; }
	// (lot 0812I kickbasse) THE RACK'S GEN, MUTATE, ANCHOR and its style (core/RackGen.hpp):
	// a master of the rack's style by name (ACIDCORE, ACID, DUB included), on the bar.
	int rackStyleCount() const override { return ecorce::styles::MS_COUNT; }
	const char* rackStyleName(int i) const override { return ecorce::styles::kStyleNames[i]; }
	bool rackGenHas() const override { return true; }
	bool rackTargetCan(int t, bool into) const override { return !into && (t == core::rackgen::T_ALL || t == core::rackgen::T_SOUND); }
	bool genInProgress() const override { return surface_->genQueued; }
	void rackGen(uint32_t seed, int style, float amount, const char* label) override {
		(void) amount;
		(void) label;
		readPanel();
		surface_->rackGenStyle(seed, style);
		writePanel();
	}
	void rackMutate(uint32_t seed, int kind, float amount, const char* label) override {
		(void) seed;
		(void) kind;
		(void) amount;
		(void) label;
		readPanel();
		surface_->mutatePress();
		writePanel();
	}
	void rackAnchor(const char* label) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourA)
		(void) label;
		readPanel();
		surface_->genBack();
		rackIdleIfNoKeep(stamp);  // (lot2012 retourA) no anchor: idle (the rack's Undo leaves it)
		writePanel();
	}
	void rackCopyScene(int scene) override {
		readPanel();
		surface_->copyScene(scene);
		writePanel();
	}
	// (lot 0812F finitions) Duplicate + scene + another scene: the content copied.
	bool rackCopyFromHas() const override { return true; }
	void rackCopySceneFrom(int from, int to) override {
		readPanel();
		surface_->copySceneFrom(from, to);
		writePanel();
	}
	void rackClearScene(int scene) override {
		readPanel();
		surface_->clearScene(scene);
		writePanel();
	}
	// The LIVE page (core/Live.hpp): the eight encoders of Note, for Push
	// Core's console and the panel.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }  // (2026-11-05) MOD by gesture
	void liveTurn(int slot, int delta, bool fine) override {
		readPanel();
		surface_->liveEncoder(slot, delta, fine);
		writePanel();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}

	/// What the panel asked for (the UI thread), on the audio thread.
	void takePanelAsks() {
		pushecorce::Surface& s = *surface_;

		int t = askTool.load(std::memory_order_relaxed) < 0 ? -1 : askTool.exchange(-1, std::memory_order_acq_rel);  // (corr3) read first
		if (t == kAskLearn) {  // (v2) Shift + click on RESET, or the menu: LEARN
			readPanel();
			s.learnPress();
		}
		else if (t == kAskDelta || (t == kAskDeltaOff && s.mon.delta))
			s.deltaPress();
		else if (t >= 0 && t < pushecorce::T_COUNT) {
			readPanel();
			s.toolDownAt(t);
			s.toolDown[t] = false;  // a click is a tap
		}
		if (askRefOff.load(std::memory_order_relaxed) && askRefOff.exchange(false, std::memory_order_acq_rel))  // (lot 9)
			s.refHear(false);
		if (askUserSave.load(std::memory_order_relaxed) && askUserSave.exchange(false, std::memory_order_acq_rel) && !userBank_.saving()) {
			userCapture();
			userBank_.askSave();
		}
		// (2026-11-05) The LIVE menu, the editor of the panel (each with its Undo).
		s.takeLiveAsk();
		s.takeEditorAsks();
		if (s.userSaveAsked) {
			s.userSaveAsked = false;
			if (!userBank_.saving()) {
				userCapture();
				userBank_.askSave();
				flash("USER: saving...");
			}
		}
	}

	void processAudio(const ProcessArgs& args) override {
		pushecorce::Surface& s = *surface_;
		if (s.chain.sampleRate != args.sampleRate)
			s.setSampleRate(args.sampleRate);  // (onSampleRateChange does it first)
		s.setRunning(running());
		if (!s.dirty)
			readPanel();
		takePanelAsks();

		bool cable = inputs[IN_L_INPUT].isConnected() || inputs[IN_R_INPUT].isConnected();
		core::MasterInsert& ins = core::masterInsert();
		bool asInsert = !cable && insertWanted.load(std::memory_order_relaxed) && ins.claimPost(id);
		if (!asInsert && ins.ownerPost() == id)
			ins.releasePost(id);
		insertOn.store(asInsert, std::memory_order_relaxed);
		s.insert = asInsert;
		if (asInsert)  // (lot 0812) on BYPASS Core keeps its makeup (core/MasterInsert.hpp)
			ins.setPostMasters(!s.stagesOut());

		float l = 0.f, r = 0.f;
		bool have = true;
		if (asInsert)
			have = ins.takePost(args.frame, l, r);
		else {
			l = inputs[IN_L_INPUT].getVoltageSum();
			r = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : l;
		}
		s.cvEnergy = inputs[ENERGY_INPUT].isConnected() ? math::clamp(inputs[ENERGY_INPUT].getVoltage() / 10.f, -1.f, 1.f) : 0.f;
		s.tempoNow = transport().bpm.load(std::memory_order_relaxed);  // (lot 9) the reference on the bar
		s.mod.lfoNow = s.routeLfo.advance(args.sampleTime, s.tempoNow);  // (2026-11-05) MOD
		s.process(l, r);
		s.advance(args.sampleTime);
		// (2026-11-05) The true peak over 0 dBTP: the upper row's button blinks red.
		slotAlarm.store(s.peakAlarm(), std::memory_order_relaxed);
		if (--editorCountdown_ <= 0) {
			editorCountdown_ = static_cast<int>(args.sampleRate / 30.f);
			s.mod.publish();  // LINKS reads the published routes, even with the editor closed
			s.publishEditor();
			// (lot 0812I kickbasse) the style of the rack chosen on Session: the next GEN's, by name
			int genre = core::rackgen::kOwn;
			if (core::rackgen::styleSince(rackStyleSeen_, genre) && genre >= 0)
				s.rackStyleTake(rackStyleFor(genre));
		}
		if (asInsert) {
			ins.postLate.store(s.chain.latencySamples(), std::memory_order_relaxed);  // (1.4) an exported file begins on its bar line
			if (have)
				ins.givePost(args.frame, l, r);
			outputs[OUT_L_OUTPUT].setVoltage(0.f);
			outputs[OUT_R_OUTPUT].setVoltage(0.f);
		}
		else {
			outputs[OUT_L_OUTPUT].setVoltage(l);
			outputs[OUT_R_OUTPUT].setVoltage(r);
		}
		if (s.dirty)
			writePanel();
	}

	void render(core::Canvas& c) override {
		surface_->render(c, context());
		surface_->publishState();
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}
	void onReset() override {
		pushecorce::Surface& s = *surface_;
		for (int i = 0; i < ecorce::kScenes; i++)  // (patterns32) the factory in A1-A8, B-D empty
			if (i < 8)
				ecorce::presetScene(i, s.scene[i]);
			else
				s.scene[i] = ecorce::Scene();
		s.sceneNow = s.queued = -1;
		s.sceneChain.clear();  // (2026-11-04) nothing chains
		s.mon = ecorce::Monitor();
		s.chain.resetMeter();
		s.liveSet.a.clear();  // (2026-11-05) every LIVE encoder its own
		s.liveSet.learning = -1;
		s.undo.clear();
		s.set.v[ecorce::P_ENERGY] = ecorce::Settings().v[ecorce::P_ENERGY];  // (an2212 robot) recall() and GEN keep the strip's
		startFresh();  // (lot 0812) Initialize = a new ECORCE: a GEN with LEARN
	}

	// --- the patch ---------------------------------------------------------------------
	json_t* dataToJson() override {
		json_t* root = json_object();
		json_object_set_new(root, "insert", json_boolean(insertWanted.load()));
		std::string text;
		surface_->save(text);
		json_object_set_new(root, "state", json_string(text.c_str()));
		// (2026-11-04) The chain of the masters (core/SceneChain.hpp), when there is one.
		char chain[core::kChainTextMax];
		surface_->chainSave(chain, sizeof(chain));
		if (chain[0])
			json_object_set_new(root, "sceneChain", json_string(chain));
		// (2026-11-05) The LIVE page, by key; the editor of the panel.
		json_object_set_new(root, "live", facade::liveToJson(surface_->liveSet, pushecorce::modTable()));
		facade::modRoutesToJson(root, surface_->mod, pushecorce::modTable());  // (2026-11-05) MOD by gesture
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(surface_->editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(surface_->editor.panelTab.load()));
		json_object_set_new(root, "editor", ed);
		if (!surface_->ref.path().empty())  // (lot 9) the reference: where its file is
			json_object_set_new(root, "ref", json_string(surface_->ref.path().c_str()));
		return root;
	}
	void dataFromJson(json_t* root) override {
		if (json_t* v = json_object_get(root, "insert"))
			insertWanted.store(json_boolean_value(v));
		if (json_t* st = json_object_get(root, "state"))
			surface_->load(json_string_value(st));
		// (2026-11-17) A CLUB or PSY LOUD of before 17/11 playing: its knobs as its master now is.
		if (surface_->updatedNow) {
			float v[ecorce::P_COUNT];
			for (int i = 0; i < ecorce::P_COUNT; i++)
				v[i] = params[PANEL_PARAM + i].getValue();
			surface_->updatePanel(v);
			for (int i = 0; i < ecorce::P_COUNT; i++)
				params[PANEL_PARAM + i].setValue(v[i]);
		}
		// (2026-11-04) An old patch has no "sceneChain": nothing chains.
		json_t* chainJ = json_object_get(root, "sceneChain");
		surface_->chainLoad(chainJ ? json_string_value(chainJ) : nullptr);
		// (2026-11-05) An old patch: every LIVE encoder its own, the panel on its first tab.
		facade::liveFromJson(json_object_get(root, "live"), surface_->liveSet, pushecorce::modTable());
		facade::modRoutesFromJson(root, surface_->mod, pushecorce::modTable());  // (2026-11-05) absent: none
		json_t* ed = json_object_get(root, "editor");
		surface_->editor.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		surface_->editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		// (lot 9) The reference, read on its own thread; a file that is gone is said on the panel, and kept.
		const char* refPath = json_string_value(json_object_get(root, "ref"));
		if (surface_->ref.path() != (refPath ? refPath : ""))
			surface_->ref.ask(refPath ? refPath : "");
		readPanel();
	}
};

static_assert(static_cast<int>(Ecorce::PANEL_PARAM) == 0, "the ids of the params are those of ecorce::Param");

#include "../facades/EcorceFacade.hpp"

Model* modelEcorce = createModel<Ecorce, EcorceWidget>("Ecorce");
