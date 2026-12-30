#pragma once
// BRUME: what a layer plays, engine by engine. Each adapter takes the notes of
// its column (their frequency and their level), the layer's performance
// controls (TIMBRE and POSITION, at 0.5 = the engine's own panel as it is) and
// the engine's native controls, and hands them to the borrowed engine through
// its own inputs: a V/oct, a key, a TUNE cable, a slider, a gate. No engine is
// edited (see src/machines/README.txt); what each adapter does is written
// above it. Pure C++17, no allocation after setSampleRate().
//
// Each adapter also has a `raw*()` path used by tests/test_brume.cpp to check
// that BRUME gives the engine exactly the controls it would get alone.
#include "../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include "../../core/FastMath.hpp"  // (r4 perf)
#include "../easel/Easel.hpp"
#include "../ps3100/Panel.hpp"
#include "../solina/Solina.hpp"
#include "Field.hpp"
#include "Natives.hpp"
#include "TapeLoop.hpp"
#include "arbhar/Panel.hpp"
#include "drones/Smr.hpp"
#include "../racine/mangrove/Panel.hpp"
#include "../racine/plonk/Plonk.hpp"
#include "sisters/Panel.hpp"
#include "../taurus/Taurus.hpp"  // (ultime) the three engines past the ninth
#include "../dx7/Fm7.hpp"
#include "WaveBank.hpp"
#include "../rosee/mimeophon/Engine.hpp"
#include "Friche.hpp"  // (lot2012 brume2) friche::swungBeat, for GRAIN SYNC

#include <atomic>
#include <memory>

