// The panel logic of the Polysix: the nineteen buttons, their lamps and the
// programmer. Free of <rack.hpp>.
//
// As on the instrument, the knobs do not move when a program is called: the
// sound comes from the memory, and a knob or a switch takes its parameter
// over as soon as it is moved ([SM p.1]: "program and edit functions"). MANUAL
// makes the sound follow the whole panel again.
//
// The memory has the 32 places of the instrument (banks A to D, programs 1 to
// 8), each parameter on eight bits as in its RAM (IC32, TC5514, behind the
// MC1408 converter, [SM p.7]). The sixteen sounds below fill banks A and B and
// are repeated in C and D; WRITE replaces any of them.
// (lot 0812B couleur, A19) C and D were A and B again, place for place (16
// doubles, CANOPEE's Browse and GEN drew them as two): sixteen sounds of their
// own now, for the owner's music (dub and minimal chords, rolling and hollow
// basses, forest plucks, pads and textures). A patch keeps the memory it saved. The key assign mode,
// the arpeggiator, the volume, the tuning and the wheels are not part of a
// program, on the instrument either.
#pragma once
#include "Polysix.hpp"

namespace p6 {

enum Button {
	B_ARPEGGIO,
	B_HOLD,
	B_CHORD,
	B_UNISON,
	B_POLY,
	B_BANK,                      // 4 buttons
	B_MANUAL = B_BANK + 4,
	B_WRITE,
	B_PROGRAM,                   // 8 buttons
	B_COUNT = B_PROGRAM + 8
};

enum Led {
	L_ARPEGGIO,
	L_TEMPO,
	L_HOLD,
	L_CHORD,
	L_UNISON,
	L_POLY,
	L_BANK,                      // 4 lamps
	L_MANUAL = L_BANK + 4,
	L_WRITE,
	L_PROGRAM,                   // 8 lamps
	L_MG = L_PROGRAM + 8,
	L_COUNT
};

static constexpr int kPrograms = 32;
static constexpr int kFactoryPrograms = 32;  // (lot 0812B couleur) 16 before: C and D repeated A and B
static constexpr int kPatchBytes = K_COUNT + 7;

inline void encodePatch(const Patch& p, uint8_t* bytes) {
	for (int i = 0; i < K_COUNT; i++)
		bytes[i] = (uint8_t) std::lround(clampf(p.k[i], 0.f, 1.f) * 255.f);
	bytes[K_COUNT] = p.octave;
	bytes[K_COUNT + 1] = p.waveform;
	bytes[K_COUNT + 2] = p.sub;
	bytes[K_COUNT + 3] = p.vcaMode;
	bytes[K_COUNT + 4] = p.attenuator;
	bytes[K_COUNT + 5] = p.mgMod;
	bytes[K_COUNT + 6] = p.fxMode;
}

inline Patch decodePatch(const uint8_t* bytes) {
	Patch p;
	for (int i = 0; i < K_COUNT; i++)
		p.k[i] = bytes[i] * (1.f / 255.f);
	p.octave = std::min<uint8_t>(bytes[K_COUNT], 2);
	p.waveform = std::min<uint8_t>(bytes[K_COUNT + 1], 2);
	p.sub = std::min<uint8_t>(bytes[K_COUNT + 2], 2);
	p.vcaMode = std::min<uint8_t>(bytes[K_COUNT + 3], 1);
	p.attenuator = std::min<uint8_t>(bytes[K_COUNT + 4], 10);
	p.mgMod = std::min<uint8_t>(bytes[K_COUNT + 5], 2);
	p.fxMode = std::min<uint8_t>(bytes[K_COUNT + 6], 3);
	return p;
}

/** The built-in sounds. Knobs as on the panel, 0 to 10; EG INTENSITY as on
its own scale, -5 to +5. */
inline Patch factoryPatch(int i) {
	struct Row {
		float pw, pwmSpeed, cutoff, resonance, egInt, kbd, mgFreq, mgDelay, mgLevel, a, d, s, r, fx;
		uint8_t octave, waveform, sub, vcaMode, attenuator, mgMod, fxMode;
	};
	const uint8_t SAW = WAVE_SAW, PW = WAVE_PW, PWM = WAVE_PWM;
	const uint8_t OFF = Effects::OFF, CHO = Effects::CHORUS, PHA = Effects::PHASE, ENS = Effects::ENSEMBLE;
	static const Row rows[kFactoryPrograms] = {
		// A1 pad: slow sawtooth chord, the filter breathing with the MG
		{0, 3, 5.0f, 1.5f, 1.2f, 4, 0.6f, 0, 0.8f, 7.2f, 8, 7.5f, 8, 6, 1, SAW, 0, 0, 3, MOD_VCF, ENS},
		// A2 strings: the ensemble on an open sawtooth
		{0, 3, 7.2f, 0, 0, 5, 3, 3, 0.2f, 6.2f, 7, 8.5f, 7.4f, 8, 1, SAW, 0, 0, 3, MOD_VCO, ENS},
		// A3 brass: the envelope opens the filter, a late vibrato
		{0, 3, 4.2f, 1, 2.2f, 4.5f, 3, 0.8f, 0.3f, 4.2f, 6.8f, 6, 5, 0.5f, 1, SAW, 0, 0, 5, MOD_VCO, CHO},
		// A4 bass: narrow pulse and its sub-oscillator, 16'
		{3, 2, 3.6f, 3, 1.8f, 3, 3, 0, 0, 0, 6.2f, 2, 5, 0, 0, PW, 1, 0, 6, MOD_VCO, OFF},
		// A5 organ: square and sub, the VCA on the gate, phaser
		{0, 2, 6.2f, 0, 0, 6.7f, 3, 0, 0, 0, 5, 10, 3, 4.5f, 1, PW, 1, 1, 1, MOD_VCO, PHA},
		// A6 pluck: a short resonant decay
		{0, 3, 3.8f, 3.5f, 2.2f, 5, 3, 0, 0, 0, 6, 0, 6, 0.8f, 1, SAW, 0, 0, 6, MOD_VCO, CHO},
		// A7 arpeggio lead: a pulse that bites, made for the arpeggiator
		{5, 2, 5.0f, 4.5f, 1.6f, 6, 3, 0, 0, 0.5f, 5.8f, 2.5f, 6.2f, 0.6f, 1, PW, 0, 0, 5, MOD_VCO, CHO},
		// A8 ensemble sweep: the filter rises for seconds under the ensemble
		{0, 3, 3.0f, 5.5f, 2.8f, 3, 0.4f, 0, 1.5f, 8.6f, 8.6f, 4, 8.5f, 10, 1, SAW, 2, 0, 2, MOD_VCF, ENS},
		// B1 glass pad: slow pulse width modulation
		{8, 1.8f, 6.2f, 2, 0.5f, 5, 3, 0, 0, 6.6f, 7.5f, 7, 8.2f, 0.5f, 1, PWM, 0, 0, 4, MOD_VCO, CHO},
		// B2 pulse strings: modulated pulse under the ensemble
		{7.5f, 3, 7.0f, 0, 0, 5, 3, 0, 0, 6, 7, 9, 7.2f, 5, 1, PWM, 0, 0, 2, MOD_VCO, ENS},
		// B3 phase clavinet
		{7.5f, 2, 5.5f, 3, 1.2f, 6, 3, 0, 0, 0, 5.5f, 1, 4.5f, 1.5f, 1, PW, 0, 0, 6, MOD_VCO, PHA},
		// B4 deep bass: sawtooth and sub, 16'
		{0, 2, 3.0f, 1, 0.8f, 3, 3, 0, 0, 1, 6.6f, 7, 5, 0, 0, SAW, 1, 0, 6, MOD_VCO, OFF},
		// B5 soft lead: delayed vibrato
		{0, 2, 5.5f, 2.5f, 0.8f, 6.7f, 3, 0.6f, 0.35f, 3, 6.5f, 7, 6, 1, 1, SAW, 0, 0, 5, MOD_VCO, CHO},
		// B6 hollow pad: square wave, ensemble
		{0, 2, 4.8f, 3, 0.6f, 5, 3, 0, 0, 7.5f, 8, 8, 8.4f, 7, 1, PW, 0, 0, 3, MOD_VCO, ENS},
		// B7 wind: the resonance sweeps slowly by itself
		{0, 2, 3.5f, 7, 0, 5, 0.3f, 0, 3, 8.5f, 8, 10, 8.8f, 9, 2, SAW, 0, 0, 1, MOD_VCF, ENS},
		// B8 bell: high pulse, long decay
		{6, 2, 6.0f, 5, 1.2f, 6.7f, 3, 0, 0, 0, 7.2f, 0, 7.2f, 1.5f, 2, PW, 0, 0, 5, MOD_VCO, CHO},
		// (lot 0812B couleur) C and D: sounds of their own (they were A and B again).
		// C1 dub chord: the minor seventh that fades into the echo, the filter's knock
		{0, 3, 3.6f, 2.5f, 2.4f, 4.5f, 3, 0, 0, 0, 5.4f, 3, 5.6f, 3, 1, SAW, 0, 0, 7, MOD_VCO, CHO},
		// C2 minimal stab: a short pulse, the resonance on the knock, phaser
		{4, 2, 3.4f, 4.5f, 2.6f, 5, 3, 0, 0, 0, 4.6f, 0, 4.4f, 2, 1, PW, 0, 0, 8, MOD_VCO, PHA},
		// C3 psychill pad: slow pulse width, the filter breathing, ensemble
		{6, 1.2f, 5.0f, 1.5f, 0.6f, 4.5f, 0.5f, 0, 0.9f, 7.4f, 8, 8, 8.4f, 6, 1, PWM, 0, 0, 3, MOD_VCF, ENS},
		// C4 rolling bass: sawtooth and sub at 16', short and round, for the sixteenths
		{0, 2, 4.2f, 3.0f, 2.0f, 4, 3, 0, 0, 0, 4.5f, 4, 3.5f, 0, 0, SAW, 1, 0, 8, MOD_VCO, OFF},
		// C5 forest pluck: a resonant pulse that drips, chorus
		{3, 2, 3.2f, 5.0f, 2.8f, 6, 3, 0, 0, 0, 5, 0, 5.2f, 1, 1, PW, 0, 0, 8, MOD_VCO, CHO},
		// C6 dark texture: a resonant sawtooth and its sub, the slow MG opens and closes, phaser
		{0, 2, 2.6f, 7.0f, 1.0f, 4, 0.8f, 0, 2.4f, 6, 8, 7, 8.5f, 1.2f, 1, SAW, 1, 0, 4, MOD_VCF, PHA},
		// C7 acid lead: the sawtooth, the resonance high, the envelope's squelch
		{0, 2, 4.0f, 5.0f, 3.0f, 6, 3, 0, 0, 0, 4.8f, 3.5f, 4.5f, 1, 1, SAW, 0, 0, 9, MOD_VCO, OFF},
		// C8 ambient strings: an open sawtooth, slow, the ensemble wide
		{0, 3, 6.4f, 0.5f, 0.3f, 5, 3, 4, 0.15f, 8, 8, 9, 8.8f, 7.5f, 1, SAW, 0, 0, 3, MOD_VCO, ENS},
		// D1 dark stab: the hard techno chord, its sub, short, a fast phaser
		{0, 2, 3.0f, 2.5f, 2.0f, 4, 3, 0, 0, 0, 4.5f, 2.5f, 4.5f, 6.5f, 1, SAW, 1, 0, 6, MOD_VCO, PHA},
		// D2 glass bell: a narrow pulse at 4', a long decay, chorus
		{7, 2, 5.4f, 3.5f, 1.6f, 7, 3, 0, 0, 0, 7.4f, 0, 7.6f, 1, 2, PW, 0, 0, 5, MOD_VCO, CHO},
		// D3 deep pad: sawtooth and its sub, the filter opening over seconds
		{0, 2, 3.0f, 2.0f, 2.2f, 3.5f, 0.4f, 0, 0.6f, 8.2f, 9, 6, 8.6f, 5, 1, SAW, 1, 0, 3, MOD_VCF, ENS},
		// D4 hollow bass: the square and two octaves of sub, long, for the long notes
		{0, 2, 2.6f, 1.5f, 0.8f, 3, 3, 0, 0, 0.5f, 7, 8, 5.5f, 0, 0, PW, 2, 0, 6, MOD_VCO, OFF},
		// D5 PWM arpeggio: a pulse width that moves, short, made for the arpeggiator
		{5, 4, 4.4f, 3.5f, 2.0f, 6, 3, 0, 0, 0, 5, 1, 5, 2, 1, PWM, 0, 0, 7, MOD_VCO, CHO},
		// D6 wah texture: the resonance swept by the MG, phaser
		{0, 2, 3.0f, 6.5f, 0.5f, 5, 4.8f, 2, 2.2f, 3, 8, 8, 7.5f, 3, 1, SAW, 0, 0, 4, MOD_VCF, PHA},
		// D7 bright sweep pad: the filter open, a late vibrato, ensemble
		{0, 3, 6.6f, 2.5f, 0.8f, 5, 2.8f, 5, 0.25f, 6.8f, 8, 8.5f, 8.4f, 8, 1, SAW, 0, 0, 3, MOD_VCO, ENS},
		// D8 riser: the resonance high, the MG climbing on the oscillator
		{0, 2, 4.2f, 7.5f, 1.0f, 5, 0.9f, 3, 3.2f, 7.5f, 8, 9, 8, 4, 1, SAW, 0, 0, 3, MOD_VCO, PHA},
	};
	const Row& r = rows[((i % kFactoryPrograms) + kFactoryPrograms) % kFactoryPrograms];
	Patch p;
	p.k[K_PW] = r.pw * 0.1f;
	p.k[K_PWM_SPEED] = r.pwmSpeed * 0.1f;
	p.k[K_CUTOFF] = r.cutoff * 0.1f;
	p.k[K_RESONANCE] = r.resonance * 0.1f;
	p.k[K_EG_INT] = 0.5f + r.egInt * 0.1f;
	p.k[K_KBD_TRACK] = r.kbd * 0.1f;
	p.k[K_MG_FREQ] = r.mgFreq * 0.1f;
	p.k[K_MG_DELAY] = r.mgDelay * 0.1f;
	p.k[K_MG_LEVEL] = r.mgLevel * 0.1f;
	p.k[K_ATTACK] = r.a * 0.1f;
	p.k[K_DECAY] = r.d * 0.1f;
	p.k[K_SUSTAIN] = r.s * 0.1f;
	p.k[K_RELEASE] = r.r * 0.1f;
	p.k[K_FX_SPEED] = r.fx * 0.1f;
	p.octave = r.octave;
	p.waveform = r.waveform;
	p.sub = r.sub;
	p.vcaMode = r.vcaMode;
	p.attenuator = r.attenuator;
	p.mgMod = r.mgMod;
	p.fxMode = r.fxMode;
	// As it comes back from the eight bits of the memory.
	uint8_t bytes[kPatchBytes];
	encodePatch(p, bytes);
	return decodePatch(bytes);
}

/** Where the knobs, the switches and the buttons are right now. */
struct PanelIn {
	float k[K_COUNT] = {};
	int octave = 1, waveform = 0, sub = 0, vcaMode = 0, attenuator = 5, mgMod = 0, fxMode = 0;
	bool button[B_COUNT] = {};
	bool writeEnable = true;     // WRITE switch, ENABLE / DISABLE
};

struct Program {
	Patch cur;                   // what is heard
	Patch store[kPrograms];
	bool manual = true;
	int bank = 0, number = 0;
	bool writing = false;        // WRITE was pressed: the next PROGRAM button stores

