#pragma once
// (2026-11-19, réanalyse 3, melodie) DRONES — CANOPEE's 25th engine, of the
// house: the free reeds (HARMONIUM, ACCORDION, MELODICA, the SHRUTI box), the
// BAGPIPE's chanter and drones, and the drones of the voice (the DIDGEridoo,
// OVERTONE singing). Pure C++17, no Rack header (tests/test_r3_melodie.cpp).
// What was missing (SONS4/MANQUES.md: "harmonium, accordion, melodica, shruti
// box: ABSENT"; "didgeridoo, overtone singing, bagpipe drone: ABSENT"; the
// REED and DRONE VOX of the list), in one engine, as CHOIR is in one.
//
// THE SOUND. Each note is a little set of reeds (DronesDsp.hpp: drones::Pipe):
// MODEL the kind of reed (its bias, how hard it closes, the box around it),
// BRIGHT how hard it is blown, REEDS the registers (8' alone, + 16', + 4'),
// MUSETTE two more 8' reeds out of tune (the accordion's beating), DRONE an
// octave and a fourth under every note (the shruti's Sa and Pa, the pipes'
// drones), BODY the box's two resonances, TUNE +-1 semitone. The notes share
// the BELLOWS: PUMP how much the air comes and goes (each reversal of the
// bellows a dip), PUMP RT how often; pressure presses them (louder, harder).
// The MOUTH (didgeridoo, overtone singing): MOUTH how much of the sound goes
// through three formants on the VOWEL, MOTION the vowel moving by itself (MOT
// RATE), WHISTLE / HARMONIC the overtone singer's whistled harmonic, BREATH the
// air. FOLLOW = CHANT: the vowel is the one CHANT sings (core::VoiceBus, as
// CHOIR): a didgeridoo or a throat singer that says CHANT's syllables.
// ATTACK RELEASE the envelope of each note (a reed speaks a little flat).
//
// THE CANOPEE ENGINE. DronesHost is a canopee::Host as CHOIR's: its params its
// own, its first page the eight that shape it most, three Device pages
// (REEDS, MOUTH, BELLOWS). Eight notes, the oldest let go first. A few
// factory sounds (kFactory); GEN draws them (CANOPEE's DRAW: a factory sound,
// then its continuous settings moved), gen() / mutate() as CHOIR's.
//
// (2026-12-04, lot 0312, souffles) HURDY, the hurdy-gurdy (vielle a roue),
// MODEL's eighth, after the seven (a patch of before keeps its number):
//   THE CHANTERELLE, the melody string, rubbed by the rosined wheel: a digital
//   waveguide with a friction junction at the wheel, as BOWED's string (the
//   bowed string of McIntyre, Schumacher and Woodhouse, J. O. Smith's
//   waveguide; the wheel a bow that never turns back), the tangent (the key's
//   wooden flag) stopping it at the note. The cotton wound on it at the wheel
//   softens the friction (a gentler curve, a grain: BREATH). MUSETTE: the
//   second chanterelle, a few cents off (they are two, in unison). BRIGHT the
//   string's brightness, BODY the box.
//   THE DRONES (DRONE): the bourdon an octave under and the mouche an octave
//   and a fifth under (DronesDsp.hpp), rubbed by the same wheel.
//   THE TROMPETTE and its CHIEN (the dog): a drone string an octave under
//   whose bridge, the dog, stands loose on the soundboard, held down by a
//   peg (the tirant). When the wheel turns faster than the tirant holds, the
//   string's pull lifts the dog once a period and it slaps back on the board:
//   the rhythmic buzz the player strikes with the wrist (the coup de
//   poignet). CHIEN: how loose the dog stands (0: the trompette off). The
//   wheel speeds up with the pressure (aftertouch: the wheel's speed, the
//   string louder) and, for a moment, with a quick rise of the pressure or a
//   pad struck hard: the coup. PUMP / PUMP RT: the wheel's unevenness at the
//   crank's turn. [Fletcher & Rossing ch. 10 (bowed strings); the chien: the
//   buzzing bridges of Fletcher & Rossing ch. 9 and the tirant's practice.]
#include "Hosts.hpp"
#include "DronesDsp.hpp"
#include "Waveguide.hpp"
#include "../../core/VoiceBus.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace drones {

enum Param {
	P_MODEL, P_BRIGHT, P_REEDS, P_MUSETTE, P_BODY, P_DRONE, P_TUNE, P_LEVEL,
	P_MOUTH, P_VOWEL, P_WHISTLE, P_HARMONIC, P_MOTION, P_MOT_RATE, P_BREATH, P_FOLLOW,
	P_PUMP, P_PUMP_RATE, P_ATTACK, P_RELEASE,
	P_CHIEN,  // (lot 0312) the hurdy-gurdy's dog (after the others: a patch of before reads the same)
	P_COUNT
};
struct ParamDef {
	const char* name;  // <= 8 characters
	float lo, hi, def;
	bool stepped;
};
constexpr ParamDef kParams[P_COUNT] = {
	{"Model", 0.f, static_cast<float>(M_ALL - 1), 0.f, true},
	{"Bright", 0.f, 1.f, 0.5f, false},
	{"Reeds", 0.f, 1.f, 0.f, false},
	{"Musette", 0.f, 1.f, 0.f, false},
	{"Body", 0.f, 1.f, 0.5f, false},
	{"Drone", 0.f, 1.f, 0.f, false},
	{"Tune", -1.f, 1.f, 0.f, false},
	{"Level", 0.f, 1.f, 0.7f, false},
	{"Mouth", 0.f, 1.f, 0.f, false},
	{"Vowel", 0.f, 1.f, 0.f, false},
	{"Whistle", 0.f, 1.f, 0.f, false},
	{"Harmonic", 0.f, 1.f, 0.4f, false},
	{"Motion", 0.f, 1.f, 0.f, false},
	{"MotRate", 0.f, 1.f, 0.3f, false},
	{"Breath", 0.f, 1.f, 0.1f, false},
	{"Follow", 0.f, 1.f, 0.f, true},  // OFF | CHANT
	{"Pump", 0.f, 1.f, 0.15f, false},
	{"Pump Rt", 0.f, 1.f, 0.35f, false},
	{"Attack", 0.f, 1.f, 0.2f, false},
	{"Release", 0.f, 1.f, 0.3f, false},
	{"Chien", 0.f, 1.f, 0.f, false},
};

