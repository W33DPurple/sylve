#pragma once
// (lot 0612, lcxl2) The LAUNCH CONTROL XL as a table of TRANSITION and PLAY:
// the three knobs of a column play the MACHINE heard on that channel of Push
// Core (its fader stays the channel's level, its buttons MUTE / SOLO). Pure
// C++17, no Rack header (tests/test_launch_xl.cpp).
//
// One line a machine (its model slug), three knobs: top, middle, bottom. The
// rule of the choices: what moves the sound live (filter, energy, drive,
// morph, space), never the mix (the fader and Core's console have it):
//   top     the colour  (a filter, a drive, a tone)
//   middle  the energy  (ENERGY, the morph, the drive)
//   bottom  the space or the movement (echo, reverb, glide, chaos)
// RACINE and SPORE: their sound edited (A or B, In / Out at the Push) moves,
// as the first page of the Push's encoders. CANOPEE, POLLEN, SOURCE: their
// targets are no Rack params; the machine gives them (Instrument::xlOwnTarget).
// The replicas: the first encoders of their Note page, which never change.
//
// The ids of the Rack params never move (saved in the patches); the test
// checks them and their names against the tables of the machines.
#include <atomic>
#include <cstdint>
#include <cstring>

namespace xlplay {

constexpr int kKnobs = 3;

/// How a knob reaches the machine.
enum How : uint8_t {
	NONE = 0,
	PARAM,    // a Rack param of the module (target = its id)
	SOUND,    // a Rack param of sound A (RACINE, SPORE): the sound edited (Instrument::xlSoundParam)
	ENCODER,  // what encoder `target` of the machine turns (its autoTarget, always the same there)
	OWN,      // the machine's own target (Instrument::xlOwnTarget)
};

struct Knob {
	uint8_t how = NONE;
	int16_t target = -1;
	const char* label = "";  // <= 8 characters, Core's display
};
struct Machine {
	const char* model;  // its model slug in plugin.json
	const char* name;   // for the guide and the display
	Knob k[kKnobs];
};

constexpr Knob P(int id, const char* l) { return {PARAM, static_cast<int16_t>(id), l}; }
constexpr Knob S(int id, const char* l) { return {SOUND, static_cast<int16_t>(id), l}; }
constexpr Knob E(int enc, const char* l) { return {ENCODER, static_cast<int16_t>(enc), l}; }
constexpr Knob O(int n, const char* l) { return {OWN, static_cast<int16_t>(n), l}; }

constexpr Machine kMachines[] = {
	// --- the machines of the house -------------------------------------------------
	// RACINE: imposed. Cutoff, Reso, Env Amt of the sound edited (A or B): the
	// touch strip does A<>B, so the knob follows what the Push edits.
	{"Racine", "RACINE", {S(0, "Cutoff"), S(1, "Reso"), S(2, "Env Amt")}},
	// FORET: no filter of the whole kit; TAPE (the saturation of its bus) is
	// its drive, ENERGY (106) the strip, GLUE the compressor of its bus.
	{"Foret", "FORET", {P(397, "Drive"), P(106, "Energy"), P(396, "Glue")}},
	// CANOPEE and the two made of it: the layer edited (its Cutoff, its own
	// reverb), the morph A -> B of the strip.
	{"Canopee", "CANOPEE", {O(0, "Cutoff"), O(1, "Morph"), O(2, "Own Rvb")}},
	{"Pollen", "POLLEN", {O(0, "Cutoff"), O(1, "Morph"), O(2, "Own Rvb")}},
	{"Source", "SOURCE", {O(0, "Cutoff"), O(1, "Morph"), O(2, "Own Rvb")}},
	// ROSEE: the weather (the strip), the repeats of its echo, the decay of its reverb.
	{"Rosee", "ROSEE", {P(528, "Energy"), P(538, "EchoFbk"), P(544, "RvDecay")}},
	// BRUME and FRICHE (one module): the breath (the strip), the tape echo, the
	// reverb (its top = infinite).
	{"Brume", "BRUME", {P(179, "Breath"), P(189, "EchoFbk"), P(184, "Rv Decay")}},
	{"Friche", "FRICHE", {P(179, "Breath"), P(189, "EchoFbk"), P(184, "Rv Decay")}},
	// ORAGE: THE transition: Color (the DJ filter), Echo (the throw), Tension.
	{"Orage", "ORAGE", {P(408, "Color"), P(409, "Echo"), P(192, "Tension")}},
	// RECOLTE: the sweep (a filter on its whole output), its reverb, the stutter.
	{"Recolte", "RECOLTE", {P(70, "Sweep"), P(65, "MstRvb"), P(67, "Stutter")}},
	// CHANT: its energy (density, brightness), the legato, the glide.
	{"Chant", "CHANT", {P(23, "Energy"), P(4, "Legato"), P(18, "Glide")}},
	// SPORE (a lead): Cutoff and Drive of the sound edited, its space.
	{"Spore", "SPORE", {S(0, "Cutoff"), S(5, "Drive"), P(110, "Space")}},
	// LIANE: its filter, its energy, its chaos.
	{"Liane", "LIANE", {P(90, "Cutoff"), P(104, "Energy"), P(82, "Chaos")}},
	// EPINE: the tone of every pad, the energy, the echo in its space.
	{"Epine", "EPINE", {P(5, "Tone"), P(26, "Energy"), P(15, "Echo")}},
	// (lot 1212) GRAINE: the filter of the slot chosen (Note's encoders 4, 5), the energy.
	{"Graine", "GRAINE", {O(0, "Cutoff"), O(1, "Reso"), P(7, "Energy")}},
	// LISIERE: the track selected, whatever the page shows (corrmod: its encoders of Note
	// were read, that had no target).
	{"Lisiere", "LISIERE", {O(0, "Cutoff"), O(1, "Reso"), O(2, "FX MIX")}},
	// CONFLUENCE: the crossfader, the filters of the decks A and B (Confluence.cpp checks the numbers).
	{"Decks", "CONFLUENCE", {P(100, "X-Fade"), P(14, "Filt A"), P(37, "Filt B")}},
	// (corrmod) ATELIER: its first filter, the dose of its effects.
	{"Atelier", "ATELIER", {O(0, "Cutoff"), O(1, "Reso"), O(2, "FX MIX")}},

	// --- the replicas: the first encoders of Note -----------------------------------
	{"Mini", "MINIMOOG", {E(0, "Cutoff"), E(1, "Emphasis"), E(2, "Contour")}},
	{"Juno", "JUNO-106", {E(0, "VCF Freq"), E(1, "Res"), E(2, "Env")}},
	{"Polysix", "POLYSIX", {E(0, "Cutoff"), E(1, "Reso"), E(2, "EG Int")}},
	{"SH101", "SH-101", {E(0, "Cutoff"), E(1, "Reso"), E(2, "Env")}},
	{"MS20", "MS-20", {E(2, "LP Cut"), E(3, "LP Peak"), E(4, "LP EG2")}},
	{"SEM", "SEM", {E(0, "Cutoff"), E(1, "Reso"), E(3, "VCF Mod")}},
	{"ProOne", "PRO-ONE", {E(0, "Cutoff"), E(1, "Reso"), E(2, "Env Amt")}},
	{"Taurus", "TAURUS", {E(0, "Cut-off"), E(1, "Emphasis"), E(2, "Contour")}},
	{"Virus", "VIRUS B", {E(0, "Cutoff"), E(1, "Reso"), E(2, "Env Amt")}},
	{"NordLead", "NORDLEAD", {E(0, "Freq"), E(1, "Reso"), E(2, "Env Amt")}},
	{"MonoPoly", "MONOPOLY", {E(0, "Cutoff"), E(1, "Reso"), E(2, "EG Int")}},
	{"Prophet5", "PROPHET5", {E(0, "Cutoff"), E(1, "Reso"), E(2, "Env Amt")}},
	{"Jupiter8", "JUPITER8", {E(0, "Cutoff"), E(1, "Reso"), E(2, "VCF Env")}},
	{"JP8000", "JP-8000", {E(0, "Cutoff"), E(1, "Reso"), E(2, "Flt Env")}},
	{"ARP2600", "ARP 2600", {E(0, "Cutoff"), E(1, "Reso"), E(2, "Env Amt")}},
	{"Odyssey", "ODYSSEY", {E(0, "VCF Freq"), E(1, "Reso"), E(2, "VCF Env")}},
	{"Wasp", "WASP", {E(0, "Freq"), E(1, "Q"), E(3, "Env>Flt")}},
	{"Acid", "TB-303", {E(1, "Cutoff"), E(2, "Reso"), E(3, "Env Mod")}},
	// (lot 0812B, A20) The Easel had no line: its column did nothing. Timbre
	// (the colour), Mod Indx (the FM, its energy), Decay (the movement).
	{"Easel", "EASEL", {E(1, "Timbre"), E(4, "ModIndx"), E(6, "Decay")}},
	// (corr surface, B17 / T7) The machines that sound and had no line: three
	// encoders of their Note page (the colour, the energy, the space or movement).
	{"DX7", "DX7", {E(7, "Fdback"), E(1, "OP2"), E(5, "OP6")}},
	{"CZ101", "CZ-101", {E(1, "DCW Lv1"), E(3, "DCW Lv2"), E(5, "DCA Rt2")}},
	{"Wave22", "PPG WAVE", {E(3, "Cutoff"), E(1, "Env>Wav"), E(4, "Emphasis")}},
	{"PS3100", "PS-3100", {E(0, "Cutoff"), E(1, "Peak"), E(6, "MG2Freq")}},
	{"Rhythm", "TR-1000", {E(5, "Cutoff"), E(1, "Decay"), E(7, "Reverb")}},
	{"Solina", "SOLINA", {E(1, "Cresc"), E(2, "Sustain"), E(0, "BassVol")}},
	{"Drums", "DRUMS", {E(2, "Tone"), E(3, "Drive"), E(1, "Decay")}},
	{"Grain", "GRAIN", {E(6, "Tone"), E(4, "Density"), E(7, "Space")}},
	{"Keybed", "KEYBED", {E(2, "Tone"), E(0, "Attack"), E(7, "Space")}},
	// (corr2 surface, S17 / G51) The two rhythm boxes had no line: the colour (Balance /
	// the accent), the energy (Variation / the hi-hat), the movement (Accent / the scale).
	{"CR78", "CR-78", {E(3, "Balance"), E(0, "Variatn"), E(7, "Accent")}},
	{"TR606", "TR-606", {E(0, "Accent"), E(5, "Hihat"), E(6, "Scale")}},
};
constexpr int kCount = static_cast<int>(sizeof(kMachines) / sizeof(kMachines[0]));

/// The line of model `slug`, -1 = none (the knobs of its column do nothing).
inline int find(const char* slug) {
	if (!slug)
		return -1;
	for (int i = 0; i < kCount; i++)
		if (!std::strcmp(kMachines[i].model, slug))
			return i;
	return -1;
}
inline const Machine* at(int i) { return i >= 0 && i < kCount ? &kMachines[i] : nullptr; }
inline const char* label(int i, int knob) {
	const Machine* m = at(i);
	return m && knob >= 0 && knob < kKnobs ? m->k[knob].label : "";
}

/// Push Core has a Launch Control XL open (its primary Core writes it): only
/// then do the machines publish the values of their three knobs.
inline std::atomic<bool>& live() {
	static std::atomic<bool> on{false};
	return on;
}

}  // namespace xlplay
