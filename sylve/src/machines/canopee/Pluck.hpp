#pragma once
// CANOPÉE — PLUCK, its plucked and struck strings (2026-11-18, lot SONS4,
// cordes): guitars (nylon, steel, electric), harp, clavinet, harpsichord,
// sitar, oud, koto, banjo. Pure C++17, no Rack header, nothing allocated
// after construction. Its host is in CordesHosts.hpp.
//
// (v1 cohérence, 2026-11-23) TWO PLUCKED STRINGS IN THE HOUSE, KEPT ON PURPOSE:
// CANOPEE PLUCK (canopee/Pluck.hpp: guitars, harp, clavinet, harpsichord,
// sitar..., a string per key, chords) and RACINE BASS GTR (racine/BassGtr.hpp:
// the electric bass and the double bass, one string, the line's slides and
// slaps, the bass's own body and pickups). They share the waveguide's idea, not
// their voicing; merging them would change one of the two sounds (the rule of
// the lot: no sound changes). One name each, which says what it plays.
//
// One engine, ten instruments (MODEL): a string per key, a waveguide
// (CordesDsp.hpp: the extended Karplus-Strong, its losses solved from two
// decay times, its dispersion, a Thiran fraction so every note is in tune),
// and what makes each instrument:
//   - THE PLUCK: a finger (a round pulse of a few ms), a plectrum or a quill
//     (shorter, with the scrape of its edge), a tangent or a hammer (CLAV:
//     struck, the string held as long as the key), sent into the string
//     through the comb of its POSITION (near the bridge: thin and bright; at
//     the middle: round, the even partials gone, as a harp's) [JOS, "Plucked
//     string synthesis", pick position comb].
//   - THE COURSE: a second string per key, at the unison a few cents off (the
//     oud's double courses) or an octave up (the 4' of the harpsichord, a
//     twelve-string) (COURSE, DETUNE).
//   - THE BRIDGE of the sitar (JAWARI, CordesDsp.hpp StringLoop::jaw): the
//     string grazes a curved bridge, the bright buzz that lasts the note; its
//     taraf, the sympathetic strings (SYMPA), tuned to the scale of Core.
//   - THE BODY: three or four resonances of its box (a classical's, a
//     dreadnought's, a harp's soundboard, the oud's bowl, a banjo's head, the
//     harpsichord's case), BODY their depth; or the magnetic PICKUP of the
//     electric and of the clavinet (NECK, MID, BRIDGE, both, out of phase:
//     where a pickup sits is a comb on the string [JOS]; its coil a
//     resonant lowpass).
//   - THE HAND: DAMP (the palm on the strings: short, dull), RELEASE (what
//     the key let go does: a guitar's finger damps it, a harp rings on),
//     BEND (the pressure of a pad bends its own note: the koto's oshide, the
//     sitar's meend, the guitar's bend), SLIDE (a new note slides from the
//     last one: the glissando).
// (2026-12-25, moteurs 5) THE STRINGS OF THE WORLD, after the twelve: KORA GUZHENG PIPA
// SHAMISEN SANTUR BOUZOUKI MANDOLIN SAZ (ref/moteurs/cordes_monde/SOURCES.md). ORNAMENT is what
// the hand adds, another thing on each (Extra): the plate that rattles on the kora's
// bridge, the guzheng's string pressed after the pluck and its slow yao, the plectrum on the
// skin of the shamisen, the finger on the soundboard of the saz, the roll of the four
// others when their note is pressed. It does nothing on the twelve before.
// Every continuous setting at its middle is the instrument as it is; GEN and
// MUTATE move them around it, the MODEL is what a factory sound sets.
//
// tests/test_sons4_cordes.cpp: in tune, the levels against the other
// engines, the jawari's buzz, the strum, the processor.
#include "CordesDsp.hpp"
#include "AddedEnv.hpp"  // (lot 19)

