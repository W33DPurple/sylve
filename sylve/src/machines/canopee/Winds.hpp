#pragma once
// (2026-11-17, lot SONS3 acoustique) WINDS — the winds of CANOPEE, played by
// physical models (no sample, no oscillator). Pure C++17.
//
// THE INSTRUMENTS (MODEL). A bore (a delay line, its losses a linear-phase
// lowpass: BRIGHT) driven by the player's mouth through a nonlinear valve,
// after the waveguide models of J. O. Smith, P. Cook and G. Scavone (STK's
// Flute, Clarinet, Saxofony and Brass):
//   FLUTE     an air jet across the embouchure hole: the jet takes time to
//             cross (a second short line, EMBOUCH = how long against the
//             bore), it is blown in or out of the hole as the bore's pressure
//             pushes it (a cubic), and the air noise rides on it;
//   CLARINET  a single reed on a cylindrical bore closed at the reed: the
//             reed is a valve (its opening falls as the pressure across it
//             rises, EMBOUCH = how stiff), the bore reflects inverted, so
//             only the odd harmonics, and the overblow is the twelfth;
//   OBOE      a double reed, stiff, near the apex of a narrow conical bore
//             (the reed between two lines: a cone is a string of all the
//             harmonics), bright and nasal;
//   SAX       a single reed on a wide cone: the same model, the reed further
//             in, softer, rounder;
//   BRASS     the player's lips: a mass on a spring (a resonance at the note,
//             EMBOUCH = their tension) that opens as the pressure in the mouth
//             passes the pressure in the cup; the bore's modes are the
//             harmonics of the half-note, the lips pick theirs, and the
//             overblow takes the next partial (a fifth up), as on a natural
//             horn.
// BREATH is the pressure in the mouth, AIR the noise of the breath (in the
// valve, and heard at the embouchure), OVERBLOW how easily a strong breath
// leaves for the upper register (with the squeak of the jump; the breath must
// fall back a little to come down). VIBRATO is a vibrato of the breath (the
// loudness first, the pitch a little), VIB RATE its speed, VIB DLY when it
// comes. ATTACK the rise of the breath, TONGUE the bite of a tongued attack
// (with the velocity), RELEASE the end. PRESS: how much the pressure of the
// pads (aftertouch, per note) is the breath. The MOD wheel ("Breath") and
// the strip (STRIP = BREATH) blow too. PLAY: POLY (a section in chords),
// MONO, LEGATO (a note played while another is held is slurred, the same
// breath, the pitch moving for GLIDE; a note right after a note is tongued
// on a bore that still sounds).
//
//
// (2026-12-04, lot 0312, souffles) THE WINDS OF THE WORLD, after the five, at
// the end of MODEL (a patch of before keeps its number and its sound):
//   DUDUK     the Armenian duduk: a big flattened double reed (the ghamish,
//             cane, nearly as wide as a thumb), played soft and wide open, on
//             a cylindrical bore of apricot wood. A cylinder closed at the
//             reed: the CLARINET's valve and bore [Fletcher & Rossing, The
//             Physics of Musical Instruments, ch. 15; STK Clarinet, Cook and
//             Scavone], the reed softer and more open (a lower stiffness, a
//             larger rest opening), the bore's losses higher (the veiled, dark
//             tone), the breath heard; ORNAMENT = the scoop from under the
//             note a duduk player slides into.
//   SHAKU     the shakuhachi: end-blown bamboo, the jet on a sharp edge cut in
//             the rim, a bore open at both ends (every harmonic, the octave
//             overblown): the FLUTE's jet model [Fletcher & Rossing ch. 16;
//             STK Flute], the jet longer, much more air (the "muraiki", the
//             breath made a sound: ORNAMENT = its burst at the attack, and the
//             meri attack from under the note); MERI / KARI: the strip down
//             (STRIP = BEND) shades the edge with the chin, the pitch falls
//             and the tone darkens and breathes, as a meri does.
//   BANSURI   the bansuri: a transverse bamboo flute, six holes, low, sweet,
//             the jet short; ORNAMENT = the kan, the grace note from a whole
//             tone above that a Hindustani flautist flicks into a note (a pad
//             struck harder than 1 - ORNAMENT gets it: all of them at 100 %),
//             the meend is LEGATO's glide, the andolan the slow VIBRATO.
// (2026-12-25, moteurs 5) after them:
//   NEY       a reed cane blown across its bare rim, at the end: the jet model again, but the
//             player stays above the first register, so the note itself is weak under its second and
//             third harmonics, the breath always heard; his head moves the lip on the rim: a vibrato
//             of the PITCH, wide and slow; ORNAMENT = the note taken from under, with a puff.
//   ZURNA     a wide double reed all in the mouth on a wooden cone with a bell: the OBOE's two
//             lines, blown much harder; a loud pulse, the bell's strong band from 1 to 4 kHz, a drop
//             above 5 kHz [Campbell and Parks]; ORNAMENT = the trill of a finger that opens the note.
// ORNAMENT does nothing on the five before (their patches unchanged).
//
// Nothing is allocated after construction; every state is guarded.
#include "Waveguide.hpp"
#include "AddedEnv.hpp"  // (lot 19)

