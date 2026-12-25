#pragma once
// FORÊT — the second PERCUSSION block (reanalysis 3, 2026-11-19): what the
// first one (Perc.hpp) left out, from SONS4\MANQUES.md (§2.10, §2.11, §2.13):
// the dholak, the daf, the tar, the vibraslap, the samba whistle (apito), the
// hardstyle kick with its tonal tail, and a turntable scratch.
//
// This file only names them: Perc.hpp appends these lines to its tables
// (after the Simmons, never before: the voice numbers are saved in patches).
// The sound itself is in Perc2.hpp, read inside perc::Voice.

// The kinds, appended to perc::Kind.
#define FORET_PERC2_KINDS DHOLAK, DAF, TAR, VIBRASLAP, WHISTLE, HARDTAIL, SCRATCH,

// Eight characters at most.
#define FORET_PERC2_SHORT "DHOLAK", "DAF", "TAR", "VIBRASLP", "WHISTLE", "HARDTAIL", "SCRATCH",

// The fine families (variant::Sound).
#define FORET_PERC2_SOUND variant::V_HAND, variant::V_TAMB, variant::V_HAND, variant::V_SHAKER, variant::V_METAL, variant::V_KICK, variant::V_FX,

// What each shows and starts with.
#define FORET_PERC2_INFO                                                                        \
	FORET_PC("DHOLAK (bass side .. treble side; press = the palm)", "BEND", "SIDE", 0.f, 0.35f), \
	FORET_PC("DAF (frame drum and its rings: dum .. bak)", "DAMP", "STROKE", 0.f, 0.3f),         \
	FORET_PC("TAR (frame drum: dum .. tek)", "DAMP", "STROKE", 0.f, 0.3f),                      \
	FORET_PC("VIBRASLAP (press = the hand stops it)", "DAMP", "RATE", 0.f, 0.5f),              \
	FORET_PC("SAMBA WHISTLE (apito; press = the pea trills)", "TRILL", "BREATH", 0.4f, 0.3f),  \
	FORET_PCN("HARD KICK, TONAL TAIL (the tail in Core's key)", "NOTE", "DRIVE", "PUNCH", 0.6f, 0.5f), \
	FORET_PC("SCRATCH (turntable: baby, chirp, stab, tear, flare)", "FADER", "MOTION", 0.f, 0.f),

// CTRL 1 (the pressure): the palm bends the dholak; the hand damps the
// frame drums and the vibraslap; the whistle's pea, the tail's drive and the
// scratch's fader are tones.
#define FORET_PERC2_CTRL1 \
	case DHOLAK: return C1_BEND; \
	case WHISTLE: case HARDTAIL: case SCRATCH: return C1_TONE;

// The pitch of TUNE: the drums +-12 semitones around theirs; the tail in the key.
#define FORET_PERC2_PITCH \
	case DHOLAK: return {1, 110.f}; \
	case DAF: return {1, 82.f}; \
	case TAR: return {1, 120.f}; \
	case WHISTLE: return {1, 2700.f}; \
	case HARDTAIL: return {2, 0.f};

// The gains that bring each to the library's voice of its family
// (tests/test_foret_perc.cpp, foret_perc_voices_sound_at_the_level_of_their_family).
// (lot 0812, kits) HARDTAIL 0.266 -> 0.42 (+4 dB): its peak was 1.45 V, 12.6 dB
// under the 808's kick, its loudness 4 LU under it (-23.0 LUFS a hit); now level
// with it in LUFS (the test's 200 ms RMS against the 909 BD stays within 4.5 dB).
#define FORET_PERC2_LEVEL 0.772f, 0.517f, 0.654f, 2.f, 0.1176f, 0.42f, 0.394f,
