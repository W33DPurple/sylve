#pragma once
// FORÊT — the fourth PERCUSSION block (lot 0312, percus, 2026-12-04): the two
// drums of the Simmons SDS-V the machine still lacked. Its tom (SIMMONS, the
// first block) and its tick (SDS-V, the third) were there; its bass drum and
// its snare were not.
//
// This file only names them: Perc.hpp appends these lines to its tables
// (after the third block, never before: the voice numbers are saved in
// patches). The sound itself is in PercSds.hpp, read inside perc::Voice.

// The kinds, appended to perc::Kind.
#define FORET_PERCS_KINDS SDS_KICK, SDS_SNARE,

// Eight characters at most.
#define FORET_PERCS_SHORT "SDS KICK", "SDS SNR",

// The fine families (variant::Sound): a kick and a snare.
#define FORET_PERCS_SOUND variant::V_KICK, variant::V_SNARE,

// What each shows and starts with: the controls of an SDS-V module (the
// pressure, CTRL 1, on the NOISE as on the SIMMONS tom; CTRL 2 the BEND).
#define FORET_PERCS_INFO                                                                                                        \
	{"SDS-V BASS DRUM (Simmons: tone, bend, click, noise)", "PERCUSSION", {"TUNE", "DECAY", "NOISE", "BEND", "CLICK", "", "", "", "", ""}, \
	 {0.5f, 0.45f, 0.15f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 0u, 1.f},                                                \
	{"SDS-V SNARE (Simmons: tone and filtered noise)", "PERCUSSION", {"TUNE", "DECAY", "NOISE", "BEND", "FILTER", "CLICK", "", "", "", ""}, \
	 {0.5f, 0.45f, 0.6f, 0.4f, 0.55f, 0.4f, 0.5f, 0.5f, 0.5f, 0.5f}, 0u, 1.f},

// CTRL 1 (the pressure) is the NOISE on both.
#define FORET_PERCS_CTRL1 \
	case SDS_KICK: case SDS_SNARE: return C1_NOISE;

// The pitch of TUNE: free, +-12 semitones around theirs.
#define FORET_PERCS_PITCH \
	case SDS_KICK: return {1, 55.f}; \
	case SDS_SNARE: return {1, 190.f};

// The gains that bring each to the library's voice of its family
// (tests/test_foret_perc.cpp, foret_perc_voices_sound_at_the_level_of_their_family).
#define FORET_PERCS_LEVEL 0.9f, 0.53f,  // the kick +1.8 dB over the 909 BD, -4.4 dB under the median of KICK (test_r1_racine_foret_bia.cpp)
