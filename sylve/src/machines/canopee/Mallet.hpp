#pragma once
// CANOPÉE — MALLET, its tuned bars, bells and pans (2026-11-18, lot SONS4,
// cordes): marimba, vibraphone, xylophone, glockenspiel, celesta, music box,
// toy piano, tubular bells, church bell, gamelan, steel pan. Pure C++17, no
// Rack header, nothing allocated after construction. Its host is in
// CordesHosts.hpp.
//
// Modal synthesis [JOS, "Modal Representation"], as Plonk's objects
// (racine/plonk/Modes.hpp, whose tables it reads): each note is a few
// partials, each a damped resonator (a complex rotation), struck at once.
//   - THE PARTIALS of each instrument: the marimba's and the vibraphone's
//     tuned bars at 1 : 4 : 10 (plonk MARIMBA), the xylophone's at 1 : 3 : 6
//     (its first overtone tuned to the twelfth), the glockenspiel's and the
//     celesta's free bars (plonk BEAM: 1 : 2.76 : 5.40 : 8.93), the music
//     box's and the toy piano's tines and rods clamped at one end
//     (1 : 6.27 : 17.55 : 34.39), the tubes (the free bar's upper modes, whose
//     4th, 5th and 6th stand near 2 : 3 : 4: the strike note an octave under
//     the 4th), the church bell's hum, prime, tierce, quint and nominal
//     (0.5 : 1 : 1.2 : 1.5 : 2 ...), a saron's bar and its twin a few hertz
//     off (the ombak, the beating of the gamelan's pairs), the steel pan's
//     notes tuned with their octave and twelfth [Rossing, "Science of
//     Percussion Instruments"; Fletcher & Rossing ch. 19-21]. SPREAD pulls
//     the upper partials off their tuning (an old bar, a cheap toy).
//   - WHERE AND WITH WHAT it is struck: the shape of each mode at POSITION
//     (Plonk's tables for the bars), the mallet's contact (HARDNESS and the
//     velocity: a yarn mallet of 3 ms is a lowpass, a brass one of 0.3 ms
//     reaches the top partials), its click (NOISE).
//   - THE MATERIAL: wood loses its high partials fast, metal keeps them
//     (BRIGHT: how much faster a partial dies the higher it is), DECAY.
//   - THE RESONATOR under the bar (TUBE): the fundamental louder and longer,
//     and on the vibraphone its discs turning (the motor's tremolo: TREM
//     RATE, free or on the clock, TREM DEPTH, the pressure deepens it).
//   - THE DAMPERS of the vibraphone and the celesta (RELEASE, PEDAL); the
//     others ring on whatever the key does.
//
// (2026-12-04, lot 0312, souffles) MBIRA after the eleven (a patch of
// before keeps its instrument): the lamellae of the Shona mbira, steel tines
// pressed on a bridge and plucked by the thumbs; a tine is a bar clamped at
// one end, its overhang behind the bridge pulling its upper modes down a
// little from the cantilever's 1 : 6.27 : 17.55 (measured on kalimba tines:
// the second partial between 5 and 7 times the first, D. Chapman, "The tones
// of the kalimba", JASA 132, 2012); TUBE is the deze, the gourd resonator it
// is played in (its air near 200 Hz), the pressure the hand on the gourd's
// mouth (the motor's dip, slower). BUZZ: the machachara, bottle caps or
// shells loose on the soundboard and the gourd: a one-sided contact, the caps
// lift when the board swings past their weight and clatter back (a noise
// gated by what the board does, coloured by their tin), the buzz without
// which an mbira is not one.
//
// tests/test_sons4_cordes.cpp: in tune, the partials where they are said to
// be, the tremolo on the clock, the levels, the processor.
#include "CordesDsp.hpp"
#include "AddedEnv.hpp"  // (lot 19)
#include "../racine/plonk/Modes.hpp"

