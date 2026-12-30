// Push CANOPÉE — one block that hosts the polysynth replicas, played from the
// Push: two sounds (SON 1, SON 2, 2026-11-04), each an engine of the
// replicas, played together, morphed by the touch strip, or split (COMBINE),
// chords, an arpeggiator and a sequencer on Push Core's clock,
// chorus, echo and reverb per layer, a browser of every factory sound.
//
// The Rack side only: the jacks, the patch JSON, the files, the panel. All of
// the music is in machines/canopee/ (Rack-free, tested): Canopee.hpp the
// instrument, PushCanopee.hpp its Push surface, Hosts.hpp the engines, which
// are the replicas' own surfaces and engines, unchanged.
//
// The unified charter (2026-10-25): the eight tabs of Device (deviceTabs), the
// user bank (User: the sound with what its engines hold that is no param), the
// duck of the side-chain bus, the notes of a link with their expression
// (NoteKeys::feedExpressive: velocity, bend, pressure), the chords it plays
// published for CHANT (core::HarmonyBus), the jacks VEL and MORPH added.
//
// The assignable jacks (core/ModIn.hpp, the lot of 2026-10-25), added at the
// end of each list: the amounts of MOD 1-4, the four MOD inputs, the two CV
// OUT; their targets and sources saved by key ("modIn", "cvOut").
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/SavedAudio.hpp"
#include "../core/HarmonyLink.hpp"
#include "../core/Sidechain.hpp"
#include "../core/SeedLaw.hpp"  // (corr2 melodie, M2)
#include "../core/Guests.hpp"  // (réanalyse 4) a Keybed guest as a layer
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"  // (2026-11-05) the routes of MOD in the patch
#include "../machines/canopee/PushCanopee.hpp"
#include "../machines/canopee/Genres.hpp"  // (lot 0812C genre)
#include "../machines/canopee/CanopeeClip.hpp"
#include "SampleIO.hpp"  // (v3 POLLEN) GRAINS' memory as WAV: loaded, kept with the patch

#include <mutex>

using namespace push;

#ifdef PUSHRACK_APP
struct Canopee : Instrument, core::AllScenesMachine {
	ALL_SCENES_MODULE(core(), (void)0, (void)0, 0)
#else
struct Canopee : Instrument {
#endif
	core::DuckReport duckReport_;  // (lot22) "+M" in Core
	enum ParamId {
		MORPH_PARAM,  // the morph slider of the panel: the touch strip's twin
		RATE_PARAM,   // CANOPEE's clock against Core's (core/Rate.hpp), added last
		ENUMS(MODAMT_PARAM, core::kModIns),  // added 2026-10-25: the amounts of MOD 1-4
		NUM_PARAMS
	};
	enum InputId {
		VOCT_INPUT,
		GATE_INPUT,
		VEL_INPUT,    // added 2026-10-25: the velocity of each GATE channel, 0..10 V
		MORPH_INPUT,  // added 2026-10-25: the morph A -> B, 0..10 V, added to the strip
		ENUMS(MOD_INPUT, core::kModIns),  // added 2026-10-25: the assignable jacks
		GEN_INPUT,     // added 2026-12-10: a rising edge = Shift + New (GEN), on the bar or now (PAS CHAIN Trig)
		MUTATE_INPUT,  // added 2026-12-10: a rising edge = New (MUTATE), in AUTO's Mode
		NUM_INPUTS
	};
	enum OutputId {
		LEFT_OUTPUT,
		RIGHT_OUTPUT,
		UPPER_L_OUTPUT,
		UPPER_R_OUTPUT,
		LOWER_L_OUTPUT,
		LOWER_R_OUTPUT,
		ENUMS(CVOUT_OUTPUT, core::kCvOuts),  // added 2026-10-25: the sources chosen
		NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };

	std::unique_ptr<pushcanopee::Surface> surface_ = std::make_unique<pushcanopee::Surface>();
	float morphSeen_ = 0.f;
	float rateSeen_ = static_cast<float>(core::RATE_NORMAL);
	// The amounts of MOD 1-4: the Rack params and the machine's (Undo, the
	// Push's encoders 5-8 on CV IN): a move of either is the other's.
	float modAmountSeen_[core::kModIns] = {core::kModAmountDefault, core::kModAmountDefault, core::kModAmountDefault, core::kModAmountDefault};
	int publishCount_ = 0;

	// (2026-12-10) GEN IN, MUTATE IN: their rising edges.
	dsp::SchmittTrigger genTrig_, mutateTrig_;
	// The cable in GATE / V/OCT: a key per channel.
	bool cableDown_[16] = {};
	int cableNote_[16] = {};

	// What the UI thread hands to the audio thread (a patch loaded, a preset
	// imported): written whole, then the flag; taken at the next sample.
	std::unique_ptr<canopee::Sound> pendingSound_ = std::make_unique<canopee::Sound>();
	std::atomic<bool> soundReady_{false};
	float pendingValues_[canopee::kMaxParams] = {};
	int pendingEngine_ = -1, pendingLayer_ = 0;
	std::atomic<bool> presetReady_{false};
	// What the engines hold that is no param, from a patch (applied after its sound).
	std::unique_ptr<canopee::HostExtras[]> pendingExtras_{new canopee::HostExtras[canopee::kLayers]};
	bool pendingHasExtras_[canopee::kLayers] = {};
	std::atomic<bool> extrasReady_{false};
	std::string pendingLevel_;  // (corrlis) the level of a GEN still sought: taken after the two
	std::atomic<bool> levelReady_{false};
	// (2026-11-04 fix) A patch of before with up to four sounds (two layers, A
	// and B each): what tidy() could not keep in the two sounds of now is not
	// lost. The sounds as the file had them ("legacy": "sound", "scenes" by
	// number) are written back unchanged at every save; the display says it
	// once, at the load that brought them to two.
	std::string legacy_;
	std::atomic<int> legacyNotice_{0};  // the sounds the patch had, to say (0 = nothing)

	// The scope of the panel: the main output, decimated (UI thread reads it).
	static constexpr int kScope = 128;
	float scope_[kScope] = {};
	std::atomic<int> scopeAt_{0};
	int scopeDiv_ = 0;
	// Asks of the panel (the mouse), taken on the audio thread.
	std::atomic<int> askFocus_{-1};   // the layer a sound goes to
	std::atomic<int> askEngine_{-1};  // layer * 1000 + an entry of kInstruments
	std::atomic<int> askSound_{-1};   // a library item
	std::atomic<int> askScene_{-1};   // a scene, now
	std::atomic<int> askWords_{-1};   // (lot 21) one of MY 1 .. MY 8 written or chosen: the sound edited says it
	std::atomic<bool> askInit_{false};
	std::atomic<bool> askEmpty_{false};  // (2026-11-05) Initialize: empty, on the audio thread

	/// (v3 POLLEN / SOURCE) Which machine this module is: CANOPEE, or one of the two
	/// made of it (struct Pollen, struct Source below: the same module, its surface
	/// told so before anything plays).
	const int variant_;
	explicit Canopee(int variant = pushcanopee::VAR_CANOPEE) : variant_(variant) {
		// (v10) Its own dice: the seeds are not in the patch and started the same in every
		// module and at every opening (the same first GEN each time, the same engine).
		surface_->genSeed = rack::random::u32() | 1u;
		surface_->mutSeed = rack::random::u32() | 1u;
		surface_->soundSeed = rack::random::u32() | 1u;
		surface_->autoSeed = rack::random::u32() | 1u;  // (2026-12-10) auto-MUTATE's Chance
		surface_->variant = variant;
		prepareClouds(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f);
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		// (lot 0812C genre) The genres of the library, read once here (names of the
		// hosts' presets: not on the audio thread, never again).
		for (int i = 0; i < core().library.count && i < kGenreRoom; i++) {
			char name[24];
			surface_->itemName(i, name, sizeof(name));
			genres_[i] = pushcanopee::itemGenres(variant_, core().library.item[i], name);
		}
		configParam(MORPH_PARAM, 0.f, 1.f, 0.f, "Morph A → B", " %", 0.f, 100.f);
		getParamQuantity(MORPH_PARAM)->description =
			"Between the two snapshots A and B of each layer: same engine, its settings interpolated (switches flip half "
			"way); two engines, a constant-power crossfade. On the Push: the touch strip (it stays where you leave it).";
		{
			std::vector<std::string> rates(core::kRateNames, core::kRateNames + core::kRates);
			configSwitch(RATE_PARAM, 0.f, core::kRates - 1.f, static_cast<float>(core::RATE_NORMAL), "RATE", rates);
			getParamQuantity(RATE_PARAM)->description =
				"CANOPÉE's clock (arpeggio, sequence, roll, hosted engines) against Core's: 1/4 TIME ... NORMAL ... QUAD. A "
				"change comes on Core's bar. On the Push: hold Double + a scene button, or Device, tab MACHINE, encoder 7. A "
				"stored scene keeps its RATE.";
		}
		configInput(VOCT_INPUT, "V/OCT: pitch of the notes, polyphonic, 0 V = C4");
		configInput(GATE_INPUT, "GATE: one key per channel (16 at most), above 1 V; these notes go through the arpeggiator and the layers "
		"like those of the pads");
		configInput(VEL_INPUT, "VEL: the velocity of each GATE channel, 0-10 V (no cable: 100)");
		configInput(MORPH_INPUT, "MORPH: 0-10 V added to the strip's A → B morph");
		configOutput(LEFT_OUTPUT, "OUT L: both layers, after their effects");
		configOutput(RIGHT_OUTPUT, "OUT R");
		// SON 1 / SON 2 (2026-11-04): the jacks keep their ids (a patch keeps its cables).
		configOutput(UPPER_L_OUTPUT, "S1 L: SOUND 1 alone (before the balance; in MORPH, SOUND 1 and SOUND 2 mixed) (connected, it leaves the mix)");
		configOutput(UPPER_R_OUTPUT, "S1 R (connected, SOUND 1 leaves the mix)");
		configOutput(LOWER_L_OUTPUT, "S2 L: SOUND 2 alone (before the balance; silent in MORPH) (connected, it leaves the mix)");
		configOutput(LOWER_R_OUTPUT, "S2 R (connected, SOUND 2 leaves the mix)");
		// The assignable jacks (core/ModIn.hpp): the target by right click on the
		// jack (or its label), or at the Push (Device > MOD 2/3 CV IN, 3/3 CV OUT).
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), "%", 0.f, 100.f)
			    ->description = "Depth of the MOD jack: +5 V at +100 % = the full range of the setting it aims at.";
			configInput(MOD_INPUT + i, string::f("MOD %d: adds to the setting chosen (right click on the jack), without moving its knob", i + 1));
		}
		configInput(GEN_INPUT,
		            "GEN IN: a rising edge (above 1 V) = Shift + New, a GEN of the line edited as the page SEQ GEN says (Target, "
		            "Keep...); on Core's bar when the sequence plays (SEQ CHAIN, Trig = BAR), or at once (Trig = NOW)");
		configInput(MUTATE_INPUT,
		            "MUTATE IN: a rising edge (above 1 V) = New, a variation of the Mutate amount; Mode ANCHOR from the anchor, "
		            "DRIFT from the variation before (Delete + New = back home); on the bar or at once, as Trig says. Triggers "
		            "in a row make a single Undo entry");
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click on the jack): pitch, gate, velocity, pressure, gates of the "
			"arpeggio and of the sequence, level of a layer, ENERGY, MORPH, a setting...", o + 1));
		core().autoStore = true;  // AUTO STORE (2026-11-03): on, as a new CANOPEE (a patch of before: off)
		core().ensembleComp = true;  // (final) two sounds at -3 dB each, as a new CANOPEE (a patch of before: off)
		newModuleDefaults();
		// (2026-11-05, the charter § live 9) A new CANOPEE starts empty: no sound,
		// no scene; the display says how to fill it. A patch loads as it was saved.
		surface_->startEmpty();
	}

	/// (ultime) What a NEW CANOPEE gets and a patch of before does not (its keys
	/// absent): CHANT's notes straight to the sounds (ARP<LINK off), ALL on pad 1
	/// of Shift + New's row 2.
	void newModuleDefaults() {
		core().arpLink = false;
		surface_->mutRowAll = true;
		surface_->addFxCore = true;  // (ultime v2_b) Add Effect on SEND/DUCK = Core's channel insert
		surface_->genSoundSrc = pushcanopee::GSS_DRAW;  // (r1) GEN of SOUND draws real settings
		// (r2) mutes on the bar, KEEP on row 8 of PAS GEN, DRAW moves the natives too
		surface_->muteBar = true;
		surface_->keepRow = true;
		surface_->genNative = 0.5f;
		surface_->genEngines = pushcanopee::GE_STYLE;
		surface_->drawLaw = pushcanopee::kDrawLawLast;  // (corr2 melodie, M2) the draws of now, written in the patch
		core().oldCommon[canopee::kUpper] = core().oldCommon[canopee::kLower] = false;  // (lot 7)
		core().duckRelDefault = canopee::Canopee::kDuckRelNew;  // (corr2 melodie, M12) a duck that breathes (150 ms)
		core().masterOut = true;  // (corr2 melodie, M11) MACHINE 1 = the output's gain
		core().master = 1.f;
	}

	canopee::Canopee& core() { return surface_->c; }
	const canopee::Canopee& core() const { return surface_->c; }
	// (corr2 onde, contract 6) the links of ONDE for MOD:ALL (pushcanopee::Surface)
	int modLinkCount() const override { return surface_->modLinkCount(); }
	bool modLinkText(int i, char* src8, char* dst8, float& amount) const override { return surface_->modLinkText(i, src8, dst8, amount); }
	bool modLinkDelete(int i) override { return surface_->modLinkDelete(i); }

	machine::Context context() const {
		machine::Context c;
		c.scale = &scale();
		c.root = root();
		c.running = running();
		c.shift = shiftHeld();
		c.swing = swing();
		return c;
	}

	const char* pushName() const override { return variant_ == pushcanopee::VAR_POLLEN ? "Pollen" : variant_ == pushcanopee::VAR_SOURCE ? "Source" : "Canopee"; }
	PushColor pushColor() const override {
		return variant_ == pushcanopee::VAR_POLLEN ? PushColor::Yellow : variant_ == pushcanopee::VAR_SOURCE ? PushColor::Pink : PushColor::Turquoise;
	}
	ButtonColor slotColor() const override {
		return variant_ == pushcanopee::VAR_POLLEN ? ButtonColor::Amber : variant_ == pushcanopee::VAR_SOURCE ? ButtonColor::Red : ButtonColor::Green;
	}
	// (2026-11-04) Duplicate + Clip: the steps into another machine (machines/canopee/CanopeeClip.hpp).
	bool stepsHas() const override { return true; }
	void stepsAbort() override { surface_->recTaps.armed = 0; }
