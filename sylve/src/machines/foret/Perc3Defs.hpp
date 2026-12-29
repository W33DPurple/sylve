#pragma once
// FORÊT — the third PERCUSSION block (lot v2 moteurs, 2026-11-23): the drum
// synthesizers the machine did not have (LOT2211\MANQUES_STYLES.md): the Moog
// DFAM, the Jomox MBase 11 kick (tribe, hardtek), and the TICKS, the small
// electronic hits of the Simmons SDS-V, the Pearl Syncussion, the blip and the
// zap (psy, hi-tech, tekno).
//
// This file only names them: Perc.hpp appends these lines to its tables
// (after the second block, never before: the voice numbers are saved in
// patches). The sound itself is in Perc3.hpp, read inside perc::Voice.

// The kinds, appended to perc::Kind.
#define FORET_PERC3_KINDS DFAM, MBASE, SDSV, SYNCUSS, BLIP, ZAP,

// Eight characters at most.
#define FORET_PERC3_SHORT "DFAM", "MBASE 11", "SDS-V", "SYNCUSS", "BLIP", "ZAP",

// The fine families (variant::Sound): the MBase is a kick, the others SYNTH / FX.
#define FORET_PERC3_SOUND variant::V_FX, variant::V_KICK, variant::V_FX, variant::V_FX, variant::V_FX, variant::V_FX,

// What each shows and starts with. The DFAM has its six further controls
// (VCO 2's interval, the noise, the ladder's resonance, the pitch envelope,
// the 8-step sequence and its pattern), the MBase three.
#define FORET_PERC3_INFO                                                                                                                 \
	{"DFAM (two VCOs, noise, ladder; SEQ = its 8 steps)", "PERCUSSION", {"TUNE", "DECAY", "FM", "CUTOFF", "VCO 2", "NOISE", "RESO", "PITCH EG", "SEQ", "PATTERN"}, \
	 {0.5f, 0.5f, 0.f, 0.55f, 0.5f, 0.15f, 0.35f, 0.4f, 0.f, 0.5f}, 0u, 1.f},                                                          \
	{"MBASE 11 (hard, short kick: tribe, hardtek)", "PERCUSSION", {"TUNE", "DECAY", "DRIVE", "PITCH EG", "P.DECAY", "PULSE", "NOISE", "", "", ""}, \
	 {0.5f, 0.25f, 0.3f, 0.6f, 0.4f, 0.5f, 0.2f, 0.5f, 0.5f, 0.5f}, 0u, 1.f},                                                          \
	FORET_PCX("SDS-V TICK (Simmons: tone and noise; press = noise)", "NOISE", "BEND", "CLICK", 0.4f, 0.5f),                       \
	FORET_PCX("SYNCUSSION (Pearl: MOD = its LFO, at RATE; press = MOD)", "MOD", "SWEEP", "RATE", 0.f, 0.3f),                              \
	FORET_PC("BLIP (a tiny tone; press = sine .. square)", "TONE", "JUMP", 0.f, 0.5f),                                            \
	FORET_PC("ZAP (a laser chirp; press = FM)", "FM", "SPEED", 0.f, 0.5f),

// CTRL 1 (the pressure) is a tone on every one of them.
#define FORET_PERC3_CTRL1 \
	case DFAM: case MBASE: case SDSV: case SYNCUSS: case BLIP: case ZAP: return C1_TONE;

// The pitch of TUNE: free, +-12 semitones around theirs (the zap has none).
#define FORET_PERC3_PITCH \
	case DFAM: return {1, 110.f}; \
	case MBASE: return {1, 50.f}; \
	case SDSV: return {1, 180.f}; \
	case SYNCUSS: return {1, 220.f}; \
	case BLIP: return {1, 1200.f};

// The gains that bring each to the library's voice of its family
// (tests/test_foret_perc.cpp, foret_perc_voices_sound_at_the_level_of_their_family).
#define FORET_PERC3_LEVEL 1.f, 0.7f, 0.8f, 0.6f, 1.04f, 0.8f,
