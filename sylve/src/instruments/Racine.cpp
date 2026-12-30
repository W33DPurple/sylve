// Push RACINE — an original bass machine, built for the Push.
//
// The Rack side only: params, jacks, patch JSON and the panel. The pads, the
// encoders, the strip, the sequencer and the voice are in
// machines/racine/PushRacine.hpp (Rack-free, tested), over the engines of the
// replicas the eight families borrow (machines/racine/Bodies.hpp).
//
// Every control is a Rack param with the id of the table of
// machines/racine/Params.hpp (two sounds of 32, then 17 of the machine, then
// the LFO of each sound, six and six). The Device pages are the surface's own
// (ownDevicePages): they follow the sound edited, A or B (In / Out). The panel is
// drawn here (facades/RacineFacade.hpp), not a picture: a scope of the output
// (and of the side chain when SC IN is patched), the SUB / BODY balance, the
// morph between the families of A and B, the step grid with its playhead, the
// filters named.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/PanelSync.hpp"  // (corr2 flux F9) the panel once a block
#include "../core/Sidechain.hpp"
#include "../core/HarmonyLink.hpp"  // (2026-11-05) wave 3: chord follow
#include "../core/BassLink.hpp"  // (lot1512 son, 4) the note of the line, for FORET's kick
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"  // (2026-11-05) the routes of MOD in the patch
#include "../machines/racine/PushRacine.hpp"
#include "../machines/racine/Genres.hpp"  // (lot 0812C genre)
#include "../machines/racine/RacineClip.hpp"
#include "RackLinks.hpp"  // (2026-11-12) FROM: the same rule as CHANT's

namespace foret {
std::string sampleDocumentsFolder();  // SampleFolders.cpp: Windows' Documents (fm_wt)
}

#ifdef PUSHRACK_APP
struct Racine : Instrument, core::AllScenesMachine {
	ALL_SCENES_MODULE(*surface_, readPanel(), writePanel(), PANEL_PARAM)
#else
struct Racine : Instrument {
#endif
	// The assignable jacks (core/ModIn.hpp, 2026-10-25) are added at the end of
	// each list: the amounts of MOD 1-4, the four MOD inputs, the two CV OUT.
	enum ParamId { ENUMS(PANEL_PARAM, racine::kParamCount), ENUMS(MODAMT_PARAM, core::kModIns), PARAMS_LEN };
	enum InputId { VOCT_INPUT, GATE_INPUT, ACCENT_INPUT, SIDECHAIN_INPUT, ENUMS(MOD_INPUT, core::kModIns), INPUTS_LEN };
	enum OutputId { LEFT_OUTPUT, RIGHT_OUTPUT, SUB_OUTPUT, BODY_OUTPUT, SEND_OUTPUT, CV_OUTPUT, GATE_OUTPUT, ENUMS(CVOUT_OUTPUT, core::kCvOuts), OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	std::unique_ptr<pushracine::Surface> surface_ = std::make_unique<pushracine::Surface>();
	float duckHeld_ = 0.f;  // (2026-11-17) the dip of its own duck, held a second (reportDuck)

	Racine() {
		r1000::shaperBd909();  // (corrlis) its table made here, not on the audio thread
		racine::patchGenres(0);  // (lot 0812C genre) the genres read here, not on the audio thread
		// (2026-11-05, charter § live 9) A new RACINE starts empty: no patch, no
		// line, no scene (the display says what to do). A patch of before loads
		// as it was saved (dataFromJson starts from the start of before).
		surface_->startEmpty();
		surface_->drawLaw = pushracine::kDrawLawLast;  // (lot1512 ondebasse) a new RACINE: the draws of now, written in the patch
		surface_->genSeed = rack::random::u32() | 1u;  // (2026-12-10) a new machine: its own dice, not the same first GEN every time
		surface_->mutateSeed = rack::random::u32() | 1u;
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		for (int id = 0; id < racine::kParamCount; id++) {
			const racine::Spec& s = racine::spec(id);
			std::string name = s.name;
			if (racine::soundOfId(id) >= 0)
				name = std::string(racine::soundOfId(id) == 0 ? "A " : "B ") + name;
			if (s.kind == racine::K_SWITCH) {
				std::vector<std::string> labels;
				char buf[24];
				for (int i = 0; core::deviceStepName(s.steps, i, buf, sizeof(buf)); i++)
					labels.push_back(buf);
				configSwitch(PANEL_PARAM + id, s.min, s.max, s.def, name, labels);
			}
			else if (s.kind == racine::K_NUMBER)
				configParam(PANEL_PARAM + id, s.min, s.max, s.def, name)->snapEnabled = true;
			else
				configParam(PANEL_PARAM + id, s.min, s.max, s.def, name, "", 0.f, 10.f);
			paramQuantities[PANEL_PARAM + id]->description = describe(id);
			paramQuantities[PANEL_PARAM + id]->setValue(surface_->knob[id]);
		}
		configInput(VOCT_INPUT, "V/OCT: pitch, 1 V/oct, 0 V = C4 (a sequencer plays RACINE; a held pad has the voice)");
		configInput(GATE_INPUT, "GATE: note held above 2 V; a cable here takes the place of a neighbouring Chords");
		configInput(ACCENT_INPUT, "ACCENT: above 1 V, the cable's note is accented");
		configInput(SIDECHAIN_INPUT, "SC IN: the kick (audio or envelope) lowers both bands, by SC Depth, with SC Rel");
		configOutput(LEFT_OUTPUT, "OUT L. With no cable in L or R, the machine is heard through Push Core's mixer");
		configOutput(RIGHT_OUTPUT, "OUT R: below the crossover frequency, the same signal as on the left (mono)");
		configOutput(SUB_OUTPUT, "SUB: the low band alone (the sine of the note) (connected, the band leaves the mix)");
		configOutput(BODY_OUTPUT, "BODY: the high band alone (the character), without the echo (connected, the band leaves the mix)");
		configOutput(SEND_OUTPUT, "SEND: what goes to the echo (Echo Snd), for an external tape echo");
		configOutput(CV_OUTPUT, "CV: the note that plays, 1 V/oct");
		configOutput(GATE_OUTPUT, "GATE: 10 V as long as a note plays");
		// The assignable jacks: the target / source by right click on the jack
		// (or its label), or at the Push (Device > MOD 2/3 CV IN, 3/3 CV OUT).
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), "%", 0.f, 100.f)
			    ->description = "Depth of the MOD jack: +5 V at +100 % = the full range of the setting it aims at.";
			configInput(MOD_INPUT + i, string::f("MOD %d: adds to the setting chosen (right click on the jack), without moving its knob", i + 1));
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click on the jack): LFO, ENERGY, envelope, pitch, a setting...", o + 1));
		onSampleRate();
	}

	static std::string describe(int id) {
		int w = racine::localOfId(id);
		if (racine::soundOfId(id) < 0) {
			switch (id) {
				case racine::M_MORPH: return "From sound A to sound B: the Push touch strip. Same family: the settings in between; different families: "
				"both voices in a constant-power crossfade.";
				case racine::M_GLUE: return "Gentle compression of the whole, which steadies the bass.";
				case racine::M_ECHOSEND: return "Send of the body (above the crossover) to the JP-8000's echo (digital, not a tape) and to the SEND jack.";
				case racine::M_TRANSP: return "Transposition of the lines and patterns, in degrees of the mood (the keyboard of the PATTERNS view).";
				case racine::M_MUTATE: return "How much MUTATE changes the pattern.";
				default: return "";
			}
		}
		switch (w) {
			case racine::S_FAMILY: return "Engine of the body, by families (SUB KICK, ACID, ANALOG, OSC, FM, WAVES, PHYSICAL, VOICE): on the Push, "
			"turn = the next one of the family, Shift + turn = the next family. SUB 808 (TR-808), ACID (TB-303), MOOG "
			"(Minimoog), REESE (the JP-8000's Super Saw), FM (DX7), TAURUS (the whole Taurus), PLONK (the Plonk's "
			"physical model), MANGROVE (the Mangrove's formant oscillator), then the plain oscillators: SAW and SQUARE "
			"(the SH-101's VCO), TRI (JP-8000), SYNC (Prophet-5), SUPERSAW (JP-8000), PPG (the PPG Wave's wave memory), "
			"SINE, BASIC (eight waveforms on Tone 1), then CZ PD (the CZ-101's phase distortion), EASEL (the Easel's "
			"complex oscillator), X-MOD (two ARP 2600 VCOs cross-modulated); and: SYRINX (one low-pass and two "
			"band-passes that speak), TX81Z (four FM operators, eight waves), SID (the Commodore 64's 6581 chip), OSCAR "
			"(waves of 24 harmonics, two filters apart); then DEVIL (the TB-303 modified as a Devil Fish), MONOMACH "
			"(eleven machines of the Monomachine), MOTHER32 (Moog Mother-32), SUB 37 (Moog Sub 37, MultiDrive), MBRUTE "
			"(Arturia MicroBrute); and the digital oscillators: MACRO (Plaits, ten models), LOQUEL (VOSIM, summation, "
			"phase), MANIS (saws folded and crushed), CURSUS (a spectrum moved as a block); TRAVELER (Korg 700S: "
			"high-pass and low-pass travelling together, CHORUS waves), CS-30 (Yamaha CS-30: two filters side by side, a "
			"contour each), BUZZER (the YM2149 chip: its hardware envelope as an oscillator), FM DAC (YM2612: "
			"four-operator FM and its crackling 9-bit converter), RASP (POKEY: shift registers), CHAIN (VAST functions "
			"that bend the wave), 1 BIT (the ZX Spectrum's speaker); TAURUS also has the Minitaur (its last native "
			"setting).";
			case racine::S_LFORATE: return "LFO rate: free from 0.05 to 20 Hz, or (Sync) from 4 bars to a 16th note on Core's tempo.";
			case racine::S_LFODEST: return "What the LFO modulates: the cutoff, the pitch, TONE 1 (the width of SQUARE: PWM), the drive or the level.";
			case racine::S_LFODEPTH: return "LFO depth; at 0 it does nothing.";
			case racine::S_LFORETRIG: return "FREE: the LFO runs on its own; NOTE: it restarts at each note.";
			case racine::S_FILTER: return "Filter of the body (same names as FORÊT and the FILTER insert): 303 (the TB-303's diodes), LADDER (the "
			"Minimoog's ladder), MS-20, POLIVOKS, SEM, WASP (the Wasp's CMOS filter), then (Shift on the Push) the "
			"Jupiter-8's IR3109, the Prophet-5's CEM3320, the Polysix's SSM2044, the Odyssey's 4075, the Easel's lopass "
			"gate, the PS-3100's resonators (formants), the Nord Lead 2's high-pass and band-pass. ACID, MOOG and TAURUS "
			"have their own.";
			case racine::S_XOVER: return "Crossover frequency between the SUB and the BODY, 60 to 250 Hz: below it, the sine alone.";
			case racine::S_SUBLVL: return "Level of the SUB, a sine reset at each note, never saturated.";
			case racine::S_SNAP: return "Snap: the pitch starts higher and comes back in a few milliseconds.";
			default: return "";
		}
	}

	// --- (2026-12-02, lot fm_wt) the player's wavetables (machines/neurotable/UserTable.hpp) ------
	~Racine() override {
		neurotable::Worker::get().remove(&surface_->tables);
		neurotable::Worker::get().remove(&surface_->ondeSent.shelf);  // (lot2012 atelier4)
	}
	/// (1.7) SEND of ATELIER: its two sounds, each turned to ONDE.
	int sendPlaces() const override { return 2; }
	void sendPlace(int i, core::SendPlace& p) const override {
		p.set(i, onde::SEND_RACINE, core::SW_ONDE, i ? "SOUND B" : "SOUND A", 0, i ? "B" : "A");
		p.holds(racine::kFamilyShort[math::clamp((i ? surface_->shown.famB : surface_->shown.famA).load(std::memory_order_relaxed), 0, racine::F_COUNT - 1)]);
	}
	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		surface_->sendId = id;
		surface_->tables.setDocuments(foret::sampleDocumentsFolder());
		surface_->tables.setFactory(asset::plugin(pluginInstance, "res/wavetables"));  // (lot 0812C genre) the twelve of the plugin
		surface_->tables.setStore(getPatchStorageDirectory());
		neurotable::Worker::get().add(&surface_->tables);
		neurotable::Worker::get().add(&surface_->ondeSent.shelf);  // (lot2012 atelier4) ATELIER's tables
	}
	void onRemove(const RemoveEvent& e) override {
		neurotable::Worker::get().remove(&surface_->tables);
		neurotable::Worker::get().remove(&surface_->ondeSent.shelf);  // (lot2012 atelier4)
		Instrument::onRemove(e);
	}
	/// Saving the patch: a copy of each file in its storage, as FORET's samples.
	void onSave(const SaveEvent& e) override {
		Instrument::onSave(e);
		surface_->tables.save(surface_->tables.anything() ? createPatchStorageDirectory() : getPatchStorageDirectory());
	}
	/// [{"slot": 1, "path": "...", "cycle": "AUTO"}...], nullptr = none. `only`: these slots (bits).
	json_t* tablesToJson(uint32_t only = 0xFFu) const {
		json_t* list = nullptr;
		for (int s = 0; s < neurotable::kSlots; s++) {
			std::string path;
			int cycle;
			if (!((only >> s) & 1u) || !surface_->tables.saved(s, path, cycle))
				continue;
			if (!list)
				list = json_array();
			json_t* t = json_object();
			json_object_set_new(t, "slot", json_integer(s + 1));
			json_object_set_new(t, "path", json_stringn(path.c_str(), path.size()));
			json_object_set_new(t, "cycle", json_string(neurotable::kCycleNames[cycle]));
			json_array_append_new(list, t);
		}
		return list;
	}
	/// An entry of that list; false = broken.
	static bool tableOfJson(json_t* t, int& slot, std::string& path, int& cycle) {
		json_t* sj = json_object_get(t, "slot");
		json_t* pj = json_object_get(t, "path");
		json_t* cj = json_object_get(t, "cycle");
		if (!json_is_integer(sj) || !json_is_string(pj) || json_integer_value(sj) < 1 || json_integer_value(sj) > neurotable::kSlots)
			return false;
		slot = static_cast<int>(json_integer_value(sj)) - 1;
		path = json_string_value(pj);
		cycle = neurotable::cycleByName(json_is_string(cj) ? json_string_value(cj) : nullptr);
		return !path.empty() && path.size() < 4096;
	}
	/// The patch's slots (absent: all empty). Read by the worker, never here.
	void tablesFromJson(json_t* list) {
		std::string paths[neurotable::kSlots];
		int cycles[neurotable::kSlots] = {};
		if (json_is_array(list))
			for (size_t k = 0; k < json_array_size(list); k++) {
				int slot, cycle;
				std::string path;
				if (tableOfJson(json_array_get(list, k), slot, path, cycle)) {
					paths[slot] = path;
					cycles[slot] = cycle;
				}
			}
		for (int s = 0; s < neurotable::kSlots; s++)
			surface_->tables.restore(s, paths[s], cycles[s]);
	}
	/// UI thread (the menu, a drop): this file for sound `snd`: into the slot
	/// it plays, else the first empty one, chosen at once (one entry of Undo).
	bool tableForSound(int snd, const std::string& path) {
		const int ref = pushracine::yRef(pushracine::kYTable + (snd & 1));
		int slot = static_cast<int>(std::lround(surface_->editor.shown(ref))) - 1;
		if (slot < 0) {
			slot = surface_->tables.firstEmpty();
			if (slot < 0)
				return false;
			surface_->editor.set(ref, static_cast<float>(slot + 1), -77);
			surface_->editor.end(-77);
		}
		surface_->tables.askFile(slot, path);
		return true;
	}

	void onSampleRate() { surface_->setSampleRate(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f); }
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED (the chains are its patterns')
		scenes = racine::kUserPatterns;
		return surface_->player.anyDue();
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Module::onSampleRateChange(e);
		surface_->setSampleRate(e.sampleRate);
	}

	// --- the grammar of every instrument ----------------------------------------
	// (lot 0612, lcxl2) The Launch Control XL's knobs on sound A play the sound
	// edited (A or B, In / Out): what the first page of the encoders turns.
	int xlSoundParam(int paramA) const override {
		const int id = paramA - PANEL_PARAM;
		if (racine::soundOfId(id) != 0)
			return paramA;
		return PANEL_PARAM + racine::soundId(surface_->edit == 1 ? 1 : 0, racine::localOfId(id));
	}
	bool playDirHas() const override { return true; }  // (reanalyse 4, manques) DIRECTION (its play page REVERSE goes over it)
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override {
		const int r = t.ref, y = pushracine::yIndex(r);
		if (r >= 0 && r < racine::kParamCount)
			return PANEL_PARAM + r;
		if (r >= pushracine::kOndeRef && r < pushracine::kOndeRef + 2 * pushracine::kOndeTargetMax)  // ONDE's, on a sound that is ONDE
			return surface_->familyOf((r - pushracine::kOndeRef) / pushracine::kOndeTargetMax) == racine::F_ONDE ? kAutoX + pushracine::Surface::kAutoLanesOnde + r - pushracine::kOndeRef : -1;
		if (y >= 0)  // (29/12) -1: a switch without a lane
			return pushracine::Surface::yLane(y) < 0 ? -1 : kAutoX + pushracine::Surface::yLane(y);
		return pushracine::xIndex(r) >= 0 ? kAutoX + pushracine::xIndex(r) : -1;
	}