#ifdef PUSHRACK_APP
	// (sons) GRAINS of the sound edited; a sound with another engine goes to GRAINS first (Undo: "engine")
	bool takesSound() const override { return variant_ != pushcanopee::VAR_SOURCE; }  // SOURCE has the voices alone
	int soundSon() const { return surface_->editor.panelElement.load(std::memory_order_relaxed) == 1 ? 1 : 0; }
	std::string soundPlace() const override {
		return string::f("%s, %s", canopee::kSonNames[soundSon()], core().sonEngine(soundSon()) == canopee::E_GRAINS ? "GRAINS" : "it becomes GRAINS");
	}
	int soundPlaces() const override { return canopee::kLayers; }
	void soundPlaceBy(int by) override { surface_->editor.panelElement.store((soundSon() + by) & 1, std::memory_order_relaxed); }
	bool takeSound(const std::string& path, std::string& why) override {
		const int l = soundSon();
		grainsCollect();
		GrainsIn* s = grainsRead(path, 1);
		if (!s) {
			why = "GRAINS reads WAV files only, and not this one";
			return false;
		}
		if (core().sonEngine(l) != canopee::E_GRAINS)
			askEngine_.store(l * 1000 + canopee::kInstruments.find(canopee::E_GRAINS, -1));  // before the file: grainsTake() waits for it
		delete grainsIn_[l].exchange(s, std::memory_order_acq_rel);
		if (l == 1 && core().combine() == canopee::CB_ONE)
			why = "SOUND 2 is silent while SOUND 1 plays alone";
		return true;
	}
	int appPlaying() const override { return surface_->seqShown.at.load(std::memory_order_relaxed); }
	bool appSeqOff() const override { return core().resting || (!core().seq.playing && surface_->seqWritten()); }  // (lot36)
	void appSeqOn() override {
		core().wakeTo = -1;
		core().resting = false;
		if (!core().seq.playing && !surface_->seqPend)
			surface_->seqToggle();
	}
	int appChord(int row, int degree, int* out) const override { return surface_->chordNotes(degree, row, context(), out); }
#endif
	core::StepTarget stepsTarget() const override { return pushcanopee::clipTarget(); }
	bool stepsCopy(core::StepClip& out, char* why, size_t whySize) override {
		(void) why;
		(void) whySize;
		return pushcanopee::clipCopy(*surface_, out);
	}
	bool stepsPaste(const core::StepClip& in, char* why, size_t whySize) override {
		(void) why;
		(void) whySize;
		return pushcanopee::clipPaste(*surface_, in);
	}
	// (souris) Copy, Paste, Double, Clear pattern (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN; }
	int patternCopied(bool) const override { return core::patternBoard<pushcanopee::PatternWhole>().steps(); }
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override { return pushcanopee::patternDo(*surface_, a, said, size); }

	// Automation (core/PlayWrite.hpp): what the encoders turn in the mode and on
	// the page shown, with ids of CANOPÉE's (pushcanopee::kAuto*).
#ifdef PUSHRACK_APP
	bool appParamTargets() const override { return false; }  // autoTarget(): numbers of its own
	int appTarget(const core::ModTarget& t) const override {
		using C = canopee::Canopee;
		using namespace pushcanopee;
		if (modNative(t)) {
			const C::LockTarget n = C::lockTarget(t.ref);
			if (n.kind != C::LK_NATIVE || n.layer < 0 || n.layer >= canopee::kLayers)
				return -1;
			const auto& s = core().sound;
			return s.a[n.layer].engine == n.engine || s.b[n.layer].engine == n.engine ? autoNativeId(n.layer, n.engine, n.index) : -1;  // an engine played
		}
		if (C::modIsLayer(t.ref)) {
			const int l = (t.ref - C::kModLayerRef) / 100, k = (t.ref - C::kModLayerRef) % 100, fx = C::fxOfMk(k);
			if (l >= canopee::kLayers)
				return -1;
			if (k < canopee::C_COUNT && fx < 0)
				return canopee::commonMapped(core().editedEngine(l), k) ? kAutoCommon + l * 100 + k : -1;
			return fx < 0 ? -1 : kAutoLayer + l * 100 + (fx == 8 ? 7 : fx == 7 ? 8 : fx);
		}
		switch (t.ref - C::kModMachineRef) {
			case C::MM_ENERGY: return kAutoGlobal;
			case C::MM_BALANCE: return kAutoGlobal + 1;
			case C::MM_SPLIT: return kAutoGlobal + 2;
			case C::MM_VELSPLIT: return kAutoGlobal + 3;
			default: return -1;
		}
	}
#endif
	int autoTarget(int encoder) const override { return surface_->autoTarget(encoder); }
	int learnOnly(int encoder) const override { return surface_->viewTarget(encoder); }
	// (corrmod) What MOD takes and has no lane (Octave, Semi, Detune, the insert, the echo's detail...).
	const core::ModTable* refTable() const override { return &pushcanopee::modTable(); }
	bool refShown(int i, char* out, size_t size) const override {
		const core::ModTable& t = pushcanopee::modTable();
		return t.valid(i) && core().targetName(t.t[i], out, size);
	}
	int refUnder(int encoder) const override { return surface_->modRefOf(encoder); }
	bool refGet(int ref, float& v) const override { return surface_->refGet(ref, v); }
	void refSet(int ref, float v) override { surface_->refSet(ref, v); }
	bool modPassUnder(int encoder) const override {  // ONDE's own links
		(void) encoder;
		return surface_->pageTab() == core::TAB_PLUS && surface_->engine() == canopee::E_ONDE;
	}
	bool playDirHas() const override { return true; }  // (reanalyse 4, manques) DIRECTION
	core::ChainLink* chainLinks(int& n) override {  // (reanalyse 4, manques) "?" chains
		n = static_cast<int>(sizeof(core().chain.link) / sizeof(core().chain.link[0]));
		return core().chain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(core().chain.link) / sizeof(core().chain.link[0]));
		return core::chainAnyDue(core().chain);
	}
	// (lot 0612, lcxl2) The Launch Control XL (core/XlPlay.hpp): the layer edited
	// (its Cutoff when its engine has one, its own reverb) and the morph A -> B
	// of the strip, with the ids of its automation.
	int xlOwnTarget(int knob) const override {
		const canopee::Canopee& c = core();
		const int l = c.focus;
		switch (knob) {
			case 0:
				if (surface_->lfSlot(l, canopee::C_CUTOFF) >= 0)  // (lot 7) the layer's filter, as on FILTRE
					return pushcanopee::kAutoLayer + l * 100 + surface_->lfSlot(l, canopee::C_CUTOFF);
				return canopee::commonMapped(c.editedEngine(l), canopee::C_CUTOFF) ? pushcanopee::kAutoCommon + l * 100 + canopee::C_CUTOFF : -1;
			case 1: return pushcanopee::kAutoGlobal + 0;
			case 2: return pushcanopee::kAutoLayer + l * 100 + 5;  // "Own Rvb" (canopee::Canopee::kFxNames)
			default: return -1;
		}
	}
	float autoRead(int target) const override { return surface_->autoRead(target); }
	void autoWrite(int target, float value) override {
		// (lot 7) The XL, a macro of the rack: a hand, as an encoder. A lane of the session of
		// before on that slot writes nothing (Canopee::oldCommon).
		if (const int l = surface_->autoHeld(target); l >= 0) {
			for (const core::AutoLane& lane : play_.bank.lane)
				if (lane.used() && lane.target == target)
					return;
			core().oldCommon[l] = false;
		}
		surface_->autoWrite(target, value);
	}
	int tempKept(int) const override { return TK_DATA; }  // (corrjeu) its targets are not its Rack params
	// A patch saved before 2026-11-03 may hold lanes whose id was cut to 16
	// bits (FX, Level, MACHINE, + ENGINE): they never moved anything and filled
	// the sixteen lanes. They are let go here; the good ones load as they were.
	void fromJson(json_t* rootJ) override {
		Instrument::fromJson(rootJ);
		for (core::AutoLane& l : play_.bank.lane)
			if (l.used() && !pushcanopee::Surface::autoValid(l.target))
				l.clear();
	}
	// Its targets are not its Rack params: (r2, bugs.md B2) their default and
	// their name from CANOPEE's own tables (the double tap, the macros' list).
	float autoDefault(int target) const override { return surface_->autoDefaultOf(target); }
	void autoName(int target, char* out, size_t size) const override { surface_->autoNameOf(target, out, size); }
	uint32_t undoStamp() const override { return core().undo.serial; }
	// Record: the note loop of every instrument in Note (it records the pads that
	// play and plays them back as Note pads, whatever the mode is then); in Clip,
	// Record is the sequence's (step record).
	// (lot 2012, record) Record is the sequence's in every mode: what the pads
	// play goes into the steps of the line edited (a sequence to edit, not a
	// loop of pad events). The free loop of Core stays on Shift + Record outside
	// Clip (CAPTURE: what the hands just played), and the loops of an old patch
	// play as they did (their pads are not recorded into the steps).
	core::RecordMode recordMode() const override { return core::RecordMode::Loop; }
	bool recordOwnNow() const override { return surface_->mode == pushcanopee::M_STEP || !shiftHeld() || surface_->c.seq.record; }
	// (lot 0812I, gestes2) In Clip, Quantize is the line's (charter § 14), as Record.
	bool quantizeOwnNow() const override { return surface_->mode == pushcanopee::M_STEP; }
#ifdef PUSHRACK_APP
	appcore::NoteGrid appNotes() const override { return {48 + 12 * surface_->octave, pushcanopee::kKeyRows, pushcanopee::kRowDegrees}; }
