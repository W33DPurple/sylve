#pragma once
// Base class of every Push instrument module. Handles registration, the
// Push event queue, the clock, focus and the 60 Hz canvas rendering so that
// a concrete instrument only implements the musical part.
#include "../plugin.hpp"
#include "Shared.hpp"
#include "Browse.hpp"
#include "ButtonMap.hpp"  // (lot 0812C, gestes, E1) the map of the buttons on arrival
#include "Device.hpp"
#include "Guide.hpp"
#include "Live.hpp"
#include "ModKeep.hpp"  // (corrmod) the Undo of the pages of MOD and of the links
#include "ModPages.hpp"  // (2026-11-14, r2) the common pages of the sources of the routes
#include "Temp.hpp"        // (corrjeu) TEMP
#include "StepExtras.hpp"  // (corrjeu) LapHook, LAST
#include "SharedFxPage.hpp"  // (dekel vue) CORE FX: Core's reverb and echo from the machine
#include "CoreBuses.hpp"     // (2026-11-22, console) CORE BUSES: the shortcut to Core's four buses
#include "InsertMod.hpp"  // (2026-11-14, r2) an insert's target idle
#include "NoteLink.hpp"
#include "GuestFeed.hpp"  // (réanalyse 4) guest machines
#include "PlayWrite.hpp"
#include "PageDice.hpp"  // (reanalyse 4, manques) PAGE MUTATE / DICE
#include "PlayDir.hpp"  // (reanalyse 4, manques) DIRECTION
#include "SceneChain.hpp"  // (reanalyse 4, manques) "?" chains
#include "RackMacro.hpp"  // (2026-11-05) wave 3: rack macros
#include "RackXfade.hpp"  // (2026-11-05) wave 3: rack crossfader
#include "Rate.hpp"
#include "SpscQueue.hpp"
#include "Tabs.hpp"
#include "Transition.hpp"
#include "Twin.hpp"
#include "UserBank.hpp"
#include "SendPlaces.hpp"  // (1.7) where a sound of ATELIER can go
#include "LineBus.hpp"  // (lot1512 sounddesign) FOLLOW: the line of another machine
#include "VoiceBus.hpp"  // (SONS2 voix) the sound of each machine for the VOCODER
#include "ParamBank.hpp"
#include "SurfaceUndo.hpp"  // (corr2 surface, T12) one gesture back on a replica with no Undo
#include "NamePage.hpp"
#include "StepClip.hpp"
#ifdef PUSHRACK_APP
#include "AppLink.hpp"
#include "PadAsk.hpp"
#endif
#include "PatternClip.hpp"  // (souris) the whole pattern: copy, paste, double, clear
#include "Feel.hpp"  // (2026-11-17, SONS3 jeu) HUMAN
#include "Tuning.hpp"  // (2026-11-17, SONS3 jeu) TUNING
#include "MachineFreeze.hpp"  // (freeze, 22/11) FREEZE
#include "SelectHelp.hpp"     // (lot 0812I, gestes2) Select = the help only
#include "XlPlay.hpp"  // (lot 0612, lcxl2) the Launch Control XL plays the machines
#include "XlFree.hpp"  // (lot 0612, xlultime) the XL's free controls (LEARN, ORAGE FX)
#include "RackGen.hpp"  // (lot 0812C, genrack) the style of the rack, its GEN in two times
#include "Liberty.hpp"  // (lot 1212 styles) LIBERTE, the dose of GEN out of its style
#include "Groove.hpp"  // (lot2012 rack) the GROOVE of a voice of Core
#include "../theory/Theory.hpp"

#include <chrono>  // (lot 0812C live) cpuShare
#include "CpuShare.hpp"  // (corr flux F22)
#include "Doze.hpp"  // (corr flux F21)
#include "StripDose.hpp"  // (corrjeu) the strip at rest
#include <cstdarg>
#include <cstdio>

struct Instrument : Module {
	// --- identity -------------------------------------------------------------
	virtual const char* pushName() const = 0;      // <= 8 chars
	virtual push::PushColor pushColor() const = 0;
	virtual push::ButtonColor slotColor() const = 0;  // tri-color for the slot button

	// --- called from this module's process() --------------------------------
	virtual void onPushEvent(const push::PushEvent& e) = 0;
	virtual void onFocusChanged(bool focused) { (void) focused; }
	/// Full redraw of the Push view (pads, lower row, scene buttons, lines 0-2,
	/// forwarded button LEDs).
	virtual void render(core::Canvas& c) = 0;
	/// The names (and current values) of the row above the pads and of the scene
	/// buttons: the plain layer, or the Shift layer. Shown while Select or Shift
	/// is held, and "name: value" for two seconds after a press (core/Guide.hpp).
	/// Called from process() at the redraw: fixed buffers, nothing allocated.
	/// The machines declare theirs in their surface (machines/*/Push*.hpp), which
	/// draws it itself; an instrument written here overrides this.
	virtual void legend(core::Legend& l, bool shiftLayer) const {
		(void) l;
		(void) shiftLayer;
	}
	/// One 24 ppqn tick of the global clock (only while running).
	virtual void onTick(int64_t tick) { (void) tick; }
	virtual void onTransportReset() {}
	/// Offline, once the transport has stopped, before the export preroll.
	virtual void prepareExport() {}
	/// (lot 0812F finitions) Core's PANIC (Delete + Stop held 1 s), on this
	/// module's audio thread: empty what rings for ever (an infinite space, a
	/// latched FREEZE...). Nothing saved is touched.
	virtual void onPanic() {}
	/// (lot36) PANIC of the application's window, for every machine or this one, on its audio thread:
	/// all it holds let go (a finger, LATCH, HOLD, an arpeggio, a note another machine holds here),
	/// then the tails, as onPanic(). The sequence plays on. A machine that holds more than its
	/// latch says so here.
	virtual void onHush() {
		if (latchState() == 1)
			latchToggle();
		onPanic();
	}
	// --- rack transitions (optional; core/Transition.hpp) ---------------------------
	/// A rack transition of the Session page. kind: transition::Kind (0 = none,
	/// 1 BUILD, 2 CUT, 3 BREAKDOWN, 4 FADE); progress 0 -> 1 over the waiting
	/// bars, once per tick, after the scenes waiting for the bar were taken and
	/// before onTick(). On the landing downbeat: progress 1, then kind 0, both
	/// in the same process(): act on each call here (audio thread), never store
	/// it for processAudio(), or the landing is lost.
	virtual void onTransition(int kind, float progress) {
		(void) kind;
		(void) progress;
	}
	/// The rack ENERGY of the Session page (its strip): offset in [-1, +1],
	/// 0 = neutral. Called when it moves.
	virtual void onRackEnergy(float offset) { (void) offset; }
	// --- live batch (2026-11-05, charter § live) -------------------------------------
	/// The rack FILL (Session: Accent held), audio thread: true while held.
	virtual void onRackFill(bool on) { (void) on; }
	/// (lot 1212 jointures) What SENTIER's section takes out of the mix, audio
	/// thread: bit 1 (sentier::kVaryKick) = a drum machine's kick leaves (its
	/// other tracks play on). 0 = nothing out. Core takes the bass machines out
	/// of its own mix: they need nothing here.
	virtual void onSongMute(uint8_t bits) { (void) bits; }
	/// (2026-11-12, final) The last rack ENERGY and the rack FILL now, for a
	/// machine that reads them in processAudio() (core/RackNrg.hpp says how a
	/// machine takes them, the same way everywhere).
	float rackEnergyNow() const { return rackEnergyNow_; }
	bool rackFillNow() const { return rackFillNow_; }
	float rackEnergyNow_ = 0.f;
	bool rackFillNow_ = false;
	int rackReachSeen_ = 0;  // (lot 0812B) the rack's reach last seen (core/RackNrg.hpp): a change tells it again
	// --- (2026-11-13, ultime) the rack's GEN / MUTATE / ANCHOR ---------------------
	/// Session: a scene held + New = MUTATE of every machine that scene plays,
	/// + Shift + New = GEN, + Delete + New = back to the anchors. Push Core asks
	/// (askRack, any thread), process() takes it on this module's audio thread
	/// and calls these, which do what the machine's own New, Shift + New and
	/// Delete + New do (its moment: the next bar or at once, its Undo, its
	/// words). `seed` 0 = the machine's own dice; `style` / `kind` -1 = its own
	/// (MUTATE: every kind, as New); `amount` < 0 = its own. Default: nothing.
	/// A machine that has them says rackGenHas() (its relay, at the end of its
	/// instruments/<Machine>.cpp).
	virtual bool rackGenHas() const { return false; }
	/// (corrjeu) What the machine misses to answer a rack GEN or MUTATE ("GRAINE: no
	/// sample"), nullptr = nothing. Asked on its own thread, read by Push Core.
	virtual const char* rackGenBare() const { return nullptr; }
	std::atomic<const char*> rackBare{nullptr};
	// The UI must not read the sequencer while GEN writes it. Published by the
	// audio thread after the panel and the notes have both been updated.
	std::atomic<bool> genWriting{false};
	virtual bool genInProgress() const { return false; }
	virtual void serviceGenSave() {}  // UI only, outside the engine lock
	/// (lot2012 retourA) A relay absent = the gesture does nothing here: said
	/// idle (rackIdle), the rack's Undo leaves this machine's own Undo alone.
	virtual void rackGen(uint32_t seed, int style, float amount, const char* label) {
		(void) seed;
		(void) style;
		(void) amount;
		(void) label;
		rackIdle();
	}
	virtual void rackMutate(uint32_t seed, int kind, float amount, const char* label) {
		(void) seed;
		(void) kind;
		(void) amount;
		(void) label;
		rackIdle();
	}
	virtual void rackAnchor(const char* label) {
		(void) label;
		rackIdle();
	}
	/// (lot2012 retourA) A relay whose gesture kept nothing in the machine's
	/// Undo (no anchor yet, already at the anchor...) calls rackIdle(): the
	/// rack's Undo then sends no Undo here (it would take back a gesture of
	/// the hand's, not the rack's). rackDid: 2 asked, not taken yet; 1 the
	/// last rack gesture changed something; 0 it did nothing (any thread reads).
	void rackIdle() { rackIdle_ = true; }
	bool rackIdle_ = false;
	std::atomic<int> rackDid{0};
	/// A relay that does it at once: idle when the machine's Undo kept nothing
	/// since `stampBefore` (undoStamp() read before the gesture).
	void rackIdleIfNoKeep(uint32_t stampBefore) {
		if (undoStamp() == stampBefore)
			rackIdle();
	}
	// (lot 0812C, genrack) THE STYLE OF THE RACK, THE SCENE HELD, TWO TIMES
	// (core/RackGen.hpp). Its styles by name (the numbers of its GEN page, as
	// rackGen's `style`): Core's genre becomes its own style by name
	// (rackStyleFor; -1 = nothing close, it keeps its own). None by default.
	virtual int rackStyleCount() const { return 0; }
	virtual const char* rackStyleName(int i) const { (void) i; return ""; }
	virtual int rackStyleFor(int genre) const {
		return core::rackgen::localStyleOf(buttonMapName(), genre, rackStyleCount(), [this](int i) { return rackStyleName(i); });  // (corr2 genres, N10)
	}
	// (lot 1212 styles) LIBERTE (core/Liberty.hpp): Shift + New held + encoder 8,
	// the same place on every machine that has it (libertyHas). Kept here,
	// saved "pushLiberty" (absent = 0: the style to the bit); the machine gets
	// it by libertySet (on a turn, on a patch loaded) and uses it at each GEN.
	virtual bool libertyHas() const { return false; }
	virtual void libertySet(float amount) { (void) amount; }
	/// (ergo) The New held has set LIBERTE and Shift is gone: letting it go must fire nothing
	/// (no GEN, no MUTATE). A machine that fires on the press of New has nothing to do.
	virtual void newSpent() {}
	/// (lot2012 retourA) Its GEN style is FREE: a GEN plays LIBERTE at least
	/// core::kFreeFloor (core::libertyDose); the screens show that dose.
	virtual bool libertyFree() const { return false; }
	/// The LIBERTE a GEN of this machine plays now (FREE: at least 50 %).
	float libertyPlayed() const { return core::libertyDose(liberty_, libertyFree()); }
	void libertyFlash();  // the dose turned, said (FREE: the one that plays)
	/// (lot1512 surface) The machine's GEN page is up (PAS:GEN, CHANT's
	/// +STYLE): there Select + encoder 1 (Style) turns LIBERTE and line 1 shows
	/// it (block 3), on every machine that has a GEN page. False: none.
	virtual bool genPageShown() const { return false; }
	float liberty() const { return liberty_; }
	/// A turn of encoder 8 while Shift + New is held (1 % a step).
	void libertyTurn(int delta) {
		float v = liberty_ + 0.01f * static_cast<float>(delta);
		liberty_ = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		libertySet(liberty_);
	}
	/// (corr surface, B10 / T4) LIBERTE OF THE RACK: Push Core (Session, Shift +
	/// New held + encoder 8) gives one dose to every machine that has it; taken
	/// at this module's next block (any thread). -1 = nothing asked.
	std::atomic<float> libertyAsk{-1.f};
	void askLiberty(float v) { libertyAsk.store(v < 0.f ? 0.f : (v > 1.f ? 1.f : v), std::memory_order_release); }
	/// 1 = it reads what others GEN (FORET's kick, CANOPEE's chords): the
	/// rack asks it once those have landed. 0 = at once (default).
	virtual int rackGenPhase() const { return 0; }
	/// A GEN of the rack into its pattern `pattern` that does not play (the
	/// scene held is not the scene that plays): written at once, never
	/// launched, the notes only (its sound is the one that plays), one entry
	/// of its Undo. rackIntoHas() false: the rack leaves it alone there.
	virtual bool rackIntoHas() const { return false; }
	virtual void rackGenInto(int pattern, uint32_t seed, int style) {
		(void) pattern;
		(void) seed;
		(void) style;
	}
	/// (lot 0812F, scenes) THE TARGET OF THE RACK (core::rackgen::Target):
	/// NOTES / SOUND alone, or ALL (each machine its own TARGET, as before).
	/// rackTargetCan(t, into): this machine's GEN can write `t` alone (`into`:
	/// into a scene that does not play, rackGenInto); false = the rack leaves
	/// it as it plays (counted). Default: ALL only. During rackGen /
	/// rackGenInto, rackTarget() is the target asked (ALL otherwise).
	virtual bool rackTargetCan(int t, bool into) const {
		(void) into;
		return t == core::rackgen::T_ALL;
	}
	int rackTarget() const { return rackTarget_; }
	int rackTarget_ = core::rackgen::T_ALL;
#ifdef PUSHRACK_APP
	/// (souris) AN EXAMPLE OF THE HELP: askRack(RACKGEN_GEN, seed, genre, scene, T_BOTH). On the
	/// bar (at once when stopped) the machine goes to `scene`, empty, and writes there the notes and
	/// a sound, as its first GEN does: one entry of its Undo. How it can:
	enum ExampleHow {
		EX_ASK,   // the scene written, then launched by whoever asked (its GEN takes several blocks)
		EX_INTO,  // rackGenInto() writes the sound too: written, then launched
		EX_HERE,  // rackGenInto() writes the notes alone: exampleGo(), then exampleGen()
	};
	virtual ExampleHow exampleHow() const { return rackIntoHas() ? EX_INTO : EX_HERE; }
	/// The scene plays, empty (what played stays in its own).
	virtual void exampleGo(int scene) { running() ? launchPattern(scene) : selectPattern(scene); }
	/// GEN of what plays, at once: the notes and a sound.
	virtual void exampleGen(uint32_t seed, int style) { rackGen(seed, style, -1.f, "example"); }
	void exampleDo();
	struct Example {
		uint32_t seed = 1;
		int style = -1, into = -1;
		bool on = false;
	} example_;
#endif
	/// (2026-11-13, ultime) The insert of Core's channel this machine is heard
	/// on, from the machine (its SEND/DUCK page, a next wave): Push Core opens
	/// the console there (Volume > INSERT, that channel selected). `sub` 0 =
	/// INSERT, 1 = INSERT 2. Any thread; taken at Core's next redraw.
	std::atomic<int> channelInsertAsk{0};
	void askChannelInsert(int sub = 0) { channelInsertAsk.store(sub == 1 ? 2 : 1, std::memory_order_release); }
	std::atomic<int> rackAsk{core::RACKGEN_NONE};
	std::atomic<uint32_t> rackAskSeed{0};
	std::atomic<int> rackAskGenre{-1};    // (lot 0812C) the style of the rack (core::rackgen::Genre), -1 = its own
	std::atomic<int> rackAskPattern{-1};  // (lot 0812C) the pattern of the scene held, -1 = what it plays
	std::atomic<int> rackAskTarget{core::rackgen::T_ALL};  // (lot 0812F, scenes) the target of the rack
	/// Push Core: `what` (core::RackGenAsk) with the dice `seed`, taken at this
	/// module's next process(). (lot 0812C) `genre`: the style of the rack;
	/// `pattern`: the pattern scene held asks of it (GEN into it when it does
	/// not play and the machine can, rackIntoHas).
	void askRack(int what, uint32_t seed, int genre = -1, int pattern = -1, int target = core::rackgen::T_ALL) {
		rackAskSeed.store(seed, std::memory_order_relaxed);
		rackAskGenre.store(genre, std::memory_order_relaxed);
		rackAskPattern.store(pattern, std::memory_order_relaxed);
		rackAskTarget.store(target, std::memory_order_relaxed);  // (lot 0812F, scenes)
		rackDid.store(2, std::memory_order_relaxed);             // (lot2012 retourA) asked, not taken yet
		rackAsk.store(what, std::memory_order_release);
	}
	/// Select + scene button: recall scene n as it was stored by hand, dropping
	/// what AUTO STORE kept since. False = nothing stored there (nothing done).
	virtual bool reloadStoredScene(int scene) { (void) scene; return false; }
	/// (lot 0812) Duplicate + a rack scene on the Session page: what the
	/// machine plays copied into its scene `scene`, as its own Duplicate +
	/// scene button does. rackCopyHas(): it can (else Session keeps a link to
	/// the pattern that plays, as before).
	virtual bool rackCopyHas() const { return false; }
	virtual void rackCopyScene(int scene) { (void) scene; }
	/// (lot 0812F finitions) Duplicate + scene + another scene on Session: its
	/// pattern (scene) `from` copied into `to`, content and all, one entry of
	/// its Undo. rackCopyFromHas(): it can (else Session copies the map only).
	virtual bool rackCopyFromHas() const { return false; }
	/// (corrjeu) Scene `scene` emptied as its own Delete + scene does (its Undo brings it back):
	/// SENTIER's Undo of a GEN that had copied a scene there. With rackCopyFromHas().
	virtual void rackClearScene(int scene) { (void) scene; }
	/// (corrjeu) The machine's name for the roles of the scenes (core/SceneRoles.hpp): CHANT's
	/// Push name becomes what it plays ("CT>CANOP", "RAC+CANO").
	virtual const char* rackKind() const { return pushName(); }
	virtual void rackCopySceneFrom(int from, int to) {
		(void) from;
		(void) to;
	}
	// --- (2026-11-05) wave 3: the rack crossfader (core/RackXfade.hpp) -------------
	/// The machine slides its sound toward a scene's by hand (Session, Shift +
	/// the strip). False (by default): it stays as it plays.
	virtual bool rackXfadeHas() const { return false; }
	/// Audio thread: the hand at `x` (0 = what played when it came, 1 = the
	/// sound of the machine's scene `pattern`, the one rack scene B asks of it;
	/// -1 = B asks nothing of it).
	virtual void onRackXfade(int pattern, float x) {
		(void) pattern;
		(void) x;
	}
	/// Audio thread: it ends, core::XF_TAKE (rack scene B is being launched:
	/// keep B's sound; the scene left keeps what it had), XF_BACK (what played
	/// back) or XF_DROP (another scene came: keep what is there).
	virtual void onRackXfadeEnd(int how) { (void) how; }
	/// Written by Push Core, read by process() (core::xfadePack).
	qt::Timed<uint64_t> xfadeAsk{0};
	core::XfadeReceiver xfadeRx_;
	/// (2026-11-05) wave 3: rack macros (core/RackMacro.hpp): the cells of
	/// Core's macros that are this module's, written at each sample they move.
	core::MacroReceiver macroRx_;
	/// (2026-11-12, final) The scene playing when the macros last looked: a
	/// change (from Session, or the machine's own scene buttons) = soft takeover.
	/// A machine that recalls a state another way calls macroRx_.rebase().
	int macroPatternSeen_ = -2;
	/// (2026-11-12, final) The tab shown was pressed again: its next sub-page.
	bool tabAgain_ = false;
	int tabAgainFrom_ = 0;
	core::TabJump tabJump_;  // (2026-11-13, r1) a tab held + scene button n = its sub-page n
	int tabJumpTo_ = 0;
	/// A macro learns: an encoder turn of this machine joins it (true = taken).
	bool macroLearnEvent(const push::PushEvent& e);
	virtual void processAudio(const ProcessArgs& args) = 0;
	// --- pattern scenes (optional) --------------------------------------------
	// An instrument with patterns overrides these and appears as a column of
	// Push Session. selectPattern() must do exactly what its own pattern
	// button does: the change lands on the instrument's own boundary.
	virtual int patternCount() const { return 0; }       // up to 8
	virtual int currentPattern() const { return -1; }    // the one playing
	virtual int queuedPattern() const { return -1; }     // the one waiting, -1 = none
	/// (corrjeu) LAST (core/StepExtras.hpp): when the machine goes to another scene by itself.
	/// queuedLeft(): the ticks of the machine before the one waiting comes in (-1: Core's next
	/// bar). chainBarsLeft(): its own chain, the bars of Core left, this one with them; or
	/// chainTicksLeft(), in ticks of the machine. 0 = it stays.
	virtual int64_t queuedLeft() const { return -1; }
	virtual int chainBarsLeft() const { return 0; }
	virtual int64_t chainTicksLeft() const { return 0; }
	bool lastLap(int64_t lap, int64_t ahead) const;
	virtual uint32_t usedPatterns() const { return 0; }  // bit n: pattern n holds something
	virtual void selectPattern(int pattern) { (void) pattern; }
	/// A whole-rack scene with EVERYBODY ON THE BAR: called on the bar line,
	/// before the tick of that bar is played. The pattern plays now, from its
	/// first step, whatever boundary selectPattern() would wait for.
	virtual void launchPattern(int pattern) { selectPattern(pattern); }
	/// The instrument can be silent: the Session page stops it with a press on
	/// the pattern that plays.
	virtual bool patternStops() const { return false; }
	virtual void stopPattern() {}
	/// It plays nothing (2026-11-02): by default no pattern plays. A machine
	/// that plays with no pattern called says false then.
	virtual bool patternSilent() const { return currentPattern() < 0; }
	/// Requests from outside and what this instrument publishes (see Shared.hpp).
	core::PatternLink patterns;
	/// The same for the eight note loops (RecordMode::Loop), which the base
	/// class publishes and launches by itself.
	core::PatternLink loops;

