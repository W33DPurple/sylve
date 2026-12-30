// Push LUCIOLE — the image of the music, inside Rack, played from the Push.
//
// The Rack side only: params, jacks, Core's master with no cable, the patch
// JSON, the bank and the panel. What it hears and the Push surface are in
// machines/luciole/ (Rack-free, tested): Analyse.hpp, Visual.hpp,
// PushLuciole.hpp. The image is drawn by facades/LucioleFacade.hpp (OpenGL
// shaders in a framebuffer, on the UI thread).
//
// LUCIOLE IS SILENT. It never writes Core's master: with nothing in IN L / R
// (INPUT = AUTO) it READS Core's master of the frame before
// (core::MasterInsert::take, the way RECOLTE's source MASTER does: a read,
// no claim of an insert place); with a cable it reads the cable. THRU L / R
// give the IN jacks back to the sample (a pass-through, nothing changed).
// The CV outputs give what it hears: four bands (0-10 V), KICK, CAISSE,
// CHARLEY (10 V, 10 ms), BRILL, MONTEE (0-10 V), DROP (10 V, 12 ms).
//
// THE RULE OF THE THREADS: the audio thread computes the analysis and
// publishes a Look (double buffer) and the ring of the sound (atomics); the UI
// thread draws from them. Neither touches the other: no lock, no call across.
//
// (lot mot5) THE OTHER MACHINES: the envelopes of the rack bus (all of them),
// and of the machine followed (MACHINE 2/2) its sound (core::VoiceBus), its
// notes (core::LineBus) and, for FORET, its kick (core::SidechainBus). Reads
// of the audio thread's own cells, only while a machine is followed.
//
// (lot 12) THE PICTURES (machines/luciole/Pictures.hpp): a thread of their own
// reads the files; the audio thread sees how many there are and their colours
// (Surface::shelf, atomics). The patch keeps their paths ("pictures").
#include "../core/GenreTables.hpp"  // (lot 0812C genre)
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/LineBus.hpp"
#include "../core/MasterInsert.hpp"
#include "../core/Sidechain.hpp"
#include "../core/VoiceBus.hpp"
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"
#include "../machines/luciole/PushLuciole.hpp"

#include <algorithm>
#include <memory>

using namespace push;

struct Luciole : Instrument {
	enum ParamId {
		ENUMS(PANEL_PARAM, luciole::kParamsV1),
		ENUMS(MODAMT_PARAM, core::kModIns),  // (lot 0712) after the controls: the ids of before never move
		ENUMS(PANEL2_PARAM, luciole::P_COUNT - luciole::kParamsV1),  // (lot mot5) the controls since: idOf()
		NUM_PARAMS
	};
	/// The Rack param of a control, and back (-1: none).
	static constexpr int idOf(int control) {
		return control < luciole::kParamsV1 ? PANEL_PARAM + control : PANEL2_PARAM + control - luciole::kParamsV1;
	}
	static constexpr int controlOf(int id) {
		return id >= PANEL_PARAM && id < PANEL_PARAM + luciole::kParamsV1 ? id - PANEL_PARAM
		       : id >= PANEL2_PARAM && id < NUM_PARAMS                   ? id - PANEL2_PARAM + luciole::kParamsV1
		                                                                 : -1;
	}
	enum InputId { IN_L_INPUT, IN_R_INPUT, ENUMS(MOD_INPUT, core::kModIns), NUM_INPUTS };
	enum OutputId {
		THRU_L_OUTPUT,
		THRU_R_OUTPUT,
		ENUMS(BAND_OUTPUT, luciole::B_COUNT),
		KICK_OUTPUT,
		CAISSE_OUTPUT,
		CHARLEY_OUTPUT,
		BRILL_OUTPUT,
		MONTEE_OUTPUT,
		DROP_OUTPUT,
		ENUMS(CVOUT_OUTPUT, core::kCvOuts),  // (lot 0712)
		NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };

	std::unique_ptr<pushluciole::Surface> surface_;
	luciole::ScopeRing ring;
	float synced_[luciole::P_COUNT] = {};
	float syncedAmt_[core::kModIns] = {};
	int panelCountdown_ = 0;
	int publishCountdown_ = 0;
	int editorCountdown_ = 0;
	/// (lot 0712) The editor and the MOD jacks under the image (the menu; saved in "editor").
	std::atomic<bool> drawerShown{true};
	/// The width of the panel in HP (the menu), read by the widget.
	std::atomic<int> widthHp{40};
	std::atomic<int> askAction{-1};  // the menu: GEN in a style, then MUTATE, then save in the bank
	std::atomic<bool> askWindowOff{false};  // (lot mot5) the other screen closed by hand
	static constexpr int kAskMutate = luciole::GS_COUNT, kAskUserSave = luciole::GS_COUNT + 1;
	std::unique_ptr<luciole::Pictures> pictures_;  // (lot 12) after surface_: it writes in its shelf
	std::atomic<int> askPicture{-1};  // files dropped: the number of the first of them
	/// (the UI thread) Files, folders: after the ones there, or in their place; the first of them is shown.
	void openPictures(const std::vector<std::string>& paths, bool add) {
		if (paths.empty())
			return;
		const std::vector<std::string> was = add ? pictures_->paths() : std::vector<std::string>();
		const int first = static_cast<int>(std::find(was.begin(), was.end(), paths[0]) - was.begin());  // there already: that one
		pictures_->open(paths, add);
		askPicture.store(std::min(first, luciole::kPictures - 1), std::memory_order_release);
	}

