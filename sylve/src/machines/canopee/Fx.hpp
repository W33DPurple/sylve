#pragma once
// CANOPÉE — the common effects of a layer, after the engine's own.
//
// The engine's effects stay where they are (the Juno's chorus is the Juno's,
// the JP-8000's delay the JP-8000's): these come after, one chain per layer,
// three sends from the layer's signal:
//   CHORUS  the chorus of the Juno-106 replica (juno::Chorus, the BBD lines and
//           their LFO, unchanged): mode I, II or I+II, on the layer as a send;
//   ECHO    the stereo tape delay of the TR-1000 replica's master section
//           (r1000::Delay, unchanged), its time on Push Core's tempo;
//   REVERB  the eight-line feedback delay network of the same section
//           (r1000::Reverb, unchanged), fed by the layer and by the echo.
// Each has a send per layer (0 = the effect is not run at all, the layer is
// exactly the engine's signal). Nothing is allocated after construction: the
// delay line is sized for 1.5 s at 192 kHz once.
// (2026-11-05, son) The echo and the reverb are spacefx's (../SpaceDetail.hpp):
// the TR-1000's Delay and Reverb, the same lines, with their damping, a
// low-cut and a ping-pong in the echo's loop and a pre-delay before the
// reverb reachable per layer (FX 4 ECHO+RVB). At rest, sample for sample the sound of before.
#include "../juno106/Chorus.hpp"
#include "../SpaceDetail.hpp"

#include <cmath>

namespace canopee {

/// The echo time, in sixteenths of Core's tempo.
constexpr int kEchoTimes = 8;
constexpr float kEchoSixteenths[kEchoTimes] = {1.f, 2.f, 3.f, 4.f, 6.f, 8.f, 12.f, 16.f};
constexpr const char* kEchoNames[kEchoTimes] = {"1/16", "1/8", "3/16", "1/4", "3/8", "1/2", "3/4", "1/1"};
constexpr float kEchoMaxSeconds = 1.5f;
constexpr float kReverbGain = 0.4f;  // what the network returns, against the layer

struct FxSettings {
	float chorus = 0.f;     // send 0..1
	int chorusMode = 1;     // 1 = I, 2 = II, 3 = I+II
	float echo = 0.f;       // send 0..1
	int echoTime = 2;       // index in kEchoSixteenths: 3/16, the dotted eighth of forest psytrance
	float feedback = 0.45f; // 0..0.9
	float reverb = 0.f;     // send 0..1
	float decay = 4.f;      // seconds, 0.5..20
	float duck = 0.f;       // 0..1: how much the kick of the side-chain bus takes off (0 = no duck)
	// (2026-11-05, sound batch) FX 4/4 SEND/DUCK: the sound's sends to Push
	// Core's shared reverb (A) and echo (B) (core/SharedFx.hpp), and the detail
	// of its Duck (core/Dyn.hpp: Duck is the DEPTH). The defaults are the duck
	// of before (it follows the kick's own envelope: no attack, no hold).
	float sendA = 0.f, sendB = 0.f;  // 0..1
	float sendC = 0.f, sendD = 0.f;  // (v1 coherence) to Core's buses C and D (FX 5/6 SENDS A-D), 0..1
	int duckSource = 0;              // 0 = the kick of the side-chain bus, 1 = the other sound
	float duckAttack = 0.f;          // ms, 0..50
	float duckHold = 0.f;            // ms, 0..500
	float duckRelease = 1.f;         // ms, 1..2000
	float duckCurve = 0.f;           // 0..1
	// (2026-11-05, son) The detail (knobs 0..1, spacefx's laws; at rest the sound of before).
	float echoHiCut = spacefx::kHiCutRest;  // the low-pass in the loop: 1-16 kHz, 6 kHz at rest
	float echoLoCut = 0.f;                  // a high-pass in the loop: off, 20 Hz-1 kHz
	float echoPing = 0.f;                   // 0 each side feeds itself, 1 they cross
	float reverbPre = 0.f;                  // pre-delay: 0-250 ms
	float reverbDamp = spacefx::kDampRest;  // the low-pass of the lines: 1-16 kHz, 5 kHz at rest

