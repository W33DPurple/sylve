#pragma once
// (2026-11-19, réanalyse 3, melodie) REEDS AND DRONES: the free reed (the
// harmonium, the accordion, the melodica, the shruti box), the bagpipe's
// chanter and its drones, and the drones of the voice (the didgeridoo's lip
// buzz, the overtone singer's whistle). The DSP of one note, shared by
// CANOPEE's DRONES engine (Drones.hpp) and ROSEE's REED source
// (rosee/MoreSources.hpp). Pure C++17, nothing allocated, no Rack header.
//
// A NOTE is up to seven little oscillators on the same key: the 8' reed, two
// more 8' reeds a little sharp and a little flat (MUSETTE: the beating of the
// accordion), the 16' and the 4' (REEDS: the registers of the harmonium), and
// two drones under it (DRONE: an octave under and a fourth under, the Sa and
// Pa of the shruti box, the tenor and the bass drones of the pipes). Each
// oscillator is a reed: a sine pushed through a soft clipper with a bias (the
// tongue that closes the slot on one side: tanh(k (sin + bias))), BRIGHT
// sets how hard (k, held under the Nyquist of its own pitch: no aliasing on
// the high notes). The MODEL chooses the bias and the hardness: a harmonium's
// round reed, the accordion's harder one, the melodica's sweet one, the
// chanter's nasal one, the lips of the didgeridoo (a narrow pulse), the
// glottis of the overtone singer (a band-limited saw).
// WHISTLE: a narrow resonance placed on harmonic 4..16 of the note (HARMONIC;
// it snaps toward the whole harmonics, as a singer's tongue does), the
// melody that an overtone singer whistles over his drone.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace drones {

constexpr float kTwoPi = 6.2831853f;
constexpr float kPi = 3.14159265f;

// (2026-12-04, lot 0312, souffles) HURDY, the hurdy-gurdy, after the seven:
// M_COUNT stays the seven that ROSEE's REED source knows (its draws as
// before, to the same numbers); CANOPEE's DRONES has M_ALL. Its chanterelle is
// a string rubbed by the wheel (Drones.hpp: drones::Wheel); here, its drones
// only: the bourdon an octave under and the mouche an octave and a fifth
// under (the G/C tuning: chanterelle G4, mouche G3, bourdon C3), rubbed too:
// band-limited saws (the Helmholtz motion of a string driven by friction).
enum Model { M_HARMONIUM, M_ACCORDION, M_MELODICA, M_SHRUTI, M_BAGPIPE, M_DIDGE, M_OVERTONE, M_COUNT, M_HURDY = M_COUNT, M_HARMONICA, M_STORGAN, M_ALL };  // (2026-12-25) the blues harp, the street organ after HURDY
/// <= 8 characters each (a column of the display).
constexpr const char* kModelNames[M_ALL] = {"HARMONIU", "ACCORDIO", "MELODICA", "SHRUTI", "BAGPIPE", "DIDGE", "OVERTONE", "HURDY", "HARMNICA", "ST ORGAN"};
constexpr const char* kModelSteps = "HARMONIU|ACCORDIO|MELODICA|SHRUTI|BAGPIPE|DIDGE|OVERTONE|HURDY|HARMNICA|ST ORGAN";