	Luciole() {
		surface_ = std::make_unique<pushluciole::Surface>();
		pictures_ = std::make_unique<luciole::Pictures>(&surface_->shelf);
		surface_->genSeed = rack::random::u32() | 1u;  // (2026-12-10) a new machine: its own dice, not the same first GEN every time
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		using namespace luciole;
		for (int i = 0; i < P_COUNT; i++) {
			const ParamDef& d = param(i);
			if (d.unit == U_SWITCH && d.steps) {
				std::vector<std::string> labels;
				char buf[24];
				for (int k = 0; core::deviceStepName(d.steps, k, buf, sizeof(buf)); k++)
					labels.push_back(buf);
				configSwitch(idOf(i), d.min, d.max, d.def, d.name, labels);
			}
			else if (d.unit == U_DB)
				configParam(idOf(i), d.min, d.max, d.def, d.name, " dB");
			else
				configParam(idOf(i), d.min, d.max, d.def, d.name, " %", 0.f, 100.f);
			if (luciole::machineOnly(i) && i >= luciole::kParamsV1)
				getParamQuantity(idOf(i))->randomizeEnabled = false;
			synced_[i] = d.def;
		}
		configInput(IN_L_INPUT, "Left (anything). Nothing here: LUCIOLE listens to Push Core's master, with no cable");
		configInput(IN_R_INPUT, "Right (normalled to left)");
		configOutput(THRU_L_OUTPUT, "Thru left: IN L as it came (LUCIOLE never changes the sound)");
		configOutput(THRU_R_OUTPUT, "Thru right");
		for (int b = 0; b < B_COUNT; b++)
			configOutput(BAND_OUTPUT + b, string::f("%s band envelope (0-10 V)", kBandNames[b]));
		configOutput(KICK_OUTPUT, "KICK onset (10 V, 10 ms)");
		configOutput(CAISSE_OUTPUT, "SNARE onset (10 V, 10 ms)");
		configOutput(CHARLEY_OUTPUT, "HATS onset (10 V, 10 ms)");
		configOutput(BRILL_OUTPUT, "Brilliance (0-10 V)");
		configOutput(MONTEE_OUTPUT, "RISE: the build of a break (0-10 V)");
		configOutput(DROP_OUTPUT, "DROP: the low end back after a break (10 V, 12 ms)");
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), " %", 0.f, 100.f);
			configInput(MOD_INPUT + i, string::f("MOD %d: added to the control chosen (right click, or MOD:CV IN on the Push)", i + 1));
			surface_->mod.a.amount[i] = syncedAmt_[i] = core::kModAmountDefault;
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click, or MOD:CV OUT on the Push)", o + 1));
		configBypass(IN_L_INPUT, THRU_L_OUTPUT);
		configBypass(IN_R_INPUT, THRU_R_OUTPUT);
		surface_->setSampleRate(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f);
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Instrument::onSampleRateChange(e);
		surface_->setSampleRate(e.sampleRate);
	}

	// --- Instrument -----------------------------------------------------------------------
	const char* pushName() const override { return "Luciole"; }
	PushColor pushColor() const override { return PushColor::Yellow; }
	ButtonColor slotColor() const override { return ButtonColor::Amber; }
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override { return t.ref >= 0 && t.ref < luciole::P_COUNT ? idOf(t.ref) : -1; }
#endif
	int autoTarget(int encoder) const override {
		const int c = surface_->encoderParam(encoder);
		return c < 0 ? c : idOf(c);
	}
	float* tempCell(int t) override { return controlOf(t) >= 0 ? &surface_->set.v[controlOf(t)] : nullptr; }  // (corrjeu) TEMP
	core::ChainLink* chainLinks(int& n) override {
		n = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return surface_->sceneChain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return core::chainAnyDue(surface_->sceneChain);
	}
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	const char* rateAbsent() const override { return "it draws Core's beat: no clock of its own"; }
	int ownDevicePages() const override { return 1 + pushluciole::kTabs.total(); }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override { surface_->devicePage(page); }
	const core::TabSet* deviceTabs() const override { return &pushluciole::kTabs; }
	const char* subPageNames(int tab) const override {
		return tab == core::TAB_FILTRE ? pushluciole::kSubPages : tab == core::TAB_MOD ? pushluciole::kModSubPages
		       : tab == core::TAB_MACHINE ? pushluciole::kMachineSubPages : tab == core::TAB_PLUS ? pushluciole::kImageSubPages
		       : tab == core::TAB_FX ? pushluciole::kLightSubPages : nullptr;
	}
	// (lot 0712) LIVE, MOD by gesture.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }
	const core::ModTable* modTableOf() const override { return &pushluciole::modTable(); }
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }
	void liveTurn(int slot, int delta, bool fine) override {
		readPanel();
		surface_->liveEncoder(slot, delta, fine);
		writePanel();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}
	void freezeMods(core::FreezeMods& m) const override { surface_->mod.freezeRouteLfo(surface_->routeLfo, m); }
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_->legend(l, shiftLayer);
		return !l.empty();
	}
#ifdef PUSHRACK_APP
	bool appEmptyPlays() const override { return false; }
	void appSceneBlank(int scene) override { surface_->blankScene(scene); }
