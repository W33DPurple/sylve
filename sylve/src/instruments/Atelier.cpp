// Push ATELIER (lot1512 atelier) — the sound-design machine of ONDE, inside
// Rack, played from the Push.
//
// The Rack side only: the worker thread, the outputs, Core's sound with no
// cable (shareAudio), the clock, the patch JSON and the panel. The machine is
// machines/atelier/ (Rack-free, tested): Atelier.hpp (the sound, its gestures,
// its Undo and history), Seq.hpp (the sequencer), PushAtelier.hpp (the Push).
//
// THE THREADS: the audio thread plays the engine and the surface, and posts
// every gesture into a lock-free queue; the worker (a thread of this module,
// every 2 ms) serves them — GEN renders 0.4 s of sound to match its level,
// RENDER writes a WAV, SEND posts on onde::SendBus — and publishes the sound
// back (a triple buffer). The patch (UI thread) takes the worker's mutex,
// never the audio thread's: nothing on the audio thread waits or allocates.
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/SeedSeen.hpp"
#include "../core/Sidechain.hpp"  // (corrlis) DUCK
#include "../core/MasterInsert.hpp"  // (1.4) BLEND: TAKE
#include "../machines/confluence/Library.hpp"  // (1.4) BLEND: any file it can read
#include "../machines/luciole/Pictures.hpp"  // (1.6) IMAGE: the PNG and the JPG
#include "../facades/LiveMenu.hpp"
#include "../facades/ModMenu.hpp"
#include "../machines/atelier/SeqClip.hpp"  // (corrjeu, M10)
#include "../machines/atelier/PushAtelier.hpp"
#include "../machines/atelier/AtelierPattern.hpp"
#include "../machines/atelier/SoundBus.hpp"   // (lisiere) whole sounds to and from LISIERE
#include "../machines/atelier/SoundJson.hpp"  // (lisiere) moved out of here

#include <chrono>
#include <memory>
#include <thread>
#include <condition_variable>

using namespace push;

namespace foret {
std::string sampleDocumentsFolder();  // SampleFolders.cpp: Windows' Documents (lot2012 atelier3: USER 1-8)
}

struct Atelier : Instrument {
	core::DuckReport duckReport_;  // (lot22) "+M" in Core
	enum ParamId { LEVEL_PARAM, ENUMS(MODAMT_PARAM, core::kModIns), NUM_PARAMS };
	enum InputId { ENUMS(MOD_INPUT, core::kModIns), NUM_INPUTS };
	enum OutputId { OUT_L_OUTPUT, OUT_R_OUTPUT, ENUMS(CVOUT_OUTPUT, core::kCvOuts), NUM_OUTPUTS };
	enum LightId { NUM_LIGHTS };

	std::unique_ptr<atelier::Atelier> at_;
	std::unique_ptr<pushatelier::Surface> surface_;
	std::thread worker_;
	std::condition_variable servedChanges_;
	std::atomic<bool> quit_{false};
	std::atomic<bool> firstGen_{true};  // a new module: a GEN of its own (a patch read cancels it)
	uint32_t backSeen_ = atelier::SoundBus::get().now(atelier::SoundBus::TO_ATELIER);  // (lisiere) the worker's
	atelier::Parcel back_;
	int block_ = 0;
	bool wasRunning_ = false;
	bool bounceSeen_ = false;  // (corrlis) BOUNCE: the sound on the tape (Atelier::soundKey)
	uint32_t bounceKey_ = 0;
	machine::Context ctx_;
	/// The panel's menu (UI thread) -> the audio thread: 0 GEN, 1 MUTATE, 2 LIBERTE, 3 SEND, 4 RENDER.
	std::atomic<int> askAction{-1};
	float syncedAmt_[core::kModIns] = {};  // the MOD trims as last read (the panel <-> the surface)
	int editorCountdown_ = 0;
	uint32_t noteSeen_ = 0;
	bool allSeedBits_ = true;  // older sessions paired even and odd rack seeds
	core::SeedSeen rackSeen_;  // (1.6) a seed of before given back on Session: the draws it gave then