/// (lot 0312) The hurdy-gurdy of one note: two chanterelles rubbed by the
/// wheel (waveguides, a friction junction), the trompette and its dog.
struct Wheel {
	struct Str {
		phys::Line<512> bridge;   // wheel -> bridge -> wheel (the wheel near the bridge)
		phys::Line<4096> neck;    // wheel -> tangent -> wheel
		phys::Smooth lp;
		float lb = 10.f, ln = 100.f, db = 0.f, dn = 0.f, g = 0.99f;
		void clear() {
			bridge.clear();
			neck.clear();
			lp.reset();
		}
	};
	Str s[2];
	float trPh = 0.f, trInc = 0.f;  // the trompette's period
	float click = 0.f;              // the dog's slap, dying
	float coup = 0.f;               // the wheel's burst of speed (0..1)
	bool snap = true;
	Svf dog;                        // the board's ring under the dog
	void clear() {
		for (Str& x : s)
			x.clear();
		trPh = 0.f;
		click = coup = 0.f;
		snap = true;
		dog.reset();
	}
	/// The lengths for the chanterelles at `hz` (the second `cents` off).
	void tune(float hz, float cents, float bright, float sr, int block) {
		float mix = clampf((0.2f + 0.75f * (1.f - bright) * (1.f - bright)) * std::sqrt(sr / 48000.f), 0.f, 1.f);
		for (int k = 0; k < 2; k++) {
			Str& x = s[k];
			float f = clampf(hz * (k ? std::exp2(cents / 1200.f) : 1.f), 20.f, 0.2f * sr);
			if (x.lp.m != mix)
				x.lp.set(mix);
			float lpGain = x.lp.gain(kTwoPi * f / sr);
			float fs = f / sr;
			float loop = sr / f - phys::Smooth::kDelay + (fs > 0.008f ? 2.6f * (fs - 0.008f) : 0.f);
			loop = clampf(loop, 8.f, 4000.f);
			float tb = clampf(0.09f * loop, phys::Line<512>::kMin, phys::Line<512>::kMax);
			float tn = clampf(loop - tb, phys::Line<4096>::kMin, phys::Line<4096>::kMax);
			if (snap) {
				x.lb = tb;
				x.ln = tn;
				x.db = x.dn = 0.f;
			}
			else {
				x.db = (tb - x.lb) / static_cast<float>(block);
				x.dn = (tn - x.ln) / static_cast<float>(block);
			}
			float gTot = std::exp2(-9.965784f / (2.5f * f));  // T60 2.5 s
			x.g = clampf(gTot / lpGain, 0.f, 0.9995f);
		}
		snap = false;
		trInc = clampf(0.5f * hz / sr, 0.f, 0.45f);
		dog.set(2300.f, 3.5f, sr);
	}
	/// One string, rubbed at speed `vb` with the friction's `slope`.
	static float rub(Str& x, float vb, float slope, float grain) {
		x.lb += x.db;
		x.ln += x.dn;
		float nb = x.bridge.read(x.lb);
		float nn = x.neck.read(x.ln);
		float bridgeRefl = -x.g * nb, nutRefl = -nn;
		float sv = bridgeRefl + nutRefl;
		float nv = 0.f;
		if (vb > 1e-5f) {
			float dv = vb * (1.f + grain) - sv;
			float a = std::fabs(dv * slope + 0.001f) + 0.75f;
			a *= a;
			float fr = 1.f / (a * a);
			nv = dv * (fr > 1.f ? 1.f : fr);
		}
		x.neck.write(bridgeRefl + nv);
		x.bridge.write(x.lp.process(nutRefl + nv));
		return nb;
	}
	/// One sample: `speed` the wheel (0..1.5), `two` the second chanterelle's
	/// level, `chien` how loose the dog stands, `grain` the cotton's noise.
	float next(float env, float speed, float two, float chien, float grain, float& buzz) {
		float vb = env * (0.04f + 0.16f * speed);
		float slope = clampf(3.2f - 1.2f * speed, 1.2f, 3.2f);  // the cotton: a soft friction
		float y = rub(s[0], vb, slope, grain);
		if (two > 0.f)
			y = (y + two * rub(s[1], vb, slope, -grain)) / (1.f + 0.5f * two);
		buzz = 0.f;
		if (chien > 0.f) {
			// The trompette's string turns at the octave under (a saw: its Helmholtz
			// motion); past the tirant the dog lifts once a period and slaps.
			trPh += trInc;
			float thr = 0.95f - 0.65f * chien;
			float lift = clampf((speed - thr) / 0.15f, 0.f, 1.f) * env;
			if (trPh >= 1.f) {
				trPh -= 1.f;
				click += lift;
			}
			float saw = 2.f * trPh - 1.f;
			saw -= blep(trPh, trInc > 1e-6f ? trInc : 1e-6f);
			float slap = click;
			click *= 0.985f;  // ~1.4 ms: wood on wood, a bounce or two
			buzz = 0.2f * chien * env * saw * (0.3f + 0.7f * speed) + 5.f * dog.bp(slap) + 1.2f * slap;
		}
		if (!(std::fabs(y) < 50.f) || !(std::fabs(buzz) < 50.f)) {
			clear();
			y = buzz = 0.f;
		}
		return y;
	}
};

