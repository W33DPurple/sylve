#pragma once
// (r2, 2026-11-14, son.md S1 / S3) LevelMatch: the loudness of what a GEN drew,
// matched to a target as it plays. A GEN of SOUND (CANOPEE's DRAW, ROSEE's GEN
// of a climate) came out anywhere from -37 to -9 LUFS: chosen at random, the
// engine, its settings and the notes give any level. Rendering the sound aside
// would cost the audio thread tens of milliseconds at the moment of the GEN
// (Push events are taken there), so the sound is measured as it plays instead:
//
//   - the signal BEFORE the trim (the engine's own) goes through the K weighting
//     of ITU-R BS.1770 (a high shelf of +4 dB over 1.7 kHz, a high pass at 38 Hz);
//   - blocks of 400 ms, a new one every 100 ms; the silent ones (under -50 LUFS:
//     between notes, before the first) are left out, then those 10 LU under the
//     mean of the others (BS.1770's relative gate);
//   - after each block the gain toward the target is computed again, and the
//     gain heard glides to it over ~150 ms (no jump, no click);
//   - after kBlocksDone blocks with sound (2 s of sound) it stops: the gain is
//     the sound's own from then on (the caller saves it with the sound).
//
// Volts as the machines speak them: 10 V = 0 dBFS. Plain C++, no allocation,
// a fixed table of blocks: safe on the audio thread.
#include "../core/FastMath.hpp"  // (r4 perf)
#include "../core/KeepText.hpp"
#include "../core/Temp.hpp"
#include <cmath>
#include <cstdint>

namespace levelmatch {

/// One biquad (direct form I), the cookbook's formulas as pyloudnorm writes the K filter.
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float x1 = 0.f, x2 = 0.f, y1 = 0.f, y2 = 0.f;
	float process(float x) {
		float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
		x2 = x1;
		x1 = x;
		y2 = y1;
		y1 = std::isfinite(y) ? y : 0.f;
		return y1;
	}
	void reset() { x1 = x2 = y1 = y2 = 0.f; }
	void highShelf(float sr, float fc, float gainDb, float q) {
		const double A = std::pow(10.0, gainDb / 40.0), w = 2.0 * 3.14159265358979 * fc / sr;
		const double cs = std::cos(w), al = std::sin(w) / (2.0 * q), sA = 2.0 * std::sqrt(A) * al;
		const double a0 = (A + 1) - (A - 1) * cs + sA;
		b0 = static_cast<float>(A * ((A + 1) + (A - 1) * cs + sA) / a0);
		b1 = static_cast<float>(-2 * A * ((A - 1) + (A + 1) * cs) / a0);
		b2 = static_cast<float>(A * ((A + 1) + (A - 1) * cs - sA) / a0);
		a1 = static_cast<float>(2 * ((A - 1) - (A + 1) * cs) / a0);
		a2 = static_cast<float>(((A + 1) - (A - 1) * cs - sA) / a0);
	}
	void highPass(float sr, float fc, float q) {
		const double w = 2.0 * 3.14159265358979 * fc / sr, cs = std::cos(w), al = std::sin(w) / (2.0 * q);
		const double a0 = 1 + al;
		b0 = static_cast<float>((1 + cs) / 2 / a0);
		b1 = static_cast<float>(-(1 + cs) / a0);
		b2 = b0;
		a1 = static_cast<float>(-2 * cs / a0);
		a2 = static_cast<float>((1 - al) / a0);
	}
};

/// The K weighting of one channel.
struct KWeight {
	Biquad shelf, pass;
	void setRate(float sr) {
		shelf.highShelf(sr, 1681.974f, 3.999843f, 0.7071752f);
		pass.highPass(sr, 38.13547f, 0.5003270f);
	}
	void reset() {
		shelf.reset();
		pass.reset();
	}
	float process(float x) { return pass.process(shelf.process(x)); }
};

/// LUFS of a mean square (K weighted, both channels summed, 1.0 = full scale).
inline float lufsOf(double z) { return z > 1e-12 ? static_cast<float>(-0.691 + 10.0 * std::log10(z)) : -120.f; }

struct Matcher {
	static constexpr int kBlocksMax = 40;   // 400 ms blocks kept (4 s of sound)
	static constexpr int kBlocksDone = 20;  // blocks with sound before it stops (2 s)
	static constexpr float kSilentLufs = -50.f;
	static constexpr float kGainMin = 0.0316f, kGainMax = 31.6f;  // +-30 dB

