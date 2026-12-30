// Push ORAGE — the performance effects and the sound of the transitions, on
// the master, played from the Push.
//
// The Rack side only: params, jacks, the master insert, patch JSON, the bank
// and the panel. The pads, the encoders, the strip, the scenes, the recorded
// transitions and the chain are in machines/orage/PushOrage.hpp (Rack-free,
// tested), built around engines of the replicas (machines/orage/Chain.hpp).
//
// Two ways onto the master:
//   cable     Core's Main out into IN L / R, OUT L / R to the audio interface;
//   no cable  nothing in IN L / R (and "Master insert" on, the default): ORAGE
//             is Push Core's master insert (core/MasterInsert.hpp). Core sends
//             its master here and plays what comes back, two samples later;
//             OUT L / R are silent then (Core's Main out carries it). ORAGE
//             removed, bypassed or switched off: Core's master is untouched.
//   send bus  nothing in IN L / R and the menu "On a send bus of Push Core" on
//             A (B): ORAGE takes Core's Send A (B) and gives Return A (B), no
//             cable (core/SendBus.hpp, CLAIRIERE); it is not the master insert
//             then. Choosing a bus turns SEND on (only what ORAGE adds).
// SC: the side chain of PUMP (its source on SC IN) and of DUCK. With nothing
// in SC, DUCK (and PUMP set to BUS) follow the side-chain bus: the kick FORET
// publishes (core/Sidechain.hpp).
// ENERGY: a CV added to ENERGY (+-10 V = +-1). GATE: channel n holds effect
// "Gate input plays" + n (the menu). SLOT: a trigger plays the slot edited in
// Clip (poly: channel n plays T n+1). IMPACT: a 1 ms trigger at each impact
// (the landing of a transition, a slot, the IMPACT pad). PROGRESS: 0-10 V,
// how far the transition (or the slot, or the riser) has come.
// MOD 1-4 / CV OUT 1-2 (the assignable jacks, core/ModIn.hpp, appended to the
// params, inputs and outputs): a MOD jack adds its CV to the control chosen
// (right-click it or its label, or at the Push Device > MOD 2/3 CV IN), the
// amount knobs are Rack params after P_COUNT; a CV OUT gives the source chosen
// (MOD 3/3 CV OUT). Saved in the patch by key ("modIn", "cvOut").
#include "../core/GenreTables.hpp"  // (lot 0812C genre)
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/LiveLanes.hpp"
#include "../core/MasterInsert.hpp"
#include "../core/SendBus.hpp"
#include "../core/Sidechain.hpp"
#include "../core/SongLink.hpp"  // (lot 9, orage2) does the arrangement play
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"  // (2026-11-05) the routes of MOD in the patch
#include "../machines/orage/PushOrage.hpp"

#ifdef PUSHRACK_APP
struct Orage : Instrument, core::AllScenesMachine {
	ALL_SCENES_MODULE(*surface_, readPanel(), writePanel(), PANEL_PARAM)
#else
struct Orage : Instrument {
#endif
	enum ParamId {
		ENUMS(PANEL_PARAM, orage::P_COUNT),
		ENUMS(MODAMT_PARAM, core::kModIns),  // the assignable jacks (appended)
		COLOR_PARAM,  // (2026-11-05) COLOR and ECHO, Note's encoders 6 and 8 (appended)
		ECHO_PARAM,
		LEXBASS_PARAM,  // (2026-11-05, son) the character of the five 224s, FX 5/5 (appended)
		LEXDIFF_PARAM,
		LEXMOD_PARAM,
		ENUMS(FEEL_PARAM, orage::kFeels),  // (lot 9, orage2) REPEAT 5/5 (appended)
		COMBTUNE_PARAM,
		SIRENBEND_PARAM,
		// (lot 9, orage2) What is held, for the curves of the arrangement (and a MIDI map):
		// the slot that plays, each effect, each variant of a favourite. No setting of the
		// sound: at 0 when nothing holds them, not in the scenes, 0 again in a patch opened.
		PLAYS_PARAM,
		ENUMS(HOLD_PARAM, pushorage::kHolds),  // a variant to come: at the end
		PARAMS_LEN
	};
	enum InputId {
		IN_L_INPUT,
		IN_R_INPUT,
		SC_INPUT,
		ENERGY_INPUT,
		GATE_INPUT,
		SLOT_INPUT,
		ENUMS(MOD_INPUT, core::kModIns),  // the assignable jacks (appended)
		VOX_INPUT,  // (2026-11-17, SONS2 voix) a voice for the VOCODER of the machines (core/VoiceBus.hpp)
		INPUTS_LEN
	};
	enum OutputId {
		OUT_L_OUTPUT,
		OUT_R_OUTPUT,
		IMPACT_OUTPUT,
		PROGRESS_OUTPUT,
		ENUMS(CVOUT_OUTPUT, core::kCvOuts),  // the assignable jacks (appended)
		OUTPUTS_LEN
	};
	enum LightId {
		LIGHTS_LEN
	};

	std::unique_ptr<pushorage::Surface> surface_;
	std::atomic<bool> insertWanted{true};
	std::atomic<bool> insertOn{false};  // for the panel
	std::atomic<int> coreBus{0};        // 0 = no send bus, 1 = Send A, 2 = Send B (core/SendBus.hpp)
	// (r2) SEND C: ORAGE fed by each machine of a Push slot (its AudioLink, no
	// cable) times its send (the surface's sendC, + TRANSIT 7/7), its out
	// handed to Core as its own channel. Below a cable and a send bus, above
	// the master insert. Saved ("sendC"; absent: off).
	std::atomic<bool> sendCOn{false};
	core::Registry::Ref sendCRef_[8] = {};
	int sendCScan_ = 0;
	// What the panel asks (UI thread), taken in processAudio().
	std::atomic<int> askScene{-1};        // n = recall scene n (on the bar while running), 100 + n = store it
	std::atomic<uint32_t> askFamily{0};   // bit f: toggle family f
	std::atomic<bool> askUnlatch{false}, askInit{false}, askUserSave{false};
	std::atomic<int> askPreset{-1};
	std::atomic<int> askGateFx{-1};
	int editorPublish_ = 0;  // samples since the editor of the panel was published
	int missed_ = 0;         // (2026-11-12, final) samples the insert got nothing from Core
	int panelCountdown_ = 0; // (2026-11-12, final) the panel is read once a block of 16 samples
	static constexpr int kPanelBlock = 16;
	// The machines at hand (2026-11-03, core/LiveLanes.hpp): Core tells this
	// link the turns of ORAGE's deck (a slot recording writes them) and takes
	// from it the turns of a slot played back. Claimed once the module has its id.
	core::LaneLink lanes_;
	bool lanesClaimed_ = false;

