#pragma once
// ONDE (lot2012 lisiere2): a voice's two channels through RACINE's circuits
// side by side: two of them (MINIMOOG, LPG) in one pass of SSE lanes, what depends on the cutoff alone worked out once. The arithmetic
// is that of racine::BodyFilter::process(), in its order: the same samples
// (tools/check_onde_pair.cpp). Only states of BodyFilter are touched: a voice
// goes from this to the one-channel way and back at any sample. (JUPITER and
// ODYSSEY the same way came out a last bit off the compiler's own: left as they were.)
#include "../racine/Filters.hpp"

namespace onde {

typedef float Lane4 __attribute__((vector_size(16)));
typedef int Mask4 __attribute__((vector_size(16)));
typedef double Lane2 __attribute__((vector_size(16)));

struct CircuitPair {
	static bool can(int type) { return type == racine::FT_LADDER || type == racine::FT_LPG; }

	static Lane4 all(float x) { return Lane4{x, x, x, x}; }
	static Lane4 pick(Mask4 m, Lane4 a, Lane4 b) { return reinterpret_cast<Lane4>((m & reinterpret_cast<Mask4>(a)) | (~m & reinterpret_cast<Mask4>(b))); }
	/// modeld::tanhFast.
	static Lane4 tanhFast(Lane4 x) {
		const Lane4 x2 = x * x;
		const Lane4 y = x * (135135.f + x2 * (17325.f + x2 * (378.f + x2))) / (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f)));
		return pick(x > 4.5f, all(1.f), pick(x < -4.5f, all(-1.f), y));
	}
	static Lane4 load(const float* p) { return Lane4{p[0], p[1], p[2], p[3]}; }
	static void store(float* p, Lane4 v) {
		for (int i = 0; i < 4; i++)
			p[i] = v[i];
	}
	static Lane4 within(Lane4 v, float lim) { return reinterpret_cast<Lane4>((v > -lim) & (v < lim) & reinterpret_cast<Mask4>(v)); }

	// --- MINIMOOG ------------------------------------------------------------------------------
	static void moogSlope(Lane4 sa, Lane4 sb, float xa, float xb, float k, float wa, float wb, Lane4& da, Lane4& db) {
		const Lane4 ta = tanhFast(sa), tb = tanhFast(sb);
		const Lane4 in = tanhFast(Lane4{xa - k * sa[3], xb - k * sb[3], 0.f, 0.f});
#ifdef __clang__
		const Lane4 pa = __builtin_shufflevector(ta, in, 4, 0, 1, 2), pb = __builtin_shufflevector(tb, in, 5, 0, 1, 2);
#else
		const Lane4 pa = __builtin_shuffle(ta, in, Mask4{4, 0, 1, 2}), pb = __builtin_shuffle(tb, in, Mask4{5, 0, 1, 2});
#endif
		da = wa * (pa - ta);
		db = wb * (pb - tb);
	}
	static void moog(modeld::Ladder& a, modeld::Ladder& b, float xa, float xb, float k, float wa, float wb) {
		const float ma = 0.5f * (xa + a.lastX), mb = 0.5f * (xb + b.lastX);
		Lane4 ua = load(a.u), ub = load(b.u), a1, a2, a3, a4, b1, b2, b3, b4;
		moogSlope(ua, ub, a.lastX, b.lastX, k, wa, wb, a1, b1);
		moogSlope(ua + 0.5f * a1, ub + 0.5f * b1, ma, mb, k, wa, wb, a2, b2);
		moogSlope(ua + 0.5f * a2, ub + 0.5f * b2, ma, mb, k, wa, wb, a3, b3);
		moogSlope(ua + a3, ub + b3, xa, xb, k, wa, wb, a4, b4);
		ua += (a1 + 2.f * a2 + 2.f * a3 + a4) * (1.f / 6.f);
		ub += (b1 + 2.f * b2 + 2.f * b3 + b4) * (1.f / 6.f);
		store(a.u, within(ua, 50.f));
		store(b.u, within(ub, 50.f));
		a.lastX = xa;
		b.lastX = xb;
	}

	// --- LPG -----------------------------------------------------------------------------------
	/// What the light gives, kept while the light holds still.
	struct Light {
		float lit = -1.f, rate = 0.f;
		int mode = -1;
		double b1, b4, a1, a2, b2, h, dx, dO, den;
	};
	/// The two gates have the same light (`a.vac == b.vac`, the same control).
	static void gate(easel::LoPassGate& a, easel::LoPassGate& b, Light& c, float xa, float xb, float control, int mode, float sampleRate, float& ya, float& yb) {
		control = std::min(std::max(control, 0.f), 1.f);
		float bright = 1.f - 0.9f * a.vac;
		float tau = control > a.vac ? 0.0005f + 0.012f * bright : 0.005f + 0.25f * bright;
		float g = 0.5f / (tau * sampleRate);
		float v = (control - a.vac) * g / (1.f + g);
		float lit = a.vac + v;
		a.vac = b.vac = lit + v;
		if (lit != c.lit || sampleRate != c.rate || mode != c.mode) {
			c.lit = lit;
			c.rate = sampleRate;
			c.mode = mode;
			const double C1 = easel::LoPassGate::kC1, C2 = 220e-12;
			const double C3 = mode == easel::GATE_LOPASS ? 4.7e-9 : 0.0;
			const double R = easel::LoPassGate::kR;
			const double rf = easel::LoPassGate::resistance(10.0 * lit);
			c.a1 = 1.0 / (C1 * rf);
			c.a2 = -(1.0 / rf + 1.0 / R) / C1;
			c.b1 = 1.0 / (C2 * rf);
			c.b2 = -2.0 / (C2 * rf);
			c.b4 = C3 / C2;
			c.h = 0.5 / sampleRate;
			c.dx = 1.0 / (1.0 - c.b2 * c.h);
			c.dO = 1.0 / (1.0 - c.a2 * c.h);
			c.den = 1.0 / (1.0 - c.dx * (c.h * c.h * c.b1 * c.dO * c.a1 + c.b4 * c.h * 1.0 * c.dO * c.a1 + c.b4 * -1.0));
		}
		const double h = c.h, a1 = c.a1, a2 = c.a2, b1 = c.b1, b2 = c.b2, b3 = c.b1, b4 = c.b4, dO = c.dO;
		const double d1 = 1.0, d2 = -1.0;
		Lane2 sx{a.sx, b.sx}, so{a.so, b.so}, sd{a.sd, b.sd};
		const Lane2 x{static_cast<double>(xa), static_cast<double>(xb)};
		const Lane2 yx = (sx + h * b1 * x + h * b3 * dO * so + h * b4 * sd + b4 * d1 * dO * so) * c.dx * c.den;
		const Lane2 yo = (so + h * a1 * yx) * dO;
		const Lane2 yd = sd + (d1 * yo + d2 * yx) / h;
		sx += 2.0 * h * (b1 * x + b2 * yx + b3 * yo + b4 * yd);
		so += 2.0 * h * (a1 * yx + a2 * yo);
		sd = -sd - 2.0 * (d1 * yo + d2 * yx) / h;
		a.sx = sx[0], b.sx = sx[1];
		a.so = so[0], b.so = so[1];
		a.sd = sd[0], b.sd = sd[1];
		ya = static_cast<float>(yo[0]);
		yb = static_cast<float>(yo[1]);
	}

	// --- a host sample -------------------------------------------------------------------------
	/// BodyFilter::process() of both. False: not here (the caller runs them one by one).
	static bool run(racine::BodyFilter& a, racine::BodyFilter& b, Light& c, float xa, float xb, float ha, float hb, float reso, float& ya, float& yb) {
		using namespace racine;
		const int type = a.type, os = a.os;
		if (type != b.type || os != b.os || os > 4 || !can(type))
			return false;
		// What RESO alone gives is worked out by BodyFilter itself, one by one, at each of its moves.
		for (const BodyFilter* f : {&a, &b})
			if (reso != f->trimReso || type != f->trimType || reso != f->kAtReso)
				return false;
		float light = 0.f;
		if (type == FT_LPG) {
			if (ha != hb || a.lpg.gate.vac != b.lpg.gate.vac)
				return false;
			light = a.lpg.lightFor(ha);
		}
		xa = sane(xa, 30.f);
		xb = sane(xb, 30.f);
		const bool band = core::analogOn();
		float ua[4] = {}, ub[4] = {};
		if (band) {
			a.half.up(xa, ua);
			b.half.up(xb, ub);
		}
		else
			for (int i = 1; i <= os; i++) {
				ua[i - 1] = a.last + (xa - a.last) * (static_cast<float>(i) / static_cast<float>(os));
				ub[i - 1] = b.last + (xb - b.last) * (static_cast<float>(i) / static_cast<float>(os));
			}
		switch (type) {
			case FT_LADDER: {
				const float fa = clampf(ha, modeld::kCutoffMinHz, a.ladder.maxCutoff), fb = clampf(hb, modeld::kCutoffMinHz, b.ladder.maxCutoff);
				const float wa = 2.f * modeld::kPi * fa / a.ladder.rate, wb = 2.f * modeld::kPi * fb / b.ladder.rate;
				for (int i = 0; i < os; i++) {
					moog(a.ladder.ladder, b.ladder.ladder, ua[i] * LadderFilter::kNode / modeld::kTwoVt, ub[i] * LadderFilter::kNode / modeld::kTwoVt, a.kMoogAt, wa, wb);
					ua[i] = a.ladder.ladder.u[3] * modeld::kOutputGain;
					ub[i] = b.ladder.ladder.u[3] * modeld::kOutputGain;
				}
				break;
			}
			default:
				for (int i = 0; i < os; i++) {
					float p, q;
					gate(a.lpg.gate, b.lpg.gate, c, ua[i], ub[i], light, reso >= 0.5f ? easel::GATE_COMBO : easel::GATE_LOPASS, a.lpg.rate, p, q);
					ua[i] = p;
					ub[i] = q;
				}
				break;
		}
		ya = out(a, xa, ua, band);
		yb = out(b, xb, ub, band);
		return true;
	}
	static float out(racine::BodyFilter& f, float x, const float* v, bool band) {
		float y = 0.f;
		if (band)
			y = f.half.down(v);
		else
			for (int i = 0; i < f.os; i++)
				y = f.os > 1 ? f.decimator.process(v[i]) : v[i];
		f.last = x;
		if (!std::isfinite(y)) {
			f.reset();
			y = 0.f;
		}
		return y * f.trimGain;
	}
};

}  // namespace onde
