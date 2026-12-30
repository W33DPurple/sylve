#pragma once
// FORÊT — the PERCUSSION block (SONS4, 2026-11-18): realistic cymbals, the
// 909's hats and cymbals by synthesis, an acoustic drum kit, the orchestra,
// Latin, African and Asian percussion, the Simmons tom. Pure C++17, nothing
// allocated or locked on the audio thread.
//
// Where it sits: after the Basimilus in the list of VOICE (Library.hpp,
// kPercFirst on), never before (the indices of VOICE are saved in patches).
// The voice below is played by CircuitLayer beside the library's, the
// ACOUSTIC family's and the Basimilus, with the same Controls: TUNE, DECAY,
// CTRL 1 (what the pressure of a pad reaches), CTRL 2, then the extras.
//
// What is reused: the objects of Plonk (racine/plonk/Modes.hpp, through
// Acoustic.hpp: the drumhead, the plate, the free bar and the strike position
// of each), the phasor resonators and the half-sine mallet of Acoustic.hpp,
// PhISEM's particles of its SHAKER, Core's key (acoustic::Key, keyNote). The
// voice is new because the cymbals need more than sixteen partials, a
// sizzle, a bloom that keeps feeding the high partials after the strike, a
// ring modulation that makes the spectrum dense, a hi-hat whose pedal moves
// while it rings; the 909 and the Simmons need oscillators; none of it fits
// acoustic::Voice without changing what its sixteen voices sound like.
//
// The gestures, the same on every voice of the block:
//   CTRL 1 is what the pad's pressure adds to. On the hi-hats it is the PEDAL
//   (0 open .. 1 closed: pressing a ringing open hat closes it, the foot); on
//   the ride, crash, splash, china, gong, tam-tam and triangle it is DAMP (the
//   hand that grabs the cymbal: a choke you play); on the talking drum, the
//   cuíca and the timpani it is BEND (the arm squeezing the cords, the thumb
//   on the head, the pedal); on the cabasa, shekere and wind chimes SHAKE; on
//   the brush SWEEP (the circular stir that goes on while held).
//   CTRL 2 is where or how it is struck (POSITION: edge .. bell, STROKE:
//   bass / open / muff / slap, BELL of the agogô, SIDE of the dhol, ROLL of
//   the castanets, METAL of the 909, BEND of the Simmons...).
//   The velocity changes the timbre: a shorter contact, a rimshot's crack, the
//   cymbal's wash, the wires of the snare (a ghost note is mostly wires).
//
// Figures marked (est.) are judgement, not measurement. Sources: [Rossing]
// T. Rossing, Science of Percussion Instruments (2000): the timpani's
// air-loaded modes 1 : 1.50 : 1.98 : 2.44 : 2.94, the cymbal's dense
// inharmonic partials and the slow transfer of energy to the high ones after
// the strike (crash, tam-tam), the bar of the triangle; [Fletcher] N.
// Fletcher & T. Rossing, The Physics of Musical Instruments (1998): the
// snare's wires answering the lower head, the drumhead's modes; [Cook] P.
// Cook, PhISEM (1997): the cabasa, the shekere and the wind chimes as
// particles; [909] Roland TR-909 service notes: the hats, ride and crash are
// 6-bit samples played at a fixed rate, the hats sharing one sample with two
// envelopes (here: six square oscillators and a metallic noise pulled towards
// that spectrum, quantised to the bits and the rate); [SDS-V] Simmons SDS-V: an oscillator with a long
// pitch sweep (BEND), a filtered noise, a click.
#include "Acoustic.hpp"
#include "Perc2Defs.hpp"  // (reana3) the second block: dholak, daf, tar, vibraslap, whistle, hard tail, scratch
#include "Perc3Defs.hpp"  // (v2 moteurs) the third block: DFAM, MBase 11, the ticks (SDS-V, Syncussion, blip, zap)
#include "PercSdsDefs.hpp"  // (lot 0312, percus) the fourth block: the SDS-V's bass drum and snare
#include "PercPetitsDefs.hpp"  // (lot 0312) the block of the lot: bytebeat, morsing
#include "monde/Monde.hpp"  // (lot 2512) the percussion of the world
#include "boites/Boites.hpp"  // (lot 2412) the drum boxes: DRM1, Mini Pops 7, ER-1, DR-110, Pulsar-23, KPR-77, Techstar

