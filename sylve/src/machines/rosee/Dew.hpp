#pragma once
// ROSÉE's second set of drops, gates and bodies, beside the first (which stay as
// they are: Drop of Sculptor.hpp, the 292 of buchla200, the Plonk bodies), and the
// place each strike lands at. Pure C++17, knows nothing of the rest of the machine.
//
//   Drips   PLOP  an impact, a silence, the bubble it traps, two or three smaller
//                 ones after it (what a drop does in a glass of water);
//           GLUG  a bottle that fills: a few bubbles, each a little higher;
//           RILL  a brook: many small bubbles, on the octaves and fifths of the note;
//           LEAF  rain on a leaf: a tap on a small skin, and the splash after it.
//   Glow    a gate that remembers. In a photoresistor the carriers recombine two by
//           two, dc/dt = -k c^2: the light falls fast, then glows for a long time;
//           strikes close together fill its traps, and it closes later and later.
//   Bongo   a gate that rings: a resonant filter that closes onto the note.
//   Vca     a plain amplifier that follows the strike. The 292 in its gate position is
//           25 to 30 dB down until a strike opens it by three quarters (its lamp barely
//           lights): at the usual strengths nearly nothing comes out of it.
//   Chimes  tuned bodies of up to eight partials, each a PAIR of modes a fraction of
//           a hertz apart, as in any real bowl or gong: the pair beats, and with
//           Width its two modes lean to the two sides.
//   Place   where a strike lands (left, right, near, far).
//
// The ratios of the partials: free bar (tubular bell), clamped bar (kalimba), closed
// pipe (bamboo), glass (n^2 law of a wine glass) are the textbook laws; the bowl, the
// handpan and the gong are chosen by hand near published measures. The decays, levels
// and beats are chosen here.
//
// Everything that is stereo here is made as a sum and a difference: left + right is
// always the mono sound (nothing goes missing on one loudspeaker).
#include "../../core/FastMath.hpp"

#include <cmath>
#include <cstdint>

namespace rosee {
namespace dew {

enum DropModel { DM_BUBBLE, DM_PLOP, DM_GLUG, DM_RILL, DM_LEAF, DM_COUNT };
enum GateModel { GM_292, GM_GLOW, GM_BONGO, GM_VCA, GM_COUNT };
enum BodyModel { BM_PLONK, BM_BOWL, BM_HANDPAN, BM_BELL, BM_GONG, BM_KALIMBA, BM_CUP, BM_BAMBOO, BM_COUNT };
constexpr const char* kDropNames[DM_COUNT] = {"BUBBLE", "PLOP", "GLUG", "RILL", "LEAF"};
constexpr const char* kGateNames[GM_COUNT] = {"292", "GLOW", "BONGO", "VCA"};
constexpr const char* kBodyNames[BM_COUNT] = {"PLONK", "BOWL", "HANDPAN", "BELL", "GONG", "KALIMBA", "CUP", "BAMBOO"};

inline float clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

/// What a voice asks of this file. At its defaults nothing here is run.
struct Set {
	int drop = DM_BUBBLE, gate = GM_292, body = BM_PLONK;
	float gateAmt = 0.5f;
	float width = 0.f, scatter = 0.f, distance = 0.f, vary = 0.f;
	/// Something that needs two channels.
	bool stereo() const { return width > 0.f || scatter > 0.f || distance > 0.f; }
};

/// Random numbers of this file alone: the dice of the voice before are not touched.
struct Dice {
	uint32_t s = 0x2545F491u;
	void seed(uint32_t v) { s = v ? v : 0x2545F491u; }
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uniform() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	float bipolar() { return 2.f * uniform() - 1.f; }
	/// More often near 0 than near +-1 (two dice).
	float middle() { return uniform() - uniform(); }
};

// ---------------------------------------------------------------------------
// The drops
// ---------------------------------------------------------------------------
/// One bubble: the rising, damped sine of a bubble of air in water (the law of
/// Drop, Sculptor.hpp), after a wait of its own.
struct Bubble {
	bool on = false;
	int wait = 0;
	float phase = 0.f, f = 0.f, df = 0.f, fTop = 0.f, env = 0.f, mul = 0.f, amp = 0.f, ramp = 0.f, side = 0.f;
	/// `seconds`: how long to fall by 60 dB; `rise`: 0..1.
	void start(float hz, float level, float seconds, float rise, float sr, int waitSamples, float place) {
		fTop = 0.42f * sr;
		if (hz > 0.4f * sr || level <= 0.f)
			return;
		on = true;
		wait = waitSamples;
		phase = 0.f;
		f = hz;
		const float d = 6.9f / clamp(seconds, 0.002f, 20.f);
		// The pitch climbs as the bubble nears the surface: at Rise 1, by one and a
		// half times its start in one time constant (at most four times: fTop).
		df = hz * 1.5f * clamp(rise, 0.f, 1.f) * d / sr;  // hertz a sample
		fTop = fTop < 4.f * hz ? fTop : 4.f * hz;
		mul = std::exp(-d / sr);
		env = 1.f;
		amp = level;
		ramp = 0.f;
		side = place;
	}
	float process(float inv) {
		if (wait > 0) {
			wait--;
			return 0.f;
		}
		phase += f * inv;
		if (phase >= 1.f)
			phase -= 1.f;
		f += df;
		if (f > fTop)
			f = fTop;
		ramp = ramp + 2000.f * inv > 1.f ? 1.f : ramp + 2000.f * inv;  // 0.5 ms: no click
		env *= mul;
		if (env < 1e-4f)
			on = false;
		return amp * env * ramp * core::fast::sin(6.28318531f * phase);
	}
};

/// The splash of an impact: a very short noise with its lows taken off.
struct Tick {
	bool on = false;
	int wait = 0;
	float env = 0.f, mul = 0.f, amp = 0.f, lp = 0.f, hp = 0.f, kl = 0.5f, kh = 0.1f, ramp = 0.f;
	void start(float level, float seconds, float hz, float sr, int waitSamples) {
		on = level > 0.f;
		wait = waitSamples;
		amp = level;
		env = 1.f;
		ramp = 0.f;
		mul = std::exp(-6.9f / (clamp(seconds, 0.0005f, 1.f) * sr));
		const float top = clamp(hz, 200.f, 0.4f * sr);
		kl = 1.f - std::exp(-6.2831853f * top / sr);
		kh = 1.f - std::exp(-6.2831853f * 0.25f * top / sr);
	}
	float process(Dice& dice, float inv) {
		if (wait > 0) {
			wait--;
			return 0.f;
		}
		lp += (dice.bipolar() - lp) * kl;
		hp += (lp - hp) * kh;
		ramp = ramp + 5000.f * inv > 1.f ? 1.f : ramp + 5000.f * inv;  // 0.2 ms
		env *= mul;
		if (env < 1e-4f) {
			on = false;
			lp = hp = 0.f;
		}
		return amp * env * ramp * (lp - hp);
	}
};

/// The drops of one strike.
struct Drips {
	static constexpr int kMax = 8;
	Bubble b[kMax];
	Tick tick[2];
	Dice dice;
	bool on = false;
	int model = DM_BUBBLE;
	// RILL: bubbles fall as they like, fewer and fewer.
	float hz = 440.f, level = 0.f, rise = 0.3f, rate = 0.f, rain = 0.f, rainMul = 1.f, width = 0.f, small = 1.f;
	float sr = 48000.f, inv = 1.f / 48000.f;