namespace winds {

using namespace phys;

enum Param {
	P_MODEL, P_BREATH, P_EMBOUCH, P_AIR, P_BRIGHT, P_OVERBLOW, P_VIBRATO, P_VIB_RATE,
	P_VIB_DELAY, P_ATTACK, P_TONGUE, P_RELEASE, P_PRESS, P_PLAY, P_GLIDE, P_STRIP,
	P_TUNE, P_VOLUME,
	P_ORNAMENT,  // (lot 0312) the world winds' ornament (after the others: a patch of before reads the same)
	P_COUNT
};
enum Model { M_FLUTE, M_CLARINET, M_OBOE, M_SAX, M_BRASS, M_DUDUK, M_SHAKU, M_BANSURI, M_NEY, M_ZURNA, M_COUNT };  // the numbers are saved: a new one goes last
constexpr int kModelsBefore = M_NEY;  // the list the locks of before were written over
/// (lot 0312) The winds of the world: they play the ornaments.
constexpr bool worldModel(int m) { return m >= M_DUDUK; }
enum Strip { STRIP_BEND, STRIP_BREATH };

constexpr ParamDef kParams[P_COUNT] = {
	{"Model", 0.f, M_COUNT - 1.f, 1.f, true, "FLUTE|CLARINET|OBOE|SAX|BRASS|DUDUK|SHAKU|BANSURI|NEY|ZURNA", KIND_SWITCH},
	{"Breath", 0.f, 1.f, 0.65f, false, nullptr, KIND_PERCENT},
	{"Embouch", 0.f, 1.f, 0.5f, false, nullptr, KIND_PERCENT},
	{"Air", 0.f, 1.f, 0.25f, false, nullptr, KIND_PERCENT},
	{"Bright", 0.f, 1.f, 0.5f, false, nullptr, KIND_PERCENT},
	{"Overblow", 0.f, 1.f, 0.4f, false, nullptr, KIND_PERCENT},
	{"Vibrato", 0.f, 1.f, 0.3f, false, nullptr, KIND_PERCENT},
	{"Vib Rate", 0.f, 1.f, 0.5f, false, nullptr, KIND_PERCENT},
	{"Vib Dly", 0.f, 1.f, 0.3f, false, nullptr, KIND_DIAL},
	{"Attack", 0.f, 1.f, 0.25f, false, nullptr, KIND_DIAL},
	{"Tongue", 0.f, 1.f, 0.5f, false, nullptr, KIND_PERCENT},
	{"Release", 0.f, 1.f, 0.3f, false, nullptr, KIND_DIAL},
	{"Press", 0.f, 1.f, 0.7f, false, nullptr, KIND_PERCENT},
	{"Play", 0.f, 2.f, 0.f, true, kPlaySteps, KIND_SWITCH},
	{"Glide", 0.f, 1.f, 0.15f, false, nullptr, KIND_DIAL},
	{"Strip", 0.f, 1.f, 0.f, true, "BEND|BREATH", KIND_SWITCH},
	{"Tune", -1.f, 1.f, 0.f, false, nullptr, KIND_BIPOLAR},  // +-50 cents
	{"Volume", 0.f, 1.f, 0.7f, false, nullptr, KIND_PERCENT},
	{"Ornament", 0.f, 1.f, 0.5f, false, nullptr, KIND_PERCENT},
};

/// Each model: the level that brings it to the others' loudness (measured),
/// the upper register (the harmonic the overblow goes to), how much of the
/// air noise is heard at the embouchure.
struct ModelInfo {
	const char* name;
	float level;
	int upper;      // 2: the octave, 3: the twelfth; the brass: its next partial (x 1.5)
	float airOut;
};
constexpr ModelInfo kModels[M_COUNT] = {
	{"FLUTE", 0.94f, 2, 0.25f},
	{"CLARINET", 1.36f, 3, 0.05f},
	{"OBOE", 1.23f, 2, 0.04f},
	{"SAX", 1.03f, 2, 0.06f},
	{"BRASS", 2.37f, 2, 0.02f},
	// (lot 0312) the winds of the world
	{"DUDUK", 2.47f, 3, 0.10f},
	{"SHAKU", 1.24f, 2, 0.45f},
	{"BANSURI", 0.98f, 2, 0.22f},
	{"NEY", 1.6f, 2, 0.5f},
	{"ZURNA", 1.7f, 2, 0.15f},
};
/// (lot 0312) What the world winds change of the model they are made on: the
/// reed's rest opening and stiffness (DUDUK, on the clarinet's valve), the
/// jet's share of the loop and the slope of its deflection (SHAKU, BANSURI,
/// on the flute's), the noise of the breath in the valve, the bore's losses
/// at BRIGHT 0 and 1, the colour's corner (Hz at BRIGHT 0) and its span
/// (octaves), the ornament (semitones at its start, its time constant in s).
struct WorldShape {
	float reedRest, reedStiff;  // DUDUK
	float jetPos, jetSlope;     // SHAKU, BANSURI
	float noise, noiseAir;
	float lossDark, lossOpen;
	float toneHz, toneOct;
	float ornSemis, ornTau;
	float vibPitch;  // the pitch the VIBRATO moves (semitones a side)
	float bandHz, bandQ, band, dry;  // the bell or the rim: a band of its own, and what is left of the rest
};
constexpr WorldShape kWorld[M_COUNT - M_DUDUK] = {
	{0.76f, 0.22f, 0.f, 0.f, 0.05f, 0.30f, 0.92f, 0.6f, 700.f, 2.6f, -1.0f, 0.12f, 0.07f, 0.f, 0.f, 0.f, 1.f},     // DUDUK: soft wide reed, veiled
	{0.f, 0.f, 0.45f, 0.30f, 0.20f, 0.55f, 0.85f, 0.45f, 1100.f, 3.2f, -1.5f, 0.10f, 0.07f, 0.f, 0.f, 0.f, 1.f},   // SHAKU: long jet, a lot of air
	{0.f, 0.f, 0.45f, 0.30f, 0.10f, 0.35f, 0.80f, 0.40f, 1300.f, 3.4f, 2.0f, 0.006f, 0.07f, 0.f, 0.f, 0.f, 1.f},   // BANSURI: sweet; the kan from above
	{0.f, 0.f, 0.45f, 0.34f, 0.16f, 0.60f, 0.60f, 0.25f, 1700.f, 2.6f, -0.8f, 0.06f, 0.35f, 0.f, 0.f, 0.f, 1.f},  // NEY: the band follows the note (below)
	{0.f, 0.f, 0.36f, 0.42f, 0.02f, 0.10f, 0.35f, 0.02f, 3200.f, 1.6f, 1.0f, 0.01f, 0.30f, 1900.f, 0.9f, 1.5f, 0.45f},  // ZURNA: the bell
};
inline const WorldShape& world(int m) { return kWorld[m >= M_DUDUK && m < M_COUNT ? m - M_DUDUK : 0]; }

constexpr int kVoices = 8;
constexpr int kBlock = 8;

struct Voice {
	Line<8192> bore;  // the bore (BRASS: two periods; SAX, OBOE: from the reed to the bell)
	Line<2048> aux;   // FLUTE: the jet; SAX, OBOE: from the reed to the apex
	Smooth lp;
	Biquad lip;
	DcBlock dc;
	LowPass tone;
	Glide pitch;
	Vibrato vib;
	int key = -1;
	bool gate = false, active = false, snap = true;
	float vel = 0.8f, env = 0.f, t = 0.f, press = 0.f, level = 0.f;
	int quiet = 0;
	int reg = 1;          // the register: 1, or the model's upper
	int split = 0;        // samples of the squeak of a register jump
	float dip = 0.f;      // the tongue's stop on a bore that sounds (0..1)
	float boreLen = 100.f, auxLen = 30.f, dBore = 0.f, dAux = 0.f;
	float vibNow = 0.f;
	float prev = 0.f;     // the last output (the radiation)
	float off = 0.f;      // seconds since the key was let go
	float orn = 0.f;      // (lot 0312) the ornament's pitch offset now (semitones)
	float kan = 0.f;      // seconds the bansuri's grace note still holds
	float burst = 0.f;    // the shakuhachi's muraiki at the attack (0..1)
	float reedLift = 0.f; // ZURNA: only on an empty bore
	float push = 0.f;     // (lot 19) DECAY: what is left of the louder start (1..0)
	bool pushUp = false;  // a tongued note: it comes back in 4 ms
	int pushWait = 0;     // samples before it falls (the ATTACK goes first)
	void clear() {
		bore.clear();
		aux.clear();
		lp.reset();
		lip.reset();
		dc.reset();
		tone.reset();
		prev = 0.f;
	}
};

struct Engine {
	float v[P_COUNT] = {};
	float sr = 48000.f;
	Voice voice[kVoices];
	Keys<kVoices> keys;
	Noise noise;
	int block = 0;
	float keptAt = -1.f, keptRel = -1.f, keptSr = 0.f, keptA = 0.f, keptR = 0.f, keptDip = 0.f, keptBurst = 0.f;  // (corr3) the exp() of process(), made again when a setting moves
	float bendSemis = 0.f, stripAmount = 0.f, wheel = 1.f;
	/// (lot 19) DECAY (0..1, set by the host): each breath starts louder than BREATH holds it and
	/// falls to it in that time; 0 = none, the note of before. A slur is the same breath. No louder
	/// start at full BREATH, the more under it.
	float decay = 0.f;
	float keptDecay = -1.f, pushFall = 0.f, pushLift = 0.f;

