#pragma once
// The 16 drum sounds of Push Drums. Pure C++ on top of Voice.hpp (no Rack),
// so tools/render_voices can print them to WAV and the tests can run them.
//
// Every sound: velocity drives level (curved) and brightness; Pitch, Decay,
// Tone and Drive are the first four encoders. The synthesis is classic
// analogue-drum-machine recipes: swept sines with a click for kicks and
// toms, body + filtered noise for snares, burst trains for claps, six
// squares through band/highpass for hats, resonators for the rim, 2-op FM
// for percs, swept resonant noise for the effects.
#include "Voice.hpp"

namespace drums {

using namespace voice;

constexpr int kSounds = 16;

enum SoundKind { Kick, Snare, Clap, Rim, ClosedHat, OpenHat, Tom, Perc, Fx, Zap };

struct SoundDef {
	const char* name;
	SoundKind kind;
	uint8_t color;    // push::PushColor
	float basePitch;  // Hz
	float baseDecay;  // seconds
};

/// Colours are push::PushColor values (kept numeric so this header stays
/// free of the Push protocol).
constexpr SoundDef kSoundDefs[kSounds] = {
	{"Kick 1", Kick, 5 /*Red*/, 48.f, 0.5f},
	{"Kick 2", Kick, 4 /*RedLight*/, 60.f, 0.25f},
	{"Snare 1", Snare, 9 /*Amber*/, 185.f, 0.22f},
	{"Snare 2", Snare, 8 /*AmberLight*/, 215.f, 0.32f},
	{"Clap", Clap, 57 /*Pink*/, 1100.f, 0.28f},
	{"Rim", Rim, 49 /*Orchid*/, 520.f, 0.07f},
	{"C.Hat", ClosedHat, 33 /*Cyan*/, 7800.f, 0.07f},
	{"O.Hat", OpenHat, 37 /*Sky*/, 7000.f, 0.45f},
	{"Tom Lo", Tom, 21 /*Green*/, 95.f, 0.4f},
	{"Tom Hi", Tom, 17 /*Lime*/, 165.f, 0.3f},
	{"Perc 1", Perc, 45 /*Blue*/, 620.f, 0.14f},
	{"Perc 2", Perc, 41 /*Ocean*/, 940.f, 0.09f},
	{"Perc 3", Perc, 29 /*Turquoise*/, 380.f, 0.25f},
	{"Noise 1", Fx, 53 /*Magenta*/, 2200.f, 0.45f},
	{"Noise 2", Fx, 13 /*Yellow*/, 600.f, 1.3f},
	{"Zap", Zap, 3 /*White*/, 300.f, 0.2f},
};

/// 808-style hat partials, ratios to the lowest square.
constexpr float kHatRatios[6] = {1.f, 1.4826f, 1.8003f, 2.5461f, 2.6304f, 3.8967f};

struct DrumVoice {
	Decay amp, pitchEnv, noiseEnv, clickEnv;
	Osc osc, osc2;
	float hat[6] = {};
	Svf filter, filter2;
	Resonator res1, res2;
	DcBlock dc;
	float velocity = 0.f;   // raw 0..1
	float level = 0.f;      // curved
	float clapTimer = 0.f;
	int clapBursts = 0;
	float t = 0.f;

	/// The amp envelope runs in every kind, so it alone says when the voice is done.
	bool active() const { return amp.active(); }
	/// Current loudness 0..1 (for the pads).
	float envelope() const { return std::max(amp.value, noiseEnv.value); }
	void choke() {
		amp.value = 0.f;
		noiseEnv.value = 0.f;
		clickEnv.value = 0.f;
	}

	void trigger(float vel, float sampleRate, const SoundDef& def) {
		(void) sampleRate;
		velocity = clamp01(vel);
		level = 0.25f + 0.75f * velocity * velocity;
		amp.trigger(1.f);
		pitchEnv.trigger(1.f);
		noiseEnv.trigger(1.f);
		clickEnv.trigger(1.f);
		osc.phase = 0.f;
		osc2.phase = 0.f;
		for (int i = 0; i < 6; i++)
			hat[i] = i * 0.137f;
		filter.reset();
		filter2.reset();
		res1.reset();
		res2.reset();
		clapTimer = 0.f;
		clapBursts = def.kind == Clap ? 4 : 0;
		t = 0.f;
	}

