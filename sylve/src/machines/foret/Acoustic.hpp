#pragma once
// FORÊT — the ACOUSTIC family: hand drums and struck or plucked instruments
// as modal models. Pure C++17, nothing allocated or locked on the audio
// thread (the mode tables are built once, when the engine is built).
//
// What is reused, and why a small voice of its own:
//   - the objects are those of Plonk (racine/plonk/Modes.hpp, included
//     unchanged): plonk::ModeTables gives the partials of the circular
//     drumhead (darbuka, djembe, bendir, riqq), of the rectangular plate (the
//     front of the cajón) and of the free bar (wood block, claves, the clay of
//     the udu), with the amplitude a strike at each position gives them;
//   - the resonators are Plonk's: a two-pole resonator per partial in phasor
//     form (z <- r e^{iw} z + x, out = Im z), which keeps its energy when its
//     frequency moves: the tabla's bend and the udu's "bloop" glide without a
//     click; the strike is Plonk's mallet, a half-sine of unit area whose
//     length is the contact time (a hard hit is short, so bright).
//   plonk::Engine itself is a whole module (two voices, presets, a noise
//   section, a limiter, its menus): a track of FORÊT needs one struck object
//   with three or four controls, at most sixteen partials so that eight tracks
//   cost little. So the voice below is new, built from those two pieces.
//   The shaker is Perry Cook's PhISEM (particles: an energy that decays, the
//   collisions of the beads drawn at random, each a short burst of noise
//   through the shell's resonances), which no engine of the plugin has.
//
// Every voice takes the library's Controls (TUNE, DECAY, CTRL 1, CTRL 2, the
// extras) and names what it uses (info()). CTRL 1 is what the pressure of a
// pad reaches (FORÊT's MOD > Press> is CTRL 1 by default): the hand that
// damps (DAMP), the wrist that bends the tabla (BEND), the hand on the udu's
// hole, the shaking that goes on (SHAKE). The velocity changes the timbre,
// not only the level: the contact time (brighter when hard), the tension
// glide of the skins (a hard hit starts sharp), the slap's crack, the
// jingles of the riqq, the density of the shaker.
//
// The melodic voices (HANG, BOWL, KALIMBA) play in Core's scale: TUNE (NOTE)
// chooses a degree of the mood and root of Push Core (21 degrees, the middle
// = the root), read at the strike; the pitch envelope, the LFO and the
// pressure on TUNE still bend it freely. The tabla's dayan (TABLA NA) is tuned
// to Core's root (the "Sa"), TUNE in semitones around it. The others tune
// freely, +/- 12 semitones, as the library's voices.
// Since 27/10/2026 a track can put any voice with a pitch in Core's key too
// (Device > MACHINE 3/3 SCALE, Scale.hpp): TABLA NA then steps through the
// degrees of the key around its root, TABLA GE, UDU and CLAVES through the
// degrees within their +/- 12 semitones; HANG, BOWL and KALIMBA are in the
// key already (the switch changes nothing on them); the skins whose partials
// are not harmonic (darbuka, djembe, bendir, riqq, cajón), the wood block and
// the shaker have no definite pitch: the switch does nothing there.
//
// Figures marked (est.) are judgement, not measurement. Sources: [Plonk]
// racine/plonk (the objects and the mallet); [Cook] P. Cook, "Physically
// Informed Sonic Modeling (PhISM)", Computer Music Journal 21:3, 1997 (the
// shaker); [Raman] C. V. Raman, "The Indian musical drums", 1934 (the
// harmonic partials of the loaded tabla head: 1 2 3 4 5); [Rossing] T.
// Rossing, Science of Percussion Instruments, 2000 (frame drums, bars, the
// handpan's tuned partials 1 : 2 : 3, the singing bowl's 1 : 2.7 : 5.1 : 8.2
// and the doublets that beat, the kalimba's tine, the udu's Helmholtz mode).
#include "../racine/plonk/Modes.hpp"
#include "../../core/Tuning.hpp"  // (2026-11-17, SONS3 jeu) TUNING

