// Push FORÊT — an original 8-track drum machine, played from the Push.
//
// The Rack side only: params, jacks, patch JSON and the panel. The pads, the
// encoders, the clock, the sequencer and the voices are in
// machines/foret/PushForet.hpp (Rack-free, tested); the params are the table
// of machines/foret/Params.hpp, id for id.
//
// The panel is drawn in code (facades/ForetFacade.hpp): eight channel strips
// with the waveform, the trigger light and the meter of each track, its level
// and pan knobs, the screen with the 64 steps of the selected track, and the
// sequencer at the right (the eight tracks, the tools of Clip). The mouse does
// what the Push does: its edits are requests the audio thread takes
// (pushforet::PanelAsk, Surface::panelAsks), with FORET's Undo.
//
// A param is the sound, whoever moved it: the encoders of the Push turn the
// params of the selected track (the module writes them back after each
// event), a preset, a MIDI map, an automation lane or the mouse move them too
// and the surface reads them at every sample. Everything that is not a param
// (the eight patterns, the locks, the names and the alternate sounds, the
// mutes, the mode) is one text in the patch, versioned (Surface::save()).
#include "../plugin.hpp"
#include "../core/LianeBus.hpp"  // (v3 LIANE) the hits of a LIANE
#include "../core/SeedSeen.hpp"
#include "../core/Instrument.hpp"
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"  // (2026-11-05) the routes of MOD in the patch
#include "../machines/foret/PushForet.hpp"
#include "../machines/foret/ForetClip.hpp"  // (corrjeu) Duplicate + Clip
#include "../machines/foret/Genres.hpp"  // (lot 0812C genre)

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <memory>

namespace foret {
std::string sampleDocumentsFolder();    // SampleFolders.cpp (2026-11-04, fiabilité)
std::string sampleProgramDataFolder();
}  // namespace foret

#ifdef PUSHRACK_APP
struct Foret : Instrument, core::AllScenesMachine {
	ALL_SCENES_MODULE(surface_, readKnobs(), writeKnobs(), 0)
#else
struct Foret : Instrument {
#endif
	enum ParamId {
		ENUMS(TRACK_PARAM, foret::kTracks * foret::TP_COUNT),
		MASTER_PARAM,
		MORPH_PARAM,
		ENERGY_PARAM,
		RATE_PARAM,  // FORET's clock against Core's (core/Rate.hpp)
		// Step 2 (foret::TrackFx, foret::MachineParam): the sound of each track
		// after its voice, then the master bus and the side chain. A later step
		// appends its params after these: the ids above are in saved patches.
		ENUMS(FX_PARAM, foret::kTracks * foret::TF_COUNT),
		ENUMS(MACHINE_PARAM, foret::kMachineCount),
		// The assignable jacks (core/ModIn.hpp, 25/10/2026), at the end of
		// each list: the amounts of MOD 1-4, the four MOD inputs, the two CV OUT.
		ENUMS(MODAMT_PARAM, core::kModIns),
		NUM_PARAMS
	};
	enum InputId { ENUMS(MOD_INPUT, core::kModIns), NUM_INPUTS };
	enum OutputId {
		ENUMS(TRACK_OUTPUT, foret::kTracks),
		LEFT_OUTPUT,
		RIGHT_OUTPUT,
		TRIG_OUTPUT,  // the hits of the eight tracks on one polyphonic cable
		ENUMS(CVOUT_OUTPUT, core::kCvOuts),
		NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };

	pushforet::Surface surface_;
	core::LianeHits::Reader lianeIn_;  // (v3 LIANE) the counts of the hits a LIANE gives
	dsp::PulseGenerator trig_[foret::kTracks];
	/// The panel's menu: a factory kit to load (taken by the audio thread).
	std::atomic<int> askKit{-1};

	/// A track param's label follows the voice the track plays (and the
	/// track's name, for the step-2 params too).
	struct TrackQuantity : ParamQuantity {
		std::string getLabel() override {
			Foret* f = dynamic_cast<Foret*>(module);
			int t = foret::soundTrack(paramId), k = foret::soundIndex(paramId);
			if (!f || t < 0)
				return ParamQuantity::getLabel();
			char name[9];
			f->surface_.shown.names(t, name);
			int voice = static_cast<int>(std::lround(f->params[foret::trackParam(t, foret::TP_VOICE)].getValue()));
			const char* label = foret::soundLabel(k, voice);
			if (k < foret::TP_COUNT && foret::libControl(k) >= 0 && *label)
				return string::f("T%d %s", t + 1, label);
			return string::f("Track %d %s: %s", t + 1, name, label[0] ? label : foret::soundParamDef(k).name);
		}
		/// TUNE of a track in Core's key (MACHINE 3/3 SCALE, 27/10/2026): the note it plays.
		bool noteText(char* out, size_t size) {
			Foret* f = dynamic_cast<Foret*>(module);
			int t = foret::soundTrack(paramId);
			if (!f || t < 0 || foret::soundIndex(paramId) != foret::TP_TUNE)
				return false;
			int voice = static_cast<int>(std::lround(f->params[foret::trackParam(t, foret::TP_VOICE)].getValue()));
			return pushforet::scaleCellText(f->surface_.shown, voice, f->params[foret::trackParam(t, foret::TP_C2)].getValue(), paramId, getValue(), out, size);
		}
		std::string getDisplayValueString() override {
			char note[12];
			return noteText(note, sizeof(note)) ? std::string(note) : ParamQuantity::getDisplayValueString();
		}
		std::string getUnit() override {
			char note[12];
			return noteText(note, sizeof(note)) ? std::string() : ParamQuantity::getUnit();
		}
	};
	/// The positions of a step-2 switch ("OFF|LP 12|...") as Rack's labels.
	static std::vector<std::string> stepsOf(const char* steps) {
		std::vector<std::string> out;
		std::string cur;
		for (const char* p = steps; p && *p; p++) {
			if (*p == '|') {
				out.push_back(cur);
				cur.clear();
			}
			else
				cur += *p;
		}
		out.push_back(cur);
		return out;
	}
	/// A step-2 param: a switch, a bipolar control (-100..+100 %), or a percentage.
	void configFx(int id, const foret::FxDef& d, const std::string& name, float def, bool track) {
		if (d.show == foret::SHOW_SWITCH) {
			configSwitch(id, d.d.min, d.d.max, def, name, stepsOf(d.steps));
			return;
		}
		if (track) {
			if (d.show == foret::SHOW_BIPOLAR)
				configParam<TrackQuantity>(id, d.d.min, d.d.max, def, name, "%", 0.f, 200.f, -100.f);
			else
				configParam<TrackQuantity>(id, d.d.min, d.d.max, def, name, "%", 0.f, 100.f);
		}
		else if (d.show == foret::SHOW_BIPOLAR)
			configParam(id, d.d.min, d.d.max, def, name, "%", 0.f, 200.f, -100.f);
		else
			configParam(id, d.d.min, d.d.max, def, name, "%", 0.f, 100.f);
	}

	Foret() {
		foret::kitGenres(0);  // (lot 0812C genre) the genres read here, not on the audio thread
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		using namespace foret;
		std::vector<std::string> voices;
		for (int v = 0; v < kAllVoices; v++)  // (ultime) SAMPLE (105), then the Basimilus
			voices.push_back(voiceShort(v));
		// The defaults are the first factory kit: "initialiser" gives its sound back.
		for (int t = 0; t < kTracks; t++) {
			for (int k = 0; k < TP_COUNT; k++) {
				int id = trackParam(t, k);
				const ParamDef& d = trackParamDef(k);
				std::string name = string::f("Track %d: %s", t + 1, d.name);
				float def = surface_.param[id];
				if (k == TP_VOICE)
					configSwitch(id, d.min, d.max, def, name, voices);
				else if (k == TP_PAN)
					configParam<TrackQuantity>(id, d.min, d.max, def, name, "%", 0.f, 200.f, -100.f);
				else if (k == TP_LEVEL)
					configParam<TrackQuantity>(id, d.min, d.max, def, name, "%", 0.f, 125.f);
				else
					configParam<TrackQuantity>(id, d.min, d.max, def, name, "%", 0.f, 100.f);
			}
			getParamQuantity(trackParam(t, TP_VOICE))->description =
				"The voice of the track: one of the library's 46 circuits (808, 909, CR-78, 606), one of the two synthesis "
				"voices (FM, drum synth) or one of the 16 ACOUSTIC voices (darbuka doum / tek / ka, djembe, bendir, riq, "
				"tabla na / ge, hang, singing bowl, kalimba, shaker, wood block, claves, cajón, udu). On the Push: the VOICE "
				"encoder, or Device's KIT page (the eight voices; Shift + turn = the next family). A step can lock it "
				"(p-lock).";
			getParamQuantity(trackParam(t, TP_LEVEL))->description = "Level of the track, unity gain at 80 %. On the Push: MIX mode, or the LEVEL encoder.";
			getParamQuantity(trackParam(t, TP_PAN))->description = "Position in the stereo mix. On the Push: MIX mode (pads of rows 3 and 4) or the PAN encoder.";
			configOutput(TRACK_OUTPUT + t, string::f("Track %d: separate output (connected, the track leaves the mix)", t + 1));
		}
		configParam(MASTER_PARAM, 0.f, 1.f, 0.8f, "Master", "%", 0.f, 125.f);
		getParamQuantity(MASTER_PARAM)->description = "Volume of the mix, unity gain at 80 %, followed by a soft clip at ±10 V. On the Push: Device, page MACHINE.";
		configParam(MORPH_PARAM, 0.f, static_cast<float>(kMorphBarsMax), 0.f, "MORPH", " bars");
		paramQuantities[MORPH_PARAM]->snapEnabled = true;
		getParamQuantity(MORPH_PARAM)->description = "A new scene (scene button, Session) comes on the bar, then takes over in that many bars: each step may "
		"still come from the old scene, with a chance that goes down to zero. 0 = at once. On the Push: Device, page "
		"MACHINE.";
		configParam(ENERGY_PARAM, 0.f, 1.f, 0.5f, "ENERGY", "%", 0.f, 100.f);
		getParamQuantity(ENERGY_PARAM)->description = "The Push touch strip. 50 %: the pattern as written. Lower, only the strong steps remain; higher, ghost "
		"notes are added, and at the very top the FILL conditions become true.";
		{
			std::vector<std::string> rates(core::kRateNames, core::kRateNames + core::kRates);
			configSwitch(RATE_PARAM, 0.f, core::kRates - 1.f, static_cast<float>(core::RATE_NORMAL), "RATE", rates);
			getParamQuantity(RATE_PARAM)->description = "FORÊT's clock against Core's: 1/4 TIME, 1/2 TIME, DOTTED, 1/2 TRIP, NORMAL, TRIPLET, DOUBLE, QUAD. A change "
			"comes on Core's bar. On the Push: hold Double + a scene button, or Device, page MACHINE (next to MORPH). A "
			"stored scene (scene button held) keeps its RATE.";
		}
		// Step 2. Their defaults are the first kit's too; a patch saved before
		// them gets the neutral ones instead (dataFromJson): its sound is kept.
		for (int t = 0; t < kTracks; t++)
			for (int k = 0; k < TF_COUNT; k++) {
				const FxDef& d = fxDef(k);
				int id = fxParam(t, k);
				configFx(id, d, string::f("Track %d: %s", t + 1, d.d.name), surface_.param[id], true);
			}
		for (int id = kMachineFirst; id < kParams; id++) {
			const FxDef& d = machineDef(id);
			configFx(id, d, d.d.name, surface_.param[id], false);
		}
		getParamQuantity(fxParam(0, TF_DUCK))->description =
			"Duck: the track dips by this much under each hit of the side-chain's source track (track 1, the kick, by "
			"default: Device > MACHINE, SC Trk). On the Push: Device, page FX.";
		getParamQuantity(M_SC_TRACK)->description =
			"The track whose hits make the side-chain: the envelope rises to the hit's velocity in 1 ms, then falls over "
			"SC Rel. The tracks' Duck and FX Duck follow it; FORÊT publishes it for the other machines.";
		configOutput(LEFT_OUTPUT, "MIX L");
		configOutput(RIGHT_OUTPUT, "MIX R");
		configOutput(TRIG_OUTPUT, "Triggers of the eight tracks on one polyphonic cable (8 channels)");
		// The assignable jacks: right click on a jack (or its label) = what it
		// modulates / gives, or at the Push Device > MOD 3/4 CV IN, 4/4 CV OUT.
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), "%", 0.f, 100.f)
			    ->description = "Depth of the MOD jack: +5 V at +100 % = the full range of the setting it aims at.";
			configInput(MOD_INPUT + i, string::f("MOD %d: adds to the setting chosen (right click on the jack: a track, or * = the track chosen), without "
			"moving its knob", i + 1));
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click): kick envelope, trig and envelope of the track chosen, accent, "
			"ENERGY, LFO, a setting...", o + 1));
		// A new FORET starts empty (2026-11-03): its eight tracks EMPTY, no
		// pattern. The params' defaults above stay the first kit's (what a
		// patch saved before reads its params on: fromJson).
		surface_.startEmpty();