	Orage() {
		surface_ = std::make_unique<pushorage::Surface>();
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		using namespace orage;
		for (int e = 0; e < kEffects; e++)
			for (int k = 0; k < kFxParams; k++) {
				int id = fxParam(e, k);
				const FxParamDef& d = kFx[e].p[k];
				ParamRange r = paramRange(id);
				std::string name = std::string(kFx[e].name) + " " + (d.name ? d.name : "(unused)");
				if (d.kind == core::DEV_SWITCH) {
					std::vector<std::string> labels;
					char buf[16];
					for (int i = 0; core::deviceStepName(d.steps, i, buf, sizeof(buf)); i++)
						labels.push_back(buf);
					configSwitch(id, r.min, r.max, r.def, name, labels);
				}
				else if (d.kind == core::DEV_PERCENT)
					configParam(id, r.min, r.max, r.def, name, " %", 0.f, 100.f);
				else if (d.kind == core::DEV_BIPOLAR)
					configParam(id, r.min, r.max, r.def, name, "", 0.f, 10.f, -5.f);
				else
					configParam(id, r.min, r.max, r.def, name, "", 0.f, 10.f);
			}
		configParam(G_ENERGY, 0.f, 1.f, 0.f, "Tension (the strip with nothing held: high-pass, drive, space)", " %", 0.f, 100.f);
		configSwitch(G_MORPH, 0.f, kMorphSteps - 1.f, 0.f, "Scene morph", {"off", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars"});
		configSwitch(G_TRANS, 0.f, 1.f, 1.f, "Transition sounds", {"off", "on"});
		configParam(G_TRANS_AMT, 0.f, 1.f, 0.7f, "Transition sounds amount", " %", 0.f, 100.f);
		configParam(G_CEILING, 0.f, 1.f, 0.8f, "Limiter ceiling", " V", 0.f, 6.f, 4.f);
		configParam(G_BASE, 0.f, 1.f, 0.6f, "Depth of a pad pressed lightly", " %", 0.f, 100.f);
		configSwitch(G_QUANT, 0.f, 1.f, 1.f, "Pads on the next sixteenth (destroy, cuts, impacts)", {"off", "on"});
		configSwitch(G_ORDER, 0.f, kOrders - 1.f, 0.f, "Order of the families",
		             {"filter, cut, repeat, destroy, riser, space", "repeat first", "destroy last"});
		for (int f = 0; f < kFamilies; f++)
			configParam(G_LEVEL + f, 0.f, 1.f, 1.f, std::string(kFamilyNames[f]) + " level", " %", 0.f, 100.f);
		configSwitch(G_SEND, 0.f, 1.f, 0.f, "Send (only what ORAGE adds)", {"off", "on"});
		configSwitch(G_BYPASS, 0.f, 1.f, 0.f, "Bypass", {"off", "on"});
		configSwitch(G_HOLD, 0.f, 1.f, 0.f, "Every press latches", {"off", "on"});
		configParam(G_DUCK, 0.f, 1.f, 0.f, "Duck (the master under the kick: SC, else the side-chain bus)", " %", 0.f, 100.f);
		configParam(G_DUCK_REL, 0.f, 1.f, 0.4f, "Duck release", " ms", 0.f, 400.f, 30.f);
		// (2026-11-05) A new ORAGE: the depth only (the rack ENERGY no longer thins the mix); an old patch keeps its choice.
		configSwitch(G_RACK_NRG, 0.f, 1.f, 1.f, "Rack ENERGY (Session) moves", {"the tension and the depth", "the depth only"});
		static const std::vector<std::string> kRates = {"1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars"};
		static const std::vector<std::string> kShapes = {"sine", "triangle", "saw up", "saw down", "square", "sample & hold"};
		for (int e = 0; e < kEffects; e++) {
			std::string fx = kFx[e].name;
			std::vector<std::string> dest = {"amount"};
			for (int k = 0; k < kFxParams; k++)
				dest.push_back(kFx[e].p[k].name ? kFx[e].p[k].name : "(unused)");
			configSwitch(lfoParam(e, LFO_RATE), 0.f, kLfoRates - 1.f, 2.f, fx + " LFO rate", kRates);
			configSwitch(lfoParam(e, LFO_SHAPE), 0.f, kLfoShapes - 1.f, 0.f, fx + " LFO shape", kShapes);
			configSwitch(lfoParam(e, LFO_DEST), 0.f, 4.f, 0.f, fx + " LFO destination", dest);
			configParam(lfoParam(e, LFO_DEPTH), 0.f, 1.f, 0.f, fx + " LFO depth", " %", 0.f, 100.f);
		}
		configParam(COLOR_PARAM, 0.f, 1.f, 0.5f, "Color (the DJ filter: left low-pass, right high-pass, centre a wire)", " %", 0.f, 200.f, -100.f);
		configParam(ECHO_PARAM, 0.f, 1.f, 0.f, "Echo (a throw into DELAY, then DUB)", " %", 0.f, 100.f);
		configParam(LEXBASS_PARAM, 0.f, 1.f, 0.5f, "224 bass time (x the mid time)", "x", 4.f, 0.5f);
		configParam(LEXDIFF_PARAM, 0.f, 1.f, orage::kLexDiffRest, "224 diffusion", "", 0.f, 62.f, 1.f);
		configSwitch(LEXMOD_PARAM, 0.f, orage::kLexModSteps - 1.f, 2.f, "224 mode enhancement", {"off", "slow", "normal", "deep", "wide"});
		for (int i = 0; i < kFeels; i++)
			configSwitch(FEEL_PARAM + i, 0.f, 2.f, 0.f, std::string(kFx[kFeelFx[i]].name) + " feel", {"straight", "triplet", "dotted"});
		configSwitch(COMBTUNE_PARAM, 0.f, 2.f, 0.f, "Comb tuning", {"free", "in the scale", "a chord of the scale"});
		configParam(SIRENBEND_PARAM, 0.f, 1.f, 0.f, "Siren bend (the dose raises its pitch)", " octaves", 0.f, 2.f);
		std::vector<std::string> plays = {"none"};
		for (int i = 0; i < kSlots; i++)
			plays.push_back(string::f("T%d", i + 1));
		configSwitch(PLAYS_PARAM, 0.f, static_cast<float>(kSlots), 0.f, "Transition that plays", plays)->randomizeEnabled = false;
		for (int h = 0; h < pushorage::kHolds; h++) {
			engine::ParamQuantity* q = configParam(HOLD_PARAM + h, 0.f, 100.f, 0.f, std::string(pushorage::holdName(h)) + " held", " %");
			q->snapEnabled = true;
			q->randomizeEnabled = false;
		}
		configInput(IN_L_INPUT, "Master left (Push Core's Main out). Nothing here: ORAGE is Core's master insert, no cable");
		configInput(IN_R_INPUT, "Master right (normalled to left)");
		configInput(SC_INPUT, "Side chain of PUMP and DUCK (nothing here: the side-chain bus, FORET's kick)");
		configInput(ENERGY_INPUT, "ENERGY CV (+-10 V = +-1, added to the strip)");
		configInput(GATE_INPUT, "Gate: holds an effect (channel n: the effect of the menu + n)");
		configInput(SLOT_INPUT, "Trigger: plays the slot edited in Clip (poly: channel n plays T n+1)");
		configInput(VOX_INPUT, "VOX: a voice (a microphone through Rack's Audio) for the VOCODER insert of the machines (MOD = VOX IN)");
		configOutput(OUT_L_OUTPUT, "Left (silent while ORAGE is Core's master insert)");
		configOutput(OUT_R_OUTPUT, "Right");
		configOutput(IMPACT_OUTPUT, "Impact trigger (the landing of a transition, a slot, the IMPACT pad)");
		configOutput(PROGRESS_OUTPUT, "Progress of the transition, the slot or the riser (0-10 V)");
		// The assignable jacks: the target / source by right click on the jack
		// (or its label), or at the Push (Device > MOD 2/3 CV IN, 3/3 CV OUT).
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), "%", 0.f, 100.f)
			    ->description = "+5 V at +100 % = the whole travel of the control chosen.";
			configInput(MOD_INPUT + i, string::f("MOD %d: added to the control chosen (right-click the jack), its knob does not move. "
			                                     "Not CEILING, SEND, BYPASS, HOLD (the master)", i + 1));
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right-click the jack): LFO, ENERGY, MORPH, FX DEPTH, "
			                                         "PMP/DUCK, a control...", o + 1));
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
		surface_->setSampleRate(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f);
		surface_->lanes = &lanes_;
		readPanel();  // (2026-11-12, final) seen_ = the panel from the start
		surface_->xyFull = true;  // (lot1512 liste) a new ORAGE: the XY pad at 100 % under the finger (a patch: its key)
	}
	~Orage() override {
		core::laneLinks().release(&lanes_);
		core::masterInsert().release(id);
		for (int b = 0; b < core::kSendBuses; b++)
			core::sendBus(b).release(id);
	}
	void onRemove(const RemoveEvent& e) override {
		core::laneLinks().release(&lanes_);
		lanesClaimed_ = false;
		core::masterInsert().release(id);
		for (int b = 0; b < core::kSendBuses; b++)
			core::sendBus(b).release(id);
		Instrument::onRemove(e);
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Module::onSampleRateChange(e);
		surface_->setSampleRate(e.sampleRate);
	}

	// --- the charter: rack transitions and rack energy --------------------------------
	// Core calls onTransition() / onRackEnergy() from Instrument::process(), on
	// the audio thread, so they go straight to the surface. They must: on the
	// landing downbeat Core calls (kind, 1) then (0, 0) in the same process(),
	// and anything that waited for processAudio() would only see (0, 0) and
	// lose the landing (no impact, the risers cut short).
	/// kind 0 none, 1 BUILD, 2 CUT, 3 BREAKDOWN, 4 FADE; progress 0 -> 1.
	void transition(int kind, float progress) {
		// (2026-11-17, fix) Its length from Core's plan: the pace right from the first tick.
		::transition::Link::Plan p = ::transition::shared().read();
		int span = p.kind == kind && p.landing > p.from ? static_cast<int>(p.landing - p.from) : 0;
		surface_->transition(kind, progress, span);
	}
	/// Offset -1..+1 of the rack energy from Session.
	void rackEnergy(float offset) { surface_->rackEnergy(offset); }

	// --- Instrument -----------------------------------------------------------------------
	const char* pushName() const override { return "Orage"; }
	push::PushColor pushColor() const override { return push::PushColor::Orchid; }
	push::ButtonColor slotColor() const override { return push::ButtonColor::Yellow; }
	core::ChainLink* chainLinks(int& n) override {  // (reanalyse 4, manques) "?" chains
		n = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return surface_->sceneChain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return core::chainAnyDue(surface_->sceneChain);
	}
	float* tempCell(int t) override { return t >= PANEL_PARAM && t < PANEL_PARAM + orage::P_COUNT ? &surface_->knob[t - PANEL_PARAM] : nullptr; }  // (corrjeu) TEMP
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override { return orage::isParam(t.ref) ? t.ref : -1; }
#endif
	int autoTarget(int encoder) const override {
		// MOD 2/3 CV IN: encoders 5-8 are the amounts, Rack params too.
		if (surface_->devPage == pushorage::DP_CVIN && encoder >= core::kModIns && encoder < push::kEncoders)
			return MODAMT_PARAM + encoder - core::kModIns;
		return surface_->encoderParam(encoder);
	}
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	bool fixedLengthOwn() const override { return true; }  // (lot 0812C, gestes) its takes read Fixed Length
	// RATE (core/Rate.hpp): none here. ORAGE plays on Core's grid: each repeat
	// pad is its own division already, and a riser must land on Core's downbeat.
	// (2026-11-05) wave 3: a tap on Double is the XY pad (Instrument plays the tap when it is let go).
	const char* rateAbsent() const override { return "it plays on Core's grid. A tap on Double = the XY pad"; }
	int latchState() const override { return surface_->on(orage::G_HOLD) ? 1 : 0; }
	// The LIVE page (core/Live.hpp): the eight encoders of NOTE, for Push
	// Core's console and the panel.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }  // page 2 of Core's deck (core/Live.hpp)
	const core::ModTable* modTableOf() const override { return &pushorage::modTable(); }
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }  // (2026-11-05) MOD by gesture
	void liveTurn(int slot, int delta, bool fine) override {
		readPanel();
		surface_->liveEncoder(slot, delta, fine);
		if (surface_->dirty)
			writePanel();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}
	void latchToggle() override {
		// (2026-11-05) Pedal 1 with pads held: they are KEPT as they play.
		if (!surface_->on(orage::G_HOLD))
			surface_->lockHeld();
		surface_->toggle(orage::G_HOLD);
		writePanel();
	}
	// The eight tabs of the unified charter (core/Tabs.hpp), drawn by ORAGE
	// (they follow the effect selected): Device = the next sub-page of the tab,
	// Add Effect = FX.
	// (r2) the flat pages: those of before + SEND C (dekel vue: no SIMPLE any more).
	int ownDevicePages() const override { return 1 + surface_->tabs().total(); }
	int ownDevicePageShown() const override { return surface_->flatOf(surface_->devPage); }
	void ownDevicePage(int page) override { surface_->devicePage(page); }
	const core::TabSet* deviceTabs() const override { return &surface_->tabs(); }
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_->legend(l, shiftLayer);
		return !l.empty();
	}
	// Scenes, for Session.
