// Push Core — owns the Push 1 (hardware + virtual Push), the instrument
// focus, the clock, the copilot (mood scale + quantizer) and the mixer.
#include "../plugin.hpp"
#include "../push/Push1.hpp"
#include "../theory/Theory.hpp"
#include "AllScenes.hpp"
#include "Words.hpp"  // (corr2 surface) fit7, the buses by their real word
#include "UndoPick.hpp"  // (corr2 surface, S9) Undo on Volume: the newer gesture
#include "Console.hpp"
#include "Device.hpp"
#include "Instrument.hpp"
#include "LiveCore.hpp"
#include "MasterInsert.hpp"
#include "PushIO.hpp"
#include "Shared.hpp"
#ifdef PUSHRACK_APP
#include "AppBridge.hpp"
#include "AppSay.hpp"
#include "AppSpot.hpp"
#include "GestureLog.hpp"
#include "PadAsk.hpp"
#endif
#include "SeedLaw.hpp"  // (corr2 melodie, M2) a seed given back by hand
#include "SpscQueue.hpp"
#include "PushDraw.hpp"
#include "FbCache.hpp"  // (r4 perf, screens) the strips painted again only when they change
#include "PlayDeck.hpp"
#include "LiveLanes.hpp"
#include "OrageOverlay.hpp"
#include "Session.hpp"
#include "SessionColumns.hpp"
#include "Slots.hpp"
#include "TwinRow.hpp"  // (2026-11-05) wave 3: twin row
#include "Guests.hpp"   // (réanalyse 4) guest machines
#include "Transition.hpp"
#include "VirtualPush.hpp"
#include "Wall.hpp"
#include "VolumePage.hpp"  // (2026-11-20, volume2) the Volume page
#include "InputStrip.hpp"  // (2026-12-09, lot 0812H entree) a channel with a cable in: IN GAIN, peak, clip, tuner
#include "RackNrg.hpp"  // (lot 0812B) the rack's reach of its ENERGY (Volume > MIX, RACK NRG)
// CLAIRIÈRE: the strips, the pages and the Undo of the console, the send buses.
#include "../machines/clairiere/Console.hpp"
#include "../machines/clairiere/Mouse.hpp"  // (lot22) MIXER, the application's
#include "DeckBus.hpp"
#include "Dyn.hpp"
#include "SendBus.hpp"
#include "../facades/InsertMenu.hpp"  // (FIX5) the channels' inserts in the menu
#include "../facades/Look.hpp"  // (CERNES phase 2) Core in the CERNES look
#include "cernes/CoreGeom.hpp"
#include "SharedFx.hpp"
#include "Sidechain.hpp"
#include "Undo.hpp"
#include "Analog.hpp"
// (2026-11-05) wave 3: SCENES (a scene's key & tempo, the set to WAV, MASTER-RECOLTE)
#include "MasterMinus.hpp"
#include "RackLevel.hpp"  // (FIX2) the rack's level without ECORCE
#include "SceneMood.hpp"
#include "ScalePages.hpp"  // (2026-11-30, GAMMES) the pages of scales
#include "SetRecorder.hpp"
#include "LiveSets.hpp"      // (v3-live) SETS: the whole rack in one gesture
#include "LiveSetsRack.hpp"
#include "MidiSync.hpp"      // (v3-live) SYNC: MIDI clock in / out
#include "LaunchXl.hpp"      // (lot 0612) the Launch Control XL, no MIDI-Map
#include "XlModes.hpp"      // (lot 0612, xlultime) the XL's modes, planes, LEARN
#include "XlDevice.hpp"     // (lot 0712, xl3) which XL (mk2 or XL 3), the scan, the XL 3's DAW mode
#include "ExtClock.hpp"      // (2026-12-01) the CLOCK input
#include "LinkClock.hpp"     // (v3-live) SYNC LINK: Ableton Link
#include "MuteHold.hpp"      // (corr console, A1) the musical mute
#include "InsertDice.hpp"    // (corr console, A10, A12) DICE INSERT, the VOICE / GUITAR chains
#include "CoreMod.hpp"       // (corr console, A15) Core modulable: SEVE and the macros on the buses
#include "ModPages.hpp"      // (lot1512 sounddesign) RETURNS 3/3: the AMP columns
#include "GroupBus.hpp"      // (corr console, A16) the group bus
#include "Arrange.hpp"  // (reanalyse 4, manques) ARRANGE: the rack scenes recorded and played back
// (2026-11-05) wave 3: rack macros, the rack crossfader, the cue.
#include "Cue.hpp"
#include "RackMacro.hpp"
#include "RackMixMenu.hpp"
#include "RackXfade.hpp"
#include "ModIn.hpp"    // (2026-11-12, final) core::ModLfo, the rack LFO
#include "RackMod.hpp"  // (2026-11-12, final) the rack's sources of MOD
#include "SharedFxPage.hpp"  // (dekel vue) CORE FX: the machines see and set REVERB / ECHO
#include "ModuleBus.hpp"     // (2026-11-23, plateau) Plateau / Chronoblob 2 on a bus, no cable
#include "CoreBuses.hpp"     // (2026-11-22, console) CORE BUSES: the machines see the four buses
#include "CoreFx.hpp"   // (2026-11-13, r1) the common effects: macro targets, in the rack scenes
#include "JeuRack.hpp"  // (2026-11-17, SONS3 jeu) TUNING and HUMAN (core/CoreJeu.hpp)
#include "ChannelOrder.hpp"  // (2026-11-19, REANALYSE4 console) each machine on its own channel
#include "ScaleOut.hpp"      // (2026-11-19, REANALYSE4 console) SCALE OUT, the scale to the modular
#include "ChordQuant.hpp"    // (lot 0812H, modules) QUANT on the chord that sounds
#include "PanelMixer.hpp"    // (fusion 6) the faders and VU meters of the panel
#include "CeilingSwitch.hpp"  // (v10 console) MASTER+ CEILING in and out
#include "LoudMatch.hpp"     // (2026-11-19, REANALYSE4 console) LOUD: Core at a loudness target
#include "SongLink.hpp"      // (v3 SENTIER) the song mode asks its scenes and transitions here
#include "SceneRoles.hpp"    // (lot 0812C live, D1) a scene named in one tap
#include "LoadMeter.hpp"     // (lot 0812C live, D4) the load of the rack on the Push
#include "GenreBar.hpp"  // (corr2 genres, N4) a pad of genre lands on the bar
#include "RackStyleNow.hpp"  // (lot 0812F gensons) the style of the rack told to SENTIER
#include "SongRec.hpp"       // (lot 1212 jointures) REC SONG, BOUNCE: the recorder on bar lines
#include "SkipBack.hpp"      // (lot 1212 jointures) SKIP BACK: the last 3 min of the master (corr flux F5)
#include "RefTrack.hpp"      // (lot 1212 jointures) REF: a finished track beside the rack, the SPECTRUM
#include "LiveFx.hpp"        // (lot1512 effets) LIVE FX: THROW, BREAK, RISE, RISER of a channel
#include "VoiceFx.hpp"       // (lot 1212 jointures) VOICE FX: cut, stutter, throw on one channel
#include "ChannelTap.hpp"    // (lot 1212 jointures) CH n IN / FX: a channel as RECOLTE's source
#include "VcaGroups.hpp"     // (lot 1212 jointures) VCA GROUPS A-C

#include <algorithm>
#include <cctype>
#include <atomic>
#include <chrono>  // (2026-11-23, plateau) Rack -h: the scan thread
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <thread>

using namespace push;
using core::Canvas;
using core::Transport;

namespace {

// (2026-11-20, volume2) Sixteen channels: 1-8 have their jacks (inputs,
// direct outs, the panel's faders), 9-16 are for the machines heard without a
// cable beyond the eighth (no jack). Their params are appended after the
// others (the ids of a patch of before do not move).
constexpr int kChannels = 16;
constexpr int kInChannels = 8;
constexpr int kBuses = 4;  // A, B, C, D
constexpr float kSoundsLevel = 0.02f;  // a meter above this: the channel "plays" on the Session page
constexpr float kBpmShowSeconds = 2.f;
constexpr float kNoticeSeconds = 2.f;  // "TB-303 mute ON" on the bottom line
static_assert(core::kDeckSlots == core::kLiveAll, "the deck plays the two LIVE pages of a machine (core/Live.hpp)");
constexpr float kClickSeconds = 0.03f;

/// Fader position (0..1) -> gain. Top pad = 0 dB.
float faderGain(float level) {
	return level <= 0.f ? 0.f : level * level;
}

// Pitch class of the white keys (bottom row) and black keys (row above).
constexpr int kWhiteKeys[7] = {0, 2, 4, 5, 7, 9, 11};
int blackKeyAt(int col) {
	switch (col) {
		case 0: return 1;
		case 1: return 3;
		case 3: return 6;
		case 4: return 8;
		case 5: return 10;
		default: return -1;
	}
}

}  // namespace

struct PushCore : Module, VirtualPushHost {
	enum ParamId {
		ENUMS(LEVEL_PARAM, kInChannels),
		ENUMS(PAN_PARAM, kInChannels),
		ENUMS(SENDA_PARAM, kInChannels),
		ENUMS(SENDB_PARAM, kInChannels),
		ENUMS(MUTE_PARAM, kInChannels),
		ENUMS(SOLO_PARAM, kInChannels),
		MASTER_PARAM,
		RETURN_A_PARAM,
		RETURN_B_PARAM,
		BPM_PARAM,
		SWING_PARAM,
		RUN_PARAM,
		METRO_PARAM,
		ROOT_PARAM,
		MOOD_PARAM,
		// (2026-11-20, volume2) Appended: channels 9-16, sends C and D, returns C and D.
		ENUMS(LEVEL2_PARAM, kChannels - kInChannels),
		ENUMS(PAN2_PARAM, kChannels - kInChannels),
		ENUMS(SENDA2_PARAM, kChannels - kInChannels),
		ENUMS(SENDB2_PARAM, kChannels - kInChannels),
		ENUMS(MUTE2_PARAM, kChannels - kInChannels),
		ENUMS(SOLO2_PARAM, kChannels - kInChannels),
		ENUMS(SENDC_PARAM, kChannels),
		ENUMS(SENDD_PARAM, kChannels),
		RETURN_C_PARAM,
		RETURN_D_PARAM,
#ifdef PUSHRACK_APP
		// (voies, 28/12) Appended: a machine cut alone out of a channel it shares, one a place.
		ENUMS(CUT_PARAM, kChannels * chorder::kShare),
#endif
		NUM_PARAMS
	};
	enum InputId {
		ENUMS(IN_L_INPUT, kInChannels),
		ENUMS(IN_R_INPUT, kInChannels),
		RETURN_A_L_INPUT,
		RETURN_A_R_INPUT,
		RETURN_B_L_INPUT,
		RETURN_B_R_INPUT,
		CLOCK_INPUT,
		QUANT_INPUT,
		// (2026-11-20, volume2) Appended: the returns of buses C and D.
		RETURN_C_L_INPUT,
		RETURN_C_R_INPUT,
		RETURN_D_L_INPUT,
		RETURN_D_R_INPUT,
		NUM_INPUTS
	};
	enum OutputId {
		MAIN_L_OUTPUT,
		MAIN_R_OUTPUT,
		SEND_A_L_OUTPUT,
		SEND_A_R_OUTPUT,
		SEND_B_L_OUTPUT,
		SEND_B_R_OUTPUT,
		CLICK_OUTPUT,
		CLOCK_OUTPUT,
		RESET_OUTPUT,
		RUN_OUTPUT,
		QUANT_OUTPUT,
		// Appended: the ids above are in saved patches.
		ENUMS(DIRECT_L_OUTPUT, kInChannels),
		ENUMS(DIRECT_R_OUTPUT, kInChannels),
		CUE_L_OUTPUT,  // (2026-11-05) wave 3: the headphones (core/Cue.hpp)
		CUE_R_OUTPUT,
		SCALE_OUTPUT,  // (2026-11-19, REANALYSE4 console) the scale, 12 channels (core/ScaleOut.hpp)
		SEND_C_L_OUTPUT,  // (2026-11-20, volume2) the sends of buses C and D
		SEND_C_R_OUTPUT,
		SEND_D_L_OUTPUT,
		SEND_D_R_OUTPUT,
		NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };

	// (2026-11-20, volume2) The params of channel `c` (0-15) and of bus `b` (0-3).
	static int levelP(int c) { return c < kInChannels ? LEVEL_PARAM + c : LEVEL2_PARAM + c - kInChannels; }
	static int panP(int c) { return c < kInChannels ? PAN_PARAM + c : PAN2_PARAM + c - kInChannels; }
	static int muteP(int c) { return c < kInChannels ? MUTE_PARAM + c : MUTE2_PARAM + c - kInChannels; }
	static int soloP(int c) { return c < kInChannels ? SOLO_PARAM + c : SOLO2_PARAM + c - kInChannels; }
	/// (voies) The own mute of the machine at place `k` of channel `c`, when it shares it.
	/// The mute of place `k` of channel `c`. The plugin has none: nobody shares a channel there.
#ifdef PUSHRACK_APP
	static int cutP(int c, int k) { return CUT_PARAM + c * chorder::kShare + k; }
	engine::Param& cutOf(int c, int k) { return params[cutP(c, k)]; }
	const engine::Param& cutOf(int c, int k) const { return params[cutP(c, k)]; }
#else
	engine::Param cutNone_;  // 0
	engine::Param& cutOf(int, int) { return cutNone_.value = 0.f, cutNone_; }
	const engine::Param& cutOf(int, int) const { return cutNone_; }
#endif
	static int sendP(int b, int c) {
		switch (b) {
			case 0: return c < kInChannels ? SENDA_PARAM + c : SENDA2_PARAM + c - kInChannels;
			case 1: return c < kInChannels ? SENDB_PARAM + c : SENDB2_PARAM + c - kInChannels;
			case 2: return SENDC_PARAM + c;
			default: return SENDD_PARAM + c;
		}
	}
	static int retP(int b) {
		static const int k[kBuses] = {RETURN_A_PARAM, RETURN_B_PARAM, RETURN_C_PARAM, RETURN_D_PARAM};
		return k[b & 3];
	}
	static int retInL(int b) {
		static const int k[kBuses] = {RETURN_A_L_INPUT, RETURN_B_L_INPUT, RETURN_C_L_INPUT, RETURN_D_L_INPUT};
		return k[b & 3];
	}
	static int retInR(int b) {
		static const int k[kBuses] = {RETURN_A_R_INPUT, RETURN_B_R_INPUT, RETURN_C_R_INPUT, RETURN_D_R_INPUT};
		return k[b & 3];
	}
	static int sendOutL(int b) {
		static const int k[kBuses] = {SEND_A_L_OUTPUT, SEND_B_L_OUTPUT, SEND_C_L_OUTPUT, SEND_D_L_OUTPUT};
		return k[b & 3];
	}
	static int sendOutR(int b) {
		static const int k[kBuses] = {SEND_A_R_OUTPUT, SEND_B_R_OUTPUT, SEND_C_R_OUTPUT, SEND_D_R_OUTPUT};
		return k[b & 3];
	}
	/// A cable in RETURN x: the hand's own effect on bus x.
	bool returnCabled(int b) { return inputs[retInL(b)].isConnected() || inputs[retInR(b)].isConnected(); }
	/// Channel `c` has its jacks (1-8) and a cable in one of its DIRECT outs.
	bool directOut(int c) {
		return c < kInChannels && (outputs[DIRECT_L_OUTPUT + c].isConnected() || outputs[DIRECT_R_OUTPUT + c].isConnected());
	}

	// The pages that come over the focused instrument (core/Wall.hpp: a short
	// press latches, holding shows the page while held).
	using Overlay = wall::Pages::Page;

	// --- Push -----------------------------------------------------------------
	PushSurface surface_;
	PushIO io_;
	SpscQueue<PushEvent, 256> uiEvents_;
	float padPressure_[kPadCount] = {};
	bool padHeld_[kPadCount] = {};
	bool encTouched_[static_cast<int>(Encoder::Count)] = {};
	float strip_ = 0.5f;
	std::atomic<int> paletteTestPage_{-1};
	int drawnPalettePage_ = -2;

	// --- focus / overlays -----------------------------------------------------
	// Instruments are other modules: these pointers are only good while their
	// module is in the registry. checkRegistry() drops them at the start of the
	// first frame after one left (see core::Registry, "Lifetime").
	Instrument* focused_ = nullptr;
	core::Registry::Ref focusedRef_ = 0;
	Instrument* slots_[core::kSlots] = {};
	uint32_t registrySeen_ = 0;
	wall::Pages pages_;
	// The Session page (core/Session.hpp): the columns are read from the rack at
	// each redraw and before each of its events.
	session::View session_;
	Instrument* sessionOwner_[session::kMaxColumns] = {};
	core::Canvas sessionCanvas_;
	core::Guide sessionGuide_;
	// Rack transitions and rack ENERGY on the Session page (core/Transition.hpp):
	// a scene button held, the strip of the page.
	transition::Stage stage_;
	int64_t stageTick_ = -1;
	int chainToQueue_ = -1;
	// (reanalyse 4, manques) ARRANGE (core/Arrange.hpp): Record on the Session page.
	core::Arrange arrange_;
	uint32_t arrLandSeen_ = 0;
	bool arrRan_ = false;
	uint32_t stageSaid_ = 0;
	// What each scene asks of each machine (session::sharedMap(), saved here):
	// Delete / Duplicate held on the Session page, and its own Undo.
	bool deleteHeld_ = false;
	bool bankByHand_ = false;  // (2026-11-18, fix4) a bank of the wall chosen by Left / Right (wall::openBank)
	transition::DeleteHold deleteHold_;  // (2026-11-13, r1) a scene held, then Delete: reset on the release
	bool duplicateHeld_ = false;
	int duplicateFrom_ = -1;  // Duplicate held: the scene pressed first
	bool duplicateLinks_ = false;  // (lot 0812) Shift with it: links, not a copy
	core::UndoStack<session::SceneMapData> mapUndo_;
	session::SceneMapData mapLive_;
	// (2026-11-04) The chain of the rack's scenes (core/Session.hpp): the bars
	// of the scene that plays, and what they were before the press of a scene
	// button (a press that becomes a chain gesture is taken back).
	session::ChainRunner chainRun_;
	session::ChainRunner chainBefore_;
	// (lot 0812, ANALYSE_0712 A2) The rack scene before the press (with
	// chainBefore_), and the takings back of the Stage already applied.
	int rackBefore_ = -1;
	uint32_t takenBackSeen_ = 0;
	bool pressAtOnce_ = false;  // the press landed at once (Shift + scene): nothing to take back
	// The Knobs next door has the Push (the Device button, core/Device.hpp):
	// the machine it belongs to, which keeps its lit button on the row.
	Instrument* host_ = nullptr;
	core::Registry::Ref hostRef_ = 0;
	// The page of controls asked of the machine (its own count is only
	// published at its next redraw: two quick presses must not read it twice).
	core::Registry::Ref devRef_ = 0;
	int devPage_ = 0;
	bool shift_ = false;
	bool selectHeld_ = false;
	int slotPage_ = 0;  // upper row shows slots 1-8 or 9-16 (Left / Right arrows)
	bool muteHeld_ = false;
	bool soloHeld_ = false;
	// A message on the bottom line for two seconds (a machine muted from its button).
	char notice_[kDisplayWidth + 1] = {};
	double noticeUntil_ = 0.0;
	core::UndoPick undoPick_;  // (corr2 surface, S9 / G17) Undo on Volume: console or machine, the newer
	// (corr2 surface, S10 / N3) the page a message of line 4 was said on: another page
	// (Volume to Session...) drops it, as its 2 s do ("SWING in eighths" stayed on 3 pages)
	int noticePage_ = 0;
	char pendingSay_[2 * kDisplayWidth + 1] = {};  // (corr console, D1) a mute that waits for its line: kept on line 4
	double focusNamesUntil_ = 0.0;  // the instrument names on line 4 after a change of focus
	/// (2026-11-12, final) The names of the machines for the first second of Shift.
	static constexpr double kShiftNamesSeconds = 1.0;
	double shiftSince_ = 0.0;
	bool shiftNamesWas_ = false;
	int mixSel_ = 0;
	// (2026-11-20, volume2) The Volume page (core/VolumePage.hpp): its four
	// pages on Left / Right, Device in Volume (its tabs), MUTE QUANT; the bank
	// of channels 1-8 / 9-16 is console_.bank (Octave Up / Down).
	int volPage_ = volume::P_VOLUME;
	volume::Dev dev_;
	int muteQuant_ = volume::Q_BAR;
	int listTurn_ = 0;  // a list of Device (MUTE Q, ORDER) moves one place every three detents
	bool volumeSwallow_ = false;  // Volume pressed to leave Device: its release is not the page's
	console::MindMeldConsole console_;  // MindMeld MixMaster behind the fader wall, when present
	double lastEncTime_[static_cast<int>(Encoder::Count)] = {};
	float boost_[kChannels] = {};
	// (2026-11-20, perf) The pan's gains of each channel (processMixer).
	bool panSet_[kChannels] = {};
	float panSeen_[kChannels] = {}, panCos_[kChannels] = {}, panSin_[kChannels] = {};
	core::Meter meter_[kChannels];  // channel peak, decays
	double bpmShowUntil_ = 0.0;
	uint32_t runAskSeen_ = 0;  // last RUN request taken from the transport
	// CLAIRIÈRE (machines/clairiere): the strip of each channel (EQ, filter,
	// comp, duck, drive; neutral = skipped), the pages of the console on the
	// row above the pads, and its sixteen levels of Undo.
	clairiere::Settings chStrip_[kChannels];
	clairiere::Strips strips_;
	clairiere::Nav nav_;
	// The LIVE pages of the machines on the console (core/Live.hpp): a
	// machine's button held = its eight LIVE encoders and its scenes; MIX on
	// MIX = LIVE 2/2, encoder n = LIVE 1 of channel n's machine.
	core::LiveConsole live_;
	// The finger keeps its knob (core/PlayDeck.hpp): the encoders of the
	// Session page play the machine chosen (its LIVE page) or, in the rack
	// view, LIVE 1 of each column's machine; on the console the machine held.
	// A finger keeps what it touched, Shift + a tap pins it. The pins are
	// saved ("play"), in the page's Undo (the order says whose Undo is last).
	core::Deck sessionDeck_;
	core::Deck consoleDeck_;
	core::UndoOrder sessionOrder_;  // 0 = the scenes' edits (mapUndo_), 1 = the pins
	core::UndoOrder consoleOrder_;  // 0 = the console (undo_), 1 = its pins
	bool deckRack_ = false;         // the Session page: the rack view (Device)
	double deckShowUntil_ = 0.0;    // the encoders on lines 2-3 of the Session page until then
	double padSaidUntil_ = 0.0;     // a pad's words on line 1 until then
	// The machines at hand on ORAGE's page (core/LiveLanes.hpp, 2026-11-03):
	// ORAGE focused, its own button held + a machine's button = the encoders play its LIVE
	// encoders, the pads stay ORAGE's. The same deck as Session's (a finger
	// keeps, Shift + a finger held 0.5 s pins), its own pins ("play"."orage"), its Undo
	// behind ORAGE's (the order of the gestures, 0 = ORAGE's own, 1 = the pins).
	core::Deck orageDeck_;
	core::UndoOrder orageOrder_;
	int64_t orageOn_ = -1;    // the machine whose deck is open, -1 = ORAGE's own encoders
	int64_t orageHost_ = -1;  // the ORAGE whose page it was (its panel shows the deck)
	// (2026-11-18) ORAGE's own upper button held (its index on the row) and, fix4,
	// the deck that was open when it went down ("the same again" closes it).
	core::OrageHold orageHold_;
	core::OrageGo orageGo_;  // (lot2012 core2) ORAGE's page: a machine's button goes on its release
	uint8_t orageTaken_ = 0;  // bit n: the finger on encoder n plays a machine (not told to ORAGE)
	// (2026-11-03) A button of the upper row held on the Session page: half a
	// second = go to that machine (core::kSceneStoreSeconds; ORAGE's page: the tap goes, 2026-11-18).
	int upperHeld_ = -1;         // its slot, -1 none
	double upperHeldAt_ = 0.0;
	core::group::GroupUndo<core::UndoStack<clairiere::Mix>> undo_;  // (corr console, A16) the groups beside each entry
	clairiere::Mix undoLive_;
	int64_t rackFrame_ = 0;  // Rack's frame, for the buses the display looks at
	// (2026-11-05, sound batch) The shared reverb (Send A) and echo (Send B)
	// of the rack (core/SharedFx.hpp), their settings and the master bus's
	// (the console's pages REVERB, ECHO, MASTER: in the Mix, so in its Undo),
	// the master's glue and saturation (core/Dyn.hpp), the fade of the master
	// insert (core/MasterInsert.hpp).
	clairiere::Bus bus_;
	// (2026-11-20, volume2) The effect of each of the four buses (core/SharedFx.hpp BusFx).
	std::unique_ptr<core::sfx::BusFx> bfx_[kBuses];
	// (corrlis, S4) A sound that is not one (NaN, infinity) on a channel: when last, when said again.
	int64_t brokeAt_[kChannels] = {};  // (0: never)
	double brokeSayAt_[kChannels] = {};
	// (2026-11-23, plateau) A module of the rack on a bus, by an invisible cable
	// (core/ModuleBus.hpp): what the UI thread found of each (two copies, the
	// audio thread reads the front one), each one's cable and fade, the default
	// TYPE of a new Core, the page of its settings on each bus.
	static constexpr int kModKinds = core::modbus::kKinds;
	core::modbus::Found modFound_[kModKinds][2];
	std::atomic<int> modFront_[kModKinds] = {{0}, {0}};
	core::modbus::Link modLink_[kModKinds];
	core::modbus::Link::Step modStep_[kModKinds];
	Module* modMod_[kModKinds] = {};  // the module of this sample's step (the audio thread)
	struct ModPorts {
		int inL = -1, inR = -1, outL = -1, outR = -1;
		bool inCabled[2] = {false, false};
	} modPorts_[kModKinds];
	core::modbus::Defaults modDefaults_;
	core::modbus::DryTake modDry_[kModKinds];  // (plateau) the dry of a send bus, taken and given back
	bool modFromPatch_ = false;
	bool modTold_[kModKinds] = {};
	int modPage_[kBuses] = {};
	float modSr_ = 0.f;
	float modScanT_ = 1.f, modTextT_ = 1.f;
	engine::Engine* modEngine_ = nullptr;
	std::thread modHeadless_;  // Rack -h: no UI thread, the scan has its own
	std::atomic<bool> modStop_{false};

	const core::modbus::Found& modFound(int k) const { return modFound_[k][modFront_[k].load(std::memory_order_acquire) & 1]; }
	/// The audio thread (or a locked engine): module `id` if it is still in the rack
	/// (and of `model`, when given); nullptr else.
	Module* modModule(int64_t id, const void* model = nullptr) const {
		if (id < 0 || !modEngine_)
			return nullptr;
		Module* m = modEngine_->getModule_NoLock(id);
		if (!m || (model && static_cast<const void*>(m->model) != model))
			return nullptr;
		return m;
	}
	/// The UI thread (or Rack -h's scan thread): the modules of the rack looked
	/// for twice a second, their settings' texts ten times.
	void modScan(float dt) {
		modScanT_ += dt;
		modTextT_ += dt;
		bool rescan = modScanT_ >= 0.5f, retext = modTextT_ >= 0.1f;
		if (!rescan && !retext)
			return;
		if (rescan)
			modScanT_ = 0.f;
		if (retext)
			modTextT_ = 0.f;
		engine::Engine* eng = APP->engine;
		if (!eng)
			return;
		std::vector<int64_t> ids, cables;
		if (rescan) {
			ids = eng->getModuleIds();
			cables = eng->getCableIds();
		}
		for (int k = 0; k < kModKinds; k++) {
			int front = modFront_[k].load(std::memory_order_acquire) & 1;
			const core::modbus::Found& cur = modFound_[k][front];
			core::modbus::Found& nx = modFound_[k][1 - front];
			Module* m = nullptr;
			if (rescan) {
				// The one held while it is there; else the first in the rack.
				Module* keep = cur.id >= 0 ? eng->getModule(cur.id) : nullptr;
				if (keep && static_cast<const void*>(keep->model) == cur.model)
					m = keep;
				for (size_t i = 0; !m && i < ids.size(); i++) {
					Module* c = eng->getModule(ids[i]);
					if (c && c->model && c->model->plugin && core::modbus::kindOf(c->model->plugin->slug.c_str(), c->model->slug.c_str()) == k + 1)
						m = c;
				}
				nx = core::modbus::Found();
				if (m) {
					nx.id = m->id;
					nx.model = m->model;
					auto port = [](const std::vector<PortInfo*>& infos, int side) {
						for (size_t i = 0; i < infos.size(); i++)
							if (infos[i] && core::modbus::audioPortName(infos[i]->name.c_str(), side))
								return static_cast<int>(i);
						return -1;
					};
					nx.inL = port(m->inputInfos, 0);
					nx.inR = port(m->inputInfos, 1);
					nx.outL = port(m->outputInfos, 0);
					nx.outR = port(m->outputInfos, 1);
					if (nx.inL < 0 && !m->inputs.empty())
						nx.inL = 0;
					if (nx.outL < 0 && !m->outputs.empty())
						nx.outL = 0;
					for (int64_t cid : cables) {
						Cable* c = eng->getCable(cid);
						if (c && c->inputModule == m) {
							if (c->inputId == nx.inL)
								nx.inCabled[0] = true;
							if (c->inputId == nx.inR)
								nx.inCabled[1] = true;
						}
					}
					for (size_t p = 0; p < m->paramQuantities.size() && p < m->params.size() && nx.nParams < core::modbus::kMaxParams; p++) {
						ParamQuantity* q = m->paramQuantities[p];
						if (!q || !core::modbus::settingName(q->name.c_str()))
							continue;
						int i = nx.nParams++;
						nx.param[i] = static_cast<int16_t>(p);
						nx.min[i] = q->getMinValue();
						nx.max[i] = q->getMaxValue();
						nx.def[i] = q->getDefaultValue();
						nx.snap[i] = q->snapEnabled ? 1 : 0;
						core::modbus::shortName(q->name.c_str(), nx.name[i], sizeof(nx.name[i]));
						if (q->name == core::modbus::kDry[k].name) {
							nx.dryParam = static_cast<int>(p);
							nx.dryTarget = core::modbus::kDry[k].toMax ? nx.max[i] : nx.min[i];
						}
						std::snprintf(nx.longName[i], sizeof(nx.longName[i]), "%s", q->name.c_str());
					}
					if (m->id != cur.id) {
						INFO("PushRack Core: %s found (module %lld), audio in %d/%d out %d/%d, %d settings", core::modbus::nameOf(k + 1),
						     static_cast<long long>(m->id), nx.inL, nx.inR, nx.outL, nx.outR, nx.nParams);
						for (size_t i = 0; i < m->inputInfos.size(); i++)
							INFO("  in %d: %s", static_cast<int>(i), m->inputInfos[i] ? m->inputInfos[i]->name.c_str() : "");
						for (size_t i = 0; i < m->outputInfos.size(); i++)
							INFO("  out %d: %s", static_cast<int>(i), m->outputInfos[i] ? m->outputInfos[i]->name.c_str() : "");
						for (int i = 0; i < nx.nParams; i++)
							INFO("  param %d: %s [%s] %g..%g%s", nx.param[i], nx.longName[i], nx.name[i], nx.min[i], nx.max[i], nx.snap[i] ? " snap" : "");
					}
				}
			}
			else {
				nx = cur;
				if (nx.id >= 0) {
					m = eng->getModule(nx.id);
					if (!m || static_cast<const void*>(m->model) != nx.model) {
						m = nullptr;
						nx = core::modbus::Found();
						modScanT_ = 0.5f;  // looked for again at once
					}
				}
			}
			if (m)
				for (int i = 0; i < nx.nParams; i++) {
					int p = nx.param[i];
					ParamQuantity* q = p < static_cast<int>(m->paramQuantities.size()) ? m->paramQuantities[p] : nullptr;
					if (!q)
						continue;
					std::string t = q->getDisplayValueString() + q->getUnit();
					size_t a = t.find_first_not_of(' ');
					std::snprintf(nx.text[i], sizeof(nx.text[i]), "%s", a == std::string::npos ? "" : t.c_str() + a);
				}
			nx.serial = cur.serial + 1;
			modFront_[k].store(1 - front, std::memory_order_release);
		}
	}
	/// The module's inputs Core wrote let go: free ports again (a real cable keeps its own).
	static void modRelease(Module* m, const ModPorts& p) {
		if (!m)
			return;
		const int in[2] = {p.inL, p.inR};
		for (int s = 0; s < 2; s++)
			if (in[s] >= 0 && in[s] < static_cast<int>(m->inputs.size()) && !p.inCabled[s] && (s == 0 || in[1] != in[0])) {
				m->inputs[in[s]].voltages[0] = 0.f;
				m->inputs[in[s]].channels = 0;
			}
	}
	/// (plateau) The cable made: the dry of module `m` to the send's value, once.
	void modDryTake(int k, Module* m, const core::modbus::Found& f) {
		float w;
		if (m && f.dryParam >= 0 && f.dryParam < static_cast<int>(m->params.size())
		    && modDry_[k].take(m->id, f.dryParam, m->params[f.dryParam].getValue(), f.dryTarget, w))
			m->params[f.dryParam].setValue(w);
	}
	/// (plateau) The cable gone, module `m` still there: its dry of before, if untouched.
	void modDryBack(int k, Module* m) {
		core::modbus::DryTake& d = modDry_[k];
		float w;
		if (!d.on)
			return;
		if (!m || m->id != d.id || d.param >= static_cast<int>(m->params.size())) {
			d.forget();
			return;
		}
		if (d.giveBack(m->params[d.param].getValue(), w))
			m->params[d.param].setValue(w);
	}
	/// Core removed or bypassed: every module it carried let go at once.
	void modLetGo() {
		for (int k = 0; k < kModKinds; k++) {
			core::modbus::Link& L = modLink_[k];
			if (L.driving) {
				Module* m = modModule(L.id);
				modRelease(m, modPorts_[k]);
				modDryBack(k, m);
			}
			modDry_[k].forget();
			L = core::modbus::Link();
			L.setSampleRate(modSr_);
			modStep_[k] = core::modbus::Link::Step();
			modMod_[k] = nullptr;
		}
	}
	/// The audio thread, before the buses: which bus carries each module now,
	/// the default TYPE of a new Core, the word to a patch that does not use
	/// the module of its rack; then each cable's step.
	void modBusPrepare() {
		float sr = 1.f / sampleTime_;
		if (sr != modSr_) {
			modSr_ = sr;
			for (auto& L : modLink_)
				L.setSampleRate(sr);
		}
		int typeKind[kBuses];
		bool taken[kBuses];
		for (int b = 0; b < kBuses; b++) {
			core::sfx::BusRef r = bus_.ref(b);
			typeKind[b] = core::sfx::moduleOfBusType(core::sfx::busType(r));
			taken[b] = returnCabled(b) || core::sendBus(b).owner() >= 0;
		}
		for (int k = 0; k < kModKinds; k++) {
			const core::modbus::Found& f = modFound(k);
			Module* m = f.present() ? modModule(f.id, f.model) : nullptr;
			if (m) {
				int bb = core::modbus::Defaults::kBusOf[k];
				core::sfx::BusRef r = bus_.ref(bb);
				static const int kFactory[2] = {core::sfx::busTypeOf("224"), core::sfx::busTypeOf("ECHO")};
				int mt = core::sfx::busTypeOfModule(k + 1);
				int t = modDefaults_.take(k, true, core::sfx::busType(r), kFactory[k], mt);
				if (t >= 0) {
					keepMix("bus %c %s", 'A' + bb, core::modbus::wordOf(k + 1));
					core::sfx::setBusType(r, t);
					typeKind[bb] = k + 1;
					say("BUS %c = the %s of the rack, no cable  (Undo: %s)", 'A' + bb,
					    core::modbus::nameOf(k + 1), core::sfx::kBusTypeList[kFactory[k]].name);
				}
				else if (modFromPatch_ && !modTold_[k] && core::modbus::firstOfType(k + 1, typeKind) < 0) {
					modTold_[k] = true;
					say("%s in the rack: Volume>Device>BUSES %c, enc 1 = %s", core::modbus::nameOf(k + 1), 'A' + bb,
					    core::modbus::wordOf(k + 1));
				}
			}
			core::modbus::Link& L = modLink_[k];
			int want = core::modbus::carrier(k + 1, typeKind, m != nullptr, taken);
			if (m && (L.id == f.id || !L.driving)) {
				// The ports of the module held (a module that left keeps the ones it had, to be let go).
				modPorts_[k].inL = f.inL;
				modPorts_[k].inR = f.inR;
				modPorts_[k].outL = f.outL;
				modPorts_[k].outR = f.outR;
				modPorts_[k].inCabled[0] = f.inCabled[0];
				modPorts_[k].inCabled[1] = f.inCabled[1];
			}
			int64_t before = L.id;
			bool wasDriving = L.driving;
			Module* held = L.driving ? (L.id == f.id ? m : modModule(L.id)) : nullptr;
			core::modbus::Link::Step st = L.advance(want, want >= 0 ? f.id : -1, held != nullptr);
			Module* now = nullptr;
			if (st.release) {
				Module* gone = before == f.id ? m : modModule(before);
				modRelease(gone, modPorts_[k]);
				modDryBack(k, gone);  // (plateau) its dry of before, if untouched
			}
			else if (st.write)
				now = L.id == f.id ? m : modModule(L.id);
			if (wasDriving && !L.driving && !st.release)
				modDry_[k].forget();  // the module went with the cable
			if (!wasDriving && L.driving && now)
				modDryTake(k, now, f);  // (plateau) the cable made: no dry back on a send bus
			if (st.write && !now) {  // (cannot be: the module was just checked) nothing written, nothing read
				st.write = false;
				st.held = true;
			}
			modStep_[k] = st;
			modMod_[k] = now;
		}
	}
	/// Bus `b` carries a module this sample (or fades one out).
	bool modCarries(int b) const {
		for (int k = 0; k < kModKinds; k++)
			if (modStep_[k].bus == b && (modStep_[k].write || modStep_[k].held))
				return true;
		return false;
	}
	/// The send of bus `b` into its module, the module's return out (`rl`, `rr`).
	void modBusAt(int b, float il, float ir, float& rl, float& rr) {
		rl = rr = 0.f;
		for (int k = 0; k < kModKinds; k++) {
			const core::modbus::Link::Step& st = modStep_[k];
			if (st.bus != b)
				continue;
			float l = 0.f, r = 0.f;
			if (st.write) {
				Module* m = modMod_[k];
				const ModPorts& p = modPorts_[k];
				int ni = static_cast<int>(m->inputs.size()), no = static_cast<int>(m->outputs.size());
				if (p.inL >= 0 && p.inL < ni && !p.inCabled[0]) {
					m->inputs[p.inL].voltages[0] = il * st.g;
					m->inputs[p.inL].channels = 1;
				}
				if (p.inR >= 0 && p.inR < ni && p.inR != p.inL && !p.inCabled[1]) {
					m->inputs[p.inR].voltages[0] = ir * st.g;
					m->inputs[p.inR].channels = 1;
				}
				if (p.outL >= 0 && p.outL < no)
					l = m->outputs[p.outL].getVoltage();
				r = p.outR >= 0 && p.outR < no ? m->outputs[p.outR].getVoltage() : l;
			}
			float ol, orr;
			modLink_[k].back(st, l, r, ol, orr);
			rl += ol;
			rr += orr;
		}
	}
	/// Undo: the settings of the modules now (an entry of a module's turn).
	void modKeepExt(core::modbus::ExtMix& e) const {
		e.own = 1;
		for (int k = 0; k < kModKinds; k++) {
			const core::modbus::Found& f = modFound(k);
			Module* m = f.present() ? modModule(f.id, f.model) : nullptr;
			e.id[k] = m ? f.id : -1;
			e.n[k] = 0;
			if (!m)
				continue;
			for (int i = 0; i < f.nParams; i++) {
				int p = f.param[i];
				if (p >= static_cast<int>(m->params.size()))
					continue;
				int j = e.n[k]++;
				e.param[k][j] = static_cast<int16_t>(p);
				e.v[k][j] = m->params[p].getValue();
			}
		}
	}
	void modApplyExt(const core::modbus::ExtMix& e) {
		if (!e.own)
			return;
		for (int k = 0; k < kModKinds; k++) {
			Module* m = modModule(e.id[k]);
			if (!m)
				continue;
			for (int j = 0; j < e.n[k] && j < core::modbus::kMaxParams; j++)
				if (e.param[k][j] >= 0 && e.param[k][j] < static_cast<int>(m->params.size()))
					m->params[e.param[k][j]].setValue(e.v[k][j]);
		}
	}
	/// Volume > Device > BUSES on a bus whose TYPE is a module: encoders 2-8 (enc 1..7).
	void modColumn(int b, int kind, int enc, char* name, size_t ns, char* value, size_t vs) {
		name[0] = value[0] = 0;
		int k = kind - 1;
		if (k < 0 || k >= kModKinds)
			return;
		const core::modbus::Found& f = modFound(k);
		if (!f.present()) {
			if (enc == 1) {
				std::snprintf(name, ns, "%s", core::modbus::wordOf(kind));
				std::snprintf(value, vs, "not here");
			}
			return;
		}
		int n = f.nParams;
		int page = core::modbus::Pages::clampPage(n, modPage_[b]);
		if (core::modbus::Pages::pageKnob(n, enc)) {
			std::snprintf(name, ns, "PAGE");
			std::snprintf(value, vs, "%d/%d", page + 1, core::modbus::Pages::count(n));
			return;
		}
		int i = core::modbus::Pages::at(n, page, enc);
		if (i < 0)
			return;
		std::snprintf(name, ns, "%s", f.name[i]);
		std::snprintf(value, vs, "%s", f.text[i]);
	}
	/// A turn of encoder `enc` (1..7) of BUSES on a module. `pageStep`: the PAGE knob's step (three detents a page).
	void modTurn(int b, int kind, int enc, int delta, int pageStep, int gid) {
		int k = kind - 1;
		if (k < 0 || k >= kModKinds)
			return;
		const core::modbus::Found& f = modFound(k);
		Module* m = f.present() ? modModule(f.id, f.model) : nullptr;
		if (!m) {
			say("BUS %c %s: no %s in the rack  (add one, no cable)", 'A' + b, core::modbus::wordOf(kind), core::modbus::nameOf(kind));
			return;
		}
		int n = f.nParams;
		if (core::modbus::Pages::pageKnob(n, enc)) {
			if (!pageStep)
				return;
			modPage_[b] = core::modbus::Pages::clampPage(n, modPage_[b] + pageStep);
			say("%s: page %d/%d of its settings", core::modbus::wordOf(kind), modPage_[b] + 1, core::modbus::Pages::count(n));
			return;
		}
		int page = core::modbus::Pages::clampPage(n, modPage_[b]);
		int i = core::modbus::Pages::at(n, page, enc);
		if (i < 0)
			return;
		int p = f.param[i];
		if (p < 0 || p >= static_cast<int>(m->params.size()))
			return;
		float v = m->params[p].getValue();
		float nv = core::modbus::turned(v, f.min[i], f.max[i], f.snap[i] != 0, delta, shift_);
		if (nv == v)
			return;
		if (clairiere::Mix* s = undo_.keepGesture(gid + 400000 * (page + 1), "%s %s", core::modbus::wordOf(kind), f.name[i])) {
			readMix(*s);
			modKeepExt(s->ext);
		}
		m->params[p].setValue(nv);
	}
	/// Line 1 of BUSES on a module: who answers.
	bool modHint(int b, char* out, size_t size) {
		core::sfx::BusRef ref = bus_.ref(b);
		if (ref.family() != core::sfx::FAM_MODULE || core::sfx::busType(ref) == 0)
			return false;
		int kind = ref.m->moduleKind(), k = kind - 1;
		const core::modbus::Found& f = modFound(k);
		const char* w = core::modbus::wordOf(kind);
		if (!f.present())
			std::snprintf(out, size, "no %s in rack", w);
		else if (core::sendBus(b).owner() >= 0)
			std::snprintf(out, size, "ORAGE has it");
		else if (returnCabled(b))
			std::snprintf(out, size, "cable in RETURN");
		else if (modLink_[k].driving && modLink_[k].bus != b)
			std::snprintf(out, size, "%s on bus %c", w, 'A' + modLink_[k].bus);
		else if (f.inCabled[0] || f.inCabled[1])
			std::snprintf(out, size, "%s IN cabled", w);
		else
			std::snprintf(out, size, "%s linked", w);
		return true;
	}
	// (2026-11-22, console) The last frame each channel's own elements (tracks,
	// layers, voices: Instrument::shareSends) sent to each bus: Volume's "+".
	int64_t elSendAt_[kChannels][kBuses] = {};
	// (2026-11-22, console) The menu's TYPE of a bus (-1 = none asked), and the
	// TYPE of each bus for the menu to show.
	std::atomic<int> busTypeAsk_[kBuses] = {{-1}, {-1}, {-1}, {-1}};
	std::atomic<int> busTypeShown_[kBuses] = {{1}, {11}, {17}, {4}};
	void takeBusTypeAsks() {
		for (int b = 0; b < kBuses; b++) {
			core::sfx::BusRef ref = bus_.ref(b);
			int t = busTypeAsk_[b].exchange(-1);
			if (t >= 0 && t != core::sfx::busType(ref)) {
#ifdef PUSHRACK_APP
				reportPage(PS_BUS_TYPE, b, 0, core::sfx::busType(ref), t, mixPress());
#endif
				keepMix("bus %c type", 'A' + b);
				core::sfx::setBusType(ref, core::sfx::clampBusType(t));
				say("BUS %c: %s   (its settings: Volume > Device > BUSES)", 'A' + b, core::sfx::kBusTypeList[core::sfx::busType(ref)].name);
			}
			busTypeShown_[b].store(core::sfx::busType(ref));
		}
	}
	bool elementsSend(int c, int b) const {
		if (c < 0 || c >= kChannels || b < 0 || b >= kBuses)
			return false;
		int64_t at = elSendAt_[c][b];
		return at > 0 && rackFrame_ - at >= 0 && rackFrame_ - at < static_cast<int64_t>(1.5f / std::max(1e-6f, sampleTime_));
	}
	core::dyn::Glue masterGlue_;
	ins25::Xone masterXone_;  // (lot 2412) the master's DJ filter (Volume > Device > MASTER 4/4)
	core::dyn::Sat masterSat_[2];
	float masterSatG_ = 0.f;
	core::InsertFade insertFade_;
	core::Beside past_;     // (lot 9, orage2) what goes past ORAGE (core/MasterInsert.hpp)
	ins25::Xone pastXone_;  // XONE on that part
	float sfxSr_ = 0.f;
	std::atomic<bool> sfxRunning_[kBuses] = {{false}, {false}, {false}, {false}};  // for the display
	// (2026-11-12, final) The side-chain bus Core works out (Volume > DUCK 4/4
	// SC BUS, core::ScConductor), the dips of Return A / B under it, the
	// ceiling of the master (DRIVE 4/4 MASTER+, ECORCE's limiter), the low cut
	// before the shared reverb, the sends of the elements through their strip.
	core::ScConductor scCond_;
	core::dyn::Duck retDuck_[kBuses];
	core::CeilingSwitch ceiling_;  // (v10) the limiter, crossfaded in and out (core/CeilingSwitch.hpp)
	core::RackMakeup rackMakeup_;  // (FIX2) the rack's level without ECORCE
	core::sfx::ReverbLowCut revLowCut_;
	core::sfx::ReverbLowCut echoLowCut_;  // (2026-11-13, ultime) MASTER+ EC LOCUT: the same before Send B
	clairiere::SendShaper sendShape_[kChannels][kBuses];
	float shaperSr_ = 0.f;
	std::atomic<uint8_t> duckFlags_[kChannels] = {};  // bit 0: the kick ducks itself, bit 1: ducked twice (+M)
	std::atomic<uint8_t> scState_{0};                 // core::ScConductor::State, for the display
	// (2026-11-12) An insert on each channel (core::Insert, as in the machines:
	// PRE before the strip, POST after it; none = the channel as before).
	std::unique_ptr<core::Insert> chIns_[kChannels];
	core::group::GroupBank group_;  // (corr console, A16) the group buses A-C (core/GroupBus.hpp): the VCA groups' members
	core::group::GroupScenes groupScenes_;  // (corr console, A16) their COMP and inserts in the rack scenes
	int grpShown_ = 0;  // (corr console, A16) the group of MIX 3/3 GROUP (0..2)
	int grpIns_ = -1;   // (corr console, A16) the INSERT pages show group grpIns_ (-1 = the channel's)
	// (2026-12-09, lot 0812H entree) The channels with a cable in from outside the
	// house (a guitar, a mic through Rack's Audio module: not a machine's outputs):
	// IN GAIN (saved, "inGainDb"), the peak, the clip light, the tuner
	// (core/InputStrip.hpp). Shift + Add Effect on Volume = the INPUT view.
	std::atomic<bool> chExt_[kChannels];
	std::atomic<float> inGainDb_[kInChannels];
	std::atomic<float> inGainLin_[kInChannels];  // what the audio thread glides to
	float inGainNow_[kInChannels] = {};           // (audio) the gain now, 10 ms behind
	inputstrip::Peak inPeak_[kInChannels];        // (audio)
	float inPeakSr_ = 0.f, inGainCoef_ = 0.002f;  // (audio)
	std::atomic<float> inPeakShown_[kInChannels];
	std::atomic<uint32_t> inClips_[kInChannels];  // samples at the ceiling, counted
	uint32_t inClipSeen_[kInChannels] = {};       // (UI)
	double inClipUntil_[kInChannels] = {};        // (UI) CLIP shown until then
	std::atomic<int> tunerCh_{-1};                // the channel the tuner's ring hears (-1: none, nothing written)
	std::atomic<float> tunerRate_{24000.f};       // the ring's rate (half the engine's)
	inputstrip::Ring tunerRing_;
	bool inView_ = false;                         // (UI) the INPUT view of mixSel_
	voicefx::Fx voiceFx_;                         // (lot 1212 jointures) Repeat held on Volume
	housefx::TempoClock voiceClock_;              // (corr console, A8) Core's position for STUT's grid
	vca::Groups vca_;                             // (lot 1212 jointures) VCA GROUPS (saved: "vcaGroups")
	bool voiceHeld_ = false;
	livefx::Fx liveFx_;                           // (lot1512 effets) THROW / BREAK / RISE / RISER of a channel
	housefx::TempoClock liveClock_;               // (lot1512 effets) Core's position for their grid
	int liveUpper_ = -1;                          // (lot1512 effets) the upper button held (its slot), any page
	bool liveSceneUsed_[8] = {};                  // (lot1512 effets) a scene button taken for LIVE FX (its release too)
	bool newTaken_ = false;                       // (lot1512 effets) New taken for a machine's DICE (its release too)
	// (lot 1212 jointures) REF: the view (Volume), the reference, its spectrum.
	reftrack::Track ref_;
	reftrack::Spectrum refSpec_;
	ecorce::Loudness refRackMeter_;               // the audio thread's (the view open)
	std::atomic<bool> refView_{false}, refB_{false};
	std::atomic<float> refGain_{1.f}, refRackLufs_{ecorce::kNoLoudness};
	float refMix_ = 0.f, refRate_ = 0.f;          // the audio thread's
	std::vector<std::string> refFiles_;           // (UI) the WAVs of PushRack/ref
	std::string refPath_;                         // (UI) saved
	int refAt_ = -1, refTurnAcc_ = 0;
	float refTrimDb_ = 0.f;
	bool refMatch_ = true, refPending_ = false;
	double refLastNow_ = 0.0;
	inputstrip::Reading tunerRead_;
	double tunerNext_ = 0.0;
	float tunerBuf_[2048] = {}, tunerWork_[1024] = {};

	// --- LIVE (2026-11-05, core/LiveCore.hpp) -------------------------------------
	// CONCERT MODE (the menu, saved; on in a new patch and in a patch of
	// before): Play / Stop stop the music only held half a second or with
	// Shift, and a double touch of an encoder resets nothing while the clock
	// runs (core::Transport::concert, read by core/PlayWrite.hpp).
	bool concert_ = true;
	livecore::TransportGuard guard_;
	// Every level and mute of Core's channels moves in 5 ms; GLIDE (Volume >
	// MIX, encoder 8, saved) makes a level pad or a mute a fade.
	livecore::GainRamp ramp_[kChannels];
	core::mutehold::Hold muteHold_[kChannels];  // (corr console, A1) the musical mute of each channel
	double mutePressAt_[livecore::kMixChannels] = {};  // (corr console, A1) the dry cut: the last press of each channel
	double xlTrackPressAt_[8] = {};  // (corr2 console, A2) the XL's TRACKS: the last press of each
	uint32_t notesPreArm_ = 0;       // (corr2 console, A1) channels whose notesOff Core armed before the line
	uint32_t notesOpen_ = 0;         // (lot6) muted channels (GLIDE on) whose notes Core gave back before the line
	uint32_t soloOut_ = 0;           // (29/12) channels a solo left out at the last sample
	uint32_t takenWas_ = 0;          // (lot1512 resample, nuit) channels whose machine a MUTED TAKE held at the last sample
	/// (lot6) What the line just ahead does to the mutes (core/MuteHold.hpp landing): a hand's that
	/// wait for MUTE QUANT, a scene's that lands on its bar with its own. `secs`: before that line.
	struct MuteAhead {
		uint32_t shuts = 0, opens = 0;
		uint64_t cutShuts = 0, cutOpens = 0;  // (voies) the machines cut alone, a bit a place
		float secs = 1e9f;
	};
	/// (voies, 28/12) A machine on a channel it shares: its own mute, before the strip,
	/// musical, faded or dry as a channel's. Audio thread.
	struct Part {
		uint32_t ref = 0;
		core::mutehold::Hold hold;
		livecore::GainRamp ramp;
		float gain = 1.f;
		bool off = false;    // its own mute holds its notesOff
		bool early = false;  // ... armed just before the line
		bool taken = false;  // a MUTED TAKE held it at the last sample
		int64_t brokeAt = 0;
		double sayAt = 0.0;
	};
	Part part_[kChannels][chorder::kShare];
	uint32_t aloneRef_[kChannels] = {};  // the machine alone on each channel at the last sample
	int8_t alonePart_[kChannels] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};  // alone again: its gain on its way up
	uint64_t cutAsk_ = 0, cutTo_ = 0;    // the cuts that wait for MUTE QUANT's line, their value
	uint64_t songCut_ = 0;               // SENTIER's section: the bass out of a channel it shares
	uint64_t cutsNow() const {
		uint64_t c = 0;
		for (int b = 0; b < kChannels * chorder::kShare; b++)
			if (cutOf(b / chorder::kShare, b % chorder::kShare).value > 0.5f)
				c |= uint64_t(1) << b;
		return c;
	}
	/// What scene `n` keeps for channel `c`: its mute; one machine alone there, that machine's own cut too.
	bool sceneMute(const session::SceneMap& m, int n, int c) const {
		return (m.mutes[n] >> c & 1u)
		    || (!chHeard_[c].load(std::memory_order_relaxed) && (m.cuts[n] >> (c * chorder::kShare + (chFront_[c].load(std::memory_order_relaxed) & 3)) & 1u));
	}
	/// The cut of place `k` of channel `c`, now (GLIDE: a fade).
	void setCut(int c, int k, bool on, bool hand = true) {
#ifdef PUSHRACK_APP
		if (hand) reportMix(cutP(c, k), on ? 1.f : 0.f, mixPress());
#endif
		cutOf(c, k).setValue(on ? 1.f : 0.f);
		if (glide_ > 0)
			part_[c][k].ramp.glide(static_cast<float>(livecore::glideSeconds(glide_, params[BPM_PARAM].getValue())));
	}
#ifdef PUSHRACK_APP
	appcore::MixAhead mixAhead_;
	void landReplay() {
		const auto& a = mixAhead_;
		if (a.tick < 0 || (running_ && transport_.tick.load() < a.tick)) return;
		for (int c = 0; running_ && c < kChannels; ++c) {
			if (a.mute >> c & 1u) setMix(livecore::coreIndex(c), false, a.muteOn >> c & 1u, false);
			if (a.solo >> c & 1u) setMix(livecore::coreIndex(c), true, a.soloOn >> c & 1u, false);
			for (int k = 0; k < chorder::kShare; ++k) {
				const int bit = c * chorder::kShare + k;
				if (a.cuts >> bit & 1u) setCut(c, k, a.cutsOn >> bit & 1u, false);
			}
		}
		mixAhead_ = {};
	}
#endif
	MuteAhead mutesAhead() const {
		MuteAhead a;
		const int64_t tick = transport_.tick.load(std::memory_order_relaxed), t = tick - meterOrigin();
		if (!running_ || !isPrimary() || t < 0)
			return a;
		constexpr int64_t kNear = 8;  // ticks: more than aheadSeconds() at any tempo
		const int64_t step = volume::quantTicks(muteQuant_, core::meter::ticksPerBar(), core::kPPQN);
		int64_t mix = step > 0 ? step - t % step : kNear + 1, land = kNear + 1;
		const int64_t bar = core::meter::nextBar(tick) - tick;
		int64_t replay = kNear + 1;
#ifdef PUSHRACK_APP
		if (mixAhead_.tick > tick) replay = mixAhead_.tick - tick;
#endif
		if (mix > kNear && bar > kNear && replay > kNear)
			return a;
		if (mix <= kNear && !pendingMix_.any() && !cutAsk_)
			mix = kNear + 1;
		const int scene = sceneMutesOn_ ? chainRun_.waiting() : -1;
		const session::SceneMap& m = session::sharedMap();
		if (bar <= kNear && session::validScene(scene) && m.hasMutes(scene) && core::meter::barIndex(tick) + 1 >= chainRun_.pendingBar)
			land = bar;
		const int64_t left = std::min({mix, land, replay});
		if (left > kNear)
			return a;
		bool mu[kChannels], so[kChannels];
		int8_t pm[kChannels], ps[kChannels];
		for (int c = 0; c < kChannels; c++) {
			mu[c] = params[muteP(c)].value > 0.5f;
			so[c] = params[soloP(c)].value > 0.5f;
			pm[c] = mix == left ? pendingMix_.mute[livecore::coreIndex(c)] : static_cast<int8_t>(-1);
			ps[c] = mix == left ? pendingMix_.solo[livecore::coreIndex(c)] : static_cast<int8_t>(-1);
			if (land == left) {  // the scene's win (applySceneMutes)
				pm[c] = sceneMute(m, scene, c) ? 1 : 0;
				ps[c] = static_cast<int8_t>((m.solos[scene] >> c) & 1u);
			}
#ifdef PUSHRACK_APP
			if (replay == left) {
				if (mixAhead_.mute >> c & 1u) pm[c] = mixAhead_.muteOn >> c & 1u;
				if (mixAhead_.solo >> c & 1u) ps[c] = mixAhead_.soloOn >> c & 1u;
			}
#endif
		}
		core::mutehold::landing(kChannels, mu, so, pm, ps, a.shuts, a.opens);
		if (const uint64_t shared = sharedPlaces()) {  // (voies) the same for the machines cut alone
			const uint64_t now = cutsNow();
			uint64_t after = mix == left ? (now & ~cutAsk_) | (cutTo_ & cutAsk_) : now;
			if (land == left)
				after = m.cuts[scene];
#ifdef PUSHRACK_APP
			if (replay == left) after = (after & ~mixAhead_.cuts) | mixAhead_.cutsOn;
#endif
			a.cutShuts = after & ~now & shared;
			a.cutOpens = now & ~after & shared;
		}
		a.secs = static_cast<float>((static_cast<double>(tick + left) - beat_ * core::kPPQN) * tickSeconds());
		return a;
	}
	/// (voies) The places of the channels where several machines are, a bit each.
	uint64_t sharedPlaces() const {
		uint64_t p = 0;
		for (int c = 0; c < kChannels; c++)
			p |= static_cast<uint64_t>(chHeard_[c].load(std::memory_order_relaxed)) << (c * chorder::kShare);
		return p;
	}
	double tickSeconds() const { return 60.0 / (static_cast<double>(core::kPPQN) * std::max(20.f, params[BPM_PARAM].value)); }
	/// (lot6) How long before the line channel `i` changes (core/MuteHold.hpp aheadSeconds).
	float muteAheadSeconds(int i, const Instrument* src) const {
		const bool human = src && src->feelUsed.load(std::memory_order_relaxed) && src->feelSet.amount() > 0.f;
		return core::mutehold::aheadSeconds(src && src->notesOffHonored(), static_cast<float>(tickSeconds()), human, groove::Set::unpack(chGroove_[i]).nudge);
	}
	float muteFade_ = core::mutehold::kFadeDefault;  // (corr2 console, A3) "muteFade": K_FADE's seconds
	// (corr2 console, A10, U11) Each channel's sends: PRE (before its fader, after its
	// mute) and muted, a bit per bus ("sendPre", "sendMute"; absent = POST, open: to
	// the bit). The mute of a send moves in 5 ms (sendG_).
	uint8_t sendPre_[kChannels] = {}, sendMute_[kChannels] = {};
	float sendG_[kChannels][4] = {{1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f},
	                              {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f},
	                              {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f},
	                              {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}};
	livecore::GainRamp preRamp_[kChannels];  // the mute alone (no fader), for a PRE send
	/// (corr2 console, A10) Mute held + a finger on a send's encoder (SENDS pages) =
	/// that send muted / back (Shift: the page's second bus); Solo held + a finger =
	/// PRE / POST. Bus `b` of channel `ch`.
	void sendFlag(int ch, int b, bool pre) {
		if (ch < 0 || ch >= kChannels || b < 0 || b >= kBuses)
			return;
		uint8_t& f = pre ? sendPre_[ch] : sendMute_[ch];
		f = static_cast<uint8_t>(f ^ (1u << b));
		const bool on = f >> b & 1u;
		if (pre && on && !(sendPre_[ch] & ~(1u << b))) {  // the first PRE: its ramp where the mute is
			const bool shut = params[muteP(ch)].getValue() > 0.5f;
			preRamp_[ch].now = preRamp_[ch].target = shut ? 0.f : 1.f;
		}
		char who[24];
		chWho(ch, who, sizeof(who));
		if (pre)
			say("%s send %c %s", who, 'A' + b, on ? "PRE (before fader)" : "POST");
		else
			say("%s send %c %s", who, 'A' + b, on ? "MUTED" : "back");
	}
	int glide_ = 0;
	int glideTurn_ = 0;
	float sampleTime_ = 1.f / 48000.f;
	// Mute / Solo asked while the clock runs: on the next bar (Shift = now).
	livecore::PendingMix pendingMix_;
	// Scales: the key on the bar, the eight key memories (saved), its Undo.
	livecore::KeyBook keys_;
	scalepages::ScalePage scalePage_;  // (GAMMES) the eight scales on the top row
	std::atomic<bool> quantChord_{false};  // (lot 0812H, modules) QUANT OUT on the chord that sounds (off: the scale)
	std::atomic<bool> quantMix_{false};    // (lot1512 liste) with quantChord_: the chord on the beats, the scale between
	chordquant::MixHold quantHold_[16];    // (lot1512 liste) each channel's way, taken where its note starts
	double scaleNamesUntil_ = 0.0;     // their names on line 4 (after Left / Right)
	int keyHeld_ = -1;  // the scene button held on Scales
	double keyHeldAt_ = 0.0;
	bool keyStored_ = false;
	// The rack FILL: Accent held on the Session page or the console.
	bool fillHeld_ = false;
	// The rack scene launched last (Session, the console, a chain, a
	// transition): dim green when the rack drifted from it; its name and bars.
	int rackScene_ = -1;
	// The NAME page of a rack scene (a scene held + User on the Session page).
	core::NamePage sceneName_;
	int sceneNameOf_ = -1;
	// Duplicate held on the Session page: a second scene pasted the first.
	bool pasted_ = false;
	// The common stop (Shift + Mute + a machine's button): what it played.
	struct StopMemo {
		int64_t id = -1;
		int pattern = -1;
	};
	StopMemo stopMemo_[core::kSlots];
	// The master, seen: its peak after ORAGE / ECORCE, a clip blinks Master.
	core::Meter masterMeter_;
	double clipUntil_ = 0.0;
	int masterChain_ = 0;  // (lot 0812) the master's chain, for Master touched: 0 makeup, 1 ECORCE masters, 2 ECORCE on BYPASS

	// --- (2026-11-05) wave 3: SCENES ---------------------------------------------------
	// A rack scene's KEY & TEMPO (core/SceneMood.hpp): its page (a scene held +
	// Scales on Session), the tempo ramp of the scene that landed, the landings
	// of session::ChainRunner already seen. Edits from the menu come here (UI
	// thread -> audio thread) to be kept in the scenes' Undo.
	scenemood::MoodPage moodPage_;
	corejeu::CoreJeu jeu_;  // (2026-11-17, SONS3 jeu) TUNING and HUMAN: the Scales page, the scenes, the patch
	scenemood::TempoRamp tempoRamp_;
	uint32_t moodSeen_ = 0;
	struct MoodAsk {
		int scene = -1;
		scenemood::SceneMood m;
	};
	SpscQueue<MoodAsk, 16> moodAsks_;
#ifdef PUSHRACK_APP
	/// (app) What the page of SESSION asks of a rack scene, and of the sets (its panel, UI thread).
	struct SceneAsk {
		enum Op : uint8_t { COPY, SAME_ROW, EMPTY, SET_GO, TELL };
		uint8_t op = COPY;
		int a = 0, b = 0;  // COPY: from, to; else the scene, or the set
		appcore::SceneTell tell = appcore::TELL_LAUNCH;  // TELL
		float v = 0.f;
		int64_t key = -1;
		char text[12] = {};
	};
	SpscQueue<SceneAsk, 64> sceneAsks_;
	/// What the page reads (appcore::rackNow): the scene that plays, the one that waits, the crossfader.
	std::atomic<int> appPlays_{-1}, appWaits_{-1}, appFadeTo_{-1};
	std::atomic<float> appFade_{0.f};
	bool appFading_ = false;
	/// One entry of Undo a gesture of the page: the same setting of the same scene, less than a second ago.
	int tellGesture_ = -1;
	unsigned tellSerial_ = 0;
	double tellAt_ = 0.0;
	void keepTold(const char* fmt, int scene, int gesture) {
		const bool same = gesture == tellGesture_ && tellSerial_ == mapUndo_.serial && now_ - tellAt_ <= 1.0;
		if (!same)
			keepMap(fmt, scene);
		tellGesture_ = gesture;
		tellSerial_ = mapUndo_.serial;
		tellAt_ = now_;
	}
	int sessionColumn(int64_t key) const {
		for (int i = 0; key >= 0 && i < session_.count; i++)
			if (session_.columns[i].key == key)
				return i;
		return -1;
	}
	void sceneTold(const SceneAsk& q) {
		using namespace appcore;
		session::SceneMap& m = session::sharedMap();
		fillSession();
		const int n = q.a, i = sessionColumn(q.key), gesture = static_cast<int>(q.tell) * 64 + (n & 31);
		const bool scene = session::validScene(n);
		core::PatternLink* l = i >= 0 ? session_.columns[i].link : nullptr;
		session::RackChain t;
		switch (q.tell) {  // what is of no scene
			case TELL_PATTERN:
				if (l && q.b < 0)
					l->askStop();
				else if (l && q.b < l->count.load(std::memory_order_relaxed))
					l->ask(q.b);
				return;
			case TELL_STOP:
				for (int k = 0; k < session_.count; k++)
					if (core::PatternLink* c = session_.columns[k].link; c && c->stoppable.load(std::memory_order_relaxed))
						c->askStop(sceneOnBar());
				sessionSay("EVERYBODY STOPS%s", sceneOnBar() && running_ ? " on the next bar" : "");
				return;
			case TELL_COPY:
				if (l && l->copiesFrom.load(std::memory_order_relaxed) && l->askCopyFrom(q.a, q.b))
					sessionSay("%s: a pattern copied", session_.columns[i].name);
				else if (l)
					sessionSay("%s: it copies on its own page", session_.columns[i].name);
				return;
			case TELL_CLEAR:
				if (l && l->copiesFrom.load(std::memory_order_relaxed) && l->askClear(q.a))
					sessionSay("%s: a pattern emptied", session_.columns[i].name);
				else if (l)
					sessionSay("%s: it empties on its own page", session_.columns[i].name);
				return;
			case TELL_PASS:
				if (session::SceneMapData* s = mapUndo_.keepGesture(1002, "bars of a pass"))
					m.save(*s);
				m.setBarsPerPass(q.b);
				return;
			case TELL_ON_BAR: core::Registry::get().sceneOnBar.store(q.b != 0, std::memory_order_relaxed); return;
			case TELL_MUTES_BACK: sceneMutesOn_ = q.b != 0; return;
			case TELL_FX_BACK: sceneFxOn_ = q.b != 0; return;
			case TELL_SOFT: softTakeover_.store(q.b != 0, std::memory_order_relaxed); return;
			case TELL_PAGE: setScenePage(q.b); return;
			case TELL_FADE_END:
				if (appFading_)
					xfadeLetGo();
				appFading_ = false;
				return;
			default: break;
		}
		if (!scene)
			return;
		m.chainTable(t);
		scenemood::SceneMood mood = m.moods[n];
		switch (q.tell) {
			case TELL_LAUNCH:
				rackTouched_.disarm();
				transitionYields();
				session_.launch(n, sceneOnBar());
				chainRun_.launched(n, transport_.tick.load(std::memory_order_relaxed), running_);
				rackScene_ = n;
				return;
			case TELL_KEEP: snapshotScene(n); return;
			case TELL_RELOAD: reloadRackScene(n); return;
			case TELL_DERIVE: deriveScene(n, q.b, static_cast<int>(q.v), false); return;
			case TELL_CELL:
				if (i < 0 || !session::SceneMap::valid(q.b))
					return;
				keepMap("scene %s: who plays", n);
				if (!session_.setCell(i, n, q.b >= 0 && q.b == session_.samePattern(i, n) ? session::kSameRow : q.b))
					sessionSay("SCENE %s: no room left for another machine", session::sceneTag(n));
				return;
			case TELL_NAME:
				keepMap("scene %s name", n);
				m.setName(n, q.text);
				return;
			case TELL_ROLE: {
				char text[12] = "";
				if (q.b >= 0 && q.b < sceneroles::kRoles)
					sceneroles::nameFor(q.b, m.names, session::kScenes, n, text, sizeof(text));
				keepMap("scene %s name", n);
				m.setName(n, text);
				return;
			}
			case TELL_ROOT: mood.root = static_cast<int8_t>(q.v); break;
			case TELL_MOOD: mood.mood = static_cast<int8_t>(q.v); break;
			case TELL_RAMP: mood.ramp = static_cast<uint8_t>(q.v < 0.f ? 0.f : q.v); break;
			case TELL_BPM: mood.bpm = q.v; break;
			case TELL_METER: mood.meter = static_cast<int8_t>(q.v); break;
			case TELL_TEMPO_NOW: mood.bpm = transport_.bpm.load(std::memory_order_relaxed); break;
			case TELL_MUTES:
				if ((q.v > 0.5f) != m.hasMutes(n)) {
					keepMap("scene %s mutes", n);
					uint16_t mu = 0, so = 0;
					mutesNow(mu, so);
					if (q.v > 0.5f)
						m.setMutes(n, mu, so, cutsNow());
					else
						m.dropMutes(n);
				}
				return;
			case TELL_NEXT:
				keepTold("scene %s chain", n, gesture);
				if (q.b >= session::kScenes) {  // "?"
					t.set(n, t.next(n) >= 0 ? t.next(n) : (n + 1) % session::kScenes, t.times(n), core::kChainPassesMax);
					t.link[n].any = true;
				}
				else {
					t.set(n, q.b == n ? -1 : q.b, t.times(n), core::kChainPassesMax);
					t.link[n].any = false;
				}
				m.setChainTable(t);
				return;
			case TELL_TIMES:
				keepTold("scene %s chain times", n, gesture);
				t.set(n, t.next(n), q.b, core::kChainPassesMax);
				m.setChainTable(t);
				return;
			case TELL_ELSE:
			case TELL_CHANCE:
				if (!t.chained(n))
					return;
				keepTold(q.tell == TELL_ELSE ? "scene %s chain B" : "scene %s chain A%%", n, gesture);
				if (q.tell == TELL_CHANCE)
					t.setAlt(n, t.link[n].alt, q.b);
				else {
					const int b = q.b == n ? -1 : q.b;
					t.link[n].any = t.link[n].any && b < 0;  // A / B replaces "?"
					t.setAlt(n, b, b < 0 ? 100 : t.chance(n) >= 100 ? 50 : t.chance(n));
				}
				m.setChainTable(t);
				return;
			case TELL_FADE:
				if (!appFading_) {
					if (xfade_.touching)  // the strip or the XL has it
						return;
					const int playing = chainRun_.playing() >= 0 ? chainRun_.playing() : rackScene_;
					if (!xfade_.active)
						xfadeRack_ = rackScene_;
					xfade_.touch(playing, n);
					appFading_ = true;
				}
				xfade_.sceneB = n;
				xfade_.move(q.v);
				xfadePublish(core::XF_ON);
				return;
			default: return;
		}
		mood.sanitize();
		if (mood == m.moods[n])
			return;
		keepTold("scene %s key & tempo", n, gesture);
		m.moods[n] = mood;
	}
	void sceneDo(const SceneAsk& q) {
		if (q.op == SceneAsk::TELL)
			return sceneTold(q);
		if (q.op == SceneAsk::SET_GO) {
			if (q.a >= 0 && q.a < livesets::kSets && sets_.shelf.read().has[q.a])
				say(sets_.lander.ask(q.a, !running_) ? "%s: asked" : "%s: taken back", setName(q.a));
			return;
		}
		const int n = q.op == SceneAsk::COPY ? q.b : q.a;
		if (!session::validScene(q.a) || !session::validScene(n))
			return;
		fillSession();
		if (q.op == SceneAsk::COPY) {
			if (q.a == n)
				return;
			keepMap("scene %s pasted", n);
			session_.copyScene(q.a, n);
			sessionSay("SCENE %s: a copy of scene %s", session::sceneTag(n), session::sceneTag(q.a));
			sayRefused(n);
			return;
		}
		const bool row = q.op == SceneAsk::SAME_ROW;
		if (row)
			keepMap("scene %s on its row", n);
		else
			keepMap("scene %s emptied", n);
		for (int i = 0; i < session_.count; i++)
			if (session_.columns[i].key >= 0)
				session_.setCell(i, n, row ? session::kSameRow : session::kNothing);
		sessionSay(row ? "SCENE %s: everybody on its own row" : "SCENE %s: nobody plays in it", session::sceneTag(n));
	}
#endif
	// The set to WAV (core/SetRecorder.hpp): Shift + Record on Session, Core's
	// menu. The format is saved ("record"); a menu ask is taken on the audio thread.
	setrec::Recorder recorder_;
	std::atomic<int> recFormat_{setrec::F_PCM24};
	std::atomic<bool> recAsk_{false};
	bool recSaid_ = false;
	int recError_ = 0;
	// (2026-11-19, FIX5) STEMS: with the menu's "Record stems too" (saved in
	// "record"), the set to WAV also writes one file per channel that has a
	// machine (after its fader and pan) and one of the returns of the sends.
	std::atomic<bool> recStems_{false};
	int stemCh_[setrec::kMaxStems] = {};    // the channel of each stem, -1 = the returns
	float chStem_[kChannels][2] = {};       // this sample, after the fader (0 when silent)
	float stemFrame_[2 * setrec::kMaxStems] = {};
	// (lot 1212 jointures, ANALYSE_1212 chaine M1 / M2) The recorder on bar
	// lines (core/SongRec.hpp): SENTIER's REC SONG, the SETS page's BOUNCE
	// (FREE = as before; saved in "record").
	songrec::Gate recGate_;
	int bounce_ = 0;
	bool recSongMode_ = false;
	bool recStopClock_ = false;
	uint32_t recAskSeen_ = core::SongLink::get().recAsk.load(std::memory_order_relaxed);
	skipback::SkipBack skipBack_;  // (lot 1212 jointures) off: nothing allocated (saved in "record")
	uint32_t skipWrittenSeen_ = 0;
	// --- (v3-live, 2026-11-23) THE LIVE: SETS and SYNC -----------------------------------
	// SETS (core/LiveSets.hpp, core/LiveSetsRack.hpp): User on the Session page =
	// the SETS page; a pad = a whole rack called back on QUANT; the files and
	// Rack's engine are the UI thread's (sets_.service()).
	livesets::RackSets sets_;
	bool setsView_ = false;
	int setsRow_ = -1;              // the row of sets whose names line 2 shows (-1: the current set's)
	uint32_t setsSaidSeen_ = 0;
	core::NamePage setName_;        // Select + a set: its NAME
	int setNameOf_ = -1;
	// (lot 0812C live, ANALYSE_0712 D4) The live of a whole hour, on the SETS page:
	//   lowest row of pads, 1-5  SONG RAMP: a set recalled (SYNC OFF, the clock
	//                            running) glides from the tempo that plays to
	//                            its own over 4 / 8 / 16 / 32 bars instead of
	//                            jumping; SENTIER's change of song the same
	//   lowest row, pad 8        LAUNCH ON RELEASE: a scene button held for the
	//                            menu leaves only at its release, when nothing
	//                            was chosen (a tap as before)
	//   the row above the pads   HOLD ON SET: that column's machine plays on
	//                            through a recall (the bridge), lit = held
	static constexpr int kSongRampCount = 5;
	static int songRampBars(int i) {
		static const int kBars[kSongRampCount] = {0, 4, 8, 16, 32};
		return kBars[i < 0 ? 0 : (i >= kSongRampCount ? kSongRampCount - 1 : i)];
	}
	int songRamp_ = 0;                // index of songRampBars(): at once (as before) for a new Core
	// (corr genres, E32 / T41) SENTIER's next song (and a genre's tempo) over 8
	// bars on a new Core, the sets at once (songRamp_): index of songRampBars()
	// for the glides, 0 = songRamp_'s (a patch of before: key "songRampSong"
	// absent). A SONG RAMP pad of SETS sets both (the hand chose).
	int songRampSong_ = 2;
	int glideRampBars() const { return songRampBars(songRampSong_ > 0 ? songRampSong_ : songRamp_); }
	bool launchOnRelease_ = false;    // off for a new Core: a scene leaves at its touch, as before
	int releaseScene_ = -1;           // the scene held whose launch waits for its release
	bool panic_ = false;              // (lot 0812C live) PANIC: Core's output silent until Play
	float panicGain_ = 1.f;
	bool panicTell_ = false;          // (lot 0812F finitions) the machines not told yet (Transport::panicCount)
	double panicHoldFrom_ = -1.0;     // Delete + Stop pressed then (the second it is held)
	uint32_t hushSeen_ = core::Registry::get().transport.hushAsk.load(std::memory_order_relaxed);  // (lot36) PANIC of the window
	bool hush_ = false, hushTell_ = false;  // its output on its way to silence; the machines not told yet
	float hushLeft_ = 0.f;                  // the silence still to come, seconds
	std::atomic<int> setNameAsk_{-1};  // the name confirmed, for the UI thread (slot)
	char setNameText_[livesets::kNameLen + 1] = {};
	// SYNC (core/MidiSync.hpp): MIDI clock out (LEAD) or in (FOLLOW), its own
	// two ports (Core's menu > SYNC), saved in "sync"; never in a set.
	midi::InputQueue syncIn_;
	midi::Output syncOut_;
	// (lot 0612) The LAUNCH CONTROL XL (core/LaunchXl.hpp): its own two ports,
	// found by name on the UI thread (Core's menu > Launch Control XL), saved
	// in "launchXl"; never in a set. Its MIDI is read on the audio thread like
	// SYNC's; its LEDs are worked out there and sent by the UI thread.
	midi::InputQueue xlIn_;
	midi::Output xlOut_;
	std::atomic<bool> xlAuto_{true};
	midi::Message xlMsg_;
	float xlHw_[4][lcxl::kCols];            // where each control was (-1: not known)
	bool xlRecArm_ = false;                 // Record Arm held: a mute / solo now
	bool xlScenes_ = false;                 // (lot 0812C live) side Solo held out of LEARN: the bottom row = rack scenes
	std::atomic<bool> xlLetGo_{false};  // (corr 2212) the XL went away: the audio thread lets go what it held
	bool xlFillHeld_ = false;               // (corr2 surface, S17) MACROS: bottom button 1 holds the rack FILL
	xlmode::FaderXfade xlXfade_;            // (corr2 surface, S17) MACROS: fader 8 = the rack crossfader
	bool xlTplHeard_ = false;               // the XL said its template (sysex)
	std::atomic<int> xlTemplate_{lcxl::kDefaultTemplate};
	std::atomic<uint8_t> xlLed_[lcxl::kLeds];
	// (lot 0612, lcxl2) PLAY (the default): the three knobs of a column play the
	// machine of its channel (core/XlPlay.hpp); MIX (Device): sends and pan.
	std::atomic<bool> xlMix_{false};
	lcxl::Catch xlPlay_[kChannels + 1][xlplay::kKnobs];  // + ORAGE on no channel (last)
	core::Registry::Ref xlPlayRef_[kChannels + 1] = {};   // the machine they were for
	uint32_t xlAdopted_[kChannels + 1][xlplay::kKnobs] = {};
	std::atomic<core::Registry::Ref> xlOrageRef_{0};      // ORAGE in the rack on no channel (UI thread)
	// UI thread
	lcxl::Leds xlSent_ = {};
	bool xlSentValid_ = false;
	int xlSentTpl_ = -1, xlOutSeen_ = -1;
	float xlScan_ = 2.f;                    // the first scan is at once
	// (lot 0612, xlultime) THE MODES (core/XlModes.hpp): a template of the XL = a
	// mode of its knobs, Device = the second plane (held, or tapped: latched,
	// xlMix_ = "mix"), side Mute = LEARN (any control on any control of a
	// machine), Send Select = the sends C/D in MIX, the mode elsewhere.
	int8_t xlModeOver_[xlmode::kTemplates];  // -1 = the template's own mode (saved "modes")
	std::atomic<int> xlPair_{0};             // MIX: sends A/B (0) or C/D (1) (saved "pair")
	bool xlDevHeld_ = false, xlDevUsed_ = false;
	bool xlLearn_ = false;                   // LEARN (side Mute), audio thread
	int xlLearnCtl_ = -1;                    // the XL's control LEARN gives
	// (corrmod) LEARN the other way round: a Push encoder turned first waits for the XL's control.
	core::MacroLearnTurn xlLearnTurn_;
	bool xlLearnWaits_ = false;
	int xlLearnGiven_ = -1;                  // the control that took it (it still moves)
	bool xlErase_ = false;                   // side Solo held in LEARN: a control moved = its LEARN cleared
	int xlSaidCtl_ = -1;                     // the control the display named last
	xlmode::Assigns xlAssign_;               // saved "assign"
	std::atomic<bool> xlClearAsk_{false};    // the menu: every LEARN cleared (audio thread does it)
	std::atomic<int> xlModeShown_{0};        // for the menu
#ifdef PUSHRACK_APP
	// (app) What the XL's page of the application asks: done by the audio thread.
	struct XlAsk {
		enum Op : uint8_t { MODE, PLANE, PAIR, BANK, LEARN, PICK, FORGET, TAKE, M_LEARN, M_VALUE, A_SCENE, A_MACRO, A_PLAYS, STRIP, INSERT, BUS };
		uint8_t op = MODE;
		int a = 0;
		float v = 0.f;
		core::MacroLearnTurn turn;
		uint64_t gesture = 0;
	};
	SpscQueue<XlAsk, 64> xlAsks_;
	/// (app) A channel as its page copies it: its strip, its insert, its groove, its pan and its sends. Not its level, its
	/// mutes, who is on it. `ch` -1 = none.
	struct ChannelSet {
		int ch = -1;
		clairiere::Settings strip;
		core::InsertState ins;
		uint32_t groove = 0;
		float pan = 0.f, send[kBuses] = {};
	};
	SpscQueue<ChannelSet, 8> channelAsks_;
	ChannelSet channelTook_;  // audio thread: made once, an insert is long to clear
	// (app) The console as its page reads it: the audio thread copies it there while the page is open, never waiting
	// for the window. `pageMixBusy_`: one of the two is at it.
	clairiere::Mix pageMix_;
	std::atomic<bool> pageMixBusy_{false};
	std::atomic<int> pageMixWanted_{0};  // the copies still to make
	bool pageMixThere_ = false;          // under pageMixBusy_
	/// Audio thread, every 512 samples.
	void pageMixLook() {
		if (pageMixWanted_.load(std::memory_order_relaxed) <= 0 || pageMixBusy_.exchange(true, std::memory_order_acquire))
			return;
		readMix(pageMix_);
		pageMixThere_ = true;
		pageMixWanted_.fetch_sub(1, std::memory_order_relaxed);
		pageMixBusy_.store(false, std::memory_order_release);
	}
	/// UI thread: the page polls again. Keep the last complete copy across idle periods.
	bool pageMixTo(clairiere::Mix& m) {
		pageMixWanted_.store(200, std::memory_order_relaxed);
		if (pageMixBusy_.exchange(true, std::memory_order_acquire))
			return false;
		const bool there = pageMixThere_;
		if (there)
			m = pageMix_;
		pageMixBusy_.store(false, std::memory_order_release);
		return there;
	}
	/// UI thread.
	bool channelRead(int c, ChannelSet& s) {
		static clairiere::Mix m;  // (large)
		if (!pageMixTo(m)) return false;
		s.ch = c;
		s.strip = m.ch[c];
		s.ins = m.ins[c];
		s.groove = m.groove[c];
		s.pan = m.pan[c];
		const float sends[4] = {m.sendA[c], m.sendB[c], m.sendC[c], m.sendD[c]};
		for (int b = 0; b < kBuses; b++)
			s.send[b] = sends[b];
		return true;
	}
	/// UI thread: the audio thread takes it (xlProcess).
	void channelPut(const ChannelSet& s) {
		if (s.ch < 0 || s.ch >= kChannels)
			return;
		channelAsks_.push(s);
		APP->engine->setParamValue(this, panP(s.ch), s.pan);
		for (int b = 0; b < kBuses; b++)
			APP->engine->setParamValue(this, sendP(b, s.ch), s.send[b]);
	}
	void channelTake(const ChannelSet& s) {
		chStrip_[s.ch] = s.strip;
		if (chIns_[s.ch]->s != s.ins)
			chIns_[s.ch]->s = s.ins;
		chGroove_[s.ch] = s.groove;
	}
	std::atomic<float> taken_[kChannels] = {};  // (lot22) MIXER: what COMP and DUCK take now, dB, falling
	std::atomic<float> chMean_[kChannels] = {}, chPeak_[kChannels] = {};  // what leaves its fader: average, peak falling (volts)
	float chSum_[kChannels] = {}, chSquare_[kChannels] = {}, chTop_[kChannels] = {};
	/// Audio thread, every 64 samples.
	void mixerLook() {
		const float slow = 1.f - std::exp(-64.f * sampleTime_ / 0.3f), fall = std::exp(-64.f * sampleTime_ / 0.4f);
		const auto lo = std::memory_order_relaxed;
		for (int i = 0; i < kChannels; i++) {
			chSquare_[i] += slow * (chSum_[i] * (1.f / 128.f) - chSquare_[i]);
			if (chSquare_[i] < 1e-10f)
				chSquare_[i] = 0.f;
			chMean_[i].store(std::sqrt(chSquare_[i]), lo);
			chPeak_[i].store(std::max(chTop_[i], chPeak_[i].load(lo) * fall), lo);
			chSum_[i] = chTop_[i] = 0.f;
			const clairiere::Strip& s = strips_.ch[i];
			float db = chStrip_[i].comp > 0.f ? s.reductionDb : 0.f;
			if (s.duckGain < 0.999f)
				db -= 20.f * std::log10(std::max(s.duckGain, 1e-3f));
			taken_[i].store(std::max({db, taken_[i].load(lo) - 120.f * 64.f * sampleTime_, 0.f}), lo);  // back in 0.2 s from -24 dB
		}
	}
	SpscQueue<XlAsk, 64> arrAsks_;  // (app ARRANGEMENT) the same from its player, on the audio thread
	bool arrPlays_ = false;          // it plays: the scenes are its own
#endif
	enum XlChTarget { XC_LEVEL, XC_SEND0, XC_PAN = XC_SEND0 + 4, XC_WIDTH, XC_FILTER, XC_DRIVE, XC_COMP, XC_EQ0,
		              XC_GSWING = XC_EQ0 + 3, XC_GNUDGE, kXcTargets };  // (lot2012 rack) the GROOVE
	lcxl::Catch xlCh_[kChannels][kXcTargets];  // the pickup of Core's own controls of each channel
	lcxl::Catch xlMacroCatch_[core::kRackMacros], xlLfoCatch_[core::kRackMacros], xlRetCatch_[kBuses];
	// The free cells (core/XlFree.hpp): where each control of the XL goes now.
	lcxl::Catch xlFreeCatch_[xlfree::kCells];
	int64_t xlFreeModule_[xlfree::kCells];
	int32_t xlFreeTarget_[xlfree::kCells];
	uint8_t xlFreeKind_[xlfree::kCells] = {};
	uint32_t xlFreeAddr_[xlfree::kCells] = {};
	uint32_t xlFreeAdopted_[xlfree::kCells] = {};
	std::atomic<int64_t> xlDecksId_{-1};     // a CONFLUENCE of the rack, the same way
	std::atomic<int64_t> xlOrageId_{-1};     // an ORAGE of the rack (UI thread), -1 = none
	// (lot 0712, xl3) WHICH XL (core/XlDevice.hpp): the UI thread asks each port
	// its identity and keeps the one that answers; the audio thread hears the
	// answers and decodes each model its own way (the XL 3 in its DAW mode).
	std::atomic<uint8_t> xlModel_{xldev::M_UNKNOWN};    // how the audio thread decodes (the UI thread says)
	std::atomic<uint32_t> xlIdSeq_{0};                  // identity answers heard (audio thread)
	std::atomic<uint8_t> xlIdModel_{xldev::M_UNKNOWN};
	std::atomic<int> xlIdFamily_{-1};
	std::atomic<uint8_t> xlSniff_{xldev::M_UNKNOWN};    // the model its own sysex showed
	std::atomic<int> xlForce_{xldev::M_UNKNOWN};        // the menu's model, 0 = auto (saved "model")
	std::atomic<int> xlAnnounce_{0};                    // UI > audio: 1 + model = connected, -1 = lost
	std::atomic<int> xlSurface_{0};                     // the XL 3's surface mode it reported
	std::atomic<int> xlBase_{0};                        // the first channel the XL plays (its screen)
	int xlRel_ = 0;                                     // audio: the steps of the endless encoder turned
	// What Core said, for the XL 3's screen (audio > UI; the count is odd while it is written).
	std::atomic<uint32_t> xlScreenSeq_{0};
	std::atomic<char> xlScreenText_[64] = {};
	// (lot 1612, xlecran) With the text: the value of the control turned (its bar),
	// and the Rack param that says it in its own unit (module -1: none, the text's).
	std::atomic<int64_t> xlScreenModule_{-1};
	std::atomic<int> xlScreenParam_{-1};
	std::atomic<float> xlScreenV_{0.f};
	std::atomic<int> xlPlaneShown_{0};  // the plane the knobs play (audio > UI, the screen at rest)
	// UI thread
	xldev::Finder xlFinder_;
	std::string xlUnit_;                    // the unit the menu chose (saved "unit"), "" = the first found
	uint8_t xl3Sent_[lcxl::kLeds] = {};
	bool xl3SentValid_ = false;
	bool xlBusy_ = false;                   // the port did not open (another program has it?)
	uint32_t xlScreenSeen_ = 0;
	int xlStationMode_ = -1, xlStationBase_ = -1, xlStationPlane_ = -1, xlStationPair_ = -1;
	int xlManualIn_ = -2, xlManualOut_ = -2;  // Auto-detect off: the ports asked when they change
	uint32_t xlManualSeq_ = 0;
	std::atomic<int> syncMode_{midisync::OFF};
	midisync::Follow follow_;
	bool followAdopt_ = false;  // (v6, L1) the next pulses take Core's place (no Start came)
	midisync::IdlePulse idlePulse_;
	bool followHas_ = false;        // FOLLOW: pulses heard, the clock is theirs
	bool syncWasRunning_ = false;   // LEAD: Start / Stop sent with Core's
	midisync::Delay syncDelay_;     // (lot 1212 jointures) LEAD's OFFSET (saved: "offsetMs")
	bool straightTicked_ = false;   // a tick of Core this sample (LEAD sends a pulse)
	// SYNC LINK (core/LinkClock.hpp): joined by the UI thread when the mode is
	// LINK; the audio thread reads Link's tempo and bar every 32 samples.
	linkclock::Clock link_;
	std::atomic<int> linkPeers_{0};
	bool linkHas_ = false;          // Link's beat is known (the mode is LINK, Link is on)
	bool linkJoined_ = false;       // the first capture after joining: the session's tempo or ours
	int linkCount_ = 0;
	double linkBeat_ = 0.0, linkTempo_ = 120.0;
	linkclock::Slide linkSlide_;    // (2026-12-01) Core slides to Link's bar, it never jumps
	bool linkArmed_ = false;        // (v6, L5) Play waits for Link's next bar
	bool linkStarting_ = false;
	bool linkPlayingSeen_ = false;  // (v6, L7) the session's Start / Stop as last seen or sent
	float linkBpmSent_ = 0.f;       // the tempo Core and Link last agreed on
	// --- (2026-11-05) wave 3: rack macros, the rack crossfader, the cue ----------------
	// RACK MACROS (core/RackMacro.hpp): Session > Device (rack view) > Device =
	// the RACK MACRO page; their Undo; LEARN; the menu's asks (UI thread);
	// LEARN with the mouse (the widget watches the knob touched).
	core::MacroPage macro_;
	bool macroView_ = false;
	// (2026-11-14, r2) The RACK LFO animating a rack macro: its depth on each
	// (-1..1; saved "r2MacroLfo", absent = 0, no animation: as before). RACK
	// MACRO page, MOD (Add Track) held + the macro's encoder.
	float macroLfo_[core::kRackMacros] = {};
	bool macroLfoWas_[core::kRackMacros] = {};
	bool macroModHeld_ = false;
	int macroLfoCount_ = 0;
	int64_t macroDiceAt_ = -1;            // (lot2012 core2) DICE of the macros waiting for this tick, -1 = none
	uint32_t macroDiceSeed_ = 0x6D2B79F5u;
	// (corr2 flux F4, F5, G31) Core's own routes from the Push: MOD (Add Track)
	// held on Volume (the console of Core) + a top-row pad = the source (as on
	// the machines: 1 LFO 2, 2 LFO 3, 3 ENV, 4 VEL, 5 RND, 6 LINK, 7 RACK LFO,
	// 8 KICK; none = LFO 2), + a turn of a return, a send, a bus setting = its
	// route. MOD tapped (nothing turned) = MOD:ALL of Core, the list of its
	// routes (a turn says one, Delete + turn removes it; MOD again = back).
	bool coreModHeld_ = false, coreModUsed_ = false, coreModList_ = false;
	int coreModSrc_ = core::MSRC_LFO2;
	int coreModFirst_ = 0;
	uint32_t coreModIdleSeen_ = 0;
	core::NamePage macroName_;
	int macroNameOf_ = -1;
	SpscQueue<core::MacroAsk, 32> macroAsks_;
	std::atomic<int> mouseLearn_{-1};
	const void* mouseTouched_ = nullptr;  // UI thread: the knob touched before the learn (never read)
	// The RACK CROSSFADER (core/RackXfade.hpp): Session, Shift + the strip.
	core::XfadeHand xfade_;
	int xfadeRack_ = -1;  // the rack scene when it began: another launch drops it
	// The CUE (core/Cue.hpp): in the Mix (the console's Undo), CUE L/R.
	core::CueSet cue_;
	core::CueMix cueMix_;
	confluence::Strip djSession_, djPast_;  // CONFLUENCE's strip SESSION (core/DeckBus.hpp), and what goes past ORAGE
	bool djOn_ = false;

	// --- clock ------------------------------------------------------------------
	Transport& transport_ = core::Registry::get().transport;
	int64_t frame_ = 0;
	bool bypassed_ = false;  // (corr 2212)
	double now_ = 0.0;
	/// When the last pad was struck. A hard hit makes the pad report a burst of
	/// pressure for a moment: that is the strike, not the hand leaning on it.
	double lastStrike_ = -1.0;
	static constexpr double kStrikeSeconds = 0.12;
	double beat_ = 0.0;   // position in beats
	bool running_ = false;
	int64_t lastTick_ = -1;
	/// (2026-11-12, final) FINE SWING (core/Shared.hpp swungTick): on for a new
	/// Core, off for a patch saved before it existed (key "fineSwing" absent).
	bool fineSwing_ = true;
	int64_t lastStraightTick_ = -1;  // the CLOCK output stays straight
	/// (2026-11-12, final) The rack LFO, a source of the routes of MOD on every
	/// machine (core/RackMod.hpp). Synced to the clock; Core's menu sets it.
	core::ModLfo rackLfo_ = [] { core::ModLfo l; l.sync = true; return l; }();
	/// (2026-11-12, final) The values of the eight rack macros in each rack
	/// scene: kept for the scene left when another is launched, given back
	/// when it comes again (the targets are not written: the machines' scenes
	/// put their controls back, and a turn after takes over softly).
	core::SceneMacros sceneMacros_;
	// (2026-11-13, r1) The common effects (core/CoreFx.hpp): the rack macros
	// that target them, and what each rack scene keeps of them (on for a new
	// Push Core; a patch without "sceneFx": off, as before).
	core::MacroReceiver fxMacroRx_;
	core::corefx::SceneFx sceneFx_;
	bool sceneFxOn_ = true;
	// (2026-11-14, r2 B1) The soft takeover of the rack macros, this Core's own
	// (saved with it): only the primary Core publishes it on core::MacroBus.
	// Before r2 each Core wrote the bus itself (constructor, load), the last one won.
	std::atomic<bool> softTakeover_{true};
	core::corefx::Fx coreFx() {
		core::corefx::Fx fx;
		fx.reverb = &bus_.reverb;
		fx.echo = &bus_.echo;
		fx.channels = kChannels < core::corefx::kChannelsMax ? kChannels : core::corefx::kChannelsMax;
		for (int i = 0; i < fx.channels; i++)
			fx.ins[i] = &chIns_[i]->s;
		for (int b = 0; b < core::sfx::kBusCount; b++)  // (v1 coherence) C and D too: macros and rack scenes
			fx.bus[b] = bus_.ref(b);
		return fx;
	}
	// (corr console, A15) CORE MODULABLE (core/CoreMod.hpp): the routes of SEVE /
	// the macros on the returns, the sends and the bus settings. No route: nothing runs.
	std::unique_ptr<core::coremod::CoreMod> coreMod_{new core::coremod::CoreMod};
	core::ModPages coreAmpPage_;  // (lot1512 sounddesign) Core's followers AMP 1-4 (Volume > Device > RETURNS 3/3)
	float coreModBase(int ref) {
		namespace cm = core::coremod;
		if (ref < cm::REF_SEND)
			return params[retP(ref - cm::REF_RET)].getValue();
		if (ref < cm::REF_BUS) {
			int x = ref - cm::REF_SEND;
			return x / cm::kBuses < kChannels ? params[sendP(x % cm::kBuses, x / cm::kBuses)].getValue() : 0.f;
		}
		core::corefx::Fx fx = coreFx();
		int t = cm::busTargetOfRef(fx, ref);
		return t >= 0 ? core::corefx::read(fx, t) : 0.f;
	}
	/// The bus `b` as it plays this sample: its settings, or a copy of them with
	/// the routes' values (the hand's settings stay as they are, and are saved).
	core::sfx::ReverbSet cmRv_;
	core::sfx::EchoSet cmEc_;
	core::sfx::BusMore cmMore_;
	core::sfx::BusRef busPlayed(int b) {
		core::sfx::BusRef ref = bus_.ref(b);
		namespace cm = core::coremod;
		if (!coreMod_->on || !coreMod_->busOn[b & 3])
			return ref;
		cmRv_ = *ref.rv;
		cmEc_ = *ref.ec;
		cmMore_ = *ref.m;
		core::sfx::BusRef copy{&cmRv_, &cmEc_, &cmMore_};
		core::corefx::Fx fx = coreFx();
		core::corefx::Fx fc = fx;
		fc.bus[b & 3] = copy;
		for (int e = 1; e <= cm::kKnobs; e++) {
			int r = cm::busRef(b, e);
			if (!coreMod_->routed[r])
				continue;
			int t = cm::busTargetOfRef(fx, r);
			if (t >= 0)
				core::corefx::write(fc, t, coreMod_->v[r]);
		}
		return copy;
	}
	/// SEVE LEARN (a SEVE's source armed) or a rack macro that learns: a turn on
	/// `ref` is that source's route (Delete held: removed). True = taken.
	bool coreModLearn(int ref, int delta, bool macroToo) {
		if (ref < 0 || ref >= core::coremod::kRefs)
			return false;
		int seve = core::RackMod::get().seveLearning();
		int src = -1;
		if (coreModHeld_) {  // (corr2 flux F4) MOD held on Volume: the source its pad chose
			src = coreModSrc_;
			coreModUsed_ = true;
		}
		else if (seve >= 0 && seve < core::kSeveSources)
			src = core::seveSource(seve);
		else if (macroToo && macro_.learning >= 0 && macro_.learning < core::kRackMacroValues)
			src = core::MSRC_MACRO1 + macro_.learning;
		if (src < 0 || src >= core::kModSourcesEvery || delta == 0)
			return false;
		float a = coreMod_->learn(ref, src, delta, shift_, deleteHeld_);
		const core::ModTable& t = coreMod_->table;
		const char* nm = t.valid(coreMod_->indexOf[ref]) ? t.t[coreMod_->indexOf[ref]].name : "?";
		if (a < -1.5f)
			say("CORE MOD: 8 routes taken");
		else
			say("%s > %s %+d%%", core::kModSourceNamesEvery[src], nm, static_cast<int>(std::lround(a * 100.f)));
		return true;
	}
	/// (corr2 flux F5, U44) MOD:ALL of Core: its routes, as lines (what it moves, by what).
	int coreModRows(core::ModAllRow* rows, int max) {
		namespace cm = core::coremod;
		int n = 0;
		const core::ModIn& in = coreMod_->in;
		const core::ModTable& t = coreMod_->table;
		for (int r = 0; r < core::kModRoutes && n < max; r++) {
			if (!in.routeActive(r) || !t.valid(in.a.route[r].target))
				continue;
			const int ref = t.t[in.a.route[r].target].ref;
			core::ModAllRow& w = rows[n++];
			char d[24];
			if (ref >= cm::REF_BUS) {
				const int x = ref - cm::REF_BUS;  // "A DECAY": the bus and its setting
				std::snprintf(d, sizeof(d), "%c %s", 'A' + x / cm::kKnobs, coreMod_->idName[x][0] ? coreMod_->idName[x] : "?");
			}
			else if (ref >= cm::REF_SEND) {
				const int x = ref - cm::REF_SEND;  // "S3>A": channel 3's send to bus A
				std::snprintf(d, sizeof(d), "S%d>%c", x / cm::kBuses + 1, 'A' + x % cm::kBuses);
			}
			else
				std::snprintf(d, sizeof(d), "RET %c", 'A' + (ref - cm::REF_RET));
			core::modAllCopy(w.dst, d);
			core::modAllCopy(w.src, core::kModSourceNamesEvery[in.a.route[r].source < core::kModSourcesEvery ? in.a.route[r].source : 0]);
			w.amount = in.a.route[r].amount;
			w.kind = core::MA_ROUTE;
			w.index = static_cast<int16_t>(r);
		}
		return n;
	}
	void coreModListTurn(int enc, int delta) {
		core::ModAllRow rows[core::kModRoutes];
		const int n = coreModRows(rows, core::kModRoutes);
		const int i = enc;  // eight routes at most: one view
		if (delta == 0 || i < 0 || i >= n) {
			if (!n)
				say("MOD:ALL of Core: no route (MOD held + pad + turn makes one)");
			return;
		}
		const core::ModAllRow& w = rows[i];
		if (deleteHeld_) {
			coreMod_->removeRoute(w.index);
			say("CORE MOD: %s < %s removed", w.dst, w.src);
			return;
		}
		say("CORE MOD: %s < %s %+d%%   Delete + turn = remove", w.dst, w.src, static_cast<int>(std::lround(w.amount * 100.f)));
	}
	void renderCoreModList() {
		core::ModAllRow rows[core::kModRoutes];
		const int n = coreModRows(rows, core::kModRoutes);
		for (int l = 0; l < 3; l++)
			surface_.setLine(l, "");
		char t[24];
		core::modAllTitle(t, sizeof(t), n, 0);
		surface_.setBlock(0, 0, "CORE  MOD:ALL");
		surface_.setBlock(0, 1, t + 8);  // the count
		surface_.setBlock(0, 2, "Delete+turn=off");
		surface_.setBlock(0, 3, "MOD = back");
		core::modAllColumns(surface_, rows, n, 0);
	}
	int macroSceneSeen_ = -1;
	dsp::PulseGenerator clockPulse_, resetPulse_;
	dsp::SchmittTrigger clockIn_;
	core::ExtClock ext_;  // the CLOCK input (core/ExtClock.hpp)
	double lastTap_ = -10.0;
	float tapIntervals_[4] = {};
	int tapCount_ = 0;
	float clickEnv_ = 0.f;
	float clickPhase_ = 0.f;
	float clickFreq_ = 1000.f;

	// --- auto labels (written by the UI thread) -------------------------------
	// Channel names: written by the UI thread (back buffer), read by the
	// engine thread (front buffer).
	char chNameBuf_[2][kChannels][9] = {};
	std::atomic<int> chNameFront_{0};
	const char* chName(int ch) const { return chNameBuf_[chNameFront_.load(std::memory_order_acquire)][ch]; }
	std::atomic<uint8_t> chColor_[kChannels];
	std::atomic<bool> chHasSource_[kChannels];
	// What feeds the channel, as one value so that the source and the way its
	// audio comes always change together: a registry handle (never a pointer:
	// the module may be gone by the time the audio thread reads it) << 1, and
	// bit 0 = the channel takes that machine's audio without a cable
	// (core::AudioLink). 0 = nobody.
	std::atomic<uint64_t> chLink_[kChannels];
	// (voies, 28/12) SEVERAL MACHINES ON ONE CHANNEL (core/ChannelOrder.hpp): chHeard_ =
	// the places summed, a bit each, chSeatRef_ = who sits there; chLink_ is then the
	// machine in front (chFront_: its place), the one the XL, the name and the colour
	// show. chHeard_ 0 = one machine at most: chLink_ alone is read, as before.
	std::atomic<uint8_t> chHeard_[kChannels];
	std::atomic<uint8_t> chFront_[kChannels];
	std::atomic<uint32_t> chSeatRef_[kChannels][chorder::kShare];
	std::atomic<int64_t> partAt_[kChannels][chorder::kShare];  // the frame each was heard last
	/// Where a machine is heard: its channel (-1 = none), its place when it shares it (-1 = alone).
	struct Spot {
		int ch = -1, k = -1;
	};
	Spot spotOf(core::Registry::Ref ref) const {
		Spot at;
		for (int i = 0; ref && i < kChannels; i++) {
			const uint8_t heard = chHeard_[i].load(std::memory_order_acquire);
			if (!heard) {
				if (static_cast<core::Registry::Ref>(chLink_[i].load(std::memory_order_relaxed) >> 1) == ref) {
					at.ch = i;
					return at;
				}
				continue;
			}
			for (int k = 0; k < chorder::kShare; k++)
				if ((heard >> k & 1) && chSeatRef_[i][k].load(std::memory_order_relaxed) == ref) {
					at.ch = i;
					at.k = k;
					return at;
				}
		}
		return at;
	}
	Spot spotOf(const Instrument* inst) const { return spotOf(core::Registry::get().refOf(inst)); }
	/// f(machine) for each machine heard on channel `ch`, the one in front alone when there is one.
	template <typename F>
	void eachOn(int ch, F&& f) const {
		const core::Registry& reg = core::Registry::get();
		const uint8_t heard = chHeard_[ch].load(std::memory_order_acquire);
		if (!heard) {
			if (Instrument* inst = reg.resolve(static_cast<core::Registry::Ref>(chLink_[ch].load(std::memory_order_relaxed) >> 1)))
				f(inst);
			return;
		}
		for (int k = 0; k < chorder::kShare; k++)
			if (heard >> k & 1)
				if (Instrument* inst = reg.resolve(chSeatRef_[ch][k].load(std::memory_order_relaxed)))
					f(inst);
	}
	static uint64_t makeLink(const Instrument* inst, bool internal) {
		core::Registry::Ref ref = core::Registry::get().refOf(inst);
		return ref ? (static_cast<uint64_t>(ref) << 1) | (internal ? 1u : 0u) : 0u;
	}
	// What is cabled straight into each track input of the MindMeld console
	// (written by the UI thread, as the channel names above): the registry handle
	// of the instrument, 0 = something else or nothing, and a name for the wall.
	std::atomic<uint32_t> consoleSrc_[console::kMaxTracks];
	char consoleNameBuf_[2][console::kMaxTracks][9] = {};
	std::atomic<int> consoleNameFront_{0};
	const char* consoleName(int t) const { return consoleNameBuf_[consoleNameFront_.load(std::memory_order_acquire)][t]; }

	int renderCountdown_ = 0;

	PushCore() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		for (int i = 0; i < kChannels; i++) {
			configParam(levelP(i), 0.f, 1.f, 0.875f, string::f("Ch %d level", i + 1));
			configParam(panP(i), -1.f, 1.f, 0.f, string::f("Ch %d pan", i + 1));
			for (int b = 0; b < kBuses; b++)
				configParam(sendP(b, i), 0.f, 1.f, 0.f, string::f("Ch %d send %c", i + 1, 'A' + b));
			configSwitch(muteP(i), 0.f, 1.f, 0.f, string::f("Ch %d mute", i + 1), {"Off", "On"});
			configSwitch(soloP(i), 0.f, 1.f, 0.f, string::f("Ch %d solo", i + 1), {"Off", "On"});
			for (int k = 0; k < chorder::kShare; k++) {
#ifdef PUSHRACK_APP
				configSwitch(cutP(i, k), 0.f, 1.f, 0.f, string::f("Ch %d machine %d mute", i + 1, k + 1), {"Off", "On"});
#endif
				chSeatRef_[i][k].store(0);
				partAt_[i][k].store(-(int64_t(1) << 40));
			}
			chHeard_[i].store(0);
			chFront_[i].store(0);
			chColor_[i].store(static_cast<uint8_t>(PushColor::Grey));
			chHasSource_[i].store(false);
			chLink_[i].store(0);
			chExt_[i].store(false);  // (lot 0812H entree)
			if (i < kInChannels) {
				inGainDb_[i].store(0.f);
				inGainLin_[i].store(1.f);
				inGainNow_[i] = 1.f;
				inPeakShown_[i].store(0.f);
				inClips_[i].store(0);
			}
			for (auto& buf : chNameBuf_)
				std::snprintf(buf[i], sizeof(buf[i]), "%d", i + 1);
			if (i >= kInChannels)
				continue;
			configInput(IN_L_INPUT + i, string::f("Ch %d left", i + 1));
			configInput(IN_R_INPUT + i, string::f("Ch %d right", i + 1));
			configOutput(DIRECT_L_OUTPUT + i, string::f("Ch %d direct left (before the fader; patched, the channel leaves the main mix)", i + 1));
			configOutput(DIRECT_R_OUTPUT + i, string::f("Ch %d direct right (before the fader; patched, the channel leaves the main mix)", i + 1));
		}
		for (auto& s : consoleSrc_)
			s.store(0);
		// (2026-11-19, REANALYSE4 console) 0 dB in a new Core (was 0.875 = -2.3 dB,
		// with nothing after it to win it back but the rack's makeup).
		configParam(MASTER_PARAM, 0.f, 1.f, 1.f, "Master level");
		configParam(RETURN_A_PARAM, 0.f, 1.f, 0.875f, "Return A level");
		configParam(RETURN_B_PARAM, 0.f, 1.f, 0.875f, "Return B level");
		configParam(RETURN_C_PARAM, 0.f, 1.f, 0.875f, "Return C level");  // (2026-11-20, volume2)
		configParam(RETURN_D_PARAM, 0.f, 1.f, 0.875f, "Return D level");
		for (auto& f : bfx_)  // (2026-11-05) the echo's tape: made here, not on the audio thread
			f.reset(new core::sfx::BusFx);
		sfxSr_ = 48000.f;
		masterGlue_.setSampleRate(48000.f);
		insertFade_.setSampleRate(48000.f);
		for (auto& ins : chIns_)  // (2026-11-12) the channels' inserts: their engines made here
			ins.reset(new core::Insert);
		for (auto& g : group_.g)  // (corr console, A16)
			g.fader = faderGain;
		group_.setSampleRate(48000.f);
		undo_.who = this;  // (corr console, A16) the groups in the console's Undo
		undo_.take = [](void* w, core::group::GroupSnap& out) { static_cast<PushCore*>(w)->groupTake(out); };
		undo_.give = [](void* w, const core::group::GroupSnap& in) { static_cast<PushCore*>(w)->groupGive(in); };
		configParam(BPM_PARAM, 20.f, 300.f, 120.f, "Tempo", " bpm");
		configParam(SWING_PARAM, 0.f, 1.f, 0.f, "Swing", "%", 0.f, 100.f);
		configSwitch(RUN_PARAM, 0.f, 1.f, 0.f, "Run", {"Stopped", "Running"});
		configSwitch(METRO_PARAM, 0.f, 1.f, 0.f, "Metronome", {"Off", "On"});
		// Stepped, and each step has a name: the trimmers on the panel snap and
		// their tooltips and menus say "F#" and "Dreamy", not 6 and 2.
		std::vector<std::string> roots, moods;
		for (int i = 0; i < 12; i++)
			roots.push_back(theory::noteName(i));
		for (int i = 0; i < theory::kMoodCount; i++)
			moods.push_back(string::f("%s (%s)", theory::mood(i).name, theory::mood(i).mode));
		configSwitch(ROOT_PARAM, 0.f, 11.f, 0.f, "Root note", roots);
		configSwitch(MOOD_PARAM, 0.f, theory::kMoodCount - 1, 0.f, "Mood", moods);
		configInput(RETURN_A_L_INPUT, "Return A left");
		configInput(RETURN_A_R_INPUT, "Return A right");
		configInput(RETURN_B_L_INPUT, "Return B left");
		configInput(RETURN_B_R_INPUT, "Return B right");
		configInput(RETURN_C_L_INPUT, "Return C left (a cable here replaces bus C's effect)");  // (2026-11-20, volume2)
		configInput(RETURN_C_R_INPUT, "Return C right");
		configInput(RETURN_D_L_INPUT, "Return D left (a cable here replaces bus D's effect)");
		configInput(RETURN_D_R_INPUT, "Return D right");
		configInput(CLOCK_INPUT, "External clock (1/16)");
		configInput(QUANT_INPUT, "Quantizer V/oct");
		configOutput(MAIN_L_OUTPUT, "Main left");
		configOutput(MAIN_R_OUTPUT, "Main right");
		configOutput(SEND_A_L_OUTPUT, "Send A left");
		configOutput(SEND_A_R_OUTPUT, "Send A right");
		configOutput(SEND_B_L_OUTPUT, "Send B left");
		configOutput(SEND_B_R_OUTPUT, "Send B right");
		configOutput(SEND_C_L_OUTPUT, "Send C left");  // (2026-11-20, volume2)
		configOutput(SEND_C_R_OUTPUT, "Send C right");
		configOutput(SEND_D_L_OUTPUT, "Send D left");
		configOutput(SEND_D_R_OUTPUT, "Send D right");
		configOutput(CLICK_OUTPUT, "Metronome click");
		configOutput(CUE_L_OUTPUT, "Cue left (headphones: Shift + Solo + a machine)");  // (2026-11-05) wave 3
		configOutput(CUE_R_OUTPUT, "Cue right");
		configOutput(CLOCK_OUTPUT, "Clock (1/16)");
		configOutput(RESET_OUTPUT, "Reset");
		configOutput(RUN_OUTPUT, "Run gate");
		configOutput(QUANT_OUTPUT, "Quantized V/oct");
		configOutput(SCALE_OUTPUT, "Scale (poly, 12 channels C..B: 10 V root, 8 V in the scale, 0 V out)");
		console_.registerHandles();
		// EVERYBODY ON THE BAR is on in a new patch (dataFromJson() brings back
		// what a saved one holds). A second Core added to a patch leaves it alone.
		if (!sPrimary_.load(std::memory_order_relaxed))
			core::Registry::get().sceneOnBar.store(true, std::memory_order_relaxed);
		// The scenes of a new patch: the same row for everybody (dataFromJson()
		// brings back what a saved one holds).
		session_.map = &session::sharedMap();
		if (!sPrimary_.load(std::memory_order_relaxed))
			session::sharedMap().clear();
		recorder_.setFolder(asset::user("PushRack/recordings"));  // (2026-11-05) wave 3: the set to WAV
		skipBack_.setFolder(asset::user("PushRack/recordings"));  // (lot 1212 jointures)
		// (corr flux F5, T47) SKIP BACK on in a new patch (the first Core): the last
		// 3 min kept (53 MB at 48 kHz, allocated by the UI thread's service). A
		// patch saved with it off (any patch of before) keeps it off (recordFromJson).
		skipBack_.setRate(APP->engine->getSampleRate());
		voiceFx_.prepare(APP->engine->getSampleRate());
		for (auto& f : bfx_) if (f) f->fx.reverb.a4.prepare(APP->engine->getSampleRate());
		if (!sPrimary_.load(std::memory_order_relaxed))
			skipBack_.want(true);
		// (v3-live) SETS: their folder, and what of Core never travels with a set.
		sets_.folder = asset::user("PushRack/sets");
		sets_.keepCoreOwn = [this](json_t* mj) { keepCoreOwn(mj); };
		sets_.nowInfo = [this]() {  // (lot 1212 jointures) the line of a set: its tempo and key
			char k[32], b[48];
			keyName(k, sizeof(k));
			std::snprintf(b, sizeof(b), "%.0f BPM %s", static_cast<double>(params[BPM_PARAM].getValue()), k);
			return std::string(b);
		};
		sets_.onLanded = [this](int slot) {
			INFO("PushRack SETS: SET %02d: Core at %.1f BPM, %s, rack scene %d", slot + 1,
			     static_cast<double>(params[BPM_PARAM].getValue()), running_ ? "running" : "stopped", rackScene_);
		};
		syncOutMsg_.setSize(1);  // (v3-live) SYNC: the clock's messages are one byte
#ifdef PUSHRACK_TESTHOOKS  // (v6, L14) the measures' hook: not in the plugin played
		liveTestParse();  // (v3-live) Rack -h checks
#endif
		syncOut_.channel = -1;
		// (lot 0612) LAUNCH CONTROL XL: every channel heard, none rewritten.
		xlIn_.channel = -1;
		xlOut_.channel = -1;
		xlMsg_.bytes.reserve(128);
		for (auto& row : xlHw_)
			for (float& v : row)
				v = -1.f;
		for (auto& l : xlLed_)
			l.store(lcxl::Off, std::memory_order_relaxed);
		xlReset();  // (lot 0612, xlultime) the modes as the templates say, no LEARN
		jeurack::scanScales();  // (2026-11-17, SONS3 jeu) Documents\PushRack\Scales
		// (2026-11-23, plateau) The modules a bus can carry: looked for by the
		// widget (the UI thread); Rack -h has none, a thread of its own does it.
		modEngine_ = APP->engine;
		if (settings::headless) {
			Context* ctx = contextGet();
			modHeadless_ = std::thread([this, ctx]() {
				contextSet(ctx);
				// (v3-live) every 10 ms: the SETS land within their lead (core/LiveSets.hpp)
				while (!modStop_.load()) {
					modScan(0.01f);
					link_.enable(isPrimary() && syncMode_.load(std::memory_order_relaxed) == midisync::LINK);
					linkPeers_.store(link_.peers(), std::memory_order_relaxed);
					if (isPrimary())
						sets_.service(APP->engine, this);
					// (v3-live) the live to WAV under Rack -h too (its writer thread is started here)
					if (recorder_.starting())
						system::createDirectories(recorder_.folder());
					recorder_.service();
					if (skipBack_.wanted() && !skipBack_.ready())  // (lot 1212 jointures)
						system::createDirectories(skipBack_.folder());
					skipBack_.service();
					std::this_thread::sleep_for(std::chrono::milliseconds(10));
				}
			});
		}
	}

	~PushCore() override {
		modStop_.store(true);  // (2026-11-23, plateau)
		if (modHeadless_.joinable())
			modHeadless_.join();
		core::RackMod::get().rest();  // (2026-11-12, final) no Core: the rack's sources at rest
		console_.unregisterHandles();
		io_.shutdown(surface_);
		xlBlank();  // (lot 0612) the Launch Control XL's LEDs off
		if (isPrimary())
			xlplay::live().store(false, std::memory_order_relaxed);  // (lcxl2) the machines stop publishing
		if (xlLearn_ && macro_.learning < 0)  // (xlultime) a LEARN of the XL ends with Core
			core::MacroBus::get().learning.store(-1, std::memory_order_relaxed);
		core::Registry::get().forEach([](Instrument* inst) {
			inst->focused.store(false);
			inst->unheard.store(false);
		});
		jeu_.release();  // (2026-11-17, SONS3 jeu) no Core: 12-TET, no HUMAN
		if (isPrimary())  // (lot2012 rack) GROOVE: no Core, every machine on Core's ticks
			for (auto& g : core::Registry::get().groove)
				g.store(0, std::memory_order_relaxed);
		if (isPrimary()) {
			core::sharedFxLink().gone();  // (dekel vue) CORE FX: no Core answers
			core::busesLink().gone();  // (2026-11-22, console) CORE BUSES
			core::Registry::get().transport.owned.store(false, std::memory_order_relaxed);
			transition::shared().plan.store(0, std::memory_order_release);
			transition::shared().energy.store(0.f, std::memory_order_relaxed);
			// (corr 2212) No Core: no FILL, no mute of the song, the clock stopped.
			transition::shared().fill.store(false, std::memory_order_relaxed);
			transition::shared().songFill.store(false, std::memory_order_relaxed);
			transition::shared().songMute.store(0, std::memory_order_relaxed);
			core::Registry::get().transport.running.store(false, std::memory_order_relaxed);
		}
		PushCore* me = this;
		sPrimary_.compare_exchange_strong(me, nullptr);
	}

	/// Only one Core drives the Push, the transport and the focus; a second
	/// one in the same patch is a plain mixer.
	static std::atomic<PushCore*> sPrimary_;
	bool isPrimary() const { return sPrimary_.load(std::memory_order_relaxed) == this; }
	bool claimPrimary() {
		PushCore* expected = nullptr;
		return isPrimary() || sPrimary_.compare_exchange_strong(expected, this);
	}

	// --- VirtualPushHost ------------------------------------------------------
	const PushSurface& surface() const override { return surface_; }
	void virtualEvent(const PushEvent& e) override { uiEvents_.push(e); }
	// (trous) Core bypassed: what was held is let go at once (a pad's note went on for as long as
	// the bypass, for good when its release was lost in the full queue), what is played meanwhile is
	// thrown away (it came all at once after), and so is, once back, the release of what was down.
	push::HeldSet coreHeld_;   // held, whatever the Push it comes from
	push::HeldSet bypassOwed_;  // pressed before or during the bypass, not yet let go
	void takeEvent(const PushEvent& e) {
		if (bypassOwedAny_) {
			// only the releases owed are taken off; a new press is played, and its release too
			const bool press = e.type == PushEvent::Type::PadDown || (e.type != PushEvent::Type::PadUp && e.down);
			PushEvent up = e;
			up.down = false;
			if (press && e.type == PushEvent::Type::PadDown)
				up.type = PushEvent::Type::PadUp;
			const int was = bypassOwed_.count();
			bypassOwed_.track(up);
			const int now = bypassOwed_.count();
			bypassOwedAny_ = now > 0;
			if (now < was && !press)
				return;
		}
		coreHeld_.track(e);
		onEvent(e);
	}
	bool bypassOwedAny_ = false;
	void bypassEvents(int64_t frame) {
		if (!bypassed_) {
			bypassOwed_ = coreHeld_;
			coreHeld_.releaseAll([this](const PushEvent& e) { onEvent(e); });
			xlLetGo();
		}
		io_.drainInput(frame, [this](const PushEvent& e) { bypassOwed_.track(e); });
		PushEvent e;
		while (uiEvents_.pop(e))
			bypassOwed_.track(e);
		while (xlIn_.getDeviceId() >= 0 && xlIn_.tryPop(&xlMsg_, frame)) {
		}
		bypassOwedAny_ = bypassOwed_.any();
	}
	float padPressure(int row, int col) const override { return padPressure_[row * kPadCols + col]; }
	bool encoderTouched(Encoder e) const override { return encTouched_[static_cast<int>(e)]; }
	float stripValue() const override {
		// On the Session page the strip is the rack energy: its LEDs show it.
		return pages_.page == Overlay::Session ? transition::energyStrip(stage_.conductor.base) : strip_;
	}
	const char* statusText() const override {
		return isPrimary() ? io_.statusText() : "second Push Core: mixer only";
	}
	bool connected() const override { return io_.status() == PushIO::Status::Connected; }

	// -------------------------------------------------------------------------
	// Focus
	// -------------------------------------------------------------------------
	void rebuildSlots() {
		const core::Registry& reg = core::Registry::get();
		for (auto& s : slots_)
			s = nullptr;
		reg.forEach([this](Instrument* inst) {
			int s = inst->rowSlot.load(std::memory_order_relaxed);  // (2026-11-05) wave 3: twin row (was `slot`)
			if (s >= 0 && s < core::kSlots && !slots_[s])
				slots_[s] = inst;
		});
		// Instruments without a slot yet (no widget / headless): fill gaps.
		reg.forEach([this](Instrument* inst) {
			// Numbered by the widget and left without a button (Push Session, a
			// Knobs reached with Device, a seventeenth instrument): not here.
			if (inst->order.load(std::memory_order_relaxed) >= 0 || !inst->takesSlot())
				return;
			for (Instrument* s : slots_)
				if (s == inst)
					return;
			for (auto& s : slots_)
				if (!s) {
					s = inst;
					return;
				}
		});
		if (focused_ && reg.resolve(focusedRef_) != focused_)
			focused_ = nullptr;
		// The Knobs that has the Push is reached from a machine: that machine is
		// the one lit on the row. (Its place in the rack may have changed since.)
		host_ = focused_ ? hostOf(focused_) : nullptr;
		hostRef_ = reg.refOf(host_);
		// What has the Push must be on the row, or be reached from something
		// that is: a Session module of an older patch is not focused any more.
		if (focused_ && !host_ && slotOf(focused_) < 0 && anySlot())
			setFocus(nullptr);
		if (!focused_)
			for (Instrument* s : slots_)
				if (s) {
					setFocus(s);
					break;
				}
	}
	bool anySlot() const {
		for (Instrument* s : slots_)
			if (s)
				return true;
		return false;
	}

	/// (v1 coherence) Half a second after a patch from before the 32 patterns
	/// opened (the machines have read their patterns and published them): its
	/// rack scenes of pages B-D in use ask each machine of 32 patterns with B-D
	/// empty its pattern of page A (session::SceneMap::legacyPagesFill), so that
	/// B3 plays what it played (pattern 3). Not an entry of Undo: the patch as it was.
	int legacyPagesIn_ = -1;
	bool legacyAtelierOnly_ = false;
	void legacyPages() {
		int64_t keys[session::kMaxColumns];
		uint32_t used[session::kMaxColumns];
		int counts[session::kMaxColumns];
		int n = 0;
		core::Registry::get().forEach([&](Instrument* inst) {
			if (n >= session::kMaxColumns || (legacyAtelierOnly_ && inst->model != modelAtelier))
				return;
			keys[n] = session::SceneMap::keyOf(inst->id, false);
			used[n] = inst->patterns.used.load(std::memory_order_relaxed);
			counts[n] = inst->patterns.count.load(std::memory_order_relaxed);
			n++;
		});
		int made = session::sharedMap().legacyPagesFill(keys, used, counts, n, rackScene_);
		if (made > 0)
			INFO("Push Core: a patch from before the 32 patterns, %d choices of pages B-D made on page A", made);
	}
	/// The registered instrument that is module `id`, nullptr = none.
	Instrument* byId(int64_t id) const {
		Instrument* found = nullptr;
		if (id >= 0)
			core::Registry::get().forEach([&](Instrument* inst) {
				if (inst->id == id)
					found = inst;
			});
		return found;
	}
	/// The machine whose Device button reaches `inst` (a Knobs next to it).
	Instrument* hostOf(const Instrument* inst) const {
		int64_t h = inst->guestOf.load(std::memory_order_relaxed);
		if (h < 0)
			h = inst->twinHost.load(std::memory_order_relaxed);  // (2026-11-05) wave 3: twin row
		return byId(h);
	}
	/// The Knobs next to `machine`, nullptr = none.
	Instrument* guestOf(const Instrument* machine) const {
		Instrument* found = nullptr;
		int64_t id = machine->id;
		core::Registry::get().forEach([&](Instrument* inst) {
			if (!found && inst != machine && inst->guestOf.load(std::memory_order_relaxed) == id)
				found = inst;
		});
		return found;
	}
	/// What is lit on the row: the focused instrument, or the machine it is reached from.
	Instrument* rowFocus() const { return host_ ? host_ : focused_; }

	// (2026-11-05) wave 3: twin row (core/TwinRow.hpp). A synth CHANT or a
	// Push Chords plays, left out of the row, reached with In / Out from that
	// machine; In / Out (or Note) back. Menu: "Twinned synths keep their own button".
	std::atomic<bool> twinButtons_{false};  // true: the row of before (saved, "twinButtons")
	// (2026-11-19, REANALYSE4 console) The channels of the machines heard
	// without a cable (core/ChannelOrder.hpp): BY MACHINE in a new Core, BY
	// PLACE in a patch of before (saved, "chOrder").
	std::atomic<int> chOrder_{chorder::BY_MACHINE};
	// (corrjeu, 24/12) A machine keeps its channel: the module id of each channel
	// (saved, "chOwners"; absent = the order of before, then kept), and the strips
	// that have to follow a machine that moved (the UI thread asks, the audio
	// thread does it: stripsFollow()).
	// (voies) Four places a channel (UI thread; saved, "chSeats", once one is shared or
	// chosen by hand).
	chorder::Seats seats_;
	std::atomic<uint32_t> chOwnGen_{0};      // a patch or a set came: look again at once
	std::atomic<bool> chResort_{false};      // ORDER chosen by hand: everybody by the order again
	chorder::Moves moves_;     // what stripsFollow() has to do
	uint32_t movesBusy_ = 0;   // the channels where an audio track of the arrangement plays
	uint16_t lone_ = 0;        // (audio thread) chorder::mutesFollow
	std::atomic<bool> stripAsk_{false};
	/// The channels that carry an audio track of the application's arrangement, a bit each.
	uint32_t audioBusy() const {
#ifdef PUSHRACK_APP
		return appcore::audioIn.core.load(std::memory_order_relaxed) == this ? appcore::audioIn.on.load(std::memory_order_relaxed) : 0u;
#else
		return 0u;
#endif
	}
	// (voies) A machine put on another channel by hand: its sound goes down (5 ms), it
	// moves, it comes back up. The UI thread keeps the list, the audio thread the fade.
	enum GoAt : uint8_t { GO_NO, GO_DOWN, GO_SILENT, GO_UP };
	struct Go {
		int64_t id = -1;
		int to = chorder::ASK_AUTO;
		int pair = -1;  // (1.6) no machine: this channel and `to` exchange all they carry
	};
	Go goes_[16];
	int goCount_ = 0;
	float goWait_ = 0.f;
	std::atomic<uint32_t> goRef_{0};
	std::atomic<uint32_t> goPair_{0};  // (1.6) in its place, two channels, a bit each: all their machines
	std::atomic<uint8_t> goAt_{GO_NO};
	float goGain_ = 1.f;  // audio thread
	bool goStepped_ = false;  // audio thread: moved in this sample already
	void goClear() {
		goCount_ = 0;
		goRef_.store(0, std::memory_order_relaxed);
		goPair_.store(0, std::memory_order_relaxed);
		goAt_.store(GO_NO, std::memory_order_release);
	}
	/// UI thread, at each image: true = the first of the list is silent, it can move now.
	bool goReady(float dt) {
		goWait_ += dt;
		const uint8_t at = goAt_.load(std::memory_order_acquire);
		if (at == GO_UP) {  // (nobody reads it: not for ever)
			if (goWait_ > 0.2f)
				goAt_.store(GO_NO, std::memory_order_release);
			return false;
		}
		if (goCount_ <= 0)
			return false;
		if (at == GO_NO) {
			const bool pair = goes_[0].pair >= 0;
			const core::Registry::Ref ref = pair ? core::Registry::Ref(0) : core::Registry::get().refOf(byId(goes_[0].id));
			goWait_ = 0.f;
			if (!ref && !pair)
				return goDone(), false;  // gone meanwhile
			goRef_.store(ref, std::memory_order_relaxed);
			goPair_.store(pair ? 1u << goes_[0].pair | 1u << goes_[0].to : 0u, std::memory_order_relaxed);
			goAt_.store(GO_DOWN, std::memory_order_release);
			return false;
		}
		return at == GO_SILENT || goWait_ > 0.15f;  // (the engine at rest: nothing to wait for)
	}
	void goDone() {
		for (int i = 1; i < goCount_; i++)
			goes_[i - 1] = goes_[i];
		goCount_ = std::max(0, goCount_ - 1);
		goWait_ = 0.f;
		goAt_.store(GO_UP, std::memory_order_release);
	}
	/// Audio thread, once a sample for the machine read, on channel `ch`: 1 = not one that moves.
	float goFade(uint32_t ref, int ch) {
		const uint32_t pair = goPair_.load(std::memory_order_relaxed);
		if (pair ? !(pair >> ch & 1u) : !ref || ref != goRef_.load(std::memory_order_relaxed))
			return 1.f;
		uint8_t at = goAt_.load(std::memory_order_acquire);
		const float step = goStepped_ ? 0.f : sampleTime_ / core::mutehold::kDryFade;
		goStepped_ = true;
		if (at == GO_DOWN) {
			goGain_ = std::max(0.f, goGain_ - step);
			if (goGain_ <= 0.f)
				goAt_.compare_exchange_strong(at, GO_SILENT, std::memory_order_acq_rel);
		}
		else if (at == GO_UP) {
			goGain_ = std::min(1.f, goGain_ + step);
			if (goGain_ >= 1.f)
				goAt_.compare_exchange_strong(at, GO_NO, std::memory_order_acq_rel);
		}
		else
			goGain_ = at == GO_SILENT ? 0.f : 1.f;
		return goGain_;
	}
	/// UI thread: machine `inst` on channel `to` (0-15) with whoever is there, or
	/// chorder::ASK_AUTO = one of its own. "" = it goes (in a moment); else why it cannot.
	std::string putOnChannel(Instrument* inst, int to) {
		if (!inst || to < chorder::ASK_AUTO || to >= kChannels)
			return "It is no machine heard by Push Core";
		if (!inst->audioLink.used())
			return "It has no sound of its own: no channel";
		if (inst->audioLink.patched.load(std::memory_order_relaxed))
			return "Its outputs are cabled: it is heard where the cable goes";
		if (!isPrimary())
			return "Another Push Core has the machines";
		if (to >= 0 && cabledIn(to))
			return string::f("Channel %d is taken by a cable", to + 1);
		int ch = 0, k = 0;
		const bool seated = seats_.find(inst->id, ch, k) && seats_.on[ch][k];
		int many = 0;
		for (int q = 0; to >= 0 && q < chorder::kShare; q++)
			many += seats_.on[to][q] && seats_.id[to][q] != inst->id ? 1 : 0;
		if (many >= chorder::kShare)
			return string::f("Channel %d has its four machines already", to + 1);
		for (int i = 0; i < goCount_; i++)
			if (goes_[i].id == inst->id) {  // asked just before: the last word (the first of the list is on its way)
				goes_[i].to = to;
				return "";
			}
		if (seated && (to == ch || (to < 0 && chorder::countOf(seats_.heard(ch)) == 1))) {
			seats_.hand[ch][k] = to >= 0;  // it is there: nothing moves
			return "";
		}
		if (goCount_ >= 16)
			return "Wait a moment";
		goes_[goCount_] = Go();
		goes_[goCount_].id = inst->id;
		goes_[goCount_].to = to;
		goCount_++;
		return "";
	}
	/// (1.6) UI thread: channels `a` and `b` exchange all they carry: their machines, the strip (level, pan, sends, EQ, COMP,
	/// DUCK, insert, GROOVE, cue, group), its mutes and its solo, what the scenes keep of them. "" = in a moment; else why it cannot.
	std::string swapChannels(int a, int b) {
		if (a < 0 || b < 0 || a >= kChannels || b >= kChannels)
			return "There is no such channel";
		if (a == b)
			return "";
		if (!isPrimary())
			return "Another Push Core has the machines";
		for (int c : {a, b})
			if (cabledIn(c))
				return string::f("Channel %d is taken by a cable", c + 1);
		if (goCount_ >= 16)
			return "Wait a moment";
		goes_[goCount_] = Go();
		goes_[goCount_].pair = a;
		goes_[goCount_].to = b;
		goCount_++;
		return "";
	}
	/// Both are silent: who sits there crosses now, stripsFollow() does the rest.
	void swapSeats(int a, int b) {
		chorder::exchange(seats_, a, b, moves_);
		movesBusy_ = 0;
		std::swap(pick_[a], pick_[b]);
		std::swap(pickPlays_[a], pickPlays_[b]);
		const uint8_t front = chFront_[a].load(std::memory_order_relaxed);
		chFront_[a].store(chFront_[b].load(std::memory_order_relaxed), std::memory_order_relaxed);
		chFront_[b].store(front, std::memory_order_relaxed);
	}
	bool cabledIn(int ch) { return ch < kInChannels && (inputs[IN_L_INPUT + ch].isConnected() || inputs[IN_R_INPUT + ch].isConnected()); }
	/// The session plays it: neither its patterns nor its note loops are stopped (a scene,
	/// a press on Session). A machine that has none: nothing stops it.
	static bool sessionPlays(const Instrument* inst) {
		const auto lo = std::memory_order_relaxed;
		const bool own = inst->patterns.count.load(lo) > 0, loops = inst->loops.count.load(lo) > 0;
		return (!own && !loops) || (own && !inst->patterns.silent.load(lo)) || (loops && !inst->loops.silent.load(lo));
	}
	/// The places of channel `ch` the session plays and nothing cuts, a bit each. Any thread.
	uint8_t playsOn(int ch) {
		const core::Registry& reg = core::Registry::get();
		const uint8_t heard = chHeard_[ch].load(std::memory_order_acquire);
		int plays = 0;
		for (int k = 0; k < chorder::kShare; k++) {
			const Instrument* inst = heard >> k & 1 ? reg.resolve(chSeatRef_[ch][k].load(std::memory_order_relaxed)) : nullptr;
			if (inst && cutOf(ch, k).getValue() < 0.5f && sessionPlays(inst))
				plays |= 1 << k;
		}
		return static_cast<uint8_t>(plays);
	}
	/// (voies) The machine opened last: on the Push, or on the screen (the application says it).
	int64_t onScreen_ = -1, openSeen_[2] = {-1, -1};
	int openLast_ = 0;
	/// What frontsLook() saw of each place: stopped, its notes then, silent since, and the
	/// frame of the last note played on it by hand.
	struct Rest {
		uint32_t ref = 0, notes = 0;
		bool stopped = false, quiet = false;
		int64_t handAt = -(int64_t(1) << 40);
	};
	Rest rest_[kChannels][chorder::kShare];
	/// The machine the XL asked for (count << 16 | channel << 8 | place): in front until a
	/// scene changes who plays there, or another one is opened.
	std::atomic<uint32_t> frontAsk_{0};
	uint32_t frontSeen_ = 0;
	int8_t pick_[kChannels] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
	uint8_t pickPlays_[kChannels] = {};
	/// UI thread, at each image: the machine in front of each channel shared
	/// (chorder::frontOf). True = one changed (the names, the links follow).
	bool frontsLook(int64_t frame, float rate) {
		int64_t open[2] = {-1, onScreen_};
		bool any = false, changed = false, opened = false;
		for (int i = 0; i < kChannels; i++)
			any = any || chHeard_[i].load(std::memory_order_relaxed);
		if (!any)
			return false;
		const core::Registry& reg = core::Registry::get();
		reg.forEach([&](Instrument* inst) {
			if (inst->focused.load(std::memory_order_relaxed))
				open[0] = inst->id;
		});
		for (int w = 0; w < 2; w++)
			if (open[w] != openSeen_[w]) {
				openSeen_[w] = open[w];
				openLast_ = w;
				opened = true;
			}
		const uint32_t ask = frontAsk_.load(std::memory_order_acquire);
		const bool asked = ask != frontSeen_;
		frontSeen_ = ask;
		const double bar = core::meter::ticksPerBar() * 60.0 / (static_cast<double>(core::kPPQN) * std::max(20.f, params[BPM_PARAM].getValue()));
		const int64_t recent = static_cast<int64_t>(std::max(0.5, std::min(bar, 8.0)) * rate), still = static_cast<int64_t>(0.15f * rate);
		for (int i = 0; i < kChannels; i++) {
			const uint8_t heard = chHeard_[i].load(std::memory_order_acquire);
			if (!heard) {
				pick_[i] = -1;
				continue;
			}
			const uint8_t plays = playsOn(i);
			int sounds = 0, byHand = 0, place[2] = {-1, -1};
			for (int k = 0; k < chorder::kShare; k++) {
				const uint32_t ref = heard >> k & 1 ? chSeatRef_[i][k].load(std::memory_order_relaxed) : 0u;
				const Instrument* inst = reg.resolve(ref);
				if (!inst)
					continue;
				const int64_t ago = frame - partAt_[i][k].load(std::memory_order_relaxed);
				if (ago < recent)
					sounds |= 1 << k;
				// Stopped: a note since, or a sound after a silence, is a hand's; its tail is not.
				Rest& t = rest_[i][k];
				const uint32_t notes = inst->noteCount.load(std::memory_order_relaxed);
				if (t.ref != ref || (plays >> k & 1) || !t.stopped) {
					t = Rest();
					t.ref = ref;
					t.stopped = !(plays >> k & 1);
				}
				else if (notes != t.notes || (t.quiet && ago < still))
					t.handAt = frame;
				t.notes = notes;
				t.quiet = ago >= still;
				if (frame - t.handAt < recent && cutOf(i, k).getValue() < 0.5f)
					byHand |= 1 << k;
				for (int w = 0; w < 2; w++)
					if (openSeen_[w] == inst->id)
						place[w] = k;
			}
			if (pick_[i] >= 0 && (plays != pickPlays_[i] || (opened && place[openLast_] >= 0 && place[openLast_] != pick_[i])))
				pick_[i] = -1;
			if (asked && static_cast<int>(ask >> 8 & 0xFFu) == i) {
				pick_[i] = static_cast<int8_t>(ask & 0xFFu);
				pickPlays_[i] = plays;
			}
			const int open1 = place[openLast_] >= 0 ? place[openLast_] : place[1 - openLast_];
			const int was = chFront_[i].load(std::memory_order_relaxed);
			const int now = pick_[i] >= 0 && (heard >> pick_[i] & 1)
			                    ? pick_[i]
			                    : chorder::frontOf(heard, plays, static_cast<uint8_t>(byHand), static_cast<uint8_t>(sounds), open1, was);
			if (now >= 0 && now != was) {
				chFront_[i].store(static_cast<uint8_t>(now), std::memory_order_relaxed);
				changed = true;
			}
		}
		return changed;
	}
	void chOrderSet(int order) {
		if (chOrder_.exchange(order) != order)
			chResort_.store(true);
	}
	void chOwnClear() {
		seats_.clear();
		goClear();
		chOwnGen_.fetch_add(1, std::memory_order_relaxed);
	}
	clairiere::Mix followWas_, followNow_;  // (large: not on the audio thread's stack)
	static void holdShut(core::mutehold::Hold& h) {
		h.started = h.was = true;
		h.open = h.dryAsk = false;
		h.fade = 1.f;
		h.fadeStep = 0.f;
	}
	/// Audio thread: each strip to the channel its machine has now (level, pan, sends,
	/// mute, solo, EQ, DUCK, insert, GROOVE, cue, VCA group, PRE and send mutes, the
	/// mutes the scenes keep, their INSERT MIX); a machine new here: a strip at rest.
	/// (voies) The mutes: who was silent stays silent, who was heard stays heard
	/// (chorder::mutesFollow), without the end of a note of the musical mute.
	void stripsFollow() {
		if (!stripAsk_.load(std::memory_order_acquire))
			return;
		readMix(followWas_);
		readMix(followNow_);
		uint8_t pre[kChannels], mut[kChannels], grp[kChannels];
		for (int i = 0; i < kChannels; i++) {
			pre[i] = sendPre_[i];
			mut[i] = sendMute_[i];
			grp[i] = vca_.of[i];
		}
		const clairiere::Mix& a = followWas_;
		clairiere::Mix& b = followNow_;
		for (int i = 0; i < kChannels; i++) {
			const int f = moves_.from[i];
			if (f == i)
				continue;
			const bool has = f >= 0 && f < kChannels;
			b.level[i] = has ? a.level[f] : paramQuantities[levelP(i)]->defaultValue;
			b.pan[i] = has ? a.pan[f] : 0.f;
			b.sendA[i] = has ? a.sendA[f] : 0.f;
			b.sendB[i] = has ? a.sendB[f] : 0.f;
			b.sendC[i] = has ? a.sendC[f] : 0.f;
			b.sendD[i] = has ? a.sendD[f] : 0.f;
			b.mute[i] = has ? a.mute[f] : 0;
			b.solo[i] = has ? a.solo[f] : 0;
			b.ch[i] = has ? a.ch[f] : clairiere::Settings();
			b.ins[i] = has ? a.ins[f] : core::InsertState();
			b.groove[i] = has ? a.groove[f] : 0u;
			if (i < core::kCueChannels)
				b.cue.on[i] = has && f < core::kCueChannels ? a.cue.on[f] : 0;
			sendPre_[i] = has ? pre[f] : 0;
			sendMute_[i] = has ? mut[f] : 0;
			for (int k = 0; k < 4; k++)
				sendG_[i][k] = (sendMute_[i] >> k & 1u) ? 0.f : 1.f;
			vca_.of[i] = has ? grp[f] : 0;
			pendingMix_.mute[livecore::coreIndex(i)] = pendingMix_.solo[livecore::coreIndex(i)] = -1;
		}
		// What listens to a channel (DUCK's SOURCE, the bus's KEY) follows the machine there.
		auto movedTo = [&](int was) {
			for (int i = 0; i < kChannels; i++)
				if (moves_.from[i] == was && !moves_.emptied[i])
					return i;
			for (int i = 0; moves_.emptied[was] && i < kChannels; i++)  // (voies) its machine joined others
				for (int k = 0; k < chorder::kShare; k++)
					if ((moves_.came[i] >> k & 1) && moves_.place[i][k] / chorder::kShare == was && moves_.place[i][k] >= 0)
						return i;
			return was;
		};
		for (int i = 0; i < kChannels; i++) {
			const int c = clairiere::duckSourceChannel(static_cast<int>(std::lround(b.ch[i].dSource)));
			if (c >= 0) {
				const int to = movedTo(c);
				b.ch[i].dSource = static_cast<float>(to < 8 ? to + 1 : to + 2);
			}
		}
		if (const int c = b.bus.sc.keyChannel(); c >= 0)
			b.bus.sc.key = core::ScBusSet::keyOf(movedTo(c));
		uint16_t mu = 0, so = 0;
		for (int i = 0; i < kChannels; i++) {
			mu = static_cast<uint16_t>(mu | (a.mute[i] ? 1u << i : 0u));
			so = static_cast<uint16_t>(so | (a.solo[i] ? 1u << i : 0u));
		}
		b.cut = a.cut;
		chorder::mutesFollow(moves_, movesBusy_, true, mu, so, b.cut, lone_);
		for (int i = 0; i < kChannels; i++) {
			b.mute[i] = mu >> i & 1u;
			b.solo[i] = so >> i & 1u;
			const bool several = moves_.before[i] != moves_.after[i] || moves_.came[i];
			if (b.mute[i] && (moves_.from[i] != i || (several && !a.mute[i]))) {  // shut before this: shut, no note to end
				ramp_[i].now = ramp_[i].target = 0.f;
				ramp_[i].step = 0.f;
				ramp_[i].gliding = false;
				holdShut(muteHold_[i]);
			}
			for (int k = 0; k < chorder::kShare; k++) {
				const uint64_t bit = uint64_t(1) << (i * chorder::kShare + k);
				if ((b.cut & bit) && (!(a.cut & bit) || (moves_.came[i] >> k & 1))) {
					part_[i][k].ramp.now = part_[i][k].ramp.target = 0.f;
					holdShut(part_[i][k].hold);
				}
			}
		}
		cutAsk_ = 0;
		writeMix(b);
		if (isPrimary()) {
			session::SceneMap& m = session::sharedMap();
			for (int n = 0; n < session::kScenes; n++) {
				uint16_t none = 0;
				chorder::mutesFollow(moves_, movesBusy_, false, m.mutes[n], m.solos[n], m.cuts[n], none);
			}
			for (auto& sn : sceneFx_.s) {
				float w[kChannels];
				for (int i = 0; i < kChannels; i++)
					w[i] = sn.insMix[i];
				for (int i = 0; i < kChannels; i++)
					sn.insMix[i] = moves_.from[i] >= 0 && moves_.from[i] < kChannels ? w[moves_.from[i]] : 1.f;
			}
		}
		undo_.clear();  // its entries are of the channels of before
		stripAsk_.store(false, std::memory_order_release);
	}
	// (2026-11-19, REANALYSE4 console) LOUD (core/LoudMatch.hpp): Shift +
	// Master = MATCH, Master held + Master encoder = TARGET (saved, "loud").
	core::LoudMatch loud_;
	bool masterBtn_ = false;
	bool twinTook_[2] = {};
	/// The focused instrument is a twin reached from its machine.
	bool twinFocused() const { return host_ && focused_ && focused_->twinHost.load(std::memory_order_relaxed) == host_->id; }
	/// In / Out: to the twin, or back to its machine. True: taken.
	bool twinButton(push::Button b, bool down) {
		int i = b == push::Button::Out ? 1 : 0;
		if (!down) {
			bool took = twinTook_[i];
			twinTook_[i] = false;
			return took;
		}
		if (pages_.page != Overlay::None || !focused_)
			return false;
		// A Knobs reached with Device is reached with In / Out too: on the nine
		// machines (tabbed) Device stays in the machine's tab and never got there.
		bool onTwin = twinFocused() || (host_ && focused_->guestOf.load(std::memory_order_relaxed) == host_->id);
		Instrument* machine = onTwin ? host_ : focused_;
		// (réanalyse 4) Every module the machine reaches (its twin, its guests:
		// core/Guests.hpp), in rack order: Out forward, In backward, through the
		// machine. One reached module: both buttons go there and back, as before.
		Instrument* reached[core::Registry::kMaxInstruments];
		int n = reachedOf(machine, reached);
		bool ownLit = focused_->frontCanvas().buttons[static_cast<uint8_t>(b)] != Led::Off;
		if (!twinrow::jumps(!onTwin && n > 0, onTwin, ownLit, shift_))
			return false;
		twinTook_[i] = true;
		int at = -1;
		for (int k = 0; k < n; k++)
			if (onTwin && reached[k] == focused_)
				at = k;
		int to = n == 1 ? (onTwin ? -1 : 0) : guests::step(n, at, b == push::Button::Out);
		if (to < 0) {
			setFocus(machine);
			bool onlyTwin = n == 1 && !(reached[0]->model && guests::isGuest(reached[0]->model->slug.c_str()));
			say(onlyTwin ? "%s   (In / Out = the synth it plays)" : "%s   (In / Out = its guests)", machine->pushName());
		}
		else {
			Instrument* tw = reached[to];
			setFocus(tw, machine);
			bool guest = tw->model && guests::isGuest(tw->model->slug.c_str());
			if (n > 1)
				say("%s: %s of %s %d/%d   (Note = back)", tw->pushName(), guest ? "guest" : "synth", machine->pushName(), to + 1, n);
			else if (guest)
				say("%s: the guest of %s   (In / Out or Note = back)", tw->pushName(), machine->pushName());
			else
				say("%s: the synth %s plays   (In / Out or Note = back)", tw->pushName(), machine->pushName());
		}
		return true;
	}
	/// (réanalyse 4) The modules `machine` reaches with In / Out (its twin, its
	/// guests), in rack order. Returns how many.
	int reachedOf(const Instrument* machine, Instrument** out) const {
		int n = 0;
		if (!machine)
			return 0;
		core::Registry::get().forEach([&](Instrument* inst) {
			if (inst == machine || n >= core::Registry::kMaxInstruments)
				return;
			if (inst->twinHost.load(std::memory_order_relaxed) != machine->id && inst->guestOf.load(std::memory_order_relaxed) != machine->id)
				return;
			int key = inst->order.load(std::memory_order_relaxed);
			int at = n;
			while (at > 0 && out[at - 1]->order.load(std::memory_order_relaxed) > key) {
				out[at] = out[at - 1];
				at--;
			}
			out[at] = inst;
			n++;
		});
		return n;
	}
	/// (dekel melodie, 2026-11-17) One page a setting: a tab of the synth a
	/// machine plays (CHANT's FILTRE, AMPLI, FX twinned with CANOPEE) opens the
	/// synth's own tab, as In / Out would reach it (In / Out or Note = back).
	void twinJumps() {
		if (!focused_)
			return;
		uint32_t a = focused_->twinJumpAsk.exchange(0, std::memory_order_acq_rel);
		if (!a)
			return;
		Instrument* tw = byId(focused_->twinJumpTo.load(std::memory_order_relaxed));
		if (!tw || tw == focused_)
			return;
		const core::TabSet* ts = tw->deviceTabs();
		int tab = static_cast<int>(a & 0xFF);
		int page = (a & 0x100) ? tw->sendDuckPage() : (ts ? ts->page(tab, 0) : 0);
		if (page <= 0 && ts)
			page = ts->page(tab, 0);
		if (page <= 0)
			return;
		Instrument* machine = focused_;
		bool hosted = tw->twinHost.load(std::memory_order_relaxed) == machine->id;
		setFocus(tw, hosted ? machine : nullptr);
		askDevicePage(tw, page);
		char name[12];
		if (ts)
			ts->tabName(tab, name, sizeof(name));
		else
			name[0] = 0;
		say("%s %s: its own page   (%s = back to %s)", tw->pushName(), name, hosted ? "In / Out or Note" : "its button", machine->pushName());
	}
	/// In / Out lit dim where they jump (charter, live 12).
	Led twinLed(push::Button b, Led led) const {
		if (led != Led::Off || (b != push::Button::In && b != push::Button::Out) || !focused_)
			return led;
		Instrument* reached[core::Registry::kMaxInstruments];
		bool onGuest = host_ && focused_->guestOf.load(std::memory_order_relaxed) == host_->id;
		return twinFocused() || onGuest || reachedOf(focused_, reached) > 0 ? Led::Dim : led;
	}

	/// First slot shown on the upper row: the latched page, the other one
	/// while Shift is held.
	int pageBase() const {
		int page = shift_ && !muteHeld_ && !soloHeld_ ? 1 - slotPage_ : slotPage_;  // (corr console, A2) Shift of Mute / Solo + Shift: no peek
		return page * core::kSlotPage;
	}
	/// (2026-11-18) The slot of button `index` of the upper row: as pageBase(),
	/// but Shift + a button whose place on the other page is empty reaches the
	/// machine of the page shown (core/Slots.hpp upperSlot).
	int upperSlot(int index) const {
		// (corr console, A2) Mute or Solo held: Shift is part of their gesture (the
		// stop on the bar, the cue), the button stays the machine of the page shown.
		return slots::upperSlot(index, slotPage_, shift_ && !muteHeld_ && !soloHeld_, [this](int s) { return s >= 0 && s < core::kSlots && slots_[s] != nullptr; });
	}
	/// (2026-11-04) The focused machine takes Left / Right (the pages of its
	/// steps in Clip: Canvas::arrows), with no page of Core up.
	bool machineArrows() const { return focused_ && pages_.page == Overlay::None && focused_->frontCanvas().arrows; }
	bool hasSecondPage() const {
		for (int i = core::kSlotPage; i < core::kSlots; i++)
			if (slots_[i])
				return true;
		return false;
	}
	int slotOf(const Instrument* inst) const {
		for (int i = 0; i < core::kSlots; i++)
			if (slots_[i] == inst)
				return i;
		return -1;
	}
	/// Focus the next (+1) or previous (-1) instrument in slot order.
	/// Up / Down lead somewhere: a slot other than the one in focus holds a machine.
	bool focusSteps() const {
		const int from = slotOf(rowFocus());
		for (int i = 0; i < core::kSlots; i++)
			if (i != from && slots_[i])
				return true;
		return false;
	}
	void focusStep(int dir) {
		int from = slotOf(rowFocus());
		for (int k = 1; k <= core::kSlots; k++) {
			int i = ((from + dir * k) % core::kSlots + core::kSlots) % core::kSlots;
			if (slots_[i] && core::Registry::get().contains(slots_[i])) {
				setFocus(slots_[i]);
				return;
			}
		}
	}

	/// `host`: `inst` is the Knobs next to that machine (the Device button).
	void setFocus(Instrument* inst, Instrument* host = nullptr) {
		if (focused_ == inst)
			return;
		orageOn_ = -1;  // ORAGE's deck (core/LiveLanes.hpp) closes with its page
		focusNamesUntil_ = now_ + kNoticeSeconds;
		host_ = host;
		hostRef_ = core::Registry::get().refOf(host);
		int slot = inst ? slotOf(host ? host : inst) : -1;
		if (slot >= 0)
			slotPage_ = slot / core::kSlotPage;  // the row follows the focus
		if (focused_) {
			// Whatever is still held goes "up" for the old instrument, so no
			// chord keeps ringing and no Delete/Duplicate stays armed there.
			for (int i = 0; i < kPadCount; i++)
				if (fwdPadHeld_[i]) {
					PushEvent u;
					u.type = PushEvent::Type::PadUp;
					u.row = static_cast<uint8_t>(i / kPadCols);
					u.col = static_cast<uint8_t>(i % kPadCols);
					focused_->events.push(u);
				}
			for (int i = 0; i < 128; i++)
				if (fwdButtonHeld_[i])
					focused_->events.push(PushEvent::buttonPress(static_cast<push::Button>(i), false));
			for (int i = 0; i < kRowButtons; i++) {
				if (fwdLowerHeld_[i]) {
					PushEvent u;
					u.type = PushEvent::Type::LowerButton;
					u.index = static_cast<uint8_t>(i);
					focused_->events.push(u);
				}
				if (fwdSceneHeld_[i]) {
					PushEvent u;
					u.type = PushEvent::Type::SceneButton;
					u.index = static_cast<uint8_t>(i);
					focused_->events.push(u);
				}
			}
			if (stripDown_ && stripView_ == SV_MACHINE && stripOn_ == focused_) {  // (corrjeu) its bend springs back
				focused_->events.push(PushEvent::stripTouch(false));
				stripOn_ = nullptr;
			}
			if (pedalHeld_)  // the foot is still down: the latch it holds there is let go
				focused_->events.push(PushEvent::pedal(0, false));
			focused_->focused.store(false, std::memory_order_relaxed);
		}
		std::memset(fwdPadHeld_, 0, sizeof(fwdPadHeld_));
		std::memset(fwdButtonHeld_, 0, sizeof(fwdButtonHeld_));
		std::memset(fwdLowerHeld_, 0, sizeof(fwdLowerHeld_));
		std::memset(fwdSceneHeld_, 0, sizeof(fwdSceneHeld_));
		focused_ = inst;
		focusedRef_ = core::Registry::get().refOf(inst);
		if (focused_) {
			focused_->focused.store(true, std::memory_order_relaxed);
			// (2026-11-05) A machine that wants a channel and has none is silent: said.
			if (focused_->unheard.load(std::memory_order_relaxed))
				say("%s: no mixer channel (Core has 16): silent, cable a mixer", focused_->pushName());
			if (shift_)  // Shift is still down: the new instrument must know
				forward(PushEvent::buttonPress(push::Button::Shift, true));
			if (selectHeld_)  // Select too: holding it and walking through the instruments names each one
				forward(PushEvent::buttonPress(push::Button::Select, true));
		}
	}

	// What the focused instrument currently believes is held (for hand-over).
	bool fwdPadHeld_[kPadCount] = {};
	bool fwdButtonHeld_[128] = {};
	bool fwdLowerHeld_[kRowButtons] = {};
	bool fwdSceneHeld_[kSceneButtons] = {};
	bool pedalHeld_ = false;  // footswitch 1

	void forward(const PushEvent& e) {
		switch (e.type) {
			case PushEvent::Type::PadDown: fwdPadHeld_[e.row * kPadCols + e.col] = true; break;
			case PushEvent::Type::PadUp: fwdPadHeld_[e.row * kPadCols + e.col] = false; break;
			case PushEvent::Type::Button:
				if (e.button != push::Button::None)
					fwdButtonHeld_[static_cast<uint8_t>(e.button)] = e.down;
				break;
			case PushEvent::Type::LowerButton: fwdLowerHeld_[e.index % kRowButtons] = e.down; break;
			case PushEvent::Type::SceneButton: fwdSceneHeld_[e.index % kSceneButtons] = e.down; break;
			default: break;
		}
		if (focused_)
			focused_->events.push(e);
	}

	// -------------------------------------------------------------------------
	// Events
	// -------------------------------------------------------------------------
	void trackFeedback(const PushEvent& e) {
#ifdef PUSHRACK_APP
		if (e.type == PushEvent::Type::EncoderTouch)
			mixTouch_[static_cast<int>(e.encoder)] = e.down ? mixPress() : 0;
		if (e.type == PushEvent::Type::Encoder)
			mixEncoder_ = mixTouch_[static_cast<int>(e.encoder)];
#endif
		switch (e.type) {
			case PushEvent::Type::PadDown: {
				int i = e.row * kPadCols + e.col;
				padHeld_[i] = true;
				padPressure_[i] = e.value / 127.f;
				break;
			}
			case PushEvent::Type::PadUp: {
				int i = e.row * kPadCols + e.col;
				padHeld_[i] = false;
				padPressure_[i] = 0.f;
				if (e.row == kPadRows - 1)  // Volume's boost goes with the finger, whatever page is up by then
					for (int c = e.col; c < kChannels; c += kPadCols)
						boost_[c] = 0.f;
				break;
			}
			case PushEvent::Type::PadPressure:
				padPressure_[e.row * kPadCols + e.col] = e.value / 127.f;
				break;
			case PushEvent::Type::ChannelPressure:
				for (int i = 0; i < kPadCount; i++)
					if (padHeld_[i])
						padPressure_[i] = e.value / 127.f;
				break;
			case PushEvent::Type::EncoderTouch:
				encTouched_[static_cast<int>(e.encoder)] = e.down;
				break;
			case PushEvent::Type::Strip:
				strip_ = e.strip;
				break;
			default:
				break;
		}
	}

	void overlayButton(Overlay kind, bool down) {
		bool was = pages_.page == Overlay::Mood;
		pages_.button(kind, down, now_);
		if (!was && pages_.page == Overlay::Mood) {  // (GAMMES) Scales opens on the page of its scale
			scalePage_.follow(pendingOrCurrentKey().mood);
			scaleNamesUntil_ = 0.0;
		}
	}
	/// (GAMMES) Left / Right on Scales: the pages of scales (Shift = first / last).
	bool scaleArrow(push::Button b) {
		if (pages_.page != Overlay::Mood || !scalePage_.arrow(b, shift_))
			return false;
		scaleNamesUntil_ = now_ + 2.0;
		return true;
	}

	/// (corrjeu) A finger on the strip belongs to the view it came down on: a machine, Session
	/// (the rack's ENERGY, the crossfader) or ORAGE over a page (Pan & Send held). Left there
	/// while the view changes, it drives nothing in the new one until it is lifted.
	enum StripView : int { SV_MACHINE = 0, SV_SESSION, SV_ORAGE };
	bool stripDown_ = false;
	int stripView_ = SV_MACHINE;
	Instrument* stripOn_ = nullptr;  // the machine it came down on (compared, never read)
	int stripViewNow() const { return overlay_.active() && !(overlayInst() == focused_ && pages_.page == Overlay::None) ? SV_ORAGE : pages_.page == Overlay::Session ? SV_SESSION : SV_MACHINE; }
	/// True: `e` is a move of such a finger.
	bool stripStray(const PushEvent& e) {
		if (e.type == PushEvent::Type::StripTouch) {
			stripDown_ = e.down;
			if (e.down) {
				stripView_ = stripViewNow();
				stripOn_ = focused_;
			}
			return false;
		}
		if (e.type != PushEvent::Type::Strip || !stripDown_ || stripView_ == SV_ORAGE)
			return false;
		return stripViewNow() != stripView_ || (stripView_ == SV_MACHINE && stripOn_ != focused_);
	}

	void onEvent(const PushEvent& e) {
#ifdef PUSHRACK_APP
		core::GestureLog::get().put(e, system::getTime());
#endif
		if (stripStray(e))
			return;
		trackFeedback(e);
		// (corr surface, B18) Mute / Solo pressed alone over a page of Core: a press
		// of anything else while held is their use (the release says nothing then).
		if (!(e.type == PushEvent::Type::Button && (e.button == push::Button::Mute || e.button == push::Button::Solo))
		    && e.type != PushEvent::Type::EncoderTouch && !(e.type == PushEvent::Type::Encoder && e.delta == 0))
			heldAloneUsed_ = true;
		if (paletteTestPage_.load(std::memory_order_relaxed) >= 0)
			return;
		if (overlayEvent(e))  // (2026-11-05) Pan & Send held: ORAGE's (core/OrageOverlay.hpp)
			return;
		// (2026-11-05) The NAME page of a rack scene: its encoders, User, Delete.
		if (sceneName_.open && sceneNameEvent(e))
			return;
		// (2026-11-05) wave 3: the KEY & TEMPO page of a rack scene.
		if (moodPage_.open && sceneMoodEvent(e))
			return;
		if (macroName_.open && macroNameEvent(e))  // (2026-11-05) wave 3: a macro's NAME
			return;
		if (setName_.open && setNameEvent(e))  // (v3-live) a set's NAME
			return;
		switch (e.type) {
			case PushEvent::Type::UpperButton: {
				int s = upperSlot(e.index);
				// (lot1512 effets) held: its machine's LIVE FX on the scene buttons (a machine's page and Scales; not Session, not the console)
				if (e.down)
					liveUpper_ = s < core::kSlots ? s : -1;
				else if (liveUpper_ >= 0 && liveUpper_ % core::kSlotPage == e.index)
					liveUpper_ = -1;
				const int64_t orageOpenBefore = orageOpen();  // (fix4) before ORAGE's own button closes it
				if (e.down && s < core::kSlots && slots_[s] && core::Registry::get().contains(slots_[s])) {
					// Mute or Solo held: the button is that machine's channel, on
					// whichever mixer carries it. The focus does not move.
					// (2026-11-05) The clock running: on the next bar (the button
					// blinks red meanwhile; again = taken back). (corr2 console, A2,
					// U1 / U4) Shift + Mute + the button = the DRY cut, at once;
					// Delete held + the button = the common stop of that machine on the bar.
					if (deleteHeld_ && !muteHeld_ && !soloHeld_)
						commonStop(slots_[s]);
					else if (muteHeld_ && shift_)
						toggleMachine(slots_[s], false, true);
					else if (soloHeld_ && shift_)  // (2026-11-05) wave 3: the machine in the headphones
						cueMachine(slots_[s]);
					else if (muteHeld_ || soloHeld_)
						toggleMachine(slots_[s], soloHeld_ && !muteHeld_);
					else {
						// The machine itself, on the page of controls it was left on
						// (not the Knobs next door, even if that one had the Push).
						// From the Session page a machine with a LIVE page is chosen
						// there: the encoders play it, the page stays (core/PlayDeck.hpp);
						// (2026-11-03) its button again = the encoders back to the
						// page (the rack view), a machine without LIVE says so and
						// stays; Shift + its button, or held half a second = go to it.
						// ORAGE's page: its button goes to it, as everywhere (2026-11-18);
						// ORAGE's own button held + its button = its deck opens there
						// (core/LiveLanes.hpp). Shift keeps its place: the other page of
						// the row (machines 9-16).
						bool session = pages_.up(Overlay::Session);
						if (session && !shift_)
							sessionUpper(slots_[s]);
						else if (!orageUpper(slots_[s], orageHold_.held())) {
							// (lot2012 core2) ORAGE's page: it goes there on the release;
							// held + a scene = the LIVE FX only, ORAGE's encoders stay.
							if (!session && orageLink() && !orageHold_.held() && slots_[s] != focused_)
								orageGo_.press(s);
							else {
								setFocus(slots_[s]);
								if (session)
									pages_.close();
							}
						}
						if (session && !shift_) {
							upperHeld_ = s;
							upperHeldAt_ = now_;
						}
					}
				}
				else if (e.down && s < core::kSlots && !slots_[s] && pages_.page == Overlay::None)
					say("%d: no machine there", s + 1);  // (jeu, 25/12) the button did nothing, without a word
				if (!e.down && upperHeld_ >= 0 && upperHeld_ % core::kSlotPage == e.index)
					upperHeld_ = -1;
				if (!e.down) {  // (lot2012 core2) ORAGE's page: the go of a tap, or of a hold with no LIVE FX
					const int g = orageGo_.release(e.index, core::kSlotPage);
					if (g >= 0 && g < core::kSlots && slots_[g] && core::Registry::get().contains(slots_[g]) && orageLink())
						setFocus(slots_[g]);
				}
				// (2026-11-18) ORAGE's own button held, on its page: the next machine's
				// button opens that machine's deck there instead of going to it.
				if (e.down && s < core::kSlots && slots_[s] && slots_[s] == focused_ && orageLink() && !muteHeld_ && !soloHeld_)
					orageHold_.press(e.index, orageOpenBefore);
				else if (!e.down)
					orageHold_.release(e.index);
				// On the console: held = that machine's LIVE page (core/Live.hpp).
				if (!e.down && live_.held >= 0 && live_.held % core::kSlotPage == e.index)
					live_.slotButton(live_.held, false, false);
				else if (e.down && pages_.page == Overlay::FaderWall && !muteHeld_ && !soloHeld_ && s < core::kSlots)
					live_.slotButton(s, true, slots_[s] && core::Registry::get().contains(slots_[s]) && slots_[s]->liveHas());
				break;
			}
			case PushEvent::Type::Button:
				onButton(e.button, e.down);
				break;
			case PushEvent::Type::Encoder:
				onEncoder(e);
				break;
			case PushEvent::Type::EncoderTouch:
				if (e.down && e.encoder == Encoder::E8)
					rackLib_.touch();  // (lot2012 retourA) a finger on encoder 8: the rack's LIBERTE reads the true dose again
				if (e.encoder == Encoder::Tempo && !e.down)
					clockGesture_ = -1;  // (corrjeu) its next turn is another entry of Undo
				if (e.encoder == Encoder::Tempo || e.encoder == Encoder::Swing)
					bpmShowUntil_ = now_ + kBpmShowSeconds;
				else if (e.encoder != Encoder::Master && pages_.page == Overlay::None) {
					// ORAGE's page: a finger on an encoder that plays a machine is not ORAGE's.
					if (!orageTouch(static_cast<int>(e.encoder), e.down))
						forward(e);
				}
				else if (pages_.page == Overlay::FaderWall && e.down && (muteHeld_ || soloHeld_) && coreWall() && !dev_.open && !inView_
				         && volume::sendsFirstBus(volPage_) >= 0 && static_cast<int>(e.encoder) < volume::kBank)
					sendFlag(coreBase() + static_cast<int>(e.encoder), volume::sendsFirstBus(volPage_) + (shift_ ? 1 : 0), soloHeld_ && !muteHeld_);  // (corr2 console, A10)
				else if (pages_.page == Overlay::FaderWall && !e.down)
					undo_.endGesture();  // the console's Undo: the gesture of that encoder is over
				// The finger keeps its knob (core/PlayDeck.hpp): the Session page and
				// the console; a finger let go after the page changed still counts.
				if (e.encoder != Encoder::Master && static_cast<int>(e.encoder) < core::kDeckEncoders
				    && !macroTouch(static_cast<int>(e.encoder), e.down))  // (2026-11-05) wave 3: RACK MACRO
					deckTouchEvent(static_cast<int>(e.encoder), e.down);
				break;
			case PushEvent::Type::PadDown:
			case PushEvent::Type::PadUp:
			case PushEvent::Type::PadPressure:
			case PushEvent::Type::ChannelPressure:
			case PushEvent::Type::LowerButton:
			case PushEvent::Type::SceneButton:
				// (2026-11-18, fix4) Pressed while the machine had the Push, let go
				// over a page of Core: the release is the machine's (livecore::owedToMachine).
				// (lot2012 verif) on a machine's page and on Scales (the charter: any page
				// but Session); not on the console, where a machine's button held + a scene
				// is that machine's scene (core/Live.hpp), as before.
				if (e.type == PushEvent::Type::SceneButton && pages_.page != Overlay::Session && pages_.page != Overlay::FaderWall
				    && e.index < 8 && (liveUpper_ >= 0 || liveSceneUsed_[e.index]))
					liveScene(e);  // (lot1512 effets) a machine's upper button held + a scene button
				else if (pages_.page != Overlay::None && livecore::owedToMachine(e, fwdPadHeld_, fwdLowerHeld_, fwdSceneHeld_))
					forward(e);
				else if (pages_.page == Overlay::FaderWall)
					wallEvent(e);
				else if (pages_.page == Overlay::Mood)
					moodEvent(e);
				else if (pages_.page == Overlay::Session && setsView_)
					setsEvent(e);  // (v3-live) the SETS page
				else if (pages_.page == Overlay::Session)
					sessionEvent(e);
				else {
					if (e.type == PushEvent::Type::PadDown)
						lastStrike_ = now_;
					// The pressure burst of the strike itself never reaches the instrument:
					// it opened filters and added chord notes on every hard hit.
					bool pressure = e.type == PushEvent::Type::PadPressure || e.type == PushEvent::Type::ChannelPressure;
					if (!(pressure && now_ - lastStrike_ < kStrikeSeconds))
						forward(e);
				}
				break;
			case PushEvent::Type::Strip:
			case PushEvent::Type::StripTouch:
				// On the Session page the strip is the rack ENERGY (the finger leaving
				// it still reaches the instrument, which may think it held).
				// (corrjeu) the crossfader is let go wherever the finger leaves the strip
				if ((pages_.page == Overlay::Session || (xfade_.touching && !xlXfade_.on && e.type == PushEvent::Type::StripTouch && !e.down)) && xfadeStrip(e))  // (2026-11-05) wave 3: Shift + strip
					break;
				if (pages_.page == Overlay::Session) {
					stage_.onStrip(e, now_);
					if (e.type == PushEvent::Type::StripTouch && !e.down)
						forward(e);
				}
				else
					forward(e);
				break;
			case PushEvent::Type::Pedal:
				// TODO(verify): the two footswitch jacks, never tried on the device.
				// Pedal 2 is the Record button, under the foot; pedal 1 goes to the
				// focused instrument, which holds its latch while the foot is down.
				// (2026-11-05) Over a page of Core the foot still reaches the machine
				// (a deliberate gesture: the buttons of the hand no longer do).
				if (e.index == 1 && pages_.page == Overlay::None)
					onButton(push::Button::Record, e.down);
				else if (e.index == 1)
					forward(PushEvent::buttonPress(push::Button::Record, e.down));
				else {
					pedalHeld_ = e.down;
					forward(e);
				}
				break;
			default:
				break;
		}
	}

	/// (corr surface, B18) A button that works held, pressed and let go alone over
	/// a page of Core (the machine's own page says its own): two seconds of how.
	bool heldAloneUsed_ = false;
	void heldAloneSay(bool down, const char* how) {
		if (down)
			heldAloneUsed_ = false;
		else if (!heldAloneUsed_ && pages_.page != Overlay::None)
			say("%s", how);
	}
	void onButton(push::Button b, bool down) {
		if (b == push::Button::New)
			newDown_ = down;  // (corr2 genres, N3)
		// (lot 0812I session2) Shift + New held, New let go on another page: no
		// longer held (back on Session, a pad launches again).
		if (b == push::Button::New && !down && !pages_.up(Overlay::Session))
			rackNewHeld_ = false;
		switch (b) {
			// (2026-11-05) CONCERT MODE: stopping the music takes Shift or half a
			// second (core/LiveCore.hpp); starting it, or Stop with the clock
			// stopped (back to bar 1), is at once.
			case push::Button::Play:
			case push::Button::Stop: {
				// (lot 0812C live, ANALYSE_0712 D4) PANIC: Delete held + Stop held
				// one second (never by a slip of one finger): see panicNow().
				if (b == push::Button::Stop && (deleteHeld_ || panicHoldFrom_ >= 0.0)) {
					if (down && deleteHeld_) {
						panicHoldFrom_ = now_;
						say("PANIC: hold Delete + Stop 1 s");
					}
					else if (!down)
						panicHoldFrom_ = -1.0;
					break;
				}
				if (b == push::Button::Play && down && panic_ && running_) {  // (lot 0812C live) the sound back
					panic_ = false;
					say("PANIC over: the sound is back");
				}
				int w = b == push::Button::Play ? livecore::TransportGuard::PLAY : livecore::TransportGuard::STOP;
				if (!down)
					guard_.release(w);
				else if (guard_.press(w, shift_, concert_ && running_, now_) == livecore::TransportGuard::NOW)
					transportAct(w);
				else
					say("HOLD TO STOP  (or Shift + %s)  CONCERT MODE: Push Core's menu", w == livecore::TransportGuard::PLAY ? "Play" : "Stop");
				break;
			}
			// (2026-11-19, REANALYSE4 console) LOUD: Shift + Master = MATCH; Master
			// held = its line, and the Master encoder its TARGET.
			case push::Button::Master:
				masterBtn_ = down;
				loud_.watch = down;
				if (down && shift_)
					loudMatch();
				break;
			case push::Button::TapTempo:
				tapDown_ = down;  // (lot2012 mesure) held + TEMPO = the meter
				if (down && !tapTempoGesture()) {  // (lot 0812I session2) Shift = half; Shift + New held = the genre's
					tempoRamp_.cancel();  // (2026-11-05) wave 3: the hand wins over a scene's ramp
					tapTempo();
				}
				break;
			case push::Button::Metronome:
				if (down)
					params[METRO_PARAM].setValue(params[METRO_PARAM].getValue() > 0.5f ? 0.f : 1.f);
				break;
			case push::Button::Note:
				// Back to the instrument: a page that is up closes; with none up,
				// the machine comes back to its first page of controls.
				if (down) {
					if (pages_.page == Overlay::FaderWall && refView_.load())
						refViewOff();  // (lot 1212 jointures) the REF view: back to the faders
					else if (pages_.page == Overlay::FaderWall && inView_)
						inputViewOff();  // (lot 0812H entree) the INPUT view: back to the faders
					else if (pages_.page == Overlay::FaderWall && dev_.open)
						dev_.open = false;  // (volume2) Device in Volume: back to the faders
					else if (pages_.page != Overlay::None)
						closePage();
					else {
						// ORAGE's page: the encoders back to ORAGE (core/LiveLanes.hpp).
						if (orageOn_ >= 0 && orageLink()) {
							orageOn_ = -1;
							say("ENCODERS > ORAGE");
						}
						deviceHome();
						// The play page of a machine that has several (FORET).
						forward(PushEvent::buttonPress(b, true));
					}
				}
				break;
			// TODO(verify): Session (CC 51) and Device (CC 110), never pressed on
			// the device. The numbers are those of Ableton's script (push/Push1.hpp).
			case push::Button::Session:
				// Shift + Session: EVERYBODY ON THE BAR, for the scenes of the rack.
				if (shift_) {
					if (down) {
						std::atomic<bool>& onBar = core::Registry::get().sceneOnBar;
						bool on = !onBar.load(std::memory_order_relaxed);
						onBar.store(on, std::memory_order_relaxed);
						say(on ? "EVERYBODY ON THE BAR: ON   a scene lands on the next bar for every machine"
						       : "EVERYBODY ON THE BAR: off   each machine changes on its own boundary");
					}
				}
				else {
					if (down && macro_.learning >= 0)  // (2026-11-05) wave 3: LEARN of a macro done
						macroLearnOff();
					overlayButton(Overlay::Session, down);
				}
				break;
			case push::Button::Device:
				// On the Session page (it did nothing there): the encoders play the
				// machine chosen or the rack (core/PlayDeck.hpp).
				// (2026-11-03) A finger on an encoder of page 2 (LIVE 9-16): LEARN for it.
				// (2026-11-05) wave 3: from the rack view, the RACK MACRO page (macroDevice()).
				if (down && pages_.page == Overlay::Session && !macroDevice() && !deckLearn(sessionDeck_))
					sessionDeckView();
				// (2026-11-20, volume2) On Volume (Core's channels): Device in Volume,
				// again = the next sub-page of its tab (Shift: the one before).
				else if (down && pages_.page == Overlay::FaderWall && coreWall()) {
					inputViewOff();  // (lot 0812H entree) from the INPUT view: Device
					if (!dev_.open) {
						dev_.open = true;
						dev_.insert = false;
					}
					else if (shift_ && !dev_.insert)
						dev_.sub[dev_.tab] = (dev_.sub[dev_.tab] + volume::kTabSubs[dev_.tab] - 1) % volume::kTabSubs[dev_.tab];
					else
						dev_.next();
				}
				else if (down && pages_.page == Overlay::None && orageLink() && deckLearn(orageDeck_))
					break;
				else if (down && pages_.page != Overlay::Session) {
					// (2026-11-05) On Volume and Scales: the page closes, the machine's Device.
					if (pages_.page != Overlay::None)
						closePage();
					deviceButton(shift_);
				}
				break;
			// TODO(verify): Browse (CC 111), never pressed on the device. The list
			// is the focused instrument's (core/Browse.hpp); with a page of Core
			// up (Volume, Scales, Session) nobody would see it: a press is dropped
			// (the release always goes, so that a list held open closes).
			// (2026-11-05) With a page of Core up, Browse closes it and opens the
			// machine's list (as Note, then Browse): never a press thrown away.
			case push::Button::Browse:
				if (down && pages_.page != Overlay::None)
					closePage();
				forward(PushEvent::buttonPress(b, down));
				break;
			case push::Button::Volume:
				// (lot 1212 jointures) In the REF view: back to the faders.
				if (down && pages_.page == Overlay::FaderWall && refView_.load()) {
					refViewOff();
					volumeSwallow_ = true;
					break;
				}
				// (lot 0812H entree) In the INPUT view: back to the faders.
				if (down && pages_.page == Overlay::FaderWall && inView_) {
					inputViewOff();
					volumeSwallow_ = true;
					break;
				}
				// (2026-11-20, volume2) In Device: back to the faders (the page stays).
				if (down && pages_.page == Overlay::FaderWall && dev_.open) {
					dev_.open = false;
					volumeSwallow_ = true;
					break;
				}
				if (!down && volumeSwallow_) {
					volumeSwallow_ = false;
					break;
				}
				// (2026-11-18, fix4) Opened: on the bank where the machine on the
				// Push is heard, until a bank was chosen by hand (wall::openBank).
				// (volume2) Core's banks too: 1-8 or 9-16.
				if (down && pages_.page != Overlay::FaderWall && focused_) {
					console_.bank = wall::openBank(wallBanks(), console_.bank, bankByHand_, routeOf(rowFocus()));
					wall::Route fr = routeOf(rowFocus());
					if (fr.kind == wall::Route::Core)
						mixSel_ = fr.channel;  // the machine on the Push is the one Device shows
				}
				overlayButton(Overlay::FaderWall, down);
				break;
			case push::Button::Scales:
				// (2026-11-05) wave 3: a scene held on Session + Scales = its KEY & TEMPO.
				if (down && pages_.up(Overlay::Session) && stage_.menu.held()) {
					openSceneMood(stage_.menu.scene);
					break;
				}
				overlayButton(Overlay::Mood, down);
				break;
			// (2026-11-19, MIX) Pressed for the machine, let go over a page of
			// Core: the release is the machine's too (its Mute stayed held, and
			// every pad after it muted a track instead of playing).
			case push::Button::Mute:
				muteHeld_ = down;
				heldAloneSay(down, "MUTE: hold + a machine's button");
				if (pages_.page == Overlay::None || (!down && fwdButtonHeld_[static_cast<uint8_t>(b)]))
					forward(PushEvent::buttonPress(b, down));
				break;
			case push::Button::Solo:
				soloHeld_ = down;
				heldAloneSay(down, "SOLO: hold + a machine's button");
				if (pages_.page == Overlay::None || (!down && fwdButtonHeld_[static_cast<uint8_t>(b)]))
					forward(PushEvent::buttonPress(b, down));
				break;
			case push::Button::Shift:
				shift_ = down;
				forward(PushEvent::buttonPress(b, down));
				break;
			case push::Button::Select:
				// Held: the focused instrument names its buttons on the display.
				selectHeld_ = down;
				forward(PushEvent::buttonPress(b, down));
				break;
			case push::Button::Left:
				// (corr console, A2) Mute / Solo held + an arrow: the page of the machines
				// (1-8 / 9-16), even when the machine takes the arrows.
				if (down && (muteHeld_ || soloHeld_) && pages_.page != Overlay::FaderWall) {
					slotPage_ = 0;
					break;
				}
				// (2026-11-03) Shift + Left / Right on a deck: LIVE 1-8 / 9-16 (core/PlayDeck.hpp).
				// (2026-11-04) Not when the machine has the arrows (its Shift = the first page).
				if (down && shift_ && !machineArrows() && deckPageButton(0))
					break;
				if (machineArrows() || (!down && fwdButtonHeld_[static_cast<uint8_t>(b)])) {
					forward(PushEvent::buttonPress(b, down));  // (2026-11-04) the pages of the steps in Clip
					break;
				}
				if (down && scaleArrow(b))  // (GAMMES) the pages of scales
					break;
				if (down && pages_.page == Overlay::FaderWall && coreWall())
					volumeArrow(-1);  // (2026-11-20, volume2) the pages, or Device's machine / bus
				else if (down && pages_.page == Overlay::FaderWall && mindMeld()) {
					console_.bank = wallBanks().step(console_.bank, -1);
					bankByHand_ = true;  // (fix4) the wall stays on the bank chosen
				}
				else if (down && pages_.page == Overlay::Session && sessionPages() > 1) {
					session_.step(-1);
					slotPage_ = session_.page() > 0 && hasSecondPage() ? 1 : 0;  // (2026-11-05) the row follows
				}
				else if (down)
					slotPage_ = 0;
				break;
			case push::Button::Right:
				if (down && (muteHeld_ || soloHeld_) && pages_.page != Overlay::FaderWall) {  // (corr console, A2)
					if (hasSecondPage())
						slotPage_ = 1;
					break;
				}
				if (down && shift_ && !machineArrows() && deckPageButton(1))
					break;
				if (machineArrows() || (!down && fwdButtonHeld_[static_cast<uint8_t>(b)])) {
					forward(PushEvent::buttonPress(b, down));  // (2026-11-04) the pages of the steps in Clip
					break;
				}
				if (down && scaleArrow(b))  // (GAMMES) the pages of scales
					break;
				if (down && pages_.page == Overlay::FaderWall && coreWall())
					volumeArrow(1);  // (2026-11-20, volume2)
				else if (down && pages_.page == Overlay::FaderWall && mindMeld()) {
					console_.bank = wallBanks().step(console_.bank, 1);
					bankByHand_ = true;  // (fix4) the wall stays on the bank chosen
				}
				else if (down && pages_.page == Overlay::Session && sessionPages() > 1) {
					session_.step(1);
					slotPage_ = session_.page() > 0 && hasSecondPage() ? 1 : 0;  // (2026-11-05) the row follows
				}
				else if (down && hasSecondPage())
					slotPage_ = 1;
				break;
			case push::Button::Up:
				if (down && shift_ && pages_.page == Overlay::Session)  // (2026-11-05) wave 4: the page of scenes
					scenePageStep(-1);
				else if (down)
					focusStep(-1);
				break;
			case push::Button::Down:
				if (down && shift_ && pages_.page == Overlay::Session)  // (2026-11-05) wave 4
					scenePageStep(1);
				else if (down)
					focusStep(1);
				break;
			case push::Button::Undo:
				// On the bank of Core's own channels, Undo is the console's
				// (Shift + Undo = redo); elsewhere the instrument's, as before.
				// (The release always goes: a press held from before is let go.)
				// The pins of the encoders (core/PlayDeck.hpp) are in the page's Undo,
				// in the order of the gestures.
				// (corr flux F2, T48) SETS page: Shift + Undo = the set of before (what
				// played before the last recall, kept in sets\.trash), at once.
				if (down && pages_.page == Overlay::Session && setsView_ && shift_)
					setsBefore();
				else if (down && pages_.page == Overlay::Session && macroView_)  // (2026-11-05) wave 3: the macros'
					macroUndo(shift_);
				// (lot 0812C, genrack) Right after a GEN / MUTATE / ANCHOR of the rack:
				// the rack's Undo (each machine it touched, its own Undo).
				else if (down && pages_.page == Overlay::Session && !shift_ && rackTouched_.armed)
					rackUndo();
				// (corr2 surface, S9 / G17) on Volume, the machine shown first when its last gesture
				// is newer than the console's (a GEN of 5 s ago over a fader of 10 minutes ago)
				else if (down && pages_.page == Overlay::FaderWall && focused_ && undoPick_.machineFirst()) {
					forward(PushEvent::buttonPress(b, down));
					say("%s: the machine's (newer)", shift_ ? "REDO" : "UNDO");
				}
				else if (down && pages_.page == Overlay::FaderWall && (coreWall() || deckCanUndo(consoleDeck_, shift_)))
					consoleDeckUndo(shift_);
				// On the Session page, the edits of the scenes first (Shift = redo);
				// (2026-11-05) with none to take back: nothing (it no longer reaches
				// the machine behind the page, unseen).
				else if (down && pages_.page == Overlay::Session
				         && ((shift_ ? mapUndo_.canRedo() : mapUndo_.canUndo()) || deckCanUndo(sessionDeck_, shift_)))
					sessionDeckUndo(shift_);
				// (2026-11-05) Scales: the key before (Shift = again).
				// (corr surface, B15) with no key to take back: the machine's Undo, as on Volume.
				else if (down && pages_.page == Overlay::Mood && (shift_ ? keys_.undo.canRedo() : keys_.undo.canUndo()))
					keyUndo(shift_);
				// ORAGE's page: its pins, when they are the last gesture; else ORAGE's, as before.
				else if (down && pages_.page == Overlay::None && orageLink() && deckCanUndo(orageDeck_, shift_) && orageDeckUndo(shift_))
					break;
				// (corr surface, B15) Over Volume and Scales, nothing of the page to take back:
				// the Undo of the machine shown (it says what it took back).
				else if (down && (pages_.page == Overlay::FaderWall || pages_.page == Overlay::Mood)) {
					forward(PushEvent::buttonPress(b, down));
					say("%s: the machine's", shift_ ? "REDO" : "UNDO");
				}
				else if (down && pages_.page != Overlay::None)
					say("UNDO: nothing to take back here   (the machine's: Note, then Undo)");
				else if (down || fwdButtonHeld_[static_cast<uint8_t>(b)])
					forward(PushEvent::buttonPress(b, down));
				break;
			case push::Button::PanSend:  // (2026-11-05) held = ORAGE from anywhere (core/OrageOverlay.hpp)
				overlayPress(down);
				break;
			case push::Button::Delete:
			case push::Button::Duplicate:
				// Held on the Session page with a scene button: the scenes of the rack
				// (sessionEvent()). They still reach the instrument, as before.
				if (b == push::Button::Delete) {
					deleteHeld_ = down;
					// A scene button already held, then Delete: that scene is reset.
					// (2026-11-13, r1) On Delete's release, not its press: New in
					// between = Delete + New, its machines back to their anchors, and
					// the scene is not reset (transition::DeleteHold). The press of
					// the scene is taken back at once, as the reset did.
					if (down && pages_.page == Overlay::Session && stage_.menu.held()) {
						fillSession();
						stage_.editHeld(session_);
						pressTakenBack();  // (lot 0812, A2)
						deleteHold_.down(stage_.menu.scene);
					}
					else if (!down) {
						int n = deleteHold_.up(pages_.page == Overlay::Session);  // (r2 B6) not after another page
						if (n >= 0) {
							fillSession();
							resetScene(n);
						}
					}
				}
				else {
					// (2026-11-05) Duplicate + one scene, let go without a second one:
					// that scene = what plays now (the same meaning as on the machines).
					if (!down && duplicateFrom_ >= 0 && !pasted_ && (pages_.up(Overlay::Session) || pages_.up(Overlay::FaderWall))) {
						saidOnWall_ = pages_.up(Overlay::FaderWall);
						snapshotScene(duplicateFrom_, duplicateLinks_);
						saidOnWall_ = false;
					}
					duplicateHeld_ = down;
					duplicateFrom_ = -1;
					duplicateLinks_ = false;
					pasted_ = false;
				}
				// (2026-11-05) Over a page of Core they are the page's (the release of
				// a press the machine had still reaches it).
				if (pages_.page == Overlay::None || (!down && fwdButtonHeld_[static_cast<uint8_t>(b)]))
					forward(PushEvent::buttonPress(b, down));
				break;
			// (2026-11-05) The rack FILL: Accent held on the Session page or the
			// console (every machine's onRackFill); elsewhere the machine's Accent.
			case push::Button::Accent:
				if (down && (pages_.up(Overlay::Session) || pages_.up(Overlay::FaderWall)))
					rackFill(true);
				else if (!down && fillHeld_)
					rackFill(false);
				else if (pages_.page == Overlay::None || (!down && fwdButtonHeld_[static_cast<uint8_t>(b)]))
					forward(PushEvent::buttonPress(b, down));
				break;
			default:
				if ((b == push::Button::In || b == push::Button::Out) && twinButton(b, down))
					break;  // (2026-11-05) wave 3: twin row
				if (core::isForwardedButton(b))
					forwardOverPage(b, down);
				break;
		}
	}

	// --- the buttons over a page of Core (2026-11-05) ---------------------------------
	/// A forwarded button while Session, Volume or Scales is up: a button
	/// either is lit and acts, or is dark and does nothing (charter, live 12).
	/// Clip, Track, Add Effect close the page and go to the machine in that
	/// mode; Repeat stays the machine's (a roll from the Session page); Shift
	/// and Select as before; User on the Session page with a scene held = that
	/// scene's NAME; the others do nothing there (dark).
	void forwardOverPage(push::Button b, bool down) {
		if (pages_.page == Overlay::None) {
			forward(PushEvent::buttonPress(b, down));
			return;
		}
		switch (b) {
			case push::Button::Repeat:
				// (lot 1212 jointures) On Volume (Core's channels): VOICE FX while held
				// (core/VoiceFx.hpp); elsewhere the machine's, as before.
				if (pages_.up(Overlay::FaderWall) && coreWall() && !refView_.load() && (down || voiceHeld_)) {
					voiceHeld_ = down;
					if (down)
						say("VOICE FX: a pad = its channel  CUT STUT 1/4..1/32 THROW DUB");
					else
						voiceFx_.release();
					return;
				}
				forward(PushEvent::buttonPress(b, down));
				return;
			case push::Button::Shift:
			case push::Button::Select:
				forward(PushEvent::buttonPress(b, down));
				return;
			case push::Button::Clip:
			case push::Button::Track:
			case push::Button::AddEffect:
				// (2026-11-12) On the bank of Core's channels: the selected channel's
				// insert (INSERT, again INSERT 2), as Add Effect on a machine.
				if (b == push::Button::AddEffect && pages_.up(Overlay::FaderWall) && coreWall()) {
					// (lot 0812H entree) Shift + Add Effect: the INPUT view (tuner, IN GAIN)
					// of a channel with a cable in; Add Effect alone leaves it.
					if (down && shift_) {
						inputViewToggle();
						return;
					}
					if (down && inView_)
						inputViewOff();
					if (down) {  // (volume2) Device in Volume, the channel's insert
						if (!dev_.open || !dev_.insert) {
							grpIns_ = groupPage() ? grpShown_ : -1;  // (corr console, A16) from GROUP: the group's insert
							dev_.open = true;
							dev_.insert = false;
						}
						dev_.addEffect();
					}
					return;
				}
				if (down)
					closePage();
				forward(PushEvent::buttonPress(b, down));
				return;
			// (2026-11-20, volume2) Octave Up / Down on Volume: the banks (Core's
			// channels 1-8 / 9-16, a MindMeld's tracks when it is piloted).
			case push::Button::OctaveUp:
			case push::Button::OctaveDown:
				if (pages_.up(Overlay::FaderWall)) {
					if (down) {
						wall::Banks bk = wallBanks();
						int was = bk.clamp(console_.bank);
						console_.bank = bk.step(was, b == push::Button::OctaveUp ? 1 : -1);
						bankByHand_ = true;
						if (console_.bank == was)
							say(bk.count() > 1 ? "BANK: no more that way" : "BANK 1-8 only: channels 9-16 come with a ninth machine");
						else {
							char nm[24];
							wall::bankName(nm, sizeof(nm), bk, console_.bank, console_.tracks());
							say("BANK %s   (Octave Up / Down)", nm);
							if (coreWall())
								mixSel_ = bk.coreFirst(console_.bank) + mixSel_ % volume::kBank;
						}
					}
					return;
				}
				break;
			case push::Button::New:  // (2026-11-13, ultime) a scene held + New: the rack's MUTATE / GEN / ANCHOR
				// (lot1512 effets) A machine's INSERT page on the display, a finger on
				// encoder 1 + New: DICE that insert (in the family shown), its Undo.
				if (pages_.page == Overlay::None && (newTaken_ || (down && encTouched_[0] && !shift_ && machineInsertDice()))) {
					newTaken_ = down;
					return;
				}
				// (corr console, A10, A12) On the INSERT page of Volume: New = DICE
				// INSERT, Shift + New = the VOICE / GUITAR chain (again = the other).
				if (pages_.page == Overlay::FaderWall && coreWall() && dev_.open && dev_.insert) {
					if (down)
						insertDice(shift_, encTouched_[0]);  // (lot1512 effets) a finger on encoder 1: its family
					return;
				}
				// (corr2 console, A9, U14) The INPUT view of an input (Shift + Add Effect):
				// Shift + New = the chain on it, in 2 gestures (Undo of the console takes it back).
				if (pages_.page == Overlay::FaderWall && inView_ && shift_) {
					if (down)
						insertDice(true);
					return;
				}
				if (pages_.up(Overlay::Session)) {
					// Delete + a scene stays the reset of that scene: Delete + New (no
					// scene held) = the machines of the scene launched last, back to
					// their anchors.
					// (2026-11-13, r1) The scene held is not launched by its press
					// (its machines' GEN would land in the pattern they leave on the
					// bar): New is an edit of the hold. A scene held + Delete + New:
					// the anchors, and that scene is not reset on Delete's release.
					if (down && stage_.menu.held()) {
						deleteHold_.takeForNew();
						fillSession();
						stage_.editHeld(session_);
						pressTakenBack();  // (lot 0812, A2)
						rackGenScene(stage_.menu.scene);
					}
					else if (down && deleteHeld_ && deleteHold_.scene >= 0)
						rackGenScene(deleteHold_.takeForNew());  // the scene let go before New
					else if (down && deleteHeld_ && session::validScene(rackScene_))
						rackGenScene(rackScene_);
					// (lot 0812C, genrack) Shift + New held (no scene): the pads = the
					// style of the rack (rows 1-5: the 35 genres) and the 8 last GEN (row 8).
					else if (down && shift_) {
						rackNewHeld_ = true;
						rackNewUsed_ = false;
						sessionSay("RACK STYLE %s: a pad = a genre", core::rackgen::genreName(rackGenre_));
					}
					else if (!down && rackNewHeld_) {
						rackNewHeld_ = false;
						if (!rackNewUsed_)
							sessionSay("SCENE held + Shift+New = GEN");  // (corrjeu) alone it draws nothing: what does
					}
					else if (down && macroView_)
						macroDicePress();  // (lot2012 core2) RACK MACRO: New = DICE of the macros, on the bar
					else if (down)
						say("NEW: scene+New=MUTATE +Shift=GEN Del+New=back Shift+New+pad=STYLE");
					return;
				}
				break;
			case push::Button::User:
				if (down && pages_.up(Overlay::Session) && macroView_ && macroTouched() >= 0) {  // (2026-11-05) wave 3
					openMacroName(macroTouched());
					return;
				}
				if (down && pages_.up(Overlay::Session) && stage_.menu.held()) {
					openSceneName(stage_.menu.scene);
					return;
				}
				if (down && pages_.up(Overlay::Session)) {  // (v3-live) the SETS page, again = back
					setsToggle();
					return;
				}
				break;
			// (2026-11-14, r2) MOD (Add Track) held on the RACK MACRO page: a macro's
			// encoder = the depth of the RACK LFO on it.
			case push::Button::AddTrack:
				// (corr2 flux F4, F5) On Core's console: held = Core's routes, tapped = MOD:ALL of Core.
				if (!down && coreModHeld_) {
					coreModHeld_ = false;
					if (!coreModUsed_) {
						coreModList_ = !coreModList_;
						coreModFirst_ = 0;
					}
					return;
				}
				if (down && pages_.page == Overlay::FaderWall && coreWall()) {
					coreModHeld_ = true;
					coreModUsed_ = false;
					coreModSrc_ = core::MSRC_LFO2;
					say("MOD held: pad of the top row = source, turn = route (LFO 2)");
					return;
				}
				if (!down && macroModHeld_) {
					macroModHeld_ = false;
					return;
				}
				if (down && pages_.up(Overlay::Session) && macroView_) {
					macroModHeld_ = true;
					sessionSay("MOD held: a macro's encoder = its RACK LFO depth (MASTER+ 6-8: LFO)");
					return;
				}
				break;
			// (2026-11-05) wave 3: Shift + Record on Session = record the set (again = stop).
			case push::Button::Record:
				if (pages_.up(Overlay::Session) && setsView_) {  // (v3-live) SETS: Record = the live to WAV
					if (down)
						toggleRecording();
					return;
				}
				if (pages_.up(Overlay::Session)) {
					if (down && shift_)
						toggleRecording();
					else if (down)
						arrangeButton();  // (reanalyse 4, manques) Record alone: ARRANGE
					return;
				}
				break;
			default: break;
		}
		if (!down) {
			if (fwdButtonHeld_[static_cast<uint8_t>(b)]) {
				if (b == push::Button::User && focused_)
					focused_->userDrop.store(true, std::memory_order_relaxed);
				forward(PushEvent::buttonPress(b, down));  // a press the machine had before the page came
			}
			return;
		}
		if (b == push::Button::User && pages_.up(Overlay::Session))
			say("USER: a scene held + User = its name   (the bank: Note, then User)");
		else
			say("%s: on the machine   (Note = back to it)", push::buttonName(b));
	}
	/// (2026-11-13, ultime) A scene held + New on the Session page: every
	/// machine scene `n` plays MUTATEs (New), GENs (Shift + New) or goes back
	/// to its anchor (Delete + New), each as its own New does it (its moment,
	/// its Undo). Each machine once, its own dice.
	/// (lot 0812C, genrack, ANALYSE_0712 C1-C2) In the style of the rack; the
	/// machines KEPT left alone; a scene that does not play is written, not
	/// launched (GEN into its patterns; the scene that plays: as before, on
	/// the bar); RACINE, SPORE and CHANT after FORET and CANOPEE; the seed
	/// shown and kept in the history; Undo right after = the rack's Undo.
	/// (lot 0812F, scenes) The seed of a GEN of the rack: its four digits
	/// (shown, given back by hand), or the one given back (Shift + New held +
	/// encoders 1-4), once.
	void rackGenScene(int n) {
		rackSeed_ = core::rackgen::nextSeed(rackSeed_);
		const int what = core::rackGenGesture(shift_, deleteHeld_);
		uint32_t seed = core::rackgen::gestureSeed(rackSeed_);
		const bool byHand = what == core::RACKGEN_GEN && rackSeedPin_;  // (corr2 melodie, M2)
		if (what == core::RACKGEN_GEN && rackSeedPin_) {
			seed = rackSeedPin_;
			rackSeedPin_ = 0;
		}
		core::seedlaw::rackGen(seed, byHand);  // (corr2 melodie, M2) a seed given back: the machines' first draw law
		rackDo(what, n, seed, rackGenre_, true, rackTarget_);
	}
	void rackDo(int what, int n, uint32_t seed, int genre, bool remember, int target = core::rackgen::T_ALL) {
		namespace rg = core::rackgen;
		fillSession();
		int cols[session::kMaxColumns];
		int k = session_.playersOf(n, cols);
		Instrument* done[session::kMaxColumns] = {};
		int seen = 0, asked = 0, without = 0, kept = 0, live = 0, givers = 0, off = 0;
		const char* bare = nullptr;  // (corrjeu)
		if (what != core::RACKGEN_GEN) {
			genre = rg::kOwn;
			target = rg::T_ALL;
		}
		rackFollow_.clear();
		rackTouched_.begin(what);
		// (lot 0812F, scenes) The kick of that scene: FORET (the publisher of the
		// kick) is asked for its pattern of scene n when it is not the one it
		// plays; RACINE and SPORE written into scene n read it (core::KickPattern).
		if (what == core::RACKGEN_GEN) {
			const int64_t kicker = core::KickPattern::get().owner();
			int kp = -1;
			for (int j = 0; j < k && kicker >= 0; j++) {
				const int i = cols[j];
				if (!sessionOwner_[i] || sessionOwner_[i]->id != kicker)
					continue;
				const core::PatternLink* l = session_.columns[i].link;
				const int t = session_.target(i, n).pattern;
				kp = l && t >= 0 && t != l->current.load(std::memory_order_relaxed) ? t : -1;
			}
			core::KickPattern::get().askScene(kicker, kp);
		}
		// (lot 0812F, scenes) Those that read others, written into scene n: asked
		// after the others (the kick of the scene published first).
		RackGenAsk later[session::kMaxColumns];
		int nLater = 0;
		for (int j = 0; j < k; j++) {
			const int i = cols[j];
			Instrument* inst = sessionOwner_[i];
			bool dup = !inst;
			for (int d = 0; d < seen && !dup; d++)
				dup = done[d] == inst;
			if (dup)
				continue;
			done[seen++] = inst;
			if (!inst->rackGenHas()) {
				without++;
				continue;
			}
			if (rackKeep_.has(inst->id)) {
				kept++;
				continue;
			}
			// (corrjeu) A machine with nothing to draw with (GRAINE without a sample) is left, and said.
			if (const char* need = what == core::RACKGEN_ANCHOR ? nullptr : inst->rackBare.load(std::memory_order_relaxed)) {
				if (!bare)
					bare = need;
				continue;
			}
			// The pattern the scene asks of it: what it plays = in place (on the
			// bar, as before); another = written there at once, not launched.
			const session::View::Target t = session_.target(i, n);
			const core::PatternLink* l = session_.columns[i].link;
			const int current = l ? l->current.load(std::memory_order_relaxed) : -1;
			int pattern = -1;
			if (t.pattern != current) {
				if (what != core::RACKGEN_GEN || !inst->rackIntoHas()) {
					live++;  // it writes only what it plays: the scene that plays is not touched
					continue;
				}
				pattern = t.pattern;
			}
			// (lot 0812F, scenes) The target of the rack: a machine that cannot write it alone is left.
			if (target != rg::T_ALL && !inst->rackTargetCan(target, pattern >= 0)) {
				off++;
				continue;
			}
			const uint32_t ms = rg::machineSeed(seed, inst->id);
			const core::Registry::Ref ref = core::Registry::get().refOf(inst);
			asked++;
			if (what == core::RACKGEN_GEN && pattern < 0 && inst->rackGenPhase() == 1) {
				rg::Follow::Ask a;
				a.ref = ref;
				a.what = what;
				a.seed = ms;
				a.genre = genre;
				a.pattern = -1;
				a.target = target;  // (lot 0812F, scenes)
				if (rackFollow_.add(a))
					continue;
			}
			if (pattern < 0)
				givers++;
			if (pattern >= 0 && inst->rackGenPhase() == 1 && nLater < session::kMaxColumns) {  // (lot 0812F, scenes)
				RackGenAsk& a = later[nLater++];
				a.ref = ref;
				a.what = what;
				a.seed = ms;
				a.genre = genre;
				a.pattern = pattern;
				a.target = target;
				rackTouched_.add(ref);
				continue;
			}
			rackGenQueue(inst, what, ms, genre, pattern, target);  // (lot 0812C fusion) one a block (live, D5)
			rackTouched_.add(ref);
		}
		for (int j = 0; j < nLater; j++)  // (lot 0812F, scenes) after FORET and CANOPEE
			if (Instrument* inst = core::Registry::get().resolve(later[j].ref))
				rackGenQueue(inst, later[j].what, later[j].seed, later[j].genre, later[j].pattern, later[j].target);
		if (rackFollow_.n > 0) {
			rackFollow_.arm(running_ && givers > 0, transport_.tick.load(std::memory_order_relaxed) - meterOrigin(), core::meter::ticksPerBar(), now_);  // (lot2012 mesure) counted from the meter's origin
			if (rackFollow_.byTick)
				rackFollow_.tick += meterOrigin();
			if (givers == 0)
				rackFollow_.at = now_;  // nobody gives before them: at once
		}
		if (what == core::RACKGEN_GEN && remember && asked > 0) {
			rg::Entry e;
			e.seed = seed;
			e.genre = static_cast<int8_t>(genre);
			e.scene = static_cast<int8_t>(n);
			e.target = static_cast<int8_t>(target);  // (lot 0812F, scenes)
			rackHist_.push(e);
		}
		char label[12], buf[128];
		session::sharedMap().label(n, label, sizeof(label));
		rg::sayTextTarget(what, label, seed, genre, target, asked, kept, live, without, off, buf, sizeof(buf));  // (lot 0812F, scenes)
		if (bare) {  // (corrjeu) line 4 is 68 characters: what is missing comes before the counts it would push out
			const size_t len = std::strlen(buf), add = std::strlen(bare) + 2;
			const size_t at = len + add <= static_cast<size_t>(kDisplayWidth) ? len : static_cast<size_t>(kDisplayWidth) - add;
			std::snprintf(buf + at, sizeof(buf) - at, "  %s", bare);
		}
		sessionSay("%s", buf);
	}
	uint32_t rackSeed_ = 0x2545F491u;
	// (lot 0812C, genrack) The style of the rack (Shift + New held + a pad of
	// rows 1-5: the 35 genres), the machines KEPT (Select + a pad), the 8 last GEN (Shift +
	// New held + a pad of row 8), the followers waiting, the rack's Undo.
	int rackGenre_ = core::rackgen::kOwn;
	// (corr2 surface, S11 / G20) the legend of the 35 genres: the row of the last genre pad
	// touched (-1: the row of the style chosen); the lowest of the three rows shown, which
	// line 4 names (renderSlotLine)
	int rackStyleRow_ = -1;
	int rackStyleLow_ = 0;
	int rackTarget_ = core::rackgen::T_ALL;  // (lot 0812F, scenes) the target of the rack (saved)
	uint32_t rackSeedPin_ = 0;               // (lot 0812F, scenes) a seed given back by hand, for the next GEN (0 none)
	core::rackgen::KeepSet rackKeep_;
	core::rackgen::History rackHist_;
	core::rackgen::Follow rackFollow_;
	core::rackgen::Touched rackTouched_;
	bool rackNewHeld_ = false, rackNewUsed_ = false;
	// (lot 0812I session2) The tempo a pad of genre set last (0: none), and
	// Shift + Tap Tempo's half tempo (on: Shift + Tap again = twice).
	float genreBpmSet_ = 0.f;
	bool halfTempo_ = false;
	// (corr genres, G27 / T37) the swing a pad of genre set last (-1 = none):
	// the next genre may set it while nobody turned it by hand.
	float genreSwingSet_ = -1.f;
	bool genreSwing8Set_ = false;
	// (corr genres, E14 / T34) SWING in eighths (Shift + SWING; saved, absent =
	// sixteenths as before): the "and" late by swing x 4 ticks (machine::swingTicks).
	bool swing8_ = false;
	// (corr2 genres, N3 / U26) New held (the button itself, any page): New +
	// Shift + SWING = the fine turn, 1 % a step (Shift + SWING alone: 8T / 16).
	bool newDown_ = false;
	// (lot2012 mesure) THE RACK'S METER (core/Meter.hpp): Tap Tempo held + TEMPO.
	// Saved in finalJeu (absent = 4/4), in the sets with Core's data; a change
	// while the clock runs waits for the bar line (meterSwitch_).
	core::meter::State meterState_;
	core::meter::Switch meterSwitch_;
	bool tapDown_ = false;
	double meterShowUntil_ = 0.0;
	int64_t meterOrigin() const { return meterState_.origin; }
	/// The clock back to tick 0: the bars count from 0, a meter asked is taken now.
	void meterBackToZero() {
		if (meterSwitch_.asked >= 0)
			meterState_.id = meterSwitch_.asked;
		meterSwitch_.asked = -1;
		core::meter::Switch::reset(meterState_);
		publishMeter();
	}
	void publishMeter() { transport_.meter.store(meterState_.pack(), std::memory_order_relaxed); }
	/// Tap Tempo held + TEMPO: the next meter of the table (left: the one before).
	void meterTurn(int delta) {
		namespace mt = core::meter;
		keepClock(session::SceneMapData::CLOCK_METER, kGestureMeter, "METER");
		int id = meterSwitch_.shown(meterState_);
		id = ((id + (delta > 0 ? 1 : -1)) % mt::kCount + mt::kCount) % mt::kCount;
		meterTo(id);
	}
	void meterTo(int id) {
		namespace mt = core::meter;
		if (running_) {
			meterSwitch_.asked = id;
			say("METER %s   on the next bar", mt::name(id));
		}
		else {
			meterSwitch_.now(meterState_, id, transport_.tick.load(std::memory_order_relaxed));
			publishMeter();
			say("METER %s", mt::name(id));
		}
		meterShowUntil_ = now_ + kBpmShowSeconds;
	}
	// (corr2 genres, N4 / N5, U31) A pad of genre while the clock runs: the
	// style of the rack at once, its swing, SENTIER's style and the tempo's
	// ramp on the next bar line (core/GenreBar.hpp).
	core::rackgen::GenreBar genreBar_;
	/// The followers asked once the first have landed (process()).
	void rackFollowTick() {
		if (!rackFollow_.due(running_, transport_.tick.load(std::memory_order_relaxed), now_))
			return;
		for (int i = 0; i < rackFollow_.n; i++) {
			const core::rackgen::Follow::Ask& a = rackFollow_.ask[i];
			if (Instrument* inst = core::Registry::get().resolve(a.ref)) {
				rackGenQueue(inst, a.what, a.seed, a.genre, a.pattern, a.target);  // (lot 0812C fusion) one a block (live, D5)
				rackTouched_.add(a.ref);
			}
		}
		rackFollow_.clear();
	}
	/// Undo on Session right after a GEN / MUTATE / ANCHOR of the rack: each
	/// machine it touched takes back its own last step (its Undo, as its own
	/// button); the followers not asked yet are not asked.
	void rackUndo() {
		rackFollow_.clear();
		// (lot 0812I session2) The GEN spaced out not gone yet go no more, and
		// those machines are not undone (their last step is not the rack's).
		core::Registry::Ref pending[session::kMaxColumns];
		const int nPending = rackGenCount_;
		for (int k = 0; k < nPending; k++)
			pending[k] = rackGenAsks_[(rackGenHead_ + k) % session::kMaxColumns].ref;
		rackGenCount_ = 0;
		rackGenWait_ = 0;
		int n = 0, idle = 0;
		for (int i = 0; i < rackTouched_.n; i++) {
			bool waiting = false;
			for (int k = 0; k < nPending && !waiting; k++)
				waiting = pending[k] == rackTouched_.ref[i];
			if (waiting)
				continue;
			if (Instrument* inst = core::Registry::get().resolve(rackTouched_.ref[i])) {
				// (lot2012 retourA) Only a machine the rack's gesture really changed
				// takes back its last step: one asked but not reached yet is asked no
				// more; one where it did nothing (no MUTATE / ANCHOR of its own, no
				// anchor yet: Instrument::rackIdle) keeps its own last step.
				if (inst->rackAsk.exchange(core::RACKGEN_NONE, std::memory_order_acq_rel) != core::RACKGEN_NONE)
					continue;
				if (inst->rackDid.load(std::memory_order_acquire) == 0) {
					idle++;
					continue;
				}
				inst->events.push(PushEvent::buttonPress(push::Button::Undo, true));
				inst->events.push(PushEvent::buttonPress(push::Button::Undo, false));
				n++;
			}
		}
		rackTouched_.disarm();
		const char* w = rackTouched_.what == core::RACKGEN_GEN ? "GEN" : rackTouched_.what == core::RACKGEN_ANCHOR ? "ANCHOR" : "MUTATE";
		if (idle > 0)
			sessionSay("UNDO rack %s: %d %s  (%d unchanged)", w, n, n == 1 ? "machine" : "machines", idle);
		else
			sessionSay("UNDO rack %s: %d %s", w, n, n == 1 ? "machine" : "machines");
	}
	/// Select + a pad of a column on Session: that machine KEPT (or not).
	void rackKeepToggle(int col) {
		int i = session_.at(col);
		Instrument* inst = i >= 0 ? sessionOwner_[i] : nullptr;
		if (!inst)
			return;
		bool on = rackKeep_.toggle(inst->id);
		sessionSay(on ? "KEEP %s: rack GEN/MUTATE/ANCHOR leave it" : "%s: rack GEN/MUTATE/ANCHOR again", session_.columns[i].name);  // (lot2012 retourA) the three gestures
	}
	/// Shift + New held on Session (no scene held) + a pad: rows 1-5 the style
	/// of the rack (the lit one again = OFF), row 8 a GEN of the history again.
	/// (corr genres, D19) It said rows 1-2; rows 1-3 played, rows 1-5 now (35 genres).
	void rackStylePad(int row, int col) {
		namespace rg = core::rackgen;
		rackNewUsed_ = true;
		if (row == 7) {
			const rg::Entry* e = rackHist_.at(col);
			if (!e)
				sessionSay("GEN %d of the rack: none yet", col + 1);
			else if (!session::validScene(e->scene))
				sessionSay("GEN %d of the rack: its scene is gone", col + 1);
			else
				rackDo(core::RACKGEN_GEN, e->scene, e->seed, e->genre, false, e->target);
			return;
		}
		if (row == 6) {  // (lot 0812F, scenes) row 7, pads 1-3: the target of the rack
			if (col < rg::T_COUNT) {
				rackTarget_ = col;
				sessionSay(col == rg::T_ALL ? "RACK TARGET ALL: each its own" : "RACK TARGET %s: only that", rg::targetName(col));
			}
			else
				sessionSay("RACK TARGET: row 7, pads 1-3");
			return;
		}
		int g = rg::genreAt(row, col);
		if (g < 0) {
			sessionSay("RACK STYLE: rows 1-5   TARGET: row 7   last GEN: row 8");  // (lot 0812D mental) row 3 MENTAL ACIDCORE; (lot 0812F, scenes) row 7; (corr genres) rows 4-5
			return;
		}
		rackStyleRow_ = row;  // (corr2 surface, S11) the legend shows this row
		rackGenre_ = rackGenre_ == g ? rg::kOwn : g;
		genreBar_.cancel();  // (corr2 genres, N4) the last pad wins
		if (rackGenre_ < 0) {
			rg::styleChosen(rackGenre_);  // (lot 0812F gensons) SENTIER follows it (core/RackStyleNow.hpp)
			sessionSay("RACK STYLE OFF: each machine its own");
			return;
		}
		// (lot 0812I session2) its tempo, unless the player chose one by hand
		const int bpm = rg::genreTempo(rackGenre_);
		// (corr genres, T37) the swing it sets and the scales it proposes (never
		// set), said after the tempo: "RACK STYLE JAZZ 140 BPM 8T 66%  try Old / Bright"
		// (corr2 genres, N3) the swing said where its note falls ("8T 66%")
		bool e8 = false;
		const float sw = rg::genreSwing(rackGenre_, &e8);
		const bool swung = rg::genreSwingFree(params[SWING_PARAM].getValue(), swing8_, genreSwingSet_, genreSwing8Set_)
		                && !(sw <= 0.f && genreSwingSet_ < 0.f);
		const bool tempoFree = bpm > 0 && rg::genreTempoFree(params[BPM_PARAM].getValue(), genreBpmSet_, tempoRamp_.active ? tempoRamp_.to : 0.f);
		const char* hint = rg::genreScaleHint(rackGenre_);
		char more[48] = "";
		if (swung && sw > 0.f) {
			char pl[12];
			core::swingPlaceText(pl, sizeof(pl), sw, e8, true);
			std::snprintf(more, sizeof(more), " %s", pl);
		}
		if (hint[0]) {
			const size_t n = std::strlen(more);
			std::snprintf(more + n, sizeof(more) - n, "  try %s", hint);
		}
		// (corr2 genres, N4 / U31) the clock runs: the style for the next GEN at
		// once, the swing, SENTIER's style and the tempo on the next bar line
		if (running_) {
			genreBar_.ask(rackGenre_, transport_.tick.load(std::memory_order_relaxed));
			if (tempoFree)
				sessionSay("RACK STYLE %s on the bar %d BPM%s", rg::genreName(rackGenre_), bpm, more);
			else
				sessionSay("RACK STYLE %s on the bar  Tap = %d BPM%s", rg::genreName(rackGenre_), bpm, more);
			return;
		}
		genreLand(rackGenre_, false);
		if (tempoFree) {
			if (more[0])
				sessionSay("RACK STYLE %s %d BPM%s", rg::genreName(rackGenre_), bpm, more);
			else
				sessionSay("RACK STYLE %s %d BPM: scene + Shift + New", rg::genreName(rackGenre_), bpm);
		}
		else if (more[0])
			sessionSay("RACK STYLE %s  Tap = %d BPM%s", rg::genreName(rackGenre_), bpm, more);
		else
			sessionSay("RACK STYLE %s: scene+Shift+New  Tap = %d BPM", rg::genreName(rackGenre_), bpm);
	}
	/// (corr2 genres, N4 / N5, U31) What a pad of genre moves in the music,
	/// on the bar line (clock running) or at once (stopped): the style SENTIER
	/// and ECORCE follow, the genre's swing (unless turned by hand), its tempo
	/// (unless chosen by hand) over SONG RAMP's bars, said on Session
	/// ("TEMPO 95 -> 130 in 8 bars") when it glides.
	void genreLand(int g, bool onBar) {
		namespace rg = core::rackgen;
		if (g < 0 || g >= rg::kGenres)
			return;
		rg::styleChosen(g);
		genreSwingGo(g);
		const int bpm = rg::genreTempo(g);
		if (bpm <= 0 || !rg::genreTempoFree(params[BPM_PARAM].getValue(), genreBpmSet_, tempoRamp_.active ? tempoRamp_.to : 0.f))
			return;
		const int from = static_cast<int>(std::lround(params[BPM_PARAM].getValue()));
		const int bars = glideRampBars();
		const bool glide = bars > 0 && running_ && syncMode_.load(std::memory_order_relaxed) == midisync::OFF;
		genreTempoGo(static_cast<float>(bpm));
		if (onBar && from != bpm) {
			char t[40];
			rg::rampText(t, sizeof(t), from, bpm, glide ? bars : 0);
			sessionSay("%s", t);
		}
	}
	/// (corr genres, G27 / T37) The swing of genre `g` (RackGen genreSwing: in
	/// eighths for JAZZ, SWING), set when nobody turned the swing since the last
	/// genre (rg::genreSwingFree); a genre without swing puts it back straight
	/// only if a genre set it. True = set.
	bool genreSwingGo(int g) {
		namespace rg = core::rackgen;
		bool e8 = false;
		const float sw = rg::genreSwing(g, &e8);
		if (!rg::genreSwingFree(params[SWING_PARAM].getValue(), swing8_, genreSwingSet_, genreSwing8Set_))
			return false;
		if (sw <= 0.f && genreSwingSet_ < 0.f)
			return false;  // straight already, never set by a genre: nothing to do
		params[SWING_PARAM].setValue(sw);
		swing8_ = e8;
		genreSwingSet_ = sw;
		genreSwing8Set_ = e8;
		// (corr2 genres, N1 / U28) a genre plays its swing to the sample (HOUSE
		// 15 %: 9 ms late; a patch of before without FINE SWING played it straight)
		fineSwing_ = true;
		return true;
	}
	/// (lot 0812I session2) The tempo of a genre: over SONG RAMP's bars when
	/// it is on and the clock runs (as SENTIER's next song), else at once.
	void genreTempoGo(float bpm) {
		genreBpmSet_ = bpm;
		halfTempo_ = false;
		transport_.askBpmGlide(bpm);
	}
	/// (lot 0812I session2) Tap Tempo with Shift = half the tempo / twice;
	/// with Shift + New held on Session and a style of the rack = its tempo.
	/// True = taken (no tap).
	bool tapTempoGesture() {
		namespace rg = core::rackgen;
		if (rackNewHeld_ && pages_.up(Overlay::Session) && rackGenre_ >= 0) {
			rackNewUsed_ = true;
			const int bpm = rg::genreTempo(rackGenre_);
			keepClock(session::SceneMapData::CLOCK_TEMPO, -1, "TEMPO");
			genreTempoGo(static_cast<float>(bpm));
			sessionSay("TEMPO %d: the tempo of %s", bpm, rg::genreName(rackGenre_));
			return true;
		}
		if (shift_) {
			keepClock(session::SceneMapData::CLOCK_TEMPO, -1, "TEMPO");
			const float to = rg::halfTempoTo(params[BPM_PARAM].getValue(), halfTempo_);
			halfTempo_ = !halfTempo_;
			tempoRamp_.cancel();
			handParam(BPM_PARAM, to, mixPress());
			bpmShowUntil_ = now_ + kBpmShowSeconds;
			say(halfTempo_ ? "HALF TEMPO %.1f   Shift + Tap = back" : "TEMPO x2: %.1f", static_cast<double>(to));
			return true;
		}
		return false;
	}
	/// (lot 0812F, scenes, ANALYSE_0712 a_generation prop. 7) Shift + New held
	/// on Session + encoder 1-4: a digit of the seed to give back (from the
	/// last GEN's, #4F2A), used by the next GEN of the rack (scene + Shift +
	/// New), once. Encoders 5-7: the seed forgotten (the dice of Core again).
	/// (corr surface, B10 / T4) Encoder 8: LIBERTE of the rack, one dose to
	/// every machine of Session that has it (as Shift + New + 8 on each).
	void rackSeedTurn(int enc, int delta) {
		namespace rg = core::rackgen;
		rackNewUsed_ = true;
		if (delta == 0)
			return;
		if (enc == 7) {
			rackLibertyTurn(delta);
			return;
		}
		if (enc >= 4) {
			rackSeedPin_ = 0;
			sessionSay("SEED: Core's dice again");
			return;
		}
		if (!rackSeedPin_) {
			const rg::Entry* e = rackHist_.at(0);
			rackSeedPin_ = rg::tagOf(e ? e->seed : 1u);
		}
		rackSeedPin_ = rg::dialSeed(rackSeedPin_, enc, delta > 0 ? 1 : -1);
		char tag[8];
		rg::seedTag(rackSeedPin_, tag, sizeof(tag));
		sessionSay("SEED %s: scene+Shift+New = GEN", tag);
	}
	/// (corr surface, B10) LIBERTE of the rack, 1 % a step, to every machine of
	/// Session that has it. (lot2012 retourA) Each gesture (the first click
	/// after a pause, or a finger put on encoder 8) starts again from the true
	/// dose of the machine in hand (the one Core shows, else the first column
	/// that has it): a machine set by hand meanwhile is no longer overwritten
	/// by a dose read long ago; all get the same dose, that one moved.
	core::RackLibertyDial rackLib_;
	Instrument* rackLibertyHand() {
		if (focused_ && focused_->libertyHas())
			for (int i = 0; i < session::kMaxColumns; i++)
				if (sessionOwner_[i] == focused_)
					return focused_;
		for (int i = 0; i < session::kMaxColumns; i++)
			if (sessionOwner_[i] && sessionOwner_[i]->libertyHas())
				return sessionOwner_[i];
		return nullptr;
	}
	/// The doses the machines of Session play (FREE: at least 50 %): `played`
	/// the highest of those over `hand` (-1 none), `nFree` how many play more than it.
	void rackLibertyFree(float hand, float& played, int& nFree) {
		played = -1.f;
		nFree = 0;
		for (int i = 0; i < session::kMaxColumns; i++)
			if (Instrument* inst = sessionOwner_[i]) {
				bool dup = false;
				for (int d = 0; d < i && !dup; d++)
					dup = sessionOwner_[d] == inst;
				if (dup || !inst->libertyHas())
					continue;
				const float p = core::libertyDose(hand, inst->libertyFree());
				if (p > hand + 1e-4f) {
					nFree++;
					played = p > played ? p : played;
				}
			}
	}
	void rackLibertyTurn(int delta) {
		Instrument* seenI[session::kMaxColumns];
		int seen = 0, given = 0;
		Instrument* hand = rackLibertyHand();
		const float dose = rackLib_.turn(delta, now_, hand ? hand->liberty() : -1.f);
		for (int i = 0; i < session::kMaxColumns; i++) {
			Instrument* inst = sessionOwner_[i];
			bool dup = !inst;
			for (int d = 0; d < seen && !dup; d++)
				dup = seenI[d] == inst;
			if (dup)
				continue;
			seenI[seen++] = inst;
			if (inst->libertyHas()) {
				inst->askLiberty(dose);
				given++;
			}
		}
		const int pc = static_cast<int>(std::lround(dose * 100.f));
		float played = -1.f;
		int nFree = 0;
		rackLibertyFree(dose, played, nFree);
		if (given && nFree)
			sessionSay("FREEDOM %d%% on %d machines  (%d FREE play %d%%)", pc, given, nFree, static_cast<int>(std::lround(played * 100.f)));
		else if (given)
			sessionSay("FREEDOM %d%% on %d machines", pc, given);
		else
			sessionSay("FREEDOM: no machine has it");
	}
	/// While Shift + New is held on Session: the 35 genres on rows 1-5 (the
	/// style of the rack lit), the 8 last GEN on row 8, their names.
	void renderRackStyle() {
		namespace rg = core::rackgen;
		using push::PushColor;
		for (int r = 0; r < session::kRows; r++)
			for (int c = 0; c < session::kColumns; c++)
				sessionCanvas_.setPad(r, c, PushColor::Off);
		for (int g = 0; g < rg::kGenres; g++) {
			const int row = g / 8, col = g % 8;
			// (lot 0812D mental) row 3: MENTAL ACIDCORE; (corr genres) row 3 pads 4-8 the club, row 4 the groove, row 5 the jazz and the classical
			const PushColor hue = row == 0 ? PushColor::GreenDim : row == 1 ? PushColor::AmberDim : row == 2 ? (col < 3 ? PushColor::RedDim : PushColor::YellowDim) : row == 3 ? PushColor::MagentaDim : PushColor::SkyDim;
			sessionCanvas_.setPad(row, col, g == rackGenre_ ? PushColor::White : hue);
		}
		for (int k = 0; k < rackHist_.n; k++)
			sessionCanvas_.setPad(7, k, k == 0 ? PushColor::Cyan : PushColor::CyanDark);
		for (int t = 0; t < rg::T_COUNT; t++)  // (lot 0812F, scenes) row 7: NOTES SOUND ALL
			sessionCanvas_.setPad(6, t, t == rackTarget_ ? PushColor::White : PushColor::BlueDim);
		// (corr2 surface, S11 / G20) three rows of genres, fixed, in the order of the pads (the
		// highest row on line 2, the lowest on line 4): the row of the last genre pad touched (a
		// pad of a row, even one lit, shows it) with its neighbours; no more turn of 2 s. Lines
		// emptied first (no letters left from the page before, "lTECHNO"); names of 7 letters
		// ("PSYCHIL DOWNTMP": an eighth glued the next block).
		const int focus = rackStyleRow_ >= 0 ? rackStyleRow_ : (rackGenre_ >= 0 ? rackGenre_ / 8 : 0);
		const int top = std::max(2, std::min(rg::kGenreRows - 1, focus + 1));
		rackStyleLow_ = top - 2;
		sessionCanvas_.setLine(1, "");
		sessionCanvas_.setLine(2, "");
		for (int c = 0; c < 8; c++)
			for (int k = 0; k < 2; k++) {
				const int g = (top - k) * 8 + c;
				char nm[16];
				std::snprintf(nm, sizeof(nm), "%s", g < rg::kGenres ? rg::genreName(g) : "");
				core::words::fit7(nm);
				sessionCanvas_.setColumn(1 + k, c, nm);
			}
		char buf[40], tag[8];
		std::snprintf(buf, sizeof(buf), "RACK STYLE %s", rg::genreName(rackGenre_));
		sessionCanvas_.setBlock(0, 0, buf);
		if (const rg::Entry* e = rackHist_.at(0)) {
			rg::seedTag(e->seed, tag, sizeof(tag));
			std::snprintf(buf, sizeof(buf), "last GEN %s %s", tag, rg::genreName(e->genre));
		}
		else
			std::snprintf(buf, sizeof(buf), "row 8: last GEN");
		sessionCanvas_.setBlock(0, 1, buf);
		// (lot 0812F, scenes) the target of the rack and the seed given back
		std::snprintf(buf, sizeof(buf), "TARGET %s", rg::targetName(rackTarget_));
		sessionCanvas_.setBlock(0, 2, buf);
		if (rackSeedPin_) {
			rg::seedTag(rackSeedPin_, tag, sizeof(tag));
			std::snprintf(buf, sizeof(buf), "next seed %s", tag);
			sessionCanvas_.setBlock(0, 3, buf);
		}
		else {
			// (corr surface, B10) the rack's LIBERTE on encoder 8, once a machine has it
			// (lot2012 retourA) the true dose of the machine in hand (the one turned
			// while a gesture goes on); FREE machines play more: "LIB 20% FREE 50%"
			float lib = -1.f;
			if (rackLib_.turning(now_))
				lib = rackLib_.v;
			else if (Instrument* hand = rackLibertyHand())
				lib = hand->liberty();
			float played = -1.f;
			int nFree = 0;
			if (lib >= 0.f)
				rackLibertyFree(lib, played, nFree);
			if (lib >= 0.f && nFree)
				std::snprintf(buf, sizeof(buf), "LIB %d%% FREE %d%%", static_cast<int>(std::lround(lib * 100.f)), static_cast<int>(std::lround(played * 100.f)));
			else if (lib >= 0.f)
				std::snprintf(buf, sizeof(buf), "enc8 FREEDOM %d%%", static_cast<int>(std::lround(lib * 100.f)));
			sessionCanvas_.setBlock(0, 3, lib >= 0.f ? buf : "scene+Shift+New=GEN");
		}
	}
	// (lot 0812C live, ANALYSE_0712 D5) A GEN of the rack: each machine's GEN
	// costs 0.05 to 0.5 ms in one sample of its own process(); asked of all
	// at once they fell in the same block of the engine (a click when the
	// thread was already loaded). Now one machine is asked every
	// kRackGenSpacing samples (a rack of ten: 53 ms at 48 kHz, far under the
	// bar that each GEN waits for anyway).
	static constexpr int kRackGenSpacing = 256;
	struct RackGenAsk {
		core::Registry::Ref ref = 0;
		int what = 0;
		uint32_t seed = 0;
		int genre = -1;    // (lot 0812C fusion) genrack: the style of the rack
		int pattern = -1;  // and the scene written, not launched
		int target = core::rackgen::T_ALL;  // (lot 0812F, scenes) the target of the rack
	};
	RackGenAsk rackGenAsks_[session::kMaxColumns];
	int rackGenHead_ = 0, rackGenCount_ = 0, rackGenWait_ = 0;
	void rackGenQueue(Instrument* inst, int what, uint32_t seed, int genre = -1, int pattern = -1, int target = core::rackgen::T_ALL) {
		if (rackGenCount_ >= session::kMaxColumns) {  // full (never: a machine once a GEN): asked now
			inst->askRack(what, seed, genre, pattern, target);
			return;
		}
		RackGenAsk& a = rackGenAsks_[(rackGenHead_ + rackGenCount_) % session::kMaxColumns];
		a.ref = core::Registry::get().refOf(inst);
		a.what = what;
		a.seed = seed;
		a.genre = genre;
		a.pattern = pattern;
		a.target = target;  // (lot 0812F, scenes)
		rackGenCount_++;
	}
	/// Every sample: the next GEN asked when its turn comes (the first at once).
	void rackGenRelease() {
		if (rackGenCount_ <= 0)
			return;
		if (rackGenWait_ > 0) {
			rackGenWait_--;
			return;
		}
		const RackGenAsk a = rackGenAsks_[rackGenHead_];
		rackGenHead_ = (rackGenHead_ + 1) % session::kMaxColumns;
		rackGenCount_--;
		rackGenWait_ = kRackGenSpacing - 1;
		if (Instrument* inst = core::Registry::get().resolve(a.ref))  // (a machine taken out meanwhile: nothing)
			inst->askRack(a.what, a.seed, a.genre, a.pattern, a.target);
	}
	/// (2026-11-13, ultime) A machine asked for the insert of the channel it is
	/// heard on (Instrument::askChannelInsert): the console opens there, on
	/// Core's bank, that channel selected, INSERT (or INSERT 2), latched as a
	/// tap of Volume. A machine on no channel of Core: said, nothing opened.
	void takeChannelInsertAsks() {
		core::Registry::get().forEach([this](Instrument* inst) {
			int sub = inst->channelInsertAsk.exchange(0, std::memory_order_acq_rel);
			if (!sub)
				return;
			const int ch = spotOf(inst).ch;
			if (ch < 0) {
				say("%s: on no channel of Push Core (its insert is in its FX tab)", inst->pushName());
				return;
			}
			closePage();  // whatever page was up (its NAME, KEY & TEMPO) closes first
			mixSel_ = ch;
			{
				wall::Banks bk = wallBanks();
				console_.bank = bk.console + (ch >= volume::kBank && bk.core > 1 ? 1 : 0);  // Core's own channels
			}
			pages_.page = wall::Pages::FaderWall;
			pages_.latched = true;
			dev_.open = true;  // (volume2) Device in Volume, the channel's insert
			dev_.insert = true;
			grpIns_ = -1;  // (corr console, A16)
			dev_.insertSub = sub == 2 ? 1 : 0;
			say("%s: Core ch %d insert  Add Effect = INSERT 2, Volume = faders", inst->pushName(), ch + 1);
		});
	}
	/// (2026-11-19, FIX5) Push Core's menu > Channel inserts (the mouse, no Push):
	/// the effect asked for a channel, taken here with its entry in the
	/// console's Undo; what each channel shows is published for the menu.
	void takeChannelInsertMenu() {
		for (int i = 0; i < kChannels; i++) {
			core::Insert& ins = *chIns_[i];
			int f;
			if (ins.takeAsk(f) && (f != ins.s.fx || ins.diced())) {
				keepMix("ch %d insert", i + 1);
				ins.s.fx = static_cast<uint8_t>(f);
				ins.diceNow();
				say("Core ch %d INSERT: %s   (Volume > INSERT = its settings)", i + 1, core::insertSpec(f).name);
			}
			ins.publish();
		}
	}
	/// A page of Core closes (Note, Clip, Track, Browse, Add Effect, Device).
	void closePage() {
		pages_.close();
		if (sceneName_.open) {
			sceneName_.close();
			sceneNameOf_ = -1;
		}
		moodPage_.close();  // (2026-11-05) wave 3
		setsView_ = false;  // (v3-live)
		if (setName_.open) {
			setName_.close();
			setNameOf_ = -1;
		}
	}
	/// Play / Stop, when CONCERT MODE lets them.
	void transportAct(int w) {
		if (w == livecore::TransportGuard::PLAY) {
			setRunning(!running_);
			return;
		}
		// (2026-11-17, crash test) Stop with the clock already stopped (back to bar
		// 1) also empties the tails: the echoes and reverbs of SEND A / B and the
		// inserts of the channels (a long echo, a filter that whistles).
		if (!running_)
			flushFx();
		setRunning(false);
		beat_ = 0.0;
		transport_.tick.store(0, std::memory_order_relaxed);
		transport_.beatTicks.store(0.0, std::memory_order_relaxed);  // (lot2012 rack) GROOVE
		meterBackToZero();  // (lot2012 mesure)
		transport_.resetCount.fetch_add(1, std::memory_order_relaxed);
		resetPulse_.trigger(1e-3f);
	}
	/// (2026-11-17) The tails of Core's effects, out over 10 ms (no click).
	void flushFx() {
		for (auto& f : bfx_)
			if (f)
				f->fx.flush();
		for (auto& ins : chIns_)
			if (ins)
				ins->flush();
		say("TAILS EMPTIED  (Stop, clock stopped: echoes, reverbs, inserts)");
	}
	/// The rack FILL on (Accent held on Session / Volume) or off.
	void rackFill(bool on) {
		fillHeld_ = on;
		transition::shared().fill.store(on, std::memory_order_relaxed);
		if (on)
			say("RACK FILL   (every machine's FILL while Accent is held)");
	}

	/// Fast turns count more: one law for every encoder, here and in the
	/// instruments (they receive the accelerated delta).
	int accelerate(const PushEvent& e) {
		int i = static_cast<int>(e.encoder);
		double dt = now_ - lastEncTime_[i];
		lastEncTime_[i] = now_;
		int mul = dt < 0.012 ? 4 : dt < 0.03 ? 2 : 1;
		return math::clamp(e.delta * mul, -24, 24);
	}

	void onEncoder(const PushEvent& in) {
		PushEvent e = in;
		e.delta = static_cast<int8_t>(accelerate(in));
		float fine = shift_ ? 0.1f : 1.f;
		switch (e.encoder) {
			case Encoder::Master:
				// (2026-11-19, REANALYSE4 console) Master held: LOUD's TARGET.
				if (masterBtn_) {
					loud_.turnTarget(e.delta);
					sayLoudTarget();
					break;
				}
				nudge(MASTER_PARAM, e.delta * 0.01f);
				break;
			case Encoder::Tempo:
				// (lot2012 mesure) Tap Tempo held + TEMPO: the rack's meter
				// (4/4, 3/4, 6/8, 12/8, 5/4, 7/8), on the next bar if the clock runs.
				if (tapDown_) {
					meterTurn(in.delta);
					break;
				}
				// (2026-11-05) wave 3: a scene held on Session = that scene's tempo;
				// else the tempo, and a scene's ramp under way stops (the hand wins).
				if (pages_.up(Overlay::Session) && (stage_.menu.held() || moodPage_.open)) {
					sceneTempoTurn(e.delta, shift_);
					break;
				}
				if (e.delta)
					keepClock(session::SceneMapData::CLOCK_TEMPO, kGestureTempo, "TEMPO");
				tempoRamp_.cancel();
				nudge(BPM_PARAM, e.delta * fine);
				bpmShowUntil_ = now_ + kBpmShowSeconds;
				break;
			case Encoder::Swing:
				// (corr genres, E14 / T34) Shift + SWING: right = in eighths (the jazz,
				// the electro swing: "sw 60% 8T"), left = in sixteenths (as always).
				// It was the fine turn (0.1 %); the turn alone moves 1 %.
				// (corr2 genres, N3 / U26) New held + Shift + SWING: the fine turn
				// back, 1 % a step whatever the speed; it says where the note falls.
				if (shift_ && newDown_) {
					nudge(SWING_PARAM, (in.delta > 0 ? 1.f : -1.f) * 0.01f);
					if (rackNewHeld_)
						rackNewUsed_ = true;
					char pl[12];
					core::swingPlaceText(pl, sizeof(pl), params[SWING_PARAM].getValue(), swing8_, fineSwing_);
					say("SWING %d%%  %s  (fine)", static_cast<int>(std::lround(params[SWING_PARAM].getValue() * 100.f)), pl);
					bpmShowUntil_ = now_ + kBpmShowSeconds;
					break;
				}
				if (shift_) {
					swing8_ = in.delta > 0;
					say(swing8_ ? "SWING in eighths: the \"and\" (8T)" : "SWING in sixteenths");
					bpmShowUntil_ = now_ + kBpmShowSeconds;
					break;
				}
				nudge(SWING_PARAM, e.delta * 0.01f * fine);
				bpmShowUntil_ = now_ + kBpmShowSeconds;
				break;
			default:
				// An encoder of the console a finger or a pin keeps (core/PlayDeck.hpp).
				if (pages_.page == Overlay::FaderWall && coreModList_ && coreWall() && !coreModHeld_) {  // (corr2 flux F5) MOD:ALL of Core
					coreModListTurn(static_cast<int>(in.encoder), in.delta);
					break;
				}
				if (pages_.page == Overlay::FaderWall && consoleKeptTurn(static_cast<int>(in.encoder), in.delta, e.delta))
					break;
				if (pages_.page == Overlay::FaderWall && wallLiveEncoder(static_cast<int>(in.encoder), in.delta))
					break;  // a LIVE page on the console: the machine's encoders, at their own pace
				if (pages_.page == Overlay::FaderWall)
					wallEncoder(static_cast<int>(e.encoder), e.delta);
				else if (pages_.page == Overlay::Mood)
					moodEncoder(static_cast<int>(e.encoder), e.delta);
				else if (pages_.page == Overlay::Session && rackNewHeld_)
					rackSeedTurn(static_cast<int>(in.encoder), in.delta);  // (lot 0812F, scenes) Shift + New held: a seed given back
				else if (pages_.page == Overlay::Session)
					sessionTurn(static_cast<int>(in.encoder), in.delta);  // the machines' LIVE encoders (core/PlayDeck.hpp)
				else if (pages_.page == Overlay::None && !orageTurn(static_cast<int>(in.encoder), in.delta))
					forward(e);  // ORAGE's page: an encoder that plays a machine is not ORAGE's (core/LiveLanes.hpp)
				break;
		}
	}

#ifdef PUSHRACK_APP
	SpscQueue<appcore::MixEdit, 1024> mixEdits_;
	uint64_t mixTouch_[static_cast<int>(Encoder::Count)] = {};
	uint64_t mixSerial_ = uint64_t(1) << 63;
#endif
	uint64_t mixEncoder_ = 0;
	uint64_t mixPress() {
#ifdef PUSHRACK_APP
		return ++mixSerial_;
#else
		return 0;
#endif
	}
	void reportMix(int p, float v, uint64_t gesture) {
#ifdef PUSHRACK_APP
		const float before = params[p].getValue();
		if (before != v)
			mixEdits_.push({p, before, v, gesture});
#endif
	}
	void handParam(int p, float v, uint64_t gesture = 0) {
		reportMix(p, v, gesture);
		params[p].setValue(v);
	}
	void reportMacro(int n, float from, uint64_t gesture) {
#ifdef PUSHRACK_APP
		const float v = macro_.set.m[n].value;
		if (from != v) mixEdits_.push({n, from, v, gesture, true});
#endif
	}
	void nudge(int param, float delta) {
		ParamQuantity* q = paramQuantities[param];
		handParam(param, math::clamp(params[param].getValue() + delta, q->minValue, q->maxValue), mixEncoder_);
	}

	// --- a whole machine, from its button --------------------------------------
	// (2026-11-19, REANALYSE4 console) LOUD (core/LoudMatch.hpp).
	void sayLoudTarget() {
		if (loud_.target <= 0)
			say("LOUD TARGET OFF: trim back to 0 dB");
		else
			say("LOUD TARGET %.0f LUFS   Shift + Master = MATCH", static_cast<double>(core::LoudMatch::targetLufs(loud_.target)));
	}
	void loudMatch() {
		if (loud_.target > 0 && !bus_.out.ceilingOn())
			bus_.out.ceiling = 3.f;  // -1 dBTP: what MATCH raises never clips
		loud_.start();
		if (loud_.result == core::LoudMatch::OFF) {
			loud_.result = core::LoudMatch::NONE;
			say("LOUD OFF: trim 0 dB   Master held + Master encoder: TARGET");
		}
		else
			say("LOUD MATCH: listening 8 s, play the loud part   CEILING on");
	}
	/// After each mix: what MATCH found, said once.
	void loudResult() {
		core::LoudMatch::Result r = loud_.result;
		if (r == core::LoudMatch::NONE)
			return;
		loud_.result = core::LoudMatch::NONE;
		if (r == core::LoudMatch::TOO_QUIET)
			say("LOUD MATCH: too quiet to measure, play and press again");
		else if (r == core::LoudMatch::DONE)
			say("LOUD MATCH: %.1f LUFS -> %.0f   trim %+.1f dB", static_cast<double>(loud_.measured),
			    static_cast<double>(core::LoudMatch::targetLufs(loud_.target)), static_cast<double>(loud_.trimDb));
		else if (r == core::LoudMatch::CAPPED)  // (v10) held by the +12 dB limit: said, not DONE
			say("LOUD MATCH: +12 dB max, %.1f LUFS (target %.0f)", static_cast<double>(loud_.landsOn()),
			    static_cast<double>(core::LoudMatch::targetLufs(loud_.target)));
	}
	/// (v10 console) The CEILING turned off under a trim that raises: said once
	/// (the trim is held at 0 dB while it is off, core/LoudMatch.hpp).
	bool loudCeilingWas_ = true;
	void loudCeilingWatch() {
		bool on = bus_.out.ceilingOn();
		if (on != loudCeilingWas_ && loud_.trimDb > 0.f) {
			if (!on)
				say("LOUD trim %+.1f dB held at 0: CEILING off", static_cast<double>(loud_.trimDb));
			else
				say("LOUD trim %+.1f dB back: CEILING on", static_cast<double>(loud_.trimDb));
		}
		loudCeilingWas_ = on;
	}
	void say(const char* fmt, ...) {
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(notice_, sizeof(notice_), fmt, ap);
		va_end(ap);
		noticeUntil_ = now_ + kNoticeSeconds;
		noticePage_ = static_cast<int>(pages_.page);
	}
	/// (2026-11-18, fix4) What the Session page says: on its line 1 (the right
	/// half, 34 characters) when it fits, else on line 4 as say() (68): most of
	/// these texts were cut at 34, the way out with them ("ECORCE: no LIVE
	/// page   Shift + its" lost "(or hold it) = go to it").
	void sessionSay(const char* fmt, ...) {
		char buf[2 * kDisplayWidth];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(buf, sizeof(buf), fmt, ap);
		va_end(ap);
		// Off the Session page (the chain, a transition that follows its page)
		// it stays the page's, as before: not over a machine's line 4.
		if (saidOnWall_)
			say("%s", buf);
		else if (static_cast<int>(std::strlen(buf)) <= core::Guide::kTextLen || !pages_.up(Overlay::Session))
			sessionGuide_.say("%s", buf);
		else
			say("%s", buf);
	}

	/// The mixer channel that carries an instrument: one of Core's own (a cable
	/// in its inputs, or a machine heard without one), or the track of the
	/// MindMeld console it is cabled into.
	wall::Route routeOf(const Instrument* inst) const {
		uint32_t coreRefs[kChannels], consoleRefs[console::kMaxTracks];
		// (2026-11-19, REANALYSE4 console) A channel with a cable in its DIRECT
		// out has left Core's mix: its machine is muted where it went (the
		// MindMeld track that cable goes into), not on Core's dead fader.
		const core::Registry::Ref ref = core::Registry::get().refOf(inst);
		const Spot at = spotOf(ref);  // (voies) behind another machine: on that channel too
		for (int i = 0; i < kChannels; i++)
			coreRefs[i] = i < kInChannels && (outputs[DIRECT_L_OUTPUT + i].channels > 0 || outputs[DIRECT_R_OUTPUT + i].channels > 0)
			                  ? 0u
			                  : i == at.ch ? ref : static_cast<uint32_t>(chLink_[i].load(std::memory_order_relaxed) >> 1);
		// (2026-11-19, MIX) The MindMeld's tracks only with its option on: off
		// (the default), Mute / Solo + a machine is always its channel of Core.
		int tracks = console_.enabled.load(std::memory_order_relaxed) && console_.bound() ? console_.tracks() : 0;
		for (int t = 0; t < tracks; t++)
			consoleRefs[t] = consoleSrc_[t].load(std::memory_order_relaxed);
		return wall::routeOf(ref, coreRefs, kChannels, consoleRefs, tracks);
	}
	/// (voies) The machine is muted: its channel, or it alone out of a channel it shares.
	bool machineMuted(const Instrument* inst, const wall::Route& r) const {
		if (machineOn(r, false))
			return true;
		const Spot at = r.kind == wall::Route::Core ? spotOf(inst) : Spot();
		return at.k >= 0 && cutOf(at.ch, at.k).value > 0.5f;
	}
	/// Its channel sounds now, with it (a machine that shares it: heard a moment ago).
	bool machineSounds(const Instrument* inst, const wall::Route& r) const {
		if (r.kind != wall::Route::Core || meter_[r.channel].value <= kSoundsLevel)
			return false;
		const Spot at = spotOf(inst);
		return at.k < 0 || static_cast<float>(rackFrame_ - partAt_[at.ch][at.k].load(std::memory_order_relaxed)) * sampleTime_ < 0.1f;
	}
	/// Mute + the button of a machine that shares its channel: that machine alone (the
	/// channel's own mute: Volume, the XL). On MUTE QUANT's line, taken back, the dry cut
	/// (`dry`: Shift): as a channel's.
	void toggleCut(Instrument* inst, const Spot& at, bool dry) {
		const uint64_t bit = uint64_t(1) << (at.ch * chorder::kShare + at.k);
		const bool on = cutOf(at.ch, at.k).getValue() < 0.5f;
		const char* name = inst->pushName();
		if (dry) {
			cutAsk_ &= ~bit;
			if (on) {
				part_[at.ch][at.k].hold.dryAsk = true;
#ifdef PUSHRACK_APP
				handParam(cutP(at.ch, at.k), 1.f, mixPress());
#else
				cutOf(at.ch, at.k).setValue(1.f);
#endif
				inst->dryCutAll();
				say("%s MUTE ON dry (cut now), ch %d goes on", name, at.ch + 1);
			}
			else {
				setCut(at.ch, at.k, false);
				say("%s MUTE off (now)", name);
			}
			return;
		}
		if (running_ && muteQuant_ != volume::Q_FREE) {
			cutAsk_ ^= bit;
			if (cutAsk_ & bit) {
				cutTo_ = on ? cutTo_ | bit : cutTo_ & ~bit;
				say("%s ON %s: %s %s  again=no, Shift=dry", on ? "MUTE" : "UNMUTE", quantWord(), name, on ? muteWord(muteKindOf(inst)) : "");
				std::snprintf(pendingSay_, sizeof(pendingSay_), "%s", notice_);
			}
			else
				say("%s MUTE: taken back", name);
			return;
		}
		cutAsk_ &= ~bit;
		setCut(at.ch, at.k, on);
		if (!on && params[muteP(at.ch)].getValue() > 0.5f)
			say("%s MUTE off: ch %d itself is muted (Volume)", name, at.ch + 1);
		else
			say("%s MUTE %s %s, alone (ch %d)", name, on ? "ON" : "off", on ? muteWord(muteKindOf(inst)) : "", at.ch + 1);
	}
	bool machineOn(const wall::Route& r, bool solo) const {
		if (r.kind == wall::Route::Core)
			return params[solo ? soloP(r.channel) : muteP(r.channel)].value > 0.5f;
		if (r.kind == wall::Route::Console)
			return console_.isOn(solo ? console_.solo[r.channel] : console_.mute[r.channel]);
		return false;
	}
	/// Mute (or Solo) held + an instrument button of the upper row.
	/// (2026-11-05) The clock running: on the next bar line (the button blinks
	/// red; the same gesture again takes it back), unless `now` (Shift on the
	/// Session page's row and on the console's pads). GLIDE makes it a fade.
	/// (corr2 console, A2) `shift` with a mute = the DRY cut at once (U1); with a
	/// solo = now. The double press is gone from the Push (U2).
	void toggleMachine(Instrument* inst, bool solo, bool now = false) {
		wall::Route r = routeOf(inst);
		if (r.kind == wall::Route::None) {
			// (2026-11-19, MIX) Why, in words: a channel sent out by its DIRECT
			// cable, a machine without a sound of its own (ORAGE, ECORCE: on
			// the master), or a cable from its outputs.
			if (const Spot at = spotOf(inst); at.ch >= 0) {
				say("%s: ch %d leaves by DIRECT, mute it where that cable goes", inst->pushName(), at.ch + 1);
				return;
			}
			if (!inst->audioLink.used())
				say("%s: no sound of its own (on the master: its BYPASS)", inst->pushName());
			else if (inst->unheard.load(std::memory_order_relaxed))
				say("%s: the 16 channels of Core are taken, it is not heard", inst->pushName());
			else
				say("%s: no mixer channel (its output goes elsewhere)", inst->pushName());
			return;
		}
		if (!solo && r.kind == wall::Route::Core)  // (voies) it shares its channel: it alone
			if (const Spot at = spotOf(inst); at.k >= 0) {
				toggleCut(inst, at, now);
				return;
			}
		bool on = !machineOn(r, solo);
		int idx = mixIndex(r);
		// (corr2 console, A2) Shift + Mute + the button: the dry cut (no double press).
		if (!solo && now && idx >= 0 && idx < livecore::kMixChannels) {
			dryCut(idx, inst->pushName(), inst);
			return;
		}
		if (running_ && !now && muteQuant_ != volume::Q_FREE) {  // (volume2) MUTE QUANT
			bool asked = pendingMix_.ask(idx, solo, on);
			if (asked) {
				// (corr console, D1) Which machine waits, in words, until it lands.
				char q[12];
				std::snprintf(q, sizeof(q), "%s", quantWord());
				for (char* c = q; *c; c++)
					*c = static_cast<char>(std::toupper(static_cast<unsigned char>(*c)));
				say("%s ON %s: %s %s  again=no, Shift=%s", solo ? (on ? "SOLO" : "SOLO OFF") : (on ? "MUTE" : "UNMUTE"), q,
				    inst->pushName(), solo || !on ? "" : muteWord(r.kind == wall::Route::Core ? muteKindOf(inst) : core::mutehold::K_RAMP),
				    solo ? "now" : "dry");
				std::snprintf(pendingSay_, sizeof(pendingSay_), "%s", notice_);
			}
			else
				say("%s %s: taken back", inst->pushName(), solo ? "SOLO" : "MUTE");
			return;
		}
		if (pendingMix_.waiting(idx, solo))
			pendingMix_.ask(idx, solo, on);  // (taken back: it is done now)
		setMix(idx, solo, on);
		say("%s %s %s %s (%s %d)", inst->pushName(), solo ? "SOLO" : "MUTE", on ? "ON" : "off",
		    solo || !on ? "" : muteWord(r.kind == wall::Route::Core ? muteKindOf(inst) : core::mutehold::K_RAMP),
		    r.kind == wall::Route::Core ? "ch" : "track", r.channel + 1);
	}
	/// (corr2 console, A2, G3) How a mute will sound, in a word: "musical" (the
	/// note ends), "fade" (a drone, a cable: muteFade), "dry" (cut).
	static const char* muteWord(core::mutehold::Kind k) {
		return k == core::mutehold::K_RAMP ? "dry" : k == core::mutehold::K_FADE ? "fade" : "musical";
	}
	/// (corr2 console, A2, G3) "ch 2 RACINE" (the name of the channel only when it
	/// has one: never "ch 2 2").
	const char* chWho(int ch, char* buf, size_t n) const {
		const char* nm = ch >= 0 && ch < kChannels ? chName(ch) : "";
		char num[8];
		std::snprintf(num, sizeof(num), "%d", ch + 1);
		if (!nm[0] || std::strcmp(nm, num) == 0) {
			Instrument* inst = xlChannelMachine(ch);
			nm = inst ? inst->pushName() : "";
		}
		std::snprintf(buf, n, nm[0] ? "ch %d %s" : "ch %d", ch + 1, nm);
		return buf;
	}
	/// The index of a mixer channel in core/LiveCore.hpp (Core's 0-7, the console's 8-23).
	static int mixIndex(const wall::Route& r) {
		return r.kind == wall::Route::Core ? livecore::coreIndex(r.channel)
		     : r.kind == wall::Route::Console ? livecore::consoleIndex(r.channel) : -1;
	}
	/// (corr console, A1) How a mute of the channel of machine `inst` sounds
	/// (core/MuteHold.hpp): the ramp of before for a cable (nullptr), a drone or a
	/// loop (BRUME, FRICHE, RECOLTE), the master's machines, FORET (its tracks
	/// first: lot rythme), and a machine that never reported a note.
	core::mutehold::Kind muteKindOf(const Instrument* inst) const {
		// (corr2 console, A3, U7) a cable, a drone, a machine without notes: the
		// fade of muteFade (1 s); FORET not honoring yet: the ramp of before.
		if (!inst)
			return core::mutehold::K_FADE;
		const Model* m = inst->model;
		if (m == modelForet)
			return inst->notesOffHonored() ? core::mutehold::K_HONORED : core::mutehold::K_RAMP;
		if (m == modelBrume || m == modelFriche || m == modelRecolte || m == modelOrage || m == modelEcorce)
			return inst->notesOffHonored() ? core::mutehold::K_HONORED : core::mutehold::K_FADE;
		if (inst->notesOffHonored())
			return m == modelRacine || m == modelSpore ? core::mutehold::K_PLAYED : core::mutehold::K_HONORED;
		return inst->noteCount.load(std::memory_order_relaxed) > 0 ? core::mutehold::K_NOTES : core::mutehold::K_FADE;
	}
	/// (corr console, A1) The dry cut of mixer channel `idx`: muted now, in 5 ms,
	/// whatever waited for the bar. (corr2 console, A2) Shift + Mute + the button
	/// (the XL: its button twice when nothing waits); a channel already shut =
	/// unmuted at once; its machine's own dry cut too (dryCutAll: FORET's FX
	/// returns, contract 2).
	/// `mayUnmute` false (the XL's second press: its first one muted already): never
	/// the unmute of a channel shut.
	void dryCut(int idx, const char* who, Instrument* inst = nullptr, bool mayUnmute = true) {
		if (pendingMix_.waiting(idx, false))
			pendingMix_.ask(idx, false, true);  // (taken back: it is done now)
		if (idx >= 0 && idx < kChannels) {
			const core::mutehold::Hold& h = muteHold_[idx];
			if (mayUnmute && params[muteP(idx)].getValue() > 0.5f && !h.open && !h.closing()) {
				setMix(idx, false, false);
				say("%s MUTE off (now)", who);
				return;
			}
			muteHold_[idx].dryAsk = true;
			handParam(muteP(idx), 1.f, mixPress());
		}
		else {
			if (mayUnmute && idx >= kChannels && idx - kChannels < console::kMaxTracks && console_.isOn(console_.mute[idx - kChannels])) {
				setMix(idx, false, false);
				say("%s MUTE off (now)", who);
				return;
			}
			setMix(idx, false, true);
		}
		if (inst)
			inst->dryCutAll();
		say("%s MUTE ON dry (cut now)", who);
	}
	/// Mute (solo) of mixer channel `idx` on or off now; a channel of Core's
	/// with GLIDE fades.
	void setMix(int idx, bool solo, bool on, bool hand = true) {
		if (idx >= 0 && idx < kChannels) {
			if (hand) reportMix(solo ? soloP(idx) : muteP(idx), on ? 1.f : 0.f, mixPress());
			params[solo ? soloP(idx) : muteP(idx)].setValue(on ? 1.f : 0.f);
			armGlide(idx);
		}
		else if (idx >= kChannels && idx - kChannels < console::kMaxTracks) {
			const ParamHandle& h = solo ? console_.solo[idx - kChannels] : console_.mute[idx - kChannels];
			if (console_.isOn(h) != on)
				console_.toggle(h);
		}
	}
	/// GLIDE set: the next change of Core's channel `ch` is a fade.
	void armGlide(int ch) {
		if (glide_ > 0 && ch >= 0 && ch < kChannels)
			ramp_[ch].glide(static_cast<float>(livecore::glideSeconds(glide_, params[BPM_PARAM].getValue())));
	}
	/// (2026-11-20, volume2) MUTE QUANT in words: "bar", "beat", "2 bars".
	const char* quantWord() const {
		static const char* kWords[volume::kQuants] = {"bar", "beat", "2 bars", "now"};
		return kWords[muteQuant_ < 0 || muteQuant_ >= volume::kQuants ? 0 : muteQuant_];
	}
	/// The mutes that wait land (on their line of MUTE QUANT, at once when the clock stops).
	void landMutes() {
		if (pendingMix_.any() || cutAsk_) {
			keepMix("mutes on the %s", quantWord());
			pendingMix_.land([this](int idx, bool solo, bool on) { setMix(idx, solo, on); });
			for (int b = 0; cutAsk_ && b < kChannels * chorder::kShare; b++)  // (voies)
				if (cutAsk_ >> b & 1u)
					setCut(b / chorder::kShare, b % chorder::kShare, cutTo_ >> b & 1u);
			cutAsk_ = 0;
		}
	}
	/// On the bar line (and at once when the clock stops): the mutes and the key that wait.
	void landBar() {
		landMutes();
		landKey();
	}
	void landKey() {
		livecore::Key k;
		if (keys_.land(k)) {
			livecore::Key cur = currentKey();
			if (k != cur) {
				keys_.keep(cur, "key");
				writeKey(k);
			}
		}
	}

	// --- the common stop of one machine on the bar (2026-11-05) ----------------------
	/// Delete + its upper button: that machine to "nothing" on the next
	/// bar (as a scene of Session that stops it); again = back to the scene it
	/// played, on the bar.
	void commonStop(Instrument* inst) {
		core::PatternLink& l = inst->patterns;
		if (l.count.load(std::memory_order_relaxed) <= 0 || !l.stoppable.load(std::memory_order_relaxed)) {
			say("%s: no scenes to stop on the bar   Mute + its button = mute", inst->pushName());
			return;
		}
		StopMemo* memo = nullptr;
		for (StopMemo& m : stopMemo_)
			if (m.id == inst->id)
				memo = &m;
		bool silent = l.silent.load(std::memory_order_relaxed);
		int current = l.current.load(std::memory_order_relaxed);
		const char* when = running_ ? "on the next bar" : "now";
		if (silent && memo && memo->pattern >= 0) {
			l.ask(memo->pattern, running_);
			char pn[8];  // (patterns32) "B3" for a machine of 32
			if (l.count.load(std::memory_order_relaxed) > session::kScenesPerPage)
				std::snprintf(pn, sizeof(pn), "%s", session::sceneTag(memo->pattern));
			else
				std::snprintf(pn, sizeof(pn), "%d", memo->pattern + 1);
			say("%s: back to scene %s %s", inst->pushName(), pn, when);
			memo->id = -1;
			return;
		}
		if (silent) {
			say("%s: already silent   (a scene of its own or Session starts it)", inst->pushName());
			return;
		}
		if (!memo)
			for (StopMemo& m : stopMemo_)
				if (m.id < 0 || !deckInstAny(m.id)) {
					memo = &m;
					break;
				}
		if (memo) {
			memo->id = inst->id;
			memo->pattern = current;
		}
		l.askStop(running_);
		say("%s: STOP %s   (Delete + its button again = back)", inst->pushName(), when);
	}
	/// Any instrument of the rack by module id (with a LIVE page or not).
	bool deckInstAny(int64_t id) const { return byId(id) != nullptr; }

	// --- the Session page ---------------------------------------------------------
	bool sceneOnBar() const { return core::Registry::get().sceneOnBar.load(std::memory_order_relaxed); }

	/// What the Session page shows of each instrument's mixer channel, written
	/// into the instrument (the Push Session module reads it too).
	void publishMix() {
		core::Registry::get().forEach([this](Instrument* inst) {
			wall::Route r = routeOf(inst);
			uint8_t mix = 0;
			if (r.kind != wall::Route::None) {
				mix |= 1u;
				if (machineMuted(inst, r))
					mix |= 2u;
				if (machineSounds(inst, r))
					mix |= 4u;
			}
			inst->mixShown.store(mix, std::memory_order_relaxed);
		});
	}
	/// The columns, from the rack as it is right now.
	void fillSession() {
		for (auto& o : sessionOwner_)
			o = nullptr;
		session::fillColumns(session_, sessionOwner_);
		session_.scenePage = session::clampScenePage(session::sharedPage().load(std::memory_order_relaxed));  // (2026-11-05) wave 4
	}
	// --- (2026-11-05) wave 4: 32 rack scenes, pages A-D (core/ScenePages.hpp) -----------
	void setScenePage(int p) {
		p = session::clampScenePage(p);
		session_.scenePage = p;
		session::sharedPage().store(p, std::memory_order_relaxed);
	}
	/// The hand works on the page: the page shown does not move under it.
	bool scenePageBusy() const {
		return stage_.menu.held() || deleteHeld_ || duplicateHeld_ || sceneName_.open || moodPage_.open || xfade_.touching;
	}
	/// A scene launched by the chain, a transition or the crossfader: the page follows.
	void followScene(int n) {
		int p = session::followPage(session_.scenePage, n, scenePageBusy());
		if (p == session_.scenePage)
			return;
		setScenePage(p);
		sessionSay("PAGE %c: %s plays   (Shift + Up / Down = the pages)", session::pageLetter(p), session::sceneTag(n));
	}
	/// Shift + Up (-1) / Down (+1) on the Session page: the page of scenes.
	void scenePageStep(int dir) {
		fillSession();
		int p = session_.scenePage;
		if (!session::stepPage(p, dir)) {
			sessionSay("PAGE %c: %s", session::pageLetter(p), dir < 0 ? "the first (A)" : "the last (D)");
			return;
		}
		setScenePage(p);
		char a[12], b[12];
		session::sharedMap().label(session_.sceneOf(0), a, sizeof(a));
		session::sharedMap().label(session_.sceneOf(session::kScenesPerPage - 1), b, sizeof(b));
		sessionSay("PAGE %c: scenes %s ... %s", session::pageLetter(p), a, b);
	}
	int sessionPages() {
		fillSession();
		return session_.pages();
	}
	/// A scene of the whole rack from the fader wall (the Session page launches
	/// its own). The wall has no legend: the bottom line says what the button did.
	/// (2026-11-05) wave 4: `button` is a scene button: the scene of the page shown.
	void launchScene(int button) {
		fillSession();
		int n = session_.sceneOf(button);
		session_.launch(n, sceneOnBar());
		chainRun_.launched(n, transport_.tick.load(std::memory_order_relaxed), running_);
		rackScene_ = n;
		char name[12];
		session::sharedMap().label(n, name, sizeof(name));
		say("SCENE %s %s: the whole rack%s", session::sceneTag(n), name,
		    !running_ ? ", now" : sceneOnBar() ? ", on the next bar" : ", each machine on its boundary");
	}

	// --- what each scene asks of each machine (core/Session.hpp) --------------------
	/// Before an edit of the scenes: what Undo puts back.
	void keepMap(const char* fmt, int scene) {
		clockGesture_ = -1;
		clockOverRack_ = false;
		rackTouched_.disarm();  // (lot 0812C) an edit of the scenes: Undo is theirs again
		if (session::SceneMapData* s = mapUndo_.keep(fmt, session::sceneTag(scene)))  // (2026-11-05) wave 4: "A3"
			session::sharedMap().save(*s);
	}
	/// (corrjeu) The rack's tempo and METER in Session's Undo: one entry a gesture (a turn of
	/// TEMPO until it is let go or rests a second, a run of taps), from whatever page. None
	/// while the tempo comes from outside (the CLOCK jack, SYNC FOLLOW, LINK with others).
	static constexpr int kGestureTempo = 1200, kGestureTap = 1201, kGestureMeter = 1202;
	int clockGesture_ = -1;
	unsigned clockSerial_ = 0;  // mapUndo_'s, right after that entry
	double clockAt_ = 0.0;
	bool clockOverRack_ = false;  // the entry came over a rack GEN that Undo takes back next
	bool tempoFromOutside() {
		const int mode = syncMode_.load(std::memory_order_relaxed);
		return inputs[CLOCK_INPUT].isConnected() || (mode == midisync::FOLLOW && followHas_)
		       || (mode == midisync::LINK && linkPeers_.load(std::memory_order_relaxed) > 0);
	}
	void clockState(session::SceneMapData& s, int kind) {
		s.clock = static_cast<uint8_t>(kind);
		s.half = halfTempo_;
		s.bpm = params[BPM_PARAM].getValue();
		s.meter = meterSwitch_.shown(meterState_);
	}
	void keepClock(int kind, int gesture, const char* what, double rest = 1.0) {
		if (kind == session::SceneMapData::CLOCK_TEMPO && tempoFromOutside())
			return;
		const bool same = gesture >= 0 && gesture == clockGesture_ && clockSerial_ == mapUndo_.serial && now_ - clockAt_ <= rest;
		clockAt_ = now_;
		if (same)
			return;
		if (session::SceneMapData* s = mapUndo_.keep("%s", what)) {
			session::sharedMap().save(*s);
			clockState(*s, kind);
		}
		clockGesture_ = gesture;
		clockSerial_ = mapUndo_.serial;
		clockOverRack_ = clockOverRack_ || rackTouched_.armed;
		rackTouched_.disarm();
	}
	/// Undo / redo of an entry of keepClock(). False: the next entry is one of the scenes.
	bool clockUndo(bool redo) {
		using Data = session::SceneMapData;
		if (redo ? !mapUndo_.canRedo() : !mapUndo_.canUndo())
			return false;
		const int kind = mapUndo_.entry[(mapUndo_.first + mapUndo_.count - (redo ? 0 : 1)) % mapUndo_.kLevels].state.clock;
		if (kind == Data::CLOCK_NONE)
			return false;
		char msg[64];
		session::sharedMap().save(mapLive_);
		clockState(mapLive_, kind);
		if (redo)
			mapUndo_.redo(mapLive_, msg, sizeof(msg));
		else
			mapUndo_.undo(mapLive_, msg, sizeof(msg));
		clockGesture_ = -1;
		if (kind == Data::CLOCK_METER) {
			meterTo(mapLive_.meter);
			sessionSay("%s  %s%s", msg, core::meter::name(mapLive_.meter), running_ ? " on the next bar" : "");
		}
		else if (tempoFromOutside())
			sessionSay("%s: the tempo comes from outside", redo ? "REDO" : "UNDO");
		else {
			tempoRamp_.cancel();
			halfTempo_ = mapLive_.half;
			params[BPM_PARAM].setValue(mapLive_.bpm);
			bpmShowUntil_ = now_ + kBpmShowSeconds;
			sessionSay("%s  %.1f BPM", msg, static_cast<double>(mapLive_.bpm));
		}
		if (!redo && clockOverRack_ && (!mapUndo_.canUndo() || mapUndo_.entry[(mapUndo_.first + mapUndo_.count - 1) % mapUndo_.kLevels].state.clock == Data::CLOCK_NONE)) {
			clockOverRack_ = false;
			rackTouched_.armed = rackTouched_.n > 0;  // the GEN of the rack is the last gesture again
		}
		return true;
	}
	/// Undo (Shift = redo) on the Session page.
	void sceneMapUndo(bool redo) {
		if (clockUndo(redo))
			return;
		char msg[64];
		session::SceneMap& m = session::sharedMap();
		m.save(mapLive_);
		if (redo ? mapUndo_.redo(mapLive_, msg, sizeof(msg)) : mapUndo_.undo(mapLive_, msg, sizeof(msg)))
			m.load(mapLive_);
		sessionSay("%s", msg);
	}
	/// Delete + scene: the same row for everybody again. The scene held, if it
	/// is that one, is taken back first (an edit does not play the scene).
	void resetScene(int n) {
		if (!session::validScene(n))  // (2026-11-05) wave 4
			return;
		if (session_.sceneIsDefault(n) && session::sharedMap().next(n) < 0
		    && session::sharedMap().moods[n].isDefault()) {  // (2026-11-05) wave 3: its key & tempo
			sessionSay("SCENE %s: no link to undo, the machines keep their patterns", session::sceneTag(n));
			return;
		}
		keepMap("scene %s reset", n);
		if (stage_.menu.held() && stage_.menu.scene == n) {
			stage_.beforeEdit(session_);
			pressTakenBack();  // (lot 0812, A2)
		}
		session_.resetScene(n);
		if (stage_.menu.held() && stage_.menu.scene == n)
			stage_.afterEdit(session_);
		sessionSay("SCENE %s: its links undone, the machines keep their patterns", session::sceneTag(n));
	}
	/// (lot 0812, ANALYSE_0712 A2) The press of the scene held was taken back
	/// by the Stage (a pad, Delete, New, the first kind of transition, its
	/// name, key or chain): Core's count of the chains and its scene that
	/// plays go back to what they were before the press. Before, only the
	/// name, the key and the chain did it, and a pad or a kind chosen made the
	/// scene held "land" in Core on the next bar (its key, tempo and chain).
	/// Only while the scene still waits for its bar: landed (the clock
	/// stopped, Shift + scene, or held over the bar line), the machines play
	/// it already (View::withdraw asks them what they play) and Core keeps it.
	void pressTakenBack() {
		if (stage_.takenBack == takenBackSeen_)
			return;
		takenBackSeen_ = stage_.takenBack;
		if (pressAtOnce_ || !stage_.menu.held() || chainRun_.waiting() != stage_.menu.scene)
			return;
		chainRun_ = chainBefore_;
		rackScene_ = rackBefore_;
	}
	/// Delete or Duplicate held + a scene button: the scene is not launched.
	/// True = taken.
	bool sceneMapButton(const PushEvent& e) {
		if (e.type != PushEvent::Type::SceneButton || (!deleteHeld_ && !duplicateHeld_))
			return false;
		int n = session_.sceneOf(e.index);  // (2026-11-05) wave 4: the scene of the page shown
		if (!e.down)  // the release of a scene held from before goes to the Stage
			return !stage_.menu.heldButton(e.index);  // (lot 0812, A3) its button, whatever page is shown
		if (deleteHeld_) {
			deleteHold_.other();  // (2026-11-14, r2 B6) the scene held first is not reset at the release
			resetScene(n);
		}
		else if (duplicateFrom_ < 0 || duplicateFrom_ == n) {
			duplicateFrom_ = n;
			duplicateLinks_ = shift_;  // (lot 0812) Shift: the links of before, not a copy
			sessionSay(shift_ ? "SCENE %s: 2nd scene = linked there, Duplicate up = links to what plays"
			                  : saidOnWall_ ? "SCENE %s: 2nd scene = copied there, let go = a copy of what plays"
			                  : "SCENE %s: 2nd scene = copied there, Duplicate up = a copy of what plays",
			           session::sceneTag(n));
		}
		else {
			keepMap("scene %s pasted", n);
			// (lot 0812I session2) Shift (with Duplicate or the 2nd scene): the links, as before lot 0812F
			const bool links = duplicateLinks_ || shift_;
			session_.copyScene(duplicateFrom_, n, links);
			pasted_ = true;
			sessionSay(links ? "SCENE %s: links to scene %s" : "SCENE %s: a copy of scene %s", session::sceneTag(n),
			           session::sceneTag(duplicateFrom_));  // (lot 0812F finitions) the content too
			sayRefused(n);
		}
		return true;
	}

	// --- LIVE on the Session page (2026-11-05) ------------------------------------------
	/// Duplicate + one scene, let go: that scene = what each machine plays now.
	/// (lot 0812, ANALYSE_0712 A4) A real copy: each machine of 32 patterns
	/// copies what it plays into its pattern of that scene (its own Duplicate
	/// + scene, its own Undo), so an edit of the copy leaves the scene that
	/// plays alone. Shift + the scene (Duplicate held): the links of before
	/// (the scene plays the very patterns that play: an edit changes both).
	void snapshotScene(int n, bool links = false) {
		fillSession();
		keepMap("scene %s = what plays", n);
		int copied = 0;
		bool ok = links ? session_.snapshot(n) : session_.copyPlaying(n, &copied);
		// SEVE's sources run even before the first scene is stored. Its
		// current knobs can also differ from the settings in its own row.
		// copyPlaying handles all other destinations with a current pattern.
		if (!links && session::validScene(n)) {
			for (int i = 0; i < session_.count; ++i) {
				const auto& col = session_.columns[i];
				if (col.loops || !col.link || !sessionOwner_[i] || sessionOwner_[i]->model != modelSeve)
					continue;
				const int current = col.link->current.load(std::memory_order_relaxed);
				if (current >= 0 && current != n)
					continue;
				if (session_.setCell(i, n, session::kSameRow))
					ok = col.link->askCopy(n) && ok;
				else
					ok = false;
			}
		}
		if (!ok)
			sessionSay("SCENE %s: no room left for another machine", session::sceneTag(n));
		else if (links)
			sessionSay("SCENE %s = links: edit one = both", session::sceneTag(n));
		else
			sessionSay("SCENE %s = a copy of what plays", session::sceneTag(n));
		sayRefused(n);
		if (ok && sceneMutesOn_) {  // (lot2012 rack) SCENE MUTES: what plays = the mutes too
			uint16_t mu = 0, so = 0;
			mutesNow(mu, so);
			session::sharedMap().setMutes(n, mu, so, cutsNow());
		}
	}
	/// Select + a scene: every machine's scene as stored by hand (what AUTO
	/// STORE kept since is dropped, each in its own Undo), then the rack scene
	/// as a tap launches it. The map of the rack scene has no AUTO STORE: it
	/// is as it was stored.
	/// (lot 0812F, scenes, ANALYSE_0712 g_core_session B8) Select + a scene or
	/// the crossfader taken while a transition is under way: the hand wins, the
	/// transition is dropped (before, the scene left in the middle of the
	/// build-up and the transition still put its own at the end). True = one was.
	bool transitionYields() {
		if (!stage_.conductor.active())
			return false;
		fillSession();
		stage_.cancel(session_);
		return true;
	}
	void reloadRackScene(int n) {
		fillSession();
		const bool dropped = transitionYields();  // (lot 0812F, scenes, B8)
		int asked = session_.reload(n);
		bool onBar = sceneOnBar() && !shift_;
		session_.launch(n, onBar);
		chainRun_.launched(n, transport_.tick.load(std::memory_order_relaxed), running_);
		rackScene_ = n;
		char name[12];
		session::sharedMap().label(n, name, sizeof(name));
		const bool named = std::strcmp(name, session::sceneTag(n)) != 0;  // (corrjeu) not "A2 A2"
		sessionSay("SCENE %s%s%s RELOADED: %d machine%s%s", session::sceneTag(n), named ? " " : "", named ? name : "", asked, asked == 1 ? "" : "s",
		           dropped ? " as stored, transition off" : " as stored");
	}
	/// A scene held + User: its NAME (8 characters, the eight encoders).
	void openSceneName(int n) {
		if (!session::validScene(n))
			return;
		fillSession();
		stage_.beforeEdit(session_);  // an edit: the press of the scene is taken back
		pressTakenBack();
		stage_.afterEdit(session_);
		sceneName_.start(session::sharedMap().name(n));
		std::snprintf(sceneName_.from, sizeof(sceneName_.from), "SCENE %s", session::sceneTag(n));
		std::snprintf(sceneName_.msg, sizeof(sceneName_.msg), "row above pads = a role  User = this name");
		sceneNameOf_ = n;
	}
	/// An event while a rack scene's NAME page is up. True: taken.
	bool sceneNameEvent(const PushEvent& e) {
		if (!pages_.up(Overlay::Session) || sceneNameOf_ < 0) {
			sceneName_.close();
			sceneNameOf_ = -1;
			return false;
		}
		// (lot 0812C live, D1) The row above the pads: a role in one tap
		// (core/SceneRoles.hpp), numbered when another scene has it.
		if (e.type == PushEvent::Type::LowerButton && e.down && e.index < sceneroles::kRoles) {
			int n = sceneNameOf_;
			// (lot 1212 jointures, ANALYSE_1212 genres manque 1) Shift + a role: this
			// scene = the scene that plays, as that role (its machines left out).
			if (shift_) {
				const int from = chainRun_.playing();
				sceneName_.close();
				sceneNameOf_ = -1;
				if (!session::validScene(from) || from == n)
					sessionSay("DERIVE: launch the source scene first");
				else
					deriveScene(from, n, e.index, false);
				return true;
			}
			char text[12];
			sceneroles::nameFor(e.index, session::sharedMap().names, session::kScenes, n, text, sizeof(text));
			keepMap("scene %s name", n);
			session::sharedMap().setName(n, text);
			sceneName_.close();
			sceneNameOf_ = -1;
			sessionSay("SCENE %s: %s", session::sceneTag(n), text);
			return true;
		}
		core::NamePage::Act act = core::NamePage::kNone;
		bool taken = sceneName_.onEvent(e, act);
		int n = sceneNameOf_;
		if (act == core::NamePage::kConfirm) {
			char text[core::NamePage::kLen + 1];
			sceneName_.name(text, sizeof(text));
			keepMap("scene %s name", n);  // what Undo puts back
			session::sharedMap().setName(n, text);
			sceneName_.close();
			sceneNameOf_ = -1;
			char shown[12];
			session::sharedMap().label(n, shown, sizeof(shown));
			sessionSay("SCENE %s: %s", session::sceneTag(n), shown);
		}
		else if (act == core::NamePage::kCancel) {
			sceneNameOf_ = -1;
			sessionSay("SCENE %s: its name kept", session::sceneTag(n));
		}
		return taken;
	}
	/// "DROP1 13/16>BREAK": the rack scene that plays, the bar of its phrase,
	/// where it goes (a transition, the chain, a scene asked). "" = none.
	void phrase(char* out, size_t size) {
		out[0] = 0;
		int playing = chainRun_.playing() >= 0 ? chainRun_.playing() : rackScene_;
		if (playing < 0)
			return;
		const session::SceneMap& m = session::sharedMap();
		char name[12], to[12] = "";
		m.label(playing, name, sizeof(name));
		int target = stage_.conductor.active() ? stage_.conductor.scene : chainRun_.waiting() >= 0 ? chainRun_.waiting() : m.next(playing);
		if (target >= 0 && target != playing)
			m.label(target, to, sizeof(to));
		int bar = 0, total = 0;
		if (!running_ || !chainRun_.position(transport_.tick.load(std::memory_order_relaxed), m, bar, total))
			bar = total = 0;
		livecore::phraseText(out, size, name, bar, total, to);
	}

	// --- (2026-11-05) wave 3: SCENES ----------------------------------------------------------
	// A rack scene's KEY & TEMPO (core/SceneMood.hpp): a scene held + Scales =
	// its page (encoders 1-4 ROOT, MOOD, TEMPO, RAMP; Delete + an encoder =
	// KEEP); a scene held + Tempo = its tempo. Landing (session::ChainRunner::
	// landings), the key changes and the tempo glides over its RAMP.
	/// A scene held + Scales: its KEY & TEMPO page (an edit: the press of the
	/// scene is taken back, as by its NAME page).
	void openSceneMood(int n) {
		if (!session::validScene(n))
			return;
		fillSession();
		stage_.beforeEdit(session_);
		pressTakenBack();  // (lot 0812, A2)
		stage_.afterEdit(session_);
		moodPage_.start(n);
	}
	/// Before an edit of scene `n`'s key & tempo by encoder `id`: what Undo
	/// puts back (one entry a gesture).
	void keepMoodGesture(int id, int n) {
		if (session::SceneMapData* s = mapUndo_.keepGesture(1100 + id, "scene %s key & tempo", session::sceneTag(n)))
			session::sharedMap().save(*s);
	}
	/// Encoder `enc` of the page back to KEEP (Delete held).
	void sceneMoodKeep(int n, int enc) {
		scenemood::SceneMood m = session::sharedMap().moods[n];
		if (!moodPage_.keep(m, enc))
			return;
		keepMap("scene %s key & tempo kept", n);
		session::sharedMap().moods[n] = m;
	}
	/// An event while the KEY & TEMPO page is up. True: taken.
	bool sceneMoodEvent(const PushEvent& e) {
		int n = moodPage_.scene;
		if (!pages_.up(Overlay::Session) || !session::validScene(n)) {
			moodPage_.close();
			return false;
		}
		using T = PushEvent::Type;
		switch (e.type) {
			case T::Encoder: {
				int k = static_cast<int>(e.encoder);
				if (k < 0 || k >= core::kDeckEncoders)
					return false;  // Tempo (its tempo too), Swing, Master
				if (k == corejeu::kSceneEncTuning) {  // (2026-11-17, SONS3 jeu) the scene's TUNING
					jeu_.sceneTurn(n, e.delta, deleteHeld_);
					return true;
				}
				if (k == scenemood::kEncMeter) {  // (lot2012 mesure3) the scene's METER
					if (deleteHeld_) {
						sceneMoodKeep(n, k);
						return true;
					}
					scenemood::SceneMood m = session::sharedMap().moods[n];
					if (moodPage_.turnMeter(m, e.delta, meterSwitch_.shown(meterState_))) {
						keepMoodGesture(k, n);
						session::sharedMap().moods[n] = m;
					}
					return true;
				}
				if (k >= scenemood::ME_COUNT)
					return true;
				if (deleteHeld_) {
					sceneMoodKeep(n, k);
					return true;
				}
				scenemood::SceneMood m = session::sharedMap().moods[n];
				livecore::Key cur = currentKey();
				int delta = k == scenemood::ME_TEMPO ? accelerate(e) : e.delta;
				if (moodPage_.turn(m, k, delta, shift_, cur.root, cur.mood, params[BPM_PARAM].getValue())) {
					keepMoodGesture(k, n);
					session::sharedMap().moods[n] = m;
				}
				return true;
			}
			case T::EncoderTouch: {
				int k = static_cast<int>(e.encoder);
				if (k < 0 || k >= core::kDeckEncoders)
					return false;
				if (k < scenemood::ME_COUNT || k == scenemood::kEncMeter) {  // (lot2012 mesure3) METER too
					if (e.down)
						moodPage_.touched = k;
					else
						mapUndo_.endGesture(1100 + k);
					if (e.down && deleteHeld_)
						sceneMoodKeep(n, k);
				}
				return e.down;  // (a finger let go still reaches the encoders' deck)
			}
			case T::Button:
				switch (e.button) {
					case push::Button::Shift:
					case push::Button::Select:
					case push::Button::Undo:  // the scenes' Undo: the page shows what it gave back
						return false;
					case push::Button::Delete:  // held + an encoder = KEEP (never the scene reset)
						deleteHeld_ = e.down;
						return true;
					case push::Button::Scales:  // again = close
					case push::Button::Note:
						if (e.down)
							moodPage_.close();
						return true;
					default:
						if (e.down)
							moodPage_.close();
						return false;  // the button does what it does
				}
			case T::SceneButton:
			case T::LowerButton:
			case T::UpperButton:
				if (e.down)
					moodPage_.close();
				return false;
			default:
				return false;  // pads, strip, pedals: Session's
		}
	}
	/// A scene held (or its page up) + the Tempo encoder: that scene's tempo
	/// (Delete held: KEEP).
	void sceneTempoTurn(int delta, bool fine) {
		int n = moodPage_.open ? moodPage_.scene : stage_.menu.scene;
		if (!session::validScene(n))
			return;
		if (!moodPage_.open && !stage_.menu.edited) {  // an edit: the press of the scene is taken back
			fillSession();
			stage_.beforeEdit(session_);
			pressTakenBack();  // (lot 0812, A2)
			stage_.afterEdit(session_);
		}
		scenemood::SceneMood m = session::sharedMap().moods[n];
		if (deleteHeld_)
			sceneMoodKeep(n, scenemood::ME_TEMPO);
		else {
			livecore::Key cur = currentKey();
			if (moodPage_.turn(m, scenemood::ME_TEMPO, delta, fine, cur.root, cur.mood, params[BPM_PARAM].getValue())) {
				keepMoodGesture(scenemood::ME_TEMPO, n);
				session::sharedMap().moods[n] = m;
			}
		}
		if (!moodPage_.open) {
			char label[12], tempo[24];
			session::sharedMap().label(n, label, sizeof(label));
			scenemood::tempoText(session::sharedMap().moods[n], tempo, sizeof(tempo));
			sessionSay("%s TEMPO %s  (Delete + Tempo = keep, Scales = KEY, RAMP)", label, tempo);
		}
	}
	/// At every sample (processTransitions): a scene that landed brings its key
	/// and tempo; the ramp under way moves the tempo tick by tick.
	void processSceneMoods(int64_t tick) {
		if (!isPrimary())
			return;
		if (chainRun_.landings != moodSeen_) {
			moodSeen_ = chainRun_.landings;
			int n = chainRun_.playing();
			if (session::validScene(n)) {
				applySceneMood(n, tick);
				applySceneMutes(n);  // (lot2012 rack) SCENE MUTES
			}
		}
		grooveShare();  // (lot2012 rack) GROOVE
		if (tempoRamp_.active) {
			if (!running_) {  // stopped under way: the scene's tempo at once
				tempoRamp_.cancel();
				params[BPM_PARAM].setValue(tempoRamp_.to);
			}
			else
				params[BPM_PARAM].setValue(math::clamp(tempoRamp_.at(tick), scenemood::kBpmMin, scenemood::kBpmMax));
		}
	}
	// --- (lot2012 rack) SCENE MUTES ----------------------------------------------------
	/// SCENE MUTES (Shift + Mute + a scene on Session; Core's menu; key
	/// "sceneMutesOn", absent = off: a patch of before as it was; on for a new
	/// Core): a scene that keeps mutes (Mute + the scene, or Duplicate + the
	/// scene while on) puts them back when it lands, on its bar, with the
	/// musical mute and GLIDE of a hand's mute. A scene without: nothing moves.
	bool sceneMutesOn_ = true;
	/// The mutes / solos of Core's 16 channels now, a bit each.
	void mutesNow(uint16_t& mu, uint16_t& so) const {
		mu = so = 0;
		for (int c = 0; c < kChannels; c++) {
			if (params[muteP(c)].value > 0.5f)
				mu = static_cast<uint16_t>(mu | (1u << c));
			if (params[soloP(c)].value > 0.5f)
				so = static_cast<uint16_t>(so | (1u << c));
		}
	}
	static int bitCount(uint64_t v) {
		int n = 0;
		for (; v; v &= v - 1)
			n++;
		return n;
	}
	/// Mute + a scene: it keeps the mutes as they are; the same again = forgotten.
	void sceneMutesGesture(int n) {
		if (!session::validScene(n))
			return;
		session::SceneMap& m = session::sharedMap();
		uint16_t mu = 0, so = 0;
		mutesNow(mu, so);
		const uint64_t cu = cutsNow();  // (voies) the machines cut alone
		if (m.hasMutes(n) && m.mutes[n] == mu && m.solos[n] == so && m.cuts[n] == cu) {
			keepMap("scene %s mutes off", n);
			m.dropMutes(n);
			sessionSay("SCENE %s MUTES: forgotten (it leaves the mutes alone)", session::sceneTag(n));
			return;
		}
		keepMap("scene %s mutes", n);
		m.setMutes(n, mu, so, cu);
		sessionSay("SCENE %s MUTES KEPT: %d muted, %d solo%s", session::sceneTag(n), bitCount(mu) + bitCount(cu), bitCount(so),
		           sceneMutesOn_ ? "" : "  (SCENE MUTES off: Shift+Mute+scene)");
	}
	/// Scene `n` landed: its mutes back, when it keeps some and SCENE MUTES is on.
	void applySceneMutes(int n) {
		const session::SceneMap& m = session::sharedMap();
		if (!sceneMutesOn_ || !m.hasMutes(n))
			return;
		const uint64_t shared = sharedPlaces(), cuts = cutsNow();  // (voies) each machine of a channel shared: its own
		for (int b = 0; shared && b < kChannels * chorder::kShare; b++)
			if ((shared >> b & 1u) && ((m.cuts[n] ^ cuts) >> b & 1u))
				setCut(b / chorder::kShare, b % chorder::kShare, m.cuts[n] >> b & 1u, false);
		cutAsk_ = 0;
		for (int c = 0; c < kChannels; c++)
			for (int k = 0; k < 2; k++) {
				const bool solo = k == 1;
				const bool want = solo ? (m.solos[n] >> c & 1u) != 0 : sceneMute(m, n, c);
				const int idx = livecore::coreIndex(c);
				if (pendingMix_.waiting(idx, solo))
					pendingMix_.ask(idx, solo, want);  // a hand's mute waiting: the scene's wins
				if ((params[solo ? soloP(c) : muteP(c)].getValue() > 0.5f) != want)
					setMix(idx, solo, want, false);
			}
	}
	/// Scene `n` landed: its key now (Scales' Undo keeps the key before), its
	/// tempo now or its ramp from here.
	void applySceneMood(int n, int64_t tick) {
		const scenemood::SceneMood m = session::sharedMap().moods[n];
		if (jeu_.landScene(n)) {  // (2026-11-17, SONS3 jeu) the scene's tuning
			char t[32];
			jeu_.tuningText(t, sizeof(t));
			say("%s: TUNING %s", session::sceneTag(n), t);
		}
		if (m.isDefault())
			return;
		bool key = false;
		int root = 0, mood = 0;
		float bpmNow = 0.f;
		scenemood::land(m, params[BPM_PARAM].getValue(), tick, running_, tempoRamp_, key, root, mood, bpmNow);
		if (key) {
			livecore::Key k;
			k.root = root;
			k.mood = mood;
			livecore::Key cur = currentKey();
			if (k != cur) {
				keys_.keep(cur, "scene key");
				writeKey(k);
			}
		}
		if (bpmNow > 0.f)
			params[BPM_PARAM].setValue(bpmNow);
		// (lot2012 mesure3) its meter: on this bar line (the clock running), at once stopped
		if (!m.keepsMeter() && m.meter != meterSwitch_.shown(meterState_)) {
			if (running_)
				meterSwitch_.asked = m.meter;  // a scene that landed off the bar line (processClock takes the others)
			else {
				meterSwitch_.now(meterState_, m.meter, tick);
				publishMeter();  // (21/12) the machines read the meter published: stopped, it was never told
			}
		}
		char label[12], kt[24], tt[24];
		session::sharedMap().label(n, label, sizeof(label));
		scenemood::keyText(m, kt, sizeof(kt));
		if (m.keepsTempo())
			std::snprintf(tt, sizeof(tt), "kept");
		else if (tempoRamp_.active)
			std::snprintf(tt, sizeof(tt), "> %.1f over %d bar%s", static_cast<double>(m.bpm), scenemood::rampBars(m.ramp),
			              scenemood::rampBars(m.ramp) == 1 ? "" : "s");
		else
			std::snprintf(tt, sizeof(tt), "%.1f", static_cast<double>(m.bpm));
		if (m.keepsMeter())
			say("%s: KEY %s   TEMPO %s", label, kt, tt);
		else
			say("%s: KEY %s TEMPO %s %s", label, kt, tt, core::meter::name(m.meter));  // (lot2012 mesure3)
		bpmShowUntil_ = now_ + kBpmShowSeconds;
	}
	/// Over the Session page: REC on line 1, the KEY & TEMPO page.
	void renderSceneMood() {
		if ((recorder_.recording() || recorder_.finishing()) && !stage_.menu.held() && !sceneName_.open)
			sessionCanvas_.setBlock(0, 0, recText());
		if (moodPage_.open && moodPage_.scene >= 0) {
			char label[12];
			session::sharedMap().label(moodPage_.scene, label, sizeof(label));
			moodPage_.draw(sessionCanvas_, label, session::sharedMap().moods[moodPage_.scene]);
			jeu_.drawScene(sessionCanvas_, moodPage_.scene);  // (2026-11-17, SONS3 jeu) enc 5 TUNING
		}
	}
	/// A scene held: its key (Scales) and its tempo (the Tempo encoder), columns 4-5.
	void renderSceneHeldMood(int n) {
		if (!session::validScene(n))
			return;
		const scenemood::SceneMood& m = session::sharedMap().moods[n];
		char buf[24];
		sessionCanvas_.setColumn(1, 3, "Scales:");
		scenemood::keyText(m, buf, sizeof(buf));
		sessionCanvas_.setColumn(2, 3, buf);
		sessionCanvas_.setColumn(1, 4, "Tempo:");
		scenemood::tempoText(m, buf, sizeof(buf));
		sessionCanvas_.setColumn(2, 4, buf);
	}

	// --- the set to WAV (2026-11-05, wave 3, core/SetRecorder.hpp) ---------------------------
	char recTextBuf_[32] = {};
	/// "REC 02:31" (" !" = the disk was late, samples lost), "REC: finishing".
	const char* recText() {
		if (recorder_.finishing())
			std::snprintf(recTextBuf_, sizeof(recTextBuf_), "REC: finishing");
		else {
			setrec::elapsedText(recorder_.frames(), recorder_.rate(), recTextBuf_, sizeof(recTextBuf_));
			if (recorder_.dropped() > 0)
				std::strncat(recTextBuf_, " !", sizeof(recTextBuf_) - std::strlen(recTextBuf_) - 1);
		}
		return recTextBuf_;
	}
	/// Shift + Record on Session, the menu: start, or stop.
	void toggleRecording() {
		if (recorder_.recording() || recorder_.starting()) {
			char t[32];
			std::snprintf(t, sizeof(t), "%s", recText());
			recGate_.off();  // (lot 1212 jointures)
			recSongMode_ = false;
			recorder_.askStop();
			say("%s STOPPED  file: Core menu > recordings", t);  // (v6, L13) 68 characters at most
			return;
		}
		if (!isPrimary()) {  // (v6) a second Core hears nothing: its file was empty
			say("REC: the first Push Core records");
			return;
		}
		if (recorder_.finishing()) {
			say("REC: the last file is still being written, again in a moment");
			return;
		}
		recSaid_ = false;
		recError_ = 0;
		// (FIX5) the stems: the channels that have a machine now, then the returns
		int nst = 0;
		char stemName[setrec::kMaxStems][setrec::kStemNameLen];
		const char* stemNames[setrec::kMaxStems];
		if (recStems_.load(std::memory_order_relaxed) && isPrimary()) {
			for (int i = 0; i < kChannels && nst < setrec::kMaxStems - 1; i++) {
				if (!chHasSource_[i].load(std::memory_order_relaxed))
					continue;
				std::snprintf(stemName[nst], sizeof(stemName[nst]), "%d %s", i + 1, chName(i));
				stemCh_[nst++] = i;
			}
			std::snprintf(stemName[nst], sizeof(stemName[nst]), "FX RETURNS");
			stemCh_[nst++] = -1;
		}
		for (int k = 0; k < nst; k++)
			stemNames[k] = stemName[k];
		// (lot 1212 jointures) BOUNCE: N bars from the next bar line (stopped:
		// from the bar Play starts on), named for the scene, tempo and key.
		char base[96] = "";
		recGate_.off();
		recSongMode_ = false;
		const int bars = songrec::kBounceBars[bounce_ >= 0 && bounce_ < songrec::kBounces ? bounce_ : 0];
		if (bars > 0) {
			char label[12], key[32];
			session::sharedMap().label(session::validScene(rackScene_) ? rackScene_ : 0, label, sizeof(label));
			keyName(key, sizeof(key));
			songrec::fileBase(label, params[BPM_PARAM].getValue(), key, bars, base, sizeof(base));
			const int64_t tick = transport_.tick.load(std::memory_order_relaxed);
			const int64_t go = !running_ && core::meter::isBarLine(tick) ? tick : songrec::nextBar(tick - meterOrigin(), core::meter::ticksPerBar(), core::kPPQN) + meterOrigin();
			recGate_.arm(go, go + core::meter::bars(bars), false);
		}
		if (recorder_.askStart(1.f / sampleTime_, recFormat_.load(std::memory_order_relaxed), nst, stemNames, base[0] ? base : nullptr)) {
			if (bars > 0)
				say("BOUNCE %d bar%s from the next bar line%s", bars, bars == 1 ? "" : "s", nst > 0 ? " + stems" : "");
			else if (nst > 0)
				say("REC: master + %d stems to WAV  (user folder > PushRack)", nst);
			else
				say("REC: the master to WAV...   (user folder > PushRack > recordings)");
		}
		else
			recGate_.off();
	}
	/// (lot 1212 jointures) "F# Phrygian": the key of Core now.
	void keyName(char* out, size_t size) const {
		const livecore::Key k = currentKey();
		std::snprintf(out, size, "%s %s", theory::noteName(k.root), theory::mood(k.mood).name);
	}
	/// (lot 1212 jointures, ANALYSE_1212 chaine M1) SENTIER's REC SONG: the file
	/// opens now, its gate shut until the song's first bar (core/SongRec.hpp).
	void startSongRec(const char* name, float bpm) {
		if (recorder_.busy() || !isPrimary()) {
			say(recorder_.busy() ? "REC SONG: a file is being written, stop it first" : "REC: the first Push Core records");
			return;
		}
		recSaid_ = false;
		recError_ = 0;
		int nst = 0;
		char stemName[setrec::kMaxStems][setrec::kStemNameLen];
		const char* stemNames[setrec::kMaxStems];
		if (recStems_.load(std::memory_order_relaxed)) {
			for (int i = 0; i < kChannels && nst < setrec::kMaxStems - 1; i++) {
				if (!chHasSource_[i].load(std::memory_order_relaxed))
					continue;
				std::snprintf(stemName[nst], sizeof(stemName[nst]), "%d %s", i + 1, chName(i));
				stemCh_[nst++] = i;
			}
			std::snprintf(stemName[nst], sizeof(stemName[nst]), "FX RETURNS");
			stemCh_[nst++] = -1;
		}
		for (int k = 0; k < nst; k++)
			stemNames[k] = stemName[k];
		char key[32], base[96];
		keyName(key, sizeof(key));
		songrec::fileBase(name, bpm > 1.f ? bpm : params[BPM_PARAM].getValue(), key, 0, base, sizeof(base));
		recGate_.arm(-1, -1, false);
		recSongMode_ = true;
		if (!recorder_.askStart(1.f / sampleTime_, recFormat_.load(std::memory_order_relaxed), nst, stemNames, base)) {
			recGate_.off();
			recSongMode_ = false;
			return;
		}
		say("REC SONG > %s.wav%s", base, nst > 0 ? " + stems" : "");
	}
	/// At every sample (primary Core): SENTIER's REC SONG asked, its first bar
	/// and its end told; the clock stopped at the end of a song with a tail.
	void processSongRec(core::SongLink& sl) {
		const uint32_t ask = sl.recAsk.load(std::memory_order_acquire);
		if (ask != recAskSeen_) {
			recAskSeen_ = ask;
			char name[16];
			std::snprintf(name, sizeof(name), "%s", sl.recName);
			startSongRec(name, sl.recBpm.load(std::memory_order_relaxed));
		}
		if (recSongMode_ && recGate_.active()) {
			if (recGate_.state == songrec::Gate::ARMED && recGate_.goTick < 0) {
				const int64_t b = sl.recGoBar.load(std::memory_order_acquire);
				if (b >= 0)
					recGate_.goTick = core::meter::barTick(b);
			}
			if (recGate_.endTick < 0) {
				const int64_t b = sl.recEndBar.load(std::memory_order_acquire);
				if (b >= 0) {
					recGate_.endAt(core::meter::barTick(b), sl.recEndTail.load(std::memory_order_relaxed));
					if (recGate_.state == songrec::Gate::ARMED && recGate_.goTick < 0) {  // ended before it began
						recGate_.off();
						recorder_.askStop();
					}
				}
			}
		}
		if (recGate_.active() && !recorder_.busy())
			recGate_.off();  // the file could not open, or was stopped by the hand
		if (!recGate_.active())
			recSongMode_ = false;
		sl.recOn.store(recSongMode_ && recorder_.recording(), std::memory_order_relaxed);
		if (recStopClock_) {
			recStopClock_ = false;
			setRunning(false);
			say("REC SONG: the end, the tail rings out");
		}
	}
	/// Shift held: "REC 02:31 b33.2" in the third block while it records.
	void recOnShiftLine(char* line, size_t size) {
		if (!recorder_.recording() || size < 3 * push::kDisplayBlockWidth + 1)
			return;
		char buf[32];
		int64_t tick = transport_.tick.load(std::memory_order_relaxed);
		if (running_)
			std::snprintf(buf, sizeof(buf), "%s b%d.%d", recText(), static_cast<int>(core::meter::barIndex(tick)) + 1,
			              core::meter::beatInBar(tick) + 1);
		else
			std::snprintf(buf, sizeof(buf), "%s", recText());
		const size_t w = push::kDisplayBlockWidth;
		char field[push::kDisplayBlockWidth + 1];
		std::snprintf(field, sizeof(field), "%-*.*s", static_cast<int>(w), static_cast<int>(w), buf);
		size_t len = std::strlen(line);
		for (size_t i = len; i < 3 * w; i++)
			line[i] = ' ';
		if (len < 3 * w)
			line[3 * w] = 0;
		std::memcpy(line + 2 * w, field, w);
	}
	/// At every sample: the menu's asks (scenes' key & tempo, the recorder),
	/// what the writer thread has to say.
	void takeSceneAsks() {
		if (recAsk_.exchange(false, std::memory_order_acq_rel))
			toggleRecording();
		MoodAsk a;
		while (moodAsks_.pop(a)) {
			if (!session::validScene(a.scene))
				continue;
			a.m.sanitize();
			scenemood::SceneMood& cur = session::sharedMap().moods[a.scene];
			if (cur == a.m)
				continue;
			keepMap("scene %s key & tempo", a.scene);
			cur = a.m;
		}
#ifdef PUSHRACK_APP
		for (SceneAsk q; sceneAsks_.pop(q);)
			sceneDo(q);
		if (appFading_ && !xfade_.touching)
			appFading_ = false;  // another scene came
		appPlays_.store(chainRun_.playing() >= 0 ? chainRun_.playing() : rackScene_, std::memory_order_relaxed);
		appWaits_.store(chainRun_.waiting(), std::memory_order_relaxed);
		appFadeTo_.store(xfade_.touching || xfade_.active ? xfade_.sceneB : -1, std::memory_order_relaxed);
		appFade_.store(xfade_.x, std::memory_order_relaxed);
#endif
		if (recorder_.recording() && !recSaid_) {
			recSaid_ = true;
			// (FIX5) the file's name is 36 characters ("PushRack set 2026-11-19
			// 00-31-07.wav"): the line lost its "= stop"; its time is enough.
			const char* path = recorder_.path();
			size_t n = std::strlen(path);
			const char* tail = n > 12 ? path + n - 12 : path;  // "00-31-07.wav"
			if (recorder_.stems() > 0)
				say("REC > ...%s +%d stems  Shift + Record on Session = stop", tail, recorder_.stems());
			else
				say("REC > ...%s   Shift + Record on Session = stop", tail);
		}
		if (skipBack_.written() != skipWrittenSeen_) {  // (lot 1212 jointures)
			skipWrittenSeen_ = skipBack_.written();
			say(skipBack_.failed() ? "SKIP BACK: cannot write the file" : "SKIP BACK > recordings folder");
		}
		int err = recorder_.error();
		if (err != recError_) {
			recError_ = err;
			if (err == setrec::Recorder::E_OPEN)
				say("REC: cannot write in the recordings folder (Push Core's menu)");
			else if (err == setrec::Recorder::E_WRITE)
				say("REC: the disk refused (full?): the file is kept up to there");
		}
	}
	/// "sceneMoods": [null | {"root": n | null, "mood": n, "bpm": x | null, "ramp": n}] x 8
	/// ((2026-11-05) wave 4: up to 32, the eight of page A always).
	void sceneMoodsToJson(json_t* rootJ) {
		json_t* a = json_array();
		const int count = session::savedScenes([](int n) {
			const scenemood::SceneMood& m = session::sharedMap().moods[n];
			return m.isDefault() && m.ramp == 0;
		});
		for (int n = 0; n < count; n++) {
			const scenemood::SceneMood& m = session::sharedMap().moods[n];
			if (m.isDefault() && m.ramp == 0) {
				json_array_append_new(a, json_null());
				continue;
			}
			json_t* o = json_object();
			json_object_set_new(o, "root", m.keepsKey() ? json_null() : json_integer(m.root));
			json_object_set_new(o, "mood", json_integer(m.mood));
			json_object_set_new(o, "bpm", m.keepsTempo() ? json_null() : json_real(m.bpm));
			json_object_set_new(o, "ramp", json_integer(m.ramp));
			if (!m.keepsMeter())
				json_object_set_new(o, "meter", json_integer(m.meter));  // (lot2012 mesure3) absent = KEEP
			json_array_append_new(a, o);
		}
		json_object_set_new(rootJ, "sceneMoods", a);
	}
	/// No key: KEEP everywhere when the patch has its scenes ("sceneMap"),
	/// else left as they are (a second Core).
	void sceneMoodsFromJson(json_t* rootJ) {
		json_t* a = json_object_get(rootJ, "sceneMoods");
		if (!a && !json_object_get(rootJ, "sceneMap"))
			return;
		for (int n = 0; n < session::kScenes; n++) {  // (2026-11-05) wave 4: the 32 (a shorter list: KEEP beyond)
			json_t* o = a ? json_array_get(a, n) : nullptr;
			scenemood::SceneMood m;
			if (json_is_object(o)) {
				json_t* r = json_object_get(o, "root");
				json_t* b = json_object_get(o, "bpm");
				m.root = static_cast<int8_t>(json_is_integer(r) ? json_integer_value(r) : scenemood::kKeep);
				json_int_t md = json_integer_value(json_object_get(o, "mood"));
				m.mood = static_cast<int8_t>(md >= 0 && md < theory::kMoodCount ? md : 0);  // (GAMMES) before the cast (256 became 0)
				m.bpm = json_is_number(b) ? static_cast<float>(json_number_value(b)) : 0.f;
				m.ramp = static_cast<uint8_t>(std::max<json_int_t>(0, json_integer_value(json_object_get(o, "ramp"))));
				json_t* me = json_object_get(o, "meter");  // (lot2012 mesure3) absent = KEEP
				m.meter = static_cast<int8_t>(json_is_integer(me) && json_integer_value(me) >= 0 && json_integer_value(me) < core::meter::kCount ? json_integer_value(me) : scenemood::kKeep);
				m.sanitize();
			}
			session::sharedMap().moods[n] = m;
		}
	}
	json_t* recordToJson() {
		json_t* o = json_object();
		json_object_set_new(o, "format", json_integer(recFormat_.load(std::memory_order_relaxed)));
		json_object_set_new(o, "stems", json_boolean(recStems_.load(std::memory_order_relaxed)));  // (FIX5)
		json_object_set_new(o, "bounce", json_integer(bounce_));  // (lot 1212 jointures)
		json_object_set_new(o, "skipBack", json_boolean(skipBack_.wanted()));
		json_object_set_new(o, "refFile", json_string(refPath_.c_str()));
		json_object_set_new(o, "refTrim", json_real(refTrimDb_));
		json_object_set_new(o, "refMatch", json_boolean(refMatch_));
		json_object_set_new(o, "setTakes", json_boolean(sets_.takesIn.load()));
		return o;
	}
	void recordFromJson(json_t* o) {
		json_t* f = o ? json_object_get(o, "format") : nullptr;
		recFormat_.store(json_integer_value(f) == setrec::F_FLOAT32 ? setrec::F_FLOAT32 : setrec::F_PCM24, std::memory_order_relaxed);
		json_t* st = o ? json_object_get(o, "stems") : nullptr;  // (FIX5) none (a patch of before): off
		recStems_.store(st && json_is_true(st), std::memory_order_relaxed);
		json_t* bo = o ? json_object_get(o, "bounce") : nullptr;  // (lot 1212 jointures) none: FREE
		bounce_ = bo ? math::clamp(static_cast<int>(json_integer_value(bo)), 0, songrec::kBounces - 1) : 0;
		skipBack_.want(o && json_is_true(json_object_get(o, "skipBack")));
		json_t* rf = o ? json_object_get(o, "refFile") : nullptr;  // (lot 1212 jointures) REF
		refPath_ = rf && json_is_string(rf) ? json_string_value(rf) : "";
		json_t* rt = o ? json_object_get(o, "refTrim") : nullptr;
		refTrimDb_ = rt ? math::clamp(static_cast<float>(json_number_value(rt)), -12.f, 12.f) : 0.f;
		json_t* rm = o ? json_object_get(o, "refMatch") : nullptr;
		refMatch_ = !rm || json_is_true(rm);
		refPending_ = !refPath_.empty();  // read when the view first opens
		sets_.takesIn.store(o && json_is_true(json_object_get(o, "setTakes")));  // absent: OUT, as before
	}

	// --- (v3-live, 2026-11-23) THE LIVE: SETS (core/LiveSets.hpp) ---------------------------
	// User on the Session page = the SETS page (again = back to the clips):
	//   the four top rows   the 32 sets (row 8 = SET 01-08 ... row 5 = 25-32):
	//                       a pad = that set lands on QUANT (again = taken back),
	//                       Shift + a pad = now, Duplicate + a pad = the rack saved
	//                       there, Delete + a pad = erased, Select + a pad = its NAME.
	//                       Green = it plays, blinking = it waits, amber = saved.
	//   row 4               QUANT: NOW, BEAT, 1, 2, 4, 8, 16 BARS (encoder 1 too).
	//   row 3               SYNC: OFF, LEAD (Core sends the MIDI clock), FOLLOW.
	//   row 2               REC: the live to WAV (Record too), STEMS, 24-bit, 32-bit float.
	//   scene buttons 1-4   which row of sets line 2 names.
	std::atomic<int> setsQuantAsk_{-1};  // the menu's QUANT (the UI thread)
	int setsTurnAcc_[2] = {};
	int setsConfirm_ = -1;  // (v6, L2 / L4) the pad that waits for its second press (+100: a save)
	double setsConfirmAt_ = 0.0;
	void setsToggle() {
		setsView_ = !setsView_;
		setsRow_ = -1;
		if (setsView_) {
			const livesets::Shelf& sh = sets_.shelf.read();
			if (sh.count() == 0)
				say("SETS: Duplicate + a top pad = save the whole rack there  User = back");
			else
				say("SETS: a pad = that set on %s   Shift + pad = now   User = back", livesets::quantName(sets_.lander.quant));
		}
		else
			say("SESSION   (User = SETS)");
	}
	const char* setName(int slot) { return sets_.nameOf(slot); }
	/// (corr flux F2) Shift + Undo on SETS: the set that played before the last recall, at once.
	void setsBefore() {
		if (!sets_.hasBefore.load(std::memory_order_acquire)) {
			say("SETS: no set of before yet");
			return;
		}
		setsConfirm_ = -1;
		if (!sets_.lander.ask(livesets::kBeforeSlot, true))
			say("BEFORE: taken back");
		else
			say("SETS: back to the set of before");
	}
	void setsPad(int slot) {
		if (slot < 0 || slot >= livesets::kSets)
			return;
		setsRow_ = slot / 8;
		const livesets::Shelf& sh = sets_.shelf.read();
		const char* nm = setName(slot);
		if (duplicateHeld_) {
			// (v6, L2) a set already there: a second press within 2 s writes over
			// it (the old one goes to .trash).
			if (sh.has[slot] && !(setsConfirm_ == slot + 100 && now_ - setsConfirmAt_ < 2.0)) {
				setsConfirm_ = slot + 100;
				setsConfirmAt_ = now_;
				say("SET %02d exists: again=overwrite", slot + 1);
				return;
			}
			setsConfirm_ = -1;
			sets_.lander.saveAsk.store(slot, std::memory_order_release);
			say("%s: saving the whole rack...", nm);
			return;
		}
		if (deleteHeld_) {
			if (!sh.has[slot])
				say("%s: empty already", nm);
			else
				sets_.lander.eraseAsk.store(slot, std::memory_order_release);
			return;
		}
		if (selectHeld_) {
			if (!sh.has[slot]) {
				say("%s: empty   (Duplicate + it = save the rack here first)", nm);
				return;
			}
			setName_.start(nm);
			std::snprintf(setName_.from, sizeof(setName_.from), "%s", nm);
			std::snprintf(setName_.msg, sizeof(setName_.msg), "turn encoders 1-8   User = this name   Delete = keep");
			setNameOf_ = slot;
			return;
		}
		if (!sh.has[slot]) {
			say("%s: empty   Duplicate + it = the whole rack saved here", nm);
			return;
		}
		// (v6, L4) the set that plays: a second press within 2 s reloads it (a
		// touch by mistake lost all that was played since its save).
		if (slot == sets_.lander.current && sets_.lander.pending() < 0 && !(setsConfirm_ == slot && now_ - setsConfirmAt_ < 2.0)) {
			setsConfirm_ = slot;
			setsConfirmAt_ = now_;
			say("SET %02d plays: again=reload", slot + 1);
			return;
		}
		setsConfirm_ = -1;
		if (!sets_.lander.ask(slot, shift_ || !running_))
			say("%s: taken back", nm);
		else if (shift_ || !running_ || sets_.lander.quant == livesets::Q_NOW)
			say("%s: now  %s", nm, sh.info[slot]);  // (lot 1212 jointures) its date, tempo, key
		else if (sh.info[slot][0])
			say("%s: on %s  %s", nm, livesets::quantName(sets_.lander.quant), sh.info[slot]);
		else
			say("%s: on %s   (the same pad again = taken back)", nm, livesets::quantName(sets_.lander.quant));
	}
	void setSyncMode(int mode) {
		mode = mode < 0 ? 0 : (mode >= midisync::MODE_COUNT ? midisync::MODE_COUNT - 1 : mode);
		if (mode != syncMode_.load(std::memory_order_relaxed)) {
			// (v6, L1) the MIDI clock's state of before forgotten: back in FOLLOW,
			// Core was held at the old tick + 1 (it went back, off the grid).
			follow_ = midisync::Follow();
			followHas_ = false;
			followAdopt_ = running_;
		}
		syncMode_.store(mode, std::memory_order_relaxed);
		bool in = syncIn_.getDeviceId() >= 0, out = syncOut_.getDeviceId() >= 0;
		if (mode == midisync::LEAD)
			say(out ? "SYNC LEAD: Core sends the MIDI clock (Start / Stop with Play)" : "SYNC LEAD: choose the MIDI out port   Core's menu > SYNC");
		else if (mode == midisync::FOLLOW)
			say(in ? "SYNC FOLLOW: Core follows the MIDI clock (Start / Stop / tempo)" : "SYNC FOLLOW: choose the MIDI in port   Core's menu > SYNC");
		else if (mode == midisync::LINK)
			say("SYNC LINK: Ableton Link, the tempo and bar of Live and the others");
		else
			say("SYNC OFF: Core's own clock");
	}
	void setsEvent(const PushEvent& e) {
		using T = PushEvent::Type;
		if (e.type == T::SceneButton) {
			if (e.down && e.index < 4)
				setsRow_ = e.index;
			return;
		}
		if (e.type == T::LowerButton) {  // (lot 0812C live) HOLD ON SET
			if (e.down)
				holdOnSetButton(e.index);
			return;
		}
		if (e.type != T::PadDown)
			return;
		int row = e.row, col = e.col;
		if (row >= 4) {
			setsPad((7 - row) * 8 + col);
			return;
		}
		if (row == 0) {  // (lot 0812C live) SONG RAMP, LAUNCH ON RELEASE
			if (col < kSongRampCount) {
				songRamp_ = col;
				songRampSong_ = 0;  // (corr genres) the hand's for the songs too
				if (songRampBars(col) > 0)
					say("SONG RAMP %d bars: set, song glide", songRampBars(col));
				else
					say("SONG RAMP off: the tempo jumps");
			}
			else if (col == 7) {
				launchOnRelease_ = !launchOnRelease_;
				say(launchOnRelease_ ? "LAUNCH ON RELEASE on" : "LAUNCH ON RELEASE off");
			}
			return;
		}
		if (row == 3) {
			if (col < livesets::Q_COUNT) {
				sets_.lander.quant = col;
				say("SETS land on: %s", livesets::quantName(col));
			}
			return;
		}
		if (row == 2) {
			if (col < midisync::MODE_COUNT)
				setSyncMode(col);
			else if (col == 4 || col == 5) {  // (lot 1212 jointures) LEAD's OFFSET -/+ 5 ms
				syncDelay_.step(col == 5 ? 1 : -1);
				say("MIDI CLOCK OFFSET +%d ms  (LEAD: the clock sent later)", syncDelay_.ms);
			}
			return;
		}
		if (row == 1) {
			switch (col) {
				case 0: toggleRecording(); break;
				case 1: {
					bool v = !recStems_.load(std::memory_order_relaxed);
					recStems_.store(v, std::memory_order_relaxed);
					say(recorder_.busy() ? "STEMS %s from the next recording" : "STEMS %s: a WAV per machine + the FX returns", v ? "ON" : "OFF");
					break;
				}
				case 2:
				case 3:
					recFormat_.store(col == 2 ? setrec::F_PCM24 : setrec::F_FLOAT32, std::memory_order_relaxed);
					say(col == 2 ? "REC: WAV 24-bit" : "REC: WAV 32-bit float (nothing clips)");
					break;
				case 4:  // (lot 1212 jointures) BOUNCE: FREE, 1, 2, 4, 8, 16 bars
					bounce_ = (bounce_ + (shift_ ? songrec::kBounces - 1 : 1)) % songrec::kBounces;
					say(bounce_ ? "BOUNCE %s: REC = from the next bar" : "BOUNCE %s: REC as before", songrec::kBounceNames[bounce_]);
					break;
				case 5:  // (lot 1212 jointures) SKIP BACK: on; on: the last 3 min to a WAV; Shift: off
					if (shift_) {
						skipBack_.want(false);
						say("SKIP BACK off: its memory freed");
					}
					else if (!skipBack_.wanted()) {
						skipBack_.want(true);
						say("SKIP BACK on: tap = the last 3 min");
					}
					else if (skipBack_.askKeep(1.f / sampleTime_))
						say("SKIP BACK: the last %.0f s to a WAV", static_cast<double>(std::min(skipBack_.keepSeconds, skipBack_.heldSeconds())));
					else
						say("SKIP BACK: a moment, still writing");
					break;
				case 6:  // (lot 1212 jointures) REF: the reference and the spectrum (Volume)
					refViewOpen();
					break;
				case 7: {  // (lot 1212 jointures) RECOLTE IN: the sets saved from now hold RECOLTE and its loops
					bool on = !sets_.takesIn.load();
					sets_.takesIn.store(on);
					say(on ? "RECOLTE IN: a set saved keeps its loops" : "RECOLTE OUT: it keeps its own (stage)");
					break;
				}
				default: break;
			}
		}
	}
	/// (lot 0812C live, D4) The SETS page, a button of the row above the pads:
	/// that column's machine (as on Session) held through a recall, or not.
	void holdOnSetButton(int k) {
		fillSession();
		int i = session_.at(k);
		Instrument* inst = i >= 0 ? sessionOwner_[i] : nullptr;
		if (!inst) {
			say("HOLD: no machine there");
			return;
		}
		const int64_t id = inst->id;
		int freeAt = -1;
		for (int h = 0; h < livesets::RackSets::kHeldMax; h++) {
			int64_t v = sets_.held[h].load(std::memory_order_relaxed);
			if (v == id) {
				sets_.held[h].store(-1, std::memory_order_relaxed);
				say("%s: changes with the set", inst->pushName());
				return;
			}
			if (v < 0 && freeAt < 0)
				freeAt = h;
		}
		if (freeAt < 0) {
			say("HOLD: 16 machines held already");
			return;
		}
		sets_.held[freeAt].store(id, std::memory_order_relaxed);
		say("%s: HOLD, plays on over a set", inst->pushName());
	}
	/// Encoder 1 = QUANT, encoder 2 = SYNC (three detents a step).
	void setsTurn(int n, int delta) {
		if (n > 1)
			return;
		int& acc = setsTurnAcc_[n];
		if ((acc > 0 && delta < 0) || (acc < 0 && delta > 0))
			acc = 0;
		acc += delta;
		int steps = acc / 3;
		acc -= steps * 3;
		if (!steps)
			return;
		if (n == 0) {
			sets_.lander.quant = livesets::clampQuant(sets_.lander.quant + steps);
			say("SETS land on: %s", livesets::quantName(sets_.lander.quant));
		}
		else
			setSyncMode(syncMode_.load(std::memory_order_relaxed) + steps);
	}
	bool setNameEvent(const PushEvent& e) {
		if (!pages_.up(Overlay::Session) || !setsView_ || setNameOf_ < 0) {
			setName_.close();
			setNameOf_ = -1;
			return false;
		}
		core::NamePage::Act act = core::NamePage::kNone;
		bool taken = setName_.onEvent(e, act);
		int n = setNameOf_;
		if (act == core::NamePage::kConfirm) {
			char text[core::NamePage::kLen + 1];
			setName_.name(text, sizeof(text));
			livesets::cleanName(text, n, setNameText_, sizeof(setNameText_));
			setNameAsk_.store(n, std::memory_order_release);
			setName_.close();
			setNameOf_ = -1;
			say("SET %02d: %s", n + 1, setNameText_);
		}
		else if (act == core::NamePage::kCancel) {
			setNameOf_ = -1;
			say("SET %02d: its name kept", n + 1);
		}
		return taken;
	}
#ifdef PUSHRACK_TESTHOOKS
	// Rack -h checks (the report): PUSHRACK_LIVE_TEST="run@0.5;rec@1;save=31@3;load=31@6;rec@9"
	// (seconds of Core's clock): what the hand would do, without a Push.
	// (v6, L14) Built only with -DPUSHRACK_TESTHOOKS.
	struct LiveTestStep {
		double at = 0.0;
		char what[8] = {};
		int slot = -1;
		bool done = false;
	};
	std::vector<LiveTestStep> liveTest_;
	void liveTestParse() {
		const char* env = std::getenv("PUSHRACK_LIVE_TEST");
		if (!env)
			return;
		std::string all(env);
		size_t pos = 0;
		while (pos < all.size()) {
			size_t end = all.find(';', pos);
			std::string tok = all.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
			pos = end == std::string::npos ? all.size() : end + 1;
			LiveTestStep st;
			size_t at = tok.find('@');
			if (at == std::string::npos)
				continue;
			st.at = std::atof(tok.c_str() + at + 1);
			std::string head = tok.substr(0, at);
			size_t eq = head.find('=');
			if (eq != std::string::npos) {
				st.slot = std::atoi(head.c_str() + eq + 1);
				head = head.substr(0, eq);
			}
			std::snprintf(st.what, sizeof(st.what), "%s", head.c_str());
			liveTest_.push_back(st);
		}
	}
	void liveTestRun() {
		for (LiveTestStep& st : liveTest_) {
			if (st.done || now_ < st.at)
				continue;
			st.done = true;
			std::string w = st.what;
			if (w == "run")
				setRunning(true);
			else if (w == "rec")
				toggleRecording();
			else if (w == "stems")
				recStems_.store(true, std::memory_order_relaxed);
			else if (w == "save" && st.slot >= 0)
				sets_.lander.saveAsk.store(st.slot, std::memory_order_release);
			else if (w == "load" && st.slot >= 0)
				sets_.lander.ask(st.slot, false);
			else if (w == "now" && st.slot >= 0)
				sets_.lander.ask(st.slot, true);
			else if (w == "quant" && st.slot >= 0)
				sets_.lander.quant = livesets::clampQuant(st.slot);
			else if (w == "before")  // (corr flux F2) Shift + Undo on the SETS page
				setsBefore();
		}
	}
#endif
	/// Every frame (60 Hz): what the UI thread did with the sets.
	void setsTake() {
#ifdef PUSHRACK_TESTHOOKS
		if (!liveTest_.empty())
			liveTestRun();
#endif
		if (setsView_ && pages_.page == Overlay::None)
			setsView_ = false;  // the Session page closed: it opens on its clips again
		livesets::Lander& L = sets_.lander;
		L.lead = livesets::leadTicks(sets_.lastLandMs.load(std::memory_order_relaxed), params[BPM_PARAM].getValue());
		int q = setsQuantAsk_.exchange(-1, std::memory_order_acq_rel);
		if (q >= 0)
			L.quant = livesets::clampQuant(q);
		if (L.takeLanded()) {
			int left = sets_.modulesLeftOut.load(std::memory_order_relaxed);
			int extra = sets_.modulesExtra.load(std::memory_order_relaxed);
			if (sets_.audioOfNow[0])  // (corrlis, S3) a set of before: their recordings are not in it
				say("%.10s: recordings of now kept: %s", setName(L.current), sets_.audioOfNow);
			else if (left > 0)
				say("SET %s plays   (%d module%s of it not in this rack)", setName(L.current), left, left == 1 ? "" : "s");
			else if (extra > 0)  // (v6, L11) a SENTIER added since plays on over it
				say("SET %s: %d of the rack not in it", setName(L.current), extra);
			else if (sets_.modulesHeld.load(std::memory_order_relaxed) > 0)  // (lot 0812C live) HOLD ON SET
				say("SET %s: %d held, play on", setName(L.current), sets_.modulesHeld.load(std::memory_order_relaxed));
			else if (sets_.modulesKept.load(std::memory_order_relaxed) > 0)  // (v10) RECOLTE does not travel
				say("SET %s plays   (%d modules, RECOLTE keeps its loops)", setName(L.current), sets_.modulesLanded.load(std::memory_order_relaxed));
			else
				say("SET %s plays   (%d modules)", setName(L.current), sets_.modulesLanded.load(std::memory_order_relaxed));
		}
		int f = L.failed.exchange(-1, std::memory_order_acq_rel);
		if (f >= 0) {
			if (L.pending() == f)
				L.cancel();
			say("%s: its file cannot be read (sets folder: Core's menu)", setName(f));
		}
		int sv = L.saved.exchange(-1, std::memory_order_acq_rel);
		if (sv >= 0)
			L.current = sv;
		uint32_t ser = sets_.saidSerial.load(std::memory_order_acquire);
		if (ser != setsSaidSeen_) {
			setsSaidSeen_ = ser;
			int slot = sets_.saidSlot.load(std::memory_order_relaxed);
			switch (sets_.saidWhat.load(std::memory_order_relaxed)) {
				case livesets::RackSets::S_SAVED: say("%s SAVED: the whole rack (patterns, sounds, mix, FX, Core)", setName(slot)); break;
				case livesets::RackSets::S_ERASED: say("SET %02d erased   (the file: sets > .trash)", slot + 1); break;
				case livesets::RackSets::S_WRITE_FAILED: say("SET %02d: the disk refused, not saved", slot + 1); break;
				case livesets::RackSets::S_BUSY: say("SET %02d: the last set is still being written, again in a moment", slot + 1); break;
				case livesets::RackSets::S_NOTHING: say("SETS: no PushRack module in the rack"); break;
				default: break;
			}
		}
	}
	/// The SETS page: pads, scene buttons, lines 1-3 (line 4 stays Core's).
	void renderSets() {
		using push::PushColor;
		using push::PadAnim;
		core::Canvas& c = sessionCanvas_;
		c.clear();
		const livesets::Shelf& sh = sets_.shelf.read();
		livesets::Lander& L = sets_.lander;
		const int pend = L.pending();
		const bool ready = pend >= 0 && L.ready.load(std::memory_order_relaxed) == pend;
		for (int slot = 0; slot < livesets::kSets; slot++) {
			int row = 7 - slot / 8, col = slot % 8;
			if (slot == pend)
				c.setPad(row, col, ready ? PushColor::Green : PushColor::Yellow, ready ? PadAnim::BlinkQuarter : PadAnim::PulseFast);
			else if (slot == L.current && sh.has[slot])
				c.setPad(row, col, PushColor::Green);
			else if (sh.has[slot])
				c.setPad(row, col, PushColor::Amber);
		}
		for (int q = 0; q < livesets::Q_COUNT; q++)
			c.setPad(3, q, q == L.quant ? PushColor::White : PushColor::DarkGrey);
		const int mode = syncMode_.load(std::memory_order_relaxed);
		c.setPad(2, 0, mode == midisync::OFF ? PushColor::White : PushColor::DarkGrey);
		c.setPad(2, 1, mode == midisync::LEAD ? PushColor::Green : PushColor::DarkGrey);
		if (mode == midisync::FOLLOW)
			c.setPad(2, 2, followHas_ ? PushColor::Green : PushColor::Amber, followHas_ ? PadAnim::Steady : PadAnim::PulseFast);
		else
			c.setPad(2, 2, PushColor::DarkGrey);
		if (mode == midisync::LINK)
			c.setPad(2, 3, linkHas_ ? PushColor::Green : PushColor::Amber, linkHas_ ? PadAnim::Steady : PadAnim::PulseFast);
		else
			c.setPad(2, 3, PushColor::DarkGrey);
		c.setPad(2, 4, syncDelay_.ms > 0 ? PushColor::Sky : PushColor::DarkGrey);  // (lot 1212 jointures) OFFSET -
		c.setPad(2, 5, syncDelay_.ms > 0 ? PushColor::Sky : PushColor::DarkGrey);  // OFFSET +
		const bool rec = recorder_.busy();
		c.setPad(1, 0, rec ? PushColor::Red : PushColor::RedDim, rec ? PadAnim::PulseBeat : PadAnim::Steady);
		c.setPad(1, 1, recStems_.load(std::memory_order_relaxed) ? PushColor::Yellow : PushColor::DarkGrey);
		const int fmt = recFormat_.load(std::memory_order_relaxed);
		c.setPad(1, 2, fmt == setrec::F_PCM24 ? PushColor::White : PushColor::DarkGrey);
		c.setPad(1, 3, fmt == setrec::F_FLOAT32 ? PushColor::White : PushColor::DarkGrey);
		c.setPad(1, 4, bounce_ > 0 ? PushColor::Orange : PushColor::DarkGrey);  // (lot 1212 jointures) BOUNCE
		c.setPad(1, 5, skipBack_.writing() ? PushColor::Red : skipBack_.ready() ? PushColor::Sky : PushColor::DarkGrey,
		         skipBack_.writing() ? PadAnim::PulseFast : PadAnim::Steady);  // SKIP BACK
		c.setPad(1, 6, ref_.name()[0] ? PushColor::Orange : PushColor::DarkGrey);  // (lot 1212 jointures) REF
		c.setPad(1, 7, sets_.takesIn.load(std::memory_order_relaxed) ? PushColor::Lime : PushColor::DarkGrey);  // RECOLTE IN
		int showRow = setsRow_ >= 0 ? setsRow_ : (L.current >= 0 ? L.current / 8 : (pend >= 0 ? pend / 8 : 0));
		for (int k = 0; k < 4; k++)
			c.setScene(k, k == showRow ? push::ButtonColor::Green : push::ButtonColor::Amber, k == showRow ? push::Led::Full : push::Led::Dim);
		// line 1: the set that plays, the one that waits, REC, SYNC
		char buf[40];
		const int64_t tick = transport_.tick.load(std::memory_order_relaxed);
		std::snprintf(buf, sizeof(buf), "SETS %s", L.current >= 0 ? setName(L.current) : "");
		c.setBlock(0, 0, buf);
		livesets::waitText(L, tick, running_, pend >= 0 ? setName(pend) : "", buf, sizeof(buf));
		c.setBlock(0, 1, buf[0] ? buf : livesets::quantName(L.quant));
		if (!rec && bounce_ > 0) {  // (lot 1212 jointures) "REC 8 BARS"
			std::snprintf(buf, sizeof(buf), "REC %s%s", songrec::kBounceNames[bounce_], recStems_.load(std::memory_order_relaxed) ? " +ST" : "");
			c.setBlock(0, 2, buf);
		}
		else
			c.setBlock(0, 2, rec ? recText() : (recStems_.load(std::memory_order_relaxed) ? "REC off  STEMS" : "REC off"));
		if (mode == midisync::LEAD)
			std::snprintf(buf, sizeof(buf), "MIDI LEAD %.1f", static_cast<double>(params[BPM_PARAM].getValue()));
		else if (mode == midisync::FOLLOW && followHas_)
			std::snprintf(buf, sizeof(buf), "FOLLOW %.1f", follow_.bpm());
		else if (mode == midisync::FOLLOW)
			std::snprintf(buf, sizeof(buf), "FOLLOW: no clock");
		else if (mode == midisync::LINK) {
			int peers = linkPeers_.load(std::memory_order_relaxed);
			std::snprintf(buf, sizeof(buf), "LINK %.1f %dp", linkTempo_, peers);  // (v6, L13) 17 a block
		}
		else
			std::snprintf(buf, sizeof(buf), "SYNC OFF");
		c.setBlock(0, 3, buf);
		// line 2: the names of the row shown
		for (int k = 0; k < 8; k++) {
			int slot = showRow * 8 + k;
			c.setColumn(1, k, sh.has[slot] ? setName(slot) : "--");
		}
		// line 3: what the lower rows are
		// (v6, L13) 17 characters a block: LNK and 32 were cut.
		c.setBlock(2, 0, "4:QUANT 3:OFF LD");
		c.setBlock(2, 1, "3:FOL LNK  2:REC");
		c.setBlock(2, 2, "2:STEM 24 32");
		c.setBlock(2, 3, launchOnRelease_ ? "1:RAMP  8:REL on" : "1:RAMP  8:REL");  // (lot 0812C live)
		// (lot 0812C live) the lowest row: SONG RAMP, LAUNCH ON RELEASE; the
		// row above the pads: HOLD ON SET, lit = that machine held.
		for (int q = 0; q < kSongRampCount; q++)
			c.setPad(0, q, q == songRamp_ ? PushColor::White : (songRampSong_ > 0 && q == songRampSong_ ? PushColor::Grey : PushColor::DarkGrey));  // (corr genres) the songs' ramp, grey
		c.setPad(0, 7, launchOnRelease_ ? PushColor::Green : PushColor::DarkGrey);
		fillSession();
		for (int k = 0; k < push::kRowButtons; k++) {
			int i = session_.at(k);
			Instrument* inst = i >= 0 ? sessionOwner_[i] : nullptr;
			if (inst)
				c.setLower(k, push::ButtonColor::Amber, sets_.isHeld(inst->id) ? push::Led::Full : push::Led::Dim);
		}
		setName_.draw(c);
		renderCanvas(c);
	}
	/// A set about to be put in place: what of Core is the player's, not the set's.
	void keepCoreOwn(json_t* mj) {
		json_t* data = json_object_get(mj, "data");
		if (json_is_object(data)) {
			json_object_del(data, "io");      // the Push's MIDI ports
			json_object_del(data, "record");  // the recorder (it goes on recording)
			json_object_del(data, "sync");
			json_object_del(data, "launchXl");  // (lot 0612) the XL's ports
			json_object_del(data, "sets");
			json_object_set_new(data, "setRecall", json_true());  // dataFromJson: a set, not a patch
			// (lot 0812C live, ANALYSE_0712 s_live N3) the rack's ENERGY and
			// EVERYBODY ON THE BAR stay the player's: a strip held up for a
			// build fell back to the set's at its landing.
			json_object_del(data, "rackEnergy");
			json_object_del(data, "sceneOnBar");
		}
		// (lot 0812C live, D4) SONG RAMP: the set's tempo reached over bars,
		// from the tempo that plays (dataFromJson starts the ramp), not written.
		const bool rampIt = songRampBars(songRamp_) > 0 && running_ && syncMode_.load(std::memory_order_relaxed) == midisync::OFF;
		json_t* ps = json_object_get(mj, "params");
		if (json_is_array(ps)) {
			json_t* keep = json_array();
			for (size_t i = 0; i < json_array_size(ps); i++) {
				json_t* p = json_array_get(ps, i);
				json_t* id = json_object_get(p, "id");
				int k = json_is_integer(id) ? static_cast<int>(json_integer_value(id)) : static_cast<int>(i);
				if (k == RUN_PARAM || k == METRO_PARAM || k == MASTER_PARAM)
					continue;  // the transport runs on, the click and the level are the player's
				// (v6, L6) synced (LINK, LEAD, FOLLOW): the tempo stays the network's
				// (a set recalled moved Live's tempo, the DAW's, everyone's on Link).
				if (k == BPM_PARAM && syncMode_.load(std::memory_order_relaxed) != midisync::OFF)
					continue;
				if (k == BPM_PARAM && rampIt && json_is_object(data) && json_is_number(json_object_get(p, "value"))) {
					json_object_set_new(data, "setRampBpm", json_real(json_number_value(json_object_get(p, "value"))));
					continue;  // (lot 0812C live) glided to, not written
				}
				json_array_append(keep, p);
			}
			json_object_set_new(mj, "params", keep);
		}
	}
	json_t* setsToJson() {
		json_t* o = json_object();
		json_object_set_new(o, "quant", json_integer(sets_.lander.quant));
		json_object_set_new(o, "current", json_integer(sets_.lander.current));
		// (lot 0812C live) SONG RAMP, LAUNCH ON RELEASE, HOLD ON SET (absent = off)
		json_object_set_new(o, "songRamp", json_integer(songRamp_));
		json_object_set_new(o, "songRampSong", json_integer(songRampSong_));  // (corr genres, T41)
		json_object_set_new(o, "launchOnRelease", json_boolean(launchOnRelease_));
		json_t* h = json_array();
		for (const auto& id : sets_.held)
			if (id.load(std::memory_order_relaxed) >= 0)
				json_array_append_new(h, json_integer(id.load(std::memory_order_relaxed)));
		json_object_set_new(o, "holdOnSet", h);
		return o;
	}
	void setsFromJson(json_t* o) {
		json_t* q = o ? json_object_get(o, "quant") : nullptr;
		json_t* c = o ? json_object_get(o, "current") : nullptr;
		sets_.lander.quant = q ? livesets::clampQuant(static_cast<int>(json_integer_value(q))) : livesets::Q_BAR;
		int cur = c ? static_cast<int>(json_integer_value(c)) : -1;
		sets_.lander.current = cur >= 0 && cur < livesets::kSets ? cur : -1;
		json_t* r = o ? json_object_get(o, "songRamp") : nullptr;
		songRamp_ = r ? math::clamp(static_cast<int>(json_integer_value(r)), 0, kSongRampCount - 1) : 0;
		// (corr genres, T41) absent (a patch of before) = SONG RAMP's for the songs, as before
		json_t* rs = o ? json_object_get(o, "songRampSong") : nullptr;
		songRampSong_ = rs ? math::clamp(static_cast<int>(json_integer_value(rs)), 0, kSongRampCount - 1) : 0;
		launchOnRelease_ = o && json_is_true(json_object_get(o, "launchOnRelease"));
		json_t* h = o ? json_object_get(o, "holdOnSet") : nullptr;
		for (int k = 0; k < livesets::RackSets::kHeldMax; k++) {
			json_t* v = json_array_get(h, static_cast<size_t>(k));
			sets_.held[k].store(json_is_integer(v) ? static_cast<int64_t>(json_integer_value(v)) : -1, std::memory_order_relaxed);
		}
	}

	// --- (lot 0612) the LAUNCH CONTROL XL (core/LaunchXl.hpp) -------------------------------
#ifdef PUSHRACK_APP
	/// (app) Audio thread: a pad played without a Push. The machine it is for takes
	/// the pads first, on its page of notes; a release moves nothing.
	int64_t appNoteAt_ = -1;  // Note pressed for it: what the machine shows follows a little later
	void appPad(const appcore::PadAsk& q, int64_t frame, float rate) {
		if (q.e.type != PushEvent::Type::PadUp && q.e.type != PushEvent::Type::ChannelPressure) {
			Instrument* inst = byId(q.machine);
			const bool moves = inst && inst != focused_;
			if (pages_.page != Overlay::None)
				closePage();
			if (moves)
				setFocus(inst);
			if (focused_ && (moves || q.notes) && (moves || appNoteAt_ < 0 || frame - appNoteAt_ > int64_t(0.25f * rate) || frame < appNoteAt_)) {
				const Canvas& fc = focused_->frontCanvas();
				const Led clip = fc.buttons[static_cast<uint8_t>(push::Button::Clip)], track = fc.buttons[static_cast<uint8_t>(push::Button::Track)];
				if (clip == Led::Full || clip == Led::Blink || track == Led::Full) {
					takeEvent(PushEvent::buttonPress(push::Button::Note, true));
					takeEvent(PushEvent::buttonPress(push::Button::Note, false));
					appNoteAt_ = frame;
				}
			}
		}
		if (q.e.type != PushEvent::Type::None)
			takeEvent(q.e);
	}
	/// (app) Audio thread: one ask of the XL's page, by the XL's own gestures.
	void xlAppAsk(const XlAsk& q) {
		core::MacroBus& bus = core::MacroBus::get();
		switch (q.op) {
			case XlAsk::MODE: {
				if (q.a < 0 || q.a >= xlmode::kModes)
					break;
				const int tpl = xlTemplate_.load(std::memory_order_relaxed);
				xlModeOver_[tpl] = static_cast<int8_t>(q.a == tpl % xlmode::kOwnModes ? -1 : q.a);
				xlLearnCtl_ = -1;
				xlSayMode();
				break;
			}
			case XlAsk::PLANE:
				xlMix_.store(q.a != 0, std::memory_order_relaxed);
				xlLearnCtl_ = -1;
				xlSayMode();
				break;
			case XlAsk::PAIR:
				xlPair_.store(q.a ? 1 : 0, std::memory_order_relaxed);
				xlSaidCtl_ = -1;
				break;
			case XlAsk::BANK: {
				lcxl::Action k;
				k.kind = q.a ? lcxl::Kind::Right : lcxl::Kind::Left;
				k.down = true;
				if (!xlDevHeld_)
					xlAction(k);
				break;
			}
			case XlAsk::LEARN:
				if (q.a && macro_.learning >= 0)
					macro_.learn(-1, bus);
				if ((q.a != 0) != xlLearn_)
					xlLearnOn(q.a != 0);
				break;
			case XlAsk::PICK:
				if (xlLearn_ && q.a >= 0 && q.a < xlmode::kControls) {
					xlErase_ = false;
					xlLearnPick(q.a);
				}
				break;
			case XlAsk::FORGET:
				if (xlAssign_.clear(xlMode(), xlPlane2() ? 1 : 0, q.a)) {
					xlFreeModule_[q.a] = -1;
					xlFreeTarget_[q.a] = -1;
				}
				break;
			case XlAsk::TAKE:
				if (xlLearn_)
					xlLearnTake(q.turn);
				break;
			case XlAsk::M_LEARN:
				if (xlLearn_)
					xlLearnOn(false);
				macro_.learn(q.a, bus);
				macro_.said[0] = 0;
				break;
			case XlAsk::M_VALUE: {
				if (!core::MacroSet::valid(q.a))
					break;
				if (core::MacroSet* u = macro_.undo.keepGesture(200 + q.a, "MACRO %d", q.a + 1))
					*u = macro_.set;
				const float from = macro_.set.m[q.a].value;
				if (macro_.set.setValue(q.a, q.v)) {
					bus.writeMacro(macro_.set, q.a);
					reportMacro(q.a, from, q.gesture);
				}
				break;
			}
			case XlAsk::A_SCENE:  // (app ARRANGEMENT) as ARRANGE does
				if (session::validScene(q.a))
					arrangeLaunch(q.a, running_ && q.v > 0.f);
				break;
			case XlAsk::A_MACRO:
				if (core::MacroSet::valid(q.a)) {
					const float from = macro_.set.m[q.a].value;
					if (macro_.set.setValue(q.a, q.v))
						bus.writeMacro(macro_.set, q.a, from);
				}
				break;
			case XlAsk::STRIP: {  // (lot22) MIXER: a = channel + 256 * setting, + 65536 = that one alone
				const int c = q.a & 255;
				if (c < kChannels)
					clairiere::mouse::put(chStrip_[c], bus_.sc, (q.a >> 8) & 255, q.v, (q.a >> 16) != 0);
				break;
			}
			case XlAsk::INSERT:  // (lot22) the same, of its insert: a setting 0..7, -2 = MIX, + 8
				if ((q.a & 255) < kChannels)
					core::insertSet(chIns_[q.a & 255]->s, (q.a >> 8) - 8, q.v);
				break;
			case XlAsk::BUS: {  // (lot36) a bus of the sends: a = bus + 256 * setting (1..7: 0..1; 0: its TYPE, by number)
				const int b = q.a & 3, k = q.a >> 8;
				if (k == 0) {
					core::sfx::BusRef ref = bus_.ref(b);
					core::sfx::setBusType(ref, static_cast<int>(std::lround(q.v)));
				}
				else {
					const core::corefx::Fx fx = coreFx();
					if (const int t = core::corefx::busPageTarget(fx, b, k); t >= 0)
						core::corefx::write(fx, t, q.v);
				}
				break;
			}
			case XlAsk::A_PLAYS:
				arrPlays_ = q.a != 0;
				if (arrPlays_ && arrange_.state == core::Arrange::PLAY)
					arrange_.state = core::Arrange::OFF;  // one at a time
				break;
		}
	}
	bool appArranges() const { return arrPlays_; }

	// --- the page of PUSH CORE (res/pages/pushcore.js). A setting is a page of the console and its encoder (clairiere::Page), or
	// one of these; a value is 0..10000 along its travel, or a position of its list. What the console keeps is in its Undo, an
	// entry a gesture. The window receives changes through MixEdit, including non-param settings.
	enum PageSet : int {
		PS_SEND = 40, PS_RET, PS_RETDUCK, PS_MASTER,  // `k`: the bus
		PS_KILL,                                      // `k`: LO, MID, HI
		PS_CUE,
		PS_BUS,         // `c`: the bus, `k`: its setting, 1..7
		PS_INSERT,      // `k`: slot * 16 + setting 0..7, 8 = MIX, 9 = the effect by number
		PS_GROOVE,      // `k`: GROOVE, SWING, NUDGE
		PS_MUTE, PS_SOLO,  // on MUTE QUANT, as their buttons
		PS_GROUP,       // the VCA group of the channel, 0 = none
		PS_VCA,         // `k`: the group
		PS_GRP_COMP, PS_GRP_INSERT, PS_BUS_TYPE,  // of the group shown; `k` as PS_INSERT
		PS_PLAIN = 60, PS_PRE = PS_PLAIN, PS_SHUT,  // `k`: the bus; the send before the fader, the send shut
		PS_QUANT, PS_FADE, PS_GLIDE, PS_ORDER, PS_REACH, PS_GRP_SHOWN, PS_FINE, PS_ANALOG, PS_SYNC, PS_TUNING, PS_HUMAN,
		PS_LFO,                 // `k`: its rate, its wave, on the clock
		PS_AMP_SHOWN, PS_AMP,   // the followers; `c`: which, `k`: 1..7, as its page (ModPages::turnAmp)
		PS_PARAM                // `k`: BPM, SWING, METRO, ROOT, MOOD
	};
	struct PageAsk {
		int what = 0, c = 0, k = 0, v = 0;
		uint64_t gesture = 0;
		bool restore = false;
	};
	SpscQueue<PageAsk, 256> pageAsks_;
	static constexpr float kPageUnit = 10000.f;
	static const float* pageFades() {
		static const float f[5] = {0.3f, 0.5f, 1.f, 2.f, 4.f};
		return f;
	}
	/// Where a setting of the console is, and its law; nullptr: not one number of a mix.
	static float* pagePoint(clairiere::Mix& m, int what, int c, int k, const clairiere::Knob*& law) {
		law = &clairiere::mouse::kOne;
		if (c < 0 || c >= kChannels || k < 0 || k > 7)
			return nullptr;
		switch (what) {
			case PS_SEND: {
				float* t[4] = {&m.sendA[c], &m.sendB[c], &m.sendC[c], &m.sendD[c]};
				return t[k & 3];
			}
			case PS_RET: {
				float* t[4] = {&m.retA, &m.retB, &m.retC, &m.retD};
				return t[k & 3];
			}
			case PS_RETDUCK: {
				float* t[4] = {&m.bus.sc.retA, &m.bus.sc.retB, &m.bus.retDuck[0], &m.bus.retDuck[1]};
				return t[k & 3];
			}
			case PS_MASTER: return &m.master;
			default: break;
		}
		if (what < 0 || what >= clairiere::kPages)
			return nullptr;
		if (clairiere::isDetail(what))
			return clairiere::detailValue(m, what, c, k, &law);
		if (clairiere::bipolar(what))
			law = &clairiere::mouse::kBoth;
		return clairiere::valueOf(m, what, c);
	}
	static int pagePlace(const clairiere::Knob& k, float v) {
		if (k.law == clairiere::LAW_LIST)
			return static_cast<int>(std::lround(v));
		const float x = math::clamp(v, k.lo, k.hi);
		const float at = k.law == clairiere::LAW_LOG ? std::log(x / k.lo) / std::log(k.hi / k.lo) : (x - k.lo) / (k.hi - k.lo);
		return static_cast<int>(std::lround(at * kPageUnit));
	}
	static float pageReal(const clairiere::Knob& k, int v) {
		if (k.law == clairiere::LAW_LIST)
			return math::clamp(static_cast<float>(v), k.lo, k.hi);
		const float at = pageAt(v);
		return k.law == clairiere::LAW_LOG ? k.lo * std::pow(k.hi / k.lo, at) : k.lo + at * (k.hi - k.lo);
	}
	static float pageAt(int v) { return math::clamp(static_cast<float>(v) / kPageUnit, 0.f, 1.f); }
	static int pageOf(float at) { return static_cast<int>(std::lround(at * kPageUnit)); }
	/// UI thread: what a setting says now (`m`: the console as it is).
	int pageNow(clairiere::Mix& m, int what, int c, int k) {
		const clairiere::Knob* law = nullptr;
		if (const float* v = pagePoint(m, what, c, k, law))
			return law ? pagePlace(*law, *v) : 0;
		const int g = math::clamp(grpShown_, 0, core::group::kGroups - 1);
		switch (what) {
			case PS_BUS_TYPE: return core::sfx::busType(m.bus.ref(c & 3));
			case PS_BUS: {
				core::corefx::Fx fx;
				fx.bus[c & 3] = m.bus.ref(c & 3);
				const int t = core::corefx::busPageTarget(fx, c & 3, k);
				if (t < 0) return 0;
				const int steps = core::corefx::slotOf(fx, t).steps;
				const float v = core::corefx::read(fx, t);
				return steps > 1 ? int(std::lround(v * (steps - 1))) : pageOf(v);
			}
			case PS_KILL: return m.ch[c].kill[k % 3];
			case PS_CUE: return m.cue.cued(c);
			case PS_INSERT:
			case PS_GRP_INSERT: {
				const core::InsertState& s = what == PS_INSERT ? m.ins[c] : group_.g[g].ins->s;
				const int fx = k >= 16 ? s.fx2 : s.fx, n = k & 15;
				if (n == 9)
					return fx;
				if (n == 8)
					return pageOf(k >= 16 ? s.mix2 : s.mix);
				return fx > core::IFX_NONE && fx < core::IFX_COUNT && n < core::insertSpec(fx).count
				           ? core::insertSpec(fx).p[n].steps ? static_cast<int>(std::lround(s.p[fx][n])) : pageOf(s.p[fx][n]) : 0;
			}
			case PS_GROOVE: {
				const groove::Set s = groove::Set::unpack(m.groove[c]);
				return k == 0 ? s.tpl : k == 1 ? pageOf(0.5f + 0.5f * s.amount / groove::kAmountMax) : pageOf(0.5f + 0.5f * s.nudge / groove::kNudgeMax);
			}
			case PS_GROUP: return vca_.of[c];
			case PS_VCA: return pageOf((vca_.db[k % vca::kGroups] - vca::kOffDb) / (vca::kMaxDb - vca::kOffDb));
			case PS_GRP_COMP: return pageOf(group_.g[g].set.comp);
			case PS_PRE: return sendPre_[c] >> (k & 3) & 1u;
			case PS_SHUT: return sendMute_[c] >> (k & 3) & 1u;
			case PS_QUANT: return muteQuant_;
			case PS_FADE: {
				int best = 2;
				for (int i = 0; i < 5; i++)
					if (std::fabs(pageFades()[i] - muteFade_) < std::fabs(pageFades()[best] - muteFade_))
						best = i;
				return best;
			}
			case PS_GLIDE: return glide_;
			case PS_ORDER: return chOrder_.load(std::memory_order_relaxed) == chorder::BY_MACHINE ? 0 : 1;
			case PS_REACH: return core::rackReach().load(std::memory_order_relaxed);
			case PS_GRP_SHOWN: return g;
			case PS_FINE: return fineSwing_;
			case PS_ANALOG: return core::analogOn();
			case PS_SYNC: return syncMode_.load(std::memory_order_relaxed);
			case PS_TUNING: return jeu_.tuning;
			case PS_HUMAN: return pageOf(jeu_.rackHuman);
			case PS_LFO: return k == 0 ? rackLfo_.rate : k == 1 ? rackLfo_.shape : static_cast<int>(rackLfo_.sync);
			case PS_AMP_SHOWN: return math::clamp(coreAmpPage_.ampShown, 0, core::kAmpFollowers - 1);
			case PS_AMP: {
				const core::AmpFollow& f = coreMod_->in.src.amp[math::clamp(coreAmpPage_.ampShown, 0, core::kAmpFollowers - 1)];
				const int all = core::AmpFollow::kGainMax - core::AmpFollow::kGainMin;
				const int t[8] = {0, f.from, f.attack, f.release, pageOf(static_cast<float>(f.gainDb - core::AmpFollow::kGainMin) / static_cast<float>(all)), f.thresh, f.band, f.curve};
				return t[k & 7];
			}
			case PS_PARAM: {
				const float x = params[pageParam(k)].value;
				return k == 0 ? pageOf((x - 20.f) / 280.f) : k == 1 ? pageOf(x) : static_cast<int>(std::lround(x));
			}
			default: return 0;
		}
	}
	static int pageParam(int k) {
		static const int id[5] = {BPM_PARAM, SWING_PARAM, METRO_PARAM, ROOT_PARAM, MOOD_PARAM};
		return id[math::clamp(k, 0, 4)];
	}
	// A single address for a CORE setting, from the page or a controller.
	void reportPage(int what, int c, int k, int before, int after, uint64_t gesture) {
		if (before != after)
			mixEdits_.push({(what << 16) | (c << 8) | k, float(before), float(after), gesture, false, true});
	}
	/// Audio thread: the page asked.
	void pageTold(PageAsk q) {
		namespace cl = clairiere;
		if (q.c < 0 || q.c >= kChannels)
			return;
		cl::Mix m;
		readMix(m);
		const bool group = q.what == PS_GRP_COMP || q.what == PS_GRP_INSERT;
		if (group && !q.restore) q.c = math::clamp(grpShown_, 0, core::group::kGroups - 1);
		const auto report = [&](int what, int k, int before, int after) {
			if (!q.restore) reportPage(what, q.c, k, before, after, q.gesture);
		};
		if (q.what >= PS_PLAIN) {
			report(q.what, q.k, pageNow(m, q.what, q.c, q.k), q.v);
			return pagePlain(q);
		}
		const auto keep = [this, &q](const char* name) {
			if (q.restore) return;
			if (cl::Mix* s = undo_.keepGesture(1000000 + q.what * 10000 + q.c * 100 + q.k, "%s", name))
				readMix(*s);
		};
		const cl::Knob* law = nullptr;
		float* v = pagePoint(m, q.what, q.c, q.k, law);
		if (v && law) {
			const float now = pageReal(*law, q.v);
			if (*v == now)
				return;
			cl::Settings& s = m.ch[q.c];
			const bool glued = s.glue();
			keep(q.what < cl::kPages ? cl::kPageNames[q.what] : q.what == PS_SEND ? "send" : q.what == PS_MASTER ? "master" : "return");
			const int p = q.what == cl::P_LEVEL ? levelP(q.c) : q.what == cl::P_PAN ? panP(q.c)
				: q.what == PS_SEND ? sendP(q.k, q.c) : q.what == PS_RET ? retP(q.k) : q.what == PS_MASTER ? MASTER_PARAM : -1;
			if (p >= 0) reportMix(p, now, q.gesture);
			const int before = pagePlace(*law, *v);
			const bool linked = q.what == cl::P_DUCKD || q.what == cl::P_COMPD || q.what == cl::P_COMP;
			if (linked && !q.gesture) q.gesture = mixPress();
			const int detail = q.what == cl::P_DUCKD ? cl::P_DUCKD : cl::P_COMPD;
			int was[8] = {};
			if (linked && !q.restore)
				for (int k = 0; k < 8; ++k) was[k] = pageNow(m, detail, q.c, k);
			if (p < 0 && (!linked || q.what == cl::P_COMP)) report(q.what, q.k, before, q.v);
			*v = now;
			if (!q.restore && q.what == cl::P_DUCKD) {  // as its encoders: SHAPE writes four settings, one of them turned by hand is USER
				if (q.k == 7)
					cl::applyDuckShape(s);
				else if (q.k >= 2 && q.k <= 5)
					s.dShape = 0.f;
			}
			if (!q.restore && s.glue() && (q.what == cl::P_COMP || (q.what == cl::P_COMPD && q.k == 0 && !glued)))
				cl::glueMacro(s);
			if (linked && !q.restore)
				for (int k = 0; k < 8; ++k) report(detail, k, was[k], pageNow(m, detail, q.c, k));
			writeMix(m);
			if (q.what == cl::P_LEVEL)
				ramp_[q.c].unglide();
			return;
		}
		if (q.what != PS_MUTE && q.what != PS_SOLO)
			report(q.what, q.k, pageNow(m, q.what, q.c, q.k), q.v);
		switch (q.what) {
			case PS_BUS_TYPE: {
				auto ref = bus_.ref(q.c & 3);
				keep("bus type");
				core::sfx::setBusType(ref, core::sfx::clampBusType(q.v));
				break;
			}
			case PS_KILL:
				keep("kill");
				m.ch[q.c].kill[math::clamp(q.k, 0, 2)] = q.v != 0;
				writeMix(m);
				break;
			case PS_CUE:
				if (q.c >= core::kCueChannels)  // the headphones hear channels 1-8 only
					break;
				keep("cue");
				m.cue.on[q.c] = q.v ? 1 : 0;
				writeMix(m);
				break;
			case PS_BUS: {
				const int b = q.c & 3;
				core::corefx::Fx fx;
				fx.bus[b] = m.bus.ref(b);
				const int t = core::corefx::busPageTarget(fx, b, q.k);
				if (t < 0)
					return;
				const int steps = core::corefx::slotOf(fx, t).steps;
				keep("bus");
				if (core::corefx::write(fx, t, steps > 1 ? static_cast<float>(q.v) / static_cast<float>(steps - 1) : pageAt(q.v)))
					writeMix(m);
				break;
			}
			case PS_INSERT:
			case PS_GRP_INSERT: {
				const bool grp = q.what == PS_GRP_INSERT, two = q.k >= 16;
				const int g = grp ? q.c : 0, k = q.k & 15;
				core::InsertState s = grp ? group_.g[g].ins->s : m.ins[q.c];
				uint8_t& fx = two ? s.fx2 : s.fx;
				if (k == 9)
					fx = static_cast<uint8_t>(math::clamp(q.v, 0, static_cast<int>(core::IFX_COUNT) - 1));
				else if (k == 8)
					(two ? s.mix2 : s.mix) = pageAt(q.v);
				else if (fx > core::IFX_NONE && fx < core::IFX_COUNT && k < core::insertSpec(fx).count) {
					const int steps = core::insertSpec(fx).p[k].steps;
					s.p[fx][k] = steps ? static_cast<float>(math::clamp(q.v, 0, steps - 1)) : pageAt(q.v);
				}
				keep("insert");
				if (grp)
					group_.g[g].ins->s = s;
				else {
					m.ins[q.c] = s;
					writeMix(m);
				}
				break;
			}
			case PS_GROOVE: {
				groove::Set s = groove::Set::unpack(m.groove[q.c]);
				const float at = 2.f * pageAt(q.v) - 1.f;
				if (q.k == 0)
					s.tpl = static_cast<uint8_t>(math::clamp(q.v, 0, static_cast<int>(groove::kTpls) - 1));
				else if (q.k == 1)
					s.amount = static_cast<int8_t>(std::lround(at * groove::kAmountMax));
				else
					s.nudge = static_cast<int8_t>(std::lround(at * groove::kNudgeMax));
				keep("groove");
				m.groove[q.c] = s.pack();
				writeMix(m);
				break;
			}
			case PS_MUTE:
			case PS_SOLO: {
				const int at = livecore::coreIndex(q.c);
				const bool solo = q.what == PS_SOLO;
				if (running_ && muteQuant_ != volume::Q_FREE) {
					pendingMix_.ask(at, solo, q.v != 0);
					break;
				}
				keep(solo ? "solo" : "mute");
				setMix(at, solo, q.v != 0);
				break;
			}
			case PS_GROUP:
				keep("group");
				vca_.of[q.c] = static_cast<uint8_t>(math::clamp(q.v, 0, static_cast<int>(vca::kGroups)));
				break;
			case PS_VCA:
				keep("group level");
				vca_.setDb(q.k, vca::kOffDb + pageAt(q.v) * (vca::kMaxDb - vca::kOffDb));
				break;
			case PS_GRP_COMP:
				keep("group COMP");
				group_.g[q.c].set.comp = pageAt(q.v);
				break;
			default: break;
		}
	}
	void pagePlain(const PageAsk& q) {
		const bool on = q.v != 0;
		switch (q.what) {
			case PS_PRE:
			case PS_SHUT:
				if (((q.what == PS_PRE ? sendPre_ : sendMute_)[q.c] >> (q.k & 3) & 1u) != (on ? 1u : 0u))
					sendFlag(q.c, q.k & 3, q.what == PS_PRE);
				break;
			case PS_QUANT: muteQuant_ = math::clamp(q.v, 0, static_cast<int>(volume::kQuants) - 1); break;
			case PS_FADE: muteFade_ = pageFades()[math::clamp(q.v, 0, 4)]; break;
			case PS_GLIDE: glide_ = math::clamp(q.v, 0, livecore::kGlideCount - 1); break;
			case PS_ORDER: chOrderSet(on ? chorder::BY_PLACE : chorder::BY_MACHINE); break;
			case PS_REACH: core::rackReach().store(math::clamp(q.v, 0, static_cast<int>(core::kReaches) - 1), std::memory_order_relaxed); break;
			case PS_GRP_SHOWN: grpShown_ = math::clamp(q.v, 0, core::group::kGroups - 1); break;
			case PS_FINE: fineSwing_ = on; break;
			case PS_ANALOG: core::analogSwitch().store(on, std::memory_order_relaxed); break;
			case PS_SYNC: setSyncMode(q.v); break;
			case PS_TUNING: jeu_.setTuning(q.v); break;
			case PS_HUMAN: jeu_.rackHuman = pageAt(q.v); break;
			case PS_LFO:
				if (q.k == 0)
					rackLfo_.rate = math::clamp(q.v, 0, core::ModLfo::kRates - 1);
				else if (q.k == 1)
					rackLfo_.shape = math::clamp(q.v, 0, static_cast<int>(core::ModLfo::kShapes) - 1);
				else
					rackLfo_.sync = on;
				break;
			case PS_AMP_SHOWN: coreAmpPage_.ampShown = math::clamp(q.v, 0, core::kAmpFollowers - 1); break;
			case PS_AMP: {
				using F = core::AmpFollow;
				F& f = coreMod_->in.src.amp[math::clamp(q.c, 0, core::kAmpFollowers - 1)];
				const auto in = [&q](int count) { return math::clamp(q.v, 0, count - 1); };
				switch (q.k) {
					case 1:
						f.from = in(core::kAmpFroms);
						f.reset();
						break;
					case 2: f.attack = in(F::kAttacks); break;
					case 3: f.release = in(F::kReleases); break;
					case 4: f.gainDb = F::kGainMin + static_cast<int>(std::lround(pageAt(q.v) * (F::kGainMax - F::kGainMin))); break;
					case 5: f.thresh = in(F::kThresholds); break;
					case 6: f.band = in(F::kBands); break;
					case 7: f.curve = in(F::kCurves); break;
					default: break;
				}
				break;
			}
			default: break;
		}
	}
#else
	bool appArranges() const { return false; }
#endif
	/// Audio thread: what the XL sent this sample.
	void xlProcess(const ProcessArgs& args) {
		// (lcxl2) The machines publish their three values only while an XL plays them
		// (xlultime: the mode JEU, its first plane).
		if (isPrimary())
			xlplay::live().store(xlIn_.getDeviceId() >= 0 && xlMode() == xlmode::M_JEU && !xlPlane2(), std::memory_order_relaxed);
#ifdef PUSHRACK_APP
		if (isPrimary())
			for (XlAsk ask; xlAsks_.pop(ask) || arrAsks_.pop(ask);)
				xlAppAsk(ask);
		while (channelAsks_.pop(channelTook_))
			channelTake(channelTook_);
		for (PageAsk ask; pageAsks_.pop(ask);)
			pageTold(ask);
#endif
		if (xlClearAsk_.exchange(false, std::memory_order_acq_rel)) {  // (xlultime) the menu
			xlAssign_ = xlmode::Assigns();
			xlSay("XL: every LEARN cleared");
		}
		if (const int an = xlAnnounce_.exchange(0, std::memory_order_acq_rel)) {  // (lot 0712, xl3) the scan
			if (an < 0)
				xlSay("XL lost: looking for it again");
			else
				say(an - 1 == xldev::M_XL3 ? "XL 3 connected (DAW mode)" : "XL mk2 connected");
		}
		if (xlLetGo_.exchange(false, std::memory_order_acq_rel)) {  // (corr 2212) unplugged while a button was held
			xlLetGo();
		}
		if (xlIn_.getDeviceId() < 0)
			return;
		while (xlIn_.tryPop(&xlMsg_, args.frame)) {
			const uint8_t* bytes = xlMsg_.bytes.data();
			const int size = static_cast<int>(xlMsg_.bytes.size());
			// (lot 0712, xl3) The identity it answered (the scan's question), its own sysex.
			xldev::Ident ident;
			if (xldev::parseIdentity(bytes, size, ident)) {
				xlIdModel_.store(ident.model, std::memory_order_relaxed);
				xlIdFamily_.store(ident.family, std::memory_order_relaxed);
				xlIdSeq_.fetch_add(1, std::memory_order_release);
				continue;
			}
			if (const uint8_t sn = xldev::sniff(bytes, size))
				xlSniff_.store(sn, std::memory_order_relaxed);
			const bool x3 = xlModel_.load(std::memory_order_relaxed) == xldev::M_XL3;
			lcxl::Action a = x3 ? xl3::decode(bytes, size) : lcxl::decode(bytes, size);
			if (a.kind == lcxl::Kind::Surface) {
				xlSurfaceMode(a.value);
				continue;
			}
			if (a.kind == lcxl::Kind::Template) {
				xlTplHeard_ = true;
				xlTemplate_.store(a.value, std::memory_order_relaxed);
				xlSayMode();
				continue;
			}
			if (a.kind == lcxl::Kind::None)
				continue;
			if (!x3 && !xlTplHeard_ && a.channel >= 0)  // until it says: the template of its channel
				xlTemplate_.store(lcxl::templateOfChannel(a.channel), std::memory_order_relaxed);
			xlAction(a);
		}
	}
	/// (trous) The XL away (unplugged, or in a Custom Mode of its own): what it held is let
	/// go, its faders and pots are looked for again (they may move meanwhile, unheard).
	void xlLetGo() {
		if (xlFillHeld_)
			rackFill(false);
		xlFillHeld_ = xlDevHeld_ = xlDevUsed_ = xlRecArm_ = xlScenes_ = xlErase_ = false;
		for (auto& row : xlHw_)
			for (float& v : row)
				v = -1.f;
	}
	/// (lot 0712, xl3) The XL 3 changed its surface mode (its Mode button): DAW
	/// Mixer / Control = the modes of factory templates 1 / 2; a Custom Mode
	/// sends its controls elsewhere (its MIDI interface): Core says how back.
	void xlSurfaceMode(int v) {
		xlSurface_.store(v, std::memory_order_relaxed);
		const int tpl = xl3::templateOf(v);
		if (tpl < 0) {
			xlLetGo();
			xlSay("XL 3 Custom Mode: Mode = back");
			return;
		}
		xlTemplate_.store(tpl, std::memory_order_relaxed);
		xlSayMode();
	}
	/// (lot 0712, xl3) say(), and the same words on the XL 3's screen (its UI thread sends them).
	void xlSay(const char* fmt, ...) {
		char buf[64];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(buf, sizeof(buf), fmt, ap);
		va_end(ap);
		say("%s", buf);
		xlScreenWrite(buf, -1, -1, 0.f);
	}
	/// (lot 1612, xlecran) The words for the XL 3's screen (audio > UI; the count
	/// odd while written). `module` / `param`: the Rack param whose own text
	/// ("1.2 kHz") the value line shows, `v` (0..1) its bar; -1: the text's.
	void xlScreenWrite(const char* buf, int64_t module, int param, float v) {
		if (xlModel_.load(std::memory_order_relaxed) != xldev::M_XL3)
			return;
		const uint32_t q = xlScreenSeq_.load(std::memory_order_relaxed);
		xlScreenSeq_.store(q + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		for (size_t i = 0; i < 64; i++) {
			xlScreenText_[i].store(buf[i], std::memory_order_relaxed);
			if (!buf[i])
				break;
		}
		xlScreenModule_.store(module, std::memory_order_relaxed);
		xlScreenParam_.store(param, std::memory_order_relaxed);
		xlScreenV_.store(v, std::memory_order_relaxed);
		xlScreenSeq_.store(q + 2, std::memory_order_release);
	}
	/// (lot 1612, xlecran) At EACH step of a control: its name and its value on the
	/// XL 3's screen only (the Push's line says the name once a gesture, as before).
	/// `module` / `param` >= 0: that Rack param says the value in its own unit.
	void xlShow(const char* name, float v, uint8_t shape, int64_t module = -1, int param = -1) {
		if (xlModel_.load(std::memory_order_relaxed) != xldev::M_XL3)
			return;
		char head[12], line[24], buf[64];
		xl3::valueHead(v, shape, head, sizeof(head));
		xl3::valueLine(head, v, shape, line, sizeof(line));
		std::snprintf(buf, sizeof(buf), "%.24s: %s", name && *name ? name : "-", line);
		xlScreenWrite(buf, module, param, v);
	}
	/// (lot 0712, xl3) The pickup; an endless encoder (xlRel_ steps) goes from
	/// where the target is, so it takes it at once.
	bool xlPick(lcxl::Catch& c, float now, float& hw, float prev) {
		if (xlRel_) {
			hw = lcxl::relTarget(now, xlRel_);
			prev = c.at = now;  // (an endless encoder has no place)
		}
		const bool took = lcxl::pickup(c, now, hw, prev);
		if (!took) {  // (corr2 surface, S17 / G51) the value it looks for, on the screen
			char t[40];
			xlmode::pickupText(t, sizeof(t), "PICKUP", now, hw);
			xlSay("%s", t);
			xlSaidCtl_ = -1;  // caught: its name is said again
		}
		return took;
	}
	// --- (lot 0612, xlultime) the modes, the planes, LEARN (core/XlModes.hpp) ---------------
	/// The modes as the templates say, no LEARN, sends A/B (a new Core, a patch of before).
	void xlReset() {
		for (int8_t& m : xlModeOver_)
			m = -1;
		xlPair_.store(0, std::memory_order_relaxed);
		xlAssign_ = xlmode::Assigns();
		for (int c = 0; c < xlfree::kCells; c++) {
			xlFreeModule_[c] = -1;
			xlFreeTarget_[c] = -1;
		}
	}
	int xlMode() const { return xlmode::modeOf(xlTemplate_.load(std::memory_order_relaxed), xlModeOver_); }
	/// The second plane: Device held, or tapped (latched; held then = the first again).
	bool xlPlane2() const { return xlDevHeld_ != xlMix_.load(std::memory_order_relaxed); }
	/// "U3" / "F1": the template on the display.
	void xlTplName(int tpl, char* out, size_t size) const {
		std::snprintf(out, size, "%c%d", tpl >= 8 ? 'F' : 'U', tpl % 8 + 1);
	}
	void xlSayMode() {
		const int tpl = xlTemplate_.load(std::memory_order_relaxed);
		char t[4];
		xlTplName(tpl, t, sizeof(t));
		xlSay("XL %s: %d %s%s", t, xlMode() + 1, xlmode::kModeNames[xlMode()], xlPlane2() ? ", plane 2" : "");
		xlSaidCtl_ = -1;
	}
	/// A control of the XL on Core's channel of its column (the bank the wall shows).
	void xlAction(const lcxl::Action& a) {
		using K = lcxl::Kind;
		wall::Banks bk = wallBanks();
		const int base = lcxl::baseOf(bk, console_.bank);
		if (xlLearn_ && macro_.learning >= 0)
			xlLearnOn(false);  // a rack macro began to learn: it has the Push's encoders
		const int control = xlmode::controlOf(a);
		if (control >= 0) {
			const bool button = xlmode::isButton(control);
			if (button && !a.down) {
				if (xlFillHeld_ && control == xlmode::kControl0) {  // (corr2 surface, S17) MACROS: FILL let go
					xlFillHeld_ = false;
					rackFill(false);
				}
				return;
			}
			if (xlDevHeld_)
				xlDevUsed_ = true;
			float hw = 0.f, prev = -1.f;
			if (!button && !a.rel) {  // (lot 0712, xl3) an endless encoder has no place: its steps
				const int row = control < xlmode::kKnobs ? 1 + control / 8 : 0;  // xlHw_: 0 faders, 1-3 knobs
				hw = a.value / 127.f;
				prev = xlHw_[row][a.col];
				xlHw_[row][a.col] = hw;
			}
			if (xlLearn_) {
				xlLearnPick(control);
				return;
			}
			xlRel_ = a.rel;
			xlControl(base, control, a.rel ? -1 : a.value, hw, prev);
			xlRel_ = 0;
			return;
		}
		switch (a.kind) {
			case K::RecArm:
				xlRecArm_ = a.down;
				break;
			case K::Device:  // (xlultime) held = the second plane; a tap alone = latched
				if (a.down) {
					xlDevHeld_ = true;
					xlDevUsed_ = false;
				}
				else if (xlDevHeld_) {
					xlDevHeld_ = false;
					if (!xlDevUsed_) {
						xlMix_.store(!xlMix_.load(std::memory_order_relaxed), std::memory_order_relaxed);
						xlSay("XL %s: plane %d%s", xlmode::kModeNames[xlMode()], xlPlane2() ? 2 : 1, xlPlane2() ? " (latched)" : "");
					}
				}
				xlSaidCtl_ = -1;
				break;
			case K::SideMute:
				if (a.down)
					xlLearnOn(!xlLearn_);
				break;
			case K::SideSolo:
				xlErase_ = a.down && xlLearn_;
				xlScenes_ = a.down && !xlLearn_;  // (lot 0812C live) the bottom row = the rack's scenes
				if (xlErase_)
					xlSay("XL LEARN: move one = cleared");
				break;
			case K::Up:
			case K::Down: {
				if (!a.down)
					break;
				const int mode = xlMode();
				// (corrjeu, 24/12) A / B, C / D, then on: down again on C / D (up on A / B)
				// goes to the next mode (the XL 3 has two templates: the others were
				// out of reach going down).
				const bool pairMoves = xlPair_.load(std::memory_order_relaxed) != (a.kind == K::Down ? 1 : 0);
				if (mode == xlmode::M_MIX && !xlDevHeld_ && pairMoves) {  // the sends of the first two rows
					xlPair_.store(a.kind == K::Down ? 1 : 0, std::memory_order_relaxed);
					xlSay("XL MIX: sends %s", a.kind == K::Down ? "C / D (Down: mode)" : "A / B (Up: mode)");
					xlSaidCtl_ = -1;
					break;
				}
				if (xlDevHeld_)
					xlDevUsed_ = true;
				// The template plays another mode (its own again: forgotten).
				const int tpl = xlTemplate_.load(std::memory_order_relaxed);
				const int to = xlmode::modeStep(mode, a.kind == K::Down ? 1 : -1);
				xlModeOver_[tpl] = static_cast<int8_t>(to == tpl % xlmode::kOwnModes ? -1 : to);
				xlSayMode();
				break;
			}
			case K::Left:
			case K::Right: {
				if (!a.down)
					break;
				if (xlDevHeld_) {  // (xlultime) Device + Left / Right: the channel selected
					xlDevUsed_ = true;
					int ch = mixSel_ + (a.kind == K::Right ? 1 : -1);
					xlSelect(ch < 0 ? 0 : (ch >= kChannels ? kChannels - 1 : ch));
					break;
				}
				const int was = bk.clamp(console_.bank);
				const int to = lcxl::bankStep(bk, console_.bank, a.kind == K::Right ? 1 : -1);
				if (to == was) {
					xlSay("%s", bk.core > 1 ? "XL: no more that way" : "XL: 9-16 come with a 9th machine");  // (uifin) on the XL 3 too
					break;
				}
				console_.bank = to;
				bankByHand_ = true;
				mixSel_ = bk.coreFirst(to) + mixSel_ % volume::kBank;
				xlSay("XL: channels %s", bk.coreFirst(to) ? "9-16" : "1-8");
				break;
			}
			default:
				break;
		}
	}
	/// The display names control `control` once a gesture (not at each value).
	bool xlFirstSay(int control) {
		if (xlSaidCtl_ == control)
			return false;
		xlSaidCtl_ = control;
		return true;
	}
	/// The machine heard on channel `ch` (any machine of the family), nullptr = none.
	Instrument* xlChannelMachine(int ch) const {
		if (ch < 0 || ch >= kChannels)
			return nullptr;
		auto ref = static_cast<core::Registry::Ref>(chLink_[ch].load(std::memory_order_relaxed) >> 1);
		return ref ? core::Registry::get().resolve(ref) : nullptr;
	}
	/// (lot 0812C live, D4) The machine whose tracks the XL mutes (plane 2,
	/// bottom row): the selected channel's when it has tracks, else the first
	/// FORET (a machine with tracks) of the rack. nullptr = none.
	Instrument* xlTrackMachine() const {
		Instrument* first = xlChannelMachine(mixSel_);
		if (first && first->trackMuteCount() > 0)
			return first;
		first = nullptr;
		if (mixSel_ >= 0 && mixSel_ < kChannels)  // (voies) else one behind it on that channel
			eachOn(mixSel_, [&](Instrument* inst) {
				if (!first && inst->trackMuteCount() > 0)
					first = inst;
			});
		core::Registry::get().forEach([&](Instrument* inst) {
			if (!first && inst->trackMuteCount() > 0)
				first = inst;
		});
		return first;
	}
	/// (lot 0812C live, D4) Side Solo held + a bottom button: the rack scene of
	/// that column on the page Session shows, as its scene button (on the bar
	/// with EVERYBODY ON THE BAR; Record Arm held = now).
	void xlScene(int col) {
		fillSession();
		const int n = session_.sceneOf(col);
		if (!session::validScene(n))
			return;
		const bool onBar = sceneOnBar() && !xlRecArm_ && running_;
		session_.launch(n, onBar);
		chainRun_.launched(n, transport_.tick.load(std::memory_order_relaxed), running_);
		rackScene_ = n;
		pressAtOnce_ = !onBar;
		char label[12];
		session::sharedMap().label(n, label, sizeof(label));
		xlSay("XL SCENE %s%s", label, onBar ? " on the bar" : "");
	}
	/// (corr2 surface, S17 / T7) MACROS, bottom buttons 2-4: GEN, MUTATE or Undo of the
	/// machine of the selected channel (Device + a top button, or Device + Left / Right),
	/// each as its own Shift + New, New, Undo do (its moment, its Undo). Record Arm held +
	/// Undo = Redo.
	void xlHand(int what) {
		Instrument* inst = xlChannelMachine(mixSel_);
		const char* w = what == xlmode::B_GEN ? "GEN" : what == xlmode::B_MUTATE ? "MUTATE" : (xlRecArm_ ? "REDO" : "UNDO");
		if (!inst) {
			xlSay("XL %s: no machine on ch %d", w, mixSel_ + 1);
			return;
		}
		if (what == xlmode::B_UNDO) {
			using PE = PushEvent;
			if (xlRecArm_)
				inst->events.push(PE::buttonPress(push::Button::Shift, true));
			inst->events.push(PE::buttonPress(push::Button::Undo, true));
			inst->events.push(PE::buttonPress(push::Button::Undo, false));
			if (xlRecArm_)
				inst->events.push(PE::buttonPress(push::Button::Shift, false));
			xlSay("XL %s: %s", w, inst->pushName());
			return;
		}
		if (!inst->rackGenHas()) {
			xlSay("XL %s: %s has none", w, inst->pushName());
			return;
		}
		namespace rg = core::rackgen;
		rackSeed_ = rg::nextSeed(rackSeed_);
		const uint32_t seed = rg::gestureSeed(rackSeed_);
		const bool gen = what == xlmode::B_GEN;
		inst->askRack(gen ? core::RACKGEN_GEN : core::RACKGEN_MUTATE, rg::machineSeed(seed, inst->id), gen ? rackGenre_ : rg::kOwn);
		xlSay("XL %s: %s", w, inst->pushName());
	}
	/// (corr2 surface, S17 / T7) MACROS, fader 8: the rack crossfader, as Shift + the strip
	/// on Session (A = what plays, B = the scene after): up from the bottom it begins, at
	/// the top the scene B is taken, back at the bottom = back to A.
	void xlXfadeFader(float x) {
		if (xlRel_)
			return;  // an endless encoder is no fader
		if (xfade_.touching && !xlXfade_.on)
			return;  // the strip has it
		const int out = xlXfade_.step(x);
		if (out & xlmode::FX_BEGIN) {
			const int playing = chainRun_.playing() >= 0 ? chainRun_.playing() : rackScene_;
			if (!xfade_.active)
				xfadeRack_ = rackScene_;
			xfade_.touch(playing, xfadeNext(playing));
			xfadeSay();
		}
		if (out & xlmode::FX_MOVE) {
			xfade_.move(x);
			xfadePublish(core::XF_ON);
		}
		if (out & (xlmode::FX_TAKE | xlmode::FX_BACK)) {
			xfade_.move(x);
			xfadeLetGo();
		}
	}
	/// (xlultime) Channel `ch` selected (the console's selection), its machine
	/// on the Push when no page is over it. (voies) `again`: its button pressed on the
	/// channel selected already goes to the next machine of the channel, when it is shared.
	void xlSelect(int ch, bool again = false) {
		if (ch < 0 || ch >= kChannels)
			return;
		Instrument* inst = xlChannelMachine(ch);
		const uint8_t heard = chHeard_[ch].load(std::memory_order_acquire);
		const int many = chorder::countOf(heard);
		if (again && many > 1 && ch == mixSel_ && (focused_ == inst || pages_.page != Overlay::None)) {
			const int k = chorder::nextOf(heard, playsOn(ch), chFront_[ch].load(std::memory_order_relaxed));
			if (Instrument* next = k < 0 ? nullptr : core::Registry::get().resolve(chSeatRef_[ch][k].load(std::memory_order_relaxed))) {
				inst = next;
				const uint32_t count = (frontAsk_.load(std::memory_order_relaxed) >> 16) + 1;
				frontAsk_.store(count << 16 | static_cast<uint32_t>(ch) << 8 | static_cast<uint32_t>(k), std::memory_order_release);
			}
		}
		mixSel_ = ch;
		if (inst && pages_.page == Overlay::None)
			setFocus(inst);
		if (inst && many > 1) {
			xlSay("XL: ch %d %s, one of %d", ch + 1, inst->pushName(), many);
			return;
		}
		xlSay("XL: ch %d %s", ch + 1, chHasSource_[ch].load(std::memory_order_relaxed) ? chName(ch) : "-");
	}
	/// The bus that is a reverb (`which` 0) or an echo (1): A / B when none is.
	int xlSpaceBus(int which) {
		const int fam = which ? core::sfx::FAM_ECHO : core::sfx::FAM_REVERB;
		for (int b = 0; b < kBuses; b++)
			if (bus_.ref(b).family() == fam)
				return b;
		return which ? 1 : 0;
	}
	/// Core's own control `t` (XlChTarget) of channel `ch`, as 0..1.
	float xlChGet(int ch, int t) const {
		const clairiere::Settings& st = chStrip_[ch];
		if (t == XC_LEVEL)
			return params[levelP(ch)].value;
		if (t >= XC_SEND0 && t < XC_SEND0 + 4)
			return params[sendP(t - XC_SEND0, ch)].value;
		if (t == XC_GSWING || t == XC_GNUDGE) {  // (lot2012 rack) the GROOVE, the knob's middle = 0
			const groove::Set g = groove::Set::unpack(chGroove_[ch]);
			return t == XC_GSWING ? 0.5f + 0.5f * g.amount / groove::kAmountMax : 0.5f + 0.5f * g.nudge / groove::kNudgeMax;
		}
		if (t >= XC_EQ0)
			return 0.5f * (st.eq[t - XC_EQ0] + 1.f);
		switch (t) {
			case XC_PAN: return 0.5f * (params[panP(ch)].value + 1.f);
			case XC_WIDTH: return 0.5f * (st.width + 1.f);
			case XC_FILTER: return 0.5f * (st.filter + 1.f);
			case XC_DRIVE: return st.drive;
			case XC_COMP: return st.comp;
			default: return 0.f;
		}
	}
	void xlChSet(int ch, int t, float v) {
#ifdef PUSHRACK_APP
		if (t >= XC_WIDTH && t < kXcTargets) {
			static constexpr int page[] = {clairiere::P_WIDTH, clairiere::P_FILTER, clairiere::P_DRIVE, clairiere::P_COMP,
				clairiere::P_EQLO, clairiere::P_EQMID, clairiere::P_EQHI, PS_GROOVE, PS_GROOVE};
			reportPage(page[t - XC_WIDTH], ch, t >= XC_GSWING ? t - XC_GSWING + 1 : 0, pageOf(xlChGet(ch, t)), pageOf(v), 0);
		}
#endif
		clairiere::Settings& st = chStrip_[ch];
		if (t == XC_LEVEL) {
			handParam(levelP(ch), v);
			ramp_[ch].unglide();  // the hand takes the level: no fade under it
		}
		else if (t >= XC_SEND0 && t < XC_SEND0 + 4)
			handParam(sendP(t - XC_SEND0, ch), v);
		else if (t == XC_GSWING || t == XC_GNUDGE) {  // (lot2012 rack) the GROOVE
			groove::Set g = groove::Set::unpack(chGroove_[ch]);
			const float b = 2.f * v - 1.f;
			if (t == XC_GSWING)
				g.amount = static_cast<int8_t>(std::lround(b * groove::kAmountMax));
			else
				g.nudge = static_cast<int8_t>(std::lround(b * groove::kNudgeMax));
			chGroove_[ch] = g.pack();
		}
		else if (t >= XC_EQ0)
			st.eq[t - XC_EQ0] = 2.f * v - 1.f;
		else
			switch (t) {
				case XC_PAN: handParam(panP(ch), 2.f * v - 1.f); break;
				case XC_WIDTH: st.width = 2.f * v - 1.f; break;
				case XC_FILTER: st.filter = 2.f * v - 1.f; break;
				case XC_DRIVE: st.drive = v; break;
				case XC_COMP: st.comp = v; break;
				default: break;
			}
	}
	/// The XlChTarget of a control's own job, -1 = not one of Core's channel controls.
	int xlChTargetOf(const xlmode::Builtin& b) {
		switch (b.what) {
			case xlmode::B_LEVEL: return XC_LEVEL;
			case xlmode::B_SEND: return XC_SEND0 + (b.arg & 3);
			case xlmode::B_SPACE: return XC_SEND0 + xlSpaceBus(b.arg);
			case xlmode::B_PAN: return XC_PAN;
			case xlmode::B_WIDTH: return XC_WIDTH;
			case xlmode::B_FILTER: return XC_FILTER;
			case xlmode::B_DRIVE: return XC_DRIVE;
			case xlmode::B_COMP: return XC_COMP;
			case xlmode::B_EQ: return XC_EQ0 + (b.arg < 0 ? 0 : (b.arg > 2 ? 2 : b.arg));
			case xlmode::B_GSWING: return XC_GSWING;  // (lot2012 rack)
			case xlmode::B_GNUDGE: return XC_GNUDGE;
			default: return -1;
		}
	}
	/// A knob, a fader or a button (pressed) of the XL, out of LEARN: its LEARN
	/// in this mode and plane if it has one, else the mode's own job.
	void xlControl(int base, int control, int value, float hw, float prev) {
		const int mode = xlMode(), plane = xlPlane2() ? 1 : 0;
		const bool button = xlmode::isButton(control);
		if (xlScenes_ && control >= xlmode::kControl0) {  // (lot 0812C live) side Solo held: a scene
			xlScene(xlmode::colOf(control));
			return;
		}
		if (const xlmode::Assign* as = xlAssign_.at(mode, plane, control)) {
			xlFreeControl(control, as->module, as->target, as->kind, as->who, as->name, hw, prev, button);
			return;
		}
		const xlmode::Builtin b = xlmode::builtin(mode, plane, control, xlPair_.load(std::memory_order_relaxed));
		if (xlmode::bipolar(b.what) && value == 64)
			hw = 0.5f;  // the knob's middle is the middle, not 0.008 off
		const int ch = b.col >= 0 ? base + b.col : -1;
		switch (b.what) {
			case xlmode::B_NONE:
				if (xlFirstSay(control)) {
					char n[12];
					xlmode::controlName(control, n, sizeof(n));
					xlSay("XL %s free: Mute = LEARN", n);
				}
				return;
			case xlmode::B_MUTE:
			case xlmode::B_SOLO:
				// Core's own gesture: MUTE QUANT while the clock runs, Record Arm held = now.
				coreMuteGesture(ch, b.what == xlmode::B_SOLO, xlRecArm_, true);  // (corr2 console, A2) xl
				return;
			case xlmode::B_SELECT: xlSelect(ch, true); return;
			// (corr2 surface, S17 / T7) MACROS: the hands of the rack on the bottom row, fader 8
			case xlmode::B_FILL:
				xlFillHeld_ = true;
				rackFill(true);
				return;
			case xlmode::B_GEN:
			case xlmode::B_MUTATE:
			case xlmode::B_UNDO: xlHand(b.what); return;
			case xlmode::B_XFADE: xlXfadeFader(hw); return;
			case xlmode::B_TRACK: {  // (lot 0812C live) FORET's track, as its own row of mutes
				Instrument* inst = xlTrackMachine();
				if (!inst) {
					xlSay("XL TRACKS: no FORET in the rack");
					return;
				}
				if (b.col >= inst->trackMuteCount())
					return;
				// (corr2 console, A2, U2) twice within 300 ms = the track's dry cut,
				// only when nothing waits (the clock stopped, Record Arm held).
				if (b.col < 8 && core::mutehold::pressOf(false, true, running_ && !xlRecArm_, xlTrackPressAt_[b.col], now_)
				                     == core::mutehold::P_DRY
				    && inst->dryCutTrack(b.col)) {
					xlSay("XL TRACK %d dry cut", b.col + 1);
					return;
				}
				inst->askTrackMute(b.col, xlRecArm_);
				return;
			}
			case xlmode::B_PLAY: xlPlayKnob(base, b.col, b.arg, hw, prev); return;
			case xlmode::B_LIVE: {  // relative: the machine's LIVE encoder turned
				Instrument* inst = xlChannelMachine(ch);
				const int steps = xlRel_ ? xlRel_ : xlmode::liveSteps(prev, hw);
				if (!inst || !steps)
					return;
				inst->askLiveTurn(b.arg, steps, false);
				if (xlFirstSay(control))
					xlSay("XL: %s LIVE %d", chName(ch), b.arg + 1);
				return;
			}
			case xlmode::B_ORAGE: {
				const int64_t orage = xlOrageId_.load(std::memory_order_relaxed);
				if (orage < 0) {
					if (xlFirstSay(control))
						xlSay("XL ORAGE: no ORAGE in the rack");
					return;
				}
				xlFreeControl(control, orage, xlmode::kOrage[b.arg].param, xlfree::K_PARAM, "ORAGE", xlmode::kOrage[b.arg].label, hw, prev, false);
				return;
			}
			case xlmode::B_DECK: {
				const int64_t decks = xlDecksId_.load(std::memory_order_relaxed);
				if (decks < 0) {
					if (xlFirstSay(control))
						xlSay("XL DECKS: no CONFLUENCE");
					return;
				}
				const xlmode::DeckKnob& k = xlmode::kDecks[plane][control];
				xlFreeControl(control, decks, k.param, xlfree::K_PARAM, "DECKS", k.label, hw, prev, button);
				return;
			}
			case xlmode::B_MACRO: {
				const int n = b.arg;
				lcxl::Catch& c = xlMacroCatch_[n];
				if (!xlPick(c, macro_.set.m[n].value, hw, prev))
					return;
				char name[16];
				macro_.set.label(n, name, sizeof(name));
				if (core::MacroSet* s = macro_.undo.keepGesture(n, "%s", name))
					*s = macro_.set;
				const float from = macro_.set.m[n].value;  // (corrmod)
				if (macro_.set.setValue(n, hw)) {
					core::MacroBus::get().writeMacro(macro_.set, n, from);
					reportMacro(n, from, 0);
				}
				c.written = macro_.set.m[n].value;
				xlSay("XL: %s %d%%", name, static_cast<int>(std::lround(c.written * 100.f)));
				xlShow(name, hw, xl3::V_UNI);
				return;
			}
			case xlmode::B_MACRO_LFO: {
				const int n = b.arg;
				lcxl::Catch& c = xlLfoCatch_[n];
				const bool was = c.caught;
				if (!xlPick(c, 0.5f * (macroLfo_[n] + 1.f), hw, prev))
					return;
				macroLfo_[n] = hw == 0.5f ? 0.f : 2.f * hw - 1.f;
				char name[16];
				macro_.set.label(n, name, sizeof(name));
				if (!was && xlFirstSay(control))
					xlSay("XL: %s RACK LFO", name);
				char lfo[24];
				std::snprintf(lfo, sizeof(lfo), "%.10s LFO", name);
				xlShow(lfo, hw, xl3::V_BI);
				return;
			}
			case xlmode::B_RETURN: {
				const int bu = b.arg & 3;
				lcxl::Catch& c = xlRetCatch_[bu];
				const bool was = c.caught;
				if (!xlPick(c, params[retP(bu)].getValue(), hw, prev))
					return;
				if (clairiere::Mix* s = undo_.keepGesture(51000 + bu, "return %c", 'A' + bu))
					readMix(*s);
				handParam(retP(bu), hw);
				if (!was && xlFirstSay(control))
					xlSay("XL: return %c", 'A' + bu);
				char ret[12];
				std::snprintf(ret, sizeof(ret), "return %c", 'A' + bu);
				xlShow(ret, hw, xl3::V_UNI);
				return;
			}
			default: break;
		}
		const int t = xlChTargetOf(b);
		if (t < 0 || ch < 0 || ch >= kChannels)
			return;
		lcxl::Catch& c = xlCh_[ch][t];
		const bool was = c.caught;
		if (!xlPick(c, xlChGet(ch, t), hw, prev))
			return;
		xlChWrite(ch, t, hw);
		if (!was && t != XC_LEVEL && xlFirstSay(control))
			xlSay("XL: ch %d %s", ch + 1, xlChWhat(t));
		xlShowCh(ch, t, hw);
	}
	/// (lot 1612, xlecran) Core's control `t` of channel `ch` at `v`, on the XL 3's screen.
	void xlShowCh(int ch, int t, float v) {
		char n[32];
		std::snprintf(n, sizeof(n), "%d %.9s %s", ch + 1, chName(ch), xlChWhat(t));
		const uint8_t shape = t == XC_PAN ? xl3::V_PAN : t == XC_WIDTH || t == XC_FILTER || t >= XC_EQ0 ? xl3::V_BI : xl3::V_UNI;
		xlShow(n, v, shape);
	}
	static const char* xlChWhat(int t) {
		static const char* const kWhat[kXcTargets] = {"level", "send A", "send B", "send C", "send D", "pan", "width",
		                                              "filter", "drive", "comp", "EQ low", "EQ mid", "EQ high",
		                                              "groove swing", "groove nudge"};
		return t >= 0 && t < kXcTargets ? kWhat[t] : "-";
	}
	/// Core's control `t` of channel `ch` to `v`, in the console's Undo: one
	/// entry a gesture, the Push's own ids where it has them.
	void xlChWrite(int ch, int t, float v) {
		const int gid = t == XC_LEVEL ? 1000 + ch : t == XC_PAN ? 1100 + ch : t < XC_PAN ? 1200 + (t - XC_SEND0) * 16 + ch : 50000 + t * 16 + ch;
		if (clairiere::Mix* s = undo_.keepGesture(gid, "ch %d %s", ch + 1, xlChWhat(t)))
			readMix(*s);
		xlChSet(ch, t, v);
	}
	/// (lot 0712, xl3) LEARN: a Push encoder turned on Volume's pages (level,
	/// pan, sends) gives the XL's control that control of that channel.
	void xlConsoleLearn(int ch, int t) {
		core::MacroLearnTurn tr;
		tr.module = id;
		tr.target = xlmode::consoleTarget(ch, t);
		tr.kind = core::MK_AUTO;
		std::snprintf(tr.who, sizeof(tr.who), "CORE");
		std::snprintf(tr.name, sizeof(tr.name), "ch %d %s", ch + 1, xlChWhat(t));
		xlLearnTake(tr);
	}
	/// Cell `control` of the free bus goes to (module, target, kind): addressed
	/// once (its machine says where its control is before the knob writes).
	void xlFreeAddress(int control, int64_t module, int target, int kind) {
		if (xlFreeModule_[control] == module && xlFreeTarget_[control] == target && xlFreeKind_[control] == kind)
			return;
		xlfree::Bus& bus = xlfree::bus();
		xlFreeModule_[control] = module;
		xlFreeTarget_[control] = target;
		xlFreeKind_[control] = static_cast<uint8_t>(kind);
		xlFreeCatch_[control] = lcxl::Catch();
		xlFreeAddr_[control] = module == id ? 0 : bus.address(control, module, target, kind);
		xlFreeAdopted_[control] = bus.cell[control].doneSeq.load(std::memory_order_relaxed);
	}
	/// A control of the XL on a control of a machine (LEARN, ORAGE): the value
	/// through the free bus, with the pickup; Core's own effects (Core's id) at once.
	// A stored assignment follows its track when the kit changes.
	static const char* trackControlName(int64_t module, int target, const char* fallback, char (&name)[17]) {
		if (target < 0) return fallback;
		core::Registry::get().forEach([&](Instrument* i) {
			if (i->id == module && !std::strcmp(i->pushName(), "FORET") && target < int(i->params.size()))
				i->autoName(target, name, sizeof(name));
		});
		return *name ? name : fallback;
	}
	void xlFreeControl(int control, int64_t module, int target, int kind, const char* who, const char* name, float hw, float prev,
	                   bool button) {
		xlFreeAddress(control, module, target, kind);
		lcxl::Catch& c = xlFreeCatch_[control];
		const bool was = c.caught;
		int cch = -1, what = -1;
		if (module == id && xlmode::consoleOf(target, cch, what)) {  // (lot 0712, xl3) Core's console
			if (cch >= kChannels || what >= kXcTargets)
				return;
			const float now = xlChGet(cch, what);
			if (button)
				hw = now > 0.5f ? 0.f : 1.f;
			else if (!xlPick(c, now, hw, prev))
				return;
			xlChWrite(cch, what, hw);
			xlShowCh(cch, what, hw);
			if ((button || !was) && xlFirstSay(control))
				say("XL: %.8s %.12s", who, name);
			return;
		}
		else if (module == id) {  // a setting of Core's reverb, echo, inserts (core/CoreFx.hpp)
			core::corefx::Fx fx = coreFx();
			const float now = core::corefx::read(fx, target);
			if (button)
				core::corefx::write(fx, target, hw = now > 0.5f ? 0.f : 1.f);
			else if (xlPick(c, now, hw, prev))
				core::corefx::write(fx, target, hw);
			else
				return;
		}
		else {
			xlfree::Bus& bus = xlfree::bus();
			float now = -1.f;
			if (!bus.now(control, xlFreeAddr_[control], now))
				return;  // its machine has not said where its control is (or is gone)
			if (button)
				bus.send(control, hw = now > 0.5f ? 0.f : 1.f);
			else {
				xlfree::Cell& x = bus.cell[control];
				const uint32_t asked = x.askSeq.load(std::memory_order_relaxed);
				const uint32_t done = x.doneSeq.load(std::memory_order_acquire);
				const float p = lcxl::machineValue(c, now, x.took.load(std::memory_order_relaxed), asked, done, xlFreeAdopted_[control]);
				if (!xlPick(c, p, hw, prev))
					return;
				bus.send(control, hw);
			}
		}
		char current[17] = {};
		if (module != id) name = trackControlName(module, target, name, current);
		if ((button || !was) && xlFirstSay(control))
			xlSay("XL: %.8s %.12s", who, name);
		char n[24];
		std::snprintf(n, sizeof(n), "%.8s %.12s", who, name);
		// a control of a machine's own Rack param says its value in its own unit
		const bool rackParam = module != id && kind == xlfree::K_PARAM;
		xlShow(n, hw, xl3::V_UNI, rackParam ? module : -1, rackParam ? target : -1);
	}
	/// LEARN on / off (side Mute): the Push's encoders of the machines (and
	/// of Core's effects) give the XL's control moved last their control.
	void xlLearnOn(bool on) {
		core::MacroBus& bus = core::MacroBus::get();
		if (on && macro_.learning >= 0) {
			xlSay("XL LEARN: a rack macro learns");
			return;
		}
		xlLearn_ = on;
		xlLearnCtl_ = -1;
		xlLearnWaits_ = false;
		xlLearnGiven_ = -1;
		xlErase_ = false;
		xlSaidCtl_ = -1;
		if (macro_.learning < 0)
			bus.learning.store(on ? core::kRackMacros : -1, std::memory_order_relaxed);  // the machines post their turns
		if (on)
			xlSay("XL LEARN: XL knob + Push encoder");
		else
			xlSay("XL LEARN off: %d learnt", xlAssign_.count());
	}
	/// LEARN: a control of the XL moved = the one given (side Solo held: its LEARN cleared).
	void xlLearnPick(int control) {
		char n[12];
		xlmode::controlName(control, n, sizeof(n));
		const int mode = xlMode(), plane = xlPlane2() ? 1 : 0;
		if (xlErase_) {
			if (xlAssign_.clear(mode, plane, control)) {
				xlFreeModule_[control] = -1;  // addressed again at its next move
				xlFreeTarget_[control] = -1;
				xlSay("XL %s: back to %s", n, xlmode::kModeNames[mode]);
			}
			else if (xlFirstSay(control))
				xlSay("XL %s: nothing learnt", n);
			return;
		}
		if (xlLearnWaits_) {  // (corrmod) the Push's encoder was turned first
			xlLearnWaits_ = false;
			xlLearnCtl_ = control;
			xlLearnTake(xlLearnTurn_);
			xlLearnCtl_ = -1;
			xlLearnGiven_ = control;
			return;
		}
		if (xlLearnGiven_ == control)
			return;
		if (xlLearnCtl_ == control)
			return;
		xlLearnGiven_ = -1;
		xlLearnCtl_ = control;
		xlSaidCtl_ = control;
		if (const xlmode::Assign* as = xlAssign_.at(mode, plane, control)) {
			char current[17] = {};
			xlSay("XL %s=%.8s %.8s: turn", n, as->who, trackControlName(as->module, as->target, as->name, current));
		}
		else
			xlSay("XL LEARN %s: turn a Push enc", n);
	}
	/// LEARN: a turn a machine (or Core's effects) swallowed.
	void xlLearnTake(const core::MacroLearnTurn& t) {
		static_assert(static_cast<int>(xlfree::K_AUTO) == static_cast<int>(core::MK_AUTO) && static_cast<int>(xlfree::K_PARAM) == static_cast<int>(core::MK_PARAM), "the XL's kinds are the macros'");
		if (t.target < 0) {
			xlSay("XL LEARN: %s, nothing to take", t.who);
			return;
		}
		if (xlLearnCtl_ < 0) {
			if (xlLearnGiven_ >= 0 && t.module == xlLearnTurn_.module && t.target == xlLearnTurn_.target)
				return;  // the encoder just learnt still turns
			if (!xlLearnWaits_ || t.module != xlLearnTurn_.module || t.target != xlLearnTurn_.target)
				xlSay("XL LEARN %.8s: move an XL knob", t.name);
			xlLearnTurn_ = t;
			xlLearnWaits_ = true;
			xlLearnGiven_ = -1;
			return;
		}
		const int mode = xlMode(), plane = xlPlane2() ? 1 : 0;
		if (!xlAssign_.set(mode, plane, xlLearnCtl_, t.module, t.target, t.kind, t.who, t.name))
			return;
		xlFreeModule_[xlLearnCtl_] = -1;  // addressed at once by the LEDs (the pickup knows where it is)
		xlFreeTarget_[xlLearnCtl_] = -1;
		char n[12];
		xlmode::controlName(xlLearnCtl_, n, sizeof(n));
		xlSay("XL %s > %.8s %.12s", n, t.who, t.name);
	}
	/// (lcxl2) The column ORAGE takes when it is in the rack on no channel of
	/// its own: the last column of the bank with nothing heard, -1 = none.
	int xlOrageCol(int base) const {
		if (!xlOrageRef_.load(std::memory_order_relaxed))
			return -1;
		bool has[lcxl::kCols];
		for (int c = 0; c < lcxl::kCols; c++)
			has[c] = chHasSource_[base + c].load(std::memory_order_relaxed);
		return lcxl::spareColumn(has);
	}
	/// (lcxl2) The machine the knobs of column `col` play (it has a line in
	/// core/XlPlay.hpp), nullptr = none: the knobs do nothing. `slot`: its
	/// catches (the channel, or the last one for ORAGE).
	Instrument* xlMachineOf(int base, int col, int& slot, core::Registry::Ref& ref) const {
		const int ch = base + col;
		slot = ch;
		ref = static_cast<core::Registry::Ref>(chLink_[ch].load(std::memory_order_relaxed) >> 1);
		if (!ref && !chHasSource_[ch].load(std::memory_order_relaxed) && col == xlOrageCol(base)) {
			ref = xlOrageRef_.load(std::memory_order_relaxed);
			slot = kChannels;
		}
		Instrument* inst = ref ? core::Registry::get().resolve(ref) : nullptr;
		return inst && inst->xlEntry.load(std::memory_order_relaxed) >= 0 ? inst : nullptr;
	}
	/// (lcxl2) Knob `k` (0 top, 1 middle, 2 bottom) of column `col` at `hw`
	/// (`prev` before): the machine's control, with the pickup. Core never
	/// calls into the machine: the value and a count, taken in its process().
	void xlPlayKnob(int base, int col, int k, float hw, float prev) {
		int slot = 0;
		core::Registry::Ref ref = 0;
		Instrument* inst = xlMachineOf(base, col, slot, ref);
		if (!inst)
			return;
		if (xlPlayRef_[slot] != ref) {  // another machine there: every knob looks for its control again
			xlPlayRef_[slot] = ref;
			for (int i = 0; i < xlplay::kKnobs; i++) {
				xlPlay_[slot][i] = lcxl::Catch();
				xlAdopted_[slot][i] = inst->xlDoneSeq[i].load(std::memory_order_relaxed);
			}
		}
		const float now = inst->xlNow[k].load(std::memory_order_relaxed);
		if (now < 0.f)
			return;  // not published yet, or nothing there now
		const uint32_t asked = inst->xlAskSeq[k].load(std::memory_order_relaxed);
		const uint32_t done = inst->xlDoneSeq[k].load(std::memory_order_acquire);
		lcxl::Catch& c = xlPlay_[slot][k];
		const bool was = c.caught;
		const float took = inst->xlTook[k].load(std::memory_order_relaxed);
		const float p = lcxl::machineValue(c, now, took, asked, done, xlAdopted_[slot][k]);
		if (!xlPick(c, p, hw, prev))
			return;
		inst->xlAskValue[k].store(hw, std::memory_order_relaxed);
		inst->xlAskSeq[k].store(asked + 1, std::memory_order_release);
		const int entry = inst->xlEntry.load(std::memory_order_relaxed);
		const char* who = slot == kChannels ? "Orage" : chName(base + col);
		if (!was)
			xlSay("XL: %s %s", who, xlplay::label(entry, k));
		// (lot 1612, xlecran) the value at each step; a Rack param (PARAM, SOUND:
		// the UI thread asks the machine which sound) says it in its own unit
		char n[24];
		std::snprintf(n, sizeof(n), "%.9s %s", who, xlplay::label(entry, k));
		int param = -1;
		if (const xlplay::Machine* m = xlplay::at(entry)) {
			const xlplay::Knob& kn = m->k[k];
			if (kn.how == xlplay::PARAM)
				param = kn.target;
			else if (kn.how == xlplay::SOUND)
				param = kSoundFlag | kn.target;
		}
		xlShow(n, hw, xl3::V_UNI, param >= 0 ? inst->id : -1, param);
	}
	static constexpr int kSoundFlag = 1 << 20;  // (xlecran) a SOUND param: Instrument::xlSoundParam on the UI thread
	/// Audio thread, 60 times a second: the LEDs of the bank shown. (xlultime)
	/// The free cells of the mode and plane shown are addressed here, so that
	/// their machines say where their controls are before a knob moves.
	void xlLeds() {
		if (xlIn_.getDeviceId() < 0 && xlOut_.getDeviceId() < 0)
			return;
		wall::Banks bk = wallBanks();
		const int bank = bk.clamp(console_.bank);
		const int base = lcxl::baseOf(bk, bank);
		const int mode = xlMode(), plane = xlPlane2() ? 1 : 0, pair = xlPair_.load(std::memory_order_relaxed);
		xlModeShown_.store(mode, std::memory_order_relaxed);
		xlPlaneShown_.store(plane, std::memory_order_relaxed);
		xlBase_.store(base, std::memory_order_relaxed);
		const int64_t decks = xlDecksId_.load(std::memory_order_relaxed);
		const int64_t orage = xlOrageId_.load(std::memory_order_relaxed);
		xlmode::View v;
		v.mode = mode;
		v.fillHeld = xlFillHeld_;  // (corr2 surface, S17)
		v.plane2 = plane != 0;
		v.latched = xlMix_.load(std::memory_order_relaxed);
		v.learn = xlLearn_;
		v.learnControl = xlLearnCtl_;
		v.erase = xlErase_;
		if (plane) {  // (lot 0812C live) FORET's tracks on the bottom row
			if (Instrument* inst = xlTrackMachine()) {
				v.tracks = std::min(inst->trackMuteCount(), lcxl::kCols);
				v.trackMuted = inst->trackMutes();
			}
		}
		v.scenes = xlScenes_;
		if (xlScenes_) {
			const int playing = chainRun_.playing() >= 0 ? chainRun_.playing() : rackScene_;
			v.scenePlaying = playing >= 0 ? session_.buttonOf(playing) : -1;
		}
		v.upDown = true;
		for (int c = 0; c < lcxl::kCols; c++) {
			const int ch = base + c;
			lcxl::Column& k = v.cols[c];
			k.has = chHasSource_[ch].load(std::memory_order_relaxed);
			k.mute = params[muteP(ch)].getValue() > 0.5f;
			k.solo = params[soloP(ch)].getValue() > 0.5f;
			k.mutePending = pendingMix_.waiting(livecore::coreIndex(ch), false);
			k.soloPending = pendingMix_.waiting(livecore::coreIndex(ch), true);
			v.selected[c] = ch == mixSel_;
		}
		for (int i = 0; i < xlmode::kControls; i++) {
			uint8_t st = xlmode::KS_OFF;
			if (const xlmode::Assign* as = xlAssign_.at(mode, plane, i)) {
				xlFreeAddress(i, as->module, as->target, as->kind);
				st = xlFreeCatch_[i].caught ? xlmode::KS_FULL : xlmode::KS_LOW;
			}
			else {
				const xlmode::Builtin b = xlmode::builtin(mode, plane, i, pair);
				const int ch = b.col >= 0 ? base + b.col : -1;
				const bool has = ch >= 0 && v.cols[b.col].has;
				switch (b.what) {
					case xlmode::B_PLAY: {  // (lcxl2) lit where a machine answers, full = the knob holds its control
						int slot = 0;
						core::Registry::Ref ref = 0;
						if (xlMachineOf(base, b.col, slot, ref))
							st = xlPlayRef_[slot] == ref && xlPlay_[slot][b.arg].caught ? xlmode::KS_FULL : xlmode::KS_LOW;
						break;
					}
					case xlmode::B_LIVE: st = xlChannelMachine(ch) ? xlmode::KS_FULL : xlmode::KS_OFF; break;
					case xlmode::B_ORAGE:
						if (orage >= 0) {
							xlFreeAddress(i, orage, xlmode::kOrage[b.arg].param, xlfree::K_PARAM);
							st = xlFreeCatch_[i].caught ? xlmode::KS_FULL : xlmode::KS_LOW;
						}
						break;
					case xlmode::B_DECK:
						if (decks >= 0) {
							xlFreeAddress(i, decks, xlmode::kDecks[plane][i].param, xlfree::K_PARAM);
							st = xlFreeCatch_[i].caught ? xlmode::KS_FULL : xlmode::KS_LOW;
							if (i >= xlmode::kFocus0) {  // its buttons: what they turned on
								float now = 0.f;
								lcxl::Column& k = v.cols[xlmode::colOf(i)];
								const bool on = xlfree::bus().now(i, xlFreeAddr_[i], now) && now > 0.5f;
								(i < xlmode::kControl0 ? k.mute : k.solo) = on;
								k.has = true;
							}
						}
						break;
					case xlmode::B_MACRO:
						if (macro_.set.m[b.arg].count() > 0)
							st = xlMacroCatch_[b.arg].caught ? xlmode::KS_FULL : xlmode::KS_LOW;
						break;
					case xlmode::B_MACRO_LFO:
						if (macro_.set.m[b.arg].count() > 0)
							st = xlLfoCatch_[b.arg].caught ? xlmode::KS_FULL : xlmode::KS_LOW;
						break;
					case xlmode::B_RETURN: st = xlRetCatch_[b.arg & 3].caught ? xlmode::KS_FULL : xlmode::KS_LOW; break;
					default: {
						const int t = xlChTargetOf(b);
						if (t >= 0 && has)
							st = xlCh_[ch][t].caught ? xlmode::KS_FULL : xlmode::KS_LOW;
						break;
					}
				}
			}
			if (i < xlmode::kKnobs) {
				if (st == xlmode::KS_LOW && xlModel_.load(std::memory_order_relaxed) == xldev::M_XL3)
					st = xlmode::KS_FULL;  // (lot 0712, xl3) endless: nothing to look for
				v.knob[i] = st;
			}
		}
		if (xlOut_.getDeviceId() < 0)
			return;
		v.canLeft = lcxl::bankStep(bk, bank, -1) != bank;
		v.canRight = lcxl::bankStep(bk, bank, 1) != bank;
		const bool blink = std::fmod(now_ * 4.0, 1.0) < 0.5;
		const bool fast = std::fmod(now_ * 8.0, 1.0) < 0.5;
		lcxl::Leds l = xlmode::leds(v, blink, fast);
		for (int i = 0; i < lcxl::kLeds; i++)
			xlLed_[i].store(l.v[i], std::memory_order_relaxed);
	}
	/// UI thread: the ports looked for (core/XlDevice.hpp: each one asked who it
	/// is), the LEDs sent when they change, the XL 3's screen.
	void xlUiStep(float dt) {
		if (!isPrimary())
			return;  // a second Core leaves the XL to the first
		xlScan_ += dt;
		if (xlAuto_.load(std::memory_order_relaxed)) {
			// (lot 0712, xl3) The ports listed every 2 s (every 0.2 s while it asks).
			std::vector<xldev::Pair> ps;
			const std::vector<xldev::Pair>* now = nullptr;
			const float every = xlFinder_.state == xldev::Finder::PROBING ? 0.2f : 2.f;
			if (xlScan_ >= every) {
				xlScan_ = 0.f;
				ps = xlListPairs();
				now = &ps;
			}
			xlManualIn_ = xlManualOut_ = -2;
			xlApply(xlFinder_.tick(dt, now, xlIdSeq_.load(std::memory_order_acquire), xlIdModel_.load(std::memory_order_relaxed),
			                       xlSniff_.exchange(xldev::M_UNKNOWN, std::memory_order_relaxed),
			                       static_cast<uint8_t>(xlForce_.load(std::memory_order_relaxed)), xlUnit_));
		}
		else
			xlManualStep();
		const int out = xlOut_.getDeviceId();
		const uint8_t model = xlModel_.load(std::memory_order_relaxed);
		if (out < 0 || model == xldev::M_UNKNOWN) {
			xlSentValid_ = xl3SentValid_ = false;
			xlOutSeen_ = -1;
			return;
		}
		if (out != xlOutSeen_) {  // a new port: everything again
			xlOutSeen_ = out;
			xlSentValid_ = xl3SentValid_ = false;
		}
		lcxl::Leds l;
		for (int i = 0; i < lcxl::kLeds; i++)
			l.v[i] = xlLed_[i].load(std::memory_order_relaxed);
		if (model == xldev::M_XL3) {
			xl3Leds(l);
			xl3Screen();
			return;
		}
		const int tpl = xlTemplate_.load(std::memory_order_relaxed);
		if (xlSentValid_ && l == xlSent_ && tpl == xlSentTpl_)
			return;
		xlSend(l, tpl);
	}
	/// (lot 0712, xl3) Bytes to the XL, at once, on this (UI) thread.
	void xlSendBytes(const uint8_t* b, int n) {
		if (xlOut_.getDeviceId() < 0 || n <= 0)
			return;
		midi::Message msg;
		msg.bytes.assign(b, b + n);
		try {
			xlOut_.sendMessage(msg);
		}
		catch (...) {
			// a port that went away under the send
		}
	}
	/// (lot 0712, xl3) Every XL port of every driver, as pairs (core/XlDevice.hpp).
	std::vector<xldev::Pair> xlListPairs() {
		std::vector<xldev::Port> ins, outs;
		for (int driverId : midi::getDriverIds()) {
			midi::Driver* drv = midi::getDriver(driverId);
			if (!drv)
				continue;
			try {
				for (int i : drv->getInputDeviceIds())
					ins.push_back({driverId, i, drv->getInputDeviceName(i)});
				for (int i : drv->getOutputDeviceIds())
					outs.push_back({driverId, i, drv->getOutputDeviceName(i)});
			}
			catch (...) {
				// a driver that cannot list now: the next scan
			}
		}
		return xldev::pairs(ins, outs);
	}
	/// (lot 0712, xl3) What the scan decided.
	void xlApply(const xldev::Finder::Do& d) {
		if (d.close)
			xlRelease();
		if (d.open) {
			if (xlModel_.load(std::memory_order_relaxed) == xldev::M_XL3)
				xl3Leave();  // the XL 3 moves to another port (or model): its DAW mode off first
			xlModel_.store(xldev::M_UNKNOWN, std::memory_order_relaxed);
			xlIn_.setDriverId(d.pair.driver);
			xlIn_.setDeviceId(d.pair.in);
			xlOut_.setDriverId(d.pair.driver);
			xlOut_.setDeviceId(d.pair.out);
			xlIn_.channel = -1;
			xlOut_.channel = -1;
			xlBusy_ = xlIn_.getDeviceId() != d.pair.in || xlOut_.getDeviceId() != d.pair.out;
			xlSentValid_ = xl3SentValid_ = false;
		}
		const uint8_t m = xlFinder_.state == xldev::Finder::OPEN ? xlFinder_.model : static_cast<uint8_t>(xldev::M_UNKNOWN);
		xlModel_.store(m, std::memory_order_relaxed);
		if (d.identity)
			xlSendBytes(xldev::kIdentityRequest, sizeof(xldev::kIdentityRequest));
		if (d.init && m == xldev::M_XL3)
			xl3Init();
		if (d.announce)
			xlAnnounce_.store(d.announce > 0 ? 1 + m : -1, std::memory_order_relaxed);
	}
	/// (lot 0712, xl3) Auto-detect off: the ports of the menu; the model the
	/// menu's, else what they answer (asked when they change), else an mk2.
	void xlManualStep() {
		if (xlFinder_.state != xldev::Finder::IDLE)
			xlFinder_.reset();
		const int in = xlIn_.getDeviceId(), out = xlOut_.getDeviceId();
		if (in != xlManualIn_ || out != xlManualOut_) {
			if (xlModel_.load(std::memory_order_relaxed) == xldev::M_XL3)
				xl3Leave();
			xlModel_.store(xldev::M_UNKNOWN, std::memory_order_relaxed);
			xlManualIn_ = in;
			xlManualOut_ = out;
			xlManualSeq_ = xlIdSeq_.load(std::memory_order_acquire);
			xlSendBytes(xldev::kIdentityRequest, sizeof(xldev::kIdentityRequest));
		}
		uint8_t m = static_cast<uint8_t>(xlForce_.load(std::memory_order_relaxed));
		if (m == xldev::M_UNKNOWN)
			m = xlIdSeq_.load(std::memory_order_acquire) != xlManualSeq_ ? xlIdModel_.load(std::memory_order_relaxed) : static_cast<uint8_t>(xldev::M_MK2);
		if (in < 0 && out < 0)
			m = xldev::M_UNKNOWN;
		const uint8_t was = xlModel_.load(std::memory_order_relaxed);
		if (m == was)
			return;
		if (was == xldev::M_XL3)
			xl3Leave();
		xlModel_.store(m, std::memory_order_relaxed);
		if (m == xldev::M_XL3)
			xl3Init();
	}
	/// (lot 0712, xl3) Both ports closed, the XL left as it was found.
	void xlRelease() {
		xlBlank();
		xlIn_.setDeviceId(-1);
		xlOut_.setDeviceId(-1);
		xlModel_.store(xldev::M_UNKNOWN, std::memory_order_relaxed);
		xlSentValid_ = xl3SentValid_ = false;
		xlBusy_ = false;
		xlLetGo_.store(true, std::memory_order_release);  // (corr 2212) what it held (FILL, Device...)
	}
	/// (lot 0712, xl3) The XL 3 set up (its DAW interface): DAW mode, the three
	/// rows of encoders relative, no fader pickup of its own (Core's), the
	/// screen in three lines and no display of its own when a control moves,
	/// every LED sent again. Mixer / Control = the modes of factory 1 / 2.
	void xl3Init() {
		uint8_t m[xl3::kMsgMax];
		xlSendBytes(m, xl3::dawMode(true, m));
		for (uint8_t row : xl3::kRelRows)
			xlSendBytes(m, xl3::feature(row, 127, m));
		xlSendBytes(m, xl3::feature(xl3::kFaderPickup, 0, m));
		xlSendBytes(m, xl3::configure(xl3::kStationary, xl3::kThreeLines, m));
		xlSendBytes(m, xl3::configure(xl3::kTemporary, xl3::kThreeLines, m));
		for (int t = xl3::kFader0; t < xl3::kEnc0 + 24; t++)
			xlSendBytes(m, xl3::configure(static_cast<uint8_t>(t), 1, m));
		const int tpl = xlTemplate_.load(std::memory_order_relaxed);
		if (tpl != 8 && tpl != 9)
			xlTemplate_.store(8, std::memory_order_relaxed);
		xl3SentValid_ = false;
		xlStationMode_ = xlStationBase_ = -1;
	}
	/// (lot 0712, xl3) The XL 3 given back: its LEDs off, out of DAW mode (standalone).
	void xl3Leave() {
		if (xlOut_.getDeviceId() < 0)
			return;
		uint8_t m[xl3::kMsgMax];
		for (int i = 0; i < lcxl::kLeds; i++)
			if (const int cc = xl3::ledCc(i); cc >= 0)
				xlSendBytes(m, xl3::led(cc, 0, m));
		xlSendBytes(m, xl3::dawMode(false, m));
		xl3SentValid_ = false;
	}
	/// (lot 0712, xl3) The LEDs that changed, one CC each (the palette of the XL 3).
	void xl3Leds(const lcxl::Leds& l) {
		uint8_t m[3];
		for (int i = 0; i < lcxl::kLeds; i++) {
			const int cc = xl3::ledCc(i);
			if (cc < 0)
				continue;
			const uint8_t c = xl3::colour(l.v[i]);
			if (xl3SentValid_ && xl3Sent_[i] == c)
				continue;
			xlSendBytes(m, xl3::led(cc, c, m));
			xl3Sent_[i] = c;
		}
		xl3SentValid_ = true;
	}
	/// (lot 0712, xl3) The XL 3's screen: at rest PushRack, the mode and the
	/// channels; what Core says of the XL on the temporary display.
	void xl3Screen() {
		uint8_t m[xl3::kMsgMax];
		char a[24], b[24];
		const int mode = xlModeShown_.load(std::memory_order_relaxed), base = xlBase_.load(std::memory_order_relaxed);
		const int plane = xlPlaneShown_.load(std::memory_order_relaxed), pair = xlPair_.load(std::memory_order_relaxed);
		const char* modeName = xlmode::kModeNames[mode < 0 || mode >= xlmode::kModes ? 0 : mode];
		// (lot 1612, xlecran) At rest: where the XL is (mode, plane, channels) and what
		// its three rows of knobs do there ("SndA SndB Pan"): which page, at a glance.
		if (mode != xlStationMode_ || base != xlStationBase_ || plane != xlStationPlane_ || pair != xlStationPair_) {
			xlStationMode_ = mode;
			xlStationBase_ = base;
			xlStationPlane_ = plane;
			xlStationPair_ = pair;
			char title[24];
			std::snprintf(title, sizeof(title), "PushRack ch %d-%d", base + 1, base + 8);
			std::snprintf(a, sizeof(a), "%d %s plan %d", mode + 1, modeName, plane + 1);
			xlmode::rowsText(mode, plane, pair, b, sizeof(b));
			xlSendBytes(m, xl3::text(xl3::kStationary, 0, title, m));
			xlSendBytes(m, xl3::text(xl3::kStationary, 1, a, m));
			xlSendBytes(m, xl3::text(xl3::kStationary, 2, b, m));
			xlSendBytes(m, xl3::configure(xl3::kStationary, xl3::kTrigger, m));
		}
		const uint32_t q = xlScreenSeq_.load(std::memory_order_acquire);
		if (q == xlScreenSeen_ || (q & 1u))
			return;
		char said[64];
		for (size_t i = 0; i < sizeof(said); i++)
			said[i] = xlScreenText_[i].load(std::memory_order_relaxed);
		said[sizeof(said) - 1] = 0;
		const int64_t module = xlScreenModule_.load(std::memory_order_relaxed);
		const int param = xlScreenParam_.load(std::memory_order_relaxed);
		const float v = xlScreenV_.load(std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_acquire);
		if (xlScreenSeq_.load(std::memory_order_relaxed) != q)
			return;  // written again meanwhile: the next frame
		xlScreenSeen_ = q;
		xl3::screenLines(said, a, b, sizeof(a));
		if (module >= 0 && param >= 0)
			xl3UnitLine(module, param, v, b, sizeof(b));
		char title[24];
		std::snprintf(title, sizeof(title), "%s plan %d", modeName, plane + 1);
		xlSendBytes(m, xl3::text(xl3::kTemporary, 0, title, m));
		xlSendBytes(m, xl3::text(xl3::kTemporary, 1, a, m));
		xlSendBytes(m, xl3::text(xl3::kTemporary, 2, b, m));
		xlSendBytes(m, xl3::configure(xl3::kTemporary, xl3::kTrigger, m));
	}
	/// (lot 1612, xlecran) UI thread: the value line in the unit of the machine's own
	/// Rack param ("1.20 kHz [====  ]"), as its knob says it; the line is left as
	/// it was (percent) when the module, the param or its text is not there.
	void xl3UnitLine(int64_t module, int param, float v, char* out, size_t size) {
		rack::engine::Module* mod = APP && APP->engine ? APP->engine->getModule(module) : nullptr;
		if (!mod)
			return;
		if (param & kSoundFlag) {
			Instrument* inst = dynamic_cast<Instrument*>(mod);
			if (!inst)
				return;
			param = inst->xlSoundParam(param & ~kSoundFlag);
		}
		if (param < 0 || param >= static_cast<int>(mod->paramQuantities.size()) || !mod->paramQuantities[param])
			return;
		rack::engine::ParamQuantity* pq = mod->paramQuantities[param];
		std::string t = pq->getDisplayValueString();
		const std::string u = pq->getUnit();
		if (!u.empty())
			t += (u[0] == ' ' || u[0] == '%' ? "" : " ") + u;
		while (!t.empty() && t[0] == ' ')
			t.erase(0, 1);
		if (t.empty())
			return;
		xl3::valueLine(t.c_str(), v, xl3::V_UNI, out, size);
	}
	void xlSend(const lcxl::Leds& l, int tpl) {
		uint8_t buf[lcxl::kSysexMax];
		const int n = lcxl::sysex(l, tpl, buf);
		midi::Message msg;  // no frame: sent at once, on this (UI) thread
		msg.bytes.assign(buf, buf + n);
		try {
			xlOut_.sendMessage(msg);
		}
		catch (...) {
			// a port that went away under the send
		}
		xlSent_ = l;
		xlSentTpl_ = tpl;
		xlSentValid_ = true;
	}
	/// The XL's LEDs off (the module goes away, the port changes); (lot 0712,
	/// xl3) an XL 3 is given back out of its DAW mode.
	void xlBlank() {
		if (xlModel_.load(std::memory_order_relaxed) == xldev::M_XL3) {
			xl3Leave();
			return;
		}
		if (xlOut_.getDeviceId() < 0 || !xlSentValid_)
			return;
		lcxl::Leds l;
		std::memset(l.v, lcxl::Off, sizeof(l.v));
		xlSend(l, xlTemplate_.load(std::memory_order_relaxed));
	}
	json_t* xlToJson() {
		json_t* o = json_object();
		json_object_set_new(o, "auto", json_boolean(xlAuto_.load(std::memory_order_relaxed)));
		json_object_set_new(o, "mix", json_boolean(xlMix_.load(std::memory_order_relaxed)));  // (lcxl2) false = PLAY
		json_object_set_new(o, "in", xlIn_.toJson());
		json_object_set_new(o, "out", xlOut_.toJson());
		// (lot 0712, xl3) The model the menu forces (0 = asked), the unit it chose.
		json_object_set_new(o, "model", json_integer(xlForce_.load(std::memory_order_relaxed)));
		if (!xlUnit_.empty())
			json_object_set_new(o, "unit", json_string(xlUnit_.c_str()));
		// (lot 0612, xlultime) The sends of MIX, the templates given another mode, the LEARNs.
		json_object_set_new(o, "pair", json_integer(xlPair_.load(std::memory_order_relaxed)));
		bool over = false;
		for (int8_t m : xlModeOver_)
			over = over || m >= 0;
		if (over) {
			json_t* ms = json_array();
			for (int8_t m : xlModeOver_)
				json_array_append_new(ms, json_integer(m));
			json_object_set_new(o, "modes", ms);
		}
		json_t* as = json_array();
		for (int m = 0; m < xlmode::kModes; m++)
			for (int p = 0; p < xlmode::kPlanes; p++)
				for (int c = 0; c < xlmode::kControls; c++) {
					const xlmode::Assign& x = xlAssign_.a[m][p][c];
					if (!x.used())
						continue;
					json_t* e = json_object();
					json_object_set_new(e, "mode", json_integer(m));
					json_object_set_new(e, "plane", json_integer(p));
					json_object_set_new(e, "control", json_integer(c));
					json_object_set_new(e, "module", json_integer(x.module));
					json_object_set_new(e, "target", json_integer(x.target));
					json_object_set_new(e, "kind", json_integer(x.kind));
					json_object_set_new(e, "who", json_string(x.who));
					json_object_set_new(e, "name", json_string(x.name));
					json_array_append_new(as, e);
				}
		if (json_array_size(as))
			json_object_set_new(o, "assign", as);
		else
			json_decref(as);
		return o;
	}
	/// Absent (a patch of before): auto-detect, the XL found by its name if it
	/// is there; nothing else changes without one.
	void xlFromJson(json_t* o) {
		json_t* a = o ? json_object_get(o, "auto") : nullptr;
		const bool autoOn = a ? json_boolean_value(a) : true;
		xlAuto_.store(autoOn, std::memory_order_relaxed);
		// (lcxl2) Absent (a patch of before): PLAY, the knobs on the machines.
		json_t* mx = o ? json_object_get(o, "mix") : nullptr;
		xlMix_.store(mx ? json_boolean_value(mx) : false, std::memory_order_relaxed);
		// (lot 0712, xl3) Absent: the model asked, the first unit found.
		{
			json_t* md = o ? json_object_get(o, "model") : nullptr;
			const json_int_t v = md ? json_integer_value(md) : 0;
			xlForce_.store(v == xldev::M_MK2 || v == xldev::M_XL3 ? static_cast<int>(v) : 0, std::memory_order_relaxed);
			json_t* un = o ? json_object_get(o, "unit") : nullptr;
			xlUnit_ = un && json_string_value(un) ? json_string_value(un) : "";
		}
		// (lot 0612, xlultime) Absent: the modes as the templates say, sends A/B, no LEARN.
		xlReset();
		if (json_t* p = o ? json_object_get(o, "pair") : nullptr)
			xlPair_.store(json_integer_value(p) ? 1 : 0, std::memory_order_relaxed);
		if (json_t* ms = o ? json_object_get(o, "modes") : nullptr)
			for (size_t i = 0; i < json_array_size(ms) && i < static_cast<size_t>(xlmode::kTemplates); i++) {
				const json_int_t m = json_integer_value(json_array_get(ms, i));
				xlModeOver_[i] = static_cast<int8_t>(m >= 0 && m < xlmode::kModes ? m : -1);
			}
		if (json_t* as = o ? json_object_get(o, "assign") : nullptr)
			for (size_t i = 0; i < json_array_size(as); i++) {
				json_t* e = json_array_get(as, i);
				auto num = [e](const char* k) { return static_cast<int64_t>(json_integer_value(json_object_get(e, k))); };
				const char* who = json_string_value(json_object_get(e, "who"));
				const char* name = json_string_value(json_object_get(e, "name"));
				const int64_t kind = num("kind");
				xlAssign_.set(static_cast<int>(num("mode")), static_cast<int>(num("plane")), static_cast<int>(num("control")),
				              json_object_get(e, "module") ? num("module") : -1, static_cast<int>(num("target")),
				              kind == xlfree::K_PARAM ? xlfree::K_PARAM : xlfree::K_AUTO, who, name);
			}
		if (!autoOn) {
			if (json_t* v = json_object_get(o, "in"))
				xlIn_.fromJson(v);
			if (json_t* v = json_object_get(o, "out"))
				xlOut_.fromJson(v);
		}
		xlIn_.channel = -1;
		xlOut_.channel = -1;
		xlScan_ = 2.f;
	}

	// --- (v3-live, 2026-11-23) SYNC: MIDI clock (core/MidiSync.hpp) ------------------------
	midi::Message syncInMsg_;
	midi::Message syncOutMsg_;
	void syncSend(uint8_t b, int64_t frame) {
		if (syncDelay_.hold(b, frame, 1.f / sampleTime_))
			return;  // (lot 1212 jointures) OFFSET: sent by syncOut() when due
		syncSendNow(b, frame);
	}
	void syncSendNow(uint8_t b, int64_t frame) {
		syncOutMsg_.bytes[0] = b;  // (one byte: sized in the constructor)
		syncOutMsg_.setFrame(frame);
		syncOut_.sendMessage(syncOutMsg_);
	}
	/// FOLLOW: Start / Continue / Stop / Song Position and the pulses, each sample.
	void syncIn(const ProcessArgs& args) {
		const int mode = syncMode_.load(std::memory_order_relaxed);
		if (syncIn_.getDeviceId() >= 0) {
			while (syncIn_.tryPop(&syncInMsg_, args.frame)) {
				if (mode != midisync::FOLLOW)
					continue;
				using F = midisync::Follow;
				F::Event ev = follow_.onMessage(syncInMsg_.bytes.data(), static_cast<int>(syncInMsg_.bytes.size()), now_);
				switch (ev) {
					case F::EV_START:
						if (running_)
							setRunning(false);
						setRunning(true);
						followHas_ = true;
						break;
					case F::EV_CONTINUE:
						if (!running_)
							setRunning(true);
						{  // (corr 2212) Continue somewhere else: a Reset there (put back, the machines waited, silent, for where they were)
							const double was = beat_;
							beat_ = follow_.beatOfTick();
							if (beat_ != was) {
								const int64_t t = static_cast<int64_t>(beat_ * core::kPPQN);
								transport_.tick.store(t, std::memory_order_relaxed);
								transport_.beatTicks.store(beat_ * core::kPPQN, std::memory_order_relaxed);
								meterBackToZero();
								waitsMoved(t);
								transport_.resetCount.fetch_add(1, std::memory_order_relaxed);
							}
						}
						lastTick_ = -1;
						followHas_ = true;
						break;
					case F::EV_STOP:
						setRunning(false);
						break;
					case F::EV_SPP:
						if (!running_) {
							beat_ = follow_.beatOfTick();
							transport_.tick.store(static_cast<int64_t>(beat_ * core::kPPQN), std::memory_order_relaxed);
							meterBackToZero();  // (lot2012 mesure) the song position counts its bars from 0
							transport_.beatTicks.store(beat_ * core::kPPQN, std::memory_order_relaxed);  // (lot2012 rack)
						}
						break;
					case F::EV_PULSE:
						if (followAdopt_ && running_ && !follow_.running) {
							// (v6, L1) pulses again after a loss or a change of mode, no
							// Start: the clock takes Core's place (it does not pull it back).
							follow_.running = true;
							follow_.startPending = false;
							follow_.tick = static_cast<int64_t>(std::llround(beat_ * core::kPPQN));
						}
						followAdopt_ = false;
						followHas_ = true;
						if (follow_.pulsesSeen >= 6) {
							tempoRamp_.cancel();  // the outside has the tempo
							params[BPM_PARAM].setValue(math::clamp(static_cast<float>(follow_.bpm()), 20.f, 300.f));
						}
						if (running_ && follow_.running && beat_ < follow_.beatOfTick())
							beat_ = follow_.beatOfTick();  // late: catch up with the pulse
						break;
					default: break;
				}
			}
		}
		if (mode != midisync::FOLLOW)
			followHas_ = false;
		else if (follow_.lost(now_)) {
			followHas_ = false;
			follow_ = midisync::Follow();  // (v6, L1) its old tick no longer holds Core back
			followAdopt_ = running_;
		}
	}
	/// LEAD: Start / Stop with Core's, a pulse at each of its ticks (at the tempo while stopped).
	void syncOut(const ProcessArgs& args) {
		if (syncMode_.load(std::memory_order_relaxed) != midisync::LEAD || syncOut_.getDeviceId() < 0) {
			syncWasRunning_ = false;  // (v6, L9) into LEAD while Core plays: a Start (the DAW stood still)
			syncDelay_.clear();
			return;
		}
		for (uint8_t held; syncDelay_.next(args.frame, held);)
			syncSendNow(held, args.frame);  // (lot 1212 jointures) OFFSET: what is due now
		if (running_ != syncWasRunning_) {
			syncWasRunning_ = running_;
			syncSend(running_ ? midisync::START : midisync::STOP, args.frame);
		}
		bool pulse = running_ ? straightTicked_ : idlePulse_.step(params[BPM_PARAM].getValue(), args.sampleTime);
		if (pulse)
			syncSend(midisync::CLOCK, args.frame);
	}
	/// LINK: Link's tempo and beat every 32 samples (run on at the tempo between),
	/// the tempo agreed both ways (Core's hand moved = to Link, else from Link).
	void syncLink(const ProcessArgs& args) {
		if (syncMode_.load(std::memory_order_relaxed) != midisync::LINK) {
			linkHas_ = linkJoined_ = false;
			return;
		}
		double before = linkBeat_;
		linkBeat_ += linkTempo_ / 60.0 * args.sampleTime;
		if (linkArmed_ && std::floor(linkBeat_ / 4.0) != std::floor(before / 4.0)) {
			// (v6, L5) Link's bar line: Core starts on it.
			linkArmed_ = false;
			linkStarting_ = true;
			setRunning(true);
			linkStarting_ = false;
			beat_ = linkBeat_ - 4.0 * std::floor(linkBeat_ / 4.0);
		}
		if ((++linkCount_ & 31) != 0 && linkHas_)
			return;
		double tempo = 120.0, beat = 0.0;
		bool playing = false;
		double ahead = modEngine_ ? modEngine_->getBlockDuration() : 0.0;  // the output is a block late
		if (!link_.capture(ahead, tempo, beat, &playing)) {
			linkHas_ = linkJoined_ = false;
			if (linkArmed_) {  // Link gone while Play waited: Play now
				linkArmed_ = false;
				linkStarting_ = true;
				setRunning(true);
				linkStarting_ = false;
			}
			return;
		}
		linkHas_ = true;
		// (v6, L7) Start / Stop Sync: Live's Play / Stop moves Core's (on Link's bar).
		if (linkJoined_ && playing != linkPlayingSeen_) {
			linkPlayingSeen_ = playing;
			params[RUN_PARAM].setValue(playing ? 1.f : 0.f);
		}
		linkTempo_ = tempo;
		linkBeat_ = beat;
		float bpm = params[BPM_PARAM].getValue();
		if (!linkJoined_) {
			linkJoined_ = true;
			linkPlayingSeen_ = playing;  // (v6, L7) the session as it is when joined: nothing to follow yet
			if (linkPeers_.load(std::memory_order_relaxed) > 0) {  // others play: their tempo
				params[BPM_PARAM].setValue(math::clamp(static_cast<float>(tempo), 20.f, 300.f));
				tempoRamp_.cancel();
			}
			else
				link_.setTempo(bpm);  // alone: ours
			linkBpmSent_ = params[BPM_PARAM].getValue();
			return;
		}
		if (std::fabs(bpm - linkBpmSent_) > 1e-3f) {  // the hand (Push, tap, a set, a scene's ramp)
			link_.setTempo(bpm);
			linkTempo_ = bpm;
			linkBpmSent_ = bpm;
		}
		else if (std::fabs(static_cast<float>(tempo) - bpm) > 1e-3f) {  // another app moved it
			params[BPM_PARAM].setValue(math::clamp(static_cast<float>(tempo), 20.f, 300.f));
			linkBpmSent_ = params[BPM_PARAM].getValue();
			tempoRamp_.cancel();
		}
	}
	json_t* syncToJson() {
		json_t* o = json_object();
		json_object_set_new(o, "mode", json_integer(syncMode_.load(std::memory_order_relaxed)));
		json_object_set_new(o, "in", syncIn_.toJson());
		json_object_set_new(o, "out", syncOut_.toJson());
		json_object_set_new(o, "offsetMs", json_integer(syncDelay_.ms));  // (lot 1212 jointures)
		return o;
	}
	/// Absent (a patch of before): OFF, no port.
	void syncFromJson(json_t* o) {
		json_t* m = o ? json_object_get(o, "mode") : nullptr;
		int mode = m ? static_cast<int>(json_integer_value(m)) : midisync::OFF;
		syncMode_.store(mode >= 0 && mode < midisync::MODE_COUNT ? mode : midisync::OFF, std::memory_order_relaxed);
		if (json_t* v = o ? json_object_get(o, "in") : nullptr)
			syncIn_.fromJson(v);
		if (json_t* v = o ? json_object_get(o, "out") : nullptr)
			syncOut_.fromJson(v);
		syncOut_.channel = -1;  // the clock is a system message: no channel
		followHas_ = false;
		json_t* om = o ? json_object_get(o, "offsetMs") : nullptr;  // (lot 1212 jointures) absent: 0
		syncDelay_.ms = om ? math::clamp(static_cast<int>(json_integer_value(om)), 0, midisync::Delay::kMaxMs) : 0;
		syncDelay_.clear();
	}

	// --- the chain of the rack's scenes (2026-11-04, core/Session.hpp) ----------
	/// "CHAIN A1 x2 > B3 (4 bars a pass)" ((2026-11-05) wave 4: the tags A1-D8).
	void chainSay(int n) {
		session::RackChain t;
		session::sharedMap().chainTable(t);
		char buf[40];
		session::rackChainText(t, n, buf, sizeof(buf));
		int bars = session::sharedMap().barsPerPass();
		sessionSay("CHAIN %s  (%d bar%s a pass)", buf, bars, bars == 1 ? "" : "s");
	}
	/// Scene `from` held + scene `to`: `from` chains to `to` (the same pair
	/// again: off). The press of `from` is taken back, as by an edit.
	void chainGesture(int from, int to) {
		keepMap("scene %s chain", from);
		stage_.beforeEdit(session_);
		pressTakenBack();  // (lot 0812, A2)
		session::RackChain t;
		session::sharedMap().chainTable(t);
		if (shift_)
			t.toggleAny(from, to);  // (reanalyse 4, manques) Shift: "?", at random in the pool
		else
			t.toggle(from, to);
		session::sharedMap().setChainTable(t);
		stage_.afterEdit(session_);
		chainSay(from);
	}
	/// A scene button held, encoder 1: its Times; encoder 2: the bars of a pass.
	/// (2026-11-05, charter live 3: the same on every machine) Encoder 1 = Next
	/// (the scene it chains to, or none), encoder 2 = its Times, encoder 3 =
	/// the bars of a pass. True = taken.
	bool chainTurn(int n, int delta) {
		// (lot2012 core2) Encoder 6 = B (the second outcome), encoder 7 = the chance of A.
		if (!stage_.menu.held() || n < 0 || (n > 2 && n != 5 && n != 6) || delta == 0)
			return false;
		int scene = stage_.menu.scene;
		session::SceneMap& m = session::sharedMap();
		static const char* kWhat[7] = {"scene %s chain next", "scene %s chain times", "bars of a pass", "", "", "scene %s chain B", "scene %s chain A%%"};
		if (session::SceneMapData* s = mapUndo_.keepGesture(1000 + n, kWhat[n], session::sceneTag(scene)))
			m.save(*s);
		if (!stage_.menu.edited) {
			stage_.beforeEdit(session_);
			pressTakenBack();  // (lot 0812, A2)
			stage_.afterEdit(session_);
		}
		int step = delta > 0 ? 1 : -1;
		session::RackChain t;
		m.chainTable(t);
		if (n == 0) {
			// None, then the other scenes in order (itself skipped).
			int next = t.next(scene);
			do
				next = next + step > session::kScenes - 1 ? -1 : next + step < -1 ? session::kScenes - 1 : next + step;  // (2026-11-05) wave 4: A1-D8
			while (next == scene);
			t.set(scene, next, t.times(scene), core::kChainPassesMax);
			m.setChainTable(t);
		}
		else if (n == 1) {
			t.set(scene, t.next(scene), t.times(scene) + step, core::kChainPassesMax);
			m.setChainTable(t);
		}
		else if (n == 5 || n == 6) {  // (lot2012 core2) Live's follow action A / B
			if (!t.chained(scene)) {
				sessionSay("%s: no chain   encoder 1 = A first", session::sceneTag(scene));
				return true;
			}
			int b = t.link[scene].alt;
			int pct = t.chance(scene);
			if (n == 5) {
				do
					b = b + step > session::kScenes - 1 ? -1 : b + step < -1 ? session::kScenes - 1 : b + step;
				while (b == scene || (b >= 0 && b == t.next(scene)));
				if (b >= 0 && pct >= 100)
					pct = 50;  // B chosen: half and half to begin with
			}
			else
				pct = pct + step * 5;
			if (t.link[scene].any && b >= 0) {
				t.link[scene].any = false;  // A / B replaces "?"
			}
			t.setAlt(scene, b, b < 0 ? 100 : pct);
			m.setChainTable(t);
		}
		else
			m.setBarsPerPass(m.barsPerPass() + step);
		chainSay(scene);
		return true;
	}

	void sessionEvent(const PushEvent& e) {
		fillSession();
		if (xfadeScene(e))  // (2026-11-05) wave 3: a scene button with the finger on the crossfader = B
			return;
		// (lot 0812C, genrack) Shift + New held: a pad = the style of the rack
		// (rows 1-5, the 35 genres) or a GEN of the history (row 8); never a pattern launched.
		const bool padEvent = e.type == PushEvent::Type::PadDown || e.type == PushEvent::Type::PadUp
		                   || e.type == PushEvent::Type::PadPressure;
		if (rackNewHeld_ && padEvent) {
			if (e.type == PushEvent::Type::PadDown)
				rackStylePad(e.row, e.col);
			return;
		}
		// (lot 0812C, genrack) Select + any pad of a column: that machine KEPT
		// from the rack's GEN / MUTATE / ANCHOR (again = not).
		if (selectHeld_ && padEvent && !stage_.menu.held()) {
			if (e.type == PushEvent::Type::PadDown)
				rackKeepToggle(e.col);
			return;
		}
		// (lot 0812C) A pattern or a scene launched: the machines' Undo is theirs again.
		if (e.type == PushEvent::Type::PadDown || (e.type == PushEvent::Type::SceneButton && e.down))
			rackTouched_.disarm();
		// (2026-11-05) Select + a scene: as stored by hand (not the release of a
		// scene held from before Select).
		// (2026-11-05) wave 4: a scene button is the scene of the page shown (session_.sceneOf).
		if (e.type == PushEvent::Type::SceneButton && selectHeld_
		    && !stage_.menu.heldButton(e.index)) {  // (lot 0812, A3) the button held, whatever page is shown
			if (e.down)
				reloadRackScene(session_.sceneOf(e.index));
			return;
		}
		// (lot2012 rack) SCENE MUTES: Mute held + a scene = it keeps the mutes
		// (again = forgotten); Shift + Mute + a scene = SCENE MUTES on / off.
		if (e.type == PushEvent::Type::SceneButton && muteHeld_ && !soloHeld_ && !stage_.menu.heldButton(e.index)) {
			if (e.down) {
				if (shift_) {
					sceneMutesOn_ = !sceneMutesOn_;
					sessionSay(sceneMutesOn_ ? "SCENE MUTES: ON   a scene that keeps mutes puts them back when it lands"
					                         : "SCENE MUTES: off   the scenes leave the mutes alone");
				}
				else
					sceneMutesGesture(session_.sceneOf(e.index));
			}
			return;
		}
		// (2026-11-05) Mute / Solo held + any pad of a column: that column's
		// machine (as the row above the pads); never a pattern launched.
		if ((muteHeld_ || soloHeld_) && (e.type == PushEvent::Type::PadDown || e.type == PushEvent::Type::PadUp
		                                 || e.type == PushEvent::Type::PadPressure)) {
			int i = session_.at(e.col);
			if (e.type == PushEvent::Type::PadDown && i >= 0 && sessionOwner_[i])
				toggleMachine(sessionOwner_[i], soloHeld_ && !muteHeld_, shift_);
			return;
		}
		// (2026-11-05) A scene held: the row above the pads is the transition's,
		// never a mute (before the menu opens it says why it is not open).
		if (e.type == PushEvent::Type::LowerButton && stage_.menu.held() && !stage_.menu.open) {
			if (e.down)
				sessionSay(!running_ ? "TRANSITION: the clock is stopped (a scene lands at once)"
				                  : !sceneOnBar() ? "TRANSITION: EVERYBODY ON THE BAR is off (Shift + Session)"
				                  : stage_.menu.atOnce ? "TRANSITION: Shift + scene landed at once (none to it)"  // (lot 0812F, scenes, B7)
				                                  : "TRANSITION: hold the scene a little longer");
			return;
		}
		if (sceneMapButton(e))
			return;
		// (2026-11-04) A scene button held + another one: the chain.
		if (e.type == PushEvent::Type::SceneButton && e.down && stage_.menu.held()
		    && session_.sceneOf(e.index) != stage_.menu.scene) {
			chainGesture(stage_.menu.scene, session_.sceneOf(e.index));
			return;
		}
		if (e.type == PushEvent::Type::SceneButton && e.down) {
			chainBefore_ = chainRun_;
			rackBefore_ = rackScene_;  // (lot 0812, A2)
		}
		// A pad while a scene button is held edits that scene (the Stage does it):
		// what it was, for Undo.
		if (e.type == PushEvent::Type::PadDown && stage_.menu.held() && session_.editable(e.col, e.row))
			keepMap("scene %s edit", stage_.menu.scene);
		// (lot 0812C live, ANALYSE_0712 s_live N1) LAUNCH ON RELEASE (SETS page):
		// the touch of a scene only holds it; its release launches it, unless
		// the hold became something else (a kind of transition, an edit, the
		// chain, its name...). Shift + a scene: at once, as ever.
		const bool deferPress = launchOnRelease_ && e.type == PushEvent::Type::SceneButton && e.down && !shift_
		                        && !stage_.conductor.active() && !stage_.menu.held();
		int releaseLaunch = -1;
		if (e.type == PushEvent::Type::SceneButton && !e.down && releaseScene_ >= 0 && stage_.menu.heldButton(e.index)) {
			if (stage_.menu.scene == releaseScene_ && !stage_.menu.edited && stage_.menu.kind == transition::None)
				releaseLaunch = releaseScene_;
			releaseScene_ = -1;
		}
		// A scene button held, a transition queued: core/Transition.hpp first.
		if (stage_.onEvent(e, session_, shift_, transport_.tick.load(std::memory_order_relaxed), now_)) {
			pressTakenBack();  // (lot 0812, A2) a pad or a kind of transition took the press back
			// (lot 0812F, scenes, ANALYSE_0712 g_core_session B3) A transition already
			// asked of the rack, sent to another scene in its last bar: Core counts
			// that scene (its key, tempo, phrase and chain), not the one left.
			if (stage_.relaunched >= 0) {
				const int n = stage_.relaunched;
				stage_.relaunched = -1;
				chainRun_.launched(n, transport_.tick.load(std::memory_order_relaxed), running_);
				rackScene_ = n;
				followScene(n);
			}
			stageSaid();
			return;
		}
		if (deferPress) {  // (lot 0812C live) held: nothing asked of the rack yet
			stage_.menu.launched = false;
			releaseScene_ = stage_.menu.scene;
			stageSaid();
			return;
		}
		if (releaseLaunch >= 0) {  // (lot 0812C live) let go, nothing chosen: it leaves now
			pressTakenBack();
			stageSaid();
			session_.launch(releaseLaunch, sceneOnBar());
			chainRun_.launched(releaseLaunch, transport_.tick.load(std::memory_order_relaxed), running_);
			rackScene_ = releaseLaunch;
			pressAtOnce_ = false;
			return;
		}
		pressTakenBack();
		stageSaid();
		sessionGuide_.onEvent(e, shift_);
		if ((e.type == PushEvent::Type::PadDown || e.type == PushEvent::Type::LowerButton) && e.down)
			padSaidUntil_ = now_ + 3.0;  // its words on line 1, then what the encoders play (core/PlayDeck.hpp)
		// (2026-11-05) Shift + a scene: without waiting for the bar line, once
		// (EVERYBODY ON THE BAR stays as it is; each machine on its own boundary).
		bool shiftNow = shift_ && e.type == PushEvent::Type::SceneButton && e.down && sceneOnBar() && running_;
		session::View::Result r = session_.onEvent(e, sceneOnBar() && !shiftNow);
		if (e.type == PushEvent::Type::SceneButton && e.down) {  // the scene launched counts its bars
			chainRun_.launched(session_.sceneOf(e.index), transport_.tick.load(std::memory_order_relaxed), running_);
			rackScene_ = session_.sceneOf(e.index);
			pressAtOnce_ = shiftNow;  // (lot 0812, A2)
			if (shiftNow) {
				stage_.menu.atOnce = true;  // (lot 0812F, scenes, B7) landed: no transition to it on this hold
				sessionSay("SCENE %s now, not on the bar (once)", session::sceneTag(rackScene_));
			}
		}
		// The row above the pads: that column's machine, on whichever mixer
		// carries it (the same as Mute held + its button of the upper row).
		// (2026-11-05) On the next bar while the clock runs; Shift + it = now.
		if (r.mute >= 0 && sessionOwner_[r.mute])
			toggleMachine(sessionOwner_[r.mute], soloHeld_ && !muteHeld_, shift_);
	}

	void renderSession() {
		if (setsView_) {  // (v3-live) the SETS page
			renderSets();
			return;
		}
		fillSession();
		bool onBar = sceneOnBar();
		sessionCanvas_.clear();
		session_.render(sessionCanvas_, running_ ? transport_.tick.load(std::memory_order_relaxed) : 0, onBar);
		// (2026-11-04) The scene the one that plays chains to blinks amber (a
		// scene waiting blinks green, the one that plays is lit).
		// (2026-11-05) wave 4: lit only when it is on the page shown.
		int chainNext = chainRun_.nextOf(session::sharedMap());
		if (chainNext >= 0 && session_.buttonOf(chainNext) >= 0) {
			session::SceneState st = session_.sceneState(chainNext);
			if (st != session::SceneState::Playing && st != session::SceneState::Queued)
				sessionCanvas_.setScene(session_.buttonOf(chainNext), push::ButtonColor::Amber, push::Led::Blink);
		}
		// (2026-11-05) The rack scene launched last stays dim green when the
		// rack drifted from it.
		if (rackScene_ >= 0 && session_.buttonOf(rackScene_) >= 0) {
			session::SceneState st = session_.sceneState(rackScene_);
			if (st != session::SceneState::Playing && st != session::SceneState::Queued && chainNext != rackScene_)
				sessionCanvas_.setScene(session_.buttonOf(rackScene_), push::ButtonColor::Green, push::Led::Dim);
		}
		// (2026-11-05) Line 1: the phrase of the scene that plays, where ON THE
		// BAR was (it is on the Shift layer); the energy moves to the left block.
		char phraseBuf[24];
		phrase(phraseBuf, sizeof(phraseBuf));
		if (phraseBuf[0] && session_.count > 0)
			sessionCanvas_.setBlock(0, 1, phraseBuf);
		int64_t tick = transport_.tick.load(std::memory_order_relaxed);
		stage_.render(sessionCanvas_, tick, now_, session_.scenePage);  // (2026-11-05) wave 4: its page
		float energy = stage_.conductor.energy(tick);
		if (phraseBuf[0] && session_.count > 0 && !stage_.conductor.active()
		    && (energy != 0.f || now_ - stage_.stripSeen < transition::Stage::kEnergyShowSeconds)) {
			char buf[24];
			transition::Stage::energyText(buf, sizeof(buf), energy);
			sessionCanvas_.setBlock(0, 0, buf);
			sessionCanvas_.setBlock(0, 1, phraseBuf);
		}
		// (lot 0812, ANALYSE_0712 s_live N4) A set waiting: its count down here
		// too ("> SET 05 in 2.3"), not only on the SETS page. A transition
		// under way keeps the whole line; a scene held writes its own.
		if (!stage_.conductor.active() && sets_.lander.pending() >= 0) {
			char buf[40];
			int pend = sets_.lander.pending();
			livesets::waitText(sets_.lander, tick, running_, setName(pend), buf, sizeof(buf));
			if (buf[0])
				sessionCanvas_.setBlock(0, 0, buf);
		}
		renderSessionDeck();  // what the encoders play (core/PlayDeck.hpp)
		renderXfade();        // (2026-11-05) wave 3: the rack crossfader
		// A scene button held: what that scene asks of each column (Duplicate
		// held: the scene being copied).
		if (stage_.menu.held()) {
			session_.renderScene(sessionCanvas_, stage_.menu.scene);
			renderSceneHeld(stage_.menu.scene);
		}
		else if (duplicateHeld_ && duplicateFrom_ >= 0)
			session_.renderScene(sessionCanvas_, duplicateFrom_);
		// (lot 0812C, genrack) The machines KEPT from the rack's GEN: KEPT under their names.
		for (int col = 0; col < session::kColumns; col++) {
			int i = session_.at(col);
			if (i >= 0 && sessionOwner_[i] && rackKeep_.has(sessionOwner_[i]->id))
				sessionCanvas_.setColumn(2, col, "KEPT");
		}
		sessionGuide_.select = selectHeld_;
		sessionGuide_.apply(sessionCanvas_, shift_, [&](core::Legend& l, bool shiftLayer) { session_.legend(l, shiftLayer, onBar); });
		if (rackNewHeld_)
			renderRackStyle();  // (lot 0812C) Shift + New held: the styles of the rack
		stage_.renderMenu(sessionCanvas_, session_.scenePage);
		if (loadmeter::level(loadEngine_) >= loadmeter::L_WARN && !stage_.menu.held()) {  // (lot 0812C live) the load
			char buf[24];
			loadmeter::blockText(loadEngine_, loadHeaviest_, buf, sizeof(buf));
			sessionCanvas_.setBlock(0, 3, buf);
		}
		sceneName_.draw(sessionCanvas_);  // the NAME page of a rack scene, over everything
		if (sceneName_.open && sceneNameOf_ >= 0)  // (lot 0812C live, D1) the roles, one tap each
			for (int k = 0; k < sceneroles::kRoles; k++) {
				sessionCanvas_.setColumn(3, k, sceneroles::kLabels[k]);
				sessionCanvas_.setLower(k, push::ButtonColor::Amber, push::Led::Full);
			}
		renderSceneMood();  // (2026-11-05) wave 3: REC on line 1, the KEY & TEMPO page
		macroName_.draw(sessionCanvas_);  // (2026-11-05) wave 3: a macro's NAME
		renderCanvas(sessionCanvas_);
	}
	/// (2026-11-05) A scene held: its three uses, all on line 1 at once (pads =
	/// its pattern of each column, a scene = its chain, the row = a transition
	/// once the menu opens, encoders 1-3 = Next / Times / Bars).
	void renderSceneHeld(int n) {
		const session::SceneMap& m = session::sharedMap();
		char name[12], buf[40];
		m.label(n, name, sizeof(name));
		std::snprintf(buf, sizeof(buf), "%s held%s", name, session_.sceneIsDefault(n) ? "" : " *");
		sessionCanvas_.setBlock(0, 0, buf);
		sessionCanvas_.setBlock(0, 1, std::fmod(now_, 4.0) < 2.0 ? "pads = pattern" : "brings its SOUND");  // (corrjeu) the filter closed before comes back with it
		session::RackChain t;
		m.chainTable(t);
		if (t.chained(n)) {
			char next[12];
			m.label(t.next(n), next, sizeof(next));
			std::snprintf(buf, sizeof(buf), "CHAIN>%s x%d", next, t.times(n));
		}
		else
			std::snprintf(buf, sizeof(buf), "scene = CHAIN");
		sessionCanvas_.setBlock(0, 2, buf);
		if (t.chained(n) && !t.isAny(n)) {  // (lot2012 core2) the second outcome, encoders 6-7
			sessionCanvas_.setColumn(1, 5, "B:");
			sessionCanvas_.setColumn(2, 5, t.alt(n) >= 0 ? session::sceneTag(t.alt(n)) : "--");
			char pct[12];
			std::snprintf(pct, sizeof(pct), "%d%%", t.alt(n) >= 0 ? t.chance(n) : 100);
			sessionCanvas_.setColumn(1, 6, "A chance");
			sessionCanvas_.setColumn(2, 6, pct);
		}
		sessionCanvas_.setBlock(0, 3, !running_ ? "row: clock stops" : !sceneOnBar() ? "row: ON BAR off" : "row = TRANSITION");
		renderSceneHeldMood(n);  // (2026-11-05) wave 3: its key & tempo, columns 4-5
	}
	/// What the Stage has to say (a transition queued, cancelled, retargeted).
	void stageSaid() {
		if (stage_.saidCount != stageSaid_) {
			stageSaid_ = stage_.saidCount;
			sessionSay("%s", stage_.said);
		}
	}
	// --- (reanalyse 4, manques) ARRANGE (core/Arrange.hpp) ---------------------------------
	/// Record alone on the Session page (Delete + Record = erase).
	void arrangeButton() {
		int64_t bar = core::meter::barIndex(transport_.tick.load(std::memory_order_relaxed));
		if (deleteHeld_) {
			arrange_.clear();
			sessionSay("ARRANGE: erased   (Record = record a new one)");
		}
		else if (arrange_.state == core::Arrange::REC) {
			if (arrange_.finish(bar))
				sessionSay("ARRANGE: %d scenes, %d bars   Record = play it back", arrange_.count, static_cast<int>(arrange_.lengthBars));
			else
				sessionSay("ARRANGE: nothing recorded");
		}
		else if (arrange_.state == core::Arrange::PLAY) {
			arrange_.state = core::Arrange::OFF;
			sessionSay("ARRANGE: off (the scene plays on)   Record = again");
		}
		else if (appArranges())
			sessionSay("ARRANGE: the window's arrangement plays");
		else if (core::SongLink::get().songPlays(rackFrame_)) {
			// (v6, S5) a SENTIER song plays: the two took each other's scenes for
			// the hand's (SENTIER went HOLD, ARRANGE OFF, REC wrote the song).
			sessionSay("ARRANGE: SENTIER plays, HOLD it");
		}
		else if (arrange_.has()) {
			arrangeLaunch(arrange_.play(running_, bar), running_);
			sessionSay(running_ ? "ARRANGE: plays from the next bar   Record = off" : "ARRANGE: plays from Play   Record = off");
		}
		else {
			arrange_.record(running_, bar, chainRun_.playing());
			arrLandSeen_ = chainRun_.landings;
			sessionSay(running_ ? "ARRANGE: records from the next bar   Record = end"
			                    : "ARRANGE: records from Play   Record = end   Shift+Rec = WAV");
		}
	}
	/// The set asks rack scene `n`: on the bar line (the clock runs), or now.
	void arrangeLaunch(int n, bool onBar) {
		if (n < 0)
			return;
		fillSession();
		session_.launch(n, onBar);
		chainRun_.launched(n, transport_.tick.load(std::memory_order_relaxed), running_);
		rackScene_ = n;
		followScene(n);
	}
	// --- (v3 SENTIER) the song mode (core/SongLink.hpp) ------------------------------------
	uint32_t songSeen_ = 0, songWithdrawn_ = 0;  // (v10, pass 2) and what it took back
	core::SongAsk songAsk_;
	/// (v10 console, pass 2) SENTIER holds or stops: the scene it asked does not
	/// land (it landed all the same, the song on HOLD). Never a scene of the hand.
	void withdrawSong() {
		int scene = songAsk_.scene;
		bool transition = songAsk_.ownsTransition(stage_.conductor.active(), stage_.conductor.scene);
		bool waiting = songAsk_.ownsWaiting(chainRun_.waiting(), chainRun_.landings);
		songAsk_ = core::SongAsk();
		if (!transition && !waiting)
			return;
		fillSession();
		if (transition)
			stage_.cancel(session_);  // takes its scene back too when it was asked
		else
			session_.withdraw(scene);
		if (chainRun_.pending == scene)
			chainRun_.pending = -1;
		if (chainRun_.playing() >= 0) {
			rackScene_ = chainRun_.playing();
			followScene(rackScene_);
		}
		sessionSay("SENTIER: scene %s taken back", session::sceneTag(scene));
	}
	// --- (lot 1212 jointures, ANALYSE_1212 genres manque 1 / chaine M3) ---
	/// Scene `to` = scene `from` as role `role` (core/SceneRoles.hpp): a real
	/// copy, the machines the role leaves out say "nothing", named for the role.
	/// `batch`: SENTIER's GEN that asks it (its Undo takes the batch back), 0 = the hand's.
	void deriveScene(int from, int to, int role, bool bySong, int batch = 0) {
		if (!session::validScene(from) || !session::validScene(to) || from == to || role < 0 || role >= sceneroles::kRoles)
			return;
		fillSession();
		SongDerived* sd = nullptr;
		if (batch > 0) {  // (corrjeu) one entry of Session's Undo for the whole GEN
			sd = &songDerived_[songDerivedAt_];
			if (sd->batch != batch) {
				songDerivedAt_ = (songDerivedAt_ + 1) % kSongDerived;
				sd = &songDerived_[songDerivedAt_];
				sd->batch = batch;
				sd->mask = 0;
				session::sharedMap().save(sd->before);
				keepMap("scene %s derived", to);
			}
		}
		else
			keepMap("scene %s derived", to);
		const int out = session_.derive(from, to, role);
		char text[12];
		sceneroles::nameFor(role, session::sharedMap().names, session::kScenes, to, text, sizeof(text));
		session::sharedMap().setName(to, text);
		if (sd) {
			sd->mask |= 1u << to;
			std::snprintf(sd->names[to], sizeof(sd->names[to]), "%s", session::sharedMap().name(to));
		}
		if (out > 0 && session_.derivedLeft == 0)  // (corrjeu) FORET + RACINE: a BREAK leaves nobody
			sessionSay("%s%s = %s of %s: SILENT, no machine left", bySong ? "SENTIER: " : "", session::sceneTag(to), text, session::sceneTag(from));
		else
			sessionSay("%s%s = %s of %s, %d out", bySong ? "SENTIER: " : "", session::sceneTag(to), text, session::sceneTag(from), out);
		sayRefused(to);
	}
	/// (corrjeu) Machines whose copies were full (core::PatternLink): scene `n` plays their
	/// pattern of the scene copied.
	void sayRefused(int n) {
		if (session_.refused > 0)
			sessionSay("SCENE %s: %d not copied, linked", session::sceneTag(n), session_.refused);
	}
	/// (corrjeu) The scenes a GEN of SENTIER derived, as they were before it: its Undo puts
	/// them back here and asks each machine to empty the patterns it copied there.
	struct SongDerived {
		int batch = 0;
		uint32_t mask = 0;
		char names[session::kScenes][9] = {};
		session::SceneMapData before{};
	};
	static constexpr int kSongDerived = 4;
	SongDerived songDerived_[kSongDerived];
	int songDerivedAt_ = 0;
	void underiveScenes(int batch) {
		SongDerived* sd = nullptr;
		for (SongDerived& d : songDerived_)
			if (batch > 0 && d.batch == batch)
				sd = &d;
		if (!sd)
			return;
		fillSession();
		session::SceneMap& m = session::sharedMap();
		int n = 0;
		uint32_t back = 0;
		for (int k = 0; k < session::kScenes; k++)
			if (((sd->mask >> k) & 1u) && std::strcmp(m.name(k), sd->names[k]) == 0)  // renamed by the hand since: it stays
				back |= 1u << k;
		for (int k = 0; k < session::kScenes; k++) {
			if (!((back >> k) & 1u))
				continue;
			if (n++ == 0)
				keepMap("scene %s derived, back", k);
			m.resetScene(k);
			m.setName(k, sd->before.names[k]);
		}
		if (n > 0) {
			m.save(mapLive_);
			for (int k = 0; k < session::kScenes; k++)
				if ((back >> k) & 1u) {
					mapLive_.chain[k] = sd->before.chain[k];
					mapLive_.moods[k] = sd->before.moods[k];
					mapLive_.mutes[k] = sd->before.mutes[k];
					mapLive_.solos[k] = sd->before.solos[k];
					mapLive_.cuts[k] = sd->before.cuts[k];
					mapLive_.mutesHas = (mapLive_.mutesHas & ~(1u << k)) | (sd->before.mutesHas & (1u << k));
				}
			m.load(mapLive_);
			for (int s = 0; s < session::kMaxColumns; s++)
				for (int k = 0; k < session::kScenes; k++)
					if (((back >> k) & 1u) && sd->before.keys[s] >= 0 && sd->before.cells[s][k] != session::kSameRow)
						m.set(sd->before.keys[s], k, sd->before.cells[s][k]);
		}
		for (int i = 0; i < session_.count; i++)
			for (int k = 0; k < session::kScenes; k++) {
				core::PatternLink* l = session_.columns[i].link;
				if (((back >> k) & 1u) && l && !session_.columns[i].loops && session_.columns[i].paged() && l->copiesFrom.load(std::memory_order_relaxed) && l->holds(k))
					l->askClear(k);  // empty before the GEN (a machine the role left out is still)
			}
		sd->batch = 0;
		sessionSay("SENTIER: %d derived scene%s taken back", n, n == 1 ? "" : "s");
	}
	uint32_t deriveSeen_ = core::SongLink::get().derives.load(std::memory_order_relaxed);
	uint32_t songStyleSeen_ = core::rackgen::styleNow().songSerial.load(std::memory_order_relaxed);  // (corr genres, T43)
	uint8_t songVary_ = 0;
	bool songBassDry_ = false;  // (corr2 genres, N9) SENTIER's bass out dry (5 ms), not musical
	uint32_t songBass_ = 0;     // Core's channels SENTIER's section takes out (RACINE, SPORE)
	int songBassCountdown_ = 0;
	/// SENTIER's section (core/SongLink.hpp vary): the kick out of FORET, the
	/// bass machines out of Core's mix, the rack FILL; nothing once the song is gone.
	void processSongVary(core::SongLink& sl) {
		const uint8_t v = sl.songPlays(rackFrame_) || sl.varyHeld(rackFrame_) ? sl.vary.load(std::memory_order_relaxed) : 0;
		if (v != songVary_) {
			songVary_ = v;
			transition::shared().songFill.store((v & 4u) != 0, std::memory_order_relaxed);
			transition::shared().songMute.store(static_cast<uint8_t>(v & 1u), std::memory_order_relaxed);
			songBassCountdown_ = 0;
		}
		songBassDry_ = (songVary_ & 8u) != 0;  // (corr2 genres, N9 / U10) sentier::kVaryDry: a form that cuts
		if (!(songVary_ & 2u)) {
			songBass_ = 0;
			songCut_ = 0;
			return;
		}
		if (--songBassCountdown_ > 0)
			return;
		songBassCountdown_ = 4096;  // the channels looked at again ~12 times a second
		uint32_t m = 0;
		uint64_t cut = 0;
		const core::Registry& reg = core::Registry::get();
		for (int i = 0; i < kChannels; i++) {
			if (const uint8_t heard = chHeard_[i].load(std::memory_order_acquire)) {  // (voies) the bass alone, the others go on
				for (int k = 0; k < chorder::kShare; k++) {
					Instrument* src = heard >> k & 1 ? reg.resolve(chSeatRef_[i][k].load(std::memory_order_relaxed)) : nullptr;
					if (src && sceneroles::holdsBass(src->rackKind()))
						cut |= uint64_t(1) << (i * chorder::kShare + k);
				}
				continue;
			}
			Instrument* src = reg.resolve(static_cast<core::Registry::Ref>(chLink_[i].load(std::memory_order_relaxed) >> 1));
			if (src && sceneroles::holdsBass(src->rackKind()))  // (corrjeu) "Racine", "Spore"
				m |= 1u << i;
		}
		songBass_ = m;
		songCut_ = cut;
	}
	/// At every sample (primary Core): what SENTIER asks (a scene on the bar
	/// line, now, or a transition landing on its section's first bar), and back
	/// to it the scene that plays and the count of the landings.
	void processSong(int64_t tick) {
		core::SongLink& sl = core::SongLink::get();
		sl.publish(chainRun_.playing(), chainRun_.landings);
		processSongVary(sl);  // (lot 1212 jointures)
		processSongRec(sl);
		{
			int from = -1, to = -1, role = 0, batch = 0;
			while (sl.takeDerive(deriveSeen_, from, to, role, batch)) {
				if (role == core::SongLink::kUnderive)
					underiveScenes(batch);
				else
					deriveScene(from, to, role, true, batch);
			}
		}
		sl.publishArrange(arrange_.state == core::Arrange::PLAY || appArranges(), rackFrame_);  // (v10, pass 2)
		{  // (corr genres, G34 / T43) SENTIER's song of a style started: the style of the rack (its tempo is the song's)
			int g = core::rackgen::kOwn;
			if (core::rackgen::songStyleSince(songStyleSeen_, g) && g >= 0 && g < core::rackgen::kGenres && g != rackGenre_) {
				rackGenre_ = g;
				genreBar_.cancel();  // (corr2 genres) the song's genre wins over a pad waiting
				core::rackgen::styleChosen(g);  // its followers (SENTIER, ECORCE) too
				genreSwingGo(g);  // (corr2 genres, N6 / E17) its swing too, as the pad (unless turned by hand)
				sessionSay("SENTIER: RACK STYLE %s", core::rackgen::genreName(g));
			}
		}
		core::SongLink::Ask a;
		bool took = sl.take(a, songSeen_);
		if (sl.takeWithdraw(songSeen_, songWithdrawn_)) {  // (v10, pass 2) asked, then taken back
			withdrawSong();
			return;
		}
		if (!took || !session::validScene(a.scene))
			return;
		// The song's own transition, its section's scene changed since: another target, the rise goes on.
		const bool retarget = running_ && a.kind != transition::None && a.kind == stage_.conductor.kind
		                      && songAsk_.ownsTransition(stage_.conductor.active(), stage_.conductor.scene)
		                      && stage_.conductor.landing == core::meter::nextBar(tick) + core::meter::bars(a.bars - 1);
		songAsk_.asked(a.scene, chainRun_.landings);
		fillSession();
		if (retarget) {
			stage_.retarget(a.scene, session_);
			if (stage_.relaunched >= 0) {  // asked already: Core counts the new scene
				stage_.relaunched = -1;
				chainRun_.launched(a.scene, tick, true);
				rackScene_ = a.scene;
				followScene(a.scene);
			}
			sessionSay("SENTIER > SCENE %s, same bar", session::sceneTag(a.scene));
			return;
		}
		// A transition of before under way (the song's or the hand's): this ask replaces it.
		if (stage_.conductor.active())
			stage_.cancel(session_);
		char name[12];
		session::sharedMap().label(a.scene, name, sizeof(name));
		if (a.kind == transition::None || !running_) {
			arrangeLaunch(a.scene, running_ && !a.now);
			sessionSay("SENTIER > SCENE %s %s%s", session::sceneTag(a.scene), name, !running_ || a.now ? " now" : " on the next bar");
			return;
		}
		stage_.conductor.start(a.kind, a.scene, a.bars, false, a.curve, tick);
		sessionSay("SENTIER > %s to %s %s, %d bar%s", transition::kindName(a.kind), session::sceneTag(a.scene), name, a.bars, a.bars == 1 ? "" : "s");
	}
	/// At every sample (primary Core): the landings recorded or checked, the
	/// scenes of the set asked in the bar before theirs, the end when the clock stops.
	void processArrange(int64_t tick) {
		if (arrange_.state == core::Arrange::OFF)
			return;
		if (chainRun_.landings != arrLandSeen_) {
			arrLandSeen_ = chainRun_.landings;
			bool was = arrange_.state == core::Arrange::PLAY;
			int dropWas = arrange_.dropped;
			arrange_.landed(chainRun_.playing(), tick < 0 ? 0 : core::meter::barIndex(tick));
			if (was && arrange_.state == core::Arrange::OFF)
				sessionSay("ARRANGE: the hand took over   Record = play again");
			if (dropWas == 0 && arrange_.dropped > 0)  // (v10 console) said once
				sessionSay("ARRANGE full: 256 changes, the next ones not kept");
		}
		if (!running_) {
			if (arrRan_ && arrange_.state == core::Arrange::REC) {
				arrange_.finish(lastBarSeen_);
				sessionSay("ARRANGE: %d scenes, %d bars (Stop)   Record = play", arrange_.count, static_cast<int>(arrange_.lengthBars));
			}
			else if (arrRan_ && arrange_.state == core::Arrange::PLAY)
				arrangeLaunch(arrange_.rewind(), false);  // from its first scene at the next Play
			arrRan_ = false;
			return;
		}
		arrRan_ = true;
		if (tick >= 0)
			lastBarSeen_ = core::meter::barIndex(tick);
		if (tick >= 0 && core::meter::isBarLine(tick) && tick != arrBarTick_) {
			arrBarTick_ = tick;
			int n = arrange_.onBar(core::meter::barIndex(tick));
			if (n == -2)
				sessionSay("ARRANGE: the end   (the scene plays on)");
			else if (n >= 0)
				arrangeLaunch(n, true);
		}
	}
	int64_t lastBarSeen_ = 0, arrBarTick_ = -1;

	/// At every sample: the transition tick by tick, the hold of a scene button,
	/// and what the instruments read (core/Transition.hpp).
	void processTransitions() {
		int64_t tick = transport_.tick.load(std::memory_order_relaxed);
		if (isPrimary())
			processArrange(tick);  // (reanalyse 4, manques) ARRANGE
		if (isPrimary())
			processSong(tick);  // (v3 SENTIER) the song mode
		if (!running_) {
			if (stage_.conductor.active())
				stage_.stop();
			stageTick_ = -1;
			chainToQueue_ = -1;
			chainRun_.onTick(tick, false, session::sharedMap());
			if (isPrimary())
				transport_.sceneEnd.store(-1, std::memory_order_relaxed);
			if (isPrimary() && (pendingMix_.any() || cutAsk_ || keys_.pending))
				landBar();  // the clock stopped: what waited for the bar lands now
		}
		else if (tick != stageTick_) {
			const int64_t tickBefore = stageTick_;
			stageTick_ = tick;
			if (stage_.conductor.active())
				fillSession();
			transition::Conductor::Step st = stage_.onTick(tick, session_);
			if (st.ask >= 0) {  // a transition asks its scene for the next bar
				chainRun_.launched(st.ask, tick, true);
				rackScene_ = st.ask;
				followScene(st.ask);  // (2026-11-05) wave 4: the page follows
			}
			// (2026-11-05) The mutes and the key asked for the bar line.
			// (2026-11-20, volume2) The mutes on their line of MUTE QUANT (the bar,
			// a beat, two bars), the key on the bar.
			if (isPrimary() && (pendingMix_.any() || cutAsk_)
			    && volume::crossed(muteQuant_, tickBefore - meterOrigin(), tick - meterOrigin(), core::meter::ticksPerBar(), core::kPPQN))
				landMutes();
			if (pendingSay_[0]) {  // (corr console, D1) "MUTE ON BAR: RACINE" stays until it lands
				if (!pendingMix_.any() && !cutAsk_)
					pendingSay_[0] = 0;
				else if (std::strcmp(notice_, pendingSay_) == 0)
					noticeUntil_ = now_ + kNoticeSeconds;
			}
			if (core::meter::isBarLine(tick) && isPrimary())
				landKey();
			// (2026-11-04) The chain of the rack's scenes: the next one asked in
			// the last bar of the last pass, on the bar line.
			if (isPrimary()) {
				// (v3 SENTIER) While a song plays, the chains of the rack wait: the song decides.
				static const session::SceneMap kNoChains{};
				const bool songLives = core::SongLink::get().songPlays(rackFrame_);
				bool song = songLives || appArranges();
				// (lot 0812F, scenes, ANALYSE_0712 g_core_session B4) A transition under
				// way: the chains wait too (the build-up keeps the scene it left until
				// the drop; the countdown says true).
				bool rising = stage_.conductor.active();
				const session::SceneMap& chains = song || rising ? kNoChains : session::sharedMap();
				// On the bar line some instruments have yet to consume this tick.
				// Arm the next bar only once everybody has passed this one.
				if (chainToQueue_ >= 0) {
					if (!song && !rising && chainRun_.waiting() == chainToQueue_) {
						fillSession();
						session_.launch(chainToQueue_, true);
					}
					chainToQueue_ = -1;
				}
				int n = chainRun_.onTick(tick, true, chains);
				if (songLives && !rising)  // SENTIER says it on each bar line, before or after Core
					transport_.sceneEnd.store(core::SongLink::get().sectionEnd.load(std::memory_order_relaxed), std::memory_order_relaxed);
				else if (core::meter::isBarLine(tick)) {  // (corrjeu) LAST: where the chain leaves this scene
					int bar = 0, total = 0;
					const int from = chainRun_.playing(), to = chains.next(from);
					int64_t end = -1;
					if (rising)  // a transition: the tick it lands on
						end = stage_.conductor.scene != from ? stage_.conductor.landing : -1;
					else if (n >= 0)
						end = core::meter::nextBar(tick);
					else if (chainRun_.waiting() < 0 && to >= 0 && to != from && chainRun_.position(tick, chains, bar, total))
						end = core::meter::barStart(tick) + core::meter::bars(total - bar + 1);
					transport_.sceneEnd.store(end, std::memory_order_relaxed);
				}
				if (n >= 0) {
					chainToQueue_ = n;
					rackScene_ = n;
					sessionSay("CHAIN > SCENE %s on the next bar", session::sceneTag(n));
					followScene(n);  // (2026-11-05) wave 4: the page follows the chain
				}
			}
		}
		processSceneMoods(tick);  // (2026-11-05) wave 3: a scene's key & tempo when it lands, the ramp
		stage_.menu.advance(now_, running_ && sceneOnBar());
		// The page closed under the hand (Session held, then let go first).
		if (stage_.menu.held() && pages_.page != Overlay::Session) {
			fillSession();
			stage_.finish(session_, tick);
			stageSaid();
		}
		transition::Link& link = transition::shared();
		link.plan.store(stage_.conductor.plan(tick), std::memory_order_release);
		link.energy.store(stage_.conductor.energy(tick), std::memory_order_relaxed);
	}

	// --- the Device button ----------------------------------------------------------
	/// The page the machine is on. Its own page is published at its redraw; a
	/// page just asked for is remembered here until the machine has taken the
	/// ask and published what it shows (then the machine's own page is read
	/// again: a tab it changed itself, Add Effect, Note or Clip that closed the
	/// pages, all show on the Device button).
	int devicePageOf(Instrument* machine) {
		core::Registry::Ref ref = core::Registry::get().refOf(machine);
		bool taken = machine->devicePageTaken.load(std::memory_order_acquire) == machine->devicePageAsk.load(std::memory_order_relaxed);
		if (ref != devRef_ || taken) {
			devRef_ = ref;
			devPage_ = machine->devicePage.load(std::memory_order_relaxed);
		}
		return devPage_;
	}
	void askDevicePage(Instrument* machine, int page) {
		devRef_ = core::Registry::get().refOf(machine);
		devPage_ = page;
		machine->askDevicePage(page);
	}
	/// Device: the next page of the machine's own controls, then the Knobs next
	/// door, then the first page again. `back`: Shift + Device.
	void deviceButton(bool back) {
		if (pages_.page != Overlay::None || !focused_)
			return;
		Instrument* machine = twinFocused() ? focused_ : rowFocus();  // (2026-11-05) wave 3: a twin pages itself
		// A machine with the eight tabs (core/Tabs.hpp) decides itself: the next
		// sub-page of the tab shown, or the tab shown last.
		if (machine->deviceTabbed.load(std::memory_order_relaxed)) {
			machine->askDevicePage(back ? Instrument::kDeviceBack : Instrument::kDeviceNext);
			if (focused_ != machine)
				setFocus(machine);
			return;
		}
		Instrument* guest = guestOf(machine);
		int pages = machine->devicePages.load(std::memory_order_relaxed);
		if (core::devicePlaces(pages, guest != nullptr) <= 1) {
			say("%s: one page of controls (no Knobs next to it)", machine->pushName());
			return;
		}
		core::DevicePlace now;
		now.guest = host_ != nullptr && !twinFocused();
		now.page = devicePageOf(machine);
		core::DevicePlace next = core::deviceStep(now, pages, guest != nullptr, back);
		askDevicePage(machine, next.page);
		if (next.guest) {
			if (focused_ != guest)
				setFocus(guest, machine);
			say("%s DEVICE %d/%d: the Knobs next to it  (Device or Note = back)", machine->pushName(), pages + 1, pages + 1);
		}
		else if (focused_ != machine)
			setFocus(machine);
	}
	/// Note with no page up: the machine, on its first page of controls.
	void deviceHome() {
		if (!focused_)
			return;
		Instrument* machine = rowFocus();
		if (devicePageOf(machine) != 0)
			askDevicePage(machine, 0);
		if (focused_ != machine)
			setFocus(machine);
	}
	/// How the Device button is lit: dark when the machine has one page only.
	Led deviceLed() {
		if (!focused_)
			return Led::Off;
		bool twin = twinFocused();  // (2026-11-05) wave 3: a twin pages itself
		Instrument* machine = twin ? focused_ : rowFocus();
		int places = core::devicePlaces(machine->devicePages.load(std::memory_order_relaxed), guestOf(machine) != nullptr);
		if (places <= 1)
			return Led::Off;
		return (host_ && !twin) || devicePageOf(machine) > 0 ? Led::Full : Led::Dim;
	}

	// --- fader wall overlay -----------------------------------------------------
	/// The banks of the wall: the console's when there is one, then Core's own
	/// eight channels (core/Wall.hpp).
	wall::Banks wallBanks() const {
		wall::Banks b;
		// (2026-11-19, MIX) Only with the MindMeld option on (off by default).
		b.console = wall::consoleBanksShown(console_.enabled.load(std::memory_order_relaxed), console_.bound(), console_.banks());
		bool src[kChannels];
		for (int i = 0; i < kChannels; i++)
			src[i] = chHasSource_[i].load(std::memory_order_relaxed);
		b.core = volume::secondBank(src) ? 2 : 1;  // (2026-11-20, volume2) 9-16 with a ninth machine
		return b;
	}
	bool coreWall() const { return wallBanks().isCore(console_.bank); }
	/// (2026-11-19, MIX) A MindMeld on the wall: its option on and one bound.
	bool mindMeld() const { return wallBanks().console > 0; }

	void wallEvent(const PushEvent& e) {
		if (refView_.load()) {  // (lot 1212 jointures) the REF view: a pad = A / B
			if (e.type == PushEvent::Type::PadDown)
				refSetB(!refB_.load());
			return;
		}
		if (!coreWall()) {
			consoleEvent(e);
			return;
		}
		const int base = coreBase();
		if (coreModHeld_ && (e.type == PushEvent::Type::PadDown || e.type == PushEvent::Type::PadUp)) {  // (corr2 flux F4) the source
			if (e.type == PushEvent::Type::PadDown && e.row == core::kModPadRow) {
				coreModSrc_ = e.col == core::kGestureRackLfoCol ? static_cast<int>(core::MSRC_RACK_LFO)
				            : e.col == core::kGestureKickCol    ? static_cast<int>(core::MSRC_KICK)
				                                                : coreMod_->in.padSource(e.col);
				coreModUsed_ = true;
				say("MOD: %s > turn a return, a send, a bus setting", core::kModSourceNamesEvery[coreModSrc_]);
			}
			else if (e.type == PushEvent::Type::PadDown && e.row == core::kModPadRow - 1 && e.col < core::kAmpFollowers) {  // (lot1512 sounddesign) AMP 1-4
				coreModSrc_ = core::MSRC_AMP1 + e.col;
				coreModUsed_ = true;
				say("MOD: %s > turn a return, a send, a bus setting", core::kModSourceNamesEvery[coreModSrc_]);
			}
			return;
		}
		if (voiceHeld_ && (e.type == PushEvent::Type::PadDown || e.type == PushEvent::Type::PadUp)) {  // (lot 1212 jointures)
			int ch = base + e.col;
			if (shift_) {  // (lot1512 effets) Repeat + Shift + a pad: LIVE FX (row from the bottom)
				if (e.type == PushEvent::Type::PadDown && chHasSource_[ch].load(std::memory_order_relaxed))
					liveFxAsk(ch, e.row);
				return;
			}
			if (e.type == PushEvent::Type::PadUp)
				voiceFx_.release(ch);
			else if (voicefx::modeOfRow(e.row) != voicefx::M_OFF && chHasSource_[ch].load(std::memory_order_relaxed))
				voiceFx_.press(ch, voicefx::modeOfRow(e.row));
			return;
		}
		switch (e.type) {
			case PushEvent::Type::PadDown: {
				int ch = base + e.col;
				if (inView_)
					break;  // (lot 0812H entree) the INPUT view: the pads show, they do not set
				// (2026-11-05) Mute / Solo held + a pad, as before: the clock running,
				// on MUTE QUANT's line (again = taken back); Shift = now.
				if (muteHeld_ || soloHeld_) {
					coreMuteGesture(ch, !muteHeld_, shift_);
					break;
				}
				mixSel_ = ch;
				if (groupPage()) {  // (corr console, A16) GROUP: rows 1-3 = the channel in A / B / C, the others select
					if (e.row < core::group::kGroups)
						groupPad(ch, e.row);
					break;
				}
				if (volPage_ == volume::P_PAN) {
					float pan = params[panP(ch)].getValue();
					if (!volume::panLit(pan, e.row)) {  // the lit pad only selects
						keepMix("ch %d pan", ch + 1);
						handParam(panP(ch), volume::kPanRow[e.row], mixPress());
					}
					break;
				}
				if (int first = volume::sendsFirstBus(volPage_); first >= 0) {
					int which, step;
					volume::sendPad(e.row, which, step);
					int b = first + which;
					float v = params[sendP(b, ch)].getValue();
					float was = v;
					if (volume::sendTap(v, step)) {
						keepMix("ch %d send %c", ch + 1, 'A' + b);
						handParam(sendP(b, ch), v, mixPress());
						say("ch %d %s  SEND %c %d%%%s", ch + 1, chName(ch), 'A' + b, static_cast<int>(std::lround(v * 100.f)),
						    v == 0.f && was > 0.f ? "   (the top lit pad again = off)" : "");
					}
					break;
				}
				// VOLUME: the pad that already shows the level only selects the column
				// (a level set between two pads with the encoder does not jump).
				if (!wall::tapSelectsOnly(e.row, wall::coreLitRow(params[levelP(ch)].getValue()))) {
					keepMix("ch %d level", ch + 1);
					handParam(levelP(ch), (e.row + 1) / 8.f, mixPress());
					if (!shift_)  // (2026-11-05) GLIDE: the level fades there (Shift = now)
						armGlide(ch);
				}
				if (e.row == kPadRows - 1)
					boost_[ch] = e.value / 127.f;
				break;
			}
			case PushEvent::Type::SceneButton:
				// A scene of the whole rack, as on the Session page; a machine's button
				// held: that machine's scene.
				if (wallSceneMap(e))
					break;
				if (e.down && !liveScene(e.index))
					launchScene(e.index);
				break;
			case PushEvent::Type::PadPressure:
				if (e.row == kPadRows - 1 && volPage_ == volume::P_VOLUME && !inView_)
					boost_[base + e.col] = e.value / 127.f;
				break;
			case PushEvent::Type::ChannelPressure:
				for (int c = 0; c < volume::kBank && volPage_ == volume::P_VOLUME && !inView_; c++)
					if (padHeld_[(kPadRows - 1) * kPadCols + c])
						boost_[base + c] = e.value / 127.f;
				break;
			case PushEvent::Type::LowerButton:
				if (!e.down)
					break;
				// (2026-11-20, volume2) Device in Volume: the row = its eight tabs.
				if (dev_.open) {
					dev_.press(e.index);
					break;
				}
				// The faders: the row = MUTE of each column, Shift + it = SOLO; Mute
				// (Solo) held + Shift + it = now. (corr2 console, A2) Mute held +
				// Shift + it = the DRY cut (Solo held + Shift + it = the solo now).
				coreMuteGesture(base + e.index, soloHeld_ || (shift_ && !muteHeld_), (muteHeld_ || soloHeld_) && shift_);
				break;
			default:
				break;
		}
	}
	/// (2026-11-20, volume2) The first channel of the bank shown (0 or 8).
	int coreBase() const {
		wall::Banks bk = wallBanks();
		return bk.coreFirst(bk.clamp(console_.bank));
	}
	/// Mute (solo) of Core's channel `ch`: on MUTE QUANT's line while the clock
	/// runs (the button blinks; again = taken back), `now` = at once.
	/// (corr2 console, A2, U1-U3) The Push: `now` with a mute = Shift = the DRY
	/// cut; a second press while the mute waits = taken back, at any speed. The
	/// XL (`xl`, no Shift): `now` = Record Arm held (the musical mute at once);
	/// its button twice within 300 ms = the dry cut, only when nothing waits.
	void coreMuteGesture(int ch, bool solo, bool now, bool xl = false) {
		if (ch < 0 || ch >= kChannels)
			return;
		int param = solo ? soloP(ch) : muteP(ch);
		bool on = params[param].getValue() < 0.5f;
		int idx = livecore::coreIndex(ch);
		char who[24];
		chWho(ch, who, sizeof(who));
		const bool waits = running_ && !now && muteQuant_ != volume::Q_FREE;
		const core::mutehold::Press pr =
		    core::mutehold::pressOf(!solo && now && !xl, xl && !solo, waits, mutePressAt_[idx], now_);
		if (pr == core::mutehold::P_DRY) {
			keepMix("ch %d mute", ch + 1);
			dryCut(idx, who, xlChannelMachine(ch), !xl);
			return;
		}
		const char* kind = solo || !on ? "" : muteWord(muteKindOf(xlChannelMachine(ch)));
		if (pr == core::mutehold::P_ASK) {
			bool asked = pendingMix_.ask(idx, solo, on);
			if (asked)
				say("%s %s %s %s on %s  again=no, %s", who, solo ? "SOLO" : "MUTE", on ? "ON" : "off", kind, quantWord(),
				    xl ? "RecArm=now" : solo ? "Shift=now" : "Shift=dry");
			else
				say("%s %s: taken back", who, solo ? "SOLO" : "MUTE");
			return;
		}
		keepMix("ch %d %s", ch + 1, solo ? "solo" : "mute");
		if (pendingMix_.waiting(idx, solo))
			pendingMix_.ask(idx, solo, on);
		setMix(idx, solo, on);
		say("%s %s %s %s", who, solo ? "SOLO" : "MUTE", on ? "ON" : "off", kind);
	}
	/// Left / Right on Volume: its pages; in Device the machine before / after
	/// (EQ, COMP, DUCK, SENDS) or the bus (BUSES).
	void volumeArrow(int dir) {
		if (refView_.load())
			return;  // (lot 1212 jointures) the REF view has one page
		if (inView_) {  // (lot 0812H entree)
			inputViewArrow(dir);
			return;
		}
		if (!dev_.open) {
			volPage_ = volume::pageStep(volPage_, dir);
			return;
		}
		if (dev_.busStep(dir))
			return;
		if (groupPage() || (dev_.insert && grpIns_ >= 0)) {  // (corr console, A16) the group before / after
			int &k = dev_.insert ? grpIns_ : grpShown_, was = k;
			k = math::clamp(k + dir, 0, core::group::kGroups - 1);
			if (dev_.insert)
				grpShown_ = k;
			if (k == was)
				say("no group that way");
			return;
		}
		if (dev_.insert || volume::machineTab(dev_.tab)) {
			for (int k = 1; k < kChannels; k++) {
				int c = mixSel_ + dir * k;
				if (c < 0 || c >= kChannels)
					break;
				if (chHasSource_[c].load(std::memory_order_relaxed)) {
					mixSel_ = c;
					wall::Banks bk = wallBanks();
					if (bk.core > 1)
						console_.bank = bk.console + (c >= volume::kBank ? 1 : 0);  // the bank follows
					return;
				}
			}
			say("no machine that way");
		}
	}

	// --- the MindMeld console on the wall ----------------------------------------
	void consoleEvent(const PushEvent& e) {
		console::MindMeldConsole& c = console_;
		switch (e.type) {
			case PushEvent::Type::PadDown: {
				int col = e.col;
				int t = c.columnTrack(col);
				if (muteHeld_ || soloHeld_) {
					if (t >= 0 && running_ && !shift_) {  // (2026-11-05) on the next bar, Shift = now
						bool solo = !muteHeld_;
						bool asked = pendingMix_.ask(livecore::consoleIndex(t), solo, !c.isOn(solo ? c.solo[t] : c.mute[t]));
						say(asked ? "track %d %s on the next bar  again=no, Shift=%s" : "track %d %s: taken back", t + 1, solo ? "SOLO" : "MUTE",
						    solo ? "now" : "dry");  // (corr2 console, A2) a console track has no musical hold: Shift = at once
					}
					else if (t >= 0)
						c.toggle(muteHeld_ ? c.mute[t] : c.solo[t]);
					else if (c.bank == c.banks() - 1 && col >= 4 && muteHeld_)
						c.toggle(c.retMute[col - 4]);
					break;
				}
				if (const ParamHandle* h = c.columnLevel(col)) {
					// The pad that already shows the level only selects the track.
					bool only = c.quantity(*h) && wall::tapSelectsOnly(e.row, c.levelRow(*h));
					if (!only)
						c.setScaled(*h, c.rowLevel(*h, e.row));
				}
				if (t >= 0)
					c.sel = t;
				break;
			}
			case PushEvent::Type::LowerButton:
				if (e.down) {
					int t = c.columnTrack(e.index);
					if (t >= 0)
						c.sel = t;
				}
				break;
			case PushEvent::Type::SceneButton:
				if (wallSceneMap(e))
					break;
				if (e.down && !liveScene(e.index))
					launchScene(e.index);  // the banks are on the Left / Right arrows
				break;
			default:
				break;
		}
	}

	// --- the LIVE pages of the machines on the console (core/Live.hpp) ---------
	/// The machine whose button is held, when it has a LIVE page.
	Instrument* liveHeldInst() const {
		int s = live_.held;
		Instrument* inst = s >= 0 && s < core::kSlots ? slots_[s] : nullptr;
		return inst && core::Registry::get().contains(inst) && inst->liveHas() ? inst : nullptr;
	}
	/// The machine heard on Core's channel `ch`, when it has a LIVE page.
	Instrument* liveChannelInst(int ch) const {
		uint32_t ref = static_cast<uint32_t>(chLink_[ch].load(std::memory_order_relaxed) >> 1);
		Instrument* inst = ref ? core::Registry::get().resolve(ref) : nullptr;
		return inst && inst->liveHas() ? inst : nullptr;
	}
	/// An encoder of the wall with a LIVE page up: the machine turns it (its
	/// Undo, its law; Shift = fine). True = taken.
	bool wallLiveEncoder(int idx, int delta) {
		if (idx < 0 || idx >= core::kLiveSlots)
			return false;
		int base = consoleDeck_.page > 0 ? core::kLiveSlots : 0;  // page 2: LIVE 9-16 (2026-11-03)
		switch (live_.encoders()) {
			case core::LiveConsole::HELD:
				if (Instrument* inst = liveHeldInst()) {
					inst->askLiveTurn(base + idx, delta, shift_);
					tellOrages(core::DeckBind::of(inst->id, base + idx), delta);
					return true;
				}
				return false;
			case core::LiveConsole::OVERVIEW:
				if (!coreWall())
					return false;
				if (Instrument* inst = liveChannelInst(coreBase() + idx)) {
					inst->askLiveTurn(base, delta, shift_);
					tellOrages(core::DeckBind::of(inst->id, base), delta);
				}
				return true;
			default: return false;
		}
	}
	/// A scene button with a machine's button held: its scene, on its own
	/// next bar (as the Session page asks it). True = taken.
	/// (corrjeu, 24/12) Volume: Delete, Duplicate or Select held + a scene button do what
	/// they do on Session (emptied, copied, as stored), said on line 4; before, the scene
	/// was launched. A machine's button held: its own scenes, as before.
	bool wallSceneMap(const PushEvent& e) {
		if (e.type != PushEvent::Type::SceneButton || (live_.scenes() && liveHeldInst())
		    || (!deleteHeld_ && !duplicateHeld_ && !selectHeld_))
			return false;
		if (!e.down)
			return true;
		fillSession();
		saidOnWall_ = true;
		if (deleteHeld_ || duplicateHeld_)
			sceneMapButton(e);
		else
			reloadRackScene(session_.sceneOf(e.index));
		saidOnWall_ = false;
		return true;
	}
	bool saidOnWall_ = false;  // sessionSay() speaks on line 4: the Session page is not up
	bool liveScene(int n) {
		Instrument* inst = live_.scenes() ? liveHeldInst() : nullptr;
		if (!inst)
			return false;
		if (n >= inst->patterns.count.load(std::memory_order_relaxed))
			say("%s: no scene %d", inst->pushName(), n + 1);
		else {
			inst->patterns.ask(n);
			say("%s: scene %d on its next bar", inst->pushName(), n + 1);
		}
		return true;
	}
	/// Over the wall: the LIVE page of the machine held (lines 1-3, the scene
	/// buttons its scenes), or LIVE 2/2 (lines 2-3: LIVE 1 of each channel).
	void renderWallLive() {
		char buf[24];
		int base = consoleDeck_.page > 0 ? core::kLiveSlots : 0;  // page 2: LIVE 9-16
		if (Instrument* inst = live_.scenes() ? liveHeldInst() : nullptr) {
			const core::LiveShown::Page& p = inst->liveShown.read();
			std::snprintf(buf, sizeof(buf), "LIVE %s%s", inst->pushName(), base ? " P2" : "");
			surface_.setBlock(0, 0, buf);
			surface_.setBlock(0, 1, "scenes = its own");
			surface_.setBlock(0, 2, base ? "Shift+Left = 1-8" : "");
			surface_.setBlock(0, 3, "let go = console");
			for (int i = 0; i < core::kLiveSlots; i++) {
				surface_.setColumn(1, i, p.name[base + i]);
				surface_.setColumn(2, i, p.value[base + i]);
			}
			int n = inst->patterns.count.load(std::memory_order_relaxed);
			int now = inst->patterns.current.load(std::memory_order_relaxed);
			int next = inst->patterns.queued.load(std::memory_order_relaxed);
			uint32_t used = inst->patterns.used.load(std::memory_order_relaxed);
			for (int i = 0; i < kSceneButtons; i++) {
				if (i >= n)
					surface_.setScene(i, ButtonColor::Off, Led::Off);
				else if (i == next)
					surface_.setScene(i, ButtonColor::Amber, Led::Full);
				else if (i == now)
					surface_.setScene(i, ButtonColor::Green, Led::Full);
				else
					surface_.setScene(i, ButtonColor::Yellow, (used >> i) & 1u ? Led::Full : Led::Dim);
			}
			return;
		}
		if (live_.encoders() == core::LiveConsole::OVERVIEW && coreWall()) {
			// (corr2 surface, S12 / G21) its true title (it is MIX 2/3: "MIX > LIVE 2/2" was left from
			// MIX 1/2), and a page with no machine says so instead of staying empty
			surface_.setBlock(0, 0, "MIX 2/3 LIVE");
			if (base)
				surface_.setBlock(0, 1, "LIVE 9 of each");
			int shown = 0;
			for (int c = 0; c < volume::kBank; c++) {
				Instrument* inst = liveChannelInst(coreBase() + c);
				const core::LiveShown::Page* p = inst ? &inst->liveShown.read() : nullptr;
				surface_.setColumn(1, c, p ? p->name[base] : "");
				surface_.setColumn(2, c, p ? p->value[base] : "");
				shown += p ? 1 : 0;
			}
			if (!shown) {
				surface_.setBlock(1, 0, "no machine with a");  // a block each: no word on a slot
				surface_.setBlock(1, 1, "LIVE page on");
				surface_.setBlock(1, 2, "these channels");
				surface_.setBlock(2, 0, "a machine on its");
				surface_.setBlock(2, 1, "channel: its");
				surface_.setBlock(2, 2, "LIVE 1 here");
			}
		}
	}

	// --- the finger keeps its knob (core/PlayDeck.hpp) ----------------------------
	// The Session page: its eight encoders play the machine chosen (the one
	// focused, chosen by its button of the upper row without leaving the page:
	// its LIVE page) or, in the rack view (Device), LIVE 1 of the machine on
	// each pad column. The console: the machine whose button is held. On both a
	// finger keeps what it touched until it leaves, Shift + a tap pins it.
	/// A machine of the rack with a LIVE page, by its module id (nullptr: not here).
	Instrument* deckInst(int64_t id) const {
		Instrument* found = nullptr;
		if (id >= 0)
			core::Registry::get().forEach([&](Instrument* inst) {
				if (!found && inst->id == id && inst->liveHas())
					found = inst;
			});
		return found;
	}
	static int64_t liveId(const Instrument* inst) { return inst && inst->liveHas() ? inst->id : -1; }
	/// (2026-11-05) The machine a bind plays: one of its LIVE encoders (it has
	/// a LIVE page), or its level (VOLUMES: any machine of the rack).
	Instrument* bindInst(const core::DeckBind& b) const {
		return !b.on() ? nullptr : b.isVolume() ? byId(b.id) : deckInst(b.id);
	}
	/// The pins whose machine is not in the rack: they sleep.
	uint8_t deckAsleep(const core::Deck& d) const {
		uint8_t m = 0;
		for (int n = 0; n < core::kDeckEncoders; n++)
			if (d.pinned(n) && !bindInst(d.pins.pin[n]))
				m = static_cast<uint8_t>(m | core::Deck::bit(n));
		return m;
	}
	/// (2026-11-05) VOLUMES: a turn on a machine's level, on the channel that
	/// carries it (Core's: in the console's Undo; a console track: its fader).
	void volumeTurn(Instrument* inst, int delta) {
		wall::Route r = routeOf(inst);
		float step = (shift_ ? 0.002f : 0.01f) * delta;
		if (r.kind == wall::Route::Core) {
			if (clairiere::Mix* s = undo_.keepGesture(1000 + r.channel, "ch %d level", r.channel + 1))
				readMix(*s);
			nudge(levelP(r.channel), step);
			ramp_[r.channel].unglide();
		}
		else if (r.kind == wall::Route::Console)
			console::MindMeldConsole::nudge(console_.fader[r.channel], step);
		else
			say("%s: no mixer channel (its output goes elsewhere)", inst->pushName());
	}
	/// Its level in words ("-3.1dB", "-inf", "no ch").
	void volumeText(Instrument* inst, char* out, size_t size) {
		wall::Route r = routeOf(inst);
		if (r.kind == wall::Route::Core) {
			float g = faderGain(params[levelP(r.channel)].getValue());
			if (g <= 0.0001f)
				std::snprintf(out, size, "-inf");
			else
				std::snprintf(out, size, "%+.1fdB", 20.f * std::log10(g));
		}
		else if (r.kind == wall::Route::Console)
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(console::MindMeldConsole::scaledOf(console_.fader[r.channel]) * 100.f)));
		else
			std::snprintf(out, size, "no ch");
	}
	/// The two lines over an encoder that plays `b` of `inst`.
	void bindColumn(Instrument* inst, const core::DeckBind& b, bool foreign, bool pinned, char name[16], char value[16]) {
		char up[24];  // (corr2 surface, S18 / H3) the machines in capitals on Session too ("Racine Canopee")
		core::words::upperName(inst->pushName(), up, sizeof(up));
		if (b.isVolume()) {
			char v[16];
			volumeText(inst, v, sizeof(v));
			core::deckColumn(nullptr, false, pinned, up, v, name, value);
			return;
		}
		const core::LiveShown::Page& p = inst->liveShown.read();
		core::deckColumn(up, foreign, pinned, p.name[b.slot], p.value[b.slot], name, value);
	}
	/// A turn sent through a deck to what it plays.
	void bindTurn(const core::DeckBind& b, int delta) {
		Instrument* inst = bindInst(b);
		if (!inst)
			return;
		if (b.isVolume()) {
			volumeTurn(inst, delta);
			return;
		}
		inst->askLiveTurn(b.slot, delta, shift_);
		tellOrages(b, delta);  // a slot of ORAGE recording writes it (2026-11-03)
	}
	/// The Session page's rack view on page 2: VOLUMES (2026-11-05).
	bool sessionVolumes() const { return sessionChosen() < 0 && sessionDeck_.page > 0; }
	/// The machine the Session page plays (-1: the rack view).
	int64_t sessionChosen() const { return deckRack_ ? -1 : liveId(rowFocus()); }
	/// What the free encoders of the Session page play now.
	void sessionFollow() {
		fillSession();
		int64_t cols[core::kDeckEncoders];
		bool volumes = sessionVolumes();
		for (int c = 0; c < core::kDeckEncoders; c++) {
			int i = session_.at(c);
			// VOLUMES: every machine of a column (its patterns' column, not its loops').
			cols[c] = i < 0 || !sessionOwner_[i] ? -1 : volumes ? (session_.columns[i].loops ? -1 : sessionOwner_[i]->id) : liveId(sessionOwner_[i]);
		}
		core::DeckBind page[core::kDeckEncoders];
		if (volumes)
			core::volumeBinds(cols, page);
		else
			core::sessionBinds(sessionChosen(), deckRack_, cols, page, sessionDeck_.page);
		sessionDeck_.follow(page);
	}
	/// What the free encoders of the console play now (nothing = its own).
	void consoleFollow() {
		bool overview = live_.encoders() == core::LiveConsole::OVERVIEW && coreWall();
		int64_t ch[core::kDeckEncoders];
		for (int c = 0; c < core::kDeckEncoders; c++)
			ch[c] = overview && c < kChannels ? liveId(liveChannelInst(c)) : -1;
		int mode = live_.encoders() == core::LiveConsole::HELD ? 1 : overview ? 2 : 0;
		core::DeckBind page[core::kDeckEncoders];
		core::consoleBinds(mode, liveId(liveHeldInst()), ch, page, consoleDeck_.page);
		consoleDeck_.follow(page);
	}
	/// A finger on an encoder (the page shown) or off it (whichever page it came on).
	void deckTouchEvent(int n, bool down) {
		if (down) {
			if (pages_.page == Overlay::Session) {
				sessionFollow();
				sessionDeck_.touch(n, true, shift_, deckAsleep(sessionDeck_), now_);
				deckShowUntil_ = now_ + kNoticeSeconds;
				deckDefault(sessionDeck_, n);
			}
			else if (pages_.page == Overlay::FaderWall) {
				consoleFollow();
				consoleDeck_.touch(n, true, shift_, deckAsleep(consoleDeck_), now_);
			}
			return;
		}
		// The finger leaves: since 2026-11-03 it never pins (deckHolds() does).
		sessionDeck_.touch(n, false, shift_);
		consoleDeck_.touch(n, false, shift_);
		orageDeck_.touch(n, false, shift_);
	}
	/// At each frame (2026-11-03): Shift + a finger held half a second on an
	/// encoder, unturned, pins it (or frees it), on the deck it came on.
	void deckHolds() {
		deckHold(sessionDeck_, sessionOrder_, mapUndo_.serial, true);
		deckHold(consoleDeck_, consoleOrder_, undo_.serial, false);
		deckHold(orageDeck_, orageOrder_, orageSerial(), false, true);
	}
	/// `quiet`: Shift + a hold on an encoder that plays nothing says nothing
	/// (ORAGE's page: that encoder is ORAGE's own, Shift + a touch is its fine).
	void deckHold(core::Deck& d, core::UndoOrder& order, unsigned serial0, bool session, bool quiet = false) {
		if (!d.touched && !d.shiftTap)
			return;
		order.sync(serial0);
		int n = -1;
		core::Deck::Tap t = d.hold(now_, shift_, n);
		if (t == core::Deck::NONE || n < 0 || (quiet && t == core::Deck::EMPTY))
			return;
		if (t != core::Deck::EMPTY)
			order.kept(1);
		core::DeckBind b = d.held[n];
		char what[40] = "";
		if (Instrument* inst = bindInst(b))
			std::snprintf(what, sizeof(what), "%s %s", inst->pushName(), b.isVolume() ? "Volume" : inst->liveShown.read().name[b.slot]);
		char msg[80];
		if (t == core::Deck::PINNED)
			std::snprintf(msg, sizeof(msg), "ENCODER %d PINNED: %s", n + 1, what);
		else if (t == core::Deck::UNPINNED)
			std::snprintf(msg, sizeof(msg), "ENCODER %d free again", n + 1);
		else if (!session && pages_.page == Overlay::FaderWall)
			std::snprintf(msg, sizeof(msg), "ENCODER %d: nothing to pin, it plays the console", n + 1);
		else
			std::snprintf(msg, sizeof(msg), "ENCODER %d: nothing to pin", n + 1);
		if (session)
			sessionSay("%s", msg);
		else
			say("%s   (Shift + hold it half a second = pin / free)", msg);
	}
	/// A turn sent to a machine through a deck: told to the ORAGEs, the slot
	/// recording writes it (core/LiveLanes.hpp; 2026-11-03: from every deck).
	void tellOrages(const core::DeckBind& b, int delta) {
		if (!b.isLive() || !delta)  // (2026-11-05) a level is not a LIVE encoder
			return;
		core::KnobTurn t;
		t.id = b.id;
		t.slot = b.slot;
		t.fine = shift_ ? 1 : 0;
		t.delta = static_cast<int16_t>(delta);
		core::laneLinks().tell(t);
	}
	/// Delete held + a finger on an encoder of page 2 (LIVE 9-16): that LIVE
	/// encoder of the machine back to its default (its Undo, its words).
	bool deckDefault(const core::Deck& d, int n) {
		core::DeckBind b = d.held[n];
		if (!deleteHeld_ || !b.isLive() || !core::Live::page2(b.slot))
			return false;
		Instrument* inst = deckInst(b.id);
		core::Live* live = inst ? inst->liveAssigns() : nullptr;
		if (!live)
			return false;
		live->askSet(b.slot, -1);
		say("%s LIVE %d: back to its default", inst->pushName(), b.slot + 1);
		return true;
	}
	/// Device with a finger on an encoder of page 2 (LIVE 9-16): LEARN for it.
	/// The machine is shown on a tab of Device; turn a control there (its value
	/// does not move); Note on the machine = learn off. False: no finger there.
	bool deckLearn(const core::Deck& d) {
		for (int n = 0; n < core::kDeckEncoders; n++) {
			if (!(d.touched & core::Deck::bit(n)))
				continue;
			core::DeckBind b = d.held[n];
			if (!b.isLive() || !core::Live::page2(b.slot))
				continue;
			Instrument* inst = deckInst(b.id);
			if (!inst || !inst->liveAssigns())
				continue;
			inst->askLiveLearn(b.slot);
			setFocus(inst);
			if (pages_.page != Overlay::None)
				pages_.close();
			if (inst->deviceTabbed.load(std::memory_order_relaxed))
				inst->askDevicePage(Instrument::kDeviceNext);
			say("%s LIVE %d: LEARN, turn a control in a tab  (Note = off)", inst->pushName(), b.slot + 1);
			return true;
		}
		return false;
	}
	/// Shift + Left (0) / Right (1) on a deck: its page. False: no deck here.
	bool deckPageButton(int page) {
		core::Deck* d = nullptr;
		const char* who = "";
		if (pages_.page == Overlay::Session) {
			d = &sessionDeck_;
			Instrument* ch = deckInst(sessionChosen());
			who = ch ? ch->pushName() : "RACK";
		}
		else if (pages_.page == Overlay::FaderWall && live_.encoders() != core::LiveConsole::CONSOLE) {
			d = &consoleDeck_;
			Instrument* h = liveHeldInst();
			who = h ? h->pushName() : "LIVE 2/2";
		}
		else if (pages_.page == Overlay::None && orageLink() && orageOpen() >= 0) {
			d = &orageDeck_;
			Instrument* op = deckInst(orageOpen());
			who = op ? op->pushName() : "";
		}
		if (!d)
			return false;
		d->setPage(page);
		deckShowUntil_ = now_ + kNoticeSeconds;
		const char* text = page ? "ENCODERS > %s LIVE 9-16 (page 2)   Shift + Left = 1-8" : "ENCODERS > %s LIVE 1-8   Shift + Right = 9-16";
		if (d == &sessionDeck_ && sessionVolumes())  // (2026-11-05) the rack's page 2
			sessionSay("ENCODERS > VOLUMES: encoder n = column n's level   Shift+Left = LIVE");
		else if (d == &sessionDeck_)
			sessionSay(text, who);
		else
			say(text, who);
		return true;
	}
	/// A button of the upper row on the Session page, no Shift (2026-11-03).
	void sessionUpper(Instrument* inst) {
		// (2026-11-18, fix4) Where Shift + its button reaches another machine
		// (the other page of the row has one at that place), only the hold goes.
		bool shiftGoes = shiftReaches(inst);
		if (!inst->liveHas()) {
			sessionSay(shiftGoes ? "%s: no LIVE page   Shift + its button (or hold it) = go to it"
			                     : "%s: no LIVE page   hold its button = go to it", inst->pushName());
			return;
		}
		if (!deckRack_ && rowFocus() == inst) {
			// The machine already chosen: the encoders back to the page.
			deckRack_ = true;
			deckShowUntil_ = now_ + kNoticeSeconds;
			sessionSay("ENCODERS > RACK: LIVE %d of each column  hold %s = go to it",
			                  sessionDeck_.page ? 9 : 1, inst->pushName());
			return;
		}
		setFocus(inst);
		sessionChoose();
	}
	/// (2026-11-18, fix4) Shift + the button of `inst` reaches `inst` itself
	/// (no machine at its place on the other page of the row: slots::upperSlot).
	bool shiftReaches(const Instrument* inst) const {
		int s = inst ? slotOf(inst) : -1;
		if (s < 0)
			return false;
		return slots::upperSlot(s % core::kSlotPage, s / core::kSlotPage, true,
		                        [this](int k) { return k >= 0 && k < core::kSlots && slots_[k] != nullptr; }) == s;
	}
	/// At each frame: a button of the upper row held half a second on the
	/// Session page = go to that machine (on ORAGE's, the tap itself goes: 2026-11-18).
	void upperHold() {
		if (upperHeld_ < 0 || now_ - upperHeldAt_ < core::kSceneStoreSeconds)
			return;
		int s = upperHeld_;
		upperHeld_ = -1;
		Instrument* inst = s < core::kSlots ? slots_[s] : nullptr;
		if (!inst || !core::Registry::get().contains(inst) || muteHeld_ || soloHeld_)
			return;
		bool session = pages_.up(Overlay::Session);
		if (!session && (!focused_ || focused_ == inst))
			return;  // ORAGE's own button held: nothing more
		setFocus(inst);
		if (session)
			pages_.close();
	}
	/// A turn on the Session page: the LIVE encoder it plays, at the machine's own pace.
	void sessionTurn(int n, int delta) {
		if (n < 0 || n >= core::kDeckEncoders)
			return;
		if (setsView_) {  // (v3-live) the SETS page
			setsTurn(n, delta);
			return;
		}
		if (chainTurn(n, delta))  // a scene button held: its chain (2026-11-04)
			return;
		if (macroView_) {  // (2026-11-05) wave 3: the RACK MACRO page
			macroTurn(n, delta);
			return;
		}
		sessionFollow();
		sessionDeck_.turn(n);
		bindTurn(sessionDeck_.at(n, deckAsleep(sessionDeck_)), delta);  // (2026-11-05) a LIVE encoder or a level
		deckShowUntil_ = now_ + kNoticeSeconds;
	}
	/// A turn on the console: an encoder a finger or a pin keeps plays what it
	/// keeps (a machine, or the console's own while a button is held). True = taken.
	bool consoleKeptTurn(int n, int delta, int consoleDelta) {
		if (n < 0 || n >= core::kDeckEncoders)
			return false;
		consoleFollow();
		consoleDeck_.turn(n);
		uint8_t asleep = deckAsleep(consoleDeck_);
		if (!consoleDeck_.kept(n, asleep))
			return false;
		core::DeckBind b = consoleDeck_.at(n, asleep);
		if (!b.on())
			wallEncoder(n, consoleDelta);
		else
			bindTurn(b, delta);
		return true;
	}
	/// A machine with a LIVE page chosen by its button on the Session page.
	void sessionChoose() {
		deckRack_ = false;
		deckShowUntil_ = now_ + kNoticeSeconds;
		Instrument* f = rowFocus();
		sessionSay(shiftReaches(f) ? "ENCODERS > %s   again = rack, Shift + it (or hold) = go to it"
		                           : "ENCODERS > %s   again = rack, hold it = go to it", f ? f->pushName() : "");
	}
	/// Device on the Session page: the machine chosen <> the rack.
	void sessionDeckView() {
		deckRack_ = !deckRack_;
		deckShowUntil_ = now_ + kNoticeSeconds;
		Instrument* f = rowFocus();
		if (!deckRack_ && liveId(f) < 0)
			sessionSay("%s: no LIVE page   its button: choose a machine", f ? f->pushName() : "no machine");
		else if (deckRack_)
			sessionSay("ENCODERS > RACK: LIVE 1 of each column   Device = back");
		else
			sessionSay("ENCODERS > %s", f->pushName());
	}
	/// Device on the Session page: lit = the rack view, dim = the machine, dark = no machine to play.
	Led sessionDeckLed() {
		sessionFollow();
		bool any = false;
		for (int n = 0; n < core::kDeckEncoders; n++)
			any = any || sessionDeck_.free[n].on();
		return !any ? Led::Off : sessionChosen() < 0 ? Led::Full : Led::Dim;
	}
	static bool deckCanUndo(const core::Deck& d, bool redo) { return redo ? d.undo.canRedo() : d.undo.canUndo(); }
	/// Undo on the Session page: the scenes' edits and the pins, the last first.
	void sessionDeckUndo(bool redo) {
		sessionOrder_.sync(mapUndo_.serial);
		bool can0 = redo ? mapUndo_.canRedo() : mapUndo_.canUndo();
		int who = redo ? sessionOrder_.redo(can0, deckCanUndo(sessionDeck_, true))
		               : sessionOrder_.undo(can0, deckCanUndo(sessionDeck_, false));
		if (who == 1) {
			char msg[64];
			sessionDeck_.undoPins(redo, msg, sizeof(msg));
			sessionSay("%s", msg);
			return;
		}
		sceneMapUndo(redo);
		sessionOrder_.saw(mapUndo_.serial);
	}
	/// Undo on the console: its own (Core's bank) and its pins, the last first.
	void consoleDeckUndo(bool redo) {
		consoleOrder_.sync(undo_.serial);
		bool wall = coreWall();
		bool can0 = wall && (redo ? undo_.canRedo() : undo_.canUndo());
		int who = redo ? consoleOrder_.redo(can0, deckCanUndo(consoleDeck_, true))
		               : consoleOrder_.undo(can0, deckCanUndo(consoleDeck_, false));
		if (who == 1) {
			char msg[64];
			consoleDeck_.undoPins(redo, msg, sizeof(msg));
			say("%s", msg);
		}
		else if (wall) {
			consoleUndo(redo);
			consoleOrder_.saw(undo_.serial);
		}
		else
			forward(PushEvent::buttonPress(push::Button::Undo, true));  // the instrument's, as before
	}
	/// The Session page: line 1 says what the encoders play (and the pins);
	/// lines 2-3 their names and values while a finger is on one, and two
	/// seconds after a turn or a choice. Nothing to play: the page as before.
	void renderSessionDeck() {
		if (macroView_) {  // (2026-11-05) wave 3: the RACK MACRO page
			renderMacroDeck();
			return;
		}
		sessionFollow();
		uint8_t asleep = deckAsleep(sessionDeck_);
		int64_t chosen = sessionChosen();
		bool any = sessionDeck_.pins.any();
		for (int n = 0; n < core::kDeckEncoders; n++)
			any = any || sessionDeck_.at(n, asleep).on();
		if (!any)
			return;
		bool show = sessionDeck_.touched || now_ < deckShowUntil_;
		Instrument* ch = deckInst(chosen);
		if (show || (now_ >= padSaidUntil_ && !stage_.conductor.active())) {
			char buf[40], pins[24];
			if (sessionVolumes())  // (2026-11-05) the rack's page 2
				std::snprintf(buf, sizeof(buf), "ENC > VOLUMES");
			else
				std::snprintf(buf, sizeof(buf), "ENC > %s%s", ch ? ch->pushName() : "RACK", sessionDeck_.page ? " P2" : "");
			sessionCanvas_.setBlock(0, 2, buf);
			core::pinsText(sessionDeck_.pins, pins, sizeof(pins));
			Instrument* f = rowFocus();
			sessionCanvas_.setBlock(0, 3, pins[0] ? pins : ch ? "Device = rack" : liveId(f) >= 0 ? "Device = machine" : "");
		}
		if (!show)
			return;
		for (int n = 0; n < core::kDeckEncoders; n++) {
			core::DeckBind b = sessionDeck_.at(n, asleep);
			Instrument* inst = bindInst(b);
			if (!inst)
				continue;  // nothing to play there: the column's words stay
			char name[16], value[16];
			bindColumn(inst, b, b.id != chosen, sessionDeck_.pinned(n) && !(asleep & core::Deck::bit(n)), name, value);
			sessionCanvas_.setColumn(1, n, name);
			sessionCanvas_.setColumn(2, n, value);
		}
	}
	/// Over the console: the encoders a finger or a pin keeps, with their machine.
	void renderConsoleDeck() {
		consoleFollow();
		uint8_t asleep = deckAsleep(consoleDeck_);
		int64_t page = live_.encoders() == core::LiveConsole::HELD ? liveId(liveHeldInst()) : -1;
		for (int n = 0; n < core::kDeckEncoders; n++) {
			bool pin = consoleDeck_.pinned(n) && !(asleep & core::Deck::bit(n));
			if (!consoleDeck_.kept(n, asleep) && !pin)
				continue;
			core::DeckBind b = consoleDeck_.at(n, asleep);
			Instrument* inst = bindInst(b);
			if (!inst)
				continue;
			char name[16], value[16];
			bindColumn(inst, b, b.id != page, pin, name, value);
			surface_.setColumn(1, n, name);
			surface_.setColumn(2, n, value);
		}
	}

	// --- the machines at hand on ORAGE's page (core/LiveLanes.hpp) ----------------
	// ORAGE focused (its page, no page of Core up): the upper row works as on
	// the Session page. A tap on a machine's button = the encoders play its
	// LIVE encoders (the pads stay ORAGE's); again = go to it; ORAGE's button or
	// Note = the encoders back to ORAGE. A finger keeps its knob, Shift + a tap
	// pins. Every turn sent to a machine is told to ORAGE (a slot recording
	// writes it); ORAGE never drives a module, Core sends what its slots play.
	/// ORAGE's link when ORAGE has the Push and its page is shown, else nullptr.
	core::LaneLink* orageLink() const {
		return focused_ && !host_ && pages_.page == Overlay::None ? core::laneLinks().find(focused_->id) : nullptr;
	}
	// --- (2026-11-05) Pan & Send held = ORAGE from anywhere (core/OrageOverlay.hpp) ---
	core::OrageOverlay overlay_;
	/// The instrument of module `id` in the rack (its own lookup: no deck slot).
	static Instrument* overlayFind(int64_t id) {
		Instrument* found = nullptr;
		if (id >= 0)
			core::Registry::get().forEach([&](Instrument* inst) {
				if (!found && inst->id == id)
					found = inst;
			});
		return found;
	}
	/// The first ORAGE of the rack (its module id), -1 = none.
	int64_t firstOrage() const {
		for (const auto& c : core::laneLinks().link)
			if (core::LaneLink* l = c.load(std::memory_order_acquire))
				if (overlayFind(l->owner.load(std::memory_order_relaxed)))
					return l->owner.load(std::memory_order_relaxed);
		return -1;
	}
	Instrument* overlayInst() const { return overlayFind(overlay_.orage); }
	void overlayPress(bool down) {
		Instrument* o = down ? overlayFind(firstOrage()) : overlayInst();
		overlay_.press(down, o ? o->id : -1);
		if (o)
			o->events.push(PushEvent::buttonPress(push::Button::PanSend, down));
		else if (down)
			say("PAN & SEND: no ORAGE in the rack");
	}
	/// An event under Pan & Send: true = ORAGE's only (done here). ORAGE with the
	/// focus on its own page: as usual (its Note is up while Pan & Send is held).
	bool overlayEvent(const PushEvent& e) {
		Instrument* o = overlayInst();
		if (!o)
			return false;
		// (corrjeu, 24/12) On Session the scene buttons stay the rack's: an effect held
		// under Pan & Send and a scene launched, one hand each.
		if (e.type == PushEvent::Type::SceneButton && pages_.page == Overlay::Session && !setsView_ && !overlay_.scene[e.index % kSceneButtons])
			return false;
		core::OrageOverlay::Route r = overlay_.route(e);
		if (r == core::OrageOverlay::R_CORE || (o == focused_ && pages_.page == Overlay::None))
			return false;
		PushEvent x = e;
		if (e.type == PushEvent::Type::Encoder)
			x.delta = static_cast<int8_t>(accelerate(e));
		o->events.push(x);
		return r == core::OrageOverlay::R_ORAGE;
	}
	const Canvas* overlayCanvas() const {
		Instrument* o = overlay_.active() ? overlayInst() : nullptr;
		return o ? &o->frontCanvas() : nullptr;
	}
	/// ORAGE's Note on the pads, the row, the scenes; the display: ORAGE on the
	/// left (encoders 1-4), the machine's encoders 5-8 on the right.
	void renderOverlay() {
		const Canvas* oc = overlayCanvas();
		Instrument* o = overlayInst();
		renderCanvas(*oc);
		bool other = focused_ && focused_ != o && pages_.page == Overlay::None;
		if (other) {
			const Canvas& fc = focused_->frontCanvas();
			for (int l = 1; l < 3; l++) {
				char line[kDisplayWidth + 1];
				std::memcpy(line, oc->lines[l], kDisplayWidth / 2);
				std::memcpy(line + kDisplayWidth / 2, fc.lines[l] + kDisplayWidth / 2, kDisplayWidth / 2);
				line[kDisplayWidth] = 0;
				surface_.setLine(l, line);
			}
		}
		char head[kDisplayBlockWidth + 1];
		const bool rackScenes = pages_.page == Overlay::Session && !setsView_;
		std::snprintf(head, sizeof(head), "%s", rackScenes ? "ORAGE+rack scenes" : "");
		if (!rackScenes)
			std::snprintf(head, sizeof(head), "%s+ORAGE", other ? focused_->pushName() : pages_.page != Overlay::None ? "CORE" : "");
		surface_.setBlock(0, 0, head);
		if (rackScenes)
			renderSceneButtons();  // (corrjeu) the rack's, not ORAGE's
	}
	/// (2026-11-18, fix4) ORAGE shows a page of its own (Device, Clip, Track):
	/// the encoders are ORAGE's there, the deck waits for Note (core/LiveLanes.hpp).
	bool orageOwnPage() const {
		core::LaneLink* l = orageLink();
		return l && l->ownPage.load(std::memory_order_relaxed);
	}
	/// The machine whose deck is open, while it is in the rack (-1: ORAGE's own).
	int64_t orageOpen() const { return orageOn_ >= 0 && deckInst(orageOn_) ? orageOn_ : -1; }
	/// ORAGE's Undo, for the order of the gestures (its pins are behind it).
	unsigned orageSerial() const { return focused_ && orageLink() ? focused_->undoStamp() : orageOrder_.seen0; }
	void orageFollow() {
		core::DeckBind page[core::kDeckEncoders];
		core::LaneLink* link = orageLink();
		bool fx = link && link->fxHeld.load(std::memory_order_relaxed);  // an effect pad held: 1-4 are its own
		core::orageBinds(orageOpen(), page, orageDeck_.page, fx);
		orageDeck_.follow(page);
	}
	/// A button of the upper row with ORAGE's page shown. True = done here (the
	/// focus stays on ORAGE); false = it goes to that machine, as from every
	/// page (2026-11-18). `deck`: ORAGE's own button held = that machine's deck
	/// on ORAGE's page.
	bool orageUpper(Instrument* inst, bool deck = false) {
		if (!inst || !orageLink())
			return false;
		orageHost_ = focused_->id;
		// (fix4) ORAGE's own button held: the deck open before its press (it closed it).
		core::OrageTap tap = core::orageTap(inst->id, inst->liveHas(), focused_->id, deck ? orageHold_.openFor(orageOpen()) : orageOpen(), deck);
		if (deck && tap != core::OrageTap::Go && tap != core::OrageTap::Before)
			orageHold_.after(tap == core::OrageTap::Open ? inst->id : (tap == core::OrageTap::Close ? -1 : orageHold_.open));
		switch (tap) {
			case core::OrageTap::Open:
				orageOn_ = inst->id;
				say("ENCODERS > %s   ORAGE's button = back, its button = go to it", inst->pushName());
				return true;
			case core::OrageTap::Close:
				orageOn_ = -1;
				say("ENCODERS > ORAGE");
				return true;
			case core::OrageTap::NoLive:
				say("%s: no LIVE page   its button = go to it", inst->pushName());
				return true;
			default: return false;
		}
	}
	/// A finger on (off) an encoder on ORAGE's page. True: it plays a machine,
	/// ORAGE is not told; false: ORAGE's own, forwarded as before.
	bool orageTouch(int n, bool down) {
		if (n < 0 || n >= core::kDeckEncoders)
			return false;
		uint8_t bit = core::Deck::bit(n);
		if (!down) {
			bool taken = orageTaken_ & bit;
			orageTaken_ = static_cast<uint8_t>(orageTaken_ & ~bit);
			return taken;  // the deck itself lets go in deckTouchEvent()
		}
		if (!orageLink() || orageOwnPage())
			return false;
		orageFollow();
		orageDeck_.touch(n, true, shift_, deckAsleep(orageDeck_), now_);
		bool taken = orageDeck_.held[n].on();
		if (taken)
			deckDefault(orageDeck_, n);
		orageTaken_ = taken ? static_cast<uint8_t>(orageTaken_ | bit) : static_cast<uint8_t>(orageTaken_ & ~bit);
		return taken;
	}
	/// A turn on ORAGE's page. True: the encoder plays a machine (its LIVE
	/// encoder, at its own pace; ORAGE is told, for a slot recording).
	bool orageTurn(int n, int delta) {
		core::LaneLink* link = orageLink();
		if (n < 0 || n >= core::kDeckEncoders || !link || orageOwnPage())
			return false;
		orageFollow();
		orageDeck_.turn(n);
		core::DeckBind b = orageDeck_.at(n, deckAsleep(orageDeck_));
		if (!b.on())
			return false;
		bindTurn(b, delta);
		return true;
	}
	/// Undo on ORAGE's page when its pins can be taken back: the last gesture
	/// first. True = the pins; false = ORAGE's own (forwarded, as before).
	bool orageDeckUndo(bool redo) {
		orageOrder_.sync(orageSerial());
		bool pins = deckCanUndo(orageDeck_, redo);
		int who = redo ? orageOrder_.redo(true, pins) : orageOrder_.undo(true, pins);
		if (who != 1)
			return false;
		char msg[64];
		orageDeck_.undoPins(redo, msg, sizeof(msg));
		say("%s", msg);
		return true;
	}
	/// Over ORAGE's display: the machine the encoders play (line 1, in the
	/// header's place of what the encoders edit: the chain keeps block 3,
	/// 2026-11-03), and over each encoder that plays a machine its name and
	/// value. Nothing open nor kept: ORAGE's display as before.
	void renderOrageDeck(const Canvas& c) {
		if (orageOwnPage())
			return;  // (fix4) a page of ORAGE's own: its display, its encoders
		orageFollow();
		uint8_t asleep = deckAsleep(orageDeck_);
		int64_t open = orageOpen();
		Instrument* op = deckInst(open);
		bool any = op || orageDeck_.pins.any();
		for (int n = 0; n < core::kDeckEncoders; n++)
			any = any || orageDeck_.at(n, asleep).on();
		if (!any)
			return;
		char label[40], head[2 * push::kDisplayBlockWidth + 1], line[48];
		core::deckLabel(op ? op->pushName() : nullptr, orageDeck_.page, orageDeck_.pins, label, sizeof(label));
		if (!label[0])
			std::snprintf(label, sizeof(label), "ENC>kept");
		std::memcpy(head, c.lines[0], 2 * push::kDisplayBlockWidth);
		head[2 * push::kDisplayBlockWidth] = 0;
		core::LaneLink* link = orageLink();
		core::orageHeader(head, label, op && link && link->fxHeld.load(std::memory_order_relaxed), line, sizeof(line));
		line[2 * push::kDisplayBlockWidth] = 0;
		surface_.setBlock(0, 0, line);
		surface_.setBlock(0, 1, std::strlen(line) > static_cast<size_t>(push::kDisplayBlockWidth) ? line + push::kDisplayBlockWidth : "");
		for (int n = 0; n < core::kDeckEncoders; n++) {
			core::DeckBind b = orageDeck_.at(n, asleep);
			Instrument* inst = bindInst(b);
			if (!inst)
				continue;  // ORAGE's own encoder: its words stay
			char name[16], value[16];
			bindColumn(inst, b, b.id != open, orageDeck_.pinned(n) && !(asleep & core::Deck::bit(n)), name, value);
			surface_.setColumn(1, n, name);
			surface_.setColumn(2, n, value);
		}
	}

	/// (2026-11-13, r1) While a rack macro learns, a turn on Core's REVERB,
	/// ECHO or a channel's INSERT page: `target` (-1 = nothing a macro takes)
	/// joins the macro as a machine's control does. True = taken (the setting
	/// does not move).
	bool fxLearn(int target, int delta) {
		const bool xl = macro_.learning < 0 && xlLearn_;  // (lot 0612, xlultime) the XL learns too
		if ((macro_.learning < 0 && !xl) || delta == 0)
			return false;
		core::MacroLearnTurn t;
		t.module = id;
		t.target = target;
		t.kind = core::MK_AUTO;
		t.delta = static_cast<int16_t>(delta);
		t.fine = shift_ ? 1 : 0;
		std::snprintf(t.who, sizeof(t.who), "CORE");
		if (target >= 0) {
			core::corefx::Fx fx = coreFx();
			t.now = core::corefx::read(fx, target);
			core::corefx::name(target, t.name, sizeof(t.name));
		}
		if (xl) {
			xlLearnTake(t);
			return true;
		}
		macro_.take(t);
		if (macro_.said[0])
			say("%s", macro_.said);
		return true;
	}
	// --- (2026-12-09, lot 0812H entree) a channel with a cable in (core/InputStrip.hpp) ------
	/// Audio thread, channel `i` with a cable in: IN GAIN (gliding over 10 ms; at
	/// 0 dB the sample untouched), the peak, the clip count, the tuner's ring
	/// while its view is open on this channel.
	void inputIn(int i, float& l, float& r, float sr) {
		if (sr != inPeakSr_) {
			inPeakSr_ = sr;
			for (auto& p : inPeak_)
				p.setSampleRate(sr);
			inGainCoef_ = 1.f - std::exp(-1.f / (0.01f * sr));
			tunerRate_.store(0.5f * sr, std::memory_order_relaxed);
		}
		const float raw = std::max(std::fabs(l), std::fabs(r));
		const float want = inGainLin_[i].load(std::memory_order_relaxed);
		float& g = inGainNow_[i];
		if (g != want) {
			g += inGainCoef_ * (want - g);
			if (std::fabs(want - g) < 1e-5f)
				g = want;
		}
		float a = raw;
		if (g != 1.f) {
			l *= g;
			r *= g;
			a = std::max(std::fabs(l), std::fabs(r));
		}
		if (raw >= inputstrip::kClipVolts || a >= inputstrip::kClipVolts)
			inClips_[i].fetch_add(1, std::memory_order_relaxed);
		if (inPeak_[i].feed(a))
			inPeakShown_[i].store(inPeak_[i].v, std::memory_order_relaxed);
		if (i == tunerCh_.load(std::memory_order_relaxed))
			tunerRing_.push(0.5f * (l + r));
	}
	/// Is channel `ch` fed by a cable from outside the house?
	bool chExternal(int ch) const { return ch >= 0 && ch < kInChannels && chExt_[ch].load(std::memory_order_relaxed); }
	// --- (lot 1212 jointures) REF: a finished track beside the rack (core/RefTrack.hpp) ---
	/// SETS > REF: the view on Volume (pads = the spectrum, encoders 1-4 FILE, A/B, TRIM, MATCH).
	void refViewOpen() {
		closePage();
		pages_.page = Overlay::FaderWall;
		pages_.latched = true;
		inputViewOff();
		dev_.open = false;
		refRackLufs_.store(ecorce::kNoLoudness);
		refAskRackReset_.store(true);
		refView_.store(true);
		refSpec_.on.store(true);
		refScan();
		if (refPending_ && !refPath_.empty() && ref_.ask(refPath_))
			refPending_ = false;
		say(refFiles_.empty() ? "REF: put WAVs in PushRack/ref" : "REF: enc 1 FILE, a pad = A / B");
	}
	void refViewOff() {
		refView_.store(false);
		refSpec_.on.store(false);
		refB_.store(false);
	}
	void refSetB(bool b) {
		if (b && !ref_.name()[0]) {
			say("REF: no file yet (enc 1 FILE)");
			return;
		}
		refB_.store(b);
		say(b ? "B: THE REFERENCE   (a pad = A)" : "A: THE RACK   (a pad = B)");
	}
	/// The WAVs of PushRack/ref, by name (UI thread).
	void refScan() {
		refFiles_.clear();
		std::string dir = asset::user("PushRack/ref");
		system::createDirectories(dir);
		for (const std::string& f : system::getEntries(dir)) {
			std::string ext = system::getExtension(f);
			for (char& ch : ext)
				ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
			if (ext == ".wav")
				refFiles_.push_back(f);
		}
		std::sort(refFiles_.begin(), refFiles_.end());
		refAt_ = -1;
		for (size_t i = 0; i < refFiles_.size(); i++)
			if (refFiles_[i] == refPath_)
				refAt_ = static_cast<int>(i);
	}
	void refTurn(int idx, int delta) {
		refTurnAcc_ += delta;
		int st = refTurnAcc_ / 3;
		if (idx != 2 && st == 0)
			return;
		refTurnAcc_ -= st * 3;
		int d = st > 0 ? 1 : -1;
		switch (idx) {
			case 0: {
				if (refFiles_.empty())
					refScan();
				if (refFiles_.empty()) {
					say("REF: put WAVs in PushRack/ref");
					return;
				}
				int n = static_cast<int>(refFiles_.size());
				refAt_ = refAt_ < 0 ? 0 : math::clamp(refAt_ + d, 0, n - 1);
				refPath_ = refFiles_[static_cast<size_t>(refAt_)];
				refPending_ = !ref_.ask(refPath_);  // one being read: this one after
				break;
			}
			case 1: refSetB(d > 0); break;
			case 2:
				refTurnAcc_ = 0;
				refTrimDb_ = math::clamp(refTrimDb_ + (shift_ ? 0.1f : 0.5f) * delta, -12.f, 12.f);
				break;
			case 3:
				refMatch_ = d > 0;
				say(refMatch_ ? "MATCH: the reference at the rack's LUFS" : "MATCH OFF: the reference as it is");
				break;
			default: break;
		}
		refGainUpdate();
	}
	void refGainUpdate() {
		refGain_.store(reftrack::matchGain(refMatch_, refRackLufs_.load(), ref_.shownLufs(), refTrimDb_));
	}
	/// UI thread, every frame.
	void refService() {
		bool wasLoading = ref_.loading();
		ref_.service();
		if (refPending_ && !ref_.loading() && refView_.load() && !refPath_.empty())
			refPending_ = !ref_.ask(refPath_);
		if (wasLoading && !ref_.loading() && ref_.failed())
			say("REF: cannot read that WAV");
	}
	std::atomic<bool> refAskRackReset_{false};  // the view opened: the rack's loudness from now
	/// The audio thread, after CEILING and PANIC: the rack measured, the
	/// reference read, both into the spectrum; B = the reference to MAIN.
	void refProcess(float l, float r, float& ml, float& mr) {
		ref_.take();
		const float rate = 1.f / sampleTime_;
		if (rate != refRate_) {
			refRate_ = rate;
			refRackMeter_.setSampleRate(rate);
		}
		if (refAskRackReset_.load(std::memory_order_relaxed) && refAskRackReset_.exchange(false)) {
			refRackMeter_.resetIntegrated();
		}
		const bool view = refView_.load(std::memory_order_relaxed);
		float a = 0.f, b = 0.f;
		if (view) {
			refRackMeter_.process(l, r);
			refRackLufs_.store(refRackMeter_.integrated(), std::memory_order_relaxed);
		}
		ref_.next(rate, a, b);
		const float g = refGain_.load(std::memory_order_relaxed);
		a *= g;
		b *= g;
		refSpec_.push(0.5f * (l + r), 0.5f * (a + b));
		const float want = view && refB_.load(std::memory_order_relaxed) && ref_.has() ? 1.f : 0.f;
		refMix_ += (want - refMix_) * std::min(1.f, 200.f * sampleTime_);  // ~5 ms
		if (std::fabs(refMix_ - want) < 1e-4f)
			refMix_ = want;
		ml = l + refMix_ * (a - l);
		mr = r + refMix_ * (b - r);
	}
	void renderRefView() {
		const double dt = refLastNow_ > 0.0 && now_ > refLastNow_ ? now_ - refLastNow_ : 0.03;
		refLastNow_ = now_;
		refSpec_.analyse(refRate_ > 0.f ? refRate_ : 48000.f, static_cast<float>(dt));
		if (std::fmod(now_, 0.5) < dt)
			refGainUpdate();  // the rack's loudness moves: the match follows
		const bool has = ref_.name()[0] != 0;
		float a[reftrack::kBands], b[reftrack::kBands];
		for (int k = 0; k < reftrack::kBands; k++) {
			a[k] = refSpec_.bandA[k].load(std::memory_order_relaxed);
			b[k] = has ? refSpec_.bandB[k].load(std::memory_order_relaxed) : -90.f;
		}
		for (int col = 0; col < volume::kBank; col++) {
			int ra = reftrack::Spectrum::rows(a[col]), rb = has ? reftrack::Spectrum::rows(b[col]) : 0;
			for (int r = 0; r < kPadRows; r++) {
				bool ia = r < ra, ib = r < rb;
				surface_.setPad(r, col, ia && ib ? PushColor::Yellow : ia ? PushColor::Green : ib ? PushColor::Orange : PushColor::Off);
			}
			surface_.setLower(col, ButtonColor::Off, Led::Off);
		}
		renderSceneButtons();
		const bool bOn = refB_.load();
		char line[kDisplayWidth + 16], title[48], who[24];
		std::snprintf(title, sizeof(title), "REF > %s", has ? ref_.name() : (ref_.loading() ? "reading..." : "no file"));
		std::snprintf(who, sizeof(who), "%s", bOn ? "B: REFERENCE" : "A: THE RACK");
		std::snprintf(line, sizeof(line), "%-34.34s%-17.16s%.17s", title, who, "Note = back");
		surface_.setLine(0, line);
		static const char* kNames[8] = {"FILE", "A/B", "TRIM", "MATCH", "RACK LU", "REF LU", "PARTS AT", "RACK IS"};
		char v[8][24] = {};
		if (refFiles_.empty())
			std::snprintf(v[0], sizeof(v[0]), "none");
		else
			std::snprintf(v[0], sizeof(v[0]), "%d/%d", refAt_ + 1, static_cast<int>(refFiles_.size()));
		std::snprintf(v[1], sizeof(v[1]), "%s", bOn ? "B REF" : "A RACK");
		std::snprintf(v[2], sizeof(v[2]), "%+.1fdB", static_cast<double>(refTrimDb_));
		std::snprintf(v[3], sizeof(v[3]), "%s", refMatch_ ? "ON" : "OFF");
		const float rl = refRackLufs_.load(), fl = ref_.shownLufs();
		if (rl > ecorce::Loudness::kLowest)
			std::snprintf(v[4], sizeof(v[4]), "%.1f", static_cast<double>(rl));
		else
			std::snprintf(v[4], sizeof(v[4]), "play...");
		if (fl > ecorce::Loudness::kLowest)
			std::snprintf(v[5], sizeof(v[5]), "%.1f", static_cast<double>(fl));
		float diff = 0.f;
		int at = has ? reftrack::Spectrum::widest(a, b, diff) : -1;
		if (at >= 0) {
			std::snprintf(v[6], sizeof(v[6]), "%s", reftrack::kBandNames[at]);
			std::snprintf(v[7], sizeof(v[7]), "%+.0fdB", static_cast<double>(diff));
		}
		for (int n = 0; n < 8; n++) {
			v[n][push::kDisplayColumnWidth] = 0;
			surface_.setColumn(1, n, kNames[n]);
			surface_.setColumn(2, n, v[n]);
		}
	}
	/// Shift + Add Effect on Volume: the INPUT view of the channel chosen (or back).
	void inputViewToggle() {
		if (inView_) {
			inputViewOff();
			return;
		}
		if (!chExternal(mixSel_)) {
			say("TUNER: ch %d has no cable in (Audio module > Core ch 1-8)", mixSel_ + 1);
			return;
		}
		inView_ = true;
		dev_.open = false;
		tunerRead_ = inputstrip::Reading{};
		tunerNext_ = 0.0;
		tunerCh_.store(mixSel_, std::memory_order_relaxed);
		say("ch %d INPUT: tuner, enc 1 = IN GAIN  (Shift+AddFx = back)", mixSel_ + 1);
	}
	void inputViewOff() {
		inView_ = false;
		tunerCh_.store(-1, std::memory_order_relaxed);
	}
	/// Encoder 1 of the INPUT view: IN GAIN of the channel shown.
	void inputGainTurn(int delta) {
		const int ch = mixSel_;
		if (!chExternal(ch))
			return;
		float db = inputstrip::gainStep(inGainDb_[ch].load(std::memory_order_relaxed), delta, shift_);
		inGainDb_[ch].store(db, std::memory_order_relaxed);
		inGainLin_[ch].store(inputstrip::gainLinear(db), std::memory_order_relaxed);
	}
	/// Left / Right in the INPUT view: the channel with a cable in before / after.
	void inputViewArrow(int dir) {
		for (int c = mixSel_ + dir; c >= 0 && c < kInChannels; c += dir)
			if (chExternal(c)) {
				mixSel_ = c;
				tunerRead_ = inputstrip::Reading{};
				tunerCh_.store(c, std::memory_order_relaxed);
				return;
			}
		say("no input that way");
	}

	void wallEncoder(int idx, int delta) {
		float step = (shift_ ? 0.002f : 0.02f) * delta;
		if (refView_.load()) {  // (lot 1212 jointures)
			refTurn(idx, delta);
			return;
		}
		if (!coreWall()) {
			if (const ParamHandle* h = console_.encoderHandle(idx))
				console_.nudge(*h, idx == 1 ? step * 2.f : step);
			return;
		}
		if (inView_) {  // (lot 0812H entree) the INPUT view: encoder 1 = IN GAIN
			if (idx == 0)
				inputGainTurn(delta);
			return;
		}
		if (dev_.open) {
			devTurn(idx, delta);
			return;
		}
		// (2026-11-20, volume2) The faders: encoder n = column n of the page.
		if (idx < 0 || idx >= volume::kBank)
			return;
		int ch = coreBase() + idx;
		if (xlLearn_ && macro_.learning < 0) {  // (lot 0712, xl3) the XL learns this control of the console
			const int first = volume::sendsFirstBus(volPage_);
			xlConsoleLearn(ch, volPage_ == volume::P_PAN ? XC_PAN : first >= 0 ? XC_SEND0 + first + (shift_ ? 1 : 0) : XC_LEVEL);
			return;
		}
		mixSel_ = ch;
		if (volPage_ == volume::P_PAN) {
			if (clairiere::Mix* s = undo_.keepGesture(1100 + ch, "ch %d pan", ch + 1))
				readMix(*s);
			nudge(panP(ch), step * 2.f);
			return;
		}
		if (int first = volume::sendsFirstBus(volPage_); first >= 0) {
			int b = first + (shift_ ? 1 : 0);  // Shift = the second bus of the page
			if (clairiere::Mix* s = undo_.keepGesture(1200 + b * 16 + ch, "ch %d send %c", ch + 1, 'A' + b))
				readMix(*s);
			nudge(sendP(b, ch), 0.02f * delta);
			return;
		}
		if (clairiere::Mix* s = undo_.keepGesture(1000 + ch, "ch %d level", ch + 1))
			readMix(*s);
		nudge(levelP(ch), step);
		ramp_[ch].unglide();  // the hand takes the level: no fade under it
	}
	/// (2026-11-20, volume2) An encoder of Device in Volume (core/VolumePage.hpp).
	void devTurn(int idx, int delta) {
		if (idx < 0 || idx >= 8 || delta == 0) return;
#ifdef PUSHRACK_APP
		// Read only the addresses the encoder can change. Direct Rack params
		// already report through handParam. Never observe modulation as a hand.
		const int sel = math::clamp(mixSel_, 0, kChannels - 1);
		const auto sl = volume::slotOf(dev_.tab, dev_.subNow(), idx);
		int what = -1, c = sel, k = sl.enc;
		if (dev_.insert) {
			const auto& st = devInsert().s;
			const int slot = core::insertSlotOf(st, dev_.insertSub, idx);
			if (slot >= 0 || slot == -3 || slot == -2) {
				what = grpIns_ >= 0 ? PS_GRP_INSERT : PS_INSERT;
				if (grpIns_ >= 0) c = grpIns_;
				k = (st.edit ? 16 : 0) + (slot == -3 ? 9 : slot == -2 ? 8 : slot);
			}
		}
		else switch (sl.kind) {
			case volume::K_CH:
				if (sl.page != clairiere::P_LEVEL && sl.page != clairiere::P_PAN) what = sl.page, k = 0;
				break;
			case volume::K_DETAIL: what = sl.page; break;
			case volume::K_BUS: what = k ? PS_BUS : PS_BUS_TYPE, c = dev_.subNow() & 3; break;
			case volume::K_KILL: what = PS_KILL; break;
			case volume::K_GROOVE: what = PS_GROOVE; break;
			case volume::K_RETDUCK: what = PS_RETDUCK; break;
			case volume::K_QUANT: what = PS_QUANT; break;
			case volume::K_GLIDE: what = PS_GLIDE; break;
			case volume::K_ORDER: what = PS_ORDER; break;
			case volume::K_RACKNRG: what = PS_REACH; break;
			case volume::K_RACKLFO: what = PS_LFO; break;
			case volume::K_GROUP: what = PS_GROUP; break;
			case volume::K_VCA: what = PS_VCA; break;
			case volume::K_GRPSEL: what = PS_GRP_SHOWN; break;
			case volume::K_GRPLEVEL: what = PS_VCA, k = grpShown_; break;
			case volume::K_GRPCOMP: what = PS_GRP_COMP, c = grpShown_; break;
			case volume::K_GRPINS:
			case volume::K_GRPMIX: what = PS_GRP_INSERT, c = grpShown_, k = (k ? 16 : 0) + (sl.kind == volume::K_GRPINS ? 9 : 8); break;
			case volume::K_AMP: what = k ? PS_AMP : PS_AMP_SHOWN, c = coreAmpPage_.ampShown; break;
			default: break;
		}
		if (what >= 0 && c >= 0 && c < kChannels && k >= 0) {
			const int detail = what == clairiere::P_COMP ? clairiere::P_COMPD : what;
			const bool linked = detail == clairiere::P_DUCKD || detail == clairiere::P_COMPD;
			auto read = [&](int* values) {
				clairiere::Mix mix;
				readMix(mix);
				values[0] = pageNow(mix, what, c, k);
				if (linked) for (int i = 0; i < 8; ++i) values[i+1] = pageNow(mix, detail, c, i);
			};
			int before[9], after[9];
			read(before);
			devMove(idx, delta);
			read(after);
			const uint64_t gesture = mixEncoder_ ? mixEncoder_ : linked ? mixPress() : 0;
			reportPage(what, c, k, before[0], after[0], gesture);
			if (linked) for (int i = 0; i < 8; ++i)
				if (detail != what || i != k) reportPage(detail, c, i, before[i+1], after[i+1], gesture);
			return;
		}
#endif
		devMove(idx, delta);
	}
	void devMove(int idx, int delta) {
		const int sel = mixSel_ < 0 || mixSel_ >= kChannels ? 0 : mixSel_;
		float step = (shift_ ? 0.002f : 0.02f) * delta;
		// The channel's insert (the machines' gestures: 1 the effect, 2 MIX, 3 PRE /
		// POST, 4-8 its settings; INSERT 2 all eight).
		if (dev_.insert) {
			int sub = dev_.insertSub;
			const bool grp = grpIns_ >= 0;  // (corr console, A16) a group's insert
			core::InsertState& st = devInsert().s;
			if (core::insertSlotOf(st, sub, idx) == core::kInsertNothing)
				return;
			if (!grp && fxLearn(core::corefx::insertPageTarget(st, sel, sub, idx), delta))
				return;
			if (grp) {
				if (clairiere::Mix* s = undo_.keepGesture(29000 + grpIns_ * 16 + sub * 8 + idx, "GROUP %s %s", core::group::kNames[grpIns_ % 3],
				                                          core::insertNameOf(st, sub, idx)))
					readMix(*s);
			}
			else if (clairiere::Mix* s = undo_.keepGesture(20000 + sel * 16 + sub * 8 + idx, "ch %d %s", sel + 1, core::insertNameOf(st, sub, idx)))
				readMix(*s);
			core::insertTurn(st, sub, idx, delta, shift_);
			return;
		}
		volume::Slot sl = volume::slotOf(dev_.tab, dev_.subNow(), idx);
		auto listStep = [&]() {
			listTurn_ += delta;
			int st = listTurn_ / 3;
			if (st)
				listTurn_ -= st * 3;
			return st > 0 ? 1 : (st < 0 ? -1 : 0);
		};
		int gid = 30000 + dev_.tab * 1000 + dev_.subNow() * 100 + idx * 16 + (volume::machineTab(dev_.tab) ? sel : 0);
		switch (sl.kind) {
			case volume::K_AMP: {  // (lot1512 sounddesign) Core's followers: MOD + row 7 pad n on Volume = AMP n's routes
				if (int d = sl.enc == 4 ? delta : listStep()) {  // Gain by detents, the lists by three
					char said[64];
					coreAmpPage_.turnAmp(coreMod_->in, sl.enc, d, said, sizeof(said));
					say("%s", said);
				}
				return;
			}
			case volume::K_CH: {
				clairiere::Mix m;
				readMix(m);
				if (clairiere::Mix* s = undo_.keepGesture(gid, "ch %d %s", sel + 1, clairiere::kPageNames[sl.page]))
					*s = m;
				if (clairiere::turn(m, sl.page, sel, delta, shift_)) {
					if (sl.page == clairiere::P_LEVEL) reportMix(levelP(sel), m.level[sel], mixEncoder_);
					if (sl.page == clairiere::P_PAN) reportMix(panP(sel), m.pan[sel], mixEncoder_);
					writeMix(m);
				}
				if (sl.page == clairiere::P_LEVEL)
					ramp_[sel].unglide();
				return;
			}
			case volume::K_DETAIL: {
				clairiere::Mix m;
				readMix(m);
				char name[16], value[16];
				clairiere::detailText(m, sl.page, sel, sl.enc, name, sizeof(name), value, sizeof(value));
				if (clairiere::Mix* s = undo_.keepGesture(gid, "%s %s", clairiere::kPageNames[sl.page], name))
					*s = m;
				if (clairiere::detailTurn(m, sl.page, sel, sl.enc, delta, shift_))
					writeMix(m);
				return;
			}
			case volume::K_KILL: {
				clairiere::Mix m;
				readMix(m);
				bool want = delta > 0;
				if (m.ch[sel].kill[sl.enc % 3] == want)
					return;
				if (clairiere::Mix* s = undo_.keepGesture(gid, "ch %d %s", sel + 1, volume::slotName(sl)))
					*s = m;
				m.ch[sel].kill[sl.enc % 3] = want;
				writeMix(m);
				return;
			}
			case volume::K_GROOVE:  // (lot2012 rack) GROOVE (a list: by three detents), SWING, NUDGE
				if (int d = sl.enc == 0 ? listStep() : delta)
					grooveTurn(sel, sl.enc, d, gid);
				return;
			case volume::K_SEND:
				if (coreModLearn(core::coremod::sendRef(sel, sl.enc & 3), delta, true))  // (corr console, A15)
					return;
				if (clairiere::Mix* s = undo_.keepGesture(gid, "ch %d send %c", sel + 1, 'A' + sl.enc))
					readMix(*s);
				nudge(sendP(sl.enc & 3, sel), step);
				return;
			case volume::K_BUS: {
				int b = dev_.subNow() & 3;
				core::sfx::BusRef live = bus_.ref(b);
				// (2026-11-23, plateau) A module's bus: encoders 2-8 are the module's own settings.
				if (sl.enc >= 1 && live.family() == core::sfx::FAM_MODULE) {
					int ps = core::modbus::Pages::pageKnob(modFound(live.m->moduleKind() - 1).nParams, sl.enc) ? listStep() : 0;
					modTurn(b, live.m->moduleKind(), sl.enc, delta, ps, gid);
					return;
				}
				// (corr console, A15) SEVE LEARN: a bus setting is the source's route.
				if (sl.enc >= 1 && sl.enc <= core::coremod::kKnobs && coreModLearn(core::coremod::busRef(b, sl.enc), delta, false))
					return;
				// (2026-11-13, r1) A macro learns: a setting of bus A's reverb or bus B's echo joins it.
				if (sl.enc >= 1 && ((b == 0 && live.family() == core::sfx::FAM_REVERB) || (b == 1 && live.family() == core::sfx::FAM_ECHO))
				    && fxLearn(core::corefx::pageTarget(coreFx(), b, sl.enc), delta))
					return;
				// (v1 coherence) Any other bus (C, D, or A / B of another TYPE): its setting joins the macro.
				if (sl.enc >= 1 && fxLearn(core::corefx::busPageTarget(coreFx(), b, sl.enc), delta))
					return;
				clairiere::Mix m;
				readMix(m);
				core::sfx::BusRef ref = m.bus.ref(b);
				if (clairiere::Mix* s = undo_.keepGesture(gid, "BUS %c %s", 'A' + b, core::sfx::busKnobName(ref, sl.enc)))
					*s = m;
				if (core::sfx::busTurn(ref, sl.enc, delta, shift_))
					writeMix(m);
				return;
			}
			case volume::K_RET:
				if (coreModLearn(core::coremod::retRef(sl.enc & 3), delta, true))  // (corr console, A15)
					return;
				if (clairiere::Mix* s = undo_.keepGesture(gid, "return %c", 'A' + sl.enc))
					readMix(*s);
				nudge(retP(sl.enc), step);
				return;
			case volume::K_RETDUCK: {
				clairiere::Mix m;
				readMix(m);
				if (clairiere::Mix* s = undo_.keepGesture(gid, "%s", volume::slotName(sl)))
					*s = m;
				float* v = sl.enc == 0 ? &m.bus.sc.retA : sl.enc == 1 ? &m.bus.sc.retB : &m.bus.retDuck[(sl.enc - 2) & 1];
				*v = math::clamp(*v + step, 0.f, 1.f);
				writeMix(m);
				return;
			}
			case volume::K_MASTER:
				if (clairiere::Mix* s = undo_.keepGesture(gid, "%s", "master"))
					readMix(*s);
				nudge(MASTER_PARAM, step);
				return;
			case volume::K_QUANT:
				if (int d = listStep()) {
					muteQuant_ = math::clamp(muteQuant_ + d, 0, volume::kQuants - 1);
					say("MUTE QUANT %s   (a mute / solo while the clock runs)", volume::kQuantNames[muteQuant_]);
				}
				return;
			case volume::K_GLIDE:
				if (int d = listStep()) {
					glide_ = math::clamp(glide_ + d, 0, livecore::kGlideCount - 1);
					say("GLIDE %s   (level pads and mutes fade; Shift + pad = now)", livecore::glideName(glide_));
				}
				return;
			case volume::K_RACKNRG:  // (lot 0812B) the whole rack in one gesture
				if (int d = listStep()) {
					int r = math::clamp(core::rackReach().load() + d, 0, core::kReaches - 1);
					core::rackReach().store(r);
					say(r == core::REACH_ALL ? "RACK NRG ALL: every machine follows ENERGY"
					    : r == core::REACH_NONE ? "RACK NRG NONE: ENERGY reaches no machine"
					                            : "RACK NRG EACH: each machine's RackNrg");
				}
				return;
			case volume::K_GROUP:  // (lot 1212 jointures) VCA GROUPS
				if (int d = listStep()) {
					keepMix("ch %d GROUP", sel + 1);  // (corr console, A16) in the console's Undo
					vca_.turnGroup(sel, d);
					say("ch %d in VCA %s", sel + 1, vca::kGroupNames[vca_.of[sel & 15]]);
				}
				return;
			case volume::K_VCA:
				if (clairiere::Mix* s = undo_.keepGesture(gid, "%s", volume::slotName(sl)))  // (corr console, A16)
					readMix(*s);
				vca_.turnDb(sl.enc, delta, shift_);
				return;
			// (corr console, A16) MIX 3/3 GROUP: the group shown and what it holds.
			case volume::K_GRPSEL:
				if (int d = listStep())
					grpShown_ = math::clamp(grpShown_ + d, 0, core::group::kGroups - 1);
				return;
			case volume::K_GRPINS:
			case volume::K_GRPMIX:
			case volume::K_GRPCOMP:
			case volume::K_GRPLEVEL: {
				const int k = math::clamp(grpShown_, 0, core::group::kGroups - 1);
				core::group::GroupBus& g = group_.g[k];
				if (sl.kind == volume::K_GRPLEVEL) {
					if (clairiere::Mix* s = undo_.keepGesture(gid + k, "GROUP %s LEVEL", core::group::kNames[k]))
						readMix(*s);
					vca_.turnDb(k, delta, shift_);
					return;
				}
				if (sl.kind == volume::K_GRPCOMP) {
					if (clairiere::Mix* s = undo_.keepGesture(gid + k, "GROUP %s COMP", core::group::kNames[k]))
						readMix(*s);
					g.set.comp = core::group::compTurn(g.set.comp, delta, shift_);
					return;
				}
				core::InsertState st = g.ins->s;
				if (sl.kind == volume::K_GRPINS) {
					int d = delta > 0 ? 1 : -1;  // one effect a turn event, as INSERT's encoder 1
					uint8_t& fx = sl.enc ? st.fx2 : st.fx;
					int f = core::insertStep(fx, d);
					if (f == fx)
						return;
					keepMix("GROUP %s INS %c", core::group::kNames[k], sl.enc ? 'B' : 'A');
					fx = static_cast<uint8_t>(f);
				}
				else {
					if (clairiere::Mix* s = undo_.keepGesture(gid + k, "GROUP %s %c MIX", core::group::kNames[k], sl.enc ? 'B' : 'A'))
						readMix(*s);
					float& v = sl.enc ? st.mix2 : st.mix;
					v = core::InsertState::clampSetting(v + 0.02f * static_cast<float>(delta) * (shift_ ? 0.1f : 1.f), 0);
				}
				g.ins->s = st;
				return;
			}
			case volume::K_ORDER:
				if (int d = listStep()) {
					chOrderSet(d > 0 ? chorder::BY_MACHINE : chorder::BY_PLACE);  // (corrjeu) the strips follow
					say("CHANNELS %s", d > 0 ? "BY MACHINE: each machine of the house on its own" : "BY PLACE: the order of the rack");
				}
				return;
			case volume::K_RACKLFO: {
				rackLfo_.turn(sl.enc, delta);
				char v[16];
				rackLfo_.knobText(sl.enc, v, sizeof(v));
				say("RACK LFO %s: %s   (a machine: MOD held + top-row pad 7)", core::ModLfo::knobLabel(sl.enc), v);
				return;
			}
			default: return;
		}
	}

	// --- (lot2012 rack) GROOVE of a voice --------------------------------------------
	/// GROOVE of each of Core's channels (core/Groove.hpp, groove::Set::pack;
	/// Volume > Device > SENDS encoders 5-7, the XL's ESPACE plane 2), saved as
	/// "chGroove" (absent: none), in the console's Undo.
	uint32_t chGroove_[kChannels] = {};
	uint32_t grooveCount_ = 0;
	/// Every 256 samples (primary): the groove of each channel to the cell of
	/// its machine in the Registry, 0 everywhere else.
	void grooveShare() {
		if (grooveCount_++ % 256u != 0)
			return;
		core::Registry& reg = core::Registry::get();
		uint32_t cell[core::Registry::kMaxInstruments] = {};
		for (int c = 0; c < kChannels; c++) {
			if (!chGroove_[c])
				continue;
			eachOn(c, [&](Instrument* inst) {  // (voies) every machine of the channel
				const auto ref = reg.refOf(inst);
				const int k = ref ? static_cast<int>(ref & 0xFFu) - 1 : -1;
				if (k >= 0 && k < core::Registry::kMaxInstruments)
					cell[k] = chGroove_[c];
			});
		}
		for (int k = 0; k < core::Registry::kMaxInstruments; k++)
			if (reg.groove[k].load(std::memory_order_relaxed) != cell[k])
				reg.groove[k].store(cell[k], std::memory_order_relaxed);
	}
	/// Encoder `which` (0 GROOVE, 1 SWING, 2 NUDGE) of channel `ch` turned.
	void grooveTurn(int ch, int which, int delta, int gid) {
		if (ch < 0 || ch >= kChannels || delta == 0)
			return;
		groove::Set g = groove::Set::unpack(chGroove_[ch]);
		if (!g.turn(which, which == 0 ? (delta > 0 ? 1 : -1) : delta, shift_))
			return;
		if (clairiere::Mix* s = undo_.keepGesture(gid, "ch %d %s", ch + 1, groove::kKnobNames[which % 3]))
			readMix(*s);
		chGroove_[ch] = g.pack();
		grooveSay(ch);
	}
	void grooveSay(int ch) {
		const groove::Set g = groove::Set::unpack(chGroove_[ch]);
		char t[3][16];
		for (int w = 0; w < 3; w++)
			groove::valueText(g, w, t[w], sizeof(t[w]));
		bool e8 = false;
		const float sw = groove::effSwing(g, params[SWING_PARAM].getValue(), swing8_, e8);
		char place[16];
		core::swingPlaceText(place, sizeof(place), sw, e8, true);
		say("%s GROOVE %s  SWING %s  NUDGE %s  = %s", chName(ch), t[0], t[1], t[2], place);
	}
	// --- CLAIRIÈRE: what the console's gestures change, and its Undo ------------
	void readMix(clairiere::Mix& m) const {
		for (int i = 0; i < kChannels; i++) {
			m.level[i] = params[levelP(i)].value;
			m.pan[i] = params[panP(i)].value;
			m.sendA[i] = params[sendP(0, i)].value;
			m.sendB[i] = params[sendP(1, i)].value;
			m.sendC[i] = params[sendP(2, i)].value;  // (volume2)
			m.sendD[i] = params[sendP(3, i)].value;
			m.mute[i] = params[muteP(i)].value > 0.5f ? 1 : 0;
			m.solo[i] = params[soloP(i)].value > 0.5f ? 1 : 0;
			m.ch[i] = chStrip_[i];
			m.groove[i] = chGroove_[i];  // (lot2012 rack)
		}
		m.cut = cutsNow();  // (voies)
		m.retA = params[RETURN_A_PARAM].value;
		m.retB = params[RETURN_B_PARAM].value;
		m.retC = params[RETURN_C_PARAM].value;  // (volume2)
		m.retD = params[RETURN_D_PARAM].value;
		m.master = params[MASTER_PARAM].value;
		m.bus = bus_;  // (2026-11-05)
		m.cue = cue_;  // (2026-11-05) wave 3
		for (int i = 0; i < kChannels; i++)  // (2026-11-12)
			m.ins[i] = chIns_[i]->s;
		m.ext.own = 0;  // (2026-11-23, plateau) the modules' settings: only a module's turn keeps them (modKeepExt)
	}
	void writeMix(const clairiere::Mix& m) {
		for (int i = 0; i < kChannels; i++) {
			params[levelP(i)].setValue(m.level[i]);
			params[panP(i)].setValue(m.pan[i]);
			params[sendP(0, i)].setValue(m.sendA[i]);
			params[sendP(1, i)].setValue(m.sendB[i]);
			params[sendP(2, i)].setValue(m.sendC[i]);  // (volume2)
			params[sendP(3, i)].setValue(m.sendD[i]);
			params[muteP(i)].setValue(m.mute[i] ? 1.f : 0.f);
			params[soloP(i)].setValue(m.solo[i] ? 1.f : 0.f);
			chStrip_[i] = m.ch[i];
			chGroove_[i] = m.groove[i];  // (lot2012 rack)
			for (int k = 0; k < chorder::kShare; k++)  // (voies)
				cutOf(i, k).setValue(m.cut >> (i * chorder::kShare + k) & 1u ? 1.f : 0.f);
		}
		params[RETURN_A_PARAM].setValue(m.retA);
		params[RETURN_B_PARAM].setValue(m.retB);
		params[RETURN_C_PARAM].setValue(m.retC);  // (volume2)
		params[RETURN_D_PARAM].setValue(m.retD);
		params[MASTER_PARAM].setValue(m.master);
		bus_ = m.bus;  // (2026-11-05)
		cue_ = m.cue;  // (2026-11-05) wave 3
		for (int i = 0; i < kChannels; i++)  // (2026-11-12)
			if (chIns_[i]->s != m.ins[i])
				chIns_[i]->s = m.ins[i];
		modApplyExt(m.ext);  // (2026-11-23, plateau) an entry of a module's turn: its settings back
	}
	/// (corr console, A10, A12) DICE INSERT on the slot shown, or a chain (VOICE,
	/// then GUITAR) on the channel chosen; Undo (the console's) takes it back.
	uint32_t diceSeed_ = 0x5EEDu;
	uint8_t chainNext_[kChannels] = {};
	void insertDice(bool chainGesture, bool family = false) {
		const int sel = mixSel_ < 0 || mixSel_ >= kChannels ? 0 : mixSel_;
		namespace dice = core::insdice;
		if (grpIns_ >= 0 && grpIns_ < core::group::kGroups) {  // (A16) a group's insert: DICE (no chain: a group is no voice)
			const int k = grpIns_;
			core::InsertState n = group_.g[k].ins->s;
			if (chainGesture) {
				say("GROUP %s: chains are a channel's", core::group::kNames[k]);
				return;
			}
			keepMix("GROUP %s DICE", core::group::kNames[k]);
			diceSeed_ = diceSeed_ * 1664525u + 1013904223u + 101u * static_cast<uint32_t>(k + 1);
			const int f = family ? dice::diceFamily(n, dice::shownFamily(n), rackGenre_, dice::R_ANY, diceSeed_, loadEngine_ > dice::kLeanLoad)
			                     : dice::dice(n, rackGenre_, dice::R_ANY, diceSeed_, loadEngine_ > dice::kLeanLoad);
			group_.g[k].ins->s = n;
			say("DICE %c %s GROUP %s MIX %d%%", n.edit ? 'B' : 'A', core::insertSpec(f).name, core::group::kNames[k],
			    static_cast<int>(std::lround(n.editMix() * 100.f)));
			return;
		}
		core::InsertState n = chIns_[sel]->s;
		if (!chainGesture) {
			const char* who = chHasSource_[sel].load(std::memory_order_relaxed) ? chName(sel) : nullptr;
			if (!chExternal(sel) && dice::silentName(who)) {  // (corr2 console, A13) SEVE, LUCIOLE: no sound
				say("ch %d %s: no sound to DICE", sel + 1, who);
				return;
			}
			keepMix("ch %d DICE", sel + 1);
			diceSeed_ = diceSeed_ * 1664525u + 1013904223u + static_cast<uint32_t>(sel);
			const int role = dice::roleOfName(who, chExternal(sel));
			const bool lean = loadEngine_ > dice::kLeanLoad;  // (corr2 console, A13, U20) the rack heavy: light inserts
			const int f = family ? dice::diceFamily(n, dice::shownFamily(n), rackGenre_, role, diceSeed_, lean)  // (lot1512 effets)
			                     : dice::dice(n, rackGenre_, role, diceSeed_, lean);
			chIns_[sel]->s = n;
			say("DICE %c %s %s MIX %d%%", n.edit ? 'B' : 'A', core::insertSpec(f).name, dice::kRoleNames[role],
			    static_cast<int>(std::lround(n.editMix() * 100.f)));
			return;
		}
		// (corr2 console, A9) VOICE (an echo in B), VOICE + TUNE (+30 ms), GUITAR
		const int kind = chainNext_[sel] % dice::kChainSteps;
		chainNext_[sel] = static_cast<uint8_t>((kind + 1) % dice::kChainSteps);
		keepMix("ch %d %s", sel + 1, dice::kChainStepNames[kind]);
		const dice::Chain c = dice::chainStep(n, kind);
		chIns_[sel]->s = n;
		chStrip_[sel].filter = c.stripFilter;
		chStrip_[sel].comp = c.stripComp;
		chStrip_[sel].gThresh = c.gateDb;
		params[sendP(0, sel)].setValue(c.sendA);
		say("ch %d %s chain%s  again=%s", sel + 1, dice::kChainStepNames[kind], kind == dice::CS_TUNE ? " +30ms" : "",
		    dice::kChainStepAgain[kind]);
	}
	/// (lot1512 effets) DICE on the focused machine's own insert (its INSERT page on
	/// the display): drawn here in the family shown (none: its role, the style),
	/// handed to the insert, taken by the machine with its Undo (Insert::askDice).
	bool machineInsertDice() {
		core::Insert* ins = focused_ ? core::Insert::shownNow(focused_) : nullptr;  // drawn by the machine the Push shows
		if (!ins || !focused_ || !core::Registry::get().contains(focused_))
			return false;
		namespace dice = core::insdice;
		core::InsertState n = ins->s;
		diceSeed_ = diceSeed_ * 1664525u + 1013904223u + 977u;
		const int role = dice::roleOfName(focused_->pushName(), false);
		const int fam = dice::shownFamily(n);
		const int f = dice::diceFamily(n, fam, rackGenre_, role, diceSeed_, loadEngine_ > dice::kLeanLoad);
		ins->askDice(n);
		say("DICE %c %s %s MIX %d%%", n.edit ? 'B' : 'A', core::insertSpec(f).name, fam ? core::kInsertFamilyShort[fam] : dice::kRoleNames[role],
		    static_cast<int>(std::lround(n.editMix() * 100.f)));
		return true;
	}
	/// (lot1512 effets) LIVE FX: pick `p` (livefx::Pick) on Core's channel `ch`.
	void liveFxAsk(int ch, int p) {
		if (ch < 0 || ch >= kChannels || ch >= livefx::kMaxCh || p < 0 || p >= livefx::kPicks)
			return;
		const bool run = transport_.running.load(std::memory_order_relaxed);
		if (run)
			liveClock_.step(true, transport_.tick.load(std::memory_order_relaxed), params[BPM_PARAM].getValue(), 1.f / sampleTime_);
		int bars = 0;
		const livefx::Said said = liveFx_.ask(ch, p, liveClock_.beats, run, params[BPM_PARAM].getValue(), &bars);
		char who[24];
		chWho(ch, who, sizeof(who));
		if (said == livefx::S_TAKEN_BACK)
			say("%s %s: off", livefx::kPickNames[p], who);
		else if (p >= livefx::P_RISE)
			say("%s %d BAR%s %s%s", livefx::kPickNames[p], bars, bars == 1 ? "" : "S", who, run ? " next bar" : "");
		else
			say("%s %s%s", livefx::kPickNames[p], who, run ? (p <= livefx::P_THROW1 ? " on 1/16" : " on beat") : "");
	}
	/// (lot1512 effets) A scene button while a machine's upper button is held: its
	/// channel's LIVE FX, the eight from the bottom (THROW 1/4, 1/2, 1 BAR, BREAK 1,
	/// 2, 4, RISE, RISER); its release is taken too.
	void liveScene(const PushEvent& e) {
		heldAloneUsed_ = true;
		if (!e.down) {
			liveSceneUsed_[e.index] = false;
			return;
		}
		liveSceneUsed_[e.index] = true;
		orageGo_.scene();  // (lot2012 core2) a LIVE FX from ORAGE's page: ORAGE stays
		Instrument* inst = liveUpper_ >= 0 && liveUpper_ < core::kSlots ? slots_[liveUpper_] : nullptr;
		if (!inst || !core::Registry::get().contains(inst))
			return;
		wall::Route r = routeOf(inst);
		if (r.kind != wall::Route::Core) {
			say("%s: LIVE FX on Core's channels only", inst->pushName());
			return;
		}
		liveFxAsk(r.channel, 7 - e.index);
	}
	/// (corr console, A16) The groups as Undo keeps them, and back.
	void groupTake(core::group::GroupSnap& out) const {
		for (int c = 0; c < core::group::kMembers; c++)
			out.of[c] = vca_.of[c];
		for (int k = 0; k < core::group::kGroups; k++) {
			out.db[k] = vca_.db[k];
			out.comp[k] = group_.g[k].set.comp;
			out.ins[k] = group_.g[k].ins->s;
		}
	}
	void groupGive(const core::group::GroupSnap& in) {
		for (int c = 0; c < core::group::kMembers; c++)
			vca_.of[c] = in.of[c] <= vca::kGroups ? in.of[c] : 0;
		for (int k = 0; k < core::group::kGroups; k++) {
			vca_.setDb(k, in.db[k]);
			group_.g[k].set.comp = in.comp[k];
			if (group_.g[k].ins->s != in.ins[k])
				group_.g[k].ins->s = in.ins[k];
		}
	}
	/// (corr console, A16) Volume > Device > MIX 3/3: the page of the groups.
	bool groupPage() const { return dev_.open && !dev_.insert && dev_.tab == volume::T_MIX && dev_.subNow() == 2; }
	/// The insert the INSERT pages show: the group's (opened from GROUP) or the channel's.
	core::Insert& devInsert() {
		if (grpIns_ >= 0 && grpIns_ < core::group::kGroups)
			return *group_.g[grpIns_].ins;
		const int sel = mixSel_ < 0 || mixSel_ >= kChannels ? 0 : mixSel_;
		return *chIns_[sel];
	}
	/// A pad of rows 1-3 on GROUP: channel `ch` into group `k` (its lit pad = out).
	void groupPad(int ch, int k) {
		if (ch < 0 || ch >= kChannels || k < 0 || k >= core::group::kGroups)
			return;
		const bool out = vca_.of[ch] == k + 1;
		keepMix("ch %d GROUP %s", ch + 1, out ? "-" : core::group::kNames[k]);
		vca_.of[ch] = static_cast<uint8_t>(out ? 0 : k + 1);
		grpShown_ = k;
		char who[22] = {};  // the line: 34 characters
		size_t n = 0;
		for (int c = 0; c < kChannels && n + 4 < sizeof(who); c++)
			if (vca_.of[c] == k + 1)
				n += static_cast<size_t>(std::snprintf(who + n, sizeof(who) - n, "%d ", c + 1));
		say("GROUP %s %s%d: %s", core::group::kNames[k], out ? "-" : "+", ch + 1, n ? who : "empty");
	}
	/// Before a gesture of the console that is not a turn (a pad, a kill).
	void keepMix(const char* fmt, ...) {
		char what[32];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(what, sizeof(what), fmt, ap);
		va_end(ap);
		if (clairiere::Mix* s = undo_.keep("%s", what))
			readMix(*s);
	}
	/// Undo on the bank of Core's channels (Shift = redo): "UNDO 3/16 : ch 2 EQ LO".
	void consoleUndo(bool redo) {
		char msg[64];
		readMix(undoLive_);
		// (2026-11-23, plateau) The entry about to come back is a module's turn:
		// the module's settings now go into its place (for Redo).
		{
			const int N = core::UndoStack<clairiere::Mix>::kLevels;
			const clairiere::Mix* next = redo ? (undo_.redoable > 0 ? &undo_.entry[(undo_.first + undo_.count) % N].state : nullptr)
			                                  : (undo_.count > 0 ? &undo_.entry[(undo_.first + undo_.count - 1) % N].state : nullptr);
			if (next && next->ext.own)
				modKeepExt(undoLive_.ext);
		}
		if (redo ? undo_.redo(undoLive_, msg, sizeof(msg)) : undo_.undo(undoLive_, msg, sizeof(msg)))
			writeMix(undoLive_);
		say("%s", msg);
	}

	// --- mood overlay -----------------------------------------------------------
	// (2026-11-05) A key / mood asked while the clock runs lands on the next
	// bar (Shift = now); the scene buttons are eight key memories (hold =
	// store, tap = go there, on the bar); Undo = the key before.
	void moodEvent(const PushEvent& e) {
		if (e.type == PushEvent::Type::SceneButton) {
			int n = e.index % kSceneButtons;
			if (e.down) {
				keyHeld_ = n;
				keyHeldAt_ = now_;
				keyStored_ = false;
			}
			else if (keyHeld_ == n) {
				if (!keyStored_) {
					if (keys_.has(n))
						askKey(keys_.mem[n], shift_);
					else
						say("KEY %d: empty   (hold it half a second = store the key now)", n + 1);
				}
				keyHeld_ = -1;
			}
			return;
		}
		if (e.type != PushEvent::Type::PadDown)
			return;
		if (int ma; jeu_.scalesPad(e.row, e.col, shift_, ma)) {  // (2026-11-17, SONS3 jeu) the tunings' families
			jeuSay(ma);
			return;
		}
		livecore::Key k = pendingOrCurrentKey();
		if (e.row == kPadRows - 1 && scalePage_.moodAt(e.col) >= 0)
			k.mood = scalePage_.moodAt(e.col);
		else if (e.row == 0 && e.col < 7)
			k.root = kWhiteKeys[e.col];
		else if (e.row == 1 && blackKeyAt(e.col) >= 0)
			k.root = blackKeyAt(e.col);
		else
			return;
		askKey(k, shift_);
	}

	void moodEncoder(int idx, int delta) {
		if (int ma; jeu_.scalesTurn(idx, delta, shift_, deleteHeld_, focused_ ? &focused_->feelSet : nullptr, ma)) {
			jeuSay(ma);  // (2026-11-17, SONS3 jeu) TUNING, HUMAN, the machine's HUMAN
			return;
		}
		livecore::Key k = pendingOrCurrentKey();
		if (idx == 0)
			k.mood = scalepages::ScalePage::turn(k.mood, delta);
		else if (idx == 1)
			k.root = math::clamp(k.root + (delta > 0 ? 1 : -1), 0, 11);
		else if (idx == 5) {  // (lot1512 son, 7) GENRE: the mode of the focused machine's genre, taken (right)
			const int pm = proposedMood();
			if (pm < 0 || delta <= 0) {
				if (pm < 0)
					say("GENRE: the machine has no style");
				else
					say("%s: %s >right takes it", core::genreName(focused_->browseGenreOfGen()), theory::mood(pm).name);
				return;
			}
			k.mood = pm;
		}
		else if (idx == 7) {  // (lot 0812H, modules) QUANT: the scale (left) or the chord (right)
			// (lot1512 liste) three steps: scale, chord, MIX (the chord on the beats, the scale between)
			int m = !quantChord_.load() ? chordquant::QM_SCALE : (quantMix_.load() ? chordquant::QM_MIX : chordquant::QM_CHORD);
			m = math::clamp(m + (delta > 0 ? 1 : -1), 0, chordquant::QM_COUNT - 1);
			quantChord_.store(m != chordquant::QM_SCALE);
			quantMix_.store(m == chordquant::QM_MIX);
			say(m == chordquant::QM_MIX ? "QUANT OUT: chord on beats, scale" : m == chordquant::QM_CHORD ? "QUANT OUT: on the chord" : "QUANT OUT: on the scale");
			return;
		}
		else
			return;
		askKey(k, shift_);
	}
	/// (2026-11-17, SONS3 jeu) The tuning or the HUMAN just set, said; `mood` >= 0:
	/// the mood the tuning fits, asked as a key is (Shift).
	void jeuSay(int mood) {
		jeu_.publish();
		if (mood >= 0) {
			livecore::Key k = pendingOrCurrentKey();
			k.mood = mood;
			askKey(k, true);
		}
		char t[32];
		jeu_.tuningText(t, sizeof(t));
		say("TUNING %s   HUMAN %d%%", t, static_cast<int>(std::lround(jeu_.rackHuman * 100.f)));
	}
	/// (lot1512 son, 7) The mode the focused machine's genre (its GEN's style) proposes, -1 = none.
	int proposedMood() const { return focused_ ? core::genreMood(focused_->browseGenreOfGen()) : -1; }
	/// The scale of the param, whatever a patch or a cable put there.
	int moodNow() const {
		float v = params[MOOD_PARAM].value;
		return v >= 0.f && v < 1e6f ? scalepages::clampMood(static_cast<int64_t>(v)) : 0;
	}
	livecore::Key currentKey() const {
		livecore::Key k;
		k.root = static_cast<int>(params[ROOT_PARAM].value);
		k.mood = moodNow();
		return k;
	}
	/// What a pad changes: the key asked when one waits, else the key now.
	livecore::Key pendingOrCurrentKey() const { return keys_.pending ? keys_.next : currentKey(); }
	void writeKey(const livecore::Key& k) {
		params[ROOT_PARAM].setValue(static_cast<float>(math::clamp(k.root, 0, 11)));
		params[MOOD_PARAM].setValue(static_cast<float>(scalepages::clampMood(k.mood)));
		if (isPrimary()) {  // (lot6) the machines read it with the tick it lands on, not a sample after: the note on the 1 played in the key of before
			transport_.root.store(static_cast<int>(params[ROOT_PARAM].getValue()), std::memory_order_relaxed);
			transport_.mood.store(moodNow(), std::memory_order_relaxed);
		}
	}
	/// Key `k`: on the next bar while the clock runs, else (or `now`) at once.
	void askKey(const livecore::Key& k, bool now) {
		livecore::Key cur = currentKey();
		// (GAMMES) Another scale: its page, and what happens on line 4. A new root
		// leaves the page where the arrows put it.
		if (k.mood != pendingOrCurrentKey().mood)
			scalePage_.follow(k.mood);
		scaleNamesUntil_ = 0.0;
		if (keys_.ask(k, cur, running_ && !now)) {
			keys_.keep(cur, "key");
			writeKey(k);
			say("KEY %s %s", theory::noteName(k.root), theory::mood(k.mood).name);
		}
		else if (keys_.pending)
			say("NEXT KEY %s %s on the next bar   (Shift = now)", theory::noteName(k.root), theory::mood(k.mood).name);
	}
	/// At each frame: a scene button held half a second on Scales stores the key.
	void keyHold() {
		if (keyHeld_ < 0 || keyStored_ || now_ - keyHeldAt_ < core::kSceneStoreSeconds)
			return;
		if (!pages_.up(Overlay::Mood)) {
			keyHeld_ = -1;
			return;
		}
		livecore::Key k = currentKey();
		keys_.store(keyHeld_, k);
		keyStored_ = true;
		say("KEY %d STORED: %s %s", keyHeld_ + 1, theory::noteName(k.root), theory::mood(k.mood).name);
	}
	/// Undo on Scales (Shift = redo): the key before.
	void keyUndo(bool redo) {
		char msg[64];
		livecore::Key live = currentKey();
		if (redo ? keys_.undo.redo(live, msg, sizeof(msg)) : keys_.undo.undo(live, msg, sizeof(msg))) {
			keys_.pending = false;
			writeKey(live);
			scalePage_.follow(live.mood);
			scaleNamesUntil_ = 0.0;
			say("%s   KEY %s %s", msg, theory::noteName(live.root), theory::mood(live.mood).name);
		}
		else
			say("%s", redo ? "REDO: nothing on Scales" : "UNDO: no key before");
	}

	// -------------------------------------------------------------------------
	// Clock
	// -------------------------------------------------------------------------
	void setRunning(bool run) {
		if (!run) {
			linkArmed_ = false;
			if (liveFx_.any())  // (also a second Stop: a RISER asked with the clock stopped)
				liveFx_.release();
		}
		if (run == running_)
			return;
		const bool linkMode = syncMode_.load(std::memory_order_relaxed) == midisync::LINK;
		if (run && linkMode && linkHas_ && !linkStarting_) {
			// (v6, L5) LINK: Play waits for Link's next bar (it started mid-bar, or
			// froze on its first beat until Link's beat 1.5).
			if (!linkArmed_) {
				linkArmed_ = true;
				linkPlayingSeen_ = true;
				link_.setPlaying(true);  // (v6, L7) Start for the apps that sync it
				say("LINK: Play on the next bar");
			}
			return;
		}
		if (linkMode && linkHas_) {
			linkPlayingSeen_ = run;
			link_.setPlaying(run);  // (v6, L7)
		}
		running_ = run;
		if (run && panic_) {  // (lot 0812C live) any start after a PANIC: the sound back
			panic_ = false;
			say("PANIC over: the sound is back");
		}
		params[RUN_PARAM].setValue(run ? 1.f : 0.f);
		if (run)
			restartClock();
		transport_.running.store(run, std::memory_order_relaxed);
	}
	/// Back to bar 1 with a Reset, what Play does. (2026-12-01) Also for the
	/// external clock that comes back while Core runs: the tick went back to 0
	/// with no Reset, and the machines waited, silent, for it to pass where
	/// they were.
	void restartClock() {
		beat_ = 0.0;
		linkSlide_ = linkclock::Slide();
		lastTick_ = -1;
		lastStraightTick_ = -1;  // (2026-11-12, final) FINE SWING
		resetPulse_.trigger(1e-3f);
		transport_.tick.store(0, std::memory_order_relaxed);
		transport_.beatTicks.store(0.0, std::memory_order_relaxed);  // (lot2012 rack) GROOVE
		meterBackToZero();  // (lot2012 mesure)
		transport_.resetCount.fetch_add(1, std::memory_order_relaxed);
		ext_.boundary = 0.0;  // (corr 2212) the CLOCK jack counts from here too (it jumped to its old count)
		waitsMoved(0);
	}
	/// (corr 2212) The clock was put at `tick`: what waits for a bar of the old count (the
	/// rack's scene, a genre, the machines that follow) lands on the bars of the new one.
	void waitsMoved(int64_t tick) {
		if (liveFx_.any())
			liveFx_.release();
		chainRun_.clockMoved(tick);
		if (genreBar_.waiting())
			genreBar_.ask(genreBar_.genre, tick);
		if (rackFollow_.waiting && rackFollow_.byTick)
			rackFollow_.tick = std::min(rackFollow_.tick, tick + core::kPPQN / 4);
	}

	void tapTempo() {
		double dt = now_ - lastTap_;
		lastTap_ = now_;
		if (dt > 2.0 || dt < 0.1) {
			tapCount_ = 0;
			return;
		}
		tapIntervals_[tapCount_ % 4] = static_cast<float>(dt);
		tapCount_++;
		int n = std::min(tapCount_, 4);
		float sum = 0.f;
		for (int i = 0; i < n; i++)
			sum += tapIntervals_[i];
		keepClock(session::SceneMapData::CLOCK_TEMPO, kGestureTap, "TEMPO", 2.0);  // the taps of one tempo: one entry
		handParam(BPM_PARAM, math::clamp(60.f / (sum / n), 20.f, 300.f));
		bpmShowUntil_ = now_ + kBpmShowSeconds;
	}

	/// (lot 0812C live, ANALYSE_0712 D4) PANIC (Delete + Stop held 1 s): the
	/// clock stops (every machine's Stop: notes let go, the tails that a Stop
	/// empties emptied), and Core's output, after ORAGE and ECORCE, goes to
	/// silence in 10 ms and stays silent, the recorder and the cue too, until
	/// Play (the sound back in 50 ms). Nothing saved, nothing forgotten.
	void panicNow() {
		panicHoldFrom_ = -1.0;
		panic_ = true;
		guard_ = livecore::TransportGuard();
		tempoRamp_.cancel();
		setRunning(false);
		panicTell_ = true;  // (lot 0812F finitions) the tails go once Core is silent (panicGate)
		say("PANIC: silence   Play = sound back");
	}
	/// (lot36) PANIC of the window (Transport::hushAsk): the clock plays on. Out in 10 ms, Core's
	/// returns and inserts and every machine emptied, 60 ms of nothing, the sound back in 50 ms.
	void hushTake() {
		const uint32_t ask = transport_.hushAsk.load(std::memory_order_acquire);
		if (ask == hushSeen_)
			return;
		hushSeen_ = ask;
		hush_ = hushTell_ = true;
		hushLeft_ = 0.06f;
	}
	/// One sample of the gate of PANIC on Core's output (1 = open).
	float panicGate() {
		const bool shut = panic_ || hush_;
		const float target = shut ? 0.f : 1.f;
		if (panicGain_ != target) {
			const float step = sampleTime_ / (shut ? 0.01f : 0.05f);
			panicGain_ = shut ? std::max(0.f, panicGain_ - step) : std::min(1.f, panicGain_ + step);
		}
		if (hush_ && panicGain_ <= 0.f) {
			if (hushTell_) {
				hushTell_ = false;
				flushFx();
				transport_.hushCount.fetch_add(1, std::memory_order_relaxed);
				say("SILENCE: held notes let go, tails cut");
			}
			else if ((hushLeft_ -= sampleTime_) <= 0.f)
				hush_ = false;
		}
		// (lot 0812F finitions) Core silent: what would ring for ever goes,
		// Core's returns and inserts (flushFx) and in every machine (onPanic),
		// so that nothing comes back at Play.
		if (panicTell_ && panic_ && panicGain_ <= 0.f) {
			panicTell_ = false;
			flushFx();
			transport_.panicCount.fetch_add(1, std::memory_order_relaxed);
			say("PANIC: silence   Play = sound back");
		}
		return panicGain_;
	}
	void processClock(const ProcessArgs& args) {
		rackGenRelease();  // (lot 0812C live, D5)
		if (panicHoldFrom_ >= 0.0 && deleteHeld_ && now_ - panicHoldFrom_ >= 1.0)  // (lot 0812C live)
			panicNow();
		hushTake();  // (lot36)
		// Keep the shared transport in sync with the params (they may be
		// changed from the context menu or by automation).
		// What a machine's own panel asked for (its RUN/STOP button, its TEMPO knob).
		uint32_t runAsk = transport_.runAsk.load(std::memory_order_acquire);
		if (runAsk != runAskSeen_) {
			runAskSeen_ = runAsk;
			setRunning(runAsk & 1u);
		}
		// Avoid locked writes on idle samples. Consume requests with the original exchange.
		auto takeTempoRequest = [](std::atomic<float>& request, float empty) {
			return request.load(std::memory_order_relaxed) == empty ? empty : request.exchange(empty, std::memory_order_acq_rel);
		};
		float bpmAsk = takeTempoRequest(transport_.bpmAsk, 0.f);
		if (bpmAsk > 0.f) {
			tempoRamp_.cancel();  // (2026-11-05) wave 3
			params[BPM_PARAM].setValue(math::clamp(bpmAsk, 20.f, 300.f));
			bpmShowUntil_ = now_ + kBpmShowSeconds;
		}
		// (corr2 genres, N4 / N5) a pad of genre waiting: on the bar line (its
		// ramp asked here starts on it, below), or at once if the clock stopped
		if (genreBar_.waiting() && genreBar_.due(transport_.tick.load(std::memory_order_relaxed), running_))
			genreLand(genreBar_.genre, true);
		// (lot 0812C live, D4) SENTIER's next song: its tempo over SONG RAMP's
		// bars (the clock running, SYNC OFF), else at once as before.
		float glideAsk = takeTempoRequest(transport_.bpmGlideAsk, 0.f);
		if (glideAsk > 0.f) {
			float to = math::clamp(glideAsk, 20.f, 300.f);
			// (corr genres, T41) over the songs' ramp (8 bars on a new Core), the sets keep songRamp_
			const bool glide = glideRampBars() > 0 && running_ && syncMode_.load(std::memory_order_relaxed) == midisync::OFF;
			if (!glide || !tempoRamp_.begin(params[BPM_PARAM].getValue(), to, transport_.tick.load(std::memory_order_relaxed), glideRampBars())) {
				tempoRamp_.cancel();
				params[BPM_PARAM].setValue(to);
			}
			bpmShowUntil_ = now_ + kBpmShowSeconds;
		}
		float swingAsk = takeTempoRequest(transport_.swingAsk, -1.f);
		if (swingAsk >= 0.f)
			params[SWING_PARAM].setValue(math::clamp(swingAsk, 0.f, 1.f));
		bool runParam = params[RUN_PARAM].getValue() > 0.5f;
		if (runParam != running_)
			setRunning(runParam);
		float bpm = params[BPM_PARAM].getValue();
		transport_.bpm.store(bpm, std::memory_order_relaxed);
		transport_.swing.store(params[SWING_PARAM].getValue(), std::memory_order_relaxed);
		// (2026-11-12, final) FINE SWING, for the machines that count by themselves.
		transport_.fineSwing.store(fineSwing_, std::memory_order_relaxed);
		transport_.swing8.store(swing8_, std::memory_order_relaxed);  // (corr genres, E14)
		transport_.swingLate.store(core::swingDelayTicks(params[SWING_PARAM].getValue(), fineSwing_),
		                           std::memory_order_relaxed);
		transport_.root.store(static_cast<int>(params[ROOT_PARAM].getValue()), std::memory_order_relaxed);
		transport_.mood.store(moodNow(), std::memory_order_relaxed);
		jeu_.publish();  // (2026-11-17, SONS3 jeu) the tuning and the rack's HUMAN for the machines
		transport_.metronome.store(params[METRO_PARAM].getValue() > 0.5f, std::memory_order_relaxed);

		straightTicked_ = false;
		syncIn(args);  // (v3-live) SYNC FOLLOW: the MIDI clock heard
		syncLink(args);  // (v3-live) SYNC LINK
		// External clock: 1/16 pulses.
		if (inputs[CLOCK_INPUT].isConnected()) {
			if (clockIn_.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 1.f)) {
				if (ext_.pulse(now_)) {
					beat_ = 0.0;
					if (!running_)
						setRunning(true);
					else
						restartClock();  // (2026-12-01) it ran on by itself since the last pulse
				}
				else {
					beat_ = ext_.boundary;
				}
				tempoRamp_.cancel();  // (2026-11-05) wave 3: the external clock has the tempo
				params[BPM_PARAM].setValue(math::clamp(static_cast<float>(ext_.bpm()), 20.f, 300.f));
			}
			ext_.watch(now_);
		}
		else {
			ext_.on = false;
		}

		if (running_) {
			double step = (bpm / 60.0) * args.sampleTime;
			if (followHas_ && follow_.running) {  // (v3-live) SYNC FOLLOW: never past the next MIDI pulse
				beat_ = std::min(beat_ + step, follow_.beatLimit());
			}
			else if (linkHas_) {  // (v3-live) SYNC LINK: on Link's bar, a little faster or slower to close the gap
				// (2026-12-01) It slides whatever the gap: a jump back left the
				// machines silent until the tick passed where they were, a jump
				// forward made them play all the steps in between at once.
				beat_ += step * linkclock::linkRate(linkSlide_.gap(beat_, linkBeat_));
			}
			else if (ext_.on) {
				beat_ = std::min(beat_ + step, ext_.beatLimit());
			}
			else {
				beat_ += step;
			}
			// (2026-11-12, final) FINE SWING: the published tick late by the
			// fraction of the swing inside the off-beat sixteenths (core/Shared.hpp
			// swungTick); the CLOCK output stays straight, as before.
			int64_t straightTick = static_cast<int64_t>(beat_ * core::kPPQN);
			transport_.beatTicks.store(beat_ * core::kPPQN, std::memory_order_relaxed);  // (lot2012 rack) GROOVE: the straight position
			int64_t tick = core::swungTick(beat_ * core::kPPQN, params[SWING_PARAM].getValue(), fineSwing_, swing8_);
			if (straightTick != lastStraightTick_) {
				lastStraightTick_ = straightTick;
				straightTicked_ = true;  // (v3-live) SYNC LEAD: a MIDI pulse
				if (straightTick % (core::kPPQN / 4) == 0)
					clockPulse_.trigger(1e-3f);
			}
			if (tick != lastTick_) {
				lastTick_ = tick;
				// (21/12) A scene that lands on this bar line brings its meter on this very bar: the
				// landing is seen later in this sample (processTransitions), so its meter asked there
				// waited one bar more, and the scene played its first bar in the meter it left.
				if (isPrimary() && chainRun_.waiting() >= 0 && meterState_.isBarLine(tick) && meterState_.barIndex(tick) >= chainRun_.pendingBar) {
					const scenemood::SceneMood& sm = session::sharedMap().moods[chainRun_.waiting()];
					if (!sm.keepsMeter())
						meterSwitch_.asked = sm.meter;
				}
				if (meterSwitch_.onTick(meterState_, tick))  // (lot2012 mesure) a new meter, on this bar line
					publishMeter();
				transport_.tick.store(tick, std::memory_order_relaxed);
				if (core::meter::isBeat(tick) && transport_.metronome.load(std::memory_order_relaxed)) {
					clickEnv_ = 1.f;
					clickPhase_ = 0.f;
					clickFreq_ = core::meter::isBarLine(tick) ? 1600.f : 1100.f;
				}
			}
		}

		syncOut(args);  // (v3-live) SYNC LEAD: the MIDI clock sent
		outputs[CLOCK_OUTPUT].setVoltage(clockPulse_.process(args.sampleTime) ? 10.f : 0.f);
		outputs[RESET_OUTPUT].setVoltage(resetPulse_.process(args.sampleTime) ? 10.f : 0.f);
		outputs[RUN_OUTPUT].setVoltage(running_ ? 10.f : 0.f);

		// Click.
		float click = 0.f;
		if (clickEnv_ > 0.f) {
			clickPhase_ += clickFreq_ * args.sampleTime;
			if (clickPhase_ >= 1.f)
				clickPhase_ -= 1.f;
			click = std::sin(2.f * static_cast<float>(M_PI) * clickPhase_) * clickEnv_ * 5.f;
			clickEnv_ -= args.sampleTime / kClickSeconds;
			if (clickEnv_ < 0.f)
				clickEnv_ = 0.f;
		}
		outputs[CLICK_OUTPUT].setVoltage(click);
	}

	// -------------------------------------------------------------------------
	// Mixer and quantizer
	// -------------------------------------------------------------------------
	/// CONFLUENCE is there: everything but its own channels (`l`, `r` in the sum) goes through its strip SESSION.
	/// `own`: how much of these goes past ORAGE.
	void djSession(float l, float r, float own, bool past, float& mainL, float& mainR) {
		core::DeckBus& b = core::DeckBus::get();
		if (!djOn_) {
			djOn_ = true, djWait_ = 0;
			djSession_.setRate(1.f / sampleTime_), djPast_.setRate(1.f / sampleTime_);
		}
		if (--djWait_ <= 0) {
			djWait_ = 32;
			b.strip(djSession_), b.strip(djPast_);
			djCross_ = b.cross.load(std::memory_order_relaxed);
			b.peak.store(djSession_.peak, std::memory_order_relaxed);
			if (const float v = b.askLevel.load(std::memory_order_relaxed); v >= 0.f) cue_.level = v, b.askLevel.store(-1.f, std::memory_order_relaxed);
			if (const float v = b.askBlend.load(std::memory_order_relaxed); v >= 0.f) cue_.blend = v, b.askBlend.store(-1.f, std::memory_order_relaxed);
			b.level.store(cue_.level, std::memory_order_relaxed), b.blend.store(cue_.blend, std::memory_order_relaxed);
		}
		float sl = mainL - l, sr = mainR - r;
		djSession_.process(sl, sr, djCross_);
		if (djSession_.cue) cueMix_.l += djSession_.preL, cueMix_.r += djSession_.preR;
		mainL = sl + l, mainR = sr + r;
		if (past) {
			float pl = past_.l - own * l, pr = past_.r - own * r;
			djPast_.process(pl, pr, djCross_);
			past_.l = pl + own * l, past_.r = pr + own * r;
		}
	}
	int djWait_ = 0;
	float djCross_ = 1.f;
	/// (voies, 28/12) The machines heard together on channel `i` (`heard`: their places),
	/// summed, each through its own mute; `on`, `part`: those there. False: none gave a
	/// sample. A machine silent, off or with a broken sound does not stop the others.
	bool readTogether(int i, uint8_t heard, int64_t frame, const MuteAhead& ahead, float& l, float& r, Instrument** on, Part** part, int& many) {
		const core::Registry& reg = core::Registry::get();
		const bool shut = muteHold_[i].was;  // the channel's mute holds the notes too
		bool any = false;
		many = 0;
		l = r = 0.f;
		for (int k = 0; k < chorder::kShare; k++) {
			const uint32_t ref = heard >> k & 1 ? chSeatRef_[i][k].load(std::memory_order_relaxed) : 0u;
			Instrument* m = reg.resolve(ref);
			if (!m)
				continue;
			Part& p = part_[i][k];
			const int bit = i * chorder::kShare + k;
			const bool song = songCut_ >> bit & 1u, honors = m->notesOffHonored(), taken = m->mutedTaken(frame);
			bool cut = cutOf(i, k).getValue() > 0.5f || song;
			if (p.ref != ref) {  // it comes: from silence, or as it was, alone here
				p = Part();
				p.ref = ref;
				p.hold.started = p.ramp.started = true;
				p.hold.was = cut;
				p.ramp.now = p.ramp.target = !cut && aloneRef_[i] == ref ? 1.f : 0.f;
				p.off = cut && honors && !taken;
				m->notesOff.store(p.off || (shut && honors && !taken), std::memory_order_relaxed);
			}
			auto notes = [&](bool off) {
				p.off = off;
				m->notesOff.store(off || (shut && honors && !taken), std::memory_order_relaxed);
			};
			float a = 0.f, b = 0.f;
			if (m->audioLink.read(frame - 1, a, b, true))
				any = true;
			else
				a = b = 0.f;
			if (!Instrument::soundSane(a, b)) {  // (corrlis, S4)
				a = b = 0.f;
				p.brokeAt = frame;
			}
			if (((frame + bit) & 511) == 0 && ((p.brokeAt > 0 && frame - p.brokeAt < 1024) || frame - m->soundBrokeAt.load(std::memory_order_relaxed) < 1024)
			    && now_ >= p.sayAt) {
				p.sayAt = now_ + 8.0;
				say("%s: BROKEN SOUND, CUT   bypass it or reload it", m->pushName());
			}
			// Just before the line where its mute lands: its notes (as a channel's, processMixer).
			if (((ahead.cutShuts | ahead.cutOpens) >> bit & 1u) && ahead.secs <= muteAheadSeconds(i, m)) {
				if (ahead.cutOpens >> bit & 1u)
					cut = song;
				else if (honors && !taken && !p.early) {
					p.early = true;
					m->notesOff.store(true, std::memory_order_relaxed);
				}
			}
			else if (p.early && !cut && !(ahead.cutShuts >> bit & 1u)) {  // taken back
				p.early = false;
				notes(p.off);
			}
			if (cut)
				p.early = false;
			core::mutehold::Hold& h = p.hold;
			h.fadeSec = muteFade_;
			const core::mutehold::Kind kind = (cut == h.was && !h.open) || taken || p.ramp.armed > 0.f || (song && songBassDry_) ? core::mutehold::K_RAMP : muteKindOf(m);
			if (taken) {  // MUTED TAKE: it plays for the taker, shut dry
				if (cut && h.open)
					h.dryAsk = true;
				if (p.off)
					notes(false);
			}
			else if (p.taken && cut && honors)
				notes(true);
			p.taken = taken;
			const core::mutehold::Hold::Out o = h.step(cut, kind, m->noteCount.load(std::memory_order_relaxed), std::max(std::fabs(a), std::fabs(b)), sampleTime_);
			if (o.opened && core::mutehold::holdsNotes(kind))
				notes(true);
			if (o.released)
				notes(false);
			if (o.unfade < 1.f)
				p.ramp.now *= o.unfade;
			if (o.snapShut) {
				p.ramp.now = p.ramp.target = 0.f;
				p.ramp.step = 0.f;
				p.ramp.gliding = false;
				if (!honors)
					notes(false);
			}
			p.gain = p.ramp.next(o.closed ? 0.f : 1.f, sampleTime_) * o.mult * goFade(ref, i);
			a *= p.gain;
			b *= p.gain;
			if (std::fabs(a) + std::fabs(b) > 0.02f)
				partAt_[i][k].store(frame, std::memory_order_relaxed);
			l += a;
			r += b;
			on[many] = m;
			part[many++] = &p;
		}
		aloneRef_[i] = 0;
		return any;
	}
	/// One machine alone on channel `i`, its sample untouched; but the one that moves
	/// (goRef_), and the one the others just left, whose own gain ends its way up.
	void readAlone(int i, uint32_t ref, float& l, float& r) {
		if (ref != aloneRef_[i]) {
			aloneRef_[i] = ref;
			alonePart_[i] = -1;
			for (int k = 0; k < chorder::kShare; k++) {
				Part& p = part_[i][k];
				if (ref && p.ref == ref && p.gain < 1.f) {
					alonePart_[i] = static_cast<int8_t>(k);
					p.ramp.now = p.ramp.target = p.gain;
				}
				p.ref = 0;
			}
		}
		float g = goFade(ref, i);
		if (alonePart_[i] >= 0) {
			const float up = part_[i][alonePart_[i]].ramp.next(1.f, sampleTime_);
			if (up >= 1.f)
				alonePart_[i] = -1;
			g *= up;
		}
		if (g != 1.f) {
			l *= g;
			r *= g;
		}
	}
	/// How a mute of a channel shared sounds: the note ends when all of them can do it,
	/// else the fade of the ones without notes. Those cut already do not count.
	core::mutehold::Kind muteKindOf(Instrument* const* on, Part* const* part, int many) const {
		using namespace core::mutehold;
		bool fade = false, ramp = false, notes = false, honored = false;
		for (int q = 0; q < many; q++) {
			if (part[q] && part[q]->gain == 0.f)
				continue;
			const Kind k = muteKindOf(on[q]);
			(k == K_FADE ? fade : k == K_RAMP ? ramp : k == K_NOTES ? notes : honored) = true;
		}
		return fade ? K_FADE : ramp ? K_RAMP : notes ? K_NOTES : honored ? K_HONORED : K_RAMP;
	}
	/// `frame` is Rack's frame counter: a machine without a cable is read one
	/// sample late (core::AudioLink).
	void processMixer(int64_t frame) {
#ifdef PUSHRACK_APP
		landReplay();  // before the first hit, as in live play
		const bool exportStems = Instrument::exportStems.load(std::memory_order_relaxed) && isPrimary();
#endif
		goStepped_ = false;
		float minusOutL = 0.f, minusOutR = 0.f;  // (2026-11-05) wave 3: RECOLTE's channels (MASTER-RECOLTE)
		float minusFader = 1.f;                  // its fader (core::masterMinusMake)
		float sdInL = 0.f, sdInR = 0.f;  // (lot1512 sounddesign) the inputs from outside (guitar, mic), for the followers
		cueMix_.clear();  // (2026-11-05) wave 3
		float djCueL = 0.f, djCueR = 0.f, djL = 0.f, djR = 0.f;  // CONFLUENCE: its decks in the headphones, its own channels
		float djPast = 0.f;
		const bool dj = isPrimary() && core::DeckBus::get().cue.read(frame - 1, djCueL, djCueR, true);
		bool anySolo = false;
		for (int i = 0; i < kChannels; i++)
			anySolo |= params[soloP(i)].getValue() > 0.5f;
		// (corr2 console, A1; (lot6) both ways) Just before the line where mutes land: the channels it
		// shuts get their machine's notesOff, those it opens get their notes back (core/MuteHold.hpp).
		// `stillArm`: those whose ask still waits (an armed one whose ask was taken back, or the
		// clock stopped, gets its notes back).
		const MuteAhead ahead = mutesAhead();
		uint32_t preArm = 0, stillArm = ahead.shuts;
		// (lot1512 effets) LIVE FX: their clock, BREAK's mute, its notesOff armed in the tick before
		uint32_t liveMute = 0;
		if (liveFx_.any()) {
			liveClock_.step(transport_.running.load(std::memory_order_relaxed), transport_.tick.load(std::memory_order_relaxed),
			                params[BPM_PARAM].getValue(), 1.f / sampleTime_);
			for (int i = 0; i < kChannels && i < livefx::kMaxCh; i++) {
				if (!((liveFx_.active >> i) & 1u))
					continue;
				if (liveFx_.muted(i, liveClock_.beats))
					liveMute |= 1u << i;
				else if (liveFx_.soon(i, liveClock_.beats)) {
					preArm |= 1u << i;
					stillArm |= 1u << i;
				}
			}
			stillArm |= liveMute;
		}
		float mainL = 0.f, mainR = 0.f;
		float sendL[kBuses] = {}, sendR[kBuses] = {};  // (2026-11-20, volume2) the four buses
		// (corr console, A15) CORE MODULABLE: the routes, when there are (none: nothing runs).
		// (corr2 flux F4) a route of a bus setting follows the setting when the TYPE changes (or rests, said).
		const bool cmOn = isPrimary() && coreMod_->run(sampleTime_, params[BPM_PARAM].getValue(), transport_, [this](int ref) { return coreModBase(ref); },
		                                               [this](int ref) { return coreMod_->busRemap(ref, [this](int b) { return bus_.ref(b); }); });
		if (coreMod_->idleNews != coreModIdleSeen_) {
			coreModIdleSeen_ = coreMod_->idleNews;
			char nm[32];
			coreMod_->busRouteName(coreMod_->idleRef, nm, sizeof(nm));
			say("CORE MOD: %s rests (bus TYPE has no such setting)", nm);
		}
		const core::Registry& reg = core::Registry::get();
		// (2026-11-12) The side-chain bus: Core reads the hits in it and publishes
		// them; away from the SC BUS page's defaults it conducts what everybody
		// reads (core::ScConductor); AMOUNT on everything read.
		float hitNow = 0.f;
		if (isPrimary()) {
			core::SidechainBus& sb = core::SidechainBus::get();
			float sr = 1.f / sampleTime_;
			if (scCond_.sr != sr)
				scCond_.setSampleRate(sr);
			core::ScConductor::In in;
			in.raw = sb.raw(frame);
			in.rawLive = sb.anyCell(frame);
			in.chKey = strips_.keys;  // (the levels of the sample before)
			in.running = running_;
			in.beats = beat_;
			in.bpm = params[BPM_PARAM].getValue();
			in.swing = transport_.swing.load(std::memory_order_relaxed);
			in.pattern = core::KickPattern::get().read(frame, static_cast<int64_t>(4.f * sr), in.bits, in.length);
			core::ScConductor::Out so = scCond_.step(bus_.sc, in);
			if (so.hit) {
				sb.strike(frame, so.hitVel);
				hitNow = so.hitVel;
			}
			if (so.conduct)
				sb.conduct(frame, so.env);
			sb.setAmount(frame, bus_.sc.amount);
			scState_.store(scCond_.state, std::memory_order_relaxed);
		}
		strips_.hit = hitNow;
		strips_.keysForBus = bus_.sc.keyChannel() >= 0;
		// DUCK of the strips: the kick FORET publishes (core/Sidechain.hpp).
		float kick = core::SidechainBus::get().read(frame);
		if (!Instrument::soundSane(kick, 0.f))
			kick = 0.f;
		// (2026-11-05) The console aligned while a latent stage is in, its colour.
		strips_.begin(chStrip_, bus_.master.colorIndex());
		// (corr flux F8) The returns summed apart while REC SONG may write a tail too.
		const bool stems = isPrimary() && recorder_.stems() > 0;  // (FIX5)
		const bool past = isPrimary() && past_.begin(core::masterInsert().beside());  // (lot 9) some go past ORAGE
		const bool split = past || stems || (isPrimary() && recGate_.active());
		float retStemL = 0.f, retStemR = 0.f;
		// (corr console, A16) The group buses: the members of a VCA group summed
		// apart (a group that does nothing: none, the master's sum as before, to the bit).
		bool grpOn[core::group::kGroups] = {false, false, false};
		bool grpAny = false;
		if (!group_.isDefault()) {
			group_.members(vca_.of, kChannels);
			for (int k = 0; k < core::group::kGroups; k++)
				grpAny |= grpOn[k] = !group_.g[k].neutral();
		}
		float grpL[core::group::kGroups] = {0.f, 0.f, 0.f}, grpR[core::group::kGroups] = {0.f, 0.f, 0.f};
		for (int i = 0; i < kChannels; i++) {
			chStem_[i][0] = chStem_[i][1] = 0.f;
			const bool jacks = i < kInChannels;  // (volume2) channels 9-16 have none
			bool cabled = jacks && (inputs[IN_L_INPUT + i].isConnected() || inputs[IN_R_INPUT + i].isConnected());
			// The handle resolves to nothing once the module left the rack, even
			// if the widget has not looked again yet.
			uint64_t link = chLink_[i].load(std::memory_order_relaxed);
			Instrument* src = reg.resolve(static_cast<core::Registry::Ref>(link >> 1));
			bool internal = (link & 1u) != 0;
			// (voies) The machines of the channel: one (`src`), or those that share it (`src`: in front).
			const uint8_t heard = cabled ? 0 : chHeard_[i].load(std::memory_order_acquire);
			Instrument* on[chorder::kShare] = {src};
			Part* part[chorder::kShare] = {};
			int many = src ? 1 : 0;
			float l = 0.f, r = 0.f;
			if (cabled) {
				l = inputs[IN_L_INPUT + i].getVoltageSum();
				r = inputs[IN_R_INPUT + i].isConnected() ? inputs[IN_R_INPUT + i].getVoltageSum() : l;
				inputIn(i, l, r, 1.f / sampleTime_);  // (lot 0812H entree) IN GAIN, the peak, the clip, the tuner's ring
				if (chExternal(i)) {  // (lot1512 sounddesign) VB_INPUT
					sdInL += l;
					sdInR += r;
				}
			}
			// A machine with no cable in its outputs: its audio comes by itself.
			else if ((heard ? !readTogether(i, heard, frame, ahead, l, r, on, part, many) : (!src || !internal || !src->audioLink.read(frame - 1, l, r, true)))
#ifdef PUSHRACK_APP
			         && !appcore::audioFed(this, i)  // an audio track of the arrangement alone there
#endif
			) {
				if (jacks) {
					outputs[DIRECT_L_OUTPUT + i].setVoltage(0.f);
					outputs[DIRECT_R_OUTPUT + i].setVoltage(0.f);
				}
				meter_[i].decay();  // nothing comes in: the meter falls, it does not freeze
				strips_.feedKey(i, 0.f, 0.f);  // (2026-11-12) its DUCK+ key falls too
				continue;
			}
			if (heard) {
				if (!src && many)
					src = on[0];  // the one in front just left the rack
			}
			else
				readAlone(i, cabled ? 0u : static_cast<uint32_t>(link >> 1), l, r);
#ifdef PUSHRACK_APP
			appcore::audioAdd(this, i, frame, l, r);
#endif
			// (corrlis, S4) A NaN or an infinity stops here: the other channels go on,
			// the display names the machine (which may have stopped its own already).
			if (!Instrument::soundSane(l, r)) {
				l = r = 0.f;
				brokeAt_[i] = frame;
			}
			if (((frame + i) & 511) == 0 && ((brokeAt_[i] > 0 && frame - brokeAt_[i] < 1024) || (src && !heard && frame - src->soundBrokeAt.load(std::memory_order_relaxed) < 1024))
			    && now_ >= brokeSayAt_[i]) {
				brokeSayAt_[i] = now_ + 8.0;
				if (src && !heard)
					say("%s: BROKEN SOUND, CUT   bypass it or reload it", src->pushName());
				else
					say("CHANNEL %d: BROKEN SOUND, CUT", i + 1);
			}
			// An instrument's "Space" encoder drives its channel's send A (voies: the one in front).
			if (src) {
				float space = src->spaceSend.load(std::memory_order_relaxed);
				if (space >= 0.f)
					params[sendP(0, i)].setValue(space);
			}
			// The direct outputs, before the fader: with a cable in one of them the
			// channel is somebody else's to mix, and leaves this one.
			if (jacks) {
				outputs[DIRECT_L_OUTPUT + i].setVoltage(l);
				outputs[DIRECT_R_OUTPUT + i].setVoltage(r);
			}
			cueMix_.feed(cue_, i, l, r);  // (2026-11-05) wave 3: the cue, before the fader, the mute and the solo
			if (i < core::kTapChannels && isPrimary() && core::channelTapWanted(i, false, frame))
				core::channelTap(i, false).write(frame, l, r, false);  // (lot 1212 jointures) CH n IN (muted too)
			// (lot 0812E dormir) Its machine told whether this channel hears it
			// (Instrument::nobodyHears: BRUME sleeps unheard).
			auto tell = [&](bool quiet) {
				for (int q = 0; q < many && !cabled && internal; q++)
					(quiet || (part[q] && part[q]->gain == 0.f) ? on[q]->coreQuietAt : on[q]->coreHeardAt).store(frame, std::memory_order_relaxed);
			};
			if (directOut(i)) {
				tell(false);
				meter_[i].decay();
				strips_.feedKey(i, 0.f, 0.f);  // (2026-11-12) not in this mix: no key
				continue;
			}
			const bool leftOut = anySolo && params[soloP(i)].getValue() < 0.5f;  // by a solo
			bool muted = params[muteP(i)].getValue() > 0.5f || leftOut;
			bool live = (liveMute >> i) & 1u;  // (lot1512 effets) LIVE FX BREAK
			// (voies) What the mute of the channel asks of its machines: their notes held
			// or given back, but to the one its own mute holds.
			bool honors = false, taken = false;
			for (int q = 0; q < many; q++) {
				honors = honors || on[q]->notesOffHonored();
				// (lot1512 resample, nuit) MUTED TAKE (Instrument::mutedTakeAt): a machine
				// taken by RECOLTE / GRAINE with their flag on plays on muted, its channel
				// shut dry. No flag on: false, the mute of before.
				taken = taken || on[q]->mutedTaken(frame);
			}
			auto notes = [&](bool off) {
				for (int q = 0; q < many; q++)
					if (!off || on[q]->notesOffHonored())
						on[q]->notesOff.store(off || (part[q] && part[q]->off), std::memory_order_relaxed);
			};
			// (lot6) The line that opens it is near: open, so that the note on the 1 plays, whole.
			// GLIDE: the notes alone, the channel fades in from the line.
			bool notesBack = false;
			if (live || (((ahead.shuts | ahead.opens) >> i) & 1u)) {
				float early = muteAheadSeconds(i, src);
				for (int q = 0; heard && q < many; q++)
					early = std::max(early, muteAheadSeconds(i, on[q]));
				if (((ahead.shuts >> i) & 1u) && ahead.secs <= early)
					preArm |= 1u << i;
				if (((ahead.opens >> i) & 1u) && ahead.secs <= early) {
					notesBack = glide_ > 0;
					muted = notesBack;
				}
				if (live && liveFx_.breakLeft(i, liveClock_.beats) * 60.0 / std::max(20.f, params[BPM_PARAM].value) <= early)
					live = false;
			}
			muted = muted || live || ((songBass_ >> i) & 1u);  // (lot 1212 jointures) SENTIER's section: the bass out
			// (corr console, A1) The musical mute (core/MuteHold.hpp): muted, the
			// channel is still heard until its machine starts a new note (or falls
			// silent); the dry cut, a cable, a drone: the ramp of before. GLIDE: its fade.
			core::mutehold::Hold& mh = muteHold_[i];
			mh.fadeSec = muteFade_;  // (corr2 console, A3)
			// (corr2 console, A1) notesOff armed in the last tick before the line
			// of a mute that waits (the note on the 1 never starts), taken off
			// when the ask is taken back.
			if (!taken && (preArm >> i & 1u) && !(notesPreArm_ >> i & 1u) && honors) {
				notes(true);
				notesPreArm_ |= 1u << i;
			}
			else if ((notesPreArm_ >> i & 1u) && !(stillArm >> i & 1u) && !muted) {
				notes(false);
				notesPreArm_ &= ~(1u << i);
			}
			if (muted)
				notesPreArm_ &= ~(1u << i);
			if (!taken && (notesBack || ((notesOpen_ >> i) & 1u)) && honors) {  // (lot6) GLIDE
				if (notesBack != (((notesOpen_ >> i) & 1u) != 0)) {
					notes(muted && !notesBack);
					notesOpen_ ^= 1u << i;
				}
			}
			core::mutehold::Kind mk = (muted == mh.was && !mh.open) || ramp_[i].armed > 0.f || (songBassDry_ && ((songBass_ >> i) & 1u)) ? core::mutehold::K_RAMP : heard ? muteKindOf(on, part, many) : muteKindOf(src);  // (looked up at the edge only; (corr2 genres, N9) SENTIER's dry cut)
			{  // (lot1512 resample, nuit) MUTED TAKE (core/MuteHold.hpp mutedTake): never taken, untouched
				const bool wasTaken = (takenWas_ >> i) & 1u;
				if (taken || wasTaken) {
					const int no = core::mutehold::mutedTake(taken, wasTaken, muted, honors, mh, mk);
					if (no >= 0)
						notes(no == 1);
					if (taken)
						notesPreArm_ &= ~(1u << i);
					takenWas_ = taken ? takenWas_ | (1u << i) : takenWas_ & ~(1u << i);
				}
			}
			// (29/12) Left out by a solo: silent at once, not at the end of its note.
			if (leftOut && muted) {
				if (!((soloOut_ >> i) & 1u) && ramp_[i].gliding)
					ramp_[i].unglide();  // a GLIDE under way: its rest in 5 ms
				core::mutehold::soloCut(mh);
			}
			soloOut_ = leftOut ? soloOut_ | (1u << i) : soloOut_ & ~(1u << i);
			uint32_t started = 0;
			for (int q = 0; q < many; q++)
				started += on[q]->noteCount.load(std::memory_order_relaxed);
			core::mutehold::Hold::Out mo = mh.step(muted, mk, started, std::max(std::fabs(l), std::fabs(r)), sampleTime_);
			if (mo.opened && core::mutehold::holdsNotes(mk))
				notes(true);
			if (mo.released)
				notes(false);
			if (mo.unfade < 1.f)
				ramp_[i].now *= mo.unfade;
			if (mo.snapShut) {
				ramp_[i].now = ramp_[i].target = 0.f;
				ramp_[i].step = 0.f;
				ramp_[i].gliding = false;
				// (corr2 console, A1) an honoring machine keeps notesOff until the
				// unmute (contract 1); the others as before.
				for (int q = 0; q < many; q++)
					if (!on[q]->notesOffHonored())
						on[q]->notesOff.store(false, std::memory_order_relaxed);
			}
			// (2026-11-05) Every level and mute moves in 5 ms (no click), or over
			// GLIDE (core/LiveCore.hpp): a muted channel is heard until it is down.
			float gain = ramp_[i].next(mo.closed ? 0.f : faderGain(params[levelP(i)].getValue()) * (1.f + boost_[i])  // +6 dB max
			                                                * vca_.gainOf(i),  // (lot 1212 jointures) its VCA group
			                           sampleTime_) * mo.mult;
#ifdef PUSHRACK_APP
			if (exportStems && !cabled && internal)
				for (int q = 0; q < many; ++q) on[q]->exportGain[frame & 63] = {frame, 0.f, 0.f};
#endif
			tell(ramp_[i].silent() && !cue_.cued(i));
			// (corr2 console, A10) a PRE send goes on with the fader down (not muted)
			if (ramp_[i].silent() && !volume::sendKeepsOn(sendPre_[i], mo.closed, preRamp_[i].silent())) {
				meter_[i].decay();
				strips_.feedKey(i, 0.f, 0.f);  // (2026-11-12) B1: a muted key no longer freezes
				continue;
			}
			// The strip of the channel (machines/clairiere/Strip.hpp): at rest
			// it is skipped, the sample is untouched.
			// (2026-11-05) Its level is a key of DUCK+ (another channel ducks under it).
			// (2026-11-12) Muted (or not in the solo): no key from the first sample.
			strips_.feedKey(i, muted ? 0.f : l, muted ? 0.f : r);
			core::Insert& ins = *chIns_[i];  // (2026-11-12) PRE: before the strip
			ins.liveInput = cabled && chExternal(i);  // (corr console, A11) GTR AMP: a guitar as is, a machine trimmed
			if (ins.chain)
				ins.chain->liveInput = ins.liveInput;
			ins.pre(l, r);
			if (!strips_.idle(i, chStrip_[i]))
				strips_.process(i, chStrip_[i], kick, l, r);
			ins.post(l, r);  // POST: after it, before the fader (it moves the fades: every sample)
			clairiere::widen(chStrip_[i].width, l, r);  // (2026-11-19, REANALYSE4 console) WIDTH (0: untouched)
			if (!Instrument::soundSane(l, r)) {  // (corrlis, S4) the strip or the insert itself: from rest again
				l = r = 0.f;
				brokeAt_[i] = frame;
				strips_.ch[i].setSampleRate(1.f / sampleTime_);
			}
			if (i < core::kTapChannels && isPrimary() && core::channelTapWanted(i, true, frame))
				core::channelTap(i, true).write(frame, l, r, false);  // (lot 1212 jointures) CH n FX: before the fader
			// (2026-11-12) DUCK 1/4: the kick ducking itself (its own FORET under
			// FORET's kick), a channel ducked twice (its machine reports a duck too).
			if (chStrip_[i].duck > 0.f && src && (frame & 63) == 0) {
				const core::SidechainBus& sb = core::SidechainBus::get();
				int dsrc = static_cast<int>(std::lround(chStrip_[i].dSource));
				bool self = false, twice = false;
				for (int q = 0; q < many; q++) {
					self = self || ((dsrc == 0 || dsrc == clairiere::kDuckHit) && sb.publishes(on[q]->id, frame));
					twice = twice || sb.duckOf(on[q]->id, frame) > 0.f;
				}
				duckFlags_[i].store(static_cast<uint8_t>((self ? 1 : 0) | (twice ? 2 : 0)), std::memory_order_relaxed);
			}
			else if (chStrip_[i].duck <= 0.f)
				duckFlags_[i].store(0, std::memory_order_relaxed);
			float pan = params[panP(i)].getValue();
			// (2026-11-20, perf) The pan's cos / sin kept while the pan stays
			// (MinGW's sincosf is x87: 16 channels at every sample).
			if (!panSet_[i] || pan != panSeen_[i]) {
				panSet_[i] = true;
				panSeen_[i] = pan;
				float a = (pan + 1.f) * 0.25f * static_cast<float>(M_PI);
				panCos_[i] = std::cos(a);
				panSin_[i] = std::sin(a);
			}
			float gl = panCos_[i] * gain * 1.4142f;
			float gr = panSin_[i] * gain * 1.4142f;
#ifdef PUSHRACK_APP
			if (exportStems && !cabled && internal)
				for (int q = 0; q < many; ++q) {
					const float g = part[q] ? part[q]->gain : 1.f;
					on[q]->exportGain[frame & 63] = {frame, gl * g, gr * g};
				}
#endif
			const float preL = l, preR = r;  // (corr2 console, A10) before the fader
			l *= gl;
			r *= gr;
			if (voiceFx_.ch == i) {  // (lot 1212 jointures) VOICE FX: this channel only, after its fader
				float tl, tr;
				// (corr console, A8) STUT on the grid while the clock runs
				bool run = transport_.running.load(std::memory_order_relaxed);
				voiceClock_.step(run, transport_.tick.load(std::memory_order_relaxed), params[BPM_PARAM].getValue(), 1.f / sampleTime_);
				voiceFx_.process(l, r, tl, tr, params[BPM_PARAM].getValue(), 1.f / sampleTime_, run ? voiceClock_.beats : -1.0);
				sendL[1] += tl;  // THROW: into bus B (the echo)
				sendR[1] += tr;
				sendL[0] += voiceFx_.taL;  // (corr console, A9) THROW A: into bus A (the reverb)
				sendR[0] += voiceFx_.taR;
			}
			if (i < livefx::kMaxCh && ((liveFx_.active >> i) & 1u)) {  // (lot1512 effets) LIVE FX: after its fader
				float tl, tr;
				liveFx_.process(i, l, r, tl, tr, liveClock_.beats, gl, gr, 1.f / sampleTime_);
				sendL[1] += tl;  // THROW: into bus B (the echo)
				sendR[1] += tr;
			}
			if (const int gk = grpAny ? group_.acting(i, grpOn) : -1; gk >= 0) {  // (corr console, A16)
				grpL[gk] += l;
				grpR[gk] += r;
				if (past)
					past_.member(gk, i, l, r);
			}
			else {
				mainL += l;
				mainR += r;
				if (past)
					past_.add(i, l, r);
			}
			if (stems) {
				chStem_[i][0] = l;
				chStem_[i][1] = r;
			}
			bool loops = false, decks = false;  // (voies) on a channel shared: the whole channel (one sound after its strip)
			for (int q = 0; q < many; q++) {
				loops = loops || on[q]->model == modelRecolte;
				decks = decks || on[q]->model == modelConfluence;
			}
			if (loops) {  // (2026-11-05) wave 3: not in MASTER-RECOLTE
				minusOutL += l;
				minusOutR += r;
				minusFader = faderGain(params[levelP(i)].getValue()) * (1.f + boost_[i]);
			}
			if (dj && decks) djL += l, djR += r, djPast = past ? past_.part(i) : 0.f;
			float peak = std::max(std::fabs(l), std::fabs(r)) * 0.2f;
			meter_[i].feed(peak);
#ifdef PUSHRACK_APP
			chSum_[i] += l * l + r * r;
			chTop_[i] = std::max(chTop_[i], 5.f * peak);
#endif
			if (volume::sendsPlain(sendPre_[i], sendMute_[i], sendG_[i])) {
				for (int b = 0; b < kBuses; b++) {
					float sv = params[sendP(b, i)].getValue();
					if (cmOn)
						sv = coreMod_->value(core::coremod::sendRef(i, b), sv);  // (corr console, A15)
					if (sv > 0.f) {
						sendL[b] += l * sv;
						sendR[b] += r * sv;
					}
				}
			}
			else {  // (corr2 console, A10) PRE sends, muted sends
				float pg = 0.f;
				if (sendPre_[i])
					pg = preRamp_[i].next(mo.closed ? 0.f : 1.f, sampleTime_) * mo.mult * 1.4142f;
				for (int b = 0; b < kBuses && b < 4; b++) {
					const float g = volume::sendGainStep(sendG_[i][b], sendMute_[i] >> b & 1u, sampleTime_);
					float sv = params[sendP(b, i)].getValue();
					if (cmOn)
						sv = coreMod_->value(core::coremod::sendRef(i, b), sv);
					volume::sendAdd(sendPre_[i] >> b & 1u, sv, g, preL, preR, panCos_[i], panSin_[i], pg, l, r, sendL[b], sendR[b]);
				}
			}
			// (2026-11-05) Its elements' own sends (a track, a layer, a voice:
			// core::Instrument::shareSends), after the channel's fader.
			// (2026-11-12) MASTER+ EL SENDS on STRIP (a new Core): through what the
			// channel's strip does to its balance too (its cuts, its DJ filter,
			// its duck: clairiere::SendShaper); FADER (a patch of before): as before.
			if (src) {
				bool shape = bus_.out.sendsThroughStrip();
				if (shape && shaperSr_ != 1.f / sampleTime_) {
					shaperSr_ = 1.f / sampleTime_;
					for (auto& pair : sendShape_)
						for (clairiere::SendShaper& sh : pair)
							sh.setSampleRate(shaperSr_);
				}
				float dg = strips_.ch[i].duckGain;
				float el, er;
				for (int b = 0; b < kBuses; b++) {
					bool got = false;
					el = er = 0.f;
					for (int q = 0; q < many; q++) {  // (voies) each machine's, through its own mute
						core::AudioLink* links[kBuses] = {&on[q]->fxSendA, &on[q]->fxSendB, &on[q]->fxSendC, &on[q]->fxSendD};
						float a, c;
						if (!links[b]->read(frame - 1, a, c))
							continue;
						if (part[q]) {
							a *= part[q]->gain;
							c *= part[q]->gain;
						}
						el = got ? el + a : a;
						er = got ? er + c : c;
						got = true;
					}
					if (got) {
						if (shape)
							sendShape_[i][b].process(chStrip_[i], dg, el, er);
						if (!Instrument::soundSane(el, er)) {  // (corrlis, S4)
							el = er = 0.f;
							shaperSr_ = 0.f;  // (their filters from rest at the next sample)
						}
						sendL[b] += el * gain;
						sendR[b] += er * gain;
						if (std::fabs(el) + std::fabs(er) > 1e-5f)  // (2026-11-22, console) Volume's "+"
							elSendAt_[i][b] = frame;
					}
				}
			}
		}
#ifdef PUSHRACK_APP
		if ((frame & 63) == 0)
			mixerLook();
		if ((frame & 511) == 32)
			pageMixLook();
#endif
		for (int k = 0; grpAny && k < core::group::kGroups; k++)  // (corr console, A16) a group: insert PRE, COMP, insert POST
			if (grpOn[k]) {
				group_.g[k].process(grpL[k], grpR[k]);
				mainL += grpL[k];
				mainR += grpR[k];
				if (past) {
					const core::group::GroupBus& g = group_.g[k];
					past_.group(k, g.set.mask, (g.set.comp > 0.f ? g.glue.grGain * g.glue.makeup : 1.f) * g.gainNow, grpL[k], grpR[k]);
				}
			}
		// (2026-11-20, volume2) The four returns, A-D.
		float ret[kBuses];
		for (int b = 0; b < kBuses; b++)
			ret[b] = faderGain(cmOn ? coreMod_->value(core::coremod::retRef(b), params[retP(b)].getValue()) : params[retP(b)].getValue());
		// (2026-11-12) SC BUS RET A / RET B (volume2: and C, D): the returns dip
		// under the bus (the tails out of the kick's way); 0 = as before.
		{
			const float depth[kBuses] = {bus_.sc.retA, bus_.sc.retB, bus_.retDuck[0], bus_.retDuck[1]};
			for (int b = 0; b < kBuses; b++) {
				core::dyn::Duck& d = retDuck_[b];
				if (depth[b] <= 0.f && d.gainNow >= 1.f)
					continue;
				if (d.sr * sampleTime_ < 0.999f || d.sr * sampleTime_ > 1.001f)
					d.setSampleRate(1.f / sampleTime_);
				core::dyn::DuckSet ds;
				ds.depth = depth[b];
				ds.attackMs = 2.f;
				ds.releaseMs = 120.f;
				float g = d.process(ds, kick);
				if (depth[b] <= 0.f && d.env < 1e-4f) {
					d.reset();
					g = 1.f;
				}
				ret[b] *= g;
			}
		}
		// (lot1512 resample) BUS A-D as a source (core/ChannelTap.hpp busTap): each
		// return before its fader and duck, summed only while somebody reads it.
		float busTapL[kBuses] = {}, busTapR[kBuses] = {};
		const bool busTapOn = isPrimary() && core::anyBusTapWanted(frame);
		for (int b = 0; b < kBuses; b++) {
			if (!returnCabled(b))
				continue;
			if (busTapOn) {
				busTapL[b] += inputs[retInL(b)].getVoltageSum();
				busTapR[b] += inputs[retInR(b)].getVoltageSum();
			}
			float rl = inputs[retInL(b)].getVoltageSum() * ret[b], rr = inputs[retInR(b)].getVoltageSum() * ret[b];
			mainL += rl;
			mainR += rr;
			if (split) {
				retStemL += rl;
				retStemR += rr;
			}
		}
		// The send buses without a cable (core/SendBus.hpp): an effect declared
		// on bus x gets Send x and its return comes back at Return x. No effect
		// there: nothing is added.
		if (isPrimary()) {
			const float bpm = params[BPM_PARAM].getValue();
			modBusPrepare();  // (2026-11-23, plateau) which bus carries the rack's Plateau / Chronoblob 2
			for (int b = 0; b < core::kSendBuses; b++) {
				// (lot1512 sounddesign) what this bus returns, for the followers (VB_BUSA..D), whatever path ends it
				struct BusTap {
					float &l, &r;
					float l0, r0;
					int b;
					int64_t who, frame;
					~BusTap() {
						if (b < 4)
							core::VoiceBus::get().write(core::VB_BUSA + b, who, frame, l - l0, r - r0);
					}
				} busTap{mainL, mainR, mainL, mainR, b, id, frame};
				core::SendBus& bus = core::sendBus(b);
				core::sfx::BusFx* fx = bfx_[b].get();
				// (2026-11-17) Stop again, the clock stopped: the returns' tails go (flushFx()).
				float fxg = fx ? fx->fx.flushStep(sampleTime_) : 1.f;
				float rg = ret[b] * fxg;
				bus.post(frame, sendL[b], sendR[b]);
				float bl, br;
				if (bus.collect(frame, bl, br)) {
					if (!Instrument::soundSane(bl, br))  // (corrlis, S4) the effect on the bus
						bl = br = 0.f;
					if (busTapOn) {
						busTapL[b] += bl * fxg;
						busTapR[b] += br * fxg;
					}
					mainL += bl * rg;
					mainR += br * rg;
					if (split) {
						retStemL += bl * rg;
						retStemR += br * rg;
					}
				}
				// (2026-11-05) Core's own effect of the bus: unless an ORAGE is
				// declared on it, or a cable brings the hand's own effect back.
				core::sfx::BusRef ref = bus_.ref(b);
				bool on = core::sfx::busType(ref) != 0;
				bool run = fx && (on || fx->leaving()) && !returnCabled(b) && bus.owner() < 0;
				// (2026-11-23, plateau) A module of the rack on this bus (core/ModuleBus.hpp).
				bool carry = modCarries(b);
				sfxRunning_[b].store(run, std::memory_order_relaxed);
				if (!run && !carry) {
					// (2026-11-13, r1) No tail meanwhile; a big memory left is given back.
					if (fx)
						fx->rest(ref.family(), sampleTime_);
					continue;
				}
				float il = sendL[b], ir = sendR[b];
				// (2026-11-12) MASTER+ RV LOCUT before bus A, (2026-11-13) EC LOCUT
				// before bus B (OFF: as before).
				if (b == 0)
					revLowCut_.process(bus_.out.revLowCutHz(), 1.f / sampleTime_, il, ir);
				else if (b == 1)
					echoLowCut_.process(bus_.out.echoLowCutHz(), 1.f / sampleTime_, il, ir);
				if (carry) {
					float ml, mr;
					modBusAt(b, il, ir, ml, mr);
					if (!Instrument::soundSane(ml, mr))  // (corrlis, S4)
						ml = mr = 0.f;
					if (busTapOn) {
						busTapL[b] += ml * fxg;
						busTapR[b] += mr * fxg;
					}
					mainL += ml * rg;
					mainR += mr * rg;
					if (split) {
						retStemL += ml * rg;
						retStemR += mr * rg;
					}
				}
				if (!run) {
					if (fx)
						fx->rest(ref.family(), sampleTime_);
					continue;
				}
				float fl, fr;
				fx->follow(1.f / sampleTime_);
				fx->fx.reverb.a4.bpm = bpm;  // (2026-11-18, SONS4) REVERSE on the tempo
				fx->process(cmOn ? busPlayed(b) : ref, bpm, beat_, il, ir, fl, fr);  // (corr console, A15) a route: a copy
				if (!Instrument::soundSane(fl, fr)) {  // (corrlis, S4) its memories emptied, it comes back
					fl = fr = 0.f;
					fx->fx.flush();
					fx->grains.reset();
					fx->chorus.reset();
				}
				if (busTapOn) {
					busTapL[b] += fl * fxg;
					busTapR[b] += fr * fxg;
				}
				mainL += fl * rg;
				mainR += fr * rg;
				if (split) {
					retStemL += fl * rg;
					retStemR += fr * rg;
				}
			}
		}
		if (busTapOn)  // (lot1512 resample)
			for (int b = 0; b < kBuses; b++)
				if (core::busTapWanted(b, frame))
					core::busTap(b).write(frame, busTapL[b], busTapR[b], false);
		if (past)  // (lot 9) the returns, a part like a channel
			past_.add(core::MasterInsert::kReturns, retStemL, retStemR);
		if (dj) djSession(djL, djR, djPast, past, mainL, mainR);
		else djOn_ = false;
		// (2026-11-05) wave 3: MASTER-RECOLTE (core/MasterMinus.hpp), RECOLTE's
		// source without its own loops: the sum so far without its channels.
		if (isPrimary()) {
			float mg = faderGain(params[MASTER_PARAM].getValue());
			core::masterMinus().write(frame, (mainL - minusOutL) * mg, (mainR - minusOutR) * mg, false);
			core::masterMinusMake().store(math::clamp(1.f / std::max(minusFader * mg, 0.25f), 1.f, 4.f), std::memory_order_relaxed);
		}
		// (corr flux F8) REC SONG's tail: the dry (the channels without the returns), in the master's volts.
		float recDryPeak = 0.f;
		if (split && recGate_.state == songrec::Gate::TAIL)
			recDryPeak = std::max(std::fabs(mainL - retStemL), std::fabs(mainR - retStemR)) * faderGain(params[MASTER_PARAM].getValue());
		// (2026-11-05) The master bus: its glue, the sum's saturation, the
		// console's crosstalk (all off by default: the master as before).
		const clairiere::MasterSet& mb = bus_.master;
		if (masterGlue_.sr * sampleTime_ < 0.999f || masterGlue_.sr * sampleTime_ > 1.001f) {
			masterGlue_.setSampleRate(1.f / sampleTime_);  // (nothing allocated)
			masterXone_.setSampleRate(1.f / sampleTime_);
			insertFade_.setSampleRate(1.f / sampleTime_);
			past_.setSampleRate(1.f / sampleTime_);
			pastXone_.setSampleRate(1.f / sampleTime_);
		}
		if (mb.glue > 0.f) {
			core::dyn::GlueSet gs = mb.glueSet();
			masterGlue_.process(gs, mainL, mainR);
			if (past)
				past_.scale(1.f + math::clamp(gs.mix, 0.f, 1.f) * (masterGlue_.grGain * masterGlue_.makeup - 1.f));
		}
		else
			masterGlue_.reductionDb = 0.f;
		// SAT comes in and goes out in 10 ms.
		if (mb.sat > 0.f)
			masterSatG_ = std::min(1.f, masterSatG_ + 100.f * sampleTime_);
		else
			masterSatG_ = std::max(0.f, masterSatG_ - 100.f * sampleTime_);
		if (masterSatG_ > 0.f) {
			float d = 0.02f + 0.13f * mb.sat;
			float sl = masterSat_[0].process(mainL, d, 0.03f), sr = masterSat_[1].process(mainR, d, 0.03f);
			mainL += masterSatG_ * (sl - mainL);
			mainR += masterSatG_ * (sr - mainR);
		}
		else {
			masterSat_[0].reset();
			masterSat_[1].reset();
		}
		if (mb.colorIndex() != clairiere::COLOR_OFF) {
			float xl = mainL, xr = mainR;
			mainL = xl + 0.0018f * xr;  // about -55 dB of each side in the other
			mainR = xr + 0.0018f * xl;
		}
		// (lot 2412) XONE: a DJ table's filter on the whole; fully open it is not there.
		{
			const ins25::XoneSet xs = bus_.xone.set();
			if (past && past_.fresh)
				pastXone_.reset();
			if (!masterXone_.open(xs)) {
				masterXone_.process(xs, mainL, mainR, beat_);
				if (past)
					pastXone_.process(xs, past_.l, past_.r, beat_);
			}
		}
		float master = faderGain(params[MASTER_PARAM].getValue());
		float outL = mainL * master, outR = mainR * master;
		float hot = std::max(std::fabs(outL), std::fabs(outR));  // (2026-11-05) what goes into ORAGE / ECORCE
		// A Push ORAGE as master insert, no cable (core/MasterInsert.hpp); none: untouched.
		// A Push ECORCE takes the place after it (or alone), the same way.
		// (2026-11-05) A change of what plays fades in 15 ms (no click, no jump).
		int masterSrc = 0;
		if (isPrimary()) {
			float rawL = outL, rawR = outR;
			if (past) {  // (lot 9) what goes past ORAGE, beside the master
				past_.scale(master);
				if (Instrument::soundSane(past_.l, past_.r))
					core::masterInsert().putSide(frame, past_.l, past_.r);
			}
			int src = core::masterInsert().apply(frame, outL, outR);
			if (!Instrument::soundSane(outL, outR))  // (corrlis, S4) ORAGE or ECORCE broken: the rack without it
				outL = rawL, outR = rawR;
			insertFade_.process(src, rawL, rawR, outL, outR);
			masterSrc = src;
		}
		// (FIX2) The rack without ECORCE was 6 to 9 dB under a finished track:
		// +4 dB when no ECORCE masters it (core/RackLevel.hpp).
		// (lot 0812) An ECORCE on BYPASS (every stage out) in the post place passes
		// the sound through: the makeup stays (it cut 4 dB from the rack).
		bool ecorceMasters = masterSrc == 2 && core::masterInsert().postMasters();
		masterChain_ = masterSrc != 2 ? 0 : (ecorceMasters ? 1 : 2);
		rackMakeup_.process(outL, outR, ecorceMasters, bus_.out.ceilingOn(), 1.f / sampleTime_);
		// (2026-11-19, REANALYSE4 console) LOUD: the trim MATCH found, before CEILING.
		loud_.process(outL, outR, 1.f / sampleTime_, bus_.out.ceilingOn());  // (v10) a trim that raises only under the CEILING
		// (2026-11-12) MASTER+ CEILING: ECORCE's true-peak limiter at the very end
		// (a new Core: -1 dBTP; a patch of before: OFF, not in the path at all).
		// (v10 console) Crossfaded over 5 ms (a dip to silence before); turned
		// off, it stays while the LOUD trim comes down (12.5 V for half a second).
		ceiling_.process(bus_.out.ceilingOn(), loud_.raises(), bus_.out.ceilingVolts(), bus_.out.release(), outL, outR, 1.f / sampleTime_);
		if (isPrimary() && (frame & 63) == 0) {
			core::MasterInsert& mi = core::masterInsert();
			mi.late.store((masterSrc == 2 ? (mi.owner() >= 0 ? core::MasterInsert::kLatencyBoth : core::MasterInsert::kLatency) + mi.postLate.load(std::memory_order_relaxed) : masterSrc ? core::MasterInsert::kLatency : 0)
			              + (ceiling_.w > 0.f ? ceiling_.lim.latency() : 0), std::memory_order_relaxed);
		}
		// (2026-11-05) The master seen: its peak (10 V = 0 dB), and a clip (the
		// output, or the mix pushed into the inserts, above 10 V) blinks Master.
		if (isPrimary()) {  // (lot 0812C live) PANIC: the very end, after ORAGE, ECORCE, CEILING
			const float pg = panicGate();
			outL *= pg;
			outR *= pg;
		}
		float peak = std::max(std::fabs(outL), std::fabs(outR));
		masterMeter_.feed(peak);
		if (peak > 10.f || hot > 10.f)
			clipUntil_ = now_ + kNoticeSeconds;
		float heardL = outL, heardR = outR;  // (lot 1212 jointures) REF B: the reference instead (the files keep the rack)
		if (isPrimary() && (refView_.load(std::memory_order_relaxed) || refMix_ > 0.f))
			refProcess(outL, outR, heardL, heardR);
		outputs[MAIN_L_OUTPUT].setVoltage(heardL);
		outputs[MAIN_R_OUTPUT].setVoltage(heardR);
		if (isPrimary()) {  // (lot1512 sounddesign) the master and the inputs, for the followers (no cable)
			core::VoiceBus::get().write(core::VB_MASTER, id, frame, outL, outR);
			core::VoiceBus::get().write(core::VB_INPUT, id, frame, sdInL, sdInR);
		}
		// (lot 1212 jointures) REC SONG / BOUNCE: the frames between their bar lines only.
		bool recWrite = true;
		float recGain = 1.f;  // (corr flux F8) the fade before the tail's cap (the file only)
		if (recGate_.active() && isPrimary()) {
			// (corr flux F8) the tail: the dry heard apart (a drone: 8 s, in a fade)
			const songrec::Gate::Step gs = recGate_.stepBus(transport_.tick.load(std::memory_order_relaxed), running_, peak, recDryPeak, sampleTime_);
			recWrite = gs.write;
			recGain = gs.gain;
			if (gs.stopClock)
				recStopClock_ = true;
			if (gs.stop) {
				recorder_.askStop();
				recSongMode_ = false;
				say("REC: the file is done   user folder > PushRack > recordings");
			}
		}
		if (recWrite && stems) {  // (FIX5) the stems' frame, in the order they were named
			int nst = recorder_.stems();
			for (int k = 0; k < nst; k++) {
				int ch = stemCh_[k];
				stemFrame_[2 * k] = (ch < 0 ? retStemL : chStem_[ch][0]) * recGain;
				stemFrame_[2 * k + 1] = (ch < 0 ? retStemR : chStem_[ch][1]) * recGain;
			}
			recorder_.push(outL * recGain, outR * recGain, stemFrame_);
		}
		else if (recWrite && isPrimary())
			recorder_.push(outL * recGain, outR * recGain);  // (2026-11-05) wave 3: the set to WAV (a lock-free ring)
		if (isPrimary())
			skipBack_.push(outL, outR);  // (lot 1212 jointures) SKIP BACK (off: one flag read)
		// (2026-11-05) wave 3: CUE L/R, the cue blended with what the room hears.
		if (outputs[CUE_L_OUTPUT].isConnected() || outputs[CUE_R_OUTPUT].isConnected()) {
			float cl, cr;
			if (dj) cueMix_.l += djCueL, cueMix_.r += djCueR;
			cueMix_.out(cue_, outL, outR, outputs[CLICK_OUTPUT].getVoltage(), cl, cr);
			if (dj && core::DeckBus::get().split.load(std::memory_order_relaxed)) cl = cue_.gain() * 0.5f * (cueMix_.l + cueMix_.r), cr = cue_.gain() * 0.5f * (outL + outR);
			outputs[CUE_L_OUTPUT].setVoltage(cl);
			outputs[CUE_R_OUTPUT].setVoltage(cr);
		}
		for (int b = 0; b < kBuses; b++) {
			outputs[sendOutL(b)].setVoltage(sendL[b]);
			outputs[sendOutR(b)].setVoltage(sendR[b]);
		}
	}

	void processQuantizer() {
		int n = std::max(1, inputs[QUANT_INPUT].getChannels());
		const theory::Scale& s = theory::mood(transport_.mood.load(std::memory_order_relaxed));
		int root = transport_.root.load(std::memory_order_relaxed);
		outputs[QUANT_OUTPUT].setChannels(n);
		// (lot 0812H, modules) CHORD: the chord the rack publishes, when one sounds.
		core::HarmonyFrame h;
		const bool chord = quantChord_.load(std::memory_order_relaxed) && inputs[QUANT_INPUT].isConnected()
		                   && core::HarmonyBus::get().read(rackFrame_, h) && h.chord && h.any();
		if (quantChord_.load(std::memory_order_relaxed) && quantMix_.load(std::memory_order_relaxed)) {  // (lot1512 liste) MIX
			const bool beat = chordquant::onBeat(transport_.tick.load(std::memory_order_relaxed), running_);
			for (int c = 0; c < n && c < 16; c++)
				outputs[QUANT_OUTPUT].setVoltage(chordquant::quantizeMix(inputs[QUANT_INPUT].getVoltage(c), s, root, chord, h, beat, quantHold_[c]), c);
		}
		else if (outputs[QUANT_OUTPUT].isConnected())
			for (int c = 0; c < n; c++)
				outputs[QUANT_OUTPUT].setVoltage(chord ? chordquant::snap(inputs[QUANT_INPUT].getVoltage(c), h.mask)
				                                       : theory::quantizeVolts(s, root, inputs[QUANT_INPUT].getVoltage(c)), c);
		// (2026-11-19, REANALYSE4 console) SCALE OUT: the scale itself.
		if (outputs[SCALE_OUTPUT].isConnected()) {
			float v[scaleout::kChannels];
			scaleout::volts(s, root, v);
			outputs[SCALE_OUTPUT].setChannels(scaleout::kChannels);
			for (int c = 0; c < scaleout::kChannels; c++)
				outputs[SCALE_OUTPUT].setVoltage(v[c], c);
		}
	}

	// -------------------------------------------------------------------------
	// Surface rendering (60 Hz)
	// -------------------------------------------------------------------------
	/// (lot 0812C live, D4) The engine's load and the heaviest PushRack module
	/// (core/LoadMeter.hpp), once a frame; the alarm said on any page.
	float loadEngine_ = 0.f;
	char loadHeaviest_[12] = {};
	loadmeter::Watch loadWatch_;
	void loadLook() {
		loadEngine_ = APP && APP->engine ? static_cast<float>(APP->engine->getMeterAverage()) : 0.f;
		float most = 0.f;
		const char* name = "";
		core::Registry::get().forEach([&](Instrument* inst) {
			float c = inst->cpuShare.load(std::memory_order_relaxed);
			if (c > most) {
				most = c;
				name = inst->pushName();
			}
		});
		std::snprintf(loadHeaviest_, sizeof(loadHeaviest_), "%s", name ? name : "");
		if (isPrimary() && loadWatch_.sayNow(loadEngine_, now_)) {
			char buf[40];
			loadmeter::sayText(loadEngine_, loadHeaviest_, buf, sizeof(buf));
			say("%s", buf);
		}
	}
	void renderSurface() {
		undoPick_.watch(now_, undo_.serial, focused_, focused_ ? focused_->undoStamp() : 0u);  // (corr2 surface, S9)
		loadLook();  // (lot 0812C live)
		rebuildSlots();
		publishMix();
		upperHold();  // a machine's button held half a second: go to it (2026-11-03)
		twinJumps();  // (dekel melodie) CHANT's FILTRE / AMPLI / FX: the synth's own page
		deckHolds();  // Shift + a finger held half a second: pinned
		// (2026-11-05) CONCERT MODE: Play / Stop held half a second; Scales: a
		// scene button held half a second stores the key.
		int guarded = guard_.advance(now_);
		if (guarded >= 0)
			transportAct(guarded);
		keyHold();
		int64_t tick = transport_.tick.load(std::memory_order_relaxed);
		// (corr 2212) on the beats of the meter (6/8, 12/8: dotted; 7/8: its groups), 4/4 as before
		const core::meter::State meterLed = core::meter::current();
		const int64_t inBar = meterLed.tickInBar(tick);
		const bool beatFlash = running_ && inBar >= 0 &&
		                       inBar - core::meter::def(meterLed.id).beatAt[meterLed.beatInBar(tick)] * core::meter::kStepTicks < core::kPPQN / 4;

		// Upper row: instrument slots of the current page (Shift peeks at the other;
		// an empty place there shows the machine of the page shown, 2026-11-18).
		// ORAGE's page (core/LiveLanes.hpp): the machine whose deck is open is lit,
		// and ORAGE's panel is told which one it is.
		int64_t deckLit = orageLink() ? orageOpen() : -1;
		if (core::LaneLink* l = core::laneLinks().find(orageHost_)) {
			l->deckOn.store(deckLit, std::memory_order_relaxed);
			l->deckPins.store(orageDeck_.pins.count(), std::memory_order_relaxed);
		}
		// (2026-11-05) Who plays (core/LiveCore.hpp upperLed): full = it sounds,
		// dim = silent or muted, blinking = something waits for the bar (red: a
		// mute), red = cut, slow red blink = no mixer channel (silent).
		bool slowOn = std::fmod(now_, 1.0) < 0.5;
		for (int i = 0; i < core::kSlotPage; i++) {
			Instrument* s = slots_[upperSlot(i)];
			if (!s) {
				surface_.setUpper(i, ButtonColor::Off);
				continue;
			}
			if (soloHeld_ && shift_ && !muteHeld_) {  // (2026-11-05) wave 3: what is cued (amber), what can be (dim)
				wall::Route rc = routeOf(s);
				bool can = rc.kind == wall::Route::Core, on = can && cue_.cued(rc.channel);
				surface_.setUpper(i, can ? ButtonColor::Amber : ButtonColor::Off, on ? Led::Full : can ? Led::Dim : Led::Off);
				continue;
			}
			if (s->slotAlarm.load(std::memory_order_relaxed)) {  // (2026-11-05) ECORCE: over 0 dBTP
				surface_.setUpper(i, ButtonColor::Red, Led::Blink);
				continue;
			}
			if (deckLit >= 0 && s->id == deckLit && s != rowFocus()) {
				surface_.setUpper(i, s->slotColor(), Led::Full);  // its deck is open on ORAGE's page
				continue;
			}
			wall::Route r = routeOf(s);
			livecore::UpperState st;
			st.focus = s == rowFocus();
			st.muted = machineMuted(s, r);
			int patterns = s->patterns.count.load(std::memory_order_relaxed);
			bool quiet = patterns > 0 && s->patterns.silent.load(std::memory_order_relaxed);
			st.sounds = r.kind == wall::Route::Core ? machineSounds(s, r) : r.kind == wall::Route::Console && !quiet;
			st.waiting = patterns > 0 && s->patterns.queued.load(std::memory_order_relaxed) >= 0;
			st.muteWaiting = pendingMix_.waiting(mixIndex(r));
			if (cutAsk_ && r.kind == wall::Route::Core)  // (voies)
				if (const Spot at = spotOf(s); at.k >= 0)
					st.muteWaiting = st.muteWaiting || (cutAsk_ >> (at.ch * chorder::kShare + at.k) & 1u);
			st.noChannel = r.kind == wall::Route::None && s->unheard.load(std::memory_order_relaxed);
			ButtonColor c;
			Led l;
			// (2026-11-12, final) A readable row: green is the machine in front
			// only, the others amber and yellow in turn (two neighbours never alike;
			// the Push 1's row has no other colour but red, which says "cut").
			livecore::upperLed(st, livecore::rowColor(i), slowOn, c, l);
			// (corr surface, B14 / T6) Mute held: the machines a press would mute in
			// amber (the row of tracks below, on FORET, in red: two rows, two colours).
			if (muteHeld_ && !soloHeld_ && !st.muted && !st.muteWaiting && !st.noChannel)
				c = ButtonColor::Amber;
			surface_.setUpper(i, c, l);
		}

		// Global buttons.
		bool wall = pages_.page == Overlay::FaderWall;
		if (inView_ && !(wall && coreWall() && chExternal(mixSel_)))
			inputViewOff();  // (lot 0812H entree) the page left, the bank changed, the cable pulled
		if (refView_.load() && !wall)
			refViewOff();  // (lot 1212 jointures) the page left: the rack again
		bool mood = pages_.page == Overlay::Mood;
		bool sessionUp = pages_.page == Overlay::Session;
		surface_.setButton(push::Button::Play, running_ ? (beatFlash ? Led::Full : Led::Dim) : Led::Off);
		surface_.setButton(push::Button::Stop, running_ ? Led::Dim : Led::Off);
		surface_.setButton(push::Button::TapTempo, beatFlash ? Led::Full : Led::Dim);
		surface_.setButton(push::Button::Metronome, transport_.metronome.load(std::memory_order_relaxed) ? Led::Full : Led::Dim);
		surface_.setButton(push::Button::Volume, wall ? Led::Full : Led::Dim);
		surface_.setButton(push::Button::Scales, mood ? Led::Full : Led::Dim);
		surface_.setButton(push::Button::Note, pages_.page != Overlay::None ? Led::Full : Led::Dim);
		surface_.setButton(push::Button::Session, sessionUp ? Led::Full : Led::Dim);
		surface_.setButton(push::Button::Device, pages_.page == Overlay::None ? deviceLed() : sessionUp ? (macroView_ ? Led::Full : sessionDeckLed())
		                                         : (focused_ ? Led::Dim : Led::Off));  // (2026-11-05) Volume, Scales: to the machine
		surface_.setButton(push::Button::PanSend, overlay_.held ? Led::Full : firstOrage() >= 0 ? Led::Dim : Led::Off);  // (2026-11-05) ORAGE
		surface_.setButton(push::Button::AddTrack, Led::Off);  // (2026-11-05) MOD: the machine's (kForwardedButtons) below
		surface_.setButton(push::Button::Select, selectHeld_ ? Led::Full : core::AllScenes::lit() ? Led::Blink : Led::Dim);  // (app) ALL SCENES lit: it blinks
		// On the wall they are its own; on the Session page, held with a button
		// of the row above the pads, they are that column's machine.
		surface_.setButton(push::Button::Mute, wall || sessionUp ? (muteHeld_ ? Led::Full : Led::Dim) : Led::Off);
		surface_.setButton(push::Button::Solo, wall || sessionUp ? (soloHeld_ ? Led::Full : Led::Dim) : Led::Off);
		// (2026-11-05) Master blinks two seconds after a clip.
		surface_.setButton(push::Button::Master, now_ < clipUntil_ || loud_.measuring() ? Led::Blink
		                                         : encTouched_[static_cast<int>(Encoder::Master)] || masterBtn_ ? Led::Full : Led::Dim);
		surface_.setButton(push::Button::Shift, shift_ ? Led::Full : Led::Dim);
		// Arrows: Left / Right = page 1 / 2 (lit = current), Up / Down = previous / next.
		// On the fader wall with a console they step through its banks, on the
		// Session page through its columns, eight at a time (lit = there is more
		// that way).
		bool two = hasSecondPage();
		int shownPage = pageBase() / core::kSlotPage;
		if (wall && coreWall()) {  // (2026-11-20, volume2) the pages of Volume, Device's machine / bus
			bool l = dev_.open ? (volume::machineTab(dev_.tab) || dev_.insert || (dev_.tab == volume::T_BUSES && dev_.subNow() > 0))
			                   : volPage_ > 0;
			bool r = dev_.open ? (volume::machineTab(dev_.tab) || dev_.insert || (dev_.tab == volume::T_BUSES && dev_.subNow() < 3))
			                   : volPage_ < volume::kPages - 1;
			if (groupPage() || (dev_.open && dev_.insert && grpIns_ >= 0)) {  // (corr console, A16) the groups
				const int k = dev_.insert ? grpIns_ : grpShown_;
				l = k > 0;
				r = k < core::group::kGroups - 1;
			}
			surface_.setButton(push::Button::Left, l ? Led::Full : Led::Dim);
			surface_.setButton(push::Button::Right, r ? Led::Full : Led::Dim);
		}
		else if (wall && mindMeld()) {
			wall::Banks banks = wallBanks();
			int bank = banks.clamp(console_.bank);
			surface_.setButton(push::Button::Left, bank > 0 ? Led::Full : Led::Dim);
			surface_.setButton(push::Button::Right, bank < banks.count() - 1 ? Led::Full : Led::Dim);
		}
		else if (sessionUp && sessionPages() > 1) {
			surface_.setButton(push::Button::Left, session_.page() > 0 ? Led::Full : Led::Dim);
			surface_.setButton(push::Button::Right, session_.page() < session_.pages() - 1 ? Led::Full : Led::Dim);
		}
		else if (mood) {  // (GAMMES) the pages of scales
			surface_.setButton(push::Button::Left, scalePage_.leftLed());
			surface_.setButton(push::Button::Right, scalePage_.rightLed());
		}
		else if (machineArrows() && !muteHeld_ && !soloHeld_) {  // (corr console, A2) Mute / Solo held: the machines' pages
			// The pages of the machine's steps in Clip: lit = a page that way.
			const Canvas& fc = focused_->frontCanvas();
			surface_.setButton(push::Button::Left, fc.buttons[static_cast<uint8_t>(push::Button::Left)]);
			surface_.setButton(push::Button::Right, fc.buttons[static_cast<uint8_t>(push::Button::Right)]);
		}
		else {
			surface_.setButton(push::Button::Left, two ? (shownPage == 0 ? Led::Full : Led::Dim) : Led::Off);
			surface_.setButton(push::Button::Right, two ? (shownPage == 1 ? Led::Full : Led::Dim) : Led::Off);
		}
		// (corrjeu, 24/12) lit when there is another machine to go to
		const bool steps = focusSteps();
		surface_.setButton(push::Button::Up, steps ? Led::Dim : Led::Off);
		surface_.setButton(push::Button::Down, steps ? Led::Dim : Led::Off);
		if (sessionUp) {
			// (2026-11-05) wave 4: Shift + Up / Down = the page of scenes (lit when
			// there is one that way); the arrow towards the scene that plays,
			// on another page, blinks softly.
			int page = session::clampScenePage(session::sharedPage().load(std::memory_order_relaxed));
			int playing = chainRun_.playing() >= 0 ? chainRun_.playing() : rackScene_;
			int toward = session::arrowTowards(page, playing);
			bool soft = std::fmod(now_, 1.0) < 0.5;
			surface_.setButton(push::Button::Up, toward < 0 ? (soft ? Led::Full : Led::Dim) : (steps || page > 0) ? Led::Dim : Led::Off);
			surface_.setButton(push::Button::Down, toward > 0 ? (soft ? Led::Full : Led::Dim)
			                                                  : (steps || page < session::kScenePages - 1) ? Led::Dim : Led::Off);
		}

		const Canvas* canvas = (focused_ && pages_.page == Overlay::None) ? &focused_->frontCanvas() : nullptr;
		if (const Canvas* oc = overlayCanvas())  // (2026-11-05) Pan & Send held: ORAGE's buttons
			canvas = oc;
		for (push::Button b : core::kForwardedButtons) {
			if (b == push::Button::Shift || b == push::Button::Select)
				continue;
			if ((b == push::Button::Mute || b == push::Button::Solo) && pages_.page != Overlay::None)
				continue;  // the fader wall owns them
			Led led = canvas ? canvas->buttons[static_cast<uint8_t>(b)] : Led::Off;
			if (canvas && !overlayCanvas())
				led = twinLed(b, led);  // (2026-11-05) wave 3: twin row
			// (2026-11-05) Over a page of Core: lit = it acts (charter, live 12).
			if (!canvas && pages_.page != Overlay::None)
				led = overPageLed(b);
			// Mute and Solo always do something: held with an instrument button
			// they are that machine's channel. Never dark, bright while held.
			if (b == push::Button::Mute && (muteHeld_ || led == Led::Off))
				led = muteHeld_ ? Led::Full : Led::Dim;
			if (b == push::Button::Solo && (soloHeld_ || led == Led::Off))
				led = soloHeld_ ? Led::Full : Led::Dim;
			surface_.setButton(b, led);
		}
		if (wall) {  // (2026-11-20, volume2) Octave Up / Down: the banks, lit when there is one that way
			wall::Banks bk = wallBanks();
			int at = bk.clamp(console_.bank);
			surface_.setButton(push::Button::OctaveUp, at < bk.count() - 1 ? Led::Full : Led::Off);
			surface_.setButton(push::Button::OctaveDown, at > 0 ? Led::Full : Led::Off);
			if (coreWall())
				surface_.setButton(push::Button::Device, dev_.open ? Led::Full : Led::Dim);
		}
		if (cue_.any() && !soloHeld_)  // (2026-11-05) wave 3: something is in the headphones
			surface_.setButton(push::Button::Solo, Led::Blink);

		// (2026-12-21) This line sat in the middle of the chain below since corr2
		// flux F5 and cut it in two: with a machine in focus nothing after it ran,
		// so its pads, lower row, scenes and lines 1-3 never reached the Push
		// (and the console was wiped by renderEmpty()). It goes before the chain.
		if (!wall)
			coreModList_ = coreModHeld_ = false;  // (corr2 flux F5) the page left: the list goes
		if (overlayCanvas())
			renderOverlay();  // (2026-11-05) Pan & Send held: ORAGE's Note over the page
		else if (wall) {
			renderWall();
			renderWallLive();  // a LIVE page over it (core/Live.hpp)
			renderConsoleDeck();  // the encoders a finger or a pin keeps (core/PlayDeck.hpp)
			if (coreModList_ && coreWall() && !coreModHeld_)
				renderCoreModList();  // (corr2 flux F5) MOD:ALL of Core over the console
		}
		else if (mood)
			renderMood();
		else if (sessionUp)
			renderSession();
		else if (canvas) {
			renderCanvas(*canvas);
			if (orageLink())
				renderOrageDeck(*canvas);  // the machines at hand on ORAGE's page (core/LiveLanes.hpp)
		}
		else
			renderEmpty();

		renderSlotLine();
	}

	/// (2026-11-05) How a forwarded button is lit over a page of Core: dim =
	/// it goes to the machine (Clip, Track, Browse, Add Effect), the machine's
	/// own (Repeat), the page's own (Accent = the rack FILL, Undo), else dark.
	Led overPageLed(push::Button b) {
		// (2026-11-18, fix4) The decision is livecore::overPageLed (tested); here
		// only what it reads.
		livecore::OverPage s;
		s.session = pages_.up(Overlay::Session);
		s.wall = pages_.up(Overlay::FaderWall);
		s.mood = pages_.up(Overlay::Mood);
		s.coreWall = coreWall();
		s.insertPage = dev_.open && dev_.insert;
		s.focused = focused_ != nullptr;
		s.repeat = focused_ ? focused_->frontCanvas().buttons[static_cast<uint8_t>(push::Button::Repeat)] : Led::Off;
		s.fillHeld = fillHeld_;
		s.keysUndo = keys_.undo.canUndo();
		s.macroView = macroView_;
		s.macroUndo = macro_.undo.canUndo();
		s.macroTouched = macroView_ && macroTouched() >= 0;
		s.mapUndo = mapUndo_.canUndo() || deckCanUndo(sessionDeck_, false);
		s.consoleUndo = deckCanUndo(consoleDeck_, false);
		s.deleteHeld = deleteHeld_;
		s.duplicateHeld = duplicateHeld_;
		s.sceneHeld = stage_.menu.held();
		s.lastScene = session::validScene(rackScene_);
		s.recording = recorder_.recording();
		s.modHeld = macroModHeld_;
		s.deckDefault = deckDefaultReady(consoleDeck_);
		s.setsView = setsView_;  // (v3-live)
		return livecore::overPageLed(b, s);
	}
	/// (fix4) A finger on an encoder of LIVE 9-16 of deck `d`: Delete + it = its default (deckDefault()).
	static bool deckDefaultReady(const core::Deck& d) {
		for (int n = 0; n < core::kDeckEncoders; n++)
			if ((d.touched & core::Deck::bit(n)) && d.held[n].isLive() && core::Live::page2(d.held[n].slot))
				return true;
		return false;
	}

	// (2026-12-21) The check of LOT2012/verifie.sh, never on in a rack that plays:
	// with PUSHRACK_SURFACE_DUMP=<file> in the environment, Core writes once,
	// three seconds in, what it would send to the Push (the machine in focus, the
	// pads lit, the four lines). Nothing else tried the way from a machine's page
	// to the Push: the fault of 15/12 and 21/12 went through every test.
	const char* surfaceDumpPath_ = std::getenv("PUSHRACK_SURFACE_DUMP");
	int surfaceDumpIn_ = 180;
	void surfaceDumpStep() {
		if (!surfaceDumpPath_ || surfaceDumpIn_ < 0 || --surfaceDumpIn_ > 0)
			return;
		surfaceDumpIn_ = -1;
		std::FILE* f = std::fopen(surfaceDumpPath_, "w");
		if (!f)
			return;
		int lit = 0, low = 0;
		for (int r = 0; r < kPadRows; r++)
			for (int col = 0; col < kPadCols; col++)
				lit += surface_.pad(r, col).color != PushColor::Off ? 1 : 0;
		for (int i = 0; i < kRowButtons; i++)
			low += surface_.lower(i).color != ButtonColor::Off ? 1 : 0;
		std::fprintf(f, "focus=%s\npads=%d\nlower=%d\n", focused_ ? focused_->pushName() : "", lit, low);
		// (LOT2012/joue_mesure.py) the clock and the meter, to see that it ran in that meter
		std::fprintf(f, "tick=%lld\nmeter=%s\nbar=%lld\n", static_cast<long long>(transport_.tick.load(std::memory_order_relaxed)),
		             core::meter::name(core::meter::id()), static_cast<long long>(core::meter::barIndex(transport_.tick.load(std::memory_order_relaxed))));
		for (int l = 0; l < 4; l++)
			std::fprintf(f, "line%d=%.68s\n", l + 1, surface_.line(l));
		std::fclose(f);
	}

	void renderCanvas(const Canvas& c) {
		for (int r = 0; r < kPadRows; r++)
			for (int col = 0; col < kPadCols; col++) {
				const PadState& p = c.pads[r * kPadCols + col];
				surface_.setPad(r, col, p.color, p.anim, p.color2);
			}
		for (int i = 0; i < kRowButtons; i++)
			surface_.setLower(i, c.lower[i].color, c.lower[i].led);
		for (int i = 0; i < kSceneButtons; i++)
			surface_.setScene(i, c.scene[i].color, c.scene[i].led);
		for (int l = 0; l < 3; l++)
			surface_.setLine(l, c.lines[l]);
	}

	void renderEmpty() {
		surface_.clearPads();
		for (int i = 0; i < kRowButtons; i++)
			surface_.setLower(i, ButtonColor::Off);
		for (int i = 0; i < kSceneButtons; i++)
			surface_.setScene(i, ButtonColor::Off);
		surface_.setBlock(0, 0, "PUSH CORE");
		surface_.setBlock(0, 1, "no instrument");
		surface_.setBlock(0, 2, "add FORET, RACINE");  // (corr surface, B18) the machines of today (was Drums, Chords...)
		surface_.setBlock(0, 3, "CANOPEE, ROSEE...");
		surface_.setLine(1, "");
		surface_.setLine(2, "");
	}

	/// (Push 2 and 3, a trial) What their picture adds to the four lines (push/Screen.hpp): which row
	/// line 4 names, what the other one does, the colour of the machine. The row above their display
	/// is the lower one of the Push 1 (the tabs), the row below is the upper one (the machines).
	bool line4Named_ = false;  // line 4 is eight names, not a sentence
	void tellScreen() {
		char names[kDisplayWidth], tabs[kDisplayWidth];
		std::memset(names, ' ', sizeof(names));
		std::memset(tabs, ' ', sizeof(tabs));
		for (int i = 0; i < core::kSlotPage; i++) {
			char up[push::kDisplayColumnWidth + 1] = "-";
			if (Instrument* s = slots_[upperSlot(i)]) {
				const char* n = s->pushName();
				size_t k = 0;
				for (; n[k] && k < sizeof(up) - 1; k++)
					up[k] = static_cast<char>(std::toupper(static_cast<unsigned char>(n[k])));
				up[k] = 0;
			}
			push::writeField(names + push::displayColumnOffset(i), up, push::kDisplayColumnWidth);
		}
		const Canvas* c = overlayCanvas();
		Instrument* shown = c ? overlayInst() : pages_.page == Overlay::None ? focused_ : nullptr;
		if (!c && shown)
			c = &shown->frontCanvas();
		if (c && c->bottomSet)
			std::memcpy(tabs, c->bottom, sizeof(tabs));
		const char* line = surface_.line(3);
		const push::Line4 role = c && c->bottomSet && !std::memcmp(line, tabs, sizeof(tabs)) ? push::Line4::Above
		                         : line4Named_ ? (pages_.page == Overlay::FaderWall ? push::Line4::Above : push::Line4::Below)
		                         : !std::memcmp(line, names, sizeof(names)) ? push::Line4::Below : push::Line4::Sentence;
		uint32_t colour = 0;
		if (shown) {
			if (push::machineColour() && shown->model)
				colour = push::machineColour()(shown->model->slug.c_str());
			if (!colour)
				colour = push::paletteRgb(shown->pushColor());
		}
		io_.about(role, tabs, names, colour, !c);
	}

	/// The names of the eight columns of the wall, on the bottom line: the
	/// machines by their names, whichever mixer is behind.
	/// (corr surface, B18) Line 4: the machines of the upper row, the line
	/// cleared first (nothing left between two names), the names in capitals
	/// (FORET, CANOPEE, PRO-ONE: one case for all).
	void slotNamesLine() {
		surface_.setLine(3, "");
		for (int i = 0; i < core::kSlotPage; i++) {
			char up[push::kDisplayColumnWidth + 1];
			const char* n = slots_[upperSlot(i)] ? slots_[upperSlot(i)]->pushName() : "-";
			size_t k = 0;
			for (; n[k] && k < sizeof(up) - 1; k++)
				up[k] = static_cast<char>(std::toupper(static_cast<unsigned char>(n[k])));
			up[k] = 0;
			surface_.setColumn(3, i, up);
		}
	}
	void renderWallNames() {
		wall::Banks banks = wallBanks();
		const console::Profile* p = console_.profile();
		char buf[16];
		const int base = coreBase();
		surface_.setLine(3, "");  // (corrjeu) nothing left between two names
		for (int col = 0; col < volume::kBank; col++) {
			const char* name = "-";
			if (banks.isCore(console_.bank))
				name = chHasSource_[base + col].load(std::memory_order_relaxed) ? chName(base + col) : "-";
			else if (banks.isBuses(console_.bank)) {
				if (col >= 4)
					std::snprintf(buf, sizeof(buf), "Ret %c", 'A' + col - 4);
				else if (p && col < p->groups)
					std::snprintf(buf, sizeof(buf), "Grp %d", col + 1);
				else
					std::snprintf(buf, sizeof(buf), "-");
				name = buf;
			}
			else {
				int t = console_.columnTrack(col);
				if (t >= 0 && consoleName(t)[0])
					name = consoleName(t);
				else if (t >= 0) {
					std::snprintf(buf, sizeof(buf), "trk %d", t + 1);
					name = buf;
				}
			}
			surface_.setColumn(3, col, name);
		}
	}

	void renderSlotLine() {
		line4Named_ = false;
		if (macroLine())  // (2026-11-05) wave 3: a macro learns, or a finger on a macro
			return;
		// A machine was just muted from its button: said for two seconds.
		// (2026-11-05) A finger on Master: its level and the peak of the output.
		// (2026-11-19, REANALYSE4 console) LOUD: Master held, or MATCH listening.
		if (masterBtn_ || loud_.measuring()) {
			char line[kDisplayWidth + 8], tg[16], now[16];
			if (loud_.target <= 0)
				std::snprintf(tg, sizeof(tg), "OFF");
			else
				std::snprintf(tg, sizeof(tg), "%.0f LUFS", static_cast<double>(core::LoudMatch::targetLufs(loud_.target)));
			float st = loud_.meter.shortTerm();
			if (st <= ecorce::kNoLoudness + 1.f)
				std::snprintf(now, sizeof(now), "--");
			else
				std::snprintf(now, sizeof(now), "%.1f", static_cast<double>(st));
			if (loud_.measuring())
				std::snprintf(line, sizeof(line), "LOUD MATCH listening %.0f s  now %s LUFS  target %s",
				              static_cast<double>(std::ceil(loud_.left)), now, tg);
			else
				std::snprintf(line, sizeof(line), "LOUD %-9s now %-6s trim %+.1f dB%s  Shift+Master=MATCH", tg, now,
				              static_cast<double>(loud_.trimDb), loud_.playedDb(bus_.out.ceilingOn()) != loud_.trimDb ? " (0: CEIL off)" : "");
			surface_.setLine(3, line);
			return;
		}
		if (encTouched_[static_cast<int>(Encoder::Master)]) {
			char line[kDisplayWidth + 8], lvl[16], pk[16];
			float g = faderGain(params[MASTER_PARAM].getValue());
			if (g <= 0.0001f)
				std::snprintf(lvl, sizeof(lvl), "-inf");
			else
				std::snprintf(lvl, sizeof(lvl), "%+.1f dB", 20.f * std::log10(g));
			float p = masterMeter_.value / 10.f;
			if (p <= 0.0001f)
				std::snprintf(pk, sizeof(pk), "-inf");
			else
				std::snprintf(pk, sizeof(pk), "%+.1f dB", 20.f * std::log10(p));
			// (lot 0812) The chain of the master said: who gives the level.
			static const char* const kChainSaid[3] = {"makeup +4dB", "ECORCE masters", "ECORCE BYPASS +4dB"};
			// (lot 0812F finitions) The ceiling on: what it takes now ("CEIL -1.2dB").
			char ceil[24];
			core::CeilingSwitch::said(bus_.out.ceilingOn(), ceiling_.reductionDb(), ceil, sizeof(ceil));
			std::snprintf(line, sizeof(line), "MASTER %-10s peak %-10s %s%s", lvl, pk,
			              now_ < clipUntil_ ? "CLIP!" : kChainSaid[masterChain_ < 0 || masterChain_ > 2 ? 0 : masterChain_], ceil);
			surface_.setLine(3, line);
			return;
		}
		// (GAMMES) Scales: the names of the eight scales of the page, two seconds
		// after an arrow, and while Select is held.
		if (pages_.page == Overlay::Mood && !overlayCanvas() && (selectHeld_ || now_ < scaleNamesUntil_)) {
			scalePage_.drawNames(surface_);
			line4Named_ = true;
			return;
		}
		if (now_ < noticeUntil_ && noticePage_ != static_cast<int>(pages_.page) && std::strcmp(notice_, pendingSay_) != 0)
			noticeUntil_ = 0.0;  // (corr2 surface, S10) said on another page: gone (a mute that waits stays)
		if (now_ < noticeUntil_) {
			surface_.setLine(3, notice_);
			return;
		}
		if (const Canvas* oc = overlayCanvas()) {  // (2026-11-05) Pan & Send: ORAGE's pads named
			char line[kDisplayWidth + 1];
			std::memcpy(line, oc->bottom, kDisplayWidth);
			line[kDisplayWidth] = 0;
			surface_.setLine(3, oc->bottomSet ? line : "");
			return;
		}
		// (corr2 surface, S11 / G20) Shift + New held on Session: line 4 = the lowest of the
		// three rows of genres the legend shows (renderRackStyle), not the machines.
		if (pages_.page == Overlay::Session && rackNewHeld_) {
			namespace rg = core::rackgen;
			surface_.setLine(3, "");
			for (int c = 0; c < 8; c++) {
				const int g = rackStyleLow_ * 8 + c;
				char nm[16];
				std::snprintf(nm, sizeof(nm), "%s", g < rg::kGenres ? rg::genreName(g) : "");
				core::words::fit7(nm);
				surface_.setColumn(3, c, nm);
			}
			line4Named_ = true;
			return;
		}
		// Shift held: where the music is. (The upper row still peeks at the other
		// page of instruments, by its LEDs; the arrows change page.)
		// (2026-11-05) With the phrase of the rack scene that plays.
		// (2026-11-12, final) The first second of Shift: the names of the eight
		// machines of the row above (Shift + a button = that machine), then where
		// the music is.
		if (shift_ && !shiftNamesWas_)
			shiftSince_ = now_;
		shiftNamesWas_ = shift_;
		bool wallPage = pages_.page == Overlay::FaderWall;
		if (shift_ && !wallPage && now_ - shiftSince_ < kShiftNamesSeconds) {
			slotNamesLine();
			return;
		}
		if (shift_) {
			char line[kDisplayWidth + 8], ph[24];
			int moodIdx = transport_.mood.load(std::memory_order_relaxed);
			phrase(ph, sizeof(ph));
			if (ph[0])
				livecore::shiftLine(line, sizeof(line), theory::noteName(transport_.root.load(std::memory_order_relaxed)),
				                    theory::mood(moodIdx).name, theory::mood(moodIdx).mode, params[BPM_PARAM].getValue(),
				                    params[SWING_PARAM].getValue(), running_, transport_.tick.load(std::memory_order_relaxed), ph, swing8_);
			else
				wall::globalLine(line, sizeof(line), theory::noteName(transport_.root.load(std::memory_order_relaxed)),
				                 theory::mood(moodIdx).name, theory::mood(moodIdx).mode, params[BPM_PARAM].getValue(),
				                 params[SWING_PARAM].getValue(), running_, transport_.tick.load(std::memory_order_relaxed));
			recOnShiftLine(line, sizeof(line));  // (2026-11-05) wave 3: "REC 02:31" in the third block
			surface_.setLine(3, line);
			return;
		}
		// The machine claims line 4 (the unified charter: what the row above the
		// pads does, the tabs of Device): it has it, except for two seconds after
		// the focus came to it, when the line names the instruments.
		if (focused_ && pages_.page == Overlay::None && now_ >= focusNamesUntil_) {
			const Canvas& fc = focused_->frontCanvas();
			if (fc.bottomSet) {
				char line[kDisplayWidth + 1];
				std::memcpy(line, fc.bottom, kDisplayWidth);
				line[kDisplayWidth] = 0;
				surface_.setLine(3, line);
				return;
			}
		}
		// The wall is up: the line names its eight columns, not the instruments.
		bool wallUp = pages_.page == Overlay::FaderWall;
		line4Named_ = true;
		// (lot2012 reverbes) Device in Volume: line 4 always names the eight tabs
		// of the row under it (was only with Select held: the player looked for
		// the reverb's TYPE on EQ and never saw BUSES).
		if (wallUp && coreWall() && dev_.open)
			renderTabNames();
		else if (wallUp)
			renderWallNames();
		else
			slotNamesLine();
		if (now_ < bpmShowUntil_) {
			char buf[16];
			std::snprintf(buf, sizeof(buf), "%5.1fbpm", params[BPM_PARAM].getValue());
			surface_.setColumn(3, 6, buf);
			// (corr2 genres, N3 / U27) where the swung note falls, as the MPC says
			// it: "16 54%" (50 = straight), "8T 66%" (67 = the triplet); with spaces
			core::swingPlaceText(buf, sizeof(buf), params[SWING_PARAM].getValue(), swing8_, fineSwing_);
			surface_.setColumn(3, 7, buf);
		}
		// (lot2012 mesure) the rack's meter beside the tempo: after Tap + TEMPO,
		// or with the tempo when it is not 4/4 (">3/4": waits for the bar).
		const int meterShown = meterSwitch_.shown(meterState_);
		if (now_ < meterShowUntil_ || (now_ < bpmShowUntil_ && meterShown != core::meter::M44)) {
			char buf[16];
			std::snprintf(buf, sizeof(buf), "%s%s", meterSwitch_.asked >= 0 ? ">" : "", core::meter::name(meterShown));
			surface_.setColumn(3, 5, buf);
		}
		if (now_ >= bpmShowUntil_ && running_ && !wallUp && !slots_[upperSlot(7)]) {
			// Song position in the last free column: bar.beat
			int64_t tick = transport_.tick.load(std::memory_order_relaxed);
			char buf[16];
			std::snprintf(buf, sizeof(buf), "%3d.%d", static_cast<int>(core::meter::barIndex(tick)) + 1,
			              core::meter::beatInBar(tick) + 1);
			surface_.setColumn(3, 7, buf);
		}
	}

	void renderConsoleWall() {
		console::MindMeldConsole& c = console_;
		const console::Profile* p = c.profile();
		bool buses = c.bank == c.banks() - 1;
		int front = c.textFront.load(std::memory_order_acquire);
		for (int col = 0; col < console::kCols; col++) {
			const ParamHandle* h = c.columnLevel(col);
			int t = c.columnTrack(col);
			bool muted = t >= 0 && c.isOn(c.mute[t]);
			bool soloed = t >= 0 && c.isOn(c.solo[t]);
			int lit = h && c.quantity(*h) ? c.levelRow(*h) : -1;
			PushColor hue = buses ? (col < 4 ? PushColor::Orchid : PushColor::Amber) : PushColor::Sky;
			if (muted)
				hue = PushColor::Red;
			else if (soloed)
				hue = PushColor::Green;
			for (int row = 0; row < kPadRows; row++) {
				PushColor pc = !h ? PushColor::Off
				             : row <= lit ? (row == lit ? light(hue) : (row == 6 ? hue : dim(hue)))
				                          : (row == 6 ? PushColor::DarkGrey : PushColor::Off);
				if (t >= 0 && t == c.sel && row == lit)
					pc = PushColor::White;
				surface_.setPad(row, col, pc);
			}
			surface_.setLower(col, t < 0 ? ButtonColor::Off : t == c.sel ? ButtonColor::Green : muted ? ButtonColor::Red : ButtonColor::Amber,
			                  t == c.sel ? Led::Full : Led::Dim);
		}
		renderSceneButtons();
		char buf[24];
		surface_.setBlock(0, 0, p ? p->name : "CONSOLE");
		wall::bankName(buf, 17, wallBanks(), c.bank, c.tracks());
		surface_.setBlock(0, 1, buf);
		// The selected track, with the machine cabled into it when there is one.
		if (c.auxId.load() < 0)
			std::snprintf(buf, sizeof(buf), "track %d (no aux)", c.sel + 1);
		else if (c.sel < c.tracks() && consoleName(c.sel)[0])
			std::snprintf(buf, sizeof(buf), "trk %d: %s", c.sel + 1, consoleName(c.sel));
		else
			std::snprintf(buf, sizeof(buf), "track %d", c.sel + 1);
		surface_.setBlock(0, 2, buf);
		bankHint(buf, sizeof(buf));
		surface_.setBlock(0, 3, buf);
		for (int i = 0; i < 8; i++) {
			surface_.setColumn(1, i, console::kEncoderLabels[i]);
			surface_.setColumn(2, i, c.valueBuf[front][i]);
		}
	}

	/// On the wall the scene buttons are the scenes of the whole rack, lit as
	/// on the Session page.
	void renderSceneButtons() {
		fillSession();
		for (int i = 0; i < kSceneButtons; i++) {
			TriState t = session_.sceneLed(session_.sceneOf(i));  // (2026-11-05) wave 4: the page shown
			// (2026-11-05) The rack scene launched last: dim green when the rack drifted.
			if (session_.sceneOf(i) == rackScene_ && t.led != Led::Full && t.led != Led::Blink) {
				t.color = ButtonColor::Green;
				t.led = Led::Dim;
			}
			surface_.setScene(i, t.color, t.led);
		}
	}
	/// Where the banks of the wall are, now that the scene buttons are scenes:
	/// "< > bank 2/3".
	void bankHint(char* out, size_t size) {
		wall::Banks banks = wallBanks();
		std::snprintf(out, size, "< > bank %d/%d", banks.clamp(console_.bank) + 1, banks.count());
	}

	void renderWall() {
		if (refView_.load()) {  // (lot 1212 jointures)
			renderRefView();
			return;
		}
		if (!coreWall()) {
			renderConsoleWall();
			return;
		}
		if (inView_) {  // (lot 0812H entree)
			renderInputView();
			return;
		}
		bool anySolo = false;
		for (int i = 0; i < kChannels; i++)
			anySolo |= params[soloP(i)].getValue() > 0.5f;
		const int base = coreBase();
		const int sends = volume::sendsFirstBus(volPage_);
		bool blinkOn = std::fmod(now_, 0.5) < 0.25;
		for (int col = 0; col < volume::kBank; col++) {
			int c = base + col;
			bool has = chHasSource_[c].load(std::memory_order_relaxed);
			bool mutedP = params[muteP(c)].getValue() > 0.5f, soloed = params[soloP(c)].getValue() > 0.5f;
			bool muted = mutedP || (anySolo && !soloed);
			PushColor hue = static_cast<PushColor>(chColor_[c].load(std::memory_order_relaxed));
			bool sel = c == mixSel_;
			for (int r = 0; r < kPadRows; r++) {
				PushColor pc = PushColor::Off;
				if (!has)
					pc = PushColor::DarkGrey;
				else if (sends >= 0) {
					int which, step;
					volume::sendPad(r, which, step);
					int lit = volume::sendLit(params[sendP(sends + which, c)].getValue());
					PushColor bh = which == 0 ? PushColor::Sky : PushColor::Orchid;  // the first bus, the second
					pc = step <= lit ? (step == lit ? (sel ? PushColor::White : light(bh)) : (sel ? bh : dim(bh)))
					                 : (step == 1 ? PushColor::DarkGrey : PushColor::Off);
				}
				else if (volPage_ == volume::P_PAN) {
					bool on = volume::panLit(params[panP(c)].getValue(), r);
					pc = on ? (sel ? PushColor::White : light(hue)) : (r == 3 || r == 4 ? PushColor::DarkGrey : PushColor::Off);
				}
				else {
					int steps = static_cast<int>(std::lround(params[levelP(c)].getValue() * 8.f));
					bool on = r < steps;
					pc = on ? (muted ? dark(hue) : (sel ? hue : dim(hue))) : PushColor::Off;
					if (on && r == kPadRows - 1 && boost_[c] > 0.f)
						pc = PushColor::White;
					if (on && r == steps - 1 && meter_[c].value > 0.15f && !muted)
						pc = light(hue);  // the top lit pad brightens with the signal
				}
				surface_.setPad(r, col, pc);
			}
			// The row above the pads: MUTE (Device: the tabs, below).
			if (!dev_.open) {
				int idx = livecore::coreIndex(c);
				if (pendingMix_.waiting(idx))
					surface_.setLower(col, ButtonColor::Red, blinkOn ? Led::Full : Led::Dim);
				else if (mutedP)
					surface_.setLower(col, ButtonColor::Red, Led::Full);
				else if (soloed)
					surface_.setLower(col, ButtonColor::Green, Led::Full);
				else if (!has)
					surface_.setLower(col, ButtonColor::Off, Led::Off);
				else
					surface_.setLower(col, sel ? ButtonColor::Amber : ButtonColor::Yellow, muted ? Led::Off : Led::Dim);
			}
		}
		if (dev_.open)
			for (int t = 0; t < volume::kTabs; t++)
				surface_.setLower(t, t == dev_.tab && !dev_.insert ? ButtonColor::Amber : ButtonColor::Yellow,
				                  t == dev_.tab && !dev_.insert ? Led::Full : Led::Dim);
		if (groupPage())  // (corr console, A16) GROUP: rows 1-3 = A, B, C (lit = in it; the group shown brighter)
			for (int col = 0; col < volume::kBank; col++) {
				static const PushColor kGrp[core::group::kGroups] = {PushColor::Orange, PushColor::Sky, PushColor::Lime};
				const int c = base + col;
				for (int r = 0; r < kPadRows; r++) {
					PushColor pc = PushColor::Off;
					if (r < core::group::kGroups) {
						bool in = vca_.of[c] == r + 1;
						pc = in ? (r == grpShown_ ? light(kGrp[r]) : kGrp[r]) : (r == grpShown_ ? dark(kGrp[r]) : PushColor::Off);
						if (in && c == mixSel_)
							pc = PushColor::White;
					}
					else if (r == kPadRows - 1 && c == mixSel_)
						pc = PushColor::DarkGrey;  // the channel chosen
					surface_.setPad(r, col, pc);
				}
			}
		if (voiceHeld_)  // (lot 1212 jointures) VOICE FX: the rows of the effects
			for (int col = 0; col < volume::kBank; col++) {
				bool has = chHasSource_[base + col].load(std::memory_order_relaxed);
				for (int r = 0; r < kPadRows; r++) {
					static const PushColor kHue[8] = {PushColor::Red, PushColor::Lime, PushColor::Lime, PushColor::Lime,
					                                  PushColor::Lime, PushColor::Sky, PushColor::Orchid, PushColor::Cyan};  // (corr console, A9) row 8 THROW A
					bool on = voiceFx_.ch == base + col && voiceFx_.held && voicefx::modeOfRow(r) == voiceFx_.mode;
					surface_.setPad(r, col, !has ? PushColor::Off : on ? PushColor::White : dim(kHue[r]));
				}
			}
		renderSceneButtons();
		live_.overview = dev_.open && !dev_.insert && dev_.tab == volume::T_MIX && dev_.subNow() == 1;
		char line[kDisplayWidth + 16], title[48], who[24], hint[24];
		const char* selName = chHasSource_[mixSel_].load(std::memory_order_relaxed) ? chName(mixSel_) : "-";
		bool m = params[muteP(mixSel_)].getValue() > 0.5f;
		bool so = params[soloP(mixSel_)].getValue() > 0.5f;
		// (2026-11-22, console) What each bus is (A REVERB, B ECHO by default).
		int btype[kBuses];
		const char* bword[kBuses];
		for (int b = 0; b < kBuses; b++) {
			core::sfx::BusRef ref = bus_.ref(b);
			btype[b] = core::sfx::busType(ref);
			bword[b] = core::sfx::busWordOf(btype[b]);
			if (isPrimary())
				core::sfx::publishBusType(b, btype[b]);  // (corr2 console, A15, contract 5) busWord(b) for the machines' pages
		}
		if (dev_.open) {
			char nm[16];
			std::snprintf(nm, sizeof(nm), "%s", selName[0] != '-' ? selName : "ch");
			const bool slotB = dev_.insert && devInsert().s.edit;  // (corr2 console, A14) "INSERT B 1/2"
			dev_.title(title, sizeof(title), nm, bword, slotB);
			if (groupPage())  // (corr console, A16)
				std::snprintf(title, sizeof(title), "MIX > GROUP %s 3/3", core::group::kNames[grpShown_ % core::group::kGroups]);
			else if (dev_.insert && grpIns_ >= 0)
				std::snprintf(title, sizeof(title), "GROUP %s > INSERT %s%d/2", core::group::kNames[grpIns_ % core::group::kGroups], slotB ? "B " : "",
				              dev_.insertSub + 1);
			std::snprintf(who, sizeof(who), "ch %d%s", mixSel_ + 1, m ? " MUTED" : (so ? " SOLO" : ""));
			devHint(hint, sizeof(hint));
		}
		else {
			if (sends >= 0)
				volume::sendsTitle(title, sizeof(title), volPage_, bword[sends], bword[sends + 1]);
			else
				volume::pageTitle(title, sizeof(title), volPage_);
			wall::bankName(who, 17, wallBanks(), console_.bank, console_.tracks());
			if (volPage_ == volume::P_VOLUME)
				std::snprintf(hint, sizeof(hint), "Device: settings");
			else if (sends >= 0)
				std::snprintf(hint, sizeof(hint), "%s", volume::kSendsHint);
			else
				std::snprintf(hint, sizeof(hint), "rows: L to R");
		}
		std::snprintf(line, sizeof(line), "%-34.34s%-17.16s%.17s", title, who, hint);
		surface_.setLine(0, line);
		surface_.setLine(1, "");  // (corrjeu) no letter of the page before between the columns
		surface_.setLine(2, "");
		if (dev_.open) {
			renderDevPage();
			return;
		}
		// Lines 2-3: the values of the page, column by column.
		char buf[16];
		for (int col = 0; col < volume::kBank; col++) {
			int c = base + col;
			if (!chHasSource_[c].load(std::memory_order_relaxed)) {
				surface_.setColumn(1, col, "");
				surface_.setColumn(2, col, "");
				continue;
			}
			if (sends >= 0) {
				// (2026-11-22, console) "RV 40%": what it sends to, "+" = its own elements too.
				for (int k = 0; k < 2; k++) {
					int b = sends + k;
					volume::sendCell(buf, sizeof(buf), core::sfx::busTagOf(btype[b]), params[sendP(b, c)].getValue(), elementsSend(c, b));
					surface_.setColumn(1 + k, col, buf);
				}
				continue;
			}
			if (volPage_ == volume::P_PAN) {
				float pan = params[panP(c)].getValue();
				if (std::fabs(pan) < 0.02f)
					std::snprintf(buf, sizeof(buf), "C");
				else
					std::snprintf(buf, sizeof(buf), "%c%d", pan < 0 ? 'L' : 'R', static_cast<int>(std::lround(std::fabs(pan) * 100.f)));
			}
			else {
				float g = faderGain(params[levelP(c)].getValue());
				if (g <= 0.0001f)
					std::snprintf(buf, sizeof(buf), "-inf");
				else
					std::snprintf(buf, sizeof(buf), "%+.1fdB", 20.f * std::log10(g));
			}
			surface_.setColumn(1, col, buf);
			if (chExternal(c))  // (lot 0812H entree) a cable in: what comes in, CLIP
				inputstrip::peakText(buf, sizeof(buf), inPeakShown_[c].load(std::memory_order_relaxed), inputClip(c));
			else
				clairiere::meterText(meter_[c].value, buf, sizeof(buf));
			surface_.setColumn(2, col, buf);
		}
	}
	/// (lot 0812H entree) CLIP held 1.5 s after the last sample at the ceiling (UI thread).
	bool inputClip(int ch) {
		if (ch < 0 || ch >= kInChannels)
			return false;
		uint32_t n = inClips_[ch].load(std::memory_order_relaxed);
		if (n != inClipSeen_[ch]) {
			inClipSeen_[ch] = n;
			inClipUntil_[ch] = now_ + inputstrip::kClipHoldSeconds;
		}
		return now_ < inClipUntil_[ch];
	}
	/// (lot 0812H entree) The INPUT view (Shift + Add Effect on Volume): the tuner's
	/// bar on rows 1-6, the level that comes in on row 8, IN GAIN on encoder 1.
	void renderInputView() {
		const int ch = mixSel_, base = coreBase();
		if (now_ >= tunerNext_) {  // the pitch, ten times a second (UI thread)
			tunerNext_ = now_ + 0.1;
			tunerRing_.last(tunerBuf_, 2048);
			tunerRead_.take(inputstrip::detect(tunerBuf_, 2048, tunerRate_.load(std::memory_order_relaxed), tunerWork_), now_);
		}
		const float pk = inPeakShown_[ch].load(std::memory_order_relaxed);
		const bool clip = inputClip(ch);
		int first = -1, second = -1, shade = 0;
		if (tunerRead_.on) {
			inputstrip::barColumns(tunerRead_.cents, first, second);
			shade = inputstrip::barShade(tunerRead_.cents);
		}
		const PushColor bar = shade == 0 ? PushColor::Green : (shade == 1 ? PushColor::Yellow : PushColor::Red);
		const int lit = inputstrip::meterPads(pk);
		for (int col = 0; col < volume::kBank; col++) {
			for (int r = 0; r < kPadRows; r++) {
				PushColor pc = PushColor::Off;
				if (r <= 5) {
					if (col == first || col == second)
						pc = bar;
					else if ((col == 3 || col == 4) && r == 0)
						pc = PushColor::DarkGrey;  // where in tune is
				}
				else if (r == kPadRows - 1) {
					if (col < lit)
						pc = col >= 7 ? PushColor::Red : (col >= 6 ? PushColor::Yellow : PushColor::Green);
					if (clip && col == 7)
						pc = PushColor::Red;
				}
				surface_.setPad(r, col, pc);
			}
			bool here = base + col == ch;
			surface_.setLower(col, here ? ButtonColor::Green : ButtonColor::Off, here ? Led::Full : Led::Off);
		}
		renderSceneButtons();
		char line[kDisplayWidth + 16], title[40], who[24];
		std::snprintf(title, sizeof(title), "ch %d INPUT  TUNER + IN GAIN", ch + 1);
		std::snprintf(who, sizeof(who), "%s", chName(ch));
		std::snprintf(line, sizeof(line), "%-34.34s%-17.16s%.17s", title, who, "ShiftAddFx: back");
		surface_.setLine(0, line);
		surface_.setLine(1, "");
		surface_.setLine(2, "");
		char buf[24];
		surface_.setColumn(1, 0, "IN GAIN");
		inputstrip::gainText(buf, sizeof(buf), inGainDb_[ch].load(std::memory_order_relaxed));
		surface_.setColumn(2, 0, buf);
		surface_.setColumn(1, 1, "PEAK");
		if (clip)
			std::snprintf(buf, sizeof(buf), "CLIP");
		else if (pk < 1e-4f)
			std::snprintf(buf, sizeof(buf), "--");
		else
			std::snprintf(buf, sizeof(buf), "%ddBFS", static_cast<int>(std::lround(inputstrip::peakDb(pk))));
		surface_.setColumn(2, 1, buf);
		if (tunerRead_.on) {
			char nm[8];
			inputstrip::noteName(nm, sizeof(nm), tunerRead_.midi);
			std::snprintf(buf, sizeof(buf), "%-4s %+3d cents", nm, static_cast<int>(std::lround(tunerRead_.cents)));
			surface_.setBlock(1, 1, buf);
			inputstrip::barText(buf, sizeof(buf), tunerRead_.cents);
			surface_.setBlock(2, 1, buf);
			std::snprintf(buf, sizeof(buf), "%.1f Hz", static_cast<double>(tunerRead_.hz));
			surface_.setBlock(1, 2, buf);
		}
		else {
			surface_.setBlock(1, 1, "TUNER: play a note");
			surface_.setBlock(2, 1, "");
			surface_.setBlock(1, 2, "");
		}
		surface_.setBlock(2, 2, "A4 = 440 Hz");
		surface_.setBlock(1, 3, "");
		surface_.setBlock(2, 3, clip ? "lower IN GAIN" : "");
	}
	/// (2026-11-20, volume2) Line 1, the right end, in Device: who answers on a
	/// bus, what the glue or the ceiling takes, what COMP or DUCK takes.
	void devHint(char* out, size_t size) {
		out[0] = 0;
		if (dev_.insert) {
			std::snprintf(out, size, "AddFx: %d/2", dev_.insertSub + 1);
			return;
		}
		if (groupPage()) {  // (corr console, A16) what its COMP takes, else the pads
			const core::group::GroupBus& g = group_.g[grpShown_ % core::group::kGroups];
			if (g.set.comp > 0.f && !g.neutral())
				std::snprintf(out, size, "GR %.1fdB", static_cast<double>(g.glue.reductionDb));
			else
				std::snprintf(out, size, "pads 1-3: A B C");
			return;
		}
		switch (dev_.tab) {
			case volume::T_BUSES: {
				int b = dev_.subNow() & 3;
				if (modHint(b, out, size))  // (2026-11-23, plateau) a module's bus
					return;
				if (core::sendBus(b).owner() >= 0)
					std::snprintf(out, size, "ORAGE has it");
				else if (returnCabled(b))
					std::snprintf(out, size, "cable in RETURN");
				else if (bfx_[b] && bfx_[b]->fx.echo.waiting())
					std::snprintf(out, size, "loading engine");
				else
					std::snprintf(out, size, "%s", sfxRunning_[b].load(std::memory_order_relaxed) ? "playing" : "off / asleep");
				return;
			}
			case volume::T_COMP:
				if (chStrip_[mixSel_].comp > 0.f)
					std::snprintf(out, size, "GR %.1fdB", static_cast<double>(strips_.ch[mixSel_].reductionDb));
				return;
			case volume::T_DUCK: duckText(mixSel_, out, size); return;
			case volume::T_RETURNS: std::snprintf(out, size, "%s", duckHint()); return;
			case volume::T_MASTER:
				if (dev_.subNow() == 1 && bus_.out.ceilingOn())
					std::snprintf(out, size, "CEIL %.1fdB", static_cast<double>(ceiling_.reductionDb()));
				else if (bus_.master.glue > 0.f)
					std::snprintf(out, size, "GLUE %.1fdB", static_cast<double>(masterGlue_.reductionDb));
				return;
			default: std::snprintf(out, size, "%s", volume::machineTab(dev_.tab) ? "< > machine" : ""); return;
		}
	}
	/// (2026-11-20, volume2) Lines 2-3 of Device: the names and the values of
	/// the eight encoders.
	void renderDevPage() {
		const int sel = mixSel_;
		if (dev_.insert) {
			for (int n = 0; n < 8; n++) {
				char name[16], value[24];
				core::insertColumn(devInsert().s, dev_.insertSub, n, name, sizeof(name), value, sizeof(value));  // (A16) or a group's
				value[push::kDisplayColumnWidth] = 0;
				surface_.setColumn(1, n, name);
				surface_.setColumn(2, n, value);
			}
			return;
		}
		if (live_.overview)
			return;  // MIX 2/3: renderWallLive() writes them
		clairiere::Mix mix;
		readMix(mix);
		for (int n = 0; n < 8; n++) {
			char name[16] = "", value[24] = "";
			volume::Slot sl = volume::slotOf(dev_.tab, dev_.subNow(), n);
			switch (sl.kind) {
				case volume::K_CH:
					std::snprintf(name, sizeof(name), "%s", clairiere::kPageNames[sl.page]);
					clairiere::valueText(mix, sl.page, sel, value, sizeof(value));
					break;
				case volume::K_DETAIL:
					clairiere::detailText(mix, sl.page, sel, sl.enc, name, sizeof(name), value, sizeof(value));
					if (sl.page == clairiere::P_MASTER2 && (sl.enc == 2 || sl.enc == 4))
						std::snprintf(name, sizeof(name), "%c LOCUT", sl.enc == 2 ? 'A' : 'B');  // the low cut before bus A, B
					break;
				case volume::K_KILL:
					std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					std::snprintf(value, sizeof(value), "%s", chStrip_[sel].kill[sl.enc % 3] ? "KILL" : "-");
					break;
				case volume::K_GROOVE:  // (lot2012 rack)
					std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					groove::valueText(groove::Set::unpack(chGroove_[sel & 15]), sl.enc, value, sizeof(value));
					break;
				case volume::K_SEND: {
					// (2026-11-22, console) "A REVERB 40%": named after the bus, "+" = its elements send too.
					// (corr2 console, A15) "SND REV", "SND DLY": 7 at most, the bus's TYPE.
					int b = sl.enc & 3;
					std::snprintf(name, sizeof(name), "SND %s", core::sfx::busTag3Of(core::sfx::busType(mix.bus.ref(b))));
					std::snprintf(value, sizeof(value), "%d%%%s", static_cast<int>(std::lround(params[sendP(b, sel)].getValue() * 100.f)),
					              elementsSend(sel, b) ? "+" : "");
					break;
				}
				case volume::K_BUS: {
					core::sfx::BusRef ref = mix.bus.ref(dev_.subNow() & 3);
					if (sl.enc >= 1 && ref.family() == core::sfx::FAM_MODULE) {  // (2026-11-23, plateau) the module's own
						modColumn(dev_.subNow() & 3, ref.m->moduleKind(), sl.enc, name, sizeof(name), value, sizeof(value));
						break;
					}
					std::snprintf(name, sizeof(name), "%s", core::sfx::busKnobName(ref, sl.enc));
					core::sfx::busKnobText(ref, sl.enc, value, sizeof(value));
					break;
				}
				case volume::K_RET:
				case volume::K_MASTER: {
					std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					if (sl.kind == volume::K_RET)  // (corr2 console, A15) "RET REV", "RET DLY"
						std::snprintf(name, sizeof(name), "RET %s", core::sfx::busTag3Of(core::sfx::busType(mix.bus.ref(sl.enc & 3))));
					float g = faderGain(params[sl.kind == volume::K_RET ? retP(sl.enc) : MASTER_PARAM].getValue());
					if (g <= 0.0001f)
						std::snprintf(value, sizeof(value), "-inf");
					else
						std::snprintf(value, sizeof(value), "%+.1fdB", 20.f * std::log10(g));
					break;
				}
				case volume::K_RETDUCK: {
					std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					float v = sl.enc == 0 ? bus_.sc.retA : sl.enc == 1 ? bus_.sc.retB : bus_.retDuck[(sl.enc - 2) & 1];
					std::snprintf(value, sizeof(value), v <= 0.f ? "off" : "%d%%", static_cast<int>(std::lround(v * 100.f)));
					break;
				}
				case volume::K_QUANT:
					std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					std::snprintf(value, sizeof(value), "%s", volume::kQuantNames[muteQuant_]);
					break;
				case volume::K_GLIDE:
					std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					std::snprintf(value, sizeof(value), "%s", livecore::glideName(glide_));
					break;
				case volume::K_ORDER:
					std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					std::snprintf(value, sizeof(value), "%s", chOrder_.load() == chorder::BY_MACHINE ? "MACHINE" : "PLACE");
					break;
				case volume::K_GROUP:  // (lot 1212 jointures)
					if (dev_.subNow() == 2 && dev_.tab == volume::T_MIX)  // (corr console, A16) on GROUP: "CH 3"
						std::snprintf(name, sizeof(name), "CH %d", sel + 1);
					else
						std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					std::snprintf(value, sizeof(value), "%s", vca::kGroupNames[vca_.of[sel & 15]]);
					break;
				case volume::K_GRPSEL:  // (corr console, A16) MIX 3/3 GROUP
				case volume::K_GRPINS:
				case volume::K_GRPMIX:
				case volume::K_GRPCOMP:
				case volume::K_GRPLEVEL: {
					const int k = math::clamp(grpShown_, 0, core::group::kGroups - 1);
					const core::group::GroupBus& g = group_.g[k];
					std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					if (sl.kind == volume::K_GRPSEL) {
						int n = 0;
						for (int c = 0; c < kChannels; c++)
							n += vca_.of[c] == k + 1;
						std::snprintf(value, sizeof(value), "%s %dch", core::group::kNames[k], n);
					}
					else if (sl.kind == volume::K_GRPINS) {
						int f = sl.enc ? g.ins->s.fx2 : g.ins->s.fx;
						std::snprintf(value, sizeof(value), "%s", f == core::IFX_NONE ? "-" : core::insertSpec(f).name);
					}
					else if (sl.kind == volume::K_GRPMIX)
						std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(std::lround((sl.enc ? g.ins->s.mix2 : g.ins->s.mix) * 100.f)));
					else if (sl.kind == volume::K_GRPCOMP)
						core::group::compText(g.set.comp, value, sizeof(value));
					else
						vca::Groups::dbText(vca_.db[k], value, sizeof(value));
					break;
				}
				case volume::K_VCA:
					std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					vca::Groups::dbText(vca_.db[sl.enc % vca::kGroups], value, sizeof(value));
					break;
				case volume::K_AMP:  // (lot1512 sounddesign)
					coreAmpPage_.ampColumn(coreMod_->in, sl.enc, name, sizeof(name), value, sizeof(value));
					break;
				case volume::K_RACKNRG:  // (lot 0812B)
					std::snprintf(name, sizeof(name), "%s", volume::slotName(sl));
					std::snprintf(value, sizeof(value), "%s", core::kReachNames[math::clamp(core::rackReach().load(), 0, core::kReaches - 1)]);
					break;
				case volume::K_RACKLFO:
					std::snprintf(name, sizeof(name), "%s", clairiere::kRackLfoNames[sl.enc]);
					rackLfo_.knobText(sl.enc, value, sizeof(value));
					break;
				default: break;
			}
			value[push::kDisplayColumnWidth] = 0;
			core::words::fit7(name);  // (corr2 surface, S2 / X4) seven letters: "CEILREL", "KILLMID", "RACKNRG"
			surface_.setColumn(1, n, name);
			surface_.setColumn(2, n, value);
		}
	}

	/// A page of one encoder a channel: line 2 the meters (COMP: what the 2A
	/// takes), line 3 the values.
	void renderChannelPage(int page) {
		clairiere::Mix mix;
		readMix(mix);
		char buf[16];
		for (int c = 0; c < kChannels; c++) {
			if (page == clairiere::P_COMP && chStrip_[c].comp > 0.f)
				std::snprintf(buf, sizeof(buf), "GR %.1f", static_cast<double>(strips_.ch[c].reductionDb));
			else if (page == clairiere::P_DUCK && chStrip_[c].duck > 0.f)
				duckText(c, buf, sizeof(buf));  // (2026-11-12) what it takes now, SELF, +M
			else
				clairiere::meterText(meter_[c].value, buf, sizeof(buf));
			surface_.setColumn(1, c, chHasSource_[c].load(std::memory_order_relaxed) ? buf : "");
			clairiere::valueText(mix, page, c, buf, sizeof(buf));
			surface_.setColumn(2, c, buf);
		}
	}
	/// (2026-11-05) A page of eight settings: line 2 the names, line 3 the values.
	void renderDetailPage(int page) {
		clairiere::Mix mix;
		readMix(mix);
		for (int n = 0; n < 8; n++) {
			char name[16], value[16];
			clairiere::detailText(mix, page, mixSel_, n, name, sizeof(name), value, sizeof(value));
			if (int k = clairiere::rackLfoKnob(page, n); k >= 0) {  // (2026-11-13, r1) the RACK LFO
				std::snprintf(name, sizeof(name), "%s", clairiere::kRackLfoNames[k]);
				rackLfo_.knobText(k, value, sizeof(value));
			}
			core::words::fit7(name);  // (corr2 surface, S2 / X4) seven letters ("LFORATE", "ELSENDS")
			surface_.setColumn(1, n, name);
			surface_.setColumn(2, n, value);
		}
	}
	/// (2026-11-05) Line 1, block 4, on the other pages: who answers on the bus,
	/// what the master's glue takes, whose detail this is.
	const char* detailHint(int page) {
		static thread_local char buf[24];
		if (page == clairiere::P_REVERB || page == clairiere::P_ECHO) {
			int b = page == clairiere::P_REVERB ? 0 : 1;
			if (core::sendBus(b).owner() >= 0)
				return "ORAGE has the bus";
			if (returnCabled(b))
				return "cable in RETURN";
			if (bfx_[b] && bfx_[b]->fx.echo.waiting())  // (2026-11-13) its memory is being made
				return "loading engine";
			return sfxRunning_[b].load(std::memory_order_relaxed) ? "shared: playing" : "shared: off";
		}
		if (page == clairiere::P_MASTER) {
			if (bus_.master.glue > 0.f)
				std::snprintf(buf, sizeof(buf), "GR %.1fdB", static_cast<double>(masterGlue_.reductionDb));
			else
				std::snprintf(buf, sizeof(buf), "master bus");
			return buf;
		}
		if (page == clairiere::P_SCBUS)  // (2026-11-12) who answers on the bus
			return duckHint();
		if (clairiere::isInsertPage(page)) {  // (2026-11-12) whose insert; Add Effect = the other page
			std::snprintf(buf, sizeof(buf), "ch %d  AddFx: %d/2", mixSel_ + 1, clairiere::insertSub(page) + 1);
			return buf;
		}
		if (page == clairiere::P_XONE)  // (lot 2412)
			return masterXone_.open(bus_.xone.set()) ? "open: not there" : "on the master";
		if (page == clairiere::P_MASTER2) {  // (2026-11-12) what the ceiling takes
			if (!bus_.out.ceilingOn())
				return "ceiling OFF";
			std::snprintf(buf, sizeof(buf), "CEIL GR %.1fdB", static_cast<double>(ceiling_.reductionDb()));
			return buf;
		}
		if (page == clairiere::P_CUE) {  // (2026-11-05) wave 3: who is in the headphones
			int at = std::snprintf(buf, sizeof(buf), cue_.any() ? "CUE:" : "nothing cued");
			for (int c = 0; c < kChannels && at > 0 && at < static_cast<int>(sizeof(buf)); c++)
				if (cue_.cued(c))
					at += std::snprintf(buf + at, sizeof(buf) - at, " %d", c + 1);
			return buf;
		}
		if (clairiere::isChannelDetail(page)) {
			if (page == clairiere::P_COMPD && chStrip_[mixSel_].comp > 0.f)
				std::snprintf(buf, sizeof(buf), "GR %.1fdB", static_cast<double>(strips_.ch[mixSel_].reductionDb));
			else
				std::snprintf(buf, sizeof(buf), "ch %d (Sel)", mixSel_ + 1);
			return buf;
		}
		return "Mute/Solo + pad";
	}
	/// What DUCK has to follow: somebody publishing a kick on the bus.
	/// (2026-11-12) Who answers on it (SC BUS: KEY FORET live, GHOST, CH n,
	/// CLOCK), and why nothing dips when nobody does.
	const char* duckHint() const {
		static thread_local char buf[24];
		switch (scState_.load(std::memory_order_relaxed)) {
			case core::ScConductor::ST_GHOST: return "KEY GHOST";
			case core::ScConductor::ST_CLOCK: return "KEY CLOCK";
			case core::ScConductor::ST_CHANNEL:
				std::snprintf(buf, sizeof(buf), "KEY CH %d", bus_.sc.keyChannel() + 1);
				return buf;
			default: break;
		}
		if (bus_.sc.keyIndex() == core::SCKEY_CLOCK)
			return "CLOCK: press Play";
		if (core::SidechainBus::get().anyCell(rackFrame_))
			return "KEY FORET live";
		if (bus_.sc.ghost >= 0.5f)
			return "GHOST: press Play";
		return "no kick: GHOST 4/4";  // nothing dips: no FORET, no ghost (SC BUS, encoder 2)
	}
	/// (2026-11-12) Line 2 of DUCK 1/4 over a channel that ducks: what it
	/// takes now ("GR -6.0"), "SELF" when it is the kick under its own bus,
	/// "+M" when its machine ducks it as well.
	void duckText(int c, char* out, size_t size) {
		uint8_t f = duckFlags_[c].load(std::memory_order_relaxed);
		float g = strips_.ch[c].duckGain;
		bool dipping = g < 0.995f && g > 0.f;
		double db = dipping ? static_cast<double>(20.f * std::log10(g)) : 0.0;
		if (f & 1)
			std::snprintf(out, size, dipping ? "SELF%.0f" : "SELF", db);  // the kick under its own kick
		else if (f & 2)
			std::snprintf(out, size, dipping ? "%.1f+M" : "+M", db);    // ducked twice
		else
			std::snprintf(out, size, dipping ? "GR %.1f" : "GR 0", db);
	}
	/// A column of an EQ page: rows 1-3 the kills (red = the band is gone),
	/// rows 4-8 the band of the page, lit from row 6 (flat) to its value.
	void renderEqColumn(int c, PushColor hue, bool muted) {
		if (!chHasSource_[c].load(std::memory_order_relaxed)) {
			for (int r = 0; r < kPadRows; r++)
				surface_.setPad(r, c, PushColor::DarkGrey);
			return;
		}
		const clairiere::Settings& st = chStrip_[c];
		for (int r = 0; r < clairiere::kKillRows; r++)
			surface_.setPad(r, c, st.kill[r] ? PushColor::Red : dark(hue));
		int band = clairiere::bandOf(nav_.page);
		int flat = clairiere::kKillRows + 2;
		int at = st.kill[band] ? clairiere::kKillRows : clairiere::eqRowOf(st.eq[band]);
		for (int r = clairiere::kKillRows; r < kPadRows; r++) {
			bool between = (r >= flat && r <= at) || (r <= flat && r >= at);
			PushColor col = r == at ? (st.kill[band] ? PushColor::Red : (c == mixSel_ ? PushColor::White : light(hue)))
			              : between ? (muted ? dark(hue) : hue)
			              : r == flat ? PushColor::DarkGrey : PushColor::Off;
			surface_.setPad(r, c, col);
		}
	}
	/// (2026-11-12) A column of DUCK 1/4: the channel's depth in eight steps
	/// (a pad = that depth, the top lit pad again = off), the top of it red
	/// as far as the channel dips now: the pumping of the whole rack at a glance.
	void renderDuckColumn(int c, PushColor hue, bool muted) {
		if (!chHasSource_[c].load(std::memory_order_relaxed)) {
			for (int r = 0; r < kPadRows; r++)
				surface_.setPad(r, c, PushColor::DarkGrey);
			return;
		}
		int steps = clairiere::duckRowOf(chStrip_[c].duck);
		float g = strips_.ch[c].duckGain;
		int red = std::min(steps, static_cast<int>(std::lround((1.f - std::max(0.f, std::min(1.f, g))) * kPadRows)));
		for (int r = 0; r < kPadRows; r++) {
			PushColor col = PushColor::Off;
			if (r < steps)
				col = r >= steps - red ? PushColor::Red : (muted ? dark(hue) : (c == mixSel_ ? hue : dim(hue)));
			surface_.setPad(r, c, col);
		}
	}
	/// Device in Volume: line 4 names the tabs of the row under it. (lot2012
	/// reverbes) BUSES reads "REV BUS": the reverb's TYPE is there (encoder 1).
	void renderTabNames() {
		char buf[16];
		surface_.setLine(3, "");  // (corrjeu) nothing left between two names
		for (int t = 0; t < volume::kTabs; t++) {
			const char* nm = volume::tabLabel(t);
			if (t == dev_.tab && !dev_.insert)
				std::snprintf(buf, sizeof(buf), "[%s]", t == volume::T_BUSES ? "REVBUS" : nm);
			else
				std::snprintf(buf, sizeof(buf), "%s", nm);
			surface_.setColumn(3, t, buf);
		}
	}

	void renderMood() {
		int moodIdx = transport_.mood.load(std::memory_order_relaxed);
		int root = transport_.root.load(std::memory_order_relaxed);
		const theory::Scale& s = theory::mood(moodIdx);
		surface_.clearPads();
		// Top row: the scales of the page (core/ScalePages.hpp); the one asked blinks.
		scalePage_.drawRow(surface_, moodIdx, keys_.pending ? keys_.next.mood : -1);
		// Rows 3-4: the 12 pitch classes from the root, lit when in scale.
		PushColor moodCol = static_cast<PushColor>(s.padColor);
		for (int k = 0; k < 12; k++) {
			int row = k < 8 ? 4 : 3;
			int col = k < 8 ? k : k - 8;
			bool in = theory::inScale(s, root, root + k);
			surface_.setPad(row, col, in ? (k == 0 ? PushColor::White : moodCol) : PushColor::DarkGrey);
		}
		// Rows 0-1: piano keys.
		for (int c = 0; c < 7; c++)
			surface_.setPad(0, c, kWhiteKeys[c] == root ? PushColor::White : PushColor::Grey);
		for (int c = 0; c < 8; c++) {
			int pc = blackKeyAt(c);
			if (pc >= 0)
				surface_.setPad(1, c, pc == root ? PushColor::White : PushColor::DarkGrey);
		}
		for (int i = 0; i < kRowButtons; i++)
			surface_.setLower(i, ButtonColor::Off);
		// (2026-11-05) The key asked for the next bar blinks; the scene buttons
		// are the key memories (amber = stored, green = the key now, blinking =
		// the key asked).
		livecore::Key now = currentKey();
		if (keys_.pending) {
			const livecore::Key& k = keys_.next;
			if (k.root != root) {
				for (int c = 0; c < 7; c++)
					if (kWhiteKeys[c] == k.root)
						surface_.setPad(0, c, PushColor::White, PadAnim::BlinkQuarter, PushColor::Off);
				for (int c = 0; c < 8; c++)
					if (blackKeyAt(c) == k.root)
						surface_.setPad(1, c, PushColor::White, PadAnim::BlinkQuarter, PushColor::Off);
			}
		}
		for (int i = 0; i < kSceneButtons; i++) {
			if (!keys_.has(i))
				surface_.setScene(i, ButtonColor::Off);
			else if (keys_.pending && keys_.mem[i] == keys_.next)
				surface_.setScene(i, ButtonColor::Green, Led::Blink);
			else if (keys_.mem[i] == now)
				surface_.setScene(i, ButtonColor::Green, Led::Full);
			else
				surface_.setScene(i, ButtonColor::Amber, Led::Dim);
		}

		char buf[24];
		std::snprintf(buf, sizeof(buf), "Mood: %s", s.name);
		surface_.setBlock(0, 0, buf);
		std::snprintf(buf, sizeof(buf), "Root: %s", theory::noteName(root));
		surface_.setBlock(0, 1, buf);
		surface_.setBlock(0, 2, s.mode);
		if (keys_.pending) {
			std::snprintf(buf, sizeof(buf), "NEXT %s %s", theory::noteName(keys_.next.root), theory::mood(keys_.next.mood).name);
			surface_.setBlock(0, 3, buf);
		}
		else if (!running_ && (outputs[SCALE_OUTPUT].isConnected() || outputs[QUANT_OUTPUT].isConnected()))
			// (2026-11-19, REANALYSE4 console) The key goes out to the modular too.
			surface_.setBlock(0, 3, outputs[SCALE_OUTPUT].isConnected() ? "SCALE OUT patched" : quantChord_.load() ? (quantMix_.load() ? "QUANT OUT: mix" : "QUANT OUT: chord") : "QUANT OUT patched");
		else
			surface_.setBlock(0, 3, running_ ? "bar, Shift = now" : "top:MOOD low:ROOT");
		surface_.setLine(1, "");  // (corrjeu) no letter of the page before between the columns
		surface_.setLine(2, "");
		surface_.setColumn(1, 0, "Mood");
		surface_.setColumn(1, 1, "Root");
		surface_.setColumn(2, 0, s.name);
		surface_.setColumn(2, 1, theory::noteName(root));
		for (int i = 2; i < 8; i++) {
			surface_.setColumn(1, i, "");
			surface_.setColumn(2, i, "");
		}
		// (2026-11-17, SONS3 jeu) TUNING, HUMAN, the focused machine's HUMAN; the keys' tuning, the families.
		jeu_.drawScales(surface_, root, moodIdx, focused_ ? focused_->pushName() : "",
		                focused_ && focused_->feelUsed.load(std::memory_order_relaxed) ? &focused_->feelSet : nullptr);
		if (const int pm = proposedMood(); pm >= 0) {  // (lot1512 son, 7) encoder 6: the genre's mode, "=" when it plays
			surface_.setColumn(1, 5, core::genreName(focused_->browseGenreOfGen()));
			char gm[16];
			std::snprintf(gm, sizeof(gm), "%s%s", pm == moodIdx ? "=" : ">", theory::mood(pm).name);
			surface_.setColumn(2, 5, gm);
		}
		// (GAMMES) The page, the notes; a tuning took the theory name's place: it goes to the last block.
		scalePage_.drawText(surface_, root, moodIdx);
		if ((jeu_.tuning != 0 || jeu_.missing) && !keys_.pending)
			surface_.setBlock(0, 3, s.mode);
	}

	void drawPaletteTest(int page) {
		for (int r = 0; r < kPadRows; r++)
			for (int c = 0; c < kPadCols; c++)
				surface_.setPad(r, c, static_cast<PushColor>(page * kPadCount + r * kPadCols + c));
		char buf[kDisplayBlockWidth + 1];
		surface_.setBlock(0, 0, "PALETTE TEST");
		std::snprintf(buf, sizeof(buf), "page %d: %d-%d", page, page * kPadCount, page * kPadCount + 63);
		surface_.setBlock(0, 1, buf);
		surface_.setBlock(0, 2, "idx = base+row*8");
		surface_.setBlock(0, 3, "+col, row0=bottom");
		surface_.setLine(1, "");
		surface_.setLine(2, "");
		surface_.setBlock(3, 0, "compare with the");
		surface_.setBlock(3, 1, "screen, then menu");
		surface_.setBlock(3, 2, "> Palette test");
		surface_.setBlock(3, 3, "> Off");
	}

	/// Instruments leave the registry with the engine stopped (their onRemove),
	/// so a pointer checked here is good for the whole frame. The registry is
	/// only scanned when something was added or removed since the last frame:
	/// one atomic load per sample otherwise.
	void checkRegistry() {
		const core::Registry& reg = core::Registry::get();
		uint32_t gen = reg.generation.load(std::memory_order_acquire);
		if (gen == registrySeen_)
			return;
		registrySeen_ = gen;
		machinesSeen();  // (corrmod, M17)
		if (focused_ && reg.resolve(focusedRef_) != focused_)
			focused_ = nullptr;
		if (host_ && reg.resolve(hostRef_) != host_)
			host_ = nullptr;
		for (auto& s : slots_)
			if (s && !reg.contains(s))
				s = nullptr;
		for (auto& o : sessionOwner_)
			o = nullptr;
	}

	// -------------------------------------------------------------------------
	// =====================================================================================
	// (2026-11-05) wave 3, zone MIX: RACK MACROS (core/RackMacro.hpp), the RACK
	// CROSSFADER (core/RackXfade.hpp), the CUE (core/Cue.hpp). Core's glue only:
	// the logic is Rack-free in those headers (tests/test_rackmix.cpp).
	// =====================================================================================
	/// The macro a finger is on (the RACK MACRO page), -1 = none.
	int macroTouched() const {
		for (int n = 0; n < core::kRackMacros; n++)
			if (encTouched_[n])
				return n;
		return -1;
	}
	/// Device on the Session page. True = the RACK MACRO page's: from the rack
	/// view it opens; on it, a finger on a macro = LEARN, no finger = back to
	/// the machine chosen (the rack view when none has a LIVE page).
	bool macroDevice() {
		if (macroView_) {
			int n = macroTouched();
			if (n >= 0) {
				macroLearnOn(n);
				return true;
			}
			macroView_ = false;
			Instrument* f = rowFocus();
			deckRack_ = liveId(f) < 0;
			deckShowUntil_ = now_ + kNoticeSeconds;
			if (deckRack_)
				sessionSay("ENCODERS > RACK: LIVE 1 of each column   Device = RACK MACRO");
			else
				sessionSay("ENCODERS > %s   Device = rack", f->pushName());
			return true;
		}
		if (!deckRack_ || sessionDeck_.touched)
			return false;
		macroView_ = true;
		deckShowUntil_ = now_ + kNoticeSeconds;
		sessionSay("RACK MACRO: finger + Device = LEARN, + User = name, + Delete = clear");
		return true;
	}
	/// LEARN for macro `n`: the page closes, the machines' encoders join it.
	void macroLearnOn(int n) {
		macro_.learn(n, core::MacroBus::get());
		macro_.said[0] = 0;
		pages_.close();
		char name[16];
		macro_.set.label(n, name, sizeof(name));
		say("%s LEARN: go to a machine, turn what it takes   Session = done", name);
	}
	/// Session pressed while a macro learns: done, the page comes back on the macros.
	void macroLearnOff() {
		int n = macro_.learning;
		macro_.learn(-1, core::MacroBus::get());
		macroView_ = true;
		char name[16];
		macro_.set.label(n, name, sizeof(name));
		int c = core::MacroSet::valid(n) ? macro_.set.m[n].count() : 0;
		sessionSay("%s: LEARN off, %d control%s   a finger on it = the list", name, c, c == 1 ? "" : "s");
	}
	void macroTurn(int n, int delta) {
		if (macroModHeld_ && core::MacroSet::valid(n)) {  // (2026-11-14, r2) the RACK LFO's depth
			float d = macroLfo_[n] + static_cast<float>(delta) * (shift_ ? 0.002f : 0.01f);
			d = d < -1.f ? -1.f : (d > 1.f ? 1.f : d);
			macroLfo_[n] = std::fabs(d) < 1e-4f ? 0.f : d;
			char name[16];
			macro_.set.label(n, name, sizeof(name));
			sessionSay("%s: RACK LFO %+d%%   (0 = still)", name, static_cast<int>(std::lround(macroLfo_[n] * 100.f)));
			deckShowUntil_ = now_ + kNoticeSeconds;
			return;
		}
		if (!core::MacroSet::valid(n)) return;
		const float from = macro_.set.m[n].value;
		if (macro_.turn(n, delta, shift_, core::MacroBus::get()))
			reportMacro(n, from, mixEncoder_);
		macroGone(n);
		deckShowUntil_ = now_ + kNoticeSeconds;
	}
	// (corrmod, M17) The machines of the rack by their module id, in the order they
	// came: a macro whose machine was removed takes the one put back since (same
	// name, the only one), else the screen says what it no longer drives.
	struct MachineSeen {
		int64_t id = -1;
		uint32_t born = 0, died = 0;  // 0 = still there
	};
	static constexpr int kMachinesSeen = 2 * core::Registry::kMaxInstruments;
	MachineSeen machines_[kMachinesSeen];
	uint32_t machineClock_ = 0;
	void machinesSeen() {
		machineClock_++;
		uint64_t here[(kMachinesSeen + 63) / 64] = {};
		core::Registry::get().forEach([&](Instrument* i) {
			int at = -1, free = -1;
			for (int k = 0; k < kMachinesSeen; k++) {
				if (machines_[k].id == i->id && machines_[k].born)
					at = k;
				if (machines_[k].born && !machines_[k].died)
					continue;  // there
				if (free < 0 || (machines_[free].born && machines_[k].died < machines_[free].died))
					free = k;  // an empty place (died 0), else the one gone first
			}
			if (at < 0) {
				if (free < 0)
					return;
				at = free;
				machines_[at].id = i->id;
				machines_[at].born = machineClock_;
			}
			machines_[at].died = 0;
			here[at / 64] |= uint64_t(1) << (at % 64);
		});
		for (int k = 0; k < kMachinesSeen; k++)
			if (machines_[k].born && !machines_[k].died && !(here[k / 64] >> (k % 64) & 1))
				machines_[k].died = machineClock_;
	}
	/// Macro `n` turned: its controls whose machine left.
	void macroGone(int n) {
		if (!core::MacroSet::valid(n))
			return;
		const core::Registry& reg = core::Registry::get();
		core::Macro& mc = macro_.set.m[n];
		int64_t back[core::kMacroTargets];
		int gone = 0, taken = 0;
		const char* who = "";
		for (int i = 0; i < core::kMacroTargets; i++) {
			const core::MacroTarget& t = mc.t[i];
			back[i] = -1;
			if (!t.used() || t.module == id)
				continue;
			bool there = false;
			uint32_t died = 0;
			for (const MachineSeen& m : machines_)
				if (m.id == t.module && m.born) {
					there = !m.died;
					died = m.died;
				}
			if (there)
				continue;
			int found = 0;
			reg.forEach([&](Instrument* inst) {
				char name[sizeof(t.who)];
				std::snprintf(name, sizeof(name), "%s", inst->pushName());
				if (!t.who[0] || std::strcmp(name, t.who) != 0)
					return;
				for (const MachineSeen& m : machines_)
					if (m.id == inst->id && m.born && m.born > died) {
						found++;
						back[i] = inst->id;
					}
			});
			if (found != 1)
				back[i] = -1;
			gone += back[i] < 0;
			taken += back[i] >= 0;
			who = t.who;
		}
		if (!gone && !taken)
			return;
		char name[16];
		macro_.set.label(n, name, sizeof(name));
		if (taken) {
			for (int i = 0; i < core::kMacroTargets; i++)
				if (back[i] >= 0)
					mc.t[i].module = back[i];
			core::MacroBus::get().writeMacro(macro_.set, n);
		}
		if (gone)
			sessionSay("%s: %s is gone, %d of %d controls lost   (Delete + its finger = clear)", name, who[0] ? who : "a machine", gone, mc.count());
		else
			sessionSay("%s: the new %s takes its place (%d control%s)   Undo = back", name, who, taken, taken == 1 ? "" : "s");
	}
	/// (2026-11-14, r2) Each rack macro as it plays, the RACK LFO with it: on the
	/// rack bus for the routes (core/RackMod.hpp, source MACRO n), and written to
	/// its targets every 16 samples while the LFO animates it (once more when
	/// it stops: back to the macro's own value).
	void processMacroLfo() {
		if (macroDiceAt_ >= 0 && (!running_ || transport_.tick.load(std::memory_order_relaxed) >= macroDiceAt_)) {
			macroDiceAt_ = -1;  // (lot2012 core2) the DICE of the macros lands on its bar line
			macroDiceNow();
		}
		core::RackMod& rm = core::RackMod::get();
		float lfo = rm.lfo.load(std::memory_order_relaxed);
		bool tick = (++macroLfoCount_ & 15) == 0;
		core::MacroBus& bus = core::MacroBus::get();
		for (int n = 0; n < core::kRackMacros; n++) {
			const core::Macro& mc = macro_.set.m[n];
			float d = macroLfo_[n];
			float eff = d != 0.f ? core::macroClamp01(mc.value + d * lfo) : mc.value;
			rm.publishMacro(n, eff);
			if (!tick || (d == 0.f && !macroLfoWas_[n]))
				continue;
			macroLfoWas_[n] = d != 0.f;
			for (int i = 0; i < core::kMacroTargets; i++) {
				const core::MacroTarget& t = mc.t[i];
				if (t.used())
					bus.write(n * core::kMacroTargets + i, t.module, t.target, t.busKind(), t.at(eff), t.at(0.f), t.at(1.f), t.busMax());
			}
		}
	}
	/// A finger on (or off) an encoder of the RACK MACRO page: Delete held =
	/// that macro's controls cleared. True = taken (the deck does not see it).
	bool macroTouch(int n, bool down) {
		if (!down)
			macro_.undo.endGesture();
		if (!down || !pages_.up(Overlay::Session) || !macroView_)
			return false;
		if (deleteHeld_) {
			macro_.clear(n, core::MacroBus::get());
			sessionSay("%s", macro_.said);
		}
		deckShowUntil_ = now_ + kNoticeSeconds;
		return true;
	}
	void macroUndo(bool redo) {
		macroDiceAt_ = -1;  // (lot2012 core2) a DICE waiting is dropped
		macro_.undoPress(redo, core::MacroBus::get());
		sessionSay("%s", macro_.said);
	}
	/// (lot2012 core2) New on the RACK MACRO page: the macros that drive something
	/// drawn, on the next bar line (clock stopped: at once); New again = taken back.
	void macroDicePress() {
		if (!running_) {
			macroDiceNow();
			return;
		}
		if (macroDiceAt_ >= 0) {
			macroDiceAt_ = -1;
			sessionSay("DICE macros: taken back");
			return;
		}
		const int64_t t = transport_.tick.load(std::memory_order_relaxed);
		macroDiceAt_ = core::meter::nextBar(t);
		sessionSay("DICE macros on the bar   New again = taken back");
	}
	void macroDiceNow() {
		macroDiceSeed_ ^= static_cast<uint32_t>(transport_.tick.load(std::memory_order_relaxed)) * 2654435761u;
		if (macroDiceSeed_ == 0)
			macroDiceSeed_ = 0x6D2B79F5u;
		macro_.dice(macroDiceSeed_, core::MacroBus::get());
		sessionSay("%s", macro_.said);
	}
	/// A finger on a macro + User: its NAME (8 characters, the eight encoders).
	void openMacroName(int n) {
		if (!core::MacroSet::valid(n))
			return;
		macroName_.start(macro_.set.m[n].name);
		std::snprintf(macroName_.from, sizeof(macroName_.from), "MACRO %d", n + 1);
		std::snprintf(macroName_.msg, sizeof(macroName_.msg), "turn encoders 1-8   User = this name   Delete = keep");
		macroNameOf_ = n;
	}
	bool macroNameEvent(const PushEvent& e) {
		if (!pages_.up(Overlay::Session) || macroNameOf_ < 0) {
			macroName_.close();
			macroNameOf_ = -1;
			return false;
		}
		core::NamePage::Act act = core::NamePage::kNone;
		bool taken = macroName_.onEvent(e, act);
		int n = macroNameOf_;
		if (act == core::NamePage::kConfirm) {
			char text[core::NamePage::kLen + 1];
			macroName_.name(text, sizeof(text));
			macro_.rename(n, text);
			macroName_.close();
			macroNameOf_ = -1;
			sessionSay("%s", macro_.said);
		}
		else if (act == core::NamePage::kCancel) {
			macroNameOf_ = -1;
			sessionSay("MACRO %d: its name kept", n + 1);
		}
		return taken;
	}
	/// The RACK MACRO page: line 1 says it, lines 2-3 the eight macros.
	void renderMacroDeck() {
		int held = macroTouched();
		sessionCanvas_.setBlock(0, 2, "RACK MACRO");
		sessionCanvas_.setBlock(0, 3, held >= 0 ? "Device = LEARN" : "Device = back");
		for (int n = 0; n < core::kRackMacros; n++) {
			char name[16], value[16];
			macro_.set.label(n, name, sizeof(name));
			if (macro_.set.m[n].count() == 0)
				std::snprintf(value, sizeof(value), "--");
			else
				core::MacroSet::valueText(macro_.set.m[n].value, value, sizeof(value));
			sessionCanvas_.setColumn(1, n, name);
			sessionCanvas_.setColumn(2, n, value);
		}
	}
	/// Line 4: a macro learning (what it took last), or the controls of the macro under the finger.
	bool macroLine() {
		char line[200];
		if (macro_.learning >= 0) {
			char name[16];
			macro_.set.label(macro_.learning, name, sizeof(name));
			if (macro_.said[0])
				std::snprintf(line, sizeof(line), "%s   Session = done", macro_.said);
			else
				std::snprintf(line, sizeof(line), "%s LEARN: turn the controls it takes, any machine   Session = done", name);
			surface_.setLine(3, line);
			return true;
		}
		if (!pages_.up(Overlay::Session) || !macroView_ || macroName_.open)
			return false;
		int n = macroTouched();
		if (n < 0)
			return false;
		macro_.listText(n, line, sizeof(line));
		surface_.setLine(3, line);
		return true;
	}
	/// (dekel vue) CORE FX of the machines (core/SharedFxPage.hpp): their turns
	/// on REVERB / ECHO applied here, as the console's encoders do (one Undo
	/// entry a gesture), then the settings and the state of the buses published.
	int sharedFxState(int b) {
		if (core::sendBus(b).owner() >= 0)
			return core::SFS_ORAGE;
		if (returnCabled(b))
			return core::SFS_CABLE;
		if (bfx_[b] && bfx_[b]->fx.echo.waiting())
			return core::SFS_LOADING;
		return sfxRunning_[b].load(std::memory_order_relaxed) ? core::SFS_PLAYING : core::SFS_OFF;
	}
	void processSharedFxLink(int64_t frame) {
		core::SharedFxLink& link = core::sharedFxLink();
		core::sharedFxService(link, frame, bus_.reverb, bus_.echo, sharedFxState(0), sharedFxState(1), [this]() {
			clairiere::Mix m;
			readMix(m);
			if (clairiere::Mix* s = undo_.keepGesture(777000, "%s", "CORE FX (a machine)"))
				*s = m;
		});
	}
	/// (2026-11-22, console) CORE BUSES of the machines (core/CoreBuses.hpp), in
	/// place of CORE FX: their turns on the TYPE and the return of the four
	/// buses applied here (one Undo entry a gesture), then the buses published.
	void busesNow(int* type, float* ret, int* state) {
		for (int b = 0; b < kBuses; b++) {
			core::sfx::BusRef ref = bus_.ref(b);
			type[b] = core::sfx::busType(ref);
			ret[b] = params[retP(b)].getValue();
			state[b] = sharedFxState(b);
		}
	}
	void processBusesLink(int64_t frame) {
		core::BusesLink& link = core::busesLink();
		int type[kBuses], state[kBuses];
		float ret[kBuses];
		const bool read = link.due(frame) || link.pending();  // else nothing to publish, no turn to take
		if (read)
			busesNow(type, ret, state);
		bool moved = read && core::busesService(link, frame, type, ret, state,
			[this]() {
				clairiere::Mix m;
				readMix(m);
				if (clairiere::Mix* s = undo_.keepGesture(777001, "%s", "CORE BUSES (a machine)"))
					*s = m;
			},
			[this](int role, int delta, bool fine) {
				int b = core::coreBusOf(role);
				if (core::coreBusIsType(role)) {
					core::sfx::BusRef ref = bus_.ref(b);
					int was = core::sfx::busType(ref);
					int t = core::sfx::busTypeStep(was, delta, fine);  // (lot2012 reverbes) in kBusTypeOrder
#ifdef PUSHRACK_APP
					// (29/12) PLATEAU and CHRONO are modules of the rack, not in Sylve: walked over (a bus on one is silent).
					for (int k = 0; k < 4 && core::sfx::moduleOfBusType(t) != static_cast<int>(core::sfx::MOD_NONE); k++) {
						const int next = core::sfx::busTypeStep(t, delta > 0 ? 1 : -1);
						if (next == t)
							t = was;
						else
							t = next;
					}
#endif
					if (t == was)
						return false;
					core::sfx::setBusType(ref, t);
					return true;
				}
				float v = params[retP(b)].getValue();
				float to = math::clamp(v + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f), 0.f, 1.f);
				params[retP(b)].setValue(to);
				return to != v;
			});
		moved |= link.drainSets([this](int role, float v) {  // (jeu, 25/12) Undo on a machine's CORE BUSES
			const int b = core::coreBusOf(role);
			if (core::coreBusIsType(role)) {
				core::sfx::BusRef ref = bus_.ref(b);
				core::sfx::setBusType(ref, static_cast<int>(v));
			}
			else
				params[retP(b)].setValue(v);
		});
		if (moved) {
			busesNow(type, ret, state);
			link.publish(frame, type, ret, state, true);
		}
	}
	/// Core's menu asks, the turns LEARN took, the crossfader dropped by another scene.
	void processRackMix() {
		core::MacroBus& bus = core::MacroBus::get();
		core::MacroLearnTurn t;
		while (bus.take(t)) {
			if (macro_.learning < 0 && xlLearn_)
				xlLearnTake(t);  // (lot 0612, xlultime) the XL learns
			else
				macro_.take(t);
		}
		// (2026-11-13, r1) The macros that target Core's common effects.
		if (bus.generation.load(std::memory_order_acquire) != fxMacroRx_.seen) {
			core::corefx::Fx fx = coreFx();
			fxMacroRx_.take(id, bus, [&fx](int, int target, float v) { core::corefx::write(fx, target, v); },
			                [&fx](int, int target) { return core::corefx::read(fx, target); });
		}
		core::MacroAsk a;
		while (macroAsks_.pop(a)) {
			macro_.said[0] = 0;
			macro_.apply(a, bus);
			if (macro_.said[0])
				say("%s", macro_.said);
		}
		macro_.undo.advance(sampleTime_);
		if ((xfade_.active || xfade_.touching) && rackScene_ != xfadeRack_) {
			xfadePublish(core::XF_DROP);
			xfade_.drop();
			xlXfade_.drop();  // (corr2 surface, S17) fader 8 of the XL waits for the bottom
			sessionSay("CROSSFADER: another scene came, the sounds stay as they are");
		}
	}
	/// UI thread (the widget): a macro learning with the mouse takes the next knob touched.
	void mouseLearnStep() {
		int n = mouseLearn_.load(std::memory_order_relaxed);
		if (n < 0 || !APP->scene || !APP->scene->rack)
			return;
		app::ParamWidget* pw = APP->scene->rack->touchedParam;
		if (!pw || pw == mouseTouched_)
			return;
		mouseTouched_ = pw;
		Instrument* inst = pw->module ? dynamic_cast<Instrument*>(pw->module) : nullptr;
		engine::ParamQuantity* q = pw->getParamQuantity();
		if (!inst || !q)
			return;  // not a machine of the family: the next knob
		core::MacroAsk a;
		a.op = core::MacroAsk::ADD;
		a.macro = static_cast<int8_t>(n);
		a.module = inst->id;
		a.target = pw->paramId;
		a.v = q->getScaledValue();
		std::snprintf(a.who, sizeof(a.who), "%s", inst->pushName());
		std::snprintf(a.name, sizeof(a.name), "%s", q->getLabel().c_str());
		macroAsks_.push(a);
		mouseLearn_.store(-1, std::memory_order_relaxed);
	}

	// --- the rack crossfader --------------------------------------------------------------
	/// Where it goes by default: the chain's next scene, else the one below
	/// ((2026-11-05) wave 4: on its own page, A8 > A1 as before).
	int xfadeNext(int playing) const {
		int n = playing >= 0 ? session::sharedMap().next(playing) : -1;
		if (n < 0)
			n = playing < 0 ? session_.sceneOf(0)
			                : session::pageOfScene(playing) * session::kScenesPerPage + (session::rowOfScene(playing) + 1) % session::kScenesPerPage;
		return n;
	}
	/// Every machine of a column told where the hand is (`state`: core::XfadeState).
	void xfadePublish(int state) {
		fillSession();
		xfade_.serial++;
		for (int i = 0; i < session_.count; i++) {
			Instrument* inst = sessionOwner_[i];
			if (!inst || session_.columns[i].loops)
				continue;
			int p = -1;
			if (xfade_.sceneB >= 0) {
				session::View::Target t = session_.target(i, xfade_.sceneB);
				if (t.kind == session::View::Target::Play)
					p = t.pattern;
			}
			inst->xfadeAsk.store(core::xfadePack(xfade_.serial, state, p, xfade_.x), std::memory_order_release);
		}
	}
	void xfadeSay() {
		char a[12] = "NOW", b[12] = "-";
		if (xfade_.sceneA >= 0)
			session::sharedMap().label(xfade_.sceneA, a, sizeof(a));
		if (xfade_.sceneB >= 0)
			session::sharedMap().label(xfade_.sceneB, b, sizeof(b));
		sessionSay("XFADE %s>%s: up  top = take, bottom = back, scene = B", a, b);
	}
	/// The strip on the Session page: Shift + a finger = the crossfader (the
	/// rack ENERGY otherwise, as before). True = taken.
	bool xfadeStrip(const PushEvent& e) {
		if (e.type == PushEvent::Type::StripTouch) {
			if (e.down && shift_ && !xfade_.touching) {
				int playing = chainRun_.playing() >= 0 ? chainRun_.playing() : rackScene_;
				if (!xfade_.active)
					xfadeRack_ = rackScene_;
				xfade_.touch(playing, xfadeNext(playing));
				xfadeSay();
				return true;
			}
			if (!e.down && xfade_.touching) {
				xfadeLetGo();  // (corr2 surface, S17) shared with fader 8 of the XL's MACROS
				forward(e);  // the finger leaving: the machine may think it held the strip
				return true;
			}
			return false;
		}
		if (e.type == PushEvent::Type::Strip && xfade_.touching) {
			if (!transition::isRest(e.strip)) {
				xfade_.move(e.strip);
				xfadePublish(core::XF_ON);
			}
			return true;
		}
		return false;
	}
	/// The finger leaves the strip (or fader 8 of the XL's MACROS reaches an end): the
	/// scene B taken at the top, back to A at the bottom, held between.
	void xfadeLetGo() {
		int how = xfade_.release();
		if (how == core::XF_TAKE || how == core::XF_BACK)
			xfadePublish(how);
		if (how == core::XF_TAKE && xfade_.sceneB >= 0) {
			fillSession();
			transitionYields();  // (lot 0812F, scenes, B8) the hand wins
			int b = xfade_.sceneB;
			session_.launch(b, sceneOnBar());
			chainRun_.launched(b, transport_.tick.load(std::memory_order_relaxed), running_);
			rackScene_ = xfadeRack_ = b;
			sessionSay("CROSSFADER: SCENE %s taken%s", session::sceneTag(b), sceneOnBar() && running_ ? ", its patterns on the bar" : "");
			followScene(b);  // (2026-11-05) wave 4: the page follows
		}
		else if (how == core::XF_BACK)
			sessionSay("CROSSFADER: back to what played");
		else if (how == core::XF_ON)
			sessionSay("CROSSFADER held at %d%%   Shift + strip = on from there", static_cast<int>(xfade_.x * 100.f + 0.5f));
	}
	/// A scene button while the finger is on the crossfader: that scene is B.
	bool xfadeScene(const PushEvent& e) {
		if (e.type != PushEvent::Type::SceneButton || !xfade_.touching)
			return false;
		if (e.down) {
			xfade_.sceneB = session_.sceneOf(e.index);  // (2026-11-05) wave 4: of the page shown
			if (xfade_.active)
				xfadePublish(core::XF_ON);
			xfadeSay();
		}
		return true;
	}
	/// Line 1 of the Session page while it slides: "XF S1>BREAK 40%", how many machines follow.
	void renderXfade() {
		if (!xfade_.touching && !xfade_.active)
			return;
		char a[12] = "NOW", b[12] = "-", buf[40];
		if (xfade_.sceneA >= 0)
			session::sharedMap().label(xfade_.sceneA, a, sizeof(a));
		if (xfade_.sceneB >= 0)
			session::sharedMap().label(xfade_.sceneB, b, sizeof(b));
		xfade_.text(buf, sizeof(buf), a, b);
		sessionCanvas_.setBlock(0, 0, buf);
		int follow = 0, all = 0;
		for (int i = 0; i < session_.count; i++)
			if (sessionOwner_[i] && !session_.columns[i].loops) {
				all++;
				follow += sessionOwner_[i]->rackXfadeHas() ? 1 : 0;
			}
		std::snprintf(buf, sizeof(buf), "%d/%d follow", follow, all);
		sessionCanvas_.setBlock(0, 1, buf);
		if (xfade_.sceneB >= 0 && session_.buttonOf(xfade_.sceneB) >= 0)
			sessionCanvas_.setScene(session_.buttonOf(xfade_.sceneB), push::ButtonColor::Yellow, push::Led::Blink);
	}

	// --- the cue -------------------------------------------------------------------------------
	/// Shift + Solo + a machine's button: that machine in the headphones (again = out).
	void cueMachine(Instrument* inst) {
		wall::Route r = routeOf(inst);
		if (r.kind != wall::Route::Core || r.channel < 0 || r.channel >= kChannels) {
			say("CUE: %s is not on Push Core's channels (its audio goes away)", inst->pushName());
			return;
		}
		keepMix("cue %s", inst->pushName());
		bool on = cue_.toggle(r.channel);
		if (on)
			say("CUE: %s in CUE L/R   Volume > DRIVE > CUE: level, mix, click", inst->pushName());
		else
			say("CUE: %s out of the headphones", inst->pushName());
	}

	void process(const ProcessArgs& args) override {
		frame_++;
		now_ += args.sampleTime;  // (corr 2212) never back when the sample rate changes (frame x time did)

		// The focused instrument may have been removed since the last frame
		// (module removal happens with the engine locked, never mid-frame).
		checkRegistry();

		strips_.setSampleRate(args.sampleRate);  // (only works when the rate changed)
		rackFrame_ = args.frame;
		sampleTime_ = args.sampleTime;
		if (legacyPagesIn_ >= 0 && --legacyPagesIn_ < 0 && isPrimary())
			legacyPages();
		if (bypassed_) {  // (corr 2212) back: the clock as it was
			bypassed_ = false;
			if (isPrimary())
				transport_.running.store(running_, std::memory_order_relaxed);
		}
		if (!claimPrimary()) {
			// A second Core: mix and quantize, leave the Push alone.
			processMixer(args.frame);
			processQuantizer();
			return;
		}
		// The machines' own TEMPO / SHUFFLE / RUN controls follow the transport
		// only while a Core owns it (Instrument::linkTempo).
		transport_.owned.store(true, std::memory_order_relaxed);
		transport_.concert.store(concert_, std::memory_order_relaxed);  // (2026-11-05) CONCERT MODE
		// (2026-11-14, r2 B1) The soft takeover of the rack macros: the primary Core's.
		core::MacroBus::get().soft.store(softTakeover_.load(std::memory_order_relaxed), std::memory_order_relaxed);

		io_.drainInput(args.frame, [this](const PushEvent& e) { takeEvent(e); });
		PushEvent e;
		while (uiEvents_.pop(e))
			takeEvent(e);
#ifdef PUSHRACK_APP
		if (isPrimary())
			for (appcore::PadAsk q; appcore::nextPad(args.frame, q);)
				appPad(q, args.frame, args.sampleRate);
#endif
		stripsFollow();  // (corrjeu) a machine changed channel: its strip with it
		xlProcess(args);  // (lot 0612) the Launch Control XL

		// The turns of ORAGE's slots played back (core/LiveLanes.hpp): Core sends
		// them to the machines, as its deck does. A machine not here: dropped.
		core::laneLinks().drain([this](const core::KnobTurn& t) {
			if (Instrument* inst = deckInst(t.id))
				inst->askLiveTurn(t.slot, t.delta, t.fine != 0);
		});
		takeSceneAsks();  // (2026-11-05) wave 3: the menu's scene key & tempo, the recorder
		processClock(args);
		sets_.lander.step(transport_.tick.load(std::memory_order_relaxed), running_);  // (v3-live) SETS: GO near the line
		undo_.advance(args.sampleTime);  // a turn of the console's encoders ends after a second
		// (lot6) Before the mixer: what lands on this tick (the mutes, SENTIER's bass, the key) is there
		// for its first note; it came one sample after it.
		processTransitions();
		processMixer(args.frame);
		loudResult();  // (2026-11-19, REANALYSE4 console)
		loudCeilingWatch();  // (v10 console)
		processQuantizer();
		rackFollowTick();  // (lot 0812C, genrack) the rack's GEN, its second time
		processRackMix();
		processBusesLink(args.frame);  // (2026-11-22, console) CORE BUSES (CORE FX before: processSharedFxLink, no machine reads it now)  // (2026-11-05) wave 3: macros (LEARN, the menu), the crossfader dropped
		processSceneMacros();  // (2026-11-12, final) the macros' values in the rack scenes
		processMacroLfo();     // (2026-11-14, r2) the macros as they play, the RACK LFO with them
		// (2026-11-12, final) The rack's sources of the routes of MOD (core/RackMod.hpp):
		// the rack LFO, and the kick follower read from the side-chain bus.
		core::RackMod::get().publish(rackLfo_.advanceWith(args.sampleTime, params[BPM_PARAM].getValue(), transport_),
		                             core::SidechainBus::get().read(args.frame));
		sessionGuide_.advance(args.sampleTime);

		if (--renderCountdown_ <= 0) {
			renderCountdown_ = std::max(1, static_cast<int>(args.sampleRate / 60.f));
			takeChannelInsertAsks();  // (2026-11-13, ultime) a machine asked for its channel's insert
			takeChannelInsertMenu();  // (FIX5) the menu's choice of a channel's insert (the mouse)
			takeBusTypeAsks();        // (2026-11-22, console) the menu's TYPE of a bus (the mouse)
			setsTake();               // (v3-live) SETS: what the UI thread did
			xlLeds();                 // (lot 0612) the Launch Control XL's LEDs, for the UI thread
			int page = paletteTestPage_.load(std::memory_order_relaxed);
			if (page >= 0)
				drawPaletteTest(page);
			else {
				renderSurface();
				if (io_.modern())
					tellScreen();  // a Push 2 or 3
				if (surfaceDumpPath_)
					surfaceDumpStep();  // (2026-12-21) verifie.sh's check, off without its variable
			}
		}
		io_.process(surface_, args.sampleTime);
	}

	/// (2026-11-05) The shared effects follow the engine's rate (the echo's
	/// tape is made again here: never on the audio thread).
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Module::onSampleRateChange(e);
		voiceFx_.prepare(e.sampleRate);
		for (auto& f : bfx_) if (f) f->fx.reverb.a4.prepare(e.sampleRate);
		skipBack_.setRate(e.sampleRate);  // (corr flux F5) its ring sized for the rate (a bigger one if it goes up)
		// (v10 console) A file is written at the rate it started with (its header):
		// another rate under it gave a WAV that plays at the wrong speed. Stopped, said.
		// (pass 2: one that is still opening too)
		if (recorder_.rateChanged(e.sampleRate)) {
			say("REC stopped: the sample rate changed (%.0f Hz)", static_cast<double>(e.sampleRate));
		}
		if (e.sampleRate != sfxSr_) {
			for (auto& f : bfx_)
				if (f)
					f->setSampleRate(e.sampleRate);
			sfxSr_ = e.sampleRate;
		}
		masterGlue_.setSampleRate(e.sampleRate);
		insertFade_.setSampleRate(e.sampleRate);
		for (auto& ins : chIns_)  // (2026-11-12) (a Space Echo's tape: made again here)
			ins->setSampleRate(e.sampleRate);
		group_.setSampleRate(e.sampleRate);  // (corr console, A16)
	}

	/// Initialize: the console's strips at rest too (the params are Rack's).
	/// (2026-11-23, plateau) Core removed (the engine is locked): the modules it
	/// carried get their ports back. Bypassed: the same, at once.
	void onRemove() override { modLetGo(); }
	void processBypass(const ProcessArgs& args) override {
		modLetGo();
		if (isPrimary())
			bypassEvents(args.frame);
		if (isPrimary() && !bypassed_) {  // (corr 2212) the clock stands still: said to the machines (their notes end)
			bypassed_ = true;
			transport_.running.store(false, std::memory_order_relaxed);
		}
		Module::processBypass(args);
	}

	void onReset() override {
		modDefaults_.arm();  // (2026-11-23, plateau) a new Core again: A PLATEAU, B CHRONO when they are there
		modFromPatch_ = false;
		modTold_[0] = modTold_[1] = false;
		for (clairiere::Settings& st : chStrip_)
			st = clairiere::Settings();
		bus_ = clairiere::Bus();  // (2026-11-05) the shared effects on, the master bus at rest
		nav_ = clairiere::Nav();
		volPage_ = volume::P_VOLUME;  // (2026-11-20, volume2)
		dev_ = volume::Dev();
		muteQuant_ = volume::Q_BAR;
		muteFade_ = core::mutehold::kFadeDefault;  // (corr2 console, A3)
		for (int i = 0; i < kChannels; i++) {  // (corr2 console, A10)
			sendPre_[i] = sendMute_[i] = 0;
			for (int k = 0; k < 4; k++)
				sendG_[i][k] = 1.f;
		}
		for (auto& ins : chIns_) {  // (2026-11-12) no insert
			ins->s.clear();
			ins->restart();
		}
		chOwnClear();  // (corrjeu)
		undo_.clear();
		for (auto& g : group_.g) {  // (corr console, A16) groups that do nothing
			g.set.comp = 0.f;
			g.ins->s.clear();
		}
		group_.reset();
		groupScenes_.clear();
		grpIns_ = -1;
		grpShown_ = 0;
		// The pins of the encoders and the rack view (core/PlayDeck.hpp).
		sessionDeck_.clearPins();
		consoleDeck_.clearPins();
		deckRack_ = false;
		orageDeck_.clearPins();
		orageOrder_.clear();
		orageOn_ = -1;
		sessionDeck_.page = consoleDeck_.page = orageDeck_.page = 0;
		// (2026-11-05) LIVE: CONCERT MODE on, no glide, no key memory, nothing waiting.
		concert_ = true;
		glide_ = 0;
		core::rackReach().store(core::REACH_EACH);  // (lot 0812B)
		twinButtons_.store(false);  // (2026-11-05) wave 3: twin row (twins take no button)
		core::analogSwitch().store(true, std::memory_order_relaxed);  // (2026-11-05, son)
		pendingMix_.clear();
		cutAsk_ = 0;
		keys_ = livecore::KeyBook();
		rackScene_ = -1;
		tempoRamp_.cancel();  // (2026-11-05) wave 3
		moodPage_.close();
		jeu_.reset();  // (2026-11-17, SONS3 jeu) 12-TET, HUMAN 0, no scene tuning
		// (2026-11-05) wave 3: no macro, nothing cued, no crossfade.
		macro_.set = core::MacroSet();
		macro_.undo.clear();
		sceneFx_.clear();  // (2026-11-13, r1)
		macro_.learn(-1, core::MacroBus::get());
		macroView_ = false;
		cue_ = core::CueSet();
		xfade_.drop();
		sceneMacros_.clear();  // (2026-11-12, final)
		macroSceneSeen_ = -1;
		// (2026-11-14, r2) Initialize = a new Push Core: the common effects kept by
		// the rack scenes and the soft takeover of the macros, as a new Core has them.
		sceneFxOn_ = true;
		softTakeover_.store(true, std::memory_order_relaxed);
		panic_ = false;  // (lot 0812C live)
		panicTell_ = false;  // (lot 0812F finitions)
		hush_ = hushTell_ = false;  // (lot36)
		songRamp_ = 0;
		songRampSong_ = 2;  // (corr genres, T41) SENTIER's songs over 8 bars
		swing8_ = false;     // (corr genres, E14)
		meterSwitch_.now(meterState_, core::meter::M44, 0);  // (lot2012 mesure)
		core::meter::Switch::reset(meterState_);
		publishMeter();
		genreSwingSet_ = -1.f;
		genreBar_.cancel();  // (corr2 genres, N4)
		launchOnRelease_ = false;
		releaseScene_ = -1;
		for (auto& h : sets_.held)
			h.store(-1, std::memory_order_relaxed);
		for (int n = 0; n < core::kRackMacros; n++)  // (r2) no macro animated
			macroLfo_[n] = 0.f;
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		jeurack::coreToJson(rootJ, jeu_);  // (2026-11-17, SONS3 jeu) absent = 12-TET, HUMAN 0
		if (quantChord_.load())  // (lot 0812H, modules) absent = the scale, as before
			json_object_set_new(rootJ, "quantChord", json_true());
		if (quantChord_.load() && quantMix_.load())  // (lot1512 liste) absent = the chord alone, as before
			json_object_set_new(rootJ, "quantMix", json_true());
		if (!group_.isDefault()) {  // (corr console, A16) the group buses (absent: they do nothing, as before)
			json_t* g = json_object();
			json_t* c = json_array();
			json_t* t = json_array();
			for (int k = 0; k < core::group::kGroups; k++) {
				json_array_append_new(c, json_real(group_.g[k].set.comp));
				char text[core::kInsertTextMax];
				group_.g[k].ins->s.write(text, sizeof(text));
				json_array_append_new(t, json_string(text));
			}
			json_object_set_new(g, "comp", c);
			json_object_set_new(g, "insert", t);
			json_object_set_new(rootJ, "group", g);
		}
		if (isPrimary()) {  // (corr console, A16) their COMP and inserts in the rack scenes (absent: none)
			json_t* gs = nullptr;
			for (int n = 0; n < session::kScenes && n < core::group::GroupScenes::kScenesMax; n++) {
				if (!groupScenes_.has[n])
					continue;
				if (!gs)
					gs = json_object();
				json_t* o = json_object();
				json_t* c = json_array();
				json_t* t = json_array();
				for (int k = 0; k < core::group::kGroups; k++) {
					json_array_append_new(c, json_real(groupScenes_.s[n].comp[k]));
					char text[core::kInsertTextMax];
					groupScenes_.s[n].ins[k].write(text, sizeof(text));
					json_array_append_new(t, json_string(text));
				}
				json_object_set_new(o, "comp", c);
				json_object_set_new(o, "insert", t);
				json_object_set_new(gs, std::to_string(n).c_str(), o);
			}
			if (gs)
				json_object_set_new(rootJ, "groupScenes", gs);
		}
		if (coreMod_->in.anyRoute()) {  // (corr console, A15) absent = no route, as before
			char cm[2600];  // (lot1512 sounddesign) 32 routes now (kModRoutes), 80 characters each at most
			coreMod_->toText(cm, sizeof(cm));
			json_object_set_new(rootJ, "coreMod", json_string(cm));
		}
		{  // (lot1512 sounddesign) Core's followers, written only when one is set
			bool any = false;
			for (const core::AmpFollow& f : coreMod_->in.src.amp)
				any = any || !f.isDefault();
			if (any) {
				json_t* amp = json_array();
				for (const core::AmpFollow& f : coreMod_->in.src.amp) {
					json_t* a = json_object();
					char k[16];
					core::ampFromKey(f.from, k, sizeof(k));
					json_object_set_new(a, "from", json_string(k));
					json_object_set_new(a, "p", json_integer(f.pack()));
					json_array_append_new(amp, a);
				}
				json_object_set_new(rootJ, "coreAmp", amp);
			}
		}
		json_object_set_new(rootJ, "io", io_.toJson());
		console_.toJson(rootJ);
		if (isPrimary())
			json_object_set_new(rootJ, "sceneOnBar", json_boolean(sceneOnBar()));
		if (isPrimary())
			json_object_set_new(rootJ, "rackEnergy", json_real(stage_.conductor.base));
		if (isPrimary()) {  // (lot 0812C, genrack) the style of the rack, its seed, the KEEPs, the 8 last GEN
			core::rackgen::Saved sv;
			sv.genre = rackGenre_;
			sv.seed = rackSeed_;
			sv.keep = rackKeep_;
			sv.hist = rackHist_;
			sv.target = rackTarget_;  // (lot 0812F, scenes)
			char text[512];
			core::rackgen::toText(sv, text, sizeof(text));
			json_object_set_new(rootJ, "rackGen", json_string(text));
		}
		if (isPrimary() && arrange_.has()) {  // (reanalyse 4, manques) ARRANGE: absent = none
			char text[core::Arrange::kTextMax];
			arrange_.toText(text, sizeof(text));
			json_object_set_new(rootJ, "arrange", json_string(text));
		}
		// What each scene asks of each machine, by module id: only the machines
		// a scene says something of ([] = the same row for everybody).
		if (isPrimary()) {
			// (2026-11-05) wave 4: the scenes of page A always (an older Core reads
			// them as before), more up to the last scene that says something.
			session::SceneMap::Entry entries[session::SceneMap::kSlots];
			int n = session::sharedMap().entries(entries, session::SceneMap::kSlots);
			const int listed = session::savedScenes([](int s) { return session::sharedMap().sceneIsDefault(s); });
			json_t* arr = json_array();
			for (int i = 0; i < n; i++) {
				json_t* o = json_object();
				json_object_set_new(o, "id", json_integer(entries[i].id));
				json_object_set_new(o, "loops", json_boolean(entries[i].loops));
				json_t* sc = json_array();
				for (int s = 0; s < listed; s++)
					json_array_append_new(sc, json_integer(entries[i].scenes[s]));
				json_object_set_new(o, "scenes", sc);
				json_array_append_new(arr, o);
			}
			json_object_set_new(rootJ, "sceneMap", arr);
			json_object_set_new(rootJ, "pages32", json_true());  // (v1 coherence) saved with the 32 patterns of the machines
			json_object_set_new(rootJ, "atelierPages32", json_true());
			// (2026-11-04) The chain of the scenes ("" = none) and the bars of a pass.
			session::RackChain t;
			session::sharedMap().chainTable(t);
			char text[session::kRackChainTextMax];  // (2026-11-05) wave 4: 32 scenes
			uint32_t any = 0;  // (reanalyse 4, manques) "?" in a key of its own: "sceneChain" as before
			for (int r = 0; r < session::kScenes; r++)
				if (t.isAny(r)) {
					any |= 1u << r;
					t.link[r].any = false;
				}
			t.toText(text, sizeof(text));
			session::trimChainText(text);
			json_object_set_new(rootJ, "sceneChain", json_string(text));
			if (any)
				json_object_set_new(rootJ, "sceneChainAny", json_integer(static_cast<json_int_t>(any)));
			{  // (lot2012 core2) the second outcome: "scene:B:chance;" (scenes from 0), absent = none
				char ab[session::kScenes * 12] = "";
				size_t at = 0;
				for (int r = 0; r < session::kScenes && at < sizeof(ab); r++)
					if (t.alt(r) >= 0) {
						int k = std::snprintf(ab + at, sizeof(ab) - at, "%d:%d:%d;", r, t.alt(r), t.chance(r));
						if (k < 0)
							break;
						at += static_cast<size_t>(k);
					}
				if (ab[0])
					json_object_set_new(rootJ, "sceneChainB", json_string(ab));
			}
			json_object_set_new(rootJ, "sceneChainBars", json_integer(session::sharedMap().barsPerPass()));
			// (2026-11-05) The names of the rack scenes ("" = none).
			json_t* names = json_array();
			const int named = session::savedScenes([](int s) { return !session::sharedMap().name(s)[0]; });  // (2026-11-05) wave 4
			for (int n = 0; n < named; n++)
				json_array_append_new(names, json_string(session::sharedMap().name(n)));
			json_object_set_new(rootJ, "sceneNames", names);
			sceneMoodsToJson(rootJ);  // (2026-11-05) wave 3: "sceneMoods"
		}
		{  // (lot2012 rack) GROOVE of the channels, SCENE MUTES: absent = none / off
			bool any = false;
			for (uint32_t g : chGroove_)
				any |= g != 0;
			if (any) {
				json_t* g = json_array();
				for (uint32_t x : chGroove_)
					json_array_append_new(g, json_integer(static_cast<json_int_t>(x)));
				json_object_set_new(rootJ, "chGroove", g);
			}
			json_object_set_new(rootJ, "sceneMutesOn", json_boolean(sceneMutesOn_));
			if (isPrimary() && session::sharedMap().mutesHas) {
				const session::SceneMap& m = session::sharedMap();
				json_t* a = json_array();
				const int count = session::savedScenes([&m](int n) { return !m.hasMutes(n); });
				for (int n = 0; n < count; n++) {
					if (!m.hasMutes(n)) {
						json_array_append_new(a, json_null());
						continue;
					}
					json_t* o = json_object();
					json_object_set_new(o, "m", json_integer(m.mutes[n]));
					json_object_set_new(o, "s", json_integer(m.solos[n]));
					if (m.cuts[n])  // (voies)
						json_object_set_new(o, "c", json_integer(static_cast<json_int_t>(m.cuts[n])));
					json_array_append_new(a, o);
				}
				json_object_set_new(rootJ, "sceneMutes", a);
			}
		}
		if (!vca_.isDefault()) {  // (lot 1212 jointures) VCA GROUPS
			json_t* v = json_object();
			json_t* g = json_array();
			for (uint8_t x : vca_.of)
				json_array_append_new(g, json_integer(x));
			json_object_set_new(v, "of", g);
			json_t* d = json_array();
			for (float x : vca_.db)
				json_array_append_new(d, json_real(x));
			json_object_set_new(v, "db", d);
			json_object_set_new(rootJ, "vcaGroups", v);
		}
		json_object_set_new(rootJ, "record", recordToJson());  // (2026-11-05) wave 3: the set's format
		json_object_set_new(rootJ, "sync", syncToJson());
		json_object_set_new(rootJ, "launchXl", xlToJson());  // (lot 0612) LAUNCH CONTROL XL: auto, its ports  // (v3-live) SYNC: the mode and its MIDI ports
		json_object_set_new(rootJ, "sets", setsToJson());  // (v3-live) SETS: QUANT, the set that plays
		// CLAIRIERE: the strips of the eight channels and the page shown (a key
		// of its own: a patch without it is a console at rest).
		json_t* cl = json_object();
		json_object_set_new(cl, "page", json_integer(nav_.page));
		json_t* chs = json_array();
		for (int i = 0; i < kChannels; i++) {
			float v[clairiere::kSaved];
			clairiere::pack(chStrip_[i], v);
			json_t* a = json_array();
			for (float x : v)
				json_array_append_new(a, json_real(x));
			json_array_append_new(chs, a);
		}
		json_object_set_new(cl, "ch", chs);
		// (2026-11-05) The detail of each channel's dynamics, the master bus,
		// the shared reverb and echo (keys of their own: a patch without them
		// has the old console, and its shared effects off).
		auto numbers = [](const float* v, int n) {
			json_t* a = json_array();
			for (int k = 0; k < n; k++)
				json_array_append_new(a, json_real(v[k]));
			return a;
		};
		json_t* dyn = json_array();
		for (int i = 0; i < kChannels; i++) {
			float v[clairiere::kSavedDyn];
			clairiere::packDyn(chStrip_[i], v);
			json_array_append_new(dyn, numbers(v, clairiere::kSavedDyn));
		}
		json_object_set_new(cl, "dyn", dyn);
		{
			float v[clairiere::kSavedMaster];
			clairiere::packMaster(bus_.master, v);
			json_object_set_new(cl, "master", numbers(v, clairiere::kSavedMaster));
			// (2026-11-13) the eight numbers of before, then the engine and its settings
			float r[core::sfx::kReverbSaved + core::sfx::kReverbExtra], e[core::sfx::kEchoSaved];
			core::sfx::packReverb(bus_.reverb, r);
			core::sfx::packEcho(bus_.echo, e);
			core::sfx::packReverbMore(bus_.reverb, r + core::sfx::kReverbSlots);
			core::sfx::packReverbExtra(bus_.reverb, r + core::sfx::kReverbSaved);  // (lot2012 reverbes) after the numbers of before
			core::sfx::packEchoMore(bus_.echo, e + core::sfx::kEchoSlots);
			json_object_set_new(cl, "reverb", numbers(r, core::sfx::kReverbSaved + core::sfx::kReverbExtra));
			json_object_set_new(cl, "echo", numbers(e, core::sfx::kEchoSaved));
		}
		{  // (2026-11-12) SC BUS, MASTER+, DUCK+ BAND and SHAPE (keys of their own)
			clairiere::Mix m;
			m.bus = bus_;
			float v[clairiere::kSavedPage];
			clairiere::packPage(m, clairiere::P_SCBUS, v);
			json_object_set_new(cl, "scbus", numbers(v, clairiere::kSavedPage));
			clairiere::packPage(m, clairiere::P_MASTER2, v);
			json_object_set_new(cl, "out", numbers(v, clairiere::kSavedPage));
			clairiere::packPage(m, clairiere::P_XONE, v);  // (lot 2412)
			json_object_set_new(cl, "xone", numbers(v, clairiere::kSavedPage));
			{  // (2026-11-19, REANALYSE4 console) WIDTH, one number a channel
				float w[kChannels];
				for (int i = 0; i < kChannels; i++)
					w[i] = chStrip_[i].width;
				json_object_set_new(cl, "width", numbers(w, kChannels));
			}
			json_t* dyn2 = json_array();
			for (int i = 0; i < kChannels; i++) {
				float d[clairiere::kSavedDyn2];
				clairiere::packDyn2(chStrip_[i], d);
				json_array_append_new(dyn2, numbers(d, clairiere::kSavedDyn2));
			}
			json_object_set_new(cl, "dyn2", dyn2);
			json_t* ins = json_array();  // the channels' inserts, as the machines write theirs
			for (int i = 0; i < kChannels; i++) {
				char text[core::kInsertTextMax];
				chIns_[i]->s.write(text, sizeof(text));
				json_array_append_new(ins, json_string(text));
			}
			json_object_set_new(cl, "inserts", ins);
		}
		{  // (2026-11-20, volume2) the four buses (TYPE and the sets of each), the returns C / D under the kick
			json_t* bj = json_array();
			for (int b = 0; b < kBuses; b++) {
				float v[core::sfx::kBusMoreMax];
				int n = core::sfx::packBusMore(bus_.more[b], b, v);
				json_array_append_new(bj, numbers(v, n));
			}
			json_object_set_new(cl, "buses", bj);
			json_object_set_new(cl, "retDuck", numbers(bus_.retDuck, 2));
		}
		json_object_set_new(rootJ, "clairiere", cl);
		{  // (2026-11-20, volume2) the Volume page: its page, Device's tab, MUTE QUANT
			json_t* vj = json_object();
			json_object_set_new(vj, "page", json_integer(volPage_));
			json_object_set_new(vj, "tab", json_integer(dev_.tab));
			json_object_set_new(vj, "quant", json_integer(muteQuant_));
			json_object_set_new(rootJ, "volume2", vj);
		}
		json_object_set_new(rootJ, "muteFade", json_real(muteFade_));  // (corr2 console, A3)
		{  // (corr2 console, A10) only when one is set (absent = POST, open)
			bool any = false;
			for (int i = 0; i < kChannels; i++)
				any = any || sendPre_[i] || sendMute_[i];
			if (any) {
				json_t* pj = json_array();
				json_t* mj = json_array();
				for (int i = 0; i < kChannels; i++) {
					json_array_append_new(pj, json_integer(sendPre_[i]));
					json_array_append_new(mj, json_integer(sendMute_[i]));
				}
				json_object_set_new(rootJ, "sendPre", pj);
				json_object_set_new(rootJ, "sendMute", mj);
			}
		}
		// The finger keeps its knob (core/PlayDeck.hpp): the rack view of the
		// Session page and the pins, [module id, LIVE encoder] or null x 8.
		json_t* play = json_object();
		json_object_set_new(play, "rack", json_boolean(deckRack_));
		json_object_set_new(play, "session", pinsToJson(sessionDeck_));
		json_object_set_new(play, "console", pinsToJson(consoleDeck_));
		json_object_set_new(play, "orage", pinsToJson(orageDeck_));  // ORAGE's page (core/LiveLanes.hpp)
		// (2026-11-03) The page of each deck (Session, console, ORAGE), when one is on page 2.
		if (sessionDeck_.page || consoleDeck_.page || orageDeck_.page) {
			json_t* pg = json_array();
			json_array_append_new(pg, json_integer(sessionDeck_.page));
			json_array_append_new(pg, json_integer(consoleDeck_.page));
			json_array_append_new(pg, json_integer(orageDeck_.page));
			json_object_set_new(play, "pages", pg);
		}
		json_object_set_new(rootJ, "play", play);
		// (2026-11-05) LIVE: CONCERT MODE, GLIDE, the key memories of Scales.
		json_t* live = json_object();
		json_object_set_new(live, "concert", json_boolean(concert_));
		json_object_set_new(rootJ, "twinButtons", json_boolean(twinButtons_.load()));  // (2026-11-05) wave 3: twin row
		json_object_set_new(rootJ, "chOrder", json_integer(chOrder_.load()));  // (2026-11-19, REANALYSE4 console)
		{  // (corrjeu) the machine of each channel
			json_t* a = json_array();
			json_t* seats = json_array();
			bool more = false;  // (voies) absent: one machine a channel, none put there by hand
			for (int c = 0; c < kChannels; c++) {
				int64_t first = -1;
				for (int k = 0; k < chorder::kShare; k++) {
					const int64_t id = seats_.id[c][k];
					if (id < 0)
						continue;
					more = more || k > 0 || seats_.hand[c][k] || cutOf(c, k).getValue() > 0.5f;
					first = first < 0 ? id : first;
					json_array_append_new(seats, json_pack("[i, i, I, b]", c, k, static_cast<json_int_t>(id), seats_.hand[c][k] ? 1 : 0));
				}
				json_array_append_new(a, json_integer(first));
			}
			json_object_set_new(rootJ, "chOwners", a);
			if (more)
				json_object_set_new(rootJ, "chSeats", seats);
			else
				json_decref(seats);
		}
		{  // (lot 0812H entree) IN GAIN of the channels with jacks (dB; -100 = -inf)
			json_t* ig = json_array();
			for (int i = 0; i < kInChannels; i++)
				json_array_append_new(ig, json_real(inGainDb_[i].load(std::memory_order_relaxed)));
			json_object_set_new(rootJ, "inGainDb", ig);
		}
		{  // (2026-11-19, REANALYSE4 console) LOUD, and the master's new default seen once
			json_t* lj = json_object();
			json_object_set_new(lj, "target", json_integer(loud_.target));
			json_object_set_new(lj, "trim", json_real(loud_.trimDb));
			json_object_set_new(rootJ, "loud", lj);
			json_object_set_new(rootJ, "masterMig", json_true());
		}
		json_object_set_new(live, "glide", json_integer(glide_));
		json_object_set_new(live, "rackNrgReach", json_integer(core::rackReach().load()));  // (lot 0812B)
		// (2026-11-05, son) ANALOG CHARACTER (core/Analog.hpp), Core's menu.
		json_object_set_new(rootJ, "analog", json_boolean(core::analogOn()));
		json_t* keys = json_array();
		for (int n = 0; n < livecore::KeyBook::kMemories; n++) {
			if (!keys_.has(n)) {
				json_array_append_new(keys, json_null());
				continue;
			}
			json_t* k = json_array();
			json_array_append_new(k, json_integer(keys_.mem[n].root));
			json_array_append_new(k, json_integer(keys_.mem[n].mood));
			json_array_append_new(keys, k);
		}
		json_object_set_new(live, "keys", keys);
		json_object_set_new(rootJ, "live", live);
		// (2026-11-05) wave 3: the rack macros and the cue (core/RackMixMenu.hpp).
		if (isPrimary()) {
			// (2026-11-14, r2 B3) A target learnt over today's ranges before r2 (no
			// maximum kept): the maximum of its control now, the same sound saved.
			core::MacroSet ms = macro_.set;
			for (core::Macro& mc : ms.m)
				for (core::MacroTarget& t : mc.t)
					if (t.used() && t.range && t.lmax <= 0.f)
						core::Registry::get().forEach([&t](Instrument* i) {
							if (i->id == t.module)
								t.lmax = i->macroMaxOf(t.kind, t.target);
						});
			json_object_set_new(rootJ, "macros", rackmix::macrosToJson(ms));
			// (2026-11-14, r2) The RACK LFO on the macros (written only when one moves).
			bool any = false;
			for (float d : macroLfo_)
				any = any || d != 0.f;
			if (any) {
				json_t* ml = json_array();
				for (float d : macroLfo_)
					json_array_append_new(ml, json_real(d));
				json_object_set_new(rootJ, "r2MacroLfo", ml);
			}
			}
		json_object_set_new(rootJ, "cue", rackmix::cueToJson(cue_));
		finalJeuToJson(rootJ);  // (2026-11-12, final, socle_jeu)
		return rootJ;
	}
	static json_t* pinsToJson(const core::Deck& d) {
		int64_t ids[core::kDeckEncoders];
		int slots[core::kDeckEncoders];
		d.savePins(ids, slots);
		json_t* a = json_array();
		for (int n = 0; n < core::kDeckEncoders; n++) {
			if (ids[n] < 0) {
				json_array_append_new(a, json_null());
				continue;
			}
			json_t* p = json_array();
			json_array_append_new(p, json_integer(ids[n]));
			json_array_append_new(p, json_integer(slots[n]));
			json_array_append_new(a, p);
		}
		return a;
	}
	/// No key (a patch of before the pins): none.
	static void pinsFromJson(json_t* a, core::Deck& d) {
		int64_t ids[core::kDeckEncoders];
		int slots[core::kDeckEncoders];
		for (int n = 0; n < core::kDeckEncoders; n++) {
			json_t* p = json_is_array(a) ? json_array_get(a, n) : nullptr;
			bool ok = json_is_array(p) && json_is_integer(json_array_get(p, 0)) && json_is_integer(json_array_get(p, 1));
			ids[n] = ok ? static_cast<int64_t>(json_integer_value(json_array_get(p, 0))) : -1;
			slots[n] = ok ? static_cast<int>(json_integer_value(json_array_get(p, 1))) : -1;
		}
		d.loadPins(ids, slots);
	}

	void dataFromJson(json_t* rootJ) override {
		// (2026-11-23, plateau) A patch keeps the TYPE it saved (said once when a module of the rack waits).
		modDefaults_.disarm();
		modFromPatch_ = true;
		jeurack::coreFromJson(rootJ, jeu_);  // (2026-11-17, SONS3 jeu) absent = 12-TET, HUMAN 0
		quantChord_.store(json_is_true(json_object_get(rootJ, "quantChord")));  // (lot 0812H, modules)
		quantMix_.store(json_is_true(json_object_get(rootJ, "quantMix")));  // (lot1512 liste)
		{  // (lot 1212 jointures) VCA GROUPS: absent = none, 0 dB
			vca::Groups v;
			json_t* vj = json_object_get(rootJ, "vcaGroups");
			for (int c = 0; c < vca::kChannels; c++) {
				json_t* x = vj ? json_array_get(json_object_get(vj, "of"), c) : nullptr;
				v.of[c] = static_cast<uint8_t>(x ? math::clamp(static_cast<int>(json_integer_value(x)), 0, vca::kGroups) : 0);
			}
			for (int g = 0; g < vca::kGroups; g++) {
				json_t* x = vj ? json_array_get(json_object_get(vj, "db"), g) : nullptr;
				v.setDb(g, x ? static_cast<float>(json_number_value(x)) : 0.f);
			}
			vca_ = v;
		}
		{  // (corr console, A16) the group buses (absent: they do nothing) and their rack scenes
			auto readGroups = [](json_t* o, float* comp, core::InsertState* ins) {
				json_t* c = o ? json_object_get(o, "comp") : nullptr;
				json_t* t = o ? json_object_get(o, "insert") : nullptr;
				for (int k = 0; k < core::group::kGroups; k++) {
					json_t* ck = json_is_array(c) ? json_array_get(c, k) : nullptr;
					json_t* tk = json_is_array(t) ? json_array_get(t, k) : nullptr;
					comp[k] = json_is_number(ck) ? math::clamp(static_cast<float>(json_number_value(ck)), 0.f, 1.f) : 0.f;
					ins[k].read(json_is_string(tk) ? json_string_value(tk) : "");
				}
			};
			json_t* g = json_object_get(rootJ, "group");
			float comp[core::group::kGroups];
			core::InsertState ins[core::group::kGroups];
			readGroups(json_is_object(g) ? g : nullptr, comp, ins);
			for (int k = 0; k < core::group::kGroups; k++) {
				group_.g[k].set.comp = comp[k];
				group_.g[k].ins->s = ins[k];
			}
			group_.members(vca_.of, kChannels);
			group_.reset();
			groupScenes_.clear();
			json_t* gs = json_object_get(rootJ, "groupScenes");
			for (int n = 0; json_is_object(gs) && n < core::group::GroupScenes::kScenesMax; n++) {
				json_t* o = json_object_get(gs, std::to_string(n).c_str());
				if (!json_is_object(o))
					continue;
				readGroups(o, groupScenes_.s[n].comp, groupScenes_.s[n].ins);
				groupScenes_.has[n] = true;
			}
			grpIns_ = -1;
		}
		{  // (corr console, A15) CORE MODULABLE's routes (absent: none)
			json_t* cmJ = json_object_get(rootJ, "coreMod");
			coreMod_->fromText(json_is_string(cmJ) ? json_string_value(cmJ) : "");
			// (lot1512 sounddesign) Core's followers (absent: off)
			json_t* amp = json_object_get(rootJ, "coreAmp");
			for (int k = 0; k < core::kAmpFollowers; k++) {
				core::AmpFollow& f = coreMod_->in.src.amp[k];
				f.settingsFrom(core::AmpFollow());
				f.reset();
				if (json_t* a = amp ? json_array_get(amp, k) : nullptr) {
					f.from = core::ampFromOfKey(json_string_value(json_object_get(a, "from")));
					if (json_t* pk = json_object_get(a, "p"))
						f.unpack(static_cast<int>(json_integer_value(pk)));
				}
			}
		}
		io_.fromJson(json_object_get(rootJ, "io"));
		console_.fromJson(rootJ);
		{
			json_t* a = json_object_get(rootJ, "arrange");  // (reanalyse 4, manques) ARRANGE
			arrange_.fromText(a ? json_string_value(a) : nullptr, session::kScenes);
		}
		// EVERYBODY ON THE BAR: on in a patch that never saved it.

		if (json_t* v = json_object_get(rootJ, "sceneOnBar"))
			core::Registry::get().sceneOnBar.store(json_boolean_value(v), std::memory_order_relaxed);
		// The rack ENERGY of the Session page: neutral in a patch that never saved it.
		if (json_t* v = json_object_get(rootJ, "rackEnergy"))
			stage_.conductor.base = transition::clampEnergy(static_cast<float>(json_number_value(v)));
		{  // (lot 0812C, genrack) absent (a patch of before): each machine its own style, nothing KEPT
			json_t* v = json_object_get(rootJ, "rackGen");
			core::rackgen::Saved sv;
			core::rackgen::fromText(v ? json_string_value(v) : nullptr, sv, session::kScenes);
			rackGenre_ = sv.genre;
			rackSeed_ = sv.seed;
			rackKeep_ = sv.keep;
			rackHist_ = sv.hist;
			rackTarget_ = sv.target;  // (lot 0812F, scenes) absent: ALL, as before
			rackSeedPin_ = 0;
			rackFollow_.clear();
			rackTouched_.disarm();
		}
		// (v1 coherence) A patch from before the 32 patterns: once the machines have
		// read theirs, its rack scenes of pages B-D ask them their page A (legacyPages).
		// ATELIER still had eight patterns in patches already marked pages32.
		// Migrate its implicit B-D rows only, preserving explicit mappings.
		legacyAtelierOnly_ = json_object_get(rootJ, "pages32") != nullptr;
		legacyPagesIn_ = json_object_get(rootJ, "sceneMap") &&
		                 (!legacyAtelierOnly_ || !json_object_get(rootJ, "atelierPages32")) ? 24000 : -1;
		// The scenes: no key (an older patch, a second Core) = left as they are,
		// the same row for everybody in a patch just opened (the constructor).
		if (json_t* arr = json_object_get(rootJ, "sceneMap")) {
			session::SceneMap::Entry entries[session::SceneMap::kSlots];
			int n = 0;
			for (size_t i = 0; i < json_array_size(arr) && n < session::SceneMap::kSlots; i++) {
				json_t* o = json_array_get(arr, i);
				json_t* id = json_object_get(o, "id");
				json_t* sc = json_object_get(o, "scenes");
				if (!json_is_integer(id) || !json_is_array(sc))
					continue;
				session::SceneMap::Entry& e = entries[n++];
				e = session::SceneMap::Entry();  // (2026-11-05) wave 4: the scenes it does not list = the same row
				e.id = static_cast<int64_t>(json_integer_value(id));
				e.loops = json_is_true(json_object_get(o, "loops"));
				for (int s = 0; s < session::kScenes && s < static_cast<int>(json_array_size(sc)); s++) {  // (2026-11-05) wave 4: up to 32
					json_int_t v = json_integer_value(json_array_get(sc, s));
					e.scenes[s] = static_cast<int8_t>(session::SceneMap::valid(static_cast<int>(v)) ? v : session::kSameRow);
				}
			}
			session::sharedMap().fromEntries(entries, n);
		}
		// (2026-11-04) The chain of the scenes: a patch of before has none
		// (fromEntries() above, or the constructor, left it unchained).
		if (json_t* v = json_object_get(rootJ, "sceneChain")) {
			session::RackChain t;
			t.fromText(json_string_value(v), core::kChainPassesMax);
			if (json_t* a = json_object_get(rootJ, "sceneChainAny")) {  // (reanalyse 4, manques) "?"
				uint32_t any = static_cast<uint32_t>(json_integer_value(a));
				for (int r = 0; r < session::kScenes; r++)
					t.link[r].any = t.chained(r) && ((any >> r) & 1u);
			}
			if (json_t* b = json_object_get(rootJ, "sceneChainB")) {  // (lot2012 core2) absent: no B
				const char* p = json_string_value(b);
				while (p && *p) {
					int r = -1, alt = -1, pct = 100, used = 0;
					if (std::sscanf(p, "%d:%d:%d;%n", &r, &alt, &pct, &used) < 3 || used <= 0)
						break;
					if (session::validScene(r) && !t.link[r].any)
						t.setAlt(r, alt, pct);
					p += used;
				}
			}
			session::sharedMap().setChainTable(t);
		}

		if (json_t* v = json_object_get(rootJ, "sceneChainBars"))
			session::sharedMap().setBarsPerPass(static_cast<int>(json_integer_value(v)));
		// (2026-11-05) The names of the rack scenes: none in a patch of before.
		if (json_t* names = json_object_get(rootJ, "sceneNames"))
			for (int n = 0; n < session::kScenes; n++) {  // (2026-11-05) wave 4: up to 32, "" beyond the list
				json_t* v = json_array_get(names, n);
				session::sharedMap().setName(n, json_is_string(v) ? json_string_value(v) : "");
			}
		sceneMoodsFromJson(rootJ);  // (2026-11-05) wave 3: a patch of before = KEEP everywhere
		{  // (lot2012 rack) SCENE MUTES: absent = off, no scene keeps mutes
			sceneMutesOn_ = json_is_true(json_object_get(rootJ, "sceneMutesOn"));
			json_t* a = json_object_get(rootJ, "sceneMutes");
			if (a || json_object_get(rootJ, "sceneMap"))
				for (int n = 0; n < session::kScenes; n++) {
					json_t* o = a ? json_array_get(a, n) : nullptr;
					if (json_is_object(o))
						session::sharedMap().setMutes(n, static_cast<uint16_t>(json_integer_value(json_object_get(o, "m")) & 0xFFFF),
						                              static_cast<uint16_t>(json_integer_value(json_object_get(o, "s")) & 0xFFFF),
						                              static_cast<uint64_t>(json_integer_value(json_object_get(o, "c"))));
					else
						session::sharedMap().dropMutes(n);
				}
			json_t* g = json_object_get(rootJ, "chGroove");  // GROOVE: absent = none
			for (int c = 0; c < kChannels; c++) {
				json_t* x = g ? json_array_get(g, c) : nullptr;
				chGroove_[c] = x ? groove::Set::unpack(static_cast<uint32_t>(json_integer_value(x))).pack() : 0u;
			}
		}
		// (v3-live) A SET put in place (core/LiveSetsRack.hpp): the recorder, the
		// sync and the sets stay the player's (keepCoreOwn() took their keys out).
		const bool setRecall = json_is_true(json_object_get(rootJ, "setRecall"));
		// (lot 0812, ANALYSE_0712 s_live N2) A set recalled during a scene's
		// ramp of tempo: the ramp ends here, the tempo is the set's (its BPM
		// param, read just before under the engine's lock), not the old set's
		// scene going on gliding over it.
		if (setRecall)
			tempoRamp_.cancel();
		// (lot 0812C live, D4) SONG RAMP: the set's tempo over its bars, from here.
		if (setRecall)
			if (json_t* v = json_object_get(rootJ, "setRampBpm")) {
				float to = math::clamp(static_cast<float>(json_number_value(v)), scenemood::kBpmMin, scenemood::kBpmMax);
				float from = params[BPM_PARAM].getValue();
				if (!tempoRamp_.begin(from, to, transport_.tick.load(std::memory_order_relaxed), songRampBars(songRamp_)))
					params[BPM_PARAM].setValue(to);
			}
		if (!setRecall) {
			recordFromJson(json_object_get(rootJ, "record"));
			syncFromJson(json_object_get(rootJ, "sync"));
			xlFromJson(json_object_get(rootJ, "launchXl"));  // (lot 0612) absent: found by its name
			setsFromJson(json_object_get(rootJ, "sets"));
		}
		// (v6, L3) a set recalled keeps the Undo of Session and of the console
		// (the recall emptied both).
		if (!setRecall)
			mapUndo_.clear();
		// The pins and the rack view (core/PlayDeck.hpp): none in a patch of before.
		json_t* play = json_object_get(rootJ, "play");
		deckRack_ = play && json_is_true(json_object_get(play, "rack"));
		pinsFromJson(play ? json_object_get(play, "session") : nullptr, sessionDeck_);
		pinsFromJson(play ? json_object_get(play, "console") : nullptr, consoleDeck_);
		pinsFromJson(play ? json_object_get(play, "orage") : nullptr, orageDeck_);
		// The pages of the decks: page 1 in a patch of before.
		json_t* pg = play ? json_object_get(play, "pages") : nullptr;
		sessionDeck_.page = json_integer_value(json_array_get(pg, 0)) > 0 ? 1 : 0;
		consoleDeck_.page = json_integer_value(json_array_get(pg, 1)) > 0 ? 1 : 0;
		orageDeck_.page = json_integer_value(json_array_get(pg, 2)) > 0 ? 1 : 0;
		orageOrder_.clear();
		orageOn_ = -1;
		sessionOrder_.clear();
		consoleOrder_.clear();
		sessionOrder_.saw(mapUndo_.serial);
		consoleOrder_.saw(undo_.serial);
		// CLAIRIERE: no key (an older patch) = every strip at rest, page MIX.
		json_t* cl = json_object_get(rootJ, "clairiere");
		json_t* chs = cl ? json_object_get(cl, "ch") : nullptr;
		for (int i = 0; i < kChannels; i++) {
			json_t* a = chs ? json_array_get(chs, i) : nullptr;
			float v[clairiere::kSaved] = {};
			int n = a ? std::min(static_cast<int>(json_array_size(a)), clairiere::kSaved) : 0;
			for (int k = 0; k < n; k++)
				v[k] = static_cast<float>(json_number_value(json_array_get(a, k)));
			chStrip_[i] = clairiere::unpack(v, n);
		}
		// (2026-11-05) The detail, the master bus, the shared effects. A patch
		// of before: the old console, its master as it was, the shared reverb
		// and echo OFF (its sends went nowhere: they still go nowhere).
		auto readNumbers = [](json_t* a, float* v, int max) {
			int n = a && json_is_array(a) ? std::min(static_cast<int>(json_array_size(a)), max) : 0;
			for (int k = 0; k < n; k++)
				v[k] = static_cast<float>(json_number_value(json_array_get(a, k)));
			return n;
		};
		json_t* dyn = cl ? json_object_get(cl, "dyn") : nullptr;
		for (int i = 0; i < kChannels; i++) {
			float v[clairiere::kSavedDyn] = {};
			int n = readNumbers(dyn ? json_array_get(dyn, i) : nullptr, v, clairiere::kSavedDyn);
			clairiere::unpackDyn(chStrip_[i], v, n);
		}
		{
			float v[clairiere::kSavedMaster] = {};
			int n = readNumbers(cl ? json_object_get(cl, "master") : nullptr, v, clairiere::kSavedMaster);
			bus_.master = clairiere::unpackMaster(v, n);
			float r[core::sfx::kReverbSaved + core::sfx::kReverbExtra] = {}, e[core::sfx::kEchoSaved] = {};
			json_t* rj = cl ? json_object_get(cl, "reverb") : nullptr;
			json_t* ej = cl ? json_object_get(cl, "echo") : nullptr;
			int rn = readNumbers(rj, r, core::sfx::kReverbSaved + core::sfx::kReverbExtra), en = readNumbers(ej, e, core::sfx::kEchoSaved);
			bus_.reverb = core::sfx::unpackReverb(r, rn);
			bus_.echo = core::sfx::unpackEcho(e, en);
			// (2026-11-13) the engines (fewer numbers: 224 and ECHO, as before)
			core::sfx::unpackReverbMore(bus_.reverb, r + core::sfx::kReverbSlots, rn - core::sfx::kReverbSlots);
			core::sfx::unpackReverbExtra(bus_.reverb, r + core::sfx::kReverbSaved, rn - core::sfx::kReverbSaved);  // (lot2012 reverbes)
			core::sfx::unpackEchoMore(bus_.echo, e + core::sfx::kEchoSlots, en - core::sfx::kEchoSlots);
			if (!rj)
				bus_.reverb.on = 0.f;
			if (!ej)
				bus_.echo.on = 0.f;
		}
		{  // (2026-11-12) SC BUS (absent: the bus as before), MASTER+ (absent: no
			// ceiling, no low cut, the elements' sends on the fader: as it sounded),
			// DUCK+ BAND and SHAPE (absent: FULL, USER).
			clairiere::Mix m;
			m.bus.sc = core::ScBusSet();
			m.bus.sc.length = core::SCLEN_SOURCE;  // (lot22) OWN is a new Core's
			m.bus.out = clairiere::OutSet::old();
			float v[clairiere::kSavedPage] = {};
			clairiere::unpackPage(m, clairiere::P_SCBUS, v, readNumbers(cl ? json_object_get(cl, "scbus") : nullptr, v, clairiere::kSavedPage));
			float o[clairiere::kSavedPage] = {};
			clairiere::unpackPage(m, clairiere::P_MASTER2, o, readNumbers(cl ? json_object_get(cl, "out") : nullptr, o, clairiere::kSavedPage));
			bus_.sc = m.bus.sc;
			bus_.out = m.bus.out;
			float xo[clairiere::kSavedPage] = {};  // (lot 2412) XONE (absent: fully open, not in the path)
			clairiere::unpackPage(m, clairiere::P_XONE, xo, readNumbers(cl ? json_object_get(cl, "xone") : nullptr, xo, clairiere::kSavedPage));
			bus_.xone = m.bus.xone;
			// (2026-11-19, REANALYSE4 console) Master's new default (0 dB) for a
			// patch that still had the old one untouched, once ("masterMig"), and
			// only where the CEILING is on: elsewhere the 2.3 dB more could clip
			// (Shift + Master = MATCH brings it up cleanly).
			if (!json_object_get(rootJ, "masterMig") && bus_.out.ceilingOn()
			    && std::fabs(params[MASTER_PARAM].getValue() - 0.875f) < 1e-4f)
				params[MASTER_PARAM].setValue(1.f);
			{  // (2026-11-19, REANALYSE4 console) WIDTH (absent: 0, untouched)
				float w[kChannels] = {};
				int n = readNumbers(cl ? json_object_get(cl, "width") : nullptr, w, kChannels);
				for (int i = 0; i < kChannels; i++)
					chStrip_[i].width = i < n && std::isfinite(w[i]) ? math::clamp(w[i], -1.f, 1.f) : 0.f;
			}
			json_t* dyn2 = cl ? json_object_get(cl, "dyn2") : nullptr;
			for (int i = 0; i < kChannels; i++) {
				float d[clairiere::kSavedDyn2] = {};
				int n = readNumbers(dyn2 ? json_array_get(dyn2, i) : nullptr, d, clairiere::kSavedDyn2);
				clairiere::unpackDyn2(chStrip_[i], d, n);
			}
			// The inserts (absent: none, the channels as before).
			json_t* ins = cl ? json_object_get(cl, "inserts") : nullptr;
			for (int i = 0; i < kChannels; i++) {
				json_t* t = ins ? json_array_get(ins, i) : nullptr;
				const char* want = json_is_string(t) ? json_string_value(t) : "";
				if (setRecall) {  // (v3-live) a set: an insert that stays the same keeps its tail (no click)
					char now[core::kInsertTextMax];
					chIns_[i]->s.write(now, sizeof(now));
					if (std::strcmp(now, want) == 0)
						continue;
				}
				chIns_[i]->s.read(want);
				chIns_[i]->restart();
			}
		}
		nav_ = clairiere::Nav();
		if (json_t* v = cl ? json_object_get(cl, "page") : nullptr)
			nav_.show(static_cast<int>(json_integer_value(v)));
		{  // (2026-11-20, volume2) The four buses. Absent (a patch of before): A and B
			// as they were (their keys above), C and D OFF.
			json_t* bj = cl ? json_object_get(cl, "buses") : nullptr;
			{  // (2026-11-22, console) clairiere::Bus::restoreBuses (tests/test_console_buses.cpp)
				float v[kBuses][core::sfx::kBusMoreMax];
				int n[kBuses] = {};
				for (int b = 0; b < kBuses; b++) {
					for (float& x : v[b])
						x = 0.f;
					if (bj)
						n[b] = readNumbers(json_array_get(bj, b), v[b], core::sfx::kBusMoreMax);
				}
				bus_.restoreBuses(bj != nullptr, v, n);
			}
			float rd[2] = {};
			int n = readNumbers(cl ? json_object_get(cl, "retDuck") : nullptr, rd, 2);
			for (int k = 0; k < 2; k++)
				bus_.retDuck[k] = k < n && std::isfinite(rd[k]) ? math::clamp(rd[k], 0.f, 1.f) : 0.f;
			json_t* vj = json_object_get(rootJ, "volume2");
			json_t* pg = vj ? json_object_get(vj, "page") : nullptr;
			json_t* tb = vj ? json_object_get(vj, "tab") : nullptr;
			json_t* qt = vj ? json_object_get(vj, "quant") : nullptr;
			volPage_ = pg ? math::clamp(static_cast<int>(json_integer_value(pg)), 0, volume::kPages - 1) : volume::P_VOLUME;
			dev_ = volume::Dev();
			dev_.tab = tb ? math::clamp(static_cast<int>(json_integer_value(tb)), 0, volume::kTabs - 1) : volume::T_EQ;
			muteQuant_ = qt ? math::clamp(static_cast<int>(json_integer_value(qt)), 0, volume::kQuants - 1) : volume::Q_BAR;
		}
		{  // (corr2 console, A10) absent = POST, open
			json_t* pj = json_object_get(rootJ, "sendPre");
			json_t* mj = json_object_get(rootJ, "sendMute");
			for (int i = 0; i < kChannels; i++) {
				json_t* a = pj ? json_array_get(pj, i) : nullptr;
				json_t* b = mj ? json_array_get(mj, i) : nullptr;
				sendPre_[i] = static_cast<uint8_t>((a ? json_integer_value(a) : 0) & 0xF);
				sendMute_[i] = static_cast<uint8_t>((b ? json_integer_value(b) : 0) & 0xF);
				for (int k = 0; k < 4; k++)
					sendG_[i][k] = (sendMute_[i] >> k & 1u) ? 0.f : 1.f;
				const bool shut = params[muteP(i)].getValue() > 0.5f;
				preRamp_[i].now = preRamp_[i].target = shut ? 0.f : 1.f;
			}
		}
		{  // (corr2 console, A3) absent = 1 s (U7)
			json_t* mf = json_object_get(rootJ, "muteFade");
			muteFade_ = mf ? math::clamp(static_cast<float>(json_number_value(mf)), core::mutehold::kFadeMin, core::mutehold::kFadeMax)
			               : core::mutehold::kFadeDefault;
		}
		if (!setRecall)  // (v6, L3)
			undo_.clear();
		// (2026-11-05) LIVE: a patch of before = CONCERT MODE on, no glide, no key memory.
		json_t* live = json_object_get(rootJ, "live");
		json_t* conc = live ? json_object_get(live, "concert") : nullptr;
		concert_ = !conc || json_is_true(conc);
		// (2026-11-05) wave 3: twin row. Absent (a patch of before): twins take no
		// button (the sound is the same: channels and SLOT sources keep `slot`).
		twinButtons_.store(json_is_true(json_object_get(rootJ, "twinButtons")));
		{  // (2026-11-19, REANALYSE4 console) LOUD; absent: trim 0 dB, as it sounded.
			json_t* lj = json_object_get(rootJ, "loud");
			json_t* t = lj ? json_object_get(lj, "target") : nullptr;
			json_t* tr = lj ? json_object_get(lj, "trim") : nullptr;
			loud_.target = t ? math::clamp(static_cast<int>(json_integer_value(t)), 0, core::LoudMatch::kTargets - 1)
			                 : core::LoudMatch::kDefaultTarget;
			float trim = tr ? static_cast<float>(json_number_value(tr)) : 0.f;
			loud_.trimDb = std::isfinite(trim) ? math::clamp(trim, -core::LoudMatch::kMaxDb, core::LoudMatch::kMaxDb) : 0.f;
			loud_.gain = std::pow(10.f, loud_.playedDb(bus_.out.ceilingOn()) / 20.f);  // no glide at load ((v10) the trim that plays)
			loudCeilingWas_ = bus_.out.ceilingOn();  // (v10) nothing to say at load
		}
		// (2026-11-19, REANALYSE4 console) Absent (a patch of before): BY PLACE,
		// every machine on the channel it had (its levels, its strip, its inserts).
		{  // (lot 0812H entree) IN GAIN; absent (a patch of before): 0 dB, the sound as it came
			json_t* ig = json_object_get(rootJ, "inGainDb");
			for (int i = 0; i < kInChannels; i++) {
				json_t* v = ig ? json_array_get(ig, i) : nullptr;
				float db = v ? static_cast<float>(json_number_value(v)) : 0.f;
				db = db <= inputstrip::kGainMinDb - 0.5f ? inputstrip::kOffDb : math::clamp(db, inputstrip::kGainMinDb, inputstrip::kGainMaxDb);
				inGainDb_[i].store(db, std::memory_order_relaxed);
				inGainLin_[i].store(inputstrip::gainLinear(db), std::memory_order_relaxed);
			}
		}
		{
			json_t* co = json_object_get(rootJ, "chOrder");
			chOrder_.store(co && json_integer_value(co) == chorder::BY_MACHINE ? chorder::BY_MACHINE : chorder::BY_PLACE);
			// (corrjeu) The strips just read are those of these machines; absent (a
			// patch, a set of before): the order gives the channels, as it did.
			json_t* ow = json_object_get(rootJ, "chOwners");
			stripAsk_.store(false);
			chResort_.store(false);
			chOwnClear();
#ifdef PUSHRACK_APP
			json_t* st = json_object_get(rootJ, "chSeats");  // (voies)
#else
			json_t* st = nullptr;
#endif
			for (int c = 0; c < kChannels && !json_is_array(st); c++) {
				json_t* v = ow ? json_array_get(ow, c) : nullptr;
				if (json_is_integer(v))
					seats_.id[c][0] = json_integer_value(v);
				for (int k = 0; k < chorder::kShare; k++)  // (a set recalled: no cut of the patch before)
					cutOf(c, k).setValue(0.f);
			}
			for (size_t i = 0; i < json_array_size(st); i++) {
				json_t* o = json_array_get(st, i);
				const int c = static_cast<int>(json_integer_value(json_array_get(o, 0))), k = static_cast<int>(json_integer_value(json_array_get(o, 1)));
				const int64_t id = json_is_integer(json_array_get(o, 2)) ? json_integer_value(json_array_get(o, 2)) : -1;
				int c0 = 0, k0 = 0;
				if (c < 0 || c >= kChannels || k < 0 || k >= chorder::kShare || id < 0 || seats_.find(id, c0, k0))
					continue;
				seats_.id[c][k] = id;
				seats_.hand[c][k] = json_is_true(json_array_get(o, 3));
			}
		}
		json_t* gl = live ? json_object_get(live, "glide") : nullptr;
		glide_ = gl ? math::clamp(static_cast<int>(json_integer_value(gl)), 0, livecore::kGlideCount - 1) : 0;
		{  // (lot 0812B) the rack's reach of its ENERGY; absent (a patch of before) = EACH, as it played
			json_t* rr = live ? json_object_get(live, "rackNrgReach") : nullptr;
			core::rackReach().store(rr ? math::clamp(static_cast<int>(json_integer_value(rr)), 0, core::kReaches - 1) : core::REACH_EACH);
		}
		// (2026-11-05, son) A patch of before: ANALOG CHARACTER on.
		json_t* analog = json_object_get(rootJ, "analog");
		core::analogSwitch().store(!analog || json_is_true(analog), std::memory_order_relaxed);
		keys_ = livecore::KeyBook();
		json_t* keys = live ? json_object_get(live, "keys") : nullptr;
		for (int n = 0; n < livecore::KeyBook::kMemories; n++) {
			json_t* k = keys ? json_array_get(keys, n) : nullptr;
			if (!json_is_array(k) || json_array_size(k) < 2)
				continue;
			livecore::Key key;
			key.root = math::clamp(static_cast<int>(json_integer_value(json_array_get(k, 0))), 0, 11);
			key.mood = scalepages::clampMood(json_integer_value(json_array_get(k, 1)));
			keys_.store(n, key);
		}
		pendingMix_.clear();
		cutAsk_ = 0;
		// (2026-11-05) wave 3: a patch of before: no macro, nothing cued.
		rackmix::macrosFromJson(json_object_get(rootJ, "macros"), macro_.set);
		macro_.undo.clear();
		// (2026-11-14, r2) The RACK LFO on the macros: absent = none (as before).
		{
			json_t* ml = json_object_get(rootJ, "r2MacroLfo");
			for (int n = 0; n < core::kRackMacros; n++) {
				json_t* v = json_is_array(ml) ? json_array_get(ml, n) : nullptr;
				float d = v && json_is_number(v) ? static_cast<float>(json_number_value(v)) : 0.f;
				macroLfo_[n] = std::isfinite(d) ? (d < -1.f ? -1.f : (d > 1.f ? 1.f : d)) : 0.f;
			}
		}
		rackmix::cueFromJson(json_object_get(rootJ, "cue"), cue_);
		finalJeuFromJson(rootJ);  // (2026-11-12, final, socle_jeu)
	}

	// -------------------------------------------------------------------------
	// (2026-11-12, final, socle_jeu) What the final phase saves with Core. Every
	// key absent = the behaviour of before (a patch saved before loads as it was).
	// -------------------------------------------------------------------------
	static_assert(core::SceneMacros::kScenesMax >= session::kScenes, "a row of macro values a rack scene");
	/// Every frame: the rack scene changed = the macros' values kept and given back.
	void processSceneMacros() {
		if (rackScene_ == macroSceneSeen_)
			return;
		sceneMacros_.change(macroSceneSeen_, rackScene_, macro_.set);
		// (2026-11-13, r1) The common effects of each rack scene (off: as before).
		if (sceneFxOn_ && sceneFx_.change(macroSceneSeen_, rackScene_, coreFx()))
			fxMacroRx_.rebase();
		if (sceneFxOn_)  // (corr console, A16) the groups' COMP and inserts, with them
			groupScenes_.change(macroSceneSeen_, rackScene_, group_);
		macroSceneSeen_ = rackScene_;
	}
	// (2026-11-13, r1) Numbers of the rack scenes' effects (as dataToJson's).
	static json_t* fxNumbers(const float* v, int n) {
		json_t* a = json_array();
		for (int k = 0; k < n; k++)
			json_array_append_new(a, json_real(v[k]));
		return a;
	}
	static int fxReadNumbers(json_t* a, float* v, int max) {
		int n = a && json_is_array(a) ? std::min(static_cast<int>(json_array_size(a)), max) : 0;
		for (int k = 0; k < n; k++)
			v[k] = static_cast<float>(json_number_value(json_array_get(a, k)));
		return n;
	}
	void finalJeuToJson(json_t* rootJ) {
		json_t* f = json_object();
		json_object_set_new(f, "fineSwing", json_boolean(fineSwing_));
		json_object_set_new(f, "swing8", json_boolean(swing8_));  // (corr genres, E14) absent = sixteenths
		if (meterSwitch_.shown(meterState_) != core::meter::M44)  // (lot2012 mesure) absent = 4/4
			json_object_set_new(f, "meter", json_integer(meterSwitch_.shown(meterState_)));
		json_object_set_new(f, "rackLfo", json_integer(rackLfo_.pack()));
		// (2026-11-13, r1) The common effects in the rack scenes (absent: off) and what each kept.
		json_object_set_new(f, "sceneFxOn", json_boolean(sceneFxOn_));
		if (isPrimary()) {
			json_t* sf = json_array();
			for (int n = 0; n < session::kScenes; n++) {
				if (!sceneFx_.has[n]) {
					json_array_append_new(sf, json_null());
					continue;
				}
				const core::corefx::SceneFx::Snap& sn = sceneFx_.s[n];
				float r[core::sfx::kReverbSaved + core::sfx::kReverbExtra], e[core::sfx::kEchoSaved];
				core::sfx::packReverb(sn.reverb, r);
				core::sfx::packReverbMore(sn.reverb, r + core::sfx::kReverbSlots);
				core::sfx::packReverbExtra(sn.reverb, r + core::sfx::kReverbSaved);  // (lot2012 reverbes)
				core::sfx::packEcho(sn.echo, e);
				core::sfx::packEchoMore(sn.echo, e + core::sfx::kEchoSlots);
				json_t* o = json_object();
				json_object_set_new(o, "reverb", fxNumbers(r, core::sfx::kReverbSaved + core::sfx::kReverbExtra));
				json_object_set_new(o, "echo", fxNumbers(e, core::sfx::kEchoSaved));
				json_object_set_new(o, "insMix", fxNumbers(sn.insMix, kChannels));
				if (sn.hasMore) {  // (v1 coherence) the four buses (key absent: they stay at a launch, as before)
					json_t* bm = json_array();
					for (int b = 0; b < core::sfx::kBusCount; b++) {
						float v[core::sfx::kBusMoreMax];
						int nb = core::sfx::packBusMore(sn.more[b], b, v);
						json_array_append_new(bm, fxNumbers(v, nb));
					}
					json_object_set_new(o, "buses", bm);
				}
				json_array_append_new(sf, o);
			}
			json_object_set_new(f, "sceneFx", sf);
		}
		// (2026-11-13, r1) The soft takeover of the rack macros (absent: off, the jump of before).
		json_object_set_new(f, "softTakeover", json_boolean(softTakeover_.load(std::memory_order_relaxed)));
		// The macros' values of each rack scene (null = none kept), and what
		// they are now for the scene playing.
		if (isPrimary()) {
			json_t* sm = json_array();
			for (int s = 0; s < session::kScenes; s++) {
				if (!sceneMacros_.has[s]) {
					json_array_append_new(sm, json_null());
					continue;
				}
				json_t* a = json_array();
				for (int n = 0; n < core::kRackMacros; n++)
					json_array_append_new(a, json_real(sceneMacros_.v[s][n]));
				json_array_append_new(sm, a);
			}
			json_object_set_new(f, "sceneMacros", sm);
			// The rack scene that plays and the scene the chain counts (its passes
			// start again at Play, as after any stop).
			json_object_set_new(f, "rackScene", json_integer(rackScene_));
			json_object_set_new(f, "chainScene", json_integer(chainRun_.count.playing));
		}
		json_object_set_new(rootJ, "finalJeu", f);
	}
	void finalJeuFromJson(json_t* rootJ) {
		json_t* f = json_object_get(rootJ, "finalJeu");
		// FINE SWING: off in a patch of before (its swing stays in whole ticks).
		fineSwing_ = f && json_is_true(json_object_get(f, "fineSwing"));
		swing8_ = f && json_is_true(json_object_get(f, "swing8"));  // (corr genres, E14) a patch of before: sixteenths
		{  // (lot2012 mesure) the meter: absent = 4/4; a set recalled while the clock runs: on the bar
			json_t* m = f ? json_object_get(f, "meter") : nullptr;
			const int id = core::meter::clampId(json_is_integer(m) ? static_cast<int>(json_integer_value(m)) : 0);
			if (running_)
				meterSwitch_.asked = id;
			else {
				meterSwitch_.now(meterState_, id, transport_.tick.load(std::memory_order_relaxed));
				publishMeter();
			}
		}
		// (2026-11-13, r1) The soft takeover of the rack macros after a scene: off
		// in a patch of before (a turn of a macro puts its controls at its value).
		softTakeover_.store(f && json_is_true(json_object_get(f, "softTakeover")), std::memory_order_relaxed);  // (r2 B1) this Core's
		// (2026-11-13, r1) The common effects in the rack scenes: off and none in a patch of before.
		sceneFxOn_ = f && json_is_true(json_object_get(f, "sceneFxOn"));
		sceneFx_.clear();
		json_t* sf = f ? json_object_get(f, "sceneFx") : nullptr;
		for (int n = 0; n < session::kScenes && n < core::corefx::SceneFx::kScenesMax && json_is_array(sf); n++) {
			json_t* o = json_array_get(sf, n);
			if (!json_is_object(o))
				continue;
			float r[core::sfx::kReverbSaved + core::sfx::kReverbExtra] = {}, e[core::sfx::kEchoSaved] = {}, im[kChannels] = {};
			int rn = fxReadNumbers(json_object_get(o, "reverb"), r, core::sfx::kReverbSaved + core::sfx::kReverbExtra);
			int en = fxReadNumbers(json_object_get(o, "echo"), e, core::sfx::kEchoSaved);
			int in = fxReadNumbers(json_object_get(o, "insMix"), im, kChannels);
			core::corefx::SceneFx::Snap& sn = sceneFx_.s[n];
			sn.reverb = core::sfx::unpackReverb(r, rn);
			core::sfx::unpackReverbMore(sn.reverb, r + core::sfx::kReverbSlots, rn - core::sfx::kReverbSlots);
			core::sfx::unpackReverbExtra(sn.reverb, r + core::sfx::kReverbSaved, rn - core::sfx::kReverbSaved);  // (lot2012 reverbes)
			sn.echo = core::sfx::unpackEcho(e, en);
			core::sfx::unpackEchoMore(sn.echo, e + core::sfx::kEchoSlots, en - core::sfx::kEchoSlots);
			for (int c = 0; c < kChannels && c < core::corefx::kChannelsMax; c++)
				sn.insMix[c] = c < in && std::isfinite(im[c]) ? std::max(0.f, std::min(1.f, im[c])) : 1.f;
			// (v1 coherence) The four buses of the scene (absent: a scene kept before, C and D left as they are).
			sn.hasMore = false;
			json_t* bm = json_object_get(o, "buses");
			if (json_is_array(bm) && json_array_size(bm) == static_cast<size_t>(core::sfx::kBusCount)) {
				for (int b = 0; b < core::sfx::kBusCount; b++) {
					float v[core::sfx::kBusMoreMax] = {};
					int nb = fxReadNumbers(json_array_get(bm, b), v, core::sfx::kBusMoreMax);
					sn.more[b] = core::sfx::BusMore();
					core::sfx::unpackBusMore(sn.more[b], b, v, nb);
				}
				sn.hasMore = true;
			}
			sceneFx_.has[n] = true;
		}
		// The rack LFO: 1 BAR, SINE, SYNC in a patch of before (nothing used it).
		rackLfo_ = core::ModLfo();
		rackLfo_.sync = true;
		if (json_t* v = f ? json_object_get(f, "rackLfo") : nullptr)
			rackLfo_.unpack(static_cast<int>(json_integer_value(v)));
		// The macros of the rack scenes: none in a patch of before (they stay as
		// they are when a scene is launched, as before).
		sceneMacros_.clear();
		json_t* sm = f ? json_object_get(f, "sceneMacros") : nullptr;
		for (int s = 0; s < session::kScenes && sm; s++) {
			json_t* a = json_array_get(sm, s);
			if (!json_is_array(a))
				continue;
			sceneMacros_.has[s] = true;
			for (int n = 0; n < core::kRackMacros; n++)
				sceneMacros_.v[s][n] = core::macroClamp01(static_cast<float>(json_number_value(json_array_get(a, n))));
		}
		// The rack scene that plays and the chain's: none in a patch of before.
		if (json_t* v = f ? json_object_get(f, "rackScene") : nullptr) {
			int n = static_cast<int>(json_integer_value(v));
			rackScene_ = session::validScene(n) ? n : -1;
		}
		if (json_t* v = f ? json_object_get(f, "chainScene") : nullptr) {
			int n = static_cast<int>(json_integer_value(v));
			chainRun_.count.start(session::validScene(n) ? n : -1);  // no landing: the key & tempo stay
			chainRun_.origin = -1;
			chainRun_.pending = -1;
			chainBefore_ = chainRun_;
			rackBefore_ = rackScene_;  // (lot 0812)
		}
		macroSceneSeen_ = rackScene_;  // loading is no change of scene
	}
};

/// (2026-11-05) wave 3: Push Core's menu for the set to WAV and the scenes'
/// key & tempo (the same as the Push: the edits go through the audio thread,
/// into the scenes' Undo).
static void appendSceneMenus(Menu* menu, PushCore* m) {
	menu->addChild(new MenuSeparator);
	menu->addChild(createMenuLabel("Record the set (Session: Shift + Record)"));
	char rec[32] = "";
	if (m->recorder_.recording())
		setrec::elapsedText(m->recorder_.frames(), m->recorder_.rate(), rec, sizeof(rec));
	menu->addChild(createMenuItem(m->recorder_.busy() ? "Stop recording" : "Start recording the master to WAV", rec,
		[m]() { m->recAsk_.store(true, std::memory_order_release); }));
	menu->addChild(createIndexSubmenuItem("Recording format", {"WAV 24-bit", "WAV 32-bit float"},
		[m]() { return m->recFormat_.load(std::memory_order_relaxed); },
		[m](int v) { m->recFormat_.store(v, std::memory_order_relaxed); }));
	// (2026-11-19, FIX5) the stems: one WAV per channel with a machine + the FX returns
	menu->addChild(createBoolMenuItem("Record stems too (a WAV per machine + FX returns)", "",
		[m]() { return m->recStems_.load(std::memory_order_relaxed); },
		[m](bool v) { m->recStems_.store(v, std::memory_order_relaxed); }));
	std::string folder = m->recorder_.folder();
	menu->addChild(createMenuItem("Open recordings folder", "", [folder]() {
		system::createDirectories(folder);
		system::openDirectory(folder);
	}));
	menu->addChild(createMenuLabel(folder));
	if (!m->recorder_.busy() && m->recorder_.path()[0])
		menu->addChild(createMenuLabel(std::string("Last: ") + system::getFilename(m->recorder_.path())));
	// (v3-live, 2026-11-23) SETS and SYNC (Session > User: the SETS page).
	menu->addChild(new MenuSeparator);
	menu->addChild(createMenuLabel("SETS: the whole rack in one gesture (Session: User)"));
	{
		std::vector<std::string> q;
		for (int i = 0; i < livesets::Q_COUNT; i++)
			q.push_back(livesets::quantName(i));
		menu->addChild(createIndexSubmenuItem("A set lands on", q,
			[m]() { return m->sets_.lander.quant; },
			[m](int v) { m->setsQuantAsk_.store(v, std::memory_order_release); }));
	}
	std::string setsFolder = m->sets_.folder;
	menu->addChild(createMenuItem("Open sets folder", "", [setsFolder]() {
		system::createDirectories(setsFolder);
		system::openDirectory(setsFolder);
	}));
	menu->addChild(createIndexSubmenuItem("SYNC", {"Off (Core's own clock)", "MIDI lead: Core sends the clock", "MIDI follow: Core follows the clock", "Ableton Link: the tempo and bar of Live and the others"},
		[m]() { return m->syncMode_.load(std::memory_order_relaxed); },
		[m](int v) { m->syncMode_.store(v, std::memory_order_relaxed); }));
	menu->addChild(createSubmenuItem("SYNC: MIDI clock out port", "", [m](Menu* sub) { appendMidiMenu(sub, &m->syncOut_); }));
	menu->addChild(createSubmenuItem("SYNC: MIDI clock in port", "", [m](Menu* sub) { appendMidiMenu(sub, &m->syncIn_); }));
	// (corr console, A16) THE GROUP BUSES: on the Push (Volume > Device > MIX 3/3
	// GROUP); here what they hold.
	{
		menu->addChild(new MenuSeparator);
		for (int k = 0; k < core::group::kGroups; k++) {
			std::string who;
			for (int c = 0; c < kChannels; c++)
				if (m->vca_.of[c] == k + 1)
					who += (who.empty() ? "" : " ") + std::to_string(c + 1);
			const core::InsertState& st = m->group_.g[k].ins->s;
			char line[160];
			std::snprintf(line, sizeof(line), "GROUP %s: %s  INS %s / %s  COMP %d%%", core::group::kNames[k],
			              who.empty() ? "no channel" : ("ch " + who).c_str(), core::insertSpec(st.fx).name, core::insertSpec(st.fx2).name,
			              static_cast<int>(std::lround(m->group_.g[k].set.comp * 100.f)));
			menu->addChild(createMenuLabel(line));
		}
		menu->addChild(createMenuLabel("(Push: Volume > Device > MIX 3/3 GROUP)"));
	}
	// (2026-11-05) wave 4: the page of rack scenes the scene buttons show (Shift + Up / Down on Session).
	menu->addChild(createIndexSubmenuItem("Rack scenes: page shown", {"A (A1-A8)", "B (B1-B8)", "C (C1-C8)", "D (D1-D8)"},
		[]() { return static_cast<size_t>(session::clampScenePage(session::sharedPage().load(std::memory_order_relaxed))); },
		[](size_t p) { session::sharedPage().store(session::clampScenePage(static_cast<int>(p)), std::memory_order_relaxed); }));
	menu->addChild(createSubmenuItem("Rack scenes: key & tempo", "", [m](Menu* sub) {
		sub->addChild(createMenuLabel("Lands with the scene (on the bar); KEEP = unchanged"));
		for (int n = 0; n < session::kScenes; n++) {  // (2026-11-05) wave 4: the 32, A1-D8
			if (n > 0 && session::rowOfScene(n) == 0)
				sub->addChild(new MenuSeparator);
			char kt[24], tt[24];
			const scenemood::SceneMood cur = session::sharedMap().moods[n];
			scenemood::keyText(cur, kt, sizeof(kt));
			scenemood::tempoText(cur, tt, sizeof(tt));
			std::string title = session::sharedMap().name(n)[0] ? string::f("%s %s", session::sceneTag(n), session::sharedMap().name(n))
			                                                       : std::string(session::sceneTag(n));
			sub->addChild(createSubmenuItem(title, string::f("key %s, tempo %s", kt, tt), [m, n](Menu* sm) {
				auto ask = [m, n](const scenemood::SceneMood& v) {
					PushCore::MoodAsk a;
					a.scene = n;
					a.m = v;
					m->moodAsks_.push(a);
				};
				const scenemood::SceneMood now = session::sharedMap().moods[n];
				sm->addChild(createSubmenuItem("Key", "", [now, ask](Menu* km) {
					km->addChild(createCheckMenuItem("Keep", "", [now]() { return now.keepsKey(); }, [now, ask]() {
						scenemood::SceneMood v = now;
						v.root = scenemood::kKeep;
						ask(v);
					}));
					for (int r = 0; r < 12; r++)
						km->addChild(createSubmenuItem(theory::noteName(r), "", [now, ask, r](Menu* mm) {
							// (GAMMES) The moods, then a submenu a page of scales.
							auto scales = [now, ask, r](Menu* pm, int page) {
								for (int md = page * theory::kScalesPerPage; md < (page + 1) * theory::kScalesPerPage; md++)
									pm->addChild(createCheckMenuItem(string::f("%s (%s)", theory::mood(md).name, theory::mood(md).mode), "",
										[now, r, md]() { return now.root == r && now.mood == md; },
										[now, ask, r, md]() {
											scenemood::SceneMood v = now;
											v.root = static_cast<int8_t>(r);
											v.mood = static_cast<int8_t>(md);
											ask(v);
										}));
							};
							scales(mm, 0);
							for (int page = 1; page < theory::kScalePages; page++)
								mm->addChild(createSubmenuItem(theory::scalePageName(page), "", [scales, page](Menu* pm) { scales(pm, page); }));
						}));
				}));
				float bpm = m->params[PushCore::BPM_PARAM].getValue();
				sm->addChild(createSubmenuItem("Tempo", now.keepsTempo() ? "keep" : string::f("%.1f", now.bpm), [now, ask, bpm](Menu* tm) {
					tm->addChild(createCheckMenuItem("Keep", "", [now]() { return now.keepsTempo(); }, [now, ask]() {
						scenemood::SceneMood v = now;
						v.bpm = 0.f;
						ask(v);
					}));
					tm->addChild(createMenuItem(string::f("The tempo now (%.1f)", bpm), "", [now, ask, bpm]() {
						scenemood::SceneMood v = now;
						v.bpm = bpm;
						ask(v);
					}));
					const float steps[4] = {1.f, -1.f, 5.f, -5.f};
					for (float d : steps)
						if (!now.keepsTempo())
							tm->addChild(createMenuItem(string::f("%+.0f BPM", d), "", [now, ask, d]() {
								scenemood::SceneMood v = now;
								v.bpm += d;
								ask(v);
							}));
				}));
				std::vector<std::string> ramps;
				for (int i = 0; i < scenemood::kRampCount; i++) {
					char b[16];
					scenemood::rampText(i, b, sizeof(b));
					ramps.push_back(b);
				}
				sm->addChild(createIndexSubmenuItem("Ramp of the tempo", ramps, [n]() { return static_cast<size_t>(session::sharedMap().moods[n].ramp); },
					[now, ask](size_t i) {
						scenemood::SceneMood v = now;
						v.ramp = static_cast<uint8_t>(i);
						ask(v);
					}));
				sm->addChild(createMenuItem("All back to KEEP", "", [ask]() { ask(scenemood::SceneMood()); }));
			}));
		}
	}));
}

// ---------------------------------------------------------------------------
// Widget
// ---------------------------------------------------------------------------

/// A control drawn on the virtual Push that is also one Rack param (the Tempo
/// encoder is BPM_PARAM, Play is RUN_PARAM...). The param gets a real widget
/// laid over the drawn control, for what Rack gives a param: the tooltip with
/// its value, and the right-click menu (type a value, initialize, MIDI map).
/// It draws nothing and leaves the left button and the wheel alone, so they
/// reach the virtual Push underneath: a click is still a touch or a press of
/// the Push, a drag still turns the encoder through Core's own handling
/// (acceleration, Shift = fine, the value on the display).
struct PushParam : app::ParamWidget {
	void onButton(const ButtonEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT)
			return;  // neither consumed nor stopped: the next widget under the mouse gets it
		ParamWidget::onButton(e);
	}
	void onHoverScroll(const HoverScrollEvent& e) override { (void) e; }
	void onDoubleClick(const DoubleClickEvent& e) override { (void) e; }
};

/// (fusion 6) A channel's fader on the panel: the LEVEL param (core/PanelMixer.hpp:
/// a drag along the track = the full travel; double click = the default;
/// right click = Rack's menu). It draws nothing: MixLayer paints the thumb.
/// (CERNES) Upright in its strip of the console: a drag upwards raises it,
/// every channel the same track (core/cernes/CoreGeom.hpp kFaderLen).
struct MixFader : app::Knob {
	MixFader() {
		horizontal = false;
		forceLinear = true;
		smooth = false;
	}
	void setTrack(float lenPx) { speed = panelmix::dragSpeed(lenPx); }
};

/// (CERNES) A latched key of the panel (a channel's M or S, PLAY, CLICK): its
/// param, a click toggles it (Rack's switch: undo, right-click menu). It
/// draws nothing: CoreStrips paints the key, lit or not.
struct MsKey : app::Switch {
	MsKey() { momentary = false; }
};

/// (CERNES) The key PADS in the right band: the centre shows the console or
/// the Push played with the mouse. Painted by CoreStrips.
struct PadsKey : widget::OpaqueWidget {
	std::function<void()> press;
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			if (press)
				press();
			e.consume(this);
		}
	}
};

/// (fusion 6) The faders' thumbs, the VU meters (dBFS, a peak hold, a clip
/// lamp) and the fader marks of the 16 channels, in a framebuffer: painted
/// again only when a row moved, 30 times a second at most (panelmix::Layer),
/// never every frame. (CERNES: upright in the 16 strips of the console, one
/// size; the layer's box is the console's, x from CG::kConX0.)
struct MixLayer : Widget {
	const panelmix::Layer<kInChannels>* layer[2] = {nullptr, nullptr};  // channels 1-8, 9-16; none = the browser
	/// (2026-11-20, perf GPU) PART_FIXED: the tracks, their marks and the VU's
	/// wells, painted once in a framebuffer of their own under the other;
	/// PART_MOVING: the VU, the peak, the clip lamp, the thumbs, again at 30 Hz
	/// while a channel sounds (the whole console was painted again). No strip
	/// reaches into its neighbour: the same picture.
	enum Part { PART_ALL, PART_FIXED, PART_MOVING };
	Part part = PART_ALL;
	void draw(const DrawArgs& args) override {
		namespace CG = cernes::coreGeom;
		const bool demo = !layer[0];
		if (!demo && layer[0]->first && part != PART_FIXED)
			return;
		NVGcontext* vg = args.vg;
		const NVGcolor green = cernes::rgb(0x8FCB6A), amber = cernes::rgb(0xE8C24A), red = cernes::rgb(cernes::kMute);
		const float len = CG::kFaderLen;
		for (int i = 0; i < kChannels; i++) {
			panelmix::Row r;
			if (demo) {  // the module browser: the machines near 0 dB, some sound
				r.lit = i < 11;
				r.fill = r.lit ? static_cast<int>(len * 2.f * (0.34f + 0.07f * (i % 6))) : 0;
				r.thumb = static_cast<int>(len * 2.f * panelmix::faderPos(0.875f));
				r.peak = -1;
			}
			else
				r = layer[i / kInChannels]->row[i % kInChannels];
			const float cx = CG::stripCx(i) - CG::kConX0;
			const float y0 = CG::stripY(i) + CG::kFaderDy0, y1 = y0 + len;
			// The track and its marks (0, -6, -12, -24 dB; -inf is the foot).
			const float tx = cx + CG::kFaderDx;
			const float vx = cx + CG::kVuDx - CG::kVuW / 2.f;
			if (part != PART_MOVING) {
				cernes::rrect(vg, tx - 1.5f, y0, 3.f, len, 1.5f, nvgRGBA(0, 0, 0, 160));
				for (int k = 0; k < panelmix::kMarks - 1; k++) {
					float my = y1 - panelmix::markX(k, len);
					cernes::hline(vg, tx - 7.f, tx - 3.5f, my, k == 0 ? cernes::dim() : cernes::faint());
				}
				// The VU, from the foot: green, amber from -18 dB, red from 0 dB.
				cernes::rrect(vg, vx, y0, CG::kVuW, len, CG::kVuW / 2.f, nvgRGBA(0, 0, 0, 130));
			}
			if (part == PART_FIXED)
				continue;
			const float dFill = r.fill * 0.5f, dAmber = len * panelmix::vuFill(-18.f), dRed = len * panelmix::vuFill(0.f);
			auto seg = [&](float a, float b, NVGcolor c) {
				b = std::min(b, dFill);
				if (b <= a)
					return;
				nvgBeginPath(vg);
				nvgRect(vg, vx, y1 - b, CG::kVuW, b - a);
				nvgFillColor(vg, r.lit ? c : cernes::alpha(c, 0.5f));
				nvgFill(vg);
			};
			seg(0.f, dAmber, green);
			seg(dAmber, dRed, amber);
			seg(dRed, len, red);
			if (r.peak >= 0) {
				float d = r.peak * 0.5f;
				cernes::hline(vg, vx, vx + CG::kVuW, y1 - d, d >= dRed ? red : d >= dAmber ? amber : cernes::ink());
			}
			if (r.clip)
				cernes::disc(vg, vx + CG::kVuW / 2.f, y0 - 4.f, 1.8f, red);
			// The thumb: a cap of cream across the track, a dark line in its middle.
			const float ty = y1 - r.thumb * 0.5f;
			cernes::rrect(vg, tx - 7.f, ty - 3.5f + 1.f, 14.f, 7.f, 2.f, nvgRGBA(0, 0, 0, 110));
			cernes::rrect(vg, tx - 7.f, ty - 3.5f, 14.f, 7.f, 2.f, r.lit ? cernes::ink() : cernes::dim());
			cernes::hline(vg, tx - 5.f, tx + 5.f, ty, nvgRGBA(0x15, 0x10, 0x0B, 200));
		}
	}
};

/// (CERNES) Core's motif: the trunk itself, cut. Its rings, irregular, wide
/// round a heart beyond the band's right end, and a crack of the drying wood.
void coreMotif(NVGcontext* vg, const cernes::Identity& id, float x0, float x1, float h) {
	NVGcolor c = cernes::rgb(id.resin);
	const float cx = x1 + 30.f, cy = h * 0.5f;
	cernes::Rand r(0xC0DEu);
	for (int k = 1; k <= 16; k++) {
		float R = 9.f + k * 7.5f;
		nvgBeginPath(vg);
		for (int s = 0; s <= 72; s++) {
			float a = s / 72.f * 6.2832f;
			float wob = 1.f + 0.035f * std::sin(a * 3.f + k) + 0.02f * std::sin(a * 7.f + k * 1.7f);
			float px = cx + std::cos(a) * R * wob, py = cy + std::sin(a) * R * wob * 0.92f;
			if (s == 0)
				nvgMoveTo(vg, px, py);
			else
				nvgLineTo(vg, px, py);
		}
		nvgStrokeColor(vg, cernes::alpha(c, k % 4 == 0 ? 0.13f : 0.07f));
		nvgStrokeWidth(vg, k % 4 == 0 ? 1.4f : 1.f);
		nvgStroke(vg);
	}
	nvgBeginPath(vg);
	nvgMoveTo(vg, cx - 12.f, cy + 1.f);
	float px = cx - 12.f, py = cy + 1.f;
	while (px > x0 + 10.f) {
		px -= r.in(6.f, 11.f);
		py += r.in(-2.5f, 2.5f);
		nvgLineTo(vg, px, py);
	}
	nvgStrokeColor(vg, cernes::alpha(c, 0.14f));
	nvgStrokeWidth(vg, 1.f);
	nvgStroke(vg);
}

/// (CERNES) What moves on Core's panel, into a framebuffer, again only when
/// one of these changes: the number of channels 1-8 by their jacks in the
/// colour of what feeds them; the device's state and the key PADS in the
/// right band; the root and the mood that play; and, while the centre shows
/// the console, its transport (the screen, PLAY, CLICK) and the 16 strips
/// (number, a ring round it when heard without a cable, the name in its
/// colour, M S).
struct CoreStrips : widget::Widget {
	PushCore* m = nullptr;
	const bool* pads = nullptr;  // the widget's view: the Push (true) or the console
	facade::FbCache cache{0.f};
	void step() override {
		core::PaintSig g;
		g.addBool(pads && *pads);
		if (m) {
			for (int i = 0; i < kChannels; i++) {
				g.addBool(m->chHasSource_[i].load(std::memory_order_relaxed));
				g.add(static_cast<uint32_t>(m->chLink_[i].load(std::memory_order_relaxed)));
				g.addInt(static_cast<int>(m->chColor_[i].load(std::memory_order_relaxed)));
				g.addText(m->chName(i));
				g.addBool(m->params[PushCore::muteP(i)].getValue() > 0.5f);
				g.addBool(m->params[PushCore::soloP(i)].getValue() > 0.5f);
			}
			g.addText(m->statusText());
			g.addBool(m->connected());
			g.addBool(m->params[PushCore::RUN_PARAM].getValue() > 0.5f);
			g.addBool(m->params[PushCore::METRO_PARAM].getValue() > 0.5f);
			g.addInt(static_cast<int>(std::lround(m->params[PushCore::BPM_PARAM].getValue() * 10.f)));
			g.addInt(static_cast<int>(std::lround(m->params[PushCore::SWING_PARAM].getValue() * 100.f)));
		}
		const core::Transport& tr = core::Registry::get().transport;
		g.addInt(tr.root.load(std::memory_order_relaxed));
		g.addInt(tr.mood.load(std::memory_order_relaxed));
		cache.step(this, g.h);
		widget::Widget::step();
	}
	void draw(const DrawArgs& args) override {
		if (!cache.draw(args))
			paint(args);
	}
	void paint(const DrawArgs& args) {
		using namespace cernes;
		namespace CG = cernes::coreGeom;
		NVGcontext* vg = args.vg;
		const NVGcolor res = rgb(identity(kIdCore).resin);
		const NVGcolor green = rgb(0x8FCB6A);
		const bool showPads = pads && *pads;
		// The browser: the machines in their order, guests heard after them.
		static const char* const kDemo[kChannels] = {"FORET", "RACINE", "CANOPEE", "CHANT", "ROSEE", "BRUME", "ORAGE", "RECOLTE",
		                                             "ECORCE", "LIANE", "GRAINE", "", "", "", "", ""};  // (corr surface, B18) machines of today (was Chords, Turing)
		static const uint32_t kDemoCol[kChannels] = {0xE89A3C, 0xD0704A, 0x5CCFA6, 0xE88AA8, 0x8CC8E8, 0xA8B0D0, 0xB088F8, 0xE8C25A,
		                                             0xC8885A, 0x9AD08A, 0x7AC4C8, 0, 0, 0, 0, 0};
		for (int i = 0; i < kChannels; i++) {
			bool has = m ? m->chHasSource_[i].load(std::memory_order_relaxed) : kDemo[i][0] != 0;
			bool internal = has && (m ? (m->chLink_[i].load(std::memory_order_relaxed) & 1u) != 0 : true);
			NVGcolor nc = faint();
			if (has)
				nc = m ? rgb(push::paletteRgb(static_cast<push::PushColor>(m->chColor_[i].load(std::memory_order_relaxed)))) : rgb(kDemoCol[i]);
			char num[4];
			std::snprintf(num, sizeof(num), "%d", i + 1);
			// By the jacks (1-8): the number in the colour of what feeds it.
			if (i < CG::kJackChannels)
				text(vg, CG::kNumX, CG::rowY(i), num, kFontBig, has ? nc : faint(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			if (showPads)
				continue;
			// Its strip of the console.
			const float cx = CG::stripCx(i), y = CG::stripY(i);
			if (internal)  // heard without a cable: a ring of its colour round the number
				ring(vg, cx, y + CG::kNumDy - 0.5f, 7.5f, alpha(nc, 0.9f), 1.2f);
			text(vg, cx, y + CG::kNumDy, num, kFontLabel, has ? ink() : faint(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			const char* name = has ? (m ? m->chName(i) : kDemo[i]) : "\xE2\x80\x94";
			textCut(vg, cx, y + CG::kNameDy, name, kFontLabel, nc, CG::kStripW - 6.f, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			bool mOn = m ? m->params[PushCore::muteP(i)].getValue() > 0.5f : i == 4;
			bool sOn = m ? m->params[PushCore::soloP(i)].getValue() > 0.5f : false;
			key(vg, CG::msX(i), CG::msY(i), CG::kMsW, CG::kMsH, mOn, rgb(kMute), "M", kFontMin, !has && !mOn);
			key(vg, CG::msX(i) + CG::kMsW + CG::kMsGap, CG::msY(i), CG::kMsW, CG::kMsH, sOn, rgb(kSolo), "S", kFontMin, !has && !sOn);
		}
		// The right band: the device answers or not, and how; the key PADS.
		bool ok = m && m->connected();
		const char* status = m ? m->statusText() : "Push 1 (preview)";
		light(vg, CG::kBayX0 + 4.f, kHeaderH / 2.f - 6.f, ok, green, 4.f);
		text(vg, CG::kBayX0 + 14.f, kHeaderH / 2.f - 6.f, ok ? "PUSH CONNECTED" : "PUSH", kFontSection, ok ? ink() : dim(),
		     NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
		textCut(vg, CG::kBayX0, kHeaderH / 2.f + 8.f, status, kFontLabel, ok ? green : dim(), CG::kPadsX - 8.f - CG::kBayX0,
		        NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
		key(vg, CG::kPadsX, CG::kPadsY, CG::kPadsW, CG::kPadsH, showPads, res, "PADS", kFontLabel);
		// The root and the mood that play, under their knobs.
		const core::Transport& tr = core::Registry::get().transport;
		int root = tr.root.load(std::memory_order_relaxed), mood = tr.mood.load(std::memory_order_relaxed);
		const char* mname = mood >= 0 && mood < theory::kMoodCount ? theory::mood(mood).name : "";
		text(vg, CG::bayX(3), CG::lineLabelY(2), theory::noteName(root), kFontLabel, res, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		float mw = CG::kBayPitch + 2.f;
		textCut(vg, CG::bayX(4) - mw / 2.f, CG::lineLabelY(2), mname, kFontLabel, res, mw);
		if (showPads)
			return;
		// The transport: the screen (the tempo, playing or not; the key, the swing).
		bool run = m ? m->params[PushCore::RUN_PARAM].getValue() > 0.5f : true;
		bool metro = m ? m->params[PushCore::METRO_PARAM].getValue() > 0.5f : false;
		float bpm = m ? m->params[PushCore::BPM_PARAM].getValue() : 120.f;
		int swing = m ? static_cast<int>(std::lround(m->params[PushCore::SWING_PARAM].getValue() * 100.f)) : 0;
		const float sx = CG::kScreenX + 10.f, l1 = CG::kTrY0 + 17.f, l2 = CG::kTrY0 + 36.f;
		char b[48];
		std::snprintf(b, sizeof(b), "%.1f", bpm);
		text(vg, sx, l1, b, kFontBig, ink(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		text(vg, sx + width(vg, b, kFontBig) + 4.f, l1 + 2.f, "BPM", kFontSection, dim(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kSectionSpacing);
		text(vg, CG::kScreenX + CG::kScreenW - 10.f, l1 + 1.f, run ? "PLAYING" : "STOPPED", kFontSection, run ? green : dim(),
		     NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, kSectionSpacing);
		std::snprintf(b, sizeof(b), "%s %s  \xC2\xB7  swing %d %%", theory::noteName(root), mname, swing);
		textCut(vg, sx, l2, b, kFontScreen, dim(), CG::kScreenW - 20.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, true);
		// PLAY: a triangle, green when the rack plays. CLICK: four beats, the first larger.
		key(vg, CG::kPlayX, CG::kKeyY, CG::kKeyW, CG::kKeyH, run, green);
		{
			const float px = CG::kPlayX + CG::kKeyW / 2.f, py = CG::kKeyY + CG::kKeyH / 2.f;
			nvgBeginPath(vg);
			nvgMoveTo(vg, px - 4.f, py - 5.5f);
			nvgLineTo(vg, px + 6.f, py);
			nvgLineTo(vg, px - 4.f, py + 5.5f);
			nvgClosePath(vg);
			nvgFillColor(vg, run ? rgb(0x15100B) : ink());
			nvgFill(vg);
		}
		key(vg, CG::kClickX, CG::kKeyY, CG::kKeyW, CG::kKeyH, metro, res);
		for (int k = 0; k < 4; k++)
			disc(vg, CG::kClickX + 9.5f + k * 6.5f, CG::kKeyY + CG::kKeyH / 2.f, k == 0 ? 2.4f : 1.6f, metro ? rgb(0x15100B) : ink());
	}
};

#ifdef PUSHRACK_APP
/// (app) A channel pasted, or flat again: one entry of Ctrl + Z.
struct ChannelAction : history::ModuleAction {
	PushCore::ChannelSet was, now;
	void put(const PushCore::ChannelSet& s) const {
		if (auto* m = dynamic_cast<PushCore*>(APP->engine->getModule(moduleId)))
			m->channelPut(s);
	}
	void undo() override { put(was); }
	void redo() override { put(now); }
};
/// (app) A setting of its page the Push keeps no Undo of (MUTE QUANT, the rack LFO, a follower...).
struct PushCoreWidget : ModuleWidget, appcore::Does {
	PushCore::ChannelSet copied_;
	// --- its page (res/pages/pushcore.js): the settings by the name they have there, in the order the state gives them
	struct PageId {
		const char* id;
		int what, k;
	};
	/// Those of a channel.
	static const std::vector<PageId>& pageStrip() {
		using C = PushCore;
		static const std::vector<PageId> t = {
			{"Level", clairiere::P_LEVEL, 0}, {"Pan", clairiere::P_PAN, 0}, {"Width", clairiere::P_WIDTH, 0},
			{"SendA", C::PS_SEND, 0}, {"SendB", C::PS_SEND, 1}, {"SendC", C::PS_SEND, 2}, {"SendD", C::PS_SEND, 3},
			{"PreA", C::PS_PRE, 0}, {"PreB", C::PS_PRE, 1}, {"PreC", C::PS_PRE, 2}, {"PreD", C::PS_PRE, 3},
			{"ShutA", C::PS_SHUT, 0}, {"ShutB", C::PS_SHUT, 1}, {"ShutC", C::PS_SHUT, 2}, {"ShutD", C::PS_SHUT, 3},
			{"Low", clairiere::P_EQLO, 0}, {"Mid", clairiere::P_EQMID, 0}, {"High", clairiere::P_EQHI, 0},
			{"KLow", C::PS_KILL, 0}, {"KMid", C::PS_KILL, 1}, {"KHigh", C::PS_KILL, 2},
			{"Filter", clairiere::P_FILTER, 0}, {"Drive", clairiere::P_DRIVE, 0}, {"Comp", clairiere::P_COMP, 0}, {"Cue", C::PS_CUE, 0},
			{"Ratio", clairiere::P_COMPD, 0}, {"Thresh", clairiere::P_COMPD, 1}, {"CAttack", clairiere::P_COMPD, 2}, {"CRel", clairiere::P_COMPD, 3},
			{"Knee", clairiere::P_COMPD, 4}, {"ScHp", clairiere::P_COMPD, 5}, {"Makeup", clairiere::P_COMPD, 6}, {"CMix", clairiere::P_COMPD, 7},
			{"Source", clairiere::P_DUCKD, 0}, {"Depth", clairiere::P_DUCKD, 1}, {"DAttack", clairiere::P_DUCKD, 2}, {"DHold", clairiere::P_DUCKD, 3},
			{"DRel", clairiere::P_DUCKD, 4}, {"DCurve", clairiere::P_DUCKD, 5}, {"DBand", clairiere::P_DUCKD, 6}, {"DShape", clairiere::P_DUCKD, 7},
			{"GThresh", clairiere::P_GATE, 0}, {"GAttack", clairiere::P_GATE, 1}, {"GHold", clairiere::P_GATE, 2}, {"GRel", clairiere::P_GATE, 3}, {"GRange", clairiere::P_GATE, 4},
			{"Groove", C::PS_GROOVE, 0}, {"GSwing", C::PS_GROOVE, 1}, {"Nudge", C::PS_GROOVE, 2}, {"Group", C::PS_GROUP, 0},
			{"InMix1", C::PS_INSERT, 8}, {"InMix2", C::PS_INSERT, 24},
		};
		return t;
	}
	/// Those of the whole console.
	static const std::vector<PageId>& pageWhole() {
		using C = PushCore;
		static const std::vector<PageId> t = {
			{"RetA", C::PS_RET, 0}, {"RetB", C::PS_RET, 1}, {"RetC", C::PS_RET, 2}, {"RetD", C::PS_RET, 3},
			{"DuckA", C::PS_RETDUCK, 0}, {"DuckB", C::PS_RETDUCK, 1}, {"DuckC", C::PS_RETDUCK, 2}, {"DuckD", C::PS_RETDUCK, 3},
			{"Master", C::PS_MASTER, 0}, {"Glue", clairiere::P_MASTER, 0}, {"MThresh", clairiere::P_MASTER, 1}, {"MRatio", clairiere::P_MASTER, 2},
			{"MAttack", clairiere::P_MASTER, 3}, {"MRel", clairiere::P_MASTER, 4}, {"MScHp", clairiere::P_MASTER, 5}, {"Sat", clairiere::P_MASTER, 6}, {"Color", clairiere::P_MASTER, 7},
			{"CueLvl", clairiere::P_CUE, 0}, {"CueMix", clairiere::P_CUE, 1}, {"CueMetro", clairiere::P_CUE, 2},
			{"ScKey", clairiere::P_SCBUS, 0}, {"Ghost", clairiere::P_SCBUS, 1}, {"ScLen", clairiere::P_SCBUS, 2}, {"ScVel", clairiere::P_SCBUS, 3}, {"ScAmt", clairiere::P_SCBUS, 7},
			{"Ceiling", clairiere::P_MASTER2, 0}, {"CeilRel", clairiere::P_MASTER2, 1}, {"CutA", clairiere::P_MASTER2, 2}, {"ElSends", clairiere::P_MASTER2, 3}, {"CutB", clairiere::P_MASTER2, 4},
			{"XFreq", clairiere::P_XONE, 0}, {"XReso", clairiere::P_XONE, 1}, {"XType", clairiere::P_XONE, 2}, {"XLfo", clairiere::P_XONE, 3}, {"XRate", clairiere::P_XONE, 4},
			{"VcaA", C::PS_VCA, 0}, {"VcaB", C::PS_VCA, 1}, {"VcaC", C::PS_VCA, 2}, {"GrpSel", C::PS_GRP_SHOWN, 0}, {"GrpComp", C::PS_GRP_COMP, 0},
			{"GrpAMix", C::PS_GRP_INSERT, 8}, {"GrpBMix", C::PS_GRP_INSERT, 24},
			{"MuteQ", C::PS_QUANT, 0}, {"MuteFade", C::PS_FADE, 0}, {"Glide", C::PS_GLIDE, 0}, {"Order", C::PS_ORDER, 0}, {"Reach", C::PS_REACH, 0},
			{"FineSw", C::PS_FINE, 0}, {"Analog", C::PS_ANALOG, 0}, {"Sync", C::PS_SYNC, 0}, {"Tuning", C::PS_TUNING, 0}, {"Human", C::PS_HUMAN, 0},
			{"LfoRate", C::PS_LFO, 0}, {"LfoWave", C::PS_LFO, 1}, {"LfoSync", C::PS_LFO, 2}, {"Foll", C::PS_AMP_SHOWN, 0},
			{"FFrom", C::PS_AMP, 1}, {"FAtt", C::PS_AMP, 2}, {"FRel", C::PS_AMP, 3}, {"FGain", C::PS_AMP, 4}, {"FThr", C::PS_AMP, 5}, {"FBand", C::PS_AMP, 6}, {"FCurve", C::PS_AMP, 7},
			{"Bpm", C::PS_PARAM, 0}, {"Swing", C::PS_PARAM, 1}, {"Metro", C::PS_PARAM, 2}, {"Root", C::PS_PARAM, 3}, {"Mood", C::PS_PARAM, 4},
		};
		return t;
	}
	/// What the page knows of an insert: for each slot, its settings: [place, its positions, or what it says].
	static std::string pageInsert(const core::InsertState& s) {
		std::string o = "[";
		for (int slot = 0; slot < 2; slot++) {
			const int fx = slot ? s.fx2 : s.fx;
			o += slot ? ",[" : "[";
			const int count = fx > core::IFX_NONE && fx < core::IFX_COUNT ? core::insertSpec(fx).count : 0;
			for (int k = 0; k < count; k++) {
				const core::InsertParam& p = core::insertSpec(fx).p[k];
				const float v = s.p[fx][k];
				char t[24] = "";
				if (p.steps && p.labels) {
					o += string::f("%s[%d,[", k ? "," : "", static_cast<int>(std::lround(v)));
					for (int i = 0; i < p.steps; i++)
						o += (i ? "," : "") + appcore::quoted(p.labels[i]);
					o += "]]";
					continue;
				}
				core::insertValueText(fx, k, v, t, sizeof(t));
				o += string::f("%s[%d,%s]", k ? "," : "", p.steps ? static_cast<int>(std::lround(v)) : PushCore::pageOf(v), appcore::quoted(t).c_str());
			}
			o += "]";
		}
		return o + "]";
	}
	static const char* insertWord(int fx) { return fx > core::IFX_NONE && fx < core::IFX_COUNT ? core::insertSpec(fx).name : ""; }
	/// All the page draws; `ch`: the channel it has open.
	std::string pageState(PushCore* m, int ch) {
		static clairiere::Mix mix;  // (large: not on the stack; the UI thread alone calls)
		if (!m->pageMixTo(mix)) return {};
		std::string o = string::f("{\"ch\":%d,\"m\":[", ch);
		bool first = true;
		core::Registry::get().forEach([&](Instrument* inst) {
			if (!inst->audioLink.used())
				return;
			const appcore::Channel at = appcore::channelOf(m, inst);
			const bool quiet = at.mute >= 0 && m->params[at.mute].value > 0.5f;  // alone on its channel: the mute of the channel
			o += string::f("%s[%s,\"%lld\",%d,%d,%d]", first ? "" : ",", appcore::quoted(inst->pushName()).c_str(), static_cast<long long>(inst->id), at.index, quiet,
			               at.index >= 0 && appcore::frontOf(at.index) == inst);
			first = false;
		});
		const auto names = [&o](const std::vector<PageId>& t) {
			for (size_t i = 0; i < t.size(); i++)
				o += (i ? ",\"" : "\"") + std::string(t[i].id) + "\"";
		};
		o += "],\"ids\":[";
		names(pageStrip());
		o += "],\"all\":[";
		names(pageWhole());
		o += "],\"c\":[";
		for (int c = 0; c < kChannels; c++) {
			o += c ? ",[[" : "[[";
			for (size_t i = 0; i < pageStrip().size(); i++)
				o += string::f(i ? ",%d" : "%d", m->pageNow(mix, pageStrip()[i].what, c, pageStrip()[i].k));
			// muted, solo, those that wait, somebody is there, its name on the Push, its two effects
			const bool there = !appcore::channelFree(m, c) || appcore::audioFed(m, c);
			o += string::f("],%d,%d,%d,%d,%d,%s,%s,%s]", mix.mute[c], mix.solo[c], m->pendingMix_.waiting(c, false), m->pendingMix_.waiting(c, true), there, appcore::quoted(m->chName(c)).c_str(),
			               appcore::quoted(insertWord(mix.ins[c].fx)).c_str(), appcore::quoted(insertWord(mix.ins[c].fx2)).c_str());
		}
		o += "],\"g\":[";
		for (size_t i = 0; i < pageWhole().size(); i++)
			o += string::f(i ? ",%d" : "%d", m->pageNow(mix, pageWhole()[i].what, 0, pageWhole()[i].k));
		const core::InsertState& grp = m->group_.g[math::clamp(m->grpShown_, 0, core::group::kGroups - 1)].ins->s;
		o += "],\"gi\":[" + appcore::quoted(insertWord(grp.fx)) + "," + appcore::quoted(insertWord(grp.fx2)) + "],\"in\":" + pageInsert(mix.ins[ch]) + ",\"b\":[";
		core::corefx::Fx fx;
		for (int b = 0; b < kBuses; b++) {
			fx.bus[b] = mix.bus.ref(b);
			o += string::f("%s[%s", b ? "," : "", appcore::quoted(core::sfx::kBusTypeList[core::sfx::clampBusType(m->busTypeShown_[b].load(std::memory_order_relaxed))].name).c_str());
			for (int k = 1; k <= core::sfx::kEngineKnobs; k++) {
				const int t = core::corefx::busPageTarget(fx, b, k), steps = t < 0 ? 0 : core::corefx::slotOf(fx, t).steps;
				const float at = t < 0 ? 0.f : core::corefx::read(fx, t);
				o += t < 0 ? std::string(",-1") : string::f(",%d", steps > 1 ? static_cast<int>(std::lround(at * (steps - 1))) : PushCore::pageOf(at));
			}
			o += "]";
		}
		o += "],\"mac\":[";
		for (int k = 0; k < appcore::kMacros; k++) {
			const appcore::Macro a = appcore::macro(m, k);
			o += string::f("%s[%s,%d]", k ? "," : "", appcore::quoted(a.name.c_str()).c_str(), PushCore::pageOf(a.value));
		}
		o += "],\"tune\":[";
		for (int i = 0; i < core::tuning::total(); i++)
			o += (i ? "," : "") + appcore::quoted(core::tuning::nameOf(i));
		o += "],\"from\":[";
		for (int f = 0; f < core::kAmpFroms; f++) {
			char t[24] = "";
			m->coreMod_->in.src.ampFromName(f, t, sizeof(t));
			o += (f ? "," : "") + appcore::quoted(t);
		}
		return o + "]}";
	}
	/// What moves with the sound: the level after each fader (0..100 along a meter), what COMP and DUCK take (tenths of dB), the master.
	std::string pageMeters(PushCore* m) const {
		const auto at = [](float volts) {
			return static_cast<int>(100.f * math::clamp((20.f * std::log10(std::max(volts, 1e-5f) * 0.1f) + 48.f) / 54.f, 0.f, 1.f) + 0.5f);
		};
		std::string o = "[[", taken;
		for (int c = 0; c < kChannels; c++) {
			const appcore::StripLook l = appcore::stripLook(m, c);
			o += string::f(c ? ",%d" : "%d", at(l.peak));
			taken += string::f(c ? ",%d" : "%d", static_cast<int>(std::lround(10.f * l.taken)));
		}
		const auto left = appcore::mainPeak();
		return o + "],[" + taken + string::f("],%d,%d]", left ? at(left(false)) : 0, left ? at(left(true)) : 0);
	}
	/// The hands on its page. `n`: a value (PushCore::PageSet), or a channel; `word`: the channel and the name of the setting.
	bool pageHand(PushCore* m, const char* verb, const char* word, int n, bool& done, std::string& said) {
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		int c = 0, from = 0;
		if (std::sscanf(word, "%d %n", &c, &from) < 1)
			c = 0, from = 0;
		const char* what = word + from;
		done = true;
		if (is("state"))
			return said = pageState(m, math::clamp(n, 0, kChannels - 1)), true;
		if (is("curves"))
			return said = pageMeters(m), true;
		if (is("mutech") || is("soloch"))
			return done = c >= 0 && c < kChannels && m->pageAsks_.push({is("soloch") ? PushCore::PS_SOLO : PushCore::PS_MUTE, c, 0, n}), true;
		if (is("bustype") || is("effect") || is("groupfx")) {  // by its name; "" = none
			if (is("bustype")) {
				for (int t = 0; n >= 0 && n < kBuses && t < core::sfx::kBusTypes; t++)
					if (!std::strcmp(core::sfx::kBusTypeList[t].name, what))
						return done = m->pageAsks_.push({PushCore::PS_BUS_TYPE, n, 0, t, appcore::pageMixGesture}), true;
				return done = false, true;
			}
			int fx = core::IFX_NONE;
			for (int i = core::IFX_NONE + 1; i < core::IFX_COUNT; i++)
				if (!std::strcmp(insertWord(i), what))
					fx = i;
			return done = c >= 0 && c < kChannels && m->pageAsks_.push({is("effect") ? PushCore::PS_INSERT : PushCore::PS_GRP_INSERT, c, (n ? 16 : 0) + 9, fx, appcore::pageMixGesture}), true;
		}
		if (is("set")) {
			if (c < 0 || c >= kChannels)
				return done = false, true;
			int slot = 0, k = 0;
			if (what[0] >= 'A' && what[0] <= 'D' && what[1] >= '1' && what[1] <= '7' && !what[2])
				return done = m->pageAsks_.push({PushCore::PS_BUS, what[0] - 'A', what[1] - '0', n, appcore::pageMixGesture}), true;
			if (std::sscanf(what, "In%dP%d", &slot, &k) == 2)
				return done = (slot == 1 || slot == 2) && k >= 1 && k <= 8 && m->pageAsks_.push({PushCore::PS_INSERT, c, (slot - 1) * 16 + k - 1, n, appcore::pageMixGesture}), true;
			if (std::sscanf(what, "Mac%d", &k) == 1)
				return done = k >= 1 && k <= appcore::kMacros && (appcore::macroValue(m, k - 1, PushCore::pageAt(n)), true), true;
			for (const std::vector<PageId>* t : {&pageStrip(), &pageWhole()})
				for (const PageId& p : *t) {
					if (std::strcmp(p.id, what))
						continue;
					if (p.what == PushCore::PS_CUE && c >= core::kCueChannels)
						return said = "The headphones hear channels 1 to 8", done = false, true;
					const PushCore::PageAsk q{p.what, p.what == PushCore::PS_AMP ? m->coreAmpPage_.ampShown : t == &pageStrip() ? c : 0, p.k, n, appcore::pageMixGesture};
					if (p.what == PushCore::PS_PARAM) {
						const float at = PushCore::pageAt(n);
						appcore::turnMix(m, PushCore::pageParam(p.k), p.k == 0 ? std::round((20.f + 280.f * at) * 10.f) / 10.f : p.k == 1 ? at : static_cast<float>(n), q.gesture);
					}
					else
						done = m->pageAsks_.push(q);
					return true;
				}
			return done = false, true;
		}
		if (is("put") || is("quiet") || is("openit")) {  // the machine `word`, by its number
			Instrument* who = nullptr;
			const long long id = std::atoll(word);
			core::Registry::get().forEach([&](Instrument* inst) {
				if (static_cast<long long>(inst->id) == id)
					who = inst;
			});
			if (!who)
				return done = false, true;
			if (is("put"))
				return done = appcore::putMachine() && (appcore::putMachine()(who->id, n), true), true;
			if (is("openit"))
				return done = appcore::openMachine() && (appcore::openMachine()(who->id), true), true;
			const appcore::Channel at = appcore::channelOf(m, who);
			if (at.mute < 0)
				return done = false, true;
			const auto gesture = appcore::nextMixGesture();
			appcore::turnMix(m, at.mute, n ? 1.f : 0.f, gesture);
			if (!n && at.whole != at.mute && m->params[at.whole].getValue() > 0.5f)
				appcore::turnMix(m, at.whole, 0.f, gesture);
			return true;
		}
		return false;
	}
	bool changeChannel(PushCore* m, const PushCore::ChannelSet& now, const char* name) {
		auto* a = new ChannelAction;
		a->moduleId = m->id;
		a->name = name;
		if (!m->channelRead(now.ch, a->was)) {
			delete a;
			return false;
		}
		a->now = now;
		a->put(now);
		APP->history->push(a);
		return true;
	}
	/// Params of Core back to 0, one entry of Ctrl + Z. How many were not.
	int letGo(PushCore* m, const std::vector<int>& ids, const char* name) {
		auto* all = new history::ComplexAction;
		all->name = name;
		int n = 0;
		for (int id : ids) {
			const float v = m->params[id].getValue();
			if (v < 0.5f)
				continue;
			auto* p = new history::ParamChange;
			p->moduleId = m->id;
			p->paramId = id;
			p->oldValue = v;
			p->newValue = 0.f;
			all->push(p);
			APP->engine->setParamValue(m, id, 0.f);
			n++;
		}
		if (n)
			APP->history->push(all);
		else
			delete all;
		return n;
	}
	/// The buttons of its page; `n` = the channel it shows.
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		PushCore* m = dynamic_cast<PushCore*>(module);
		if (!m)
			return false;
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		bool done = false;
		if (pageHand(m, verb, word, n, done, said))
			return done;
		const int ch = math::clamp(n, 0, kChannels - 1);
		if (is("macroname")) {  // `word` = the macro, 1 to 8
			const int k = math::clamp(std::atoi(word) - 1, 0, appcore::kMacros - 1);
			const appcore::Macro now = appcore::macro(m, k);
			appcore::typeWord(string::f("The name of macro %d", k + 1), now.named ? now.name : "", core::kMacroNameLen, true, [m, k](const std::string& t) {
				appcore::macroName(m, k, t);
				return std::string();
			});
			return true;
		}
		if (is("copychannel")) {
			if (!m->channelRead(ch, copied_)) return said = "Mixer busy, try again", false;
			return said = string::f("Channel %d copied", ch + 1), true;
		}
		if (is("pastechannel")) {
			if (copied_.ch < 0)
				return said = "Nothing copied yet", false;
			PushCore::ChannelSet now = copied_;
			now.ch = ch;
			if (!changeChannel(m, now, "paste a channel")) return said = "Mixer busy, try again", false;
			return said = string::f("Pasted on channel %d", ch + 1), true;
		}
		if (is("flat")) {  // as it comes in: no tone, no compressor, no duck, no gate, in the middle; its sends and its insert stay
			PushCore::ChannelSet now;
			if (!m->channelRead(ch, now)) return said = "Mixer busy, try again", false;
			clairiere::Settings fresh;
			for (int b = 0; b < clairiere::kBands; b++)
				now.strip.eq[b] = fresh.eq[b], now.strip.kill[b] = fresh.kill[b];
			now.strip.filter = fresh.filter, now.strip.drive = fresh.drive, now.strip.width = fresh.width;
			now.strip.comp = fresh.comp, now.strip.cRatio = fresh.cRatio, now.strip.cMakeup = fresh.cMakeup;
			now.strip.duck = fresh.duck, now.strip.gThresh = fresh.gThresh;
			now.pan = 0.f;
			if (!changeChannel(m, now, "a channel flat again")) return said = "Mixer busy, try again", false;
			return said = "Flat", true;
		}
		if (is("nosolo") || is("nomute")) {
			std::vector<int> ids;
			for (int c = 0; c < kChannels; c++) {
				ids.push_back(is("nosolo") ? PushCore::soloP(c) : PushCore::muteP(c));
				for (int k = 0; is("nomute") && k < chorder::kShare; k++)
					ids.push_back(PushCore::cutP(c, k));
			}
			const int k = letGo(m, ids, is("nosolo") ? "let go of the solos" : "let go of the mutes");
			return said = k ? "Let go" : is("nosolo") ? "No solo" : "Nothing is muted", true;
		}
		return false;
	}
#else
struct PushCoreWidget : ModuleWidget {
#endif
	// (2026-11-20, CERNES phase 2) Core's panel (core/cernes/CoreGeom.hpp):
	//   left    the jacks of channels 1-8: IN L / R, DIRECT L / R, a line each
	//   centre  the console: the transport (screen, PLAY, CLICK, TEMPO, SWING,
	//           MASTER) and the 16 channels, two rows of 8 strips of one size
	//           (number, name, pan, fader + VU, M S); the key PADS shows the
	//           Push played with the mouse in its place
	//   right   the device's state and PADS, MAIN, CUE, CLOCK, QUANT, ROOT /
	//           MOOD, and the four buses (SEND L / R, RETURN L / R, LEVEL a line)
	VirtualPush* vpush = nullptr;
	float uiTimer_ = 1.f;
	// (fusion 6) The faders and VU meters of the mixer (MixLayer): 1-8, 9-16.
	panelmix::Layer<kInChannels> mixLayer_[2];
	widget::FramebufferWidget* mixFb_ = nullptr;
	uint32_t channelSig_ = 0;
	int channelStill_ = 0;
	// (CERNES) The centre: the console (false) or the Push (true, key PADS).
	bool padsView_ = false;
	std::vector<widget::Widget*> consoleWidgets_, padsWidgets_;

	/// A number that changes when the channel assignment may have to change:
	/// cheap enough for every frame (no allocation, a few atomic loads).
	static uint32_t channelSignature(PushCore* m) {
		const core::Registry& reg = core::Registry::get();
		uint32_t h = reg.generation.load(std::memory_order_relaxed);
		reg.forEach([&](Instrument* inst) {
			uint32_t v = (inst->audioLink.used() ? 1u : 0u) | (inst->audioLink.patched.load(std::memory_order_relaxed) ? 2u : 0u)
			           | (static_cast<uint32_t>(inst->slot.load(std::memory_order_relaxed) + 1) << 2);
			h = h * 31u + v;
		});
		for (int i = 0; i < kInChannels; i++)
			h = h * 31u + (m->inputs[PushCore::IN_L_INPUT + i].isConnected() ? 1u : 0u)
			            + (m->inputs[PushCore::IN_R_INPUT + i].isConnected() ? 2u : 0u);
		h = h * 31u + static_cast<uint32_t>(m->chOrder_.load(std::memory_order_relaxed));  // (REANALYSE4 console)
		h = h * 31u + m->chOwnGen_.load(std::memory_order_relaxed);  // (corrjeu)
		return h * 31u + (m->isPrimary() ? 1u : 0u);
	}

	bool roomMade_ = false;  // (CERNES) look::makeRoom, once: 48 -> 62 HP
	static const look::Chrome& chrome() {
		static const look::Chrome c = look::chromeOf(cernes::identity(cernes::kIdCore));
		return c;
	}

	/// (CERNES) The centre shows the console or the Push (the key PADS).
	void setView(bool pads) {
		padsView_ = pads;
		for (widget::Widget* w : consoleWidgets_)
			w->visible = !pads;
		for (widget::Widget* w : padsWidgets_)
			w->visible = pads;
	}

	PushCoreWidget(PushCore* module) {
		// (2026-11-20, CERNES phase 2) Core in the CERNES look, its console in
		// the middle, core/cernes/CoreGeom.hpp. 48 -> 62 HP; the ids of every
		// param and jack are those of before.
		namespace CG = cernes::coreGeom;
		setModule(module);
		box.size = Vec(CG::kW, RACK_GRID_HEIGHT);
		look::Scope scope(chrome());
		const cernes::Identity& id = cernes::identity(cernes::kIdCore);
		const NVGcolor res = cernes::rgb(id.resin);

		// What does not move, once: the wood, the band, the titles, the labels.
		look::addPlate(this, [](NVGcontext* vg) {
			using namespace cernes;
			const Identity& id = identity(kIdCore);
			plate(vg, CG::kW, kPanelH, id);
			// The band: CORE and its motif over the jacks and the console, the
			// device's state over the bay.
			rrect(vg, 0.f, 0.f, CG::kW, kHeaderH, 0.f, nvgRGBA(0, 0, 0, 60));
			hline(vg, 0.f, CG::kW, kHeaderH - 0.5f, alpha(rgb(id.resin), 0.55f));
			vline(vg, CG::kRightX + 0.5f, 6.f, kHeaderH - 6.f, alpha(rgb(id.resin), 0.18f));
			nvgSave(vg);
			nvgIntersectScissor(vg, 120.f, 0.f, CG::kRightX - 150.f, kHeaderH);
			coreMotif(vg, id, 120.f, CG::kRightX - 30.f, kHeaderH);
			nvgRestore(vg);
			brandDisc(vg, kMargin + 11.f, kHeaderH / 2.f, 10.f, id);
			text(vg, kMargin + 30.f, kHeaderH / 2.f + 1.f, id.name, kFontTitle, ink(), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, kTitleSpacing);

			// The jacks of 1-8.
			sectionCentered(vg, CG::kInLX - 19.f, CG::kInRX + 19.f, CG::kGroupY, "IN");
			sectionCentered(vg, CG::kDirLX - 19.f, CG::kDirRX + 19.f, CG::kGroupY, "DIRECT");
			const float cols[4] = {CG::kInLX, CG::kInRX, CG::kDirLX, CG::kDirRX};
			for (int c = 0; c < 4; c++)
				text(vg, cols[c], CG::kSideY, c % 2 == 0 ? "L" : "R", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			for (int i = 0; i < kInChannels; i += 2)  // every other line a little lighter: the eye follows a channel
				zone(vg, kMargin - 6.f, CG::rowY(i) - CG::kRowPitch / 2.f, CG::kLeftW - 2.f * kMargin + 12.f, CG::kRowPitch, 4.f, 0.03f);

			// The bay: titles and labels.
			struct Lbl {
				int line, col;
				const char* s;
			};
			const Lbl lbl[] = {
				{0, 0, "L"}, {0, 1, "R"}, {0, 3, "L"}, {0, 4, "R"},
				{1, 0, "IN"}, {1, 1, "1/16"}, {1, 2, "RESET"}, {1, 3, "RUN"}, {1, 4, "CLICK"},
				{2, 0, "IN"}, {2, 1, "V/OCT"}, {2, 2, "SCALE"},
			};
			for (const Lbl& l : lbl)
				text(vg, CG::bayX(l.col), CG::lineLabelY(l.line), l.s, kFontLabel, l.col == 0 && l.line > 0 ? ink() : dim(),
				     NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			const float p = CG::kBayPitch / 2.f - 3.f;
			sectionCentered(vg, CG::bayX(0) - p, CG::bayX(1) + p, CG::lineTitleY(0), "MAIN");
			sectionCentered(vg, CG::bayX(3) - p, CG::bayX(4) + p, CG::lineTitleY(0), "CUE");
			sectionCentered(vg, CG::bayX(0) - p, CG::bayX(4) + p, CG::lineTitleY(1), "CLOCK");
			sectionCentered(vg, CG::bayX(0) - p, CG::bayX(2) + p, CG::lineTitleY(2), "QUANT");
			sectionCentered(vg, CG::bayX(3) - p, CG::bayX(4) + p, CG::lineTitleY(2), "ROOT \xC2\xB7 MOOD");
			// The buses.
			const float q = CG::kBusPitch / 2.f - 3.f;
			sectionCentered(vg, CG::busX(0) - q, CG::busX(1) + q, CG::kBusTitleY, "SEND");
			sectionCentered(vg, CG::busX(2) - q, CG::busX(3) + q, CG::kBusTitleY, "RETURN");
			sectionCentered(vg, CG::busX(4) - q, CG::busX(4) + q, CG::kBusTitleY, "LEVEL");
			for (int b = 0; b < CG::kBuses; b++) {
				if (b % 2 == 0)
					zone(vg, CG::kBayX0 - 6.f, CG::busY(b) - CG::kBusRowPitch / 2.f, CG::kBayX1 - CG::kBayX0 + 12.f, CG::kBusRowPitch, 4.f, 0.03f);
				char letter[2] = {static_cast<char>('A' + b), 0};
				text(vg, CG::kBusLetterX, CG::busY(b), letter, kFontBig, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			}
			text(vg, CG::busX(0), CG::busY(CG::kBuses - 1) + 20.f, "L", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, CG::busX(1), CG::busY(CG::kBuses - 1) + 20.f, "R", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, CG::busX(2), CG::busY(CG::kBuses - 1) + 20.f, "L", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, CG::busX(3), CG::busY(CG::kBuses - 1) + 20.f, "R", kFontSection, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		});
		// The console's fixed part, once: the screen's well, the words under the
		// keys and knobs, the strips (every other one a little lighter).
		consoleWidgets_.push_back(look::addPlate(this, [](NVGcontext* vg) {
			using namespace cernes;
			nvgTranslate(vg, -CG::kConX0, 0.f);
			well(vg, CG::kScreenX, CG::kTrY0, CG::kScreenW, CG::kTrH);
			const float ly = CG::kTrLabelY;
			text(vg, CG::kPlayX + CG::kKeyW / 2.f, ly, "PLAY", kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, CG::kClickX + CG::kKeyW / 2.f, ly, "CLICK", kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, CG::kTempoX, ly, "TEMPO", kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, CG::kSwingX, ly, "SWING", kFontLabel, dim(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			text(vg, CG::kMasterX, ly, "MASTER", kFontLabel, ink(), NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			for (int i = 0; i < kChannels; i++)
				if ((i + i / 8) % 2 == 0)
					zone(vg, CG::stripX(i) + 2.f, CG::stripY(i) + 1.f, CG::kStripW - 4.f, CG::kStripH - 2.f, 4.f, 0.035f);
		}, Vec(CG::kConX0, 0.f), Vec(CG::kDeviceW, cernes::kPanelH)));
		auto* strips = new CoreStrips;
		strips->m = module;
		strips->pads = &padsView_;
		strips->box.size = box.size;
		addChild(strips);

		vpush = new VirtualPush;
		vpush->box.pos = Vec(CG::kLeftW, 0.f);
		vpush->host = module;
		vpush->wordmark = false;  // no maker's name on a CERNES panel
		addChild(vpush);
		padsWidgets_.push_back(vpush);

		// The jacks of 1-8, their IN L / R and DIRECT L / R on their line.
		for (int i = 0; i < kInChannels; i++) {
			float y = CG::rowY(i);
			look::addJack(this, Vec(CG::kInLX, y), PushCore::IN_L_INPUT + i, false);
			look::addJack(this, Vec(CG::kInRX, y), PushCore::IN_R_INPUT + i, false);
			look::addJack(this, Vec(CG::kDirLX, y), PushCore::DIRECT_L_OUTPUT + i, true, res);
			look::addJack(this, Vec(CG::kDirRX, y), PushCore::DIRECT_R_OUTPUT + i, true, res);
		}
		// (fusion 6) Faders and VU meters: the layer in its framebuffer, the
		// faders over it (ids unchanged: levelP(i), Core's own params).
		{  // (perf GPU) what never moves, under it, painted once
			auto* fixedFb = new widget::FramebufferWidget;
			fixedFb->box = Rect(Vec(CG::kConX0, 0.f), Vec(CG::kDeviceW, cernes::kPanelH));
			auto* fixed = new MixLayer;
			fixed->part = MixLayer::PART_FIXED;
			fixed->box.size = fixedFb->box.size;
			fixedFb->addChild(fixed);
			addChild(fixedFb);
			consoleWidgets_.push_back(fixedFb);
		}
		mixFb_ = new widget::FramebufferWidget;
		mixFb_->box = Rect(Vec(CG::kConX0, 0.f), Vec(CG::kDeviceW, cernes::kPanelH));
		auto* layer = new MixLayer;
		layer->part = MixLayer::PART_MOVING;
		layer->box.size = mixFb_->box.size;
		if (module) {
			layer->layer[0] = &mixLayer_[0];
			layer->layer[1] = &mixLayer_[1];
		}
		mixFb_->addChild(layer);
		addChild(mixFb_);
		consoleWidgets_.push_back(mixFb_);
		// The strips: pan, fader, M S (ids unchanged: panP, levelP, muteP, soloP).
		for (int i = 0; i < kChannels; i++) {
			const float cx = CG::stripCx(i), y = CG::stripY(i);
			consoleWidgets_.push_back(look::addKnob(this, Vec(cx, y + CG::kPanDy), PushCore::panP(i), cernes::kKnobTrim, res, true));
			auto* f = createParam<MixFader>(Vec(cx - 15.f, y + CG::kFaderDy0 - 5.f), module, PushCore::levelP(i));
			f->box.size = Vec(30.f, CG::kFaderLen + 10.f);
			f->setTrack(CG::kFaderLen);
			addParam(f);
			consoleWidgets_.push_back(f);
			auto* mk = createParam<MsKey>(Vec(CG::msX(i), CG::msY(i)), module, PushCore::muteP(i));
			mk->box.size = Vec(CG::kMsW, CG::kMsH);
			addParam(mk);
			consoleWidgets_.push_back(mk);
			auto* sk = createParam<MsKey>(Vec(CG::msX(i) + CG::kMsW + CG::kMsGap, CG::msY(i)), module, PushCore::soloP(i));
			sk->box.size = Vec(CG::kMsW, CG::kMsH);
			addParam(sk);
			consoleWidgets_.push_back(sk);
		}
		// The transport: PLAY, CLICK (latched keys), TEMPO, SWING, MASTER.
		auto keyParam = [&](float x, int pid) {
			auto* k = createParam<MsKey>(Vec(x, CG::kKeyY), module, pid);
			k->box.size = Vec(CG::kKeyW, CG::kKeyH);
			addParam(k);
			consoleWidgets_.push_back(k);
		};
		keyParam(CG::kPlayX, PushCore::RUN_PARAM);
		keyParam(CG::kClickX, PushCore::METRO_PARAM);
		consoleWidgets_.push_back(look::addKnob(this, Vec(CG::kTempoX, CG::kTrKnobY), PushCore::BPM_PARAM, cernes::kKnobMid, res));
		consoleWidgets_.push_back(look::addKnob(this, Vec(CG::kSwingX, CG::kTrKnobY), PushCore::SWING_PARAM, cernes::kKnobMid, res));
		consoleWidgets_.push_back(look::addKnob(this, Vec(CG::kMasterX, CG::kTrKnobY), PushCore::MASTER_PARAM, cernes::kKnobBig, res));

		// The bay.
		auto out = [&](int line, int col, int pid) { look::addJack(this, Vec(CG::bayX(col), CG::lineJackY(line)), pid, true, res); };
		out(0, 0, PushCore::MAIN_L_OUTPUT);
		out(0, 1, PushCore::MAIN_R_OUTPUT);
		out(0, 3, PushCore::CUE_L_OUTPUT);
		out(0, 4, PushCore::CUE_R_OUTPUT);
		look::addJack(this, Vec(CG::bayX(0), CG::lineJackY(1)), PushCore::CLOCK_INPUT, false);
		out(1, 1, PushCore::CLOCK_OUTPUT);
		out(1, 2, PushCore::RESET_OUTPUT);
		out(1, 3, PushCore::RUN_OUTPUT);
		out(1, 4, PushCore::CLICK_OUTPUT);
		look::addJack(this, Vec(CG::bayX(0), CG::lineJackY(2)), PushCore::QUANT_INPUT, false);
		out(2, 1, PushCore::QUANT_OUTPUT);
		out(2, 2, PushCore::SCALE_OUTPUT);
		look::addKnob(this, Vec(CG::bayX(3), CG::lineJackY(2)), PushCore::ROOT_PARAM, cernes::kKnobMid, res);
		look::addKnob(this, Vec(CG::bayX(4), CG::lineJackY(2)), PushCore::MOOD_PARAM, cernes::kKnobMid, res);
		// (2026-11-20, volume2) The four buses: SEND L R, RETURN L R, the return's level.
		const int sendL[kBuses] = {PushCore::SEND_A_L_OUTPUT, PushCore::SEND_B_L_OUTPUT, PushCore::SEND_C_L_OUTPUT, PushCore::SEND_D_L_OUTPUT};
		const int sendR[kBuses] = {PushCore::SEND_A_R_OUTPUT, PushCore::SEND_B_R_OUTPUT, PushCore::SEND_C_R_OUTPUT, PushCore::SEND_D_R_OUTPUT};
		for (int b = 0; b < kBuses; b++) {
			float y = CG::busY(b);
			look::addJack(this, Vec(CG::busX(0), y), sendL[b], true, res);
			look::addJack(this, Vec(CG::busX(1), y), sendR[b], true, res);
			look::addJack(this, Vec(CG::busX(2), y), PushCore::retInL(b), false);
			look::addJack(this, Vec(CG::busX(3), y), PushCore::retInR(b), false);
			look::addKnob(this, Vec(CG::busX(4), y), PushCore::retP(b), cernes::kKnobSmall, res);
		}

		// The controls of the Push that are one param each, while the Push is
		// shown. The other params (the mixer channels) have no control of their
		// own on the device: the fader wall and its encoders drive them.
		overPush(vpush->encoderRect(Encoder::Tempo), PushCore::BPM_PARAM);
		overPush(vpush->encoderRect(Encoder::Swing), PushCore::SWING_PARAM);
		overPush(vpush->encoderRect(Encoder::Master), PushCore::MASTER_PARAM);
		overPush(vpush->buttonRect(push::Button::Play), PushCore::RUN_PARAM);
		overPush(vpush->buttonRect(push::Button::Metronome), PushCore::METRO_PARAM);

		// The key PADS, in the band: the console or the Push in the middle.
		auto* pk = new PadsKey;
		pk->box = Rect(Vec(CG::kPadsX, CG::kPadsY), Vec(CG::kPadsW, CG::kPadsH));
		pk->press = [this]() { setView(!padsView_); };
		addChild(pk);
		setView(false);
	}

	/// `r`: a control's rectangle in the virtual Push's pixels.
	void overPush(Rect r, int paramId) {
		auto* w = createParam<PushParam>(vpush->box.pos.plus(r.pos), module, paramId);
		w->box.size = r.size;
		addParam(w);
		padsWidgets_.push_back(w);
	}

	void step() override {
		look::Scope scope(chrome());  // (CERNES)
		look::makeRoom(this, roomMade_);
		ModuleWidget::step();
		auto* m = dynamic_cast<PushCore*>(module);
		if (!m)
			return;
		float dt = APP->window->getLastFrameDuration();
		m->mouseLearnStep();  // (2026-11-05) wave 3: a macro learns a knob touched with the mouse
		m->io_.uiPoll(dt);
		m->xlUiStep(dt);  // (lot 0612) the Launch Control XL: its ports, its LEDs
		m->console_.uiStep(dt);
		m->modScan(dt);  // (2026-11-23, plateau) the rack's Plateau / Chronoblob 2
		for (auto& ins : m->chIns_)  // (2026-11-12) the channels' inserts: a Space Echo, the house's Big, made here
			ins->serviceUi();
		for (auto& g : m->group_.g)  // (corr console, A16) the groups' inserts
			g.ins->serviceUi();
		for (int b = 0; b < kBuses; b++)  // (2026-11-13) the SPACE ECHO, MIMEOPHON, RAIN of a bus: their memory made here
			if (m->bfx_[b]) {
				core::sfx::BusRef ref = m->bus_.ref(b);
				m->bfx_[b]->fx.serviceUi(ref.family() == core::sfx::FAM_ECHO ? ref.ec : nullptr);
			}
		// The banks of the machines (core/UserBank.hpp): their disk, on this thread.
		core::Registry::get().forEach([](Instrument* inst) { inst->serviceUser(); });
		// (2026-11-05) wave 3: the set to WAV, its folder and its writer thread.
		if (m->recorder_.starting())
			system::createDirectories(m->recorder_.folder());
		m->recorder_.service();
		if (m->skipBack_.wanted() && !m->skipBack_.ready())  // (lot 1212 jointures) SKIP BACK: its memory, its file
			system::createDirectories(m->skipBack_.folder());
		m->skipBack_.service();
		m->refService();  // (lot 1212 jointures) REF: the file read, the old one freed
		// (v3-live) SETS: their files and Rack's engine, on this thread; a set's NAME.
		// SYNC LINK joined or left here (Link's threads are never the audio thread's).
		m->link_.enable(m->isPrimary() && m->syncMode_.load(std::memory_order_relaxed) == midisync::LINK);
		m->linkPeers_.store(m->link_.peers(), std::memory_order_relaxed);
		if (m->isPrimary()) {
			int sl = m->setNameAsk_.exchange(-1, std::memory_order_acq_rel);
			if (sl >= 0)
				m->sets_.rename(sl, m->setNameText_);
			m->sets_.service(APP->engine, m);
		}
		// (fusion 6) The faders and VU meters: painted again at 30 Hz at most,
		// and only when a row moved.
		{
			bool dirty = false;
			for (int g = 0; g < 2; g++) {
				float level[kInChannels], meter[kInChannels];
				bool lit[kInChannels];
				for (int k = 0; k < kInChannels; k++) {
					int i = g * kInChannels + k;
					level[k] = m->params[PushCore::levelP(i)].getValue();
					meter[k] = m->meter_[i].value;
					lit[k] = m->chHasSource_[i].load(std::memory_order_relaxed);
				}
				if (mixLayer_[g].step(dt, level, meter, lit, cernes::coreGeom::kFaderLen))
					dirty = true;
			}
			if (dirty && mixFb_)
				mixFb_->setDirty();
		}
		uiTimer_ += dt;
		// Twice a second, and at once when a cable went in or out of a machine's
		// audio outputs or of a mixer input, or an instrument came or left: the
		// channel a machine is heard on follows without a gap.
		uint32_t sig = channelSignature(m);
		// (corrjeu) The channels become the machines' own once nothing moved for a
		// quarter of a second (a patch being loaded: all of it is there).
		channelStill_ = sig == channelSig_ ? std::min(channelStill_ + 1, 1000) : 0;
		// (voies) A machine put on another channel by hand, silent now: it moves. Another
		// machine in front of a channel shared: its name, its colour.
		const bool goes = channelStill_ >= 15 && m->isPrimary() && !m->stripAsk_.load(std::memory_order_acquire) && m->goReady(dt);
		const bool front = m->frontsLook(APP->engine->getFrame(), APP->engine->getSampleRate());
		if (uiTimer_ >= 0.5f || sig != channelSig_ || channelStill_ == 15 || goes || front) {
			channelSig_ = sig;
			uiTimer_ = 0.f;
			updateSlots();
			updateChannelLabels(m, goes);
		}
	}

	/// Rack order of the instruments -> button of the row (UI thread). Push
	/// Session and a Knobs next to a machine take none (core/Slots.hpp).
	void updateSlots() {
		slots::Entry entries[core::Registry::kMaxInstruments];
		Instrument* insts[core::Registry::kMaxInstruments];
		int n = 0;
		core::Registry::get().forEach([&](Instrument* inst) {
			ModuleWidget* mw = APP->scene->rack->getModule(inst->id);
			if (!mw || n >= core::Registry::kMaxInstruments)
				return;
			slots::Entry& e = entries[n];
			e.x = mw->box.pos.x;
			e.y = mw->box.pos.y;
			e.id = inst->id;
			e.session = !inst->takesSlot();
			e.wantsHost = inst->wantsHost();
			insts[n++] = inst;
		});
		slots::assign(entries, n);
		for (int i = 0; i < n; i++) {
			insts[i]->slot.store(entries[i].slot, std::memory_order_relaxed);
			insts[i]->order.store(entries[i].order, std::memory_order_relaxed);
			insts[i]->guestOf.store(entries[i].host, std::memory_order_relaxed);
		}
		updateTwinRow(entries, insts, n);  // (2026-11-05) wave 3: twin row
	}
	// (2026-11-05) wave 3: twin row (core/TwinRow.hpp). A synth CHANT plays as
	// its twin (TwinLink's owner) or a Push Chords plays next door (its
	// NoteLink's writer), with no patterns of its own: no button of the row;
	// `slot` (channels, SLOT sources) stays as numbered above.
	void updateTwinRow(const slots::Entry* entries, Instrument** insts, int n) {
		auto* m = dynamic_cast<PushCore*>(module);
		bool hide = m && !m->twinButtons_.load(std::memory_order_relaxed);
		twinrow::Entry tw[core::Registry::kMaxInstruments];
		for (int i = 0; i < n; i++) {
			Instrument* inst = insts[i];
			tw[i].id = entries[i].id;
			tw[i].order = entries[i].order;
			tw[i].slot = entries[i].slot;
			tw[i].onRow = !entries[i].session && entries[i].host < 0;
			int64_t drv = inst->twin.owner.load(std::memory_order_relaxed);
			if (drv < 0) {
				int64_t w = inst->noteLink.ownerId();
				Instrument* d = m && w >= 0 && w != inst->id ? m->byId(w) : nullptr;
				bool beside = d && (d->leftExpander.module == inst || d->rightExpander.module == inst);
				if (beside && d->model && d->model->slug == "Chords")
					drv = w;
			}
			bool own = inst->patterns.count.load(std::memory_order_relaxed) > 0;
			tw[i].twinOf = drv >= 0 && !own ? drv : -1;
			// (réanalyse 4) A guest machine against one of the nine is left
			// out of the row the same way, patterns or not (core/Guests.hpp).
			if (tw[i].twinOf < 0 && m && inst->model) {
				auto side = [&](const auto& x) {
					guests::Side s;
					Instrument* nb = x.moduleId >= 0 ? m->byId(x.moduleId) : nullptr;
					if (nb && nb->model) {
						s.id = nb->id;
						s.model = nb->model->slug.c_str();
					}
					return s;
				};
				tw[i].twinOf = guests::hostOf(inst->model->slug.c_str(), side(inst->leftExpander), side(inst->rightExpander));
			}
		}
		twinrow::assign(tw, n, hide);
		for (int i = 0; i < n; i++) {
			insts[i]->rowSlot.store(tw[i].rowSlot, std::memory_order_relaxed);
			insts[i]->twinHost.store(tw[i].host, std::memory_order_relaxed);
		}
	}

	/// (voies) Undo of a channel chosen here: back where it was, its strip as it left it.
	struct ChannelMove : history::ModuleAction {
		int64_t machine = -1;
		int from = -1, to = -1;
		void put(int ch) const {
			if (auto* core = dynamic_cast<PushCore*>(APP->engine->getModule(moduleId)))
				core->putOnChannel(core->byId(machine), ch);
		}
		void undo() override { put(from); }
		void redo() override { put(to); }
	};
	/// (voies) AUTO, then the sixteen channels, each with who is there.
	static void channelList(Menu* menu, PushCore* m, int64_t id) {
		auto put = [m, id](int to) {
#ifdef PUSHRACK_APP
			if (appcore::putMachine())  // Sylve's: its Undo gives AUTO back too
				return appcore::putMachine()(id, to);
#endif
			Instrument* inst = m->byId(id);
			const int was = m->spotOf(inst).ch;
			if (!m->putOnChannel(inst, to).empty() || to == was || was < 0)
				return;
			auto* a = new ChannelMove;
			a->name = "channel of a machine";
			a->moduleId = m->id;
			a->machine = id;
			a->from = was;
			a->to = to;
			APP->history->push(a);
		};
		int c0 = 0, k0 = 0;
		const bool hand = m->seats_.find(id, c0, k0) && m->seats_.hand[c0][k0];
		menu->addChild(createMenuItem("AUTO: a channel of its own", CHECKMARK(!hand), [put]() { put(chorder::ASK_AUTO); }));
		for (int c = 0; c < kChannels; c++) {
			std::string who;
			int n = 0;
			bool here = false;
			m->eachOn(c, [&](Instrument* i) {
				who += (who.empty() ? "" : ", ") + std::string(i->pushName());
				here = here || i->id == id;
				n++;
			});
			const bool cable = m->cabledIn(c), full = n >= chorder::kShare && !here;
			menu->addChild(createMenuItem(string::f("%d", c + 1) + (who.empty() ? "" : "  " + who), cable ? "cable" : full ? "full" : CHECKMARK(here),
				[put, c]() { put(c); }, cable || full));
		}
	}

	/// Name and colour of whatever feeds each mixer channel (UI thread). `goes`: the
	/// first machine of the list put on a channel by hand goes there now.
	void updateChannelLabels(PushCore* m, bool goes) {
		bool found[kChannels] = {};
		int back = 1 - m->chNameFront_.load(std::memory_order_relaxed);
		char (*names)[9] = m->chNameBuf_[back];
		for (int64_t id : APP->engine->getCableIds()) {
			engine::Cable* c = APP->engine->getCable(id);
			if (!c || c->inputModule != m)
				continue;
			int ch = -1;
			if (c->inputId >= PushCore::IN_L_INPUT && c->inputId < PushCore::IN_L_INPUT + kInChannels)
				ch = c->inputId - PushCore::IN_L_INPUT;
			else if (c->inputId >= PushCore::IN_R_INPUT && c->inputId < PushCore::IN_R_INPUT + kInChannels)
				ch = c->inputId - PushCore::IN_R_INPUT;
			if (ch < 0 || found[ch])
				continue;
			found[ch] = true;
			Module* src = c->outputModule;
			auto* inst = dynamic_cast<Instrument*>(src);
			const char* name = inst ? inst->pushName() : (src && src->model ? src->model->name.c_str() : "?");
			// (lot 0812H entree) From outside the house (Rack's Audio module, any
			// module that is not a machine): "IN" before its name, its IN GAIN, the tuner.
			if (inst)
				std::snprintf(names[ch], sizeof(names[ch]), "%.8s", name);
			else
				std::snprintf(names[ch], sizeof(names[ch]), "IN %.5s", name);
			m->chExt_[ch].store(!inst);
			m->chColor_[ch].store(static_cast<uint8_t>(inst ? inst->pushColor() : PushColor::Grey));
			m->chHasSource_[ch].store(true);
			m->chLink_[ch].store(PushCore::makeLink(inst, false));
		}
		// The machines with no cable in their audio outputs: each takes the channel
		// of its slot (slot 1 = channel 1, slot 9 = channel 1 again), or the next
		// free one when a cable or another machine has it. Only the Core that
		// owns the Push does it: two Cores would play them twice.
		if (m->isPrimary()) {
			Instrument* bySlot[core::kSlots] = {};
			core::Registry::get().forEach([&](Instrument* inst) {
				int s = inst->slot.load(std::memory_order_relaxed);
				bool wants = inst->audioLink.used() && !inst->audioLink.patched.load(std::memory_order_relaxed);
				if (s >= 0 && s < core::kSlots && wants)
					bySlot[s] = inst;
				// A machine that wants a channel and gets none is silent: until one
				// is found for it below, its status line says so (a ninth machine
				// without a cable, or one beyond the sixteen numbered instruments).
				inst->unheard.store(wants, std::memory_order_relaxed);
			});
			// (2026-11-19, REANALYSE4 console) BY MACHINE (a new Core): each
			// machine of the house on its own channel; BY PLACE: as before
			// (core/ChannelOrder.hpp).
			uint32_t present = 0;
			core::Registry::get().forEach([&](Instrument* inst) {
				int k = core::rackMachineSlot(inst->rackName());
				if (k >= 0 && k < chorder::kFirstBank)
					present |= 1u << k;
			});
			chorder::Want want[core::kSlots];
			Instrument* who[core::kSlots] = {};
			int nw = 0;
			for (int s = 0; s < core::kSlots; s++)
				if (Instrument* inst = bySlot[s]) {
					want[nw].slot = s;
					want[nw].kind = core::rackMachineSlot(inst->rackName());
					want[nw].id = inst->id;
					who[nw++] = inst;
				}
			int chOf[core::kSlots];
			// (corrjeu) A machine that has a channel keeps it; ORDER chosen by hand:
			// everybody by the order again. The strips follow (stripsFollow()).
			// (1.6) Two channels exchanged: who sits there crosses, everybody stays on its (new) channel.
			const int swapA = goes ? m->goes_[0].pair : -1, swapB = goes ? m->goes_[0].to : -1;
			const bool swapLater = swapA >= 0 && m->stripAsk_.load(std::memory_order_acquire);  // the audio thread still reads moves_
			const bool swaps = swapA >= 0 && !swapLater && !found[swapA] && !found[swapB];
			if (swaps)
				m->swapSeats(swapA, swapB);
			const bool resort = !swaps && m->chResort_.load();
			for (int i = 0; goes && swapA < 0 && i < nw; i++)  // (voies)
				if (want[i].id == m->goes_[0].id)
					want[i].ask = m->goes_[0].to;
			chorder::keep(want, nw, found, m->chOrder_.load(std::memory_order_relaxed), present, m->seats_, resort, chOf);
			bool strips = swaps;
			if (!swaps && (goes || resort || channelStill_ >= 15) && !m->stripAsk_.load(std::memory_order_acquire)) {
				const uint32_t busy = m->audioBusy();
				if (chorder::settle(want, nw, chOf, busy, m->seats_, m->moves_)) {
					m->movesBusy_ = busy;
					strips = m->moves_.strips;
				}
				if (resort)
					m->chResort_.store(false);
			}
			// (voies) The places heard on each channel. One machine alone: 0, unless its own
			// cut still holds it (stripsFollow() turns it into the channel's mute).
			uint8_t heard[kChannels] = {};
			Instrument* sits[kChannels][chorder::kShare] = {};
			Instrument* one[kChannels] = {};
			int many[kChannels] = {}, seat[kChannels] = {};
			for (int i = 0; i < nw; i++) {
				const int ch = chOf[i];
				if (ch < 0)
					continue;
				who[i]->unheard.store(false, std::memory_order_relaxed);
				int c = 0, k = 0;
				const bool seated = m->seats_.find(want[i].id, c, k) && c == ch;
				if (!many[ch]++) {
					one[ch] = who[i];
					seat[ch] = seated ? k : 0;
				}
				if (seated) {
					heard[ch] = static_cast<uint8_t>(heard[ch] | 1 << k);
					sits[ch][k] = who[i];
				}
			}
			for (int ch = 0; ch < kChannels; ch++) {
				if (many[ch] == 1 && m->cutOf(ch, seat[ch]).getValue() < 0.5f
				    && !(m->chHeard_[ch].load(std::memory_order_relaxed) && (m->audioBusy() >> ch & 1u)))
					heard[ch] = 0;
				if (chorder::countOf(heard[ch]) > 1)
					seat[ch] = chorder::frontOf(heard[ch], 0, 0, 0, -1, m->chFront_[ch].load(std::memory_order_relaxed));
				if (heard[ch])
					one[ch] = sits[ch][seat[ch]];
			}
			// A channel that becomes shared first, then the strips and the mutes, then the
			// others: a machine that was muted is never let through on the way.
			auto publish = [&](int ch) {
				Instrument* inst = one[ch];
				for (int k = 0; k < chorder::kShare && heard[ch]; k++)
					m->chSeatRef_[ch][k].store(core::Registry::get().refOf(sits[ch][k]), std::memory_order_relaxed);
				m->chFront_[ch].store(static_cast<uint8_t>(seat[ch]), std::memory_order_relaxed);
				std::snprintf(names[ch], sizeof(names[ch]), chorder::countOf(heard[ch]) > 1 ? "%.7s+" : "%.8s", inst->pushName());
				m->chColor_[ch].store(static_cast<uint8_t>(inst->pushColor()));
				m->chHasSource_[ch].store(true);
				m->chExt_[ch].store(false);  // (lot 0812H entree)
				m->chLink_[ch].store(PushCore::makeLink(inst, true));
				m->chHeard_[ch].store(heard[ch], std::memory_order_release);
			};
			for (int ch = 0; ch < kChannels; ch++)
				if (one[ch] && heard[ch])
					publish(ch);
			if (strips)
				m->stripAsk_.store(true, std::memory_order_release);
			for (int ch = 0; ch < kChannels; ch++) {
				if (one[ch] && !heard[ch])
					publish(ch);
				if (!one[ch])
					m->chHeard_[ch].store(0, std::memory_order_release);
			}
			if (goes && !swapLater)
				m->goDone();  // it is there: its sound comes back up
#ifdef PUSHRACK_APP
			if (swaps && appcore::channelsSwapped())
				appcore::channelsSwapped()(swapA, swapB);
#endif
		}
		else
			for (auto& h : m->chHeard_)
				h.store(0, std::memory_order_release);
		for (int ch = 0; ch < kChannels; ch++)
			if (!found[ch]) {
				std::snprintf(names[ch], sizeof(names[ch]), "%d", ch + 1);
				m->chColor_[ch].store(static_cast<uint8_t>(PushColor::Grey));
				m->chHasSource_[ch].store(false);
				m->chExt_[ch].store(false);  // (lot 0812H entree)
				m->chLink_[ch].store(0);
			}
		m->chNameFront_.store(back, std::memory_order_release);
		if (m->isPrimary())  // (lot 9, orage2) ORAGE's row of names: who goes through it
			for (int ch = 0; ch < kChannels; ch++) {
				Instrument* inst = core::Registry::get().resolve(static_cast<core::Registry::Ref>(m->chLink_[ch].load(std::memory_order_relaxed) >> 1));
				char name[9] = {};
				if (m->chHasSource_[ch].load(std::memory_order_relaxed))
					std::snprintf(name, sizeof(name), "%s", names[ch]);
				else if (m->meter_[ch].value > 1e-3f || (core::masterInsert().channelName(ch, name) && !std::strncmp(name, "CH ", 3)))
					std::snprintf(name, sizeof(name), "CH %d", ch + 1);  // no machine, heard once (an audio track)
				else
					name[0] = 0;
				core::masterInsert().showChannel(ch, name, inst ? inst->id : -1);
			}
		// (lot 0612, lcxl2) ORAGE in the rack on no channel of its own: the XL's
		// last empty column plays its Color, Echo, Tension.
		{
			core::Registry::Ref orage = 0;
			int64_t orageId = -1;  // (xlultime) any ORAGE: the XL's mode ORAGE
			core::Registry::get().forEach([&](Instrument* inst) {
				if (!inst->model || inst->model->slug != "Orage")
					return;
				if (orageId < 0)
					orageId = inst->id;
				if (orage)
					return;
				core::Registry::Ref r = core::Registry::get().refOf(inst);
				if (m->spotOf(r).ch >= 0)
					return;
				orage = r;
			});
			int64_t decksId = -1;
			core::Registry::get().forEach([&](Instrument* inst) {
				if (decksId < 0 && inst->model && inst->model->slug == "Confluence")
					decksId = inst->id;
			});
			m->xlDecksId_.store(decksId, std::memory_order_relaxed);
			m->xlOrageRef_.store(orage, std::memory_order_relaxed);
			m->xlOrageId_.store(orageId, std::memory_order_relaxed);
		}
		updateConsoleSources(m);
	}

	/// What is cabled straight into each track of the MindMeld console: its
	/// name for the columns of the wall, and, when it is a Push instrument, the
	/// track that Mute / Solo + its button reaches (UI thread).
	/// TODO(verify): the track inputs are taken to be the first 2 x N inputs of
	/// MixMaster, left and right of track 1, then of track 2... That is how its
	/// source declares them; it was not checked on a running console.
	/// The Core channel behind one of its DIRECT outputs, -1 = another output.
	static int directChannel(int outputId) {
		if (outputId >= PushCore::DIRECT_L_OUTPUT && outputId < PushCore::DIRECT_L_OUTPUT + kInChannels)
			return outputId - PushCore::DIRECT_L_OUTPUT;
		if (outputId >= PushCore::DIRECT_R_OUTPUT && outputId < PushCore::DIRECT_R_OUTPUT + kInChannels)
			return outputId - PushCore::DIRECT_R_OUTPUT;
		return -1;
	}
	void updateConsoleSources(PushCore* m) {
		int64_t mixer = m->console_.mixerId.load();
		int tracks = m->console_.tracks();
		int back = 1 - m->consoleNameFront_.load(std::memory_order_relaxed);
		char (*names)[9] = m->consoleNameBuf_[back];
		uint32_t src[console::kMaxTracks] = {};
		for (int t = 0; t < console::kMaxTracks; t++)
			names[t][0] = 0;
		if (mixer >= 0)
			for (int64_t id : APP->engine->getCableIds()) {
				engine::Cable* c = APP->engine->getCable(id);
				if (!c || !c->inputModule || c->inputModule->id != mixer || c->inputId < 0 || c->inputId >= 2 * tracks)
					continue;
				int t = c->inputId / 2;
				if (names[t][0])
					continue;  // the left input named the track already
				Module* from = c->outputModule;
				auto* inst = dynamic_cast<Instrument*>(from);
				// (2026-11-19, REANALYSE4 console) A cable from one of Core's
				// DIRECT outs: the machine of that channel (its name on the wall,
				// Mute / Solo + its button on that track), not "Push Core".
				int dch = from == m ? directChannel(c->outputId) : -1;
				if (dch >= 0) {
					uint64_t link = m->chLink_[dch].load(std::memory_order_relaxed);
					src[t] = static_cast<uint32_t>(link >> 1);
					std::snprintf(names[t], sizeof(names[t]), "%.8s", m->chHasSource_[dch].load() ? m->chName(dch) : "Core ch");
					continue;
				}
				// A cable from Push Core's own main output is not a machine.
				const char* name = inst ? inst->pushName() : (from && from->model ? from->model->name.c_str() : "?");
				std::snprintf(names[t], sizeof(names[t]), "%.8s", name);
				src[t] = core::Registry::get().refOf(inst);
			}
		for (int t = 0; t < console::kMaxTracks; t++)
			m->consoleSrc_[t].store(src[t], std::memory_order_relaxed);
		m->consoleNameFront_.store(back, std::memory_order_release);
	}

	// (2026-11-20, CERNES phase 2) The plate (look::addPlate), what moves on it
	// (CoreStrips, in its framebuffer), the console or the Push, the controls.
	void draw(const DrawArgs& args) override {
		look::Scope scope(chrome());
		ModuleWidget::draw(args);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		look::Scope scope(chrome());
		ModuleWidget::drawLayer(args, layer);
	}

	void appendContextMenu(Menu* menu) override {
		auto* m = dynamic_cast<PushCore*>(module);
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		jeurack::appendCoreMenu(menu, &m->jeu_);  // (2026-11-17, SONS3 jeu) TUNING, HUMAN
		// (lot 0812H, modules) QUANT OUT on the chord that sounds (Scales page, encoder 8).
		menu->addChild(createBoolMenuItem("QUANT OUT follows the chord that sounds (CANOPEE...)", "",
			[m]() { return m->quantChord_.load(); }, [m](bool v) { m->quantChord_.store(v); }));
		// (lot1512 liste) MIX: the chord on the beats, the scale between (the passing notes)
		menu->addChild(createBoolMenuItem("QUANT OUT: the chord on the beats, the scale between", "",
			[m]() { return m->quantChord_.load() && m->quantMix_.load(); },
			[m](bool v) {
				m->quantMix_.store(v);
				if (v)
					m->quantChord_.store(true);
			}));
		// (2026-11-19, FIX5) the inserts of Core's channels with the mouse (the
		// same menu as a machine's; the settings: Volume > INSERT on the Push).
		menu->addChild(createSubmenuItem("Channel inserts (ch 1-16)", "", [m](Menu* sub) {
			for (int i = 0; i < kChannels; i++) {
				core::Insert* ins = m->chIns_[i].get();
				int f = ins->shownFx.load(std::memory_order_relaxed);
				std::string title = string::f("ch %d  %s", i + 1, m->chHasSource_[i].load(std::memory_order_relaxed) ? m->chName(i) : "-");
				sub->addChild(createSubmenuItem(title, f > core::IFX_NONE && f < core::IFX_COUNT ? core::insertSpec(f).name : "none",
					[ins](Menu* sm) { facade::insertMenu(sm, ins); }));
			}
		}));
		// (2026-11-19, REANALYSE4 console) The mixer with the mouse: each channel's
		// level, pan, sends, mute and solo (the same params as the Push's wall).
		menu->addChild(createSubmenuItem("Mixer with the mouse (ch 1-16, returns, master)", "", [m](Menu* sub) {
			auto slider = [m](Menu* mm, int paramId) {
				auto* s = new ui::Slider;
				s->quantity = m->paramQuantities[paramId];
				s->box.size.x = 220.f;
				mm->addChild(s);
			};
			for (int i = 0; i < kChannels; i++) {
				std::string title = string::f("ch %d  %s", i + 1, m->chHasSource_[i].load(std::memory_order_relaxed) ? m->chName(i) : "-");
				bool direct = m->directOut(i);
				sub->addChild(createSubmenuItem(title, direct ? "DIRECT (out of the mix)" : "", [m, i, slider](Menu* cm) {
					slider(cm, PushCore::levelP(i));
					slider(cm, PushCore::panP(i));
					slider(cm, PushCore::sendP(0, i));
					slider(cm, PushCore::sendP(1, i));
					slider(cm, PushCore::sendP(2, i));  // (2026-11-20, volume2)
					slider(cm, PushCore::sendP(3, i));
					cm->addChild(createBoolMenuItem("Mute", "", [m, i]() { return m->params[PushCore::muteP(i)].getValue() > 0.5f; },
						[m, i](bool v) { m->params[PushCore::muteP(i)].setValue(v ? 1.f : 0.f); }));
					cm->addChild(createBoolMenuItem("Solo", "", [m, i]() { return m->params[PushCore::soloP(i)].getValue() > 0.5f; },
						[m, i](bool v) { m->params[PushCore::soloP(i)].setValue(v ? 1.f : 0.f); }));
					cm->addChild(createMenuLabel("EQ, filter, comp, duck, inserts: Volume on the Push"));
				}));
			}
			sub->addChild(new MenuSeparator);
			slider(sub, PushCore::RETURN_A_PARAM);
			slider(sub, PushCore::RETURN_B_PARAM);
			slider(sub, PushCore::RETURN_C_PARAM);  // (2026-11-20, volume2)
			slider(sub, PushCore::RETURN_D_PARAM);
			slider(sub, PushCore::MASTER_PARAM);
		}));
		// (2026-11-19, MIX) Core is the console: Volume = its channels, Mute /
		// Solo + a machine = its channel of Core. A MindMeld MixMaster is piloted
		// (its banks on the wall before Core's, Mute / Solo on the track a
		// machine is cabled into) only with this on. Off by default and in every
		// patch of before.
		menu->addChild(createBoolMenuItem("Pilot a MindMeld console (Volume, Mute / Solo)", "",
			[m]() { return m->console_.enabled.load(); },
			[m](bool v) {
				m->console_.enabled.store(v);
				m->bankByHand_ = false;  // Volume opens where the machine is heard
			}));
		// (2026-11-19, REANALYSE4 console) The channels of the machines heard
		// without a cable: each on its own (a new Core), or by rack place (before).
		menu->addChild(createSubmenuItem("Channels of the machines", m->chOrder_.load() == chorder::BY_MACHINE ? "by machine" : "by place",
			[m](Menu* sub) {
				sub->addChild(createCheckMenuItem("By machine: 1 FORET 2 RACINE 3 CANOPEE 4 CHANT", "",
					[m]() { return m->chOrder_.load() == chorder::BY_MACHINE; }, [m]() { m->chOrderSet(chorder::BY_MACHINE); }));
				sub->addChild(createMenuLabel("   5 ROSEE 6 BRUME 7 ORAGE 8 RECOLTE, the others after"));
				sub->addChild(createCheckMenuItem("By place in the rack (a patch of before)", "",
					[m]() { return m->chOrder_.load() == chorder::BY_PLACE; }, [m]() { m->chOrderSet(chorder::BY_PLACE); }));
				sub->addChild(createMenuLabel("A machine keeps its channel; levels, strips, inserts follow it"));
			}));
#ifdef PUSHRACK_APP
		// (voies, 28/12) Several machines on one channel, one strip for all of them.
		if (m->isPrimary())
			menu->addChild(createSubmenuItem("Machines on one channel", "", [m](Menu* sub) {
				sub->addChild(createMenuLabel("They share its fader, EQ, sends and insert; the XL plays the one in front"));
				for (int s = 0; s < core::kSlots; s++) {
					Instrument* inst = nullptr;
					core::Registry::get().forEach([&](Instrument* i) {
						if (i->slot.load(std::memory_order_relaxed) == s && i->audioLink.used() && !i->audioLink.patched.load(std::memory_order_relaxed))
							inst = i;
					});
					if (!inst)
						continue;
					const int ch = m->spotOf(inst).ch;
					const int64_t id = inst->id;
					sub->addChild(createSubmenuItem(inst->pushName(), ch >= 0 ? string::f("%d", ch + 1) : "-", [m, id](Menu* list) { channelList(list, m, id); }));
				}
			}));
#endif
		// (2026-11-05) CONCERT MODE (on by default).
		menu->addChild(createBoolMenuItem("Concert mode: Play / Stop held 0.5 s or with Shift", "",
			[m]() { return m->concert_; },
			[m](bool v) { m->concert_ = v; }));
		// (2026-11-12, final) FINE SWING: off = whole ticks only (a patch of before).
		menu->addChild(createBoolMenuItem("Fine swing: 50 to 75 % by 1 % (off: 50, 58, 67, 75 % only)", "",
			[m]() { return m->fineSwing_; },
			[m](bool v) { m->fineSwing_ = v; }));
		// (2026-11-12, final) The rack LFO: a source of MOD on every machine
		// (MOD held + pad 7 of the top row + turn a control).
		menu->addChild(createSubmenuItem("Rack LFO (MOD source of every machine)",
			std::string(core::ModLfo::kRateNames[m->rackLfo_.rate]) + " " + core::ModLfo::kShapeNames[m->rackLfo_.shape],
			[m](Menu* sub) {
				for (int r = 0; r < core::ModLfo::kRates; r++)
					sub->addChild(createCheckMenuItem(std::string("Rate ") + core::ModLfo::kRateNames[r], "",
						[m, r]() { return m->rackLfo_.rate == r; }, [m, r]() { m->rackLfo_.rate = r; }));
				sub->addChild(new MenuSeparator);
				for (int s = 0; s < core::ModLfo::kShapes; s++)
					sub->addChild(createCheckMenuItem(std::string("Shape ") + core::ModLfo::kShapeNames[s], "",
						[m, s]() { return m->rackLfo_.shape == s; }, [m, s]() { m->rackLfo_.shape = s; }));
				sub->addChild(new MenuSeparator);
				sub->addChild(createBoolMenuItem("Sync to the clock", "",
					[m]() { return m->rackLfo_.sync; }, [m](bool v) { m->rackLfo_.sync = v; }));
			}));
		// (2026-11-13, r1) The common effects (send engines, inserts' MIX) in the rack scenes.
		menu->addChild(createBoolMenuItem("Each rack scene keeps the send engines and the inserts' MIX", "",
			[m]() { return m->sceneFxOn_; },
			[m](bool v) { m->sceneFxOn_ = v; }));
		// (lot2012 rack) SCENE MUTES (Shift + Mute + a scene on Session).
		menu->addChild(createBoolMenuItem("Scene mutes: a scene that keeps mutes (Mute + scene) puts them back", "",
			[m]() { return m->sceneMutesOn_; },
			[m](bool v) { m->sceneMutesOn_ = v; }));
		// (2026-11-13, r1) The soft takeover of the rack macros (a patch of before: off).
		menu->addChild(createBoolMenuItem("Rack macros take over softly after a scene (off: they jump)", "",
			[m]() { return m->softTakeover_.load(); },
			[m](bool v) { m->softTakeover_.store(v); }));
		// (2026-11-05) wave 3: twin row (core/TwinRow.hpp).
		menu->addChild(createBoolMenuItem("Twinned synths keep their own button (a synth CHANT / Chords plays)", "",
			[m]() { return m->twinButtons_.load(); },
			[m](bool v) { m->twinButtons_.store(v); }));
		// (2026-11-05, son) ANALOG CHARACTER (on by default): the drift of the
		// oscillators, each hit of FORET its own, the anti-aliasing of the
		// saturations and of the playback that goes up. Off: the sound before.
		menu->addChild(createBoolMenuItem("Analog character: drift, varied hits, anti-aliasing", "",
			[]() { return core::analogOn(); },
			[](bool v) { core::analogSwitch().store(v, std::memory_order_relaxed); }));
		// (2026-11-05) wave 3: the rack macros and the cue (core/RackMixMenu.hpp).
		menu->addChild(createSubmenuItem("Rack macros", "", [m](Menu* sub) {
			rackmix::macroMenu(sub, m->macro_.set, [m](const core::MacroAsk& a) { m->macroAsks_.push(a); }, &m->mouseLearn_,
			                   [m]() {
				                   m->mouseTouched_ = APP->scene && APP->scene->rack ? APP->scene->rack->touchedParam : nullptr;
			                   });
		}));
		menu->addChild(createSubmenuItem("Cue (headphones)", "", [m](Menu* sub) {
			std::string names[core::kCueChannels];
			for (int i = 0; i < core::kCueChannels; i++)
				names[i] = m->chName(i);
			rackmix::cueMenu(sub, &m->cue_, names);
		}));
		// (2026-11-22, console) The four send buses with the mouse: the TYPE of
		// each (A = the global reverb, B = the global echo by default), taken by
		// process() with its Undo (busTypeAsk_).
		menu->addChild(createSubmenuItem("Send buses (A reverb, B echo)", "", [m](Menu* sub) {
			for (int b = 0; b < kBuses; b++) {
				char nm[40];
				std::snprintf(nm, sizeof(nm), "Bus %c: %s", 'A' + b, core::sfx::busWordOf(m->busTypeShown_[b].load()));
				sub->addChild(createSubmenuItem(nm, "", [m, b](Menu* kinds) {  // (familles) a submenu a group
					for (int g = 0; g < core::sfx::BTG_COUNT; g++)
						kinds->addChild(createSubmenuItem(core::sfx::kBusTypeGroups[g],
							core::sfx::busTypeGroupOf(core::sfx::clampBusType(m->busTypeShown_[b].load())) == g ? CHECKMARK_STRING : "", [m, b, g](Menu* list) {
								for (int r = 0; r < core::sfx::kBusTypes; r++) {
									const int t = core::sfx::busTypeAtRank(r);
#ifdef PUSHRACK_APP
									if (core::sfx::moduleOfBusType(t) != static_cast<int>(core::sfx::MOD_NONE))
										continue;
#endif
									if (core::sfx::busTypeGroupOf(t) == g)
										list->addChild(createCheckMenuItem(core::sfx::kBusTypeList[t].name, "",
											[m, b, t]() { return m->busTypeShown_[b].load() == t; }, [m, b, t]() { m->busTypeAsk_[b].store(t); }));
								}
							}));
				}));
			}
			sub->addChild(createMenuLabel("Each type's settings: Push, Volume > Device > BUSES"));
		}));
		{  // (corr2 console, A3, U7) the mute of a drone, a cable, a machine without notes
			static const float kFades[] = {0.3f, 0.5f, 1.f, 2.f, 4.f};
			menu->addChild(createIndexSubmenuItem("Mute fade (drones, cables)", {"0.3 s", "0.5 s", "1 s", "2 s", "4 s"},
				[m]() {
					size_t best = 2;
					for (size_t k = 0; k < 5; k++)
						if (std::fabs(kFades[k] - m->muteFade_) < std::fabs(kFades[best] - m->muteFade_))
							best = k;
					return best;
				},
				[m](int v) { m->muteFade_ = kFades[math::clamp(v, 0, 4)]; }));
		}
		menu->addChild(createIndexSubmenuItem("Glide (Volume > MIX, encoder 8)",
			{"off", "1 beat", "1 bar", "2 bars", "4 bars", "8 bars"},
			[m]() { return m->glide_; },
			[m](int v) { m->glide_ = v; }));
		appendSceneMenus(menu, m);  // (2026-11-05) wave 3: the set to WAV, the scenes' key & tempo
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Push 1 hardware"));
		menu->addChild(createBoolMenuItem("Auto-detect User port", "",
			[m]() { return m->io_.autoDetect; },
			[m](bool v) { m->io_.autoDetect = v; m->io_.requestScan(); }));
		menu->addChild(createSubmenuItem("Push MIDI input", m->io_.input.getDeviceName(m->io_.input.getDeviceId()),
			[m](Menu* sub) { appendMidiMenu(sub, &m->io_.input); }));
		menu->addChild(createSubmenuItem("Push MIDI output", m->io_.output.getDeviceName(m->io_.output.getDeviceId()),
			[m](Menu* sub) { appendMidiMenu(sub, &m->io_.output); }));
		menu->addChild(createBoolMenuItem("Poly aftertouch (sysex 01, unverified)", "",
			[m]() { return m->io_.polyAftertouch; },
			[m](bool v) { m->io_.polyAftertouch = v; m->io_.requestAftertouchResend(); }));
		menu->addChild(createBoolMenuItem("Keep User mode when Live steals it", "",
			[m]() { return m->io_.keepUserMode; },
			[m](bool v) { m->io_.keepUserMode = v; }));
		// (lot 0612) The Launch Control XL: found by its name, or chosen here.
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Launch Control XL (a column = a channel)"));
		menu->addChild(createBoolMenuItem("Auto-detect Launch Control XL", "",
			[m]() { return m->xlAuto_.load(std::memory_order_relaxed); },
			[m](bool v) { m->xlAuto_.store(v, std::memory_order_relaxed); m->xlScan_ = 2.f; }));
		// (lot 0712, xl3) What the scan found, the model and the unit by hand.
		{
			const auto& f = m->xlFinder_;
			std::string st;
			if (!m->xlAuto_.load(std::memory_order_relaxed))
				st = string::f("XL: ports by hand, %s", xldev::kModelNames[m->xlModel_.load(std::memory_order_relaxed) % 3]);
			else if (f.state == xldev::Finder::PROBING)
				st = "XL: asking the ports who they are";
			else if (f.state == xldev::Finder::OPEN)
				st = string::f("XL found: %s (%s)%s", xldev::kModelNames[f.model % 3], xldev::kSourceNames[f.source % 5], m->xlBusy_ ? ", port busy" : "");
			else
				st = "XL: none found (checked every 2 s)";
			menu->addChild(createMenuLabel(st));
			if (f.state == xldev::Finder::OPEN && m->xlAuto_.load(std::memory_order_relaxed)) {
				menu->addChild(createMenuLabel("  in: " + f.chosen.inName));
				menu->addChild(createMenuLabel("  out: " + f.chosen.outName));
			}
			const int fam = m->xlIdFamily_.load(std::memory_order_relaxed);
			if (fam >= 0)
				menu->addChild(createMenuLabel(string::f("  identity: Novation, family %02Xh", fam)));
		}
		menu->addChild(createIndexSubmenuItem("XL model", {"Auto (asks the XL)", "Launch Control XL mk2", "Launch Control XL 3"},
			[m]() { return m->xlForce_.load(std::memory_order_relaxed); },
			[m](int v) { m->xlForce_.store(v, std::memory_order_relaxed); }));
		menu->addChild(createSubmenuItem("XL unit (two of them)", m->xlUnit_.empty() ? "first found" : m->xlUnit_,
			[m](Menu* sub) {
				sub->addChild(createCheckMenuItem("The first found", "", [m]() { return m->xlUnit_.empty(); },
					[m]() { m->xlUnit_.clear(); m->xlRelease(); m->xlFinder_.reset(); m->xlScan_ = 2.f; }));
				std::vector<std::string> units;
				for (const xldev::Pair& p : m->xlListPairs())
					if (std::find(units.begin(), units.end(), p.unit()) == units.end())
						units.push_back(p.unit());
				for (const std::string& u : units)
					sub->addChild(createCheckMenuItem(u, "", [m, u]() { return m->xlUnit_ == u; },
						[m, u]() { m->xlUnit_ = u; m->xlRelease(); m->xlFinder_.reset(); m->xlScan_ = 2.f; }));
			}));
		menu->addChild(createSubmenuItem("XL MIDI input", m->xlIn_.getDeviceName(m->xlIn_.getDeviceId()),
			[m](Menu* sub) { appendMidiMenu(sub, &m->xlIn_); }));
		menu->addChild(createSubmenuItem("XL MIDI output (LEDs)", m->xlOut_.getDeviceName(m->xlOut_.getDeviceId()),
			[m](Menu* sub) { appendMidiMenu(sub, &m->xlOut_); }));
		menu->addChild(createBoolMenuItem("XL second plane latched (a tap of Device)", "",
			[m]() { return m->xlMix_.load(std::memory_order_relaxed); },
			[m](bool v) { m->xlMix_.store(v, std::memory_order_relaxed); }));
		// (lot 0612, xlultime) The mode of the template the XL is on, its LEARNs.
		{
			const int tpl = m->xlTemplate_.load(std::memory_order_relaxed);
			char t[4];
			m->xlTplName(tpl, t, sizeof(t));
			const int mode = m->xlModeShown_.load(std::memory_order_relaxed);
			menu->addChild(createMenuLabel(string::f("XL template %s: mode %d %s", t, mode + 1, xlmode::kModeNames[mode])));
			menu->addChild(createMenuLabel(string::f("XL LEARNs: %d (side Mute = LEARN)", m->xlAssign_.count())));
			menu->addChild(createMenuItem("Clear every XL LEARN", "", [m]() { m->xlClearAsk_.store(true, std::memory_order_release); }));
		}
		menu->addChild(createMenuLabel("No XL on Core: Auto-detect off, no device"));
		menu->addChild(createIndexSubmenuItem("Palette test",
			{"Off", "Page 0 (indices 0-63)", "Page 1 (indices 64-127)"},
			[m]() { return m->paletteTestPage_.load() + 1; },
			[m](int v) { m->paletteTestPage_.store(v - 1); }));
	}
};

std::atomic<PushCore*> PushCore::sPrimary_{nullptr};

Model* modelPushCore = createModel<PushCore, PushCoreWidget>("PushCore");

#ifdef PUSHRACK_APP
#include "AppBridge.inl"
#endif