#endif
	int autoTarget(int encoder) const override {
		// The strip is a hand on encoder 8 while it is touched: the morph is
		// recorded as a lane like any control.
		if (surface_->stripTouched && encoder == push::kEncoders - 1)
			return PANEL_PARAM + racine::M_MORPH;
		// MOD 2/3 CV IN: encoders 5-8 are the amounts, Rack params too.
		if (surface_->devPage == pushracine::DP_CVIN && encoder >= core::kModIns && encoder < push::kEncoders)
			return MODAMT_PARAM + encoder - core::kModIns;
		// What the encoder turns now: a control of the sound edited (a lane is
		// the param of A or of B, whichever is edited later), or nothing while
		// it writes a lock, a step's setting or a note.
		int id = surface_->encoderParam(encoder);
		if (id >= 0)
			return PANEL_PARAM + id;
		// (r1) SEND A / B, LFO+, SUB+, LAYER, SUB KEY: no params, lanes of their own.
		int lane = surface_->encoderAutoLane(encoder);
		return lane < 0 ? -1 : kAutoX + lane;
	}
	// (r1) The lanes of what is no param: ids after every param (saved by id,
	// none of before moves), read and written on the surface's `son`.
	static constexpr int kAutoX = 30000;
	static bool autoLane(int target) { return target >= kAutoX && target < kAutoX + pushracine::Surface::kAutoLanes; }
	float autoRead(int target) const override { return autoLane(target) ? surface_->autoLaneRead(target - kAutoX) : Instrument::autoRead(target); }
	float* tempCell(int t) override { return t >= PANEL_PARAM && t < PANEL_PARAM + racine::kParamCount ? &surface_->knob[t - PANEL_PARAM] : nullptr; }  // (corrjeu) TEMP
	void autoWrite(int target, float value) override {
		if (autoLane(target))
			surface_->autoLaneWrite(target - kAutoX, value);
		else
			Instrument::autoWrite(target, value);
	}
	float autoDefault(int target) const override { return autoLane(target) ? surface_->autoLaneDefault(target - kAutoX) : Instrument::autoDefault(target); }
	void autoName(int target, char* out, size_t size) const override {
		if (autoLane(target))
			surface_->autoLaneName(target - kAutoX, out, size);
		else
			Instrument::autoName(target, out, size);
	}
	// (corrmod) The settings of the insert's effect, that have no lane: the macros, the XL.
	const core::ModTable* refTable() const override { return &pushracine::jackTable(); }
	int refUnder(int encoder) const override {
		const pushracine::Surface& s = *surface_;
		return s.devPage == pushracine::DP_INSERT && encoder >= 3 && !(s.view() == pushracine::MODE_STEP && s.heldStep >= 0) ? s.insMainRef(encoder - 3) : -1;
	}
	bool refGet(int ref, float& v) const override { return pushracine::insRef(ref) && core::insertRefGet(surface_->ins.s, ref - pushracine::kInsRefBase, v); }
	void refSet(int ref, float v) override {
		if (pushracine::insRef(ref))
			core::insertRefSet(surface_->ins.s, ref - pushracine::kInsRefBase, v);
	}
	/// (corrmod, M15) An ONDE setting of a sound that is of another family.
	bool modTargetIdle(const core::ModTable& table, int index) const override {
		const int j = table.t[index].ref - pushracine::kOndeRef;
		return surface_ && j >= 0 && j < 2 * pushracine::kOndeTargetMax && surface_->familyOf(j / pushracine::kOndeTargetMax) != racine::F_ONDE;
	}
	bool modPassUnder(int encoder) const override {  // ONDE's own links; a step held
		(void) encoder;
		return surface_->ondeShown() || (surface_->view() == pushracine::MODE_STEP && surface_->heldStep >= 0);
	}
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	int latchState() const override { return surface_->latch ? 1 : 0; }
	bool latchShown() const override { return surface_->latchOn(); }  // (lot36)
	void latchOff() override { surface_->toggleLatch(); }
	// The LIVE page (core/Live.hpp): the eight encoders of KEYS, for Push
	// Core's console and the panel.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }  // page 2 of Core's deck (core/Live.hpp)
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }  // (2026-11-05) MOD by gesture
	void liveTurn(int slot, int delta, bool fine) override {
		readPanel();
		surface_->liveEncoder(slot, delta, fine);
		writePanel();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}
	void latchToggle() override { onPushEvent(push::PushEvent::lowerButton(pushracine::KL_LATCH, true)); }

	// (2026-11-13, ultime) the factory, then a row of ? DICE (one a page).
	int browseCount() const override { return pushracine::Surface::browseItems(); }
	int browseCurrent() const override { return surface_->sound; }
	// (2026-11-05) Shift + Browse: the same list, the patches' sound only (the
	// line written stays): "SOUND" on the display.
	// (2026-11-13) A new RACINE: the sound first (Shift at the load = with its line).
	const char* browseWhat() const override {
		return surface_->browseSoundFirst ? (surface_->browseShiftNow ? "PATCH" : "SOUND") : surface_->browseSoundOnly ? "SOUND" : "PATCH";
	}
	bool ownBrowseEvent(const push::PushEvent& e, bool shift) override {
		if (e.type == push::PushEvent::Type::Button && e.button == push::Button::Browse && e.down)
			surface_->browseSoundOnly = shift;  // the list opens: patch, or its sound only
		surface_->browseShiftNow = shift;
		return false;
	}
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const override {
		std::snprintf(id, idSize, "%d", index + 1);
		if (pushracine::Surface::browseIsDice(index)) {
			std::snprintf(name, nameSize, "? %.6s", racine::kFactoryPageNames[index - racine::factory().count]);
			return;
		}
		std::snprintf(name, nameSize, "%s", index >= 0 && index < racine::factory().count ? racine::factory().p[index].name : "");
	}
	void browsePageName(int page, char* out, size_t size) const override {
		if (page >= 0 && page < racine::kFactoryPages)
			std::snprintf(out, size, "%s", racine::kFactoryPageNames[page]);
		else if (page == racine::kFactoryPages && 8 * page < racine::factory().count)  // (relecture) the 89th, then the row of DICE
			std::snprintf(out, size, "MORSING / DICE");
		else if (page >= racine::kFactoryPages && 8 * page >= racine::factory().count)  // (v9) the row of DICE may take two pages
			std::snprintf(out, size, "? DICE");
		else
			std::snprintf(out, size, "factory %d-%d", 8 * page + 1, std::min(8 * page + 8, racine::factory().count));
	}
	void browseLoad(int index) override {
		readPanel();
		// (r1, D3) Shift as it is at the load: ownBrowseEvent() only sees the
		// events while the list is closed, so it was the Shift of the opening.
		surface_->browseShiftNow = shiftHeld();
		surface_->browseLoadAt(index, surface_->browseSoundOnly);
		writePanel();
	}
	// (lot 0812C genre) The genres of a factory patch (core/Genre.hpp): its name,
	// what it is ("trap 808, long and gliding"), the GEN style it sets
	// (BrowseStyles.hpp); the tempo it is meant for when none says one. The
	// row of DICE has none. Encoder 8 in Browse: the genre; GEN follows.
	uint32_t browseGenres(int index) const override { return racine::patchGenres(index); }
	int browseGenreOfGen() const override { return core::genreOfStyleNow(racine::kGenStyleNames, racine::GS_COUNT, surface_->gen.style); }
	void browseGenrePick(int g) override {
		const int st = core::genreStyleFor(g, racine::kGenStyleNames, racine::GS_COUNT, surface_->gen.style);
		if (st < 0 || st == surface_->gen.style)
			return;
		surface_->gen.style = static_cast<uint8_t>(st);
		surface_->guide.say("GEN style: %.8s", racine::genStyleShowName(st));
	}

	// The Device pages: RACINE's own (they follow the sound edited, A or B).
	int ownDevicePages() const override { return 1 + pushracine::kDevPages; }
	int ownDevicePageShown() const override { return surface_->devPage; }
	// (lot1512 ondebasse, contract 6) the links of ONDE of the sound edited, for MOD:ALL
	int modLinkCount() const override { return surface_->modLinkCount(); }
	bool modLinkText(int i, char* src8, char* dst8, float& amount) const override { return surface_->modLinkText(i, src8, dst8, amount); }
	bool modLinkDelete(int i) override { return surface_->modLinkDelete(i); }
	// The eight tabs of the unified charter (core/Tabs.hpp): Device = the next
	// sub-page of the tab, Add Effect = FX.
	const core::TabSet* deviceTabs() const override { return &pushracine::kTabs; }
	/// (dekel vue) FX 5/5 REVERB/ECHO/DUCK up: Device = CORE FX (core/SharedFxPage.hpp).
	int sendDuckPage() const override { return pushracine::DP_SENDDUCK; }
	// Twinned (core/Twin.hpp, 2026-11-03): CHANT next door shows RACINE's own
	// FILTRE, AMPLI and FX 1/3 (the echo, the glue, the duck), of the sound
	// edited, as its pages do; a turn there is a turn of the knob.
	static int twinPage(int t) { return t == 0 ? pushracine::DP_FILTRE : t == 1 ? pushracine::DP_AMPLI : t == 2 ? pushracine::DP_FX : -1; }
	int twinParam(int t, int sub, int enc) const { return sub == 0 && twinPage(t) > 0 ? pushracine::pageParam(twinPage(t), enc, surface_->edit) : -1; }
	// (2026-11-13, ultime v2_a) FX has three sub-pages for the twin, as CANOPEE's:
	// FX 1, SEND/DUCK (the sends to Core's reverb / echo, the duck in detail),
	// INSERT (the effect, MIX, POSITION, its main settings).
	static constexpr int kTwinFxSend = 1, kTwinFxInsert = 2;
	int twinSubs(int t, char* pageName, int sub, size_t nameSize) const override {
		if (pageName && nameSize)
			std::snprintf(pageName, nameSize, "%s",
			              t == 2 && sub == kTwinFxSend     ? core::kSendDuckPageName  // (dekel vue) once SEND/DUCK
			              : t == 2 && sub == kTwinFxInsert ? "INSERT"
			              : twinPage(t) > 0                ? pushracine::kPageNames[twinPage(t)]
			                                               : "");
		return t == 2 ? 3 : twinPage(t) > 0 ? 1 : 0;
	}
	bool twinCell(int t, int sub, int enc, core::TwinCell& c) const override {
		c = core::TwinCell();
		if (t == 2 && sub == kTwinFxSend)
			return surface_->twinSendCell(enc, c);
		if (t == 2 && sub == kTwinFxInsert)
			return surface_->twinInsertCell(enc, c);
		int id = twinParam(t, sub, enc);
		if (id < 0)
			return false;
		const racine::Spec& s = racine::spec(id);
		float v = surface_->knob[id];
		char buf[32];
		surface_->valueText(id, v, buf, sizeof(buf));
		c.on = true;
		std::snprintf(c.name, sizeof(c.name), "%s", s.name);
		std::snprintf(c.value, sizeof(c.value), "%.8s", buf);
		c.norm = s.max > s.min ? math::clamp((v - s.min) / (s.max - s.min), 0.f, 1.f) : 0.f;
		c.positions = static_cast<int16_t>(racine::stepped(id) ? std::lround(s.max - s.min) + 1 : 0);
		return true;
	}
	void twinSet(int t, int sub, int enc, float norm) override {
		if (t == 2 && sub == kTwinFxSend) {  // (v2_a) Son's, or SC Depth / SC Rel (Rack params)
			float v = 0.f;
			int pid = surface_->twinSendSet(enc, norm, v);
			if (pid >= 0)
				params[PANEL_PARAM + pid].setValue(v);
			return;
		}
		if (t == 2 && sub == kTwinFxInsert) {
			surface_->twinInsertSet(enc, norm);
			return;
		}
		int id = twinParam(t, sub, enc);
		if (id < 0)
			return;
		const racine::Spec& s = racine::spec(id);
		float v = s.min + (s.max - s.min) * math::clamp(norm, 0.f, 1.f);
		params[PANEL_PARAM + id].setValue(racine::stepped(id) ? std::round(v) : v);
	}

	// The bank of its own (User, core/UserBank.hpp): the two sounds and the
	// pattern edited, in <Rack user folder>/PushRack/user/Racine/.
	const char* userFolder() const override { return "Racine"; }
	void userCapture() override {
		readPanel();
		surface_->userCapture();
	}
	json_t* userEncode() override {
		const pushracine::Surface::UserSound& u = surface_->userSnap;
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Racine"));
		json_object_set_new(rootJ, "version", json_integer(pushracine::kPatternVersion));
		json_t* knobs = json_object();
		for (int id = 0; id < racine::kParamCount; id++)
			json_object_set_new(knobs, racine::spec(id).key, json_real(u.knob[id]));
		json_object_set_new(rootJ, "knobs", knobs);
		json_object_set_new(rootJ, "pattern", json_string(pushracine::Surface::pack(u.pattern).c_str()));
		json_object_set_new(rootJ, "locks", json_string(pushracine::Surface::locksOf(u.pattern).c_str()));
		// DUO (2026-11-02): B's own line, and its locks by key.
		json_object_set_new(rootJ, "patternB", json_string(pushracine::Surface::pack(u.patternB).c_str()));
		json_object_set_new(rootJ, "locksB", json_string(pushracine::Surface::locksOf(u.patternB).c_str()));
		// The chords of its steps (absent = none), VOICES, the tables of ATELIER it plays.
		const std::string ca = pushracine::Surface::chordsOf(u.pattern), cb = pushracine::Surface::chordsOf(u.patternB);
		if (!ca.empty())
			json_object_set_new(rootJ, "chords", json_string(ca.c_str()));
		if (!cb.empty())
			json_object_set_new(rootJ, "chordsB", json_string(cb.c_str()));
		json_object_set_new(rootJ, "voices", json_string(u.voices > 0 ? "POLY" : "MONO"));
		if (u.ondeSent.any())
			json_object_set_new(rootJ, "ondeSent", json_string(u.ondeSent.text().c_str()));
		char ins[core::kInsertTextMax];
		u.ins.write(ins, sizeof(ins));
		json_object_set_new(rootJ, "insert", json_string(ins));  // core/Insert.hpp, by key
		char gen[160];
		u.gen.write(gen, sizeof(gen));
		json_object_set_new(rootJ, "gen", json_string(gen));  // GEN's settings (Generator.hpp), by name
		char son[16384];  // (2026-11-12) room for the LFO+, (2026-11-13) SUB+, (r2) NATIVE, (lot 0412) the matrix, (lot1512 ondebasse) ONDE
		u.son.write(son, sizeof(son));
		json_object_set_new(rootJ, "son", json_string(son));  // (2026-11-05) sends, glue, duck (Son.hpp)
		// (fm_wt) The files of the USER tables this sound plays (its choice, its locks).
		if (json_t* tables = tablesToJson(pushracine::Surface::tablesUsed(u.son, u.pattern, u.patternB)))
			json_object_set_new(rootJ, "tables", tables);
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* knobs = json_object_get(rootJ, "knobs");
		if (!machine || std::string(json_string_value(machine) ? json_string_value(machine) : "") != "Racine" || !json_is_object(knobs))
			return false;
		pushracine::Surface::UserSound& u = surface_->userIn;
		racine::defaults(u.knob);
		for (int id = 0; id < racine::kParamCount; id++)
			if (json_t* v = json_object_get(knobs, racine::spec(id).key)) {
				const racine::Spec& s = racine::spec(id);
				u.knob[id] = math::clamp(static_cast<float>(json_number_value(v)), s.min, s.max);
			}
		u.pattern.clear();
		if (json_t* p = json_object_get(rootJ, "pattern"))
			pushracine::Surface::unpack(json_string_value(p), u.pattern);
		if (json_t* l = json_object_get(rootJ, "locks"))
			pushracine::Surface::readLocksInto(u.pattern, json_string_value(l));
		// A sound saved before DUO: B has no line of its own (DUO is off in its pattern).
		u.patternB.clear();
		if (json_t* p = json_object_get(rootJ, "patternB"))
			pushracine::Surface::unpack(json_string_value(p), u.patternB);
		if (json_t* l = json_object_get(rootJ, "locksB"))
			pushracine::Surface::readLocksInto(u.patternB, json_string_value(l));
		pushracine::Surface::readChordsInto(u.pattern, json_string_value(json_object_get(rootJ, "chords")));
		pushracine::Surface::readChordsInto(u.patternB, json_string_value(json_object_get(rootJ, "chordsB")));
		// A sound saved before them: VOICES and the tables of ATELIER stay as they are.
		const char* voices = json_string_value(json_object_get(rootJ, "voices"));
		u.voices = !voices ? -1 : std::string(voices) == "POLY" ? 1 : 0;
		u.ondeSent.fromText(json_string_value(json_object_get(rootJ, "ondeSent")));
		// A sound saved before the insert: none.
		json_t* ins = json_object_get(rootJ, "insert");
		u.ins.read(json_is_string(ins) ? json_string_value(ins) : "");
		// A sound saved before GEN: its settings stay as they are.
		json_t* gen = json_object_get(rootJ, "gen");
		u.hasGen = json_is_string(gen);
		u.gen.read(u.hasGen ? json_string_value(gen) : "");
		// (2026-11-05) A sound saved before: RACINE's sends, glue and duck stay.
		json_t* son = json_object_get(rootJ, "son");
		u.hasSon = json_is_string(son);
		u.son.read(u.hasSon ? json_string_value(son) : "");
		// (fm_wt) Its wavetables: the slot that has the file, else an empty one
		// (none free, or no file named: FACTORY).
		{
			int to[neurotable::kSlots] = {};  // 0 = FACTORY, else the slot + 1
			json_t* list = json_object_get(rootJ, "tables");
			for (size_t k = 0; json_is_array(list) && k < json_array_size(list); k++) {
				int slot, cycle;
				std::string path;
				if (tableOfJson(json_array_get(list, k), slot, path, cycle))
					to[slot] = surface_->tables.placeFor(path, cycle) + 1;
			}
			pushracine::Surface::tablesMove(u.son, u.pattern, u.patternB, to);
		}
		return true;
	}
	bool soundInitHas() const override { return true; }  // (corrmod, M18) INIT: Delete + Browse
