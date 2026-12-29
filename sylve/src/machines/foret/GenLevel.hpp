#pragma once
// FORÊT (2026-11-17, crash test): the loudness of what GEN drew, matched as
// it plays (machines/LevelMatch.hpp, as CANOPEE's and ROSEE's GEN).
//
// - Each track's loudness is followed all the time (K weighting, 100 ms
//   steps, the silent ones left out, a slow mean): what a track sounded like
//   before a GEN of its sound.
// - GEN SOUND / ALL on a machine that played: each track whose sound was
//   drawn is matched to the loudness it had (its own Matcher, on its own
//   signal before the trim); the trim is written into its LEVEL, gliding a
//   little each 100 ms, for 2 s of sound (then it is the sound's own).
//   Before: up to +8 LU over the kit.
// - GEN from an empty FORET: the whole mix matched to kEmptyTarget (before:
//   -22.5 to -9.8 LUFS), the trim written into the eight LEVELs.
// - A LEVEL turned by the hand on a track being matched: that track stops.
// Audio thread: nothing allocated, no lock.
#include "../LevelMatch.hpp"
#include "Params.hpp"

#include <algorithm>
#include <cmath>

namespace foret {

struct GenLevel {
	static constexpr float kEmptyTarget = -15.f;  // LUFS, FORET's median kit (crash test "sortie")
	static constexpr float kCeiling = 6.f;  // volts: the gain never takes the loudest crest heard over it (TP +3.6 dBTP without); (reana3) 7 -> 6, the knee of the bus: GEN SOUND +1.3 -> +1.0 dBTP (5 V: +0.6, but 7.2 LU between draws on MIXTE)
	// (2026-11-18, fix2) From an empty FORET the mix may take its crests into
	// the bus's soft knee (6 V, then a tanh to 10 V): a sparse pattern under a
	// peaky kick stayed 10 LU under the others at 7 V (12.2 LU between GENs).
	// (lot2012 foret2) 9.5 -> 13.4 V (+3 dB): the crests held 46 GENs of 195 (5 seeds x 39
	// styles), 20 of them 1.6 to 4.7 LU under their level (GARAGE, DUBSTEP, AMBIENT, LATIN);
	// they were drawn again before corr2 (R4), then left short. The bus's knee (6 V, a tanh
	// to 10 V) and its soft ceiling (8.5 V, the whole hit taken down at once, 13 ms held)
	// take the crests: the hit loses its peak, not its shape.
	static constexpr float kCeilingEmpty = 13.4f;
	static constexpr float kTrimMin = 0.25f, kTrimMax = 4.f;  // +-12 dB of LEVELGAIN
	/// (corr rythme, C3) The style's place against kEmptyTarget (dB; the caller's,
	/// before start(): genStyleLevelDb). 0 = as before.
	float emptyOffsetDb = 0.f;
	double sum[kTracks] = {};
	double loud[kTracks] = {};  // mean K power of the track's blocks with sound (0 = never heard)
	int n = 0, len = 4800;
	levelmatch::Matcher match[kTracks];
	levelmatch::Matcher mix;
	bool mixOn = false;
	float base[kTracks] = {};    // the LEVEL the GEN wrote
	float wrote[kTracks] = {};   // the LEVEL this wrote last (another value: the hand moved it)
	int pidx[kTracks] = {TP_LEVEL, TP_LEVEL, TP_LEVEL, TP_LEVEL, TP_LEVEL, TP_LEVEL, TP_LEVEL, TP_LEVEL};  // (fix2) what is written: LEVEL, a break's GAIN
	uint8_t on = 0;              // the tracks being matched
	float sr = 0.f;
	// (v10) GEN SOUND matched on the WHOLE mean power of each track, its
	// silences in, over the same span before and after (two bars, 2 to 8 s):
	// the pattern does not change, so that is like for like. Until v10 the
	// match read the blocks with sound only (the Matcher's gate): a new sound
	// shorter or sparser than the old one was matched on its loud blocks and
	// came out 2 to 6 LU under the kit (PSYCHILL, FUNK, ORIENT, LATIN, GARAGE,
	// AMBIENT: v8), a denser one over it (INDUS up to -9.5 LUFS).
	static constexpr int kAllBlocks = 80;  // 8 s of 100 ms blocks
	double allRing[kTracks][kAllBlocks] = {};
	int allAt[kTracks] = {}, allCount[kTracks] = {};
	float barLen = 0.f;  // a bar in samples (the caller's, before start()); 0: 2 s
	struct PlainMatch {
		bool active = false;
		double target = 0.0, sum = 0.0;
		long n = 0;
		int blocks = 0, need = 20;
		float want = 1.f, peakIn = 0.f;
		bool struck = false;  // struck since it listens (not kept in the patch)
	};
	PlainMatch plain[kTracks];
	uint8_t plainOn = 0;
	/// (relecture) The blocks where each track was struck, as allRing: a crash every four bars has
	/// two bars with its tail alone, or nothing, and those are not like for like (LEVEL went to
	/// twice or half of itself). Such a track is matched on its blocks with sound (match[]).
	bool hitRing[kTracks][kAllBlocks] = {};
	uint8_t struckNow = 0;  // the tracks struck in this block
	int sceneAt = -1;       // the scene the tracks are matched in (-1: at the next sample)
	bool struckIn(int t, int blocks) const {
		for (int i = 1; i <= blocks; i++)
			if (hitRing[t][(allAt[t] - i + kAllBlocks) % kAllBlocks])
				return true;
		return false;
	}
	// (v10) Then the MIX: eight tracks each at its own loudness do not sum to
	// the mix of before (the duck, the sends, sounds that share a band: HARDTECH
	// and DARKPSY came out up to 4 LU over it). Once the tracks are matched, the
	// mix is heard over the same span and the LEVELs drawn all move by the same
	// few dB, over half a second. The hand (a LEVEL, a mute, the scene, FILL,
	// ENERGY, Stop) or another gesture meanwhile: no correction.
	enum MixStage { MS_OFF, MS_WAIT, MS_HEAR, MS_GLIDE };
	static constexpr int kGlideBlocks = 5;
	static constexpr float kMixDb = 6.f;         // at most, up or down
	static constexpr float kCeilingMix = 7.5f;  // volts a track's crest may reach when the mix goes up
	double mixRing[kAllBlocks] = {};
	double mixBlk = 0.0, mixTarget = 0.0, mixHeard = 0.0;
	int mixAt = 0, mixCount = 0, mixBlocks = 0, mixSpan = 20, glideAt = 0;
	MixStage mixStage = MS_OFF;
	uint8_t mixMask = 0;
	uint8_t mixCapped = 0;  // the tracks stopped by their crest or by LEVEL at 100 % (tests, tools)
	static constexpr float kShareDb = 3.f;
	uint64_t context = 0, mixContext = 0;  // what the hand holds (the caller's, every sample)
	float glideFrom[kTracks] = {}, glideTo[kTracks] = {};
	/// The mix was heard long enough to be matched.
	bool mixReady() const { return mixCount >= spanBlocks(); }
	/// (pass 2) What the last match aimed at, for the next GEN SOUND while
	/// nothing was turned since (the params, what the hand holds): a draw that
	/// its crests keep under must not become the level of the one after.
	double aimTarget = 0.0, aimParams = 0.0;
	uint64_t aimContext = 0;
	bool aimOn = false;
	/// (mot5 son) How far under its level the crests held the first GEN (dB): the GEN SOUND after
	/// it, nothing turned since, aims at the level itself. The mix heard then was the target of all
	/// that followed: a first GEN 8 LU short kept the drums 8 LU short for the evening.
	float shortDb = 0.f;
	/// The pattern as the caller's GEN found it and as it leaves it (its hash):
	/// a step of the hand since the last GEN forgets the aim too.
	uint64_t patternBefore = 0, patternAfter = 0, patternAt = 0;
	static double paramSum(const float* param) {
		double k = 0.0;
		for (int i = 0; i < kParams; i++)
			k += static_cast<double>(param[i]) * (1.0 + 1e-3 * i);
		return k;
	}
	/// Another gesture moves the level: the mix is its own.
	void mixStop() {
		mixStage = MS_OFF;
		aimOn = false;
		shortDb = 0.f;
		whole = wholeOn = false;
	}
	/// (lot 25) GEN ALL AFTER GEN ALL. Each track was matched to the one it replaced, its crest held
	/// at 6 to 7.5 V where a GEN from an empty FORET lets the bus take it: from the second GEN on
	/// CLASSIC, FREE, DUB, LATIN and BREAKS stood 3 to 6 LU under their first, TRIBE and INDUS 2.5
	/// over. The eight sounds and the pattern drawn anew, the mix is matched as from an empty FORET:
	/// to the same target while nothing was turned since, else to what was heard since (before
	/// MASTER: it is the hand's). The balance drawn stays: the others stop kKickRoomDb after the kick (its LEVEL ended at 100 % in 90 GENs of 312,
	/// the rest of the kit still rising over it).
	static constexpr float kKickRoomDb = 1.5f;
	levelmatch::Recent recent;  // the mix before MASTER since the last thing turned, while nothing is matched
	double recentSum = 0.0, recentParams = 0.0;
	int recentN = 0;
	uint64_t recentContext = 0;
	bool whole = false;         // the mix being matched is a GEN ALL's
	bool wholeOn = false;       // it landed, and nothing was turned since
	bool wholeKnown = false;
	float wholeDb = 0.f;        // where it aimed before MASTER, against kEmptyTarget and the style's place
	float wholeWant = 1.f;      // the gain it took: where the next one starts
	int kickAt = -1;
	uint64_t wholeContext = 0;
	double wholeParams = 0.0;
	static float masterDb(const float* param) { return 40.f * std::log10(std::max(param[P_MASTER], 0.08f) / 0.8f); }
	/// 100 ms of the mix (its mean K power).
	void heardBlock(double power, const float* param) {
		const double now = paramSum(param);
		if (now != recentParams || !same(context, recentContext)) {
			recentParams = now;
			recentContext = context;
			recentSum = 0.0;
			recentN = recent.at = recent.count = 0;
			return;
		}
		recentSum += power;
		if (++recentN < 4)
			return;
		const double z = 0.25 * recentSum;
		recentSum = 0.0;
		recentN = 0;
		if (!(levelmatch::lufsOf(z) >= levelmatch::Matcher::kSilentLufs))
			return;
		recent.block[recent.at] = static_cast<float>(z);
		recent.at = (recent.at + 1) % levelmatch::Recent::kKeep;
		recent.count = std::min(recent.count + 1, static_cast<int>(levelmatch::Recent::kKeep));
	}
	/// The GEN ALL of `start()`. False: nothing heard to aim at.
	bool startWhole(float* param, int kick) {
		const bool left = same(wholeContext, context) && patternBefore == patternAt;
		const bool aimed = left && (wholeOn || (mixOn && whole));
		const bool heard = recent.count >= 5;  // 2 s of sound
		if (!aimed && !heard && !wholeKnown)
			return false;
		const float db = aimed || !heard ? wholeDb : recent.measured() - kEmptyTarget - emptyOffsetDb;
		const float from = !wholeKnown ? 1.f : std::max(0.5f, std::min(2.f, mixOn && whole ? mix.want : wholeWant));
		patternAt = patternAfter;
		cancel();
		sceneAt = -1;
		mixSpan = spanBlocks();
		for (int t = 0; t < kTracks; t++) {
			pidx[t] = TP_LEVEL;
			base[t] = param[trackParam(t, TP_LEVEL)];
			loud[t] = 0.0;
		}
		wholeBegin(db, kick);
		mix.ceiling = kCeilingEmpty;
		mix.start(kEmptyTarget + emptyOffsetDb + db + masterDb(param), kickHeld(from));
		mix.holdUp = std::min(10, mixSpan / 2);  // a bar heard before it climbs
		for (int t = 0; t < kTracks; t++)
			wrote[t] = param[trackParam(t, TP_LEVEL)] = levelFor(base[t], mix.want);
		mixOn = true;
		on = 0xFF;
		return true;
	}
	void wholeBegin(float db, int kick) {
		whole = wholeKnown = true;
		wholeDb = db;
		wholeContext = context;
		kickAt = kick;
	}
	/// The gain of the eight LEVELs, no further than what the kick can follow.
	float kickHeld(float g) const {
		if (!whole || kickAt < 0 || !(base[kickAt] > 0.3f))
			return g;
		return std::min(g, std::max(1.f, std::pow(10.f, kKickRoomDb / 20.f) / (base[kickAt] * base[kickAt])));
	}
	int spanBlocks() const {
		float sec = barLen > 0.f && sr > 0.f ? 2.f * barLen / sr : 2.f;
		int b = static_cast<int>(std::ceil(sec * 10.f));
		return b < 20 ? 20 : (b > kAllBlocks ? kAllBlocks : b);
	}
	/// The mean K power of track `t` over the last `blocks` blocks, silences in (0: not enough heard).
	double loudAll(int t, int blocks) const {
		if (allCount[t] < blocks)
			return 0.0;
		double sum = 0.0;
		for (int i = 1; i <= blocks; i++)
			sum += allRing[t][(allAt[t] - i + kAllBlocks) % kAllBlocks];
		return sum / blocks;
	}

