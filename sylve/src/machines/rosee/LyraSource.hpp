#pragma once
// (LOT0312) ROSEE's source LYRA: the eight voices of ROSEE are the eight voices
// of the SOMA Lyra-8, in its pairs (voices 1-2, 3-4, 5-6, 7-8), each pair
// modulated in FM by another (two loops: 12 <- 34, 34 <- 12, 56 <- 78, 78 <- 56;
// or one loop: 12 -> 34 -> 56 -> 78 -> 12). The engine is BRUME's copy of the
// replica (../brume/lyra8/Lyra8.hpp, not edited: `make machines-check`): one
// for the machine, run here before the voices at each sample; each voice that
// plays LYRA takes its own oscillator from it (lyra8::Engine::out, before the
// machine's mix, its delay and its distortion: ROSEE's gate, body, air and
// space follow, as for every source). A voice alone sounds as one voice of the
// Lyra (its SHARP); two neighbouring pairs that sound together cross.
//
// What each voice's controls do (its strike's, Sources.hpp SourceSet; Params.hpp
// kOwnMap says which own setting takes which):
//   Timbre   SHARP of its pair (the louder of its two voices' settings)
//   Mod Indx MOD of its pair: how far the other pair bends its pitch
//   Order    the structure: under 0.5 two loops, over it one loop (any voice)
//   Symmetry the tail of the Lyra's envelope (how long a voice still
//            modulates its partner after its strike: 0.05 s .. 2 s)
// The touch: the voice's velocity while its strike sounds (oscLive), so that
// the Lyra's own envelope (its attack by the firmness, its pitch and its
// waveform with it) is there; its rise of pitch (kEnvPitch) taken off.
// Nothing allocated (the engine is a member, built with the surface).
//
// (lot 0412) The rest of the machine, machine-wide as on the Lyra (the most any
// voice playing LYRA asks, kept between strikes; Voice::lyraFx, the voice's
// settings Delay, Dist, Hyper: Params.hpp VoiceX::lyra, all off = the sound of
// before, to the sample):
//   Delay  the MOD DELAY: its MIX up to 1/2, its FB up to 0.55 (under the
//          self-oscillation), its two times 45..90 ms and 66..130 ms
//   Dist   the DISTORTION, after the delay: DRIVE and its MIX
//   Hyper  the HYPER LFO (OR of A and B, 0.2 .. 14 Hz): it moves the MOD of
//          every pair (the crossed FM pulses with its squares) and, with the
//          delay, its two times (MOD, LFO, triangle) as the machine does.
// The delay and the distortion are a second lyra8::Engine (no voice touched,
// the voices' sum into its EXT IN): what it adds to the voices (its output less
// the same output stage on the dry sum) goes back to the voices that play, by
// the share of their envelopes. Each voice's level match follows (Sculptor).
#include "Sculptor.hpp"
#include "../brume/lyra8/Lyra8.hpp"

