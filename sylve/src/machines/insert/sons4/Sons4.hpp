#pragma once
// (2026-11-18, lot SONS4, agent effets) The ten inserts of the lot, appended
// after the Downtempo in five families (core/Insert.hpp):
//   Motion       TREMOLO    tremolo, auto-pan, harmonic, on the tempo (Tremolo.hpp)
//                FLANGER    tape, thru-zero, BBD, on the tempo (Flanger.hpp)
//   Pitch        PITCH      shift, octaver, harmony in Core's key, tune (Pitch.hpp)
//   Mix Tools    TRANSIENT  attack and sustain (Transient.hpp)
//                MULTIBAND  three bands, down and up (Multiband.hpp; also ECORCE's MULTI)
//                WIDTH      M/S width, Haas, mono under, decorrelation (Width.hpp)
//   Tape & Amp   TAPE       tape saturation, bump, wow, flutter, hiss (Tape.hpp)
//                AMP        preamp, tone stack, power stage, cabinets (Amp.hpp)
//   Sync Delays  SYNC DLY   the ECHO of Core's send B as an insert (SyncDelay.hpp)
//                GRAINDLY   a delay read by grains, pitched, reversed (GrainDelay.hpp)
// Each is made on the UI thread the first time it is wanted (as the Space
// Echo, the house's Big, BOUNCE, REVERSE and the SONS3 family are) and kept
// until the insert goes; until then the insert stays dry (a frame). One object
// here holds the ten, so that core::Insert names them in a few lines only.
// Their table of settings is the macro SONS4_INSERT_SPECS at the end, spliced
// into core::kInsertSpecs (keys saved by text: the place in the list can move
// at the merge). Free of <rack.hpp>.
#include "Amp.hpp"
#include "Flanger.hpp"
#include "GrainDelay.hpp"
#include "Multiband.hpp"
#include "Pitch.hpp"
#include "SyncDelay.hpp"
#include "Tape.hpp"
#include "Transient.hpp"
#include "Tremolo.hpp"
#include "Vintage.hpp"  // CRUSH's MODEL (not a place of its own)
#include "Width.hpp"

namespace sons4 {

enum InsertPlace { S4_TREMOLO, S4_FLANGER, S4_PITCH, S4_TRANSIENT, S4_MULTIBAND, S4_WIDTH, S4_TAPE, S4_AMP, S4_SYNCDLY, S4_GRAINDLY, kS4Fx };

struct InsertFx {
	Lazy<Tremolo> tremolo;
	Lazy<Flanger> flanger;
	Lazy<Pitch> pitch;
	Lazy<Transient> transient;
	Lazy<Multiband> multiband;
	Lazy<Width> width;
	Lazy<Tape> tape;
	Lazy<Amp> amp;
	Lazy<SyncDelay> syncdly;
	Lazy<GrainDelay> graindly;
	Vintage vintage;  // CRUSH's MODEL: small, made with the insert

