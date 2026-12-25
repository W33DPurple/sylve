#pragma once
// (lot 2512b, effets) Six inserts more, at the end of the list (core/Insert.hpp;
// the keys are what is saved):
//   NONLIN    a burst of reverb with an end (NonLin.hpp), Reverbs; a bus too
//   ROOM 250  fourteen loops side by side (Room250.hpp), Reverbs; a bus too
//   GRISTLE   a FET chopped from a swell to a buzz (Gristle.hpp), Motion
//   RES EQ    an equalizer that rings (ResEq.hpp), Mix Tools
//   CODEC     too few bits, a bad link (Codec.hpp), Lo-Fi
//   PLL       an oscillator that chases what plays (Pll.hpp), Fuzz & Gate
// Each is made on the UI thread when first wanted (sons4::Lazy). Free of <rack.hpp>.
#include "Codec.hpp"
#include "Gristle.hpp"
#include "Pll.hpp"
#include "ResEq.hpp"
#include "Room250.hpp"

#include <cstdio>

namespace ins27 {

enum Place { P_NONLIN, P_ROOM250, P_GRISTLE, P_RESEQ, P_CODEC, P_PLL, kX27Fx };

struct NonLinFx {
	NonLin e;
	NonLinSet s;
	float amount = -1.f;
	void setSampleRate(float rate) { e.setSampleRate(rate); }
	void reset() {
		e.reset();
		amount = -1.f;
	}
	/// q: TIME, SHAPE, DENSITY, TONE, AMOUNT, PRE-DLY, IMAGE, LOW CUT.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		s.time = q[0];
		s.shape = q[1];
		s.density = q[2];
		s.tone = q[3];
		s.pre = q[5];
		s.image = q[6];
		s.low = q[7];
		float a = 0.f, b = 0.f;
		e.process(s, l, r, a, b);
		const float g = 1.4f * clamp01(q[4]);
		amount = amount < 0.f ? g : amount + (g - amount) * (100.f / e.sr);
		l += amount * a;
		r += amount * b;
	}
};
struct Room250Fx {
	Room250 e;
	Room250Set s;
	float amount = -1.f;
	void setSampleRate(float rate) { e.setSampleRate(rate); }
	void reset() {
		e.reset();
		amount = -1.f;
	}
	/// q: DECAY, LOW, HIGH, MOTION, AMOUNT, PRE-DLY, DIFFUSE, TONE.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		s.decay = q[0];
		s.low = q[1];
		s.high = q[2];
		s.motion = q[3];
		s.pre = q[5];
		s.diffuse = q[6];
		s.tone = q[7];
		float a = 0.f, b = 0.f;
		e.process(s, l, r, a, b);
		const float g = 1.4f * clamp01(q[4]);
		amount = amount < 0.f ? g : amount + (g - amount) * (100.f / e.sr);
		l += amount * a;
		r += amount * b;
	}
};

