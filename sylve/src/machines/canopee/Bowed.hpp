#pragma once
// (2026-11-17, lot SONS3 acoustique) BOWED — the bowed strings of CANOPEE,
// played by a physical model (no sample, no oscillator). Pure C++17.
//
// THE STRING. A digital waveguide (J. O. Smith; the bowed string of
// McIntyre, Schumacher and Woodhouse, as STK's Bowed has it): two delay
// lines, from the bow to the bridge and back, from the bow to the nut (the
// finger) and back, their lengths in the ratio of POSITION (from 4 % of the
// string, sul ponticello, to 30 %, sul tasto). The bridge end reflects through
// a lowpass (BRIGHT) and a loss that sets how long the string rings; the nut
// end reflects whole. At the bow the two waves meet the bow hair: the
// friction of the hair (a stick-slip curve, steeper the lighter the bow:
// FORCE) takes the string along while it sticks and lets it go when the
// difference of speeds is too great: the Helmholtz motion, a saw at the bridge,
// arises by itself; too little force for the speed gives the whistle of a
// light bow (the surface sound), too much the crunch. SPEED is the speed of
// the bow (the loudness, with the force), ROSIN the grain of the hair. The
// loop is tuned to the note: the delay of the lowpass at the note is taken
// away and the lines are read between their samples.
// The bridge drives the BODY (VIOLIN VIOLA CELLO BASS: the same family of
// modes, scaled; WOOD the amount of the modes against the bridge's own
// sound), one body a side, all the notes through it as all the strings of an
// instrument go through its one body.
//
// THE PLAYER. ATTACK is how fast the bow takes the string, ACCENT how much the
// velocity bites at the start (a martele), RELEASE how long the string rings
// once the bow leaves it (a short one: the bow stays on the string). PIZZ:
// the string plucked at the bow's place by a finger (BRIGHT the nail, RING how
// long it rings). The vibrato of each player waits VIB DLY, comes in, wanders
// (VIBRATO deep at VIB RATE). PLAYERS 1 to 3 a note is the section mode: each
// player his own string, a few cents apart, a little late, left and right
// (SPREAD), his own vibrato. PLAY: POLY (chords), MONO, LEGATO (a note played
// while another is held is slurred: the same stroke, the finger slides for
// GLIDE; a note after a note with no gap is a bow change, the string still
// ringing). PRESS: how much the pressure of the pads (aftertouch, per note)
// pushes the bow (speed and force, the vibrato a little deeper); the
// velocity, the MOD wheel (its "Bow") and the strip (STRIP = BOW: the bow;
// POS: the bow's place; BEND: the pitch) play it too.
//
// (2026-12-25, moteurs 5) ERHU, after the rubbed bodies: the same bowed string (its bow held between
// the two strings, always near the same place) on a small pipe of wood closed by a python's skin. The
// pipe's air answers on odd modes 1:3:5 (13 cm: about 660, 1980, 3300 Hz), the skin's lowest mode near
// 2 kHz [ref/moteurs/erhu/SOURCES.md], so little under 500 Hz and a voice through the nose. No
// fingerboard: the finger presses the string itself, a vibrato wider than a violin's, the note
// reached from a little under (ACCENT) (est.).
// Nothing is allocated after construction; every state is guarded (a NaN or
// a runaway string is silenced, never heard).
#include "AddedEnv.hpp"
#include "Rubbed.hpp"  // (2026-12-25) GLASS SAW WATERPH DAXO INTONA, after the four bodies
#include "Waveguide.hpp"