#ifdef PUSHRACK_APP
	bool appEmptyPlays() const override { return false; }
	void appSceneBlank(int scene) override { surface_->blankScene(scene); }
#endif
	int patternCount() const override { return orage::kScenes; }
	int currentPattern() const override { return surface_->sceneNow; }
	int queuedPattern() const override { return surface_->sceneNext; }
	uint32_t usedPatterns() const override { return surface_->usedScenes(); }
	void selectPattern(int pattern) override { surface_->askScene(pattern, false, running()); }
	void launchPattern(int pattern) override { surface_->askScene(pattern, true, running()); }
	// (2026-11-05) Select + scene (here or from Session): the scene as stored
	// (no AUTO STORE on ORAGE: a recall, now).
	bool reloadStoredScene(int scene) override {
		readPanel();
		bool done = surface_->reloadStoredScene(scene);
		if (surface_->dirty)
			writePanel();
		return done;
	}
	// (lot 0812) Duplicate + a rack scene on the Session page: a real copy.
	bool rackCopyHas() const override { return true; }
	void rackCopyScene(int scene) override {
		readPanel();
		surface_->copyScene(scene);
		if (surface_->dirty)
			writePanel();
	}
	// (lot 0812F finitions) Duplicate + scene + another scene: the content copied.
	bool rackCopyFromHas() const override { return true; }
	void rackCopySceneFrom(int from, int to) override {
		readPanel();
		surface_->copySceneFrom(from, to);
		if (surface_->dirty)
			writePanel();
	}
	void rackClearScene(int scene) override {
		readPanel();
		surface_->clearScene(scene);
		if (surface_->dirty)
			writePanel();
	}
	// Browse: the eight scenes, then the presets (FACTORY); User = the bank.
	int browseCount() const override { return orage::kScenes + pushorage::kPresetCount; }
	int browseCurrent() const override { return surface_->sceneNow; }
	const char* browseWhat() const override { return "SCENE"; }
	void browseItem(int index, char* idBuf, size_t idSize, char* name, size_t nameSize) const override {
		if (index < orage::kScenes) {
			std::snprintf(idBuf, idSize, "%s", session::sceneTag(index));
			std::snprintf(name, nameSize, "%s", surface_->scene[index].used ? "SCENE" : "empty");
		}
		else {
			std::snprintf(idBuf, idSize, "P%d", index - orage::kScenes + 1);
			std::snprintf(name, nameSize, "%s", pushorage::kPresets[index - orage::kScenes].name);
		}
	}
	void browsePageName(int page, char* out, size_t size) const override {
		std::snprintf(out, size, "%s", page < orage::kScenes / 8 ? "scenes" : "presets");  // (patterns32) four pages of scenes
	}
	// (lot 0812C genre) The presets by what they are used in (core/GenreTables.hpp);
	// the scenes have none. GEN's style (the transitions') follows.
	uint32_t browseGenres(int index) const override {
		const int k = index - orage::kScenes;
		return k >= 0 && k < static_cast<int>(pushorage::kPresetCount) ? core::genreOfNamed(pushorage::kPresets[k].name) : 0u;
	}
	int browseGenreOfGen() const override { return core::genreFirst(core::genreOfNamed(orage::styles::kStyleNames[surface_->transStyle])); }
	void browseGenrePick(int g) override {
		const int st = core::genreStyleForMaskNamed(g, orage::styles::TS_COUNT, surface_->transStyle, [](int k) { return core::genreOfNamed(orage::styles::kStyleNames[k]); }, [](int k) { return orage::styles::kStyleNames[k]; });
		if (st < 0 || st == surface_->transStyle)
			return;
		surface_->transStyle = st;
		surface_->guide.say("GEN style: %s", orage::styles::kStyleNames[st]);
	}
	void browseLoad(int index) override {
		readPanel();
		if (index < orage::kScenes)
			surface_->askScene(index, true, running());
		else  // (2026-11-05) settings only; Shift + it = latched as before
			surface_->loadPreset(index - orage::kScenes, surface_->clk, shiftHeld());
		writePanel();
	}

	// The bank of its own (User, core/UserBank.hpp): a SET, the eight scenes,
	// the sixteen slots and the controls, in <Rack user folder>/PushRack/user/Orage/.
	const char* userFolder() const override { return "Orage"; }
	void userCapture() override {
		readPanel();
		surface_->userCapture();
	}
	json_t* userEncode() override {
		const pushorage::Surface::State& u = surface_->userSnap;
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Orage"));
		json_object_set_new(rootJ, "version", json_integer(2));
		json_t* knobs = json_array();
		for (float v : u.knob)
			json_array_append_new(knobs, json_real(v));
		json_object_set_new(rootJ, "knobs", knobs);
		json_object_set_new(rootJ, "latched", json_string(hex64(u.latched).c_str()));
		dosesToJson(rootJ, u.dose);
		json_object_set_new(rootJ, "fam", json_integer(u.fam));
		json_object_set_new(rootJ, "solo", json_integer(u.solo));
		json_object_set_new(rootJ, "scenes", scenesToJson(u.scene));
		json_object_set_new(rootJ, "slots", slotsToJson(u.slot));
		json_object_set_new(rootJ, "transMap", transMapToJson(u.mapSlot, u.mapOnly));
		json_object_set_new(rootJ, "favs", favsToJson(u.favs));  // (2026-11-05)
		json_object_set_new(rootJ, "favVariants", favsToJson(u.favVar));  // (v4 balayage) SIREN UP, SHEPARD...
		json_object_set_new(rootJ, "xyFull", json_boolean(u.xyFull));  // (lot2012 orage2) XY Dose
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* knobs = json_object_get(rootJ, "knobs");
		if (!machine || std::string(json_string_value(machine) ? json_string_value(machine) : "") != "Orage" || !json_is_array(knobs))
			return false;
		pushorage::Surface::State& u = surface_->userIn;
		for (int i = 0; i < orage::P_COUNT; i++) {
			json_t* v = json_array_get(knobs, i);
			orage::ParamRange r = orage::paramRange(i);
			u.knob[i] = v ? math::clamp(static_cast<float>(json_number_value(v)), r.min, r.max) : r.def;
		}
		u.latched = parse64(json_object_get(rootJ, "latched"));
		dosesFromJson(rootJ, u.dose);
		json_t* fam = json_object_get(rootJ, "fam");
		u.fam = static_cast<uint8_t>(fam ? json_integer_value(fam) & 0x3F : 0x3F);
		u.solo = static_cast<uint8_t>(json_integer_value(json_object_get(rootJ, "solo")) & 0x3F);
		u.sceneNow = -1;
		u.selected = surface_->selected;
		scenesFromJson(json_object_get(rootJ, "scenes"), u.scene);
		slotsFromJson(json_object_get(rootJ, "slots"), u.slot);
		// The TRANS MAP (2026-11-03): a set of before has none, the map stays (userApply).
		json_t* tm = json_object_get(rootJ, "transMap");
		surface_->userInMap = tm != nullptr;
		transMapFromJson(tm, u.mapSlot, u.mapOnly);
		// (2026-11-05) The favourites: a set of before has none, they stay (userApply).
		surface_->userInFavs = favsFromJson(json_object_get(rootJ, "favs"), u.favs);
		favVarsFromJson(json_object_get(rootJ, "favVariants"), u.favs, u.favVar);  // (v4 balayage) none: plain
		// (lot2012 orage2) XY Dose: a set of before has none, it stays (userApply).
		json_t* xyJ = json_object_get(rootJ, "xyFull");
		surface_->userInXy = xyJ != nullptr;
		u.xyFull = json_is_true(xyJ);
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
	// (2026-11-12, final) seen_: each control as last read from the panel or
	// written to it. The panel is read once a block now: writePanel() writes
	// only what ORAGE moved since (knob != seen), so a knob turned with the
	// mouse in between (during a morph, a glide...) is not put back.
	float seen_[orage::P_ALL] = {};
	void readPanel() {
		for (int i = 0; i < orage::P_COUNT; i++)
			surface_->knob[i] = seen_[i] = params[PANEL_PARAM + i].getValue();
		for (int i = 0; i < core::kModIns; i++)
			surface_->mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		surface_->knob[orage::G_COLOR] = seen_[orage::G_COLOR] = params[COLOR_PARAM].getValue();
		surface_->knob[orage::G_ECHO] = seen_[orage::G_ECHO] = params[ECHO_PARAM].getValue();
		for (int id = orage::G_LEX_BASS; id < orage::P_ALL; id++)
			surface_->knob[id] = seen_[id] = params[id].getValue();
	}
	void writePanel() {
		for (int i = 0; i < orage::P_COUNT; i++)
			if (seen_[i] != surface_->knob[i]) {
				params[PANEL_PARAM + i].setValue(surface_->knob[i]);
				seen_[i] = surface_->knob[i];
			}
		for (int i = 0; i < core::kModIns; i++)
			if (params[MODAMT_PARAM + i].getValue() != surface_->mod.a.amount[i])
				params[MODAMT_PARAM + i].setValue(surface_->mod.a.amount[i]);
		for (int id = orage::G_COLOR; id < orage::P_ALL; id++)  // COLOR, ECHO, the 224, the feel
			if (seen_[id] != surface_->knob[id]) {
				params[id].setValue(surface_->knob[id]);
				seen_[id] = surface_->knob[id];
			}
		surface_->dirty = false;
	}
	// --- (lot 9, orage2) what is held, as settings ------------------------------------------
	float holdSeen_[pushorage::kHolds] = {};
	float playsSeen_ = 0.f;
	bool curves_ = false;  // the arrangement plays
	void holdSay(int param, float v) {
#ifdef PUSHRACK_APP
		appPost(core::MK_PARAM, param);  // the hand's: what it was is read there, before it moves
#endif
		params[param].setValue(v);
	}
	/// Once a block (and at a tick: a repeat catches its grid): what a curve or a MIDI map
	/// wrote there holds the effects and launches the slot; what the hand holds is written.
	void holds(int64_t frame) {
		pushorage::Surface& s = *surface_;
#ifdef PUSHRACK_APP
		const bool curves = running() && core::SongLink::get().arrangePlays(frame);
#else
		const bool curves = false;
		(void) frame;
#endif
		if (curves_ && !curves) {  // it stopped: nothing stays held
			for (int h = 0; h < pushorage::kHolds; h++)
				if (s.holdAsk[h] > 0.f)
					params[HOLD_PARAM + h].setValue(0.f);
			if (playsCurve_)
				params[PLAYS_PARAM].setValue(0.f);
		}
		curves_ = curves;
		for (int h = 0; h < pushorage::kHolds; h++) {
			const float v = params[HOLD_PARAM + h].getValue();
			if (v != holdSeen_[h]) {
				holdSeen_[h] = v;
				s.holdTo(h, 0.01f * v);
			}
		}
		const float plays = params[PLAYS_PARAM].getValue();
		if (plays != playsSeen_) {
			playsSeen_ = plays;
			playsCurve_ = true;
			s.playTo(static_cast<int>(std::lround(plays)));
		}
		s.handHolds([this, &s](int h, float v) {
			holdSay(HOLD_PARAM + h, holdSeen_[h] = 100.f * v);
			s.holdTo(h, 0.f);
		});
		const int slot = s.handSlot();
		if (slot != playsHand_) {
			playsHand_ = slot;
			if (!s.playCurve) {
				holdSay(PLAYS_PARAM, playsSeen_ = static_cast<float>(slot));
				playsCurve_ = false;
			}
		}
	}
	int playsHand_ = 0;        // the slot the hand launched, as last said
	bool playsCurve_ = false;  // written last by somebody else
	/// Everything there let go (a patch opened, Initialize): those of a session saved while they were held.
	void holdsClear() {
		for (int h = 0; h < pushorage::kHolds; h++)
			params[HOLD_PARAM + h].setValue(0.f);
		params[PLAYS_PARAM].setValue(0.f);
	}
	/// The strip's TENSION and the faders of Track are no encoder: the arrangement is told here.
	void sayTurned() {
#ifdef PUSHRACK_APP
		for (int id : {static_cast<int>(orage::G_ENERGY), static_cast<int>(orage::G_TRANS_AMT)})
			if (surface_->knob[id] != seen_[id])
				appPost(core::MK_PARAM, id);
		for (int f = 0; f < orage::kFamilies; f++)
			if (surface_->knob[orage::G_LEVEL + f] != seen_[orage::G_LEVEL + f])
				appPost(core::MK_PARAM, orage::G_LEVEL + f);
#endif
	}
	/// A setting turned in a menu of the panel, the four of an effect put back: the
	/// arrangement is told (a preset, a set, an Undo move more than four: not those).
	void sayEdited() {
#ifdef PUSHRACK_APP
		int moved[4], n = 0;
		for (int id = 0; id < orage::P_ALL; id++)
			if (orage::isParam(id) && surface_->knob[id] != seen_[id]) {
				if (n == 4)
					return;
				moved[n++] = id;
			}
		for (int i = 0; i < n; i++)
			appPost(core::MK_PARAM, moved[i]);
#endif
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
		else if (surface_->dirty && (e.type == push::PushEvent::Type::Strip || e.type == push::PushEvent::Type::PadDown))
			sayTurned();
		if (surface_->dirty)
			writePanel();
		if (surface_->libertyTurns != 0) {  // (ergo) LIBERTE on + TRANSIT 2/7 CLIP
			libertyTurn(surface_->libertyTurns);
			surface_->libertyTurns = 0;
			libertyFlash();
		}
	}
	void onTick(int64_t tick) override { surface_->onTick(tick); }
	// Rack transitions and rack ENERGY of the Session page (core/Transition.hpp).
	void onTransition(int kind, float progress) override { transition(kind, progress); }
	void onRackEnergy(float offset) override { rackEnergy(offset); }
	// (2026-11-12, final) The rack FILL (Session, Accent held): as Shift + Accent,
	// the master thrown into DELAY while it is held (its echoes ring on after).
	void onRackFill(bool on) override { surface_->fill(on, true); }
	// (r2) The rack crossfader (core/RackXfade.hpp): ORAGE's own crossfader to its scene in B.
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override { surface_->rackXfade(pattern, x); }
	void onRackXfadeEnd(int how) override { surface_->rackXfadeEnd(how); }
	// (r2) The rack's GEN / MUTATE / ANCHOR (Session, a scene held + New): ORAGE
	// was "without". MUTATE = the effects latched, GEN = a favourite's shot.
	bool rackGenHas() const override { return true; }
	// (lot 0812F gensons) With a style of the rack (as ORAGE names its transitions,
	// MENTAL included): a transition of that style into the slot edited, as
	// Shift + New held + its pad; none (OFF, or nothing close): a favourite's shot, as before.
	void rackGen(uint32_t seed, int style, float, const char*) override {
		if (style >= 0 && style < orage::styles::TS_COUNT)
			surface_->rackGenStyle(seed, style);
		else
			surface_->rackGen(seed);
	}
	int rackStyleCount() const override { return orage::styles::TS_COUNT; }
	const char* rackStyleName(int i) const override { return orage::styles::kStyleNames[i]; }
	bool libertyHas() const override { return true; }  // (lot 1212 styles) LIBERTE on its transitions
	void libertySet(float amount) override { if (surface_) surface_->genLiberty = amount; }
	void newSpent() override { if (surface_) surface_->shotArmed = false; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	bool libertyFree() const override { return surface_ && surface_->transStyle == orage::styles::TS_FREE; }  // (lot2012 retourA)
	void rackMutate(uint32_t seed, int, float, const char*) override { surface_->rackMutate(seed); }
	void rackAnchor(const char*) override {
		const uint32_t s = undoStamp();
		surface_->rackAnchor();
		rackIdleIfNoKeep(s);  // (lot2012 retourA) no variation to leave: idle (the rack's Undo leaves it)
	}
	void onTransportReset() override { surface_->onTransportReset(); }
	void onPanic() override { surface_->panic(); }  // (lot 0812F finitions)

	/// What the panel asked for (the UI thread), on the audio thread.
	void takePanelAsks() {
		pushorage::Surface& s = *surface_;
		int sc = askScene.exchange(-1, std::memory_order_acq_rel);
		if (sc >= 100 && sc < 100 + orage::kScenes) {
			readPanel();
			s.holdScene(sc - 100);  // (2026-12-01) not over another filled scene
		}
		else if (sc >= 0 && sc < orage::kScenes) {
			readPanel();
			s.askScene(sc, false, running());
		}
		uint32_t fam = askFamily.exchange(0, std::memory_order_acq_rel);
		if (fam) {
			s.keep("family on / off");
			for (int f = 0; f < orage::kFamilies; f++)
				if ((fam >> f) & 1u)
					s.famOn[f] = !s.famOn[f];
		}
		if (askUnlatch.exchange(false, std::memory_order_acq_rel)) {
			s.unlatchButton();  // (2026-11-17, fix) as the Push's: the tails it lets go fade out
			s.guide.say("UNLATCH: all off");
		}
		if (askInit.exchange(false, std::memory_order_acq_rel))
			s.init();
		int p = askPreset.exchange(-1, std::memory_order_acq_rel);
		if (p >= 0) {
			readPanel();
			s.loadPreset(p, s.clk);
		}
		int g = askGateFx.exchange(-1, std::memory_order_acq_rel);
		if (g >= 0 && g < orage::kEffects) {
			for (int e = 0; e < orage::kEffects; e++)
				s.cvUp(e);
			for (bool& w : s.gateWas)
				w = false;
			s.gateFx = g;
		}
		if (askUserSave.exchange(false, std::memory_order_acq_rel) && !userBank_.saving()) {
			userCapture();
			userBank_.askSave();
		}
	}

	void processAudio(const ProcessArgs& args) override {
		pushorage::Surface& s = *surface_;
		if (s.sr != args.sampleRate)
			s.setSampleRate(args.sampleRate);  // (onSampleRateChange does it first)
		s.fixedBars = play_.fixedBars;
		// (2026-11-12, final) The ~400 params of the panel once a block of 16
		// samples (as BRUME), not at every sample: a knob turned with the mouse
		// is heard at most 16 samples (0.3 ms) later; what ORAGE sets itself is
		// written back at once (dirty), as before.
		const bool block = --panelCountdown_ <= 0;
		if (block) {
			panelCountdown_ = kPanelBlock;
			if (!s.dirty)
				readPanel();
		}
		if (block || s.extTick)
			holds(args.frame);
		takePanelAsks();
		// A target / source chosen by right click (the UI thread), with its Undo.
		s.takeModAsk();
		// The editor of the panel (core/Editor.hpp): values, amounts, buttons,
		// scenes, each with its Undo; SAVE = User.
		const bool dirtyWas = s.dirty;
		s.takeEditorAsks(context());
		if (s.dirty && !dirtyWas)
			sayEdited();
		// The machines at hand (core/LiveLanes.hpp): the link, once the module has
		// its id; the turns Core sent through ORAGE's deck (a slot recording).
		if (!lanesClaimed_ && id >= 0)
			lanesClaimed_ = core::laneLinks().claim(&lanes_, id);
		core::KnobTurn kt;
		while (lanes_.heard.pop(kt))
			s.knobHeard(kt);
		if (s.userSaveAsked) {
			s.userSaveAsked = false;
			if (userBank_.saving())
				flash("USER: still writing the last one");
			else {
				userCapture();
				userBank_.askSave();
				flash("USER: saving...");
			}
		}

		bool cable = inputs[IN_L_INPUT].isConnected() || inputs[IN_R_INPUT].isConnected();
		// A send bus of Core (the menu), no cable: that bus, not the master.
		int busWanted = coreBus.load(std::memory_order_relaxed) - 1;
		core::SendBus* sb = nullptr;
		for (int b = 0; b < core::kSendBuses; b++) {
			core::SendBus& bus = core::sendBus(b);
			if (!cable && b == busWanted && bus.claim(id))
				sb = &bus;
			else if (bus.owner() == id)
				bus.release(id);
		}
		// (r2) SEND C: no cable, no bus: what the machines of the slots send.
		bool sendC = !cable && !sb && busWanted < 0 && sendCOn.load(std::memory_order_relaxed);
		core::MasterInsert& ins = core::masterInsert();
		bool asInsert = !cable && busWanted < 0 && !sendC && insertWanted.load(std::memory_order_relaxed) && ins.claim(id);
		if (!asInsert && ins.owner() == id)
			ins.release(id);
		insertOn.store(asInsert, std::memory_order_relaxed);
		s.insert = asInsert;
		bool ecorceAfter = asInsert && ins.ownerPost() >= 0;  // (2026-11-05) ECORCE limits after ORAGE

		// (lot 9, orage2) Who goes past ORAGE: said to Core, which gives that part of its
		// master apart; the effects play on the rest, and it comes back untouched in the
		// same frame (Chain gives what it takes at the same sample: in phase).
		const uint32_t beside = asInsert ? s.beside : 0u;
		if (asInsert && ins.beside() != beside)
			ins.setBeside(beside);

		float l = 0.f, r = 0.f, pastL = 0.f, pastR = 0.f;
		bool have = true, past = false;
		if (asInsert) {
			have = ins.take(args.frame, l, r);
			past = have && ins.takeSide(args.frame, pastL, pastR);
			if (past)
				l -= pastL, r -= pastR;
		}
		else if (sb)
			have = sb->take(args.frame, l, r);
		else if (sendC)
			sendCTake(args, l, r);
		else {
			l = inputs[IN_L_INPUT].getVoltageSum();
			r = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : l;
		}
		// (2026-11-12, final) Where the master comes from, for the display: a
		// cable, the insert, a send bus, or nothing and why (the menu's insert
		// off, another ORAGE has it, the bus is another's, no Push Core feeds it
		// for a tenth of a second).
		missed_ = asInsert && !have ? std::min(missed_ + 1, 1 << 24) : 0;
		using F = pushorage::Surface::Feed;
		s.feed = cable ? F::FEED_CABLE
		         : sb ? F::FEED_BUS
		         : busWanted >= 0 ? F::FEED_BUS_TAKEN
		         : asInsert ? (missed_ > static_cast<int>(0.1f * args.sampleRate) ? F::FEED_NO_CORE : F::FEED_INSERT)
		         : !insertWanted.load(std::memory_order_relaxed) ? F::FEED_OFF
		                                                       : F::FEED_TAKEN;
		pushorage::Surface::In in;
		// (SONS2 voix) VOX IN: a microphone for the VOCODER inserts, on the voice bus.
		if (inputs[VOX_INPUT].isConnected()) {
			float vox = inputs[VOX_INPUT].getVoltageSum();
			core::VoiceBus::get().write(core::VB_VOX, id, args.frame, vox, vox);
		}
		in.sc = inputs[SC_INPUT].getVoltageSum();
		in.scConnected = inputs[SC_INPUT].isConnected();
		// SC empty: the side-chain bus (a kick published by FORET, core/Sidechain.hpp).
		core::SidechainBus& bus = core::SidechainBus::get();
		in.busLive = bus.any(args.frame);
		in.scBus = in.busLive ? bus.read(args.frame) : 0.f;
		in.bpm = transport().bpm.load(std::memory_order_relaxed);
		in.energyCvOn = inputs[ENERGY_INPUT].isConnected();
		in.energyCv = inputs[ENERGY_INPUT].getVoltage();
		in.gateChannels = inputs[GATE_INPUT].isConnected() ? std::max(1, inputs[GATE_INPUT].getChannels()) : 0;
		for (int c = 0; c < in.gateChannels; c++)
			in.gate[c] = inputs[GATE_INPUT].getVoltage(c);
		in.slotChannels = inputs[SLOT_INPUT].isConnected() ? std::max(1, inputs[SLOT_INPUT].getChannels()) : 0;
		for (int c = 0; c < in.slotChannels; c++)
			in.slotTrig[c] = inputs[SLOT_INPUT].getVoltage(c);
		for (int i = 0; i < core::kModIns; i++) {
			in.modWired[i] = inputs[MOD_INPUT + i].isConnected();
			in.mod[i] = inputs[MOD_INPUT + i].getVoltage();
		}
		for (int o = 0; o < core::kCvOuts; o++)
			in.cvOutWired[o] = outputs[CVOUT_OUTPUT + o].isConnected();
		in.ecorceAfter = ecorceAfter;
		s.process(l, r, in, context());
		if (past)
			l += pastL, r += pastR;
		if (asInsert || sb) {
			if (have) {
				if (asInsert)
					ins.give(args.frame, l, r);
				else
					sb->give(args.frame, l, r);
			}
			outputs[OUT_L_OUTPUT].setVoltage(0.f);
			outputs[OUT_R_OUTPUT].setVoltage(0.f);
		}
		else {
			outputs[OUT_L_OUTPUT].setVoltage(l);
			outputs[OUT_R_OUTPUT].setVoltage(r);
		}
		if (sendC)  // (r2) its out to Core, a channel of its own (none on its OUT cables)
			shareAudio(args, l, r, outputs[OUT_L_OUTPUT].isConnected() || outputs[OUT_R_OUTPUT].isConnected());
		outputs[IMPACT_OUTPUT].setVoltage(s.impactOut() ? 10.f : 0.f);
		outputs[PROGRESS_OUTPUT].setVoltage(10.f * s.outProgress);
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(s.mod.outVolts[o]);
		if (++editorPublish_ >= 256) {
			editorPublish_ = 0;
			// (lot 9) The channels whose machine publishes a kick (every sample, struck or
			// not): ALL BUT THE KICK.
			for (int ch = 0; asInsert && ch < core::MasterInsert::kChannels; ch++) {
				const int64_t who = ins.channelModule(ch);
				const uint32_t bit = 1u << ch;
				s.kickParts = who > 0 && bus.publishes(who, args.frame) ? s.kickParts | bit : s.kickParts & ~bit;
			}
			s.publishEditor();
		}
		if (s.dirty)
			writePanel();
	}

	/// (r2) SEND C: the sum of the slots' machines times their send (looked up
	/// twice a second; ORAGE itself never).
	void sendCTake(const ProcessArgs& args, float& l, float& r) {
		pushorage::Surface& s = *surface_;
		core::Registry& reg = core::Registry::get();
		if (--sendCScan_ <= 0) {
			sendCScan_ = static_cast<int>(args.sampleRate / 2.f);
			for (int k = 0; k < 8; k++) {
				sendCRef_[k] = 0;
				s.sendCName[k][0] = 0;
			}
			reg.forEach([&](Instrument* inst) {
				int sl = inst->slot.load(std::memory_order_relaxed);
				if (inst != this && sl >= 0 && sl < 8) {
					sendCRef_[sl] = reg.refOf(inst);
					std::snprintf(s.sendCName[sl], sizeof(s.sendCName[sl]), "%s", inst->pushName());
				}
			});
		}
		l = r = 0.f;
		for (int k = 0; k < 8; k++) {
			float a = s.sendC[k];
			if (a <= 0.f)
				continue;
			Instrument* src = reg.resolve(sendCRef_[k]);
			float sl = 0.f, sr = 0.f;
			if (src && src != this && src->audioLink.read(args.frame - 1, sl, sr)) {
				l += a * sl;
				r += a * sr;
			}
		}
	}
	void render(core::Canvas& c) override {
		knobNames();
		surface_->render(c, context());
		surface_->publishState();
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}
	void onReset() override {
		surface_->reset();
		surface_->chain.lowKeepOff = 0;  // (lot 0812F finitions) LOW KEEP on everywhere
		for (pushorage::Scene& sc : surface_->scene)
			sc = pushorage::Scene();
		for (pushorage::Slot& sl : surface_->slot) {
			sl.empty();
			sl.knobs.keep = false;
		}
		for (int k = 0; k < 5; k++) {  // the TRANS MAP: ORAGE's own sounds only
			surface_->mapSlot[k] = -1;
			surface_->mapOnly[k] = true;
		}
		for (bool& f : surface_->famOn)
			f = true;
		surface_->solo = 0;
		surface_->sceneNow = -1;
		surface_->mod.a.clear();  // the jacks: nothing assigned (the amounts: Rack resets them)
		surface_->mod.learning = -1;
		surface_->liveSet.a.clear();  // the LIVE page: every encoder its own
		surface_->liveSet.learning = -1;
		surface_->factoryFavs();  // (2026-11-05) the favourites of the factory
		std::memcpy(surface_->xyAxis, orage::kXyDefault, sizeof(surface_->xyAxis));  // (2026-11-05) wave 3: the XY pad's axes
		surface_->xyOn = false;
		for (int i = 0; i < core::kModIns; i++)
			surface_->mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		for (float& a : surface_->sendC)  // (r2) Initialize = a new ORAGE: no Send C
			a = 0.f;
		surface_->autoStore = true;  // (v1 coherence) a new ORAGE: AUTO STORE on
		surface_->xyFull = true;     // (lot1512 liste) a new ORAGE: the XY pad at 100 % under the finger
		surface_->beside = 0;        // (lot 9) the whole master goes in
		sendCOn.store(false);
		surface_->nav = core::TabNav();
		surface_->devPage = pushorage::DP_NONE;
		surface_->undo.clear();
	}

	// --- the patch ---------------------------------------------------------------------
	// The keys of before are kept as they were; what the charter added has keys
	// of its own (a patch without them loads as before).
	static std::string hex64(uint64_t v) {
		char b[20];
		pushorage::hex64(v, b, sizeof(b));
		return b;
	}
	static uint64_t parse64(json_t* j) { return pushorage::parse64(j ? json_string_value(j) : nullptr); }
	/// "doses": [effect, percent, ...] of the latched effects KEEP froze; none, no key (a patch of before).
	static void dosesToJson(json_t* o, const uint8_t* dose) {
		json_t* arr = nullptr;
		for (int e = 0; e < orage::kEffects; e++) {
			if (!dose[e])
				continue;
			if (!arr)
				json_object_set_new(o, "doses", arr = json_array());
			json_array_append_new(arr, json_integer(e));
			json_array_append_new(arr, json_integer(dose[e] - 1));
		}
	}
	static void dosesFromJson(json_t* o, uint8_t* dose) {
		std::memset(dose, 0, orage::kEffects);
		json_t* arr = json_object_get(o, "doses");
		for (size_t i = 0; i + 1 < json_array_size(arr); i += 2) {
			const int e = static_cast<int>(json_integer_value(json_array_get(arr, i)));
			const int d = static_cast<int>(json_integer_value(json_array_get(arr, i + 1)));
			if (e >= 0 && e < orage::kEffects)
				dose[e] = static_cast<uint8_t>(1 + math::clamp(d, 0, 100));
		}
	}
	static json_t* scenesToJson(const pushorage::Scene* scenes) {
		json_t* arr = json_array();
		// (patterns32) The eight of before always, more only up to the last scene
		// that holds something (a light patch; the reader takes a missing one as empty).
		int saved = 8;
		for (int i = 8; i < orage::kScenes; i++)
			if (scenes[i].used)
				saved = i + 1;
		for (int i = 0; i < saved; i++) {
			const pushorage::Scene& sc = scenes[i];
			json_t* o = json_object();
			json_object_set_new(o, "used", json_boolean(sc.used));
			if (sc.used) {
				json_object_set_new(o, "latched", json_string(hex64(sc.latched).c_str()));
				dosesToJson(o, sc.dose);
				json_object_set_new(o, "energy", json_real(sc.energy));
				json_t* v = json_array();
				for (float x : sc.value)
					json_array_append_new(v, json_real(x));
				json_object_set_new(o, "values", v);
				if (sc.full) {
					json_t* lfo = json_array();
					for (float x : sc.lfo)
						json_array_append_new(lfo, json_real(x));
					json_object_set_new(o, "lfo", lfo);
					json_t* glob = json_array();
					for (float x : sc.glob)
						json_array_append_new(glob, json_real(x));
					json_object_set_new(o, "glob", glob);
					json_object_set_new(o, "fam", json_integer(sc.fam));
					json_object_set_new(o, "solo", json_integer(sc.solo));
				}
			}
			json_array_append_new(arr, o);
		}
		return arr;
	}
	/// (v10) A number of a scene read in its control's travel (a NaN: its default):
	/// a damaged scene was bounded only when recalled.
	static float sceneValue(json_t* x, int id) {
		const orage::ParamRange r = orage::paramRange(id);
		if (!x)
			return r.def;
		float v = static_cast<float>(json_number_value(x));
		if (!std::isfinite(v))
			return r.def;
		return v < r.min ? r.min : (v > r.max ? r.max : v);
	}
	static void scenesFromJson(json_t* scenes, pushorage::Scene* out) {
		for (int i = 0; i < orage::kScenes; i++) {
			pushorage::Scene& sc = out[i];
			sc = pushorage::Scene();
			json_t* o = scenes ? json_array_get(scenes, i) : nullptr;
			if (!o)
				continue;
			sc.used = json_boolean_value(json_object_get(o, "used"));
			if (!sc.used)
				continue;
			sc.latched = parse64(json_object_get(o, "latched"));
			dosesFromJson(o, sc.dose);
			sc.energy = static_cast<float>(json_number_value(json_object_get(o, "energy")));
			sc.energy = std::isfinite(sc.energy) ? (sc.energy < 0.f ? 0.f : (sc.energy > 1.f ? 1.f : sc.energy)) : 0.f;  // (v10)
			json_t* v = json_object_get(o, "values");
			for (int k = 0; k < orage::kEffects * orage::kFxParams; k++) {
				json_t* x = v ? json_array_get(v, k) : nullptr;
				sc.value[k] = sceneValue(x, k);  // (v10) bounded as it is read
			}
			json_t* lfo = json_object_get(o, "lfo");
			json_t* glob = json_object_get(o, "glob");
			sc.full = lfo && glob;
			if (!sc.full)
				continue;  // a scene of before: its recall leaves the LFOs and the settings alone
			for (int k = 0; k < pushorage::kLfoCount; k++) {
				json_t* x = json_array_get(lfo, k);
				sc.lfo[k] = sceneValue(x, orage::G_LFO + k);
			}
			for (int k = 0; k < pushorage::kSceneGlobalCount; k++) {
				json_t* x = json_array_get(glob, k);
				sc.glob[k] = sceneValue(x, pushorage::kSceneGlobals[k]);
			}
			json_t* fam = json_object_get(o, "fam");
			sc.fam = static_cast<uint8_t>(fam ? json_integer_value(fam) & 0x3F : 0x3F);
			sc.solo = static_cast<uint8_t>(json_integer_value(json_object_get(o, "solo")) & 0x3F);
		}
	}
	static json_t* slotsToJson(const pushorage::Slot* slots) {
		json_t* arr = json_array();
		for (int i = 0; i < orage::kSlots; i++) {
			const pushorage::Slot& sl = slots[i];
			json_t* o = json_object();
			json_object_set_new(o, "bars", json_integer(sl.bars));
			json_object_set_new(o, "depth", json_real(sl.depth));
			json_object_set_new(o, "land", json_boolean(sl.land));
			std::string ev;
			pushorage::encodeEvents(sl, ev);
			json_object_set_new(o, "events", json_string(ev.c_str()));
			// The machines' knobs (2026-11-03): only when the slot has some, or KEEP.
			if (sl.knobs.any() || sl.knobs.keep) {
				json_t* k = json_object();
				json_object_set_new(k, "keep", json_boolean(sl.knobs.keep));
				json_t* lanes = json_array();
				for (const pushorage::KnobLane& l : sl.knobs.lane) {
					if (!l.on()) {
						json_array_append_new(lanes, json_null());
						continue;
					}
					json_t* a = json_array();
					json_array_append_new(a, json_integer(l.id));
					json_array_append_new(a, json_integer(l.slot));
					json_array_append_new(a, json_boolean(l.fine != 0));
					json_array_append_new(lanes, a);
				}
				json_object_set_new(k, "lanes", lanes);
				pushorage::encodeKnobEvents(sl.knobs, ev);
				json_object_set_new(k, "events", json_string(ev.c_str()));
				json_object_set_new(o, "knobs", k);
			}
			json_array_append_new(arr, o);
		}
		return arr;
	}
	static void slotsFromJson(json_t* slots, pushorage::Slot* out) {
		for (int i = 0; i < orage::kSlots; i++) {
			pushorage::Slot& sl = out[i];
			json_t* o = slots ? json_array_get(slots, i) : nullptr;
			sl.knobs.clear();
			sl.knobs.keep = false;
			if (!o) {
				sl.bars = sl.count = 0;
				sl.depth = 1.f;
				sl.land = true;
				continue;
			}
			sl.bars = math::clamp(static_cast<int>(json_integer_value(json_object_get(o, "bars"))), 0, 16);
			sl.depth = math::clamp(static_cast<float>(json_number_value(json_object_get(o, "depth"))), 0.f, 1.5f);
			json_t* land = json_object_get(o, "land");
			sl.land = land ? json_boolean_value(land) : true;
			pushorage::decodeEvents(json_string_value(json_object_get(o, "events")), sl);
			// The machines' knobs: none in a slot of before.
			if (json_t* k = json_object_get(o, "knobs")) {
				sl.knobs.keep = json_is_true(json_object_get(k, "keep"));
				json_t* lanes = json_object_get(k, "lanes");
				for (int l = 0; l < pushorage::kKnobLanes; l++) {
					json_t* a = json_is_array(lanes) ? json_array_get(lanes, l) : nullptr;
					if (!json_is_array(a) || !json_is_integer(json_array_get(a, 0)) || !json_is_integer(json_array_get(a, 1)))
						continue;
					pushorage::KnobLane& kl = sl.knobs.lane[l];
					kl.id = static_cast<int64_t>(json_integer_value(json_array_get(a, 0)));
					kl.slot = static_cast<int8_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(a, 1))), -1, 15));  // 8-15: page 2 (2026-11-03)
					kl.fine = json_is_true(json_array_get(a, 2)) ? 1 : 0;
				}
				pushorage::decodeKnobEvents(json_string_value(json_object_get(k, "events")), sl.knobs, 16 * pushorage::kMaxBarTicks);
			}
		}
	}
	/// (2026-11-05) The favourites: sixteen effects, row 1 then row 2.
	static json_t* favsToJson(const int8_t (*favs)[8]) {
		json_t* arr = json_array();
		for (int r = 0; r < 2; r++)
			for (int c = 0; c < 8; c++)
				json_array_append_new(arr, json_integer(favs[r][c]));
		return arr;
	}
	/// None (a patch or a set of before): false, `favs` untouched.
	static bool favsFromJson(json_t* a, int8_t (*favs)[8]) {
		if (!json_is_array(a) || json_array_size(a) != 16)
			return false;
		for (int i = 0; i < 16; i++) {
			int e = static_cast<int>(json_integer_value(json_array_get(a, i)));
			favs[i / 8][i % 8] = static_cast<int8_t>(e >= 0 && e < orage::kEffects ? e : pushorage::kFavsV1[i / 8][i % 8]);
		}
		return true;
	}
	/// (v4 balayage) The favourites' variants (pushorage::FavVar, -1 = none),
	/// row 1 then row 2. None (a patch or a set of before v4), or one that does
	/// not belong to its favourite's effect: plain.
	static void favVarsFromJson(json_t* a, const int8_t (*favs)[8], int8_t (*vars)[8]) {
		bool ok = json_is_array(a) && json_array_size(a) == 16;
		for (int i = 0; i < 16; i++) {
			int v = ok ? static_cast<int>(json_integer_value(json_array_get(a, i))) : -1;
			vars[i / 8][i % 8] = static_cast<int8_t>(pushorage::favVarFits(v, favs[i / 8][i % 8]) ? v : -1);
		}
	}
	/// The TRANS MAP (2026-11-03): BUILD, CUT, BREAKDOWN, FADE, each {slot, only}.
	static json_t* transMapToJson(const int8_t* slot, const bool* only) {
		json_t* arr = json_array();
		for (int k = 1; k < 5; k++) {
			json_t* o = json_object();
			json_object_set_new(o, "slot", json_integer(slot[k]));
			json_object_set_new(o, "only", json_boolean(only[k]));
			json_array_append_new(arr, o);
		}
		return arr;
	}
	/// None (a patch or a set of before): ORAGE's own sounds only.
	static void transMapFromJson(json_t* a, int8_t* slot, bool* only) {
		for (int k = 0; k < 5; k++) {
			slot[k] = -1;
			only[k] = true;
		}
		for (int k = 1; k < 5; k++) {
			json_t* o = json_is_array(a) ? json_array_get(a, k - 1) : nullptr;
			if (!o)
				continue;
			int s = static_cast<int>(json_integer_value(json_object_get(o, "slot")));
			slot[k] = static_cast<int8_t>(s >= 0 && s < orage::kSlots ? s : -1);
			json_t* on = json_object_get(o, "only");
			only[k] = on ? json_is_true(on) : true;
		}
	}
	/// The machines of the knob lanes of the slot edited, for the display
	/// (three letters; "" = not in the rack): ORAGE's surface knows only ids.
	void knobNames() {
		pushorage::Surface& s = *surface_;
		const pushorage::KnobLanes& k = s.slot[s.selected].knobs;
		for (int l = 0; l < pushorage::kKnobLanes; l++) {
			s.knobWho[l][0] = 0;
			if (!k.lane[l].on())
				continue;
			int64_t want = k.lane[l].id;
			core::Registry::get().forEach([&](Instrument* inst) {
				if (inst->id == want)
					std::snprintf(s.knobWho[l], sizeof(s.knobWho[l]), "%.3s", inst->pushName());
			});
		}
	}
	/// (2026-11-05) RACK NRG starts on DEPTH for a new ORAGE; a patch saved
	/// before RACK NRG existed has none: it loads with ALL, as it sounded.
	void paramsFromJson(json_t* rootJ) override {
		Instrument::paramsFromJson(rootJ);
		bool has = false;
		size_t i;
		json_t* p;
		json_array_foreach(rootJ, i, p) {
			json_t* idJ = json_object_get(p, "id");
			if (idJ && json_integer_value(idJ) == orage::G_RACK_NRG)
				has = true;
		}
		if (!has)
			params[orage::G_RACK_NRG].setValue(0.f);
		holdsClear();
	}
	json_t* dataToJson() override {
		pushorage::Surface& s = *surface_;
		json_t* root = json_object();
		json_object_set_new(root, "insert", json_boolean(insertWanted.load()));
		json_object_set_new(root, "coreBus", json_integer(coreBus.load()));
		// (r2) SEND C (absent: off, every send 0). (dekel vue) "layout" no longer written: every ORAGE is EXPERT.
		json_t* sc = json_object();
		json_object_set_new(sc, "on", json_boolean(sendCOn.load()));
		json_t* amt = json_array();
		for (float a : s.sendC)
			json_array_append_new(amt, json_real(a));
		json_object_set_new(sc, "amt", amt);
		json_object_set_new(root, "sendC", sc);
		json_object_set_new(root, "autoStore", json_boolean(s.autoStore));  // (v1 coherence)
		json_object_set_new(root, "latched", json_string(hex64(s.latchedMask()).c_str()));
		uint8_t doses[orage::kEffects];
		s.dosesTo(doses);
		dosesToJson(root, doses);
		json_object_set_new(root, "holdEnergy", json_real(s.holdEnergy));
		json_object_set_new(root, "rollRate", json_integer(s.rollRate));
		json_object_set_new(root, "sceneNow", json_integer(s.sceneNow));
		json_object_set_new(root, "selected", json_integer(s.selected));
		json_t* fam = json_array();
		for (bool f : s.famOn)
			json_array_append_new(fam, json_boolean(f));
		json_object_set_new(root, "families", fam);
		json_object_set_new(root, "solo", json_integer(s.solo));
		json_object_set_new(root, "gateFx", json_integer(s.gateFx));
		json_object_set_new(root, "lane", json_integer(s.lane));
		json_object_set_new(root, "scenes", scenesToJson(s.scene));
		json_object_set_new(root, "slots", slotsToJson(s.slot));
		json_object_set_new(root, "transMap", transMapToJson(s.mapSlot, s.mapOnly));
		json_object_set_new(root, "favs", favsToJson(s.favs));  // (2026-11-05) the player's favourites
		json_object_set_new(root, "favVariants", favsToJson(s.favVar));  // (v4 balayage) SIREN UP, SHEPARD...
		if (s.chain.lowKeepOff)  // (lot 0812F finitions) LOW KEEP taken off (absent = on everywhere)
			json_object_set_new(root, "lowKeepOff", json_integer(s.chain.lowKeepOff));
		// (2026-11-05) wave 3: the axes of the XY pad, when the player changed some.
		if (!orage::xyFactory(s.xyAxis)) {
			char xyText[2 * orage::kEffects + 1];
			orage::xyAxesText(s.xyAxis, xyText, sizeof(xyText));
			json_object_set_new(root, "xyAxes", json_string(xyText));
		}
		if (s.xyFull)  // (lot1512 liste) XY Dose FULL (absent: the press, as before)
			json_object_set_new(root, "xyFull", json_true());
		if (s.beside)  // (lot 9) who goes past ORAGE (absent: nobody, as before)
			json_object_set_new(root, "beside", json_integer(s.beside));
		// (2026-11-04) The chain of the scenes (core/SceneChain.hpp), when one chains.
		char chainText[core::kChainTextMax];
		s.sceneChainSave(chainText, sizeof(chainText));
		if (chainText[0])
			json_object_set_new(root, "sceneChain", json_string(chainText));
		// The assignable jacks, by the key of their target (core/ModIn.hpp):
		// the player's cabling, not in the scenes. Absent = nothing assigned.
		const core::ModTable& mt = pushorage::modTable();
		json_t* modIn = json_array();
		for (int i = 0; i < core::kModIns; i++) {
			json_t* m = json_object();
			const char* key = s.mod.targetKey(i, mt);
			json_object_set_new(m, "target", key[0] ? json_string(key) : json_null());
			json_object_set_new(m, "amount", json_real(s.mod.a.amount[i]));
			json_array_append_new(modIn, m);
		}
		json_object_set_new(root, "modIn", modIn);
		json_t* cvOut = json_array();
		for (int o = 0; o < core::kCvOuts; o++) {
			json_t* m = json_object();
			const char* key = s.mod.sourceKey(o, mt);
			json_object_set_new(m, "source", key[0] ? json_string(key) : json_null());
			json_array_append_new(cvOut, m);
		}
		json_object_set_new(root, "cvOut", cvOut);
		facade::modRoutesToJson(root, s.mod, mt);  // (2026-11-05) MOD by gesture
		// The LIVE page (core/Live.hpp), by key: the player's layout.
		json_object_set_new(root, "live", facade::liveToJson(s.liveSet, mt));
		// The editor of the panel: follow the Push, the tab shown (absent = the
		// panel's own tab, no follow).
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(s.editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(s.editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(s.editor.panelElement.load()));
		json_object_set_new(root, "editor", ed);
		return root;
	}
	void dataFromJson(json_t* root) override {
		pushorage::Surface& s = *surface_;
		readPanel();
		if (json_t* v = json_object_get(root, "insert"))
			insertWanted.store(json_boolean_value(v));
		json_t* bus = json_object_get(root, "coreBus");  // none in an older patch: no bus
		coreBus.store(bus ? math::clamp(static_cast<int>(json_integer_value(bus)), 0, core::kSendBuses) : 0);
		// (r2) SEND C, the layout: absent = off, every send 0, EXPERT (as before).
		json_t* sc = json_object_get(root, "sendC");
		sendCOn.store(sc && json_is_true(json_object_get(sc, "on")));
		json_t* amt = sc ? json_object_get(sc, "amt") : nullptr;
		for (int k = 0; k < 8; k++)
			s.sendC[k] = amt ? math::clamp(static_cast<float>(json_number_value(json_array_get(amt, k))), 0.f, 1.f) : 0.f;
		// (v1 coherence) AUTO STORE: absent (a patch of before) = off, its scenes as saved.
		s.autoStore = json_is_true(json_object_get(root, "autoStore"));
		// (dekel vue) "layout" (SIMPLE / EXPERT) left unread: a patch saved SIMPLE opens EXPERT.
		if (json_t* v = json_object_get(root, "holdEnergy"))
			s.holdEnergy = math::clamp(static_cast<float>(json_number_value(v)), 0.f, 1.f);
		if (json_t* v = json_object_get(root, "rollRate"))
			s.rollRate = math::clamp(static_cast<int>(json_integer_value(v)), 0, 7);
		if (json_t* v = json_object_get(root, "sceneNow"))
			s.sceneNow = math::clamp(static_cast<int>(json_integer_value(v)), -1, orage::kScenes - 1);
		if (json_t* v = json_object_get(root, "selected"))
			s.selected = math::clamp(static_cast<int>(json_integer_value(v)), 0, orage::kSlots - 1);
		if (json_t* fam = json_object_get(root, "families"))
			for (int f = 0; f < orage::kFamilies && f < static_cast<int>(json_array_size(fam)); f++)
				s.famOn[f] = json_boolean_value(json_array_get(fam, f));
		s.solo = static_cast<uint8_t>(json_integer_value(json_object_get(root, "solo")) & 0x3F);
		if (json_t* v = json_object_get(root, "gateFx"))
			s.gateFx = math::clamp(static_cast<int>(json_integer_value(v)), 0, orage::kEffects - 1);
		if (json_t* v = json_object_get(root, "lane"))
			s.lane = math::clamp(static_cast<int>(json_integer_value(v)), 0, pushorage::kEnergyLane);
		if (json_t* scenes = json_object_get(root, "scenes"))
			scenesFromJson(scenes, s.scene);
		if (json_t* slots = json_object_get(root, "slots"))
			slotsFromJson(slots, s.slot);
		transMapFromJson(json_object_get(root, "transMap"), s.mapSlot, s.mapOnly);
		// (2026-11-05) The favourites: a patch of before has the factory ones
		// (v4 balayage: those of before v4, no SIREN nor SHEPARD); a patch of
		// before v4 has no variants: its favourites play as they did.
		if (favsFromJson(json_object_get(root, "favs"), s.favs))
			favVarsFromJson(json_object_get(root, "favVariants"), s.favs, s.favVar);
		else
			s.factoryFavsV1();
		// (lot 0812F finitions) LOW KEEP: absent (a patch of before) = on everywhere.
		s.chain.lowKeepOff = static_cast<uint8_t>(json_integer_value(json_object_get(root, "lowKeepOff")) & 63);
		// (2026-11-05) wave 3: the axes of the XY pad (a patch of before: the factory's).
		json_t* xyJ = json_object_get(root, "xyAxes");
		orage::xyAxesParse(json_is_string(xyJ) ? json_string_value(xyJ) : nullptr, s.xyAxis);
		s.xyFull = json_is_true(json_object_get(root, "xyFull"));  // (lot1512 liste)
		s.beside = static_cast<uint32_t>(json_integer_value(json_object_get(root, "beside"))) & core::MasterInsert::kParts;  // (lot 9) absent: nobody
		// Loading into an existing module replaces its latches, including
		// a pending crossfade and any frozen doses from the previous patch.
		s.unlatchAll();
		uint8_t doses[orage::kEffects];
		dosesFromJson(root, doses);
		s.applyLatched(parse64(json_object_get(root, "latched")), doses);
		// The assignable jacks: a patch from before them assigns nothing.
		const core::ModTable& mt = pushorage::modTable();
		s.mod.a.clear();
		s.mod.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			s.mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		if (json_t* modIn = json_object_get(root, "modIn"))
			for (int i = 0; i < core::kModIns && i < static_cast<int>(json_array_size(modIn)); i++) {
				json_t* m = json_array_get(modIn, i);
				json_t* key = json_object_get(m, "target");
				s.mod.setTargetKey(i, mt, json_is_string(key) ? json_string_value(key) : "");
				if (json_t* a = json_object_get(m, "amount")) {
					float v = math::clamp(static_cast<float>(json_number_value(a)), -1.f, 1.f);
					params[MODAMT_PARAM + i].setValue(v);
					s.mod.a.amount[i] = v;
				}
			}
		if (json_t* cvOut = json_object_get(root, "cvOut"))
			for (int o = 0; o < core::kCvOuts && o < static_cast<int>(json_array_size(cvOut)); o++) {
				json_t* key = json_object_get(json_array_get(cvOut, o), "source");
				s.mod.setSourceKey(o, mt, json_is_string(key) ? json_string_value(key) : "");
			}
		facade::modRoutesFromJson(root, s.mod, mt);  // (2026-11-05) absent: none
		// The LIVE page: a patch from before it = every encoder its own.
		facade::liveFromJson(json_object_get(root, "live"), s.liveSet, mt);
		// (2026-11-04) The chain of the scenes: absent (a patch of before) = nothing chains.
		json_t* chainJ = json_object_get(root, "sceneChain");
		s.sceneChainLoad(json_is_string(chainJ) ? json_string_value(chainJ) : nullptr);
		json_t* ed = json_object_get(root, "editor");
		s.editor.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		s.editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		s.editor.panelElement.store(0);
		s.undo.clear();
	}

	// --- (2026-11-14, r2, socle) the common sources of the routes (core/ModIn.hpp
	// ModSources: what starts ENV, VEL and RND NOTE) and the names of the sub-pages
	// while a tab is held (Instrument::subPageNames). Added by the socle at the end.
	uint32_t modPadSerial_ = 0;
	/// An effect pad pressed (the last one held), at its velocity.
	bool modNoteNow(float& vel) override {
		if (!surface_)
			return false;
		uint32_t top = 0;
		int at = -1;
		for (int e = 0; e < orage::kEffects; e++)
			if (surface_->pad[e].held && surface_->pad[e].serial >= top) {
				top = surface_->pad[e].serial;
				at = e;
			}
		bool hit = at >= 0 && top != modPadSerial_;
		if (at >= 0)
			modPadSerial_ = top;
		if (hit)
			vel = static_cast<float>(surface_->pad[at].velocity) / 127.f;
		return hit;
	}
};

