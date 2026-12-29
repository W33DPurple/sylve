#pragma once
// (2026-11-18, lot SONS4, cordes) PIANO, PLUCK and MALLET as CANOPEE engines:
// a canopee::Host each, as the replicas' (params by id, a first page, Device
// pages, factory sounds, the common page, the MOD wheel, the pressure, the
// bend), without a surface of their own: their params are the engines'.
// The engines themselves: Piano.hpp, Pluck.hpp, Mallet.hpp (pure C++17).
//
// The same model as the hosts of the bowed strings and the winds (lot SONS3
// acoustique, AcousticHosts.hpp): Hosts.hpp includes this file after the
// replicas and declares makePianoHost / makePluckHost / makeMalletHost;
// Common.hpp, Library.hpp and PushCanopee.hpp have a line each (RAPPORT_SONS4.md,
// "A faire a la fusion"). Nothing here supposes a number for these engines:
// `engine` is what makeHost() was asked for. (For the merge: CordesHost and
// ParamDef are the same idea as AcousticHost and phys::ParamDef, written apart
// because the two lots ran side by side; they can become one.)
//
// The factory sounds: one per instrument of each engine (its MODEL, which
// GEN's DRAW reaches through them; drawNatives then moves the continuous
// settings around them), and a few of the classic sounds of each.
#include "Hosts.hpp"
#include "Piano.hpp"
#include "Pluck.hpp"
#include "Mallet.hpp"

