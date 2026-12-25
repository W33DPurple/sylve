#pragma once
// The filters of the insert (2026-11-02): FILTER (six replica filters with an
// envelope follower and a synced LFO), DJ FILTER, AUTO WAH, VOWEL, COMB.
// Free of <rack.hpp>.
//
// FILTER feeds the replicas' own filter cells the way RACINE's bodies do
// (racine/Filters.hpp: the same laws, the same scaling, the 4x of the circuits
// with the Minimoog's decimator). It holds its own adapters rather than
// RACINE's: the insert is in every machine, RACINE's parameters are not.
//   LADDER    modeld::Ladder      (minimoog)  EMPHASIS law
//   303       tb303::DiodeLadder  (tb303)     the 303's feedback law
//   MS-20     ms20::Korg35        (ms20)      PEAK law
//   POLIVOKS  polivcf::Engine     (racine/polivoks) its own oversampler
//   SEM       sem::Svf            (sem)       at the host rate
//   WASP      wasp::Filter        (wasp)      the CMOS circuit solved
// DJ FILTER, AUTO WAH and VOWEL are the Virus's state-variable filter
// (virusb::Svf / Filter, as FORET's tracks and the Virus run it).
#include "Common.hpp"
#include "Vowels.hpp"
#include "../../minimoog/ModelD.hpp"
#include "../../ms20/Ms20.hpp"
#include "../../racine/polivoks/Panel.hpp"
#include "../../sem/Sem.hpp"
#include "../../tb303/Voice.hpp"
#include "../../virus/Filter.hpp"
#include "../../wasp/Voice.hpp"

namespace housefx {

/// 4x below 60 kHz, as the circuits' engines run them.
inline int oversamplingFor(float sr) { return sr < 60000.f ? 4 : (sr < 120000.f ? 2 : 1); }

// --- FILTER ---------------------------------------------------------------------------
constexpr const char* kLabelsModel[] = {"LADDER", "303", "MS-20", "POLIVOKS", "SEM", "WASP"};
enum Model { M_LADDER, M_303, M_MS20, M_POLIVOKS, M_SEM, M_WASP, kModels };

/// One of the six, mono, in Rack volts; only the one chosen runs.
struct ModelFilter {
	int model = M_LADDER;
	// (corr console, A5) The output of the circuit, for FILTER+ (house/FilterPlus.hpp):
	// 0 LP (FILTER: always), 1 BP, 2 HP, 3 NOTCH, only where the circuit has it
	// (SEM all four, MS-20 HP, POLIVOKS BP, WASP BP / HP); set before choose().
	int mode = 0;
	int os = 4;
	float sr = 48000.f, rate = 192000.f, last = 0.f;
	modeld::Decimator decimator;
	// LADDER
	modeld::Ladder ladder;
	float ladderMax = 19000.f;
	// 303
	tb303::DiodeLadder diode;
	tb303::OnePole diodeHp;
	// MS-20
	ms20::Korg35 korg;
	// POLIVOKS
	polivcf::Engine poli;
	polivcf::Params poliP;
	double poliCentre = 1000.0;
	// SEM
	sem::Svf semSvf;
	// WASP
	wasp::Filter wasp;
	float waspDc = 0.f, waspDcCoef = 0.f;
	// (lot2012 cpu) The WASP circuit at rest: settle() runs 30 ms of the circuit
	// (~1.1 ms of a core) and gives the same state for the same rate, bus and Q 0,
	// so it runs once a rate and reset() copies it (EPINE resets four of these at
	// every strike: 4.2 ms, a block and more lost at each GEN).
	wasp::Filter waspRest;
	bool waspRestSet = false;

	static constexpr float kLadderNode = (modeld::kSawPeak / 5.f) * modeld::kNodeOhm / (modeld::kOscMixOhm + modeld::kNodeOhm);
	static constexpr float kMsAmp = 1.f + ms20::kAmpRf / ms20::kAmpRg;
	static constexpr float kMsIn = 0.5f * ms20::kHpfInput * kMsAmp * ms20::kLpfInput;
	static constexpr double kWaspBus = 1. / 150e3;