	Atelier() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(LEVEL_PARAM, 0.f, 2.f, 1.f, "Level", " %", 0.f, 100.f);
		configOutput(OUT_L_OUTPUT, "Left (Push Core hears ATELIER with no cable)");
		configOutput(OUT_R_OUTPUT, "Right");
		for (int i = 0; i < core::kModIns; i++) {
			configParam(MODAMT_PARAM + i, -1.f, 1.f, core::kModAmountDefault, string::f("MOD %d amount", i + 1), " %", 0.f, 100.f);
			configInput(MOD_INPUT + i, string::f("MOD %d: added to the setting chosen (right click, or MOD CV IN on the Push)", i + 1));
		}
		for (int o = 0; o < core::kCvOuts; o++)
			configOutput(CVOUT_OUTPUT + o, string::f("CV OUT %d: the source chosen (right click, or MOD CV OUT on the Push)", o + 1));
		at_ = std::make_unique<atelier::Atelier>();
		surface_ = std::make_unique<pushatelier::Surface>();
		surface_->at = at_.get();
		surface_->drawLaw = atelier::kDrawLawLast;  // (1.6) a new ATELIER: the draws of now, written in the patch
		for (int i = 0; i < core::kModIns; i++)
			surface_->mod.a.amount[i] = syncedAmt_[i] = core::kModAmountDefault;
		surface_->dice = rack::random::u32() | 1u;
		at_->seed = rack::random::u32() | 1u;
		at_->renderDir = asset::user("PushRack/atelier");
		at_->sendWhole = atelier::postWhole;  // (lisiere)
		// (1.4) BLEND: the renders, then the samples; any file CONFLUENCE can read
		const std::string docs = foret::sampleDocumentsFolder();
		at_->blend.roots = {at_->renderDir, asset::user("PushRack/Samples")};
		if (!docs.empty()) at_->blend.roots.push_back(system::join(docs, "PushRack", "Samples"));
		at_->blend.roots.push_back(asset::plugin(pluginInstance, "res/samples"));
		at_->blend.read = [](const std::string& path, float rate, core::blend::Sound& out, std::string& why) {
			confluence::Track t;
			if (!confluence::decodeFile(path, rate, t, why)) return false;
			const size_t n = std::min(static_cast<size_t>(t.frames), static_cast<size_t>(atelier::Blender::kMostSeconds * rate));
			out.l.resize(n), out.r.resize(n);
			for (size_t i = 0; i < n; i++) out.l[i] = t.pcm[2 * i] * t.scale, out.r[i] = t.pcm[2 * i + 1] * t.scale;
			return true;
		};
		at_->image.read = [](const std::string& path, atelier::Imager::Raw& out, std::string& why) {  // (1.6)
			static const std::atomic<bool> never{false};
			const std::shared_ptr<luciole::Picture> p = luciole::pictures::read(path, 512, never, why);
			if (!p) return false;
			out.w = p->w, out.h = p->h, out.rgba = p->rgba;
			return true;
		};
		at_->setSampleRate(APP && APP->engine ? APP->engine->getSampleRate() : 48000.f);
		worker_ = std::thread([this]() { work(); });
	}
	~Atelier() override {
		quit_.store(true);
		if (worker_.joinable())
			worker_.join();
	}
	/// (corr 2212) Nothing thrown leaves the thread (no memory left: Rack closed).
	void work() {
		while (!quit_.load(std::memory_order_acquire)) {
			try {
				workLoop();
			}
			catch (const std::exception& e) {
				WARN("PushRack ATELIER: %s", e.what());
				std::this_thread::sleep_for(std::chrono::milliseconds(200));
			}
		}
	}
	void workLoop() {
		system::createDirectories(at_->renderDir);  // RENDER's folder (the worker's disk, never the audio thread's)
		while (!quit_.load(std::memory_order_acquire)) {
			if (firstGen_.load()) {
				std::lock_guard<std::mutex> lock(at_->bench);
				if (!firstGen_.exchange(false))
					continue;
				at_->gen(at_->style, at_->family, at_->seed, 0.f, atelier::GenSet(), atelier::kDrawLawLast);
				at_->histN = 0;  // the sound it starts with: no gesture of the player
				at_->undo.clear();
			}
			if (atelier::SoundBus::get().take(atelier::SoundBus::TO_ATELIER, backSeen_, id, back_)) {  // (lisiere) RETURN; (1.7) another ATELIER's SEND
				std::lock_guard<std::mutex> lock(at_->bench);
				atelier::takeParcel(*at_, back_);
			}
			at_->service();
			servedChanges_.notify_all();
			std::this_thread::sleep_for(std::chrono::milliseconds(2));
		}
		at_->dropSends();  // (1.7)
		while (at_->rendering)  // the machine leaves: the file asked for is finished
			at_->service();
	}
	// --- (lot2012 atelier3) USER 1-8: the folders of the shelf, its copies in the patch -----------
	void onAdd(const AddEvent& e) override {
		Instrument::onAdd(e);
		at_->shelf->setDocuments(foret::sampleDocumentsFolder());
		at_->shelf->setFactory(asset::plugin(pluginInstance, "res/wavetables"));  // the twelve of the plugin
		at_->shelf->setStore(getPatchStorageDirectory());
	}
	/// Saving the patch: a copy of each file in its storage, as RACINE's.
	void onSave(const SaveEvent& e) override {
		Instrument::onSave(e);
		at_->shelf->save(at_->shelf->anything() ? createPatchStorageDirectory() : getPatchStorageDirectory());
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Instrument::onSampleRateChange(e);
		at_->setSampleRate(e.sampleRate);
	}

	// --- Instrument -------------------------------------------------------------------------------
	const char* pushName() const override { return "Atelier"; }
	// (souris) The notes of CHANT, of CHORDS beside it, of a machine it follows (Surface::linkNotes).
	int linkVoices() const override { return core::kLinkVoices; }
	/// (1.7) SEND of another ATELIER: its whole sound, in place of this one.
	int sendPlaces() const override { return 1; }
	void sendPlace(int, core::SendPlace& p) const override { p.set(core::kSendOpen, onde::SEND_ATELIER, core::SW_WHOLE, "ITS SOUND", 0, ""); }
	const char* linkTag() const override { return "ATEL"; }
	PushColor pushColor() const override { return PushColor::Orchid; }
	ButtonColor slotColor() const override { return ButtonColor::Red; }
	/// (atelier6) Record writes its own pattern, Double doubles it (before: None, both dead here).
	core::RecordMode recordMode() const override { return core::RecordMode::Own; }
	const char* rateAbsent() const override { return "its sequencer has its own RATE (SEQ)"; }
	int ownDevicePages() const override { return 1 + pushatelier::kDevPages; }
	int ownDevicePageShown() const override { return surface_->devPage; }
	void ownDevicePage(int page) override { surface_->devicePage(page); }
	const core::TabSet* deviceTabs() const override { return &pushatelier::kTabs; }
	const char* subPageNames(int tab) const override { return tab >= 0 && tab < core::TAB_COUNT ? pushatelier::kSubNames[tab] : nullptr; }
	int patternCount() const override { return atelier::kSeqPatterns; }
	bool reloadStoredScene(int scene) override {  // (corrlis)
		if (!atelier::Atelier::validSlot(scene))
			return false;
		surface_->reloadScene(scene);
		return true;
	}
	int currentPattern() const override { return surface_->seq.cur; }
	int queuedPattern() const override { return surface_->seq.queued; }
	int64_t queuedLeft() const override {  // (corrjeu) LAST: it comes in at the end of the pattern
		const atelier::Seq& q = surface_->seq;
		const int rt = atelier::kRateTicks[q.rate < 0 || q.rate >= atelier::kRates ? 1 : q.rate];
		return static_cast<int64_t>(rt) * (q.now().len - (q.pos < 0 ? 0 : q.pos));
	}
	uint32_t usedPatterns() const override { return surface_->seq.used() | at_->shown().occupied; }
	bool rackCopyHas() const override { return true; }
	bool rackCopyFromHas() const override { return true; }
	void rackCopyScene(int dst) override { surface_->copyScene(currentPattern(), dst); }
	void rackCopySceneFrom(int src, int dst) override { surface_->copyScene(src, dst); }
	void rackClearScene(int scene) override { surface_->clearSlot(scene); }
	bool rackXfadeHas() const override { return true; }
	void onRackXfade(int pattern, float x) override { surface_->fadeMove(pattern, x); }
	void onRackXfadeEnd(int how) override { surface_->fadeEnd(how); }
	bool libertyHas() const override { return true; }
	void libertySet(float dose) override { surface_->liberty = dose; }
	bool libertyFree() const override { return surface_->style == atelier::AS_FREE; }
	bool rackIntoHas() const override { return true; }
