// Chant — the melody machine, written for the Push: phrases on the scene
// buttons, a keyboard lit by the harmony of the moment, the steps of every
// machine, eight phrase transforms, Continue, a counter-melody, a derived
// bass. No sound of its own: it plays the PushRack synth next to it with no
// cable (core/NoteLink.hpp: a mono synth the melody, a poly synth the melody
// and the counter-melody on its melody lane, a bass machine the derived bass),
// with the expression whole (NoteFrame: pitch as it moves, velocity, pressure,
// a number a note), and anything through its jacks. It follows the chord of a
// Push Chords or of CANOPÉE anywhere in the rack (core/HarmonyLink.hpp), and
// plays what comes into its V/OCT and GATE inputs as keys.
// The assignable jacks (core/ModIn.hpp, the same on the seven machines):
// MOD 1-4 add their CV to the setting chosen (a phrase, style or playing
// setting of the tabs: density, variation, energy, transposition, the
// counter-melody...), without moving its knob; CV OUT 1-2 give the source
// chosen (the root of the chord followed, where the phrase is, the derived
// bass, the density of the phrase, LFO, ENERGY, MORPH, or any setting).
//
// Everything that decides what comes out is in ChantCore.hpp (Rack-free,
// tested); this file is the module around it: params, jacks, the synths next
// door, the bank, the patch. The panel is src/facades/ChantFacade.hpp.
// (2026-10-27) "autoStore" in the patch: AUTO STORE of the scenes (a scene
// left keeps what it played); absent (a patch of before) = off; Initialize = on.
#include "../plugin.hpp"
#include "../core/HarmonyLink.hpp"
#include "../core/SeedSeen.hpp"
#include "../core/Instrument.hpp"
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"  // (2026-11-05) the routes of MOD in the patch
#include "ChantCore.hpp"
#include "ChantClip.hpp"
#include "ChantGenres.hpp"  // (lot 0812C genre)
#include "ChantMute.hpp"  // (corr2 melodie, M1) the musical mute
#include "RackLinks.hpp"  // (2026-11-12) FROM, TARGET, RACINE by its type

#include <cstdio>
#include <string>
#include <vector>

using namespace push;

struct Chant : Instrument {
	// The assignable jacks (2026-10-25) are added at the end of each list.
	// (2026-12-10) GEN IN and MUTATE IN at the end: the patches of before keep their cables.
	enum InputId { VOCT_INPUT, GATE_INPUT, ENUMS(MOD_INPUT, core::kModIns), GEN_INPUT, MUTATE_INPUT, NUM_INPUTS };
	enum OutputId {
		VOCT_OUTPUT, GATE_OUTPUT, VEL_OUTPUT, PRESS_OUTPUT, EXPR_OUTPUT,
		CTR_VOCT_OUTPUT, CTR_GATE_OUTPUT, CLOCK_OUTPUT, END_OUTPUT,
		ENUMS(CVOUT_OUTPUT, core::kCvOuts),
		NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };
	/// The params: CHANT's settings (ids = chant::Param), then the amounts of MOD 1-4.
	/// (lot 0612, answer) The settings after kRackParams (ANSWER's) are no Rack
	/// params: the amounts keep their ids; they are saved under "answer".
	static constexpr int MODAMT_PARAM = chant::kRackParams;
	static constexpr int NUM_PARAMS = chant::kRackParams + core::kModIns;
	/// The patch: 1 = before the parts (no derived bass), 2 = the charter (2026-10-25).
	static constexpr int kVersion = 2;

	chant::Core core_;
	int64_t frame_ = 0;
	bool wasRunning_ = false;
	dsp::SchmittTrigger gateIn_;
	dsp::SchmittTrigger genIn_, mutateIn_;  // (2026-12-10) GEN IN, MUTATE IN

	// The synths next door ([0] = left, [1] = right), found again at every sample.
	struct Side {
		int64_t seen = -2;
		Instrument* inst = nullptr;
		core::Registry::Ref ref = 0;  // inst is touched only while this resolves to it
		int voices = 0;
		bool bass = false;
		bool still = false;  // (29/12) it reads the pitch as the note starts (ROSEE, GRAINE)
		bool named = false;  // (29/12) taken as the machine of Plays, not as the one next door
		int bassRank = 0;  // (lot 0812D repliques) chant::bassRankOfSlug
		const char* name = nullptr;
		const char* tag = nullptr;
		bool refused = false;
		int state = core::NoteLink::Off;
		chant::MuteFrame mute;  // (corr2 melodie, M1) no new note to it while Core mutes CHANT
	};
	chant::MuteLane muteMel_, muteCtr_;  // (corr2 melodie, M1) the GATE jacks, the CHOIR's vowel
	Side side_[2];
	Side cast_[chant::Cast::kMax];  // (app) WHO PLAYS IT: those chosen one by one
	char nameBuf_[2][12] = {"CHANT", "CHANT"};
	std::atomic<int> nameFront_{0};
	// What the panel draws (core/ChantCore.hpp, View), double-buffered.
	chant::View views_[2];
	std::atomic<int> viewFront_{0};
	// Asks of the panel (the UI thread), taken on the audio thread: a scene, a
	// factory phrase, a phrase pasted.
	std::atomic<int> askScene{-1}, askFactory{-1};
	chant::Phrase pasteIn;
	std::atomic<bool> askPaste{false};
	unsigned genTick_ = 0;  // (chant2) samples of a GEN being written
	int editorPublish_ = 0;  // samples since the editor of the panel was published

	Chant() {
		core_.genSpread = true;  // (chant2)
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		for (int i = 0; i < chant::kRackParams; i++) {
			const chant::ParamSpec& s = chant::kSpec[i];
			if (s.kind == core::DEV_SWITCH) {
				std::vector<std::string> names;
				std::string all = s.steps;
				size_t at = 0;
				while (true) {
					size_t bar = all.find('|', at);
					names.push_back(all.substr(at, bar == std::string::npos ? std::string::npos : bar - at));
					if (bar == std::string::npos)
						break;
					at = bar + 1;
				}
				configSwitch(i, s.min, s.max, s.def, s.name, names);
			}
			else {
				configParam(i, s.min, s.max, s.def, s.name);
				if (s.snap)
					paramQuantities[i]->snapEnabled = true;
			}
		}
		configInput(VOCT_INPUT, "V/oct: a keyboard or a sequencer plays CHANT (and Record writes it)");
		configInput(GATE_INPUT, "Gate: a note while it is above 1 V (a new semitone under the gate: legato)");
		configOutput(VOCT_OUTPUT, "V/oct (channel 1: the melody, 2: the counter-melody)");
		configOutput(GATE_OUTPUT, "Gate (channel 1: the melody, 2: the counter-melody)");
		configOutput(VEL_OUTPUT, "Velocity, 0 to 10 V (2 channels)");
		configOutput(PRESS_OUTPUT, "Pressure of the pad, 0 to 10 V");
		configOutput(EXPR_OUTPUT, "Expression: the energy (and the pressure set to brightness), 0 to 10 V");
		configOutput(CTR_VOCT_OUTPUT, "Counter-melody V/oct");
		configOutput(CTR_GATE_OUTPUT, "Counter-melody gate");
		configOutput(CLOCK_OUTPUT, "Clock: a trigger on each step of the phrase (Core's clock)");
		configOutput(END_OUTPUT, "End of phrase: a trigger at each new pass");
		// (2026-12-10) Two triggers (a rising edge over 1 V), as the Push's buttons;
		// Device > + STYLE 2/2 AUTO, Trig: on the bar (BAR) or at once (NOW).
		configInput(GEN_INPUT, "GEN IN: a trigger = Shift + New, a new phrase in the style (on the bar, or Trig NOW)");
		configInput(MUTATE_INPUT, "MUTATE IN: a trigger = New, a MUTATE (Mut Kind, Mutate, Mode; on the bar, or Trig NOW)");
		// The assignable jacks (core/ModIn.hpp): the amounts, then the jacks.
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), "%", 0.f, 100.f);
			configInput(MOD_INPUT + i, string::f("MOD %d: adds to the setting chosen (right click on the jack), without moving its knob", i + 1));
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o,
			             string::f("CV OUT %d: the source chosen (right click on the jack): root, position in the phrase, bass, a setting...", o + 1));
		for (int i = 0; i < chant::kRackParams; i++)
			params[i].setValue(core_.p[i]);  // a new CHANT: its scenes empty, the settings by default (2026-10-27)
		core_.styleKept = true;  // (r2, J9) a new CHANT: + row 1 keeps the style chosen
		core_.mutRowAll = true;  // (ultime) a new CHANT: ALL on pad 1 of Shift + New's row 2 (a patch of before: last)
		core_.swingMax = true;  // (corr2 melodie, M14) a new CHANT: the late of a note = the larger of its own and Core's swing
		core_.densLive = true;  // (lot2012 chant, A) a new CHANT: Density heard at once on the phrase
		core_.handAnchor = true;  // (lot1512 liste) a new CHANT: New by hand = the anchor's variation (CANOPEE's rule)
		core_.genInstr = true;  // (lot2012 chant3) a new CHANT: GEN writes for the sax, the trumpet, the vibraphone (JAZZ, FUNK, LO-FI)
		chant::newAnswer(core_.p);  // (lot 0812B, C6) a new CHANT: ANSWER heard at once
		core_.seed = rack::random::u32() | 1u;  // (2026-12-10) a new machine: its own dice, not the same first GEN every time
	}

	// --- the core and the params ------------------------------------------------------
	// (lot2012 chant2) The Density knob of the panel as last synced: moved from
	// outside the core (the mouse) = touched, the live Density on (densTouch).
	// NAN: not known yet (a patch just loaded), nothing touched.
	float densSeen = NAN;
	void syncIn() {
		const float dv = params[chant::P_DENSITY].getValue();
		if (!core_.densLive && std::isfinite(densSeen) && dv != densSeen)
			core_.densTouch(chant::P_DENSITY);
		densSeen = dv;
		for (int i = 0; i < chant::kRackParams; i++)
			core_.p[i] = params[i].getValue();
		for (int i = 0; i < core::kModIns; i++)
			core_.mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
	}
	void syncOut() {
		for (int i = 0; i < chant::kRackParams; i++)
			if (params[i].getValue() != core_.p[i])
				params[i].setValue(core_.p[i]);
		densSeen = core_.p[chant::P_DENSITY];  // (lot2012 chant2)
		for (int i = 0; i < core::kModIns; i++)
			if (params[MODAMT_PARAM + i].getValue() != core_.mod.a.amount[i])
				params[MODAMT_PARAM + i].setValue(core_.mod.a.amount[i]);
	}
	chant::World world(int64_t tick) {
		chant::World w;
		w.key.scale = &scale();
		w.key.root = root();
		w.running = running();
		w.tick = tick;
		w.swing = swing();  // (2026-11-12) Core's swing
		// The harmony: a Push Chords, CANOPÉE's chords. A synth CHANT plays
		// publishes CHANT's own notes too: those are left out.
		core::HarmonyFrame f;
		int64_t who = -1;
		// (2026-11-12) FROM: FIRST = the lowest id (as before); the others the
		// publisher scanLinks() found (RACINE's rule, RackLinks.hpp).
		bool live;
		if (core_.harmFrom == chant::FROM_FIRST)
			live = core::HarmonyBus::get().read(frame_, f, &who);
		else {
			who = harmWho_.load(std::memory_order_relaxed);
			live = who >= 0 && core::HarmonyBus::get().readFrom(who, frame_, f);
		}
		bool driven = false;
		for (int s = 0; s < 2; s++)
			driven = driven || (side_[s].inst && side_[s].seen == who);
		for (const Side& sd : cast_)
			driven = driven || (sd.inst && sd.seen == who);
		w.harm = chant::Core::followed(live, f, driven, core_.ownMask());
		w.fixedBars = play_.fixedBars;
		w.takeFree = play_.takeFree;  // (lot 1212, longueurs)
		for (int s = 0; s < 2; s++) {
			const Side& sd = core_.cast.on ? cast_[s] : side_[s];  // (app) the first two of WHO PLAYS IT
			w.sideVoices[s] = sd.voices;
			w.sideName[s] = sd.name;
			w.sideState[s] = sd.state;
			w.sideRefused[s] = sd.refused;
			w.sideBass[s] = sd.bass;
			w.sideId[s] = sd.inst ? sd.seen : -1;
		}
		w.targetGone = core_.target >= 0 && !targetFound_.load(std::memory_order_relaxed);  // (2026-11-12) LINK
		// The synth the twin tabs show (core/Twin.hpp, 2026-11-03).
		w.twin = twinInst_ ? &twinCopy_ : nullptr;
		w.twinId = twinInst_ ? twinSeen_ : -1;
		w.twinSide = twinSide_;
		return w;
	}
	void showNews() {
		if (!core_.news)
			return;
		core_.news = false;
		flash("%s", core_.said);
	}

	// --- identity -------------------------------------------------------------------------
	const char* pushName() const override { return nameBuf_[nameFront_.load(std::memory_order_acquire)]; }
	const char* rackName() const override { return "CHANT"; }  // its place on the rack bus, whatever it plays
	const char* rackKind() const override { return "CHANT"; }  // (corrjeu) whatever it plays
	const char* buttonMapName() const override { return "CHANT"; }  // (lot 0812C, gestes, E1) twinned, its name changes
	PushColor pushColor() const override { return PushColor::Amber; }
	ButtonColor slotColor() const override { return ButtonColor::Yellow; }
	// (2026-11-04) Duplicate + Clip: the steps into another machine (instruments/ChantClip.hpp).
	bool stepsHas() const override { return true; }
	void stepsAbort() override { core_.recTaps.armed = 0; }
	core::StepTarget stepsTarget() const override { return chant::clipTarget(); }
	chant::Key clipKey() const {
		chant::Key k;
		k.scale = &scale();
		k.root = root();
		return k;
	}