namespace foret {
namespace perc {

/// The voices of the block, in the order of VOICE (after the Basimilus): the
/// numbers are saved in patches, new ones go at the end.
enum Kind {
	HAT_C, HAT_O, HAT_PEDAL, RIDE, RIDE_BELL, CRASH, SPLASH, CHINA,  // the cymbals
	H909_CH, H909_OH, H909_RIDE, H909_CRASH,                          // the 909's, by synthesis
	AK_KICK, AK_SNARE, AK_XSTICK, AK_TOM_HI, AK_TOM_MID, AK_TOM_FLOOR, AK_BRUSH,  // the acoustic kit
	TIMPANI, CONCERT_BD, TRIANGLE, GONG, TAMTAM, TAIKO,               // the orchestra
	TIMBALE, AGOGO, CUICA, SURDO, PANDEIRO, CABASA, CASTANETS, CONGA, BONGO,  // Latin
	TALKING, SHEKERE, DHOL, MRIDANGAM, CHIMES,                        // Africa, Asia
	SIMMONS,                                                          // the SDS-V tom
	FORET_PERC2_KINDS                                                 // (reana3) Perc2Defs.hpp
	FORET_PERC3_KINDS                                                 // (v2 moteurs) Perc3Defs.hpp
	FORET_PERCS_KINDS                                                 // (lot 0312, percus) PercSdsDefs.hpp
	FORET_PERCP_KINDS                                                 // (lot 0312) PercPetitsDefs.hpp
	kBoxKind,                                                         // (lot 2412) boites/Boites.hpp: boites::Kind follows, in its order
	kWorldKind = kBoxKind + boites::kLot2512,                           // (lot 2512) monde/Monde.hpp: monde::Kind follows, in its order
	kLateKind = kWorldKind + monde::kKinds,                           // (lot 2512) the drum boxes from boites::kLot2512 on: the world's keep their numbers
	kKinds = kLateKind + boites::kKinds - boites::kLot2512
};
constexpr bool isBox(int kind) { return (kind >= kBoxKind && kind < kWorldKind) || (kind >= kLateKind && kind < kKinds); }
constexpr bool isWorld(int kind) { return kind >= kWorldKind && kind < kLateKind; }
/// A drum box's voice as boites::Kind, and back.
constexpr int boxKind(int kind) { return kind >= kLateKind ? kind - kLateKind + boites::kLot2512 : kind - kBoxKind; }
constexpr int ofBox(int box) { return box >= boites::kLot2512 ? box - boites::kLot2512 + kLateKind : box + kBoxKind; }

/// Eight characters at most (the display's columns), in the order of Kind.
constexpr const char* kShort[kKinds] = {
	"AC HAT C", "AC HAT O", "AC PEDAL", "AC RIDE", "RIDE BEL", "AC CRASH", "SPLASH", "CHINA",
	"909 CH", "909 OH", "909 RIDE", "909 CRSH",
	"AC KICK", "AC SNARE", "XSTICK", "AC TOM H", "AC TOM M", "AC FLOOR", "BRUSH",
	"TIMPANI", "CONC BD", "TRIANGLE", "GONG", "TAMTAM", "TAIKO",
	"TIMBALE", "AGOGO", "CUICA", "SURDO", "PANDEIRO", "CABASA", "CASTANET", "CONGA AC", "BONGO AC",
	"TALKING", "SHEKERE", "DHOL", "MRIDANGM", "CHIMES",
	"SIMMONS",
	FORET_PERC2_SHORT  // (reana3)
	FORET_PERC3_SHORT  // (v2 moteurs)
	FORET_PERCS_SHORT  // (lot 0312, percus)
	FORET_PERCP_SHORT  // (lot 0312)
	BOITES_2412(BOITE_NAME)  // (lot 2412)
	MONDE(MONDE_NAME)  // (lot 2512)
	BOITES_2512(BOITE_NAME)
};

/// What each voice is, in the fine families of Families.hpp (variant::Sound numbers).
constexpr int8_t kSound[kKinds] = {
	variant::V_CH, variant::V_OH, variant::V_CH, variant::V_CYMBAL, variant::V_CYMBAL, variant::V_CYMBAL, variant::V_CYMBAL, variant::V_CYMBAL,
	variant::V_CH, variant::V_OH, variant::V_CYMBAL, variant::V_CYMBAL,
	variant::V_KICK, variant::V_SNARE, variant::V_RIM, variant::V_TOM, variant::V_TOM, variant::V_TOM, variant::V_SNARE,
	variant::V_TONAL, variant::V_KICK, variant::V_METAL, variant::V_METAL, variant::V_METAL, variant::V_TOM,
	variant::V_TOM, variant::V_COWBELL, variant::V_HAND, variant::V_TOM, variant::V_TAMB, variant::V_SHAKER, variant::V_WOOD, variant::V_CONGA, variant::V_CONGA,
	variant::V_HAND, variant::V_SHAKER, variant::V_HAND, variant::V_HAND, variant::V_METAL,
	variant::V_TOM,
	FORET_PERC2_SOUND  // (reana3)
	FORET_PERC3_SOUND  // (v2 moteurs)
	FORET_PERCS_SOUND  // (lot 0312, percus)
	FORET_PERCP_SOUND  // (lot 0312)
#define FORET_BOX_SOUND(id, court, son, hz, demi, niveau, noms, init, titre) variant::son,
	BOITES_2412(FORET_BOX_SOUND)  // (lot 2412)

#define FORET_WORLD_SOUND(id, court, son, loi, hz, demi, noms, init, titre) variant::son,
	MONDE(FORET_WORLD_SOUND)  // (lot 2512)
	BOITES_2512(FORET_BOX_SOUND)
#undef FORET_BOX_SOUND
#undef FORET_WORLD_SOUND
};

/// The hats: a closed one chokes the open ones of the other tracks (AUTO).
inline bool closedHat(int kind) { return (isBox(kind) && kSound[kind] == variant::V_CH) || kind == HAT_C || kind == HAT_PEDAL || kind == H909_CH; }
inline bool openHat(int kind) { return (isBox(kind) && kSound[kind] == variant::V_OH) || kind == HAT_O || kind == H909_OH; }

/// What CTRL 1 does (the pressure).
enum Ctrl1 { C1_DAMP, C1_PEDAL, C1_BEND, C1_SHAKE, C1_SWEEP, C1_TONE, C1_NOISE, C1_SPLASH, C1_CLOSE };  // CLOSE: the knob is the TONE, the pressure closes
inline int ctrl1Of(int kind) {
	if (isBox(kind) || isWorld(kind))
		return C1_TONE;  // (lot 2412) a setting of the voice
	switch (kind) {
		case HAT_C: case HAT_O: return C1_PEDAL;
		case H909_OH: case H909_RIDE: case H909_CRASH: return C1_CLOSE;  // (28/12)
		case HAT_PEDAL: return C1_SPLASH;
		case TIMPANI: case CUICA: case TALKING: return C1_BEND;
		case CABASA: case SHEKERE: case CHIMES: return C1_SHAKE;
		case AK_BRUSH: return C1_SWEEP;
		case H909_CH: return C1_TONE;
		case SIMMONS: return C1_NOISE;
		FORET_PERC2_CTRL1  // (reana3)
		FORET_PERC3_CTRL1  // (v2 moteurs)
		FORET_PERCS_CTRL1  // (lot 0312, percus)
		FORET_PERCP_CTRL1  // (lot 0312)
		default: return C1_DAMP;
	}
}

/// What each voice shows and starts with (as lib::instrumentInfo).
inline const lib::InstrumentInfo& info(int kind) {
#define FORET_PC_HALF 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f
#define FORET_PC_NONE "", "", "", "", "", ""
#define FORET_PC(name, l1, l2, c1, c2) {name, "PERCUSSION", {"TUNE", "DECAY", l1, l2, FORET_PC_NONE}, {0.5f, 0.5f, c1, c2, FORET_PC_HALF}, 0u, 1.f}
#define FORET_PCN(name, l0, l1, l2, c1, c2) {name, "PERCUSSION", {l0, "DECAY", l1, l2, FORET_PC_NONE}, {0.5f, 0.5f, c1, c2, FORET_PC_HALF}, 0u, 1.f}
#define FORET_PCX(name, l1, l2, l3, c1, c2) {name, "PERCUSSION", {"TUNE", "DECAY", l1, l2, l3, "", "", "", "", ""}, {0.5f, 0.5f, c1, c2, FORET_PC_HALF}, 0u, 1.f}
	static const lib::InstrumentInfo table[kKinds] = {
		FORET_PC("HI-HAT CLOSED (PEDAL: how tight the foot holds it)", "PEDAL", "POSITION", 1.f, 0.3f),
		FORET_PC("HI-HAT OPEN (PEDAL or press: the foot closes it)", "PEDAL", "POSITION", 0.f, 0.3f),
		FORET_PC("HI-HAT PEDAL (the foot's chick)", "SPLASH", "POSITION", 0.f, 0.5f),
		FORET_PC("RIDE (bow .. bell)", "DAMP", "POSITION", 0.f, 0.3f),
		FORET_PC("RIDE BELL", "DAMP", "POSITION", 0.f, 1.f),
		FORET_PC("CRASH (press = the hand chokes it)", "DAMP", "POSITION", 0.f, 0.2f),
		FORET_PC("SPLASH", "DAMP", "POSITION", 0.f, 0.2f),
		FORET_PC("CHINA", "DAMP", "POSITION", 0.f, 0.2f),
		// (28/12, analog) PEDAL and DAMP only did what DECAY does (700, 245, 87 ms and the same colour): the pressure
		// keeps that, the knob is the TONE of the closed hat. BITS: under 0.2 dB from 2.5 to 8 bits on a sound that
		// is noise already; METAL instead, from the noise alone to the six oscillators alone.
		FORET_PC("909 CLOSED HAT (synthesis of the 6-bit sample)", "TONE", "METAL", 0.5f, 0.5f),
		FORET_PC("909 OPEN HAT (press = closes it)", "TONE", "METAL", 0.5f, 0.5f),
		FORET_PC("909 RIDE (press = stops it)", "TONE", "METAL", 0.5f, 0.5f),
		FORET_PC("909 CRASH (press = stops it)", "TONE", "METAL", 0.5f, 0.5f),
		FORET_PC("ACOUSTIC KICK (skin, beater, shell)", "DAMP", "BEATER", 0.15f, 0.5f),
		FORET_PCX("ACOUSTIC SNARE (center .. rimshot)", "DAMP", "STROKE", "WIRES", 0.f, 0.3f),
		FORET_PC("CROSS-STICK", "DAMP", "TONE", 0.f, 0.5f),
		FORET_PC("ACOUSTIC TOM HIGH", "DAMP", "POSITION", 0.f, 0.75f),
		FORET_PC("ACOUSTIC TOM MID", "DAMP", "POSITION", 0.f, 0.75f),
		FORET_PC("ACOUSTIC FLOOR TOM", "DAMP", "POSITION", 0.f, 0.75f),
		FORET_PCX("BRUSH (tap; press = the sweep)", "SWEEP", "TONE", "WIRES", 0.f, 0.5f),
		FORET_PCN("TIMPANI (in Core's key; press = the pedal)", "NOTE", "BEND", "MALLET", 0.f, 0.4f),
		FORET_PC("CONCERT BASS DRUM", "DAMP", "POSITION", 0.f, 0.6f),
		FORET_PC("TRIANGLE (press = the hand mutes it)", "DAMP", "POSITION", 0.f, 0.3f),
		FORET_PC("GONG", "DAMP", "BLOOM", 0.f, 0.3f),
		FORET_PC("TAM-TAM (the bloom after the strike)", "DAMP", "BLOOM", 0.f, 0.8f),
		FORET_PC("TAIKO (centre .. rim)", "DAMP", "POSITION", 0.f, 0.15f),
		FORET_PC("TIMBALES (head, rimshot, paila)", "DAMP", "STROKE", 0.f, 0.3f),
		FORET_PC("AGOGO (low .. high bell)", "DAMP", "BELL", 0.f, 0.f),
		FORET_PC("CUICA (press = the thumb raises it)", "BEND", "SLIDE", 0.f, 0.5f),
		FORET_PC("SURDO", "DAMP", "POSITION", 0.f, 0.7f),
		FORET_PC("PANDEIRO (thumb .. slap)", "DAMP", "STROKE", 0.f, 0.5f),
		FORET_PC("CABASA (press = keeps scraping)", "SHAKE", "GRAIN", 0.f, 0.5f),
		FORET_PC("CASTANETS", "DAMP", "ROLL", 0.f, 0.f),
		FORET_PC("CONGA (bass, open, muff, slap)", "DAMP", "STROKE", 0.f, 0.35f),
		FORET_PC("BONGO (bass, open, muff, slap)", "DAMP", "STROKE", 0.f, 0.35f),
		FORET_PC("TALKING DRUM (press = squeeze)", "BEND", "POSITION", 0.f, 0.4f),
		FORET_PC("SHEKERE (gourd and beads)", "SHAKE", "GOURD", 0.f, 0.5f),
		FORET_PC("DHOL (bass side .. treble side)", "DAMP", "SIDE", 0.f, 0.3f),
		FORET_PC("MRIDANGAM (thom, nam, ta)", "DAMP", "STROKE", 0.f, 0.5f),
		FORET_PCN("WIND CHIMES (in Core's key; press = the wind)", "NOTE", "SHAKE", "SPREAD", 0.f, 0.5f),
		FORET_PC("SIMMONS SDS-V TOM", "NOISE", "BEND", 0.3f, 0.6f),
		FORET_PERC2_INFO  // (reana3)
		FORET_PERC3_INFO  // (v2 moteurs)
		FORET_PERCS_INFO  // (lot 0312, percus)
		FORET_PERCP_INFO  // (lot 0312)
#define FORET_BOX_INFO(id, court, son, hz, demi, niveau, noms, init, titre) {titre, "PERCUSSION", {BOITE_OUVRE noms}, {BOITE_OUVRE init}, 0u, 1.f},
		BOITES_2412(FORET_BOX_INFO)  // (lot 2412)

#define FORET_WORLD_INFO(id, court, son, loi, hz, demi, noms, init, titre) {titre, "PERCUSSION", {MONDE_OUVRE noms}, {MONDE_OUVRE init}, 0u, 1.f},
		MONDE(FORET_WORLD_INFO)  // (lot 2512)
	BOITES_2512(FORET_BOX_INFO)
#undef FORET_BOX_INFO
#undef FORET_WORLD_INFO
	};
#undef FORET_PC_HALF
#undef FORET_PC_NONE
#undef FORET_PC
#undef FORET_PCN
#undef FORET_PCX
	return table[kind >= 0 && kind < kKinds ? kind : 0];
}

/// The pitch a voice takes from TUNE, for the key switch of Scale.hpp:
/// 0 = no definite pitch, 1 = free +-12 semitones around `hz`, 2 = in Core's
/// key already (keyNote: TIMPANI, CHIMES).
struct PitchLaw {
	int law = 0;
	float hz = 0.f;
	float semis = 12.f;  // (lot 2412) law 1: the travel of TUNE either way
};
inline PitchLaw pitchLaw(int kind) {
	if (isBox(kind)) {  // (lot 2412)
		const boites::Pitch p = boites::kPitch[boxKind(kind)];
		return {p.semis > 0.f ? 1 : 0, p.hz, p.semis};
	}
	if (isWorld(kind)) {  // (lot 2512)
		const monde::Pitch p = monde::kPitch[kind - kWorldKind];
		return {p.law, p.law == 1 ? p.hz : 0.f, p.semis};
	}
	switch (kind) {
		case AK_TOM_HI: return {1, 196.f};
		case AK_TOM_MID: return {1, 147.f};
		case AK_TOM_FLOOR: return {1, 98.f};
		case AK_KICK: return {1, 55.f};
		case TIMPANI: case CHIMES: return {2, 0.f};
		case TALKING: return {1, 150.f};
		case CUICA: return {1, 520.f};
		case SURDO: return {1, 62.f};
		case CONGA: return {1, 196.f};
		case BONGO: return {1, 392.f};
		case TIMBALE: return {1, 392.f};
		case AGOGO: return {1, 784.f};
		case TAIKO: return {1, 73.f};
		case SIMMONS: return {1, 131.f};
		FORET_PERC2_PITCH  // (reana3)
		FORET_PERC3_PITCH  // (v2 moteurs)
		FORET_PERCS_PITCH  // (lot 0312, percus)
		FORET_PERCP_PITCH  // (lot 0312)
		default: return {0, 0.f};
	}
}

/// The gain of each voice that brings it to the library's level (volts:
/// about +/-1 at full velocity and the defaults before the track's level;
/// measured against the library's voices of its family, tests/test_foret_perc.cpp).
constexpr float kLevel[kKinds] = {
	0.147114f, 0.172f, 0.27018f, 0.184f, 0.225f, 0.214f, 0.312f, 0.187f,
	0.36f, 0.5f, 0.86f, 0.55f,  // (28/12) the 909's
	0.9f, 0.309f, 1.35f, 1.f, 0.81f, 0.646f, 0.98f,
	0.58f, 1.3f, 0.19f, 0.14f, 0.457f, 0.69f,  // (fix2) TIMPANI 0.72 -> 0.58: +7.8 dB over the library's median
	0.86f, 0.248f, 0.18f, 0.79f, 0.87f, 0.27f, 1.76f, 1.4f, 2.8f,
	0.61f, 0.16f, 0.77f, 0.45f, 0.15f,
	0.74f,
	FORET_PERC2_LEVEL  // (reana3)
	FORET_PERC3_LEVEL  // (v2 moteurs)
	FORET_PERCS_LEVEL  // (lot 0312, percus)
	FORET_PERCP_LEVEL  // (lot 0312)
	BOITES_2412(BOITE_LEVEL)  // (lot 2412) 1: theirs are in boites/Niveaux.inl
#define FORET_WORLD_LEVEL(id, court, son, loi, hz, demi, noms, init, titre) 1.f,
	MONDE(FORET_WORLD_LEVEL)  // (lot 2512) theirs are in monde/Niveaux.inl
	BOITES_2512(BOITE_LEVEL)
#undef FORET_WORLD_LEVEL
};

constexpr int kModes = 24;      // partials of a voice, at most
constexpr int kBlock = 16;      // the coefficients move every 16 samples

/// One voice of the block: whichever was struck last on the track.
struct Voice {
	int kind = -1;
	bool active = false;
	bool fresh = false;
	float vel = 0.f;
	acoustic::Key key;
	lib::Controls last;
	lib::Noise noise;