#ifdef PUSHRACK_APP
		surface_.loadKit(0, false, false);
#endif
		browseSound_ = true;  // (ultime) a new FORET: Browse loads the sound alone, Shift = with its pattern
		surface_.gen.seed = rack::random::u32() | 1u;  // (2026-12-10) a new machine: its own dice, not the same first GEN every time
		surface_.gen.mutateSeed = rack::random::u32() | 1u;
		for (int i = 0; i < foret::kParams; i++)
			params[i].setValue(surface_.param[i]);
#ifdef PUSHRACK_APP
		// (appli) The filters of the eight chains at the rate of the card now: at the
		// first sample they held the audio thread 100 ms (control() finds them ready).
		if (APP && APP->engine) {
			const float sr = APP->engine->getSampleRate();
			surface_.engine.bus.allocate(sr);
			surface_.setSampleRate(sr);
			for (auto& v : surface_.engine.voice)
				v.fx.setSampleRate(sr);
		}
#endif
		surface_.bank = &userBank_;  // his sounds, in the sounds of a track (Shift + Browse)
		// (2026-11-04) The samples: Documents\PushRack\Samples and Ableton's Core
		// Library (Samples.hpp), and <Rack user folder>/PushRack/Samples when it is there.
		surface_.samples.extraRoots.push_back({asset::user("PushRack/Samples"), false});
		// (v3 couches) The bank shipped with the plugin (res/samples, rendered by our
		// own engines: tools/render_bank.cpp), and its Layer folder for S.PICK.
		surface_.samples.extraRoots.push_back({asset::plugin(pluginInstance, "res/samples"), false});
		foret::factoryLayers().load(asset::plugin(pluginInstance, "res/samples/Layer"));
		// (lot2012 graine2) ATELIER's renders: Shift + Browse, by machine, ATELIER (after MINE).
		surface_.samples.atelierDir = asset::user(foret::kAtelierFolder);
		// (2026-11-04, fiabilité) Documents and ProgramData asked of Windows (UTF-8,
		// a Documents on OneDrive, a profile with an accent).
		surface_.samples.documentsDir = foret::sampleDocumentsFolder();
		surface_.samples.programDataDir = foret::sampleProgramDataFolder();
		// (2026-11-05) wave 3: RECOLTE's slices, REC 1..n (core/SliceShelf.hpp).
		if (core::SliceShelf::get().dir.empty())
			core::SliceShelf::get().dir = asset::user("PushRack/Slices");
	}

	// --- the Push ----------------------------------------------------------------------
	const char* pushName() const override { return "FORET"; }
	push::PushColor pushColor() const override { return push::PushColor::Lime; }
	push::ButtonColor slotColor() const override { return push::ButtonColor::Green; }

	pushforet::Context context() const {
		pushforet::Context c;
		c.running = running();
		c.shift = shiftHeld();
		c.swing = swing();
		c.bpm = transport().bpm.load(std::memory_order_relaxed);
		// Core's key: the melodic ACOUSTIC voices (HANG, BOWL, KALIMBA) play in
		// its mood, TABLA NA on its root.
		const theory::Scale& sc = scale();
		c.key.root = root();
		c.key.size = math::clamp(sc.size, 1, foret::acoustic::Key::kMax);
		for (int i = 0; i < c.key.size; i++)
			c.key.semis[i] = sc.semis[i];
		return c;
	}

	/// The params are the sound: what Rack holds goes to the surface, and what the
	/// Push moved goes back to Rack.
	void readKnobs() {
		surface_.takeFree = play_.takeFree;  // (lot 1212, longueurs) Fixed Length + Record
		for (int i = 0; i < foret::kParams; i++)
			surface_.param[i] = params[i].getValue();
		for (int i = 0; i < core::kModIns; i++)
			surface_.mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
	}
	void writeKnobs() {
		for (int i = 0; i < foret::kParams; i++)
			if (params[i].getValue() != surface_.param[i])
				params[i].setValue(surface_.param[i]);
		for (int i = 0; i < core::kModIns; i++)
			if (params[MODAMT_PARAM + i].getValue() != surface_.mod.a.amount[i])
				params[MODAMT_PARAM + i].setValue(surface_.mod.a.amount[i]);
	}

	void onPushEvent(const push::PushEvent& e) override {
		if (browseFamilyEvent(e))
			return;
		readKnobs();
		const unsigned undoWas = surface_.undo.serial;
		surface_.onEvent(e, context());
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_.undo.dropIdle(undoWas, [this](auto& s) { surface_.capture(s); });
		writeKnobs();
	}
	// Browse by family (Families.hpp, 2026-11-03): while the list is up,
	// encoder 2 = the first of the next family (FACTORY and USER), encoder 3
	// on the USER page = the highlighted kit moved to another family (its
	// file rewritten). Three steps of the encoder a move, as encoder 1's lines.
	int familyTurn_[2] = {0, 0};
	bool browseFamilyEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		if (!browse_.open || (e.type != T::Encoder && e.type != T::EncoderTouch))
			return false;
		int enc = static_cast<int>(e.encoder);
		if (!(enc == 1 || (enc == 2 && browse_.user)))
			return false;
		int& turn = familyTurn_[enc - 1];
		if (e.type == T::EncoderTouch) {
			turn = 0;
			return true;
		}
		if ((turn > 0 && e.delta < 0) || (turn < 0 && e.delta > 0))
			turn = 0;
		turn += e.delta;
		int moves = turn / core::Browse::kTurnsPerItem;
		turn -= moves * core::Browse::kTurnsPerItem;
		if (moves == 0)
			return true;
		int dir = moves > 0 ? 1 : -1;
		browse_.acted = true;
		browse_.moved |= enc == 1;  // the highlight goes to another family: closing loads it
		if (enc == 1 && !browse_.user) {
			if (browse_.filtered()) {  // (lot 0812C genre) the families are FACTORY's places: the whole list first
				browse_.genre = -1;
				Sounds all(this);
				browse_.buildView(all);
			}
			int page = browse_.cursor / 8, f = foret::kitPageFamily(page);
			f = std::max(0, std::min(foret::kKitFamilies - 1, f + moves));
			browse_.cursor = foret::kitPageOf(f, foret::kitPageWithPattern(page)) * 8;
			browse_.page = browse_.cursor / core::Browse::kPage;
			return true;
		}
		int n = userBank_.count(), c = browse_.cursor;
		if (n <= 0 || c < 0 || c >= n)
			return true;
		if (enc == 1) {
			for (int m = 0; m < std::abs(moves); m++) {
				int tag = userBank_.tag(c);
				if (dir > 0) {
					int i = c;
					while (i < n && userBank_.tag(i) == tag)
						i++;
					if (i < n)
						c = i;
				}
				else {
					int i = c;
					while (i > 0 && userBank_.tag(i - 1) == tag)
						i--;
					if (i < c)
						c = i;  // the first of this family
					else if (i > 0) {
						int before = userBank_.tag(i - 1);
						while (i > 0 && userBank_.tag(i - 1) == before)
							i--;
						c = i;  // the first of the one before
					}
				}
			}
			browse_.cursor = c;
			browse_.page = c / core::Browse::kPage;
			return true;
		}
		int tag = userBank_.tag(c), to = foret::bankFamilyTurn(tag, moves);
		if (to != tag) {
			userBank_.askTag(c, to);
			flash("%s > %s", userBank_.name(c), foret::bankFamilyName(to));
		}
		return true;
	}
	// The LIVE page (core/Live.hpp): the eight encoders of Note, for Push
	// Core's console and the panel.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_.liveSet; }  // page 2 of Core's deck (core/Live.hpp)
	/// (corrmod, M15) The filter's settings of a track whose filter is off.
	bool modTargetIdle(const core::ModTable& table, int index) const override {
		const int id = surface_.modResolve(table.t[index].ref);
		if (id < foret::kFxBase || id >= foret::kFxBase + foret::kTracks * foret::TF_COUNT)
			return false;
		const int k = (id - foret::kFxBase) % foret::TF_COUNT;
		return k > foret::TF_FTYPE && k <= foret::TF_KEY && std::lround(surface_.param[id - k + foret::TF_FTYPE]) == foret::FK_OFF;
	}
	const core::ModTable* modTableOf() const override { return &pushforet::modTable(); }
	core::ModIn* modGesture() override { return &surface_.mod; }  // (2026-11-05) MOD by gesture
	void liveTurn(int slot, int delta, bool fine) override {
		readKnobs();
		surface_.liveEncoder(slot, delta, fine);
		writeKnobs();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_.liveColumn(slot, name, ns, value, vs);
	}
	void onFocusChanged(bool focused) override {
		if (!focused) {
			readKnobs();
			surface_.soundsClose();  // the sounds of a track: the track gets its own back
			writeKnobs();
			surface_.releaseAll();
		}
	}
	// The sounds of a track by instrument (Sounds.hpp, 2026-11-03): Shift +
	// Browse opens them on the selected track; while they are up they take the
	// pads, the row above them, the scene buttons, encoders 1-3, Select, In /
	// Out, Browse and User (= the track's sound saved alone into the bank).
	bool browseUpTaken_ = false;
	bool ownBrowseOpen() const override { return surface_.sounds.open; }
	bool ownBrowseEvent(const push::PushEvent& e, bool shift) override {
		using T = push::PushEvent::Type;
		bool browse = e.type == T::Button && e.button == push::Button::Browse;
		if (!surface_.sounds.open) {
			// (2026-11-05) wave 3: Duplicate + Browse = REC 1 (RECOLTE's last slice) on the track.
			if (browse && e.down && surface_.dupHeld) {
				surface_.recPaste(surface_.track);
				browseUpTaken_ = true;
				return true;
			}
			if (browse && e.down && shift) {
				readKnobs();
				surface_.setContext(context());
				surface_.soundsOpen(surface_.track);
				writeKnobs();
				browseUpTaken_ = true;
				return true;
			}
			if (browse && !e.down && browseUpTaken_) {
				browseUpTaken_ = false;
				return true;
			}
			return false;
		}
		if (e.type == T::Button && e.button == push::Button::User) {
			if (e.down)
				saveTrackSound(surface_.sounds.track);
			return true;
		}
		readKnobs();
		surface_.setContext(context());
		bool taken = surface_.soundsEvent(e);
		writeKnobs();
		return taken;
	}
	/// Track `t`'s sound alone into the bank (User in the sounds, the panel's "Save this sound").
	void saveTrackSound(int t) {
		if (userBank_.saving()) {
			flash("USER: still writing the last one");
			return;
		}
		readKnobs();
		surface_.soundCapture(t);
		userBank_.askSave();
		flash("USER: saving track %d's sound...", t + 1);
	}
	// --- FREEZE (core/MachineFreeze.hpp, 22/11) ----------------------------------------
	bool freezeHas() const override { return true; }
	bool stripTurns(float v) const override { return surface_.stripTurns(v); }  // (corrjeu)
	int freezeTaps() const override { return 1; }  // the kick on the side-chain bus
	/// The scene's loop: each track's cycle (its length at its SPEED and the
	/// machine's RATE, over B passes when a step has an A:B condition); their
	/// common multiple (a polymeter), whole bars of Core, 16 at most.
	int64_t freezeLoopTicks() const override { return surface_.freezeLoopTicks(ratePlaying()); }
	/// (lot0212) The LFO of each track on the tempo that is heard.
	void freezeMods(core::FreezeMods& m) const override { surface_.freezeMods(m, ratePlaying()); }

	void onTransportReset() override { surface_.onTransportReset(); }
	void onPanic() override { surface_.panic(); }  // (lot 0812F finitions)
