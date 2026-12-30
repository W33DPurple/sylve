#pragma once
// (lot2012 filtres) A machine's OWN filter with a model, outside the insert
// ("mets tous les filtres accessibles dans toutes les machines", the owner,
// 20/12): MODEL 0 is the filter the machine always had (BRUME's Tone, ...),
// to the bit; 1..19 are the cells of the insert FILTER+ (machines/insert/
// house/FilterPlus.hpp: FILTER's six, RACINE's nine bodies, CLEAN 12 / 24,
// HP 12, BP 12), not copied: the same housefx::FilterPlus, its levels matched,
// its resonance held under the bodies' own oscillation, its crossfade between
// two models. The insert stays free (a drive, an echo).
//
// The machine keeps its own filter and runs it while MODEL is 0: an OwnFilter
// at MODEL 0 costs a compare. A change between the machine's filter and a
// model fades over 15 ms (both run during it); between two models FilterPlus
// crossfades its own pair. Each model plays its own mode (LP, or HP / BP for
// the HP 24, HP 12, BANDPASS, FORMANT, BP 12). Free of <rack.hpp>.
#include "../machines/insert/house/FilterPlus.hpp"
#include "GrownSwitch.hpp"
#include "GenFilter.hpp"  // (corrfiltres) the steps by name, what a GEN draws among them

#include <algorithm>
#include <cmath>
#include <utility>