namespace canopee {
namespace cordes {
namespace pluck {

enum Param {
	PL_MODEL,     // the instrument
	PL_PICK,      // the attack's hardness
	PL_POSITION,  // where it is plucked
	PL_TONE,      // the losses of the high partials
	PL_DECAY,     // how long the string rings
	PL_DAMP,      // the palm on the strings
	PL_RELEASE,   // what a key let go does
	PL_BODY,      // the depth of the box's resonances / the pickup's coil
	PL_COURSE,    // the second string's level
	PL_DETUNE,    // its few cents
	PL_JAWARI,    // the sitar's bridge
	PL_SYMPA,     // the sympathetic strings
	PL_BEND,      // the pressure bends the note
	PL_SLIDE,     // a note slides from the last one
	PL_PICKUP,    // NECK | MID | BRIDGE | N+B | OUT
	PL_VELOCITY,  // velocity sensitivity
	PL_WIDTH,     // the strings spread in stereo
	PL_TUNE,      // +-50 cents
	PL_LEVEL,     // volume
	PL_ORNAMENT,  // (moteurs 5) what the hand adds to the strings of the world
	PL_COUNT
};
enum Model { M_NYLON, M_STEEL, M_ELEC, M_HARP, M_CLAV, M_HARPSI, M_SITAR, M_OUD, M_KOTO, M_BANJO, M_DULCIMER, M_CIMBALOM,
             M_KORA, M_GUZHENG, M_PIPA, M_SHAMISEN, M_SANTUR, M_BOUZOUKI, M_MANDOLIN, M_SAZ, M_COUNT };  // the numbers are saved: a new one goes last
constexpr const char* kModelSteps = "NYLON|STEEL|ELEC|HARP|CLAV|HARPSI|SITAR|OUD|KOTO|BANJO|DULCIMER|CIMBALOM|KORA|GUZHENG|PIPA|SHAMISEN|SANTUR|BOUZOUKI|MANDOLIN|SAZ";
constexpr int kModelsBefore = M_KORA;  // the list the locks of before were written over
/// Pressed, its note rolls (the hammers, the nails, the plectrum) instead of bending.
constexpr bool struckModel(int m) { return m == M_DULCIMER || m == M_CIMBALOM; }
constexpr bool rollModel(int m) { return struckModel(m) || m == M_SANTUR || m == M_PIPA || m == M_BOUZOUKI || m == M_MANDOLIN; }
enum Pickup { PU_NECK, PU_MID, PU_BRIDGE, PU_BOTH, PU_OUT, PU_COUNT };
constexpr const char* kPickupSteps = "NECK|MID|BRIDGE|N+B|OUT";
enum Course { CO_UNISON, CO_OCTAVE, CO_LOW };  // CO_LOW: an octave apart on the low courses, unison above

/// What makes each instrument (est., from the instruments' descriptions and
/// measured decays where they are published; the bodies after the main
/// resonances of each: a guitar's air and top modes near 100 and 200 Hz
/// [Fletcher & Rossing, "The Physics of Musical Instruments", ch. 9], the
/// banjo's head near 300 Hz and its bright bridge, the harp's soundboard).
struct ModelDef {
	float t60Lo, t60Hi;   // T60 (s) at E2 and at E6
	float share;          // T60 at 3 kHz as a share of the fundamental's
	float pulseMs;        // the pluck's length at the middle of PICK
	float scrape;         // the plectrum's noise in it
	float pos;            // where it is plucked (share of the string)
	float stiff;          // B, the stiffness
	int course;           // CO_UNISON / CO_OCTAVE
	float courseLevel;    // its level at the middle of COURSE
	float releaseT;       // T60 (s) of a key let go
	float jaw;            // the bridge's buzz at the middle of JAWARI
	float sympa;          // the sympathetic strings at the middle of SYMPA
	float bend;           // semitones of the pressure at the middle of BEND
	bool pickup, struck;
	float gain;           // the level (calibrated: the instruments alike)
	float peaks[4][3];    // the body: Hz, Q, dB (0 Hz = none)
};
constexpr ModelDef kModels[M_COUNT] = {
	// NYLON: a classical guitar, fingers, warm, a soft release.
	{3.5f, 1.2f, 0.10f, 2.2f, 0.f, 0.17f, 6e-6f, CO_UNISON, 0.f, 0.25f, 0.f, 0.f, 0.5f, false, false, 1.00f,
	 {{98.f, 1.3f, 5.f}, {205.f, 1.6f, 4.f}, {420.f, 2.f, 2.f}, {2600.f, 1.f, -3.f}}},
	// STEEL: a dreadnought, a plectrum, bright, long; a twelve-string up COURSE.
	{5.0f, 1.6f, 0.22f, 0.9f, 0.25f, 0.13f, 2e-5f, CO_OCTAVE, 0.f, 0.2f, 0.f, 0.f, 0.6f, false, false, 0.99f,
	 {{102.f, 1.2f, 5.f}, {190.f, 1.5f, 4.f}, {520.f, 2.f, 2.f}, {3200.f, 1.f, 2.f}}},
	// ELEC: a solid body, steel strings, its magnetic pickup, a long sustain.
	{7.0f, 2.2f, 0.18f, 0.7f, 0.15f, 0.14f, 2e-5f, CO_UNISON, 0.f, 0.15f, 0.f, 0.f, 1.f, true, false, 1.15f,
	 {{0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}}},
	// HARP: plucked near the middle with the finger's flesh, rings on.
	{6.0f, 1.8f, 0.12f, 3.0f, 0.f, 0.42f, 4e-6f, CO_OCTAVE, 0.f, 3.f, 0.f, 0.f, 0.3f, false, false, 0.85f,
	 {{180.f, 0.9f, 3.f}, {450.f, 1.2f, 2.f}, {1400.f, 1.f, 1.f}, {0.f, 1.f, 0.f}}},
	// CLAV: a tangent strikes the string under the key, the yarn damps it at
	// once when the key comes up; two pickups.
	{4.0f, 1.5f, 0.35f, 0.35f, 0.f, 0.06f, 3e-5f, CO_UNISON, 0.f, 0.035f, 0.f, 0.f, 0.f, true, true, 2.24f,
	 {{0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}}},
	// HARPSI: a quill plucks near the end, bright; the 4' an octave up.
	{5.0f, 1.4f, 0.45f, 0.3f, 0.15f, 0.09f, 1.5e-5f, CO_OCTAVE, 0.55f, 0.12f, 0.f, 0.f, 0.f, false, false, 0.94f,
	 {{140.f, 1.f, 2.f}, {520.f, 1.5f, 3.f}, {2200.f, 1.2f, 3.f}, {0.f, 1.f, 0.f}}},
	// SITAR: the jawari, the taraf on the scale, the meend on the pressure.
	{5.5f, 2.5f, 0.30f, 0.6f, 0.2f, 0.12f, 1e-5f, CO_UNISON, 0.f, 0.6f, 0.65f, 0.45f, 1.5f, false, false, 0.30f,
	 {{150.f, 1.f, 3.f}, {380.f, 1.5f, 3.f}, {1900.f, 1.5f, 2.f}, {0.f, 1.f, 0.f}}},
	// OUD: fretless, a risha (plectrum), double courses, the deep bowl.
	{3.0f, 0.9f, 0.14f, 0.8f, 0.3f, 0.16f, 6e-6f, CO_UNISON, 0.85f, 0.3f, 0.f, 0.f, 0.8f, false, false, 0.81f,
	 {{110.f, 1.2f, 5.f}, {260.f, 1.4f, 3.f}, {800.f, 1.5f, 1.f}, {3500.f, 1.f, -4.f}}},
	// KOTO: picks on the fingers, a long board, the oshide (pressure) bends up.
	{5.0f, 1.5f, 0.25f, 0.6f, 0.1f, 0.2f, 8e-6f, CO_UNISON, 0.f, 1.2f, 0.f, 0.f, 2.f, false, false, 0.81f,
	 {{120.f, 1.f, 3.f}, {330.f, 1.4f, 3.f}, {1250.f, 1.2f, 2.f}, {0.f, 1.f, 0.f}}},
	// BANJO: a head for a soundboard, bright, short.
	{1.6f, 0.6f, 0.30f, 0.6f, 0.3f, 0.1f, 1.5e-5f, CO_UNISON, 0.f, 0.15f, 0.f, 0.f, 0.6f, false, false, 1.60f,
	 {{300.f, 1.2f, 4.f}, {1200.f, 1.f, 4.f}, {2600.f, 1.2f, 5.f}, {120.f, 0.8f, -5.f}}},
	// (2026-12-25) DULCIMER: wooden hammers, courses of two not quite in unison, no damper [a contact
	// of 2 to 4 ms, longer in the bass]; the pressure rolls the hammers (control()).
	{4.5f, 1.6f, 0.26f, 1.6f, 0.1f, 0.11f, 1.5e-5f, CO_UNISON, 0.9f, 2.6f, 0.f, 0.f, 0.f, false, false, 0.85f,
	 {{190.f, 1.f, 3.f}, {480.f, 1.3f, 3.f}, {1700.f, 1.2f, 2.f}, {0.f, 1.f, 0.f}}},
	// CIMBALOM: 3 to 5 strings a course, a big soundboard, cotton-wound sticks, a damper pedal
	// [Schunda 1874] (RELEASE up: the pedal down).
	{7.0f, 1.8f, 0.34f, 1.1f, 0.15f, 0.08f, 3e-5f, CO_UNISON, 1.f, 0.45f, 0.f, 0.f, 0.f, false, false, 0.8f,
	 {{110.f, 1.f, 4.f}, {300.f, 1.3f, 3.f}, {1100.f, 1.f, 2.f}, {3000.f, 1.f, 3.f}}},
	// (moteurs 5) KORA: nylon lines plucked by the nails of the thumbs, a cow skin over half a
	// calabash (a broad hollow resonance, little under it), short.
	{2.6f, 0.9f, 0.16f, 1.0f, 0.1f, 0.24f, 3e-6f, CO_UNISON, 0.f, 1.1f, 0.f, 0.06f, 0.3f, false, false, 0.6f,
	 {{165.f, 1.1f, 7.f}, {390.f, 1.2f, 5.f}, {950.f, 1.4f, 3.f}, {3400.f, 0.9f, -6.f}}},
	// GUZHENG: steel wound with nylon, picks near the bridge, a long board that rings; the left
	// hand presses behind the bridge (ORNAMENT, and the pressure: up to a minor third).
	{9.0f, 3.2f, 0.40f, 0.45f, 0.1f, 0.09f, 1.2e-5f, CO_UNISON, 0.f, 3.2f, 0.f, 0.14f, 3.f, false, false, 0.55f,
	 {{180.f, 1.f, 4.f}, {560.f, 1.3f, 5.f}, {1700.f, 1.f, 3.f}, {5000.f, 0.8f, -4.f}}},
	// PIPA: false nails on nylon over steel, tall frets, a shallow body: nasal, short.
	{2.2f, 0.7f, 0.42f, 0.35f, 0.25f, 0.12f, 8e-6f, CO_UNISON, 0.f, 0.22f, 0.f, 0.f, 1.5f, false, false, 1.f,
	 {{120.f, 0.8f, -6.f}, {470.f, 1.6f, 6.f}, {830.f, 2.f, 5.f}, {2700.f, 1.3f, 4.f}}},
	// SHAMISEN: silk, a skin on a small box, no fret; the lowest string grazes the neck (sawari).
	{1.3f, 0.45f, 0.24f, 0.6f, 0.2f, 0.15f, 4e-6f, CO_UNISON, 0.f, 0.16f, 0.5f, 0.f, 1.f, false, false, 1.25f,
	 {{210.f, 0.9f, -4.f}, {620.f, 1.5f, 8.f}, {1300.f, 1.8f, 4.f}, {4200.f, 1.f, -5.f}}},
	// SANTUR: courses of four thin strings, light sticks of bare wood, no damper at all.
	{4.0f, 2.4f, 0.62f, 0.28f, 0.1f, 0.07f, 1.0e-5f, CO_UNISON, 1.f, 5.0f, 0.f, 0.1f, 0.f, false, false, 0.55f,
	 {{260.f, 1.1f, -3.f}, {900.f, 1.3f, 3.f}, {3400.f, 0.9f, 8.f}, {100.f, 0.7f, -9.f}}},
	// BOUZOUKI: steel, a deep staved bowl, the low courses with their octave [C3C4 F3F4 A3A3 D4D4].
	{4.2f, 1.3f, 0.48f, 0.4f, 0.35f, 0.1f, 1.2e-5f, CO_LOW, 0.8f, 0.22f, 0.f, 0.f, 0.5f, false, false, 1.f,
	 {{145.f, 1.2f, 4.f}, {330.f, 1.5f, 4.f}, {2400.f, 1.1f, 6.f}, {700.f, 1.2f, -4.f}}},
	// MANDOLIN: the same courses, all at the unison, short; its first modes at 318, 377, 1117 Hz.
	{1.9f, 0.75f, 0.45f, 0.45f, 0.3f, 0.13f, 1.0e-5f, CO_UNISON, 0.9f, 0.16f, 0.f, 0.f, 0.4f, false, false, 1.f,
	 {{318.f, 2.f, 6.f}, {377.f, 2.f, 4.f}, {1117.f, 1.6f, 5.f}, {130.f, 0.8f, -8.f}}},
	// SAZ: three courses on a long thin neck, an octave in them, a soft cherry-bark plectrum, the
	// open strings that sing along.
	{3.4f, 1.1f, 0.36f, 0.5f, 0.15f, 0.2f, 7e-6f, CO_OCTAVE, 0.45f, 0.5f, 0.12f, 0.15f, 0.8f, false, false, 0.45f,
	 {{230.f, 1.4f, 4.f}, {500.f, 1.6f, 5.f}, {1600.f, 1.4f, 4.f}, {3800.f, 1.f, -4.f}}},
};
/// (moteurs 5) What the strings of the world have besides: the strings of a course, the knock of the
/// hand or of the plectrum on the skin or the wood (its level at ORNAMENT 1, Hz, ms, its noise).
struct Extra {
	int strings;
	float knock, hz, ms, noise;
};
constexpr Extra kExtra[M_COUNT - M_KORA] = {
	{2, 0.f, 0.f, 0.f, 0.f},                // KORA
	{2, 0.f, 0.f, 0.f, 0.f},                // GUZHENG
	{2, 0.f, 0.f, 0.f, 0.f},                // PIPA
	{2, 2.6f, 390.f, 34.f, 0.7f},           // SHAMISEN: the bachi on the skin
	{4, 0.f, 0.f, 0.f, 0.f},                // SANTUR
	{2, 0.f, 0.f, 0.f, 0.f},                // BOUZOUKI
	{2, 0.f, 0.f, 0.f, 0.f},                // MANDOLIN
	{2, 2.4f, 185.f, 70.f, 0.35f},          // SAZ: the finger on the soundboard
};
constexpr const Extra& extraOf(int m) { return kExtra[m >= M_KORA && m < M_COUNT ? m - M_KORA : 0]; }
constexpr int kStrings = 4;  // the most a course has

constexpr int kVoices = 12;
/// The top key of each instrument (MODEL order).
constexpr int kHighest[M_COUNT] = {88, 88, 88, 103, 89, 89, 84, 84, 91, 91, 93, 88, 86, 91, 88, 84, 96, 86, 96, 86};
/// (lot 26) What each loses over A3, in dB an octave (measured on the notes A2 to A6).
constexpr float kTreble[M_COUNT] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, 2.5f, 0.f, 0.f, 0.f, 0.f, 1.5f, 0.8f, 3.f, 2.5f, 0.f, 0.f};
constexpr int kRoom = 4096;   // the line of a string: C1 at 96 kHz
constexpr int kExcRoom = 4096;

/// 0.5 is the instrument's: x2^(range) at 1, x2^(-range) at 0.
inline float around(float p, float octaves) { return std::exp2((clamp01(p) - 0.5f) * 2.f * octaves); }

struct Voice {
	int note = -1;
	bool on = false, key = false;
	bool hushed = false;  // (FIX2) ALL OFF caught it ringing: the fast damp, this voice only
	StringLoop s[kStrings];
	std::vector<float> exc;
	int excLen = 0, excPos = 0;
	float pitch = 60.f, target = 60.f;  // where it is, where it slides to
	float glide = 0.f;                  // per control block
	float bend = 0.f;                   // the pressure's, smoothed
	float tuned = -1000.f;              // the pitch it was tuned at
	int made = -1, rev = 0;             // (corr3) its instrument, the settings it was tuned with
	float disp[kStrings] = {}, dispF[kStrings] = {}, dispB[kStrings] = {};  // (corr3) the dispersion found, and for what
	float vel = 0.f;
	float gOpen[kStrings] = {}, gDamp[kStrings] = {}, gNow[kStrings] = {};
	float swell = 0.f;                  // (moteurs 5) the guzheng's hand: seconds since the pluck
	float knock[2] = {}, knockC = 0.f, knockS = 0.f, knockNoise = 0.f, knockLp = 0.f;  // the skin struck
	float rattle = 0.f, rattleEnv = 0.f, rattleHp = 0.f;  // the kora's plate
	float courseGain = 0.f;
	float panL = 0.7f, panR = 0.7f, gain = 1.f;
	float thunk = 0.f, thunkLp = 0.f;   // a clavinet's key up, a harpsichord's jack
	bool damped = false;
	Quiet quiet;
	uint32_t age = 0;
	int fade = 0, nextNote = -1;
	float nextVel = 0.f;
	float roll = 0.f;  // (2026-12-25) seconds to the next stroke of the hammers
	bool left = false;
};

struct Engine {
	float p[PL_COUNT] = {};
	float sr = 48000.f;
	float glideSr = 0.f, glideE = 0.f;  // (corr3) an exp() of process(), made once a sample rate
	float bendSemis = 0.f;   // the bender (CANOPEE's fine, a link's bend)
	const float* press = nullptr;  // pressure per note (the host's), may be null
	float pressAll = 0.f;
	Voice v[kVoices];
	ownpoly::VoiceMod vm;  // (parnote) each string its pitch, its loudness
	ownpoly::AddedEnv<kVoices> own;  // (lot 19) Attack and Sustain
	float ownSemis(const Voice& x) const { return vm.noteMask ? vm.semis(static_cast<int>(&x - v)) : 0.f; }
	uint32_t clock = 0;
	Rng rng;
	SympBank symp;
	Body body[2];
	Lowpass2 coil[2];
	int lastModel = -1;
	float lastBody = -1.f;
	int lastPickupModel = -1;
	float lastNote = -1.f;
	int ctl = 0;
	float heard[5] = {};  // (corr3) Tone, Damp, Decay, Release, Jawari, as the strings have them
	int heardWait = 0, rev = 0;
	float sympPitch[SympBank::kMax] = {};
	int sympCount = 0;
	bool sympDirty = true;

