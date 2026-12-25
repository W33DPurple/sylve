#pragma once
// BRUME's space: the sends of the eight layers go into
//   - the tape echo of the Space Echo replica (spaceecho/SpaceEcho.hpp,
//     re201::Engine, unchanged): head 3 alone (MODE 3 of its selector: two
//     heads in series feed back twice as much and ran away in the tests), no
//     spring, the direct sound cut (a plug in FROM P.A.), REPEAT RATE and
//     INTENSITY from the Device page SPACE. INTENSITY stays under the point
//     where the replica's echo feeds itself (half way): BRUME's echoes fade;
//   - then the Lexicon 224 replica (lexicon224/Reverb224.hpp, lex224::Engine,
//     unchanged): its eight programs, the decay of its bass and mid bands
//     from 1 s to 60 s and, at the top of the knob, infinite (a loop gain one
//     part in a hundred thousand under 1);
//   - a shimmer: the reverb's own output an octave up (a two-tap pitch
//     shifter, written here) fed back into its input. Each pass climbs an
//     octave and the 8 kHz band of the 224 lets the top fade away.
// Guards, written here: an envelope on the reverb's output rides the input and
// the shimmer down above 2.5 V rms (an infinite tail never grows, whatever is
// fed), a 5 Hz high-pass on each output channel (no DC), and a peak limiter
// (6 V, then a soft ceiling at 9.5 V) on the master.
#include "../../core/FastMath.hpp"  // (r4 perf)
#include "../orage/lexicon224/Reverb224.hpp"
#include "../orage/spaceecho/SpaceEcho.hpp"
#include "Memo.hpp"  // (corrlis)
#include "Params.hpp"
#include "../../core/Dyn.hpp"  // (FINAL) core::dyn::HighPass: LOW CUT, BASS MONO, Rv Cut

#include <cmath>
#include <vector>