	template <class F>
	void each(F f) {
		f(S4_TREMOLO, tremolo);
		f(S4_FLANGER, flanger);
		f(S4_PITCH, pitch);
		f(S4_TRANSIENT, transient);
		f(S4_MULTIBAND, multiband);
		f(S4_WIDTH, width);
		f(S4_TAPE, tape);
		f(S4_AMP, amp);
		f(S4_SYNCDLY, syncdly);
		f(S4_GRAINDLY, graindly);
	}
	/// UI thread, each frame: `chosen` / `asked` the places wanted (-1 none).
	void serviceUi(int chosen, int asked, float sr) {
		each([&](int p, auto& z) { z.service(chosen == p || asked == p, sr); });
	}
	bool ready(int p) {
		bool ok = true;
		each([&](int q, auto& z) {
			if (q == p)
				ok = z.take();
		});
		return ok;
	}
	/// The audio thread's rate change (as the house's Big: the lines are re-made).
	void setSampleRate(float sr) {
		vintage.setSampleRate(sr);
		each([&](int, auto& z) {
			if (z.audio)
				z.audio->setSampleRate(sr);
		});
	}
	/// Silence: every tail of place `p` forgotten (-1: of the ten).
	void reset(int p) {
		each([&](int q, auto& z) {
			if ((q == p || p < 0) && z.audio)
				z.audio->reset();
		});
	}
	/// Samples the dry side of MIX waits (TAPE's line; the others: 0).
	static int latency(int p, float sr) { return p == S4_TAPE ? Tape::latency(sr) : 0; }
	/// Place `p` on (l, r) in place; `q` its settings; `c` Core's clock and key.
	void process(int p, float& l, float& r, const float* q, bool mono, const Ctx& c) {
		switch (p) {
			case S4_TREMOLO:
				if (tremolo.audio)
					tremolo.audio->process(l, r, q, mono, c);
				break;
			case S4_FLANGER:
				if (flanger.audio)
					flanger.audio->process(l, r, q, mono, c);
				break;
			case S4_PITCH:
				if (pitch.audio)
					pitch.audio->process(l, r, q, mono, c);
				break;
			case S4_TRANSIENT:
				if (transient.audio)
					transient.audio->process(l, r, q, mono);
				break;
			case S4_MULTIBAND:
				if (multiband.audio)
					multiband.audio->process(l, r, q, mono);
				break;
			case S4_WIDTH:
				if (width.audio)
					width.audio->process(l, r, q, mono);
				break;
			case S4_TAPE:
				if (tape.audio)
					tape.audio->process(l, r, q, mono);
				break;
			case S4_AMP:
				if (amp.audio)
					amp.audio->process(l, r, q, mono);
				break;
			case S4_SYNCDLY:
				if (syncdly.audio)
					syncdly.audio->process(l, r, q, mono, c);
				break;
			case S4_GRAINDLY:
				if (graindly.audio)
					graindly.audio->process(l, r, q, mono, c);
				break;
			default: break;
		}
	}
};

constexpr const char* kLabelsOffOn[2] = {"OFF", "ON"};

/// For the merge with CORRECTIFS (fix-core: core::insertIdleSeconds() and
/// core::insertAllow()): seconds of nothing in and out after which place `p`
/// may sleep (the delays: longer than their longest gap between repeats), and
/// how far over what comes in its wet side may go (linear; 0 = never held:
/// MULTIBAND lifts what is quiet by design, HARMONY and OCTAVER add voices to
/// the sound). Their default would be 0.05 s and +6 dB.
inline float idleSeconds(int p) {
	switch (p) {
		case S4_SYNCDLY: return 4.6f;   // a repeat of 1 BAR at 60 BPM
		case S4_GRAINDLY: return 3.2f;  // the grains read up to 3 s back
		case S4_PITCH: return 0.2f;     // its ring (120 ms)
		case S4_FLANGER: return 0.1f;
		default: return 0.05f;
	}
}
inline float allow(int p) {
	switch (p) {
		case S4_MULTIBAND: return 0.f;     // (FIX2) held inside, before its knee (Multiband::guarded)
		case S4_TRANSIENT: return 2.f;     // (FIX2) +6 dB as the others: OUTPUT +12 dB clipped two thirds of the time
		case S4_PITCH: return 2.818f;      // HARMONY: the sound and two voices (+9 dB)
		default: return 2.f;
	}
}

}  // namespace sons4