#ifdef PUSHRACK_APP
	ExampleHow exampleHow() const override { return EX_ASK; }  // (souris) its sounds are made by its worker
#endif
	bool rackTargetCan(int t, bool) const override {
		return t == core::rackgen::T_ALL || t == core::rackgen::T_NOTES || t == core::rackgen::T_SOUND;
	}
	void rackGenInto(int dst, uint32_t seed, int style) override {
		if (dst == currentPattern())
			return;
		context();
		surface_->seedOfBefore = rackSeen_.back(seed, id);  // (1.6) a seed of before given back
		surface_->generateScene(dst, seed, style, rackTarget() != core::rackgen::T_SOUND,
		                        rackTarget() != core::rackgen::T_NOTES, ctx_);
		surface_->seedOfBefore = false;
	}
	void selectPattern(int pattern) override { surface_->askPattern(pattern, false); }
	void launchPattern(int pattern) override { surface_->askPattern(pattern, true); }
	// The rack's GEN / MUTATE (Session: a scene held + New, + Shift + New).
	bool rackGenHas() const override { return true; }
	void rackAnchor(const char* label) override {
		(void) label;
		if (at_->anchored.load(std::memory_order_acquire))
			surface_->anchorPress();
		else
			rackIdle();
	}
	bool playDirHas() const override { return true; }  // (corrjeu, M9) DIRECTION
	// (corrjeu, M10) Duplicate + Clip: the pattern edited, in and out (atelier/SeqClip.hpp).
	bool stepsHas() const override { return true; }
#ifdef PUSHRACK_APP
	// (sons) GEN SAMPLE; on the page BLEND, one of its two sounds
	int soundSide_ = 0;
	bool soundBlend() const { return surface_->blendRow.load() || surface_->editor.panelTab.load() == pushatelier::kPanelTabs.page(core::TAB_PLUS, pushatelier::kSubBlend); }
	bool takesSound() const override { return true; }
	std::string soundPlace() const override { return soundBlend() ? (soundSide_ ? "BLEND, sound B" : "BLEND, sound A") : "a table of it (GEN SAMPLE)"; }
	int soundPlaces() const override { return soundBlend() ? 2 : 1; }
	void soundPlaceBy(int by) override { soundSide_ = (soundSide_ + by) & 1; }
	bool takeSound(const std::string& path, std::string& why) override {
		if (!soundBlend())
			return at_->loadSample(path, why);
		at_->blendFile(soundSide_, path);
		return true;
	}
	int appPlaying() const override { return surface_->seq.readStep(); }
	bool appSeqOff() const override { return surface_->appRest; }
	void appSeqOn() override { surface_->appRest = false; }
	bool appSeqCan() const override { return true; }
	void appSeqRest() override { surface_->appRest = true; }
	appcore::NoteGrid appNotes() const override { return {48 + 12 * surface_->octave, push::kPadRows, pushatelier::kRowDegrees}; }
#endif
	core::StepTarget stepsTarget() const override { return atelier::seqClipTarget(); }
	bool stepsCopy(core::StepClip& out, char* why, size_t whySize) override {
		const atelier::Seq& q = surface_->seq;
		if (!q.now().any() && !out.edit) {
			std::snprintf(why, whySize, "no steps in P%d", q.cur + 1);
			return false;
		}
		atelier::seqClipOut(q.now(), q.rate, out);
		return true;
	}
	bool stepsPaste(const core::StepClip& in, char* why, size_t whySize) override {
		atelier::Pattern p;
		atelier::seqClipIn(in, p, &surface_->seq.now());
		if (in.empty() || !surface_->seqPaste(p, in.edit)) {
			std::snprintf(why, whySize, in.empty() ? "nothing to paste" : "busy, again");
			return false;
		}
		return true;
	}
	// (souris) Copy, Paste, Double, Clear pattern (core/PatternClip.hpp).
	int patternCan() const override { return core::PC_PATTERN; }
	int patternCopied(bool) const override { return core::patternBoard<atelier::Pattern>().steps(); }
	int patternDo(const core::PatternAsk& a, char* said, size_t size) override { return pushatelier::patternDo(*surface_, a, said, size); }
	bool soundInitHas() const override { return true; }  // (fus2312) INIT: Delete + Browse too, as the others
#ifdef PUSHRACK_APP
	void appStartAgain() override {
		surface_->initPress(true);
	}
