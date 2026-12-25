#pragma once
// (lot2012 mesure, step 2) THE GENERATORS IN THE RACK'S METER.
//
// The generators of the bass and melody machines think in bars of 16
// sixteenths (or 8 eighths: CANOPEE's slow styles); their figures, phrases and
// turnarounds are written so. Rather than writing every grid again per meter,
// a line is drawn in those 4/4 bars and PROJECTED onto the bars of the meter
// that plays, step by step, by ROLE:
//  - a beat of a quarter (3/4, 5/4, the first beats of 7/8) takes a beat of the
//    4/4 bar as it is; which one per meter (srcBeat): 3/4 = beats 1, 2 and 4
//    (the last one, the pickup / turnaround, stays at the end of the bar);
//    5/4 = 1 2 3 2 4; 7/8 (2+2+3) = 1 2 4;
//  - a DOTTED beat (6/8, 12/8, the last beat of 7/8) is three triplet eighths
//    (steps 0, 2, 4 of its six sixteenths): the downbeat keeps the downbeat,
//    the middle eighth the "e", the last eighth the "and" (or the "a" when the
//    "and" is empty): a rolling psy / acid line rolls in triplet eighths, an
//    off-beat line shuffles; the steps between them hold what is held (a tie)
//    or rest. In eighths (three per dotted beat): the downbeat, then the "and"
//    on the last one (the shuffle). 6/8 takes beats 1 and 3 of the 4/4 bar,
//    12/8 the four;
//  - a note struck on a sixteenth the meter leaves out, held into a step it
//    keeps, is struck there (a chord change on beat 3 of a 4/4 bar lands on the
//    third beat of a 3/4 bar: no harmony lost).
// A walking line (a note a beat) walks on the beats of every meter.
// In 4/4 nothing here is called (the length rule keeps 16): a 4/4 rack draws
// exactly what it drew.

#include <cstdint>
#include <cstring>
#include <type_traits>
#include "Meter.hpp"