constexpr int kNotes = 8;

struct Note {
	int key = -1;
	bool gate = false;
	float vel = 1.f, env = 0.f, speak = 0.f;  // speak: the reed's flat start, in semitones
	float reedPh = 0.f, reedHz = 0.2f;         // (lot 26) this reed's own slow drift
	int stage = 0;  // 0 off, 1 attack, 2 held, 3 release
	uint32_t age = 0;
	Pipe pipe;
	Wheel wheel;  // (lot 0312) HURDY
	float bent = 0.f;             // (2026-12-25) HARMONICA: semitones under, by its own pressure
	float chiff = 0.f, chiffBp = 0.f, chiffLp = 0.f;  // ST ORGAN: the pipe's spit
};

struct Engine {
	float v[P_COUNT] = {};
	float sr = 48000.f;
	Note note[kNotes];
	ownpoly::AddedEnv<kNotes> own;  // (lot 19) Decay and Sustain, after the ATTACK
	uint32_t clock = 0, rng = 0x2545F491u, noise = 0x9E3779B9u;
	int slowCount = 0;
	float keptAt = -1.f, keptRel = -1.f, keptSr = 0.f, keptA = 0.f, keptR = 0.f, keptCoup = 0.f;  // (corr3) the exp() of process(), made again when a setting moves
	Svf body[2][2], mouth[2][3];
	float mouthAmp[3] = {1.f, 0.5f, 0.45f};
	float toneL = 0.f, toneR = 0.f, toneA = 0.5f;
	float pumpPhase = 0.f, pumpNow = 1.f, motPhase = 0.f;
	float airPh[2] = {0.f, 0.25f}, airNow = 0.f, airDepth = 1.f;  // (lot 26) the bellows' slow breath
	float vowelNow = 0.f;
	float sung = -1.f;    // the vowel CHANT sings (-1 none), set by the host
	float press = 0.f;    // pressure (0..1), set by the host
	const float* pressNote = nullptr;  // (2026-12-25) by key, set by the host: the harp's bent notes
	float bend = 0.f;     // semitones
	Voicing voicing;

	Engine() {
		for (int p = 0; p < P_COUNT; p++)
			v[p] = kParams[p].def;
	}
	void setSampleRate(float rate) { sr = rate > 1000.f ? rate : 48000.f; }
	float rnd() {
		rng = rng * 1664525u + 1013904223u;
		return static_cast<float>(rng >> 8) * (1.f / 16777216.f);
	}
	float white() {
		noise ^= noise << 13;
		noise ^= noise >> 17;
		noise ^= noise << 5;
		return static_cast<float>(noise) * (2.f / 4294967295.f) - 1.f;
	}
	int model() const { return static_cast<int>(clampf(std::round(v[P_MODEL]), 0.f, static_cast<float>(M_ALL - 1))); }
	float pressSlow = 0.f;  // (lot 0312) the pressure followed slowly: its quick rise is the coup