#endif
	void soundInit() override { surface_->initPress(); }
	bool genInProgress() const override {
		return firstGen_.load(std::memory_order_acquire) || static_cast<int32_t>(at_->shown().serial - at_->genPosted) < 0;
	}
	void rackGen(uint32_t seed, int style, float amount, const char* label) override {
		(void) amount;
		(void) label;
		surface_->seedOfBefore = rackSeen_.back(seed, id);  // (1.6)
		rackDraw(seed, style);
		surface_->seedOfBefore = false;
	}
	void rackDraw(uint32_t seed, int style) {
		if (rackTarget() == core::rackgen::T_NOTES) {
			context();
			surface_->generateScene(currentPattern(), seed, style, true, false, ctx_);
			return;
		}
		if (style >= 0)
			surface_->style = style % atelier::kStyles;
		if (seed)
			surface_->dice = allSeedBits_ ? seed : (seed | 1u);
		if (rackTarget() == core::rackgen::T_SOUND)
			surface_->postGen(surface_->nextSeed());
		else {
			// (corrjeu, 24/12) No step in the pattern that plays: the rack's GEN writes them
			// too (it drew a sound nobody played).
			const bool bare = !surface_->seq.now().any();
			if (bare) {
				context();
				const uint32_t sd = surface_->nextSeed();
				if (surface_->generateScene(currentPattern(), seed ? seed : sd, surface_->style, true, false, ctx_, sd))
					surface_->genFeedback(sd);
			}
			else
				surface_->genPress();
		}
	}
	void rackMutate(uint32_t seed, int kind, float amount, const char* label) override {
		(void) kind;
		(void) label;
		if (seed)
			surface_->dice = seed | 1u;
		if (amount > 0.f)
			surface_->mutAmt = std::min(1.f, std::max(0.05f, amount));
		surface_->mutatePress();
	}
	// (charter § 8, 11) The jacks, the routes, LIVE.
	bool liveHas() const override { return true; }
	core::Live* liveAssigns() override { return &surface_->liveSet; }
	// (corrjeu) TEMP: the engine's setting only, nothing is said to the worker (its Undo, its sound).
	int tempTarget(int encoder) const override { return surface_->tempParam(encoder); }
	int tempKept(int) const override { return TK_NOWHERE; }  // the engine's copy; the sound saved is `cur`
	float tempRead(int p) const override {
		const onde::ParamDef& d = onde::params()[p];
		return (surface_->baseOf(p) - d.lo) / (d.hi - d.lo);
	}
	void tempWrite(int p, float x) override {
		const onde::ParamDef& d = onde::params()[p];
		const float v = d.lo + (d.hi - d.lo) * x;
		at_->eng->v[p] = d.stepped ? std::round(v) : v;
	}
	int tempSteps(int p) const override {
		const onde::ParamDef& d = onde::params()[p];
		return d.stepped ? static_cast<int>(d.hi - d.lo + 0.5f) : 0;
	}
	void tempName(int p, char* out, size_t size) const override { std::snprintf(out, size, "%s", onde::params()[p].name); }
	core::ModIn* modGesture() override { return surface_ ? &surface_->mod : nullptr; }
	// (corrmod) No Rack param: every setting of the table is a target of the macros, the XL, the lanes.
	const core::ModTable* refTable() const override { return &pushatelier::modTable(); }
	int refUnder(int encoder) const override { return surface_->modRefAt(encoder); }
	bool refGet(int ref, float& v) const override { return surface_->refGet(ref, v); }
	void refSet(int ref, float v) override { surface_->refSet(ref, v); }
	bool refDefault(int ref, float& v) const override {
		const int p = at_->eng->pageParam(ref);
		if (p < 0 || p >= onde::P_COUNT)
			return false;
		v = onde::params()[p].def;
		return true;
	}
	int xlOwnTarget(int knob) const override {
		return xlRef(knob, knob == 0 ? onde::filtP(0, onde::FP_CUTOFF) : knob == 1 ? onde::filtP(0, onde::FP_RESO) : static_cast<int>(onde::P_FXMIX));
	}
	uint32_t undoStamp() const override { return surface_->stamp + surface_->undoMoves; }
	bool modKeptByBase() const override { return true; }  // its Undo is the worker's: the sound
	bool modPassUnder(int encoder) const override {
		(void) encoder;
		return surface_->heldSrc >= 0 || surface_->heldStep >= 0;
	}
	bool modNoteNow(float& vel) override {
		const bool hit = at_->noteN != noteSeen_;
		noteSeen_ = at_->noteN;
		if (hit)
			vel = static_cast<float>(at_->lastVel) / 127.f;
		return hit;
	}
	bool modNotePitch(float& volts) override {
		volts = static_cast<float>(at_->lastKey - 60) / 12.f;
		return true;
	}
	void liveTurn(int slot, int delta, bool fine) override { surface_->liveEncoder(slot, delta, fine); }
	int liveText(int slot, char* name, size_t ns, char* value, size_t vs) const override { return surface_->liveColumn(slot, name, ns, value, vs); }
	int rackStyleCount() const override { return atelier::kStyles; }
	const char* rackStyleName(int i) const override { return atelier::kStyleNames[i]; }
	// (lot2012 atelier5) THE BANK OF ITS OWN (charter § 4, core/UserBank.hpp): User saves the
	// sound (the patch's keys: params, effects, curves, options, USER 1-8's files, DRAWN, its
	// style / family / seed) as "USER nn" in <Rack user folder>/PushRack/user/Atelier/;
	// Browse opens on that list (no factory sounds); a sound loaded = one entry of ATELIER's Undo.
	// The sound is the worker's: read and written under its `bench` on the UI thread.
	const char* userFolder() const override { return "Atelier"; }
	void userCapture() override {}  // userEncode reads the worker's sound itself (a few ms later)
	json_t* userEncode() override {
		std::lock_guard<std::mutex> lock(at_->bench);
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "machine", json_string("Atelier"));
		atelier::soundToJson(rootJ, *at_, at_->cur, at_->style, at_->family, at_->seed);
		return rootJ;
	}
	bool userDecode(json_t* rootJ) override {
		json_t* m = json_object_get(rootJ, "machine");
		if (!json_is_string(m) || std::strcmp(json_string_value(m), "Atelier") || !json_is_array(json_object_get(rootJ, "params")))
			return false;
		std::lock_guard<std::mutex> lock(at_->bench);
		at_->bankIn = atelier::Sound();
		atelier::soundFromJson(rootJ, *at_, at_->bankIn, at_->bankStyle, at_->bankFamily, at_->bankSeed);
		return true;
	}
	bool userLoading(const char* name) override {
		(void) name;
		return true;  // ATELIER's own Undo (A_BANKLOAD remembers the sound before)
	}
	void userApply() override { surface_->post(atelier::A_BANKLOAD); }

	// (corrlis) BOUNCE (Select + Record held 1 s; core/MachineFreeze.hpp): the pattern over its
	// A:B passes, the sound's VLFOs on the tempo, on a tape; the voices and the effects at rest.
	bool freezeHas() const override { return true; }
	bool stripTurns(float v) const override { return surface_->stripTurns(v); }  // (corrjeu)
	int64_t freezeLoopTicks() const override {
		const int64_t n = surface_->seq.bounceTicks();
		return n > 0 ? n : core::meter::ticksPerBar();
	}
	void freezeMods(core::FreezeMods& m) const override {
		surface_->mod.freezeRouteLfo(surface_->routeLfo, m);
		at_->eng->bounceMods(m);
	}

	void onFocusChanged(bool f) override {
		if (!f)
			surface_->releaseAll();
	}
	void context() {
		ctx_.scale = &scale();
		ctx_.root = root();
		ctx_.running = running();
		ctx_.swing = transport().swing.load(std::memory_order_relaxed);
	}
	void onPushEvent(const PushEvent& e) override {
		context();
		if (e.type == PushEvent::Type::Button && e.button == push::Button::Shift)
			ctx_.shift = e.down;
		surface_->onEvent(e, ctx_);
	}
	void onTransportReset() override { surface_->transportStopped(); }  // from step 1 with the rack
	bool latchShown() const override { return surface_->arpA.on && surface_->arpA.latch; }  // (lot36)
	void latchOff() override { surface_->arpA.setLatch(false); }
	void onHush() override {  // (lot36) the arpeggio's LATCH too
		surface_->arpA.setLatch(false);
		onPanic();
	}
	void onPanic() override {  // the effects emptied too
		surface_->panic();
		at_->image.stop();  // (1.6)
		for (auto& i : at_->chain->ins)
			i->flush();
	}
	void onTick(int64_t tick) override {
		context();
		surface_->seq.dir = playDir();  // (corrjeu, M9) DIRECTION
		surface_->rackFill = rackFillNow();
		surface_->tick(tick, ctx_);
	}
	std::atomic<int> blendArm{-1}, blendHear_{-1};  // (1.4) asked of BLEND by the panel
	/// UI thread: A, B or the blend. Not made yet (nothing was up): made, then heard.
	void blendHear(int which) {
		std::lock_guard<std::mutex> lock(at_->bench);
		if (at_->blend.made == at_->blend.asked) blendHear_ = which;
		else at_->blend.hearNext = which;
	}
	void takePanelAsks() {
		const int a = askAction.exchange(-1, std::memory_order_acq_rel);
		switch (a) {
			case 0: surface_->genPress(); break;
			case 1: surface_->mutatePress(); break;
			case 2: surface_->libertePress(); break;
			case 3: surface_->panelAction(pushatelier::PA_SEND); break;  // whatever page the Push shows
			case 4: surface_->panelAction(pushatelier::PA_RENDER); break;
			case 5: surface_->initPress(); break;
			default: break;
		}
	}
	void processAudio(const ProcessArgs& args) override {
		if (--block_ <= 0) {
			block_ = 32;
			context();
			if (wasRunning_ && !ctx_.running)
				surface_->transportStopped();
			wasRunning_ = ctx_.running;
			takePanelAsks();
			if (const int w = blendArm.exchange(-1); w >= 0) at_->blend.arm(w);  // (1.4)
			if (const int w = blendHear_.exchange(-1); w >= 0) at_->blend.hear(w);
			if (surface_->retryRecall >= 0)
				surface_->soundRecall(surface_->retryRecall);
			const bool bounce = freeze_.active();
			if (bounce && !bounceSeen_)
				bounceKey_ = at_->soundKey();
			bounceSeen_ = bounce;
			if (at_->take()) {
				if (bounce && at_->soundKey() != bounceKey_)
					freezeThaw(core::FZW_EDIT);  // (corrlis) another sound: SEND's return, the bank, a GEN
				surface_->fadeApply();
				surface_->owedAgain();  // (corrmod)
				surface_->historyFollow();
				surface_->locksAgain();
			}  // (lot2012 atelier4) the locks of the step playing stay
			surface_->seqUndoSync();  // (lot2012 atelier4) an Undo of the sequence
			surface_->advance(32.f * args.sampleTime);
			if (!ctx_.running)  // (lot2012 arp) clock stopped: the arpeggio on its own clock
				surface_->arpIdle(32.f * args.sampleTime, transport().bpm.load(std::memory_order_relaxed), ctx_);
			at_->envFollow();
			at_->eng->bpm = std::max(20.f, transport().bpm.load(std::memory_order_relaxed));  // (lot8) its LFOs in time: they ran at 120
			pushatelier::Surface& s = *surface_;
			for (int i = 0; i < core::kModIns; i++) {  // the trims, both ways
				const float p = params[MODAMT_PARAM + i].getValue();
				if (p != syncedAmt_[i])
					s.mod.a.amount[i] = syncedAmt_[i] = p;
				else if (s.mod.a.amount[i] != syncedAmt_[i]) {
					params[MODAMT_PARAM + i].setValue(s.mod.a.amount[i]);
					syncedAmt_[i] = s.mod.a.amount[i];
				}
			}
			s.takeLiveAsk();
			s.takeJackAsk();
			s.takeEditorAsks();
			if (s.libertyTurned) {  // (atgen) LIBERTE turned on the GEN page (or the panel): the Instrument's dose, saved
				s.libertyTurned = false;
				askLiberty(s.liberty);
			}
		}
		pushatelier::Surface& s = *surface_;
		if (--editorCountdown_ <= 0) {
			editorCountdown_ = static_cast<int>(args.sampleRate / 30.f);
			s.publishEditor();
#ifdef PUSHRACK_APP
			s.publishSteps(root());
#endif
			{  // (1.6) IMAGE: the notes of the rack's scale, how long its bar is
				const theory::Scale& sc = scale();
				int notes = 0;
				for (int i = 0; i < sc.size; i++)
					notes |= 1 << (((root() + sc.semis[i]) % 12 + 12) % 12);
				at_->image.scale.store(notes, std::memory_order_relaxed);
				at_->image.barSeconds.store(static_cast<float>(core::meter::ticksPerBar()) / core::kPPQN * 60.f / std::max(20.f, transport().bpm.load(std::memory_order_relaxed)), std::memory_order_relaxed);
			}
		}
		s.mod.lfoNow = s.routeLfo.advance(args.sampleTime, transport().bpm.load(std::memory_order_relaxed));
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
		const bool driven = takeNotes(args, false, false, given);
		s.linkNotes(driven, given);
		float l = 0.f, r = 0.f;
		const bool taped = freezeEngineOff();
		if (taped != at_->taped)
			at_->tape(taped);
		if (!taped) {
			at_->duckIn = at_->duckNow[0] > 0.001f ? core::SidechainBus::get().read(args.frame) : 0.f;  // (corrlis)
			s.process(l, r);
			duckReport_(id, args.frame, at_->duckNow[0] > 0.001f ? at_->duck.taken() : 0.f);
		}
		if (at_->blend.wants()) {  // (1.4) TAKE: what the rack plays, before what masters it
			float tl = 0.f, tr = 0.f;
			core::masterInsert().take(args.frame, tl, tr);
			if (at_->blend.listen(tl, tr, args.sampleRate))
				s.post(atelier::A_BLEND, 0, 0.f, atelier::BO_TAKEN);
		}
		s.cvOutputs();
		for (int o = 0; o < core::kCvOuts; o++)
			outputs[CVOUT_OUTPUT + o].setVoltage(s.cvOut[o]);
		const float g = params[LEVEL_PARAM].getValue();
		l *= g;
		r *= g;
		outputs[OUT_L_OUTPUT].setVoltage(l);
		outputs[OUT_R_OUTPUT].setVoltage(r);
		shareAudio(args, l, r, outputs[OUT_L_OUTPUT].isConnected() || outputs[OUT_R_OUTPUT].isConnected());
	}
	void render(core::Canvas& c) override {
		surface_->render(c, ctx_);
		char buf[64];
		surface_->status(buf, sizeof(buf));
		setStatus("%s", buf);
	}
	void onReset() override {
		Instrument::onReset();
		surface_->transportStopped();
		surface_->recordOff();  // (atelier6)
		surface_->genSet = atelier::GenSet();  // (atgen)
		surface_->libertyTurned = false;
		surface_->octave = 0;
		surface_->arpLoad(nullptr);  // (corr 2212) ARP off, its defaults
		allSeedBits_ = true;
		surface_->drawLaw = atelier::kDrawLawLast;  // (1.6) Initialize = a new ATELIER
		std::memset(surface_->handLen, 0, sizeof(surface_->handLen));
		surface_->genRecent.clear();
		surface_->seq = atelier::Seq();
		for (atelier::Pattern& pt : surface_->seq.pat)  // (lot2012 mesure2b) a bar of the rack's meter
			pt.len = pushatelier::Surface::barLen();
		surface_->liveSet.a.clear();
		surface_->liveSet.learning = -1;
		surface_->mod.a.clear();
		surface_->mod.learning = -1;
		for (int i = 0; i < core::kModIns; i++)
			surface_->mod.a.amount[i] = syncedAmt_[i] = params[MODAMT_PARAM + i].getValue();
		surface_->routeLfo.unpack(core::ModLfo().pack());
		{  // (1.4) BLEND: a kick, the sound, as a new one
			std::lock_guard<std::mutex> lock(at_->bench);
			at_->blend.put(0, atelier::BP_KICK, "");
			at_->blend.put(1, atelier::BP_SOUND, "");
			for (int i = atelier::BK_BLEND; i < atelier::kBlendKnobs; i++) at_->blend.set(i, atelier::kBlendDef[i]);
			at_->blend.hearNext = -1;
		}
		imageFromJson(nullptr);  // (1.6)
		firstGen_.store(true);
	}

	// --- the patch (UI thread) ----------------------------------------------------------------------
	/// (1.6) IMAGE: the picture packed, its settings by name; null or absent: the page as new.
	json_t* imageToJson() const {
		const atelier::Imager& m = at_->image;
		if (m.plain())
			return nullptr;
		json_t *j = json_object(), *k = json_object();
		if (!m.blank) {
			std::vector<uint8_t> light, side;
			m.save(light, side);
			json_object_set_new(j, "light", json_string(string::toBase64(light).c_str()));
			if (!side.empty())
				json_object_set_new(j, "side", json_string(string::toBase64(side).c_str()));
		}
		for (int i = 0; i < atelier::kImageKnobs; i++)
			json_object_set_new(k, pushatelier::kImageKeys[i], json_real(m.knob[i].load()));
		json_object_set_new(j, "knobs", k);
		return j;
	}
	void imageFromJson(json_t* j) {
		atelier::Imager& m = at_->image;
		json_t* k = json_object_get(j, "knobs");
		for (int i = 0; i < atelier::kImageKnobs; i++) {
			json_t* x = json_object_get(k, pushatelier::kImageKeys[i]);
			m.set(i, json_is_number(x) ? static_cast<float>(json_number_value(x)) : atelier::kImageDef[i], false);
		}
		auto plane = [j](const char* key) {
			const char* s = json_string_value(json_object_get(j, key));
			try {
				return s ? string::fromBase64(s) : std::vector<uint8_t>();
			}
			catch (...) {  // not base64
				return std::vector<uint8_t>();
			}
		};
		m.restore(plane("light"), plane("side"));
	}
	// (corrlis) A GEN whose level is still being matched ("genLevel": its number): matched again
	// once read, from the gain it had, at its first note. Turned by the hand, or settled: absent.
	static void levelToJson(json_t* j, const atelier::Sound& s) {
		if (s.match && !s.settled && !s.hand)
			json_object_set_new(j, "genLevel", json_integer(s.match));
	}
	/// The copies of one GEN (a scene, what plays) keep one number, new in this machine.
	struct GenNumbers {
		uint32_t was[atelier::kSeqPatterns + 1] = {}, now[atelier::kSeqPatterns + 1] = {};
	};
	void levelFromJson(json_t* j, atelier::Sound& s, GenNumbers& gens) {
		const uint32_t was = static_cast<uint32_t>(json_integer_value(json_object_get(j, "genLevel"))) & 0x7FFFFFFFu;
		if (!was)
			return;
		int k = 0;
		while (k < atelier::kSeqPatterns && gens.was[k] && gens.was[k] != was)
			k++;
		if (!gens.was[k]) {
			gens.was[k] = was;
			gens.now[k] = ++at_->matchN & 0x7FFFFFFFu;
		}
		s.match = gens.now[k];
	}
	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		// A scene's notes are edited on the audio thread and its sound on
		// the worker. Wait on the UI thread for the edits already posted.
		const uint32_t requested = at_->postedN.load(std::memory_order_acquire);
		std::unique_lock<std::mutex> lock(at_->bench);
		servedChanges_.wait(lock, [&]() { return static_cast<int32_t>(at_->served - requested) >= 0; });
		// Snapshot the last audio publication together with the sound, even
		// between worker ticks. Undo gets that same publication in service().
		at_->levelKeep();
		const atelier::Atelier& a = *at_;
		atelier::soundToJson(rootJ, a, a.cur, a.style, a.family, a.seed);  // (lot2012 atelier5) as the bank's
		levelToJson(rootJ, a.cur);
		if (json_object_get(rootJ, "genLevel")) {
			const std::string heard = a.levelSave();
			if (!heard.empty())
				json_object_set_new(rootJ, "genHeard", json_string(heard.c_str()));
		}
		json_object_set_new(rootJ, "seq", json_string(surface_->seq.write().c_str()));
		if (a.sceneMode) {
			json_t* list = json_array();
			for (int i = 0; i < atelier::kSeqPatterns; i++) {
				const auto& scene = a.scenes[i];
				if (!scene.valid || i == a.active) {
					json_array_append_new(list, json_null());
					continue;
				}
				json_t* item = json_object();
				atelier::soundToJson(item, a, scene.sound, scene.style, scene.family, scene.seed);
				levelToJson(item, scene.sound);
				json_array_append_new(list, item);
			}
			json_object_set_new(rootJ, "soundScenes", list);
		}
		{  // (lot2012 arp) PAS 2/2 ARP (absent: off)
			char at[64];
			arp::ArpSettings a;
			a.from(surface_->arpA);
			a.write(at, sizeof(at));
			json_object_set_new(rootJ, "arp", json_string(at));
		}
		json_t* pl = json_object();
		json_object_set_new(pl, "style", json_integer(surface_->style));
		json_object_set_new(pl, "family", json_integer(surface_->family));
		json_object_set_new(pl, "mutAmt", json_real(surface_->mutAmt));
		{  // (1.7) `sendTo` as before, a kind of machine; the machine itself and its place beside it
			core::SendTo to;
			uint32_t seen = 0;
			for (int k = 0; k < 100 && !surface_->sendNow.take(seen, to); k++)
				;  // being written just now: asked again (never written: ALL)
			json_object_set_new(pl, "sendTo", json_integer(to.type < onde::kSendTargets ? to.type : 0));
			if (to.id >= 0) {
				json_t* j = json_object();
				json_object_set_new(j, "id", json_integer(to.id));
				json_object_set_new(j, "place", json_integer(to.place));
				json_object_set_new(j, "type", json_integer(to.type));
				json_object_set_new(j, "way", json_integer(to.way));
				json_object_set_new(j, "name", json_string(to.name));
				json_object_set_new(j, "brief", json_string(to.brief));
				json_object_set_new(pl, "sendPlace", j);
			}
		}
		json_object_set_new(pl, "renderKey", json_integer(surface_->renderKey));
		json_object_set_new(pl, "renderLen", json_real(surface_->renderLen));
		if (!surface_->genSet.neutral()) {  // (atgen) absent = the defaults, nothing kept
			char gs[64];
			surface_->genSet.write(gs, sizeof(gs));
			json_object_set_new(pl, "genSet", json_string(gs));
		}
		if (surface_->octave)  // the keyboard's
			json_object_set_new(pl, "octave", json_integer(surface_->octave));
		if (allSeedBits_) json_object_set_new(pl, "allSeedBits", json_true());
		if (surface_->drawLaw > atelier::kDrawLaw1)  // (1.6) absent: law 1
			json_object_set_new(pl, "drawLaw", json_integer(surface_->drawLaw));
		uint32_t own = 0;  // the patterns whose length was chosen by hand
		for (int p = 0; p < atelier::kSeqPatterns; p++)
			own |= surface_->handLen[p] == surface_->seq.pat[p].len ? 1u << p : 0u;
		if (own)
			json_object_set_new(pl, "ownLen", json_integer(own));
		json_object_set_new(rootJ, "plus", pl);
		{  // (1.4) BLEND: its two sounds, its settings (absent: as a new one)
			json_t *b = json_object(), *k = json_array();
			for (int i = 0; i < 2; i++) {
				const auto& p = a.blend.place[i];
				json_object_set_new(b, i ? "b" : "a", p.pick < atelier::BP_FILES ? json_string(atelier::kBlendPicks[p.pick]) : json_stringn(p.path.c_str(), p.path.size()));
			}
			for (int i = atelier::BK_BLEND; i < atelier::kBlendKnobs; i++) json_array_append_new(k, json_real(a.blend.knob[i]));
			json_object_set_new(b, "knobs", k);
			json_object_set_new(rootJ, "blend", b);
		}
		if (json_t* m = imageToJson())  // (1.6)
			json_object_set_new(rootJ, "image", m);
		if (!a.smp.path.empty())  // (part C) GEN SAMPLE's file, read again with the patch
			json_object_set_new(rootJ, "sample", json_string(a.smp.path.c_str()));
		jacksToJson(rootJ);
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		firstGen_.store(false);
		std::lock_guard<std::mutex> lock(at_->bench);
		atelier::Atelier& a = *at_;
		// A load supersedes gestures queued against the old patch.
		atelier::Ask stale;
		while (a.asks.pop(stale))
			a.served = stale.serial;
		atelier::soundFromJson(rootJ, a, a.cur, a.style, a.family, a.seed);  // (lot2012 atelier5) as the bank's
		GenNumbers gens;
		levelFromJson(rootJ, a.cur, gens);
		{
			const char* heard = json_string_value(json_object_get(rootJ, "genHeard"));
			a.heardFor = 0;
			a.heardText = heard ? heard : "";
			a.heardFor = heard && a.cur.match ? a.cur.match : 0;
		}
		a.undo.clear();
		a.redo.clear();
		a.histN = 0;
		std::memset(a.builtGen, 0xFF, sizeof(a.builtGen));
		a.smp = atelier::Atelier::Sample();
		if (json_t* sp = json_object_get(rootJ, "sample")) {  // (part C) absent: no sample (ADDITIV plays)
			std::string err;
			const char* path = json_string_value(sp);
			if (path && !a.loadSampleHeld(path, err, false))
				a.smp.path = path;  // kept: the file may come back
		}
		const int lenWas = surface_->seq.now().len, rateWas = surface_->seq.rate;
		surface_->seq.read(json_string_value(json_object_get(rootJ, "seq")));
		surface_->seq.queued = -1;
		if (surface_->seq.now().len != lenWas || surface_->seq.rate != rateWas)
			surface_->rejoin.store(true);  // it plays: back on the bar at the next tick
		surface_->retryRecall = -1;
		surface_->fade.end();
		a.active = surface_->seq.cur;
		a.anchorsClear();
		json_t* list = json_object_get(rootJ, "soundScenes");
		a.sceneMode = json_is_array(list);
		for (int i = 0; i < atelier::kSeqPatterns; i++) {
			auto& scene = a.scenes[i];
			scene = atelier::Scene();
			json_t* item = json_array_get(list, i);
			if (i != a.active && json_is_array(json_object_get(item, "params"))) {
				atelier::soundFromJson(item, a, scene.sound, scene.style, scene.family, scene.seed);
				levelFromJson(item, scene.sound, gens);
				scene.valid = true;
			}
		}
		a.publish();
		{  // (lot2012 arp) absent: off
			json_t* a = json_object_get(rootJ, "arp");
			surface_->arpLoad(json_is_string(a) ? json_string_value(a) : "");
		}
		surface_->seqUndoReset();  // (lot2012 atelier4)
		auto geti = [&](json_t* j, const char* key, int def) {
			json_t* x = json_object_get(j, key);
			return x ? static_cast<int>(json_integer_value(x)) : def;
		};
		surface_->genSet.read(json_string_value(json_object_get(json_object_get(rootJ, "plus"), "genSet")));  // (atgen)
		surface_->libertyTurned = false;
		{  // (1.6)
			json_t* pl = json_object_get(rootJ, "plus");
			allSeedBits_ = json_is_true(json_object_get(pl, "allSeedBits"));
			surface_->drawLaw = math::clamp(geti(pl, "drawLaw", atelier::kDrawLaw1), atelier::kDrawLaw1, atelier::kDrawLawLast);
			const json_t* own = json_object_get(pl, "ownLen");
			for (int p = 0; p < atelier::kSeqPatterns; p++)
				surface_->handLen[p] = json_integer_value(own) >> p & 1 ? static_cast<uint8_t>(surface_->seq.pat[p].len) : 0;
			surface_->genRecent.clear();
		}
		surface_->octave = math::clamp(geti(json_object_get(rootJ, "plus"), "octave", 0), -3, 3);
		if (json_t* pl = json_object_get(rootJ, "plus")) {
			surface_->style = math::clamp(geti(pl, "style", 0), 0, atelier::kStyles - 1);
			surface_->family = math::clamp(geti(pl, "family", 2), 0, atelier::kFamilies - 1);
			core::SendTo to;  // (1.7) a patch of before: ALL, or every machine of a kind
			to.type = static_cast<uint8_t>(math::clamp(geti(pl, "sendTo", 0), 0, onde::kSendTargets - 1));
			json_t* const j = json_object_get(pl, "sendPlace");
			json_t* const who = json_object_get(j, "id");
			if (json_is_integer(who) && json_integer_value(who) >= 0) {
				to.id = json_integer_value(who);
				to.place = static_cast<int16_t>(math::clamp(geti(j, "place", core::kSendOpen), core::kSendEmpty, 999));
				to.type = static_cast<uint8_t>(math::clamp(geti(j, "type", to.type), 0, static_cast<int>(onde::SEND_FILE)));
				to.way = static_cast<uint8_t>(math::clamp(geti(j, "way", core::SW_ONDE), 0, static_cast<int>(core::SW_FILE)));
				const char* const name = json_string_value(json_object_get(j, "name"));
				const char* const brief = json_string_value(json_object_get(j, "brief"));
				to.call(name ? name : "?", brief ? brief : "?");
			}
			else
				onde::sendKind(to);
			surface_->sendChoose(to);
			surface_->renderKey = math::clamp(geti(pl, "renderKey", 60), 24, 96);
			if (json_t* x = json_object_get(pl, "mutAmt"))
				surface_->mutAmt = math::clamp(static_cast<float>(json_number_value(x)), 0.05f, 1.f);
			if (json_t* x = json_object_get(pl, "renderLen"))
				surface_->renderLen = math::clamp(static_cast<float>(json_number_value(x)), 0.5f, 30.f);
		}
		{  // (1.4)
			json_t* b = json_object_get(rootJ, "blend");
			json_t* k = json_object_get(b, "knobs");
			for (int i = 0; i < 2; i++) {
				json_t* j = json_object_get(b, i ? "b" : "a");
				const char* s = json_string_value(j);
				int pick = i ? atelier::BP_SOUND : atelier::BP_KICK;
				std::string path;
				if (s) {
					pick = atelier::BP_FILES, path = s;
					for (int n = 0; n < atelier::BP_FILES; n++) if (path == atelier::kBlendPicks[n]) pick = n, path.clear();
				}
				a.blend.put(i, pick, path);
			}
			for (int i = atelier::BK_BLEND; i < atelier::kBlendKnobs; i++) {
				json_t* j = json_array_get(k, static_cast<size_t>(i - atelier::BK_BLEND));
				a.blend.set(i, j ? static_cast<float>(json_number_value(j)) : atelier::kBlendDef[i]);
			}
			a.blend.hearNext = -1;  // nothing is heard when a session opens
		}
		imageFromJson(json_object_get(rootJ, "image"));  // (1.6)
		jacksFromJson(rootJ);
	}
	// (charter § 8, 10, 11) The jacks' targets and sources by key, the routes, LIVE, the editor.
	void jacksToJson(json_t* rootJ) {
		const core::ModTable& mt = pushatelier::modTable();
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
		facade::modRoutesToJson(rootJ, surface_->mod, mt);
		if (!surface_->routeLfo.isDefault())
			json_object_set_new(rootJ, "modLfo", json_integer(surface_->routeLfo.pack()));
		json_object_set_new(rootJ, "live", facade::liveToJson(surface_->liveSet, mt));
		json_t* ed = json_object();
		json_object_set_new(ed, "follow", json_boolean(surface_->editor.follow.load()));
		json_object_set_new(ed, "tab", json_integer(surface_->editor.panelTab.load()));
		json_object_set_new(ed, "element", json_integer(0));
		json_object_set_new(rootJ, "editor", ed);
	}
	void jacksFromJson(json_t* rootJ) {
		pushatelier::Surface& s = *surface_;
		const core::ModTable& mt = pushatelier::modTable();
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
		facade::liveFromJson(json_object_get(rootJ, "live"), s.liveSet, mt);
		json_t* ed = json_object_get(rootJ, "editor");
		s.editor.follow.store(ed && json_is_true(json_object_get(ed, "follow")));
		s.editor.panelTab.store(ed ? core::editorTabSaved(json_integer_value(json_object_get(ed, "tab"))) : -1);
		s.editor.panelElement.store(0);
	}
};

#include "../facades/AtelierFacade.hpp"

Model* modelAtelier = createModel<Atelier, AtelierWidget>("Atelier");
