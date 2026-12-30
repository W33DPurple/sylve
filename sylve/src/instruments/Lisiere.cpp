// Push LISIERE — four whole sounds of ATELIER, 32 scenes, inside Rack.
//
// The Rack side only: the worker thread, the outputs, Core's sound with no
// cable (shareAudio), the clock, the patch JSON and the panel. The machine is
// machines/lisiere/ (Rack-free): Lisiere.hpp (the tracks, the scenes, the
// Undo), PushLisiere.hpp (the Push).
//
// THE THREADS: the audio thread owns the scenes and the notes, and plays them;
// the worker (every 2 ms) makes the tables, the effects' buffers, GEN, MUTATE,
// takes what ATELIER sends. The patch (UI thread) copies the scenes between two
// changes (Lisiere::edition) and never makes the audio thread wait. A patch
// read is handed over whole (incoming_), taken at the next block.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/SeedSeen.hpp"
#include "../core/Sidechain.hpp"  // (corrlis) DUCK
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"
#include "../machines/atelier/SeqClip.hpp"  // (corrjeu, M10)
#include "../machines/atelier/SoundJson.hpp"
#include "../machines/lisiere/PushLisiere.hpp"
#include "../machines/lisiere/LisierePattern.hpp"

#include <chrono>
#include <memory>
#include <thread>

using namespace push;

namespace foret {
std::string sampleDocumentsFolder();  // SampleFolders.cpp: Windows' Documents
}

struct Lisiere : Instrument {
	core::DuckReport duckReport_;  // (lot22) "+M" in Core
	enum ParamId { LEVEL_PARAM, ENUMS(PLAY_PARAM, lisiere::PK_COUNT), ENUMS(MODAMT_PARAM, core::kModIns), NUM_PARAMS };
	enum InputId { ENUMS(MOD_INPUT, core::kModIns), ENUMS(VOCT_INPUT, lisiere::kTracks), ENUMS(GATE_INPUT, lisiere::kTracks), NUM_INPUTS };
	enum OutputId { OUT_L_OUTPUT, OUT_R_OUTPUT, ENUMS(TRACK_OUTPUT, 2 * lisiere::kTracks), ENUMS(CVOUT_OUTPUT, core::kCvOuts), NUM_OUTPUTS };
	enum LightId { NUM_LIGHTS };
	static constexpr float kMix = 0.5f;  // the four tracks together (each OUT of a track: as ATELIER)

	std::unique_ptr<lisiere::Lisiere> m_;
	std::unique_ptr<pushlisiere::Surface> surface_;
	std::thread worker_;
	std::atomic<bool> quit_{false};
	float syncedPlay_[lisiere::PK_COUNT] = {}, syncedAmt_[core::kModIns] = {};  // the params as last read
	int editorCountdown_ = 0;
	uint32_t noteSeen_ = 0;
	std::atomic<uint8_t> muteDry_{0};  // the tracks cut dry that stay muted
	bool frozen_ = false;
	int block_ = 0;
	bool wasRunning_ = false;
	machine::Context ctx_;
	// A patch read, or a reset (UI thread -> audio thread).
	using State = pushlisiere::State;
	State incoming_;
	std::atomic<bool> incomingFull_{false};
	// The bank (User / Browse): one sound, the selected track's.
	lisiere::Slot bankOut_, bankIn_;

	Lisiere() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(LEVEL_PARAM, 0.f, 2.f, 1.f, "Level", " %", 0.f, 100.f);
		configOutput(OUT_L_OUTPUT, "Mix left (Push Core hears LISIERE with no cable)");
		configOutput(OUT_R_OUTPUT, "Mix right");
		for (int t = 0; t < lisiere::kTracks; t++) {
			configOutput(TRACK_OUTPUT + 2 * t, string::f("Track %d left", t + 1));
			configOutput(TRACK_OUTPUT + 2 * t + 1, string::f("Track %d right", t + 1));
		}
		for (int k = 0; k < lisiere::PK_COUNT; k++) {
			configParam(PLAY_PARAM + k, lisiere::kPlayLo[k], lisiere::kPlayHi[k], 0.f, string::f("%s, the four tracks", lisiere::kPlayNames[k]), k == lisiere::PK_OCTAVE ? " oct" : " %",
			            0.f, k == lisiere::PK_OCTAVE ? 1.f : 100.f);
			paramQuantities[PLAY_PARAM + k]->snapEnabled = k == lisiere::PK_OCTAVE;
		}
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), " %", 0.f, 100.f);
			configInput(MOD_INPUT + i, string::f("MOD %d: added to the setting chosen (right click, or MOD CV IN on the Push)", i + 1));
			syncedAmt_[i] = core::kModAmountDefault;
		}
		for (int t = 0; t < lisiere::kTracks; t++) {
			configInput(VOCT_INPUT + t, string::f("Track %d V/OCT (4 voices at most)", t + 1));
			configInput(GATE_INPUT + t, string::f("Track %d GATE (4 voices at most)", t + 1));
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click, or MOD CV OUT on the Push)", o + 1));
		m_ = std::make_unique<lisiere::Lisiere>();
		m_->setSampleRate(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f);
		#ifdef PUSHRACK_APP
		m_->startTracks();
