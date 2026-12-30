// Push BRUME — the drone machine designed for the Push.
//
// The Rack side only: params, jacks, patch JSON and the panel. Every musical
// decision is in machines/brume/ (Rack-free, tested): the eight layers and
// their engines, the field, the breath, the movement, the atmospheres, the
// voyage, Absorb, Freeze, the space (BrumeEngine.hpp), and the Push surface
// (PushBrume.hpp).
//
// The params are the table of machines/brume/Params.hpp, in its order (pages
// of eight). They and the surface's knobs are kept in step both ways at every
// sample: a turn on the Push writes the param (the panel and the automation
// see it), a param moved by an automation lane, a preset or a MIDI map moves
// the surface's knob (and is kept by the hand during a morph).
//
// LAYER 1-8 (2026-10-27): a layer whose own output is cabled leaves the mix
// (OUT L/R, what Push Core hears, the space, Freeze), as FORET's tracks.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/SavedAudio.hpp"
#include "../core/LiveSets.hpp"  // (corr flux F1) livesets::landing()
#include "../core/Sidechain.hpp"
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"  // (2026-11-05) the routes of MOD in the patch
#include "../machines/brume/PushBrume.hpp"
#include "../machines/brume/Genres.hpp"  // (lot 0812C genre)
#include "RackLinks.hpp"  // (lot 0812C, C7) CHORDS: the publisher of chords (CANOPEE first)
#include "../machines/brume/arbhar/Wav.hpp"  // (ultime) a file into the Grains layer

#include <memory>

using namespace push;

#ifdef PUSHRACK_APP
struct Brume : Instrument, core::AllScenesMachine {
	ALL_SCENES_MODULE(*surface_, readPanel(), writePanel(), 0)
#else
struct Brume : Instrument {
#endif
	// The table (Params.hpp), then the controls added with the unified charter
	// (brume::Extra) and the eight macros of each layer: never moved. The
	// assignable jacks (core/ModIn.hpp, 2026-10-25) after them, at the end of
	// each list: the amounts of MOD 1-4 (ids 278-281, after the macros), the
	// four MOD inputs, the two CV OUT.
	core::DuckReport duckReport_;  // (lot22) "+M" in Core
	enum ParamId {
		ENUMS(PANEL_PARAM, brume::kParamCount),
		ENUMS(EXTRA_PARAM, brume::X_COUNT),
		ENUMS(MACRO_PARAM, brume::kLayers * brume::kMacros),
		ENUMS(MODAMT_PARAM, core::kModIns),
		NUM_PARAMS
	};
	enum InputId { ABSORB_L_INPUT, ABSORB_R_INPUT, VOCT_INPUT, GATE_INPUT, ENUMS(MOD_INPUT, core::kModIns), NUM_INPUTS };
	enum OutputId {
		OUT_L_OUTPUT,
		OUT_R_OUTPUT,
		ENUMS(LAYER_OUTPUT, brume::kLayers),
		ENUMS(MOD_OUTPUT, brume::kMods),
		ENUMS(CVOUT_OUTPUT, core::kCvOuts),
		NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };

	std::unique_ptr<pushbrume::Surface> surface_;
	float synced_[brume::kParamCount] = {};
	float syncedExtra_[brume::X_COUNT] = {};
	float syncedMacro_[brume::kLayers * brume::kMacros] = {};
	float syncedAmt_[core::kModIns] = {};
	int namesScan_ = 0;  // the names of the instruments of the slots (Absorb), looked up twice a second
	int panelCountdown_ = 0;  // the panel is read and written once a control block
	float heldTime_ = 0.f;    // (corr3) the time since the last one
	int editorCountdown_ = 0;  // the editor of the panel is published 30 times a second
	// Absorb from another instrument of the rack, without a cable.
	core::Registry::Ref absorbRef_ = 0;
	int absorbSlot_ = -1;
	int absorbScan_ = 0;
	// The output for the panel's spectrum (UI thread reads it).
	static constexpr int kScope = 2048;
	float scope_[kScope] = {};
	std::atomic<int> scopeWrite_{0};

	/// (v2 FRICHE) FRICHE is this module with `friche` set (instruments/Brume.cpp,
	/// struct Friche below): its engines, pulse, GEN styles, LIVE page, GATE
	/// view, its bank and its panel; the params, jacks and patch as BRUME's.
	const bool friche_;
	explicit Brume(bool friche = false) : friche_(friche) {
		brume::buildTables();
		pushbrume::envNatives(0);  // (lot 7) the envelopes of every engine, off the audio thread too
		surface_ = std::make_unique<pushbrume::Surface>();
		surface_->genSeed = rack::random::u32() | 1u;  // (2026-12-10) a new machine: its own dice, not the same first GEN every time
		surface_->mutateSeed = rack::random::u32() | 1u;
		surface_->engine.autoStore = true;  // (2026-11-03) AUTO STORE: on for a new BRUME
		surface_->engine.fin = brume::Engine::Fin::fresh();  // (FINAL) the floor of a new BRUME (LOW CUT, BASS MONO, Rv Cut, RACK NRG OFF)
		surface_->genSet.pool = true;  // (ultime) GEN draws from every engine on a new BRUME (a patch of before: CLASSIC)
		surface_->genSet.target = brume::gen::TG_NOTES;  // (r1) the common rule: a new BRUME's Target = NOTES (a patch of before: ALL)
		if (friche_)
			surface_->setFriche();  // (v2 FRICHE) a new FRICHE: empty, its engines, its pulse
		else
			surface_->startEmpty();  // (2026-11-04) a new BRUME starts empty (an old patch: fromJson)
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		for (int i = 0; i < brume::kParamCount; i++) {
			brume::ParamDef d = brume::param(i);
			if (friche_ && i == brume::pA(0, brume::A_LEVEL))
				d.def = pushbrume::Surface::kFricheFirstLevel;
			// (v6 textures) FRICHE: its own engines as the defaults (the module
			// browser and a reset showed BRUME's Mangrove...)
			if (friche_ && i >= brume::kBBase && i < brume::kModBase && (i - brume::kBBase) % brume::B_COUNT == brume::B_ENGINE)
				d.def = static_cast<float>(brume::friche::kHomeKind[(i - brume::kBBase) / brume::B_COUNT]);
			if (d.kind == core::DEV_SWITCH && d.steps) {
				std::vector<std::string> labels;
				std::string all = d.steps;
				size_t a = 0;
				while (true) {
					size_t b = all.find('|', a);
					labels.push_back(all.substr(a, b == std::string::npos ? std::string::npos : b - a));
					if (b == std::string::npos)
						break;
					a = b + 1;
				}
				configSwitch(PANEL_PARAM + i, d.min, d.max, d.def, d.name, labels);
			}
			else if (d.stepped)
				configParam(PANEL_PARAM + i, d.min, d.max, d.def, d.name)->snapEnabled = true;
			else
				configParam(PANEL_PARAM + i, d.min, d.max, d.def, d.name);
			params[PANEL_PARAM + i].setValue(surface_->engine.knob[i]);
			synced_[i] = surface_->engine.knob[i];
		}
		for (int x = 0; x < brume::X_COUNT; x++) {
			const brume::ParamDef& d = brume::extraDef(x);
			if (d.kind == core::DEV_SWITCH && d.steps) {
				std::vector<std::string> labels;
				std::string all = d.steps;
				size_t a = 0;
				while (true) {
					size_t b = all.find('|', a);
					labels.push_back(all.substr(a, b == std::string::npos ? std::string::npos : b - a));
					if (b == std::string::npos)
						break;
					a = b + 1;
				}
				configSwitch(EXTRA_PARAM + x, d.min, d.max, d.def, d.name, labels);
			}
			else
				configParam(EXTRA_PARAM + x, d.min, d.max, d.def, d.name, " %", 0.f, 100.f);
			params[EXTRA_PARAM + x].setValue(surface_->engine.ext[x]);
			syncedExtra_[x] = surface_->engine.ext[x];
		}
		for (int l = 0; l < brume::kLayers; l++)
			for (int i = 0; i < brume::kMacros; i++) {
				int id = MACRO_PARAM + l * brume::kMacros + i;
				configParam(id, 0.f, 1.f, 0.f, string::f("Layer %d macro %d", l + 1, i + 1), " %", 0.f, 100.f);
				paramQuantities[id]->description = "The control n of the layer's engine (Device > SOURCE 2, MACRO): it follows the engine the layer holds.";
				float v = surface_->macroValue(l, i);
				params[id].setValue(v);
				syncedMacro_[l * brume::kMacros + i] = v;
			}
		configInput(ABSORB_L_INPUT, "Absorb, left");
		inputInfos[ABSORB_L_INPUT]->description = "The sound of another machine, which the Grains and SMR layers take when Absorb is on (Accent on the Push). "
		"Nothing on the right: the left serves both sides.";
		configInput(ABSORB_R_INPUT, "Absorb, right");
		configInput(VOCT_INPUT, "V/OCT (poly): the notes the layer Notes in plays (Device > MACHINE), 1 V/oct, 0 V = C4");
		configInput(GATE_INPUT, "GATE (poly): channel n holds row n of that layer, at its own pitch; a cable here wins over a driver next door");
		configOutput(OUT_L_OUTPUT, "Left");
		outputInfos[OUT_L_OUTPUT]->description = "All of BRUME: the eight layers, Freeze, the echo and the reverb. Nothing connected here nor on the right: "
		"Push Core hears it without a cable.";
		configOutput(OUT_R_OUTPUT, "Right");
		for (int l = 0; l < brume::kLayers; l++) {
			configOutput(LAYER_OUTPUT + l, string::f("Layer %d (stereo, 2 channels; the layer leaves the mix when cabled)", l + 1));
			outputInfos[LAYER_OUTPUT + l]->description = "The layer alone, after its level and pan, before the space. Connected, the layer leaves the mix (OUT L/R, "
			"what Push Core hears, the space, Freeze). A cable here does not take BRUME out of Push Core's mixer.";
		}
		for (int m = 0; m < brume::kMods; m++) {
			configOutput(MOD_OUTPUT + m, string::f("Modulator %d (CV)", m + 1));
			outputInfos[MOD_OUTPUT + m]->description = "The slow modulator, -5 to +5 V times its depth: from 2 seconds to 20 minutes per cycle.";
		}
		// The assignable jacks (core/ModIn.hpp): the target / source is chosen
		// with a right click on the jack (or its label), or at the Push (Device >
		// MOD 2/3 CV IN, 3/3 CV OUT).
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), "%", 0.f, 100.f)
			    ->description = "Depth of the MOD jack: +5 V at +100 % = the full range of the setting it aims at.";
			syncedAmt_[i] = core::kModAmountDefault;
			configInput(MOD_INPUT + i, string::f("MOD %d: adds to the setting chosen (right click: a layer, the layer chosen *, its macros, the settings of "
			"its engines, the machine), without moving its knob", i + 1));
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click on the jack): modulator, breath, level of a layer, voyage, a "
			"setting...", o + 1));
	}

	// --- identity --------------------------------------------------------------------
	const char* pushName() const override { return friche_ ? "Friche" : "Brume"; }
	// Notes without a cable (core/NoteLink.hpp): CHANT, CANOPEE or ROSEE next
	// door play the layer Notes in names, eight notes at most.
	int linkVoices() const override { return brume::kLayers; }
	const char* linkTag() const override { return friche_ ? "FRCH" : "BRUM"; }
	PushColor pushColor() const override { return friche_ ? PushColor::Red : PushColor::Sky; }
	ButtonColor slotColor() const override { return friche_ ? ButtonColor::Red : ButtonColor::Yellow; }

	// --- the grammar -------------------------------------------------------------------
	core::ChainLink* chainLinks(int& n) override {  // (reanalyse 4, manques) "?" chains
		n = static_cast<int>(sizeof(surface_->chain.link) / sizeof(surface_->chain.link[0]));
		return surface_->chain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(surface_->chain.link) / sizeof(surface_->chain.link[0]));
		return core::chainAnyDue(surface_->chain);
	}
