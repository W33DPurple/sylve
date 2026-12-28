#pragma once
// (2026-12-26) How long a sound takes to speak, and the notes of a GEN held for it.
// GEN keeps the sound by default (Target NOTES) and writes its chords as the style has
// them: stabs of 20 to 35 % of a step. On a sound of a slow attack they ended before it
// opened: DUB on a shakuhachi (Attack 57 %) 24 dB under the same sound's long chords, for
// good (measured 24 s). The sound is the player's: the notes wait for it, up to the next one.
// A sound whose attack is shorter than the notes gets exactly the line of before.
#include "Arp.hpp"
#include "Common.hpp"
#include "Hosts.hpp"

#include <cmath>

namespace canopee {

/// Seconds from the key down to about half the sound's level, `attack` = the common
/// Attack (0..1) of engine `engine`. From each engine's own law (its Voice.hpp / its
/// engine's file); the ones marked (est.) are an estimate, to measure.
inline float speakSeconds(int engine, float attack) {
	const float v = attack > 0.f ? (attack < 1.f ? attack : 1.f) : 0.f;
	const float q = v * v;
	switch (engine) {
		// Struck, plucked, the organ: at once, or the straight ramp CANOPEE adds (lot 19).
		case E_TINE:
		case E_REED:
		case E_ORGAN:
		case E_PIANO:
		case E_PLUCK:
		case E_MALLET: return 0.5f * ownpoly::addedAttack(v);
		// Eight-step envelopes: no Attack on the common page.
		case E_CZ101: return 0.f;
		// A time constant that grows with the square of the knob.
		case E_CHOIR: return 0.69f * (0.003f + 1.5f * q);
		case E_DRONES: return 0.69f * (0.008f + 1.5f * q);
		case E_BOWED: return 0.69f * (0.004f + 0.6f * q);
		// The breath, then the tube, which speaks late (est.: silent on notes of 62 ms).
		case E_WINDS: return 0.08f + 0.69f * (0.006f + 0.5f * q);
		// Straight ramps: half their time.
		case E_ONDE: return 5.f * q * v;
		case E_HOOVER: return 1.5f * q;
		case E_CHIP: return 0.25f * v;
		case E_VIRUS: return 8.f * std::pow(v, 3.4f);
		case E_PPG: return 6.f * q * v;
		case E_PS3100: return 0.0005f * std::pow(10000.f, v);
		case E_JUPITER8: return 0.00035f * std::pow(6000.f, v);
		case E_JP8000: return 0.00018f * std::pow(10000.f, v);
		case E_NORDLEAD: return 0.00018f * std::pow(90000.f, v);
		case E_MONOPOLY: return 0.001f + 4.6f * std::pow(10.f, 6.3f * (v - 1.f));
		case E_PROPHET5: return 0.0008f * std::pow(437.f, v);  // (est.)
		case E_POLYSEM: return 1.2f * std::pow(v, 3.2f);       // (est.)
		// CRESCENDO lets 1 - itself through at once: under a half it is no attack (est.).
		case E_SOLINA: return v > 0.5f ? 0.38f * (2.f * v - 1.f) : 0.f;
		case E_POLYSIX: return 0.083f * std::pow(10.f, (10.f * v - 5.9f) / 2.15f);
		case E_JUNO: {  // Program.hpp's five points, a straight ramp: half its time
			static const float t[5] = {0.0015f, 0.03f, 0.24f, 0.65f, 3.f};
			const int i = v < 0.999f ? static_cast<int>(4.f * v) : 3;
			return 0.5f * (t[i] + (t[i + 1] - t[i]) * (4.f * v - static_cast<float>(i)));
		}
		case E_SPEAK: return 0.69f * 0.002f * std::pow(1000.f, v);
		case E_FARFISA: return 0.69f * 0.0015f * std::pow(2500.f, v);
		// The polysynths of the house, 2 ms to 8 s; DX7 close to them (est.).
		default: return 0.69f * 0.6f * 0.002f * std::pow(4000.f, v);
	}
}

/// How many times that the notes of a GEN last at least: twice, the sound is well open.
constexpr float kSpeakHold = 2.f;
constexpr float kSpeakHoldPulsed = 1.5f;  // POLLEN: heard, still a rhythm

/// The notes of `s` (its first `len` steps, of `stepSeconds` each) shorter than `need`
/// seconds are held that long, the next notes or the end of the line at most (`gap` steps
/// before it). A step that slides or repeats stays as it is. How many were held (0: not a
/// bit changed).
inline int holdToSpeak(Seq::Step* s, int len, float stepSeconds, float need, float gap = 0.f) {
	if (!(need > 0.f) || !(stepSeconds > 0.f))
		return 0;
	int held = 0;
	for (int i = 0; i < len; i++) {
		if (s[i].count <= 0 || s[i].slide || s[i].ratch > 1)
			continue;
		int room = 1, ties = 0;
		while (i + room < len && s[i + room].count <= 0)
			room++;
		while (1 + ties < room && s[i + 1 + ties].tie)
			ties++;
		if (ties == room - 1 && i + room < len && s[i + room].tie)
			continue;  // it goes on under the next notes already
		const float now = static_cast<float>(ties) + (s[i].gate ? 0.01f * static_cast<float>(s[i].gate) : Seq::kGateRef);
		float want = need / stepSeconds;
		if (want > static_cast<float>(room) - gap)
			want = static_cast<float>(room) - gap;
		if (now >= want)
			continue;
		const int through = static_cast<int>(std::ceil(want)) - 1;  // the steps it goes on through
		for (int k = 1; k <= through; k++)
			s[i + k].tie = 1;
		const int gate = static_cast<int>(std::lround(100.f * (want - static_cast<float>(through))));
		s[i].gate = static_cast<uint8_t>(gate < 5 ? 5 : (gate > 100 ? 100 : gate));
		held++;
	}
	return held;
}

}  // namespace canopee
