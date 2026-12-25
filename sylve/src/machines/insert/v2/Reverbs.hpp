#pragma once
// (2026-11-23, lot v2 moteurs) The reverbs as inserts (the family "Reverbs"):
// what Core's sends had alone, now on a single element (a snare, a layer):
//   PLATE     the three plates of the Lexicon 224 (orage/lexicon224, the
//             engine of Send A and of ORAGE), as Send A's PLATE
//   224       its eight programs (halls, chamber, room, plates)
//   GATED     a dense 224 opened by what comes in, held, then shut (the 80s
//             snare; NONLIN cuts the tail flat), as Send A's GATED
//   RAINMAKER the Intellijel Rainmaker of Send B (core::sfx::RainBox: its
//             16-tap rhythm delay and 64-tap comb, its nine TYPES, PSY 3/16 ...)
//   GRAMPIAN  the Grampian 636: its germanium preamp (the dry goes through it
//             too, as on the box: the drive of the early psychedelic records)
//             and its spring tank (two springs of the Easel)
// Each gives the dry sound plus AMOUNT of its reverb (the insert's MIX is the
// blend on top: 100 % = dry + reverb, as a send would). Volts in and out.
// Nothing allocated in process(): the 224's lines are its own, made with it;
// the Rainmaker's 17 MB with it on the UI thread (the insert's lazy maker).
#include "Common.hpp"
#include "../../orage/lexicon224/Reverb224.hpp"
#include "Grampian.hpp"  // (lot2012 reverbes) GRAMPIAN: its own header, Core's buses play it too
#include "../../../core/SharedFx.hpp"  // core::sfx::RainBox, the 224's program names

namespace insv2 {

constexpr const char* kLabelsPlate3[] = {"VOCAL", "PERC", "CONST"};
constexpr const char* const* kLabelsProgram224 = core::sfx::kReverbProgramShort;
constexpr const char* kLabelsGated4[] = {"ROOM", "PLATE", "HALL", "NONLIN"};

/// The 224 as an insert: PLATE (`plates` true: its three plates) or 224 (its
/// eight programs). A change of program dips the reverb over 20 ms (the 224
/// empties its lines on a new program).
struct Lex {
	lex224::Engine e;
	lex224::Params p;
	bool plates = true;
	int program = -1, asked = -1;
	float dip = 1.f, sr = 48000.f;
	explicit Lex(bool pl = true) : plates(pl) {}
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		e.setSampleRate(sr);
		reset();
	}
	void reset() {
		e.reset();
		program = -1;
		dip = 1.f;
	}
	int latency() const { return 0; }
	/// q: PLATE / PROGRAM, DECAY, TONE, PRE-DLY, AMOUNT, BASS, DIFFUSE, MOD.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		static const int kPlateProgram[3] = {lex224::VOCAL_PLATE, lex224::PERCUSSION_PLATE, lex224::CONSTANT_PLATE};
		asked = plates ? kPlateProgram[pos(q[0], 3)] : pos(q[0], lex224::PROGRAMS);
		if (program < 0)
			program = asked;
		if (asked != program) {
			dip -= 1.f / (0.02f * sr);
			if (dip <= 0.f) {
				dip = 0.f;
				program = asked;
			}
		}
		else if (dip < 1.f)
			dip = std::min(1.f, dip + 1.f / (0.02f * sr));
		p.net.program = program;
		p.net.midTime = plates ? expMap(q[1], 0.5f, 8.f) : expMap(q[1], 0.6f, 12.f);
		p.net.bassTime = p.net.midTime * (0.5f + 1.5f * clampf(q[5], 0.f, 1.f));
		p.net.trebleHz = expMap(q[2], 2000.f, 12000.f);
		p.net.predelayMs = static_cast<int>(std::lround(100.f * clampf(q[3], 0.f, 1.f)));
		p.net.diffusion = static_cast<int>(std::lround(1.f + 62.f * clampf(q[6], 0.f, 1.f)));
		float m = clampf(q[7], 0.f, 1.f);
		p.net.modeEnhancement = m > 0.005f;
		p.net.pitchShift = 1 + static_cast<int>(std::lround(15.f * m));
		p.net.enhanceRate = 2;
		p.net.keepTail = true;  // (an2212 moteurs) MOD down to 0 emptied the reverb in one sample
		lex224::Inputs in;
		in.left = l;
		in.right = r;
		lex224::Outputs o;
		e.process(p, in, o);
		float a = clampf(q[4], 0.f, 1.f) * dip;
		l += a * 0.5f * (o.out[0] + o.out[1]);
		r += a * 0.5f * (o.out[2] + o.out[3]);
	}
};