#endif
		surface_ = std::make_unique<pushlisiere::Surface>();
		surface_->m = m_.get();
		surface_->dice = rack::random::u32() | 1u;
		surface_->drawLaw = atelier::kDrawLawLast;  // (1.6) a new LISIERE: the draws of now, written in the patch
		worker_ = std::thread([this]() { work(); });
	}
	core::SeedSeen rackSeen_;  // (1.6) a seed of before given back on Session: the draws it gave then
	~Lisiere() override {
		quit_.store(true);
		if (worker_.joinable())
			worker_.join();
	}
	void work() {
		while (!quit_.load(std::memory_order_acquire)) {
			try {
				m_->work();
				std::this_thread::sleep_for(std::chrono::milliseconds(2));
			}
			catch (const std::exception& e) {
				WARN("PushRack LISIERE: %s", e.what());
				std::this_thread::sleep_for(std::chrono::milliseconds(200));
			}
		}
	}
	template <class F>
	void shelves(F&& f) {
		for (int t = 0; t < lisiere::kTracks; t++)
			for (lisiere::Deck& d : m_->tr[t].deck)
				f(*d.a.shelf);
	}
	/// (1.7) SEND of ATELIER: its four tracks, its first empty one.
	int sendPlaces() const override { return lisiere::kTracks + 1; }
	void sendPlace(int i, core::SendPlace& p) const override {
		if (i >= lisiere::kTracks) {
			p.set(core::kSendEmpty, onde::SEND_LISIERE, core::SW_WHOLE, "FIRST EMPTY", 0, "NEW");
			return;
		}
		p.set(i, onde::SEND_LISIERE, core::SW_WHOLE, "TRACK", i + 1, "T");
		const lisiere::Slot& s = m_->scenes[math::clamp(m_->cur, 0, lisiere::kScenes - 1)].s[i];
		char name[sizeof(s.name)];
		std::memcpy(name, s.name, sizeof(name));
		name[sizeof(name) - 1] = 0;
		p.holds(s.full ? name : "");
	}
	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		m_->sendId.store(id);
		const std::string doc = foret::sampleDocumentsFolder(), fac = asset::plugin(pluginInstance, "res/wavetables"), store = getPatchStorageDirectory();
		shelves([&](neurotable::Shelf& s) {
			s.setDocuments(doc);
			s.setFactory(fac);
			s.setStore(store);
		});
	}
	void onSave(const SaveEvent& e) override {
		Instrument::onSave(e);
		bool any = false;
		shelves([&](neurotable::Shelf& s) { any = any || s.anything(); });
		const std::string dir = any ? createPatchStorageDirectory() : getPatchStorageDirectory();
		if (any)
			shelves([&](neurotable::Shelf& s) {
				if (s.anything())
					s.save(dir);
			});
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Instrument::onSampleRateChange(e);
		m_->setSampleRate(e.sampleRate);
	}

	// --- Instrument -----------------------------------------------------------------------------
	const char* pushName() const override { return "Lisiere"; }
	// (souris) The notes of CHANT, of CHORDS beside it, of a machine it follows: on the track shown, or
	// the one chosen (Surface::linkNotes).
	int linkVoices() const override { return core::kLinkVoices; }
	const char* linkTag() const override { return "LISI"; }
	PushColor pushColor() const override { return PushColor::Lime; }
	ButtonColor slotColor() const override { return ButtonColor::Green; }
	const char* rateAbsent() const override { return "each track has its own RATE (SEQ)"; }
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	int ownDevicePages() const override { return 1 + pushlisiere::kDevPages; }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override { surface_->devicePage(page); }
	const core::TabSet* deviceTabs() const override { return &pushlisiere::kTabs; }
	const char* subPageNames(int tab) const override { return tab >= 0 && tab < core::TAB_COUNT ? pushlisiere::kSubNames[tab] : nullptr; }
	int patternCount() const override { return lisiere::kScenes; }
	int currentPattern() const override { return m_->cur; }
	int queuedPattern() const override { return m_->queued; }
	int chainBarsLeft() const override { return surface_->chainOn && !m_->play.halted && m_->play.chain.playing == m_->cur && m_->sceneUsed(m_->play.chain.goesTo()) ? m_->play.chain.passesLeft() : 0; }  // (corrjeu) LAST
	uint32_t usedPatterns() const override { return m_->usedMask(); }
	bool reloadStoredScene(int scene) override { return surface_->reloadScene(scene); }  // (corrlis)
	bool rackCopyHas() const override { return true; }
	bool rackCopyFromHas() const override { return true; }
	void rackCopyScene(int dst) override { rackCopySceneFrom(m_->cur, dst); }
	void rackCopySceneFrom(int src, int dst) override {
		if (src >= 0 && src < lisiere::kScenes && dst >= 0 && dst < lisiere::kScenes)
			surface_->copyScene(src, dst);
	}
	void rackClearScene(int scene) override {
		if (scene >= 0 && scene < lisiere::kScenes)
			surface_->clearScene(scene);
	}
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override { m_->xfade(pattern, x); }
	void onRackXfadeEnd(int how) override { m_->xfadeEnd(how); }
	bool libertyHas() const override { return true; }
	void libertySet(float dose) override { surface_->liberty = dose; }
	bool libertyFree() const override { return surface_->style == atelier::AS_FREE; }
	bool rackIntoHas() const override { return true; }
#ifdef PUSHRACK_APP
	ExampleHow exampleHow() const override { return EX_ASK; }  // (souris) its Undo is by scene