	Engine() {
		p[PL_MODEL] = 0.f;
		for (int i = 1; i < PL_COUNT; i++)
			p[i] = 0.5f;
		p[PL_DAMP] = 0.f;
		p[PL_SLIDE] = 0.f;
		p[PL_PICKUP] = static_cast<float>(PU_BRIDGE);
		p[PL_VELOCITY] = 0.7f;
		p[PL_LEVEL] = 1.f;
		for (Voice& x : v) {
			for (StringLoop& s : x.s)
				s.make(kRoom, 4);
			x.exc.assign(kExcRoom, 0.f);
		}
		symp.make(96000.f);
		setSampleRate(48000.f);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		symp.sr = sr;
		for (int i = 0; i < SympBank::kMax; i++)
			symp.pitch[i] = -1.f;
		lastModel = -1;
		sympDirty = true;
		for (Voice& x : v) {
			x.on = false;
			x.key = false;
			x.note = -1;
			for (float& f : x.dispF)
				f = 0.f;
			for (StringLoop& s : x.s)
				s.clear();
		}
		symp.clear();
		for (int k = 0; k < 2; k++) {
			body[k].clear();
			coil[k].clear();
		}
	}
	int model() const {
		int m = static_cast<int>(p[PL_MODEL] + 0.5f);
		return m < 0 ? 0 : (m >= M_COUNT ? M_COUNT - 1 : m);
	}
	const ModelDef& def() const { return kModels[model()]; }
	int strings() const { return extraOf(model()).strings; }
	float ornament() const { return model() >= M_KORA ? clamp01(p[PL_ORNAMENT]) : 0.f; }
	/// The roll of its note under the pressure (else the pressure bends it).
	bool rolls() const { return struckModel(model()) || (rollModel(model()) && p[PL_ORNAMENT] > 0.02f); }
	/// The sympathetic strings' pitches (MIDI), from the host (the scale of Core).
	void setSympathetic(const float* pitches, int n) {
		n = n > SympBank::kMax ? SympBank::kMax : n;
		bool same = n == sympCount;
		for (int i = 0; i < n && same; i++)
			same = sympPitch[i] == pitches[i];
		if (same)
			return;
		for (int i = 0; i < n; i++)
			sympPitch[i] = pitches[i];
		sympCount = n;
		sympDirty = true;
	}