	void setSampleRate(float rateIn) {
		sr = rateIn;
		os = oversamplingFor(sr);
		rate = sr * static_cast<float>(os);
		ladderMax = std::min(modeld::kCutoffMaxHz, modeld::Ladder::kMaxCutoffPerRate * rate);
		diode.setSampleRate(rate);
		diodeHp.set(44.486f, rate);
		poli.setSampleRate(sr);
		poliP = polivcf::Params();
		poliP.cutoff = 0.5f;
		poliP.inLevel = 1.f;
		polivcf::Inputs none;
		poliCentre = poli.cutoffFor(poliP, none);
		wasp.setSampleRate(rate);
		wasp.setBus(kWaspBus);
		waspDcCoef = 1.f - std::exp(-2.f * kPi * 5.f / rate);
		waspRestSet = false;
		reset();
	}
	void reset() {
		ladder.reset();
		diode.reset();
		diodeHp.reset();
		korg.reset();
		poli.reset();
		semSvf.reset();
		waspSettle();
		decimator.design(0.42 / os);
		last = 0.f;
	}
	/// The WASP at rest, Q 0 (the same state as setQ(0) + settle(), computed once a rate).
	void waspSettle() {
		if (!waspRestSet) {
			wasp.setQ(0.f);
			wasp.settle(wasp::kLogicHigh * 0.5f);
			waspRest = wasp;
			waspRestSet = true;
		}
		else
			wasp = waspRest;
		waspDc = waspTap();
	}
	void choose(int m) {
		m = m < 0 ? 0 : (m >= kModels ? kModels - 1 : m);
		if (m == model)
			return;
		model = m;
		reset();
	}
	float waspTap() const { return static_cast<float>(mode == 1 ? wasp.b : (mode == 2 ? wasp.h : wasp.l)); }  // (corr console, A5)
	static float diodeFeedback(float knob) { return (1.f - fastd::expF(-3.f * clampf(knob, 0.f, 1.f))) * 1.0523957f; }

