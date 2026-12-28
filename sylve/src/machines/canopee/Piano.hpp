#pragma once
// CANOPÉE — PIANO, its acoustic piano (2026-11-18, lot SONS4, cordes). Pure
// C++17, no Rack header, nothing allocated after construction. Its host is in
// CordesHosts.hpp.
//
// Each key is one to three strings (one in the deep bass, two in the tenor,
// three from E3 up, as on the instrument), each a waveguide (CordesDsp.hpp):
//   - THE HAMMER. Its felt is a spring that stiffens as it is pressed: a
//     harder blow is shorter and peakier, so brighter [Askenfelt, "Five
//     lectures on the acoustics of the piano"; Hall, "Piano string excitation"].
//     It is drawn as the force it gives, a pulse sin^p of 0.5 to 15 ms
//     (longer in the bass, where the hammers are heavier; shorter and peakier
//     with velocity and HARDNESS), injected into the strings through the
//     comb of the striking point (1/8 of the string: the eighth partial and
//     its multiples are weak, as on a real piano).
//   - THE STRINGS of a key are tuned a few cents apart (DETUNE): they beat,
//     and their two decays (each string its own) make the two slopes of a
//     piano note, the prompt sound and the aftersound [Weinreich, "Coupled
//     piano strings"]. Their stiffness stretches their partials: B grows from
//     2e-4 in the bass to some 6e-3 at the top [Fletcher, "Normal vibration
//     frequencies of a stiff piano string"] (STRETCH scales it, an upright
//     doubles it), drawn with four allpasses whose coefficient is solved, key
//     by key, so that a partial near 1.2 kHz (the tenth at most) lands where B puts it.
//   - THE DAMPERS: a key let go is damped (RELEASE), unless the pedal holds
//     it (PEDAL, continuous: half-pedalling damps half); the top keys (from
//     G6 up) have none, as on the instrument. The felt touching the strings is
//     heard (NOISE), as the hammer's thump and the key's bottom are.
//   - THE PEDAL lifts every damper: the open strings ring along with what is
//     played (RESONANCE: twelve open strings, one per pitch class, two octaves
//     under the middle, SympBank).
//   - THE SOUNDBOARD AND THE LID: a few resonances of the board (a grand's or
//     an upright's), the lid (LID: closed = darker), a short diffusion of the
//     board in stereo, the keys spread from left (bass) to right (WIDTH).
//   - FELT: the felt strip of the "piano feutré" between hammers and strings:
//     longer, softer blows, the treble muffled, the action's noise close.
//   - PREPARE: a bolt or a rubber on the strings (Cage): the waveguide gets
//     an allpass comb at PREP POS of its length, the partials come out
//     inharmonic, with more damping.
//
// tests/test_sons4_cordes.cpp: in tune over the keyboard, the stretch, the
// two decays, the levels against the other engines, the processor.
#include "CordesDsp.hpp"
#include "AddedEnv.hpp"  // (lot 19)