namespace brume {

/// One note of a column, as the layer plays it.
struct VoiceIn {
	bool on = false;   // the pad is latched on (or held by the pedal)
	float hz = 0.f;    // its frequency now (gliding, detuned, modulated)
	float amp = 0.f;   // its level now: envelope and pressure, 0 = silent
};

/// What a layer's engine gets at every sample.
struct LayerIn {
	VoiceIn v[kRows];
	float timbre = 0.5f, position = 0.5f;  // 0.5 = the native panel as it is
	float pitchCents = 0.f;                // the PITCH modulation, cents
	float rootHz = 130.81f;                // the root row (for Grains and Tape: the speed 1)
	float srcL = 0.f, srcR = 0.f;          // the source (SMR, Grains, Tape)
	bool srcOn = false;                    // a source is chosen (SMR: else its own noise)
	float feed = 0.4f;
	float spread = 0.f;
	float rowSpread = 0.f;  // the same between the notes: nothing for a note alone, which stays in the middle and in tune
	const float* native = nullptr;
	bool partials = false;
	float sampleRate = 48000.f;
	float beat = 0.f;    // (v2 FRICHE) the tempo, in beats (0 .. indus::kBeatLoop)
	float bpm = 120.f;
	float swing = 0.f;    // (lot2012 brume2) Core's swing (0..1), for GRAIN SYNC
	bool swing8 = false;  // Core's swing in eighths
	bool life = false;    // (lot 27) Engine::Fin::life: a BRUME made since
};

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
inline float clampR(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

/// Spread: voices alternately left and right, and a few cents apart.
inline float voicePan(int v, float spread) { return spread * ((v & 1) ? 0.6f : -0.6f) * (1.f - 0.15f * static_cast<float>(v >> 1)); }
inline float voiceCents(int v, float spread) {
	static const float k[kRows] = {0.f, 3.f, -4.f, 6.f, -2.f, 5.f, -6.f, 2.f};
	return spread * k[v & 7];
}

/// Which instance of a capped engine plays which row: a row keeps its voice
/// while it sounds; a new row takes a free one, else the quietest released one.
template <int N>
struct Alloc {
	int rowOf[N];
	int instOf[kRows];
	bool fresh[N];
	Alloc() { clear(); }
	void clear() {
		for (int i = 0; i < N; i++) {
			rowOf[i] = -1;
			fresh[i] = false;
		}
		for (int r = 0; r < kRows; r++)
			instOf[r] = -1;
	}
	void update(const LayerIn& in) {
		for (int i = 0; i < N; i++) {
			fresh[i] = false;
			int r = rowOf[i];
			if (r >= 0 && !in.v[r].on && in.v[r].amp <= 0.f) {
				rowOf[i] = -1;
				instOf[r] = -1;
			}
		}
		for (int r = 0; r < kRows; r++) {
			if (instOf[r] >= 0 || (!in.v[r].on && in.v[r].amp <= 0.f))
				continue;
			int take = -1;
			for (int i = 0; i < N && take < 0; i++)
				if (rowOf[i] < 0)
					take = i;
			if (take < 0 && in.v[r].on) {
				// Steal the quietest voice that is fading out.
				float least = 2.f;
				for (int i = 0; i < N; i++) {
					int o = rowOf[i];
					if (!in.v[o].on && in.v[o].amp < least) {
						least = in.v[o].amp;
						take = i;
					}
				}
				if (take >= 0)
					instOf[rowOf[take]] = -1;
			}
			if (take < 0)
				continue;  // every voice holds a note: this one waits
			rowOf[take] = r;
			instOf[r] = take;
			fresh[take] = true;
		}
	}
};

// --- Mangrove: one formant oscillator per note. V/8 carries the note; FORMANT
// moves with TIMBRE, BARREL with POSITION.
struct MangroveLayer {
	static constexpr int N = kKindVoices[K_MANGROVE];
	mangrove::Channel ch[N];
	Alloc<N> alloc;
	MangroveLayer() {
		for (int i = 0; i < N; i++)
			ch[i] = mangrove::Channel(0x2468ACE1u + 977u * static_cast<uint32_t>(i));
	}
	void setSampleRate(float sr) {
		for (auto& c : ch)
			c.setSampleRate(sr);
	}
	void reset() {
		for (auto& c : ch)
			c.reset();
		alloc.clear();
	}
	static mangrove::Controls controls(const LayerIn& in) {
		mangrove::Controls c = mangrove::controlsOf(in.native);
		c.formant = clamp01(c.formant + (in.timbre - 0.5f) * 0.5f);
		c.barrel = clamp01(c.barrel + (in.position - 0.5f));
		// (v6 textures) Air at its bottom closed the oscillator (-50 dB): 8 % at least.
		c.air = c.air > 0.08f ? c.air : 0.08f;
		return c;
	}
	/// The engine's own output for one note (tests: against the engine alone).
	static float v8Of(float hz) { return fastd::log2F(hz / mangrove::kNoonHz); }
	void process(const LayerIn& in, float& l, float& r) {
		alloc.update(in);
		mangrove::Controls c = controls(in);
		l = r = 0.f;
		for (int i = 0; i < N; i++) {
			int row = alloc.rowOf[i];
			if (row < 0)
				continue;
			const VoiceIn& v = in.v[row];
			mangrove::Inputs ji;
			// A stolen voice needs a low sample before its new gate.
			ji.gate = v.on && !alloc.fresh[i] ? 5.f : 0.f;
			ji.v8 = v8Of(v.hz) + (voiceCents(row, in.rowSpread) + in.pitchCents) / 1200.f;
			mangrove::Outputs o;
			ch[i].process<false>(c, ji, o);
			float p = voicePan(row, in.rowSpread);
			float s = o.formant * v.amp * 0.12f;
			l += s * (1.f - p);
			r += s * (1.f + p);
		}
	}
};

// --- Easel: the complex oscillator of one Easel engine per note, taken from
// its OSC output (before the lo pass gates). Its keyboard V/oct carries the
// note; the modulation oscillator follows the note at MODRATIO; TIMBRE moves
// the wavefolder, POSITION the wave mix.
struct EaselLayer {
	static constexpr int N = kKindVoices[K_EASEL];
	easel::Engine e[N];
	Alloc<N> alloc;
	void setSampleRate(float sr) {
		for (auto& x : e)
			x.setSampleRate(sr);
	}
	void reset() {
		for (auto& x : e)
			x.reset();
		alloc.clear();
	}
	static easel::Params params(const LayerIn& in, float hz) {
		const float* n = in.native;
		easel::Params p;
		p.pitch = n[E_PITCH];
		p.timbre = clamp01(n[E_TIMBRE] + (in.timbre - 0.5f) * 0.6f);
		p.shape = clamp01(n[E_SHAPE] + (in.position - 0.5f));
		p.oscShape = static_cast<int>(std::lround(clampR(n[E_OSC_SHAPE], 0.f, 2.f)));
		p.modHz = n[E_MOD_RATIO] * hz;
		p.modDepth = clamp01(n[E_MOD_DEPTH]);
		p.modType = static_cast<int>(std::lround(clampR(n[E_MOD_TYPE], 0.f, 2.f)));
		p.modWave = static_cast<int>(std::lround(clampR(n[E_MOD_WAVE], 0.f, 2.f)));
		p.oscKeyboard = true;
		p.modKeyboard = false;
		p.reverb = 0.f;
		return p;
	}
	void process(const LayerIn& in, float& l, float& r) {
		alloc.update(in);
		l = r = 0.f;
		for (int i = 0; i < N; i++) {
			int row = alloc.rowOf[i];
			if (row < 0)
				continue;
			const VoiceIn& v = in.v[row];
			float hz = v.hz * fastd::exp2F((voiceCents(row, in.rowSpread) + in.pitchCents) / 1200.f);
			easel::Params p = params(in, hz);
			easel::Inputs ji;
			ji.voct = fastd::log2F(hz / easel::kFreqC4);
			easel::Outputs o;
			e[i].process(p, ji, o);
			float pan = voicePan(row, in.rowSpread);
			float s = o.osc * v.amp * 0.2f;
			l += s * (1.f - pan);
			r += s * (1.f + pan);
		}
	}
};

// --- Solina: its 49 keys. A note is the key nearest to it (the instrument has
// one divider and no pitch between its keys: in partials, a partial is the
// nearest key, up to 49 cents away). The keys come up and down as on the
// replica's module; CRESCENDO and SUSTAIN are the instrument's own swell and
// release. TIMBRE leans the sections (down: the violin, trumpet and horn
// thinner; up: the viola, cello and contrabass thinner) through the level
// inputs of its patch bay; POSITION the speed of the ensemble's chorus;
// PITCH modulation its master oscillator (its Pitch CV).
struct SolinaLayer {
	solina::Engine e;
	void setSampleRate(float sr) { e.setSampleRate(sr); }
	void reset() { e.reset(); }
	static int keyOf(float hz) { return solina::keyOfVolts(semisOf(hz) / 12.f); }
	static solina::Controls controls(const LayerIn& in) {
		const float* n = in.native;
		solina::Controls c;
		c.contraBass = n[SO_CONTRA] > 0.5f;
		c.cello = n[SO_CELLO] > 0.5f;
		c.viola = n[SO_VIOLA] > 0.5f;
		c.violin = n[SO_VIOLIN] > 0.5f;
		c.trumpet = n[SO_TRUMPET] > 0.5f;
		c.horn = n[SO_HORN] > 0.5f;
		c.bassVolume = n[SO_BASS_VOL];
		c.crescendo = n[SO_CRESC];
		c.sustain = n[SO_SUSTAIN];
		c.volume = n[SO_VOLUME];
		c.modulation = n[SO_ENSEMBLE] > 0.5f;
		c.tuning = n[SO_TUNING];
		float t = (in.timbre - 0.5f) * 2.f;
		float dark = t < 0.f ? 1.f + t : 1.f, bright = t > 0.f ? 1.f - t : 1.f;
		c.violinLevel = c.trumpetLevel = c.hornLevel = dark;
		c.violaLevel = c.celloLevel = c.contraLevel = bright;
		c.chorusRate = (in.position - 0.5f) * 4.f;
		c.pitch = in.pitchCents / 1200.f;
		return c;
	}
	void keys(const LayerIn& in) {
		bool down[solina::kKeys] = {};
		for (int r = 0; r < kRows; r++)
			if (in.v[r].on)
				down[keyOf(in.v[r].hz)] = true;
		for (int k = 0; k < solina::kKeys; k++)
			e.setKey(k, down[k]);
	}
	void process(const LayerIn& in, float& l, float& r) {
		keys(in);
		solina::Out o;
		e.process(controls(in), o);
		l = o.left * 1.2f;
		r = o.right * 1.2f;
	}
};

// --- PS-3100: its 48 keys, as the channels of its V/OCT and GATE. In scale
// mode the TEMPERAMENT knobs are the native panel's; in partials each pitch
// class a note falls on gets the cents of its partial (the twelve knobs: up to
// a hundred cents each way, and partials 1 to 16 of one root never share a
// pitch class with two different tunings): just intonation, exact. TIMBRE is
// the cutoff of the 48 filters, POSITION the three resonators, PITCH
// modulation its FINE.
struct Ps3100Layer {
	ps3100::Engine e;
	float temper[12] = {};
	void setSampleRate(float sr) { e.setSampleRate(sr); }
	void reset() {
		e.reset();
		for (float& t : temper)
			t = 0.f;
	}
	ps3100::Params params(const LayerIn& in) {
		ps3100::Params p;
		ps3100::readPanel(in.native, p);
		// (v6 textures) VCA1 / VCA2 On wait for a CV jack BRUME has not (-52 dB:
		// silence); its own envelope plays the keys. AM Int at its top: under 85 %.
		p.vca1On = p.vca2On = false;
		p.am = p.am < 0.85f ? p.am : 0.85f;
		p.cutoff = clamp01(p.cutoff + (in.timbre - 0.5f) * 0.8f);
		for (int i = 0; i < 3; i++)
			p.reso[i] = clamp01(p.reso[i] + (in.position - 0.5f) * 0.8f);
		p.fine = clampR(p.fine + in.pitchCents / 100.f, -1.f, 1.f);
		if (in.partials) {
			for (int r = 0; r < kRows; r++) {
				if (!in.v[r].on)
					continue;
				float s = semisOf(in.v[r].hz);
				float n = std::round(s);
				int pc = theory::floorMod(static_cast<int>(n), 12);
				temper[pc] = (s - n);  // a hundred cents = 1
			}
			for (int i = 0; i < 12; i++)
				p.temper[i] = temper[i];
		}
		return p;
	}
	void process(const LayerIn& in, float& l, float& r) {
		ps3100::Params p = params(in);
		ps3100::Inputs ji;
		ji.channels = kRows;
		for (int v = 0; v < kRows; v++) {
			ji.pitch[v] = std::round(semisOf(in.v[v].hz)) / 12.f;
			ji.gate[v] = in.v[v].on ? 10.f : 0.f;
		}
		ps3100::Outputs o;
		e.process(p, ji, o);
		l = r = o.v[ps3100::OUT_FINAL] * 0.23f;
	}
};

// --- SMR: the spectral resonator. Its six channels are six notes of the
// column (the six lowest held), tuned by its TUNE input (a polyphonic cable
// of six channels, one per resonator), each at the level of its note on its
// slider. It filters its own noise (nothing patched: its noise is normalled
// to the odds input), or the layer's SOURCE: another layer, the mix, or the
// absorbed input (Absorb). TIMBRE is its RES (Q).
struct SmrLayer {
	smr::Engine e;
	Alloc<smr::NUM_CHANNELS> alloc;
	float tune[smr::NUM_CHANNELS] = {};
	SmrLayer() { e.reset(); }
	void setSampleRate(float sr) { e.setSampleRate(sr); }
	void reset() {
		e.reset();
		e.setSampleRate(e.hostRate > 0.0 ? e.hostRate : 48000.0);
		alloc.clear();
	}
	smr::Controls controls(const LayerIn& in) {
		const float* n = in.native;
		smr::Controls c;
		c.oddsPatched = c.evensPatched = in.srcOn;
		float g = 2.5f * n[R_INPUT];
		c.inOdds = in.srcL * g;
		c.inEvens = in.srcR * g;
		c.q = clamp01(n[R_Q] + (in.timbre - 0.5f) * 0.6f);
		// With internal noise the two MAXQ passes lose the excitation at low Q.
		if (!in.srcOn && n[R_FILTER] <= 0.5f && n[R_MODE] <= 0.5f && c.q < 0.6f)
			c.q = 0.36f + 0.4f * c.q;
		c.morph = clamp01(n[R_MORPH]);
		c.nudge[0] = n[R_NUDGE135];
		c.nudge[1] = n[R_NUDGE246];
		c.cvSlew = n[R_SLEW] > 0.5f;
		c.tunePatched = true;
		c.tuneChannels = smr::NUM_CHANNELS;
		for (int i = 0; i < smr::NUM_CHANNELS; i++) {
			int row = alloc.rowOf[i];
			if (row >= 0)
				tune[i] = fastd::log2F(in.v[row].hz / static_cast<float>(smr::kTuneC4Hz)) + (voiceCents(row, in.rowSpread) + in.pitchCents) / 1200.f;
			c.tuneCv[i] = tune[i];
			c.slider[i] = row >= 0 ? clamp01(in.v[row].amp) : 0.f;
		}
		return c;
	}
	void process(const LayerIn& in, float& l, float& r) {
		alloc.update(in);
		e.filter_type = in.native[R_FILTER] > 0.5f ? smr::BPRE : smr::MAXQ;
		e.filter_mode = in.native[R_MODE] > 0.5f ? smr::ONEPASS : smr::TWOPASS;
		smr::Outputs o;
		e.process(controls(in), 0, o);
		l = o.outOdds * 0.75f;
		r = o.outEvens * 0.75f;
	}
};

// --- Grains: the Arbhar. Its layer alpha takes the layer's SOURCE all the
// time (the living capture: BRUME presses Capture again each time the 13 s of
// the layer are full, Dub = 1 - FEED keeps what was there), and its
// continuous engine plays grains of it. The notes of the column are the
// pitches of the grains: before each read of its controls (every 16 samples)
// its V/OCT input gets one of them, drawn by level, so the cloud holds the
// chord (the root row = the source as it is). TIMBRE is LENGTH, POSITION SCAN.
struct GrainsLayer {
	arbhar::Engine e;
	float pv[arbhar::P_COUNT] = {};
	uint32_t rng = 0xC0FFEE11u;
	bool pressed = false;
	float voct = 0.f;
	float presence = 0.f;
	arbhar::Frame last;  // what the engine got (the tests)
	/// (ultime) A file or a take loaded into its layer (Surface::grainsIn):
	/// the living capture stops and holds it (the grains play the file);
	/// false again (the panel's menu, a load with no file) = the living capture.
	bool held = false;
	static constexpr int64_t kNoStep = -(static_cast<int64_t>(1) << 62);
	int64_t syncStep = kNoStep;  // (lot2012 brume2) GRAIN SYNC: the step of the grid now
	void setSampleRate(float sr) { e.setSampleRate(sr); }
	void reset() { e.reset(); }
	float uni() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (rng >> 8) * (1.f / 16777216.f);
	}
	arbhar::Frame frame(const LayerIn& in) {
		for (int i = 0; i < arbhar::P_COUNT; i++)
			pv[i] = in.native[i];
		pv[arbhar::P_LAYER] = 0.f;
		pv[arbhar::P_DRY_WET] = 1.f;
		pv[arbhar::P_INPUT_MODE] = 1.f;
		pv[arbhar::P_PHASE] = 1.f;
		pv[arbhar::P_CAPTURE_BTN_MODE] = 0.f;
		pv[arbhar::P_CAPTURE_CV_MODE] = 0.f;
		pv[arbhar::P_REC_LAYER] = 0.f;
		pv[arbhar::P_STRIKE] = pv[arbhar::P_SHIFT] = 0.f;
		pv[arbhar::P_DUB] = clamp01(1.f - in.feed);
		pv[arbhar::P_SCAN] = clamp01(pv[arbhar::P_SCAN] + (in.position - 0.5f));
		pv[arbhar::P_LENGTH] = clamp01(pv[arbhar::P_LENGTH] + (in.timbre - 0.5f) * 0.5f);
		arbhar::Frame f;
		arbhar::frameFromParams(pv, f);
		f.inPatched = f.onsetPatched = true;
		f.in = in.srcL;
		f.onset = in.srcR;
		f.capture = false;
		return f;
	}
	void process(const LayerIn& in, float& l, float& r) {
		arbhar::Frame f = frame(in);
		// The living capture: Capture is pressed (one sample) when the layer
		// stops recording and the layer is fed; pressed again when it is not.
		bool want = in.feed > 0.02f && in.srcOn && !held;  // (ultime) a file held: no capture over it
		if (pressed)
			pressed = false;
		else if (want != e.recording) {
			f.capture = true;
			pressed = true;
		}
		// The pitch of the next grains: one note, drawn by level.
		if (e.block <= 0) {
			float sum = 0.f;
			for (int v = 0; v < kRows; v++)
				sum += in.v[v].amp;
			if (sum > 0.f) {
				float pick = uni() * sum;
				for (int v = 0; v < kRows; v++) {
					pick -= in.v[v].amp;
					if (pick <= 0.f && in.v[v].amp > 0.f) {
						voct = fastd::log2F(in.v[v].hz / in.rootHz) + (voiceCents(v, in.rowSpread) + in.pitchCents) / 1200.f;
						break;
					}
				}
			}
		}
		f.voct = voct;
		// (lot2012 brume2) GRAIN SYNC (the native past the Arbhar's panel, 0 = OFF as
		// before): a strike grain on each step of Core's grid (its swing too; the
		// triplets straight), the continuous cloud off: the grains on the tempo.
		const int sync = static_cast<int>(std::lround(in.native[arbhar::P_COUNT]));
		if (sync > natives::GS_OFF && sync < natives::kGrainSyncs) {
			static const double kStep[natives::kGrainSyncs] = {1.0, 1.0, 0.5, 0.25, 1.0 / 3.0};  // beats
			const double b = sync == natives::GS_8T ? static_cast<double>(in.beat) : friche::swungBeat(in.beat, in.swing, in.swing8);
			const int64_t step = static_cast<int64_t>(std::floor(b / kStep[sync]));
			if (step != syncStep) {
				f.strike = syncStep != kNoStep;
				syncStep = step;
			}
			f.intensity = 0.f;
		}
		else
			syncStep = kNoStep;
		float most = 0.f;
		for (int v = 0; v < kRows; v++)
			most = std::fmax(most, in.v[v].amp);
		presence = most;
		arbhar::Output o;
		last = f;
		e.process(f, o);
		// (lot2012 brume2) GRAIN SYNC: the strikes (15 % louder, overlapping) back to
		// the cloud's level (measured: +1.6 / +1.8 / +4.8 / +4.6 dB over OFF).
		static const float kSyncTrim[natives::kGrainSyncs] = {1.f, 0.83f, 0.81f, 0.575f, 0.59f};
		const float t = sync > natives::GS_OFF && sync < natives::kGrainSyncs ? kSyncTrim[sync] : 1.f;
		l = 1.8f * o.out1 * presence;
		r = 1.8f * o.out2 * presence;
		if (t != 1.f) {  // OFF: the code of before, to the bit
			l *= t;
			r *= t;
		}
	}
};

// --- Plonk: one engine per note, bowed: the exciter is its noise alone
// (MALLET:NOISE at 127), its envelope AHR, held while the note is on (TRIG
// high: a bow that keeps drawing), the object rings on when the note is let
// go. Its PITCH input carries the note (with OCTAVE at 4 and QUANTIZE off: 0 V
// = C4); TIMBRE is R TONE, POSITION R POSITION (where the bow is). The engine
// has no stick-slip bow: the sustained excitation is shaped noise.
struct PlonkLayer {
	static constexpr int N = kKindVoices[K_PLONK];
	plonk::Engine e[N];
	float p[N][plonk::P_COUNT] = {};
	int armed[N] = {};
	Alloc<N> alloc;
	int block = 0;
	void setSampleRate(float sr) {
		for (auto& x : e)
			x.setSampleRate(sr);
	}
	void reset() {
		for (auto& x : e)
			x.reset();
		alloc.clear();
	}
	static void paramsOf(const LayerIn& in, float* out) {
		for (int i = 0; i < plonk::P_COUNT; i++)
			out[i] = in.native[i];
		out[plonk::P_OCTAVE] = 4.f;
		out[plonk::P_QUANTIZE] = 0.f;
		out[plonk::P_POLYPHONY] = 1.f;
		out[plonk::P_VEL_MODE] = 0.f;
		out[plonk::P_GATE_DELAY] = 0.f;
		// Keep the bowed object ringing beyond the 2 ms floor at either X position.
		if (out[plonk::P_DECAY] < 0.2f)
			out[plonk::P_DECAY] = 0.08f + 0.6f * out[plonk::P_DECAY];
		out[plonk::P_R_TONE] = clampR(out[plonk::P_R_TONE] + (in.timbre - 0.5f) * 80.f, 0.f, 127.f);
		out[plonk::P_R_POSITION] = clampR(out[plonk::P_R_POSITION] + (in.position - 0.5f) * 80.f, 0.f, 127.f);
	}
	void process(const LayerIn& in, float& l, float& r) {
		alloc.update(in);
		bool refresh = --block <= 0;
		if (refresh)
			block = plonk::kBlock;
		l = r = 0.f;
		for (int i = 0; i < N; i++) {
			int row = alloc.rowOf[i];
			if (row < 0)
				continue;
			if (alloc.fresh[i]) {
				armed[i] = 2;  // the gate low for a sample: a new strike
				paramsOf(in, p[i]);
			}
			else if (refresh)
				paramsOf(in, p[i]);
			const VoiceIn& v = in.v[row];
			plonk::Controls c;
			c.params = p[i];
			c.pitchCv = fastd::log2F(v.hz / plonk::kFreqC4) + (voiceCents(row, in.rowSpread) + in.pitchCents) / 1200.f;
			c.trig = armed[i] > 0 ? 0.f : (v.on ? 10.f : 0.f);
			if (armed[i] > 0)
				armed[i]--;
			plonk::Outputs o;
			e[i].process(c, o);
			float pan = voicePan(row, in.rowSpread);
			float s = o.out * v.amp * 0.19f;
			l += s * (1.f - pan);
			r += s * (1.f + pan);
		}
	}
};

// --- Three Sisters: noise into ALL IN, one engine per note, its V/8 on the
// note: with QUALITY past noon the three bands sing around it (FORMANT: all
// three on the note, SPAN apart). FEED colours the noise (white, pink, brown);
// TIMBRE is QUALITY, POSITION SPAN.
struct SistersLayer {
	static constexpr int N = kKindVoices[K_SISTERS];
	sisters::Channel ch[N];
	Alloc<N> alloc;
	uint32_t rng[N];
	float pink[N][3] = {}, brown[N] = {};
	float lastAll[N] = {};  // the noise each engine got (the tests)
	SistersLayer() {
		for (int i = 0; i < N; i++) {
			rng[i] = 0x9E3779B9u * static_cast<uint32_t>(i + 1);
			ch[i].seed = 0x2468ACE1u + 131u * static_cast<uint32_t>(i);
		}
	}
	void setSampleRate(float sr) {
		for (auto& c : ch)
			c.setSampleRate(sr);
	}
	void reset() {
		for (auto& c : ch)
			c.reset();
		alloc.clear();
	}
	float noise(int i, float colour) {
		uint32_t& s = rng[i];
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		float w = (s >> 8) * (2.f / 16777216.f) - 1.f;
		// Pink (three poles) and brown (a leaky integral), crossfaded.
		float* pk = pink[i];
		pk[0] = 0.997f * pk[0] + 0.029591f * w;
		pk[1] = 0.985f * pk[1] + 0.032534f * w;
		pk[2] = 0.950f * pk[2] + 0.048056f * w;
		float pn = 2.6f * (pk[0] + pk[1] + pk[2]) + 0.1848f * w;
		brown[i] = 0.995f * brown[i] + 0.06f * w;
		float bn = 3.5f * brown[i];
		float c = clamp01(colour) * 2.f;
		return c < 1.f ? w + (pn - w) * c : pn + (bn - pn) * (c - 1.f);
	}
	static sisters::Controls controls(const LayerIn& in) {
		sisters::Controls c = sisters::controlsOf(in.native);
		c.quality = clamp01(c.quality + (in.timbre - 0.5f) * 0.25f);
		c.span = clamp01(c.span + (in.position - 0.5f) * 0.5f);
		return c;
	}
	void process(const LayerIn& in, float& l, float& r) {
		alloc.update(in);
		sisters::Controls c = controls(in);
		// (ultime) Input = source: the layer's SOURCE into ALL IN (FEED its level), not the noise.
		bool fromSource = in.native[sisters::PARAMS_LEN] > 0.5f && in.srcOn;
		// At high Quality the formants replace the broadband noise. Keep
		// their centre above the mix low cut on the middle keys.
		if (!fromSource && c.mode == sisters::MODE_FORMANT && c.freq < 0.5f)
			c.freq = 0.35f + 0.3f * c.freq;
		float src = fromSource ? 4.f * in.feed * (in.srcL + in.srcR) : 0.f;
		l = r = 0.f;
		for (int i = 0; i < N; i++) {
			int row = alloc.rowOf[i];
			if (row < 0)
				continue;
			const VoiceIn& v = in.v[row];
			sisters::Inputs ji;
			ji.v8 = fastd::log2F(v.hz / sisters::kNoonHz) + (voiceCents(row, in.rowSpread) + in.pitchCents) / 1200.f;
			ji.all = fromSource ? src : 2.f * noise(i, in.feed);
			// Normal the excitation to FM. The bipolar amount starts at zero.
			ji.fm = clampR(0.5f * ji.all, -2.f, 2.f);
			lastAll[i] = ji.all;
			sisters::Outputs o;
			ch[i].process(c, ji, o);
			float pan = voicePan(row, in.rowSpread);
			float s = o.all * v.amp * 0.12f;
			l += s * (1.f - pan);
			r += s * (1.f + pan);
		}
	}
};

// --- the tape loop (TapeLoop.hpp): the heads read it at the ratio of their
// note to the root row.
struct TapeLayer {
	TapeLoop loop;
	void setSampleRate(float sr) { loop.setSampleRate(sr); }
	void reset() {}
	void process(const LayerIn& in, float& l, float& r) {
		float ratio[kRows], amp[kRows];
		for (int v = 0; v < kRows; v++) {
			ratio[v] = in.v[v].hz / in.rootHz * core::fast::exp2((voiceCents(v, in.rowSpread) + in.pitchCents) / 1200.f);  // (r4 perf) < 0.001 cent
			amp[v] = in.v[v].amp;
		}
		loop.process(in.srcL, in.srcR, in.srcOn ? in.feed : 0.f, in.native, ratio, amp, in.timbre, in.position, l, r);
		l *= 0.7f;
		r *= 0.7f;
		if (!in.life)
			return;
		// (lot 27) One pass writes the source at a fifth of its level: the tape came out 25 dB under the
		// other engines, and took minutes of passes to be heard. It plays as loud as they do from its
		// first pass; the more it holds the less it is raised (a full one: not at all). What it holds is
		// read at the write head, ahead of the play heads; the top of the last two turns counts, so that a
		// silence in the loop is not raised.
		const float k = 1.f / (2.f * static_cast<float>(loop.len > 0 ? loop.len : 1));
		top = std::max(loop.level, top - top * k);
		const float want = clampR(kFull / (top + 1e-4f), 1.f, 16.f);
		raise += (want - raise) * (want < raise ? 1.f : 0.1f) * (10.f / in.sampleRate);
		l = re201::softClip(l * raise, 5.f);
		r = re201::softClip(r * raise, 5.f);
	}
	static constexpr float kFull = 1.8f;
	float top = 0.f, raise = 1.f;
};

// --- (ultime) Taurus: the whole instrument as a drone pedal. Its pedalboard
// plays one note, the lowest: the lowest note of the column that sounds goes
// to its V/OCT input with its GATE high while it sounds (its own loudness
// contour and its glide, then BRUME's swell and release on its output).
// TIMBRE moves its FILTER foot slider, POSITION its BEAT (the two
// oscillators apart), the PITCH modulation its V/OCT.
struct TaurusLayer {
	taurus::Engine e;
	taurus::Inputs ji;
	int row = -1;  // the note it plays (-1: none)
	/// Its V/OCT on 16' (Octave off) sounds the note BRUME gives (measured:
	/// oscillator A on the note's frequency); 8' an octave up.
	static constexpr float kVoctOffset = 0.f;
	void setSampleRate(float sr) { e.setSampleRate(sr); }
	void reset() {
		e.reset();
		row = -1;
	}
	static taurus::Params params(const LayerIn& in) {
		const float* n = in.native;
		taurus::Params p;
		p.preset = static_cast<int>(std::lround(clampR(n[TA_PRESET], 0.f, 3.f)));
		p.octave = n[TA_OCTAVE] > 0.5f;
		p.glideOn = n[TA_GLIDE_ON] > 0.5f;
		p.decayOn = n[TA_DECAY_ON] > 0.5f;
		p.loudness = clamp01(n[TA_LOUDNESS]);
		p.filter = clamp01(n[TA_FILTER] + (in.timbre - 0.5f) * 0.8f);
		p.tune = clamp01(n[TA_TUNE]);
		p.beat = clamp01(n[TA_BEAT] + (in.position - 0.5f) * 0.4f);
		p.glide = clamp01(n[TA_GLIDE]);
		p.range = static_cast<int>(std::lround(clampR(n[TA_RANGE], 0.f, 2.f)));
		p.mix = clamp01(n[TA_MIX]);
		p.oscB = clamp01(n[TA_OSCB]);
		p.attack = clamp01(n[TA_ATTACK]);
		p.sustain = clamp01(n[TA_SUSTAIN]);
		p.decay = clamp01(n[TA_DECAY]);
		p.cutoff = clamp01(n[TA_CUTOFF]);
		p.emphasis = clamp01(n[TA_EMPHASIS]);
		p.contour = clamp01(n[TA_CONTOUR]);
		p.contourAttack = clamp01(n[TA_CATTACK]);
		p.contourDecay = clamp01(n[TA_CDECAY]);
		return p;
	}
	void process(const LayerIn& in, float& l, float& r) {
		// The lowest note that sounds (a note let go keeps it while it fades,
		// unless one held is there).
		int best = -1;
		bool bestOn = false;
		for (int v = 0; v < kRows; v++) {
			const VoiceIn& x = in.v[v];
			if (!x.on && x.amp <= 0.f)
				continue;
			if (best < 0 || (x.on && !bestOn) || (x.on == bestOn && x.hz < in.v[best].hz)) {
				best = v;
				bestOn = x.on;
			}
		}
		row = best;
		taurus::Params p = params(in);
		float amp = 0.f;
		if (best >= 0) {
			const VoiceIn& v = in.v[best];
			ji.voct = fastd::log2F(v.hz / kC4Hz) + kVoctOffset + in.pitchCents / 1200.f;
			ji.gate = 10.f;
			amp = v.amp;
		}
		else
			ji.gate = 0.f;
		taurus::Outputs o;
		e.process(p, ji, o);
		// (r2, S10) The "variable" preset (the sound Pedal) came 3.6 dB under
		// the Taurus preset (son.md; measured here over 10 s, the Taurus' two
		// oscillators beat: 3.7 dB): trimmed up, as Wave's tables (r1). The
		// Taurus in BRUME is of 2026-11-13.
		l = r = o.audio * amp * 0.5f * (p.preset == 0 ? 1.5f : 1.f);
	}
};

// --- (ultime) FM: two operators of the DX7 (algorithm 2: operator 2, with its
// feedback, into operator 1), one engine per note (four), as RACINE's FM. The
// carrier holds; the modulator swells in over SWELL down to BRIGHT: the pad
// opens slowly. BRUME writes the bytes of its patch from the native controls
// (an engine's own way to take a sound); TIMBRE moves its index, POSITION the
// fine ratio, the PITCH modulation its pitch cable.
struct FmLayer {
	static constexpr int N = kKindVoices[K_FM];
	fm7::Engine e[N];
	fm7::Controls controls;
	fm7::Patch patch;
	Alloc<N> alloc;
	int block = 0;
	uint8_t bytes[8] = {255, 255, 255, 255, 255, 255, 255, 255};  // what the patch was built from
	void setSampleRate(float sr) {
		for (auto& x : e)
			x.setSampleRate(sr);
	}
	void reset() {
		for (auto& x : e) {
			fm7::CvIn off;
			off.channels = 1;
			x.process(controls, off);  // its gate down: the voice let go
		}
		alloc.clear();
	}
	static int clampByte(float v, int hi) { return static_cast<int>(std::lround(clampR(v, 0.f, static_cast<float>(hi)))); }
	/// The patch's bytes for these controls; true = they changed (the patch rebuilt).
	bool build(const LayerIn& in) {
		const float* n = in.native;
		uint8_t b[8];
		b[0] = static_cast<uint8_t>(clampByte(n[FM_RATIO], 7));
		b[1] = static_cast<uint8_t>(clampByte((n[FM_FINE] + (in.position - 0.5f) * 0.3f) * 99.f, 99));
		b[2] = static_cast<uint8_t>(clampByte((n[FM_INDEX] + (in.timbre - 0.5f) * 0.5f) * 99.f, 99));
		b[3] = static_cast<uint8_t>(clampByte(n[FM_FEEDBACK], 7));
		b[4] = static_cast<uint8_t>(clampByte(92.f - 72.f * clamp01(n[FM_SWELL]), 99));
		b[5] = static_cast<uint8_t>(clampByte(clamp01(n[FM_BRIGHT]) * 99.f, 99));
		b[6] = static_cast<uint8_t>(clampByte(clamp01(n[FM_DETUNE]) * 14.f, 14));
		b[7] = static_cast<uint8_t>(clampByte(n[FM_CARRIER], 2));
		if (!std::memcmp(b, bytes, sizeof(b)))
			return false;
		std::memcpy(bytes, b, sizeof(b));
		static const uint8_t kCoarse[8] = {0, 1, 2, 3, 4, 5, 6, 7};  // 0 is 0.5
		fm7::Patch p;
		p.algorithm = 1;
		p.feedback = b[3];
		p.oscSync = 0;  // free oscillators: a pad, not a strike
		fm7::OpPatch& c = p.op[0];
		const uint8_t cr[4] = {99, 99, 99, 60}, cl[4] = {99, 99, 99, 0};
		std::memcpy(c.rate, cr, 4);
		std::memcpy(c.level, cl, 4);
		c.outputLevel = 99;
		c.coarse = static_cast<uint8_t>(1 + b[7]);
		c.detune = static_cast<uint8_t>(14 - b[6]);
		c.on = 1;
		fm7::OpPatch& m = p.op[1];
		const uint8_t mr[4] = {b[4], static_cast<uint8_t>(b[4] / 2 + 10), 99, 40};
		const uint8_t ml[4] = {99, b[5], b[5], 0};
		std::memcpy(m.rate, mr, 4);
		std::memcpy(m.level, ml, 4);
		m.outputLevel = b[2];
		m.coarse = kCoarse[b[0]];
		m.fine = b[1];
		m.detune = b[6];
		m.on = 1;
		for (int o = 2; o < fm7::kOps; o++) {
			p.op[o].outputLevel = 0;
			p.op[o].on = 0;
		}
		std::snprintf(p.name, sizeof(p.name), "BRUME FM");
		patch = p;
		for (auto& x : e)
			x.setPatch(patch);
		return true;
	}
	void process(const LayerIn& in, float& l, float& r) {
		alloc.update(in);
		if (--block <= 0) {
			block = 16;
			build(in);
		}
		l = r = 0.f;
		for (int i = 0; i < N; i++) {
			int row = alloc.rowOf[i];
			if (row < 0)
				continue;  // an engine with no note: nothing run
			const VoiceIn& v = in.v[row];
			fm7::CvIn ci;
			ci.channels = 1;
			ci.pitch[0] = fastd::log2F(v.hz / kC4Hz) + (voiceCents(row, in.rowSpread) + in.pitchCents) / 1200.f;
			ci.gate[0] = alloc.fresh[i] ? 0.f : 10.f;  // a fresh note: the gate low for a sample, a new key
			float s = e[i].process(controls, ci) * v.amp * 0.16f;
			float pan = voicePan(row, in.rowSpread);
			l += s * (1.f - pan);
			r += s * (1.f + pan);
		}
	}
};

// --- (ultime) Wave: the PPG's wavetables (WaveBank: band-limited), one
// oscillator a note and a second detuned, a sub. WAVE is the place in the
// table, SPAN how far apart the notes of the column read it, DRIFT a slow
// wander of each note's place; TIMBRE moves the place, POSITION the span, the
// PITCH modulation the pitch. Grit: the bytes read raw, as the PPG does.
struct WaveLayer {
	const WaveBank* bank = nullptr;
	float phase[kRows] = {}, phase2[kRows] = {}, phaseSub[kRows] = {};
	float drift[kRows] = {}, driftTo[kRows] = {};
	uint32_t rng = 0x5EED1234u;
	float sr = 48000.f, dt = 1.f / 48000.f;
	int block = 0;
	WaveLayer() { bank = &WaveBank::get(); }  // built here, never on the audio thread
	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
	}
	void reset() {
		for (int v = 0; v < kRows; v++)
			phase[v] = phase2[v] = phaseSub[v] = drift[v] = driftTo[v] = 0.f;
	}
	float uni() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (rng >> 8) * (1.f / 16777216.f);
	}
	/// (r1, S2) The quieter tables brought up to the default one's level
	/// (measured with their sounds, tests/test_r1_brume_recolte_orage_son.cpp:
	/// Vowels -6.0, Choir -4.3, Glass -2.9 dB): Wave is of 2026-11-13, no
	/// patch of before the wave holds it.
	static float tableGain(int t) {
		switch (t) {
			case 3: return 1.95f;  // Vowels
			case 4: return 1.6f;   // Choir
			case 6: return 1.38f;  // Glass
			default: return 1.f;
		}
	}
	/// One sample of table t at place w (0..59) and phase ph, band-limited at
	/// level lv (or raw: the PPG's own bytes).
	float read(int t, float w, float ph, int lv, bool grit) const {
		int w0 = static_cast<int>(w);
		w0 = w0 < 0 ? 0 : (w0 > WaveBank::kWaves - 1 ? WaveBank::kWaves - 1 : w0);
		int w1 = w0 + 1 > WaveBank::kWaves - 1 ? WaveBank::kWaves - 1 : w0 + 1;
		float fw = w - static_cast<float>(w0);
		float x = ph * WaveBank::kLen;
		int i = static_cast<int>(x);
		float f = x - static_cast<float>(i);
		int i0 = i & (WaveBank::kLen - 1), i1 = (i + 1) & (WaveBank::kLen - 1);
		if (grit) {
			const uint8_t* a = bank->store->own[t][w0];
			return (static_cast<float>(a[i0]) - 127.5f) / 127.5f;
		}
		const int16_t* a = bank->wave(t, w0, lv);
		const int16_t* b = bank->wave(t, w1, lv);
		float sa = a[i0] + (a[i1] - a[i0]) * f, sb = b[i0] + (b[i1] - b[i0]) * f;
		return (sa + (sb - sa) * fw) * WaveBank::kScale;
	}
	void process(const LayerIn& in, float& l, float& r) {
		const float* n = in.native;
		int t = static_cast<int>(std::lround(clampR(n[WV_TABLE], 0.f, WaveBank::kTables - 1.f)));
		bool grit = n[WV_GRIT] > 0.5f;
		float place = clamp01(n[WV_WAVE] + (in.timbre - 0.5f) * 0.6f);
		float span = clamp01(n[WV_SPAN] + (in.position - 0.5f));
		float driftAmt = clamp01(n[WV_DRIFT]);
		float det = clamp01(n[WV_DETUNE]) * 0.012f;  // up to 20 cents
		float osc2 = clamp01(n[WV_OSC2]), sub = clamp01(n[WV_SUB]);
		// The drift: each note's place wanders towards a new point every second or so.
		bool tick = --block <= 0;
		if (tick)
			block = 64;
		l = r = 0.f;
		for (int v = 0; v < kRows; v++) {
			const VoiceIn& x = in.v[v];
			if (!x.on && x.amp <= 0.f)
				continue;
			if (tick) {
				if (uni() < 64.f * dt * 0.8f)
					driftTo[v] = 2.f * uni() - 1.f;
				drift[v] += (driftTo[v] - drift[v]) * (64.f * dt * 0.7f);
			}
			float w = clamp01(place + span * (static_cast<float>(v) / (kRows - 1) - 0.5f) + 0.25f * driftAmt * drift[v]) * (WaveBank::kWaves - 1);
			float hz = x.hz * fastd::exp2F((voiceCents(v, in.rowSpread) + in.pitchCents) / 1200.f);
			int lv = WaveBank::levelFor(hz * (1.f + det), sr);
			phase[v] += hz * dt;
			phase[v] -= std::floor(phase[v]);
			float s = read(t, w, phase[v], lv, grit);
			if (osc2 > 0.f) {
				phase2[v] += hz * (1.f + det) * dt;
				phase2[v] -= std::floor(phase2[v]);
				s += osc2 * read(t, w, phase2[v], lv, grit);
			}
			s *= tableGain(t);  // (r1, S2)
			if (sub > 0.f) {
				phaseSub[v] += 0.5f * hz * dt;
				phaseSub[v] -= std::floor(phaseSub[v]);
				s += sub * std::sin(6.2831853f * phaseSub[v]);
			}
			float pan = voicePan(v, in.rowSpread);
			float y = s * x.amp * 0.78f;
			l += y * (1.f - pan);
			r += y * (1.f + pan);
		}
	}
};

