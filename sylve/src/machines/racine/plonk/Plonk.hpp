// Plonk: the engine. Free of <rack.hpp>.
//
// Sources: [Manual] Intellijel, Plonk manual, firmware 1.16, rev. 2020.11.08
// (ref/plonk_manual_v1.16.pdf); [Chromaphone] Applied Acoustics Systems,
// Chromaphone 3 user manual (ref/chromaphone3_manual.pdf), the plug-in whose
// engine Plonk carries [Manual p.8]; [JOS] J. O. Smith, Physical Audio Signal
// Processing, "Modal Representation". The firmware is closed: this is a clone
// of behaviour, built from the manual and from the textbook physics of the
// objects (dsp/Modes.hpp). Every time or frequency the manual does not give
// is marked (est.) and its law is in dsp/Panel.hpp.
//
// Signal path [Manual p.13-17, 22]:
//
//   mallet (a pulse) ----\                      ,-> voice 1 -.
//                         mix --> object (modes) |            +--> output gain
//   noise -> LP -> HP --/        pitch envelope  '-> voice 2 -'    saturation
//     noise envelope (AR / AHR)                                    bitcrusher
//                                                                  limiter --> OUT
//
// Two voices [Manual p.7, 17]: with Polyphony 2 a new strike goes to the other
// voice and the first one rings out, its modulation "locked at its last
// value"; the X, Y, MOD and DECAY controls and the pitch move the newest voice
// only. With Polyphony 1 the sounding voice is choked. A choked voice is
// faded in 2 ms (est.) on a spare slot, so the engine has four slots for two
// voices.
//
// The object is a bank of up to 64 two-pole resonators, one per partial, in
// complex (phasor) form: z <- r e^{i w} z + g x, out = Im z. A strike sets the
// partials ringing with the amplitudes the hit position gives them; the
// frequency can move while they ring (pitch envelope, R Pitch, the pitch
// input while TRIG is high) without a click, because a phasor keeps its
// energy when its angle changes.
#pragma once
#include "Modes.hpp"
#include "Panel.hpp"

#include <cstdint>
#include <cstring>

namespace plonk {

constexpr int kSlots = 128;      // "Plonk stores up to 128 patches" [Manual p.8]
constexpr int kVoiceSlots = 4;   // two voices and their fading tails
constexpr int kBlock = 16;       // control rate: every 16 samples (est.)

/** One of the 128 preset slots of the module. */
struct Slot {
	bool used = false;
	char name[17] = {};
	float v[P_COUNT] = {};
};

/** What the module reads from the panel and the jacks, each sample. */
struct Controls {
	float* params = nullptr;  // P_COUNT values; Randomize writes into it
	float pitchCv = 0.f;      // PITCH input, 1 V/octave
	float trig = 0.f;         // TRIG input
	bool button = false;      // the TRIGGER button
	float xCv = 0.f, yCv = 0.f, modCv = 0.f, decayCv = 0.f;
	float vel = 5.f;          // VEL input; normalled to +5 V [Manual p.12]
	bool velPatched = false;
};

struct Outputs {
	float out = 0.f;
	float voiceLevel[2] = {};  // the two LEDs by the display [Manual p.11]
	bool triggered = false;    // a strike happened this sample
	bool randomized = false;   // Randomize rewrote the parameters
};

/** The values a voice is playing, in the units of the menus. */
struct VoiceValues {
	float t[T_COUNT] = {};  // the targets of X, Y and MOD; T_RPITCH in units
	int type = STRING;
	bool ahr = false;
	float lowCut = 0.f;   // R Low Cut: not a destination of X, Y or MOD
	float outGain = 0.f;
};

/** Zero-delay-feedback state-variable filter (Simper), 12 dB/octave. */
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float a1 = 0.f, a2 = 0.f, a3 = 0.f, k = 1.f;

	void set(float hz, float q, float sr) {
		float g = std::tan(3.14159265f * clampf(hz, 10.f, 0.45f * sr) / sr);
		k = 1.f / q;
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	/** Returns the low pass; `high` receives the high pass. */
	float process(float x, float& high) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		high = x - k * v1 - v2;
		return v2;
	}
	void reset() {
		ic1 = ic2 = 0.f;
	}
};