namespace rosee {

struct LyraBank {
	lyra8::Engine eng;
	lyra8::Params p;
	lyra8::Inputs in;
	lyra8::Outputs out;
	bool running = false;
	float sr = 48000.f;
	// (lot 0412) The delay, the distortion, the LFO (see the head of the file).
	enum { FX_DELAY, FX_DIST, FX_HYPER, FX_COUNT };
	lyra8::Engine fx;              // the MOD DELAY and the DISTORTION (its EXT IN)
	lyra8::Params fp, fpDry;
	lyra8::Inputs fin;
	lyra8::Outputs fout;
	lyra8::Engine::Tail dryTail;   // the output stage on the dry sum alone
	lyra8::Engine::Tail plainTail; // and on what the delay gives, without the distortion
	float msPlain = 0.f, msDist = 0.f, aMs = 0.f;
	float want[FX_COUNT] = {}, now[FX_COUNT] = {};
	float aSmooth = 0.f;
	bool fxRunning = false;
	LyraBank() {
		p.noise = 0.f;    // the hiss of its output: not taken (the voices only)
		p.delayMix = 0.f;
		p.feedback = 0.f;
		p.distMix = 0.f;
		for (int q = 0; q < lyra8::kPairs; q++)
			p.source[q] = lyra8::SRC_VOICES;
		fp.noise = 0.f;
		fp.delayMix = fp.feedback = fp.distMix = fp.drive = 0.f;
		fpDry = fp;
		aSmooth = lyra8::poleOf(0.02f, sr);
		aMs = lyra8::poleOf(0.05f, sr);
	}
	void setSampleRate(float rate) {
		sr = rate;
		eng.setSampleRate(rate);
		eng.reset();
		running = false;
		fx.setSampleRate(rate);
		fx.reset();
		dryTail = plainTail = lyra8::Engine::Tail();
		msPlain = msDist = 0.f;
		aMs = lyra8::poleOf(0.05f, sr);
		fxRunning = false;
		for (int k = 0; k < FX_COUNT; k++)
			want[k] = now[k] = 0.f;
		aSmooth = lyra8::poleOf(0.02f, sr);
	}
	/// (lot 0412) The HYPER LFO's FREQ A for Hyper `h` (B a little above it).
	static float hyperFreq(float h) { return 0.12f + 0.5f * h; }
	/// (lot 0412) The delay and the distortion of the voices' sum, given back to
	/// the voices by their envelopes' share.
	void fxStep(Voice* voice, int count) {
		float d = now[FX_DELAY], s = now[FX_DIST], h = now[FX_HYPER];
		if (!fxRunning) {
			dryTail = plainTail = fx.tail[0];  // the output stages from the same place
			msPlain = msDist = 0.f;
			fxRunning = true;
		}
		fp.delayMix = 0.5f * d;
		fp.feedback = 0.55f * d;
		fp.time[0] = 0.5f + 0.15f * d;
		fp.time[1] = 0.6f + 0.15f * d;
		fp.delayMod[0] = fp.delayMod[1] = 0.5f * h;
		fp.freqA = hyperFreq(h);
		fp.freqB = fp.freqA + 0.04f;
		fp.drive = s;
		fp.distMix = s;
		float sum = 0.f, envSum = 0.f;
		for (int v = 0; v < lyra8::kVoices; v++) {
			sum += eng.out[v];
			envSum += eng.env[v];
		}
		fin.ext = lyra8::kVolts * lyra8::kVoiceMix * sum;
		fx.process(fp, fin, fout);
		float dry = fx.finish(dryTail, fin.ext / lyra8::kVolts, fpDry, 1.f);
		float a = fout.audio;
		// The distortion never louder than the same without it (one voice soft:
		// +12 dB at its top before): what the delay gave through the output stage
		// without the drive, the mean squares of both over 50 ms; only brought down.
		float x = fin.ext / lyra8::kVolts, dmx = lyra8::clamp01(fp.delayMix);
		float wet = 0.5f * (fx.y[0] + fx.y[1]);
		float plain = fx.finish(plainTail, x * (1.f - dmx) + wet * dmx, fpDry, 1.f);
		msPlain += aMs * (plain * plain - msPlain);
		msDist += aMs * (a * a - msDist);
		if (s > 0.f && msDist > msPlain && msDist > 1e-12f)
			a *= std::sqrt(msPlain / msDist);
		float e = (a - dry) * (1.f / (lyra8::kVolts * lyra8::kVoiceMix));
		if (!std::isfinite(e) || envSum <= 1e-9f)
			e = 0.f;
		float share = envSum > 1e-9f ? e / envSum : 0.f;
		for (int v = 0; v < lyra8::kVoices && v < count; v++)
			voice[v].src.lyra = eng.out[v] + share * eng.env[v];
	}
	/// One sample, before the voices: what voice v plays LYRA with goes into
	/// voice[v].src.lyra. Nothing run while no voice plays it.
	void step(Voice* voice, int count) {
		bool any = false;
		float sharp[lyra8::kPairs] = {}, mod[lyra8::kPairs] = {};
		float tail = 0.f;
		bool loop = false;
		for (int v = 0; v < lyra8::kVoices; v++) {
			bool plays = v < count && voice[v].srcNow == OS_LYRA && voice[v].oscLive;
			if (!plays) {
				in.touch[v] = 0.f;
				continue;
			}
			any = true;
			const SourceSet& s = voice[v].src.set;
			float vel = clampf(s.vel, 0.f, 1.f);
			in.touch[v] = 0.08f + 0.92f * vel;
			float depth = (in.touch[v] - lyra8::kTouchThreshold) / (1.f - lyra8::kTouchThreshold);
			in.hz[v] = racine::kC4 * std::exp2(s.semis * (1.f / 12.f)) / (1.f + lyra8::kEnvPitch * clampf(depth, 0.f, 1.f));
			int q = v >> 1;
			sharp[q] = std::max(sharp[q], clampf(s.timbre, 0.f, 1.f));
			mod[q] = std::max(mod[q], clampf(s.index, 0.f, 1.f));
			loop = loop || s.order >= 0.5f;
			tail = std::max(tail, 1.f - clampf(s.symmetry, 0.f, 1.f));
		}
		// (lot 0412) The machine's delay, distortion, LFO: the most a voice that
		// plays asks; between strikes, as they were (the echoes ring on).
		if (any) {
			for (int k = 0; k < FX_COUNT; k++)
				want[k] = 0.f;
			for (int v = 0; v < lyra8::kVoices && v < count; v++)
				if (voice[v].srcNow == OS_LYRA && voice[v].oscLive)
					for (int k = 0; k < FX_COUNT; k++)
						want[k] = std::max(want[k], clampf(voice[v].lyraFx[k], 0.f, 1.f));
		}
		bool fxOn = false;
		for (int k = 0; k < FX_COUNT; k++) {
			if (now[k] != want[k]) {
				now[k] += aSmooth * (want[k] - now[k]);
				if (std::fabs(now[k] - want[k]) < 1e-5f)
					now[k] = want[k];
			}
			fxOn = fxOn || now[k] > 0.f;
		}
		if (!any && !running)
			return;
		// Once every voice has gone, a little longer for the envelopes to close.
		bool open = false;
		for (int v = 0; v < lyra8::kVoices; v++)
			open = open || eng.env[v] > 1e-4f;
		running = any || open;
		// (lot 0412) HYPER: its squares (the engine's LFO, last sample) move each
		// pair's MOD, from (1 - Hyper) to (1 + Hyper) times the voices'.
		const float h = now[FX_HYPER];
		if (h > 0.f) {
			p.freqA = hyperFreq(h);
			p.freqB = p.freqA + 0.04f;
		}
		for (int q = 0; q < lyra8::kPairs; q++) {
			p.sharp[q] = sharp[q];
			p.mod[q] = h > 0.f ? clampf(mod[q] * (1.f + h * eng.lfo), 0.f, 1.f) : mod[q];
		}
		p.loop = loop;
		p.release = 0.05f + 2.f * tail * tail;
		eng.process(p, in, out);
		if (fxOn && (now[FX_DELAY] > 0.f || now[FX_DIST] > 0.f)) {
			fxStep(voice, count);
			return;
		}
		fxRunning = false;
		for (int v = 0; v < lyra8::kVoices && v < count; v++)
			voice[v].src.lyra = eng.out[v];
	}
};

}  // namespace rosee