namespace bowed {

using namespace phys;

enum Param {
	P_BODY, P_STYLE, P_FORCE, P_SPEED, P_POSITION, P_BRIGHT, P_WOOD, P_ROSIN,
	P_VIBRATO, P_VIB_RATE, P_VIB_DELAY, P_PLAYERS, P_SPREAD, P_ATTACK, P_ACCENT, P_RELEASE,
	P_RING, P_PRESS, P_PLAY, P_GLIDE, P_STRIP, P_TUNE, P_VOLUME,
	P_COUNT
};
enum BodyType { BODY_VIOLIN, BODY_VIOLA, BODY_CELLO, BODY_BASS, BODY_COUNT, BODY_RUB = BODY_COUNT, BODY_ERHU = BODY_RUB + rub::COUNT, BODY_ALL };  // the numbers are saved: a new one goes last
constexpr int kBodiesBefore = BODY_ERHU;  // the list the locks of before were written over
enum Style { STY_ARCO, STY_PIZZ };
enum Strip { STRIP_BEND, STRIP_BOW, STRIP_POS };

constexpr ParamDef kParams[P_COUNT] = {
	{"Body", 0.f, BODY_ALL - 1.f, 0.f, true, "VIOLIN|VIOLA|CELLO|BASS|GLASS|SAW|WATERPH|DAXO|INTONA|ERHU", KIND_SWITCH},
	{"Style", 0.f, 1.f, 0.f, true, "ARCO|PIZZ", KIND_SWITCH},
	{"Force", 0.f, 1.f, 0.5f, false, nullptr, KIND_PERCENT},
	{"Speed", 0.f, 1.f, 0.65f, false, nullptr, KIND_PERCENT},
	{"Position", 0.f, 1.f, 0.35f, false, nullptr, KIND_PERCENT},
	{"Bright", 0.f, 1.f, 0.55f, false, nullptr, KIND_PERCENT},
	{"Wood", 0.f, 1.f, 0.6f, false, nullptr, KIND_PERCENT},
	{"Rosin", 0.f, 1.f, 0.25f, false, nullptr, KIND_PERCENT},
	{"Vibrato", 0.f, 1.f, 0.35f, false, nullptr, KIND_PERCENT},
	{"Vib Rate", 0.f, 1.f, 0.5f, false, nullptr, KIND_PERCENT},
	{"Vib Dly", 0.f, 1.f, 0.3f, false, nullptr, KIND_DIAL},
	{"Players", 1.f, 3.f, 1.f, true, nullptr, KIND_NUMBER},
	{"Spread", 0.f, 1.f, 0.45f, false, nullptr, KIND_PERCENT},
	{"Attack", 0.f, 1.f, 0.3f, false, nullptr, KIND_DIAL},
	{"Accent", 0.f, 1.f, 0.4f, false, nullptr, KIND_PERCENT},
	{"Release", 0.f, 1.f, 0.4f, false, nullptr, KIND_DIAL},
	{"Ring", 0.f, 1.f, 0.5f, false, nullptr, KIND_DIAL},
	{"Press", 0.f, 1.f, 0.6f, false, nullptr, KIND_PERCENT},
	{"Play", 0.f, 2.f, 0.f, true, kPlaySteps, KIND_SWITCH},
	{"Glide", 0.f, 1.f, 0.3f, false, nullptr, KIND_DIAL},
	{"Strip", 0.f, 2.f, 0.f, true, "BEND|BOW|POS", KIND_SWITCH},
	{"Tune", -1.f, 1.f, 0.f, false, nullptr, KIND_BIPOLAR},  // +-50 cents
	{"Volume", 0.f, 1.f, 0.7f, false, nullptr, KIND_PERCENT},
};

/// The size of each body against a violin: the corpus, the bridge hill; and
/// the level that brings each to the same loudness (measured, tests).
struct BodySize {
	float scale, bridge, level;
};
constexpr BodySize kBodies[BODY_COUNT] = {
	{1.f, 1.f, 1.06f},
	{0.82f, 0.9f, 1.02f},
	{0.42f, 0.7f, 0.97f},
	{0.26f, 0.55f, 0.97f},
};

constexpr BodySize kErhu = {1.f, 1.f, 1.45f};
constexpr const BodySize& bodySize(int t) { return t == BODY_ERHU ? kErhu : kBodies[t < 0 || t >= BODY_COUNT ? 0 : t]; }
/// The pipe and the skin, in place of the violin's modes; a bow heard through them more than on them.
inline void skinBody(Body& b, float amount, float sr) {
	static constexpr float hz[Body::kModes] = {330.f, 660.f, 900.f, 1420.f, 1980.f, 2350.f, 3300.f, 5200.f};
	static constexpr float q[Body::kModes] = {2.5f, 4.5f, 6.f, 7.f, 5.f, 8.f, 4.f, 2.5f};
	static constexpr float g[Body::kModes] = {0.35f, 1.9f, 1.1f, 0.6f, 2.0f, 1.2f, 1.0f, 0.4f};
	for (int i = 0; i < Body::kModes; i++) {
		b.mode[i].bandPass(hz[i], q[i], sr);
		b.gain[i] = g[i] * clamp01(amount);
	}
	b.direct = 0.12f + 0.88f * (1.f - clamp01(amount));
}

constexpr int kVoices = 8;
constexpr int kPlayers = 3;
constexpr int kBlock = 8;  // pitches, losses, vibratos: every 8 samples
/// What the loop gives back to stay in tune besides the 4 samples of its loss
/// filter, at the top of the string's compass (measured, tests: the reading
/// between samples shortens a loop of a few tens of samples a little).
inline float tuneSamples(float fOverSr) { return fOverSr > 0.008f ? 2.6f * (fOverSr - 0.008f) : 0.f; }

/// One player's string.
struct String {
	Line<2048> bridge;  // bow -> bridge -> bow
	Line<4096> neck;    // bow -> nut -> bow
	Smooth lp;          // the losses of the string, at the bridge
	float lb = 50.f, ln = 300.f, db = 0.f, dn = 0.f;
	float g = 0.99f;
	float detune = 0.f;  // semitones
	float pan = 0.f;
	int onset = 0;       // samples before this player's bow touches
	Vibrato vib;
	float vibNow = 0.f;
	void clear() {
		bridge.clear();
		neck.clear();
		lp.reset();
		vibNow = 0.f;
	}
};

struct Voice {
	String s[kPlayers];
	Glide pitch;
	int key = -1;
	bool gate = false, active = false;
	float vel = 0.8f;
	float env = 0.f;      // the bow on the string, 0..1
	float t = 0.f;        // seconds since the stroke
	float press = 0.f;
	int pluckLeft = 0, pluckLen = 1;
	float pluckAmp = 0.f;
	int quiet = 0;
	float level = 0.f;    // what it sounds, followed (silence detection)
	bool snap = true;     // the delays go straight to the pitch at the next block
	float off = 0.f;      // seconds since the key was let go
};

struct Engine {
	float v[P_COUNT] = {};
	float sr = 48000.f;
	Voice voice[kVoices];
	rub::Voice rubVoice[kVoices];  // (2026-12-25) the bodies after BASS
	Biquad rubBody[2][3];
	int rubMade = -1;
	Keys<kVoices> keys;
	ownpoly::AddedEnv<kVoices> own;  // (29/12) Sustain, reached in the time of RING: a gain a voice
	Body body[2];
	DcBlock dc[2];
	Noise noise;
	int block = 0;
	// (corr3) the exp() of process() and processRubbed(), made again when a setting moves
	float keptAt = -1.f, keptRel = -1.f, keptSr = 0.f, keptA = 0.f, keptR = 0.f;
	float rubAt = -1.f, rubSr = 0.f, rubA = 0.f, rubR = 0.f;
	float bendSemis = 0.f, stripAmount = 0.f, wheel = 1.f;
	int bodyMade = -1;
	float woodMade = -1.f;

	Engine() {
		for (int p = 0; p < P_COUNT; p++)
			v[p] = kParams[p].def;
		setSampleRate(48000.f);
	}
	void setSampleRate(float rate) {
		sr = rate > 8000.f ? rate : 48000.f;
		for (DcBlock& d : dc)
			d.set(sr);
		bodyMade = -1;
		rubMade = -1;
	}
	int bodyType() const { return static_cast<int>(clampf(std::round(v[P_BODY]), 0.f, BODY_ALL - 1.f)); }
	bool rubbed() const { return bodyType() >= BODY_RUB && bodyType() < BODY_ERHU; }
	int players() const { return static_cast<int>(clampf(std::round(v[P_PLAYERS]), 1.f, static_cast<float>(kPlayers))); }
	bool pizz() const { return v[P_STYLE] >= 0.5f; }
	int strip() const { return static_cast<int>(clampf(std::round(v[P_STRIP]), 0.f, 2.f)); }
	float bend() const { return bendSemis; }  // (corr3) Fine, the glides and the links, whatever Strip says