namespace core {

/// MODEL 0 (the machine's own) then the nineteen of FILTER+, in the order the
/// encoder walks them: the lows first, then the bands and highs, the clean ones last.
/// (corrfiltres) then the seven the list missed; a lock, a lane, a MOD keep the twenty
/// of before in their places (GrownSwitch.hpp, ModSpan.hpp modGrown).
constexpr int kOwnFilters = OF_COUNT;
constexpr int kOwnFiltersOld = OF_BEFORE;
/// The steps of the encoder past the machine's own (its name first: "TONE|" OWN_FILTER_TAIL).
#define OWN_FILTER_TAIL "LADDER|303|MS-20|POLIVOKS|SEM|WASP|JUPITER|PROPHET|POLYSIX|ODYSSEY|LOPASS G|FORMANT|HP 24|BANDPASS|BELGRAD|CLEAN 12|CLEAN 24|HP 12|BP 12|NOTCH|COMB+|COMB-|VOWEL|MORPH|SCREAM|SYNTHI"
/// BRUME's (its own filter is the Tone).
constexpr const char* kOwnFilterSteps = "TONE|" OWN_FILTER_TAIL;
/// FILTER+'s model of step `m` (1..19); -1 for 0.
inline int ownFilterPlus(int m) {
	using namespace housefx;
	static const int8_t t[kOwnFilters] = {-1,        P_LADDER,  P_303,   P_MS20,    P_POLIVOKS, P_SEM,     P_WASP,
	                                      P_JUPITER, P_PROPHET, P_POLYSIX, P_ODYSSEY, P_LPG,      P_FORMANT, P_HP24,
	                                      P_BANDPASS, P_BELGRAD, P_CLEAN12, P_CLEAN24, P_HP12,    P_BP12,
	                                      P_NOTCH,   P_COMBP,   P_COMBM, P_VOWEL,   P_MORPH,    P_SCREAM,  P_SYNTHI};
	return m > 0 && m < kOwnFilters ? t[m] : -1;
}
/// A model as a saved float (a switch): 0..kOwnFilters - 1.
inline int ownFilterModel(float v) {
	if (!std::isfinite(v))
		return 0;
	long i = std::lround(v);
	return i < 0 ? 0 : (i >= kOwnFilters ? kOwnFilters - 1 : static_cast<int>(i));
}
/// The model's name, eight characters at most.
inline const char* ownFilterName(int m) {
	static const char* const n[kOwnFilters] = {"TONE",    "LADDER",  "303",     "MS-20",    "POLIVOKS", "SEM",      "WASP",
	                                           "JUPITER", "PROPHET", "POLYSIX", "ODYSSEY",  "LOPASS G", "FORMANT",  "HP 24",
	                                           "BANDPASS", "BELGRAD", "CLEAN 12", "CLEAN 24", "HP 12",   "BP 12",
	                                           "NOTCH",   "COMB+",   "COMB-",   "VOWEL",    "MORPH",    "SCREAM",   "SYNTHI"};
	return n[m > 0 && m < kOwnFilters ? m : 0];
}
static_assert(families::covers(families::kFilterVocab, kOwnFilterSteps), "a filter without a family (core/Families.hpp kFilterWords)");
/// (2026-12-24, familles) The encoder: the next model of the family (OWN, ANALOG, DIRTY,
/// CLEAN, COMB VOX), then the next family; `family` (Shift) = the next / previous one.
inline int ownFilterTurn(int m, int delta, bool family) {
	int to = m > 0 && m < kOwnFilters ? m : 0;
	families::stepsTurn(kOwnFilterSteps, to, delta, family);
	return to;
}
/// The resonance a new model starts at (FILTER+'s factory RESO).
constexpr float kOwnFilterReso = 0.3f;

/// One stereo own filter. Per sample:
///   of.step(model);
///   if (of.needOwn())  { if (of.ownFresh()) <zero its state>; <the machine's filter on l, r> }
///   if (of.needPlus()) { float pl = in, pr = in; of.plus(pl, pr, oct, reso); of.blend(l, r, pl, pr); }
/// `oct` = log2(cutoff / 20 Hz) (FilterPlus's law: 20 Hz .. 23.5 kHz).
struct OwnFilter {
	housefx::FilterPlus fp;
	housefx::TempoClock clock;  // FilterPlus's LFO is off here: never read
	int model = 0;              // the one asked (0 = the machine's own)
	int fade = 0, fadeLen = 720;
	float resonance = -1.f, stepRes = 1.f / 720.f, ringScale = 1.f;
	int silent = 0;
	housefx::Follower stereoLevel;
	bool bandTrimmed = false;  // TrackChain already raises BANDPASS by up to 15 dB
	bool fresh = false;         // the machine's filter comes back: its state to zero
	void setSampleRate(float rate) {
		fp.setSampleRate(rate);
		stepRes = 1.f / (0.015f * rate);
		if (midSide) {
			ms.setSampleRate(rate);
			stereoLevel.set(0.003f, 0.12f, rate);
		}
		fadeLen = static_cast<int>(0.015f * rate);
		fadeLen = fadeLen < 1 ? 1 : fadeLen;
		fade = 0;
		restart();
	}
	/// FilterPlus from rest, its first model taken at once (no crossfade from an old one).
	static void restartPlus(housefx::FilterPlus& p) {
		p.reset();
		p.gIn = false;
		for (int k = 0; k < 2; k++)
			p.f[k].model = p.g[k].model = -1;
	}
	void restart() {
		restartPlus(fp);
		resonance = -1.f;
		silent = 0;
		stereoLevel.reset();
		ringScale = 1.f;
		if (midSide)
			ms.restart();
	}
	void reset() {
		restart();
		fade = 0;
	}
	/// (lot2012 restes) Model `want` at once, from rest, no fade (FORÊT's track
	/// filter: its kinds change as its own cells do, emptied).
	void jump(int want) {
		model = want;
		fade = 0;
		fresh = false;
		restart();
	}
	void step(int want) {
		if (want == model)
			return;
		if ((want == 0) != (model == 0)) {  // the machine's filter <-> a model: faded
			if (fade > 0)
				fade = fadeLen - fade;  // turned back half way: from where it is
			else {
				fade = fadeLen;
				if (want != 0)
					restart();
				else
					fresh = true;
			}
		}
		model = want;
	}
	bool needOwn() const { return model == 0 || fade > 0; }
	bool needPlus() const { return model != 0 || fade > 0; }
	/// Once, when the machine's filter comes back from a model.
	bool ownFresh() {
		bool f = fresh;
		fresh = false;
		return f;
	}
	/// The model (or the one leaving) on l, r. MODEL 0 while fading out: the one before.
	/// (lot2012 filtres2) `env` -1..1: FILTER+'s ENV (the level coming in moves the cutoff, +-6 octaves at 5 V).
	void plus(float& l, float& r, float oct, float reso, bool mono = false, float env = 0.f) {
		env = env < -1.f ? -1.f : (env > 1.f ? 1.f : env);
		float q[8] = {(oct < -1.f ? -1.f : oct) * 0.1f, reso < 0.f ? 0.f : (reso > 1.f ? 1.f : reso), 0.f, 0.f, 0.5f + 0.5f * env, 0.f, 0.f, 0.f};
		int m = ownFilterPlus(model);
		const int playing = m >= 0 ? m : fp.modelPlayed();
		const bool rings = playing == housefx::P_MS20 || playing == housefx::P_POLIVOKS || playing == housefx::P_LADDER;
		// Let the loop die even at partial trim. Keep short gaps and zero crossings intact.
		if (!rings || std::fabs(l) > 1e-8f || (!mono && std::fabs(r) > 1e-8f)) {
			if (silent >= 8 * fadeLen && ringScale == 0.f)
				restart();
			silent = 0;
		}
		else if (silent < 8 * fadeLen)
			++silent;
		const bool damping = silent >= 8 * fadeLen;
		// A cold POLIVOKS can start oscillating even before the first note.
		if ((silent && resonance < 0.f) || (damping && ringScale == 0.f)) {
			l = r = 0.f;
			return;
		}
		// Slew only the range where the loop can sing.
		if (rings && resonance >= 0.f && (resonance > 0.7f || q[1] > 0.7f))
			q[1] = std::clamp(q[1], resonance - stepRes, resonance + stepRes);
		resonance = q[1];
		// Keep the original curve through 70%, then approach Q=7.8 instead of 20.
		if (playing == housefx::P_BANDPASS && !bandTrimmed && q[1] > 0.7f)
			q[1] = 0.7f + (q[1] - 0.7f) / 15.f;
		// In mid/side the MS-20 detector only sees the centre. Opposite
		// channels still have energy and must not disappear at full resonance.
		const bool stereoTrim = midSide && !mono && playing == housefx::P_MS20;
		if (stereoTrim)
			stereoLevel.process(0.5f * (std::fabs(l) + std::fabs(r)));
		if (!midSide || mono) {
			q[2] = static_cast<float>(playing);
			fp.process(l, r, q, clock, mono);
		}
		else
			ms.process(*this, l, r, q, m);
		if (rings || ringScale < 1.f) {
			// Self-oscillation sets its own level. Follow the input above
			// the knee, using the existing 3 ms / 120 ms ENV detector.
			float target = 1.f;
			if (rings) {
				const bool ms20 = playing == housefx::P_MS20;
				const bool ladder = playing == housefx::P_LADDER;
				const float knee = ms20 ? 0.8f : 0.7f;
				const float blend = std::clamp((resonance - knee) * 8.f, 0.f, 1.f);
				const float level = (stereoTrim ? stereoLevel.env : fp.env.env) * (ms20 ? 0.32f : (ladder ? 0.15f : 0.21f));
				target += blend * (std::min(ms20 ? 0.56f : 0.5f, level) - 1.f);
			}
			// Release the trim slowly as the loop dies or the model changes.
			ringScale = damping ? std::max(0.f, ringScale - stepRes) : std::clamp(target, ringScale - 8.f * stepRes, ringScale + stepRes);
			l *= ringScale;
			r *= ringScale;
		}
	}