	void noteOn(int key, int velocity) {
		int at = -1;
		for (int i = 0; i < kNotes && at < 0; i++)
			if (note[i].key == key)
				at = i;
		for (int i = 0; i < kNotes && at < 0; i++)
			if (note[i].stage == 0)
				at = i;
		if (at < 0) {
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
		own.start(at, !fresh, static_cast<int>(2.f * (0.008f + 1.5f * v[P_ATTACK] * v[P_ATTACK]) * sr));  // (lot 19)
		n.key = key;
		n.gate = true;
		n.vel = clampf(static_cast<float>(velocity) / 127.f, 0.05f, 1.f);
		n.stage = 1;
		n.age = clock;
		if (fresh) {
			rng = rng * 1664525u + 1013904223u;
			voicing.model = model();
			n.reedPh = rnd();
			n.reedHz = 0.15f + 0.25f * rnd();
			n.wheel.clear();
			tuneNote(n);
			n.pipe.start(rng);
			n.bent = 0.f;
			n.chiffBp = n.chiffLp = 0.f;
			n.speak = model() == M_HURDY ? 0.f : -0.18f;  // a reed speaks a little flat, then settles
		}
		n.chiff = model() == M_STORGAN ? 0.35f + 0.65f * n.vel : 0.f;
		if (model() == M_HURDY)  // (lot 0312) a pad struck hard: a coup of the wheel
			n.wheel.coup = std::max(n.wheel.coup, n.vel * n.vel);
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
	void tuneNote(Note& n) {
		float hz = 261.63f * std::exp2((static_cast<float>(n.key - 60) + bend + v[P_TUNE] + n.speak + n.bent + 0.03f * airDepth * sin01(n.reedPh)) / 12.f);
		n.pipe.tune(hz, sr, voicing);
		if (voicing.model == M_HURDY)
			n.wheel.tune(hz, 3.f + 22.f * clampf(v[P_MUSETTE], 0.f, 1.f), clampf(v[P_BRIGHT], 0.f, 1.f), sr, 16);
	}
	/// Every 16 samples: the voicing, the bellows, the mouth, the pitches.
	void slow() {
		const int m = model();
		const ModelShape& s = kShape[m];
		const float dt = 16.f / sr;
		// The bellows: a stroke, a reversal (a dip), the next stroke.
		float rate = 0.12f + 1.2f * clampf(v[P_PUMP_RATE], 0.f, 1.f) * clampf(v[P_PUMP_RATE], 0.f, 1.f);
		pumpPhase += rate * dt;
		if (pumpPhase >= 1.f)
			pumpPhase -= 1.f;
		float stroke = std::fabs(sin01(pumpPhase));
		float depth = clampf(v[P_PUMP], 0.f, 1.f);
		float want = 1.f - depth * (0.75f * (1.f - stroke) * (1.f - stroke) * (1.f - stroke) + 0.12f * (1.f - stroke));
		pumpNow += (want - pumpNow) * 0.3f;
		// (lot 26) The arm is never even: a slow breath under the strokes, +-1 dB with a little of the
		// brightness, and each reed +-3 cents of its own. PUMP 0 takes it away.
		airPh[0] += 0.23f * dt, airPh[1] += 0.61f * dt;
		for (float& ph : airPh)
			ph -= ph >= 1.f ? 1.f : 0.f;
		airDepth = clampf(depth / 0.15f, 0.f, 1.f);
		airNow = airDepth * (0.6f * sin01(airPh[0]) + 0.4f * sin01(airPh[1]));
		for (Note& n : note) {
			n.reedPh += n.reedHz * dt;
			n.reedPh -= n.reedPh >= 1.f ? 1.f : 0.f;
		}
		voicing.model = m;
		voicing.bright = clampf(v[P_BRIGHT] + 0.08f * airNow, 0.f, 1.f);
		voicing.reeds = v[P_REEDS];
		voicing.musette = v[P_MUSETTE];
		voicing.drone = v[P_DRONE];
		voicing.whistle = v[P_WHISTLE];
		voicing.press = clampf(press + 0.5f * (pumpNow - 0.7f), 0.f, 1.f);
		// MOTION: the vowel and the whistled harmonic wander (two sines apart).
		float mr = 0.05f * std::pow(60.f, clampf(v[P_MOT_RATE], 0.f, 1.f));
		motPhase += mr * dt;
		if (motPhase >= 1.f)
			motPhase -= 1.f;
		float w = 0.6f * sin01(motPhase) + 0.4f * sin01(std::fmod(2.618f * motPhase, 1.f));
		float mot = clampf(v[P_MOTION], 0.f, 1.f);
		voicing.harmonic = clampf(v[P_HARMONIC] + 0.3f * mot * w, 0.f, 1.f);
		float base = v[P_FOLLOW] >= 0.5f && sung >= 0.f ? sung : v[P_VOWEL];
		vowelNow = clampf(base + 0.35f * mot * w, 0.f, 1.f);
		Vowel vw = vowelAt(vowelNow);
		for (int k = 0; k < 3; k++) {
			mouthAmp[k] += (vw.amp[k] - mouthAmp[k]) * 0.2f;
			for (int c = 0; c < 2; c++)
				mouth[c][k].set(vw.hz[k], 6.f + 3.f * static_cast<float>(k), sr);
		}
		for (int c = 0; c < 2; c++)
			for (int k = 0; k < 2; k++)
				body[c][k].set(s.bodyHz[k] * (c ? 1.03f : 1.f), s.bodyQ[k], sr);
		float fc = 900.f * std::exp2(4.f * clampf(s.tone + 0.5f * (v[P_BRIGHT] - 0.5f), 0.f, 1.f));
		toneA = 1.f - std::exp(-kTwoPi * clampf(fc, 200.f, 0.4f * sr) / sr);
		for (Note& n : note)
			if (n.stage != 0) {
				n.speak *= 0.93f;  // the flat start settles in ~25 ms
				// (2026-12-25) The bent note of a blues harp: past a third of the pressure the reed is
				// pulled down, two semitones at the most [Bahnson & Antaki 1998: down to a semitone
				// above the hole's other reed, one to three by the hole].
				float down = 0.f;
				if (m == M_HARMONICA && n.key >= 0 && n.key < 128) {
					const float pr = n.gate ? clampf(((pressNote ? pressNote[n.key] : press) - 0.35f) / 0.6f, 0.f, 1.f) : 0.f;
					down = -2.f * pr * pr * (3.f - 2.f * pr);
				}
				n.bent = m == M_HARMONICA ? n.bent + (down - n.bent) * (1.f - std::exp(-dt / 0.03f)) : 0.f;
				tuneNote(n);
			}
	}
	/// One sample: (l, r) in volts.
	void process(float& l, float& r) {
		clock++;
		if (--slowCount <= 0) {
			slowCount = 16;
			slow();
		}
		float att = 0.008f + 1.5f * v[P_ATTACK] * v[P_ATTACK];
		float rel = 0.02f + 3.f * v[P_RELEASE] * v[P_RELEASE];
		if (att != keptAt || rel != keptRel || sr != keptSr) {
			keptAt = att, keptRel = rel, keptSr = sr;
			keptA = std::exp(-1.f / (att * sr));
			keptR = std::exp(-1.f / (rel * sr));
			keptCoup = std::exp(-1.f / (0.07f * sr));
		}
		float aC = 1.f - keptA, rC = 1.f - keptR;
		float sl = 0.f, sr2 = 0.f, envSum = 0.f;
		// (lot 0312) HURDY: the wheel's speed (the pressure, the crank), the coup.
		const bool hurdy = model() == M_HURDY;
		float rise = 0.f, chien = 0.f, two = 0.f, grain = 0.f;
		if (hurdy) {
			rise = press - pressSlow;
			pressSlow += (press - pressSlow) * (1.f / (0.08f * sr));
			chien = clampf(v[P_CHIEN], 0.f, 1.f);
			two = clampf(4.f * v[P_MUSETTE], 0.f, 1.f);
			grain = 0.25f * clampf(v[P_BREATH], 0.f, 1.f) * white();
		}
		const float coupC = keptCoup;
		for (Note& n : note) {
			if (n.stage == 0)
				continue;
			if (n.stage == 1) {
				n.env += aC * (1.15f - n.env);
				if (n.env >= 1.f) {
					n.env = 1.f;
					n.stage = 2;
				}
			}
			else if (n.stage == 3) {
				n.env -= rC * n.env;
				if (n.env < 1e-4f) {
					n.env = 0.f;
					n.stage = 0;
					n.key = -1;
					n.pipe.reset();
					continue;
				}
			}
			float a, b;
			n.pipe.next(voicing, a, b);
			if (hurdy) {
				if (rise > 0.02f)
					n.wheel.coup = std::max(n.wheel.coup, clampf(6.f * (rise - 0.02f), 0.f, 1.f));
				n.wheel.coup *= coupC;
				float speed = clampf(0.45f + 0.5f * press + 0.6f * n.wheel.coup + 0.3f * (pumpNow - 1.f), 0.f, 1.5f);
				float buzz = 0.f;
				float y = 5.f * n.wheel.next(std::min(n.env, 1.f), speed, two, chien, grain, buzz);
				a += y + 5.f * buzz;
				b += y + 5.f * buzz;
			}
			if (n.chiff > 1e-4f) {  // (2026-12-25) the chiff: noise round the third partial, gone in ~40 ms [Fletcher & Rossing ch. 17]
				const float w = clampf(kTwoPi * 3.f * n.pipe.inc[R_8], 0.f, 0.9f);
				n.chiffBp += w * (white() - n.chiffLp - 0.35f * n.chiffBp);
				n.chiffLp += w * n.chiffBp;
				const float c = 0.5f * n.chiff * n.chiffBp;
				a += c;
				b += c;
				n.chiff *= 1.f - 1.f / (0.03f * sr);
			}
			float held = n.env;
			if (own.on)
				held *= own.next(static_cast<int>(&n - note));  // (lot 19)
			float g = held * (0.55f + 0.45f * n.vel);
			sl += g * a;
			sr2 += g * b;
			envSum += held;
		}
		float air = clampf(v[P_BREATH], 0.f, 1.f) * 0.25f * (envSum < 1.f ? envSum : 1.f);
		if (air > 0.f) {
			float n0 = white();
			sl += air * n0;
			sr2 += air * (0.6f * n0 + 0.4f * white());
		}
		float pump = pumpNow * (0.8f + 0.25f * press) * (1.f + 0.12f * airNow);
		sl *= pump;
		sr2 *= pump;
		float bd = clampf(v[P_BODY], 0.f, 1.f), mo = clampf(v[P_MOUTH], 0.f, 1.f);
		float in[2] = {sl, sr2}, out[2];
		for (int c = 0; c < 2; c++) {
			float x = in[c];
			float y = x + bd * (1.4f * body[c][0].bp(x) + 0.9f * body[c][1].bp(x));
			if (mo > 0.f) {
				float m = 0.f;
				for (int k = 0; k < 3; k++)
					m += mouthAmp[k] * mouth[c][k].bp(y);
				y = (1.f - mo) * y + mo * 4.f * m;  // the formants pass less: brought near
			}
			out[c] = y;
		}
		toneL += toneA * (out[0] - toneL);
		toneR += toneA * (out[1] - toneR);
		// The level of each model near the others' and CHOIR's (tests/test_r3_melodie.cpp: the
		// triad C3 E3 G3 of each factory sound within a few dB of -22.5 dB RMS, 10 V = 0 dB).
		static const float kModelGain[M_ALL] = {1.f, 1.f, 1.1f, 1.05f, 1.f, 1.f, 3.f, 0.56f, 1.f, 1.f};
		float level = 1.25f * kModelGain[model()] * clampf(v[P_LEVEL], 0.f, 1.f);
		l = level * toneL;
		r = level * toneR;
		// A soft ceiling at 10 V (the house's rule), no NaN out.
		l = std::isfinite(l) ? 10.f * softTanh(l * 0.1f) : 0.f;
		r = std::isfinite(r) ? 10.f * softTanh(r * 0.1f) : 0.f;
	}

	// --- GEN and MUTATE ----------------------------------------------------------------------
	enum Style { ST_HARMONIUM, ST_FOLK, ST_SHRUTI, ST_PIPES, ST_DIDGE, ST_THROAT, ST_HURDY, ST_HARP, ST_STREET, ST_COUNT };  // (lot 0312) HURDY last
	static const char* styleName(int s) {
		static const char* const n[ST_COUNT] = {"HARMONIUM", "FOLK", "SHRUTI", "PIPES", "DIDGE", "THROAT", "HURDY", "HARP", "STREET"};
		return n[s >= 0 && s < ST_COUNT ? s : 0];
	}
	/// A new sound in style `style` (seed `seed`).
	void gen(uint32_t seed, int style) {
		rng = seed * 2654435761u + 0x7F4A7C15u;
		auto in = [&](float a, float b) { return a + (b - a) * rnd(); };
		const float follow = v[P_FOLLOW], level = v[P_LEVEL], tune = v[P_TUNE];
		for (int p = 0; p < P_COUNT; p++)
			v[p] = kParams[p].def;
		v[P_FOLLOW] = follow;
		v[P_LEVEL] = level;
		v[P_TUNE] = tune;
		switch (style) {
			case ST_FOLK:  // an accordion or a melodica
				v[P_MODEL] = rnd() < 0.6f ? M_ACCORDION : M_MELODICA;
				v[P_MUSETTE] = v[P_MODEL] == M_ACCORDION ? in(0.3f, 0.9f) : in(0.f, 0.2f);
				v[P_REEDS] = in(0.f, 0.7f);
				v[P_BRIGHT] = in(0.4f, 0.8f);
				v[P_PUMP] = in(0.1f, 0.4f);
				v[P_BREATH] = v[P_MODEL] == M_MELODICA ? in(0.15f, 0.4f) : in(0.f, 0.15f);
				break;
			case ST_SHRUTI:  // a drone that breathes
				v[P_MODEL] = rnd() < 0.7f ? M_SHRUTI : M_HARMONIUM;
				v[P_DRONE] = in(0.55f, 1.f);
				v[P_BRIGHT] = in(0.2f, 0.5f);
				v[P_PUMP] = in(0.25f, 0.6f);
				v[P_PUMP_RATE] = in(0.1f, 0.35f);
				v[P_ATTACK] = in(0.4f, 0.75f);
				v[P_RELEASE] = in(0.5f, 0.85f);
				v[P_BODY] = in(0.5f, 0.9f);
				break;
			case ST_PIPES:
				v[P_MODEL] = M_BAGPIPE;
				v[P_DRONE] = in(0.5f, 0.9f);
				v[P_BRIGHT] = in(0.55f, 0.9f);
				v[P_PUMP] = in(0.f, 0.15f);
				v[P_ATTACK] = in(0.05f, 0.2f);
				v[P_BODY] = in(0.4f, 0.8f);
				break;
			case ST_DIDGE:
				v[P_MODEL] = M_DIDGE;
				v[P_MOUTH] = in(0.6f, 1.f);
				v[P_VOWEL] = in(0.4f, 1.f);
				v[P_MOTION] = in(0.3f, 0.8f);
				v[P_MOT_RATE] = in(0.2f, 0.6f);
				v[P_BREATH] = in(0.1f, 0.35f);
				v[P_BRIGHT] = in(0.3f, 0.7f);
				v[P_BODY] = in(0.5f, 1.f);
				v[P_PUMP] = in(0.f, 0.3f);
				v[P_PUMP_RATE] = in(0.3f, 0.7f);
				break;
			case ST_THROAT:
				v[P_MODEL] = M_OVERTONE;
				v[P_MOUTH] = in(0.4f, 0.8f);
				v[P_VOWEL] = in(0.f, 1.f);
				v[P_WHISTLE] = in(0.55f, 0.95f);
				v[P_HARMONIC] = in(0.1f, 0.8f);
				v[P_MOTION] = in(0.2f, 0.7f);
				v[P_MOT_RATE] = in(0.15f, 0.5f);
				v[P_ATTACK] = in(0.2f, 0.5f);
				v[P_RELEASE] = in(0.3f, 0.6f);
				break;
			case ST_HURDY:  // (lot 0312) the wheel, the drones, the dog
				v[P_MODEL] = M_HURDY;
				v[P_DRONE] = in(0.3f, 0.8f);
				v[P_MUSETTE] = in(0.f, 0.5f);
				v[P_BRIGHT] = in(0.35f, 0.75f);
				v[P_BODY] = in(0.4f, 0.8f);
				v[P_BREATH] = in(0.05f, 0.3f);
				v[P_PUMP] = in(0.f, 0.25f);
				v[P_PUMP_RATE] = in(0.3f, 0.7f);
				v[P_ATTACK] = in(0.05f, 0.25f);
				v[P_RELEASE] = in(0.1f, 0.35f);
				v[P_CHIEN] = in(0.3f, 0.9f);
				break;
			case ST_HARP:  // (2026-12-25) the blues harp, the hands moving round it
				v[P_MODEL] = M_HARMONICA;
				v[P_BRIGHT] = in(0.45f, 0.85f);
				v[P_MOUTH] = in(0.1f, 0.55f);
				v[P_VOWEL] = in(0.f, 0.8f);
				v[P_MOTION] = in(0.f, 0.6f);
				v[P_MOT_RATE] = in(0.4f, 0.9f);
				v[P_BREATH] = in(0.1f, 0.35f);
				v[P_ATTACK] = in(0.05f, 0.2f);
				v[P_RELEASE] = in(0.08f, 0.25f);
				v[P_PUMP] = in(0.f, 0.2f);
				break;
			case ST_STREET:  // the pipes of the street, their unsteady wind
				v[P_MODEL] = M_STORGAN;
				v[P_BRIGHT] = in(0.3f, 0.8f);
				v[P_REEDS] = in(0.f, 1.f);
				v[P_MUSETTE] = in(0.1f, 0.6f);
				v[P_PUMP] = in(0.1f, 0.45f);
				v[P_PUMP_RATE] = in(0.6f, 1.f);
				v[P_BREATH] = in(0.05f, 0.25f);
				v[P_ATTACK] = in(0.03f, 0.12f);
				v[P_RELEASE] = in(0.05f, 0.2f);
				break;
			default:  // HARMONIUM: the registers, a little beating
				v[P_MODEL] = M_HARMONIUM;
				v[P_REEDS] = in(0.f, 1.f);
				v[P_MUSETTE] = in(0.f, 0.35f);
				v[P_BRIGHT] = in(0.3f, 0.7f);
				v[P_PUMP] = in(0.05f, 0.3f);
				v[P_BODY] = in(0.3f, 0.8f);
				break;
		}
	}
	/// MUTATE: each continuous param moved up to `amount` of its travel; the
	/// MODEL, FOLLOW, LEVEL and TUNE stay (the sound stays the same instrument).
	void mutate(uint32_t seed, float amount) {
		rng = seed * 2246822519u + 0x165667B1u;
		amount = clampf(amount, 0.f, 1.f);
		for (int p = 0; p < P_COUNT; p++) {
			if (p == P_MODEL || p == P_FOLLOW || p == P_LEVEL || p == P_TUNE)
				continue;
			const ParamDef& d = kParams[p];
			float r = 2.f * rnd() - 1.f;
			v[p] = clampf(v[p] + r * amount * 0.35f * (d.hi - d.lo), d.lo, d.hi);
		}
	}
};

/// The factory sounds: a few (GEN and MUTATE make the others).
struct Factory {
	const char* name;
	int model;
	float bright, reeds, musette, body, drone, mouth, vowel, whistle, harmonic, motion, breath, pump, attack, release;
	float chien;  // (lot 0312) HURDY's dog (0 for the eight before)
};
constexpr int kFactoryCount = 13;
constexpr Factory kFactory[kFactoryCount] = {
	{"Harmonium", M_HARMONIUM, 0.5f, 0.55f, 0.1f, 0.6f, 0.f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.08f, 0.15f, 0.2f, 0.3f, 0.f},
	{"Indian Harmonium", M_HARMONIUM, 0.6f, 1.f, 0.25f, 0.5f, 0.f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.1f, 0.3f, 0.12f, 0.25f, 0.f},
	{"Musette Accordion", M_ACCORDION, 0.6f, 0.3f, 0.75f, 0.5f, 0.f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.05f, 0.25f, 0.1f, 0.2f, 0.f},
	{"Melodica", M_MELODICA, 0.55f, 0.f, 0.05f, 0.4f, 0.f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.3f, 0.05f, 0.08f, 0.15f, 0.f},
	{"Shruti Box", M_SHRUTI, 0.35f, 0.2f, 0.f, 0.8f, 0.85f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.12f, 0.45f, 0.6f, 0.7f, 0.f},
	{"Highland Pipes", M_BAGPIPE, 0.75f, 0.f, 0.f, 0.6f, 0.7f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.05f, 0.f, 0.1f, 0.15f, 0.f},
	{"Didgeridoo", M_DIDGE, 0.5f, 0.f, 0.f, 0.8f, 0.f, 0.85f, 0.7f, 0.f, 0.4f, 0.55f, 0.2f, 0.15f, 0.15f, 0.3f, 0.f},
	{"Throat Song", M_OVERTONE, 0.5f, 0.f, 0.f, 0.4f, 0.f, 0.6f, 0.4f, 0.8f, 0.45f, 0.45f, 0.05f, 0.f, 0.3f, 0.45f, 0.f},
	// (lot 0312) the hurdy-gurdy: the dog loose only to the coups / loose
	{"Hurdy-Gurdy", M_HURDY, 0.55f, 0.f, 0.25f, 0.6f, 0.55f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.12f, 0.08f, 0.1f, 0.2f, 0.35f},
	{"Vielle Trompette", M_HURDY, 0.65f, 0.f, 0.3f, 0.6f, 0.7f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.1f, 0.1f, 0.08f, 0.15f, 0.8f},
	// (2026-12-25) the blues harp, open then in the hands; the street organ
	{"Blues Harp", M_HARMONICA, 0.6f, 0.f, 0.f, 0.5f, 0.f, 0.2f, 0.f, 0.f, 0.4f, 0.f, 0.2f, 0.05f, 0.08f, 0.12f, 0.f},
	{"Cupped Harp", M_HARMONICA, 0.75f, 0.f, 0.08f, 0.6f, 0.f, 0.6f, 0.45f, 0.f, 0.4f, 0.7f, 0.25f, 0.05f, 0.1f, 0.15f, 0.f},
	{"Street Organ", M_STORGAN, 0.55f, 0.7f, 0.35f, 0.5f, 0.f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.12f, 0.25f, 0.06f, 0.1f, 0.f},
};

inline void loadFactory(Engine& e, int i) {
	if (i < 0 || i >= kFactoryCount)
		return;
	const Factory& f = kFactory[i];
	const float follow = e.v[P_FOLLOW], tune = e.v[P_TUNE];
	for (int p = 0; p < P_COUNT; p++)
		e.v[p] = kParams[p].def;
	e.v[P_FOLLOW] = follow;
	e.v[P_TUNE] = tune;
	e.v[P_MODEL] = static_cast<float>(f.model);
	e.v[P_BRIGHT] = f.bright;
	e.v[P_REEDS] = f.reeds;
	e.v[P_MUSETTE] = f.musette;
	e.v[P_BODY] = f.body;
	e.v[P_DRONE] = f.drone;
	e.v[P_MOUTH] = f.mouth;
	e.v[P_VOWEL] = f.vowel;
	e.v[P_WHISTLE] = f.whistle;
	e.v[P_HARMONIC] = f.harmonic;
	e.v[P_MOTION] = f.motion;
	e.v[P_BREATH] = f.breath;
	e.v[P_PUMP] = f.pump;
	e.v[P_ATTACK] = f.attack;
	e.v[P_RELEASE] = f.release;
	e.v[P_CHIEN] = f.chien;
}

}  // namespace drones

namespace canopee {

/// DRONES as a CANOPEE engine (no surface: its params are its own).
struct DronesHost : Host {
	drones::Engine e;
	static constexpr int kFirstPage[push::kEncoders] = {drones::P_MODEL, drones::P_BRIGHT, drones::P_REEDS, drones::P_MUSETTE,
	                                                    drones::P_DRONE, drones::P_PUMP, drones::P_WHISTLE, drones::P_LEVEL};
	core::DevicePage pageData[3];
	core::DeviceMap map;
	float pressNow = 0.f;
	bool followed = false;

