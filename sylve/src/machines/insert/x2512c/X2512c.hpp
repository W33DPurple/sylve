#pragma once
// (lot 2512c, effets) Eleven inserts more, at the end of the list (core/Insert.hpp;
// the keys are what is saved):
//   CHAINSAW  a curve with a hole, two humps (Chainsaw.hpp), Drives
//   UNSTABLE  a fuzz that starts to sing (Unstable.hpp), Drives
//   VARICLK   a delay played by its clock (VariClock.hpp), Delays
//   HOSE      two tubes of air (Hose.hpp), Delays
//   HAMMER    from nothing to a brick wall, dirty (Hammer.hpp), Dynamics
//   SUBWOOF   an octave under (Subwoof.hpp), EQ & Tone
//   DISPERSE  every frequency at its own time (Disperse.hpp), Filters
//   SPECDLY   an echo a band (SpecDelay.hpp), Delays
//   FLYBY     it goes past, on the tempo (Flyby.hpp), Modulation
//   TIMEBEND  the last bar under a hand (TimeBend.hpp), Rhythm
//   FORMANT   the size of the body, not the note (Formant.hpp), Sound Design
// Each is made on the UI thread when first wanted (sons4::Lazy). Free of <rack.hpp>.
#include "Chainsaw.hpp"
#include "Disperse.hpp"
#include "Flyby.hpp"
#include "Formant.hpp"
#include "Hammer.hpp"
#include "Hose.hpp"
#include "SpecDelay.hpp"
#include "Subwoof.hpp"
#include "TimeBend.hpp"
#include "Unstable.hpp"
#include "VariClock.hpp"

#include <cstdio>

