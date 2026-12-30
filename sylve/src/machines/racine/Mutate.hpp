#pragma once
// RACINE: MUTATE, anchored and musical (2026-11-03). Pure C++17, no Rack
// header, nothing allocated.
//
// THE LAW (the rule of the house, RACINE first; CHANT, CANOPEE, BRUME and
// FORET follow it): the line as it was before the first MUTATE (or as GEN,
// a patch, the player last wrote it) is the ANCHOR; each MUTATE is a fresh
// variation of the anchor, never of the variation before, at the distance of
// the Mutate control. Delete + New = back to the anchor, bit for bit. A step
// written by hand, GEN, a patch, a paste: the next MUTATE takes the line as
// it is then as its new anchor (Surface: the hash of what MUTATE wrote last;
// the line is no longer that = the player wrote something).
//
// THE MUSIC: MUTATE knows what GEN knows (Generator.hpp), for the style of the
// line (the style GEN drew it in, else guessed from the line):
//   * the PHRASE kept: the first bar (the idea; two for DUB, REESE, TRAP) is
//     touched little at moderate amounts, the changes go mostly into the
//     answer and the end of the phrase (one bar: its second half, the last
//     beat most); the first step of each bar keeps its feet, the beats hold
//     better than the off-beats;
//   * the PITCHES weighed as a bass plays them, around the root of each bar
//     (the bar's first note): the root first, then the fifth, the octave, the
//     third; the note before a root on the bar line comes to it from the
//     fifth or from a step above (the approach);
//   * the RHYTHM taken from the style's figure and from the line's own (a
//     place where the line, bar after bar, has a note, keeps having one);
//     the KICK as GEN: AVOID = no new note on a kick, WITH = the kick's
//     places welcome notes, FREE = the style decides;
//   * ACCENTS on the style's strong places, never on a kick unless WITH, as
//     many as the line had; SLIDES where the pitch moves; only on the steps
//     that changed (and the note before them), never flipped at random.
// TYPED MUTATIONS (Shift + New + a pad of row 2): NOTES, RHYTHM, ACC/SLIDE,
// FILL (the last bar only: a fill toward the next downbeat, in the style),
// OCTAVES. Each is a variation of the anchor too.
#include "Generator.hpp"

#include <algorithm>
#include <type_traits>

#include <cstddef>