	void setupShared() {
		const ModelDef& d = def();
		int m = model();
		float b = clamp01(p[PL_BODY]);
		if (m != lastModel || std::fabs(b - lastBody) > 0.01f) {
			lastModel = m;
			lastBody = b;
			for (int k = 0; k < 2; k++) {
				body[k].count = 0;
				for (int i = 0; i < 4; i++) {
					if (d.peaks[i][0] <= 0.f)
						continue;
					float hz = d.peaks[i][0] * (k ? 1.06f : 1.f);
					body[k].p[body[k].count++].set(hz, d.peaks[i][1], d.peaks[i][2] * 2.f * b, sr);
				}
				// The coil: its resonance, higher and flatter for the clavinet.
				float hz = m == M_CLAV ? 4800.f : 3600.f;
				coil[k].set(hz * (0.8f + 0.5f * (1.f - b)), 0.8f + 2.2f * b, sr);
			}
		}
		if (sympDirty) {
			sympDirty = false;
			for (int i = 0; i < sympCount; i++)
				symp.tune(i, sympPitch[i], 4.f);
			symp.count = sympCount;
		}
	}

	// --- a string ---------------------------------------------------------------------------
	float decayOf(float note) const {
		const ModelDef& d = def();
		float t = std::exp(lerpf(std::log(d.t60Lo), std::log(d.t60Hi), clampf((note - 40.f) / 48.f, -0.5f, 1.5f)));
		t *= around(p[PL_DECAY], 1.5f);
		t *= 1.f - 0.93f * clamp01(p[PL_DAMP]);
		return t < 0.04f ? 0.04f : t;
	}
	void tuneVoice(Voice& x) {
		const ModelDef& d = def();
		float pitch = x.pitch + x.bend + bendSemis + (clamp01(p[PL_TUNE]) - 0.5f);
		if (vm.noteMask)
			pitch += ownSemis(x);  // (parnote)
		float damp = clamp01(p[PL_DAMP]);
		float share = d.share * around(p[PL_TONE], 1.6f) * (1.f - 0.85f * damp);
		share = clampf(share, 0.01f, 0.95f);
		float t60 = decayOf(pitch);
		float jaw = clamp01(d.jaw + (clamp01(p[PL_JAWARI]) - 0.5f) * 2.f * (p[PL_JAWARI] > 0.5f ? 1.f - d.jaw : d.jaw));
		if (model() == M_SHAMISEN)  // the lowest string alone has the sawari: gone two octaves up
			jaw *= clampf((72.f - x.target) / 18.f, 0.f, 1.f);
		const int ns = x.courseGain > 0.001f ? strings() : 1;  // (corr3) process() reads no other
		for (int k = 0; k < ns; k++) {
			float pk = pitch;
			if (k == 1)
				pk += d.course == CO_OCTAVE || (d.course == CO_LOW && x.target < 56.5f) ? 12.f : 0.f;
			if (k == 1)
				pk += 0.01f * std::pow(clamp01(p[PL_DETUNE]), 1.5f) * 22.f;
			if (k > 1)  // the other two of a santur's course, on the other side
				pk += 0.01f * std::pow(clamp01(p[PL_DETUNE]), 1.5f) * (k == 2 ? -17.f : 9.f);
			float f0 = noteHz(pk);
			float b = d.stiff;
			// One allpass stage of dispersion is enough for a few low partials' stretch.
			float disp = 0.f;
			if (b > 1e-6f && x.dispF[k] == f0 && x.dispB[k] == b)
				disp = x.disp[k];  // (corr3) the same pitch: found already
			else if (b > 1e-6f) {
				float w0 = kTwoPi * f0 / sr, w3 = 3.f * w0 * std::sqrt((1.f + 9.f * b) / (1.f + b));
				if (w3 < 2.5f) {
					float want = sr / f0 * (1.f - 3.f * w0 / w3);
					float lo = -0.9f, hi = 0.f;
					for (int it = 0; it < 18; it++) {
						float a = 0.5f * (lo + hi);
						float got = 2.f * (allpassDelay(a, w0) - allpassDelay(a, w3));
						if (got > want)
							lo = a;
						else
							hi = a;
					}
					disp = 0.5f * (lo + hi);
				}
				x.disp[k] = disp;
				x.dispF[k] = f0;
				x.dispB[k] = b;
			}
			float tk = t60 * (k == 1 ? 0.85f : (k > 1 ? 0.93f : 1.f));
			StringTune st = tuneString(f0, sr, tk, tk * share, 3000.f, disp, b > 1e-6f ? 2 : 0, 0.f, 0.f, kRoom, 2);
			x.s[k].t = st;
			x.s[k].jaw = k == 0 ? jaw : jaw * 0.5f;
			x.s[k].jawFall = std::exp(-1.f / (0.05f * sr));
			x.gOpen[k] = st.g;
			float tr = d.releaseT * around(p[PL_RELEASE], 2.f);
			float gd = std::pow(10.f, -3.f / (tr * f0));
			x.gDamp[k] = gd < st.g ? gd : st.g;
		}
		x.tuned = pitch;
		x.rev = rev;
	}
	/// The pluck (or the tangent) into the voice's excitation.
	void pluckInto(Voice& x, float vel) {
		const ModelDef& d = def();
		float pick = clamp01(p[PL_PICK] + 0.03f * rng.next());  // (lot 26) no two plucks alike: the nail, the place
		float vs = clamp01(p[PL_VELOCITY]);
		float vv = (1.f - vs) * 0.7f + vs * vel;
		float ms = d.pulseMs * around(1.f - pick, 1.2f) * (1.35f - 0.7f * vv);
		float period = sr / noteHz(x.target);
		int len = static_cast<int>(ms * 0.001f * sr);
		if (static_cast<float>(len) > 0.9f * period)
			len = static_cast<int>(0.9f * period);  // a finger on a short string: no longer than its period
		if (static_cast<float>(len) < 0.35f * period)
			len = static_cast<int>(0.35f * period);  // never a spike much shorter than the period
		if (len < 2)
			len = 2;
		float pos = clampf(d.pos * around(p[PL_POSITION], 1.2f) * (1.f + 0.04f * rng.next()), 0.03f, 0.5f);
		int at = static_cast<int>(pos * period);
		if (at < 1)
			at = 1;
		if (len + at > kExcRoom - 1)
			len = kExcRoom - 1 - at;
		float shape = 1.f + 2.5f * pick * vv;
		float sum = 0.f;
		float* e = x.exc.data();
		float scrape = d.scrape * (0.5f + pick);
		float lp = 0.f;
		for (int i = 0; i < len; i++) {
			float s = std::sin(kPi * (static_cast<float>(i) + 0.5f) / static_cast<float>(len));
			float n = rng.next();
			lp += 0.3f * (n - lp);
			e[i] = std::pow(s, shape) * (1.f + scrape * lp * 1.5f);
			sum += std::fabs(e[i]);
		}
		float amp = std::pow(vv, 1.4f);
		float norm = amp * (20.f / (sum > 1e-3f ? sum : 1e-3f)) * std::sqrt(static_cast<float>(len) / (0.001f * sr));
		for (int i = 0; i < len; i++)
			e[i] *= norm;
		for (int i = len; i < len + at; i++)
			e[i] = 0.f;
		for (int i = len + at - 1; i >= at; i--)
			e[i] -= e[i - at];
		x.excLen = len + at;
		x.excPos = 0;
	}
	/// (moteurs 5) What the hand does with the pluck: the skin or the wood struck.
	void strike(Voice& x, float vel) {
		const float o = ornament();
		x.rattle = x.rattleEnv = x.rattleHp = 0.f;
		x.knockNoise = x.knockLp = 0.f;
		if (!x.on)
			x.knock[0] = x.knock[1] = 0.f;
		const Extra& e = extraOf(model());
		if (model() < M_KORA || e.knock <= 0.f || o <= 0.f)
			return;
		const float r = std::exp(-6.9f / (0.001f * 4.f * e.ms * sr)), w = kTwoPi * e.hz / sr;
		x.knockC = r * std::cos(w);
		x.knockS = r * std::sin(w);
		const float a = 0.16f * e.knock * o * (0.25f + 0.75f * vel);
		x.knock[0] += a;
		x.knockNoise = a * e.noise * 2.f;
	}
	/// Its sound, a sample.
	float struck(Voice& x) {
		const float a = x.knockC * x.knock[0] - x.knockS * x.knock[1], b = x.knockS * x.knock[0] + x.knockC * x.knock[1];
		x.knock[0] = std::fabs(a) + std::fabs(b) > 1e-9f ? a : 0.f;
		x.knock[1] = x.knock[0] != 0.f ? b : 0.f;
		float y = b;
		if (x.knockNoise > 1e-7f) {
			x.knockLp += clampf(18000.f / sr, 0.05f, 0.9f) * (rng.next() - x.knockLp);
			y += x.knockNoise * x.knockLp;
			x.knockNoise *= 1.f - 330.f / sr;
		}
		return y;
	}
	/// The plate on the kora's bridge: it leaves the wood when the string pulls past a
	/// threshold that follows the note, and rattles until it is back.
	float rattled(Voice& x, float y, float o) {
		const float a = std::fabs(y);
		x.rattleEnv = a > x.rattleEnv ? a : x.rattleEnv * (1.f - 9.f / sr);
		const float over = y - 0.45f * x.rattleEnv;
		x.rattle += clampf(9000.f / sr, 0.05f, 0.9f) * ((over > 0.f ? over : 0.f) - x.rattle);
		const float n = x.rattle * (0.6f + 0.9f * rng.next());
		x.rattleHp += clampf(11000.f / sr, 0.05f, 0.9f) * (n - x.rattleHp);
		return 7.f * o * (n - x.rattleHp);
	}
	float noteGain(float note) const {
		// (calibrated: tests/test_sons4_cordes.cpp) the bass a little up, the top down.
		// (lot 26) The bright ones of the world more so over A3 (kTreble): A5 stood 8 to 13 dB over A2.
		const float over = note > 57.f ? std::fmin((note - 57.f) / 12.f, 2.f) : 0.f;
		return std::exp2(-0.12f * (note - 60.f) / 12.f - kTreble[model()] * over / 6.02f) * def().gain;
	}
	Voice* pick(int note) {
		for (Voice& x : v)
			if (x.on && x.note == note && x.fade == 0)
				return &x;
		for (Voice& x : v)
			if (!x.on)
				return &x;
		Voice* best = nullptr;
		float least = 1e9f;
		for (Voice& x : v)
			if (!x.key && x.fade == 0 && x.quiet.env < least) {
				least = x.quiet.env;
				best = &x;
			}
		if (!best) {
			uint32_t oldest = 0xFFFFFFFFu;
			for (Voice& x : v)
				if (x.fade == 0 && x.age < oldest) {
					oldest = x.age;
					best = &x;
				}
		}
		return best ? best : &v[0];
	}
	void start(Voice& x, int note, float vel, bool again) {
		const ModelDef& d = def();
		x.note = note;
		x.key = true;
		x.vel = vel;
		x.age = ++clock;
		x.target = static_cast<float>(note);
		float slide = clamp01(p[PL_SLIDE]);
		if (!again) {
			for (StringLoop& s : x.s)
				s.clear();
			x.pitch = slide > 0.01f && lastNote >= 0.f ? lastNote : x.target;
			x.bend = 0.f;
			if (model() == M_GUZHENG)  // it starts under its note
				x.bend = -2.f * ornament() * (0.4f + 0.6f * vel);
			float w = clamp01(p[PL_WIDTH]);
			float pan = clampf((x.target - 60.f) / 30.f, -1.f, 1.f) * w * 0.8f;
			x.panL = std::cos((pan + 1.f) * kPi * 0.25f);
			x.panR = std::sin((pan + 1.f) * kPi * 0.25f);
			x.quiet.reset();
		}
		else {
			// The same string plucked again: the finger stops it first.
			for (StringLoop& s : x.s)
				for (float& b : s.line.buf)
					b *= 0.35f;
			x.quiet.reset();
		}
		x.swell = 0.f;
		x.glide = slide > 0.01f ? 1.f - std::exp(-16.f / (slide * 0.35f * sr)) : 1.f;
		x.gain = noteGain(x.target);
		float c = clamp01(d.courseLevel + (clamp01(p[PL_COURSE]) - 0.5f) * 1.6f);
		x.courseGain = c;
		x.made = model();
		tuneVoice(x);
		for (int k = 0; k < kStrings; k++)
			x.gNow[k] = x.gOpen[k];
		x.damped = false;
		x.hushed = false;
		x.thunk = 0.f;
		strike(x, vel);
		x.on = true;
		lastNote = x.target;
		pluckInto(x, vel);
	}
	/// Each instrument's range: a key above its top plays an octave down (the
	/// electric's 24th fret, the clavinet's F6, the sitar's and the oud's necks).
	int foldNote(int note) const {
		int top = kHighest[model()];
		while (note < 24)
			note += 12;
		while (note > top)
			note -= 12;
		return note;
	}
	void noteOn(int note, float vel) {
		if (note < 0 || note > 127)
			return;
		note = foldNote(note);
		setupShared();
		Voice* x = pick(note);
		vm.start(static_cast<int>(x - v), static_cast<int>(vel * 127.f + 0.5f), x->on);  // (parnote)
		if (x->on && x->note == note) {
			own.restrike(static_cast<int>(x - v));  // (lot 19)
			start(*x, note, vel, true);
			return;
		}
		if (x->on) {
			x->fade = static_cast<int>(0.002f * sr) + 1;
			x->nextNote = note;
			x->nextVel = vel;
			return;
		}
		own.start(static_cast<int>(x - v), false);
		start(*x, note, vel, false);
	}
	void noteOff(int note) {
		note = foldNote(note);
		for (Voice& x : v) {
			if (x.on && x.note == note)
				x.key = false;
			if (x.fade > 0 && x.nextNote == note)
				x.nextNote = -1;
		}
	}
	void allOff() {
		for (Voice& x : v) {
			x.key = false;
			x.nextNote = -1;
			if (x.on) {
				x.damped = false;  // damped below, at the next control
				x.hushed = true;   // (FIX2) this voice, not the next notes (Mallet.hpp allOff)
			}
		}
	}
	int gated() const {
		int n = 0;
		for (const Voice& x : v)
			n += x.on && x.key;
		return n;
	}
	int sounding() const {
		int n = 0;
		for (const Voice& x : v)
			n += x.on;
		return n;
	}