namespace canopee {
namespace cordes {
namespace mallet {

enum Param {
	MP_MODEL,      // the instrument
	MP_HARDNESS,   // the mallet
	MP_POSITION,   // where it strikes
	MP_DECAY,      // how long it rings
	MP_BRIGHT,     // how long its high partials ring
	MP_TUBE,       // the resonator
	MP_SPREAD,     // the upper partials off their tuning
	MP_RELEASE,    // the dampers (vibraphone, celesta)
	MP_PEDAL,      // OFF | ON | PRESS: the dampers held off
	MP_TREMRATE,   // the motor's speed
	MP_TREMDEPTH,  // its depth
	MP_TREMSYNC,   // FREE | 1/4 | 1/8 | 1/8T | 1/16
	MP_NOISE,      // the mallet's click
	MP_VELOCITY,   // velocity sensitivity
	MP_WIDTH,      // the bars spread in stereo
	MP_TUNE,       // +-50 cents
	MP_LEVEL,      // volume
	MP_BUZZ,       // (lot 0312) the mbira's caps (after the others: a patch of before reads the same)
	MP_COUNT
};
enum Model { M_MARIMBA, M_VIBES, M_XYLO, M_GLOCK, M_CELESTA, M_MUSICBOX, M_TOYPIANO, M_TUBULAR, M_BELL, M_GAMELAN, M_PAN, M_MBIRA, M_LOG, M_COUNT };  // (2026-12-25) LOG after them
constexpr const char* kModelSteps = "MARIMBA|VIBES|XYLO|GLOCK|CELESTA|MUSICBOX|TOY PNO|TUBULAR|BELL|GAMELAN|PAN|MBIRA|LOG";
constexpr const char* kSyncSteps = "FREE|1/4|1/8|1/8T|1/16";
enum Source { SRC_MARIMBA, SRC_BEAM, SRC_OWN };

constexpr int kModes = 9;
constexpr int kVoices = 16;

struct ModelDef {
	int source;              // the partials: Plonk's marimba bar, its free bar, or `ratio` below
	float ratio[kModes];     // SRC_OWN: the partials (0 = none)
	float amp[kModes];       // SRC_OWN: their weights (the bars: Plonk's shapes)
	float pitchMode;         // the partial that is the note (1 = the first; the tubes: half of the 4th)
	float t60Lo, t60Hi;      // T60 (s) of the note's partial at C3 and at C7
	float alpha;             // a partial n times higher dies n^alpha faster (wood > metal)
	float contactMs;         // the mallet at the middle of HARDNESS
	float pos;               // where it strikes at the middle of POSITION (0 end .. 1 middle)
	float tube;              // the resonator at the middle of TUBE
	bool dampers;            // vibraphone, celesta
	float twinHz;            // the gamelan's beating twin (Hz, 0 = none)
	float gain;              // the level (calibrated)
	float peaks[2][3];       // a box (Hz, Q, dB; 0 = none)
	int lowest, highest;     // its range (notes folded into it by octaves)
};
constexpr ModelDef kModels[M_COUNT] = {
	// MARIMBA: rosewood, yarn mallets, the tubes.
	{SRC_MARIMBA, {}, {}, 1.f, 2.2f, 0.45f, 1.25f, 2.2f, 0.12f, 0.6f, false, 0.f, 0.79f, {{0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}}, 33, 96},
	// VIBES: aluminium, the same tuning, a long ring, the motor, the pedal.
	{SRC_MARIMBA, {}, {}, 1.f, 9.f, 3.f, 0.55f, 1.6f, 0.15f, 0.6f, true, 0.f, 0.82f, {{0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}}, 53, 89},
	// XYLO: hard wood, hard mallets, short, its twelfth.
	{SRC_OWN, {1.f, 3.f, 6.f, 9.8f, 14.6f, 0.f, 0.f, 0.f, 0.f}, {1.f, 0.55f, 0.3f, 0.18f, 0.1f, 0.f, 0.f, 0.f, 0.f}, 1.f, 0.9f, 0.25f, 1.3f,
	 0.8f, 0.f, 0.35f, false, 0.f, 1.72f, {{0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}}, 53, 108},
	// GLOCK: steel bars, brass mallets.
	{SRC_BEAM, {}, {}, 1.f, 4.5f, 2.f, 0.5f, 0.4f, 0.1f, 0.f, false, 0.f, 1.27f, {{0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}}, 67, 108},
	// CELESTA: steel plates over wooden boxes, felt hammers, a pedal.
	{SRC_BEAM, {}, {}, 1.f, 2.4f, 1.0f, 0.75f, 1.8f, 0.1f, 0.5f, true, 0.f, 0.63f, {{420.f, 1.f, 3.f}, {1500.f, 1.2f, 2.f}}, 60, 108},
	// MUSICBOX: tines plucked by pins.
	{SRC_OWN, {1.f, 6.27f, 17.55f, 34.39f, 0.f, 0.f, 0.f, 0.f, 0.f}, {1.f, 0.5f, 0.25f, 0.12f, 0.f, 0.f, 0.f, 0.f, 0.f}, 1.f, 2.0f, 0.9f, 0.7f,
	 0.25f, 0.f, 0.f, false, 0.f, 1.74f, {{900.f, 1.f, 4.f}, {2400.f, 1.5f, 3.f}}, 60, 108},
	// TOY PNO: rods struck by little hammers, a tinny box.
	{SRC_OWN, {1.f, 6.4f, 17.2f, 2.1f, 0.f, 0.f, 0.f, 0.f, 0.f}, {1.f, 0.45f, 0.2f, 0.15f, 0.f, 0.f, 0.f, 0.f, 0.f}, 1.f, 1.1f, 0.4f, 0.9f,
	 0.4f, 0.f, 0.f, false, 0.f, 2.24f, {{1300.f, 2.f, 6.f}, {3100.f, 2.f, 4.f}}, 53, 96},
	// TUBULAR: brass tubes, a rawhide hammer: the strike note is half the 4th mode.
	{SRC_OWN, {1.f, 2.76f, 5.40f, 8.93f, 13.34f, 18.64f, 24.8f, 0.f, 0.f}, {0.15f, 0.35f, 0.6f, 1.f, 0.8f, 0.6f, 0.3f, 0.f, 0.f}, 4.465f, 4.5f,
	 4.f, 0.5f, 0.9f, 0.f, 0.f, false, 0.f, 1.76f, {{0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}}, 48, 84},
	// BELL: a church bell, hum to nominal and above.
	{SRC_OWN, {0.5f, 1.f, 1.2f, 1.5f, 2.f, 2.5f, 2.67f, 3.f, 4.f}, {0.7f, 0.6f, 0.65f, 0.3f, 1.f, 0.35f, 0.3f, 0.25f, 0.2f}, 1.f, 4.f, 4.f, 0.6f,
	 1.2f, 0.f, 0.f, false, 0.f, 1.40f, {{0.f, 1.f, 0.f}, {0.f, 1.f, 0.f}}, 36, 84},
	// GAMELAN: a saron's bronze bar on its trough, and its twin, a few hertz off.
	{SRC_OWN, {1.f, 2.71f, 4.95f, 7.8f, 0.f, 0.f, 0.f, 0.f, 0.f}, {1.f, 0.45f, 0.25f, 0.12f, 0.f, 0.f, 0.f, 0.f, 0.f}, 1.f, 3.5f, 1.5f, 0.6f,
	 1.0f, 0.f, 0.3f, false, 5.5f, 0.94f, {{260.f, 1.2f, 3.f}, {0.f, 1.f, 0.f}}, 48, 96},
	// PAN: a steel pan's note, its octave and twelfth tuned in, a short ring.
	{SRC_OWN, {1.f, 2.003f, 3.01f, 4.02f, 0.f, 0.f, 0.f, 0.f, 0.f}, {1.f, 0.75f, 0.35f, 0.2f, 0.f, 0.f, 0.f, 0.f, 0.f}, 1.f, 1.8f, 0.7f, 0.9f,
	 0.9f, 0.f, 0.f, false, 0.f, 2.00f, {{700.f, 1.f, 2.f}, {0.f, 1.f, 0.f}}, 52, 96},
	// (lot 0312) MBIRA: steel tines on a bridge, plucked by the thumb, in its gourd.
	{SRC_OWN, {1.f, 5.9f, 16.4f, 31.f, 0.f, 0.f, 0.f, 0.f, 0.f}, {1.f, 0.35f, 0.15f, 0.06f, 0.f, 0.f, 0.f, 0.f, 0.f}, 1.f, 3.2f, 1.1f, 0.85f,
	 0.5f, 0.f, 0.5f, false, 0.f, 0.75f, {{200.f, 2.5f, 5.f}, {1100.f, 1.5f, 2.f}}, 43, 91},
	// (2026-12-25) LOG: the log (slit) drum, a wooden tongue over a hollow; its air sings with the
	// tongue [slit drums: tongue and Helmholtz modes, two mechanical and one of air], the rest is
	// knock (ratios est.). Struck, it falls into its note (control()): the log drum of amapiano,
	// BUZZ its overdrive.
	{SRC_OWN, {1.f, 2.04f, 3.9f, 6.27f, 0.f, 0.f, 0.f, 0.f, 0.f}, {1.f, 0.22f, 0.16f, 0.1f, 0.f, 0.f, 0.f, 0.f, 0.f}, 1.f, 1.3f, 0.35f, 1.6f,
	 1.4f, 0.f, 0.5f, false, 0.f, 1.f, {{150.f, 1.2f, 4.f}, {700.f, 1.5f, 2.f}}, 28, 84},
};

/// Plonk's tables (the bars' partials and their shapes), built once.
inline const plonk::ModeTables& modeTables() {
	static const plonk::ModeTables t;
	return t;
}

/// The spectrum of a mallet's contact (a half sine of `tau` seconds) at `f`:
/// a lowpass whose first zero is at 1.5 / tau.
inline float contactGain(float f, float tau) {
	float x = 2.f * f * tau;
	if (std::fabs(1.f - x * x) < 1e-3f)
		return kPi / 4.f;
	return std::fabs(std::cos(kPi * f * tau) / (1.f - x * x));
}

inline float around(float p, float octaves) { return std::exp2((clamp01(p) - 0.5f) * 2.f * octaves); }

struct Voice {
	int note = -1;
	bool on = false, key = false;
	int count = 0;
	float re[kModes + 1] = {}, im[kModes + 1] = {};
	float c[kModes + 1] = {}, s[kModes + 1] = {};      // the rotation (decay included)
	float cOpen[kModes + 1] = {}, sOpen[kModes + 1] = {};
	float rOpen[kModes + 1] = {}, rDamp[kModes + 1] = {}, w[kModes + 1] = {};
	float trem[kModes + 1] = {};                          // how much of the motor each partial gets
	float panL = 0.7f, panR = 0.7f, gain = 1.f;
	float click = 0.f, clickLp = 0.f, clickBp = 0.f;
	bool damped = false;
	bool hushed = false;  // (FIX2) ALL OFF caught it ringing: the fast damp, this voice only
	float tunedBend = 0.f;
	int made = -1, rev = 0;  // (corr3) its instrument, the settings it was built with
	Quiet quiet;
	uint32_t age = 0;
	float drop = 0.f;  // (2026-12-25) LOG: semitones above its note, falling
};

struct Engine {
	float p[MP_COUNT] = {};
	float sr = 48000.f;
	float pressure = 0.f;
	float bendSemis = 0.f;
	Voice v[kVoices];
	ownpoly::VoiceMod vm;  // (parnote) each string its pitch, its loudness
	ownpoly::AddedEnv<kVoices> own;  // (lot 19) Attack and Sustain
	float ownSemis(const Voice& x) const { return (vm.noteMask ? vm.semis(static_cast<int>(&x - v)) : 0.f) + x.drop; }
	uint32_t clock = 0;
	Rng rng;
	Body box[2], previousBox[2];
	float bodyMix = 1.f;
	int lastModel = -1;
	int ctl = 0;
	float heard[3] = {};  // (corr3) Decay, Bright, Release, as the bars have them
	int heardWait = 0, rev = 0;
	int8_t at[128];  // (corr3) the bar each key holds, -1 = none (two keys an octave apart may share one)
	// The motor: its phase, the clock's tempo when it is on the clock.
	float tremPhase = 0.f;
	double samplesPerTick = 0.0;  // measured between Core's ticks (24 a beat)
	int64_t lastTick = -1;
	long sinceTick = 0;
	bool running = false;
	// (lot 0312) MBIRA: the caps' rattle (its follower, its tin's two colours).
	float capEnv = 0.f, capPrev = 0.f;
	Peak capTin[2];
	float capLo = 0.f;

