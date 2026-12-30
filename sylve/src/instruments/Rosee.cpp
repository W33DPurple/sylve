// Rosée — eight living West Coast voices, seen and played on the Push pads.
//
// The Rack side only: params, jacks, patch JSON and the panel. Everything that
// plays (the voices, the brains, the space, the climates, the pads, the
// encoders) is in machines/rosee/PushRosee.hpp (Rack-free, tested). No
// musical decision here.
//
// Params: every control of the eight voices and of the space, in the order of
// machines/rosee/Params.hpp (voice v, control c = v * VP_COUNT + c, then the
// global controls), so that the Device pages, the automation lanes and a
// patch all name a control the same way.
//
// VOICE 1-8 (2026-10-27): a voice whose own output is cabled leaves the mix
// (L/R, what Push Core hears, the echo and the reverb), as FORET's tracks.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/Sidechain.hpp"
#include "../core/LianeBus.hpp"  // (v3 LIANE) the strikes of a LIANE
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"  // (2026-11-05) the routes of MOD in the patch
#include "../machines/rosee/PushRosee.hpp"
#include "../machines/atelier/SoundJson.hpp"
#include "../machines/rosee/Genres.hpp"  // (lot 0812C genre)
#include "../machines/rosee/RoseeClip.hpp"
#include "RackLinks.hpp"  // (lot2012 rosee4) CHORD FOLLOW: the chords' publisher

#include <memory>

using namespace push;
namespace foret { std::string sampleDocumentsFolder(); }

#ifdef PUSHRACK_APP
struct Rosee : Instrument, core::AllScenesMachine {
	ALL_SCENES_MODULE(*surface_, allIn(), allIn(), 0)
#else
struct Rosee : Instrument {
#endif
	// RATE after the table (core/Rate.hpp), then the controls added with the
	// unified charter (rosee::ExtParam), never moved. The assignable jacks
	// (core/ModIn.hpp, 2026-10-25) are added at the end of each list: the
	// amounts of MOD 1-4, the four MOD inputs, the two CV OUT. V/OCT
	// (2026-10-26) after the MOD inputs.
	core::DuckReport duckReport_;  // (lot22) "+M" in Core
	enum ParamId { RATE_PARAM = rosee::kParamCount, ENUMS(EXT_PARAM, rosee::E_COUNT), ENUMS(MODAMT_PARAM, core::kModIns),
	                ENUMS(SPACE_PARAM, rosee::SX_COUNT),  // (2026-11-05, son) HOLD, PING PONG, the 224's bass, the echo into the reverb
	                PARAMS_LEN };
	enum InputId { TRIG_INPUT, ENERGY_INPUT, ENUMS(MOD_INPUT, core::kModIns), VOCT_INPUT, EXT_INPUT, INPUTS_LEN };  // (v1-rosee) + EXT
	enum OutputId {
		LEFT_OUTPUT,
		RIGHT_OUTPUT,
		ENUMS(VOICE_OUTPUT, rosee::kVoices),
		ENUMS(GATE_OUTPUT, rosee::kVoices),
		ENUMS(PITCH_OUTPUT, rosee::kVoices),
		POLY_GATE_OUTPUT,
		POLY_PITCH_OUTPUT,
		POLY_VEL_OUTPUT,
		ENUMS(CVOUT_OUTPUT, core::kCvOuts),
		OUTPUTS_LEN
	};
	enum LightId { LIGHTS_LEN };

	static_assert((int) PARAMS_LEN == pushrosee::device::kRackParams, "one Rack param per control of Params.hpp");
	static_assert((int) MODAMT_PARAM == pushrosee::kModAmtId, "the amounts of MOD 1-4 after the charter's controls");
	static_assert((int) SPACE_PARAM == pushrosee::spxId(0), "(2026-11-05, son) the space's settings after the amounts");

	std::unique_ptr<pushrosee::Surface> surface_{new pushrosee::Surface};
	core::LianeHits::Reader lianeIn_;  // (v3 LIANE) the counts of the strikes a LIANE gives
	int block_ = 0;
	// The synths next door ([0] = left, [1] = right) that take ROSEE's notes
	// with no cable (Link, MACHINE), found again when they change.
	struct Side {
		int64_t seen = -2;
		Instrument* inst = nullptr;
		int voices = 0;
	};
	Side side_[2];

	Rosee() {
		prepareLyra(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f);
		// (v10) Its own dice: the seeds are not in the patch and started the same in every
		// module and at every opening (the same first GEN each time, the same engine).
		surface_->ultSerial = rack::random::u32() | 1u;
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		for (int id = 0; id < rosee::kParamCount; id++) {
			const rosee::ParamDef& d = rosee::paramDef(id);
			std::string name = id < rosee::kGlobalBase ? string::f("Voice %d: %s", id / rosee::VP_COUNT + 1, d.label) : std::string(d.label);
			if (d.kind == rosee::K_SWITCH) {
				std::vector<std::string> labels;
				int n = static_cast<int>(d.max - d.min) + 1;
				for (int i = 0; i < n; i++) {
					char buf[16];
					if (!core::deviceStepName(d.steps, i, buf, sizeof(buf)))
						std::snprintf(buf, sizeof(buf), "%d", i);
					labels.push_back(buf);
				}
				configSwitch(id, d.min, d.max, d.def, name, labels);
			}
			else if (d.kind == rosee::K_PERCENT)
				configParam(id, d.min, d.max, d.def, name, " %", 0.f, 100.f);
			else {
				configParam(id, d.min, d.max, d.def, name);
				if (d.kind == rosee::K_NUMBER)
					paramQuantities[id]->snapEnabled = true;
			}
		}
		{
			std::vector<std::string> rates(core::kRateNames, core::kRateNames + core::kRates);
			configSwitch(RATE_PARAM, 0.f, core::kRates - 1.f, static_cast<float>(core::RATE_NORMAL), "RATE", rates);
			getParamQuantity(RATE_PARAM)->description =
				"The clock of ROSEE (the brains, their 1/16 lines, the roll) against Core's: 1/4 TIME ... NORMAL ... QUAD. "
				"A change lands on Core's bar. On the Push: hold Double + a scene button, or Device > MACHINE next to MORPH. "
				"A climate stored by holding its scene button keeps its RATE.";
		}
		for (int e = 0; e < rosee::E_COUNT; e++) {
			const rosee::ParamDef& d = rosee::kExtParams[e];
			if (d.kind == rosee::K_SWITCH) {
				std::vector<std::string> labels;
				for (int i = 0; i <= static_cast<int>(d.max - d.min); i++) {
					char buf[16];
					if (!core::deviceStepName(d.steps, i, buf, sizeof(buf)))
						std::snprintf(buf, sizeof(buf), "%d", i);
					labels.push_back(buf);
				}
				configSwitch(EXT_PARAM + e, d.min, d.max, d.def, d.label, labels);
			}
			else
				configParam(EXT_PARAM + e, d.min, d.max, d.def, d.label, " %", 0.f, 100.f);
		}
		// (2026-11-05, son) The space's settings that were fixed in the code.
		for (int x = 0; x < rosee::SX_COUNT; x++) {
			const rosee::ParamDef& d = rosee::kSpaceParams[x];
			if (d.kind == rosee::K_SWITCH)
				configSwitch(SPACE_PARAM + x, d.min, d.max, d.def, d.label, {"off", "on"});
			else if (d.kind == rosee::K_PERCENT)
				configParam(SPACE_PARAM + x, d.min, d.max, d.def, d.label, " %", 0.f, 100.f);
			else
				configParam(SPACE_PARAM + x, d.min, d.max, d.def, d.label, "x");
		}
		getParamQuantity(EXT_PARAM + rosee::E_LINK)->description =
			"The notes of one voice (V1..V8) or of all eight (ALL) go to the PushRack synth next door, left or right, with no cable: "
			"each strike a new note with its velocity, a tie keeps it, the pressure of the pad goes with it. A cable in that synth's GATE wins.";
		getParamQuantity(EXT_PARAM + rosee::E_DUCK)->description =
			"The kick FORET publishes on the side-chain bus lowers all of ROSEE by this much (0 = nothing, the sound of before).";
		configInput(TRIG_INPUT, "TRIG: channel n strikes voice n (a mono cable: voice 1), above 1 V, at the voltage's velocity (10 V = full)");
		configInput(VOCT_INPUT, "V/OCT: channel n = the pitch of voice n at its strikes (a mono cable: voice 1), 1 V/oct, 0 V = C4");
		getInputInfo(VOCT_INPUT)->description =
			"Whoever strikes the voice (its brain, TRIG, a pad), it plays the jack's pitch, taken at the strike; a channel absent = "
			"that voice keeps its brain's note. Right click on the module: V/OCT replaces the note (the default) or transposes it "
			"(added to the brain's note, 1 V = an octave). No cable: nothing changes.";
		configInput(ENERGY_INPUT, "ENERGY: added to the weather, 10 V = the whole way (dew to storm), -10 V = back");
		configInput(EXT_INPUT, "EXT: a sound from elsewhere for the voices whose SOURCE is EXT (their From IN, or AUTO): the brain opens the gate on it, the body rings it on the note");
		configOutput(LEFT_OUTPUT, "Left");
		configOutput(RIGHT_OUTPUT, "Right");
		for (int v = 0; v < rosee::kVoices; v++) {
			configOutput(VOICE_OUTPUT + v, string::f("Voice %d (dry, before the space; the voice leaves the mix when cabled)", v + 1));
			configOutput(GATE_OUTPUT + v, string::f("Voice %d gate", v + 1));
			configOutput(PITCH_OUTPUT + v, string::f("Voice %d pitch (1 V/oct, 0 V = C4)", v + 1));
		}
		configOutput(POLY_GATE_OUTPUT, "Gates of the eight voices (poly)");
		configOutput(POLY_PITCH_OUTPUT, "Pitches of the eight voices (poly)");
		configOutput(POLY_VEL_OUTPUT, "Velocities of the eight voices (poly, 0-10 V)");
		getOutputInfo(POLY_VEL_OUTPUT)->description =
			"Channel n = the velocity of voice n's last strike (the weather counted), held until the next one: 10 V = full.";
		// The assignable jacks (core/ModIn.hpp): the target / source is chosen
		// with a right click on the jack (or its label), or at the Push (Device >
		// MOD 2/3 CV IN, 3/3 CV OUT).
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), "%", 0.f, 100.f)
			    ->description = "Depth of the MOD jack: +5 V at +100 % = the full range of the setting it aims at.";
			configInput(MOD_INPUT + i, string::f("MOD %d: adds to the setting chosen (right click on the jack: a voice, the voice chosen *, the machine), "
			"without moving its knob", i + 1));
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click on the jack): ENERGY, MORPH, gate / pitch / density of the voice "
			"chosen, a setting...", o + 1));