/// What a model gives the source and the body around it.
struct ModelShape {
	float bias;        // the reed's asymmetry (-: a narrow pulse, the lips)
	float edge;        // its hardness at BRIGHT 0.5
	float saw;         // 1: a band-limited saw (a glottis) in place of the reed
	float bodyHz[2];   // the body's two resonances (the box, the chanter's bore)
	float bodyQ[2];
	float tone;        // where the tone falls (0 dark .. 1 open)
};
constexpr ModelShape kShape[M_ALL] = {
	{0.25f, 2.2f, 0.f, {320.f, 1250.f}, {2.5f, 3.f}, 0.55f},   // HARMONIUM: a wooden box
	{0.35f, 3.2f, 0.f, {520.f, 2100.f}, {2.f, 3.5f}, 0.75f},   // ACCORDION: harder, brighter
	{0.12f, 1.4f, 0.f, {820.f, 2600.f}, {2.f, 2.5f}, 0.6f},    // MELODICA: sweet, a little plastic
	{0.22f, 1.8f, 0.f, {220.f, 900.f}, {2.5f, 2.5f}, 0.4f},    // SHRUTI: the dark box of a drone
	{0.5f, 4.f, 0.f, {1200.f, 3100.f}, {3.f, 4.f}, 0.85f},     // BAGPIPE: the nasal chanter
	{-0.55f, 3.5f, 0.f, {180.f, 560.f}, {4.f, 5.f}, 0.45f},    // DIDGE: the lips, a long tube
	{0.f, 1.f, 1.f, {600.f, 1800.f}, {2.f, 2.f}, 0.6f},        // OVERTONE: the glottis
	{0.f, 1.f, 1.f, {290.f, 560.f}, {3.f, 3.5f}, 0.6f},        // HURDY: rubbed strings, a lute-backed box
	// (2026-12-25) a small brass reed in the cup of two hands (est.); stopped wooden flue pipes
	// (saw 2: a flute's few partials, the odd ones first), a case with its front open.
	{0.3f, 3.4f, 0.f, {850.f, 2300.f}, {1.8f, 2.5f}, 0.7f},    // HARMONICA
	{0.f, 1.f, 2.f, {480.f, 1500.f}, {1.5f, 1.5f}, 0.7f},      // ST ORGAN
};

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
/// sin(2 pi ph), ph in 0..1 (within 0.1 %).
inline float sin01(float ph) {
	float x = ph < 0.5f ? 2.f * ph : 2.f * ph - 2.f;
	float y = 4.f * x * (1.f - std::fabs(x));
	return 0.225f * (y * std::fabs(y) - y) + y;
}
/// tanh within 2 % (a Pade), exact at the rails.
inline float softTanh(float x) {
	if (x < -3.f)
		return -1.f;
	if (x > 3.f)
		return 1.f;
	float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}
/// The polyBLEP of a saw's edge.
inline float blep(float t, float dt) {
	if (t < dt) {
		t /= dt;
		return t + t - t * t - 1.f;
	}
	if (t > 1.f - dt) {
		t = (t - 1.f) / dt;
		return t * t + t + t + 1.f;
	}
	return 0.f;
}

/// A state-variable band pass (the trapezoidal one), unity gain at its peak.
struct Svf {
	float ic1 = 0.f, ic2 = 0.f, a1 = 1.f, a2 = 0.f, a3 = 0.f, k = 1.f;
	void set(float hz, float q, float sr) {
		float g = std::tan(kPi * clampf(hz, 10.f, 0.45f * sr) / sr);
		k = 1.f / (q > 0.3f ? q : 0.3f);
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	float bp(float x) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		if (!std::isfinite(ic1) || !std::isfinite(ic2))
			ic1 = ic2 = 0.f;
		return k * v1;
	}
	void reset() { ic1 = ic2 = 0.f; }
};

/// How a note is voiced (the engine's settings of the moment).
struct Voicing {
	int model = M_HARMONIUM;
	float bright = 0.5f, reeds = 0.f, musette = 0.f, drone = 0.f;
	float whistle = 0.f, harmonic = 0.4f;
	float press = 0.f;  // the bellows' pressure now (0..1): a little harder, a little louder
};

constexpr int kReeds = 7;
enum ReedSlot { R_8, R_SHARP, R_FLAT, R_16, R_4, R_DRONE_LO, R_DRONE_4TH };

/// One note: its reeds, its drones, its whistle. tune() every 16 samples or
/// so, next() every sample: (l, r) about +-1.
struct Pipe {
	float ph[kReeds] = {}, inc[kReeds] = {}, edge[kReeds] = {};
	float g[kReeds] = {}, gTo[kReeds] = {};
	float norm = 1.f;
	Svf whistle;
	float whistleMix = 0.f;
	float dcX = 0.f, dcY = 0.f;

