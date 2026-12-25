#pragma once
// (2026-11-23, lot v2 moteurs) Four effects of ORAGE that were heard only on
// Core's master, as inserts of every element (their engines unchanged, the
// recipes of orage/Chain.hpp):
//   SCREAM  the Black Polivoks VCF (racine/polivoks) x 2, driven, its cutoff
//           opened by what comes in (ENV), its level held near the dry
//   SMILE   the QPAS (orage/qpas): its four outputs (SMILE pass, LP, BP, HP),
//           RADIATE spread across the two sides
//   GLITCH  the Data Bender (orage/databender), clocked on Core's grid
//   RADIO   a narrow band, hiss and grit, its level held near the dry
// Free of <rack.hpp>; nothing allocated in process().
#include "Common.hpp"
#include "../../racine/polivoks/Polivoks.hpp"
#include "../../orage/qpas/Qpas.hpp"
#include "../../orage/databender/Engine.hpp"

namespace insv2 {

// --- SCREAM ------------------------------------------------------------------------------
constexpr const char* kLabelsScreamMode[] = {"LP", "BP"};
struct Scream {
	polivcf::Engine e[2];
	AutoGain ag;
	housefx::Follower env;
	float sr = 48000.f, open = 0.f;
	int quiet = 0;  // (v10 console) samples since something came in
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		for (auto& x : e)
			x.setSampleRate(sr);
		ag.setSampleRate(sr);
		env.set(0.004f, 0.12f, sr);
		reset();
	}
	void reset() {
		for (auto& x : e)
			x.reset();
		ag.reset();
		env.env = 0.f;
		quiet = 1 << 30;
		open = 0.f;
	}
	int latency() const { return 0; }
	/// q: CUTOFF, RESO, DRIVE, MODE, ENV.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		float inNow = std::fabs(l) + std::fabs(r);
		float lvl = env.process(0.5f * (std::fabs(l) + std::fabs(r)));
		polivcf::Params p;
		p.cutoff = clampf(q[0] + 0.6f * bipolar(q[4]) * std::min(1.f, lvl / 5.f), 0.02f, 0.98f);
		p.resonance = clampf(q[1], 0.f, 1.f);
		p.inLevel = 0.45f + 0.55f * clampf(q[2], 0.f, 1.f);
		p.bandPass = pos(q[3], 2) == 1;
		polivcf::Inputs il, ir;
		il.in = l;
		ir.in = r;
		float ol = e[0].process(p, il);
		if (!mono)
			e[1].takeKnobsFrom(e[0]);  // (lot 0812E) the same knobs: worked out once
		float orr = mono ? ol : e[1].process(p, ir);
		float g = ag.step(l, r, ol, orr);
		// What the gain misses when the cut sits low with its resonance (ORAGE, fix2).
		g *= fastd::expF(-9.f * 0.11512925f * (1.f - p.cutoff) * p.resonance);  // (lot 0812E) the same float
		// Nothing comes in (under -74 dBFS, 0.4 s): the filter's own ring and hiss
		// fade out over 50 ms (the insert sleeps instead of whistling for ever).
		// (v10 console) 0.4 s as said: a follower released over 0.4 s needed 8 of
		// its time constants (3.3 s) to get there, the two filters run all along.
		if (inNow > 1e-3f)
			quiet = 0;
		else if (quiet < (1 << 30))
			quiet++;
		float want = quiet < static_cast<int>(0.4f * sr) ? 1.f : 0.f;
		open += (want - open) * (1.f / (0.05f * sr));
		g *= open;
		l = ol * g;
		r = orr * g;
	}
};