	explicit DronesHost(int id) {
		engine = id;
		count = drones::P_COUNT;
		knobCount = drones::P_COUNT;
		knob = e.v;
		for (int i = 0; i < drones::P_COUNT; i++) {
			const drones::ParamDef& d = drones::kParams[i];
			range(i, d.lo, d.hi, PF_SOUND | (d.stepped ? PF_STEPPED : 0));
		}
		using core::DeviceControl;
		pageData[0] = {"REEDS",
		               {DeviceControl{drones::P_MODEL, "Model", core::DEV_SWITCH, drones::kModelSteps},
		                DeviceControl{drones::P_BRIGHT, "Bright", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_REEDS, "Reeds", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_MUSETTE, "Musette", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_BODY, "Body", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_DRONE, "Drone", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_TUNE, "Tune", core::DEV_BIPOLAR, nullptr},
		                DeviceControl{drones::P_LEVEL, "Level", core::DEV_PERCENT, nullptr}}};
		pageData[1] = {"MOUTH",
		               {DeviceControl{drones::P_MOUTH, "Mouth", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_VOWEL, "Vowel", core::DEV_DIAL, nullptr},
		                DeviceControl{drones::P_WHISTLE, "Whistle", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_HARMONIC, "Harmonic", core::DEV_DIAL, nullptr},
		                DeviceControl{drones::P_MOTION, "Motion", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_MOT_RATE, "MotRate", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_BREATH, "Breath", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_FOLLOW, "Follow", core::DEV_SWITCH, "OFF|CHANT"}}};
		pageData[2] = {"BELLOWS",
		               {DeviceControl{drones::P_PUMP, "Pump", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_PUMP_RATE, "Pump Rt", core::DEV_PERCENT, nullptr},
		                DeviceControl{drones::P_ATTACK, "Attack", core::DEV_DIAL, nullptr},
		                DeviceControl{drones::P_RELEASE, "Release", core::DEV_DIAL, nullptr},
		                DeviceControl{drones::P_CHIEN, "Chien", core::DEV_PERCENT, nullptr},  // (lot 0312) HURDY's dog
		                core::kDeviceNone, core::kDeviceNone, core::kDeviceNone}};
		map.pages = pageData;
		map.count = 3;
	}
	const core::DeviceMap& pages() const override { return map; }
	int firstParam(int encoder) const override { return encoder >= 0 && encoder < push::kEncoders ? kFirstPage[encoder] : -1; }
	static float clampSafe(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
	void valueText(int id, char* out, size_t size) const {
		float x = get(id);
		if (id == drones::P_MODEL)
			std::snprintf(out, size, "%s", drones::kModelNames[static_cast<int>(drones::clampf(std::round(x), 0.f, drones::M_ALL - 1.f))]);
		else if (id == drones::P_TUNE)
			std::snprintf(out, size, "%+dc", static_cast<int>(std::lround(x * 100.f)));
		else if (id == drones::P_FOLLOW)
			std::snprintf(out, size, "%s", x >= 0.5f ? "CHANT" : "OFF");
		else if (id == drones::P_HARMONIC)
			std::snprintf(out, size, "H%d", static_cast<int>(std::lround(4.f + 12.f * clampSafe(x))));
		else if (id == drones::P_VOWEL) {
			static const char* const kV[drones::kVowels] = {"A", "E", "I", "O", "U", "M"};
			float vw = followed && e.v[drones::P_FOLLOW] >= 0.5f ? e.vowelNow : x;
			std::snprintf(out, size, "%s", kV[static_cast<int>(std::lround(clampSafe(vw) * (drones::kVowels - 1)))]);
		}
		else
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(norm(id) * 100.f)));
	}
	void event(const push::PushEvent& ev, const Context& c) override {
		if (ev.type == push::PushEvent::Type::Strip) {  // (corr3) Shift + strip = the bender (it did nothing)
			bendSet(0.5f * canopee::stripBendSemis(ev.strip));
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
			cv.setColumn(1, i, drones::kParams[kFirstPage[i]].name);
			cv.setColumn(2, i, b);
		}
	}
	void legend(core::Legend& l, bool shift, const Context&) const override {
		l.setHint(shift ? "SHIFT = fine"
		                : e.model() == drones::M_HURDY ? "HURDY  press = the wheel, push quick = the coup  CHIEN (BELLOWS)"
		                                               : "MODEL reed..voice  DRONE = Sa+Pa under  PUMP = the bellows");
		if (!shift && e.model() == drones::M_HARMONICA)
			l.setHint("HARMONICA  press past a third = the bent note  MOUTH + MOTION = the hands");
	}
	void envRun(int samples) { envHand(e.own, envOf(ENV_DECAY), sampleRate, samples); }  // (lot 19) the added Decay and Sustain
	void noteOn(int n, int velocity) override {
		envRun(0);
		e.noteOn(n, velocity);
	}
	void noteOff(int n) override { e.noteOff(n); }
	void releaseNotes() override { e.allOff(); }
	int gated() const override { return e.gated(); }
	void setSampleRate(float sr) override {
		sampleRate = sr;
		e.setSampleRate(sr);
	}
	void process(const Context&, const Pressure& p, float& l, float& r) override {
		if ((e.clock & 31u) == 0) {
			float s = 0.f;
			bool gate = false;
			core::VoiceBus& bus = core::VoiceBus::get();
			followed = bus.sung(bus.frame(), s, &gate);
			e.sung = followed ? s : -1.f;
			envRun(32);
		}
		pressNow += 0.002f * (p.most - pressNow);
		e.press = clampSafe(pressNow);
		e.pressNote = p.note;
		e.process(l, r);
	}
	int presets() const override { return drones::kFactoryCount; }
	void presetName(int i, char* buf, size_t size) const override {
		std::snprintf(buf, size, "%s", i >= 0 && i < drones::kFactoryCount ? drones::kFactory[i].name : "");
	}
	void loadPreset(int i) override { drones::loadFactory(e, i); }
	const char* pressureWhat() const override {
		return e.model() == drones::M_HURDY ? "the wheel: faster, a quick push = a coup (the dog)"
		       : e.model() == drones::M_HARMONICA ? "louder, then its own note bends down (2 semitones)"
		                                          : "the bellows: louder, harder, all notes";
	}
	void bendSet(float amount) override { e.bend = 2.f * (amount < -12.f ? -12.f : (amount > 12.f ? 12.f : amount)); }
	bool glides() const override { return true; }  // (lot1512 ondebasse) CANOPEE's GLIDE rides on the bend (up to two octaves)
	void gen(uint32_t seed, int style) { e.gen(seed, style); }
	void mutate(uint32_t seed, float amount) { e.mutate(seed, amount); }
};

inline std::unique_ptr<Host> makeDronesHost(int id) { return std::make_unique<DronesHost>(id); }

}  // namespace canopee