#ifdef PUSHRACK_APP
	// (sons) the layer Grains holds it, as its menu does
	bool takesSound() const override { return true; }
	std::string soundPlace() const override { return "the Grains layer, 10 s at most"; }
	bool takeSound(const std::string& path, std::string& why) override {
		if (!loadGrains(path, why))
			return false;
		if (surface_->engine.ownerOf(brume::K_GRAINS) < 0)
			why = "choose Grains on a layer to hear it";
		return true;
	}
	/// (1.7) SEND of ATELIER: the layer GRAINS is on; it is on none: any of the eight, which becomes GRAINS (Undo there
	/// gives its engine back). A WAV held by the grains, its first 10 s.
	int sendPlaces() const override { return surface_->engine.ownerOf(brume::K_GRAINS) < 0 ? brume::kLayers : 1; }
	void sendPlace(int i, core::SendPlace& p) const override {
		const int has = surface_->engine.ownerOf(brume::K_GRAINS), l = has < 0 ? i : has;
		p.file(l, "LAYER", l + 1, "L");
		p.holds(brume::kindName(math::clamp(surface_->engine.layer[l].want, 0, brume::K_COUNT - 1)));
	}
	int sendGesture_ = 0;
	bool sendFile(int place, const std::string& path, std::string& why) override {
		const int l = math::clamp(place, 0, brume::kLayers - 1), has = surface_->engine.ownerOf(brume::K_GRAINS);
		if (has >= 0 && has != l) {
			why = string::f("GRAINS is on layer %d", has + 1);
			return false;
		}
		if (!loadGrains(path, why))
			return false;
		if (has < 0) {
			const int g = core::kEditGestureBase + 0x10000 + (++sendGesture_ & 0xFFF);
			surface_->editor.set(brume::pB(l, brume::B_ENGINE), static_cast<float>(brume::K_GRAINS), g, l);
			surface_->editor.end(g);
		}
		return true;
	}
	int appTarget(const core::ModTarget& t) const override {
		const int r = t.ref;
		int l = 0, kd = 0, i = 0, fx, k;
		float lo, hi;
		bool step;
		if (r >= 0 && r < brume::kRackParams)
			return PANEL_PARAM + r;
		if (pushbrume::Surface::isInsMod(r))
			return surface_->insModParts(r, l, i, fx, k) ? pushbrume::Surface::kAutoVirtual + r : -1;  // the effect that is there
		if (r >= pushbrume::kNatRef && r < pushbrume::kStarRef && !(brume::nativeRefParts(r, l, kd, i) && l < brume::kLayers && surface_->engine.layer[l].want == kd))
			return -1;  // of an engine that layer does not play
		return surface_->modValuePtr(r, lo, hi, step) ? pushbrume::Surface::kAutoVirtual + r : -1;
	}
#endif
	int autoTarget(int encoder) const override {
		// (r1) What has no Rack param (the natives past the macros, Send A/B,
		// LOW CUT and the detail, a setting of an insert) records too, on a
		// lane past every Rack param; the rest as before.
		int id = surface_->autoLane(encoder);
		if (pushbrume::Surface::autoIsVirtual(id))
			return id;
		return id >= 0 ? PANEL_PARAM + id : -1;
	}
	float autoRead(int target) const override {
		if (pushbrume::Surface::autoIsVirtual(target))
			return surface_->autoReadVirtual(target);
		return Instrument::autoRead(target);
	}
	void autoWrite(int target, float value) override {
		if (pushbrume::Surface::autoIsVirtual(target))
			surface_->autoWriteVirtual(target, value);
		else
			Instrument::autoWrite(target, value);
	}
	void tempWrite(int target, float value) override {  // (corrjeu) TEMP: not a hand the glide of a scene waits for
		autoWrite(target, value);
		const int i = target - PANEL_PARAM;
		if (i >= 0 && i < brume::kParamCount)
			surface_->engine.knob[i] = synced_[i] = params[target].getValue();
	}
	float* tempCell(int t) override { return t >= PANEL_PARAM && t < PANEL_PARAM + brume::kParamCount ? &surface_->engine.knob[t - PANEL_PARAM] : nullptr; }
	float autoDefault(int target) const override {
		if (pushbrume::Surface::autoIsVirtual(target))
			return surface_->autoDefaultVirtual(target);
		return Instrument::autoDefault(target);
	}
	void autoName(int target, char* out, size_t size) const override {
		if (pushbrume::Surface::autoIsVirtual(target))
			surface_->autoNameVirtual(target, out, size);
		else
			Instrument::autoName(target, out, size);
	}
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	// RATE (core/Rate.hpp): none here. BRUME has no grid to slow down: its
	// movement is free (20 minutes to 2 seconds) and its voyage counts bars of
	// its own per step. Double held says so.
	const char* rateAbsent() const override { return "its time is free: movement in seconds, voyage in bars per step"; }
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	// Pedal 1: every note is held while the foot is down.
	int latchState() const override { return surface_->engine.sustain ? 1 : 0; }
	void latchToggle() override { surface_->engine.setSustain(!surface_->engine.sustain); }
	// The LIVE page (core/Live.hpp): the eight encoders of PLAY, for Push
	// Core's console and the panel.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }  // page 2 of Core's deck (core/Live.hpp)
	const core::ModTable* modTableOf() const override { return &pushbrume::modTable(); }
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }  // (2026-11-05) MOD by gesture
	void liveTurn(int slot, int delta, bool fine) override {
		surface_->liveEncoder(slot, delta, fine);
		writePanel();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}
	// (2026-11-05) Session's Select + scene: the atmosphere as stored by hand
	// (what AUTO STORE kept since dropped).
	bool reloadStoredScene(int scene) override {
		readPanel();
		bool ok = surface_->reloadScene(scene);
		writePanel();
		return ok;
	}
	// (lot 0812) Duplicate + a rack scene on the Session page: a real copy.
	bool rackCopyHas() const override { return true; }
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
	bool surfaceLegend(bool shiftLayer) const override {
		(void) shiftLayer;
		return true;
	}
	// --- FREEZE (core/MachineFreeze.hpp, 22/11) ----------------------------------------
	bool freezeHas() const override { return true; }
	/// A drone has no pattern: four bars of it (the seam of the tape fades).
	int64_t freezeLoopTicks() const override { return 4 * core::meter::ticksPerBar(); }  // (lot2012 mesure2) four bars of the rack's meter
	/// (lot0212) Its modulators on the tempo (Sync: 1 .. 32 bars) that are heard.
	void freezeMods(core::FreezeMods& m) const override { surface_->freezeMods(m); }
	/// ABSORB (an audio input): what it absorbs is in the tape.
	bool freezeIgnoresInput(int input) const override { return input == ABSORB_L_INPUT || input == ABSORB_R_INPUT; }
	/// BRUME moves its own knobs (a GEN's level, VOYAGE, the macros following
	/// the engines): readPanel() tells the hand's moves and thaws.
	bool freezeWatchesParams() const override { return false; }

	// The eight atmospheres, for the Session page and the scenes of the rack.
#ifdef PUSHRACK_APP
	bool appEmptyPlays() const override { return false; }
	void appSceneBlank(int scene) override { surface_->blankScene(scene); }
#endif
	int patternCount() const override { return brume::kScenes; }
	int currentPattern() const override { return surface_->engine.resting ? -1 : surface_->engine.current; }
	int queuedPattern() const override { return surface_->queued; }
	uint32_t usedPatterns() const override { return surface_->usedMask(); }
	void selectPattern(int pattern) override { surface_->sessionScene(pattern); }
	// "Nothing" in a scene (2026-11-02): the layers fade out, the space rings
	// out. BRUME plays with no atmosphere called too: it says when it is silent.
	bool patternStops() const override { return true; }
	void stopPattern() override { surface_->rest(); }
#ifdef PUSHRACK_APP
	bool appSeqOff() const override { return surface_->engine.resting; }
	void appSeqOn() override { surface_->wake(); }