	float gWant[kVoices][kStrings] = {};
	/// Every 16 samples: the slides, the bends, the dampers.
	void control() {
		setupShared();
		const ModelDef& d = def();
		if (++heardWait >= 8) {  // (corr3) turned while strings ring: heard on them too, every 128 samples at most
			heardWait = 0;
			const float now[5] = {p[PL_TONE], p[PL_DAMP], p[PL_DECAY], p[PL_RELEASE], p[PL_JAWARI]};
			bool moved = false;
			for (int k = 0; k < 5; k++) {
				moved = moved || now[k] != heard[k];
				heard[k] = now[k];
			}
			rev += moved ? 1 : 0;
		}
		float bendRange = d.bend * around(p[PL_BEND], 1.f) * (p[PL_BEND] <= 0.001f ? 0.f : 1.f);
		for (int i = 0; i < kVoices; i++) {
			Voice& x = v[i];
			if (!x.on || x.fade > 0)
				continue;
			if (x.pitch != x.target) {
				x.pitch += (x.target - x.pitch) * x.glide;
				if (std::fabs(x.target - x.pitch) < 0.002f)
					x.pitch = x.target;
			}
			float pr = press ? press[x.note < 0 ? 0 : x.note] : pressAll;
			// (2026-12-25) The struck strings: held and pressed, the hammers roll (9 to 16 a
			// second: est.), the other hand a little softer, the string never stopped.
			const bool roll = rolls();
			if (roll) {
				if (x.key && pr > 0.12f && (p[PL_BEND] > 0.001f || !struckModel(model()))) {
					x.roll -= 16.f / sr;
					if (x.roll <= 0.f && x.excPos >= x.excLen) {
						pluckInto(x, clamp01((0.25f + 0.75f * pr) * (x.left ? 0.8f : 1.f)));
						x.left = !x.left;
						x.roll = (1.f + 0.06f * rng.next()) / (9.f + 7.f * pr);
						if (!struckModel(model()))
							x.roll /= around(p[PL_ORNAMENT], 0.7f);  // its speed
					}
				}
				else
					x.roll = 0.05f;
			}
			if (model() == M_GUZHENG) {
				// Pressed after the pluck: up into its note (from two semitones under at most, held 50 ms,
				// there at 0.3 s), then the yao, a slow vibrato that comes in.
				const float o = ornament(), t = x.swell;
				x.swell += 16.f / sr;
				const float up = t < 0.05f ? 1.f : (t < 0.3f ? 0.5f + 0.5f * std::cos(kPi * (t - 0.05f) * 4.f) : 0.f);
				const float in = clampf((t - 0.45f) * 1.6f, 0.f, 1.f);
				x.bend = pr * bendRange - 2.f * o * (0.4f + 0.6f * x.vel) * up + 0.3f * o * in * std::sin(kTwoPi * 5.1f * t);
			}
			else
				x.bend += ((roll && !struckModel(model()) ? 0.f : pr * bendRange) - x.bend) * 0.25f;
			float pitch = x.pitch + x.bend + bendSemis + (clamp01(p[PL_TUNE]) - 0.5f);
			if (vm.noteMask)
				pitch += ownSemis(x);  // (parnote)
			if (std::fabs(pitch - x.tuned) > (vm.noteMask ? 0.012f : 0.003f) || (x.rev != rev && x.made == model()))
				tuneVoice(x);
			bool damp = !x.key || x.hushed;
			if (damp && !x.damped) {
				x.damped = true;
				if (d.struck || model() == M_HARPSI)
					x.thunk = 0.02f * (0.4f + 0.6f * clamp01(x.quiet.env));
			}
			if (x.hushed) {
				gWant[i][0] = std::pow(10.f, -3.f / (0.15f * noteHz(x.pitch)));
				for (int k = 1; k < kStrings; k++)
					gWant[i][k] = gWant[i][0];
			}
			else {
				gWant[i][0] = damp ? x.gDamp[0] : x.gOpen[0];
				for (int k = 1; k < kStrings; k++)
					gWant[i][k] = damp ? x.gDamp[k] : x.gOpen[k];
			}
		}
	}