	Engine() {
		(void) modeTables();
		p[MP_MODEL] = 0.f;
		for (int i = 1; i < MP_COUNT; i++)
			p[i] = 0.5f;
		p[MP_PEDAL] = 0.f;
		p[MP_TREMDEPTH] = 0.f;
		p[MP_TREMSYNC] = 0.f;
		p[MP_VELOCITY] = 0.7f;
		p[MP_LEVEL] = 1.f;
		setSampleRate(48000.f);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		lastModel = -1;
		bodyMix = 1.f;
		std::memset(at, -1, sizeof(at));
		for (Voice& x : v) {
			x.on = false;
			x.note = -1;
		}
		box[0].clear();
		box[1].clear();
	}
	int model() const {
		int m = static_cast<int>(p[MP_MODEL] + 0.5f);
		return m < 0 ? 0 : (m >= M_COUNT ? M_COUNT - 1 : m);
	}
	const ModelDef& def() const { return kModels[model()]; }
	float pedal() const {
		int k = static_cast<int>(p[MP_PEDAL] + 0.5f);
		return k == 1 ? 1.f : (k == 2 ? pressure : 0.f);
	}
	/// Core's clock (Host::tick): the tempo measured from it.
	void tick(int64_t t) {
		if (lastTick >= 0 && t > lastTick && sinceTick > 0) {
			double per = static_cast<double>(sinceTick) / static_cast<double>(t - lastTick);
			samplesPerTick = samplesPerTick <= 0.0 ? per : samplesPerTick + 0.2 * (per - samplesPerTick);
		}
		if (t % 24 == 0 && syncDiv() > 0.f)
			tremPhase = 0.f;  // on the beat: the motor's disc is open
		lastTick = t;
		sinceTick = 0;
	}
	/// Beats a turn of the motor on the clock (0 = free).
	float syncDiv() const {
		static const float kBeats[5] = {0.f, 1.f, 0.5f, 1.f / 3.f, 0.25f};
		int k = static_cast<int>(p[MP_TREMSYNC] + 0.5f);
		return kBeats[k < 0 ? 0 : (k > 4 ? 4 : k)];
	}

