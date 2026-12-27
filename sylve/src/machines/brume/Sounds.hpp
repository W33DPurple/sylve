#pragma once
// BRUME: starting points for a layer, four per engine, in Browse after the
// atmospheres. Each one sets some native controls of the engine the selected
// column holds (from the engine's defaults in BRUME). Pure C++17.
#include "Natives.hpp"

namespace brume {

constexpr int kSoundsPerKind = 4;

struct SoundSet {
	int id;
	float v;
};
struct Sound {
	const char* name;  // eight characters
	SoundSet set[8];
	int count;
};

inline const Sound& sound(int kind, int i) {
	using namespace ps3100;
	static const Sound s[K_COUNT][kSoundsPerKind] = {
		{   // Mangrove
			{"Hollow", {{mangrove::FORMANT_PARAM, 0.34f}, {mangrove::AIR_PARAM, 0.56f}}, 2},
			{"Reed", {{mangrove::FORMANT_PARAM, 0.56f}, {mangrove::BARREL_PARAM, 0.3f}, {mangrove::AIR_PARAM, 0.72f}}, 3},
			{"Bright", {{mangrove::FORMANT_PARAM, 0.72f}, {mangrove::AIR_PARAM, 0.82f}}, 2},
			{"Undertne", {{mangrove::CONSTANT_PARAM, 1.f}, {mangrove::FORMANT_PARAM, 0.3f}, {mangrove::AIR_PARAM, 0.66f}}, 3},
		},
		{   // Easel
			{"Flute", {{E_OSC_SHAPE, 2.f}, {E_TIMBRE, 0.08f}, {E_MOD_DEPTH, 0.f}}, 3},
			{"Bell", {{E_MOD_RATIO, 3.5f}, {E_MOD_DEPTH, 0.32f}, {E_TIMBRE, 0.15f}}, 3},
			{"Fold", {{E_TIMBRE, 0.62f}, {E_SHAPE, 0.15f}, {E_MOD_DEPTH, 0.05f}}, 3},
			{"Ring", {{E_MOD_TYPE, 1.f}, {E_MOD_RATIO, 1.5f}, {E_MOD_DEPTH, 0.5f}}, 3},
		},
		{   // Solina
			{"Strings", {{SO_VIOLA, 1.f}, {SO_VIOLIN, 1.f}, {SO_CELLO, 0.f}, {SO_TRUMPET, 0.f}, {SO_HORN, 0.f}}, 5},
			{"Cellos", {{SO_CELLO, 1.f}, {SO_CONTRA, 1.f}, {SO_VIOLA, 1.f}, {SO_VIOLIN, 0.f}}, 4},
			{"Brass", {{SO_TRUMPET, 1.f}, {SO_HORN, 1.f}, {SO_VIOLA, 0.f}, {SO_VIOLIN, 0.f}}, 4},
			{"Full", {{SO_VIOLA, 1.f}, {SO_VIOLIN, 1.f}, {SO_CELLO, 1.f}, {SO_CONTRA, 1.f}, {SO_HORN, 1.f}}, 5},
		},
		{   // PS-3100
			{"Glass", {{WAVE_PARAM, 0.f}, {CUTOFF_PARAM, 0.9f}, {RESO_INT_PARAM, 0.6f}}, 3},
			{"Choir", {{WAVE_PARAM, 1.f}, {CUTOFF_PARAM, 0.55f}, {RESO_INT_PARAM, 0.75f}}, 3},
			{"Organ", {{WAVE_PARAM, 2.f}, {ENSEMBLE_PARAM, 0.f}, {ATTACK_PARAM, 0.25f}}, 3},
			{"Dark", {{WAVE_PARAM, 4.f}, {CUTOFF_PARAM, 0.35f}, {PEAK_PARAM, 0.5f}}, 3},
		},
		{   // SMR
			{"Bells", {{R_Q, 0.95f}, {R_MORPH, 0.2f}}, 2},
			{"Breath", {{R_Q, 0.5f}, {R_INPUT, 0.8f}}, 2},
			{"Glide", {{R_MORPH, 0.85f}, {R_Q, 0.8f}}, 2},
			{"BpRe", {{R_FILTER, 1.f}, {R_Q, 0.7f}}, 2},
		},
		{   // Grains (Arbhar)
			{"Cloud", {{arbhar::P_SPRAY, 0.5f}, {arbhar::P_INTENSITY, 0.8f}, {arbhar::P_LENGTH, 0.72f}}, 3},
			{"Dust", {{arbhar::P_LENGTH, 0.2f}, {arbhar::P_INTENSITY, 0.92f}, {arbhar::P_SPRAY, 0.8f}}, 3},
			{"Follow", {{arbhar::P_FOLLOW, 1.f}, {arbhar::P_SCAN, 0.45f}, {arbhar::P_SPRAY, 0.3f}}, 3},
			{"Reverse", {{arbhar::P_DIRECTION, 0.85f}, {arbhar::P_LENGTH, 0.6f}}, 2},
		},
		{   // Plonk
			{"Bow", {{plonk::P_R_TYPE, 0.f}, {plonk::P_R_TONE, 58.f}}, 2},
			{"BeamBow", {{plonk::P_R_TYPE, 1.f}, {plonk::P_R_TONE, 70.f}, {plonk::P_R_INHARM, 10.f}}, 3},
			{"Glass", {{plonk::P_R_TYPE, 5.f}, {plonk::P_R_TONE, 95.f}, {plonk::P_N_LP_CUT, 110.f}}, 3},
			{"Skin", {{plonk::P_R_TYPE, 4.f}, {plonk::P_R_DECAY, 100.f}, {plonk::P_N_LP_CUT, 70.f}}, 3},
		},
		{   // Three Sisters
			{"Wind", {{sisters::QUALITY_PARAM, 0.6f}, {sisters::SPAN_PARAM, 0.5f}}, 2},
			{"Choir", {{sisters::QUALITY_PARAM, 0.76f}, {sisters::SPAN_PARAM, 0.3f}}, 2},
			{"Whistle", {{sisters::QUALITY_PARAM, 0.785f}, {sisters::SPAN_PARAM, 0.2f}}, 2},
			{"Surf", {{sisters::MODE_PARAM, 0.f}, {sisters::QUALITY_PARAM, 0.55f}}, 2},
		},
		{   // Tape
			{"Clean", {{TP_DEGRADE, 0.05f}, {TP_SATURATE, 0.1f}, {TP_WOW, 0.1f}, {TP_HISS, 0.f}, {TP_DROPOUT, 0.f}}, 5},
			{"Worn", {{TP_DEGRADE, 0.5f}, {TP_SATURATE, 0.5f}, {TP_WOW, 0.4f}}, 3},
			{"Ruin", {{TP_DEGRADE, 0.85f}, {TP_DROPOUT, 0.6f}, {TP_HISS, 0.5f}}, 3},
			{"Short", {{TP_LENGTH, 4.f}, {TP_HEAD, 0.3f}}, 2},
		},
		{   // (ultime) Taurus
			{"Taurus", {{TA_PRESET, 1.f}}, 1},
			{"Tuba", {{TA_PRESET, 2.f}, {TA_FILTER, 0.6f}}, 2},
			{"Bass", {{TA_PRESET, 3.f}, {TA_FILTER, 0.4f}}, 2},
			{"Pedal", {{TA_PRESET, 0.f}, {TA_CUTOFF, 0.45f}, {TA_EMPHASIS, 0.55f}, {TA_CONTOUR, 0.5f}, {TA_CDECAY, 0.9f}, {TA_OSCB, 0.5597f}}, 6},  // (2026-12-26) oscillator B a fifth up (0.53: 6.6 semitones)
		},
		{   // FM ((lot 0812G enquetes) INDEX and BRIGHT raised: at their old values the
			// modulator sat 50 dB down (DX7 levels), Glass, Reed and Bell came out
			// as the default's sine (-21.8 LUFS, 330 Hz, nothing over 1 kHz);
			// tools/lot0812g_enquetes_brume_fm.cpp)
			{"Glass", {{FM_RATIO, 3.f}, {FM_INDEX, 0.8f}, {FM_FEEDBACK, 0.f}, {FM_BRIGHT, 0.92f}}, 4},
			{"Reed", {{FM_RATIO, 1.f}, {FM_INDEX, 0.8f}, {FM_FEEDBACK, 5.f}, {FM_BRIGHT, 0.95f}}, 4},
			{"Bell", {{FM_RATIO, 4.f}, {FM_FINE, 0.41f}, {FM_INDEX, 0.9f}, {FM_SWELL, 0.25f}, {FM_BRIGHT, 0.8f}}, 5},
			{"Hollow", {{FM_RATIO, 0.f}, {FM_CARRIER, 1.f}, {FM_INDEX, 0.85f}, {FM_BRIGHT, 0.9f}}, 4},
		},
		{   // Wave
			{"Vowels", {{WV_TABLE, 3.f}, {WV_WAVE, 0.4f}, {WV_SPAN, 0.4f}}, 3},
			{"Choir", {{WV_TABLE, 4.f}, {WV_WAVE, 0.5f}, {WV_DRIFT, 0.6f}}, 3},
			{"Glass", {{WV_TABLE, 6.f}, {WV_WAVE, 0.25f}, {WV_SUB, 0.3f}}, 3},
			{"Digital", {{WV_TABLE, 13.f}, {WV_WAVE, 0.6f}, {WV_GRIT, 1.f}}, 3},
		},
		{   // Mimeo
			{"Loop", {{MI_ZONE, 4.f}, {MI_REPEATS, 0.6f}}, 2},
			{"Short", {{MI_ZONE, 2.f}, {MI_HALO, 0.6f}}, 2},
			{"Long", {{MI_ZONE, 6.f}, {MI_COLOR, 0.4f}}, 2},
			{"Flip", {{MI_ZONE, 5.f}, {MI_FLIP, 1.f}, {MI_HALO, 0.5f}}, 3},
		},
		{   // (SONS4) Nature: four of its eight scenes (SCENE has the others)
			{"Forest", {{nature::NA_SCENE, nature::SC_BIRDS}, {nature::NA_DENSITY, 0.55f}}, 2},
			{"Rain", {{nature::NA_SCENE, nature::SC_RAIN}, {nature::NA_DENSITY, 0.6f}, {nature::NA_SIZE, 0.4f}}, 3},
			{"Shore", {{nature::NA_SCENE, nature::SC_SEA}, {nature::NA_DENSITY, 0.5f}}, 2},
			{"Night", {{nature::NA_SCENE, nature::SC_NIGHT}, {nature::NA_DENSITY, 0.6f}}, 2},
		},
		{   // (SONS4) Additive
			{"Organ", {{additive::AD_MORPH, 1.f}, {additive::AD_SLOPE, 0.25f}, {additive::AD_SHIMMER, 0.05f}}, 3},
			{"Bell", {{additive::AD_STRETCH, 0.8f}, {additive::AD_SLOPE, 0.35f}, {additive::AD_PARTIALS, 16.f}, {additive::AD_SHIMMER, 0.4f}}, 4},
			{"Vowel", {{additive::AD_FORMANT, 0.35f}, {additive::AD_WIDTH, 0.15f}, {additive::AD_SLOPE, 0.2f}, {additive::AD_PARTIALS, 40.f}}, 4},
			{"Hollow", {{additive::AD_EVEN, 0.f}, {additive::AD_SLOPE, 0.45f}, {additive::AD_SHIMMER, 0.6f}, {additive::AD_DRIFT, 0.15f}}, 4},
		},
		{   // (reana3) Vox: a didgeridoo, a throat singing, the pipes, the monks
			{"Didge", {{vox::VX_MODE, vox::VM_DIDGE}, {vox::VX_VOWEL, 0.15f}, {vox::VX_MOVE, 0.55f}, {vox::VX_PULSE, 0.5f}, {vox::VX_WHISTLE, 0.1f}}, 5},
			{"Throat", {{vox::VX_MODE, vox::VM_THROAT}, {vox::VX_VOWEL, 0.25f}, {vox::VX_MOVE, 0.4f}, {vox::VX_WHISTLE, 0.75f}, {vox::VX_OVERTONE, 9.f}}, 5},
			{"Pipes", {{vox::VX_MODE, vox::VM_PIPES}, {vox::VX_VOWEL, 0.55f}, {vox::VX_MOVE, 0.f}, {vox::VX_BUZZ, 0.7f}, {vox::VX_BREATH, 0.1f}, {vox::VX_WHISTLE, 0.f}}, 6},
			{"Monks", {{vox::VX_MODE, vox::VM_THROAT}, {vox::VX_VOWEL, 0.1f}, {vox::VX_MOVE, 0.15f}, {vox::VX_BUZZ, 0.3f}, {vox::VX_WHISTLE, 0.2f}, {vox::VX_PULSE, 0.15f}}, 6},
		},
		// (v2 FRICHE) the industrial engines
		{   // Subharm
			{"Undrtow", {{indus::SH_SUB1, 2.f}, {indus::SH_SUB2, 4.f}, {indus::SH_RHY1, 0.f}, {indus::SH_RHY2, 0.f}, {indus::SH_CUTOFF, 0.35f}}, 5},
			{"Poly34", {{indus::SH_SUB1, 3.f}, {indus::SH_SUB2, 4.f}, {indus::SH_RHY1, 3.f}, {indus::SH_RHY2, 4.f}, {indus::SH_DECAY, 0.3f}}, 5},
			{"Growl", {{indus::SH_WAVE, 1.f}, {indus::SH_RESO, 0.7f}, {indus::SH_CUTOFF, 0.4f}, {indus::SH_SUB1, 5.f}, {indus::SH_SUB2, 7.f}}, 5},
			{"Machine", {{indus::SH_RHY1, 2.f}, {indus::SH_RHY2, 3.f}, {indus::SH_DECAY, 0.15f}, {indus::SH_MIX, 0.85f}, {indus::SH_RESO, 0.55f}}, 5},
		},
		{   // Feedback
			{"Hold", {{indus::FB_GAIN, 0.55f}, {indus::FB_HARM, 1.f}, {indus::FB_SQUEAL, 0.2f}, {indus::FB_WANDER, 0.15f}}, 4},
			{"Squeal", {{indus::FB_HARM, 5.f}, {indus::FB_SQUEAL, 0.85f}, {indus::FB_TONE, 0.8f}}, 3},
			{"Grind", {{indus::FB_GRIT, 0.85f}, {indus::FB_WANDER, 0.7f}, {indus::FB_NOISE, 0.5f}}, 3},
			{"Wail", {{indus::FB_HARM, 3.f}, {indus::FB_WANDER, 0.55f}, {indus::FB_TONE, 0.45f}, {indus::FB_GAIN, 0.8f}}, 4},
		},
		{   // Metal
			{"Sheet", {{indus::MT_MATERIAL, 0.f}, {indus::MT_STRIKE, 0.2f}, {indus::MT_SCRAPE, 0.7f}}, 3},
			{"Chains", {{indus::MT_MATERIAL, 1.f}, {indus::MT_STRIKE, 0.7f}, {indus::MT_RATE, 4.f}, {indus::MT_DECAY, 0.3f}, {indus::MT_SCRAPE, 0.2f}}, 5},
			{"Pipes", {{indus::MT_MATERIAL, 2.f}, {indus::MT_STRIKE, 0.4f}, {indus::MT_RATE, 3.f}, {indus::MT_DECAY, 0.75f}}, 4},
			{"Girder", {{indus::MT_MATERIAL, 3.f}, {indus::MT_STRIKE, 0.5f}, {indus::MT_RATE, 1.f}, {indus::MT_CLANG, 0.7f}, {indus::MT_BRIGHT, 0.3f}}, 5},
		},
		{   // Shepard
			{"Rise", {{indus::SP_DIR, 0.f}, {indus::SP_BARS, 2.f}}, 2},
			{"Fall", {{indus::SP_DIR, 1.f}, {indus::SP_BARS, 2.f}}, 2},
			{"Slow", {{indus::SP_BARS, 4.f}, {indus::SP_WIDTH, 0.8f}, {indus::SP_BRIGHT, 0.1f}}, 3},
			{"Siren", {{indus::SP_BARS, 0.f}, {indus::SP_BRIGHT, 0.7f}, {indus::SP_WIDTH, 0.3f}}, 3},
		},
		{   // Rumble
			{"Roll16", {{indus::RU_RATE, 4.f}, {indus::RU_DECAY, 0.55f}}, 2},
			{"Offbeat", {{indus::RU_RATE, 1.f}, {indus::RU_OFFBEAT, 1.f}, {indus::RU_DECAY, 0.45f}, {indus::RU_PUNCH, 0.5f}}, 4},
			{"Triplet", {{indus::RU_RATE, 5.f}, {indus::RU_DECAY, 0.6f}, {indus::RU_NOISE, 0.4f}}, 3},
			{"Hardtek", {{indus::RU_RATE, 4.f}, {indus::RU_DRIVE, 0.85f}, {indus::RU_PUNCH, 0.6f}, {indus::RU_NOISE, 0.55f}}, 4},
		},
		{   // Hum
			{"Mains", {{indus::HU_SOURCE, 1.f}, {indus::HU_BUZZ, 0.35f}, {indus::HU_CRACKLE, 0.1f}}, 3},
			{"Transfo", {{indus::HU_SOURCE, 1.f}, {indus::HU_BUZZ, 0.8f}, {indus::HU_TONE, 0.35f}, {indus::HU_BEAT, 0.6f}}, 4},
			{"Neon", {{indus::HU_SOURCE, 2.f}, {indus::HU_CRACKLE, 0.7f}, {indus::HU_FLICKER, 0.7f}, {indus::HU_TONE, 0.8f}}, 4},
			{"InKey", {{indus::HU_SOURCE, 0.f}, {indus::HU_BUZZ, 0.6f}, {indus::HU_CRACKLE, 0.2f}}, 3},
		},
		{   // Lyra (LOT0312: the steps of the Lyra-8's manual)
			{"Organ", {{indus::LY_FM, 0.f}, {indus::LY_SRC12, 2.f}, {indus::LY_SRC34, 2.f}, {indus::LY_SRC56, 2.f}, {indus::LY_SRC78, 2.f}, {indus::LY_FEEDBACK, 0.4f}, {indus::LY_DRIVE, 0.f}, {indus::LY_TAIL, 0.5f}}, 8},
			{"Howl", {{indus::LY_FM, 0.6f}, {indus::LY_FEEDBACK, 0.8f}, {indus::LY_DRIVE, 0.7f}, {indus::LY_TIME, 0.2f}, {indus::LY_SELF, 1.f}, {indus::LY_STRUCT, 1.f}}, 6},
			{"Swarm", {{indus::LY_SHARP, 0.6f}, {indus::LY_SRC12, 1.f}, {indus::LY_SRC56, 1.f}, {indus::LY_AND, 1.f}, {indus::LY_RATE, 0.55f}, {indus::LY_FREQB, 0.62f}, {indus::LY_VIBRATO, 1.f}, {indus::LY_DETUNE, 0.7f}}, 8},
			{"Abyss", {{indus::LY_TIME, 0.9f}, {indus::LY_FEEDBACK, 0.75f}, {indus::LY_FM, 0.4f}, {indus::LY_MOD, 0.2f}, {indus::LY_TOTALFB, 1.f}, {indus::LY_SRC34, 1.f}, {indus::LY_TAIL, 0.4f}, {indus::LY_HOLD, 0.25f}}, 8},
		},
		{   // Spectral
			{"Smear", {{indus::SX_BLUR, 0.75f}, {indus::SX_PARTIALS, 16.f}}, 2},
			{"Organ", {{indus::SX_BLUR, 0.3f}, {indus::SX_PARTIALS, 8.f}, {indus::SX_TILT, 0.3f}}, 3},
			{"Glass", {{indus::SX_SHIFT, 1.f}, {indus::SX_SHARP, 0.7f}, {indus::SX_TILT, 0.25f}}, 3},
			{"Held", {{indus::SX_FREEZE, 1.f}, {indus::SX_BLUR, 0.6f}}, 2},
		},
		{   // Storm (NATURE's engine)
			{"Storm", {{nature::NA_SCENE, nature::SC_STORM}}, 1},
			{"Gale", {{nature::NA_SCENE, nature::SC_WIND}, {nature::NA_GUST, 0.85f}, {nature::NA_TONE, 0.3f}}, 3},
			{"Draught", {{nature::NA_SCENE, nature::SC_WIND}, {nature::NA_GUST, 0.3f}, {nature::NA_TONE, 0.12f}, {nature::NA_SIZE, 0.9f}}, 4},
			{"Distant", {{nature::NA_SCENE, nature::SC_STORM}, {nature::NA_SIZE, 1.f}, {nature::NA_DENSITY, 0.4f}, {nature::NA_TONE, 0.15f}}, 4},
		},
		{   // (lot 0312) Tanpura
			{"Pa", {{tanpura::TP_STRING1, 0.f}, {tanpura::TP_JAWARI, 0.6f}}, 2},
			{"Ma", {{tanpura::TP_STRING1, 1.f}, {tanpura::TP_JAWARI, 0.7f}, {tanpura::TP_DAMP, 0.25f}}, 3},
			{"Ni", {{tanpura::TP_STRING1, 2.f}, {tanpura::TP_JAWARI, 0.5f}, {tanpura::TP_SYMP, 0.6f}}, 3},
			{"Slow", {{tanpura::TP_RATE, 3.f}, {tanpura::TP_DAMP, 0.f}, {tanpura::TP_JAWARI, 0.8f}, {tanpura::TP_SYMP, 0.8f}}, 4},
		},
		{   // (lot 0312) Chaos
			{"Rossler", {{chaosdrone::CD_ATTRACT, 0.f}, {chaosdrone::CD_CHAOS, 0.45f}}, 2},
			{"Scroll", {{chaosdrone::CD_ATTRACT, 1.f}, {chaosdrone::CD_CHAOS, 0.7f}, {chaosdrone::CD_SUB, 0.3f}}, 3},
			{"Map", {{chaosdrone::CD_ATTRACT, 2.f}, {chaosdrone::CD_CHAOS, 0.35f}, {chaosdrone::CD_SMOOTH, 0.6f}}, 3},
			{"Swarm", {{chaosdrone::CD_ATTRACT, 0.f}, {chaosdrone::CD_CHAOS, 0.95f}, {chaosdrone::CD_LOCK, 0.3f}, {chaosdrone::CD_DRIFT, 0.8f}}, 4},
		},
		{   // (lot 0312 rares) Xpander
			{"Matrix", {{xpander::XP_MODE, 3.f}}, 1},
			{"Vowel", {{xpander::XP_MODE, 7.f}, {xpander::XP_RESO, 0.55f}, {xpander::XP_M1DST, 0.f}, {xpander::XP_M1AMT, 0.45f}, {xpander::XP_LFO1, 0.15f}}, 5},
			{"Phaser", {{xpander::XP_MODE, 14.f}, {xpander::XP_M1DST, 0.f}, {xpander::XP_M1AMT, 0.35f}, {xpander::XP_CUTOFF, 0.6f}, {xpander::XP_RESO, 0.5f}}, 5},
			{"Glass", {{xpander::XP_MODE, 1.f}, {xpander::XP_WAVE2, 0.f}, {xpander::XP_SYNC, 1.f}, {xpander::XP_CUTOFF, 0.7f}, {xpander::XP_M2DST, 2.f}, {xpander::XP_M2AMT, 0.3f}}, 6},
		},
		{   // (lot 0312) Binaural: the three bands of the recordings, and the pulse alone
			{"Delta", {{binaural::BN_BEAT, 2.f}, {binaural::BN_PULSE, 0.15f}, {binaural::BN_RATE, 1.f}, {binaural::BN_NOISE, 0.25f}}, 4},
			{"Theta", {{binaural::BN_BEAT, 6.f}, {binaural::BN_PULSE, 0.3f}, {binaural::BN_RATE, 3.f}}, 3},
			{"Alpha", {{binaural::BN_BEAT, 10.f}, {binaural::BN_PULSE, 0.45f}, {binaural::BN_RATE, 3.f}, {binaural::BN_HARM, 0.3f}}, 4},
			{"Isochro", {{binaural::BN_PULSE, 1.f}, {binaural::BN_RATE, 3.f}, {binaural::BN_SOFT, 0.3f}, {binaural::BN_WIDTH, 0.f}}, 4},
		},
		{   // (LOT0312) Synthi: four of its patches
			{"Drone", {{synthidrone::SY_PATCH, synthidrone::PT_DRONE}, {synthidrone::SY_XMOD, 0.4f}}, 2},
			{"Bleeps", {{synthidrone::SY_PATCH, synthidrone::PT_BLEEP}, {synthidrone::SY_TRAP, 0.55f}, {synthidrone::SY_RATE, 0.25f}, {synthidrone::SY_SPRING, 0.45f}}, 4},
			{"Wind", {{synthidrone::SY_PATCH, synthidrone::PT_WIND}, {synthidrone::SY_RESP, 0.6f}, {synthidrone::SY_CUTOFF, 0.55f}, {synthidrone::SY_COLOUR, 0.7f}}, 4},
			{"Chaos", {{synthidrone::SY_PATCH, synthidrone::PT_CHAOS}, {synthidrone::SY_XMOD, 0.6f}, {synthidrone::SY_RATE, 0.55f}}, 3},
		},
		{   // (lot 2412) Baschet
			{"Glass", {}, 0},
			{"Whisker", {{baschet::BA_WHISK, 0.9f}, {baschet::BA_TUNE, 6.f}, {baschet::BA_FORCE, 0.55f}}, 3},
			{"Breath", {{baschet::BA_FORCE, 0.25f}, {baschet::BA_SPEED, 0.4f}, {baschet::BA_WHISK, 0.1f}, {baschet::BA_HAND, 0.8f}, {baschet::BA_RING, 0.8f}}, 5},
			{"Iron", {{baschet::BA_FORCE, 0.85f}, {baschet::BA_GRIP, 0.8f}, {baschet::BA_PANEL, 0.9f}, {baschet::BA_WHISK, 0.5f}, {baschet::BA_TUNE, 3.f}}, 5},
		},
		{   // (lot 2412) Scanned
			{"Ring", {}, 0},
			{"Slow", {{scanned::SC_HAMMER, 0.f}, {scanned::SC_TENSION, 0.15f}, {scanned::SC_DAMP, 0.1f}, {scanned::SC_STIR, 0.5f}}, 4},
			{"Struck", {{scanned::SC_HAMMER, 3.f}, {scanned::SC_STRIKE, 5.f}, {scanned::SC_DAMP, 0.6f}, {scanned::SC_TENSION, 0.6f}, {scanned::SC_STRENGTH, 0.3f}}, 5},
			{"Rough", {{scanned::SC_HAMMER, 2.f}, {scanned::SC_STRENGTH, 0.7f}, {scanned::SC_STIR, 0.75f}, {scanned::SC_TENSION, 0.5f}}, 4},
		},
		{   // (lot 2412) ANS
			{"Plate", {}, 0},
			{"Solaris", {{ans::AN_IMAGE, 23.f}, {ans::AN_SLOPE, 0.65f}, {ans::AN_CHORD, 0.f}, {ans::AN_STROKES, 0.8f}, {ans::AN_SPEED, 0.2f}}, 5},
			{"Stars", {{ans::AN_IMAGE, 41.f}, {ans::AN_LENGTH, 0.12f}, {ans::AN_HEIGHT, 0.9f}, {ans::AN_STROKES, 1.f}, {ans::AN_SPEED, 0.6f}}, 5},
			{"Choir", {{ans::AN_IMAGE, 12.f}, {ans::AN_CHORD, 1.f}, {ans::AN_SLOPE, 0.f}, {ans::AN_LENGTH, 1.f}, {ans::AN_HEIGHT, 0.7f}}, 5},
		},
		{   // (lot 2412) DRONECMD
			{"Commander", {}, 0},
			{"Clicks", {{dronecmd::DC_SHAPE, 0.5f}, {dronecmd::DC_RATE, 6.f}, {dronecmd::DC_DEPTH, 0.9f}, {dronecmd::DC_RESO, 0.85f}, {dronecmd::DC_PDEPTH, 0.f}}, 5},
			{"Engine", {{dronecmd::DC_PULSE, 3.f}, {dronecmd::DC_PDEPTH, 0.7f}, {dronecmd::DC_RATE, 5.f}, {dronecmd::DC_DEPTH, 0.25f}, {dronecmd::DC_OSC2, -12.f}}, 5},
			{"Fifth", {{dronecmd::DC_WAVE, 1.f}, {dronecmd::DC_OSC2, 7.f}, {dronecmd::DC_RATE, 2.f}, {dronecmd::DC_SHAPE, 1.f}, {dronecmd::DC_PDEPTH, 0.1f}}, 5},
		},
		{   // (lot 2412 moteurs 2) Resona
			{"Glass", {}, 0},
			{"Sitar", {{resona::RE_MODEL, 1.f}, {resona::RE_STRUCT, 0.45f}, {resona::RE_DAMP, 0.85f}, {resona::RE_BREATH, 0.1f}, {resona::RE_STRIKE, 4.f}}, 5},
			{"Bow", {{resona::RE_MODEL, 2.f}, {resona::RE_BREATH, 0.8f}, {resona::RE_DAMP, 0.9f}, {resona::RE_STRIKE, 0.f}, {resona::RE_WIDE, 0.9f}}, 5},
			{"Bell FM", {{resona::RE_MODEL, 3.f}, {resona::RE_STRUCT, 0.6f}, {resona::RE_DAMP, 0.8f}, {resona::RE_BREATH, 0.f}, {resona::RE_STRIKE, 4.f}}, 5},
		},
		{   // (lot 2512, circuits) Fourses
			{"Tube", {}, 0},
			{"Hive", {{fourses::FO_RATES, 0.7f}, {fourses::FO_BOUNCE, 1.f}, {fourses::FO_LOCK, 2.f}, {fourses::FO_PULSE, 0.5f}}, 4},
			{"Loose", {{fourses::FO_RATES, 0.15f}, {fourses::FO_BOUNCE, 0.9f}, {fourses::FO_LOCK, 5.f}, {fourses::FO_DRIFT, 0.35f}, {fourses::FO_WIDE, 0.9f}}, 5},
			{"Slopes", {{fourses::FO_RATES, 0.05f}, {fourses::FO_BOUNCE, 0.1f}, {fourses::FO_LOCK, 0.f}, {fourses::FO_PULSE, 0.f}}, 4},
		},
		{   // (lot 2512, circuits) Weird
			{"Toy", {}, 0},
			{"Bells", {{weird::WE_MEET, 0.f}, {weird::WE_ZANY, 9.f}, {weird::WE_JUMP, 19.f}, {weird::WE_ODD, 0.7f}, {weird::WE_GLIDE, 0.f}}, 5},
			{"Siren", {{weird::WE_MEET, 1.f}, {weird::WE_ZANY, 2.f}, {weird::WE_JUMP, 12.f}, {weird::WE_GLIDE, 1.f}, {weird::WE_WACKY, -12.f}}, 5},
			{"Hollow", {{weird::WE_MEET, 2.f}, {weird::WE_ZANY, 3.f}, {weird::WE_JUMP, 5.f}, {weird::WE_WACKY, 7.f}, {weird::WE_ODD, 0.35f}}, 5},
		},
	};
	return s[kind < 0 ? 0 : (kind >= K_COUNT ? K_COUNT - 1 : kind)][i & 3];
}

/// A starting point on top of the engine's defaults in BRUME.
inline void loadSound(int kind, int i, float* native) {
	nativeDefaults(kind, native);
	const Sound& s = sound(kind, i);
	for (int k = 0; k < s.count; k++)
		if (s.set[k].id >= 0 && s.set[k].id < kNativeMax)
			native[s.set[k].id] = s.set[k].v;
}

/// (lot 0812B, niveaux) The level of a starting point the hand calls (Browse,
/// ? DICE, a pad of the Push's page), dB on its layer, kept in the last native
/// slot (no engine has a control there; it travels with the sound into the
/// atmospheres, the morph, Undo and the patch; 0 = none, the GEN's and every
/// sound of before). Each on layer 2, root + fifth + octave, 6 s
/// (tools/lot0812b_niveaux.cpp PART_BRUME): the 120 spread 20.8 LU (-36.5 .. -15.8 LUFS); brought to
/// -22.9 +-2 LU (their median), a boost at most 12 dB and its peak 6 V.
inline float soundTrimDb(int kind, int i) {
	static const int8_t kTrim[K_COUNT][kSoundsPerKind] = {
		{0, 0, 0, 0},  // Mangrove
		{-14, 0, -34, 73},  // Easel
		{22, 56, 51, 0},  // Solina
		{0, -8, 0, 48},  // PS-3100
		{0, 0, 0, 82},  // SMR
		{-51, -16, -45, -48},  // Grains
		{0, 0, 0, 0},  // Plonk
		{116, 0, 0, 80},  // 3Sisters
		{0, 0, 0, 0},  // Tape
		{21, 0, 83, 0},  // Taurus
		{-12, 14, -15, -10},  // FM ((lot 0812G enquetes) its sounds now FM: -20.6 / -23.2 / -20.3 / -20.8 LUFS, to the default's -21.8)
		{-5, -10, 0, 0},  // PPG
		{0, 0, 0, 0},  // Mimeo
		{11, 0, 46, 0},  // Nature
		{0, 0, 0, 0},  // Additive
		{0, 0, 0, 0},  // Drones
		{0, 0, 0, 15},  // Subharm
		{0, 0, 0, 0},  // Feedback
		{0, 0, 0, 0},  // Metal
		{-7, -7, -8, -5},  // Shepard
		{0, 0, 0, -10},  // Rumble
		{0, 0, 0, -8},  // Hum
		{56, 0, 0, 6},  // Lyra
		{0, 0, 0, 0},  // Spectral
		{-7, 33, 18, -14},  // Storm
		{0, 0, 0, 0},  // Tanpura
		{0, 0, 0, 0},  // Chaos
		{0, 0, 0, 0},  // Xpander
		{0, 0, 0, 0},  // Binaural
		{0, 65, -23, 0},  // Synthi
		{0, 0, 0, 0},  // Baschet
		{0, 0, 0, 0},  // Scanned
		{0, 0, 0, 0},  // ANS
		{0, 0, 0, 0},  // DroneCmd
		{0, 0, 0, 0},  // Resona
		{0, 0, 0, 0},  // Fourses
		{0, 0, 0, 0},  // Weird
	};
	return kind >= 0 && kind < K_COUNT && i >= 0 && i < kSoundsPerKind ? 0.1f * kTrim[kind][i] : 0.f;
}
/// A starting point called by the hand: the sound, and its level.
inline void loadSoundByHand(int kind, int i, float* native) {
	loadSound(kind, i, native);
	native[kSoundLevelSlot] = soundTrimDb(kind, i);
}

}  // namespace brume
