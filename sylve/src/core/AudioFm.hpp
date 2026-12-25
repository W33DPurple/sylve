#pragma once
// (2026-12-02, lot fm_wt) AUDIO-RATE FM FROM ANOTHER MACHINE: the sound of a
// machine of the rack (the voice bus, core/VoiceBus.hpp, no cable) into the
// pitch of the BODY of RACINE or SPORE. Pure C++17, no Rack header
// (tests/test_fm_wt.cpp).
//
//   FM FROM  OFF, then the machines, then VOX IN (ORAGE's jack). The list is
//            this file's own (FmFrom), not the bus's cells: a machine added to
//            the bus later goes AFTER the last one here, so the numbers of the
//            steps' locks stay; the patches keep the key ("fma=CANOPEE").
//   FM AMT   0 (off) .. 1: the deviation, a share of the note itself: 2 amt^2
//            (50 % at half way, 100 % at 71 %, 200 % at the top).
//   FM TONE  a low pass of the modulator, 150 Hz .. 12 kHz, open at 1.
//
// LINEAR FM, AC coupled: the frequency played is the note times
//     m = 1 + d y
// y the modulator (mono, softly limited to +-1, its own mean taken out at
// 10 Hz), so the mean of m is 1 and the note does not move, whatever the
// sound. Past 100 % the frequency would go under 0, which the oscillators of
// the replicas cannot do: it stops there instead (as on the Easel), and what
// the floor (or the ceiling) added to the phase is owed (`owed`) and given
// back over 5 ms. The phase is then never more than a few milliseconds of the
// note away from the unmodulated one: the mean pitch is the note's, exactly.
// (An exponential FM has no such law: its mean moves with the sound of the
// source, beat by beat.)
//
// m is bounded ([kFloor, kCeil], and the pitch kept in what the engines take),
// so RACINE into SPORE into RACINE cannot run away.
//
// No click: the amount glides over 5 ms, a change of source goes through
// nothing (5 ms down, 5 ms up), a source that stops writing (removed,
// bypassed) fades out from the last sample it gave. OFF or 0: process() gives
// exactly 1 and reads nothing.
#include "VoiceBus.hpp"

#include <cmath>
#include <cstring>