	// --- RATE (optional; core/Rate.hpp) ---------------------------------------------
	// A machine with a clock of its own (a sequencer, phrases, brains, an
	// arpeggio) plays it at one of the eight rates of Core's tempo. It declares
	// the Rack param of its RATE (a switch 0..7, NORMAL = 4, the last param of the
	// module) and reads it into its core::RateClock. The gesture is the same on
	// every machine and handled here: hold Double, the scene buttons are the
	// eight rates (top = 1/4 TIME ... NORMAL lit green ... bottom = QUAD); a
	// press = that rate, on Core's next bar. Double alone (a tap) is Double, as
	// ever (it acts when it is let go). Double is lit while the machine does
	// not play at NORMAL, and blinks while a new rate waits for the bar.
	/// The Rack param of the machine's RATE, -1 = it has none.
	virtual int rateParam() const { return -1; }
	/// The rate that plays now (a new one waits for Core's bar).
	virtual int ratePlaying() const { return rateAsked(); }
	/// A machine of the family without a RATE (BRUME, ORAGE): why, on one line.
	/// Double held then says it, and the scene buttons do nothing meanwhile.
	virtual const char* rateAbsent() const { return nullptr; }
	/// The rate the RATE control asks for (NORMAL when there is none).
	int rateAsked() const {
		int id = rateParam();
		return id >= 0 && id < static_cast<int>(params.size()) ? core::rateOf(params[id].value) : core::RATE_NORMAL;
	}

	// --- the Device button (optional; core/Device.hpp) ---------------------------
	/// The pages of the machine's own controls after its first page: plain data,
	/// declared next to its surface. nullptr = it has one page only.
	virtual const core::DeviceMap* deviceMap() const { return nullptr; }
	/// The machine's surface has a legend of its own for that layer (it draws it
	/// itself): while it is shown, a page leaves the display alone.
	virtual bool surfaceLegend(bool shiftLayer) const {
		(void) shiftLayer;
		return false;
	}
	// --- the LIVE page (optional; core/Live.hpp, the charter § 11) ---------------
	/// The machine's eight encoders of Note are a LIVE page (assignable).
	virtual bool liveHas() const { return false; }
	/// Audio thread: LIVE encoder `slot` turned from outside (Push Core's
	/// console), as the encoder of Note turns it (its Undo, its law).
	virtual void liveTurn(int slot, int delta, bool fine) {
		(void) slot;
		(void) delta;
		(void) fine;
	}
	/// Audio thread, at the redraw: the name and the value of LIVE encoder
	/// `slot` as Note shows them; its target in the MOD table (-1 = its own).
	virtual int liveText(int slot, char* name, size_t nameSize, char* value, size_t valueSize) const {
		(void) slot;
		if (nameSize)
			name[0] = 0;
		if (valueSize)
			value[0] = 0;
		return -1;
	}
	/// (lot 0812C live, ANALYSE_0712 D4) The XL's TRACKS: a drum machine's
	/// tracks muted from Core (the Launch Control XL, plane 2, bottom row),
	/// as its own row of mutes would (its MUTE on the bar, `now` at once).
	/// Any thread asks; process() takes it on this module's audio thread.
	std::atomic<uint32_t> trackMuteAsk{0};  // bit t: track t turned over; bit 31: now
	void askTrackMute(int t, bool now) {
		if (t >= 0 && t < 31)
			trackMuteAsk.fetch_or((1u << t) | (now ? 0x80000000u : 0u), std::memory_order_acq_rel);
	}
	/// The machine has such tracks (FORET): their count, 0 = none.
	virtual int trackMuteCount() const { return 0; }
	/// Its tracks muted now, a bit each (any thread: a read for the LEDs).
	virtual uint32_t trackMutes() const { return 0; }
	/// Audio thread: track `t` turned over (its own gesture).
	virtual void trackMuteTake(int t, bool now) {
		(void) t;
		(void) now;
	}
	/// What the others read (Push Core's console, the panel): any thread.
	core::LiveShown liveShown;
	/// Push Core's console turns a LIVE encoder (any thread: detents added up),
	/// taken by process() on this module's audio thread.
	/// (2026-11-03) LIVE 9-16 too, page 2 of Core's deck (core/Live.hpp).
	std::atomic<int> liveAsk[core::kLiveAll] = {};
	std::atomic<bool> liveAskFine{false};
	void askLiveTurn(int slot, int delta, bool fine) {
		if (slot < 0 || slot >= core::kLiveAll || !delta)
			return;
		liveAskFine.store(fine, std::memory_order_relaxed);
		liveAsk[slot].fetch_add(delta, std::memory_order_acq_rel);
	}
	/// (2026-11-03) What the player put on the LIVE page, for Push Core's deck
	/// (page 2: LEARN armed from the deck, Delete + a finger = its default).
	/// nullptr = none. Read on any thread only through its atomics (askSet).
	virtual core::Live* liveAssigns() { return nullptr; }
	/// (2026-11-05, MOD by gesture) The machine's jacks and routes
	/// (core/ModIn.hpp): MOD (Add Track) held + an encoder = that setting
	/// modulated by its LFO (Instrument::process() hands the button, the turn
	/// and the pads on). nullptr = the machine has none (MOD says so).
	virtual core::ModIn* modGesture() { return nullptr; }
	/// (2026-11-14, r2) The common sources of the routes (core/ModIn.hpp
	/// ModSources): a note (or a hit) of the machine started since the last call,
	/// its velocity in `vel` (0..1). Called by process() at every sample, before
	/// processAudio(); it starts the envelope ENV, takes VEL and RND NOTE. Declared
	/// at the end of the machine's class (what it plays: its sequence, its pads).
	virtual bool modNoteNow(float& vel) {
		(void) vel;
		return false;
	}
	/// (corr flux F17, T51) The pitch of the note modNoteNow() just gave (volts,
	/// 0 V = C4), for the source NOTE. False: the machine has none (NOTE stays).
	virtual bool modNotePitch(float& volts) {
		(void) volts;
		return false;
	}
	/// (lot1512 sounddesign) True: the machine adds ModIn::penvSemisNow() to the
	/// pitch of its notes (page MOD:PITCH, Amount in semitones). False: the page
	/// says "none" (the source P ENV is still there for any route).
	virtual bool pitchEnvHas() const { return false; }
	/// (lot1512 sounddesign, suite) The macros' step locks: the step the machine's
	/// sequence plays now (-1 = none: stopped, no sequence) and the step held for a
	/// lock (-1 = none; page MOD:MACRO's encoders then write that step's locks).
	virtual int macroStepNow() const { return -1; }
	/// (lot1512, suite) The step of the line it follows (-1: none). A follower
	/// whose own sequencer is stopped takes it for its macros' step locks.
	int followStep_ = -1;
	int macroStepHeard() const {
		const int own = macroStepNow();
		return own >= 0 ? own : followStep_;
	}
	virtual int macroStepHeld() const { return -1; }
	/// (lot1512 sounddesign) FOLLOW (core/LineBus.hpp): the notes this machine
	/// plays now, as a driver would send them (pitch as it moves, gate, velocity
	/// and accent, slide, a number a note). False: it gives no line. Called
	/// only while a follower wants it.
	virtual bool lineNow(core::NoteFrame& f) {
		(void) f;
		return false;
	}
	bool followOn_ = false;     // following now (writes its own note link)
	float followBpm_ = 120.f;   // (lot1512, suite) Core's tempo, for FOLLOW's Delay
	std::unique_ptr<core::FollowShaper> followShaper_;  // made the first time a Delay or a Cond is set
	/// (lot1512, suite) How many voices it follows a line with (by default the
	/// notes it takes from a driver); a machine that takes no driver's notes
	/// but follows (CHANT, ROSEE) says it here and plays them in followTakes().
	virtual int followVoicesOf() const { return linkVoices(); }
	/// The line as it plays it this sample; false = through the note link (as a
	/// driver's notes). An empty frame (no channel): every note it holds let go.
	virtual bool followTakes(const core::NoteFrame& f) {
		(void) f;
		return false;
	}
	/// (29/12) How many notes it takes from a machine that NAMES it (CHANT: WHO PLAYS IT, Plays), wherever it is:
	/// those of a driver next door, else those it follows a line with (ROSEE, GRAINE: they take none from their
	/// neighbours, an old session stays as it was). UI and audio threads.
	int namedVoices() const {
		const int n = linkVoices();
		return n > 0 ? n : followVoicesOf();
	}
	bool named_ = false;  // it plays the notes of the machine that named it now
	/// Those notes, for a machine that reads no note link itself: followTakes() plays them, before the line it
	/// follows. False: nobody writes any. Audio thread.
	bool namedTick(const ProcessArgs& args) {
		if ((!named_ && !melodyLink.live(args.frame)) || linkVoices() > 0 || followVoicesOf() <= 0)
			return false;
		core::NoteFrame f;
		const bool on = melodyLink.take(args.frame, false, false, f);
		if (!on)
			f = core::NoteFrame();
		if (freeze_.active())
			freezeNotes(on, f);
		followTakes(f);
		named_ = on;
		return on;
	}
	void followStop() {
		noteLink.drop(followWho());
		followTakes(core::NoteFrame());
	}
	bool followWants() {  // awake while it follows a machine (its notes come from there)
		core::ModIn* m = modGesture();
		return followOn_ || (m && m->followFrom >= 0);
	}
	int64_t followWho() const { return -3 - id; }  // the follower's name in its own note link
	void followTick(const ProcessArgs& args) {
		core::ModIn* m = modGesture();
		if (!m)
			return;
		m->followVoices = rackMachine_ >= 0 ? followVoicesOf() : 0;
		if (m->followFrom < 0 || m->followVoices <= 0) {
			followStep_ = -1;
			if (followOn_)
				followStop();
			if (followOn_ && followShaper_)
				followShaper_->reset();  // a delay of a line no more followed: forgotten
			followOn_ = false;
			m->followState = core::ModIn::FS_OFF;
			return;
		}
		core::LineBus& bus = core::LineBus::get();
		int st = core::ModIn::FS_PLAYING;
		core::NoteFrame f;
		if (m->followFrom == rackMachine_)
			st = core::ModIn::FS_SELF;
		else if (bus.loops(rackMachine_, m->followFrom, args.frame))
			st = core::ModIn::FS_LOOP;
		else {
			bus.setFollows(rackMachine_, m->followFrom, args.frame);
			if (!bus.read(m->followFrom, args.frame, f, &followStep_))
				st = core::ModIn::FS_WAITING;
		}
		if (st != core::ModIn::FS_PLAYING) {
			followStep_ = -1;
			if (followOn_)
				followStop();
			followOn_ = st == core::ModIn::FS_WAITING;  // awake: the line comes back at once
			m->followState = st;
			return;
		}
		core::NoteFrame play = core::followLine(f, m->followOct, m->followSemi, m->followVoices);
		if (m->followDelay > 0 || m->followCond > 0 || followShaper_) {  // (lot1512, suite) Cond and Delay
			if (!followShaper_) {
				followShaper_.reset(new core::FollowShaper());
				followShaper_->reset();
			}
			const int di = m->followDelay >= 0 && m->followDelay < core::kFollowDelays ? m->followDelay : 0;
			const float bpm = followBpm_ > 1.f ? followBpm_ : 120.f;
			const int64_t delay = static_cast<int64_t>(std::lround(core::kFollowDelaySteps[di] * 15.f / bpm * args.sampleRate));
			play = followShaper_->step(play, args.frame, delay, m->followCond);
			play.instr = f.instr;  // (lot2012 rosee3) the instrument asked, as the line says it now
			play.instrGen = f.instrGen;
		}
		followOn_ = true;
		if (followTakes(play)) {  // (lot1512, suite) CHANT, ROSEE: they play it themselves
			m->followState = core::ModIn::FS_PLAYING;
			return;
		}
		const int role = play.channels > 1 ? core::NoteLink::Chords : core::NoteLink::Lead;
		m->followState = noteLink.write(args.frame, followWho(), play, role, "FOLLOW") ? core::ModIn::FS_PLAYING : core::ModIn::FS_TAKEN;
	}
	void lineShare(const ProcessArgs& args) {
		if (rackMachine_ < 0)
			return;
		core::LineBus& bus = core::LineBus::get();
		if (!bus.wanted(rackMachine_, args.frame))
			return;
		core::NoteFrame f;
		if (lineNow(f))
			bus.publish(rackMachine_, args.frame, f, macroStepNow());  // (lot1512, suite) its step, for the follower's locks
	}
	/// (r2) The common pages of the sources (core/ModPages.hpp) are not reached
	/// now (ROSEE SIMPLE: they are behind EXPERT).
	virtual bool modPagesHidden() const { return false; }
	/// (2026-11-14, r2, modulation.md D-N7) The insert whose settings are targets
	/// under key prefix `element` ("" = the machine's, "3" = track 3's...), or
	/// nullptr: a target of an effect not chosen there is shown "idle".
	virtual const core::InsertState* modInsertState(const char* element) const {
		(void) element;
		return nullptr;
	}
	/// (r2) Any other target that does nothing now (a native of an engine not
	/// chosen...): index `index` of the machine's ModTable. False by default.
	virtual bool modTargetIdle(const core::ModTable& table, int index) const {
		(void) table;
		(void) index;
		return false;
	}
	/// (parnote) The machine reads the sources PER NOTE (MSRC_NENV..) voice by voice: which
	/// settings take them now (the engine that plays). Two together: modHasNotes() for the
	/// page NOTE and the pads, modTargetNote() for each route.
	virtual bool modHasNotes() const { return false; }
	virtual bool modTargetNote(const core::ModTable& table, int index, int source) const {
		(void) source;
		(void) table;
		(void) index;
		return false;
	}
	static bool modNoteThunk(const void* ctx, const core::ModTable& table, int index, int source);
	static bool modIdleThunk(const void* ctx, const core::ModTable& table, int index);
	core::ModPages modPages_;

