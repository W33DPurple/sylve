#pragma once
// (lot 0312) CUIVRE: a layer of CS-80 brass under LIANE, off by default.
// Pure C++17, nothing allocated (tests/test_lot0312_cuivre.cpp).
//
// The voices are the CS-80 replica's (machines/canopee/cs80hw/Engine.hpp,
// namespace cs80::hw, shared with CANOPEE and not modified here): a chord of
// four notes, both channels (saw), the filter envelope that opens on the
// attack, channel II detuned, the chorus of the tremolo section.
//
// THE CHORD comes from what the lianes play: the degree of Core's scale of the
// lowest SCALE hit on the bar line (else the last SCALE hit, else Core's root),
// stacked in the scale as the other machines make chords (theory::chordStep:
// a scale of seven notes by thirds, the others by interval): 5TH, TRIAD, 7TH,
// SUS4, in an open voicing over a root between E2 and D#3. It changes only on
// a bar line, and only when the degree or the chord changes: a chord held
// across bars is never struck again, the swell goes on.
//
// THE SWELL: the pressure of the pads (the house's: the hardest pad pressed,
// core::ModIn::pressNow) is the CS-80's AFTER touch of every note: BRILL
// opens the filters (AFTER BRILLIANCE) and the level rises from LEVEL x (1 -
// SWELL) at rest to LEVEL at full pressure. SWELL 0: the layer holds still.
//
// OFF (the default): nothing is computed, the outs are exactly 0. Turned off,
// or Core stopped, the notes are let go and the layer sleeps once its release
// is over.
#include "../../theory/Theory.hpp"
#include "../canopee/cs80hw/Engine.hpp"
#include "Engine.hpp"

#include <cmath>
#include <cstdint>

namespace liane {

constexpr int kBrassNotes = 4;
/// Volts of one raw sawtooth at full level (the house's: ~5 V peaks for a
/// chord at LEVEL 0.6 and full pressure, as LIANE's voice at its default).
constexpr float kBrassVolts = 2.8f;
/// The root of the chord: E2 .. D#3 (semitones from C4).
constexpr int kBrassLow = -20;

struct Brass {
	cs80::hw::Synth synth;
	cs80::hw::Settings hs;
	bool awake = false;     // a voice may sound: process() computes
	int keyCount = 0;       // the notes held now
	int keys[kBrassNotes] = {};
	int keySerial = 0;
	int heldDegree = 0, heldChord = -1, heldRoot = 0;
	const theory::Scale* heldScale = nullptr;
	float heldTranspose = 0.f;
	// What the lianes played: the last SCALE degree, and the lowest on the bar line.
	int lastDegree = 0;
	bool seen = false;
	int downDegree = 0;
	bool downSeen = false;
	float press = 0.f;      // the pressure followed (for the level)
	float gain = 0.f;       // the level as it plays (smoothed)
	float level = 0.f;      // a follower, for the tests and the panel
	int ctl = 0;
	int idle = 0;           // samples since a voice last sounded (the sleep check)

	Brass() { configure(nullptr); }
	void setSampleRate(float sr) { synth.setSampleRate(sr); }
	void reset() {
		synth.reset();
		awake = false;
		keyCount = 0;
		heldChord = -1;
		gain = press = level = 0.f;
		seen = downSeen = false;
	}

	/// A hit of a liane (the module's order: before bar() on the same tick).
	void hit(int degree, bool scaleMode, bool barLine) {
		if (!scaleMode)
			return;
		lastDegree = degree;
		seen = true;
		if (barLine) {
			if (!downSeen || degree < downDegree)
				downDegree = degree;
			downSeen = true;
		}
	}
	/// The degree the next chord stands on.
	int degreeNow() const { return downSeen ? downDegree : (seen ? lastDegree : 0); }