struct InsertFx {
	sons4::Lazy<NonLinFx> nonlin;
	sons4::Lazy<Room250Fx> room;
	sons4::Lazy<GristleFx> gristle;
	sons4::Lazy<ResEqFx> reseq;
	sons4::Lazy<CodecFx> codec;
	sons4::Lazy<PllFx> pll;
	template <class F>
	void each(F f) {
		f(P_NONLIN, nonlin);
		f(P_ROOM250, room);
		f(P_GRISTLE, gristle);
		f(P_RESEQ, reseq);
		f(P_CODEC, codec);
		f(P_PLL, pll);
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
	int latency(int p) const { return p == P_CODEC && codec.audio ? codec.audio->latency() : 0; }
	void process(int p, float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		switch (p) {
			case P_NONLIN: nonlin.audio->process(l, r, q, mono, c); break;
			case P_ROOM250: room.audio->process(l, r, q, mono, c); break;
			case P_GRISTLE: gristle.audio->process(l, r, q, mono, c); break;
			case P_RESEQ: reseq.audio->process(l, r, q, mono, c); break;
			case P_CODEC: codec.audio->process(l, r, q, mono, c); break;
			case P_PLL: pll.audio->process(l, r, q, mono, c); break;
			default: break;
		}
	}
};
/// Seconds of nothing in and nothing out before it may sleep: what a memory may still say.
inline float idleSeconds(int p) {
	switch (p) {
		case P_NONLIN: return 1.5f;
		case P_ROOM250: return 0.7f;  // the pre-delay and a loop
		case P_CODEC: return 0.5f;
		default: return 0.2f;
	}
}
inline float allow(int) { return 2.f; }
/// The settings whose value is a size of the world. False: a percent will do.
inline bool valueText(int p, int k, float v, char* out, size_t size) {
	auto time = [&](float t) {
		std::snprintf(out, size, t < 1.f ? "%.0f ms" : "%.1f s", static_cast<double>(t < 1.f ? 1000.f * t : t));
		return true;
	};
	auto freq = [&](float f) {
		std::snprintf(out, size, f < 10.f ? "%.1f Hz" : (f < 1000.f ? "%.0f Hz" : "%.1f kHz"), static_cast<double>(f < 1000.f ? f : 0.001f * f));
		return true;
	};
	switch (p) {
		case P_NONLIN: return k == 0 ? time(NonLin::seconds(v)) : (k == 5 ? time(NonLin::kPre * clamp01(v)) : false);
		case P_ROOM250: return k == 0 ? time(Room250::seconds(v)) : (k == 5 ? time(Room250::kPre * clamp01(v)) : false);
		case P_GRISTLE: return k == 0 ? freq(GristleFx::hz(v)) : false;
		case P_RESEQ:
			if (k > 6)
				return false;
			std::snprintf(out, size, "%+.0f dB", static_cast<double>(ResEqFx::db(sons4::bip(v))));
			return true;
		case P_CODEC: return k == 3 ? freq(CodecFx::topHz(v)) : false;
		default: return false;
	}
}

}  // namespace ins27