namespace core {

/// FM FROM. Never moved nor reordered (a step's lock is this number): a new
/// machine goes after the last one.
enum FmFrom : int {
	FMF_OFF,
	FMF_FORET,
	FMF_RACINE,
	FMF_CANOPEE,
	FMF_CHANT,
	FMF_ROSEE,
	FMF_BRUME,
	FMF_ORAGE,
	FMF_RECOLTE,
	FMF_SPORE,
	FMF_FRICHE,
	FMF_POLLEN,
	FMF_SOURCE,
	FMF_LIANE,
	FMF_VOX,
	FMF_COUNT
};
/// The patch's keys, and what the display says (8 characters at most).
constexpr const char* kFmFromKeys[FMF_COUNT] = {"OFF",     "FORET", "RACINE", "CANOPEE", "CHANT",  "ROSEE", "BRUME", "ORAGE",
                                                "RECOLTE", "SPORE", "FRICHE", "POLLEN",  "SOURCE", "LIANE", "VOX"};
constexpr const char* kFmFromNames[FMF_COUNT] = {"OFF",     "FORET", "RACINE", "CANOPEE", "CHANT",  "ROSEE", "BRUME", "ORAGE",
                                                 "RECOLTE", "SPORE", "FRICHE", "POLLEN",  "SOURCE", "LIANE", "VOX IN"};
constexpr int kFmFromCell[FMF_COUNT] = {-1,         VB_FORET, VB_RACINE, VB_CANOPEE, VB_CHANT,  VB_ROSEE, VB_BRUME, VB_ORAGE,
                                        VB_RECOLTE, VB_SPORE, VB_FRICHE, VB_POLLEN,  VB_SOURCE, VB_LIANE, VB_VOX};

/// A source as it may play on the machine `self` (its own FmFrom): itself and
/// a number this version does not know are OFF.
constexpr int fmFromSafe(int from, int self) { return from <= FMF_OFF || from >= FMF_COUNT || from == self ? static_cast<int>(FMF_OFF) : from; }
/// The key of a patch; unknown (a later version's machine), empty: OFF.
inline int fmFromByKey(const char* key) {
	for (int k = 0; key && k < FMF_COUNT; k++)
		if (!std::strcmp(key, kFmFromKeys[k]))
			return k;
	return FMF_OFF;
}
/// The next source one way or the other, the machine itself left out.
inline int fmFromTurn(int from, int dir, int self) {
	int f = fmFromSafe(from, self) + (dir > 0 ? 1 : -1);
	if (f == self)
		f += dir > 0 ? 1 : -1;
	return f < FMF_OFF ? static_cast<int>(FMF_OFF) : f >= FMF_COUNT ? fmFromSafe(from, self) : f;
}

/// FM AMT as a deviation (1 = 100 % of the note).
inline float fmDeviation(float amt) {
	amt = amt < 0.f ? 0.f : (amt > 1.f ? 1.f : amt);
	return 2.f * amt * amt;
}
/// FM TONE as a frequency; 1 = open.
inline float fmToneHz(float tone) { return 150.f * std::pow(80.f, tone < 0.f ? 0.f : (tone > 1.f ? 1.f : tone)); }

/// (lot 0812D modfm, ANALYSE_0712 G8) FM RATIO: SOUND (0, the machine's sound
/// itself, as before) or the ratio of a sine of the machine's own to the note
/// (1/2 .. 7): the machine chosen no longer modulates, it OPENS the FM (its
/// envelope, after TONE), so the sidebands sit on the note's harmonics (half
/// of them for 1/2 and 3/2), in the scale whatever the source plays. A ratio
/// added later goes after the last one (a step's lock is this number).
constexpr int kFmRatios = 9;
constexpr float kFmRatioOf[kFmRatios] = {0.f, 0.5f, 1.f, 1.5f, 2.f, 3.f, 4.f, 5.f, 7.f};
constexpr const char* kFmRatioNames[kFmRatios] = {"SOUND", "1/2", "1", "3/2", "2", "3", "4", "5", "7"};
inline float fmRatio(float v) {
	const int i = v >= 0.f && v < 64.f ? static_cast<int>(v + 0.5f) : 0;
	return kFmRatioOf[i < kFmRatios ? i : kFmRatios - 1];
}

struct AudioFm {
	static constexpr float kFloor = 0.02f, kCeil = 3.2f;
	static constexpr float kMinHz = 8.f, kMaxHz = 5800.f;  // what every engine takes (ACID's TUNING may be 5 semitones down)
	static constexpr float kFade = 0.005f;                 // seconds

	int cur = FMF_OFF;        // the source heard (a new one waits for the fade)
	float gain = 0.f;         // the fade of the source
	float there = 0.f;        // the fade of its presence
	float amtNow = 0.f;
	float last = 0.f;         // its last sample, held while it fades out
	float dc = 0.f;
	float ic1 = 0.f, ic2 = 0.f, a1 = 0.f, a2 = 0.f, a3 = 0.f, toneFor = -1.f, rateFor = 0.f;
	float owed = 0.f;         // samples of phase the floor or the ceiling added
	int64_t seen = -1;
	int same = 0;
	bool fresh = true;        // the mean starts at the first sample
	// (lot 0812D modfm) NORM and RATIO: the source's slow RMS (SOUND + NORM),
	// its envelope and the peak that envelope is measured against (RATIO), the
	// phase of the sine of the ratio.
	float ms = 0.f, follow = 0.f, peak = 0.f;
	double ratioPhase = 0.0;

	void reset() { *this = AudioFm(); }
	bool idle() const { return gain <= 0.f; }