	// --- notes ---------------------------------------------------------------------------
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
		if (rubbed() != wasRubbed) {  // (2026-12-25) the first note after the turn of BODY, before any sample
			crossKind();
			keys.slot[i].key = key;
			keys.slot[i].gate = true;
			if (keys.mode != PLAY_POLY)
				keys.stack[keys.depth++] = key;
			art = ART_FRESH;
		}
		if (wasRubbed) {
			startRubbed(i, key, velocity, art);
			return;
		}
		Voice& vo = voice[i];
		float note = static_cast<float>(key);
		if (velocity > 0)
			vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.key = key;
		vo.gate = true;
		if (art == ART_SLUR && vo.active) {
			// The same stroke: the finger slides (GLIDE: 15 .. 400 ms).
			vo.pitch.slide(note, 0.015f + 0.385f * v[P_GLIDE] * v[P_GLIDE], sr);
			return;
		}
		bool fresh = art == ART_FRESH || !vo.active;
		own.start(i, !fresh, pizz() ? 0 : static_cast<int>(2.f * (0.004f + 0.6f * v[P_ATTACK] * v[P_ATTACK]) * sr));  // (29/12) once the bow has taken
		if (fresh || pizz()) {
			for (String& s : vo.s)
				s.clear();
			vo.pitch.set(note);
			if (bodyType() == BODY_ERHU && !pizz()) {  // the finger finds its note
				vo.pitch.set(note - 0.9f * clamp01(v[P_ACCENT]) * vo.vel);
				vo.pitch.slide(note, 0.07f, sr);
			}
			vo.env = 0.f;
		}
		else
			vo.pitch.jump(note, sr);  // a new stroke on a ringing string: the finger moves at once
		vo.active = true;
		vo.snap = fresh || pizz();
		vo.t = 0.f;
		vo.quiet = 0;
		vo.level = 0.f;
		float spread = clamp01(v[P_SPREAD]);
		int np = players();
		for (int j = 0; j < kPlayers; j++) {
			String& s = vo.s[j];
			if (j == 0) {
				s.detune = 0.f;
				s.pan = np > 1 ? -0.15f * spread : 0.f;
				s.onset = 0;
			}
			else {
				float side = j == 1 ? 1.f : -1.f;
				s.detune = side * spread * (0.06f + 0.08f * noise.uni());  // 6 .. 14 cents
				s.pan = side * spread * (0.45f + 0.3f * noise.uni());
				s.onset = static_cast<int>(sr * spread * (0.004f + 0.026f * noise.uni()));
			}
			if (fresh)
				s.vib.start(1.f + 0.08f * noise.next(), noise.uni());
		}
		if (pizz()) {
			// A finger: a short pulse at the bow's place (the nail: BRIGHT).
			vo.pluckLen = 1 + static_cast<int>(sr * (0.0004f + 0.0035f * (1.f - clamp01(v[P_BRIGHT]))));
			vo.pluckLeft = vo.pluckLen;
			vo.pluckAmp = 0.45f + 0.55f * vo.vel;
		}
	}

	// --- one sample ------------------------------------------------------------------------
	/// The pitches, the vibratos and the losses of every voice (every kBlock samples).
	void slow(const float* pressNote, float pressMost) {
		int bt = bodyType();
		float wood = clamp01(v[P_WOOD]);
		if (bt != bodyMade || std::fabs(wood - woodMade) > 1e-4f) {
			for (Body& b : body)
				if (bt == BODY_ERHU)
					skinBody(b, wood, sr);
				else
					b.set(bodySize(bt).scale, bodySize(bt).bridge, wood, sr);
			bodyMade = bt;
			woodMade = wood;
		}
		float dt = static_cast<float>(kBlock) / sr;
		const float vibDepth = (bt == BODY_ERHU ? 0.75f : 0.35f) * clamp01(v[P_VIBRATO]);           // up to +-35 cents
		float vibRate = 4.2f + 2.8f * clamp01(v[P_VIB_RATE]);      // 4.2 .. 7 Hz
		float vibDelay = 1.2f * clamp01(v[P_VIB_DELAY]) * clamp01(v[P_VIB_DELAY]);
		float tune = 0.5f * clampf(v[P_TUNE], -1.f, 1.f);
		float posBase = clamp01(v[P_POSITION]) + (strip() == STRIP_POS ? 0.45f * stripAmount : 0.f);
		float beta = 0.04f + 0.26f * clamp01(posBase);
		// BRIGHT: how much of the binomial lowpass (at 48 kHz; the same colour at other rates).
		float br = clamp01(v[P_BRIGHT]);
		const float lpMix = clamp01((0.15f + 0.85f * (1.f - br) * (1.f - br)) * std::sqrt(sr / 48000.f));
		bool pz = pizz();
		float press = clamp01(v[P_PRESS]);
		float pressCoef = 1.f - std::exp(-dt / 0.005f);
		int np = players();
		// How long the string rings: bowed (its own losses), plucked (RING), let go (RELEASE).
		float ringT = 0.25f + 3.5f * clamp01(v[P_RING]) * clamp01(v[P_RING]);
		float relT = 0.04f + 2.5f * clamp01(v[P_RELEASE]) * clamp01(v[P_RELEASE]);
		for (Voice& vo : voice) {
			if (!vo.active)
				continue;
			float pr = keys.mode == PLAY_POLY && vo.key >= 0 && vo.key < 128 && pressNote ? pressNote[vo.key] : pressMost;
			vo.press += (clamp01(pr) - vo.press) * pressCoef;
			float note = vo.pitch.step(kBlock);
			bool gliding = std::fabs(vo.pitch.to - vo.pitch.now) > 0.05f;
			float depth = vibDepth * (1.f + 0.6f * press * vo.press) * (gliding ? 0.3f : 1.f);
			for (int j = 0; j < np; j++) {
				String& s = vo.s[j];
				s.vibNow = s.vib.step(dt, depth, vibRate, vibDelay, noise);
				float f = clampf(noteHz(note + bend() + tune + s.detune + s.vibNow), 8.f, 0.2f * sr);
				if (s.lp.m != lpMix)
					s.lp.set(lpMix);
				float lpGain = s.lp.gain(kTwoPi * f / sr);
				float loop = sr / f - Smooth::kDelay + tuneSamples(f / sr);
				// Both lines fit (the bridge side 2048, the nut side 4096).
				loop = clampf(loop, 6.f, 4000.f);
				float b = clampf(beta, 2.2f / loop, 0.45f);
				float tb = clampf(loop * b, Line<2048>::kMin, Line<2048>::kMax);
				float tn = clampf(loop - tb, Line<4096>::kMin, Line<4096>::kMax);
				if (vo.snap) {
					s.lb = tb;
					s.ln = tn;
					s.db = s.dn = 0.f;
				}
				else {
					s.db = (tb - s.lb) / static_cast<float>(kBlock);
					s.dn = (tn - s.ln) / static_cast<float>(kBlock);
				}
				float t60 = pz ? (vo.gate ? ringT * std::pow(220.f / clampf(f, 30.f, 4000.f), 0.3f) : relT)
				               : (vo.gate || vo.env > 0.02f ? 3.f : relT);
				// Let go long enough: whatever still rings is damped out (the
				// sound always dies by itself, settings at their ends included).
				if (!vo.gate && vo.off > relT + 1.5f)
					t60 = 0.05f;
				float gTot = std::exp2(-9.965784f / (t60 * f));  // 10^(-3 / (T60 f))
				s.g = clampf(gTot / lpGain, 0.f, 0.9995f);
			}
			vo.snap = false;
		}
	}