	/// One host sample: volts in and out, `hz` the cutoff, `reso` 0..1.
	float process(float x, float hz, float reso) {
		x = std::isfinite(x) ? clampf(x, -30.f, 30.f) : 0.f;
		float y = 0.f;
		if (model == M_POLIVOKS) {
			poliP.resonance = clampf(reso, 0.f, 1.f);
			polivcf::Inputs in;
			in.in = x;
			in.voct = static_cast<float>(fastd::logd(std::max(hz, 5.f) / poliCentre) * 1.4426950408889634074);
			poliP.bandPass = mode == 1;  // (corr console, A5) its BP / LP switch
			y = poli.process(poliP, in);
		}
		else if (model == M_SEM) {
			float damping = sem::resonanceDamping(reso) + sem::kResidualDamping;
			float f = clampf(hz, 0.5f, std::min(sem::kVcfMaxHz, 0.45f * sr));
			semSvf.step(std::tan(sem::kPi * f / sr), damping, -x);
			// (corr console, A5) its four outputs (NOTCH: LP + HP, the SEM's continuous knob at its middle)
			y = mode == 0 ? -semSvf.lp : (mode == 1 ? -semSvf.bp : (mode == 2 ? -semSvf.hp : -(semSvf.lp + semSvf.hp)));
		}
		else {
			// (lot 0812E inserts, CPU) Only what the model plays is worked out
			// (the four models' laws, an exp and two tan, were taken for each).
			float k303 = 0.f, kMoog = 0.f, peak = 0.f, msT = 0.f, ladderW = 0.f;
			double waspWarp = 1.;
			if (model == M_303) {
				k303 = tb303::kMaxFeedback * diodeFeedback(reso);
				diode.setCutoff(clampf(hz, 10.f, std::min(20000.f, 0.4f * rate)));
			}
			else if (model == M_MS20) {
				peak = ms20::peakFeedback(reso);
				msT = ms20::Engine::warp(std::min(hz, 0.2f * rate) / rate);
			}
			else if (model == M_WASP) {
				double waspX = 3.14159265358979 * hz / rate;
				waspWarp = waspX > 1e-4 ? std::tan(std::min(waspX, 1.4)) / waspX : 1.;
			}
			else {
				kMoog = modeld::emphasisK(reso);
				ladderW = 2.f * modeld::kPi * clampf(hz, modeld::kCutoffMinHz, ladderMax) / rate;
			}
			for (int i = 1; i <= os; i++) {
				float u = last + (x - last) * (static_cast<float>(i) / static_cast<float>(os));
				float v;
				switch (model) {
					case M_303:
						v = 5.f * (1.f + diodeFeedback(reso)) * diode.process(diodeHp.highpass(u * 0.2f), k303);
						break;
					case M_MS20:
						// (corr console, A5) HP: the same cell fed at its high-pass input (the MS-20's HPF)
						v = mode == 2 ? korg.step(msT, peak, 0.f, u * kMsIn) / (kMsAmp * kMsIn)
						              : korg.step(msT, peak, u * kMsIn, 0.f) / (kMsAmp * kMsIn);
						break;
					case M_WASP: {
						wasp.setQ(reso);
						double amps = static_cast<double>(hz) * 2. * 3.14159265358979 * wasp::kIntegratorCap * wasp::kOtaVolts / wasp::kOtaInput;
						wasp.process(wasp::kLogicHigh * 0.5 + 0.5 * u, std::min(amps, static_cast<double>(wasp::kFilterAmpsMax)), waspWarp);
						if (!wasp.finite())
							waspSettle();
						float l = waspTap();  // (corr console, A5) its BP and HP taps too
						waspDc += waspDcCoef * (l - waspDc);
						v = (l - waspDc) * 4.f;
						break;
					}
					default:
						v = ladder.process(u * kLadderNode / modeld::kTwoVt, kMoog, ladderW) * modeld::kOutputGain;
						break;
				}
				y = os > 1 ? decimator.process(v) : v;
			}
		}
		last = x;
		if (!std::isfinite(y)) {
			reset();
			y = 0.f;
		}
		return y;
	}
};

/// FILTER: a replica's filter on each side, its cutoff moved by the level of
/// what comes in (ENV, both ways) and by an LFO on the tempo (RATE, DEPTH,
/// SHAPE); DRIVE pushes the cells harder (they bend in their own way).
struct FilterBox {
	ModelFilter f[2];
	Follower env;
	SyncLfo lfo;
	float sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		f[0].setSampleRate(rate);
		f[1].setSampleRate(rate);
		env.set(0.003f, 0.12f, rate);
	}
	void reset() {
		f[0].reset();
		f[1].reset();
		env.reset();
		lfo.reset();
	}
	/// q: CUTOFF, RESO, MODEL, ENV, RATE, DEPTH, SHAPE, DRIVE.
	void process(float& l, float& r, const float* q, const TempoClock& clock, bool mono) {
		int m = pos(q[2], kModels);
		f[0].choose(m);
		f[1].choose(m);
		float e = std::min(1.f, env.process(0.5f * (std::fabs(l) + std::fabs(r))) / 5.f);
		float wave = lfo.value(clock.phase(kSyncBeats[pos(q[4], kSyncCount)]), pos(q[6], kWaves));
		float oct = 10.f * q[0] + 6.f * bipolar(q[3]) * e + 3.f * q[5] * wave;
		float hz = 20.f * std::exp2(clampf(oct, -1.f, 10.2f));
		float drive = 1.f + 3.f * q[7] * q[7];
		float back = 1.f / (1.f + 0.5f * q[7]);
		l = back * f[0].process(l * drive, hz, q[1]);
		r = mono ? l : back * f[1].process(r * drive, hz, q[1]);
	}
};