#endif
	bool rackTargetCan(int t, bool) const override {
		return t == core::rackgen::T_ALL || t == core::rackgen::T_NOTES || t == core::rackgen::T_SOUND;
	}
	int rackWhat() const {
		const int t = rackTarget();
		return t == core::rackgen::T_NOTES ? pushlisiere::T_NOTES : t == core::rackgen::T_SOUND ? pushlisiere::T_SOUND : pushlisiere::T_ALL;
	}
	void rackGenInto(int dst, uint32_t seed, int style) override {
		if (dst == m_->cur || dst < 0 || dst >= lisiere::kScenes)
			return;
		context();
		surface_->seedOfBefore = rackSeen_.back(seed, id);  // (1.6) a seed of before given back
		if (!surface_->gen(0xF, dst, rackWhat(), style, seed, ctx_))
			rackIdle();
		surface_->seedOfBefore = false;
	}
	void selectPattern(int pattern) override {  // as its own scene button: on the bar
		if (pattern < 0 || pattern >= lisiere::kScenes)
			return;
		if (!running())
			surface_->launchNow(pattern);
		else {
			m_->queued = pattern == m_->cur && !m_->play.halted ? -1 : pattern;
			if (m_->queued >= 0)
				m_->prepare(pattern);
		}
	}
	void launchPattern(int pattern) override {  // Core's scenes: on the bar already
		if (pattern >= 0 && pattern < lisiere::kScenes)
			surface_->launchNow(pattern);
	}
	bool rackGenHas() const override { return true; }
	const char* rackGenBare() const override {  // (corrjeu) no sound in any scene
		for (int i = 0; i < lisiere::kScenes; i++)
			if (m_->filled(i))
				return nullptr;
		return "LISIERE: no sound";
	}
	bool genInProgress() const override { return surface_->takenCmds != m_->cmdN.load(std::memory_order_relaxed); }
	void rackGen(uint32_t seed, int style, float amount, const char* label) override {
		(void) amount;
		(void) label;
		context();
		surface_->seedOfBefore = rackSeen_.back(seed, id);  // (1.6)
		if (!surface_->gen(0xF, m_->cur, rackWhat(), style, seed ? seed : surface_->nextSeed(), ctx_))
			rackIdle();
		surface_->seedOfBefore = false;
	}
	void rackMutate(uint32_t seed, int kind, float amount, const char* label) override {
		(void) kind;
		(void) label;
		if (seed)
			surface_->dice = seed | 1u;
		if (amount > 0.f)
			surface_->mutAmt = std::min(1.f, std::max(0.05f, amount));
		context();
		if (!surface_->mutate(0xF, rackWhat(), ctx_))
			rackIdle();
	}
	void rackAnchor(const char* label) override {
		(void) label;
		const uint32_t was = undoStamp();
		surface_->toAnchor(0xF);
		rackIdleIfNoKeep(was);
	}
	uint32_t undoStamp() const override { return m_->stamp + m_->undoMoves; }
	// --- what the rack asks while it plays ------------------------------------------------------
	void onTransportReset() override { surface_->transportReset(); }
	void prepareExport() override {
		// A previous take can still excite Space after the master sounds quiet.
		auto& p = m_->play;
		for (int t = 0; t < lisiere::kTracks; t++) {
			m_->emptied(t);
			p.drvIn[t] = p.drvOut[t] = 0.f;
			for (int c = 0; c < 2; c++) {
				p.cell[t][c] = {};
				p.tilt[t][c] = 0.f;
			}
		}
		p.room->clear();
		p.roomLeft = 0;
		m_->roomL = m_->roomR = 0.f;
	}
	void onPanic() override { m_->play.cutAsk.fetch_or(0xF, std::memory_order_acq_rel); }
	void onHush() override {  // (lot36) as Shift + Delete, the HOLD of the four tracks off, their tails cut
		for (int t = 0; t < lisiere::kTracks; t++)
			surface_->setHold(t, false);
		surface_->allKeysOff();
		onPanic();
	}
	void onTransition(int kind, float progress) override { m_->play.transition(kind, progress); }
	void onRackEnergy(float offset) override { m_->play.energy = offset; }
	void onRackFill(bool on) override { m_->play.rackFill = on; }
	bool notesOffHonored() const override { return true; }
	bool patternStops() const override { return true; }
	void stopPattern() override { m_->halt(); }
	bool patternSilent() const override { return m_->play.halted; }
	bool dryCutAll() override {
		m_->play.cutAsk.fetch_or(0xF, std::memory_order_acq_rel);
		return true;
	}
	bool dryCutTrack(int track) override {
		if (track < 0 || track >= lisiere::kTracks)
			return false;
		muteDry_.fetch_or(static_cast<uint8_t>(1u << track), std::memory_order_acq_rel);
		return true;
	}
	bool freezeHas() const override { return true; }
	bool stripTurns(float v) const override { return surface_->stripTurns(v); }  // (corrjeu)
	/// The four sequences come round together (past 16 bars the display says it is cut).
	int64_t freezeLoopTicks() const override {
		const int64_t most = static_cast<int64_t>(core::kFreezeMeasureBars) * core::meter::ticksPerBar();
		int64_t all = 1;
		for (int t = 0; t < lisiere::kTracks; t++) {
			const int64_t n = m_->plays(t) ? m_->seq[t].bounceTicks() : 0;  // (corrlis) the tracks heard, over their A:B passes
			if (n > 0)
				all = core::freezeLcm(all, n, most);
		}
		return all > 1 ? all : core::meter::ticksPerBar();
	}
	void freezeMods(core::FreezeMods& m) const override {
		surface_->mod.freezeRouteLfo(surface_->routeLfo, m);
		for (int t = 0; t < lisiere::kTracks; t++)
			if (m_->plays(t))
				m_->tr[t].on().a.eng->bounceMods(m);  // (corrlis) the VLFOs of the four sounds
	}
	/// (corrlis) The tape starts, or lets go: at that sample, before the gesture that thaws it is
	/// played (the pad that brought the machine back was silent).
	void bounceSync() {
		const bool frozen = freezeEngineOff();
		if (frozen == frozen_)
			return;
		frozen_ = frozen;
		m_->play.deaf = frozen || notesOff.load(std::memory_order_relaxed);
		if (frozen) {  // the notes end now, not at the thaw
			surface_->allKeysOff();
			m_->voicesOut();
		}
		else
			m_->soundHeld();
	}
	core::ChainLink* chainLinks(int& n) override {
		n = lisiere::kScenes;
		return m_->play.chain.link;
	}
	int chainAnyDue(int& scenes) override {
		scenes = lisiere::kScenes;
		return core::chainAnyDue(m_->play.chain);
	}
	int latchState() const override { return m_->play.arp[surface_->track].latch ? 1 : 0; }
	void latchToggle() override { surface_->setHold(surface_->track, !m_->play.arp[surface_->track].latch); }
#ifdef PUSHRACK_APP
	int appTarget(const core::ModTarget& t) const override {
		return t.ref >= pushlisiere::R_PLAY && t.ref < pushlisiere::R_PLAY + lisiere::PK_COUNT ? PLAY_PARAM + t.ref - pushlisiere::R_PLAY : -1;
	}
