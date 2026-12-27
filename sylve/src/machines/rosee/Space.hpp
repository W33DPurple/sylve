#pragma once
// ROSÉE: the space the eight voices share. Pure C++17.
//
// Borrowed, unchanged:
//   mimeophon/   the echo: mimeo::Engine, the Mimeophon replica (zones, rate,
//                repeats, colour, halo), wet only, fed by the Echo sends;
//   lexicon224/  the deep reverb: lex224::Engine, the Lexicon 224 replica (its
//                eight programs, the 20 kHz network and its converters), wet
//                only, fed by the Space sends and by a little of the echo.
// PushRack has a reverb already (the TR-1000's, src/machines/tr1000/Master.hpp)
// but it is the drum machine's room; the 224 is the deep hall ambient music
// asks for. The levels inside are volts, as in the replicas; the voices are in
// units of 5 V.
#include "Params.hpp"
#include "Sculptor.hpp"
#include "../orage/lexicon224/Reverb224.hpp"  // one copy of the 224 (orage/lexicon224)
#include "mimeophon/Engine.hpp"
#include "../../core/Dyn.hpp"  // (FINAL) core::dyn::HighPass: the low cut of the sends

#include <cmath>

namespace rosee {

struct Space {
	mimeo::Engine echo;
	mimeo::Frame frame;
	lex224::Engine verb;
	lex224::Params vp;
	float sampleRate = 0.f;
	// The return of the reverb while its program changes: down, switch, up.
	int program = -1, programAsked = 2;
	float verbGain = 1.f;
	float tempoPulse = 0.f;  // seconds the echo's TEMPO input stays high
	float echoToVerb = 0.3f;
	static constexpr float kRepeatsKnee = 0.7f, kRepeatsTop = 0.8f;
	static constexpr float kLoopTop = 0.93f;  // the loop gain at the top of the knob (Halo adds a little)
	/// The Repeats knob where the loop gain reaches kLoopTop at colour `c`: the
	/// colour network's peak gain (measured with a sine sweep, 21 points), the replica's law
	/// inverted (gain (k / 0.82)^0.85 below unity).
	static float repeatsTop(float c) {
		static const float kPeak[21] = {0.850f, 0.936f, 0.977f, 0.994f, 1.003f, 1.033f, 1.093f, 1.327f, 1.872f, 1.649f, 1.430f,
		                                1.224f, 1.051f, 1.000f, 1.000f, 1.000f, 1.046f, 1.094f, 1.145f, 1.200f, 1.257f};
		float x = clampf(c, 0.f, 1.f) * 20.f;
		int i = std::min(19, static_cast<int>(x));
		float peak = std::max(kPeak[i], kPeak[i + 1]);  // the louder neighbour: never under a peak between them
		float k = 0.82f * std::pow(kLoopTop / peak, 1.f / 0.85f);
		return std::min(kRepeatsTop, k);
	}  // (2026-11-05, son) Ec>Rv: the echo into the reverb
	// (FINAL) FX CUT: a 12 dB/oct high-pass on what goes into the echo and the
	// reverb (the sends; the dry voices keep their lows). 0 Hz = off: the
	// sound of before, to the sample.
	core::dyn::HighPass cutEcho, cutVerb;
	float lowCutHz = 0.f;
	void setLowCut(float hz) {
		if (hz == lowCutHz)
			return;
		if (!(lowCutHz > 0.f)) {
			cutEcho.reset();
			cutVerb.reset();
		}
		lowCutHz = hz;
		cutEcho.set(hz, sampleRate > 0.f ? sampleRate : 48000.f);
		cutVerb.set(hz, sampleRate > 0.f ? sampleRate : 48000.f);
	}

	void setSampleRate(float sr) {
		if (sr == sampleRate)
			return;
		sampleRate = sr;
		echo.setSampleRate(sr);  // allocates its memory: not on the audio thread's way
		verb.setSampleRate(sr);
		frame.mix = 1.f;         // wet only: the dry sound is the voices'
		frame.inRConnected = true;
		vp.mix = 1.f;
		float hz = lowCutHz;  // (FINAL) the low cut at the new rate
		lowCutHz = -1.f;
		cutEcho.hz = cutVerb.hz = -1.f;
		setLowCut(hz < 0.f ? 0.f : hz);
	}

	/// PANIC (audio thread): the echo's memory is emptied by pieces as it runs (20 ms, its
	/// loop held shut meanwhile: emptying()), the reverb at once.
	void cutTails() {
		echo.clearPos = 0;
		echo.sRepeats = frame.repeats = 0.f;
		for (int c = 0; c < 2; c++) {
			echo.color[c].reset();
			echo.env[c] = 0.f;
		}
		cutEcho.reset();
		cutVerb.reset();
		verb.reset();
	}
	bool emptying() const { return echo.clearPos >= 0; }

