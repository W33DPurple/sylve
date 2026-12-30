#pragma once
// Any knob of a machine, by the number the rack's macros give it: its name, where it is
// on the panel, its value from 0 to 1. For the curves of the arrangement and the MIDI
// controllers. UI thread, but for write() and read() (audio thread, no module playing).
#include "../../src/core/AppTouch.hpp"
#include "../../src/core/Instrument.hpp"
#include <string>
#include <vector>

namespace appeng {
struct Setting {
	int32_t key = -1;  // with `how` (core::MacroKind): what Instrument::macroRead / appWrite take
	uint8_t how = 0;
	std::string name;   // "Cutoff"
	std::string where;  // "A · FILTER"
	int steps = 0;      // a list or a switch: its places less one; 0 = it glides
	explicit operator bool() const { return key >= 0; }
	bool same(uint8_t h, int32_t k) const { return how == h && key == k; }
};
// Stored CONTROL lanes. Keys are stable within the session format.
constexpr uint8_t kMixControl = 2;
enum MixKey { SendA = 0, Filter = 4, ReturnA = 9, TrackMute = 13, TrackSolo = 21, MixCount = 29 };
inline Setting mixSetting(int k) {
	if (k < 0 || k >= MixCount) return {};
	Setting s{k, kMixControl, "", "CORE"};
	if (k < Filter) s.name = std::string("Send ") + char('A' + k);
	else if (k < ReturnA) {
		static const char* const names[] = {"Cutoff", "Resonance", "Type", "LFO", "Rate"};
		s.name = std::string("Filter ") + names[k - Filter];
	}
	else if (k < TrackMute) s.name = std::string("Return ") + char('A' + k - ReturnA);
	else {
		s.steps = 1;
		s.name = (k < TrackSolo ? "Mute " : "Solo ") + std::to_string((k - TrackMute) % 8 + 1);
		s.where = "FORET";
	}
	return s;
}
/// Every setting of the machine that can be written, in the order of its panel.
std::vector<Setting> settingsOf(Instrument* i);
/// That one, named. Empty when the machine has it no more.
Setting settingOf(Instrument* i, uint8_t how, int32_t key);
float settingNow(Instrument* i, uint8_t how, int32_t key);  // UI thread: 0..1, < 0 = not there
std::string settingSays(Instrument* i, const Setting& s, float v);  // "63 %", the name of the place of a list
/// A cell of its panel turned (facade::AppLinks::touch): the setting of that autoId, `v` from the units of the
/// table to 0..1. False: nothing the macros reach.
bool settingTurned(Instrument* i, int autoId, float& v, uint8_t& how, int32_t& key);
// audio thread, every module at rest
float settingRead(Instrument* i, uint8_t how, int32_t key);
void settingWrite(Instrument* i, uint8_t how, int32_t key, float v);
}  // namespace appeng
