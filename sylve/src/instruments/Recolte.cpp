// Push RECOLTE — the live audio looper designed for the Push.
//
// The Rack side only: params, jacks, the sources without a cable, the WAV
// files (next to the patch, and in the bank), the patch JSON and the panel.
// Every musical decision is in machines/recolte/ (Rack-free, tested): the
// engine (RecolteEngine.hpp) and the Push surface (PushRecolte.hpp).
//
// The params are the table of RecolteEngine.hpp, in its order (8 per track,
// then 8 for the machine). They and the surface's knobs are kept in step both
// ways, as BRUME does: a turn on the Push writes the param, a param moved by
// the mouse, an automation lane or a MIDI map moves the knob.
//
// THREADS. The disk is the UI thread's: a take read from a file is put in a
// vector of the engine's buffer size there, handed over through an atomic
// pointer, swapped in on the audio thread (O(1)), and the old buffer comes
// back to the UI thread to be freed (Grain's way).
//
// TRACK 1-8 (2026-10-27): a track whose own output is cabled leaves the mix
// (OUT L/R, what Push Core hears and sends to its space), as FORET's tracks.
// THE LIVE BATCH (2026-11-05): the LIVE page (the eight encoders of Note, for
// Push Core's console and the panel: "live" in the patch), the editor of the
// panel ("editor" in the patch), Session's ENERGY (RACK NRG), Select + scene
// from Session (reloadStoredScene). Three params more at the end (RACK NRG,
// KEEP x 8, START x 8): an old patch has them at their defaults.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/MasterInsert.hpp"
#include "../core/Sidechain.hpp"  // (lot1512 liste) RECOLTE's DUCK under FORET's kick
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"  // (2026-11-05) the routes of MOD in the patch
#include "../machines/recolte/PushRecolte.hpp"
#include "../machines/recolte/RecoltePattern.hpp"
#include "../machines/recolte/RecolteWav.hpp"
#include "../machines/recolte/Sources.hpp"
#include "../machines/recolte/Trash.hpp"  // (r1, M2)
#include "../machines/foret/Samples.hpp"  // (2026-11-13, ultime) FORET's library of files, for Shift + Browse (read only)

#include <atomic>
#include <memory>

using namespace push;

struct Recolte : Instrument {
	// (r1) The MOD jacks, their amounts and CV OUT 1-2, after everything of before.
	// (v1 coherence) The params added after volume2 (SEND C / SEND D of the tracks)
	// come after the MOD amounts: an old patch's ids do not move.
	core::DuckReport duckReport_;  // (lot22) "+M" in Core
	enum ParamId {
		ENUMS(PANEL_PARAM, recolte::kParamCountOld),
		ENUMS(MODAMT_PARAM, core::kModIns),
		ENUMS(PANEL2_PARAM, recolte::kParamCount - recolte::kParamCountOld),
		NUM_PARAMS
	};
	/// The Rack param of RECOLTE's control `i`.
	static int rackParam(int i) { return i < recolte::kParamCountOld ? PANEL_PARAM + i : PANEL2_PARAM + (i - recolte::kParamCountOld); }
	enum InputId { IN_L_INPUT, IN_R_INPUT, ENUMS(MOD_INPUT, core::kModIns), NUM_INPUTS };
	enum OutputId { OUT_L_OUTPUT, OUT_R_OUTPUT, ENUMS(TRACK_OUTPUT, recolte::kTracks), ENUMS(CVOUT_OUTPUT, core::kCvOuts), NUM_OUTPUTS };
	float syncedAmt_[core::kModIns] = {};
	enum LightId { NUM_LIGHTS };

	std::unique_ptr<pushrecolte::Surface> surface_;
	float synced_[recolte::kParamCount] = {};
	float duckRelAt_ = -1.f, duckSrAt_ = 0.f, duckCoef_ = 0.f;  // (lot1512 liste) the DUCK's release, cached
	int panelCountdown_ = 0;
	int editorCountdown_ = 0;  // (2026-11-05) the editor of the panel, 30 times a second
	int namesScan_ = 0;
	// The machine of a slot (a track's source), looked up four times a second.
	core::Registry::Ref srcRef_ = 0;
	int srcSlot_ = -1;
	int srcScan_ = 0;
	// A take read on the UI thread, waiting for the audio thread.
	struct Incoming {
		std::vector<int16_t> data;
		int frames = 0;
		float rate = 48000.f;
		float peak = 0.f;     // (2026-11-13, ultime) a file chosen by hand: its peak (0..1) and its name
		char name[40] = {};
		recolte::TempoGuess guess;  // (2026-12-11, long WAV) its tempo, found here (UI thread)
	};
	std::atomic<Incoming*> pending_[recolte::kTracks];
	// (lot 1212 jointures) SETS with RECOLTE: the loops of a set read before its
	// landing (UI thread's), handed over by setTakesCommit(); a track the set
	// left empty is cleared by the audio thread (clearAsk_).
	Incoming* staged_[recolte::kTracks] = {};
	bool stagedOn_ = false;
	std::atomic<uint32_t> clearAsk_{0};
	// (2026-11-13, ultime) A WAV file chosen by hand (the menu, Shift + Browse) for a track.
	std::atomic<Incoming*> fileIn_[recolte::kTracks];
	// (2026-11-13, ultime, D.4) What the audio thread gives back goes into one
	// queue the UI empties (collectTrash): never a delete on the audio thread;
	// a load waits while the queue is nearly full (the UI not drawing).
	// (r1, M2) A queue then a fixed spare row (recolte/Trash.hpp): no delete
	// on the audio thread, the queue full included. The loads wait while fewer
	// than 24 places are left (16 at most a pass, 8 for a bank entry).
	recolte::Trash<Incoming, 64, 24> trash_;
	static constexpr int kTrashRoom = 48;
	void toTrash(Incoming* in) { trash_.give(in); }
	// (2026-11-13, ultime, D.5) The take of each track last written next to
	// the patch (its gen, the folder): an autosave no longer writes again the
	// loops that did not change.
	uint32_t savedGen_[recolte::kTracks] = {};
	std::string savedDir_;
	// The bank: the takes of a USER entry (read by userDecode, swapped in by userApply).
	Incoming* userTakes_[recolte::kTracks] = {};
	bool userHas_[recolte::kTracks] = {};

	Recolte() {
		// (2026-11-05) wave 3: the slices copied for FORET (core/SliceShelf.hpp):
		// their buffer (UI thread, once) and their folder.
		core::SliceShelf::get().reserve();
		if (core::SliceShelf::get().dir.empty())
			core::SliceShelf::get().dir = asset::user("PushRack/Slices");
		// (v10 console) the buffers made as the tracks take loops (119 MB for an empty
		// RECOLTE before): the widget keeps a spare ready (serviceBuffers()).
		surface_ = std::make_unique<pushrecolte::Surface>(recolte::kDefaultFrames, true);
		surface_->engine.prepareHistory(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f);
		surface_->engine.velVol = core::velvol::kFreshBass;  // (lot 29) a fresh RECOLTE: Vel>Vol 35 %; a patch says its own (absent: 0)
		surface_->engine.serviceBuffers();
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		for (int i = 0; i < recolte::kParamCount; i++) {
			const recolte::ParamDef& d = recolte::param(i);
			int tr = recolte::trackOf(i);  // (2026-11-05) KEEP, START: a track's too
			std::string name = tr >= 0 ? string::f("Track %d %s", tr + 1, d.name) : std::string(d.name);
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
				configSwitch(rackParam(i), d.min, d.max, d.def, name, labels);
			}
			else if (d.stepped)
				configParam(rackParam(i), d.min, d.max, d.def, name)->snapEnabled = true;
			else if (d.kind == core::DEV_PERCENT)
				configParam(rackParam(i), d.min, d.max, d.def, name, " %", 0.f, 100.f);
			else
				configParam(rackParam(i), d.min, d.max, d.def, name);
			params[rackParam(i)].setValue(surface_->engine.knob[i]);
			synced_[i] = surface_->engine.knob[i];
		}
		configInput(IN_L_INPUT, "In left");
		inputInfos[IN_L_INPUT]->description = "What a track captures when its source is “jacks” (nothing on the right: the left serves both sides). Accent "
		"on the Push = hear it.";
		configInput(IN_R_INPUT, "In right");
		configOutput(OUT_L_OUTPUT, "Left");
		outputInfos[OUT_L_OUTPUT]->description = "The eight tracks. Nothing connected here nor on the right: Push Core hears it without a cable.";
		configOutput(OUT_R_OUTPUT, "Right");
		for (int t = 0; t < recolte::kTracks; t++) {
			configOutput(TRACK_OUTPUT + t, string::f("Track %d (stereo, 2 channels; the track leaves the mix when cabled)", t + 1));
			outputInfos[TRACK_OUTPUT + t]->description = "The track alone, after its filter, level and pan. Connected, the track leaves the mix (OUT L/R, what Push "
			"Core hears and sends to its space).";
		}
		for (int t = 0; t < recolte::kTracks; t++) {
			pending_[t].store(nullptr);
			fileIn_[t].store(nullptr);
		}
		// (r1) The assignable jacks, as the other machines (core/ModIn.hpp).
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), " %", 0.f, 100.f);
			configInput(MOD_INPUT + i, string::f("MOD %d: adds to the setting chosen (right click, or MOD:CV IN on the Push)", i + 1));
			surface_->mod.a.amount[i] = syncedAmt_[i] = core::kModAmountDefault;
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click, or MOD:CV OUT on the Push)", o + 1));
	}
	~Recolte() override {
		for (int t = 0; t < recolte::kTracks; t++) {
			delete pending_[t].exchange(nullptr);
			delete fileIn_[t].exchange(nullptr);
			delete userTakes_[t];
			delete staged_[t];
		}
		collectTrash();
	}

	// --- identity --------------------------------------------------------------------
	const char* pushName() const override { return "RECOLTE"; }
	PushColor pushColor() const override { return PushColor::Lime; }
	ButtonColor slotColor() const override { return ButtonColor::Green; }

	// --- the grammar -------------------------------------------------------------------
	core::ChainLink* chainLinks(int& n) override {  // (reanalyse 4, manques) "?" chains
		n = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return surface_->sceneChain.link;
	}
	int chainAnyDue(int& scenes) override {  // (lot 0812C, gestes, E8) its "?" LED
		scenes = static_cast<int>(sizeof(surface_->sceneChain.link) / sizeof(surface_->sceneChain.link[0]));
		return core::chainAnyDue(surface_->sceneChain);
	}