	// --- (2026-12-25) the rubbed bodies (Rubbed.hpp) ---------------------------------------
	bool wasRubbed = false;
	/// From a string to a rubbed body or back: what sounds stops, the next notes are the other's.
	void crossKind() {
		wasRubbed = rubbed();
		for (int i = 0; i < kVoices; i++) {
			voice[i].active = false;
			voice[i].gate = false;
			voice[i].key = -1;
			for (String& s : voice[i].s)
				s.clear();
			rubVoice[i].clear();
			keys.slot[i].gate = false;
			keys.slot[i].key = -1;
		}
		keys.depth = 0;
		block = 0;
		for (int c = 0; c < 2; c++) {
			body[c].reset();
			dc[c].reset();
			for (Biquad& b : rubBody[c])
				b.reset();
		}
	}
	void startRubbed(int i, int key, int velocity, int art) {
		Voice& vo = voice[i];
		rub::Voice& x = rubVoice[i];
		const int kind = bodyType() - BODY_RUB;
		if (velocity > 0)
			vo.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		vo.key = key;
		vo.gate = true;
		const float note = static_cast<float>(key), g = v[P_GLIDE];
		const float slide = 0.015f + 0.385f * g * g;
		if (art == ART_SLUR && vo.active) {
			vo.pitch.slide(note, slide, sr);
			return;
		}
		const bool fresh = art == ART_FRESH || !vo.active || pizz();
		own.start(i, !fresh, pizz() ? 0 : static_cast<int>(2.f * (0.004f + 0.6f * v[P_ATTACK] * v[P_ATTACK]) * sr));  // (29/12)
		if (fresh) {
			x.clear();
			vo.pitch.set(kind == rub::DAXO && !pizz() ? note - 1.2f * v[P_ACCENT] * vo.vel : note);  // the tongue takes: it climbs into its note
			if (kind == rub::DAXO)
				vo.pitch.slide(note, 0.045f, sr);
			vo.env = 0.f;
		}
		else if (kind == rub::SAW && keys.mode != PLAY_POLY)
			vo.pitch.slide(note, slide, sr);
		else {
			if (keys.mode == PLAY_POLY && std::fabs(vo.pitch.now - note) > 0.5f)
				x.clear();  // a stolen voice: another glass, not this one bent
			vo.pitch.jump(note, sr);
		}
		vo.active = true;
		vo.t = 0.f;
		vo.quiet = 0;
		vo.level = 0.f;
		vo.off = 0.f;
		vo.pluckLeft = 0;
		const float spread = clamp01(v[P_SPREAD]);
		for (int j = 0; j < kPlayers; j++) {
			rub::Modes& m = x.m[j];
			const float side = j == 0 ? 0.f : (j == 1 ? 1.f : -1.f);
			m.detune = side * spread * (0.04f + 0.05f * noise.uni());
			m.pan = j == 0 ? (players() > 1 ? -0.15f * spread : 0.f) : side * spread * (0.45f + 0.3f * noise.uni());
			if (fresh)
				m.vib.start(1.f + 0.08f * noise.next(), noise.uni());
		}
		slowRubbed(i, 0.f);
		// Tapped (STYLE PIZZ), or the first grip of the bow: a push on every mode.
		const float hit = pizz() ? 0.9f * (0.25f + 0.75f * vo.vel) : 0.02f + 0.1f * v[P_ACCENT] * vo.vel;
		for (int j = 0; j < players(); j++)
			for (int k = 0; k < x.m[j].n; k++)
				x.m[j].re[k] += hit * (pizz() && k ? 0.5f + 0.5f * clamp01(v[P_BRIGHT]) : 1.f);
	}
	/// The pitches, the losses, the throat of voice `i` (every kBlock * 2 samples).
	void slowRubbed(int i, float pr) {
		Voice& vo = voice[i];
		rub::Voice& x = rubVoice[i];
		const int kind = bodyType() - BODY_RUB;
		const rub::Def& d = rub::kDefs[kind];
		const float dt = 2.f * static_cast<float>(kBlock) / sr;
		const float press = clamp01(v[P_PRESS]);
		vo.press += (clamp01(pr) - vo.press) * (1.f - std::exp(-dt / 0.005f));
		const float note = vo.pitch.step(2 * kBlock);
		const float vd = clamp01(v[P_VIB_DELAY]);
		const float depth = 0.35f * d.vib * clamp01(v[P_VIBRATO]) * (1.f + 0.6f * press * vo.press);
		const float rate = (4.2f + 2.8f * clamp01(v[P_VIB_RATE])) * d.vibRate;
		const float pos = clamp01(v[P_POSITION] + (strip() == STRIP_POS ? 0.45f * stripAmount : 0.f));
		const float tuneBy = 0.5f * clampf(v[P_TUNE], -1.f, 1.f);
		const float rel = clamp01(v[P_RELEASE]), ring = clamp01(v[P_RING]);
		float t60 = d.t60;
		if (pizz())
			t60 = 0.15f + 1.6f * d.t60 * ring * ring;
		if (!vo.gate) {
			const float let = 0.06f + 1.4f * std::max(d.t60, 0.5f) * rel * rel;
			t60 = std::min(std::max(t60, let), let);
			if (vo.off > let + 1.5f)
				t60 = 0.05f;
		}
		x.water += dt * (0.23f + 1.1f * clamp01(v[P_VIB_RATE]));
		x.water -= std::floor(x.water);
		const float slop = kind == rub::WATER ? (0.3f + 1.2f * clamp01(v[P_VIBRATO]) + vo.press) * std::sin(kTwoPi * x.water) : 0.f;
		for (int j = 0; j < players(); j++) {
			rub::Modes& m = x.m[j];
			const float vib = m.vib.step(dt, depth, rate, 1.2f * vd * vd, noise);
			const float f = clampf(noteHz(note + bend() + tuneBy + m.detune + vib), 16.f, 0.2f * sr);
			rub::tune(m, d, f, t60, clamp01(v[P_BRIGHT]), pos, slop, sr);
		}
		if (kind == rub::DAXO) {  // the dax rocks: two formants, a mouth between OO and EH; the pressure opens it
			const float open = clamp01(pos + 0.5f * press * vo.press + 0.12f * std::sin(kTwoPi * x.water));
			x.throat[0].bandPass(320.f * std::exp2(1.3f * open), 5.f, sr);
			x.throat[1].bandPass(800.f * std::exp2(1.4f * open), 6.f, sr);
			x.throatGain = 2.2f * clamp01(v[P_WOOD]);
		}
	}
	void processRubbed(float& l, float& r, const float* pressNote, float pressMost) {
		const int kind = bodyType() - BODY_RUB;
		const rub::Def& d = rub::kDefs[kind];
		if (--block <= 0) {
			block = 2 * kBlock;
			if (rubMade != kind) {
				rubMade = kind;
				for (int c = 0; c < 2; c++)
					for (int k = 0; k < 3; k++)
						rubBody[c][k].bandPass(d.peak[k][0] * (c ? 1.04f : 1.f), d.peak[k][1], sr);
			}
			for (int i = 0; i < kVoices; i++)
				if (voice[i].active) {
					const int k = voice[i].key;
					slowRubbed(i, keys.mode == PLAY_POLY && k >= 0 && k < 128 && pressNote ? pressNote[k] : pressMost);
				}
		}
		const float dt = 1.f / sr;
		if (v[P_ATTACK] != rubAt || sr != rubSr) {
			rubAt = v[P_ATTACK], rubSr = sr;
			rubA = std::exp(-dt / (0.004f + 0.6f * v[P_ATTACK] * v[P_ATTACK]));
			rubR = std::exp(-dt / 0.02f);
		}
		const float aC = 1.f - rubA;
		const float rC = 1.f - rubR;
		const float force = clamp01(v[P_FORCE]), speed = clamp01(v[P_SPEED]), accentAmt = clamp01(v[P_ACCENT]);
		const float pd = clamp01(v[P_PRESS]), rosin = clamp01(v[P_ROSIN]);
		const float wheelK = 0.3f + 0.7f * clamp01(wheel);
		const float stripK = strip() == STRIP_BOW ? 1.f + 0.8f * clampf(stripAmount, -1.f, 1.f) : 1.f;
		const int np = players();
		const float share = 1.f / std::sqrt(static_cast<float>(np));
		const bool pz = pizz();
		float sum[2] = {0.f, 0.f};
		for (int i = 0; i < kVoices; i++) {
			Voice& vo = voice[i];
			if (!vo.active)
				continue;
			rub::Voice& x = rubVoice[i];
			vo.t += dt;
			vo.off = vo.gate ? 0.f : vo.off + dt;
			vo.env += vo.gate && !pz ? aC * (1.f - vo.env) : -rC * vo.env;
			const float accent = accentAmt * vo.vel * std::exp(-vo.t / 0.09f);
			const float drive = clampf((speed * (1.f - 0.6f * pd) + pd * vo.press) * (0.55f + 0.45f * vo.vel) * wheelK * stripK, 0.f, 1.3f);
			const float vb = 0.12f + 0.88f * drive + 0.2f * accent;
			float fe = vo.env > 1e-4f ? vo.env * (0.25f + 1.1f * force + 0.4f * accent) : 0.f;
			if (kind == rub::INTONA) {  // the notches of the wheel, turned by the crank (SPEED)
				x.wheel += dt * (5.f + 40.f * drive * drive);
				x.wheel -= std::floor(x.wheel);
				fe *= 1.f - rosin * (x.wheel < 0.45f ? 0.f : 1.f);
			}
			const float hiss = noise.next();
			const float grain = 0.35f * rosin * hiss;
			float vl = 0.f, vr = 0.f;
			for (int j = 0; j < np; j++) {
				float f = 0.f;
				float y = rub::step(x.m[j], vb, fe, grain, f);
				x.forceLp += 0.35f * (f - x.forceLp);
				y += d.force * (f - x.forceLp) * (0.4f + force) * (0.3f + 2.5f * clamp01(v[P_BRIGHT]));
				vl += y * (1.f - x.m[j].pan);
				vr += y * (1.f + x.m[j].pan);
			}
			vl *= share;
			vr *= share;
			if (kind == rub::DAXO) {
				const float m = 0.5f * (vl + vr);
				const float t = x.throatGain * (x.throat[0].process(m) + 0.8f * x.throat[1].process(m));
				vl = 0.45f * vl + t;
				vr = 0.45f * vr + t;
			}
			const float air = 0.02f * rosin * vo.env * vb * hiss;
			vl += air;
			vr += air;
			if (!(std::fabs(vl) < 100.f) || !(std::fabs(vr) < 100.f)) {
				x.clear();
				vo.active = false;
				continue;
			}
			const float held = own.on ? own.next(i) : 1.f;  // (29/12) the added Sustain
			sum[0] += held * vl;
			sum[1] += held * vr;
			vo.level += 0.01f * (std::fabs(vl) + std::fabs(vr) - vo.level);
			if ((!vo.gate || pz) && vo.env < 1e-3f && vo.level < 3e-5f) {
				if (++vo.quiet > static_cast<int>(0.05f * sr)) {
					vo.active = false;
					vo.key = -1;
					x.clear();
				}
			}
			else
				vo.quiet = 0;
		}
		const float wood = clamp01(v[P_WOOD]);
		const float level = d.level * (pz ? 1.6f : 1.f) * 1.4f * clamp01(v[P_VOLUME]);
		float* out[2] = {&l, &r};
		for (int c = 0; c < 2; c++) {
			float x = sum[c];
			if (kind == rub::INTONA)  // the skin gives: harder, it folds
				x = softLimit(x * (1.f + 1.5f * force), 1.6f) / (1.f + 0.7f * force);
			float y = (1.f - 0.5f * wood) * x;
			for (int k = 0; k < 3; k++)
				y += 1.4f * wood * d.peak[k][2] * rubBody[c][k].process(x);
			*out[c] = finite(softLimit(level * dc[c].process(y), 10.f));
		}
		if (!std::isfinite(rubBody[0][0].y1) || !std::isfinite(rubBody[1][0].y1))
			crossKind();
	}