	/// One sample: what the frequency is multiplied by (exactly 1 when OFF).
	/// `from` already safe (fmFromSafe), `hz` the note.
	/// (lot 0812D modfm) `ratio`: 0 = SOUND (the law of before, to the bit when
	/// `norm` is off too), else the sine of `ratio` x `hz` opened by the
	/// source's envelope over its own recent peak: a source at -30 dB opens it
	/// as far as one at -10 dB. `norm` (SOUND): the source divided by its slow
	/// RMS (300 ms), so that 50 % is 50 % whatever its level.
	float process(int from, float amt, float tone, float hz, float sr, float ratio = 0.f, bool norm = false) {
		const bool on = from != FMF_OFF && amt > 0.f;
		if (!on && gain <= 0.f)
			return 1.f;
		const float step = 1.f / (kFade * sr);
		if (gain <= 0.f) {  // it starts, or another source after the fade
			if (cur != from || fresh) {
				cur = from;
				seen = -1;
				same = 0;
				there = last = 0.f;
				ic1 = ic2 = 0.f;
				fresh = true;
				ms = follow = peak = 0.f;
			}
			amtNow = amt;
		}
		if (on && from == cur) {
			gain = gain + step < 1.f ? gain + step : 1.f;
			amtNow += (amt - amtNow) * step;
		}
		else {
			gain -= step;
			if (gain <= 0.f) {
				gain = 0.f;
				owed = 0.f;
				fresh = true;
				return 1.f;
			}
		}
		// What it hears: mono, held while it fades out when nobody writes it.
		float l, r;
		if (VoiceBus::get().read(kFmFromCell[cur], l, r, seen, same)) {
			last = 0.5f * (l + r);
			there = there + step < 1.f ? there + step : 1.f;
		}
		else
			there = there - step > 0.f ? there - step : 0.f;
		// Softly limited to +-1 (a machine at its usual level, 2 to 3 V, is
		// about two thirds of the way), so that no level runs away.
		float x = 0.4f * (last < -20.f ? -20.f : (last > 20.f ? 20.f : last));
		if (norm && ratio <= 0.f) {
			// (lot 0812D modfm) NORM: over its RMS (a sine comes to 0.99 at its
			// crests, as a 3 V one did), a source under 10 mV RMS still fades.
			const float v = last < -20.f ? -20.f : (last > 20.f ? 20.f : last);
			ms += (v * v - ms) * (3.333f / sr);
			const float rms = std::sqrt(ms);
			x = 0.7f * v / (rms > 0.01f ? rms : 0.01f);
		}
		x /= std::sqrt(1.f + x * x);
		if (tone < 0.999f) {
			if (tone != toneFor || sr != rateFor) {
				toneFor = tone;
				rateFor = sr;
				const float f = fmToneHz(tone);
				const float g = std::tan(3.14159265f * (f < 0.45f * sr ? f : 0.45f * sr) / sr), k = 1.41421356f;
				a1 = 1.f / (1.f + g * (g + k));
				a2 = g * a1;
				a3 = g * a2;
			}
			const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
			ic1 = 2.f * v1 - ic1;
			ic2 = 2.f * v2 - ic2;
			x = v2;
		}
		else  // open: the filter follows, so that turning it on does not jump
			ic2 = x, ic1 = 0.f;
		if (fresh) {
			fresh = false;
			dc = x;
		}
		dc += (x - dc) * (62.83f / sr);  // 10 Hz
		float mod = x - dc;
		if (ratio > 0.f) {
			// (lot 0812D modfm) RATIO: the envelope of the source (1 ms up, 80 ms
			// down) over the highest it reached lately (falling to half in 2 s,
			// never under 20 mV-ish: silence stays silence) opens a sine at the
			// ratio of the note. No mean to take out: a sine has none.
			const float a = std::fabs(x);
			follow += (a - follow) * (a > follow ? (sr > 1000.f ? 1000.f / sr : 1.f) : 12.5f / sr);
			peak = follow > peak ? follow : peak * (1.f - 0.35f / sr);
			const float open = follow / (peak > 0.008f ? peak : 0.008f);
			ratioPhase += static_cast<double>(ratio * hz / sr);
			ratioPhase -= std::floor(ratioPhase);
			mod = (open < 1.f ? open : 1.f) * static_cast<float>(std::sin(6.283185307179586 * ratioPhase));
		}
		const float want = 1.f + fmDeviation(amtNow) * gain * there * mod;
		// The floor and the ceiling, what they add to the phase given back.
		float lo = hz > 1.f ? kMinHz / hz : kMinHz;
		lo = lo < kFloor ? kFloor : (lo > 0.9f ? 0.9f : lo);
		float hi = hz > 1.f ? kMaxHz / hz : kCeil;
		hi = hi > kCeil ? kCeil : (hi < 1.1f ? 1.1f : hi);
		float m = want - owed * step;
		m = m < lo ? lo : (m > hi ? hi : m);
		if (!std::isfinite(m)) {
			reset();
			return 1.f;
		}
		owed += m - want;
		const float most = 3.f / step;
		owed = owed < -most ? -most : (owed > most ? most : owed);
		return m;
	}
};

}  // namespace core
