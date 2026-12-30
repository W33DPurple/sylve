#pragma once
// (lot1512 ondebasse) ONDE as the BODY of a bass: RACINE's and SPORE's family
// ONDE (racine::F_ONDE, spore::F_ONDE). Plain C++17, nothing allocated after
// the constructor (the engine is made with the body, on the UI thread).
//
// The bass keeps everything that is its own: the note (glide, SLIDE, SNAP, the
// LFO on the pitch), the accent, the gate and its LENGTH, the locks, the
// conditions, its filter, its two contours, its drive, its SUB. ONDE brings
// the source: three oscillators of tables (the house's sixteen), each with its
// warp, its spectral warp, its unison and its fold, its SUB (sine / square)
// and its NOISE, the fold after the mix, and the matrix (16 links: VLFO 1-4,
// ENV 1-3, RANDOM, the sound's macros, VEL / NOTE / ENV / RND NOTE per note,
// and the machine's common sources handed each block: core/ModIn.hpp).
//
//   held      a voice of ONDE (one: the bass is mono) started at each new
//             attack, kept up while the bass's amplitude contour sounds (its
//             gate and its release are the bass's): stopped when that contour
//             has died (no work at rest: the engine runs nothing then)
//   pitch     the bass's own, every sample (the voice's frequency; the block
//             of 16 reads it): glide, slide and SNAP as for every body
//   forced    the params the bass owns are set here whatever the sound says
//             (bodyForce): both filters OFF (the bass's filter comes after),
//             ENV 1 open and held (the bass's contour shapes it), no glide, no
//             legato of ONDE, no velocity on the amp, its level 1
//   levels    the levels of the three oscillators, of the SUB, of the NOISE
//             and the fold of the mix come from the family's NATIVE settings
//             (the mix is THE gesture of this body: lockable, aimed by the
//             jacks, drawn by GEN) - setLevels()
//   TONE 1    Pos: moves the three positions together (0.5 = none)
//   TONE 2    Warp: adds to the three warp amounts (0.5 = none)
//   QUALITY   the unison of each oscillator at most ECO 4, NORMAL 8, HIGH 16
//
// A sound keeps OFFSETS from bodyDefaults() (racine::Son::onde): all 0 = the
// family's init, so a sound of before (none) and Son's equality need nothing
// more. The link sources are written by their keys (onde::sourceKey).
#include "../../core/Quantum.hpp"
#include "Onde.hpp"

#include <cstdlib>
#include <cstring>
#include <memory>