	bool active = false;
	float target = -18.f;  // LUFS of the signal times the gain
	// A ceiling for the crests (volts, 0 = none): the gain never takes the
	// loudest sample heard so far above it (a pluck matched in loudness would
	// reach the guard of the output: its crests are far above its RMS).
	float ceiling = 0.f;
	float peakIn = 0.f;
	// (v10) How far the gain may climb at each new block (dB, 0 = no limit, as
	// before). ROSEE's first GEN of AMBIENT: the first block caught the quiet
	// start of a long reverb (-47 dB), the gain jumped +31 dB, the first big
	// strike came 300 ms later and hit the 10 V guard for the whole first bar.
	// Going down stays at once.
	float riseDb = 0.f;
	// (v10) Room kept for crests not heard yet, over the first kEarlyBlocks
	// blocks with sound (1 = none, as before): the ceiling counts the loudest
	// sample heard so far times this. ROSEE's first GEN of DOWNTMPO: one soft
	// strike, then 700 ms of near silence while the gain climbed, then a strike
	// twice as loud at 9.6 V.
	float earlyRoom = 1.f;
	static constexpr int kEarlyBlocks = 10;
	// (v10, pass 2) One block kept each `every` hundred milliseconds (1 = all of them,
	// as before): the 20 blocks then span `every` times as long (ROSEE's second look).
	int every = 1;
	// (corr rythme, C7) Blocks heard before the gain may climb over where it started (0 = at
	// once, as before), and the blocks after which it stops (kBlocksDone unless asked): ÉPINE's
	// MUTATE heard the quiet start of its bar, climbed 3 dB a block, and its bar's last hits came
	// 2 dB over the level of before. Both set after start().
	int holdUp = 0;
	int doneBlocks = kBlocksDone;
	// (lot2012 niveaux3) An isolated crest left out of the ceiling (0 = none, as before): the
	// ceiling counts the second loudest 100 ms step, or the loudest times this when it stands
	// over it by more. ROSEE's DOWNTMPO: a lone 10 V strike at the start held its match, the
	// check after it lifted the climate 2.8 dB around 12 s. Set by the caller, kept by start().
	float peakSkip = 0.f;
	float pk1 = 0.f, pk2 = 0.f, subPk = 0.f;
	// (lot2012 niveaux3) A block from the first 100 ms step with sound (28/12: the silences after it count,
	// as in the look that follows: leaving them out, a stab came 4 dB low, then rose after eight seconds)
	// (false = the four last steps, from the fourth, as before). CANOPEE's first note of a GEN
	// played at the gain it started from for 400 ms, then a block of mostly silence: 6 to 7 dB
	// off. Set after start().
	bool quick = false;
	int lead = 0;  // quick: the steps since the first with sound, 4 at most
	// (28/12) A block under this (LUFS, before the gain) is not the sound: its gain is known, so what
	// comes far under is the tail of the sound before, or a slow attack. CANOPEE's instruments chosen
	// by the hand: KORA and BOUZOUKI came at +30 dB, OMNI, Polysix, NOVA 7 dB over themselves, on the
	// guard. Set after start(); not saved.
	float quietLufs = kSilentLufs;
	float sampleRate = 48000.f;
	float want = 1.f;      // the gain toward the target (follows each block)
	KWeight kl, kr;
	double sub[4] = {};    // the last four 100 ms sums (a block = their mean)
	int subAt = 0, subCount = 0, subLen = 4800, subN = 0;
	double subSum = 0.0;
	float block[kBlocksMax] = {};  // the mean squares of the blocks with sound
	int blocks = 0;
	int seen = 0;          // 100 ms steps since the start (a time-out: 20 s)