	// --- (corrmod) every setting MOD takes, as a target -------------------------------------
	// The rack's macros, the Launch Control XL, the lanes and PAGE MUTATE reach a
	// control by a number (autoTarget). A setting that has none, but is in the
	// machine's ModTable, gets one from its key (core::ModTarget::autoId); a setting
	// of the common pages of MOD gets core::kAutoPageBit + its place. A machine
	// says its table, what encoder `enc` turns now (a ref of the table, -1 = none)
	// and reads / writes a ref, in its own units, the setting itself (not as a jack
	// or a route moves it). refGet false = the ref is not reachable that way.
	virtual const core::ModTable* refTable() const { return nullptr; }
	/// (app LIENS) The table of the routes, on every machine that has some.
	virtual const core::ModTable* modTableOf() const { return refTable(); }
	/// (2026-12-25, instruments) The name of entry `i` of that table as the machine plays now (CANOPEE: the
	/// instrument, not its host). False: the table's.
	virtual bool refShown(int i, char* out, size_t size) const {
		(void) i;
		(void) out;
		(void) size;
		return false;
	}
	virtual int refUnder(int enc) const {
		(void) enc;
		return -1;
	}
	virtual bool refGet(int ref, float& v) const {
		(void) ref;
		(void) v;
		return false;
	}
	virtual void refSet(int ref, float v) {
		(void) ref;
		(void) v;
	}
	/// The entry of the table encoder `enc` turns, for what is said of its links (the
	/// finger put on it, a refusal): the machines whose params are their refs give them too.
	virtual int modRefUnder(int enc) const { return refUnder(enc); }
	/// The target of a ref for knob `k` of the XL's column (XlPlay.hpp, OWN).
	int xlRef(int k, int ref) const {
		const core::ModTable* t = refTable();
		float v = 0.f;
		if (!t || ref < 0 || !refGet(ref, v))
			return -1;
		RefSeen& s = xlRefs_[k & 3];
		if (s.ref != ref) {
			s.ref = ref;
			s.index = t->findRef(ref);
		}
		return s.index >= 0 ? t->t[s.index].autoId : -1;
	}
	/// The target of encoder `enc` from the table, -1 = none.
	int refTarget(int enc) const {
		const core::ModTable* t = refTable();
		const int ref = t ? refUnder(enc) : -1;
		float v = 0.f;
		if (ref < 0 || !refGet(ref, v))
			return -1;
		RefSeen& s = refSeen_[enc & 7];
		if (s.ref != ref) {
			s.ref = ref;
			s.index = t->findRef(ref);
		}
		return s.index >= 0 ? t->t[s.index].autoId : -1;
	}
	static bool isRefTarget(int target) { return target >= core::kAutoRefBit; }
	static bool isPageTarget(int target) { return target >= core::kAutoPageBit && target < core::kAutoRefBit; }
	const core::ModTarget* refOf(int target) const {
		const core::ModTable* t = refTable();
		if (!t)
			return nullptr;
		RefSeen& s = refIds_[(target ^ (target >> 7)) & 63];
		if (s.ref != target) {
			s.ref = target;
			s.index = t->findAuto(target);
		}
		return t->valid(s.index) ? &t->t[s.index] : nullptr;
	}
	struct RefSeen {
		int ref = -1, index = -1;
	};
	mutable RefSeen refSeen_[8], refIds_[64], xlRefs_[4];
	core::ModIn* modOf() const { return const_cast<Instrument*>(this)->modGesture(); }
	/// Encoder `enc` where the player is: a common page of MOD, a page, the machine.
	int hereTarget(int enc) const {
		if (modPages_.open()) {
			core::ModIn* m = modOf();
			return m ? modPages_.target(*m, enc) : -1;
		}
		return sharedFxPage_.open() ? -1 : pageTarget(enc);
	}
	/// (lot 7) A target encoder `enc` turns that a LEARN (a macro of the rack, a knob of the XL)
	/// takes and that no lane records: a choice of what a page shows. -1 = none.
	virtual int learnOnly(int enc) const {
		(void) enc;
		return -1;
	}
	/// What the machine's encoder `enc` turns, its page of controls aside.
	int ownTarget(int enc) const {
		const int t = autoTarget(enc);
		return t >= 0 ? t : refTarget(enc);
	}
	// autoRead / autoWrite / ... of any target of these.
	float targetRead(int target) const {
		if (isRefTarget(target)) {
			const core::ModTarget* r = refOf(target);
			float v = 0.f;
			if (!r || !refGet(r->ref, v) || !(r->max > r->min))
				return 0.f;
			return math::clamp((v - r->min) / (r->max - r->min), 0.f, 1.f);
		}
		if (isPageTarget(target)) {
			core::ModIn* m = modOf();
			return m ? core::modPageRead(*m, target) : 0.f;
		}
		return autoRead(target);
	}
	/// Where a control of a rack macro is now, for its soft takeover (TEMP: not what is bent).
	float macroRead(int kind, int target) {
		tempOpen();
		return kind == core::MK_PARAM ? paramNorm(target) : targetRead(target);
	}
	void targetWrite(int target, float x) {
		if (isRefTarget(target)) {
			const core::ModTarget* r = refOf(target);
			if (!r || !std::isfinite(x))
				return;
			const float v = r->min + (r->max - r->min) * math::clamp(x, 0.f, 1.f);
			refSet(r->ref, r->stepped ? std::round(v) : v);
		}
		else if (isPageTarget(target)) {
			if (core::ModIn* m = modOf())
				core::modPageWrite(*m, target, x);
		}
		else
			autoWrite(target, x);
	}
	float targetDefault(int target) const {
		if (isRefTarget(target)) {
			const core::ModTarget* r = refOf(target);
			float d = 0.f;
			return r && refDefault(r->ref, d) && r->max > r->min ? math::clamp((d - r->min) / (r->max - r->min), 0.f, 1.f) : -1.f;
		}
		if (isPageTarget(target)) {
			core::ModPageCell c;
			core::ModIn* m = modOf();
			return m && core::modPageCellOf(*m, target, c) && c.hi > c.lo ? (c.def - c.lo) / (c.hi - c.lo) : -1.f;
		}
		return autoDefault(target);
	}
	/// The value of a new sound (a double tap): false = none said.
	virtual bool refDefault(int ref, float& v) const {
		(void) ref;
		(void) v;
		return false;
	}
	void targetName(int target, char* out, size_t size) const {
		if (isRefTarget(target)) {
			const core::ModTarget* r = refOf(target);
			std::snprintf(out, size, "%s%s%s", r ? r->prefix : "", r && r->prefix[0] ? ":" : "", r ? r->name : "SETTING");
		}
		else if (isPageTarget(target)) {
			core::ModPageCell c;
			core::ModIn* m = modOf();
			std::snprintf(out, size, "%s", m && core::modPageCellOf(*m, target, c) ? c.name : "MOD");
		}
		else
			autoName(target, out, size);
	}
	int targetSteps(int target) const {
		if (isRefTarget(target)) {
			const core::ModTarget* r = refOf(target);
			return r && r->stepped ? static_cast<int>(r->max - r->min + 0.5f) : 0;
		}
		if (isPageTarget(target)) {
			core::ModPageCell c;
			core::ModIn* m = modOf();
			return m && core::modPageCellOf(*m, target, c) && !c.f ? static_cast<int>(c.hi - c.lo + 0.5f) : 0;
		}
		return autoSteps(target);
	}
	// --- (corrmod) MOD: the Undo of its pages, a source armed, refusals, the finger ----------
	core::ModUndo modUndo_;
	/// The machine's own Undo does not hold its routes (ATELIER, LISIERE): this class keeps them.
	virtual bool modKeptByBase() const { return false; }
	/// Encoder `enc` takes MOD though it has no target (ONDE's own links): the turn goes to the machine.
	virtual bool modPassUnder(int enc) const {
		(void) enc;
		return false;
	}
	uint32_t undoStampHere() const { return undoStamp() + userUndoSerial_; }

	bool modUndoEvent(const push::PushEvent& e, bool lanesOurs);
	int armedSource_ = -1;     // MOD + a source's pad, all let go: that source waits for an encoder
	int modSlot_ = -1;         // the source tapped last in this hold of MOD (a slot of ModIn::learning)
	int armCandidate_ = -1;    // the source of the hold now, while no encoder was turned
	float armedLeft_ = 0.f;    // seconds left
	bool armedNow_ = false;    // this event is the armed source's
	int armedRun_ = -1;        // the encoder of the turns under way
	double armedRunAt_ = -1e9;
	double eventClock_ = 0.0;  // seconds of process()
	uint64_t padDown_ = 0;     // the pads the machine holds
	void armEvent(const push::PushEvent& e);
	void armEnd();
	void armDraw(core::Canvas& c);
	int holdSerial_ = 0;       // the holds of MOD, the runs of an armed source
	bool modUndoTaken_ = false;
	/// Encoder `enc` turned for a link: true = no link can be made there, said, nothing moves.
	bool modRefuses(int enc);
	struct Refusal {
		int target = -1;
		float was = 0.f;
		uint32_t turns = 0;
		char name[push::kDisplayColumnWidth + 1] = {};
		int late = -1, frames = 0;  // a machine that moves it on its audio thread: put back when seen
	} refusal_;
	void modRefusalAfter();
	/// (corrmod, M12) A LEARN (a MOD jack, a CV OUT, a LIVE encoder) closes itself 30 s after it
	/// was opened, when the machine loses the Push, or with Note; said. SEVE's: SEVE does it.
	static constexpr float kLearnSeconds = 30.f;
	int learnOpen_ = -1;       // 0-5 a slot of MOD, 100 + n a LIVE encoder
	float learnLeft_ = 0.f;
	bool learnFocus_ = false;  // the machine had the Push since it opened
	int seveSeen_ = -1;
	int learnNow();
	void learnClose();
	void learnWatch(core::Canvas& c);
	void modTouch(const push::PushEvent& e);
	void columnName(int line, int enc, char* out, size_t size) const;
	/// A LEARN (macro, XL, SEVE, a jack, LIVE) open on a page of the rack: true = the turn was taken.
	bool learnOnPage(const push::PushEvent& e);
	int freezeLiveWhy();  // (v6, F1 / F2) a reason FREEZE cannot keep this machine, FZW_NONE = none
	int rackMachine_ = -2;  // (r2) its place on the rack bus (core::rackMachineSlot), -2 = not looked yet
	/// (r2) A Device ask taken by the common pages (true: the machine does not see it).
	bool modPagesAsk(int page);
	/// (r2) An event while the common pages are up (true: taken).
	bool modPagesEvent(const push::PushEvent& e);
	/// (dekel vue) The flat page of the machine's REVERB/ECHO/DUCK (once
	/// SEND/DUCK, the charter § 4), 0 = none: Device there opens CORE FX, the
	/// main settings of Core's shared reverb and echo (core/SharedFxPage.hpp).
	/// Declared by each machine that has that page.
	virtual int sendDuckPage() const { return 0; }
	bool sendDuckShown() const {
		int p = sendDuckPage();
		return p > 0 && ownDevicePages() > 0 && ownDevicePageShown() == p;
	}
	core::BusesPage sharedFxPage_;  // (2026-11-22, console) CORE BUSES in place of CORE FX (core/CoreBuses.hpp)
	int64_t rackFrameNow_ = 0;  // Rack's frame of the last process() (the link compares Core's)
	/// (dekel vue) A Device ask taken by CORE FX (true: the machine does not see it).
	bool sharedFxAsk(int page);
	/// (dekel vue) An event while CORE FX is up (true: taken).
	bool sharedFxEvent(const push::PushEvent& e);
	/// Push Core's deck: LEARN for LIVE encoder `slot` (any thread), taken by
	/// process() on this module's audio thread (core::Live::armSlot).
	std::atomic<int> liveLearnAsk{-1};
	void askLiveLearn(int slot) {
		if (slot >= 0 && slot < core::kLiveAll)
			liveLearnAsk.store(slot, std::memory_order_release);
	}

