// Push LIANE — the polyrhythm that ties the machines of the rack together.
//
// The Rack side only: params, jacks, the links to the other machines with no
// cable, the patch JSON, the bank and the panel. The lianes, the voice, the
// pads and the encoders are in machines/liane/ (Rack-free, tested):
// Engine.hpp (the four lianes, the Subharmonicon voice, GEN and MUTATE) and
// PushLiane.hpp (the Push surface).
//
// THE LINKS (no cable). Each liane has a TARGET:
//   OWN       the voice of its own (OUT L / R, Push Core with no cable)
//   FORET     a hit on track LANE (core/LianeBus.hpp: FORET reads it)
//   ROSEE     a strike of voice LANE on the step's degree (the same bus)
//   RACINE, CANOPEE, BRUME, SPORE, FRICHE: the note link every synth reads
//             (core/NoteLink.hpp), as a Push Chords next door would play it,
//             from anywhere in the rack; its rules hold (a cable in its GATE
//             keeps the jack, a pad of its own held wins on a mono synth, a
//             second driver is refused: the pads and the display say so)
//   CV        only its jacks (GATE n, PITCH n)
// The machines are looked up four times a second by their Push name (the
// first one of each name). LIANE writes a link only while the transport runs
// (stopped, the synth is its own again, another driver may take it).
#include "../core/Sidechain.hpp"  // (corrlis) DUCK
#include "../core/GenreTables.hpp"  // (lot 0812C genre)
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/LianeBus.hpp"
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"
#include "../machines/liane/PushLiane.hpp"
#include "../machines/liane/LianeClip.hpp"  // (corrjeu) Duplicate + Clip

#include <memory>

using namespace push;

#ifdef PUSHRACK_APP
struct Liane : Instrument, core::AllScenesMachine {
	ALL_SCENES_MODULE(*surface_, readPanel(), writePanel(), param - allIndex(param))
#else
struct Liane : Instrument {
#endif
	core::DuckReport duckReport_;  // (lot22) "+M" in Core
	enum ParamId {
		ENUMS(PANEL_PARAM, liane::P_COUNT_V1),
		ENUMS(MODAMT_PARAM, core::kModIns),
		// (lot 0312) CUIVRE's params after the MOD amounts: the ids of before never move
		ENUMS(BRASS_PARAM, liane::P_COUNT_V2 - liane::P_COUNT_V1),
		// (lot 0612) ENVOIS PAR LIANE after CUIVRE's: the ids of before never move
		ENUMS(LSEND_PARAM, liane::P_COUNT_V3 - liane::P_COUNT_V2),
		// (lot2012 filtres) the filter's MODEL after them: the ids of before never move
		ENUMS(FMODEL_PARAM, liane::P_COUNT_V4 - liane::P_COUNT_V3),
		// (lot2012 liane) RATE PAR LIANE after the MODEL: the ids of before never move
		ENUMS(LRATE_PARAM, liane::P_COUNT_V5 - liane::P_COUNT_V4),
		ENUMS(DUCK_PARAM, liane::P_COUNT_V6 - liane::P_COUNT_V5),  // (corrlis) at the end too
		ENUMS(LINK_PARAM, liane::P_COUNT_V7 - liane::P_COUNT_V6),  // (lot 2512, machines) at the end too
		ENUMS(LIFE_PARAM, liane::P_COUNT - liane::P_COUNT_V7),  // (lot 27) SUSTAIN, VEL>VOL, ACCENT, PHRASE, TRIM: at the end too
		NUM_PARAMS
	};
	enum InputId { ENUMS(MOD_INPUT, core::kModIns), NUM_INPUTS };
	enum OutputId {
		OUT_L_OUTPUT,
		OUT_R_OUTPUT,
		ENUMS(GATE_OUTPUT, liane::kLanes),
		ENUMS(PITCH_OUTPUT, liane::kLanes),
		ENUMS(CVOUT_OUTPUT, core::kCvOuts),
		NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };

	std::unique_ptr<pushliane::Surface> surface_;
	float synced_[liane::P_COUNT] = {};
	float syncedAmt_[core::kModIns] = {};
	int panelCountdown_ = 0;
	int editorCountdown_ = 0;
	int scanCountdown_ = 0;
	int publishCount_ = 0;
	// The machines of the targets (looked up four times a second) and whether
	// LIANE wrote their link last sample (to let go of it once).
	core::Registry::Ref ref_[liane::TG_COUNT] = {};
	bool linked_[liane::TG_COUNT] = {};
	std::atomic<int> askAction{-1};  // the panel: a PanelAction
	int genPanelPage = 0;             // (v4 balayage) the panel: the page of GEN keys shown (UI thread only)
	std::atomic<int> askScene{-1};   // the panel: n = recall pattern n, 100 + n = store it
	std::atomic<int> askPad{-1};     // the panel: a click on a step or a name = the pad row * 8 + col, a tap

	/// The Rack param of LIANE's control `i` (liane::Param).
	/// The control a Rack param is, -1 none.
	static int allIndex(int param) {
		int i = 0;
		while (i < liane::P_COUNT && rackParam(i) != param)
			i++;
		return i < liane::P_COUNT ? i : -1;
	}
	static int rackParam(int i) {
		return i < liane::P_COUNT_V1 ? PANEL_PARAM + i
		     : i < liane::P_COUNT_V2 ? BRASS_PARAM + (i - liane::P_COUNT_V1)
		     : i < liane::P_COUNT_V3 ? LSEND_PARAM + (i - liane::P_COUNT_V2)
		     : i < liane::P_COUNT_V4 ? FMODEL_PARAM + (i - liane::P_COUNT_V3)
		     : i < liane::P_COUNT_V5 ? LRATE_PARAM + (i - liane::P_COUNT_V4)
		     : i < liane::P_COUNT_V6 ? DUCK_PARAM + (i - liane::P_COUNT_V5)
		     : i < liane::P_COUNT_V7 ? LINK_PARAM + (i - liane::P_COUNT_V6)
		                             : LIFE_PARAM + (i - liane::P_COUNT_V7);
	}