namespace foret {
namespace acoustic {

/// The voices, in the order of the library's list (after DRUMSYNT): the
/// numbers are saved in patches, new ones go at the end.
enum Kind {
	DRB_DOUM, DRB_TEK, DRB_KA, DJEMBE, BENDIR, RIQQ, TABLA_NA, TABLA_GE,
	HANG, BOWL, KALIMBA, SHAKER, WOODBLOCK, CLAVES, CAJON, UDU,
	kKinds
};

constexpr int kModes = 16;      // partials of a voice, at most
constexpr int kBlock = 16;      // the coefficients move every 16 samples

/// Core's key, as the melodic voices read it: the root (0 = C) and the
/// semitones of the mood (theory::Scale). The default is Core's: C, Bright.
struct Key {
	int root = 0;
	int size = 7;
	static constexpr int kMax = 12;  // the chromatic scale
	int semis[kMax] = {0, 2, 4, 5, 7, 9, 11};
};

/// The MIDI note of degree TUNE of the key, `base` the root's octave (48 =
/// C3): TUNE 0.5 = the root, 21 degrees across the knob.
inline int keyNote(const Key& k, int base, float tune) {
	int size = k.size < 1 || k.size > Key::kMax ? 7 : k.size;
	int d = static_cast<int>(std::lround((tune - 0.5f) * 20.f));
	int oct = d >= 0 ? d / size : -((-d + size - 1) / size);
	int i = d - oct * size;
	return base + k.root + 12 * oct + k.semis[i];
}
inline float noteHz(float note) { return 440.f * std::exp2((note - 69.f) / 12.f); }
/// (2026-11-17, SONS3 jeu) keyNote in Core's tuning (12-TET: the same note).
inline float keyNoteTuned(const Key& k, int base, float tune) {
	return 60.f + core::tuning::semis(static_cast<float>(keyNote(k, base, tune) - 60), ((k.root % 12) + 12) % 12);
}

/// What each voice shows and starts with (as lib::instrumentInfo).
inline const lib::InstrumentInfo& info(int kind) {
#define FORET_AC_HALF 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f
#define FORET_AC_NONE "", "", "", "", "", ""
	static const lib::InstrumentInfo table[kKinds] = {
		{"DARBUKA DOUM", "ACOUSTIC", {"TUNE", "DECAY", "DAMP", "POSITION", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.9f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"DARBUKA TEK", "ACOUSTIC", {"TUNE", "DECAY", "DAMP", "POSITION", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.06f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"DARBUKA KA", "ACOUSTIC", {"TUNE", "DECAY", "DAMP", "POSITION", FORET_AC_NONE}, {0.5f, 0.5f, 0.65f, 0.2f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"DJEMBE", "ACOUSTIC", {"TUNE", "DECAY", "DAMP", "STROKE", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.5f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"BENDIR", "ACOUSTIC", {"TUNE", "DECAY", "DAMP", "POSITION", "SNARE", "", "", "", "", ""}, {0.5f, 0.5f, 0.f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, lib::READ_DECAY, 1.f},
		{"RIQQ", "ACOUSTIC", {"TUNE", "DECAY", "DAMP", "JINGLE", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.6f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"TABLA NA (DAYAN)", "ACOUSTIC", {"TUNE", "DECAY", "BEND", "POSITION", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.2f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"TABLA GE (BAYAN)", "ACOUSTIC", {"TUNE", "DECAY", "BEND", "GLIDE", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.3f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"HANG", "ACOUSTIC", {"NOTE", "DECAY", "DAMP", "TONE", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.5f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"SINGING BOWL", "ACOUSTIC", {"NOTE", "DECAY", "DAMP", "BEAT", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.5f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"KALIMBA", "ACOUSTIC", {"NOTE", "DECAY", "DAMP", "BUZZ", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.2f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"SHAKER", "ACOUSTIC", {"TUNE", "DECAY", "SHAKE", "GRAIN", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.5f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"WOOD BLOCK", "ACOUSTIC", {"TUNE", "DECAY", "DAMP", "POSITION", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.3f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"CLAVES", "ACOUSTIC", {"TUNE", "DECAY", "DAMP", "POSITION", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.5f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
		{"CAJON", "ACOUSTIC", {"TUNE", "DECAY", "DAMP", "STROKE", "SNARE", "", "", "", "", ""}, {0.5f, 0.5f, 0.f, 0.15f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, lib::READ_DECAY, 1.f},
		{"UDU", "ACOUSTIC", {"TUNE", "DECAY", "BEND", "BLOOP", FORET_AC_NONE}, {0.5f, 0.5f, 0.f, 0.6f, FORET_AC_HALF}, lib::READ_DECAY, 1.f},
	};
#undef FORET_AC_HALF
#undef FORET_AC_NONE
	return table[kind >= 0 && kind < kKinds ? kind : 0];
}

/// What CTRL 1 is on each voice.
enum Ctrl1 { C1_DAMP, C1_BEND, C1_SHAKE };
inline int ctrl1Of(int kind) {
	return kind == TABLA_NA || kind == TABLA_GE || kind == UDU ? C1_BEND : kind == SHAKER ? C1_SHAKE : C1_DAMP;
}

/// Volts are the library's: about +/-1 at full velocity, the defaults. The
/// gain of each voice that brings it there (measured with tests/test_foret.cpp,
/// foret_acoustic_voices_sound).
constexpr float kLevel[kKinds] = {
	1.15f, 0.69f, 0.99f, 1.152f, 0.64f, 1.27f, 0.8133f, 0.924f,
	0.72f, 2.05f, 0.78f, 0.176f, 0.83f, 2.2f, 0.9f, 1.18f,
};

/// (v10) What a control moves in level comes back by a smooth law (dB), 0 at
/// the voice's default: a bowl lost 19 LU up its octave and won 19 down
/// (its mallet), the claves' default sits on the node of the bar (+12 LU
/// anywhere else), the shaker's GRAIN moved it by -12 / +14 LU.
inline float levelOfDb(float db) { return std::pow(10.f, db / 20.f); }
inline float bowlLevel(float hz) {
	float oct = std::log2(hz / 261.63f);  // from its root at C4
	return levelOfDb(oct < 0.f ? -14.f * std::min(1.f, -oct * oct * oct) : 14.f * std::min(1.f, 1.6f * oct));
}
inline float clavesLevel(float position) { return levelOfDb(-7.f * std::min(1.f, 4.f * std::fabs(position - 0.5f))); }
inline float shakerLevel(float grain) {
	float x = 2.f * (grain - 0.5f);
	return levelOfDb(-10.f * x * std::fabs(x));
}

/// One acoustic voice: whichever of the sixteen was struck last.
struct Voice {
	float grainAt = 0.5f, grainGain = 1.f;  // (v10) shakerLevel()
	int kind = -1;
	bool active = false;
	bool fresh = false;          // struck: the next sample sets the strike up
	float vel = 0.f;
	Key key;                     // Core's key at the strike
	lib::Controls last;
	lib::Noise noise;

	// The partials.
	int n = 0;
	float ratio[kModes] = {};    // to the fundamental; a fixed partial: its Hz
	bool fixed[kModes] = {};     // does not follow the pitch (the riqq's jingles, the kalimba's box)
	float t60[kModes] = {};      // seconds, at DECAY 0.5 and no damping
	float exc[kModes] = {};      // its share of the strike
	float exc2[kModes] = {};     // its share of the later collisions (the jingles)
	float zr[kModes] = {}, zi[kModes] = {}, cr[kModes] = {}, ci[kModes] = {};
	float baseHz = 100.f;
	float stretchLo = 0.4f, stretchHi = 2.5f;  // what DECAY does to the times
	float dampTilt = 1.f;        // DAMP shortens the high partials more

	// The strike: a half-sine of unit area (Plonk's mallet), and the jingles'
	// later collisions.
	int malletLen = 0, malletAt = 0;
	float malletAmp = 0.f;
	int rehitAt[2] = {-1, -1};
	float rehitAmp[2] = {};
	int rehitLen = 1, rehitPos = 0, rehitWhich = -1;
	int samples = 0;             // since the strike

	// Pitch: the tension glide of a skin, the bayan's rise, the bend.
	float glide = 0.f, glideTau = 0.03f;   // semitones, falling to 0
	float rise = 0.f, riseTo = 0.f;        // semitones (TABLA GE: GLIDE)
	float bend = 0.f;                      // semitones, slewed from CTRL 1
	float bendRange = 0.f;                 // semitones at CTRL 1 = 1 (C1_BEND)

	// A burst of noise (a slap's crack, a pluck's click) through a band pass.
	float nEnv = 0.f, nK = 0.f, nG = 0.f, nQ = 1.f;
	lib::Svf nf;
	// The buzz (the bendir's snare, the cajón's wires, the kalimba's rattle):
	// noise opened by the motion of the body.
	float buzz = 0.f, follow = 0.f, followK = 0.f, bG = 0.f;
	lib::Svf bf;
	// The shaker (PhISEM): the energy of the shake, the sound of the beads.
	float energy = 0.f, sound = 0.f, sysK = 0.f, soundK = 0.f, density = 0.f, struckAgo = 0.f;
	float sG1 = 0.f, sG2 = 0.f;
	lib::Svf s1, s2;

	// The coefficients and what they were computed for.
	int block = 0;
	float keyHz = -1.f, keyDecay = -1.f, keyDamp = -1.f, keySr = -1.f;
	float gain = 1.f;

	Voice() { plonk::ModeTables::get(); }

	/// The voice is struck (`key`: Core's key now, for the melodic voices).
	/// (r4, live) Another kind struck while this one still rings (a lock, VOICE
	/// turned): this one fades 3 ms, then the new one starts from rest, as the
	/// library's circuits do (LibVoice::strike). It zeroed its partials at once
	/// before: a cut of up to 3 V on the output (tests/test_r4_foret_voices.cpp).
	/// The same kind, or a voice at rest, strikes at once as before.
	int swapKind = -1, swapLeft = 0, swapLen = 0;
	float swapVel = 0.f, recent = 0.f;
	Key swapKey;
	bool swapping() const { return swapKind >= 0; }
	void strike(int k, float velocity, const Key& kk) {
		if (k < 0 || k >= kKinds)
			return;
		if (swapping() || (active && kind >= 0 && k != kind && recent > 1e-3f)) {
			swapKind = k;
			swapVel = velocity;
			swapKey = kk;
			return;
		}
		begin(k, velocity, kk, false);
	}
	float step(const lib::Controls& c, float sr, bool current) {
		if (swapKind < 0) {
			if (!active)
				return 0.f;
			float y = run(c, sr, current);
			float a = std::fabs(y);
			recent = a > recent ? a : recent * (1.f - 100.f / sr);
			return y;
		}
		if (swapLen == 0) {
			swapLen = std::max(1, static_cast<int>(0.003f * sr));
			swapLeft = swapLen;
		}
		// (mot5 son) `c` belongs to the voice that waits: the one that fades keeps its own.
		float y = active ? run(c, sr, false) * (static_cast<float>(swapLeft) / swapLen) : 0.f;
		if (--swapLeft <= 0 || !active) {
			int k = swapKind;
			swapKind = -1;
			swapLen = 0;
			begin(k, swapVel, swapKey, true);
		}
		return y;
	}

private:
	void begin(int k, float velocity, const Key& kk, bool rest) {
		recent = 0.f;
		if (k != kind || rest) {
			// Another instrument: the partials start from rest.
			for (int i = 0; i < kModes; i++)
				zr[i] = zi[i] = 0.f;
			nf.clear();
			bf.clear();
			s1.clear();
			s2.clear();
			energy = sound = follow = 0.f;
			glide = rise = bend = 0.f;
		}
		kind = k;
		vel = velocity < 0.f ? 0.f : (velocity > 1.f ? 1.f : velocity);
		key = kk;
		fresh = true;
		active = true;
	}

public:

	/// One sample. `current`: `c` are this voice's controls; otherwise it rings
	/// out with those it last had (the track plays another voice now).
	float run(const lib::Controls& c, float sr, bool current) {
		if (current)
			last = c;
		const lib::Controls& k = last;
		if (fresh)
			setup(k, sr);
		if (--block <= 0) {
			block = kBlock;
			control(k, sr);
		}
		samples++;
		if (kind == SHAKER)
			return gain * shaker(k);
		// The strike, then the jingles' collisions.
		float x = 0.f, x2 = 0.f;
		if (malletAt < malletLen) {
			x = malletAmp * std::sin(lib::kPi * (malletAt + 0.5f) / malletLen) * (lib::kPi / (2.f * malletLen));
			malletAt++;
		}
		if (rehitWhich < 0)
			for (int i = 0; i < 2; i++)
				if (rehitAt[i] == samples) {
					rehitWhich = i;
					rehitPos = 0;
				}
		if (rehitWhich >= 0) {
			x2 = rehitAmp[rehitWhich] * std::sin(lib::kPi * (rehitPos + 0.5f) / rehitLen) * (lib::kPi / (2.f * rehitLen));
			if (++rehitPos >= rehitLen) {
				rehitAt[rehitWhich] = -1;
				rehitWhich = -1;
			}
		}
		float y = 0.f;
		for (int i = 0; i < n; i++) {
			float in = exc[i] * x + exc2[i] * x2;
			float r = zr[i] * cr[i] - zi[i] * ci[i] + in;
			float m = zr[i] * ci[i] + zi[i] * cr[i];
			zr[i] = r;
			zi[i] = m;
			y += m;
		}
		// The crack or the click.
		if (nEnv > 1e-6f) {
			nf.step(noise.next(), nG, nQ);
			y += nQ * nf.band * nEnv;
			nEnv *= nK;
		}
		// The buzz follows the body.
		if (buzz > 0.f) {
			float a = std::fabs(y);
			follow = a > follow ? a : follow * followK;
			bf.step(noise.next(), bG, 1.2f);
			y += buzz * bf.high * std::min(1.f, 2.f * follow);
		}
		return gain * y;
	}

private:
	static float smooth(float x) {
		x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		return x * x * (3.f - 2.f * x);
	}
	static float svfG(float hz, float sr) { return std::tan(lib::kPi * std::min(hz, 0.45f * sr) / sr); }
	float random01() { return 0.5f * (noise.next() + 1.f); }

	/// The partials of a Plonk object struck at `pos` (0 edge .. 1 middle):
	/// their ratios, and shares of unit sum of squares, -3 dB an octave as in
	/// Plonk; `from` the first place to fill.
	int object(int type, int count, float pos, int from) {
		const plonk::ModeTables& tab = plonk::ModeTables::get();
		float p = (pos < 0.f ? 0.f : (pos > 1.f ? 1.f : pos)) * (plonk::kPositions - 1);
		int p0 = std::min(static_cast<int>(p), plonk::kPositions - 2);
		float pf = p - p0;
		count = std::min(count, std::min(tab.count[type], kModes - from));
		double norm = 0.0;
		for (int i = 0; i < count; i++) {
			float r = tab.ratio[type][i];
			float s = (tab.shape[type][p0][i] + (tab.shape[type][p0 + 1][i] - tab.shape[type][p0][i]) * pf) / std::sqrt(r);
			ratio[from + i] = r;
			exc[from + i] = s;
			norm += static_cast<double>(s) * s;
		}
		float inv = norm > 1e-9 ? static_cast<float>(1.0 / std::sqrt(norm)) : 0.f;
		for (int i = 0; i < count; i++)
			exc[from + i] *= inv;
		return from + count;
	}
	/// One partial by hand.
	int partial(int at, float r, float share, float seconds, bool isFixed = false) {
		if (at >= kModes)
			return at;
		ratio[at] = r;
		exc[at] = share;
		t60[at] = seconds;
		fixed[at] = isFixed;
		return at + 1;
	}
	void times(int from, int to, float seconds, float tilt) {
		for (int i = from; i < to; i++)
			t60[i] = seconds * std::pow(ratio[i], -tilt);
	}
	void mallet(float seconds, float sr) {
		malletLen = std::max(1, static_cast<int>(seconds * sr));
		malletAt = 0;
		malletAmp = 0.25f + 0.75f * vel;
	}
	void burst(float level, float hz, float q, float seconds, float sr) {
		nEnv = level;
		nK = std::exp(-1.f / (seconds * sr));
		nG = svfG(hz, sr);
		nQ = 1.f / q;
	}

	/// The strike: the partials of the instrument for the controls it was
	/// struck with, the contact, the glides, the noise.
	void setup(const lib::Controls& c, float sr) {
		fresh = false;
		samples = 0;
		for (int i = 0; i < kModes; i++) {
			fixed[i] = false;
			exc2[i] = 0.f;
		}
		rehitAt[0] = rehitAt[1] = -1;
		rehitWhich = -1;
		buzz = 0.f;
		nEnv = 0.f;
		bendRange = 0.f;
		riseTo = 0.f;
		stretchLo = 0.4f;
		stretchHi = 2.5f;
		dampTilt = 1.f;
		float tune = c.tune, c2 = c.c2, v2 = vel * vel;
		auto free12 = [&](float hz) { return hz * std::exp2((tune - 0.5f) * 2.f); };  // +/- 12 semitones
		int m = 0;
		switch (kind) {
			case DRB_DOUM:
			case DRB_TEK:
			case DRB_KA: {
				// The goblet drum: a goat or fish skin on a clay or metal
				// goblet. DOUM in the middle (the low partials and the air of
				// the goblet), TEK at the rim (the high ones, a crack), KA the
				// same muted by the other hand (DAMP).
				float pos = c2;
				baseHz = free12(125.f);
				m = object(plonk::DRUMHEAD, 12, pos, 0);
				times(0, m, 0.55f, 0.7f);
				// The air of the goblet (Helmholtz), excited from the middle (est.).
				m = partial(m, 0.62f, 0.8f * pos * pos, 0.28f);
				mallet((0.0012f + 0.004f * pos) * (1.5f - 0.9f * vel), sr);
				glide = 0.6f * v2;
				glideTau = 0.025f;
				burst((0.35f * (1.f - pos) * (1.f - pos) + 0.45f * c.c1) * vel, 3800.f, 0.9f, 0.004f, sr);
			} break;
			case DJEMBE: {
				// STROKE: 0 bass (the palm in the middle: the air of the body
				// booms), 0.5 tone (the flat fingers at the edge), 1 slap.
				float s = c2;
				float pos = s < 0.5f ? lib::lerp(0.95f, 0.2f, 2.f * s) : lib::lerp(0.2f, 0.08f, 2.f * (s - 0.5f));
				baseHz = free12(190.f);
				m = object(plonk::DRUMHEAD, 12, pos, 0);
				times(0, m, 0.4f, 0.8f);
				m = partial(m, 0.37f, 1.1f * (1.f - s) * (1.f - s), 0.3f);
				mallet(lib::lerp(0.005f, 0.0008f, s) * (1.5f - 0.9f * vel), sr);
				glide = 0.8f * v2;
				glideTau = 0.03f;
				// Finger noise peaks at the edge stroke and fades at both extremes.
				burst((0.95f * s * (1.f - s) + 0.7f * smooth((s - 0.55f) / 0.45f)) * vel, 2800.f, 0.7f, 0.006f, sr);
			} break;
			case BENDIR: {
				// The frame drum, with the gut snare under the skin.
				float pos = c2;
				baseHz = free12(82.f);
				m = object(plonk::DRUMHEAD, 12, pos, 0);
				times(0, m, 0.7f, 0.5f);
				mallet((0.003f + 0.003f * pos) * (1.5f - 0.9f * vel), sr);
				glide = 1.f * v2;
				glideTau = 0.05f;
				buzz = 0.6f * c.x[0] * (0.2f + 0.8f * vel);
				bG = svfG(2200.f, sr);
				followK = std::exp(-1.f / (0.03f * sr));
			} break;
			case RIQQ: {
				// A small frame drum and its five pairs of zills: the skin, then
				// the jingles, which collide again a few milliseconds later.
				float j = c2;
				baseHz = free12(300.f);
				m = object(plonk::DRUMHEAD, 8, 0.35f, 0);
				times(0, m, 0.18f, 0.5f);
				for (int i = 0; i < m; i++)
					exc[i] *= 1.f - 0.7f * j;
				static const float zill[6] = {3150.f, 4420.f, 5710.f, 6930.f, 8240.f, 9650.f};
				float jg = j * 1.6f * std::sqrt(vel) * 0.45f;
				for (int i = 0; i < 6; i++) {
					float hz = zill[i] * (1.f + 0.04f * (random01() - 0.5f)) * std::exp2((tune - 0.5f) * 0.5f);
					int at = m;
					m = partial(m, hz, jg, 0.35f, true);
					if (at < m)
						exc2[at] = jg;
				}
				mallet(0.0015f * (1.5f - 0.9f * vel), sr);
				rehitLen = std::max(1, static_cast<int>(0.0008f * sr));
				rehitAt[0] = static_cast<int>((0.004f + 0.004f * random01()) * sr);
				rehitAt[1] = static_cast<int>((0.010f + 0.006f * random01()) * sr);
				rehitAmp[0] = 0.6f * vel;
				rehitAmp[1] = 0.3f * vel;
			} break;
			case TABLA_NA: {
				// The dayan: its loaded head (the black syahi) makes the first
				// partials harmonic [Raman]. POSITION: 0 the rim (NA: the
				// harmonics ring), 1 the middle (TIN: the fundamental).
				float pos = c2;
				float note = 60.f + key.root + std::lround((tune - 0.5f) * 24.f);
				baseHz = noteHz(note);
				static const float r[6] = {1.f, 2.f, 3.01f, 4.03f, 5.05f, 6.1f};
				for (int i = 0; i < 6; i++) {
					float share = i == 0 ? 0.452f + 0.678f * pos : (1.f - 0.8f * pos) * 0.8f / std::sqrt(static_cast<float>(i + 1));
					m = partial(m, r[i], share, 0.f);
				}
				times(0, m, 1.f, 0.4f);
				mallet(0.0012f * (1.5f - 0.9f * vel), sr);
				glide = 0.3f * v2;
				glideTau = 0.02f;
				bendRange = 3.f;
				burst(0.16f * vel, 5000.f, 1.f, 0.003f, sr);
			} break;
			case TABLA_GE: {
				// The bayan: the bass drum whose pitch the wrist raises (BEND,
				// the pressure of the pad), and the rise of GE (GLIDE).
				baseHz = free12(80.f);
				static const float r[5] = {1.f, 2.f, 2.98f, 4.1f, 5.2f};
				static const float g[5] = {1.f, 0.4725f, 0.27f, 0.135f, 0.0675f};
				for (int i = 0; i < 5; i++)
					m = partial(m, r[i], i == 0 ? g[i] : g[i] * (0.4f + 1.2f * vel), 0.f);
				times(0, m, 0.9f, 0.6f);
				mallet(0.004f * (1.5f - 0.9f * vel), sr);
				glide = 0.5f * v2;
				glideTau = 0.03f;
				bendRange = 9.f;
				riseTo = 5.f * c2;
				rise = 0.f;
			} break;
			case HANG: {
				// A note field of the handpan: tuned to the fundamental, its
				// octave and the fifth above (1 : 2 : 3) [Rossing], with a
				// twin of the fundamental a few tenths of a hertz away (est.)
				// for the shimmer. In Core's scale, the root on C3..B3.
				baseHz = noteHz(keyNoteTuned(key, 48, tune));
				m = partial(m, 1.f, 1.f, 3.5f);
				m = partial(m, 1.f + 0.4f / baseHz, 0.25f, 3.f);
				m = partial(m, 2.f, 0.55f, 2.6f);
				m = partial(m, 3.f, 0.4f, 1.9f);
				m = partial(m, 4.9f, 0.08f, 0.6f);
				mallet(lib::expo(0.008f, 0.0015f, c2) * (1.5f - 0.9f * vel), sr);
				stretchLo = 0.25f;
				stretchHi = 3.f;
			} break;
			case BOWL: {
				// The singing bowl: 1 : 2.71 : 5.12 : 8.21 : 11.9 [Rossing],
				// each partial a pair split by the bowl's asymmetry: the
				// beating (BEAT). In Core's scale, the root on C4..B4.
				baseHz = noteHz(keyNoteTuned(key, 60, tune));
				static const float r[5] = {1.f, 2.71f, 5.12f, 8.21f, 11.9f};
				static const float g[5] = {1.f, 0.55f, 0.3f, 0.15f, 0.08f};
				static const float beat[5] = {1.2f, 2.3f, 3.1f, 4.f, 5.f};
				for (int i = 0; i < 5; i++) {
					float split = (0.15f + c2 * beat[i]) / baseHz;
					m = partial(m, r[i], 0.7f * g[i], 0.f);
					m = partial(m, r[i] + split, 0.7f * g[i], 0.f);
				}
				times(0, m, 20.f, 0.7f);
				mallet(0.01f * (1.5f - 0.9f * vel), sr);
				stretchLo = 0.1f;
				stretchHi = 2.f;
			} break;
			case KALIMBA: {
				// A steel tine clamped at one end (its overtones far above, est.
				// 5.93 and 15.6), the box under it, the click of the thumb, and
				// the rattle (BUZZ). In Core's scale, the root on C5..B5.
				baseHz = noteHz(keyNoteTuned(key, 72, tune));
				m = partial(m, 1.f, 1.f, 1.6f);
				m = partial(m, 5.93f, 0.3f, 0.3f);
				m = partial(m, 15.6f, 0.1f, 0.08f);
				m = partial(m, 230.f, 0.12f, 0.05f, true);
				mallet(0.0006f * (1.5f - 0.9f * vel), sr);
				burst(0.12f * vel, 4000.f, 1.f, 0.0015f, sr);
				buzz = 0.5f * c2 * (0.2f + 0.8f * vel);
				bG = svfG(1800.f, sr);
				followK = std::exp(-1.f / (0.05f * sr));
			} break;
			case SHAKER: {
				// PhISEM [Cook]: the shake gives the energy, which falls over
				// DECAY; the beads collide at random (GRAIN: how many), each
				// collision a short burst through two resonances of the shell.
				energy += 0.6f * vel + 0.4f * v2;
				// (an2212 moteurs) Rolled on a long DECAY the shakes piled up with no ceiling (65 V):
				// two and a half shakes at most, what sixteenths reach at the default DECAY.
				energy = std::min(energy, 2.5f);
				struckAgo = 0.f;
				float hz = 4200.f * std::exp2((tune - 0.5f) * 3.f) * (0.9f + 0.2f * vel);
				sG1 = svfG(hz, sr);
				sG2 = svfG(1.62f * hz, sr);
				soundK = std::exp(-1.f / (0.0035f * sr));
				gain = kLevel[kind];
				return;
			}
			case WOODBLOCK: {
				// A hollow block: the free bar and the slot's air (est.).
				baseHz = free12(780.f);
				m = object(plonk::BEAM, 4, c2, 0);
				times(0, m, 0.09f, 0.3f);
				m = partial(m, 0.6f, 0.35f, 0.06f);
				mallet(0.0005f * (1.5f - 0.9f * vel), sr);
				burst(0.2f * vel, 5000.f, 1.f, 0.001f, sr);
			} break;
			case CLAVES: {
				baseHz = free12(2450.f);
				m = object(plonk::BEAM, 3, c2, 0);
				times(0, m, 0.12f, 0.3f);
				mallet(0.0003f * (1.5f - 0.9f * vel), sr);
			} break;
			case CAJON: {
				// The front plate of the box and its air (the sound hole):
				// STROKE 0 the bass in the middle, 1 the slap at the top edge,
				// where the snare wires inside (SNARE) answer.
				float s = c2;
				baseHz = free12(115.f);
				m = object(plonk::PLATE, 12, lib::lerp(0.9f, 0.06f, s), 0);
				times(0, m, 0.25f, 0.7f);
				m = partial(m, 0.68f, 1.1f * (1.f - s) * (1.f - s), 0.22f);
				mallet(lib::lerp(0.006f, 0.0008f, s) * (1.5f - 0.9f * vel), sr);
				burst(0.45f * smooth(s / 0.8f) * vel, 3000.f, 0.8f, 0.005f, sr);
				buzz = 0.5f * c.x[0] * (0.3f + 0.7f * s) * (0.2f + 0.8f * vel);
				bG = svfG(3000.f, sr);
				followK = std::exp(-1.f / (0.04f * sr));
			} break;
			case UDU: {
				// The clay pot struck on its hole: the air inside (Helmholtz)
				// rings low, its pitch rising as the palm leaves the hole
				// (BLOOP), lower when a hand covers it (BEND, the pressure);
				// the clay itself, short, above.
				baseHz = free12(105.f);
				m = partial(m, 1.f, 1.f, 0.45f);
				int from = m;
				m = object(plonk::BEAM, 4, 0.3f, m);
				for (int i = from; i < m; i++) {
					ratio[i] *= 6.5f;
					exc[i] *= 0.05f + 0.45f * vel;
				}
				times(from, m, 0.07f * std::pow(6.5f, 0.3f), 0.3f);
				mallet(0.004f * (1.5f - 0.9f * vel), sr);
				glide = -12.f * c2;
				glideTau = 0.045f;
				bendRange = -7.f;
			} break;
		}
		n = m;
		for (int i = 0; i < n; i++)
			if (fixed[i] && !(t60[i] > 0.f))
				t60[i] = 0.1f;
		gain = kLevel[kind];
		if (kind == BOWL)
			gain *= bowlLevel(baseHz);
		else if (kind == CLAVES)
			gain *= clavesLevel(c2);
		keyHz = -1.f;  // the coefficients now
		block = 0;
		bend = bendRange * clampBend(c.c1);
	}
	static float clampBend(float c1) { return c1 < 0.f ? 0.f : (c1 > 1.f ? 1.f : c1); }

	/// A block: the glides move, and the coefficients follow what changed.
	void control(const lib::Controls& c, float sr) {
		float dt = kBlock / sr;
		if (glide != 0.f) {
			glide *= std::exp(-dt / glideTau);
			if (std::fabs(glide) < 1e-3f)
				glide = 0.f;
		}
		if (riseTo > 0.f)
			rise += (riseTo - rise) * (1.f - std::exp(-dt / 0.15f));
		float damp = 0.f;
		int c1 = ctrl1Of(kind);
		if (c1 == C1_BEND)
			bend += (bendRange * clampBend(c.c1) - bend) * (1.f - std::exp(-dt / 0.025f));
		else if (c1 == C1_DAMP)
			damp = clampBend(c.c1);
		if (kind == SHAKER) {
			// SHAKE (and the pressure on it) keeps shaking; DECAY is how long a shake lasts.
			float seconds = lib::expo(0.04f, 0.8f, c.decay);
			if (seconds != keyDecay || sr != keySr) {
				keyDecay = seconds;
				keySr = sr;
				sysK = std::exp(-1.f / (seconds * sr));
			}
			// (v10) SHAKE held fed it up to 18 LU over a stroke (one that never
			// falls): less and less as it opens. (Not a gain on the output: let
			// go, the beads still moving would jump.)
			// The knob's part lasts 5 s after a strike, the hand's as long as it presses: struck once with
			// SHAKE up (a GEN draws it), the shaker hissed for ever, the clock stopped.
			struckAgo += dt;
			const float goesOn = struckAgo < 5.f ? 1.f : std::exp((5.f - struckAgo) / 0.4f);
			const float shake = clampBend(c.press + (c.c1 - c.press) * goesOn);
			energy += 12.f * shake / (1.f + 6.5f * shake) * dt;  // (v10, merge) the pressure (0.4) x1.57, the top +5.7 LU
			if (c.c2 != grainAt) {
				grainAt = c.c2;
				grainGain = shakerLevel(c.c2);
			}
			density = lib::expo(300.f, 9000.f, c.c2) * (0.4f + std::min(1.f, energy)) / sr;
			if (energy < 1e-5f && sound < 1e-6f)
				active = false;
			return;
		}
		float hz = baseHz * std::exp2(c.pitch + (glide + rise + bend) / 12.f);
		float decay = c.decay;
		if (hz != keyHz || decay != keyDecay || damp != keyDamp || sr != keySr) {
			keyHz = hz;
			keyDecay = decay;
			keyDamp = damp;
			keySr = sr;
			float stretch = lib::expo(stretchLo, stretchHi, decay);
			float dampMul = lib::expo(1.f, 0.06f, damp);
			for (int i = 0; i < n; i++) {
				float f = fixed[i] ? ratio[i] : hz * ratio[i];
				if (f >= 0.45f * sr || f <= 0.f) {
					cr[i] = ci[i] = 0.f;
					continue;
				}
				float r = fixed[i] ? 1.f : ratio[i];
				float t = t60[i] * stretch * dampMul * (damp > 0.f ? std::pow(std::max(r, 1.f), -dampTilt * damp) : 1.f);
				t = t < 0.002f ? 0.002f : t;
				float a = std::exp(-6.9077553f / (t * sr));
				float w = 2.f * lib::kPi * f / sr;
				cr[i] = a * std::cos(w);
				ci[i] = a * std::sin(w);
			}
		}
		// Rest: the voice stops computing.
		if (malletAt >= malletLen && rehitAt[0] < 0 && rehitAt[1] < 0 && rehitWhich < 0 && nEnv < 1e-6f) {
			float e = 0.f;
			for (int i = 0; i < n; i++)
				e += zr[i] * zr[i] + zi[i] * zi[i];
			if (e < 1e-12f) {
				for (int i = 0; i < n; i++)
					zr[i] = zi[i] = 0.f;
				active = false;
			}
		}
	}

	float shaker(const lib::Controls& c) {
		(void) c;
		energy *= sysK;
		if (random01() < density)
			sound += energy * (0.5f + 0.5f * random01());
		sound *= soundK;
		float x = noise.next() * sound;
		s1.step(x, sG1, 0.25f);
		s2.step(x, sG2, 0.4f);
		return grainGain * (0.25f * s1.band + 0.15f * s2.band);
	}
};

}  // namespace acoustic
}  // namespace foret