	Engine() {
		for (int p = 0; p < P_COUNT; p++)
			v[p] = kParams[p].def;
		setSampleRate(48000.f);
	}
	void setSampleRate(float rate) {
		sr = rate > 8000.f ? rate : 48000.f;
		for (Voice& vo : voice)
			vo.dc.set(sr);
	}
	int model() const { return static_cast<int>(clampf(std::round(v[P_MODEL]), 0.f, M_COUNT - 1.f)); }
	int strip() const { return static_cast<int>(clampf(std::round(v[P_STRIP]), 0.f, 1.f)); }
	float bend() const { return bendSemis; }  // (corr3) Fine, the glides and the links, whatever Strip says

	bool sounding(int i) const { return voice[i].active; }
	void noteOn(int key, int velocity) {
		const int play = static_cast<int>(clampf(std::round(v[P_PLAY]), 0.f, PLAY_COUNT - 1.f));
		if (play != keys.mode)
			allOff();  // PLAY turned with a chord held: its voices are let go, nothing else would
		keys.setMode(play);
		keys.on(key, velocity, [&](int i) { return sounding(i); }, [&](int i, int k, int vel, int art) { start(i, k, vel, art); });
	}
	void noteOff(int key) {
		keys.off(key, [&](int i, int k, int vel, int art) { start(i, k, vel, art); }, [&](int i) { voice[i].gate = false; });
	}
	void allOff() {
		keys.allOff([&](int i) { voice[i].gate = false; });
	}
	int gated() const { return keys.gated(); }

	void start(int i, int key, int velocity, int art) {
		Voice& vo = voice[i];
		float note = static_cast<float>(key);
		if (velocity > 0)
			vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.key = key;
		vo.gate = true;
		if (art == ART_SLUR && vo.active) {
			// A slur: the same breath, the fingers (or the slide, the lips) move.
			vo.pitch.slide(note, 0.012f + 0.3f * v[P_GLIDE] * v[P_GLIDE], sr);
			return;
		}
		bool fresh = art == ART_FRESH || !vo.active;
		if (fresh) {
			vo.clear();
			vo.pitch.set(note);
			vo.env = 0.f;
			vo.reg = 1;
			vo.vib.start(1.f + 0.06f * noise.next(), noise.uni());
			vo.snap = true;
			vo.dip = 0.f;
		}
		else {
			vo.pitch.jump(note, sr);
			vo.dip = 1.f;  // the tongue stops the reed a moment
		}
		ornament(vo);
		// In legato mode the slot stays active long after the pressure has gone.
		bool rested = fresh || (vo.env < 0.1f && vo.level < 0.01f);
		vo.reedLift = rested && model() == M_ZURNA ? 13.5f * vo.vel * std::min(1.f, 130.f / noteHz(note)) : 0.f;
		vo.active = true;
		vo.t = 0.f;
		if (fresh)  // (lot 19)
			vo.push = decay > 0.f ? 1.f : 0.f;
		vo.pushUp = !fresh && decay > 0.f;
		vo.pushWait = static_cast<int>(2.f * (0.006f + 0.5f * v[P_ATTACK] * v[P_ATTACK]) * sr);
		vo.quiet = 0;
		vo.level = 0.f;
	}

	/// (lot 0312) The ornament of a world wind at a tongued or a fresh attack:
	/// the DUDUK's scoop and the SHAKU's meri attack from under the note, as
	/// deep as ORNAMENT and the velocity; the BANSURI's kan from a whole tone
	/// above, when the pad is struck harder than 1 - ORNAMENT.
	void ornament(Voice& vo) {
		vo.orn = vo.kan = vo.burst = 0.f;
		const int m = model();
		if (!worldModel(m))
			return;
		float o = clamp01(v[P_ORNAMENT]);
		const WorldShape& w = world(m);
		if (m == M_BANSURI) {
			if (o > 0.f && vo.vel >= 1.f - o) {
				vo.orn = w.ornSemis;
				vo.kan = 0.025f + 0.035f * o;
			}
			return;
		}
		if (m == M_ZURNA) {  // one grace note at half travel, a trill at full travel
			vo.orn = 0.f;
			vo.kan = o > 0.02f ? 0.035f + 0.24f * o * o : 0.f;
			return;
		}
		vo.orn = w.ornSemis * o * (0.4f + 0.6f * vo.vel);
		if (m == M_SHAKU || m == M_NEY)
			vo.burst = (m == M_NEY ? 0.6f : 1.f) * o * vo.vel;
	}