#ifdef PUSHRACK_APP
	// (sons) the track chosen, as its menu "Load a WAV into a track" does
	bool takesSound() const override { return true; }
	int soundTrack() const { return math::clamp(static_cast<int>(surface_->front().selected), 0, recolte::kTracks - 1); }
	std::string soundPlace() const override { return string::f("track %d%s", soundTrack() + 1, surface_->front().empty[soundTrack()] ? ", empty" : ""); }
	int soundPlaces() const override { return recolte::kTracks; }
	void soundPlaceBy(int by) override {
		pushrecolte::MouseCmd c;
		c.track = static_cast<int8_t>(math::eucMod(soundTrack() + by, recolte::kTracks));
		surface_->mouse.push(c);  // SELECT
		surface_->editor.panelElement.store(c.track, std::memory_order_relaxed);
	}
	bool takeSound(const std::string& path, std::string& why) override { return sendFile(soundTrack(), path, why); }
	/// (1.7) SEND of ATELIER: its tracks, a WAV that loops on the one chosen.
	int sendPlaces() const override { return recolte::kTracks; }
	void sendPlace(int i, core::SendPlace& p) const override {
		p.file(i, "TRACK", i + 1, "T");
		p.holds(surface_->front().empty[i] ? "" : "a loop");
	}
	bool sendFile(int place, const std::string& path, std::string& why) override {
		if (loadFileInto(place, path))
			return true;
		why = "this file cannot be read, or it is too long";
		return false;
	}
	int appTarget(const core::ModTarget& t) const override {
		int tr, n, fx, k;
		if (t.ref >= 0 && t.ref < recolte::kParamCount)
			return rackParam(t.ref);
		return pushrecolte::isGrRef(t.ref) || surface_->insModParts(t.ref, tr, n, fx, k) ? pushrecolte::Surface::kAutoVirtual + t.ref : -1;
	}
#endif
	int autoTarget(int encoder) const override {
		// (r2) The inserts' main settings and the GRAINS record too, on a lane
		// past every Rack param (as BRUME); the rest as before.
		int id = surface_->autoLane(encoder);
		if (pushrecolte::Surface::autoIsVirtual(id))
			return id;
		return id >= 0 ? rackParam(id) : -1;
	}
	float autoRead(int target) const override {
		if (pushrecolte::Surface::autoIsVirtual(target))
			return surface_->autoReadVirtual(target);
		return Instrument::autoRead(target);
	}
	void autoWrite(int target, float value) override {
		if (pushrecolte::Surface::autoIsVirtual(target))
			surface_->autoWriteVirtual(target, value);
		else
			Instrument::autoWrite(target, value);
	}
	float autoDefault(int target) const override {
		if (pushrecolte::Surface::autoIsVirtual(target))
			return surface_->autoDefaultVirtual(target);
		return Instrument::autoDefault(target);
	}
	void autoName(int target, char* out, size_t size) const override {
		if (pushrecolte::Surface::autoIsVirtual(target))
			surface_->autoNameVirtual(target, out, size);
		else
			Instrument::autoName(target, out, size);
	}
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	bool fixedLengthOwn() const override { return true; }  // (lot 0812C, gestes) its takes read Fixed Length
	const char* rateAbsent() const override { return "a loop plays on Core's bars: its length is LEN (Clip)"; }
	uint32_t undoStamp() const override { return surface_->undo.serial; }
	bool surfaceLegend(bool shiftLayer) const override {
		(void) shiftLayer;
		return true;
	}
	// The eight scenes, for the Session page and the scenes of the rack.
#ifdef PUSHRACK_APP
	bool appEmptyPlays() const override { return false; }
	void appSceneBlank(int scene) override { surface_->blankScene(scene); }