	/// pitch: semitone offset; decay, tone, drive: 0..1.
	float process(float dt, float sampleRate, const SoundDef& def, float pitch, float decay,
	              float tone, float drive, Rng& rng) {
		t += dt;
		float base = def.basePitch * std::exp2(pitch / 12.f);
		float decaySec = def.baseDecay * std::exp2((decay - 0.5f) * 3.f);
		// Hard hits are brighter.
		float bright = clamp01(tone + (velocity - 0.6f) * 0.3f);
		float noise = rng.uniform() * 2.f - 1.f;
		float out = 0.f;
		switch (def.kind) {
			case Kick: {
				float a = amp.process(dt, decaySec);
				float pe = pitchEnv.process(dt, 0.018f + 0.05f * bright);
				osc.setFreq(base * (1.f + 7.f * pe * pe), sampleRate);
				osc.step();
				float body = std::sin(kTwoPi * osc.phase);
				body = saturate(body * (1.3f + 1.2f * bright)) * 0.85f;
				float click = clickEnv.process(dt, 0.0025f);
				filter.set(2500.f + 4000.f * bright, 0.2f, sampleRate);
				filter.process(noise);
				out = (body * a + filter.band * click * (0.15f + 0.7f * bright)) * 1.3f;
				break;
			}
			case Snare: {
				float a = amp.process(dt, decaySec);
				float bodyEnv = a * a;  // the body dies before the wires
				float pe = pitchEnv.process(dt, 0.02f);
				osc.setFreq(base * (1.f + 1.2f * pe), sampleRate);
				osc2.setFreq(base * 1.83f * (1.f + 0.6f * pe), sampleRate);
				osc.step();
				osc2.step();
				float body = osc.sine() * 0.8f + osc2.sine() * 0.45f;
				body = saturate(body * 1.5f) * bodyEnv;
				filter.set(1400.f + 4500.f * bright, 0.35f, sampleRate);
				filter.process(noise);
				filter2.set(600.f, 0.1f, sampleRate);
				filter2.process(noise);
				float snappy = noiseEnv.process(dt, decaySec);
				float snap = clickEnv.process(dt, 0.004f);
				float wires = (filter.band * 1.2f + filter.high * 0.6f + filter2.high * 0.2f) * snappy;
				out = (body * (1.f - 0.5f * bright) + wires * (0.45f + 0.6f * bright) + noise * snap * 0.4f) * 0.7f;
				break;
			}
			case Clap: {
				clapTimer += dt;
				if (clapBursts > 0 && clapTimer > 0.0085f) {
					clapTimer = 0.f;
					clapBursts--;
					noiseEnv.trigger(1.f);
					if (clapBursts == 0)
						amp.trigger(1.f);  // the tail starts on the last burst
				}
				float burst = noiseEnv.process(dt, clapBursts > 0 ? 0.006f : 0.02f);
				float tail = clapBursts > 0 ? 0.f : amp.process(dt, decaySec);
				filter.set(base * (0.75f + 0.7f * bright), 0.65f, sampleRate);
				filter.process(noise);
				filter2.set(base * 0.35f, 0.3f, sampleRate);
				filter2.process(noise);
				float env = burst + tail * 0.8f;
				out = (filter.band * 2.2f + filter2.band * 0.5f) * env * 0.8f;
				break;
			}
			case Rim: {
				float a = amp.process(dt, decaySec);
				float exc = clickEnv.process(dt, 0.0015f) * noise;
				res1.set(base, 14.f, sampleRate);
				res2.set(base * 3.4f * (0.8f + 0.5f * bright), 9.f, sampleRate);
				osc.setFreq(base * 2.f, sampleRate);
				osc.step();
				float tick = osc.square() * clickEnv.value * 0.35f;
				out = (res1.process(exc) * 1.6f + res2.process(exc) * 1.1f + tick) * a * 3.2f;
				break;
			}
			case ClosedHat:
			case OpenHat: {
				bool open = def.kind == OpenHat;
				float a = amp.process(dt, decaySec);
				if (open && t < 0.004f)
					a *= t / 0.004f;  // the open hat opens
				float metal = 0.f;
				float f0 = base * 0.045f;  // squares live around 350 Hz and up
				for (int i = 0; i < 6; i++) {
					hat[i] += f0 * kHatRatios[i] * dt;
					if (hat[i] >= 1.f)
						hat[i] -= 1.f;
					metal += hat[i] < 0.5f ? 1.f : -1.f;
				}
				metal *= 0.16f;
				filter.set(base * (0.8f + 0.5f * bright), 0.35f, sampleRate);
				filter.process(metal + noise * 0.3f);
				filter2.set(base * 0.7f, 0.15f, sampleRate);
				filter2.process(filter.band * 1.5f + filter.high * 0.6f);
				out = filter2.high * a * (open ? 2.4f : 3.6f);
				break;
			}
			case Tom: {
				float a = amp.process(dt, decaySec);
				float pe = pitchEnv.process(dt, 0.04f);
				osc.setFreq(base * (1.f + 1.6f * pe), sampleRate);
				osc.step();
				float body = osc.sine() + std::sin(2.f * kTwoPi * osc.phase) * 0.25f * pe;
				body = saturate(body * (1.2f + bright)) * 0.8f;
				float skin = clickEnv.process(dt, 0.008f);
				filter.set(1200.f + 2500.f * bright, 0.1f, sampleRate);
				filter.process(noise);
				out = (body * a + filter.low * skin * (0.2f + 0.4f * bright)) * 1.35f;
				break;
			}
			case Perc: {
				float a = amp.process(dt, decaySec);
				float pe = pitchEnv.process(dt, decaySec * 0.35f);
				float ratio = 1.5f + 3.5f * bright;
				osc2.setFreq(base * ratio, sampleRate);
				osc2.step();
				osc.setFreq(base, sampleRate);
				osc.step();
				float index = (0.15f + 2.2f * pe) * (0.5f + 0.8f * velocity);
				float mod = osc2.sine() * index;
				out = std::sin(kTwoPi * osc.phase + mod) * a * 1.1f;
				break;
			}
			case Fx: {
				float a = amp.process(dt, decaySec);
				float pe = pitchEnv.process(dt, decaySec * 0.6f);
				float sweep = base * (0.25f + 2.5f * pe) * (0.5f + bright);
				filter.set(sweep, 0.75f, sampleRate);
				filter.process(noise);
				filter2.set(sweep * 0.5f, 0.3f, sampleRate);
				filter2.process(noise);
				float col = bright < 0.5f ? filter.low * 1.5f + filter2.band * 0.5f : filter.band * 2.f + filter2.band * 0.4f;
				out = col * a * (def.baseDecay > 1.f ? 0.7f : 0.36f);
				break;
			}
			case Zap: {
				float a = amp.process(dt, decaySec);
				float pe = pitchEnv.process(dt, decaySec * 0.5f);
				float hz = base * (0.3f + 12.f * pe * pe) * (0.6f + 0.8f * bright);
				osc.setFreq(hz, sampleRate);
				osc2.setFreq(hz * 2.f, sampleRate);
				osc.step();
				osc2.step();
				float fm = osc2.sine() * 1.2f * pe;
				out = std::sin(kTwoPi * osc.phase + fm) * a;
				out = saturate(out * 1.8f) * 1.1f;
				break;
			}
		}
		if (drive > 0.f)
			out = saturate(out * (1.f + 7.f * drive)) / (1.f + 2.f * drive);
		return dc.process(out, sampleRate) * level;
	}
};

}  // namespace drums
