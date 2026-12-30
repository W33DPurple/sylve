// Push GRAINE — the machine of the samples: play them, tweak them, sequence
// them, launch them at the right moment.
//
// The Rack side only: params, jacks, the files, the patch JSON and the panel.
// The voices, the slots, the pads and the encoders are in machines/graine/
// (Rack-free, tested): Params.hpp, Bank.hpp (the files read off the audio
// thread, their tempo, attacks and key), Engine.hpp (the voices), Gen.hpp
// and PushGraine.hpp (the Push surface).
//
// Jacks: OUT L / R (Push Core hears them with no cable), TRIG (a 5 ms gate at
// every hit), TRIG IN (a rising edge plays the slot chosen), MOD IN 1-4 and
// CV OUT 1-2 as every machine.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/JsonFile.hpp"
#include "../core/ChannelTap.hpp"  // (lot1512 resample, nuit) BUS A-D, REC T1-T8
#include "../core/Sidechain.hpp"
#include "../core/MasterInsert.hpp"  // (graine2) RESAMPLE from the master
#include "../core/MasterMinus.hpp"
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"
#include "../machines/graine/PushGraine.hpp"
#include "../machines/graine/GraineClip.hpp"  // (corrjeu) Duplicate + Clip
#include "../machines/foret/Samples.hpp"  // FORET's library of files, for Shift + Browse (read only)
#include "../machines/graine/Folders.hpp"  // (graine2) his bank, folder by folder (page BANK)
#include "../machines/graine/ReadAny.hpp"  // (lot 20) MP3, FLAC, OGG, M4A
#include "../facades/AppLinks.hpp"
#include "../machines/graine/Recordings.hpp"  // (corr flux F6) PushRack\recordings in the browser
#include "../core/LianeBus.hpp"                // (corr flux F14) LIANE's hits on the slots

#include <atomic>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

using namespace push;

#ifdef PUSHRACK_APP
struct Graine : Instrument, core::AllScenesMachine {
	ALL_SCENES_MODULE(*surface_, readPanel(), writePanel(), PANEL_PARAM)
#else
struct Graine : Instrument {
#endif
	core::DuckReport duckReport_;  // (lot22) "+M" in Core
	enum ParamId {
		ENUMS(PANEL_PARAM, graine::P_COUNT),
		ENUMS(MODAMT_PARAM, core::kModIns),
		NUM_PARAMS
	};
	enum InputId { ENUMS(MOD_INPUT, core::kModIns), TRIG_INPUT, IN_L_INPUT, IN_R_INPUT, NUM_INPUTS };  // (graine2) IN L/R: RESAMPLE's source IN
	enum OutputId {
		OUT_L_OUTPUT,
		OUT_R_OUTPUT,
		TRIG_OUTPUT,
		ENUMS(CVOUT_OUTPUT, core::kCvOuts),
		NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };

	std::unique_ptr<pushgraine::Surface> surface_;
	float synced_[graine::P_COUNT] = {};
	float syncedAmt_[core::kModIns] = {};
	int panelCountdown_ = 0;
	int publishCount_ = 0;
	bool trigHigh_ = false;
	std::atomic<int> askSlot{-1};  // the panel: a click on a slot = its tap
	int editorCountdown_ = 0;      // (graine2) the editor of the panel, 30 times a second
	// The files of the slots (UI thread): the paths asked, saved in the patch.
	std::string paths_[graine::kLoadSlots];  // (graine3) the slots' files, then their layers

	Graine() {
		surface_ = std::make_unique<pushgraine::Surface>();
		graine::decoder().store(graine::readAny, std::memory_order_release);  // (lot 20)
		surface_->genSeed = rack::random::u32() | 1u;
		loadSettings();  // (graine2) the bank's folder
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		using namespace graine;
		for (int i = 0; i < P_COUNT; i++) {
			const ParamDef& d = param(i);
			if (d.unit == U_SWITCH && d.steps) {
				std::vector<std::string> labels;
				char buf[24];
				for (int k = 0; core::deviceStepName(d.steps, k, buf, sizeof(buf)); k++)
					labels.push_back(buf);
				configSwitch(PANEL_PARAM + i, d.min, d.max, d.def, d.name, labels);
			}
			else if (stepped(i))
				configParam(PANEL_PARAM + i, d.min, d.max, d.def, d.name)->snapEnabled = true;
			else
				configParam(PANEL_PARAM + i, d.min, d.max, d.def, d.name, " %", 0.f, 100.f);
			synced_[i] = d.def;
		}
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), " %", 0.f, 100.f);
			configInput(MOD_INPUT + i, string::f("MOD %d: added to the setting chosen (right click, or MOD:CV IN on the Push)", i + 1));
			surface_->mod.a.amount[i] = syncedAmt_[i] = core::kModAmountDefault;
		}
		configInput(TRIG_INPUT, "Trigger: a rising edge plays the slot chosen");
		configInput(IN_L_INPUT, "In left: RESAMPLE's source IN (MACHINE encoder 2)");
		configInput(IN_R_INPUT, "In right (empty: the left on both sides)");
		configOutput(OUT_L_OUTPUT, "Left. Nothing here: Push Core hears it with no cable");
		configOutput(OUT_R_OUTPUT, "Right");
		configOutput(TRIG_OUTPUT, "Trigger (10 V for 5 ms at every hit)");
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click, or MOD:CV OUT on the Push)", o + 1));
		surface_->setSampleRate(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f);
		surface_->prepareResampleRate();
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Instrument::onSampleRateChange(e);
		surface_->setSampleRate(e.sampleRate);
		surface_->prepareResampleRate();
	}

	// --- Instrument -----------------------------------------------------------------------
	const char* pushName() const override { return "Graine"; }
	void onPanic() override { surface_->engine.fadeAll(5.f); }
	void onHush() override {  // (lot36)
		surface_->letPadsGo();
		onPanic();
	}
	PushColor pushColor() const override { return PushColor::Lime; }
	ButtonColor slotColor() const override { return ButtonColor::Yellow; }
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override { return t.ref >= 0 && t.ref < graine::P_COUNT ? PANEL_PARAM + t.ref : -1; }
#endif
	int autoTarget(int encoder) const override {
		int id = surface_->encoderParam(encoder);
		return id >= 0 && id < graine::P_COUNT ? PANEL_PARAM + id : -1;
	}
	// (corrmod) The knobs of the slots and their inserts for the macros, the XL, the lanes; what MOD says of them.
	const core::ModTable* refTable() const override { return &pushgraine::modTable(); }
	int modRefUnder(int encoder) const override { return surface_->modRef(encoder); }
	int refUnder(int encoder) const override {
		const int ref = surface_->modRef(encoder);
		return ref >= graine::P_COUNT ? ref : -1;
	}
	int xlOwnTarget(int knob) const override { return xlRef(knob, pushgraine::knobModRef(surface_->sel, knob == 0 ? graine::K_CUTOFF : graine::K_RESO)); }
	bool refGet(int ref, float& v) const override { return surface_->refGet(ref, v); }
	void refSet(int ref, float v) override { surface_->refSet(ref, v); }
	bool refDefault(int ref, float& v) const override {
		int sl, k;
		if (!pushgraine::knobModOf(ref, sl, k))
			return false;
		v = graine::knob(k).def;
		return true;
	}
	float* tempCell(int t) override { return t >= PANEL_PARAM && t < PANEL_PARAM + graine::P_COUNT ? &surface_->set.v[t - PANEL_PARAM] : nullptr; }  // (corrjeu) TEMP
	// (corrjeu) TEMP reaches the settings of the sound selected too: kTempKnob + sound * K_COUNT + setting.
	static constexpr int kTempKnob = 10000;
	static bool tempCommon(int t) { return t < kTempKnob || isRefTarget(t) || isPageTarget(t); }  // a target of Instrument's
	int tempTarget(int encoder) const override {
		const pushgraine::Surface& s = *surface_;
		if (s.heldScene() >= 0 || (s.view == pushgraine::Surface::V_STEPS && s.stepHeld >= 0) || s.consoleOn())
			return -1;
		const int k = s.encoderKnob(encoder);
		return k >= 0 ? kTempKnob + s.sel * graine::K_COUNT + k : pageTarget(encoder);
	}
	float tempRead(int t) const override {
		if (tempCommon(t))
			return targetRead(t);
		const int p = (t - kTempKnob) / graine::K_COUNT, k = (t - kTempKnob) % graine::K_COUNT;
		const graine::KnobDef& d = graine::knob(k);
		return (surface_->kit.slot[p].k[k] - d.min) / (d.max - d.min);
	}
	void tempWrite(int t, float x) override {
		if (tempCommon(t)) {
			targetWrite(t, x);
			return;
		}
		const int p = (t - kTempKnob) / graine::K_COUNT, k = (t - kTempKnob) % graine::K_COUNT;
		const graine::KnobDef& d = graine::knob(k);
		const float v = graine::clampKnob(k, d.min + (d.max - d.min) * x);
		if (v == surface_->kit.slot[p].k[k])
			return;
		surface_->kit.slot[p].k[k] = v;
	}
	int tempSteps(int t) const override {
		if (tempCommon(t))
			return targetSteps(t);
		const int k = (t - kTempKnob) % graine::K_COUNT;
		return graine::knobStepped(k) ? static_cast<int>(graine::knob(k).max - graine::knob(k).min + 0.5f) : 0;
	}
	void tempName(int t, char* out, size_t size) const override {
		if (tempCommon(t))
			targetName(t, out, size);
		else
			std::snprintf(out, size, "%s", graine::knob((t - kTempKnob) % graine::K_COUNT).shortName);
	}
	core::ChainLink* chainLinks(int& n) override {
		n = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return surface_->sceneChain.link;
	}
	int chainAnyDue(int& scenes) override {
		scenes = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return core::chainAnyDue(surface_->sceneChain);
	}
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	int ownDevicePages() const override { return 1 + pushgraine::kTabs.total(); }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override { surface_->devicePage(page); }
	const core::TabSet* deviceTabs() const override { return &pushgraine::kTabs; }
	const char* subPageNames(int tab) const override { return tab == core::TAB_AMPLI ? "AMPENV|FPMENV|SUSVAR" : nullptr; }  // (lot 7)
	int sendDuckPage() const override { return pushgraine::kTabs.page(core::TAB_FX, pushgraine::kFxSendDuck); }
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_->legend(l, shiftLayer);
		return !l.empty();
	}
	int patternCount() const override { return graine::kScenes; }
	int currentPattern() const override { return surface_->sceneNow; }
	int queuedPattern() const override { return surface_->queued; }
	int chainBarsLeft() const override { return surface_->chainBarsLeft(); }  // (corrjeu) LAST
	uint32_t usedPatterns() const override { return surface_->usedScenes(); }
	void selectPattern(int pattern) override { surface_->askScene(pattern, false); }
	void launchPattern(int pattern) override { surface_->askScene(pattern, true); }
	int browseCount() const override { return surface_->browseCount(); }
	int browseCurrent() const override { return surface_->browseCurrent(); }
	const char* browseWhat() const override { return "PATTERN"; }
	void browseItem(int index, char* idBuf, size_t idSize, char* name, size_t nameSize) const override {
		surface_->browseItem(index, idBuf, idSize, name, nameSize);
	}
	void browsePageName(int page, char* out, size_t size) const override { surface_->browsePageName(page, out, size); }
	void browseLoad(int index) override {
		readPanel();
		surface_->browseLoad(index);
		writePanel();
	}
	// (corrlis) BOUNCE (Select + Record held 1 s; core/MachineFreeze.hpp): the tracks over
	// their passes on a tape, no voice nor effect computed. A loop on the tempo takes its
	// place in the bar again at the thaw (Engine::syncTick).
	bool freezeHas() const override { return true; }
	int64_t freezeLoopTicks() const override {
		const int64_t n = surface_->freezeLoopTicks(static_cast<int64_t>(core::kFreezeMeasureBars) * core::meter::ticksPerBar());
		return n > 0 ? n : core::meter::ticksPerBar();
	}
	void freezeMods(core::FreezeMods& m) const override { surface_->mod.freezeRouteLfo(surface_->routeLfo, m); }
	uint32_t bounceSwaps_ = 0;
	/// What thaws it that is not a gesture: a file that came or went, its own sound resampled.
	void bounceSync() {
		pushgraine::Surface& s = *surface_;
		if (s.swaps != bounceSwaps_) {
			bounceSwaps_ = s.swaps;
			freezeThaw(core::FZW_EDIT);
		}
		if (freezeEngineOff() && s.resSrc == pushgraine::RS_OWN && (s.resArmed || s.resRecording))
			freezeThaw(core::FZW_EDIT);
		s.engineFrozen = freezeEngineOff();
	}
	bool reloadStoredScene(int scene) override {
		readPanel();
		bool ok = surface_->reloadScene(scene);
		writePanel();
		return ok;
	}
	bool rackCopyHas() const override { return true; }
	void rackCopyScene(int scene) override {
		readPanel();
		surface_->copyScene(scene);
		writePanel();
	}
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
	// (corr flux F10, analyse finale G41) VEL, ENV, RND NOTE of the routes: a slot
	// (a slice, a cue) played, at its velocity.
	uint32_t modHitsSeen_ = 0;
	core::LianeHits::Reader lianeIn_;  // (corr flux F14) the counts of the hits a LIANE gives
	/// (corr2 rythme, R1) Core's musical mute: the sequencer, its rolls, LIANE and
	/// TRIG IN start no hit while notesOff; a loop fades in 1 s (graine::Engine).
	bool notesOffHonored() const override { return true; }
	bool pitchEnvHas() const override { return true; }  // (lot1512 sounddesign) MOD:PITCH on its notes
	bool modNoteNow(float& vel) override {
		if (!surface_)
			return false;
		bool hit = surface_->hits != modHitsSeen_;
		modHitsSeen_ = surface_->hits;
		if (hit)
			vel = surface_->lastVel;
		return hit;
	}
	/// (29/12) It plays the notes of another machine: CHANT (WHO PLAYS IT), or the one it follows (MOD:FOLLOW).
	core::FollowEdges lineEdges_;
	int followVoicesOf() const override { return pushgraine::Surface::kLineNotes; }
	bool followTakes(const core::NoteFrame& f) override {
		if (!surface_)
			return true;
		const bool off = notesOff.load(std::memory_order_relaxed);
		lineEdges_.feed(
		    f, pushgraine::Surface::kLineNotes, [&](int c, float volts, float vel, bool) { off ? surface_->lineUp(c) : surface_->lineDown(c, volts, vel); },
		    [&](int c) { surface_->lineUp(c); });
		return true;
	}
	/// (corr2 flux F2, G28) NOTE: the pitch of the hit (semitones played), volts.
	bool modNotePitch(float& volts) override {
		volts = surface_ ? surface_->lastSemis / 12.f : 0.f;
		return surface_ != nullptr;
	}
	void liveTurn(int slot, int delta, bool fine) override {
		readPanel();
		surface_->liveEncoder(slot, delta, fine);
		writePanel();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}
	void onRackEnergy(float offset) override { surface_->rackEnergy(offset); }
	void onRackFill(bool on) override { surface_->rackFill = on; }
	// Record = RESAMPLE (GRAINE's own output into the slot chosen): the button is GRAINE's.
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	// The rack's GEN / MUTATE / ANCHOR (Session: a scene held + New).
	// (graine2) The rack crossfader: the slots' settings slide to those of pattern B.
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override { surface_->rackXfade(pattern, x); }
	void onRackXfadeEnd(int how) override { surface_->rackXfadeEnd(how); }
	// (corrjeu) Duplicate + Clip: the steps of the slot chosen, in and out (graine/GraineClip.hpp).
	bool stepsHas() const override { return true; }