#endif
	int patternCount() const override { return recolte::kScenes; }
	int currentPattern() const override { return surface_->current; }
	int queuedPattern() const override { return surface_->queued; }
	int chainBarsLeft() const override { return surface_->chainBarsLeft(); }  // (corrjeu) LAST
	uint32_t usedPatterns() const override { return surface_->usedMask(); }
	void selectPattern(int pattern) override { surface_->askScene(pattern, false); }
	void launchPattern(int pattern) override { surface_->launch(pattern); }
	// (r2, J6) The rack FILL (Session, Accent held) = RECOLTE's own FILL (Shift + Accent).
	void onRackFill(bool on) override { surface_->rackFill(on); }
	// (r2) The rack crossfader (core/RackXfade.hpp): the tracks of its scene in B fade in, the others out.
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override { surface_->rackXfade(pattern, x); }
	void onRackXfadeEnd(int how) override { surface_->rackXfadeEnd(how); }
	// (r2) The rack's GEN / MUTATE / ANCHOR (Session, a scene held + New):
	// RECOLTE was "without". SL GEN of the loops that play, on the bar.
	bool libertyHas() const override { return true; }
	void libertySet(float amount) override { surface_->genLiberty = amount; }
	bool rackGenHas() const override { return true; }
	bool genInProgress() const override { return surface_->slicePending(); }
	void rackGen(uint32_t seed, int style, float, const char*) override {
		const RackWas w = rackWas();
		surface_->rackGen(seed, style);
		rackIdleUnless(w);
	}
	/// (lot2012 retourD) What a rack gesture leaves to its Undo: an entry kept, or a
	/// wait for the bar it asked (Undo cancels it). Neither (no loop plays, every loop
	/// intact, only waits cancelled): idle, the rack's Undo leaves RECOLTE's own Undo.
	struct RackWas {
		uint32_t stamp;
		int8_t pend[recolte::kTracks];
	};
	RackWas rackWas() const {
		RackWas w;
		w.stamp = undoStamp();
		for (int t = 0; t < recolte::kTracks; t++)
			w.pend[t] = surface_->slicePend[t];
		return w;
	}
	void rackIdleUnless(const RackWas& w) {
		for (int t = 0; t < recolte::kTracks; t++)
			if (surface_->slicePend[t] && surface_->slicePend[t] != w.pend[t])
				return;
		rackIdleIfNoKeep(w.stamp);
	}
	// (lot2012 recolte2) Its styles are the rack's genres, by number: the steps' GEN in that genre.
	int rackStyleCount() const override { return core::rackgen::kGenres; }
	const char* rackStyleName(int i) const override { return core::rackgen::genreName(i); }
	int rackStyleFor(int genre) const override { return genre >= 0 && genre < core::rackgen::kGenres ? genre : -1; }
	// (lot 0812G recolte2) The scene held that does not play: the steps' GEN
	// written into its lanes, not launched (what plays goes on as it is).
	bool rackIntoHas() const override { return true; }
	void rackGenInto(int pattern, uint32_t seed, int style) override {
		const RackWas w = rackWas();
		surface_->genInto(pattern, seed, style);
		rackIdleUnless(w);
	}
	void rackMutate(uint32_t seed, int, float, const char*) override {
		const RackWas w = rackWas();
		surface_->rackMutate(seed);
		rackIdleUnless(w);
	}
	void rackAnchor(const char*) override {
		const RackWas w = rackWas();
		surface_->rackAnchor();
		rackIdleUnless(w);
	}
	// Device: the tabs of the charter, drawn by the surface for the selected track.
	int ownDevicePages() const override { return 1 + surface_->tabs.total(); }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override {
		surface_->devicePage(page);
		// (ultime v2) Add Effect on FX 4/4 SEND/DUCK: Push Core opens the insert of RECOLTE's channel.
		if (surface_->channelInsertWant) {
			askChannelInsert(surface_->channelInsertWant == 2 ? 1 : 0);
			surface_->channelInsertWant = 0;
		}
	}
	const core::TabSet* deviceTabs() const override { return &surface_->tabs; }
	/// (dekel vue) FX 4/4 REVERB/ECHO up: Device = CORE FX (core/SharedFxPage.hpp).
	int sendDuckPage() const override { return surface_->tabs.page(core::TAB_FX, pushrecolte::kFxSendDuck); }
	// Browse: the eight scenes (User in Browse = the bank).
	int browseCount() const override { return surface_->browseCount(); }
	int browseCurrent() const override { return surface_->browseCurrent(); }
	const char* browseWhat() const override { return "SCENE"; }
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const override {
		surface_->browseItem(index, id, idSize, name, nameSize);
	}
	void browseLoad(int index) override { surface_->browseLoad(index); }

	// --- (2026-11-13, ultime) Shift + Browse: THE FILES (FORET's library) -------------
	// As on FORET, Shift + Browse opens a browser of the machine's own: the WAV
	// files of FORET's library (Documents\PushRack\Samples, <Rack user
	// folder>\PushRack\Samples, the slices of PushRack\Slices, Ableton's Core
	// Library: foret::SampleLibrary, read from disk on the UI thread the first
	// time). While it is up: encoder 1 = the file, encoder 2 = the family, a
	// button of the row above the pads = that file into that track (by the
	// spare: Undo brings the loop back), Browse = closed. The pads, the other
	// encoders and the rest play on.
	struct FileAsk {
		int8_t track = 0;
		int32_t index = 0;
	};
	SpscQueue<FileAsk, 16> fileAsks_;
	std::atomic<bool> filesWanted_{false};
	std::unique_ptr<foret::SampleLibrary> filesLib_;           // UI: the list shown (base + ATELIER's renders)
	std::atomic<const foret::SampleLibrary*> files_{nullptr};  // the audio thread reads it (a stored list is never changed)
	// (lot2012 restes2) The roots are read once (filesBase_); at each opening a new
	// list = ATELIER's renders (newest first) + a copy of the base; the list it
	// replaces is freed 5 s later (the audio thread may still read it).
	std::unique_ptr<foret::SampleLibrary> filesBase_;
	std::vector<std::pair<double, std::unique_ptr<foret::SampleLibrary>>> filesRetired_;
	bool filesOpen_ = false, filesUpTaken_ = false;
	int fileAt_ = 0, fileTurn_[2] = {};
	// (sons2, breaks) The list of the browser: THE BREAKS first (Ableton's drum
	// loops, his folders of breaks or loops: SampleLibrary::breaks), then the
	// files of the families. A break loads with its bars from the BPM of its
	// name and PITCH stretch: it plays on Core's tempo at once.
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
			if (e.down)
				filesOpen_ = false;
			return true;
		}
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
			if (i == 0)
				fileAt_ = std::max(0, std::min(all - 1, fileAt_ + moves));
			else {
				// The first file of the family after (before) this one's; (sons2,
				// breaks) the breaks are the family before the first.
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
			return true;
		}
		if (e.type == T::EncoderTouch && static_cast<int>(e.encoder) < 2)
			return true;
		if (e.type == T::LowerButton) {
			if (e.down && L && fileAt_ >= 0 && fileAt_ < fileCount(L)) {
				FileAsk a;
				a.track = static_cast<int8_t>(e.index);
				a.index = fileAt_;
				if (fileAsks_.push(a))
					flash("LOAD T%d: %.18s...", e.index + 1, fileOf(L, fileAt_).stem.c_str());
			}
			return true;
		}
		// Note, Clip, Track, Device: the browser closes, the button does its job.
		if (e.type == T::Button && e.down &&
		    (e.button == push::Button::Note || e.button == push::Button::Clip || e.button == push::Button::Track || e.button == push::Button::Device))
			filesOpen_ = false;
		return false;
	}
	/// UI thread (the panel's step): the library read the first time it is
	/// wanted; (lot2012 restes2) ATELIER's renders read again at each opening;
	/// the files asked, read and handed to the audio thread.
	void serviceFiles() {
		const bool wanted = filesWanted_.exchange(false, std::memory_order_acq_rel);
		if (wanted && !filesBase_) {
			try {
				std::vector<foret::SampleRoot> roots;
				std::string mine = foret::sampleUserRoot();
				if (!mine.empty())
					roots.push_back({mine, false});
				roots.push_back({asset::user("PushRack/Samples"), false});
				roots.push_back({asset::plugin(pluginInstance, "res/samples"), false});  // (v3) the bank shipped with the plugin
				if (!core::SliceShelf::get().dir.empty())
					roots.push_back({core::SliceShelf::get().dir, false});
				std::string abl = foret::sampleAbletonRoot();
				if (!abl.empty())
					roots.push_back({abl, true});
				auto L = std::make_unique<foret::SampleLibrary>();
				L->build(roots);
				filesBase_ = std::move(L);
			}
			catch (...) {
			}
		}
		if (wanted && filesBase_) {
			try {
				auto L = std::make_unique<foret::SampleLibrary>(*filesBase_);
				std::vector<foret::SampleFile> a = foret::sampleNewestFirst(asset::user(foret::kAtelierFolder), foret::SRC_ATELIER);
				L->breaks.insert(L->breaks.begin(), a.begin(), a.end());
				if (filesLib_)
					filesRetired_.emplace_back(system::getTime(), std::move(filesLib_));
				filesLib_ = std::move(L);
				files_.store(filesLib_.get(), std::memory_order_release);
			}
			catch (...) {
			}
		}
		while (!filesRetired_.empty() && system::getTime() - filesRetired_.front().first > 5.0)
			filesRetired_.erase(filesRetired_.begin());
		FileAsk a;
		while (fileAsks_.pop(a)) {
			const foret::SampleLibrary* L = files_.load(std::memory_order_acquire);
			if (L && a.index >= 0 && a.index < fileCount(L))
				loadFileInto(a.track, fileOf(L, a.index).path);
		}
	}
	/// The browser on the display (over what the surface drew).
	void renderFiles(core::Canvas& c) const {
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
		bool isBreak = at < static_cast<int>(L->breaks.size());  // (sons2, breaks)
		const char* fam = f.source == foret::SRC_ATELIER ? "ATELIER" : isBreak ? "BREAK" : f.group >= 0 && f.group < foret::kSoundFamilies ? foret::kSoundFamilyName[f.group] : "";
		std::snprintf(b, sizeof(b), "FILE %d/%d %s", at + 1, fileCount(L), fam);
		c.setBlock(0, 2, b);
		std::snprintf(b, sizeof(b), "%.17s", f.stem.c_str());
		c.setBlock(0, 3, b);
		c.setColumn(1, 0, "File");
		c.setColumn(2, 0, f.a);
		c.setColumn(1, 1, "Family");
		c.setColumn(2, 1, fam);
		for (int t = 0; t < recolte::kTracks; t++) {
			std::snprintf(b, sizeof(b), "> T%d", t + 1);
			c.setBottomColumn(t, b);
		}
	}

	void onFocusChanged(bool focused) override {
		if (!focused) {
			surface_->releaseAll();
			filesOpen_ = false;  // (2026-11-13, ultime)
		}
	}
	void onPushEvent(const PushEvent& e) override {
		const unsigned undoWas = surface_->undo.serial;
		surface_->onEvent(e);
		if (e.type == push::PushEvent::Type::Encoder)  // at its end: no empty entry
			surface_->undo.dropIdle(undoWas, [this](auto& s) { surface_->capture(s); });
		writePanel();
	}
	void onTick(int64_t tick) override {
		surface_->engine.straight = transport().beatTicks.load(std::memory_order_relaxed);
		surface_->onTick(tick);
	}
	void onTransportReset() override { surface_->engine.onTransportReset(); }
	void onPanic() override {  // (lot 0812F finitions) the tracks' inserts emptied
		for (core::Insert& ti : surface_->engine.trackIns)
			ti.flush();
	}
	// (2026-11-05) Session's ENERGY: RACK NRG decides (off by default).
	void onRackEnergy(float offset) override { surface_->rackEnergy(offset); }
	// Session's Select + scene: RECOLTE has no AUTO STORE, the scene as stored.
	bool reloadStoredScene(int scene) override { return surface_->reloadScene(scene); }
	// (lot 0812) Duplicate + a rack scene on the Session page: a real copy.
	bool rackCopyHas() const override { return true; }
	void rackCopyScene(int scene) override { surface_->copyScene(scene); }
	bool rackCopyFromHas() const override { return true; }  // (lot 0812F finitions)
	void rackCopySceneFrom(int from, int to) override { surface_->copySceneFrom(from, to); }
	void rackClearScene(int scene) override { surface_->clearScene(scene); }
	// (souris) Copy, Paste, Clear pattern, or the steps of the track alone (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN | core::PC_TRACK; }
	int patternTrack() const override { return surface_->engine.selected; }
	void patternTrackName(int t, char* out, size_t size) const override { std::snprintf(out, size, "track %d", t + 1); }
	int patternCopied(bool track) const override {
		return track ? core::patternBoard<pushrecolte::TrackWhole>().steps() : core::patternBoard<pushrecolte::PatternWhole>().steps();
	}
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override {
		readPanel();
		const int did = pushrecolte::patternDo(*surface_, a, said, size);
		writePanel();
		return did;
	}
	// The LIVE page (core/Live.hpp): the eight encoders of Note, for Push
	// Core's console and the panel.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }  // (2026-11-05) MOD by gesture
	// (corrmod) what moves a setting is said under the finger
	const core::ModTable* refTable() const override { return &pushrecolte::modTable(); }
	int modRefUnder(int encoder) const override { return surface_->modRefUnder(encoder); }
	void liveTurn(int slot, int delta, bool fine) override {
		surface_->liveEncoder(slot, delta, fine);
		writePanel();
	}
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override {
		return surface_->liveColumn(slot, name, ns, value, vs);
	}

	// --- the bank (User): the eight loops as WAV files next to the entry --------------------
	// <Rack user folder>/PushRack/user/Recolte/USER nn.json names its takes,
	// written in the wav/ folder beside it (the disk is the UI thread's).
	const char* userFolder() const override { return "Recolte"; }
	void userCapture() override { surface_->userCapture(); }
	json_t* userEncode() override {
		std::string dir = asset::user("PushRack/user/Recolte");
		std::string wavDir = system::join(dir, "wav");
		system::createDirectories(wavDir);
		long long stamp = static_cast<long long>(system::getUnixTime() * 1000.0);
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Recolte"));
		json_object_set_new(rootJ, "snap", json_string(pushrecolte::Surface::snapText(surface_->userSnap).c_str()));
		json_t* files = json_array();
		std::vector<int16_t> buf;
		for (int t = 0; t < recolte::kTracks; t++) {
			recolte::Take k;
			std::string name;
			if (surface_->engine.copyOut(t, buf, k)) {
				name = string::f("%lld-T%d.wav", stamp, t + 1);
				if (!recolte::Wav::write(system::join(wavDir, name), buf.data(), k.frames, k.recRate))
					name.clear();
			}
			json_array_append_new(files, json_string(name.c_str()));
		}
		json_object_set_new(rootJ, "wav", files);
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* machine = json_object_get(rootJ, "machine");
		json_t* snap = json_object_get(rootJ, "snap");
		json_t* files = json_object_get(rootJ, "wav");
		if (!machine || std::string(json_string_value(machine) ? json_string_value(machine) : "") != "Recolte" || !snap)
			return false;
		if (!pushrecolte::Surface::snapFromText(json_string_value(snap), surface_->userIn))
			return false;
		std::string wavDir = system::join(asset::user("PushRack/user/Recolte"), "wav");
		for (int t = 0; t < recolte::kTracks; t++) {
			delete userTakes_[t];
			userTakes_[t] = nullptr;
			userHas_[t] = false;
			const char* name = files ? json_string_value(json_array_get(files, t)) : nullptr;
			if (!name || !name[0])
				continue;
			auto* in = new Incoming;
			// (2026-12-11, long WAV) a take of a long file: its own size (no pad: its length stays)
			if (recolte::Wav::read(system::join(wavDir, name), kReadFrames, in->data, in->frames, in->rate, surface_->engine.cap, 0.f, nullptr)) {
				userTakes_[t] = in;
				userHas_[t] = true;
			}
			else
				delete in;
		}
		return true;
	}
	/// Audio thread: the takes swapped in (the old buffers go to the UI thread), then the rest.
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
		pushrecolte::Surface& s = *surface_;
		// (r1, M2) The room checked first, as the loads do: each loop swapped in
		// gives a buffer back. Not enough (the UI stopped for long): the entry's
		// settings come, the loops playing stay, the display says so.
		int need = 0;
		for (int t = 0; t < recolte::kTracks; t++)
			need += userHas_[t] && userTakes_[t] ? 1 : 0;
		if (need > trash_.room()) {
			s.userApply();
			writePanel();
			s.guide.say("USER: UI busy, load it again");
			return;
		}
		s.keep("bank loops loaded", 0);
		for (int t = 0; t < recolte::kTracks; t++) {
			Incoming* in = userTakes_[t];
			if (userHas_[t] && in) {
				s.engine.load(t, in->data, in->frames, in->rate, s.userIn.recBars[t], s.userIn.bars[t], true);  // the loops there: Undo
				userTakes_[t] = nullptr;
				toTrash(in);  // (2026-11-13, ultime, D.4) the UI frees it
			}
			else
				s.engine.clear(t, true);
			userHas_[t] = false;
		}
		s.userApply();
		writePanel();
	}

	// --- the panel, both ways --------------------------------------------------------------
	void readPanel() {
		pushrecolte::Surface& s = *surface_;
		for (int i = 0; i < core::kModIns; i++) {  // (r1) the amounts of the jacks
			float p = params[MODAMT_PARAM + i].getValue();
			if (p != syncedAmt_[i])
				s.mod.a.amount[i] = syncedAmt_[i] = p;
		}
		for (int i = 0; i < recolte::kParamCount; i++) {
			float p = params[rackParam(i)].getValue();
			if (p != synced_[i]) {
				s.engine.knob[i] = p;
				synced_[i] = p;
				s.changed(i);
			}
		}
	}
	void writePanel() {
		pushrecolte::Surface& s = *surface_;
		for (int i = 0; i < core::kModIns; i++)  // (r1)
			if (s.mod.a.amount[i] != syncedAmt_[i]) {
				params[MODAMT_PARAM + i].setValue(s.mod.a.amount[i]);
				syncedAmt_[i] = s.mod.a.amount[i];
			}
		for (int i = 0; i < recolte::kParamCount; i++)
			if (s.engine.knob[i] != synced_[i]) {
				params[rackParam(i)].setValue(s.engine.knob[i]);
				synced_[i] = s.engine.knob[i];
			}
	}

	/// The machine of slot `slot` (not RECOLTE itself): its AudioLink, nullptr when none.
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

	// (lot1512 resample) THRU: the machines of the sixteen slots, found every
	// quarter of a second (several THRU tracks on several machines: no scan per sample).
	uint32_t thruRef_[recolte::kSrcSlots] = {};
	bool tapsFirst_ = true;  // (lot1512 resample, nuit) the lowest RECOLTE writes core::recolteTrackTap
	int extTapScan_ = 0;
	int thruScan_ = 0;
	const core::AudioLink* thruLink(const ProcessArgs& args, int slot) {
		core::Registry& reg = core::Registry::get();
		if (--thruScan_ <= 0) {
			thruScan_ = static_cast<int>(args.sampleRate / 4.f);
			for (uint32_t& r : thruRef_)
				r = 0;
			reg.forEach([&](Instrument* inst) {
				int sl = inst->slot.load(std::memory_order_relaxed);
				if (inst != this && sl >= 0 && sl < recolte::kSrcSlots)
					thruRef_[sl] = reg.refOf(inst);
			});
		}
		Instrument* src = slot >= 0 && slot < recolte::kSrcSlots ? reg.resolve(thruRef_[slot]) : nullptr;
		return src && src != this ? &src->audioLink : nullptr;
	}
	/// (lot1512 resample, nuit) MUTED TAKE: the machines RECOLTE takes (the ring's
	/// slot, a THRU track's slot) play on when Core mutes them (Instrument::mutedTakeAt).
	void stampMutedTakes(const ProcessArgs& args, const core::AudioLink* ringLink) {
		core::Registry& reg = core::Registry::get();
		if (ringLink)
			if (Instrument* in = reg.resolve(srcRef_))
				in->mutedTakeAt.store(args.frame, std::memory_order_relaxed);
		recolte::Engine& en = surface_->engine;
		for (int t = 0; t < recolte::kTracks; t++) {
			int src = en.sourceOf(t);
			if (!en.thruOn(t) || src < recolte::kSrcSlot1 || src >= recolte::kSrcSlot1 + recolte::kSrcSlots)
				continue;
			Instrument* in = reg.resolve(thruRef_[src - recolte::kSrcSlot1]);
			if (in && in != this)
				in->mutedTakeAt.store(args.frame, std::memory_order_relaxed);
		}
	}
	/// (lot1512 resample) Each THRU track's own source, before the sample (none: nothing fetched).
	void fetchThru(const ProcessArgs& args, float jl, float jr) {
		recolte::Engine& en = surface_->engine;
		for (int t = 0; t < recolte::kTracks; t++) {
			if (!en.thruOn(t))
				continue;
			int src = en.sourceOf(t);
			const core::AudioLink* link = nullptr;
			if (src >= recolte::kSrcSlot1 && src < recolte::kSrcSlot1 + recolte::kSrcSlots)
				link = thruLink(args, src - recolte::kSrcSlot1);
			float l = 0.f, r = 0.f;
			en.thruOk[t] = recolte::fetchSource(src, args.frame, core::masterInsert(), link, inputs[IN_L_INPUT].isConnected(), jl, jr, l, r);
			en.thruL[t] = l;
			en.thruR[t] = r;
		}
	}

	void processAudio(const ProcessArgs& args) override {
		pushrecolte::Surface& s = *surface_;
		recolte::Engine& en = s.engine;
		if (--panelCountdown_ <= 0) {
			panelCountdown_ = 32;
			readPanel();
		}
		// (lot 1212 jointures) a set with RECOLTE landed: the tracks it left empty.
		if (clearAsk_.load(std::memory_order_relaxed)) {
			uint32_t c = clearAsk_.exchange(0, std::memory_order_acq_rel);
			for (int t = 0; t < recolte::kTracks; t++)
				if (c & (1u << t))
					en.clear(t);
		}
		// Takes read from the patch's folder; (2026-11-13, ultime) files chosen
		// by hand. Taken only while the UI has room to free what comes back.
		for (int t = 0; t < recolte::kTracks; t++) {
			if (trash_.count() >= kTrashRoom)
				break;
			if (Incoming* in = pending_[t].exchange(nullptr, std::memory_order_acq_rel)) {
				s.loadTake(t, in->data, in->frames, in->rate);
				toTrash(in);
			}
			if (Incoming* in = fileIn_[t].exchange(nullptr, std::memory_order_acq_rel)) {
				s.fileLoaded(t, in->data, in->frames, in->rate, in->peak, in->name, in->guess);
				toTrash(in);
				panelCountdown_ = 0;  // PITCH, LEVEL: the params follow
			}
		}
		s.takeMissing();       // (2026-11-13, ultime) what the UI found wrong, said
		s.takeInsertAsks();    // (2026-11-13, ultime) the panel's menu of the inserts
		// The panel's mouse.
		pushrecolte::MouseCmd cmd;
		while (s.mouse.pop(cmd))
			s.mouseCmd(cmd);
		// (2026-11-05) The LIVE menu, the editor of the panel (each with its
		// Undo), its SAVE = User; what it shows, 30 times a second.
		s.takeLiveAsk();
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
			s.mod.publish();  // LINKS reads the published routes, even with the editor closed
			s.publishEditor();
		}
		// The context: Core's clock and its Fixed Length.
		en.sr = args.sampleRate;
		en.bpm = transport().bpm.load(std::memory_order_relaxed);
		en.keyRoot = root();  // (lot 0812H, modules) RING and COMB of the deformations on Core's root
		s.setRunning(running());
		s.fixedBars = play_.fixedBars;
		// The names of the instruments of the slots, for the sources.
		if (--namesScan_ <= 0) {
			namesScan_ = static_cast<int>(args.sampleRate / 2.f);
			for (auto& n : s.slotName)
				n[0] = 0;
			const int mySlot = slot.load(std::memory_order_relaxed);
			bool first = true;  // (lot1512 resample, nuit) the RECOLTE that hands its tracks over
			core::Registry::get().forEach([&](Instrument* inst) {
				int sl = inst->slot.load(std::memory_order_relaxed);
				if (inst != this && sl >= 0 && sl < recolte::kSrcSlots)
					std::snprintf(s.slotName[sl], sizeof(s.slotName[sl]), "%s", inst->rackName());  // (29/12) CHANT, no longer "CT>CNPE"
				if (inst != this && inst->model == modelRecolte && sl >= 0 && (mySlot < 0 || sl < mySlot))
					first = false;
			});
			tapsFirst_ = first;
		}
		// (lot1512 resample, nuit) RECOLTE's tracks for the others (GRAINE REC T n):
		// the ones read in the last second, looked at four times a second.
		if (--extTapScan_ <= 0) {
			extTapScan_ = static_cast<int>(args.sampleRate / 4.f);
			unsigned m = 0;
			if (tapsFirst_)
				for (int t = 0; t < recolte::kTracks; t++)
					if (core::recolteTrackTapWanted(t, args.frame))
						m |= 1u << t;
			en.extTapMask = m;
		}
		// The ring's source, without a cable.
		float jl = inputs[IN_L_INPUT].getVoltageSum();
		en.jacksCabled = inputs[IN_L_INPUT].isConnected();  // (lot 0812H entree) the SOURCE column
		float jr = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltageSum() : jl;
		en.makeNow = core::masterMinusMake().load(std::memory_order_relaxed);
		int src = en.ringSource();
		const core::AudioLink* link = nullptr;
		if (src >= recolte::kSrcSlot1 && src < recolte::kSrcSlot1 + recolte::kSrcSlots)
			link = slotLink(args, src - recolte::kSrcSlot1);
		float l = 0.f, r = 0.f;
		s.sourceOk = recolte::fetchSource(src, args.frame, core::masterInsert(), link, inputs[IN_L_INPUT].isConnected(), jl, jr, l, r);
		fetchThru(args, jl, jr);  // (lot1512 resample) THRU off everywhere: nothing
		if (en.kb(recolte::pMuteTake))  // (lot1512 resample, nuit) MUTED TAKE: off, nothing written
			stampMutedTakes(args, link);
		// A TRACK output cabled: that track leaves the mix (as FORET's tracks).
		for (int t = 0; t < recolte::kTracks; t++)
			en.separate[t] = outputs[TRACK_OUTPUT + t].isConnected();
		s.mod.lfoNow = s.routeLfo.advance(args.sampleTime, en.bpm);  // (2026-11-05) the routes of MOD
		{  // (r1) the MOD jacks, the CV OUT cabled
			float v[core::kModIns];
			bool w[core::kModIns], ow[core::kCvOuts];
			for (int i = 0; i < core::kModIns; i++) {
				w[i] = inputs[MOD_INPUT + i].isConnected();
				v[i] = inputs[MOD_INPUT + i].getVoltage();
			}
			for (int o = 0; o < core::kCvOuts; o++)
				ow[o] = outputs[CVOUT_OUTPUT + o].isConnected();
			s.mod.setJacks(v, w, ow);
			s.takeJackAsk();
		}
		s.routesOn();
		en.process(l, r, jl, jr);