	/// One sample, (l, r) volts.
	void process(float& l, float& r, const float* pressNote = nullptr, float pressMost = 0.f) {
		keys.clock++;
		if (rubbed() != wasRubbed)
			crossKind();
		if (wasRubbed) {
			processRubbed(l, r, pressNote, pressMost);
			return;
		}
		if (--block <= 0) {
			block = kBlock;
			slow(pressNote, pressMost);
		}
		float att = 0.004f + 0.6f * v[P_ATTACK] * v[P_ATTACK];
		float bowOff = 0.015f + 0.2f * clamp01(v[P_RELEASE]);
		if (att != keptAt || bowOff != keptRel || sr != keptSr) {
			keptAt = att, keptRel = bowOff, keptSr = sr;
			keptA = std::exp(-1.f / (att * sr));
			keptR = std::exp(-1.f / (bowOff * sr));
		}
		float aC = 1.f - keptA;
		float rC = 1.f - keptR;
		float force = clamp01(v[P_FORCE]);
		float speed = clamp01(v[P_SPEED]);
		float accentAmt = clamp01(v[P_ACCENT]);
		float pd = clamp01(v[P_PRESS]);
		float rosin = clamp01(v[P_ROSIN]);
		float wheelK = 0.3f + 0.7f * clamp01(wheel);
		float stripK = strip() == STRIP_BOW ? 1.f + 0.8f * clampf(stripAmount, -1.f, 1.f) : 1.f;
		bool pz = pizz();
		int np = players();
		float dt = 1.f / sr;
		float sumL = 0.f, sumR = 0.f;
		for (Voice& vo : voice) {
			if (!vo.active)
				continue;
			vo.t += dt;
			vo.off = vo.gate ? 0.f : vo.off + dt;
			if (!pz) {
				if (vo.gate)
					vo.env += aC * (1.f - vo.env);
				else
					vo.env -= rC * vo.env;
			}
			else
				vo.env = 0.f;
			// The drive of the bow: SPEED, the pressure (PRESS of it), the velocity's bite.
			float accent = accentAmt * vo.vel * std::exp(-vo.t / 0.09f);
			float drive = (speed * (1.f - 0.6f * pd) + pd * vo.press) * (0.55f + 0.45f * vo.vel) * wheelK * stripK;
			drive = clampf(drive, 0.f, 1.3f);
			float vb = vo.env * (0.03f + 0.2f * drive + 0.12f * accent);
			float fe = clampf(force * (0.75f + 0.35f * drive) + 0.5f * accent, 0.f, 1.15f);
			float slope = clampf(5.f - 4.2f * fe, 0.8f, 5.f);
			float pluck = 0.f;
			if (vo.pluckLeft > 0) {
				float k = static_cast<float>(vo.pluckLen - vo.pluckLeft) / static_cast<float>(vo.pluckLen);
				pluck = vo.pluckAmp * (0.5f - 0.5f * std::cos(kTwoPi * k)) * (24.f / static_cast<float>(vo.pluckLen));
				vo.pluckLeft--;
			}
			float vl = 0.f, vr = 0.f;
			for (int j = 0; j < np; j++) {
				String& s = vo.s[j];
				s.lb += s.db;
				s.ln += s.dn;
				float nb = s.bridge.read(s.lb);
				float nn = s.neck.read(s.ln);
				float bridgeRefl = -s.g * nb;
				float nutRefl = -nn;
				float stringVel = bridgeRefl + nutRefl;
				float newVel = pluck;
				if (vb > 1e-5f) {
					if (s.onset > 0)
						s.onset--;
					else {
						float bowV = vb * (1.f + rosin * 0.25f * noise.next());
						float dv = bowV - stringVel;
						float a = std::fabs(dv * slope + 0.001f) + 0.75f;
						a *= a;
						float fr = 1.f / (a * a);
						newVel += dv * (fr > 1.f ? 1.f : fr);
					}
				}
				s.neck.write(bridgeRefl + newVel);
				s.bridge.write(s.lp.process(nutRefl + newVel));
				float pan = s.pan;
				vl += nb * (1.f - pan);
				vr += nb * (1.f + pan);
			}
			// The level of a string goes with the bow's speed over its place: a
			// little of that kept (louder near the bridge), the rest evened.
			float out = 1.f / std::sqrt(static_cast<float>(np));
			vl *= out;
			vr *= out;
			if (!(std::fabs(vl) < 50.f) || !(std::fabs(vr) < 50.f)) {
				// A runaway or a NaN: this voice is silenced, its strings emptied.
				for (String& s : vo.s)
					s.clear();
				vo.active = false;
				continue;
			}
			const float held = own.on ? own.next(static_cast<int>(&vo - voice)) : 1.f;  // (29/12) the added Sustain
			sumL += held * vl;
			sumR += held * vr;
			// Silence: no bow, nothing heard for 50 ms.
			float a = std::fabs(vl) + std::fabs(vr);
			vo.level += 0.01f * (a - vo.level);
			if (!vo.gate && vo.env < 1e-3f && vo.pluckLeft == 0 && vo.level < 2e-5f) {
				if (++vo.quiet > static_cast<int>(0.05f * sr)) {
					vo.active = false;
					vo.key = -1;
				}
			}
			else
				vo.quiet = 0;
		}
		float yl = dc[0].process(body[0].process(sumL));
		float yr = dc[1].process(body[1].process(sumR));
		float level = kLevel * bodySize(bodyType()).level * (pz ? kPizzLevel : 1.f) * 1.4f * clamp01(v[P_VOLUME]);
		l = finite(softLimit(level * yl, 10.f));
		r = finite(softLimit(level * yr, 10.f));
		if (l == 0.f && r == 0.f && !(std::fabs(yl) < 1e6f)) {
			for (Body& b : body)
				b.reset();
			for (DcBlock& d : dc)
				d.reset();
		}
	}
	// A triad of the default sound near -18 dB re 10 V (RMS), the median of
	// CANOPEE's engines; the pizz near -21 (a plucked note dies within the second).
	static constexpr float kLevel = 3.4f;
	static constexpr float kPizzLevel = 6.3f;