	Liane() {
		surface_ = std::make_unique<pushliane::Surface>();
		surface_->genSeed = rack::random::u32() | 1u;  // (2026-12-10) a new machine: its own dice, not the same first GEN every time
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		using namespace liane;
		for (int i = 0; i < P_COUNT; i++) {
			const ParamDef& d = param(i);
			if (d.unit == U_SWITCH && d.steps) {
				std::vector<std::string> labels;
				char buf[24];
				for (int k = 0; core::deviceStepName(d.steps, k, buf, sizeof(buf)); k++)
					labels.push_back(buf);
				configSwitch(rackParam(i), d.min, d.max, d.def, d.name, labels);
			}
			else if (stepped(i))
				configParam(rackParam(i), d.min, d.max, d.def, d.name)->snapEnabled = true;
			else if (d.unit == U_DB)
				configParam(rackParam(i), d.min, d.max, d.def, d.name, " dB");
			else if (d.unit == U_BIP)
				configParam(rackParam(i), d.min, d.max, d.def, d.name, " %", 0.f, 100.f);
			else
				configParam(rackParam(i), d.min, d.max, d.def, d.name, " %", 0.f, 100.f);
			synced_[i] = d.def;
		}
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), " %", 0.f, 100.f);
			configInput(MOD_INPUT + i, string::f("MOD %d: added to the setting chosen (right click, or MOD:CV IN on the Push)", i + 1));
			surface_->mod.a.amount[i] = syncedAmt_[i] = core::kModAmountDefault;
		}
		configOutput(OUT_L_OUTPUT, "Left (the voice of its own, OWN). Nothing here: Push Core hears it with no cable");
		configOutput(OUT_R_OUTPUT, "Right");
		for (int l = 0; l < kLanes; l++) {
			configOutput(GATE_OUTPUT + l, string::f("Liane %d gate (10 V while its note lasts)", l + 1));
			configOutput(PITCH_OUTPUT + l, string::f("Liane %d pitch (1 V/oct, 0 V = C4)", l + 1));
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click, or MOD:CV OUT on the Push)", o + 1));
		surface_->setSampleRate(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f);
		surface_->set.fresh();  // (lot 27) a new LIANE: the force heard, the draws of now (dataFromJson: a patch of before)
		surface_->drawLaw = kDrawLawLast;
		for (int i = P_COUNT_V7; i < P_COUNT; i++)
			params[rackParam(i)].setValue(synced_[i] = surface_->set.v[i]);
	}
	~Liane() override { dropLinks(); }
	void onRemove(const RemoveEvent& e) override {
		dropLinks();
		Instrument::onRemove(e);
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Instrument::onSampleRateChange(e);
		surface_->setSampleRate(e.sampleRate);
	}

	// --- Instrument -----------------------------------------------------------------------
	const char* pushName() const override { return "Liane"; }
	PushColor pushColor() const override { return PushColor::Lime; }
	ButtonColor slotColor() const override { return ButtonColor::Green; }
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override { return t.ref >= 0 && t.ref < liane::P_COUNT ? rackParam(t.ref) : -1; }
#endif
	int autoTarget(int encoder) const override {
		int id = surface_->encoderParam(encoder);
		return id >= 0 && id < liane::P_COUNT ? rackParam(id) : -1;  // (lot 0712) LIVE on the insert: no param
	}
	float* tempCell(int t) override {  // (corrjeu) TEMP
		for (int i = 0; i < liane::P_COUNT; i++)
			if (rackParam(i) == t)
				return &surface_->set.v[i];
		return nullptr;
	}
	// (corrmod) The insert's settings (no Rack param) for the macros, the XL, the lanes.
	const core::ModTable* refTable() const override { return &pushliane::modTable(); }
	int modRefUnder(int encoder) const override { return surface_->modRef(encoder); }
	int refUnder(int encoder) const override {
		const int ref = surface_->modRef(encoder);
		return ref >= liane::P_COUNT ? ref : -1;
	}
	bool refGet(int ref, float& v) const override { return surface_->refGet(ref, v); }
	void refSet(int ref, float v) override { surface_->refSet(ref, v); }
	core::ChainLink* chainLinks(int& n) override {
		n = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return surface_->sceneChain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return core::chainAnyDue(surface_->sceneChain);
	}
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	int ownDevicePages() const override { return 1 + pushliane::kTabs.total(); }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override { surface_->devicePage(page); }
	const core::TabSet* deviceTabs() const override { return &pushliane::kTabs; }
	const char* subPageNames(int tab) const override { return tab == core::TAB_AMPLI ? "AMPENV|FLTBRS" : nullptr; }  // (lot 7)
	int sendDuckPage() const override { return pushliane::kTabs.page(core::TAB_FX, pushliane::kFxSendDuck); }  // (corrlis)
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_->legend(l, shiftLayer);
		return !l.empty();
	}
#ifdef PUSHRACK_APP
	bool appEmptyPlays() const override { return false; }
	void appSceneBlank(int scene) override { surface_->blankScene(scene); }