#ifdef PUSHRACK_APP
		// A new machine plays the eight stages of voice one. Start again stays empty.
		for (int i = 0; i < rosee::StepsBrain::length(surface_->vk(0)); ++i)
			surface_->st.seq[0].st[i].on = true;
		surface_->playAgain();
#endif
		writePanel();
	}

	// --- the panel is the surface's controls ---------------------------------------
	void readPanel() {
		for (int i = 0; i < rosee::kParamCount; i++)
			surface_->st.knob[i] = params[i].getValue();
		for (int e = 0; e < rosee::E_COUNT; e++)
			surface_->ext[e] = params[EXT_PARAM + e].getValue();
		for (int i = 0; i < core::kModIns; i++)
			surface_->mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		for (int x = 0; x < rosee::SX_COUNT; x++)
			surface_->spx[x] = params[SPACE_PARAM + x].getValue();
	}
	void writePanel() {
		for (int i = 0; i < rosee::kParamCount; i++)
			params[i].setValue(surface_->st.knob[i]);
		for (int e = 0; e < rosee::E_COUNT; e++)
			params[EXT_PARAM + e].setValue(surface_->ext[e]);
		for (int i = 0; i < core::kModIns; i++)
			params[MODAMT_PARAM + i].setValue(surface_->mod.a.amount[i]);
		for (int x = 0; x < rosee::SX_COUNT; x++)
			params[SPACE_PARAM + x].setValue(surface_->spx[x]);
		surface_->dirty = false;
	}

	pushrosee::Ctx context() const {
		pushrosee::Ctx c;
		c.scale = &scale();
		c.root = root();
		c.running = running();
		c.shift = shiftHeld();
		c.swing = swing();
		c.bpm = transport().bpm.load(std::memory_order_relaxed);
		c.hasCore = hasCore();
		return c;
	}

	// --- identity ------------------------------------------------------------------------
	const char* pushName() const override { return "Rosee"; }
	void onPanic() override { surface_->space.cutTails(); }  // the echo and the reverb emptied (the inserts are at each Stop)
	void onHush() override { surface_->hush(); }  // (lot36)
#ifdef PUSHRACK_APP
	bool appEmptyPlays() const override { return false; }  // (lot36) a new block of the arrangement
	void appSceneBlank(int scene) override { surface_->blankScene(scene); }
#endif
	PushColor pushColor() const override { return PushColor::Sky; }
	ButtonColor slotColor() const override { return ButtonColor::Green; }
	// (2026-11-04) Duplicate + Clip: the stages of the voice selected into
	// another machine, and back (machines/rosee/RoseeClip.hpp).
	bool stepsHas() const override { return true; }
	void stepsAbort() override { surface_->recTaps.armed = 0; }
#ifdef PUSHRACK_APP
	bool appSeqOff() const override { return surface_->resting; }  // (lot36)
	void appSeqOn() override { surface_->playAgain(); }
	int appPlaying() const override {  // in units, as stepsCopy()
		const auto& r = surface_->run[surface_->selected].steps;
		if (!r.started)
			return -1;
		int n = 0;
		for (int i = 0; i < r.pos && i < surface_->stepLen(); i++)
			n += surface_->seqSel().st[i].dur;
		return n;
	}
	appcore::NoteGrid appNotes() const override { return {48, push::kPadRows, 3}; }  // struck on the voice chosen
	int appTracks() const override { return pushrosee::kVoices; }
	int appTrack() const override { return surface_->selected; }
	void appTrackPick(int t) override {
		surface_->select(t);
		surface_->editor.panelElement.store(surface_->selected, std::memory_order_relaxed);
	}
	void appTrackName(int t, char* out, size_t size) const override {
		char n[12];
		surface_->voiceName(t, n, sizeof(n));
		std::snprintf(out, size, "%d  %s", t + 1, n);
	}
#endif
	core::StepTarget stepsTarget() const override { return pushrosee::clipTarget(); }
	bool stepsCopy(core::StepClip& out, char* why, size_t whySize) override {
		if (!surface_->dirty)
			readPanel();
		surface_->ctx.scale = &scale();
		surface_->ctx.root = root();
		return pushrosee::clipCopy(*surface_, out, why, whySize);
	}
	bool stepsPaste(const core::StepClip& in, char* why, size_t whySize) override {
		(void) why;
		(void) whySize;
		if (!surface_->dirty)
			readPanel();
		surface_->ctx.scale = &scale();
		surface_->ctx.root = root();
		return pushrosee::clipPaste(*surface_, in);
	}
	// (souris) Copy, Paste, Double, Clear pattern, or the voice alone (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN | core::PC_TRACK; }
	int patternTrack() const override { return surface_->view().sel; }
	void patternTrackName(int t, char* out, size_t size) const override { std::snprintf(out, size, "voice %d", t + 1); }
	int patternCopied(bool track) const override {
		return track ? core::patternBoard<pushrosee::VoiceWhole>().steps() : core::patternBoard<pushrosee::PatternWhole>().steps();
	}
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override {
		if (!surface_->dirty)
			readPanel();
		return pushrosee::patternDo(*surface_, a, said, size);
	}

	// --- the grammar ---------------------------------------------------------------------
	const char* playDirElsewhere() const override { return "ROSEE: DIR of a STEPS brain"; }  // (reanalyse 4, manques)
	core::ChainLink* chainLinks(int& n) override {  // (reanalyse 4, manques) "?" chains
		n = static_cast<int>(sizeof(surface_->chain.link) / sizeof(surface_->chain.link[0]));
		return surface_->chain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(surface_->chain.link) / sizeof(surface_->chain.link[0]));
		return core::chainAnyDue(surface_->chain);
	}
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override {
		if (t.ref >= 0 && t.ref < PARAMS_LEN)
			return t.ref;
		int fx, k;
		if (pushrosee::isInsId(t.ref) && !(pushrosee::Surface::insAt(t.ref, fx, k) && fx == surface_->ins.s.fx))
			return -1;  // of an effect that is not there
		return pushrosee::Surface::autoLaneOf(t.ref);
	}
