#pragma once
// (2026-11-17, lot SONS2 voix) CHOIR — the voices CANOPEE sings with: a
// fourteenth engine, of the house (no replica behind it), in a file of its own.
// Pure C++17, no Rack header (tests/test_voix_choir.cpp).
//
// THE SOUND. Each note is a little choir: VOICES singers (1 to 6) a little
// apart (DETUNE, up to 30 cents; each its own vibrato, VIBRATO deep at VIB
// RATE, with a slow drift), their glottis a band-limited saw whose spectrum
// falls (BRIGHT: how fast), BREATH the air through it (noise, at the note's
// envelope). The singers of every note go through the same mouth: four
// formants, a bank of band passes a side, on the vowel of the moment (the
// formant table of the house, machines/insert/house/Filters.hpp kVowels: A E
// I O U, then M, the hum of closed lips; F4, the singer's formant near 3 kHz,
// on every vowel). VOWEL walks A > E > I > O > U > M; between two of them the
// formants glide from one to the next (a morph: "aah" into "ooh"). MOTION
// moves the vowel by itself around VOWEL (MOT RATE: a breath to a word a
// beat); FORMANT moves the four formants together (-: a bass, a monk; +: a
// soprano, a child); SHARP narrows them. SPREAD puts the singers of a note
// left and right. ATTACK DECAY SUSTAIN RELEASE: the envelope of each note.
// FOLLOW = CHANT: the vowel is the one CHANT sings (core::VoiceBus: the VOWEL
// of its notes, a lock a note: the melody sings its syllables), VOWEL then
// only where CHANT is silent or absent.
//
// THE CANOPEE ENGINE. ChoirHost is a canopee::Host as the thirteen replicas'
// are, without a surface: its params are its own (P_COUNT of them, 0..1 or
// whole positions), its first page the eight that shape it most (kFirstPage),
// its three Device pages (MOUTH, SINGERS, ENVELOPE) all of them. Eight notes (CANOPEE's chords, CHANT's
// melody), stolen oldest first. Its factory sounds (kFactory) are few: the
// sound is meant to be drawn, by GEN (gen(): a style, a seed) and varied by
// MUTATE (mutate(): a seed, how far), as everywhere in the rack.
//
// Registration in CANOPEE (Hosts.hpp, Common.hpp, Library.hpp: the agent of
// CANOPEE's files does it at the merge, see RAPPORT_SONS2.md): this file
// needs only canopee::Host.
#include "Hosts.hpp"
#include "../../core/VoiceBus.hpp"
#include "../insert/house/Voice.hpp"  // VocBp, VocSaw, Noise, kVowels

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace choir {

using housefx::clampf;

enum Param {
	P_VOWEL, P_FORMANT, P_SHARP, P_BRIGHT, P_BREATH, P_VOICES, P_DETUNE, P_SPREAD,
	P_VIBRATO, P_VIB_RATE, P_MOTION, P_MOT_RATE, P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE,
	P_FOLLOW, P_LEVEL,
	P_TYPE,  // (2026-12-25) CHOIR | TALKBOX | CHOPS (last: a patch of before reads the same)
	P_COUNT
};
struct ParamDef {
	const char* name;  // <= 8 characters
	float lo, hi, def;
	bool stepped;
};
constexpr ParamDef kParams[P_COUNT] = {
	{"Vowel", 0.f, 1.f, 0.f, false},     // A E I O U M
	{"Formant", -1.f, 1.f, 0.f, false},  // -1: x 0.75 (a bass) .. +1: x 1.33 (a child)
	{"Sharp", 0.f, 1.f, 0.5f, false},
	{"Bright", 0.f, 1.f, 0.5f, false},
	{"Breath", 0.f, 1.f, 0.15f, false},
	{"Voices", 1.f, 6.f, 3.f, true},
	{"Detune", 0.f, 1.f, 0.35f, false},
	{"Spread", 0.f, 1.f, 0.6f, false},
	{"Vibrato", 0.f, 1.f, 0.3f, false},
	{"Vib Rate", 0.f, 1.f, 0.45f, false},
	{"Motion", 0.f, 1.f, 0.f, false},
	{"MotRate", 0.f, 1.f, 0.3f, false},
	{"Attack", 0.f, 1.f, 0.35f, false},
	{"Decay", 0.f, 1.f, 0.4f, false},
	{"Sustain", 0.f, 1.f, 0.85f, false},
	{"Release", 0.f, 1.f, 0.45f, false},
	{"Follow", 0.f, 1.f, 0.f, true},     // OFF | CHANT
	{"Level", 0.f, 1.f, 0.7f, false},
	{"Type", 0.f, 2.f, 0.f, true},       // CHOIR | TALKBOX | CHOPS
};
enum Type { TY_CHOIR, TY_TALKBOX, TY_CHOPS };
constexpr const char* kTypeSteps = "CHOIR|TALKBOX|CHOPS";
constexpr int kVowelCount = 6;
constexpr const char* kVowelNames[kVowelCount] = {"A", "E", "I", "O", "U", "M"};
/// The four formants of each vowel: A E I O U from the house's table (a tenor,
/// the Csound manual), M the hum (est.: a strong F1 near 250 Hz, the rest
/// closed off by the lips), F4 the singer's formant on all.
struct Mouth {
	float hz[4], amp[4], bw[4];
};
inline Mouth vowelMouth(int v) {
	Mouth m;
	if (v >= 0 && v < 5) {
		const housefx::Formant& f = housefx::kVowels[v];
		for (int n = 0; n < 3; n++) {
			m.hz[n] = f.hz[n];
			m.amp[n] = f.amp[n];
			m.bw[n] = f.bw[n];
		}
	}
	else {
		const float hz[3] = {250.f, 1100.f, 2400.f}, amp[3] = {1.f, 0.05f, 0.03f}, bw[3] = {60.f, 150.f, 200.f};
		for (int n = 0; n < 3; n++) {
			m.hz[n] = hz[n];
			m.amp[n] = amp[n];
			m.bw[n] = bw[n];
		}
	}
	m.hz[3] = 3300.f;
	m.amp[3] = v == 5 ? 0.01f : 0.12f;
	m.bw[3] = 250.f;
	return m;
}

constexpr int kNotes = 8;
constexpr int kSingers = 6;

/// One note: its singers, its envelope.
struct Note {
	int key = -1;          // MIDI note, -1 = free
	bool gate = false;
	float vel = 1.f;
	float env = 0.f;
	int stage = 0;         // 0 off, 1 attack, 2 decay / sustain, 3 release
	uint32_t age = 0;
	housefx::VocSaw saw[kSingers];
	float vibPhase[kSingers] = {}, drift[kSingers] = {}, tilt[kSingers] = {};
	float side[kSingers] = {};
	// (lot 21) A choir is people: each comes in when it does (`wait`, samples), from a little
	// under the note, finds its vibrato after, and never stands quite still.
	float in[kSingers] = {}, wait[kSingers] = {}, driftTo[kSingers] = {}, sings = 0.f, dip[kSingers] = {};
	float scoop = 0.f;   // (2026-12-25) TALKBOX, CHOPS: semitones under, climbing
	float chop = 0.f, chopEnv = 1.f;  // CHOPS: the stutter, from the note's own start
};

// (2026-12-25) TWO MORE MOUTHS (TYPE).
//   TALKBOX  a synth blown up a tube into a player's mouth: one hard saw through a horn driver
//            (it saturates, nothing under 150 Hz), the tube's own resonances (a pipe closed at the
//            driver: a comb, 1 m of it, est.), a sharper mouth that says a syllable on each note: closed on
//            OO, it opens to VOWEL. The pressure opens it on to A.
//   CHOPS    a voice cut into syllables: each note says one (VOWEL chooses, MOTION > 0 walks on to
//            the next ones), a consonant (a burst of noise), a vowel that slides into another, a
//            scoop up to the note; MOTION > 0 also cuts the held note at MOT RATE (2 to 16 a second).
// The house's own voice (no sample). Sources: ref/moteurs/talkbox/SOURCES.md; the syllables are ours.
struct Syllable {
	float from, to, slideMs;  // the vowels (0..1 on A E I O U M)
	float hz, burst;          // the consonant
};
constexpr Syllable kSyllables[8] = {
	{0.10f, 0.00f, 60.f, 3200.f, 0.5f},   // da
	{0.40f, 0.02f, 90.f, 0.f, 0.f},       // ya
	{0.80f, 0.00f, 110.f, 0.f, 0.f},      // wa
	{0.20f, 0.38f, 160.f, 1800.f, 0.35f}, // hey
	{0.60f, 0.78f, 180.f, 0.f, 0.f},      // oh
	{0.40f, 0.20f, 70.f, 4600.f, 0.6f},   // teh
	{0.98f, 0.60f, 80.f, 0.f, 0.f},       // mo
	{0.80f, 0.78f, 50.f, 1500.f, 0.45f},  // koo
};

/// The engine: its params (`v`, in their ranges), eight notes, the mouth.
struct Engine {
	float v[P_COUNT] = {};
	float sr = 48000.f;
	Note note[kNotes];
	uint32_t clock = 0;
	housefx::VocBp mouth[2][4];
	float fNow[4] = {700.f, 1200.f, 2600.f, 3300.f}, aNow[4] = {1.f, 0.5f, 0.4f, 0.1f};
	float vowelGain = 1.f;  // the vowels brought nearer one level (an O is louder than an I)
	int mouthCount = 0;
	float keptAt = -1.f, keptDec = -1.f, keptRel = -1.f, keptSr = 0.f, keptA = 0.f, keptD = 0.f, keptR = 0.f;  // (corr3) the exp() of process(), made again when a setting moves
	float motPhase = 0.f;
	float vowelNow = 0.f;   // where the vowel is (0..1), for the display
	float sung = -1.f;      // the vowel CHANT sings, -1 = none (set by the host)
	housefx::Noise noise;
	// (2026-12-25) TALKBOX, CHOPS
	float say = 1.f;          // 1 at a note's start, falling: how far the syllable has gone
	int said = 0;             // the syllables said since the first
	int sinceSaid = 1 << 20;  // (corr3) samples since the last one, by 16
	int syllable = 0;
	float burst = 0.f;        // the consonant, dying
	housefx::VocBp spit;
	static constexpr int kTube = 1024;
	float tube[2][kTube] = {};
	int tubeAt = 0;
	float tubeHp[2] = {}, tubeGain = 1.f;
	int type() const { return static_cast<int>(clampf(std::round(v[P_TYPE]), 0.f, 2.f)); }
	/// A syllable starts (a note, a chop).
	void speak(float vel) {
		// (corr3) CHOPS: one mouth for the chord. Its other notes, struck or cut within a
		// quarter of the chop, say nothing more (four notes said two syllables out of eight).
		if (type() == TY_CHOPS) {
			int held = 0;
			for (const Note& o : note)
				held += o.gate ? 1 : 0;
			if (held > 1 && static_cast<float>(sinceSaid) * 2.f * std::pow(8.f, clampf(v[P_MOT_RATE], 0.f, 1.f)) < 0.25f * sr)
				return;
			sinceSaid = 0;
		}
		const int walk = v[P_MOTION] > 0.02f ? said : 0;
		syllable = (static_cast<int>(clampf(v[P_VOWEL], 0.f, 0.999f) * 8.f) + walk) & 7;
		said++;
		say = 1.f;
		burst = type() == TY_CHOPS ? kSyllables[syllable].burst * vel : 0.f;
		if (kSyllables[syllable].hz > 0.f)
			spit.set(kSyllables[syllable].hz, 1.2f, sr);
	}
	uint32_t rng = 0x9E3779B9u;

	Engine() {
		for (int p = 0; p < P_COUNT; p++)
			v[p] = kParams[p].def;
	}
	void setSampleRate(float rate) { sr = rate > 1000.f ? rate : 48000.f; }
	float rnd() {
		rng = rng * 1664525u + 1013904223u;
		return static_cast<float>(rng >> 8) * (1.f / 16777216.f);
	}
	int voices() const { return static_cast<int>(clampf(std::round(v[P_VOICES]), 1.f, static_cast<float>(kSingers))); }

	void noteOn(int key, int velocity) {
		int at = -1;
		for (int i = 0; i < kNotes && at < 0; i++)
			if (note[i].key == key)
				at = i;  // the same key again: the same singers
		for (int i = 0; i < kNotes && at < 0; i++)
			if (note[i].stage == 0)
				at = i;
		if (at < 0) {
			// The oldest let go first, else the oldest.
			uint32_t best = 0;
			for (int pass = 0; pass < 2 && at < 0; pass++)
				for (int i = 0; i < kNotes; i++)
					if ((pass == 1 || !note[i].gate) && (at < 0 || clock - note[i].age > best)) {
						best = clock - note[i].age;
						at = i;
					}
		}
		Note& n = note[at];
		bool fresh = n.stage == 0;
		n.key = key;
		n.gate = true;
		n.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		n.stage = 1;
		n.age = clock;
		if (type() != TY_CHOIR) {
			n.scoop = type() == TY_CHOPS ? -1.2f : -0.3f;
			n.chop = 0.f;
			n.chopEnv = 1.f;
			speak(n.vel);
		}
		if (fresh)
			for (int s = 0; s < kSingers; s++) {
				n.saw[s].phase = rnd();
				n.vibPhase[s] = rnd();
				n.drift[s] = 2.f * rnd() - 1.f;
				n.tilt[s] = 0.f;
				n.saw[s].inc = 0.f;  // its pitch at the next sample
				n.side[s] = (s % 2 ? 1.f : -1.f) * (0.4f + 0.6f * rnd());
				// (lot 21) the first on time, the others up to 25 ms after, 110 with a slow Attack
				const bool people = type() == TY_CHOIR && voices() > 1;
				n.in[s] = people && s > 0 ? 0.f : 1.f;
				n.wait[s] = n.in[s] > 0.f ? 0.f : rnd() * (0.025f + 0.085f * clampf(v[P_ATTACK], 0.f, 1.f)) * sr;
				n.dip[s] = type() == TY_CHOIR ? -0.5f * rnd() * clampf(2.f * v[P_DETUNE], 0.f, 1.f) : 0.f;
				n.driftTo[s] = 2.f * rnd() - 1.f;
			}
		if (fresh)
			n.sings = 0.f;
	}
	void noteOff(int key) {
		for (Note& n : note)
			if (n.key == key && n.gate) {
				n.gate = false;
				n.stage = 3;
			}
	}
	void allOff() {
		for (Note& n : note)
			if (n.gate) {
				n.gate = false;
				n.stage = 3;
			}
	}
	int gated() const {
		int c = 0;
		for (const Note& n : note)
			c += n.gate;
		return c;
	}

	/// The vowel of the moment, 0..1 (FOLLOW, MOTION).
	float vowelAt() {
		float base = v[P_VOWEL];
		if (v[P_FOLLOW] >= 0.5f && sung >= 0.f)
			base = sung;
		const int ty = type();
		if (ty != TY_CHOIR) {  // (2026-12-25) the syllable said, not the wander
			const bool chops = ty == TY_CHOPS;
			const Syllable& s = kSyllables[syllable];
			say *= std::exp(-16.f / ((chops ? 0.001f * s.slideMs : 0.05f + 0.1f * v[P_MOT_RATE]) * sr));
			if (chops && !(v[P_FOLLOW] >= 0.5f && sung >= 0.f))
				return clampf(s.to + (s.from - s.to) * say, 0.f, 1.f);
			motPhase += 0.05f * std::pow(80.f, clampf(v[P_MOT_RATE], 0.f, 1.f)) * 16.f / sr;  // MOTION: the lips go on moving
			motPhase -= std::floor(motPhase);
			base += 0.4f * v[P_MOTION] * std::sin(6.2831853f * motPhase);
			return clampf(base + (0.8f - base) * say, 0.f, 1.f);
		}
		float rate = 0.05f * std::pow(80.f, clampf(v[P_MOT_RATE], 0.f, 1.f));  // 0.05 .. 4 Hz
		motPhase += rate * 16.f / sr;
		if (motPhase >= 1.f)
			motPhase -= 1.f;
		// Two sines apart: a wander that does not repeat at once.
		float w = 0.6f * std::sin(6.2831853f * motPhase) + 0.4f * std::sin(6.2831853f * 2.618f * motPhase);
		return clampf(base + 0.25f * clampf(v[P_MOTION], 0.f, 1.f) * w, 0.f, 1.f);
	}
	/// The mouth on the vowel of the moment (every 16 samples).
	void shapeMouth() {
		float vw = vowelAt();
		vowelNow = vw;
		float x = vw * static_cast<float>(kVowelCount - 1);
		int i = static_cast<int>(x);
		i = i < 0 ? 0 : (i > kVowelCount - 2 ? kVowelCount - 2 : i);
		float t = clampf(x - static_cast<float>(i), 0.f, 1.f);
		Mouth a = vowelMouth(i), b = vowelMouth(i + 1);
		float shift = std::pow(clampf(v[P_FORMANT], -1.f, 1.f) < 0.f ? 0.75f : 1.333f, std::fabs(clampf(v[P_FORMANT], -1.f, 1.f)));
		float sharp = 0.6f + 1.4f * clampf(v[P_SHARP], 0.f, 1.f);
		if (type() == TY_TALKBOX)
			sharp *= 1.35f;
		float glide = 1.f - std::exp(-16.f / (0.012f * sr));  // 12 ms
		const bool twoHeads = type() == TY_CHOIR && voices() > 1 && v[P_SPREAD] > 0.01f;
		float loud = 0.f;
		for (int n = 0; n < 4; n++) {
			float hz = a.hz[n] * std::pow(b.hz[n] / a.hz[n], t) * shift;
			float bw = a.bw[n] + (b.bw[n] - a.bw[n]) * t;
			float amp = a.amp[n] + (b.amp[n] - a.amp[n]) * t;
			fNow[n] += glide * (hz - fNow[n]);
			aNow[n] += glide * (amp - aNow[n]);
			float q = clampf(fNow[n] / (bw * (1.f + 0.3f * shift)) * sharp, 0.8f, 40.f);
			mouth[0][n].set(fNow[n], q, sr);
			// (corr3) the right side: the same filter, its own state
			if (twoHeads) {  // (lot 21) but where singers stand left and right: no two heads are alike
				static const float kHead[4] = {1.035f, 0.975f, 1.03f, 0.985f};
				mouth[1][n].set(std::min(fNow[n] * (1.f + (kHead[n] - 1.f) * v[P_SPREAD]), 0.45f * sr), q, sr);
			}
			else
				mouth[1][n].k = mouth[0][n].k, mouth[1][n].a1 = mouth[0][n].a1, mouth[1][n].a2 = mouth[0][n].a2, mouth[1][n].a3 = mouth[0][n].a3;
			// What this formant lets through of a glottis falling 12 dB an octave.
			loud += aNow[n] * aNow[n] * (fNow[n] / q) / (fNow[n] * fNow[n]);
		}
		// Half of the difference to A taken away (the vowels keep some of theirs).
		const float loudA = 1.6e-4f;
		vowelGain = clampf(std::pow(loudA / std::max(loud, 1e-7f), 0.25f), 0.5f, 2.5f);
	}

	/// One sample: (l, r), volts.
	void process(float& l, float& r, float bend = 0.f) {
		clock++;
		bool slow = false;  // the pitches and the vibratos: every 16 samples
		if (--mouthCount <= 0) {
			mouthCount = 16;
			sinceSaid += sinceSaid < (1 << 20) ? 16 : 0;
			shapeMouth();
			slow = true;
		}
		const int ty = type();
		const float cut = ty == TY_CHOPS ? clampf(1.5f * v[P_MOTION], 0.f, 1.f) : 0.f;
		const float chopHz = cut > 0.f ? 2.f * std::pow(8.f, clampf(v[P_MOT_RATE], 0.f, 1.f)) : 0.f;  // (corr3) CHOPS alone reads it
		int nv = voices();
		float att = 0.003f + 1.5f * v[P_ATTACK] * v[P_ATTACK];
		float dec = 0.02f + 2.f * v[P_DECAY] * v[P_DECAY];
		float rel = 0.01f + 3.f * v[P_RELEASE] * v[P_RELEASE];
		if (att != keptAt || dec != keptDec || rel != keptRel || sr != keptSr) {
			keptAt = att, keptDec = dec, keptRel = rel, keptSr = sr;
			keptA = std::exp(-1.f / (att * sr));
			keptD = std::exp(-1.f / (dec * sr));
			keptR = std::exp(-1.f / (rel * sr));
		}
		float aC = 1.f - keptA, dC = 1.f - keptD, rC = 1.f - keptR;
		float sus = clampf(v[P_SUSTAIN], 0.f, 1.f);
		float vibDepth = 0.012f * clampf(v[P_VIBRATO], 0.f, 1.f);  // up to +/- 20 cents
		float vibHz = 3.5f + 3.5f * clampf(v[P_VIB_RATE], 0.f, 1.f);
		float detune = 0.0175f * clampf(v[P_DETUNE], 0.f, 1.f);  // up to +/- 30 cents
		float tiltC = 0.05f + 0.7f * clampf(v[P_BRIGHT], 0.f, 1.f) * clampf(v[P_BRIGHT], 0.f, 1.f);
		if (ty == TY_TALKBOX)
			tiltC = 0.35f + 0.6f * clampf(v[P_BRIGHT], 0.f, 1.f);
		float breath = clampf(v[P_BREATH], 0.f, 1.f);
		float spread = clampf(v[P_SPREAD], 0.f, 1.f);
		float srcL = 0.f, srcR = 0.f;
		float perSinger = 1.f / std::sqrt(static_cast<float>(nv));
		for (Note& n : note) {
			if (n.stage == 0)
				continue;
			if (n.stage == 1) {
				n.env += aC * (1.2f - n.env);
				if (n.env >= 1.f) {
					n.env = 1.f;
					n.stage = 2;
				}
			}
			else if (n.stage == 2)
				n.env += dC * (sus - n.env);
			else {
				n.env -= rC * n.env;
				if (n.env < 1e-4f) {
					n.env = 0.f;
					n.stage = 0;
					n.key = -1;
					continue;
				}
			}
			float g = n.env * n.vel * perSinger;
			// (lot 21) A note sung harder is brighter, not only louder (100 of 127: as it was).
			const float tiltN = std::min(0.95f, tiltC * (1.f + 1.1f * (n.vel - 0.787f)));
			if (ty != TY_CHOIR) {
				if (slow)
					n.scoop *= std::exp(-16.f / (0.03f * sr));
				if (cut > 0.f) {
					n.chop += chopHz / sr;
					if (n.chop >= 1.f) {
						n.chop -= 1.f;
						if (n.gate)
							speak(n.vel);
					}
					n.chopEnv += (n.chop < 0.6f ? 0.008f : 0.004f) * 48000.f / sr * ((n.chop < 0.6f ? 1.f : 1.f - cut) - n.chopEnv);
					g *= n.chopEnv;
				}
			}
			if (slow || n.saw[0].inc == 0.f) {
				float hz = 261.63f * std::exp2((static_cast<float>(n.key - 60) + bend + (ty != TY_CHOIR ? n.scoop : 0.f)) / 12.f);
				n.sings += 16.f / sr;
				const bool choir = ty == TY_CHOIR;
				const float warm = choir ? clampf((n.sings - 0.15f) * 2.5f, 0.f, 1.f) : 1.f;  // the vibrato of a held note
				for (int s = 0; s < nv; s++) {
					if (choir) {
						if (rnd() < 48.f / sr)  // three times a second
							n.driftTo[s] = 2.f * rnd() - 1.f;
						n.drift[s] += 64.f / sr * (n.driftTo[s] - n.drift[s]);
						n.wait[s] -= 16.f;
						n.dip[s] -= 16.f / (0.07f * sr) * n.dip[s];
					}
					n.vibPhase[s] += 16.f * vibHz * (1.f + 0.07f * n.drift[s]) / sr;
					if (n.vibPhase[s] >= 1.f)
						n.vibPhase[s] -= 1.f;
					float vib = warm * vibDepth * std::sin(6.2831853f * n.vibPhase[s]);
					float spreadCents = nv > 1 ? detune * (2.f * static_cast<float>(s) / static_cast<float>(nv - 1) - 1.f) : 0.f;
					float f = hz * (1.f + spreadCents + vib + (choir ? 0.0035f : 0.002f) * n.drift[s] + 0.05946f * n.dip[s]);
					n.saw[s].inc = clampf(f / sr, 1e-6f, 0.45f);
				}
			}
			for (int s = 0; s < nv; s++) {
				float x = n.saw[s].next();
				n.tilt[s] += tiltN * (x - n.tilt[s]);  // the glottal spectrum falls
				if (n.in[s] < 1.f) {  // (lot 21) not in yet, or coming in over 30 ms
					if (n.wait[s] > 0.f)
						continue;
					n.in[s] = std::min(1.f, n.in[s] + 33.f / sr);
				}
				float y = g * n.in[s] * (breath > 0.f ? n.tilt[s] + breath * 0.8f * noise.next() : n.tilt[s]);
				float pan = nv > 1 ? spread * n.side[s] : 0.f;
				srcL += y * (1.f - pan);
				srcR += y * (1.f + pan);
			}
		}
		float spitNow = 0.f;
		if (ty == TY_CHOPS && burst > 1e-4f) {  // the consonant: in the mouth and past the teeth
			const float x = burst * noise.next();
			spitNow = spit.process(x);
			srcL += 0.6f * x;
			srcR += 0.6f * x;
			burst *= 1.f - 1.f / (0.014f * sr);
		}
		if (ty == TY_TALKBOX) {
			float* s[2] = {&srcL, &srcR};
			const int len = std::min(kTube - 1, static_cast<int>(0.00583f * sr));  // 2 x 1 m at 343 m/s
			for (int c = 0; c < 2; c++) {
				const float hot = std::tanh(1.8f * *s[c]);
				tubeHp[c] += (6.2831853f * 150.f / sr) * (hot - tubeHp[c]);
				const float y = hot - tubeHp[c] - 0.3f * tube[c][(tubeAt - len) & (kTube - 1)];  // closed at one end: the echo comes back inverted
				tube[c][tubeAt] = y;
				*s[c] = y;
			}
			tubeAt = (tubeAt + 1) & (kTube - 1);
		}
		float yl = 0.f, yr = 0.f;
		for (int k = 0; k < 4; k++) {
			yl += aNow[k] * mouth[0][k].process(srcL);
			yr += aNow[k] * mouth[1][k].process(srcR);
		}
		yl += 0.12f * spitNow;
		yr += 0.12f * spitNow;
		static const float kTypeGain[3] = {1.f, 1.f, 1.f};  // (2026-12-25) tests/moteurs/acoustique.cpp
		float level = 8.5f * kTypeGain[ty] * vowelGain * clampf(v[P_LEVEL], 0.f, 1.f);
		l = housefx::softLimit(level * yl, 10.f);
		r = housefx::softLimit(level * yr, 10.f);
	}

	// --- GEN and MUTATE ----------------------------------------------------------------------
	/// The styles GEN draws in.
	enum Style { ST_CHOIR, ST_MONKS, ST_ANGELS, ST_HUM, ST_WHISPER, ST_ROBOT, ST_MORPH, ST_TALK, ST_CHOPS, ST_COUNT };
	static const char* styleName(int s) {
		static const char* const n[ST_COUNT] = {"CHOIR", "MONKS", "ANGELS", "HUM", "WHISPER", "ROBOT", "MORPH", "TALKBOX", "CHOPS"};
		return n[s >= 0 && s < ST_COUNT ? s : 0];
	}
	/// A new sound in style `style` (seed `seed`): every param drawn in the
	/// style's range (the vowel, how many, how far apart, how breathy...).
	void gen(uint32_t seed, int style) {
		rng = seed * 2654435761u + 0x7F4A7C15u;
		auto in = [&](float a, float b) { return a + (b - a) * rnd(); };
		const float follow = v[P_FOLLOW], level = v[P_LEVEL];
		for (int p = 0; p < P_COUNT; p++)
			v[p] = kParams[p].def;
		v[P_FOLLOW] = follow;
		v[P_LEVEL] = level;
		switch (style) {
			case ST_MONKS:  // low, dark, O and U, many, slow
				v[P_VOWEL] = in(0.55f, 0.82f);
				v[P_FORMANT] = in(-0.9f, -0.4f);
				v[P_BRIGHT] = in(0.2f, 0.45f);
				v[P_VOICES] = std::round(in(4.f, 6.f));
				v[P_DETUNE] = in(0.2f, 0.45f);
				v[P_VIBRATO] = in(0.05f, 0.25f);
				v[P_ATTACK] = in(0.45f, 0.75f);
				v[P_RELEASE] = in(0.5f, 0.8f);
				v[P_BREATH] = in(0.05f, 0.2f);
				break;
			case ST_ANGELS:  // high, open A and E, breathy, wide
				v[P_VOWEL] = in(0.f, 0.25f);
				v[P_FORMANT] = in(0.3f, 0.9f);
				v[P_BRIGHT] = in(0.55f, 0.85f);
				v[P_VOICES] = std::round(in(3.f, 6.f));
				v[P_DETUNE] = in(0.3f, 0.6f);
				v[P_SPREAD] = in(0.7f, 1.f);
				v[P_BREATH] = in(0.25f, 0.5f);
				v[P_ATTACK] = in(0.4f, 0.7f);
				v[P_RELEASE] = in(0.55f, 0.85f);
				v[P_VIBRATO] = in(0.2f, 0.45f);
				break;
			case ST_HUM:  // M, a little of U
				v[P_VOWEL] = in(0.88f, 1.f);
				v[P_FORMANT] = in(-0.4f, 0.3f);
				v[P_BRIGHT] = in(0.25f, 0.5f);
				v[P_VOICES] = std::round(in(2.f, 5.f));
				v[P_BREATH] = in(0.f, 0.1f);
				v[P_ATTACK] = in(0.2f, 0.5f);
				break;
			case ST_WHISPER:  // air more than voice
				v[P_VOWEL] = in(0.f, 0.9f);
				v[P_BREATH] = in(0.75f, 1.f);
				v[P_BRIGHT] = in(0.1f, 0.3f);
				v[P_VOICES] = std::round(in(2.f, 4.f));
				v[P_MOTION] = in(0.2f, 0.6f);
				v[P_MOT_RATE] = in(0.2f, 0.5f);
				break;
			case ST_ROBOT:  // one voice, sharp, still
				v[P_VOWEL] = in(0.f, 1.f);
				v[P_VOICES] = 1.f;
				v[P_SHARP] = in(0.75f, 1.f);
				v[P_BRIGHT] = in(0.7f, 1.f);
				v[P_VIBRATO] = 0.f;
				v[P_DETUNE] = 0.f;
				v[P_BREATH] = 0.f;
				v[P_ATTACK] = in(0.f, 0.15f);
				v[P_RELEASE] = in(0.1f, 0.3f);
				break;
			case ST_MORPH:  // the vowel moves by itself
				v[P_VOWEL] = in(0.1f, 0.7f);
				v[P_MOTION] = in(0.6f, 1.f);
				v[P_MOT_RATE] = in(0.3f, 0.75f);
				v[P_VOICES] = std::round(in(2.f, 5.f));
				v[P_FORMANT] = in(-0.3f, 0.5f);
				v[P_SHARP] = in(0.5f, 0.85f);
				break;
			case ST_TALK: case ST_CHOPS:  // (2026-12-25)
				v[P_TYPE] = style == ST_TALK ? TY_TALKBOX : TY_CHOPS;
				v[P_VOWEL] = style == ST_TALK ? in(0.f, 0.5f) : in(0.f, 1.f);
				v[P_VOICES] = style == ST_TALK ? 1.f : std::round(in(1.f, 3.f));
				v[P_DETUNE] = in(0.f, 0.25f);
				v[P_MOTION] = style == ST_TALK ? 0.f : in(0.f, 1.f);
				v[P_MOT_RATE] = in(0.2f, 0.9f);
				v[P_FORMANT] = in(-0.5f, 0.9f);
				v[P_BRIGHT] = in(0.4f, 0.9f);
				v[P_VIBRATO] = in(0.f, 0.3f);
				v[P_ATTACK] = in(0.f, 0.12f);
				v[P_RELEASE] = in(0.1f, 0.35f);
				break;
			default:  // CHOIR: an ensemble on an open vowel
				v[P_VOWEL] = in(0.f, 0.8f);
				v[P_FORMANT] = in(-0.4f, 0.4f);
				v[P_VOICES] = std::round(in(3.f, 6.f));
				v[P_DETUNE] = in(0.25f, 0.55f);
				v[P_BREATH] = in(0.1f, 0.3f);
				v[P_VIBRATO] = in(0.15f, 0.4f);
				v[P_ATTACK] = in(0.25f, 0.6f);
				v[P_RELEASE] = in(0.4f, 0.7f);
				break;
		}
		v[P_VIB_RATE] = in(0.3f, 0.6f);
		v[P_SUSTAIN] = in(0.75f, 1.f);
		v[P_DECAY] = in(0.3f, 0.6f);
	}
	/// MUTATE: every continuous param moved by up to `amount` of its travel
	/// (the vowel and the formant most, so that it sings something else), the
	/// number of singers one up or down at most; FOLLOW and LEVEL stay.
	void mutate(uint32_t seed, float amount) {
		rng = seed * 2246822519u + 0x165667B1u;
		amount = clampf(amount, 0.f, 1.f);
		for (int p = 0; p < P_COUNT; p++) {
			if (p == P_FOLLOW || p == P_LEVEL || p == P_TYPE)
				continue;
			const ParamDef& d = kParams[p];
			float r = 2.f * rnd() - 1.f;
			if (d.stepped) {
				if (std::fabs(r) < amount)
					v[p] = clampf(std::round(v[p] + (r > 0.f ? 1.f : -1.f)), d.lo, d.hi);
				continue;
			}
			float reach = (p == P_VOWEL || p == P_FORMANT) ? 0.6f : 0.35f;
			v[p] = clampf(v[p] + r * amount * reach * (d.hi - d.lo), d.lo, d.hi);
		}
	}
};

/// The factory sounds: a few only (GEN and MUTATE make the others).
struct Factory {
	const char* name;
	float vowel, formant, breath, voices, detune, vibrato, motion, attack, release;
	float type = 0.f;  // (2026-12-25) 0 for the six before
};
constexpr int kFactoryCount = 9;
constexpr Factory kFactory[kFactoryCount] = {
	{"Aah Choir", 0.f, 0.f, 0.15f, 5.f, 0.4f, 0.3f, 0.f, 0.4f, 0.5f},
	{"Ooh Monks", 0.75f, -0.7f, 0.1f, 6.f, 0.3f, 0.15f, 0.f, 0.6f, 0.65f},
	{"Eeh Angels", 0.2f, 0.6f, 0.35f, 4.f, 0.5f, 0.35f, 0.f, 0.5f, 0.7f},
	{"Mmm Hum", 1.f, 0.f, 0.05f, 3.f, 0.3f, 0.2f, 0.f, 0.3f, 0.45f},
	{"Vowel Morph", 0.3f, 0.2f, 0.15f, 3.f, 0.35f, 0.25f, 0.85f, 0.3f, 0.5f},
	{"Whisper", 0.4f, 0.f, 0.9f, 3.f, 0.3f, 0.f, 0.3f, 0.35f, 0.5f},
	{"Talk Tube", 0.f, 0.1f, 0.f, 1.f, 0.f, 0.15f, 0.f, 0.05f, 0.2f, TY_TALKBOX},
	{"Vocal Chops", 0.3f, 0.35f, 0.15f, 2.f, 0.25f, 0.1f, 0.8f, 0.03f, 0.2f, TY_CHOPS},
	{"One Word", 0.1f, 0.f, 0.2f, 3.f, 0.22f, 0.15f, 0.f, 0.03f, 0.3f, TY_CHOPS},
};

}  // namespace choir