#ifdef PUSHRACK_APP
	int appPlaying() const override {
		const auto& s = *surface_;
		return s.dirPos(currentTick() / machine::kTicksPerStep, math::clamp(static_cast<int>(s.seq.track[s.sel].length), 1, pushgraine::kStepsMax), s.sel);
	}
	appcore::NoteGrid appNotes() const override {  // a slot in NOTES: rows 1-4, a row an octave of the scale
		const auto& s = *surface_;
		if (!s.noteKeys())
			return {};
		const int home = s.noteHome();
		return {home - theory::floorMod(root(), 12) + 12 * (s.noteOct - 1), 4, scale().size > 0 ? scale().size : 7};
	}
	int appTracks() const override { return pushgraine::kSlots; }
	int appTrack() const override { return surface_->sel; }
	void appTrackPick(int t) override {
		surface_->sel = math::clamp(t, 0, pushgraine::kSlots - 1);
		surface_->sayFile(surface_->sel);
		surface_->editor.panelElement.store(surface_->sel, std::memory_order_relaxed);
	}
	void appTrackName(int t, char* out, size_t size) const override { std::snprintf(out, size, "SAMPLE %d", t + 1); }
	bool appEmptyPlays() const override { return false; }  // (lot36) a new block of the arrangement
	void appSceneBlank(int scene) override { surface_->blankScene(scene); }
	// (sons) the slot shown, as a file dropped on it
	bool takesSound() const override { return true; }
	std::string soundPlace() const override { return string::f("slot %d", surface_->sel + 1); }
	int soundPlaces() const override { return pushgraine::kSlots; }
	void soundPlaceBy(int by) override { appTrackPick(math::eucMod(surface_->sel + by, pushgraine::kSlots)); }
	bool takeSound(const std::string& path, std::string& why) override { return sendFile(surface_->sel, path, why); }
	/// (1.7) SEND of ATELIER: its slots, a WAV as a file dropped on the one chosen.
	int sendPlaces() const override { return pushgraine::kSlots; }
	void sendPlace(int i, core::SendPlace& p) const override {
		p.file(i, "SLOT", i + 1, "S");
		p.holds(paths_[i].empty() ? (surface_->has(i) ? "a sound" : "") : system::getStem(paths_[i]).c_str());
	}
	bool sendFile(int place, const std::string& path, std::string& why) override {
		if (!system::isFile(path)) {
			why = "the file is not there any more";
			return false;
		}
		dropFiles({path}, place);
		return true;
	}