	// --- (lot 0612, lcxl2) the LAUNCH CONTROL XL (core/XlPlay.hpp) ---------------------
	// The three knobs of the XL's column of the channel this machine is heard
	// on. Push Core never calls into the machine: it writes a value and bumps
	// a count (xlAskValue, xlAskSeq); the machine, in its own process(), writes
	// its control (xlStep) and publishes where it is (xlNow), where it was right
	// after (xlTook) and the last count it took (xlDoneSeq), for the XL's pickup.
	// One gesture back (jeu, 25/12): the turns of the three knobs less than 1.2 s
	// apart, kept in the order of the machine's own Undo. Before, Undo after a sweep
	// took the GEN under it: the machine went silent and the sweep stayed.
	struct XlKept {
		float was[xlplay::kKnobs] = {};
		int target[xlplay::kKnobs] = {-1, -1, -1};
		bool param[xlplay::kKnobs] = {}, on[xlplay::kKnobs] = {};
		bool armed = false, undone = false;
		uint32_t stamp = 0, mod = 0;  // where the machine's Undo and the one of MOD stood
		double at = 0.0;              // eventClock_ at the last turn
	};
	XlKept xlKept_;
	void xlKeep(int k, int target, bool param);
	bool xlUndoEvent(const push::PushEvent& e, bool lanesOurs);
	bool busUndoEvent(const push::PushEvent& e);
	uint32_t busStamp_ = 0;  // where the machine's Undo stood at the last turn of CORE BUSES
	std::atomic<int> xlEntry{-2};  // its line of xlplay::kMachines, -1 none, -2 not looked up yet
	std::atomic<float> xlAskValue[xlplay::kKnobs] = {};
	std::atomic<uint32_t> xlAskSeq[xlplay::kKnobs] = {};
	std::atomic<uint32_t> xlDoneSeq[xlplay::kKnobs] = {};
	std::atomic<float> xlNow[xlplay::kKnobs] = {-1.f, -1.f, -1.f};
	std::atomic<float> xlTook[xlplay::kKnobs] = {-1.f, -1.f, -1.f};  // the control right after an ask was taken
	uint32_t xlDone_[xlplay::kKnobs] = {};
	int xlPublish_ = 0;
	// (lot 0612, xlultime) The XL's cells that go to this machine (core/XlFree.hpp):
	// a control of the XL learnt on one of its controls, ORAGE FX.
	xlfree::Owner xlFree_;
	/// A SOUND knob: the Rack param of sound A -> the one of the sound edited
	/// (RACINE, SPORE: what the first page of the encoders turns).
	virtual int xlSoundParam(int paramA) const { return paramA; }
	/// An OWN knob: the machine's own target (autoRead / autoWrite), -1 = none.
	virtual int xlOwnTarget(int knob) const {
		(void) knob;
		return -1;
	}
	/// What knob `k` reaches now: a target, and whether it is a Rack param.
	int xlResolve(int entry, int k, bool& param) const;
	/// Audio thread (process): the XL's asks taken, the three values published.
	void xlStep();

	/// A control of a page that follows the selection of the machine (the delay
	/// send of the track the pads have selected): the Rack param it is right now.
	virtual int pageParam(int id) const { return id; }
	/// A control of a page that is no Rack param at all (a setting the machine
	/// keeps in a menu): its range and value; false = `id` is a Rack param.
	/// Such a control is not automated.
	virtual bool pageExtra(int id, float& min, float& max, float& value) const {
		(void) id;
		(void) min;
		(void) max;
		(void) value;
		return false;
	}
	virtual void pageExtraSet(int id, float value) {
		(void) id;
		(void) value;
	}
	/// A machine that draws and turns its pages itself (CANOPÉE: its play page,
	/// then the pages of the engine it hosts): how many, the one shown, and
	/// what Device or Note asked for. 0 = the DeviceMap way above.
	virtual int ownDevicePages() const { return 0; }
	virtual int ownDevicePageShown() const { return 0; }
	virtual void ownDevicePage(int page) { (void) page; }
	/// The page shown (0 = the machine's own) and how many there are: published
	/// for Push Core, which asks for a page through devicePageAsk.
	std::atomic<int> devicePage{0};
	std::atomic<int> devicePages{1};
	std::atomic<uint32_t> devicePageAsk{0};  // generation << 8 | page
	/// The last ask taken, published with devicePage at the redraw: Push Core
	/// reads devicePage again once they agree (its Device button lit right).
	std::atomic<uint32_t> devicePageTaken{0};
	/// The machine has the eight tabs (deviceTabs()): Push Core's Device button
	/// asks it kDeviceNext / kDeviceBack and the machine decides.
	std::atomic<bool> deviceTabbed{false};
	/// Asks that are not a page (an own-paged machine gets them in ownDevicePage()):
	/// Device (the next sub-page of the tab shown, or the tab shown last),
	/// Shift + Device (the sub-page before), Add Effect (the FX tab).
	static constexpr int kDeviceNext = 0xFF, kDeviceBack = 0xFE, kDeviceFx = 0xFD;
	/// The eight tabs of the unified charter (core/Tabs.hpp), for a machine that
	/// draws its pages itself (ownDevicePages() > 0) and takes kDeviceNext,
	/// kDeviceBack and kDeviceFx in ownDevicePage(). nullptr = the old pages.
	virtual const core::TabSet* deviceTabs() const { return nullptr; }
	/// (2026-11-14, r2, jeu.md J8) The names of the sub-pages of tab `tab`,
	/// "PAS|GEN|EUCLIDE|STEP", shown on line 4 while its button is held (a tab
	/// held + scene button n = sub-page n); nullptr = their numbers. A list that
	/// no longer has as many names as the tab has sub-pages is not used
	/// (core::subPageName). Declared at the end of the machine's class.
	virtual const char* subPageNames(int tab) const {
		(void) tab;
		return nullptr;
	}
	void askDevicePage(int page) {
		uint32_t r = devicePageAsk.load(std::memory_order_relaxed);
		devicePageAsk.store((((r >> 8) + 1) << 8) | static_cast<uint32_t>(page & 0xFF), std::memory_order_release);
	}
	/// What encoder 0..7 turns on the page shown: the page's control, or what
	/// the machine itself says for its first page.
	int pageTarget(int encoder) const {
		if (devicePage_ > 0) {
			const core::DeviceMap* m = deviceMap();
			int id = m ? m->target(devicePage_, encoder) : -1;
			float lo, hi, v;
			if (id < 0 || pageExtra(id, lo, hi, v))
				return -1;
			return pageParam(id);
		}
		return ownTarget(encoder);
	}

	// --- the Browse button (optional; core/Browse.hpp) ---------------------------
	// An instrument that holds sounds (memory places, programs, patterns, kits)
	// says how many, which one is loaded, what each is called and how to load
	// one; the list, its paging and the gestures are the same for everybody.
	// Loading must go through the instrument's own recall, so that its own Undo
	// takes it back. All of it is called from process(): nothing allocated.
	/// 0 = nothing to browse here: the button stays dark.
	virtual int browseCount() const { return 0; }
	/// The sound loaded, -1 = none of them.
	virtual int browseCurrent() const { return -1; }
	/// "SOUND", "PROGRAM", "PATTERN", "KIT": eight characters at most.
	virtual const char* browseWhat() const { return "SOUND"; }
	/// The place of sound `index` as the machine writes it (six characters at
	/// most are shown) and its name (eight at most, empty when it has none).
	virtual void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const {
		std::snprintf(id, idSize, "%d", index + 1);
		if (nameSize)
			name[0] = 0;
	}
	/// What the eight sounds of a page have in common; empty = "page 3/16".
	virtual void browsePageName(int page, char* out, size_t size) const {
		(void) page;
		if (size)
			out[0] = 0;
	}
	virtual void browseLoad(int index) { (void) index; }
	/// A place of the list left empty (a page a family, core/Browse.hpp): skipped.
	virtual bool browseGap(int index) const {
		(void) index;
		return false;
	}
	/// The name of a page of USER; by default what the FACTORY page says (as before).
	virtual void browseUserPageName(int page, char* out, size_t size) const { browsePageName(page, out, size); }
	/// (lot 0812C genre) The genres of a FACTORY place (core/Genre.hpp), 0 =
	/// none; the genre of GEN's style; a genre chosen in Browse (GEN's style
	/// becomes one of it). By default none: no filter (core/Browse.hpp).
	virtual uint32_t browseGenres(int index) const {
		(void) index;
		return 0;
	}
	virtual int browseGenreOfGen() const { return -1; }
	virtual void browseGenrePick(int genre) { (void) genre; }
	/// What an empty USER page of the list says (core::BrowseHost::browseUserEmpty).
	virtual const char* browseUserEmpty() const { return core::BrowseHost::browseUserEmptyText; }
	/// (2026-11-03, FORÊT's sounds by instrument) A browser of the machine's
	/// own, before the Browse list: every Push event while the list is closed
	/// (Shift already counted). True: taken. By default none.
	virtual bool ownBrowseEvent(const push::PushEvent& e, bool shift) {
		(void) e;
		(void) shift;
		return false;
	}
	/// That browser is up: the Browse button lit.
	virtual bool ownBrowseOpen() const { return false; }
	/// (ergo) INIT of the sound edited: Delete held + Browse (the list closed), the same on
	/// every machine that has it. The engine or the sample chosen stays, everything that
	/// colours it goes (filter open, no link, no effect, no send, its locks on the steps);
	/// notes, steps, scenes stay. One entry of the machine's Undo gives all of it back: a
	/// machine that cannot promise that has no INIT.
	virtual bool soundInitHas() const { return false; }
	virtual void soundInit() {}
	core::Browse browse_;

	// --- twinned with the machine that plays it (optional; core/Twin.hpp) ---------
	// (2026-11-03) CHANT next door shows this synth's FILTRE, AMPLI and FX tabs
	// on its own dark ones. All three are called on THIS module's audio thread
	// (process(), while a machine watches it): what CHANT asks is taken here.
	// By default: the Device pages that fit (deviceMap()), else the first ones.
	/// Sub-pages of twin tab `t` (0 FILTRE, 1 AMPLI, 2 FX), 0..kTwinSubs; and its name.
	virtual int twinSubs(int t, char* pageName = nullptr, int sub = 0, size_t nameSize = 0) const;
	/// Control `enc` of that sub-page: name, value as text, position 0..1, positions.
	virtual bool twinCell(int t, int sub, int enc, core::TwinCell& cell) const;
	/// That control to position `norm` (0..1), as the hand on its knob.
	virtual void twinSet(int t, int sub, int enc, float norm);
	core::TwinLink twin;

	// --- the machine's own bank: User (the unified charter, § 4; core/UserBank.hpp) ---
	// User (not in Browse) saves what is edited as "USER nn" in
	// <Rack user folder>/PushRack/user/<userFolder()>/; Browse shows FACTORY,
	// User in Browse = the USER page; Delete + one of it = deleted (Undo, the
	// list up, = back). The disk is the UI thread's (serviceUser(), called by
	// Push Core's widget for every instrument): the machine only copies plain
	// buffers on the audio thread.
	/// The folder of the bank ("Racine"), nullptr = this instrument has none
	/// (User stays dark).
	virtual const char* userFolder() const { return nullptr; }
	/// Audio thread, User pressed: copy what is edited into a snapshot of yours
	/// (it is not touched again before userEncode() has read it).
	/// (2026-11-04) By default the four are the bank of params (core/ParamBank.hpp):
	/// a replica gives its userFolder(), and the three hooks below where it needs them.
	virtual void userCapture();
	/// UI thread: the snapshot as JSON (a new object, freed by the caller).
	virtual json_t* userEncode();
	/// UI thread: a saved sound into an incoming buffer of yours. False: not one of yours.
	virtual bool userDecode(json_t* rootJ);
	/// Audio thread: the incoming buffer into the machine (through its Undo).
	virtual void userApply();
	/// (lot 1212 jointures) SETS with RECOLTE in them (core/LiveSetsRack.hpp): a
	/// machine whose sound is files writes them into `dir` (UI thread, at the
	/// save), reads them back off the audio thread before the landing (stage),
	/// and hands them to its engine right after its state is put in place
	/// (commit, UI thread). By default: none (its JSON is all of it).
	virtual bool setTakesWrite(const std::string& dir) {
		(void) dir;
		return false;
	}
	virtual bool setTakesStage(const std::string& dir) {
		(void) dir;
		return false;
	}
	virtual void setTakesCommit() {}
	/// (corrlis, S3) The three above for a machine whose recordings go with EVERY
	/// set (EPINE, BRUME, FRICHE, CANOPEE, POLLEN, SOURCE; RECOLTE: only with
	/// RECOLTE IN): 0 = not one of them, 1 = one, holding none now, 2 = holding some.
	virtual int setAudio() { return 0; }
	/// (corr flux F4, analyse finale E29) A set about to be put in place (the UI
	/// thread, before GO): a machine whose sound is files (GRAINE) reads now the
	/// files of `moduleJ` (the module's JSON of the set) it does not hold yet,
	/// and keeps them for setTakesCommit(). True: something is staged.
	virtual bool setFilesStage(json_t* moduleJ) {
		(void) moduleJ;
		return false;
	}
	/// (2026-11-04, the bank of params) Param `param` is part of the sound
	/// (saved and loaded); by default every one. A button, a pattern selector,
	/// RUN, what a factory preset leaves alone: false.
	virtual bool userSaves(int param) const {
		(void) param;
		return true;
	}
	/// Audio thread, before the params of saved sound `name` are written: the
	/// machine's own Undo entry for the panel they replace, true. False (by
	/// default): it has no such Undo, Instrument keeps the params replaced and
	/// Undo (the next press, while nothing newer was kept) puts them back.
	virtual bool userLoading(const char* name) {
		(void) name;
		return false;
	}
	/// Audio thread, after: what the surface caches of the params, and the
	/// factory sound it no longer holds.
	virtual void userLoaded() {}
	/// Values of the sound beyond the params (MonoPoly's chord memory...): how
	/// many (fixed, 0..ParamBank::kMaxExtra), value `i` now (audio thread, User
	/// pressed), and value `i` of a saved sound back (audio thread, between
	/// userLoading() and userLoaded()). By default none.
	virtual int userExtras() const { return 0; }
	virtual float userExtra(int i) const {
		(void) i;
		return 0.f;
	}
	virtual void userExtraSet(int i, float v) {
		(void) i;
		(void) v;
	}
	core::ParamBank paramBank_;
	/// (corr2 surface, S18 / T12) A replica with no Undo of its own (Minimoog, MS-20, SEM,
	/// Easel, Solina) says true: Instrument keeps its params at each gesture of the Push
	/// (core/SurfaceUndo.hpp), Undo puts them back (again = Redo), Shift + Delete = ALL OFF
	/// (the latch off, the pads let go), as CANOPEE.
	virtual bool surfaceUndoHas() const { return false; }
	core::SurfaceUndo surfaceUndo_;
	/// The Undo Instrument keeps for a load (userLoading() false): armed, at
	/// which stamp, undone; userUndoSerial_ counts these keeps (PlayWrite's stamp).
	bool userUndo_ = false, userUndone_ = false;
	uint32_t userUndoStamp_ = 0, userUndoSerial_ = 0;
	char userUndoName_[16] = {};
	/// The bank by family (core/UserBank.hpp, FAMILIES): true = the list is
	/// sorted by userTagOf(), and askTag() rewrites a file with userRetag().
	virtual bool userTagged() const { return false; }
	/// UI thread: the family of a saved sound, -1 = none.
	virtual int userTagOf(json_t* rootJ) {
		(void) rootJ;
		return -1;
	}
	/// UI thread: the saved sound moved to family `tag` (rootJ changed in place). False: it cannot.
	virtual bool userRetag(json_t* rootJ, int tag) {
		(void) rootJ;
		(void) tag;
		return false;
	}
	core::UserBank userBank_;
	/// The place in the bank of the file userApply() takes now (2026-11-03), -1 = none.
	int userIncoming_ = -1;
	/// UI thread (Push Core's widget, every frame): the bank's disk.
	void serviceUser();
	/// (2026-11-04) The NAME page (core/NamePage.hpp): a file of the bank gets
	/// a name of its own, right after User saved it, or from Browse > USER
	/// (Shift + the button under it). The Rack menu: core/BankMenu.hpp.
	core::NamePage namePage_;
	/// A save asked from the Push is being written: the NAME page opens on it.
	bool nameAfterSave_ = false;
	/// (lot2012 effets2) WIDTH and MONO< of MOD:SOUND go with a sound of the bank
	/// (key "pushWidth", next to the machine's own): taken with User (audio
	/// thread, width | mono << 8, -1 = no stage), put back when a sound that has
	/// the key comes in (decoded on the UI thread, -1 = absent: the machine's stay).
	std::atomic<int> userStageOut_{-1};
	int userStageIn_ = -1;
	int userStageNow();
	void userStageApply(int value);
	/// The two of before a load and after it, with the place of the load in the Undo: they go with it.
	struct UserStage {
		int pos = 0, before = -1, after = -1;
	};
	UserStage userStages_[8];
	int nUserStages_ = 0;
	void userStageKeep(int pos, int before);
	void userStageUndo(int pos, bool redo);
	/// User on the NAME page: the bank renames the file (or the old name stays).
	void nameConfirm();

