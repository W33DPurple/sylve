#pragma once
// FORÊT — MUTATE anchored (2026-11-03), on the law of RACINE (machines/racine/
// Mutate.hpp). Pure C++17, nothing allocated.
//
// The pattern as it was before the first MUTATE (or as GEN, a kit, the
// player last wrote it) is the ANCHOR of its scene; each MUTATE is a fresh
// variation of the anchor, never of the one before, as strong as MUTATE
// (PAS 3/3); Delete + New = back to the anchor, bit for bit. A step written,
// GEN, a kit loaded: the next MUTATE takes the pattern as it is then.
//
// What it changes, with what GEN knows (Gen.hpp: the roles, the style's grid):
//   * the KICK (the side chain's track) never; the BACKBONE never goes (the
//     hits of the style's grid written 'x' / 'X', the snare or clap on 2 and
//     4, the open hat of the off-beats);
//   * the changes go into the hats, the percussion and the tuned voices,
//     mostly at the end of the phrase (the first bar, the idea, little; the
//     second half of the last bar most); a new hit lands where the style's
//     grid gives it a chance; the snare gets ghost notes only;
//   * the velocities move with the hits, louder on the beats.
// TYPED (Shift + New + a pad of row 2): ALL (as New), HATS (closed and open
// hats only), PERC (percussion, tuned voices, the low drum), FILL (the last
// beat, two at more than 60 %: a roll toward the next downbeat on the snare,
// the percussion and the hats; the kick stays), ACCENTS (the velocities only:
// the beats up, the sixteenths down).
#include "Gen.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace foret {

enum MutKind : uint8_t { MF_ALL, MF_HATS, MF_PERC, MF_FILL, MF_ACCENTS, kMutKinds };
constexpr const char* kMutKindNames[kMutKinds] = {"MUTATE", "HATS", "PERC", "FILL", "ACCENTS"};

/// A track hashed, field by field (a Lock has padding): its steps and its
/// settings, into `h`.
inline uint64_t trackHash(const Track& tr, uint64_t h = 1469598103934665603ull) {
	auto mix = [&h](uint32_t v) {
		for (int k = 0; k < 4; k++) {
			h ^= (v >> (8 * k)) & 0xFFu;
			h *= 1099511628211ull;
		}
	};
	{
		mix(tr.length | (tr.pulses << 8) | (tr.rotate << 16) | (static_cast<uint32_t>(tr.kind) << 24));
		mix(tr.emode | (tr.legacy << 8) | (tr.accPulses << 16) | (static_cast<uint32_t>(tr.accRotate) << 24));
		mix(tr.eprob | (tr.evel << 8) | (tr.fillPlus << 16));
		if (tr.mode2 || tr.pulses2 || tr.rotate2)  // (corrjeu)
			mix(0x01000000u | tr.mode2 | (tr.pulses2 << 8) | (tr.rotate2 << 16));
		for (const Step& s : tr.steps) {
			mix(s.on | (s.vel << 8) | (static_cast<uint32_t>(static_cast<uint8_t>(s.micro)) << 16) | (static_cast<uint32_t>(s.ratchet) << 24));
			mix(s.prob | (s.cond << 8) | (static_cast<uint32_t>(static_cast<uint8_t>(s.note)) << 16) | (static_cast<uint32_t>(s.nlocks) << 24));
			for (int k = 0; k < s.nlocks && k < kStepLocks; k++) {
				uint32_t bits;
				std::memcpy(&bits, &s.lock[k].value, sizeof(bits));
				mix(s.lock[k].id | (static_cast<uint32_t>(s.lock[k].cond) << 16));  // (lot 1412, condverrou) no condition: as before
				mix(bits);
			}
		}
	}
	return h;
}
/// The material of a pattern hashed: every track. Never 0 (0 = no mark).
inline uint64_t patternHash(const Pattern& p) {
	uint64_t h = 1469598103934665603ull;
	for (const Track& tr : p.track)
		h = trackHash(tr, h);
	return h ? h : 1u;
}

