#pragma once
// FORET (lot 25, 28/12): THE LEVEL OF THE VOICES. Each of the 502 voices at its first values, struck
// at full force, its loudest 100 ms K-weighted, against the median of its family: 34 stood apart (a
// METAL CH 9 dB over the closed hats of the library, a SINGING BOWL 10 dB under the tonal ones), so a
// turn of VOICE changed the mix more than the sound. The dB below bring each one there. They are a
// gain beside LEVEL, after the drive and the inserts: the timbre of a voice is what it was.
//   - Engine::voiceTrims: on in a new FORET, off in a patch saved before (it plays as it was mixed).
//   - The factory kits were mixed with the levels of before: levelledFor() takes the same dB off the
//     LEVEL of their tracks (and of the sounds of the library drawn from them), so they do not move.
// Numbers: VOICE (Library.hpp). Included by Engine.hpp.
#include "Families.hpp"  // the fine family of a voice

#include <cmath>
#include <cstdint>

namespace foret {

struct VoiceLevel {
	int16_t voice;
	float db;
};
constexpr VoiceLevel kVoiceLevels[] = {
	// kicks
	{0, -0.1f} /* 808 */, {37, 0.8f} /* 606 */, {66, -3.9f} /* RUMBLE */, {107, -0.3f} /* BIA LIQUID */, {122, 0.2f} /* ACOUSTIC */,
	// snares, rims
	{25, 0.8f} /* 78 RIM */, {88, -0.1f} /* SYNTH SNARE */, {89, -3.6f} /* LOFI SNARE */,
	// hats, cymbals, shakers
	{36, -0.7f} /* 78 HH */, {76, -9.1f} /* METAL CH */, {78, -3.2f} /* NOISE CH */, {79, -8.1f} /* FM HAT */, {83, -2.9f} /* METAL OH */, {84, -1.f} /* NOISE OH */,
	{110, 1.1f} /* HI-HAT CLOSED */, {112, 3.f} /* HI-HAT PEDAL */, {97, -0.7f} /* FM RIDE */, {32, -1.9f} /* 78 TAMBOURINE */, {34, -1.1f} /* 78 METAL BEAT */,
	{133, -0.8f} /* TAM-TAM */,
	// toms, hands (UDU 3.6 dB and DARBUKA DOUM 2.2 asked: what LEVEL can give back to the kits RITUEL and ORIENT)
	{5, -0.9f} /* 808 LOW CONGA */, {39, -1.4f} /* 606 LOW TOM */, {40, -0.2f} /* 606 HI TOM */, {93, -1.3f} /* PSY TOM */, {95, -0.6f} /* FM TOM */,
	{46, -0.6f} /* DARBUKA DOUM */, {48, 4.f} /* DARBUKA KA */, {52, -2.5f} /* TABLA NA */, {53, -5.5f} /* TABLA GE */, {61, -1.8f} /* UDU */,
	// tonal, wood
	{55, 6.5f} /* SINGING BOWL: 10.3 asked, its mallet would peak at 13 V over a ring of 1.4 */, {58, 0.7f} /* WOOD BLOCK */, {129, 0.5f} /* TIMPANI */,
};
inline float voiceTrimDb(int voice) {
	for (const VoiceLevel& v : kVoiceLevels)
		if (v.voice == voice)
			return v.db;
	return 0.f;
}
/// The same as a gain, read from a table (the audio thread, each control block).
inline float voiceTrimGain(int voice) {
	struct Table {
		float g[kAllVoices];
		Table() {
			for (int v = 0; v < kAllVoices; v++)
				g[v] = std::pow(10.f, voiceTrimDb(v) / 20.f);
		}
	};
	static const Table t;
	return voice >= 0 && voice < kAllVoices ? t.g[voice] : 1.f;
}
/// A LEVEL set by ear with the voice as it was (`on`: for a FORET with the trims; false: back) keeps
/// the loudness it had. LEVEL is a square law (levelGain): dB / 40. Its top is the top.
inline float levelledFor(float level, int voice, bool on = true) {
	const float db = voiceTrimDb(voice);
	if (db == 0.f)
		return level;
	const float l = level * std::pow(10.f, (on ? -db : db) / 40.f);
	return l > 1.f ? 1.f : l;
}

// --- VEL>TONE ------------------------------------------------------------------------------------
// 125 voices of 502 moved by less than 1 dB of spectrum between a soft hit and a hard one: a soft hit
// was the hard one turned down. A dose a track: under full force the top of the voice comes down (a
// shelf over the corner of its family, 12 dB less at velocity 35 % with the dose at its top), the
// attack rounds, and each hit falls a little apart (pitch, decay). Force at its top: the voice as it is.
constexpr float kVelToneNew = 0.3f;  // the dose of a new sound
struct VelTone {
	bool on = false;
	float lp = 0.f, k = 0.1f, g = 1.f, goal = 1.f, gk = 0.1f, ramp = 1.f, inc = 0.f, last = 0.f;
	/// Where the top of a family begins.
	static float corner(int family) {
		switch (family) {
			case SF_KICK: return 350.f;
			case SF_BASS: return 500.f;
			case SF_TOM: case SF_CONGA: case SF_HAND: return 700.f;
			case SF_TONAL: case SF_WOOD: case SF_COWBELL: case SF_CLAVE: return 1200.f;
			case SF_CH: case SF_OH: case SF_CYMBAL: case SF_SHAKER: case SF_TAMB: case SF_METAL: return 5000.f;
			default: return 1800.f;
		}
	}
	void strike(float vel, float dose, int family, float sr) {
		if (dose <= 0.f && !on)
			return;
		const float soft = dose <= 0.f ? 0.f : (1.f - (vel < 0.f ? 0.f : (vel > 1.f ? 1.f : vel))) / 0.65f;  // 1 at velocity 35 %
		const float s = dose * (soft > 1.4f ? 1.4f : soft);
		goal = std::pow(10.f, -12.f * s / 20.f);
		const bool rest = std::fabs(last) < 0.02f;  // nothing rings: the attack is this hit's alone
		if (!on)
			lp = last;
		on = true;
		k = 1.f - std::exp(-6.2831853f * corner(family) / sr);
		gk = 1.f - std::exp(-1.f / (0.0003f * sr));
		if (rest) {
			g = goal;
			const float depth = 1.5f * s > 0.9f ? 0.9f : 1.5f * s;
			ramp = 1.f - depth;
			inc = depth / ((0.0015f + 0.004f * s) * sr);
		}
	}
	float process(float y) {
		last = y;
		if (!on)
			return y;
		if (goal == 1.f && g > 0.9999f && ramp >= 1.f) {  // full force, a dose of 0: the voice itself
			lp = y;
			return y;
		}
		lp += k * (y - lp);
		g += gk * (goal - g);
		y = lp + g * (y - lp);
		if (ramp < 1.f) {
			y *= ramp;
			ramp += inc;
		}
		return y;
	}
};

}  // namespace foret