#ifdef PUSHRACK_APP
	int appPlaying() const override { return core_.playStep; }
	bool appSeqOff() const override { return !core_.playOn && core_.sounds(); }  // (lot36)
	void appSeqOn() override { core_.choose(core_.cur, true, true); }
	appcore::NoteGrid appNotes() const override { return {60 + 12 * (core_.octave() + core_.octaveShift - 1), push::kPadRows, std::max(1, core_.playedi(chant::P_ROWS))}; }
#endif
	bool stepsCopy(core::StepClip& out, char* why, size_t whySize) override {
		(void) why;
		(void) whySize;
		return chant::clipCopy(core_, clipKey(), out);
	}
	bool stepsPaste(const core::StepClip& in, char* why, size_t whySize) override {
		(void) why;
		(void) whySize;
		syncIn();
		bool ok = chant::clipPaste(core_, clipKey(), in);
		syncOut();
		return ok;
	}
	// (souris) Copy, Paste, Double, Clear pattern (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN; }
	int patternCopied(bool) const override { return core::patternBoard<chant::Phrase>().steps(); }
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override {
		syncIn();
		const int did = chant::patternDo(core_, a, said, size);
		syncOut();
		return did;
	}

	// --- the grammar ----------------------------------------------------------------------
	bool playDirHas() const override { return true; }  // (reanalyse 4, manques) DIRECTION
	core::ChainLink* chainLinks(int& n) override {  // (reanalyse 4, manques) "?" chains
		n = static_cast<int>(sizeof(core_.sceneChain.link) / sizeof(core_.sceneChain.link[0]));
		return core_.sceneChain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(core_.sceneChain.link) / sizeof(core_.sceneChain.link[0]));
		return core::chainAnyDue(core_.sceneChain);
	}
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override { return t.ref >= 0 && t.ref < chant::kRackParams ? t.ref : -1; }
#endif
	int autoTarget(int encoder) const override {
		// MOD 2/3 CV IN: encoders 5-8 are the amounts, Rack params too.
		if (core_.devPage == chant::DP_CVIN && encoder >= core::kModIns && encoder < push::kEncoders)
			return MODAMT_PARAM + encoder - core::kModIns;
		return core_.autoTarget(encoder);
	}
	// (ultime) The lanes of the twin controls (chant::kAutoTwin + slot): read from
	// what the synth publishes, written as a turn of CHANT's (its TwinLink).
	float autoRead(int target) const override {
		if (target >= chant::kAutoTwin) {
			int sl = target - chant::kAutoTwin;
			return twinInst_ && sl < core::kTwinCells ? twinCopy_.cell[sl].norm : 0.f;
		}
		return Instrument::autoRead(target);
	}
	float* tempCell(int t) override { return t < chant::kRackParams ? &core_.p[t] : nullptr; }  // (corrjeu) TEMP
	void autoWrite(int target, float value) override {
		if (target >= chant::kAutoTwin) {
			core_.twinSend(target - chant::kAutoTwin, value);
			return;
		}
		Instrument::autoWrite(target, value);
	}
	/// The controls of the synth beside it are that machine's: TEMP them there (its patch would keep them bent).
	int tempTarget(int encoder) const override {
		const int t = pageTarget(encoder);
		return t >= chant::kAutoTwin ? -1 : t;
	}
	void tempWrite(int target, float value) override {  // (corrjeu) TEMP on Density: not a hand that leaves it live
		targetWrite(target, value);
		if (target == chant::P_DENSITY)
			densSeen = params[chant::P_DENSITY].getValue();
	}
	float autoDefault(int target) const override { return target >= chant::kAutoTwin ? -1.f : Instrument::autoDefault(target); }
	void autoName(int target, char* out, size_t size) const override {
		int sl = target - chant::kAutoTwin;
		if (target >= chant::kAutoTwin && sl < core::kTwinCells) {
			std::snprintf(out, size, "%s", twinInst_ && twinCopy_.cell[sl].name[0] ? twinCopy_.cell[sl].name : "TWIN");
			return;
		}
		Instrument::autoName(target, out, size);
	}
	// (corrmod) ANSWER's settings (no Rack params): the macros, the XL, the lanes.
	const core::ModTable* refTable() const override { return &chant::modTable(); }
	int refUnder(int encoder) const override {
		const int id = core_.settingTurned(encoder);
		return id >= chant::kRackParams && id < chant::kParams ? id : -1;
	}
	int modRefUnder(int encoder) const override {
		const int id = core_.settingTurned(encoder);
		return id < chant::kParams ? id : -1;
	}
	bool refGet(int ref, float& v) const override {
		if (ref < chant::kRackParams || ref >= chant::kParams)
			return false;
		v = core_.p[ref];
		return true;
	}
	void refSet(int ref, float v) override {
		if (ref >= chant::kRackParams && ref < chant::kParams)
			core_.p[ref] = math::clamp(v, chant::kSpec[ref].min, chant::kSpec[ref].max);
	}
	bool refDefault(int ref, float& v) const override {
		if (ref < 0 || ref >= chant::kParams)
			return false;
		v = chant::kSpec[ref].def;
		return true;
	}
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	bool fixedLengthOwn() const override { return true; }  // (lot 0812C, gestes) its takes read Fixed Length
	uint32_t undoStamp() const override { return core_.undoSerial(); }
	int latchState() const override { return core_.hold ? 1 : 0; }
	// The LIVE page (core/Live.hpp): the eight encoders of NOTE, for Push
	// Core's console and the panel.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &core_.liveSet; }  // page 2 of Core's deck (core/Live.hpp)
	core::ModIn* modGesture() override { return &core_.mod; }  // (2026-11-05) MOD by gesture
	void liveTurn(int slot, int delta, bool fine) override {
		syncIn();
		core_.liveEncoder(slot, delta, fine);
		syncOut();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return core_.liveColumn(slot, name, ns, value, vs);
	}
	void latchToggle() override { core_.toggleHold(); }
	void legend(core::Legend& l, bool shiftLayer) const override { core_.legend(l, shiftLayer); }

	// Device: the eight tabs of every machine (core/Tabs.hpp), drawn by CHANT.
	int ownDevicePages() const override { return 1 + chant::kDevPages; }
	// (2026-11-03) The tabs as they are now: with the synth's FILTRE, AMPLI, FX
	// when CHANT plays one (twinned), the page shown as a flat page of them.
	int ownDevicePageShown() const override { return core_.shownFlat(tabsShown_); }
	void ownDevicePage(int page) override {
		// (ultime v2_b) Add Effect on the synth's FX SEND/DUCK (twinned): the insert
		// of Core's channel the synth is heard on (Shift: INSERT 2), as on the
		// synth itself. Add Effect did nothing there before (that page shown).
		if (page == 0xFD && twinInst_ && chant::twinPage(core_.devPage)) {
			int t = chant::Core::twinTabOf(core_.devPage), s = chant::Core::twinSubOf(core_.devPage);
			if (t >= 0 && t < core::kTwinTabs && core::kTwinTab[t] == core::TAB_FX && s >= 0 && s < core::kTwinSubs &&
			    !std::strcmp(twinCopy_.page[t][s], core::kSendDuckPageName)) {  // (dekel vue) once SEND/DUCK
				twinInst_->askChannelInsert(shiftHeld() ? 1 : 0);
				flash("CORE INSERT%s: %s  Vol = back", shiftHeld() ? " 2" : "", twinInst_->pushName());
				return;
			}
		}
		syncIn();
		core_.w = world(core_.machineNow(currentTick()));
		int before = core_.devPage;
		core_.devicePage(page);
		twinJumpCheck(before);
		syncOut();
		showNews();
	}
	core::TabSet tabsShown_ = chant::kTabs;
	const core::TabSet* deviceTabs() const override { return &tabsShown_; }
	/// (dekel vue) The synth's REVERB/ECHO/DUCK shown (twinned): Device = CORE FX
	/// (core/SharedFxPage.hpp), as on the synth itself.
	int sendDuckPage() const override {
		if (!twinInst_)
			return 0;
		for (int t = 0; t < core::kTwinTabs; t++)
			if (core::kTwinTab[t] == core::TAB_FX)
				for (int s = 0; s < core::kTwinSubs && s < tabsShown_.pages[core::TAB_FX]; s++)
					if (!std::strcmp(twinCopy_.page[t][s], core::kSendDuckPageName))
						return tabsShown_.page(core::TAB_FX, s);
		return 0;
	}

	// Session: the eight scenes.
	int patternCount() const override { return chant::kSlots; }
	int currentPattern() const override { return core_.playing(); }
	int queuedPattern() const override { return core_.queued; }
	int64_t chainTicksLeft() const override { return core_.chainLeft(); }  // (corrjeu) LAST
	uint32_t usedPatterns() const override { return core_.usedMask(); }
	void selectPattern(int p) override {
		syncIn();
		core_.w = world(core_.machineNow(currentTick()));
		core_.choose(p, false, false);
		syncOut();
	}
	void launchPattern(int p) override {
		syncIn();
		core_.w = world(core_.machineNow(currentTick()));
		core_.launchOnBar(p, currentTick());  // on Core's bar, with its RATE (core/Rate.hpp)
		syncOut();
	}
	// RATE (core/Rate.hpp): Double held + scene button, or Device > MACHINE.
	int rateParam() const override { return chant::P_RATE; }
	int ratePlaying() const override { return core_.rate(); }
	bool patternStops() const override { return true; }
	void stopPattern() override { core_.stop(); }

	// Browse: the factory phrases (and the bank, User). A new CHANT starts with
	// its scenes empty (2026-10-27): the factory phrases are here only; a load
	// goes into the scene that plays, with its Undo.
	// (2026-11-05) A page a style (SONG, PSY LEAD, RIFF...), as RACINE's
	// patches: a place of the list is chant::factoryOfBrowse (gaps skipped).
	int browseCount() const override { return chant::browsePages() * chant::kBrowsePage; }
	int browseCurrent() const override { return chant::browseOfFactory(core_.loadedFactory); }
	const char* browseWhat() const override { return "PHRASE"; }
	// (ultime) "? DICE" on the last place of each style's page (free: no style
	// has eight phrases, nothing moves): a GEN in that style, a phrase never heard.
	static bool browseDice(int index) {
		return index >= 0 && index % chant::kBrowsePage == chant::kBrowsePage - 1 && chant::factoryOfBrowse(index) < 0;
	}
	bool browseGap(int index) const override { return chant::factoryOfBrowse(index) < 0 && !browseDice(index); }
	// (lot 0812C genre) The genres of a phrase (ChantGenres.hpp); GEN's style
	// (Style, a setting of the scene) follows a genre chosen.
	uint32_t browseGenres(int index) const override { return chant::phraseGenres(chant::factoryOfBrowse(index)); }
	int browseGenreOfGen() const override { return core::genreFirst(chant::styleGenres(core_.pi(chant::P_STYLE))); }
	void browseGenrePick(int g) override {
		syncIn();
		const int now = core_.pi(chant::P_STYLE);
		const int st = core::genreStyleForMaskNamed(g, chant::kStyles, now, [](int k) { return chant::styleGenres(k); }, [](int k) { return chant::style(k).name; });
		if (st >= 0 && st != now) {
			core_.p[chant::P_STYLE] = static_cast<float>(st);
			flash("GEN style: %s", chant::style(st).name);
		}
		syncOut();
	}
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const override {
		if (browseDice(index)) {
			std::snprintf(id, idSize, "?");
			if (nameSize)
				std::snprintf(name, nameSize, "? DICE");
			return;
		}
		int f = chant::factoryOfBrowse(index);
		std::snprintf(id, idSize, "%d", f + 1);
		if (nameSize)
			std::snprintf(name, nameSize, "%s", f >= 0 ? chant::kFactory[f].name : "");
	}
	void browsePageName(int page, char* out, size_t size) const override { std::snprintf(out, size, "%s", chant::style(page).name); }
	void browseLoad(int index) override {
		if (browseDice(index)) {
			syncIn();
			core_.w = world(core_.machineNow(currentTick()));
			core_.genStyle(index / chant::kBrowsePage);
			syncOut();
			showNews();
			return;
		}
		int f = chant::factoryOfBrowse(index);
		if (f < 0)
			return;
		syncIn();
		core_.w = world(core_.machineNow(currentTick()));
		core_.browseLoad(f);
		syncOut();
		showNews();
	}

	// The bank of its own (User, core/UserBank.hpp): the phrase that plays and
	// its settings, in <Rack user folder>/PushRack/user/Chant/.
	const char* userFolder() const override { return "Chant"; }
	void userCapture() override {
		syncIn();
		core_.userCapture();
	}
	json_t* userEncode() override {
		const chant::Core::UserPhrase& u = core_.userSnap;
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Chant"));
		json_object_set_new(rootJ, "version", json_integer(kVersion));
		std::string text;
		chant::phraseText(u.ph, text);
		json_object_set_new(rootJ, "phrase", json_string(text.c_str()));
		json_object_set_new(rootJ, "name", json_string(u.name[0] ? u.name : "USER"));
		std::string locks;
		for (int i = 0; i < u.ph.count; i++) {
			const chant::Locks& l = u.ph.n[i].locks;
			if (l.count() == 0)
				continue;
			locks += string::f("%d:", i);
			int ids[chant::Locks::kMax];
			for (int k = 0; k < chant::Locks::kMax; k++)
				ids[k] = l.id[k];
			core::writeLocks(locks, ids, l.value, chant::Locks::kMax, [](int id) { return chant::lockKey(id); });
			chant::writeLockConds(locks, l);  // (lot 1512, verrous)
			locks += ";";
		}
		json_object_set_new(rootJ, "locks", json_string(locks.c_str()));
		json_t* settings = json_object();
		for (int i = 0; i < chant::kParams; i++)
			json_object_set_new(settings, chant::kParamKeys[i], json_real(u.p[i]));
		json_object_set_new(rootJ, "settings", settings);
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* phrase = json_object_get(rootJ, "phrase");
		if (!machine || !json_string_value(machine) || std::string(json_string_value(machine)) != "Chant" || !json_string_value(phrase))
			return false;
		chant::Core::UserPhrase& u = core_.userIn;
		if (!chant::readPhrase(json_string_value(phrase), u.ph))
			return false;
		// (lot2012 chant2) a "dens" key (written 20/12) is ignored: the live Density's neutral is 50 %
		json_t* name = json_object_get(rootJ, "name");
		std::snprintf(u.name, sizeof(u.name), "%s", name && json_string_value(name) ? json_string_value(name) : "USER");
		if (json_t* l = json_object_get(rootJ, "locks")) {
			const char* p = json_string_value(l);
			while (p && *p) {
				int i = 0, used = 0;
				if (std::sscanf(p, "%d:%n", &i, &used) != 1 || used == 0)
					break;
				chant::Locks dummy;
				chant::Locks& locks = i >= 0 && i < u.ph.count ? u.ph.n[i].locks : dummy;
				p = chant::readNoteLocks(p + used, locks);  // (lot 1512, verrous) the conditions too
			}
		}
		for (int i = 0; i < chant::kParams; i++)
			u.p[i] = core_.p[i];
		if (json_t* s = json_object_get(rootJ, "settings"))
			for (int i = 0; i < chant::kParams; i++)
				if (json_t* v = json_object_get(s, chant::kParamKeys[i]))
					u.p[i] = math::clamp(static_cast<float>(json_number_value(v)), chant::kSpec[i].min, chant::kSpec[i].max);
		return true;
	}
	bool soundInitHas() const override { return true; }  // (corrmod, M18) INIT: Delete + Browse