	/// The lengths of the bore and of the jet / the apex, for the pitch `f`
	/// (Hz) in register `reg`, model `m`; the lips' resonance (BRASS).
	void lengths(Voice& vo, int m, float f, float emb, float lpGainUnused) {
		(void) lpGainUnused;
		float per = sr / f;
		float target = 0.f, aux = 0.f;
		float k = static_cast<float>(vo.reg);
		switch (m) {
			case M_CLARINET:
			case M_DUDUK:
				// Closed at the reed, inverted at the bell: half the period a way.
				target = 0.5f * per / k - Smooth::kDelay;
				break;
			case M_FLUTE:
			case M_OBOE:
			case M_SAX:
			case M_SHAKU:
			case M_BANSURI:
			case M_NEY:
			case M_ZURNA: {
				float pos = dbgPos > 0.f ? dbgPos
				                         : (m == M_OBOE ? kOboePos : (m == M_SAX ? kSaxPos : (worldModel(m) ? world(m).jetPos : kFlutePos)));
				float loop = per / k - Smooth::kDelay;
				target = (1.f - pos) * loop;
				aux = pos * loop;
				break;
			}
			default: {  // BRASS: the bore's modes on f / 2; the lips on f (x 1.5 overblown)
				float w = kTwoPi * f / sr;
				target = 2.f * per - Smooth::kDelay - dcDelay(vo.dc.r, w);
				// EMBOUCH: the lips' tension as their damping (a slack buzz .. a tight
				// ring); their tuning stays on the partial (measured: a tension that
				// detunes them by 2 % already lets the bore pull the note away).
				float lipHz = f * (vo.reg > 1 ? 1.5f : 1.f);
				vo.lip.resonance(lipHz, 0.9955f + 0.003f * emb, sr);
				break;
			}
		}
		target = clampf(target, Line<8192>::kMin, Line<8192>::kMax);
		aux = clampf(aux, Line<2048>::kMin, Line<2048>::kMax);
		if (vo.snap) {
			vo.boreLen = target;
			vo.auxLen = aux;
			vo.dBore = vo.dAux = 0.f;
		}
		else {
			vo.dBore = (target - vo.boreLen) / static_cast<float>(kBlock);
			vo.dAux = (aux - vo.auxLen) / static_cast<float>(kBlock);
		}
	}
	/// The delay of the DC blocker at the angle w, in samples.
	static float dcDelay(float r, float w) {
		if (w < 1e-5f)
			return 0.f;
		// arg(1 - e^-jw) - arg(1 - r e^-jw), the minus of which is the delay.
		float a1 = std::atan2(std::sin(w), 1.f - std::cos(w));
		float a2 = std::atan2(r * std::sin(w), 1.f - r * std::cos(w));
		return -(a1 - a2) / w;
	}
	/// The pressure in the mouth for a drive `u` (0..1.3, the tongue added),
	/// in each model's playing window (measured: where it speaks in tune from
	/// a whisper to full; tests). `debugP` >= 0: that pressure (calibration).
	static constexpr float kFlutePos = 0.45f, kFluteSlope = 0.3f;
	static constexpr float kSaxPos = 0.45f, kSaxSlope = 0.32f, kOboePos = 0.36f, kOboeSlope = 0.36f;
	float debugP = -1.f;
	float meri = 0.f;  // (lot 0312) the SHAKU's meri now (0..1, the strip down)
	// Calibration (tests and tools only).
	float dbgLipBias = 0.35f, dbgLipGain = -8.f, dbgPos = -1.f, dbgSlope = -1.f;
	/// The window of each model (measured, tests): its low end speaks softly
	/// in tune over the compass, its high end is the most it takes before it
	/// chokes or jumps; a stiffer reed (EMBOUCH) wants less.
	float mouthP(int m, float u, float emb) const {
		if (debugP >= 0.f)
			return debugP;
		float lo = 0.f, hi = 1.f;
		switch (m) {
			case M_FLUTE: lo = 0.76f - 0.12f * emb; hi = lo + 0.26f; break;
			case M_CLARINET: lo = 0.7f - 0.2f * emb; hi = lo + 0.27f; break;
			case M_OBOE: lo = 0.64f - 0.1f * emb; hi = lo + 0.24f; break;
			case M_SAX: lo = 0.68f - 0.12f * emb; hi = lo + 0.3f; break;
			case M_DUDUK: lo = 0.66f - 0.15f * emb; hi = lo + 0.2f; break;
			case M_SHAKU: lo = 0.74f - 0.12f * emb; hi = lo + 0.26f; break;
			case M_BANSURI: lo = 0.72f - 0.12f * emb; hi = lo + 0.18f; break;
			case M_NEY: lo = 0.70f - 0.12f * emb; hi = lo + 0.2f; break;
			case M_ZURNA: lo = 0.5f - 0.06f * emb; hi = 0.72f - 0.08f * emb; break;  // it chokes past 0.83 (soft reed) .. 0.72 (hard)
			default: lo = 0.55f; hi = 1.15f; break;
		}
		return lo + (hi - lo) * clampf(u / 1.3f, 0.f, 1.f);
	}