#endif
	int autoTarget(int encoder) const override {
		return surface_->tab() == core::TAB_MACHINE && surface_->sub() == pushlisiere::kSubPlay && encoder >= 0 && encoder < lisiere::PK_COUNT ? PLAY_PARAM + encoder : -1;
	}
	// (corrjeu) TEMP: kTempRef + pushlisiere's ref (track * kRefs + setting, R_PLAY + knob).
	static constexpr int kTempRef = 100000;
	static bool tempRange(int ref, float& lo, float& hi, bool& stepped) {
		const int p = ref % pushlisiere::kRefs;
		stepped = false;
		if (ref >= pushlisiere::R_PLAY) {
			const int k = ref - pushlisiere::R_PLAY;
			lo = lisiere::kPlayLo[k];
			hi = lisiere::kPlayHi[k];
			stepped = k == lisiere::PK_OCTAVE;
		}
		else if (p == pushlisiere::R_VOL || p == pushlisiere::R_PAN) {
			lo = p == pushlisiere::R_VOL ? 0.f : -1.f;
			hi = p == pushlisiere::R_VOL ? lisiere::kVolMax : 1.f;
		}
		else {
			lo = onde::params()[p].lo;
			hi = onde::params()[p].hi;
			stepped = onde::params()[p].stepped;
		}
		return hi > lo;
	}
	int tempTarget(int encoder) const override {
		const int ref = surface_->tempRef(encoder);
		float lo, hi;
		bool st;
		return ref >= 0 && tempRange(ref, lo, hi, st) ? kTempRef + ref : -1;
	}
	float* tempValue(int ref) const {
		const int t = ref / pushlisiere::kRefs, p = ref % pushlisiere::kRefs;
		return ref >= pushlisiere::R_PLAY ? &m_->play.v[ref - pushlisiere::R_PLAY] : p == pushlisiere::R_VOL ? &m_->now().vol[t] : p == pushlisiere::R_PAN ? &m_->now().pan[t] : &m_->slot(t).s.v[p];
	}
	float tempRead(int target) const override {
		float lo, hi;
		bool st;
		tempRange(target - kTempRef, lo, hi, st);
		return (*tempValue(target - kTempRef) - lo) / (hi - lo);
	}
	void tempWrite(int target, float x) override {
		const int ref = target - kTempRef, t = ref / pushlisiere::kRefs, p = ref % pushlisiere::kRefs;
		float lo, hi;
		bool st;
		tempRange(ref, lo, hi, st);
		float v = lo + (hi - lo) * x;
		if (st)
			v = std::round(v);
		if (ref >= pushlisiere::R_PLAY || p >= pushlisiere::R_VOL)
			*tempValue(ref) = v;
		else if (m_->slot(t).full)
			m_->edit(t, p, v);
	}
	int tempSteps(int target) const override {
		float lo, hi;
		bool st;
		tempRange(target - kTempRef, lo, hi, st);
		return st ? static_cast<int>(hi - lo + 0.5f) : 0;
	}
	void tempName(int target, char* out, size_t size) const override {
		const int ref = target - kTempRef;
		std::snprintf(out, size, "%s", ref >= pushlisiere::R_PLAY ? lisiere::kPlayNames[ref - pushlisiere::R_PLAY] : pushlisiere::Surface::nameOf(ref % pushlisiere::kRefs));
	}
	int macroStepNow() const override { return m_->seq[surface_->track].readStep(); }
	// (corrmod) Every setting of the table for the macros, the XL, the lanes.
	const core::ModTable* refTable() const override { return &pushlisiere::modTable(); }
	int refUnder(int encoder) const override { return surface_->modRef(encoder); }
	bool refGet(int ref, float& v) const override { return surface_->refGet(ref, v); }
	void refSet(int ref, float v) override { surface_->refSet(ref, v); }
	bool refDefault(int ref, float& v) const override {
		const int p = ref % pushlisiere::kRefs;
		v = ref >= pushlisiere::R_PLAY || p == pushlisiere::R_PAN ? 0.f : p == pushlisiere::R_VOL ? 1.f : p < onde::P_COUNT ? onde::params()[p].def : 0.f;
		return true;
	}
	int xlOwnTarget(int knob) const override {
		const int p = knob == 0 ? onde::filtP(0, onde::FP_CUTOFF) : knob == 1 ? onde::filtP(0, onde::FP_RESO) : static_cast<int>(onde::P_FXMIX);
		return xlRef(knob, surface_->track * pushlisiere::kRefs + p);
	}
	bool modKeptByBase() const override { return true; }
	bool modPassUnder(int encoder) const override {
		(void) encoder;
		return surface_->heldScene >= 0 || (surface_->clip && surface_->heldStep >= 0);
	}
	int macroStepHeld() const override { return surface_->clip ? surface_->heldStep : -1; }
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }
	bool modNoteNow(float& vel) override {
		const bool hit = m_->play.noteN != noteSeen_;
		noteSeen_ = m_->play.noteN;
		if (hit)
			vel = static_cast<float>(m_->play.lastVel[m_->play.lastTrack]) / 127.f;
		return hit;
	}
	bool modNotePitch(float& volts) override {
		volts = static_cast<float>(m_->play.lastKey[m_->play.lastTrack] - 60) / 12.f;
		return true;
	}
	// The steps of the track chosen, to and from the other machines (Duplicate + Clip).
	bool stepsHas() const override { return true; }
	void stepsAbort() override { surface_->dupStep = -1; }
#ifdef PUSHRACK_APP
	int appPlaying() const override { return m_->seq[surface_->track].readStep(); }
	bool appSeqOff() const override { return m_->play.halted; }  // (lot36)
	void appSeqOn() override { m_->play.halted = false; }
	appcore::NoteGrid appNotes() const override { return {48 + 12 * surface_->octave[surface_->track], push::kPadRows, pushlisiere::kRowDegrees}; }
	int appTracks() const override { return pushlisiere::kTracks; }
	int appTrack() const override { return surface_->track; }
	void appTrackPick(int t) override { surface_->selectTrack(t); }
	void appTrackName(int t, char* out, size_t size) const override {
		std::snprintf(out, size, "%d  %.12s", t + 1, m_->slot(t).full ? m_->slot(t).name : "no sound");
	}
#endif
	core::StepTarget stepsTarget() const override {
		return atelier::seqClipTarget();
	}
	bool stepsCopy(core::StepClip& out, char* why, size_t whySize) override {
		const atelier::Seq& q = m_->seq[surface_->track];
		if (!q.now().any() && !out.edit) {
			std::snprintf(why, whySize, "no steps on track %d", surface_->track + 1);
			return false;
		}
		atelier::seqClipOut(q.now(), q.rate, out);
		return true;
	}
	bool stepsPaste(const core::StepClip& in, char* why, size_t whySize) override {
		if (in.empty()) {
			std::snprintf(why, whySize, "nothing to paste");
			return false;
		}
		atelier::Pattern p;
		atelier::seqClipIn(in, p, &m_->seq[surface_->track].now());
		surface_->keep("steps pasted");
		surface_->writeNotes(surface_->track, m_->cur, p, !in.edit);
		if (!in.edit)
			surface_->heldStep = surface_->dupStep = -1;
		return true;
	}
	// (souris) Copy, Paste, Double, Clear pattern, or the track alone (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN | core::PC_TRACK; }
	int patternTrack() const override { return surface_->track; }
	void patternTrackName(int t, char* out, size_t size) const override { std::snprintf(out, size, "track %d", t + 1); }
	int patternCopied(bool track) const override {
		return track ? core::patternBoard<pushlisiere::TrackWhole>().steps() : core::patternBoard<pushlisiere::PatternWhole>().steps();
	}
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override { return pushlisiere::patternDo(*surface_, a, said, size); }
	bool playDirHas() const override { return true; }  // (corrjeu, M9) DIRECTION
	bool soundInitHas() const override { return true; }  // INIT: Delete + Browse