	// --- the steps from one machine to another (core/StepClip.hpp, 2026-11-04) -----
	// Duplicate + Clip copies the steps edited into the plugin's one clipboard,
	// or pastes another machine's there (Shift: the other one); the Rack menu
	// asks the same (stepClipAsk). Taken here, before the machine sees Clip.
	/// The machine has a note sequence it can copy and paste.
	virtual bool stepsHas() const { return false; }
	/// What it takes: range, notes a step, steps (core::fitClip()).
	virtual core::StepTarget stepsTarget() const { return core::StepTarget(); }
	/// Audio thread: the steps edited into `out` (length, steps, division; the
	/// name and the id are put by Instrument). False: nothing to copy, `why` says.
	virtual bool stepsCopy(core::StepClip& out, char* why, size_t whySize) {
		(void) out;
		if (whySize)
			std::snprintf(why, whySize, "no steps here");
		return false;
	}
	/// Audio thread: `in` (fitted already) into the steps edited, one entry of
	/// the machine's Undo. False: refused, `why` says.
	virtual bool stepsPaste(const core::StepClip& in, char* why, size_t whySize) {
		(void) in;
		if (whySize)
			std::snprintf(why, whySize, "no steps here");
		return false;
	}
	virtual bool beatHas() const { return false; }  // it takes a rhythm: stepsBeat()
	/// Audio thread: four rhythms (kick, snare, closed hat, open hat) on the tracks that play them, one entry
	/// of the machine's Undo. False: no drums here, `why` says.
	virtual bool stepsBeat(const core::StepClip (&in)[4], char* why, size_t whySize) {
		(void) in;
		if (whySize)
			std::snprintf(why, whySize, "no drums here");
		return false;
	}
	/// (2026-11-04) Audio thread: a Duplicate + Clip came (done or not): the
	/// machine forgets the Duplicate tap of its step record (no TIE at its release).
	virtual void stepsAbort() {}
#ifdef PUSHRACK_APP
	// (souris) The window of the application: the grid of the page NOTES, the sounds beside the name.
	core::AppLink app;
	virtual void appStartAgain() { soundInit(); }
	virtual void appStartOne() { soundInit(); }
	bool appOpenBlank(int n, bool now = false) {
		if (n < 0 || n >= 32 || n >= patterns.count.load() || (patterns.used.load() & (1u << n)))
			return false;
		app.askScene(-1, n, true, now);
		return true;
	}
	/// (lot36) A new block of the arrangement: true, a scene that holds nothing plays its empty pattern with the
	/// sound there is; false, the machine refuses such a scene: appSceneBlank() makes it first. Any thread.
	virtual bool appEmptyPlays() const { return true; }
	/// Audio thread: scene `scene` = the sound that plays, and no note. One entry of its Undo.
	virtual void appSceneBlank(int scene) { (void) scene; }
	/// (lot36) Its steps do not play though the clock runs: its SEQ is off, or it was stopped from Session.
	virtual bool appSeqOff() const { return false; }
	/// Audio thread: they play again, as with its own button.
	virtual void appSeqOn() {}
	/// SEQ ON / OFF of its page, when its sequence has no button of its own: Session's silence.
	virtual bool appSeqCan() const { return patternStops(); }
	virtual void appSeqRest() { stopPattern(); }
	/// The step of stepsCopy() heard now, -1 = stopped.
	virtual int appPlaying() const { return -1; }
	/// The chord `row` (theory::kChordRows) on degree `degree` of the mood, for a step: its notes in `out`
	/// (ClipStep::kNotes at most), how many; 0 = this machine writes no chord.
	virtual int appChord(int row, int degree, int* out) const;
	/// The tracks (voices, slots) whose steps are edited one at a time: how many, which one, its name.
	virtual int appTracks() const { return 1; }
	virtual int appTrack() const { return 0; }
	virtual void appTrackPick(int t) { (void) t; }
	virtual void appTrackName(int t, char* out, size_t size) const { std::snprintf(out, size, "%d", t + 1); }
	/// (clavier) Its pads as a keyboard, for the notes of a MIDI keyboard played as they are
	/// (push::PushEvent::note). Rows 0 = the machine takes no such note now: a key is a pad.
	virtual appcore::NoteGrid appNotes() const { return appcore::NoteGrid(); }
	void appTake();       // audio thread, when app.want says so
	// (courbes) Its settings, for the curves of the arrangement, the MIDI controllers and the window
	// (app/engine/Setting.cpp), called as the rack's macros call them: a core::MacroKind and a target.
	/// The number autoRead() / autoWrite() give entry `t` of modTableOf(). -1: refGet() reaches it, or
	/// nothing does now (an effect, an engine that is not there).
	virtual int appTarget(const core::ModTarget& t) const { (void) t; return -1; }
	/// autoTarget() gives params of Rack, of this module.
	virtual bool appParamTargets() const { return true; }
	bool appParam(int target) const { return target >= 0 && target < static_cast<int>(paramQuantities.size()) && paramQuantities[target]; }
	/// One name for a setting: a param of Rack is one, an encoder or the mouse having turned it.
	int appKind(int kind, int target) const { return kind == core::MK_AUTO && appParamTargets() && appParam(target) ? static_cast<int>(core::MK_PARAM) : kind; }
	/// Audio thread, no module playing. The setting itself (TEMP: not what is bent); < 0: it is not there.
	float appRead(int kind, int target);
	/// Audio thread, no module playing: as a rack macro. What it has already moves nothing (FREEZE stays).
	void appWrite(int kind, int target, float v);
	/// Audio thread, at each tick: a curve holds that setting, its lane (Record, Automation) waits.
	void appHold(int target) {
		if (const int i = play_.bank.find(target); i >= 0)
			play_.bank.lane[i].wait(3);
	}
	/// Audio thread: a lane moves it now.
	bool appLanePlays(int target) const {
		Host h(const_cast<Instrument*>(this));
		return play_.lanePlays(h, target, lastTick_);
	}
	/// Any thread: its lane, copied (a few points may be of a pass being recorded). False: none.
	bool appLane(int target, core::AutoLane& out) const {
		const int i = play_.bank.find(target);
		if (i < 0 || !play_.bank.lane[i].has())
			return false;
		out = play_.bank.lane[i];
		return out.target == target && out.length > 0 && out.res > 0 && out.count() <= core::AutoLane::kPoints;
	}
	void appTouched(int enc);              // a hand turns encoder `enc`: said, with the value before (core/AppTouch.hpp)
	void appPost(int kind, int target);
	const core::DeviceMap* appPages() const { return deviceMap(); }
	bool appHole(int i) const;  // a place of the list with no sound in it (a hole, a dice)
	/// (1.7) SEND of ATELIER: `path` loaded at `place` (one of sendPlace's), whatever is open here, one Undo. As takeSound.
	virtual bool sendFile(int place, const std::string& path, std::string& why) {
		(void) place;
		(void) path;
		(void) why;
		return false;
	}
	// (sons) A sound file found in the window "Find a sound" (app/ui/Finder.cpp) put on the machine. The window's thread.
	/// It plays sound files (WAV, AIFF).
	virtual bool takesSound() const { return false; }
	/// Where it goes now: "track 3", "slot 5"; empty: the machine has one place.
	virtual std::string soundPlace() const { return ""; }
	/// The place `by` further (the track, the slot shown); how many there are.
	virtual int soundPlaces() const { return 1; }
	virtual void soundPlaceBy(int by) { (void) by; }
	/// `path` loaded there, as its own menu does, with its own Undo. False: `why` says what is wrong with it; true: `why`
	/// may say what to do to hear it.
	virtual bool takeSound(const std::string& path, std::string& why) {
		(void) path;
		(void) why;
		return false;
	}
#endif
	/// (1.7) The places of this machine that take a sound of ATELIER, one by one (core/SendPlaces.hpp); 0: none. The
	/// window's thread, several times a second: it reads what the panels read.
	virtual int sendPlaces() const { return 0; }
	virtual void sendPlace(int i, core::SendPlace& p) const {
		(void) i;
		(void) p;
	}
	/// The Rack menu (any thread): 1 = copy, 2 = paste, taken by process().
	std::atomic<int> stepClipAsk{0};
	/// Audio thread: copy (core::CLIP_COPY) or paste (core::CLIP_PASTE), and the display says it.
	void stepClipDo(int act);
	// (souris) The whole pattern copied, pasted, doubled, cleared with the mouse (core/PatternClip.hpp; the
	// lines of the menus: core/PatternMenu.hpp).
	/// core::PatternCan: PC_PATTERN = it has patterns of steps, PC_TRACK = a track of one too.
	virtual int patternCan() const { return core::PC_NONE; }
	/// The track shown, and its name in the menu ("track 3 HAT", "voice 2").
	virtual int patternTrack() const { return -1; }
	virtual void patternTrackName(int t, char* out, size_t size) const { std::snprintf(out, size, "track %d", t + 1); }
	/// Any thread: the steps of what was copied of this kind of machine (`track`: of a track of one), 0 = nothing.
	virtual int patternCopied(bool track) const { (void) track; return 0; }
	/// Audio thread: core::PatternDid. `said`: what was done, or why not, for the display. One entry of
	/// the machine's Undo for what writes.
	virtual int patternDo(const core::PatternAsk& a, char* said, size_t size) {
		(void) a;
		if (size)
			std::snprintf(said, size, "no pattern here");
		return core::PD_NO;
	}
	/// Any thread: asked, done by process().
	std::atomic<uint32_t> patternAsk{0};
	void askPattern(int op, int scene = -1, int track = -1) {
		core::PatternAsk a;
		a.op = static_cast<uint8_t>(op);
		a.scene = scene;
		a.track = track;
		patternAsk.store(a.pack(), std::memory_order_release);
	}
	void patternTake(uint32_t asked);  // audio thread

	// --- the instrument row (core/Slots.hpp) --------------------------------------
	/// False: the module never takes a button of the row (Push Session).
	virtual bool takesSlot() const { return true; }
	/// A Push Knobs: the module id of the machine next door it can be reached
	/// from with Device, -1 = none. (Any other instrument: -1.)
	virtual int64_t wantsHost() const { return -1; }
	/// Written by Push Core's widget: rack order among every PushRack module
	/// (-1 = not numbered yet), and the machine whose Device button reaches this
	/// one (a module id, -1 = none: it has its own button).
	std::atomic<int> order{-1};
	std::atomic<int64_t> guestOf{-1};
	// (2026-11-05) wave 3: twin row (core/TwinRow.hpp). Written by Push Core's
	// widget: the button of the row now (a synth played by CHANT / Chords left
	// out; `slot` keeps the numbering of before: channels, SLOT sources), and
	// the machine such a twin is reached from (-1 = none).
	std::atomic<int> rowSlot{-1};
	std::atomic<int64_t> twinHost{-1};
	/// (dekel melodie, 2026-11-17) One page a setting: a machine that shows the
	/// tabs of the synth it plays (CHANT twinned with CANOPEE) asks Push Core to
	/// go to that synth's own tab instead. Written by the machine (its audio
	/// thread): `twinJumpTo` the synth's module id, then `twinJumpAsk` =
	/// 0x10000 | the tab (core::Tab) | 0x100 for its REVERB/ECHO/DUCK page;
	/// Push Core takes it at its redraw (exchange to 0).
	std::atomic<int64_t> twinJumpTo{-1};
	std::atomic<uint32_t> twinJumpAsk{0};
	/// Written by Push Core at each redraw, for the Session matrix: its mixer
	/// channel (bit 0: it has one, bit 1: muted, bit 2: a signal right now).
	std::atomic<uint8_t> mixShown{0};
	/// (v3 SEVE) The routes of this machine on each of SEVE's sources (8 bits a
	/// source, its count), published at each redraw for SEVE's TARGETS page.
	std::atomic<uint64_t> seveRoutes{0}, seveRoutes2{0};  // (app_seve) 1-8, 9-16
	/// Automation lanes this instrument holds (published at each redraw).
	std::atomic<int> laneCount{0};