struct Voice {
	bool active = false;
	bool choking = false;      // stolen or choked: fading out
	bool gate = false;         // the gate that struck it is still high (AHR)
	int id = 0;                // which of the two LEDs
	uint32_t serial = 0;       // order of the strikes
	VoiceValues vals;
	bool fromSlot = false;     // Preset Step chose another preset for it
	float slotV[P_COUNT];
	float semis = 0.f;         // pitch from the knob, the input and the octave
	float decayScale = 1.f;    // the DECAY knob and input
	float strength = 1.f;      // velocity

	// The object
	int nModes = 0;
	float zr[kMaxModes], zi[kMaxModes];
	float cr[kMaxModes], ci[kMaxModes];
	float g[kMaxModes];        // excitation gain of each partial
	float gn[kMaxModes];       // and its share of the noise
	// What the partials were last computed for
	int keyType = -1;
	float keyPos = -1.f, keyLow = -1.f, keyInh = -99.f, keyTone = -99.f, keyDecay = -1.f, keyHz = -1.f;
	// (lot 0812E voix) exp2() of the pitch and pow() of the decay, kept while their argument stands
	float pitchAt = __builtin_nanf(""), pitchRatio = 1.f, decayAt = __builtin_nanf(""), decaySec = 0.f;
	bool chokeRes = false;

	// Pitch envelope: linear, from its amount to zero [Manual p.17]
	int penvAt = 0, penvLen = 0;

	// Mallet: a half-sine pulse of unit area (est.)
	int malletAt = 0, malletLen = 0;
	float malletAmp = 0.f;

	// Noise
	enum Stage { N_OFF, N_ATTACK, N_HOLD, N_DECAY, N_CHOKE };
	Stage stage = N_OFF;
	float env = 0.f;
	float noiseAmp = 0.f;
	float kAttack = 0.f, kDecay = 0.f, density = 1.f, clickAmp = 1.f;
	float lpHz = 20000.f, hpHz = 20.f, lpOct = 0.f, hpOct = 0.f, lpQ = 0.5f, hpQ = 0.5f;
	Svf lp, hp;
	float level = 0.f;         // follower for the LEDs

	void clear() {
		std::memset(zr, 0, sizeof zr);
		std::memset(zi, 0, sizeof zi);
		std::memset(cr, 0, sizeof cr);
		std::memset(ci, 0, sizeof ci);
		std::memset(g, 0, sizeof g);
		std::memset(gn, 0, sizeof gn);
		std::memset(slotV, 0, sizeof slotV);
		active = choking = gate = fromSlot = chokeRes = false;
		id = 0;
		serial = 0;
		semis = 0.f;
		decayScale = strength = 1.f;
		nModes = 0;
		keyType = -1;
		keyPos = keyLow = keyDecay = keyHz = -1.f;
		keyInh = keyTone = -99.f;
		penvAt = penvLen = malletAt = malletLen = 0;
		malletAmp = noiseAmp = env = level = 0.f;
		stage = N_OFF;
		lp.reset();
		hp.reset();
	}

	Voice() {
		clear();
	}
};

struct Engine {
	float sr = 48000.f;
	Voice voices[kVoiceSlots];
	Slot slots[kSlots];
	int currentSlot = -1;      // the preset last loaded, -1 if none

	uint32_t serial = 0;
	int newest = -1;
	int blockCount = 0;
	bool gateHigh = false;
	bool modHigh = false;
	int pending = -1;          // samples before a delayed strike fires
	uint32_t rng = 0x12345678u;
	float limEnv = 0.f;
	float volume = 1.f;
	float chokeK = 0.f;
	float trigLed = 0.f;

	/** Volts out of the object for a partial of unit amplitude (est.:
	calibrated so that the blank panel, struck, peaks near 5 V). */
	static constexpr float kVolts = 3.f;
	/** The output limiter [Manual p.22]: its ceiling (est.: 5 V, the level of
	Eurorack audio) and release (est.). */
	static constexpr float kLimit = 5.f;

	Engine() {
		setSampleRate(48000.f);
		ModeTables::get();
	}

	void setSampleRate(float s) {
		sr = s;
		chokeK = std::exp(-1.f / (0.002f * sr));
		noiseR = std::exp(-1.f / (0.05f * sr));
		levelK = std::exp(-1.f / (0.05f * sr));
		limitK = std::exp(-1.f / (0.03f * sr));
		volumeK = 1.f - std::exp(-1.f / (0.002f * sr));
		for (Voice& v : voices)
			v.keyHz = -1.f;  // recompute the partials at the new rate
	}