#endif
	int patternCount() const override { return luciole::kScenes; }
	int currentPattern() const override { return surface_->sceneNow; }
	int queuedPattern() const override { return surface_->queued; }
	uint32_t usedPatterns() const override { return surface_->usedScenes(); }
	void selectPattern(int pattern) override { surface_->rackAsk(pattern, false); }
	void launchPattern(int pattern) override { surface_->rackAsk(pattern, true); }
	// (lot2012 console2) The rack crossfader (core/RackXfade.hpp): the image slides to
	// its pattern in rack scene B (it cut there on the bar before).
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
	const char* browseWhat() const override { return "IMAGE"; }
	void browseItem(int index, char* idBuf, size_t idSize, char* name, size_t nameSize) const override {
		surface_->browseItem(index, idBuf, idSize, name, nameSize);
	}
	void browsePageName(int page, char* out, size_t size) const override { surface_->browsePageName(page, out, size); }
	// (lot 0812C genre) The styles of GEN Browse lists, by their genre (a GEN
	// in that style); the scenes have none. GEN's style follows.
	uint32_t browseGenres(int index) const override {
		return index >= 0 && index < luciole::GS_COUNT ? core::genreOfNamed(luciole::kGenNames[index]) : 0u;
	}
	int browseGenreOfGen() const override { return core::genreFirst(core::genreOfNamed(luciole::kGenNames[surface_->genStyle])); }
	void browseGenrePick(int g) override {
		const int st = core::genreStyleForMaskNamed(g, luciole::GS_COUNT, surface_->genStyle, [](int k) { return core::genreOfNamed(luciole::kGenNames[k]); }, [](int k) { return luciole::kGenNames[k]; });
		if (st < 0 || st == surface_->genStyle)
			return;
		surface_->genStyle = st;
		surface_->guide.say("GEN style: %s", luciole::kGenNames[st]);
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
	void onRackEnergy(float offset) override { surface_->rackEnergy(offset); }
	// The rack's GEN / MUTATE (Session: a scene held + New, + Shift + New).
	bool rackGenHas() const override { return true; }
	bool genInProgress() const override { return surface_->genBar.waiting(); }
	void rackGen(uint32_t seed, int style, float amount, const char* label) override {
		(void) amount;
		(void) label;
		readPanel();
		if (seed)
			surface_->genSeed = seed;
		surface_->genAsk(style >= 0 ? style % luciole::GS_COUNT : surface_->genStyle);  // (corr3) on the bar line while it runs, as New
		writePanel();
	}
	// (lot 0812F, scenes) The scene held that does not play: its image drawn
	// there, not shown (no NOTES / SOUND: the target ALL only).
	// (lot 1212 styles) The rack's genre by LUCIOLE's names (FORET, PSY, DARK,
	// CHILL, TRANCE, TRIBE...: core/RackGen.hpp's aliases); its own image before.
	int rackStyleCount() const override { return luciole::GS_COUNT; }
	const char* rackStyleName(int i) const override { return luciole::kGenNames[i]; }
	bool rackIntoHas() const override { return true; }
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		readPanel();
		const bool done = surface_->genInto(pattern, style >= 0 ? style % luciole::GS_COUNT : surface_->genStyle, seed);
		writePanel();
		if (!done)
			rackGen(seed, style, -1.f, "rack GEN");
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

	// The bank of its own (User): the controls, in <Rack user folder>/PushRack/user/Luciole/.
	const char* userFolder() const override { return "Luciole"; }
	void userCapture() override {
		readPanel();
		surface_->userCapture();
	}
	json_t* userEncode() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Luciole"));
		json_object_set_new(rootJ, "version", json_integer(1));
		json_object_set_new(rootJ, "name", json_string(surface_->userName));
		json_t* v = json_object();
		for (int i = 0; i < luciole::P_COUNT; i++) {
			char key[32];
			luciole::controlKey(i, key, sizeof(key));
			json_object_set_new(v, key, json_real(surface_->userSnap.v[i]));
		}
		json_object_set_new(rootJ, "values", v);
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* v = json_object_get(rootJ, "values");
		if (!machine || std::string(json_string_value(machine) ? json_string_value(machine) : "") != "Luciole" || !json_is_object(v))
			return false;
		for (int i = 0; i < luciole::P_COUNT; i++) {
			char key[32];
			luciole::controlKey(i, key, sizeof(key));
			json_t* x = json_object_get(v, key);
			surface_->userIn.v[i] = x ? luciole::clampParam(i, static_cast<float>(json_number_value(x))) : luciole::param(i).def;
		}
		return true;
	}
	bool soundInitHas() const override { return true; }  // (corrmod, M18) INIT: Delete + Browse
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
		pushluciole::Surface& s = *surface_;
		for (int i = 0; i < core::kModIns; i++) {
			float p = params[MODAMT_PARAM + i].getValue();
			if (p != syncedAmt_[i])
				s.mod.a.amount[i] = syncedAmt_[i] = p;
		}
		for (int i = 0; i < luciole::P_COUNT; i++) {
			float p = params[idOf(i)].getValue();
			if (p != synced_[i]) {
				s.set.v[i] = luciole::clampParam(i, p);
				synced_[i] = p;
			}
		}
	}
	void writePanel() {
		pushluciole::Surface& s = *surface_;
		for (int i = 0; i < core::kModIns; i++)
			if (s.mod.a.amount[i] != syncedAmt_[i]) {
				params[MODAMT_PARAM + i].setValue(s.mod.a.amount[i]);
				syncedAmt_[i] = s.mod.a.amount[i];
			}
		for (int i = 0; i < luciole::P_COUNT; i++)
			if (s.set.v[i] != synced_[i]) {
				params[idOf(i)].setValue(s.set.v[i]);
				synced_[i] = s.set.v[i];
			}
		s.dirty = false;
	}
	void onFocusChanged(bool f) override {
		if (!f)
			surface_->releaseAll();
	}
	void onPushEvent(const PushEvent& e) override {
		readPanel();
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e);
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { surface_->capture(s); });
		writePanel();
	}
	/// Core's clock, key and scale, for the surface (the colours, the beat).
	void context() {
		pushluciole::Surface& s = *surface_;
		s.bpm = transport().bpm.load(std::memory_order_relaxed);
		s.root = root();
		const theory::Scale& sc = scale();
		s.keyRgb = push::paletteRgb(sc.padColor);
		bool m3 = false, M3 = false;
		for (int i = 0; i < sc.size; i++) {
			m3 = m3 || sc.semis[i] == 3;
			M3 = M3 || sc.semis[i] == 4;
		}
		s.minor = m3 && !M3;
	}
	void onTick(int64_t tick) override {
		context();
		surface_->setRunning(running());
		surface_->onTick(tick);
	}

	void takePanelAsks() {
		pushluciole::Surface& s = *surface_;
		int a = askAction.load(std::memory_order_relaxed) < 0 ? -1 : askAction.exchange(-1, std::memory_order_acq_rel);  // (corr3) read first
		if (a >= 0 && a < luciole::GS_COUNT)
			s.genAsk(a);  // (corr3) on the bar line, as New
		else if (a == kAskMutate)
			s.mutateAsk();
		else if (a == kAskUserSave)
			s.userSaveAsked = true;
		if (askPicture.load(std::memory_order_relaxed) >= 0)  // (lot 12)
			s.picDropped(askPicture.exchange(-1, std::memory_order_acq_rel));
		s.takeLiveAsk();  // (lot 0712) the panel's menus and editor
		s.takeJackAsk();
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

	// --- (lot mot5) the other machines ----------------------------------------------------
	int64_t voiceSeen_ = -1;
	int voiceSame_ = 0;
	int followed_ = 0;
	uint32_t kickSeen_ = 0;
	core::NoteFrame line_;
	/// Every sample, while a machine is followed.
	void hearMachine(const ProcessArgs& args) {
		luciole::LinkHear& k = surface_->link;
		const int cell = followed_ - 1;
		float l = 0.f, r = 0.f;
		const bool there = core::VoiceBus::get().read(cell, l, r, voiceSeen_, voiceSame_);
		const bool drums = cell == 0, lined = core::LineBus::get().read(cell, args.frame, line_);
		k.sound(0.5f * (l + r), there, drums || lined);
		if (lined) {
			// The lowest voice held: the bass of a chord.
			int v = -1;
			for (int i = 0; i < line_.channels; i++)
				if (line_.gate[i] >= 1.f && (v < 0 || line_.pitch[i] < line_.pitch[v]))
					v = i;
			k.line(v >= 0 ? line_.pitch[v] : 0.f, v >= 0, v >= 0 ? line_.serial[v] : 0, !drums);
		}
		else
			k.noteOn = false;
		if (drums) {  // FORET: its kick alone, as it strikes
			const uint32_t n = core::SidechainBus::get().hits();
			if (n != kickSeen_) {
				k.hit.pulse = 1.f;
				k.hit.count++;
			}
			kickSeen_ = n;
		}
	}
	/// Every 32 samples.
	void hearRack() {
		pushluciole::Surface& s = *surface_;
		const int f = s.set.step(luciole::P_FOLLOW);
		if (f != followed_) {
			followed_ = f;
			voiceSeen_ = -1;
			voiceSame_ = 0;
			kickSeen_ = core::SidechainBus::get().hits();
			s.link.rest();
		}
		const core::RackMod& rm = core::RackMod::get();
		for (int m = 0; m < core::kRackMachines; m++)
			s.mach[m] = rm.env[m].load(std::memory_order_relaxed);
		if (askWindowOff.exchange(false, std::memory_order_relaxed))
			s.setValue(luciole::P_SCREEN, 0.f);
	}

	void processAudio(const ProcessArgs& args) override {
		pushluciole::Surface& s = *surface_;
		if (s.sampleRate != args.sampleRate)
			s.setSampleRate(args.sampleRate);
		if (--panelCountdown_ <= 0 || s.dirty) {
			// Every 32 samples: the panel, the clock, the analysis' settings, the timers.
			const int n = panelCountdown_ <= 0 ? 32 : 0;
			panelCountdown_ = 32;
			if (s.dirty)
				writePanel();
			readPanel();
			takePanelAsks();
			hearRack();
			context();
			s.setRunning(running());
			// (lot 0712) MOD 1-4 and the routes over the controls, at this rate (an image: 1.5 kHz is plenty)
			float mv[core::kModIns];
			bool w[core::kModIns], ow[core::kCvOuts];
			for (int i = 0; i < core::kModIns; i++) {
				w[i] = inputs[MOD_INPUT + i].isConnected();
				mv[i] = inputs[MOD_INPUT + i].getVoltage();
			}
			for (int o = 0; o < core::kCvOuts; o++)
				ow[o] = outputs[CVOUT_OUTPUT + o].isConnected();
			s.mod.setJacks(mv, w, ow);
			s.modBlock(args.sampleTime * 32.f);
			const float* pv = s.playedV();
			s.an.setParams(pv[luciole::P_GAIN], pv[luciole::P_SMOOTH], pv[luciole::P_ONSET]);
			if (n)
				s.advance(args.sampleTime * n);
		}
		// What it listens to: the jacks, or Core's master (read, never written).
		const int mode = s.set.step(luciole::P_INPUT);
		const bool jacks = inputs[IN_L_INPUT].isConnected() || inputs[IN_R_INPUT].isConnected();
		float l = 0.f, r = 0.f;
		bool have = false;
		float jl = 0.f, jr = 0.f;
		if (jacks) {
			jl = inputs[IN_L_INPUT].getVoltageSum();
			jr = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : jl;
		}
		if (mode == luciole::IN_JACKS || (mode == luciole::IN_AUTO && jacks)) {
			l = jl;
			r = jr;
			have = jacks;
		}
		else
			have = core::masterInsert().take(args.frame, l, r);
		outputs[THRU_L_OUTPUT].setVoltage(jl);
		outputs[THRU_R_OUTPUT].setVoltage(jr);
		if (followed_ > 0)
			hearMachine(args);
		const bool moved = s.process(l, r, have);
		ring.write(l * 0.2f, r * 0.2f);
		// The CV outputs.
		if (moved) {  // (corr3) one sample in sixteen: in between they are the same
			const luciole::Analyser& a = s.an;
			for (int b = 0; b < luciole::B_COUNT; b++)
				outputs[BAND_OUTPUT + b].setVoltage(math::clamp(a.band[b] * 20.f, 0.f, 10.f));
			outputs[KICK_OUTPUT].setVoltage(a.kick.pulse > 0.92f ? 10.f : 0.f);
			outputs[CAISSE_OUTPUT].setVoltage(a.snare.pulse > 0.92f ? 10.f : 0.f);
			outputs[CHARLEY_OUTPUT].setVoltage(a.hat.pulse > 0.85f ? 10.f : 0.f);
			outputs[BRILL_OUTPUT].setVoltage(math::clamp(a.centroid * 15.f, 0.f, 10.f));
			outputs[MONTEE_OUTPUT].setVoltage(math::clamp(a.build * 10.f, 0.f, 10.f));
			outputs[DROP_OUTPUT].setVoltage(a.drop > 0.98f ? 10.f : 0.f);
			// (corr flux F18, T54) the same ten for the routes and SEVE's FOLLOW, no cable
			float pub[core::kLucioleValues];
			luciole::rackValues(a, pub);
			core::RackMod::get().publishLuciole(pub);
		}
		s.cvOutputs();  // (lot 0712) CV OUT 1-2
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(s.cvOut[o]);
		if (--editorCountdown_ <= 0) {
			editorCountdown_ = static_cast<int>(args.sampleRate / 30.f);
			s.publishEditor();
		}
		if (--publishCountdown_ <= 0) {
			publishCountdown_ = 256;
			s.publishLook(rackEnergyNow());
		}
		if (s.dirty)
			writePanel();
	}

	void render(core::Canvas& c) override {
		surface_->render(c);
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}
	void onReset() override {
		Instrument::onReset();
		pushluciole::Surface& s = *surface_;
		for (auto& sc : s.scene)
			sc = luciole::Scene();
		s.sceneNow = s.queued = -1;
		s.genBar.cancel();  // (corr 2212)
		s.sceneChain.clear();
		s.autoStore = true;
		s.undo.clear();
		s.set.defaults();
		for (int i = 0; i < luciole::P_COUNT; i++) {
			params[idOf(i)].setValue(s.set.v[i]);
			synced_[i] = s.set.v[i];
		}
		for (int e = 0; e < luciole::EV_COUNT; e++) {
			s.evLatch[e] = s.evHeld[e] = false;
			s.evLevel[e] = 0.f;
		}
		s.an.reset();
		s.link.rest();
		s.rackShown = -1;
		// (lot 0712) no jack aimed, no route, LIVE as Note, the editor where it was
		s.liveSet.a.clear();
		s.liveSet.learning = -1;
		s.mod.a.clear();
		s.mod.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			s.mod.a.amount[i] = syncedAmt_[i] = params[MODAMT_PARAM + i].getValue();
		s.routeLfo.unpack(core::ModLfo().pack());
		s.modOn = false;
		pictures_->clear();  // (lot 12)
		s.picGo(0);
	}

	// --- the patch -------------------------------------------------------------------------
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		std::string text;
		surface_->save(text);
		json_object_set_new(rootJ, "state", json_stringn(text.c_str(), text.size()));
		char chain[core::kChainTextMax];
		surface_->chainSave(chain, sizeof(chain));
		if (chain[0])
			json_object_set_new(rootJ, "sceneChain", json_string(chain));
		json_object_set_new(rootJ, "version", json_integer(2));  // (lot mot5) RackScn is known
		json_object_set_new(rootJ, "width", json_integer(widthHp.load()));
		// (lot 0712) LIVE, the routes, the jacks (by key), the routes' LFO, the editor.
		const core::ModTable& mt = pushluciole::modTable();
		json_object_set_new(rootJ, "live", facade::liveToJson(surface_->liveSet, mt));
		facade::modRoutesToJson(rootJ, surface_->mod, mt);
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
		if (!surface_->routeLfo.isDefault())
			json_object_set_new(rootJ, "modLfo", json_integer(surface_->routeLfo.pack()));
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(surface_->editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(surface_->editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(surface_->editor.panelElement.load()));
		json_object_set_new(ed, "shown", json_boolean(drawerShown.load()));
		json_object_set_new(rootJ, "editor", ed);
		const std::vector<std::string> files = pictures_->paths();  // (lot 12) the missing ones too: they may come back
		if (!files.empty()) {
			json_t* pics = json_array();
			for (const std::string& f : files)
				json_array_append_new(pics, json_string(f.c_str()));
			json_object_set_new(rootJ, "pictures", pics);
		}
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		pushluciole::Surface& s = *surface_;
		if (json_integer_value(json_object_get(rootJ, "version")) < 2)  // (lot mot5) a patch of before: the rack's scenes leave its image alone
			params[idOf(luciole::P_RACKSCN)].setValue(luciole::RS_OFF);
		s.rackShown = -1;
		for (int i = 0; i < luciole::P_COUNT; i++) {
			s.set.v[i] = luciole::clampParam(i, params[idOf(i)].getValue());
			synced_[i] = params[idOf(i)].getValue();
		}
		if (json_t* st = json_object_get(rootJ, "state"))
			s.load(json_string_value(st));
		json_t* chainJ = json_object_get(rootJ, "sceneChain");
		s.chainLoad(chainJ ? json_string_value(chainJ) : nullptr);
		if (json_t* w = json_object_get(rootJ, "width"))
			widthHp.store(math::clamp(static_cast<int>(json_integer_value(w)), 16, 160));
		// (lot 0712) A patch of before: nothing aimed, no route, LIVE as Note, the editor shown.
		const core::ModTable& mt = pushluciole::modTable();
		facade::liveFromJson(json_object_get(rootJ, "live"), s.liveSet, mt);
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
		facade::modRoutesFromJson(rootJ, s.mod, mt);
		json_t* lfo = json_object_get(rootJ, "modLfo");
		s.routeLfo.unpack(lfo ? static_cast<int>(json_integer_value(lfo)) : core::ModLfo().pack());
		json_t* ed = json_object_get(rootJ, "editor");
		s.editor.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		s.editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		s.editor.panelElement.store(ed ? static_cast<int>(json_integer_value(json_object_get(ed, "element"))) : 0);
		json_t* shown = ed ? json_object_get(ed, "shown") : nullptr;
		drawerShown.store(!shown || json_is_true(shown));
		// (lot 12) Read again only when they are others (an undo of Rack passes here too).
		std::vector<std::string> files;
		json_t* pics = json_object_get(rootJ, "pictures");
		for (size_t i = 0; i < json_array_size(pics); i++)
			if (const char* f = json_string_value(json_array_get(pics, i)))
				files.push_back(f);
		if (files != pictures_->paths())
			pictures_->open(files, false);
		s.picGo(s.set.step(luciole::P_PIC));
	}
};

static_assert(static_cast<int>(Luciole::PANEL_PARAM) == 0, "the ids of the params are those of luciole::Param");
static_assert(static_cast<int>(Luciole::MODAMT_PARAM) == luciole::kParamsV1 && luciole::kParamsV1 == 69, "(lot 0712) the MOD amounts after the controls of then");
static_assert(luciole::kMachines == core::kRackMachines && luciole::kFollowCount == core::kRackMachines + 1, "(lot mot5) the machines of the rack bus");
static_assert(static_cast<int>(Luciole::MOD_INPUT) == 2 && static_cast<int>(Luciole::CVOUT_OUTPUT) == 12, "(lot 0712) the jacks of before keep their ids");

#include "../facades/LucioleFacade.hpp"

Model* modelLuciole = createModel<Luciole, LucioleWidget>("Luciole");