#ifdef PUSHRACK_APP
	bool appSeqOff() const override { return surface_.resting(); }  // (lot36)
	void appSeqOn() override { surface_.wakeNow(); }
#endif
	void onHush() override {  // (lot36) the REPEAT left on too
		surface_.repeatLatch = false;
		onPanic();
	}
	void onTick(int64_t tick) override {
		surface_.engine.feel = feelParams(0xF02E7u, foret::kGenStyleNames[surface_.gen.style % foret::kGenStyles]);  // (lot1512 son, 5) its style  // (2026-11-17, SONS3 jeu) HUMAN
		surface_.engine.dir = playDir();  // (reanalyse 4, manques) DIRECTION
		surface_.onTick(tick, context());
	}  // a scene's sound: paramsChanged, written back by processAudio
	// (2026-11-05) wave 3: the rack crossfader (core/RackXfade.hpp): paramsChanged, as a glide.
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override { surface_.rackXfade(pattern, x); }
	void onRackXfadeEnd(int how) override { surface_.rackXfadeEnd(how); }
	// Rack transitions and rack ENERGY of the Session page (core/Transition.hpp).
	void onTransition(int kind, float progress) override { surface_.transition(kind, progress); }
	void onRackEnergy(float offset) override { surface_.rackEnergy(offset); }
	// (2026-11-05, charter § live) The rack FILL (Session: Accent held), and
	// Select + a rack scene: the scene as stored by hand.
	void onRackFill(bool on) override { surface_.rackFill(on); }
	void onSongMute(uint8_t bits) override { surface_.songMute(bits); }  // (lot 1212 jointures) SENTIER: the kick out
	bool reloadStoredScene(int scene) override {
		readKnobs();
		surface_.setContext(context());
		bool ok = surface_.reloadScene(scene);
		writeKnobs();
		return ok;
	}
	// (lot 0812) Duplicate + a rack scene on the Session page: a real copy.
	bool rackCopyHas() const override { return true; }
	void rackCopyScene(int scene) override {
		readKnobs();
		surface_.setContext(context());
		surface_.copyScene(scene);
		writeKnobs();
	}
	// (lot 0812F finitions) Duplicate + scene + another scene: the content copied.
	bool rackCopyFromHas() const override { return true; }
	void rackCopySceneFrom(int from, int to) override {
		readKnobs();
		surface_.setContext(context());
		surface_.copySceneFrom(from, to);
		writeKnobs();
	}
	void rackClearScene(int scene) override {
		readKnobs();
		surface_.setContext(context());
		surface_.clearScene(scene);
		writeKnobs();
	}
	// (lot 0812C live, ANALYSE_0712 D4) The XL's TRACKS: its own mute of a track
	// (on the bar with MUTE ON BAR, the clock running; `now` at once).
	int trackMuteCount() const override { return foret::kTracks; }
	uint32_t trackMutes() const override {
		uint32_t m = 0;
		for (int t = 0; t < foret::kTracks; t++)
			m |= surface_.engine.mute[t] ? (1u << t) : 0u;
		return m;
	}
	void trackMuteTake(int t, bool now) override { surface_.toggleMute(t, now); }
#ifdef PUSHRACK_APP
	int songTracks() const override { return foret::kTracks; }
	int songSwitches() const override { return int(trackMutes()) | (int(surface_.engine.solo) << 8); }
	void songSwitch(int bit, bool on, int64_t tick) override {
		if (bit < 0) { surface_.songAt = -1; return; }
		if (tick < 0) return surface_.songSet(bit, on);
		if (surface_.songAt != tick) surface_.songAt = tick, surface_.songMask = 0;
		surface_.songMask |= 1u << bit;
		surface_.songBits = (surface_.songBits & ~(1u << bit)) | (unsigned(on) << bit);
	}
#endif
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		surface_.engine.bus.allocate(e.sampleRate);
		surface_.setSampleRate(e.sampleRate);
	}

	// Automation (core/PlayWrite.hpp): what an encoder of page 1 turns. Not
	// while a step or an alternate pad is held: the encoders lock then.
	bool playDirHas() const override { return true; }  // (reanalyse 4, manques) DIRECTION
	core::ChainLink* chainLinks(int& n) override {  // (reanalyse 4, manques) "?" chains
		n = static_cast<int>(sizeof(surface_.chain.link) / sizeof(surface_.chain.link[0]));
		return surface_.chain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(surface_.chain.link) / sizeof(surface_.chain.link[0]));
		return core::chainAnyDue(surface_.chain);
	}
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override {
		namespace pd = pushforet::device;
		if (t.ref >= 0 && t.ref < foret::kParams)
			return t.ref;
		const auto& e = surface_.engine;
		if (t.ref >= pushforet::kLiveDose && t.ref < pushforet::kLiveDose + foret::kTracks)
			return e.trackIns[t.ref - pushforet::kLiveDose].s.fx == core::IFX_NONE ? -1 : pd::kAutoExt + foret::XV_DOSE + t.ref - pushforet::kLiveDose;
		const int x = t.ref - pushforet::kExtRef;
		if (t.ref < pushforet::kExtRef || x >= foret::kModExt)
			return -1;
		int fx, k;
		float lo, hi;
		bool step;
		if (x >= foret::XV_INS && x < foret::XV_BUS && !pd::autoInsRange(e.trackIns[(x - foret::XV_INS) / core::kInsertMain].s, (x - foret::XV_INS) % core::kInsertMain, k, lo, hi, step))
			return -1;
		if (x >= foret::XV_BUS && x < foret::XV_DOSEB && !(core::insertModAt(x - foret::XV_BUS, fx, k) && fx == e.ins.s.fx))
			return -1;
		if (x >= foret::XV_DOSEB) {
			const int tr = x < foret::XV_INSB ? x - foret::XV_DOSEB : (x - foret::XV_INSB) / core::kInsertMain;
			if (e.trackIns[tr].s.fx2 == core::IFX_NONE || (x >= foret::XV_INSB && surface_.insSlotMain(tr, 1, (x - foret::XV_INSB) % core::kInsertMain) < 0))
				return -1;
		}
		return pd::kAutoExt + x;
	}