	bool leds[L_COUNT] = {};

	PanelIn last;
	bool first = true;
	float blink = 0.f;

	Program() {
		factory();
	}

	void factory() {
		for (int i = 0; i < kPrograms; i++)
			store[i] = factoryPatch(i);
	}

	int index() const {
		return bank * 8 + number;
	}

	/** Every knob and switch of the panel into the sound. */
	void takePanel(const PanelIn& in) {
		for (int i = 0; i < K_COUNT; i++)
			cur.k[i] = in.k[i];
		cur.octave = (uint8_t) std::max(0, std::min(2, in.octave));
		cur.waveform = (uint8_t) std::max(0, std::min(2, in.waveform));
		cur.sub = (uint8_t) std::max(0, std::min(2, in.sub));
		cur.vcaMode = (uint8_t) std::max(0, std::min(1, in.vcaMode));
		cur.attenuator = (uint8_t) std::max(0, std::min(10, in.attenuator));
		cur.mgMod = (uint8_t) std::max(0, std::min(2, in.mgMod));
		cur.fxMode = (uint8_t) std::max(0, std::min(3, in.fxMode));
	}

	void load(int i) {
		i = std::max(0, std::min(kPrograms - 1, i));
		bank = i / 8;
		number = i % 8;
		cur = store[i];
		manual = false;
	}