#ifdef PUSHRACK_APP
		s.starterSample();
#endif
		for (unsigned m = en.extTapMask; m; m &= m - 1) {  // (lot1512 resample, nuit) nobody reads: nothing
			int t = __builtin_ctz(m);
			core::recolteTrackTap(t).write(args.frame, en.tapL[t], en.tapR[t], false);
		}
		s.cvOutputs();  // (r1)
		s.routesOff();
		duckReport_(id, args.frame, s.ducker.depth > 0.001f ? s.ducker.law.taken() : 0.f);
		if (s.ducker.depth > 0.001f || s.ducker.env > 0.f) {  // (lot1512 liste) DUCK: the main out and the sends to Core
			if (s.ducker.rel != duckRelAt_ || args.sampleRate != duckSrAt_) {
				duckRelAt_ = s.ducker.rel;
				duckSrAt_ = args.sampleRate;
				duckCoef_ = std::exp(-1.f / (pushrecolte::duckReleaseSeconds(duckRelAt_) * args.sampleRate));
			}
			float g = s.ducker.gain(core::SidechainBus::get().read(args.frame), duckCoef_, args.sampleRate);
			en.outL *= g;
			en.outR *= g;
			en.coreAL *= g;
			en.coreAR *= g;
			en.coreBL *= g;
			en.coreBR *= g;
			en.coreCL *= g;
			en.coreCR *= g;
			en.coreDL *= g;
			en.coreDR *= g;
		}
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(s.cvOut[o]);
		s.poll();
		s.advance(args.sampleTime);
		if (panelCountdown_ == 32)
			writePanel();

		float ol = voiceOn() ? en.outL : 0.f, orr = voiceOn() ? en.outR : 0.f;
		outputs[OUT_L_OUTPUT].setVoltage(ol);
		outputs[OUT_R_OUTPUT].setVoltage(orr);
		for (int t = 0; t < recolte::kTracks; t++) {
			if (!outputs[TRACK_OUTPUT + t].isConnected())
				continue;
			outputs[TRACK_OUTPUT + t].setChannels(2);
			outputs[TRACK_OUTPUT + t].setVoltage(en.track[t].outL, 0);
			outputs[TRACK_OUTPUT + t].setVoltage(en.track[t].outR, 1);
		}
		spaceSend.store(en.kv(recolte::pG(recolte::G_SPACE)), std::memory_order_relaxed);
		// No cable in the main outputs: Push Core mixes RECOLTE by itself.
		bool patched = outputs[OUT_L_OUTPUT].isConnected() || outputs[OUT_R_OUTPUT].isConnected();
		shareAudio(args, ol, orr, patched);
		// (2026-11-05) Each track's SEND A / SEND B to Core's shared reverb / echo.
		if (voiceOn())
			shareSends(args, en.coreAL, en.coreAR, en.coreBL, en.coreBR, en.coreCL, en.coreCR, en.coreDL, en.coreDR);  // (v1 coherence) + C, D
		else
			shareSends(args, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
	}

	void render(core::Canvas& c) override {
		surface_->render(c);
		if (filesOpen_)
			renderFiles(c);  // (2026-11-13, ultime) Shift + Browse
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}

	// --- set-up ------------------------------------------------------------------------------
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Instrument::onSampleRateChange(e);
		surface_->engine.prepareHistory(e.sampleRate);
		surface_->setSampleRate(e.sampleRate);
	}
	void onReset() override {
		Instrument::onReset();
		pushrecolte::Surface& s = *surface_;
		s.ducker = pushrecolte::Ducker();  // (lot1512 liste) no DUCK
		s.sliceStretch = false;  // (lot1512 liste, 23)
		s.stepStyle = -1;        // (lot2012 recolte2)
		s.engine.velVol = core::velvol::kFreshBass;  // (lot 29) a fresh RECOLTE
		for (int t = 0; t < recolte::kTracks; t++)
			s.engine.setVary(t, 0.f);  // (lot 2512, machines)
		for (int t = 0; t < recolte::kTracks; t++) {
			s.engine.clear(t);
			s.engine.track[t].bars = 4;
			s.engine.solo[t] = false;
		}
		for (auto& sc : s.scene)
			sc = pushrecolte::Scene{};
		s.current = s.queued = -1;
		s.sceneChain.clear();  // (2026-11-04) nothing chains
		s.liveSet.a.clear();   // (2026-11-05) every LIVE encoder its own
		s.liveSet.learning = -1;
		s.clearAsked = -1;
		for (core::Insert& ti : s.engine.trackIns) {  // (2026-11-13, ultime)
			ti.s.clear();
			ti.restart();
		}
		s.routeLfo.unpack(core::ModLfo().pack());
		// (r2, M-c) Initialize = a new RECOLTE: no MOD jack, CV OUT nor route
		// assigned, the slices in order, GRAINS off (as CANOPEE and CHANT).
		s.mod.a.clear();
		s.mod.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			s.mod.a.amount[i] = syncedAmt_[i] = params[MODAMT_PARAM + i].getValue();
		s.resetSlicesAndGrains();
		s.undo.clear();
		for (int i = 0; i < recolte::kParamCount; i++) {
			s.engine.knob[i] = recolte::param(i).def;
			params[rackParam(i)].setValue(s.engine.knob[i]);
			synced_[i] = s.engine.knob[i];
		}
		s.applyRack();
	}

	// --- the patch ---------------------------------------------------------------------------
	// The params are Rack's; the rest is one text field written by the surface
	// (PushRecolte.hpp, save() / load(), version 1). The audio: one WAV per
	// track in the patch's own folder (patch storage), 16 bits, as Grain does.
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
#ifdef PUSHRACK_APP
		json_object_set_new(rootJ, "starter", json_boolean(surface_->starterOn));