	void slow(const float* pressNote, float pressMost) {
		int m = model();
		float dt = static_cast<float>(kBlock) / sr;
		float vibRate = 4.f + 2.5f * clamp01(v[P_VIB_RATE]);
		float vibDelay = 1.f * clamp01(v[P_VIB_DELAY]) * clamp01(v[P_VIB_DELAY]);
		float tune = 0.5f * clampf(v[P_TUNE], -1.f, 1.f);
		float br = clamp01(v[P_BRIGHT]);
		// The flute's bore is darker (a soft jet: few upper harmonics).
		float lpMix = clamp01((m == M_FLUTE ? 0.55f + 0.45f * (1.f - br) : 0.1f + 0.9f * (1.f - br)) * std::sqrt(sr / 48000.f));
		float emb = clamp01(v[P_EMBOUCH]);
		float pressCoef = 1.f - std::exp(-dt / 0.005f);
		LowPass toneSet;
		toneSet.set(1500.f * std::exp2(3.6f * br), sr);
		// (lot 0312) The world winds: their own losses and colour; the SHAKU's
		// meri (the strip down shades the edge: darker, more air).
		meri = 0.f;
		if (worldModel(m)) {
			const WorldShape& w = world(m);
			if (m == M_SHAKU)
				meri = strip() == STRIP_BEND ? clamp01(-stripAmount) : 0.f;  // (corr3) the finger's own, not a line going down
			lpMix = clamp01((w.lossOpen + (w.lossDark - w.lossOpen) * (1.f - br) + 0.f * meri) * std::sqrt(sr / 48000.f));
			toneSet.set(w.toneHz * std::exp2(w.toneOct * br) * (1.f - 0.8f * meri), sr);
		}
		const float ornC = worldModel(m) ? 1.f - std::exp(-dt / world(m).ornTau) : 1.f;
		for (Voice& vo : voice) {
			if (!vo.active)
				continue;
			float pr = keys.mode == PLAY_POLY && vo.key >= 0 && vo.key < 128 && pressNote ? pressNote[vo.key] : pressMost;
			vo.press += (clamp01(pr) - vo.press) * pressCoef;
			float note = vo.pitch.step(kBlock);
			if (m == M_ZURNA) {
				if (vo.kan > 0.f)
					vo.kan -= dt;
				vo.orn = vo.kan > 0.f && std::fmod(vo.t * 9.f, 1.f) < 0.5f ? 2.f : 0.f;
			}
			else if (vo.kan > 0.f)  // (lot 0312) the bansuri's grace note holds, then falls fast
				vo.kan -= dt;
			else
				vo.orn -= ornC * vo.orn;
			note += vo.orn;
			vo.vibNow = vo.vib.step(dt, 1.f, vibRate, vibDelay, noise);
			float vibPitch = (worldModel(m) ? world(m).vibPitch : 0.07f) * clamp01(v[P_VIBRATO]) * vo.vibNow;  // up to +-7 cents (the ney's head: 35)
			float f = clampf(noteHz(note + bend() + tune + vibPitch), 16.f, 0.12f * sr);
			if (vo.lp.m != lpMix)
				vo.lp.set(lpMix);
			vo.tone.a = toneSet.a;
			lengths(vo, m, f, emb, 0.f);
			if (m == M_NEY)  // the rim favours the second and third harmonics
				vo.lip.bandPass(clampf(2.4f * f, 200.f, 6000.f), 1.6f, sr);
			else if (m == M_ZURNA)
				vo.lip.bandPass(world(m).bandHz * std::exp2(1.2f * (emb - 0.5f)), world(m).bandQ, sr);  // tight lips, a sharper cry (est.)
			vo.snap = false;
		}
	}

