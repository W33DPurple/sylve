// FORÊT — the fourth PERCUSSION block (lot 0312, percus, 2026-12-04), the sound.
// No include guard and no namespace: this file is read INSIDE perc::Voice
// (Perc.hpp), whose noise, phases and oscillator envelope (oEnv) it uses.
// The names and the tables are in PercSdsDefs.hpp.
//
// The Simmons SDS-V (1981): five modules (bass drum, snare, three toms), each
// a VCO whose pitch falls after the hit (BEND), a noise through its own filter,
// a CLICK, the balance of the tone and the noise, the DECAY; the pads are
// dynamic, the harder hit louder and with more bend [SDS-V] (Simmons' manual
// and its panels: TONE, NOISE, BEND, DECAY, CLICK, FILTER on the snare). The
// VCO is a triangle into a shaper, nearly a sine, as the tom and the tick of
// the blocks before (est.: no schematic copied; the figures marked est. are
// judgement).
//   SDS KICK   55 Hz (TUNE +-12 st), BEND 0 .. 2.5 octaves above at the hit,
//              falling in 20 .. 150 ms with DECAY (est.), the amp 80 ms ..
//              1.5 s; NOISE (the pressure) a low-passed noise of 20 .. 300 ms
//              under it; CLICK a 0.6 ms pulse, high-passed (the beater).
//   SDS SNR    190 Hz, BEND 0 .. 1.5 octaves in 15 .. 60 ms; the tone 50 ..
//              600 ms; the noise longer (80 ms .. 0.9 s) through FILTER (a low
//              pass of 1 .. 12 kHz, brighter when hit hard); NOISE (the
//              pressure) the balance, tone .. noise; CLICK.
// Nothing allocated, nothing locked: the voice's own phases and filters.

	// --- the state of the voices of this block -----------------------------------------
	float xsT = 0.f, xsBend = 0.f, xsBK = 1.f, xsClick = 0.f;
	float xsTEnv = 0.f, xsTK = 1.f;  // the snare's tone (oEnv is its noise, the longer)
	float xsNEnv = 0.f, xsNK = 1.f;  // the kick's noise (oEnv is its tone)
	float xsLp = 0.f, xsG = 0.f;
	lib::Svf xsf;

	static bool blockS(int k) { return k >= SDS_KICK && k <= SDS_SNARE; }

	/// The setup of a voice of this block: an oscillator voice, always.
	bool setupS(const lib::Controls& c, float sr, float t12) {
		float c2 = clamp01(c.c2);
		xsT = 0.f;
		xsLp = 0.f;
		ph[0] = 0.25f;  // (28/12) from the triangle's zero: at 0 it was at its top, a click of its own that hid CLICK
		float hard = 0.3f + 0.7f * vel;  // the pads: harder, more bend (est.)
		switch (kind) {
			case SDS_KICK: {
				baseHz = 55.f * t12;
				oEnv = 0.25f + 0.75f * vel;
				oK = std::exp(-1.f / (lib::expo(0.08f, 1.5f, c.decay) * 0.25f * sr));
				xsBend = 2.5f * c2 * hard;  // octaves above at the hit
				xsBK = std::exp(-1.f / (lib::expo(0.02f, 0.15f, c.decay) * 0.25f * sr));
				xsNEnv = 1.f;
				xsNK = std::exp(-1.f / (lib::expo(0.02f, 0.3f, c.decay) * 0.25f * sr));
				xsG = svfG(600.f + 900.f * vel, sr);
				xsClick = clamp01(c.x[0]) * vel * vel;  // a soft hit hardly clicks (est.)
				break;
			}
			case SDS_SNARE: {
				baseHz = 190.f * t12;
				oEnv = 0.25f + 0.75f * vel;  // the noise
				oK = std::exp(-1.f / (lib::expo(0.08f, 0.9f, c.decay) * 0.25f * sr));
				xsTEnv = 1.f;
				xsTK = std::exp(-1.f / (lib::expo(0.05f, 0.6f, c.decay) * 0.25f * sr));
				xsBend = 1.5f * c2 * hard;
				xsBK = std::exp(-1.f / (lib::expo(0.015f, 0.06f, c.decay) * 0.25f * sr));
				xsG = svfG(lib::expo(1000.f, 12000.f, clamp01(c.x[0])) * (0.55f + 0.45f * vel), sr);
				xsClick = clamp01(c.x[1]) * vel * vel;
				break;
			}
			default: return false;
		}
		xsf.clear();
		return true;
	}

	/// One sample of a voice of this block.
	float oscS(const lib::Controls& c, float sr) {
		float t = xsT;
		xsT += 1.f / sr;
		float mix = clamp01(c.c1);
		float hz = baseHz * std::exp2(c.pitch + xsBend);
		xsBend *= xsBK;
		ph[0] += std::min(hz / sr, 0.45f);
		if (ph[0] >= 1.f)
			ph[0] -= 1.f;
		float tone = lib::fastTanh(1.4f * (4.f * std::fabs(ph[0] - 0.5f) - 1.f)) * 1.12f;  // the triangle through the shaper (est.)
		// The CLICK: a 0.6 ms pulse, high-passed.
		float pulse = t < 0.0006f ? 1.f : 0.f;
		xsLp += 0.2f * (pulse - xsLp);
		float click = xsClick * (pulse - xsLp);
		float y = 0.f;
		if (kind == SDS_KICK) {
			float nz = 0.f;
			if (xsNEnv > 1e-4f) {
				xsf.step(noise.next(), xsG, 1.f);
				nz = xsf.low * xsNEnv;
				xsNEnv *= xsNK;
			}
			y = oEnv * (1.f - 0.4f * mix) * tone + 1.2f * mix * (0.25f + 0.75f * vel) * nz + 2.2f * click;
		}
		else {
			xsf.step(noise.next(), xsG, 0.9f);
			y = (1.f - 0.75f * mix) * (0.25f + 0.75f * vel) * xsTEnv * tone + 1.6f * mix * oEnv * xsf.low + 2.f * click;
			xsTEnv *= xsTK;
		}
		oEnv *= oK;
		if (oEnv < 1e-4f)  // -80 dB: the voice rests
			oEnv = 0.f;
		return y;
	}
