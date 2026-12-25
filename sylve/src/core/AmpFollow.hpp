#pragma once
// (lot1512 sounddesign, 15/12) THE ENVELOPE FOLLOWER of the MOD base: how loud
// a sound is, as a source of the routes (AMP 1-4 on every machine, core/ModIn.hpp),
// with no cable. Pure C++17, no Rack (tests/test_lot1512_sd_follow.cpp).
//
// What it listens to (FROM), saved by key:
//   --        off (nothing computed)
//   SELF      the machine's own sound (what it hands to Core, before its SOUND stage)
//   PART 1-8  a part of the machine (FORET's tracks, CANOPEE's SON 1 / SON 2...):
//             the machine names them and writes their sound (ModIn::part)
//   FORET..   another machine of the rack, by the voice bus (core/VoiceBus.hpp)
//   VOX IN    ORAGE's jack;  INPUT  Core's input (guitar, microphone)
//   MASTER    Core's master;  BUS A-D  Core's returns
// Its settings: ATTACK, RELEASE, GAIN (dB), THRESH (under it: 0), BAND (FULL;
// LOW under 150 Hz: the kick in a full mix; MID 150 Hz - 2 kHz; HIGH over 2 kHz),
// CURVE (LIN, EXP, LOG; the same three inverted: 1 at rest, 0 on the hit, the
// creative duck). Out: 0..1.
//
// Cost: off = one compare a sample; on = two one-pole filters, a peak follower
// (about 20 flops a sample). Nothing allocated, no exp() on the audio thread
// while the settings and the rate stay (the coefficients are kept).
#include "VoiceBus.hpp"
#include "RackMod.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

constexpr int kAmpFollowers = 4;  // AMP 1-4 of a machine
constexpr int kFollowParts = 8;   // the parts a machine may name

/// What a follower listens to (its place in this list is never saved: the key is).
enum AmpFrom : int {
	AF_OFF,
	AF_SELF,
	AF_PART1,
	AF_MACH1 = AF_PART1 + kFollowParts,  // the machines, in the order of kRackMachineKeys
	AF_VOX = AF_MACH1 + kRackMachines,
	AF_INPUT,
	AF_MASTER,
	AF_BUSA,
	kAmpFroms = AF_BUSA + 4
};
/// The voice-bus cells of Core's sounds (core/VoiceBus.hpp, after VB_VOX).
inline int ampFromCell(int from) {
	if (from >= AF_MACH1 && from < AF_MACH1 + kRackMachines)
		return from - AF_MACH1;  // VB_FORET.. in the same order
	switch (from) {
		case AF_VOX: return VB_VOX;
		case AF_INPUT: return VB_INPUT;
		case AF_MASTER: return VB_MASTER;
		default: return from >= AF_BUSA && from < AF_BUSA + 4 ? VB_BUSA + (from - AF_BUSA) : -1;
	}
}
/// Its key in the patch: "", "SELF", "PART3", "FORET", "VOX", "INPUT", "MASTER", "BUSB".
inline void ampFromKey(int from, char* out, size_t size) {
	if (from == AF_SELF)
		std::snprintf(out, size, "SELF");
	else if (from >= AF_PART1 && from < AF_PART1 + kFollowParts)
		std::snprintf(out, size, "PART%d", from - AF_PART1 + 1);
	else if (from >= AF_MACH1 && from < AF_MACH1 + kRackMachines)
		std::snprintf(out, size, "%s", kRackMachineKeys[from - AF_MACH1]);
	else if (from == AF_VOX)
		std::snprintf(out, size, "VOX");
	else if (from == AF_INPUT)
		std::snprintf(out, size, "INPUT");
	else if (from == AF_MASTER)
		std::snprintf(out, size, "MASTER");
	else if (from >= AF_BUSA && from < kAmpFroms)
		std::snprintf(out, size, "BUS%c", 'A' + (from - AF_BUSA));
	else if (size)
		out[0] = 0;
}
/// The place of a key, AF_OFF when unknown.
inline int ampFromOfKey(const char* key) {
	if (!key || !key[0])
		return AF_OFF;
	char k[16];
	for (int f = 1; f < kAmpFroms; f++) {
		ampFromKey(f, k, sizeof(k));
		if (!std::strcmp(k, key))
			return f;
	}
	return AF_OFF;
}