namespace canopee {

namespace cordes {

enum Kind { KIND_DIAL, KIND_BIPOLAR, KIND_PERCENT, KIND_SWITCH, KIND_NUMBER };
/// A param of an engine: its name (8 characters at most), range, default,
/// whole positions, their names, how a Device page shows it.
struct ParamDef {
	const char* name;
	float lo, hi, def;
	bool stepped;
	const char* steps;
	int kind;
};
/// A factory sound: every param (`N` of them).
template <int N>
struct Sound {
	const char* name;
	float v[N];
};

// --- PIANO ----------------------------------------------------------------------------------
namespace pn = piano;
constexpr ParamDef kPianoParams[pn::PP_COUNT] = {
	{"Piano", 0.f, 1.f, 0.f, true, "GRAND|UPRIGHT", KIND_SWITCH},
	{"Hardness", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Vel Sens", 0.f, 1.f, 0.75f, false, nullptr, KIND_DIAL},
	{"Unison", 0.f, 1.f, 0.25f, false, nullptr, KIND_DIAL},
	{"Stretch", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Decay", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Release", 0.f, 1.f, 0.35f, false, nullptr, KIND_DIAL},
	{"Tone", 0.f, 1.f, 0.55f, false, nullptr, KIND_DIAL},
	{"Lid", 0.f, 1.f, 0.7f, false, nullptr, KIND_DIAL},
	{"Felt", 0.f, 1.f, 0.f, false, nullptr, KIND_DIAL},
	{"Prepare", 0.f, 1.f, 0.f, false, nullptr, KIND_DIAL},
	{"Prep Pos", 0.f, 1.f, 0.3f, false, nullptr, KIND_DIAL},
	{"Pedal", 0.f, 1.f, 0.f, false, nullptr, KIND_DIAL},
	{"Press", 0.f, 1.f, 0.f, true, "OFF|PEDAL", KIND_SWITCH},
	{"Resonanc", 0.f, 1.f, 0.4f, false, nullptr, KIND_DIAL},
	{"Noise", 0.f, 1.f, 0.4f, false, nullptr, KIND_DIAL},
	{"Width", 0.f, 1.f, 0.6f, false, nullptr, KIND_DIAL},
	{"Tune", 0.f, 1.f, 0.5f, false, nullptr, KIND_BIPOLAR},
	{"Volume", 0.f, 2.f, 1.f, false, nullptr, KIND_DIAL},
};
constexpr int kPianoPages = 4;
constexpr const char* kPianoPageNames[kPianoPages] = {"HAMMER", "STRINGS", "DAMPERS", "BOARD"};
constexpr int kPianoFirst[push::kEncoders] = {pn::PP_HARDNESS, pn::PP_TONE, pn::PP_DECAY, pn::PP_RELEASE,
                                              pn::PP_LID, pn::PP_FELT, pn::PP_DETUNE, pn::PP_PEDAL};
constexpr int kPianoPageIds[kPianoPages][push::kEncoders] = {
	{pn::PP_HARDNESS, pn::PP_VELOCITY, pn::PP_FELT, pn::PP_NOISE, -1, -1, -1, -1},
	{pn::PP_MODEL, pn::PP_DETUNE, pn::PP_STRETCH, pn::PP_DECAY, pn::PP_TONE, pn::PP_PREPARE, pn::PP_PREPPOS, pn::PP_TUNE},
	{pn::PP_RELEASE, pn::PP_PEDAL, pn::PP_PRESSPED, pn::PP_RESONANCE, -1, -1, -1, -1},
	{pn::PP_LID, pn::PP_WIDTH, pn::PP_LEVEL, -1, -1, -1, -1, -1},
};
// Model Hard Vel Unison Stretch Decay Release Tone Lid Felt Prepare PrepPos Pedal Press Reso Noise Width Tune Volume
using PianoSound = Sound<pn::PP_COUNT>;
constexpr PianoSound kPianoSounds[] = {
	{"Concert Grand", {0, .50f, .75f, .25f, .50f, .50f, .35f, .55f, .70f, 0, 0, .3f, 0, 0, .40f, .35f, .60f, .5f, 1}},
	{"Bright Pop", {0, .75f, .65f, .30f, .50f, .45f, .30f, .75f, 1.f, 0, 0, .3f, 0, 0, .30f, .30f, .70f, .5f, 1}},
	{"Felt Piano", {1, .25f, .60f, .30f, .50f, .55f, .50f, .30f, .40f, .80f, 0, .3f, .3f, 0, .60f, .75f, .50f, .5f, 1}},
	{"Upright", {1, .50f, .75f, .30f, .55f, .50f, .35f, .50f, .50f, 0, 0, .3f, 0, 0, .35f, .50f, .40f, .5f, 1}},
	{"Honky Tonk", {1, .60f, .70f, .85f, .60f, .45f, .30f, .60f, .60f, 0, 0, .3f, 0, 0, .30f, .45f, .50f, .5f, 1}},
	{"House Piano", {0, .85f, .50f, .35f, .50f, .35f, .25f, .80f, 1.f, 0, 0, .3f, 0, 0, .20f, .20f, .80f, .5f, 1}},
	{"Lo-Fi Upright", {1, .35f, .60f, .45f, .60f, .40f, .40f, .30f, .25f, .35f, 0, .3f, 0, 0, .30f, .70f, .35f, .5f, 1}},
	{"Prepared", {0, .60f, .75f, .20f, .50f, .50f, .35f, .60f, .70f, 0, .70f, .35f, 0, 0, .20f, .40f, .60f, .5f, 1}},
};
constexpr int kPianoSoundCount = static_cast<int>(sizeof(kPianoSounds) / sizeof(kPianoSounds[0]));

// --- PLUCK ----------------------------------------------------------------------------------
namespace pk = pluck;
constexpr ParamDef kPluckParams[pk::PL_COUNT] = {
	{"Instrum", 0.f, static_cast<float>(pk::M_COUNT - 1), 0.f, true, pk::kModelSteps, KIND_SWITCH},
	{"Pick", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Position", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Tone", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Decay", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Damp", 0.f, 1.f, 0.f, false, nullptr, KIND_DIAL},
	{"Release", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Body", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Course", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Unison", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Jawari", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Sympa", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Bend", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Slide", 0.f, 1.f, 0.f, false, nullptr, KIND_DIAL},
	{"Pickup", 0.f, static_cast<float>(pk::PU_COUNT - 1), static_cast<float>(pk::PU_BRIDGE), true, pk::kPickupSteps, KIND_SWITCH},
	{"Vel Sens", 0.f, 1.f, 0.7f, false, nullptr, KIND_DIAL},
	{"Width", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Tune", 0.f, 1.f, 0.5f, false, nullptr, KIND_BIPOLAR},
	{"Volume", 0.f, 2.f, 1.f, false, nullptr, KIND_DIAL},
	{"Ornament", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
};
constexpr int kPluckPages = 4;
constexpr const char* kPluckPageNames[kPluckPages] = {"PLUCK", "STRING", "HAND", "BODY"};
constexpr int kPluckFirst[push::kEncoders] = {pk::PL_MODEL, pk::PL_PICK, pk::PL_POSITION, pk::PL_TONE,
                                              pk::PL_DECAY, pk::PL_DAMP, pk::PL_BODY, pk::PL_BEND};
constexpr int kPluckPageIds[kPluckPages][push::kEncoders] = {
	{pk::PL_MODEL, pk::PL_PICK, pk::PL_POSITION, pk::PL_VELOCITY, -1, -1, -1, -1},
	{pk::PL_TONE, pk::PL_DECAY, pk::PL_COURSE, pk::PL_DETUNE, pk::PL_JAWARI, pk::PL_TUNE, -1, -1},
	{pk::PL_DAMP, pk::PL_RELEASE, pk::PL_BEND, pk::PL_SLIDE, pk::PL_ORNAMENT, -1, -1, -1},
	{pk::PL_BODY, pk::PL_PICKUP, pk::PL_SYMPA, pk::PL_WIDTH, pk::PL_LEVEL, -1, -1, -1},
};
// Model Pick Pos Tone Decay Damp Release Body Course Unison Jawari Sympa Bend Slide Pickup Vel Width Tune Volume Ornament
using PluckSound = Sound<pk::PL_COUNT>;
constexpr PluckSound kPluckSounds[] = {
	{"Nylon Guitar", {pk::M_NYLON, .45f, .5f, .5f, .5f, 0, .5f, .55f, .5f, .5f, .5f, .5f, .5f, 0, 2, .7f, .5f, .5f, 1, .5f}},
	{"Steel Guitar", {pk::M_STEEL, .55f, .5f, .5f, .5f, 0, .5f, .5f, .5f, .5f, .5f, .5f, .5f, 0, 2, .7f, .5f, .5f, 1, .5f}},
	{"Twelve String", {pk::M_STEEL, .55f, .5f, .55f, .5f, 0, .5f, .5f, .95f, .35f, .5f, .5f, .5f, 0, 2, .7f, .6f, .5f, 1, .5f}},
	{"Clean Electric", {pk::M_ELEC, .5f, .5f, .5f, .55f, 0, .5f, .4f, .5f, .5f, .5f, .5f, .5f, 0, pk::PU_NECK, .7f, .5f, .5f, 1, .5f}},
	{"Funk Mute", {pk::M_ELEC, .8f, .4f, .6f, .5f, .6f, .3f, .5f, .5f, .5f, .5f, .5f, .2f, 0, pk::PU_MID, .75f, .4f, .5f, 1, .5f}},
	{"Concert Harp", {pk::M_HARP, .35f, .5f, .5f, .55f, 0, .55f, .55f, .5f, .5f, .5f, .5f, .3f, 0, 2, .7f, .7f, .5f, 1, .5f}},
	{"Clavinet", {pk::M_CLAV, .6f, .5f, .55f, .5f, 0, .5f, .55f, .5f, .5f, .5f, .5f, .3f, 0, pk::PU_BOTH, .8f, .4f, .5f, 1, .5f}},
	{"Harpsichord", {pk::M_HARPSI, .6f, .5f, .5f, .5f, 0, .5f, .5f, .5f, .5f, .5f, .5f, 0, 0, 2, .3f, .6f, .5f, 1, .5f}},
	{"Sitar", {pk::M_SITAR, .6f, .5f, .5f, .55f, 0, .55f, .5f, .5f, .5f, .5f, .5f, .5f, 0, 2, .7f, .5f, .5f, 1, .5f}},
	{"Oud", {pk::M_OUD, .55f, .5f, .45f, .5f, 0, .5f, .55f, .5f, .5f, .5f, .5f, .5f, .1f, 2, .7f, .5f, .5f, 1, .5f}},
	{"Koto", {pk::M_KOTO, .55f, .5f, .5f, .5f, 0, .55f, .5f, .5f, .5f, .5f, .5f, .5f, 0, 2, .7f, .6f, .5f, 1, .5f}},
	{"Banjo", {pk::M_BANJO, .6f, .5f, .5f, .5f, 0, .5f, .5f, .5f, .5f, .5f, .5f, .4f, 0, 2, .7f, .5f, .5f, 1, .5f}},
	// (2026-12-25) the struck courses; the pressure rolls the hammers
	{"Hammer Dulcimer", {pk::M_DULCIMER, .5f, .5f, .5f, .5f, 0, .5f, .5f, .5f, .4f, .5f, .5f, .5f, 0, 2, .7f, .7f, .5f, 1, .5f}},
	{"Cimbalom", {pk::M_CIMBALOM, .55f, .5f, .5f, .5f, 0, .6f, .55f, .5f, .35f, .5f, .5f, .5f, 0, 2, .8f, .6f, .5f, 1, .5f}},
	// (2026-12-25, moteurs 5) the strings of the world; the last number is what the hand adds
	{"Kora", {pk::M_KORA, .5f, .5f, .5f, .5f, 0, .5f, .55f, .5f, .5f, .5f, .5f, .5f, 0, 2, .7f, .7f, .5f, 1, .35f}},
	{"Guzheng", {pk::M_GUZHENG, .55f, .5f, .5f, .5f, 0, .55f, .5f, .5f, .5f, .5f, .5f, .5f, 0, 2, .75f, .6f, .5f, 1, .5f}},
	{"Pipa", {pk::M_PIPA, .6f, .5f, .5f, .5f, 0, .5f, .55f, .5f, .5f, .5f, .5f, .5f, 0, 2, .75f, .4f, .5f, 1, .6f}},
	{"Shamisen", {pk::M_SHAMISEN, .6f, .5f, .5f, .5f, 0, .5f, .55f, .5f, .5f, .5f, .5f, .5f, 0, 2, .8f, .4f, .5f, 1, .55f}},
	{"Santur", {pk::M_SANTUR, .55f, .5f, .5f, .5f, 0, .5f, .5f, .5f, .5f, .5f, .5f, .5f, 0, 2, .75f, .7f, .5f, 1, .5f}},
	{"Bouzouki", {pk::M_BOUZOUKI, .55f, .5f, .5f, .5f, 0, .5f, .5f, .5f, .45f, .5f, .5f, .5f, 0, 2, .7f, .5f, .5f, 1, .5f}},
	{"Mandolin", {pk::M_MANDOLIN, .55f, .5f, .5f, .5f, 0, .5f, .55f, .5f, .5f, .5f, .5f, .5f, 0, 2, .7f, .5f, .5f, 1, .6f}},
	{"Saz", {pk::M_SAZ, .5f, .5f, .5f, .5f, 0, .5f, .55f, .5f, .4f, .5f, .5f, .5f, 0, 2, .75f, .5f, .5f, 1, .4f}},
};
constexpr int kPluckSoundCount = static_cast<int>(sizeof(kPluckSounds) / sizeof(kPluckSounds[0]));

// --- MALLET ---------------------------------------------------------------------------------
namespace ml = mallet;
constexpr ParamDef kMalletParams[ml::MP_COUNT] = {
	{"Instrum", 0.f, static_cast<float>(ml::M_COUNT - 1), 0.f, true, ml::kModelSteps, KIND_SWITCH},
	{"Hardness", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Position", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Decay", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Bright", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Tube", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Spread", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Release", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Pedal", 0.f, 2.f, 0.f, true, "OFF|ON|PRESS", KIND_SWITCH},
	{"Trem Rt", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Trem Dp", 0.f, 1.f, 0.f, false, nullptr, KIND_DIAL},
	{"Trem Syn", 0.f, 4.f, 0.f, true, ml::kSyncSteps, KIND_SWITCH},
	{"Noise", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Vel Sens", 0.f, 1.f, 0.7f, false, nullptr, KIND_DIAL},
	{"Width", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Tune", 0.f, 1.f, 0.5f, false, nullptr, KIND_BIPOLAR},
	{"Volume", 0.f, 2.f, 1.f, false, nullptr, KIND_DIAL},
	{"Buzz", 0.f, 1.f, 0.f, false, nullptr, KIND_DIAL},  // (lot 0312) the mbira's caps
};
constexpr int kMalletPages = 4;
constexpr const char* kMalletPageNames[kMalletPages] = {"MALLET", "BAR", "DAMPERS", "MOTOR"};
constexpr int kMalletFirst[push::kEncoders] = {ml::MP_MODEL, ml::MP_HARDNESS, ml::MP_POSITION, ml::MP_DECAY,
                                               ml::MP_BRIGHT, ml::MP_TUBE, ml::MP_TREMRATE, ml::MP_TREMDEPTH};
constexpr int kMalletPageIds[kMalletPages][push::kEncoders] = {
	{ml::MP_MODEL, ml::MP_HARDNESS, ml::MP_POSITION, ml::MP_VELOCITY, ml::MP_NOISE, ml::MP_BUZZ, -1, -1},
	{ml::MP_DECAY, ml::MP_BRIGHT, ml::MP_TUBE, ml::MP_SPREAD, ml::MP_TUNE, ml::MP_WIDTH, ml::MP_LEVEL, -1},
	{ml::MP_RELEASE, ml::MP_PEDAL, -1, -1, -1, -1, -1, -1},
	{ml::MP_TREMRATE, ml::MP_TREMDEPTH, ml::MP_TREMSYNC, -1, -1, -1, -1, -1},
};
// Model Hard Pos Decay Bright Tube Spread Release Pedal TrRate TrDepth TrSync Noise Vel Width Tune Volume
using MalletSound = Sound<ml::MP_COUNT>;
constexpr MalletSound kMalletSounds[] = {
	{"Marimba", {ml::M_MARIMBA, .45f, .5f, .5f, .5f, .5f, .5f, .5f, 0, .5f, 0, 0, .4f, .7f, .6f, .5f, 1}},
	{"Vibraphone", {ml::M_VIBES, .5f, .5f, .5f, .5f, .5f, .5f, .45f, 0, .45f, .45f, 0, .3f, .7f, .6f, .5f, 1}},
	{"Xylophone", {ml::M_XYLO, .6f, .5f, .5f, .5f, .5f, .5f, .5f, 0, .5f, 0, 0, .5f, .7f, .5f, .5f, 1}},
	{"Glockenspiel", {ml::M_GLOCK, .6f, .5f, .5f, .5f, .5f, .5f, .5f, 0, .5f, 0, 0, .4f, .7f, .5f, .5f, 1}},
	{"Celesta", {ml::M_CELESTA, .45f, .5f, .5f, .5f, .5f, .5f, .55f, 0, .5f, 0, 0, .3f, .7f, .5f, .5f, 1}},
	{"Music Box", {ml::M_MUSICBOX, .6f, .5f, .5f, .5f, .5f, .5f, .5f, 0, .5f, 0, 0, .3f, .5f, .5f, .5f, 1}},
	{"Toy Piano", {ml::M_TOYPIANO, .6f, .5f, .5f, .5f, .5f, .6f, .5f, 0, .5f, 0, 0, .5f, .7f, .4f, .5f, 1}},
	{"Tubular Bells", {ml::M_TUBULAR, .5f, .5f, .5f, .5f, .5f, .5f, .5f, 0, .5f, 0, 0, .3f, .7f, .5f, .5f, 1}},
	{"Church Bell", {ml::M_BELL, .55f, .5f, .5f, .5f, .5f, .5f, .5f, 0, .5f, 0, 0, .3f, .6f, .4f, .5f, 1}},
	{"Gamelan", {ml::M_GAMELAN, .55f, .5f, .5f, .5f, .5f, .5f, .5f, 0, .5f, 0, 0, .3f, .7f, .5f, .5f, 1}},
	{"Steel Pan", {ml::M_PAN, .5f, .5f, .5f, .5f, .5f, .5f, .5f, 0, .5f, 0, 0, .3f, .7f, .5f, .5f, 1}},
	// (lot 0312) the Shona mbira in its gourd, its caps buzzing
	{"Mbira", {ml::M_MBIRA, .6f, .5f, .5f, .5f, .6f, .55f, .5f, 0, .3f, 0, 0, .3f, .7f, .5f, .5f, 1, .6f}},
	// (2026-12-25) the log drum: BUZZ its overdrive, HARDNESS its fall
	{"Log Drum", {ml::M_LOG, .55f, .5f, .5f, .45f, .5f, .5f, .5f, 0, .5f, 0, 0, .4f, .7f, .2f, .5f, 1, .3f}},
	{"Slit Drum", {ml::M_LOG, .15f, .5f, .45f, .6f, .6f, .5f, .5f, 0, .5f, 0, 0, .6f, .8f, .5f, .5f, 1, 0}},
};
constexpr int kMalletSoundCount = static_cast<int>(sizeof(kMalletSounds) / sizeof(kMalletSounds[0]));

}  // namespace cordes

/// What the three hosts do alike: the params from the engine's table (the
/// engine's own `p` is the store), the first page and the Device pages from
/// lists of ids, the values as words, the factory sounds.
template <typename E, int NP, int NPages, int NS>
struct CordesHost : Host {
	E e;
	const cordes::ParamDef* defs = nullptr;
	const cordes::Sound<NP>* sounds = nullptr;
	int first[push::kEncoders] = {};
	core::DevicePage pageData[NPages];
	core::DeviceMap map;
	const char* hint = "";

	void init(int id, const cordes::ParamDef* table, const int (&firstPage)[push::kEncoders], const char* const (&pageNames)[NPages],
	          const int (&pageIds)[NPages][push::kEncoders], const cordes::Sound<NP>* factory) {
		engine = id;
		defs = table;
		sounds = factory;
		count = NP;
		knobCount = NP;
		knob = e.p;
		for (int i = 0; i < NP; i++) {
			range(i, table[i].lo, table[i].hi, PF_SOUND | (table[i].stepped ? PF_STEPPED : 0));
			e.p[i] = table[i].def;
		}
		for (int i = 0; i < push::kEncoders; i++)
			first[i] = firstPage[i];
		for (int pg = 0; pg < NPages; pg++) {
			pageData[pg].name = pageNames[pg];
			for (int k = 0; k < push::kEncoders; k++)
				pageData[pg].control[k] = control(pageIds[pg][k]);
		}
		map.pages = pageData;
		map.count = NPages;
	}
	core::DeviceControl control(int id) const {
		if (id < 0 || id >= NP)
			return core::kDeviceNone;
		const cordes::ParamDef& d = defs[id];
		core::DeviceKind kind = core::DEV_DIAL;
		switch (d.kind) {
			case cordes::KIND_BIPOLAR: kind = core::DEV_BIPOLAR; break;
			case cordes::KIND_PERCENT: kind = core::DEV_PERCENT; break;
			case cordes::KIND_SWITCH: kind = core::DEV_SWITCH; break;
			case cordes::KIND_NUMBER: kind = core::DEV_NUMBER; break;
			default: break;
		}
		return core::DeviceControl{id, d.name, kind, d.steps};
	}
	const core::DeviceMap& pages() const override { return map; }
	int firstParam(int encoder) const override { return encoder >= 0 && encoder < push::kEncoders ? first[encoder] : -1; }

	struct Params : core::DeviceParams {
		CordesHost& h;
		explicit Params(CordesHost& host) : h(host) {}
		float deviceMin(int id) const override { return h.lo[id < 0 ? 0 : id]; }
		float deviceMax(int id) const override { return h.hi[id < 0 ? 0 : id]; }
		float deviceGet(int id) const override { return h.get(id); }
		void deviceSet(int id, float v) override { h.set(id, v); }
	};
	void event(const push::PushEvent& ev, const Context& c) override {
		if (ev.type == push::PushEvent::Type::Strip) {  // (corr3) Shift + strip = the bender (it did nothing)
			bendSet(0.5f * canopee::stripBendSemis(ev.strip));
			return;
		}
		if (ev.type != push::PushEvent::Type::Encoder)
			return;
		int i = static_cast<int>(ev.encoder);
		if (i < 0 || i >= push::kEncoders || ev.delta == 0 || first[i] < 0)
			return;
		Params hp(*this);
		core::deviceNudge(control(first[i]), hp, ev.delta, c.shift);
	}
	void render(core::Canvas& cv, const Context&) const override {
		Params hp(const_cast<CordesHost&>(*this));
		for (int i = 0; i < push::kEncoders; i++) {
			char b[24] = "";
			if (first[i] >= 0)
				core::deviceValue(control(first[i]), hp, b, push::kDisplayColumnWidth + 1);
			cv.setColumn(1, i, first[i] >= 0 ? defs[first[i]].name : "");
			cv.setColumn(2, i, b);
		}
	}
	void legend(core::Legend& l, bool shift, const Context&) const override { l.setHint(shift ? "SHIFT + encoder = fine" : hint); }
	// (parnote) the sources per note: the pitch and the loudness of each string
	ownpoly::VoiceMod* noteVoices() override { return &e.vm; }
	bool noteParam(int id) const override { return id == ownpoly::VP_PITCH || id == ownpoly::VP_GAIN; }
	int noteTick = 0;
	int decayId = -1;  // (lot 19) DECAY: the time the added envelope takes to Sustain
	void envRun(int samples) { envHand(e.own, norm(decayId), sampleRate, samples); }
	void noteRun(const Pressure& p) {
		if (--noteTick <= 0) {
			noteTick = 16;
			e.vm.run(16.f / sampleRate);
			envRun(16);
		}
		e.vm.nv.press = p.note;
	}
	void noteOn(int n, int velocity) override {
		envRun(0);
		e.vm.noteKey = n;
		e.noteOn(n, static_cast<float>(velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity)) / 127.f);
	}
	void noteOff(int n) override {
		e.noteOff(n);
		e.vm.nv.offKey(n);
	}
	void releaseNotes() override {
		e.allOff();
		e.vm.nv.allOff();
	}
	int gated() const override { return e.gated(); }
	void setSampleRate(float sr) override {
		sampleRate = sr;
		e.setSampleRate(sr);
	}
	int presets() const override { return NS; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", i >= 0 && i < NS ? sounds[i].name : ""); }
	void loadPreset(int i) override {
		if (i < 0 || i >= NS)
			return;
		for (int k = 0; k < NP; k++)
			set(k, sounds[i].v[k]);
	}
	/// (FIX2) Piano, Pluck and Mallets sat 5 dB under the other engines (triad 3 s:
	/// -28.5 / -29.9 / -29.3 dB against -24.3 for the replicas): Levels.hpp could
	/// not lift them (a boost's peak held at 3.4 V, their attacks are 4.5 V
	/// already). The engine's own output lifted, every sound of it, the patches of
	/// before too (their trims are the factory ones); the guard is there.
	/// +2 dB only: on the attack (tests/test_sons4_cordes.cpp, short triads) they
	/// sat with the replicas already; the 3 s triad hears their decay.
	static constexpr float kLift = 1.2589f;  // +2 dB
	/// Fine and a link's bend: -1..1 of two semitones, as the replicas' benders.
	void bendSet(float amount) override { e.bendSemis = 2.f * (amount < -12.f ? -12.f : (amount > 12.f ? 12.f : amount)); }
	bool glides() const override { return true; }  // (lot1512 ondebasse) CANOPEE's GLIDE rides on the bend (up to two octaves)
};

struct PianoHost : CordesHost<cordes::piano::Engine, cordes::piano::PP_COUNT, cordes::kPianoPages, cordes::kPianoSoundCount> {
	explicit PianoHost(int id) {
		init(id, cordes::kPianoParams, cordes::kPianoFirst, cordes::kPianoPageNames, cordes::kPianoPageIds, cordes::kPianoSounds);
		decayId = cordes::piano::PP_DECAY;
		hint = "HARDNESS  FELT = piano feutre  PEDAL = the wheel  Device = its pages";
	}
	void process(const Context&, const Pressure& p, float& l, float& r) override {
		e.pressure = p.most;
		noteRun(p);
		e.process(l, r);
		l *= kLift;
		r *= kLift;
	}
	const char* pressureWhat() const override { return "the sustain pedal (Press PEDAL)"; }
	const char* wheelName() const override { return "Pedal"; }
	float wheelGet() const override { return norm(cordes::piano::PP_PEDAL); }
	void wheelSet(float v) override { setNorm(cordes::piano::PP_PEDAL, v); }
};

struct PluckHost : CordesHost<cordes::pluck::Engine, cordes::pluck::PL_COUNT, cordes::kPluckPages, cordes::kPluckSoundCount> {
	int scaleCount = 0;
	explicit PluckHost(int id) {
		init(id, cordes::kPluckParams, cordes::kPluckFirst, cordes::kPluckPageNames, cordes::kPluckPageIds, cordes::kPluckSounds);
		decayId = cordes::pluck::PL_DECAY;
		hint = "INSTRUM  POSITION bridge..middle  DAMP = palm  press = bend";
	}
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		// The taraf: the scale of Core from its root, an octave and a bit above middle C.
		if (--scaleCount <= 0) {
			scaleCount = 4096;
			float pitches[SympBankRoom];
			int n = 0;
			if (c.scale) {
				for (int d = 0; d < c.scale->size && n < SympBankRoom; d++)
					pitches[n++] = 60.f + static_cast<float>(theory::degreePitch(*c.scale, c.root, d, 0));
				if (n < SympBankRoom)
					pitches[n++] = 72.f + static_cast<float>(c.root);
			}
			e.setSympathetic(pitches, n);
		}
		e.press = p.note;
		e.pressAll = p.most;
		noteRun(p);
		e.process(l, r);
		l *= kLift;
		r *= kLift;
	}
	static constexpr int SympBankRoom = cordes::SympBank::kMax;
	bool pressurePerVoice() const override { return true; }
	int modelParam() const override { return cordes::pluck::PL_MODEL; }
	int modelsBefore() const override { return cordes::pluck::kModelsBefore; }
	int presetModel(int i) const override { return i >= 0 && i < cordes::kPluckSoundCount ? static_cast<int>(cordes::kPluckSounds[i].v[cordes::pluck::PL_MODEL]) : -1; }
	const char* pressureWhat() const override {
		namespace pk = cordes::pluck;
		if (pk::struckModel(e.model()))
			return "the hammers roll on its own note (Bend 0: off)";
		return e.rolls() ? "its own note rolls (Ornament = the speed, 0: off)" : "bends its own note (Bend)";
	}
	/// (moteurs 5) What ORNAMENT is on the instrument chosen.
	void legend(core::Legend& l, bool shift, const Context&) const override {
		static const char* const kWhat[cordes::pluck::M_COUNT - cordes::pluck::M_KORA] = {
		    "ORNAMENT = the plate that rattles on the bridge", "ORNAMENT = pressed up into the note, then a slow vibrato",
		    "press = the nails roll  ORNAMENT = their speed", "ORNAMENT = the plectrum on the skin  JAWARI = the low string's buzz",
		    "press = the sticks roll  ORNAMENT = their speed", "press = tremolo  ORNAMENT = its speed  COURSE = the octaves",
		    "press = tremolo  ORNAMENT = its speed", "ORNAMENT = the finger on the wood  SYMPA = the open strings"};
		const int k = e.model() - cordes::pluck::M_KORA;
		l.setHint(shift ? "SHIFT + encoder = fine" : (k >= 0 ? kWhat[k] : hint));
	}
	const char* wheelName() const override { return "Damp"; }
	float wheelGet() const override { return norm(cordes::pluck::PL_DAMP); }
	void wheelSet(float v) override { setNorm(cordes::pluck::PL_DAMP, v); }
};

struct MalletHost : CordesHost<cordes::mallet::Engine, cordes::mallet::MP_COUNT, cordes::kMalletPages, cordes::kMalletSoundCount> {
	explicit MalletHost(int id) {
		init(id, cordes::kMalletParams, cordes::kMalletFirst, cordes::kMalletPageNames, cordes::kMalletPageIds, cordes::kMalletSounds);
		decayId = cordes::mallet::MP_DECAY;
		hint = "INSTRUM  HARDNESS = the mallet  TUBE  TREM = the vibraphone's motor";
	}
	int presetModel(int i) const override { return i >= 0 && i < cordes::kMalletSoundCount ? static_cast<int>(cordes::kMalletSounds[i].v[cordes::mallet::MP_MODEL]) : -1; }  // (lot 26) for GEN
	void tick(int64_t t, const Context&) override { e.tick(t); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		e.running = c.running;
		e.pressure = p.most;
		noteRun(p);
		e.process(l, r);
		l *= kLift;
		r *= kLift;
	}
	const char* pressureWhat() const override { return "the motor's depth (Pedal PRESS: the dampers)"; }
	const char* wheelName() const override { return "Trem Dp"; }
	float wheelGet() const override { return norm(cordes::mallet::MP_TREMDEPTH); }
	void wheelSet(float v) override { setNorm(cordes::mallet::MP_TREMDEPTH, v); }
};

/// What makeHost() calls for the three engines (Hosts.hpp declares them).
inline std::unique_ptr<Host> makePianoHost(int id) { return std::make_unique<PianoHost>(id); }
inline std::unique_ptr<Host> makePluckHost(int id) { return std::make_unique<PluckHost>(id); }
inline std::unique_ptr<Host> makeMalletHost(int id) { return std::make_unique<MalletHost>(id); }

}  // namespace canopee