	bool any() const { return chorus > 0.f || echo > 0.f || reverb > 0.f; }
	/// The detail as spacefx takes it (the rest exactly: 6 kHz, 5 kHz).
	spacefx::EchoDetail echoDetail() const {
		spacefx::EchoDetail d;
		d.hiCutHz = std::fabs(echoHiCut - spacefx::kHiCutRest) < 1e-4f ? 6000.f : spacefx::hiCutHz(echoHiCut);
		d.loCutHz = spacefx::loCutHz(echoLoCut);
		d.pingPong = echoPing < 0.f ? 0.f : (echoPing > 1.f ? 1.f : echoPing);
		return d;
	}
	spacefx::ReverbDetail reverbDetail() const {
		spacefx::ReverbDetail d;
		d.preMs = spacefx::preMs(reverbPre);
		d.dampHz = std::fabs(reverbDamp - spacefx::kDampRest) < 1e-4f ? 5000.f : spacefx::dampHz(reverbDamp);
		return d;
	}
};

struct LayerFx {
	juno::Chorus chorus;
	spacefx::Delay delay;
	spacefx::Reverb reverb;
	float sampleRate = 48000.f;
	bool chorusRunning = false, echoRunning = false, reverbRunning = false;
	int chorusIdle = 0;  // (v10) samples with nothing into the chorus

	LayerFx() {
		delay.allocate(static_cast<int>(kEchoMaxSeconds * 192000.f) + 16);
		setSampleRate(48000.f);
	}
	void setSampleRate(float sr) {
		sampleRate = sr;
		chorus.setSampleRate(sr);
		reverb.setSampleRate(sr);
		clear();
	}
	void clear() {
		chorus.reset();
		delay.clear();
		reverb.clear();
		chorusRunning = echoRunning = reverbRunning = false;
	}

	// (final) A send brought back to 0 (by hand, a scene, a lock of a step) no
	// longer cuts the tail and empties the lines on the audio thread (1 to 2 MB
	// a layer): the effect goes on with nothing coming in until what it holds
	// has died away (below kTailFloor for longer than its own loop), then it
	// stops. What is left in its lines then is under -100 dB.
	static constexpr float kTailFloor = 1e-5f;
	int echoQuiet = 0, reverbQuiet = 0;
	float echoSeconds = 0.f, echoFeedback = 0.f;  // what the echo rings with after its send went
	int echoTimeIndex = 2;
	/// An echo or a reverb still ringing with its send at 0: process() must be
	/// called while this is true (the layer calls it when a send is up or this).
	bool ringing() const { return echoRunning || reverbRunning; }
	/// (v10) One of them still empties itself, its send at 0: CANOPEE does not
	/// fall asleep on it (the tail would stay in the lines and never end).
	bool emptying(const FxSettings& s) const { return (echoRunning && s.echo <= 0.f) || (reverbRunning && s.reverb <= 0.f); }

