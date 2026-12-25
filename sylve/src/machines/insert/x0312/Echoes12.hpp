#pragma once
// (2026-12-03, lot 0312 effets) Three tape boxes, written here (none of the
// replicas of the plugin is one of them):
//   EP-3    the Maestro Echoplex EP-3: a loop of tape past a fixed record head
//           and a playback head that slides (DELAY: the head moved, the echo
//           bends in pitch as it goes), REPEATS, ECHO (the echo's volume), its
//           FET preamp that every note goes through, echo or not (the boost and
//           the sheen it is kept for), the tape's WOW and AGE (darker, a little
//           hiss under the echoes). Mono echo, as the box; the dry stays stereo.
//           Sources: Maestro EP-3 owner's manual (controls: Echo Delay slider,
//           Repeats, Echo Volume; "sound on sound"); the delay span 60 to
//           750 ms, the preamp's gain and tilt, the tape's losses are (est.).
//   DUB     a dub echo on the tempo: the feedback through the big filter of
//           the dub mixing desks (FILTER: low pass to the left, high pass to
//           the right, the mixer's "big knob"), RESO, a DRIVE in the loop, the
//           tape's WOBBLE, PING from mono echoes to a full ping-pong. FEEDBACK
//           is a time: the longest (16 s) is a wash that builds over the bars
//           and still dies away by itself (the house rule, core/FbGuard.hpp).
//           (est.) as a whole: a studio practice (King Tubby, Lee Perry,
//           Basic Channel), not one box.
//   ADT     Abbey Road's Artificial Double Tracking (Ken Townsend, 1966): the
//           sound and its copy from a second tape machine whose speed an
//           oscillator moves; DELAY from the flange (0) to the double (40 ms),
//           WOBBLE and SPEED of the varispeed, SPREAD the sound to one side and
//           its copy to the other, TONE of the copy's tape, BLEND its level.
//           Sources: EMI / Abbey Road accounts of ADT (the delay "a few to
//           about 30 milliseconds", the varispeed oscillator); values (est.).
// Volts in and out; the lines are made by setSampleRate(), never in process().
#include "Studio12.hpp"
#include "../../../core/SharedFx.hpp"  // core::sfx::kEchoBeats, kEchoTimeNames (the times of SYNC DLY)

namespace ins12 {

using insv2::Line;
using insv2::Svf;

/// The loop gain that falls 74 dB (5 V to 1 mV) in `seconds` with echoes
/// `period` seconds apart: a feedback held as a time, so that the longest echo
/// still dies away by itself.
inline float loopGainFor(float period, float seconds) {
	return fastd::expF(-2.302585f * 3.7f * period / std::max(seconds, 0.05f));
}

// --- EP-3 ---------------------------------------------------------------------------------
constexpr const char* kLabelsEp3Sync[6] = {"FREE", "1/16", "1/8T", "1/8", "1/8D", "1/4"};
constexpr float kEp3SyncBeats[6] = {0.f, 0.25f, 1.f / 3.f, 0.5f, 0.75f, 1.f};
struct Ep3 {
	static constexpr float kMin = 0.06f, kMax = 0.75f, kLineSeconds = 1.05f;
	Line line;
	housefx::OnePole tapeLp, tapeHp, preTilt[2];
	housefx::Noise rng;
	housefx::Follower env;
	float sr = 48000.f, delay = -1.f, wowPh = 0.f, flutPh = 0.f, drift = 0.f, fbY = 0.f, atAge = -1.f;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		line.alloc(static_cast<int>(kLineSeconds * sr) + 16);
		tapeHp.set(70.f, sr);
		for (auto& t : preTilt)
			t.set(2500.f, sr);
		env.set(0.005f, 0.4f, sr);
		atAge = -1.f;
		reset();
	}
	void reset() {
		line.clear();
		tapeLp.reset();
		tapeHp.reset();
		for (auto& t : preTilt)
			t.reset();
		env.reset();
		delay = -1.f;
		wowPh = flutPh = drift = fbY = 0.f;
	}
	int latency() const { return 0; }
	/// q: DELAY, REPEATS, ECHO, PREAMP, WOW, AGE, SYNC.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		int sy = pos(q[6], 6);
		float want = sy > 0 ? clampf(kEp3SyncBeats[sy] * 60.f / std::max(c.bpm, 20.f), 0.03f, kLineSeconds - 0.05f)
		                    : kMin * fastd::powF(kMax / kMin, clampf(q[0], 0.f, 1.f));
		// The head slides: a glide of a few tenths of a second (the echoes bend).
		if (delay < 0.f)
			delay = want;
		delay += lagCoef(0.25f, sr) * (want - delay);
		float age = clampf(q[5], 0.f, 1.f);
		if (age != atAge) {
			atAge = age;
			tapeLp.set(expMap(1.f - age, 2200.f, 9000.f), sr);
		}
		// The preamp: every note through it (the boost and the tilt of the FET stage, est.).
		float pre = clampf(q[3], 0.f, 1.f);
		float preG = dbToGain(6.f * pre), tilt = 0.45f * pre;
		float in[2] = {l, mono ? l : r};
		for (int k = 0; k < 2; k++) {
			float x = in[k] * preG;
			x += tilt * preTilt[k].hp(x);
			in[k] = insv2::sat(x, 9.f) / (1.f + 0.25f * pre);  // back near the level that came in
		}
		float mono2 = 0.5f * (in[0] + in[1]);
		// The tape's speed: wow (slow), flutter (fast), a drift.
		float wow = clampf(q[4], 0.f, 1.f);
		wowPh += 0.55f / sr;
		flutPh += 7.3f / sr;
		wowPh -= std::floor(wowPh);
		flutPh -= std::floor(flutPh);
		drift += lagCoef(0.7f, sr) * (rng.next() - drift);
		float mod = 1.f + wow * (0.006f * std::sin(kTwoPi * wowPh) + 0.0015f * std::sin(kTwoPi * flutPh) + 0.004f * drift);
		float d = delay * mod * sr;
		float y = line.tap(d);
		// The tape: its losses, a hiss that sits under the echoes (it follows them, est.).
		y = tapeHp.hp(tapeLp.lp(y));
		float e = env.process(y);
		y += age * 0.004f * std::min(e, 2.f) * rng.next();
		// REPEATS: the hardware runs away past about two thirds; here held as a time.
		float rep = clampf(q[1], 0.f, 1.f);
		float fb = 1.1f * rep;
		float cap = loopGainFor(delay, 22.f);
		fb = std::min(fb, cap);
		float w = mono2 + fb * fbY;
		line.push(insv2::sat(w, 7.f));
		fbY = y;
		float echo = 1.1f * clampf(q[2], 0.f, 1.f) * y;
		l = in[0] + echo;
		r = (mono ? in[0] : in[1]) + echo;
	}
};