	/// The damping of a bubble of that pitch in water, as a time to -60 dB (the
	/// law of Drop: van den Doel, 2005), stretched two octaves each way by Size.
	static float ring(float hz, float size) {
		const float r = 3.f / clamp(hz, 40.f, 20000.f);
		const float d = (0.13f / r + 0.0072f / (r * std::sqrt(r))) * std::exp2((0.5f - clamp(size, 0.f, 1.f)) * 4.f);
		return 6.9f / d;
	}
	void add(float f, float amp, float seconds, float rises, float after, float place) {
		for (Bubble& x : b)
			if (!x.on) {
				x.start(f, amp * level, seconds, rises, sr, static_cast<int>(after * sr), place);
				return;
			}
	}
	void start(int which, float note, float lev, float size, float rises, float wide, float rateHz, uint32_t seed) {
		sr = rateHz;
		inv = 1.f / sr;
		model = which;
		hz = clamp(note, 30.f, 8000.f);
		level = lev;
		rise = rises;
		width = wide;
		size = clamp(size, 0.f, 1.f);
		rain = 0.f;
		for (Bubble& x : b)
			x.on = false;
		tick[0].on = tick[1].on = false;
		on = lev > 0.f && which > DM_BUBBLE && which < DM_COUNT;
		if (!on)
			return;
		dice.seed(seed);
		switch (which) {
			case DM_PLOP: {
				// The impact, then nothing while the crater closes, then the bubble.
				const float gap = 0.005f + 0.014f * size + 0.003f * dice.uniform();
				tick[0].start(0.55f * level, 0.004f, 5200.f, sr, 0);
				add(hz, 1.f, 1.25f * ring(hz, size), rise, gap, 0.f);
				float at = gap;
				const int more = 2 + static_cast<int>(dice.uniform() * 1.99f);
				for (int i = 0; i < more; i++) {
					at += 0.028f + 0.075f * dice.uniform() * (0.5f + size);
					const float f = hz * (1.9f + 1.7f * dice.uniform());
					add(f, 0.42f - 0.09f * static_cast<float>(i), 1.6f * ring(f, size), 1.2f * rise, at, 0.9f * dice.bipolar());
				}
				break;
			}
			case DM_GLUG: {
				const int n = 4 + static_cast<int>(dice.uniform() * 3.99f);
				float f = 0.75f * hz, at = 0.f;
				for (int i = 0; i < n; i++) {
					add(f, (0.42f + 0.15f * dice.uniform()) * (i == 0 ? 0.8f : 1.f), 1.4f * ring(f, size), 0.35f + 0.65f * rise, at, 0.5f * dice.bipolar());
					at += (0.05f + 0.09f * size) * (0.75f + 0.5f * dice.uniform());
					f *= 1.045f + 0.075f * dice.uniform();  // the air above the water gets shorter
				}
				break;
			}
			case DM_RILL: {
				const float seconds = 0.35f * std::exp2(3.2f * size);  // 0.35 .. 3.2 s
				rain = 1.f;
				rainMul = std::exp(-3.f / (seconds * sr));
				rate = 42.f / sr;
				small = 0.35f + 0.3f * size;
				rillOne();
				break;
			}
			default: {  // LEAF
				static constexpr float kSkin[4] = {1.f, 1.594f, 2.136f, 2.653f};  // the modes of a round skin
				static constexpr float kAmp[4] = {1.f, 0.62f, 0.45f, 0.3f};
				const float t = (0.06f + 0.14f * size) * std::sqrt(clamp(440.f / hz, 0.3f, 4.f));
				for (int i = 0; i < 4; i++)
					add(hz * kSkin[i], 0.75f * kAmp[i], t / (1.f + 0.55f * static_cast<float>(i)), 0.f, 0.f, i & 1 ? 0.35f : -0.35f);
				tick[0].start(0.6f * level, 0.007f, 7000.f, sr, 0);
				tick[1].start(0.4f * level, 0.012f, 4200.f, sr, static_cast<int>((0.03f + 0.06f * dice.uniform()) * sr));
				break;
			}
		}
	}
	/// One bubble of a brook: small ones much more often than big ones.
	void rillOne() {
		static constexpr float kStep[7] = {1.f, 1.5f, 2.f, 3.f, 4.f, 6.f, 8.f};  // octaves and fifths: in any scale
		const float u = dice.uniform();
		const float f = hz * kStep[static_cast<int>(6.99f * u)] * (1.f + 0.02f * dice.middle());
		add(f, (0.7f - 0.42f * u) * (0.45f + 0.55f * dice.uniform()), 2.f * ring(f, small), rise * (0.5f + dice.uniform()), 0.f, 0.95f * dice.bipolar());
	}
	/// One sample; `side` += what goes to the left and away from the right.
	float process(float& side) {
		if (!on)
			return 0.f;
		float y = 0.f, d = 0.f;
		bool any = false;
		if (rain > 0.02f) {
			any = true;
			if (dice.uniform() < rate * rain)
				rillOne();
			rain *= rainMul;
		}
		for (Bubble& x : b)
			if (x.on) {
				any = true;
				const float v = x.process(inv);
				y += v;
				d += v * x.side;
			}
		for (Tick& t : tick)
			if (t.on) {
				any = true;
				y += t.process(dice, inv);
			}
		on = any;
		side += width * d;
		return y;
	}
};

// ---------------------------------------------------------------------------
// The gates
// ---------------------------------------------------------------------------
/// What the photoresistor of a voice remembers: filled by the strikes, emptied in
/// a few seconds. One per voice, whatever the strikes that ring.
struct Heat {
	float h = 0.f;
	/// A strike of `strength` 0..1.
	void strike(float strength) { h += (1.f - h) * 0.28f * clamp(strength, 0.f, 1.f); }
	void rest(float seconds) { h *= std::exp(-seconds / 2.8f); }
};

/// The light of a gate that remembers. It rises as the 292's does (Parker and
/// D'Angelo) and falls by dc/dt = -k c^2.
struct Glow {
	float c = 0.f;
	void reset() { c = 0.f; }
	float step(float control, float heat, float amount, float inv) {
		control = clamp(control, 0.f, 1.f);
		// Warm, the same strike opens it wider.
		control = clamp(control * (1.f + 0.6f * amount * heat), 0.f, 1.f);
		if (control > c) {
			const float tau = 0.0005f + 0.012f * (1.f - 0.9f * c);
			c += (control - c) * (inv / (tau + inv));
		}
		else {
			// Half gone in 40 ms at Gate Amt 0, in 0.3 s at 1 on a warm gate.
			const float k = 26.f / (1.f + 2.f * amount + 5.f * amount * heat);
			const float to = c / (1.f + k * c * inv);
			c = to > control ? to : control;
		}
		return c;
	}
};

/// What comes out of a gate held by that light when it has no low pass (LPG OPEN).
inline float lit(float c) { return c * (1.5f - 0.5f * c); }

/// The plain amplifier: the strike itself, its corners rounded (1 ms up, 3 ms down; 70 ms
/// for the short strikes of BLOP and PLUCK, whose lamp in the 292 goes out in about that).
struct Vca {
	float a = 0.f;
	float step(float control, float inv, bool lamp) {
		control = clamp(control, 0.f, 1.f);
		const float tau = control > a ? 0.001f : lamp ? 0.07f : 0.003f;
		a += (control - a) * (inv / (tau + inv));
		return a;
	}
};

/// A gate that rings: the low pass of a gate with resonance, closing onto the
/// note. The strike itself pushes it: it sounds even on a quiet source.
struct Bongo {
	float s1 = 0.f, s2 = 0.f, vac = 0.f, open = 0.f, lp = 0.f;
	void reset() { s1 = s2 = vac = open = lp = 0.f; }
	/// The push of a strike (`strength` 0..1), in the filter's own memory.
	void strike(float strength, float amount) {
		s1 += strength * (0.5f + 0.4f * amount);
		// Open at once for the push (the filter's own output starts from zero: no click).
		open = open > 0.34f * strength ? open : 0.34f * strength;
	}
	float step(float x, float control, float hz, float amount, float sr, float inv) {
		control = clamp(control, 0.f, 1.f);
		const float bright = 1.f - 0.9f * vac;
		const float tau = control > vac ? 0.0004f + 0.004f * bright : 0.008f + 0.05f * bright;
		vac += (control - vac) * (inv / (tau + inv));
		// The amplifier closes after the filter: the ring is heard on the note.
		const float slow = vac > open ? 0.001f : 0.03f + 0.28f * amount;
		open += (vac - open) * (inv / (slow + inv));
		float f = hz * (1.f + 14.f * vac * vac);
		f = f < 0.4f * sr ? f : 0.4f * sr;
		const float w = 3.14159265f * f * inv, w2 = w * w;
		const float g = w * (15.f - w2) / (15.f - 6.f * w2);  // tan(w), 1 % at 0.4 of the rate
		const float k = 1.f / (1.2f + 26.f * amount * amount);  // Q 1.2 .. 27
		const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
		// The source sits on the resonance when it plays the note: fed by so much
		// less, it comes out at one to two times its level at any Gate Amt.
		const float in = k * (1.8f - 0.8f * k);
		const float v3 = x * in - s2;
		const float v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
		s1 = 2.f * v1 - s1;
		s2 = 2.f * v2 - s2;
		if (!std::isfinite(s1) || !std::isfinite(s2)) {
			reset();
			return 0.f;
		}
		// Open, the resonance is far over the note: there the source comes through a plain
		// low pass, by as much as the resonant one was kept from hearing it.
		lp += (x - lp) * (2.f * w < 1.f ? 2.f * w : 1.f);
		const float a = open * 3.f;  // a short ping leaves the light low: full from a third up
		return (v2 + lp * (1.f - in) * (f > hz ? 1.f - hz / f : 0.f)) * (a < 1.f ? a : 1.f);
	}
};

// ---------------------------------------------------------------------------
// The bodies
// ---------------------------------------------------------------------------
/// Where the partials of a body stand with Width at its top, -1 .. 1: the first in
/// the middle, the others around it.
constexpr float kPartialSide[8] = {0.f, -0.55f, 0.6f, -0.35f, 0.4f, 0.65f, -0.65f, 0.15f};
struct BodySpec {
	int n;
	float ratio[8], amp[8], ring[8];  // against the first; ring = its share of the decay
	float seconds;                    // to -60 dB, at C4 and B Decay 0.5
	float beat;                       // Hz between the two modes of the first partial, at C4
	float grow;                       // seconds the high partials take to bloom (a gong)
	float knock;                      // the noise of the strike
	float level;                      // on the level of the others (tests/moteurs/rosee_dew.cpp)
};
// Levels include the energy lost or gained when repeated pitches
// restart their modes. The gong also restarts its delayed bloom.
constexpr BodySpec kSpecs[BM_COUNT] = {
	{0, {}, {}, {}, 0.f, 0.f, 0.f, 0.f, 0.f},  // PLONK: not here
	// BOWL: the bending modes of a singing bowl.
	{6, {1.f, 2.76f, 5.12f, 7.95f, 11.2f, 14.9f}, {1.f, 0.72f, 0.42f, 0.22f, 0.1f, 0.05f}, {1.f, 0.62f, 0.36f, 0.2f, 0.12f, 0.08f}, 9.f, 0.9f, 0.f, 0.05f, 0.78f},
	// HANDPAN: a note tuned on its octave and its twelfth, the shell around it.
	{7, {1.f, 2.f, 3.f, 4.02f, 5.35f, 6.71f, 0.5f}, {1.f, 0.62f, 0.36f, 0.09f, 0.07f, 0.05f, 0.12f}, {1.f, 0.7f, 0.5f, 0.18f, 0.1f, 0.07f, 0.35f}, 2.6f, 0.3f, 0.f, 0.12f, 0.96f},
	// BELL: a tube, (2n+1)^2; the ear puts its note an octave under 81.
	{8, {0.617f, 1.21f, 2.f, 2.988f, 4.173f, 5.556f, 7.136f, 0.222f}, {0.3f, 0.6f, 1.f, 0.85f, 0.6f, 0.36f, 0.18f, 0.12f}, {1.1f, 1.f, 0.85f, 0.6f, 0.42f, 0.28f, 0.18f, 1.2f}, 6.f, 0.45f, 0.f, 0.08f, 1.24f},
	// GONG: partials crowded together, the high ones bloom after the strike.
	{8, {1.f, 1.483f, 1.932f, 2.546f, 2.984f, 3.761f, 4.633f, 6.21f}, {1.f, 0.75f, 0.85f, 0.7f, 0.62f, 0.5f, 0.42f, 0.3f}, {1.f, 0.8f, 0.75f, 0.55f, 0.48f, 0.36f, 0.28f, 0.2f}, 8.f, 1.7f, 0.09f, 0.04f, 1.98f},
	// KALIMBA: a tine held at one end, 1 : 6.27 : 17.55, on its box.
	{4, {1.f, 6.267f, 17.55f, 2.01f}, {1.f, 0.3f, 0.12f, 0.16f}, {1.f, 0.16f, 0.06f, 0.4f}, 1.5f, 0.12f, 0.f, 0.22f, 0.94f},
	// CUP: a glass that is tapped.
	{5, {1.f, 2.32f, 4.25f, 6.63f, 9.38f}, {1.f, 0.55f, 0.35f, 0.2f, 0.1f}, {1.f, 0.6f, 0.36f, 0.22f, 0.14f}, 2.2f, 0.7f, 0.f, 0.06f, 0.96f},
	// BAMBOO: a pipe closed at one end, 1 : 3 : 5, that dies at once.
	{5, {1.f, 2.98f, 4.93f, 6.86f, 1.62f}, {1.f, 0.42f, 0.22f, 0.12f, 0.3f}, {1.f, 0.5f, 0.32f, 0.2f, 0.45f}, 0.28f, 0.f, 0.f, 0.5f, 1.3f},
};

/// How a body is struck: the controls BODY of the voice, 0..1.
struct Hit {
	int model = BM_BOWL;
	float hz = 261.6f, vel = 0.8f;
	float decay = 0.5f, pos = 0.25f, tone = 0.5f, inharm = 0.5f, hard = 0.5f, noise = 0.f;
};

/// One struck body that rings: eight partials, two modes each.
struct Bank {
	static constexpr int kPartials = 8;
	// The two modes of each partial, as turning vectors (the sound is the y).
	float ax[kPartials] = {}, ay[kPartials] = {}, bx[kPartials] = {}, by[kPartials] = {};
	float ca[kPartials] = {}, sa[kPartials] = {}, cb[kPartials] = {}, sb[kPartials] = {};
	float bloom[kPartials] = {}, bloomK[kPartials] = {}, flip[kPartials] = {};
	float decayMul[kPartials] = {}, ratio[kPartials] = {}, split[kPartials] = {};
	float take[kPartials] = {};  // what each partial takes of a sound fed to it
	int n = 0, model = -1;
	float hz = 0.f, level = 0.f, room = 1.f;
	bool on = false;
	uint32_t age = 0, fed = 0;