#ifdef PUSHRACK_APP
	void appSceneBlank(int scene) override {
		// An empty bank can play. Give it a sound too, so it remains visible in SESSION.
		if (!surface_->sceneUsed(scene)) {
			readPanel();
			surface_->nowInto(scene);
		}
	}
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
	void ownDevicePage(int page) override {
		if (surface_->coreInsertWanted(page)) {  // (2026-11-13, ultime v2_a) Add Effect on SEND/DUCK
			askChannelInsert(shiftHeld() ? 1 : 0);  // (r1, D9) Shift = INSERT 2, as the other machines
			return;
		}
		surface_->devicePage(page);
	}
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_->legend(l, shiftLayer);
		return !l.empty();
	}
	const char* pushName() const override { return "Racine"; }
	int linkVoices() const override { return 1; }
	const char* linkTag() const override { return "RACN"; }
	push::PushColor pushColor() const override { return pushracine::kHueA; }
	push::ButtonColor slotColor() const override { return push::ButtonColor::Amber; }
	// (2026-11-04) Duplicate + Clip: the steps into another machine (machines/racine/RacineClip.hpp).
	bool stepsHas() const override { return true; }
	void stepsAbort() override { surface_->recTaps.armed = 0; }
#ifdef PUSHRACK_APP
	int appPlaying() const override { return surface_->shown.step.load(std::memory_order_relaxed); }
	bool appSeqOff() const override { return !surface_->seqOn; }  // (lot36)
	void appSeqOn() override { surface_->seqToggle(); }
	appcore::NoteGrid appNotes() const override { return {surface_->keysLow() + 12 * surface_->keyOctave, push::kPadRows, 3}; }