	void press(int b, const PanelIn& in, Assigner& keys) {
		if (b >= B_BANK && b < B_BANK + 4) {
			bank = b - B_BANK;
			// In MANUAL the bank is only chosen: the sound changes with the
			// next PROGRAM button.
			if (!manual && !writing)
				load(index());
			return;
		}
		if (b >= B_PROGRAM && b < B_PROGRAM + 8) {
			number = b - B_PROGRAM;
			if (writing) {
				uint8_t bytes[kPatchBytes];
				encodePatch(cur, bytes);
				store[index()] = decodePatch(bytes);
				writing = false;
				manual = false;
			}
			else {
				load(index());
			}
			return;
		}
		switch (b) {
			case B_ARPEGGIO:
				keys.setArp(!keys.arp);
				break;
			case B_HOLD:
				keys.setHold(!keys.hold);
				break;
			case B_CHORD:
				keys.chordButton();
				break;
			case B_UNISON:
				keys.setMode(UNISON);
				break;
			case B_POLY:
				keys.setMode(POLY);
				break;
			case B_MANUAL:
				takePanel(in);
				manual = true;
				writing = false;
				break;
			case B_WRITE:
				if (writing)
					writing = false;
				else if (in.writeEnable)
					writing = true;
				break;
			default:
				break;
		}
	}