	// --- GEN and MUTATE --------------------------------------------------------------------------
	enum GenStyle { G_SOLO, G_SECTION, G_PIZZ, G_LOW, G_PONTI, G_TASTO, G_GLASS, G_SAW, G_WATER, G_DAXO, G_INTONA, G_ERHU, G_COUNT };  // (2026-12-25) the rubbed bodies last
	static const char* genName(int s) {
		static const char* const n[G_COUNT] = {"SOLO", "SECTION", "PIZZ", "LOW", "PONTI", "TASTO", "GLASS", "SAW", "WATERPH", "DAXO", "INTONA", "ERHU"};
		return n[s >= 0 && s < G_COUNT ? s : 0];
	}
	uint32_t rng = 1u;
	float rnd() {
		rng = rng * 1664525u + 1013904223u;
		return static_cast<float>(rng >> 8) * (1.f / 16777216.f);
	}
	/// A new sound of style `style`: the instrument, the bow, the player drawn
	/// in the style's ranges (PLAY, STRIP, TUNE, VOLUME stay as they are).
	void gen(uint32_t seed, int style) {
		rng = seed * 2654435761u + 0x51ED270Bu;
		auto in = [&](float a, float b) { return a + (b - a) * rnd(); };
		const float keep[4] = {v[P_PLAY], v[P_STRIP], v[P_TUNE], v[P_VOLUME]};
		for (int p = 0; p < P_COUNT; p++)
			v[p] = kParams[p].def;
		v[P_BODY] = std::floor(in(0.f, 3.99f));
		v[P_FORCE] = in(0.35f, 0.7f);
		v[P_SPEED] = in(0.5f, 0.85f);
		v[P_POSITION] = in(0.2f, 0.55f);
		v[P_BRIGHT] = in(0.4f, 0.7f);
		v[P_WOOD] = in(0.45f, 0.85f);
		v[P_ROSIN] = in(0.1f, 0.4f);
		v[P_VIBRATO] = in(0.2f, 0.5f);
		v[P_VIB_RATE] = in(0.3f, 0.7f);
		v[P_VIB_DELAY] = in(0.15f, 0.5f);
		v[P_ATTACK] = in(0.2f, 0.5f);
		v[P_ACCENT] = in(0.2f, 0.6f);
		v[P_RELEASE] = in(0.3f, 0.6f);
		v[P_PRESS] = in(0.4f, 0.8f);
		v[P_GLIDE] = in(0.15f, 0.45f);
		switch (style) {
			case G_SECTION:
				v[P_PLAYERS] = 3.f;
				v[P_SPREAD] = in(0.35f, 0.8f);
				v[P_ATTACK] = in(0.35f, 0.7f);
				v[P_VIBRATO] = in(0.2f, 0.4f);
				break;
			case G_PIZZ:
				v[P_STYLE] = 1.f;
				v[P_RING] = in(0.3f, 0.8f);
				v[P_BRIGHT] = in(0.35f, 0.75f);
				v[P_PLAYERS] = std::round(in(1.f, 3.f));
				break;
			case G_LOW:
				v[P_BODY] = in(0.f, 1.f) < 0.5f ? BODY_CELLO : BODY_BASS;
				v[P_FORCE] = in(0.5f, 0.8f);
				v[P_BRIGHT] = in(0.3f, 0.55f);
				v[P_VIBRATO] = in(0.15f, 0.35f);
				break;
			case G_PONTI:  // near the bridge, light: glassy
				v[P_POSITION] = in(0.f, 0.12f);
				v[P_FORCE] = in(0.2f, 0.4f);
				v[P_BRIGHT] = in(0.7f, 0.95f);
				v[P_ROSIN] = in(0.3f, 0.6f);
				v[P_VIBRATO] = in(0.f, 0.2f);
				break;
			case G_TASTO:  // over the fingerboard, light: flautando
				v[P_POSITION] = in(0.8f, 1.f);
				v[P_FORCE] = in(0.2f, 0.4f);
				v[P_BRIGHT] = in(0.2f, 0.4f);
				v[P_ATTACK] = in(0.4f, 0.7f);
				v[P_PLAYERS] = std::round(in(1.f, 3.f));
				break;
			case G_GLASS: case G_SAW: case G_WATER: case G_DAXO: case G_INTONA:
				v[P_BODY] = static_cast<float>(BODY_RUB + style - G_GLASS);
				v[P_PLAYERS] = style == G_SAW || style == G_DAXO ? 1.f : std::round(in(1.f, 3.f));
				v[P_ROSIN] = style == G_INTONA ? in(0.f, 0.9f) : in(0.f, 0.3f);
				v[P_RELEASE] = style == G_DAXO || style == G_INTONA ? in(0.1f, 0.5f) : in(0.4f, 0.85f);
				v[P_VIBRATO] = style == G_SAW ? in(0.4f, 0.8f) : in(0.05f, 0.4f);
				break;
			case G_ERHU:
				v[P_BODY] = BODY_ERHU;
				v[P_PLAYERS] = 1.f;
				v[P_POSITION] = in(0.15f, 0.4f);
				v[P_WOOD] = in(0.7f, 1.f);
				v[P_VIBRATO] = in(0.4f, 0.8f);
				v[P_VIB_RATE] = in(0.4f, 0.8f);
				v[P_GLIDE] = in(0.35f, 0.7f);
				break;
			default:  // SOLO
				v[P_PLAYERS] = 1.f;
				v[P_VIBRATO] = in(0.35f, 0.6f);
				v[P_VIB_DELAY] = in(0.2f, 0.45f);
				break;
		}
		v[P_PLAY] = keep[0];
		v[P_STRIP] = keep[1];
		v[P_TUNE] = keep[2];
		v[P_VOLUME] = keep[3];
	}
	/// MUTATE: every continuous setting moved up to `amount` of its travel (the
	/// bow most), PLAYERS one up or down at times; the body, the style, PLAY,
	/// STRIP, TUNE and VOLUME stay.
	void mutate(uint32_t seed, float amount) {
		rng = seed * 2246822519u + 0x3C6EF372u;
		amount = clamp01(amount);
		for (int p = 0; p < P_COUNT; p++) {
			if (p == P_BODY || p == P_STYLE || p == P_PLAY || p == P_STRIP || p == P_TUNE || p == P_VOLUME)
				continue;
			const ParamDef& d = kParams[p];
			float x = 2.f * rnd() - 1.f;
			if (d.stepped) {
				if (std::fabs(x) < 0.5f * amount)
					v[p] = clampf(std::round(v[p] + (x > 0.f ? 1.f : -1.f)), d.lo, d.hi);
				continue;
			}
			float reach = (p == P_FORCE || p == P_SPEED || p == P_POSITION || p == P_BRIGHT) ? 0.5f : 0.3f;
			v[p] = clampf(v[p] + x * amount * reach * (d.hi - d.lo), d.lo, d.hi);
		}
	}
};