namespace onde {
namespace bass {

/// The levels the body takes from the NATIVE settings: osc 1-3, SUB, NOISE, the mix's fold.
enum Level { L_OSC1, L_OSC2, L_OSC3, L_SUB, L_NOISE, L_FOLD, L_COUNT };
constexpr int kLevelParam[L_COUNT] = {oscP(0, OP_LEVEL), oscP(1, OP_LEVEL), oscP(2, OP_LEVEL), P_SUBLVL, P_NOISE, P_FOLD};
constexpr float kLevelDef[L_COUNT] = {0.8f, 0.f, 0.f, 0.f, 0.f, 0.f};
/// The unison at most, by QUALITY.
constexpr int kUniMax[Q_COUNT] = {4, 8, 16};

/// A param the bass owns (bodyForce sets it): not shown, not drawn, not saved.
inline bool owned(int p) {
	if (p == filtP(0, FP_TYPE) || p == filtP(1, FP_TYPE) || p == P_GLIDE || p == P_LEGATO || p == P_VELAMP || p == P_LEVEL || p == P_TUNE ||
	    p == P_ROUTE || p == P_LINK || p == P_LAW)
		return true;
	return p == envP(0, 0) || p == envP(0, 1) || p == envP(0, 2) || p == envP(0, 3);
}
/// A param one of the NATIVE settings plays (setLevels): the sound's own value is not read.
inline int levelOf(int p) {
	for (int k = 0; k < L_COUNT; k++)
		if (kLevelParam[k] == p)
			return k;
	return -1;
}
/// The source of a link (written by key, not by number).
inline bool linkSource(int p) { return p >= P_LINKS && p < P_LAW && (p - P_LINKS) % LK_COUNT == LK_SRC; }

/// What the bass imposes on any sound (the filters, ENV 1, the glide...).
inline void bodyForce(float* v) {
	v[filtP(0, FP_TYPE)] = static_cast<float>(F_OFF);
	v[filtP(1, FP_TYPE)] = static_cast<float>(F_OFF);
	v[P_ROUTE] = static_cast<float>(RT_SERIAL);
	v[envP(0, 0)] = 0.f;   // 1 ms
	v[envP(0, 1)] = 0.5f;
	v[envP(0, 2)] = 1.f;   // held while the bass's contour sounds
	v[envP(0, 3)] = 0.1f;  // 11 ms, never heard: the voice is stopped by the bass
	v[P_GLIDE] = 0.f;
	v[P_LEGATO] = 0.f;
	v[P_VELAMP] = 0.f;
	v[P_LEVEL] = 1.f;
	v[P_TUNE] = 0.f;
	v[P_LINK] = 0.f;
	v[P_LAW] = 1.f;
}
/// The family's init: a saw (ANALOG at its middle) on oscillator 1, a square and
/// a growl ready on 2 and 3 (at 0), no link; what the bass owns forced.
inline const float* bodyDefaults() {
	static float d[P_COUNT];
	static qt::Built built{false};
	if (built)
		return d;
	const ParamDef* pd = params();
	for (int p = 0; p < P_COUNT; p++)
		d[p] = pd[p].def;
	for (int i = 0; i < kLinks; i++) {
		d[linkP(i, LK_SRC)] = static_cast<float>(SRC_OFF);
		d[linkP(i, LK_DST)] = 0.f;
		d[linkP(i, LK_AMT)] = 0.f;
		d[linkP(i, LK_CURVE)] = 0.f;
	}
	d[oscP(0, OP_TABLE)] = 0.f;  // ANALOG
	d[oscP(0, OP_POS)] = 0.5f;   // its saw
	d[oscP(1, OP_TABLE)] = 0.f;
	d[oscP(1, OP_POS)] = 0.75f;  // its square
	d[oscP(1, OP_OCT)] = -1.f;
	d[oscP(2, OP_TABLE)] = 4.f;  // GROWL
	d[oscP(2, OP_POS)] = 0.3f;
	for (int k = 0; k < kOsc; k++) {
		d[oscP(k, OP_LEVEL)] = kLevelDef[k];
		d[oscP(k, OP_PHASE)] = 0.f;   // a bass starts on its cycle: the same attack every note
		d[oscP(k, OP_DETUNE)] = 0.15f;
		d[oscP(k, OP_SPREAD)] = 0.f;  // mono
	}
	d[P_SHAPES] = 0.f;  // (lot2012 onde) a sound of before (all offsets 0): ANALOG's frames of then
	d[P_SUBLVL] = 0.f;
	d[P_NOISE] = 0.f;
	d[P_DRIFT] = 0.f;
	d[P_WIDTH] = 0.f;
	bodyForce(d);
	built = true;
	return d;
}
/// The value of param `p` of a sound kept as offsets `off` (nullptr: the init).
inline float valueOf(const float* off, int p) {
	const ParamDef& pd = params()[p];
	float x = bodyDefaults()[p] + (off ? off[p] : 0.f);
	x = clampf(x, pd.lo, pd.hi);
	return pd.stepped ? static_cast<float>(std::lround(x)) : x;
}
/// The offset that gives value `x` to param `p`.
inline float offsetOf(int p, float x) {
	const ParamDef& pd = params()[p];
	x = clampf(x, pd.lo, pd.hi);
	if (pd.stepped)
		x = static_cast<float>(std::lround(x));
	return x - bodyDefaults()[p];
}
/// The sound's settings, absolute, the bass's forced over them.
inline void valuesOf(const float* off, float* v) {
	for (int p = 0; p < P_COUNT; p++)
		v[p] = valueOf(off, p);
	bodyForce(v);
}
/// True when the sound is the init (no offset).
inline bool plain(const float* off) {
	for (int p = 0; p < P_COUNT; p++)
		if (off[p] != 0.f)
			return false;
	return true;
}

/// The body: an ONDE engine played as one mono voice.
struct Body {
	std::unique_ptr<Engine> e = std::make_unique<Engine>();
	float sr = 48000.f;
	int count = 0;       // samples until the sound's settings are read again (16, as the engine's block)
	int quiet = 0;       // samples the bass's contour has been silent, gate down
	float vel = 1.f;
	const float* off = nullptr;  // the sound's offsets (nullptr = the init)
	float lev[L_COUNT] = {0.8f, 0.f, 0.f, 0.f, 0.f, 0.f};
	float tone1 = 0.5f, tone2 = 0.5f;
	bool defaultWarp = false;
	int quality = Q_NORMAL;
	/// The machine's sources of the common piece (its ModIn: LFO, PRESS, LFO 2 / 3,
	/// ENV, VEL, RND, KICK, RACK LFO...), handed at the start of each block of the
	/// engine as CANOPEE's ONDE does (OndeHost::handCommon). nullptr: none (0).
	const core::ModIn* mod = nullptr;
	static void handHook(void* body) { static_cast<Body*>(body)->handCommon(); }
	void handCommon() {
		if (!mod)
			return;
		float x[kCommonSources] = {};
		x[core::MSRC_LFO] = mod->lfoNow;
		x[core::MSRC_PRESS] = mod->pressNow;
		x[core::MSRC_RACK_LFO] = mod->src.now[core::MSRC_RACK_LFO];
		x[core::MSRC_KICK] = mod->src.now[core::MSRC_KICK];
		for (int s = core::MSRC_LFO2; s < kCommonSources; s++)
			x[s] = mod->sourceNow(s);
		using MS = core::ModSources;
		const int a = mod->src.attack, d = mod->src.decay;
		e->common(x, MS::kAttack[a < 0 ? 0 : (a >= MS::kTimes ? MS::kTimes - 1 : a)], MS::kDecay[d < 0 ? 0 : (d >= MS::kTimes ? MS::kTimes - 1 : d)]);
	}