#endif
		json_object_set_new(rootJ, "voice", voiceToJson());
		std::string text;
		surface_->save(text);
		json_object_set_new(rootJ, "state", json_stringn(text.c_str(), text.size()));
		// (2026-11-04) The chain of the scenes (core/SceneChain.hpp), when there is one.
		char chain[core::kChainTextMax];
		surface_->chainSave(chain, sizeof(chain));
		if (chain[0])
			json_object_set_new(rootJ, "sceneChain", json_string(chain));
		// (2026-11-05) The LIVE page, by key; the editor of the panel (follow
		// the Push, the tab and the track shown).
		json_object_set_new(rootJ, "live", facade::liveToJson(surface_->liveSet, pushrecolte::modTable()));
		facade::modRoutesToJson(rootJ, surface_->mod, pushrecolte::modTable());  // (2026-11-05) MOD by gesture
		{  // (r1) The jacks, by the key of their target / source (absent = none: a patch of before).
			const core::ModTable& mt = pushrecolte::modTable();
			const core::ModIn& m = surface_->mod;
			bool any = false;
			for (int i = 0; i < core::kModIns; i++)
				any = any || m.a.target[i] >= 0;
			for (int o = 0; o < core::kCvOuts; o++)
				any = any || m.a.source[o] != core::CVS_OFF;
			if (any) {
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
		}
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(surface_->editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(surface_->editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(surface_->editor.panelElement.load()));
		json_object_set_new(rootJ, "editor", ed);
		// (2026-11-13, ultime) The tracks' inserts and the LFO of MOD, when set.
		bool anyIns = false;
		for (const core::Insert& ti : surface_->engine.trackIns)
			anyIns = anyIns || ti.s.on();
		if (anyIns) {
			json_t* insJ = json_array();
			for (const core::Insert& ti : surface_->engine.trackIns) {
				char line[core::kInsertTextMax];
				ti.s.write(line, sizeof(line));
				json_array_append_new(insJ, json_string(line));
			}
			json_object_set_new(rootJ, "trackInserts", insJ);
		}
		if (!surface_->routeLfo.isDefault())
			json_object_set_new(rootJ, "modLfo", json_integer(surface_->routeLfo.pack()));
		if (surface_->sliceStretch)  // (lot1512 liste, 23) absent: VARI, as before
			json_object_set_new(rootJ, "sliceStretch", json_true());
		if (surface_->engine.velVol > 0.f)  // (lot 29) absent: 0, as before
			json_object_set_new(rootJ, "velVol", json_real(surface_->engine.velVol));
		if (surface_->stepStyle >= 0)  // (lot2012 recolte2) the steps' GEN style (absent: OWN, as before)
			json_object_set_new(rootJ, "stepStyle", json_integer(surface_->stepStyle));
		for (int t = 0; t < recolte::kTracks; t++)
			if (surface_->engine.laneVary[t] > 0.f) {  // (lot 2512, machines) VARY of the tracks (absent: none)
				json_t* a = json_array();
				for (int u = 0; u < recolte::kTracks; u++)
					json_array_append_new(a, json_real(surface_->engine.laneVary[u]));
				json_object_set_new(rootJ, "stepVary", a);
				break;
			}
		if (surface_->envOrigUsed())  // (29/12) the ENV of a track without a MODEL is heard
			json_object_set_new(rootJ, "envOrig", json_true());
		if (surface_->ducker.depth > 0.f) {  // (lot1512 liste) DUCK (absent: none, as before)
			json_object_set_new(rootJ, "duck", json_real(surface_->ducker.depth));
			json_object_set_new(rootJ, "duckRel", json_real(surface_->ducker.rel));
		}
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
#ifdef PUSHRACK_APP
		surface_->starterOn = json_is_true(json_object_get(rootJ, "starter"));
#endif
		voiceFromJson(rootJ);
		pushrecolte::Surface& s = *surface_;
		for (int i = 0; i < recolte::kParamCount; i++) {
			s.engine.knob[i] = params[rackParam(i)].getValue();
			synced_[i] = s.engine.knob[i];
		}
		if (!json_is_true(json_object_get(rootJ, "envOrig")))  // (29/12) a patch of before: an ENV without a MODEL was not heard, the track stays as it was
			for (int t = 0; t < recolte::kTracks; t++) {
				const int i = recolte::pFEnv(t);
				if (pushrecolte::Surface::envOnOrig(s.engine.knob, t) && s.engine.knob[i] != 0.f) {
					s.engine.knob[i] = synced_[i] = 0.f;
					params[rackParam(i)].setValue(0.f);
				}
			}
		if (json_t* v = json_object_get(rootJ, "state"))
			s.load(json_string_value(v));
		{  // (lot1512 liste) DUCK: absent = none (a patch of before)
			json_t* d = json_object_get(rootJ, "duck");
			json_t* dr = json_object_get(rootJ, "duckRel");
			s.ducker.depth = json_is_number(d) ? clamp(static_cast<float>(json_number_value(d)), 0.f, 1.f) : 0.f;
			s.ducker.rel = json_is_number(dr) ? clamp(static_cast<float>(json_number_value(dr)), 0.f, 1.f) : 0.5f;
			s.ducker.env = 0.f;
			s.sliceStretch = json_is_true(json_object_get(rootJ, "sliceStretch"));  // (lot1512 liste, 23)
			json_t* vv = json_object_get(rootJ, "velVol");  // (lot 29) absent: 0
			s.engine.velVol = json_is_number(vv) ? clamp(static_cast<float>(json_number_value(vv)), 0.f, 1.f) : 0.f;
			json_t* st = json_object_get(rootJ, "stepStyle");  // (lot2012 recolte2) absent: OWN
			s.stepStyle = json_is_integer(st) ? clamp(static_cast<int>(json_integer_value(st)), -1, core::rackgen::kGenres - 1) : -1;
			json_t* va = json_object_get(rootJ, "stepVary");  // (lot 2512, machines) absent: none
			for (int t = 0; t < recolte::kTracks; t++) {
				const float v = json_is_array(va) ? static_cast<float>(json_number_value(json_array_get(va, t))) : 0.f;
				s.engine.setVary(t, std::isfinite(v) ? v : 0.f);
			}
		}
		// (2026-11-04) An old patch has no "sceneChain": nothing chains.
		json_t* chainJ = json_object_get(rootJ, "sceneChain");
		s.chainLoad(chainJ ? json_string_value(chainJ) : nullptr);
		// (2026-11-05) An old patch: every LIVE encoder its own, the panel on
		// its first tab (the params of the batch at their defaults: Rack).
		facade::liveFromJson(json_object_get(rootJ, "live"), s.liveSet, pushrecolte::modTable());
		{  // (r1) The jacks: absent = nothing assigned (a patch of before); the amounts are params.
			const core::ModTable& mt = pushrecolte::modTable();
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
		facade::modRoutesFromJson(rootJ, s.mod, pushrecolte::modTable());  // (2026-11-05) absent: none
		json_t* ed = json_object_get(rootJ, "editor");
		core::EditorLink& el = s.editor;
		el.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		el.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		el.panelElement.store(ed ? math::clamp(static_cast<int>(json_integer_value(json_object_get(ed, "element"))), 0, recolte::kTracks - 1) : 0);
		// (2026-11-13, ultime) An old patch: no insert, the LFO of before.
		json_t* insJ = json_object_get(rootJ, "trackInserts");
		for (int t = 0; t < recolte::kTracks; t++) {
			core::Insert& ti = s.engine.trackIns[t];
			json_t* lineJ = insJ ? json_array_get(insJ, t) : nullptr;
			ti.s.read(lineJ ? json_string_value(lineJ) : nullptr);
			ti.restart();
		}
		json_t* lfoJ = json_object_get(rootJ, "modLfo");
		s.routeLfo.unpack(lfoJ ? static_cast<int>(json_integer_value(lfoJ)) : core::ModLfo().pack());
		s.applyRack();
	}
	uint32_t unread_ = 0;    // (corrlis) bit t: the file is there and cannot be read: not deleted while track t is empty
	uint32_t waitFile_ = 0;  // (corrlis) bit t: what waits for track t was read from the patch's own file
	static std::string takeFile(const std::string& dir, int t) { return system::join(dir, string::f("track%d.wav", t + 1)); }
	/// (corrlis, S1) UI thread: a take read from a file that the audio thread has
	/// not taken yet (the module bypassed) is what track `t` holds: written to
	/// `file`. False: none waits.
	bool writeWaiting(int t, const std::string& file) {
		Incoming* in = pending_[t].exchange(nullptr, std::memory_order_acq_rel);
		if (!in)
			return false;
		recolte::Wav::write(file, in->data.data(), in->frames, in->rate);
		Incoming* none = nullptr;
		if (!pending_[t].compare_exchange_strong(none, in, std::memory_order_acq_rel))
			delete in;  // (a newer one meanwhile)
		return true;
	}
	void onSave(const SaveEvent& e) override {
		Instrument::onSave(e);
		std::string dir = createPatchStorageDirectory();
		if (dir != savedDir_) {
			savedDir_ = dir;
			for (uint32_t& g : savedGen_)
				g = 0;
		}
		std::vector<int16_t> buf;
		int failed = 0;
		for (int t = 0; t < recolte::kTracks; t++) {
			recolte::Take k;
			const recolte::Engine& en = surface_->engine;
			recolte::Engine::Capture cap = en.cap_;  // (2026-11-13, ultime) a copy: the audio thread writes it
			bool busy = (cap.track == t && (cap.armed || cap.active));
			if (busy)
				continue;  // being captured: the last file stays
			std::string file = takeFile(dir, t);
			if (pending_[t].load(std::memory_order_acquire)) {  // (corrlis, S1) opened in bypass: its WAV was deleted here
				if (waitFile_ & (1u << t) && system::isFile(file))
					continue;  // read from this very file
				if (writeWaiting(t, file)) {
					savedGen_[t] = 0;
					continue;
				}
			}
			uint32_t gen = en.track[t].take.gen;
			if (en.track[t].take.empty()) {
				if (!(unread_ & (1u << t)))
					system::remove(file);
				savedGen_[t] = 0;
				continue;
			}
			// (2026-11-13, ultime, D.5) the same take already written there: left as it is.
			if (gen == savedGen_[t] && system::isFile(file))
				continue;
			// The take may turn while it is copied (a pass ends): three tries, then said.
			bool ok = false;
			for (int tries = 0; tries < 3 && !ok; tries++)
				ok = en.copyOut(t, buf, k);
			if (ok && recolte::Wav::write(file, buf.data(), k.frames, k.recRate))
				savedGen_[t] = k.gen;
			else if (!en.track[t].copying) {
				savedGen_[t] = 0;
				failed |= 1 << t;
			}
		}
		if (failed)
			surface_->saveFailAsk.fetch_or(failed, std::memory_order_acq_rel);
	}
	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		surface_->setSampleRate(APP->engine->getSampleRate());
		std::string dir = getPatchStorageDirectory();
		if (dir.empty())
			return;
		int missing = 0;
		for (int t = 0; t < recolte::kTracks; t++) {
			std::string path = takeFile(dir, t);
			// (2026-11-13, ultime, D.6) the patch says this track held a loop:
			// its file absent or unreadable is said on the display.
			bool expected = surface_->loadRecBars[t] > 0;
			if (!system::isFile(path)) {
				if (expected)
					missing |= 1 << t;
				continue;
			}
			auto* in = new Incoming;
			// (2026-12-11, long WAV) a long file's take: its own size; a file (an "f"
			// line) its pad too, so that its File BPM can be turned again.
			float pad = surface_->loadContent[t] > 0 ? static_cast<float>(recolte::kFilePadSeconds) : 0.f;
			if (recolte::Wav::read(path, kReadFrames, in->data, in->frames, in->rate, surface_->engine.cap, pad, nullptr)) {
				delete pending_[t].exchange(in, std::memory_order_acq_rel);
				waitFile_ |= 1u << t;
			}
			else {
				delete in;
				unread_ |= 1u << t;
				if (expected)
					missing |= 1 << t;
			}
		}
		if (missing)
			surface_->missingAsk.fetch_or(missing, std::memory_order_acq_rel);
	}
	/// UI thread: free the buffers the engine gave back.
	void collectTrash() { trash_.collect(); }
	// --- (lot 1212 jointures) SETS with RECOLTE in them -----------------------------------
	bool setTakesWrite(const std::string& dir) override {
		system::createDirectories(dir);
		std::vector<int16_t> buf;
		bool ok = true;
		for (int t = 0; t < recolte::kTracks; t++) {
			std::string file = takeFile(dir, t);
			if (writeWaiting(t, file))
				continue;
			const recolte::Engine& en = surface_->engine;
			if (en.track[t].take.empty()) {
				system::remove(file);
				continue;
			}
			recolte::Take k;
			bool got = false;
			for (int tries = 0; tries < 3 && !got; tries++)
				got = en.copyOut(t, buf, k);
			ok = got && recolte::Wav::write(file, buf.data(), k.frames, k.recRate) && ok;
		}
		return ok;
	}
	bool setTakesStage(const std::string& dir) override {
		for (int t = 0; t < recolte::kTracks; t++) {
			delete staged_[t];
			staged_[t] = nullptr;
			std::string path = takeFile(dir, t);
			if (!system::isFile(path))
				continue;
			auto* in = new Incoming;
			if (recolte::Wav::read(path, kReadFrames, in->data, in->frames, in->rate, surface_->engine.cap, static_cast<float>(recolte::kFilePadSeconds), nullptr))
				staged_[t] = in;
			else
				delete in;
		}
		stagedOn_ = true;
		return true;
	}
	void setTakesCommit() override {
		if (!stagedOn_)
			return;
		stagedOn_ = false;
		uint32_t clear = 0;
		for (int t = 0; t < recolte::kTracks; t++) {
			waitFile_ &= ~(1u << t);
			if (staged_[t])
				delete pending_[t].exchange(staged_[t], std::memory_order_acq_rel);
			else
				clear |= 1u << t;
			staged_[t] = nullptr;
		}
		clearAsk_.fetch_or(clear, std::memory_order_acq_rel);
	}
	/// (sons2, breaks) UI thread: a file the WAV reader does not take (an AIFF of
	/// Ableton's loops), read as FORET reads its samples (SampleIO.hpp), into
	/// `in` (the engine's size, 16-bit stereo). False: unreadable too.
	/// (2026-12-11, long WAV) The most frames a saved take is read with: the
	/// longest file and its pad at the highest rate.
	static constexpr int kReadFrames = recolte::kMaxFileFrames + recolte::kFilePadSeconds * 384000 + 4;
	bool readOther(const std::string& path, Incoming& in, bool& cut) {
		cut = false;
		try {
			std::vector<uint8_t> bytes;
			if (!foret::sampleReadBytes(std::filesystem::u8path(path), bytes))
				return false;
			grain::Sample s;
			float rate0 = 48000.f;
			int cap = surface_->engine.cap;
			// (2026-12-11, long WAV) up to the ceiling (a second more: said too long)
			if (!grain::parseAudio(bytes, s, static_cast<float>(recolte::kMaxFileSeconds + 1)) || s.frames < 2)
				return false;
			rate0 = s.rate > 0.f ? s.rate : rate0;
			if (!recolte::fileFitsCeiling(s.frames, rate0)) {
				cut = true;
				return false;
			}
			in.frames = s.frames;
			in.rate = rate0;
			in.data.assign(static_cast<size_t>(std::max(cap, in.frames + recolte::filePadFrames(rate0))) * 2, 0);
			for (size_t i = 0; i < static_cast<size_t>(in.frames) * 2; i++) {
				float x = s.data[i];
				x = std::isfinite(x) ? std::max(-1.f, std::min(1.f, x)) : 0.f;
				in.data[i] = static_cast<int16_t>(std::lround(x * 32767.f));
			}
			return in.frames > 0;
		}
		catch (...) {
			return false;
		}
	}
	/// (2026-11-13, ultime) UI thread (the menu, Shift + Browse): the WAV file
	/// at `path` (UTF-8) read for track `t`; the audio thread puts it in by the
	/// spare. False: unreadable (the display says so).
	bool loadFileInto(int t, const std::string& path) {
		if (t < 0 || t >= recolte::kTracks)
			return false;
		auto* in = new Incoming;
		// (2026-12-11, long WAV) the whole file (300 s at most), its buffer at its
		// size and the pad; refused past the ceiling (the display says so).
		bool cut = false, cutOther = false;
		bool ok = recolte::Wav::read(path, recolte::kMaxFileFrames, in->data, in->frames, in->rate, surface_->engine.cap,
		                             static_cast<float>(recolte::kFilePadSeconds), &cut);
		if (!ok && !cut)
			ok = readOther(path, *in, cutOther);
		if (cut || cutOther || (ok && !recolte::fileFitsCeiling(in->frames, in->rate))) {
			delete in;
			surface_->tooLongAsk.fetch_or(1 << t, std::memory_order_acq_rel);
			return false;
		}
		if (!ok) {
			delete in;
			surface_->loadFailAsk.fetch_or(1 << t, std::memory_order_acq_rel);
			return false;
		}
		int pk = 0;
		for (size_t i = 0; i < static_cast<size_t>(in->frames) * 2; i++)
			pk = std::max(pk, std::abs(static_cast<int>(in->data[i])));
		in->peak = pk / 32767.f;
		std::string stem = system::getStem(path);
		std::snprintf(in->name, sizeof(in->name), "%s", stem.c_str());
		in->guess = pushrecolte::Surface::guessTempo(in->data.data(), in->frames, in->rate, stem.c_str());  // (2026-12-11) here, never on the audio thread
		delete fileIn_[t].exchange(in, std::memory_order_acq_rel);
		return true;
	}
	/// (reana2) UI thread (the menu): track `t`'s loop, as recorded, into the
	/// WAV file at `path` (UTF-8), the way the patch writes it (Engine::copyOut,
	/// three tries if a pass ends meanwhile). False: empty, or not written (said).
	bool saveTrackWav(int t, const std::string& path) {
		if (t < 0 || t >= recolte::kTracks || surface_->engine.track[t].take.empty())
			return false;
		std::vector<int16_t> buf;
		recolte::Take k;
		bool ok = false;
		for (int tries = 0; tries < 3 && !ok; tries++)
			ok = surface_->engine.copyOut(t, buf, k);
		if (ok)
			ok = recolte::Wav::write(path, buf.data(), k.frames, k.recRate);
		if (!ok)
			surface_->saveFailAsk.fetch_or(1 << t, std::memory_order_acq_rel);
		return ok;
	}

	// --- (2026-11-14, r2, socle) the common sources of the routes (core/ModIn.hpp
	// ModSources: what starts ENV, VEL and RND NOTE) and the names of the sub-pages
	// while a tab is held (Instrument::subPageNames). Added by the socle at the end.
	int modSliceSeen_ = -1;
	/// The track selected enters a slice (each eighth of its loop, a jump).
	bool modNoteNow(float& vel) override {
		if (!surface_)
			return false;
		surface_->mod.src.velText = "1";  // (corr flux F16) said on MOD:ENV
		int s = surface_->engine.sliceNow(surface_->sel());
		bool hit = s >= 0 && s != modSliceSeen_;
		modSliceSeen_ = s;
		if (hit)
			vel = 1.f;
		return hit;
	}
	const char* subPageNames(int tab) const override {
		switch (tab) {
			case core::TAB_FILTRE: return "FILTER|ENVDRV|FOLD";
			case core::TAB_AMPLI: return "MIX|VOLUME";
			case core::TAB_FX: return "FX|INSERT|INS 2|RV/EC";
			case core::TAB_MOD: return "LFO|CV IN|CV OUT";
			case core::TAB_PAS: return "SEQ|CLIP|CHAIN";
			default: return nullptr;
		}
	}
};

#include "../facades/RecolteFacade.hpp"

Model* modelRecolte = createModel<Recolte, RecolteWidget>("Recolte");