	/** `dt` is the time since the last call, for the blinking. */
	void update(const PanelIn& in, float dt, Assigner& keys) {
		if (first) {
			last = in;
			if (manual)
				takePanel(in);
			first = false;
		}
		// A control that moves takes its parameter over.
		for (int i = 0; i < K_COUNT; i++)
			if (manual || in.k[i] != last.k[i])
				cur.k[i] = in.k[i];
		if (manual || in.octave != last.octave)
			cur.octave = (uint8_t) std::max(0, std::min(2, in.octave));
		if (manual || in.waveform != last.waveform)
			cur.waveform = (uint8_t) std::max(0, std::min(2, in.waveform));
		if (manual || in.sub != last.sub)
			cur.sub = (uint8_t) std::max(0, std::min(2, in.sub));
		if (manual || in.vcaMode != last.vcaMode)
			cur.vcaMode = (uint8_t) std::max(0, std::min(1, in.vcaMode));
		if (manual || in.attenuator != last.attenuator)
			cur.attenuator = (uint8_t) std::max(0, std::min(10, in.attenuator));
		if (manual || in.mgMod != last.mgMod)
			cur.mgMod = (uint8_t) std::max(0, std::min(2, in.mgMod));
		if (manual || in.fxMode != last.fxMode)
			cur.fxMode = (uint8_t) std::max(0, std::min(3, in.fxMode));

		for (int b = 0; b < B_COUNT; b++)
			if (in.button[b] && !last.button[b])
				press(b, in, keys);
		if (!in.writeEnable)
			writing = false;
		last = in;

		blink += dt;
		if (blink >= 0.5f)
			blink -= 0.5f * std::floor(blink / 0.5f);
		bool on = blink < 0.25f;

		leds[L_ARPEGGIO] = keys.arp;
		leds[L_TEMPO] = keys.tempo;
		leds[L_HOLD] = keys.hold;
		leds[L_CHORD] = keys.mode == CHORD;
		leds[L_UNISON] = keys.mode == UNISON;
		leds[L_POLY] = keys.mode == POLY;
		for (int i = 0; i < 4; i++)
			leds[L_BANK + i] = i == bank;
		leds[L_MANUAL] = manual;
		leds[L_WRITE] = writing && on;
		for (int i = 0; i < 8; i++)
			leds[L_PROGRAM + i] = !manual && i == number;
	}
};

}  // namespace p6