namespace mut {

/// The kind touches a track of that role (the kick never).
inline bool touches(int kind, int role) {
	switch (kind) {
		case MF_HATS: return role == GR_HAT || role == GR_OPEN;
		case MF_PERC: return role == GR_PERC || role == GR_TONE || role == GR_LOW;
		case MF_FILL: return role != GR_KICK && role != GR_OPEN;
		default: return role != GR_KICK;
	}
}
/// The style's grid of a role for a track of `length` (as genTrack chooses it).
inline const char* grid(int style, int role, int length, uint32_t genSeed, int& cycle, int var = 0) {
	using namespace gen;
	cycle = 16;
	style = style < kGenStyles ? style : static_cast<int>(GS_PSY);
	if (style == GS_ORIENT) {
		if (length % 14 == 0) {
			cycle = 14;
			return kAksak7[role];
		}
		if (length % 18 == 0) {
			cycle = 18;
			return kAksak9[role];
		}
		int fam = static_cast<int>(genDice(genSeed, 99, 0, 1) * 3.f) % 3;
		if (role == GR_KICK || role == GR_LOW)
			return kOrientDoum[fam];
		if (role == GR_SNARE)
			return kOrientTek[fam];
	}
	return gridOf(style, var, role);  // (lot2012 foret2) the grid the pattern was drawn on (0: kGrid)
}
/// (lot2012 mesure2) The same over a bar of the rack's meter `m` (genTrack's reading,
/// gen::meterRow) into `buf`; 4/4, ORIENT's 7/8 and 9/8: grid() as before.
inline const char* gridMeter(char* buf, int style, int role, int length, uint32_t genSeed, int& cycle, int var, int m) {
	const char* g = grid(style, role, length, genSeed, cycle, var);
	m = core::meter::clampId(m);
	if (cycle != 16 || m == core::meter::M44)
		return g;
	cycle = barmap::steps(m);
	return gen::meterRow(buf, g, style < kGenStyles ? style : static_cast<int>(GS_PSY), role, m);
}
/// The chance the grid gives a hit there (0..1), 1 for the backbone.
inline float gridChance(char ch) { return ch == 'X' || ch == 'x' ? 1.f : ch >= '1' && ch <= '9' ? static_cast<float>(ch - '0') / 10.f : 0.f; }
/// How much the role moves.
inline float roleRate(int role) {
	switch (role) {
		case GR_HAT: return 0.55f;
		case GR_OPEN: return 0.3f;
		case GR_PERC: return 0.55f;
		case GR_TONE: return 0.35f;
		case GR_LOW: return 0.25f;
		case GR_SNARE: return 0.25f;
		default: return 0.f;
	}
}

}  // namespace mut