	void reset() {
		for (int i = 0; i < kReeds; i++)
			ph[i] = inc[i] = g[i] = gTo[i] = 0.f;
		whistle.reset();
		dcX = dcY = 0.f;
	}
	/// A new note: the phases scattered (seed), the levels at once.
	void start(uint32_t seed) {
		for (int i = 0; i < kReeds; i++) {
			seed = seed * 1664525u + 1013904223u;
			ph[i] = static_cast<float>(seed >> 8) * (1.f / 16777216.f);
		}
		whistle.reset();
		dcX = dcY = 0.f;
		for (int i = 0; i < kReeds; i++)
			g[i] = gTo[i];
	}
	/// The pitches and the levels of the reeds for a note at `hz`.
	void tune(float hz, float sr, const Voicing& v) {
		const int m = v.model >= 0 && v.model < M_ALL ? v.model : 0;
		const ModelShape& s = kShape[m];
		float cents = 30.f * clampf(v.musette, 0.f, 1.f);
		float up = std::exp2(cents / 1200.f);
		// (lot 0312) HURDY: the mouche an octave and a fifth under, not a fourth.
		const float mult[kReeds] = {1.f, up, 1.f / up, 0.5f, 2.f, 0.5f, m == M_HURDY ? 1.f / 3.f : 0.749154f};
		float reeds = clampf(v.reeds, 0.f, 1.f), drone = clampf(v.drone, 0.f, 1.f);
		gTo[R_8] = 1.f;
		gTo[R_SHARP] = gTo[R_FLAT] = 0.8f * clampf(4.f * v.musette, 0.f, 1.f);
		gTo[R_16] = 0.8f * clampf(2.f * reeds, 0.f, 1.f);
		gTo[R_4] = 0.55f * clampf(2.f * reeds - 1.f, 0.f, 1.f);
		gTo[R_DRONE_LO] = 0.75f * drone;
		gTo[R_DRONE_4TH] = 0.5f * drone;
		if (m == M_HURDY)  // (lot 0312) the strings rubbed by the wheel play the note: the drones alone here
			gTo[R_8] = gTo[R_SHARP] = gTo[R_FLAT] = gTo[R_16] = gTo[R_4] = 0.f;
		float sum = 0.f;
		for (int i = 0; i < kReeds; i++)
			sum += gTo[i] * gTo[i];
		norm = 1.f / std::sqrt(sum > 1e-6f ? sum : 1e-6f);
		if (m == M_HURDY)  // (lot 0312) the drones as loud as DRONE says, under the strings
			norm = 1.f;
		float b = clampf(v.bright, 0.f, 1.f);
		float hard = s.edge * (0.35f + 1.3f * b + 0.25f * clampf(v.press, 0.f, 1.f));
		for (int i = 0; i < kReeds; i++) {
			float f = hz * mult[i];
			inc[i] = clampf(f / sr, 0.f, 0.45f);
			// The edge held under its own Nyquist: harmonics up to ~0.2 sr.
			float top = 0.2f * sr / (f > 1.f ? f : 1.f);
			edge[i] = clampf(hard, 0.4f, top > 0.4f ? top : 0.4f);
			if (f > 0.45f * sr)
				gTo[i] = 0.f;
		}
		// The whistle: harmonic 4..16, snapped toward the whole ones.
		float n = 4.f + 12.f * clampf(v.harmonic, 0.f, 1.f);
		float whole = std::round(n);
		float at = hz * (whole + 0.25f * (n - whole));
		whistleMix = clampf(v.whistle, 0.f, 1.f);
		if (at > 0.42f * sr)
			whistleMix = 0.f;
		whistle.set(at, 18.f + 30.f * whistleMix, sr);
	}
	/// One reed at slot i.
	float reed(int i, const ModelShape& s) {
		ph[i] += inc[i];
		if (ph[i] >= 1.f)
			ph[i] -= 1.f;
		if (s.saw > 1.5f) {  // (2026-12-25) a stopped flue pipe: 1, 3, 5, and a little 2 (the stopper leaks)
			const float x = sin01(ph[i]), k = edge[i], x2 = x * x;
			const float top = inc[i] > 0.f ? 0.4f / inc[i] : 9.f;  // the partials under Nyquist
			float y = x + 0.12f * k * sin01(ph[i] + ph[i] - (ph[i] >= 0.5f ? 1.f : 0.f));
			if (top > 3.f)
				y += 0.28f * k * x * (3.f - 4.f * x2);
			if (top > 5.f)
				y += 0.09f * k * k * x * (5.f - 20.f * x2 + 16.f * x2 * x2);
			return 0.8f * y;
		}
		if (s.saw > 0.5f) {
			float y = 2.f * ph[i] - 1.f;
			y -= blep(ph[i], inc[i] > 1e-6f ? inc[i] : 1e-6f);
			return 0.6f * y;
		}
		float x = sin01(ph[i]);
		float k = edge[i];
		return softTanh(k * (x + s.bias)) - softTanh(k * s.bias);
	}
	void next(const Voicing& v, float& l, float& r) {
		const ModelShape& s = kShape[v.model >= 0 && v.model < M_ALL ? v.model : 0];
		float c = 0.f, side = 0.f;
		for (int i = 0; i < kReeds; i++) {
			g[i] += (gTo[i] - g[i]) * 0.002f;
			if (g[i] < 1e-4f && gTo[i] == 0.f) {
				g[i] = 0.f;
				continue;
			}
			float y = g[i] * reed(i, s);
			if (i == R_SHARP)
				side += y;
			else if (i == R_FLAT)
				side -= y;
			c += y;
		}
		c *= norm;
		side *= norm;
		if (whistleMix > 0.f)  // the level kept near the reeds' alone
			c = ((1.f - 0.6f * whistleMix) * c + whistleMix * 6.f * whistle.bp(c)) * (1.f + 0.6f * whistleMix);
		// The reed's bias leaves a DC: blocked here (20 Hz).
		float y = c - dcX + 0.9974f * dcY;
		dcX = c;
		dcY = y;
		l = y + 0.35f * side;
		r = y - 0.35f * side;
	}
};