	void reset() {
		for (Voice& v : voices)
			v.clear();
		newest = -1;
		gateHigh = modHigh = false;
		pending = -1;
		limEnv = 0.f;
	}

	float random01() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (rng >> 8) * (1.f / 16777216.f);
	}

	// -----------------------------------------------------------------------
	// The values a voice plays: the stored parameters (or the preset chosen by
	// Preset Step), morphed, then moved by X, Y and MOD.
	// -----------------------------------------------------------------------
	void resolve(const Controls& c, const Voice* v, VoiceValues& out) const {
		const float* p = c.params;
		const float* base = (v && v->fromSlot) ? v->slotV : p;
		float b[P_COUNT];
		std::memcpy(b, base, sizeof b);
		int modDest = kModDest[clampi(whole(p[P_MOD_DEST]), 0, kModDestCount - 1)];
		float modAmount = clampf(c.modCv * p[P_MOD_ATT] / 5.f, -1.f, 1.f);
		if (modDest == M_MORPH) {
			// "any CV received at the MOD input will morph between the values
			// of the currently loaded preset and the one you just selected";
			// not the resonator type [Manual p.21]. 0 V to +5 V (est.).
			int to = clampi(whole(p[P_MORPH_TO]) - 1, 0, kSlots - 1);
			float target[P_COUNT];
			if (slots[to].used)
				std::memcpy(target, slots[to].v, sizeof target);
			else
				defaultParams(target);
			float t = clampf(modAmount, 0.f, 1.f);
			for (int id = 0; id < P_COUNT; id++) {
				if (!isSoundParam(id) || id == P_R_TYPE || id == P_POLYPHONY)
					continue;
				if (kParams[id].steps && kParams[id].max - kParams[id].min <= 1.f)
					b[id] = t < 0.5f ? b[id] : target[id];
				else
					b[id] = b[id] + (target[id] - b[id]) * t;
			}
		}
		for (int k = 0; k < T_COUNT; k++)
			out.t[k] = kTargetParam[k] >= 0 ? b[kTargetParam[k]] : 0.f;
		// Saturation and the bitcrusher are settings of the output, not of the
		// preset: they come from the panel.
		out.t[T_SAT] = p[P_SATURATION];
		out.t[T_BITS] = p[P_BITCRUSH];
		// "The modulation knob and CV input is then summed with the value of
		// the selected exciter or object parameter" [Manual p.18]; the depth
		// is the offset at the full range of the control.
		float xAmount = clampf(p[P_XKNOB] + c.xCv * p[P_X_ATT] / 5.f, -1.f, 1.f);
		float yAmount = clampf(p[P_YKNOB] + c.yCv * p[P_Y_ATT] / 5.f, -1.f, 1.f);
		out.t[kXYDest[clampi(whole(p[P_X_DEST]), 0, kXYDestCount - 1)]] += xAmount * depthUnits(whole(p[P_X_DEPTH]));
		out.t[kXYDest[clampi(whole(p[P_Y_DEST]), 0, kXYDestCount - 1)]] += yAmount * depthUnits(whole(p[P_Y_DEPTH]));
		if (modDest < T_COUNT)
			out.t[modDest] += modAmount * depthUnits(whole(p[P_MOD_DEPTH]));
		for (int k = 0; k < T_COUNT; k++) {
			int id = kTargetParam[k];
			if (id >= 0)
				out.t[k] = clampf(out.t[k], kParams[id].min, kParams[id].max);
		}
		out.type = clampi(whole(b[P_R_TYPE]), 0, NUM_TYPES - 1);
		out.ahr = b[P_N_ENV_TYPE] > 0.5f;
		out.lowCut = b[P_R_LOWCUT];
		out.outGain = b[P_OUT_GAIN];
	}

	static int clampi(int v, int lo, int hi) {
		return v < lo ? lo : (v > hi ? hi : v);
	}

	/** Semitones above C4 of the newest voice: octave, PITCH knob (+/-2
	octaves, or chromatic steps with Quantize) [Manual p.13], PITCH input. */
	static float semitones(const float* p, float cv) {
		float knob = 24.f * p[P_PITCH];
		if (p[P_QUANTIZE] > 0.5f)
			knob = std::round(knob);
		return 12.f * (whole(p[P_OCTAVE]) - 4) + knob + 12.f * cv;
	}


	/** DECAY knob plus its input: "scales the overall sound decay time by
	scaling both the noise envelope decay and the resonator decay times",
	100 % fully clockwise [Manual p.11]; the input is an offset of +/-5 V
	[Manual p.12], +/-100 % (est.). */
	static float decayScaleOf(const Controls& c) {
		const float* p = c.params;
		return clampf(p[P_DECAY] + c.decayCv * p[P_DECAY_ATT] / 5.f, 0.f, 1.f);
	}

	// -----------------------------------------------------------------------
	// The partials of a voice
	// -----------------------------------------------------------------------
	void updateModes(Voice& v) {
		const ModeTables& tab = ModeTables::get();
		const VoiceValues& s = v.vals;
		float penv = 0.f;
		if (v.penvAt < v.penvLen)
			penv = penvSemitones(s.t[T_PENVAMT]) * (1.f - (float) v.penvAt / v.penvLen);
		const float pitchX = (v.semis + s.t[T_RPITCH] * kPitchUnitSemitones + penv) / 12.f;
		if (pitchX != v.pitchAt) {  // (lot 0812E voix)
			v.pitchAt = pitchX;
			v.pitchRatio = std::exp2(pitchX);
		}
		float hz = kFreqC4 * v.pitchRatio;
		hz = clampf(hz, 1.f, 0.45f * sr);
		// "Resonator Decay ... affects all partials equally" [Manual p.16]
		if (s.t[T_RDECAY] != v.decayAt) {  // (lot 0812E voix)
			v.decayAt = s.t[T_RDECAY];
			v.decaySec = decaySeconds(v.decayAt);
		}
		float decay = std::max(v.decaySec * v.decayScale, 0.002f);
		bool gainKey = s.type != v.keyType || s.t[T_RPOS] != v.keyPos || s.t[T_RINH] != v.keyInh || s.lowCut != v.keyLow;
		bool rateKey = gainKey || hz != v.keyHz || decay != v.keyDecay || s.t[T_RTONE] != v.keyTone;
		if (!rateKey)
			return;
		int t = s.type;
		int count = tab.count[t];
		float e = inharmExponent(s.t[T_RINH]);
		float m = toneExponent(s.t[T_RTONE]);
		if (gainKey) {
			float pos = clampf(s.t[T_RPOS], 0.f, 127.f) / 127.f * (kPositions - 1);
			int p0 = std::min((int) pos, kPositions - 2);
			float pf = pos - p0;
			float lowCut = lowCutHarmonic(s.lowCut);
			double norm = 0.0;
			for (int k = 0; k < count; k++) {
				float ratio = std::pow(tab.ratio[t][k], e);
				// A tilt of -3 dB per doubling of the frequency of the partial
				// (est.: between the displacement, -6 dB, and the velocity,
				// 0 dB, of an object struck by a force pulse).
				float shape = (tab.shape[t][p0][k] + (tab.shape[t][p0 + 1][k] - tab.shape[t][p0][k]) * pf) / std::sqrt(ratio);
				norm += (double) shape * shape;
				// R Low Cut: a 24 dB/octave Butterworth low cut [Chromaphone
				// p.45], applied partial by partial so it follows the pitch.
				float cut = 1.f;
				if (lowCut > 0.f) {
					float x = ratio / lowCut;
					float x4 = x * x * x * x;
					cut = x4 / std::sqrt(1.f + x4 * x4);
				}
				v.g[k] = shape * cut;
			}
			// About the same loudness whatever the object and the hit position
			// (est.): the amplitudes are scaled to a unit sum of squares.
			float inv = norm > 1e-9 ? (float) (1.0 / std::sqrt(norm)) : 0.f;
			for (int k = 0; k < count; k++)
				v.g[k] *= inv;
		}
		int n = 0;
		for (int k = 0; k < count; k++) {
			float ratio = std::pow(tab.ratio[t][k], e);
			float f = hz * ratio;
			if (f >= 0.47f * sr)
				break;
			// R Tone: the decay of a partial against its frequency
			float t60 = clampf(decay * std::pow(ratio, m), 0.002f, 120.f);
			float r = std::exp(-6.9077553f / (t60 * sr));
			float w = 2.f * 3.14159265f * f / sr;
			v.cr[k] = r * std::cos(w);
			v.ci[k] = r * std::sin(w);
			// The noise feeds each partial in proportion to how long it rings,
			// up to 50 ms (est.), so that a long object under a sustained noise
			// does not grow without bound: sqrt(1 - r^2) keeps the variance of
			// the partial at that of the noise.
			float rEff = std::min(r, noiseR);
			v.gn[k] = std::sqrt(1.f - rEff * rEff);
			n = k + 1;
		}
		for (int k = n; k < v.nModes; k++)
			v.zr[k] = v.zi[k] = 0.f;
		v.nModes = n;
		v.keyType = s.type;
		v.keyPos = s.t[T_RPOS];
		v.keyInh = s.t[T_RINH];
		v.keyLow = s.lowCut;
		v.keyHz = hz;
		v.keyDecay = decay;
		v.keyTone = s.t[T_RTONE];
	}

	void updateNoise(Voice& v) {
		const VoiceValues& s = v.vals;
		v.kAttack = 1.f / std::max(noiseAttackSeconds(s.t[T_NATK]) * sr, 1.f);
		v.kDecay = std::exp(-6.9077553f / std::max(noiseDecaySeconds(s.t[T_NDEC]) * v.decayScale * sr, 1.f));
		v.density = densityHz(s.t[T_NDENS]) / sr;
		// A click of a sparse noise is louder, so that the power stays that
		// of the white noise (est.), up to 18 dB; sqrt(3): unit variance.
		v.clickAmp = 1.7320508f * std::min(1.f / std::sqrt(std::min(v.density, 1.f)), 8.f);
		v.lpHz = cutoffHz(s.t[T_LPCUT]);
		v.hpHz = cutoffHz(s.t[T_HPCUT]);
		v.lpOct = envOctaves(s.t[T_LPENV]);
		v.hpOct = envOctaves(s.t[T_HPENV]);
		v.lpQ = filterQ(s.t[T_LPQ]);
		v.hpQ = filterQ(s.t[T_HPQ]);
	}

	// -----------------------------------------------------------------------
	// A strike
	// -----------------------------------------------------------------------
	void strike(Controls& c, Outputs& o) {
		const float* p = c.params;
		int poly = clampi(whole(p[P_POLYPHONY]), 1, 2);
		// [Manual p.17] Polyphony 1: "the first sound will be choked before the
		// new one begins". Polyphony 2: the first rings out; "if both voices
		// are in use ... the new sound will be assigned to the oldest playing
		// voice": the oldest is choked and its slot reused.
		int sounding = 0, oldest = -1;
		for (int i = 0; i < kVoiceSlots; i++) {
			Voice& v = voices[i];
			if (!v.active || v.choking)
				continue;
			sounding++;
			if (oldest < 0 || v.serial < voices[oldest].serial)
				oldest = i;
		}
		if (poly == 1) {
			for (Voice& v : voices)
				if (v.active)
					v.choking = true;
		}
		else if (sounding >= 2 && oldest >= 0)
			voices[oldest].choking = true;
		int slot = -1;
		for (int i = 0; i < kVoiceSlots && slot < 0; i++)
			if (!voices[i].active)
				slot = i;
		if (slot < 0) {
			// Four slots busy: take the quietest fading one.
			for (int i = 0; i < kVoiceSlots; i++)
				if (voices[i].choking && (slot < 0 || voices[i].level < voices[slot].level))
					slot = i;
			if (slot < 0)
				slot = 0;
		}
		int lastId = newest >= 0 ? voices[newest].id : 1;
		Voice& v = voices[slot];
		v.clear();
		v.active = true;
		v.gate = gateHigh;
		v.id = poly == 1 ? 0 : (lastId ^ 1);
		v.serial = ++serial;

		// Preset Step [Manual p.20]: 0 V selects preset A, +5 V preset B; the
		// exciter and object of that preset, and its output gain; "the X, Y,
		// and VEL settings from the current preset are retained"; the current
		// preset, if in the range, plays its live values.
		int modDest = kModDest[clampi(whole(p[P_MOD_DEST]), 0, kModDestCount - 1)];
		if (modDest == M_PRESET_STEP) {
			float tv = clampf(c.modCv * p[P_MOD_ATT] / 5.f, 0.f, 1.f);
			int a = clampi(whole(p[P_PST_A]) - 1, 0, kSlots - 1), b = clampi(whole(p[P_PST_B]) - 1, 0, kSlots - 1);
			int idx = a + (int) std::lround(tv * (b - a));
			if (idx != currentSlot && slots[idx].used) {
				v.fromSlot = true;
				for (int id = 0; id < P_COUNT; id++)
					v.slotV[id] = (isSoundParam(id) || id == P_OUT_GAIN) ? slots[idx].v[id] : p[id];
			}
		}

		// VEL [Manual p.23]: accent (a gate at VEL accents the note; no cable:
		// all notes accented), dynamics (strength proportional to the
		// voltage, +5 V full), volume (the output level, handled in process).
		int velMode = clampi(whole(p[P_VEL_MODE]), 0, 2);
		float strength = 1.f;
		if (velMode == 0)
			strength = (!c.velPatched || c.vel > 1.5f) ? 1.f : kUnaccented;
		else if (velMode == 1)
			strength = clampf(c.vel / 5.f, 0.f, 1.f);
		v.strength = strength;
		v.semis = semitones(p, heldCv);
		v.decayScale = decayScaleOf(c);
		resolve(c, &v, v.vals);
		v.penvLen = std::max(1, (int) std::lround(penvSeconds(v.vals.t[T_PENVDEC]) * sr));
		v.penvAt = 0;
		updateModes(v);
		updateNoise(v);
		// "Mallet / Noise Mix ... 100:0, only the mallet; 0:100, only the
		// noise" [Manual p.13]; a linear balance (est.).
		float mix = clampf(v.vals.t[T_MIX] / 127.f, 0.f, 1.f);
		v.malletLen = std::max(1, (int) std::lround(malletSeconds(v.vals.t[T_STIFF]) * sr));
		v.malletAt = 0;
		v.malletAmp = strength * (1.f - mix);
		v.noiseAmp = strength * mix;
		v.stage = v.noiseAmp > 0.f ? Voice::N_ATTACK : Voice::N_OFF;
		v.env = 0.f;
		newest = slot;
		o.triggered = true;
	}

	void block(Controls& c) {
		const float* p = c.params;
		for (int i = 0; i < kVoiceSlots; i++) {
			Voice& v = voices[i];
			if (!v.active)
				continue;
			if (i == newest && !v.choking) {
				// The newest voice follows the panel, the pitch and the
				// modulation; the older one keeps its last values [Manual p.17].
				v.semis = semitones(p, heldCv);
				v.decayScale = decayScaleOf(c);
				resolve(c, &v, v.vals);
				updateNoise(v);
			}
			if (v.penvAt < v.penvLen)
				v.penvAt = std::min(v.penvAt + kBlock, v.penvLen);
			updateModes(v);
			float energy = 0.f;
			for (int k = 0; k < v.nModes; k++)
				energy += v.zr[k] * v.zr[k] + v.zi[k] * v.zi[k];
			if (energy < 1e-11f && v.malletAt >= v.malletLen && v.stage == Voice::N_OFF) {
				v.active = false;
				if (newest == i)
					newest = -1;
			}
		}
		resolve(c, newest >= 0 ? &voices[newest] : nullptr, global);
	}

	float runVoice(Voice& v) {
		float xm = 0.f;
		if (v.malletAt < v.malletLen) {
			int len = v.malletLen;
			xm = len == 1 ? v.malletAmp : v.malletAmp * (1.5707963f / len) * std::sin(3.14159265f * (v.malletAt + 0.5f) / len);
			v.malletAt++;
		}
		float xn = 0.f;
		if (v.stage != Voice::N_OFF) {
			if (v.choking)
				v.stage = Voice::N_CHOKE;
			switch (v.stage) {
				case Voice::N_ATTACK:
					v.env += v.kAttack;
					if (v.env >= 1.f) {
						v.env = 1.f;
						// AHR: "keeps the envelope high for as long a gate is
						// applied at the TRIG input" [Manual p.15]
						v.stage = v.vals.ahr ? Voice::N_HOLD : Voice::N_DECAY;
					}
					break;
				case Voice::N_HOLD:
					if (!v.gate)
						v.stage = Voice::N_DECAY;
					break;
				case Voice::N_DECAY:
					v.env *= v.kDecay;
					break;
				case Voice::N_CHOKE:
					v.env *= chokeK;
					break;
				default:
					break;
			}
			if (v.env < 1e-4f && v.stage != Voice::N_ATTACK && v.stage != Voice::N_HOLD) {
				v.stage = Voice::N_OFF;
				v.env = 0.f;
			}
			// "Noise Density: controls the rate at which the random noise is
			// generated. At lower values, individual clicks can be heard"
			// [Manual p.14; Chromaphone p.43]
			float s = 0.f;
			if (v.density >= 1.f || random01() < v.density)
				s = (2.f * random01() - 1.f) * v.clickAmp;
			// "The filters are applied in series" [Manual p.13]
			v.lp.set(v.lpHz * std::exp2(v.lpOct * v.env), v.lpQ, sr);
			v.hp.set(v.hpHz * std::exp2(v.hpOct * v.env), v.hpQ, sr);
			float h, h2;
			float l = v.lp.process(s, h);
			v.hp.process(l, h2);
			xn = h2 * v.env * v.noiseAmp;
		}
		float damp = (v.choking || v.chokeRes) ? chokeK : 1.f;
		float out = 0.f;
		for (int k = 0; k < v.nModes; k++) {
			float x = v.g[k] * (xm + v.gn[k] * xn);
			float zr = (v.zr[k] * v.cr[k] - v.zi[k] * v.ci[k]) * damp + x;
			float zi = (v.zr[k] * v.ci[k] + v.zi[k] * v.cr[k]) * damp;
			v.zr[k] = zr;
			v.zi[k] = zi;
			out += zi;
		}
		out *= kVolts;
		float a = std::fabs(out);
		v.level = a > v.level ? a : v.level * levelK;
		return out;
	}

	// -----------------------------------------------------------------------
	// One sample
	// -----------------------------------------------------------------------
	void process(Controls& c, Outputs& o) {
		o.triggered = o.randomized = false;
		float* p = c.params;

		// TRIG (and the button): a rising edge strikes [Manual p.12]; the
		// thresholds are (est.), those of the MOD input [Manual p.12].
		float trigV = std::max(c.trig, c.button ? 10.f : 0.f);
		bool rise = false;
		if (!gateHigh && trigV > 1.5f) {
			gateHigh = rise = true;
		}
		else if (gateHigh && trigV < 1.f) {
			gateHigh = false;
			for (Voice& v : voices)
				v.gate = false;
		}
		// "The pitch is updated only while the TRIG input is high" [Manual p.12]
		if (gateHigh)
			heldCv = c.pitchCv;

		// MOD as a gate: "any voltage above 1.5 V is sufficient" [Manual p.12]
		int modDest = kModDest[clampi(whole(p[P_MOD_DEST]), 0, kModDestCount - 1)];
		float modV = c.modCv * p[P_MOD_ATT];
		bool modRise = false;
		if (!modHigh && modV > 1.5f)
			modHigh = modRise = true;
		else if (modHigh && modV < 1.f)
			modHigh = false;
		if (modRise) {
			if (modDest == M_CHOKE_BOTH || modDest == M_CHOKE_RES || modDest == M_CHOKE_NOISE) {
				// "a fast envelope will quickly bring down the level" [Manual p.20]
				for (Voice& v : voices) {
					if (!v.active)
						continue;
					if (modDest != M_CHOKE_NOISE)
						v.chokeRes = true;
					if (modDest != M_CHOKE_RES && v.stage != Voice::N_OFF)
						v.stage = Voice::N_CHOKE;
				}
			}
			else if (modDest == M_RANDOMIZE) {
				randomize(p);
				o.randomized = true;
			}
		}

		// Gate Delay [Manual p.23]: its lowest setting here is no delay.
		if (rise) {
			int d = (int) std::lround(clampf(p[P_GATE_DELAY], 0.f, 10.f) * 0.001f * sr);
			if (d <= 0)
				strike(c, o);
			else {
				if (pending >= 0)
					strike(c, o);
				pending = d;
			}
		}
		else if (pending >= 0 && --pending <= 0) {
			pending = -1;
			strike(c, o);
		}

		if (++blockCount >= kBlock || o.triggered) {
			blockCount = 0;
			block(c);
		}

		float sum = 0.f;
		for (Voice& v : voices)
			if (v.active)
				sum += runVoice(v);

		// Output: gain into the limiter, saturation, bitcrusher [Manual p.22]
		float gainDb = newest >= 0 ? voices[newest].vals.outGain : p[P_OUT_GAIN];
		float y = sum * std::pow(10.f, clampf(gainDb, -20.f, 40.f) / 20.f);
		float sat = global.t[T_SAT];
		if (sat >= 0.5f) {
			// "asymmetric curve distortion ... 0 (off) to 60 dB" with
			// "integrated output level compensation": a tanh with an offset
			// of 0.15 (est.), scaled so that a 2.5 V signal keeps its level.
			float G = std::pow(10.f, sat / 20.f);
			const float b = 0.15f, tb = std::tanh(b);
			float comp = 0.5f / (std::tanh(0.5f * G + b) - tb);
			y = 5.f * comp * (std::tanh(G * y / 5.f + b) - tb);
		}
		int crush = whole(global.t[T_BITS]);
		if (crush >= 1) {
			// "off (full resolution) to 10-bit, down to 1-bit"
			float q = std::exp2((float) (10 - std::min(crush, 10)));
			y = 5.f * std::round(clampf(y / 5.f, -1.f, 1.f) * q) / q;
		}
		// VEL in volume mode "directly controls the final output level"
		float volTarget = 1.f;
		if (whole(p[P_VEL_MODE]) == 2)
			volTarget = c.velPatched ? clampf(c.vel / 5.f, 0.f, 1.f) : 1.f;
		volume += (volTarget - volume) * volumeK;
		y *= volume;
		// The limiter: instant attack, 30 ms release (est.).
		float a = std::fabs(y);
		limEnv = a > limEnv ? a : limEnv * limitK + a * (1.f - limitK);
		if (limEnv > kLimit)
			y *= kLimit / limEnv;
		o.out = y;

		o.voiceLevel[0] = o.voiceLevel[1] = 0.f;
		for (Voice& v : voices)
			if (v.active)
				o.voiceLevel[v.id] = std::max(o.voiceLevel[v.id], clampf(v.level / 5.f, 0.f, 1.f));
	}

	/** "instantly randomize every Exciter and Object parameter (with the
	exception of polyphony)" [Manual p.21]. */
	void randomize(float* p) {
		for (int id = 0; id < P_COUNT; id++) {
			if (!isSoundParam(id) || id == P_POLYPHONY)
				continue;
			const ParamInfo& in = kParams[id];
			p[id] = std::round(in.min + random01() * (in.max - in.min));
		}
	}

	// -----------------------------------------------------------------------
	// The 128 preset slots [Manual p.24-25]
	// -----------------------------------------------------------------------
	/** A preset holds the menus (exciter, object, pitch, X, Y, MOD, config);
	the knobs of the panel are live and are not in it [Manual p.24]. */
	static bool isPresetParam(int id) {
		return id >= P_MIX && id <= P_MORPH_TO;
	}

	void saveSlot(int i, const float* p, const char* name) {
		if (i < 0 || i >= kSlots)
			return;
		Slot& s = slots[i];
		s.used = true;
		std::snprintf(s.name, sizeof s.name, "%s", name);
		for (int id = 0; id < P_COUNT; id++)
			s.v[id] = p[id];
		currentSlot = i;
	}

	/** Writes slot `i` into the parameters (an empty slot is the init preset). */
	void loadSlot(int i, float* p) const {
		if (i < 0 || i >= kSlots)
			return;
		float d[P_COUNT];
		defaultParams(d);
		const float* src = slots[i].used ? slots[i].v : d;
		for (int id = 0; id < P_COUNT; id++)
			if (isPresetParam(id))
				p[id] = src[id];
	}

	/** Init Preset [Manual p.23]. */
	static void initPreset(float* p) {
		float d[P_COUNT];
		defaultParams(d);
		for (int id = 0; id < P_COUNT; id++)
			if (isPresetParam(id))
				p[id] = d[id];
	}

	// Constants of the sample rate
	float noiseR = 0.f, levelK = 0.f, limitK = 0.f, volumeK = 0.f;
	float heldCv = 0.f;
	VoiceValues global;
	/** An unaccented note in accent mode (est.: -6 dB). */
	static constexpr float kUnaccented = 0.5f;
};

}  // namespace plonk