struct AmpFollow {
	static constexpr int kAttacks = 8, kReleases = 9, kThresholds = 7, kBands = 4, kCurves = 6;
	static constexpr float kAttackS[kAttacks] = {0.0001f, 0.001f, 0.003f, 0.005f, 0.01f, 0.02f, 0.05f, 0.1f};
	static constexpr const char* kAttackNames[kAttacks] = {"0.1ms", "1ms", "3ms", "5ms", "10ms", "20ms", "50ms", "100ms"};
	static constexpr float kReleaseS[kReleases] = {0.01f, 0.02f, 0.05f, 0.1f, 0.2f, 0.3f, 0.5f, 1.f, 2.f};
	static constexpr const char* kReleaseNames[kReleases] = {"10ms", "20ms", "50ms", "100ms", "200ms", "300ms", "500ms", "1s", "2s"};
	static constexpr float kThreshDb[kThresholds] = {-120.f, -48.f, -36.f, -24.f, -18.f, -12.f, -6.f};
	static constexpr const char* kThreshNames[kThresholds] = {"OFF", "-48dB", "-36dB", "-24dB", "-18dB", "-12dB", "-6dB"};
	static constexpr const char* kBandNames[kBands] = {"FULL", "LOW", "MID", "HIGH"};
	static constexpr const char* kCurveNames[kCurves] = {"LIN", "EXP", "LOG", "-LIN", "-EXP", "-LOG"};
	static constexpr int kGainMin = -12, kGainMax = 24;
	static constexpr float kFullScale = 5.f;  // 5 V = 1 (0 dBFS of the machines)
	enum Band { B_FULL, B_LOW, B_MID, B_HIGH };

	// --- settings (saved by Instrument, "pushModSrc" > "amp") ---
	int from = AF_OFF;
	int attack = 2;   // 3 ms
	int release = 4;  // 200 ms
	int gainDb = 6;
	int thresh = 0;  // OFF
	int band = B_FULL;
	int curve = 0;  // LIN
	// --- state ---
	float lpA = 0.f, lpB = 0.f, env = 0.f, out = 0.f;
	int64_t seen = -1;
	int same = 0;
	// kept coefficients
	float dtSeen_ = -1.f;
	int atkSeen_ = -1, relSeen_ = -1, gainSeen_ = 99, thrSeen_ = -1;
	float cAtk_ = 1.f, cRel_ = 1.f, gain_ = 1.f, thr_ = 0.f, thrSpan_ = 1.f;

	bool on() const { return from != AF_OFF; }
	bool isDefault() const {
		AmpFollow d;
		return from == d.from && attack == d.attack && release == d.release && gainDb == d.gainDb && thresh == d.thresh && band == d.band &&
		       curve == d.curve;
	}
	void settingsFrom(const AmpFollow& b) {
		from = b.from;
		attack = b.attack;
		release = b.release;
		gainDb = b.gainDb;
		thresh = b.thresh;
		band = b.band;
		curve = b.curve;
	}
	void reset() {
		lpA = lpB = env = out = 0.f;
		seen = -1;
		same = 0;
	}
	/// Packed for the patch (everything but FROM, which is a key).
	int pack() const { return (attack & 0xF) | ((release & 0xF) << 4) | (((gainDb - kGainMin) & 0x3F) << 8) | ((thresh & 0xF) << 14) | ((band & 0x3) << 18) | ((curve & 0x7) << 20); }
	void unpack(int v) {
		AmpFollow d;
		attack = v & 0xF;
		release = (v >> 4) & 0xF;
		gainDb = ((v >> 8) & 0x3F) + kGainMin;
		thresh = (v >> 14) & 0xF;
		band = (v >> 18) & 0x3;
		curve = (v >> 20) & 0x7;
		if (attack >= kAttacks)
			attack = d.attack;
		if (release >= kReleases)
			release = d.release;
		if (gainDb < kGainMin || gainDb > kGainMax)
			gainDb = d.gainDb;
		if (thresh >= kThresholds)
			thresh = d.thresh;
		if (curve >= kCurves)
			curve = d.curve;
	}