namespace canopee {

/// CHOIR as a CANOPEE engine (no surface: its params are its own).
struct ChoirHost : Host {
	choir::Engine e;
	/// Encoders of its first page.
	static constexpr int kFirstPage[push::kEncoders] = {choir::P_VOWEL, choir::P_FORMANT, choir::P_BREATH, choir::P_VOICES,
	                                                    choir::P_DETUNE, choir::P_VIBRATO, choir::P_MOTION, choir::P_LEVEL};
	core::DevicePage pageData[3];
	core::DeviceMap map;
	float pressNow = 0.f, bend = 0.f;
	bool followed = false;  // FOLLOW took a vowel from CHANT last time

	explicit ChoirHost(int id) {
		engine = id;
		count = choir::P_COUNT;
		knobCount = choir::P_COUNT;
		knob = e.v;
		for (int i = 0; i < choir::P_COUNT; i++) {
			const choir::ParamDef& d = choir::kParams[i];
			range(i, d.lo, d.hi, PF_SOUND | (d.stepped ? PF_STEPPED : 0));
		}
		using core::DeviceControl;
		pageData[0] = {"MOUTH",
		               {DeviceControl{choir::P_VOWEL, "Vowel", core::DEV_DIAL, nullptr},
		                DeviceControl{choir::P_FORMANT, "Formant", core::DEV_BIPOLAR, nullptr},
		                DeviceControl{choir::P_SHARP, "Sharp", core::DEV_PERCENT, nullptr},
		                DeviceControl{choir::P_BRIGHT, "Bright", core::DEV_PERCENT, nullptr},
		                DeviceControl{choir::P_BREATH, "Breath", core::DEV_PERCENT, nullptr},
		                DeviceControl{choir::P_MOTION, "Motion", core::DEV_PERCENT, nullptr},
		                DeviceControl{choir::P_MOT_RATE, "MotRate", core::DEV_PERCENT, nullptr},
		                DeviceControl{choir::P_FOLLOW, "Follow", core::DEV_SWITCH, "OFF|CHANT"}}};
		pageData[1] = {"SINGERS",
		               {DeviceControl{choir::P_VOICES, "Voices", core::DEV_NUMBER, nullptr},
		                DeviceControl{choir::P_DETUNE, "Detune", core::DEV_PERCENT, nullptr},
		                DeviceControl{choir::P_SPREAD, "Spread", core::DEV_PERCENT, nullptr},
		                DeviceControl{choir::P_VIBRATO, "Vibrato", core::DEV_PERCENT, nullptr},
		                DeviceControl{choir::P_VIB_RATE, "Vib Rate", core::DEV_PERCENT, nullptr},
		                DeviceControl{choir::P_TYPE, "Type", core::DEV_SWITCH, choir::kTypeSteps}, core::kDeviceNone,  // (2026-12-25)
		                DeviceControl{choir::P_LEVEL, "Level", core::DEV_PERCENT, nullptr}}};
		pageData[2] = {"ENVELOPE",
		               {DeviceControl{choir::P_ATTACK, "Attack", core::DEV_DIAL, nullptr},
		                DeviceControl{choir::P_DECAY, "Decay", core::DEV_DIAL, nullptr},
		                DeviceControl{choir::P_SUSTAIN, "Sustain", core::DEV_PERCENT, nullptr},
		                DeviceControl{choir::P_RELEASE, "Release", core::DEV_DIAL, nullptr},
		                core::kDeviceNone, core::kDeviceNone, core::kDeviceNone, core::kDeviceNone}};
		map.pages = pageData;
		map.count = 3;
	}
	const core::DeviceMap& pages() const override { return map; }
	int firstParam(int encoder) const override { return encoder >= 0 && encoder < push::kEncoders ? kFirstPage[encoder] : -1; }