// --- DJ FILTER ----------------------------------------------------------------------------
/// One knob: left of the centre a low pass closing, right of it a high pass
/// opening; the centre lets everything through. The Virus's filter, 12 or 24 dB.
struct DjFilter {
	virusb::Filter f[2];
	float sr = 48000.f;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		f[0].reset();
		f[1].reset();
	}
	/// q: FILTER, RESO, SLOPE.
	void process(float& l, float& r, const float* q, bool mono) {
		float a = bipolar(q[0]);
		if (std::fabs(a) < 0.03f) {
			// The dead band: as it is. The filters keep listening (wide open,
			// heard by nobody), so that nothing old clicks on the way out.
			float g = virusb::filterG(20000.f, 1.f / sr);
			f[0].process(l, g, 1.4f, virusb::MODE_LP, q[2] > 0.5f);
			f[1].process(r, g, 1.4f, virusb::MODE_LP, q[2] > 0.5f);
			return;
		}
		float t = (std::fabs(a) - 0.03f) / 0.97f;
		bool low = a < 0.f;
		float hz = low ? 20000.f * std::exp2(-9.3f * t) : 20.f * std::exp2(9.f * t);
		float g = virusb::filterG(hz, 1.f / sr);
		float k = 2.f - 1.8f * clampf(q[1], 0.f, 1.f);
		int mode = low ? virusb::MODE_LP : virusb::MODE_HP;
		bool four = q[2] > 0.5f;
		l = f[0].process(l, g, k, mode, four);
		r = mono ? l : f[1].process(r, g, k, mode, four);
	}
};

// --- AUTO WAH ---------------------------------------------------------------------------
constexpr const char* kLabelsWahMode[] = {"LP", "BP", "HP"};
constexpr const char* kLabelsDir[] = {"UP", "DOWN"};
/// An envelope filter: the louder it plays, the further the filter opens
/// (UP) or closes (DOWN). The Virus's state-variable filter, its band pass
/// brought back to unity at the peak.
struct AutoWah {
	virusb::Svf f[2];
	Follower env;
	float sr = 48000.f, atAttack = -1.f, atRelease = -1.f;
	void setSampleRate(float rate) {
		sr = rate;
		atAttack = atRelease = -1.f;
	}
	void reset() {
		f[0].reset();
		f[1].reset();
		env.reset();
	}
	/// q: SENS, FREQ, RANGE, RESO, MODE, ATTACK, RELEASE, DIR.
	void process(float& l, float& r, const float* q, bool mono) {
		if (q[5] != atAttack || q[6] != atRelease) {
			atAttack = q[5];
			atRelease = q[6];
			env.set(expMap(q[5], 0.001f, 0.1f), expMap(q[6], 0.02f, 1.f), sr);
		}
		float level = env.process(0.5f * (std::fabs(l) + std::fabs(r)));
		float e = clampf(level / 5.f * expMap(q[0], 0.25f, 8.f), 0.f, 1.f);
		if (q[7] > 0.5f)
			e = 1.f - e;
		float hz = expMap(q[1], 80.f, 2000.f) * std::exp2(5.f * q[2] * e);
		float g = virusb::filterG(std::min(hz, 0.45f * sr), 1.f / sr);
		float k = 2.f - 1.9f * clampf(q[3], 0.f, 1.f);
		int mode = pos(q[4], 3);
		int vm = mode == 0 ? virusb::MODE_LP : (mode == 1 ? virusb::MODE_BP : virusb::MODE_HP);
		float gain = mode == 1 ? 2.f * k : 1.f;
		l = gain * f[0].process(l, g, k, vm);
		r = mono ? l : gain * f[1].process(r, g, k, vm);
	}
};