	void setupShared() {
		int m = model();
		if (m == lastModel)
			return;
		// Keep the ringing bars, but never feed their motion into another
		// instrument's rattle. Crossfade the body over four milliseconds.
		bodyMix = 1.f;
		if (lastModel >= 0)
			for (Voice& x : v)
				if (x.on) {
					bodyMix = 0.f;
					x.made = -1;  // still ringing on the old bus even if we switch back
				}
		lastModel = m;
		capEnv = capPrev = capLo = 0.f;
		for (Peak& tin : capTin) tin.clear();
		const ModelDef& d = def();
		for (int k = 0; k < 2; k++) {
			previousBox[k] = box[k];
			box[k].clear();
			box[k].count = 0;
			for (int i = 0; i < 2; i++)
				if (d.peaks[i][0] > 0.f)
					box[k].p[box[k].count++].set(d.peaks[i][0] * (k ? 1.05f : 1.f), d.peaks[i][1], d.peaks[i][2], sr);
		}
		capTin[0].set(3200.f, 2.f, 12.f, sr);
		capTin[1].set(6500.f, 2.f, 9.f, sr);
	}
	static int fold(int note, const ModelDef& d) {
		while (note < d.lowest)
			note += 12;
		while (note > d.highest)
			note -= 12;
		return note;
	}
	/// The partials of a note: their frequencies, weights, decays.
	void build(Voice& x, float vel, bool strike) {
		const ModelDef& d = def();
		const plonk::ModeTables& mt = modeTables();
		float note = static_cast<float>(x.note) + (clamp01(p[MP_TUNE]) - 0.5f) + bendSemis;
		const float own = ownSemis(x);  // (parnote)
		if (vm.noteMask || x.drop != 0.f)
			note += own;
		float f0 = noteHz(note) / d.pitchMode;
		float hard = clamp01(p[MP_HARDNESS]);
		float vs = clamp01(p[MP_VELOCITY]);
		float vv = (1.f - vs) * 0.7f + vs * vel;
		// (lot 26) The force heard in the colour: the contact below is held to 0.35 of a period, so from
		// A3 up a soft and a hard strike had one and the same spectrum. The upper partials lean with
		// the hand, by VELOCITY; nothing moves at 100.
		const float lean = 1.6f * vs * (vel - 100.f / 127.f);
		float tau = d.contactMs * 0.001f * around(1.f - hard, 1.3f) * (1.45f - 0.8f * vv);
		// A high bar is stiffer under the mallet: the contact never so long that
		// the note's own partial falls past the mallet's first zero.
		float fNote = noteHz(note);
		// (lot 26) A strike over 100 leaves the bar sooner (down to a quarter of a period at 127): its
		// bar partials ring, which a marimba struck hard lets out.
		const float most = 0.35f - 0.11f * std::fmin(1.f, vs / 0.7f) * clamp01((vel - 100.f / 127.f) / (27.f / 127.f));
		if (tau > most / fNote)
			tau = most / fNote;
		float spread = (clamp01(p[MP_SPREAD]) - 0.5f) * 2.f;
		int posIdx = static_cast<int>(clampf(d.pos * around(p[MP_POSITION], 1.5f), 0.f, 1.f) * (plonk::kPositions - 1));
		float t60 = std::exp(lerpf(std::log(d.t60Lo), std::log(d.t60Hi), clampf((note - 48.f) / 48.f, -0.5f, 1.5f)));
		t60 *= around(p[MP_DECAY], 1.5f);
		// A short note heard as loud as a long one (its energy goes as a^2 T60): partly.
		float level = strike ? std::pow(clampf(1.5f / t60, 0.2f, 8.f), 0.3f) : 0.f;  // (corr3) the strike alone reads it
		float alpha = d.alpha * around(1.f - clamp01(p[MP_BRIGHT]), 0.8f);
		float tube = clamp01(d.tube + (clamp01(p[MP_TUBE]) - 0.5f) * 1.2f);
		float rel = clamp01(p[MP_RELEASE]);
		float tRel = 0.05f + 0.9f * rel * rel;
		int n = 0;
		for (int k = 0; k < kModes; k++) {
			float ratio, a;
			if (d.source == SRC_OWN) {
				ratio = d.ratio[k];
				a = d.amp[k];
				if (k > 0 && model() == M_LOG)  // POSITION: the tongue's tip is round, its root knocks
					a *= around(1.f - p[MP_POSITION], 1.5f);
				if (ratio <= 0.f)
					break;
			}
			else {
				int t = d.source == SRC_MARIMBA ? plonk::MARIMBA : plonk::BEAM;
				if (k >= mt.count[t] || k >= 6)
					break;
				ratio = mt.ratio[t][k];
				a = mt.shape[t][posIdx][k] / (1.f + 0.3f * static_cast<float>(k));
			}
			if (k > 0 && spread != 0.f)
				ratio *= 1.f + spread * 0.035f * std::sqrt(static_cast<float>(k)) * (k % 2 ? 1.f : -0.7f);
			float f = f0 * ratio;
			if (f > 0.45f * sr || f < 15.f)
				continue;
			if (strike) {
				a *= contactGain(f, tau);
				const float up = ratio / d.pitchMode;
				if (up > 1.01f)  // (lot 26) and no two strikes fall on the very same place
					a *= std::pow(up, lean) * (1.f + 0.16f * rng.next());
			}
			// Higher partials die faster than the note's own, lower ones (a bell's hum) last longer.
			float tk = t60 / std::pow(ratio / d.pitchMode, alpha);
			if (tk > 1.6f * t60)
				tk = 1.6f * t60;
			bool fund = k == 0 || (d.pitchMode > 1.5f && k == 3);
			if (fund && tube > 0.f) {
				a *= 1.f + 1.5f * tube;
				tk *= 1.f + 0.6f * tube;
			}
			x.w[n] = kTwoPi * f / sr;
			x.rOpen[n] = std::pow(10.f, -3.f / (tk * sr));
			x.rDamp[n] = std::pow(10.f, -3.f / ((tRel < tk ? tRel : tk) * sr));
			x.trem[n] = fund ? 1.f : 0.25f;
			if (strike) {
				// An impulse into the resonator: it starts at zero and swings.
				x.re[n] += a * level * std::pow(vv, 1.3f);
			}
			n++;
			if (d.twinHz > 0.f && k == 0 && n < kModes + 1) {
				// The gamelan's twin a few hertz above.
				float ft = f + d.twinHz;
				x.w[n] = kTwoPi * ft / sr;
				x.rOpen[n] = x.rOpen[n - 1];
				x.rDamp[n] = x.rDamp[n - 1];
				x.trem[n] = 1.f;
				if (strike)
					x.re[n] += 0.8f * a * level * std::pow(vv, 1.3f);
				n++;
			}
		}
		for (int k = n; k < x.count; k++)
			x.re[k] = x.im[k] = 0.f;
		x.count = n;
		for (int k = 0; k < n; k++) {
			x.cOpen[k] = x.rOpen[k] * std::cos(x.w[k]);
			x.sOpen[k] = x.rOpen[k] * std::sin(x.w[k]);
			if (!x.damped) {
				x.c[k] = x.cOpen[k];
				x.s[k] = x.sOpen[k];
			}
		}
		x.tunedBend = bendSemis + own;
		x.rev = rev;
		if (strike) {
			x.made = model();
			float noise = clamp01(p[MP_NOISE]);
			x.click = 0.04f * noise * hard * vv;
		}
	}
	float noteGain(int note) const { return std::exp2(-0.1f * static_cast<float>(note - 72) / 12.f) * def().gain; }
	Voice* pick(int note) {
		for (Voice& x : v)
			if (x.on && x.made == model() && x.note == note)
				return &x;
		for (Voice& x : v)
			if (!x.on)
				return &x;
		Voice* best = &v[0];
		float least = 1e9f;
		for (Voice& x : v)
			if (x.quiet.env < least) {
				least = x.quiet.env;
				best = &x;
			}
		return best;
	}
	void noteOn(int note, float vel) {
		if (note < 0 || note > 127)
			return;
		setupShared();
		const ModelDef& d = def();
		const int key = note;
		note = fold(note, d);
		at[key] = static_cast<int8_t>(note);
		Voice* x = pick(note);
		bool again = x->on && x->made == model() && x->note == note;
		vm.start(static_cast<int>(x - v), static_cast<int>(vel * 127.f + 0.5f), again);  // (parnote) a stolen bar starts from rest
		if (again)  // (lot 19)
			own.restrike(static_cast<int>(x - v));
		else
			own.start(static_cast<int>(x - v), false);
		if (!again) {
			// A new bar (or the quietest stolen: its partials start from rest).
			for (int k = 0; k < kModes + 1; k++)
				x->re[k] = x->im[k] = 0.f;
			x->count = 0;
			float w = clamp01(p[MP_WIDTH]);
			float pan = clampf(static_cast<float>(note - 72) / 30.f, -1.f, 1.f) * w * 0.8f;
			x->panL = std::cos((pan + 1.f) * kPi * 0.25f);
			x->panR = std::sin((pan + 1.f) * kPi * 0.25f);
		}
		x->note = note;
		x->gain = noteGain(note);
		x->key = true;
		x->damped = false;
		x->hushed = false;
		x->age = ++clock;
		x->quiet.reset();
		x->on = true;
		// The harder the stick, the higher it starts (up to 7 semitones: est.).
		x->drop = model() == M_LOG ? 7.f * clamp01(p[MP_HARDNESS]) * (0.4f + 0.6f * vel) : 0.f;
		build(*x, vel, true);
	}
	void noteOff(int note) {
		if (note < 0 || note > 127 || at[note] < 0)
			return;
		const int key = note;
		note = at[key];  // the bar it struck, MODEL turned since or not
		at[key] = -1;
		for (int8_t other : at)
			if (other == note)
				return;  // (corr3) another key holds it
		for (Voice& x : v)
			if (x.on && x.note == note)
				x.key = false;
	}
	// (FIX2) The fast damp of ALL OFF is the ringing voices' own: it was one flag
	// for the engine, still up while the old bars rang (a vibraphone: 0.25 s),
	// so the next sound's notes were damped too (Vibraphone after a 9-note
	// chord -49 dB instead of -25 dB).
	void allOff() {
		std::memset(at, -1, sizeof(at));
		for (Voice& x : v) {
			x.key = false;
			if (x.on) {
				x.hushed = true;
				x.damped = false;  // damped below, at the next control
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
	void control() {
		setupShared();
		const ModelDef& d = def();
		float ped = pedal();
		if (++heardWait >= 4) {  // (corr3) turned while bars ring: heard on them too, every 128 samples at most
			heardWait = 0;
			const float now[3] = {p[MP_DECAY], p[MP_BRIGHT], p[MP_RELEASE]};
			bool moved = false;
			for (int k = 0; k < 3; k++) {
				moved = moved || now[k] != heard[k];
				heard[k] = now[k];
			}
			rev += moved ? 1 : 0;
		}
		for (Voice& x : v) {
			if (!x.on)
				continue;
			if (x.drop != 0.f) {
				x.drop *= std::exp(-32.f / (0.022f * sr));
				if (x.drop < 0.01f)
					x.drop = 0.f;
			}
			const bool turned = x.rev != rev && x.made == model();
			if (turned)
				x.damped = false;  // a bar let go: damped again below, with the new Release
			if (turned || std::fabs(x.tunedBend - (bendSemis + ownSemis(x))) > 0.003f)
				build(x, 0.f, false);
			// A partial rung off is set to zero (no denormal while the others ring).
			for (int k = 0; k < x.count; k++)
				if (std::fabs(x.re[k]) + std::fabs(x.im[k]) < 1e-12f)
					x.re[k] = x.im[k] = 0.f;
			bool damp = x.hushed || (d.dampers && !x.key && ped < 0.5f);
			if (damp != x.damped) {
				x.damped = damp;
				for (int k = 0; k < x.count; k++) {
					float r = damp ? (x.hushed ? std::pow(10.f, -3.f / (0.12f * sr)) : x.rDamp[k]) : x.rOpen[k];
					x.c[k] = r * std::cos(x.w[k]);
					x.s[k] = r * std::sin(x.w[k]);
				}
			}
		}
	}
	/// (lot 0312) The machachara: the board's swing (the sum of the tines)
	/// lifts the caps past their weight (BUZZ lowers it); lifted, they rattle:
	/// a noise as loud as the swing past the weight, through their tin.
	void caps(float& busL, float& busR) {
		float buzz = clamp01(p[MP_BUZZ]);
		if (buzz <= 0.f) {
			capEnv = 0.f;
			return;
		}
		float board = 0.5f * (busL + busR);
		float vel = board - capPrev;  // the board's speed: the caps leave it when it falls faster than gravity
		capPrev = board;
		float weight = 0.004f * (1.f - 0.85f * buzz);
		float over = std::fabs(vel) * 40.f - weight * 40.f;
		over = over > 0.f ? over : 0.f;
		capEnv += (over > capEnv ? 0.3f : 0.0015f) * (over - capEnv);  // they fall back in ~15 ms
		float n = rng.next();
		capLo += 0.4f * (n - capLo);
		float x = (n - capLo) * capEnv;
		float y = capTin[0].step(x) + 0.6f * capTin[1].step(x);
		float g = 0.5f * buzz;
		busL += g * y;
		busR += g * y;
	}
	void process(float& outL, float& outR) {
		if (--ctl <= 0 || lastModel != model()) {
			ctl = 32;
			control();
		}
		sinceTick++;
		// The motor: free (0.8 .. 9 Hz) or a turn per division of the clock.
		float depth = clamp01(clamp01(p[MP_TREMDEPTH]) + 0.6f * pressure);
		float tr = 0.f;
		if (depth > 0.001f) {
			float div = syncDiv();
			float hz = 0.8f * std::exp2(clamp01(p[MP_TREMRATE]) * 3.5f);
			if (div > 0.f && samplesPerTick > 1.0)
				hz = static_cast<float>(sr / (samplesPerTick * 24.0 * static_cast<double>(div)));
			tremPhase += hz / sr;
			if (tremPhase >= 1.f)
				tremPhase -= 1.f;
			// The disc opens and closes the tube: a smooth, deep dip.
			float o = 0.5f + 0.5f * std::cos(kTwoPi * tremPhase);
			tr = depth * (1.f - o);
		}
		float busL = 0.f, busR = 0.f, oldL = 0.f, oldR = 0.f;
		for (Voice& x : v) {
			if (!x.on)
				continue;
			float y = 0.f;
			for (int k = 0; k < x.count; k++) {
				float re = x.c[k] * x.re[k] - x.s[k] * x.im[k];
				float im = x.s[k] * x.re[k] + x.c[k] * x.im[k];
				x.re[k] = re;
				x.im[k] = im;
				y += im * (1.f - tr * x.trem[k]);
			}
			if (x.click > 1e-6f) {
				float n = rng.next();
				x.clickLp += 0.5f * (n - x.clickLp);
				x.clickBp += 0.1f * (x.clickLp - x.clickBp);
				y += (x.clickLp - x.clickBp) * x.click;
				x.click *= 0.985f;
			}
			y *= x.gain;
			const float rings = y;  // a level by note at 0 does not end the bar
			if (vm.ampOn)
				y *= vm.amp(static_cast<int>(&x - v));  // (parnote)
			if (own.on)
				y *= own.next(static_cast<int>(&x - v));  // (lot 19)
			if (x.made == lastModel) {
				busL += y * x.panL;
				busR += y * x.panR;
			}
			else {
				oldL += y * x.panL;
				oldR += y * x.panR;
			}
			if (x.quiet.step(rings, 1e-5f, static_cast<int>(0.05f * sr)))
				x.on = false;
		}
		if (model() == M_MBIRA)
			caps(busL, busR);
		float l = box[0].step(busL + bodyMix * oldL), r = box[1].step(busR + bodyMix * oldR);
		if (bodyMix < 1.f) {
			l += (1.f - bodyMix) * previousBox[0].step(oldL);
			r += (1.f - bodyMix) * previousBox[1].step(oldR);
			bodyMix = std::min(1.f, bodyMix + 250.f / sr);
		}
		if (model() == M_LOG && p[MP_BUZZ] > 0.f) {  // (2026-12-25) the overdrive
			const float d = 1.f + 14.f * clamp01(p[MP_BUZZ]) * clamp01(p[MP_BUZZ]), k = 1.5f * std::pow(d, -0.2f);
			l = k * std::tanh(l * d / 1.2f);
			r = k * std::tanh(r * d / 1.2f);
		}
		float g = 2.13f * clampf(p[MP_LEVEL], 0.f, 2.f);
		outL = outputStage(l * g);
		outR = outputStage(r * g);
	}
};

}  // namespace mallet
}  // namespace cordes
}  // namespace canopee