	// The partials. A partial is in group 0 (struck), or 1 (fed by the bloom
	// and given to the ring modulation's second input).
	int n = 0, split = 0;          // modes [split, n) are the high group
	float ratio[kModes] = {};
	bool fixed[kModes] = {};
	float t60[kModes] = {};
	float exc[kModes] = {};        // its share of the strike
	float exc2[kModes] = {};       // its share of the bloom (and the particles)
	float zr[kModes] = {}, zi[kModes] = {}, cr[kModes] = {}, ci[kModes] = {};
	float baseHz = 100.f;
	float stretchLo = 0.4f, stretchHi = 2.5f;
	float dampTilt = 1.f;
	float ringMod = 0.f;           // the low group times the high group

	// The strike and its echoes (the castanets' roll, the jingles).
	int malletLen = 0, malletAt = 0;
	float malletAmp = 0.f;
	static constexpr int kRehits = 4;
	int rehitAt[kRehits] = {-1, -1, -1, -1};
	float rehitAmp[kRehits] = {};
	int rehitLen = 1, rehitPos = 0, rehitWhich = -1;
	bool rehitBloom = false;       // the echoes strike the high group (the jingles)
	int samples = 0;

	// Pitch.
	float glide = 0.f, glideTau = 0.03f;
	float bend = 0.f, bendRange = 0.f;
	float slide = 0.f, slideTau = 0.06f;   // the cuíca's rise at the start

	// The crack, the click, the stick (a burst of noise through a band pass).
	float nEnv = 0.f, nK = 0.f, nG = 0.f, nQ = 1.f;
	lib::Svf nf;
	// The wires (snare, brush): noise opened by the motion of the head.
	float buzz = 0.f, follow = 0.f, followK = 0.f, bG = 0.f, bG2 = 0.f;
	float wireRel = 0.1f, wireKey = 1.f;  // the wires' own fall, what DECAY and DAMP make of it (1: whole)
	lib::Svf bf, bf2;
	// The sizzle of the cymbals: a noise with its envelope (attack = the bloom).
	float sizzle = 0.f, sEnv = 0.f, sGoal = 0.f, sAtk = 0.f, sT60 = 1.f, sK = 0.f, sG = 0.f, sG2 = 0.f;
	bool sRising = false;
	lib::Svf sf1, sf2;
	// The chatter of a half-open hat.
	float chatter = 0.f, chatLp = 0.f;
	// The bloom: lowpassed noise feeding the high group after the strike.
	float bloom = 0.f, bEnv = 0.f, bAtkK = 0.f, bT60 = 1.f, bK = 0.f, bLp = 0.f, bLpK = 0.f;
	bool bRising = false;
	// The particles (PhISEM): cabasa, shekere, chimes.
	float energy = 0.f, sound = 0.f, sysK = 0.f, soundK = 0.f, density = 0.f, pG1 = 0.f, pG2 = 0.f, pMix2 = 0.f;
	lib::Svf p1, p2;
	bool particlesModal = false;   // the chimes: a collision strikes a bar
	// (2026-11-18, fix2) The hand after the stroke: 1 at the hit, falling; the
	// knob of SHAKE / SWEEP keeps the hand going this long (the pressure as long
	// as it presses). The chimes: the stroke always knocks one tube.
	float hand = 0.f, densRef = 1.f;
	bool knockNow = false;
	// The brush's sweep.
	float sweep = 0.f, sweepPhase = 0.f;
	lib::Svf swf;
	// The oscillators (909, Simmons, cuíca).
	float ph[6] = {}, oscHz[6] = {};
	float oEnv = 0.f, oK = 0.f, oNoise = 0.f, oHold = 0.f, oHoldPh = 0.f;
	float oPre = 0.f, oPreK = 0.f, oLow = 0.f, oBand = 0.f, oK1 = 1.f, oK2 = 1.f, oFeed = 1.f, oTop = 1.f;  // the 909's: see start()
	float oSweep = 0.f, oSweepK = 0.f, oG = 0.f, oG2 = 0.f, oAtk = 0.f;
	lib::Keep pitchKeep;  // (lot 0812E voix) exp2() of the pitch voltage, once per move
	lib::Svf of1, of2;
	float cuicaLen = 0.f;
	boites::Voice box;  // (lot 2412) the drum boxes: a voice of their own
	monde::Voice world;  // (lot 2512) the percussion of the world: the same

	// The coefficients and what they were computed for.
	int block = 0;
	float keyHz = -1.f, keyDecay = -1.f, keyDamp = -1.f, keySr = -1.f, keyShake = -1.f;
	float gain = 1.f;

	Voice() { plonk::ModeTables::get(); }

	/// (r4, live) Another kind struck while this one still rings (a lock, VOICE
	/// turned): this one fades 3 ms, then the new one starts from rest, as the
	/// library's circuits do (LibVoice::strike). It zeroed its partials at once
	/// before: a cut of up to 3 V on the output (tests/test_r4_foret_voices.cpp).
	/// The same kind, or a voice at rest, strikes at once as before.
	int swapKind = -1, swapLeft = 0, swapLen = 0;
	float swapVel = 0.f, recent = 0.f;
	acoustic::Key swapKey;
	bool swapping() const { return swapKind >= 0; }
	void strike(int k, float velocity, const acoustic::Key& kk) {
		if (k < 0 || k >= kKinds)
			return;
		if (swapping() || (active && kind >= 0 && k != kind && recent > 1e-3f)) {
			swapKind = k;
			swapVel = velocity;
			swapKey = kk;
			return;
		}
		begin(k, velocity, kk, false);
	}
	float step(const lib::Controls& c, float sr, bool current) {
		if (swapKind < 0) {
			if (!active)
				return 0.f;
			float y = run(c, sr, current);
			float a = std::fabs(y);
			recent = a > recent ? a : recent * (1.f - 100.f / sr);
			return y;
		}
		if (swapLen == 0) {
			swapLen = std::max(1, static_cast<int>(0.003f * sr));
			swapLeft = swapLen;
		}
		// (mot5 son) `c` belongs to the voice that waits: the one that fades keeps its own.
		float y = active ? run(c, sr, false) * (static_cast<float>(swapLeft) / swapLen) : 0.f;
		if (--swapLeft <= 0 || !active) {
			int k = swapKind;
			swapKind = -1;
			swapLen = 0;
			begin(k, swapVel, swapKey, true);
		}
		return y;
	}

private:
	void begin(int k, float velocity, const acoustic::Key& kk, bool rest) {
		recent = 0.f;
		if (k != kind || rest) {
			for (int i = 0; i < kModes; i++)
				zr[i] = zi[i] = 0.f;
			nf.clear();
			bf.clear();
			bf2.clear();
			sf1.clear();
			sf2.clear();
			p1.clear();
			p2.clear();
			of1.clear();
			of2.clear();
			energy = sound = follow = sEnv = bEnv = bLp = oEnv = oSweep = sweep = 0.f;  // (relecture) oSweep: SIMMONS leaves semitones there, CUICA reads its envelope
			glide = bend = slide = 0.f;
			box.active = false;
			world.active = false;
			for (float& p : ph)
				p = 0.f;
		}
		kind = k;
		vel = velocity < 0.f ? 0.f : (velocity > 1.f ? 1.f : velocity);
		key = kk;
		fresh = true;
		active = true;
		hand = 1.f;
	}

public:
	/// An open hat closed by a closed one on another track (AUTO): it falls in 3 ms.
	void choke() {
		if (!active)
			return;
		chokeK = 1.f;
	}
	float chokeK = 0.f, chokeEnv = 1.f;