#ifdef PUSHRACK_APP
	void appStartAgain() override {
		syncIn();
		core_.startAgain();
		syncOut();
		showNews();
	}
#endif
	void soundInit() override {
		syncIn();
		core_.soundInit();
		syncOut();
		showNews();
	}
	void userApply() override {
		syncIn();
		core_.userApply(core_.userIn.name[0] ? core_.userIn.name : "USER");  // the name the phrase was saved with
		syncOut();
		showNews();
	}

	/// The rack transitions and the rack energy (the charter): Push Core calls
	/// these once it has them.
	void transition(int kind, float progress) { core_.transition(kind, progress); }
	void rackEnergy(float offset) { core_.rackEnergy(offset); }
	// Rack transitions and rack ENERGY of the Session page (core/Transition.hpp).
	void onTransition(int kind, float progress) override { transition(kind, progress); }
	void onRackEnergy(float offset) override { rackEnergy(offset); }
	// (2026-11-05) wave 4: the rack crossfader (core/RackXfade.hpp): CHANT's
	// settings slide to those of its scene in rack scene B.
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override {
		syncIn();
		core_.rackXfade(pattern, x);
		syncOut();
	}
	void onRackXfadeEnd(int how) override {
		syncIn();
		core_.rackXfadeEnd(how);
		syncOut();
	}
	/// (2026-11-05, the live batch) The rack FILL of Session (Accent held): the
	/// phrase heard with its FILL while it is held, as Shift + Accent.
	void onRackFill(bool on) override {
		if (on == core_.rackFill)
			return;
		syncIn();
		core_.rackFill = on;
		core_.fillUpdate();
		syncOut();
	}
	/// Select + scene from Push Core: scene n as it was stored by hand.
	bool reloadStoredScene(int scene) override {
		syncIn();
		core_.w = world(core_.machineNow(currentTick()));
		bool ok = core_.reloadScene(scene);
		syncOut();
		showNews();
		return ok;
	}
	// (lot 0812) Duplicate + a rack scene on the Session page: a real copy.
	bool rackCopyHas() const override { return true; }
	bool rackCopyFromHas() const override { return true; }
	void rackCopySceneFrom(int from, int to) override {
		syncIn();
		core_.copySceneFrom(from, to);
		showNews();
	}
	void rackClearScene(int scene) override {
		syncIn();
		core_.clearScene(scene);
		showNews();
	}
	void rackCopyScene(int scene) override {
		if (scene < 0 || scene >= chant::kSlots)
			return;
		syncIn();
		core_.copyScene(scene);
		syncOut();
		showNews();
	}
	/// (2026-11-03) GEN and MUTATE for the rack (the second wave: the Session
	/// page GENs / MUTATEs the whole rack). Audio thread, nothing allocated; on
	/// CHANT's next bar (at once when stopped), one Undo entry named `label`.
	/// seed 0 = CHANT's own; style / kind -1 = CHANT's own; amount < 0 = Variation.
	core::SeedSeen rackSeen_;  // (lot 25) a seed of before given back: the phrase it gave then
	bool genInProgress() const override { return core_.gw.on || (core_.pending.on && !core_.pending.autoRun); }
	void rackGen(uint32_t seed, int style, float amount, const char* label) override {  // (2026-11-13) the override of Instrument::rackGen
		syncIn();
		const RackWas was = rackWas();  // (lot2012 retourD) after the knobs read
		core_.w = world(core_.machineNow(currentTick()));
		core_.genSeedBack = rackSeen_.back(seed, id);  // (lot 25)
		core_.rackGen(seed, style, amount, label);
		core_.genSeedBack = false;
		syncOut();
		showNews();
		rackIdleUnless(was);
	}
	/// (lot2012 retourD) What a rack gesture leaves to CHANT's Undo: an entry kept, or a
	/// change asked for the bar (Undo cancels it). Neither (nothing to write, no anchor,
	/// at the anchor, only a wait cancelled): idle, the rack's Undo leaves CHANT's own.
	struct RackWas {
		uint32_t serial, pend;
	};
	RackWas rackWas() const { return {core_.undo.serial, core_.pendSerial}; }
	void rackIdleUnless(const RackWas& w) {
		if (core_.undo.serial == w.serial && !core_.gw.on && !(core_.pending.on && core_.pendSerial != w.pend))
			rackIdle();
	}
	bool libertyFree() const override { return core_.genStyleNow() == chant::kStyleFree; }  // (lot2012 retourD)
	// (lot 0812C, genrack) The style of the rack by CHANT's names (for that GEN,
	// as + STYLE); it reads the chords: asked once CANOPEE has drawn its own;
	// the scene held that does not play: its phrase written, not launched.
	int rackStyleCount() const override { return chant::kStyles; }
	const char* rackStyleName(int i) const override { return chant::style(i).name; }
	int rackGenPhase() const override { return 1; }
	// (lot 1212 styles) LIBERTE: Shift + New held + encoder 8 (Instrument), used by each GEN.
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { core_.genLiberty = amount; }
	void newSpent() override { core_.genArmed = false; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	bool genPageShown() const override { return core_.shownFlat(tabsShown_) == tabsShown_.page(core::TAB_PLUS, 0); }  // (lot1512 surface) +STYLE 1/2, CHANT's GEN page
	// (lot 0812F, scenes) CHANT's GEN writes the phrase only: the target NOTES (or ALL).
	bool rackTargetCan(int t, bool) const override { return t != core::rackgen::T_SOUND; }
	bool rackIntoHas() const override { return true; }
#ifdef PUSHRACK_APP
	ExampleHow exampleHow() const override { return EX_ASK; }  // (souris) its GEN is written over several blocks
#endif
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		syncIn();
		const RackWas was = rackWas();  // (lot2012 retourD) after the knobs read
		core_.w = world(core_.machineNow(currentTick()));
		core_.genSeedBack = rackSeen_.back(seed, id);  // (lot 25)
		core_.rackGenInto(pattern, seed, style, -1.f);
		core_.genSeedBack = false;
		syncOut();
		showNews();
		rackIdleUnless(was);
	}
	void rackMutate(uint32_t seed, int kind, float amount, const char* label) override {  // (2026-11-13)
		syncIn();
		const RackWas was = rackWas();  // (lot2012 retourD) after the knobs read
		core_.w = world(core_.machineNow(currentTick()));
		core_.rackMutate(seed, kind, amount, label);
		syncOut();
		showNews();
		rackIdleUnless(was);
	}

	// --- events and clock -----------------------------------------------------------------
	/// (dekel melodie, 2026-11-17) One page a setting: FILTRE, AMPLI, FX of a
	/// synth that has the eight tabs (CANOPEE, RACINE) are its own pages, so a
	/// tab of them here (a tab button, Device, a tab held + scene) goes there
	/// (Push Core: twinJumps; In / Out or Note = back), CHANT's page left as it
	/// was. A step held (Clip) stays here: the twin page is where a step locks
	/// the synth's controls. A replica (no tabs) keeps its page here.
	void twinJumpCheck(int before) {
		if (!twinInst_ || core_.devPage == before || !chant::twinPage(core_.devPage) || (core_.stepView() && core_.heldStep >= 0))
			return;
		int t = chant::Core::twinTabOf(core_.devPage), s = chant::Core::twinSubOf(core_.devPage);
		const core::TabSet* ts = twinInst_->deviceTabs();
		int tab = t >= 0 && t < core::kTwinTabs ? static_cast<int>(core::kTwinTab[t]) : -1;
		if (tab < 0 || !ts || !ts->active(tab))
			return;
		bool sendDuck = s >= 0 && s < core::kTwinSubs && !std::strcmp(twinCopy_.page[t][s], core::kSendDuckPageName);
		core_.devPage = before;
		twinJumpTo.store(twinInst_->id, std::memory_order_relaxed);
		twinJumpAsk.store(0x10000u | static_cast<uint32_t>(tab) | (sendDuck ? 0x100u : 0u), std::memory_order_release);
	}
	void onPushEvent(const PushEvent& e) override {
		syncIn();
		int before = core_.devPage;
		const unsigned undoWas = core_.undo.serial;
		core_.onEvent(e, world(core_.machineNow(currentTick())));
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			core_.undo.dropIdle(undoWas, [this](auto& s) { core_.capture(s), s.twin.on = false; });
		twinJumpCheck(before);
		syncOut();
		showNews();
	}
	void onFocusChanged(bool focused) override {
		if (!focused)
			core_.onFocusLost();
	}
	void onTransportReset() override { core_.onTransportReset(); }
	void onHush() override { core_.hush(); }  // (lot36)
	void onTick(int64_t tick) override {
		syncIn();
		core_.onTick(tick, world(tick));
		syncOut();
		showNews();
	}

	// --- the synths next door -------------------------------------------------------------
	// (2026-11-03) Twinned (core/Twin.hpp): the synth that gets the melody shows
	// its FILTRE, AMPLI and FX on CHANT's tabs. What it publishes is copied here
	// (World::twin); what CHANT asks goes into its TwinLink, taken on its thread.
	Instrument* twinInst_ = nullptr;
	core::Registry::Ref twinRef_ = 0;
	int64_t twinSeen_ = -1;
	int twinSide_ = -1;
	core::TwinMap twinCopy_;
	/// The synth the twin tabs show changes: the locks it plays are given back,
	/// what waits is sent, then it is let go.
	void twinTo(Instrument* inst, int side) {
		if (inst == twinInst_)
			return;
		if (twinInst_) {
			core_.twinRelease();
			twinDrain();
			twinInst_->twin.release(id);
		}
		core_.twinOutN = 0;
		twinInst_ = inst && inst->twin.claim(id) ? inst : nullptr;
		twinRef_ = core::Registry::get().refOf(twinInst_);
		twinSeen_ = twinInst_ ? twinInst_->id : -1;
		twinSide_ = twinInst_ ? side : -1;
		twinCopy_ = core::TwinMap();
	}
	void twinDrain() {
		if (twinInst_)
			for (int i = 0; i < core_.twinOutN; i++)
				twinInst_->twin.ask(id, core_.twinOut[i].slot, core_.twinOut[i].norm);
		core_.twinOutN = 0;
	}
	void twinRefresh() {
		if (!twinInst_)
			return;
		const core::TwinMap& m = twinInst_->twin.read();
		if (m.serial != twinCopy_.serial)
			twinCopy_ = m;
	}

	/// (2026-11-04) A synth next door that left the rack (deleted, or Rack
	/// clearing the patch in any order) is forgotten without being touched: its
	/// links went with it. Before, its freed memory was written to (the crash
	/// of CHANT's onRemove when a CANOPEE on its right was destroyed first).
	void forgetGone() {
		const core::Registry& reg = core::Registry::get();
		for (Side& sd : side_)
			if (sd.inst && reg.resolve(sd.ref) != sd.inst)
				sd.inst = nullptr;
		for (Side& sd : cast_)
			if (sd.inst && reg.resolve(sd.ref) != sd.inst)
				sd.inst = nullptr;
		if (targetInst_ && reg.resolve(targetRef_) != targetInst_)
			targetInst_ = nullptr;  // (2026-11-12) the TARGET left the rack
		if (twinInst_ && reg.resolve(twinRef_) != twinInst_) {
			twinInst_ = nullptr;
			twinSeen_ = -1;
			twinSide_ = -1;
			core_.twinHeldN = 0;  // the locks it played went with it
			core_.twinOutN = 0;
			twinCopy_ = core::TwinMap();
		}
	}

	// --- (2026-11-12) LINK: TARGET and FROM --------------------------------------------------
	// Four times a second (and at once when TARGET or FROM changes), on the
	// audio thread: the instruments TARGET can choose (core_.targets), the one
	// chosen (it then plays as the synth on the left: the right is left alone),
	// and the publisher FROM follows (World::harm, harmWho_).
	int linkScan_ = 0;
	int64_t targetSeen_ = -2;
	int harmFromSeen_ = -1;
	Instrument* targetInst_ = nullptr;
	core::Registry::Ref targetRef_ = 0;
	std::atomic<int64_t> harmWho_{-1};
	std::atomic<bool> targetFound_{false};
	Instrument* castInst_[chant::Cast::kMax] = {};  // (app) the machines of core_.cast, as the last scan found them
	core::Registry::Ref castRef_[chant::Cast::kMax] = {};
	chant::Cast castScan_;
	bool castMoved() const {
		const chant::Cast& c = core_.cast;
		if (c.on != castScan_.on || c.n != castScan_.n)
			return true;
		for (int i = 0; i < c.n; i++)
			if (c.id[i] != castScan_.id[i])
				return true;
		return false;
	}
	void scanLinks(const ProcessArgs& args) {
		if (--linkScan_ > 0 && core_.target == targetSeen_ && core_.harmFrom == harmFromSeen_ && !castMoved())
			return;
		castScan_ = core_.cast;
		std::fill(std::begin(castInst_), std::end(castInst_), nullptr);
		linkScan_ = static_cast<int>(args.sampleRate / 4.f);
		targetSeen_ = core_.target;
		harmFromSeen_ = core_.harmFrom;
		harmWho_.store(core_.harmFrom == chant::FROM_FIRST ? -1 : links::harmonyPublisher(args.frame, core_.harmFrom - 1),
		               std::memory_order_relaxed);
		chant::Targets& t = core_.targets;
		t.count = 0;
		targetInst_ = nullptr;
		core::Registry::get().forEach([&](Instrument* inst) {
			if (inst->model == model || inst->namedVoices() <= 0)  // (29/12) ROSEE, GRAINE too; not CHANT, nor another one
				return;
			if (core_.target >= 0 && inst->id == core_.target)
				targetInst_ = inst;
			// (29/12) CHANT follows that one (MOD:FOLLOW), which would play CHANT's notes: round and round, none written.
			const bool round = inst->linkVoices() <= 0 && core_.mod.followFrom >= 0 && core_.mod.followFrom == core::rackMachineSlot(inst->rackName());
			if (const int c = castScan_.on && !round ? castScan_.find(inst->id) : -1; c >= 0)
				castInst_[c] = inst;
			if (t.count >= chant::kTargetsMax)
				return;
			t.bass[t.count] = links::isBassMachine(inst);
			t.mono[t.count] = inst->namedVoices() < 2;
			t.id[t.count] = inst->id;
			std::snprintf(t.name[t.count], sizeof(t.name[t.count]), "%s", inst->pushName());
			t.count++;
		});
		targetRef_ = core::Registry::get().refOf(targetInst_);
		for (int i = 0; i < chant::Cast::kMax; i++)
			castRef_[i] = core::Registry::get().refOf(castInst_[i]);
		targetFound_.store(targetInst_ != nullptr, std::memory_order_relaxed);
		if (targetInst_)
			std::snprintf(core_.targetName, sizeof(core_.targetName), "%s", targetInst_->pushName());
	}

	// (souris) Who it writes its notes to now, for the panel and LINKS (the UI thread): the
	// machine on each side (or the one chosen, on the left), what it gets; Plays (-1 = beside).
	enum PlaysWhat { PLAYS_MELODY, PLAYS_COUNTER, PLAYS_BASS, PLAYS_TAKEN };
	std::atomic<int64_t> playsTo_[2] = {{-1}, {-1}};
	std::atomic<int> playsWhat_[2] = {{PLAYS_MELODY}, {PLAYS_MELODY}};
	std::atomic<int64_t> playsTarget_{-1};
	// (app) The same for each machine it writes to, with its parts (chant::Cast: 1, 2, 4; + 8 refused): the matrix of the page.
	std::atomic<bool> castOn_{false};
	std::atomic<int64_t> castTo_[chant::Cast::kMax] = {{-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}};
	static_assert(chant::Cast::kMax == 12, "castTo_: -1 for each");
	std::atomic<int> castWhat_[chant::Cast::kMax] = {};
	int notesParts(int64_t to) const override {
		for (int i = 0; i < chant::Cast::kMax && to >= 0; i++)
			if (castTo_[i].load(std::memory_order_relaxed) == to)
				return castWhat_[i].load(std::memory_order_relaxed) & 7;
		return 0;
	}
	void askNotesPart(int64_t to, int part, bool on) override {
		if (to >= 0 && part >= 0 && part < 3)
			core_.editor.act((on ? chant::PA_PART_ON : chant::PA_PART_OFF) + part, chant::playsKey(to));
	}
	/// What it plays now, told: `n` machines, their ids and their parts.
	void castTell(const chant::Cast& c, bool on) {
		for (int i = 0; i < chant::Cast::kMax; i++) {
			castWhat_[i].store(i < c.n ? c.what[i] : 0, std::memory_order_relaxed);
			castTo_[i].store(i < c.n ? c.id[i] : -1, std::memory_order_relaxed);
		}
		castOn_.store(on, std::memory_order_relaxed);
	}
	/// (app) WHO PLAYS IT: each machine chosen gets its parts, wherever it is in the session. Its links are let go when it leaves.
	bool driveCast(const ProcessArgs& args) {
		const bool on = core_.cast.on;
		bool changed = false;
		for (int i = 0; i < chant::Cast::kMax; i++) {
			Side& sd = cast_[i];
			Instrument* inst = on && i < core_.cast.n ? castInst_[i] : nullptr;
			const int64_t there = on && i < core_.cast.n ? core_.cast.id[i] : -1;
			if (inst == sd.inst && there == sd.seen)
				continue;
			// (still written to from its new place, or from the side it is on: its notes go on)
			if (sd.inst && sd.inst != inst && !(on ? core_.cast.find(sd.seen) >= 0 : side_[0].inst == sd.inst || side_[1].inst == sd.inst)) {
				sd.inst->noteLink.drop(id);
				sd.inst->melodyLink.drop(id);
			}
			sd = Side();
			sd.seen = there;
			sd.inst = inst;
			sd.voices = inst ? inst->namedVoices() : 0;
			sd.still = inst && inst->linkVoices() <= 0;
			sd.ref = core::Registry::get().refOf(inst);
			sd.name = inst ? inst->pushName() : nullptr;
			sd.tag = inst ? inst->linkTag() : nullptr;
			changed = true;
		}
		if (!on)
			return changed;
		chant::Cast told = core_.cast;
		Instrument* lead = nullptr;
		for (int i = 0; i < core_.cast.n; i++) {
			Side& sd = cast_[i];
			if (!sd.inst)
				continue;
			const int what = core_.cast.what[i];
			sd.bass = what == 4;
			core::NoteLink& link = sd.voices > 1 ? sd.inst->melodyLink : sd.inst->noteLink;
			core::NoteFrame f;
			core_.castFrame(sd.voices, what, f, sd.still);
			sd.mute.filter(f, notesOff.load(std::memory_order_relaxed));
			if (what & 1) {
				f.instr = static_cast<uint8_t>(core_.lastInstr > 0 ? core_.lastInstr : 0);
				f.instrGen = core_.instrGen;
				lead = lead ? lead : sd.inst;
			}
			sd.refused = !link.write(args.frame, id, f, sd.bass ? core::NoteLink::Bass : core::NoteLink::Lead, "CHANT");
			sd.state = sd.refused ? static_cast<int>(core::NoteLink::Off) : static_cast<int>(link.state());
			if (sd.refused)
				told.what[i] |= 8;
		}
		twinTo(lead, lead ? 0 : -1);
		if ((args.frame & 63) == 0)
			castTell(told, true);
		return changed;
	}
	bool notesTo(int64_t to, const char** what = nullptr) const override {
		if (castOn_.load(std::memory_order_relaxed)) {
			for (int i = 0; i < chant::Cast::kMax && to >= 0; i++)
				if (castTo_[i].load(std::memory_order_relaxed) == to) {
					const int w = castWhat_[i].load(std::memory_order_relaxed);
					if (what)
						*what = w & 8 ? "refused: another machine already plays it" : chant::Cast::words(w);
					return true;
				}
			return false;
		}
		static const char* const kWhat[] = {"the melody", "the counter-melody", "the bass line", "refused: another machine already plays it"};
		for (int s = 0; s < 2; s++)
			if (to >= 0 && playsTo_[s].load(std::memory_order_relaxed) == to) {
				if (what)
					*what = kWhat[playsWhat_[s].load(std::memory_order_relaxed) & 3];
				return true;
			}
		return false;
	}
	bool notesRoom(int64_t to) const override {
		if (castOn_.load(std::memory_order_relaxed))
			return castTo_[chant::Cast::kMax - 1].load(std::memory_order_relaxed) < 0;
		const int64_t t = playsTarget_.load(std::memory_order_relaxed);
		if (t < 0 && ((leftExpander.module && leftExpander.module->id == to) || (rightExpander.module && rightExpander.module->id == to)))
			return true;  // its side
		return playsTo_[0].load(std::memory_order_relaxed) < 0 && playsTo_[1].load(std::memory_order_relaxed) < 0;
	}
	void askNotesTo(int64_t to, bool on) override {
		if (to < 0)
			core_.editor.act(chant::PA_PLAYS, chant::PLAYS_NOBODY);
		else
			core_.editor.act(on ? chant::PA_PLAYS_ON : chant::PA_PLAYS_OFF, chant::playsKey(to));
	}

	void driveNeighbours(const ProcessArgs& args) {
		forgetGone();
		if (core_.cast.on) {  // (app) WHO PLAYS IT, until the two beside it or one alone are chosen again
			const uint8_t sides = core_.sidesOn();
			if (core_.cast.sides == chant::Cast::kFresh) {
				core_.cast.sides = sides;
				core_.cast.target = core_.target;
			}
			core_.cast.on = core_.cast.sides == sides && core_.cast.target == core_.target;
		}
		scanLinks(args);
		for (int i = 0; i < chant::Cast::kMax; i++)
			if (castInst_[i] && core::Registry::get().resolve(castRef_[i]) != castInst_[i])
				castInst_[i] = nullptr;  // gone between two scans
		if (targetInst_ && core::Registry::get().resolve(targetRef_) != targetInst_) {
			targetInst_ = nullptr;  // gone between two scans
			targetFound_.store(false, std::memory_order_relaxed);
		}
		// What each side plays: the modules beside CHANT, or the TARGET alone (on the left).
		Module* want[2] = {leftExpander.module, rightExpander.module};
		if (core_.target >= 0) {
			want[0] = targetInst_;
			want[1] = nullptr;
		}
		if (core_.cast.on)
			want[0] = want[1] = nullptr;
		bool changed = false;
		for (int s = 0; s < 2; s++) {
			Side& sd = side_[s];
			Module* m = want[s];
			int64_t there = m ? m->id : -1;
			const bool named = core_.target >= 0;
			if (there != sd.seen || named != sd.named) {
				if (sd.inst) {
					sd.inst->noteLink.drop(id);
					sd.inst->melodyLink.drop(id);
					if (sd.inst == twinInst_)
						twinTo(nullptr, -1);
				}
				sd.seen = there;
				sd.inst = dynamic_cast<Instrument*>(m);
				sd.named = named;  // (29/12) ROSEE, GRAINE: chosen by their name only, not because they are beside it
				sd.voices = !sd.inst || sd.inst->model == model ? 0 : named ? sd.inst->namedVoices() : sd.inst->linkVoices();
				sd.still = sd.inst && sd.inst->linkVoices() <= 0;
				if (sd.voices <= 0)
					sd.inst = nullptr;
				sd.ref = core::Registry::get().refOf(sd.inst);
				// A bass machine (RACINE) gets the derived bass rather than the melody.
				// (2026-11-12) Recognised by its type (the model's slug), no longer by
				// the name it shows (a name that changed broke it).
				sd.bass = links::isBassMachine(sd.inst);
				// (lot 0812D repliques) and a mono replica (Taurus, Minimoog, SH-101...)
				// takes it too, unless the other side has a better bass machine.
				sd.bassRank = sd.inst && sd.inst->model ? chant::bassRankOfSlug(sd.inst->model->slug) : 0;
				sd.name = sd.inst ? sd.inst->pushName() : nullptr;
				sd.tag = sd.inst ? sd.inst->linkTag() : nullptr;
				sd.refused = false;
				sd.state = core::NoteLink::Off;
				changed = true;
			}
		}
		// Where the parts go (2026-11-03): COUNTER > OTHER sends the counter-melody
		// to the synth on the other side; the twin tabs show the melody's synth.
		bool has[2] = {side_[0].inst != nullptr, side_[1].inst != nullptr};
		{
			int rank[2] = {side_[0].inst ? side_[0].bassRank : 0, side_[1].inst ? side_[1].bassRank : 0};
			bool b[2];
			chant::bassSides(rank, b);
			side_[0].bass = b[0];
			side_[1].bass = b[1];
		}
		bool bass[2] = {side_[0].bass, side_[1].bass};
		int melSide = -1, ctrSide = -1;
		core_.routes(has, bass, melSide, ctrSide);
		if (!core_.cast.on)
			twinTo(melSide >= 0 ? side_[melSide].inst : nullptr, melSide);
		int64_t to[2] = {-1, -1};  // (souris) said to the panel and to LINKS
		int kind[2] = {PLAYS_MELODY, PLAYS_MELODY};
		for (int s = 0; s < 2; s++) {
			Side& sd = side_[s];
			Module* m = want[s];
			if (!m || !sd.inst)
				continue;
			// A poly synth: the melody lane (a Push Chords may play its chords on
			// the other one at the same time). A mono one: its one link.
			core::NoteLink& link = sd.voices > 1 ? sd.inst->melodyLink : sd.inst->noteLink;
			// (2026-11-12) The TARGET chosen plays whatever Clip < says.
			if ((core_.target >= 0 && s == 0) || core_.playedi(s == 0 ? chant::P_CLIP_LEFT : chant::P_CLIP_RIGHT)) {
				core::NoteFrame f;
				bool bassSide = sd.bass && core_.playedi(chant::P_BASS_MODE) != 0;
				if (sd.still)
					core_.castFrame(sd.voices, bassSide ? 4 : core_.playedi(chant::P_COUNTER_TO_SYNTH) == 1 ? 3 : 1, f, true);
				else if (ctrSide == s && !bassSide)
					core_.counterFrame(sd.voices, f);
				else
					core_.frame(sd.voices, f, bassSide, ctrSide >= 0);
				sd.mute.filter(f, notesOff.load(std::memory_order_relaxed));  // (corr2 melodie, M1)
				int role = bassSide ? core::NoteLink::Bass : core::NoteLink::Lead;
				if (role == core::NoteLink::Lead && ctrSide != s) {  // (lot2012 canopee2) the melody's guest: the instrument GEN drew
					f.instr = static_cast<uint8_t>(core_.lastInstr > 0 ? core_.lastInstr : 0);
					f.instrGen = core_.instrGen;
				}
				sd.refused = !link.write(args.frame, id, f, role, "CHANT");
				sd.state = sd.refused ? static_cast<int>(core::NoteLink::Off) : static_cast<int>(link.state());
				to[s] = sd.seen;
				kind[s] = sd.refused ? PLAYS_TAKEN : bassSide ? PLAYS_BASS : ctrSide == s ? PLAYS_COUNTER : PLAYS_MELODY;
			}
			else {
				link.drop(id);
				sd.state = core::NoteLink::Off;
			}
		}
		for (int s = 0; s < 2; s++) {
			if (playsTo_[s].load(std::memory_order_relaxed) != to[s])
				playsTo_[s].store(to[s], std::memory_order_relaxed);
			if (playsWhat_[s].load(std::memory_order_relaxed) != kind[s])
				playsWhat_[s].store(kind[s], std::memory_order_relaxed);
		}
		if (playsTarget_.load(std::memory_order_relaxed) != core_.target)
			playsTarget_.store(core_.target, std::memory_order_relaxed);
		// (app) The same in parts, for the page and for a first choice of it.
		if (!core_.cast.on && (args.frame & 63) == 0) {
			chant::Cast& c = core_.castSeen;
			c = chant::Cast();
			for (int s = 0; s < 2; s++)
				if (to[s] >= 0 && kind[s] != PLAYS_TAKEN && c.find(to[s]) < 0)
					c.add(to[s], kind[s] == PLAYS_BASS ? 4 : kind[s] == PLAYS_COUNTER ? 2 : ctrSide < 0 && side_[s].voices > 1 && core_.playedi(chant::P_COUNTER_TO_SYNTH) == 1 ? 3 : 1);
			castTell(c, false);
		}
		changed = driveCast(args) || changed;
		if (changed) {
			int back = 1 - nameFront_.load(std::memory_order_relaxed);
			const char* l = core_.cast.on ? cast_[0].tag : side_[0].tag;
			const char* r = core_.cast.on ? cast_[1].tag : side_[1].tag;
			if (l && r)
				std::snprintf(nameBuf_[back], 9, "%.3s+%.4s", l, r);
			else if (l || r)
				std::snprintf(nameBuf_[back], 9, "CT>%.5s", l ? l : r);
			else
				std::snprintf(nameBuf_[back], 9, "CHANT");
			nameFront_.store(back, std::memory_order_release);
		}
	}

	// --- audio rate ---------------------------------------------------------------------------
	void processAudio(const ProcessArgs& args) override {
		frame_ = args.frame;
		bool run = running();
		if (wasRunning_ && !run)
			core_.onStop();
		wasRunning_ = run;
		syncIn();
		core_.playDir = playDir();  // (reanalyse 4, manques) DIRECTION
		// What the panel asked for (the UI thread).
		int sc = askScene.exchange(-1, std::memory_order_acq_rel);
		if (sc >= 0) {
			core_.w = world(core_.machineNow(currentTick()));
			core_.choose(sc, false, true);
		}
		int fa = askFactory.exchange(-1, std::memory_order_acq_rel);
		if (fa >= 0) {
			core_.w = world(core_.machineNow(currentTick()));
			core_.browseLoad(fa);
		}
		if (askPaste.load(std::memory_order_acquire)) {
			core_.keep("phrase pasted");
			const int offWas = core_.now().offset, loopWas = core_.now().loopTicks();
			core_.now() = pasteIn;
			core_.offsetFrom(offWas, loopWas);
			core_.slotName[core_.cur][0] = 0;
			askPaste.store(false, std::memory_order_release);
			core_.sayf("PHRASE %s: pasted", session::sceneTag(core_.cur));
		}
		// The sequencer of the panel (the mouse): each edit is the Push's
		// gesture, with its entry of the Undo (ChantCore.hpp, PanelEdit).
		chant::PanelEdit pe;
		if (core_.panelEdits.pop(pe)) {
			core_.w = world(core_.machineNow(currentTick()));
			do
				core_.panelEdit(pe);
			while (core_.panelEdits.pop(pe));
		}
		// The editor of the panel (core/Editor.hpp): values, locks, amounts,
		// buttons, scenes, each with its Undo; SAVE = User.
		core::EditAsk ea;
		if (core_.editor.take(ea)) {
			core_.w = world(core_.machineNow(currentTick()));
			do
				core_.editorAsk(ea);
			while (core_.editor.take(ea));
		}
		if (core_.userSaveAsked) {
			core_.userSaveAsked = false;
			if (userBank_.saving())
				flash("USER: still writing the last one");
			else {
				userCapture();
				userBank_.askSave();
				flash("USER: saving...");
			}
		}
		// A target / source chosen by right click (the UI thread), with its Undo.
		core_.takeModAsk();
		// The MOD jacks onto the settings as CHANT plays them (the knobs do not move).
		{
			float v[core::kModIns];
			bool wired[core::kModIns], outWired[core::kCvOuts];
			for (int i = 0; i < core::kModIns; i++) {
				wired[i] = inputs[MOD_INPUT + i].isConnected();
				v[i] = inputs[MOD_INPUT + i].getVoltage();
			}
			for (int o = 0; o < core::kCvOuts; o++)
				outWired[o] = outputs[CVOUT_OUTPUT + o].isConnected();
			core_.modulate(v, wired, outWired);
		}
		// (2026-12-10) GEN IN, MUTATE IN: a rising edge, as Shift + New / New.
		{
			const bool gen = genIn_.process(inputs[GEN_INPUT].getVoltage(), 0.1f, 1.f);
			const bool mut = mutateIn_.process(inputs[MUTATE_INPUT].getVoltage(), 0.1f, 1.f);
			if (gen || mut) {
				core_.w = world(core_.machineNow(currentTick()));
				if (gen)
					core_.trigIn(true);
				if (mut && !gen)
					core_.trigIn(false);  // both at once: the GEN
			}
		}
		core_.bpm = transport().bpm.load(std::memory_order_relaxed);
		core_.sampleClock(run, args.sampleRate);
		if (core_.gw.on && (++genTick_ & 31) == 0)  // (chant2) GEN, a draft every 32 samples
			core_.genStep();
		// The inputs: a keyboard or a sequencer plays CHANT as keys.
		if (inputs[GATE_INPUT].isConnected()) {
			bool g = gateIn_.process(inputs[GATE_INPUT].getVoltage(), 0.1f, 1.f);
			(void) g;
			core_.cvIn(gateIn_.isHigh(), inputs[VOCT_INPUT].getVoltage());
		}
		else if (core_.cvGate)
			core_.cvIn(false, 0.f);
		core_.advance(args.sampleTime);
		driveNeighbours(args);
		twinRefresh();
		core_.w.twin = twinInst_ ? &twinCopy_ : nullptr;
		core_.w.twinId = twinInst_ ? twinSeen_ : -1;
		twinDrain();  // what CHANT asked of the synth it shows, to its own thread
		if (twinInst_)
			twinInst_->twin.setLayer(id, core_.twinLayer - 1);  // (ultime) LINK > Twin: FOCUS (-1), S1, S2
		outputs[VOCT_OUTPUT].setChannels(2);
		outputs[GATE_OUTPUT].setChannels(2);
		outputs[VEL_OUTPUT].setChannels(2);
		const float melV = core_.melVolts(), ctrV = core_.ctrVolts();  // (corr3) once a sample
		outputs[VOCT_OUTPUT].setVoltage(melV, 0);
		outputs[VOCT_OUTPUT].setVoltage(ctrV, 1);
		// (corr2 melodie, M1) Core's musical mute: no new note on the jacks either.
		const bool off = notesOff.load(std::memory_order_relaxed);
		const bool melG = muteMel_.pass(core_.melGate(), core_.mel.serial, melV, off);
		const bool ctrG = muteCtr_.pass(core_.ctrGate(), core_.ctr.serial, ctrV, off);
		outputs[GATE_OUTPUT].setVoltage(melG ? 10.f : 0.f, 0);
		outputs[GATE_OUTPUT].setVoltage(ctrG ? 10.f : 0.f, 1);
		// (2026-11-17, SONS2 voix) The vowel the melody sings, for the CHOIR of CANOPEE.
		core::VoiceBus::get().sing(id, args.frame, core_.sungVowel(), melG);
		outputs[VEL_OUTPUT].setVoltage(core_.melVel() * 10.f, 0);
		outputs[VEL_OUTPUT].setVoltage(core_.ctrVel() * 10.f, 1);
		outputs[PRESS_OUTPUT].setVoltage(core_.pressOut() * 10.f);
		outputs[EXPR_OUTPUT].setVoltage(core_.exprOut() * 10.f);
		outputs[CTR_VOCT_OUTPUT].setVoltage(ctrV);
		outputs[CTR_GATE_OUTPUT].setVoltage(ctrG ? 10.f : 0.f);
		outputs[CLOCK_OUTPUT].setVoltage(core_.clockPulse > 0.f ? 10.f : 0.f);
		outputs[END_OUTPUT].setVoltage(core_.endPulse > 0.f ? 10.f : 0.f);
		// The two CV OUT, the sources chosen.
		float cv[core::kCvOuts];
		core_.cvOuts(cv);
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(cv[o]);
		{  // (chant2) FLOW for the links of the other machines
			core::RackMod& rack = core::RackMod::get();
			rack.chantFlow.store(core_.flows() ? core_.flow.volts : 0.f, std::memory_order_relaxed);
			rack.chantFlowGate.store(core_.flowGate() ? 1.f : 0.f, std::memory_order_relaxed);
		}
		// The panel follows even when the Push is on another instrument.
		core_.mod.publish();
		core_.liveSet.publish();
		if (++editorPublish_ >= 256) {
			editorPublish_ = 0;
			if (core_.libertyTurned) {  // (chant2) LIBERTE turned on + STYLE GEN: the Instrument's dose, saved
				core_.libertyTurned = false;
				askLiberty(core_.genLiberty);
			}
			core_.publishEditor();
		}
		syncOut();
		showNews();
	}

	// --- the Push view -------------------------------------------------------------------------
	void render(core::Canvas& c) override {
		syncIn();
		chant::World w = world(core_.machineNow(currentTick()));
		core_.render(c, w);
		tabsShown_ = core_.tabsNow();
		int back = 1 - viewFront_.load(std::memory_order_relaxed);
		core_.view(views_[back]);
		viewFront_.store(back, std::memory_order_release);
		char chord[16];
		core_.chordName(chord, sizeof(chord));
		if (side_[0].name || side_[1].name)
			setStatus("%s%s%s%s%s  %s", side_[0].name ? "< " : "", side_[0].name ? side_[0].name : "", side_[0].bass && core_.pi(chant::P_BASS_MODE) ? " bass" : "",
			          side_[1].name ? "  > " : "", side_[1].name ? side_[1].name : "", chord);
		else
			setStatus("%s %s  %s", session::sceneTag(core_.cur), chant::kModeNames[core_.mode], chord);
	}
	const chant::View& view() const { return views_[viewFront_.load(std::memory_order_acquire)]; }

	// --- the panel's menu (the UI thread) -----------------------------------------------------
	/// The phrase that plays as text (the clipboard), and back.
	std::string phraseClip() const {
		std::string text = "CHANT PHRASE ";
		chant::phraseText(view().ph, text);
		return text;
	}
	bool pastePhrase(const char* text) {
		const char* head = "CHANT PHRASE ";
		if (!text || std::strncmp(text, head, std::strlen(head)) != 0 || askPaste.load(std::memory_order_acquire))
			return false;
		const char* end = chant::readPhrase(text + std::strlen(head), pasteIn);
		if (!end)
			return false;
		// (lot2012 chant2) a " D<pct>%" suffix (written 20/12) after the phrase is ignored
		askPaste.store(true, std::memory_order_release);
		return true;
	}
	/// The phrase that plays as a MIDI file, in Core's key.
	std::string phraseMidi() const {
		chant::Key k;
		k.scale = &scale();
		k.root = root();
		std::string out;
		chant::phraseMidi(view().ph, k, static_cast<int>(std::lround(params[chant::P_OCTAVE].value)),
		                  static_cast<int>(std::lround(params[chant::P_TRANSPOSE].value)), transport().bpm.load(std::memory_order_relaxed), out);
		return out;
	}

	// --- the patch -------------------------------------------------------------------------------
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		std::string text;
		core_.save(text);
		json_object_set_new(rootJ, "version", json_integer(kVersion));
		json_object_set_new(rootJ, "chant", json_stringn(text.c_str(), text.size()));
		json_object_set_new(rootJ, "hold", json_boolean(core_.hold));
		json_object_set_new(rootJ, "octaveShift", json_integer(core_.octaveShift));
		// AUTO STORE (2026-10-27): a scene left keeps what it played.
		json_object_set_new(rootJ, "autoStore", json_boolean(core_.autoStore));
		json_object_set_new(rootJ, "muteBar", json_boolean(core_.muteBar));  // (fix4) mutes on the bar
		json_object_set_new(rootJ, "beatPull", json_boolean(core_.beatPull));  // (corr melodie, M4)
		json_object_set_new(rootJ, "master", json_real(core_.master));     // (corr surface) MASTER (absent = 1)
		// (2026-11-03) COUNTER > OTHER, the kind of MUTATE New does (absent = SAME, ALL).
		json_object_set_new(rootJ, "counterSide", json_integer(core_.ctrOther ? 1 : 0));
		json_object_set_new(rootJ, "mutKind", json_integer(core_.mutKind));
		json_object_set_new(rootJ, "keepPart", json_integer(core_.keepPart));  // (r1)
		if (!(core_.genSet == chant::GenSet())) {  // (chant2) + STYLE GEN and KEEP (absent = normal, nothing kept)
			char gs[64];
			core_.genSet.write(gs, sizeof(gs));
			json_object_set_new(rootJ, "genSet", json_string(gs));
		}
		if (core_.genForm[0])
			json_object_set_new(rootJ, "genForm", json_string(core_.genForm));
		// (2026-12-10) + STYLE 2/2 AUTO, the machine's (absent = OFF, 100 %, ANCHOR, BAR).
		json_object_set_new(rootJ, "autoEvery", json_integer(core_.autoEveryPasses()));
		json_object_set_new(rootJ, "autoChance", json_real(core_.autoChance));
		json_object_set_new(rootJ, "autoMode", json_integer(core_.autoDrift ? 1 : 0));
		json_object_set_new(rootJ, "trigMode", json_integer(core_.trigNow ? 1 : 0));
		// (2026-12-10) the leash of DRIFT, the machine's (absent = OFF)
		core_.leashToJson([&](const char* key, double v) { json_object_set_new(rootJ, key, json_integer(static_cast<json_int_t>(std::lround(v)))); });
		if (core_.chaos > 0.f)  // (lot1512 liste) CHAOS (absent = 0)
			json_object_set_new(rootJ, "chaos", json_real(core_.chaos));
		{  // (lot 0612, answer) Ctr Mode ANSWER's settings, no Rack params: by key
			json_t* ans = json_object();
			for (int i = chant::kRackParams; i < chant::kParams; i++)
				json_object_set_new(ans, chant::kParamKeys[i], json_real(core_.p[i]));
			json_object_set_new(rootJ, "answer", ans);
		}
		{  // (chant2) FLOW's loops, those that have played: a frozen one comes back with the project
			json_t* loops = json_array();
			for (int i = 0; i < 2 * chant::kSlots; i++) {
				const chant::FlowLoop& l = core_.flowLoop[i / 2][i % 2];
				if (!l.has)
					continue;
				char hex[12 * chant::kFlowMax + 1];
				chant::flowText(l, hex);
				json_t* o = json_object();
				json_object_set_new(o, "at", json_integer(i));
				json_object_set_new(o, "seed", json_integer(l.seed));
				json_object_set_new(o, "mark", json_integer(l.mark));
				json_object_set_new(o, "cells", json_string(hex));
				json_array_append_new(loops, o);
			}
			if (json_array_size(loops))
				json_object_set_new(rootJ, "flowLoops", loops);
			else
				json_decref(loops);
		}
		// (SONS2 voix) VOWEL, SING: written only when set (a patch of before reads the same).
		if (core_.vowelBase != 0)
			json_object_set_new(rootJ, "vowel", json_integer(core_.vowelBase));
		if (core_.sing)
			json_object_set_new(rootJ, "sing", json_true());
		// (2026-11-12) LINK: TARGET (a module id, -1 = next door; its name to say
		// it while it is gone) and FROM.
		json_object_set_new(rootJ, "target", json_integer(static_cast<json_int_t>(core_.target)));
		json_object_set_new(rootJ, "targetName", json_string(core_.targetName));
		if (core_.sidesWere)
			json_object_set_new(rootJ, "sidesWere", json_integer(core_.sidesWere));  // (souris)
		if (core_.cast.on) {  // (app) WHO PLAYS IT: the machine, its parts
			json_t* a = json_array();
			for (int i = 0; i < core_.cast.n; i++) {
				json_array_append_new(a, json_integer(static_cast<json_int_t>(core_.cast.id[i])));
				json_array_append_new(a, json_integer(core_.cast.what[i]));
			}
			json_object_set_new(rootJ, "cast", a);
		}
		json_object_set_new(rootJ, "harmFrom", json_integer(core_.harmFrom));
		// (ultime) LINK > Twin (absent = FOCUS) and row 2 of Shift + New with ALL first (absent = ALL last).
		json_object_set_new(rootJ, "twinLayer", json_integer(core_.twinLayer));
		json_object_set_new(rootJ, "mutRowAll", json_boolean(core_.mutRowAll));
		if (core_.swingMax)  // (corr2 melodie, M14) absent: the sum, as before
			json_object_set_new(rootJ, "swingMax", json_true());
		if (core_.handAnchor)  // (lot1512 liste) absent: New by hand follows DRIFT, as before
			json_object_set_new(rootJ, "handAnchor", json_true());
		if (core_.genInstr)  // (lot2012 chant3) absent: GEN writes as before, no instrument drawn
			json_object_set_new(rootJ, "genInstr", json_true());
		if (core_.densLive)  // (lot2012 chant, A) absent: Density for the next GEN only
			json_object_set_new(rootJ, "densLive", json_true());
		json_object_set_new(rootJ, "styleKept", json_boolean(core_.styleKept));  // (r2)
		// (2026-11-04) The chain of the scenes (core/SceneChain.hpp): absent = none.
		char chainText[core::kChainTextMax];
		core_.sceneChain.toText(chainText, sizeof(chainText));
		if (chainText[0])
			json_object_set_new(rootJ, "sceneChain", json_string(chainText));
		// The assignable jacks, by the key of their target (core/ModIn.hpp):
		// the player's cabling, not in the scenes. Absent = nothing assigned.
		const core::ModTable& mt = chant::modTable();
		json_t* modIn = json_array();
		for (int i = 0; i < core::kModIns; i++) {
			json_t* m = json_object();
			const char* key = core_.mod.targetKey(i, mt);
			json_object_set_new(m, "target", key[0] ? json_string(key) : json_null());
			json_object_set_new(m, "amount", json_real(core_.mod.a.amount[i]));
			json_array_append_new(modIn, m);
		}
		json_object_set_new(rootJ, "modIn", modIn);
		json_t* cvOut = json_array();
		for (int o = 0; o < core::kCvOuts; o++) {
			json_t* m = json_object();
			const char* key = core_.mod.sourceKey(o, mt);
			json_object_set_new(m, "source", key[0] ? json_string(key) : json_null());
			json_array_append_new(cvOut, m);
		}
		json_object_set_new(rootJ, "cvOut", cvOut);
		facade::modRoutesToJson(rootJ, core_.mod, mt);  // (2026-11-05) MOD by gesture
		// The LIVE page (core/Live.hpp), by key: the player's layout.
		json_object_set_new(rootJ, "live", facade::liveToJson(core_.liveSet, mt));
		// The editor of the panel: follow the Push, the tab shown (absent = the
		// panel's own tab, no follow).
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(core_.editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(core_.editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(core_.editor.panelElement.load()));
		json_object_set_new(rootJ, "editor", ed);
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		int version = 1;
		if (json_t* v = json_object_get(rootJ, "version"))
			version = static_cast<int>(json_integer_value(v));
		if (json_t* v = json_object_get(rootJ, "chant"))
			if (core_.load(json_string_value(v)))
				core_.originAsWritten();  // (trous) a set recalled in march kept the start of the phrase of before: launched at once off the bar, every note of the set came late (55 ms)
		if (json_t* v = json_object_get(rootJ, "hold"))
			core_.hold = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "octaveShift"))
			core_.octaveShift = math::clamp(static_cast<int>(json_integer_value(v)), -3, 3);
		// AUTO STORE: a patch saved before it plays its scenes as it was saved
		// (absent = off).
		json_t* autoJ = json_object_get(rootJ, "autoStore");
		core_.patchAutoStore(autoJ ? (json_is_true(autoJ) ? 1 : 0) : -1);
		// (fix4) A patch of before: its mutes at once, as it played (absent = off).
		core_.muteBar = json_is_true(json_object_get(rootJ, "muteBar"));
		core_.beatPull = json_is_true(json_object_get(rootJ, "beatPull"));  // (corr melodie, M4) absent = off: as it played
		json_t* masterJ = json_object_get(rootJ, "master");  // (corr surface) a patch of before: 1, as it played
		core_.master = json_is_number(masterJ) ? std::fmin(1.f, std::fmax(0.f, static_cast<float>(json_number_value(masterJ)))) : 1.f;
		core_.muteAsk = core_.soloAsk = 0;
		// (2026-11-03) A patch from before: the counter-melody where it was, New = MUTATE ALL.
		json_t* sideJ = json_object_get(rootJ, "counterSide");
		core_.ctrOther = sideJ && json_integer_value(sideJ) == 1;
		json_t* kindJ = json_object_get(rootJ, "mutKind");
		int kind = kindJ ? static_cast<int>(json_integer_value(kindJ)) : 0;
		core_.mutKind = kind >= 0 && kind < chant::MutKinds ? kind : 0;
		{  // (2026-12-10) + STYLE 2/2 AUTO: absent (a patch of before) = OFF, 100 %, ANCHOR, BAR
			json_t* ej = json_object_get(rootJ, "autoEvery");
			const int passes = json_is_integer(ej) ? static_cast<int>(json_integer_value(ej)) : 0;
			core_.autoEvery = 0;
			for (int i = 0; i < chant::kAutoEverySteps; i++)
				if (chant::kAutoEveryPasses[i] == passes)
					core_.autoEvery = i;
			json_t* cj = json_object_get(rootJ, "autoChance");
			core_.autoChance = json_is_number(cj) ? math::clamp(static_cast<float>(json_number_value(cj)), 0.f, 1.f) : 1.f;
			json_t* mj = json_object_get(rootJ, "autoMode");
			core_.autoDrift = json_is_integer(mj) && json_integer_value(mj) == 1;
			json_t* tj = json_object_get(rootJ, "trigMode");
			core_.trigNow = json_is_integer(tj) && json_integer_value(tj) == 1;
			core_.autoPass = 0;
			// (2026-12-10) the leash of DRIFT: absent (a patch of before) = OFF
			core_.leashFromJson([&](const char* key, double def) {
				json_t* v = json_object_get(rootJ, key);
				return json_is_number(v) ? json_number_value(v) : def;
			});
			json_t* xj = json_object_get(rootJ, "chaos");  // (lot1512 liste) absent: 0, as before
			core_.chaos = json_is_number(xj) ? math::clamp(static_cast<float>(json_number_value(xj)), 0.f, 1.f) : 0.f;
		}
		{  // (r1) + STYLE Keep: absent = nothing kept
			json_t* kp = json_object_get(rootJ, "keepPart");
			int k = kp ? static_cast<int>(json_integer_value(kp)) : 0;
			core_.keepPart = k >= 0 && k < chant::KP_COUNT ? k : 0;
			// (chant2) + STYLE GEN and KEEP; the letters only as GEN writes them
			core_.genSet.read(json_string_value(json_object_get(rootJ, "genSet")));
			const char* gf = json_string_value(json_object_get(rootJ, "genForm"));
			const bool letters = gf && std::strlen(gf) == 4 && std::strspn(gf, "AaBbCFST") == 4;
			std::snprintf(core_.genForm, sizeof(core_.genForm), "%s", letters ? gf : "");
			core_.libertyTurned = false;
			core_.flowClear();
		core_.takesHeld = core_.takesAt = 0;
			core_.takeShown = -1;
		}
		{  // (SONS2 voix) VOWEL (absent = A), SING (absent = OFF)
			json_t* vj = json_object_get(rootJ, "vowel");
			int v = vj ? static_cast<int>(json_integer_value(vj)) : 0;
			core_.vowelBase = v >= 0 && v < chant::kVowels ? v : 0;
			core_.sing = json_is_true(json_object_get(rootJ, "sing"));
		}
		// (2026-11-12) LINK: a patch from before plays its neighbours and follows
		// the first publisher (FIRST), as it did.
		json_t* targetJ = json_object_get(rootJ, "target");
		core_.target = json_is_integer(targetJ) ? static_cast<int64_t>(json_integer_value(targetJ)) : -1;
		json_t* targetNameJ = json_object_get(rootJ, "targetName");
		std::snprintf(core_.targetName, sizeof(core_.targetName), "%s", json_is_string(targetNameJ) ? json_string_value(targetNameJ) : "");
		json_t* sidesJ = json_object_get(rootJ, "sidesWere");
		core_.sidesWere = json_is_integer(sidesJ) ? static_cast<uint8_t>(json_integer_value(sidesJ) & 3) : 0;
		core_.cast = chant::Cast();
		if (json_t* castJ = json_object_get(rootJ, "cast"); json_is_array(castJ)) {
			core_.cast.on = true;
			core_.cast.sides = chant::Cast::kFresh;
			for (size_t i = 0; i + 1 < json_array_size(castJ); i += 2) {
				const int64_t m = static_cast<int64_t>(json_integer_value(json_array_get(castJ, i)));
				const int w = static_cast<int>(json_integer_value(json_array_get(castJ, i + 1))) & 7;
				if (m >= 0 && w && core_.cast.find(m) < 0)
					core_.cast.add(m, w);
			}
		}
		json_t* fromJ = json_object_get(rootJ, "harmFrom");
		int from = json_is_integer(fromJ) ? static_cast<int>(json_integer_value(fromJ)) : chant::FROM_FIRST;
		core_.harmFrom = from >= 0 && from < chant::FROM_COUNT ? from : chant::FROM_FIRST;
		// (ultime) Absent (a patch of before): Twin = FOCUS, ALL last on row 2.
		json_t* twinJ = json_object_get(rootJ, "twinLayer");
		int tl = json_is_integer(twinJ) ? static_cast<int>(json_integer_value(twinJ)) : 0;
		core_.twinLayer = tl >= 0 && tl <= 2 ? tl : 0;
		core_.mutRowAll = json_is_true(json_object_get(rootJ, "mutRowAll"));
		core_.swingMax = json_is_true(json_object_get(rootJ, "swingMax"));  // (corr2 melodie, M14)
		core_.handAnchor = json_is_true(json_object_get(rootJ, "handAnchor"));  // (lot1512 liste)
		core_.genInstr = json_is_true(json_object_get(rootJ, "genInstr"));  // (lot2012 chant3)
		// (lot2012 chant, A) Absent (a patch of before): Density live only if it sits at 50 %
		// (where it changes nothing); another value keeps serving the next GEN alone.
		// (lot2012 chant2) Once on (the knob touched, or a patch saved since), its neutral is 50 %.
		core_.densLive = json_is_true(json_object_get(rootJ, "densLive")) || params[chant::P_DENSITY].getValue() == 0.5f;
		densSeen = NAN;
		core_.styleKept = json_is_true(json_object_get(rootJ, "styleKept"));  // (r2) absent: the style of the knob stays
		// (2026-11-04) The chain of the scenes: a patch from before it = none.
		json_t* chainJ = json_object_get(rootJ, "sceneChain");
		core_.sceneChain.fromText(json_is_string(chainJ) ? json_string_value(chainJ) : nullptr, core::kChainPassesMax);
		core_.sceneChain.start(core_.cur);
		// A patch from before the parts: no derived bass (RACINE next door kept
		// the melody), the parts at their old levels.
		if (version < 2) {
			params[chant::P_BASS_MODE].setValue(0.f);
			params[chant::P_MEL_LEVEL].setValue(1.f);
			core_.p[chant::P_BASS_MODE] = 0.f;
			core_.p[chant::P_MEL_LEVEL] = 1.f;
		}
		{  // (lot 0612, answer) absent (a patch of before): ANSWER as it was
			json_t* ans = json_object_get(rootJ, "answer");
			for (int i = chant::kRackParams; i < chant::kParams; i++) {
				json_t* v = ans ? json_object_get(ans, chant::kParamKeys[i]) : nullptr;
				core_.p[i] = json_is_number(v) ? math::clamp(static_cast<float>(json_number_value(v)), chant::kSpec[i].min, chant::kSpec[i].max)
				                                : chant::kSpec[i].def;
			}
		}
		core_.flowClear();  // (chant2)
		if (json_t* loops = json_object_get(rootJ, "flowLoops"))
			for (size_t k = 0; k < json_array_size(loops); k++) {
				json_t* o = json_array_get(loops, k);
				const int i = static_cast<int>(json_integer_value(json_object_get(o, "at")));
				if (i < 0 || i >= 2 * chant::kSlots)
					continue;
				chant::FlowLoop& l = core_.flowLoop[i / 2][i % 2];
				l.seed = static_cast<uint32_t>(json_integer_value(json_object_get(o, "seed")));
				l.mark = static_cast<uint32_t>(json_integer_value(json_object_get(o, "mark")));
				chant::flowRead(json_string_value(json_object_get(o, "cells")), l);
			}
		// The assignable jacks: a patch from before them assigns nothing.
		const core::ModTable& mt = chant::modTable();
		core_.mod.a.clear();
		core_.mod.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			core_.mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		if (json_t* modIn = json_object_get(rootJ, "modIn"))
			for (int i = 0; i < core::kModIns && i < static_cast<int>(json_array_size(modIn)); i++) {
				json_t* m = json_array_get(modIn, i);
				json_t* key = json_object_get(m, "target");
				core_.mod.setTargetKey(i, mt, json_is_string(key) ? json_string_value(key) : "");
				if (json_t* a = json_object_get(m, "amount")) {
					float v = math::clamp(static_cast<float>(json_number_value(a)), -1.f, 1.f);
					params[MODAMT_PARAM + i].setValue(v);
					core_.mod.a.amount[i] = v;
				}
			}
		if (json_t* cvOut = json_object_get(rootJ, "cvOut"))
			for (int o = 0; o < core::kCvOuts && o < static_cast<int>(json_array_size(cvOut)); o++) {
				json_t* key = json_object_get(json_array_get(cvOut, o), "source");
				core_.mod.setSourceKey(o, mt, json_is_string(key) ? json_string_value(key) : "");
			}
		facade::modRoutesFromJson(rootJ, core_.mod, mt);  // (2026-11-05) absent: none
		// The LIVE page: a patch from before it = every encoder its own.
		facade::liveFromJson(json_object_get(rootJ, "live"), core_.liveSet, mt);
		json_t* ed = json_object_get(rootJ, "editor");
		core_.editor.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		core_.editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		core_.editor.panelElement.store(0);
		core_.editor.lockStep.store(-1);
	}
	void onReset() override {
		syncIn();  // the params as Rack has just reset them
		core_.blank();  // the eight scenes empty (2026-10-27; the factory phrases are in Browse)
		core_.cur = 0;
		core_.pending.on = false;
		core_.proposing = false;
		core_.loadedFactory = -1;
		core_.undo.clear();
		core_.chain = 0;
		core_.sceneChain.clear();  // (2026-11-04) no chain of the scenes
		core_.mute = core_.solo = 0;
		core_.muteAsk = core_.soloAsk = 0;  // (fix4)
		core_.muteBar = true;               // (fix4) a new CHANT: mutes on the bar
		core_.master = 1.f;                 // (corr surface) MASTER
		core_.playOn = true;
		core_.queued = -1;
		core_.autoStore = true;  // AUTO STORE: on, as a new CHANT
		core_.ctrOther = false;  // (2026-11-03) the counter-melody in the same synth
		core_.mutKind = chant::MutAll;
		core_.target = -1;  // (2026-11-12) LINK: next door, FROM AUTO (a new CHANT)
		core_.targetName[0] = 0;
		core_.sidesWere = 0;
		core_.harmFrom = chant::FROM_AUTO;
		core_.twinLayer = 0;  // (ultime)
		core_.mutRowAll = true;
		core_.swingMax = true;  // (corr2 melodie, M14)
		core_.handAnchor = true;  // (lot1512 liste)
		core_.genInstr = true;  // (lot2012 chant3)
		core_.densLive = true;  // (lot2012 chant, A)
		core_.styleKept = true;  // (r2)
		core_.keepPart = chant::KP_OFF;  // (r2, bugs.md M-c) Initialize keeps nothing
		core_.genSet = chant::GenSet();  // (chant2)
		core_.genForm[0] = 0;
		core_.libertyTurned = false;
		core_.flowClear();
		core_.takesHeld = core_.takesAt = 0;
		core_.takeShown = -1;
		core_.vowelBase = 0;  // (SONS2 voix)
		core_.sing = false;
		core_.autoEvery = 0;  // (2026-12-10) + STYLE 2/2 AUTO: OFF, 100 %, ANCHOR, BAR
		core_.autoChance = 1.f;
		core_.autoDrift = false;
		core_.trigNow = false;
		core_.autoPass = 0;
		core_.leashFromJson([](const char*, double def) { return def; });  // (2026-12-10) the leash: OFF
		core_.chaos = 0.f;  // (lot1512 liste)
		core_.mod.a.clear();  // the jacks: nothing assigned (the amounts: Rack resets them)
		core_.mod.learning = -1;
		core_.liveSet.a.clear();  // the LIVE page: every encoder its own
		core_.liveSet.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			core_.mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		for (int i = chant::kRackParams; i < chant::kParams; i++)
			core_.p[i] = chant::kSpec[i].def;  // (lot 0612, answer) ANSWER as before
		chant::newAnswer(core_.p);  // (lot 0812B, C6) Initialize = a new CHANT: ANSWER heard at once
		for (int i = 0; i < chant::kRackParams; i++)
			params[i].setValue(core_.p[i]);
	}
	void onRemove(const RemoveEvent& e) override {
		forgetGone();  // a neighbour removed before CHANT is not touched
		if (twinInst_) {
			core_.twinRelease();
			twinDrain();
			twinInst_->twin.release(id);
			twinInst_ = nullptr;
		}
		for (Side& sd : side_)
			if (sd.inst) {
				sd.inst->noteLink.drop(id);
				sd.inst->melodyLink.drop(id);
			}
		for (Side& sd : cast_)
			if (sd.inst) {
				sd.inst->noteLink.drop(id);
				sd.inst->melodyLink.drop(id);
			}
		Instrument::onRemove(e);
	}
	// --- (2026-11-13, ultime, socle) the rack's GEN / MUTATE / ANCHOR: Session,
	// a scene held + New (core/Instrument.hpp). rackGen / rackMutate above are
	// CHANT's (now the overrides); Delete + New's anchor here.
	bool rackGenHas() const override { return true; }
	void rackAnchor(const char*) override {
		syncIn();
		const RackWas was = rackWas();  // (lot2012 retourD) after the knobs read
		core_.w = world(core_.machineNow(currentTick()));
		core_.anchorPress();
		syncOut();
		showNews();
		rackIdleUnless(was);  // (lot2012 retourD) no anchor, at the anchor: idle
	}

	// --- (2026-11-14, r2, socle) the common sources of the routes (core/ModIn.hpp
	// ModSources: what starts ENV, VEL and RND NOTE) and the names of the sub-pages
	// while a tab is held (Instrument::subPageNames). Added by the socle at the end.
	// (corr2 melodie, M1) The musical mute (COMMUN contract 1): CHANT sends no new
	// note to its guests while Core's notesOff is set (chant::MuteFrame, ChantMute.hpp).
	bool notesOffHonored() const override { return true; }
	uint16_t modSerial_[3] = {};
	/// A note of the melody, the counter-line or the bass starts, at its velocity.
	bool modNoteNow(float& vel) override {
		const chant::Line* l[3] = {&core_.mel, &core_.ctr, &core_.bass};
		bool hit = false;
		for (int i = 0; i < 3; i++)
			if (l[i]->serial != modSerial_[i]) {
				modSerial_[i] = l[i]->serial;
				hit = true;
				vel = l[i]->vel;
				modPitch_ = l[i]->target / 12.f;  // (corr2 flux F2) NOTE
			}
		return hit;
	}
	float modPitch_ = 0.f;  // (corr2 flux F2, G28) the pitch of the note modNoteNow gave (volts, 0 V = C4)
	bool pitchEnvHas() const override { return true; }  // (lot1512 sounddesign) MOD:PITCH on its notes
	/// (lot1512 sounddesign, suite) The macros' step locks: the step that plays, the step held.
	int macroStepNow() const override { return core_.playStep; }
	int macroStepHeld() const override { return core_.heldStep; }
	/// (lot1512 sounddesign, suite) CHANT as a follower: the line it follows is its
	/// melody (one voice), its counter-melody and bass as its settings make them.
	core::FollowEdges followEdges_;
	int followVoicesOf() const override { return 1; }
	bool followTakes(const core::NoteFrame& f) override {
		followEdges_.feed(
		    f, 1,
		    [&](int, float volts, float vel, bool slide) {
			    core_.melodyOn(static_cast<int>(std::lround(volts * 12.f)), vel > 0.f ? vel : 0.8f, slide, chant::OrnNone, true, 4, -1);
		    },
		    [&](int) { core_.melodyOff(); });
		return true;
	}
	/// (lot1512 sounddesign) FOLLOW: its line = the melody, as it sends it next door.
	bool lineNow(core::NoteFrame& f) override {
		core_.frame(1, f);
		f.instr = static_cast<uint8_t>(core_.lastInstr > 0 ? core_.lastInstr : 0);  // (lot2012 rosee3) as the melody's guest gets it
		f.instrGen = core_.instrGen;
		return true;
	}
	bool modNotePitch(float& volts) override {
		volts = modPitch_;
		return true;
	}
	const char* subPageNames(int tab) const override {
		switch (tab) {
			case core::TAB_SOURCE: return "PHRASE|PARTS|ANSWER";  // (lot 0612) SOURCE 3/3 ANSWER
			case core::TAB_PAS: return "SEQ|CLIP|STEP";
			case core::TAB_MACHINE: return "MACHIN";  // (LOT2211) one page: LINK is in it
			default: return nullptr;
		}
	}
};

// The ids the Device pages and the first page are written with.
static_assert(Chant::NUM_PARAMS < chant::X_LENGTH, "the settings beyond the params do not collide with a param");

#include "../facades/ChantFacade.hpp"

Model* modelChant = createModel<Chant, ChantWidget>("Chant");