#endif
	core::StepTarget stepsTarget() const override { return pushracine::clipTarget(); }
	bool stepsCopy(core::StepClip& out, char* why, size_t whySize) override {
		(void) why;
		(void) whySize;
		return pushracine::clipCopy(*surface_, context(), out);
	}
	bool stepsPaste(const core::StepClip& in, char* why, size_t whySize) override {
		(void) why;
		(void) whySize;
		readPanel();
		bool ok = pushracine::clipPaste(*surface_, context(), in);
		writePanel();
		return ok;
	}
	// (souris) Copy, Paste, Double, Clear pattern (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN; }
	int patternCopied(bool) const override { return core::patternBoard<pushracine::PatternWhole>().steps(); }
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override {
		readPanel();
		const int did = pushracine::patternDo(*surface_, a, said, size);
		writePanel();
		return did;
	}

	// Push Session: the eight patterns.
	int patternCount() const override { return racine::kUserPatterns; }
	int currentPattern() const override { return surface_->seqOn && surface_->line < 0 ? surface_->scene : -1; }
	int queuedPattern() const override { return surface_->pendingScene; }
	int64_t chainTicksLeft() const override { return surface_->player.chainLeft16() * machine::kTicksPerStep; }  // (corrjeu) LAST
	uint32_t usedPatterns() const override {
		uint32_t m = 0;
		for (int i = 0; i < racine::kUserPatterns; i++)
			m |= surface_->sceneUsed(i) ? 1u << i : 0u;
		return m;
	}
	// A pattern of Session is a scene: on the next bar (its own rule), or on
	// the bar line already (EVERYBODY ON THE BAR).
	void selectPattern(int pattern) override { surface_->sceneGo(pattern, false, context()); }
	void launchPattern(int pattern) override {
		// On Core's bar: RACINE's clock starts a bar of its own there (its RATE).
		readPanel();
		int64_t at = surface_->barStart(currentTick(), context());
		surface_->applyScene(math::clamp(pattern, 0, racine::kUserPatterns - 1), at / machine::kTicksPerStep, running());
		writePanel();
	}
	// RATE (core/Rate.hpp): Double held + scene button, or Device > OUTPUT, next to MORPH.
	int rateParam() const override { return PANEL_PARAM + racine::M_RATE; }
	int ratePlaying() const override { return surface_->rate(); }
	bool patternStops() const override { return true; }
	void stopPattern() override {
		if (surface_->seqOn)
			surface_->seqToggle();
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

	void onFocusChanged(bool focused) override {
		if (!focused)
			surface_->releaseAll();
	}

	// (corr2 flux F9, G36/F20) THE PANEL BOTH WAYS, not at every sample: a
	// control moved outside (the mouse, a preset, a MIDI map: the param is no
	// longer what was last seen) goes to RACINE; one RACINE moved (the Push, GEN)
	// goes to the param. Every kPanelBlock samples in processAudio and around
	// each gesture (readPanel / writePanel, as before). Before: ~400 params read
	// and compared at each sample. The sound is RACINE's knobs: a Push gesture is
	// heard at once as before; the mouse at most 16 samples (0.3 ms) later.
	static constexpr int kPanelBlock = 16;
	int panelCountdown_ = 0;
	float seenKnob_[racine::kParamCount];
	float seenAmt_[core::kModIns];
	bool seenOk_ = false;
	void syncPanel() {
		bool ok = seenOk_;
		core::panelSync(surface_->knob, seenKnob_, racine::kParamCount, ok, [this](int i) { return params[PANEL_PARAM + i].getValue(); },
		                [this](int i, float v) { params[PANEL_PARAM + i].setValue(v); });
		core::panelSync(surface_->mod.a.amount, seenAmt_, core::kModIns, seenOk_, [this](int i) { return params[MODAMT_PARAM + i].getValue(); },
		                [this](int i, float v) { params[MODAMT_PARAM + i].setValue(v); });
	}
	void readPanel() {
		surface_->takeFree = play_.takeFree;  // (lot 1212, longueurs) Fixed Length + Record
		surface_->scaleNow = &scale();  // (lot 0812B, C3) GEN in the scale's own notes
		syncPanel();
	}
	void writePanel() { syncPanel(); }

	void onPushEvent(const push::PushEvent& e) override {
		readPanel();
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e, context());
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { surface_->capture(s); });
		if (e.type == push::PushEvent::Type::Strip && surface_->stripTouched)
			play_.touchEncoder(push::kEncoders - 1);
		writePanel();
	}
	// Rack transitions and rack ENERGY of the Session page (core/Transition.hpp).
	void onTransition(int kind, float progress) override { surface_->transition(kind, progress); }
	void onRackEnergy(float offset) override { surface_->rackEnergy(offset); }
	// (2026-11-05, charter § live) The rack FILL (Session: Accent held), and
	// Select + a rack scene: the scene as stored by hand.
	void onRackFill(bool on) override { surface_->rackFill(on); }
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
	// (2026-11-05) wave 3: the rack crossfader (core/RackXfade.hpp).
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
	void onTick(int64_t tick) override {
		readPanel();
		surface_->feel = feelParams(0x2AC1Eu, racine::genStyleShowName(surface_->gen.style));  // (lot1512 son, 5) its style  // (2026-11-17, SONS3 jeu) HUMAN
		surface_->player.dir = surface_->playerB.dir = playDir();  // (reanalyse 4, manques) DIRECTION
		surface_->onTick(tick, context());
		writePanel();  // a scene gliding in moves the knobs
	}
	void onTransportReset() override { surface_->onTransportReset(); }
	void onPanic() override { surface_->panic(); }  // (lot 0812F finitions)
	void onHush() override { surface_->hush(); }  // (lot36)

	// --- FREEZE (core/MachineFreeze.hpp, 22/11) ----------------------------------------
	bool freezeHas() const override { return true; }
	bool stripTurns(float v) const override { return surface_->stripTurns(v); }  // (corrjeu)
	/// The line that plays (and B's in DUO: their common multiple), at RATE,
	/// over the passes of its A:B conditions (lot0212).
	int64_t freezeLoopTicks() const override { return surface_->freezeLoopTicks(ratePlaying()); }
	/// (lot0212) The LFOs of A and B on the tempo that are heard.
	void freezeMods(core::FreezeMods& m) const override { surface_->freezeMods(m, ratePlaying()); }
	/// SC IN (FORET's kick in a cable): what it ducks under is in the tape.
	bool freezeIgnoresInput(int input) const override { return input == SIDECHAIN_INPUT; }
	/// (fm_wt) Another machine is in the sound (FM From): not frozen.
	bool freezeHearsOthers() const override { return surface_->fmHears(); }

	/// A factory patch asked for from the menu (the UI thread): loaded here,
	/// on the audio thread, as Browse loads it (Undo takes it back).
	std::atomic<int> menuPatch{-1};
	int publishCount = 0;
	int bassNote_ = -1;  // (lot1512 son, 4) the note of the line, published

	// (2026-11-05) wave 3: chord follow (core/ChordFollow.hpp). The chord of
	// the publisher chosen by FROM (AUTO: a CANOPEE, else a Push Chords, else
	// the first one), found again four times a second; the last chord heard is
	// kept while it publishes (a silence between two chords keeps the line on
	// the chord before).
	int64_t chordFrom_ = -1;
	int chordScan_ = 0;
	int chordSrcSeen_ = -1;
	core::ChordNow chordLast_;
	void readChord(const ProcessArgs& args, core::ChordNow& out) {
		const pushracine::Surface& s = *surface_;
		if (s.chordFollow == core::CF_OFF) {
			out = core::ChordNow();
			chordLast_ = core::ChordNow();
			return;
		}
		core::HarmonyBus& bus = core::HarmonyBus::get();
		if (--chordScan_ <= 0 || s.chordSrc != chordSrcSeen_) {
			chordScan_ = static_cast<int>(args.sampleRate / 4.f);
			chordSrcSeen_ = s.chordSrc;
			// (2026-11-12) The rule shared with CHANT's FROM (RackLinks.hpp), unchanged.
			int64_t best = links::harmonyPublisher(args.frame, s.chordSrc);
			if (best != chordFrom_)
				chordLast_ = core::ChordNow();
			chordFrom_ = best;
		}
		core::HarmonyFrame f;
		if (chordFrom_ < 0 || !bus.readFrom(chordFrom_, args.frame, f)) {
			chordLast_ = core::ChordNow();
		}
		else if (f.chord && f.any()) {
			chordLast_.on = true;
			chordLast_.mask = f.mask;
			chordLast_.root = f.rootPc;
			chordLast_.nextRoot = core::harmonyNextRoot(f, 0);  // (corr2 rythme, R8, contract 4)
		}
		out = chordLast_;
	}

	void processAudio(const ProcessArgs& args) override {
		surface_->takeFree = play_.takeFree;  // (lot 1212, longueurs) Fixed Length + Record
		surface_->scaleNow = &scale();  // (lot 0812B, C3) GEN in the scale's own notes
		const bool panelNow = --panelCountdown_ <= 0;  // (corr2 flux F9) the panel once a block
		if (panelNow) {
			panelCountdown_ = kPanelBlock;
			syncPanel();
		}
		int asked = menuPatch.load(std::memory_order_relaxed) < 0 ? -1 : menuPatch.exchange(-1, std::memory_order_acq_rel);  // (corr3) read first
		if (asked >= 0) {
			surface_->pickPatch(asked);  // (v9 gen browse) GEN's style with it
			writePanel();
		}
		// A target / source chosen by right click (the UI thread), with its Undo;
		// the steps clicked on the panel (RacineFacade.hpp), each with its Undo.
		surface_->takeModAsk();
		surface_->takePanelEdits();
		// The editor of the panel (core/Editor.hpp): values, locks, insert,
		// amounts, buttons, scenes, each with its Undo; SAVE = User.
		surface_->takeEditorAsks(context());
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
		pushracine::In in;
		in.voct = inputs[VOCT_INPUT].getVoltage();
		in.gate = inputs[GATE_INPUT].getVoltage();
		in.accent = inputs[ACCENT_INPUT].getVoltage();
		in.gatePatched = inputs[GATE_INPUT].isConnected();
		// A Chords next door, where no cable is in GATE: its bass is that cable.
		{
			core::NoteFrame nf;
			if (takeNotes(args, in.gatePatched, surface_->keysNote.active, nf)) {
				in.voct = nf.pitch[0];
				in.gate = nf.gate[0];
			}
		}
		in.sidechainPatched = inputs[SIDECHAIN_INPUT].isConnected();
		in.sidechain = in.sidechainPatched ? inputs[SIDECHAIN_INPUT].getVoltageSum() : 0.f;
		// SC IN empty: the side-chain bus (a kick published by FORET, core/Sidechain.hpp).
		in.sidechainBus = core::SidechainBus::get().read(args.frame);
		in.frame = args.frame;  // GEN: the age of FORET's kick pattern (core::KickPattern)
		readChord(args, in.chord);  // (2026-11-05) wave 3: chord follow
		surface_->shown.scWired.store(in.sidechainPatched, std::memory_order_relaxed);
		in.bpm = transport().bpm.load(std::memory_order_relaxed);
		for (int i = 0; i < core::kModIns; i++) {
			in.modWired[i] = inputs[MOD_INPUT + i].isConnected();
			in.mod[i] = inputs[MOD_INPUT + i].getVoltage();
		}
		for (int o = 0; o < core::kCvOuts; o++)
			in.cvOutWired[o] = outputs[CVOUT_OUTPUT + o].isConnected();
		// A band on its own jack leaves the mix (OUT L/R, Push Core, the echo).
		in.subWired = outputs[SUB_OUTPUT].isConnected();
		in.bodyWired = outputs[BODY_OUTPUT].isConnected();
		in.notesOff = notesOff.load(std::memory_order_relaxed);  // (corr2 rythme, R1)
		surface_->engineFrozen = freezeEngineOff();  // (freeze, 22/11) FROZEN: the tape plays
		pushracine::Out out = surface_->process(in, context(), voiceOn());
		// (lot1512 son, 4) The note of the line (the last struck: a rest keeps it), for FORET's
		// kick when its K.BASS is on (core/BassLink.hpp). Nothing else reads it.
		if (out.gate > 5.f)
			bassNote_ = static_cast<int>(std::lround(out.cv * 12.f)) + 60;
		core::BassBus::get().publish(id, args.frame, bassNote_);
		if (surface_->tableEdited) {  // (fm_wt) another wavetable by the hand: the tape has the one before
			surface_->tableEdited = false;
			freezeThaw(core::FZW_EDIT);
		}
		// (fm_wt) The FM of another machine came while the tape records or plays
		// (a lock, an automation, a chained pattern): back to the machine.
		if (freeze_.active() && surface_->fmPlays())
			freezeThaw(core::FZW_FM);
		// (2026-11-17, crash test) THE REPORT (core/Sidechain.hpp): how deep RACINE
		// ducks itself under the kick (held a second), so that Push Core shows
		// "+M" over its channel when Core's DUCK dips it too.
		{
			float dip = 1.f - surface_->shown.duck.load(std::memory_order_relaxed);
			duckHeld_ = std::max(dip, duckHeld_ - args.sampleTime);
			if ((args.frame & 63) == 0)
				core::SidechainBus::get().reportDuck(id, args.frame, duckHeld_ > 0.01f ? duckHeld_ : 0.f);
		}
		outputs[LEFT_OUTPUT].setVoltage(out.left);
		outputs[RIGHT_OUTPUT].setVoltage(out.right);
		outputs[SUB_OUTPUT].setVoltage(clamp(out.sub, -12.f, 12.f));  // (corrlis) a damaged patch: 21 V
		outputs[BODY_OUTPUT].setVoltage(clamp(out.body, -12.f, 12.f));
		outputs[SEND_OUTPUT].setVoltage(out.send);
		outputs[CV_OUTPUT].setVoltage(out.cv);
		outputs[GATE_OUTPUT].setVoltage(out.gate);
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(out.cvOut[o]);
		// No cable in L or R: Push Core mixes the machine by itself. The send, CV
		// and GATE are taps; a band whose jack is cabled is no longer in the mix.
		shareAudio(args, out.left, out.right, outputs[LEFT_OUTPUT].isConnected() || outputs[RIGHT_OUTPUT].isConnected());
		// (2026-11-05, sound batch) SEND A / B (FX 1/4): the output to Core's
		// shared reverb and echo (core/SharedFx.hpp); 0 = nothing more.
		{
			// (2026-11-12) OUTPUT SAFE: the sends take all but the SUB (out.subMix,
			// 0 when RAW: the whole output, as before).
			float sa = surface_->played.sendA, sb = surface_->played.sendB;  // (2026-11-13) as they play: a lock, a jack
			float l = out.left - out.subMix, r = out.right - out.subMix;
			float sc = surface_->son.sendC, sd = surface_->son.sendD;  // (2026-11-20, volume2) buses C, D
			shareSends(args, l * sa, r * sa, l * sb, r * sb, l * sc, r * sc, l * sd, r * sd);
		}
		// The panel follows even when the Push is on another instrument (the
		// steps clicked, the jacks assigned): published every 256 samples.
		if (++publishCount >= 256) {
			publishCount = 0;
			surface_->publish(context());
		}
		if (panelNow)
			syncPanel();  // (corr2 flux F9) what this block's first sample moved
	}

	void render(core::Canvas& c) override {
		surface_->render(c, context());
		surface_->publish(context());
		char buf[64];
		surface_->status(buf, sizeof(buf), context());
		setStatus("%s", buf);
	}

	// --- the patch ------------------------------------------------------------------
	// Version 1; version 3 (2026-10-25): a velocity a step in "patterns", and
	// "locks", the locks by key (core/StepGrammar.hpp); version 2 (2026-10-24):
	// eight locks a step in "patterns" (the
	// four of version 1 are read too), the LFO params after the others (a
	// scene of version 1 has 81 values: its LFOs stay as they are). A field
	// that is missing keeps what the machine has. (2026-10-27) "autoStore":
	// AUTO STORE of the scenes; absent (a patch of before) = off.
	/// (patterns32) GEN's target in the patch: a slot (as listed, the line at 8),
	/// a line of B = 9 + that (as before) for page A and the line; B1-D8 as
	/// 100 + slot (A) and 200 + slot (B), which an old RACINE does not read.
	static int genTargetSaved(int t) {
		const int laneB = pushracine::Surface::kLaneB;
		if (t < 0)
			return -1;
		bool b = t >= laneB;
		int slot = b ? t - laneB : t;
		int j = racine::slotToSaved(slot);
		if (j <= 8)
			return b ? j + 9 : j;
		return (b ? 200 : 100) + slot;
	}
	static int genTargetLoaded(int v) {
		const int laneB = pushracine::Surface::kLaneB;
		if (v < 0)
			return -1;
		if (v >= 200)
			return laneB + math::clamp(v - 200, 0, racine::kLineSlot);
		if (v >= 100)
			return math::clamp(v - 100, 0, racine::kLineSlot);
		if (v >= 9)
			return laneB + racine::savedToSlot(math::clamp(v - 9, 0, 8));
		return racine::savedToSlot(v);
	}
	json_t* dataToJson() override {
		pushracine::Surface& s = *surface_;
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "version", json_integer(pushracine::kPatternVersion));
		json_object_set_new(rootJ, "voice", voiceToJson());
		json_object_set_new(rootJ, "mode", json_integer(s.mode));
		json_object_set_new(rootJ, "edit", json_integer(s.edit));
		if (s.ondeSentNow.any())  // (lot2012 atelier4) ATELIER's tables; absent = none
			json_object_set_new(rootJ, "ondeSent", json_string(s.ondeSentNow.text().c_str()));
		if (s.drawLaw > pushracine::kDrawLaw1)
			json_object_set_new(rootJ, "drawLaw", json_integer(s.drawLaw));  // (lot1512 ondebasse) absent = law 1
		json_object_set_new(rootJ, "latch", json_boolean(s.latch));
		json_object_set_new(rootJ, "seqOn", json_boolean(s.seqOn));
		// (patterns32) The slots as the patch has always listed them: A1-A8 0-7,
		// the line 8, B1-D8 9-32 (racine::slotToSaved).
		json_object_set_new(rootJ, "selected", json_integer(racine::slotToSaved(s.selected)));
		json_object_set_new(rootJ, "lastUser", json_integer(racine::slotToSaved(s.lastUser)));
		json_object_set_new(rootJ, "playing", json_integer(racine::slotToSaved(s.player.playing)));
		json_object_set_new(rootJ, "line", json_integer(s.line));
		json_object_set_new(rootJ, "sound", json_integer(s.sound));
		json_object_set_new(rootJ, "mutateSeed", json_integer(s.mutateSeed));
		json_object_set_new(rootJ, "keyOctave", json_integer(s.keyOctave));
		json_object_set_new(rootJ, "follow", json_boolean(s.follow));
		json_object_set_new(rootJ, "transposeLatch", json_boolean(s.transposeLatch));
		json_object_set_new(rootJ, "syncBeat", json_boolean(s.syncBeat));
		// (patterns32) The lists: page A and the line (nine, as before), then B-D
		// as far as a scene holds something.
		const int savedSlots = racine::slotToSaved(s.savedScenes() - 1) + 1 > 9 ? racine::slotToSaved(s.savedScenes() - 1) + 1 : 9;
		json_t* pats = json_array();
		for (int j = 0; j < savedSlots; j++)
			json_array_append_new(pats, json_string(s.packPattern(racine::savedToSlot(j)).c_str()));
		json_object_set_new(rootJ, "patterns", pats);
		// The locks again, by the key of their control (version 3, the charter):
		// a later version whose ids moved still finds them.
		json_t* locks = json_array();
		for (int j = 0; j < savedSlots; j++)
			json_array_append_new(locks, json_string(s.locksText(racine::savedToSlot(j)).c_str()));
		json_object_set_new(rootJ, "locks", locks);
		// DUO (2026-11-02, version 4): B's own lines and their locks by key;
		// "patterns" carries each step's ENV, then DUO and the chain.
		json_t* patsB = json_array();
		json_t* locksB = json_array();
		for (int j = 0; j < savedSlots; j++) {
			const int p = racine::savedToSlot(j);
			json_array_append_new(patsB, json_string(s.packPatternB(p).c_str()));
			json_array_append_new(locksB, json_string(pushracine::Surface::locksOf(s.bankB[p]).c_str()));
		}
		json_object_set_new(rootJ, "patternsB", patsB);
		json_object_set_new(rootJ, "locksB", locksB);
		{  // (lot1512 ondebasse) VOICES POLY: the chords of the steps (absent = none)
			json_t* ch = json_array();
			json_t* chB = json_array();
			bool any = false;
			for (int j = 0; j < savedSlots; j++) {
				const int p = racine::savedToSlot(j);
				const std::string a = pushracine::Surface::chordsOf(s.bank[p]), b = pushracine::Surface::chordsOf(s.bankB[p]);
				any = any || !a.empty() || !b.empty();
				json_array_append_new(ch, json_string(a.c_str()));
				json_array_append_new(chB, json_string(b.c_str()));
			}
			if (any) {
				json_object_set_new(rootJ, "chords", ch);
				json_object_set_new(rootJ, "chordsB", chB);
			}
			else {
				json_decref(ch);
				json_decref(chB);
			}
		}
		// (2026-11-16) The variations kept on the pads of Track (absent = none).
		{
			json_t* vars = nullptr;
			for (int p = 0; p < racine::kUserPatterns; p++)
				for (int k = 0; k < pushracine::kVarSlots; k++) {
					if (!((s.varUsed[p] >> k) & 1u))
						continue;
					if (!vars)
						vars = json_array();
					json_t* v = json_object();
					json_object_set_new(v, "p", json_integer(p));
					json_object_set_new(v, "k", json_integer(k));
					json_object_set_new(v, "a", json_string(pushracine::Surface::pack(s.varLine[0][p][k]).c_str()));
					json_object_set_new(v, "b", json_string(pushracine::Surface::pack(s.varLine[1][p][k]).c_str()));
					// (lot 1412, condverrou) their locks by key too (the conditions, the
					// X / Y settings, RATCH / VEL: what the hex does not carry); absent = as before.
					const std::string la = pushracine::Surface::locksOf(s.varLine[0][p][k]), lb = pushracine::Surface::locksOf(s.varLine[1][p][k]);
					if (!la.empty())
						json_object_set_new(v, "la", json_string(la.c_str()));
					if (!lb.empty())
						json_object_set_new(v, "lb", json_string(lb.c_str()));
					// VOICES POLY: their chords too (absent = none).
					const std::string ca = pushracine::Surface::chordsOf(s.varLine[0][p][k]), cb = pushracine::Surface::chordsOf(s.varLine[1][p][k]);
					if (!ca.empty())
						json_object_set_new(v, "ca", json_string(ca.c_str()));
					if (!cb.empty())
						json_object_set_new(v, "cb", json_string(cb.c_str()));
					json_array_append_new(vars, v);
				}
			if (vars)
				json_object_set_new(rootJ, "variations", vars);
		}
		// MUTATE anchored (2026-11-03): the anchor of each line that is a variation.
		json_object_set_new(rootJ, "mutateAnchors", json_string(s.anchorsText().c_str()));
		// (2026-11-13, ultime v2_a) their locks by key (SEND A / B, LFO+, SUB+, the
		// insert's encoders 4-8 are not in the hex); written only when there are some.
		{
			std::string al = s.anchorLocksText();
			if (!al.empty())
				json_object_set_new(rootJ, "mutateAnchorLocks", json_string(al.c_str()));
			al = s.anchorLocksText(pushracine::Surface::chordsOf);  // and their chords
			if (!al.empty())
				json_object_set_new(rootJ, "mutateAnchorChords", json_string(al.c_str()));
		}
		json_object_set_new(rootJ, "scene", json_integer(s.scene));
		json_t* scenes = json_array();
		for (int i = 0; i < s.savedScenes(); i++) {  // (patterns32) a light patch
			if (!s.sceneSound[i]) {
				json_array_append_new(scenes, json_null());
				continue;
			}
			json_t* v = json_array();
			for (int k = 0; k < racine::kParamCount; k++)
				json_array_append_new(v, json_real(s.sceneKnob[i][k]));
			json_array_append_new(scenes, v);
		}
		json_object_set_new(rootJ, "scenes", scenes);
		// AUTO STORE (2026-10-27): a scene left keeps what it played.
		json_object_set_new(rootJ, "autoStore", json_boolean(s.autoStore));
		if (s.polyVoices)
			json_object_set_new(rootJ, "voices", json_string("POLY"));  // (lot1512 ondebasse) absent = MONO
		if (s.stageFocus != 0)
			json_object_set_new(rootJ, "stageFocus", json_integer(s.stageFocus));  // (lot1512 ondebasse) ETAGES' mute / solo, absent = ALL
		json_object_set_new(rootJ, "chainScene", json_boolean(s.chainScene));  // (2026-12-01) absent: NOTES
		if (s.chainBare())  // (2312 chaine) the scene that plays has no sound of its own (absent: AUTO STORE keeps what plays)
			json_object_set_new(rootJ, "chainBare", json_true());
		// (2026-11-05) RACK NRG, and the scenes as stored by hand (Select + scene).
		json_object_set_new(rootJ, "rackNrg", json_integer(s.rackNrg));
		if (s.genKeep)  // (r2) KEEP of the page GEN (absent = nothing kept)
			json_object_set_new(rootJ, "genKeep", json_integer(s.genKeep));
		// (2026-11-05) wave 3: chord follow, [CHORDS, FROM].
		{
			json_t* cf = json_array();
			json_array_append_new(cf, json_integer(s.chordFollow));
			json_array_append_new(cf, json_integer(s.chordSrc));
			json_object_set_new(rootJ, "chordFollow", cf);
		}
		// (2026-11-12) OUTPUT: SAFE (the SUB mono, the guard) or RAW.
		json_object_set_new(rootJ, "outSafe", json_boolean(s.outSafe));
		json_object_set_new(rootJ, "subWhole", json_boolean(s.subWhole));  // (lot 0812I kickbasse)
		json_object_set_new(rootJ, "browseSound", json_boolean(s.browseSoundFirst));  // (2026-11-13)
		json_object_set_new(rootJ, "styleFree", json_true());  // (2026-11-16) saved since FREE: GEN's styles are the player's
		{
			json_t* hands = json_array();
			json_t* handIns = json_array();
			json_t* handGens = json_array();
			json_t* handSons = json_array();
			char text[core::kInsertTextMax];  // (FIX2) was 1536: the hand's insert line cut
			for (int i = 0; i < s.savedScenes(); i++) {  // (patterns32)
				if (!s.handSound[i]) {
					json_array_append_new(hands, json_null());
					json_array_append_new(handIns, json_null());
					json_array_append_new(handGens, json_null());
					json_array_append_new(handSons, json_null());
					continue;
				}
				{
					char sonText[16384];  // (lot1512 ondebasse) a sound of ONDE: more than an insert's line
					s.handSon[i].write(sonText, sizeof(sonText));
					json_array_append_new(handSons, json_string(sonText));
				}
				json_t* v = json_array();
				for (int k = 0; k < racine::kParamCount; k++)
					json_array_append_new(v, json_real(s.handKnob[i][k]));
				json_array_append_new(hands, v);
				s.handIns[i].write(text, sizeof(text));
				json_array_append_new(handIns, json_string(text));
				s.handGen[i].write(text, sizeof(text));
				json_array_append_new(handGens, json_string(text));
			}
			json_object_set_new(rootJ, "handScenes", hands);
			json_object_set_new(rootJ, "handInserts", handIns);
			json_object_set_new(rootJ, "handGens", handGens);
			json_object_set_new(rootJ, "handSons", handSons);
		}
		// The insert (core/Insert.hpp), by key: now and in each scene stored.
		char insText[core::kInsertTextMax];
		s.ins.s.write(insText, sizeof(insText));
		json_object_set_new(rootJ, "insert", json_string(insText));
		json_t* sceneIns = json_array();
		for (int i = 0; i < s.savedScenes(); i++) {  // (patterns32)
			s.sceneIns[i].write(insText, sizeof(insText));
			json_array_append_new(sceneIns, json_string(insText));
		}
		json_object_set_new(rootJ, "sceneInserts", sceneIns);
		// (2026-11-05, sound batch) The sends to Core's shared effects, the glue
		// and the duck in detail (Son.hpp): now and in each scene.
		{
			char sonText[16384];  // (2026-11-12) room for the LFO+, (2026-11-13) SUB+, (r2) NATIVE, (lot 0412) the matrix, (lot1512 ondebasse) ONDE
			s.son.write(sonText, sizeof(sonText));
			json_object_set_new(rootJ, "son", json_string(sonText));
			json_t* sceneSons = json_array();
			for (int i = 0; i < s.savedScenes(); i++) {  // (patterns32)
				s.sceneSon[i].write(sonText, sizeof(sonText));
				json_array_append_new(sceneSons, json_string(sonText));
			}
			json_object_set_new(rootJ, "sceneSons", sceneSons);
		}
		// GEN (Generator.hpp): its settings now and in each scene, its seed, the
		// pattern it wrote last (2026-10-26; absent = the defaults, nothing written).
		{
			char genText[160];
			s.gen.write(genText, sizeof(genText));
			json_object_set_new(rootJ, "gen", json_string(genText));
			json_t* sceneGens = json_array();
			for (int i = 0; i < s.savedScenes(); i++) {  // (patterns32)
				s.sceneGen[i].write(genText, sizeof(genText));
				json_array_append_new(sceneGens, json_string(genText));
			}
			json_object_set_new(rootJ, "sceneGens", sceneGens);
			json_object_set_new(rootJ, "genSeed", json_integer(static_cast<json_int_t>(s.genSeed)));
			json_object_set_new(rootJ, "genTarget", json_integer(genTargetSaved(s.genTarget)));
			if (s.genPatch >= 0)  // (v9 gen browse) the sound Browse set GEN's style from (absent: none)
				json_object_set_new(rootJ, "genPatch", json_integer(s.genPatch));
		}
		// (lot2012 arp) The arpeggiator of the keys (PAS 7/7 ARP), now and in each
		// scene (absent: off, as before).
		{
			char at[64];
			arp::ArpSettings now;
			now.from(s.arpK);
			now.write(at, sizeof(at));
			json_object_set_new(rootJ, "arp", json_string(at));
			json_t* sa = json_array();
			json_t* ha = json_array();
			for (int i = 0; i < s.savedScenes(); i++) {
				s.sceneArp[i].write(at, sizeof(at));
				json_array_append_new(sa, json_string(at));
				s.handArp[i].write(at, sizeof(at));
				json_array_append_new(ha, json_string(at));
			}
			json_object_set_new(rootJ, "sceneArps", sa);
			json_object_set_new(rootJ, "handArps", ha);
		}
		// The assignable jacks, by the key of their target (core/ModIn.hpp):
		// the player's cabling, not in the scenes. Absent = nothing assigned.
		const core::ModTable& mt = pushracine::jackTable();
		json_t* modIn = json_array();
		for (int i = 0; i < core::kModIns; i++) {
			json_t* m = json_object();
			const char* key = s.mod.targetKey(i, mt);
			json_object_set_new(m, "target", key[0] ? json_string(key) : json_null());
			json_object_set_new(m, "amount", json_real(s.mod.a.amount[i]));
			json_array_append_new(modIn, m);
		}
		json_object_set_new(rootJ, "modIn", modIn);
		json_t* cvOut = json_array();
		for (int o = 0; o < core::kCvOuts; o++) {
			json_t* m = json_object();
			const char* key = s.mod.sourceKey(o, mt);
			json_object_set_new(m, "source", key[0] ? json_string(key) : json_null());
			json_array_append_new(cvOut, m);
		}
		json_object_set_new(rootJ, "cvOut", cvOut);
		facade::modRoutesToJson(rootJ, s.mod, mt);  // (2026-11-05) MOD by gesture
		if (json_t* tables = tablesToJson())  // (fm_wt) the player's wavetables (absent: none)
			json_object_set_new(rootJ, "tables", tables);
		// The editor of the panel: follow the Push, the tab and sound shown
		// (2026-10-26; absent = the panel's own tab, not following).
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(s.editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(s.editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(s.editor.panelElement.load()));
		json_object_set_new(rootJ, "editor", ed);
		// The LIVE page (core/Live.hpp), by key: the player's layout.
		json_object_set_new(rootJ, "live", facade::liveToJson(s.liveSet, mt));
		{  // (corrlis) the level of a GEN still sought; absent: none
			const std::string level = surface_->levelSave();
			if (!level.empty())
				json_object_set_new(rootJ, "genLevel", json_string(level.c_str()));
		}
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		pushracine::Surface& s = *surface_;
		// (2026-11-05) The start of a patch of before (PsyRoll in scene 1): what
		// the patch lacks stays as it was then; RACK NRG A<>B unless it says.
		s.startLegacy();
		{  // (lot2012 atelier4) ATELIER's tables; absent = none
			onde::SentTables t;
			json_t* oj = json_object_get(rootJ, "ondeSent");
			if (json_is_string(oj))
				t.fromText(json_string_value(oj));
			s.ondeSentTo(t);
		}
		voiceFromJson(rootJ);
		auto integer = [&](const char* key, int lo, int hi, int& out) {
			if (json_t* v = json_object_get(rootJ, key))
				out = math::clamp(static_cast<int>(json_integer_value(v)), lo, hi);
		};
		auto boolean = [&](const char* key, bool& out) {
			if (json_t* v = json_object_get(rootJ, key))
				out = json_boolean_value(v);
		};
		integer("mode", 0, pushracine::MODE_SOUND - 1, s.mode);
		integer("edit", 0, 1, s.edit);
		s.drawLaw = pushracine::kDrawLaw1;  // (lot1512 ondebasse) a patch of before: law 1
		integer("drawLaw", pushracine::kDrawLaw1, pushracine::kDrawLawLast, s.drawLaw);
		boolean("latch", s.latch);
		boolean("seqOn", s.seqOn);
		// (patterns32) as listed in the patch: the line at 8 (racine::savedToSlot).
		integer("selected", 0, racine::kUserPatterns, s.selected);
		s.selected = racine::savedToSlot(s.selected);
		integer("lastUser", 0, racine::kUserPatterns, s.lastUser);
		s.lastUser = math::clamp(racine::savedToSlot(s.lastUser), 0, racine::kUserPatterns - 1);
		integer("playing", 0, racine::kUserPatterns, s.player.playing);
		s.player.playing = racine::savedToSlot(s.player.playing);
		integer("line", -1, racine::kLineCount - 1, s.line);
		integer("sound", -1, racine::factory().count - 1, s.sound);
		// (trous) all 32 bits: a die past 2^31 (one in two) came back 0, the same MUTATE after each reload
		if (json_t* sd = json_object_get(rootJ, "mutateSeed"))
			if (json_is_integer(sd))
				s.mutateSeed = static_cast<uint32_t>(json_integer_value(sd));
		integer("keyOctave", -pushracine::kMaxOctave, pushracine::kMaxOctave, s.keyOctave);
		boolean("follow", s.follow);
		boolean("transposeLatch", s.transposeLatch);
		boolean("syncBeat", s.syncBeat);
		if (json_t* pats = json_object_get(rootJ, "patterns"))
			for (int j = 0; j <= racine::kUserPatterns && j < static_cast<int>(json_array_size(pats)); j++)
				s.unpackPattern(racine::savedToSlot(j), json_string_value(json_array_get(pats, j)));
		if (json_t* locks = json_object_get(rootJ, "locks"))
			for (int j = 0; j <= racine::kUserPatterns && j < static_cast<int>(json_array_size(locks)); j++)
				s.readLocksText(racine::savedToSlot(j), json_string_value(json_array_get(locks, j)));
		// DUO: B's lines (a patch from before them: none, and DUO is off in its patterns).
		for (racine::Pattern& p : s.bankB)
			p.clear();
		if (json_t* patsB = json_object_get(rootJ, "patternsB"))
			for (int j = 0; j <= racine::kUserPatterns && j < static_cast<int>(json_array_size(patsB)); j++)
				s.unpackPatternB(racine::savedToSlot(j), json_string_value(json_array_get(patsB, j)));
		if (json_t* locksB = json_object_get(rootJ, "locksB"))
			for (int j = 0; j <= racine::kUserPatterns && j < static_cast<int>(json_array_size(locksB)); j++)
				pushracine::Surface::readLocksInto(s.bankB[racine::savedToSlot(j)], json_string_value(json_array_get(locksB, j)));
		if (json_t* ch = json_object_get(rootJ, "chords"))  // (lot1512 ondebasse) absent: no chord
			for (int j = 0; j <= racine::kUserPatterns && j < static_cast<int>(json_array_size(ch)); j++)
				pushracine::Surface::readChordsInto(s.bank[racine::savedToSlot(j)], json_string_value(json_array_get(ch, j)));
		if (json_t* ch = json_object_get(rootJ, "chordsB"))
			for (int j = 0; j <= racine::kUserPatterns && j < static_cast<int>(json_array_size(ch)); j++)
				pushracine::Surface::readChordsInto(s.bankB[racine::savedToSlot(j)], json_string_value(json_array_get(ch, j)));
		// (2026-11-16) The variations kept (absent, a patch of before: none).
		for (uint8_t& u : s.varUsed)
			u = 0;
		if (json_t* vars = json_object_get(rootJ, "variations")) {
			size_t vi;
			json_t* v;
			json_array_foreach(vars, vi, v) {
				int p = static_cast<int>(json_integer_value(json_object_get(v, "p")));
				int k = static_cast<int>(json_integer_value(json_object_get(v, "k")));
				const char* a = json_string_value(json_object_get(v, "a"));
				const char* b = json_string_value(json_object_get(v, "b"));
				if (p < 0 || p >= racine::kUserPatterns || k < 0 || k >= pushracine::kVarSlots || !a)
					continue;
				if (!pushracine::Surface::unpack(a, s.varLine[0][p][k]))
					continue;
				if (!b || !pushracine::Surface::unpack(b, s.varLine[1][p][k]))
					s.varLine[1][p][k].clear();
				if (const char* la = json_string_value(json_object_get(v, "la")))  // (lot 1412, condverrou)
					pushracine::Surface::readLocksInto(s.varLine[0][p][k], la);
				if (const char* lb = json_string_value(json_object_get(v, "lb")))
					pushracine::Surface::readLocksInto(s.varLine[1][p][k], lb);
				pushracine::Surface::readChordsInto(s.varLine[0][p][k], json_string_value(json_object_get(v, "ca")));
				pushracine::Surface::readChordsInto(s.varLine[1][p][k], json_string_value(json_object_get(v, "cb")));
				s.varUsed[p] = static_cast<uint8_t>(s.varUsed[p] | (1u << k));
			}
		}
		// MUTATE's anchors (absent, a patch of before: none, the first MUTATE takes the line as it is).
		{
			json_t* anchorsJ = json_object_get(rootJ, "mutateAnchors");
			s.readAnchorsText(json_is_string(anchorsJ) ? json_string_value(anchorsJ) : nullptr);
			json_t* anchorLocksJ = json_object_get(rootJ, "mutateAnchorLocks");  // (v2_a) absent: as before
			s.readAnchorLocksText(json_is_string(anchorLocksJ) ? json_string_value(anchorLocksJ) : nullptr);
			s.readAnchorLocksText(json_string_value(json_object_get(rootJ, "mutateAnchorChords")), pushracine::Surface::readChordsInto);
		}
		integer("scene", 0, racine::kUserPatterns - 1, s.scene);
		if (json_t* scenes = json_object_get(rootJ, "scenes"))
			for (int i = 0; i < racine::kUserPatterns && i < static_cast<int>(json_array_size(scenes)); i++) {
				json_t* v = json_array_get(scenes, i);
				s.sceneSound[i] = json_is_array(v);
				if (!s.sceneSound[i])
					continue;
				s.sceneKnob[i][racine::M_RATE] = racine::spec(racine::M_RATE).def;  // a patch from before RATE: NORMAL
				for (int k = 0; k < racine::kParamCount && k < static_cast<int>(json_array_size(v)); k++) {
					const auto& range = racine::spec(k);
					json_t* value = json_array_get(v, k);
					if (json_is_number(value))
						s.sceneKnob[i][k] = math::clamp(static_cast<float>(json_number_value(value)), range.min, range.max);
				}
			}
		// AUTO STORE: a patch saved before it plays its scenes as it was saved
		// (off); a new RACINE has it on (the Surface's default, onReset).
		s.chainScene = json_is_true(json_object_get(rootJ, "chainScene"));
		{  // (lot1512 ondebasse) VOICES: absent = MONO (a patch of before)
			json_t* vJ = json_object_get(rootJ, "voices");
			s.polyVoices = json_is_string(vJ) && std::string(json_string_value(vJ)) == "POLY";
			s.polyAllOff();
		}
		s.stageFocus = 0;  // (lot1512 ondebasse) ETAGES' mute / solo: absent = ALL
		integer("stageFocus", 0, s.kStageFocusCount - 1, s.stageFocus);
		json_t* autoJ = json_object_get(rootJ, "autoStore");
		s.patchAutoStore(autoJ ? (json_is_true(autoJ) ? 1 : 0) : -1);
		// The insert: a patch from before it has none, nor its scenes.
		json_t* insJ = json_object_get(rootJ, "insert");
		s.ins.s.read(json_is_string(insJ) ? json_string_value(insJ) : "");
		json_t* sceneInsJ = json_object_get(rootJ, "sceneInserts");
		for (int i = 0; i < racine::kUserPatterns; i++) {
			json_t* v = sceneInsJ ? json_array_get(sceneInsJ, i) : nullptr;
			s.sceneIns[i].read(json_is_string(v) ? json_string_value(v) : "");
		}
		s.ins.restart();
		// (2026-11-05) Sends, glue and duck in detail: a patch from before them
		// has none of it (no send, GLUE's macro: RACINE's sound of before).
		{
			json_t* sonJ = json_object_get(rootJ, "son");
			s.son.read(json_is_string(sonJ) ? json_string_value(sonJ) : "");
			json_t* sceneSonJ = json_object_get(rootJ, "sceneSons");
			for (int i = 0; i < racine::kUserPatterns; i++) {
				json_t* v = sceneSonJ ? json_array_get(sceneSonJ, i) : nullptr;
				s.sceneSon[i].read(json_is_string(v) ? json_string_value(v) : "");
			}
		}
		// GEN: a patch from before it has the defaults, and no line of GEN.
		{
			json_t* g = json_object_get(rootJ, "gen");
			s.gen.read(json_is_string(g) ? json_string_value(g) : "");
			json_t* sg = json_object_get(rootJ, "sceneGens");
			for (int i = 0; i < racine::kUserPatterns; i++) {
				json_t* v = sg ? json_array_get(sg, i) : nullptr;
				s.sceneGen[i].read(json_is_string(v) ? json_string_value(v) : "");
			}
			json_t* seed = json_object_get(rootJ, "genSeed");
			if (json_is_integer(seed))
				s.genSeed = static_cast<uint32_t>(json_integer_value(seed));
			json_t* target = json_object_get(rootJ, "genTarget");
			// (2026-11-02) a line of B: its pattern + kLaneB.
			s.genTarget = json_is_integer(target) ? genTargetLoaded(static_cast<int>(json_integer_value(target))) : -1;
			json_t* gp = json_object_get(rootJ, "genPatch");  // (v9 gen browse) absent: none (a patch of before)
			s.genPatch = json_is_integer(gp) ? math::clamp(static_cast<int>(json_integer_value(gp)), -1, racine::factory().count - 1) : -1;
		}
		// (lot2012 arp) The arpeggiator of the keys (absent: off; a scene without
		// one: off; the hand's copy of a scene without one: the scene's).
		{
			json_t* a = json_object_get(rootJ, "arp");
			s.arpLoad(json_is_string(a) ? json_string_value(a) : "");
			json_t* sa = json_object_get(rootJ, "sceneArps");
			json_t* ha = json_object_get(rootJ, "handArps");
			for (int i = 0; i < racine::kUserPatterns; i++) {
				json_t* v = sa ? json_array_get(sa, i) : nullptr;
				s.sceneArp[i] = arp::ArpSettings();
				s.sceneArp[i].read(json_is_string(v) ? json_string_value(v) : "", arp::kArpKeyModes);
				json_t* h = ha ? json_array_get(ha, i) : nullptr;
				s.handArp[i] = s.sceneArp[i];
				s.handArp[i].read(json_is_string(h) ? json_string_value(h) : "", arp::kArpKeyModes);
			}
		}
		// (2026-11-05) RACK NRG (absent: A<>B, as before), and the scenes as
		// stored by hand (absent: the scenes as they were saved).
		{
			json_t* rn = json_object_get(rootJ, "rackNrg");
			s.rackNrg = json_is_integer(rn) ? math::clamp(static_cast<int>(json_integer_value(rn)), 0, pushracine::RN_COUNT - 1) : pushracine::RN_MORPH;
			json_t* gk = json_object_get(rootJ, "genKeep");  // (r2)
			s.genKeep = json_is_integer(gk) ? static_cast<uint8_t>(math::clamp(static_cast<int>(json_integer_value(gk)), 0, 7)) : 0;
			// (2026-11-05) wave 3: chord follow (absent: OFF, AUTO; the line as written).
			json_t* cf = json_object_get(rootJ, "chordFollow");
			json_t* cf0 = json_is_array(cf) ? json_array_get(cf, 0) : nullptr;
			json_t* cf1 = json_is_array(cf) ? json_array_get(cf, 1) : nullptr;
			s.chordFollow = json_is_integer(cf0) ? math::clamp(static_cast<int>(json_integer_value(cf0)), 0, core::CF_COUNT - 1) : core::CF_OFF;
			s.chordSrc = json_is_integer(cf1) ? math::clamp(static_cast<int>(json_integer_value(cf1)), 0, core::CS_COUNT - 1) : core::CS_AUTO;
			// (2026-11-12) OUTPUT (absent: RAW, the output of before).
			s.outSafe = json_is_true(json_object_get(rootJ, "outSafe"));
			s.subWhole = json_is_true(json_object_get(rootJ, "subWhole"));  // (lot 0812I kickbasse) absent: SUB 0 as before the lot 0812B
			s.browseSoundFirst = json_is_true(json_object_get(rootJ, "browseSound"));  // (2026-11-13) absent: as before
			json_t* hands = json_object_get(rootJ, "handScenes");
			if (json_is_array(hands)) {
				json_t* handIns = json_object_get(rootJ, "handInserts");
				json_t* handGens = json_object_get(rootJ, "handGens");
				json_t* handSons = json_object_get(rootJ, "handSons");
				for (int i = 0; i < racine::kUserPatterns; i++) {
					json_t* v = json_array_get(hands, i);
					s.handSound[i] = json_is_array(v);
					if (!s.handSound[i])
						continue;
					std::memcpy(s.handKnob[i], s.sceneKnob[i], sizeof(s.handKnob[i]));
					for (int k = 0; k < racine::kParamCount && k < static_cast<int>(json_array_size(v)); k++) {
						const auto& range = racine::spec(k);
						json_t* value = json_array_get(v, k);
						if (json_is_number(value))
							s.handKnob[i][k] = math::clamp(static_cast<float>(json_number_value(value)), range.min, range.max);
					}
					json_t* hi = handIns ? json_array_get(handIns, i) : nullptr;
					s.handIns[i].read(json_is_string(hi) ? json_string_value(hi) : "");
					json_t* hg = handGens ? json_array_get(handGens, i) : nullptr;
					s.handGen[i].read(json_is_string(hg) ? json_string_value(hg) : "");
					json_t* hs = handSons ? json_array_get(handSons, i) : nullptr;
					if (json_is_string(hs))
						s.handSon[i].read(json_string_value(hs));
					else
						s.handSon[i] = s.sceneSon[i];
				}
			}
			else
				s.handFromScenes();
		}
		// (2026-11-16) A patch saved before FREE existed: GEN's STYLE goes to FREE
		// once, here and in each scene (the owner: New and MUTATE without a genre
		// chosen first; the lines written and the sounds do not change). Saved
		// since ("styleFree"): the styles as the player set them.
		if (!json_object_get(rootJ, "styleFree")) {
			s.gen.style = racine::GS_FREE;
			for (int i = 0; i < racine::kUserPatterns; i++)
				s.sceneGen[i].style = s.handGen[i].style = racine::GS_FREE;
		}
		// The assignable jacks: a patch from before them assigns nothing.
		const core::ModTable& mt = pushracine::jackTable();
		s.mod.a.clear();
		s.mod.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			s.mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		if (json_t* modIn = json_object_get(rootJ, "modIn"))
			for (int i = 0; i < core::kModIns && i < static_cast<int>(json_array_size(modIn)); i++) {
				json_t* m = json_array_get(modIn, i);
				json_t* key = json_object_get(m, "target");
				s.mod.setTargetKey(i, mt, json_is_string(key) ? json_string_value(key) : "");
				if (json_t* a = json_object_get(m, "amount")) {
					float v = math::clamp(static_cast<float>(json_number_value(a)), -1.f, 1.f);
					params[MODAMT_PARAM + i].setValue(v);
				}
			}
		if (json_t* cvOut = json_object_get(rootJ, "cvOut"))
			for (int o = 0; o < core::kCvOuts && o < static_cast<int>(json_array_size(cvOut)); o++) {
				json_t* key = json_object_get(json_array_get(cvOut, o), "source");
				s.mod.setSourceKey(o, mt, json_is_string(key) ? json_string_value(key) : "");
			}
		facade::modRoutesFromJson(rootJ, s.mod, mt);  // (2026-11-05) absent: none
		tablesFromJson(json_object_get(rootJ, "tables"));  // (fm_wt)
		json_t* ed = json_object_get(rootJ, "editor");
		s.editor.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		s.editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		s.editor.panelElement.store(ed ? math::clamp(static_cast<int>(json_integer_value(json_object_get(ed, "element"))), 0, 1) : 0);
		// The LIVE page: a patch from before it = every encoder its own.
		facade::liveFromJson(json_object_get(rootJ, "live"), s.liveSet, mt);
		// (an2212 robot) The params are the state's: all read. Compared to what was last seen, a param
		// the new state leaves at the value it had took the start patch's (loadPatch above) instead:
		// a set recalled on RACINE lost every knob equal to the one that played.
		seenOk_ = false;
		readPanel();
		if (json_is_true(json_object_get(rootJ, "chainBare")))  // (2312 chaine) once every control is read
			s.markArrival();
		if (const char* level = json_string_value(json_object_get(rootJ, "genLevel")))  // (corrlis) once all is read
			surface_->levelLoad(level);
	}

	void onReset() override {
		pushracine::Surface& s = *surface_;
		// (2026-11-05, charter § live 9) Initialize = a new RACINE: empty (no
		// PsyRoll any more; Browse loads a patch).
		s.startEmpty();
		s.dropWaiting();  // (corr 2212)
		s.arpLoad(nullptr);  // (corr 2212) ARP off, its defaults
		s.drawLaw = pushracine::kDrawLawLast;  // (lot1512 ondebasse) Initialize = a new RACINE
		s.polyVoices = false;  // (lot1512 ondebasse) VOICES MONO
		s.stageFocus = 0;  // (lot1512 ondebasse) ETAGES: ALL
		s.polyAllOff();
		s.scene = 0;
		s.pendingScene = -1;
		s.player.playing = 0;
		s.player.queued = -1;
		s.mode = pushracine::MODE_KEYS;
		s.latch = false;
		s.seqOn = true;
		s.line = -1;
		s.mod.a.clear();  // the jacks: nothing assigned (the amounts: Rack resets them)
		s.mod.learning = -1;
		s.liveSet.a.clear();  // the LIVE page: every encoder its own
		s.liveSet.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			s.mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		tablesFromJson(nullptr);  // (fm_wt) USER 1-8 empty
		s.ins.s.clear();  // no insert
		for (core::InsertState& si : s.sceneIns)
			si.clear();
		s.ins.restart();
		for (racine::GenSettings& g : s.sceneGen)
			g = racine::GenSettings();
		s.genTarget = -1;
		s.autoStore = true;  // AUTO STORE: on, as a new RACINE
		s.chainScene = false;
		s.undo.clear();
		// (an2212 robot) The knobs of a new RACINE to the panel: Rack just put its own defaults there, which
		// syncPanel() would take for the hand's and give to the knobs.
		for (int i = 0; i < racine::kParamCount; i++) {
			params[PANEL_PARAM + i].setValue(s.knob[i]);
			seenKnob_[i] = s.knob[i];
		}
		writePanel();
	}
	// --- (2026-11-13, ultime, socle) the rack's GEN / MUTATE / ANCHOR: Session,
	// a scene held + New (core/Instrument.hpp). What New, Shift + New and
	// Delete + New do here: its dice, its moment, its Undo.
	// (2026-11-13, ultime v2_a) The same calls as the hand's: on the bar when the
	// line edited plays and the clock runs (genOrWait / mutateOrWait), GEN's
	// TARGET applied (genNew / mutateKind); Delete + New's anchor (what waits goes).
	bool rackGenHas() const override { return true; }
	// (r2) The rack's seed and style: the seed waits with GEN in the surface
	// (seedAsk) and draws the line and the sound; MUTATE takes it as its dice.
	bool genInProgress() const override { return surface_->pendAct != 0; }
	void rackGen(uint32_t seed, int style, float, const char*) override {
		readPanel();
		surface_->rackGenHand(context(), seed, style, rackTarget() == core::rackgen::T_NOTES ? racine::GT_NOTES : rackTarget() == core::rackgen::T_SOUND ? racine::GT_SOUND : -1);  // (lot 0812F, scenes) the target of the rack
		writePanel();
	}
	// (lot 0812F, scenes) NOTES or SOUND alone; into a scene that does not play: the line only.
	bool rackTargetCan(int t, bool into) const override { return !into || t != core::rackgen::T_SOUND; }
	// (lot 0812C, genrack) The style of the rack by its names; it reads the
	// kick and the chords: asked once FORET and CANOPEE have drawn theirs; the
	// scene held that does not play: its line written, not launched.
	int rackStyleCount() const override { return racine::GS_COUNT; }
	const char* rackStyleName(int i) const override { return racine::genStyleShowName(i); }
	// (lot 1212 styles) LIBERTE: Shift + New held + encoder 8 (Instrument), used by each GEN of a line.
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { surface_->genLiberty = amount; }
	void newSpent() override { surface_->genArmed = false; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	bool genPageShown() const override { return surface_->devPage == pushracine::DP_GEN; }  // (lot1512 surface) PAS:GEN
	int rackGenPhase() const override { return 1; }
	bool rackIntoHas() const override { return true; }
#ifdef PUSHRACK_APP
	ExampleHow exampleHow() const override { return EX_HERE; }  // (souris) its scene GEN writes the notes alone
	void exampleGen(uint32_t seed, int style) override {
		readPanel();
		const int was = surface_->edit;
		surface_->edit = 0;  // line A, whichever is shown
		surface_->seedAsk = seed;
		surface_->targetAsk = racine::GT_ALL;
		surface_->genNew(style >= 0 && style < racine::GS_COUNT ? style : -1);
		surface_->edit = was;
		writePanel();
	}
#endif
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		readPanel();
		surface_->rackGenInto(pattern, seed, style);
		writePanel();
	}
	void rackMutate(uint32_t seed, int kind, float, const char*) override {
		readPanel();
		surface_->rackMutateHand(context(), seed, kind);
		writePanel();
	}
	void rackAnchor(const char*) override {
		readPanel();
		if (!surface_->anchorHand())
			rackIdle();  // (lot2012 retourA) no variation here: the rack's Undo leaves it
		writePanel();
	}
	// (2026-11-13, r1, socle) A rack macro learnt before 13/11 on FAMILY (A or
	// B) keeps the range of then, 0..18 (core/RackMacro.hpp MK_OLD_RANGE).
	float macroOldMax(int param) const override {
		return param == PANEL_PARAM + racine::S_FAMILY || param == PANEL_PARAM + racine::kSoundParams + racine::S_FAMILY ? 18.f : -1.f;
	}

	/// (2026-11-14, r2, socle) Its insert: a target of an effect not chosen is "idle".
	const core::InsertState* modInsertState(const char* element) const override {
		return surface_ && element && !element[0] ? &surface_->ins.s : nullptr;
	}
	// --- (2026-11-14, r2, socle) the common sources of the routes (core/ModIn.hpp
	// ModSources: what starts ENV, VEL and RND NOTE) and the names of the sub-pages
	// while a tab is held (Instrument::subPageNames). Added by the socle at the end.
	/// A note of line A (and of B in DUO) starts: its velocity and accent.
	float modPitch_ = 0.f;  // (corr flux F17) the pitch of the note modNoteNow gave
	/// (lot1512 sounddesign) FOLLOW: its line (voice A: pitch as it glides, gate,
	/// accent as the velocity, slide, a number a note).
	/// (lot1512 sounddesign, suite) The macros' step locks: the step of line A that
	/// plays, and the step held (page MOD:MACRO's encoders lock it).
	int macroStepNow() const override { return surface_ && surface_->wasRunning && surface_->seqOn ? surface_->player.stepNow : -1; }
	int macroStepHeld() const override { return surface_ ? surface_->heldStep : -1; }
	uint16_t lineSerial_ = 0;
	bool lineNow(core::NoteFrame& f) override {
		if (!surface_)
			return false;
		const racine::Play& a = surface_->lastPlay;
		if (a.trigger && a.gate && !a.slide && ++lineSerial_ == 0)
			lineSerial_ = 1;
		f = core::NoteFrame();
		f.channels = 1;
		f.pitch[0] = a.pitch;
		f.gate[0] = a.gate ? 10.f : 0.f;
		f.vel[0] = a.accent;
		f.slide[0] = a.slide ? 1 : 0;
		f.serial[0] = lineSerial_;
		return true;
	}
	bool modNotePitch(float& volts) override {
		volts = modPitch_;
		return true;
	}
	/// (corr2 rythme, R1) Core's musical mute: the sequencer starts no note
	/// while notesOff (pushracine / pushspore::In::notesOff).
	bool notesOffHonored() const override { return true; }
	bool modNoteNow(float& vel) override {
		if (!surface_)
			return false;
		surface_->mod.src.velText = "ACCENT";  // (corr flux F16) said on MOD:ENV
		const racine::Play& a = surface_->lastPlay;
		const racine::Play& b = surface_->lastPlayB;
		if (a.trigger && a.gate && !a.slide) {
			vel = a.accent;
			modPitch_ = a.pitch;  // (corr flux F17) NOTE
			return true;
		}
		if (b.trigger && b.gate && !b.slide) {
			vel = b.accent;
			modPitch_ = b.pitch;
			return true;
		}
		return false;
	}
	/// The names of the pages as the machine has them (pushracine::kPageNames).
	mutable char subNames_[128] = {};
	const char* subPageNames(int tab) const override {
		const core::TabSet* s = deviceTabs();
		if (!s || !s->active(tab))
			return nullptr;
		size_t n = 0;
		subNames_[0] = 0;
		for (int k = 0; k < s->pages[tab] && n < sizeof(subNames_); k++) {
			int p = s->page(tab, k);
			const char* nm = p > 0 && p < pushracine::DP_COUNT ? pushracine::kPageNames[p] : "?";
			if (!std::strcmp(nm, "INSERT 2"))
				nm = "INS 2";
			else if (!std::strcmp(nm, core::kSendDuckPageName))  // (dekel vue) once SEND/DUCK
				nm = core::kSendDuckShort;
			int w = std::snprintf(subNames_ + n, sizeof(subNames_) - n, "%s%s", k ? "|" : "", nm);
			n += w > 0 ? static_cast<size_t>(w) : 0;
		}
		return subNames_;
	}
};

static_assert(Racine::PARAMS_LEN == pushracine::device::kRackParams, "the Device pages count the params of the module");
static_assert(static_cast<int>(Racine::PANEL_PARAM) == 0, "the ids of the params are those of machines/racine/Params.hpp");

#include "../facades/RacineFacade.hpp"

Model* modelRacine = createModel<Racine, RacineWidget>("Racine");