	float run(const lib::Controls& c, float sr, bool current) {
		if (current)
			last = c;
		const lib::Controls& k = last;
		if (isBox(kind))
			return runBox(k, sr);
		if (isWorld(kind))
			return runWorld(k, sr);
		if (fresh)
			setup(k, sr);
		if (--block <= 0) {
			block = kBlock;
			control(k, sr);
			if (!active)
				return 0.f;
		}
		samples++;
		float y = 0.f;
		// The strike, then its echoes.
		float x = 0.f, x2 = 0.f;
		if (malletAt < malletLen) {
			x = malletAmp * std::sin(lib::kPi * (malletAt + 0.5f) / malletLen) * (lib::kPi / (2.f * malletLen));
			malletAt++;
		}
		if (rehitWhich < 0)
			for (int i = 0; i < kRehits; i++)
				if (rehitAt[i] == samples) {
					rehitWhich = i;
					rehitPos = 0;
				}
		if (rehitWhich >= 0) {
			float r = rehitAmp[rehitWhich] * std::sin(lib::kPi * (rehitPos + 0.5f) / rehitLen) * (lib::kPi / (2.f * rehitLen));
			if (rehitBloom)
				x2 += r;
			else
				x += r;
			if (++rehitPos >= rehitLen) {
				rehitAt[rehitWhich] = -1;
				rehitWhich = -1;
			}
		}
		// The bloom: a noise, lowpassed, rising then falling, into the high group.
		if (bloom > 0.f) {
			if (bRising) {
				bEnv += (1.f - bEnv) * bAtkK;
				if (bEnv > 0.98f)
					bRising = false;
			}
			else
				bEnv *= bK;
			bLp += (noise.next() - bLp) * bLpK;
			x2 += bloom * bEnv * bLp;
		}
		// The particles: each collision a burst of noise (or a bar struck).
		float pOut = 0.f;
		if (energy > 0.f || sound > 1e-7f) {
			energy *= sysK;
			bool knock = knockNow;
			knockNow = false;
			if (knock || random01() < density) {
				float e = energy * (knock ? 1.f : 0.5f + 0.5f * random01());
				// (fix2) A denser grain is not a louder one: above the density of
				// the usine GRAIN (0.5) the collisions share the same sound.
				if (density > densRef)
					e *= densRef / density;
				if (particlesModal && split < n) {
					int bar = split + static_cast<int>(random01() * static_cast<float>((n - split) / 2)) * 2;
					bar = bar >= n - 1 ? split : bar;
					zr[bar] += e * exc2[bar];
					zr[bar + 1] += e * exc2[bar + 1];
				}
				else
					sound += e;
			}
			sound *= soundK;
			if (!particlesModal) {
				float pn = noise.next() * sound;
				p1.step(pn, pG1, 0.3f);
				p2.step(pn, pG2, 0.5f);
				pOut = 0.25f * p1.band + pMix2 * p2.band;
			}
		}
		// The partials.
		float lo = 0.f, hi = 0.f;
		for (int i = 0; i < n; i++) {
			float in = exc[i] * x + exc2[i] * x2;
			float r = zr[i] * cr[i] - zi[i] * ci[i] + in;
			float m = zr[i] * ci[i] + zi[i] * cr[i];
			zr[i] = r;
			zi[i] = m;
			if (i < split)
				lo += m;
			else
				hi += m;
		}
		y = lo + hi + pOut;
		if (ringMod != 0.f)
			y += ringMod * malletAmp * lib::fastTanh(lo / malletAmp) * lib::fastTanh(hi / malletAmp);  // bounded, linear in the velocity
		// The crack, the click, the stick.
		if (nEnv > 1e-6f) {
			nf.step(noise.next(), nG, nQ);
			y += nQ * nf.band * nEnv;
			nEnv *= nK;
		}
		// The wires follow the head.
		if (buzz > 0.f) {
			float a = std::fabs(lo);
			follow = a > follow ? a : follow * followK;
			float w = noise.next();
			bf.step(w, bG, 1.1f);
			bf2.step(bf.high, bG2, 1.3f);
			y += buzz * bf2.low * std::min(1.f, 3.f * follow);
		}
		// The sizzle (and the chatter of a half-open hat).
		if (sizzle > 0.f) {
			if (sRising) {
				sEnv += (sGoal - sEnv) * sAtk;
				if (sEnv > 0.98f * sGoal)
					sRising = false;
			}
			else
				sEnv *= sK;
			float w = noise.next();
			sf1.step(w, sG, 0.9f);
			sf2.step(sf1.high, sG2, 0.7f);
			float s = sf2.band + 0.6f * sf1.high;
			if (chatter > 0.f) {
				chatLp += (random01() - chatLp) * 0.02f;
				s *= 1.f - chatter + 2.f * chatter * chatLp;
			}
			y += sizzle * sEnv * s;
		}
		// The brush's sweep.
		if (sweep > 1e-5f) {
			sweepPhase += 1.7f / sr;
			if (sweepPhase >= 1.f)
				sweepPhase -= 1.f;
			swf.step(noise.next(), bG, 1.1f);
			float lfo = 0.55f + 0.45f * lib::fastSin(sweepPhase);
			y += 0.35f * sweep * lfo * swf.band;
		}
		// The oscillators.
		if (oEnv > 1e-6f)
			y += oscillators(k, sr);
		if (chokeK > 0.f) {
			chokeEnv *= chokeFall;
			y *= chokeEnv;
		}
		return gain * y;
	}

private:
	/// (lot 2412) A voice of boites/: its ten controls, the hat's choke, its rest.
	float runBox(const lib::Controls& c, float sr) {
		const float p[10] = {c.tune, c.decay, c.c1, c.c2, c.x[0], c.x[1], c.x[2], c.x[3], c.x[4], c.x[5]};
		if (fresh) {
			fresh = false;
			box.was *= chokeEnv;  // a choked hat struck again starts from what is heard
			chokeK = 0.f;
			chokeEnv = 1.f;
			chokeFall = std::exp(-1.f / (0.003f * sr));
			box.strike(boxKind(kind), vel, p, c.pitch, sr);
		}
		else
			box.set(p, c.pitch, c.press);
		float y = box.step();
		if (chokeK > 0.f) {
			chokeEnv *= chokeFall;
			y *= chokeEnv;
		}
		active = box.active && chokeEnv > 1e-4f;
		return y;
	}
	/// (lot 2512) A voice of monde/: as runBox; the voices of law 2 take their note in Core's key.
	float runWorld(const lib::Controls& c, float sr) {
		const float p[10] = {c.tune, c.decay, c.c1, c.c2, c.x[0], c.x[1], c.x[2], c.x[3], c.x[4], c.x[5]};
		if (fresh) {
			fresh = false;
			if (chokeK > 0.f)
				world.active = false;  // what a choke was fading is gone: from rest
			chokeK = 0.f;
			chokeEnv = 1.f;
			chokeFall = std::exp(-1.f / (0.003f * sr));
			const monde::Pitch q = monde::kPitch[kind - kWorldKind];
			world.strike(kind - kWorldKind, vel, p, c.pitch, q.law == 2 ? acoustic::noteHz(acoustic::keyNoteTuned(key, static_cast<int>(q.hz), c.tune)) : 0.f, sr);
		}
		else
			world.set(p, c.pitch, c.press);
		float y = world.step();
		if (chokeK > 0.f) {
			chokeEnv *= chokeFall;
			y *= chokeEnv;
		}
		active = world.active && chokeEnv > 1e-4f;
		return y;
	}
#include "Perc2.hpp"  // (reana3) the second block's voices, inside the voice
#include "Perc3.hpp"  // (v2 moteurs) the third block's voices, inside the voice
#include "PercSds.hpp"  // (lot 0312, percus) the fourth block's voices, inside the voice
#include "PercPetits.hpp"  // (lot 0312) the block of the lot's voices, inside the voice
	float chokeFall = 0.99f;
	static float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
	static float smooth(float x) {
		x = clamp01(x);
		return x * x * (3.f - 2.f * x);
	}
	static float svfG(float hz, float sr) { return std::tan(lib::kPi * std::min(hz, 0.45f * sr) / sr); }
	float random01() { return 0.5f * (noise.next() + 1.f); }

	/// The partials of a Plonk object struck at `pos` (as Acoustic.hpp).
	int object(int type, int count, float pos, int from, float share = 1.f) {
		const plonk::ModeTables& tab = plonk::ModeTables::get();
		float p = clamp01(pos) * (plonk::kPositions - 1);
		int p0 = std::min(static_cast<int>(p), plonk::kPositions - 2);
		float pf = p - p0;
		count = std::min(count, std::min(tab.count[type], kModes - from));
		double norm = 0.0;
		for (int i = 0; i < count; i++) {
			float r = tab.ratio[type][i];
			float s = (tab.shape[type][p0][i] + (tab.shape[type][p0 + 1][i] - tab.shape[type][p0][i]) * pf) / std::sqrt(r);
			ratio[from + i] = r;
			exc[from + i] = s;
			exc2[from + i] = 0.f;
			fixed[from + i] = false;
			norm += static_cast<double>(s) * s;
		}
		float inv = norm > 1e-9 ? static_cast<float>(share / std::sqrt(norm)) : 0.f;
		for (int i = 0; i < count; i++)
			exc[from + i] *= inv;
		return from + count;
	}
	int partial(int at, float r, float share, float seconds, bool isFixed = false, float share2 = 0.f) {
		if (at >= kModes)
			return at;
		ratio[at] = r;
		exc[at] = share;
		exc2[at] = share2;
		t60[at] = seconds;
		fixed[at] = isFixed;
		return at + 1;
	}
	void times(int from, int to, float seconds, float tilt) {
		for (int i = from; i < to; i++)
			t60[i] = seconds * std::pow(std::max(ratio[i], 0.05f), -tilt);
	}
	/// The cymbal's partials: `count` of them from `lo` to `hi` Hz (fixed
	/// frequencies, TUNE moves them through baseHz' ratio to 1), denser at the
	/// top, a deterministic jitter from `seed`; shares falling `tilt` per
	/// octave, the strike's share and the bloom's.
	int cymbal(int from, int count, float lo, float hi, uint32_t seed, float tilt, float seconds, float timeTilt, float share, float share2) {
		uint32_t s = seed * 2654435761u + 1u;
		auto rnd = [&]() {
			s ^= s << 13;
			s ^= s >> 17;
			s ^= s << 5;
			return static_cast<float>(s >> 8) / 16777216.f;
		};
		int m = from;
		for (int i = 0; i < count && m < kModes; i++) {
			float u = count > 1 ? static_cast<float>(i) / static_cast<float>(count - 1) : 0.f;
			float hz = lo * std::pow(hi / lo, std::pow(u, 0.75f)) * (1.f + 0.06f * (rnd() - 0.5f));
			float oct = std::log2(hz / lo);
			float g = std::exp2(-tilt * oct / 6.f) * (0.7f + 0.6f * rnd());
			float t = seconds * std::pow(hz / lo, -timeTilt);
			m = partial(m, hz / 1000.f, share * g, t, false, share2 * g);
		}
		return m;
	}
	void mallet(float seconds, float sr) {
		malletLen = std::max(1, static_cast<int>(seconds * sr));
		malletAt = 0;
		malletAmp = 0.25f + 0.75f * vel;
	}
	void burst(float level, float hz, float q, float seconds, float sr) {
		nEnv = level;
		nK = std::exp(-1.f / (std::max(seconds, 1e-4f) * sr));
		nG = svfG(hz, sr);
		nQ = 1.f / q;
	}
	void wires(float level, float hz, float lpHz, float release, float sr) {
		buzz = level;
		bG = svfG(hz, sr);
		bG2 = svfG(lpHz, sr);
		followK = std::exp(-1.f / (release * sr));
		wireRel = release;
		wireKey = 1.f;
	}
	void setSizzle(float level, float hpHz, float bpHz, float attack, float seconds, float sr) {
		sizzle = level * (0.35f + 0.65f * vel);  // a hard hit washes more
		sG = svfG(hpHz, sr);
		sG2 = svfG(bpHz, sr);
		sGoal = 1.f;
		if (attack > 0.f) {
			sRising = true;
			sAtk = 1.f - std::exp(-1.f / (attack * sr));
			sEnv = 0.25f;
		}
		else {
			sRising = false;
			sEnv = 1.f;
		}
		sT60 = seconds;
	}
	void setBloom(float level, float attack, float seconds, float lpHz, float sr) {
		bloom = level;
		bRising = true;
		bEnv = 0.f;
		bAtkK = 1.f - std::exp(-1.f / (attack * sr));
		bT60 = seconds;
		bLpK = 1.f - std::exp(-2.f * lib::kPi * lpHz / sr);
	}
	void rehits(int count, float first, float spacing, float amp, float decay, float sr, float len) {
		rehitLen = std::max(1, static_cast<int>(len * sr));
		float t = first, a = amp;
		for (int i = 0; i < kRehits; i++) {
			if (i < count) {
				rehitAt[i] = static_cast<int>(t * sr * (0.9f + 0.2f * random01()));
				rehitAmp[i] = a;
				t += spacing;
				a *= decay;
			}
			else
				rehitAt[i] = -1;
		}
	}