/// The six entries of core::kInsertSpecs.
#define X2512B_INSERT_SPECS                                                                                                   \
	{"NONLIN", "NONLIN", "Burst reverb (every sound its own, then nothing; SHAPE left: it swells and stops; IMAGE: side to side)", IFAM_REVERB, 8, \
	 {{"TIME", "TIME", 0.6f, 0, nullptr},                                                                                     \
	  {"SHAPE", "SHAPE", 0.55f, 0, kInsertBipolar},                                                                           \
	  {"DENSITY", "DENSITY", 0.8f, 0, nullptr},                                                                               \
	  {"TONE", "TONE", 0.7f, 0, nullptr},                                                                                     \
	  {"AMOUNT", "AMOUNT", 0.5f, 0, nullptr},                                                                                 \
	  {"PREDLY", "PRE-DLY", 0.f, 0, nullptr},                                                                                 \
	  {"IMAGE", "IMAGE", 0.f, 0, nullptr},                                                                                    \
	  {"LOWCUT", "LOW CUT", 0.3f, 0, nullptr}},                                                                               \
	 {0, 1, 2, 3, 4}},                                                                                                        \
	{"ROOM250", "ROOM 250", "The first digital reverb's way (loops side by side: open, grainy, it turns as a chorus)", IFAM_REVERB, 8, \
	 {{"DECAY", "DECAY", 0.5f, 0, nullptr},                                                                                   \
	  {"LOW", "LOW DCY", 0.5f, 0, kInsertBipolar},                                                                            \
	  {"HIGH", "HI DCY", 0.45f, 0, nullptr},                                                                                  \
	  {"MOTION", "MOTION", 0.5f, 0, nullptr},                                                                                 \
	  {"AMOUNT", "AMOUNT", 0.45f, 0, nullptr},                                                                                \
	  {"PREDLY", "PRE-DLY", 0.06f, 0, nullptr},                                                                               \
	  {"DIFFUSE", "DIFFUSE", 0.45f, 0, nullptr},                                                                              \
	  {"TONE", "TONE", 0.6f, 0, nullptr}},                                                                                    \
	 {0, 2, 3, 1, 4}},                                                                                                        \
	{"GRISTLE", "GRISTLE", "FET chopper (volume or band-pass, from a swell to a buzz; BIAS: what is left of the sound)", IFAM_MOTION, 8, \
	 {{"SPEED", "SPEED", 0.7f, 0, nullptr},                                                                                   \
	  {"DEPTH", "DEPTH", 0.9f, 0, nullptr},                                                                                   \
	  {"BIAS", "BIAS", 0.5f, 0, nullptr},                                                                                     \
	  {"WAVE", "WAVE", 1.f, ins27::kGristleWaves, ins27::kLabelsGristleWave},                                                 \
	  {"MODE", "MODE", 2.f, 3, ins27::kLabelsGristleMode},                                                                    \
	  {"GRIT", "GRIT", 0.5f, 0, nullptr},                                                                                     \
	  {"SYNC", "SYNC", 0.f, ins27::kGristleSyncs, ins27::kLabelsGristleSync},                                                 \
	  {"SPREAD", "SPREAD", 0.f, 0, nullptr}},                                                                                 \
	 {0, 1, 2, 3, 4}},                                                                                                        \
	{"RESEQ", "RES EQ", "Resonant equalizer (bands a major seventh apart; past three quarters they ring; FEED: again)", IFAM_MIXTOOLS, 8, \
	 {{"LOW", "LOW", 0.5f, 0, kInsertBipolar},                                                                                \
	  {"B115", "115 HZ", 0.55f, 0, kInsertBipolar},                                                                           \
	  {"B218", "218 HZ", 0.8f, 0, kInsertBipolar},                                                                            \
	  {"B411", "411 HZ", 0.3f, 0, kInsertBipolar},                                                                            \
	  {"B777", "777 HZ", 0.85f, 0, kInsertBipolar},                                                                           \
	  {"B1500", "1.5 KHZ", 0.3f, 0, kInsertBipolar},                                                                          \
	  {"HIGH", "HIGH", 0.65f, 0, kInsertBipolar},                                                                             \
	  {"FEED", "FEED", 0.7f, 0, kInsertBipolar}},                                                                             \
	 {2, 3, 4, 5, 7}},                                                                                                        \
	{"CODEC", "CODEC", "Too few bits, a bad link (partials that bubble; INVERSE: what was thrown away; DROPS: packets lost)", IFAM_LOFI, 7, \
	 {{"LOSS", "LOSS", 0.6f, 0, nullptr},                                                                                     \
	  {"SPEED", "SPEED", 0.6f, 0, nullptr},                                                                                   \
	  {"MODE", "MODE", 0.f, 3, ins27::kLabelsCodecMode},                                                                      \
	  {"BAND", "BAND", 0.7f, 0, nullptr},                                                                                     \
	  {"DROPS", "DROPS", 0.f, 0, nullptr},                                                                                    \
	  {"FILL", "FILL", 1.f, 2, ins27::kLabelsCodecFill},                                                                      \
	  {"SPACE", "SPACE", 0.f, 0, nullptr}},                                                                                   \
	 {0, 1, 2, 4, 6}},                                                                                                        \
	{"PLL", "PLL", "An oscillator that chases the note (UP times, DOWN divides; GLIDE late, CHIRP over it and back)", IFAM_FUZZGATE, 7, \
	 {{"UP", "UP", 2.f, ins27::kPllUps, ins27::kLabelsPllUp},                                                                 \
	  {"DOWN", "DOWN", 1.f, ins27::kPllDowns, ins27::kLabelsPllDown},                                                         \
	  {"GLIDE", "GLIDE", 0.25f, 0, nullptr},                                                                                  \
	  {"CHIRP", "CHIRP", 0.35f, 0, nullptr},                                                                                  \
	  {"FUZZ", "FUZZ", 0.35f, 0, nullptr},                                                                                    \
	  {"DOWNLVL", "DOWN LVL", 0.6f, 0, nullptr},                                                                              \
	  {"TONE", "TONE", 0.6f, 0, nullptr}},                                                                                    \
	 {0, 1, 2, 3, 4}}