#endif
	core::StepTarget stepsTarget() const override { return pushgraine::clipTarget(); }
	bool stepsCopy(core::StepClip& out, char* why, size_t whySize) override { return pushgraine::clipCopy(*surface_, out, why, whySize); }
	bool stepsPaste(const core::StepClip& in, char*, size_t) override {
		readPanel();
		const bool done = pushgraine::clipPaste(*surface_, in);
		writePanel();
		return done;
	}
	// (souris) Copy, Paste, Double, Clear pattern, or the track alone (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN | core::PC_TRACK; }
	int patternTrack() const override { return surface_->sel; }
	void patternTrackName(int t, char* out, size_t size) const override { std::snprintf(out, size, "track %d", t + 1); }
	int patternCopied(bool track) const override {
		return track ? core::patternBoard<pushgraine::TrackWhole>().steps() : core::patternBoard<graine::Seq>().steps();
	}
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override {
		readPanel();
		const int did = pushgraine::patternDo(*surface_, a, said, size);
		writePanel();
		return did;
	}
	bool rackGenHas() const override { return true; }
	const char* rackGenBare() const override {  // (corrjeu) nothing in the slots and no file asked by GEN
		for (int s = 0; s < graine::kSlots; s++)
			if (surface_->has(s))
				return nullptr;
		return surface_->genFiles == pushgraine::GF_OFF ? "GRAINE: no sample" : nullptr;
	}
	int rackTargetHere() const {
		return rackTarget() == core::rackgen::T_NOTES ? graine::GT_SEQ : rackTarget() == core::rackgen::T_SOUND ? graine::GT_SOUNDS : rackTarget() == core::rackgen::T_BOTH ? graine::GT_ALL : -1;
	}
	bool rackTargetCan(int, bool) const override { return true; }
	void serviceGenSave() override { serviceFiles(); }
	bool genInProgress() const override { return surface_->genBar.waiting() || surface_->genLateMask || surface_->fileGenOut.load(std::memory_order_acquire) > 0; }
	void rackGen(uint32_t seed, int style, float amount, const char* label) override {
		(void) amount;
		(void) label;
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readPanel();
		if (seed)
			surface_->genSeed = seed;
		const int st = style >= 0 ? style % graine::GS_COUNT : surface_->genStyle;
		if (surface_->genCan(st))
			surface_->genAsk(st, rackTargetHere());  // (corr3) on the bar line while it runs, as New
		else
			surface_->genPress(st);  // says NO BANK
		writePanel();
		if (!surface_->genBar.waiting())
			rackIdleIfNoKeep(stamp);  // (lot2012 retourD) no bank: idle (the rack's Undo leaves it)
	}
	bool rackIntoHas() const override { return true; }
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readPanel();
		const bool done = surface_->genInto(pattern, style >= 0 ? style % graine::GS_COUNT : surface_->genStyle, seed, rackTargetHere());
		writePanel();
		if (!done)
			rackGen(seed, style, -1.f, "rack GEN");
		rackIdleIfNoKeep(stamp);  // (lot2012 retourD) nothing written: idle
	}
	int rackStyleCount() const override { return graine::GS_COUNT; }
	const char* rackStyleName(int i) const override { return graine::kGenNames[i]; }
	// (lot 1212 styles) LIBERTE: Shift + New held + encoder 8 (Instrument), used by each GEN of the sequence.
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { surface_->genLiberty = amount; }
	void newSpent() override { surface_->newUsed = true; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	const char* rateAbsent() const override { return "its steps are Core's 1/16"; }  // (corrjeu) Double held + 1-4 = DIRECTION
	bool playDirHas() const override { return true; }  // (corrjeu, M9) DIRECTION
	bool soundInitHas() const override { return true; }  // (ergo) INIT: Delete + Browse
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
	bool genPageShown() const override { return surface_->devPage == pushgraine::DP_GEN; }  // (lot1512 surface) PAS:GEN (enc 6 too)
	bool libertyFree() const override { return surface_->genStyle == graine::GS_FREE; }  // (lot2012 retourD)
	void rackMutate(uint32_t seed, int kind, float amount, const char* label) override {
		(void) kind;
		(void) label;
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readPanel();
		if (seed)
			surface_->genSeed = seed;
		float was = surface_->set.v[graine::P_MUTAMT];
		if (amount >= 0.f)
			surface_->set.v[graine::P_MUTAMT] = amount < 1.f ? amount : 1.f;
		if (amount < 0.f)
			surface_->mutateAsk();  // (corr3) on the bar line while it runs, as New
		else
			surface_->mutatePress();
		surface_->set.v[graine::P_MUTAMT] = was;
		writePanel();
		if (!surface_->genBar.waiting())
			rackIdleIfNoKeep(stamp);  // (lot2012 retourD)
	}
	void rackAnchor(const char* label) override {
		(void) label;
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readPanel();
		surface_->anchorPress();
		writePanel();
		rackIdleIfNoKeep(stamp);  // (lot2012 retourD) no GEN yet: idle (the rack's Undo leaves it)
	}

	// --- Shift + Browse: THE FILES (FORET's library, as RECOLTE) -------------------------
	// While it is up: encoder 1 = the file, encoder 2 = the family, a button of
	// the row above the pads = that file into that slot, Browse = closed; the
	// scene buttons 1 LIBRARY, 2 BANK, 3 ATELIER, 4 PREVIEW, 8 REREAD. The
	// pads and the rest play on.
	struct FileAsk {
		int8_t slot = 0;
		int32_t index = 0;
		const graine::FolderLib* bank = nullptr;  // reject stale tag edits after a rescan
		int8_t kind = 0;  // (graine2) FA_
	};
	/// (graine2) What an ask of the audio thread is, for the UI thread.
	enum FileAskKind { FA_LOAD, FA_BANK_LOAD, FA_BANK_PREVIEW, FA_PREVIEW, FA_REREAD, FA_TAG };
	// (graine2) Page BANK: his own folder of samples (a setting: right click,
	// saved in <Rack user>/PushRack/Graine.json), folder by folder; the lists
	// read on a thread of their own (scanThread_), handed over whole, the old
	// ones freed a few seconds later (the audio thread may still read them).
	std::atomic<const graine::FolderLib*> bank_{nullptr};
	std::unique_ptr<graine::FolderLib> bankLib_;
	int view_ = 0;  // 0 = LIBRARY (FORET's), 1 = BANK (audio thread)
	int bankAt_ = 0;
	int tagIndex_ = 0, tagTurn_ = 0;
	int tagStyle() const { return tagIndex_ + (tagIndex_ >= graine::GS_FREE ? 1 : 0); }
	bool preview_ = true;
	std::string bankRoot_;  // UI thread
	std::thread scanThread_;
	std::atomic<bool> scanStop_{false}, scanDone_{false}, rereadWanted_{false};
	bool scanning_ = false;
	foret::SampleLibrary* scanLib_ = nullptr;  // written by the thread before scanDone_
	// (lot2012 graine2) The library of the roots alone (no recordings, no renders):
	// each opening of FILES after the first only adds the two folders to a copy of it.
	std::shared_ptr<const foret::SampleLibrary> baseLib_, scanBase_;
	graine::FolderLib* scanBank_ = nullptr;
	std::vector<std::pair<double, std::unique_ptr<foret::SampleLibrary>>> retiredLibs_;
	std::vector<std::pair<double, std::unique_ptr<graine::FolderLib>>> retiredBanks_;
	SpscQueue<FileAsk, 16> fileAsks_;
	std::atomic<bool> filesWanted_{false};
	std::unique_ptr<foret::SampleLibrary> filesLib_;
	std::atomic<const foret::SampleLibrary*> files_{nullptr};
	bool filesOpen_ = false, filesUpTaken_ = false;
	int fileAt_ = 0, fileTurn_[2] = {};
	static int fileCount(const foret::SampleLibrary* L) { return L ? static_cast<int>(L->breaks.size()) + L->total() : 0; }
	static const foret::SampleFile& fileOf(const foret::SampleLibrary* L, int i) {
		int nb = static_cast<int>(L->breaks.size());
		return i < nb ? L->breaks[static_cast<size_t>(i)] : L->files[static_cast<size_t>(i - nb)];
	}
	bool ownBrowseOpen() const override { return filesOpen_; }
	bool ownBrowseEvent(const push::PushEvent& e, bool shift) override {
		using T = push::PushEvent::Type;
		bool browse = e.type == T::Button && e.button == push::Button::Browse;
		if (!filesOpen_) {
			if (browse && e.down && shift) {
				filesOpen_ = true;
				filesUpTaken_ = true;
				filesWanted_.store(true, std::memory_order_release);
				return true;
			}
			if (browse && !e.down && filesUpTaken_) {
				filesUpTaken_ = false;
				return true;
			}
			return false;
		}
		if (browse) {
			if (e.down) {
				filesOpen_ = false;
				surface_->prevStop = true;  // (graine2) the preview stops
			}
			return true;
		}
		// (graine2) LIBRARY, BANK, ATELIER, PREVIEW, REREAD. (lot2012 verif) On the
		// scene buttons 1-4 and 8: Core keeps the upper buttons (they choose the
		// machine) and never hands them over; the scenes reach the machine here,
		// as they page Core's own Browse list. A press taken takes its release.
		if (e.type == T::SceneButton && e.index < push::kSceneButtons) {
			const uint8_t bit = static_cast<uint8_t>(1u << e.index);
			if (e.down) {
				filesSceneTaken_ = static_cast<uint8_t>(filesSceneTaken_ | bit);
				filesUpper(e.index);
				return true;
			}
			if (filesSceneTaken_ & bit) {
				filesSceneTaken_ = static_cast<uint8_t>(filesSceneTaken_ & ~bit);
				return true;
			}
			return false;
		}
		if (view_ == 1)
			return bankEvent(e);
		const foret::SampleLibrary* L = files_.load(std::memory_order_acquire);
		if (e.type == T::Encoder && static_cast<int>(e.encoder) < 2) {
			int i = static_cast<int>(e.encoder);
			if ((fileTurn_[i] > 0 && e.delta < 0) || (fileTurn_[i] < 0 && e.delta > 0))
				fileTurn_[i] = 0;
			fileTurn_[i] += e.delta;
			int moves = fileTurn_[i] / core::Browse::kTurnsPerItem;
			fileTurn_[i] -= moves * core::Browse::kTurnsPerItem;
			int all = fileCount(L);
			if (all == 0 || moves == 0)
				return true;
			const int was = fileAt_;
			if (i == 0)
				fileAt_ = std::max(0, std::min(all - 1, fileAt_ + moves));
			else {
				int nb = static_cast<int>(L->breaks.size());
				int at = std::max(0, std::min(all - 1, fileAt_));
				int g = at < nb ? -1 : L->files[static_cast<size_t>(at - nb)].group;
				int d = moves > 0 ? 1 : -1;
				for (int ng = g + d; ng >= -1 && ng < foret::kSampleGroups; ng += d) {
					if (ng < 0) {
						if (nb > 0) {
							fileAt_ = 0;
							break;
						}
						continue;
					}
					if (L->count(ng) > 0) {
						fileAt_ = nb + L->first[ng];
						break;
					}
				}
			}
			if (fileAt_ != was && preview_)  // (graine2) heard before it is loaded
				askFile(FA_PREVIEW, -1, fileAt_);
			return true;
		}
		if (e.type == T::EncoderTouch && static_cast<int>(e.encoder) < 2)
			return true;
		if (e.type == T::LowerButton) {
			if (e.down && L && fileAt_ >= 0 && fileAt_ < fileCount(L)) {
				FileAsk a;
				a.slot = static_cast<int8_t>(loadIndex(e.index));
				a.index = fileAt_;
				surface_->prevStop = true;  // heard: loaded now
				if (fileAsks_.push(a))
					flash(a.slot >= graine::kSlots ? "LAYER S%d: %.16s..." : "LOAD S%d: %.18s...", e.index + 1, fileOf(L, fileAt_).stem.c_str());
			}
			return true;
		}
		if (e.type == T::Button && e.down &&
		    (e.button == push::Button::Note || e.button == push::Button::Clip || e.button == push::Button::Track || e.button == push::Button::Device)) {
			filesOpen_ = false;
			surface_->prevStop = true;
		}
		return false;
	}
	/// (graine3, point 9) UI thread: the slots GEN or MUTATE asked a file for, a
	/// file of their role (and of the style, mostly) picked in his bank and loaded.
	uint32_t fileGenRng_ = 0x2545F491u;
	void serviceFileGen() {
		// (29/12) The first GEN of a session: the lists are read first, its files after (it said NO BANK, and nothing came).
		if (!bankLib_ && surface_->fileGenMask.load(std::memory_order_acquire)) {
			if (!scanning_)
				startScan();
			return;
		}
		const uint32_t m = surface_->fileGenMask.exchange(0, std::memory_order_acq_rel);
		if (!m)
			return;
		struct Served {  // (lot2012 retourB) whatever happens, these slots are no longer waited for
			pushgraine::Surface* s;
			uint32_t m;
			~Served() {
				int n = 0;
				for (int i = 0; i < graine::kSlots; i++)
					n += static_cast<int>((m >> i) & 1u);
				s->fileGenOut.fetch_sub(n, std::memory_order_acq_rel);
			}
		} served{surface_.get(), m};
		const graine::FolderLib* B = bank_.load(std::memory_order_acquire);
		if (!B || B->files.empty()) {
			filesWanted_.store(true, std::memory_order_release);  // read it for the next time
			flash("NO BANK: Shift+Browse = files");  // (corr2 rythme, R16, D20)
			return;
		}
		fileGenRng_ ^= static_cast<uint32_t>(static_cast<uint64_t>(system::getTime() * 1e6));
		fileGenRng_ |= 1u;
		const int st = surface_->fileGenStyle.load(std::memory_order_relaxed);
		int got = 0, none = 0;
		for (int s = 0; s < graine::kSlots; s++) {
			if (!((m >> s) & 1u))
				continue;
			const int role = surface_->fileGenRole[s].load(std::memory_order_relaxed);
			int avoid = -1;
			for (size_t i = 0; i < B->files.size() && !paths_[s].empty(); i++)
				if (B->files[i].path == paths_[s]) {
					avoid = static_cast<int>(i);
					break;
				}
			const int i = graine::filegen::pick(*B, role, st, fileGenRng_, avoid);
			if (i < 0) {
				none++;
				continue;
			}
			loadFileInto(s, B->files[static_cast<size_t>(i)].path, true);
			got++;
		}
		if (got)
			flash("GEN FILES: %d new file%s", got, got > 1 ? "s" : "");
		else if (none)
			flash("GEN FILES: none of that role");
	}
	/// (graine3) A button of the row: that slot, or (Duplicate held) a layer of it.
	int loadIndex(int slot) const {
		slot = std::max(0, std::min(graine::kSlots - 1, slot));
		return surface_->duplicateHeld && surface_->has(slot) ? surface_->nextLayerIndex(slot) : slot;
	}
	// --- (graine2) the page BANK (audio thread: the Push's events) -----------------------------
	void askFile(int kind, int slot, int index) {
		FileAsk a;
		a.kind = static_cast<int8_t>(kind);
		a.slot = static_cast<int8_t>(slot);
		a.index = index;
		fileAsks_.push(a);
	}
	uint8_t filesSceneTaken_ = 0;  // (lot2012 verif) scene buttons pressed in FILES
	/// FILES: scene button `i` (1-4 and 8 on the Push; before lot2012 verif, the upper row).
	void filesUpper(int i) {
		if (view_ == 1 && (i == 4 || i == 5)) {
			FileAsk a;
			a.bank = bank_.load(std::memory_order_acquire);
			if (a.bank && !a.bank->files.empty()) {
				a.kind = FA_TAG;
				a.index = std::clamp(bankAt_, 0, static_cast<int>(a.bank->files.size()) - 1);
				a.slot = static_cast<int8_t>(i == 4 ? tagStyle() : -1);
				fileAsks_.push(a);
			}
			return;
		}
		if (i == 0 || i == 1) {
			view_ = i;
			if (i == 1 && !bank_.load(std::memory_order_acquire))
				flash("BANK: right click > Sample bank");
		}
		else if (i == 2) {  // (lot2012 graine2) ATELIER: the newest render (they head the library)
			view_ = 0;
			const foret::SampleLibrary* L = files_.load(std::memory_order_acquire);
			if (!L)
				flash("FILES: reading...");
			else if (graine::atelierHead(*L) == 0)
				flash("ATELIER: no RENDER yet");
			else {
				fileAt_ = 0;
				flash("ATELIER %d: %.18s", graine::atelierHead(*L), L->breaks[0].stem.c_str());
				if (preview_)
					askFile(FA_PREVIEW, -1, 0);
			}
		}
		else if (i == 3) {
			preview_ = !preview_;
			if (!preview_)
				surface_->prevStop = true;
			flash("PREVIEW %s", preview_ ? "on" : "off");
		}
		else if (i == 7) {
			askFile(FA_REREAD, -1, 0);
			flash("FILES: reading them again...");
		}
	}
	bool bankEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		const graine::FolderLib* B = bank_.load(std::memory_order_acquire);
		const int all = B ? static_cast<int>(B->files.size()) : 0;
		if (static_cast<int>(e.encoder) == 2 && (e.type == T::Encoder || e.type == T::EncoderTouch)) {
			if (e.type == T::Encoder) {
				if ((tagTurn_ > 0 && e.delta < 0) || (tagTurn_ < 0 && e.delta > 0))
					tagTurn_ = 0;
				tagTurn_ += e.delta;
				const int moves = tagTurn_ / core::Browse::kTurnsPerItem;
				tagTurn_ -= moves * core::Browse::kTurnsPerItem;
				tagIndex_ = std::clamp(tagIndex_ + moves, 0, static_cast<int>(graine::GS_COUNT) - 2);
			}
			return true;
		}
		if (e.type == T::Encoder && static_cast<int>(e.encoder) < 2) {
			int i = static_cast<int>(e.encoder);
			if ((fileTurn_[i] > 0 && e.delta < 0) || (fileTurn_[i] < 0 && e.delta > 0))
				fileTurn_[i] = 0;
			fileTurn_[i] += e.delta;
			int moves = fileTurn_[i] / core::Browse::kTurnsPerItem;
			fileTurn_[i] -= moves * core::Browse::kTurnsPerItem;
			if (all == 0 || moves == 0)
				return true;
			const int was = bankAt_;
			if (i == 0)  // the file, folder after folder
				bankAt_ = std::max(0, std::min(all - 1, bankAt_ + moves));
			else {  // the folder: its first file
				const int nf = static_cast<int>(B->folders.size());
				const int f = std::max(0, std::min(nf - 1, B->folderOf(std::max(0, std::min(all - 1, bankAt_))) + moves));
				bankAt_ = B->folders[static_cast<size_t>(f)].first;
			}
			if (bankAt_ != was && preview_)
				askFile(FA_BANK_PREVIEW, -1, bankAt_);
			return true;
		}
		if (e.type == T::EncoderTouch && static_cast<int>(e.encoder) < 2)
			return true;
		if (e.type == T::LowerButton) {
			if (e.down && bankAt_ >= 0 && bankAt_ < all) {
				const int to = loadIndex(e.index);
				askFile(FA_BANK_LOAD, to, bankAt_);
				surface_->prevStop = true;
				flash(to >= graine::kSlots ? "LAYER S%d: %.16s..." : "LOAD S%d: %.18s...", e.index + 1, B->files[static_cast<size_t>(bankAt_)].name.c_str());
			}
			return true;
		}
		if (e.type == T::Button && e.down &&
		    (e.button == push::Button::Note || e.button == push::Button::Clip || e.button == push::Button::Track || e.button == push::Button::Device)) {
			filesOpen_ = false;
			surface_->prevStop = true;
		}
		return false;
	}
	// --- (graine2) the lists, read on their own thread; the bank's folder, a setting ---------------
	// A path can have several styles. Zero intentionally clears all inferred styles.
	// Keep the tag file separate so another module saving its folder cannot overwrite it.
	std::string tagPath() const { return asset::user("PushRack/GraineTags.json"); }
	void restoreTags(graine::FolderLib& bank) {
		json_error_t error{};
		json_t* root = core::jsonRead(tagPath(), &error);
		if (!root)
			return;
		for (size_t i = 0; i < bank.files.size(); ++i) {
			json_t* v = json_object_get(root, bank.files[i].path.c_str());
			if (json_is_integer(v) && json_integer_value(v) >= 0 && json_integer_value(v) < UINT32_MAX)
				bank.tags[i].store(static_cast<uint32_t>(json_integer_value(v)), std::memory_order_relaxed);
		}
		json_decref(root);
	}
	void editTag(const graine::FolderLib& bank, size_t i, int style) {
		const auto& path = bank.files[i].path;
		system::createDirectories(asset::user("PushRack"));
		const auto file = tagPath();
		json_error_t error{};
		json_t* root = core::jsonRead(file, &error);
		if (!root && !system::exists(file))
			root = json_object();
		if (!json_is_object(root)) {
			json_decref(root);
			flash("TAG: cannot read");
			return;
		}
		json_t* old = json_object_get(root, path.c_str());
		const uint32_t mask = json_is_integer(old) ? static_cast<uint32_t>(json_integer_value(old)) : bank.genres[i];
		const uint32_t value = style < 0 ? UINT32_MAX : mask ^ (1u << style);
		if (style < 0)
			json_object_del(root, path.c_str());
		else
			json_object_set_new(root, path.c_str(), json_integer(value));
		const auto tmp = file + ".tmp";
		if (core::jsonWrite(root, tmp, JSON_INDENT(2)) && system::rename(tmp, file))
			bank.tags[i].store(value, std::memory_order_relaxed);
		else
			flash("TAG: cannot save");
		json_decref(root);
	}
	std::string settingsPath() const { return asset::user("PushRack/Graine.json"); }
	void loadSettings() {
		try {
			FILE* f = std::fopen(settingsPath().c_str(), "r");
			if (!f)
				return;
			json_error_t err;
			json_t* root = json_loadf(f, 0, &err);
			std::fclose(f);
			if (json_t* b = json_object_get(root, "bankFolder"))
				if (json_is_string(b))
					bankRoot_ = json_string_value(b);
			json_decref(root);
		}
		catch (...) {
		}
	}
	void saveSettings() {
		try {
			system::createDirectories(asset::user("PushRack"));
			json_t* root = json_object();
			json_object_set_new(root, "bankFolder", json_string(bankRoot_.c_str()));
			FILE* f = std::fopen(settingsPath().c_str(), "w");
			if (f) {
				json_dumpf(root, f, JSON_INDENT(2));
				std::fclose(f);
			}
			json_decref(root);
		}
		catch (...) {
		}
	}
	/// UI thread: the bank's folder chosen (the panel's menu): saved, read again.
	void setBankRoot(const std::string& dir) {
		bankRoot_ = dir;
		saveSettings();
		rereadWanted_.store(true, std::memory_order_release);
	}
	std::vector<foret::SampleRoot> libraryRoots() const {
		std::vector<foret::SampleRoot> roots;
		std::string mine = foret::sampleUserRoot();
		if (!mine.empty())
			roots.push_back({mine, false});
		roots.push_back({asset::user("PushRack/Samples"), false});
		roots.push_back({asset::plugin(pluginInstance, "res/samples"), false});
		if (!core::SliceShelf::get().dir.empty())
			roots.push_back({core::SliceShelf::get().dir, false});
		std::string abl = foret::sampleAbletonRoot();
		if (!abl.empty())
			roots.push_back({abl, true});
		return roots;
	}
	/// UI thread: both lists read again on the thread (nothing if it reads already).
	/// (lot2012 graine2) `full` false: the library of the roots kept (a copy), only
	/// the recordings and ATELIER's renders read again; the bank kept.
	void startScan(bool full = true) {
		if (scanning_)
			return;
		if (scanThread_.joinable())
			scanThread_.join();
		scanning_ = true;
		scanDone_.store(false, std::memory_order_relaxed);
		std::vector<foret::SampleRoot> roots = libraryRoots();
		std::string bank = bankRoot_.empty() ? asset::plugin(pluginInstance, "res/samples") : bankRoot_;  // (29/12) none chosen: the sounds it comes with, for GEN
		std::string recs = asset::user(graine::kRecordingsFolder);  // (corr flux F6)
		std::string atel = asset::user(foret::kAtelierFolder);       // (lot2012 graine2)
		std::shared_ptr<const foret::SampleLibrary> base = full ? nullptr : baseLib_;
		scanThread_ = std::thread([this, roots, bank, recs, atel, base]() {
			foret::SampleLibrary* L = nullptr;
			std::shared_ptr<const foret::SampleLibrary> kept = base;
			try {
				if (!kept) {
					auto b = std::make_shared<foret::SampleLibrary>();
					b->build(roots);
					kept = b;
				}
				L = new foret::SampleLibrary(*kept);
				graine::addRecordings(*L, recs);  // (corr flux F6) REC SONG, BOUNCE, SKIP BACK first
				graine::addAtelier(*L, atel);     // (lot2012 graine2) ATELIER's renders before them
			}
			catch (...) {
			}
			if (!L)
				L = new foret::SampleLibrary;
			graine::FolderLib* B = nullptr;
			if (!base) {
				B = new graine::FolderLib;
				try {
					B->build(bank, 200000, &scanStop_);
					B->tags.reset(new std::atomic<uint32_t>[B->files.size()]);
					for (size_t i = 0; i < B->files.size(); ++i)
						B->tags[i].store(UINT32_MAX, std::memory_order_relaxed);
					graine::filegen::classify(*B);  // (graine3) each file's role and styles, for GEN FILES
				}
				catch (...) {
					B->files.clear();
				}
			}
			scanLib_ = L;
			scanBase_ = kept;
			scanBank_ = B;
			scanDone_.store(true, std::memory_order_release);
		});
	}
	/// UI thread: the lists read, handed over; the old ones freed 5 s later.
	void takeScan() {
		if (!scanDone_.load(std::memory_order_acquire))
			return;
		scanThread_.join();
		scanning_ = false;
		scanDone_.store(false, std::memory_order_relaxed);
		const double now = system::getTime();
		if (filesLib_)
			retiredLibs_.emplace_back(now, std::move(filesLib_));
		filesLib_.reset(scanLib_);
		files_.store(filesLib_.get(), std::memory_order_release);
		baseLib_ = std::move(scanBase_);  // (lot2012 graine2)
		if (scanBank_) {  // (lot2012 graine2) a refresh of the heads keeps the bank
			if (bankLib_)
				retiredBanks_.emplace_back(now, std::move(bankLib_));
			bankLib_.reset(scanBank_);
			restoreTags(*bankLib_);
			bank_.store(bankLib_->files.empty() ? nullptr : bankLib_.get(), std::memory_order_release);
		}
		scanLib_ = nullptr;
		scanBank_ = nullptr;
	}
	void freeRetired() {
		const double now = system::getTime();
		while (!retiredLibs_.empty() && now - retiredLibs_.front().first > 5.0)
			retiredLibs_.erase(retiredLibs_.begin());
		while (!retiredBanks_.empty() && now - retiredBanks_.front().first > 5.0)
			retiredBanks_.erase(retiredBanks_.begin());
	}
	~Graine() {
		dropStaged();  // (corr flux F4)
		scanStop_.store(true);
		if (scanThread_.joinable())
			scanThread_.join();
		delete scanLib_;
		delete scanBank_;
	}

	// (lot2012 retourB) The files the slots held, by id (pushgraine::Surface::fileId):
	// Undo and the anchor load one back. 256 of them (Undo: 16 levels of 8 slots).
	struct FileMemo {
		uint32_t id = 0;
		std::string path;
	};
	FileMemo fileMemo_[256];
	uint32_t fileIdNext_ = 0;
	/// Slot `slot`'s file is `path` now ("" none; `held`: a take not written): a new id
	/// (odd: drawn), or `back` again.
	void fileIdSet(int slot, const std::string& path, bool drawn, uint32_t back = 0, bool held = false) {
		if (slot < 0 || slot >= graine::kSlots)
			return;
		uint32_t id = back;
		if (!id && (held || !path.empty())) {
			fileIdNext_ += 2;
			if (!fileIdNext_)
				fileIdNext_ = 2;
			id = fileIdNext_ | (drawn ? 1u : 0u);
			FileMemo& f = fileMemo_[(id >> 1) & 255u];
			f.id = id;
			f.path = path;
		}
		// (lot2012 retour) by hand: a file that is neither a draw nor one Undo / the anchor brought back
		surface_->fileHand[slot].store(id && !drawn && !back, std::memory_order_release);
		surface_->fileId[slot].store(id, std::memory_order_release);
	}
	// (uifin) The layers of the file Delete + slot took out last, for the Undo that brings it
	// back (`cutFor_` = its id). UI thread; called before the slot's paths are forgotten.
	std::string cutLay_[graine::kLoadSlots];
	uint32_t cutFor_[graine::kSlots] = {};
	void cutLayers(int s) {
		const uint32_t cut = surface_->cutId[s].load(std::memory_order_acquire);
		if (!cut || cutFor_[s] == cut || surface_->fileId[s].load(std::memory_order_acquire))  // a layer alone: not this
			return;
		cutFor_[s] = cut;
		for (int i = s + graine::kSlots; i < graine::kLoadSlots; i += graine::kSlots)
			cutLay_[i] = paths_[i];
	}
	/// (lot2012 retourB) UI thread: the files Undo or the anchor want back, loaded as Browse loads.
	void serviceFileBack() {
		const uint32_t m = surface_->fileBackMask.exchange(0, std::memory_order_acq_rel);
		if (!m)
			return;
		int back = 0, gone = 0;
		for (int s = 0; s < graine::kSlots; s++) {
			if (!((m >> s) & 1u))
				continue;
			const uint32_t id = surface_->fileBack[s].load(std::memory_order_relaxed);
			const FileMemo& f = fileMemo_[(id >> 1) & 255u];
			if (!id || f.id != id || f.path.empty() || !system::isFile(f.path)) {
				gone++;
				continue;
			}
			const std::string path = f.path;
			const uint32_t leaves = surface_->fileId[s].load(std::memory_order_acquire);
			loadFileInto(s, path, (id & 1u) != 0, id);
			if (cutFor_[s] == id) {  // (uifin) Delete + slot (or a User entry) undone: its layers too
				cutFor_[s] = leaves;  // and those of now wait for Redo
				for (int i = s + graine::kSlots; i < graine::kLoadSlots; i += graine::kSlots) {
					const std::string now = paths_[i];
					if (!cutLay_[i].empty() && system::isFile(cutLay_[i]))
						loadFileInto(i, std::string(cutLay_[i]));
					else
						layerOut(i);
					cutLay_[i] = now;
				}
			}
			back++;
		}
		if (back)
			flash("FILES BACK: %d file%s", back, back > 1 ? "s" : "");
		else if (gone)
			flash("FILES KEPT (not found)");
	}
	/// UI thread: layer `i` goes, its buffer too.
	void layerOut(int i) {
		if (!paths_[i].empty()) {
			surface_->loader.cancel(i);
			surface_->layOff[i % graine::kSlots][i / graine::kSlots - 1] = true;
		}
		paths_[i].clear();
		layGone_ &= ~(1u << i);
	}
	/// What a slot (or a layer) held when a file was asked for it: a file that cannot be
	/// read leaves the sound of before, and the patch keeps its path (not for a patch or
	/// a User entry read: its own path stays, the file may come back).
	struct Before {
		std::string path;
		uint32_t id = 0;
		bool hand = false, on = false;
	};
	Before before_[graine::kLoadSlots];
	void serviceFailures() {
		for (const graine::Loader::Failure& f : surface_->loader.takeFailures()) {
			const int i = f.first;
			if (i < 0 || i >= graine::kLoadSlots || paths_[i] != f.second)
				continue;  // another file asked since
			flash("S%d: %.26s", i % graine::kSlots + 1, f.why.empty() ? "cannot read this file" : f.why.c_str());  // (lot 20) why
			tell(string::f("GRAINE, slot %d: %s: %s", i % graine::kSlots + 1, system::getFilename(f.second).c_str(), f.why.empty() ? "cannot be read" : f.why.c_str()));
			if (!before_[i].on)
				continue;
			paths_[i] = before_[i].path;
			if (i < graine::kSlots) {
				surface_->fileHand[i].store(before_[i].hand, std::memory_order_release);
				surface_->fileId[i].store(before_[i].id, std::memory_order_release);
			}
			before_[i].on = false;
		}
	}
	/// (lot 20) UI thread: a line of the window (nothing in Rack: its log).
	static void tell(const std::string& what) {
		INFO("PushRack %s", what.c_str());
#ifdef PUSHRACK_APP
		if (facade::AppLinks::get().say)
			facade::AppLinks::get().say(what.c_str());
#endif
	}
	/// (lot 20) UI thread: files dropped (a folder: the sounds in it, by name), from slot `slot` up,
	/// one Undo for all of them.
	void dropFiles(const std::vector<std::string>& paths, int slot) {
		std::vector<std::string> all;
		const bool one = paths.size() == 1 && !system::isDirectory(paths[0]);
		for (const std::string& p : paths) {
			if (system::isDirectory(p)) {
				std::vector<std::string> in = system::getEntries(p);
				std::sort(in.begin(), in.end());
				for (const std::string& f : in)
					if (!system::isDirectory(f) && graine::FolderLib::soundExt(system::getExtension(f)) && system::getFilename(f).compare(0, 2, "._") != 0)
						all.push_back(f);
			}
			else if (one || graine::FolderLib::soundExt(system::getExtension(p)))  // a file alone, whatever it is: what is wrong with it is said
				all.push_back(p);
		}
		slot = std::max(0, std::min(graine::kSlots - 1, slot));
		if (all.empty()) {
			flash("DROP: no sound file there");
			tell("GRAINE: no sound file there");
			return;
		}
		pushgraine::Surface& s = *surface_;
		if (!s.dropIn.load(std::memory_order_acquire))  // else a drop just before is not kept yet: one entry for both
			for (int i = 0; i < graine::kSlots; i++)
				s.dropWas[i] = s.fileId[i].load(std::memory_order_acquire);
		const int n = std::min(static_cast<int>(all.size()), graine::kSlots - slot);
		for (int i = 0; i < n; i++) {
			loadFileInto(slot + i, all[static_cast<size_t>(i)], true);  // as a file drawn: Undo takes it back
			s.dropId[slot + i].store(s.fileId[slot + i].load(std::memory_order_acquire), std::memory_order_release);
		}
		s.dropIn.store(n, std::memory_order_release);
		if (n < static_cast<int>(all.size()))
			flash("DROP: %d of %d files", n, static_cast<int>(all.size()));
		else if (n > 1)
			flash("DROP: S%d to S%d", slot + 1, slot + n);
		else
			flash("LOAD S%d: %.18s...", slot + 1, graine::stemOf(all[0]).c_str());
	}
	/// UI thread: a file into a slot (read by the loader's thread). `drawn`: GEN FILES's;
	/// `back`: the id it had (Undo, the anchor), else a new one.
	void loadFileInto(int slot, const std::string& path, bool drawn = false, uint32_t back = 0) {
		if (slot < 0 || slot >= graine::kLoadSlots || path.empty())  // (graine3) a layer too
			return;
		Before was;
		was.path = paths_[slot];
		was.on = true;
		if (slot < graine::kSlots) {
			was.id = surface_->fileId[slot].load(std::memory_order_acquire);
			was.hand = surface_->fileHand[slot].load(std::memory_order_acquire);
		}
		if (back)
			fileIdSet(slot, path, drawn, back);  // (lot2012 retourB) its id again, even when kept
		// (corr flux F4, analyse finale E29) A set (or a patch) with the file the slot
		// already holds: not read again (a recall read every file again, one by
		// one: a voice of 5 min came 0.2 s after the first beat, the old buffer
		// playing the new settings meanwhile).
		if (!((layGone_ >> slot) & 1u) && graine::fileKept(paths_[slot], slot >= graine::kSlots || surface_->has(slot), path))
			return;
		layGone_ &= ~(1u << slot);
		before_[slot] = was;
		paths_[slot] = path;
		pathKept_ &= ~(1u << slot);
		if (!back)
			fileIdSet(slot, path, drawn);  // (lot2012 retourB)
		if (staged_[slot] && stagedPath_[slot] == path)
			return;  // (corr flux F4) read before GO, handed over by setTakesCommit()
		surface_->loader.ask(slot, path);
	}
	// (corr flux F4) The files of a set read before GO (setFilesStage, the UI
	// thread, as RECOLTE's loops), handed to the loader's ready buffers right
	// after the set's state (setTakesCommit): the slot plays its new file from
	// the set's first beat.
	graine::SlotBuf* staged_[graine::kLoadSlots] = {};
	std::string stagedPath_[graine::kLoadSlots];
	bool stagedOn_ = false;
	void dropStaged() {
		for (int i = 0; i < graine::kLoadSlots; i++) {
			delete staged_[i];
			staged_[i] = nullptr;
			stagedPath_[i].clear();
		}
		stagedOn_ = false;
	}
	/// The file a module JSON gives slot `i` ("" none).
	static std::string fileInJson(json_t* data, int i) {
		json_t* arr = i < graine::kSlots ? json_object_get(data, "files") : json_object_get(data, "layers");
		json_t* f = json_array_get(arr, static_cast<size_t>(i < graine::kSlots ? i : i - graine::kSlots));
		return json_is_string(f) ? std::string(json_string_value(f)) : std::string();
	}
	bool setFilesStage(json_t* moduleJ) override {
		dropStaged();
		json_t* data = json_object_get(moduleJ, "data");
		if (!data)
			return false;
		bool any = false;
		for (int i = 0; i < graine::kLoadSlots; i++) {
			std::string path = fileInJson(data, i);
			if (path.empty() || graine::fileKept(paths_[i], i >= graine::kSlots || surface_->has(i), path) || !system::isFile(path))
				continue;
			std::string err;
			if (graine::SlotBuf* b = graine::loadFile(path, err)) {
				staged_[i] = b;
				stagedPath_[i] = path;
				any = true;
			}
		}
		stagedOn_ = any;
		return any;
	}
	void setTakesCommit() override {
		if (!stagedOn_)
			return;
		for (int i = 0; i < graine::kLoadSlots; i++)
			if (staged_[i]) {
				if (paths_[i] == stagedPath_[i])  // the state asked for it: in now
					surface_->loader.put(i, staged_[i]);
				else
					delete staged_[i];
				staged_[i] = nullptr;
				stagedPath_[i].clear();
			}
		stagedOn_ = false;
	}
	/// UI thread (the panel's step): the library read the first time it is
	/// wanted; the files asked handed to the loader.
	void serviceFiles() {
		// (graine2) The lists are read on their own thread (his bank: 53 000 files), not here.
		// (lot2012 graine2) each opening: the recordings and ATELIER's renders read again
		// (a RENDER made a minute ago is listed); the roots only the first time.
		if (filesWanted_.exchange(false, std::memory_order_acq_rel))
			startScan(!filesLib_ || !baseLib_);
		if (rereadWanted_.exchange(false, std::memory_order_acq_rel))
			startScan();
		takeScan();
		freeRetired();
		// (lot2012 retour) The slots emptied first, then the files asked: a file asked right after
		// its slot was emptied (Undo then Redo, Delete + slot then Browse) lost its path here, the
		// slot played a file the patch did not save.
		if (uint32_t d = surface_->dropped.exchange(0, std::memory_order_acq_rel))  // (graine3) Delete + slot: its files forgotten
			for (int i = 0; i < graine::kLoadSlots; i++)
				if ((d >> i) & 1u) {
					if ((pathKept_ >> i) & 1u) {  // (corr 2212) emptied because its file is gone: the path stays
						pathKept_ &= ~(1u << i);
						continue;
					}
					cutLayers(i % graine::kSlots);
					paths_[i].clear();
					layGone_ &= ~(1u << i);
					fileIdSet(i, std::string(), false);  // (lot2012 retourB)
				}
		FileAsk a;
		while (fileAsks_.pop(a)) {
			const foret::SampleLibrary* L = files_.load(std::memory_order_acquire);
			const graine::FolderLib* B = bank_.load(std::memory_order_acquire);
			const bool inBank = B && a.index >= 0 && a.index < static_cast<int>(B->files.size());
			if (a.kind == FA_REREAD)
				startScan();
			else if (a.kind == FA_TAG && inBank && B == a.bank)
				editTag(*B, static_cast<size_t>(a.index), a.slot);
			else if (a.kind == FA_BANK_LOAD && inBank)
				loadFileInto(a.slot, B->files[static_cast<size_t>(a.index)].path);
			else if (a.kind == FA_BANK_PREVIEW && inBank)
				surface_->loader.askPreview(B->files[static_cast<size_t>(a.index)].path);
			else if (a.kind == FA_PREVIEW && L && a.index >= 0 && a.index < fileCount(L))
				surface_->loader.askPreview(fileOf(L, a.index).path);
			else if (a.kind == FA_LOAD && L && a.index >= 0 && a.index < fileCount(L))
				loadFileInto(a.slot, fileOf(L, a.index).path);
		}
		serviceFileGen();  // (graine3)
		serviceFileBack();  // (lot2012 retourB)
		serviceFailures();
		if (const uint32_t cut = surface_->loader.cutMask.exchange(0, std::memory_order_acq_rel))  // (lot 20)
			for (int i = 0; i < graine::kLoadSlots; i++)
				if ((cut >> i) & 1u) {
					flash("S%d: its first 6 minutes", i % graine::kSlots + 1);
					tell(string::f("GRAINE, slot %d: longer than 6 minutes, its first 6 are loaded", i % graine::kSlots + 1));
				}
		surface_->loader.freeTrash();
		serviceResample();
	}
	/// UI thread: RESAMPLE's next buffer made ready; a take done written to
	/// <Rack user>/PushRack/Samples/GRAINE (so the patch finds it again) and
	/// put into its slot.
	void serviceResample() {
		surface_->prepareResample();
		int slot = -1;
		graine::SlotBuf* b = nullptr;
		while (surface_->takeResample(slot, b)) {
			std::string dir = asset::user("PushRack/Samples/GRAINE");
			std::string path;
			try {
				system::createDirectories(dir);
				char stamp[48];
				std::snprintf(stamp, sizeof(stamp), "_%lld.wav", static_cast<long long>(system::getUnixTime()));
				path = system::join(dir, std::string(b->name) + stamp);
				// Two short takes may finish in the same second.
				const std::string base = path.substr(0, path.size() - 4);
				for (int n = 2; system::exists(path); ++n)
					path = base + "_" + std::to_string(n) + ".wav";
				if (!recolte::Wav::write(path, b->data.data(), b->frames, b->rate))
					path.clear();
			}
			catch (...) {
				path.clear();
			}
			paths_[slot] = path;  // not written: the take plays, the patch will not find it again
			// A take replaces audio just like a dropped file. Its predecessor
			// must be in the history even when both takes have the same length.
			auto& s = *surface_;
			if (!s.dropIn.load(std::memory_order_acquire))
				for (int i = 0; i < graine::kSlots; ++i)
					s.dropWas[i] = s.fileId[i].load(std::memory_order_acquire);
			fileIdSet(slot, path, true, 0, true);
			s.dropId[slot].store(s.fileId[slot].load(std::memory_order_acquire), std::memory_order_release);
			s.dropIn.store(1, std::memory_order_release);
			surface_->loader.put(slot, b);
		}
	}
	void renderFiles(core::Canvas& c) const {
		// (graine2) the two lists, the preview, read again: (lot2012 verif) on the
		// scene buttons 1, 2, 3, 4 and 8 (numbered here as on the Push)
		c.setLine(0, "");  // (corrjeu) no letter left between the columns
		c.setColumn(0, 0, view_ == 0 ? "1>LIBRAR" : "1 LIBRAR");
		c.setColumn(0, 1, view_ == 1 ? "2>BANK" : "2 BANK");
		c.setColumn(0, 2, "3 ATELIE");  // (lot2012 graine2) its renders, the newest first
		c.setColumn(0, 3, preview_ ? "4 PRV on" : "4 PRVoff");
		c.setColumn(0, 6, "scenes>");
		c.setColumn(0, 7, "8 REREAD");
		if (view_ == 1) {
			renderBank(c);
			return;
		}
		const foret::SampleLibrary* L = files_.load(std::memory_order_acquire);
		char b[40];
		if (!L) {
			c.setBlock(0, 2, "FILES: reading...");
			c.setBlock(0, 3, "Browse = close");
			return;
		}
		if (fileCount(L) == 0) {
			c.setBlock(0, 2, "FILES: none");
			c.setBlock(0, 3, "Docs\\PushRack\\Samples");
			return;
		}
		int at = std::max(0, std::min(fileCount(L) - 1, fileAt_));
		const foret::SampleFile& f = fileOf(L, at);
		bool isBreak = at < static_cast<int>(L->breaks.size());
		const char* fam = isBreak ? (f.source == foret::SRC_ATELIER ? "ATELIER" : "BREAK") : f.group >= 0 && f.group < foret::kSoundFamilies ? foret::kSoundFamilyName[f.group] : "";
		std::snprintf(b, sizeof(b), "FILE %d/%d %s", at + 1, fileCount(L), fam);
		c.setBlock(0, 2, b);
		const bool atel = isBreak && f.source == foret::SRC_ATELIER && f.stem.size() > 8;  // (lot2012 graine2) "ATELIER_" not shown twice
		std::snprintf(b, sizeof(b), "%.17s", f.stem.c_str() + (atel ? 8 : 0));
		c.setBlock(0, 3, b);
		c.setColumn(1, 0, "File");
		c.setColumn(2, 0, f.a);
		c.setColumn(1, 1, "Family");
		c.setColumn(2, 1, fam);
		for (int t = 0; t < graine::kSlots; t++) {
			std::snprintf(b, sizeof(b), "> S%d", t + 1);
			c.setBottomColumn(t, b);
		}
	}

	void renderBank(core::Canvas& c) const {
		const graine::FolderLib* B = bank_.load(std::memory_order_acquire);
		char b[40];
		if (!B) {
			c.setBlock(0, 2, "BANK: none yet");
			c.setBlock(0, 3, "right click: Sample bank");
			return;
		}
		const int all = static_cast<int>(B->files.size());
		const int at = std::max(0, std::min(all - 1, bankAt_));
		const int f = B->folderOf(at);
		const graine::FolderLib::Folder& fo = B->folders[static_cast<size_t>(std::max(0, f))];
		std::snprintf(b, sizeof(b), "BANK %d/%d", at + 1, all);
		c.setBlock(0, 2, b);
		// The folder's end (the deepest part says the most).
		const size_t n = fo.rel.size();
		std::snprintf(b, sizeof(b), "%s", n > 17 ? fo.rel.c_str() + (n - 17) : (n ? fo.rel.c_str() : "(top)"));
		c.setBlock(1, 2, b);
		std::snprintf(b, sizeof(b), "%.17s", B->files[static_cast<size_t>(at)].name.c_str());
		c.setBlock(0, 3, b);
		std::snprintf(b, sizeof(b), "%d/%d", at - fo.first + 1, fo.count);
		c.setBlock(1, 3, b);
		c.setColumn(1, 0, "File");
		c.setColumn(2, 0, b);
		c.setColumn(1, 1, "Folder");
		c.setColumn(0, 4, "5 Toggle");
		c.setColumn(0, 5, "6 Auto");
		c.setColumn(1, 2, "Tag");
		c.setColumn(2, 2, graine::kGenNames[tagStyle()]);
		const auto idx = static_cast<size_t>(at);
		c.setColumn(1, 3, B->tags[idx].load(std::memory_order_relaxed) == UINT32_MAX ? "AUTO" : "EDIT");
		c.setColumn(2, 3, (B->genreMask(idx) & (1u << tagStyle())) ? "ON" : "OFF");
		std::snprintf(b, sizeof(b), "%d/%d", f + 1, static_cast<int>(B->folders.size()));
		c.setColumn(2, 1, b);
		for (int t = 0; t < graine::kSlots; t++) {
			std::snprintf(b, sizeof(b), "> S%d", t + 1);
			c.setBottomColumn(t, b);
		}
	}

	// --- the panel, both ways --------------------------------------------------------------
	void readPanel() {
		pushgraine::Surface& s = *surface_;
		for (int i = 0; i < core::kModIns; i++) {
			float p = params[MODAMT_PARAM + i].getValue();
			if (p != syncedAmt_[i])
				s.mod.a.amount[i] = syncedAmt_[i] = p;
		}
		for (int i = 0; i < graine::P_COUNT; i++) {
			float p = params[PANEL_PARAM + i].getValue();
			if (p != synced_[i]) {
				s.set.v[i] = graine::clampParam(i, p);
				synced_[i] = p;
			}
		}
	}
	void writePanel() {
		pushgraine::Surface& s = *surface_;
		for (int i = 0; i < core::kModIns; i++)
			if (s.mod.a.amount[i] != syncedAmt_[i]) {
				params[MODAMT_PARAM + i].setValue(s.mod.a.amount[i]);
				syncedAmt_[i] = s.mod.a.amount[i];
			}
		for (int i = 0; i < graine::P_COUNT; i++)
			if (s.set.v[i] != synced_[i]) {
				params[PANEL_PARAM + i].setValue(s.set.v[i]);
				synced_[i] = s.set.v[i];
			}
		s.dirty = false;
	}
	void onFocusChanged(bool f) override {
		if (!f) {
			surface_->releaseAll();
			if (filesOpen_)
				surface_->prevStop = true;
			filesOpen_ = false;
		}
	}
	void onPushEvent(const PushEvent& e) override {
		bounceSync();  // (corrlis) the pad that thaws it is heard
		readPanel();
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e);
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { surface_->capture(s); });
		writePanel();
		bankAsked();
		// (corr2 surface, S8) LIBERTE turned on the page: the Instrument's dose too (saved)
		if (surface_->libertyTurned) {
			surface_->libertyTurned = false;
			askLiberty(surface_->genLiberty);
		}
	}
	// --- (graine2) the bank (User: the charter, section 5) ---------------------------------------
	const char* userFolder() const override { return "Graine"; }
	void userCapture() override {
		readPanel();
		surface_->userCapture();
	}
	/// (graine3) The layers' files: "layers", slot + kSlots x (layer - 1); absent = none.
	void layersToJson(json_t* rootJ) const {
		bool any = false;
		for (int i = graine::kSlots; i < graine::kLoadSlots; i++)
			any = any || !paths_[i].empty();
		if (!any)
			return;
		json_t* lay = json_array();
		for (int i = graine::kSlots; i < graine::kLoadSlots; i++)
			json_array_append_new(lay, paths_[i].empty() ? json_null() : json_string(paths_[i].c_str()));
		json_object_set_new(rootJ, "layers", lay);
	}
	void layersFromJson(json_t* rootJ) {
		json_t* lay = json_object_get(rootJ, "layers");
		for (int i = graine::kSlots; i < graine::kLoadSlots; i++) {
			json_t* f = json_array_get(lay, static_cast<size_t>(i - graine::kSlots));
			if (json_is_string(f) && system::isFile(json_string_value(f)))
				loadFileInto(i, json_string_value(f));  // (corr flux F4) the same file: kept, not read again
			else {
				layerOut(i);  // (corr 2212) the layer of before goes, its buffer too
				if (json_is_string(f)) {  // (corrlis) not there (its disk away): kept, as the slot's own
					paths_[i] = json_string_value(f);
					layGone_ |= 1u << i;
					surface_->filesMissing.fetch_or(1 << (i % graine::kSlots), std::memory_order_acq_rel);
				}
			}
		}
	}
	/// The files of a patch, or of a User entry (`user`: Undo gives those of before back).
	void filesFromJson(json_t* rootJ, bool user) {
		pushgraine::Surface& s = *surface_;
		// (corr 2212) Every slot is the patch's: one it leaves empty (or whose file is gone)
		// gives up the file of before (a set recalled kept it, and saved it).
		s.filesMissing.store(0, std::memory_order_release);
		pathKept_ = 0;
		json_t* files = json_object_get(rootJ, "files");
		for (int i = 0; i < graine::kSlots; i++) {
			json_t* f = json_array_get(files, static_cast<size_t>(i));
			const uint32_t was = s.fileId[i].load(std::memory_order_acquire);
			if (user) {
				s.userIn.fileWas[i] = was;
				if (was) {
					cutFor_[i] = was;
					for (int j = i + graine::kSlots; j < graine::kLoadSlots; j += graine::kSlots)
						cutLay_[j] = paths_[j];
				}
			}
			if (json_is_string(f) && system::isFile(json_string_value(f))) {
				s.unloadAsk[i] = false;  // (a set just before had emptied it)
				uint32_t bits = 0;
				for (int j = 0; j < graine::kLayers; j++)
					bits |= 1u << (i + graine::kSlots * j);
				s.dropped.fetch_and(~bits, std::memory_order_acq_rel);
				loadFileInto(i, json_string_value(f), user);  // `user`: as a file drawn, one Undo takes back
				if (user && s.fileId[i].load(std::memory_order_acquire) == was)
					cutFor_[i] = 0;  // the same file: kept
				continue;
			}
			if (s.has(i) || !paths_[i].empty()) {
				if (user)
					s.cutId[i].store(was, std::memory_order_release);
				paths_[i].clear();
				fileIdSet(i, std::string(), false);
				s.unloadSlot(i);
			}
			if (json_is_string(f)) {
				paths_[i] = json_string_value(f);  // kept: the file may come back
				pathKept_ |= 1u << i;
				s.filesMissing.fetch_or(1 << i, std::memory_order_acq_rel);  // (graine2) said on the display
			}
		}
		layersFromJson(rootJ);  // (graine3)
		for (int i = graine::kSlots; i < graine::kLoadSlots; i++)
			if (((pathKept_ >> (i % graine::kSlots)) & 1u) && !paths_[i].empty())
				pathKept_ |= 1u << i;
		for (Before& b : before_)
			b.on = false;
	}
	/// (corrlis) Bit i: layer i's file is not there: its path is in the patch, no buffer holds it.
	uint32_t layGone_ = 0;
	/// (corr 2212) Bit i: slot i's file is not there, its path stays in the patch when the slot empties.
	uint32_t pathKept_ = 0;
	json_t* userEncode() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Graine"));
		std::string text;
		pushgraine::Surface::userText(surface_->userSnap, text);
		json_object_set_new(rootJ, "state", json_stringn(text.c_str(), text.size()));
		json_t* files = json_array();
		for (int i = 0; i < graine::kSlots; i++)
			json_array_append_new(files, paths_[i].empty() ? json_null() : json_string(paths_[i].c_str()));
		json_object_set_new(rootJ, "files", files);
		layersToJson(rootJ);  // (graine3)
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* st = json_object_get(rootJ, "state");
		if (!json_is_string(machine) || std::string(json_string_value(machine)) != "Graine" || !json_is_string(st))
			return false;
		pushgraine::Surface::userRead(json_string_value(st), surface_->userIn);
		// The files: those found go to the loader now; a file moved is said on the display.
		filesFromJson(rootJ, true);
		return true;
	}
	void userApply() override {
		readPanel();
		surface_->userApply();
		writePanel();
	}
	/// USER of the panel's editor: as User on the Push.
	void bankAsked() {
		if (!surface_->userSaveAsked)
			return;
		surface_->userSaveAsked = false;
		if (userBank_.saving())
			flash("USER: still writing the last one");
		else {
			userCapture();
			userBank_.askSave();
			flash("USER: saving...");
		}
	}
	void context() {
		pushgraine::Surface& s = *surface_;
		s.swing = swing();
		s.bpm = transport().bpm.load(std::memory_order_relaxed);
		s.root = root();
		s.scale = &scale();
	}
	void onTick(int64_t tick) override {
		bounceSync();  // (corrlis) the step of this tick is heard when a scene has just thawed it
		context();
		surface_->setRunning(running());
		surface_->dir = playDir();  // (corrjeu, M9) DIRECTION
		surface_->straightTicks = transport().beatTicks.load(std::memory_order_relaxed);
		surface_->onTick(tick);
	}

	void processAudio(const ProcessArgs& args) override {
		pushgraine::Surface& s = *surface_;
		if (s.sampleRate != args.sampleRate)
			s.setSampleRate(args.sampleRate);
		if (--panelCountdown_ <= 0 || s.dirty) {
			panelCountdown_ = 32;
			if (s.genLateMask && !s.dirty) {  // (29/12) the files of GEN are in: their notes, over the cells as they are now
				readPanel();
				s.genLate();
			}
			if (s.dirty)
				writePanel();
			readPanel();
			context();
		}
		const int a = askSlot.load(std::memory_order_relaxed) < 0 ? -1 : askSlot.exchange(-1, std::memory_order_acq_rel);
		if (a >= 0 && a < graine::kSlots) {
			s.onEvent(PushEvent::padDown(pushgraine::Surface::kRowSlots, a, 100));
			s.onEvent(PushEvent::padUp(pushgraine::Surface::kRowSlots, a));
		}
		s.takeLiveAsk();
		s.takeJackAsk();
		if (s.takeEditorAsks() > 0) {  // (graine2) the editor of the panel
			s.dirty = true;
			bankAsked();
		}
		if (--editorCountdown_ <= 0) {
			editorCountdown_ = static_cast<int>(args.sampleRate / 30.f);
			s.mod.publish();  // LINKS reads the published routes, even with the editor closed
			s.publishEditor();
		}
		s.engine.notesOff = notesOff.load(std::memory_order_relaxed);  // (corr2 rythme, R1)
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
		// (corr flux F14) LIANE's hits on GRAINE: lane n = slot n, at its velocity.
		for (int lane = 0; lane < core::kLianeLanes; lane++) {
			float lv = 0.f;
			int ld = 0;
			if (core::LianeHits::get().take(core::LianeHits::LH_GRAINE, lianeIn_, lane, lv, ld) && lane < graine::kSlots && !s.engine.notesOff)
				s.play(s.hitOf(lane, -1, lv, -1), running() ? s.tickNow : -1);
		}
		float tv = inputs[TRIG_INPUT].getVoltage();
		if (!trigHigh_ && tv >= 1.f) {
			trigHigh_ = true;
			if (!s.engine.notesOff)  // (corr2 rythme, R1) Core's musical mute
				s.play(s.hitOf(s.sel, -1, 0.8f, -1), running() ? s.tickNow : -1);
		}
		else if (trigHigh_ && tv <= 0.5f)
			trigHigh_ = false;
		bounceSync();
		s.duckIn = s.now()[graine::P_DUCK] > 0.001f ? core::SidechainBus::get().read(args.frame) : 0.f;
		s.ownSlot = slot.load(std::memory_order_relaxed);  // (lot1512 resample) Record held + its own slot = OWN
		if (s.resWantsSource())  // (graine2) RESAMPLE from elsewhere: fetched only while armed or recording
			fetchResSource(args);
		float l = 0.f, r = 0.f;
		s.prevAllowed = filesOpen_ && preview_;
		s.process(voiceOn(), l, r);
		duckReport_(id, args.frame, s.engine.duckDepth > 0.001f ? s.engine.duckLaw.taken() : 0.f);
		s.cvOutputs();
		outputs[TRIG_OUTPUT].setVoltage(s.trigLeft > 0 ? 10.f : 0.f);
		s.advance(args.sampleTime);
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(s.cvOut[o]);
		outputs[OUT_L_OUTPUT].setVoltage(l);
		outputs[OUT_R_OUTPUT].setVoltage(r);
		shareAudio(args, l, r, outputs[OUT_L_OUTPUT].isConnected() || outputs[OUT_R_OUTPUT].isConnected());
		shareSends(args, s.sendL[0], s.sendR[0], s.sendL[1], s.sendR[1], s.sendL[2], s.sendR[2], s.sendL[3], s.sendR[3]);
		if (++publishCount_ >= 512) {
			publishCount_ = 0;
			s.publishState();
		}
		if (s.dirty)
			writePanel();
	}

	// --- (graine2) RESAMPLE's source, as RECOLTE's (recolte/Sources.hpp) ---------------------------
	int srcSlot_ = -1, srcScan_ = 0;
	uint32_t srcRef_ = 0;
	/// The machine of slot `slot` (not GRAINE itself): its AudioLink, nullptr when none.
	const core::AudioLink* slotLink(const ProcessArgs& args, int slot) {
		core::Registry& reg = core::Registry::get();
		if (slot != srcSlot_ || --srcScan_ <= 0) {
			srcSlot_ = slot;
			srcScan_ = static_cast<int>(args.sampleRate / 4.f);
			srcRef_ = 0;
			reg.forEach([&](Instrument* inst) {
				if (inst != this && inst->slot.load(std::memory_order_relaxed) == slot)
					srcRef_ = reg.refOf(inst);
			});
		}
		Instrument* src = reg.resolve(srcRef_);
		return src && src != this ? &src->audioLink : nullptr;
	}
	void fetchResSource(const ProcessArgs& args) {
		pushgraine::Surface& s = *surface_;
		float l = 0.f, r = 0.f;
		bool ok = false;
		switch (s.resSrc) {
			case pushgraine::RS_MASTER: ok = core::masterInsert().take(args.frame, l, r); break;
			case pushgraine::RS_MINUS:
				ok = core::masterMinus().read(args.frame - 1, l, r) || core::masterInsert().take(args.frame, l, r);
				break;
			case pushgraine::RS_IN:
				ok = inputs[IN_L_INPUT].isConnected();
				l = inputs[IN_L_INPUT].getVoltageSum();
				r = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : l;
				break;
			default: {
				if (s.resSrc >= pushgraine::RS_BUS1) {  // (lot1512 resample, nuit) a return of Core
					ok = core::busTap(s.resSrc - pushgraine::RS_BUS1).read(args.frame - 1, l, r);
					break;
				}
				if (s.resSrc >= pushgraine::RS_REC1) {  // a track of RECOLTE (muted too)
					ok = core::recolteTrackTap(s.resSrc - pushgraine::RS_REC1).read(args.frame - 1, l, r);
					break;
				}
				const core::AudioLink* link = slotLink(args, s.resSrc - pushgraine::RS_SLOT1);
				ok = link && !link->patched.load(std::memory_order_relaxed) && link->read(args.frame - 1, l, r);
				if (s.resMute && link)  // (lot1512 resample, nuit) RES.MUTE: Core lets it play on muted
					if (Instrument* in = core::Registry::get().resolve(srcRef_))
						in->mutedTakeAt.store(args.frame, std::memory_order_relaxed);
				break;
			}
		}
		s.resInOk = ok;
		s.resInL = l;
		s.resInR = r;
	}

	void render(core::Canvas& c) override {
		surface_->render(c);
		if (filesOpen_)
			renderFiles(c);
		surface_->publishState();
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}
	void onReset() override {
		Instrument::onReset();
		pushgraine::Surface& s = *surface_;
		for (auto& sc : s.scene)
			sc = graine::Scene();
		s.sceneNow = s.queued = -1;
		s.sceneChain.clear();
		s.liveSet.a.clear();
		s.liveSet.learning = -1;
		s.mod.a.clear();
		s.mod.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			s.mod.a.amount[i] = syncedAmt_[i] = params[MODAMT_PARAM + i].getValue();
		s.routeLfo.unpack(core::ModLfo().pack());
		s.sel = 0;
		s.undo.clear();
		s.kit = graine::Kit();
		s.seq = graine::Seq();
		s.resSrc = pushgraine::RS_OWN;  // (graine2)
		s.resLen = pushgraine::RL_4;
		s.resDest = pushgraine::RD_SEL;
		s.resMute = s.recWrite = false;
		s.slotMute = s.slotSolo = 0;
		s.mutesAsked.clear();
		s.engine.audible = s.audibleMask();
		s.genTrimSet(1.f);  // the level of the GEN of before, its measure stopped
		s.genDrawn = s.genDrawnDone = 0;
		for (int k = 0; k < graine::kSlots; k++)  // (graine2) no insert
			s.insPut(k, core::InsertState());
		s.set.defaults();
		for (int i = 0; i < graine::P_COUNT; i++) {
			params[PANEL_PARAM + i].setValue(s.set.v[i]);
			synced_[i] = s.set.v[i];
		}
		s.engine.fadeAll(5.f);
		// (lot2012 retourB) Initialize: all new. What waits (a GEN, a MUTATE, files drawn
		// or wanted back) goes, no anchor, GEN FILES off, the slots empty (files forgotten).
		s.genBar.cancel();
		s.cancelFileGen();
		s.fileBackMask.store(0, std::memory_order_release);
		s.anchorKit = graine::Kit();
		s.anchorSeq = graine::Seq();
		s.anchorSet = s.anchorFilesWait = false;
		s.targetAsk = -1;
		s.genFiles = pushgraine::GF_OFF;
		dropStaged();
		for (int i = 0; i < graine::kLoadSlots; i++) {
			paths_[i].clear();
			fileIdSet(i, std::string(), false);
		}
		for (int k = 0; k < graine::kSlots; k++) {
			s.anchorFile[k] = 0;
			s.unloadSlot(k);  // the audio thread lets the files (and layers) go; a read on its way is void (lot2012 retour)
		}
		s.filesMissing.store(0, std::memory_order_release);
	}

	// --- the patch -------------------------------------------------------------------------
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "voice", voiceToJson());
		std::string text;
		surface_->save(text);
		json_object_set_new(rootJ, "state", json_stringn(text.c_str(), text.size()));
		json_t* files = json_array();
		for (int i = 0; i < graine::kSlots; i++)
			json_array_append_new(files, paths_[i].empty() ? json_null() : json_string(paths_[i].c_str()));
		json_object_set_new(rootJ, "files", files);
		layersToJson(rootJ);  // (graine3)
		char chain[core::kChainTextMax];
		surface_->chainSave(chain, sizeof(chain));
		if (chain[0])
			json_object_set_new(rootJ, "sceneChain", json_string(chain));
		json_object_set_new(rootJ, "live", facade::liveToJson(surface_->liveSet, pushgraine::modTable()));
		{  // (graine2) the editor of the panel
			json_t* ed = json_object();
			json_object_set_new(ed, "follow", json_boolean(surface_->editor.follow.load()));
			json_object_set_new(ed, "tab", json_integer(surface_->editor.panelTab.load()));
			json_object_set_new(ed, "element", json_integer(surface_->editor.panelElement.load()));
			json_object_set_new(rootJ, "editor", ed);
		}
		facade::modRoutesToJson(rootJ, surface_->mod, pushgraine::modTable());
		{
			const core::ModTable& mt = pushgraine::modTable();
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
		{  // (corrlis) the level of a GEN still sought; absent: none
			const std::string level = surface_->levelSave();
			if (!level.empty())
				json_object_set_new(rootJ, "genLevel", json_string(level.c_str()));
		}
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		voiceFromJson(rootJ);
		pushgraine::Surface& s = *surface_;
		for (int i = 0; i < graine::P_COUNT; i++) {
			s.set.v[i] = graine::clampParam(i, params[PANEL_PARAM + i].getValue());
			synced_[i] = params[PANEL_PARAM + i].getValue();
		}
		if (json_t* st = json_object_get(rootJ, "state"))
			s.load(json_string_value(st));
		filesFromJson(rootJ, false);
		json_t* chainJ = json_object_get(rootJ, "sceneChain");
		s.chainLoad(chainJ ? json_string_value(chainJ) : nullptr);
		facade::liveFromJson(json_object_get(rootJ, "live"), s.liveSet, pushgraine::modTable());
		{
			const core::ModTable& mt = pushgraine::modTable();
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
		facade::modRoutesFromJson(rootJ, s.mod, pushgraine::modTable());
		{  // (graine2) the editor of the panel; absent = the panel's tab, not following
			json_t* ed = json_object_get(rootJ, "editor");
			core::EditorLink& el = s.editor;
			el.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
			el.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
			el.panelElement.store(ed ? math::clamp(static_cast<int>(json_integer_value(json_object_get(ed, "element"))), 0, graine::kSlots - 1) : 0);
		}
		json_t* lfo = json_object_get(rootJ, "modLfo");
		s.routeLfo.unpack(lfo ? static_cast<int>(json_integer_value(lfo)) : core::ModLfo().pack());
		if (const char* level = json_string_value(json_object_get(rootJ, "genLevel")))  // (corrlis) once all is read
			surface_->levelLoad(level);
	}
};

static_assert(static_cast<int>(Graine::PANEL_PARAM) == 0, "the ids of the params are those of graine::Param");

#include "../facades/GraineFacade.hpp"

Model* modelGraine = createModel<Graine, GraineWidget>("Graine");