	void setup(const lib::Controls& c, float sr) {
		fresh = false;
		samples = 0;
		for (int i = 0; i < kModes; i++) {
			fixed[i] = false;
			exc[i] = exc2[i] = 0.f;
		}
		for (int& r : rehitAt)
			r = -1;
		rehitWhich = -1;
		rehitBloom = false;
		buzz = sizzle = bloom = chatter = ringMod = 0.f;
		nEnv = 0.f;
		bendRange = 0.f;
		slide = 0.f;
		stretchLo = 0.4f;
		stretchHi = 2.5f;
		dampTilt = 1.f;
		particlesModal = false;
		chokeK = 0.f;
		chokeEnv = 1.f;
		chokeFall = std::exp(-1.f / (0.003f * sr));
		oEnv = 0.f;
		float tune = c.tune, c2 = c.c2, v2 = vel * vel;
		float t12 = std::exp2((tune - 0.5f) * 2.f);  // +/- 12 semitones
		auto free12 = [&](float hz) { return hz * t12; };
		int m = 0;
		split = kModes;
		switch (kind) {
			// --- the cymbals -----------------------------------------------------------
			case HAT_C:
			case HAT_O:
			case HAT_PEDAL: {
				// Two thin cymbals face to face (14"): dense partials from 400 Hz
				// to 15 kHz, the sizzle of their rims. The PEDAL (CTRL 1) presses
				// them together: the times shrink while they ring (control()).
				// POSITION: 0 the tip on the top (light), 1 the shoulder on the edge.
				baseHz = t12 * 1000.f;
				float pos = c2;
				bool pedal = kind == HAT_PEDAL;
				m = cymbal(0, 10, pedal ? 300.f : 420.f, 3400.f, 11u, 2.f + 2.f * (1.f - pos), 0.9f, 0.35f, 0.5f, 0.f);
				split = m;
				m = cymbal(m, 14, 3600.f, 15500.f, 12u, 1.f, 0.7f, 0.45f, 0.35f + 0.2f * pos, 0.f);
				ringMod = 0.6f;
				// A stick on a cymbal: a contact of a tenth to a third of a millisecond (a hard hit the shortest).
				mallet((pedal ? 0.002f : 0.00012f + 0.0001f * pos) * (2.f - 1.5f * vel), sr);
				// The pressed rims keep a short high-frequency wash after the stick has gone.
				const float wash = pedal ? 0.5425f : (0.55f + 0.35f * pos) * (kind == HAT_C ? 1.55f : 1.f);
				setSizzle(wash * (0.6f + 0.4f * vel), 7000.f * t12, 9500.f * t12, 0.f, pedal ? 1.25f : kind == HAT_C ? 1.5f : 1.f, sr);
				burst((pedal ? 0.2f * (0.25f + 0.75f * vel) : 0.35f * vel), pedal ? 900.f : 5500.f, 0.8f, pedal ? 0.006f : 0.0015f, sr);
				stretchLo = 0.5f;
				stretchHi = 2.f;
			} break;
			case RIDE:
			case RIDE_BELL: {
				// A heavy 20": the ping of the stick, a long wash; the bell (POSITION
				// to 1) a few strong partials that ring, little wash.
				baseHz = t12 * 1000.f;
				float pos = c2, bell = smooth((pos - 0.55f) / 0.45f);
				m = cymbal(0, 12, 300.f, 3000.f, 21u, 1.5f, 5.f, 0.4f, 0.55f * (1.f - 0.6f * bell), 0.06f);
				// The bell's partials (est.: a dome, about 1 : 2.4 : 4.1 : 6.3 over 640 Hz).
				m = partial(m, 0.64f, 0.9f * bell, 4.f);
				m = partial(m, 1.54f, 0.7f * bell, 3.f);
				m = partial(m, 2.62f, 0.5f * bell, 2.2f);
				m = partial(m, 4.03f, 0.35f * bell, 1.6f);
				split = m;
				m = cymbal(m, kModes - m, 3200.f, 14000.f, 22u, 1.f, 3.f, 0.5f, 0.3f * (1.f - 0.5f * bell), 0.05f);
				ringMod = 0.3f * (1.f - 0.7f * bell);
				mallet((0.00015f + 0.0003f * bell) * (2.f - 1.5f * vel), sr);
				setSizzle((kind == RIDE_BELL ? 0.75f : 0.3f) * (1.f - 0.7f * bell), 5000.f * t12, 8000.f * t12, 0.f, 3.5f, sr);
				setBloom(0.002f * vel * (1.f - bell), 0.08f, 3.f, 3000.f, sr);
				burst((0.4f + 0.3f * bell) * vel, 6000.f, 0.8f, 0.0012f, sr);
				stretchLo = 0.3f;
				stretchHi = 2.2f;
				dampTilt = 0.6f;
			} break;
			case CRASH:
			case SPLASH:
			case CHINA: {
				// Thin cymbals struck on the edge: the energy climbs to the high
				// partials after the strike (the bloom), then a long wash. The
				// splash small and quick, the china with its turned-up edge
				// (the ring modulation strong, a trashy band of noise).
				baseHz = t12 * 1000.f;
				float pos = c2;
				bool splash = kind == SPLASH, china = kind == CHINA;
				float len = splash ? 1.1f : china ? 2.6f : 3.2f;
				float lo = splash ? 650.f : china ? 380.f : 330.f;
				m = cymbal(0, 11, lo, 3600.f, china ? 31u : splash ? 33u : 35u, 1.2f, len, 0.3f, 0.5f, 0.05f);
				split = m;
				m = cymbal(m, kModes - m, 3700.f, 15000.f, china ? 32u : splash ? 34u : 36u, 0.8f, 0.8f * len, 0.35f, 0.25f + 0.2f * (1.f - pos), 0.25f);
				ringMod = china ? 2.f : 0.6f;
				mallet((0.00018f + 0.0003f * pos) * (2.f - 1.5f * vel), sr);
				setSizzle((china ? 0.6f : splash ? 0.6975f : 0.45f) * (0.5f + 0.5f * vel), (china ? 3000.f : 4500.f) * t12, (china ? 5200.f : 7500.f) * t12, splash ? 0.003f : 0.03f,
				          0.85f * len, sr);
				setBloom(0.004f * (0.4f + 0.6f * vel), splash ? 0.03f : 0.07f, 0.6f * len, 5000.f, sr);
				burst(0.3f * vel, 4000.f, 0.7f, 0.002f, sr);
				stretchLo = 0.3f;
				stretchHi = 2.f;
				dampTilt = 0.5f;
			} break;
			// --- the 909's, by synthesis -------------------------------------------------
			case H909_CH:
			case H909_OH:
			case H909_RIDE:
			case H909_CRASH: {
				// Six square waves (the 808's bank for the hats; a wider one for the
				// ride and the crash, est.), their low partials taken down, and a white
				// noise, through a high-pass with a floor under it and a low-pass;
				// 6 bits, held at 32 kHz (est.). The hats: one sound, two
				// envelopes; the ride's ping; the crash with a short swell.
				// (28/12) Fitted on recordings of the machine (Ableton's core library and a pack, ten hits):
				// the third-octaves from 500 Hz up (3 to 3.6 dB off, 4.5 to 6.2 before, too bright and nothing
				// under 3 kHz) and how far the partials stand out of the noise (13, 17, 17 dB; 8 to 10 before).
				struct Metal { float noise, pre, hp, hpQ, floor, band, lp, lpQ, feed, dbNoise, dbMetal; };
				static const Metal hatM = {0.42f, 2910.f, 5760.f, 0.63f, 0.353f, 0.29f, 7240.f, 0.86f, 2.4f, -6.5f, 2.5f};
				static const Metal rideM = {0.21f, 2810.f, 8800.f, 0.96f, 0.067f, 0.23f, 9130.f, 0.69f, 3.2f, -9.f, 0.f};
				static const Metal crashM = {0.28f, 3340.f, 4380.f, 1.68f, 0.692f, 0.48f, 9300.f, 0.57f, 1.4f, -8.f, 0.f};
				static const float hatHz[6] = {205.3f, 304.4f, 369.6f, 522.7f, 540.f, 800.f};
				static const float cymHz[6] = {263.f, 400.f, 421.f, 474.f, 587.f, 845.f};
				bool hat = kind == H909_CH || kind == H909_OH;
				const float* f = hat ? hatHz : cymHz;
				float ratio909 = (kind == H909_RIDE ? 1.65f : kind == H909_CRASH ? 1.25f : 1.f) * t12;
				for (int i = 0; i < 6; i++)
					oscHz[i] = f[i] * ratio909;
				const Metal& m9 = hat ? hatM : kind == H909_RIDE ? rideM : crashM;
				const float knob = kind == H909_CH ? c.c1 : clamp01(c.c1 - c.press);  // the pressure closes the others: control()
				// TONE turns the slope: down, more of the floor under the high-pass and the top closed; up, the floor gone
				// and both corners higher. Moving the two corners alone was TUNE again (1.2 to 2.2 dB from one of its
				// places; 3.8 to 5.6 now on the hats). In the middle: as before.
				const float darker = std::max(0.f, 1.f - 2.f * clamp01(knob)), brighter = std::max(0.f, 2.f * clamp01(knob) - 1.f);
				const float under = (1.f + 2.f * darker) * (1.f - brighter);
				// METAL: the noise alone, the machine's mix in the middle, the oscillators alone; at one level.
				const float side = 2.f * c2 - 1.f;
				oNoise = side < 0.f ? m9.noise - (1.f - m9.noise) * side : m9.noise * (1.f - side);
				oFeed = m9.feed * std::exp2((side < 0.f ? -side * m9.dbNoise : side * m9.dbMetal) / 6.02f);
				oPreK = std::min(1.f, 2.f * lib::kPi * m9.pre * t12 / sr);
				oLow = m9.floor * under;
				oBand = m9.band * under;
				oK1 = 1.f / m9.hpQ;
				oK2 = 1.f / m9.lpQ;
				oG = svfG(std::min(16000.f, m9.hp * std::exp2(0.6f * brighter - 0.5f * darker) * t12), sr);
				oG2 = svfG(std::min(16000.f, m9.lp * std::exp2(0.6f * brighter - 1.2f * darker) * t12), sr);
				oEnv = oTop = 0.25f + 0.75f * vel;
				oAtk = kind == H909_CRASH ? 1.f - std::exp(-1.f / (0.004f * sr)) : 1.f;
				oHoldPh = 0.f;
				oSweep = 0.f;
				n = 0;
				gain = kLevel[kind];
				keyHz = -1.f;
				block = 0;
				return;
			}
			// --- the acoustic kit -----------------------------------------------------
			case AK_KICK: {
				// A 22" bass drum: the batter head's partials (struck off-centre
				// by the beater), the air of the shell (est. 0.72 of the
				// fundamental), the beater's click (BEATER: felt .. plastic),
				// DAMP (the pillow inside, 0.25 by default).
				baseHz = free12(55.f);
				m = object(plonk::DRUMHEAD, 10, 0.75f, 0);
				times(0, m, 1.f, 0.9f);
				m = partial(m, 0.72f, 0.5f, 0.3f);
				split = m;
				mallet(lib::lerp(0.006f, 0.0018f, c2) * (1.4f - 0.6f * vel), sr);
				glide = 2.5f * v2;
				glideTau = 0.035f;
				burst((0.06f + 0.3f * c2) * vel, lib::lerp(2200.f, 4200.f, c2), 0.8f, 0.003f, sr);
				dampTilt = 1.4f;
			} break;
			case AK_SNARE: {
				// A 14" snare: the head's partials, the wires under the lower head
				// (WIRES), STROKE 0 the centre .. 0.7 near the edge .. 1 the
				// rimshot (the rim's crack, the head's high partials). A soft hit
				// is mostly wires (a ghost note).
				baseHz = free12(185.f);
				float s = c2, rim = smooth((s - 0.75f) / 0.25f);
				m = object(plonk::DRUMHEAD, 12, lib::lerp(0.92f, 0.12f, std::min(s, 0.9f) / 0.9f), 0);
				times(0, m, 0.32f, 0.6f);
				m = partial(m, 1.62f, 0.15f, 0.12f);  // the shell (est.)
				split = m;
				mallet((0.0016f - 0.0008f * rim) * (1.4f - 0.7f * vel), sr);
				glide = 1.2f * v2;
				glideTau = 0.02f;
				float w = c.x[0];
				wires((0.25f + 0.85f * w) * (1.f + 0.6f * (1.f - vel)), 3500.f, 9000.f, 0.07f + 0.08f * w, sr);
				burst((0.12f + 0.9f * rim) * vel, lib::lerp(2600.f, 1800.f, rim), 0.9f, 0.003f + 0.004f * rim, sr);
				dampTilt = 0.8f;
			} break;
			case AK_XSTICK: {
				// The stick laid on the head, its butt on the rim: a wooden click,
				// the hollow of the shell, little of the head. TONE: the click's pitch.
				baseHz = free12(185.f);
				m = object(plonk::DRUMHEAD, 6, 0.2f, 0, 0.25f);
				times(0, m, 0.12f, 0.6f);
				split = m;
				m = partial(m, lib::expo(1300.f, 2600.f, c2) * t12, 0.9f, 0.05f, true);
				m = partial(m, lib::expo(1300.f, 2600.f, c2) * 2.7f * t12, 0.4f, 0.03f, true);
				m = partial(m, 0.52f, 0.35f, 0.06f);
				mallet(0.0004f * (1.4f - 0.7f * vel), sr);
				burst(0.5f * vel, 3200.f, 1.f, 0.0015f, sr);
			} break;
			case AK_TOM_HI:
			case AK_TOM_MID:
			case AK_TOM_FLOOR: {
				// Toms of 10", 13", 16": the head's partials and the pitch that
				// falls after a hard hit; POSITION 0 the edge .. 1 the centre.
				float hz = kind == AK_TOM_HI ? 196.f : kind == AK_TOM_MID ? 147.f : 98.f;
				float len = kind == AK_TOM_HI ? 0.55f : kind == AK_TOM_MID ? 0.7f : 0.9f;
				baseHz = free12(hz);
				m = object(plonk::DRUMHEAD, 12, c2, 0);
				times(0, m, len, 0.7f);
				m = partial(m, 1.45f, 0.12f, 0.2f);  // the shell (est.)
				split = m;
				mallet(0.0022f * (1.4f - 0.7f * vel), sr);
				glide = 2.2f * v2;
				glideTau = 0.06f;
				burst(0.18f * vel, 2500.f, 0.8f, 0.002f, sr);
			} break;
			case AK_BRUSH: {
				// The wire brush: a tap (a short spray of noise and a little of
				// the head and the wires), and the sweep: the circular stir that
				// goes on while CTRL 1 (the pressure) holds (control()).
				baseHz = free12(185.f);
				m = object(plonk::DRUMHEAD, 8, 0.4f, 0, 0.35f);
				times(0, m, 0.2f, 0.6f);
				split = m;
				mallet(0.0045f, sr);
				wires(0.5f + 0.6f * c.x[0], 3500.f, 8000.f, 0.06f, sr);
				burst(0.9f * (0.3f + 0.7f * vel), lib::expo(1740.f, 5220.f, c2), 0.6f, 0.018f + 0.02f * vel, sr);
				bG = svfG(lib::expo(1800.f, 5000.f, c2), sr);
			} break;
			// --- the orchestra -----------------------------------------------------
			case TIMPANI: {
				// The kettle's air loads the head: its partials 1 : 1.50 : 1.98 :
				// 2.44 : 2.94 [Rossing], the (0,1) mode quick and low; in Core's
				// key (C2 .. B2 the root); the pedal (BEND, the pressure) up to a
				// fourth; MALLET from felt to wood.
				baseHz = acoustic::noteHz(acoustic::keyNoteTuned(key, 36, tune));
				static const float r[6] = {1.f, 1.5f, 1.98f, 2.44f, 2.94f, 3.42f};
				static const float g[6] = {1.f, 0.6f, 0.45f, 0.3f, 0.2f, 0.12f};
				for (int i = 0; i < 6; i++)
					m = partial(m, r[i], g[i] * (i == 0 ? 1.f : 0.6f + 0.6f * c2), 3.f * std::pow(r[i], -1.1f));
				m = partial(m, 0.62f, 0.35f, 0.12f);
				split = m;
				mallet(lib::lerp(0.009f, 0.0015f, c2) * (1.4f - 0.7f * vel), sr);
				burst(0.1f * c2 * vel, 2500.f, 0.8f, 0.002f, sr);
				glide = 0.4f * v2;
				glideTau = 0.05f;
				bendRange = 5.f;
				stretchLo = 0.3f;
				stretchHi = 2.f;
			} break;
			case CONCERT_BD: {
				baseHz = free12(48.f);
				m = object(plonk::DRUMHEAD, 12, c2, 0);
				times(0, m, 1.6f, 0.8f);
				split = m;
				mallet(0.012f * (1.4f - 0.7f * vel), sr);
				glide = 1.f * v2;
				glideTau = 0.08f;
				stretchLo = 0.3f;
			} break;
			case TRIANGLE: {
				// A steel bar bent in three: the free bar's partials, each a pair
				// a little apart (the bends break the symmetry, est.), a long ring.
				baseHz = free12(1250.f);
				const plonk::ModeTables& tab = plonk::ModeTables::get();
				int cnt = std::min(7, tab.count[plonk::BEAM]);
				for (int i = 0; i < cnt; i++) {
					float rr = tab.ratio[plonk::BEAM][i];
					float s = (0.6f + 0.4f * c2) / std::sqrt(rr);
					m = partial(m, rr, s, 0.f);
					m = partial(m, rr * 1.004f, 0.8f * s, 0.f);
				}
				times(0, m, 4.5f, 0.25f);
				split = m;
				mallet(0.0004f * (1.6f - 0.9f * vel), sr);
				burst(0.4f * v2, 7000.f, 1.f, 0.001f, sr);
				stretchLo = 0.15f;
				stretchHi = 2.f;
				dampTilt = 0.3f;
			} break;
			case GONG:
			case TAMTAM: {
				// A large plate struck in the middle: the low partials first, then
				// the energy climbs into the high ones over a second (the bloom,
				// BLOOM: how much). The gong has its pitch (the boss), the tam-tam
				// none and a strong bloom.
				bool tam = kind == TAMTAM;
				float b = c2;
				baseHz = free12(tam ? 70.f : 110.f);
				if (!tam) {
					m = partial(m, 1.f, 1.f, 6.f);
					m = partial(m, 1.003f, 0.5f, 5.f);
					m = partial(m, 2.02f, 0.35f, 3.f);
				}
				m = object(plonk::PLATE, tam ? 12 : 9, 0.5f, m, tam ? 0.8f : 0.5f);
				times(tam ? 0 : 3, m, tam ? 5.f : 3.f, 0.5f);
				split = m;
				m = cymbal(m, kModes - m, tam ? 900.f : 1200.f, 7000.f, tam ? 41u : 42u, 0.6f, tam ? 6.f : 3.5f, 0.45f, 0.02f, 1.f);
				ringMod = tam ? 0.6f : 0.3f;
				mallet((tam ? 0.012f : 0.01f) * (1.6f - 1.f * vel), sr);
				burst(0.15f * v2, 2500.f, 0.8f, 0.004f, sr);
				setBloom((0.25f + 0.75f * b) * (0.3f + 0.7f * vel) * 0.004f, tam ? 0.5f : 0.3f, tam ? 4.f : 2.5f, 3000.f, sr);
				stretchLo = 0.2f;
				stretchHi = 1.6f;
				dampTilt = 0.4f;
			} break;
			case TAIKO: {
				// The big drum: a thick cow-hide head on a wooden body, a heavy
				// stick; POSITION 0 the centre (the boom) .. 1 the rim (the "ka",
				// the wood of the body).
				float p = c2, ka = smooth((p - 0.7f) / 0.3f);
				baseHz = free12(73.f);
				m = object(plonk::DRUMHEAD, 12, lib::lerp(0.95f, 0.2f, std::min(p, 0.7f) / 0.7f), 0, 1.f - 0.85f * ka);
				times(0, m, 0.9f, 0.8f);
				split = m;
				m = object(plonk::BEAM, 4, 0.3f, m, 0.15f + 0.9f * ka);
				for (int i = split; i < m; i++) {
					ratio[i] = ratio[i] * 620.f * t12;
					fixed[i] = true;
				}
				times(split, m, 0.09f, 0.3f);
				mallet((0.004f - 0.003f * ka) * (1.4f - 0.7f * vel), sr);
				glide = 2.f * v2;
				glideTau = 0.05f;
				burst((0.2f + 0.5f * ka) * vel, 1800.f, 0.8f, 0.003f, sr);
			} break;
			// --- Latin --------------------------------------------------------------
			case TIMBALE: {
				// A thin head on a steel shell: it rings; STROKE 0 the head .. 0.5
				// the rimshot .. 1 the paila (the stick on the shell: metal).
				float s = c2, rim = smooth(1.f - std::fabs(s - 0.5f) * 3.f), paila = smooth((s - 0.65f) / 0.35f);
				baseHz = free12(392.f);
				m = object(plonk::DRUMHEAD, 10, 0.35f, 0, 1.f - 0.85f * paila);
				times(0, m, 0.6f, 0.6f);
				split = m;
				m = partial(m, 2100.f * t12, 0.25f + 0.6f * paila, 0.45f, true);
				m = partial(m, 3300.f * t12, 0.2f + 0.5f * paila, 0.35f, true);
				m = partial(m, 4700.f * t12, 0.15f + 0.4f * paila, 0.25f, true);
				mallet(0.0007f * (1.4f - 0.7f * vel), sr);
				burst((0.15f + 0.8f * rim) * vel, 3500.f, 0.8f, 0.003f, sr);
			} break;
			case AGOGO: {
				// Two cone bells on a handle: BELL below 0.5 the low one, above
				// the high one (a fourth up, est.); DAMP the hand squeezing them.
				float hz = c2 < 0.5f ? 784.f : 1046.5149f;  // 5 semitones, as Scale.hpp counts them
				baseHz = free12(hz);
				static const float r[5] = {1.f, 2.42f, 3.95f, 5.63f, 7.4f};
				static const float g[5] = {1.f, 0.55f, 0.35f, 0.2f, 0.1f};
				for (int i = 0; i < 5; i++)
					m = partial(m, r[i], g[i], 0.7f * std::pow(r[i], -0.5f));
				m = partial(m, 1.006f, 0.4f, 0.6f);
				split = m;
				mallet(0.0004f * (1.4f - 0.7f * vel), sr);
				burst(0.3f * vel, 5000.f, 1.f, 0.001f, sr);
			} break;
			case CUICA: {
				// The friction drum: a stick rubbed inside pulls the head (a
				// rich tone through the head's resonances); the rub rises at its
				// start (SLIDE: how far), the thumb on the head raises it (BEND).
				baseHz = free12(520.f);
				oEnv = 0.25f + 0.75f * vel;
				oAtk = 1.f - std::exp(-1.f / (0.008f * sr));
				slide = -lib::lerp(2.f, 12.f, c2) * (0.6f + 0.4f * vel);
				slideTau = 0.05f;
				cuicaLen = lib::expo(0.06f, 0.5f, c.decay);
				oG = svfG(baseHz * 1.9f, sr);
				oG2 = svfG(1100.f * t12, sr);
				bendRange = 12.f;
				n = 0;
				gain = kLevel[kind];
				keyHz = -1.f;
				block = 0;
				return;
			}
			case SURDO: {
				baseHz = free12(62.f);
				m = object(plonk::DRUMHEAD, 12, c2, 0);
				times(0, m, 1.1f, 0.8f);
				split = m;
				mallet(0.008f * (1.4f - 0.7f * vel), sr);
				glide = 1.5f * v2;
				glideTau = 0.06f;
				burst(0.1f * vel, 1500.f, 0.8f, 0.003f, sr);
			} break;
			case PANDEIRO:
			case TALKING:
			case CONGA:
			case BONGO:
			case DHOL:
			case MRIDANGAM: {
				skins(c, sr, m, t12, v2);
				m = n;
			} break;
			case CABASA:
			case SHEKERE: {
				// PhISEM [Cook]: steel beads on a ridged cylinder (cabasa: bright,
				// short), or seeds netted round a gourd (shekere: the gourd's low
				// body under them, GOURD).
				bool sh = kind == SHEKERE;
				energy = std::min(1.f, energy + 0.6f * vel + 0.4f * v2);
				float hz = (sh ? 2900.f : 5600.f) * t12 * (0.9f + 0.2f * vel);
				pG1 = svfG(hz, sr);
				pG2 = svfG((sh ? 1.45f : 1.7f) * hz, sr);
				pMix2 = sh ? 0.2f : 0.12f;
				soundK = std::exp(-1.f / ((sh ? 0.005f : 0.0025f) * sr));
				if (sh) {
					baseHz = free12(330.f);
					m = partial(m, 1.f, 0.6f * c2, 0.12f);
					m = partial(m, 2.3f, 0.2f * c2, 0.06f);
					split = m;
					mallet(0.006f, sr);
				}
				else
					split = 0;
			} break;
			case CASTANETS: {
				// Two hollow shells clapped: a short wooden ring; ROLL 0 one click
				// .. 1 four (the carretilla).
				baseHz = free12(2300.f);
				m = object(plonk::BEAM, 3, 0.35f, 0);
				times(0, m, 0.06f, 0.3f);
				m = partial(m, 0.55f, 0.4f, 0.05f);
				split = m;
				mallet(0.0003f * (1.4f - 0.7f * vel), sr);
				burst(0.3f * vel, 4500.f, 1.f, 0.001f, sr);
				int rolls = static_cast<int>(c2 * 3.99f);
				rehits(rolls, 0.025f, 0.022f, 0.8f * (0.25f + 0.75f * vel), 0.85f, sr, 0.0003f);
			} break;
			case CHIMES: {
				// Wind chimes [Cook]: eight tubes in Core's key (a high octave),
				// each two partials of a free bar; the wind (SHAKE, the pressure)
				// knocks them at random; SPREAD the range they span.
				particlesModal = true;
				energy = std::min(1.f, energy + 0.5f * vel + 0.5f * v2);
				knockNow = true;  // (fix2) at any velocity, the stroke knocks a tube
				split = 0;
				baseHz = 1.f;
				for (int b = 0; b < 8; b++) {
					float tb = tune + (static_cast<float>(b) - 3.5f) * (0.03f + 0.09f * c2);
					float hz = acoustic::noteHz(acoustic::keyNoteTuned(key, 84, tb));  // (fix2) in Core's tuning
					m = partial(m, hz, 0.f, 2.5f, true, 1.f);
					m = partial(m, hz * 2.756f, 0.f, 0.9f, true, 0.45f);
				}
				soundK = 0.f;
				stretchLo = 0.25f;
				stretchHi = 2.5f;
			} break;
			case SIMMONS: {
				// The SDS-V tom: an oscillator whose pitch sweeps down from BEND
				// (up to two octaves), a filtered noise (NOISE, the pressure), the click.
				baseHz = free12(131.f);
				oSweep = lib::lerp(0.f, 24.f, c2);
				oSweepK = std::exp(-1.f / (lib::expo(0.04f, 0.4f, c.decay) * sr));
				oEnv = 0.25f + 0.75f * vel;
				oK = std::exp(-1.f / (lib::expo(0.08f, 1.2f, c.decay) * 0.25f * sr));
				oG = svfG(2200.f, sr);
				oAtk = 1.f;
				ph[0] = 0.f;
				burst(0.6f * vel, 3000.f, 1.f, 0.001f, sr);
				n = 0;
				gain = kLevel[kind];
				keyHz = -1.f;
				block = 0;
				return;
			}
			default:
				if (blockS(kind) && setupS(c, sr, t12)) {  // (lot 0312, percus) PercSds.hpp: an oscillator voice
					n = 0;
					gain = kLevel[kind];
					keyHz = -1.f;
					block = 0;
					return;
				}
				if (blockP(kind) && setupP(c, sr, t12)) {  // (lot 0312) PercPetits.hpp: an oscillator voice
					n = 0;
					gain = kLevel[kind];
					keyHz = -1.f;
					block = 0;
					return;
				}
				if (block3(kind) && setup3(c, sr, t12)) {  // (v2 moteurs) Perc3.hpp: an oscillator voice
					n = 0;
					gain = kLevel[kind];
					keyHz = -1.f;
					block = 0;
					return;
				}
				if (block2(kind) && setup2(c, sr, m, t12, v2)) {  // (reana3) Perc2.hpp: an oscillator voice
					n = 0;
					gain = kLevel[kind];
					keyHz = -1.f;
					block = 0;
					return;
				}
				break;
		}
		n = m;
		if (split > n)
			split = n;
		for (int i = 0; i < n; i++)
			if (!(t60[i] > 0.f))
				t60[i] = 0.1f;
		gain = kLevel[kind];
		keyHz = -1.f;
		block = 0;
		bend = bendRange * clamp01(c.c1);
	}