namespace canopee {
namespace cordes {
namespace piano {

enum Param {
	PP_MODEL,      // GRAND | UPRIGHT
	PP_HARDNESS,   // the hammers' felt
	PP_VELOCITY,   // velocity sensitivity
	PP_DETUNE,     // the strings of a key apart
	PP_STRETCH,    // the stiffness of the strings
	PP_DECAY,      // how long the strings ring
	PP_RELEASE,    // the dampers
	PP_TONE,       // the losses of the high partials
	PP_LID,        // closed .. open
	PP_FELT,       // the felt strip
	PP_PREPARE,    // bolts and rubbers
	PP_PREPPOS,    // where they sit
	PP_PEDAL,      // the sustain pedal, 0 up .. 1 down
	PP_PRESSPED,   // OFF | PEDAL: the pressure presses the pedal
	PP_RESONANCE,  // the open strings, pedal down
	PP_NOISE,      // the mechanism heard
	PP_WIDTH,      // the keys spread in stereo
	PP_TUNE,       // +-50 cents
	PP_LEVEL,      // volume
	PP_COUNT
};
enum Model { M_GRAND, M_UPRIGHT, M_COUNT };

constexpr int kVoices = 16;
constexpr int kLowest = 21, kHighest = 108;
constexpr int kExcRoom = 2048;
constexpr int kFirstUndamped = 91;  // G6: no damper from here up

struct Voice {
	int note = -1;
	bool on = false;      // sounding
	bool key = false;     // its key down
	int strings = 1;
	StringLoop s[3];
	float detune[3] = {};  // semitones of each string
	float t60[3] = {};
	float gOpen[3] = {}, gDamp[3] = {}, gNow[3] = {}, gWant[3] = {};
	std::vector<float> exc;
	int excLen = 0, excPos = 0;
	float vel = 0.f;
	float panL = 0.7f, panR = 0.7f;
	float gain = 1.f;
	// The mechanism: the hammer's thump and the damper's felt (noise bursts).
	float thump = 0.f, thumpDecay = 0.f, thumpLp = 0.f, thumpBp = 0.f, thumpBp2 = 0.f;
	float damperNoise = 0.f;
	bool damped = false;
	bool forced = false;  // ALL OFF: its dampers down whatever the pedal
	Quiet quiet;
	uint32_t age = 0;
	// A voice taken for another note: faded out first (no click), then struck.
	int fade = 0;
	int nextNote = -1;
	float nextVel = 0.f;
	float tunedBend = 0.f;
	int made = -1, rev = 0;  // (corr3) its instrument, the settings it was tuned with
	float disp[3] = {}, dispF[3] = {}, dispB[3] = {};  // (corr3) the dispersion found, and for what
};

struct Engine {
	float p[PP_COUNT] = {};
	float sr = 48000.f;
	float pressure = 0.f;
	float bendSemis = 0.f;
	Voice v[kVoices];
	ownpoly::VoiceMod vm;  // (parnote) each string its pitch, its loudness
	ownpoly::AddedEnv<kVoices> own;  // (lot 19) Attack and Sustain
	float ownSemis(const Voice& x) const { return vm.noteMask ? vm.semis(static_cast<int>(&x - v)) : 0.f; }
	uint32_t clock = 0;
	Rng rng;
	SympBank symp;
	Diffuser diff;
	Body board[2];
	float lidL = 0.f, lidR = 0.f;
	float sympGain = 0.f;
	int ctl = 0;
	float heard[3] = {};  // (corr3) Tone, Decay, Release, as the strings have them
	int heardWait = 0, rev = 0;
	int lastModel = -1;
	float lastLid = -1.f;

	Engine() {
		p[PP_MODEL] = 0.f;
		p[PP_HARDNESS] = 0.5f;
		p[PP_VELOCITY] = 0.75f;
		p[PP_DETUNE] = 0.25f;
		p[PP_STRETCH] = 0.5f;
		p[PP_DECAY] = 0.5f;
		p[PP_RELEASE] = 0.35f;
		p[PP_TONE] = 0.55f;
		p[PP_LID] = 0.7f;
		p[PP_FELT] = 0.f;
		p[PP_PREPARE] = 0.f;
		p[PP_PREPPOS] = 0.3f;
		p[PP_PEDAL] = 0.f;
		p[PP_PRESSPED] = 0.f;
		p[PP_RESONANCE] = 0.4f;
		p[PP_NOISE] = 0.4f;
		p[PP_WIDTH] = 0.6f;
		p[PP_TUNE] = 0.5f;
		p[PP_LEVEL] = 1.f;
		for (Voice& x : v) {
			// Room for the lowest string at 96 kHz (A0: 3491 samples) and its bend.
			x.s[0].make(4096, 2048);
			x.s[1].make(2048, 1024);
			x.s[2].make(1024, 512);
			x.exc.assign(kExcRoom, 0.f);
		}
		symp.make(96000.f);
		diff.make(96000.f);
		setSampleRate(48000.f);
	}

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		symp.sr = sr;
		for (int i = 0; i < SympBank::kMax; i++)
			symp.pitch[i] = -1.f;
		lastModel = -1;
		allQuiet();
	}
	void allQuiet() {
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
		diff.clear();
		board[0].clear();
		board[1].clear();
	}
	int model() const {
		int m = static_cast<int>(p[PP_MODEL] + 0.5f);
		return m < 0 ? 0 : (m >= M_COUNT ? M_COUNT - 1 : m);
	}
	float pedal() const {
		float ped = clamp01(p[PP_PEDAL]);
		if (p[PP_PRESSPED] >= 0.5f && pressure > ped)
			ped = pressure;
		return ped;
	}