	// --- play and write (optional; core/PlayWrite.hpp) ---------------------------
	// Automation, Record, Fixed Length, Quantize, Double and the two pedals are
	// handled here, for every instrument, before onPushEvent(). An instrument
	// joins by saying what its encoders turn and what Record means on it.
	/// What encoder 0..7 turns right now: an id that stays the same in the patch,
	/// by default a Rack param of this module; -1 = nothing to automate.
	virtual int autoTarget(int encoder) const {
		(void) encoder;
		return -1;
	}
	/// The target as 0..1. By default the Rack param `target`, over its range.
	virtual float autoRead(int target) const { return paramNorm(target); }
	virtual void autoWrite(int target, float value) { setParamNorm(target, value); }
	/// (corrjeu) TEMP (core/Temp.hpp): User held + an encoder. By default what the
	/// automation reaches; a machine whose encoders turn more says it here. The write keeps
	/// no Undo. tempCell(): the machine's own copy of Rack param `target`, put back with it.
	virtual int tempTarget(int encoder) const { return pageTarget(encoder); }
	virtual float tempRead(int target) const { return targetRead(target); }
	virtual void tempWrite(int target, float value) { targetWrite(target, value); }
	virtual int tempSteps(int target) const { return targetSteps(target); }
	virtual void tempName(int target, char* out, size_t size) const { targetName(target, out, size); }
	virtual float* tempCell(int target) { return nullptr; }
	/// Where the patch keeps `target`: a Rack param, the machine's own state, or nowhere
	/// (what TEMP bends is a copy). toJson() writes the value it comes back to.
	enum TempKept { TK_PARAM, TK_DATA, TK_NOWHERE };
	virtual int tempKept(int target) const { return target >= 0 && target < static_cast<int>(paramQuantities.size()) ? TK_PARAM : TK_DATA; }
	virtual float tempParam(int target, float norm) const { return paramAt(target, norm); }
	/// (2026-11-13, r1) A Rack param whose range grew on 13/11 (RACINE FAMILY,
	/// FORET VOICE, BRUME ENGINE): its maximum before, < 0 = it did not grow.
	/// A rack macro learnt before 13/11 on it keeps the old range
	/// (core/RackMacro.hpp MK_OLD_RANGE). Both ranges start at 0.
	virtual float macroOldMax(int param) const {
		(void) param;
		return -1.f;
	}
	/// The value (0..1) of a macro learnt before 13/11 on `target`, over today's range.
	float macroOldValue(int kind, int target, float v) const {
		(void) kind;  // a target of the automation is a Rack param on these three machines
		float old = macroOldMax(target);
		if (old <= 0.f || target < 0 || target >= static_cast<int>(paramQuantities.size()) || !paramQuantities[target])
			return v;
		float lo = paramQuantities[target]->minValue, hi = paramQuantities[target]->maxValue;
		return hi > lo ? core::macroOldNorm(v, lo, old, hi) : v;
		}
		/// (2026-11-14, r2 B3) The maximum of a macro's target as LEARN saves it:
		/// a stepped Rack param's (a switch, a list: FAMILY, VOICE, SOURCE...), < 0
		/// for anything else (its 0..1 does not move when a version grows it). Any
		/// thread: paramQuantities only.
		float macroMaxOf(int kind, int target) const {
		(void) kind;
		if (target < 0 || target >= static_cast<int>(paramQuantities.size()) || !paramQuantities[target])
			return -1.f;
		const engine::ParamQuantity* q = paramQuantities[target];
		return q->snapEnabled && q->minValue == 0.f && q->maxValue > 0.f ? q->maxValue : -1.f;
		}
		/// (2026-11-14, r2 B3) The value (0..1) of a macro learnt over a control whose
		/// maximum was `lmax`, over its range now: the same position of the control.
		float macroMaxValue(int kind, int target, float v, float lmax) const {
		float now = macroMaxOf(kind, target);
		return now > 0.f && lmax > 0.f && now != lmax ? core::macroOldNorm(v, 0.f, lmax, now) : v;
		}
	/// Its default as 0..1 (a double tap on the encoder resets to it), < 0 =
	/// none. By default the configParam default of the Rack param `target`; an
	/// instrument whose targets are not its Rack params overrides it.
	virtual float autoDefault(int target) const {
		if (target < 0 || target >= static_cast<int>(paramQuantities.size()) || !paramQuantities[target])
			return -1.f;
		const engine::ParamQuantity* q = paramQuantities[target];
		float lo = q->minValue, hi = q->maxValue;
		return hi > lo ? math::clamp((q->defaultValue - lo) / (hi - lo), 0.f, 1.f) : -1.f;
	}
	/// Its name on the display ("CUTOFF reset").
	/// (2026-11-14, r2) A target that is no Rack param (a setting the machine
	/// keeps itself) and that the machine does not name: the name its encoder
	/// had on the display when it was turned (autoNameSeen), "PARAM" only when
	/// it was never seen.
	virtual void autoName(int target, char* out, size_t size) const {
		if (target >= 0 && target < static_cast<int>(paramQuantities.size()) && paramQuantities[target])
			std::snprintf(out, size, "%s", paramQuantities[target]->name.c_str());
		else if (const char* seen = autoNameSeen(target))
			std::snprintf(out, size, "%s", seen);
		else
			std::snprintf(out, size, "%s", "PARAM");
	}
	/// (2026-11-14, r2) The names of the encoders turned that were no Rack param,
	/// as the display wrote them over the encoder (line autoNameLine()): the
	/// common fallback of autoName(), for the lanes and the rack macros.
	static constexpr int kAutoSeen = 32;
	struct AutoSeen {
		int target = -1;
		char name[push::kDisplayColumnWidth + 1] = {};
	};
	AutoSeen autoSeen_[kAutoSeen];
	int autoSeenNext_ = 0;
	const char* autoNameSeen(int target) const {
		if (target < 0)
			return nullptr;
		for (const AutoSeen& s : autoSeen_)
			if (s.target == target && s.name[0])
				return s.name;
		return nullptr;
	}
	/// Encoder `enc` is turned: what it turns, if no Rack param, keeps the name over it.
	void noteAutoName(int enc);
	/// The display line that names the encoders (a mark is put beside the name
	/// of an automated one), -1 = none.
	virtual int autoNameLine() const { return 1; }
	/// None: Record stays dark. Own: the instrument writes what is played into
	/// its own pattern and gets Record, Quantize and Double itself. Loop: the
	/// shared note loop records the pads and plays them back into onPushEvent().
	virtual core::RecordMode recordMode() const { return core::RecordMode::None; }
	/// A Loop instrument that takes Record itself just now (core::PlayHost::recordOwnNow).
	virtual bool recordOwnNow() const { return false; }
	/// (lot 0812I, gestes2) A Loop instrument that takes Quantize itself just now (core::PlayHost::quantizeOwnNow).
	virtual bool quantizeOwnNow() const { return false; }
	/// (lot 0812C, gestes, E5) It reads Core's Fixed Length for its own takes (core::PlayHost::fixedLengthOwn).
	virtual bool fixedLengthOwn() const { return false; }
	/// The scene buttons do nothing else here: they are the eight loops.
	virtual bool loopOnScenes() const { return false; }
	/// This pad plays a note (the note loop records it).
	virtual bool loopPad(int row, int col) const {
		(void) row;
		(void) col;
		return true;
	}
	/// A pad event of the note loop, played back. By default it is handled as
	/// if the pad was pressed; an instrument that plays the loop its own way
	/// (the generative player of Chords) takes it here.
	virtual void onLoopEvent(const push::PushEvent& e) { onPushEvent(e); }
	/// A mark the instrument wrote into its loop (PlayWrite::recordAux), played back.
	virtual void onLoopAux(int pad, int value) {
		(void) pad;
		(void) value;
	}
	/// A chord instrument: its loop starts on its first chord (core/PlayWrite.hpp).
	virtual bool loopFromFirstNote() const { return false; }
	/// Changes each time the instrument keeps something for its own Undo, so
	/// that Undo takes back the last thing done, here or there.
	virtual uint32_t undoStamp() const { return 0; }
	/// The latch pedal 1 holds: -1 = this instrument has none, else off / on.
	virtual int latchState() const { return -1; }
	virtual void latchToggle() {}
	/// (lot36) What the application's window says of it, and its click: the arpeggio's own too, where there is one.
	virtual bool latchShown() const { return latchState() == 1; }
	virtual void latchOff() { latchToggle(); }
	core::PlayWrite play_;
	/// (reanalyse 4, manques) PAGE MUTATE / DICE (core/PageDice.hpp): Select +
	/// New / Select + Shift + New on the eight encoders under the hand. A
	/// machine where it has no sense (ECORCE: the master's levels) says no.
	virtual bool pageDiceAllowed() const { return true; }
	/// A switch among the targets: places - 1 (a Rack param with snap), 0 = continuous.
	virtual int autoSteps(int target) const {
		if (target < 0 || target >= static_cast<int>(paramQuantities.size()) || !paramQuantities[target])
			return 0;
		const engine::ParamQuantity* q = paramQuantities[target];
		return q->snapEnabled && q->maxValue > q->minValue ? static_cast<int>(q->maxValue - q->minValue + 0.5f) : 0;
	}
	core::PageDice pageDice_;
	bool pageDiceNewDown_ = false;  // the press of New was the dice's: its release too
	bool libNewShift_ = false;       // (lot 1212 styles) Shift + New held: encoder 8 = LIBERTE
	bool libNewTurned_ = false;      // (ergo) LIBERTE was turned during this hold of New
	bool initDelete_ = false, initTaken_ = false;  // (ergo) Delete held; the press of Browse was INIT's
	float liberty_ = 0.f;            // (lot 1212 styles) LIBERTE 0..1 (saved "pushLiberty")
	bool libertySynced_ = false;     // (lot 1212 styles) given to the machine (libertySet) since the last load
	/// Select + New (+ Shift): the dice asked; lands now, or on the bar when Play runs.
	void pageDiceAsk(bool dice, bool running);
	/// Writes a dice drawn (Undo keeps the page before).
	void pageDiceLand();

	// --- (reanalyse 4, manques) DIRECTION and "?" chains, for every machine ----
	/// The machine reads its steps in the order of playDir() (core/PlayDir.hpp):
	/// Double held + button 1-4 of the lower row. A machine that has it says so.
	virtual bool playDirHas() const { return false; }
	/// A machine with a direction of its own elsewhere: where (the display).
	virtual const char* playDirElsewhere() const { return nullptr; }
	int playDir() const { return playDir_; }
	static constexpr int kDirTarget = 0x7D170001;  // (corrjeu) DIRECTION in the Undo of PlayWrite: no target of a machine
	int playDir_ = core::DIR_FORWARD;  // saved as "pushDir" (absent: FORWARD)
	uint8_t dirLower_ = 0;             // the lower buttons pressed while Double was held
	void playDirAsk(int d);
	std::atomic<int> dirAsk{-1};  // (app) DIRECTION asked by the page of the machine
	std::atomic<bool> fillAsk{false};  // (app) FILL of this machine alone, on its page
	/// The table of the machine's scene chains (core/SceneChain.hpp), for
	/// scene held + Shift + another scene = "?" (at random). nullptr: none.
	virtual core::ChainLink* chainLinks(int& n) {
		n = 0;
		return nullptr;
	}
	int sceneHeldAny_ = -1;  // the first scene button held (the machine's chain gesture)
	/// (lot 0812C, gestes, E8) The scene a "?" chain has drawn (core::chainAnyDue),
	/// -1 none; `scenes`: how many the machine has (8 or 32). Its button blinks amber.
	/// (lot 0812C, gestes, E1) The name its map of buttons is written under
	/// (core/ButtonMap.hpp); a machine whose display name changes says it.
	virtual const char* buttonMapName() const { return pushName(); }
	virtual int chainAnyDue(int& scenes) {
		scenes = 0;
		return -1;
	}

	/// The patch: the lanes and the loops go with the module (and its presets).
	json_t* toJson() override;
	void fromJson(json_t* rootJ) override;
	/// A Rack param of this module as 0..1 over its range, and back (a switch
	/// takes the nearest position).
	float paramNorm(int id) const {
		if (id < 0 || id >= static_cast<int>(paramQuantities.size()) || !paramQuantities[id])
			return 0.f;
		float lo = paramQuantities[id]->minValue, hi = paramQuantities[id]->maxValue;
		return hi > lo ? math::clamp((params[id].value - lo) / (hi - lo), 0.f, 1.f) : 0.f;
	}
	float paramAt(int id, float value) const {
		const float lo = paramQuantities[id]->minValue, hi = paramQuantities[id]->maxValue;
		const float v = lo + (hi - lo) * math::clamp(value, 0.f, 1.f);
		return paramQuantities[id]->snapEnabled ? std::round(v) : v;
	}
	void setParamNorm(int id, float value) {
		if (id < 0 || id >= static_cast<int>(paramQuantities.size()) || !paramQuantities[id])
			return;
		float v = paramAt(id, value);
		if (params[id].getValue() != v)
			params[id].setValue(v);
	}

	// --- notes without a cable (optional; core/NoteLink.hpp) -----------------------
	/// What a Push Chords next door writes, and this instrument reads in its own
	/// process() where it reads its V/OCT and GATE jacks (takeNotes() below).
	core::NoteLink noteLink;
	/// (réanalyse 4) What a guest machine next door (a Push Turing...) gives
	/// the four MOD jacks with no cable (core/GuestFeed.hpp): read by the
	/// machine's ModIn (modGesture()), written by the guest.
	core::GuestFeed guestFeed;
	/// How many notes a driver next door may play here: 0 = none (this
	/// instrument takes no notes from outside), 1 = one voice (it gets the bass
	/// or the lead), more = that many voices (it gets the chord).
	virtual int linkVoices() const { return 0; }
	/// (réanalyse 4) A guest that sounds as one more layer of the machine it
	/// sits against (Push Keybed next to CANOPEE): that machine's module id,
	/// -1 = none / switched off. The machine then writes the notes it sounds
	/// into this one's noteLink (core/NoteLink.hpp). Any thread.
	virtual int64_t layerHost() const { return -1; }
	/// The name a driver shows for this synth when there is little room: four
	/// characters at most ("JUNO").
	virtual const char* linkTag() const { return pushName(); }
	/// The name its place on the rack bus is found by (core::rackMachineSlot): the
	/// machine's own, whatever it shows. CHANT shows what it plays ("CT>SPOR").
	virtual const char* rackName() const { return pushName(); }
	/// (souris) A machine that writes its notes into others (CHANT: Plays, the two beside it),
	/// as its panel and LINKS see it, UI thread. Is machine `id` one of them; `what` it gets
	/// ("the melody"), a text that stays.
	virtual bool notesTo(int64_t id, const char** what = nullptr) const {
		(void) id, (void) what;
		return false;
	}
	/// Can it write to machine `id` as well as to those it plays now (else that one follows it).
	virtual bool notesRoom(int64_t id) const {
		(void) id;
		return false;
	}
	/// Asked, with its Undo: machine `id` (-1 = all of them, `on` false) takes its notes, or no more.
	virtual void askNotesTo(int64_t id, bool on) { (void) id, (void) on; }
	/// (app) The parts of its notes machine `id` gets now (CHANT: 1 the melody, 2 the counter-melody, 4 the bass), -1 = its
	/// notes have no parts; asked, with its Undo: machine `id` gets part `part` (0..2), or no more.
	virtual int notesParts(int64_t id) const {
		(void) id;
		return -1;
	}
	virtual void askNotesPart(int64_t id, int part, bool on) { (void) id, (void) part, (void) on; }
	/// The melody lane of a polyphonic synth (the unified charter: Push Chant
	/// plays the melody, Push Chords the chords, both at once on a poly synth):
	/// what a melody driver writes; takeNotes() puts it on the first channels
	/// and the chords of noteLink after it, in the voices left. Nobody writes
	/// it: takeNotes() is noteLink's alone, as before. A mono synth has noteLink only.
	core::NoteLink melodyLink;

	// --- audio without a cable (optional) --------------------------------------
	/// What a machine hands to Push Core's mixer while its own audio outputs
	/// are unpatched (see core::AudioLink). Filled by shareAudio().
	core::AudioLink audioLink;
	/// (2026-11-05, sound batch) What the machine's elements send to Core's
	/// shared FX (Send A = the reverb, Send B = the echo, core/SharedFx.hpp):
	/// the sum of each element's SEND A / SEND B, in volts as its outputs.
	/// Core adds it to its channel's send, after the channel's fader. Filled
	/// by shareSends(); a machine that never calls it sends nothing.
	core::AudioLink fxSendA, fxSendB;
	/// (2026-11-20, volume2) And to Core's buses C and D (shareSends with eight
	/// numbers; a machine that gives only A and B sends nothing there).
	core::AudioLink fxSendC, fxSendD;

	// --- FREEZE (optional; core/MachineFreeze.hpp, 22/11) ---------------------------
	// A machine that says freezeHas() records a loop of all it gives out and
	// plays it back without computing its engine: Select + Record on the Push,
	// FREEZE in its menu; any change thaws it. Everything is done here (the
	// gesture, the tape of its outputs and of what shareAudio / shareSends hand
	// to Core, what thaws it, the display); the machine only skips its engine
	// while freezeEngineOff() and says how long its loop is.
	virtual bool freezeHas() const { return false; }
	/// The pattern of the scene playing, in ticks of Core (24 a quarter note):
	/// the loop is that, in whole bars of the rack's meter (16 at most).
	virtual int64_t freezeLoopTicks() const { return core::meter::ticksPerBar(); }
	/// (lot0212) Its own modulations on the tempo that run (its LFOs, a route
	/// of MOD on its LFO 1): their cycles into `m`, one in Hz m.hz(). The routes
	/// on LFO 2 / LFO 3 are counted here (ModIn::freezeLfos). The loop holds
	/// them all (core::freezeLoopWith); none: the pattern's length, as before.
	virtual void freezeMods(core::FreezeMods& m) const { (void) m; }
	/// Channels the machine taps itself, freezeTap(core::FZS_COUNT + i, value):
	/// what it gives without a cable beyond the mix and the sends (FORET's kick).
	virtual int freezeTaps() const { return 0; }
	/// An input whose moves are in the tape rather than a reason to thaw (an
	/// audio input: what the machine receives repeats with the loop).
	virtual bool freezeIgnoresInput(int input) const {
		(void) input;
		return false;
	}
	/// (fm_wt) The machine hears another one now, at the rate of the audio (FM
	/// From): FREEZE says no (a tape would keep the other machine's sound).
	virtual bool freezeHearsOthers() const { return false; }
	/// False: the machine tells a param moved by the hand from one it wrote
	/// itself (its engine moves its knobs: BRUME's levels, its VOYAGE) and calls
	/// freezeThaw(FZW_KNOB) itself; the common watch of the params is off.
	virtual bool freezeWatchesParams() const { return true; }
	/// The machine's engine is not computed this sample (the tape plays).
	bool freezeEngineOff() const { return freeze_.engineOff(); }
	/// A value the machine gives out its own way (a bus), through the tape.
	float freezeTap(int ch, float live) { return freeze_.tap(ch, live); }
	/// (lot 0812C live, ANALYSE_0712 D4) What this module's process() costs,
	/// as a share of one sample's time (0.3 = 30 % of a core), averaged over
	/// about half a second: one call in 16 timed (two clock reads), Push Core
	/// names the heaviest on Session when the engine is loaded.
	std::atomic<float> cpuShare{0.f};
	uint32_t cpuCount_ = 0;
	core::CpuShareMeter cpuMeter_;  // (corr flux F22) the clock's read taken off
	/// (corr flux F21, analyse finale G70) A replica (a synth played by notes,
	/// nothing running on its own clock) says true: it sleeps stopped and
	/// silent (Instrument::process, core/Doze.hpp). False: as before.
	virtual bool dozeReplica() const { return false; }
	/// (corr2 flux F8, G35/U48) A replica whose own sequencer counts Core's
	/// steps (SH-101, Prophet-5, Wave) says true: it stays awake while Core
	/// runs, its sequence keeps its place. The others sleep Core running too
	/// (silent 4 s, no note, no loop of the Push, no cable, no link).
	virtual bool dozeOnClock() const { return false; }
	core::Doze doze_;
	bool dozePoke_ = false, dozePatched_ = false;
	float dozeShared_ = 0.f;
	/// The module's menu (UI thread): FREEZE, or thaw.
	void askFreeze() { freeze_.menuAsk.store(1, std::memory_order_release); }
	/// Audio thread: the gesture (or the menu's ask) taken.
	void freezeToggle();
	/// Audio thread: thaw now (a change of the machine's own), `why` a core::FreezeWhy.
	void freezeThaw(int why);
	/// (corrjeu) The finger at `v` on the strip changes something (its value is caught, the bend
	/// leaves its rest): a frozen machine goes live again only then.
	virtual bool stripTurns(float v) const { return !core::stripAtRest(v); }
	/// Audio thread: the notes a driver next door gives this sample (`took`:
	/// it gives some): a change thaws (takeNotes() calls it; a machine that
	/// reads its links itself too).
	void freezeNotes(bool took, const core::NoteFrame& f);
	core::MachineFreeze freeze_;