	/// The settings of the voices from the controls (`v` nullptr: the defaults).
	void configure(const float* v) {
		auto at = [v](int id) { return v ? v[id] : param(id).def; };
		const float attack = 0.005f * std::pow(400.f, at(P_BR_ATTACK));  // 5 ms .. 2 s
		const float swell = at(P_BR_SWELL);
		for (int c = 0; c < 2; c++) {
			cs80::hw::Channel& p = hs.ch[c];
			p.feetSemis = 0.f;
			p.saw = 1.f;
			p.square = c == 1 ? 0.35f : 0.f;  // channel II a little hollow under the saw
			p.pw = 0.3f;
			p.noise = 0.f;
			p.hpf = 0.12f;  // ~46 Hz at C4: the low end clean under a bass
			p.resH = 0.f;
			p.lpf = c == 0 ? 0.42f : 0.38f;
			p.resL = 0.15f;
			p.il = 0.f;
			p.al = 0.55f;   // the brass "blat": the filter opens on the attack
			p.fA = attack * 1.1f;
			p.fD = 0.9f;
			p.fR = 0.5f;
			p.vcfLevel = 1.f;
			p.sine = 0.f;
			p.a = attack;
			p.d = 1.2f;
			p.s = 0.85f;
			p.r = 0.45f + 0.6f * at(P_BR_ATTACK);
			p.level = 1.f;
			p.initBrill = p.initLevel = 0.f;
			p.afterBrill = swell;  // AFTER BRILLIANCE: up to 3 octaves (cs80hw kTouchOctaves)
			p.afterLevel = 0.f;    // the level of the swell is ours (below)
		}
		hs.mix = 0.5f;
		hs.mixBoth = true;
		hs.detuneSemis = 0.3f * at(P_BR_DETUNE);  // 0 .. 30 cents
		hs.brilliance = 0.25f + 0.5f * at(P_BR_BRILL);  // -1 .. +1 octave
		hs.resonance = 0.f;
		hs.touchVco = 0.25f * swell;  // pressed hard: the sub oscillator's vibrato
		hs.subFunction = cs80::hw::SUB_SINE;
		hs.subHz = 5.2f;
		hs.subVco = 0.f;
		const float ch = at(P_BR_CHORUS);
		hs.tremolo = ch > 0.005f ? cs80::hw::TREM_CHORUS : cs80::hw::TREM_OFF;
		hs.tremSpeed = 0.35f;
		hs.tremDepth = ch;
		hs.split = 0.f;
		hs.volume = 1.f;
		hs.glide = 0.f;
	}

	/// The notes of the chord on `degree` (semitones from C4).
	static int chordNotes(const theory::Scale& sc, int root, float transpose, int degree, int chord, int* out) {
		const int d = theory::floorMod(degree, sc.size);
		const theory::ChordSteps cs = theory::chordSteps(sc, d);
		auto step = [&](int n) { return theory::degreeToSemitone(sc, d + theory::chordStep(sc, cs, n)) - theory::degreeToSemitone(sc, d); };
		int base = root + theory::degreeToSemitone(sc, d) + static_cast<int>(std::lround(transpose)) - 36;
		while (base < kBrassLow)
			base += 12;
		while (base >= kBrassLow + 12)
			base -= 12;
		switch (chord) {
			case BC_FIFTH:  // root, fifth, octave, fifth above
				out[0] = base, out[1] = base + step(4), out[2] = base + 12, out[3] = base + 12 + step(4);
				break;
			case BC_SEVENTH:  // root, seventh, third and fifth an octave up
				out[0] = base, out[1] = base + step(6), out[2] = base + 12 + step(2), out[3] = base + 12 + step(4);
				break;
			case BC_SUS4:  // root, fifth, octave, fourth above
				out[0] = base, out[1] = base + step(4), out[2] = base + 12, out[3] = base + 12 + step(3);
				break;
			default:  // TRIAD, open: root, fifth, third an octave up, the octave above it
				out[0] = base, out[1] = base + step(4), out[2] = base + 12 + step(2), out[3] = base + 24;
				break;
		}
		return kBrassNotes;
	}

	void releaseAll() {
		for (int i = 0; i < keyCount; i++)
			synth.noteOff(keys[i], hs);
		keyCount = 0;
		heldChord = -1;
	}
	/// The chord on the degree the lianes give, struck when it differs from the one held.
	void chordNow(const float* v, const theory::Scale& sc, int root) {
		const int deg = degreeNow();
		const int chord = static_cast<int>(std::lround(v[P_BR_CHORD]));
		const float tr = std::round(v[P_TRANSPOSE]);
		if (keyCount > 0 && deg == heldDegree && chord == heldChord && root == heldRoot && &sc == heldScale && tr == heldTranspose)
			return;
		releaseAll();
		int notes[kBrassNotes];
		chordNotes(sc, root, tr, deg, chord, notes);
		for (int i = 0; i < kBrassNotes; i++) {
			keySerial = (keySerial + 1) & 0xFFFFF;
			keys[i] = keySerial;
			synth.noteOn(keys[i], static_cast<float>(notes[i]), 0.6f, hs);
		}
		keyCount = kBrassNotes;
		heldDegree = deg;
		heldChord = chord;
		heldRoot = root;
		heldScale = &sc;
		heldTranspose = tr;
		awake = true;
		idle = 0;
	}
	/// A bar line (after its hits): the chord may change; the bar's degree is forgotten.
	void bar(const float* v, bool running, const theory::Scale& sc, int root) {
		if (running && v[P_BRASS] > 0.5f)
			chordNow(v, sc, root);
		downSeen = false;
	}

