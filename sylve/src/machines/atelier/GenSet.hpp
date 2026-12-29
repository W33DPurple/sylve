#pragma once
// (atgen, 22/12) THE SETTINGS OF GEN, chosen before it: how much modulation, how
// fast, how long, how bright, how dirty, how rich, how many effects; and KEEP, the
// parts of the sound that stay through GEN (+ATELIER 2/4 GEN, 3/4 KEEP).
//
// GEN draws as before (Atelier::draw), then these settings move what it drew, with
// dice of their own (the seed and a salt, as core/Liberty.hpp): at their defaults
// nothing here is called, the sound is GEN's of before to the bit. Turning one does
// not change what the others drew. Whole numbers (1 %): kept with each step of the
// history, saved as one line of text.
// Needs Dice, Styles.hpp and ONDE; included by Atelier.hpp.

namespace atelier {

enum GenKnob { GK_MOD, GK_SPEED, GK_LENGTH, GK_BRIGHT, GK_DIRT, GK_RICH, GK_FX, kGenKnobs };
enum KeepPart { KEEP_OSC, KEEP_FILTER, KEEP_ENV, KEEP_MOD, KEEP_FX, kKeeps, KEEP_NONE = -1 };
constexpr const char* kKeepNames[kKeeps] = {"OSC", "FILTER", "ENV", "MOD", "FX"};
constexpr const char* kGenKnobNames[kGenKnobs] = {"Mod", "Speed", "Length", "Bright", "Dirt", "Rich", "FX"};
constexpr int kGenLo[kGenKnobs] = {0, -100, -100, -100, -100, -100, 0};
constexpr int kGenHi[kGenKnobs] = {200, 100, 100, 100, 100, 100, 200};
constexpr int kGenDef[kGenKnobs] = {100, 0, 0, 0, 0, 0, 100};

struct GenSet {
	int16_t k[kGenKnobs] = {100, 0, 0, 0, 0, 0, 100};
	uint8_t keep = 0;  // a bit a part (KeepPart)
	bool keeps(int part) const { return ((keep >> part) & 1) != 0; }
	bool neutral() const { return *this == GenSet(); }
	bool operator==(const GenSet& o) const {
		for (int i = 0; i < kGenKnobs; i++)
			if (k[i] != o.k[i])
				return false;
		return keep == o.keep;
	}
	void set(int i, int x) {
		if (i >= 0 && i < kGenKnobs)
			k[i] = static_cast<int16_t>(x < kGenLo[i] ? kGenLo[i] : (x > kGenHi[i] ? kGenHi[i] : x));
	}
	/// An encoder: 5 % a detent (`fine` 1 %), a stop on the default when it is crossed.
	void turn(int i, int delta, bool fine) {
		if (i < 0 || i >= kGenKnobs)
			return;
		const int was = k[i], def = kGenDef[i];
		int x = was + delta * (fine ? 1 : 5);
		if ((was < def && x > def) || (was > def && x < def))
			x = def;
		set(i, x);
	}
	void setKeep(int part, bool on) {
		if (part >= 0 && part < kKeeps)
			keep = static_cast<uint8_t>(on ? keep | (1u << part) : keep & ~(1u << part));
	}
	/// "100,0,0,0,0,0,100,0": the seven, then KEEP's bits.
	void write(char* out, size_t n) const {
		std::snprintf(out, n, "%d,%d,%d,%d,%d,%d,%d,%d", k[0], k[1], k[2], k[3], k[4], k[5], k[6], keep);
	}
	/// Absent or broken: the defaults.
	void read(const char* t) {
		*this = GenSet();
		int x[kGenKnobs + 1];
		if (!t || std::sscanf(t, "%d,%d,%d,%d,%d,%d,%d,%d", &x[0], &x[1], &x[2], &x[3], &x[4], &x[5], &x[6], &x[7]) != kGenKnobs + 1)
			return;
		for (int i = 0; i < kGenKnobs; i++)
			set(i, x[i]);
		keep = static_cast<uint8_t>(x[kGenKnobs] & ((1 << kKeeps) - 1));
	}
};
inline void genKnobText(int i, int x, char* out, size_t n) {
	static const char* const kLow[kGenKnobs] = {"", "slow", "short", "dark", "clean", "plain", ""};
	static const char* const kHigh[kGenKnobs] = {"", "fast", "long", "brt", "dirty", "rich", ""};
	if (x == 0)
		std::snprintf(out, n, "%s", i == GK_MOD || i == GK_FX ? "none" : "normal");
	else if (i == GK_MOD || i == GK_FX)
		std::snprintf(out, n, "%d %%", x);
	else
		std::snprintf(out, n, "%s%s%d", x < 0 ? kLow[i] : kHigh[i], x > -100 && x < 100 ? " " : "", x < 0 ? -x : x);
}

/// The part of the sound param `p` belongs to (KEEP_NONE: LEVEL, matched after GEN, and
/// what the machine keeps anyway: TUNE, LINK, QUALITY).
inline int keepPartOf(int p) {
	using namespace onde;
	if (keptParam(p) || p == P_LEVEL)
		return KEEP_NONE;
	if (p < P_F1)
		return KEEP_OSC;  // the oscillators, SUB, NOISE, GLIDE
	if (p < P_ENV)
		return KEEP_FILTER;
	if (p < P_LFO)
		return KEEP_ENV;  // ENV 1-3, their curves, Vel>Amp
	if (p < P_QUALITY || p == P_DRIFT)
		return KEEP_MOD;  // VLFO 1-4, SND M1-4
	if (p == P_WIDTH || p == P_LEGATO)
		return KEEP_OSC;
	if (p < P_OFOLD)
		return KEEP_MOD;  // RANDOM's, the seed of the drawn LFO
	if (p < P_LINKS)
		return KEEP_OSC;  // the folds
	if (p < P_VOICES)
		return KEEP_MOD;  // the links, their law
	if (p < P_LFOX)
		return KEEP_OSC;  // VOICES, the unisons, the phases, MORPH
	if (p < P_ENV4)
		return KEEP_MOD;  // VLFO 5-8, DELAY, SMOOTH
	if (p < P_M5)
		return KEEP_ENV;  // ENV 4, the modes of ENV 3 / 4
	if (p < P_FMORPH)
		return KEEP_MOD;  // SND M5-8, AUX, CURVE A / B
	if (p < P_GENT)
		return KEEP_FILTER;
	if (p < P_GENT_END)
		return KEEP_OSC;  // GEN 1-2
	if (p == P_VELCURVE || p == P_E4VEL)
		return KEEP_ENV;
	if (p == P_FXMIX)
		return KEEP_FX;
	if (p >= P_DRIVEX && p < P_DRIVEX + 2)
		return KEEP_FILTER;
	return KEEP_OSC;  // VSPREAD, GLIDEMODE, SHAPES
}

namespace genset {
using namespace onde;
inline int at(const float* v, int p) { return static_cast<int>(std::lround(v[p])); }
inline float cl(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline bool used(const float* v, int i) { return at(v, linkP(i, LK_SRC)) != SRC_OFF && at(v, linkP(i, LK_DST)) > 0; }
inline int linkCount(const float* v) {
	int n = 0;
	for (int i = 0; i < kLinks; i++)
		n += used(v, i);
	return n;
}
inline void clearLinkOf(float* v, int i) {
	for (int k = 0; k < LK_COUNT; k++)
		v[linkP(i, k)] = 0.f;
	v[P_LINKAUX + i] = 0.f;
}
inline bool sounds(const float* v, int k) { return v[oscP(k, OP_LEVEL)] > 0.01f; }

/// The links onto PITCH, and those that move their amount: never made stronger.
inline uint32_t pitchLinks(const float* v) {
	const int pitch = destOf(kPitch);
	uint32_t in = 0;
	for (int i = 0; i < kLinks; i++)
		if (used(v, i) && at(v, linkP(i, LK_DST)) == pitch)
			in |= 1u << i;
	for (int turn = 0; turn < 3; turn++)
		for (int j = 0; j < kLinks; j++)
			for (int k = 0; k < kLinks; k++)
				if (((in >> k) & 1u) && used(v, j) && at(v, linkP(j, LK_DST)) == destOf(linkP(k, LK_AMT)))
					in |= 1u << j;
	return in;
}
/// What swings on PITCH by itself (an LFO, RANDOM), all together: a quarter of a semitone
/// at most, as MUTATE holds it (onde::holdVibrato). The pressure's depth and the envelopes stay.
inline void boundVibrato(float* v) {
	const int pitch = destOf(kPitch);
	float sum = 0.f;
	for (int turn = 0; turn < 2; turn++)
		for (int i = 0; i < kLinks; i++) {
			if (!used(v, i) || at(v, linkP(i, LK_DST)) != pitch || !sourceSwings(at(v, linkP(i, LK_SRC))))
				continue;
			if (turn == 0)
				sum += std::fabs(v[linkP(i, LK_AMT)]);
			else if (sum > kVibratoMax)
				v[linkP(i, LK_AMT)] *= 0.999f * kVibratoMax / sum;
		}
}

/// MOD > 100 %: one link more, a source and a setting of the family, among what sounds.
inline bool addLink(float* v, int fam, Dice& d) {
	int slot = -1;
	for (int i = kLinks - 1; i >= 0; i--)
		if (!used(v, i))
			slot = i;
	if (slot < 0)
		return false;
	const bool low = fam == R_BASS, slow = fam == R_PAD || fam == R_STRINGS || fam == R_TEXTURE;
	const bool struck = fam == R_KEYS || fam == R_PLUCK || fam == R_BELL;
	struct To {
		int p;
		float lo, hi;
	};
	To to[40];
	int n = 0;
	auto add = [&](bool on, int p, float lo, float hi) {
		if (on && n < 40)
			to[n++] = {p, lo, hi};
	};
	for (int k = 0; k < kOsc; k++) {
		if (!sounds(v, k))
			continue;
		const bool uni = v[oscP(k, OP_UNISON)] > 1.5f;
		add(true, oscP(k, OP_POS), 0.15f, 0.4f);
		add(at(v, oscP(k, OP_WARP)) != W_NONE, oscP(k, OP_WARPAMT), 0.15f, 0.4f);
		add(at(v, oscP(k, OP_SPECT)) != S_NONE, oscP(k, OP_SPECTAMT), 0.15f, 0.4f);
		add(!low, oscP(k, OP_PAN), 0.2f, 0.5f);
		add(uni && !low, oscP(k, OP_DETUNE), 0.06f, 0.15f);
		add(uni, oscP(k, OP_BLEND), 0.2f, 0.4f);
		add(k > 0, oscP(k, OP_LEVEL), 0.12f, 0.3f);
		add(v[P_TMORPH + k] > 0.01f, P_TMORPH + k, 0.2f, 0.5f);
		add(v[foldP(k, 0)] > 0.01f, foldP(k, 0), 0.1f, 0.3f);
	}
	for (int f = 0; f < 2; f++) {
		const int type = at(v, filtP(f, FP_TYPE));
		const bool comb = type == F_COMBP || type == F_COMBN;  // its cutoff is a pitch
		add(type != F_OFF && !comb, filtP(f, FP_CUTOFF), 0.1f, 0.28f);
		add(type != F_OFF, filtP(f, FP_RESO), 0.08f, 0.2f);
	}
	add(v[P_NOISE] > 0.01f, P_NOISE, 0.1f, 0.25f);
	add(v[P_FOLD] > 0.01f, P_FOLD, 0.08f, 0.2f);
	static const int kSlow[] = {SRC_LFO1, SRC_LFO1, SRC_LFO1, SRC_ENV3, SRC_RANDOM, SRC_VEL}, kPlay[] = {SRC_LFO1, SRC_LFO1, SRC_ENV2, SRC_VEL, SRC_RNDNOTE, SRC_ENV3},
	                 kHit[] = {SRC_ENV2, SRC_VEL, SRC_VEL, SRC_RNDNOTE, SRC_LFO1, SRC_NOTE};
	for (int tries = 0; tries < 12 && n > 0; tries++) {
		int src = slow ? d.pick(kSlow) : (struck ? d.pick(kHit) : d.pick(kPlay));
		const To& t = to[d.below(n)];
		const float amt = (t.lo + (t.hi - t.lo) * d.uni()) * (d.chance(0.7f) ? 1.f : -1.f);
		const float r1 = d.uni(), r2 = d.uni(), r3 = d.uni();
		int l = -1;
		if (src == SRC_LFO1) {  // an LFO no link reads: it may be set for this one
			uint32_t busy = 0;
			for (int i = 0; i < kLinks; i++)
				for (int s = 0; s < kLfosAll; s++)
					if (at(v, linkP(i, LK_SRC)) == lfoSource(s) || at(v, P_LINKAUX + i) == lfoSource(s))
						busy |= 1u << s;
			for (int s = kLfosAll - 1; s >= 0; s--)
				if (!((busy >> s) & 1u))
					l = s;
			src = lfoSource(l < 0 ? static_cast<int>(r1 * 7.99f) : l);
		}
		bool twice = false;
		for (int i = 0; i < kLinks; i++)
			twice = twice || (used(v, i) && at(v, linkP(i, LK_SRC)) == src && at(v, linkP(i, LK_DST)) == destOf(t.p));
		if (twice || destOf(t.p) <= 0)
			continue;
		if (l >= 0) {
			static const int kSoft[] = {SH_SINE, SH_TRI, SH_SMOOTH, SH_SINE}, kHard[] = {SH_TRI, SH_SAW, SH_SINE, SH_SH};
			const int s = static_cast<int>(r1 * 3.99f);
			v[lfoP(l, LF_SHAPE)] = static_cast<float>(slow ? kSoft[s] : kHard[s]);
			v[lfoP(l, LF_MODE)] = static_cast<float>(slow ? LM_FREE : (r2 < 0.5f ? LM_TRIGBPM : LM_FREEBPM));
			v[lfoP(l, LF_RATE)] = slow ? 0.12f + 0.3f * r3 : 0.45f + 0.35f * r3;
			v[lfoP(l, LF_FADE)] = 0.f;
		}
		clearLinkOf(v, slot);
		v[linkP(slot, LK_SRC)] = static_cast<float>(src);
		v[linkP(slot, LK_DST)] = static_cast<float>(destOf(t.p));
		v[linkP(slot, LK_AMT)] = amt;
		return true;
	}
	return false;
}
/// MOD: the number and the strength of the links (m 0..2, 1 = as drawn).
inline void mod(float* v, int fam, float m, uint32_t sd) {
	if (m <= 0.f) {
		for (int i = 0; i < kLinks; i++)
			clearLinkOf(v, i);
		v[P_DRIFT] = 0.f;  // the pitch wandering alone is a modulation too
		return;
	}
	Dice d(sd ^ 0x30D11445u);
	float rank[kLinks];
	for (float& r : rank)
		r = d.uni();
	const float u = d.uni();
	const int n = linkCount(v);
	if (m < 1.f) {
		const int want = std::max(1, static_cast<int>(static_cast<float>(n) * m + u));
		while (linkCount(v) > want) {  // the same links go first at every turn of the knob
			int out = -1;
			for (int i = 0; i < kLinks; i++)
				if (used(v, i) && (out < 0 || rank[i] > rank[out]))
					out = i;
			deleteLink(v, out);
		}
		v[P_DRIFT] *= m;
	}
	else {
		const int want = std::min(kLinks, n + static_cast<int>((m - 1.f) * static_cast<float>(std::max(n, 2)) + u));
		while (linkCount(v) < want && addLink(v, fam, d)) {
		}
	}
	const float force = 0.4f + 0.6f * m;
	const uint32_t pitch = pitchLinks(v);
	for (int i = 0; i < kLinks; i++)
		if (used(v, i) && (force < 1.f || !((pitch >> i) & 1u)))
			v[linkP(i, LK_AMT)] = cl(v[linkP(i, LK_AMT)] * force, -1.f, 1.f);
}
/// SPEED: every LFO and RANDOM, three octaves either way (x -1..1), four divisions in time.
inline void speed(float* v, float x) {
	for (int l = 0; l < kLfosAll; l++)
		v[lfoP(l, LF_RATE)] = cl(v[lfoP(l, LF_RATE)] + 0.3f * x, 0.f, 1.f);
	v[P_RNDRATE] = cl(v[P_RNDRATE] + 0.3f * x, 0.f, 1.f);
}
/// LENGTH: the four envelopes. Short: no attack, decay and release cut, no sustain;
/// long: an attack that swells, decay and release up to eight times, a sustain.
inline void length(float* v, float x) {
	const float a = std::fabs(x), t = std::pow(2.f, x);  // a time is the cube of its knob: x 2 = eight times
	for (int e = 0; e < kEnvsAll; e++) {
		float &at0 = v[envP(e, 0)], &de = v[envP(e, 1)], &su = v[envP(e, 2)], &re = v[envP(e, 3)];
		if (x < 0.f) {
			at0 *= 1.f - a;
			su *= 1.f - a;
			de = cl(de * t, std::min(de, 0.18f), 1.f);
			re = cl(re * t, std::min(re, 0.1f), 1.f);
		}
		else {
			at0 = cl(at0 + 0.25f * a, 0.f, std::max(at0, 0.75f));
			de = cl(de * t, 0.f, std::max(de, 0.85f));
			su += (std::max(su, 0.8f) - su) * a;
			re = cl(re * t, 0.f, std::max(re, 0.8f));
		}
	}
}
/// A filter whose cutoff takes the highs away.
inline bool lowpass(const float* v, int f) {
	const int t = at(v, filtP(f, FP_TYPE));
	if (modelFilter(t)) {
		const int m = t - F_MODEL;
		return m != 11 && m != 12 && m != 13;  // PS FORMT, HP 24, BANDPASS
	}
	return t == F_LADDER || t == F_LP12 || t == F_LP24 || t == F_DIODE || (t == F_MORPH && v[P_FMORPH + f] < 0.25f);
}
/// BRIGHT: the cutoffs (a comb's is a pitch: left), the filter envelope held back when
/// dark; a sound with no low-pass gets one in its free filter to be made dark.
inline void bright(float* v, float x, bool filter, bool osc) {
	if (osc)
		v[P_NOISECOLOR] = cl(v[P_NOISECOLOR] + 0.3f * x, 0.f, 1.f);
	if (!filter)
		return;
	const bool lp = lowpass(v, 0) || (lowpass(v, 1) && at(v, P_ROUTE) == RT_SERIAL);
	for (int f = 0; f < 2; f++) {
		const int t = at(v, filtP(f, FP_TYPE));
		if (t == F_OFF || t == F_COMBP || t == F_COMBN)
			continue;
		float& c = v[filtP(f, FP_CUTOFF)];
		if (x > 0.f)
			c += std::max(0.f, 0.96f - c) * 0.75f * x;
		else {
			c += std::max(0.f, c - 0.22f) * 0.65f * x;
			if (v[filtP(f, FP_ENVAMT)] > 0.f)
				v[filtP(f, FP_ENVAMT)] *= 1.f + 0.6f * x;
		}
	}
	if (x < 0.f && !lp) {
		const int f = at(v, filtP(0, FP_TYPE)) == F_OFF ? 0 : (at(v, filtP(1, FP_TYPE)) == F_OFF ? 1 : -1);
		if (f >= 0) {
			v[filtP(f, FP_TYPE)] = F_LP12;
			v[filtP(f, FP_CUTOFF)] = 0.95f + 0.45f * x;
			v[filtP(f, FP_RESO)] = 0.05f;
			v[filtP(f, FP_DRIVE)] = v[filtP(f, FP_ENVAMT)] = 0.f;
			v[filtP(f, FP_KEYTRK)] = 0.5f;
			v[P_ROUTE] = RT_SERIAL;
		}
	}
}
/// DIRT: the drive of the filters, the folds, the warp's amount.
inline void dirt(float* v, float x, bool filter, bool osc) {
	if (filter)
		for (int f = 0; f < 2; f++) {
			float& dr = v[filtP(f, FP_DRIVE)];
			dr = x > 0.f ? dr + (1.f - dr) * 0.8f * x : dr * (1.f + x);
		}
	if (!osc)
		return;
	// The mix's fold on a warped or folded oscillator: ONDE reads its table darker by the product
	// of the two, and past the last octave the note fades out: a touch only there.
	bool bent = false;
	for (int k = 0; k < kOsc; k++) {
		bent = bent || (v[oscP(k, OP_LEVEL)] > 0.01f && (at(v, oscP(k, OP_WARP)) != W_NONE || v[foldP(k, 0)] > 0.01f));
		if (x < 0.f)
			v[foldP(k, 0)] *= 1.f + x;
		if (at(v, oscP(k, OP_WARP)) != W_NONE) {
			float& w = v[oscP(k, OP_WARPAMT)];
			w = x > 0.f ? w + (1.f - w) * 0.3f * x : w * (1.f + 0.7f * x);
		}
	}
	v[P_FOLD] = x > 0.f ? cl(v[P_FOLD] + (bent ? 0.08f : 0.3f) * x, 0.f, std::max(v[P_FOLD], 0.6f)) : v[P_FOLD] * (1.f + x);
}
inline bool dirtyFx(int f) {
	const int fam = core::insertSpec(f).family;
	return fam == core::IFAM_DRIVE || fam == core::IFAM_CLIP || fam == core::IFAM_FUZZGATE || fam == core::IFAM_SCREAM || fam == core::IFAM_LOFI ||
	       fam == core::IFAM_GUITAR;
}
/// RICH: oscillators woken or silenced, the unison, the sub, the noise.
inline void rich(float* v, int fam, float x, uint32_t sd) {
	Dice d(sd ^ 0x51C4B00Fu);
	const float r[2] = {0.15f + 0.4f * d.uni(), 0.5f + 0.4f * d.uni()};  // where OSC 2, OSC 3 come in (or go)
	const bool low = fam == R_BASS;
	const float a = std::fabs(x);
	for (int k = 1; k < kOsc; k++) {
		const int table = kTableMoreAt + moreTableFor(fam, d);
		const float u0 = d.uni(), u1 = d.uni(), u2 = d.uni(), u3 = d.uni();
		if (x > 0.f && a >= r[k - 1] && !sounds(v, k)) {
			v[oscP(k, OP_LEVEL)] = 0.35f + 0.25f * u0;
			v[oscP(k, OP_TABLE)] = static_cast<float>(table);
			v[oscP(k, OP_POS)] = 0.2f + 0.5f * u1;
			v[oscP(k, OP_WARP)] = W_NONE;
			v[oscP(k, OP_SPECT)] = S_NONE;
			v[oscP(k, OP_WARPAMT)] = v[oscP(k, OP_SPECTAMT)] = 0.f;
			v[oscP(k, OP_UNISON)] = 1.f;
			v[oscP(k, OP_OCT)] = low ? v[oscP(0, OP_OCT)] : (u2 < 0.5f ? 0.f : (k == 1 ? 1.f : -1.f));
			v[oscP(k, OP_SEMI)] = 0.f;
			v[oscP(k, OP_FINE)] = low ? 0.f : 0.06f * (u3 - 0.5f);
			v[oscP(k, OP_PAN)] = low ? 0.f : (k == 1 ? 0.25f : -0.25f);
			v[P_TMORPH + k] = 0.f;
			v[foldP(k, 0)] = 0.f;
		}
		else if (x < 0.f && a >= r[2 - k])  // OSC 3 goes first
			v[oscP(k, OP_LEVEL)] = 0.f;
	}
	for (int k = 0; k < kOsc; k++) {
		if (!sounds(v, k))
			continue;
		float& u = v[oscP(k, OP_UNISON)];
		if (x < 0.f) {
			u = std::round(1.f + (u - 1.f) * (1.f - a));
			v[P_TMORPH + k] *= 1.f - a;
		}
		else {
			const float top = low ? 3.f : (k == 0 ? 14.f : 9.f);
			if (u < 1.5f)
				v[oscP(k, OP_DETUNE)] = low ? 0.06f : 0.12f;
			u = std::max(u, std::round(std::min(top, u + (low ? 2.f : (k == 0 ? 7.f : 4.f)) * a)));
			v[oscP(k, OP_DETUNE)] = cl(v[oscP(k, OP_DETUNE)] + (low ? 0.02f : 0.08f) * a, 0.f, 1.f);
		}
	}
	if (x < 0.f)
		v[P_SUBLVL] *= 1.f - a, v[P_NOISE] *= 1.f - a;
	else {
		v[P_SUBLVL] = std::max(v[P_SUBLVL], cl(v[P_SUBLVL] + 0.35f * a, 0.f, 0.8f));
		v[P_NOISE] = std::max(v[P_NOISE], cl(v[P_NOISE] + (low ? 0.02f : 0.07f) * a, 0.f, 0.35f));
	}
}
/// FX: the number of effects and their MIX (m 0..2, 1 = as drawn).
inline void fx(FxState& s, int st, int fam, int rc, float m, uint32_t sd) {
	if (m <= 0.f) {
		for (auto& sl : s.slot)
			sl.clear(), sl.pos = core::INS_POST;
		return;
	}
	Dice d(sd ^ 0x0FF5E77Au);
	float rank[kFxSlots];
	for (float& r : rank)
		r = d.uni();
	const float u = d.uni();
	auto count = [&]() {
		int n = 0;
		for (const auto& sl : s.slot)
			n += sl.fx != core::IFX_NONE;
		return n;
	};
	const int n = count();
	if (m < 1.f) {
		const int want = std::max(n > 0 ? 1 : 0, static_cast<int>(static_cast<float>(n) * m + u));
		while (count() > want) {
			int out = -1;
			for (int k = 0; k < kFxSlots; k++)
				if (s.slot[k].fx != core::IFX_NONE && (out < 0 || rank[k] > rank[out]))
					out = k;
			s.slot[out].clear();
			s.slot[out].pos = core::INS_POST;
		}
	}
	else {
		const int want = std::min(static_cast<int>(kFxSlots), n + static_cast<int>((m - 1.f) * static_cast<float>(std::max(n, 2)) + u));
		for (int k = 0; k < kFxSlots && count() < want; k++)
			if (s.slot[k].fx == core::IFX_NONE) {
				const int f = d.chance(0.5f) ? fxOf(st, rc, k, d) : fxFamilyFor(fam, d);
				fxDice(s, k, f, insRoleOf(fam), d.next(), true);  // the costly ones left out: they are more
			}
	}
	for (auto& sl : s.slot)
		if (sl.fx != core::IFX_NONE)
			sl.mix = m < 1.f ? sl.mix * (0.4f + 0.6f * m) : sl.mix + (0.85f - sl.mix) * 0.6f * (m - 1.f);
}
/// The links of a sound whose oscillators are another's (KEEP OSC or MOD alone): one onto
/// an oscillator now silent goes to OSC 1's same setting; one onto the tuning (Semi, Fine)
/// stays only where it was heard already (`was`: the sound the links come from).
inline void linksToOsc(float* v, const float* was) {
	for (int i = 0; i < kLinks; i++) {
		if (!used(v, i))
			continue;
		const int p = dests()[at(v, linkP(i, LK_DST))].param;
		int k = -1, own = -1;  // its oscillator, the same setting on OSC 1
		if (p >= 0 && p < P_SUBLVL)
			k = p / OP_COUNT, own = p % OP_COUNT;
		else if (p >= P_OFOLD && p < P_FOLD)
			k = (p - P_OFOLD) / 2, own = P_OFOLD + (p - P_OFOLD) % 2;
		else if (p >= P_TMORPH && p < P_TMORPH + kOsc)
			k = p - P_TMORPH, own = P_TMORPH;
		if (k < 0)
			continue;
		if (p < P_SUBLVL && (own == OP_SEMI || own == OP_FINE)) {
			if (!sounds(v, k) || !sounds(was, k))
				deleteLink(v, i);
			continue;
		}
		if (sounds(v, k) || k == 0)
			continue;
		bool twice = false;
		for (int j = 0; j < kLinks; j++)
			twice = twice || (j != i && used(v, j) && at(v, linkP(j, LK_DST)) == destOf(own) && at(v, linkP(j, LK_SRC)) == at(v, linkP(i, LK_SRC)));
		if (twice)
			deleteLink(v, i);
		else
			v[linkP(i, LK_DST)] = static_cast<float>(destOf(own));
	}
}
inline void sane(float* v) {
	const ParamDef* d = params();
	for (int k = 0; k < kOsc; k++)  // a recipe writes an octave and a fifth as 19 semitones: the same pitch, in range
		while (v[oscP(k, OP_SEMI)] > 12.f && v[oscP(k, OP_OCT)] < 3.f)
			v[oscP(k, OP_SEMI)] -= 12.f, v[oscP(k, OP_OCT)] += 1.f;
	for (int p = 0; p < P_COUNT; p++)
		v[p] = std::isfinite(v[p]) ? cl(v[p], d[p].lo, d[p].hi) : d[p].def;
}
}  // namespace genset
}  // namespace atelier