	// --- the shared stages: the board, the lid, the open strings -------------------------------
	void setupShared() {
		int m = model();
		if (m != lastModel) {
			lastModel = m;
			if (m == M_GRAND) {
				// A grand's board: a full low end, a gentle presence (est., after the
				// board's mobility peaks of Conklin, "Design and tone in the mechanoacoustic piano").
				for (int k = 0; k < 2; k++) {
					board[k].count = 3;
					board[k].p[0].set(k ? 95.f : 88.f, 1.1f, 2.5f, sr);
					board[k].p[1].set(k ? 240.f : 225.f, 1.4f, 1.5f, sr);
					board[k].p[2].set(k ? 2900.f : 3100.f, 0.9f, 1.5f, sr);
				}
				diff.setRate(sr, 1.f);
			}
			else {
				// An upright: a box against a wall, less bass, a boxy middle.
				for (int k = 0; k < 2; k++) {
					board[k].count = 4;
					board[k].p[0].set(70.f, 0.8f, -3.f, sr);
					board[k].p[1].set(k ? 190.f : 175.f, 1.6f, 3.5f, sr);
					board[k].p[2].set(k ? 1150.f : 1050.f, 1.3f, 3.f, sr);
					board[k].p[3].set(4200.f, 0.8f, -2.f, sr);
				}
				diff.setRate(sr, 0.6f);
			}
			// The open strings: one per pitch class, C2 .. B2.
			for (int i = 0; i < 12; i++)
				symp.tune(i, 36.f + static_cast<float>(i), m == M_GRAND ? 7.f : 4.5f);
			symp.count = 12;
		}
	}