	void clear() {
		for (int k = 0; k < kPartials; k++)
			ax[k] = ay[k] = bx[k] = by[k] = bloom[k] = 0.f;
		on = false;
		level = 0.f;
		room = 1.f;
	}
	void scale(float g) {
		for (int k = 0; k < kPartials; k++) {
			ax[k] *= g;
			ay[k] *= g;
			bx[k] *= g;
			by[k] *= g;
		}
	}
	/// The turn of each mode for the note `f0` (a glide calls it as it moves).
	void tune(float f0, float sr) {
		hz = f0;
		for (int k = 0; k < n; k++) {
			const float f = f0 * ratio[k], half = 0.5f * split[k];
			const float w = 6.28318531f / sr;
			const float fa = f - half > 5.f ? f - half : 5.f, fb = f + half;
			const bool heard = fb < 0.45f * sr;
			const float m = heard ? decayMul[k] : 0.f;  // over the top: silent, never folded
			ca[k] = m * std::cos(w * fa);
			sa[k] = m * std::sin(w * fa);
			cb[k] = m * std::cos(w * fb);
			sb[k] = m * std::sin(w * fb);
		}
	}
	void strike(const Hit& h, float sr) {
		const BodySpec& s = kSpecs[h.model];
		const float up = std::sqrt(clamp(h.hz / 261.6f, 0.1f, 16.f));
		const float seconds = clamp(s.seconds * std::exp2((h.decay - 0.5f) * 6.f) / up, 0.03f, 40.f);
		const bool fresh = !on || model != h.model;
		n = s.n;
		model = h.model;
		// Stretched or pressed together: at 0.5 the body's own ratios.
		const float bend = 1.f + 0.35f * (h.inharm - 0.5f);
		float sum = 0.f, square = 0.f, a[kPartials];
		const float touch = 0.0045f * std::exp2(-4.9f * h.hard);  // the mallet rests on it 4.5 to 0.15 ms
		for (int k = 0; k < n; k++) {
			const float r = std::pow(s.ratio[k], bend);
			ratio[k] = r;
			split[k] = s.beat * up * (0.7f + 0.3f * r);
			// Struck near the edge every partial speaks; near the middle, one in two.
			const float at = std::sin(3.14159265f * static_cast<float>(k + 1) * (0.07f + 0.43f * h.pos));
			const float place = std::sqrt(0.12f + 0.88f * at * at);
			const float ft = h.hz * r * touch;
			const float soft = 1.f / (1.f + 1.7f * ft * ft);
			a[k] = s.amp[k] * place * soft * std::pow(r > 0.2f ? r : 0.2f, 1.8f * (h.tone - 0.5f));
			if (h.hz * r > 0.44f * sr)
				a[k] = 0.f;
			sum += a[k];
			square += a[k] * a[k];
			const float t = clamp(seconds * s.ring[k] * (r > 1.f ? std::pow(r, 0.5f * (h.tone - 0.5f)) : 1.f), 0.02f, 40.f);
			decayMul[k] = std::exp(-6.9f / (t * sr));
			flip[k] = k & 1 ? -1.f : 1.f;
			bloomK[k] = s.grow > 0.f && k > 1 ? 1.f - std::exp(-1.f / (s.grow * (0.5f + 0.25f * static_cast<float>(k)) * sr)) : 1.f;
		}
		tune(h.hz, sr);
		if (fresh)
			for (int k = 0; k < kPartials; k++)
				ax[k] = ay[k] = bx[k] = by[k] = bloom[k] = 0.f;
		// One loudness whatever the controls: between the sum (the peak) and the power.
		const float norm = sum > 1e-6f ? s.level / (0.45f * sum + 0.55f * std::sqrt(square)) : 0.f;
		// Bamboo's short modes lose energy within the attack window. Scale
		// the strike by the square root of the decay ratio, up to 3.5 dB.
		const float strikeGain = h.model == BM_BAMBOO ? std::sqrt(clamp(0.8f / seconds, 1.f, 2.25f)) : 1.f;
		// A soft strike is duller too, not only quieter.
		for (int k = 0; k < n; k++) {
			const float v = h.vel * std::pow(h.vel > 0.02f ? h.vel : 0.02f, 0.25f * static_cast<float>(k > 3 ? 3 : k));
			const float e = 0.5f * a[k] * norm * v * strikeGain;
			ax[k] += e;  // the sound is y: it starts from zero, no click
			bx[k] += e;
			// A sound held on the partial comes out as loud whatever the decay; of any other
			// a long ring only hears a thread: it takes as much as one of a quarter of a second.
			const float narrow = 1.f - decayMul[k], least = 27.6f / sr;
			take[k] = a[k] * norm * (narrow > least ? narrow : least);
		}
		on = true;
		level = 1.f;
	}
	/// One sample: the sum of the modes, and in `side` the difference of the pairs.
	float process(float& side) {
		float y = 0.f, d = 0.f;
		for (int k = 0; k < kPartials; k++) {
			const float x0 = ax[k], y0 = ay[k], x1 = bx[k], y1 = by[k];
			ax[k] = x0 * ca[k] - y0 * sa[k];
			ay[k] = x0 * sa[k] + y0 * ca[k];
			bx[k] = x1 * cb[k] - y1 * sb[k];
			by[k] = x1 * sb[k] + y1 * cb[k];
			bloom[k] += (1.f - bloom[k]) * bloomK[k];
			const float a = ay[k] * bloom[k], b = by[k] * bloom[k];
			y += a + b;
			d += (a - b) * flip[k] + (a + b) * kPartialSide[k];
		}
		side += d;
		return y;
	}
	/// A sound poured into the body: it answers on its own partials. The fuller it rings the
	/// less it takes: a sound that sits on a partial does not swell without end.
	void feed(float x) {
		if ((++fed & 15) == 0) {
			const float e = energy();
			room = 1.f / (1.f + e * e);
		}
		x *= room;
		for (int k = 0; k < n; k++) {
			ax[k] += x * take[k];
			bx[k] += x * take[k];
		}
	}
	float energy() const {
		float e = 0.f;
		for (int k = 0; k < kPartials; k++)
			e += ax[k] * ax[k] + ay[k] * ay[k] + bx[k] * bx[k] + by[k] * by[k];
		return e;
	}
};

/// The bodies of one voice: struck again on the same note the same body goes on; on
/// another note another one, and the ones before ring under it.
struct Chimes {
	static constexpr int kBanks = 3;
	Bank bank[kBanks];
	Tick knock;
	Dice dice;
	float sr = 48000.f, inv = 1.f / 48000.f;
	float left = 0.f, leftSide = 0.f, leftMul = 0.99f;  // of a body taken back: its last value, out in 2 ms
	float lastY = 0.f, lastSide = 0.f;
	int newest = -1, slow = 0;
	uint32_t clock = 0;
	bool on = false;
	bool feeding = false;  // a sound from elsewhere may come (EXT): the newest body stays open to it
	/// The newest body has nearly no beat of its own (kalimba, bamboo, handpan):
	/// its width is made as that of the other sounds (Wide).
	bool plain() const { return newest >= 0 && bank[newest].model > BM_PLONK && kSpecs[bank[newest].model].beat < 0.4f; }