/// Track `t` (role `role`) becomes a variation of `anchor`: the kind `kind`,
/// as strong as `amount` (0..1), in the style of `g` (its seed chooses
/// ORIENT's family, as GEN), the dice of `seed`. A track the kind does not
/// touch is the anchor's. A track that changes plays its steps as written
/// (its Euclid off, as an edit by hand does).
inline void mutateTrackAnchored(Track& tr, const Track& anchor, int t, int role, const GenSettings& g, float amount, uint32_t seed, int kind) {
	using namespace mut;
	tr = anchor;
	role = role < 0 || role >= kGenRoles ? static_cast<int>(GR_PERC) : role;
	if (!touches(kind, role))
		return;
	const float a = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
	const int n = tr.length < 1 ? 1 : tr.length;
	int cycle = 16;
	char mbuf[32];
	const char* gr = gridMeter(mbuf, g.style, role, n, g.seed, cycle, gridVarOf(g), g.meter);
	// (lot2012 mesure2) the beats and off-beats of the rack's meter (4/4: i % 4, i % 2 as before)
	const int mid = core::meter::clampId(g.meter);
	const bool mm = cycle != 16 && mid != core::meter::M44 && cycle == barmap::steps(mid) && !(g.style == GS_ORIENT && (n % 14 == 0 || n % 18 == 0));
	auto beatAt = [&](int at) { return mm ? barmap::isBeat(mid, at) : at % 4 == 0; };
	auto offAt = [&](int at) { return mm ? barmap::offAt(mid, at) : at % 2 == 1; };
	auto halfAt = [&](int at) { return mm ? barmap::col44(mid, at) >= 0 && barmap::col44(mid, at) % 2 == 0 : at % 2 == 0; };
	// The phrase: the first bar (the idea) little, the end most.
	const float idea = 0.15f + (a > 0.7f ? (a - 0.7f) * 1.5f : 0.f);
	auto phrase = [&](int i) {
		if (n <= cycle)
			return i < n / 2 ? 0.3f + idea : i >= n - 4 ? 1.f : 0.75f;
		int bar = i / cycle, bars = (n + cycle - 1) / cycle, q = i % cycle;
		if (bar == 0)
			return idea;
		if (bar == bars - 1)
			return q >= cycle / 2 ? 1.f : 0.7f;
		return 0.4f;
	};
	auto backbone = [&](int i) {
		int at = i % cycle;
		char ch = gr[at];
		bool b = ch == 'X' || ch == 'x';
		if (role == GR_SNARE && cycle == 16 && (at == 4 || at == 12))
			b = true;
		return b && anchor.steps[i].on;
	};
	auto dice = [&](int i, int salt) { return genDice(seed, t, i, 600 + salt); };
	bool changed = false;
	int swingMicro = static_cast<int>(g.swing * 8.f + 0.5f);

	if (kind == MF_ALL || kind == MF_HATS || kind == MF_PERC) {
		float rate = roleRate(role);
		for (int i = 0; i < n; i++) {
			Step& s = tr.steps[i];
			int at = i % cycle;
			float c = a * phrase(i) * rate * 1.4f;
			float d = dice(i, 0), dv = dice(i, 1);
			if (s.on) {
				if (backbone(i)) {
					// The backbone stays; its velocity breathes a little.
					if (kind == MF_ALL && s.vel < 120 && d < c * 0.5f) {
						s.vel = static_cast<uint8_t>(gen::clampV(s.vel + static_cast<int>((dv - 0.5f) * 20.f)));
						changed = true;
					}
					continue;
				}
				if (d < c * 0.3f) {
					s.on = 0;  // gone (what it held stays, as a step switched off)
					changed = true;
				}
				else if (d < c * 0.55f) {
					// To an empty neighbour (not before the bar line).
					int to = dv < 0.5f ? i - 1 : i + 1;
					if (to >= 0 && to < n && !tr.steps[to].on && to % cycle != 0) {
						tr.steps[to] = s;
						tr.steps[to].micro = static_cast<int8_t>((mm ? offAt(to % cycle) && !barmap::ternaryAt(mid, to % cycle) : to % 2 == 1) && role != GR_LOW ? swingMicro : 0);
						s = Step();
						changed = true;
						if (to > i)
							i++;
					}
				}
				else if (d < c) {
					s.vel = static_cast<uint8_t>(gen::clampV(s.vel + static_cast<int>((dv - 0.5f) * 40.f)));
					changed = true;
				}
				continue;
			}
			// An empty step: a hit where the grid gives it a chance (the snare: a ghost).
			float p = role == GR_SNARE ? (offAt(at) ? 0.35f : 0.f) : gridChance(gr[at]) + (offAt(at) && (role == GR_HAT || role == GR_PERC) ? 0.15f : 0.f);
			if (d < c * p * 0.8f) {
				Step ns;
				ns.on = 1;
				bool beat = beatAt(at);
				ns.vel = static_cast<uint8_t>(role == GR_SNARE ? 40 : gen::clampV((beat ? 92 : 76) + static_cast<int>((dv - 0.5f) * 14.f)));
				if (offAt(at) && !(mm && barmap::ternaryAt(mid, at)) && role != GR_LOW)
					ns.micro = static_cast<int8_t>(swingMicro);
				// A roll of the hats at the end of the phrase, toward the top.
				if (a > 0.6f && (role == GR_HAT || role == GR_PERC) && phrase(i) >= 1.f && dice(i, 2) < (a - 0.6f))
					ns.ratchet = 2;
				// (v2 styles rythme) The psy and tekno styles of the third page roll as
				// their GEN does (styleRolls: 3, 4, 6, 8 in the step), toward the top.
				const gen::StyleRolls& rl = gen::styleRolls(g.style);
				if (g.style >= GS_TEKNO && ((rl.hats && role == GR_HAT) || (rl.perc && role == GR_PERC)) && dice(i, 6) < rl.chance + 0.4f * a)
					ns.ratchet = rl.r[static_cast<int>(dice(i, 7) * 3.99f)];
				s = ns;
				changed = true;
			}
		}
	}
	else if (kind == MF_FILL) {
		// The last beat (two past 60 %): a roll toward the next downbeat.
		int len = a > 0.6f ? 8 : 4;
		if (len > n)
			len = n;
		for (int k = 0; k < len; k++) {
			int i = n - len + k;
			Step& s = tr.steps[i];
			bool last = k == len - 1;
			bool on = false;
			int vel = 60 + (66 * k) / (len > 1 ? len - 1 : 1);
			int ratchet = 1;
			switch (role) {
				case GR_SNARE:
					on = true;  // the snare roll, rising
					if (last)
						ratchet = a > 0.8f ? 4 : a > 0.4f ? 3 : 2;
					break;
				case GR_HAT:
					on = true;
					ratchet = k >= len - 2 ? 2 : 1;
					vel = 70 + 6 * k;
					break;
				case GR_PERC:
				case GR_TONE:
					on = k % 2 == 1 || dice(i, 3) < a;
					break;
				default:  // the low drum: the last two
					on = k >= len - 2;
					break;
			}
			if (!on)
				continue;
			Step ns;
			ns.on = 1;
			ns.vel = static_cast<uint8_t>(gen::clampV(vel));
			ns.ratchet = static_cast<uint8_t>(ratchet);
			s = ns;
			changed = true;
		}
	}
	else if (kind == MF_ACCENTS) {
		for (int i = 0; i < n; i++) {
			Step& s = tr.steps[i];
			if (!s.on || s.vel >= 124)
				continue;  // an accent of the grid stays one
			if (dice(i, 4) >= a * phrase(i) * 1.2f)
				continue;
			int at = i % cycle;
			float dv = dice(i, 5);
			int v = beatAt(at) ? 100 + static_cast<int>(dv * 27.f) : halfAt(at) ? 82 + static_cast<int>(dv * 26.f) : 45 + static_cast<int>(dv * 35.f);
			if (s.vel == 40)
				v = 40 + static_cast<int>(dv * 20.f);  // a ghost stays soft
			if (v != s.vel) {
				s.vel = static_cast<uint8_t>(gen::clampV(v));
				changed = true;
			}
		}
	}
	if (changed)
		tr.pulses = 0;  // steps as written
	else
		tr = anchor;
}