	/// Short text shown on the module panel; set with setStatus() from
	/// process(), read by the UI thread (double-buffered).
	const char* panelStatus() const {
		if (unheard.load(std::memory_order_relaxed))
			return "no free channel on Push Core";
		return status_[statusFront_.load(std::memory_order_acquire)];
	}
	/// Set by Push Core's panel: this machine hands its audio over (no cable in
	/// its outputs) and Core has no mixer channel left for it, or has not
	/// numbered it (more than sixteen instruments). It is silent: its status
	/// line says why.
	std::atomic<bool> unheard{false};

	// --- infrastructure (used by Core and the panel) -------------------------
	SpscQueue<push::PushEvent, 256> events;
	/// (corr 2212) Bypassed, a machine reads nothing: its events piled up and played all at
	/// once when it came back. They are thrown away as they come; only what was down before
	/// and is let go meanwhile is kept, and let go when it comes back (no note held).
	void processBypass(const ProcessArgs& args) override;
	bool nextEvent(push::PushEvent& e);
	static constexpr int kBypassKeys = 64 + 128 + 8 + 8;
	static int bypassKey(const push::PushEvent& e, bool& down);
	bool bypassDown_[kBypassKeys] = {};         // pressed during the bypass (its release: dropped too)
	push::PushEvent bypassUps_[kBypassKeys];    // let go during the bypass
	int bypassUpCount_ = 0, bypassUpAt_ = 0;
	std::atomic<bool> focused{false};
	std::atomic<int> slot{-1};  // rack-order slot assigned by Core's widget
	/// Send A amount the instrument wants on its mixer channel ("Space"),
	/// or -1 when it does not drive it. Core mirrors it into the mixer.
	qt::Timed<float> spaceSend{-1.f};
	/// (2026-11-05, live batch, ECORCE) The machine asks for its button of the
	/// upper row to blink red, whatever has the Push (a true peak over 0 dBTP).
	std::atomic<bool> slotAlarm{false};
	/// Built-in voice on/off (context menu). Off = the module is a pure
	/// sequencer/controller: CV and gate outputs keep working, audio is 0.
	std::atomic<bool> voiceEnabled{true};
	/// (corr console, A1) The musical mute (core/MuteHold.hpp). `noteCount`: one
	/// more at each note start the machine reports (modNoteNow, Instrument::
	/// process). `notesOff`: set by Core while the machine is muted musically:
	/// a machine that declares notesOffHonored() plays no NEW note meanwhile (its
	/// notes playing end as they would), the rule for a machine's own mutes too
	/// (FORET, GRAINE tracks: the next note not started, never the one playing).
	qt::Timed<uint32_t> noteCount{0};
#ifdef PUSHRACK_APP
	// CORE writes the gains during offline export. Recorder reads after the
	// worker barrier, using the same frame as the individual dry output.
	struct StemGain { int64_t frame = -1; float l = 0.f, r = 0.f; };
	StemGain exportGain[64];
	inline static std::atomic<bool> exportStems{false};
	// Playback must not toggle a pending hand mute or make an Undo entry.
	virtual int songTracks() const { return 0; }
	virtual int songSwitches() const { return 0; }
	virtual void songSwitch(int, bool, int64_t) {}
#endif
	qt::Timed<bool> notesOff{false};
	virtual bool notesOffHonored() const { return false; }
	/// (lot1512 resample, nuit) MUTED TAKE (the Octatrack records a muted track):
	/// the frame a taker with its flag on (RECOLTE "MUTED TAKE", GRAINE "RES.MUTE")
	/// last took this machine. Within half a second, Core's mute of its channel
	/// is the dry one (5 ms) and Core never sets notesOff: the machine plays on,
	/// unheard, for the taker. Nobody's flag on: never written, the mute of before.
	qt::Stamp mutedTakeAt{-(int64_t(1) << 40)};
	bool mutedTaken(int64_t frame) const { return mutedTakeAt.load(std::memory_order_relaxed) > frame - 24000; }
	/// (corr2 console, A2, contract 2) The dry cut (Shift + Mute + the button):
	/// Core mutes the channel in 5 ms and asks the machine's own cut too: a
	/// machine with tracks and FX returns (FORET) closes them now (U8). A cut, not
	/// a mute kept: the channel's mute is Core's. Any thread asks (an atomic in the
	/// machine). False = the machine has none (the default).
	virtual bool dryCutAll() { return false; }
	/// Track `track` muted at once, dry (its send too: the XL's TRACKS pressed
	/// twice, Shift + Mute + its lower button on the machine): false = none.
	virtual bool dryCutTrack(int track) {
		(void) track;
		return false;
	}
	/// (2026-11-17, SONS3 jeu) HUMAN: this machine's own humanize (core/Feel.hpp,
	/// its patch "pushFeel"); `feelUsed`: the machine plays it (feelParams).
	core::feel::Setting feelSet;
	mutable std::atomic<bool> feelUsed{false};
	bool voiceOn() const { return voiceEnabled.load(std::memory_order_relaxed); }
	json_t* voiceToJson() const { return json_boolean(voiceOn()); }
	void voiceFromJson(json_t* rootJ) {
		if (json_t* v = json_object_get(rootJ, "voice"))
			voiceEnabled.store(json_boolean_value(v), std::memory_order_relaxed);
	}

	const core::Canvas& frontCanvas() const { return canvas_[front_.load(std::memory_order_acquire)]; }

	Instrument();
	~Instrument() override;
	void process(const ProcessArgs& args) final;
	/// In the registry while in the engine (see core::Registry). A subclass that
	/// overrides these calls them.
	void onAdd(const AddEvent& e) override;
	void onRemove(const RemoveEvent& e) override;
	/// (an2212 robot) Initialize: what this class holds too (automation, loops, HUMAN, LIBERTE, DIRECTION, the sources).
	void onReset(const ResetEvent& e) override;
	void onReset() override {}  // a machine's own part (called by the one above)
	void dropBefore();

protected:
	// Helpers for subclasses.
	const core::Transport& transport() const { return core::Registry::get().transport; }
	const theory::Scale& scale() const { return theory::mood(transport().mood.load(std::memory_order_relaxed)); }
	int root() const { return transport().root.load(std::memory_order_relaxed); }
	/// (2026-11-17, SONS3 jeu) HUMAN of this machine now (core/Feel.hpp): `salt`
	/// sets machines apart. Calling it says the machine plays it.
	/// (lot1512 son, 5) `style`: its GEN style, for HUMAN BY STYLE (off: unused).
	core::feel::Params feelParams(uint32_t salt, const char* style = nullptr) const {
		feelUsed.store(true, std::memory_order_relaxed);
		return feelSet.params(transport().bpm.load(std::memory_order_relaxed), salt, style);
	}
	bool running() const { return transport().running.load(std::memory_order_relaxed); }
	/// (lot2012 rack) With a GROOVE of its own (core/Groove.hpp), the
	/// machine's own clock, and a swing of 0 (the clock is swung already).
	int64_t currentTick() const {
		return grooveRaw_.load(std::memory_order_relaxed) ? grooveTick_.load(std::memory_order_relaxed)
		                                                  : transport().tick.load(std::memory_order_relaxed);
	}
	float swing() const { return grooveRaw_.load(std::memory_order_relaxed) ? 0.f : transport().swing.load(std::memory_order_relaxed); }
	/// The GROOVE Core gives this machine (groove::Set::pack), 0 = none.
	uint32_t grooveNow() const { return grooveRaw_.load(std::memory_order_relaxed); }
	bool isFocused() const { return focused.load(std::memory_order_relaxed); }
	/// A Push Core owns the transport (see Transport::owned).
	bool hasCore() const { return transport().owned.load(std::memory_order_relaxed); }
	bool shiftHeld() const { return shift_; }
	/// A machine's own TEMPO knob (a Rack param on its front panel): it follows
	/// Core's tempo, and a turn by hand asks Core for that tempo. Call it from
	/// processAudio() at every sample.
	void linkTempo(engine::Param& knob, float min, float max) {
		if (!hasCore()) {
			// No Push Core: nobody takes a request and the transport holds nothing
			// meaningful. The knob stays where the hand leaves it.
			tempoSeen_ = knob.getValue();
			tempoLinked_ = true;
			return;
		}
		float v = knob.getValue();
		if (tempoLinked_ && v != tempoSeen_) {
			core::Registry::get().transport.askBpm(v);
			tempoHold_ = 256;  // let Core take it before following again
		}
		else if (tempoHold_ > 0)
			tempoHold_--;
		else
			knob.setValue(math::clamp(transport().bpm.load(std::memory_order_relaxed), min, max));
		tempoSeen_ = knob.getValue();
		tempoLinked_ = true;
	}
	/// A machine's own SHUFFLE knob (0..1), the same way: it follows Core's
	/// swing, and a turn by hand asks Core for that swing.
	void linkSwing(engine::Param& knob) {
		if (!hasCore()) {
			swingSeen_ = knob.getValue();
			swingLinked_ = true;
			return;
		}
		float v = knob.getValue();
		if (swingLinked_ && v != swingSeen_) {
			core::Registry::get().transport.askSwing(v);
			swingHold_ = 256;
		}
		else if (swingHold_ > 0)
			swingHold_--;
		else
			knob.setValue(math::clamp(swing(), 0.f, 1.f));
		swingSeen_ = knob.getValue();
		swingLinked_ = true;
	}
	/// A machine with a voice: call it from processAudio() at every sample with
	/// what its main outputs carry, and whether a cable is in one of them.
	void shareAudio(const ProcessArgs& args, float left, float right, bool patched) {
		if (!soundSane(left, right)) {  // (corrlis, S4) stopped here: nobody next door takes it in
			left = right = 0.f;
			soundBrokeAt.store(args.frame, std::memory_order_relaxed);
		}
		// (lot1512 sounddesign) what SELF follows (before the stage), then the sound
		// stage (mid / side, AM / RING / FILT by another machine): at rest, nothing.
		if (core::ModIn* sm = modGesture()) {
			sm->src.selfMono = 0.5f * (left + right);
			sm->stage.selfCell = rackMachine_;
			sm->stage.process(left, right, args.sampleTime);
		}
		dozeShared_ = std::fmax(dozeShared_, std::fmax(std::fabs(left), std::fabs(right)));  // (corr flux F21)
		dozePatched_ = patched;
		if (freeze_.active()) {  // (freeze, 22/11) recorded, or played back from the tape
			left = freeze_.tap(core::FZS_L, left);
			right = freeze_.tap(core::FZS_R, right);
		}
		audioLink.write(args.frame, left, right, patched);
		// (2026-11-17, SONS2 voix) And on the voice bus, patched or not: what a
		// VOCODER elsewhere takes as its modulator or its carrier.
		if (rackMachine_ == -2)
			rackMachine_ = core::rackMachineSlot(rackName());
		if (rackMachine_ >= 0)
			core::VoiceBus::get().write(rackMachine_, id, args.frame, left, right);
		else
			core::VoiceBus::get().tickFrame(args.frame);
	}
	/// (lot 0812E dormir) Push Core, at each sample, on the channel this machine
	/// hands its audio to: the channel is down to nothing (muted, out of the
	/// solo, its fader at 0, the 5 ms or GLIDE fade over) and not in the cue;
	/// or it is heard (anything else: a direct out, a cue, a level).
public:  // (lot 0812E dormir) written by Push Core
	std::atomic<bool> userDrop{false};  // User let go under one of Core's pages: no sound saved
	/// (corrlis, S4) Neither a NaN, nor an infinity, nor a level no sound has (it
	/// would overflow in a filter further on).
	static bool soundSane(float a, float b) { return std::fabs(a) + std::fabs(b) < 1e6f; }
	/// (corrlis, S4) The last frame this machine handed a sound that is not one (Core says it).
	std::atomic<int64_t> soundBrokeAt{-(int64_t(1) << 40)};
	qt::Stamp coreQuietAt{-(int64_t(1) << 40)}, coreHeardAt{-(int64_t(1) << 40)};
protected:
	/// (lot 0812E dormir) Nobody hears this machine at `frame`: no cable in its
	/// outputs (`jacksCabled`: the machine looks at all of them), not FREEZE,
	/// Push Core said its channel was down a moment ago and no Core heard it,
	/// no other module reads its sound (its AudioLink: ORAGE, ROSEE, RECOLTE,
	/// an ABSORB; its cell of the voice bus: a VOCODER, SEVE, an FM from it).
	/// A machine may then stop computing its sound (BRUME does).
	bool nobodyHears(int64_t frame, bool jacksCabled) const {
		constexpr int64_t kRecent = 4, kListen = 512;
		if (jacksCabled || freeze_.active() || audioLink.patched.load(std::memory_order_relaxed))
			return false;
		if (frame - coreQuietAt.load(std::memory_order_relaxed) > kRecent)
			return false;
		if (frame - coreHeardAt.load(std::memory_order_relaxed) <= kListen)
			return false;
		if (frame - audioLink.otherReadAt() <= kListen)
			return false;
		if (rackMachine_ >= 0 && frame - core::VoiceBus::get().readAt(rackMachine_) <= kListen)
			return false;
		return true;
	}
	/// (2026-11-05) Its elements' sends to Core's shared reverb (A) and echo
	/// (B), every sample (zeros when nothing sends: Core then adds nothing).
	void shareSends(const ProcessArgs& args, float aL, float aR, float bL, float bR) {
		if (!soundSane(aL, aR) || !soundSane(bL, bR)) {  // (corrlis, S4)
			aL = aR = bL = bR = 0.f;
			soundBrokeAt.store(args.frame, std::memory_order_relaxed);
		}
		if (freeze_.active()) {  // (freeze, 22/11) recorded, or played back from the tape
			aL = freeze_.tap(core::FZS_AL, aL);
			aR = freeze_.tap(core::FZS_AR, aR);
			bL = freeze_.tap(core::FZS_BL, bL);
			bR = freeze_.tap(core::FZS_BR, bR);
		}
		fxSendA.write(args.frame, aL, aR, false);
		fxSendB.write(args.frame, bL, bR, false);
	}
	/// (2026-11-20, volume2) The four buses A-D.
	void shareSends(const ProcessArgs& args, float aL, float aR, float bL, float bR, float cL, float cR, float dL, float dR) {
		shareSends(args, aL, aR, bL, bR);
		if (!soundSane(cL, cR) || !soundSane(dL, dR)) {
			cL = cR = dL = dR = 0.f;
			soundBrokeAt.store(args.frame, std::memory_order_relaxed);
		}
		if (freeze_.active()) {
			cL = freeze_.tap(core::FZS_CL, cL);
			cR = freeze_.tap(core::FZS_CR, cR);
			dL = freeze_.tap(core::FZS_DL, dL);
			dR = freeze_.tap(core::FZS_DR, dR);
		}
		fxSendC.write(args.frame, cL, cR, false);
		fxSendD.write(args.frame, dL, dR, false);
	}
	/// A machine's own RUN/STOP button: Core's Play.
	void askRun(bool run) { core::Registry::get().transport.askRun(run); }
	/// A machine's own RUN switch (a latching param): lit while Core runs, and
	/// flipping it by hand is Core's Play.
	void linkRun(engine::Param& sw) {
		if (!hasCore()) {
			runSeen_ = sw.getValue() > 0.5f;
			runLinked_ = true;
			return;
		}
		bool v = sw.getValue() > 0.5f;
		if (runLinked_ && v != runSeen_) {
			askRun(v);
			runHold_ = 256;
		}
		else if (runHold_ > 0)
			runHold_--;
		else
			sw.setValue(running() ? 1.f : 0.f);
		runSeen_ = sw.getValue() > 0.5f;
		runLinked_ = true;
	}
	/// A message on the display for two seconds ("UNDO: scene 3").
	void flash(const char* fmt, ...) {
		char buf[core::Guide::kTextLen + 1];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(buf, sizeof(buf), fmt, ap);
		va_end(ap);
		guide_.say("%s", buf);
	}
	bool selectHeld() const { return guide_.select; }
	/// The Automation button as a tap, for an instrument that also arms it its own way.
	void autoToggle() {
		Host h(this);
		play_.toggleAuto(running(), currentTick(), h);
	}
	/// The lane of what encoder `encoder` turns, nullptr when it has none.
	core::AutoLane* autoLane(int encoder) {
		int i = play_.bank.find(ownTarget(encoder));
		return i >= 0 && play_.bank.lane[i].has() ? &play_.bank.lane[i] : nullptr;
	}
	const core::AutoLane* autoLane(int encoder) const {
		int i = play_.bank.find(ownTarget(encoder));
		return i >= 0 && play_.bank.lane[i].has() ? &play_.bank.lane[i] : nullptr;
	}
	/// Erases it (Undo brings it back). False when there was none.
	bool autoErase(int encoder) {
		int i = play_.bank.find(ownTarget(encoder));
		if (i < 0)
			return false;
		Host h(this);
		play_.eraseLane(i, h);
		return true;
	}
	void setStatus(const char* fmt, ...) {
		int back = 1 - statusFront_.load(std::memory_order_relaxed);
		// Played by a Chords next door: the status line says so first.
		int used = 0;
		const char* driver = noteLink.driver();
		const core::NoteLink* by = &noteLink;
		if (!driver || noteLink.state() == core::NoteLink::Cable) {
			driver = melodyLink.driver();  // the melody lane (Push Chant on a poly synth)
			by = &melodyLink;
		}
		if (driver && by->state() != core::NoteLink::Cable) {
			used = std::snprintf(status_[back], sizeof(status_[back]), "< %s %s%s  ", driver, core::NoteLink::roleName(by->role()),
			                     by->state() == core::NoteLink::Pads ? " (pad wins)" : "");
			if (used < 0 || used >= static_cast<int>(sizeof(status_[back])))
				used = 0;
		}
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(status_[back] + used, sizeof(status_[back]) - static_cast<size_t>(used), fmt, ap);
		va_end(ap);
		statusFront_.store(back, std::memory_order_release);
	}
	/// A machine that takes notes from a driver next door: call it from
	/// processAudio() at every sample, where the jacks are read. `cable`: a
	/// cable is in its own GATE jack (the cable keeps the jack, the driver is
	/// ignored). `padHeld`: a mono machine has a pad of its own down (the pad
	/// wins). True: `out` is to be played as a cable in the jacks would be.
	bool takeNotes(const ProcessArgs& args, bool cable, bool padHeld, core::NoteFrame& out) {
		bool chords = noteLink.take(args.frame, cable, padHeld, out);
		core::NoteFrame mel;
		if (!melodyLink.take(args.frame, cable, padHeld, mel)) {
			if (freeze_.active())
				freezeNotes(chords, out);  // (freeze, 22/11) notes that change thaw
			return chords;
		}
		if (!chords)
			out = mel;
		else
			core::mergeLanes(mel, out, linkVoices(), out);  // both: the melody first, the chords after
		if (freeze_.active())
			freezeNotes(true, out);
		return true;
	}