// --- DUB ------------------------------------------------------------------------------------
struct Dub {
	static constexpr float kLineSeconds = 4.2f;  // 1 BAR at 60 BPM
	Line line[2];
	Svf lp[2], hp[2];
	housefx::Noise rng;
	float sr = 48000.f, period = -1.f, wowPh = 0.f, drift = 0.f, fbY[2] = {0.f, 0.f}, atF = -1.f, atQ = -1.f, peakTrim = 1.f;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		for (auto& x : line)
			x.alloc(static_cast<int>(kLineSeconds * sr) + 16);
		atF = -1.f;
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			line[c].clear();
			lp[c].reset();
			hp[c].reset();
			fbY[c] = 0.f;
		}
		period = -1.f;
		wowPh = drift = 0.f;
	}
	int latency() const { return 0; }
	/// q: TIME, FEEDBACK, FILTER, RESO, DRIVE, WOBBLE, PING, AMOUNT.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		int ti = pos(q[0], core::sfx::kEchoTimes);
		float want = clampf(core::sfx::kEchoBeats[ti] * 60.f / std::max(c.bpm, 20.f), 0.02f, kLineSeconds - 0.1f);
		if (period < 0.f)
			period = want;
		period += lagCoef(0.15f, sr) * (want - period);
		// FILTER: the big knob; RESO its peak.
		float f = clampf(q[2], 0.f, 1.f), rq = clampf(q[3], 0.f, 1.f);
		if (std::fabs(f - atF) > 1e-4f || rq != atQ) {
			atF = f;
			atQ = rq;
			float qv = 0.6f + 3.4f * rq * rq;
			peakTrim = 1.f / std::max(1.f, qv);  // the resonant peak never lifts the loop over unity
			float lpHz = f < 0.5f ? expMap(f * 2.f, 280.f, 9000.f) : 9000.f + 6000.f * (f - 0.5f) * 2.f;
			float hpHz = f > 0.5f ? expMap((f - 0.5f) * 2.f, 90.f, 2600.f) : expMap(f * 2.f, 25.f, 90.f);
			for (int k = 0; k < 2; k++) {
				lp[k].set(lpHz, f < 0.5f ? qv : 0.7f, sr);
				hp[k].set(hpHz, f > 0.5f ? qv : 0.7f, sr);
			}
		}
		float wob = clampf(q[5], 0.f, 1.f);
		wowPh += 0.4f / sr;
		wowPh -= std::floor(wowPh);
		drift += lagCoef(1.2f, sr) * (rng.next() - drift);
		float d = period * (1.f + wob * (0.008f * std::sin(kTwoPi * wowPh) + 0.005f * drift)) * sr;
		float fbk = clampf(q[1], 0.f, 1.f);
		float g = loopGainFor(period, expMap(fbk, 0.4f, 16.f));
		float drive = 1.f + 3.f * clampf(q[4], 0.f, 1.f);
		float ping = clampf(q[6], 0.f, 1.f);
		float y[2] = {line[0].tap(d), line[1].tap(d)};
		for (int k = 0; k < 2; k++) {
			lp[k].process(y[k]);
			hp[k].process(lp[k].lp);
			// the peak's level held: a resonant pass gives back no more than unity (est.)
			y[k] = hp[k].hp * peakTrim;
		}
		float inL = l, inR = mono ? l : r, m = 0.5f * (inL + inR);
		// PING: the input to the left line alone, each line feeding the other.
		float sendL = (1.f - ping) * inL + ping * m, sendR = (1.f - ping) * inR;
		float fl = (1.f - ping) * y[0] + ping * y[1];
		float fr = (1.f - ping) * y[1] + ping * y[0];
		float wl = sendL + g * fl, wr = sendR + g * fr;
		line[0].push(drive > 1.001f ? insv2::sat(wl * drive, 6.f) / drive : insv2::sat(wl, 9.f));
		line[1].push(drive > 1.001f ? insv2::sat(wr * drive, 6.f) / drive : insv2::sat(wr, 9.f));
		float a = 1.3f * clampf(q[7], 0.f, 1.f);
		l = inL + a * y[0];
		r = inR + a * y[1];  // a mono machine gets the ping-pong too
	}
};