	void process(float& l, float& r, const float* pressNote = nullptr, float pressMost = 0.f) {
		keys.clock++;
		if (--block <= 0) {
			block = kBlock;
			slow(pressNote, pressMost);
		}
		const int m = model();
		const ModelInfo& mi = kModels[m];
		float att = 0.006f + 0.5f * v[P_ATTACK] * v[P_ATTACK];
		float rel = 0.02f + 1.2f * v[P_RELEASE] * v[P_RELEASE];
		if (att != keptAt || rel != keptRel || sr != keptSr || decay != keptDecay) {
			keptAt = att, keptRel = rel, keptSr = sr, keptDecay = decay;
			pushFall = 1.f - std::exp(-3.f / (ownpoly::addedFall(decay) * sr));  // (lot 19)
			pushLift = 1.f / (0.004f * sr);
			keptA = std::exp(-1.f / (att * sr));
			keptR = std::exp(-1.f / (rel * sr));
			keptDip = std::exp(-1.f / (0.018f * sr));
			keptBurst = std::exp(-1.f / (0.12f * sr));  // (lot 0312) the muraiki dies in ~0.12 s
		}
		float aC = 1.f - keptA;
		float rC = 1.f - keptR;
		float dipC = 1.f - keptDip;
		float breath = clamp01(v[P_BREATH]);
		float pd = clamp01(v[P_PRESS]);
		float air = clamp01(v[P_AIR]);
		float tongue = clamp01(v[P_TONGUE]);
		float vibAmt = 0.25f * clamp01(v[P_VIBRATO]);
		float emb = clamp01(v[P_EMBOUCH]);
		float wheelK = 0.3f + 0.7f * clamp01(wheel);
		float stripK = strip() == STRIP_BREATH ? 1.f + 0.8f * clampf(stripAmount, -1.f, 1.f) : 1.f;
		float ob = clamp01(v[P_OVERBLOW]);
		float thrUp = 1.22f - 0.62f * ob, thrDown = thrUp - 0.14f;
		float dt = 1.f / sr;
		const float burstC = keptBurst;
		float sumL = 0.f, sumR = 0.f;
		int slotIndex = 0;
		for (Voice& vo : voice) {
			float pan = 0.18f * static_cast<float>((slotIndex++ % 4) - 1.5f) / 1.5f;
			if (!vo.active)
				continue;
			vo.t += dt;
			vo.off = vo.gate ? 0.f : vo.off + dt;
			// Let go long enough: the bore is damped out (it always dies by itself).
			const float kill = (!vo.gate && vo.off > 5.f * rel + 0.5f) ? 0.995f : 1.f;
			if (!vo.gate && vo.off > 5.f * rel + 1.f) {
				vo.clear();  // half a second of that: nothing is left to hear
				vo.active = false;
				vo.key = -1;
				continue;
			}
			vo.env += (vo.gate ? aC * (1.f - vo.env) : -rC * vo.env);
			vo.dip -= dipC * vo.dip;
			// The drive of the breath: BREATH, the pressure (PRESS of it), the tongue.
			float accent = tongue * vo.vel * std::exp(-vo.t / 0.035f);
			float drive = (breath * (1.f - 0.55f * pd) + pd * vo.press) * (0.7f + 0.3f * vo.vel) * wheelK * stripK;
			drive = clampf(drive, 0.f, 1.3f);
			// The register: up past the threshold, down a little under it.
			if (ob > 0.f && vo.gate) {
				int up = mi.upper;
				if (vo.reg == 1 && drive > thrUp) {
					vo.reg = up;
					vo.split = static_cast<int>(0.025f * sr);
				}
				else if (vo.reg > 1 && drive < thrDown) {
					vo.reg = 1;
					vo.split = static_cast<int>(0.018f * sr);
					// Down: the bore lets go of its upper mode (a player's breath
					// stops a moment), so the low note speaks again from its own.
					for (float& x : vo.bore.buf)
						x *= 0.05f;
					for (float& x : vo.aux.buf)
						x *= 0.05f;
				}
			}
			else if (ob <= 0.f)
				vo.reg = 1;
			float squeak = 0.f;
			if (vo.split > 0) {
				vo.split--;
				squeak = 1.f;
			}
			float vib = 1.f + vibAmt * vo.vibNow;
			float shape = vo.env * (1.f - 0.7f * vo.dip) * (1.f - 0.25f * squeak) * vib;
			float n = noise.next();
			vo.boreLen += vo.dBore;
			vo.auxLen += vo.dAux;
			float out = 0.f;
			switch (m) {
				case M_CLARINET:
				case M_DUDUK: {
					// (lot 0312) DUDUK: the big soft reed, wide open at rest.
					const bool duduk = m == M_DUDUK;
					float P = shape * mouthP(m, drive + 0.4f * accent, emb);
					P += P * ((duduk ? world(m).noise : 0.03f) + (duduk ? world(m).noiseAir : 0.25f) * air + 0.5f * squeak) * n;
					float bo = vo.bore.read(vo.boreLen);
					float pdiff = -0.95f * bo - P;
					float reed = duduk ? clampf(world(m).reedRest - (world(m).reedStiff + 0.08f * emb) * pdiff, -1.f, 1.f)
					                   : clampf(0.7f - (0.29f + 0.08f * emb) * pdiff, -1.f, 1.f);
					vo.bore.write(kill * vo.lp.process(P + pdiff * reed));
					out = bo;
					break;
				}
				case M_FLUTE:
				case M_OBOE:
				case M_SAX:
				case M_SHAKU:
				case M_BANSURI:
				case M_NEY:
				case M_ZURNA: {
					bool oboe = m == M_OBOE, flute = m == M_FLUTE, wjet = worldModel(m);
					float P = shape * mouthP(m, drive + 0.4f * accent, emb);
					if (m == M_ZURNA) {
						// A tongued note needs enough pressure to start the reed in the low register.
						P += shape * accent * 0.55f;
						P = std::min(P, 0.79f - 0.1f * emb - 0.06f * air);
					}
					float nz = wjet ? world(m).noise + world(m).noiseAir * air + 0.8f * vo.burst
					                : (flute ? 0.12f : 0.03f) + (flute ? 0.4f : 0.22f) * air;
					P += P * (nz + 0.5f * squeak) * n;
					float bell = vo.bore.read(vo.boreLen);
					float apex = vo.aux.read(vo.auxLen);
					float temp = -0.95f * bell;
					float at = temp - apex;
					float pdiff = P - at;
					float slope = dbgSlope > 0.f ? dbgSlope : (oboe ? kOboeSlope : kSaxSlope) + 0.06f * (emb - 0.5f);
					if (flute || wjet)
						slope = dbgSlope > 0.f ? dbgSlope : (wjet ? world(m).jetSlope : kFluteSlope) + 0.06f * (emb - 0.5f);
					float reed = clampf(0.7f + slope * pdiff, -1.f, 1.f);
					vo.aux.write(temp);
					vo.bore.write(kill * vo.lp.process(P - pdiff * reed - temp));
					out = at;
					break;
				}
				default: {  // BRASS
					float P = shape * mouthP(m, drive + 0.4f * accent, emb);
					P += P * (0.02f + 0.15f * air + 0.3f * squeak) * n;
					float mouth = 0.3f * P;
					float boreP = 0.85f * vo.bore.read(vo.boreLen);
					// The lips' opening: half open at rest, swung by their resonance.
					float dp = clampf(dbgLipBias + dbgLipGain * vo.lip.process(mouth - boreP), 0.f, 1.f);
					float y = dp * mouth + (1.f - dp) * boreP;
					vo.bore.write(kill * vo.lp.process(vo.dc.process(y)));
					out = 1.6f * boreP;
					break;
				}
			}
			(void) emb;
			// The radiation (the highs leave the bell, the lows stay), the colour, the air heard.
			float rad = out - 0.55f * vo.prev;
			vo.prev = out;
			float airHeard = mi.airOut * air;
			if (worldModel(m)) {  // (lot 0312) the muraiki and the meri heard at the edge
				airHeard = mi.airOut * (air + 0.1f * meri + 1.5f * vo.burst);
				vo.burst *= burstC;
			}
			float body = rad;
			if (m == M_NEY)
				body = 0.35f * rad + 2.f * vo.lip.process(rad);
			else if (m == M_ZURNA) {
				// (lot 26) its reed held at the choke gives one steady pressure: the breath is heard at the bell
				body = (1.f + vibAmt * vo.vibNow) * (world(m).dry * rad + world(m).band * (1.f + 1.5f * vibAmt * vo.vibNow) * vo.lip.process(rad));
				// Let the tongued transient through while the bore builds up.
				float onset = std::max(0.f, 1.f - 4.f * vo.t);
				body *= 1.f + vo.reedLift * tongue * onset * onset * (1.f - vo.dip);
			}
			float y = vo.tone.process(body) + airHeard * vo.env * (0.4f + drive) * n * 0.25f;
			if (!(std::fabs(y) < 50.f) || !(std::fabs(vo.bore.at(1)) < 50.f)) {
				vo.clear();
				vo.active = false;
				continue;
			}
			float heard = y;
			if (vo.push > 0.f || vo.pushUp) {  // (lot 19) DECAY
				if (vo.pushUp) {
					vo.push += pushLift;
					if (vo.push >= 1.f) {
						vo.push = 1.f;
						vo.pushUp = false;
					}
				}
				else if (vo.pushWait > 0)
					vo.pushWait--;
				else {
					vo.push -= pushFall * vo.push;
					if (vo.push < 1e-4f)
						vo.push = 0.f;
				}
				const float most = breath > 0.64f ? 1.f / (breath * breath) : 2.44f;  // +7.7 dB at the most
				heard *= 1.f + (most - 1.f) * vo.push;
			}
			sumL += heard * (1.f - pan);
			sumR += heard * (1.f + pan);
			float a = std::fabs(y);
			vo.level += 0.01f * (a - vo.level);
			if (!vo.gate && vo.env < 1e-3f && vo.level < 2e-5f) {
				if (++vo.quiet > static_cast<int>(0.05f * sr)) {
					vo.active = false;
					vo.key = -1;
				}
			}
			else
				vo.quiet = 0;
		}
		float level = kLevel * mi.level * 1.4f * clamp01(v[P_VOLUME]);
		l = finite(softLimit(level * sumL, 10.f));
		r = finite(softLimit(level * sumR, 10.f));
	}
	static constexpr float kLevel = 3.f;  // with each model's level: a triad of the default sound near -18 dB re 10 V

