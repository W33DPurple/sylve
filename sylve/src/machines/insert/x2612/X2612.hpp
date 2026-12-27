#pragma once
// (lot 6, effets) Eight inserts more, at the end of the list (core/Insert.hpp; the keys are
// what is saved):
//   FLIPDYN   a gate, nothing, a wall, and the dynamics turned over (FlipDyn.hpp), Dynamics
//   LASTBAR   silent while the machine plays, its last bar when it stops (LastBar.hpp), Delays
//   TENSION   one knob: all of it climbs for ever, or sinks (Tension.hpp), Sound Design
//   REEL      the hand on the reel, back on the beat (Reel.hpp), Rhythm
//   SWEEPSYN  every note starts a synth (SweepSyn.hpp), Filters
//   TRIECHO   a note comes back as an arpeggio of the scale (TriEcho.hpp), Delays
//   DIVE      a pitch that lands on the one (Dive.hpp), Sound Design
//   BITSEQ    a crusher whose clock plays a line (BitSeq.hpp), Lo-Fi
// Each is made on the UI thread when first wanted (sons4::Lazy). Free of <rack.hpp>.
#include "BitSeq.hpp"
#include "Dive.hpp"
#include "FlipDyn.hpp"
#include "LastBar.hpp"
#include "Reel.hpp"
#include "SweepSyn.hpp"
#include "Tension.hpp"
#include "TriEcho.hpp"

#include <cstdio>