namespace brume {

// (2026-11-05, son) The detail of the space (+ESPACE 3/3), as knobs 0..1 (Ec
// Sync a switch). Their rest is what BRUME always played: the 224 at the
// network's own pre-delay (24 ms), treble (4.4 kHz) and diffusion (21), the
// tape echo free (REPEAT RATE) and mono.
constexpr float kRvPreRest = 19.f / 150.f;                // 5 + 150 k = 24 ms
constexpr float kRvToneRest = 0.554627f;                  // 1500 * 2^(2.8 k) = 4.4 kHz
constexpr float kRvDiffRest = 20.f / 62.f;                // 1 + 62 k = 21
constexpr int kEcSyncSteps = 6;
constexpr const char* kEcSyncNames = "OFF|1/8|1/8D|1/4|1/4D|1/2";
constexpr float kEcSyncBeats[kEcSyncSteps] = {0.f, 0.5f, 0.75f, 1.f, 1.5f, 2.f};
inline bool atRest(float k, float rest) { return std::fabs(k - rest) < 1e-3f; }
inline int rvPreMs(float k) { return static_cast<int>(std::lround(5.f + 150.f * (k < 0.f ? 0.f : k > 1.f ? 1.f : k))); }
inline float rvToneHz(float k) { return 1500.f * std::exp2((k < 0.f ? 0.f : k > 1.f ? 1.f : k) * 2.8f); }
inline int rvDiffusion(float k) {
	int d = static_cast<int>(std::lround(1.f + 62.f * (k < 0.f ? 0.f : k > 1.f ? 1.f : k)));
	return d < 1 ? 1 : d > 63 ? 63 : d;
}

/// An octave up: a delay line read by two taps whose delay shrinks by one
/// sample per sample (twice the speed), crossfaded with sine-squared windows.
struct OctaveUp {
	static constexpr int kSize = 4096, kMask = kSize - 1;
	static constexpr float kWindow = 2048.f;
	float buf[kSize] = {};
	int w = 0;
	float phase = 0.f;
	void clear() {
		for (float& x : buf)
			x = 0.f;
		phase = 0.f;
	}
	float tap(float delay) const {
		float p = static_cast<float>(w) - delay;
		int i = static_cast<int>(core::fast::floorExact(p));  // (r4 perf) to the bit
		float t = p - static_cast<float>(i);
		float a = buf[i & kMask], b = buf[(i + 1) & kMask];
		return a + (b - a) * t;
	}
	float process(float x) {
		buf[w] = x;
		float out = 0.f;
		for (int k = 0; k < 2; k++) {
			float ph = phase + 0.5f * static_cast<float>(k);
			if (ph >= 1.f)
				ph -= 1.f;
			float s = std::sin(3.14159265f * ph);
			out += s * s * tap(1.f + kWindow * (1.f - ph));
		}
		phase += 1.f / kWindow;
		if (phase >= 1.f)
			phase -= 1.f;
		w = (w + 1) & kMask;
		return out;
	}
};

struct DcBlock {
	float x1 = 0.f, y1 = 0.f, a = 0.9993f;
	void set(float sr) { a = 1.f - 2.f * 3.14159265f * 5.f / sr; }
	float process(float x) {
		float y = x - x1 + a * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};

struct SpaceIn {
	float sendL = 0.f, sendR = 0.f;
	float dryL = 0.f, dryR = 0.f;
	float revDecay = 0.6f, shimmer = 0.2f, revReturn = 0.6f;
	int program = lex224::LARGE_HALL_B;
	float echoRate = 0.35f, echoFeedback = 0.35f, echoReturn = 0.25f;
	float master = 0.7f;
	// (2026-11-05, son) The detail (+ESPACE 3/3); at rest, the sound of before.
	float revPre = kRvPreRest, revTone = kRvToneRest, revDiff = kRvDiffRest;
	int echoSync = 0;       // 0 = free (REPEAT RATE), else kEcSyncBeats
	float echoWidth = 0.f;  // 0 = mono, 1 = the right side half a repeat later
	float bpm = 120.f;      // Core's tempo, for Ec Sync
	// (FINAL) The floor (BrumeEngine::Fin); 0 / false: the sound of before.
	float lowCutHz = 0.f;    // the whole machine, before the limiter
	float bassMonoHz = 0.f;  // the sides high-passed: the lows mono
	float sendCutHz = 0.f;   // the sends into the echo and the reverb
	bool limitHold = false;  // the limiter holds its peak 30 ms
};

struct Space {
	Memo mDecay, mTone;  // (corrlis)
	static constexpr float kFeedRms = 0.01f;  // (fix2) -60 dBFS: the reverb is fed
	static constexpr float kTailRms = 2.5f;  // the reverb's output never holds more
	static constexpr float kLimit = 6.f;
	static constexpr float kCeiling = 9.5f;
	// (2026-11-17, fix) The gain of the master: x2.2 before, -4 dB now (rapport
	// sortie: BRUME's drone sat 4.7 dB over the bass in 60-250 Hz). For every
	// patch: the Master knob keeps its place, the machine is 4 dB lower.
	static constexpr float kMasterGain = 2.2f * 0.631f;
	float masterS = -1.f;  // (2026-11-17, fix) Master glides (10 ms): a jump of the knob clicked
	float masterK = 0.f;
	re201::Engine echo;
	lex224::Engine reverb;
	OctaveUp shiftL, shiftR;
	DcBlock dcL, dcR, fbL, fbR;
	float sr = 48000.f;
	float tailEnv = 0.f, ride = 1.f;
	// (2026-11-18, fix2) The tail's level when nothing feeds the reverb any
	// more: an infinite Decay with the shimmer kept climbing back (+1.3 dB from
	// 20 to 40 s after the notes, up to the guard); now it holds where it was.
	float feedEnv = 0.f, holdRms = 0.f, feedPeak = 0.f, peakK = 0.9999f;
	float limEnv = 0.f, limGain = 1.f;
	float lastRevL = 0.f, lastRevR = 0.f;
	// (an2212 moteurs) Rv Size (the 224's program) changed by the hand or half way
	// of a morph: the 224 empties its memory at once, the tail was cut in one
	// sample. The return down in 30 ms, the change, back in 30 ms (as ROSÉE's).
	int progNow = -1;
	float progGain = 1.f;
	bool wideOn = false;  // (an2212 moteurs) Ec Width was up: its line holds the echo of now
	int wideFill = 0;     // samples of it written since
	float riseK = 0.f, fallK = 0.f, envK = 0.f, rideK = 0.f;
	// For the display and the tests.
	float revOut = 0.f, echoOut = 0.f;
	// (2026-11-05, son) Ec Sync: the clock of the replica (it sets head 1's
	// delay; BRUME listens to head 3, 2.75 times longer), pulses from a counter
	// on Core's tempo. Ec Width: the echo half a repeat later on the right.
	double syncCount = 0.0;
	int syncHigh = 0;
	std::vector<float> wide = std::vector<float>(static_cast<size_t>(1.4f * 192000.f) + 8, 0.f);
	int wideW = 0;
	// (FINAL) The floor's filters, the limiter's hold, TAILS (the space emptied).
	core::dyn::HighPass lowCut, sideCut, sendCut;
	float lowCutAt = 0.f, sideCutAt = 0.f, sendCutAt = 0.f;
	int limHoldLeft = 0;
	bool tailsAsked = false;  // TAILS: the returns down in 30 ms, the space emptied, back up in 30 ms
	float tailsGain = 1.f;
	/// TAILS (Delete + Repeat, the panel): the echo, the reverb and its shimmer emptied.
	void cutTails() { tailsAsked = true; }
	/// A filter of the floor at `hz` (0 = off: its memory cleared, so that it starts clean).
	void floorSet(core::dyn::HighPass& f, float& at, float hz) {
		if (hz == at)
			return;
		if (!(at > 0.f))
			f.reset();
		at = hz;
		f.set(hz, sr);
	}