/// The ten entries of core::kInsertSpecs (expanded there, after the
/// Downtempo; core::IFAM_* and core::kInsertBipolar are in scope).
#define SONS4_INSERT_SPECS                                                                                          \
	{"TREMOLO", "TREMOLO", "Tremolo / Auto-Pan (on the tempo)", IFAM_MOTION, 8,                                      \
	 {{"RATE", "RATE", 5.f, sons4::kTremRates, sons4::kLabelsTremRate},                                              \
	  {"SPEED", "SPEED", 0.6f, 0, nullptr},                                                                          \
	  {"DEPTH", "DEPTH", 0.6f, 0, nullptr},                                                                          \
	  {"SHAPE", "SHAPE", 0.f, sons4::kTremShapes, sons4::kLabelsTremShape},                                          \
	  {"MODE", "MODE", 0.f, sons4::kTremModes, sons4::kLabelsTremMode},                                              \
	  {"STEREO", "STEREO", 0.f, 0, nullptr},                                                                         \
	  {"PHASE", "PHASE", 0.f, 0, nullptr},                                                                           \
	  {"SMOOTH", "SMOOTH", 0.3f, 0, nullptr}},                                                                       \
	 {0, 2, 3, 4, 1}},                                                                                               \
	{"FLANGER", "FLANGER", "Flanger (tape, thru-zero, BBD)", IFAM_MOTION, 8,                                         \
	 {{"MANUAL", "MANUAL", 0.45f, 0, nullptr},                                                                       \
	  {"DEPTH", "DEPTH", 0.6f, 0, nullptr},                                                                          \
	  {"FEEDBACK", "FEEDBACK", 0.75f, 0, kInsertBipolar},                                                            \
	  {"RATE", "RATE", 4.f, sons4::kFlangerRates, sons4::kLabelsFlangerRate},                                        \
	  {"SPEED", "SPEED", 0.35f, 0, nullptr},                                                                         \
	  {"MODE", "MODE", 0.f, sons4::kFlangerModes, sons4::kLabelsFlangerMode},                                        \
	  {"STEREO", "STEREO", 0.25f, 0, nullptr},                                                                       \
	  {"TONE", "TONE", 0.8f, 0, nullptr}},                                                                           \
	 {0, 1, 2, 3, 5}},                                                                                               \
	{"PITCH", "PITCH", "Pitch (shift, octaver, harmony, tune)", IFAM_PITCH, 8,                                       \
	 {{"MODE", "MODE", 0.f, sons4::kPitchModes, sons4::kLabelsPitchMode},                                            \
	  {"SHIFT", "SHIFT", 36.f, sons4::kShiftSteps, sons4::kLabelsShift49},                                           \
	  {"FINE", "FINE", 0.5f, 0, kInsertBipolar},                                                                     \
	  {"INTERVAL", "INTERVAL", 0.f, sons4::kHarmonies, sons4::kLabelsHarmony},                                       \
	  {"FORMANT", "FORMANT", 0.5f, 0, kInsertBipolar},                                                               \
	  {"SPEED", "SPEED", 0.2f, 0, nullptr},                                                                          \
	  {"BLEND", "BLEND", 0.7f, 0, nullptr},                                                                          \
	  {"ALGO", "ALGO", 0.f, sons4::kPitchAlgos, sons4::kLabelsPitchAlgo}},                                           \
	 {0, 1, 3, 4, 5}},                                                                                               \
	{"TRANSIENT", "TRANSNT", "Transient Shaper (attack, sustain)", IFAM_MIXTOOLS, 5,                                \
	 {{"ATTACK", "ATTACK", 0.7f, 0, kInsertBipolar},                                                                 \
	  {"SUSTAIN", "SUSTAIN", 0.4f, 0, kInsertBipolar},                                                               \
	  {"SPEED", "SPEED", 0.5f, 0, nullptr},                                                                          \
	  {"OUTPUT", "OUTPUT", 0.5f, 0, kInsertBipolar},                                                                 \
	  {"CLIP", "CLIP", 0.f, 2, sons4::kLabelsOffOn}},                                                                \
	 {0, 1, 2, 3, 4}},                                                                                               \
	{"MULTIBAND", "MULTIBND", "Multiband Compressor (down and up, OTT)", IFAM_MIXTOOLS, 8,                          \
	 {{"DEPTH", "DEPTH", 0.5f, 0, nullptr},                                                                          \
	  {"TIME", "TIME", 0.5f, 0, nullptr},                                                                            \
	  {"STYLE", "STYLE", 0.5f, 0, kInsertBipolar},                                                                   \
	  {"LOX", "LO X", 0.5f, 0, nullptr},                                                                             \
	  {"HIX", "HI X", 0.5f, 0, nullptr},                                                                             \
	  {"LOW", "LOW", 0.5f, 0, kInsertBipolar},                                                                       \
	  {"MID", "MID", 0.5f, 0, kInsertBipolar},                                                                       \
	  {"HIGH", "HIGH", 0.5f, 0, kInsertBipolar}},                                                                    \
	 {0, 1, 5, 6, 7}},                                                                                               \
	{"WIDTH", "WIDTH", "Stereo Width (M/S, Haas, mono bass)", IFAM_MIXTOOLS, 5,                                      \
	 {{"WIDTH", "WIDTH", 0.75f, 0, nullptr},                                                                         \
	  {"HAAS", "HAAS", 0.f, 0, nullptr},                                                                             \
	  {"SIDE", "SIDE", 0.f, 2, sons4::kLabelsSideLR},                                                                \
	  {"MONO", "MONO <", 3.f, sons4::kWidthMonos, sons4::kLabelsWidthMono},                                          \
	  {"DECOR", "DECOR", 0.2f, 0, nullptr}},                                                                         \
	 {0, 1, 3, 4, 2}},                                                                                               \
	{"TAPE", "TAPE", "Tape (saturation, bump, wow, hiss)", IFAM_TAPEAMP, 8,                                          \
	 {{"DRIVE", "DRIVE", 0.35f, 0, nullptr},                                                                         \
	  {"TONE", "TONE", 0.7f, 0, nullptr},                                                                            \
	  {"BUMP", "BUMP", 0.4f, 0, nullptr},                                                                            \
	  {"WOW", "WOW", 0.15f, 0, nullptr},                                                                             \
	  {"FLUTTER", "FLUTTER", 0.2f, 0, nullptr},                                                                      \
	  {"HISS", "HISS", 0.f, 0, nullptr},                                                                             \
	  {"SPEED", "SPEED", 1.f, sons4::kTapeSpeeds, sons4::kLabelsTapeSpeed},                                          \
	  {"BIAS", "BIAS", 0.3f, 0, nullptr}},                                                                           \
	 {0, 1, 2, 3, 5}},                                                                                               \
	{"AMP", "AMP", "Amp & Cab (clean, crunch, lead, bass)", IFAM_TAPEAMP, 8,                                        \
	 {{"MODEL", "MODEL", 1.f, sons4::kAmpModels, sons4::kLabelsAmpModel},                                            \
	  {"GAIN", "GAIN", 0.5f, 0, nullptr},                                                                            \
	  {"BASS", "BASS", 0.5f, 0, kInsertBipolar},                                                                     \
	  {"MID", "MID", 0.5f, 0, kInsertBipolar},                                                                       \
	  {"TREBLE", "TREBLE", 0.55f, 0, kInsertBipolar},                                                                \
	  {"PRESENCE", "PRESENCE", 0.5f, 0, kInsertBipolar},                                                             \
	  {"CAB", "CAB", 2.f, sons4::kAmpCabs, sons4::kLabelsAmpCab},                                                    \
	  {"LEVEL", "LEVEL", 0.5f, 0, nullptr}},                                                                         \
	 {0, 1, 3, 4, 6}},                                                                                               \
	{"SYNCDLY", "SYNC DLY", "Sync Delay (Core's echo on the tempo)", IFAM_DELAYS, 8,                                 \
	 {{"TIME", "TIME", 6.f, sfx::kEchoTimes, sfx::kEchoTimeNames},                                                   \
	  {"FEEDBACK", "FEEDBACK", 0.45f, 0, nullptr},                                                                   \
	  {"LOWCUT", "LOW CUT", 0.25f, 0, nullptr},                                                                      \
	  {"HIGHCUT", "HIGH CUT", 0.6f, 0, nullptr},                                                                     \
	  {"WOW", "WOW", 0.2f, 0, nullptr},                                                                              \
	  {"PINGPONG", "PINGPONG", 0.f, 0, nullptr},                                                                     \
	  {"MODE", "MODE", 0.f, sfx::kEchoModes, sfx::kEchoModeNames},                                                   \
	  {"ECHO", "ECHO", 0.5f, 0, nullptr}},                                                                           \
	 {0, 1, 7, 5, 3}},                                                                                               \
	{"GRAINDLY", "GRAINDLY", "Grain Delay (pitched, reversed, on the tempo)", IFAM_DELAYS, 8,                        \
	 {{"TIME", "TIME", 4.f, sons4::kGdTimes, sons4::kLabelsGdTime},                                                  \
	  {"SIZE", "SIZE", 0.45f, 0, nullptr},                                                                           \
	  {"DENSITY", "DENSITY", 0.4f, 0, nullptr},                                                                      \
	  {"PITCH", "PITCH", 3.f, sons4::kGdPitches, sons4::kLabelsGdPitch},                                             \
	  {"SPRAY", "SPRAY", 0.3f, 0, nullptr},                                                                          \
	  {"REVERSE", "REVERSE", 0.2f, 0, nullptr},                                                                      \
	  {"FEEDBACK", "FEEDBACK", 0.4f, 0, nullptr},                                                                    \
	  {"LEVEL", "LEVEL", 0.7f, 0, nullptr}},                                                                         \
	 {0, 3, 6, 1, 5}}
