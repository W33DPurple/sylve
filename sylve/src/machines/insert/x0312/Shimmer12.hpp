#pragma once
// (2026-12-03, lot 0312 effets) SHIMMER as an insert: Core's Send A has it
// (core/SharedFx.hpp, RV_SHIMMER), a single track or layer had not. The same
// parts: the Lexicon 224 of the house (orage/lexicon224, as PLATE and 224) and
// ORAGE's pitch shifter (orage::Shifter), this time in the reverb's loop as the
// Eno / Lanois shimmer is made: the tail goes up an INTERVAL each time round
// (an octave, a fifth, two octaves, an octave down), SHIMMER how much comes
// back. SPACE the 224's hall, plate or chamber.
// The loop is held under its runaway (core/FbGuard.hpp, shimmerAmount: 0.51
// of loop gain at the top): the longest tail dies away by itself. DECAY stops
// at 12 s for the same reason.
// The insert gives the dry sound plus AMOUNT of the reverb (as PLATE and 224).
#include "../v2/Reverbs.hpp"  // the 224 (insv2::Lex's engine), core::sfx, FbGuard
#include "../../orage/Fx.hpp"  // orage::Shifter

namespace ins12 {

constexpr const char* kLabelsShimmerInterval[4] = {"OCT UP", "FIFTH", "2 OCT", "OCT DN"};
constexpr float kShimmerRatio12[4] = {2.f, 1.5f, 4.f, 0.5f};
constexpr const char* kLabelsShimmerSpace[3] = {"HALL", "PLATE", "CHAMBER"};

struct Shimmer {
	lex224::Engine e;
	lex224::Params p;
	orage::Shifter shifter;
	housefx::OnePole fbHp, fbLp;
	float sr = 48000.f, fbY = 0.f, dip = 1.f;
	int program = -1;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		e.setSampleRate(sr);
		shifter.alloc(sr);
		fbHp.set(180.f, sr);
		fbLp.set(9000.f, sr);
		reset();
	}
	void reset() {
		e.reset();
		shifter.reset();
		fbHp.reset();
		fbLp.reset();
		fbY = 0.f;
		dip = 1.f;
		program = -1;
	}
	int latency() const { return 0; }
	/// q: DECAY, SHIMMER, INTERVAL, TONE, AMOUNT, PRE-DLY, MOD, SPACE.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		static const int kProg[3] = {lex224::LARGE_HALL_B, lex224::VOCAL_PLATE, lex224::CHAMBER};
		int asked = kProg[pos(q[7], 3)];
		if (program < 0)
			program = asked;
		if (asked != program) {  // a new program empties the 224's lines: a dip of 20 ms
			dip -= 1.f / (0.02f * sr);
			if (dip <= 0.f) {
				dip = 0.f;
				program = asked;
			}
		}
		else if (dip < 1.f)
			dip = std::min(1.f, dip + 1.f / (0.02f * sr));
		p.net.program = program;
		p.net.midTime = expMap(q[0], 1.2f, 12.f);
		p.net.bassTime = p.net.midTime * 0.8f;
		p.net.trebleHz = expMap(q[3], 1800.f, 11000.f);
		p.net.predelayMs = static_cast<int>(std::lround(120.f * clampf(q[5], 0.f, 1.f)));
		p.net.diffusion = 63;
		float m = clampf(q[6], 0.f, 1.f);
		p.net.modeEnhancement = m > 0.005f;
		p.net.pitchShift = 1 + static_cast<int>(std::lround(15.f * m));
		p.net.enhanceRate = 2;
		p.net.keepTail = true;  // (an2212 moteurs) MOD down to 0 emptied the reverb in one sample
		float inL = l, inR = mono ? l : r;
		float mid = 0.5f * (inL + inR);
		float s = clampf(q[1], 0.f, 1.f);
		float fb = 0.6f * core::fbguard::shimmerAmount(s);
		float ratio = kShimmerRatio12[pos(q[2], 4)];
		// the shifter takes a little of the sound and what the tail gives back
		float shifted = shifter.process(0.6f * s * mid + fb * fbY, ratio);
		lex224::Inputs in;
		in.left = inL + shifted;
		in.right = inR + shifted;
		lex224::Outputs o;
		e.process(p, in, o);
		float yl = 0.5f * (o.out[0] + o.out[1]), yr = 0.5f * (o.out[2] + o.out[3]);
		fbY = clampf(fbLp.lp(fbHp.hp(0.5f * (yl + yr))), -8.f, 8.f);
		float a = 1.2f * clampf(q[4], 0.f, 1.f) * dip;
		l = inL + a * yl;
		r = inR + a * yr;
	}
};

}  // namespace ins12