	// --- GEN and MUTATE --------------------------------------------------------------------------
	// (lot 0312) DUDUK, SHAKU, BANSURI after the six: the winds of the world.
	enum GenStyle { G_SOLO, G_BREATHY, G_REEDS, G_HORNS, G_SECTION, G_WILD, G_DUDUK, G_SHAKU, G_BANSURI, G_NEY, G_ZURNA, G_COUNT };
	static const char* genName(int s) {
		static const char* const n[G_COUNT] = {"SOLO", "BREATHY", "REEDS", "HORNS", "SECTION", "WILD", "DUDUK", "SHAKU", "BANSURI", "NEY", "ZURNA"};
		return n[s >= 0 && s < G_COUNT ? s : 0];
	}
	uint32_t rng = 1u;
	float rnd() {
		rng = rng * 1664525u + 1013904223u;
		return static_cast<float>(rng >> 8) * (1.f / 16777216.f);
	}
	/// A new sound of style `style` (STRIP, TUNE, VOLUME stay).
	void gen(uint32_t seed, int style) {
		rng = seed * 2654435761u + 0x2F1B3C4Du;
		auto in = [&](float a, float b) { return a + (b - a) * rnd(); };
		const float keep[3] = {v[P_STRIP], v[P_TUNE], v[P_VOLUME]};
		for (int p = 0; p < P_COUNT; p++)
			v[p] = kParams[p].def;
		v[P_MODEL] = std::floor(in(0.f, 4.99f));
		v[P_BREATH] = in(0.5f, 0.8f);
		v[P_EMBOUCH] = in(0.3f, 0.7f);
		v[P_AIR] = in(0.1f, 0.4f);
		v[P_BRIGHT] = in(0.35f, 0.7f);
		v[P_OVERBLOW] = in(0.2f, 0.6f);
		v[P_VIBRATO] = in(0.15f, 0.45f);
		v[P_VIB_RATE] = in(0.3f, 0.7f);
		v[P_VIB_DELAY] = in(0.1f, 0.5f);
		v[P_ATTACK] = in(0.1f, 0.4f);
		v[P_TONGUE] = in(0.3f, 0.7f);
		v[P_RELEASE] = in(0.15f, 0.45f);
		v[P_PRESS] = in(0.5f, 0.9f);
		v[P_GLIDE] = in(0.05f, 0.3f);
		v[P_PLAY] = PLAY_LEGATO;
		switch (style) {
			case G_BREATHY:
				v[P_MODEL] = in(0.f, 1.f) < 0.6f ? M_FLUTE : M_SAX;
				v[P_AIR] = in(0.5f, 0.9f);
				v[P_BRIGHT] = in(0.2f, 0.45f);
				v[P_ATTACK] = in(0.3f, 0.6f);
				break;
			case G_REEDS:
				v[P_MODEL] = std::floor(in(1.f, 3.99f));
				v[P_TONGUE] = in(0.4f, 0.8f);
				break;
			case G_HORNS:
				v[P_MODEL] = M_BRASS;
				v[P_BRIGHT] = in(0.4f, 0.8f);
				v[P_OVERBLOW] = in(0.3f, 0.7f);
				v[P_VIBRATO] = in(0.05f, 0.3f);
				break;
			case G_SECTION:  // chords: POLY, softer tongue
				v[P_PLAY] = PLAY_POLY;
				v[P_TONGUE] = in(0.2f, 0.5f);
				v[P_ATTACK] = in(0.2f, 0.5f);
				v[P_OVERBLOW] = 0.f;
				break;
			case G_WILD:  // overblown, airy, wide vibrato
				v[P_OVERBLOW] = in(0.7f, 1.f);
				v[P_AIR] = in(0.4f, 0.8f);
				v[P_VIBRATO] = in(0.5f, 0.9f);
				v[P_PRESS] = in(0.8f, 1.f);
				break;
			case G_DUDUK:  // (lot 0312) slow, veiled, the scoop into the notes
				v[P_MODEL] = M_DUDUK;
				v[P_AIR] = in(0.2f, 0.5f);
				v[P_BRIGHT] = in(0.2f, 0.45f);
				v[P_VIBRATO] = in(0.2f, 0.45f);
				v[P_VIB_RATE] = in(0.2f, 0.5f);
				v[P_ATTACK] = in(0.2f, 0.45f);
				v[P_RELEASE] = in(0.3f, 0.6f);
				v[P_GLIDE] = in(0.2f, 0.45f);
				v[P_OVERBLOW] = 0.f;
				v[P_ORNAMENT] = in(0.4f, 0.9f);
				break;
			case G_SHAKU:  // breath, meri, long notes
				v[P_MODEL] = M_SHAKU;
				v[P_AIR] = in(0.45f, 0.85f);
				v[P_BRIGHT] = in(0.25f, 0.55f);
				v[P_VIBRATO] = in(0.05f, 0.35f);
				v[P_VIB_DELAY] = in(0.4f, 0.8f);
				v[P_ATTACK] = in(0.15f, 0.45f);
				v[P_RELEASE] = in(0.3f, 0.6f);
				v[P_OVERBLOW] = in(0.2f, 0.5f);
				v[P_ORNAMENT] = in(0.4f, 1.f);
				break;
			case G_BANSURI:  // the kan, the meend, the andolan
				v[P_MODEL] = M_BANSURI;
				v[P_AIR] = in(0.2f, 0.5f);
				v[P_BRIGHT] = in(0.35f, 0.65f);
				v[P_VIBRATO] = in(0.25f, 0.55f);
				v[P_VIB_RATE] = in(0.1f, 0.4f);
				v[P_ATTACK] = in(0.1f, 0.3f);
				v[P_GLIDE] = in(0.2f, 0.5f);
				v[P_OVERBLOW] = in(0.2f, 0.5f);
				v[P_ORNAMENT] = in(0.4f, 0.9f);
				break;
			case G_NEY:  // the breath, the head's vibrato, long notes
				v[P_MODEL] = M_NEY;
				v[P_AIR] = in(0.4f, 0.8f);
				v[P_BRIGHT] = in(0.35f, 0.65f);
				v[P_VIBRATO] = in(0.25f, 0.6f);
				v[P_VIB_RATE] = in(0.1f, 0.5f);
				v[P_ATTACK] = in(0.15f, 0.4f);
				v[P_RELEASE] = in(0.3f, 0.6f);
				v[P_GLIDE] = in(0.2f, 0.5f);
				v[P_OVERBLOW] = in(0.1f, 0.4f);
				v[P_ORNAMENT] = in(0.4f, 0.9f);
				break;
			case G_ZURNA:  // full breath, no rest, the trills
				v[P_MODEL] = M_ZURNA;
				v[P_BREATH] = in(0.6f, 0.9f);
				v[P_AIR] = in(0.05f, 0.25f);
				v[P_BRIGHT] = in(0.45f, 0.85f);
				v[P_VIBRATO] = in(0.05f, 0.35f);
				v[P_ATTACK] = in(0.f, 0.15f);
				v[P_TONGUE] = in(0.5f, 0.9f);
				v[P_RELEASE] = in(0.05f, 0.25f);
				v[P_OVERBLOW] = in(0.1f, 0.4f);
				v[P_ORNAMENT] = in(0.2f, 0.9f);
				break;
			default:  // SOLO
				v[P_VIBRATO] = in(0.25f, 0.5f);
				break;
		}
		v[P_STRIP] = keep[0];
		v[P_TUNE] = keep[1];
		v[P_VOLUME] = keep[2];
	}
	/// MUTATE: the continuous settings moved up to `amount` of their travel; the
	/// model, PLAY, STRIP, TUNE and VOLUME stay.
	void mutate(uint32_t seed, float amount) {
		rng = seed * 2246822519u + 0x7A3D1E2Bu;
		amount = clamp01(amount);
		for (int p = 0; p < P_COUNT; p++) {
			if (p == P_MODEL || p == P_PLAY || p == P_STRIP || p == P_TUNE || p == P_VOLUME)
				continue;
			const ParamDef& d = kParams[p];
			float x = 2.f * rnd() - 1.f;
			float reach = (p == P_BREATH || p == P_EMBOUCH || p == P_AIR || p == P_BRIGHT) ? 0.5f : 0.3f;
			v[p] = clampf(v[p] + x * amount * reach * (d.hi - d.lo), d.lo, d.hi);
		}
	}
};

struct Factory {
	const char* name;
	float set[20][2];
};
constexpr int kFactoryCount = 12;
constexpr Factory kFactory[kFactoryCount] = {
	{"Flute", {{P_MODEL, M_FLUTE}, {P_AIR, 0.35f}, {P_VIBRATO, 0.4f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	{"Breathy Flute", {{P_MODEL, M_FLUTE}, {P_AIR, 0.75f}, {P_BRIGHT, 0.3f}, {P_ATTACK, 0.45f}, {P_VIBRATO, 0.3f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	{"Clarinet", {{P_MODEL, M_CLARINET}, {P_VIBRATO, 0.1f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	{"Oboe", {{P_MODEL, M_OBOE}, {P_BRIGHT, 0.6f}, {P_VIBRATO, 0.35f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	{"Tenor Sax", {{P_MODEL, M_SAX}, {P_AIR, 0.35f}, {P_VIBRATO, 0.35f}, {P_GLIDE, 0.3f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	{"Horn Section", {{P_MODEL, M_BRASS}, {P_BRIGHT, 0.45f}, {P_ATTACK, 0.3f}, {P_OVERBLOW, 0.f}, {P_VIBRATO, 0.15f}, {-1, 0}}},
	{"Trumpet", {{P_MODEL, M_BRASS}, {P_BRIGHT, 0.7f}, {P_TONGUE, 0.7f}, {P_VIBRATO, 0.2f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	// (lot 0312) the winds of the world
	{"Duduk", {{P_MODEL, M_DUDUK}, {P_AIR, 0.35f}, {P_BRIGHT, 0.35f}, {P_VIBRATO, 0.3f}, {P_VIB_RATE, 0.35f}, {P_ATTACK, 0.3f}, {P_GLIDE, 0.3f},
	           {P_OVERBLOW, 0.f}, {P_ORNAMENT, 0.6f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	{"Shakuhachi", {{P_MODEL, M_SHAKU}, {P_AIR, 0.6f}, {P_BRIGHT, 0.4f}, {P_VIBRATO, 0.2f}, {P_VIB_DELAY, 0.6f}, {P_ATTACK, 0.3f},
	                {P_ORNAMENT, 0.7f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	{"Bansuri", {{P_MODEL, M_BANSURI}, {P_AIR, 0.35f}, {P_BRIGHT, 0.5f}, {P_VIBRATO, 0.4f}, {P_VIB_RATE, 0.25f}, {P_GLIDE, 0.35f},
	             {P_ORNAMENT, 0.6f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	// (moteurs 5)
	{"Ney", {{P_MODEL, M_NEY}, {P_AIR, 0.6f}, {P_BRIGHT, 0.5f}, {P_VIBRATO, 0.4f}, {P_VIB_RATE, 0.3f}, {P_VIB_DELAY, 0.5f}, {P_ATTACK, 0.25f}, {P_GLIDE, 0.35f},
	         {P_ORNAMENT, 0.6f}, {P_OVERBLOW, 0.2f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	{"Zurna", {{P_MODEL, M_ZURNA}, {P_BREATH, 0.75f}, {P_AIR, 0.15f}, {P_BRIGHT, 0.65f}, {P_VIBRATO, 0.4f}, {P_VIB_DELAY, 0.55f}, {P_ATTACK, 0.05f}, {P_TONGUE, 0.7f}, {P_RELEASE, 0.15f},
	           {P_ORNAMENT, 0.5f}, {P_OVERBLOW, 0.2f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
};

inline void loadFactory(Engine& e, int i) {
	if (i < 0 || i >= kFactoryCount)
		return;
	const float keep[2] = {e.v[P_TUNE], e.v[P_VOLUME]};
	for (int p = 0; p < P_COUNT; p++)
		e.v[p] = kParams[p].def;
	for (const auto& s : kFactory[i].set) {
		if (s[0] < 0.f)
			break;
		e.v[static_cast<int>(s[0])] = s[1];
	}
	e.v[P_TUNE] = keep[0];
	e.v[P_VOLUME] = keep[1];
}

}  // namespace winds
