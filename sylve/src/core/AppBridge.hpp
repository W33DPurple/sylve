#pragma once
// What the application (app/) asks of Push Core: the channel of a machine and
// the params of that channel. Included at the end of PushCore.cpp.
#include <rack.hpp>

namespace appcore {
struct Channel {
	int index = -1;  // 0..15, -1 = the machine has no channel of Core
	int level = -1, pan = -1, mute = -1, solo = -1;  // params of Core
};
bool isCore(rack::engine::Module* m);
Channel channelOf(rack::engine::Module* core, rack::engine::Module* machine);
struct CoreParams { int bpm, swing, run, metro, root, mood, master; };
CoreParams coreParams();
int clockOf(rack::engine::Module* core);  // who keeps the time: 0 the application, 1 a MIDI clock it follows, 2 Ableton Link
Channel channelAt(int index);  // the params of that channel, whoever is on it
/// The Push 2 or 3 behind the ports (a trial, off in SETTINGS at first): who it is and how it goes, "" = switched off.
std::string push23Said(rack::engine::Module* core);
void push23Look(rack::engine::Module* core);  // looks for it again, now
/// The mode without a device (push::pretend()): raw bytes, as if its hands had made them.
void push23Message(rack::engine::Module* core, const std::vector<uint8_t>& bytes);
/// Nobody on it: no machine, no cable.
bool channelFree(rack::engine::Module* core, int index);
int sendParam(int bus, int channel);  // of Core: the send A-D of a channel
int returnParam(int bus);
std::string busName(int type);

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
void macroValue(rack::engine::Module* core, int n, float v);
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
	const rack::engine::Module* core = nullptr;
	uint32_t on = 0;     // a bit a channel: a track is on it, silent or not
	int64_t frame = -1;  // of the first sample
	int n = 0;
	alignas(32) float l[16][64], r[16][64];  // volts
};
inline AudioIn audioIn;
inline bool audioFed(const rack::engine::Module* core, int channel) { return ((audioIn.on >> channel) & 1u) && audioIn.core == core; }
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
}  // namespace appcore