	// (lot2012 filtres2) MS-20 and WASP (the dearest: oversampled; BRUME's eight
	// layers in stereo took 105 and 160 % of a core) run once, on the middle
	// (L + R) / 2; the side (L - R) / 2 takes a cheap 12 dB low-pass at the same
	// cutoff, scaled by what the model does to the middle (its level, its sign:
	// WASP turns the sound over), as late, so the width stays. The other models
	// stay stereo. A change between a mono model and a stereo one crossfades two
	// FilterPlus over 15 ms (each in its own way); a change asked meanwhile waits.
	bool midSide = false;  // set before setSampleRate (BRUME / FRICHE)
	static bool heavy(int fpModel) { return fpModel == housefx::P_MS20 || fpModel == housefx::P_WASP; }
	/// A 12 dB TPT state-variable low-pass, no resonance, then 3 samples late
	/// (the models' own lag wide open, FilterPlusLags.inc).
	struct SideLp {
		float ic1 = 0.f, ic2 = 0.f;
		float d[3] = {};
		int di = 0;
		float process(float x, float a1, float a2, float a3) {
			float v3 = x - ic2;
			float v1 = a1 * ic1 + a2 * v3;
			float v2 = ic2 + a2 * ic1 + a3 * v3;
			ic1 = 2.f * v1 - ic1;
			ic2 = 2.f * v2 - ic2;
			if (!std::isfinite(v2))
				ic1 = ic2 = v2 = 0.f;
			float y = d[di];
			d[di] = v2;
			di = di == 2 ? 0 : di + 1;
			return y;
		}
	};
	/// A mono model's side: the cheap filter on the side and on the middle; the
	/// model's middle over the cheap one's (least squares, 20 ms) scales the side.
	struct Side {
		SideLp s, m;
		float num = 0.f, den = 0.f, gain = 1.f;
		float gHz = -1.f, gK = -1.f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
		bool first = true;
		void coefs(float hz, float k, float sr) {
			if (hz == gHz && k == gK)
				return;
			gHz = hz;
			gK = k;
			const float g = std::tan(3.14159265f * hz / sr);
			a1 = 1.f / (1.f + g * (g + k));
			a2 = g * a1;
			a3 = g * a2;
		}
	};
	struct MidSide {
		housefx::FilterPlus fx;  // the one leaving across a mono <-> stereo change
		Side side[2];            // [0] the lead's (fp), [1] fx's
		int sent = -1, sentX = -1, xo = 0, xoLen = 720;
		float sr = 48000.f, hz = 1000.f, avg = 0.f;
		void setSampleRate(float rate) {
			sr = rate;
			fx.setSampleRate(rate);
			xoLen = static_cast<int>(0.015f * rate);
			xoLen = xoLen < 1 ? 1 : xoLen;
			avg = 1.f - std::exp(-1.f / (0.02f * rate));
		}
		void restart() {
			restartPlus(fx);
			side[0] = side[1] = Side();
			sent = sentX = -1;
			xo = 0;
		}
		void lane(housefx::FilterPlus& p, Side& sd, int m, float* q, const housefx::TempoClock& clock, float& l, float& r) {
			q[2] = static_cast<float>(m);
			if (!heavy(m)) {
				p.process(l, r, q, clock, false);
				return;
			}
			const float mid = 0.5f * (l + r), sdIn = 0.5f * (l - r);
			float mf = mid, mr = mid;
			p.process(mf, mr, q, clock, true);
			// WASP rings below its cutoff and from low RESO (fitted on a stereo noise, 300 Hz .. 3 kHz).
			const bool wasp = m == housefx::P_WASP;
			// MS-20 droops early under mid RESO (fitted the same way); over it, Butterworth.
			float k = wasp ? 1.25f - 1.9f * q[1] : (q[1] < 0.5f ? 1.4142136f + 2.f * (0.5f - q[1]) : 1.4142136f);
			k = k < 0.15f ? 0.15f : k;
			const float h = wasp ? 0.9f * hz : hz;
			sd.coefs(h > 0.45f * sr ? 0.45f * sr : h, k, sr);
			const float mc = sd.m.process(mid, sd.a1, sd.a2, sd.a3), sc = sd.s.process(sdIn, sd.a1, sd.a2, sd.a3);
			if (sd.first) {
				sd.first = false;
				sd.gain = housefx::FilterPlus::gainOf(m, p.live()[0].mode);
			}
			sd.num += avg * (mf * mc - sd.num);
			sd.den += avg * (mc * mc - sd.den);
			if (sd.den > 1e-7f) {
				float g = sd.num / sd.den;
				sd.gain = g > 4.f ? 4.f : (g < -4.f ? -4.f : g);
			}
			const float s = sd.gain * sc;
			l = mf + s;
			r = mf - s;
		}
		void process(OwnFilter& o, float& l, float& r, float* q, int m) {
			if (m < 0)
				m = sent >= 0 ? sent : o.fp.modelPlayed();  // fading out to the machine's own: the model that played
			if (m < 0)
				m = 0;
			hz = 20.f * std::exp2(q[0] * 10.f < -1.f ? -1.f : (q[0] * 10.f > 10.2f ? 10.2f : q[0] * 10.f));
			if (xo == 0 && sent >= 0 && heavy(m) != heavy(sent)) {  // mono <-> stereo: the lead leaves
				std::swap(o.fp, fx);
				std::swap(side[0], side[1]);
				sentX = sent;
				restartPlus(o.fp);
				side[0] = Side();
				sent = -1;
				xo = xoLen;
			}
			if (xo > 0 && heavy(m) == heavy(sentX))
				m = sent;  // back again before the end: waits (sent is the new kind)
			if (m >= 0)
				sent = m;
			const float il = l, ir = r;
			lane(o.fp, side[0], sent, q, o.clock, l, r);
			if (xo > 0) {
				float xl = il, xr = ir;
				lane(fx, side[1], sentX, q, o.clock, xl, xr);
				const float t = static_cast<float>(xo) / static_cast<float>(xoLen);  // 1 -> 0
				l += t * (xl - l);
				r += t * (xr - r);
				if (--xo == 0) {
					restartPlus(fx);
					side[1] = Side();
					sentX = -1;
				}
			}
		}
	};
	MidSide ms;
	/// The machine's (ol, or) and the model's (pl, pr) into l, r; the fade goes on.
	void blend(float& l, float& r, float pl, float pr) {
		if (fade <= 0) {
			l = pl;
			r = pr;
			return;
		}
		float t = static_cast<float>(fade) / static_cast<float>(fadeLen);  // 1 -> 0
		float w = model != 0 ? 1.f - t : t;                                // the model's weight
		l += w * (pl - l);
		r += w * (pr - r);
		if (--fade == 0 && model == 0)
			restart();  // gone: nothing kept
	}
};

}  // namespace core