namespace ins28 {

enum Place { P_CHAINSAW, P_UNSTABLE, P_VARICLK, P_HOSE, P_HAMMER, P_SUBWOOF, P_DISPERSE, P_SPECDLY, P_FLYBY, P_TIMEBEND, P_FORMANT, kX28Fx };

struct InsertFx {
	sons4::Lazy<ChainsawFx> chainsaw;
	sons4::Lazy<UnstableFx> unstable;
	sons4::Lazy<VariClockFx> variclk;
	sons4::Lazy<HoseFx> hose;
	sons4::Lazy<HammerFx> hammer;
	sons4::Lazy<SubwoofFx> subwoof;
	sons4::Lazy<DisperseFx> disperse;
	sons4::Lazy<SpecDelayFx> specdly;
	sons4::Lazy<FlybyFx> flyby;
	sons4::Lazy<TimeBendFx> timebend;
	sons4::Lazy<FormantFx> formant;
	template <class F>
	void each(F f) {
		f(P_CHAINSAW, chainsaw);
		f(P_UNSTABLE, unstable);
		f(P_VARICLK, variclk);
		f(P_HOSE, hose);
		f(P_HAMMER, hammer);
		f(P_SUBWOOF, subwoof);
		f(P_DISPERSE, disperse);
		f(P_SPECDLY, specdly);
		f(P_FLYBY, flyby);
		f(P_TIMEBEND, timebend);
		f(P_FORMANT, formant);
	}
	void serviceUi(int chosen, int asked, float sr) {
		each([&](int p, auto& z) { z.service(chosen == p || asked == p, sr); });
	}
	bool ready(int p) {
		bool ok = true;
		each([&](int k, auto& z) {
			if (k == p)
				ok = z.take();
		});
		return ok;
	}
	void setSampleRate(float sr) {
		each([&](int, auto& z) {
			if (z.audio)
				z.audio->setSampleRate(sr);
		});
	}
	void reset(int p) {
		each([&](int k, auto& z) {
			if ((k == p || p < 0) && z.audio)
				z.audio->reset();
		});
	}
	int latency(int p) const {
		return p == P_CHAINSAW ? ChainsawFx::latency() : p == P_UNSTABLE ? UnstableFx::latency() : p == P_FORMANT && formant.audio ? formant.audio->latency() : 0;
	}
	void process(int p, float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		switch (p) {
			case P_CHAINSAW: chainsaw.audio->process(l, r, q, mono, c); break;
			case P_UNSTABLE: unstable.audio->process(l, r, q, mono, c); break;
			case P_VARICLK: variclk.audio->process(l, r, q, mono, c); break;
			case P_HOSE: hose.audio->process(l, r, q, mono, c); break;
			case P_HAMMER: hammer.audio->process(l, r, q, mono, c); break;
			case P_SUBWOOF: subwoof.audio->process(l, r, q, mono, c); break;
			case P_DISPERSE: disperse.audio->process(l, r, q, mono, c); break;
			case P_SPECDLY: specdly.audio->process(l, r, q, mono, c); break;
			case P_FLYBY: flyby.audio->process(l, r, q, mono, c); break;
			case P_TIMEBEND: timebend.audio->process(l, r, q, mono, c); break;
			case P_FORMANT: formant.audio->process(l, r, q, mono, c); break;
			default: break;
		}
	}
};
/// Seconds of nothing in and nothing out before it may sleep: what a memory may still say.
inline float idleSeconds(int p) {
	switch (p) {
		case P_VARICLK: return 11.f;  // 2.7 s of cells at a quarter of the clock
		case P_SPECDLY: return 2.4f;
		case P_TIMEBEND: return 10.f;
		case P_FLYBY: return 1.2f;
		case P_DISPERSE: return 0.8f;
		case P_FORMANT: case P_SUBWOOF: return 0.4f;
		default: return 0.25f;
	}
}
inline float allow(int p) { return p == P_VARICLK || p == P_SPECDLY || p == P_SUBWOOF ? 2.f : 1.6f; }
/// The settings whose value is a size of the world. False: a percent will do.
inline bool valueText(int p, int k, float v, char* out, size_t size) {
	auto time = [&](float t) {
		std::snprintf(out, size, t < 0.001f ? "%.0f us" : t < 0.01f ? "%.1f ms" : t < 1.f ? "%.0f ms" : "%.1f s", static_cast<double>(t < 0.001f ? 1e6f * t : t < 1.f ? 1000.f * t : t));
		return true;
	};
	auto freq = [&](float f) {
		std::snprintf(out, size, f < 10.f ? "%.1f Hz" : (f < 1000.f ? "%.0f Hz" : "%.1f kHz"), static_cast<double>(f < 1000.f ? f : 0.001f * f));
		return true;
	};
	auto say = [&](const char* form, float x) {
		std::snprintf(out, size, form, static_cast<double>(x));
		return true;
	};
	switch (p) {
		case P_CHAINSAW: return k == 1 || k == 2 ? say("%+.0f dB", 34.f * (clamp01(v) - 0.5f)) : false;
		case P_VARICLK: return k == 4 ? freq(expMap(v, 0.05f, 14.f)) : k == 3 ? say("%.1f oct", clamp01(v)) : false;
		case P_HOSE: return k == 0 ? time(HoseFx::seconds(v)) : false;
		case P_HAMMER: return k == 0 ? say("%+.0f dB", 40.f * clamp01(v) - 8.f) : k == 1 ? time(HammerFx::attack(v)) : k == 2 ? time(HammerFx::release(v)) : k == 6 ? say("%+.0f dB", 24.f * clamp01(v) - 12.f) : false;
		case P_SUBWOOF: return k == 3 ? say("%+.0f dB", 12.f * clamp01(v)) : false;
		case P_DISPERSE: return k == 0 ? freq(DisperseFx::hz(v)) : false;
		case P_FLYBY: return k == 1 ? say("%.0f km/h", 3.6f * FlybyFx::perSecond(v)) : k == 2 ? say("%.0f m", FlybyFx::metres(v)) : false;
		case P_FORMANT: return k == 0 ? say("%+.1f st", FormantFx::semis(v)) : k == 1 ? freq(expMap(v, 90.f, 700.f)) : false;
		default: return false;
	}
}

}  // namespace ins28