#endif
	int autoTarget(int encoder) const override {
		int id = surface_->heardId(encoder >= 0 && encoder < kEncoders ? surface_->encoderParam(encoder) : -1);  // what the encoder turns
		if (id >= PARAMS_LEN)  // (r1) the source, the sends, the insert's settings: a lane of their own
			return pushrosee::Surface::autoLaneOf(id);
		return id;
	}
	// (r1, modulation.md n. 2) The lanes beyond the Rack params (pushrosee::kAutoVirt + id).
	float autoRead(int target) const override {
		if (pushrosee::Surface::autoOwn(target))
			return surface_->autoGet(target);
		return Instrument::autoRead(target);
	}
	float* tempCell(int t) override { return t < rosee::kParamCount ? &surface_->st.knob[t] : nullptr; }  // (corrjeu) TEMP
	void autoWrite(int target, float value) override {
		if (pushrosee::Surface::autoOwn(target)) {
			surface_->autoSet(target, value);
			return;
		}
		Instrument::autoWrite(target, value);
	}
	// (r2, bugs.md B2) The lanes past the Rack params: their default (double
	// tap) and their name ("V3 Source", not "PARAM"; the macros' list too).
	float autoDefault(int target) const override {
		if (pushrosee::Surface::autoOwn(target))
			return surface_->autoDefaultNow(target);
		return Instrument::autoDefault(target);
	}
	void autoName(int target, char* out, size_t size) const override {
		if (pushrosee::Surface::autoOwn(target))
			pushrosee::Surface::autoNameOf(target, out, size);
		else
			Instrument::autoName(target, out, size);
	}
	int autoNameLine() const override { return 1; }
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }  // Record = Catch
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	int latchState() const override { return surface_->pedalFreeze ? 1 : 0; }
	void latchToggle() override { surface_->pedal(!surface_->pedalFreeze); }
	// The LIVE page (core/Live.hpp): the eight encoders of Note, for Push
	// Core's console and the panel.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }  // page 2 of Core's deck (core/Live.hpp)
	const core::ModTable* modTableOf() const override { return &pushrosee::modTable(); }
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }  // (2026-11-05) MOD by gesture
	void liveTurn(int slot, int delta, bool fine) override {
		if (!surface_->dirty)
			readPanel();
		surface_->liveEncoder(slot, delta, fine);
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}
	// The eight tabs of the unified charter (core/Tabs.hpp), drawn by the
	// surface: Device = the next sub-page of the tab, Add Effect = FX.
	// (ULTIME) The layout's tabs: Core sees its flat pages.
	int ownDevicePages() const override { return 1 + surface_->tabs().total(); }
	int ownDevicePageShown() const override { return surface_->devicePageFlat(); }
	void ownDevicePage(int page) override {
		// (ultime v2_b) Add Effect on FX SEND/DUCK: the insert of Core's channel (Shift: INSERT 2).
		if (page == 0xFD && surface_->addEffectCore(shiftHeld())) {
			askChannelInsert(surface_->channelInsertAsk == 2 ? 1 : 0);
			surface_->channelInsertAsk = 0;
			return;
		}
		surface_->devicePageFromCore(page);
	}
	const char* subPageNames(int tab) const override {
		if (tab == core::TAB_FILTRE)
			return "GATE|MODEL|ENVDRV|FOLD";
		if (tab == core::TAB_AMPLI)
			return "AMPENV|MIX|DROP|VOLUME";
		return nullptr;
	}
	int autoSteps(int target) const override {
		if (target >= pushrosee::Surface::kAutoVirt) {
			const int ref = target - pushrosee::Surface::kAutoVirt;
			if (pushrosee::isShapeRef(ref)) {
				const auto& d = core::shape::kDefs[(ref - pushrosee::kEditShape) % core::shape::SH_COUNT];
				return d.steps ? static_cast<int>(d.max - d.min) : 0;
			}
		}
		return Instrument::autoSteps(target);
	}
	const core::TabSet* deviceTabs() const override { return &surface_->tabs(); }
	/// (dekel vue) FX REVERB/ECHO/DUCK up: Device = CORE FX (core/SharedFxPage.hpp).
	int sendDuckPage() const override { return surface_->flatOf(pushrosee::DPX_SENDDUCK); }
	// The bank of its own (User, core/UserBank.hpp): the climate as it plays, in
	// <Rack user folder>/PushRack/user/Rosee/.
	const char* userFolder() const override { return "Rosee"; }
	void userCapture() override {
		readPanel();
		surface_->userCapture();
	}
	void writeBank(json_t* rootJ) {
		auto& host = surface_->whole;
		const int count = host.count.load();
		if (count) {
			json_t* list = json_array();
			for (int i = 0; i < count; ++i) {
				const auto& s = host.bank[i];
				json_t* item = json_object();
				atelier::writeSound(item,[&](const atelier::Sound& a,int j){ return host.paths.at(a.user[j]); },s.s,s.style,s.family,s.seed);
				json_object_set_new(item,"name",json_string(s.name));
				json_object_set_new(item,"sample",json_string(host.paths.at(s.sample).c_str()));
				json_array_append_new(list,item);
			}
			json_object_set_new(rootJ,"roseeAtelier",list);
		}
	}
	void readSlot(json_t* item,int i) {
		auto& host = surface_->whole;
		auto& s = host.bank[i];
		int style = 0, family = 0;
		atelier::readSound(item,[&](const std::string& path){ return host.paths.intern(path); },s.s,style,family,s.seed);
		s.style = style;
		s.family = family;
		s.full = 1;
		s.setName(json_string_value(json_object_get(item,"name")));
		const char* file = json_string_value(json_object_get(item,"sample"));
		s.sample = host.paths.intern(file ? file : "");
		s.s.fx.sane();
		host.place[i] = rosee::Whole::imported; // imported, no SEND gesture
	}
	// Imported scenes can name slots already occupied in this instrument. Only
	// append sounds the scene plays, remapping the references and stage locks.
	bool importBank(json_t* rootJ) {
		auto& host = surface_->whole;
		auto& c = surface_->userIn;
		json_t* list = json_object_get(rootJ,"roseeAtelier");
		int map[rosee::kReceived] = {};
		auto remap = [&](int row,bool apply) {
			if (row < rosee::RECEIVED) return row;
			const int i = row-rosee::RECEIVED;
			if (i >= rosee::kReceived) return -1;
			if (!apply) map[i] = -1;
			return apply ? rosee::RECEIVED + map[i]-1 : row;
		};
		auto refs = [&](bool apply) {
			for (int v = 0; v < rosee::kVoices; ++v) {
				float* b = c.vx[v].bank;
				int k = static_cast<int>(b[rosee::BANK]);
				if (k > 0) b[rosee::BANK] = remap(rosee::RECEIVED+k-1,apply)-rosee::RECEIVED+1;
				b[rosee::MAIN] = remap(static_cast<int>(b[rosee::MAIN])-1,apply)+1;
				for (auto& step : c.seq[v].st) {
					const int at = step.lockOf(rosee::vxLockId(rosee::VX_BANK));
					if (at >= 0) {
						int row = remap(step.lockVal[at],apply);
						if (row < 0) return false;
						step.lockVal[at] = static_cast<uint8_t>(row);
					}
				}
			}
			return true;
		};
		if (!refs(false)) return false;
		std::lock_guard<std::mutex> guard(host.writer);
		int n = host.count.load();
		json_t* existing = json_object();
		writeBank(existing);
		json_t* saved = json_object_get(existing,"roseeAtelier");
		bool ok = true;
		for (int i = 0; i < rosee::kReceived && ok; ++i) if (map[i]) {
			json_t* item = json_array_get(list,i);
			if (!json_is_object(item)) { ok = false; break; }
			for (int j = 0; j < host.count.load(); ++j)
				if (json_equal(item,json_array_get(saved,j))) { map[i] = j+1; break; }
			if (map[i] < 0) {
				if (n >= rosee::kReceived) { ok = false; break; }
				readSlot(item,n);
				map[i] = ++n;
			}
		}
		json_decref(existing);
		if (!ok || !refs(true)) return false;
		host.count.store(n);
		return true;
	}
	json_t* userEncode() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Rosee"));
		writeBank(rootJ);
		json_object_set_new(rootJ, "climate", json_string(pushrosee::Surface::climateText(surface_->userSnap).c_str()));
		char ins[core::kInsertTextMax];
		surface_->userSnap.ins.write(ins, sizeof(ins));
		json_object_set_new(rootJ, "insert", json_string(ins));  // core/Insert.hpp, by key
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* text = json_object_get(rootJ, "climate");
		if (!machine || std::string(json_string_value(machine) ? json_string_value(machine) : "") != "Rosee" || !text)
			return false;
		if (!pushrosee::Surface::climateFromText(json_string_value(text), surface_->userIn))
			return false;
		if (!importBank(rootJ)) return false;
		// A climate saved before the insert: none.
		json_t* ins = json_object_get(rootJ, "insert");
		surface_->userIn.ins.read(json_is_string(ins) ? json_string_value(ins) : "");
		return true;
	}
	void userApply() override {
		readPanel();
		surface_->userApply();
		writePanel();
	}
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_->legend(l, shiftLayer);
		return !l.empty();
	}
	// Browse: the eight climates, then the sound starting points of the voice.
	int browseCount() const override { return pushrosee::Surface::browseCount(); }
	int browseCurrent() const override { return surface_->browseCurrent(); }
	const char* browseWhat() const override { return "CLIMATE"; }
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const override {
		surface_->browseItem(index, id, idSize, name, nameSize);
	}
	// (FINAL) The factory climates first, then the scenes, the sounds, Plonk (the surface names its pages).
	void browsePageName(int page, char* out, size_t size) const override { surface_->browsePageName(page, out, size); }
	bool browseGap(int index) const override { return pushrosee::Surface::browseGap(index); }
	// (lot 0812C genre) The genres (rosee/Genres.hpp); GEN's style follows.
	uint32_t browseGenres(int index) const override { return pushrosee::browseGenres(index); }
	int browseGenreOfGen() const override { return core::genreOfStyleNow(rosee::gen::kStyleNames, rosee::gen::ST_COUNT, surface_->ult.gen.style); }
	void browseGenrePick(int g) override {
		const int st = core::genreStyleFor(g, rosee::gen::kStyleNames, rosee::gen::ST_COUNT, surface_->ult.gen.style);
		if (st < 0 || st == surface_->ult.gen.style)
			return;
		surface_->ult.gen.style = static_cast<decltype(surface_->ult.gen.style)>(st);
		surface_->guide.say("GEN style: %s", rosee::gen::kStyleNames[st]);
	}
	void browseLoad(int index) override {
		surface_->browseLoad(index);
	}
	// Session: the climates are the patterns ((patterns32) 32, one per rack scene).
	int patternCount() const override { return pushrosee::kClimates; }
	int currentPattern() const override { return surface_->resting ? -1 : surface_->climate; }
	int queuedPattern() const override { return surface_->pending; }
	int chainBarsLeft() const override {  // (corrjeu) LAST
		const int left = surface_->chain.playing == surface_->climate ? surface_->chain.passesLeft() : 0;
		return left > 0 && !surface_->cleared[surface_->chain.goesTo()] ? left : 0;
	}
	uint32_t usedPatterns() const override { return surface_->usedClimates(); }
	void selectPattern(int p) override { surface_->sessionClimate(p); }
	// "Nothing" in a scene (2026-11-02): the brains stop, the voices ring out.
	bool patternStops() const override { return true; }
	void stopPattern() override { surface_->rest(); }
	void launchPattern(int p) override {
		syncRate();
		surface_->goClimateOnBar(p, currentTick());  // on Core's bar, with its RATE
		syncRate();
	}
	// --- FREEZE (core/MachineFreeze.hpp, 22/11) ----------------------------------------
	// (Not the FREEZE of a voice, which loops its strikes: this one stops the
	// computing of the voices and plays a tape of the whole machine.)
	bool freezeHas() const override { return true; }
	/// A catch that plays: its bars; else four bars of the climate (its brains
	/// are chance: the tape repeats four bars of it).
	int64_t freezeLoopTicks() const override {
		const pushrosee::Surface& s = *surface_;
		int bars = s.st.caught ? s.catchBars() : 4;
		return static_cast<int64_t>(bars) * core::meter::ticksPerBar();  // (lot2012 mesure2b) bars of the meter
	}
	/// (lot0212) A route of MOD on the routes' LFO: its cycle on the tempo.
	void freezeMods(core::FreezeMods& m) const override { surface_->mod.freezeRouteLfo(surface_->routeLfo, m); }

	// RATE (core/Rate.hpp): Double held + scene button, or Device > CLIMATE.
	int rateParam() const override { return RATE_PARAM; }
	int ratePlaying() const override { return surface_->rateNow(); }
	float rateSeen_ = static_cast<float>(core::RATE_NORMAL);
	/// The RATE param and the surface's: a move of either is the other's.
	void syncRate() {
		float v = params[RATE_PARAM].getValue();
		if (v != rateSeen_)
			surface_->rateKnob = core::rateOf(v);
		else if (core::rateOf(v) != surface_->rateKnob)
			params[RATE_PARAM].setValue(static_cast<float>(surface_->rateKnob));
		rateSeen_ = params[RATE_PARAM].getValue();
	}

	void onFocusChanged(bool f) override {
		if (!f)
			surface_->releaseAll();
	}
	void onTick(int64_t tick) override {
		syncRate();
		surface_->notesOff = notesOff.load(std::memory_order_relaxed);  // (corr2 melodie, M1) the step of the bar knows it
		surface_->onTick(tick, context());
		syncRate();  // a climate that landed brought its RATE
	}
	// Rack transitions and rack ENERGY of the Session page (core/Transition.hpp).
	void onTransition(int kind, float progress) override { surface_->transition(kind, progress); }
	void onRackEnergy(float offset) override { surface_->rackEnergy(offset); }
	// (2026-11-05) wave 4: the rack crossfader (core/RackXfade.hpp): the
	// climate that plays slides to its climate in rack scene B (the panel
	// follows: the surface is dirty, written back at the next block).
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override {
		if (!surface_->dirty)
			readPanel();
		surface_->rackXfade(pattern, x);
	}
	void onRackXfadeEnd(int how) override {
		if (!surface_->dirty)
			readPanel();
		surface_->rackXfadeEnd(how);
	}
	/// (2026-11-05, the live batch) The rack FILL of Session (Accent held): as
	/// Shift + Accent held, the weather and the density up while held.
	void onRackFill(bool on) override { surface_->rackFillOn = on; }
	/// Select + scene from Push Core: climate n as it was stored by hand.
	bool reloadStoredScene(int scene) override {
		if (!surface_->dirty)
			readPanel();
		bool ok = surface_->reloadScene(scene);
		syncRate();
		return ok;
	}
	// (lot 0812) Duplicate + a rack scene on the Session page: a real copy.
	bool rackCopyHas() const override { return true; }
	bool rackCopyFromHas() const override { return true; }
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
	void rackCopyScene(int scene) override {
		if (!surface_->dirty)
			readPanel();
		surface_->copyScene(scene);
		syncRate();
	}
	void onTransportReset() override { surface_->onTransportReset(); }
	void prepareLyra(float rate) {
		surface_->lyra.eng.prepare(rate);
		surface_->lyra.fx.prepare(rate);
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		prepareLyra(e.sampleRate);
		surface_->setSampleRate(e.sampleRate);
	}