/// The factory sounds (few: GEN and MUTATE draw the others). Each: its name,
/// then (param, value) pairs over the defaults, ended by -1.
struct Factory {
	const char* name;
	float set[24][2];
};
constexpr int kFactoryCount = 15;
constexpr Factory kFactory[kFactoryCount] = {
	{"Solo Violin", {{P_BODY, BODY_VIOLIN}, {P_FORCE, 0.5f}, {P_SPEED, 0.7f}, {P_VIBRATO, 0.45f}, {P_VIB_DELAY, 0.3f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	{"Viola Legato", {{P_BODY, BODY_VIOLA}, {P_FORCE, 0.55f}, {P_BRIGHT, 0.45f}, {P_VIBRATO, 0.35f}, {P_PLAY, PLAY_LEGATO}, {P_GLIDE, 0.4f}, {-1, 0}}},
	{"Cello Solo", {{P_BODY, BODY_CELLO}, {P_FORCE, 0.6f}, {P_POSITION, 0.4f}, {P_BRIGHT, 0.45f}, {P_VIBRATO, 0.4f}, {P_WOOD, 0.7f}, {P_PLAY, PLAY_LEGATO}, {-1, 0}}},
	{"Contrabass", {{P_BODY, BODY_BASS}, {P_FORCE, 0.65f}, {P_BRIGHT, 0.35f}, {P_VIBRATO, 0.2f}, {P_ATTACK, 0.35f}, {P_WOOD, 0.75f}, {-1, 0}}},
	{"String Section", {{P_BODY, BODY_VIOLA}, {P_PLAYERS, 3.f}, {P_SPREAD, 0.55f}, {P_ATTACK, 0.5f}, {P_VIBRATO, 0.3f}, {P_RELEASE, 0.5f}, {-1, 0}}},
	{"Pizzicato", {{P_BODY, BODY_VIOLA}, {P_STYLE, STY_PIZZ}, {P_RING, 0.5f}, {P_BRIGHT, 0.5f}, {P_PLAYERS, 2.f}, {P_SPREAD, 0.3f}, {-1, 0}}},
	{"Sul Ponticello", {{P_BODY, BODY_VIOLIN}, {P_POSITION, 0.04f}, {P_FORCE, 0.3f}, {P_BRIGHT, 0.85f}, {P_ROSIN, 0.45f}, {P_VIBRATO, 0.1f}, {P_PLAYERS, 3.f}, {-1, 0}}},
	{"Flautando", {{P_BODY, BODY_VIOLIN}, {P_POSITION, 0.95f}, {P_FORCE, 0.3f}, {P_BRIGHT, 0.3f}, {P_ATTACK, 0.55f}, {P_PLAYERS, 3.f}, {P_SPREAD, 0.4f}, {-1, 0}}},
	// (2026-12-25) the rubbed bodies
	{"Glass Armonica", {{P_BODY, BODY_RUB + rub::GLASS}, {P_ATTACK, 0.35f}, {P_ACCENT, 0.1f}, {P_ROSIN, 0.1f}, {P_VIBRATO, 0.15f}, {P_RELEASE, 0.55f}, {P_WOOD, 0.4f}, {-1, 0}}},
	{"Glass Bowls", {{P_BODY, BODY_RUB + rub::GLASS}, {P_STYLE, STY_PIZZ}, {P_RING, 0.7f}, {P_RELEASE, 0.75f}, {P_BRIGHT, 0.65f}, {P_PLAYERS, 2.f}, {P_SPREAD, 0.4f}, {P_VIBRATO, 0.f}, {-1, 0}}},
	{"Singing Saw", {{P_BODY, BODY_RUB + rub::SAW}, {P_ATTACK, 0.4f}, {P_ACCENT, 0.1f}, {P_ROSIN, 0.15f}, {P_VIBRATO, 0.6f}, {P_VIB_DELAY, 0.25f}, {P_PLAY, PLAY_LEGATO}, {P_GLIDE, 0.55f}, {P_RELEASE, 0.45f}, {-1, 0}}},
	{"Waterphone", {{P_BODY, BODY_RUB + rub::WATER}, {P_ATTACK, 0.4f}, {P_POSITION, 0.6f}, {P_BRIGHT, 0.6f}, {P_ROSIN, 0.3f}, {P_VIBRATO, 0.3f}, {P_RELEASE, 0.7f}, {P_WOOD, 0.8f}, {P_PLAYERS, 2.f}, {P_SPREAD, 0.6f}, {-1, 0}}},
	{"Daxophone", {{P_BODY, BODY_RUB + rub::DAXO}, {P_ATTACK, 0.15f}, {P_ACCENT, 0.6f}, {P_FORCE, 0.6f}, {P_WOOD, 0.8f}, {P_VIBRATO, 0.3f}, {P_PLAY, PLAY_LEGATO}, {P_GLIDE, 0.4f}, {P_RELEASE, 0.2f}, {-1, 0}}},
	{"Noise Machine", {{P_BODY, BODY_RUB + rub::INTONA}, {P_ATTACK, 0.1f}, {P_FORCE, 0.7f}, {P_ROSIN, 0.75f}, {P_WOOD, 0.8f}, {P_VIBRATO, 0.f}, {P_RELEASE, 0.2f}, {-1, 0}}},
	// (moteurs 5) two strings, a skin
	{"Erhu", {{P_BODY, BODY_ERHU}, {P_FORCE, 0.5f}, {P_SPEED, 0.7f}, {P_POSITION, 0.25f}, {P_BRIGHT, 0.6f}, {P_WOOD, 0.85f}, {P_VIBRATO, 0.55f}, {P_VIB_RATE, 0.6f}, {P_VIB_DELAY, 0.35f}, {P_ACCENT, 0.45f}, {P_PLAY, PLAY_LEGATO}, {P_GLIDE, 0.5f}, {-1, 0}}},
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

}  // namespace bowed