	/// The hand drums and the frame drum (skins on one or two heads).
	void skins(const lib::Controls& c, float sr, int& m, float t12, float v2) {
		float c2 = c.c2, tune = c.tune;
		(void) tune;
		auto free12 = [&](float hz) { return hz * t12; };
		m = 0;
		switch (kind) {
			case PANDEIRO: {
				// The Brazilian frame drum and its platinelas: STROKE 0 the thumb
				// (the bass, middle), 0.5 the fingertips, 1 the slap at the edge
				// (the crack); the jingles answer, and collide again.
				float s = c2;
				baseHz = free12(210.f);
				m = object(plonk::DRUMHEAD, 8, lib::lerp(0.95f, 0.15f, s), 0);
				times(0, m, 0.3f, 0.6f);
				split = m;
				static const float zill[8] = {2950.f, 3870.f, 4720.f, 5640.f, 6380.f, 7310.f, 8240.f, 9480.f};
				float jg = (0.25f + 0.5f * s) * std::sqrt(vel) * 0.3f;
				for (int i = 0; i < 8; i++)
					m = partial(m, zill[i] * (1.f + 0.04f * (random01() - 0.5f)) * std::sqrt(t12), jg, 0.3f, true, jg);
				mallet(lib::lerp(0.004f, 0.0009f, s) * (1.4f - 0.7f * vel), sr);
				rehitBloom = true;
				rehits(3, 0.005f, 0.006f, 0.6f * vel, 0.55f, sr, 0.0008f);
				burst(0.6f * smooth((s - 0.6f) / 0.4f) * vel, 3000.f, 0.8f, 0.004f, sr);
				setSizzle(0.12f * s * vel, 6000.f, 8000.f, 0.f, 0.25f, sr);
			} break;
			case TALKING: {
				// The hourglass drum: the cords between its heads; squeezing them
				// (BEND, the pressure) raises the pitch up to a sixth; a curved
				// stick; left alone, the pitch falls a little after the strike.
				baseHz = free12(150.f);
				m = object(plonk::DRUMHEAD, 9, c2, 0);
				times(0, m, 0.55f, 0.7f);
				split = m;
				mallet(0.0018f * (1.4f - 0.7f * vel), sr);
				glide = 1.5f * v2;
				glideTau = 0.08f;
				bendRange = 9.f;
			} break;
			case CONGA:
			case BONGO: {
				// STROKE: 0 the bass (the palm in the middle), 0.33 the open tone
				// (fingers at the edge), 0.66 the muff (closed: the hand stays),
				// 1 the slap (the crack).
				float s = c2;
				bool bongo = kind == BONGO;
				float open = smooth(1.f - std::fabs(s - 0.33f) * 3.f), muff = smooth(1.f - std::fabs(s - 0.66f) * 4.f), slap = smooth((s - 0.75f) / 0.25f),
				      bass = smooth((0.25f - s) / 0.25f);
				baseHz = free12(bongo ? 392.f : 196.f);
				float pos = bass > 0.f ? lib::lerp(0.25f, 0.95f, bass) : lib::lerp(0.25f, 0.1f, slap);
				m = object(plonk::DRUMHEAD, 10, pos, 0);
				times(0, m, (bongo ? 0.3f : 0.45f) * (1.f - 0.75f * muff) * (1.f - 0.5f * slap), 0.7f);
				m = partial(m, 0.42f, 0.9f * bass, 0.25f);
				split = m;
				mallet(lib::lerp(0.004f, 0.0008f, std::max(open * 0.6f, slap)) * (1.4f - 0.7f * vel), sr);
				glide = 0.8f * v2;
				glideTau = 0.03f;
				burst((0.75f * slap + 0.3f * open) * v2, bongo ? 3500.f : 2800.f, 0.7f, 0.005f, sr);
			} break;
			case DHOL: {
				// Two heads: the bass side (the dagga, a heavy boom that falls)
				// and the treble side (the tilli, a thin cane: a crisp crack).
				// SIDE 0 the bass alone .. 1 the treble alone, between both.
				float s = c2;
				baseHz = free12(78.f);
				m = object(plonk::DRUMHEAD, 8, 0.8f, 0, 1.f - s);
				times(0, m, 0.7f, 0.8f);
				split = m;
				int from = m;
				m = object(plonk::DRUMHEAD, 8, 0.25f, m, 0.4f + 0.6f * s);
				for (int i = from; i < m; i++)
					ratio[i] *= 4.6f;
				times(from, m, 0.25f * std::pow(4.6f, 0.6f), 0.6f);
				mallet(lib::lerp(0.006f, 0.0008f, s) * (1.4f - 0.7f * vel), sr);
				glide = 3.f * v2 * (1.f - s);
				glideTau = 0.07f;
				burst(0.5f * s * vel, 3500.f, 0.8f, 0.003f, sr);
			} break;
			case MRIDANGAM: {
				// The right head is loaded as the tabla's (harmonic partials
				// [Raman]); STROKE 0 the thom (the left bass head, its pitch
				// rising), 0.5 the nam (the harmonics ring), 1 the ta (muted,
				// crisp).
				float s = c2, thom = smooth((0.35f - s) / 0.35f), ta = smooth((s - 0.65f) / 0.35f);
				baseHz = free12(277.f);
				static const float r[6] = {1.f, 2.f, 3.01f, 4.02f, 5.04f, 6.1f};
				for (int i = 0; i < 6; i++)
					m = partial(m, r[i], (1.f - thom) * (i == 0 ? 0.6f : 0.75f / std::sqrt(static_cast<float>(i + 1))), 0.f);
				times(0, m, 1.2f * (1.f - 0.8f * ta), 0.4f);
				split = m;
				int from = m;
				m = object(plonk::DRUMHEAD, 6, 0.9f, m, 1.1f * thom);
				for (int i = from; i < m; i++)
					ratio[i] *= 0.33f;
				times(from, m, 0.5f, 0.8f);
				mallet(lib::lerp(0.0015f, 0.0007f, ta) * (1.4f - 0.7f * vel), sr);
				glide = -2.5f * thom * v2;
				glideTau = 0.06f;
				burst((0.1f + 0.5f * ta) * vel, 4500.f, 1.f, 0.002f, sr);
			} break;
			default: break;
		}
		n = m;
	}