/// The formants of the mouth (didgeridoo, overtone singing): A E I O U, then M
/// (a tenor: the house's table; M the hum of closed lips), as CHANT sings them.
struct Vowel {
	float hz[3], amp[3];
};
constexpr int kVowels = 6;
constexpr Vowel kVowelTable[kVowels] = {
	{{650.f, 1080.f, 2650.f}, {1.f, 0.5f, 0.45f}},   // A
	{{400.f, 1700.f, 2600.f}, {1.f, 0.2f, 0.25f}},   // E
	{{290.f, 1870.f, 2800.f}, {1.f, 0.18f, 0.13f}},  // I
	{{400.f, 800.f, 2600.f}, {1.f, 0.32f, 0.1f}},    // O
	{{350.f, 600.f, 2700.f}, {1.f, 0.1f, 0.03f}},    // U
	{{250.f, 1100.f, 2400.f}, {1.f, 0.05f, 0.03f}},  // M
};
/// The three formants at vowel `x` (0..1 over A E I O U M).
inline Vowel vowelAt(float x) {
	float p = clampf(x, 0.f, 1.f) * static_cast<float>(kVowels - 1);
	int i = static_cast<int>(p);
	i = i > kVowels - 2 ? kVowels - 2 : i;
	float t = p - static_cast<float>(i);
	Vowel o;
	for (int n = 0; n < 3; n++) {
		o.hz[n] = kVowelTable[i].hz[n] * std::pow(kVowelTable[i + 1].hz[n] / kVowelTable[i].hz[n], t);
		o.amp[n] = kVowelTable[i].amp[n] + (kVowelTable[i + 1].amp[n] - kVowelTable[i].amp[n]) * t;
	}
	return o;
}

}  // namespace drones