#ifdef PUSHRACK_APP
	/// (app, all scenes) The panel and the surface alike, whichever moved last.
	void allIn() {
		if (surface_->dirty)
			writePanel();
		else
			readPanel();
	}
#endif
	void onPushEvent(const PushEvent& e) override {
		if (!surface_->dirty)
			readPanel();
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e, context());
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { surface_->captureKept(s); });
		syncRate();  // RATE turned on MACHINE
	}

	/// Link (MACHINE): ROSEE's notes to the synths next door, no cable.
	void driveNeighbours(const ProcessArgs& args) {
		for (int s = 0; s < 2; s++) {
			Side& sd = side_[s];
			Module* m = s == 0 ? leftExpander.module : rightExpander.module;
			int64_t there = m ? m->id : -1;
			if (there != sd.seen) {
				sd.seen = there;
				sd.inst = dynamic_cast<Instrument*>(m);
				sd.voices = sd.inst ? sd.inst->linkVoices() : 0;
				if (sd.voices <= 0)
					sd.inst = nullptr;
			}
			if (!m || !sd.inst)
				continue;
			core::NoteFrame f;
			// (FINAL) LINK TO (MOD 1/3 encoder 7): both neighbours (as before), or one.
			int side = surface_->fin.linkSide;
			bool here = side == pushrosee::LS_BOTH || (s == 0 ? side == pushrosee::LS_LEFT : side == pushrosee::LS_RIGHT);
			if (here && surface_->linkFrame(f, sd.voices))
				sd.inst->noteLink.write(args.frame, id, f, sd.voices > 1 ? core::NoteLink::Chords : core::NoteLink::Lead, "ROSEE");
			else
				sd.inst->noteLink.drop(id);
		}
	}

	// (v1-rosee) EXT: the jack, the machines of the rack (core::VoiceBus), the
	// instruments of the Push's slots (their core::AudioLink, as RECOLTE's
	// sources); only the places the surface asks for (Surface::extWant).
	int64_t extSeen_[core::VB_COUNT] = {};
	int extSame_[core::VB_COUNT] = {};
	core::Registry::Ref extSlotRef_[16] = {};
	int extScan_ = 0;
	void readExt(const ProcessArgs& args, pushrosee::Ctx& c) {
		c.extWired = inputs[EXT_INPUT].isConnected();
		uint32_t want = surface_->extWant;
		if (--extScan_ <= 0) {  // the slots' instruments, twice a second (their names for the display)
			extScan_ = static_cast<int>(args.sampleRate / 2.f);
			core::Registry& reg = core::Registry::get();
			for (int k = 0; k < 16; k++) {
				extSlotRef_[k] = 0;
				surface_->slotName[k][0] = 0;
			}
			reg.forEach([&](Instrument* inst) {
				int sl = inst->slot.load(std::memory_order_relaxed);
				if (inst != this && sl >= 0 && sl < 16) {
					extSlotRef_[sl] = reg.refOf(inst);
					std::snprintf(surface_->slotName[sl], sizeof(surface_->slotName[sl]), "%s", inst->pushName());
				}
			});
		}
		if (!want)
			return;
		if (want & (1u << rosee::EF_IN)) {
			c.ext[rosee::EF_IN] = c.extWired ? inputs[EXT_INPUT].getVoltageSum() : 0.f;
			c.extOk[rosee::EF_IN] = c.extWired;
		}
		core::VoiceBus& bus = core::VoiceBus::get();
		for (int p = rosee::EF_FORET; p < rosee::EF_COUNT; p++) {
			if (!rosee::extBusPlace(p) || !(want & (1u << p)))  // (v2-spore) SPORE too
				continue;
			int cell = rosee::extBusCell(p);
			float l = 0.f, r = 0.f;
			if (cell >= 0 && cell < core::VB_COUNT && bus.read(cell, l, r, extSeen_[cell], extSame_[cell])) {
				c.ext[p] = 0.5f * (l + r);
				c.extOk[p] = true;
			}
		}
		core::Registry& reg = core::Registry::get();
		for (int k = 0; k < 16; k++) {
			int p = rosee::EF_SLOT1 + k;
			if (!(want & (1u << p)) || !extSlotRef_[k])
				continue;
			Instrument* src = reg.resolve(extSlotRef_[k]);
			float l = 0.f, r = 0.f;
			if (src && src != this && !src->audioLink.patched.load(std::memory_order_relaxed) && src->audioLink.read(args.frame - 1, l, r)) {
				c.ext[p] = 0.5f * (l + r);
				c.extOk[p] = true;
			}
		}
	}

	// (lot2012 rosee4) CHORD FOLLOW (MACHINE SETUP encoder 1): the chord of the
	// publisher RACINE's AUTO finds (a CANOPEE, else a Push Chords, else the
	// first one), found again four times a second; the last chord heard is
	// kept while it publishes (as Racine.cpp readChord).
	int64_t chordFrom_ = -1;
	int chordScan_ = 0;
	core::ChordNow chordLast_;
	void readChord(const ProcessArgs& args, core::ChordNow& out) {
		if (surface_->fin.chordFollow == pushrosee::CHF_OFF) {
			out = core::ChordNow();
			chordLast_ = core::ChordNow();
			chordScan_ = 0;
			return;
		}
		if (--chordScan_ <= 0) {
			chordScan_ = static_cast<int>(args.sampleRate / 4.f);
			int64_t best = links::harmonyPublisher(args.frame, core::CS_AUTO);
			if (best != chordFrom_)
				chordLast_ = core::ChordNow();
			chordFrom_ = best;
		}
		core::HarmonyFrame f;
		if (chordFrom_ < 0 || !core::HarmonyBus::get().readFrom(chordFrom_, args.frame, f))
			chordLast_ = core::ChordNow();
		else if (f.chord && f.any()) {
			chordLast_.on = true;
			chordLast_.mask = f.mask;
			chordLast_.root = f.rootPc;
		}
		out = chordLast_;
	}

	void processAudio(const ProcessArgs& args) override {
		surface_->notesOff = notesOff.load(std::memory_order_relaxed);  // (corr2 melodie, M1) Core's musical mute
		surface_->setSampleRate(args.sampleRate);
		if (++block_ >= pushrosee::kBlock) {
			block_ = 0;
			if (surface_->dirty)
				writePanel();
			else
				readPanel();
		}
		syncRate();
		pushrosee::Ctx c = context();
		readChord(args, c.chord);  // (lot2012 rosee4) CHORD FOLLOW
		// The side-chain bus (FORET's kick) for Duck, the ENERGY jack.
		c.sidechain = core::SidechainBus::get().read(args.frame);
		c.energyCv = inputs[ENERGY_INPUT].isConnected() ? math::clamp(inputs[ENERGY_INPUT].getVoltage() / 10.f, -1.f, 1.f) : 0.f;
		// The MOD jacks, the CV OUT cabled, a choice made by a right click.
		for (int i = 0; i < core::kModIns; i++) {
			c.modWired[i] = inputs[MOD_INPUT + i].isConnected();
			c.mod[i] = inputs[MOD_INPUT + i].getVoltage();
		}
		for (int o = 0; o < core::kCvOuts; o++)
			c.cvOutWired[o] = outputs[CVOUT_OUTPUT + o].isConnected();
		// A VOICE output cabled: that voice leaves the mix (as FORET's tracks).
		for (int v = 0; v < rosee::kVoices; v++)
			c.voiceOut[v] = outputs[VOICE_OUTPUT + v].isConnected();
		surface_->takeModAsk();
		// The panel's edits of the sequencer (RoseeFacade.hpp): the params read
		// first, as before a Push event; each edit has its Undo.
		surface_->takePanelEdits([this] {
			if (!surface_->dirty)
				readPanel();
		});
		// The editor of the panel (core/Editor.hpp): values, locks, insert,
		// amounts, buttons, scenes, each with its Undo; SAVE = User.
		surface_->takeEditorAsks([this] {
			if (!surface_->dirty)
				readPanel();
		});
		// (v3 LIANE) The strikes of a LIANE (core/LianeBus.hpp): voice n struck now
		// on the degree it gives, as a pad of the keyboard would (not recorded).
		for (int v = 0; v < rosee::kVoices && v < core::kLianeLanes; v++) {
			float lv = 0.f;
			int ld = 0;
			if (core::LianeHits::get().take(core::LianeHits::LH_ROSEE, lianeIn_, v, lv, ld) && !freezeEngineOff())
				surface_->lianeStrike(v, ld, lv);
		}
		if (surface_->userSaveAsked) {
			surface_->userSaveAsked = false;
			if (userBank_.saving())
				flash("USER: still writing the last one");
			else {
				userCapture();
				userBank_.askSave();
				flash("USER: saving...");
			}
		}
		// V/OCT (2026-10-26): channel n = the pitch of voice n at its next
		// strikes, read before TRIG so that a trigger takes the pitch beside it.
		{
			float vo[rosee::kVoices] = {};
			int vn = 0;
			if (inputs[VOCT_INPUT].isConnected()) {
				vn = std::min(inputs[VOCT_INPUT].getChannels(), rosee::kVoices);
				for (int v = 0; v < vn; v++)
					vo[v] = inputs[VOCT_INPUT].getVoltage(v);
			}
			surface_->setVOct(vn, vo);
		}
		// TRIG: channel n strikes voice n on a rising edge.
		if (inputs[TRIG_INPUT].isConnected()) {
			int n = std::min(inputs[TRIG_INPUT].getChannels(), rosee::kVoices);
			for (int v = 0; v < n; v++) {
				float u = inputs[TRIG_INPUT].getVoltage(v);
				bool high = u > 1.f;
				if (high && !surface_->run[v].trigHigh)
					surface_->trigger(v, math::clamp(u / 10.f, 0.1f, 1.f));
				surface_->run[v].trigHigh = high;
			}
		}
		readExt(args, c);  // (v1-rosee) EXT: the sounds from elsewhere the voices take
		surface_->engineFrozen = freezeEngineOff();  // (freeze, 22/11) FROZEN: the tape plays
		pushrosee::Surface::Out o = surface_->process(c);
		duckReport_(id, args.frame, surface_->duckEnv);
		driveNeighbours(args);
		float l = voiceOn() ? o.left : 0.f, r = voiceOn() ? o.right : 0.f;
		outputs[LEFT_OUTPUT].setVoltage(l);
		outputs[RIGHT_OUTPUT].setVoltage(r);
		outputs[POLY_GATE_OUTPUT].setChannels(rosee::kVoices);
		outputs[POLY_PITCH_OUTPUT].setChannels(rosee::kVoices);
		outputs[POLY_VEL_OUTPUT].setChannels(rosee::kVoices);
		for (int k = 0; k < core::kCvOuts; k++)
			outputs[CVOUT_OUTPUT + k].setVoltage(o.cvOut[k]);
		for (int v = 0; v < rosee::kVoices; v++) {
			outputs[VOICE_OUTPUT + v].setVoltage(voiceOn() ? o.voice[v] : 0.f);
			outputs[GATE_OUTPUT + v].setVoltage(o.gate[v]);
			outputs[PITCH_OUTPUT + v].setVoltage(o.pitch[v]);
			outputs[POLY_GATE_OUTPUT].setVoltage(o.gate[v], v);
			outputs[POLY_PITCH_OUTPUT].setVoltage(o.pitch[v], v);
			outputs[POLY_VEL_OUTPUT].setVoltage(o.vel[v], v);
		}
		// No cable in L or R: Push Core mixes ROSÉE by itself.
		shareAudio(args, l, r, outputs[LEFT_OUTPUT].isConnected() || outputs[RIGHT_OUTPUT].isConnected());
		// (2026-11-05) Each voice's SEND A / SEND B to Core's shared reverb / echo.
		if (voiceOn())
			shareSends(args, surface_->coreAL, surface_->coreAR, surface_->coreBL, surface_->coreBR, surface_->coreCL, surface_->coreCR, surface_->coreDL,
			           surface_->coreDR);  // (v1 coherence) + C, D
		else
			shareSends(args, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
	}

	void render(core::Canvas& c) override {
		surface_->render(c);
		const pushrosee::View& v = surface_->view();
		setStatus("%s  %s%s", v.climateName, v.word, v.caught ? "  CAUGHT" : "");
	}

	void onReset() override {
		// A new surface at the same address: the panel's jacks keep their
		// pointer to its MOD jacks (core::ModIn).
		pushrosee::Surface* fresh = surface_.get();
		neurotable::Worker::get().remove(&fresh->sentHost.shelf);  // (corr 2212) the worker lets the shelf go before it dies
		fresh->~Surface();
		new (fresh) pushrosee::Surface;
		fresh->sendId = id;
		fresh->whole.documents = foret::sampleDocumentsFolder();
		fresh->whole.factory = asset::plugin(pluginInstance,"res/wavetables");
		fresh->whole.store = getPatchStorageDirectory();
		fresh->whole.start(id);
		neurotable::Worker::get().add(&fresh->sentHost.shelf);
		const float rate = APP && APP->engine ? APP->engine->getSampleRate() : 48000.f;
		prepareLyra(rate);
		surface_->setSampleRate(rate);
		writePanel();
	}

	// --- the patch ---------------------------------------------------------------------
	// The params are every control (Rack saves them). What they do not hold
	// (the sequences, the seeds, the stored climates, the caught loop, the
	// mutes) is one line of text written by the surface (PushRosee.hpp, save()
	// and load(), tested), versioned.
	// --- (lot2012 rosee5) the tables ATELIER sent the voices: the worker reads and makes them ---
	~Rosee() override { neurotable::Worker::get().remove(&surface_->sentHost.shelf); }
	/// (1.7) SEND of ATELIER: its voices, each receiving the full sound.
	int sendPlaces() const override { return pushrosee::kVoices; }
	void sendPlace(int i, core::SendPlace& p) const override {
		p.set(i, onde::SEND_ROSEE, core::SW_WHOLE, "VOICE", i + 1, "V");
		char n[12];
		surface_->voiceName(i, n, sizeof(n));
		p.holds(std::strncmp(n, "voice", 5) ? n : "");
		p.empty = false;  // a voice always plays something
	}
	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		surface_->sendId = id;
		surface_->whole.documents = foret::sampleDocumentsFolder();
		surface_->whole.factory = asset::plugin(pluginInstance,"res/wavetables");
		surface_->whole.store = getPatchStorageDirectory();
		surface_->whole.start(id);
		neurotable::Worker::get().add(&surface_->sentHost.shelf);
	}
	void onSave(const SaveEvent& e) override {
		Instrument::onSave(e);
		for (auto& lane : surface_->whole.lane)
			if (auto* deck = lane.ready.load())
				if (deck->a.shelf->anything()) deck->a.shelf->save(createPatchStorageDirectory());
	}
	void onRemove(const RemoveEvent& e) override {
		surface_->whole.stop();
		neurotable::Worker::get().remove(&surface_->sentHost.shelf);
		Instrument::onRemove(e);
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "voice", voiceToJson());
		writeBank(rootJ);
		std::string text;
		surface_->save(text);
		json_object_set_new(rootJ, "rosee", json_stringn(text.c_str(), text.size()));
		if (!surface_->sentPool.empty())  // (lot2012 rosee5) the files and drawings ATELIER sent; absent = none
			json_object_set_new(rootJ, "roseeSent", json_string(surface_->sentPool.text().c_str()));
		// The insert (core/Insert.hpp), by key: now and in each climate.
		char insText[core::kInsertTextMax];
		surface_->ins.s.write(insText, sizeof(insText));
		json_object_set_new(rootJ, "insert", json_string(insText));
		json_t* sceneIns = json_array();
		for (int i = 0; i < surface_->savedClimates(); i++) {  // (patterns32) a light patch
			surface_->slot[i].ins.write(insText, sizeof(insText));
			json_array_append_new(sceneIns, json_string(insText));
		}
		json_object_set_new(rootJ, "sceneInserts", sceneIns);
		// (v1-rosee) The voices' inserts, by key: absent when none has one (a patch of before).
		{
			static const core::InsertState kNone;
			bool any = false;
			for (const core::Insert& vi : surface_->vins)
				any = any || vi.s != kNone;
			if (any) {
				json_t* vIns = json_array();
				for (const core::Insert& vi : surface_->vins) {
					vi.s.write(insText, sizeof(insText));
					json_array_append_new(vIns, json_string(insText));
				}
				json_object_set_new(rootJ, "voiceInserts", vIns);
			}
		}
		// The assignable jacks, by the key of their target (core/ModIn.hpp):
		// absent = nothing assigned (a patch of before).
		const core::ModTable& mt = pushrosee::modTable();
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
		// The editor of the panel: follow the Push, the tab and voice shown
		// (absent in a patch of before: the panel's first tab, not following).
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(surface_->editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(surface_->editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(surface_->editor.panelElement.load()));
		json_object_set_new(rootJ, "editor", ed);
		// The V/OCT jack's mode (2026-10-26): 0 replaces the note, 1 transposes it.
		json_object_set_new(rootJ, "vOctMode", json_integer(surface_->vOctMode));
		// (2026-11-04) The chain of the climates (core/SceneChain.hpp): absent = none.
		char chainText[core::kChainTextMax];
		surface_->chain.toText(chainText, sizeof(chainText));
		if (chainText[0])
			json_object_set_new(rootJ, "sceneChain", json_string(chainText));
		// (ULTIME) The LFO of the routes (MOD JEU / LFO): absent = the sine of one bar.
		if (!surface_->routeLfo.isDefault())
			json_object_set_new(rootJ, "routeLfo", json_integer(surface_->routeLfo.pack()));
		{  // (corrlis) the level of a GEN still sought; absent: none
			const std::string level = surface_->levelSave();
			if (!level.empty())
				json_object_set_new(rootJ, "genLevel", json_string(level.c_str()));
		}
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		voiceFromJson(rootJ);
		auto& host = surface_->whole;
		const bool resume = host.running();
		host.stop();
		json_t* list = json_object_get(rootJ,"roseeAtelier");
		const int n = std::min<int>(rosee::kReceived,static_cast<int>(json_array_size(list)));
		for (int i = 0; i < n; ++i) {
			readSlot(json_array_get(list,i),i);
		}
		host.read = n;
		host.count.store(n);
		for (auto& lane : host.lane) { lane.off(); lane.loaded = -1; lane.pending = -1; }
		if (resume) host.start(id);
		readPanel();  // Module::fromJson has set the params already
		if (json_t* v = json_object_get(rootJ, "rosee"))
			surface_->load(json_string_value(v));
		{  // (lot2012 rosee5) the files and drawings ATELIER sent; absent = none
			json_t* sj = json_object_get(rootJ, "roseeSent");
			surface_->sentPool.fromText(json_is_string(sj) ? json_string_value(sj) : "");
			surface_->sentRecheck = true;
		}
		// The insert: a patch from before it has none, nor its climates.
		json_t* insJ = json_object_get(rootJ, "insert");
		surface_->ins.s.read(json_is_string(insJ) ? json_string_value(insJ) : "");
		json_t* sceneInsJ = json_object_get(rootJ, "sceneInserts");
		for (int i = 0; i < pushrosee::kClimates; i++) {  // (patterns32) as many as the patch lists
			json_t* v = sceneInsJ ? json_array_get(sceneInsJ, i) : nullptr;
			surface_->slot[i].ins.read(json_is_string(v) ? json_string_value(v) : "");
			// (2026-11-05) A copy stored by hand keeps the insert of its climate.
			if (surface_->handHas[i])
				surface_->hand[i].ins = surface_->slot[i].ins;
		}
		surface_->ins.restart();
		{  // (v1-rosee) the voices' inserts: absent (a patch of before) = none
			json_t* vIns = json_object_get(rootJ, "voiceInserts");
			for (int v = 0; v < rosee::kVoices; v++) {
				json_t* e = vIns ? json_array_get(vIns, v) : nullptr;
				surface_->vins[v].s.read(json_is_string(e) ? json_string_value(e) : "");
				surface_->vins[v].restart();
			}
		}
		// The assignable jacks: by key; absent = nothing assigned.
		const core::ModTable& mt = pushrosee::modTable();
		core::ModIn& m = surface_->mod;
		m.a.clear();
		m.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			m.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		if (json_t* modIn = json_object_get(rootJ, "modIn"))
			for (int i = 0; i < core::kModIns && i < static_cast<int>(json_array_size(modIn)); i++) {
				json_t* e = json_array_get(modIn, i);
				json_t* key = json_object_get(e, "target");
				m.setTargetKey(i, mt, json_is_string(key) ? json_string_value(key) : "");
				if (json_t* a = json_object_get(e, "amount")) {
					float v = math::clamp(static_cast<float>(json_number_value(a)), -1.f, 1.f);
					m.a.amount[i] = v;
					params[MODAMT_PARAM + i].setValue(v);
				}
			}
		if (json_t* cvOut = json_object_get(rootJ, "cvOut"))
			for (int o = 0; o < core::kCvOuts && o < static_cast<int>(json_array_size(cvOut)); o++) {
				json_t* key = json_object_get(json_array_get(cvOut, o), "source");
				m.setSourceKey(o, mt, json_is_string(key) ? json_string_value(key) : "");
			}
		facade::modRoutesFromJson(rootJ, m, mt);  // (2026-11-05) absent: none
		// The LIVE page: a patch from before it = every encoder its own.
		facade::liveFromJson(json_object_get(rootJ, "live"), surface_->liveSet, mt);
		json_t* ed = json_object_get(rootJ, "editor");
		core::EditorLink& el = surface_->editor;
		el.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		el.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		el.panelElement.store(ed ? math::clamp(static_cast<int>(json_integer_value(json_object_get(ed, "element"))), 0, rosee::kVoices - 1) : 0);
		// The V/OCT jack's mode: absent (a patch of before) = it replaces the note.
		json_t* vom = json_object_get(rootJ, "vOctMode");
		surface_->vOctMode = json_is_integer(vom) ? math::clamp(static_cast<int>(json_integer_value(vom)), 0, pushrosee::VO_COUNT - 1) : pushrosee::VO_REPLACE;
		// (2026-11-04) The chain of the climates: a patch from before it = none.
		json_t* chainJ = json_object_get(rootJ, "sceneChain");
		surface_->chain.fromText(json_is_string(chainJ) ? json_string_value(chainJ) : nullptr, core::kChainBarsMax);
		surface_->chain.start(surface_->climate);
		// (ULTIME) The LFO of the routes: absent (a patch of before) = the sine of one bar.
		json_t* lfoJ = json_object_get(rootJ, "routeLfo");
		surface_->routeLfo.unpack(json_is_integer(lfoJ) ? static_cast<int>(json_integer_value(lfoJ)) : core::ModLfo().pack());
		if (const char* level = json_string_value(json_object_get(rootJ, "genLevel")))  // (corrlis) once all is read
			surface_->levelLoad(level);
	}
	// --- (2026-11-13, ultime, fusion) the rack's GEN / MUTATE / ANCHOR: Session,
	// a scene held + New (core/Instrument.hpp). ROSEE has an anchor since the
	// ultime batch: what Shift + New, New (ALL) and Delete + New do here.
	bool rackGenHas() const override { return true; }
	// (2026-11-13, r1, socle) The rack's seed (0 = its own dice): ROSEE's
	// serial of dice starts from it (genPress / mutatePress draw from it).
	bool genInProgress() const override { return surface_->ultWait.op != 0; }
	void rackGen(uint32_t seed, int style, float, const char*) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readPanel();
		if (seed)
			surface_->ultSerial = seed;
		const int tg = rackTarget() == core::rackgen::T_NOTES ? rosee::gen::GT_NOTES : rackTarget() == core::rackgen::T_SOUND ? rosee::gen::GT_SOUND : rackTarget() == core::rackgen::T_BOTH ? rosee::gen::GT_ALL : -1;
		if (tg >= 0) {  // (lot 0812F, scenes) the target of the rack: that alone, whatever the style
			if (style >= 0 && style < rosee::gen::ST_COUNT)
				surface_->ult.gen.style = style;
			surface_->genPress(tg);
		}
		else if (style >= 0 && style < rosee::gen::ST_COUNT)
			surface_->genInStyle(style);  // (lot 0812C) the style of the rack, as ROSEE names it; it stays chosen (as Shift + New + a pad); (fusion) genInStyle: another style draws the sound too (genstyles, C5)
		else
			surface_->genPress();
		writePanel();
		if (!surface_->ultWait.op)  // (lot2012 retourD) one waiting for the bar: Undo cancels it
			rackIdleIfNoKeep(stamp);
	}
	// (lot 0812F, scenes) The scene held that does not play: its climate drawn
	// there, not played; the target of the rack, here and there.
	bool rackIntoHas() const override { return true; }
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readPanel();
		const int tg = rackTarget() == core::rackgen::T_NOTES ? rosee::gen::GT_NOTES : rackTarget() == core::rackgen::T_SOUND ? rosee::gen::GT_SOUND : rackTarget() == core::rackgen::T_BOTH ? rosee::gen::GT_ALL : -1;
		if (!surface_->genInto(pattern, seed, style >= 0 && style < rosee::gen::ST_COUNT ? style : -1, tg))
			rackGen(seed, style, -1.f, "rack GEN");
		writePanel();
		if (!surface_->ultWait.op)  // (lot2012 retourD)
			rackIdleIfNoKeep(stamp);
	}
	bool rackTargetCan(int, bool) const override { return true; }
	// (lot 0812C, genrack) The style of the rack by ROSEE's names.
	int rackStyleCount() const override { return rosee::gen::ST_COUNT; }
	// (lot 1212 styles) LIBERTE: Shift + New held + encoder 8 (Instrument), used by each GEN of a climate.
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { surface_->genLiberty = amount; }
	void newSpent() override { surface_->newUsed = true; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	bool soundInitHas() const override { return true; }  // (ergo) INIT: Delete + Browse
#ifdef PUSHRACK_APP
	void appStartAgain() override {
		if (!surface_->dirty) readPanel();
		surface_->startAgain();
		syncRate();
	}
#endif
	void soundInit() override {
		if (!surface_->dirty)
			readPanel();
		surface_->soundInit();
		syncRate();
	}
	bool genPageShown() const override { return surface_->devPage == pushrosee::DPX_GEN; }  // (lot1512 surface) PAS GEN
	bool libertyFree() const override { return surface_->ult.gen.style == rosee::gen::ST_FREE; }  // (lot2012 retourD)
	const char* rackStyleName(int i) const override { return rosee::gen::kStyleNames[i]; }
	void rackMutate(uint32_t seed, int, float, const char*) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readPanel();
		if (seed)
			surface_->ultSerial = seed;
		surface_->mutateAll(rosee::gen::MK_ALL);  // (r1, D6) every voice not KEPT (the voice selected before)
		writePanel();
		if (!surface_->ultWait.op)  // (lot2012 retourD) all KEPT: idle; one waiting: Undo cancels it
			rackIdleIfNoKeep(stamp);
	}
	void rackAnchor(const char*) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readPanel();
		surface_->anchorAll();  // (r1, D6) every voice not KEPT
		writePanel();
		// (lot2012 retourD) No anchor (or only a wait cancelled: the next Undo would take
		// back a gesture of the hand's): idle.
		rackIdleIfNoKeep(stamp);
	}

	/// (2026-11-14, r2, socle) Its insert: a target of an effect not chosen is "idle".
	const core::InsertState* modInsertState(const char* element) const override {
		return surface_ && element && !element[0] ? &surface_->ins.s : nullptr;
	}
	// --- (2026-11-14, r2, socle) the common sources of the routes (core/ModIn.hpp
	// ModSources: what starts ENV, VEL and RND NOTE) and the names of the sub-pages
	// while a tab is held (Instrument::subPageNames). Added by the socle at the end.
	// (corr2 melodie, M1) The musical mute (COMMUN contract 1): no strike, no tie
	// while Core's notesOff is set (Surface::play); a gate up ends, its release plays.
	bool notesOffHonored() const override { return true; }
	bool modGateSeen_[rosee::kVoices] = {};
	/// (parnote) The sources per note: a voice of ROSEE is a note, its settings its own.
	bool modHasNotes() const override { return true; }
	bool modTargetNote(const core::ModTable& table, int index, int source) const override {
		return surface_ && table.valid(index) && surface_->noteTakes(table.t[index].ref, source);
	}
	/// A voice strikes (its gate rises), at its velocity.
	bool modNoteNow(float& vel) override {
		if (!surface_)
			return false;
		bool hit = false;
		for (int v = 0; v < rosee::kVoices; v++) {
			bool g = surface_->run[v].gateLeft > 0.f;
			if (g && !modGateSeen_[v]) {
				hit = true;
				vel = surface_->run[v].vel;
				modPitch_ = surface_->run[v].pitch;  // (corr2 flux F2) NOTE
			}
			modGateSeen_[v] = g;
		}
		return hit;
	}
	float modPitch_ = 0.f;  // (corr2 flux F2, G28) the pitch of the note modNoteNow gave (volts)
	/// (lot1512 sounddesign, suite) ROSEE as a follower: channel n of the line on voice n.
	core::FollowEdges followEdges_;
	int followVoicesOf() const override { return rosee::kVoices; }
	bool followTakes(const core::NoteFrame& f) override {
		if (!surface_)
			return true;
		surface_->chantInstr(f);  // (lot2012 rosee3) CHANT's GEN asks for a sax, a trumpet, a vibraphone
		followEdges_.feed(
		    f, rosee::kVoices, [&](int c, float volts, float vel, bool) { surface_->followStrike(c, 12.f * volts, vel); },
		    [&](int c) { surface_->followRelease(c); });
		return true;
	}
	/// (lot1512 sounddesign) FOLLOW: its line = its voices (as LINK ALL sends them).
	bool lineNow(core::NoteFrame& f) override { return surface_ && surface_->followFrame(f); }
	bool pitchEnvHas() const override { return true; }  // (lot1512 sounddesign) MOD:PITCH on its oscillators
	bool modNotePitch(float& volts) override {
		volts = modPitch_;
		return true;
	}
};

#include "../facades/RoseeFacade.hpp"

Model* modelRosee = createModel<Rosee, RoseeWidget>("Rosee");
