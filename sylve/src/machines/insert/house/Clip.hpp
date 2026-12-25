#pragma once
// (2026-11-23, lot v1 drives) CLIP: the insert of the hard drives. The curves
// of core/Drive.hpp (the TYPE next to every DRIVE of the machines), as an
// effect of the catalogue (its family "Clip & Shape"), on any sound of any machine:
//   TYPE   SOFT HARD RECTIFY DIGITAL SHAPER FUZZ FOLD TUBE STACK
//   DRIVE  the amount (the gain before the curve, its law per type)
//   TONE   a low-pass after (1.5 .. 20 kHz) and STACK's tone between its stages
//   LEVEL  the output, -18 .. +6 dB (0 dB at 75 %, -2 dB by default)
//   TIGHT  a high-pass before the curve (off, 20 .. 400 Hz): the sub stays
//          clean while the top grinds (a kick that keeps its weight)
// The insert's MIX (encoder 2) is the blend. Volts in and out (5 V = the
// curve's full scale). Free of <rack.hpp>; nothing allocated.
#include "Common.hpp"
#include "../../../core/Drive.hpp"
#include "Os4.hpp"  // (corr console, A4)

namespace housefx {

enum ClipKnob { CL_TYPE, CL_DRIVE, CL_TONE, CL_LEVEL, CL_TIGHT, kClipKnobs };
constexpr const char* const* kLabelsClipType = core::drive::kTypeNames;

/// (corr console, A4) A core::drive::Stage at four times the rate: the same
/// curves (Stage::curve, their ADAA), the house's 4x half-bands, then what
/// Stage::process does after its 2x (the word of DIGITAL, the DC blocker, the
/// make-up). STACK's one-poles from the Set's (made for 2x) to 4x.
struct Stage4 {
	core::drive::Stage st;  // its curve and its state (a1, a2, lp, hp) only
	Os4 os;
	float dcX = 0.f, dcY = 0.f;
	void reset() {
		st.reset();
		os.reset();
		dcX = dcY = 0.f;
	}
	float process(float x, const core::drive::Set& s2, core::drive::Set& s4) {
		if (s4.version != s2.version || s4.sr != s2.sr) {
			s4 = s2;
			s4.lpCoef = 1.f - std::sqrt(std::max(0.f, 1.f - s2.lpCoef));
			s4.hpCoef = 1.f - std::sqrt(std::max(0.f, 1.f - s2.hpCoef));
		}
		float u[4];
		os.up(x, u);
		bool fresh = s4.version == st.seen;
		st.seen = s4.version;
		u[0] = st.curve(u[0], s4, fresh);
		for (int k = 1; k < 4; k++)
			u[k] = st.curve(u[k], s4, true);
		float y = os.down(u);
		if (s4.type == core::drive::DT_DIGITAL)
			y = std::round(y * s4.levels) / s4.levels;
		float o = y - dcX + (1.f - s4.dcCoef) * dcY;
		dcX = y;
		dcY = o;
		o *= s4.comp;
		if (!std::isfinite(o)) {
			reset();
			return 0.f;
		}
		return o;
	}
};

struct Clip {
	core::drive::Set set;
	core::drive::Stage stage[2];
	// (corr console, A4) DRIVE over half: the curve at four times the rate
	core::drive::Set set4;
	Stage4 stage4[2];
	Os4Switch os4;
	OnePole tone[2], tight[2];
	float sr = 48000.f, atTone = -1.f, atTight = -1.f;

	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		atTone = atTight = -1.f;
		set.sr = 0.f;  // set again at the next sample
		os4.setSampleRate(sr);
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			stage[c].reset();
			stage4[c].reset();
			tone[c].reset();
			tight[c].reset();
		}
	}
	/// q: TYPE, DRIVE, TONE, LEVEL, TIGHT.
	void process(float& l, float& r, const float* q, bool mono) {
		int type = static_cast<int>(std::lround(q[CL_TYPE]));
		set.set(type, clampf(q[CL_DRIVE], 0.f, 1.f), sr, clampf(q[CL_TONE], 0.f, 1.f));
		if (q[CL_TONE] != atTone) {
			atTone = q[CL_TONE];
			tone[0].set(expMap(q[CL_TONE], 1500.f, 20000.f), sr);
			tone[1].set(expMap(q[CL_TONE], 1500.f, 20000.f), sr);
		}
		bool tightOn = q[CL_TIGHT] > 0.005f;
		if (tightOn && q[CL_TIGHT] != atTight) {
			atTight = q[CL_TIGHT];
			tight[0].set(expMap(q[CL_TIGHT], 20.f, 400.f), sr);
			tight[1].set(expMap(q[CL_TIGHT], 20.f, 400.f), sr);
		}
		float level = 5.f * std::pow(10.f, (-18.f + 24.f * clampf(q[CL_LEVEL], 0.f, 1.f)) / 20.f);
		bool fullTone = q[CL_TONE] >= 0.999f;
		bool to4 = false;
		if (os4.update(clampf(q[CL_DRIVE], 0.f, 1.f), to4))  // (corr console, A4) the path coming in starts clean
			for (int c = 0; c < 2; c++) {
				if (to4)
					stage4[c].reset();
				else
					stage[c].reset();
			}
		for (int c = 0; c < (mono ? 1 : 2); c++) {
			float x = 0.2f * (c ? r : l);
			if (tightOn)
				x = tight[c].hp(x);
			float y2 = os4.run2() ? stage[c].process(x, set) : 0.f;
			float y4 = os4.run4() ? stage4[c].process(x, set, set4) : 0.f;
			float y = os4.mix(y2, y4);
			if (!fullTone)
				y = tone[c].lp(y);
			(c ? r : l) = level * y;
		}
		if (mono)
			r = l;
	}
};

}  // namespace housefx