	/// What PlayWrite asks the instrument (see core::PlayHost). An instrument
	/// that starts or stops a note loop itself hands one to PlayWrite.
	struct Host : core::PlayHost {
		Instrument* i;
		explicit Host(Instrument* inst) : i(inst) {}
		int autoTarget(int encoder) const override { return i->hereTarget(encoder); }
		float autoRead(int target) const override { return target == kDirTarget ? static_cast<float>(i->playDir_) : i->tempOwn(target); }  // (corrjeu) TEMP: not what is bent
		void autoWrite(int target, float value) override {
			if (target == kDirTarget) {
				i->playDir_ = core::clampPlayDir(static_cast<int>(value + 0.5f));
				return;
			}
			i->tempOpen();  // (corrmod) TEMP: a lane moves its own value, the bend goes on over it
			i->targetWrite(target, value);
		}
		core::RecordMode recordMode() const override { return i->recordMode(); }
		bool recordOwnNow() const override { return i->recordOwnNow(); }
		bool quantizeOwnNow() const override { return i->quantizeOwnNow(); }  // (lot 0812I, gestes2)
		bool fixedLengthOwn() const override { return i->fixedLengthOwn(); }  // (lot 0812C, gestes)
		bool loopOnScenes() const override { return i->loopOnScenes(); }
		bool loopPad(int row, int col) const override { return i->loopPad(row, col); }
		void replay(const push::PushEvent& e) override { i->onLoopEvent(e); }
		void replayAux(int pad, int value) override { i->onLoopAux(pad, value); }
		bool loopFromFirstNote() const override { return i->loopFromFirstNote(); }
		uint32_t undoStamp() const override { return i->undoStampHere() + i->modUndo_.serial; }
		bool turnsLink() const override { return i->modHeld_ || i->armedNow_ || i->modPages_.open(); }

		int pattern() const override { return i->currentPattern(); }
		int latchState() const override { return i->latchState(); }
		void latchToggle() override { i->latchToggle(); }
		void say(const char* text) override { i->guide_.say("%s", text); }
		float autoDefault(int target) const override { return i->targetDefault(target); }
		void autoName(int target, char* out, size_t size) const override { i->targetName(target, out, size); }
		int autoSteps(int target) const override { return i->targetSteps(target); }
	};

	/// What the Browse list asks the instrument (see core::BrowseHost).
	struct Sounds : core::BrowseHost {
		Instrument* i;
		explicit Sounds(Instrument* inst) : i(inst) {}
		int browseCount() const override { return i->browseCount(); }
		int browseCurrent() const override { return i->browseCurrent(); }
		const char* browseWhat() const override { return i->browseWhat(); }
		void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const override {
			i->browseItem(index, id, idSize, name, nameSize);
		}
		void browsePageName(int page, char* out, size_t size) const override { i->browsePageName(page, out, size); }
		void browseLoad(int index) override { i->browseLoad(index); }
		bool browseGap(int index) const override { return i->browseGap(index); }
		uint32_t browseGenres(int index) const override { return i->browseGenres(index); }  // (lot 0812C genre)
		int browseGenreOfGen() const override { return i->browseGenreOfGen(); }
		void browseGenrePick(int genre) override { i->browseGenrePick(genre); }
		void browseUserPageName(int page, char* out, size_t size) const override { i->browseUserPageName(page, out, size); }
		bool browseHasUser() const override { return i->userFolder() != nullptr; }
		int browseUserCount() const override { return i->userBank_.count(); }
		void browseUserItem(int index, char* name, size_t size) const override { std::snprintf(name, size, "%s", i->userBank_.name(index)); }
		const char* browseUserEmpty() const override { return i->browseUserEmpty(); }
		void browseUserLoad(int index) override { i->userBank_.askLoad(index); }
		void browseUserDelete(int index) override { i->userBank_.askDelete(index); }
		bool browseUserRestore() override {
			if (!i->userBank_.canRestore())
				return false;
			i->userBank_.askRestore();
			return true;
		}
		bool browseUserRename(int index) override {
			if (index < 0 || index >= i->userBank_.count())
				return false;
			i->namePage_.start(i->userBank_.name(index));
			return true;
		}
	};

private:
	/// The params behind the Device pages: this module's own.
	struct PageParams : core::DeviceParams {
		Instrument* i;
		explicit PageParams(Instrument* inst) : i(inst) {}
		engine::ParamQuantity* q(int id) const {
			int param = i->pageParam(id);
			return param >= 0 && param < static_cast<int>(i->paramQuantities.size()) ? i->paramQuantities[param] : nullptr;
		}
		float deviceMin(int id) const override {
			float lo = 0.f, hi = 1.f, v = 0.f;
			if (i->pageExtra(id, lo, hi, v))
				return lo;
			return q(id) ? q(id)->minValue : 0.f;
		}
		float deviceMax(int id) const override {
			float lo = 0.f, hi = 1.f, v = 0.f;
			if (i->pageExtra(id, lo, hi, v))
				return hi;
			return q(id) ? q(id)->maxValue : 1.f;
		}
		float deviceGet(int id) const override {
			float lo = 0.f, hi = 1.f, v = 0.f;
			if (i->pageExtra(id, lo, hi, v))
				return v;
			return q(id) ? i->params[i->pageParam(id)].value : 0.f;
		}
		void deviceSet(int id, float value) override {
			float lo = 0.f, hi = 1.f, v = 0.f;
			if (i->pageExtra(id, lo, hi, v)) {
				i->pageExtraSet(id, value);
				return;
			}
			int param = i->pageParam(id);
			if (q(id) && i->params[param].getValue() != value)
				i->params[param].setValue(value);
		}
	};
	// (freeze, 22/11) What a machine asked to freeze watches (core/MachineFreeze.hpp):
	// its params (from the recording on), its cabled inputs and its cables (from
	// the ask on), Core's clock and key, its scene, its Undo.
	static constexpr int kFreezeChannels = 16;
	core::FreezeWatch freezeParams_, freezeInputs_;
	std::vector<uint8_t> freezeInCh_, freezeOutCh_;  // channels of each input / output at the ask (0 = no cable)
	bool freezeOk_ = false;        // freezeHas(), as onAdd() found it
	bool freezeParamsTaken_ = false;
	core::BounceHold bounce_;      // (lot 0812I, gestes2) Select + Record held 1 s (core/SelectHelp.hpp)
	core::SelectMap selectMap_;    // (lot 0812I, gestes2) Select held alone 1 s: the map of the buttons
	bool freezeNoteHas_ = false;   // the notes from outside seen since the ask
	core::NoteFrame freezeNote_;
	float freezeSr_ = 48000.f;
	int freezeWas_ = core::FZ_OFF;
	// The measures' hook (RAPPORT_FREEZE.md): PUSHRACK_FREEZE_AT=<s> in the
	// environment = every machine that has it asks FREEZE once Core has played
	// that long, and the log says each change of its state. Unset: nothing.
	float freezeAutoAt_ = -1.f, freezeAutoRun_ = 0.f;
	// (lot 0812C live, ANALYSE_0712 D4) Thawed by Core's tempo (a ramp of a
	// scene, of a set, of SENTIER): frozen again by itself once the tempo has
	// stood still for kFreezeBackBars bars (the tape cannot play at another
	// tempo; before, it stayed thawed, the CPU up for good after a transition).
	static constexpr float kFreezeBackBars = 2.f;
	bool freezeTempoBack_ = false;
	float freezeTempoSeen_ = 0.f, freezeTempoStill_ = 0.f;
	int freezeLogged_ = core::FZ_OFF;
	/// A Push event: Select + Record (taken: true), or what thaws.
	bool freezeEvent(const push::PushEvent& e);
	void selectMapEvent(const push::PushEvent& e);  // (lot 0812I, gestes2)
	void selectMapDraw(core::Canvas& cv);           // (lot 0812I, gestes2)
	core::FreezeSeen freezeSeen_;  // at the ask
	core::FreezeSeen freezeNow() const;
	void freezeTake();     // the copies, at the ask
	void freezeLook();     // what moved, at each sample
	void freezeOutputs();  // the cabled outputs through the tape, after processAudio()
	void freezeDraw(core::Canvas& c);
	bool userArmed_ = false;  // (corrjeu) User held, nothing else touched yet
	core::Temp temp_;         // (corrjeu) TEMP: User held + an encoder
	bool tempKey_ = false;
	// The thread that saves the patch reads and opens temp_ while process() is not in it
	// (tempBusy_); until it is done nothing is bent (tempSaving_). process() never waits:
	// the lock held elsewhere, it leaves TEMP alone for this sample.
	std::atomic_flag tempBusy_ = ATOMIC_FLAG_INIT;
	std::atomic<bool> tempSaving_{false};
	std::atomic<int> tempAsk_{0};  // the save asks process() to put the data back: 1 asked, 2 done
	bool tempInside_ = false;
	bool tempEnter() {
		if (!tempInside_)
			tempInside_ = !tempBusy_.test_and_set(std::memory_order_acquire);
		return tempInside_;
	}
	void tempExit() {
		if (tempInside_) {
			tempInside_ = false;
			tempBusy_.clear(std::memory_order_release);
		}
	}
	json_t* toJsonUnbent();
	void tempToSave();
	float tempOwn(int target);
	bool tempEvent(const push::PushEvent& e);  // true: the event is TEMP's
	void tempOpen();                           // the settings bent on their own values
	core::RateGesture rateGesture_;  // Double held + scene button = RATE (see rateParam())
	void takeAsk(core::PatternLink& link, core::Launcher& launcher, bool isLoops, bool run, Host& host);
	void act(const core::Launcher::Act& a, bool isLoops, bool run, Host& host);
	int devicePage_ = 0;
	uint32_t devicePageSeen_ = 0;
	core::Launcher launcher_, loopLauncher_;
	transition::Receiver transition_;  // what Push Core publishes of a rack transition
	bool wasRunning_ = false;
	float tempoSeen_ = 0.f;
	int tempoHold_ = 0;
	bool tempoLinked_ = false;
	float swingSeen_ = 0.f;
	int swingHold_ = 0;
	bool swingLinked_ = false;
	bool runSeen_ = false;
	int runHold_ = 0;
	bool runLinked_ = false;
	char status_[2][64] = {};
	std::atomic<int> statusFront_{0};
	core::Canvas canvas_[2];
	std::atomic<int> front_{0};
	int64_t lastTick_ = -1;
	int64_t lastReset_ = 0;
	// (lot2012 rack) GROOVE: what Core gives (read every 256 samples by the
	// Registry's cell, found again every 4096) and the clock it makes.
	std::atomic<uint32_t> grooveRaw_{0};
	std::atomic<int64_t> grooveTick_{0};
	int grooveCell_ = -1;
	uint32_t grooveCount_ = 0;
	void grooveLook();
	int64_t tickNow(const core::Transport& t);
	uint32_t lastPanic_ = 0;  // (lot 0812F finitions) Transport::panicCount seen
	bool panicSeen_ = false;
	uint32_t lastHush_ = 0;  // (lot36) Transport::hushCount seen
	bool hushSeen_ = false;
	bool wasFocused_ = false;
	core::ButtonMapShow buttonMap_;  // (lot 0812C, gestes, E1) line 4 for a few seconds when the Push arrives
	bool shift_ = false;
	// Duplicate + Clip (core/StepClip.hpp): Duplicate down, the Clip press taken
	// (its release too), and the two clips of a copy or a paste (no stack).
	bool dupHeld_ = false, clipTaken_ = false;
	// (2026-11-05) MOD by gesture: Add Track held, Delete held, the pads
	// pressed while MOD was (taken: neither their release nor their pressure
	// reach the machine).
	bool modHeld_ = false, deleteHeld_ = false;
	bool seveGesture_ = false;  // (v3 SEVE) SEVE's LEARN holds this machine's gesture
	/// (v3 SEVE) SEVE learns (core/RackMod.hpp seveLearn): an encoder of this
	/// machine turned = a route of that source on the setting (true = a turn
	/// for the machine's LEARN path, which makes the route; nothing taken).
	void seveLearnEvent(const push::PushEvent& e);
	/// (v3 SEVE) A machine with no routes (a replica): the Rack param its Device
	/// page turns goes to SEVE, which keeps it as a target of its own.
	bool seveParamLearn(const push::PushEvent& e);
	uint64_t modPads_ = 0;
	uint8_t padPress_[push::kPadRows * push::kPadCols] = {};
	void modGestureEvent(const push::PushEvent& e, bool& taken);
	core::StepClip stepIn_, stepFit_;
	core::Guide guide_;
	int renderCountdown_ = 0;
	// Twinned (core/Twin.hpp): the asks of the machine that shows this one, and
	// what it is shown, every kTwinPublish samples (at once after an ask).
	static constexpr int kTwinPublish = 512;
	int twinCountdown_ = 0;
	void serviceTwin();
	/// The default twin pages (deviceMap()): page of sub-page `sub` of tab `t`, 0 = none.
	int twinDevicePage(int t, int sub) const;
	// The pages dealt to the tabs, kept for the map they were dealt from.
	mutable const void* twinDealtFrom_ = nullptr;
	mutable int twinDealtCount_ = -1;
	mutable int twinDealt_[core::kTwinTabs][core::kTwinSubs] = {};
	mutable uint8_t twinDealtSubs_[core::kTwinTabs] = {};

public:
	// (corr2 onde, contract 6, O14) THE LINKS OF ONDE for MOD:ALL (the flux lot's
	// page): how many links the machine has besides its routes (CANOPEE, POLLEN,
	// SOURCE with ONDE the engine edited: the links in use of its matrix), the
	// text of link `i` (its source and destination, 8 signs each, and its amount
	// -1..1), and Delete on it. Defaults: none.
	virtual int modLinkCount() const { return 0; }
	virtual bool modLinkText(int i, char* src8, char* dst8, float& amount) const {
		(void) i;
		(void) src8;
		(void) dst8;
		amount = 0.f;
		return false;
	}
	virtual bool modLinkDelete(int i) {
		(void) i;
		return false;
	}
};
