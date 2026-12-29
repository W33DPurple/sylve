#pragma once
// CANOPÉE — its own keyboards (2026-11-17, lot SONS2, claviers): the electric
// pianos and the tonewheel organ that no replica of the plugin played. Pure
// C++17, no Rack header, nothing allocated after construction. The hosts that
// put them among the other engines are in KeysHosts.hpp.
//
// TINE EP: a tine (a stiff wire clamped at one end) and its tone bar, struck
// by a hammer, beside an electromagnetic pickup. The tine is drawn as three
// modes ringing down on their own (the fundamental, the tone bar a hair
// apart, the tine's second bending mode at about 6.3 x, short: the "ding" of
// the attack), excited through the hammer's contact (a raised cosine of 0.6
// to 3 ms: a harder strike is shorter, so brighter). What the ear calls its
// grain comes from the pickup: the flux through the coil goes as a bell curve
// of the tine's place, 1 / (1 + u^2), and the tine rests a little beside the
// pole (u0, the voicing): a small swing is nearly linear, a hard one goes
// over the top of the curve and comes back as the second and third harmonics,
// stronger on one side than on the other ("bark"). Velocity so moves the
// brightness (the hammer) and the bark (the swing). The damper on release,
// the amp of the period after: its BASS and TONE, a soft tube DRIVE, and the
// stereo tremolo of the suitcase models (left and right in turn, PAN) or the
// amplitude tremolo of the stage ones (AMP).
//
// REED EP: a flat steel reed struck by a hammer, the plate of a capacitive
// pickup in front of it: the signal goes as 1 / (1 - k x) (the gap closing),
// far more one-sided than the coil: a hard strike growls (GROWL = k). Shorter
// sustain, the reed's overtone at 6.3 x louder, a mid-range body, the
// amplitude tremolo by default.
//
// Both run at twice the rate inside (the pickup's curve makes harmonics: the
// highest keys struck hard would fold back otherwise), one half-band down at
// the end (core/Halfband.hpp).
//
// TONEWHEEL ORGAN: 91 wheels (C1 .. F#8, tempered), each a sine always
// turning; a key closes nine contacts, one per drawbar (16', 5 1/3', 8', 4',
// 2 2/3', 2', 1 3/5', 1 1/3', 1'), on the wheels of its harmonics, folded back
// an octave above the top wheel. The contacts close one after the other in
// the first milliseconds of the key's travel, each on its wheel wherever it
// is: the key click is that step (CLICK = how fast and how scattered), with a
// little noise of the contacts. PERCUSSION: the second (4') or third
// (2 2/3') harmonic of the keys struck, decaying FAST or SLOW, single
// triggered (legato does not strike it again, as on the instrument), the 1'
// drawbar given to it, the drawbars a little softer when it is NORMAL.
// VIBRATO / CHORUS: the scanner, a delay line swept 6.9 times a second (V1-V3,
// C1-C3 = with the dry sound). LEAK: the wheels heard faintly through the
// others. The preamp: the swell (expression) before a tube DRIVE at twice
// the rate, then TONE. Many keys do not add up linearly (the generator's
// load, the matching transformer): the bus is held near a constant loudness
// past three full keys, and the output stage rounds the crests off above
// 5 V: a chord of nine notes at full drawbars stays under 8 V.
//
// tests/test_sons2_claviers.cpp: levels against the other engines, chords of
// six to nine notes, the aliasing of the drives, the processor at full
// polyphony.
#include "../../core/Halfband.hpp"
#include "VoiceMod.hpp"  // (parnote)
#include "AddedEnv.hpp"  // (lot 19)

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace canopee {
namespace keys {

constexpr float kTwoPi = 6.2831853f;

inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
inline float noteHz(float note) { return 440.f * std::exp2((note - 69.f) / 12.f); }
/// tanh, rational, flat beyond +-3.
inline float softSat(float v) {
	v = v < -3.f ? -3.f : (v > 3.f ? 3.f : v);
	return v * (27.f + v * v) / (27.f + 9.f * v * v);
}
/// The output stage: linear to 5 V, then the crests rounded toward 8 V.
inline float outputStage(float x) {
	float a = std::fabs(x);
	if (a <= 5.f)
		return x;
	float y = 5.f + 3.f * softSat((a - 5.f) / 3.f);
	return x < 0.f ? -y : y;
}
/// A one-pole coefficient for a cutoff.
inline float onePole(float fc, float sr) {
	float a = kTwoPi * fc / sr;
	return a / (1.f + a);
}
/// White noise, a xorshift (no allocation, no lock).
struct Noise {
	uint32_t s = 0x9E3779B9u;
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(static_cast<int32_t>(s)) * (1.f / 2147483648.f);
	}
};

// =============================================================================
// The electric pianos
// =============================================================================
enum EpModel { EP_TINE, EP_REED };

/// The params of an electric piano (the host's ids: never reorder).
enum EpParam {
	EPP_DECAY,      // how long the notes ring (x0.25 .. x2.5)
	EPP_BARK,       // TINE: the voicing (the tine nearer the pole's edge); REED: the growl (k)
	EPP_BELL,       // the level of the tine's / reed's overtone
	EPP_HAMMER,     // the hammer's hardness (velocity -> brightness)
	EPP_PICKUP,     // how near the pickup: the swing on its curve (the grain overall)
	EPP_VELOCITY,   // velocity -> loudness (0 = none, 1 = the instrument's)
	EPP_RELEASE,    // the damper (fast .. slow)
	EPP_TUNE,       // +-50 cents
	EPP_TONE,       // the amp's treble
	EPP_BASS,       // the amp's bass
	EPP_DRIVE,      // the amp's tube
	EPP_TREMRATE,   // 0.5 .. 9 Hz
	EPP_TREMDEPTH,  // 0 .. 1
	EPP_TREMMODE,   // 0 PAN (stereo, the suitcase), 1 AMP (the stage)
	EPP_LEVEL,      // the output (0 .. 2, 1 = matched to the other engines)
	EPP_TYPE,       // (2026-12-25) REED: 0 the hammered reed, 1 PIANET, 2 GUITARET (last: a patch of before reads the same)
	EPP_COUNT
};

/// The level after the pickup, matched to the other engines of CANOPEE
/// (tests/test_sons2_claviers.cpp: a triad's RMS near their median).
constexpr float kTineLevel = 2.0f, kReedLevel = 2.8f;

/// (2026-12-25) The reeds that no hammer strikes (REED's TYPE), against the first:
///   PIANET    a sticky pad pulls the reed up and lets go of it, and stops it when the key comes
///             back; the plate stands at the reed's upper swing: a strong second harmonic
///             [Hohner Pianet: Wikipedia, "Electric piano", "Pianet"].
///   GUITARET  tines plucked by the thumb over a magnetic pickup, nothing to damp them but the
///             hand [Hohner Guitaret, E. Zacharias 1963]. The numbers: est.
struct ReedType {
	float ring, over, overTau, contact, curve, thump, damper, body, level;
};
constexpr ReedType kReedTypes[3] = {
	{1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f},
	{0.75f, 0.9f, 1.2f, 0.55f, 1.35f, 0.5f, 0.4f, 0.45f, 1.f},
	{1.9f, 1.5f, 2.6f, 0.35f, 0.45f, 1.8f, 3.f, 0.f, 0.75f},
};

struct EpVoice {
	int note = -1;
	bool gate = false;
	bool on = false;  // ringing
	float vel = 0.f;
	// Three modes: decaying phasors (re, im) and their step (r e^{iw}).
	float re[3] = {}, im[3] = {}, cr[3] = {}, ci[3] = {};
	float fr[3] = {};    // rad per (oversampled) sample, bent
	float fb[3] = {};    // the same, unbent
	float tau[3] = {};   // their ring, oversampled samples
	float amp[3] = {};   // their strike, before the hammer's window
	float hammerT = 0.f, hammerLen = 1.f, push = 1.f;  // the contact window, oversampled samples
	float thump = 0.f, thumpLp = 0.f;      // the hammer's felt
	float dcX = 0.f, dcY = 0.f;            // the pickup's DC out
	float swing = 0.5f, u0 = 0.6f, k = 0.4f, norm = 1.f, phi0 = 0.f;
	float level = 1.f;
	float fade = 1.f, fadeStep = 0.f;      // a stolen voice fades in 3 ms
	uint32_t age = 0;
	float energy = 0.f;                    // |x| followed, for the stealing
	float under = 1.f;                     // (lot 19) a stolen voice: where its added envelope was
};

struct EpEngine {
	static constexpr int kVoices = 16;
	int model = EP_TINE;
	float sr = 48000.f, osr = 96000.f;
	float p[EPP_COUNT] = {};
	EpVoice v[kVoices];
	EpVoice ghost[2];  // the voices stolen, fading out
	uint32_t clock = 0;
	Noise noise;
	halfband::Oversampler down;  // from the inner 2x to the rate (only down is used)
	float bassLp = 0.f, toneLp[2] = {}, bodyBp1 = 0.f, bodyBp2 = 0.f;
	float toneAt = -1.f, toneX = 1.f;  // (corr3) TONE and its exp2(), made again when it moves
	float tremPhase = 0.f;
	float pressure = 0.f, wheel = 0.f;  // CANOPEE's: pressure and the MOD tab's wheel (added to TREM DEPTH)
	float dcDrive = 0.f, dcDriveY = 0.f;
	float bendRatio = 1.f;  // CANOPEE's Fine and the bend of a link (Host::bendSet)

	EpEngine() { setSampleRate(48000.f); }
	float bendWant = 0.f;
	int bendCount = 0;
	ownpoly::VoiceMod vm;  // (parnote) each key its pitch, its loudness
	ownpoly::AddedEnv<kVoices> own;  // (lot 19) Attack and Sustain, at the inner rate (osr)
	bool ownBend = false;  // the voices are not all at bendRatio
	/// The pitch of every voice, ringing ones too, `semis` away (taken every
	/// 16 samples: a link's vibrato moves it each sample).
	void setBend(float semis) { bendWant = semis; }
	void applyBend() {
		float ratio = std::exp2(bendWant / 12.f);
		const bool own = vm.on(ownpoly::VP_PITCH);  // (parnote)
		if (ratio == bendRatio && !own && !ownBend)
			return;
		bendRatio = ratio;
		ownBend = own;
		for (EpVoice& x : v)
			if (x.on)
				for (int m = 0; m < 3; m++) {
					const float mine = own ? ratio * std::exp2(vm.semis(static_cast<int>(&x - v)) / 12.f) : ratio;
					float f = x.fb[m] * mine;
					x.fr[m] = f < 0.42f * kTwoPi * 0.5f ? f : 0.42f * kTwoPi * 0.5f;
					float r = std::exp(-1.f / x.tau[m]);
					x.cr[m] = r * std::cos(x.fr[m]);
					x.ci[m] = r * std::sin(x.fr[m]);
				}
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		osr = 2.f * sr;
		down.setFactor(2);
		reset();
	}
	void reset() {
		for (EpVoice& x : v)
			x = EpVoice{};
		ghost[0] = ghost[1] = EpVoice{};
		down.reset();
		bassLp = toneLp[0] = toneLp[1] = bodyBp1 = bodyBp2 = 0.f;
		dcDrive = dcDriveY = 0.f;
	}

	// --- the instrument's laws ------------------------------------------------------
	/// Seconds the fundamental takes to fall by 1/e, at DECAY's middle.
	const ReedType& reed() const {
		int t = model == EP_REED ? static_cast<int>(p[EPP_TYPE] + 0.5f) : 0;
		return kReedTypes[t < 0 ? 0 : (t > 2 ? 2 : t)];
	}
	float ringSeconds(int note) const {
		float d = std::exp2((p[EPP_DECAY] - 0.5f) * 3.3f);  // x0.32 .. x3.1
		if (model == EP_TINE)
			return d * 3.2f * std::exp2(-(static_cast<float>(note) - 48.f) / 20.f);
		return d * 1.4f * reed().ring * std::exp2(-(static_cast<float>(note) - 48.f) / 18.f);
	}
	float damperSeconds() const {
		return (0.025f + 0.5f * p[EPP_RELEASE] * p[EPP_RELEASE]) * reed().damper;
	}

	void strike(EpVoice& x, int note, float velocity, bool fresh) {
		const float v01 = clamp01(velocity);
		const float hard = clamp01(p[EPP_HAMMER]);
		const float f0 = noteHz(static_cast<float>(note) + (p[EPP_TUNE] - 0.5f));
		const float nyq = 0.42f * sr;
		const bool tine = model == EP_TINE;
		const ReedType& rt = reed();
		// The modes: fundamental, tone bar (tine) / the reed's twin, overtone.
		float ratio[3] = {1.f, tine ? 1.0021f : 2.0f, tine ? 6.27f : 6.3f};
		float ring = ringSeconds(note);
		float tauS[3] = {ring, tine ? ring * 1.35f : ring * 0.35f, (tine ? 0.10f : 0.06f * rt.overTau) * std::exp2(-(static_cast<float>(note) - 60.f) / 30.f)};
		// The strike: the overtone grows with the hammer and the velocity.
		float bright = 0.25f + 0.75f * hard * (0.35f + 0.65f * v01);
		float bell = clamp01(p[EPP_BELL]);
		float a[3] = {1.f, tine ? 0.10f : 0.06f, bell * bright * (tine ? 0.55f : 0.85f * rt.over)};
		for (int m = 0; m < 3; m++) {
			float f = f0 * ratio[m];
			if (f > nyq) {  // above what the rate holds: left out (no fold)
				a[m] = 0.f;
				f = nyq;
			}
			x.fb[m] = kTwoPi * f / osr;
			x.fr[m] = x.fb[m] * bendRatio;
			x.tau[m] = tauS[m] * osr;
			float r = std::exp(-1.f / x.tau[m]);
			x.cr[m] = r * std::cos(x.fr[m]);
			x.ci[m] = r * std::sin(x.fr[m]);
			// A re-strike adds to what still rings (the tine is struck as it moves).
			if (fresh) {
				x.re[m] = x.im[m] = 0.f;
			}
			x.amp[m] = a[m];
		}
		// The hammer's contact: 3 ms soft and slow .. 0.6 ms hard and fast.
		float contact = 0.0030f - 0.0024f * hard * (0.4f + 0.6f * v01);
		contact *= rt.contact;
		// (lot 26) No longer than half a period of the note (soft; a quarter, hard): 1.9 ms on every key
		// was a window whose first zero fell on the tine itself near 1 kHz (-22 dB at A5, -41 at A6). The
		// keys under C4 keep the contact they had.
		contact = std::fmin(contact, (0.2f + 100.f * std::fmin(contact, 0.003f)) / f0);
		x.hammerLen = contact * osr;
		x.hammerT = 0.f;
		x.push = 2.f / x.hammerLen;  // the window's area made 1: the mode's swing is its amp
		x.thump = 0.18f * rt.thump * v01 * v01 * (0.3f + 0.7f * hard);
		// The loudness of the strike (VELOCITY: from none to the instrument's).
		float vs = clamp01(p[EPP_VELOCITY]);
		float loud = (1.f - vs) * 0.7f + vs * (0.12f + 0.88f * std::pow(v01, 1.4f));
		// The swing on the pickup's curve: the strike, the pickup's distance,
		// less in the treble (shorter, stiffer tines / reeds).
		float pick = 0.15f + 1.05f * clamp01(p[EPP_PICKUP]);
		float treble = std::exp2(-(static_cast<float>(note) - 55.f) / 30.f);
		treble = treble > 1.6f ? 1.6f : treble;
		const float was = x.swing;
		x.swing = pick * loud * treble;
		if (!fresh)  // what still rings keeps its size under the new force
			for (int m = 0; m < 3; m++) {
				x.re[m] *= was / x.swing;
				x.im[m] *= was / x.swing;
			}
		float bark = clamp01(p[EPP_BARK]);
		if (tine) {
			x.u0 = 0.62f - 0.40f * bark;  // nearer the pole's middle: the curve bends more (the 2nd)
			float d = 1.f + x.u0 * x.u0;
			x.phi0 = 1.f / d;
			x.norm = d * d / (2.f * x.u0);  // the curve's slope at rest, made 1
		}
		else
			x.k = std::min(0.95f, (0.15f + 0.75f * bark) * rt.curve);
		// The level after the pickup: matched to the other engines of CANOPEE.
		x.level = (tine ? kTineLevel : kReedLevel * rt.level) / pick;
		x.note = note;
		x.gate = true;
		x.on = true;
		x.vel = v01;
		x.age = ++clock;
		x.fade = 1.f;
		x.fadeStep = 0.f;
	}

	void noteOn(int note, float velocity) {
		// The same key again: struck as it rings.
		for (EpVoice& x : v)
			if (x.on && x.note == note) {
				vm.start(static_cast<int>(&x - v), static_cast<int>(velocity * 127.f + 0.5f), true);  // (parnote)
				own.restrike(static_cast<int>(&x - v));  // (lot 19)
				strike(x, note, velocity, false);
				return;
			}
		EpVoice* pick = nullptr;
		for (EpVoice& x : v)
			if (!x.on) {
				pick = &x;
				break;
			}
		if (!pick) {
			// The quietest of the keys let go, else the oldest.
			float least = 1e9f;
			for (EpVoice& x : v)
				if (!x.gate && x.energy < least) {
					least = x.energy;
					pick = &x;
				}
			if (!pick) {
				uint32_t oldest = ~0u;
				for (EpVoice& x : v)
					if (x.age < oldest) {
						oldest = x.age;
						pick = &x;
					}
			}
			// What it played fades out apart (3 ms), no click.
			EpVoice& g = ghost[ghost[0].on ? (ghost[1].on ? (ghost[0].fade < ghost[1].fade ? 0 : 1) : 1) : 0];
			g = *pick;
			g.fadeStep = 1.f / (0.003f * osr);
			g.under = own.on ? own.level[pick - v] : 1.f;  // (lot 19)
		}
		vm.start(static_cast<int>(pick - v), static_cast<int>(velocity * 127.f + 0.5f), false);  // (parnote) the old one rings apart
		own.start(static_cast<int>(pick - v), false);  // (lot 19)
		strike(*pick, note, velocity, true);
	}
	void noteOff(int note) {
		for (EpVoice& x : v)
			if (x.on && x.gate && x.note == note) {
				x.gate = false;
				damp(x);
			}
	}
	void damp(EpVoice& x) {
		float t = damperSeconds() * osr;
		for (int m = 0; m < 3; m++) {
			float tm = m == 2 ? t * 0.5f : t;
			if (tm < x.tau[m]) {
				x.tau[m] = tm;
				float r = std::exp(-1.f / tm);
				x.cr[m] = r * std::cos(x.fr[m]);
				x.ci[m] = r * std::sin(x.fr[m]);
			}
		}
	}
	void allOff() {
		for (EpVoice& x : v)
			if (x.on && x.gate) {
				x.gate = false;
				damp(x);
			}
	}
	int gated() const {
		int n = 0;
		for (const EpVoice& x : v)
			n += x.on && x.gate;
		return n;
	}

	/// One oversampled sample of a voice: the tine's place through the pickup.
	float voiceStep(EpVoice& x) {
		float pos = 0.f;
		// The hammer's window: the strike enters through it.
		float w = 0.f;
		if (x.hammerT < x.hammerLen) {
			float t = x.hammerT / x.hammerLen;
			w = 0.5f - 0.5f * std::cos(kTwoPi * t);  // a raised cosine (sums to len/2)
			x.hammerT += 1.f;
		}
		for (int m = 0; m < 3; m++) {
			float nr = x.re[m] * x.cr[m] - x.im[m] * x.ci[m];
			float ni = x.re[m] * x.ci[m] + x.im[m] * x.cr[m];
			// The force of the hammer (its window) pushes each mode.
			nr += w * x.amp[m] * x.push;
			x.re[m] = nr;
			x.im[m] = ni;
			pos += ni;
		}
		pos *= x.swing;
		float y;
		if (model == EP_TINE) {
			float u = pos - x.u0;
			y = (1.f / (1.f + u * u) - x.phi0) * x.norm;
		}
		else {
			float t = x.k * pos;
			t = t / (1.f + std::fabs(t) * 1.05f);  // the gap never closes
			y = t / (1.f - t) / x.k;
		}
		// The felt of the hammer: a short dull knock.
		if (x.thump > 1e-5f) {
			x.thumpLp += 0.08f * (noise.next() * x.thump - x.thumpLp);
			x.thump *= 0.9985f;
			y += x.thumpLp;
		}
		// The pickup is AC: its DC (which follows the swing) out.
		float hp = y - x.dcX + 0.9993f * x.dcY;
		x.dcX = y;
		x.dcY = hp;
		float e = std::fabs(pos);
		x.energy += 0.001f * (e - x.energy);
		return hp * x.level;
	}

	void process(float& outL, float& outR) {
		if (++bendCount >= 16) {
			bendCount = 0;
			applyBend();
		}
		float sum[2] = {0.f, 0.f};
		for (int s = 0; s < 2; s++) {
			float acc = 0.f;
			for (EpVoice& x : v) {
				if (!x.on)
					continue;
				float y = voiceStep(x);
				if (vm.ampOn)
					y *= vm.amp(static_cast<int>(&x - v));
				if (own.on)  // (lot 19)
					y *= own.next(static_cast<int>(&x - v));
				acc += y;
			}
			for (EpVoice& g : ghost) {
				if (!g.on)
					continue;
				acc += voiceStep(g) * (g.fade * g.under);
				g.fade -= g.fadeStep;
				if (g.fade <= 0.f)
					g.on = false;
			}
			sum[s] = acc;
		}
		// Voices that have rung down are free.
		for (EpVoice& x : v)
			if (x.on && !x.gate && x.hammerT >= x.hammerLen && x.energy < 2e-5f && x.thump < 1e-5f)
				x.on = false;
		// --- the amp, at 2x: BASS, the REED's body, the tube, then down.
		float o2[4] = {};  // two used (the half-band takes four at 4x)
		for (int s = 0; s < 2; s++) {
			float xs = sum[s];
			float bass = (p[EPP_BASS] - 0.5f) * 2.f;  // -1 .. 1
			bassLp += onePole(220.f, osr) * (xs - bassLp);
			xs += bass * 1.2f * bassLp;
			if (model == EP_REED) {
				// The body of the stage piano's amp: a broad bump near 1 kHz.
				float c = onePole(1100.f, osr);
				bodyBp1 += c * (xs - bodyBp1);
				bodyBp2 += c * (bodyBp1 - bodyBp2);
				xs += 0.6f * reed().body * (bodyBp1 - bodyBp2);
			}
			float drive = clamp01(p[EPP_DRIVE]);
			if (drive > 0.f) {
				float g = 1.f + 12.f * drive * drive;
				float bias = 0.2f * drive;
				float y = softSat(g * xs * 0.25f + bias) - softSat(bias);
				xs = y * 4.f / (1.f + 0.6f * (g - 1.f) / (1.f + 0.15f * (g - 1.f)));
				float hp = xs - dcDrive + 0.9995f * dcDriveY;
				dcDrive = xs;
				dcDriveY = hp;
				xs = hp;
			}
			o2[s] = xs;
		}
		float mono = down.down(o2);
		// TONE: the treble of the amp.
		if (p[EPP_TONE] != toneAt) {
			toneAt = p[EPP_TONE];
			toneX = std::exp2(clamp01(p[EPP_TONE]) * 4.3f);
		}
		float fc = 900.f * toneX;  // 0.9 .. 18 kHz
		toneLp[0] += onePole(fc, sr) * (mono - toneLp[0]);
		mono = toneLp[0];
		// The tremolo.
		float rate = 0.5f + 8.5f * p[EPP_TREMRATE] * p[EPP_TREMRATE];
		tremPhase += rate / sr;
		tremPhase -= std::floor(tremPhase);
		float depth = clamp01(p[EPP_TREMDEPTH] + wheel + 0.6f * pressure);
		float s = std::sin(kTwoPi * tremPhase);
		float gl, gr;
		if (p[EPP_TREMMODE] < 0.5f) {  // PAN: left and right in turn
			gl = 1.f - depth * (0.5f + 0.5f * s);
			gr = 1.f - depth * (0.5f - 0.5f * s);
			float comp = 1.f / (1.f - 0.5f * depth);
			gl *= comp;
			gr *= comp;
		}
		else {
			gl = gr = 1.f - depth * 0.5f * (1.f + s) * 0.85f;
		}
		float lvl = p[EPP_LEVEL] < 0.f ? 0.f : (p[EPP_LEVEL] > 2.f ? 2.f : p[EPP_LEVEL]);
		outL = outputStage(mono * gl * lvl);
		outR = outputStage(mono * gr * lvl);
		if (!std::isfinite(outL) || !std::isfinite(outR)) {
			reset();
			outL = outR = 0.f;
		}
	}
};

// =============================================================================
// The tonewheel organ
// =============================================================================
enum OrganParam {
	OGP_DRAW0,  // .. OGP_DRAW0 + 8: the nine drawbars, 0 .. 8
	OGP_PERC = OGP_DRAW0 + 9,  // OFF / ON
	OGP_PERCHARM,   // 2ND / 3RD
	OGP_PERCDECAY,  // 0 .. 1 (FAST .. SLOW, continuous)
	OGP_PERCSOFT,   // NORM / SOFT
	OGP_CLICK,      // 0 .. 1
	OGP_VIBMODE,    // OFF V1 V2 V3 C1 C2 C3
	OGP_DRIVE,      // the preamp's tube
	OGP_LEAK,       // the wheels' leakage
	OGP_SWELL,      // the expression pedal 0 .. 1 (the wheel of the MOD tab)
	OGP_TONE,       // the treble
	OGP_VELOCITY,   // velocity -> loudness (0 = the organ's: none)
	OGP_TUNE,       // +-50 cents
	OGP_SCAN,       // the scanner's speed (6.9 Hz in the middle)
	OGP_LEVEL,      // 0 .. 2
	OGP_COUNT
};
/// The organ's bus, matched to the other engines (tests/test_sons2_claviers.cpp).
constexpr float kOrganBus = 0.9f;
constexpr int kWheels = 91;
constexpr int kWheelLowest = 24;  // C1
constexpr int kOrganLowest = 36, kOrganHighest = 96;  // 61 keys, C2 .. C7
constexpr int kOrganKeys = kOrganHighest - kOrganLowest + 1;
/// Semitones of each drawbar above the 8'.
constexpr int kFootage[9] = {-12, 7, 0, 12, 19, 24, 28, 31, 36};

struct OrganEngine {
	float sr = 48000.f;
	float p[OGP_COUNT] = {};
	// The wheels: phasors (cos, sin) and their step.
	float wc[kWheels] = {}, ws[kWheels] = {}, stc[kWheels] = {}, sts[kWheels] = {};
	float leakW[kWheels] = {};
	// The keys: their nine contacts (gain now, the target, the delay before
	// it moves) and their wheels.
	struct Key {
		bool down = false;
		bool live = false;  // a contact still moving or closed
		bool tail = false;  // (lot 19) let go, its contacts closed until the added Release is down
		float vel = 1.f;
		float g[9] = {};
		float target[9] = {};
		int wait[9] = {};
		int16_t wheel[9] = {};
		float click = 0.f;
	} key[kOrganKeys];
	ownpoly::AddedEnv<kOrganKeys> own;  // (lot 19) Attack and Release, a key each
	int held = 0;
	float drawNow[9] = {};
	float percEnv = 0.f, percCoef = 0.999f;
	bool percRise = false;  // struck again while a contact still closes: up in 1 ms
	float busGain = 1.f;
	// (corr3) settings and the exp(), exp2(), pow() they give, made again when they move
	float percAt = -1.f, percSr = 0.f, percE = 0.f, scanAt = -1.f, scanX = 1.f, toneAt = -1.f, toneX = 1.f, powAt = 0.f, powX = 1.f;
	float contactStep = 1.f;
	Noise noise;
	// The scanner.
	static constexpr int kScan = 1024;
	float scanBuf[kScan] = {};
	int scanW = 0;
	float scanPhase = 0.f, scanLp = 0.f;
	// The preamp.
	halfband::Oversampler os;
	float toneLp = 0.f, dcX = 0.f, dcY = 0.f;
	float clickLp = 0.f, clickHp = 0.f;
	float pressure = 0.f;
	float tuneNow = -100.f;

	OrganEngine() {
		os.setFactor(2);
		// The leakage of each wheel: fixed, as the wiring of one instrument.
		Noise n;
		for (int w = 0; w < kWheels; w++)
			leakW[w] = 0.5f + 0.5f * std::fabs(n.next());
		for (int k = 0; k < kOrganKeys; k++)
			for (int d = 0; d < 9; d++) {
				int note = kOrganLowest + k + kFootage[d];
				while (note > kWheelLowest + kWheels - 1)
					note -= 12;  // the top folds back
				while (note < kWheelLowest)
					note += 12;
				key[k].wheel[d] = static_cast<int16_t>(note - kWheelLowest);
			}
		setSampleRate(48000.f);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		tuneNow = -100.f;
		retune();
		for (int w = 0; w < kWheels; w++) {
			float ph = 0.37f * static_cast<float>(w * w % 97);  // the wheels are not aligned
			wc[w] = std::cos(ph);
			ws[w] = std::sin(ph);
		}
		os.setFactor(2);
		reset();
	}
	float bendSemis = 0.f;  // CANOPEE's Fine and the bend of a link (Host::bendSet)
	void retune() {
		float t = p[OGP_TUNE] - 0.5f + bendSemis;
		if (t == tuneNow)
			return;
		tuneNow = t;
		for (int w = 0; w < kWheels; w++) {
			float f = noteHz(static_cast<float>(kWheelLowest + w) + t);
			if (f > 0.45f * sr)
				f = 0.45f * sr;
			float a = kTwoPi * f / sr;
			stc[w] = std::cos(a);
			sts[w] = std::sin(a);
		}
	}
	int8_t at[128];  // (corr3) the key of the manual each note holds, -1 = none (two notes an octave apart may share one)
	void reset() {
		std::memset(at, -1, sizeof(at));
		for (Key& k : key) {
			k.down = k.live = k.tail = false;
			for (int d = 0; d < 9; d++)
				k.g[d] = k.target[d] = 0.f;
		}
		own.clear();
		held = 0;
		percEnv = 0.f;
		percRise = false;
		std::memset(scanBuf, 0, sizeof(scanBuf));
		os.reset();
		toneLp = dcX = dcY = clickLp = clickHp = scanLp = 0.f;
	}
	static int keyOf(int note) {
		while (note < kOrganLowest)
			note += 12;
		while (note > kOrganHighest)
			note -= 12;
		return note - kOrganLowest;
	}
	void noteOn(int note, float velocity) {
		Key& k = key[keyOf(note)];
		if (note >= 0 && note < 128)
			at[note] = static_cast<int8_t>(keyOf(note));
		if (k.down)
			return;
		own.start(static_cast<int>(&k - key), k.live);  // (lot 19)
		k.tail = false;
		k.down = true;
		k.live = true;
		k.vel = clamp01(velocity);
		// The contacts close one after another: up to 6 ms scattered at full CLICK.
		float click = clamp01(p[OGP_CLICK]);
		float spread = (0.001f + 0.004f * click) * sr;
		for (int d = 0; d < 9; d++) {
			k.target[d] = 1.f;
			k.wait[d] = static_cast<int>((0.5f + 0.5f * noise.next()) * spread);
		}
		k.click = click * (0.25f + 0.75f * k.vel);
		// Single trigger: only when no key was held.
		if (held == 0 && p[OGP_PERC] >= 0.5f) {
			const int d = p[OGP_PERCHARM] >= 0.5f ? 4 : 3;
			percRise = false;
			for (const Key& o : key)
				percRise = percRise || (o.live && o.g[d] > 0.f);  // a contact still closing: 1 ms up, no step in it
			if (!percRise)
				percEnv = 1.f;
		}
		held++;
	}
	void noteOff(int note) {
		Key& k = key[keyOf(note)];
		if (note >= 0 && note < 128)
			at[note] = -1;
		for (int8_t other : at)
			if (other == keyOf(note))
				return;  // (corr3) another finger holds it
		if (!k.down)
			return;
		k.down = false;
		held = held > 0 ? held - 1 : 0;
		if (own.releases()) {  // (lot 19) Release: the contacts stay closed under it
			own.stop(static_cast<int>(&k - key));
			k.tail = true;
			return;
		}
		open(k);
		k.click = 0.4f * clamp01(p[OGP_CLICK]);
	}
	/// The nine contacts of a key open, one after another.
	void open(Key& k) {
		float spread = 0.002f * sr;
		for (int d = 0; d < 9; d++) {
			k.target[d] = 0.f;
			k.wait[d] = static_cast<int>((0.5f + 0.5f * noise.next()) * spread);
		}
	}
	void allOff() {
		std::memset(at, -1, sizeof(at));
		for (int n = 0; n < kOrganKeys; n++)
			if (key[n].down)
				noteOff(kOrganLowest + n);
	}
	int gated() const { return held; }

	int retuneCount = 0;
	void process(float& outL, float& outR) {
		if (++retuneCount >= 32) {  // a bend moving every sample: 91 wheels retuned every 32
			retuneCount = 0;
			retune();
		}
		// The wheels turn (renormalized: their radius stays 1).
		for (int w = 0; w < kWheels; w++) {
			float c = wc[w] * stc[w] - ws[w] * sts[w];
			float s = wc[w] * sts[w] + ws[w] * stc[w];
			float g = 1.5f - 0.5f * (c * c + s * s);
			wc[w] = c * g;
			ws[w] = s * g;
		}
		const bool perc = p[OGP_PERC] >= 0.5f;
		const bool soft = p[OGP_PERCSOFT] >= 0.5f;
		// The drawbars glide (no zipper when they are turned).
		float total2 = 0.f;
		for (int d = 0; d < 9; d++) {
			float t = p[OGP_DRAW0 + d] / 8.f;
			t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
			if (d == 8 && perc)
				t = 0.f;  // the 1' gives its contact to the percussion
			drawNow[d] += 0.002f * (t - drawNow[d]);
			total2 += drawNow[d] * drawNow[d];
		}
		const float percDrawbars = perc && !soft ? 0.71f : 1.f;  // NORMAL: -3 dB on the drawbars
		const int percD = p[OGP_PERCHARM] >= 0.5f ? 4 : 3;     // 2 2/3' or 4'
		const float step = 1.f / (0.00008f + 0.003f * (1.f - clamp01(p[OGP_CLICK]))) / sr;  // the contact's travel
		float bus[9] = {};
		float percBus = 0.f, clickIn = 0.f, load = 0.f;
		const float vs = clamp01(p[OGP_VELOCITY]);
		for (int n = 0; n < kOrganKeys; n++) {
			Key& k = key[n];
			if (!k.live)
				continue;
			bool moving = false;
			float kv = 1.f - vs + vs * k.vel;
			// (lot 19) The added Attack and Release; silent at last, the contacts open unheard.
			float env = 1.f;
			if (own.on) {
				env = own.next(n);
				kv *= env;
			}
			if (k.tail && (!own.on || own.shut(n))) {
				k.tail = false;
				open(k);
			}
			for (int d = 0; d < 9; d++) {
				if (k.wait[d] > 0) {
					k.wait[d]--;
					moving = true;
				}
				else if (k.g[d] != k.target[d]) {
					float was = k.g[d];
					k.g[d] += k.target[d] > k.g[d] ? step : -step;
					if ((was < k.target[d]) != (k.g[d] < k.target[d]))
						k.g[d] = k.target[d];
					moving = true;
				}
				if (k.g[d] > 0.f) {
					bus[d] += ws[k.wheel[d]] * k.g[d] * kv;
					moving = true;
				}
			}
			if (perc)  // let go too: its contact closes it
				percBus += ws[k.wheel[percD]] * k.g[percD] * kv;
			if (k.click > 1e-4f) {
				clickIn += k.click * env;
				k.click *= 0.995f;
			}
			if (k.down || k.tail)
				load += env;
			k.live = moving || k.down || k.tail;
		}
		// The organ's sound: the drawbars over their buses.
		float x = 0.f;
		for (int d = 0; d < 9; d++)
			x += drawNow[d] * bus[d];
		x *= percDrawbars;
		// The percussion.
		float pd = clamp01(p[OGP_PERCDECAY]);
		float percT = 0.18f + 1.1f * pd * pd;  // seconds to 1/e: FAST .. SLOW
		if (percRise) {
			percEnv += 1.f / (0.001f * sr);
			if (percEnv >= 1.f) {
				percEnv = 1.f;
				percRise = false;
			}
		}
		else {
			if (percT != percAt || sr != percSr) {
				percAt = percT, percSr = sr;
				percE = std::exp(-1.f / (percT * sr));
			}
			percEnv *= percE;
		}
		x += percBus * percEnv * (soft ? 0.5f : 1.0f);
		// The contacts' noise.
		float nz = noise.next() * clickIn;
		clickHp += 0.3f * (nz - clickHp);
		x += 0.12f * (nz - clickHp);
		// The leakage of all the wheels (only while keys sound).
		float leak = clamp01(p[OGP_LEAK]);
		if (leak > 0.f && load > 0.f) {
			float lsum = 0.f;
			for (int w = 0; w < kWheels; w++)
				lsum += ws[w] * leakW[w];
			x += leak * 0.004f * lsum * (own.on && load < 1.f ? load : 1.f);  // (lot 19) it comes and goes with them
		}
		// The load of the generator: past three full keys the bus grows slower.
		float loadPow = load * (total2 > 0.f ? total2 : 0.f);
		if (loadPow > 3.f && loadPow != powAt) {
			powAt = loadPow;
			powX = std::pow(3.f / loadPow, 0.4f);
		}
		float target = loadPow > 3.f ? powX : 1.f;
		busGain += 0.0008f * (target - busGain);
		x *= kOrganBus * busGain;
		// The scanner.
		scanBuf[scanW] = x;
		int mode = static_cast<int>(std::lround(p[OGP_VIBMODE]));
		mode = mode < 0 ? 0 : (mode > 6 ? 6 : mode);
		float y = x;
		if (mode > 0) {
			if (p[OGP_SCAN] != scanAt) {
				scanAt = p[OGP_SCAN];
				scanX = std::exp2((p[OGP_SCAN] - 0.5f) * 1.2f);
			}
			float rate = 6.86f * scanX;
			scanPhase += rate / sr;
			scanPhase -= std::floor(scanPhase);
			float tri = scanPhase < 0.5f ? 4.f * scanPhase - 1.f : 3.f - 4.f * scanPhase;  // -1 .. 1
			static const float kDepthMs[4] = {0.f, 0.30f, 0.55f, 1.05f};
			int depth = mode > 3 ? mode - 3 : mode;
			float delay = (0.15f + 0.5f * kDepthMs[depth] * (1.f + tri)) * 0.001f * sr + 1.f;
			int i = static_cast<int>(delay);
			float f = delay - static_cast<float>(i);
			float a = scanBuf[(scanW - i + kScan) & (kScan - 1)], b = scanBuf[(scanW - i - 1 + kScan) & (kScan - 1)];
			float vib = a + f * (b - a);
			// The line of the scanner rolls the treble off a little.
			scanLp += onePole(7000.f, sr) * (vib - scanLp);
			y = mode > 3 ? 0.5f * (x + scanLp) * 1.3f : scanLp;
		}
		scanW = (scanW + 1) & (kScan - 1);
		// The preamp: the swell, then the tube at 2x.
		float swell = clamp01(p[OGP_SWELL] + 0.5f * pressure);
		float vol = 0.25f + 0.75f * swell;
		float drive = clamp01(p[OGP_DRIVE]);
		float in = y * vol;
		{
			float g = 1.f + 20.f * drive * drive;
			float bias = 0.22f * drive;
			float up[4] = {}, dn[4] = {};
			os.up(in * 0.25f, up);
			for (int k = 0; k < os.factor; k++)
				dn[k] = drive > 0.f ? softSat(g * up[k] + bias) - softSat(bias) : up[k];
			float o = os.down(dn);
			o = o * 4.f / (drive > 0.f ? (1.f + 0.6f * (g - 1.f) / (1.f + 0.13f * (g - 1.f))) : 1.f);
			float hp = o - dcX + 0.9995f * dcY;
			dcX = o;
			dcY = hp;
			in = hp;
		}
		if (p[OGP_TONE] != toneAt) {
			toneAt = p[OGP_TONE];
			toneX = std::exp2(clamp01(p[OGP_TONE]) * 3.6f);
		}
		float fc = 1500.f * toneX;  // 1.5 .. 18 kHz
		toneLp += onePole(fc, sr) * (in - toneLp);
		float lvl = p[OGP_LEVEL] < 0.f ? 0.f : (p[OGP_LEVEL] > 2.f ? 2.f : p[OGP_LEVEL]);
		float o = outputStage(toneLp * lvl);
		if (!std::isfinite(o)) {
			reset();
			o = 0.f;
		}
		outL = outR = o;
	}
};

}  // namespace keys
}  // namespace canopee