// --- (v1 cohérence, 2026-11-23) THE TRACT: BRUME's DRONES (once its own VOX file) ----------
// One file for the drones of the breath and the throat of the house: the reed
// above (CANOPEE DRONES, ROSEE DRONES) and the vocal tract below (BRUME DRONES,
// brume::vox is an alias of drones::tract). Each machine keeps the voice its
// patches were made with, to the sample.
// BRUME — VOX (2026-11-19, reanalysis 3, agent espace): the sixteenth engine,
// the drones of the breath and the throat that BRUME could not make
// (SONS4/MANQUES.md, "DRONE VOX": didgeridoo, overtone singing, the drone of
// the bagpipes). Pure C++17, nothing allocated, no Rack header.
//
// A note = a source through a vocal tract:
//   the source   MODE DIDGE: the buzz of the lips (a narrow pulse, rich);
//                THROAT: the glottis (a saw, softened); PIPES: a reed (odd
//                harmonics, a square that beats against its neighbours).
//                BUZZ its brightness (TIMBRE moves it), BREATH the air mixed
//                in (and alone between the pulses).
//   the tract    three formants (a male voice: U O A E I), VOWEL where it
//                stands (POSITION moves it), MOVE how fast it wanders (the
//                "wow-wow" of a didgeridoo, a singer's slow vowel).
//   the whistle  OVERTONE: one harmonic of the note (4 .. 16) picked out by a
//                narrow resonance, WHISTLE its level (overtone singing:
//                THROAT; MOVE > 0 = it walks from harmonic to harmonic, a
//                melody of the overtones, gliding).
//   the breath   PULSE: the swell of the circular breathing (DIDGE) or of the
//                bellows (PIPES), RATE its speed (0.1 .. 1.2 Hz).
// Each note is level-normalised (the same loudness whatever the vowel), the
// notes panned by the spread, a few cents apart (the drones beat).
namespace drones {
namespace tract {

constexpr int kVoices = 8;
constexpr int kBlock = 16;  // the tract's coefficients, every 16 samples
constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = 6.2831853f;
enum VoxN { VX_MODE, VX_VOWEL, VX_MOVE, VX_OVERTONE, VX_WHISTLE, VX_BUZZ, VX_BREATH, VX_PULSE, VX_RATE, VX_COUNT };
enum VoxMode { VM_DIDGE, VM_THROAT, VM_PIPES, VM_COUNT };

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

/// The topology-preserving state-variable filter, band-pass out.
struct Bp {
	float ic1 = 0.f, ic2 = 0.f, a1 = 1.f, a2 = 0.f, a3 = 0.f, k = 1.f;
	void reset() { ic1 = ic2 = 0.f; }
	void set(float hz, float q, float sr) {
		hz = std::min(std::max(hz, 20.f), 0.45f * sr);
		float g = std::tan(kPi * hz / sr);
		k = 1.f / std::max(q, 0.3f);
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	float process(float x) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		if (!std::isfinite(ic1 + ic2))
			reset();
		return v1 * k;  // unity gain at the centre
	}
};

inline float blep(float t, float dt) {
	if (t < dt) {
		t /= dt;
		return t + t - t * t - 1.f;
	}
	if (t > 1.f - dt) {
		t = (t - 1.f) / dt;
		return t * t + t + t + 1.f;
	}
	return 0.f;
}

/// The vowels of a male voice: F1, F2, F3 (Hz) and their levels.
struct Vowel {
	float f[3], g[3];
};
inline Vowel vowelAt(float x) {
	static const Vowel v[5] = {
		{{300.f, 870.f, 2240.f}, {1.f, 0.35f, 0.12f}},   // U
		{{450.f, 800.f, 2830.f}, {1.f, 0.6f, 0.15f}},    // O
		{{700.f, 1220.f, 2600.f}, {1.f, 0.7f, 0.25f}},   // A
		{{500.f, 1800.f, 2500.f}, {1.f, 0.55f, 0.35f}},  // E
		{{300.f, 2300.f, 3000.f}, {1.f, 0.4f, 0.3f}},    // I
	};
	x = clamp01(x) * 4.f;
	int i = std::min(3, static_cast<int>(x));
	float t = x - static_cast<float>(i);
	Vowel o;
	for (int k = 0; k < 3; k++) {
		o.f[k] = v[i].f[k] * std::pow(v[i + 1].f[k] / v[i].f[k], t);
		o.g[k] = v[i].g[k] + (v[i + 1].g[k] - v[i].g[k]) * t;
	}
	return o;
}

struct Voice {
	float ph = 0.f;
	Bp form[3], whistle;
	float lp = 0.f;         // the source's softening
	float vowel = -1.f;     // where the tract stands (-1: not yet)
	float over = -1.f;      // the harmonic whistled now (gliding)
	int overTo = 8;
	float wander = 0.f, wanderTo = 0.f;
	float lvl = 0.f;        // the follower of the tract's output (the normalisation)
	bool active = false;
	// Worked out every block (kBlock samples): the pitch, the softening, the
	// formants' levels, the normalisation.
	float hz = 0.f, lpA = 0.f, g[3] = {}, norm = 1.f;
};

struct Layer {
	Voice v[kVoices];
	uint32_t rng = 0x70C5EEDu;
	int block = 0;
	float sr = 48000.f;
	float breathPh = 0.f, movePh = 0.f, breathe = 1.f;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		for (Voice& x : v)
			x = Voice();
		block = 0;
		breathPh = movePh = 0.f;
	}
	float uni() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (rng >> 8) * (1.f / 16777216.f);
	}
	float white() { return 2.f * uni() - 1.f; }

	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* n = in.native;
		l = r = 0.f;
		int mode = std::min(VM_COUNT - 1, std::max(0, static_cast<int>(std::lround(n[VX_MODE]))));
		float move = clamp01(n[VX_MOVE]);
		float buzz = clamp01(n[VX_BUZZ] + (in.timbre - 0.5f) * 0.8f);
		float breath = clamp01(n[VX_BREATH]);
		float pulse = clamp01(n[VX_PULSE]);
		float rate = 0.1f + 1.1f * clamp01(n[VX_RATE]);
		float whistle = clamp01(n[VX_WHISTLE]);
		int overBase = std::min(16, std::max(4, static_cast<int>(std::lround(n[VX_OVERTONE]))));
		bool rebuild = --block <= 0;
		if (rebuild)
			block = kBlock;
		// The breath: the swell of circular breathing (a dip and a push, DIDGE)
		// or of the bellows (PIPES, softer); THROAT breathes less.
		breathPh += rate / sr;
		if (breathPh >= 1.f)
			breathPh -= 1.f;
		if (rebuild) {
			float swell = mode == VM_THROAT ? 0.4f : (mode == VM_PIPES ? 0.5f : 1.f);
			breathe = 1.f - pulse * swell * (0.5f - 0.5f * std::cos(kTwoPi * breathPh)) * 0.6f;
		}
		// The tract's wander (one slow phase for the layer, each note its offset).
		movePh += (0.05f + 1.5f * move * move) / sr;
		if (movePh >= 1.f)
			movePh -= 1.f;
		float vowelBase = clamp01(n[VX_VOWEL] + (in.position - 0.5f) * 0.6f);
		for (int i = 0; i < kVoices; i++) {
			const auto& vi = in.v[i];
			Voice& x = v[i];
			if (vi.amp <= 0.f) {
				if (x.active)
					x = Voice();
				continue;
			}
			static const float kCents[kVoices] = {0.f, 4.f, -5.f, 7.f, -3.f, 6.f, -7.f, 3.f};  // the drones beat a little
			bool fresh = !x.active;
			if (!x.active) {
				x.active = true;
				x.ph = uni();
				x.overTo = overBase;
				x.over = static_cast<float>(overBase);
				x.wander = x.wanderTo = 0.f;
				x.lvl = 0.3f;  // a first estimate on the loud side: the note swells in, no burst before the follower knows
			}
			if (rebuild || fresh) {
				float hz = vi.hz * std::exp2((in.pitchCents + (2.f + 6.f * in.spread) * kCents[i]) / 1200.f);
				x.hz = hz;
				float cut = std::min(0.45f * sr, hz * 2.f + 500.f * std::exp2(4.2f * buzz));
				x.lpA = 1.f - std::exp(-kTwoPi * cut / sr);
				// The vowel: where it stands, moved by the slow phase (DIDGE: a
				// wide "wow"; THROAT: a slow vowel; PIPES: almost still).
				float depth = mode == VM_DIDGE ? 0.45f : (mode == VM_THROAT ? 0.25f : 0.06f);
				float wob = std::sin(kTwoPi * (movePh + 0.17f * static_cast<float>(i)));
				float want = clamp01(vowelBase + depth * move * wob);
				x.vowel = x.vowel < 0.f ? want : x.vowel + (want - x.vowel) * 0.2f;
				Vowel vw = vowelAt(x.vowel);
				for (int k = 0; k < 3; k++)
					x.g[k] = vw.g[k];
				float lift = mode == VM_PIPES ? 1.25f : 1.f;  // a narrower bore: the formants up
				for (int k = 0; k < 3; k++)
					x.form[k].set(vw.f[k] * lift, vw.f[k] / (60.f + 30.f * static_cast<float>(k)), sr);
				// The whistle: MOVE > 0 walks it from harmonic to harmonic.
				if (move > 0.f && uni() < move * 0.6f * kBlock / sr) {
					int step = uni() < 0.5f ? -1 : 1;
					if (uni() < 0.3f)
						step *= 2;
					x.overTo = std::min(16, std::max(4, x.overTo + step));
					if (std::abs(x.overTo - overBase) > 5)
						x.overTo = overBase;
				}
				if (move <= 0.f)
					x.overTo = overBase;
				x.over += (static_cast<float>(x.overTo) - x.over) * 0.03f;
				float fw = hz * x.over;
				x.whistle.set(fw < 0.42f * sr ? fw : 0.42f * sr, 45.f, sr);
				x.norm = std::min(0.5f / std::sqrt(x.lvl + 1e-4f), 6.f);  // -30.3 LUFS at 0.32 (FM -25.1, ADDITIVE -27.0): +3.9 dB
			}
			const float hz = x.hz;
			// The source.
			float dt = std::min(hz / sr, 0.45f);
			x.ph += dt;
			if (x.ph >= 1.f)
				x.ph -= 1.f;
			float src;
			if (mode == VM_DIDGE) {
				float duty = 0.12f + 0.2f * (1.f - buzz);
				float p2 = x.ph + 1.f - duty;
				if (p2 >= 1.f)
					p2 -= 1.f;
				float s1 = 2.f * x.ph - 1.f - blep(x.ph, dt), s2 = 2.f * p2 - 1.f - blep(p2, dt);
				src = 0.5f * (s1 - s2) - (1.f - 2.f * duty) * 0.5f;  // a pulse, no DC
			}
			else if (mode == VM_PIPES) {
				float p2 = x.ph + 0.5f;
				if (p2 >= 1.f)
					p2 -= 1.f;
				float s1 = 2.f * x.ph - 1.f - blep(x.ph, dt), s2 = 2.f * p2 - 1.f - blep(p2, dt);
				src = 0.5f * (s1 - s2);  // a square: the odd harmonics, the reed
			}
			else
				src = 2.f * x.ph - 1.f - blep(x.ph, dt);  // the glottis: a saw, softened below
			// BUZZ: the softening of the source (a one-pole, 500 Hz .. 9 kHz over the note).
			x.lp += x.lpA * (src - x.lp);
			float air = white() * breath * (0.35f + 0.65f * (mode == VM_DIDGE ? 1.f : 0.5f));
			float exc = x.lp + air;
			// The tract.
			float y = 0.f;
			for (int k = 0; k < 3; k++)
				y += x.g[k] * x.form[k].process(exc);
			y += 0.12f * x.lp;  // the body of the source under the tract
			float ws = x.whistle.process(mode == VM_THROAT ? x.lp : y) * whistle * (mode == VM_THROAT ? 2.2f : 1.2f);
			y += ws;
			// The level: each note normalised (a slow follower, the vowel does
			// not move the loudness), then the breath's swell and the note's level.
			x.lvl += (y * y - x.lvl) * (1.f / (0.08f * sr));
			float out = y * x.norm * breathe * vi.amp;
			// The spread: notes alternately left and right.
			float pan = (i & 1 ? 0.35f : -0.35f) * (0.3f + 0.7f * in.spread);
			l += out * (1.f - pan);
			r += out * (1.f + pan);
		}
	}
};

}  // namespace tract
}  // namespace drones