	/// Core's beat, for the echo's TEMPO input (Sync on).
	void beat() { tempoPulse = 0.005f; }

	/// The controls (the G_* of the module), every block.
	void set(const float* g, float verbDecayScale = 1.f, const SpaceExtras& x = SpaceExtras()) {
		frame.zone = std::round(clampf(g[G_ECHO_ZONE], 0.f, 7.f));
		frame.rate = clampf(g[G_ECHO_RATE], 0.f, 1.f);
		// (crash test, 17/11) Repeats held just under the infinite: the replica
		// reaches unity at 0.82 (mimeophon/Engine.hpp repeatsGain) and its COLOR
		// filters lift some of the loop (up to x1.87 around 0.4, the resonant
		// BBD; x1.26 fully right), so 0.95 rang for ever and grew (-24 dB 28 s
		// after one strike). The top of the knob is the longest echo that still
		// dies away at this colour (loop gain 0.93); below the knee untouched
		// (every dub setting of before), the rest of the travel folded in.
		frame.color = clampf(g[G_ECHO_COLOR], 0.f, 1.f);
		{
			float top = repeatsTop(frame.color);
			float knee = std::min(kRepeatsKnee, 0.85f * top);
			float rp = clampf(g[G_ECHO_REPEATS], 0.f, 1.f);
			frame.repeats = rp <= knee ? rp : knee + (rp - knee) * (top - knee) / (1.f - knee);
		}
		frame.halo = clampf(g[G_ECHO_HALO], 0.f, 1.f);
		programAsked = clampi(static_cast<int>(std::lround(g[G_VERB_PROGRAM])), 0, lex224::PROGRAMS - 1);
		float decay = clampf(g[G_VERB_DECAY], 0.f, 1.f);
		vp.net.midTime = clampf((0.6f + 11.4f * decay * decay) * verbDecayScale, 0.3f, 20.f);
		vp.net.bassTime = vp.net.midTime * clampf(x.bassRatio, 0.5f, 2.5f);  // (2026-11-05, son) Rv Bass, 1.3x at rest
		// (2026-11-05, son) The Mimeophon's own switches, Ec Hold and Ec Ping.
		frame.hold = x.hold;
		echo.setPing(x.ping);
		echoToVerb = clampf(x.echoToVerb, 0.f, 1.f);
		vp.net.predelayMs = static_cast<int>(std::lround(5.f + 150.f * clampf(g[G_VERB_PREDELAY], 0.f, 1.f)));
		vp.net.trebleHz = 1500.f * std::exp2(clampf(g[G_VERB_TONE], 0.f, 1.f) * 2.8f);
		vp.net.diffusion = clampi(static_cast<int>(std::lround(1.f + 62.f * clampf(g[G_VERB_DIFF], 0.f, 1.f))), 1, 63);
	}

	/// One sample. `echoSync`: the echo follows Core's beat.
	void process(float eL, float eR, float rL, float rR, bool echoSync, float& outEL, float& outER, float& outRL, float& outRR) {
		float dt = 1.f / sampleRate;
		if (echoSync && tempoPulse > 0.f) {
			frame.tempo = 10.f;
			tempoPulse -= dt;
		}
		else
			frame.tempo = 0.f;
		if (lowCutHz > 0.f) {  // (FINAL) FX CUT
			eL = cutEcho.process(0, eL);
			eR = cutEcho.process(1, eR);
			rL = cutVerb.process(0, rL);
			rR = cutVerb.process(1, rR);
		}
		frame.inL = 5.f * eL;
		frame.inR = 5.f * eR;
		float l = 0.f, r = 0.f;
		echo.process(frame, l, r);
		outEL = l * 0.2f;
		outER = r * 0.2f;
		// The program: the return goes down in 30 ms, the program changes in
		// the silence, the return comes back.
		if (programAsked != program) {
			verbGain -= dt / 0.03f;
			if (verbGain <= 0.f || program < 0) {
				verbGain = 0.f;
				program = programAsked;
				vp.net.program = program;
			}
		}
		else if (verbGain < 1.f)
			verbGain = std::min(1.f, verbGain + dt / 0.03f);
		lex224::Inputs in;
		in.left = 5.f * (rL + echoToVerb * outEL);
		in.right = 5.f * (rR + echoToVerb * outER);
		lex224::Outputs out;
		verb.process(vp, in, out);
		outRL = 0.2f * 0.5f * (out.out[0] + out.out[1]) * verbGain;
		outRR = 0.2f * 0.5f * (out.out[2] + out.out[3]) * verbGain;
	}
};

}  // namespace rosee