namespace core {
namespace metergen {

/// The beat of the 4/4 bar whose role beat `k` of meter `id` takes.
inline int srcBeat(int id, int k) {
	static const int kMap[meter::kCount][6] = {
	    {0, 1, 2, 3, 0, 0},  // 4/4
	    {0, 1, 3, 0, 0, 0},  // 3/4
	    {0, 2, 0, 0, 0, 0},  // 6/8
	    {0, 1, 2, 3, 0, 0},  // 12/8
	    {0, 1, 2, 1, 3, 0},  // 5/4
	    {0, 1, 3, 0, 0, 0},  // 7/8
	};
	id = meter::clampId(id);
	return kMap[id][k >= 0 && k < 6 ? k : 0];
}
/// Steps in a bar of meter `id` on a grid of `per` steps a 4/4 bar (16, 8).
inline int barSteps(int id, int per = 16) { return meter::def(id).steps * per / 16; }

/// The step (0..per-1) of the 4/4 bar whose role step `j` of a bar of meter
/// `id` takes, on a grid of `per` (16 or 8) steps a 4/4 bar; `alt` the second
/// choice (the "a" for the last eighth of a dotted beat, -1 when none);
/// -1 = a step between triplet eighths (held or rest).
inline int srcStep(int id, int j, int* alt = nullptr, int per = 16) {
	const meter::Def& d = meter::def(id);
	const int js = j * 16 / per;  // in sixteenths
	int k = 0;
	for (int b = 1; b < d.beats; b++)
		if (js >= d.beatAt[b])
			k = b;
	const int st = d.beatAt[k] * per / 16;
	const int len = ((k + 1 < d.beats ? d.beatAt[k + 1] : d.steps) - d.beatAt[k]) * per / 16;
	const int q = per / 4;  // the steps of a quarter
	const int o = j - st, b = q * srcBeat(id, k);
	if (alt)
		*alt = -1;
	if (len == q)
		return o < q ? b + o : -1;
	if (per == 16) {
		switch (o) {
			case 0: return b;
			case 2: return b + 1;
			case 4:
				if (alt)
					*alt = b + 3;
				return b + 2;
			default: return -1;
		}
	}
	return o == 0 ? b : (o == 2 ? b + 1 : -1);
}
/// The step of a bar of meter `id` that plays step `i` (0..per-1) of the 4/4
/// bar, or -1 (a step the meter leaves out). The inverse, to read a line of
/// the meter (a partner, FORET's kick, the chords) in the generator's 4/4 bars.
inline int dstStep(int id, int i, int per = 16) {
	const int n = barSteps(id, per);
	for (int pass = 0; pass < 2; pass++)
		for (int j = 0; j < n; j++) {
			int alt = -1;
			const int s = srcStep(id, j, &alt, per);
			if ((pass == 0 ? s : alt) == i)
				return j;
		}
	return -1;
}

/// THE LENGTH OF A NEW LINE (GEN): a length already in the meter's bars stays;
/// a length of whole 4/4 bars (`per` steps each) becomes as many bars of the
/// meter (`maxSteps` at most, whole bars); any other length (the player's)
/// stays. Returns the bars to draw in 4/4 (0 = draw as before, no projection).
/// In 4/4: always 0.
inline int genBars(int length, int maxSteps, int id, int& outLength, int per = 16) {
	const int spb = barSteps(id, per);
	outLength = length;
	if (meter::def(id).steps == 16 || length <= 0 || spb <= 0)
		return 0;
	int bars = 0;
	if (length % spb == 0)
		bars = length / spb;
	else if (length % per == 0)
		bars = length / per;
	else
		return 0;
	while (bars > 1 && (bars * spb > maxSteps || bars * per > maxSteps))
		bars--;
	if (bars * spb > maxSteps || bars * per > maxSteps)
		return 0;
	outLength = bars * spb;
	return bars;
}

/// The length of an empty pattern (Delete + pattern, a take): a bar of the
/// meter, `n16` sixteenths in 4/4 (16 or 32...) counted in bars.
inline int barLength(int n16, int maxSteps) {
	const int spb = meter::stepsPerBar();
	int bars = n16 / 16 < 1 ? 1 : n16 / 16;
	int l = bars * spb;
	return l > maxSteps ? spb : l;
}

/// The pads of the steps: step `st` of a line of `length` steps starts a beat.
/// A line in the meter's bars marks the meter's beats (rows of 8 stay rows of
/// 8: 3/4 marks 0 4 8 | 12 16 20, 6/8 marks 0 6 | 12 18); in 4/4, or a line
/// of another length (16 against a 3/4): every fourth step, as ever. `per` 8:
/// a line of eighths (every second step in 4/4).
inline bool stepIsBeat(int st, int length, int per = 16) {
	const meter::Def& d = meter::def(meter::id());
	const int q = per / 4, spb = d.steps * per / 16;
	if (d.steps == 16 || length <= 0 || spb <= 0 || length % spb)
		return st % q == 0;
	const int j = st % spb;
	for (int k = 0; k < d.beats; k++)
		if (d.beatAt[k] * per / 16 == j)
			return true;
	return false;
}

/// Projects `bars` bars of `per` steps `src` onto bars of meter `id` into `dst`
/// (bars * barSteps steps). `kind(s)`: 0 rest, 1 note, 2 tie (held from before);
/// `rest()` makes a blank step, `tie(prev)` a step holding `prev`.
template <class Step, class Kind, class Rest, class Tie>
void project(const Step* src, int bars, Step* dst, int id, Kind kind, Rest rest, Tie tie, int per = 16) {
	const int spb = barSteps(id, per);
	const int n = bars * spb;
	for (int m = 0; m < bars; m++) {
		int prevSrc = -1;  // the source step of the last step kept in this bar
		for (int j = 0; j < spb; j++) {
			int alt = -1;
			const int s = srcStep(id, j, &alt, per);
			Step& d = dst[m * spb + j];
			if (s < 0) {
				d = rest();
				continue;
			}
			const Step* base = src + m * per;
			const Step& a = base[s];
			int used = s;
			if (alt >= 0 && kind(a) != 1 && kind(base[alt]) == 1)
				used = alt;
			d = base[used];
			// A note struck on a step left out, held into this one: struck here.
			if (kind(d) == 2 && s > prevSrc + 1) {
				for (int x = s - 1; x > prevSrc; x--)
					if (kind(base[x]) == 1) {
						d = base[x];
						break;
					}
					else if (kind(base[x]) == 0)
						break;
			}
			prevSrc = used > s ? used : s;
		}
		// (an2212) A sparse bar whose only notes stood on the steps left out (beat 3 of 4/4
		// in 3/4, 6/8, 7/8) came out empty: its notes go to the nearest step kept, a note
		// off the beat off the beat (never onto the kick).
		bool sounds = false;
		for (int j = 0; j < spb; j++)
			sounds = sounds || kind(dst[m * spb + j]) != 0;
		for (int x = 0; x < per && !sounds; x++) {
			const Step& a = src[m * per + x];
			if (kind(a) != 1)
				continue;
			int best = -1, cost = 1 << 20;
			for (int j = 0; j < spb; j++) {
				const int s = srcStep(id, j, nullptr, per);
				if (s < 0 || kind(dst[m * spb + j]) == 1)
					continue;
				const int far = 4 * (s > x ? s - x : x - s) + ((s % (per / 4) == 0) != (x % (per / 4) == 0) ? 10 : 0);
				if (far < cost) {
					cost = far;
					best = j;
				}
			}
			if (best >= 0)
				dst[m * spb + best] = a;
		}
	}
	// The steps between triplet eighths: held when the note before goes on
	// (the step after it is a tie, or its source step was held after it).
	for (int i = 1; i < n; i++) {
		const int m = i / spb, j = i % spb;
		if (srcStep(id, j, nullptr, per) >= 0)
			continue;
		const Step& prev = dst[i - 1];
		if (kind(prev) == 0)
			continue;
		const Step& next = dst[(i + 1) % n];
		const int ps = srcStep(id, (j + spb - 1) % spb, nullptr, per);
		bool held = kind(next) == 2 && srcStep(id, (j + 1) % spb, nullptr, per) >= 0;
		if (!held && ps >= 0 && ps + 1 < per)
			held = kind(src[m * per + ps + 1]) == 2;
		if (held)
			dst[i] = tie(prev);
	}
}

/// The inverse: a line of `bars` bars of meter `id` read in 4/4 bars of `per`
/// steps (what a generator over it, a LOWER line under the chords, reads): a
/// step of the 4/4 bar the meter leaves out holds (`tie`) what sounds before it.
template <class Step, class Kind, class Rest, class Tie>
void unproject(const Step* src, int bars, Step* dst, int id, Kind kind, Rest rest, Tie tie, int per = 16) {
	const int spb = barSteps(id, per);
	for (int m = 0; m < bars; m++)
		for (int i = 0; i < per; i++) {
			const int j = dstStep(id, i, per);
			Step& d = dst[m * per + i];
			if (j >= 0)
				d = src[m * spb + j];
			else {
				const Step& prev = (m * per + i) > 0 ? dst[m * per + i - 1] : src[0];
				d = kind(prev) != 0 ? tie(prev) : rest();
			}
		}
}

/// FORET's kick (or any line of bits) read in the generator's 4/4 bar: the
/// sixteenth `i` of the 4/4 bar has the bit of the step of the meter that plays it.
inline uint64_t bitsTo16(uint64_t bits, int length, int id) {
	if (length < 1)
		return 0;
	uint64_t out = 0;
	for (int i = 0; i < 16; i++) {
		const int j = dstStep(id, i);
		if (j >= 0 && ((bits >> (j % length)) & 1u))
			out |= uint64_t(1) << i;
	}
	return out;
}

/// GEN of a step line in the meter that plays (RACINE, SPORE: a Pattern of
/// `step[]`, `length`, steps of `kind` 0 rest / 1 note / 2 tie). When the
/// length rule (genBars) asks for it, `draw(len16, kickBits, kickLen, partner)`
/// writes `pat` in 4/4 bars as it always did (FORET's kick and the partner line
/// read back in 4/4 when they are in the meter's bars), then the line is
/// projected onto the meter. False: nothing done, draw as before (4/4 always).
template <int kMax, class Pattern, class Draw>
bool genInMeter(Pattern& pat, uint64_t bits, int kickLen, const Pattern* partner, Draw draw) {
	const int id = meter::id();
	int newLen = 0;
	const int bars = genBars(pat.length, kMax, id, newLen);
	if (bars <= 0)
		return false;
	const int spb = meter::def(id).steps;
	using Step = typename std::remove_reference<decltype(pat.step[0])>::type;
	auto kind = [](const Step& s) { return static_cast<int>(s.kind); };
	auto rest = [] { return Step(); };
	auto tie = [](const Step&) {
		Step t;
		t.kind = 2;
		return t;
	};
	uint64_t vb = bits;
	int vl = kickLen;
	if (kickLen > 0 && kickLen % spb == 0) {
		vb = bitsTo16(bits, kickLen, id);
		vl = 16;
	}
	Pattern vp;
	if (partner) {
		vp = *partner;
		const int pl = partner->length < 1 ? 1 : partner->length;
		if (pl % spb == 0) {
			Step wide[kMax];
			for (int i = 0; i < bars * spb; i++)
				wide[i] = partner->step[i % pl];
			unproject(wide, bars, vp.step, id, kind, rest, tie);
		}
		vp.length = static_cast<decltype(vp.length)>(bars * 16);
	}
	draw(bars * 16, vb, vl, partner ? &vp : nullptr);
	Step tmp[kMax];
	for (int i = 0; i < bars * 16; i++)
		tmp[i] = pat.step[i];
	project(tmp, bars, pat.step, id, kind, rest, tie);
	for (int i = newLen; i < kMax; i++)
		pat.step[i] = Step();
	pat.length = static_cast<decltype(pat.length)>(newLen);
	return true;
}

/// (lot2012 mesure3) MUTATE of a step line in the meter that plays (RACINE,
/// SPORE: the same Pattern as genInMeter). The mutation thinks in cells of 4
/// sixteenths and bars of 16: the line (and its anchor, FORET's kick, the
/// partner) is read in 4/4 bars (unproject), `mutate(out16, anchor16, kickBits,
/// kickLen, partner)` varies it there as ever, and it is projected back onto
/// the meter's bars: its cells are the meter's beats (a beat of 3/4 a cell of 4,
/// a dotted beat a cell of 6 with its triplet eighths), its strong steps the
/// meter's. A step whose 4/4 place the mutation left as it was keeps the
/// anchor's step as it is (a note between triplet eighths included). False:
/// nothing done (4/4, or a line of no whole bar of the meter): mutate as before.
template <int kMax, class Pattern, class Mutate>
bool mutateInMeter(Pattern& out, const Pattern& anchor, uint64_t bits, int kickLen, const Pattern* partner, Mutate mutate) {
	const int id = meter::id();
	const int spb = meter::def(id).steps;
	const int len = anchor.length;
	if (spb == 16 || len < spb || len % spb)
		return false;
	const int bars = len / spb;
	if (bars * 16 > kMax)
		return false;
	using Step = typename std::remove_cv<typename std::remove_reference<decltype(anchor.step[0])>::type>::type;
	auto kind = [](const Step& s) { return static_cast<int>(s.kind); };
	auto rest = [] { return Step(); };
	auto tie = [](const Step&) {
		Step t;
		t.kind = 2;
		return t;
	};
	auto widen = [&](const Pattern& src, Pattern& dst) {
		dst = src;
		const int sl = src.length < 1 ? 1 : src.length;
		Step wide[kMax];
		for (int i = 0; i < bars * spb; i++)
			wide[i] = src.step[i % sl];
		for (int i = 0; i < kMax; i++)
			dst.step[i] = Step();
		unproject(wide, bars, dst.step, id, kind, rest, tie);
		dst.length = static_cast<decltype(dst.length)>(bars * 16);
	};
	Pattern a16, o16, p16;
	widen(anchor, a16);
	widen(out.length == anchor.length ? out : anchor, o16);
	uint64_t vb = bits;
	int vl = kickLen;
	if (kickLen > 0 && kickLen % spb == 0) {
		vb = bitsTo16(bits, kickLen, id);
		vl = 16;
	}
	const bool part = partner && partner->length > 0 && partner->length % spb == 0;
	if (part)
		widen(*partner, p16);
	mutate(o16, a16, vb, vl, part ? &p16 : partner);
	Step proj[kMax];
	project(o16.step, bars, proj, id, kind, rest, tie);
	auto same = [&](int s) { return s < 0 || std::memcmp(&o16.step[s], &a16.step[s], sizeof(Step)) == 0; };
	Pattern res = o16;
	bool prevSame = true;
	for (int i = 0; i < kMax; i++)
		res.step[i] = Step();
	for (int i = 0; i < len; i++) {
		const int m = i / spb, j = i % spb;
		int alt = -1;
		const int s = srcStep(id, j, &alt);
		bool keep;
		if (s >= 0) {
			keep = same(m * 16 + s) && (alt < 0 || same(m * 16 + alt));
			prevSame = keep;
		}
		else
			keep = prevSame;
		res.step[i] = keep ? anchor.step[i] : proj[i];
	}
	res.length = anchor.length;
	out = res;
	return true;
}

/// (lot2012 mesure3) THE ROLL IN TRIPLET EIGHTHS, by hand, for the rolling
/// styles (psy, acid, techno, rolling) of RACINE and SPORE after genInMeter:
/// the projection keeps two beats of the 4/4 bar in 6/8 (a line of 2 or 3
/// notes a bar). In each dotted beat (6/8, 12/8, the last beat of 7/8) the bass
/// rolls between the kicks: kick - bass - bass on the triplet eighths (steps 2
/// and 4 of the beat), the sixteenths between them rest (short notes, the roll);
/// DENSITY (0..1) sets how many of the eighths play (the last one, before the
/// next kick, first; the style's notes there first; a die per step and seed:
/// more DENSITY keeps the notes it had). A new note takes the pitch of the note before it in the line (the root
/// when none). `blocked(i)`: a kick there the line avoids. The beat's downbeat
/// stays as projected. Not in 4/4, nor a line of another length than whole bars.
template <class Pattern, class Blocked>
void rollTriplets(Pattern& pat, float density, uint32_t seed, Blocked blocked) {
	const int id = meter::id();
	const meter::Def& d = meter::def(id);
	const int len = pat.length;
	if (d.steps == 16 || len < d.steps || len % d.steps)
		return;
	using Step = typename std::remove_reference<decltype(pat.step[0])>::type;
	auto die = [&](int i) {
		uint32_t h = seed * 2654435761u ^ (static_cast<uint32_t>(i) * 0x9E3779B1u + 0x7F4A7C15u);
		h ^= h >> 15;
		h *= 0x2C1B3C6Du;
		h ^= h >> 12;
		h *= 0x297A2D39u;
		h ^= h >> 15;
		return static_cast<float>(h % 10000u) / 10000.f;
	};
	const float D = density < 0.f ? 0.f : (density > 1.f ? 1.f : density);
	for (int i = 0; i < len; i++) {
		const int j = i % d.steps;
		int k = 0;
		for (int b = 1; b < d.beats; b++)
			if (j >= d.beatAt[b])
				k = b;
		const int blen = (k + 1 < d.beats ? d.beatAt[k + 1] : d.steps) - d.beatAt[k];
		if (blen != 6)
			continue;
		const int o = j - d.beatAt[k];
		if (o == 0)
			continue;
		if (o & 1) {
			pat.step[i] = Step();
			continue;
		}
		// The style's own notes there (the projection's) stay more often: a line keeps its figure.
		const float chance = (o == 4 ? 0.45f : 0.25f) + 0.9f * D + (pat.step[i].kind == 1 ? 0.35f : 0.f);
		if (die(i) >= chance || blocked(i)) {
			pat.step[i] = Step();
			continue;
		}
		if (pat.step[i].kind == 1)
			continue;
		// The pitch of the note before it (back through the line, round it).
		Step n;
		for (int x = 1; x <= len; x++) {
			const Step& p = pat.step[(i - x + len) % len];
			if (p.kind == 1) {
				n = p;
				break;
			}
		}
		n.kind = 1;
		n.accent = 0;
		n.slide = 0;
		pat.step[i] = n;
	}
}

}  // namespace metergen
}  // namespace core