// --- SMILE -------------------------------------------------------------------------------
constexpr const char* kLabelsSmileOut[] = {"SMILE", "LP", "BP", "HP"};
struct Smile {
	qpas::Channel ch;
	void setSampleRate(float s) {
		ch.setSampleRate(s > 1000.f ? s : 48000.f);
		reset();
	}
	void reset() { ch.reset(); }
	int latency() const { return 0; }
	/// q: FREQ, Q, RADIATE, OUT, SPREAD.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		qpas::Controls c;
		c.freq = clampf(q[0], 0.f, 1.f);
		c.q = qpas::kZeroQPosition + 0.75f * clampf(q[1], 0.f, 1.f);
		float rad = clampf(q[2], 0.f, 1.f), sp = clampf(q[4], 0.f, 1.f);
		c.radiateL = clampf(rad * (1.f + 0.5f * sp), 0.f, 1.f);
		c.radiateR = clampf(rad * (1.f - 0.5f * sp), 0.f, 1.f);
		qpas::Inputs in;
		in.inL = l;
		in.inR = mono ? l : r;
		in.inRPatched = true;
		qpas::Outputs o;
		ch.process(c, in, o);
		switch (pos(q[3], 4)) {
			case 1: l = o.lp[0]; r = o.lp[1]; break;
			case 2: l = 0.9f * o.bp[0]; r = 0.9f * o.bp[1]; break;
			case 3: l = o.hp[0]; r = o.hp[1]; break;
			default: l = 0.6f * o.sp[0]; r = 0.6f * o.sp[1]; break;
		}
		if (mono)
			r = l;
	}
};

// --- GLITCH ------------------------------------------------------------------------------
constexpr const char* kLabelsGlitchRate[] = {"1/32", "1/16", "1/8", "1/4"};
constexpr double kGlitchBeats[4] = {0.125, 0.25, 0.5, 1.0};
struct Glitch {
	databender::Engine e;
	GridEdge grid;
	int clock = 0;
	float sr = 48000.f;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		e.setSampleRate(sr);
		reset();
	}
	void reset() {
		e.reset();
		e.st.clockExt = true;
		e.st.bendOn = true;
		e.st.breakOn = true;
		e.st.micro = false;
		grid.reset();
		clock = 0;
	}
	int latency() const { return 0; }
	/// q: RATE, BEND, BREAK, CORRUPT.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx& c) {
		if (grid.step(c.beats, kGlitchBeats[pos(q[0], 4)]))
			clock = static_cast<int>(0.002f * sr);
		databender::Frame f;
		f.time = 0.5f;  // the external clock x1
		f.bend = clampf(q[1], 0.f, 1.f);
		f.brk = clampf(q[2], 0.f, 1.f);
		f.corrupt = clampf(q[3], 0.f, 1.f);
		f.mix = 1.f;
		f.clock = clock > 0 ? 5.f : 0.f;
		if (clock > 0)
			clock--;
		// The Data Bender takes 10 Vpp: in at half the level, out at twice (ORAGE).
		f.inL = 0.5f * l;
		f.inR = 0.5f * r;
		f.inRConnected = true;
		float ol = 0.f, orr = 0.f;
		e.process(f, ol, orr);
		l = 2.f * ol;
		r = 2.f * orr;
	}
};

// --- RADIO -------------------------------------------------------------------------------
struct Radio {
	Svf band[2];
	AutoGain ag;
	housefx::Noise hiss;
	housefx::Follower env;
	float sr = 48000.f, atF = -1.f, atQ = -1.f, drift = 0.f;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		ag.setSampleRate(sr);
		env.set(0.002f, 0.3f, sr);
		atF = -1.f;
		reset();
	}
	void reset() {
		band[0].reset();
		band[1].reset();
		ag.reset();
		env.reset();
		drift = 0.f;
	}
	int latency() const { return 0; }
	/// q: FREQ, NOISE, GRIT, BAND.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		float hz = expMap(q[0], 500.f, 3000.f), qq = 0.7f + 2.6f * clampf(q[3], 0.f, 1.f);
		if (hz != atF || qq != atQ) {
			atF = hz;
			atQ = qq;
			band[0].set(hz, qq, sr);
			band[1].set(hz, qq, sr);
		}
		float bits = 12.f - 7.f * clampf(q[2], 0.f, 1.f);
		float step = 10.f / std::exp2(bits - 1.f);
		// The hiss rides on what comes in (a radio between two songs is silent here).
		float e = std::min(1.f, env.process(std::fabs(l) + std::fabs(r)) * 2.f);
		float n = hiss.next() * 0.25f * clampf(q[1], 0.f, 1.f) * e;
		float wet[2];
		for (int ch = 0; ch < (mono ? 1 : 2); ch++) {
			band[ch].process((ch ? r : l) + n);
			float y = sat(2.f * band[ch].bp, 6.f);
			y = step * std::round(y / step);
			wet[ch] = 0.5f * y;
		}
		if (mono)
			wet[1] = wet[0];
		float g = ag.step(l, r, wet[0], wet[1]);
		l = wet[0] * g;
		r = wet[1] * g;
	}
};

}  // namespace insv2