// --- (ultime) Mimeo: ROSEE's Mimeophon (not edited) taking the layer's SOURCE
// all the time (the mix of the other layers, another layer, Absorb); a note of
// the column held = its HOLD (its memory loops: a capture held, Hold: notes),
// its level the notes'. TIMBRE moves COLOR, POSITION RATE. Its memory (87 s)
// exists once and only when a column took it: made on the UI thread
// (serviceUi, Engine::serviceLayerInserts), silent until then.
struct MimeoLayer {
	std::unique_ptr<mimeo::Engine> own;
	std::atomic<mimeo::Engine*> e{nullptr};
	float sr = 48000.f;
	float ear = 0.f, earK = 0.9998f, heard = 0.f;  // (lot 27) how long its source has sounded, up to a loop (s)
	float back = 1.f;
	bool holds = false;
	void setSampleRate(float rate) {
		sr = rate;
		earK = std::exp(-1.f / (0.1f * rate));
		if (own)
			own->setSampleRate(rate);
	}
	void reset() {}  // it keeps what it holds (as the grains and the tape)
	/// (r1, S3) Its memory given back when no column nor atmosphere wants it
	/// any more (2 s of UI frames): the UI clears the pointer and asks; the
	/// audio thread, at the end of a sample (audioTick), says it saw the ask:
	/// no sample can still hold the old pointer, the UI frees it.
	static constexpr int kIdleFrames = 120;
	int idle = 0;
	bool dropping = false;
	uint32_t dropAsked = 0;
	std::atomic<uint32_t> dropGen{0}, ackGen{0};
	/// Audio thread, once a sample, after the layers.
	void audioTick() {
		uint32_t g = dropGen.load(std::memory_order_acquire);
		if (g != ackGen.load(std::memory_order_relaxed))
			ackGen.store(g, std::memory_order_release);
	}
	/// UI thread: made the first time a column wants it; (r1) freed once
	/// nothing wants it for kIdleFrames frames.
	void serviceUi(bool wanted) {
		if (wanted) {
			idle = 0;
			if (dropping) {  // wanted again before it went: kept
				dropping = false;
				e.store(own.get(), std::memory_order_release);
				return;
			}
			if (own)
				return;
			auto m = std::make_unique<mimeo::Engine>();
			m->setSampleRate(sr);
			own = std::move(m);
			e.store(own.get(), std::memory_order_release);
			return;
		}
		if (!own)
			return;
		if (!dropping) {
			if (++idle < kIdleFrames)
				return;
			e.store(nullptr, std::memory_order_seq_cst);
			dropping = true;
			dropGen.store(++dropAsked, std::memory_order_release);
			return;
		}
		if (ackGen.load(std::memory_order_acquire) == dropAsked) {
			own.reset();
			dropping = false;
			idle = 0;
		}
	}
	bool ready() const { return e.load(std::memory_order_acquire) != nullptr; }
	void process(const LayerIn& in, float& l, float& r) {
		mimeo::Engine* m = e.load(std::memory_order_acquire);
		l = r = 0.f;
		if (!m) {
			heard = 0.f;
			holds = false;
			return;
		}
		const float* n = in.native;
		mimeo::Frame f;
		f.zone = clampR(std::round(n[MI_ZONE]), 0.f, 7.f);
		f.rate = clamp01(n[MI_RATE] + (in.position - 0.5f) * 0.6f);
		f.repeats = clamp01(n[MI_REPEATS]);
		f.mix = clamp01(n[MI_MIX]);
		f.color = clamp01(n[MI_COLOR] + (in.timbre - 0.5f) * 0.6f);
		f.halo = clamp01(n[MI_HALO]);
		f.flip = n[MI_FLIP] > 0.5f;
		float most = 0.f;
		bool anyOn = false;
		for (int v = 0; v < kRows; v++) {
			most = std::fmax(most, in.v[v].amp);
			anyOn = anyOn || in.v[v].on;
		}
		// (lot 27) A pad tapped before the memory had heard anything held an empty loop: silent for good
		// (Loop, Long and Flip, tapped within 5 s of being chosen). It takes hold once a loop of it has
		// sounded, and REPEATS looks no further back than what it has heard.
		const float x = in.srcOn ? std::fabs(in.srcL) + std::fabs(in.srcR) : 0.f;
		ear = std::max(x, ear * earK);
		if (!holds)
			heard = clampR(heard + (ear > 0.01f ? 1.f : -1.f) / sr, 0.f, 90.f);
		const bool ask = n[MI_HOLD] < 0.5f && anyOn;
		if (ask && !holds) {
			const int z = static_cast<int>(f.zone);
			const float loop = static_cast<float>(mimeo::rateSeconds(z, f.rate)), far = static_cast<float>(mimeo::zoneMaxSeconds(z));
			holds = heard >= loop;
			back = clamp01((heard - loop) / std::max(far, 1e-3f));
		}
		holds = holds && ask;
		f.hold = holds;
		if (holds)
			f.repeats = std::min(f.repeats, back);
		f.inL = in.srcOn ? in.srcL : 0.f;
		f.inR = in.srcOn ? in.srcR : 0.f;
		f.inRConnected = true;
		float ol = 0.f, orr = 0.f;
		m->process(f, ol, orr);
		l = 4.f * ol * most;  // (measured: as loud as the other engines held)
		r = 4.f * orr * most;
	}
};

}  // namespace brume