// --- VOWEL ---------------------------------------------------------------------------------
/// A talking filter: three band passes on the formants of a vowel, the vowel
/// swept along A E I O U by its setting, by the LFO on the tempo and by the
/// level of what comes in.
struct Vowel {
	virusb::Svf f[2][3];
	Follower env;
	SyncLfo lfo;
	float g[3] = {}, k[3] = {1.f, 1.f, 1.f}, amp[3] = {};
	int countdown = 0;
	float sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		env.set(0.005f, 0.2f, rate);
	}
	void reset() {
		for (auto& side : f)
			for (auto& s : side)
				s.reset();
		env.reset();
		lfo.reset();
		countdown = 0;
	}
	/// q: VOWEL, SHIFT, RESO, RATE, DEPTH, ENV.
	void process(float& l, float& r, const float* q, const TempoClock& clock, bool mono) {
		float e = std::min(1.f, env.process(0.5f * (std::fabs(l) + std::fabs(r))) / 5.f);
		float w = lfo.value(clock.phase(kSyncBeats[pos(q[3], kSyncCount)]), W_TRI);
		if (--countdown <= 0) {
			countdown = 16;
			float v = clampf(q[0] + 0.5f * q[4] * w + bipolar(q[5]) * e, 0.f, 1.f) * 4.f;
			int i = std::min(3, static_cast<int>(v));
			float t = v - static_cast<float>(i);
			float shift = std::exp2(bipolar(q[1]));
			float sharp = 0.3f + 1.7f * clampf(q[2], 0.f, 1.f);
			for (int n = 0; n < 3; n++) {
				const Formant &a = kVowels[i], &b = kVowels[i + 1];
				float hz = a.hz[n] * std::pow(b.hz[n] / a.hz[n], t) * shift;
				float bw = a.bw[n] + (b.bw[n] - a.bw[n]) * t;
				amp[n] = a.amp[n] + (b.amp[n] - a.amp[n]) * t;
				g[n] = virusb::filterG(std::min(hz, 0.45f * sr), 1.f / sr);
				k[n] = clampf(bw / hz / sharp, 0.02f, 2.f);
			}
		}
		float yl = 0.f, yr = 0.f;
		for (int n = 0; n < 3; n++) {
			// The band pass of an SVF peaks at 1 / k: brought back to the formant's level.
			yl += amp[n] * k[n] * f[0][n].process(l, g[n], k[n], virusb::MODE_BP);
			if (!mono)
				yr += amp[n] * k[n] * f[1][n].process(r, g[n], k[n], virusb::MODE_BP);
		}
		// The formants keep little of a sound: brought back up, a ceiling on it.
		l = softLimit(3.f * yl, 10.f);
		r = mono ? l : softLimit(3.f * yr, 10.f);
	}
};

// --- COMB ----------------------------------------------------------------------------------
/// A comb filter with feedback: the sound rings at FREQ and its harmonics
/// (FEEDBACK right of the centre) or at its odd harmonics an octave down
/// (left of it); DAMP darkens the ringing; the LFO on the tempo sweeps it
/// into a flanger; SPREAD tunes the right side apart.
struct Comb {
	static constexpr int kLine = 8192;
	FixedLine<kLine> line[2];
	OnePole damp[2];
	SyncLfo lfo;
	float sr = 48000.f, atDamp = -1.f;
	void setSampleRate(float rate) {
		sr = rate;
		atDamp = -1.f;
	}
	void reset() {
		line[0].reset();
		line[1].reset();
		damp[0].reset();
		damp[1].reset();
		lfo.reset();
	}
	/// q: FREQ, FEEDBACK, DAMP, RATE, DEPTH, SPREAD.
	void process(float& l, float& r, const float* q, const TempoClock& clock, bool mono) {
		if (q[2] != atDamp) {
			atDamp = q[2];
			float hz = expMap(1.f - q[2], 800.f, 20000.f);
			damp[0].set(hz, sr);
			damp[1].set(hz, sr);
		}
		float w = lfo.value(clock.phase(kSyncBeats[pos(q[3], kSyncCount)]), W_TRI);
		float hz = expMap(q[0], 30.f, 3000.f) * std::exp2(q[4] * w);
		float fb = 0.97f * bipolar(q[1]);
		float d = sr / hz;
		float out = 1.f - 0.5f * std::fabs(fb);
		for (int c = 0; c < (mono ? 1 : 2); c++) {
			float x = c ? r : l;
			float dc = c ? d / (1.f + 0.06f * q[5]) : d;
			float y = x + fb * damp[c].lp(line[c].read(dc));
			line[c].push(softLimit(y, 8.f));
			(c ? r : l) = out * y;
		}
		if (mono)
			r = l;
	}
};

}  // namespace housefx
