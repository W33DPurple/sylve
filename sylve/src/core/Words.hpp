#pragma once
// (corr surface, B3, 14/12) The words of the display: one writing per function on
// the home machines (FORET ... GRAINE), the replicas keeping their silkscreen.
// Pure C++17, no Rack, nothing allocated. A name over an encoder is 8 characters at
// most, 7 in the columns 1, 3, 5, 7 (the left one of a pair of 17: an eighth letter
// glues it to its neighbour, "Echo TimEcho Fbk"); test_corr_surface_pages.
//
// Case (README_charte.md § 1): CAPITALS = a setting common to Core or to every
// machine (the four buses REVERB ECHO GRAINS SHIMMER, INSERT, MIX, MORPH, RATE);
// mixed case = the machine's own setting.
//
// Only the labels change: a param keeps its id and its key (old patches, LIVE pages
// and MOD jacks find it where it was).
#include "SharedFx.hpp"  // (corr2 surface, contract 5) core::sfx::busWord, published by Core (console)

#include <cstddef>
#include <cstdio>
#include <cstring>

namespace core {
namespace words {

// The filter.
constexpr const char* kCutoff = "Cutoff";
constexpr const char* kReso = "Reso";
constexpr const char* kEnvAmt = "Env Amt";  // the filter envelope's amount
constexpr const char* kFAttack = "F Atk";
constexpr const char* kFDecay = "F Decay";
// The amplifier and the machine.
constexpr const char* kAttack = "Attack";
constexpr const char* kDecay = "Decay";
constexpr const char* kRelease = "Release";
constexpr const char* kMaster = "Master";  // the volume of the machine (MACHINE, encoder 1)
constexpr const char* kLevel = "Level";    // the level of a part (a layer, a voice, a source)
constexpr const char* kGlide = "Glide";
constexpr const char* kDrive = "Drive";
constexpr const char* kLfoRate = "LFORate";
// The four buses of Core (guide 18_core: A REVERB, B ECHO, C GRAINS, D SHIMMER).
constexpr const char* kReverb = "REVERB";
constexpr const char* kEcho = "ECHO";
constexpr const char* kGrains = "GRAINS";
constexpr const char* kShimmer = "SHIMMER";
constexpr const char* kBus[4] = {kReverb, kEcho, kGrains, kShimmer};
/// The same, 5 letters at most: after a lane's "1:" ("1:GRAIN").
constexpr const char* kBusShort[4] = {"REV", "ECHO", "GRAIN", "SHIM"};
// The machine's own space (not Core's). Seven letters: a word that may stand in a
// left column ("EchoTim EchoFbk" never glues).
constexpr const char* kOwnRvb = "Own Rvb";
constexpr const char* kOwnEcho = "OwnEcho";
constexpr const char* kEchoTim = "EchoTim";
constexpr const char* kEchoFbk = "EchoFbk";
constexpr const char* kEchoRet = "EchoRet";  // the level of its echo's return
constexpr const char* kRvbRet = "Rvb Ret";   // the level of its reverb's return
// The duck (the same two words on the summary pages and on REVERB/ECHO/DUCK).
constexpr const char* kDuck = "Duck";
constexpr const char* kDuckRel = "DuckRel";
// Pressure.
constexpr const char* kPress = "Press";     // how far the pressure goes
constexpr const char* kPressTo = "Press >";  // what it moves
// Core and the rack.
constexpr const char* kMorph = "MORPH";
constexpr const char* kRate = "RATE";
constexpr const char* kRackNrg = "RackNrg";
constexpr const char* kEnergy = "Energy";
constexpr const char* kAutoStor = "AutoStor";
// GEN (the page PAS:GEN, charter § 1).
constexpr const char* kStyle = "Style";
constexpr const char* kMutate = "Mutate";
constexpr const char* kTarget = "Target";
constexpr const char* kDensity = "Density";
constexpr const char* kLiberte = "Freedom";

// --- (corr2 surface, S7 / G4, contract 5) the buses by their real word -----------------
/// The word of Core's bus `bus` (0 = A) now: its real TYPE ("REVERB", "ECHO"...), as
/// Core's own pages say it (one writing of a bus on every page).
inline const char* busWord(int bus) { return core::sfx::busWord(bus & 3); }
/// The same in `n` letters at most (after a lane's "1:" or a slot's "Sl "): the short
/// word of before for the four words of before ("REV", "ECHO", "GRAIN", "SHIM"), else
/// the word's first letters.
inline void busShort(int bus, int n, char* out, size_t size) {
	const char* w = busWord(bus);
	for (int i = 0; i < 4; i++)
		if (std::strcmp(w, kBus[i]) == 0) {
			std::snprintf(out, size, "%.*s", n, kBusShort[i]);
			return;
		}
	std::snprintf(out, size, "%.*s", n, w);
}
/// A name over an encoder that says one of the four buses by its word of before
/// ("REVERB" ... "SHIMMER", the machines' send pages): the bus's word now; any other
/// name as it is.
inline const char* liveBusName(const char* name) {
	if (!name)
		return name;
	for (int i = 0; i < 4; i++)
		if (std::strcmp(name, kBus[i]) == 0)
			return busWord(i);
	return name;
}
/// (corr2 surface, S2) A name for a column of Core: seven letters at most, so the
/// eighth never glues it to the next block ("CEIL REL" -> "CEILREL", "KILL MID" ->
/// "KILLMID", "PSYCHILL" -> "PSYCHIL"): spaces go first, from the right, then the end.
inline void fit7(char* s) {
	if (!s)
		return;
	size_t n = std::strlen(s);
	while (n > 7) {
		char* sp = std::strrchr(s, ' ');
		if (!sp || sp == s)
			break;
		std::memmove(sp, sp + 1, std::strlen(sp + 1) + 1);
		n--;
	}
	if (n > 7)
		s[7] = 0;
}

/// (corr2 surface, S18 / H3) A machine's name in capitals, as line 4 and the charter
/// write the machines ("Racine" -> "RACINE"), on Session's columns too.
inline void upperName(const char* in, char* out, size_t size) {
	if (!size)
		return;
	size_t i = 0;
	for (; in && in[i] && i + 1 < size; i++)
		out[i] = in[i] >= 'a' && in[i] <= 'z' ? static_cast<char>(in[i] - 'a' + 'A') : in[i];
	out[i] = 0;
}

/// What the pressure moves, in a cell of 8: the hosts write a sentence ("VCF of
/// each voice", "MOD wheel, all notes"); its word, or its first 8 letters.
inline void pressShort(const char* what, char* out, size_t size) {
	if (!size)
		return;
	if (!what || !what[0]) {
		std::snprintf(out, size, "--");
		return;
	}
	if (std::strlen(what) <= 8) {
		std::snprintf(out, size, "%s", what);
		return;
	}
	struct Key {
		const char* in;
		const char* word;
	};
	// The first that the sentence holds wins: the longer keys before the shorter.
	static const Key kKeys[] = {
	    {"AFTERTOUCH", "AftTouch"}, {"MOD wheel", "ModWheel"}, {"MOD lever", "ModLever"}, {"VCF", "VCF"},
	    {"sustain pedal", "Pedal"}, {"swell", "Swell"},         {"vibrato", "Vib Dep"},    {"tremolo", "Trem Dp"},
	    {"mouth", "Mouth"},         {"motor", "Motor"},         {"bellows", "Bellows"},    {"resonator", "Reso"},
	    {"cutoff", "Cutoff"},       {"bends", "Bend"},          {"TOUCH", "Touch"},        {"wheel", "Wheel"},
	};
	for (const Key& k : kKeys)
		if (std::strstr(what, k.in)) {
			std::snprintf(out, size, "%s", k.word);
			return;
		}
	std::snprintf(out, size, "%.8s", what);
}

}  // namespace words
}  // namespace core