	/// One sample (volts, both outs). `on`: CUIVRE and Core running.
	void process(const float* v, bool on, float pressNow, const theory::Scale& sc, int root, float& outL, float& outR) {
		outL = outR = 0.f;
		if (!on && keyCount > 0)
			releaseAll();
		else if (on && keyCount == 0)
			chordNow(v, sc, root);  // turned on (or Core started) mid-bar: now
		if (!awake)
			return;
		if (--ctl <= 0) {
			ctl = 32;
			configure(v);
			const float p = pressNow < 0.f ? 0.f : (pressNow > 1.f ? 1.f : pressNow);
			for (int i = 0; i < cs80::hw::kVoices; i++)
				synth.pressureVoice(i, p);
			bool any = false;
			for (const cs80::hw::Voice& vc : synth.voice)
				any = any || vc.sounding();
			idle = any ? 0 : idle + 32;
		}
		const float swell = v[P_BR_SWELL];
		const float target = v[P_BR_LEVEL] * (1.f - swell + swell * press);
		const float p = pressNow < 0.f ? 0.f : (pressNow > 1.f ? 1.f : pressNow);
		press += 0.0015f * (p - press);   // ~14 ms at 48 kHz
		gain += 0.0015f * (target - gain);
		float l = 0.f, r = 0.f;
		synth.process(hs, l, r);
		outL = kBrassVolts * gain * l;
		outR = kBrassVolts * gain * r;
		float a = std::fabs(outL);
		level = a > level ? a : level * 0.9995f;
		if (keyCount == 0 && idle > 4800) {  // released and silent for 0.1 s: asleep
			awake = false;
			level = 0.f;
		}
	}

	// --- GEN and MUTATE ------------------------------------------------------------------
	/// GEN doses the layer in the style when it is on (it never turns it on or
	/// off, nor touches LEVEL or SWELL); its own dice: the lianes GEN the same.
	static void gen(int style, uint32_t seed, float* v) {
		if (!(v[P_BRASS] > 0.5f))
			return;
		uint32_t h = seed ^ 0xB4A55u;
		auto rnd = [&h]() {
			h ^= h << 13;
			h ^= h >> 17;
			h ^= h << 5;
			return static_cast<float>(h >> 8) * (1.f / 16777216.f);
		};
		float atk, brill, chorus, detune;
		int chord;
		switch (style) {
			case GS_CHILL: case GS_AMBIENT: case GS_DOWNTMPO: case GS_DUB: case GS_PSYCHILL:  // slow, wide
				atk = 0.65f + 0.15f * rnd(), brill = 0.35f + 0.15f * rnd(), chorus = 0.5f + 0.25f * rnd(), detune = 0.35f + 0.25f * rnd();
				chord = rnd() < 0.5f ? BC_SEVENTH : BC_TRIAD;
				break;
			case GS_TEKNO: case GS_DARK: case GS_HARDCORE: case GS_HARDTEK: case GS_INDUS: case GS_HARDTECH:  // short, hard
				atk = 0.3f + 0.15f * rnd(), brill = 0.55f + 0.2f * rnd(), chorus = 0.1f + 0.2f * rnd(), detune = 0.2f + 0.2f * rnd();
				chord = rnd() < 0.6f ? BC_FIFTH : BC_SUS4;
				break;
			default:  // POLY TRIBE PSY LABY EUCLID HI-TECH GOA FOREST FULL-ON
				atk = 0.45f + 0.15f * rnd(), brill = 0.45f + 0.2f * rnd(), chorus = 0.25f + 0.25f * rnd(), detune = 0.3f + 0.2f * rnd();
				chord = rnd() < 0.5f ? BC_TRIAD : BC_SUS4;
				break;
		}
		v[P_BR_ATTACK] = clampParam(P_BR_ATTACK, atk);
		v[P_BR_BRILL] = clampParam(P_BR_BRILL, brill);
		v[P_BR_CHORUS] = clampParam(P_BR_CHORUS, chorus);
		v[P_BR_DETUNE] = clampParam(P_BR_DETUNE, detune);
		v[P_BR_CHORD] = static_cast<float>(chord);
	}
	/// MUTATE: BRILL and DETUNE move a little when the layer is on.
	static void mutate(uint32_t seed, float* v) {
		if (!(v[P_BRASS] > 0.5f))
			return;
		uint32_t h = hash32(seed ^ 0x5EEDB4u);
		float a = static_cast<float>(h & 0xFFFF) / 65535.f - 0.5f, b = static_cast<float>(h >> 16) / 65535.f - 0.5f;
		v[P_BR_BRILL] = clampParam(P_BR_BRILL, v[P_BR_BRILL] + 0.16f * a);
		v[P_BR_DETUNE] = clampParam(P_BR_DETUNE, v[P_BR_DETUNE] + 0.16f * b);
	}
};

}  // namespace liane