	/// The oscillators of the 909, the Simmons and the cuíca, one sample.
	float oscillators(const lib::Controls& c, float sr) {
		if (blockS(kind))
			return oscS(c, sr);  // (lot 0312, percus)
		if (blockP(kind))
			return oscP(c, sr);  // (lot 0312)
		if (block3(kind))
			return osc3(c, sr);  // (v2 moteurs)
		if (block2(kind))
			return osc2(c, sr);  // (reana3)
		float pitchR = pitchKeep.exp2(c.pitch);
		if (kind == SIMMONS) {
			float hz = baseHz * pitchR * std::exp2(oSweep / 12.f);
			oSweep *= oSweepK;
			ph[0] += hz / sr;
			if (ph[0] >= 1.f)
				ph[0] -= 1.f;
			// A triangle-ish sine (the SDS-V's VCO through its shaper).
			float tone = lib::fastSin(ph[0]);
			float nz = noise.next();
			of1.step(nz, oG, 1.2f);
			float mix = clamp01(c.c1);
			float y = oEnv * ((1.f - 0.5f * mix) * tone + 0.9f * mix * of1.low);
			oEnv *= oK;
			return y;
		}
		if (kind == CUICA) {
			float t = static_cast<float>(samples) / sr;
			float hz = baseHz * pitchR * std::exp2((slide + bend) / 12.f);
			ph[0] += hz / sr;
			if (ph[0] >= 1.f)
				ph[0] -= 1.f;
			// The stick-slip: a sawtooth, its edge softened (polyBLEP).
			float dt = hz / sr, p = ph[0];
			float saw = 2.f * p - 1.f;
			if (p < dt) {
				float u = p / dt;
				saw -= u + u - u * u - 1.f;
			}
			else if (p > 1.f - dt) {
				float u = (p - 1.f) / dt;
				saw -= u * u + u + u + 1.f;
			}
			of1.step(saw, oG, 0.25f);
			of2.step(saw, oG2, 0.5f);
			float rub = t < cuicaLen ? 1.f : std::exp(-(t - cuicaLen) / 0.03f);
			oSweep += (rub - oSweep) * oAtk;
			float y = oEnv * oSweep * (0.7f * of1.band + 0.35f * of2.band);
			if (t > cuicaLen + 0.3f)
				oEnv = 0.f;
			return y;
		}
		// The 909: six squares and the noise, filtered, quantised, held at 32 kHz.
		float sq = 0.f;
		for (int i = 0; i < 6; i++) {
			ph[i] += oscHz[i] * pitchR / sr;
			if (ph[i] >= 1.f)
				ph[i] -= 1.f;
			sq += ph[i] < 0.5f ? 1.f : -1.f;
		}
		oPre += (sq - oPre) * oPreK;
		float x = (1.f - oNoise) * (sq - oPre) * (1.f / 3.f) + oNoise * noise.next();
		of1.step(x, oG, oK1);
		of2.step(of1.high + oBand * of1.band + oLow * x, oG2, oK2);
		// The sample: 6 bits, held at 32 kHz; then the envelope (the machine's VCA,
		// after the converter: what DECAY and the pressure do, oK), which lets go at
		// 5 %, as the 909's others: 410 and 625 ms to -20 and -60 dB (recorded 362 and 585).
		oHoldPh += 32000.f / sr;
		if (oHoldPh >= 1.f) {
			oHoldPh -= 1.f;
			float v = oFeed * of2.low;
			v = v < -1.f ? -1.f : (v > 1.f ? 1.f : v);
			oHold = std::round(v * 32.f) * (1.f / 32.f);
		}
		if (oAtk < 1.f && oSweep < 1.f)
			oSweep += (1.f - oSweep) * oAtk;
		else
			oSweep = 1.f;
		float y = std::max(0.f, oEnv - 0.05f * oTop) * (1.f / 0.95f) * oSweep * oHold;
		oEnv *= oK;
		return y;
	}

