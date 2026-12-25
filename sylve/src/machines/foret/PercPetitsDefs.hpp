#pragma once
// FORÊT — the PERCUSSION block of the lot 0312 (petits, 2026-12-03): BYTEBEAT
// in SYNTH (the formulas of SPORE's family, spore/Bytebeat.hpp, struck) and
// MORSING in TONAL (the jaw harp of RACINE's family, racine/Morsing.hpp,
// plucked in Core's key).
//
// This file only names them: Perc.hpp appends these lines to its tables
// (after the third block, never before: the voice numbers are saved in
// patches). The sound itself is in PercPetits.hpp, read inside perc::Voice.
// (Its macros are named FORET_PERCP_*, its files PercPetits*: another block
// of the same lot may come as a fourth; the pilot puts them in order.)
#include "../spore/Bytebeat.hpp"
#include "../racine/Morsing.hpp"

// The kinds, appended to perc::Kind.
#define FORET_PERCP_KINDS BYTEBEAT, MORSING,

// Eight characters at most.
#define FORET_PERCP_SHORT "BYTEBEAT", "MORSING",

// The fine families (variant::Sound): the bytebeat a SYNTH / FX, the morsing TONAL.
#define FORET_PERCP_SOUND variant::V_FX, variant::V_TONAL,

// What each shows and starts with: TUNE, DECAY, CTRL 1 (the pressure), CTRL 2,
// then their further controls (SOURCE 2/2).
#define FORET_PERCP_INFO                                                                                                                   \
	{"BYTEBEAT (8-bit formulas; press = SHIFT)", "PERCUSSION", {"TUNE", "DECAY", "SHIFT", "FORMULA", "OP", "FLIP", "RATE", "BITS", "SMOOTH", ""}, \
	 {0.5f, 0.75f, 0.f, 0.f, 0.f, 0.f, 0.5f, 1.f, 0.35f, 0.5f}, 0u, 1.f},  /* DECAY 0.8 s: in a pattern, by the FX voices' level */                                                                  \
	{"MORSING (jaw harp, in key; press = the mouth)", "PERCUSSION", {"NOTE", "DECAY", "MOUTH", "TWANG", "SWEEP", "WAH", "Q", "REED", "BREATH", ""}, \
	 {0.5f, 0.5f, 0.35f, 0.5f, 0.27f, 0.f, 0.45f, 0.6f, 0.15f, 0.5f}, 0u, 1.f},

// CTRL 1 (the pressure) is a tone on both.
#define FORET_PERCP_CTRL1 \
	case BYTEBEAT: case MORSING: return C1_TONE;

// The pitch of TUNE: the bytebeat free, +-12 semitones around A3; the morsing in Core's key (C3 .. B3 the root).
#define FORET_PERCP_PITCH \
	case BYTEBEAT: return {1, 220.f}; \
	case MORSING: return {2, 0.f};

// The gains that bring each to the library's voice of its family
// (tests/test_foret_perc.cpp, foret_perc_voices_sound_at_the_level_of_their_family).
// (the morsing at 1: its peaks within 3 dB of the tonal voices' in a pattern,
// tests/test_r1_racine_foret_bia.cpp)
#define FORET_PERCP_LEVEL 1.f, 1.f,