	void setRate(float sr) {
		sampleRate = sr > 1000.f ? sr : 48000.f;
		kl.setRate(sampleRate);
		kr.setRate(sampleRate);
		subLen = static_cast<int>(sampleRate * 0.1f);
	}
	/// Starts measuring; `from` = the gain heard until the first estimate.
	void start(float targetLufs, float from) {
		active = true;
		waits = false;
		target = targetLufs;
		want = from;
		kl.reset();
		kr.reset();
		subAt = subCount = subN = 0;
		subSum = 0.0;
		blocks = 0;
		seen = 0;
		peakIn = 0.f;
		pk1 = pk2 = subPk = 0.f;  // (lot2012 niveaux3)
		holdUp = 0;  // (corr rythme, C7)
		doneBlocks = kBlocksDone;
		quick = false;  // (lot2012 niveaux3)
		lead = 0;
		quietLufs = kSilentLufs;
	}
	void stop() { active = false; }
	/// (2026-12-26) The same sound on other notes: what it heard is dropped, its target, its
	/// ceiling, its settings and the gain it had found stay.
	void again() {
		kl.reset();
		kr.reset();
		subAt = subCount = subN = lead = 0;
		subSum = 0.0;
		blocks = 0;
		seen = 0;
		peakIn = 0.f;
		pk1 = pk2 = subPk = 0.f;
	}
	// (corrlis) Read from a patch: it waits for the first sound (a patch opened with the
	// clock stopped), then goes on with the blocks it had.
	bool waits = false;
	template <typename A>
	void keep(A& a) {
		int kept = blocks;  // (the audio may add one meanwhile)
		a(active), a(target), a(ceiling), a(peakIn), a(riseDb), a(earlyRoom), a(every), a(holdUp), a(doneBlocks);
		a(peakSkip), a(pk1), a(pk2), a(subPk), a(quick), a(want), a(sub), a(subAt), a(subCount), a(kept), a(seen);
		if (A::reads) {
			kept = blocks = kept < 0 ? 0 : (kept > kBlocksMax ? kBlocksMax : kept);
			subAt &= 3;
			subCount = subCount < 0 ? 0 : (subCount > 4 ? 4 : subCount);
			every = every < 1 ? 1 : every;
			want = want < kGainMin ? kGainMin : (want > kGainMax ? kGainMax : want);
			subSum = 0.0;
			subN = 0;
			kl.reset();
			kr.reset();
			waits = active;
		}
		for (int i = 0; i < kept; i++)
			a(block[i]);
	}
	/// The integrated loudness of the blocks kept (BS.1770's relative gate), -120 = none.
	float measured() const {
		if (blocks <= 0)
			return -120.f;
		double sum = 0.0;
		for (int i = 0; i < blocks; i++)
			sum += block[i];
		float rel = lufsOf(sum / blocks) - 10.f;
		double s2 = 0.0;
		int n = 0;
		for (int i = 0; i < blocks; i++)
			if (lufsOf(block[i]) >= rel) {
				s2 += block[i];
				n++;
			}
		return n ? lufsOf(s2 / n) : lufsOf(sum / blocks);
	}
	/// One sample of the signal BEFORE the gain, in volts. True when it has just finished.
	bool feed(float l, float r) {
		if (!active || core::tempHook())  // (corrjeu) TEMP held: what it hears is not the sound to match
			return false;
		if (waits) {  // (corrlis)
			if (!(std::fabs(l) + std::fabs(r) > 1e-3f))
				return false;
			waits = false;
		}
		float a = kl.process(0.1f * l), b = kr.process(0.1f * r);
		subSum += static_cast<double>(a) * a + static_cast<double>(b) * b;
		float pk = std::fabs(l) > std::fabs(r) ? std::fabs(l) : std::fabs(r);
		if (pk > peakIn && std::isfinite(pk))
			peakIn = pk;
		if (pk > subPk && std::isfinite(pk))
			subPk = pk;
		if (++subN < subLen)
			return false;
		if (subPk > pk1) {  // (lot2012 niveaux3) the two loudest 100 ms steps
			pk2 = pk1;
			pk1 = subPk;
		}
		else if (subPk > pk2)
			pk2 = subPk;
		subPk = 0.f;
		sub[subAt] = subSum / subN;
		subAt = (subAt + 1) & 3;
		subSum = 0.0;
		subN = 0;
		if (subCount < 4)
			subCount++;
		if (++seen > 200) {  // 20 s and still not enough sound: what it has
			active = false;
			return true;
		}
		if (quick && (lead > 0 || lufsOf(sub[(subAt + 3) & 3]) >= quietLufs))
			lead = lead < 4 ? lead + 1 : 4;
		if (subCount < 4 && !quick)
			return false;
		if (every > 1 && seen % every != 0)
			return false;
		double z = 0.25 * (sub[0] + sub[1] + sub[2] + sub[3]);
		if (quick) {  // (lot2012 niveaux3) from its first step with sound
			z = 0.0;
			for (int i = 1; i <= lead; i++)
				z += sub[(subAt + 4 - i) & 3] / lead;
		}
		if (lufsOf(z) < quietLufs)
			return false;
		if (blocks < kBlocksMax)
			block[blocks++] = static_cast<float>(z);
		float m = measured();
		float g = std::pow(10.f, (target - m) / 20.f);
		const float pkUse = peakSkip > 0.f ? (pk2 > pk1 * peakSkip ? pk2 : pk1 * peakSkip) : peakIn;  // (lot2012 niveaux3)
		const float pkRoom = blocks < kEarlyBlocks ? pkUse * earlyRoom : pkUse;  // (v10)
		if (ceiling > 0.f && pkUse > 1e-6f && g * pkRoom > ceiling)
			g = ceiling / pkRoom;
		if (blocks < holdUp && g > want)  // (corr rythme, C7) not up before a bar is heard
			g = want;
		if (riseDb > 0.f) {
			const float up = want * std::pow(10.f, riseDb / 20.f);
			if (g > up)
				g = up;
		}
		want = g < kGainMin ? kGainMin : (g > kGainMax ? kGainMax : g);
		if (blocks >= (doneBlocks > kBlocksMax ? kBlocksMax : doneBlocks)) {  // (corr rythme, C7) kBlocksDone unless asked
			active = false;
			return true;
		}
		return false;
	}
};