static_assert(static_cast<int>(Orage::PLAYS_PARAM) == orage::device::kRackParams, "the params of the module are orage::P_COUNT, the MOD amounts, COLOR, ECHO, the 224, the feel; then what is held");
static_assert(static_cast<int>(Orage::FEEL_PARAM) == orage::G_FEEL && static_cast<int>(Orage::SIRENBEND_PARAM) == orage::G_SIREN_BEND, "(lot 9) the feel: params of the surface by the same id");
static_assert(static_cast<int>(Orage::COLOR_PARAM) == orage::G_COLOR && static_cast<int>(Orage::ECHO_PARAM) == orage::G_ECHO,
              "(2026-11-05) COLOR and ECHO are params of the surface by the same id");
static_assert(static_cast<int>(Orage::LEXBASS_PARAM) == orage::G_LEX_BASS && static_cast<int>(Orage::LEXMOD_PARAM) == orage::G_LEX_MOD,
              "(2026-11-05, son) the 224's character: params of the surface by the same id");
static_assert(static_cast<int>(Orage::MODAMT_PARAM) == orage::P_COUNT, "the MOD amounts come after the params of before");
static_assert(static_cast<int>(Orage::PANEL_PARAM) == 0, "the ids of the params are those of orage::Global and fxParam()");

#include "../facades/OrageFacade.hpp"

Model* modelOrage = createModel<Orage, OrageWidget>("Orage");
