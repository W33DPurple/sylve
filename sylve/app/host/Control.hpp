#pragma once
// Any MIDI controller: its knobs, faders and buttons (CC messages) turn the settings of the machines, the
// mixer, the macros, the tempo, Play, REC and the scenes, once learnt (the page MIDI, app/ui/Midi.cpp). Kept in
// sylve.json by the kind of machine and its rank: the same in every session. The ports are those of Keys.cpp;
// the Push and the Launch Control XL are not among them.
#include "../engine/AppEngine.hpp"
#include <jansson.h>
#include <cstdint>
#include <string>
#include <vector>

namespace control {
enum Kind : uint8_t { SETTING, LEVEL, PAN, MUTE, SOLO, SEND, MASTER, RETURN, SWING, TEMPO, MACRO, LIVE, PLAY, REC, NEXT, PREVIOUS, KINDS };
/// What the control sends: its place, a turn to the left or to the right (three ways of saying it), 127 while it
/// is pressed, one message a press.
enum Way : uint8_t { ABSOLUTE, TWOS, OFFSET, SIGN, BUTTON, LATCH, WAYS };
const char* wayName(int w);

struct Target {
	Kind kind = SETTING;
	std::string slug;    // of the machine (SETTING to SEND), and which one of that kind, from 0
	int nth = 0;
	int arg = 0;         // the bus of a send or a return, the macro, the LIVE encoder (of the machine shown, whichever it is)
	uint8_t how = 0;     // SETTING: appeng::Setting
	int32_t key = -1;
	std::string name;    // "Cutoff"
	bool same(const Target& t) const { return kind == t.kind && slug == t.slug && nth == t.nth && arg == t.arg && how == t.how && key == t.key; }
};
struct Map {
	std::string device;
	int channel = 0, cc = 0;  // from 0
	Way way = ABSOLUTE;
	Target to;
};
struct Event {
	uint32_t tag = 0;  // the port (tagOf its name)
	uint8_t channel = 0, cc = 0, value = 0;
};
uint32_t tagOf(const std::string& device);

// --- UI thread
void step();                     // each frame, after the arrangement's
bool learning();
void learn(bool on);
void pick(const Target& t);      // as if it had been turned
void pick(int64_t machine, uint8_t how, int32_t key);
void shown(int64_t machine);     // each frame: the machine that has the LIVE controls, -1 = none
void live(int slot);             // LIVE `slot` turned on a panel: LEARN takes it
void eight();                    // LEARN asks for eight knobs, one after the other: LIVE 1 to 8
int asking();                    // which of the eight it waits for, -1 = none
std::string says();              // what LEARN waits for, or did
const std::vector<Map>& maps();
struct View {
	std::string control, target, value;  // "CC 21", "RACINE Cutoff", "63 %"
	bool there = false;                  // its machine is in the session
};
View view(int n);
void way(int n, Way w);
void forget(int n);              // -1: all of them
void load(json_t* a);
json_t* save();

// --- audio thread
appeng::Listener& get();         // after the arrangement, every module at rest
void post(const Event& e);       // Keys.cpp
}  // namespace control