	Body() {
		valuesOf(nullptr, e->v);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		e->setSampleRate(sr);
	}
	void reset() {
		e->kill();
		count = 0;
		quiet = 0;
	}
	bool running() const { return e->voice[0].active(); }
	/// The levels of the mix (the NATIVE settings), absolute.
	void setLevels(const float* l) {
		for (int k = 0; k < L_COUNT; k++)
			lev[k] = clamp01(l[k]);
	}
	/// The sound's settings into the engine (every 16 samples, and at a note).
	void load() {
		float* v = e->v;
		valuesOf(off, v);
		for (int k = 0; k < L_COUNT; k++)
			v[kLevelParam[k]] = lev[k];
		const float dp = tone1 - 0.5f, dw = tone2 - 0.5f;
		quality = static_cast<int>(std::lround(clampf(v[P_QUALITY], 0.f, Q_COUNT - 1.f)));
		for (int k = 0; k < kOsc; k++) {
			if (dp != 0.f)
				v[oscP(k, OP_POS)] = clamp01(v[oscP(k, OP_POS)] + dp);
			// Opposite bends either side of noon when no warp was selected.
			if (defaultWarp && v[oscP(k, OP_WARP)] == W_NONE && dw != 0.f) {
				v[oscP(k, OP_WARP)] = dw > 0.f ? W_BEND : W_SQUEEZE;
				v[oscP(k, OP_WARPAMT)] = 2.f * std::fabs(dw);
			}
			else if (dw != 0.f)
				v[oscP(k, OP_WARPAMT)] = clamp01(v[oscP(k, OP_WARPAMT)] + dw);
			if (v[oscP(k, OP_UNISON)] > static_cast<float>(kUniMax[quality]))
				v[oscP(k, OP_UNISON)] = static_cast<float>(kUniMax[quality]);
		}
	}
	/// A new attack at `hz` (a slide is not one): the voice started again, its
	/// phases kept when `phaseReset` is off (no click on a note that comes while
	/// the last one still sounds).
	void attack(float hz, float velocity, bool phaseReset) {
		load();
		count = kBlock;
		vel = clampf(velocity, 0.f, 1.f);
		Engine::Voice& vo = e->voice[0];
		const bool was = vo.active();
		float keep[kOsc][kUni];
		if (was && !phaseReset)
			for (int k = 0; k < kOsc; k++)
				for (int u = 0; u < kUni; u++)
					keep[k][u] = vo.osc[k].ph[u];
		int key = static_cast<int>(std::lround(60.f + 12.f * std::log2(std::max(hz, 1.f) / 261.6256f)));
		key = key < 0 ? 0 : (key > 127 ? 127 : key);
		e->start(0, key, static_cast<int>(std::lround(1.f + 126.f * vel)), true);
		if (was && !phaseReset)
			for (int k = 0; k < kOsc; k++)
				for (int u = 0; u < kUni; u++)
					vo.osc[k].ph[u] = vo.osc[k].ph2[u] = keep[k][u];
		vo.hz = vo.hzNow = hz;
		quiet = 0;
	}
	/// One sample (about +-5 V): `hz` the bass's pitch now, `ampWas` its amplitude
	/// contour at the sample before (0..1), `gate` its gate. Nothing runs before
	/// the first attack or once the contour has died.
	float process(float hz, float ampWas, bool gate) {
		Engine::Voice& vo = e->voice[0];
		if (!vo.active())
			return 0.f;
		if (!gate && ampWas < 1e-5f) {
			if (++quiet > 480) {  // 10 ms of silence: the voice stopped (nothing at rest)
				e->kill();
				return 0.f;
			}
		}
		else
			quiet = 0;
		if (--count <= 0) {
			count = kBlock;
			load();
		}
		vo.hz = hz;
		vo.held = true;
		float l, r;
		e->blockHook = mod ? &Body::handHook : nullptr;
		e->blockCtx = this;
		e->process(nullptr, l, r);
		return 0.75f * (l + r);
	}
};

// --- MOD:ALL: the links of a sound (the Instrument contract 6, as CANOPEE's) ------------------
/// The link of the `i`-th used (its source not OFF), -1 = none.
inline int linkAt(const float* off, int i) {
	for (int k = 0; k < kLinks; k++)
		if (static_cast<int>(std::lround(valueOf(off, linkP(k, LK_SRC)))) != SRC_OFF && i-- == 0)
			return k;
	return -1;
}
inline int linksUsed(const float* off) {
	int n = 0;
	while (linkAt(off, n) >= 0)
		n++;
	return n;
}
inline bool linkText(const float* off, int i, char* src8, char* dst8, float& amount) {
	const int k = linkAt(off, i);
	amount = 0.f;
	if (k < 0)
		return false;
	std::snprintf(src8, 9, "%s", sourceName(static_cast<int>(std::lround(valueOf(off, linkP(k, LK_SRC))))));
	std::snprintf(dst8, 9, "%s", dests()[static_cast<int>(std::lround(valueOf(off, linkP(k, LK_DST))))].name);
	amount = valueOf(off, linkP(k, LK_AMT));
	return true;
}
/// The link off (its four settings back to the init: no link).
inline bool linkDelete(float* off, int i) {
	const int k = linkAt(off, i);
	if (k < 0)
		return false;
	for (int f = 0; f < LK_COUNT; f++)
		off[linkP(k, f)] = 0.f;
	return true;
}

// --- GEN: the sounds of a bass ------------------------------------------------------------
/// The kinds of ONDE bass GEN draws (the machine maps its styles on them).
enum Flavour { FL_REESE, FL_NEURO, FL_ACID, FL_SUB, FL_GROWL, FL_ROLL, FL_COUNT };
constexpr const char* kFlavourNames[FL_COUNT] = {"REESE", "NEURO", "ACID", "SUB", "GROWL", "ROLL"};

/// A sound of flavour `fl` from `seed`, as offsets (`off`, P_COUNT), with the
/// levels of its mix (`lev`, L_COUNT, absolute: the NATIVE settings).
inline void gen(float* off, float* lev, uint32_t seed, int fl) {
	Rng r;
	r.seed(seed ^ (static_cast<uint32_t>(fl) << 20) ^ 0xBA55u);
	float v[P_COUNT];
	const float* d = bodyDefaults();
	for (int p = 0; p < P_COUNT; p++)
		v[p] = d[p];
	float l[L_COUNT] = {0.8f, 0.f, 0.f, 0.f, 0.f, 0.f};
	int nl = 0;
	auto link = [&](int src, int p, float amt, float curve = 0.f) {
		if (nl >= kLinks || destOf(p) <= 0)
			return;
		v[linkP(nl, LK_SRC)] = static_cast<float>(src);
		v[linkP(nl, LK_DST)] = static_cast<float>(destOf(p));
		v[linkP(nl, LK_AMT)] = clampf(amt, -1.f, 1.f);
		v[linkP(nl, LK_CURVE)] = curve;
		nl++;
	};
	auto pick = [&](std::initializer_list<int> list) { return static_cast<float>(*(list.begin() + r.pick(static_cast<int>(list.size())))); };
	// An LFO on the tempo: 1/4 .. 1/16 (the wobble of the bass).
	auto lfoBeat = [&](int i, std::initializer_list<int> shapes) {
		v[lfoP(i, LF_SHAPE)] = pick(shapes);
		v[lfoP(i, LF_MODE)] = static_cast<float>(r.uni() < 0.7f ? LM_TRIGBPM : LM_FREEBPM);
		v[lfoP(i, LF_RATE)] = static_cast<float>(6 + r.pick(6)) / static_cast<float>(kDivs - 1);  // 1/4 .. 1/16
	};
	switch (fl) {
		case FL_REESE:  // two saws detuned, the second an octave down or not, the beating slow
			v[oscP(0, OP_POS)] = r.in(0.45f, 0.55f);
			v[oscP(0, OP_UNISON)] = static_cast<float>(3 + r.pick(4));
			v[oscP(0, OP_DETUNE)] = r.in(0.2f, 0.4f);
			v[oscP(1, OP_TABLE)] = 0.f;
			v[oscP(1, OP_POS)] = r.in(0.45f, 0.6f);
			v[oscP(1, OP_OCT)] = static_cast<float>(r.uni() < 0.5f ? -1 : 0);
			v[oscP(1, OP_FINE)] = r.in(0.08f, 0.2f);
			v[oscP(1, OP_UNISON)] = static_cast<float>(1 + r.pick(3));
			l[L_OSC1] = r.in(0.6f, 0.8f);
			l[L_OSC2] = r.in(0.45f, 0.7f);
			v[lfoP(0, LF_RATE)] = r.in(0.15f, 0.35f);
			v[lfoP(0, LF_MODE)] = static_cast<float>(LM_FREE);
			link(SRC_LFO1, oscP(0, OP_DETUNE), r.in(0.08f, 0.2f));
			if (r.uni() < 0.5f) {
				v[oscP(0, OP_SPECT)] = static_cast<float>(S_DISPERSE);
				v[oscP(0, OP_SPECTAMT)] = r.in(0.1f, 0.4f);
			}
			break;
		case FL_NEURO:  // a growling table, FM from osc 3, the position wobbling on the tempo, a fold
			v[oscP(0, OP_TABLE)] = pick({4, 5, 6, 7, 15});  // GROWL METAL FM FM 3:1 GRIT
			v[oscP(0, OP_POS)] = r.in(0.2f, 0.6f);
			v[oscP(0, OP_WARP)] = pick({W_FM, W_PM, W_BEND, W_SYNC});
			v[oscP(0, OP_WARPAMT)] = r.in(0.15f, 0.45f);
			v[oscP(0, OP_UNISON)] = static_cast<float>(1 + r.pick(3));
			v[oscP(2, OP_TABLE)] = 0.f;  // the modulator of FM / PM: a sine of ANALOG
			v[oscP(2, OP_POS)] = 0.f;
			v[oscP(2, OP_OCT)] = static_cast<float>(r.pick(2));
			l[L_OSC1] = 0.8f;
			l[L_OSC3] = r.in(0.15f, 0.4f);
			l[L_FOLD] = r.uni() < 0.6f ? r.in(0.1f, 0.35f) : 0.f;
			lfoBeat(0, {SH_SINE, SH_TRI, SH_SAW, SH_SQUARE});
			link(SRC_LFO1, oscP(0, OP_POS), r.in(0.25f, 0.5f));
			link(SRC_LFO1, oscP(0, OP_WARPAMT), r.in(0.15f, 0.4f));
			if (r.uni() < 0.6f) {
				v[oscP(0, OP_SPECT)] = pick({S_FORMANT, S_VOCODE, S_SPECLP});
				v[oscP(0, OP_SPECTAMT)] = r.in(0.2f, 0.5f);
				link(SRC_LFO1, oscP(0, OP_SPECTAMT), r.in(-0.4f, 0.4f));
			}
			l[L_SUB] = r.in(0.2f, 0.45f);  // the low end kept clean under the growl
			break;
		case FL_ACID:  // one saw or square, SYNC opened by ENV 2 (an acid of now), VEL on the warp
			v[oscP(0, OP_POS)] = pick({50, 75}) / 100.f;
			v[oscP(0, OP_WARP)] = static_cast<float>(r.uni() < 0.6f ? W_SYNC : W_BEND);
			v[oscP(0, OP_WARPAMT)] = r.in(0.f, 0.15f);
			v[envP(1, 0)] = 0.f;
			v[envP(1, 1)] = r.in(0.3f, 0.5f);
			v[envP(1, 2)] = r.in(0.f, 0.2f);
			link(SRC_ENV2, oscP(0, OP_WARPAMT), r.in(0.3f, 0.6f));
			link(SRC_VEL, oscP(0, OP_WARPAMT), r.in(0.1f, 0.25f));
			l[L_OSC1] = 0.8f;
			if (r.uni() < 0.4f) {
				v[oscP(1, OP_POS)] = 0.75f;
				v[oscP(1, OP_OCT)] = 0.f;
				v[oscP(1, OP_FINE)] = r.in(-0.1f, 0.1f);
				l[L_OSC2] = r.in(0.2f, 0.4f);
			}
			break;
		case FL_SUB:  // round: a sine / triangle, the SUB under it, a hint of the second harmonic
			v[oscP(0, OP_POS)] = r.in(0.f, 0.22f);
			v[oscP(0, OP_UNISON)] = 1.f;
			l[L_OSC1] = r.in(0.6f, 0.8f);
			l[L_SUB] = r.in(0.3f, 0.6f);
			if (r.uni() < 0.5f) {
				v[oscP(1, OP_TABLE)] = 13.f;  // ORGAN: its drawbars
				v[oscP(1, OP_POS)] = r.in(0.f, 0.3f);
				v[oscP(1, OP_OCT)] = 0.f;
				l[L_OSC2] = r.in(0.1f, 0.25f);
			}
			break;
		case FL_GROWL:  // dubstep's mid: a vowel or a comb moving, folded, noise in it
			v[oscP(0, OP_TABLE)] = pick({2, 4, 14, 12});  // VOWELS GROWL COMB DIGITAL
			v[oscP(0, OP_POS)] = r.in(0.1f, 0.7f);
			v[oscP(0, OP_UNISON)] = static_cast<float>(2 + r.pick(4));
			v[oscP(0, OP_DETUNE)] = r.in(0.1f, 0.3f);
			v[oscP(0, OP_WARP)] = pick({W_MIRROR, W_QUANT, W_SQUEEZE});
			v[oscP(0, OP_WARPAMT)] = r.in(0.1f, 0.4f);
			v[oscP(1, OP_TABLE)] = pick({5, 15, 11});  // METAL GRIT FOLD
			v[oscP(1, OP_OCT)] = 0.f;
			v[oscP(1, OP_POS)] = r.in(0.f, 0.8f);
			l[L_OSC1] = 0.55f;  // the fold and the second table make it louder than the others: under them
			l[L_OSC2] = r.in(0.15f, 0.35f);
			l[L_NOISE] = r.uni() < 0.4f ? r.in(0.05f, 0.15f) : 0.f;
			l[L_FOLD] = r.in(0.15f, 0.45f);
			lfoBeat(0, {SH_SINE, SH_SQUARE, SH_SAW, SH_SH, SH_DRAWN});
			v[P_LFOSEED] = static_cast<float>(r.pick(256));
			link(SRC_LFO1, oscP(0, OP_POS), r.in(0.3f, 0.6f));
			link(SRC_LFO1, P_FOLD, r.in(0.1f, 0.3f));
			link(SRC_ENV2, oscP(0, OP_WARPAMT), r.in(0.1f, 0.3f));
			l[L_SUB] = r.in(0.25f, 0.5f);
			break;
		default:  // FL_ROLL: psy's rolling bass: one bright table, short, the position on the velocity
			v[oscP(0, OP_TABLE)] = pick({0, 1, 10});  // ANALOG PWM SYNC
			v[oscP(0, OP_POS)] = r.in(0.4f, 0.7f);
			v[oscP(0, OP_UNISON)] = 1.f;
			l[L_OSC1] = 0.8f;
			link(SRC_VEL, oscP(0, OP_POS), r.in(0.05f, 0.2f));
			link(SRC_ENV2, oscP(0, OP_POS), r.in(-0.2f, 0.2f));
			v[envP(1, 1)] = r.in(0.15f, 0.35f);
			v[envP(1, 2)] = 0.f;
			break;
	}
	for (int p = 0; p < P_COUNT; p++)
		off[p] = owned(p) || levelOf(p) >= 0 ? 0.f : offsetOf(p, v[p]);
	for (int k = 0; k < L_COUNT; k++)
		lev[k] = l[k];
}

/// GEN's chance of ONDE in a style (the machine's style names: RACINE's and
/// SPORE's are the same), with its two flavours (one drawn of the two). The
/// styles where the bass is a synthesizer's (reese, neuro, the full-on rolls,
/// the 808 subs of trap and drill, the techno acids); none where the bass is
/// an instrument (WALKING, DISCO, FUNK, REGGAE, SWING, BOOMBAP), a 303 always
/// (MENTAL, ACIDCORE), a log drum (AMAPIANO) or the kick itself (KICKBASS, HARDSTYL).
struct StyleOnde {
	const char* style;
	float chance;
	int fl1, fl2;
};
constexpr StyleOnde kStyleOnde[] = {
	{"REESE", 0.4f, FL_REESE, FL_NEURO}, {"DNB", 0.35f, FL_REESE, FL_NEURO}, {"DUBSTEP", 0.4f, FL_GROWL, FL_NEURO},
	{"DARKPSY", 0.3f, FL_NEURO, FL_ROLL}, {"PSYFULL", 0.3f, FL_ROLL, FL_NEURO}, {"ROLLING", 0.25f, FL_ROLL, FL_REESE},
	{"GOA", 0.25f, FL_ROLL, FL_ACID}, {"HITECH", 0.25f, FL_ROLL, FL_NEURO}, {"FOREST", 0.25f, FL_ROLL, FL_REESE},
	{"PSYCHILL", 0.2f, FL_ROLL, FL_SUB}, {"TRANCE", 0.25f, FL_ROLL, FL_ACID}, {"BREAKS", 0.25f, FL_REESE, FL_GROWL},
	{"TRAP", 0.25f, FL_SUB, FL_GROWL}, {"DRILL", 0.3f, FL_SUB, FL_REESE}, {"PHONK", 0.25f, FL_SUB, FL_GROWL},
	{"GARAGE", 0.2f, FL_SUB, FL_REESE}, {"UKFUNKY", 0.15f, FL_SUB, FL_ACID}, {"DUB", 0.15f, FL_SUB, FL_SUB},
	{"TECHNO", 0.2f, FL_ACID, FL_ROLL}, {"ELECTRO", 0.2f, FL_ACID, FL_SUB}, {"EBM", 0.2f, FL_ACID, FL_GROWL},
	{"SYNTH", 0.25f, FL_ACID, FL_REESE}, {"ACID", 0.1f, FL_ACID, FL_ACID}, {"TRIBACID", 0.1f, FL_ACID, FL_GROWL},
	{"TEKNO", 0.2f, FL_GROWL, FL_ACID}, {"HARDTEK", 0.2f, FL_GROWL, FL_ROLL}, {"HARDCORE", 0.2f, FL_GROWL, FL_NEURO},
	{"HARDTECH", 0.2f, FL_GROWL, FL_ACID}, {"MINIMAL", 0.15f, FL_SUB, FL_ACID}, {"HOUSE", 0.15f, FL_SUB, FL_ACID},
	{"AFROHOUS", 0.1f, FL_SUB, FL_SUB}, {"GQOM", 0.15f, FL_SUB, FL_GROWL}, {"BAILE", 0.15f, FL_SUB, FL_GROWL},
	{"AMBIENT", 0.15f, FL_SUB, FL_REESE}, {"DOWNTMPO", 0.15f, FL_SUB, FL_REESE}, {"FREE", 0.25f, -1, -1},
};
/// (law 2 of the machine's draws) Does GEN draw ONDE for a sound of `style`
/// (its name), and which flavour: dice of their own (a hash of the seed), so
/// that the rest of the draw is the same with or without ONDE.
inline bool styleDraw(const char* style, uint32_t seed, int& flavour) {
	if (!style)
		return false;
	for (const StyleOnde& so : kStyleOnde)
		if (!std::strcmp(style, so.style)) {
			uint32_t h = 2166136261u;  // the style in the dice too (FNV-1a of its name): a seed is not ONDE in every style
			for (const char* c = style; *c; c++)
				h = (h ^ static_cast<uint8_t>(*c)) * 16777619u;
			Rng r;
			r.seed(seed ^ 0x0DEBA55u ^ h);
			r.next();
			if (r.uni() >= so.chance)
				return false;
			const float pick = r.uni();
			flavour = so.fl1 < 0 ? static_cast<int>(pick * FL_COUNT) % FL_COUNT : pick < 0.6f ? so.fl1 : so.fl2;
			return true;
		}
	return false;
}

/// MUTATE: the sound moved a little (`amount` 0..1), its links' sources kept,
/// what is off stays off; offsets in place. The levels are the machine's NATIVE (its MUTATE).
inline void mutate(float* off, uint32_t seed, float amount) {
	Rng r;
	r.seed(seed ^ 0x0BA55u);
	amount = clamp01(amount);
	float was[P_COUNT];  // (inserts6) for holdVibrato
	valuesOf(off, was);
	const ParamDef* d = params();
	for (int p = 0; p < P_COUNT; p++) {
		if (owned(p) || levelOf(p) >= 0 || keptParam(p))
			continue;
		const float x = valueOf(off, p);
		if (d[p].stepped) {
			const bool kind = p < P_SUBLVL && (p % OP_COUNT == OP_TABLE || p % OP_COUNT == OP_WARP || p % OP_COUNT == OP_SPECT);
			if (kind && r.uni() < 0.1f * amount) {
				float y = x + (r.uni() < 0.5f ? -1.f : 1.f);
				if (p % OP_COUNT == OP_TABLE && x < kTableDrawnAt && y >= kTableDrawnAt)
					y = static_cast<float>(kTableDrawnAt - 1);  // (lot2012 atelier3) as before DRAWN
				off[p] = offsetOf(p, y);
			}
			continue;
		}
		if (p >= P_LINKS && (p - P_LINKS) % LK_COUNT != LK_AMT)
			continue;  // a link's destination and curve stay
		if (p >= P_LINKS && valueOf(off, p - LK_AMT + LK_SRC) == static_cast<float>(SRC_OFF))
			continue;
		if (p >= P_OFOLD && p < P_FOLD && (p - P_OFOLD) % 2 == 0 && x < 0.001f)
			continue;  // a fold off stays off
		off[p] = offsetOf(p, x + r.bi() * amount * 0.2f * (d[p].hi - d[p].lo));
	}
	float now[P_COUNT];
	valuesOf(off, now);
	holdVibrato(was, now);
	for (int i = 0; i < kLinks; i++)
		if (std::fabs(now[linkP(i, LK_AMT)] - valueOf(off, linkP(i, LK_AMT))) > 0.f)
			off[linkP(i, LK_AMT)] = offsetOf(linkP(i, LK_AMT), now[linkP(i, LK_AMT)]);
}
/// (inserts6) MATRIX, Delete: link `i` of the offsets deleted (onde::deleteLink); how many went.
inline int deleteLinkOf(float* off, int i) {
	float v[P_COUNT];
	valuesOf(off, v);
	const int n = deleteLink(v, i);
	for (int k = 0; n && k < kLinks; k++) {
		for (int j = 0; j < LK_COUNT; j++)
			if (linkEmpty(v, k))
				off[linkP(k, j)] = offsetOf(linkP(k, j), 0.f);
		if (linkEmpty(v, k))
			off[P_LINKAUX + k] = offsetOf(P_LINKAUX + k, 0.f);
	}
	return n;
}

// --- the patch: "oda12=0.25000 oka125=ONDE.VLFO1" ------------------------------------------
/// Writes the offsets of sound `snd` ('a' / 'b') that are not 0 after `out + n`.
inline int write(const float* off, char snd, char* out, size_t size, int n) {
	for (int p = 0; p < P_COUNT && n > 0 && static_cast<size_t>(n) < size; p++) {
		if (off[p] == 0.f)
			continue;
		if (linkSource(p)) {
			const int src = static_cast<int>(std::lround(valueOf(off, p)));
			if (src > SRC_OFF && src < SRC_COUNT)
				n += std::snprintf(out + n, size - static_cast<size_t>(n), " ok%c%d=%s", snd, p, sourceKey(src));
		}
		else
			n += std::snprintf(out + n, size - static_cast<size_t>(n), " od%c%d=%.5f", snd, p, off[p]);
	}
	return n;
}
/// Reads a token ("oda12" / "okb125", `val` what follows '='); false: not ONDE's.
inline bool read(const char* tok, const char* val, float* offA, float* offB) {
	if (tok[0] != 'o' || (tok[1] != 'd' && tok[1] != 'k') || (tok[2] != 'a' && tok[2] != 'b') || tok[3] < '0' || tok[3] > '9')
		return false;
	const int p = std::atoi(tok + 3);
	float* off = tok[2] == 'b' ? offB : offA;
	if (p < 0 || p >= P_COUNT || owned(p))
		return true;
	if (tok[1] == 'k') {
		if (!linkSource(p))
			return true;
		const int src = sourceOfKey(val);  // a key of a later build: the link off
		off[p] = offsetOf(p, static_cast<float>(src < 0 ? SRC_OFF : src));
		return true;
	}
	if (linkSource(p))
		return true;  // a source is written by its key only
	const float x = static_cast<float>(std::atof(val));
	if (std::isfinite(x))
		off[p] = offsetOf(p, bodyDefaults()[p] + x);
	return true;
}

}  // namespace bass
}  // namespace onde