	void setRate(float rate) {
		if (rate == sr || rate <= 0.f)
			return;
		sr = rate;
		len = static_cast<int>(rate * 0.1f);
		for (int t = 0; t < kTracks; t++)
			match[t].setRate(rate);
		mix.setRate(rate);
	}
	void cancel() {
		waits = false;
		on = 0;
		plainOn = 0;
		mixStop();
		for (PlainMatch& m : plain)
			m = PlainMatch();
		mixOn = false;
		for (levelmatch::Matcher& m : match)
			m.stop();
		mix.stop();
	}
	/// The tracks of `mask` got a drawn sound with these LEVELs (param).
	/// `empty`: the machine was empty (the mix to kEmptyTarget).
	/// `all` (lot 25): the pattern was drawn with the eight sounds, by the laws of now; `kick`: the
	/// kick's track (-1: none).
	void start(uint8_t mask, float* param, bool empty, bool all = false, int kick = -1) {
		all = all && mask == 0xFF;
		if (all && !empty && startWhole(param, kick))
			return;
		// A GEN SOUND over another one still being matched: the mix of before
		// the first one stays the one to find again.
		const bool again = mixStage != MS_OFF && same(mixContext, context);
		// (the sounds drawn are in `param` already: aimOn says nothing was
		// turned up to them, feed() looks at each block)
		const bool aimed = !again && aimOn && same(aimContext, context) && patternBefore == patternAt;
		const float raise = same(aimContext, context) && patternBefore == patternAt ? shortDb : 0.f;
		patternAt = patternAfter;
		cancel();
		sceneAt = -1;
		mixSpan = spanBlocks();
		if (!empty && mask && (again || aimed || mixReady())) {
			if (aimed)
				mixTarget = aimTarget;
			else if (!again) {
				mixTarget = 0.0;
				for (int i = 1; i <= mixSpan; i++)
					mixTarget += mixRing[(mixAt - i + kAllBlocks) % kAllBlocks];
				mixTarget /= mixSpan;
				if (raise > 0.f)
					mixTarget *= std::pow(10.0, 0.1 * raise);
			}
			if (mixTarget > 1e-9) {
				mixStage = MS_WAIT;
				mixMask = mask;
				mixContext = context;
			}
		}
		// (2026-11-18, fix2) A track never heard (a sparse kit of the PERCUSSION
		// block: its ride, a track ENERGY wakes) is matched to the mean of the
		// tracks heard; before it kept the drawn sound's LEVEL (GEN SOUND up to
		// +10 LU on LATIN).
		double heard = heardMedian(0);
		for (int t = 0; t < kTracks; t++) {
			if (!((mask >> t) & 1u))
				continue;
			pidx[t] = TP_LEVEL;
			base[t] = wrote[t] = param[trackParam(t, TP_LEVEL)];
			if (empty)
				continue;
			// (v10) the whole mean of the track over its last two bars, when heard that long
			const int span = spanBlocks();
			const double all = loudAll(t, span);
			if (all > 1e-12 && struckIn(t, span)) {
				PlainMatch& pm = plain[t];
				pm = PlainMatch();
				pm.active = true;
				pm.target = all;
				pm.need = span;
				plainOn = static_cast<uint8_t>(plainOn | (1u << t));
				on = static_cast<uint8_t>(on | (1u << t));
				continue;
			}
			double want = loud[t] > 0.0 ? loud[t] : heard;
			if (want <= 0.0)
				continue;  // nothing heard at all: nothing to match it to
			match[t].ceiling = kCeiling;
			match[t].start(levelmatch::lufsOf(2.0 * want), 1.f);
			on = static_cast<uint8_t>(on | (1u << t));
		}
		if (empty && mask) {
			mix.ceiling = kCeilingEmpty;
			mix.start(kEmptyTarget + emptyOffsetDb, 1.f);  // (corr rythme, C3) the style's place
			mixOn = true;
			on = mask;
			for (int t = 0; t < kTracks; t++)
				if ((mask >> t) & 1u)
					loud[t] = 0.0;  // the track's loudness starts again from its new sound
			if (all)
				wholeBegin(-masterDb(param), kick);
		}
		// (fix2) Otherwise a track keeps the loudness it had: it is not followed
		// while it is matched (feed()), so that GEN after GEN does not climb on
		// a sound heard half matched (+5 to +10 LU after 12 GEN SOUND).
	}
	/// (fix2) The median K power of the tracks heard (not those of `skip`), 0 = none.
	double heardMedian(uint8_t skip) const {
		double v[kTracks];
		int n = 0;
		for (int t = 0; t < kTracks; t++)
			if (loud[t] > 0.0 && !((skip >> t) & 1u)) {
				double x = loud[t];
				int i = n++;
				for (; i > 0 && v[i - 1] > x; i--)
					v[i] = v[i - 1];
				v[i] = x;
			}
		if (!n)
			return 0.0;
		return n % 2 ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
	}
	/// (2026-11-18, fix2) A break just put on track `t` (Breaks.hpp): its
	/// sample's GAIN (TP_C2, a square law as LEVEL, 0 dB at 0.5, +12 dB at the
	/// top) matched to the median of the other tracks heard (kBreakTarget if
	/// none was): a break kept the track's LEVEL and 0 dB, 16 LU under the kit.
	static constexpr float kBreakTarget = -24.f;  // LUFS of a track, about FOREST's loudest
	void startBreak(int t, const float* param) {
		if (t < 0 || t >= kTracks)
			return;
		cancel();
		sceneAt = -1;
		double med = heardMedian(static_cast<uint8_t>(1u << t));
		pidx[t] = TP_C2;
		base[t] = wrote[t] = param[trackParam(t, TP_C2)];
		match[t].ceiling = kCeiling;
		match[t].start(med > 0.0 ? levelmatch::lufsOf(2.0 * med) : kBreakTarget, 1.f);
		on = static_cast<uint8_t>(1u << t);
	}
	/// (corrlis) What still matches when the patch is saved goes on once it is read: at the first
	/// sound (`waits`), whether the clock runs or not then.
	bool waits = false;
	static constexpr uint64_t kRuns = 1ull << 25;  // the clock's bit of `context` (PushForet)
	/// (mot5 son) The clock ran, and is stopped: nothing is learnt nor matched until it runs again.
	/// The silence after Stop went into the means the next GEN SOUND aims at: 0.6 s of it before
	/// each GEN, and twelve of them took the drums from -15 to -22 LUFS.
	bool ran = false;
	static bool same(uint64_t a, uint64_t b) { return ((a ^ b) & ~kRuns) == 0; }
	bool busy() const { return on || mixOn || mixStage != MS_OFF; }
	template <typename A>
	void keep(A& a) {
		int stage = mixStage;
		a(on), a(plainOn), a(mixOn), a(stage), a(mixMask), a(mixContext), a(mixSpan), a(glideAt), a(mixBlocks);
		a(mixTarget), a(mixHeard), a(glideFrom), a(glideTo), a(base), a(wrote), a(pidx), a(loud);
		if (A::reads)
			mixStage = stage < MS_OFF || stage > MS_GLIDE ? MS_OFF : static_cast<MixStage>(stage);
		mix.keep(a);
		for (int t = 0; t < kTracks; t++) {
			match[t].keep(a);
			PlainMatch& m = plain[t];
			a(m.active), a(m.target), a(m.sum), a(m.n), a(m.blocks), a(m.need), a(m.want), a(m.peakIn);
			if (A::reads)
				pidx[t] = pidx[t] == TP_C2 ? TP_C2 : TP_LEVEL;
		}
		if (A::reads) {
			waits = busy();
			sceneAt = -1;
		}
	}
	/// After keep(): the LEVELs where the match left them; false: one moved (the hand's), nothing goes on.
	bool kept(const float* param) {
		const uint8_t of = static_cast<uint8_t>(on | (mixStage != MS_OFF ? mixMask : 0));
		for (int t = 0; t < kTracks; t++)
			if (((of >> t) & 1u) && !core::keptValue(param[trackParam(t, ((on >> t) & 1u) ? pidx[t] : TP_LEVEL)], wrote[t]))
				return false;
		return true;
	}
	static float levelFor(float baseLevel, float gain) {
		float l = baseLevel * std::sqrt(gain);  // LEVEL is a square law
		return l < 0.f ? 0.f : (l > 1.f ? 1.f : l);
	}
	/// (v10) A block of the mix while it is matched. True: a LEVEL changed.
	bool mixBlock(double power, float* param) {
		if (!same(context, mixContext)) {
			mixStop();
			return false;
		}
		for (int t = 0; t < kTracks; t++)
			if (((mixMask >> t) & 1u) && std::fabs(param[trackParam(t, TP_LEVEL)] - wrote[t]) > 1e-4f) {
				mixStop();
				return false;
			}
		if (mixStage == MS_WAIT) {
			if (plainOn)
				return false;
			// A track never heard before (its own Matcher) may stay silent
			// for long: it is not waited for, and the mix leaves it alone.
			mixMask = static_cast<uint8_t>(mixMask & ~on);
			mixStage = mixMask ? MS_HEAR : MS_OFF;
			mixHeard = 0.0;
			mixBlocks = 0;
			return false;  // the block where the last track landed
		}
		if (mixStage == MS_HEAR) {
			mixHeard += power;
			if (++mixBlocks < mixSpan)
				return false;
			const double now = mixHeard / mixBlocks;
			if (!(now > 1e-9) || !std::isfinite(now)) {
				mixStop();
				return false;
			}
			const float top = std::pow(10.f, kMixDb / 20.f);
			float g = static_cast<float>(std::sqrt(mixTarget / now));
			g = g < 1.f / top ? 1.f / top : (g > top ? top : g);
			// How far each track may go up (its crest, LEVEL at 100 %), and what
			// it gives now. (pass 2) When some are stopped there, the others
			// take their share, kShareDb over the rest at most: LATIN and
			// AMBIENT, a kick or a drum at its crest, stayed 4 to 6 LU under.
			float cap[kTracks] = {};
			double have[kTracks] = {}, all = 0.0;
			mixCapped = 0;
			for (int t = 0; t < kTracks; t++) {
				if (!((mixMask >> t) & 1u))
					continue;
				const PlainMatch& pm = plain[t];
				const float crest = pm.peakIn * pm.want;
				cap[t] = crest <= 1e-6f ? top : crest < kCeilingMix ? kCeilingMix / crest : 1.f;
				const float room = wrote[t] > 1e-3f ? 1.f / (wrote[t] * wrote[t]) : top;
				cap[t] = std::max(1.f, std::min(top, std::min(cap[t], room)));
				have[t] = pm.n > 0 ? pm.sum / static_cast<double>(pm.n) * pm.want * pm.want : 0.0;
				all += have[t];
				if (g > cap[t])
					mixCapped = static_cast<uint8_t>(mixCapped | (1u << t));
			}
			float up = g;
			if (g > 1.f && mixCapped && all > 1e-14) {
				const double want = all * g * g;
				float lo = g, hi = g * std::pow(10.f, kShareDb / 20.f);
				for (int i = 0; i < 16; i++) {
					up = 0.5f * (lo + hi);
					double got = 0.0;
					for (int t = 0; t < kTracks; t++)
						got += have[t] * std::min(up, cap[t]) * std::min(up, cap[t]);
					(got < want ? lo : hi) = up;
				}
			}
			for (int t = 0; t < kTracks; t++)
				if ((mixMask >> t) & 1u) {
					glideFrom[t] = wrote[t];
					glideTo[t] = levelFor(wrote[t], up > 1.f ? std::min(up, cap[t]) : up);
				}
			glideAt = 0;
			mixStage = MS_GLIDE;
		}
		glideAt++;
		for (int t = 0; t < kTracks; t++)
			if ((mixMask >> t) & 1u)
				wrote[t] = param[trackParam(t, TP_LEVEL)] =
				    glideAt >= kGlideBlocks ? glideTo[t] : glideFrom[t] + (glideTo[t] - glideFrom[t]) * glideAt / kGlideBlocks;
		if (glideAt >= kGlideBlocks) {
			mixStage = MS_OFF;
			aimOn = true;
			aimTarget = mixTarget;
			aimContext = mixContext;
			aimParams = paramSum(param);
		}
		return true;
	}
	/// One sample: `track` each track's own signal (volts), `kw` the same K-weighted (0.1 of it),
	/// `hit` over 0 where a track is struck, `l`/`r` the mix; `param` the module's (the LEVELs
	/// written here). `shut`: the tracks that cannot be heard now (a mute, a solo, a drop): they
	/// are not listened to, and listened to again once they are back. True: a LEVEL changed.
	bool feed(const float* track, const float* kw, const float* hit, float l, float r, float* param, double mixPower = 0.0, uint8_t shut = 0) {
		bool changed = false;
		if (context & kRuns)
			ran = true;
		else if (ran)
			return false;
		if (waits) {
			if (!(std::fabs(l) + std::fabs(r) > 1e-3f))
				return false;
			waits = false;
			if (((context ^ mixContext) & ~kRuns) == 0)
				mixContext = context;
		}
		mixBlk += mixPower;
		if (on && !mixOn) {  // (relecture) another scene: its LEVELs are its own, what is written stays
			const int scene = static_cast<int>(context & 0xFF);
			if (sceneAt >= 0 && scene != sceneAt) {
				on = plainOn = 0;
				for (PlainMatch& m : plain)
					m.active = false;
				for (levelmatch::Matcher& m : match)
					m.stop();
				mixStop();
			}
			sceneAt = scene;
		}
		// The followers.
		bool blockEnd = false;
		for (int t = 0; t < kTracks; t++) {
			const float k = kw[t];
			sum[t] += static_cast<double>(k) * k;
			if (hit[t] > 0.f)
				struckNow = static_cast<uint8_t>(struckNow | (1u << t));
			if ((plainOn >> t) & 1u) {  // (v10) the new sound, before its trim, silences in
				PlainMatch& pm = plain[t];
				if ((shut >> t) & 1u) {  // (relecture) its silence is the hand's, not the sound's
					pm.sum = 0.0;
					pm.n = 0;
					pm.blocks = 0;
					pm.peakIn = 0.f;
					pm.struck = false;
					continue;
				}
				if (hit[t] > 0.f)
					pm.struck = true;
				float g = pm.want > 1e-6f ? pm.want : 1.f;
				float kk = k / g, pk = std::fabs(track[t]) / g;
				pm.sum += static_cast<double>(kk) * kk;
				pm.n++;
				if (pk > pm.peakIn && std::isfinite(pk))
					pm.peakIn = pk;
			}
		}
		if (++n >= len) {
			blockEnd = true;
			const double mb = mixBlk / n;
			mixBlk = 0.0;
			if (mixStage != MS_OFF)
				changed = mixBlock(mb, param);
			else {
				if (wholeOn && (!same(context, wholeContext) || paramSum(param) != wholeParams))
					wholeOn = false;  // (lot 25)
				if (!on)
					heardBlock(mb, param);
				if ((aimOn || shortDb > 0.f) && (!same(context, aimContext) || paramSum(param) != aimParams)) {
					aimOn = false;
					shortDb = 0.f;
				}
				mixRing[mixAt] = mb;
				mixAt = (mixAt + 1) % kAllBlocks;
				if (mixCount < kAllBlocks)
					mixCount++;
			}
			for (int t = 0; t < kTracks; t++) {
				double b = sum[t] / n;
				sum[t] = 0.0;
				if (((on >> t) & 1u) && !mixOn)
					continue;  // (fix2) being matched: its loudness of before is the target
				// (mot5 son) and until the mix landed: a GEN SOUND every 7 s came in between, learnt
				// levels half corrected, and twelve of them took the drums from -15 to -19 LUFS.
				if (mixStage != MS_OFF && ((mixMask >> t) & 1u))
					continue;
				allRing[t][allAt[t]] = b;  // (v10) every block, silent or not
				hitRing[t][allAt[t]] = (struckNow >> t) & 1u;
				allAt[t] = (allAt[t] + 1) % kAllBlocks;
				if (allCount[t] < kAllBlocks)
					allCount[t]++;
				if (levelmatch::lufsOf(2.0 * b) > -60.f)
					loud[t] = loud[t] <= 0.0 ? b : loud[t] * 0.9 + b * 0.1;
			}
			n = 0;
			struckNow = 0;
		}
		if (!on)
			return changed;
		// A LEVEL the hand moved: that track is left alone.
		for (int t = 0; t < kTracks; t++)
			if (((on >> t) & 1u) && std::fabs(param[trackParam(t, pidx[t])] - wrote[t]) > 1e-4f) {
				on = static_cast<uint8_t>(on & ~(1u << t));
				plainOn = static_cast<uint8_t>(plainOn & ~(1u << t));
				match[t].stop();
				mixStop();
			}
		if (mixOn) {
			// The mix before the trim: the trim heard now taken back out.
			float g = mix.want;
			float in = g > 1e-6f ? 1.f / g : 1.f;
			bool done = mix.feed(l * in, r * in);
			// (2026-11-18, fix2) The mix of an empty FORET is heard 4 s (the
			// Matcher's room), not 2: a kick once a bar, a DUB on its fourth
			// beat, is then in it (-22.2 .. -10.8 LUFS between DUB GENs before).
			if (done && mix.blocks < levelmatch::Matcher::kBlocksMax && mix.seen < 200) {
				mix.active = true;
				done = false;
			}
			float ng = mix.want < kTrimMin ? kTrimMin : (mix.want > kTrimMax ? kTrimMax : mix.want);
			ng = kickHeld(ng);  // (lot 25)
			if (ng != g || done) {
				for (int t = 0; t < kTracks; t++)
					if ((on >> t) & 1u) {
						wrote[t] = param[trackParam(t, TP_LEVEL)] = levelFor(base[t], ng);
						changed = true;
					}
				mix.want = ng;
			}
			if (done || !on) {
				if (whole) {  // (lot 25)
					wholeOn = done;
					wholeParams = paramSum(param);
					wholeContext = context;
					wholeWant = mix.want;
				}
				whole = false;
				mixOn = false;
				on = 0;
				const float reach = mix.measured() + 20.f * std::log10(std::max(mix.want, 1e-6f));
				if (done && mix.blocks >= levelmatch::Matcher::kBlocksDone && mix.target - reach > 1.f) {
					shortDb = std::min(mix.target - reach, 12.f);
					aimContext = context;
					aimParams = paramSum(param);
				}
			}
			return changed;
		}
		for (int t = 0; t < kTracks; t++) {
			if (!((on >> t) & 1u))
				continue;
			if ((plainOn >> t) & 1u) {  // (v10) the whole mean, block by block
				if (!blockEnd || ((shut >> t) & 1u))
					continue;
				PlainMatch& pm = plain[t];
				pm.blocks++;
				if (pm.blocks < pm.need / 2 || pm.n <= 0)
					continue;  // a bar heard before the first estimate
				if (!pm.struck) {  // (relecture) not struck yet: nothing to compare
					if (pm.blocks < pm.need)
						continue;
					pm.active = false;
					plainOn = static_cast<uint8_t>(plainOn & ~(1u << t));
					if (loud[t] > 0.0) {  // its next strike, on its blocks with sound
						match[t].ceiling = kCeiling;
						match[t].start(levelmatch::lufsOf(2.0 * loud[t]), pm.want);
					}
					else
						on = static_cast<uint8_t>(on & ~(1u << t));
					continue;
				}
				double now = pm.sum / static_cast<double>(pm.n);
				float g = pm.want;
				float ng = now > 1e-14 && pm.peakIn > 1e-6f ? static_cast<float>(std::sqrt(pm.target / now)) : g;
				if (pm.peakIn > 1e-6f && ng * pm.peakIn > kCeiling)
					ng = kCeiling / pm.peakIn;
				ng = ng < kTrimMin ? kTrimMin : (ng > kTrimMax ? kTrimMax : ng);
				bool done = pm.blocks >= pm.need;
				if (ng != g || done) {
					wrote[t] = param[trackParam(t, pidx[t])] = levelFor(base[t], ng);
					pm.want = ng;
					changed = true;
				}
				if (done) {
					pm.active = false;
					plainOn = static_cast<uint8_t>(plainOn & ~(1u << t));
					on = static_cast<uint8_t>(on & ~(1u << t));
				}
				continue;
			}
			levelmatch::Matcher& m = match[t];
			float g = m.want;
			float in = g > 1e-6f ? 1.f / g : 1.f;
			bool done = m.feed(track[t] * in, track[t] * in);
			float ng = m.want < kTrimMin ? kTrimMin : (m.want > kTrimMax ? kTrimMax : m.want);
			if (ng != g || done) {
				wrote[t] = param[trackParam(t, pidx[t])] = levelFor(base[t], ng);
				m.want = ng;
				changed = true;
			}
			if (done || !m.active)
				on = static_cast<uint8_t>(on & ~(1u << t));
		}
		return changed;
	}
};

}  // namespace foret