#endif
	// Resolve against the live voice, leaving the saved key and the shared table alone.
	const char* voiceLabel(int id) const {
		const int track = foret::soundTrack(id), k = foret::soundIndex(id);
		if (track < 0 || k >= foret::TP_COUNT || foret::libControl(k) < 0)
			return "";
		const int voice = surface_.shown.voice[track].load(std::memory_order_relaxed);
		return foret::soundLabel(k, voice);
	}
	bool refShown(int i, char* out, size_t size) const override {
		const auto& table = pushforet::modTable();
		if (!table.valid(i)) return false;
		int id = table.t[i].ref;
		if (id >= pushforet::kModChosen && id < pushforet::kModChosen + foret::kSoundParams)
			id = foret::soundParam(math::clamp(surface_.shown.track.load(), 0, foret::kTracks - 1), id - pushforet::kModChosen);
		const char* label = voiceLabel(id);
		if (!*label) return false;
		std::snprintf(out, size, "%s", label);
		return true;
	}
	int autoTarget(int encoder) const override {
		if (surface_.held || surface_.altHeld >= 0)
			return -1;
		// MOD 3/4 CV IN: encoders 5-8 are the amounts, Rack params too.
		if (surface_.devPage == pushforet::DP_CVIN && encoder >= core::kModIns && encoder < push::kEncoders)
			return MODAMT_PARAM + encoder - core::kModIns;
		int t = surface_.encoderTarget(encoder);  // the page up too (the tabs of Device)
		// (r2, D-N1) a send, ECHO+RVB, an insert's setting: a lane of its own.
		return t >= 0 ? t : pushforet::device::autoLane(surface_, encoder);
	}
	float autoRead(int target) const override {
		return pushforet::device::autoLaneIs(target) ? pushforet::device::autoLaneRead(surface_, target) : Instrument::autoRead(target);
	}
	float* tempCell(int t) override { return t < foret::kParams ? &surface_.param[t] : nullptr; }  // (corrjeu) TEMP
	void autoWrite(int target, float value) override {
		if (pushforet::device::autoLaneIs(target))
			pushforet::device::autoLaneWrite(surface_, target, value);
		else
			Instrument::autoWrite(target, value);
	}
	float autoDefault(int target) const override {
		return pushforet::device::autoLaneIs(target) ? pushforet::device::autoLaneDefault(target) : Instrument::autoDefault(target);
	}
	void autoName(int target, char* out, size_t size) const override {
		if (pushforet::device::autoLaneIs(target))
			pushforet::autoLaneName(target, out, size);
		else if (const char* label = voiceLabel(target); *label)
			std::snprintf(out, size, "T%d %s", foret::soundTrack(target) + 1, label);
		else
			Instrument::autoName(target, out, size);
	}
	uint32_t undoStamp() const override { return surface_.undo.serial; }
	// Record, Quantize, Double and Fixed Length + a step are the surface's.
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	// The Device button: the eight tabs of the unified charter (core/Tabs.hpp),
	// drawn and turned by the surface as RACINE does: SOURCE (1/2 = page 1, 2/2
	// the voice's further controls), FILTRE, AMPLI, FX, MOD (1/4 the LFO, 2/4
	// the pressure, 3/4 CV IN, 4/4 CV OUT: the assignable jacks), PAS, MACHINE
	// (1/3, 2/3, 3/3 SCALE: the eight tracks' TUNE in Core's key), + = KIT. Device = the next
	// sub-page of the tab, Add Effect = FX (device::kPages stays the list of
	// what the pages reach).
	int ownDevicePages() const override { return 1 + pushforet::kDevPages; }
	int ownDevicePageShown() const override { return surface_.devPage; }
	void ownDevicePage(int page) override {
		if (surface_.coreInsertWanted(page)) {  // (2026-11-13, ultime v2_a) Add Effect on SEND/DUCK
			askChannelInsert(shiftHeld() ? 1 : 0);  // (r1, D9) Shift = INSERT 2, as the other machines
			return;
		}
		surface_.devicePage(page);
	}
	const core::TabSet* deviceTabs() const override { return &pushforet::kTabs; }
	/// (dekel vue) FX 5/5 REVERB/ECHO/DUCK up: Device = CORE FX (core/SharedFxPage.hpp).
	int sendDuckPage() const override { return pushforet::DP_TSEND; }
	bool surfaceLegend(bool shiftLayer) const override {
		core::Legend l;
		surface_.legend(l, shiftLayer);
		return !l.empty();
	}

	// The bank of its own (User, core/UserBank.hpp), in <Rack user
	// folder>/PushRack/user/Foret/: from Clip the kit and the pattern on the
	// pads, from Note or Track the kit, from Device > PAS the pattern.
	const char* userFolder() const override { return "Foret"; }
	void userCapture() override {
		readKnobs();
		surface_.userCapture();
	}
	json_t* userEncode() override {
		const pushforet::Surface::UserSound& u = surface_.userSnap;
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Foret"));
		json_object_set_new(rootJ, "version", json_integer(pushforet::Surface::kVersion));
		// A track's sound alone (2026-11-03): "what": "sound", the lines of
		// one track of a kit (track 0), its family by name ("CH").
		if (u.what == pushforet::Surface::USER_SOUND) {
			json_object_set_new(rootJ, "what", json_string("sound"));
			json_object_set_new(rootJ, "sound", json_string(pushforet::Surface::soundText(u).c_str()));
			int f = foret::soundOfTag(u.family);
			json_object_set_new(rootJ, "soundFamily", json_string(foret::kSoundFamilyName[f < 0 ? foret::SF_NONE : f]));
			return rootJ;
		}
		json_object_set_new(rootJ, "what", json_string(u.what == pushforet::Surface::USER_PATTERN ? "pattern" : u.what == pushforet::Surface::USER_BOTH ? "kit+pattern" : "kit"));
		json_object_set_new(rootJ, "kit", json_string(pushforet::Surface::userKitText(u).c_str()));
		std::string pat;
		foret::writePattern(u.pattern, [&](const char* text) { pat += text; });
		json_object_set_new(rootJ, "pattern", json_stringn(pat.c_str(), pat.size()));
		char ins[core::kInsertTextMax];
		u.ins.write(ins, sizeof(ins));
		json_object_set_new(rootJ, "insert", json_string(ins));  // with the kit (core/Insert.hpp), by key
		// Its family (Families.hpp, 2026-11-03), by name: that of the kit it came
		// from, else judged from its voices.
		int family = u.what == pushforet::Surface::USER_PATTERN ? foret::kBankPattern : u.family >= 0 ? u.family : foret::guessKitFamily(u.param);
		json_object_set_new(rootJ, "family", json_string(foret::bankFamilyName(family)));
		return rootJ;
	}
	// The bank by family (core/UserBank.hpp, FAMILIES): the USER page sorted by it.
	bool userTagged() const override { return true; }
	/// The family of a file: its "family"; a file written before has none: a
	/// pattern is PATTERN, a kit takes that of the factory kit it is nearest
	/// to (guessKitFamily), else USER. Never lost: a file that is not
	/// FORET's (or unreadable) is USER.
	int userTagOf(json_t* rootJ) override {
		// A track's sound alone (2026-11-03): its "soundFamily", else judged from its name and voice.
		json_t* w = json_object_get(rootJ, "what");
		if (json_is_string(w) && std::string(json_string_value(w)) == "sound") {
			json_t* sf = json_object_get(rootJ, "soundFamily");
			int f = foret::soundFamilyByName(json_is_string(sf) ? json_string_value(sf) : nullptr);
			if (f < 0) {
				json_t* text = json_object_get(rootJ, "sound");
				f = pushforet::Surface::soundTextFamily(json_is_string(text) ? json_string_value(text) : "");
			}
			return foret::soundTag(f);
		}
		json_t* fam = json_object_get(rootJ, "family");
		int tag = foret::bankFamilyByName(json_is_string(fam) ? json_string_value(fam) : nullptr);
		if (tag >= 0)
			return tag;
		json_t* what = json_object_get(rootJ, "what");
		if (json_is_string(what) && std::string(json_string_value(what)) == "pattern")
			return foret::kBankPattern;
		json_t* kit = json_object_get(rootJ, "kit");
		if (!json_is_string(kit))
			return foret::kBankUser;
		auto u = std::make_unique<pushforet::Surface::UserSound>();
		pushforet::Surface::userKitRead(*u, json_string_value(kit));
		return foret::guessKitFamily(u->param);
	}
	bool userRetag(json_t* rootJ, int tag) override {
		// A sound moves among the families of sounds only, a kit among the kits'.
		bool sound = foret::isSoundTag(userTagOf(rootJ));
		if (sound != foret::isSoundTag(tag))
			return false;
		if (sound) {
			json_object_set_new(rootJ, "soundFamily", json_string(foret::kSoundFamilyName[foret::soundOfTag(tag)]));
			return true;
		}
		if (tag < 0 || tag >= foret::kBankFamilies || tag == foret::kBankPattern || userTagOf(rootJ) == foret::kBankPattern)
			return false;
		json_object_set_new(rootJ, "family", json_string(foret::bankFamilyName(tag)));
		return true;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		if (!machine || std::string(json_string_value(machine) ? json_string_value(machine) : "") != "Foret")
			return false;
		pushforet::Surface::UserSound& u = surface_.userIn;
		json_t* what = json_object_get(rootJ, "what");
		std::string w = what && json_string_value(what) ? json_string_value(what) : "kit+pattern";
		u.what = w == "pattern" ? pushforet::Surface::USER_PATTERN : w == "kit" ? pushforet::Surface::USER_KIT : pushforet::Surface::USER_BOTH;
		if (w == "sound") {  // a track's sound alone (2026-11-03): its track 0
			u.what = pushforet::Surface::USER_SOUND;
			json_t* text = json_object_get(rootJ, "sound");
			pushforet::Surface::userKitRead(u, json_is_string(text) ? json_string_value(text) : "");
			surface_.resolveUserSamples(u);  // (2026-11-04) its sample, by its path
			u.family = userTagOf(rootJ);
			return true;
		}
		json_t* kit = json_object_get(rootJ, "kit");
		pushforet::Surface::userKitRead(u, kit && json_string_value(kit) ? json_string_value(kit) : "");
		surface_.resolveUserSamples(u);  // (2026-11-04) the tracks' samples, by their paths
		u.pattern.clear();
		if (json_t* p = json_object_get(rootJ, "pattern"))
			foret::readPattern(u.pattern, json_string_value(p) ? json_string_value(p) : "");
		// A kit saved before the insert: none.
		json_t* ins = json_object_get(rootJ, "insert");
		u.ins.read(json_is_string(ins) ? json_string_value(ins) : "");
		// Its family: the kit saved from it next goes into the same one.
		u.family = userTagOf(rootJ);
		return true;
	}
	void userApply() override {
		readKnobs();
		surface_.userApply(userIncoming_);  // its place: a sound of a track goes where it was asked
		writeKnobs();
	}

	// The Session page: the eight patterns, on the next bar (on the bar line for
	// a whole-rack scene).
	int patternCount() const override { return foret::kPatterns; }
	int currentPattern() const override { return surface_.resting() ? -1 : surface_.engine.current; }
	int queuedPattern() const override { return surface_.queuedShown(); }
	int64_t chainTicksLeft() const override { return surface_.chainLeft(); }  // (corrjeu) LAST
	// "Nothing" in a scene (2026-11-02): the sequencer falls silent, a scene wakes it.
	bool patternStops() const override { return true; }
	void stopPattern() override { surface_.rest(); }
	uint32_t usedPatterns() const override { return surface_.usedPatterns(); }
	void selectPattern(int p) override {
		surface_.setContext(context());
		surface_.selectPattern(p);
	}
	void launchPattern(int p) override {
		readKnobs();
		surface_.setContext(context());
		surface_.launch(p, currentTick());  // on Core's bar, with the RATE of the scene
		writeKnobs();
	}
	// RATE (core/Rate.hpp): Double held + scene button, or Device > MASTER.
	int rateParam() const override { return RATE_PARAM; }
	int ratePlaying() const override { return surface_.rate(); }

	// Browse by family (Families.hpp, 2026-11-03): a page a family, scene
	// buttons 1-8 = FOREST PSY, PSY CHILL, ACOUSTIC, TECHNO, HOUSE,
	// BREAKS/DNB, HIPHOP/LOFI, INIT with their pattern, Shift + 1-8 (pages
	// 9-16) the same, the sound alone; the places a family leaves free are
	// gaps the list steps over. A kit is still factoryKit()'s index (what the
	// panel and the patches name). A load goes through the surface's Undo.
	// (ultime, 2026-11-13) A new FORET: a name of Browse loads the SOUND alone
	// (pages 1-8, scene buttons 1-8), Shift = with its pattern (pages 9-16);
	// a patch of before (no "browseSound" in it): as it was, the pattern first.
	// The last place of each page is "? DICE": a kit of that family drawn.
	bool browseSound_ = false;
	uint32_t browseDice_ = 0x2545F491u;
	/// Place `index` of the list as the table of Families.hpp names it.
	int browseSlot(int index) const {
		if (!browseSound_ || index < 0 || index >= foret::kKitSlots)
			return index;
		return foret::kitPageOther(index / 8) * 8 + index % 8;
	}
	int browseCount() const override { return foret::kKitSlots; }
	int browseCurrent() const override {
		if (surface_.kit < 0)
			return -1;
		return browseSlot(foret::slotOfKit(surface_.kit, surface_.kitWithPattern));
	}
	const char* browseWhat() const override { return "KIT"; }
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const override {
		index = browseSlot(index);
		if (foret::kitDicePlace(index)) {  // (ultime)
			std::snprintf(id, idSize, "?");
			std::snprintf(name, nameSize, "DICE");
			return;
		}
		int kit = foret::kitOfSlot(index);
		if (kit < 0) {
			if (idSize)
				id[0] = 0;
			if (nameSize)
				name[0] = 0;
			return;
		}
		std::snprintf(id, idSize, "%d", kit + 1);
		std::snprintf(name, nameSize, "%s", foret::kitName(kit));
	}
	bool browseGap(int index) const override {
		index = browseSlot(index);
		return foret::kitOfSlot(index) < 0 && !foret::kitDicePlace(index);
	}
	// (lot 0812C genre) The genres of a kit (foret/Genres.hpp), on the first
	// eight pages only (the next eight are the same kits the other way).
	uint32_t browseGenres(int index) const override {
		if (index < 0 || index >= foret::kKitSlots || !foret::kitPageWithPattern(index / 8))
			return 0;
		return foret::kitGenres(foret::kitOfSlot(browseSlot(index)));
	}
	int browseGenreOfGen() const override { return core::genreOfStyleNow(foret::kGenStyleNames, foret::kGenStyles, surface_.gen.style); }
	void browseGenrePick(int g) override {
		const int st = core::genreStyleFor(g, foret::kGenStyleNames, foret::kGenStyles, surface_.gen.style);
		if (st < 0 || st == surface_.gen.style)
			return;
		surface_.gen.style = static_cast<uint8_t>(st);
		surface_.guide.say("GEN style: %.8s", foret::kGenStyleNames[st]);
	}
	void browsePageName(int page, char* out, size_t size) const override {
		foret::kitPageName(browseSound_ && page >= 0 && page < 2 * foret::kKitFamilies ? foret::kitPageOther(page) : page, out, size);
	}
	/// USER: sorted by family; a page names the families it holds ("TECHNO / USER").
	void browseUserPageName(int page, char* out, size_t size) const override {
		if (!size)
			return;
		out[0] = 0;
		int n = userBank_.count(), from = page * core::Browse::kPage;
		if (from >= n)
			return;
		int to = std::min(n, from + core::Browse::kPage) - 1;
		int a = userBank_.tag(from), b = userBank_.tag(to);
		if (a == b)
			std::snprintf(out, size, "%s", foret::bankFamilyName(a));
		else
			std::snprintf(out, size, "%.10s / %.10s", foret::bankFamilyName(a), foret::bankFamilyName(b));
	}
	void browseLoad(int index) override {
		index = browseSlot(index);
		int kit = foret::kitOfSlot(index);
		if (foret::kitDicePlace(index)) {  // (ultime) ? DICE: a kit of the page's family
			browseDice_ ^= browseDice_ << 13;
			browseDice_ ^= browseDice_ >> 17;
			browseDice_ ^= browseDice_ << 5;
			kit = foret::kitDice(index, browseDice_);
		}
		if (kit < 0)
			return;  // a gap
		readKnobs();
		surface_.browseKit(kit, foret::slotWithPattern(index));  // (v9 gen browse) GEN's style follows the kit
		writeKnobs();
	}

	/// The side chain FORET publishes: 0..1, the hits of the source track (the
	/// kick, track 1, by default), each up to its velocity, falling over SC Rel.
	/// For the machines that duck under FORET's kick (Core's side-chain bus).
	float kickEnvelope() const { return surface_.kickEnvelope(); }

	// --- the samples (2026-11-04): a copy of each in the patch's storage -------------------
	/// Saving: each file a track or a scene plays is copied into the patch's
	/// storage (once; read before its path when the patch loads, so that the
	/// patch survives the library moving); the copies no longer named go.
	//
	// (2026-11-04, fiabilité) The copy is made beside it (".tmp") then renamed:
	// a copy that fails leaves nothing half-written (it is made again at the
	// next save). A file changed since (another size, another date) is copied
	// again. A file bigger than kSampleReadMax is not copied (its path only).
	// The copy of a file named but not read (FULL, BAD) stays. Only the scenes
	// stored count. Nothing leaves here as an exception.
	void onSave(const SaveEvent& e) override {
		Instrument::onSave(e);
		try {
			saveSamples();
		}
		catch (...) {
		}
	}
	void saveSamples() {
		std::vector<std::string> keep, named;
		auto add = [&](int id) {
			const foret::SampleEntry* s = surface_.samples.pool.at(id);
			if (!s)
				return;
			named.push_back(s->path);
			if (s->status == foret::SST_OK)
				keep.push_back(s->path);
		};
		for (int t = 0; t < foret::kTracks; t++) {
			add(surface_.engine.sampleId[t]);
			for (const pushforet::SceneSound& sc : surface_.sceneSound)
				if (sc.stored)
					add(sc.sampleId[t]);
			for (const pushforet::SceneSound& sc : surface_.sceneHand)  // (2026-11-05) the scenes as stored by hand
				if (sc.stored)
					add(sc.sampleId[t]);
		}
		namespace fs = std::filesystem;
		std::error_code ec;
		std::string dir = named.empty() ? getPatchStorageDirectory() : createPatchStorageDirectory();
		if (dir.empty())
			return;
		fs::path d = fs::u8path(dir);
		std::vector<std::string> names;
		for (const std::string& path : named)
			names.push_back(foret::sampleStoredName(path));
		for (const std::string& path : keep) {
			fs::path to = d / fs::u8path(foret::sampleStoredName(path));
			fs::path from = fs::u8path(path);
			ec.clear();
			if (!fs::is_regular_file(from, ec))
				continue;  // the file gone: its copy (if any) stays
			uintmax_t size = fs::file_size(from, ec);
			if (ec)
				continue;
			if (size > foret::kSampleReadMax) {
				fs::remove(to, ec);  // too big to copy: an old copy of it would mask it
				continue;
			}
			fs::file_time_type when = fs::last_write_time(from, ec);
			if (ec)
				continue;
			std::error_code ec2;
			if (fs::is_regular_file(to, ec2) && fs::file_size(to, ec2) == size && !ec2 && fs::last_write_time(to, ec2) == when && !ec2)
				continue;  // copied already, the same
			fs::path tmp = to;
			tmp += ".tmp";
			fs::remove(tmp, ec2);
			ec.clear();
			if (fs::copy_file(from, tmp, fs::copy_options::overwrite_existing, ec) && !ec && fs::file_size(tmp, ec) == size && !ec) {
				fs::last_write_time(tmp, when, ec);
				fs::rename(tmp, to, ec);
			}
			if (ec)
				fs::remove(tmp, ec2);
		}
		for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
			std::string n = it->path().filename().u8string();
			if (n.rfind("smp_", 0) == 0 && std::find(names.begin(), names.end(), n) == names.end())
				fs::remove(it->path(), ec);
		}
	}
	/// Added (a patch loaded): the files not found when the text was read, from
	/// the patch's storage now that it is known.
	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		surface_.samples.pool.storeDir = getPatchStorageDirectory();
		surface_.samples.pool.retryMissing();
	}

	// --- audio ---------------------------------------------------------------------------
	int knobCount_ = 0;
	void onRemove(const RemoveEvent& e) override {
		pushforet::Surface::dropKick(id);
		pushforet::Surface::dropKickPattern(id);  // the kick's steps (core::KickPattern) too
		Instrument::onRemove(e);
	}
	void processAudio(const ProcessArgs& args) override {
		surface_.setSampleRate(args.sampleRate);
		if (askKit.load(std::memory_order_relaxed) >= 0) {
			int k = askKit.exchange(-1, std::memory_order_relaxed);
			readKnobs();
			surface_.loadKit(k % foret::kKits, k < foret::kKits);
			writeKnobs();
		}
		// What Rack holds goes to the surface every eighth sample (the control
		// block of the engine): 400 params at every sample would cost more
		// than they say. What the surface moved itself (a scene's sound, on a
		// tick of Core) goes to Rack first.
		if (surface_.paramsChanged) {
			surface_.paramsChanged = false;
			writeKnobs();
		}
		if (--knobCount_ <= 0) {
			knobCount_ = foret::kControlBlock;
			readKnobs();
		}
		bool individual[foret::kTracks];
		for (int t = 0; t < foret::kTracks; t++)
			individual[t] = outputs[TRACK_OUTPUT + t].isConnected();
		for (int i = 0; i < core::kModIns; i++) {
			surface_.modWired[i] = inputs[MOD_INPUT + i].isConnected();
			surface_.modVolts[i] = inputs[MOD_INPUT + i].getVoltage();
		}
		for (int o = 0; o < core::kCvOuts; o++)
			surface_.cvOutWired[o] = outputs[CVOUT_OUTPUT + o].isConnected();
		surface_.engineFrozen = freezeEngineOff();  // (freeze, 22/11) FROZEN: the tape plays
		surface_.engine.notesOff = notesOff.load(std::memory_order_relaxed);  // (corr2 rythme, R1)
		{  // (corr2 rythme, R3) the dry cuts Core asked (contract 2), on this thread
			const int ask = dryAsk_.load(std::memory_order_relaxed) == 0 ? 0 : dryAsk_.exchange(0, std::memory_order_acq_rel);
			if (ask & kDryAll)
				surface_.engine.dryCutAll();
			for (int t = 0; t < foret::kTracks; t++)
				if ((ask >> t) & 1)
					surface_.dryCutTrack(t, false);
		}
		// (v3 LIANE) The hits of a LIANE (core/LianeBus.hpp): the track struck now,
		// as a pad would (not recorded). Frozen: the tape plays, they are let go.
		for (int t = 0; t < foret::kTracks; t++) {
			float lv = 0.f;
			int ld = 0;
			if (core::LianeHits::get().take(core::LianeHits::LH_FORET, lianeIn_, t, lv, ld) && !surface_.engineFrozen)
				surface_.engine.hitNow(t, lv, false);
		}
		if (surface_.kickBass)  // (lot1512 son, 4) K.BASS: the note of RACINE's line (read only when on)
			surface_.engine.bassMidi = core::BassBus::get().read(args.frame);
		foret::Engine::Out out = surface_.process(individual, context(), voiceOn());
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(surface_.cvOut[o]);
		// The kick on the side-chain bus (core/Sidechain.hpp): RACINE's Duck (and
		// every machine with one) follows it with nothing in its SC IN.
		if (voiceOn())  // (freeze, 22/11) the kick through the tape too
			core::SidechainBus::get().publish(id, args.frame, freezeTap(core::FZS_COUNT, surface_.kickEnvelope()));
		else
			pushforet::Surface::dropKick(id);
		// The kick's steps (core::KickPattern): RACINE's GEN avoids them or lands on them.
		surface_.publishKickPattern(id, args.frame);
		if (surface_.paramsChanged) {  // a scene's sound came in (or glides), the editor of the panel
			surface_.paramsChanged = false;
			writeKnobs();
		}
		// The sounds of a track (2026-11-03): the panel's "Save this sound", and a
		// sound of the bank that came in as a preview (Instrument said "loaded").
		if (surface_.soundSaveAsked >= 0) {
			int t = surface_.soundSaveAsked;
			surface_.soundSaveAsked = -1;
			saveTrackSound(t);
		}
		if (surface_.soundPreviewSaid) {
			surface_.soundPreviewSaid = false;
			flash("SOUNDS: preview (Select = load it)");
		}
		// The editor of the panel (core/Editor.hpp, taken in Surface::process):
		// its SAVE = User.
		if (surface_.userSaveAsked) {
			surface_.userSaveAsked = false;
			if (userBank_.saving())
				flash("USER: still writing the last one");
			else {
				userCapture();
				userBank_.askSave();
				flash("USER: saving...");
			}
		}
		outputs[LEFT_OUTPUT].setVoltage(out.left);
		outputs[RIGHT_OUTPUT].setVoltage(out.right);
		// No cable in MIX L / R: Push Core mixes the machine by itself. A track
		// with a cable in its own output has left that mix.
		shareAudio(args, out.left, out.right, outputs[LEFT_OUTPUT].isConnected() || outputs[RIGHT_OUTPUT].isConnected());
		// (2026-11-05) The tracks' SEND A / SEND B (FX 4/4 DYN) to Core's shared reverb and echo.
		shareSends(args, out.sendAL, out.sendAR, out.sendBL, out.sendBR, out.sendCL, out.sendCR, out.sendDL, out.sendDR);  // (volume2) + C, D
		outputs[TRIG_OUTPUT].setChannels(foret::kTracks);
		for (int t = 0; t < foret::kTracks; t++) {
			outputs[TRACK_OUTPUT + t].setVoltage(out.track[t]);
			if (out.hit[t] > 0.f)
				trig_[t].trigger(1e-3f);
			outputs[TRIG_OUTPUT].setVoltage(trig_[t].process(args.sampleTime) ? 10.f : 0.f, t);
		}
	}

	void render(core::Canvas& c) override {
		// A kit of the bank moved to another family: the highlight follows it.
		int moved = userBank_.takeMoved();
		if (moved >= 0 && browse_.open && browse_.user) {
			browse_.cursor = moved;
			browse_.page = moved / core::Browse::kPage;
		}
		surface_.render(c);
		char buf[64];
		surface_.status(buf, sizeof(buf));
		setStatus("%s", buf);
	}

	void onReset() override {
		for (bool& h : surface_.engine.holdSync)  // (lot1512 liste, 18)
			h = false;
		for (bool& h : surface_.engine.sampleSync)  // (lot1512 liste, 17)
			h = false;
		for (bool& h : surface_.engine.syncStretch)
			h = false;
		for (foret::Pattern& p : surface_.engine.patterns)
			p.clear();
		for (float& v : surface_.engine.all)  // (corrjeu) ALL TRACKS
			v = 0.f;
		surface_.engine.current = 0;
		surface_.engine.queued = -1;
		surface_.engine.switchAt16 = -1;
		surface_.engine.resting = false;
		surface_.wakeTo = -1;
		surface_.coreQueued = false;
		// (an2212 robot) what startEmpty() leaves: the strip's ENERGY, the scenes' RATE, the roll, the latches
		surface_.param[foret::P_ENERGY] = foret::paramDefault(foret::P_ENERGY);
		for (int p = 0; p < foret::kPatterns; p++)
			surface_.sceneRate[p] = surface_.sceneHandRate[p] = -1;
		surface_.repeatRate = 4;  // 1/16
		surface_.repeatLatch = surface_.accentLatch = surface_.fillLatch = false;
		for (int8_t& g : surface_.sceneGrid)
			g = -1;
		for (int8_t& g : surface_.sceneMeter)
			g = -1;
		surface_.startEmpty();
#ifdef PUSHRACK_APP
		surface_.loadKit(0, false, false);
#endif
		browseSound_ = true;    // (ultime) as a new FORET
		// (corr 2212) what waited, the anchors, GEN, KICK BASS and AUTO FILL too
		surface_.genWaiting = surface_.mutWaiting = false;
		surface_.gen = foret::GenSettings();
		surface_.gen.seed = rack::random::u32() | 1u;  // its own dice, as a new machine's
		surface_.gen.mutateSeed = rack::random::u32() | 1u;
		surface_.genShaped = -1;
		surface_.anchorsClear();
		for (float& k : surface_.kickKeyed)
			k = -1.f;
		surface_.kickBass = surface_.engine.bassFollow = false;
		surface_.autoFill = 0;
		surface_.engine.fillPlan.bar = -1;
		for (int t = 0; t < foret::kTracks; t++)
			surface_.engine.mute[t] = false;
		surface_.undo.clear();

		surface_.engine.solo = 0;
		surface_.engine.ins.s.clear();  // no insert, in no scene
		surface_.engine.dyn.clear();    // (2026-11-05) no send to Core, the dynamics as the knobs say
		// (v1 coherence) No scene keeps a sound (its insert, its tracks' inserts,
		// its samples, its params: before, only the first three were cleared and a
		// stored scene brought the old kit back), none by hand, soundScene = 1.
		surface_.forgetSceneSounds();
		for (core::Insert& ti : surface_.engine.trackIns)
			ti.restart();
		surface_.engine.ins.restart();
		surface_.mod.a.clear();  // the jacks: nothing assigned (the amounts: Rack resets them)
		surface_.mod.learning = -1;
		surface_.liveSet.a.clear();  // the LIVE page: every encoder its own
		surface_.liveSet.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			surface_.mod.a.amount[i] = params[MODAMT_PARAM + i].getValue();
		surface_.autoStore = true;  // AUTO STORE: on, as a new FORET
		surface_.chain.clear();     // (2026-11-04) no scene chains
		surface_.sceneLevel.clearAll();  // (r4) no trims
		writeKnobs();
	}

	// --- the patch -------------------------------------------------------------------------
	// "foretVersion" says which step wrote it; "foret" is Surface::save(), whose
	// reader skips what it does not know: a patch of step 1 loads in the later
	// steps, and the params (ids) never move. (27/10/2026) "autoStore": AUTO
	// STORE of the scenes; absent (a patch of before) = off.
	json_t* dataToJson() override {
		json_t* root = json_object();
		json_object_set_new(root, "foretVersion", json_integer(pushforet::Surface::kVersion));
		json_object_set_new(root, "voice", voiceToJson());
		{  // (lot1512 liste, 18) the tracks whose Hold is on the tempo (absent: none, as before)
			int mask = 0;
			for (int t = 0; t < foret::kTracks; t++)
				mask |= surface_.engine.holdSync[t] ? 1 << t : 0;
			if (mask)
				json_object_set_new(root, "holdSync", json_integer(mask));
			int sync = 0;  // (lot1512 liste, 17) SYNC of the samples (absent: none)
			for (int t = 0; t < foret::kTracks; t++)
				sync |= surface_.engine.sampleSync[t] ? 1 << t : 0;
			if (sync)
				json_object_set_new(root, "sampleSync", json_integer(sync));
			int str = 0;  // STRETCH rather than VARI (absent: VARI)
			for (int t = 0; t < foret::kTracks; t++)
				str |= surface_.engine.syncStretch[t] ? 1 << t : 0;
			if (str)
				json_object_set_new(root, "syncStretch", json_integer(str));
		}
		std::string text = surface_.save();
		json_object_set_new(root, "foret", json_stringn(text.c_str(), text.size()));
		// MUTATE anchored (2026-11-03): the anchor of each scene whose pattern is a variation, else null.
		{
			json_t* anchors = json_array();
			std::string a[foret::kPatterns];
			surface_.anchorsWrite([&](int p, const std::string& s) { a[p] = s; });
			for (int p = 0; p < surface_.savedScenes(); p++)  // (patterns32) as far as a scene holds something
				json_array_append_new(anchors, a[p].empty() ? json_null() : json_stringn(a[p].c_str(), a[p].size()));
			json_object_set_new(root, "mutateAnchors", anchors);
		}
		// The insert of the master bus (core/Insert.hpp), by key: now and in each scene.
		char insText[core::kInsertTextMax];
		surface_.engine.ins.s.write(insText, sizeof(insText));
		json_object_set_new(root, "insert", json_string(insText));
		json_t* sceneIns = json_array();
		for (int p = 0; p < surface_.savedScenes(); p++) {  // (patterns32) a light patch
			surface_.sceneSound[p].ins.write(insText, sizeof(insText));
			json_array_append_new(sceneIns, json_string(insText));
		}
		json_object_set_new(root, "sceneInserts", sceneIns);
		// (2026-11-05) The master's insert of the scenes as stored by hand (their
		// sound is in "foret": HSOUND...); null = nothing stored by hand there.
		json_t* handIns = json_array();
		for (int p = 0; p < surface_.savedScenes(); p++) {  // (patterns32) a light patch
			if (!surface_.sceneHand[p].stored) {
				json_array_append_new(handIns, json_null());
				continue;
			}
			surface_.sceneHand[p].ins.write(insText, sizeof(insText));
			json_array_append_new(handIns, json_string(insText));
		}
		json_object_set_new(root, "handInserts", handIns);
		// (2026-11-05) FX 4/4 DYN: the sends to Core, the detail of the dynamics
		// (foret/Dynamics.hpp), only what differs from the defaults.
		{
			char dynText[4096];
			surface_.engine.dyn.write(dynText, sizeof(dynText));
			if (dynText[0])
				json_object_set_new(root, "dyn", json_string(dynText));
		}
		// The assignable jacks, by the key of their target (core/ModIn.hpp):
		// the player's cabling, not in the scenes. Absent = nothing assigned.
		const core::ModTable& mt = pushforet::modTable();
		json_t* modIn = json_array();
		for (int i = 0; i < core::kModIns; i++) {
			json_t* m = json_object();
			const char* key = surface_.mod.targetKey(i, mt);
			json_object_set_new(m, "target", key[0] ? json_string(key) : json_null());
			json_object_set_new(m, "amount", json_real(surface_.mod.a.amount[i]));
			json_array_append_new(modIn, m);
		}
		json_object_set_new(root, "modIn", modIn);
		json_t* cvOut = json_array();
		for (int o = 0; o < core::kCvOuts; o++) {
			json_t* m = json_object();
			const char* key = surface_.mod.sourceKey(o, mt);
			json_object_set_new(m, "source", key[0] ? json_string(key) : json_null());
			json_array_append_new(cvOut, m);
		}
		json_object_set_new(root, "cvOut", cvOut);
		facade::modRoutesToJson(root, surface_.mod, mt);  // (2026-11-05) MOD by gesture
		// The LIVE page (core/Live.hpp), by key: the player's layout.
		json_object_set_new(root, "live", facade::liveToJson(surface_.liveSet, pushforet::liveTable()));  // + the inserts' doses (2026-11-03)
		// The editor of the panel: follow the Push, the tab and the track shown
		// (26/10/2026; absent = the panel's own tab, track 1, not following).
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(surface_.editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(surface_.editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(surface_.editor.panelElement.load()));
		json_object_set_new(root, "editor", ed);
		// (corrjeu) ALL TRACKS, only when it is on: absent = 0.
		if (surface_.engine.allUsed()) {
			json_t* all = json_object();
			for (int k = 0; k < foret::Engine::AL_COUNT; k++)
				if (surface_.engine.all[k] != 0.f)
					json_object_set_new(all, pushforet::Surface::allName(k), json_real(surface_.engine.all[k]));
			json_object_set_new(root, "allTracks", all);
		}
		// AUTO STORE (27/10/2026): a scene left keeps what it played.
		json_object_set_new(root, "autoStore", json_boolean(surface_.autoStore));
		// (r4, live) The scenes' trims kept by GEN / MUTATE; absent = 0 dB (as before).
		if (surface_.sceneLevel.any()) {
			char trims[384];  // (patterns32) 32 trims
			surface_.sceneLevel.write(trims, sizeof(trims), surface_.savedScenes());
			json_object_set_new(root, "sceneTrim", json_string(trims));
		}
		// (ultime) Browse loads the sound alone (a new FORET); absent = the pattern first, as before.
		if (browseSound_)
			json_object_set_new(root, "browseSound", json_true());
		// (r1) Shift + New + row 2 in the common order (a new FORET); absent = the row of before.
		if (surface_.mutRowCommon)
			json_object_set_new(root, "mutRowCommon", json_true());
		// (2026-11-04) The chain of the scenes (core/SceneChain.hpp): only when one chains.
		char chainText[core::kChainTextMax];
		surface_.chain.toText(chainText, sizeof(chainText));
		if (chainText[0])
			json_object_set_new(root, "sceneChain", json_string(chainText));
		{  // (corrlis) the level of a GEN still sought; absent: none
			const std::string level = surface_.levelSave();
			if (!level.empty())
				json_object_set_new(root, "genLevel", json_string(level.c_str()));
		}
		return root;
	}
	// A patch, a preset, a duplicate (2026-11-03, "vide"): read on the start
	// a FORET had before it started empty (the first kit and its pattern,
	// the params there), so that a patch saved before loads exactly as it
	// was saved, whatever fields or params it lacks (a patch of a generator
	// with no "data" too).
	void fromJson(json_t* rootJ) override {
		surface_.startLegacy();
		browseSound_ = false;  // (ultime) a patch of before: the pattern first (its "browseSound" says otherwise)
		surface_.paramsChanged = false;  // what Rack reads from the patch is not written over
		for (int i = 0; i < foret::kParams; i++)
			params[i].setValue(surface_.param[i]);
		Instrument::fromJson(rootJ);
	}
	void dataFromJson(json_t* root) override {
		voiceFromJson(root);
		{  // (lot1512 liste, 18)
			const int mask = static_cast<int>(json_integer_value(json_object_get(root, "holdSync")));
			for (int t = 0; t < foret::kTracks; t++)
				surface_.engine.holdSync[t] = (mask >> t) & 1;
			const int sync = static_cast<int>(json_integer_value(json_object_get(root, "sampleSync")));
			for (int t = 0; t < foret::kTracks; t++)
				surface_.engine.sampleSync[t] = (sync >> t) & 1;
			const int str = static_cast<int>(json_integer_value(json_object_get(root, "syncStretch")));
			for (int t = 0; t < foret::kTracks; t++)
				surface_.engine.syncStretch[t] = (str >> t) & 1;
		}
		// A patch of step 1 has none of the step-2 params: Rack left them at
		// the first kit's, the module's defaults. They go back to neutral (no
		// filter, the amp free, nothing sent...): the patch sounds as it did.
		json_t* v = json_object_get(root, "foretVersion");
		if (!v || json_integer_value(v) < 2)
			for (int i = foret::kFxBase; i < foret::kParams; i++)
				params[i].setValue(foret::paramDefault(i));
		surface_.samples.pool.storeDir = getPatchStorageDirectory();  // (2026-11-04) a sample's copy there is read first
		if (json_t* t = json_object_get(root, "foret"))
			if (surface_.load(json_string_value(t)) && surface_.old909)  // (28/12) the 909's open hat, ride and crash of before
				for (int k = 0; k < foret::kTracks; k++) {
					float s[foret::kSoundParams];
					for (int i = 0; i < foret::kSoundParams; i++)
						s[i] = params[foret::soundParam(k, i)].getValue();
					surface_.hats909(s, surface_.engine.altMask[k], surface_.engine.alt[k]);
					for (int i : {foret::TP_DECAY, foret::TP_C1, foret::TP_C2})
						if (s[i] != params[foret::soundParam(k, i)].getValue())
							params[foret::soundParam(k, i)].setValue(s[i]);
				}
		// MUTATE's anchors (absent, a patch of before: none, the first MUTATE takes the pattern as it is).
		surface_.anchorsClear();
		if (json_t* anchors = json_object_get(root, "mutateAnchors"))
			for (int p = 0; p < foret::kPatterns && p < static_cast<int>(json_array_size(anchors)); p++) {
				json_t* a = json_array_get(anchors, p);
				if (json_is_string(a))
					surface_.anchorRead(p, json_string_value(a));
			}
		// The insert: a patch from before it has none, nor its scenes.
		json_t* insJ = json_object_get(root, "insert");
		surface_.engine.ins.s.read(json_is_string(insJ) ? json_string_value(insJ) : "");
		json_t* sceneInsJ = json_object_get(root, "sceneInserts");
		for (int p = 0; p < foret::kPatterns; p++) {
			json_t* sv = sceneInsJ ? json_array_get(sceneInsJ, p) : nullptr;
			surface_.sceneSound[p].ins.read(json_is_string(sv) ? json_string_value(sv) : "");
		}
		// (2026-11-05) The scenes as stored by hand: their master's insert (a
		// patch of before, or a scene as stored: the scene's).
		json_t* handInsJ = json_object_get(root, "handInserts");
		for (int p = 0; p < foret::kPatterns; p++) {
			pushforet::SceneSound& h = surface_.sceneHand[p];
			json_t* hv = handInsJ ? json_array_get(handInsJ, p) : nullptr;
			if (surface_.handLoad[p] == pushforet::Surface::HL_OWN && json_is_string(hv))
				h.ins.read(json_string_value(hv));
			else if (h.stored)
				h.ins = surface_.sceneSound[p].ins;
		}
		surface_.engine.ins.restart();
		// (2026-11-05) FX 4/4 DYN: a patch of before has none (nothing sent, the knobs' laws).
		json_t* dynJ = json_object_get(root, "dyn");
		surface_.engine.dyn.read(json_is_string(dynJ) ? json_string_value(dynJ) : "");
		// The assignable jacks (absent: an older patch, nothing assigned).
		const core::ModTable& mt = pushforet::modTable();
		surface_.mod.a.clear();
		surface_.mod.learning = -1;
		if (json_t* modIn = json_object_get(root, "modIn"))
			for (int i = 0; i < core::kModIns && i < static_cast<int>(json_array_size(modIn)); i++) {
				json_t* m = json_array_get(modIn, i);
				json_t* key = json_object_get(m, "target");
				surface_.mod.setTargetKey(i, mt, json_is_string(key) ? json_string_value(key) : "");
				if (json_t* a = json_object_get(m, "amount"))
					params[MODAMT_PARAM + i].setValue(math::clamp(static_cast<float>(json_number_value(a)), -1.f, 1.f));
			}
		if (json_t* cvOut = json_object_get(root, "cvOut"))
			for (int o = 0; o < core::kCvOuts && o < static_cast<int>(json_array_size(cvOut)); o++) {
				json_t* key = json_object_get(json_array_get(cvOut, o), "source");
				surface_.mod.setSourceKey(o, mt, json_is_string(key) ? json_string_value(key) : "");
			}
		facade::modRoutesFromJson(root, surface_.mod, mt);  // (2026-11-05) absent: none
		// The LIVE page: a patch from before it = every encoder its own.
		facade::liveFromJson(json_object_get(root, "live"), surface_.liveSet, pushforet::liveTable());
		json_t* ed = json_object_get(root, "editor");
		surface_.editor.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		surface_.editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		surface_.editor.panelElement.store(ed ? math::clamp(static_cast<int>(json_integer_value(json_object_get(ed, "element"))), 0, foret::kTracks - 1) : 0);
		surface_.editor.lockStep.store(-1);
		json_t* allJ = json_object_get(root, "allTracks");  // (corrjeu)
		for (int k = 0; k < foret::Engine::AL_COUNT; k++) {
			json_t* v = json_object_get(allJ, pushforet::Surface::allName(k));
			const float x = json_is_number(v) ? static_cast<float>(json_number_value(v)) : 0.f;
			surface_.engine.all[k] = std::isfinite(x) ? math::clamp(x, -1.f, 1.f) : 0.f;
		}
		// AUTO STORE: a patch saved before it plays its scenes as it was saved
		// (absent = off).
		browseSound_ = json_is_true(json_object_get(root, "browseSound"));  // (ultime)
		surface_.mutRowCommon = json_is_true(json_object_get(root, "mutRowCommon"));  // (r1)
		json_t* trimJ = json_object_get(root, "sceneTrim");  // (r4)
		surface_.sceneLevel.read(json_is_string(trimJ) ? json_string_value(trimJ) : nullptr);
		json_t* autoJ = json_object_get(root, "autoStore");
		surface_.patchAutoStore(autoJ ? (json_is_true(autoJ) ? 1 : 0) : -1);
		// The chain of the scenes (2026-11-04): absent (a patch of before) = none.
		json_t* chainJ = json_object_get(root, "sceneChain");
		surface_.chain.fromText(json_is_string(chainJ) ? json_string_value(chainJ) : nullptr, core::kChainPassesMax);
		readKnobs();
		if (const char* level = json_string_value(json_object_get(root, "genLevel")))  // (corrlis) once all is read
			surface_.levelLoad(level);
	}
	// --- (2026-11-13, ultime, socle) the rack's GEN / MUTATE / ANCHOR: Session,
	// a scene held + New (core/Instrument.hpp). What New, Shift + New and
	// Delete + New do here: its dice, its moment, its Undo.
	bool rackGenHas() const override { return true; }
	// (2026-11-13, r1, socle) The rack's seed (0 = its own dice): the next dice
	// of GEN and MUTATE are drawn from it (genPress / mutateKind move them on).
	// (corrjeu) Duplicate + Clip: the rhythm of the track selected, in and out (foret/ForetClip.hpp).
	bool stepsHas() const override { return true; }
	core::StepTarget stepsTarget() const override { return pushforet::clipTarget(); }
	bool stepsCopy(core::StepClip& out, char* why, size_t whySize) override { return pushforet::clipCopy(surface_, out, why, whySize); }
	bool stepsPaste(const core::StepClip& in, char*, size_t) override {
		readKnobs();
		surface_.setContext(context());
		const bool done = pushforet::clipPaste(surface_, in);
		writeKnobs();
		return done;
	}
	// (souris) Copy, Paste, Double, Clear pattern, or the track alone (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN | core::PC_TRACK; }
	int patternTrack() const override { return surface_.shown.track.load(std::memory_order_relaxed); }
	void patternTrackName(int t, char* out, size_t size) const override {
		char name[9];
		surface_.shown.names(t, name);
		std::snprintf(out, size, "track %d %s", t + 1, name);
	}
	int patternCopied(bool track) const override {
		return track ? core::patternBoard<pushforet::TrackWhole>().steps() : core::patternBoard<foret::Pattern>().steps();
	}
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override {
		readKnobs();
		surface_.setContext(context());
		const int did = pushforet::patternDo(surface_, a, said, size);
		writeKnobs();
		return did;
	}
	bool beatHas() const override { return true; }
	bool stepsBeat(const core::StepClip (&in)[4], char* why, size_t whySize) override {
		readKnobs();
		surface_.setContext(context());
		const bool done = pushforet::beatPaste(surface_, in, why, whySize);
		writeKnobs();
		return done;
	}
	core::SeedSeen rackSeen_;  // (lot 25) a seed of before given back: the sounds and the length it gave then
	bool genInProgress() const override { return surface_.genWaiting || surface_.mutWaiting; }
	void rackGen(uint32_t seed, int style, float, const char*) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readKnobs();
		surface_.genSeedBack = rackSeen_.back(seed, id);
		if (seed)
			surface_.gen.seed = seed;
		surface_.setContext(context());
		// (lot 0812F, scenes) the target of the rack (ALL: FORET's own)
		surface_.genTgtAsk = rackTarget() == core::rackgen::T_NOTES ? foret::GT_NOTES : rackTarget() == core::rackgen::T_SOUND ? foret::GT_SOUND : -1;
		surface_.genPress(style, -1, seed != 0);  // (lot 0812C) the style of the rack, as FORET names it (-1 its own)
		surface_.genSeedBack = false;
		surface_.genTgtAsk = -1;
		writeKnobs();
		if (!surface_.genWaiting)  // (lot2012 retourD) all kept: idle; a GEN waiting: its entry is there
			rackIdleIfNoKeep(stamp);
	}
	// (lot 0812F, scenes) NOTES or SOUND alone; into a scene that does not play: the notes only.
	bool rackTargetCan(int t, bool into) const override { return !into || t != core::rackgen::T_SOUND; }
	// (lot 0812C, genrack) The style of the rack by FORET's names; the scene
	// held that does not play: its pattern written, not launched.
	int rackStyleCount() const override { return foret::kGenStyles; }
	const char* rackStyleName(int i) const override { return foret::kGenStyleNames[i]; }
	// (lot 1212 styles) LIBERTE: Shift + New held + encoder 8 (Instrument), used by each GEN of the kit's hits.
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { surface_.genLiberty = amount; }
	void newSpent() override { surface_.genArmed = false; }  // (ergo) LIBERTE turned, Shift let go: New fires nothing
	bool soundInitHas() const override { return true; }  // (ergo) INIT: Delete + Browse