	// (crash test, 17/11) The returns kept in proportion: everything at the top
	// (Echo 1, Feedback 0.9, Reverb 1, Decay 20, two sounds, nine notes) made
	// 48 V before the guard. The echo's return comes down with its feedback past
	// 0.6 (the sum of the repeats grows as 1 / (1 - fb): -6 dB at 0.9, the
	// repeats and their length untouched), and the echo and the reverb share
	// one level when their sends add up past 1 (an equal-power share). Below
	// both, exactly as before.
	static float wetShare(const FxSettings& s) {
		float sum = (s.echo > 0.f ? s.echo : 0.f) + (s.reverb > 0.f ? s.reverb : 0.f);
		return sum > 1.f ? 1.f / std::sqrt(sum) : 1.f;
	}
	static float echoReturn(float fb, const FxSettings& s) {
		float g = fb > 0.6f ? std::sqrt((1.f - fb) / 0.4f) : 1.f;
		return g * wetShare(s);
	}
	/// (v10) The reverb past half its travel gives back what it adds (-4.4 dB at
	/// the top: Own Rvb at 100 % lifted SOURCE by 6.8 LU, 8.76 V). Up to 50 %: as before.
	static float reverbShare(float reverb) { return reverb > 0.5f ? 1.f - 0.8f * ((reverb > 1.f ? 1.f : reverb) - 0.5f) : 1.f; }
	/// One sample of the layer, in place. `bpm`: Push Core's tempo.
	void process(float& l, float& r, const FxSettings& s, float bpm) {
		if (s.chorus <= 0.f && chorusRunning) {
			chorus.reset();  // a few hundred floats: the chorus has no tail to keep
			chorusRunning = false;
		}
		if (s.chorus > 0.f) {
			chorusRunning = true;
			chorus.setMode(s.chorusMode < 1 ? 1 : (s.chorusMode > 3 ? 3 : s.chorusMode));
			float x = s.chorus * 0.5f * (l + r);
			// (v10) Nothing coming in for 0.3 s (longer than the BBD lines): the chorus
			// rests, and its hiss with it (0.2 mV, faithful to the Juno's MN3009): it
			// kept CANOPEE awake at -87 dBFS forever after the last note (v8 perf:
			// 10.6 % of a core stopped). It takes up again at the first sample in.
			chorusIdle = std::fabs(x) < 1e-7f ? chorusIdle + 1 : 0;
			if (chorusIdle < static_cast<int>(0.3f * sampleRate)) {
				float cl = 0.f, cr = 0.f;
				chorus.process(x, cl, cr);
				l += cl - x;
				r += cr - x;
			}
		}
		float el = 0.f, er = 0.f;
		if (s.echo > 0.f) {
			echoRunning = true;
			echoQuiet = 0;
			float beat = 60.f / (bpm > 20.f ? bpm : 120.f);
			int t = s.echoTime < 0 ? 0 : (s.echoTime >= kEchoTimes ? kEchoTimes - 1 : s.echoTime);
			float seconds = beat * 0.25f * kEchoSixteenths[t];
			if (seconds > kEchoMaxSeconds)
				seconds = kEchoMaxSeconds;
			float fb = s.feedback < 0.f ? 0.f : (s.feedback > 0.9f ? 0.9f : s.feedback);
			echoSeconds = seconds;
			echoFeedback = fb;
			delay.step(s.echo * l, s.echo * r, seconds, fb, sampleRate, el, er, s.echoDetail());
			const float g = echoReturn(fb, s);
			el *= g;
			er *= g;
		}
		else if (echoRunning) {
			// The send went: the echoes ring off with what they had.
			delay.step(0.f, 0.f, echoSeconds, echoFeedback, sampleRate, el, er, s.echoDetail());
			const float g = echoReturn(echoFeedback, s);
			el *= g;
			er *= g;
			bool quiet = std::fabs(el) < kTailFloor && std::fabs(er) < kTailFloor;
			echoQuiet = quiet ? echoQuiet + 1 : 0;
			if (echoQuiet > static_cast<int>((echoSeconds + 0.05f) * sampleRate))
				echoRunning = false;
		}
		if (s.reverb > 0.f) {
			reverbRunning = true;
			reverbQuiet = 0;
			float in = s.reverb * (0.5f * (l + r) + 0.5f * (el + er));
			float rl = 0.f, rr = 0.f;
			float t60 = s.decay < 0.5f ? 0.5f : (s.decay > 20.f ? 20.f : s.decay);
			reverb.step(in, t60, sampleRate, rl, rr, s.reverbDetail());
			const float g = kReverbGain * wetShare(s) * reverbShare(s.reverb);
			l += g * rl;
			r += g * rr;
		}
		else if (reverbRunning) {
			float rl = 0.f, rr = 0.f;
			float t60 = s.decay < 0.5f ? 0.5f : (s.decay > 20.f ? 20.f : s.decay);
			reverb.step(0.f, t60, sampleRate, rl, rr, s.reverbDetail());
			l += kReverbGain * rl;
			r += kReverbGain * rr;
			bool quiet = std::fabs(rl) < kTailFloor && std::fabs(rr) < kTailFloor;
			reverbQuiet = quiet ? reverbQuiet + 1 : 0;
			// The longest line is 73 ms (and the pre-delay 250 ms at most).
			if (reverbQuiet > static_cast<int>(0.35f * sampleRate))
				reverbRunning = false;
		}
		l += el;
		r += er;
	}
};

}  // namespace canopee