	/// One sample of `x` (volts, mono), `dt` seconds; the band filters' two
	/// coefficients (`cLow` 150 Hz, `cHigh` 2 kHz one-poles) shared by the machine.
	float step(float x, float dt, float cLow, float cHigh) {
		if (!std::isfinite(x))
			x = 0.f;
		if (dt != dtSeen_ || attack != atkSeen_ || release != relSeen_) {
			dtSeen_ = dt;
			atkSeen_ = attack;
			relSeen_ = release;
			const float a = kAttackS[attack < 0 ? 0 : (attack >= kAttacks ? kAttacks - 1 : attack)];
			const float r = kReleaseS[release < 0 ? 0 : (release >= kReleases ? kReleases - 1 : release)];
			cAtk_ = dt > 0.f ? 1.f - std::exp(-dt / a) : 1.f;
			cRel_ = dt > 0.f ? 1.f - std::exp(-dt / r) : 1.f;
		}
		if (gainDb != gainSeen_ || thresh != thrSeen_) {
			gainSeen_ = gainDb;
			thrSeen_ = thresh;
			gain_ = std::pow(10.f, static_cast<float>(gainDb) / 20.f);
			thr_ = thresh <= 0 || thresh >= kThresholds ? 0.f : std::pow(10.f, kThreshDb[thresh] / 20.f);
			thrSpan_ = thr_ < 0.999f ? 1.f / (1.f - thr_) : 1.f;
		}
		float y = x;
		switch (band) {
			case B_LOW:  // two one-poles at 150 Hz
				lpA += cLow * (x - lpA);
				lpB += cLow * (lpA - lpB);
				y = lpB;
				break;
			case B_MID: {  // over 150 Hz, under 2 kHz
				lpA += cLow * (x - lpA);
				const float h = x - lpA;
				lpB += cHigh * (h - lpB);
				y = lpB;
				break;
			}
			case B_HIGH: {  // over 2 kHz, two one-poles
				lpA += cHigh * (x - lpA);
				const float h = x - lpA;
				lpB += cHigh * (h - lpB);
				y = h - lpB;
				break;
			}
			default: break;
		}
		const float rect = std::fabs(y) * (1.f / kFullScale);
		env += (rect > env ? cAtk_ : cRel_) * (rect - env);
		if (env < 1e-9f)
			env = 0.f;
		float l = env * gain_;
		l = l <= thr_ ? 0.f : (l - thr_) * thrSpan_;
		l = l > 1.f ? 1.f : l;
		const int c = curve < 0 || curve >= kCurves ? 0 : curve;
		const int shape = c % 3;
		if (shape == 1)
			l = l * l;
		else if (shape == 2)
			l = 1.f - (1.f - l) * (1.f - l);
		out = c >= 3 ? 1.f - l : l;
		return out;
	}
	/// Off: at rest (0; an inverted curve: 1 would hold a setting, so 0 too).
	void rest() {
		reset();
	}
};

/// The two band coefficients for a sample of `dt`.
struct AmpBands {
	float dt = -1.f, cLow = 1.f, cHigh = 1.f;
	void set(float d) {
		if (d == dt)
			return;
		dt = d;
		cLow = d > 0.f ? 1.f - std::exp(-2.f * 3.14159265f * 150.f * d) : 1.f;
		cHigh = d > 0.f ? 1.f - std::exp(-2.f * 3.14159265f * 2000.f * d) : 1.f;
	}
};

}  // namespace core