#endif
	bool loopPad(int row, int col) const override { return surface_->playsNotes(row, col); }
	void onLoopEvent(const PushEvent& e) override {
		machine::Context c = context();
		core().recordMute = true;  // (lot 2012, record) the loop plays them: not written into the steps
		if (e.type == PushEvent::Type::PadDown)
			surface_->playPad(e.row, e.col, e.value, c, core().machineNow(currentTick()), e.note);
		else if (e.type == PushEvent::Type::PadUp)
			surface_->releasePad(e.row, e.col, c);
		core().recordMute = false;
	}
	int latchState() const override { return surface_->latch ? 1 : 0; }
	bool latchShown() const override { return surface_->latch || (core().arp.on && core().arp.latch); }  // (lot36)
	void latchOff() override {
		surface_->latch = false;
		surface_->releaseLatched(context());
		if (core().arp.latch) {
			core().arp.latch = false;
			core().allNotesOff();
		}
	}
	// The LIVE page (core/Live.hpp): the eight encoders of Note, for Push
	// Core's console and the panel.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &core().liveSet; }  // page 2 of Core's deck (core/Live.hpp)
	core::ModIn* modGesture() override { return &core().mod; }  // (2026-11-05) MOD by gesture
	/// (lot1512 liste) Cutoff (Reso, Env Amt, an envelope...) of an engine that has none
	/// (the DX7: no filter): "idle" on CV IN, '-' on ROUTES, as an insert not chosen.
	bool modTargetIdle(const core::ModTable& table, int index) const override {
		return table.valid(index) && core().modRefDeadSlot(table.t[index].ref) >= 0;
	}
	/// (parnote) The sources per note: the settings the engine that plays reads voice by voice.
	bool modHasNotes() const override { return true; }
	bool modTargetNote(const core::ModTable& table, int index, int) const override { return table.valid(index) && core().noteRefTakes(table.t[index].ref); }
	void liveTurn(int slot, int delta, bool fine) override { surface_->liveEncoder(slot, delta, fine, context()); }
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}
	void latchToggle() override {
		surface_->latch = !surface_->latch;
		if (!surface_->latch)
			surface_->releaseLatched(context());
	}
	// The Browse button (core/Browse.hpp): the whole library, by category then
	// by machine (a page is one category of one machine).
	// (ultime) Each page of eight: "? DICE" first (a sound of the page's category,
	// any engine), then seven sounds of the library (PushCanopee.hpp browseLibOf).
	int browseCount() const override { return surface_->browseListCount(); }
	int browseCurrent() const override { return surface_->browseHome(); }  // (v6 textures) POLLEN: on GRAINS' sounds
	const char* browseWhat() const override { return surface_->browseWhere(); }  // (2026-11-05) "SOUND>S2"...
	bool browseGap(int index) const override { return surface_->browseLibOf(index) == -2; }
	// (lot 0812C genre) The genres of a sound of the library (canopee/Genres.hpp):
	// its name, its own GEN style, else its category's. The DICE have none.
	static constexpr int kGenreRoom = canopee::Library::kRoom;  // (moteurs 5) 400 before: the sounds after had no genre
	uint32_t genres_[kGenreRoom] = {};
	uint32_t browseGenres(int index) const override {
		const int i = surface_->browseLibOf(index);
		return i >= 0 && i < kGenreRoom ? genres_[i] : 0u;
	}
	int browseGenreOfGen() const override { return core::genreOfStyleNow(canopee::kGenStyleNames, canopee::GS_COUNT, core().lines.style); }
	void browseGenrePick(int g) override {
		const int st = core::genreStyleFor(g, canopee::kGenStyleNames, canopee::GS_COUNT, core().lines.style);
		if (st < 0 || st == core().lines.style)
			return;
		core().lines.style = static_cast<uint8_t>(st);
		surface_->guide.say("GEN style: %s", canopee::kGenStyleNames[st]);
	}
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const override {
		int i = surface_->browseLibOf(index);
		if (i == -1) {
			std::snprintf(id, idSize, "?");
			int cat = surface_->browsePageCategory(index / core::Browse::kPage);
			std::snprintf(name, nameSize, "? DICE %.7s", cat >= 0 ? canopee::kCategoryNames[cat] : "");
			return;
		}
		if (i < 0) {
			if (idSize)
				id[0] = 0;
			if (nameSize)
				name[0] = 0;
			return;
		}
		const canopee::LibraryItem& it = core().library.item[i];
		std::snprintf(id, idSize, "%.4s", it.machine == canopee::kOwnMachine ? "CNP" : core().infoOfSound(it.machine, it.index).tag);
		surface_->itemName(i, name, nameSize);
	}
	void browsePageName(int page, char* out, size_t size) const override {
		int i = surface_->browseLibOf(page * core::Browse::kPage + 1);
		if (i < 0) {
			if (size)
				out[0] = 0;
			return;
		}
		const canopee::LibraryItem& it = core().library.item[i];
		std::snprintf(out, size, "%s %s", canopee::kCategoryNames[it.category],
		              it.machine == canopee::kOwnMachine ? "CANOPEE" : core().infoOfSound(it.machine, it.index).label);
	}
	void browseLoad(int index) override {
		int i = surface_->browseLibOf(index);
		if (i == -1)
			surface_->browseDice(index / core::Browse::kPage, shiftHeld());
		else if (i >= 0)
			surface_->loadItem(i, shiftHeld());  // (2026-11-05) Shift = this sound alone; (v1 coherence) = "with all": the whole machine
	}
	// The Device button: the eight tabs of the unified charter (core/Tabs.hpp),
	// drawn and turned by CANOPEE; "+" is the pages of the engine edited.
	int ownDevicePages() const override { return surface_->devicePages(); }
	int ownDevicePageShown() const override { return surface_->devicePageShown(); }
	void ownDevicePage(int page) override {
		// (ultime v2_b) Add Effect on FX SEND/DUCK: the insert of Core's channel (Shift: INSERT 2).
		if (page == 0xFD && surface_->addEffectCore(shiftHeld())) {
			askChannelInsert(surface_->channelInsertAsk == 2 ? 1 : 0);
			surface_->channelInsertAsk = 0;
			return;
		}
		surface_->devicePage(page);
	}
	const core::TabSet* deviceTabs() const override { return &surface_->tabs; }
	/// (dekel vue) FX REVERB/ECHO/DUCK up: Device = CORE FX (core/SharedFxPage.hpp).
	int sendDuckPage() const override { return surface_->tabs.page(core::TAB_FX, pushcanopee::kFxSendSub); }
	// Twinned (core/Twin.hpp, 2026-11-03): CHANT next door shows CANOPEE's own
	// FILTRE (Cutoff, Reso, Env Amt), AMPLI (the envelope, Level) and FX 1/3,
	// of the layer edited, as its pages do (the common controls move every
	// target of the engine together).
	/// What encoder `enc` of twin tab `t` is: a common slot (>= 0), an FX (-1 - k), or none (-100).
	static int twinControl(int t, int enc) {
		if (t == 0)
			return enc < 3 ? pushcanopee::C_CUTOFF + enc : -100;
		if (t == 1)
			return enc < 4 ? pushcanopee::C_ATTACK + enc : enc == 4 ? -1 - 8 : -100;
		if (t == 2)
			return enc < 8 ? -1 - enc : -100;
		return -100;
	}
	// (ultime) FX has three sub-pages for the twin: FX 1, SEND/DUCK (the sends to
	// Core's reverb / echo, the Duck in detail), INSERT (the effect, MIX,
	// POSITION, its main settings), of the sound CHANT aims at.
	static constexpr int kTwinFxSend = 1, kTwinFxInsert = 2;
	int twinSubs(int t, char* pageName, int sub, size_t nameSize) const override {
		if (pageName && nameSize)
			std::snprintf(pageName, nameSize, "%s", t == 0 ? "FILTER" : t == 1 ? "AMP" : t == 2 ? (sub == kTwinFxSend ? core::kSendDuckPageName : sub == kTwinFxInsert ? "INSERT" : "FX") : "");
		return t == 2 ? 3 : (t >= 0 && t < core::kTwinTabs ? 1 : 0);
	}
	bool twinCell(int t, int sub, int enc, core::TwinCell& cell) const override {
		cell = core::TwinCell();
		if (t == 2 && sub == kTwinFxSend)
			return surface_->twinSendCell(enc, cell);
		if (t == 2 && sub == kTwinFxInsert)
			return surface_->twinInsertCell(enc, cell);
		int k = sub == 0 ? twinControl(t, enc) : -100;
		const pushcanopee::Surface& s = *surface_;
		int l = s.c.linkLayer();  // (final) the sound edited, or the one CHANT aims at (setLinkEntry)
		const int e = s.c.editedEngine(l);
		if (k >= 0 && s.lfSlot(l, k) >= 0)
			k = -1 - s.lfSlot(l, k);  // (lot 7) the layer's filter takes it
		if (k >= 0) {
			if (s.c.commonEmpty(l, s.c.editSnap(l), k))
				return false;
			cell.on = true;
			std::snprintf(cell.name, sizeof(cell.name), "%s", pushcanopee::kCommonLabels[k]);
			pushcanopee::commonValue(s.c.hostOf(l, e), k, cell.value, sizeof(cell.value));
			cell.norm = s.commonShown(l, k);
			return true;
		}
		if (k == -100)
			return false;
		int fx = -1 - k;
		float lo, hi;
		bool st;
		canopee::Canopee::fxRange(fx, lo, hi, st);
		const canopee::LayerSettings& L = s.c.sound.layer[l];
		cell.on = true;
		std::snprintf(cell.name, sizeof(cell.name), "%s", canopee::Canopee::kFxNames[fx]);
		pushcanopee::Surface::fxText(fx, canopee::Canopee::fxGet(L, fx), cell.value, sizeof(cell.value));
		cell.norm = math::clamp(canopee::Canopee::fxNorm(L, fx), 0.f, 1.f);
		cell.positions = static_cast<int16_t>(st ? std::lround(hi - lo) + 1 : 0);
		return true;
	}
	void twinSet(int t, int sub, int enc, float norm) override {
		pushcanopee::Surface& s = *surface_;
		if (t == 2 && sub == kTwinFxSend) {
			s.twinSendSet(enc, norm);
			return;
		}
		if (t == 2 && sub == kTwinFxInsert) {
			s.twinInsertSet(enc, norm);
			return;
		}
		int k = sub == 0 ? twinControl(t, enc) : -100;
		const int l = s.c.linkLayer();  // (final) the sound edited, or the one CHANT aims at
		if (k >= 0 && s.lfSlot(l, k) >= 0)
			k = -1 - s.lfSlot(l, k);  // (lot 7)
		if (k >= 0) {
			if (pushcanopee::commonMapped(s.c.editedEngine(l), k))
				s.commonSet(l, k, norm);
		}
		else if (k != -100)
			canopee::Canopee::fxSetNorm(s.c.sound.layer[l], -1 - k, norm);
	}
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_->legend(l, shiftLayer, context());
		return !l.empty();
	}

	// The bank of its own (User, core/UserBank.hpp): the sound (both layers, A
	// and B) with what its engines hold that is no param (the PPG's table, the
	// chord memories, the CZ's memories), in <Rack user folder>/PushRack/user/Canopee/.
	const char* userFolder() const override { return variant_ == pushcanopee::VAR_POLLEN ? "Pollen" : variant_ == pushcanopee::VAR_SOURCE ? "Source" : "Canopee"; }
	void userCapture() override { surface_->userCapture(); }
	json_t* userEncode() override {
		json_error_t err;
		return json_loads(core().userToJson(surface_->userSnap).c_str(), 0, &err);
	}
	bool userDecode(json_t* rootJ) override {
		char* text = json_dumps(rootJ, 0);
		if (!text)
			return false;
		bool ok = core().userFromJson(text, surface_->userIn);
		free(text);
		return ok;
	}
	void userApply() override { surface_->userApply(); }

	// The eight scenes, for Push Session (core/Shared.hpp, PatternLink): its own
	// rule is the next bar while Core runs.
	int patternCount() const override { return canopee::Canopee::kScenes; }
	int currentPattern() const override { return core().resting ? -1 : core().scene; }
	int queuedPattern() const override { return core().sceneWaiting(); }
	int64_t chainTicksLeft() const override { return core().chainLeft(); }  // (corrjeu) LAST
	uint32_t usedPatterns() const override { return core().scenesUsed(); }
	void selectPattern(int p) override { core().sessionScene(p, running()); }
	// "Nothing" in a scene (2026-11-02): the arpeggio and the sequence stop; it
	// plays with no scene called too, so it says itself when it is silent.
	bool patternStops() const override { return true; }
	void stopPattern() override { core().rest(); }
	bool patternSilent() const override { return core().resting; }
	void launchPattern(int p) override {
		syncRate();
		core().launchSceneOnBar(p, currentTick(), context());
		syncRate();
	}
	// --- FREEZE (core/MachineFreeze.hpp, 22/11) ----------------------------------------
	bool freezeHas() const override { return true; }
	/// The sequence that plays (and LOWER's line: their common multiple), at
	/// RATE, over the passes of its A:B conditions (lot0212); nothing sequenced
	/// (the arpeggiator, the hands): one bar.
	int64_t freezeLoopTicks() const override { return surface_->freezeLoopTicks(); }
	/// (lot0212) A route of MOD on the routes' LFO.
	void freezeMods(core::FreezeMods& m) const override { surface_->freezeMods(m); }

	// RATE (core/Rate.hpp): Double held + scene button, or Device > MACHINE, encoder 7.
	int rateParam() const override { return RATE_PARAM; }
	int ratePlaying() const override { return core().rateClock.rate; }
	/// The RATE param and the machine's: a move of either is the other's.
	void syncRate() {
		float v = params[RATE_PARAM].getValue();
		if (v != rateSeen_)
			core().rateKnob = core::rateOf(v);
		else if (core::rateOf(v) != core().rateKnob)
			params[RATE_PARAM].setValue(static_cast<float>(core().rateKnob));
		rateSeen_ = params[RATE_PARAM].getValue();
	}
	// A rack transition and the rack energy (charte_transitions.md): wired to
	// Push Core at the merge.
	void transition(int kind, float progress) { surface_->transition(kind, progress); }
	void rackEnergy(float offset) { surface_->rackEnergy(offset); }
	// A Push Chords, a CHANT, a ROSEE next door plays it with no cable (core/NoteLink.hpp).
	int linkVoices() const override { return 16; }
	const char* linkTag() const override { return variant_ == pushcanopee::VAR_POLLEN ? "PLLN" : variant_ == pushcanopee::VAR_SOURCE ? "SRCE" : "CNPE"; }

	void onFocusChanged(bool focused) override {
		if (!focused)
			surface_->releaseAll(context());
	}
	void onPushEvent(const PushEvent& e) override {
		surface_->takeFree = play_.takeFree;  // (lot 1212, longueurs) Fixed Length + Record
		surface_->browseOpen = browse_.open;
		const unsigned undoWas = core().undo.serial;
		surface_->onEvent(e, context(), core().machineNow(currentTick()));
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			core().undo.dropIdle(undoWas, [this](auto& s) { core().capture(s); });
		// The pads of the list asked to take it somewhere (a category, a machine).
		if (surface_->browseJump >= 0 && browse_.open) {
			if (browse_.filtered()) {  // (lot 0812C genre) a category, a machine: places of the whole list
				browse_.genre = -1;
				Sounds all(this);
				browse_.buildView(all);
			}
			browse_.cursor = surface_->browseOfLib(surface_->browseJump);  // (ultime) a place of the list with its DICE
			browse_.page = browse_.cursor / core::Browse::kPage;
			browse_.moved = true;
		}
		surface_->browseJump = -1;
	}
	void onTick(int64_t tick) override {
		syncRate();
		surface_->barTick(tick);  // (ultime) a GEN / MUTATE waiting for the bar lands before it plays
		core().seq.feel = core().seqLo.feel = core().seqMel.feel = feelParams(0xCA70Eu, canopee::kGenStyleNames[core().lines.style % canopee::GS_COUNT]);  // (lot1512 son, 5) its style  // (2026-11-17, SONS3 jeu) HUMAN; (lot1512 liste) + MELODY
		core().seq.dir = core().seqLo.dir = core().seqMel.dir = playDir();  // (reanalyse 4, manques) DIRECTION
		core().seqLo.feelLane = 1;
		core().notesOff = notesOff.load(std::memory_order_relaxed);  // (corr2 melodie, M1) the step of the bar knows it
		core().onTick(tick, context());
		syncRate();  // a scene that landed brought its RATE
	}
	// Rack transitions and rack ENERGY of the Session page (core/Transition.hpp).
	void onTransition(int kind, float progress) override { surface_->transition(kind, progress); }
	void onRackEnergy(float offset) override { surface_->rackEnergy(offset); }
	// (2026-11-05) wave 4: the rack crossfader (core/RackXfade.hpp): the sound
	// of what plays slides to the sound of its scene in rack scene B.
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override { surface_->rackXfade(pattern, x); }
	void onRackXfadeEnd(int how) override { surface_->rackXfadeEnd(how); }
	// (2026-11-05, the charter § live 4 and 2) The rack FILL; Select + a scene of Session.
	void onRackFill(bool on) override { surface_->rackFill(on); }
	bool reloadStoredScene(int scene) override { return surface_->reloadStoredScene(scene, running()); }
	// (lot 0812) Duplicate + a rack scene on the Session page: a real copy.
	bool rackCopyHas() const override { return true; }
	bool rackCopyFromHas() const override { return true; }
	void rackCopySceneFrom(int from, int to) override {
		core().copyScene(from, to);  // Same stored sound, lines, chain and Undo as Duplicate.
	}
	void rackClearScene(int scene) override {
		core().clearScene(scene);
	}
#ifdef PUSHRACK_APP
	bool appEmptyPlays() const override { return false; }  // (lot36) a new block of the arrangement
	void appSceneBlank(int scene) override { core().blankScene(scene); }