#endif
	int patternCount() const override { return liane::kScenes; }
	int currentPattern() const override { return surface_->sceneNow; }
	int queuedPattern() const override { return surface_->queued; }
	uint32_t usedPatterns() const override { return surface_->usedScenes(); }
	void selectPattern(int pattern) override { surface_->askScene(pattern, false); }
	void launchPattern(int pattern) override { surface_->askScene(pattern, true); }
	// (lot1512 surface) The rack crossfader (core/RackXfade.hpp): the controls
	// that play slide to those of its pattern in rack scene B.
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
	int browseCount() const override { return surface_->browseCount(); }
	int browseCurrent() const override { return surface_->browseCurrent(); }
	const char* browseWhat() const override { return "LIANES"; }
	void browseItem(int index, char* idBuf, size_t idSize, char* name, size_t nameSize) const override {
		surface_->browseItem(index, idBuf, idSize, name, nameSize);
	}
	void browsePageName(int page, char* out, size_t size) const override { surface_->browsePageName(page, out, size); }
	// (lot 0812C genre) The styles of GEN Browse lists, by their genre (a GEN
	// in that style); the scenes have none. GEN's style follows.
	uint32_t browseGenres(int index) const override {
		return index >= 0 && index < liane::GS_COUNT ? core::genreOfNamed(liane::kGenNames[index]) : 0u;
	}
	int browseGenreOfGen() const override { return core::genreFirst(core::genreOfNamed(liane::kGenNames[surface_->genStyle])); }
	void browseGenrePick(int g) override {
		const int st = core::genreStyleForMaskNamed(g, liane::GS_COUNT, surface_->genStyle, [](int k) { return core::genreOfNamed(liane::kGenNames[k]); }, [](int k) { return liane::kGenNames[k]; });
		if (st < 0 || st == surface_->genStyle)
			return;
		surface_->genStyle = st;
		surface_->guide.say("GEN style: %s", liane::kGenNames[st]);
	}
	void browseLoad(int index) override {
		readPanel();
		surface_->browseLoad(index);
		writePanel();
	}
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
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }
	// (corr flux F10, analyse finale G41) VEL, ENV, RND NOTE of the routes (and
	// "LIA ENV" seen by the others): a hit of the liane chosen, at its velocity.
	uint16_t modSerialSeen_ = 0;
	/// (corr2 rythme, R1) Core's musical mute: no new note of its own while notesOff.
	bool notesOffHonored() const override { return true; }
	bool pitchEnvHas() const override { return true; }  // (lot1512 sounddesign) MOD:PITCH on its notes
	bool modNoteNow(float& vel) override {
		if (!surface_)
			return false;
		const pushliane::LaneOut& o = surface_->lane[surface_->sel < 0 ? 0 : (surface_->sel >= pushliane::kLanes ? pushliane::kLanes - 1 : surface_->sel)];
		bool hit = o.serial != modSerialSeen_;
		modSerialSeen_ = o.serial;
		if (hit) {
			vel = o.vel;
			modPitch_ = o.volts;  // (corr flux F17) NOTE
		}
		return hit;
	}
	float modPitch_ = 0.f;
	bool modNotePitch(float& volts) override {
		volts = modPitch_;
		return true;
	}
	void liveTurn(int slot, int delta, bool fine) override {
		readPanel();
		surface_->liveEncoder(slot, delta, fine);
		writePanel();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}
	// FREEZE: the voice of its own on the tape; the lianes keep playing the others.
	bool freezeHas() const override { return true; }
	int64_t freezeLoopTicks() const override {
		int reset = static_cast<int>(std::lround(surface_->set.v[liane::P_RESET]));
		int bars = reset > 0 ? reset : 4;
		bars = bars > core::MachineFreeze::kMaxBars ? core::MachineFreeze::kMaxBars : bars;
		return static_cast<int64_t>(bars) * core::meter::ticksPerBar();  // (lot2012 mesure2b) bars of the meter
	}
	/// (lot0212) A route of MOD on the routes' LFO: its cycle on the tempo.
	void freezeMods(core::FreezeMods& m) const override { surface_->mod.freezeRouteLfo(surface_->routeLfo, m); }
	void onRackEnergy(float offset) override { surface_->rackEnergy(offset); }
	// (lot 1212 styles) The rack's GEN (Session: a scene held + New) in the
	// style of the rack's genre, by LIANE's names (it had no hook: a rack GEN
	// left it as it was); and LIBERTE (Shift + New held + encoder 8).
	bool rackGenHas() const override { return true; }
	const char* rateAbsent() const override { return "MACHINE page, encoder 2"; }  // (corrjeu) Double held + 1-4 = DIRECTION
	bool playDirHas() const override { return true; }  // (corrjeu) DIRECTION: each liane reads its own LEN so
	// (corrjeu) Duplicate + Clip: the liane chosen, in and out (liane/LianeClip.hpp).
	bool stepsHas() const override { return true; }
	core::StepTarget stepsTarget() const override { return pushliane::clipTarget(*surface_); }
	bool stepsCopy(core::StepClip& out, char* why, size_t whySize) override { return pushliane::clipCopy(*surface_, out, why, whySize); }
	bool stepsPaste(const core::StepClip& in, char*, size_t) override {
		readPanel();
		const bool done = pushliane::clipPaste(*surface_, in);
		writePanel();
		return done;
	}
	// (souris) Copy, Paste, Double, Clear pattern, or the liane alone (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN | core::PC_TRACK; }
	int patternTrack() const override { return surface_->sel; }
	void patternTrackName(int t, char* out, size_t size) const override { std::snprintf(out, size, "liane %d", t + 1); }
	int patternCopied(bool track) const override {
		return track ? core::patternBoard<pushliane::LaneWhole>().steps() : core::patternBoard<pushliane::PatternWhole>().steps();
	}
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override {
		readPanel();
		const int did = pushliane::patternDo(*surface_, a, said, size);
		writePanel();
		return did;
	}
	bool genInProgress() const override { return surface_->genBar.waiting(); }
	void rackGen(uint32_t seed, int style, float amount, const char* label) override {
		(void) amount;
		(void) label;
		readPanel();
		if (seed)
			surface_->genSeed = seed;
		const int own = surface_->genStyle >= 0 ? surface_->genStyle : liane::GS_POLY;
		surface_->genAsk(style >= 0 && style < liane::GS_COUNT ? style : own);  // (corr3) on the bar line while it runs, as New
		writePanel();
	}
	void rackMutate(uint32_t seed, int kind, float amount, const char* label) override {
		(void) kind;
		(void) amount;
		(void) label;
		readPanel();
		if (seed)
			surface_->genSeed = seed;
		surface_->mutateAsk();
		writePanel();
	}
	void rackAnchor(const char* label) override {
		const uint32_t stamp = undoStamp();
		(void) label;
		readPanel();
		surface_->anchorPress();
		rackIdleIfNoKeep(stamp);  // no anchor: idle (the rack's Undo leaves it)
		writePanel();
	}
	bool rackIntoHas() const override { return true; }
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		const uint32_t stamp = undoStamp();
		readPanel();
		surface_->genInto(pattern, seed, style);
		rackIdleIfNoKeep(stamp);
	}
	int rackStyleCount() const override { return liane::GS_COUNT; }
	const char* rackStyleName(int i) const override { return liane::kGenNames[i]; }
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { surface_->genLiberty = amount; }
	void newSpent() override { surface_->newUsed = true; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	bool libertyFree() const override { return surface_->genStyle == liane::GS_FREE; }  // (lot2012 retourA)

	// The bank of its own (User): the controls, in <Rack user folder>/PushRack/user/Liane/.
	const char* userFolder() const override { return "Liane"; }
	void userCapture() override {
		readPanel();
		surface_->userCapture();
	}
	json_t* userEncode() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Liane"));
		json_object_set_new(rootJ, "version", json_integer(1));
		json_object_set_new(rootJ, "name", json_string(surface_->userName));
		json_t* v = json_object();
		for (int i = 0; i < liane::P_COUNT; i++) {
			char key[32];
			liane::controlKey(i, key, sizeof(key));
			json_object_set_new(v, key, json_real(surface_->userSnap.v[i]));
		}
		json_object_set_new(rootJ, "values", v);
		char ins[core::kInsertTextMax];  // (lot 0612) the insert is sound: in the bank
		surface_->userSnapIns.write(ins, sizeof(ins));
		json_object_set_new(rootJ, "insert", json_string(ins));
		std::string lk;  // (lot 0712) the locks of the steps, written only if there are some
		pushliane::Surface::locksWrite(surface_->userSnapLocks, lk);
		if (!lk.empty())
			json_object_set_new(rootJ, "locks", json_string(lk.c_str()));
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* v = json_object_get(rootJ, "values");
		if (!machine || std::string(json_string_value(machine) ? json_string_value(machine) : "") != "Liane" || !json_is_object(v))
			return false;
		for (int i = 0; i < liane::P_COUNT; i++) {
			char key[32];
			liane::controlKey(i, key, sizeof(key));
			json_t* x = json_object_get(v, key);
			surface_->userIn.v[i] = x ? liane::clampParam(i, static_cast<float>(json_number_value(x))) : liane::param(i).def;
		}
		json_t* ins = json_object_get(rootJ, "insert");  // (lot 0612) an entry from before the insert: none
		surface_->userInIns.read(json_is_string(ins) ? json_string_value(ins) : "");
		json_t* lk = json_object_get(rootJ, "locks");  // (lot 0712) an entry from before the locks: none
		pushliane::Surface::locksRead(json_is_string(lk) ? json_string_value(lk) : "", surface_->userInLocks);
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

	// --- the panel, both ways --------------------------------------------------------------
	void readPanel() {
		pushliane::Surface& s = *surface_;
		for (int i = 0; i < core::kModIns; i++) {
			float p = params[MODAMT_PARAM + i].getValue();
			if (p != syncedAmt_[i])
				s.mod.a.amount[i] = syncedAmt_[i] = p;
		}
		for (int i = 0; i < liane::P_COUNT; i++) {
			float p = params[rackParam(i)].getValue();
			if (p != synced_[i]) {
				s.set.v[i] = liane::clampParam(i, p);
				synced_[i] = p;
			}
		}
	}
	void writePanel() {
		pushliane::Surface& s = *surface_;
		for (int i = 0; i < core::kModIns; i++)
			if (s.mod.a.amount[i] != syncedAmt_[i]) {
				params[MODAMT_PARAM + i].setValue(s.mod.a.amount[i]);
				syncedAmt_[i] = s.mod.a.amount[i];
			}
		for (int i = 0; i < liane::P_COUNT; i++)
			if (s.set.v[i] != synced_[i]) {
				params[rackParam(i)].setValue(s.set.v[i]);
				synced_[i] = s.set.v[i];
			}
		s.dirty = false;
	}
	void onFocusChanged(bool f) override {
		if (!f)
			surface_->releaseAll();
	}
	// (corrlis) RECORD: the loop of Core keeps what the pads change on the lianes (the steps, LENGTH, DIV,
	// SHIFT, the mutes, the targets), as values: played back on the same liane whatever is chosen, with no Undo
	// entry. The pads themselves are not played back (a tap is a toggle).
	static constexpr int kRecKinds[6] = {liane::LP_DIV, liane::LP_SHIFT, liane::LP_LEN, liane::LP_MUTE, liane::LP_TARGET, liane::LP_BITS};
	core::RecordMode recordMode() const override { return core::RecordMode::Loop; }
	bool loopPad(int, int) const override { return play_.recArmed || play_.recording; }  // CAPTURE has nothing to keep
	void onLoopEvent(const PushEvent&) override {}
	void onLoopAux(int pad, int value) override {
		readPanel();
		const int kind = pad / liane::kLanes, l = pad % liane::kLanes, x = value - 1;
		if (kind < 5)
			surface_->setValue(liane::laneParam(l, kRecKinds[kind]), static_cast<float>(x));
		else if (pad >= 20 && pad < 20 + liane::kLanes * liane::kSteps) {
			const int id = liane::laneParam((pad - 20) / liane::kSteps, liane::LP_BITS), bit = 1 << (pad - 20) % liane::kSteps;
			const int was = static_cast<int>(surface_->set.v[id]);
			surface_->setValue(id, static_cast<float>(x ? was | bit : was & ~bit));
		}
		writePanel();
	}
	void recordLanes(const float (&was)[liane::kLanes][6]) {
		for (int l = 0; l < liane::kLanes; l++)
			for (int k = 0; k < 6; k++) {
				const int a = static_cast<int>(was[l][k]), b = static_cast<int>(surface_->set.v[liane::laneParam(l, kRecKinds[k])]);
				if (a == b)
					continue;
				if (k < 5)
					play_.recordAux(k * liane::kLanes + l, b + 1, currentTick());
				else
					for (int s = 0; s < liane::kSteps; s++)
						if (((a ^ b) >> s) & 1)
							play_.recordAux(20 + l * liane::kSteps + s, ((b >> s) & 1) + 1, currentTick());
			}
	}
	void onPushEvent(const PushEvent& e) override {
		readPanel();
		const bool rec = play_.recording && (e.type == PushEvent::Type::PadDown || e.type == PushEvent::Type::PadUp);
		float was[liane::kLanes][6];
		for (int l = 0; rec && l < liane::kLanes; l++)
			for (int k = 0; k < 6; k++)
				was[l][k] = surface_->set.v[liane::laneParam(l, kRecKinds[k])];
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e);
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { surface_->capture(s); });
		writePanel();
		if (rec)
			recordLanes(was);
		if (surface_->libertyTurns != 0) {  // (ergo) LIBERTE on PAS 3/3
			libertyTurn(surface_->libertyTurns);
			surface_->libertyTurns = 0;
			libertyFlash();
		}
	}
	void context() {
		pushliane::Surface& s = *surface_;
		s.scale = &scale();
		s.lianes.dir = playDir();  // (corrjeu) DIRECTION
		s.root = root();
		s.swing = swing();
		s.bpm = transport().bpm.load(std::memory_order_relaxed);
	}
	void onTick(int64_t tick) override {
		context();
		surface_->setRunning(running());
		surface_->onTick(tick);
	}
	void onTransportReset() override { surface_->lianes.reset(); }

	// --- the links -------------------------------------------------------------------------
	/// The machines of the targets, by their Push name (the first of each).
	void scanTargets() {
		using namespace liane;
		core::Registry& reg = core::Registry::get();
		for (int t = 0; t < TG_COUNT; t++)
			ref_[t] = 0;
		reg.forEach([&](Instrument* inst) {
			if (inst == this)
				return;
			const char* n = inst->pushName();
			if (!n)
				return;
			for (int t = 0; t < TG_COUNT; t++)
				if (kTargetPush[t] && !ref_[t] && !std::strcmp(n, kTargetPush[t]))
					ref_[t] = reg.refOf(inst);
		});
		pushliane::Surface& s = *surface_;
		for (int t = 0; t < TG_COUNT; t++)
			s.present[t] = !kTargetPush[t] || ref_[t] != 0;
	}
	void dropLinks() {
		core::Registry& reg = core::Registry::get();
		for (int t = 0; t < liane::TG_COUNT; t++)
			if (linked_[t]) {
				if (Instrument* inst = reg.resolve(ref_[t]))
					inst->noteLink.drop(id);
				linked_[t] = false;
			}
	}
	/// Every sample: the synths' links (a channel a liane that aims there).
	void writeLinks(const ProcessArgs& args, const float* v) {
		using namespace liane;
		pushliane::Surface& s = *surface_;
		core::Registry& reg = core::Registry::get();
		for (int t = 0; t < TG_COUNT; t++) {
			if (!targetLinked(t))
				continue;
			core::NoteFrame f;
			int newest = -1;
			uint32_t newestOrder = 0;
			for (int l = 0; l < kLanes; l++) {
				if (!aimsAt(v, l, t) || v[laneParam(l, LP_MUTE)] > 0.5f)
					continue;
				const pushliane::LaneOut& o = s.lane[l];
				if (f.channels < core::kLinkVoices) {
					int c = f.channels++;
					f.pitch[c] = o.volts;
					f.gate[c] = o.gate() ? 10.f : 0.f;
					f.vel[c] = o.vel;
					f.serial[c] = o.serial;
				}
				if (o.gate() && (newest < 0 || o.order > newestOrder))
					newest = f.channels - 1, newestOrder = o.order;
			}
			Instrument* inst = ref_[t] && (f.channels > 0 || linked_[t]) ? reg.resolve(ref_[t]) : nullptr;  // nobody aims there: not asked
#ifdef PUSHRACK_APP
			bool wants = !soundOff && inst && f.channels > 0 && (s.running || s.hearLeft > 0);  // or a step heard from its page
#else
			bool wants = inst && f.channels > 0 && s.running;
#endif
			if (wants && inst->linkVoices() == 1 && f.channels > 1) {
				// A mono synth: the newest note that sounds (else the first channel).
				int c = newest >= 0 ? newest : 0;
				core::NoteFrame m;
				m.channels = 1;
				m.pitch[0] = f.pitch[c];
				m.gate[0] = f.gate[c];
				m.vel[0] = f.vel[c];
				m.serial[0] = f.serial[c];
				f = m;
			}
			if (wants) {
				int role = f.channels > 1 ? core::NoteLink::Chords : t == TG_RACINE ? core::NoteLink::Bass : core::NoteLink::Lead;
				bool ok = inst->noteLink.write(args.frame, id, f, role, "LIANE");
				s.refused[t] = !ok;
				linked_[t] = ok;
			}
			else {
				if (linked_[t] && inst)
					inst->noteLink.drop(id);
				linked_[t] = false;
				s.refused[t] = false;
			}
		}
	}
	/// The hits of this sample: FORET's tracks, ROSEE's voices (core/LianeBus.hpp).
	void sendHits(const float* v) {
		using namespace liane;
		pushliane::Surface& s = *surface_;
		core::LianeHits& bus = core::LianeHits::get();
		for (int i = 0; !soundOff && i < s.firedCount; i++) {
			const Fire& f = s.fired[i];
			int t = static_cast<int>(std::lround(v[laneParam(f.lane, LP_TARGET)]));
			int lane = static_cast<int>(std::lround(v[laneParam(f.lane, LP_LANE)])) - 1;
			if (t == TG_FORET)
				bus.hit(core::LianeHits::LH_FORET, lane, f.vel, f.degree);
			else if (t == TG_ROSEE)
				bus.hit(core::LianeHits::LH_ROSEE, lane, f.vel, f.degree);
			else if (t == TG_EPINE)  // (corr flux F14)
				bus.hit(core::LianeHits::LH_EPINE, lane, f.vel, f.degree);
			else if (t == TG_GRAINE)
				bus.hit(core::LianeHits::LH_GRAINE, lane, f.vel, f.degree);
		}
		s.firedCount = 0;
	}

	/// What the panel asked for (the UI thread), on the audio thread.
	void takePanelAsks() {
		pushliane::Surface& s = *surface_;
		int a = askAction.load(std::memory_order_relaxed) < 0 ? -1 : askAction.exchange(-1, std::memory_order_acq_rel);  // (corr3) read first
		if (a >= pushliane::PA_GEN && a < pushliane::PA_GEN + liane::GS_COUNT)
			s.genAsk(a - pushliane::PA_GEN);  // (corr3) on the bar line while it runs, as New
		else if (a == pushliane::PA_MUTATE)
			s.mutateAsk();
		else if (a == pushliane::PA_USER_SAVE)
			s.userSaveAsked = true;
		int pad = askPad.load(std::memory_order_relaxed) < 0 ? -1 : askPad.exchange(-1, std::memory_order_acq_rel);  // (corr3) read first
		if (pad >= 0 && pad < push::kPadRows * push::kPadCols) {
			readPanel();
			s.onEvent(PushEvent::padDown(pad / 8, pad % 8, 100));
			s.onEvent(PushEvent::padUp(pad / 8, pad % 8));
		}
		int sc = askScene.load(std::memory_order_relaxed) < 0 ? -1 : askScene.exchange(-1, std::memory_order_acq_rel);  // (corr3) read first
		if (sc >= 100 && sc < 100 + liane::kScenes)
			s.holdScene(sc - 100);  // (2026-12-01) not over another filled scene
		else if (sc >= 0 && sc < liane::kScenes)
			s.askScene(sc, true);
		s.takeLiveAsk();
		s.takeJackAsk();
		s.takeEditorAsks();
		s.takeInsertAsk();  // (lot 0612) the panel's menu of the insert
		if (s.userSaveAsked) {
			s.userSaveAsked = false;
			if (!userBank_.saving()) {
				userCapture();
				userBank_.askSave();
				flash("USER: saving...");
			}
		}
	}

	bool soundOff = false;
	float soundGain = 1.f;
	#ifdef PUSHRACK_APP
	bool appSeqCan() const override { return true; }
	bool appSeqOff() const override { return soundOff; }
	void appSeqRest() override { soundOff = true; }
	void appSeqOn() override { soundOff = false; }