#ifdef PUSHRACK_APP
	void appStartAgain() override {
		readKnobs();
		surface_.startAgain();
		writeKnobs();
	}
#endif
	void soundInit() override {
		readKnobs();
		surface_.soundInit();
		writeKnobs();
	}
	bool genPageShown() const override { return surface_.devPage == pushforet::DP_GEN; }  // (lot1512 surface) PAS:GEN
	bool libertyFree() const override { return surface_.gen.style == foret::GS_FREE; }  // (lot2012 retourD)
	bool rackIntoHas() const override { return true; }
#ifdef PUSHRACK_APP
	// (sons) the track shown, as its menu "Load a sample file" does
	bool takesSound() const override { return true; }
	int soundTrack() const { return math::clamp(surface_.shown.track.load(std::memory_order_relaxed), 0, foret::kTracks - 1); }
	std::string soundPlace() const override {
		char n[9];
		surface_.shown.names(soundTrack(), n);
		return string::f("track %d, %s", soundTrack() + 1, string::trim(n).c_str());
	}
	int soundPlaces() const override { return foret::kTracks; }
	void soundPlaceBy(int by) override {
		pushforet::PanelAsk q;
		q.track = static_cast<int8_t>(math::eucMod(soundTrack() + by, foret::kTracks));
		surface_.panelAsks.push(q);  // PK_SELECT
		surface_.editor.panelElement.store(q.track, std::memory_order_relaxed);
	}
	bool takeSound(const std::string& path, std::string& why) override { return sendFile(soundTrack(), path, why); }
	/// (1.7) SEND of ATELIER: its sixteen tracks, a WAV loaded on the one chosen.
	int sendPlaces() const override { return foret::kTracks; }
	void sendPlace(int i, core::SendPlace& p) const override {
		char n[9];
		surface_.shown.names(i, n);
		p.file(i, "TRACK", i + 1, "T");
		p.holds(string::trim(n).c_str());
	}
	bool sendFile(int place, const std::string& path, std::string& why) override {
		pushforet::PanelAsk q;
		q.kind = pushforet::PK_SAMPLE;
		q.track = static_cast<int8_t>(math::clamp(place, 0, foret::kTracks - 1));
		const int id = surface_.samples.loadFile(path);
		const foret::SampleEntry* e = surface_.samples.pool.at(id);
		if (!e || e->status != foret::SST_OK) {
			why = e && e->status == foret::SST_FULL ? "too many samples in this machine" : e && e->status == foret::SST_MISSING ? "the file is not there any more" : "this file cannot be read";
			return false;
		}
		q.a = static_cast<int16_t>(id);
		if (!surface_.panelAsks.push(q)) {
			why = "busy, again in a moment";
			return false;
		}
		return true;
	}
	ExampleHow exampleHow() const override { return EX_HERE; }  // (souris) its scene GEN writes the notes alone
	void exampleGo(int scene) override {
		if (surface_.gen.keep == 0xFF)
			return;  // every track kept: exampleGen() says so, nothing moves
		readKnobs();
		surface_.setContext(context());
		surface_.keep("an example");  // the state with the scene that plays
		if (running())
			surface_.launch(scene, currentTick());
		else
			surface_.selectPattern(scene);
		writeKnobs();
	}
	void exampleGen(uint32_t seed, int style) override {
		readKnobs();
		if (seed)
			surface_.gen.seed = seed;
		surface_.setContext(context());
		surface_.genExample(style);
		if (surface_.gen.keep == 0xFF)
			rackIdle();
		writeKnobs();
	}