/// (lot2012 styles3) The hits a variation changed in a track: moved, added or taken,
/// another velocity (8 at least: less is not heard) or another note.
inline int hitsChanged(const Track& tr, const Track& anchor) {
	int added = 0, gone = 0, other = 0;
	const int n = tr.length < 1 ? 1 : tr.length;
	for (int i = 0; i < n; i++) {
		const Step &s = tr.steps[i], &a = anchor.steps[i];
		if (s.on && a.on)
			other += s.vel >= a.vel + 8 || s.vel + 8 <= a.vel || s.note != a.note ? 1 : 0;
		else {
			added += s.on ? 1 : 0;
			gone += a.on ? 1 : 0;
		}
	}
	return (added > gone ? added : gone) + other;
}
/// (lot2012 styles3) MUTATE is heard: at least `least` hits changed in the pattern (three
/// at 30 %: up to 28 % of the presses changed nothing or a velocity by 3). The missing
/// ones, mostly in the second half of the phrase: a hit accented or softened, or one more
/// where the style's grid gives it a chance; the kick never, the backbone only its
/// velocity, and only when nothing else is left. The dice of `seed`.
inline void mutateLeast(Pattern& p, const Pattern& anchor, const int* roles, const GenSettings& g, int least, uint32_t seed, int kind) {
	using namespace mut;
	int have = 0;
	for (int t = 0; t < kTracks; t++)
		if (!g.kept(t))
			have += hitsChanged(p.track[t], anchor.track[t]);
	for (int k = 0; k < 400 && have < least; k++) {
		const int t = static_cast<int>(genDice(seed, 40, k, 700) * kTracks) % kTracks;
		const int role = roles[t] < 0 || roles[t] >= kGenRoles ? static_cast<int>(GR_PERC) : roles[t];
		if (g.kept(t) || !touches(kind, role))
			continue;
		Track& tr = p.track[t];
		const int n = tr.length < 1 ? 1 : tr.length;
		const float where = genDice(seed, 41, k, 701);
		const int i = static_cast<int>((k < 100 ? 0.5f + 0.5f * where : where) * n) % n;
		Step& s = tr.steps[i];
		const Step& a = anchor.track[t].steps[i];
		if (s.on != a.on || (s.on && s.vel != a.vel))
			continue;  // changed already
		int cycle = 16;
		char buf[32];
		const char* gr = gridMeter(buf, g.style, role, n, g.seed, cycle, gridVarOf(g), g.meter);
		const float chance = gridChance(gr[i % cycle]), up = genDice(seed, 42, k, 702), by = genDice(seed, 43, k, 703);
		if (s.on) {
			const bool bone = chance >= 1.f || (role == GR_SNARE && cycle == 16 && (i % cycle == 4 || i % cycle == 12));
			if ((bone && k < 200) || s.vel >= 124)
				continue;
			const int d = bone ? 9 + static_cast<int>(by * 6.f) : 18 + static_cast<int>(by * 16.f);
			const int v = gen::clampV(s.vel + (up < 0.5f && s.vel + d < 120 ? d : -d));
			if (v < s.vel + 8 && v + 8 > s.vel)
				continue;
			s.vel = static_cast<uint8_t>(v);
		} else {
			if (role == GR_SNARE || i % cycle == 0 || by >= chance)
				continue;
			s = Step();
			s.on = 1;
			s.vel = static_cast<uint8_t>(gen::clampV(70 + static_cast<int>(up * 24.f)));
		}
		tr.pulses = 0;  // steps as written
		have = 0;
		for (int u = 0; u < kTracks; u++)
			if (!g.kept(u))
				have += hitsChanged(p.track[u], anchor.track[u]);
	}
}

/// MUTATE of a pattern: the tracks not kept (`g.keep`) become variations of
/// `anchor`'s (the kept ones stay as `p` has them), the kick's never.
/// A press is heard: dice that change nothing are thrown again (the same seed
/// always throws the same ones).
inline void mutatePattern(Pattern& p, const Pattern& anchor, const int* roles, const GenSettings& g, float amount, uint32_t seed, int kind) {
	for (int attempt = 0; attempt < 6; attempt++) {
		uint32_t s = attempt ? seed * 0x9E3779B1u + static_cast<uint32_t>(attempt) * 0x7F4A7C15u : seed;
		bool changed = false;
		for (int t = 0; t < kTracks; t++)
			if (!g.kept(t)) {
				mutateTrackAnchored(p.track[t], anchor.track[t], t, roles[t], g, amount, s, kind);
				changed = changed || trackHash(p.track[t]) != trackHash(anchor.track[t]);
			}
		if (changed || amount <= 0.f)
			break;
	}
	if (amount > 0.f && kind != MF_FILL && kind != MF_ACCENTS)  // (lot2012 styles3)
		mutateLeast(p, anchor, roles, g, std::max(1, static_cast<int>(amount * 10.f + 0.5f)), seed, kind);
}

}  // namespace foret
