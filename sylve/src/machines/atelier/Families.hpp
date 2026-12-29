#pragma once
// (lot8) THE FOURTEEN FAMILIES MORE OF ATELIER'S GEN: one-shots, trippy sounds, movements.
//
// The ten of before are ONDE's roles (Engine::gen) coloured by the style; they stay as they
// were, to the bit. These are ATELIER's own: each family has five to seven recipes, a
// recipe is the whole instrument (what makes the sound, its envelopes, what moves it) with
// its values drawn in ranges, the style then puts its colour on it (cutoff, drive, width,
// one of its tables, one of its effects). The names and the groups: Atelier.hpp
// (kFamilyNames, kFamilyGroups).
//   ONE SHOT  a tap plays all of it: no sustain, the release as long as the decay
//   TRIPPY    held or in rhythm
//   MOTION    held: RISER and FALLER run over their bars once and stay there (an LFO in
//             time, 1SH BPM), PULSE makes a rhythm of one held note, DRONE lasts
// Their notes (GEN of notes, ATELIER and LISIERE): line(), at the end.
// Pure C++17, nothing allocated; needs Atelier.hpp (Dice, Family, Styles.hpp) and Lines.hpp.
#include "Lines.hpp"

#include <initializer_list>

namespace atelier {
namespace fams {
using namespace onde;
using namespace sty;  // the tables by name (T_*)

constexpr int kNew = kFamilies - onde::R_COUNT;
constexpr int kMost = 7;  // recipes a family at most
struct Info {
	int recipes;
	const char* name[kMost];     // 8 characters at most (GEN's line)
	const char* const* effects;  // the effects of the family (core::Insert's keys), ended by nullptr
	float effectChance;
};
inline const Info& info(int fam) {
	static const char* const kZap[] = {"SYNCDLY", "RE201", "DUBECHO", "TARECHO", "BISCUIT", "PHASER", "SPRING", "TRIECHO", nullptr};
	static const char* const kPerc[] = {"PLATE", "SPRING", "DELAY2", "BITSEQ", "TAPE", "ROOM250", "CLIP", "SYNCDLY", nullptr};
	static const char* const kHit[] = {"LEX224", "PLATE", "ROOM250", "BLACKHL", "CONVOLVE", "MBDRIVE", "NONLIN", "ERBE", nullptr};
	static const char* const kStab[] = {"DUBECHO", "SYNCDLY", "RE201", "CLIP", "JUNO", "PLATE", "ECHOREC", "FILTER", nullptr};
	static const char* const kWhoosh[] = {"FLANGER", "ERBE", "PLATE", "PHASER", "FLYBY", "LEX224", "ADT", nullptr};
	static const char* const kGlitch[] = {"GLITCH", "SHUFFLE", "MICROLP", "CRUSH", "CODEC", "BITSEQ", "BISCUIT", "REEL", "REPEAT", "RINGMOD", "GRAINS", nullptr};
	static const char* const kBubble[] = {"SYNCDLY", "TARECHO", "PHASER", "GRAINDLY", "MIST", "COMB", "TRIECHO", "ECHOREC", nullptr};
	static const char* const kTrippy[] = {"PHASER", "DUOSHIFT", "SHIMMER", "MIST", "GRAINDLY", "REVDLY", "LESLIE", "FLANGER", "MEMDRIFT", "ECHOPHN", "PANHARM", "BODE", nullptr};
	static const char* const kAlien[] = {"RINGMOD", "BODE", "VOWEL", "SPACEST", "CODEC", "GRAINS", "PITCH", "MIST", nullptr};
	static const char* const kSiren[] = {"DUBECHO", "RE201", "SPRING", "ECHOREC", "TAPE", "PHASER", "DELAY2", nullptr};
	static const char* const kTravel[] = {"FLANGER", "PHASER", "PLATE", "ERBE", "LEX224", "BITSEQ", "WIDTH", "SHIMMER", nullptr};
	static const char* const kPulse[] = {"SYNCDLY", "PHASER", "MURF", "TREMOLO", "CLIP", "JUNO", "FILTER", "GRISTLE", nullptr};
	static const char* const kDrone[] = {"BLACKHL", "SHIMMER", "SPACEST", "PHASER", "MIST", "LEX224", "SPECTRAL", "MEMDRIFT", nullptr};
	static const Info k[kNew] = {
		{6, {"LASER", "PEW", "CHIRP", "SQUELCH", "RICOCHET", "SYNC"}, kZap, 0.8f},                          // ZAP
		{7, {"BLIP", "TOM", "WOOD", "METAL", "GLASS", "SHAKER", "KNOCK"}, kPerc, 0.65f},                     // PERC
		{6, {"BOOM", "IMPACT", "BRAAM", "ORCHHIT", "SUBDROP", "THUNDER"}, kHit, 0.95f},                      // HIT
		{7, {"RAVE", "DUB", "HOUSE", "SUPER", "VOX", "GLASS", "REVERSE"}, kStab, 0.85f},                     // STAB
		{5, {"PASS", "SUCK", "WIND", "JET", "SPIN"}, kWhoosh, 0.9f},                                        // WHOOSH
		{7, {"STUTTER", "DATA", "MODEM", "BROKEN", "REWIND", "SKIP", "BITS"}, kGlitch, 0.85f},               // GLITCH
		{6, {"DRIP", "BOIL", "LIQUID", "SQUISH", "FROG", "SONAR"}, kBubble, 0.85f},                          // BUBBLE
		{7, {"SHEPARD", "MELT", "SWIRL", "MORPH", "SITAR", "KALEIDO", "VORTEX"}, kTrippy, 0.95f},            // TRIPPY
		{6, {"ROBOT", "TALK", "GHOST", "INSECT", "BEAST", "HIVE"}, kAlien, 0.85f},                           // ALIEN
		{5, {"DUB", "WAIL", "ALARM", "UFO", "RAYGUN"}, kSiren, 0.95f},                                       // SIREN
		{6, {"NOISE", "SAWS", "SHEPARD", "ROLL", "TONE", "SWARM"}, kTravel, 0.85f},                          // RISER
		{7, {"NOISE", "SAWS", "SHEPARD", "ROLL", "DIVE", "SWARM", "TAPESTOP"}, kTravel, 0.85f},              // FALLER
		{7, {"GATE", "PUMP", "OCTAVES", "WOBBLE", "ACID", "POLY", "STEPS"}, kPulse, 0.8f},                   // PULSE
		{6, {"TANPURA", "ENGINE", "SPACE", "THROAT", "DEEPSEA", "BOWL"}, kDrone, 0.95f},                     // DRONE
	};
	return k[fam - onde::R_COUNT < 0 || fam >= kFamilies ? 0 : fam - onde::R_COUNT];
}
inline bool own(int fam) { return fam >= onde::R_COUNT && fam < kFamilies; }
/// RISER, FALLER: over their bars once.
inline bool travels(int fam) { return fam == FAM_RISER || fam == FAM_FALLER; }
/// The recipe the seed draws in `fam`, from dice of its own.
inline int recipeOf(int fam, uint32_t sd) {
	Dice d(sd ^ 0x3EC19E0Fu ^ (static_cast<uint32_t>(fam) << 9));
	return d.below(info(fam).recipes);
}

enum Div { D_8BARS, D_4BARS, D_2BARS, D_BAR, D_2, D_4D, D_4, D_4T, D_8D, D_8, D_8T, D_16, D_16T, D_32 };  // ONDE's kDivNames
/// How long a RISER or a FALLER runs (a division of ONDE's), from dice of its own: the GEN of
/// notes asks it too, for a line as long. `len` -1..1: GEN's LENGTH, two divisions either way.
inline int travelDiv(int fam, uint32_t sd, float len) {
	Dice d(sd ^ 0x7A3E11D5u);
	const float u = d.uni();
	int k = fam == FAM_RISER ? (u < 0.45f ? D_2BARS : u < 0.75f ? D_BAR : D_4BARS) : (u < 0.45f ? D_BAR : u < 0.8f ? D_2BARS : D_2);
	k -= static_cast<int>(std::lround(2.f * len));
	return k < D_8BARS ? D_8BARS : (k > D_2 ? D_2 : k);
}

// The knobs of ONDE from seconds, hertz, divisions.
inline float secKnob(float s) { return clamp01(std::cbrt(std::max(0.f, s - 0.001f) * 0.1f)); }
inline float hzKnob(float hz) { return clamp01(std::log2(hz / 0.02f) / 9.9657843f); }
inline float cutKnob(float hz) { return clamp01(std::log2(hz / 20.f) / 9.9657843f); }
inline float divKnob(int div) { return static_cast<float>(div) / static_cast<float>(kDivs - 1); }

/// A sound put together from nothing: ONDE's params `v` at their defaults, no link.
struct Kit {
	float* v;
	Dice& d;
	float in(float a, float b) { return a + (b - a) * d.uni(); }
	int any(std::initializer_list<int> l) { return *(l.begin() + d.below(static_cast<int>(l.size()))); }
	bool chance(float p) { return d.chance(p); }
	static float tableAt(int t) { return static_cast<float>(t >= kMore ? kTableMoreAt + (t - kMore) : t); }
	static int circuit(int c) { return F_MODEL + c; }
	void osc(int k, int t, float pos, float level, int oct = 0, int semi = 0) {
		v[oscP(k, OP_TABLE)] = tableAt(t);
		v[oscP(k, OP_POS)] = clamp01(pos);
		v[oscP(k, OP_LEVEL)] = clamp01(level);
		v[oscP(k, OP_OCT)] = static_cast<float>(oct);
		v[oscP(k, OP_SEMI)] = static_cast<float>(semi);
	}
	void uni(int k, int n, float det, int mode = UM_SPREAD) {
		v[oscP(k, OP_UNISON)] = static_cast<float>(n);
		v[oscP(k, OP_DETUNE)] = det;
		v[P_UNIMODE + k] = static_cast<float>(mode);
	}
	void warp(int k, int w, float a) { v[oscP(k, OP_WARP)] = static_cast<float>(w), v[oscP(k, OP_WARPAMT)] = clamp01(a); }
	void spect(int k, int s, float a) { v[oscP(k, OP_SPECT)] = static_cast<float>(s), v[oscP(k, OP_SPECTAMT)] = clamp01(a); }
	void filt(int f, int type, float hz, float reso, float env = 0.f, float drive = 0.f, float track = 0.5f) {
		v[filtP(f, FP_TYPE)] = static_cast<float>(type);
		v[filtP(f, FP_CUTOFF)] = cutKnob(hz);
		v[filtP(f, FP_RESO)] = clamp01(reso);
		v[filtP(f, FP_ENVAMT)] = env;
		v[filtP(f, FP_DRIVE)] = drive;
		v[filtP(f, FP_KEYTRK)] = track;
	}
	/// Seconds; `crv` > 0: fast then slow (a string), < 0: slow then fast.
	void env(int e, float a, float dc, float s, float r, float crv = 0.5f) {
		v[envP(e, 0)] = secKnob(a);
		v[envP(e, 1)] = secKnob(dc);
		v[envP(e, 2)] = s;
		v[envP(e, 3)] = secKnob(r);
		v[crvP(e)] = crv;
	}
	/// A one-shot of `dc` seconds: a tap plays it whole; every oscillator from its first sample (the attack always the same).
	void shot(float dc, float crv = 0.5f, float a = 0.001f) {
		env(0, a, dc, 0.f, dc, crv);
		for (int k = 0; k < kOsc; k++)
			v[oscP(k, OP_PHASE)] = 0.f;
	}
	/// A one-shot of `t` seconds that swells: LFO 1, once, carries its level (`shape` SH_SAW: up to the
	/// cut, SH_TRI: up and down). A tap plays it whole too: an attack would stop at the release.
	void swell(int shape, float t) {
		shot(t, -1.f);
		lfo(0, shape, 1.f / t, LM_ONESHOT);
		swing(SRC_LFO1, 1.f);
	}
	void held(float a, float r, float s = 1.f) { env(0, a, 0.6f, s, r); }
	void noise(float level, int type, float color) {
		v[P_NOISE] = level;
		v[P_NOISETYPE] = static_cast<float>(type);
		v[P_NOISECOLOR] = color;
	}
	void lfo(int l, int shape, float hz, int mode = LM_RETRIG) {
		v[lfoP(l, LF_SHAPE)] = static_cast<float>(shape);
		v[lfoP(l, LF_RATE)] = hzKnob(hz);
		v[lfoP(l, LF_MODE)] = static_cast<float>(mode);
		v[lfoP(l, LF_FADE)] = 0.f;
	}
	void beat(int l, int shape, int div, int mode = LM_TRIGBPM) {
		lfo(l, shape, 1.f, mode);
		v[lfoP(l, LF_RATE)] = divKnob(div);
	}
	void link(int src, int p, float amt, float curve = 0.f, int aux = SRC_OFF) {
		if (destOf(p) <= 0 || std::fabs(amt) < 1e-5f)
			return;
		for (int i = 0; i < kLinks; i++)
			if (static_cast<int>(v[linkP(i, LK_SRC)]) == SRC_OFF) {
				v[linkP(i, LK_SRC)] = static_cast<float>(src);
				v[linkP(i, LK_DST)] = static_cast<float>(destOf(p));
				v[linkP(i, LK_AMT)] = clampf(amt, -1.f, 1.f);
				v[linkP(i, LK_CURVE)] = curve;
				v[P_LINKAUX + i] = static_cast<float>(aux);
				return;
			}
	}
	/// `semis` on the pitch at the top of `src` (a link holds 24: as many as it takes).
	void pitch(int src, float semis, float curve = 0.f) {
		for (int turn = 0; turn < 4 && std::fabs(semis) > 0.004f; turn++) {
			const float s = clampf(semis, -24.f, 24.f);
			link(src, kPitch, s / 24.f, curve);
			semis -= s;
		}
	}
	/// The cutoff of filter `f` moved by `oct` octaves at the top of `src`.
	void sweep(int src, float oct, int f = 0) { link(src, filtP(f, FP_CUTOFF), 0.1f * oct); }
	/// All that sounds between its level and `depth` of it gone, by `src` (-1..1; `depth` < 0: gone at its top).
	void swing(int src, float depth) {
		for (int p : {oscP(0, OP_LEVEL), oscP(1, OP_LEVEL), oscP(2, OP_LEVEL), static_cast<int>(P_SUBLVL), static_cast<int>(P_NOISE)}) {
			if (v[p] < 0.01f)
				continue;
			const float h = 0.5f * std::fabs(depth) * v[p];
			v[p] -= h;
			link(src, p, depth < 0.f ? -h : h);
		}
	}
	/// Three notes on one key; no major third (it would fight a minor scale).
	void chord(int t, float pos, float level, int n, float det) {
		static const int8_t kShapes[6][2] = {{3, 7}, {7, 10}, {3, 10}, {5, 10}, {7, 12}, {5, 12}};
		const int8_t* s = kShapes[d.below(6)];
		for (int k = 0; k < kOsc; k++) {
			osc(k, t, pos, k ? 0.85f * level : level, 0, k ? s[k - 1] : 0);
			uni(k, n, det);
			v[oscP(k, OP_PAN)] = k == 0 ? 0.f : (k == 1 ? -0.25f : 0.25f);
		}
	}
	/// An endless climb or fall: three octaves that move by one together, the lowest coming in as the highest goes.
	void shepard(int l, int t, float pos) {
		for (int k = 0; k < kOsc; k++)
			osc(k, t, pos, k == 1 ? 0.6f : 0.3f, k - 1, 6);
		pitch(lfoSource(l), 6.f);
		link(lfoSource(l), oscP(0, OP_LEVEL), 0.3f);
		link(lfoSource(l), oscP(2, OP_LEVEL), -0.3f);
	}
};

// --- ONE SHOT -------------------------------------------------------------------------------
inline void zap(Kit& k, int rc) {
	const float dc = k.in(0.12f, 0.42f);
	k.filt(0, F_LP12, 9000.f, 0.1f);
	switch (rc) {
		case 0:  // LASER: a pure wave that falls
			k.osc(0, T_ANALOG, 0.25f * static_cast<float>(k.any({0, 0, 1, 3})), 0.85f);
			k.env(2, 0.001f, dc * k.in(0.4f, 0.9f), 0.f, dc, k.in(0.1f, 0.8f));
			k.pitch(SRC_ENV3, k.in(28.f, 62.f));
			break;
		case 1:  // PEW: a bell-like FM, its brightness and its pitch fall together
			k.osc(0, T_ANALOG, 0.f, 0.45f, k.any({0, 0, 1}), k.any({0, 5, 7}));
			k.osc(1, T_ANALOG, 0.f, 0.85f);
			k.warp(1, W_FM, 0.15f);
			k.env(2, 0.001f, dc * k.in(0.35f, 0.8f), 0.f, dc, k.in(0.2f, 0.7f));
			k.link(SRC_ENV3, oscP(1, OP_WARPAMT), k.in(0.3f, 0.7f));
			k.pitch(SRC_ENV3, k.in(14.f, 40.f));
			break;
		case 2:  // CHIRP: from under up to the note
			k.osc(0, T_ANALOG, k.in(0.f, 0.25f), 0.85f, k.any({0, 1}));
			k.env(2, 0.001f, dc * k.in(0.5f, 1.f), 0.f, dc, k.in(-0.4f, 0.4f));
			k.pitch(SRC_ENV3, -k.in(16.f, 40.f));
			break;
		case 3:  // SQUELCH: the resonance shut at once
			k.osc(0, k.any({T_ANALOG, T_ACID}), 0.5f, 0.85f, -1);
			k.filt(0, k.any({F_DIODE, Kit::circuit(0), Kit::circuit(2)}), k.in(180.f, 420.f), k.in(0.72f, 0.9f), k.in(0.7f, 1.f), k.in(0.1f, 0.5f));
			k.env(1, 0.001f, dc * k.in(0.4f, 0.9f), 0.f, dc, k.in(0.2f, 0.8f));
			k.env(2, 0.001f, 0.06f, 0.f, 0.06f);
			k.pitch(SRC_ENV3, k.in(0.f, 14.f));
			break;
		case 4:  // RICOCHET: the same fall again and again, slower and slower
			k.osc(0, T_ANALOG, k.in(0.f, 0.5f), 0.85f, 1);
			k.lfo(0, SH_RAMP, k.in(5.f, 9.f));
			k.pitch(SRC_LFO1, k.in(9.f, 20.f));
			k.env(2, 0.001f, dc * 2.f, 0.f, dc * 2.f, 0.f);
			k.link(SRC_ENV3, lfoP(0, LF_RATE), k.in(0.05f, 0.14f));
			k.shot(dc * 2.f, 0.4f);
			return;
		default:  // SYNC: the slave falls, the note stays
			k.osc(0, k.any({T_SYNC, T_ANALOG}), 0.5f, 0.85f, k.any({-1, 0}));
			k.warp(0, W_SYNC, 0.05f);
			k.env(2, 0.001f, dc * k.in(0.6f, 1.f), 0.f, dc, k.in(0.f, 0.6f));
			k.link(SRC_ENV3, oscP(0, OP_WARPAMT), k.in(0.5f, 0.95f));
			k.pitch(SRC_ENV3, static_cast<float>(k.any({0, 0, 7, 12})));
			break;
	}
	k.shot(dc, k.in(0.1f, 0.6f));
}

inline void perc(Kit& k, int rc) {
	float dc = 0.1f;
	k.filt(0, F_OFF, 9000.f, 0.f);
	switch (rc) {
		case 0:  // BLIP
			dc = k.in(0.04f, 0.13f);
			k.osc(0, T_ANALOG, k.in(0.f, 0.3f), 0.85f, k.any({0, 1}));
			k.env(2, 0.001f, 0.012f, 0.f, 0.012f);
			k.pitch(SRC_ENV3, k.in(5.f, 24.f));
			break;
		case 1:  // TOM: a skin
			dc = k.in(0.2f, 0.55f);
			k.osc(0, T_ANALOG, k.in(0.f, 0.15f), 0.9f, -1);
			k.env(2, 0.001f, k.in(0.05f, 0.14f), 0.f, 0.1f);
			k.pitch(SRC_ENV3, k.in(9.f, 24.f));
			k.noise(0.f, 1, 0.7f);
			k.link(SRC_ENV3, P_NOISE, k.in(0.2f, 0.5f));
			break;
		case 2:  // WOOD: a short block in a narrow band
			dc = k.in(0.05f, 0.14f);
			k.osc(0, k.any({T_BARS, T_PLUCK, T_COMB}), k.in(0.2f, 0.6f), 0.9f, k.any({0, 1}));
			k.filt(0, F_BP12, k.in(700.f, 1900.f), k.in(0.4f, 0.75f), 0.15f, 0.2f, 1.f);
			k.env(1, 0.001f, 0.03f, 0.f, 0.03f);
			break;
		case 3:  // METAL: partials off the harmonics
			dc = k.in(0.08f, 0.7f);
			k.osc(0, k.any({T_METAL, T_GONG, T_FMBELL}), k.in(0.2f, 0.8f), 0.8f, k.any({0, 1}));
			k.spect(0, S_INHARM, k.in(0.2f, 0.8f));
			k.osc(1, k.any({T_METAL, T_DIGITAL}), k.in(0.2f, 0.8f), 0.4f, 1, k.any({-5, 1, 6, 8, 11}));
			k.warp(1, W_RM, k.in(0.5f, 1.f));
			k.filt(0, F_HP12, k.in(250.f, 900.f), 0.2f);
			break;
		case 4:  // GLASS
			dc = k.in(0.2f, 0.9f);
			k.osc(0, k.any({T_GLASS, T_BELLS, T_FMBELL}), k.in(0.1f, 0.6f), 0.85f, k.any({0, 1}));
			k.spect(0, S_STRETCH, k.in(0.1f, 0.5f));
			k.env(1, 0.001f, dc * 0.3f, 0.f, dc);
			k.link(SRC_ENV2, oscP(0, OP_POS), k.in(0.2f, 0.4f));
			break;
		case 5:  // SHAKER: breath, no note
			dc = k.in(0.03f, 0.13f);
			k.noise(0.9f, k.any({0, 0, 7, 3}), 0.9f);
			k.osc(0, T_NOISE, k.in(0.f, 1.f), 0.15f, 2);
			k.filt(0, k.any({F_HP12, F_BP12}), k.in(2500.f, 6500.f), k.in(0.1f, 0.5f), 0.f, 0.f, 0.3f);
			k.shot(dc, 0.4f, k.in(0.001f, 0.018f));
			return;
		default:  // KNOCK: a log drum's body, struck by FM
			dc = k.in(0.14f, 0.4f);
			k.osc(0, T_ANALOG, 0.f, 0.3f, 1, k.any({0, 2, 7}));
			k.osc(1, T_ANALOG, 0.f, 0.9f, -1);
			k.warp(1, W_FM, 0.05f);
			k.env(2, 0.001f, k.in(0.025f, 0.08f), 0.f, 0.08f);
			k.link(SRC_ENV3, oscP(1, OP_WARPAMT), k.in(0.3f, 0.8f));
			k.link(SRC_ENV3, oscP(0, OP_LEVEL), 0.3f);
			k.pitch(SRC_ENV3, k.in(3.f, 14.f));
			k.filt(0, F_LP12, k.in(1500.f, 5000.f), 0.1f);
			break;
	}
	k.shot(dc, k.in(0.2f, 0.7f));
}

inline void hit(Kit& k, int rc) {
	float dc = 1.f, crv = 0.5f;
	switch (rc) {
		case 0:  // BOOM: a kick's big sister and its dust
			dc = k.in(1.f, 2.6f);
			k.osc(0, T_ANALOG, k.in(0.f, 0.15f), 0.95f, -2);
			k.env(2, 0.001f, k.in(0.08f, 0.28f), 0.f, 0.2f);
			k.pitch(SRC_ENV3, k.in(18.f, 34.f));
			k.env(3, 0.001f, k.in(0.2f, 0.7f), 0.f, 0.5f);
			k.noise(0.f, 1, 0.8f);
			k.link(SRC_ENV4, P_NOISE, k.in(0.4f, 0.8f));
			k.filt(0, F_LP12, k.in(300.f, 800.f), 0.1f, k.in(0.3f, 0.6f), k.in(0.2f, 0.6f));
			k.env(1, 0.001f, 0.35f, 0.f, 0.35f);
			break;
		case 1:  // IMPACT: iron and dust
			dc = k.in(0.6f, 1.7f);
			k.osc(0, k.any({T_METAL, T_GONG, T_GRIT}), k.in(0.2f, 0.7f), 0.6f, -2);
			k.spect(0, S_INHARM, k.in(0.2f, 0.7f));
			k.osc(1, T_ANALOG, 0.f, 0.8f, -2);
			k.noise(k.in(0.4f, 0.8f), 0, 0.8f);
			k.env(2, 0.001f, 0.12f, 0.f, 0.12f);
			k.pitch(SRC_ENV3, k.in(7.f, 19.f));
			k.filt(0, F_LADDER, k.in(200.f, 600.f), 0.15f, k.in(0.55f, 0.85f), k.in(0.3f, 0.7f));
			k.env(1, 0.001f, dc * k.in(0.3f, 0.6f), 0.f, dc);
			break;
		case 2:  // BRAAM: the horns of a film
			dc = k.in(1.8f, 3.6f);
			k.osc(0, k.any({T_REESE, T_HOOVER, T_SAWOCT}), 0.5f, 0.75f, -2);
			k.uni(0, 5, k.in(0.2f, 0.4f));
			k.osc(1, k.any({T_ANALOG, T_GROWL}), 0.5f, 0.5f, -1, k.any({0, 0, 7}));
			k.uni(1, 4, k.in(0.15f, 0.35f));
			k.v[P_SUBLVL] = k.in(0.2f, 0.5f);
			k.filt(0, k.any({F_LADDER, Kit::circuit(1), Kit::circuit(3)}), k.in(250.f, 600.f), k.in(0.1f, 0.35f), k.in(0.35f, 0.6f), k.in(0.3f, 0.7f));
			k.env(1, k.in(0.02f, 0.12f), dc * 0.6f, 0.f, dc);
			crv = 0.f;
			break;
		case 3:  // ORCHHIT: everyone at once
			dc = k.in(0.35f, 0.85f);
			k.chord(k.any({T_STRINGS, T_SAWOCT, T_ANALOG}), 0.5f, 0.6f, 4, k.in(0.15f, 0.3f));
			k.v[oscP(0, OP_OCT)] = -1.f;
			k.env(2, 0.001f, 0.05f, 0.f, 0.05f);
			k.noise(0.f, 1, 0.9f);
			k.link(SRC_ENV3, P_NOISE, k.in(0.2f, 0.5f));
			k.filt(0, F_LP12, k.in(900.f, 2200.f), 0.1f, k.in(0.25f, 0.5f));
			k.env(1, 0.002f, dc * 0.7f, 0.f, dc);
			break;
		case 4:  // SUBDROP: from the note two octaves down, all along
			dc = k.in(1.3f, 2.8f);
			k.osc(0, T_ANALOG, k.in(0.f, 0.3f), 0.95f, -2);
			k.env(2, 0.001f, dc * 0.85f, 0.f, dc, k.in(-0.2f, 0.4f));
			k.pitch(SRC_ENV3, k.in(18.f, 30.f));
			k.filt(0, F_LP12, k.in(500.f, 2000.f), 0.1f, 0.f, k.in(0.1f, 0.6f));
			crv = -0.2f;
			break;
		default:  // THUNDER: the roll after it
			dc = k.in(2.2f, 4.2f);
			k.noise(0.75f, k.any({1, 4}), 0.8f);
			k.osc(0, T_GONG, k.in(0.f, 0.5f), 0.4f, -2);
			k.osc(1, T_ANALOG, 0.f, 0.6f, -2);
			k.filt(0, F_LP12, k.in(250.f, 600.f), 0.2f, k.in(0.4f, 0.7f), 0.2f);
			k.env(1, 0.001f, 0.5f, 0.f, 0.5f);
			k.v[P_RNDRATE] = k.in(0.6f, 0.8f);
			k.v[P_RNDSMOOTH] = 0.4f;
			k.link(SRC_RANDOM, P_NOISE, k.in(0.2f, 0.4f));
			k.sweep(SRC_RANDOM, k.in(0.8f, 1.8f));
			break;
	}
	k.shot(dc, crv);
}

inline void stab(Kit& k, int rc) {
	float dc = 0.3f;
	switch (rc) {
		case 0:  // RAVE
			dc = k.in(0.16f, 0.42f);
			k.chord(k.any({T_HOOVER, T_SAWOCT, T_ANALOG}), 0.5f, 0.6f, 4, k.in(0.18f, 0.34f));
			k.filt(0, k.any({F_LADDER, Kit::circuit(9)}), k.in(600.f, 1600.f), k.in(0.2f, 0.45f), k.in(0.3f, 0.55f), k.in(0.1f, 0.4f));
			break;
		case 1:  // DUB: a narrow band, the echo does the rest
			dc = k.in(0.12f, 0.3f);
			k.chord(k.any({T_PWM, T_ORGAN, T_ANALOG}), k.in(0.4f, 0.75f), 0.65f, 2, 0.12f);
			k.filt(0, k.any({F_BP12, Kit::circuit(4), Kit::circuit(8)}), k.in(600.f, 1500.f), k.in(0.25f, 0.5f), k.in(0.1f, 0.3f));
			break;
		case 2:  // HOUSE
			dc = k.in(0.2f, 0.45f);
			k.chord(k.any({T_FM31, T_ORGAN, T_FM}), k.in(0.2f, 0.5f), 0.65f, 1, 0.1f);
			k.filt(0, F_LP12, k.in(1800.f, 4500.f), 0.1f, k.in(0.1f, 0.35f));
			break;
		case 3:  // SUPER
			dc = k.in(0.25f, 0.55f);
			k.chord(T_ANALOG, 0.5f, 0.6f, 6, k.in(0.25f, 0.4f));
			k.filt(0, F_LP12, k.in(1500.f, 3500.f), 0.15f, k.in(0.25f, 0.45f));
			break;
		case 4:  // VOX: a choir cut out
			dc = k.in(0.28f, 0.65f);
			k.chord(k.any({T_VOXAH, T_CHOIR, T_VOXOO}), k.in(0.2f, 0.7f), 0.65f, 3, 0.18f);
			k.spect(0, S_FORMANT, k.in(0.1f, 0.4f));
			k.filt(0, F_LP12, k.in(2000.f, 5000.f), 0.1f, 0.15f);
			break;
		case 5:  // GLASS
			dc = k.in(0.5f, 1.3f);
			k.chord(k.any({T_FMBELL, T_BELLS, T_GLASS}), k.in(0.1f, 0.5f), 0.65f, 1, 0.08f);
			k.filt(0, F_LP12, k.in(4000.f, 9000.f), 0.05f);
			break;
		default: {  // REVERSE: it swells, and is cut
			k.chord(k.any({T_ANALOG, T_STRINGS, T_SAWOCT, T_CHOIR}), 0.5f, 0.6f, 4, k.in(0.15f, 0.3f));
			k.filt(0, F_LP12, k.in(900.f, 1800.f), 0.2f);
			k.swell(SH_SAW, k.in(0.3f, 0.9f));
			k.sweep(SRC_LFO1, k.in(1.4f, 2.4f));
			return;
		}
	}
	k.env(1, 0.001f, dc * k.in(0.5f, 0.9f), 0.f, dc, k.in(0.2f, 0.6f));
	k.shot(dc, k.in(0.2f, 0.6f));
}

inline void whoosh(Kit& k, int rc) {
	const float t = k.in(0.6f, 1.8f);
	switch (rc) {
		case 0:  // PASS: it comes, it goes
			k.noise(0.8f, k.any({0, 1}), 0.9f);
			k.osc(0, T_AIR, k.in(0.2f, 0.8f), 0.35f);
			k.uni(0, 6, 0.5f, UM_RANDOM);
			k.filt(0, F_BP12, k.in(700.f, 1600.f), k.in(0.2f, 0.55f), 0.f, 0.f, 0.3f);
			k.swell(SH_TRI, t);
			k.sweep(SRC_LFO1, k.in(1.8f, 3.2f));
			k.lfo(1, k.any({SH_SAW, SH_RAMP}), 1.f / t, LM_ONESHOT);
			k.link(SRC_LFO2, oscP(0, OP_PAN), 0.5f);
			return;
		case 1:  // SUCK: backwards, up to the cut
			k.noise(0.7f, k.any({0, 1, 7}), 0.9f);
			k.osc(0, k.any({T_NOISE, T_AIR, T_STRINGS}), k.in(0.2f, 0.8f), 0.4f);
			k.uni(0, 5, 0.4f);
			k.filt(0, k.any({F_LP12, F_BP12, Kit::circuit(2)}), k.in(700.f, 1500.f), k.in(0.2f, 0.6f));
			k.swell(SH_SAW, t);
			k.sweep(SRC_LFO1, k.in(2.f, 3.2f));
			k.pitch(SRC_LFO1, k.in(0.f, 12.f));
			return;
		case 2:  // WIND: a gust
			k.noise(0.9f, k.any({5, 6}), 0.8f);
			k.osc(0, T_AIR, k.in(0.2f, 0.8f), 0.2f, 1);
			k.filt(0, k.any({F_FORMANT, F_BP12}), k.in(400.f, 1400.f), k.in(0.3f, 0.6f), 0.f, 0.f, 0.2f);
			k.swell(SH_TRI, 1.4f * t);
			k.lfo(1, SH_SMOOTH, k.in(0.6f, 2.f));
			k.sweep(SRC_LFO2, k.in(1.f, 2.5f));
			return;
		case 3:  // JET: a comb runs through it
			k.noise(0.6f, 0, 0.9f);
			k.osc(0, T_ANALOG, 0.5f, 0.4f, -1);
			k.uni(0, 5, 0.4f);
			k.filt(0, k.any({F_COMBP, F_COMBN}), k.in(300.f, 700.f), k.in(0.6f, 0.9f), 0.f, 0.f, 0.f);
			k.filt(1, F_LP12, 6000.f, 0.1f);
			k.swell(SH_TRI, t);
			k.lfo(1, k.any({SH_TRI, SH_RAMP, SH_SAW}), 1.f / t, LM_ONESHOT);
			k.sweep(SRC_LFO2, k.in(1.2f, 2.4f));
			return;
		default:  // SPIN: around the head, faster and faster
			k.osc(0, k.any({T_NOISE, T_DIGINZ, T_AIR}), k.in(0.2f, 0.8f), 0.7f);
			k.uni(0, 4, 0.5f, UM_RANDOM);
			k.osc(1, k.any({T_ANALOG, T_GLASS}), 0.2f, 0.4f, 1);
			k.filt(0, F_BP12, k.in(900.f, 2400.f), 0.35f);
			k.swell(SH_TRI, t);
			k.lfo(1, SH_SINE, k.in(2.f, 5.f));
			k.lfo(2, SH_SAW, 1.f / t, LM_ONESHOT);
			k.link(SRC_LFO3, lfoP(1, LF_RATE), k.in(0.08f, 0.16f));
			k.link(SRC_LFO2, oscP(0, OP_PAN), 0.5f);
			k.link(SRC_LFO2, oscP(1, OP_PAN), -0.5f);
			k.pitch(SRC_LFO3, k.in(-12.f, 12.f));
			k.sweep(SRC_LFO2, 0.7f);
			return;
	}
}

// --- TRIPPY ---------------------------------------------------------------------------------
inline void glitch(Kit& k, int rc) {
	const bool stays = k.chance(0.5f);  // held, or gone in less than a second
	k.env(0, 0.001f, k.in(0.3f, 0.9f), stays ? 0.8f : 0.f, k.in(0.04f, 0.2f));
	k.filt(0, F_LP12, 8000.f, 0.15f);
	switch (rc) {
		case 0:  // STUTTER: chopped, its speed jumps
			k.osc(0, k.any({T_DIGITAL, T_SYNC, T_ANALOG, T_GRIT}), k.in(0.2f, 0.8f), 0.85f);
			k.warp(0, W_QUANT, k.in(0.2f, 0.8f));
			k.beat(0, SH_SQUARE, k.any({D_16, D_16T, D_32}));
			k.swing(SRC_LFO1, 1.f);
			k.beat(1, SH_SH, k.any({D_4, D_8, D_8D}));
			k.link(SRC_LFO2, lfoP(0, LF_RATE), k.in(0.15f, 0.3f));
			k.beat(2, SH_SH, k.any({D_8, D_16}));
			k.link(SRC_LFO3, oscP(0, OP_WARPAMT), 0.4f);
			if (k.chance(0.5f))
				k.pitch(SRC_LFO3, k.in(5.f, 14.f));
			break;
		case 1:  // DATA: a broken memory read aloud
			k.osc(0, k.any({T_DIGINZ, T_DIGITAL, T_GRIT}), 0.5f, 0.8f);
			k.lfo(0, SH_SH, k.in(11.f, 20.f));
			k.link(SRC_LFO1, oscP(0, OP_POS), 0.5f);
			k.noise(0.25f, 7, 0.6f);
			k.link(SRC_LFO1, P_NOISECOLOR, 0.4f);
			k.beat(1, SH_SH, k.any({D_16, D_32}));
			k.swing(SRC_LFO2, 0.9f);
			k.pitch(SRC_LFO2, k.in(3.f, 19.f));
			break;
		case 2:  // MODEM: two carriers and their bits
			k.osc(0, T_ANALOG, k.in(0.f, 0.75f), 0.6f, 1);
			k.osc(1, T_ANALOG, k.in(0.f, 0.3f), 0.5f, 1, k.any({5, 7, 10}));
			k.lfo(0, SH_SQUARE, k.in(8.f, 20.f));
			k.lfo(1, SH_SH, k.in(12.f, 20.f));
			k.link(SRC_LFO1, oscP(0, OP_SEMI), k.in(0.1f, 0.3f));
			k.link(SRC_LFO2, oscP(1, OP_SEMI), k.in(0.15f, 0.4f));
			k.noise(0.12f, 7, 0.8f);
			k.filt(0, F_BP12, k.in(1200.f, 2600.f), 0.3f);
			break;
		case 3:  // BROKEN: never twice the same
			k.osc(0, k.any({T_METAL, T_DIGITAL, T_SYNC, T_COMB}), k.in(0.f, 1.f), 0.7f);
			k.osc(1, k.any({T_FM, T_BARS, T_GRIT}), k.in(0.f, 1.f), 0.45f, k.any({-1, 0, 1}), k.any({-6, 1, 6, 11}));
			k.warp(1, W_RM, k.in(0.4f, 1.f));
			k.warp(0, k.any({W_SYNC, W_QUANT, W_MIRROR}), 0.4f);
			k.link(SRC_RNDNOTE, oscP(0, OP_WARPAMT), 0.4f);
			k.link(SRC_RNDNOTE, oscP(0, OP_POS), 0.5f);
			k.link(SRC_RNDNOTE, oscP(0, OP_PAN), 0.4f);
			k.env(2, 0.001f, k.in(0.02f, 0.2f), 0.f, 0.1f);
			k.link(SRC_ENV3, kPitch, k.in(-1.f, 1.f), 0.f, SRC_RNDNOTE);
			k.env(0, 0.001f, k.in(0.06f, 0.4f), 0.f, 0.1f);
			break;
		case 4: {  // REWIND: the hand on the reel
			const float t = k.in(0.3f, 0.9f);
			k.osc(0, k.any({T_ANALOG, T_VOWELS, T_SAWOCT, T_STRINGS}), 0.5f, 0.75f);
			k.uni(0, 3, 0.15f);
			k.lfo(0, k.any({SH_SAW, SH_RAMP}), 1.f / t, LM_ONESHOT);
			k.pitch(SRC_LFO1, k.in(16.f, 34.f));
			k.lfo(1, SH_SINE, k.in(9.f, 18.f));
			k.link(SRC_LFO2, oscP(0, OP_POS), 0.3f);
			k.pitch(SRC_LFO2, k.in(0.f, 1.5f));
			k.noise(0.12f, 3, 0.7f);
			k.env(0, 0.004f, t, 0.f, t, 0.f);
			break;
		}
		case 5:  // SKIP: the disc jumps in its groove
			k.osc(0, k.any({T_ANALOG, T_FM, T_PLUCK, T_GROWL}), k.in(0.2f, 0.8f), 0.8f);
			k.beat(0, SH_RAMP, k.any({D_16, D_16T, D_32, D_8T}));
			k.swing(SRC_LFO1, 1.f);
			k.link(SRC_LFO1, oscP(0, OP_POS), 0.35f);
			k.sweep(SRC_LFO1, k.in(0.5f, 1.8f));
			k.v[filtP(0, FP_CUTOFF)] = cutKnob(k.in(900.f, 2500.f));
			k.beat(1, SH_SH, k.any({D_4, D_8D, D_8}));
			k.pitch(SRC_LFO2, k.in(2.f, 12.f));
			break;
		default:  // BITS: a console of 1985
			k.osc(0, T_ANALOG, k.any({0, 1}) ? 0.75f : 1.f, 0.8f, 0, 6);
			k.beat(0, SH_SQUARE, k.any({D_32, D_16, D_16T}));
			k.pitch(SRC_LFO1, 6.f);  // the note and its octave
			k.warp(0, W_QUANT, k.in(0.f, 0.6f));
			k.env(2, 0.001f, k.in(0.1f, 0.5f), 0.f, 0.1f, 0.f);
			k.pitch(SRC_ENV3, static_cast<float>(k.any({-24, -12, 0, 12, 24})));
			k.noise(k.chance(0.4f) ? 0.2f : 0.f, 7, 0.5f);
			break;
	}
}

inline void bubble(Kit& k, int rc) {
	k.filt(0, F_LP12, 7000.f, 0.1f);
	switch (rc) {
		case 0: {  // DRIP: a drop rises as it closes
			const float dc = k.in(0.07f, 0.24f);
			k.osc(0, T_ANALOG, k.in(0.f, 0.12f), 0.9f, k.any({0, 1}));
			k.env(2, 0.001f, dc * k.in(0.5f, 1.f), 0.f, dc, k.in(-0.5f, 0.3f));
			k.pitch(SRC_ENV3, -k.in(10.f, 28.f));
			k.link(SRC_RNDNOTE, kPitch, k.in(0.f, 0.12f));
			k.shot(dc, 0.3f, 0.003f);
			return;
		}
		case 1:  // BOIL: drops while it is held
			k.osc(0, T_ANALOG, k.in(0.f, 0.2f), 0.85f);
			k.lfo(0, SH_SAW, k.in(5.f, 13.f));
			k.pitch(SRC_LFO1, k.in(5.f, 12.f));
			k.swing(SRC_LFO1, -0.9f);
			k.lfo(1, SH_SH, k.in(4.f, 12.f));
			k.pitch(SRC_LFO2, k.in(3.f, 12.f));
			k.link(SRC_LFO2, lfoP(0, LF_RATE), k.in(0.04f, 0.12f));
			k.link(SRC_LFO2, oscP(0, OP_PAN), 0.3f);
			k.held(0.005f, 0.12f);
			return;
		case 2:  // LIQUID: a resonance that swims
			k.osc(0, k.any({T_ANALOG, T_PWM}), k.in(0.25f, 0.75f), 0.8f);
			k.filt(0, k.any({F_LP12, F_LADDER, Kit::circuit(4)}), k.in(350.f, 900.f), k.in(0.72f, 0.9f), 0.2f);
			k.env(1, 0.005f, k.in(0.1f, 0.3f), 0.f, 0.2f);
			k.beat(0, SH_SMOOTH, k.any({D_8, D_8T, D_16, D_8D}));
			k.sweep(SRC_LFO1, k.in(1.f, 2.2f));
			k.v[P_GLIDE] = k.in(0.15f, 0.4f);
			k.env(0, 0.004f, k.in(0.4f, 0.9f), k.chance(0.5f) ? 0.6f : 0.f, 0.25f);
			return;
		case 3: {  // SQUISH: the envelope the wrong way round
			const float dc = k.in(0.12f, 0.35f);
			k.osc(0, k.any({T_ACID, T_ANALOG, T_GROWL}), 0.5f, 0.85f, -1);
			k.warp(0, W_BEND, k.in(0.2f, 0.7f));
			k.filt(0, k.any({F_BP12, F_DIODE, F_LP12}), k.in(1500.f, 3000.f), k.in(0.6f, 0.85f), -k.in(0.4f, 0.7f));
			k.env(1, 0.001f, dc, 0.f, dc, k.in(-0.4f, 0.3f));
			k.shot(dc, 0.1f, 0.002f);
			return;
		}
		case 4:  // FROG: a throat that rattles
			k.osc(0, k.any({T_GROWL, T_VOWELS}), k.in(0.2f, 0.7f), 0.85f, k.any({-2, -1}));
			k.filt(0, F_FORMANT, k.in(100.f, 1500.f), k.in(0.4f, 0.7f));
			k.lfo(0, SH_RAMP, k.in(11.f, 20.f));
			k.swing(SRC_LFO1, 0.95f);
			k.env(2, 0.001f, k.in(0.15f, 0.4f), 0.f, 0.2f);
			k.sweep(SRC_ENV3, k.in(2.f, 5.f));
			k.pitch(SRC_ENV3, k.in(-5.f, 9.f));
			k.env(0, 0.003f, k.in(0.2f, 0.6f), k.chance(0.35f) ? 0.7f : 0.f, 0.15f);
			return;
		default: {  // SONAR
			const float dc = k.in(0.9f, 2.4f);
			k.osc(0, T_ANALOG, 0.f, 0.85f, 1);
			k.osc(1, T_GLASS, k.in(0.f, 0.4f), 0.2f, 1, 12);
			k.env(2, 0.001f, dc, 0.f, dc, 0.f);
			k.pitch(SRC_ENV3, k.in(0.f, 0.6f));
			k.shot(dc, 0.7f, 0.004f);
			return;
		}
	}
}

inline void trippy(Kit& k, int rc) {
	k.held(k.in(0.02f, 0.5f), k.in(0.4f, 1.6f));
	k.filt(0, F_LP12, k.in(2500.f, 6000.f), 0.15f);
	switch (rc) {
		case 0:  // SHEPARD: it climbs (or sinks) for ever
			k.beat(0, k.any({SH_SAW, SH_SAW, SH_RAMP}), k.any({D_4BARS, D_2BARS, D_BAR, D_2}));
			k.shepard(0, k.any({T_ANALOG, T_ANALOG, T_GLASS, T_ORGAN}), k.in(0.f, 0.4f));
			break;
		case 1:  // MELT: the notes run down the wall
			for (int o = 0; o < kOsc; o++) {
				k.osc(o, k.any({T_WARMPAD, T_ANALOG, T_CHOIR, T_FM}), k.in(0.1f, 0.6f), o ? 0.45f : 0.65f, o == 2 ? 1 : 0, o == 1 ? k.any({0, 7}) : 0);
				k.lfo(o, SH_SMOOTH, k.in(0.12f, 0.7f));
				k.link(lfoSource(o), oscP(o, OP_SEMI), k.in(0.01f, 0.05f));
				k.v[oscP(o, OP_PAN)] = 0.4f * static_cast<float>(o - 1);
			}
			k.env(2, k.in(0.8f, 3.f), 1.f, 1.f, 1.f, -0.4f);
			k.pitch(SRC_ENV3, -k.in(1.f, 12.f));
			break;
		case 2:  // SWIRL: two holes turn against each other
			k.osc(0, k.any({T_ANALOG, T_SAWOCT, T_STRINGS, T_GRIT}), 0.5f, 0.7f);
			k.uni(0, 7, k.in(0.25f, 0.5f), UM_RANDOM);
			k.osc(1, k.any({T_ANALOG, T_COMB}), 0.5f, 0.4f, -1);
			k.uni(1, 3, 0.2f);
			k.filt(0, k.any({F_NOTCH, F_COMBN, F_COMBP}), 900.f, k.in(0.5f, 0.8f), 0.f, 0.f, 0.3f);
			k.filt(1, F_NOTCH, 1500.f, 0.6f);
			k.lfo(0, SH_SINE, k.in(0.1f, 0.7f));
			k.sweep(SRC_LFO1, k.in(1.2f, 2.4f), 0);
			k.sweep(SRC_LFO1, -k.in(1.f, 2.2f), 1);
			k.lfo(1, SH_SINE, k.in(0.15f, 0.9f));
			k.link(SRC_LFO2, oscP(0, OP_PAN), 0.45f);
			k.link(SRC_LFO2, oscP(1, OP_PAN), -0.45f);
			break;
		case 3:  // MORPH: one voice becomes another
			k.osc(0, k.any({T_VOWELS, T_CHOIR, T_VOXAH, T_GLASS}), 0.3f, 0.8f);
			k.uni(0, 3, 0.15f);
			k.v[P_TABLEB] = Kit::tableAt(k.any({T_GONG, T_METAL, T_ACID, T_STRINGS, T_DIGITAL, T_FMBELL}));
			k.v[P_TMORPH] = 0.5f;
			k.beat(0, k.any({SH_SINE, SH_TRI, SH_SMOOTH}), k.any({D_2BARS, D_BAR, D_2, D_4D}));
			k.link(SRC_LFO1, P_TMORPH, 0.5f);
			k.beat(1, SH_SMOOTH, k.any({D_BAR, D_2, D_4}));
			k.link(SRC_LFO2, oscP(0, OP_POS), 0.4f);
			k.spect(0, k.any({S_FORMANT, S_SHEPARD, S_VOCODE}), 0.3f);
			k.link(SRC_LFO2, oscP(0, OP_SPECTAMT), 0.3f);
			break;
		case 4: {  // SITAR: a string and its buzz, the fifth under it
			const float dc = k.in(1.f, 2.6f);
			k.osc(0, k.any({T_PLUCK, T_BARS, T_ACID}), k.in(0.2f, 0.7f), 0.8f);
			k.osc(1, T_ANALOG, 0.5f, 0.3f, -1, k.any({0, 7}));
			k.warp(0, W_BEND, 0.4f);
			k.lfo(0, SH_TRI, k.in(0.2f, 1.4f));
			k.link(SRC_LFO1, oscP(0, OP_WARPAMT), k.in(0.2f, 0.4f));
			k.filt(0, F_COMBP, 261.6f, k.in(0.75f, 0.92f), 0.f, 0.f, 1.f);  // the comb on the note
			k.filt(1, F_LP12, k.in(1400.f, 3000.f), 0.35f, k.in(0.2f, 0.45f));
			k.env(1, 0.001f, dc * 0.6f, 0.f, dc);
			k.env(2, 0.001f, k.in(0.05f, 0.2f), 0.f, 0.1f);
			k.pitch(SRC_ENV3, k.any({-2, -1, 1, 2}) * 1.f);
			k.shot(dc, 0.6f);
			break;
		}
		case 5: {  // KALEIDO: three notes, each its own time
			static const int8_t kNote[4][2] = {{7, 12}, {5, 12}, {7, 10}, {3, 7}};
			static const int kTime[4][3] = {{D_8, D_8T, D_8D}, {D_16, D_8D, D_8T}, {D_8D, D_4T, D_8}, {D_4T, D_8, D_16T}};
			const int8_t* n = kNote[k.d.below(4)];
			const int* tm = kTime[k.d.below(4)];
			const int t = k.any({T_FMBELL, T_ANALOG, T_GLASS, T_PLUCK, T_FM});
			for (int o = 0; o < kOsc; o++) {
				k.osc(o, t, k.in(0.1f, 0.5f), 0.35f, o == 0 ? 0 : k.any({0, 1}), o ? n[o - 1] : 0);
				k.beat(o, SH_RAMP, tm[o]);
				k.link(lfoSource(o), oscP(o, OP_LEVEL), 0.35f);
				k.v[oscP(o, OP_PAN)] = 0.6f * static_cast<float>(o - 1);
			}
			break;
		}
		default:  // VORTEX: it turns faster and faster
			k.osc(0, k.any({T_ANALOG, T_FM, T_COMB, T_DIGITAL}), k.in(0.2f, 0.6f), 0.8f);
			k.uni(0, 3, 0.2f);
			k.lfo(0, SH_SINE, k.in(0.6f, 1.5f));
			k.env(2, k.in(1.2f, 4.f), 1.f, 1.f, 0.6f, 0.f);
			k.link(SRC_ENV3, lfoP(0, LF_RATE), k.in(0.2f, 0.4f));
			k.pitch(SRC_LFO1, k.in(2.f, 12.f));
			k.link(SRC_LFO1, oscP(0, OP_PAN), 0.4f);
			k.sweep(SRC_LFO1, k.in(0.6f, 1.6f));
			k.link(SRC_ENV3, filtP(0, FP_RESO), k.in(0.2f, 0.6f));
			break;
	}
}

inline void alien(Kit& k, int rc) {
	switch (rc) {
		case 0:  // ROBOT: syllables in time, the note held
			k.osc(0, k.any({T_ANALOG, T_VOWELS, T_PWM}), 0.5f, 0.8f, k.any({-1, 0}));
			k.osc(1, T_ANALOG, 0.75f, 0.25f, -1, k.any({0, 7}));
			k.warp(0, W_RM, k.chance(0.5f) ? k.in(0.2f, 0.7f) : 0.f);
			k.filt(0, F_FORMANT, 632.f, k.in(0.4f, 0.75f), 0.f, 0.f, 0.f);
			k.beat(0, SH_SH, k.any({D_8, D_16, D_8D, D_8T}));
			k.sweep(SRC_LFO1, 5.f);
			k.v[P_LFOSMTH] = k.in(0.f, 0.3f);
			k.held(0.01f, 0.15f, 0.9f);
			break;
		case 1:  // TALK: a sentence in no language
			k.osc(0, k.any({T_VOWELS, T_VOXAH, T_GROWL}), 0.4f, 0.85f, k.any({-1, 0}));
			k.lfo(0, SH_SH, k.in(4.f, 9.f));
			k.v[P_LFOSMTH] = k.in(0.15f, 0.35f);
			k.pitch(SRC_LFO1, k.in(2.f, 7.f));
			k.lfo(1, SH_SH, k.in(5.f, 10.f));
			k.v[P_LFOSMTH + 1] = 0.2f;
			k.link(SRC_LFO2, oscP(0, OP_POS), 0.5f);
			k.filt(0, F_FORMANT, 632.f, k.in(0.35f, 0.65f), 0.f, 0.f, 0.f);
			k.sweep(SRC_LFO2, 4.f);
			k.lfo(2, SH_SH, k.in(5.f, 9.f));
			k.v[P_LFOSMTH + 2] = 0.15f;
			k.swing(SRC_LFO3, 0.8f);
			k.held(0.02f, 0.2f);
			break;
		case 2:  // GHOST
			k.osc(0, k.any({T_VOXOO, T_CHOIR, T_AIR}), k.in(0.2f, 0.7f), 0.75f);
			k.uni(0, 3, 0.2f);
			k.noise(k.in(0.08f, 0.22f), 6, 0.6f);
			k.lfo(0, SH_SMOOTH, k.in(0.4f, 1.4f));
			k.pitch(SRC_LFO1, k.in(1.f, 5.f));
			k.lfo(1, SH_SINE, k.in(4.f, 6.5f));
			k.pitch(SRC_LFO2, k.in(0.1f, 0.5f));
			k.filt(0, F_FORMANT, 500.f, 0.35f, 0.f, 0.f, 0.f);
			k.sweep(SRC_LFO1, 3.f);
			k.held(k.in(0.2f, 0.7f), k.in(0.6f, 1.6f));
			break;
		case 3:  // INSECT
			k.osc(0, k.any({T_METAL, T_DIGINZ, T_GRIT, T_ANALOG}), k.in(0.2f, 0.8f), 0.8f, 2);
			k.lfo(0, k.any({SH_SQUARE, SH_RAMP}), k.in(13.f, 20.f));
			k.swing(SRC_LFO1, 0.95f);
			k.lfo(1, k.any({SH_TRI, SH_SH}), k.in(0.7f, 5.f));
			k.pitch(SRC_LFO2, k.in(1.f, 5.f));
			k.link(SRC_LFO2, lfoP(0, LF_RATE), 0.06f);
			k.filt(0, F_BP12, k.in(1800.f, 4200.f), k.in(0.2f, 0.5f));
			k.env(0, 0.004f, k.in(0.2f, 0.8f), k.chance(0.6f) ? 0.8f : 0.f, 0.12f);
			break;
		case 4: {  // BEAST: from the bottom of the throat
			const float dc = k.in(0.5f, 1.6f);
			k.osc(0, k.any({T_GROWL, T_REESE, T_GRIT}), k.in(0.2f, 0.7f), 0.8f, -2);
			k.uni(0, 3, 0.25f);
			k.osc(1, T_VOWELS, 0.4f, 0.4f, -1);
			k.lfo(0, k.any({SH_RAMP, SH_SMOOTH, SH_SH}), k.in(9.f, 20.f));
			k.link(SRC_LFO1, oscP(0, OP_LEVEL), 0.3f);
			k.link(SRC_LFO1, oscP(0, OP_POS), 0.3f);
			k.env(2, k.in(0.05f, 0.3f), dc, 0.f, dc, 0.f);
			k.pitch(SRC_ENV3, k.in(3.f, 14.f));
			k.filt(0, F_FORMANT, 120.f, k.in(0.3f, 0.6f), 0.f, k.in(0.3f, 0.7f), 0.f);
			k.sweep(SRC_ENV3, k.in(4.f, 8.f));
			k.shot(dc, 0.f, 0.03f);
			break;
		}
		default:  // HIVE: a thousand of them
			k.osc(0, k.any({T_ANALOG, T_REESE, T_DIGINZ, T_COMB}), 0.5f, 0.7f);
			k.uni(0, 12, k.in(0.6f, 0.95f), UM_RANDOM);
			k.osc(1, k.any({T_ANALOG, T_GRIT}), 0.5f, 0.45f, 1);
			k.uni(1, 6, k.in(0.5f, 0.9f), UM_RANDOM);
			k.lfo(0, SH_SMOOTH, k.in(1.f, 5.f));
			k.lfo(1, SH_SMOOTH, k.in(1.f, 5.f));
			k.link(SRC_LFO1, oscP(0, OP_SEMI), k.in(0.04f, 0.16f));
			k.link(SRC_LFO2, oscP(1, OP_SEMI), k.in(0.04f, 0.2f));
			k.filt(0, F_BP12, k.in(900.f, 2600.f), k.in(0.1f, 0.4f));
			k.sweep(SRC_LFO2, k.in(0.5f, 1.4f));
			k.held(k.in(0.05f, 0.5f), k.in(0.2f, 0.8f));
			break;
	}
}

inline void siren(Kit& k, int rc) {
	k.osc(0, T_ANALOG, 0.25f * static_cast<float>(k.any({0, 1, 2, 3})), 0.8f, k.any({0, 0, 1}));
	k.filt(0, F_LP12, k.in(1800.f, 5000.f), k.in(0.1f, 0.4f));
	k.held(0.01f, k.in(0.05f, 0.4f));
	switch (rc) {
		case 0:  // DUB: two notes, or a wheel
			k.lfo(0, k.any({SH_SQUARE, SH_SINE, SH_TRI}), k.in(1.8f, 7.f));
			k.pitch(SRC_LFO1, k.in(2.f, 7.f));
			break;
		case 1:  // WAIL
			k.lfo(0, k.any({SH_TRI, SH_SINE}), k.in(0.25f, 1.1f));
			k.pitch(SRC_LFO1, k.in(5.f, 13.f));
			k.osc(1, T_ANALOG, 0.5f, 0.3f, 0, k.any({0, 7}));
			break;
		case 2:  // ALARM: on the beat
			k.beat(0, k.any({SH_SAW, SH_SQUARE, SH_TRI}), k.any({D_4, D_8, D_2, D_4T}));
			k.pitch(SRC_LFO1, k.in(3.f, 12.f));
			k.uni(0, 2, 0.12f);
			break;
		case 3:  // UFO
			k.v[oscP(0, OP_POS)] = k.in(0.f, 0.2f);
			k.lfo(0, SH_SINE, k.in(4.f, 10.f));
			k.pitch(SRC_LFO1, k.in(1.5f, 7.f));
			k.lfo(1, SH_TRI, k.in(0.1f, 0.5f));
			k.pitch(SRC_LFO2, k.in(2.f, 9.f));
			k.link(SRC_LFO2, lfoP(0, LF_RATE), k.in(0.03f, 0.12f));
			break;
		default:  // RAYGUN: a zap that will not stop
			k.lfo(0, SH_RAMP, k.in(4.f, 14.f));
			k.pitch(SRC_LFO1, k.in(10.f, 26.f));
			if (k.chance(0.5f))
				k.swing(SRC_LFO1, 0.7f);
			break;
	}
	k.v[P_GLIDE] = k.in(0.f, 0.3f);
}

// --- MOTION ---------------------------------------------------------------------------------
/// RISER (`up`) and FALLER: LFO 1 runs once over `div`, then all stays where it came.
inline void travel(Kit& k, int rc, bool up, int div) {
	k.beat(0, up ? SH_SAW : SH_RAMP, div, LM_1SHBPM);
	k.held(0.01f, k.in(0.08f, 0.5f));
	const float grow = k.in(0.75f, 0.95f);  // how far down its level starts (or ends)
	switch (rc) {
		case 0:  // NOISE
			k.noise(0.85f, k.any({0, 0, 1}), 0.95f);
			k.osc(0, k.any({T_NOISE, T_AIR, T_ANALOG}), 0.5f, 0.3f);
			k.uni(0, 5, 0.4f);
			k.filt(0, k.any({F_BP12, F_LP12, F_HP12, Kit::circuit(2)}), k.in(700.f, 1500.f), k.in(0.25f, 0.65f), 0.f, 0.f, 0.f);
			k.sweep(SRC_LFO1, k.in(2.f, 3.4f));
			k.pitch(SRC_LFO1, k.in(0.f, 12.f));
			k.swing(SRC_LFO1, grow);
			break;
		case 1:  // SAWS
			k.osc(0, k.any({T_ANALOG, T_SAWOCT, T_HOOVER}), 0.5f, 0.75f);
			k.uni(0, 7, k.in(0.2f, 0.4f));
			k.osc(1, T_ANALOG, 0.5f, 0.4f, k.any({-1, 0}), k.any({0, 7}));
			k.uni(1, 3, 0.2f);
			k.filt(0, k.any({F_LP12, F_LADDER}), k.in(900.f, 1600.f), k.in(0.2f, 0.5f));
			k.sweep(SRC_LFO1, k.in(2.f, 3.2f));
			k.pitch(SRC_LFO1, static_cast<float>(k.any({0, 6, 12, 12})));
			k.link(SRC_LFO1, oscP(0, OP_DETUNE), 0.15f);
			k.swing(SRC_LFO1, 0.8f * grow);
			break;
		case 2:  // SHEPARD: the climb that has no top, louder and brighter
			k.beat(1, up ? SH_SAW : SH_RAMP, k.any({D_BAR, D_2, D_4}));
			k.shepard(1, k.any({T_ANALOG, T_ANALOG, T_ORGAN}), k.in(0.2f, 0.5f));
			k.filt(0, F_LP12, k.in(900.f, 1800.f), 0.3f);
			k.sweep(SRC_LFO1, k.in(1.5f, 3.f));
			k.noise(0.3f, 0, 0.8f);
			k.link(SRC_LFO1, P_NOISE, 0.28f);
			break;
		case 3: {  // ROLL: the hits come closer (or further apart)
			k.osc(0, k.any({T_ANALOG, T_DIGITAL, T_ACID, T_ORGAN}), 0.5f, 0.8f);
			k.noise(k.in(0.f, 0.4f), 0, 0.9f);
			k.beat(1, k.any({SH_RAMP, SH_RAMP, SH_SQUARE}), k.any({D_8, D_8, D_8T, D_4}));
			k.swing(SRC_LFO2, 1.f);
			k.link(SRC_LFO1, lfoP(1, LF_RATE), k.in(0.25f, 0.4f));
			k.pitch(SRC_LFO1, static_cast<float>(k.any({0, 5, 12})));
			k.filt(0, k.any({F_LP12, F_LADDER, F_DIODE}), k.in(700.f, 1500.f), k.in(0.2f, 0.6f));
			k.sweep(SRC_LFO1, k.in(1.5f, 3.f));
			break;
		}
		case 4:  // TONE, DIVE: one line and its tremble
			k.osc(0, T_ANALOG, k.in(0.f, 0.5f), 0.8f, up ? 0 : k.any({-1, 0}));
			k.osc(1, k.any({T_FM, T_ANALOG, T_GLASS}), 0.3f, 0.3f, 0, k.any({0, 7}));
			k.pitch(SRC_LFO1, k.in(14.f, up ? 24.f : 32.f));
			k.lfo(1, SH_SINE, k.in(4.f, 7.f));
			k.pitch(SRC_LFO2, k.in(0.2f, 1.2f));
			k.link(SRC_LFO1, lfoP(1, LF_RATE), k.in(0.05f, 0.15f));
			k.filt(0, F_LP12, k.in(1800.f, 4500.f), 0.15f);
			k.swing(SRC_LFO1, up ? 0.7f : 0.3f);
			break;
		case 5:  // SWARM: far apart, then one note (or the note comes apart)
			k.osc(0, k.any({T_ANALOG, T_SAWOCT, T_REESE}), 0.5f, 0.75f);
			k.uni(0, 14, 0.52f, UM_RANDOM);
			k.link(SRC_LFO1, oscP(0, OP_DETUNE), -0.46f);
			k.osc(1, T_ANALOG, 0.5f, 0.45f, 1);
			k.lfo(1, SH_SMOOTH, k.in(0.5f, 2.f));
			k.link(SRC_LFO2, oscP(1, OP_SEMI), 0.f + k.in(0.02f, 0.08f));
			k.filt(0, F_LP12, k.in(1200.f, 2400.f), 0.2f);
			k.sweep(SRC_LFO1, k.in(1.f, 2.4f));
			k.swing(SRC_LFO1, 0.6f * grow);
			break;
		default: {  // TAPESTOP: the note, then the motor is cut
			const float t = 0.5f * onde::kDivBeats[div] * k.in(0.5f, 0.9f);  // before its note ends, at 120
			k.osc(0, k.any({T_ANALOG, T_SAWOCT, T_STRINGS, T_VOWELS}), 0.5f, 0.75f);
			k.uni(0, 3, 0.15f);
			k.osc(1, T_ANALOG, 0.5f, 0.35f, -1, k.any({0, 7}));
			k.env(2, t, 0.1f, 1.f, 0.2f, -0.6f);
			k.pitch(SRC_ENV3, -k.in(36.f, 60.f));
			k.filt(0, F_LP12, k.in(2500.f, 5000.f), 0.1f);
			k.sweep(SRC_ENV3, -3.f);
			k.env(0, 0.002f, t * 1.1f, 0.f, 0.15f, -0.5f);
			break;
		}
	}
}

inline void pulse(Kit& k, int rc) {
	k.held(0.004f, k.in(0.08f, 0.3f));
	const int t = k.any({T_ANALOG, T_PWM, T_SAWOCT, T_ORGAN, T_REESE, T_DIGITAL});
	switch (rc) {
		case 0:  // GATE
			k.osc(0, t, 0.5f, 0.7f);
			k.uni(0, k.any({3, 5, 7}), k.in(0.15f, 0.35f));
			k.osc(1, T_ANALOG, 0.5f, 0.4f, k.any({-1, 0}), k.any({0, 7}));
			k.filt(0, F_LP12, k.in(1500.f, 4500.f), 0.2f);
			k.beat(0, SH_SQUARE, k.any({D_8, D_16, D_8T}));
			k.v[P_LFOSMTH] = k.in(0.03f, 0.1f);
			k.swing(SRC_LFO1, k.in(0.85f, 1.f));
			break;
		case 1:  // PUMP: it breathes with the kick
			k.osc(0, t, 0.5f, 0.7f);
			k.uni(0, 5, k.in(0.15f, 0.35f));
			k.osc(1, k.any({T_WARMPAD, T_ANALOG, T_CHOIR}), 0.4f, 0.5f, 0, k.any({0, 7, 12}));
			k.uni(1, 3, 0.2f);
			k.filt(0, F_LP12, k.in(1200.f, 3000.f), 0.2f);
			k.beat(0, SH_SAW, D_4);
			k.swing(SRC_LFO1, k.in(0.8f, 1.f));
			k.sweep(SRC_LFO1, k.in(0.4f, 1.4f));
			break;
		case 2:  // OCTAVES: a line of two or four notes on one key
			k.osc(0, t, 0.5f, 0.8f, k.any({-1, 0}), 6);
			k.filt(0, k.any({F_LADDER, F_DIODE, F_LP12}), k.in(600.f, 1800.f), k.in(0.2f, 0.6f));
			k.beat(0, SH_SQUARE, k.any({D_8, D_4, D_8T}));
			k.pitch(SRC_LFO1, -6.f);  // the note, then its octave
			k.beat(1, SH_RAMP, k.any({D_16, D_16, D_8}));
			k.swing(SRC_LFO2, k.in(0.8f, 1.f));
			k.sweep(SRC_LFO2, k.in(0.6f, 1.6f));
			if (k.chance(0.5f)) {  // and the fifth, every second time
				k.v[oscP(0, OP_SEMI)] = 9.f, k.v[oscP(0, OP_FINE)] = 0.5f;
				k.beat(2, SH_SQUARE, k.any({D_BAR, D_2}));
				k.pitch(SRC_LFO3, -3.5f);
			}
			break;
		case 3:  // WOBBLE: its speed changes by itself
			k.osc(0, k.any({T_REESE, T_GROWL, T_ANALOG, T_HOOVER}), 0.5f, 0.75f, -1);
			k.uni(0, 3, 0.2f);
			k.osc(1, k.any({T_FM, T_ANALOG, T_GRIT}), 0.4f, 0.4f, -1);
			k.v[P_SUBLVL] = k.in(0.2f, 0.5f);
			k.filt(0, k.any({F_LADDER, F_LP12, F_FORMANT, Kit::circuit(2), Kit::circuit(3)}), k.in(350.f, 700.f), k.in(0.25f, 0.6f), 0.f, k.in(0.1f, 0.5f));
			k.beat(0, k.any({SH_SINE, SH_TRI, SH_RAMP}), k.any({D_8, D_8T, D_4, D_16}));
			k.sweep(SRC_LFO1, k.in(1.4f, 2.6f));
			k.link(SRC_LFO1, oscP(0, OP_POS), 0.25f);
			k.beat(1, SH_SH, k.any({D_2, D_4, D_BAR}));
			k.link(SRC_LFO2, lfoP(0, LF_RATE), 0.25f);
			break;
		case 4:  // ACID: a 303 that plays alone
			k.osc(0, k.any({T_ANALOG, T_ACID}), k.any({0, 1}) ? 0.5f : 0.75f, 0.85f, k.any({-1, 0}));
			k.filt(0, k.any({F_DIODE, Kit::circuit(0)}), k.in(350.f, 800.f), k.in(0.65f, 0.85f), 0.f, k.in(0.2f, 0.6f));
			k.beat(0, SH_RAMP, D_16);
			k.swing(SRC_LFO1, 0.9f);
			k.sweep(SRC_LFO1, k.in(0.7f, 1.5f));
			k.beat(1, SH_SH, k.any({D_16, D_8}));
			k.sweep(SRC_LFO2, k.in(0.8f, 1.6f));
			k.beat(2, SH_SINE, k.any({D_2BARS, D_4BARS, D_BAR}));
			k.sweep(SRC_LFO3, k.in(0.5f, 1.2f));
			break;
		case 5: {  // POLY: the same note in three times
			static const int kTime[4][3] = {{D_8, D_8D, D_4}, {D_16, D_8D, D_8}, {D_8T, D_8, D_4}, {D_8D, D_4D, D_16}};
			const int* tm = kTime[k.d.below(4)];
			for (int o = 0; o < kOsc; o++) {
				k.osc(o, o == 1 ? t : k.any({T_ANALOG, T_FM, T_PLUCK, T_COMB}), k.in(0.3f, 0.6f), 0.35f, o - 1);
				k.beat(o, SH_RAMP, tm[o]);
				k.link(lfoSource(o), oscP(o, OP_LEVEL), 0.35f);
				k.v[oscP(o, OP_PAN)] = o == 0 ? 0.f : (o == 1 ? -0.4f : 0.4f);
			}
			k.filt(0, F_LP12, k.in(1500.f, 4000.f), 0.25f);
			break;
		}
		default: {  // STEPS: a rhythm of sixteen drawn on CURVE A, another one at each GEN
			k.osc(0, t, 0.5f, 0.75f);
			k.uni(0, 3, 0.2f);
			k.osc(1, k.any({T_ANALOG, T_FM, T_BARS}), 0.5f, 0.4f, 0, k.any({0, 7, 12}));
			for (int i = 0; i < kCurvePts; i++)  // a place on the beat more often than one off it
				k.v[P_CURVEA + i] = k.chance(i % 4 == 0 ? 0.75f : (i % 2 == 0 ? 0.5f : 0.35f)) ? k.in(0.5f, 1.f) : -1.f;
			k.v[P_CURVEA + 2 * k.d.below(8)] = 1.f;
			k.beat(0, SH_CURVEA, k.any({D_BAR, D_BAR, D_2BARS}));
			k.swing(SRC_LFO1, 1.f);
			k.filt(0, k.any({F_LP12, F_LADDER, F_BP12}), k.in(700.f, 2000.f), k.in(0.2f, 0.6f));
			k.sweep(SRC_LFO1, k.in(0.6f, 1.8f));
			break;
		}
	}
}

inline void drone(Kit& k, int rc) {
	k.held(k.in(0.8f, 2.6f), k.in(1.2f, 3.2f));
	for (int o = 0; o < kOsc; o++)  // three slow swells that never meet
		k.lfo(o, k.any({SH_SINE, SH_TRI, SH_SMOOTH}), k.in(0.04f, 0.22f), LM_FREE);
	switch (rc) {
		case 0:  // TANPURA: four strings, the buzz goes round
			k.osc(0, k.any({T_PLUCK, T_STRINGS, T_BARS}), 0.4f, 0.7f, -1);
			k.osc(1, k.any({T_STRINGS, T_ACID, T_COMB}), 0.4f, 0.5f, -1, k.any({7, 7, 5}));
			k.osc(2, T_STRINGS, 0.5f, 0.4f, 0);
			for (int o = 0; o < kOsc; o++) {
				k.warp(o, W_BEND, 0.4f);
				k.link(lfoSource(o), oscP(o, OP_WARPAMT), 0.35f);
				k.link(lfoSource((o + 1) % kOsc), oscP(o, OP_LEVEL), 0.2f);
			}
			k.filt(0, F_COMBP, 130.8f, k.in(0.5f, 0.8f), 0.f, 0.f, 1.f);
			k.filt(1, F_LP12, k.in(1500.f, 3500.f), 0.2f);
			break;
		case 1:  // ENGINE: the hum of the ship
			k.osc(0, k.any({T_REESE, T_SUB, T_GRIT}), 0.5f, 0.75f, -2);
			k.uni(0, 4, k.in(0.15f, 0.35f));
			k.osc(1, k.any({T_METAL, T_COMB, T_DIGITAL}), 0.4f, 0.35f, -1, k.any({0, 1, 7}));
			k.warp(1, W_RM, k.in(0.3f, 0.9f));
			k.noise(k.in(0.05f, 0.2f), 1, 0.5f);
			k.lfo(3, SH_SINE, k.in(3.f, 11.f), LM_FREE);
			k.link(SRC_LFO4, oscP(0, OP_LEVEL), 0.15f);
			k.filt(0, k.any({F_LP12, Kit::circuit(3), Kit::circuit(14)}), k.in(350.f, 900.f), 0.3f, 0.f, k.in(0.2f, 0.5f));
			k.sweep(SRC_LFO1, 1.2f);
			break;
		case 2:  // SPACE
			k.osc(0, k.any({T_AIR, T_GLASS, T_WARMPAD}), 0.4f, 0.7f);
			k.uni(0, 7, k.in(0.2f, 0.4f));
			k.osc(1, k.any({T_CHOIR, T_BELLS, T_GONG}), 0.3f, 0.45f, 1, k.any({0, 7}));
			k.uni(1, 4, 0.25f);
			k.osc(2, T_ANALOG, 0.1f, 0.4f, -1);
			k.spect(0, S_SHEPARD, 0.4f);
			k.link(SRC_LFO1, oscP(0, OP_SPECTAMT), 0.4f);
			k.link(SRC_LFO2, oscP(1, OP_POS), 0.3f);
			k.link(SRC_LFO3, oscP(1, OP_LEVEL), 0.25f);
			k.noise(0.06f, 5, 0.6f);
			k.filt(0, F_LP12, k.in(1500.f, 4000.f), 0.15f);
			break;
		case 3:  // THROAT: one low voice, its harmonics whistle over it
			k.osc(0, k.any({T_VOXOO, T_VOWELS, T_GROWL}), 0.4f, 0.8f, -2);
			k.osc(1, T_ANALOG, 0.5f, 0.35f, -2);
			k.uni(1, 2, 0.08f);
			k.filt(0, F_BP12, k.in(600.f, 1300.f), k.in(0.8f, 0.92f), 0.f, 0.f, 0.2f);
			k.sweep(SRC_LFO1, k.in(1.f, 1.8f));
			k.filt(1, F_LP12, k.in(400.f, 900.f), 0.1f);
			k.v[P_ROUTE] = RT_PARALLEL;
			k.lfo(3, SH_SINE, k.in(4.f, 6.f));
			k.pitch(SRC_LFO4, k.in(0.05f, 0.25f));
			break;
		case 4:  // DEEPSEA
			k.osc(0, T_SUB, 0.3f, 0.8f, -1);
			k.osc(1, k.any({T_WARMPAD, T_VOXOO}), 0.3f, 0.45f, -1, k.any({0, 7}));
			k.uni(1, 5, 0.3f);
			k.noise(0.3f, k.any({1, 4, 5}), 0.5f);
			k.link(SRC_LFO1, P_NOISE, 0.2f);
			k.filt(0, F_LP12, k.in(350.f, 900.f), k.in(0.2f, 0.5f));
			k.sweep(SRC_LFO2, k.in(0.8f, 1.8f));
			k.link(SRC_LFO3, oscP(1, OP_LEVEL), 0.25f);
			break;
		default:  // BOWL: metal that sings under the hand
			k.osc(0, k.any({T_GONG, T_BELLS, T_FMBELL}), 0.3f, 0.7f, -1);
			k.uni(0, 2, 0.06f);
			k.spect(0, k.any({S_STRETCH, S_INHARM}), k.in(0.05f, 0.25f));
			k.osc(1, T_ANALOG, 0.f, 0.5f, -1);
			k.v[oscP(1, OP_FINE)] = k.in(0.02f, 0.06f);
			k.osc(2, T_GLASS, 0.2f, 0.3f, 0, k.any({7, 12, 8}));
			k.link(SRC_LFO1, oscP(0, OP_POS), 0.25f);
			k.link(SRC_LFO2, oscP(2, OP_LEVEL), 0.25f);
			k.lfo(3, SH_SINE, k.in(0.8f, 3.f), LM_FREE);
			k.link(SRC_LFO4, oscP(1, OP_LEVEL), 0.2f);
			k.filt(0, F_LP12, k.in(2500.f, 6000.f), 0.1f);
			break;
	}
}

/// A recipe of family `fam` in `v` (ONDE's defaults, no link), its values from `d`.
inline void body(float* v, int fam, int rc, uint32_t sd, float len, Dice& d) {
	Kit k{v, d};
	v[P_DRIFT] = 0.05f;
	v[P_VELAMP] = 0.5f;
	switch (fam) {
		case FAM_ZAP: zap(k, rc); break;
		case FAM_PERC: perc(k, rc); break;
		case FAM_HIT: hit(k, rc); break;
		case FAM_STAB: stab(k, rc); break;
		case FAM_WHOOSH: whoosh(k, rc); break;
		case FAM_GLITCH: glitch(k, rc); break;
		case FAM_BUBBLE: bubble(k, rc); break;
		case FAM_TRIPPY: trippy(k, rc); break;
		case FAM_ALIEN: alien(k, rc); break;
		case FAM_SIREN: siren(k, rc); break;
		case FAM_RISER: travel(k, rc, true, travelDiv(fam, sd, len)); break;
		case FAM_FALLER: travel(k, rc, false, travelDiv(fam, sd, len)); break;
		case FAM_PULSE: pulse(k, rc); break;
		default: drone(k, rc); break;
	}
	k.link(SRC_VEL, filtP(0, FP_CUTOFF), 0.06f);
	k.link(SRC_PRESS, filtP(0, FP_CUTOFF), k.in(0.08f, 0.2f));
}

/// The style on it: one of its tables, its circuits, its colour; then a die or two of ATELIER's (`more`: FREEDOM's).
inline void colour(float* v, int st, int fam, float more, Dice& d) {
	if (st < 0 || st >= kStyles)
		return;
	const Colour& c = kColour[st];
	const bool noisy = fam == FAM_PERC || fam == FAM_WHOOSH || fam == FAM_HIT;
	auto p = [&](float x) { return d.chance(std::min(0.9f, x * more)); };
	auto sounds = [&](int k) { return v[oscP(k, OP_LEVEL)] > 0.05f; };
	// A table of the style on the second oscillator, now and then on the first.
	auto tableOfStyle = [&]() {
		const Recipe& R = recipe(st, d.below(kRecipes));
		const int8_t t[3] = {R.t0, R.t0b, R.t1};
		return static_cast<int>(t[d.below(3)]);
	};
	for (int k = 0; k < 2 && !noisy; k++) {
		const int t = tableOfStyle();
		const bool put = p(k ? 0.45f : 0.22f);
		if (put && t >= 0 && sounds(k)) {
			v[oscP(k, OP_TABLE)] = Kit::tableAt(t);
			if (t == T_ANALOG)
				v[oscP(k, OP_POS)] = 0.25f * static_cast<float>(1 + d.below(3));
		}
	}
	const int type = static_cast<int>(v[filtP(0, FP_TYPE)]);
	if ((type == F_LP12 || type == F_LADDER) && p(0.35f)) {
		const int circuit = circuitOf(st, d, kCircuits);
		if (circuit != 11 && circuit != 12 && circuit != 13)  // the low-passes: the recipe asked for one
			v[filtP(0, FP_TYPE)] = static_cast<float>(F_MODEL + circuit);
	}
	const bool comb = type == F_COMBP || type == F_COMBN;  // its cutoff is a pitch
	if (type != F_OFF && !comb && type != F_FORMANT)
		v[filtP(0, FP_CUTOFF)] = clampf(v[filtP(0, FP_CUTOFF)] + 0.6f * c.cut, 0.15f, 1.f);
	v[filtP(0, FP_RESO)] = clampf(v[filtP(0, FP_RESO)] + 0.5f * c.reso, 0.f, 0.92f);
	v[filtP(0, FP_DRIVE)] = clampf(v[filtP(0, FP_DRIVE)] + 0.7f * c.drive, 0.f, 0.9f);
	if (c.width >= 0.f)
		v[P_WIDTH] = clamp01(0.35f + 0.5f * c.width);
	if (c.noise > 0.f && v[P_NOISE] < 0.01f && p(0.4f)) {
		v[P_NOISE] = 0.6f * c.noise;
		v[P_NOISETYPE] = static_cast<float>(c.noiseType);
	}
	// ATELIER's dice: a second table that comes in, a fold, one slow motion more.
	for (int k = 0; k < 2; k++)
		if (sounds(k) && v[P_TMORPH + k] < 0.01f && p(0.14f)) {
			v[P_TABLEB + k] = static_cast<float>(d.chance(0.5f) ? d.below(kTables) : kTableMoreAt + d.below(16));
			v[P_TMORPH + k] = 0.2f + 0.4f * d.uni();
		}
	if (p(0.12f)) {
		v[foldP(0, 0)] = 0.1f + 0.3f * d.uni();
		v[foldP(0, 1)] = 0.6f * (d.uni() - 0.5f);
		auto q = d;  // (29/12) its curve: SINE one time in two (dice of its own)
		if (q.uni() < 0.5f)
			v[P_FTYPE] = static_cast<float>(std::min(FK_COUNT - 1, static_cast<int>(q.uni() * FK_COUNT)));
	}
	if (p(0.25f)) {
		Kit k{v, d};
		const int l = kLfos + d.below(kLfosAll - kLfos);
		static const int kTo[] = {oscP(0, OP_POS), oscP(1, OP_POS), oscP(0, OP_PAN), P_FSPREAD};
		k.lfo(l, k.any({SH_SINE, SH_TRI, SH_SMOOTH, SH_SH}), k.in(0.1f, 3.f));
		k.link(lfoSource(l), d.pick(kTo), k.in(-0.35f, 0.35f));
	}
}

/// The effects: one of the family's, then one of the style's, of the family's or none.
inline void effects(FxState& fx, int st, int fam, float more, Dice& d) {
	for (auto& sl : fx.slot)
		sl.clear(), sl.pos = core::INS_POST;
	const Info& I = info(fam);
	int n = 0, count = 0;
	while (I.effects[count])
		count++;
	const int role = fam == FAM_TRIPPY || fam == FAM_DRONE || travels(fam) ? core::insdice::R_PAD : core::insdice::R_LEAD;
	int first = 0;
	auto put = [&](int f) {
		if (f <= core::IFX_NONE || !fxKeepsSound(f))
			return;
		core::insdice::Rng rng(d.next() | 1u);
		core::InsertState& s = fx.slot[n++];
		s.edit = 0;
		s.fx = static_cast<uint8_t>(f);
		core::insdice::drawSettings(s, f, role, rng);
		s.mix = 0.25f + 0.35f * rng.uniform();
	};
	if (d.chance(std::min(1.f, I.effectChance * (0.6f + 0.4f * more)))) {
		first = d.below(count);
		put(core::insertFind(I.effects[first]));
	}
	if (d.chance(std::min(0.9f, 0.45f * more)) && st >= 0 && st < kStyles) {
		if (d.chance(0.5f))
			put(core::insertFind(I.effects[(first + 1 + d.below(count - 1)) % count]));
		else if (fxDice(fx, n, kColour[st].fx[d.below(3)], role, d.next(), true) != core::IFX_NONE)
			n++;
	}
}

// --- the notes ------------------------------------------------------------------------------
/// What the family plays when GEN writes notes (ATELIER's scene, a track of LISIERE) in `p`, whose
/// length is set: false = a line of the style (Lines.hpp). `beats`: how long a RISER runs (its
/// line is as long: `p.len` changes, 64 steps at most). `bar`: the steps of a bar. `often` (1.6, law 2,
/// whose lines have two bars or four): never two bars in a row without a note.
template <class Scale>
inline bool line(Pattern& p, int fam, float beats, int bar, Dice& d, core::Liberty& freedom, const Scale& scale, int root, bool often = false) {
	auto key = [&](int deg, int base) { return static_cast<int8_t>(std::max(0, std::min(127, base + theory::degreePitch(scale, root, deg, 0)))); };
	auto hold = [&](int i, int n, int deg, int base) {  // a note held `n` steps from step `i`
		if (i >= p.len)
			return;
		p.s[i].note[0] = key(deg, base);
		p.s[i].vel = static_cast<uint8_t>(92 + d.below(24));
		p.s[i].gate = 4;
		for (int j = i + 1; j < std::min(p.len, i + n); j++)
			p.s[j].tie = 1;
	};
	bar = bar < 1 ? 16 : bar;
	bool empty = false;  // the bar before had no note
	auto rest = [&](int i) { return empty = i > 0 && !d.chance(0.6f) && !(often && empty); };
	switch (fam) {
		case FAM_RISER:
		case FAM_FALLER:
			p.len = std::max(1, std::min(static_cast<int>(kSeqSteps), static_cast<int>(std::lround(0.25f * beats * static_cast<float>(bar)))));
			hold(0, p.len, 0, 60);
			return true;
		case FAM_DRONE:
			hold(0, p.len, 0, 60);
			if (d.chance(0.5f))
				p.s[0].note[1] = key(4, 60);
			return true;
		case FAM_PULSE:
		case FAM_TRIPPY: {  // a note a bar (or half of one)
			static constexpr int kRoots[6] = {0, 5, 3, 4, 2, 6};
			const int span = d.chance(0.35f) ? std::max(1, bar / 2) : bar;
			for (int i = 0, n = 0; i < p.len; i += span, n++)
				hold(i, span, n == 0 ? 0 : freedom.degree(kRoots[d.below(6)]), fam == FAM_PULSE ? 48 : 60);
			return true;
		}
		case FAM_SIREN:  // now and then, a beat or two
			for (int i = 0, n = 0; i < p.len; i += bar, n++) {
				const int at = n == 0 && p.len <= bar ? d.below(2) * (bar / 2) : d.below(4) * std::max(1, bar / 4);
				if (!rest(i))
					hold(i + at, std::max(1, bar / 4) * (1 + d.below(2)), freedom.degree(d.chance(0.6f) ? 0 : 4), 60);
			}
			return true;
		case FAM_WHOOSH:  // one a bar, on the one or towards the next
		case FAM_HIT:
			for (int i = 0; i < p.len; i += bar) {
				if (rest(i))
					continue;
				const bool late = fam == FAM_WHOOSH && d.chance(0.5f);
				hold(i + (late ? bar / 2 : 0), std::max(1, bar / 2), 0, 60);
				if (fam == FAM_HIT && d.chance(0.3f))
					hold(i + bar - std::max(1, bar / 4), 1, freedom.degree(d.chance(0.5f) ? 0 : 4), 60);
			}
			return true;
		default: return false;  // ZAP PERC STAB GLITCH BUBBLE ALIEN: the style's rhythm
	}
}
/// (1.6) ALIEN, law 2: each note of the style's rhythm lasts until the next one, four steps at most. Its
/// voices take up to 0.7 s to speak and the style's gates, a sixteenth or less, cut them before: -30 LUFS in
/// the middle, -37 the quietest, where the other families play at -19 to -25.
inline void holdOn(Pattern& p) {
	for (int i = 0; i < p.len; i++) {
		if (!p.s[i].on())
			continue;
		p.s[i].gate = 4;
		for (int j = i + 1; j < std::min(p.len, i + 4) && !p.s[j].on(); j++)
			p.s[j].tie = 1;
	}
}
/// How long the RISER or FALLER in `v` runs, in beats (0: it is none).
inline float beatsOf(const float* v) {
	if (static_cast<int>(std::lround(v[lfoP(0, LF_MODE)])) != LM_1SHBPM)
		return 0.f;
	return kDivBeats[onde::Engine::divOf(v[lfoP(0, LF_RATE)])];
}
}  // namespace fams

/// The name of the recipe GEN drew (its line): the family's own, or one of the style's four.
inline int recipeIn(int st, int fam, uint32_t sd) { return fams::own(fam) ? fams::recipeOf(fam, sd) : recipeOf(st, sd); }
inline const char* recipeName(int st, int fam, int rc) {
	if (!fams::own(fam))
		return recipe(st, rc).name;
	const fams::Info& I = fams::info(fam);
	return I.name[rc < 0 || rc >= I.recipes ? 0 : rc];
}
}  // namespace atelier