/// The eleven entries of core::kInsertSpecs.
#define X2512C_INSERT_SPECS \
	{"CHAINSAW", "CHAINSAW", "Swedish wall of distortion (a hole in its curve, two humps: LOW and HIGH up; GNASH tears it)", IFAM_FUZZGATE, 6, {{"GAIN", "GAIN", 0.65f, 0, nullptr}, \
	  {"LOW", "LOW", 0.8f, 0, kInsertBipolar}, \
	  {"HIGH", "HIGH", 0.85f, 0, kInsertBipolar}, \
	  {"TIGHT", "TIGHT", 0.35f, 0, nullptr}, \
	  {"GNASH", "GNASH", 0.35f, 0, nullptr}, \
	  {"LEVEL", "LEVEL", 0.53f, 0, nullptr}}, \
	 {0, 1, 2, 4, 3}}, \
	{"UNSTABLE", "UNSTABLE", "Fuzz that starts to sing (STAB down: it squeals when you let go; GATE: for how long; KEY: in tune)", IFAM_FUZZGATE, 6, {{"GATE", "GATE", 0.6f, 0, nullptr}, \
	  {"COMP", "COMP", 0.25f, 0, nullptr}, \
	  {"DRIVE", "DRIVE", 0.6f, 0, nullptr}, \
	  {"STAB", "STAB", 0.4f, 0, nullptr}, \
	  {"LEVEL", "LEVEL", 0.37f, 0, nullptr}, \
	  {"KEY", "KEY", 0.0f, 2, ins28::kLabelsOffOn}}, \
	 {3, 2, 1, 0, 4}}, \
	{"VARICLK", "VARICLK", "Delay played by its clock (CLOCK re-pitches what is inside; HOLD: a loop at seven speeds)", IFAM_DELAYS, 8, {{"TIME", "TIME", 8.0f, ins28::kDivs, ins28::kLabelsDiv}, \
	  {"REPEATS", "REPEATS", 0.45f, 0, nullptr}, \
	  {"CLOCK", "CLOCK", 3.0f, ins28::kClocks, ins28::kLabelsClock}, \
	  {"SWEEP", "SWEEP", 0.0f, 0, nullptr}, \
	  {"RATE", "RATE", 0.35f, 0, nullptr}, \
	  {"SHAPE", "SHAPE", 0.0f, 3, ins28::kLabelsSweep}, \
	  {"HOLD", "HOLD", 0.0f, 2, ins28::kLabelsOffOn}, \
	  {"LEVEL", "LEVEL", 0.5f, 0, nullptr}}, \
	 {0, 1, 2, 3, 7}}, \
	{"HOSE", "HOSE", "Through a garden hose (two tubes of air, a capsule at the end; ECHOES: its ends send back)", IFAM_DELAYS, 7, {{"LENGTH", "LENGTH", 0.67f, 0, nullptr}, \
	  {"SECOND", "SECOND", 0.5f, 0, nullptr}, \
	  {"ECHOES", "ECHOES", 0.25f, 0, nullptr}, \
	  {"ENDS", "ENDS", 0.0f, 3, ins28::kLabelsEnds}, \
	  {"BORE", "BORE", 0.6f, 0, nullptr}, \
	  {"MOUTH", "MOUTH", 0.55f, 0, nullptr}, \
	  {"LEVEL", "LEVEL", 0.6f, 0, nullptr}}, \
	 {0, 1, 2, 4, 6}}, \
	{"HAMMER", "HAMMER", "Compressor from nothing to NUKE (eight curves, dirt of the 2nd or 3rd order as it works)", IFAM_DYN, 7, {{"INPUT", "INPUT", 0.55f, 0, nullptr}, \
	  {"ATTACK", "ATTACK", 0.5f, 0, nullptr}, \
	  {"RELEASE", "RELEASE", 0.25f, 0, nullptr}, \
	  {"RATIO", "RATIO", 4.0f, ins28::kHammerRatios, ins28::kLabelsHammer}, \
	  {"COLOR", "COLOR", 1.0f, 3, ins28::kLabelsHammerColor}, \
	  {"DETECT", "DETECT", 1.0f, 4, ins28::kLabelsHammerDet}, \
	  {"OUTPUT", "OUTPUT", 0.5f, 0, kInsertBipolar}}, \
	 {0, 1, 2, 3, 6}}, \
	{"SUBWOOF", "SUBWOOF", "An octave under what plays (two bands made from the lows; RANGE: a kick's or a bass line's)", IFAM_MIXTOOLS, 6, {{"SUBLO", "SUB LO", 0.6f, 0, nullptr}, \
	  {"SUBHI", "SUB HI", 0.65f, 0, nullptr}, \
	  {"DRIVE", "DRIVE", 0.3f, 0, nullptr}, \
	  {"BOOST", "BOOST", 0.0f, 0, nullptr}, \
	  {"KEEP", "KEEP", 0.8f, 0, nullptr}, \
	  {"RANGE", "RANGE", 0.0f, 2, ins28::kLabelsRange}}, \
	 {0, 1, 2, 3, 4}}, \
	{"DISPERSE", "DISPERSE", "Every frequency at its own time (a kick drops, a hat becomes a laser; MOVE: the level bends it)", IFAM_FILTER, 6, {{"FREQ", "FREQ", 0.35f, 0, nullptr}, \
	  {"AMOUNT", "AMOUNT", 0.55f, 0, nullptr}, \
	  {"PINCH", "PINCH", 0.35f, 0, nullptr}, \
	  {"MOVE", "MOVE", 0.5f, 0, kInsertBipolar}, \
	  {"SPREAD", "SPREAD", 0.0f, 0, nullptr}, \
	  {"FEED", "FEED", 0.0f, 0, nullptr}}, \
	 {0, 1, 2, 3, 5}}, \
	{"SPECDLY", "SPECDLY", "An echo for each band, on the tempo (a chord comes back as a line that climbs, falls, scatters)", IFAM_DELAYS, 6, {{"TIME", "TIME", 10.0f, ins28::kDivs, ins28::kLabelsSpecTime}, \
	  {"SHAPE", "SHAPE", 0.0f, 5, ins28::kLabelsSpecShape}, \
	  {"SPREAD", "SPREAD", 0.85f, 0, nullptr}, \
	  {"REPEATS", "REPEATS", 0.4f, 0, nullptr}, \
	  {"TONE", "TONE", 0.5f, 0, kInsertBipolar}, \
	  {"LEVEL", "LEVEL", 0.6f, 0, nullptr}}, \
	 {0, 1, 2, 3, 5}}, \
	{"FLYBY", "FLYBY", "It goes past, on the tempo (its note falls as it passes, the ground answers; NEAR: how close)", IFAM_MOTION, 7, {{"EVERY", "EVERY", 3.0f, ins28::kFlyEvery, ins28::kLabelsFlyEvery}, \
	  {"SPEED", "SPEED", 0.55f, 0, nullptr}, \
	  {"NEAR", "NEAR", 0.4f, 0, nullptr}, \
	  {"GROUND", "GROUND", 0.5f, 0, nullptr}, \
	  {"AIR", "AIR", 0.3f, 0, nullptr}, \
	  {"SWELL", "SWELL", 0.45f, 0, nullptr}, \
	  {"WAY", "WAY", 2.0f, 3, ins28::kLabelsFlyWay}}, \
	 {0, 1, 2, 3, 5}}, \
	{"TIMEBEND", "TIMEBEND", "The last bar under a hand (half speed, brake, rewind, scratch, rolls, back on the beat)", IFAM_GLITCH, 6, {{"CURVE", "CURVE", 0.0f, ins28::kBends, ins28::kLabelsBend}, \
	  {"LENGTH", "LENGTH", 2.0f, ins28::kBendLens, ins28::kLabelsBendLen}, \
	  {"DEPTH", "DEPTH", 1.0f, 0, nullptr}, \
	  {"EVERY", "EVERY", 1.0f, ins28::kBendEvery, ins28::kLabelsBendEvery}, \
	  {"CHANCE", "CHANCE", 1.0f, 0, nullptr}, \
	  {"SMOOTH", "SMOOTH", 0.15f, 0, nullptr}}, \
	 {0, 1, 2, 3, 4}}, \
	{"FORMANT", "FORMANT", "The size of the body that sounds, its note kept (WHISPER: no note left; MOVE: the level bends it)", IFAM_PITCH, 5, {{"SHIFT", "SHIFT", 0.65f, 0, kInsertBipolar}, \
	  {"WIDTH", "WIDTH", 0.4f, 0, nullptr}, \
	  {"WHISPER", "WHISPER", 0.0f, 0, nullptr}, \
	  {"MOVE", "MOVE", 0.5f, 0, kInsertBipolar}, \
	  {"AMOUNT", "AMOUNT", 1.0f, 0, nullptr}}, \
	 {0, 1, 2, 3, 4}}