#endif

	void processAudio(const ProcessArgs& args) override {
		pushliane::Surface& s = *surface_;
		if (s.sampleRate != args.sampleRate)
			s.setSampleRate(args.sampleRate);
		if (--panelCountdown_ <= 0 || s.dirty) {
			panelCountdown_ = 32;
			if (s.dirty)
				writePanel();
			readPanel();
		}
		takePanelAsks();
		s.notesOff = notesOff.load(std::memory_order_relaxed);  // (corr2 rythme, R1)
		if (--scanCountdown_ <= 0) {
			scanCountdown_ = static_cast<int>(args.sampleRate / 4.f);
			scanTargets();
		}
		s.setRunning(running());
		s.mod.lfoNow = s.routeLfo.advance(args.sampleTime, s.bpm);
		{
			float mv[core::kModIns];
			bool w[core::kModIns], ow[core::kCvOuts];
			for (int i = 0; i < core::kModIns; i++) {
				w[i] = inputs[MOD_INPUT + i].isConnected();
				mv[i] = inputs[MOD_INPUT + i].getVoltage();
			}
			for (int o = 0; o < core::kCvOuts; o++)
				ow[o] = outputs[CVOUT_OUTPUT + o].isConnected();
			s.mod.setJacks(mv, w, ow);
		}
		const float* v = s.playedNow();  // (lot 0712) never the defaults of a `played` not filled yet
		sendHits(v);
		s.engineFrozen = freezeEngineOff();
		float y = s.process(voiceOn());
		v = s.mod.any() ? s.played.v : s.set.v;
		writeLinks(args, v);
		s.cvOutputs();
		for (int l = 0; l < liane::kLanes; l++) {
			outputs[GATE_OUTPUT + l].setVoltage(!soundOff && s.lane[l].gate() && !s.jackHeld[l] ? 10.f : 0.f);  // (corr2 rythme, R1)
			outputs[PITCH_OUTPUT + l].setVoltage(s.jackVolts[l]);
		}
		s.advance(args.sampleTime);
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(s.cvOut[o]);
		// (lot 0312) CUIVRE: brassL / brassR are 0 while it is off (the outs of before, to the sample)
		// (lot 0612) then the insert (PRE before the sends, POST after them; none:
		// untouched) and the sends as they play (s.send: the machine's x the
		// dose of the liane the voice plays; all at 100 %: the machine's exactly).
		s.finish(y);
		s.duckOut(v, v[liane::P_DUCK] > 0.001f ? core::SidechainBus::get().read(args.frame) : 0.f);  // (corrlis)
		duckReport_(id, args.frame, v[liane::P_DUCK] > 0.001f ? s.duck.taken() : 0.f);
		const float step = args.sampleTime * 80.f;
		soundGain = soundOff ? std::fmax(0.f, soundGain - step) : std::fmin(1.f, soundGain + step);
		const float yl = s.outL * soundGain, yr = s.outR * soundGain;
		outputs[OUT_L_OUTPUT].setVoltage(yl);
		outputs[OUT_R_OUTPUT].setVoltage(yr);
		shareAudio(args, yl, yr, outputs[OUT_L_OUTPUT].isConnected() || outputs[OUT_R_OUTPUT].isConnected());
		const float sl = s.sendL * soundGain, sr = s.sendR * soundGain;
		const float sa = s.send[0], sb = s.send[1], sc = s.send[2], sd = s.send[3];
		shareSends(args, sl * sa, sr * sa, sl * sb, sr * sb, sl * sc, sr * sc, sl * sd, sr * sd);
		if (--editorCountdown_ <= 0) {
			editorCountdown_ = static_cast<int>(args.sampleRate / 30.f);
			s.mod.publish();  // LINKS reads the published routes, even with the editor closed
			s.publishEditor();
		}
		if (++publishCount_ >= 512) {
			publishCount_ = 0;
			s.publishState();
		}
		if (s.dirty)
			writePanel();
	}

	void render(core::Canvas& c) override {
		surface_->render(c);
		surface_->publishState();
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}
	void onReset() override {
		Instrument::onReset();
		pushliane::Surface& s = *surface_;
		for (auto& sc : s.scene)
			sc = liane::Scene();
		s.sceneNow = s.queued = -1;
		s.genBar.cancel();  // (corr 2212)
		s.anchored = false;
		s.rateLoan = liane::GenRateLoan();
		s.sceneChain.clear();
		s.liveSet.a.clear();
		s.liveSet.learning = -1;
		s.mod.a.clear();
		s.mod.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			s.mod.a.amount[i] = syncedAmt_[i] = params[MODAMT_PARAM + i].getValue();
		s.routeLfo.unpack(core::ModLfo().pack());
		s.autoStore = true;
		s.sel = 0;
		s.undo.clear();
		s.set.fresh();  // (lot 27) Initialize = a new LIANE
		s.drawLaw = liane::kDrawLawLast;
		s.genRecent.clear();
		for (int i = 0; i < liane::P_COUNT; i++) {
			params[rackParam(i)].setValue(s.set.v[i]);
			synced_[i] = s.set.v[i];
		}
		s.lianes.reset();
		s.voice.reset();
		s.brass.reset();
		// (lot 0612) no insert, no lock
		s.ins.s.clear();
		for (core::InsertState& si : s.sceneIns)
			si.clear();
		s.locks.clearAll();
		s.voiceMask = 0;
		s.ownLane = -1;
		s.ins.restart();
	}

	// --- the patch -------------------------------------------------------------------------
	static json_t* loanToJson(const liane::GenRateLoan& g) {
		json_t* a = json_array();
		if (!g.any())
			return a;
		json_array_append_new(a, json_integer(g.hand));
		json_array_append_new(a, json_integer(g.wrote));
		for (int l = 0; l < liane::kLanes; l++) {
			json_array_append_new(a, json_integer(g.shift[l]));
			json_array_append_new(a, json_integer(g.shiftWrote[l]));
			json_array_append_new(a, json_integer(g.sub[l] ? 1 : 0));
		}
		return a;
	}
	static liane::GenRateLoan loanFromJson(json_t* a) {
		liane::GenRateLoan g;
		if (!json_is_array(a) || json_array_size(a) < 2 + 3 * static_cast<size_t>(liane::kLanes))
			return g;
		auto at = [a](int i, int hi) {
			const int n = static_cast<int>(json_integer_value(json_array_get(a, i)));
			return n < -1 ? -1 : (n > hi ? hi : n);
		};
		g.hand = at(0, liane::RT_COUNT - 1);
		g.wrote = at(1, liane::RT_COUNT - 1);
		for (int l = 0; l < liane::kLanes; l++) {
			g.shift[l] = at(2 + 3 * l, liane::kDivMax - 1);
			g.shiftWrote[l] = at(3 + 3 * l, liane::kDivMax - 1);
			g.sub[l] = at(4 + 3 * l, 1) > 0;
		}
		return g;
	}
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "voice", voiceToJson());
		std::string text;
		surface_->save(text);
		json_object_set_new(rootJ, "state", json_stringn(text.c_str(), text.size()));
		if (surface_->drawLaw > liane::kDrawLaw1)
			json_object_set_new(rootJ, "drawLaw", json_integer(surface_->drawLaw));  // (lot 27) absent = law 1
		char chain[core::kChainTextMax];
		surface_->chainSave(chain, sizeof(chain));
		if (chain[0])
			json_object_set_new(rootJ, "sceneChain", json_string(chain));
		json_object_set_new(rootJ, "live", facade::liveToJson(surface_->liveSet, pushliane::modTable()));
		facade::modRoutesToJson(rootJ, surface_->mod, pushliane::modTable());
		{
			const core::ModTable& mt = pushliane::modTable();
			const core::ModIn& m = surface_->mod;
			json_t* modIn = json_array();
			for (int i = 0; i < core::kModIns; i++) {
				json_t* e = json_object();
				const char* key = m.targetKey(i, mt);
				json_object_set_new(e, "target", key[0] ? json_string(key) : json_null());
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
		}
		if (!surface_->routeLfo.isDefault())
			json_object_set_new(rootJ, "modLfo", json_integer(surface_->routeLfo.pack()));
		{  // (lot 0612) the insert (core/Insert.hpp, by key), now and in each pattern; the locks of the steps
			char insText[core::kInsertTextMax];
			surface_->ins.s.write(insText, sizeof(insText));
			json_object_set_new(rootJ, "insert", json_string(insText));
			json_t* sceneIns = json_array();
			for (int i = 0; i < liane::kScenes; i++) {
				surface_->sceneIns[i].write(insText, sizeof(insText));
				json_array_append_new(sceneIns, json_string(insText));
			}
			json_object_set_new(rootJ, "sceneInserts", sceneIns);
			std::string lk;
			pushliane::Surface::locksWrite(surface_->locks, lk);
			if (!lk.empty())
				json_object_set_new(rootJ, "locks", json_string(lk.c_str()));
			bool any = false;
			for (int i = 0; i < liane::kScenes; i++)
				any = any || surface_->scene[i].locks.any();
			if (any) {
				json_t* sl = json_array();
				for (int i = 0; i < liane::kScenes; i++) {
					pushliane::Surface::locksWrite(surface_->scene[i].locks, lk);
					json_array_append_new(sl, json_string(lk.c_str()));
				}
				json_object_set_new(rootJ, "sceneLocks", sl);
			}
		}
		{  // what the GEN lent (RATE, SHIFT, SUB): what plays, then each pattern; none: no key
			bool any = surface_->rateLoan.any();
			for (int i = 0; i < liane::kScenes; i++)
				any = any || surface_->scene[i].loan.any();
			if (any) {
				json_t* loans = json_array();
				json_array_append_new(loans, loanToJson(surface_->rateLoan));
				for (int i = 0; i < liane::kScenes; i++)
					json_array_append_new(loans, loanToJson(surface_->scene[i].loan));
				json_object_set_new(rootJ, "genLoan", loans);
			}
		}
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(surface_->editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(surface_->editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(surface_->editor.panelElement.load()));
		json_object_set_new(rootJ, "editor", ed);
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		voiceFromJson(rootJ);
		pushliane::Surface& s = *surface_;
		{  // (lot 27) a patch of before (no law): its draws, and none of what a new LIANE starts with
			json_t* law = json_object_get(rootJ, "drawLaw");
			const int n = json_is_integer(law) ? static_cast<int>(json_integer_value(law)) : liane::kDrawLaw1;
			s.drawLaw = n < liane::kDrawLaw1 ? liane::kDrawLaw1 : (n > liane::kDrawLawLast ? liane::kDrawLawLast : n);
			s.genRecent.clear();
			if (!json_is_integer(law))
				for (int i = liane::P_SUSTAIN; i < liane::P_COUNT; i++)
					params[rackParam(i)].setValue(liane::param(i).def);
		}
		for (int i = 0; i < liane::P_COUNT; i++) {
			s.set.v[i] = liane::clampParam(i, params[rackParam(i)].getValue());
			synced_[i] = params[rackParam(i)].getValue();
		}
		if (json_t* st = json_object_get(rootJ, "state"))
			s.load(json_string_value(st));
		s.anchored = false;
		{
			json_t* loans = json_object_get(rootJ, "genLoan");
			s.rateLoan = loanFromJson(json_array_get(loans, 0));
			for (int i = 0; i < liane::kScenes; i++)
				s.scene[i].loan = loanFromJson(json_array_get(loans, 1 + i));
		}
		for (int l = 0; l < liane::kLanes; l++) {  // MUSE on eight notes alike: its tune written, as it played
			if (liane::Lianes::museFirst(s.set.v, l))
				s.dirty = true;
			for (int i = 0; i < liane::kScenes; i++)
				if (s.scene[i].used)
					liane::Lianes::museFirst(s.scene[i].v, l);
		}
		for (int64_t& t : s.lianes.turnOf)
			t = -1;  // (trous) a set recalled in march: its steps now, not those of before to the end of their turn (up to 2.5 s heard)
		json_t* chainJ = json_object_get(rootJ, "sceneChain");
		s.chainLoad(chainJ ? json_string_value(chainJ) : nullptr);
		facade::liveFromJson(json_object_get(rootJ, "live"), s.liveSet, pushliane::modTable());
		{
			const core::ModTable& mt = pushliane::modTable();
			json_t* modIn = json_object_get(rootJ, "modIn");
			for (int i = 0; i < core::kModIns; i++) {
				json_t* key = modIn ? json_object_get(json_array_get(modIn, i), "target") : nullptr;
				s.mod.setTargetKey(i, mt, json_is_string(key) ? json_string_value(key) : "");
				s.mod.a.amount[i] = syncedAmt_[i] = params[MODAMT_PARAM + i].getValue();
			}
			json_t* cvOut = json_object_get(rootJ, "cvOut");
			for (int o = 0; o < core::kCvOuts; o++) {
				json_t* key = cvOut ? json_object_get(json_array_get(cvOut, o), "source") : nullptr;
				s.mod.setSourceKey(o, mt, json_is_string(key) ? json_string_value(key) : "");
			}
		}
		facade::modRoutesFromJson(rootJ, s.mod, pushliane::modTable());
		json_t* lfo = json_object_get(rootJ, "modLfo");
		s.routeLfo.unpack(lfo ? static_cast<int>(json_integer_value(lfo)) : core::ModLfo().pack());
		{  // (lot 0612) a patch from before: no insert, no lock (the sound of before)
			json_t* insJ = json_object_get(rootJ, "insert");
			s.ins.s.read(json_is_string(insJ) ? json_string_value(insJ) : "");
			json_t* sceneInsJ = json_object_get(rootJ, "sceneInserts");
			for (int i = 0; i < liane::kScenes; i++) {
				json_t* x = sceneInsJ ? json_array_get(sceneInsJ, i) : nullptr;
				s.sceneIns[i].read(json_is_string(x) ? json_string_value(x) : "");
			}
			json_t* lk = json_object_get(rootJ, "locks");
			pushliane::Surface::locksRead(json_is_string(lk) ? json_string_value(lk) : "", s.locks);
			json_t* sl = json_object_get(rootJ, "sceneLocks");
			for (int i = 0; i < liane::kScenes; i++) {
				json_t* x = sl ? json_array_get(sl, i) : nullptr;
				pushliane::Surface::locksRead(json_is_string(x) ? json_string_value(x) : "", s.scene[i].locks);
			}
			s.voiceMask = 0;
			s.ins.restart();
		}
		json_t* ed = json_object_get(rootJ, "editor");
		s.editor.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		s.editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		s.editor.panelElement.store(ed ? static_cast<int>(json_integer_value(json_object_get(ed, "element"))) : 0);
	}
};

static_assert(static_cast<int>(Liane::PANEL_PARAM) == 0, "the ids of the params are those of liane::Param");
static_assert(static_cast<int>(Liane::MODAMT_PARAM) == liane::P_COUNT_V1, "(lot 0312) the MOD amounts keep their ids of before");

#include "../facades/LianeFacade.hpp"

Model* modelLiane = createModel<Liane, LianeWidget>("Liane");