	void setSampleRate(float rate) {
		sr = rate;
		inv = 1.f / rate;
		leftMul = std::exp(-1.f / (0.002f * rate));
		for (Bank& b : bank)
			b.clear();
		on = false;
	}
	/// `h` strikes; true = a body that rings already is struck again.
	bool strike(const Hit& h) {
		int at = -1;
		for (int i = 0; i < kBanks; i++)  // the same body on the same note
			if (bank[i].on && bank[i].model == h.model && std::fabs(bank[i].hz - h.hz) < 0.004f * h.hz)
				at = i;
		const bool again = at >= 0;
		if (again) {
			// Keep the outgoing sample for continuity. Restart all modes
			// (including bloom) without adding their residual phases.
			float s = 0.f;
			left += bank[at].process(s);
			leftSide += s;
			bank[at].clear();
		}
		if (at < 0) {
			for (int i = 0; i < kBanks && at < 0; i++)
				if (!bank[i].on)
					at = i;
			if (at < 0) {  // all ring: the quietest is taken back
				at = 0;
				for (int i = 1; i < kBanks; i++)
					if (bank[i].energy() < bank[at].energy())
						at = i;
				float s = 0.f;
				Bank gone = bank[at];
				left += gone.process(s);
				leftSide += s;
				bank[at].clear();
			}
		}
		bank[at].strike(h, sr);
		bank[at].age = ++clock;
		newest = at;
		const float noise = kSpecs[h.model].knock * 0.6f + 0.9f * h.noise;
		knock.start(noise * h.vel, 0.006f + 0.05f * h.noise, clamp(h.hz * (3.f + 14.f * h.hard), 300.f, 9000.f), sr, 0);
		on = true;
		return again;
	}
	/// The newest body goes to the note `hz` (a glide).
	void glide(float hz) {
		if (newest >= 0 && bank[newest].on)
			bank[newest].tune(hz, sr);
	}
	/// One sample, body by body: `f(which, sum, difference)`. `fed`: a sound poured
	/// into the newest one.
	template <class F>
	void each(float fed, F&& f) {
		if (!on)
			return;
		if (fed != 0.f && newest >= 0 && bank[newest].on)
			bank[newest].feed(fed);
		for (int i = 0; i < kBanks; i++) {
			const bool last = i == newest;
			if (!bank[i].on && !last)
				continue;
			float y = 0.f, d = 0.f;
			if (bank[i].on)
				y = bank[i].process(d);
			if (last) {  // with the newest: its knock, the end of a body taken back
				y += left;
				d += leftSide;
				left *= leftMul;
				leftSide *= leftMul;
				if (knock.on)
					y += knock.process(dice, inv);
			}
			f(i, y, d);
		}
		if (++slow >= 256) {  // now and then: what has rung out stops
			slow = 0;
			bool any = std::fabs(left) > 1e-6f || knock.on;
			for (Bank& b : bank)
				if (b.on) {
					const float e = b.energy();
					const bool waits = feeding && &b == &bank[newest < 0 ? 0 : newest] && std::isfinite(e);
					if (!(e > 1e-9f) && !waits)  // (a NaN stops too)
						b.clear();
					any = any || b.on;
				}
			on = any;
		}
	}
	/// The same, all together; `side` += the difference.
	float process(float& side) {
		float y = 0.f;
		each(0.f, [&](int, float v, float d) {
			y += v;
			side += d;
		});
		return y;
	}
	int ringing() const {
		int n = 0;
		for (const Bank& b : bank)
			n += b.on;
		return n;
	}
};

// ---------------------------------------------------------------------------
// The place
// ---------------------------------------------------------------------------
/// Where one strike lands: `x` -1 (left) .. 1 (right) from the voice's own pan,
/// `away` 0 .. 1. Far = quieter, duller, and more of it in the reverb.
struct Spot {
	float x = 0.f, away = 0.f;
	/// What it does to the sound: its two gains on top of the voice's pan, how near,
	/// how dull (a one-pole's coefficient), its share to the reverb; `to` = where they go.
	struct Gains {
		float l = 1.f, r = 1.f, nigh = 1.f, k = 1.f, room = 0.f;
	} now, to;
	float lp = 0.f;
	bool fresh = false;

