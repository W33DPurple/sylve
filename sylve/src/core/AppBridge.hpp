#pragma once
// What the application (app/) asks of Push Core: the channel of a machine and
// the params of that channel. Included at the end of PushCore.cpp.
#include <rack.hpp>
#include "../machines/clairiere/MouseSets.hpp"

namespace appcore {
struct Channel {
	int index = -1;  // 0..15, -1 = the machine has no channel of Core
	int level = -1, pan = -1, mute = -1, solo = -1;  // params of Core. (voies) `mute`: the machine's own when it shares its channel
	int whole = -1;                                  // (voies) the mute of the channel, all that is there
	int many = 0;                                    // (voies) the machines on it
};
bool isCore(rack::engine::Module* m);
Channel channelOf(rack::engine::Module* core, rack::engine::Module* machine);
// Between audio blocks only. What the next mute boundary will do.
struct MixAhead {
	int64_t tick = -1;
	uint32_t mute = 0, solo = 0, muteOn = 0, soloOn = 0;
	uint64_t cuts = 0, cutsOn = 0;
};
int cutIndex(int param);
void prepareMix(rack::engine::Module*, const MixAhead&);
float masterFilter(rack::engine::Module*, int k, float set = -1.f);
struct CoreParams { int bpm, swing, run, metro, root, mood, master; };
CoreParams coreParams();
// The audio thread reports only hand edits. The window owns the history.
struct MixEdit {
	int param;
	float before, after;
	uint64_t gesture;  // 0 for wheels and controllers without touch
	bool macro = false;  // param is then an index in the rack macros
	bool page = false;  // packed PageAsk, restored on the audio thread
};
void restorePage(rack::engine::Module* core, int key, float v);
bool readMixEdit(rack::engine::Module* core, MixEdit& edit);
uint64_t nextMixGesture();  // UI thread
inline uint64_t pageMixGesture = 0;
void turnMix(rack::engine::Module* core, int param, float value, uint64_t gesture = 0);
int clockOf(rack::engine::Module* core);  // who keeps the time: 0 the application, 1 a MIDI clock it follows, 2 Ableton Link
Channel channelAt(int index);  // the params of that channel, whoever is on it
/// The Push 2 or 3 behind the ports (a trial, off in SETTINGS at first): who it is and how it goes, "" = switched off.
std::string push23Said(rack::engine::Module* core);
void push23Look(rack::engine::Module* core);  // looks for it again, now
/// The mode without a device (push::pretend()): raw bytes, as if its hands had made them.
void push23Message(rack::engine::Module* core, const std::vector<uint8_t>& bytes);
// --- (voies, 28/12) SEVERAL MACHINES ON ONE CHANNEL: one strip (level, sends, EQ, insert, solo) for up to four of
// them. UI thread; `ch` = 0..15. Undo: the caller's (app/ui/Share.hpp has it, and the menu).
constexpr int kOnChannel = 4;
int channelOf(rack::engine::Module* machine);  // -1 = none
/// `ch` -1 = AUTO, a channel of its own. "" = done (its sound goes down, moves and comes back, in 20 ms); else why not, a sentence.
std::string setChannel(rack::engine::Module* machine, int ch);
/// Channels `a` and `b` exchange all they carry: machines, level, pan, mutes, solo, EQ, sends, insert, group, what the
/// scenes keep of them. "" = done, in 20 ms; else why not, a sentence. Done twice, all is as before.
std::string swapChannels(int a, int b);
bool channelByHand(rack::engine::Module* machine);  // put there with setChannel; false: AUTO
int machinesOf(int ch, rack::engine::Module* out[kOnChannel]);  // how many
/// The one the XL plays, whose name the channel shows: it alone plays, or it was opened last. nullptr = nobody.
rack::engine::Module* frontOf(int ch);
/// It is cut: by its own mute, or by its channel's. muteMachine(): it alone; `on` false: heard again, its channel too.
bool machineMuted(rack::engine::Module* machine);
void muteMachine(rack::engine::Module* machine, bool on);
/// The machine on the screen: in front of its channel when several of them play.
void looksAt(rack::engine::Module* machine);
/// Nobody on it: no machine, no cable.
bool channelFree(rack::engine::Module* core, int index);
int sendParam(int bus, int channel);  // of Core: the send A-D of a channel
int returnParam(int bus);
std::string busName(int type);

// --- MIXER: the strip of a channel, 0..15 (clairiere::MouseSet; a place = 0..1 along its travel). UI thread;
// what changes is asked of Core's audio thread.
struct StripLook {
	float peak = 0.f, mean = 0.f;  // volts, after its fader: the peak, falling; the average
	float taken = 0.f;             // dB, what COMP and DUCK take now
	bool self = false, twice = false;  // the key ducks itself; its machine ducks it too
};
StripLook stripLook(rack::engine::Module* core, int channel);
float stripPlace(rack::engine::Module* core, int channel, int set);
float stripHome(int set);  // a new channel's
std::string stripSays(rack::engine::Module* core, int channel, int set);
int stripPositions(int set);  // of a list; 0 = it slides
std::string stripPosition(int set, int position);
void stripPut(rack::engine::Module* core, int channel, int set, float place, bool alone = false);  // `alone`: nothing it leads (Undo)
/// Its insert: "" = none. Its settings, `k` from 0, then "" (-2 = MIX).
std::string insertName(rack::engine::Module* core, int channel);
struct InsertKnob { std::string name, text; float place = 0.f, home = 0.f; int positions = 0; };
InsertKnob insertKnob(rack::engine::Module* core, int channel, int k);
void insertPut(rack::engine::Module* core, int channel, int k, float place);
void insertMenu(rack::engine::Module* core, int channel, rack::ui::Menu* menu);
/// The four buses of the sends (0 = A): what each one is, its seven settings, 1 to 7 (Volume > Device > BUSES). A name
/// empty: nothing there on that type.
struct BusType { int type; std::string name, group; };
std::vector<BusType> busTypes();  // in the order of the Push, OFF first
std::string busWord(int type);    // "REVERB", "ECHO", "PLATE"...
InsertKnob busKnob(rack::engine::Module* core, int bus, int k);
void busPut(rack::engine::Module* core, int bus, int k, float place);  // k = 0: `place` is the number of a type

// --- the Launch Control XL and the rack macros: the XL's page. UI thread; what
// changes is asked of Core's audio thread.
constexpr int kXlModes = 8, kXlControls = 48, kMacros = 8, kMacroTargets = 8;
struct Xl {
	enum State { NONE, ASKING, FOUND, BUSY } state = NONE;
	std::string model, port;
	int mode = 0, plane = 0, pair = 0, base = 0;
	bool learn = false, more = false;  // `more`: channels 9-16 are there
	int picked = -1, learnt = 0;       // the control LEARN gives; how many are learnt
};
Xl xl(rack::engine::Module* core);
const char* xlModeName(int mode);
struct XlCell {
	std::string text;
	bool learnt = false, channel = false;  // `channel`: it plays the machine of its column
};
/// What control `k` does now (rows of 8: 3 of knobs, faders, 2 of buttons);
/// `slug` the machine of its column ("" = none).
XlCell xlCell(rack::engine::Module* core, int k, const std::string& slug);
void xlMode(rack::engine::Module* core, int mode);
void xlPlane(rack::engine::Module* core, int plane);
void xlPair(rack::engine::Module* core, int pair);
void xlBank(rack::engine::Module* core, bool right);
void xlLearn(rack::engine::Module* core, bool on);
void xlPick(rack::engine::Module* core, int control);
void xlForget(rack::engine::Module* core, int control);
void xlForgetAll(rack::engine::Module* core);
void xlSearch(rack::engine::Module* core);  // looks for it again, now
/// The param of `machine` turned with the mouse goes to the control picked.
/// False: that one cannot be learnt.
bool xlTake(rack::engine::Module* core, rack::engine::Module* machine, int param);

struct MacroTarget {
	int index;
	std::string text;
	int64_t module = -1;
	std::string name;
	float depth = 0.f;
};
struct Macro {
	std::string name;
	bool named = false;
	float value = 0.f;
	std::vector<MacroTarget> targets;
};
Macro macro(rack::engine::Module* core, int n);
int macroLearning(rack::engine::Module* core);  // -1 = none
void macroLearn(rack::engine::Module* core, int n);
void macroValue(rack::engine::Module* core, int n, float v, uint64_t gesture = pageMixGesture);
void restoreMacro(rack::engine::Module* core, int n, float v);
void macroName(rack::engine::Module* core, int n, const std::string& name);
void macroClear(rack::engine::Module* core, int n);
void macroRemove(rack::engine::Module* core, int n, int index);
void macroDepth(rack::engine::Module* core, int n, int index, float depth);
enum Take { TAKE_NO, TAKE_DONE, TAKE_FULL };  // FULL: the macro has its 8 settings
Take macroTake(rack::engine::Module* core, int n, rack::engine::Module* machine, int param);
/// A setting that is no param of Rack, by its core::ModTarget::autoId: macro `n` takes it, or (-1) the
/// control picked of the XL. `name`: what the machine calls it.
Take settingTake(rack::engine::Module* core, int n, rack::engine::Module* machine, int setting, std::string& name);

// --- the audio tracks of the arrangement (app/engine/AudioTracks.cpp): their sound goes into the channels of
// Core, any of the sixteen, on top of what is there. Written between two quanta, no module playing.
struct AudioIn {
	std::atomic<const rack::engine::Module*> core{nullptr};  // (this one and `on`: read by the window too)
	std::atomic<uint32_t> on{0};  // a bit a channel: a track is on it, silent or not
	int64_t frame = -1;  // of the first sample
	int n = 0;
	alignas(32) float l[16][64], r[16][64];  // volts
};
inline AudioIn audioIn;
inline bool audioFed(const rack::engine::Module* core, int channel) {
	return ((audioIn.on.load(std::memory_order_relaxed) >> channel) & 1u) && audioIn.core.load(std::memory_order_relaxed) == core;
}
inline void audioAdd(const rack::engine::Module* core, int channel, int64_t frame, float& l, float& r) {
	if (!audioFed(core, channel)) return;
	const int64_t k = frame - audioIn.frame;
	if (k >= 0 && k < audioIn.n) l += audioIn.l[channel][k], r += audioIn.r[channel][k];
}

// --- the arrangement (app/engine/Arrangement.cpp). Audio thread, no module playing.
float macroNow(rack::engine::Module* core, int n);
enum ArrangeOp { ARR_SCENE, ARR_MACRO, ARR_PLAYS };
/// A rack scene (`v` > 0: on the bar), the value of a macro (no Undo), the
/// arrangement plays or not (the chains of the rack, SENTIER and the Push's ARRANGE wait).
bool arrange(rack::engine::Module* core, ArrangeOp op, int a, float v = 0.f);

// --- the page of SESSION. UI thread; the scenes are 0..31, Undo is that of the Session page of the Push.
enum SceneOp { SCENE_COPY, SCENE_ROW, SCENE_EMPTY };
/// SCENE_COPY: `from` over `n`. SCENE_ROW: every machine back to the pattern of its row. SCENE_EMPTY: nobody plays in it.
bool sceneChange(SceneOp op, int n, int from = -1);
/// What a hand asks on the page itself (res/pages/session.js), of scene `a`; `key`: a column of the page (session::Column::key).
enum SceneTell : uint8_t {
	TELL_LAUNCH,    // the whole rack goes to it, as its button
	TELL_PATTERN,   // column `key` goes to pattern `b`, -1 = it stops
	TELL_STOP,      // everybody stops
	TELL_KEEP,      // the scene = what plays now (Duplicate + scene)
	TELL_RELOAD,    // as stored by hand (Select + scene)
	TELL_DERIVE,    // scene `b` = this one as role `v`
	TELL_CELL,      // what it asks of column `key`: pattern `b`, session::kSameRow, session::kNothing
	TELL_COPY,      // column `key`: its pattern `a` into `b`
	TELL_CLEAR,     // column `key`: its pattern `a` emptied
	TELL_NAME,      // `text`
	TELL_ROLE,      // named for role `b`, -1 = no name
	TELL_ROOT, TELL_MOOD, TELL_RAMP, TELL_BPM, TELL_METER,  // `v` (scenemood::SceneMood); TELL_ROOT and TELL_METER -1, TELL_BPM 0 = as it is
	TELL_TEMPO_NOW,  // it brings the tempo of now
	TELL_MUTES,     // `v`: it keeps the mutes of now, or none
	TELL_NEXT,      // the scene it chains to, -1 none, 32 = any of the chain
	TELL_TIMES, TELL_ELSE, TELL_CHANCE, TELL_PASS,  // `b`; TELL_PASS: the bars of a pass, of all of them
	TELL_ON_BAR, TELL_MUTES_BACK, TELL_FX_BACK, TELL_SOFT,  // `b`: on or off, for all of them
	TELL_FADE, TELL_FADE_END,  // the crossfader towards it: `v` 0..1, then let go
	TELL_PAGE,      // the page of scenes shown, `b` 0..3
};
bool sceneTell(SceneTell what, int a, int b = 0, float v = 0.f, int64_t key = -1, const char* text = "");
/// The scenes now: the one that plays, the one that waits (-1 none), the page shown, the switches, the crossfader (`to` -1: at rest).
struct RackNow {
	int plays = -1, waits = -1, page = 0;
	bool onBar = true, mutesBack = true, fxBack = true, soft = true;
	int to = -1;
	float fade = 0.f;
};
RackNow rackNow();
rack::engine::Module* theCore();
/// The sets of the rack (Documents, PushRack/sets): those there are.
struct RackSet {
	int slot = 0;
	std::string name, info;
	bool plays = false;
};
std::vector<RackSet> rackSets();
int rackSetKeep();  // the whole rack into the first free one: its number from 1; 0 = no room, or one is still being written
bool rackSetGo(int slot);  // plays it, on "A Set Lands"
}  // namespace appcore