namespace ins29 {

enum Place { P_FLIPDYN, P_LASTBAR, P_TENSION, P_REEL, P_SWEEPSYN, P_TRIECHO, P_DIVE, P_BITSEQ, kX29Fx };
constexpr const char* kLabelsOffOn[2] = {"OFF", "ON"};

struct InsertFx {
	sons4::Lazy<FlipDynFx> flipdyn;
	sons4::Lazy<LastBarFx> lastbar;
	sons4::Lazy<TensionFx> tension;
	sons4::Lazy<ReelFx> reel;
	sons4::Lazy<SweepSynFx> sweepsyn;
	sons4::Lazy<TriEchoFx> triecho;
	sons4::Lazy<DiveFx> dive;
	sons4::Lazy<BitSeqFx> bitseq;
	template <class F>
	void each(F f) {
		f(P_FLIPDYN, flipdyn);
		f(P_LASTBAR, lastbar);
		f(P_TENSION, tension);
		f(P_REEL, reel);
		f(P_SWEEPSYN, sweepsyn);
		f(P_TRIECHO, triecho);
		f(P_DIVE, dive);
		f(P_BITSEQ, bitseq);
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
	/// LAST BAR and its HOLD: the bar goes on over a Stop.
	bool holds(int p) const { return p == P_LASTBAR && lastbar.audio && lastbar.audio->held; }
	int latency(int p) const { return p == P_FLIPDYN && flipdyn.audio ? flipdyn.audio->latency() : p == P_REEL ? ReelFx::latency() : p == P_DIVE ? DiveFx::latency() : 0; }
	void process(int p, float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		switch (p) {
			case P_FLIPDYN: flipdyn.audio->process(l, r, q, mono, c); break;
			case P_LASTBAR: lastbar.audio->process(l, r, q, mono, c); break;
			case P_TENSION: tension.audio->process(l, r, q, mono, c); break;
			case P_REEL: reel.audio->process(l, r, q, mono, c); break;
			case P_SWEEPSYN: sweepsyn.audio->process(l, r, q, mono, c); break;
			case P_TRIECHO: triecho.audio->process(l, r, q, mono, c); break;
			case P_DIVE: dive.audio->process(l, r, q, mono, c); break;
			case P_BITSEQ: bitseq.audio->process(l, r, q, mono, c); break;
			default: break;
		}
	}
};
/// Seconds of nothing in and nothing out before it may sleep: what a memory may still say.
inline float idleSeconds(int p) {
	switch (p) {
		case P_LASTBAR: return 20.f;  // a silence of a bar, then a bar that starts on one
		case P_REEL: return 5.6f;
		case P_TRIECHO: return 5.6f;
		case P_TENSION: return 0.5f;
		default: return 0.25f;
	}
}
/// (FLIPDYN lifts what is quiet and LASTBAR speaks in the silences: what they are for.)
inline float allow(int p) { return p == P_FLIPDYN || p == P_LASTBAR ? 0.f : p == P_REEL ? 1.6f : 2.f; }
/// The settings whose value is a size of the world. False: a percent will do.
inline bool valueText(int p, int k, float v, char* out, size_t size) {
	auto time = [&](float t) {
		std::snprintf(out, size, t < 0.001f ? "%.0f us" : t < 0.01f ? "%.1f ms" : t < 1.f ? "%.0f ms" : "%.1f s", static_cast<double>(t < 0.001f ? 1e6f * t : t < 1.f ? 1000.f * t : t));
		return true;
	};
	auto freq = [&](float f) {
		std::snprintf(out, size, f < 1000.f ? "%.0f Hz" : "%.1f kHz", static_cast<double>(f < 1000.f ? f : 0.001f * f));
		return true;
	};
	auto say = [&](const char* form, float x) {
		std::snprintf(out, size, form, static_cast<double>(x));
		return true;
	};
	auto word = [&](const char* w) {
		std::snprintf(out, size, "%s", w);
		return true;
	};
	switch (p) {
		case P_FLIPDYN: {
			if (k == 0) {
				const float s = -FlipDynFx::slope(v);
				return s < -0.02f ? say("GATE %.1f", 1.f - s) : s < 0.02f ? word("NOTHING") : s < 0.9f ? say("%.1f:1", 1.f / (1.f - s)) : s < 1.1f ? word("WALL") : say("FLIP %.1f", s - 1.f);
			}
			return k == 1 ? say("%+.0f dB", 36.f * (clamp01(v) - 0.5f)) : k == 2 ? time(FlipDynFx::attack(v)) : k == 3 ? time(FlipDynFx::release(v)) : k == 4 ? say("+%.0f dB", 30.f * clamp01(v)) : k == 5 ? say("-%.0f dB", 30.f * clamp01(v)) : k == 7 ? say("%+.0f dB", 24.f * clamp01(v) - 12.f) : false;
		}
		case P_TENSION: return k == 0 && std::fabs(v - 0.5f) < 0.006f ? word("NOTHING") : k == 0 ? say(v > 0.5f ? "UP %.0f%%" : "DN %.0f%%", 200.f * std::fabs(clamp01(v) - 0.5f)) : false;
		case P_REEL: return k == 0 ? (ReelFx::speedOf(v) == 0.f ? word("STOP") : say("%+.2fx", ReelFx::speedOf(v))) : false;
		case P_SWEEPSYN: return k == 2 ? (SweepSynFx::attack(v) <= 0.f ? word("NONE") : time(SweepSynFx::attack(v))) : k == 3 || k == 4 ? freq(SweepSynFx::freq(v)) : k == 5 ? time(SweepSynFx::rate(v)) : false;
		case P_BITSEQ: return k == 3 ? freq(261.6256f * std::exp2(static_cast<float>(BitSeqFx::under(v)) / 12.f)) : k == 5 ? say("%.1f BIT", 1.f + 11.f * clamp01(v)) : false;
		default: return false;
	}
}

}  // namespace ins29

/// The eight entries of core::kInsertSpecs.
#define X2612_INSERT_SPECS \
	{"FLIPDYN", "FLIP DYN", "Dynamics turned over (FUNC: a gate, nothing, a wall, then loud comes out under quiet)", IFAM_DYN, 8, {{"FUNC", "FUNC", 0.82f, 0, kInsertBipolar}, \
	  {"CROSS", "CROSS", 0.5f, 0, kInsertBipolar}, \
	  {"ATTACK", "ATTACK", 0.35f, 0, nullptr}, \
	  {"RELEASE", "RELEASE", 0.6f, 0, nullptr}, \
	  {"LIFT", "LIFT", 0.5f, 0, nullptr}, \
	  {"CUT", "CUT", 0.6f, 0, nullptr}, \
	  {"BASS", "BASS CUT", 0.0f, 2, ins29::kLabelsOffOn}, \
	  {"LEVEL", "LEVEL", 0.5f, 0, kInsertBipolar}}, \
	 {0, 1, 2, 3, 4}}, \
	{"LASTBAR", "LAST BAR", "Its last bar goes on when the machine falls silent (gives way at the first note; HOLD: keeps it)", IFAM_DELAYS, 7, {{"LENGTH", "LENGTH", 2.0f, ins29::kBarLens, ins29::kLabelsBarLen}, \
	  {"WAIT", "WAIT", 2.0f, ins29::kBarWaits, ins29::kLabelsBarWait}, \
	  {"KEEP", "KEEP", 0.85f, 0, nullptr}, \
	  {"YIELD", "YIELD", 1.0f, 0, nullptr}, \
	  {"TONE", "TONE", 0.5f, 0, kInsertBipolar}, \
	  {"LEVEL", "LEVEL", 0.8f, 0, nullptr}, \
	  {"HOLD", "HOLD", 0.0f, 2, ins29::kLabelsBarHold}}, \
	 {0, 1, 2, 3, 6}}, \
	{"TENSION", "TENSION", "One knob: to the right all of it climbs for ever, to the left it sinks (in the middle, nothing)", IFAM_DESIGN, 5, {{"TENSION", "TENSION", 0.7f, 0, kInsertBipolar}, \
	  {"RATE", "RATE", 2.0f, ins29::kTensionRates, ins29::kLabelsTensionRate}, \
	  {"THIN", "THIN", 0.5f, 0, nullptr}, \
	  {"ROOM", "ROOM", 0.35f, 0, nullptr}, \
	  {"KEEP", "KEEP", 0.35f, 0, nullptr}}, \
	 {0, 1, 2, 3, 4}}, \
	{"REEL", "REEL", "The hand on the reel (SPEED: backwards, a stop, twice as fast; always back on the beat)", IFAM_GLITCH, 6, {{"SPEED", "SPEED", 0.75f, 0, kInsertBipolar}, \
	  {"SNAP", "SNAP", 1.0f, ins29::kReelSnaps, ins29::kLabelsReelSnap}, \
	  {"WEIGHT", "WEIGHT", 0.35f, 0, nullptr}, \
	  {"WANDER", "WANDER", 0.35f, 0, nullptr}, \
	  {"SMOOTH", "SMOOTH", 0.2f, 0, nullptr}, \
	  {"NOTE", "NOTE", 0.0f, 2, ins29::kLabelsReelNote}}, \
	 {0, 1, 2, 3, 5}}, \
	{"SWEEPSYN", "SWEEPSYN", "Every note starts a synth (a sub, an octave, a square; the filter goes from START to STOP)", IFAM_FILTER, 8, {{"VOICE", "VOICE", 0.0f, ins29::kSynVoices, ins29::kLabelsSynVoice}, \
	  {"BLEND", "BLEND", 0.5f, 0, nullptr}, \
	  {"ATTACK", "ATTACK", 0.0f, 0, nullptr}, \
	  {"START", "START", 0.85f, 0, nullptr}, \
	  {"STOP", "STOP", 0.45f, 0, nullptr}, \
	  {"RATE", "RATE", 0.45f, 0, nullptr}, \
	  {"RESO", "RESO", 0.5f, 0, nullptr}, \
	  {"TRIG", "TRIG", 0.6f, 0, nullptr}}, \
	 {1, 3, 4, 5, 6}}, \
	{"TRIECHO", "TRI ECHO", "A note comes back as an arpeggio of the scale (three echoes, a time and a degree each)", IFAM_DELAYS, 8, {{"TIME", "TIME", 4.0f, ins29::kTriTimes, ins29::kLabelsTriTime}, \
	  {"CHORD", "CHORD", 0.0f, ins29::kTriChords, ins29::kLabelsTriChord}, \
	  {"WALK", "WALK", 0.0f, ins29::kTriWalks, ins29::kLabelsTriWalk}, \
	  {"REPEATS", "REPEATS", 0.35f, 0, nullptr}, \
	  {"SPIRAL", "SPIRAL", 0.0f, 2, ins29::kLabelsOffOn}, \
	  {"SWELL", "SWELL", 0.0f, 0, nullptr}, \
	  {"SPREAD", "SPREAD", 0.6f, 0, nullptr}, \
	  {"LEVEL", "LEVEL", 0.55f, 0, nullptr}}, \
	 {0, 1, 2, 3, 7}}, \
	{"DIVE", "DIVE", "A pitch that goes there in the time asked and lands on the one (PEDAL by hand, EVERY by itself)", IFAM_PITCH, 7, {{"TO", "TO", 36.0f, sons4::kShiftSteps, sons4::kLabelsShift49}, \
	  {"PEDAL", "PEDAL", 0.0f, 0, nullptr}, \
	  {"RIDE", "RIDE", 5.0f, ins29::kDiveRides, ins29::kLabelsDiveRide}, \
	  {"BACK", "BACK", 0.0f, ins29::kDiveRides, ins29::kLabelsDiveRide}, \
	  {"EVERY", "EVERY", 2.0f, ins29::kDiveEvery, ins29::kLabelsDiveEvery}, \
	  {"WAY", "WAY", 0.0f, ins29::kDiveWays, ins29::kLabelsDiveWay}, \
	  {"DRY", "DRY", 0.0f, 0, nullptr}}, \
	 {0, 1, 2, 4, 3}}, \
	{"BITSEQ", "BIT SEQ", "A crusher whose clock plays a line of the scale (LINE: sixteen of them; SING: it rings)", IFAM_LOFI, 8, {{"LINE", "LINE", 0.0f, ins29::kSeqLines, ins29::kLabelsSeqLine}, \
	  {"STEP", "STEP", 1.0f, ins29::kSeqSteps, ins29::kLabelsSeqStep}, \
	  {"LENGTH", "LENGTH", 4.0f, ins29::kSeqLens, ins29::kLabelsSeqLen}, \
	  {"CLOCK", "CLOCK", 0.2f, 0, nullptr}, \
	  {"RANGE", "RANGE", 0.5f, 0, nullptr}, \
	  {"BITS", "BITS", 0.75f, 0, nullptr}, \
	  {"GLIDE", "GLIDE", 0.1f, 0, nullptr}, \
	  {"SING", "SING", 0.7f, 0, nullptr}}, \
	 {0, 1, 3, 4, 7}}