// --- ADT ------------------------------------------------------------------------------------
struct Adt {
	static constexpr float kMaxMs = 40.f;
	Line line[2];
	housefx::OnePole tone[2];
	housefx::Noise rng;
	float sr = 48000.f, ph = 0.f, drift = 0.f, dS = -1.f, atTone = -1.f;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		for (auto& x : line)
			x.alloc(static_cast<int>(0.06f * sr) + 16);
		atTone = -1.f;
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			line[c].clear();
			tone[c].reset();
		}
		ph = drift = 0.f;
		dS = -1.f;
	}
	int latency() const { return 0; }
	static void pan(float p, float& gl, float& gr) {
		float a = (clampf(p, -1.f, 1.f) + 1.f) * 0.25f * kPi;
		gl = 1.41421356f * std::cos(a);
		gr = 1.41421356f * std::sin(a);
	}
	/// q: DELAY, WOBBLE, SPEED, SPREAD, TONE, BLEND.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		float want = 0.3f + (kMaxMs - 0.3f) * clampf(q[0], 0.f, 1.f) * clampf(q[0], 0.f, 1.f);
		if (dS < 0.f)
			dS = want;
		dS += lagCoef(0.08f, sr) * (want - dS);
		float tn = clampf(q[4], 0.f, 1.f);
		if (tn != atTone) {
			atTone = tn;
			for (auto& t : tone)
				t.set(expMap(tn, 2500.f, 18000.f), sr);
		}
		ph += expMap(clampf(q[2], 0.f, 1.f), 0.05f, 4.f) / sr;
		ph -= std::floor(ph);
		drift += lagCoef(0.9f, sr) * (rng.next() - drift);
		float wob = clampf(q[1], 0.f, 1.f);
		// the varispeed: a sine and a drift; never under the line's head
		float ms = dS + wob * (0.25f + 0.08f * dS) * (std::sin(kTwoPi * ph) + 0.5f * drift) * std::min(1.f, 0.4f + dS / 8.f);
		ms = clampf(ms, 0.05f, kMaxMs + 8.f);
		float d = ms * 0.001f * sr;
		float inL = l, inR = mono ? l : r;
		line[0].push(inL);
		line[1].push(inR);
		float cl = tone[0].lp(line[0].tap(d)), cr = tone[1].lp(line[1].tap(d));
		float s = clampf(q[3], 0.f, 1.f), b = clampf(q[5], 0.f, 1.f);
		float dl, dr, kl, kr;
		pan(-s, dl, dr);
		pan(s, kl, kr);
		float norm = 1.f / std::sqrt(1.f + b * b);
		// the copy of each side lands on the other: a stereo source keeps its picture
		float copyL = 0.5f * (cl + cr) + 0.5f * (1.f - s) * (cl - cr);
		float copyR = 0.5f * (cl + cr) + 0.5f * (1.f - s) * (cr - cl);
		float ol = norm * (dl * inL + b * kl * copyL);
		float orr = norm * (dr * inR + b * kr * copyR);
		l = ol;
		r = orr;  // a mono machine gets the double side by side as well
	}
};

}  // namespace ins12