	void land(float scatter, float distance, Dice& dice, float sr) {
		x = scatter > 0.f ? scatter * dice.bipolar() : 0.f;
		// Some near, some far: Distance is the furthest a strike falls.
		away = distance > 0.f ? distance * (0.35f + 0.65f * dice.uniform()) : 0.f;
		to.nigh = 1.f / (1.f + 2.4f * away);
		const float hz = 18000.f * std::exp2(-3.6f * away);  // 18 kHz .. 1.5 kHz
		to.k = away > 0.f ? 1.f - std::exp(-6.2831853f * (hz < 0.45f * sr ? hz : 0.45f * sr) / sr) : 1.f;
		to.room = 0.55f * away;
		to.l = to.r = 1.f;
		lp = 0.f;
		fresh = true;
		if (x == 0.f && away <= 0.f)
			now = to;  // in the middle: nothing left of the strike this place held before
	}
	/// This sound goes where `o` stands: gliding when it rings already (`ringing`).
	void as(const Spot& o, bool ringing) {
		x = o.x;
		away = o.away;
		to = o.to;
		fresh = !ringing;
		if (fresh && x == 0.f && away <= 0.f)
			now = to;
	}
	/// It is not, or not yet back, in the middle and near.
	bool aside() const {
		return x != 0.f || away > 0.f || std::fabs(now.l - 1.f) + std::fabs(now.r - 1.f) + std::fabs(now.nigh - 1.f) + (1.f - now.k) + now.room > 1e-3f;
	}
	/// The gains that bring a voice panned at `pan` to `pan` + x (equal power). A voice
	/// panned hard to one side has little on the other to give: seven times at most.
	void aim(float pan) {
		if (x == 0.f) {
			to.l = to.r = 1.f;
			return;
		}
		const float quarter = 0.78539816f;
		const float a = quarter * (1.f + clamp(pan, -1.f, 1.f)), b = quarter * (1.f + clamp(pan + x, -1.f, 1.f));
		const float cl = std::cos(a), cr = std::sin(a);
		to.l = std::cos(b) / (cl > 0.14f ? cl : 0.14f);
		to.r = std::sin(b) / (cr > 0.14f ? cr : 0.14f);
	}
	void glide(float by) {
		if (fresh) {  // a new strike: there at once, it starts from silence
			fresh = false;
			now = to;
			return;
		}
		now.l += (to.l - now.l) * by;
		now.r += (to.r - now.r) * by;
		now.nigh += (to.nigh - now.nigh) * by;
		now.k += (to.k - now.k) * by;
		now.room += (to.room - now.room) * by;
	}
	/// The sound through the air between.
	float air(float y) {
		lp += (y - lp) * now.k;
		return now.nigh * lp;
	}
};

/// The width of a sound that has none: what is added to the left and taken from the
/// right is the sound itself through three short all-pass filters (all of its
/// partials, at other moments). The two sides summed give the sound back exactly.
struct Wide {
	static constexpr int kSize = 2048;
	float line[3][kSize] = {};
	int len[3] = {100, 230, 410}, at = 0;
	void setSampleRate(float sr) {
		static constexpr float kMs[3] = {1.7f, 3.9f, 7.3f};
		for (int i = 0; i < 3; i++) {
			const int n = static_cast<int>(0.001f * kMs[i] * sr);
			len[i] = n < 1 ? 1 : (n > kSize - 1 ? kSize - 1 : n);
			for (float& f : line[i])
				f = 0.f;
		}
	}
	float process(float x) {
		for (int i = 0; i < 3; i++) {
			const float z = line[i][(at - len[i]) & (kSize - 1)];
			const float w = x + 0.55f * z;
			line[i][at] = std::fabs(w) > 1e-15f ? w : 0.f;
			x = z - 0.55f * w;
		}
		at = (at + 1) & (kSize - 1);
		return x;
	}
};

}  // namespace dew
}  // namespace rosee