#endif
	bool patternSilent() const override { return surface_->engine.resting; }
	void launchPattern(int pattern) override { surface_->launch(pattern); }
	// Device: the eight tabs of the unified charter (core/Tabs.hpp), drawn by
	// the surface for the selected layer: Device = the next sub-page of the
	// tab, Add Effect = FX.
	int ownDevicePages() const override { return 1 + surface_->tabs.total(); }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override {
		surface_->devicePage(page);
		// (ultime v2) Add Effect on FX 6/6 SEND/DUCK: Push Core opens the insert of BRUME's channel.
		if (surface_->channelInsertWant) {
			askChannelInsert(surface_->channelInsertWant == 2 ? 1 : 0);
			surface_->channelInsertWant = 0;
		}
	}
	const core::TabSet* deviceTabs() const override { return &surface_->tabs; }
	/// (dekel vue) FX 6/6 REVERB/ECHO/DUCK up: Device = CORE FX (core/SharedFxPage.hpp).
	int sendDuckPage() const override { return surface_->tabs.page(core::TAB_FX, pushbrume::kFxSendDuck); }
	// The bank of its own (User, core/UserBank.hpp): the atmosphere as it
	// plays, in <Rack user folder>/PushRack/user/Brume/.
	const char* userFolder() const override { return friche_ ? "Friche" : "Brume"; }
	void userCapture() override { surface_->userCapture(); }
	json_t* userEncode() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string(friche_ ? "Friche" : "Brume"));
		json_object_set_new(rootJ, "atmos", json_string(pushbrume::Surface::atmosText(surface_->userSnap).c_str()));
		char ins[core::kInsertTextMax];
		surface_->userSnap.ins.write(ins, sizeof(ins));
		json_object_set_new(rootJ, "insert", json_string(ins));  // core/Insert.hpp, by key
		// (2026-11-03) The layers' inserts.
		json_t* lins = json_array();
		for (int l = 0; l < brume::kLayers; l++) {
			surface_->userSnap.layerIns[l].write(ins, sizeof(ins));
			json_array_append_new(lins, json_string(ins));
		}
		json_object_set_new(rootJ, "layerInserts", lins);
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* text = json_object_get(rootJ, "atmos");
		const std::string who = machine && json_string_value(machine) ? json_string_value(machine) : "";
		if ((who != "Brume" && who != "Friche") || !text)  // (v2 FRICHE) the two machines read each other's atmospheres
			return false;
		surface_->userIn.degree = 0;  // a text of before has none
		if (!pushbrume::Surface::atmosFromText(json_string_value(text), surface_->userIn))
			return false;
		// An atmosphere saved before the insert: none.
		json_t* ins = json_object_get(rootJ, "insert");
		surface_->userIn.ins.read(json_is_string(ins) ? json_string_value(ins) : "");
		// (2026-11-03) An atmosphere saved before the layers' inserts: none.
		json_t* lins = json_object_get(rootJ, "layerInserts");
		for (int l = 0; l < brume::kLayers; l++) {
			json_t* v = lins ? json_array_get(lins, l) : nullptr;
			surface_->userIn.layerIns[l].read(json_is_string(v) ? json_string_value(v) : "");
		}
		return true;
	}
	void userApply() override {
		surface_->userApply();
		writePanel();
	}
	// Browse.
	int browseCount() const override { return surface_->browseCount(); }
	int browseCurrent() const override { return surface_->browseCurrent(); }
	const char* browseWhat() const override { return "ATMOS"; }
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const override {
		surface_->browseItem(index, id, idSize, name, nameSize);
	}
	void browsePageName(int page, char* out, size_t size) const override { surface_->browsePageName(page, out, size); }
	void browseLoad(int index) override { surface_->browseLoad(index); }
	// (lot 0812C genre) The genres (brume/Genres.hpp): the atmospheres by their
	// GEN style and name, the layer's sounds by name and engine.
	uint32_t browseGenres(int index) const override { return pushbrume::browseGenres(*surface_, index); }
	int browseGenreOfGen() const override { return core::genreFirst(pushbrume::styleGenres(surface_->genSet.style)); }
	void browseGenrePick(int g) override {
		const int n = brume::gen::machineStyles(friche_);
		const int now = brume::gen::styleIndex(surface_->genSet.style);
		const int i = core::genreStyleForMaskNamed(g, n, now, [this](int k) { return pushbrume::machineStyleGenres(friche_, k); }, [this](int k) { return brume::gen::styleName(brume::gen::styleOf(friche_, k)); });
		if (i < 0 || i == now)
			return;
		surface_->genSet.style = brume::gen::styleOf(friche_, i);
		surface_->guide.say("GEN style: %s", brume::gen::styleName(surface_->genSet.style));
	}

	void onFocusChanged(bool focused) override {
		if (!focused)
			surface_->releaseAll();
	}
	void onPushEvent(const PushEvent& e) override {
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e);
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { surface_->capture(s); });
		writePanel();
	}
	void onTick(int64_t tick) override { surface_->onTick(tick); }
	// Rack transitions and rack ENERGY of the Session page (core/Transition.hpp).
	void onTransition(int kind, float progress) override {
		// (2026-11-17, fix) Its length from Core's plan: the CUT's last beat known from the first tick.
		::transition::Link::Plan p = ::transition::shared().read();
		surface_->transition(kind, progress, p.kind == kind && p.landing > p.from ? static_cast<int>(p.landing - p.from) : 0);
	}
	void onRackEnergy(float offset) override { surface_->rackEnergy(offset); }
	/// (FINAL) The rack FILL of Session (Accent held): as Shift + Accent held
	/// here, the breath, the movement and the space open while held.
	void onRackFill(bool on) override { surface_->rackFillOn(on); }
	// (2026-11-05) wave 4: the rack crossfader (core/RackXfade.hpp): the
	// atmosphere that plays slides to its atmosphere in rack scene B.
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

	// --- the panel, both ways --------------------------------------------------------------
	void readPanel() {
		brume::Engine& en = surface_->engine;
		for (int i = 0; i < brume::kParamCount; i++) {
			float p = params[PANEL_PARAM + i].getValue();
			if (p != synced_[i]) {
				freezeThaw(core::FZW_KNOB);  // (freeze, 22/11) the hand moved it
				en.knob[i] = p;
				en.handMoved(i);
				synced_[i] = p;
			}
		}
		for (int x = 0; x < brume::X_COUNT; x++) {
			float p = params[EXTRA_PARAM + x].getValue();
			if (p != syncedExtra_[x]) {
				freezeThaw(core::FZW_KNOB);
				en.ext[x] = p;
				syncedExtra_[x] = p;
			}
		}
		// The amounts of the MOD jacks.
		for (int i = 0; i < core::kModIns; i++) {
			float p = params[MODAMT_PARAM + i].getValue();
			if (p != syncedAmt_[i]) {
				freezeThaw(core::FZW_KNOB);
				surface_->mod.a.amount[i] = p;
				syncedAmt_[i] = p;
			}
		}
		// A macro moved (the mouse, a lane, a map): the control of the engine.
		for (int m = 0; m < brume::kLayers * brume::kMacros; m++) {
			float p = params[MACRO_PARAM + m].getValue();
			if (p != syncedMacro_[m]) {
				freezeThaw(core::FZW_KNOB);
				surface_->macroSet(m / brume::kMacros, m % brume::kMacros, p);
				syncedMacro_[m] = p;
			}
		}
	}
	void writePanel() {
		brume::Engine& en = surface_->engine;
		for (int i = 0; i < brume::kParamCount; i++)
			if (en.knob[i] != synced_[i]) {
				params[PANEL_PARAM + i].setValue(en.knob[i]);
				synced_[i] = en.knob[i];
			}
		for (int x = 0; x < brume::X_COUNT; x++)
			if (en.ext[x] != syncedExtra_[x]) {
				params[EXTRA_PARAM + x].setValue(en.ext[x]);
				syncedExtra_[x] = en.ext[x];
			}
		for (int i = 0; i < core::kModIns; i++)
			if (surface_->mod.a.amount[i] != syncedAmt_[i]) {
				params[MODAMT_PARAM + i].setValue(surface_->mod.a.amount[i]);
				syncedAmt_[i] = surface_->mod.a.amount[i];
			}
		// The macros follow the engines (a turn on the Push, an atmosphere, a new engine).
		for (int m = 0; m < brume::kLayers * brume::kMacros; m++) {
			float v = surface_->macroValue(m / brume::kMacros, m % brume::kMacros);
			if (v != syncedMacro_[m]) {
				params[MACRO_PARAM + m].setValue(v);
				syncedMacro_[m] = v;
			}
		}
	}

	/// Absorb from the instrument of a slot of the Push: its audio without a
	/// cable (core::AudioLink: what it hands to Push Core). Looked up again
	/// four times a second.
	bool absorbLink(const ProcessArgs& args, float& l, float& r) {
		int want = static_cast<int>(std::lround(params[PANEL_PARAM + brume::pG(brume::G_ABSORB_SRC)].getValue())) - 1;
		if (want < 0 || want >= brume::kAbsorbSlots)
			return false;
		core::Registry& reg = core::Registry::get();
		if (want != absorbSlot_ || --absorbScan_ <= 0) {
			absorbSlot_ = want;
			absorbScan_ = static_cast<int>(args.sampleRate / 4.f);
			absorbRef_ = 0;
			reg.forEach([&](Instrument* inst) {
				if (inst != this && inst->slot.load(std::memory_order_relaxed) == want)
					absorbRef_ = reg.refOf(inst);
			});
		}
		Instrument* src = reg.resolve(absorbRef_);
		if (!src || src == this)
			return false;
		return src->audioLink.read(args.frame - 1, l, r);
	}

	void onTransportReset() override { surface_->onTransportReset(); }  // (v10) Stop again empties the space
	void onPanic() override { surface_->panic(); }  // (lot 0812F finitions)
	void onHush() override { surface_->hush(); }  // (lot36)
	// (lot 0812C, C7) CHORDS: the chord CANOPEE publishes (else a Push Chords,
	// RACINE's rule), found again four times a second; the last chord heard
	// stays while it publishes (a silence between two chords keeps the field).
	int64_t chordFrom_ = -1;
	int chordScan_ = 0;
	void readChord(const ProcessArgs& args, brume::Engine& en) {
		if (en.chordMode == core::CF_OFF) {
			en.chordIn = core::ChordNow();
			chordFrom_ = -1;
			chordScan_ = 0;
			return;
		}
		if (--chordScan_ <= 0) {
			chordScan_ = static_cast<int>(args.sampleRate / 4.f);
			int64_t best = links::harmonyPublisher(args.frame, core::CS_AUTO);
			if (best != chordFrom_)
				en.chordIn = core::ChordNow();
			chordFrom_ = best;
		}
		core::HarmonyFrame f;
		if (chordFrom_ < 0 || !core::HarmonyBus::get().readFrom(chordFrom_, args.frame, f))
			en.chordIn = core::ChordNow();
		else if (f.chord && f.any()) {
			en.chordIn.on = true;
			en.chordIn.mask = f.mask;
			en.chordIn.root = f.rootPc;
		}
	}
	void processAudio(const ProcessArgs& args) override {
		pushbrume::Surface& s = *surface_;
		brume::Engine& en = s.engine;
		// The ~209 params of the panel, both ways, once a control block (the
		// engine reads its knobs at that rate) rather than at every sample.
		bool panelPass = --panelCountdown_ <= 0;
		if (panelPass) {
			panelCountdown_ = brume::Engine::kBlock;
			readPanel();
		}
		en.ctx.scale = &scale();
		en.ctx.root = root();
		en.ctx.bpm = transport().bpm.load(std::memory_order_relaxed);
		en.ctx.running = running();
		en.ctx.swing = swing();  // (lot2012 rosee4) FRICHE's gates swing with Core
		en.ctx.swing8 = core::swingEighths();
		readChord(args, en);  // (lot 0812C, C7)
		s.setRunning(en.ctx.running);
		// The names of the instruments of the slots, for Absorb's display.
		if (--namesScan_ <= 0) {
			namesScan_ = static_cast<int>(args.sampleRate / 2.f);
			for (auto& n : s.slotName)
				n[0] = 0;
			core::Registry::get().forEach([&](Instrument* inst) {
				int sl = inst->slot.load(std::memory_order_relaxed);
				if (inst != this && sl >= 0 && sl < brume::kAbsorbSlots)
					std::snprintf(s.slotName[sl], sizeof(s.slotName[sl]), "%s", inst->pushName());
			});
		}
		// Absorb: the jacks, the instrument of a slot, or a layer; the display
		// warns when nothing comes from the source chosen.
		float al = 0.f, ar = 0.f;
		int src = s.absorbSource();
		if (src >= brume::kAbsorbLayer1) {
			al = en.layer[src - brume::kAbsorbLayer1].outL;
			ar = en.layer[src - brume::kAbsorbLayer1].outR;
			s.absorbOk = true;
		}
		else if (absorbLink(args, al, ar))
			s.absorbOk = true;
		else {
			al = inputs[ABSORB_L_INPUT].getVoltageSum();
			ar = inputs[ABSORB_R_INPUT].isConnected() ? inputs[ABSORB_R_INPUT].getVoltageSum() : al;
			s.absorbOk = src == brume::kAbsorbJack && inputs[ABSORB_L_INPUT].isConnected();
		}
		en.absL = al;
		en.absR = ar;
		// Duck: the side-chain bus (FORET's kick).
		en.sidechain = core::SidechainBus::get().read(args.frame);
		// Notes from outside: the V/OCT and GATE jacks (a cable wins), else a
		// driver next door (CHANT, CANOPEE, ROSEE) with no cable.
		{
			bool cable = inputs[GATE_INPUT].isConnected();
			core::NoteFrame nf;
			bool driven = false;
			if (cable) {
				int n = std::min(std::max(inputs[GATE_INPUT].getChannels(), inputs[VOCT_INPUT].getChannels()), core::kLinkVoices);
				nf.channels = n;
				for (int c = 0; c < n; c++) {
					nf.pitch[c] = inputs[VOCT_INPUT].getPolyVoltage(c);
					nf.gate[c] = inputs[GATE_INPUT].getPolyVoltage(c) >= 1.f ? 10.f : 0.f;
					nf.vel[c] = 0.8f;
				}
				driven = true;
				core::NoteFrame unused;
				takeNotes(args, true, false, unused);  // the link's state says Cable (the jack has it)
			}
			else
				driven = takeNotes(args, false, false, nf);
			s.notesIn(nf, driven);
		}
		// The MOD jacks (onto their controls around the sample, the knobs do
		// not move), a choice made by a right click; then the sample.
		{
			float v[core::kModIns];
			bool w[core::kModIns], ow[core::kCvOuts];
			for (int i = 0; i < core::kModIns; i++) {
				w[i] = inputs[MOD_INPUT + i].isConnected();
				v[i] = inputs[MOD_INPUT + i].getVoltage();
			}
			for (int o = 0; o < core::kCvOuts; o++)
				ow[o] = outputs[CVOUT_OUTPUT + o].isConnected();
			s.mod.setJacks(v, w, ow);
			s.takeModAsk();
		}
		// The editor of the panel (core/Editor.hpp): values, insert, amounts,
		// buttons, scenes, each with its Undo; SAVE = User; what it shows, 30
		// times a second (the Push may be elsewhere: render() does not run).
		if (s.takeEditorAsks() > 0)
			panelCountdown_ = 0;  // the params follow at once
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
		if (--editorCountdown_ <= 0) {
			editorCountdown_ = static_cast<int>(args.sampleRate / 30.f);
			s.publishEditor();
		}
		// A LAYER output cabled: that layer leaves the mix (as FORET's tracks).
		for (int i = 0; i < brume::kLayers; i++)
			en.separate[i] = outputs[LAYER_OUTPUT + i].isConnected();
		en.frozen = freezeEngineOff();  // (freeze, 22/11) FROZEN: the tape plays
		// (lot 0812E dormir) Nobody hears it (Core's channel down, no cable in
		// any output, nobody reading its sound): the engine may sleep.
		{
			bool jacks = false;
			for (engine::Output& o : outputs)
				jacks = jacks || o.isConnected();
			en.unheard = nobodyHears(args.frame, jacks);
		}
		s.process();
		duckReport_(id, args.frame, en.duckEnv);
		heldTime_ += args.sampleTime;
		if (panelPass) {
			s.advance(heldTime_);  // (corr3) how long the buttons are held: once a control block
			heldTime_ = 0.f;
			writePanel();
		}

		float l = voiceOn() ? en.outL : 0.f, r = voiceOn() ? en.outR : 0.f;
		outputs[OUT_L_OUTPUT].setVoltage(l);
		outputs[OUT_R_OUTPUT].setVoltage(r);
		for (int i = 0; i < brume::kLayers; i++) {
			if (!outputs[LAYER_OUTPUT + i].isConnected())
				continue;
			outputs[LAYER_OUTPUT + i].setChannels(2);
			outputs[LAYER_OUTPUT + i].setVoltage(en.layer[i].outL, 0);
			outputs[LAYER_OUTPUT + i].setVoltage(en.layer[i].outR, 1);
		}
		for (int m = 0; m < brume::kMods; m++)
			outputs[MOD_OUTPUT + m].setVoltage(en.modCv[m]);
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(s.cvOut[o]);
		int w = scopeWrite_.load(std::memory_order_relaxed);
		scope_[w] = 0.5f * (l + r);
		scopeWrite_.store((w + 1) & (kScope - 1), std::memory_order_release);
		// No cable in the main outputs: Push Core mixes BRUME by itself.
		bool patched = outputs[OUT_L_OUTPUT].isConnected() || outputs[OUT_R_OUTPUT].isConnected();
		shareAudio(args, l, r, patched);
		// (2026-11-05) Each layer's SEND A / SEND B to Core's shared reverb / echo.
		if (voiceOn())
			shareSends(args, en.coreAL, en.coreAR, en.coreBL, en.coreBR, en.coreCL, en.coreCR, en.coreDL, en.coreDR);  // (v1 coherence) + C, D
		else
			shareSends(args, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
	}

	void render(core::Canvas& c) override {
		surface_->render(c, root(), scale());
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}

	// --- set-up ----------------------------------------------------------------------------
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Instrument::onSampleRateChange(e);
		// (corrlis) The tape and FREEZE are emptied by a new rate (the audio card's, just
		// after the patch opened): written, then read back at the new one.
		const std::string dir = surface_->engine.tape.loop.sr != e.sampleRate ? getPatchStorageDirectory() : "";
		if (!dir.empty())
			matterWrite(dir, true);
		surface_->setSampleRate(e.sampleRate);
		if (!dir.empty()) {
			tapeRead(dir);
			waitDir_ = dir;
		}
		grainsSaved_ = 0;  // (r1, M1) the grains made again at the new rate: written at the next save
	}
	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		surface_->setSampleRate(APP->engine->getSampleRate());
		// (ultime) The Grains layer's file, kept with the patch (as RECOLTE's takes).
		std::string dir = getPatchStorageDirectory();
		waitDir_ = dir;  // (corrlis, S1)
		if (!dir.empty() && system::isFile(grainsFile(dir))) {
			std::string err;
			loadGrains(grainsFile(dir), err);
		}
		else if (!dir.empty() && system::isFile(system::join(dir, "grainslive.wav"))) {  // (lot2012 brume2) the living capture
			std::string err;
			loadGrains(system::join(dir, "grainslive.wav"), err, false);
		}
		if (!dir.empty())
			tapeRead(dir);
	}
	void tapeRead(const std::string& dir) {
		for (int k = 0; k < 2; k++) {  // (lot2012 brume2, BRUME 2) the tape loop, FREEZE
			const std::string path = system::join(dir, k ? "freeze.wav" : "tape.wav");
			arbhar::WavData w;
			std::string err;
			if (system::isFile(path) && arbhar::readWav(path, w, brume::TapeLoop::kMaxSeconds, err))
				if (pushbrume::Surface::MatterFile* f = surface_->prepareMatter(k == 1, w.lr, w.frames, w.rate))
					surface_->giveMatter(k == 1, f);
		}
	}
	// --- (ultime) a file or a take into the Grains layer ------------------------------------
	static std::string grainsFile(const std::string& dir) { return system::join(dir, "grains.wav"); }
	/// UI thread: a WAV (its first 10 s) into the layer that holds the grains,
	/// which keeps it (the living capture stops). False + `err` (French) on failure.
	bool loadGrains(const std::string& path, std::string& err, bool hold = true) {
		arbhar::WavData w;
		if (!arbhar::readWav(path, w, arbhar::kLayerSeconds, err))
			return false;
		pushbrume::Surface::GrainsFile* f = surface_->prepareGrains(w.lr, w.frames, w.rate, w.stereo);
		if (!f) {
			err = "nothing to load";
			return false;
		}
		f->hold = hold;  // (lot2012 brume2) false: the living capture goes on over it
		surface_->giveGrains(f);
		return true;
	}
	// (r1, M1) What grains.wav holds now: the stamp of the content written last,
	// the folder, the rate (0 = nothing written: the next save writes).
	uint32_t grainsSaved_ = 0;
	std::string grainsSavedDir_;
	float grainsSavedFs_ = 0.f;
	core::SavedAudio liveSaved_, ringSaved_[2];  // (corrlis) grainslive.wav, tape.wav, freeze.wav
	static constexpr const char* kMatterFiles[4] = {"grains.wav", "grainslive.wav", "tape.wav", "freeze.wav"};
	/// (corrlis, S1) Boxes read from files the audio thread has not taken yet (the
	/// module bypassed): the matter is still in the files of `waitDir_`.
	std::string waitDir_;
	bool matterWaits() const {
		return surface_->grainsIn.load(std::memory_order_acquire) || surface_->tapeIn.load(std::memory_order_acquire) || surface_->freezeIn.load(std::memory_order_acquire);
	}
	int setAudio() override {  // (corrlis, S3) a set holds the grains, the tape and FREEZE
		const brume::Engine& en = surface_->engine;
		return matterWaits() || en.grains.held || en.freeze.held || (en.ownerOf(brume::K_TAPE) >= 0 && en.tape.loop.level > 1e-3f)
		               || (en.ownerOf(brume::K_GRAINS) >= 0 && en.grains.e.layers[0].content)
		           ? 2
		           : 1;
	}
	pushbrume::Surface::GrainsFile* stagedGrains_ = nullptr;
	pushbrume::Surface::MatterFile* stagedMatter_[2] = {};  // the tape, FREEZE
	bool stagedOn_ = false;
	std::string stagedDir_;
	void dropStaged() {
		delete stagedGrains_;
		stagedGrains_ = nullptr;
		for (auto*& f : stagedMatter_) {
			delete f;
			f = nullptr;
		}
		stagedOn_ = false;
	}
	~Brume() override { dropStaged(); }
	bool setTakesWrite(const std::string& dir) override {
		system::createDirectories(dir);
		return matterWrite(dir, false);
	}
	bool setTakesStage(const std::string& dir) override {
		dropStaged();
		pushbrume::Surface& s = *surface_;
		arbhar::WavData w;
		std::string err;
		for (int k = 0; k < 2 && !stagedGrains_; k++) {
			const std::string path = system::join(dir, kMatterFiles[k]);
			if (system::isFile(path) && arbhar::readWav(path, w, arbhar::kLayerSeconds, err))
				if ((stagedGrains_ = s.prepareGrains(w.lr, w.frames, w.rate, w.stereo)))
					stagedGrains_->hold = k == 0;
		}
		for (int k = 0; k < 2; k++) {
			const std::string path = system::join(dir, kMatterFiles[2 + k]);
			if (system::isFile(path) && arbhar::readWav(path, w, brume::TapeLoop::kMaxSeconds, err))
				stagedMatter_[k] = s.prepareMatter(k == 1, w.lr, w.frames, w.rate);
			if (!stagedMatter_[k]) {  // the set held none
				stagedMatter_[k] = new pushbrume::Surface::MatterFile;
				stagedMatter_[k]->none = true;
				if (k == 0) {
					stagedMatter_[k]->lr.assign(s.engine.tape.loop.buf.size(), 0.f);
					stagedMatter_[k]->half.assign(s.engine.tape.loop.half.size(), 0.f);
				}
			}
		}
		stagedOn_ = true;
		stagedDir_ = dir;
		return true;
	}
	void setTakesCommit() override {
		if (!stagedOn_)
			return;
		stagedOn_ = false;
		surface_->collectGrains();
		if (stagedGrains_)
			surface_->giveGrains(stagedGrains_);
		else {
			surface_->giveGrains(nullptr);
			if (surface_->engine.grains.held)
				surface_->grainsFreeAsk.store(true, std::memory_order_release);
		}
		stagedGrains_ = nullptr;
		for (int k = 0; k < 2; k++) {
			surface_->giveMatter(k == 1, stagedMatter_[k]);
			stagedMatter_[k] = nullptr;
		}
		waitDir_ = stagedDir_;
	}
	void onSave(const SaveEvent& e) override {
		Instrument::onSave(e);
		matterWrite(createPatchStorageDirectory(), true);
	}
	/// UI thread: what the layers hold into `dir`; `patch`: the patch's own folder.
	bool matterWrite(const std::string& dir, bool patch) {
		if (matterWaits() && !waitDir_.empty()) {
			if (waitDir_ == dir)
				return true;  // read from these very files
			for (const char* f : kMatterFiles) {
				const std::string to = system::join(dir, f), from = system::join(waitDir_, f);
				system::remove(to);
				if (system::isFile(from))
					system::copy(from, to);
			}
			grainsSaved_ = 0;
			return true;
		}
		bool ok = true;
		const arbhar::Engine& g = surface_->engine.grains.e;
		uint32_t stamp = surface_->grainsStamp.load(std::memory_order_acquire);
		if (surface_->engine.grains.held && g.layers[0].content && g.scanFrames > 0) {
			// (r1, M1) An autosave no longer writes the same 3.8 MB again.
			// (lot2012 brume2) no return there any more: the tape and FREEZE below.
			const bool same = patch && stamp != 0 && stamp == grainsSaved_ && dir == grainsSavedDir_ && g.fs == grainsSavedFs_ && system::isFile(grainsFile(dir));
			if (!same) {
				if (patch)
					grainsSaved_ = 0;
				if (!arbhar::writeWavFloat(grainsFile(dir), g.layers[0].lr.data(), static_cast<size_t>(g.scanFrames), 2, g.fs, 5.f))  // 5 V = full scale
					ok = false;
				else if (patch) {
					grainsSaved_ = stamp;
					grainsSavedDir_ = dir;
					grainsSavedFs_ = g.fs;
				}
			}
		}
		else {
			system::remove(grainsFile(dir));
			if (patch)
				grainsSaved_ = 0;
		}
		// (lot2012 brume2, BRUME 2) What the layers hold, kept with the patch (never in
		// the JSON): the living capture of the grains, the tape loop from its write head
		// on, the frozen ring oldest first. A file only while there is something.
		brume::Engine& en = surface_->engine;
		const std::string live = system::join(dir, "grainslive.wav");
		if (!en.grains.held && en.ownerOf(brume::K_GRAINS) >= 0 && g.layers[0].content && g.scanFrames > 0)
		{
			if (!patch || !liveSaved_.holdsMoving(live, g.layers[0].lr.data(), static_cast<size_t>(g.scanFrames) * 2 * sizeof(float), g.fs)) {
				const bool wrote = arbhar::writeWavFloat(live, g.layers[0].lr.data(), static_cast<size_t>(g.scanFrames), 2, g.fs, 5.f);
				ok = wrote && ok;
				if (patch)
					liveSaved_.wroteMoving(live, wrote);
			}
		}
		else
			system::remove(live);
		auto ring = [&](int which, const std::string& path, bool keepIt, const std::vector<float>& buf, int len, int w, float fs) {
			if (!keepIt || len <= 0 || buf.size() < static_cast<size_t>(len) * 2) {
				system::remove(path);
				return;
			}
			// (corrlis) The loop is the same wherever its write head is.
			if (patch && ringSaved_[which].holdsMoving(path, buf.data(), static_cast<size_t>(len) * 2 * sizeof(float), which ? fs + w / 1e7 : fs))
				return;
			std::vector<float> lr(static_cast<size_t>(len) * 2);
			for (int k = 0; k < len; k++) {
				const size_t i = static_cast<size_t>((w + k) % len) * 2;
				lr[2 * k] = buf[i];
				lr[2 * k + 1] = buf[i + 1];
			}
			const bool wrote = arbhar::writeWavFloat(path, lr.data(), static_cast<size_t>(len), 2, fs, 5.f);
			ok = wrote && ok;
			if (patch)
				ringSaved_[which].wroteMoving(path, wrote);
		};
		ring(0, system::join(dir, "tape.wav"), en.ownerOf(brume::K_TAPE) >= 0 && en.tape.loop.level > 1e-3f, en.tape.loop.buf, en.tape.loop.len, en.tape.loop.w, en.tape.loop.sr);
		ring(1, system::join(dir, "freeze.wav"), en.freeze.held, en.freeze.ring, en.freeze.frames, en.freeze.w, en.freeze.sr);
		return ok;
	}
	void onReset() override {
		Instrument::onReset();
		freshSurface(true);  // (2026-11-04) Initialize = the empty BRUME, as a new one
		// The jacks: nothing assigned (the amounts: Rack resets them).
		for (int i = 0; i < core::kModIns; i++) {
			surface_->mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
			syncedAmt_[i] = surface_->mod.a.amount[i];
		}
	}
	/// A new surface at the same address (the panel's jacks keep their pointer
	/// to its MOD jacks, core::ModIn), AUTO STORE on as for a new BRUME, and
	/// the params set from it. `empty`: the empty BRUME (2026-11-04); else
	/// the start of before (Aube's sound, its notes off, the factory
	/// atmospheres in the scenes), what an old patch is read over.
	void freshSurface(bool empty) {
		pushbrume::Surface* fresh = surface_.get();
		fresh->~Surface();
		new (fresh) pushbrume::Surface;
		fresh->setSampleRate(APP->engine->getSampleRate());
		fresh->engine.autoStore = true;  // AUTO STORE: on for a new BRUME
		fresh->genSet.pool = true;  // (ultime) GEN: every engine
		fresh->genSet.target = brume::gen::TG_NOTES;  // (r1) Target NOTES (an old patch's text says ALL by its absence)
		if (friche_) {  // (v2 FRICHE) a new surface is a BRUME: FRICHE again
			fresh->friche = true;
			fresh->genSet.style = brume::gen::ST_FRICHE0;
		}
		if (empty) {
			if (friche_)
				fresh->setFriche();
			else
				fresh->startEmpty();
			fresh->engine.fin = brume::Engine::Fin::fresh();  // (FINAL) Initialize: a new BRUME's floor
		}
		for (int i = 0; i < brume::kParamCount; i++) {
			params[PANEL_PARAM + i].setValue(surface_->engine.knob[i]);
			synced_[i] = surface_->engine.knob[i];
		}
		for (int x = 0; x < brume::X_COUNT; x++) {
			params[EXTRA_PARAM + x].setValue(surface_->engine.ext[x]);
			syncedExtra_[x] = surface_->engine.ext[x];
		}
		for (int m = 0; m < brume::kLayers * brume::kMacros; m++) {
			float v = surface_->macroValue(m / brume::kMacros, m % brume::kMacros);
			params[MACRO_PARAM + m].setValue(v);
			syncedMacro_[m] = v;
		}
	}

	// --- the patch -------------------------------------------------------------------------
	// The params are Rack's. The rest is one text field written by the surface
	// (PushBrume.hpp, save() / load(), version 1: tested there): the native
	// panels of every engine of every column, the notes held, the eight scenes,
	// the page, the selected layer, Absorb, the solos; and (2026-11-02) the
	// pedal, the voyage where it is and a morph on its way, so that a patch
	// saved with the voyage on no longer restarts it over its own knobs. The audio
	// the grains, the tape loop and the freeze hold: WAV files beside the patch
	// (onSave; lot2012 brume2), never in this JSON.
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "voice", voiceToJson());
		std::string text;
		surface_->save(text);
		json_object_set_new(rootJ, "state", json_stringn(text.c_str(), text.size()));
		// The insert (core/Insert.hpp), by key: now and in each atmosphere.
		char insText[core::kInsertTextMax];
		surface_->engine.ins.s.write(insText, sizeof(insText));
		json_object_set_new(rootJ, "insert", json_string(insText));
		json_t* sceneIns = json_array();
		for (int i = 0; i < surface_->savedAtmos(); i++) {  // (patterns32) a light patch
			surface_->engine.scene[i].ins.write(insText, sizeof(insText));
			json_array_append_new(sceneIns, json_string(insText));
		}
		json_object_set_new(rootJ, "sceneInserts", sceneIns);
		// (2026-11-03) The layers' inserts, now and in each atmosphere; AUTO STORE.
		json_t* layerIns = json_array();
		for (int l = 0; l < brume::kLayers; l++) {
			surface_->engine.layerIns[l].s.write(insText, sizeof(insText));
			json_array_append_new(layerIns, json_string(insText));
		}
		json_object_set_new(rootJ, "layerInserts", layerIns);
		json_t* sceneLayerIns = json_array();
		for (int i = 0; i < surface_->savedAtmos(); i++) {  // (patterns32)
			json_t* one = json_array();
			for (int l = 0; l < brume::kLayers; l++) {
				surface_->engine.scene[i].layerIns[l].write(insText, sizeof(insText));
				json_array_append_new(one, json_string(insText));
			}
			json_array_append_new(sceneLayerIns, one);
		}
		json_object_set_new(rootJ, "sceneLayerInserts", sceneLayerIns);
		json_object_set_new(rootJ, "autoStore", json_boolean(surface_->engine.autoStore));
		{  // (2026-11-05) FX 6/6 SEND/DUCK: SEND A x8, SEND B x8, the duck's source, attack, hold, curve
			const brume::Engine::CoreFx& f = surface_->engine.coreFx;
			json_t* a = json_array();
			for (int l = 0; l < brume::kLayers; l++)
				json_array_append_new(a, json_real(f.sendA[l]));
			for (int l = 0; l < brume::kLayers; l++)
				json_array_append_new(a, json_real(f.sendB[l]));
			for (float v : {f.duckSource, f.duckAttack, f.duckHold, f.duckCurve})
				json_array_append_new(a, json_real(v));
			for (int l = 0; l < brume::kLayers; l++)  // (v1 coherence) then SEND C x8, SEND D x8 (absent: 0)
				json_array_append_new(a, json_real(f.sendC[l]));
			for (int l = 0; l < brume::kLayers; l++)
				json_array_append_new(a, json_real(f.sendD[l]));
			json_object_set_new(rootJ, "coreFx", a);
		}
		{  // (2026-11-05, son) +ESPACE 3/3 DETAIL: Rv Pre, Rv Tone, Rv Diff, Ec Sync, Ec Width
			const brume::Engine::SpaceDetail& d = surface_->engine.detail;
			json_t* det = json_array();
			for (float v : {d.rvPre, d.rvTone, d.rvDiff, static_cast<float>(d.ecSync), d.ecWidth})
				json_array_append_new(det, json_real(v));
			json_object_set_new(rootJ, "spaceDetail", det);
		}
		{  // (FINAL) The floor, RACK NRG, the modulators on the tempo; absent (a patch of before): as before
			const brume::Engine::Fin& f = surface_->engine.fin;
			json_t* fj = json_object();
			json_object_set_new(fj, "lowCut", json_real(f.lowCut));
			json_object_set_new(fj, "bassMono", json_real(f.bassMono));
			json_object_set_new(fj, "verbCut", json_real(f.verbCut));
			json_object_set_new(fj, "limitHold", json_boolean(f.limitHold));
			json_object_set_new(fj, "fastTone", json_boolean(f.fastTone));
			json_object_set_new(fj, "voiceComp", json_boolean(f.voiceComp));  // (v6) absent: off (a patch of before)
			json_object_set_new(fj, "kindNotes", json_boolean(f.kindNotes));  // (corr3) absent: off
			json_object_set_new(fj, "life", json_boolean(f.life));  // (lot 27) absent: off
			json_object_set_new(fj, "rackNrg", json_integer(f.rackNrg));
			json_object_set_new(fj, "defaults2611", json_true());  // (2026-11-17, fix) saved after the new default (RACK NRG SOFT)
			json_object_set_new(fj, "lowCut30", json_true());      // (2026-11-18, fix2) saved after LOW CUT 30 Hz
			json_t* ms = json_array();
			for (int m = 0; m < brume::kMods; m++)
				json_array_append_new(ms, json_integer(f.modSync[m]));
			json_object_set_new(fj, "modSync", ms);
			json_object_set_new(rootJ, "final", fj);
		}
		// (2026-11-05) The atmospheres as stored by hand, where AUTO STORE wrote
		// over them since (Select + scene takes them back); absent = none.
		if (surface_->engine.handKept) {
			json_t* hand = json_array();
			for (int i = 0; i < surface_->savedAtmos(); i++) {  // (patterns32)
				if (!((surface_->engine.handKept >> i) & 1u)) {
					json_array_append_new(hand, json_null());
					continue;
				}
				const brume::Atmos& a = surface_->engine.hand[i];
				json_t* one = json_object();
				json_object_set_new(one, "atmos", json_string(pushbrume::Surface::atmosText(a).c_str()));
				a.ins.write(insText, sizeof(insText));
				json_object_set_new(one, "insert", json_string(insText));
				json_t* lins = json_array();
				for (int l = 0; l < brume::kLayers; l++) {
					a.layerIns[l].write(insText, sizeof(insText));
					json_array_append_new(lins, json_string(insText));
				}
				json_object_set_new(one, "layerInserts", lins);
				json_array_append_new(hand, one);
			}
			json_object_set_new(rootJ, "handScenes", hand);
		}
		// (2026-11-04) The chain of the atmospheres (core/SceneChain.hpp), when one chains.
		char chainText[core::kChainTextMax];
		surface_->chainSave(chainText, sizeof(chainText));
		if (chainText[0])
			json_object_set_new(rootJ, "sceneChain", json_string(chainText));
		// The assignable jacks, by the key of their target (core/ModIn.hpp):
		// absent = nothing assigned (a patch of before).
		const core::ModTable& mt = pushbrume::modTable();
		const core::ModIn& m = surface_->mod;
		json_t* modIn = json_array();
		for (int i = 0; i < core::kModIns; i++) {
			json_t* e = json_object();
			const char* key = m.targetKey(i, mt);
			json_object_set_new(e, "target", key[0] ? json_string(key) : json_null());
			json_object_set_new(e, "amount", json_real(m.a.amount[i]));
			json_array_append_new(modIn, e);
		}
		json_object_set_new(rootJ, "modIn", modIn);
		json_t* cvOut = json_array();
		for (int o = 0; o < core::kCvOuts; o++) {
			json_t* e = json_object();
			const char* key = m.sourceKey(o, mt);
			json_object_set_new(e, "source", key[0] ? json_string(key) : json_null());
			json_array_append_new(cvOut, e);
		}
		json_object_set_new(rootJ, "cvOut", cvOut);
		facade::modRoutesToJson(rootJ, m, mt);  // (2026-11-05) MOD by gesture
		// The LIVE page (core/Live.hpp), by key: the player's layout.
		json_object_set_new(rootJ, "live", facade::liveToJson(surface_->liveSet, mt));
		// The editor of the panel: follow the Push, the tab and layer shown
		// (absent in a patch of before: the panel's first tab, not following).
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(surface_->editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(surface_->editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(surface_->editor.panelElement.load()));
		json_object_set_new(rootJ, "editor", ed);
		{  // (corrlis) the level of a GEN still sought; absent: none
			const std::string level = surface_->levelSave();
			if (!level.empty())
				json_object_set_new(rootJ, "genLevel", json_string(level.c_str()));
		}
		return rootJ;
	}
	// (2026-11-04) A new BRUME starts empty; a patch, a preset, a duplicate are
	// read over the start of before (Aube's sound, its notes off, the factory
	// atmospheres in the scenes, the params set from it), so that a patch
	// saved before loads exactly as it was saved, whatever fields or params it
	// lacks.
	void fromJson(json_t* rootJ) override {
		// (corr flux F1, analyse finale V2) A set put in place (under Rack's engine
		// lock: the audio waits) with a text of today: read over the BRUME that
		// plays (1-2 ms), not a new one built first (300-450 ms of silence, the
		// drone from zero). Every field of the text is read (test_corr_flux_brume_land:
		// the same as a new BRUME given the text); a patch, a preset, a text of
		// before: a new surface under it, as before.
		if (!(livesets::landing() && landsOverJson(rootJ)))
			freshSurface(false);
		Instrument::fromJson(rootJ);
	}
	bool landsOverJson(json_t* rootJ) const {
		json_t* data = json_object_get(rootJ, "data");
		json_t* st = data ? json_object_get(data, "state") : nullptr;
		return json_is_string(st) && livesets::landsOver(json_string_value(st), "brume 3") && surface_->friche == friche_;
	}
	void dataFromJson(json_t* rootJ) override {
		voiceFromJson(rootJ);
		// The params came with the patch already (Rack sets them before this).
		brume::Engine& en = surface_->engine;
		for (int i = 0; i < brume::kParamCount; i++) {
			en.knob[i] = params[PANEL_PARAM + i].getValue();
			synced_[i] = en.knob[i];
		}
		for (int x = 0; x < brume::X_COUNT; x++) {
			en.ext[x] = params[EXTRA_PARAM + x].getValue();
			syncedExtra_[x] = en.ext[x];
		}
		json_t* stateJ = json_object_get(rootJ, "state");
		if (!stateJ || !surface_->load(json_string_value(stateJ))) {
			en.morph.active = false;  // no morph of before goes on over this patch
			en.morph.insPending = false;
		}
		// The insert: a patch from before it has none, nor its atmospheres.
		json_t* insJ = json_object_get(rootJ, "insert");
		en.ins.s.read(json_is_string(insJ) ? json_string_value(insJ) : "");
		json_t* sceneInsJ = json_object_get(rootJ, "sceneInserts");
		for (int i = 0; i < brume::kScenes; i++) {
			json_t* v = sceneInsJ ? json_array_get(sceneInsJ, i) : nullptr;
			en.scene[i].ins.read(json_is_string(v) ? json_string_value(v) : "");
		}
		// (2026-11-03) The layers' inserts: a patch from before them has none,
		// nor its atmospheres. AUTO STORE: absent (a patch of before) = off, so
		// that its atmospheres play as they were saved.
		{  // (2026-11-05) SEND/DUCK; absent (a patch of before): nothing sent, the duck of before
			brume::Engine::CoreFx f;
			json_t* a = json_object_get(rootJ, "coreFx");
			float* dst[4 * brume::kLayers + 4];
			for (int l = 0; l < brume::kLayers; l++) {
				dst[l] = &f.sendA[l];
				dst[brume::kLayers + l] = &f.sendB[l];
				dst[2 * brume::kLayers + 4 + l] = &f.sendC[l];  // (v1 coherence)
				dst[3 * brume::kLayers + 4 + l] = &f.sendD[l];
			}
			dst[2 * brume::kLayers] = &f.duckSource;
			dst[2 * brume::kLayers + 1] = &f.duckAttack;
			dst[2 * brume::kLayers + 2] = &f.duckHold;
			dst[2 * brume::kLayers + 3] = &f.duckCurve;
			for (int i = 0; i < 4 * brume::kLayers + 4; i++) {
				json_t* v = a ? json_array_get(a, i) : nullptr;
				if (v && json_is_number(v))
					*dst[i] = clamp(static_cast<float>(json_number_value(v)), 0.f, 1.f);
			}
			f.duckSource = 0.f;  // KICK, the only source here
			en.coreFx = f;
		}
		json_t* layerInsJ = json_object_get(rootJ, "layerInserts");
		for (int l = 0; l < brume::kLayers; l++) {
			json_t* v = layerInsJ ? json_array_get(layerInsJ, l) : nullptr;
			en.layerIns[l].s.read(json_is_string(v) ? json_string_value(v) : "");
		}
		en.morphFromHere();  // (corrlis) a morph saved on its way: what it brings holds the hand's changes already
		json_t* sceneLayerInsJ = json_object_get(rootJ, "sceneLayerInserts");
		for (int i = 0; i < brume::kScenes; i++) {
			json_t* one = sceneLayerInsJ ? json_array_get(sceneLayerInsJ, i) : nullptr;
			for (int l = 0; l < brume::kLayers; l++) {
				json_t* v = one ? json_array_get(one, l) : nullptr;
				en.scene[i].layerIns[l].read(json_is_string(v) ? json_string_value(v) : "");
			}
		}
		en.autoStore = json_is_true(json_object_get(rootJ, "autoStore"));
		// (2026-11-05, son) The detail of the space; absent (a patch of before): at rest, the sound of before.
		en.detail = brume::Engine::SpaceDetail();
		if (json_t* det = json_object_get(rootJ, "spaceDetail")) {
			auto at = [&](int i, float def, float lo, float hi) {
				json_t* v = json_array_get(det, i);
				return v ? math::clamp(static_cast<float>(json_number_value(v)), lo, hi) : def;
			};
			en.detail.rvPre = at(0, brume::kRvPreRest, 0.f, 1.f);
			en.detail.rvTone = at(1, brume::kRvToneRest, 0.f, 1.f);
			en.detail.rvDiff = at(2, brume::kRvDiffRest, 0.f, 1.f);
			en.detail.ecSync = static_cast<int>(std::lround(at(3, 0.f, 0.f, brume::kEcSyncSteps - 1.f)));
			en.detail.ecWidth = at(4, 0.f, 0.f, 1.f);
		}
		// (FINAL) The floor: absent (a patch of before) = off, RACK NRG on the breath, the modulators free.
		en.fin = brume::Engine::Fin();
		if (json_t* fj = json_object_get(rootJ, "final")) {
			auto num = [&](const char* key, float lo, float hi) {
				json_t* v = json_object_get(fj, key);
				return v && json_is_number(v) ? math::clamp(static_cast<float>(json_number_value(v)), lo, hi) : 0.f;
			};
			en.fin.lowCut = num("lowCut", 0.f, 1.f);
			en.fin.bassMono = num("bassMono", 0.f, 1.f);
			en.fin.verbCut = num("verbCut", 0.f, 1.f);
			en.fin.limitHold = json_is_true(json_object_get(fj, "limitHold"));
			en.fin.fastTone = json_is_true(json_object_get(fj, "fastTone"));
			en.fin.voiceComp = json_is_true(json_object_get(fj, "voiceComp"));  // (v6)
			en.fin.kindNotes = json_is_true(json_object_get(fj, "kindNotes"));  // (corr3)
			en.fin.life = json_is_true(json_object_get(fj, "life"));  // (lot 27)
			en.fin.rackNrg = static_cast<int>(num("rackNrg", 0.f, brume::kRackNrgModes - 1.f));
			// (2026-11-17, fix) A patch saved before the new default: the OFF it
			// had was the default of then; it takes the SOFT of now.
			if (!json_is_true(json_object_get(fj, "defaults2611")) && en.fin.rackNrg == 0)
				en.fin.rackNrg = brume::kRackNrgSoft;
			// (2026-11-18, fix2) A patch saved with the 80 Hz default of before
			// takes the 30 Hz of now (the owner plays on his patch).
			if (!json_is_true(json_object_get(fj, "lowCut30")) && std::fabs(en.fin.lowCut - brume::kLowCutOld) < 0.002f)
				en.fin.lowCut = brume::kLowCutFresh;
			json_t* ms = json_object_get(fj, "modSync");
			for (int m = 0; m < brume::kMods; m++) {
				json_t* v = ms ? json_array_get(ms, m) : nullptr;
				en.fin.modSync[m] = v && json_is_integer(v) ? math::clamp(static_cast<int>(json_integer_value(v)), 0, brume::kModSyncSteps - 1) : 0;
			}
		}
		// (2026-11-17, fix) A factory atmosphere of the patch whose levels were
		// never touched takes the levels of now (brume::factory::kLevelTrimDb),
		// and so do the knobs if it is the one that plays.
		for (int i = 0; i < brume::kScenes; i++)
			if (en.scene[i].used)
				brume::factory::retrimLevels(en.scene[i].param, en.scene[i].name);
		if (en.current >= 0 && en.current < brume::kScenes && en.scene[en.current].used
		    && brume::factory::retrimLevels(en.knob, en.scene[en.current].name))
			for (int l = 0; l < brume::kLayers; l++) {
				int id = brume::pA(l, brume::A_LEVEL);
				params[PANEL_PARAM + id].setValue(en.knob[id]);
				synced_[id] = en.knob[id];
			}
		// (2026-11-05) The atmospheres as stored by hand (absent, a patch of
		// before: none kept, Select + scene recalls the atmosphere as it is).
		en.handKept = 0;
		if (json_t* hand = json_object_get(rootJ, "handScenes"))
			for (int i = 0; i < brume::kScenes && i < static_cast<int>(json_array_size(hand)); i++) {
				json_t* one = json_array_get(hand, i);
				json_t* at = json_object_get(one, "atmos");
				if (!json_is_object(one) || !json_is_string(at))
					continue;
				brume::Atmos& a = en.hand[i];
				a = en.scene[i];
				if (!pushbrume::Surface::atmosFromText(json_string_value(at), a))
					continue;
				json_t* ins = json_object_get(one, "insert");
				a.ins.read(json_is_string(ins) ? json_string_value(ins) : "");
				json_t* lins = json_object_get(one, "layerInserts");
				for (int l = 0; l < brume::kLayers; l++) {
					json_t* v = lins ? json_array_get(lins, l) : nullptr;
					a.layerIns[l].read(json_is_string(v) ? json_string_value(v) : "");
				}
				en.handKept = en.handKept | (1u << i);
			}
		// (2026-11-04) The chain: absent (a patch of before) = nothing chains.
		json_t* chainJ = json_object_get(rootJ, "sceneChain");
		surface_->chainLoad(json_is_string(chainJ) ? json_string_value(chainJ) : nullptr);
		// A morph saved on its way (the state above) still brings its
		// atmosphere's insert half way; load() dropped any other.
		en.ins.restart();
		for (core::Insert& li : en.layerIns)
			li.restart();
		// The macros are what the engines hold (the state above), not the params
		// a patch of before did not have.
		for (int m = 0; m < brume::kLayers * brume::kMacros; m++) {
			float v = surface_->macroValue(m / brume::kMacros, m % brume::kMacros);
			params[MACRO_PARAM + m].setValue(v);
			syncedMacro_[m] = v;
		}
		// The assignable jacks: by key; absent = nothing assigned.
		const core::ModTable& mt = pushbrume::modTable();
		core::ModIn& mi = surface_->mod;
		mi.a.clear();
		mi.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			mi.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		if (json_t* modIn = json_object_get(rootJ, "modIn"))
			for (int i = 0; i < core::kModIns && i < static_cast<int>(json_array_size(modIn)); i++) {
				json_t* e = json_array_get(modIn, i);
				json_t* key = json_object_get(e, "target");
				mi.setTargetKey(i, mt, json_is_string(key) ? json_string_value(key) : "");
				if (json_t* a = json_object_get(e, "amount")) {
					float v = math::clamp(static_cast<float>(json_number_value(a)), -1.f, 1.f);
					mi.a.amount[i] = v;
					params[MODAMT_PARAM + i].setValue(v);
				}
			}
		if (json_t* cvOut = json_object_get(rootJ, "cvOut"))
			for (int o = 0; o < core::kCvOuts && o < static_cast<int>(json_array_size(cvOut)); o++) {
				json_t* key = json_object_get(json_array_get(cvOut, o), "source");
				mi.setSourceKey(o, mt, json_is_string(key) ? json_string_value(key) : "");
			}
		facade::modRoutesFromJson(rootJ, mi, mt);  // (2026-11-05) absent: none
		for (int i = 0; i < core::kModIns; i++)
			syncedAmt_[i] = mi.a.amount[i];
		// The LIVE page: a patch from before it = every encoder its own.
		facade::liveFromJson(json_object_get(rootJ, "live"), surface_->liveSet, mt);
		json_t* ed = json_object_get(rootJ, "editor");
		core::EditorLink& el = surface_->editor;
		el.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		el.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		el.panelElement.store(ed ? math::clamp(static_cast<int>(json_integer_value(json_object_get(ed, "element"))), 0, brume::kLayers - 1) : 0);
		if (const char* level = json_string_value(json_object_get(rootJ, "genLevel")))  // (corrlis) once all is read
			surface_->levelLoad(level);
	}
	// --- (2026-11-13, ultime, socle) the rack's GEN / MUTATE / ANCHOR: Session,
	// a scene held + New (core/Instrument.hpp). What New, Shift + New and
	// Delete + New do here: its dice, its style, its Undo.
	bool rackGenHas() const override { return true; }
	// (2026-11-13, r1, socle) The rack's seed (0 = its own dice): GEN and
	// MUTATE draw from it (on the bar too: the seed waits with them).
	bool genInProgress() const override { return surface_->pendingGen(); }
	void rackGen(uint32_t seed, int style, float, const char*) override {
		readPanel();
		if (seed)
			surface_->genSeed = seed;
		// (lot 0812F, scenes) the target of the rack (waits with the GEN; ALL: its own Target)
		surface_->tgAsk = rackTarget() == core::rackgen::T_NOTES ? brume::gen::TG_NOTES : rackTarget() == core::rackgen::T_SOUND ? brume::gen::TG_SOUND : rackTarget() == core::rackgen::T_BOTH ? brume::gen::TG_ALL : -1;
		// (lot 0812C) the style of the rack, as this BRUME / FRICHE names it (its pads' order)
		const bool resting = surface_->engine.resting, wakes = surface_->wakeOnBar;  // (corr3) silent by Session: it stays so
		surface_->genPress(style >= 0 && style < brume::gen::machineStyles(friche_) ? brume::gen::styleOf(friche_, style) : -1);
		surface_->engine.resting = resting;
		surface_->wakeOnBar = wakes;
		writePanel();
	}
	// (lot 0812F, scenes) The scene held that does not play: its atmosphere
	// drawn there, not played; the target of the rack, here and there.
	bool rackIntoHas() const override { return true; }
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		readPanel();
		const int tg = rackTarget() == core::rackgen::T_NOTES ? brume::gen::TG_NOTES : rackTarget() == core::rackgen::T_SOUND ? brume::gen::TG_SOUND : rackTarget() == core::rackgen::T_BOTH ? brume::gen::TG_ALL : -1;
		const int st = style >= 0 && style < brume::gen::machineStyles(friche_) ? brume::gen::styleOf(friche_, style) : -1;
		const bool done = surface_->genInto(pattern, seed, st, tg);
		writePanel();
		if (!done)
			rackGen(seed, style, -1.f, "rack GEN");
	}
	bool rackTargetCan(int, bool) const override { return true; }
	// (lot 0812C, genrack) The style of the rack by its names, in the order of
	// its pads (BRUME 20, FRICHE 16: HRDTECHN is FRICHE's HARD).
	int rackStyleCount() const override { return brume::gen::machineStyles(friche_); }
	const char* rackStyleName(int i) const override { return brume::gen::styleName(brume::gen::styleOf(friche_, i)); }
	// (lot 1212 styles) LIBERTE: Shift + New held + encoder 8 (Instrument), used by each GEN of an atmosphere.
	bool soundInitHas() const override { return true; }  // (corrjeu, M11) INIT: Delete + Browse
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
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { surface_->genLiberty = amount; }
	void newSpent() override { surface_->genArmed = false; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	bool genPageShown() const override { return surface_->genPage(); }  // (lot1512 surface) PAS 2/5 GEN
	bool libertyFree() const override { return surface_->genSet.style == brume::gen::ST_BFREE; }  // (lot2012 retourD) FRICHE has no FREE
	void rackMutate(uint32_t seed, int, float, const char*) override {
		readPanel();
		if (seed)
			surface_->mutateSeed = seed;
		surface_->mutatePress();
		writePanel();
	}
	void rackAnchor(const char*) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readPanel();
		surface_->anchorBack();
		writePanel();
		// (lot2012 retourD) No variation (or only a wait cancelled: the next Undo would take
		// back a gesture of the hand's): idle. An anchor waiting for the bar is the rack's:
		// its Undo cancels it.
		if (surface_->pendWhat != pushbrume::Surface::PEND_ANCHOR)
			rackIdleIfNoKeep(stamp);
	}
	// (2026-11-13, r1, socle) A rack macro learnt before 13/11 on a layer's
	// ENGINE keeps the range of then, 0..8 (core/RackMacro.hpp MK_OLD_RANGE).
	float macroOldMax(int param) const override {
		for (int l = 0; l < brume::kLayers; l++)
			if (param == PANEL_PARAM + brume::pB(l, brume::B_ENGINE))
				return 8.f;
		return -1.f;
	}

	// --- (2026-11-14, r2, socle) the common sources of the routes (core/ModIn.hpp
	// ModSources: what starts ENV, VEL and RND NOTE) and the names of the sub-pages
	// while a tab is held (Instrument::subPageNames). Added by the socle at the end.
	uint8_t modNotesSeen_[brume::kLayers] = {};
	float modPitch_ = 0.f;  // (corr2 flux F2, G28) the pitch of the voice modNoteNow saw latch (volts, 0 V = C4)
	bool pitchEnvHas() const override { return true; }  // (lot1512 sounddesign) MOD:PITCH on its notes
	bool modNotePitch(float& volts) override {
		volts = modPitch_;
		return true;
	}
	/// A note starts on a layer (a pad, a note from outside).
	bool modNoteNow(float& vel) override {
		if (!surface_)
			return false;
		surface_->mod.src.velText = "1";  // (corr flux F16) said on MOD:ENV
		bool hit = false;
		for (int l = 0; l < brume::kLayers; l++) {
			uint8_t m = surface_->engine.notesOf(l);
			if (const uint8_t up = m & static_cast<uint8_t>(~modNotesSeen_[l])) {
				hit = true;
				for (int r = 0; r < brume::kRows; r++)  // (corr2 flux F2) NOTE: the pitch of the voice latched
					if ((up >> r) & 1u) {
						const float hz = surface_->engine.targetHz(l, r);
						if (hz > 1.f)
							modPitch_ = std::log2(hz / 261.6256f);
						break;
					}
			}
			modNotesSeen_[l] = m;
		}
		if (hit)
			vel = 1.f;
		return hit;
	}
	const char* subPageNames(int tab) const override {
		switch (tab) {
			case core::TAB_FILTRE:
				switch (surface_->tabs.pages[tab]) {
					case 4: return "TONE|MODEL|ENVDRV|FOLD";
					case 5: return "TONE|FILTER|MODEL|ENVDRV|FOLD";
					case 6: return "TONE|FILT 2|FILT 3|MODEL|ENVDRV|FOLD";
					default: return nullptr;
				}
			case core::TAB_AMPLI:
				switch (surface_->tabs.pages[tab]) {
					case 2: return "AMPENV|VOLUME";
					case 3: return "AMPENV|MODENV|VOLUME";
					case 4: return "AMPENV|MODENV|MOD 2|VOLUME";
					default: return nullptr;
				}
			case core::TAB_FX: return "FX|INSERT|INS 2|L INS|L INS2|SENDS|RV/EC/DK";  // (v1 coherence) SENDS A-D
			case core::TAB_PAS: return "LENGTH|GEN|ATMOS|CLIP";  // (LOT2211) LENGTH (DUREES: the only French word; six letters fit "1 LENGTH")  // (fusion4) four pages: the chain is in CLIP
			case core::TAB_PLUS: return "SPACE|DETAIL|ABSORB";  // (LOT2211) DETAIL second
			default: return nullptr;
		}
	}
	int autoSteps(int target) const override {
		if (target >= pushbrume::Surface::kAutoVirtual) {
			const int n = target - pushbrume::Surface::kAutoVirtual - pushbrume::kSurfBase;
			if (brume::isLayerShape(n)) {
				const auto& d = core::shape::kDefs[brume::shapeIndex(n)];
				return d.steps ? static_cast<int>(d.max - d.min) : 0;
			}
		}
		return Instrument::autoSteps(target);
	}
};

static_assert(static_cast<int>(Brume::PANEL_PARAM) == 0, "the ids of the params are those of brume::Params.hpp");
static_assert(static_cast<int>(Brume::NUM_PARAMS) == brume::kRackParams + core::kModIns, "one Rack param per entry of the table, the extras, the macros, the amounts");
static_assert(static_cast<int>(Brume::MODAMT_PARAM) == pushbrume::kModAmtId, "the amounts of MOD 1-4 after the macros");
static_assert(static_cast<int>(Brume::EXTRA_PARAM) == brume::kExtraBase && static_cast<int>(Brume::MACRO_PARAM) == brume::kMacroBase, "the ids of Params.hpp");

/// (v2 FRICHE) The dark, rolling drones: BRUME's module as FRICHE.
struct Friche : Brume {
	Friche() : Brume(true) {}
};

#include "../facades/BrumeFacade.hpp"

Model* modelBrume = createModel<Brume, BrumeWidget>("Brume");
Model* modelFriche = createModel<Friche, FricheWidget>("Friche");
