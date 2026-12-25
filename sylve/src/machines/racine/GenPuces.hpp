#pragma once
// RACINE and SPORE (2026-12-25, lot 2412 moteurs 5): how GEN draws BUZZER, FM DAC, RASP, CHAIN,
// 1 BIT (and GENDY in SPORE), now and then in every style. As GenVintage.hpp: dice of their own,
// under a law of its own (kDrawLaw9 in RACINE, kDrawLaw10 in SPORE), so that a seed of before
// gives the sound of before.
#include "GenBasses.hpp"

namespace genpuces {

enum Engine : int { C_BUZZER, C_FMDAC, C_RASP, C_CHAIN, C_ONEBIT, C_GENDY, C_COUNT };

/// Does GEN draw one of them for `style` at `seed`? Its Engine, -1 = no. One draw in seven,
/// in any style: what a style hears of them is `settings`, not a door. `count`: RACINE's
/// five, SPORE's six.
inline int styleDraw(const char* style, uint32_t seed, int count) {
	if (!style)
		return -1;
	uint32_t h = 2166136261u;  // the style in the dice too (FNV-1a of its name)
	for (const char* c = style; *c; c++)
		h = (h ^ static_cast<uint8_t>(*c)) * 16777619u;
	genbasses::Die d(seed ^ h ^ 0x50554345u);
	if (d.next() >= 0.15f)
		return -1;
	return d.pick(count);
}

/// The tones and natives of a drawn sound, the note kept: `tone(1 | 2, value)`, `put(k, value)`
/// in the native's own units (racine/Natives.hpp).
template <class Tone, class Put>
inline void settings(int engine, bool lead, uint32_t seed, Tone&& tone, Put&& put) {
	genbasses::Die d(seed ^ 0x50554346u);
	const float a = d.next(), b = d.next(), c = d.next(), e = d.next(), f = d.next(), g = d.next();
	switch (engine) {
		case C_BUZZER: {  // Gate, Sync; Shape, Square, Beat, PWM, Env>Syn, Noise
			static constexpr float kOver[6] = {1.f, 1.f, 3.f, 1.f, 2.f, 4.f};
			tone(1, 0.4f + 0.6f * a);
			tone(2, b < 0.5f ? 0.f : 0.1f + 0.5f * c);
			put(0, static_cast<float>(d.pick(3)));
			put(1, kOver[d.pick(6)]);
			put(2, 0.1f + 0.3f * e);
			put(3, f < 0.5f ? 0.f : 0.6f * g);
			put(4, b < 0.5f ? 0.f : 0.6f * a - 0.1f);
			put(5, 0.f);
			break;
		}
		case C_FMDAC: {  // Index, DAC; Algo, Ratio, Feedbk, Mod Dec, SSG, Env>Idx
			static constexpr float kLow[5] = {0.f, 1.f, 2.f, 9.f, 0.f}, kHigh[7] = {0.f, 1.f, 2.f, 3.f, 4.f, 5.f, 8.f};
			tone(1, 0.35f + 0.4f * a);
			tone(2, b < 0.75f ? 0.45f + 0.3f * c : 0.8f + 0.15f * c);
			put(0, static_cast<float>(d.pick(lead ? 8 : 5)));
			put(1, lead ? kHigh[d.pick(7)] : kLow[d.pick(5)]);
			put(2, 0.75f * e);
			put(3, 0.45f + 0.5f * f);
			put(4, g < 0.85f ? 0.f : 1.f);
			put(5, 0.4f * d.next());
			break;
		}
		case C_RASP: {  // Beat, Chan 2; Shape, Cycle, HiPass, Interval, Crush, Env>Pha
			static constexpr float kShape[5] = {1.f, 1.f, 0.f, 6.f, 1.f}, kTurn[4] = {1.f, 1.f, 0.f, 2.f};
			const float shape = kShape[d.pick(5)];
			tone(1, 0.5f * a);
			tone(2, b < 0.4f ? 0.f : 0.3f + 0.5f * c);
			put(0, shape);
			put(1, static_cast<float>(d.pick(3)));
			put(2, shape == 0.f ? 1.f : kTurn[d.pick(4)]);
			put(3, lead && e < 0.3f ? 4.f : 1.f);
			put(4, f);
			put(5, 1.2f * g - 0.6f);
			break;
		}
		case C_CHAIN: {  // Drive, Blend; Algo, Source, Damp, Ratio, Offset, Env>Drv
			static constexpr float kMul[6] = {1.f, 2.f, 2.f, 1.f, 3.f, 4.f};
			const int algo = d.pick(8);
			tone(1, algo == 2 ? 0.05f + 0.35f * a : 0.15f + 0.5f * a);
			tone(2, b);
			put(0, static_cast<float>(algo));
			put(1, static_cast<float>(d.pick(6)));
			put(2, 0.6f * c);
			put(3, kMul[d.pick(6)]);
			put(4, e < 0.5f ? 0.f : 0.6f * f);
			put(5, 0.6f * g - 0.1f);
			break;
		}
		case C_ONEBIT: {  // Width, Phaser; Mode, Chord, Sweep, Detune, Speaker, Env>Wid
			const int mode = d.pick(3);
			tone(1, 0.25f + 0.65f * a);
			tone(2, b < 0.4f ? 0.f : 0.15f + 0.4f * c);
			put(0, static_cast<float>(mode));
			put(1, lead && mode != 1 && e < 0.25f ? 2.f : (e < 0.6f ? 0.f : 1.f));
			put(2, f < 0.4f ? 0.f : 0.8f * f);
			put(3, 0.45f * g);
			put(4, lead ? 0.5f * d.next() : 0.f);
			put(5, 0.5f * d.next());
			break;
		}
		default:  // GENDY: Amp, Time; Points, Law, Speed, Smooth, Lock, Env>Amp
			tone(1, 0.3f + 0.6f * a);
			tone(2, 0.6f * b);
			put(0, c);
			put(1, static_cast<float>(d.pick(5)));
			put(2, 0.1f + 0.5f * e);
			put(3, f);
			put(4, 1.f);
			put(5, 0.5f * g);
			break;
	}
}

}  // namespace genpuces
