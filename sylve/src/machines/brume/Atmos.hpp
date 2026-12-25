#pragma once
// BRUME's atmospheres: everything a drone is (the eight layers, their engines
// and their native panels, the notes held, the modulators, the space and the
// tuning), in one snapshot the scene buttons call, morph to and store. And the
// eight factory atmospheres, written for the owner's music: beds for
// psychedelic chillout, ambient pieces, the long intros and breakdowns of
// forest psytrance. Pure C++17.
#include "../../core/Quantum.hpp"
#include "Natives.hpp"
#include "../../core/Insert.hpp"
#include "Friche.hpp"  // (v2 FRICHE) the pulse
#include "LayerFilt.hpp"  // (lot2012 filtres) each layer's own filter

#include <cmath>
#include <cstring>
#include <initializer_list>
#include <cstdio>

namespace brume {

struct Atmos {
	bool used = false;
	char name[9] = {};
	float param[kParamCount] = {};
	uint8_t notes[kLayers] = {};  // bit r: row r latched on
	/// (2026-12-01) A row's note chosen in the KEYS view (Field.hpp keySemis),
	/// 0 = the field's own; 0 too where the row is off (tidyKeys).
	uint8_t key[kLayers][kRows] = {};
	float native[kLayers][kNativeMax] = {};
	core::InsertState ins;  // the insert (core/Insert.hpp): none in the factory atmospheres
	// (2026-11-03) The insert of each layer (Engine::layerIns): none in the
	// factory atmospheres, nor in an atmosphere saved before them.
	core::InsertState layerIns[kLayers];
	// (v2 FRICHE) FRICHE's pulse (Friche.hpp): off in a BRUME atmosphere and
	// in every atmosphere of before (nothing run).
	friche::Pulse pulse;
	// (lot 0812C, C7) The chord the atmosphere stands on: a degree of the mood
	// (0 = the key's root: every atmosphere of before, the factory's). GEN
	// draws it by style and by atmosphere (gen::chordDegree); saved "adeg".
	int8_t degree = 0;
	// (lot2012 filtres) Each layer's own filter (LayerFilt.hpp): the Tone in every
	// atmosphere of before and the factory's.
	LayerFilt filt;
};

/// A row that is off holds no note of the KEYS view.
inline void tidyKeys(Atmos& a) {
	for (int l = 0; l < kLayers; l++)
		for (int r = 0; r < kRows; r++)
			if (!((a.notes[l] >> r) & 1))
				a.key[l][r] = 0;
}
inline bool anyKey(const Atmos& a) {
	for (int l = 0; l < kLayers; l++)
		for (int r = 0; r < kRows; r++)
			if (a.key[l][r])
				return true;
	return false;
}

/// A blank atmosphere: every control at its default, no note.
inline void atmosDefaults(Atmos& a) {
	for (int i = 0; i < kParamCount; i++)
		a.param[i] = param(i).def;
	std::memset(a.key, 0, sizeof(a.key));
	for (int l = 0; l < kLayers; l++) {
		a.notes[l] = 0;
		nativeDefaults(kHomeKind[l], a.native[l]);
	}
	a.used = true;
	std::snprintf(a.name, sizeof(a.name), "blank");
}

namespace factory {

constexpr int kCount = 8;

struct Edit {
	Atmos& a;
	explicit Edit(Atmos& at) : a(at) {}
	Edit& name(const char* n) {
		std::snprintf(a.name, sizeof(a.name), "%s", n);
		return *this;
	}
	Edit& notes(int l, std::initializer_list<int> rows) {
		a.notes[l] = 0;
		for (int r : rows)
			a.notes[l] |= static_cast<uint8_t>(1u << r);
		return *this;
	}
	Edit& layer(int l, float level, float timbre, float tone, float swell, float release, float send, float move) {
		a.param[pA(l, A_LEVEL)] = level;
		a.param[pA(l, A_TIMBRE)] = timbre;
		a.param[pA(l, A_TONE)] = tone;
		a.param[pA(l, A_ATTACK)] = swell;
		a.param[pA(l, A_RELEASE)] = release;
		a.param[pA(l, A_SEND)] = send;
		a.param[pA(l, A_MOVE)] = move;
		return *this;
	}
	Edit& engine(int l, int kind) {
		a.param[pB(l, B_ENGINE)] = static_cast<float>(kind);
		nativeDefaults(kind, a.native[l]);
		return *this;
	}
	Edit& b(int l, int c, float v) {
		a.param[pB(l, c)] = v;
		return *this;
	}
	Edit& nat(int l, int i, float v) {
		a.native[l][i] = v;
		return *this;
	}
	Edit& mod(int m, float rate, float depth, int shape, int targets) {
		a.param[pM(m, M_RATE)] = rate;
		a.param[pM(m, M_DEPTH)] = depth;
		a.param[pM(m, M_SHAPE)] = static_cast<float>(shape);
		a.param[pM(m, M_TARGETS)] = static_cast<float>(targets);
		return *this;
	}
	Edit& g(int id, float v) {
		a.param[pG(id)] = v;
		return *this;
	}
};

constexpr int bit(int t) { return 1 << t; }

/// (2026-11-17, fix) The level of each factory atmosphere, in dB on every
/// LEVEL (the gain is LEVEL squared): 14.4 dB lay between Cathedra and Ombre
/// (crash test). Only the levels move, not the balance inside an atmosphere.
/// Measured (crash_espace_brume b1, new BRUME, 30 s): Aube -24.9, Sousbois
/// -28.8, Mycelium -24.8, Lagon -27.3, Nebula -28.4, Cathedra -23.5, Breakdwn
/// -27.1, Ombre -37.2 LUFS; each brought near -27 (Ombre's first layer stops at
/// LEVEL 1).
// (v10) Ombre +5.3 (was +10): it came out at -20.3 LUFS, 4.7 LU over the median of
// the eight (-25.0, v8 battery); an Ombre a patch keeps is as it was saved.
// (lot 0812B couleur) Ombre +3.2 (was +5.3): its first layer an octave up (A2) came
// out 2.1 LU louder (-21.3 LUFS, K weighting), brought back to its -23.4.
constexpr float kLevelTrimDb[kCount] = {-1.5f, 1.5f, -1.5f, 0.f, 1.f, -3.f, 0.f, 3.2f};

/// The eight as they are written below (`trimmed`: with kLevelTrimDb).
inline void build(Atmos* t, bool trimmed);

/// The eight, built once.
inline const Atmos* table() {
	static Atmos t[kCount];
	static qt::Built built{false};
	if (!built) {
		build(t, true);
		built = true;
	}
	return t;
}
/// (2026-11-17, fix) The eight as they were before kLevelTrimDb: an
/// atmosphere of a patch still at those levels takes the new ones (retrim()).
inline const Atmos* tableBefore() {
	static Atmos t[kCount];
	static qt::Built built{false};
	if (!built) {
		build(t, false);
		built = true;
	}
	return t;
}
/// The factory atmosphere `a` is, its levels untouched since (by name and the
/// LEVEL of every layer); -1 none.
inline int untouchedFactory(const float* param, const char* name) {
	const Atmos* b = tableBefore();
	for (int f = 0; f < kCount; f++) {
		if (std::strncmp(name, b[f].name, sizeof(b[f].name)) != 0)
			continue;
		bool same = true;
		for (int l = 0; l < kLayers && same; l++)
			same = std::fabs(param[pA(l, A_LEVEL)] - b[f].param[pA(l, A_LEVEL)]) < 1e-5f;
		return same ? f : -1;
	}
	return -1;
}
/// Its levels moved to those of now (true: it was one of them).
inline bool retrimLevels(float* param, const char* name) {
	int f = untouchedFactory(param, name);
	if (f < 0 || kLevelTrimDb[f] == 0.f)
		return false;
	const Atmos* t = table();
	for (int l = 0; l < kLayers; l++)
		param[pA(l, A_LEVEL)] = t[f].param[pA(l, A_LEVEL)];
	return true;
}

inline void build(Atmos* t, bool trimmed) {
	for (int i = 0; i < kCount; i++)
		atmosDefaults(t[i]);
	// 1 AUBE: dawn in the forest. A low fifth of the slow oscillators, strings
	// an octave up, grains of the strings, a breath of noise, the tape holding
	// the root. Scale mode, the key of the rack.
	Edit(t[0]).name("Aube")
		.notes(0, {0, 1}).layer(0, 0.62f, 0.45f, 0.7f, 0.6f, 0.6f, 0.3f, 0.45f)
		.notes(1, {2, 3}).layer(1, 0.5f, 0.5f, 0.75f, 0.55f, 0.6f, 0.45f, 0.4f)
		.notes(4, {0, 2}).layer(4, 0.42f, 0.5f, 0.8f, 0.65f, 0.65f, 0.5f, 0.5f).b(4, B_FEED, 0.5f)
		.notes(6, {1, 4}).layer(6, 0.3f, 0.45f, 0.6f, 0.7f, 0.7f, 0.5f, 0.5f)
		.notes(7, {0}).layer(7, 0.45f, 0.5f, 0.7f, 0.6f, 0.65f, 0.4f, 0.3f)
		.mod(0, 0.42f, 0.5f, S_DRIFT, bit(T_LEVEL) | bit(T_TIMBRE))
		.mod(6, 0.5f, 0.6f, S_SINE, bit(T_TONE) | bit(T_PAN))
		.g(G_REV_DECAY, 0.66f).g(G_SHIMMER, 0.15f);
	// 2 SOUSBOIS: undergrowth, dark. The root of the slow oscillators, the
	// spectral resonator ringing its own noise on root, fifth and octave, a
	// bowed fifth, low noise.
	Edit(t[1]).name("Sousbois")
		.notes(0, {0}).layer(0, 0.6f, 0.38f, 0.55f, 0.7f, 0.7f, 0.25f, 0.4f)
		.notes(3, {0, 1, 2}).layer(3, 0.55f, 0.6f, 0.6f, 0.7f, 0.75f, 0.4f, 0.5f)
		.notes(5, {1}).layer(5, 0.45f, 0.4f, 0.55f, 0.6f, 0.75f, 0.45f, 0.4f)
		.notes(6, {0}).layer(6, 0.28f, 0.4f, 0.45f, 0.7f, 0.7f, 0.4f, 0.6f).b(6, B_FEED, 0.8f)
		.mod(3, 0.35f, 0.6f, S_DRIFT, bit(T_TIMBRE) | bit(T_LEVEL))
		.g(G_REV_DECAY, 0.75f).g(G_REV_SIZE, 3.f).g(G_SHIMMER, 0.f).g(G_ECHO_RETURN, 0.15f);
	// 3 MYCELIUM: the harmonic series. Partials, just intonation: the
	// fundamental and the octave below, partials 3 to 5 of the resonators, the
	// spectral resonator on 6 to 8, the bowed seventh partial.
	Edit(t[2]).name("Mycelium").g(G_TUNING, 1.f)
		.notes(0, {0, 1}).layer(0, 0.55f, 0.42f, 0.65f, 0.75f, 0.7f, 0.3f, 0.45f)
		.notes(2, {2, 3, 4}).layer(2, 0.45f, 0.5f, 0.7f, 0.7f, 0.7f, 0.45f, 0.5f)
		.notes(3, {5, 6, 7}).layer(3, 0.4f, 0.65f, 0.7f, 0.75f, 0.75f, 0.5f, 0.55f)
		.notes(5, {6}).layer(5, 0.35f, 0.5f, 0.6f, 0.7f, 0.7f, 0.5f, 0.4f)
		.mod(2, 0.38f, 0.55f, S_SINE, bit(T_POSITION) | bit(T_LEVEL))
		.mod(3, 0.3f, 0.5f, S_DRIFT, bit(T_TIMBRE))
		.g(G_REV_DECAY, 0.8f).g(G_SHIMMER, 0.25f);
	// 4 LAGON: a warm chillout bed. Strings on root, fifth and tenth, the
	// resonators an octave up, the tape holding root and octave, the echo up.
	Edit(t[3]).name("Lagon")
		.notes(1, {0, 1, 3}).layer(1, 0.55f, 0.45f, 0.72f, 0.5f, 0.6f, 0.4f, 0.35f)
		.notes(2, {2, 4}).layer(2, 0.45f, 0.55f, 0.75f, 0.55f, 0.6f, 0.45f, 0.4f)
		.notes(7, {0, 2}).layer(7, 0.45f, 0.5f, 0.65f, 0.55f, 0.6f, 0.45f, 0.4f).b(7, B_FEED, 0.55f)
		.mod(1, 0.55f, 0.45f, S_TRIANGLE, bit(T_TONE))
		.mod(7, 0.4f, 0.5f, S_DRIFT, bit(T_POSITION) | bit(T_LEVEL))
		.g(G_ECHO_RETURN, 0.45f).g(G_ECHO_FEEDBACK, 0.55f).g(G_ECHO_TIME, 0.25f).g(G_SHIMMER, 0.1f);
	// 5 NEBULA: the longest space and its shimmer. Strings high, the grains
	// of the whole, a single sung band of noise.
	// (corrfiltres) Decay 95 % (100 %, endless, before): the endless tail piled up all
	// that was played before it, 4 to 8 LU over the seven others and still climbing.
	Edit(t[4]).name("Nebula")
		.notes(1, {2, 4, 6}).layer(1, 0.42f, 0.6f, 0.8f, 0.75f, 0.8f, 0.75f, 0.5f)
		.notes(4, {0, 1, 2}).layer(4, 0.45f, 0.55f, 0.8f, 0.7f, 0.8f, 0.7f, 0.55f).b(4, B_FEED, 0.6f)
		.notes(6, {5}).layer(6, 0.22f, 0.6f, 0.7f, 0.8f, 0.8f, 0.8f, 0.5f)
		.mod(4, 0.4f, 0.6f, S_DRIFT, bit(T_POSITION) | bit(T_PAN))
		.g(G_REV_DECAY, 0.95f).g(G_SHIMMER, 0.55f).g(G_REV_RETURN, 0.7f);
	// 6 CATHEDRA: bowed strings in just intonation over the complex
	// oscillator (column 1 takes the Easel), partials 1 to 4.
	Edit(t[5]).name("Cathedra").g(G_TUNING, 1.f)
		.engine(0, K_EASEL).notes(0, {0, 1}).layer(0, 0.5f, 0.45f, 0.6f, 0.7f, 0.75f, 0.3f, 0.4f)
		.notes(5, {0, 1, 2, 3}).layer(5, 0.55f, 0.5f, 0.65f, 0.8f, 0.8f, 0.5f, 0.45f)
		.notes(2, {1, 2}).layer(2, 0.35f, 0.45f, 0.6f, 0.8f, 0.8f, 0.5f, 0.4f)
		.mod(5, 0.3f, 0.5f, S_DRIFT, bit(T_POSITION) | bit(T_LEVEL))
		.g(G_REV_DECAY, 0.86f).g(G_REV_SIZE, 1.f).g(G_SHIMMER, 0.2f);
	// 7 BREAKDWN: the bed of a psytrance breakdown, bright and moving: the
	// slow oscillators on root and octave, strings on fifth, tenth and
	// fourteenth, noise singing high, the modulators faster.
	Edit(t[6]).name("Breakdwn")
		.notes(0, {0, 2}).layer(0, 0.55f, 0.6f, 0.8f, 0.4f, 0.5f, 0.35f, 0.6f)
		.notes(1, {1, 3, 5}).layer(1, 0.5f, 0.6f, 0.85f, 0.45f, 0.5f, 0.45f, 0.6f)
		.notes(6, {4, 6}).layer(6, 0.3f, 0.6f, 0.8f, 0.5f, 0.55f, 0.55f, 0.7f)
		.mod(0, 0.7f, 0.5f, S_TRIANGLE, bit(T_TIMBRE))
		.mod(1, 0.66f, 0.55f, S_SINE, bit(T_TONE) | bit(T_PAN))
		.mod(6, 0.72f, 0.6f, S_RAMP, bit(T_TONE))
		.g(G_ECHO_RETURN, 0.4f).g(G_SHIMMER, 0.3f);
	// 8 OMBRE: a night drone. The slow oscillators an octave down, the
	// spectral resonator on root and fifth, the tape on its root, dark and long.
	// (lot 0812B couleur, B5) The slow oscillators at their own octave (A2, 110 Hz,
	// was -1: A1, 55 Hz): 86 % of Ombre lay under 80 Hz, in the kick's and the
	// bass's band (analyse 0712, c_catalogue 4.4). The Low Cut of the machine stays
	// at 30 Hz (the owner's choice of 18/11); an Ombre a patch keeps is as saved.
	Edit(t[7]).name("Ombre")
		.notes(0, {0}).layer(0, 0.65f, 0.35f, 0.5f, 0.8f, 0.85f, 0.25f, 0.35f)
		.notes(3, {0, 1}).layer(3, 0.5f, 0.55f, 0.5f, 0.8f, 0.85f, 0.4f, 0.5f)
		.notes(7, {0}).layer(7, 0.45f, 0.4f, 0.5f, 0.8f, 0.85f, 0.4f, 0.4f)
		.mod(0, 0.25f, 0.5f, S_DRIFT, bit(T_TIMBRE) | bit(T_LEVEL))
		.mod(3, 0.2f, 0.5f, S_SINE, bit(T_TONE))
		.g(G_REV_DECAY, 0.82f).g(G_SHIMMER, 0.05f).g(G_ECHO_RETURN, 0.18f);
	if (!trimmed)
		return;
	for (int i = 0; i < kCount; i++) {
		if (kLevelTrimDb[i] == 0.f)
			continue;
		float k = std::pow(10.f, kLevelTrimDb[i] / 40.f);
		for (int l = 0; l < kLayers; l++) {
			if (!t[i].notes[l])
				continue;  // a layer the atmosphere does not play keeps the default LEVEL
			float& v = t[i].param[pA(l, A_LEVEL)];
			v = std::fmin(1.f, v * k);
		}
	}
}

}  // namespace factory
}  // namespace brume