	/// "A>E 40%": where the vowel is.
	void vowelText(float x, char* out, size_t size) const {
		float p = clampSafe(x) * static_cast<float>(choir::kVowelCount - 1);
		int i = static_cast<int>(p);
		i = i > choir::kVowelCount - 2 ? choir::kVowelCount - 2 : i;
		int t = static_cast<int>(std::lround((p - static_cast<float>(i)) * 100.f));
		if (t <= 5)
			std::snprintf(out, size, "%s", choir::kVowelNames[i]);
		else if (t >= 95)
			std::snprintf(out, size, "%s", choir::kVowelNames[i + 1]);
		else
			std::snprintf(out, size, "%s>%s%d", choir::kVowelNames[i], choir::kVowelNames[i + 1], t);
	}
	static float clampSafe(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
	void valueText(int id, char* out, size_t size) const {
		float x = get(id);
		if (id == choir::P_VOWEL)
			vowelText(followed && e.v[choir::P_FOLLOW] >= 0.5f ? e.vowelNow : x, out, size);
		else if (id == choir::P_FORMANT)
			std::snprintf(out, size, "%+d", static_cast<int>(std::lround(x * 100.f)));
		else if (id == choir::P_VOICES)
			std::snprintf(out, size, "%d", static_cast<int>(std::lround(x)));
		else if (id == choir::P_FOLLOW)
			std::snprintf(out, size, "%s", x >= 0.5f ? "CHANT" : "OFF");
		else if (id == choir::P_TYPE)
			std::snprintf(out, size, "%s", x < 0.5f ? "CHOIR" : (x < 1.5f ? "TALKBOX" : "CHOPS"));
		else
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(norm(id) * 100.f)));
	}
	void event(const push::PushEvent& ev, const Context& c) override {
		if (ev.type == push::PushEvent::Type::Strip) {  // (lot 0812B) Shift + strip = the bender (it did nothing)
			bend = canopee::stripBendSemis(ev.strip);
			return;
		}
		if (ev.type != push::PushEvent::Type::Encoder)
			return;
		int i = static_cast<int>(ev.encoder);
		if (i < 0 || i >= push::kEncoders || ev.delta == 0)
			return;
		int id = kFirstPage[i];
		if (stepped(id))
			set(id, get(id) + (ev.delta > 0 ? 1.f : -1.f));
		else
			set(id, get(id) + (hi[id] - lo[id]) * 0.02f * static_cast<float>(ev.delta) * (c.shift ? 0.1f : 1.f));
	}
	void render(core::Canvas& cv, const Context&) const override {
		for (int i = 0; i < push::kEncoders; i++) {
			char b[16];
			valueText(kFirstPage[i], b, sizeof(b));
			b[push::kDisplayColumnWidth] = 0;
			cv.setColumn(1, i, choir::kParams[kFirstPage[i]].name);
			cv.setColumn(2, i, b);
		}
	}
	void legend(core::Legend& l, bool shift, const Context&) const override {
		l.setHint(shift ? "SHIFT = fine" : "VOWEL A>E>I>O>U>M  FORMANT -bass +child  MOTION = the vowel moves");
	}
	void noteOn(int n, int velocity) override { e.noteOn(n, velocity); }
	void noteOff(int n) override { e.noteOff(n); }
	void releaseNotes() override { e.allOff(); }
	int gated() const override { return e.gated(); }
	void setSampleRate(float sr) override {
		sampleRate = sr;
		e.setSampleRate(sr);
	}
	void process(const Context&, const Pressure& p, float& l, float& r) override {
		// FOLLOW: the vowel CHANT sings (core::VoiceBus), read every 32 samples.
		if ((e.clock & 31u) == 0) {
			float s = 0.f;
			bool gate = false;
			core::VoiceBus& bus = core::VoiceBus::get();
			followed = bus.sung(bus.frame(), s, &gate);
			e.sung = followed ? s : -1.f;
		}
		// Pressure opens the mouth: brighter, and a little more breath.
		pressNow += 0.002f * (p.most - pressNow);
		float bright = e.v[choir::P_BRIGHT], breath = e.v[choir::P_BREATH];
		e.v[choir::P_BRIGHT] = clampSafe(bright + 0.4f * pressNow);
		e.v[choir::P_BREATH] = clampSafe(breath + 0.2f * pressNow);
		// (v3 SOURCE) The gestures of SOURCE's top row, while held: the vowel A or U,
		// the whisper (all breath), an octave up, the robot (sharp, still).
		const float vowel = e.v[choir::P_VOWEL], sharp = e.v[choir::P_SHARP], vib = e.v[choir::P_VIBRATO];
		if (e.type() == choir::TY_TALKBOX)  // (2026-12-25) the pressure opens the mouth on to A
			e.v[choir::P_VOWEL] = vowel * (1.f - pressNow);
		float b = bend;
		if (gest) {
			if (gest & 1u)
				e.v[choir::P_VOWEL] = 0.f;  // AAH
			if (gest & 2u)
				e.v[choir::P_VOWEL] = 0.8f;  // OOH
			if (gest & 4u) {  // ROBOT
				e.v[choir::P_SHARP] = 1.f;
				e.v[choir::P_VIBRATO] = 0.f;
			}
			if (gest & 8u)  // OCT+
				b += 12.f;
			if (gest & 16u)  // WHISPER
				e.v[choir::P_BREATH] = 1.f;
		}
		e.process(l, r, b);
		e.v[choir::P_BRIGHT] = bright;
		e.v[choir::P_BREATH] = breath;
		e.v[choir::P_VOWEL] = vowel;
		e.v[choir::P_SHARP] = sharp;
		e.v[choir::P_VIBRATO] = vib;
	}
	// (v3 SOURCE) the gestures of the top row (vox::Gesture bits), the strip = VOWEL.
	uint8_t gest = 0;
	void gestures(uint8_t held) override { gest = held; }
	int stripParam() const override { return choir::P_VOWEL; }
	int presets() const override { return choir::kFactoryCount; }
	void presetName(int i, char* buf, size_t size) const override {
		std::snprintf(buf, size, "%s", i >= 0 && i < choir::kFactoryCount ? choir::kFactory[i].name : "");
	}
	void loadPreset(int i) override {
		if (i < 0 || i >= choir::kFactoryCount)
			return;
		const choir::Factory& f = choir::kFactory[i];
		float follow = e.v[choir::P_FOLLOW];
		for (int p = 0; p < choir::P_COUNT; p++)
			e.v[p] = choir::kParams[p].def;
		e.v[choir::P_FOLLOW] = follow;
		e.v[choir::P_VOWEL] = f.vowel;
		e.v[choir::P_FORMANT] = f.formant;
		e.v[choir::P_BREATH] = f.breath;
		e.v[choir::P_VOICES] = f.voices;
		e.v[choir::P_DETUNE] = f.detune;
		e.v[choir::P_VIBRATO] = f.vibrato;
		e.v[choir::P_MOTION] = f.motion;
		e.v[choir::P_ATTACK] = f.attack;
		e.v[choir::P_RELEASE] = f.release;
		e.v[choir::P_TYPE] = f.type;
	}
	const char* pressureWhat() const override { return "the mouth opens (brighter, breath), all notes"; }
	void bendSet(float amount) override { bend = 2.f * (amount < -12.f ? -12.f : (amount > 12.f ? 12.f : amount)); }
	bool glides() const override { return true; }  // (lot1512 ondebasse) CANOPEE's GLIDE rides on the bend (up to two octaves)
	/// GEN and MUTATE of the sound (CANOPEE's GEN of SOUND calls them at the merge).
	void gen(uint32_t seed, int style) { e.gen(seed, style); }
	void mutate(uint32_t seed, float amount) { e.mutate(seed, amount); }
};

/// What makeHost() calls for E_CHOIR once registered (Hosts.hpp declares it).
inline std::unique_ptr<Host> makeChoirHost(int id) { return std::make_unique<ChoirHost>(id); }

}  // namespace canopee