#endif
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readKnobs();
		surface_.setContext(context());
		surface_.genSeedBack = rackSeen_.back(seed, id);
		surface_.rackGenInto(pattern, seed, style);
		surface_.genSeedBack = false;
		writeKnobs();
		rackIdleIfNoKeep(stamp);  // (lot2012 retourD) all kept: idle
	}
	void rackMutate(uint32_t seed, int, float, const char*) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readKnobs();
		if (seed)
			surface_.gen.mutateSeed = seed;
		surface_.setContext(context());
		surface_.mutatePress();
		writeKnobs();
		if (!surface_.mutWaiting)  // (lot2012 retourD) all kept, MUTATE 0 %: idle; one waiting: Undo cancels it
			rackIdleIfNoKeep(stamp);
	}
	void rackAnchor(const char*) override {
		const uint32_t stamp = undoStamp();  // (lot2012 retourD)
		readKnobs();
		surface_.setContext(context());
		surface_.anchorBack();
		writeKnobs();
		// (lot2012 retourD) No variation, at the anchor already, or only a wait cancelled
		// (the next Undo would take back a gesture of the hand's): idle.
		rackIdleIfNoKeep(stamp);
	}
	// (2026-11-13, r1, socle) A rack macro learnt before 13/11 on a track's
	// VOICE keeps the range of then, 0..105 (SAMPLE; core/RackMacro.hpp MK_OLD_RANGE).
	float macroOldMax(int param) const override {
		return foret::paramKind(param - TRACK_PARAM) == foret::TP_VOICE ? 105.f : -1.f;
	}

	// --- (2026-11-14, r2, socle) the common sources of the routes (core/ModIn.hpp
	// ModSources: what starts ENV, VEL and RND NOTE) and the names of the sub-pages
	// while a tab is held (Instrument::subPageNames). Added by the socle at the end.
	int modTrigSeen_ = 0;
	/// (corr flux F16, T52) The hits of the track MOD:ENV names (the KICK by
	/// default), at their velocity: the track selected no longer moves VEL / ENV.
	uint32_t modVelSeen_ = 0;
	/// (corr2 rythme, R1) Core's musical mute: FORET starts no hit while notesOff
	/// (foret::Engine::notesOff); what rings rings on, its own echo and reverb too.
	bool notesOffHonored() const override { return true; }
	/// (corr2 rythme, R3, contract 2) The dry cuts Core may ask (any thread): the
	/// machine's (its echo and reverb returns closed in 5 ms and emptied, the tails
	/// choked: nothing old comes back at the unmute) and a track's (muted at once,
	/// 5 ms, its sends with it: they are after its level). Taken by processAudio.
	/// (corr2 fusion) Overrides of Instrument's (console lot).
	static constexpr int kDryAll = 1 << 16;
	std::atomic<int> dryAsk_{0};
	bool dryCutAll() override {
		dryAsk_.fetch_or(kDryAll, std::memory_order_acq_rel);
		return true;
	}
	bool dryCutTrack(int track) override {
		if (track < 0 || track >= foret::kTracks)
			return false;
		dryAsk_.fetch_or(1 << track, std::memory_order_acq_rel);
		return true;
	}
	bool modNoteNow(float& vel) override {
		surface_.mod.src.velChoices = foret::kTracks;
		const uint32_t h = surface_.modVelHits;
		bool hit = h != modVelSeen_;
		modVelSeen_ = h;
		if (hit)
			vel = surface_.modVelVel;
		return hit;
	}
	/// (corr2 flux F2, G28) NOTE: the TUNE of the track VEL follows, volts.
	bool modNotePitch(float& volts) override {
		volts = surface_.modVelPitch;
		return true;
	}
	const char* subPageNames(int tab) const override {
		switch (tab) {
			case core::TAB_AMPLI: return "AMPENV|FLTPIT|FOLD";  // (lot 7)
			case core::TAB_FX: return "FX|TRKINS|INS 2|DYN|OWN EC|OWN RV|RV/EC/DK";  // (fx2) FORET's own echo and reverb, in FX ("5 OWN EC": 8 characters)
			case core::TAB_MOD: return "LFO|PRESS|CV IN|CV OUT";
			case core::TAB_PAS: return "SEQ|GEN|EUCLID|STEP";
			case core::TAB_MACHINE: return "MAIN|MST IN|MSTIN2|SCALE";  // (fx2) ECHRVB, ECH+RV went to FX
			default: return nullptr;
		}
	}
};

static_assert(static_cast<int>(Foret::MODAMT_PARAM) == static_cast<int>(foret::kParams), "the module's params are the table of machines/foret/Params.hpp, then the MOD amounts");
static_assert(static_cast<int>(Foret::NUM_PARAMS) == static_cast<int>(foret::kParams) + core::kModIns, "the MOD amounts at the end");
static_assert(static_cast<int>(Foret::FX_PARAM) == static_cast<int>(foret::kFxBase), "step 2 comes after P_COUNT");
static_assert(static_cast<int>(Foret::MACHINE_PARAM) == static_cast<int>(foret::kMachineFirst), "the machine's block after the tracks'");
static_assert(static_cast<int>(Foret::MASTER_PARAM) == static_cast<int>(foret::P_MASTER), "the module's params are the table of machines/foret/Params.hpp");
static_assert(Foret::MODAMT_PARAM == pushforet::device::kRackParams, "the Device pages count the params of the module (the MOD amounts are CV IN's)");

#include "../facades/ForetFacade.hpp"

Model* modelForet = createModel<Foret, ForetWidget>("Foret");