	void control(const lib::Controls& c, float sr) {
		float dt = kBlock / sr;
		if (glide != 0.f) {
			glide *= std::exp(-dt / glideTau);
			if (std::fabs(glide) < 1e-3f)
				glide = 0.f;
		}
		if (slide != 0.f) {
			slide *= std::exp(-dt / slideTau);
			if (std::fabs(slide) < 1e-3f)
				slide = 0.f;
		}
		int c1k = ctrl1Of(kind);
		float c1 = clamp01(c.c1);
		float damp = 0.f, mul = 1.f;
		if (c1k == C1_BEND)
			bend += (bendRange * c1 - bend) * (1.f - std::exp(-dt / 0.025f));
		else if (c1k == C1_DAMP)
			damp = c1;
		float stretch = lib::expo(stretchLo, stretchHi, c.decay);
		// The hats: the pedal presses the cymbals together while they ring.
		if (c1k == C1_PEDAL) {
			float open = 1.f - c1;
			mul = lib::expo(0.06f, 1.f, std::pow(open, 0.6f));
			chatter = open > 0.08f && open < 0.85f ? 0.9f * smooth(std::min(open, 0.85f - open) * 6.f) : 0.f;
			damp = 0.f;
		}
		else if (kind == HAT_PEDAL)
			mul = lib::expo(0.05f, 0.5f, c1);  // SPLASH: the foot lets them ring
		if (damp > 0.f)
			mul *= lib::expo(1.f, 0.03f, damp);
		// The sizzle, the bloom and the oscillators fall with the same times.
		if (sizzle > 0.f && !sRising)
			sK = std::exp(-6.9f * dt / std::max(0.01f, sT60 * stretch * mul) / kBlock);
		if (buzz > 0.f) {  // the wires fall with the head when DECAY or the hand shorten it
			float whole = std::min(1.f, stretch * mul);
			if (whole > 0.999f)
				whole = 1.f;
			if (whole != wireKey) {
				wireKey = whole;
				followK = std::exp(-1.f / (std::max(0.001f, wireRel * whole) * sr));
			}
		}
		if (bloom > 0.f && damp > 0.3f)
			bRising = false;  // the hand stops the swell too
		if (bloom > 0.f)
			bK = std::exp(-6.9f * dt / std::max(0.01f, bT60 * stretch * mul) / kBlock);
		if (oEnv > 0.f && kind != SIMMONS && kind != CUICA && !block2(kind) && !block3(kind) && !blockS(kind) && !blockP(kind)) {  // (lot 0312) blockS, blockP
			// Time constants; the ride and the crash have no DECAY on the machine: 1.01 and 1.07 s in the
			// middle, as recorded (0.95 to 1.28 and 0.93 to 1.05).
			float t = kind == H909_CH ? 0.0385f : kind == H909_OH ? 0.225f : kind == H909_RIDE ? 0.363f : 0.385f;
			float m909 = 1.f;  // the pressure: the foot on the open hat, the hand on the ride and the crash
			if (kind != H909_CH)
				m909 = lib::expo(1.f, kind == H909_OH ? 0.12f : 0.04f, clamp01(c.press));
			oK = std::exp(-1.f / (std::max(0.002f, t * lib::expo(0.35f, 2.5f, c.decay) * m909) * sr));
		}
		// (2026-11-18, fix2) The hand: the knob's share of CTRL 1 lasts as the
		// stroke does (0.1 .. 0.8 s with DECAY), the pressure while it presses.
		// Before, CTRL 1 at its top shook (swept) for ever, 33 to 45 V.
		float hold = 0.f;
		if (c1k == C1_SHAKE || kind == AK_BRUSH) {
			hand = hand > 1e-4f ? hand * std::exp(-dt / lib::expo(0.1f, 0.8f, c.decay)) : 0.f;
			float press = std::min(c1, std::max(0.f, c.press));
			hold = press + (c1 - press) * hand;
		}
		if (kind == AK_BRUSH) {
			// The sweep follows the pressure (CTRL 1), slewed (60 ms).
			sweep += (hold - sweep) * (1.f - std::exp(-dt / 0.06f));
		}
		if (c1k == C1_SHAKE) {
			float seconds = lib::expo(0.04f, 0.8f, c.decay);
			if (seconds != keyShake) {
				keyShake = seconds;
				sysK = std::exp(-1.f / (seconds * sr));
			}
			// (fix2) The energy no higher than a full stroke's.
			energy = std::min(1.f, energy + 8.f * hold * dt);
			if (kind == CHIMES)
				density = lib::expo(4.f, 60.f, 0.5f) * (0.3f + energy) / sr;
			else {
				density = lib::expo(300.f, 9000.f, kind == SHEKERE ? 0.45f : c.c2) * (0.4f + energy) / sr;
				densRef = lib::expo(300.f, 9000.f, kind == SHEKERE ? 0.45f : 0.5f) * 1.4f / sr;
			}
		}
		float hz = baseHz * std::exp2(c.pitch + (glide + bend + slide) / 12.f);
		float decay = c.decay, dampKey = damp + 3.f * mul;
		if (n > 0 && (hz != keyHz || decay != keyDecay || dampKey != keyDamp || sr != keySr)) {
			keyHz = hz;
			keyDecay = decay;
			keyDamp = dampKey;
			keySr = sr;
			float tilt = damp > 0.f ? dampTilt * damp : 0.f;
			float pr = std::exp2(c.pitch);
			for (int i = 0; i < n; i++) {
				float f = fixed[i] ? ratio[i] * pr : hz * ratio[i];
				if (f >= 0.45f * sr || f <= 0.f) {
					cr[i] = ci[i] = 0.f;
					continue;
				}
				float r = fixed[i] ? std::max(1.f, f / std::max(hz, 1.f)) : ratio[i];
				float t = t60[i] * stretch * mul * (tilt > 0.f ? std::pow(std::max(r, 1.f), -tilt) : 1.f);
				t = t < 0.002f ? 0.002f : t;
				float a = std::exp(-6.9077553f / (t * sr));
				float w = 2.f * lib::kPi * f / sr;
				cr[i] = a * std::cos(w);
				ci[i] = a * std::sin(w);
			}
		}
		// Rest: the voice stops computing.
		bool busy = malletAt < malletLen || nEnv > 1e-6f || rehitWhich >= 0 || (sizzle > 0.f && sEnv * sizzle > 1e-6f) || (bloom > 0.f && bEnv > 1e-5f)
		            || oEnv > 1e-6f || sweep > 1e-5f || energy > 1e-5f || sound > 1e-7f || (buzz > 0.f && buzz * follow > 3e-3f);  // the wires still open
		for (int i = 0; i < kRehits && !busy; i++)
			busy = rehitAt[i] >= 0;
		if (c1k == C1_SHAKE && !particlesModal && energy < 1e-5f && sound < 1e-7f && n == 0) {
			active = false;
			return;
		}
		if (chokeK > 0.f && chokeEnv < 1e-5f) {
			reset();
			return;
		}
		if (!busy) {
			float e = 0.f;
			for (int i = 0; i < n; i++)
				e += zr[i] * zr[i] + zi[i] * zi[i];
			if (e < 1e-9f)  // -90 dB: the partials ring at +-1 or less
				reset();
		}
	}
	void reset() {
		for (int i = 0; i < kModes; i++)
			zr[i] = zi[i] = 0.f;
		energy = sound = follow = sEnv = bEnv = oEnv = sweep = hand = 0.f;
		knockNow = false;
		active = false;
	}
};

}  // namespace perc
}  // namespace foret