/// GATED: a dense 224 opened by what comes in (Send A's GATED, its gate here).
struct Gated {
	lex224::Engine e;
	lex224::Params p;
	float sr = 48000.f, det = 0.f, gate = 0.f, held = 0.f;
	bool open = false;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		e.setSampleRate(sr);
		reset();
	}
	void reset() {
		e.reset();
		det = gate = held = 0.f;
		open = false;
	}
	int latency() const { return 0; }
	/// q: TYPE, SIZE, HOLD, RELEASE, THRESH, TONE, AMOUNT, PRE-DLY.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		int type = pos(q[0], 4);
		p.net.program = type == 1 ? lex224::VOCAL_PLATE : (type == 2 ? lex224::SMALL_HALL_A : lex224::ROOM_A);
		p.net.midTime = p.net.bassTime = expMap(q[1], 1.f, 5.f);
		p.net.trebleHz = expMap(q[5], 2000.f, 10000.f);
		p.net.predelayMs = static_cast<int>(std::lround(100.f * clampf(q[7], 0.f, 1.f)));
		p.net.diffusion = 63;
		p.net.modeEnhancement = false;
		lex224::Inputs in;
		in.left = l;
		in.right = r;
		lex224::Outputs o;
		e.process(p, in, o);
		float yl = 0.5f * (o.out[0] + o.out[1]), yr = 0.5f * (o.out[2] + o.out[3]);
		float a = std::max(std::fabs(l), std::fabs(r));
		det = a > det ? a : det * 0.9995f;
		float thr = 5.f * dbToGain(-50.f + 40.f * clampf(q[4], 0.f, 1.f));
		if (det > thr) {
			open = true;
			held = 0.6f * clampf(q[2], 0.f, 1.f) * sr + 1.f;
		}
		else if (held > 0.f)
			held -= 1.f;
		else
			open = false;
		float rel = std::max(0.3f * clampf(q[3], 0.f, 1.f), 0.002f) * sr;
		if (open)
			gate = std::min(1.f, gate + 1.f / (0.004f * sr));
		else if (type == 3)
			gate = std::max(0.f, gate - 1.f / rel);
		else
			gate *= std::exp(-4.6f / rel);
		if (gate < 1e-5f)
			gate = 0.f;
		float w = clampf(q[6], 0.f, 1.f) * gate;
		l += w * yl;
		r += w * yr;
	}
};

/// RAINMAKER: Send B's (core::sfx::RainBox), its settings in the same order.
struct Rain {
	core::sfx::RainBox box;
	void setSampleRate(float s) { box.setSampleRate(s > 1000.f ? s : 48000.f); }
	void reset() { box.reset(); }
	int latency() const { return 0; }
	/// q: TYPE, SYNC, FEEDBACK, TONE, PITCH, COMB FB, COMB SZ, AMOUNT.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx& c) {
		float yl = 0.f, yr = 0.f;
		box.process(q, c.bpm, l, r, yl, yr);
		if (!std::isfinite(yl) || !std::isfinite(yr)) {
			box.reset();
			return;
		}
		float a = clampf(q[7], 0.f, 1.f);
		l += a * yl;
		r += a * yr;
	}
};

}  // namespace insv2