#ifdef PUSHRACK_APP
	void appStartOne() override {
		surface_->keep("Start this track again");
		m_->startTracks(surface_->track);
	}
	void appStartAgain() override {
		surface_->keep("Start again");
		m_->clearScene(m_->cur, surface_->barLen());
		m_->startTracks();
	}
#endif
	void soundInit() override { surface_->initTrack(surface_->track); }
	int rackStyleCount() const override { return atelier::kStyles; }
	const char* rackStyleName(int i) const override { return atelier::kStyleNames[i]; }
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }
	void liveTurn(int slot, int delta, bool fine) override { surface_->liveEncoder(slot, delta, fine); }
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override { return surface_->liveColumn(slot, name, ns, value, vs); }
	int trackMuteCount() const override { return lisiere::kTracks; }
	uint32_t trackMutes() const override { return m_->now().mutes; }
	void trackMuteTake(int t, bool now) override { surface_->muteTake(t, now); }
	// The bank is ATELIER's: the same files, both ways (the selected track's sound).
	const char* userFolder() const override { return "Atelier"; }
	const char* browseUserEmpty() const override { return "no sound saved: make one in ATELIER, then User"; }
	void userCapture() override { bankOut_ = m_->slot(surface_->track); }
	json_t* userEncode() override {
		if (!bankOut_.full)
			return nullptr;
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Atelier"));
		slotToJson(rootJ, bankOut_);
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* m = json_object_get(rootJ, "machine");
		if (!json_is_string(m) || std::strcmp(json_string_value(m), "Atelier") || !json_is_array(json_object_get(rootJ, "params")))
			return false;
		bankIn_ = lisiere::Slot();
		slotFromJson(rootJ, bankIn_);
		return true;
	}
	bool userLoading(const char* name) override {
		if (name && name[0])
			bankIn_.setName(name);
		return true;  // LISIERE's own Undo
	}
	void userApply() override {
		const int track = userBank_.incomingTrack();
		const int t = track >= 0 && track < 4 ? track : surface_->track;
		surface_->soundIn(t, bankIn_, "Browse", "");
	}

	void onFocusChanged(bool f) override {
		if (!f) {
			ctx_.shift = false;  // let go elsewhere, or not
			surface_->releaseAll();
		}
	}
	void context() {
		ctx_.scale = &scale();
		ctx_.root = root();
		ctx_.running = running();
		ctx_.swing = transport().swing.load(std::memory_order_relaxed);
	}
	void onPushEvent(const PushEvent& e) override {
		bounceSync();
		context();
		if (e.type == PushEvent::Type::Button && e.button == push::Button::Shift)
			ctx_.shift = e.down;
		surface_->running = ctx_.running;
		const uint32_t undoWas = m_->stamp;
		const int redoWas = m_->redoN;
		surface_->onEvent(e, ctx_);
		if (e.type == PushEvent::Type::Encoder && m_->dropIdle(undoWas, redoWas)) {  // (corr3) at its end: no empty entry
			surface_->runLeft = 0.f;
			surface_->stepKept = false;
		}
	}
	void onTick(int64_t tick) override {
		bounceSync();
		context();
		for (int t = 0; t < lisiere::kTracks; t++) {  // (corrjeu, M9) DIRECTION
			m_->seq[t].dir = playDir();
			m_->seq[t].dirSalt = 0xA7u + static_cast<uint32_t>(t);
		}
		surface_->tick(tick, ctx_);
	}
	void takeIncoming() {
		if (!incomingFull_.load(std::memory_order_acquire))
			return;
		surface_->takeState(incoming_);
		incomingFull_.store(false, std::memory_order_release);
	}
	void processAudio(const ProcessArgs& args) override {
		if (--block_ <= 0) {
			block_ = lisiere::kBlock;
			takeIncoming();
			context();
			if (wasRunning_ && !ctx_.running)
				surface_->transportStopped();
			wasRunning_ = ctx_.running;
			surface_->running = ctx_.running;
			m_->bpm = transport().bpm.load(std::memory_order_relaxed);
			m_->play.swing = ctx_.swing;
			bothWays(PLAY_PARAM, m_->play.v, syncedPlay_, lisiere::PK_COUNT);
			bothWays(MODAMT_PARAM, surface_->mod.a.amount, syncedAmt_, core::kModIns);
			m_->play.deaf = frozen_ || notesOff.load(std::memory_order_relaxed);
			if (const uint8_t dry = muteDry_.exchange(0, std::memory_order_acq_rel)) {
				freezeThaw(core::FZW_BUTTON);  // (corrlis) the tape held the track
				m_->turnMutes(static_cast<uint8_t>(dry & ~m_->now().mutes));
				m_->muteWait &= static_cast<uint8_t>(~dry);
				m_->play.cutAsk.fetch_or(dry, std::memory_order_acq_rel);
			}
			for (int t = 0; t < lisiere::kTracks; t++) {
				const int n = inputs[GATE_INPUT + t].isConnected() ? std::min(4, inputs[GATE_INPUT + t].getChannels()) : 0;
				for (int c = 0; c < 4; c++)
					if (c < n || surface_->cv[t][c].key >= 0)
						surface_->jackKey(t, c, inputs[VOCT_INPUT + t].getPolyVoltage(c), c < n ? inputs[GATE_INPUT + t].getVoltage(c) : 0.f, ctx_);
			}
			surface_->advance(lisiere::kBlock * args.sampleTime);
			if (surface_->panelMake)
				surface_->takePanelMake(ctx_);
			surface_->cvOutputs();
			for (int o = 0; o < core::kCvOuts; o++)
				outputs[CVOUT_OUTPUT + o].setVoltage(surface_->cvOut[o]);
			const int next = patterns.queued.load(std::memory_order_relaxed);  // a rack scene that waits for its bar: its sounds made now
			m_->soon = next >= 0 && next < lisiere::kScenes && next != m_->cur ? next : surface_->chainNext();
		}
		if (--editorCountdown_ <= 0) {
			editorCountdown_ = static_cast<int>(args.sampleRate / 30.f);
			surface_->publishEditor();
#ifdef PUSHRACK_APP
			surface_->publishSteps(root());
#endif
		}
		pushlisiere::Surface& s = *surface_;
		s.mod.lfoNow = s.routeLfo.advance(args.sampleTime, m_->bpm);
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
		core::NoteFrame given;
		const bool driven = takeNotes(args, inputs[GATE_INPUT + s.receiver()].isConnected(), false, given);
		bounceSync();  // (a note that comes thaws: it plays on the machine)
		s.linkNotes(driven, given, ctx_);
		float out[lisiere::kTracks][2] = {};
		float l = 0.f, r = 0.f;
		if (!frozen_) {
			m_->duckIn = m_->ducks() ? core::SidechainBus::get().read(args.frame) : 0.f;  // (corrlis)
			m_->process(out);
			float dip = 0.f;
			for (int t = 0; t < lisiere::kTracks; t++)
				dip = std::max(dip, m_->tr[t].duckDose > 0.f ? m_->tr[t].duck.taken() : 0.f);
			duckReport_(id, args.frame, dip);
			l = m_->roomL;
			r = m_->roomR;
		}
		else if (--m_->count <= 0) {
			m_->count = lisiere::kBlock;
			m_->block();
		}
		for (int t = 0; t < lisiere::kTracks; t++) {
			outputs[TRACK_OUTPUT + 2 * t].setVoltage(out[t][0]);
			outputs[TRACK_OUTPUT + 2 * t + 1].setVoltage(out[t][1]);
			l += out[t][0];
			r += out[t][1];
		}
		const float g = kMix * params[LEVEL_PARAM].getValue();
		l *= g;
		r *= g;
		outputs[OUT_L_OUTPUT].setVoltage(l);
		outputs[OUT_R_OUTPUT].setVoltage(r);
		shareAudio(args, l, r, outputs[OUT_L_OUTPUT].isConnected() || outputs[OUT_R_OUTPUT].isConnected());
	}
	/// A Rack param and the surface's own value, whichever moved.
	void bothWays(int first, float* here, float* synced, int n) {
		for (int i = 0; i < n; i++) {
			const float p = params[first + i].getValue();
			if (p != synced[i])
				here[i] = synced[i] = p;
			else if (here[i] != synced[i]) {
				params[first + i].setValue(here[i]);
				synced[i] = here[i];
			}
		}
	}
	void render(core::Canvas& c) override {
		surface_->render(c, ctx_);
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}

	// --- the patch (UI thread) --------------------------------------------------------------------
	void slotToJson(json_t* rootJ, const lisiere::Slot& s) const {
		atelier::writeSound(rootJ, [&](const atelier::Sound& x, int k) { return m_->paths.at(x.user[k]); }, s.s, s.style, s.family, s.seed);
		const std::string smp = m_->paths.at(s.sample);
		if (!smp.empty())
			json_object_set_new(rootJ, "sample", json_string(smp.c_str()));
		if (s.name[0])
			json_object_set_new(rootJ, "name", json_string(s.name));
	}
	void slotFromJson(json_t* rootJ, lisiere::Slot& s) {
		int style = 0, family = 0;
		uint32_t seed = 1;
		atelier::readSound(rootJ, [&](const std::string& p) { return m_->paths.intern(p); }, s.s, style, family, seed);
		s.style = static_cast<uint8_t>(style);
		s.family = static_cast<uint8_t>(family);
		s.seed = seed;
		json_t* smp = json_object_get(rootJ, "sample");
		s.sample = json_is_string(smp) ? m_->paths.intern(json_string_value(smp)) : static_cast<int16_t>(0);
		s.full = 1;
		s.nameOfKind();
		json_t* n = json_object_get(rootJ, "name");
		if (json_is_string(n) && json_string_value(n)[0])
			s.setName(json_string_value(n));
	}
	/// The scenes as they are, whole (between two changes of the audio thread).
	void copyState(State& s) {
		if (incomingFull_.load(std::memory_order_acquire)) {  // read, not taken yet: the patch is that
			for (int i = 0; i < lisiere::kScenes; i++)
				s.sc[i] = incoming_.sc[i];
			for (int i = 0; i < lisiere::kTracks * lisiere::kScenes; i++)
				s.pat[i] = incoming_.pat[i];
			s.cur = incoming_.cur;
			s.eco = incoming_.eco;
			s.play = incoming_.play;
			s.track = incoming_.track;
			s.target = incoming_.target;
			s.style = incoming_.style;
			s.mutAmt = incoming_.mutAmt;
			s.drawLaw = incoming_.drawLaw;
			std::memcpy(s.handLen, incoming_.handLen, sizeof(s.handLen));
			s.sendTo = incoming_.sendTo;
			s.zones = incoming_.zones;
			std::copy(incoming_.octave, incoming_.octave + lisiere::kTracks, s.octave);
			return;
		}
		s.track = surface_->track;
		s.target = surface_->target;
		s.style = surface_->style;
		s.mutAmt = surface_->mutAmt;
		s.drawLaw = surface_->drawLaw;
		std::memcpy(s.handLen, surface_->handLen, sizeof(s.handLen));
		s.sendTo = surface_->sendTo;
		s.zones = surface_->zones;
		std::copy(surface_->octave, surface_->octave + lisiere::kTracks, s.octave);
		for (int tries = 0; tries < 200; tries++) {
			const uint32_t n = m_->edition.load(std::memory_order_acquire);
			for (int i = 0; i < lisiere::kScenes; i++) {
				s.sc[i] = m_->scenes[i];
				for (int t = 0; t < lisiere::kTracks; t++)
					s.pat[t * lisiere::kScenes + i] = m_->seq[t].pat[i];
			}
			s.cur = m_->cur;
			s.eco = m_->eco;
			m_->play.save(s.play);
			std::atomic_thread_fence(std::memory_order_acquire);
			if (!(n & 1u) && m_->edition.load(std::memory_order_relaxed) == n)
				return;
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
	}
	json_t* dataToJson() override {
		State s;
		copyState(s);
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "scene", json_integer(s.cur));
		json_object_set_new(rootJ, "track", json_integer(s.track));
		json_object_set_new(rootJ, "eco", json_boolean(s.eco));
		json_object_set_new(rootJ, "newDoes", json_integer(s.target));
		json_object_set_new(rootJ, "style", json_integer(s.style));
		json_object_set_new(rootJ, "mutAmt", json_real(s.mutAmt));
		if (s.drawLaw > atelier::kDrawLaw1)  // (1.6) absent: law 1
			json_object_set_new(rootJ, "drawLaw", json_integer(s.drawLaw));
		uint32_t own[lisiere::kTracks] = {}, some = 0;  // the lines whose length was chosen by hand, a bit a scene
		for (int t = 0; t < lisiere::kTracks; t++)
			for (int i = 0; i < lisiere::kScenes; i++)
				some |= own[t] |= s.handLen[t][i] == s.pat[t * lisiere::kScenes + i].len ? 1u << i : 0u;
		if (some) {
			json_t* o = json_array();
			for (uint32_t x : own)
				json_array_append_new(o, json_integer(x));
			json_object_set_new(rootJ, "ownLen", o);
		}
		json_t* list = json_array();
		for (int i = 0; i < lisiere::kScenes; i++) {
			const lisiere::Scene& sc = s.sc[i];
			if (!sc.used) {
				json_array_append_new(list, json_null());
				continue;
			}
			json_t* o = json_object();
			json_object_set_new(o, "mutes", json_integer(sc.mutes));
			json_t* tracks = json_array();
			for (int t = 0; t < lisiere::kTracks; t++) {
				json_t* k = json_object();
				json_object_set_new(k, "vol", json_real(sc.vol[t]));
				json_object_set_new(k, "pan", json_real(sc.pan[t]));
				if (sc.duck[t] > 0.f || sc.duckRel[t] != core::kDuckUnderRelease) {  // (corrlis) absent: no duck
					json_object_set_new(k, "duck", json_real(sc.duck[t]));
					json_object_set_new(k, "duckRel", json_real(sc.duckRel[t]));
				}
				json_object_set_new(k, "rate", json_integer(sc.rate[t]));
				json_object_set_new(k, "transpose", json_integer(sc.transpose[t]));
				if (sc.s[t].full) {
					json_t* snd = json_object();
					slotToJson(snd, sc.s[t]);
					json_object_set_new(k, "sound", snd);
				}
				json_array_append_new(tracks, k);
			}
			json_object_set_new(o, "tracks", tracks);
			json_array_append_new(list, o);
		}
		json_object_set_new(rootJ, "scenes", list);
		json_t* seqs = json_array();
		auto q = std::make_unique<atelier::Seq>();
		for (int t = 0; t < lisiere::kTracks; t++) {
			for (int i = 0; i < lisiere::kScenes; i++)
				q->pat[i] = s.pat[t * lisiere::kScenes + i];
			json_array_append_new(seqs, json_string(q->write().c_str()));
		}
		json_object_set_new(rootJ, "seqs", seqs);
		// The arpeggiators and chords, the chain (absent: off, none), the jacks.
		json_t* keys = json_array();
		for (int t = 0; t < lisiere::kTracks; t++) {
			char b[64];
			s.play.arp[t].write(b, sizeof(b));
			json_t* k = json_object();
			json_object_set_new(k, "arp", json_string(b));
			json_object_set_new(k, "chord", json_integer(s.play.chord[t]));
			json_array_append_new(keys, k);
		}
		json_object_set_new(rootJ, "keys", keys);
		if (s.play.recv)  // absent: the track shown
			json_object_set_new(rootJ, "notesIn", json_integer(s.play.recv));
		{
			core::SceneChain<lisiere::kScenes> ch;
			for (int i = 0; i < lisiere::kScenes; i++)
				ch.link[i] = s.play.chain[i];
			char b[core::kChainTextMax];
			ch.toText(b, sizeof(b));
			if (b[0])
				json_object_set_new(rootJ, "sceneChain", json_string(b));
		}
		json_object_set_new(rootJ, "sendTo", json_integer(s.sendTo));
		json_object_set_new(rootJ, "zones", json_boolean(s.zones));
		json_t* oct = json_array();
		for (int o : s.octave)
			json_array_append_new(oct, json_integer(o));
		json_object_set_new(rootJ, "octaves", oct);
		jacksToJson(rootJ);
		return rootJ;
	}
	/// `incoming_`: Rack holds the engine's lock here and in onReset, the audio thread is not taking it.
	void dataFromJson(json_t* rootJ) override {
		State& s = incoming_;
		incomingFull_.store(false);
		auto geti = [](json_t* j, const char* key, int def, int lo, int hi) {
			json_t* x = json_object_get(j, key);
			return math::clamp(json_is_number(x) ? static_cast<int>(json_number_value(x)) : def, lo, hi);
		};
		auto getf = [](json_t* j, const char* key, float def, float lo, float hi) {
			json_t* x = json_object_get(j, key);
			return math::clamp(json_is_number(x) ? static_cast<float>(json_number_value(x)) : def, lo, hi);
		};
		s.cur = geti(rootJ, "scene", 0, 0, lisiere::kScenes - 1);
		s.track = geti(rootJ, "track", 0, 0, lisiere::kTracks - 1);
		s.target = geti(rootJ, "newDoes", 0, 0, pushlisiere::T_COUNT - 1);
		s.style = geti(rootJ, "style", onde::ST_PSY, 0, atelier::kStyles - 1);
		s.mutAmt = getf(rootJ, "mutAmt", 0.3f, 0.05f, 1.f);
		s.eco = json_is_true(json_object_get(rootJ, "eco"));
		json_t* list = json_object_get(rootJ, "scenes");
		for (int i = 0; i < lisiere::kScenes; i++) {
			lisiere::Scene& sc = s.sc[i];
			sc = lisiere::Scene();
			json_t* o = json_array_get(list, i);
			if (!json_is_object(o))
				continue;
			sc.used = 1;
			sc.mutes = static_cast<uint8_t>(geti(o, "mutes", 0, 0, 15));
			json_t* tracks = json_object_get(o, "tracks");
			for (int t = 0; t < lisiere::kTracks; t++) {
				json_t* k = json_array_get(tracks, t);
				sc.vol[t] = getf(k, "vol", 1.f, 0.f, lisiere::kVolMax);
				sc.pan[t] = getf(k, "pan", 0.f, -1.f, 1.f);
				sc.duck[t] = getf(k, "duck", 0.f, 0.f, 1.f);
				sc.duckRel[t] = getf(k, "duckRel", core::kDuckUnderRelease, 0.f, 1.f);
				sc.rate[t] = static_cast<uint8_t>(geti(k, "rate", 1, 0, atelier::kRates - 1));
				sc.transpose[t] = static_cast<int8_t>(geti(k, "transpose", 0, -24, 24));
				json_t* snd = json_object_get(k, "sound");
				if (json_is_array(json_object_get(snd, "params")))
					slotFromJson(snd, sc.s[t]);
			}
		}
		s.sc[s.cur].used = 1;
		json_t* seqs = json_object_get(rootJ, "seqs");
		auto q = std::make_unique<atelier::Seq>();
		for (int t = 0; t < lisiere::kTracks; t++) {
			q->read(json_string_value(json_array_get(seqs, t)));
			for (int i = 0; i < lisiere::kScenes; i++)
				s.pat[t * lisiere::kScenes + i] = q->pat[i];
		}
		s.drawLaw = geti(rootJ, "drawLaw", atelier::kDrawLaw1, atelier::kDrawLaw1, atelier::kDrawLawLast);  // (1.6)
		for (int t = 0; t < lisiere::kTracks; t++) {
			const json_int_t own = json_integer_value(json_array_get(json_object_get(rootJ, "ownLen"), t));
			for (int i = 0; i < lisiere::kScenes; i++)
				s.handLen[t][i] = own >> i & 1 ? static_cast<uint8_t>(s.pat[t * lisiere::kScenes + i].len) : 0;
		}
		s.play = lisiere::PlaySet();
		json_t* keys = json_object_get(rootJ, "keys");
		for (int t = 0; t < lisiere::kTracks; t++) {
			json_t* k = json_array_get(keys, t);
			s.play.arp[t].read(json_string_value(json_object_get(k, "arp")));
			s.play.chord[t] = static_cast<uint8_t>(geti(k, "chord", 0, 0, lisiere::kChords - 1));
		}
		s.play.recv = static_cast<uint8_t>(geti(rootJ, "notesIn", 0, 0, lisiere::kTracks));
		{
			core::SceneChain<lisiere::kScenes> ch;
			ch.fromText(json_string_value(json_object_get(rootJ, "sceneChain")), core::kChainBarsMax);
			for (int i = 0; i < lisiere::kScenes; i++)
				s.play.chain[i] = ch.link[i];
		}
		s.sendTo = geti(rootJ, "sendTo", 0, 0, 1);
		s.zones = json_is_true(json_object_get(rootJ, "zones"));
		for (int t = 0; t < lisiere::kTracks; t++) {
			json_t* o = json_array_get(json_object_get(rootJ, "octaves"), t);
			s.octave[t] = json_is_integer(o) ? math::clamp(static_cast<int>(json_integer_value(o)), -3, 3) : 0;
		}
		jacksFromJson(rootJ);
		incomingFull_.store(true, std::memory_order_release);
	}
	void jacksToJson(json_t* rootJ) {
		const core::ModTable& mt = pushlisiere::modTable();
		const pushlisiere::Surface& s = *surface_;
		json_t* in = json_array();
		for (int i = 0; i < core::kModIns; i++) {
			json_t* e = json_object();
			const char* key = s.mod.targetKey(i, mt);
			json_object_set_new(e, "target", key[0] ? json_string(key) : json_null());
			json_array_append_new(in, e);
		}
		json_object_set_new(rootJ, "modIn", in);
		json_t* out = json_array();
		for (int o = 0; o < core::kCvOuts; o++) {
			json_t* e = json_object();
			const char* key = s.mod.sourceKey(o, mt);
			json_object_set_new(e, "source", key[0] ? json_string(key) : json_null());
			json_array_append_new(out, e);
		}
		json_object_set_new(rootJ, "cvOut", out);
		facade::modRoutesToJson(rootJ, s.mod, mt);
		if (!s.routeLfo.isDefault())
			json_object_set_new(rootJ, "modLfo", json_integer(s.routeLfo.pack()));
		json_object_set_new(rootJ, "live", facade::liveToJson(s.liveSet, mt));
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(s.editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(s.editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(s.editor.panelElement.load()));
		json_object_set_new(rootJ, "editor", ed);
	}
	void jacksFromJson(json_t* rootJ) {
		const core::ModTable& mt = pushlisiere::modTable();
		pushlisiere::Surface& s = *surface_;
		json_t* in = json_object_get(rootJ, "modIn");
		for (int i = 0; i < core::kModIns; i++) {
			json_t* key = json_object_get(json_array_get(in, i), "target");
			s.mod.setTargetKey(i, mt, json_is_string(key) ? json_string_value(key) : "");
		}
		json_t* out = json_object_get(rootJ, "cvOut");
		for (int o = 0; o < core::kCvOuts; o++) {
			json_t* key = json_object_get(json_array_get(out, o), "source");
			s.mod.setSourceKey(o, mt, json_is_string(key) ? json_string_value(key) : "");
		}
		facade::modRoutesFromJson(rootJ, s.mod, mt);
		json_t* lfo = json_object_get(rootJ, "modLfo");
		s.routeLfo.unpack(lfo ? static_cast<int>(json_integer_value(lfo)) : core::ModLfo().pack());
		facade::liveFromJson(json_object_get(rootJ, "live"), s.liveSet, mt);
		json_t* ed = json_object_get(rootJ, "editor");
		s.editor.follow.store(!ed || json_is_true(json_object_get(ed, "follow")));
		s.editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		s.editor.panelElement.store(ed ? math::clamp(static_cast<int>(json_integer_value(json_object_get(ed, "element"))), 0, lisiere::kTracks - 1) : 0);
	}
	void onReset() override {
		Instrument::onReset();
		State& s = incoming_;
		incomingFull_.store(false);
		for (int i = 0; i < lisiere::kScenes; i++)
			s.sc[i] = lisiere::Scene();
		s.sc[0].used = 1;
		for (int i = 0; i < lisiere::kTracks * lisiere::kScenes; i++) {
			s.pat[i] = atelier::Pattern();
			s.pat[i].len = pushlisiere::Surface::barLen();
		}
		s.cur = s.track = 0;
		s.target = pushlisiere::T_NOTES;
		s.style = onde::ST_PSY;
		s.mutAmt = 0.3f;
		s.drawLaw = atelier::kDrawLawLast;  // (1.6) Initialize = a new LISIERE
		std::memset(s.handLen, 0, sizeof(s.handLen));
		s.eco = false;
		s.play = lisiere::PlaySet();
		s.sendTo = 0;
		s.zones = false;
		std::fill(s.octave, s.octave + lisiere::kTracks, 0);
		surface_->mod.a.clear();
		surface_->mod.learning = -1;
		surface_->routeLfo.unpack(core::ModLfo().pack());
		surface_->liveSet.a.clear();
		surface_->liveSet.learning = -1;
		incomingFull_.store(true, std::memory_order_release);
	}
};

#include "../facades/LisiereFacade.hpp"

Model* modelLisiere = createModel<Lisiere, LisiereWidget>("Lisiere");
