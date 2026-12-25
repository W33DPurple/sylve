#pragma once
// (réanalyse 4, 2026-11-19) THE GUEST MACHINES. Pure C++17, no Rack header
// (tests/test_invites.cpp).
//
// The owner's decision of 19/11: the small house modules that stay (Chords,
// Turing, Keys, Grain, Keybed, Steps, Chance; Knobs keeps its own rule,
// core/KnobsMachines.hpp) become guests of the nine machines. A guest put
// directly next to FORET, RACINE, CANOPEE, CHANT, ROSEE, BRUME, ORAGE, RECOLTE
// or ECORCE is that machine's guest, with no cable:
//   * it takes no button of the upper row: the machine's button reaches it,
//     then In / Out (Shift + In / Out where the machine uses In / Out) go from
//     the machine to its guests and back, Out forward, In backward; Note on a
//     guest = back to the machine. No new page on the first level of the Push;
//   * its numbering (Instrument::slot) does not move: its mixer channel when it
//     has no cable, the SLOT sources of RECOLTE / BRUME, stay what they were;
//   * Session keeps the column of a guest that has patterns of its own;
//   * Push Core's menu "Twinned synths keep their own button" gives the guests
//     their button back, as it does for the twins (the same row rule:
//     core/TwinRow.hpp, a guest is left out exactly as a twin is).
// The machine on the left first (a guest is put after its machine), then the
// one on the right. Next to anything else (a replica, another guest, nothing),
// a guest keeps its button as before: old patches do not move unless a guest
// sits against one of the nine.
#include "NoteLink.hpp"

#include <cstdint>
#include <cstring>

namespace guests {

/// The machines that take guests (model slugs of plugin.json): fourteen since
/// v3 (ÉPINE, SÈVE, SENTIER and LUCIOLE take none; lot 0812D, menage).
/// (v2-spore) and SPORE; (v2 FRICHE) and FRICHE; (v3) and POLLEN, SOURCE.
constexpr const char* kHosts[] = {"Foret", "Racine", "Canopee", "Chant", "Rosee", "Brume", "Orage", "Recolte", "Ecorce", "Spore",
                                  "Friche",
                                  "Pollen", "Source", "Liane"};  // (v3 POLLEN / SOURCE)
/// The guest machines (Knobs apart: core/KnobsMachines.hpp, Device).
constexpr const char* kGuests[] = {"Chords", "Turing", "Keys", "Grain", "Keybed", "Steps", "Chance"};
/// (19/11) Hidden from the module browser (plugin.json "hidden"): old patches
/// still load them.
constexpr const char* kHidden[] = {"Drums", "Euclid", "Generative", "Motion", "Life", "Loop",
                                   "SlowAcid"};  // (lot1512 surface) its SLOW is in RACINE / SPORE ACID; neither reworked nor a guest
/// (lot 0812D, menage) Hidden too: guests a machine already does (Keys: the
/// keyboard of CHANT, CANOPEE, RACINE, BRUME; Steps: SEVE SEQ; Chance: PROB /
/// RATCH per step). They stay guests (kGuests): an old patch keeps its guest.
// (lot 0812H, modules) Chords too: Core's QUANT on the chord, CANOPEE's
// chords. (Turing stays: its gates, velocity, pulses and its guest play are
// not in SEVE's TURING; Grain: its 32 slices and V/oct + Gate input.)
// (lot1512 surface) The owner, 15/12: only the old modules reworked or serving
// as guests stay in the browser; the guests are shown again (this list is the
// one 0812D / 0812H hid, kept for its history; isHidden no longer reads it).
constexpr const char* kHiddenGuests[] = {"Keys", "Steps", "Chance", "Chords"};
/// (lot 0812D, menage) Hidden twins: the whole engine runs in an ultimate
/// machine with GEN, locks and scenes (the 13 polys / digitals in CANOPEE, the
/// TR-1000 in FORET). Still registered: old patches load them.
constexpr const char* kHiddenTwins[] = {"Juno", "Prophet5", "Jupiter8", "Polysix", "PS3100", "MonoPoly", "Solina",
                                        "JP8000", "NordLead", "Virus", "DX7", "CZ101", "Wave22", "Rhythm"};

template <size_t N>
inline bool inList(const char* const (&list)[N], const char* slug) {
	if (!slug)
		return false;
	for (const char* s : list)
		if (!std::strcmp(s, slug))
			return true;
	return false;
}
inline bool isHost(const char* model) { return inList(kHosts, model); }
inline bool isGuest(const char* model) { return inList(kGuests, model); }
inline bool isHidden(const char* model) {
	return inList(kHidden, model) || inList(kHiddenTwins, model);  // (lot1512 surface) the guests are shown
}

/// A neighbour as Rack's expanders give it: its module id (-1 = none) and its
/// model slug when it is a PushRack module (nullptr otherwise).
struct Side {
	int64_t id = -1;
	const char* model = nullptr;
};

/// The machine a guest of model `self` belongs to: the left-hand neighbour
/// first, then the right. -1 = none (not a guest, or no machine next to it).
inline int64_t hostOf(const char* self, Side left, Side right) {
	if (!isGuest(self))
		return -1;
	if (left.id >= 0 && isHost(left.model))
		return left.id;
	if (right.id >= 0 && isHost(right.model))
		return right.id;
	return -1;
}

/// In / Out on a machine with guests (and twins): where the press goes.
/// `reached[0..n)` are the modules reached from the machine, in rack order;
/// `at` is the index of the one focused (-1 = the machine itself). Out goes
/// forward, In backward, through the machine: machine -> 0 -> 1 -> ... ->
/// machine. Returns the index to focus, -1 = back to the machine. With one
/// reached module, both buttons go there and back (the twin of before).
inline int step(int n, int at, bool forward) {
	if (n <= 0)
		return -1;
	if (at < -1 || at >= n)
		at = -1;
	int places = n + 1;  // the machine is place 0, reached i is place i + 1
	int p = at + 1;
	p = (p + (forward ? 1 : places - 1)) % places;
	return p - 1;
}

/// A Keybed layer of CANOPEE (Canopee.cpp keybedLayer): the notes sounding
/// (`refs[n]` > 0, MIDI numbers, 60 = C4 = 0 V) with the velocity each started
/// with, the lowest first, at most core::kLinkVoices; the other channels'
/// gates down. Returns how many notes sound.
inline int soundingFrame(const uint8_t* refs, const uint8_t* velOf, core::NoteFrame& f) {
	int n = 0;
	for (int note = 0; note < 128 && n < core::kLinkVoices; note++)
		if (refs[note] > 0) {
			f.pitch[n] = (note - 60) / 12.f;
			f.gate[n] = 10.f;
			f.vel[n] = (velOf[note] ? velOf[note] : 100) / 127.f;
			n++;
		}
	for (int i = n; i < core::kLinkVoices; i++)
		f.gate[i] = 0.f;
	f.channels = core::kLinkVoices;
	return n;
}

}  // namespace guests