	void process(float& outL, float& outR) {
		if (--ctl <= 0) {
			ctl = 16;
			control();
		}
		const ModelDef& d = def();
		if (sr != glideSr) {
			glideSr = sr;
			glideE = std::exp(-1.f / (0.004f * sr));
		}
		const float glide = 1.f - glideE;
		// The pickups: where on the string (share of its length).
		int pu = static_cast<int>(p[PL_PICKUP] + 0.5f);
		static const float kAt[PU_COUNT] = {0.26f, 0.17f, 0.08f, 0.f, 0.f};
		float busL = 0.f, busR = 0.f, mech = 0.f;
		const int which = model(), ns = strings();
		const float hand = ornament();
		for (int i = 0; i < kVoices; i++) {
			Voice& x = v[i];
			if (!x.on)
				continue;
			float in = 0.f;
			if (x.excPos < x.excLen)
				in = x.exc[static_cast<size_t>(x.excPos++)];
			x.gNow[0] += (gWant[i][0] - x.gNow[0]) * glide;
			float y = x.s[0].step(in, x.gNow[0]);
			if (d.pickup) {
				int n = x.s[0].t.n;
				auto comb = [&](float share) {
					int at = static_cast<int>(share * static_cast<float>(n));
					return y - x.s[0].line.tap(at < 1 ? 1 : at);
				};
				if (pu == PU_BOTH)
					y = 0.5f * (comb(0.26f) + comb(0.08f));
				else if (pu == PU_OUT)
					y = 0.9f * (comb(0.26f) - comb(0.08f));
				else
					y = comb(kAt[pu < 0 ? 0 : (pu > 2 ? 2 : pu)]);
			}
			if (x.courseGain > 0.001f) {
				x.gNow[1] += (gWant[i][1] - x.gNow[1]) * glide;
				y += x.courseGain * x.s[1].step(in, x.gNow[1]);
				for (int k = 2; k < ns; k++) {
					x.gNow[k] += (gWant[i][k] - x.gNow[k]) * glide;
					y += x.courseGain * x.s[k].step(in, x.gNow[k]);
				}
			}
			if (hand > 0.f && which == M_KORA)
				y += rattled(x, y, hand);
			y *= x.gain;
			if (hand > 0.f && extraOf(which).knock > 0.f)
				y += struck(x);
			float mk = 0.f;
			if (x.thunk > 1e-6f) {
				x.thunkLp += 0.08f * (rng.next() - x.thunkLp);
				mk = x.thunkLp * x.thunk * 4.f;
				x.thunk *= 0.9985f;
			}
			if (x.fade > 0) {
				float f = static_cast<float>(x.fade) / (0.002f * sr + 1.f);
				y *= f;
				if (--x.fade == 0) {
					x.on = false;
					if (x.nextNote >= 0) {
						own.start(i, false);
						start(x, x.nextNote, x.nextVel, false);
					}
					continue;
				}
			}
			const float rings = y;  // a level by note at 0 does not end the string
			if (vm.ampOn)
				y *= vm.amp(i);  // (parnote)
			if (own.on) {  // (lot 19) the noise of the finger too
				const float g = own.next(i);
				y *= g;
				mk *= g;
			}
			busL += y * x.panL;
			busR += y * x.panR;
			mech += mk;
			if (x.quiet.step(rings, 2e-5f, static_cast<int>(0.1f * sr)) && x.excPos >= x.excLen) {
				x.on = false;
				x.note = -1;
			}
		}
		// The sympathetic strings (the taraf), from what the strings play.
		float sy = 0.f;
		float sa = clamp01(d.sympa + (clamp01(p[PL_SYMPA]) - 0.5f) * 2.f * (p[PL_SYMPA] > 0.5f ? 1.f - d.sympa : d.sympa));
		if (sa > 0.001f || symp.env > 1e-6f)
			sy = symp.step(0.5f * (busL + busR) * sa * 0.06f);
		float l = busL + 0.7f * sy, r = busR + 0.7f * sy;
		if (d.pickup) {
			l = coil[0].step(l);
			r = coil[1].step(r);
		}
		else {
			l = body[0].step(l);
			r = body[1].step(r);
		}
		l += mech;
		r += mech;
		float g = 6.8f * clampf(p[PL_LEVEL], 0.f, 2.f);
		outL = outputStage(l * g);
		outR = outputStage(r * g);
	}
};

}  // namespace pluck
}  // namespace cordes
}  // namespace canopee