#endif
	void rackCopyScene(int scene) override {
		canopee::Canopee& c = core();
#ifdef PUSHRACK_APP
		c.copyPlaying(scene);
#else
		if (c.scene >= 0 && c.scene != scene && c.sceneUsed(c.scene))
			c.copyScene(c.scene, scene);  // as PushCanopee's Duplicate + scene
#endif
	}
	void onTransportReset() override { core().onTransportReset(); }
	void onHush() override {  // (lot36) as Shift + Delete, LATCH and the arpeggio's off too; the sequence plays on
		surface_->latch = false;
		core().arp.latch = false;
		onPanic();
		core().hush(true);
	}
	void onPanic() override {  // LATCH let go, the echoes, the reverbs and the inserts emptied
		surface_->releaseLatched(context());
		core().hushHosts(true);
		for (auto& L : core().layer) {
			L.fx.clear();
			L.ins.flush();
		}
	}
	// --- (v3 POLLEN) GRAINS' memory ---------------------------------------------------------
	// A WAV loaded from the menu into a sound's GRAINS (FROM = FILE), or a frozen
	// cloud / a file read back from the patch's storage: decoded on the UI thread,
	// copied into the engine's memory on the audio thread (no allocation there),
	// the decoded file handed back to the UI thread to free.
	struct GrainsIn {
		std::vector<int16_t> mem;  // the engine's own size: the two change places (corrlis)
		int frames = 0;
		float rate = 48000.f;
		int kind = 0;  // 1 = a file, 2 = a frozen cloud, 3 = one held by the kept FREEZE (lot 0812B)
	};
	std::atomic<GrainsIn*> grainsIn_[canopee::kLayers] = {};
	std::atomic<GrainsIn*> grainsTrash_[canopee::kLayers] = {};
	pollen::Engine& grainsOf(int l) { return static_cast<canopee::PollenHost&>(core().hostOf(l, canopee::E_GRAINS)).e; }
	void grainsCollect() {
		for (int l = 0; l < canopee::kLayers; l++)
			delete grainsTrash_[l].exchange(nullptr, std::memory_order_acq_rel);
	}
	/// UI thread: a WAV decoded and put as the engine's memory has it (nullptr: not a sound file).
	static GrainsIn* grainsRead(const std::string& path, int kind) {
		grain::Sample s;
		if (!grain::WavIO::read(path, s) || s.frames <= 0)
			return nullptr;
		auto* in = new GrainsIn;
		in->kind = kind;
		in->rate = s.rate;
		in->frames = std::min(static_cast<int>(s.frames), pollen::kMemFrames);
		const float rate = APP && APP->engine ? APP->engine->getSampleRate() : 48000.f;
		in->mem.assign(2u * std::max(in->frames, pollen::framesFor(rate)), 0);
		for (int i = 0; i < 2 * in->frames; i++)
			in->mem[i] = static_cast<int16_t>(std::lround(clamp(s.data[i], -1.f, 1.f) * 32767.f));
		return in;
	}
	/// UI thread: a WAV file into SON `l`'s GRAINS (false: not a sound file).
	bool grainsLoad(int l, const std::string& path, bool file = true, bool held = false) {
		grainsCollect();
		GrainsIn* s = grainsRead(path, file ? 1 : (held ? 3 : 2));
		if (!s)
			return false;
		delete grainsIn_[l].exchange(s, std::memory_order_acq_rel);
		return true;
	}
	/// The audio thread: a file waiting goes into the engine.
	void grainsTake() {
		for (int l = 0; l < canopee::kLayers; l++) {
			if (!grainsIn_[l].load(std::memory_order_acquire))
				continue;  // (corr3) nothing waits: no locked exchange at each sample (as below)
			if (askEngine_.load(std::memory_order_relaxed) >= 0)
				continue;  // (sons) GRAINS asked with it: takePanelAsks() first
			if (grainsTrash_[l].load(std::memory_order_acquire))
				continue;  // the one of before not collected yet (corrlis: nothing freed here)
			GrainsIn* s = grainsIn_[l].exchange(nullptr, std::memory_order_acq_rel);
			if (!s)
				continue;
			pollen::Engine& g = grainsOf(l);
			const float freezeWas = g.v[pollen::P_FREEZE];
			g.restoreSwap(s->mem, s->frames, s->rate, s->kind == 1);
			if (s->kind == 3)  // (lot 0812B) held by the kept FREEZE gesture: the setting stays as saved
				g.v[pollen::P_FREEZE] = freezeWas;
			core().sync(l);
			grainsTrash_[l].store(s, std::memory_order_release);
		}
	}
	static std::string grainsFile(const std::string& dir, int l, bool file) {
		return system::join(dir, string::f("grains%d_%s.wav", l + 1, file ? "file" : "frozen"));
	}
	/// (lot 0812B) The cloud held by FREEZE kept (Shift + pad), the setting off.
	static std::string grainsHeldFile(const std::string& dir, int l) {
		return system::join(dir, string::f("grains%d_held.wav", l + 1));
	}
	/// What a sound's GRAINS keeps with the patch: a file, or a cloud frozen (FREEZE on).
	int grainsKeeps(int l) {
		pollen::Engine& g = grainsOf(l);
		if (g.memFrames() <= 0)
			return 0;
		if (g.iv(pollen::P_FROM) == pollen::kFromFile && g.fileLoaded)
			return 1;
		if (g.iv(pollen::P_FROM) > pollen::kFromSeed && g.iv(pollen::P_FREEZE) == 1)
			return 2;
		// (lot 0812B) FREEZE kept on POLLEN (the gesture): its cloud with the patch too
		if (g.iv(pollen::P_FROM) > pollen::kFromSeed && surface_->variant == pushcanopee::VAR_POLLEN && (surface_->gestKept & vox::PG_FREEZE))
			return 3;
		return 0;
	}
	/// UI thread: what GRAINS holds into `dir` (one file a SON at most; the others removed).
	core::SavedAudio grainsSaved_[canopee::kLayers];  // (corrlis)
	/// `patch`: the patch's own folder, where a file that holds the same sound stays as it is.
	bool grainsWrite(const std::string& dir, bool patch) {
		bool ok = true;
		for (int l = 0; l < canopee::kLayers; l++) {
			// (corrlis, S1) Read from a file and not taken by the audio thread yet (the
			// module bypassed): that one. A sound that waits with none: none.
			std::unique_ptr<GrainsIn> wait(grainsIn_[l].exchange(nullptr, std::memory_order_acq_rel));
			const int k = wait ? wait->kind : (soundReady_.load(std::memory_order_acquire) ? 0 : grainsKeeps(l));
			const std::string files[4] = {"", grainsFile(dir, l, true), grainsFile(dir, l, false), grainsHeldFile(dir, l)};  // (lot 0812B) + held
			for (int f = 1; f <= 3; f++)
				if (f != k)
					system::remove(files[f]);
			if (k == 0)
				continue;
			pollen::Engine& g = grainsOf(l);
			grain::Sample s;
			const int n = wait ? wait->frames : g.memFrames();
			const std::vector<int16_t>& mem = wait ? wait->mem : g.mem;
			uint64_t key = core::soundKey(mem.data(), std::min(mem.size(), static_cast<size_t>(n) * 2) * sizeof(int16_t));
			key = core::soundKeyWith(core::soundKeyWith(key, wait ? wait->rate : (k == 1 ? g.fileRate : g.captureRate)), wait || k == 1 || g.filled < g.ringFrames ? 0 : g.write);
			if (patch && grainsSaved_[l].holds(files[k], key)) {
				if (wait)
					grainsIn_[l].store(wait.release(), std::memory_order_release);
				continue;
			}
			s.ensureCapacity(n);
			s.frames = n;
			s.rate = wait ? wait->rate : (k == 1 ? g.fileRate : g.captureRate);
			for (int i = 0; i < n; i++)
				if (wait) {
					s.data[2 * i] = wait->mem[2 * i] * (1.f / 32767.f);
					s.data[2 * i + 1] = wait->mem[2 * i + 1] * (1.f / 32767.f);
				}
				else
					g.memFrame(i, s.data[2 * i], s.data[2 * i + 1]);
			const bool wrote = grain::WavIO::write(files[k], s);
			ok = wrote && ok;
			if (patch)
				grainsSaved_[l].wrote(files[k], key, wrote);
			if (wait)
				grainsIn_[l].store(wait.release(), std::memory_order_release);  // (only this thread fills it)
		}
		return ok;
	}
	int setAudio() override {  // (corrlis, S3) a set holds the file or the frozen cloud of GRAINS
		for (int l = 0; l < canopee::kLayers; l++)
			if (grainsIn_[l].load(std::memory_order_acquire) || grainsKeeps(l) > 0)
				return 2;
		return 1;
	}
	std::unique_ptr<GrainsIn> grainsStaged_[canopee::kLayers];
	bool setTakesWrite(const std::string& dir) override {
		if (setAudio() == 2)
			system::createDirectories(dir);
		return grainsWrite(dir, false);
	}
	bool setTakesStage(const std::string& dir) override {
		for (int l = 0; l < canopee::kLayers; l++) {
			grainsStaged_[l].reset();
			for (int k = 1; k <= 3; k++) {
				std::string path = k == 3 ? grainsHeldFile(dir, l) : grainsFile(dir, l, k == 1);
				if (system::isFile(path))
					if (GrainsIn* in = grainsRead(path, k))
						grainsStaged_[l].reset(in);
			}
		}
		return true;
	}
	void setTakesCommit() override {
		grainsCollect();
		for (int l = 0; l < canopee::kLayers; l++)
			delete grainsIn_[l].exchange(grainsStaged_[l].release(), std::memory_order_acq_rel);
	}
	void onSave(const SaveEvent& e) override {
		Module::onSave(e);
		grainsCollect();
		std::string dir = setAudio() == 2 ? createPatchStorageDirectory() : getPatchStorageDirectory();
		if (!dir.empty())
			grainsWrite(dir, true);
	}
	~Canopee() override {
		neurotable::Worker::get().remove(&core().ondeSent.shelf);  // (lot2012 atelier4)
		canopee::FirstLevelWorker::get().remove(&surface_->firstLevel);  // (lot2012 premiere)
	}
	/// (1.7) SEND of ATELIER: its two sounds, each turned to ONDE.
	int sendPlaces() const override { return canopee::kLayers; }
	void sendPlace(int i, core::SendPlace& p) const override {
		p.set(i, surface_->sendKind(), core::SW_ONDE, "SOUND", i + 1, "S");
		p.holds(i == 1 && core().combine() == canopee::CB_ONE ? "" : core().sonInfo(i).name);
	}
	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		surface_->sendId = id;
		neurotable::Worker::get().add(&core().ondeSent.shelf);  // (lot2012 atelier4) ATELIER's tables
		canopee::FirstLevelWorker::get().add(&surface_->firstLevel);  // (lot2012 premiere) a sound drawn, heard apart
		std::string dir = getPatchStorageDirectory();
		if (dir.empty())
			return;
		for (int l = 0; l < canopee::kLayers; l++)
			for (bool f : {true, false}) {
				std::string path = grainsFile(dir, l, f);
				if (system::isFile(path))
					grainsLoad(l, path, f);
			}
		for (int l = 0; l < canopee::kLayers; l++) {  // (lot 0812B) a cloud held by FREEZE kept
			std::string path = grainsHeldFile(dir, l);
			if (system::isFile(path))
				grainsLoad(l, path, false, true);
		}
	}
	void onRemove(const RemoveEvent& e) override {
		neurotable::Worker::get().remove(&core().ondeSent.shelf);  // (lot2012 atelier4)
		canopee::FirstLevelWorker::get().remove(&surface_->firstLevel);  // (lot2012 premiere)
		Instrument::onRemove(e);
		for (int l = 0; l < canopee::kLayers; l++) {
			delete grainsIn_[l].exchange(nullptr, std::memory_order_acq_rel);
			delete grainsTrash_[l].exchange(nullptr, std::memory_order_acq_rel);
		}
	}

	void prepareClouds(float rate) {
		for (int l = 0; l < canopee::kLayers; ++l)
			grainsOf(l).prepareMemory(rate);
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		prepareClouds(e.sampleRate);
		Module::onSampleRateChange(e);
		// The engines allocate when the rate changes (some of their lines): here,
		// outside process(), not on the audio thread.
		core().setSampleRate(e.sampleRate);
	}

	/// The amounts of MOD 1-4: the knob moved = the machine's; the machine's
	/// moved (the Push, Undo) = the knob.
	void syncModAmounts() {
		canopee::Canopee& c = core();
		for (int i = 0; i < core::kModIns; i++) {
			float v = params[MODAMT_PARAM + i].getValue();
			if (v != modAmountSeen_[i])
				c.mod.a.amount[i] = v;
			else if (c.mod.a.amount[i] != v)
				params[MODAMT_PARAM + i].setValue(c.mod.a.amount[i]);
			modAmountSeen_[i] = params[MODAMT_PARAM + i].getValue();
		}
	}

	/// What the mouse asked on the panel (the audio thread).
	void takePanelAsks() {
		canopee::Canopee& c = core();
		// (corr3) read first: an exchange locks the bus, and there is almost never an ask
		auto take = [](std::atomic<int>& x) { return x.load(std::memory_order_relaxed) < 0 ? -1 : x.exchange(-1); };
		int a = take(askEngine_);
		if (a >= 0) {
			const int son = a / 1000, i = a % 1000;  // SON 1 / SON 2 (2026-11-04), an entry of kInstruments
			c.editSon(son);
			int l = c.focus;
			if (c.editedInstrument(l) != i) {
				c.keep("engine");
				surface_->takeInstrument(l, i);
			}
			else
				c.wakeLayer(l);  // (2026-11-05) SON 2 in 1 SON: prepared, not heard
			surface_->engineChanged();
		}
		int f = take(askFocus_);
		if (f >= 0 && f < canopee::kLayers) {
			c.editSon(f);
			surface_->engineChanged();
		}
		int s = take(askSound_);
		if (s >= 0)
			surface_->loadItem(s);
		int w = take(askWords_);
		if (w >= 0 && w < voix::kMine) {  // (lot 21) the sound edited, else the other one, if it talks
			for (int l : {c.focus, 1 - c.focus}) {
				if (l < 0 || l >= canopee::kLayers)
					continue;
				canopee::Host& h = c.hostOf(l, c.editedEngine(l));
				const int p = h.phraseParam();
				if (p < 0)
					continue;
				const float to = static_cast<float>(voix::kPhraseCount + w);
				if (h.get(p) != to) {
					c.keep("phrase");
					c.locksAside();
					h.set(p, to);
					c.sync(l);
					c.locksBack();
				}
				break;
			}
		}
		int sc = take(askScene_);
		if (sc >= 0) {
			c.callScene(sc, false, true);
			surface_->engineChanged();
		}
		if (askInit_.load(std::memory_order_relaxed) && askInit_.exchange(false)) {
			c.allNotesOff();
			c.loadSound(c.initSound(), "init");
			surface_->engineChanged();
		}
		if (askEmpty_.load(std::memory_order_relaxed) && askEmpty_.exchange(false))
			surface_->startEmpty();  // (2026-11-05) Initialize: empty
	}

	// (réanalyse 4) A Push Keybed against CANOPEE, its guest (core/Guests.hpp)
	// with "Play as a layer of CANOPEE" on: it sounds every note CANOPEE
	// sounds (the hand, the arpeggiator, the sequence, a driver), with its own
	// samples, as one more layer on its own channel. Its switch is on the
	// Keybed (Instrument::layerHost()); here the notes go into its note link.
	int64_t layerSeen_[2] = {-2, -2};
	Instrument* layerInst_[2] = {nullptr, nullptr};
	core::NoteFrame layerFrame_;
	int layerTick_ = 0;
	void keybedLayer(const ProcessArgs& args, const canopee::Canopee& c) {
		Module* side[2] = {leftExpander.module, rightExpander.module};
		bool any = false;
		for (int s = 0; s < 2; s++) {
			int64_t there = side[s] ? side[s]->id : -1;
			if (there != layerSeen_[s]) {
				layerSeen_[s] = there;
				layerInst_[s] = side[s] && side[s]->model && side[s]->model->slug == "Keybed" ? dynamic_cast<Instrument*>(side[s]) : nullptr;
			}
			any = any || (layerInst_[s] && layerInst_[s]->layerHost() == id);
		}
		if (!any)
			return;
		// The notes sounding, every 16 samples (at most eight, the lowest first).
		if (++layerTick_ >= 16) {
			layerTick_ = 0;
			guests::soundingFrame(c.refs, c.velOf, layerFrame_);
		}
		for (int s = 0; s < 2; s++)
			if (layerInst_[s] && layerInst_[s]->layerHost() == id)
				layerInst_[s]->noteLink.write(args.frame, id, layerFrame_, core::NoteLink::Chords, "CANOPEE");
	}

	void processAudio(const ProcessArgs& args) override {
		canopee::Canopee& c = core();
		if (c.keyHold > 0)
			c.keyHold--;
		machine::Context ctx = context();
		c.notesOff = notesOff.load(std::memory_order_relaxed);  // (corr2 melodie, M1) Core's musical mute, before any note
		surface_->runningNow = ctx.running;  // (ultime) a GEN waiting for a bar that will not come lands at once
		surface_->advance(args.sampleTime);
		if (args.sampleRate != c.sampleRate)
			c.setSampleRate(args.sampleRate);  // as the instruments do: once, when the rate changes
		c.bpm = transport().bpm.load(std::memory_order_relaxed);
		if (soundReady_.load(std::memory_order_acquire)) {
			c.keepMuted = true;  // (corr 2212) no Undo entry: Undo after a set gave the old sound back
			c.loadSound(*pendingSound_, "patch");
			c.keepMuted = false;
			soundReady_.store(false, std::memory_order_release);
			surface_->engineChanged();
		}
		else
			grainsTake();  // (v3 POLLEN) after the patch's sound: FROM and FREEZE are the file's
		if (int n = legacyNotice_.load(std::memory_order_relaxed) ? legacyNotice_.exchange(0) : 0)
			flash("OLD PATCH: %d SOUNDS > 2", n);  // the others kept in the patch (2026-11-04 fix)
		if (extrasReady_.load(std::memory_order_acquire)) {
			for (int l = 0; l < canopee::kLayers; l++)
				if (pendingHasExtras_[l])
					c.applyExtras(l, pendingExtras_[l]);
			extrasReady_.store(false, std::memory_order_release);
		}
		if (levelReady_.load(std::memory_order_acquire)) {
			c.levelLoad(pendingLevel_.c_str());
			levelReady_.store(false, std::memory_order_release);
		}
		if (presetReady_.load(std::memory_order_acquire)) {
			{
				// pendingLayer_ is SON 1 / SON 2 (2026-11-04): its layer and snapshot for the import.
				int focus = c.focus;
				bool editB = c.editB;
				c.editSon(pendingLayer_);
				c.applyPreset(c.focus, pendingEngine_, pendingValues_);
				c.focus = focus;
				c.editB = editB;
			}
			presetReady_.store(false, std::memory_order_release);
			surface_->engineChanged();
		}
		takePanelAsks();
		// A target / source chosen by right click (the UI thread), with its Undo.
		surface_->takeModAsk();
		// The steps edited with the mouse (the panel's sequencer), each with its Undo.
		surface_->takePanelEdits(ctx);
		// The editor of the panel (core/Editor.hpp): values, locks, inserts,
		// amounts, buttons, scenes, each with its Undo; SAVE = User.
		surface_->takeEditorAsks(ctx);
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
		syncModAmounts();
		// The morph slider and the strip move the same value; MORPH CV adds to it.
		float m = params[MORPH_PARAM].getValue();
		if (m != morphSeen_)
			c.morphTarget = m;
		else if (m != c.morphTarget)
			params[MORPH_PARAM].setValue(c.morphTarget);
		morphSeen_ = params[MORPH_PARAM].getValue();
		c.morphCv = inputs[MORPH_INPUT].isConnected() ? clamp(inputs[MORPH_INPUT].getVoltage() / 10.f, -1.f, 1.f) : 0.f;
		syncRate();
		// The side-chain bus (FORET's kick): each layer's Duck takes it off.
		c.sidechain = core::SidechainBus::get().read(args.frame);

		// (2026-12-10) GEN IN, MUTATE IN: a rising edge over 1 V, as Shift + New and New.
		if (genTrig_.process(inputs[GEN_INPUT].getVoltage(), 0.1f, 1.f))
			surface_->trigGen();
		if (mutateTrig_.process(inputs[MUTATE_INPUT].getVoltage(), 0.1f, 1.f))
			surface_->trigMutate();
		// The cable: each channel of GATE is a key, VEL its velocity.
		bool cable = inputs[GATE_INPUT].isConnected();
		int channels = cable ? std::min(inputs[GATE_INPUT].getChannels(), 16) : 0;
		bool velCable = inputs[VEL_INPUT].isConnected();
		for (int ch = 0; ch < 16; ch++) {
			bool down = ch < channels && inputs[GATE_INPUT].getVoltage(ch) >= 1.f;
			if (down && !cableDown_[ch]) {
				cableNote_[ch] = clamp(static_cast<int>(std::lround(inputs[VOCT_INPUT].getPolyVoltage(ch) * 12.f)) + 60, 0, 127);
				int vel = velCable ? clamp(static_cast<int>(std::lround(inputs[VEL_INPUT].getPolyVoltage(ch) * 12.7f)), 1, 127) : 100;
				c.play(cableNote_[ch], vel, ctx.running, c.machineNow(currentTick()));
			}
			else if (!down && cableDown_[ch])
				c.stop(cableNote_[ch], ctx.running);
			cableDown_[ch] = down;
		}
		// A Chords, a CHANT, a ROSEE next door (the clip-on): its notes are keys as
		// the pads', with their velocity, their bend (not rounded) and their pressure.
		{
			// (ultime) As takeNotes(), keeping how many channels are CHANT's melody
			// lane (first in the frame): ARP<LINK decides where they go.
			core::NoteFrame nf, mel;
			bool chords = noteLink.take(args.frame, cable, false, nf);
			bool melo = melodyLink.take(args.frame, cable, false, mel);

			int seqCh = 0;
			if (melo) {
				seqCh = std::min(mel.channels, std::min(linkVoices(), core::kLinkVoices));
				if (chords)
					core::mergeLanes(mel, nf, linkVoices(), nf);
				else
					nf = mel;
			}
			if (freeze_.active())
				freezeNotes(chords || melo, nf);  // (freeze, 22/11) notes from a driver that change thaw
			c.takeLink(chords || melo, nf, ctx.running, c.machineNow(currentTick()), seqCh);  // Record writes in CANOPEE's own time
			surface_->chantInstr(chords || melo, nf);  // (lot2012 canopee2) CHANT's GEN asks for a sax, a trumpet, a vibraphone
			// (ultime) CHANT's LINK > Twin: the sound its tabs (and their locks) turn.
			int tl = twin.watched() ? twin.layer.load(std::memory_order_relaxed) : -1;
			if (tl != c.linkSon)
				c.setLinkEntry(tl, c.linkDirect);
		}

		// The MOD jacks (core/ModIn.hpp): what they add, before the sample.
		{
			float volts[core::kModIns];
			bool wired[core::kModIns], outWired[core::kCvOuts];
			for (int i = 0; i < core::kModIns; i++) {
				wired[i] = inputs[MOD_INPUT + i].isConnected();
				volts[i] = inputs[MOD_INPUT + i].getVoltage();
			}
			for (int o = 0; o < core::kCvOuts; o++)
				outWired[o] = outputs[CVOUT_OUTPUT + o].isConnected();
			surface_->modJacks(volts, wired, outWired);
		}

		// A layer on its own jacks (either side cabled) leaves OUT L/R and Push Core.
		c.layerOut[0] = outputs[UPPER_L_OUTPUT].isConnected() || outputs[UPPER_R_OUTPUT].isConnected();
		c.layerOut[1] = outputs[LOWER_L_OUTPUT].isConnected() || outputs[LOWER_R_OUTPUT].isConnected();
		float l = 0.f, r = 0.f;
		c.engineFrozen = freezeEngineOff();  // (freeze, 22/11) FROZEN: the tape plays
		if (voiceOn())
			c.process(ctx, l, r);
		duckReport_(id, args.frame, !voiceOn() ? 0.f : std::max(c.layer[0].duck.law.taken(), c.layer[1].duck.law.taken()));
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(surface_->cvOut(o));
		if (++publishCount_ >= 256) {
			publishCount_ = 0;
			surface_->ondeInbox();  // (lot2012 atelier2) a sound sent by ATELIER
			c.ondeTablesTick();  // (lot2012 atelier4) its USER 1-8 and DRAWN
			c.mod.publish();  // what the labels of the panel show
			surface_->publishSeq(ctx);  // what the panel's sequencer draws
			c.liveSet.publish();
			surface_->publishEditor();  // what the panel's editor shows
		}
		outputs[LEFT_OUTPUT].setVoltage(l);
		outputs[RIGHT_OUTPUT].setVoltage(r);
		keybedLayer(args, c);  // (réanalyse 4) a Keybed guest: one more layer
		outputs[UPPER_L_OUTPUT].setVoltage(c.layer[0].outL);
		outputs[UPPER_R_OUTPUT].setVoltage(c.layer[0].outR);
		outputs[LOWER_L_OUTPUT].setVoltage(c.layer[1].outL);
		outputs[LOWER_R_OUTPUT].setVoltage(c.layer[1].outR);
		// No cable in OUT L / R: Push Core mixes CANOPÉE by itself.
		shareAudio(args, l, r, outputs[LEFT_OUTPUT].isConnected() || outputs[RIGHT_OUTPUT].isConnected());
		// (2026-11-05) Each sound's SEND A / SEND B to Core's shared reverb / echo.
		if (voiceOn())
			shareSends(args, c.sendAL, c.sendAR, c.sendBL, c.sendBR, c.sendCL, c.sendCR, c.sendDL, c.sendDR);  // (v1 coherence) + C, D
		else
			shareSends(args, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
		// The chord it plays, for CHANT (the unified charter: CANOPEE's chords are published).
		core::HarmonyBus::get().publish(id, args.frame, c.harmony());

		// The scope: one sample in 64 of the main output.
		if (++scopeDiv_ >= 64) {
			scopeDiv_ = 0;
			int at = scopeAt_.load(std::memory_order_relaxed);
			scope_[at] = 0.5f * (l + r);
			scopeAt_.store((at + 1) % kScope, std::memory_order_relaxed);
		}
	}

	void render(core::Canvas& cv) override {
		surface_->browseOpen = browse_.open;
		surface_->render(cv, context());
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}

	void onReset() override {
		canopee::Canopee& c = core();
		c.mod.a.clear();  // the jacks: nothing assigned (the amounts: Rack resets them)
		c.mod.learning = -1;
		c.liveSet.a.clear();  // the LIVE page: every encoder its own
		c.liveSet.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			c.mod.a.amount[i] = modAmountSeen_[i] = params[MODAMT_PARAM + i].getValue();
		{  // (lot 21) no phrase written
			const std::string none[voix::kMine];
			c.mine.setAll(none);
		}
		c.autoStore = true;
		c.ensembleComp = true;  // (final)
		newModuleDefaults();  // (ultime)
		surface_->genKeep = pushcanopee::GK_OFF;  // (r2, bugs.md M-c) Initialize keeps nothing
		surface_->routeLfo = core::ModLfo();
		surface_->autoFromJson([](const char*, double def) { return def; });  // (2026-12-10) AUTO: BAR, OFF, 100 %, ANCHOR
		// (2026-11-05, the charter § live 9) Initialize = a new CANOPEE: empty (no
		// sound, no scene, nothing chained), on the audio thread.
		surface_->pendKind = pushcanopee::Surface::PEND_NONE;  // (corr 2212)
		askEmpty_.store(true);
	}

	// --- files (UI thread) --------------------------------------------------------
	/// SON 1 / SON 2 (2026-11-04: a layer's edited snapshot before), as a preset of its own instrument.
	std::string exportText(int son) const { return core().exportPreset(core().sonLayer(son), core().sonSnap(son)); }
	/// A preset of a hosted instrument into SON `layer`: false when it is none.
	bool importText(int layer, const std::string& text) {
		if (presetReady_.load(std::memory_order_acquire))
			return false;
		int engine = -1;
		if (!core().parsePreset(text, engine, pendingValues_))
			return false;
		pendingEngine_ = engine;
		pendingLayer_ = layer;
		presetReady_.store(true, std::memory_order_release);
		return true;
	}

	// --- persistence -----------------------------------------------------------------
	/// A step of the sequence as JSON (canopee::Canopee::stepToJson: the notes
	/// and velocity of before, the grammar of the steps, the locks by key).
	static json_t* stepToJson(const canopee::Seq::Step& step) {
		json_error_t err;
		json_t* o = json_loads(canopee::Canopee::stepToJson(step).c_str(), 0, &err);
		return o ? o : json_object();
	}
	/// A line per layer and the anchors (canopee::Canopee::linesFromValue);
	/// nothing (a patch of before) = one line, LOWER's empty, no anchor.
	static void linesFromJson(json_t* o, canopee::LineSettings& ls, canopee::Seq::Step* lo, int& loLength, canopee::LineAnchor* an,
	                          canopee::Seq::Step* mel = nullptr, int* melLength = nullptr, canopee::LineAnchor* melAn = nullptr) {  // (lot1512 liste) + SON 1's MELODY line
		char* text = json_is_object(o) ? json_dumps(o, 0) : nullptr;
		canopee::json::Value v;
		if (text && canopee::json::parse(text, v) && v.type == canopee::json::Value::Object)
			canopee::Canopee::linesFromValue(v, ls, lo, loLength, an, mel, melLength, melAn);
		else {
			ls = canopee::LineSettings();
			for (int k = 0; k < canopee::Seq::kSteps; k++)
				lo[k] = canopee::Seq::Step();
			loLength = 16;
			if (mel && melLength) {
				for (int k = 0; k < canopee::Seq::kSteps; k++)
					mel[k] = canopee::Seq::Step();
				*melLength = 16;
			}
			if (melAn)
				*melAn = canopee::LineAnchor();
			for (int l = 0; l < canopee::kLayers; l++)
				an[l] = canopee::LineAnchor();
		}
		free(text);
	}
	/// And back (an array alone: a step of a scene saved before 2026-10-25).
	static void stepFromJson(json_t* o, canopee::Seq::Step& step) {
		step = canopee::Seq::Step();
		char* text = o ? json_dumps(o, JSON_ENCODE_ANY) : nullptr;
		if (!text)
			return;
		canopee::json::Value v;
		if (canopee::json::parse(text, v))
			canopee::Canopee::stepFromValue(&v, step);
		free(text);
	}

	/// The eight scenes as JSON (null = empty): "scenes", and (2026-11-05) "sceneHand".
	json_t* scenesToJson(const canopee::Canopee::Scene* scenes) const {
		const canopee::Canopee& c = core();
		json_error_t err;
		json_t* scenesJ = json_array();
		// (patterns32) The eight of before always, more only up to the last scene
		// that holds something (a light patch).
		int saved = push::kSceneButtons;
		for (int i = saved; i < canopee::Canopee::kScenes; i++)
			if (c.scenes[i].used || c.hand[i].used || c.chain.chained(i))
				saved = i + 1;
		for (int i = 0; i < saved; i++) {
			const canopee::Canopee::Scene& sc = scenes[i];
			if (!sc.used) {
				json_array_append_new(scenesJ, json_null());
				continue;
			}
			json_t* o = json_object();
			json_t* sj = json_loads(c.soundToJson(sc.sound).c_str(), 0, &err);
			if (sj)
				json_object_set_new(o, "sound", sj);
			json_object_set_new(o, "arpOn", json_boolean(sc.arpOn));
			json_object_set_new(o, "arpLatch", json_boolean(sc.arpLatch));
			json_object_set_new(o, "arpMode", json_integer(sc.arpMode));
			json_object_set_new(o, "arpRate", json_integer(sc.arpRate));
			json_object_set_new(o, "arpOctaves", json_integer(sc.arpOctaves));
			json_object_set_new(o, "arpGate", json_real(sc.arpGate));
			if (sc.arpPat)  // (lot2012 arp) the motif (absent: every step)
				json_object_set_new(o, "arpPat", json_integer(sc.arpPat));
			json_object_set_new(o, "seqLength", json_integer(sc.seqLength));
			json_object_set_new(o, "seqRate", json_integer(sc.seqRate));
			json_object_set_new(o, "seqGate", json_real(sc.seqGate));
			json_object_set_new(o, "seqPlaying", json_boolean(sc.seqPlaying));
			json_object_set_new(o, "rate", json_integer(sc.rate));
			if (sc.keyRoot >= 0 && sc.keyMood >= 0) {  // (lot 0812B, C3) the key of its lines (absent: not known)
				json_object_set_new(o, "keyRoot", json_integer(sc.keyRoot));
				json_object_set_new(o, "keyMood", json_integer(sc.keyMood));
			}
			json_t* st = json_array();
			// (2026-11-19, MIX) 64 steps: the 32 of before, more only when used.
			for (int k = 0, n = canopee::Seq::savedCount(sc.steps); k < n; k++)
				json_array_append_new(st, stepToJson(sc.steps[k]));
			json_object_set_new(o, "steps", st);
			if (json_t* lj = json_loads(canopee::Canopee::linesToJson(sc.lines, sc.loSteps, sc.loLength, sc.anchor, sc.melSteps, sc.melLength, &sc.melAnchor).c_str(), 0, &err))
				json_object_set_new(o, "lines", lj);
			json_array_append_new(scenesJ, o);
		}
		return scenesJ;
	}
	json_t* dataToJson() override {
		const canopee::Canopee& c = core();
		const pushcanopee::Surface& s = *surface_;
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "stepOffsets", json_integer(1));
		json_object_set_new(rootJ, "voice", voiceToJson());
		json_error_t err;
		// (corrlis) Read from a patch and not taken by the audio thread yet (the module bypassed): that one.
		const bool waits = soundReady_.load(std::memory_order_acquire);
		json_t* soundJ = json_loads(c.soundToJson(waits ? *pendingSound_ : c.sound).c_str(), 0, &err);
		if (soundJ)
			json_object_set_new(rootJ, "sound", soundJ);
		// What the engines hold that is no param (added 2026-10-25).
		{
			json_t* extras = json_array();
			for (int l = 0; l < canopee::kLayers; l++) {
				std::unique_ptr<canopee::HostExtras> x = std::make_unique<canopee::HostExtras>();
				if (extrasReady_.load(std::memory_order_acquire) && pendingHasExtras_[l])
					*x = pendingExtras_[l];  // (corrlis) as the sound above
				else
					c.extrasOf(l, *x);
				json_t* xj = json_loads(c.extrasToJson(*x).c_str(), 0, &err);
				json_array_append_new(extras, xj ? xj : json_null());
			}
			json_object_set_new(rootJ, "extras", extras);
		}
		// The mode of the charter ("view": 0 Note, 1 Track, 2 Clip) and the page
		// of Device; "mode" stays for the patches of before (0 PLAY, 1 LAYERS,
		// 2 SOUND, 3 ARP/SEQ).
		json_object_set_new(rootJ, "view", json_integer(s.mode));
		json_object_set_new(rootJ, "devPage", json_integer(s.devPage));
		json_object_set_new(rootJ, "devPages", json_integer(2));  // MOD has three sub-pages (2026-10-25)
		// (2026-11-03) The engine's pages in the tabs: a flat page depends on the
		// engine, so the tab and its sub-page say where Device was.
		json_object_set_new(rootJ, "devTab", json_integer(s.paged() ? s.tabShown() : -1));
		json_object_set_new(rootJ, "devSub", json_integer(s.paged() ? s.subShown() : 0));
		json_object_set_new(rootJ, "plusPages", json_integer(3));  // (corr2 onde, O7) 2: "+" without the tabs' pages; (lot 7) 3: the envelopes behind AMPLI
		json_object_set_new(rootJ, "autoStore", json_boolean(c.autoStore));
		json_object_set_new(rootJ, "ensembleComp", json_boolean(c.ensembleComp));  // (final)
		// (ultime) ARP<LINK, row 2 of Shift + New with ALL first, the LFO of the routes (written when not the old one).
		json_object_set_new(rootJ, "arpLink", json_boolean(c.arpLink));
		json_object_set_new(rootJ, "mutRowAll", json_boolean(s.mutRowAll));
		json_object_set_new(rootJ, "addFxCore", json_boolean(s.addFxCore));  // (ultime v2_b)
		if (!s.routeLfo.isDefault())
			json_object_set_new(rootJ, "routeLfo", json_integer(s.routeLfo.pack()));
		json_object_set_new(rootJ, "genTarget", json_integer(s.genTarget));
		json_object_set_new(rootJ, "genDensity", json_real(s.genDensity));
		json_object_set_new(rootJ, "pasGen", json_boolean(true));  // devSub counts PAS 2 GEN
		json_object_set_new(rootJ, "machineVoices", json_boolean(true));  // (lot1512 ondebasse) devSub counts MACHINE 3/3 VOICES
		// (dekel vue) "compactTabs" (SIMPLE) no longer written: every CANOPEE is EXPERT.
		json_object_set_new(rootJ, "genSndSrc", json_integer(s.genSoundSrc));    // (r1)
		json_object_set_new(rootJ, "genKeep", json_integer(s.genKeep));          // (r1)
		json_object_set_new(rootJ, "muteBar", json_boolean(s.muteBar));          // (r2)
		json_object_set_new(rootJ, "keepRow", json_boolean(s.keepRow));          // (r2)
		json_object_set_new(rootJ, "genNative", json_real(s.genNative));         // (r2)
		json_object_set_new(rootJ, "genEngines", json_integer(s.genEngines));    // (r2)
		if (c.duckRelDefault != 1.f)  // (corr2 melodie, M12) absent: the duck of before (1 ms)
			json_object_set_new(rootJ, "duckRelDef", json_real(c.duckRelDefault));
		if (c.masterOut) {  // (corr2 melodie, M11) absent: MACHINE 1 = the Level of the sound edited
			json_object_set_new(rootJ, "masterOut", json_true());
			json_object_set_new(rootJ, "master", json_real(c.master));
		}
		if (s.drawLaw > pushcanopee::kDrawLaw1)
			json_object_set_new(rootJ, "drawLaw", json_integer(s.drawLaw));  // (corr2 melodie, M2) absent = law 1
		// (lot 7) The sounds still as a session of before heard them (Canopee::oldCommon), a bit each; absent = all.
		json_object_set_new(rootJ, "oldCommon", json_integer(((c.oldCommon[canopee::kUpper] & 1) ? 1 : 0) | ((c.oldCommon[canopee::kLower] & 1) ? 2 : 0)));
		// (lot 19) The same for the slots of the envelope CANOPEE adds.
		json_object_set_new(rootJ, "oldAdded", json_integer(((c.oldCommon[canopee::kUpper] & 2) ? 1 : 0) | ((c.oldCommon[canopee::kLower] & 2) ? 2 : 0)));
		// (2026-12-10) AUTO (PAS CHAIN 5-8): Trig, Every, Chance, Mode
		s.autoToJson([&](const char* key, double v) { json_object_set_new(rootJ, key, json_real(v)); });
		{
			// The chain of the scenes (2026-11-04, core/SceneChain.hpp): only when something chains.
			char chainText[core::kChainTextMax];
			c.chainToText(chainText, sizeof(chainText));
			if (chainText[0])
				json_object_set_new(rootJ, "sceneChain", json_string(chainText));
		}
		if (json_t* lj = json_loads(canopee::Canopee::linesToJson(c.lines, c.seqLo.step, c.seqLo.length, c.anchor, c.seqMel.step, c.seqMel.length, &c.melAnchor).c_str(), 0, &err))
			json_object_set_new(rootJ, "lines", lj);  // a line per layer, the anchors of MUTATE (2026-11-03)
		json_object_set_new(rootJ, "focus", json_integer(c.focus));
		if (c.ondeSentNow.any())  // (lot2012 atelier4) ATELIER's tables; absent = none
			json_object_set_new(rootJ, "ondeSent", json_string(c.ondeSentNow.text().c_str()));
		if (c.mine.any()) {  // (lot 21) MY 1 .. MY 8 as they were typed; absent = none
			json_t* sayJ = json_array();
			for (int k = 0; k < voix::kMine; k++) {
				json_t* line = json_string(c.mine.text(k).c_str());
				json_array_append_new(sayJ, line ? line : json_string(""));
			}
			json_object_set_new(rootJ, "say", sayJ);
		}
		json_object_set_new(rootJ, "editB", json_boolean(c.editB));
		json_object_set_new(rootJ, "morph", json_real(c.morphTarget));
		json_object_set_new(rootJ, "layout", json_integer(s.layout));
		if (s.variant != pushcanopee::VAR_CANOPEE)  // (lot 0812B) the gestures kept (Shift + pad): FREEZE comes back with the patch
			json_object_set_new(rootJ, "gestKept", json_integer(s.gestKept));
		json_object_set_new(rootJ, "voicing", json_integer(s.voicing));
		json_object_set_new(rootJ, "flavor", json_integer(s.flavor));
		json_object_set_new(rootJ, "lead", json_boolean(s.lead));
		json_object_set_new(rootJ, "latch", json_boolean(s.latch));
		json_object_set_new(rootJ, "octave", json_integer(s.octave));
		json_t* arpJ = json_object();
		json_object_set_new(arpJ, "on", json_boolean(c.arp.on));
		json_object_set_new(arpJ, "mode", json_integer(c.arp.mode));
		json_object_set_new(arpJ, "rate", json_integer(c.arp.rate));
		json_object_set_new(arpJ, "gate", json_real(c.arp.gate));
		json_object_set_new(arpJ, "octaves", json_integer(c.arp.octaves));
		json_object_set_new(arpJ, "latch", json_boolean(c.arp.latch));
		if (c.arp.pat)  // (lot2012 arp) the motif (absent: every step)
			json_object_set_new(arpJ, "pat", json_integer(c.arp.pat));
		json_object_set_new(rootJ, "arp", arpJ);
		json_t* seqJ = json_object();
		json_object_set_new(seqJ, "length", json_integer(c.seq.length));
		json_object_set_new(seqJ, "rate", json_integer(c.seq.rate));
		json_object_set_new(seqJ, "gate", json_real(c.seq.gate));
		json_object_set_new(seqJ, "gateRef", json_real(c.seq.gateRef));  // (v10)
		json_object_set_new(seqJ, "playing", json_boolean(c.seq.playing));
		json_t* steps = json_array();
		// (2026-11-19, MIX) 64 steps: the 32 of before, more only when used.
		for (int i = 0, n = canopee::Seq::savedCount(c.seq.step); i < n; i++)
			json_array_append_new(steps, stepToJson(c.seq.step[i]));
		json_object_set_new(seqJ, "steps", steps);
		if (c.keyRoot >= 0 && c.keyMood >= 0) {  // (lot 0812B, C3) the key of the lines (absent: not known)
			json_object_set_new(seqJ, "keyRoot", json_integer(c.keyRoot));
			json_object_set_new(seqJ, "keyMood", json_integer(c.keyMood));
		}
		json_object_set_new(rootJ, "seq", seqJ);
		json_object_set_new(rootJ, "morphTime", json_integer(c.morphTime));
		json_object_set_new(rootJ, "scene", json_integer(c.scene));
		// (2026-11-05) The live batch: the mutes of the two sounds, RACK NRG,
		// CANOPEE's own ENERGY (absent in a patch of before: none, OFF, 0).
		{
			json_t* m = json_array();
			for (int l = 0; l < canopee::kLayers; l++)
				json_array_append_new(m, json_boolean(c.mute[l]));
			json_object_set_new(rootJ, "mute", m);
		}
		json_object_set_new(rootJ, "rackNrg", json_integer(c.rackNrg));
		json_object_set_new(rootJ, "energyOwn", json_real(c.energyOwn));
		json_object_set_new(rootJ, "scenes", scenesToJson(c.scenes));
		// (2026-11-05, the charter § live 2) The scenes as stored by hand (Select + scene).
		json_object_set_new(rootJ, "sceneHand", scenesToJson(c.hand));
		// The assignable jacks, by the key of their target (core/ModIn.hpp): not
		// in the scenes nor the bank (the player's cabling).
		const core::ModTable& mt = pushcanopee::modTable();
		json_t* modIn = json_array();
		for (int i = 0; i < core::kModIns; i++) {
			json_t* m = json_object();
			const char* key = c.mod.targetKey(i, mt);
			json_object_set_new(m, "target", key[0] ? json_string(key) : json_null());
			json_object_set_new(m, "amount", json_real(c.mod.a.amount[i]));
			json_array_append_new(modIn, m);
		}
		json_object_set_new(rootJ, "modIn", modIn);
		json_t* cvOut = json_array();
		for (int o = 0; o < core::kCvOuts; o++) {
			json_t* m = json_object();
			const char* key = c.mod.sourceKey(o, mt);
			json_object_set_new(m, "source", key[0] ? json_string(key) : json_null());
			json_array_append_new(cvOut, m);
		}
		json_object_set_new(rootJ, "cvOut", cvOut);
		facade::modRoutesToJson(rootJ, c.mod, mt);  // (2026-11-05) MOD by gesture
		// The LIVE page (core/Live.hpp), by key: the player's layout.
		json_object_set_new(rootJ, "live", facade::liveToJson(c.liveSet, mt));
		// The editor of the panel: follow the Push, the tab and the layer shown
		// (2026-10-26; absent = the panel's tab, UP, not following).
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(s.editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(s.editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(s.editor.panelElement.load()));
		json_object_set_new(rootJ, "editor", ed);
		// (2026-11-04 fix) The sounds of a patch of before, as it had them.
		if (!legacy_.empty())
			if (json_t* lj = json_loads(legacy_.c_str(), 0, &err))
				json_object_set_new(rootJ, "legacy", lj);
		{  // (corrlis) the level of a GEN still sought; absent: none
			const std::string level = levelReady_.load(std::memory_order_acquire) ? pendingLevel_ : (waits ? std::string() : core().levelSave());
			if (!level.empty())
				json_object_set_new(rootJ, "genLevel", json_string(level.c_str()));
		}
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		voiceFromJson(rootJ);
		{  // (lot2012 atelier4) ATELIER's tables; absent = none
			canopee::Canopee& c = core();
			onde::SentTables t;
			json_t* oj = json_object_get(rootJ, "ondeSent");
			if (json_is_string(oj))
				t.fromText(json_string_value(oj));
			c.ondeSentTo(t);
		}
		{  // (lot 21) MY 1 .. MY 8; absent = none
			std::string line[voix::kMine];
			json_t* sayJ = json_object_get(rootJ, "say");
			for (int k = 0; k < voix::kMine && json_is_array(sayJ); k++)
				if (json_t* j = json_array_get(sayJ, static_cast<size_t>(k)); json_is_string(j))
					line[k] = json_string_value(j);
			core().mine.setAll(line);
		}
		// (2026-11-04 fix) A patch saved since keeps its "legacy" as it is; a
		// patch of before gets one from the sounds tidy() brings to two.
		legacy_.clear();
		json_t* legacyIn = json_object_get(rootJ, "legacy");
		json_t* legacyJ = json_is_object(legacyIn) ? nullptr : json_object();
		int legacySounds = 0;
		auto legacyKeep = [&](json_t* where, const char* key, json_t* soundJ, int lost) {
			if (!legacyJ || lost <= 0)
				return;
			json_object_set_new(where, key, json_deep_copy(soundJ));
			legacySounds = std::max(legacySounds, 2 + lost);
		};
		json_t* legacyScenes = legacyJ ? json_object() : nullptr;
		const bool legacyLocks = !json_object_get(rootJ, "stepOffsets");
		const float savedMorph = clamp(float(json_number_value(json_object_get(rootJ, "morph"))), 0.f, 1.f);
		bool soundRead = false;  // a sound for the audio thread from this patch
		// The scenes: read here (UI thread); the audio thread does not look at a
		// scene until one is called.
		{
			canopee::Canopee& c = core();
			if (json_t* v = json_object_get(rootJ, "morphTime"))
				c.morphTime = clamp(static_cast<int>(json_integer_value(v)), 0, canopee::Canopee::kMorphTimes - 1);
			if (json_t* v = json_object_get(rootJ, "scene"))
				c.scene = clamp(static_cast<int>(json_integer_value(v)), -1, canopee::Canopee::kScenes - 1);
			json_t* scenesJ = json_object_get(rootJ, "scenes");
			// (2026-11-05) A patch with no scenes at all: the eight of before (the
			// module now starts with none); "sceneHand" absent: as the scenes are.
			if (!json_is_array(scenesJ))
				surface_->ownScenes();
			json_t* handJ = json_object_get(rootJ, "sceneHand");
			for (int pass = 0; pass < 2; pass++)
			for (int i = 0; i < canopee::Canopee::kScenes && json_is_array(pass ? handJ : scenesJ); i++) {
				json_t* o = json_array_get(pass ? handJ : scenesJ, i);
				canopee::Canopee::Scene& sc = pass ? c.hand[i] : c.scenes[i];
				sc.used = false;
				if (!json_is_object(o))
					continue;
				json_t* sj = json_object_get(o, "sound");
				char* text = sj ? json_dumps(sj, 0) : nullptr;
				if (!text)
					continue;
				int lost = 0;
				sc.used = c.soundFromJson(text, sc.sound, &lost);
				free(text);
				if (!pass)
					legacyKeep(legacyScenes, std::to_string(i + 1).c_str(), sj, sc.used ? lost : 0);
				auto b = [&](const char* k, bool d) { json_t* v = json_object_get(o, k); return v ? json_boolean_value(v) : d; };
				auto n = [&](const char* k, double d) { json_t* v = json_object_get(o, k); return v ? json_number_value(v) : d; };
				sc.arpOn = b("arpOn", false);
				sc.arpLatch = b("arpLatch", false);
				sc.arpMode = clamp(static_cast<int>(n("arpMode", 0)), 0, canopee::ARP_MODES - 1);
				sc.arpRate = clamp(static_cast<int>(n("arpRate", 3)), 0, canopee::kRates - 1);
				sc.arpOctaves = clamp(static_cast<int>(n("arpOctaves", 1)), 1, 4);
				sc.arpGate = clamp(static_cast<float>(n("arpGate", 0.5)), 0.05f, 1.f);
				sc.arpPat = static_cast<int>(n("arpPat", 0)) & (0xFFFF | arp::kPatDice);  // (lot2012 arp)
				sc.seqLength = clamp(static_cast<int>(n("seqLength", 16)), 1, canopee::Seq::kSteps);
				sc.seqRate = clamp(static_cast<int>(n("seqRate", 3)), 0, canopee::kRates - 1);
				sc.seqGate = clamp(static_cast<float>(n("seqGate", 0.6)), 0.05f, 1.f);
				sc.seqPlaying = b("seqPlaying", false);
				sc.rate = clamp(static_cast<int>(n("rate", -1)), -1, core::kRates - 1);  // before RATE: none
				sc.keyRoot = clamp(static_cast<int>(n("keyRoot", -1)), -1, 11);  // (lot 0812B, C3) absent: not known
				sc.keyMood = clamp(static_cast<int>(n("keyMood", -1)), -1, theory::kMoodCount - 1);
				json_t* st = json_object_get(o, "steps");
				for (int k = 0; k < canopee::Seq::kSteps; k++)
					stepFromJson(json_is_array(st) ? json_array_get(st, k) : nullptr, sc.steps[k]);
				linesFromJson(json_object_get(o, "lines"), sc.lines, sc.loSteps, sc.loLength, sc.anchor, sc.melSteps, &sc.melLength, &sc.melAnchor);
				if (legacyLocks && sc.used) {
					c.importStepLocks(sc.steps, sc.sound, savedMorph);
					c.importStepLocks(sc.loSteps, sc.sound, savedMorph);
					c.importStepLocks(sc.melSteps, sc.sound, savedMorph);
				}
			}
			if (json_is_array(scenesJ) && !json_is_array(handJ))
				for (int i = 0; i < canopee::Canopee::kScenes; i++)
					c.hand[i] = c.scenes[i];
		}
		canopee::Canopee& c = core();
		pushcanopee::Surface& s = *surface_;
		if (!json_object_get(rootJ, "sound")) {  // (2026-11-05) none saved: the sound of before, not the empty one
			*pendingSound_ = c.initSound();
			soundReady_.store(true, std::memory_order_release);
		}
		if (json_t* soundJ = json_object_get(rootJ, "sound")) {
			char* text = json_dumps(soundJ, 0);
			if (text) {
				int lost = 0;
				if (c.soundFromJson(text, *pendingSound_, &lost)) {
					legacyKeep(legacyJ, "sound", soundJ, lost);
					soundRead = true;
					soundReady_.store(true, std::memory_order_release);
				}
				free(text);
			}
		}
		if (legacyJ) {
			if (json_object_size(legacyScenes) > 0)
				json_object_set_new(legacyJ, "scenes", legacyScenes);
			else
				json_decref(legacyScenes);
			if (json_object_size(legacyJ) > 0) {
				if (char* t = json_dumps(legacyJ, JSON_COMPACT)) {
					legacy_ = t;
					free(t);
				}
				legacyNotice_.store(legacySounds);
			}
			json_decref(legacyJ);
		}
		else if (char* t = json_dumps(legacyIn, JSON_COMPACT)) {
			legacy_ = t;
			free(t);
		}
		// What the engines hold that is no param: nothing in a patch of before
		// (the engines stay as they open, as they did).
		if (json_t* extras = json_object_get(rootJ, "extras")) {
			bool any = false;
			for (int l = 0; l < canopee::kLayers; l++) {
				pendingHasExtras_[l] = false;
				json_t* xj = json_array_get(extras, l);
				char* text = json_is_object(xj) ? json_dumps(xj, 0) : nullptr;
				if (!text)
					continue;
				canopee::json::Value v;
				if (canopee::json::parse(text, v)) {
					c.extrasOf(l, pendingExtras_[l]);
					pendingHasExtras_[l] = c.extrasFromJson(&v, pendingExtras_[l]);
					any = any || pendingHasExtras_[l];
				}
				free(text);
			}
			if (any)
				extrasReady_.store(true, std::memory_order_release);
		}
		auto integer = [&](const char* key, int def, int lo, int hi) {
			json_t* v = json_object_get(rootJ, key);
			return v ? clamp(static_cast<int>(json_integer_value(v)), lo, hi) : def;
		};
		if (json_object_get(rootJ, "view"))
			s.mode = integer("view", s.mode, 0, pushcanopee::M_COUNT - 1);
		else {
			// Before the charter: 0 PLAY, 1 LAYERS, 2 SOUND, 3 ARP/SEQ.
			static const int kOld[4] = {pushcanopee::M_PLAY, pushcanopee::M_TRACK, pushcanopee::M_PLAY, pushcanopee::M_STEP};
			s.mode = kOld[integer("mode", 0, 0, 3)];
		}
		// (dekel vue) A patch saved SIMPLE ("compactTabs": true) opens EXPERT: the key is left unread.
		s.devPage = 0;
		if (json_t* t = json_object_get(rootJ, "devTab")) {
			int tab = static_cast<int>(json_integer_value(t));
			int sub = clamp(static_cast<int>(json_integer_value(json_object_get(rootJ, "devSub"))), 0, 64);
			// (ultime) Saved before PAS 2 GEN: the sub-pages of PAS after the first are one further.
			if (tab == core::TAB_PAS && sub >= 1 && !json_object_get(rootJ, "pasGen"))
				sub++;
			// (lot1512 ondebasse) Saved before MACHINE 3/3 VOICES: the engine's pages under MACHINE are one further.
			sub = pushcanopee::machineSubFromBefore(tab, sub, json_object_get(rootJ, "machineVoices") != nullptr);
			s.refreshTabs();
			// (corr2 onde, O7, contract 7) Saved when "+" showed every page of the
			// engine again: the page it showed, where it is now.
			const int dealt = integer("plusPages", 0, 0, 9);
			if (dealt == 0 && tab == core::TAB_PLUS)
				sub = s.plusSubFromBefore(sub, tab, soundRead ? pendingSound_->a[c.focus].engine : -1);
			else if (dealt < 3)  // (lot 7) the envelopes were not all behind AMPLI: the page it showed
				sub = s.engineSubFromBefore(sub, tab, soundRead ? pendingSound_->a[c.focus].engine : -1);
			if (tab >= 0 && tab < core::TAB_COUNT)
				s.devicePage(s.tabs.page(tab, sub));
		}
		else if (json_t* v = json_object_get(rootJ, "devPage")) {
			// Before 2026-11-03: a flat page of the tabs of then (MACHINE one page,
			// no page of the engine in the tabs): its tab and sub-page.
			const core::TabSet before = {{1, 1, 1, 3, 3, 2, 1, pushcanopee::kMaxEnginePages}, "ENGINE"};
			int page = clamp(static_cast<int>(json_integer_value(v)), 0, 64);
			// Saved before MOD had its CV IN and CV OUT: the pages after MOD are two further.
			if (!json_object_get(rootJ, "devPages") && page > before.page(core::TAB_MOD))
				page += 2;
			int tab = before.tabOf(page), sub = before.subOf(page);
			if (tab == core::TAB_PAS && sub >= 1)
				sub++;  // (ultime) PAS 2 is GEN now: the arpeggiator is PAS 3
			s.refreshTabs();
			if (tab == core::TAB_PLUS)
				sub = s.plusSubFromBefore(sub, tab, soundRead ? pendingSound_->a[c.focus].engine : -1);  // (corr2 onde, O7)
			if (tab >= 0)
				s.devicePage(s.tabs.page(tab, sub));
		}
		// AUTO STORE: absent = a patch saved before it, off (its scenes play as they were saved).
		{
			json_t* autoJ = json_object_get(rootJ, "autoStore");
			c.patchAutoStore(autoJ ? (json_is_true(autoJ) ? 1 : 0) : -1);
		}
		// (final) The compensation of ENSEMBLE: absent = a patch of before, off (its level as it was).
		c.ensembleComp = json_is_true(json_object_get(rootJ, "ensembleComp"));
		// (ultime) Absent (a patch of before): ARP<LINK on, row 2 as it was, the LFO of before, GEN on the notes, Density 50 %.
		{
			json_t* a = json_object_get(rootJ, "arpLink");
			c.arpLink = a ? json_is_true(a) : true;
			s.mutRowAll = json_is_true(json_object_get(rootJ, "mutRowAll"));
			s.addFxCore = json_is_true(json_object_get(rootJ, "addFxCore"));  // (ultime v2_b) absent: Add Effect as before when an insert is on
			s.routeLfo = core::ModLfo();
			if (json_t* l = json_object_get(rootJ, "routeLfo"))
				s.routeLfo.unpack(static_cast<int>(json_integer_value(l)));
			s.genTarget = integer("genTarget", 0, 0, pushcanopee::GT_COUNT - 1);
			s.genSoundSrc = integer("genSndSrc", 0, 0, pushcanopee::GSS_COUNT - 1);  // (r1) absent: FACTORY
			s.genKeep = integer("genKeep", 0, 0, pushcanopee::GK_COUNT - 1);         // (r1) absent: nothing kept
			// (r2) absent: as before (mutes at once, row 8 the steps, DRAW the commons of the style's engines)
			s.muteBar = json_is_true(json_object_get(rootJ, "muteBar"));
			s.keepRow = json_is_true(json_object_get(rootJ, "keepRow"));
			json_t* gn = json_object_get(rootJ, "genNative");
			s.genNative = gn ? clamp(static_cast<float>(json_number_value(gn)), 0.f, 1.f) : 0.f;
			s.genEngines = integer("genEngines", 0, 0, pushcanopee::GE_COUNT - 1);
			s.drawLaw = integer("drawLaw", pushcanopee::kDrawLaw1, pushcanopee::kDrawLaw1, pushcanopee::kDrawLawLast);  // (corr2 melodie, M2)
			{  // (lot 7) absent: a session of before
				const int old = integer("oldCommon", 3, 0, 3), added = integer("oldAdded", 3, 0, 3);  // (lot 19)
				c.oldCommon[canopee::kUpper] = static_cast<uint8_t>(((old & 1) ? 1 : 0) | ((added & 1) ? 2 : 0));
				c.oldCommon[canopee::kLower] = static_cast<uint8_t>(((old & 2) ? 1 : 0) | ((added & 2) ? 2 : 0));
				s.heldSeen_ = -1;
			}
			{  // (corr2 melodie, M11, M12) absent: a patch of before (Master = Level, the duck at 1 ms)
				json_t* dr = json_object_get(rootJ, "duckRelDef");
				c.duckRelDefault = json_is_number(dr) ? clamp(static_cast<float>(json_number_value(dr)), 1.f, 2000.f) : 1.f;
				c.masterOut = json_is_true(json_object_get(rootJ, "masterOut"));
				json_t* ms = json_object_get(rootJ, "master");
				c.master = c.masterOut && json_is_number(ms) ? clamp(static_cast<float>(json_number_value(ms)), 0.f, canopee::Canopee::kMasterMax) : 1.f;
			}
			// (2026-12-10) AUTO: absent = BAR, OFF, 100 %, ANCHOR (a patch of before)
			s.autoFromJson([&](const char* key, double def) {
				json_t* v = json_object_get(rootJ, key);
				return json_is_number(v) ? json_number_value(v) : def;
			});
			s.mutePend[0] = s.mutePend[1] = -1;
			s.soloPend = pushcanopee::Surface::kNoSoloPend;  // (fix4)
			s.seqPend = false;
			json_t* d = json_object_get(rootJ, "genDensity");
			s.genDensity = d ? clamp(static_cast<float>(json_number_value(d)), 0.f, 1.f) : 0.5f;
		}
		// The chain of the scenes (2026-11-04): absent = a patch of before, nothing chains.
		{
			json_t* chainJ = json_object_get(rootJ, "sceneChain");
			c.patchChain(json_is_string(chainJ) ? json_string_value(chainJ) : nullptr);
		}
		// A line per layer and the anchors of MUTATE: absent = one line, no anchor.
		linesFromJson(json_object_get(rootJ, "lines"), c.lines, c.seqLo.step, c.seqLo.length, c.anchor, c.seqMel.step, &c.seqMel.length, &c.melAnchor);
		c.editMel = false;  // (lot1512 liste)
		// (2026-11-04 fix) A sound read into MORPH: one line (LOWER rests), as Canopee::fixLines().
		if (soundRead && canopee::Canopee::combineOf(*pendingSound_) == canopee::CB_MORPH && c.lines.duo())
			c.lines.kind = canopee::LN_ONE;
		c.focus = integer("focus", 0, 0, 1);
		// (2026-11-05) The live batch: absent (a patch of before) = no mute, RACK NRG OFF, ENERGY 0.
		{
			json_t* m = json_object_get(rootJ, "mute");
			for (int l = 0; l < canopee::kLayers; l++)
				c.mute[l] = json_is_array(m) && json_is_true(json_array_get(m, l));
			c.solo = -1;  // (an2212 robot) not in the patch: a layer soloed kept the set recalled silent
			c.loMute = false;  // the same
			c.rackNrg = integer("rackNrg", canopee::RN_OFF, 0, canopee::RN_COUNT - 1);
			json_t* e = json_object_get(rootJ, "energyOwn");
			c.energyOwn = e ? clamp(static_cast<float>(json_number_value(e)), -1.f, 1.f) : 0.f;
		}
		if (json_t* v = json_object_get(rootJ, "editB"))
			c.editB = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "morph")) {
			c.morphTarget = c.morph = clamp(static_cast<float>(json_number_value(v)), 0.f, 1.f);
			params[MORPH_PARAM].setValue(c.morphTarget);
			morphSeen_ = c.morphTarget;
		}
		s.layout = integer("layout", s.layout, 0, pushcanopee::PL_COUNT - 1);
		if (json_t* gk = json_object_get(rootJ, "gestKept"))  // (lot 0812B) absent (a patch of before): as before
			if (s.variant != pushcanopee::VAR_CANOPEE)
				s.gestKept = static_cast<uint8_t>(json_integer_value(gk) & 0xFF);
		s.voicing = integer("voicing", s.voicing, 0, pushcanopee::V_COUNT - 1);
		s.flavor = integer("flavor", s.flavor, 0, 7);
		if (json_t* v = json_object_get(rootJ, "lead"))
			s.lead = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "latch"))
			s.latch = json_boolean_value(v);
		s.octave = integer("octave", 0, -pushcanopee::kMaxOctave, pushcanopee::kMaxOctave);
		if (json_t* a = json_object_get(rootJ, "arp")) {
			if (json_t* v = json_object_get(a, "on"))
				c.arp.on = json_boolean_value(v);
			if (json_t* v = json_object_get(a, "mode"))
				c.arp.mode = clamp(static_cast<int>(json_integer_value(v)), 0, canopee::ARP_MODES - 1);
			if (json_t* v = json_object_get(a, "rate"))
				c.arp.rate = clamp(static_cast<int>(json_integer_value(v)), 0, canopee::kRates - 1);
			if (json_t* v = json_object_get(a, "gate"))
				c.arp.gate = clamp(static_cast<float>(json_number_value(v)), 0.05f, 1.f);
			if (json_t* v = json_object_get(a, "octaves"))
				c.arp.octaves = clamp(static_cast<int>(json_integer_value(v)), 1, 4);
			if (json_t* v = json_object_get(a, "latch"))
				c.arp.latch = json_boolean_value(v);
			json_t* pv = json_object_get(a, "pat");  // (lot2012 arp) absent: every step
			c.arp.pat = pv ? static_cast<int>(json_integer_value(pv)) & (0xFFFF | arp::kPatDice) : 0;
		}
		if (json_t* q = json_object_get(rootJ, "seq")) {
			if (json_t* v = json_object_get(q, "length"))
				c.seq.length = clamp(static_cast<int>(json_integer_value(v)), 1, canopee::Seq::kSteps);
			if (json_t* v = json_object_get(q, "rate"))
				c.seq.rate = clamp(static_cast<int>(json_integer_value(v)), 0, canopee::kRates - 1);
			if (json_t* v = json_object_get(q, "gate"))
				c.seq.gate = clamp(static_cast<float>(json_number_value(v)), 0.05f, 1.f);
			{  // (v10) a patch of before: the Gate it was saved with, so that it plays as it did
				json_t* ref = json_object_get(q, "gateRef");
				c.seq.gateRef = ref ? clamp(static_cast<float>(json_number_value(ref)), 0.05f, 1.f) : c.seq.gate;
			}
			if (json_t* v = json_object_get(q, "playing"))
				c.seq.playing = json_boolean_value(v);
			json_t* steps = json_object_get(q, "steps");
			// (2026-11-19, MIX) Every step: past what the patch holds (its 32
			// of before), a new step, not what the module had there.
			for (int i = 0; i < canopee::Seq::kSteps; i++)
				stepFromJson(json_is_array(steps) && i < (int) json_array_size(steps) ? json_array_get(steps, i) : nullptr, c.seq.step[i]);
		}
		if (legacyLocks && soundRead) {
			c.importStepLocks(c.seq.step, *pendingSound_, savedMorph);
			c.importStepLocks(c.seqLo.step, *pendingSound_, savedMorph);
			c.importStepLocks(c.seqMel.step, *pendingSound_, savedMorph);
		}
		{  // (lot 0812B, C3) the key of the lines; absent (a patch of before): not known, taken as it is
			json_t* q = json_object_get(rootJ, "seq");
			json_t* kr = q ? json_object_get(q, "keyRoot") : nullptr;
			json_t* km = q ? json_object_get(q, "keyMood") : nullptr;
			c.keyRoot = json_is_integer(kr) ? clamp(static_cast<int>(json_integer_value(kr)), 0, 11) : -1;
			c.keyMood = json_is_integer(km) ? clamp(static_cast<int>(json_integer_value(km)), 0, theory::kMoodCount - 1) : -1;
			c.keyDrift = 0;
			c.keyHold = c.keyRoot >= 0 && c.keyMood >= 0 ? 12000 : 0;  // (clavier) a quarter of a second
		}
		// The assignable jacks: absent (a patch of before) = nothing assigned.
		const core::ModTable& mt = pushcanopee::modTable();
		c.mod.a.clear();
		c.mod.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			c.mod.a.amount[i] = modAmountSeen_[i] = params[MODAMT_PARAM + i].getValue();
		if (json_t* modIn = json_object_get(rootJ, "modIn"))
			for (int i = 0; i < core::kModIns && i < static_cast<int>(json_array_size(modIn)); i++) {
				json_t* m = json_array_get(modIn, i);
				json_t* key = json_object_get(m, "target");
				c.mod.setTargetKey(i, mt, json_is_string(key) ? json_string_value(key) : "");
				if (json_t* a = json_object_get(m, "amount")) {
					float v = clamp(static_cast<float>(json_number_value(a)), -1.f, 1.f);
					c.mod.a.amount[i] = modAmountSeen_[i] = v;
					params[MODAMT_PARAM + i].setValue(v);
				}
			}
		if (json_t* cvOut = json_object_get(rootJ, "cvOut"))
			for (int o = 0; o < core::kCvOuts && o < static_cast<int>(json_array_size(cvOut)); o++) {
				json_t* key = json_object_get(json_array_get(cvOut, o), "source");
				c.mod.setSourceKey(o, mt, json_is_string(key) ? json_string_value(key) : "");
			}
		facade::modRoutesFromJson(rootJ, c.mod, mt);  // (2026-11-05) absent: none
		// The LIVE page: a patch from before it = every encoder its own.
		facade::liveFromJson(json_object_get(rootJ, "live"), c.liveSet, mt);
		{
			json_t* ed = json_object_get(rootJ, "editor");
			s.editor.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
			s.editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
			s.editor.panelElement.store(ed ? clamp(static_cast<int>(json_integer_value(json_object_get(ed, "element"))), 0, canopee::kLayers - 1) : 0);
		}
		c.undo.clear();
		c.resting = false;  // silenced from Session before a set came: the set plays
		c.wakeTo = c.sceneQueued = -1;
		c.queuedQuiet = false;
		s.releaseLatched(context());
		s.pendKind = pushcanopee::Surface::PEND_NONE;  // (corr 2212) a GEN waiting was the patch's of before
		{  // (corrlis)
			const char* level = json_string_value(json_object_get(rootJ, "genLevel"));
			pendingLevel_ = level ? level : "";
			levelReady_.store(level != nullptr, std::memory_order_release);
		}
	}
	// --- (2026-11-13, ultime, socle) the rack's GEN / MUTATE / ANCHOR: Session,
	// a scene held + New (core/Instrument.hpp), on CANOPEE's rack functions
	// (both lines; GEN at 0.5 as its own Shift + New, MUTATE at its Mutate).
	// (ultime v2_b) As New of the hand (v2_commun point 4): the same functions,
	// so the rule of the machine holds (on Core's next bar while the sequence
	// plays, New blinking; GEN at PAS GEN's Density and Target). The rack's seed
	// and label are not used: CANOPEE's own dice, its own words.
	// (r1, D6) The rack's touch the whole machine: both lines (the line edited
	// alone before), and with Target SOUND / ALL both sounds (`whole`).
	bool rackGenHas() const override { return true; }
	// (2026-11-13, r1, socle) The rack's seed (0 = its own dice): the dice of
	// GEN's lines and of MUTATE (they move on after each use).
	bool genInProgress() const override { return surface_->pendKind && !(surface_->pendArg & surface_->kPendAuto); }
	void rackGen(uint32_t seed, int style, float, const char*) override {
		surface_->rackSeed(seed, core::seedlaw::givenBack(seed, id));  // (corr melodie, M20) the lines' dice and the sound's; (corr2 melodie, M2) a seed given back: law 1
		surface_->moodFrom(context());
		// (lot 0812F, scenes) the target of the rack (waits with the GEN; ALL: its own Target)
		surface_->targetAsk = rackTarget() == core::rackgen::T_NOTES ? pushcanopee::GT_NOTES : rackTarget() == core::rackgen::T_SOUND ? pushcanopee::GT_SOUND : -1;
		surface_->requestGen(style, true);  // (lot 0812C) the style of the rack, as CANOPEE names it (-1 its own)
	}
	// (lot 0812F, scenes) NOTES or SOUND alone; into a scene that does not play: the chords only.
	bool rackTargetCan(int t, bool into) const override { return !into || t != core::rackgen::T_SOUND; }
	// (lot 0812C, genrack) The style of the rack by CANOPEE's names (POLLEN and
	// SOURCE: the same module); the scene held that does not play: its chords
	// written there, not launched.
	int rackStyleCount() const override { return canopee::GS_COUNT; }
	const char* rackStyleName(int i) const override { return canopee::kGenStyleNames[i]; }
	// (lot 1212 styles) LIBERTE: Shift + New held + encoder 8 (Instrument), used by each GEN of lines.
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { surface_->genLiberty = amount; }
	void newSpent() override { surface_->genArmed = false; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	bool soundInitHas() const override { return true; }  // (ergo) INIT: Delete + Browse
#ifdef PUSHRACK_APP
	void appStartAgain() override {
		surface_->startEmpty(true);
	}
#endif
	void soundInit() override {
		surface_->soundInit();
	}
	bool libertyFree() const override { return surface_->c.lines.style % canopee::GS_COUNT == canopee::GS_FREE; }  // (lot2012 retourA)
	bool genPageShown() const override { return surface_->paged() && surface_->pageTab() == core::TAB_PAS && surface_->subShown() == pushcanopee::kPasGen; }  // (lot1512 surface) PAS 2/6 GEN
	bool rackIntoHas() const override { return true; }
#ifdef PUSHRACK_APP
	ExampleHow exampleHow() const override { return EX_HERE; }  // (souris) its scene GEN writes the notes alone
	void exampleGo(int scene) override {
		canopee::Canopee& c = core();
		c.keep("an example");
		if (!c.sceneUsed(scene)) {  // an empty scene is not launched: it takes what plays, then the example over it
			c.fillScene(c.scenes[scene]);
			c.hand[scene] = c.scenes[scene];
		}
		running() ? launchPattern(scene) : selectPattern(scene);
	}
	void exampleGen(uint32_t seed, int style) override {
		surface_->rackSeed(seed, core::seedlaw::givenBack(seed, id));
		surface_->moodFrom(context());
		surface_->genExample(style);
		canopee::Canopee& c = core();
		if (c.scene >= 0) {  // AUTO STORE off: the scene is not kept when it is left
			c.fillScene(c.scenes[c.scene]);
			c.hand[c.scene] = c.scenes[c.scene];
		}
	}
#endif
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		surface_->moodFrom(context());
		surface_->rackGenInto(pattern, seed, style);
	}
	void rackMutate(uint32_t seed, int, float, const char*) override {
		if (seed)
			surface_->mutSeed = seed;
		surface_->moodFrom(context());
		surface_->requestMutate(canopee::MUT_ALL, true);
	}
	void rackAnchor(const char*) override {
		const uint32_t s = undoStamp();
		surface_->requestAnchor(true);
		if (surface_->pendKind != pushcanopee::Surface::PEND_ANCHOR)  // (lot2012 retourA) waiting for the bar: the rack's Undo cancels it
			rackIdleIfNoKeep(s);  // already the anchor: idle
	}

	// --- (2026-11-14, r2, socle) the common sources of the routes (core/ModIn.hpp
	// ModSources: what starts ENV, VEL and RND NOTE) and the names of the sub-pages
	// while a tab is held (Instrument::subPageNames). Added by the socle at the end.
	// (corr2 melodie, M1) The musical mute (COMMUN contract 1): CANOPEE, POLLEN, SOURCE
	// start no new note while Core's notesOff is set (Canopee::notesOff); the
	// note-offs pass, the releases play: Core keeps the channel open (K_HONORED).
	bool notesOffHonored() const override { return true; }
	int modNotesSeen_ = 0;
	/// A note starts in the layers (one more held), at its velocity.
	bool modNoteNow(float& vel) override {
		int n = core().notesOn;
		bool hit = n > modNotesSeen_;
		modNotesSeen_ = n;
		if (hit)
			vel = static_cast<float>(core().lastVel) / 127.f;
		return hit;
	}
	/// (corr2 flux F2, G28) NOTE: the last note played (every engine), volts from C4.
	bool pitchEnvHas() const override { return true; }  // (lot1512 sounddesign) MOD:PITCH on its notes
	/// (lot1512 sounddesign) FOLLOW: its line = the notes sounding (the hand, the
	/// arpeggiator, the sequence; the lowest eight), looked at every 16 samples.
	/// (lot1512 sounddesign, suite) The macros' step locks: the step of the line
	/// shown that plays, and the step held.
	int macroStepNow() const override {
		const pushcanopee::Surface& s = *surface_;
		return s.runningNow && s.line().playing ? s.line().at : -1;
	}
	int macroStepHeld() const override { return surface_->heldStep; }
	core::NoteFrame lineFrame_;
	int lineTick_ = 0;
	bool lineNow(core::NoteFrame& f) override {
		if (++lineTick_ >= 16) {
			lineTick_ = 0;
			lineFrame_ = core::NoteFrame();
			guests::soundingFrame(core().refs, core().velOf, lineFrame_);
		}
		f = lineFrame_;
		return true;
	}
	bool modNotePitch(float& volts) override {
		volts = static_cast<float>(core().lastNote - 60) / 12.f;
		return true;
	}
};

/// (v3 POLLEN) POLLEN: the granular cloud played on the pads; CANOPEE's module
/// with its surface told so (machines/canopee/PushCanopee.hpp, VAR_POLLEN).
struct Pollen : Canopee {
	Pollen() : Canopee(pushcanopee::VAR_POLLEN) {}
};
/// (v3 SOURCE) SOURCE: the voice (VP-330, SPEAK, CHOIR, HARMO).
struct Source : Canopee {
	Source() : Canopee(pushcanopee::VAR_SOURCE) {}
};

#include "../facades/CanopeeFacade.hpp"

Model* modelCanopee = createModel<Canopee, CanopeeWidget>("Canopee");
Model* modelPollen = createModel<Pollen, PollenWidget>("Pollen");  // (v3 POLLEN)
Model* modelSource = createModel<Source, SourceWidget>("Source");  // (v3 SOURCE)