	// --- a key -------------------------------------------------------------------------------------
	/// B, the stiffness of a string of this key (Fletcher; est. curve).
	float stiffness(int note) const {
		float b = note >= 48 ? 2e-4f * std::exp2(static_cast<float>(note - 48) / 12.f) : 2e-4f + 1.2e-4f * static_cast<float>(48 - note) / 27.f;
		if (model() == M_UPRIGHT)
			b *= note < 48 ? 2.6f : 1.8f;
		float st = clamp01(p[PP_STRETCH]);
		return b * (st * st * 4.f);  // 0.5 = the instrument's
	}
	/// The decay of a string of this key, seconds (est., after measured grand
	/// pianos: some 20 s at A0, 9 s at C4, half a second at C8).
	float decayOf(int note) const {
		static const float kT60[8] = {20.f, 16.f, 13.f, 9.f, 5.5f, 3.f, 1.2f, 0.45f};  // A0 C2 C3 C4 C5 C6 C7 C8
		float t;
		if (note < 36)
			t = lerpf(kT60[0], kT60[1], static_cast<float>(note - 21) / 15.f);
		else
			t = tableAt(kT60 + 1, 7, static_cast<float>(note - 36) / 12.f);
		float d = clamp01(p[PP_DECAY]);
		t *= 0.25f + 1.5f * d * d + 0.5f * d;  // 0.5 = the instrument's
		if (model() == M_UPRIGHT)
			t *= 0.65f;
		t *= 1.f - 0.55f * clamp01(p[PP_PREPARE]);
		return t < 0.08f ? 0.08f : t;
	}
	/// The dispersion coefficient that puts the partial near 1.2 kHz (the tenth at most) where B puts it.
	float dispersionFor(float f0, float b) const {
		if (b < 1e-6f)
			return 0.f;
		int nRef = static_cast<int>(1200.f / f0);
		if (nRef < 2)
			nRef = 2;
		if (nRef > 10)
			nRef = 10;
		float fn = static_cast<float>(nRef) * f0 * std::sqrt((1.f + b * nRef * nRef) / (1.f + b));
		if (fn > 0.42f * sr)
			return 0.f;
		float w0 = kTwoPi * f0 / sr, wn = kTwoPi * fn / sr;
		float period = sr / f0;
		float want = period * (1.f - static_cast<float>(nRef) * f0 / fn);  // the delay the partial must lose
		float lo = -0.95f, hi = 0.f;
		for (int it = 0; it < 24; it++) {
			float a = 0.5f * (lo + hi);
			float got = 4.f * (allpassDelay(a, w0) - allpassDelay(a, wn));
			if (got > want)
				lo = a;
			else
				hi = a;
		}
		return 0.5f * (lo + hi);
	}
	void tuneVoice(Voice& x, float bend) {
		int note = x.note;
		float tune = (clamp01(p[PP_TUNE]) - 0.5f);  // +-50 cents
		float tone = clamp01(p[PP_TONE]);
		float felt = clamp01(p[PP_FELT]);
		float prep = clamp01(p[PP_PREPARE]);
		float b = stiffness(note);
		float t60 = decayOf(note);
		// The high partials: T60 at fh as a share of the fundamental's.
		float share = (0.04f + 0.42f * tone * tone + 0.1f * tone) * (1.f - 0.65f * felt) * (1.f - 0.5f * prep);
		static const int kRoom[3] = {4096, 2048, 1024};
		static const int kPrep[3] = {2048, 1024, 512};
		for (int k = 0; k < x.strings; k++) {
			float pitch = static_cast<float>(note) + tune + bend + x.detune[k];
			float f0 = noteHz(pitch);
			if (x.dispF[k] != f0 || x.dispB[k] != b) {
				x.disp[k] = dispersionFor(f0, b);
				x.dispF[k] = f0;
				x.dispB[k] = b;
			}
			const float disp = x.disp[k];
			float tk = t60 * x.t60[k];
			StringTune st = tuneString(f0, sr, tk, tk * share, 3000.f, disp, 4, prep * 0.82f, 0.08f + 0.42f * clamp01(p[PP_PREPPOS]),
			                           kRoom[k], kPrep[k] - 2);
			x.s[k].t = st;
			x.gOpen[k] = st.g;
			// The damper: some 0.05 .. 1.2 s.
			float rel = clamp01(p[PP_RELEASE]);
			float tr = 0.05f + 1.15f * rel * rel;
			float gd = std::pow(10.f, -3.f / (tr * f0));
			x.gDamp[k] = gd < st.g ? gd : st.g;
		}
		x.tunedBend = bend;
		x.rev = rev;
	}
	/// The hammer's blow into the voice's excitation (the pulse and the comb of the striking point).
	void strike(Voice& x, float vel) {
		int note = x.note;
		float hard = clamp01(p[PP_HARDNESS]);
		float felt = clamp01(p[PP_FELT]);
		float vs = clamp01(p[PP_VELOCITY]);
		float vv = (1.f - vs) * 0.7f + vs * vel;  // the velocity as it plays
		if (model() == M_UPRIGHT)
			hard = clamp01(hard + 0.1f);
		// The contact: heavier hammers in the bass, shorter as the blow is harder.
		float baseMs = 4.f * std::exp2(-static_cast<float>(note - 21) / 20.f);
		float fv = 1.65f - 1.15f * std::pow(vv, 0.8f) * (0.45f + 0.55f * hard);
		float ms = baseMs * fv * (1.f + 3.f * felt);
		ms = clampf(ms, 0.12f, 15.f);
		int len = static_cast<int>(ms * 0.001f * sr);
		// In the treble the contact lasts most of a period (a light hammer on a
		// short string): never a spike much shorter than the period up there.
		float period0 = sr / noteHz(static_cast<float>(note));
		float floorShare = clampf(static_cast<float>(note - 60) / 40.f, 0.12f, 0.7f);
		if (static_cast<float>(len) < floorShare * period0)
			len = static_cast<int>(floorShare * period0);
		if (len < 3)
			len = 3;
		float shape = 1.f + 3.f * vv * hard * (1.f - felt);  // the peak sharpens with the blow
		// The striking point: 1/8 of the speaking length.
		float period = sr / noteHz(static_cast<float>(note));
		int at = static_cast<int>(period / 8.3f);
		if (at < 1)
			at = 1;
		if (len + at > kExcRoom - 1)
			len = kExcRoom - 1 - at;
		// The loudness: pp .. ff some 34 dB (est.), the force's area kept from key to key.
		float amp = std::pow(vv, 1.7f);
		float sum = 0.f;
		float* e = x.exc.data();
		for (int i = 0; i < len; i++) {
			float s = std::sin(kPi * (static_cast<float>(i) + 0.5f) / static_cast<float>(len));
			e[i] = std::pow(s, shape);
			sum += e[i];
		}
		float norm = amp * (24.f / (sum > 1e-3f ? sum : 1e-3f)) * std::sqrt(static_cast<float>(len) / (0.001f * sr));
		for (int i = 0; i < len; i++)
			e[i] *= norm;
		for (int i = len; i < len + at; i++)
			e[i] = 0.f;
		// The comb: the reflection from the near end comes back inverted.
		for (int i = len + at - 1; i >= at; i--)
			e[i] -= e[i - at];
		x.excLen = len + at;
		x.excPos = 0;
		// The mechanism: the thump of the hammer and the key's bottom.
		float noise = clamp01(p[PP_NOISE]) * (1.f + 1.5f * felt) * (model() == M_UPRIGHT ? 1.4f : 1.f);
		x.thump = 0.05f * noise * (0.3f + 0.7f * vv);
		x.thumpDecay = std::exp(-1.f / (0.012f * sr));
	}
	float noteGain(int note) const {
		// (calibrated in tests/test_sons4_cordes.cpp: the keys at the same loudness, +-3 dB)
		static const float kDb[8] = {8.f, 5.f, 3.f, 0.f, 0.f, 2.f, 4.f, 7.f};  // A0 C2 A2 A3 A4 A6 D#7 C8
		static const float kAt[8] = {21.f, 36.f, 45.f, 57.f, 69.f, 93.f, 99.f, 108.f};
		float n = static_cast<float>(note), db = 0.f;
		for (int i = 0; i < 7; i++)
			if (n >= kAt[i] && n <= kAt[i + 1])
				db = lerpf(kDb[i], kDb[i + 1], (n - kAt[i]) / (kAt[i + 1] - kAt[i]));
		return std::pow(10.f, db / 20.f);
	}
	Voice* pick(int note) {
		for (Voice& x : v)
			if (x.on && x.note == note && x.fade == 0)
				return &x;
		Voice* best = nullptr;
		for (Voice& x : v)
			if (!x.on)
				return &x;
		// The quietest key let go, else the oldest.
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
	void start(Voice& x, int note, float vel, bool restrike) {
		x.note = note;
		x.key = true;
		x.vel = vel;
		x.age = ++clock;
		if (!restrike) {
			x.strings = note < 32 ? 1 : (note < 52 ? 2 : 3);
			for (StringLoop& s : x.s)
				s.clear();
			// Each string its own few cents (DETUNE) and a hair of its own; its own decay.
			float d = clamp01(p[PP_DETUNE]);
			float cents = std::pow(d, 1.5f) * 14.f;
			uint32_t h = static_cast<uint32_t>(note) * 2654435761u;
			auto hair = [&h]() {
				h ^= h << 13;
				h ^= h >> 17;
				h ^= h << 5;
				return static_cast<float>(h % 1000u) / 1000.f - 0.5f;
			};
			static const float kSpread3[3] = {-1.f, 0.15f, 1.f};
			static const float kDecay[3] = {0.75f, 1.35f, 1.f};
			for (int k = 0; k < 3; k++) {
				float spread = x.strings == 1 ? 0.f : (x.strings == 2 ? (k == 0 ? -0.5f : 0.5f) : kSpread3[k]);
				x.detune[k] = 0.01f * (cents * spread + 0.6f * d * hair());
				x.t60[k] = x.strings == 1 ? 1.f : kDecay[k];
			}
			float w = clamp01(p[PP_WIDTH]);
			float pan = clampf(static_cast<float>(note - 64) / 44.f, -1.f, 1.f) * w * (model() == M_UPRIGHT ? 0.6f : 1.f);
			x.panL = std::cos((pan + 1.f) * kPi * 0.25f);
			x.panR = std::sin((pan + 1.f) * kPi * 0.25f);
			x.gain = noteGain(note);
			x.quiet.reset();
			x.made = model();
			tuneVoice(x, bendSemis + ownSemis(x));
			for (int k = 0; k < x.strings; k++)
				x.gNow[k] = x.gOpen[k];
		}
		else {
			x.quiet.reset();
		}
		x.damped = false;
		x.forced = false;
		x.damperNoise = 0.f;
		for (int k = 0; k < x.strings; k++)
			x.gWant[k] = x.gOpen[k];
		x.on = true;
		strike(x, vel);
	}

	void noteOn(int note, float vel) {
		if (note < 0 || note > 127)
			return;
		while (note < kLowest)
			note += 12;
		while (note > kHighest)
			note -= 12;
		setupShared();
		Voice* x = pick(note);
		vm.start(static_cast<int>(x - v), static_cast<int>(vel * 127.f + 0.5f), x->on);  // (parnote)
		if (x->on && x->note == note) {
			own.restrike(static_cast<int>(x - v));  // (lot 19)
			start(*x, note, vel, true);  // the same key again: struck as it rings
			return;
		}
		if (x->on) {
			x->fade = static_cast<int>(0.002f * sr) + 1;  // faded out, then struck
			x->nextNote = note;
			x->nextVel = vel;
			return;
		}
		own.start(static_cast<int>(x - v), false);
		start(*x, note, vel, false);
	}
	void noteOff(int note) {
		while (note < kLowest)
			note += 12;
		while (note > kHighest)
			note -= 12;
		for (Voice& x : v) {
			if (x.on && x.note == note)
				x.key = false;
			if (x.fade > 0 && x.nextNote == note)
				x.nextNote = -1;  // let go before it was struck
		}
	}
	/// Every key let go and every damper down (an engine change, ALL OFF).
	void allOff() {
		for (Voice& x : v) {
			x.key = false;
			x.nextNote = -1;
			if (x.on)
				x.forced = true;
		}
		ctl = 0;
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

	float lidCoef = 0.f;
	/// Every 32 samples: the tuning under a bend, the dampers' targets, the lid.
	void control() {
		setupShared();
		const float ped = pedal();
		if (++heardWait >= 4) {  // (corr3) turned while strings ring: heard on them too, every 128 samples at most
			heardWait = 0;
			const float now[3] = {p[PP_TONE], p[PP_DECAY], p[PP_RELEASE]};
			bool moved = false;
			for (int k = 0; k < 3; k++) {
				moved = moved || now[k] != heard[k];
				heard[k] = now[k];
			}
			rev += moved ? 1 : 0;
		}
		for (Voice& x : v) {
			if (!x.on || x.fade > 0)
				continue;
			const float bent = bendSemis + ownSemis(x);
			if (std::fabs(x.tunedBend - bent) > (vm.noteMask ? 0.012f : 0.002f) || (x.rev != rev && x.made == model()))
				tuneVoice(x, bent);
			// The dampers: a key let go, the pedal up (half-pedalling: half).
			float damp = 0.f;
			if (!x.key && x.note < kFirstUndamped)
				damp = 1.f - ped;
			if (x.forced)
				damp = 1.f;
			if (damp > 0.5f && !x.damped) {
				x.damped = true;
				x.damperNoise = 0.012f * clamp01(p[PP_NOISE]) * (0.4f + 0.6f * clamp01(x.quiet.env));
			}
			else if (damp <= 0.5f)
				x.damped = false;
			for (int k = 0; k < x.strings; k++)
				x.gWant[k] = damp <= 0.f ? x.gOpen[k] : std::exp((1.f - damp) * std::log(x.gOpen[k]) + damp * std::log(x.gDamp[k]));
		}
		lidCoef = onePoleCoef(1800.f * std::exp2(clamp01(p[PP_LID]) * 3.4f), sr);
	}
	void process(float& outL, float& outR) {
		if (--ctl <= 0) {
			ctl = 32;
			control();
		}
		const float ped = pedal();
		const float glide = 1.f - std::exp(-1.f / (0.006f * sr));
		float busL = 0.f, busR = 0.f, mech = 0.f;
		for (Voice& x : v) {
			if (!x.on)
				continue;
			float sum = 0.f;
			float in = 0.f;
			if (x.excPos < x.excLen)
				in = x.exc[static_cast<size_t>(x.excPos++)];
			for (int k = 0; k < x.strings; k++) {
				x.gNow[k] += (x.gWant[k] - x.gNow[k]) * glide;
				sum += x.s[k].step(in, x.gNow[k]);
			}
			sum *= x.gain / static_cast<float>(x.strings > 1 ? 2 : 1);
			// The mechanism: band-limited noise, felt and wood.
			float m = 0.f;
			if (x.thump > 1e-6f || x.damperNoise > 1e-6f) {
				float n = rng.next();
				x.thumpLp += 0.25f * (n - x.thumpLp);
				x.thumpBp += 0.05f * (x.thumpLp - x.thumpBp);
				x.thumpBp2 += 0.012f * (x.thumpBp - x.thumpBp2);
				m = (x.thumpBp - x.thumpBp2) * 3.f * (x.thump + x.damperNoise);
				x.thump *= x.thumpDecay;
				x.damperNoise *= 0.9992f;
			}
			if (x.fade > 0) {
				float f = static_cast<float>(x.fade) / (0.002f * sr + 1.f);
				sum *= f;
				m *= f;
				if (--x.fade == 0) {
					x.on = false;
					if (x.nextNote >= 0) {
						own.start(static_cast<int>(&x - v), false);
						start(x, x.nextNote, x.nextVel, false);
					}
					continue;
				}
			}
			const float rings = sum;  // a level by note at 0 does not end the string
			if (vm.ampOn)
				sum *= vm.amp(static_cast<int>(&x - v));  // (parnote)
			if (own.on) {  // (lot 19) the noise of the key too
				const float g = own.next(static_cast<int>(&x - v));
				sum *= g;
				m *= g;
			}
			busL += sum * x.panL;
			busR += sum * x.panR;
			mech += m;
			if (x.quiet.step(rings, 2e-5f, static_cast<int>(0.1f * sr)) && x.excPos >= x.excLen) {
				x.on = false;
				x.note = -1;
			}
		}
		// The open strings, pedal down.
		float want = ped * clamp01(p[PP_RESONANCE]);
		sympGain += (want - sympGain) * 0.0005f;
		float mono = 0.5f * (busL + busR);
		float sy = symp.step(mono * sympGain * 0.08f) * (0.5f + 0.5f * sympGain);
		// The board, the diffusion, the lid.
		float l = board[0].step(busL + 0.6f * sy) + mech;
		float r = board[1].step(busR + 0.6f * sy) + mech;
		float dl, dr;
		diff.step(0.5f * (l + r), dl, dr);
		float wide = 0.22f * clamp01(p[PP_WIDTH]);
		l += wide * dl;
		r += wide * dr;
		float lid = clamp01(p[PP_LID]);
		float lc = lidCoef;
		lidL = (1.f - lc) * l + lc * lidL;
		lidR = (1.f - lc) * r + lc * lidR;
		float open = 0.35f + 0.65f * lid;
		l = lidL + (l - lidL) * open * open;
		r = lidR + (r - lidR) * open * open;
		float felt = clamp01(p[PP_FELT]);
		float g = 5.2f * clampf(p[PP_LEVEL], 0.f, 2.f) * (1.f + 2.0f * felt);
		outL = outputStage(l * g);
		outR = outputStage(r * g);
	}
};

}  // namespace piano
}  // namespace cordes
}  // namespace canopee