namespace racine {

enum MutKind : int { MK_ALL, MK_NOTES, MK_RHYTHM, MK_ACCENTS, MK_FILL, MK_OCTAVES, MK_COUNT };
constexpr const char* kMutKindNames[MK_COUNT] = {"MUTATE", "NOTES", "RHYTHM", "ACC/SLIDE", "FILL", "OCTAVES"};
/// Shift + New + the pads of row 2, left to right; the others do nothing.
/// (2026-11-13, ultime: the rule of every machine) ALL on pad 1, then NOTES,
/// RHYTHM, ACC/SLIDE, FILL, OCTAVES (before: NOTES on pad 1, no ALL).
constexpr int kMutPads = 6;
constexpr int kMutPadKind[kMutPads] = {MK_ALL, MK_NOTES, MK_RHYTHM, MK_ACCENTS, MK_FILL, MK_OCTAVES};

static_assert(sizeof(Step) == 34 + 3 * kLocks && std::is_trivially_copyable<Step>::value, "a step is plain bytes, no padding: lineHash() reads them");  // (corr rythme, C16) 30 + semi; (lot 1412, condverrou) + lockCond
// (lot 0812D, verrous) GLIDE and ROLL after the 28 bytes of before: hashed only when set,
// so that a line of before keeps its hash (its mark of MUTATE).
static_assert(offsetof(Step, glide) == 36 && offsetof(Step, roll) == 37, "the bytes of before first");

/// The material of a line, hashed: its length and its steps (DUO and the
/// chain are not material). Never 0 (0 = no mark).
inline uint64_t lineHash(const Pattern& p) {
	uint64_t h = 1469598103934665603ull;
	auto mix = [&h](uint8_t b) {
		h ^= b;
		h *= 1099511628211ull;
	};
	mix(p.length);
	for (int k = 0; k < kSteps; k++) {
		const Step& st = p.step[k];
		if (k >= kSavedSteps && blankStep(st))
			continue;  // (lot 1212, longueurs) the steps past 64, only when written: a line of before hashes as before
		const uint8_t* b = reinterpret_cast<const uint8_t*>(&st);
		for (size_t i = 0; i < offsetof(Step, lock); i++)
			mix(b[i]);
		for (const Lock& l : st.lock) {
			mix(static_cast<uint8_t>(l.param));
			mix(static_cast<uint8_t>(l.value));
			if (l.value > 255) mix(static_cast<uint8_t>(l.value >> 8));
		}
		mix(static_cast<uint8_t>(st.env));
		if (st.glide || st.roll) {  // (lot 0812D)
			mix(st.glide);
			mix(st.roll);
		}
		if (st.semi)  // (corr rythme, C16) hashed only when set: a line of before keeps its hash
			mix(static_cast<uint8_t>(st.semi));
		for (int l = 0; l < kLocks; l++)  // (lot 1412, condverrou) the conditions of the locks in use, only when set
			if (st.lock[l].param != -1 && st.lockCond[l])
				mix(static_cast<uint8_t>(0x80 | l)), mix(st.lockCond[l]);
		for (int l = 0; l < kLocks; l++)  // (lot1512 ondebasse) ONDE's locks: which setting, only then
			if (st.lock[l].param == kLockOnde)
				mix(static_cast<uint8_t>(0x20 | l)), mix(st.lockOnde[l]);
			else if (st.lock[l].param == kLockBend)  // (lot2012 bend) the bend's settings, only then
				mix(static_cast<uint8_t>(0x10 | l)), mix(st.lockOnde[l]);
		if (st.hasChord())  // (lot1512 ondebasse) the chord, only when set
			for (int k = 0; k < 3; k++)
				mix(static_cast<uint8_t>(0x40 | k)), mix(static_cast<uint8_t>(st.chord[k]));
	}
	return h ? h : 1u;
}

/// The style a line sounds like, when GEN did not draw it: by its notes (how
/// many, how long, where), its slides and octaves, its ratchets and ghosts.
inline int guessStyle(const Pattern& p) {
	const int L = clampi(p.length, 1, kSteps);
	int notes = 0, ties = 0, onBeat = 0, offEighth = 0, slides = 0, octaves = 0, ratchets = 0, ghosts = 0;
	for (int i = 0; i < L; i++) {
		const Step& s = p.step[i];
		if (s.kind == ST_TIE)
			ties++;
		if (s.kind != ST_NOTE)
			continue;
		notes++;
		onBeat += i % 4 == 0;
		offEighth += i % 4 == 2;
		slides += s.slide != 0;
		octaves += s.octave != 0;
		ratchets += s.ratchet > 1;
		ghosts += s.vel < 60;
	}
	if (notes == 0)
		return GS_ROLLING;
	float perBar = static_cast<float>(notes) * 16.f / static_cast<float>(L);
	if (ratchets >= 2)
		return GS_TRAP;
	if (perBar <= 3.5f && ties >= notes)
		return ties >= 4 * notes ? GS_REESE : GS_DUB;
	if (offEighth * 10 >= notes * 6)
		return GS_OFFBEAT;
	if (ghosts >= 2)
		return GS_FUNK;
	if ((slides + octaves) * 4 >= notes)
		return GS_ACID;
	if (perBar >= 7.f && onBeat * 5 <= notes)
		return GS_ROLLING;
	return GS_TECHNO;
}

namespace mut {

/// How likely a note starts at a place, by the style's first figure (GEN's,
/// Generator.hpp step 1, its first variant): the reference MUTATE moves to.
inline float styleWeight(int style, int i, int sinceKick) {
	static const float kAcid[16] = {0.9f, 0.5f, 0.7f, 0.6f, 0.8f, 0.5f, 0.7f, 0.6f, 0.9f, 0.5f, 0.7f, 0.6f, 0.8f, 0.6f, 0.7f, 0.7f};
	static const float kDub[16] = {1.f, 0.06f, 0.06f, 0.06f, 0.06f, 0.06f, 0.35f, 0.06f, 0.06f, 0.06f, 0.5f, 0.06f, 0.06f, 0.06f, 0.06f, 0.06f};
	static const float kFunk[16] = {1.f, 0.2f, 0.5f, 0.7f, 0.2f, 0.6f, 0.3f, 0.6f, 0.8f, 0.2f, 0.6f, 0.5f, 0.2f, 0.7f, 0.4f, 0.6f};
	static const float kTrap[16] = {1.f, 0.05f, 0.1f, 0.4f, 0.05f, 0.1f, 0.5f, 0.1f, 0.1f, 0.05f, 0.6f, 0.3f, 0.1f, 0.05f, 0.4f, 0.1f};
	static const float kOff[4] = {0.05f, 0.15f, 1.f, 0.3f};
	static const float kTechno[4] = {0.9f, 0.3f, 0.75f, 0.4f};
	int q = i % 16, b = i % 4;
	switch (style) {
		case GS_ROLLING: return sinceKick == 0 ? 0.f : 0.9f;
		case GS_MENTAL:  // (lot 0812D mental) the acid of the free party: ACID's figure
		case GS_ACIDCORE:
		case GS_ACID: return kAcid[q];
		case GS_OFFBEAT: return kOff[b];
		case GS_DUB: return kDub[q];
		case GS_FUNK: return kFunk[q];
		case GS_TECHNO: return kTechno[b];
		case GS_REESE: return q == 0 ? 1.f : q == 8 ? 0.5f : 0.04f;
		// (2026-11-16) FREE has no figure of a genre: the line's own decides.
		case GS_FREE: return 0.5f;
		case GS_GALLOP: return genfig::kGallop[0][b];
		case GS_RUMBLE: return genfig::kRumble[0][b];
		case GS_ELECTRO: return genfig::kElectro[0][q];
		case GS_WALKING: return genfig::kWalking[b];
		case GS_DISCO: return genfig::kDisco[0][b];
		case GS_DNB: return genfig::kDnb[0][q];
		case GS_GARAGE: return genfig::kGarage[0][q];
		case GS_PSYFULL:
		case GS_DARKPSY: return sinceKick == 0 ? 0.f : 0.95f;
		case GS_MINIMAL: return genfig::kMinimal[0][q];
		case GS_DUBSTEP: return genfig::kDubstep[0][q];
		case GS_REGGAE: return genfig::kReggae[0][q];
		case GS_SYNTH: return genfig::kSynth[0][b];
		case GS_HOUSE: return genfig::kHouse[0][q];
		case GS_BREAKS: return genfig::kBreaks[0][q];
		RACINE_GENSTYLES8_CASES return style4(style).fig[0][q];  // (corr rythme, C16) their own first figure
		RACINE_GENSTYLES9_CASES return style4(style).fig[0][q];  // (lot 2012 sbasses) theirs too
		default: return kTrap[q];
	}
}
/// The style holds its notes (a note, then ties): its rhythm moves the attacks.
constexpr bool longNotes(int style) { return style == GS_DUB || style == GS_REESE || style == GS_TRAP || style == GS_DNB || style == GS_DUBSTEP; }
/// How readily the style jumps an octave (GEN: ACID anywhere, FUNK and OFFBEAT on the off-beat).
inline float octaveRate(int style, int i) {
	int b = i % 4;
	switch (style) {
		case GS_MENTAL:  // (lot 0812D mental)
		case GS_ACIDCORE:
		case GS_ACID: return 1.5f;
		case GS_FUNK:
		case GS_OFFBEAT: return b == 2 ? 1.2f : 0.5f;
		case GS_TRAP: return 1.f;
		case GS_ROLLING: return 0.5f;
		case GS_REESE: return 0.3f;
		case GS_DISCO: return b >= 2 ? 1.5f : 0.2f;
		case GS_GARAGE:
		case GS_FREE: return 0.9f;
		default: return 0.4f;
	}
}
/// The root kept, by style: how often a note changed lands on the bar's root.
inline float rootBias(int style, int q) {
	switch (style) {
		case GS_ROLLING: return q >= 12 ? 0.5f : 0.8f;
		case GS_MENTAL:  // (lot 0812D mental)
		case GS_ACID: return 0.35f;
		case GS_ACIDCORE: return 0.65f;
		case GS_OFFBEAT: return 0.6f;
		case GS_DUB: return 0.5f;
		case GS_FUNK: return 0.4f;
		case GS_TECHNO: return q >= 12 ? 0.5f : 0.75f;
		case GS_REESE: return 0.4f;
		case GS_GALLOP:
		case GS_RUMBLE:
		case GS_PSYFULL:
		case GS_DARKPSY:
		case GS_SYNTH:
		case GS_MINIMAL:
		case GS_DISCO: return q >= 12 ? 0.6f : 0.9f;
		default: return 0.5f;
	}
}
/// GEN's accent weight of a place in the style (Generator.hpp step 2).
inline float accentWeight(int style, int i, int sinceKick) {
	int b = i % 4;
	switch (style) {
		case GS_ROLLING: return sinceKick == 2 ? 0.9f : b == 1 ? 0.6f : 0.3f;
		case GS_MENTAL:  // (lot 0812D mental)
		case GS_ACIDCORE:
		case GS_ACID: return b == 0 ? 0.9f : 0.6f;
		case GS_OFFBEAT: return b == 2 ? 1.f : 0.3f;
		case GS_DUB: return 0.3f;
		case GS_FUNK: return b == 0 ? 1.f : 0.5f;
		case GS_TECHNO: return b == 0 ? 0.6f : 0.3f;
		case GS_REESE: return 0.2f;
		default: return b == 0 ? 0.8f : 0.5f;
	}
}
/// GEN's slide weight of the style.
inline float slideWeight(int style) {
	static const float kSlide[GS_COUNT] = {0.2f, 1.f, 0.3f, 0.2f, 0.4f, 0.1f, 0.6f, 1.f, 0.5f, 0.15f, 0.1f, 0.3f, 0.25f, 0.15f, 0.6f, 0.35f,
	                                     0.15f, 0.1f, 0.3f, 0.7f, 0.25f, 0.1f, 0.3f, 0.4f,
	                                     0.9f, 0.35f, 0.3f, 0.1f, 0.3f, 0.2f, 0.4f, 0.3f,  // (SONS4, = genfig4 slideW)
	                                     0.05f, 0.9f, 0.5f, 0.1f, 0.2f, 0.4f, 0.35f, 0.05f,  // (reana3, = genfig5 slideW)
	                                     0.1f, 0.15f, 0.05f, 0.05f, 0.85f, 0.05f, 0.1f, 0.5f,  // (v2 styles rythme, = genfig6 slideW)
	                                     1.f, 0.8f,  // (lot 0812D mental, = genfig7 slideW)
	                                     0.15f, 0.2f, 0.1f,  // (corr rythme, C16, = genfig8 slideW)
	                                     0.05f, 0.1f};  // (corr 2212) CLASSIC LATIN, = genfig9 slideW
	return kSlide[clampi(style, 0, GS_COUNT - 1)];
}
/// GEN's weight of a tone `d` degrees above the bar's root (the fifth, the octave, the third first).
inline float toneWeight(int d) {
	static const float kTone[8] = {0.3f, 0.45f, 1.1f, 0.5f, 1.6f, 0.6f, 0.5f, 1.3f};
	return d >= 8 ? 0.35f : kTone[d < 0 ? 0 : d];
}

}  // namespace mut

/// MUTATE (2026-11-03): `out` becomes a variation of `anchor` (its steps and
/// length; DUO and the chain of `out` stay), as strong as `amount` (0..1),
/// of the kind `kind` (MutKind), in the style and around the kick of `g` (KICK
/// as GEN: AUTO = the style's), with the dice of `seed`: the same anchor,
/// settings and seed give the same line. `kickBits` / `kickLength`: FORET's
/// kick (kKickFourBits, 16 without it). `partner` (DUO, B's line): A's line,
/// fewer new notes where it has one. Amount 0: the anchor (FILL: a short fill).
namespace mut {
inline void mutateOnce(Pattern& out, const Pattern& anchor, const GenSettings& gIn, uint32_t seed, float amount, int kind,
                       uint64_t kickBits, int kickLength, const Pattern* partner) {
	GenSettings g = gIn;
	g.clampAll();
	Pattern p = anchor;
	p.metaFrom(out);
	const int L = clampi(p.length, 1, kSteps);
	const int style = g.style;
	const int kickMode = genKickMode(g);
	const float a = clampf(amount, 0.f, 1.f);
	kind = clampi(kind, 0, MK_COUNT - 1);
	auto u = [&](int i, int use) {
		uint32_t h = hash32(seed * 2246822519u ^ hash32(static_cast<uint32_t>(i + 1) * 1597u + static_cast<uint32_t>(use) * 6971u + 0x51u));
		return static_cast<float>(h % 10000u) / 10000.f;
	};
	auto kick = [&](int i) { return genKickAt(kickBits, kickLength, i); };
	auto sinceKick = [&](int i) {
		for (int d = 0; d < 16; d++)
			if (i - d >= 0 && kick(i - d))
				return d;
		return 16;
	};
	auto partnerAt = [&](int i) { return partner && partner->step[i % clampi(partner->length, 1, kSteps)].kind == ST_NOTE; };
	if (a <= 0.f && kind != MK_FILL) {
		out = p;
		return;
	}

	// The phrase: where the changes go. The idea (the first bar, two for the
	// styles GEN draws in two) little, the answer and the end most; the idea
	// opens up past 70 %.
	const int cell = longNotes(style) && L >= 32 ? 32 : 16;
	const float idea = 0.12f + (a > 0.7f ? (a - 0.7f) * 1.6f : 0.f);
	auto phrase = [&](int i) {
		if (L <= cell) {
			// One cell: its first half is the idea, the last beat the end.
			int half = L / 2, lastBeat = L - (L >= 8 ? 4 : 1);
			return i < half ? 0.3f + idea : i >= lastBeat ? 1.f : 0.75f;
		}
		int c = i / cell, cells = (L + cell - 1) / cell;
		bool last = c == cells - 1;
		int q = i % cell;
		if (c == 0)
			return idea;
		if (last)
			return q >= cell / 2 ? 1.f : 0.7f;
		return 0.4f;
	};
	// The feet: the bar line holds, the beats hold better than the off-beats.
	auto feet = [&](int i) { return i % 16 == 0 ? 0.15f : i % 4 == 0 ? 0.45f : 1.f; };
	auto chance = [&](int i) { return clampf(1.25f * a * phrase(i), 0.f, 1.f); };

	// What the line is made of: the root of each bar (its first note), the
	// range it uses, its own figure (how many of its bars have a note on each
	// sixteenth), its accents and slides.
	int barRootOf[kSteps / 16 + 1] = {};
	for (int bar = 0; bar * 16 < L; bar++) {
		barRootOf[bar] = 0;
		for (int i = bar * 16; i < L && i < bar * 16 + 16; i++)
			if (anchor.step[i].kind == ST_NOTE) {
				barRootOf[bar] = anchor.step[i].degree;
				break;
			}
	}
	auto barRoot = [&](int i) { return barRootOf[clampi(i / 16, 0, kSteps / 16)]; };
	int maxDegree = 0, notes = 0, accents = 0, slides = 0;
	float figure[16] = {};
	int bars = (L + 15) / 16;
	for (int i = 0; i < L; i++) {
		const Step& s = anchor.step[i];
		if (s.kind != ST_NOTE)
			continue;
		notes++;
		accents += s.accent != 0;
		slides += s.slide != 0;
		maxDegree = std::max(maxDegree, static_cast<int>(s.degree));
		figure[i % 16] += 1.f / static_cast<float>(bars);
	}
	const int R = clampi(std::max(static_cast<int>(g.range), maxDegree), 0, kGenRangeMax + 7);
	const float accentRatio = notes ? static_cast<float>(accents) / static_cast<float>(notes) : g.accents / 100.f;
	const float slideRatio = notes ? static_cast<float>(slides) / static_cast<float>(notes) : g.slides / 100.f;
	const float aEff = clampf(accentRatio * 1.5f + 0.25f * g.accents / 100.f, 0.08f, 1.f);
	const float sEff = clampf(slideRatio * 1.6f + 0.25f * g.slides / 100.f, 0.05f, 1.f);
	// A degree as a bass plays it above the bar's root (GEN's weights), never past R.
	auto pickDegree = [&](int i, int use, float bias) {
		int r0 = barRoot(i);
		if (R <= r0 || u(i, use) < bias)
			return r0;
		float total = 0.f;
		for (int d = 1; r0 + d <= R; d++)
			total += toneWeight(d);
		float pick = u(i, use + 1) * total;
		for (int d = 1; r0 + d <= R; d++) {
			pick -= toneWeight(d);
			if (pick <= 0.f)
				return r0 + d;
		}
		return r0;
	};
	bool changed[kSteps] = {};
	auto plainNote = [&](Step& s, int degree) {
		Step n;
		n.kind = ST_NOTE;
		n.degree = static_cast<int8_t>(degree);
		s = n;
	};

	// 1. RHYTHM: toward the style's figure and the line's own.
	if (kind == MK_ALL || kind == MK_RHYTHM) {
		float k = kind == MK_RHYTHM ? 0.9f : 0.45f;
		for (int i = 1; i < L; i++) {
			if (i % 16 == 0)
				continue;  // the bar line keeps its feet
			Step& s = p.step[i];
			float w = 0.5f * styleWeight(style, i, sinceKick(i)) + 0.5f * figure[i % 16];
			if (kickMode == GK_WITH && kick(i))
				w = std::max(w, 0.9f);
			if (partnerAt(i))
				w *= 0.35f;
			float c = chance(i) * k * feet(i);
			bool kickBlocks = kickMode == GK_AVOID && kick(i);
			if (longNotes(style)) {
				// The attacks move: a tie becomes a new note, a note joins the one before.
				if (s.kind == ST_TIE && !kickBlocks && u(i, 1) < c * w) {
					plainNote(s, pickDegree(i, 2, rootBias(style, i % 16)));
					changed[i] = true;
				}
				else if (s.kind == ST_NOTE && p.step[i - 1].kind != ST_REST && u(i, 1) < c * (1.f - w)) {
					s.kind = ST_TIE;
					changed[i] = true;
				}
				else if (s.kind == ST_REST && !kickBlocks && u(i, 1) < c * w * 0.5f) {
					plainNote(s, pickDegree(i, 2, rootBias(style, i % 16)));
					changed[i] = true;
				}
				continue;
			}
			if (s.kind == ST_REST && !kickBlocks && u(i, 1) < c * w) {
				// A new note: the root mostly, as the style weighs it.
				plainNote(s, pickDegree(i, 2, rootBias(style, i % 16)));
				changed[i] = true;
			}
			else if (s.kind == ST_NOTE && u(i, 1) < c * (1.f - w) * 0.8f) {
				bool firstKick = kickMode == GK_WITH && kick(i);
				if (!firstKick) {
					s.kind = ST_REST;
					s.accent = s.slide = 0;
					changed[i] = true;
				}
			}
		}
		// (2026-11-16) THE NOTES MOVE: a short note slips to the empty sixteenth
		// before or after it (a push, a drag: the syncopation changes, the line
		// keeps its notes and its weight). Never off a bar line; a beat lets go
		// less easily; never onto a kick the line avoids, never under A's note.
		if (!longNotes(style)) {
			float km = kind == MK_RHYTHM ? 0.45f : 0.22f;
			for (int i = 1; i < L; i++) {
				Step& s = p.step[i];
				if (i % 16 == 0 || s.kind != ST_NOTE || changed[i])
					continue;
				if (i + 1 < L && p.step[i + 1].kind == ST_TIE)
					continue;  // a held note stays where it starts
				if (u(i, 30) >= chance(i) * km * feet(i))
					continue;
				int to = u(i, 31) < 0.5f ? i - 1 : i + 1;
				if (to < 1 || to >= L || to % 16 == 0 || p.step[to].kind != ST_REST || changed[to])
					continue;
				if ((kickMode == GK_AVOID && kick(to)) || partnerAt(to))
					continue;
				p.step[to] = s;
				s = Step();
				changed[i] = changed[to] = true;
			}
		}
		// A tie with nothing to hold any more is a rest.
		for (int i = 1; i < L; i++)
			if (p.step[i].kind == ST_TIE && p.step[i - 1].kind == ST_REST && changed[i - 1]) {
				p.step[i].kind = ST_REST;
				changed[i] = true;
			}
	}

	// 2. NOTES: the pitches of the notes kept, re-weighed.
	if (kind == MK_ALL || kind == MK_NOTES) {
		float k = kind == MK_NOTES ? 0.9f : 0.6f;
		for (int i = 0; i < L; i++) {
			Step& s = p.step[i];
			if (s.kind != ST_NOTE || changed[i])
				continue;
			if (u(i, 3) >= chance(i) * k * feet(i))
				continue;
			int was = s.degree;
			int d = pickDegree(i, 4, rootBias(style, i % 16));
			if (d == was)
				d = pickDegree(i, 6, rootBias(style, i % 16) * 0.5f);
			// The approach: before a note on the bar line, from its fifth or a step above.
			int j = (i + 1) % L;
			if (j % 16 == 0 && i != j && p.step[j].kind == ST_NOTE && u(i, 8) < 0.55f) {
				int target = p.step[j].degree;
				int from = u(i, 9) < 0.6f && target + 4 <= R ? target + 4 : target + 1;
				if (from <= R)
					d = from;
			}
			if (d != was) {
				s.degree = static_cast<int8_t>(d);
				changed[i] = true;
			}
		}
	}

	// 3. OCTAVES: the jumps where the style puts them.
	if (kind == MK_ALL || kind == MK_OCTAVES) {
		float k = kind == MK_OCTAVES ? 0.6f : 0.12f;
		for (int i = 0; i < L; i++) {
			Step& s = p.step[i];
			if (s.kind != ST_NOTE)
				continue;
			float f = i % 16 == 0 ? (kind == MK_OCTAVES ? 0.3f : 0.f) : 1.f;
			if (u(i, 10) >= chance(i) * k * octaveRate(style, i) * f)
				continue;
			if (s.octave != 0)
				s.octave = 0;
			else
				s.octave = static_cast<int8_t>(s.degree >= 7 ? -1 : 1);  // (an2212) never under the root (A0, 27 Hz), as GEN
			changed[i] = true;
		}
	}

	// 4. FILL: the last bar only, toward the next downbeat, in the style.
	if (kind == MK_FILL) {
		float f = std::max(a, 0.25f);
		int n = f < 0.4f ? 4 : f < 0.75f ? 6 : 8;
		int barStart = ((L - 1) / 16) * 16;
		int start = std::max(L - n, std::max(barStart, 1));
		const Step& down = p.step[0];
		int target = down.kind == ST_NOTE ? down.degree : barRoot(L - 1);
		int top = std::max(R, target + 2);
		// The fifth of the downbeat's note, under it when it would leave the range.
		const int fifth = target + 4 <= top ? target + 4 : std::max(target - 3, 0);
		bool up = u(-1, 12) < 0.6f;
		for (int i = start; i < L; i++) {
			Step& s = p.step[i];
			int k = i - start, left = L - 1 - i;
			if (kickMode == GK_AVOID && kick(i)) {
				Step r;
				s = r;
				changed[i] = true;
				continue;
			}
			switch (style) {
				case GS_DUB:
				case GS_DNB:
				case GS_DUBSTEP:
				case GS_REESE: {
					// Two long notes: the fifth, then a step above the root, sliding in.
					int half = start + (L - start) / 2;
					if (i == start || i == half) {
						plainNote(s, i == start ? fifth : target + 1);
						s.slide = style == GS_REESE || i == half;
					}
					else {
						Step t;
						t.kind = ST_TIE;
						s = t;
					}
					break;
				}
				case GS_TRAP:
					plainNote(s, left < 2 || k % 2 == 0 ? target : fifth);
					if (left < 2)
						s.ratchet = static_cast<uint8_t>(left == 0 ? 3 : 2);
					s.slide = left == 0;
					break;
				case GS_ROLLING:
				case GS_PSYFULL:
				case GS_DARKPSY:
				case GS_SYNTH:
				case GS_GALLOP:
				case GS_RUMBLE:
				case GS_TECHNO:
					// The root rolling, the last two up an octave, louder to the end.
					plainNote(s, target);
					if (left < 2)
						s.octave = 1;
					s.accent = left < 2 || (k % 2 == 1 && f > 0.6f);
					if (left == 0 && f > 0.7f)
						s.ratchet = 2;
					break;
				case GS_FUNK:
				case GS_HOUSE:
				case GS_BREAKS:
				case GS_REGGAE:
				case GS_DISCO:
				case GS_GARAGE:
				case GS_ELECTRO:
				case GS_OFFBEAT:
					// Octave pops on the off-beats, the approach at the end.
					plainNote(s, left == 0 ? fifth : target);
					s.octave = static_cast<int8_t>(k % 2 == 1 && left > 0 ? 1 : 0);
					s.accent = k % 2 == 1;
					if (style == GS_FUNK && k % 2 == 0 && left > 0)
						s.vel = 40;
					break;
				default: {  // ACID: a run, sliding, accented every other step
					int d = up ? target + k : target + (L - start) - k;
					while (d > top)
						d -= 7;
					plainNote(s, std::max(d, 0));
					s.slide = left > 0 && k % 2 == 0;
					s.accent = k % 2 == 1 || left == 0;
					if (left == 0)
						s.octave = 1;
					break;
				}
			}
			changed[i] = true;
		}
		for (int i = start; i < L; i++)
			if (p.step[i].kind == ST_TIE && p.step[i - 1].kind == ST_REST)
				p.step[i].kind = ST_REST;
	}

	// 5. ACCENTS and SLIDES: on the steps that changed and the note before them
	// (ALL, RHYTHM; NOTES and OCTAVES: the slides only), on any note by the
	// dice (ACC/SLIDE); the strong places of the style, never on a kick unless
	// WITH; a slide where the pitch moves.
	if (kind != MK_FILL) {
		bool redraw[kSteps] = {};
		for (int i = 0; i < L; i++) {
			if (kind == MK_ACCENTS)
				redraw[i] = u(i, 13) < clampf(chance(i) * 1.2f, 0.f, 1.f);
			else if (changed[i]) {
				redraw[i] = true;
				redraw[(i + L - 1) % L] = true;
			}
		}
		for (int i = 0; i < L; i++) {
			Step& s = p.step[i];
			if (!redraw[i] || s.kind != ST_NOTE)
				continue;
			float aw = accentWeight(style, i, sinceKick(i));
			if (kick(i) && kickMode != GK_WITH)
				aw *= 0.3f;
			uint8_t acc = u(i, 14) < aEff * aw ? 1 : 0;
			const Step& nx = p.step[(i + 1) % L];
			bool moves = nx.kind == ST_NOTE && (nx.degree != s.degree || nx.octave != s.octave);
			float k = moves ? 1.3f : nx.kind == ST_TIE ? 0.8f : 0.5f;
			uint8_t sl = nx.kind != ST_REST && u(i, 15) < sEff * slideWeight(style) * k ? 1 : 0;
			if (kind == MK_ACCENTS || kind == MK_ALL || kind == MK_RHYTHM)
				s.accent = acc;
			s.slide = sl;
		}
	}
	// A slide needs a note after it.
	for (int i = 0; i < L; i++)
		if (p.step[i].slide && p.step[(i + 1) % L].kind == ST_REST && (changed[i] || changed[(i + 1) % L]))
			p.step[i].slide = 0;
	// Never an empty line: the anchor's first note comes back.
	bool any = false;
	for (int i = 0; i < L; i++)
		any = any || p.step[i].kind == ST_NOTE;
	for (int i = 0; i < L && !any; i++)
		if (anchor.step[i].kind == ST_NOTE) {
			p.step[i] = anchor.step[i];
			any = true;
		}
	out = p;
}
}  // namespace mut

inline void mutateLine(Pattern& out, const Pattern& anchor, const GenSettings& g, uint32_t seed, float amount, int kind,
                       uint64_t kickBits = kKickFourBits, int kickLength = 16, const Pattern* partner = nullptr) {
	// A press is heard: dice that change nothing are thrown again (the same
	// seed always throws the same ones), then, as a last resort, a note of
	// the end of the phrase moves (its pitch; ACC/SLIDE: its accent).
	Pattern p = out;
	for (int attempt = 0; attempt < 6; attempt++) {
		mut::mutateOnce(p, anchor, g, attempt ? hash32(seed + 0x2545F491u * static_cast<uint32_t>(attempt)) : seed, amount, kind, kickBits, kickLength,
		                partner);
		if (amount <= 0.f || std::memcmp(p.step, anchor.step, sizeof(p.step)) != 0) {
			out = p;
			return;
		}
	}
	const int L = clampi(p.length, 1, kSteps);
	for (int i = L - 1; i > 0; i--) {
		Step& s = p.step[i];
		if (s.kind != ST_NOTE || i % 16 == 0)
			continue;
		if (kind == MK_ACCENTS)
			s.accent = !s.accent;
		else if (kind == MK_OCTAVES)
			s.octave = static_cast<int8_t>(s.octave ? 0 : 1);
		else
			s.degree = static_cast<int8_t>(s.degree + (s.degree + 4 <= std::max(static_cast<int>(g.range), 4) ? 4 : -1));
		break;
	}
	out = p;
}

/// How far a line is from its anchor: the steps whose note (kind, pitch,
/// octave) differs, over the anchor's length. The tests' measure.
inline int lineDistance(const Pattern& a, const Pattern& b) {
	int n = 0, L = clampi(a.length, 1, kSteps);
	for (int i = 0; i < L; i++) {
		const Step& x = a.step[i];
		const Step& y = b.step[i];
		n += x.kind != y.kind || (x.kind == ST_NOTE && (x.degree != y.degree || x.octave != y.octave));
	}
	return n;
}

}  // namespace racine