	void setSampleRate(float rate) {
		sr = rate;
		echo.setSampleRate(rate);
		reverb.setSampleRate(rate);
		dcL.set(rate);
		dcR.set(rate);
		fbL.a = fbR.a = 1.f - 2.f * 3.14159265f * 200.f / rate;  // the shimmer path: above 200 Hz
		envK = 1.f - std::exp(-1.f / (0.3f * rate));
		peakK = std::exp(-1.f / (4.f * rate));  // (fix2) the feed's peak, released over 4 s
		rideK = 1.f - std::exp(-1.f / (0.05f * rate));
		fallK = std::exp(-1.f / (0.3f * rate));
		masterK = 1.f - std::exp(-1.f / (0.01f * rate));
		shiftL.clear();
		shiftR.clear();
		std::fill(wide.begin(), wide.end(), 0.f);
		wideW = 0;
		syncCount = 0.0;
		syncHigh = 0;
		// (FINAL) The floor's filters worked out again at the new rate.
		lowCutAt = sideCutAt = sendCutAt = -1.f;
		lowCut.hz = sideCut.hz = sendCut.hz = -1.f;
	}

	void process(const SpaceIn& in, float& outL, float& outR) {
		// --- the tape echo (mono)
		re201::Params ep;
		ep.mode = 2;  // head 3 alone
		ep.rate = in.echoRate;
		ep.intensity = 0.46f * std::fmin(std::fmax(in.echoFeedback, 0.f), 1.f);
		ep.echo = 1.f;
		ep.reverb = 0.f;
		ep.instrument = 0.5f;
		// (FINAL) Rv Cut: the sends high-passed before the echo and the reverb.
		float sendL = in.sendL, sendR = in.sendR;
		floorSet(sendCut, sendCutAt, in.sendCutHz);
		if (sendCutAt > 0.f) {
			sendL = sendCut.process(0, sendL);
			sendR = sendCut.process(1, sendR);
		}
		re201::Inputs ei;
		ei.fromPa = 0.5f * (sendL + sendR);
		ei.paOn = true;
		if (in.echoSync > 0 && in.echoSync < kEcSyncSteps) {
			// Head 3 on the division: a pulse every division / 2.75 (the
			// replica folds a period out of its range by octaves).
			double period = kEcSyncBeats[in.echoSync] * 60.0 / std::fmax(in.bpm, 20.f) / (re201::kHeadCm[2] / re201::kHeadCm[0]) * sr;
			if (++syncCount >= period) {
				syncCount -= period;
				syncHigh = static_cast<int>(0.002f * sr) + 1;
			}
			ei.clock = syncHigh > 0 ? 5.f : 0.f;
			ei.clockOn = true;
			if (syncHigh > 0)
				syncHigh--;
		}
		else
			syncCount = 0.0;
		re201::Outputs eo;
		echo.process(ep, ei, eo);
		float e = eo.audio;
		echoOut = e;
		float eR = e;
		if (in.echoWidth > 0.f) {
			int n = static_cast<int>(wide.size());
			if (!wideOn) {  // (an2212 moteurs) the line held the echo of the last time Width was up
				wideOn = true;
				wideFill = 0;
			}
			wide[static_cast<size_t>(wideW)] = e;
			int d = std::min(n - 2, std::max(1, static_cast<int>(0.5f * echo.headDelay(2) * sr)));
			int rd = wideW - d;
			if (rd < 0)
				rd += n;
			float w = std::fmin(in.echoWidth, 1.f);
			if (wideFill < d + static_cast<int>(0.02f * sr)) {  // until the line holds this echo: mono, then in over 20 ms
				wideFill++;
				w *= std::fmax(0.f, static_cast<float>(wideFill - d) / (0.02f * sr));
			}
			eR = e + (wide[static_cast<size_t>(rd)] - e) * w;
			wideW = wideW + 1 < n ? wideW + 1 : 0;
		}
		else
			wideOn = false;

		// --- the reverb and its shimmer
		lex224::Params rp;
		const int progWant = in.program < 0 ? 0 : (in.program > lex224::PROGRAMS - 1 ? lex224::PROGRAMS - 1 : in.program);
		if (progNow < 0)
			progNow = progWant;
		if (progWant != progNow) {
			progGain -= 1.f / (0.03f * sr);
			if (progGain <= 0.f) {
				progGain = 0.f;
				progNow = progWant;
			}
		}
		else if (progGain < 1.f)
			progGain = std::fmin(1.f, progGain + 1.f / (0.03f * sr));
		rp.net.program = progNow;
		float rt = mDecay.of(in.revDecay, reverbSeconds);
		// Above its guard the tail is shortened (4 s) until it is under it again:
		// riding the input down is not enough for a loop that keeps what it holds.
		if (tailEnv > kTailRms * kTailRms)
			rt = std::fmin(rt, 4.f);
		rp.net.midTime = rt;
		rp.net.bassTime = reverbInfinite(in.revDecay) ? rt : rt * 1.25f;
		// (2026-11-05, son) Rv Pre, Rv Tone, Rv Diff; at rest the network's own.
		if (!atRest(in.revPre, kRvPreRest))
			rp.net.predelayMs = rvPreMs(in.revPre);
		if (!atRest(in.revTone, kRvToneRest))
			rp.net.trebleHz = std::round(mTone.of(in.revTone, rvToneHz) / 50.f) * 50.f;
		if (!atRest(in.revDiff, kRvDiffRest))
			rp.net.diffusion = rvDiffusion(in.revDiff);
		rp.mix = 1.f;
		float sh = std::fmin(std::fmax(in.shimmer, 0.f), 3.f) * 0.55f * ride;  // (2026-11-17) up to 1.5: BrumeEngine's spaceLaw; (fix2) 3
		float upL = shiftL.process(fbL.process(lastRevL)), upR = shiftR.process(fbR.process(lastRevR));
		lex224::Inputs ri;
		float feedL = sendL + 0.5f * e, feedR = sendR + 0.5f * e;  // before the ride (else it starves itself)
		feedEnv += (0.5f * (feedL * feedL + feedR * feedR) - feedEnv) * envK;
		ri.left = ride * (sendL + 0.5f * e) + sh * 2.5f * std::tanh(upR * 0.4f);
		ri.right = ride * (sendR + 0.5f * e) + sh * 2.5f * std::tanh(upL * 0.4f);
		lex224::Outputs ro;
		reverb.process(rp, ri, ro);
		float rl = 0.5f * (ro.out[0] + ro.out[1]), rr = 0.5f * (ro.out[2] + ro.out[3]);
		if (progGain < 1.f) {
			rl *= progGain;
			rr *= progGain;
		}
		lastRevL = rl;
		lastRevR = rr;
		// The guard of the tail.
		tailEnv += (0.5f * (rl * rl + rr * rr) - tailEnv) * envK;
		float rms = std::sqrt(tailEnv);
		// Fed (over -60 dBFS rms into the reverb): the hold follows the tail;
		// not fed: the guard comes down to where the tail was (+0.5 dB).
		// (the feed under half its recent peak: the hold only comes down with
		// the tail, an echo dying out keeps feeding for long)
		feedPeak = std::fmax(feedEnv, feedPeak * peakK);
		if (feedEnv > kFeedRms * kFeedRms && feedEnv > 0.25f * feedPeak)
			holdRms = rms;
		else
			holdRms = std::fmin(holdRms, rms);
		float guard = std::fmin(kTailRms, std::fmax(holdRms * 1.06f, kFeedRms));
		float want = rms > guard ? guard / rms : 1.f;
		ride += (want - ride) * rideK;
		revOut = rms;

		// (FINAL) TAILS: the returns down in 30 ms, then the space emptied (the
		// tape of the echo, the 224, the shimmer), the returns back in 30 ms.
		if (tailsAsked || tailsGain < 1.f) {
			float k = 1.f / (0.03f * sr);
			if (tailsAsked) {
				tailsGain -= k;
				if (tailsGain <= 0.f) {
					tailsGain = 0.f;
					tailsAsked = false;
					echo.clearSound();
					reverb.reset();
					shiftL.clear();
					shiftR.clear();
					lastRevL = lastRevR = 0.f;
					tailEnv = 0.f;
					ride = 1.f;
					feedEnv = holdRms = feedPeak = 0.f;
					std::fill(wide.begin(), wide.end(), 0.f);
				}
			}
			else
				tailsGain = std::fmin(1.f, tailsGain + k);
			rl *= tailsGain;
			rr *= tailsGain;
			e *= tailsGain;
			eR *= tailsGain;
		}
		// --- the master
		float l = in.dryL + in.revReturn * rl + in.echoReturn * e;
		float r = in.dryR + in.revReturn * rr + in.echoReturn * eR;
		if (masterS < 0.f)
			masterS = in.master;  // the first sample: where the knob is
		masterS += (in.master - masterS) * masterK;
		l = dcL.process(l) * masterS * kMasterGain;
		r = dcR.process(r) * masterS * kMasterGain;
		// (FINAL) LOW CUT and BASS MONO, before the limiter (it no longer rides the lows that are gone).
		floorSet(lowCut, lowCutAt, in.lowCutHz);
		if (lowCutAt > 0.f) {
			l = lowCut.process(0, l);
			r = lowCut.process(1, r);
		}
		floorSet(sideCut, sideCutAt, in.bassMonoHz);
		if (sideCutAt > 0.f) {
			float mid = 0.5f * (l + r), side = sideCut.process(0, 0.5f * (l - r));
			l = mid + side;
			r = mid - side;
		}
		float peak = std::fmax(std::fabs(l), std::fabs(r));
		if (in.limitHold) {
			// (FINAL) A peak is held 30 ms before the envelope lets go, and held
			// again by every peak within 5 % of it: under a low note (down to
			// 17 Hz) the gain no longer ripples at each cycle; it lets go when
			// the sound falls (and over a second when it falls a little).
			if (peak >= limEnv) {
				limEnv = peak;
				limHoldLeft = static_cast<int>(0.03f * sr);
			}
			else if (peak >= 0.95f * limEnv) {
				limHoldLeft = static_cast<int>(0.03f * sr);
				limEnv += (peak - limEnv) * (1.f / sr);  // a crest a little lower: let go over a second, not at each cycle
			}
			else if (limHoldLeft > 0)
				limHoldLeft--;
			else
				limEnv = limEnv * fallK + peak * (1.f - fallK);
		}
		else
			limEnv = peak > limEnv ? peak : limEnv * fallK + peak * (1.f - fallK);
		float g = limEnv > kLimit ? kLimit / limEnv : 1.f;
		l *= g;
		r *= g;
		limGain = g;
		outL = kCeiling * std::tanh(l / kCeiling);
		outR = kCeiling * std::tanh(r / kCeiling);
		if (!std::isfinite(outL) || !std::isfinite(outR)) {
			outL = outR = 0.f;
			reverb.reset();
			shiftL.clear();
			shiftR.clear();
		}
	}
};

}  // namespace brume