/// (lot2012 niveaux2) The loudness a sound has had lately, measured as the Matcher measures
/// (K weighting, 400 ms blocks, the silent ones out, then those 10 LU under the others):
/// the last kKeep blocks with sound (6.4 s). A meter only: it changes nothing it hears.
/// Fed with the signal AFTER the gain, it is the target a new sound must reach to come
/// out at the level of the one it replaces.
struct Recent {
	static constexpr int kKeep = 16;
	KWeight kl, kr;
	double sum = 0.0;
	int n = 0, len = 19200;
	float block[kKeep] = {};
	int at = 0, count = 0;
	void setRate(float sr) {
		kl.setRate(sr > 1000.f ? sr : 48000.f);
		kr.setRate(sr > 1000.f ? sr : 48000.f);
		len = static_cast<int>((sr > 1000.f ? sr : 48000.f) * 0.4f);
	}
	void reset() {
		kl.reset();
		kr.reset();
		sum = 0.0;
		n = at = count = 0;
	}
	void feed(float l, float r) {
		float a = kl.process(0.1f * l), b = kr.process(0.1f * r);
		sum += static_cast<double>(a) * a + static_cast<double>(b) * b;
		if (++n < len)
			return;
		const double z = sum / n;
		sum = 0.0;
		n = 0;
		if (!(lufsOf(z) >= Matcher::kSilentLufs))
			return;
		block[at] = static_cast<float>(z);
		at = (at + 1) % kKeep;
		if (count < kKeep)
			count++;
	}
	/// LUFS of the blocks kept (the relative gate), -120 = none.
	float measured() const {
		if (count <= 0)
			return -120.f;
		double s = 0.0;
		for (int i = 0; i < count; i++)
			s += block[i];
		const float rel = lufsOf(s / count) - 10.f;
		double s2 = 0.0;
		int m = 0;
		for (int i = 0; i < count; i++)
			if (lufsOf(block[i]) >= rel) {
				s2 += block[i];
				m++;
			}
		return m ? lufsOf(s2 / m) : lufsOf(s / count);
	}
};

/// Integrated loudness of a whole take (BS.1770: 400 ms blocks every 100 ms,
/// gates at -70 LUFS and 10 LU under the mean): the measure of the tests and
/// of the tools. Fixed room: up to kMax blocks (60 s), the rest ignored.
struct Integrated {
	static constexpr int kMax = 600;
	KWeight kl, kr;
	double sub[4] = {};
	int subAt = 0, subCount = 0, subN = 0, subLen = 4800;
	double subSum = 0.0;
	float block[kMax] = {};
	int blocks = 0;
	explicit Integrated(float sr = 48000.f) {
		kl.setRate(sr);
		kr.setRate(sr);
		subLen = static_cast<int>(sr * 0.1f);
	}
	void add(float l, float r) {
		float a = kl.process(0.1f * l), b = kr.process(0.1f * r);
		subSum += static_cast<double>(a) * a + static_cast<double>(b) * b;
		if (++subN < subLen)
			return;
		sub[subAt] = subSum / subN;
		subAt = (subAt + 1) & 3;
		subSum = 0.0;
		subN = 0;
		if (subCount < 4)
			subCount++;
		if (subCount == 4 && blocks < kMax)
			block[blocks++] = static_cast<float>(0.25 * (sub[0] + sub[1] + sub[2] + sub[3]));
	}
	float lufs() const {
		double s = 0.0;
		int n = 0;
		for (int i = 0; i < blocks; i++)
			if (lufsOf(block[i]) > -70.f) {
				s += block[i];
				n++;
			}
		if (!n)
			return -120.f;
		float rel = lufsOf(s / n) - 10.f;
		double s2 = 0.0;
		int n2 = 0;
		for (int i = 0; i < blocks; i++)
			if (lufsOf(block[i]) > -70.f && lufsOf(block[i]) >= rel) {
				s2 += block[i];
				n2++;
			}
		return n2 ? lufsOf(s2 / n2) : -120.f;
	}
};

/// The gain heard, gliding to where it is going (~150 ms), exactly 1 at rest
/// when it is asked 1 (the sound of before untouched).
inline void glide(float& now, float want, float sampleRate, float seconds = 0.15f) {
	if (now == want)
		return;
	now += (want - now) * (1.f - core::fast::exp(-1.f / (seconds * sampleRate)));  // (r4 perf)
	if (std::fabs(now - want) < 1e-5f * (want > 1.f ? want : 1.f))
		now = want;
}

}  // namespace levelmatch
